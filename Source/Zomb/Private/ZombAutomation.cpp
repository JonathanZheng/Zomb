#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Pursuit.h"
#include "Sound/SoundWave.h"
#include "StaticMeshResources.h"
#include "UObject/UObjectIterator.h"
#include "ZombCathedral.h"
#include "ZombGameMode.h"
#include "ZombPlayer.h"
#include "ZombWalker.h"

namespace
{
UWorld* GameWorld()
{
    for (const auto& Context : GEngine->GetWorldContexts())
        if (Context.WorldType == EWorldType::Game && Context.World())
            return Context.World();
    return nullptr;
}

void Send(APlayerController& Controller, FKey Key, EInputEvent Event, float Amount = 1.f)
{
    Controller.InputKey(FInputKeyEventArgs::CreateSimulated(Key, Event, Amount));
}

void Tap(APlayerController& Controller, FKey Key)
{
    Send(Controller, Key, IE_Pressed);
    Send(Controller, Key, IE_Released, 0.f);
}

// Plays the opening breach with key events and real frames. Updates run between
// frames and never advance the drill themselves. Every wait has one deadline.
class FZombPlayDrill final : public IAutomationLatentCommand
{
public:
    explicit FZombPlayDrill(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        auto* World = GameWorld();
        auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
        auto* Player = World ? Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
        auto* Controller = Player ? Cast<APlayerController>(Player->GetController()) : nullptr;
        if (!Test.TestNotNull(TEXT("Game mode"), Mode) || !Test.TestNotNull(TEXT("Player controller"), Controller))
            return true;

        const bool bLate = GetCurrentRunTime() > 90;
        if (bLate)
            Test.AddError(FString::Printf(TEXT("Timed out: %s"), Waiting));
        else if (Mode->Drill().State().Result != Zomb::Outcome::Running)
            Test.AddError(FString::Printf(TEXT("Drill ended early: %s"), Waiting));
        else if (!Play(*World, *Mode, *Player, *Controller))
            return false;

        Controller->FlushPressedKeys();
        Mode->RestartDrill();
        return true;
    }

private:
    enum class Step { Begin, Look, Pause, Frozen, Resume, Boards, Breach, Pursuit, Axe, Walk, Take, Repair };

    void Next(Step To, const TCHAR* Description)
    {
        Now = To;
        Waiting = Description;
        MarkFrame = GFrameCounter;
    }

    // True once the whole script has finished.
    bool Play(UWorld& World, AZombGameMode& Mode, AZombPlayer& Player, APlayerController& Controller)
    {
        const auto& State = Mode.Drill().State();
        const double Pitch = FRotator::NormalizeAxis(Controller.GetControlRotation().Pitch);
        switch (Now)
        {
        case Step::Begin:
            Tap(Controller, EKeys::Enter);
            Next(Step::Look, TEXT("Enter starts the clock"));
            break;

        case Step::Look:
            if (State.ElapsedUs == 0)
                break;
            Mark = Pitch;
            Send(Controller, EKeys::MouseY, IE_Axis, 20.f);
            Next(Step::Pause, TEXT("mouse movement changes the pitch"));
            break;

        case Step::Pause:
            if (Pitch == Mark)
                break;
            Test.TestTrue(TEXT("Moving the mouse up raises the view"), Pitch > Mark);
            Tap(Controller, EKeys::P);
            Next(Step::Frozen, TEXT("P pauses"));
            break;

        case Step::Frozen:
            if (!UGameplayStatics::IsGamePaused(&World))
                break;
            MarkUs = State.ElapsedUs;
            Next(Step::Resume, TEXT("frames pass while paused"));
            break;

        case Step::Resume:
            if (GFrameCounter < MarkFrame + 10)
                break;
            Test.TestTrue(TEXT("Pause freezes the clock"), State.ElapsedUs == MarkUs);
            Tap(Controller, EKeys::P);
            Next(Step::Boards, TEXT("both walkers attack the outer board from their slots"));
            break;

        case Step::Boards:
            for (TActorIterator<AZombWalker> It(&World); It; ++It)
            {
                const auto Id = static_cast<std::size_t>(It->Id());
                if (Id >= Opening.size() || Opening[Id].bChecked)
                    continue;

                auto& Observed = Opening[Id];
                const auto& Enemy = State.Walkers[Id];
                if (Enemy.LastAttackUs >= 0)
                {
                    // Only a tell seen before this frame can explain this hit.
                    Test.TestTrue(FString::Printf(TEXT("Walker %d completes its board tell"), It->Id()),
                        Observed.DueUs == Enemy.LastAttackUs &&
                        Enemy.LastAttackUs - Observed.StartUs >= Zomb::Encounter::WindupUs);
                    const FVector Slot = Zomb::World(Zomb::QueueSlot(It->Id(), 0));
                    Test.TestTrue(TEXT("Attacker stands at its door slot"), FVector::Dist2D(It->Feet(), Slot) <= 15);
                    Observed.bChecked = true;
                }
                else if (Enemy.Tell.Aim != Zomb::Target::Board)
                    Observed = {};
                else if (Observed.DueUs != Enemy.Tell.DueUs)
                    Observed = {MarkUs, Enemy.Tell.DueUs, false};
            }
            MarkUs = State.ElapsedUs;
            if (!Opening[0].bChecked || !Opening[1].bChecked)
                break;
            Test.TestTrue(TEXT("Opening attacks damage the outer board"), State.Boards[0] < 60);
            Test.TestEqual(TEXT("Boards protect the defender"), State.Health, 100);
            Next(Step::Breach, TEXT("the pair breaks both boards"));
            break;

        case Step::Breach:
            if (Mode.Drill().Breached())
                Next(Step::Pursuit, TEXT("a walker enters and hits the defender"));
            break;

        case Step::Pursuit:
            if (State.Health == 100)
                break;
            Test.TestTrue(TEXT("The attacker came through the opening"), Nearest(World, Player)->Feet().X >= 45);
            Tap(Controller, EKeys::Two);
            Next(Step::Axe, TEXT("the axe kills both walkers"));
            break;

        case Step::Axe:
            // Tick stamps hits before advancing the clock, at the previous frame end.
            CheckSwing(State);
            AxeFrameStartUs = AxeFrameEndUs;
            AxeFrameEndUs = State.ElapsedUs;
            if (const auto* Enemy = Nearest(World, Player))
            {
                Controller.SetControlRotation((Enemy->GetActorLocation() + FVector(0, 0, 14) - Player.AimOrigin()).Rotation());
                if (State.Equipped == Zomb::Weapon::Axe && !SwingUs && State.ElapsedUs >= State.NextAttackUs
                    && Mode.Drill().Stamina() >= 25)
                {
                    SwingUs = State.ElapsedUs;
                    Tap(Controller, EKeys::LeftMouseButton);
                }
                break;
            }
            Test.TestTrue(TEXT("Both walkers fell to timed swings"), Hits == 2);
            Send(Controller, EKeys::W, IE_Pressed);
            Next(Step::Walk, TEXT("the defender walks to the staged planks"));
            break;

        case Step::Walk:
        {
            const FVector ToPlank = FVector(130, -130, 0) - Player.Feet();
            Controller.SetControlRotation(FRotator(0, ToPlank.Rotation().Yaw, 0));
            if (ToPlank.Size2D() > 20)
                break;
            Send(Controller, EKeys::W, IE_Released, 0.f);
            Tap(Controller, EKeys::E);
            Next(Step::Take, TEXT("E takes a plank"));
            break;
        }

        case Step::Take:
            if (State.CarriedPlank < 0)
                break;
            MarkUs = State.ElapsedUs;
            Send(Controller, EKeys::E, IE_Pressed);
            Next(Step::Repair, TEXT("holding E at the clear door fits the board"));
            break;

        case Step::Repair:
            if (State.FirstRepairUs < 0)
                break;
            Test.TestTrue(TEXT("Repair takes three seconds"),
                State.FirstRepairUs - MarkUs >= Zomb::Encounter::RepairDurationUs);
            Test.TestTrue(TEXT("Inner board stands and the plank is spent"),
                State.Boards[1] == 60 && State.CarriedPlank < 0);
            Test.TestTrue(TEXT("The new board stops infected"), World.LineTraceTestByChannel(
                FVector(-100, 0, 132), FVector(100, 0, 132), ECC_GameTraceChannel1));
            return true;
        }
        return false;
    }

    static const AZombWalker* Nearest(UWorld& World, const AZombPlayer& Player)
    {
        const AZombWalker* Best = nullptr;
        for (TActorIterator<AZombWalker> It(&World); It; ++It)
            if (!Best || FVector::Dist(It->Feet(), Player.Feet()) < FVector::Dist(Best->Feet(), Player.Feet()))
                Best = *It;
        return Best;
    }

    // SwingUs is read before the click is processed, so contact can only be later.
    void CheckSwing(const Zomb::EncounterState& State)
    {
        if (!SwingUs)
            return;
        for (const auto& Enemy : State.Walkers)
        {
            if (Enemy.LastHitUs < SwingUs)
                continue;
            const auto Delay = Enemy.LastHitUs - SwingUs;
            const auto FrameUs = AxeFrameEndUs - AxeFrameStartUs;
            Test.TestTrue(FString::Printf(TEXT("Axe lands after 175 ms (%lld us)"), static_cast<long long>(Delay)),
                Enemy.LastHitUs == AxeFrameEndUs && Delay >= 175'000 && Delay < 350'000 + FrameUs);
            ++Hits;
            SwingUs = 0;
            return;
        }
        if (State.ElapsedUs > SwingUs + 1'000'000)
            SwingUs = 0; // A miss. Swing again.
    }

    FAutomationTestBase& Test;
    Step Now = Step::Begin;
    const TCHAR* Waiting = TEXT("the game starts");
    uint64 MarkFrame = 0;
    int64 MarkUs = 0;
    struct FOpeningAttack
    {
        int64 StartUs = 0;
        int64 DueUs = -1;
        bool bChecked = false;
    };
    std::array<FOpeningAttack, 2> Opening{};
    int64 AxeFrameStartUs = 0;
    int64 AxeFrameEndUs = 0;
    int64 SwingUs = 0;
    double Mark = 0;
    int32 Hits = 0;
};

// Empties the vestry with key events, cuts a shell reload short with a shot, then
// spends stamina on a sprint and a swing.
class FZombPlaySupplies final : public IAutomationLatentCommand
{
public:
    explicit FZombPlaySupplies(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        auto* World = GameWorld();
        auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
        auto* Player = World ? Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
        auto* Controller = Player ? Cast<APlayerController>(Player->GetController()) : nullptr;
        if (!Test.TestNotNull(TEXT("Game mode"), Mode) || !Test.TestNotNull(TEXT("Player controller"), Controller))
            return true;

        if (GetCurrentRunTime() > 30)
            Test.AddError(FString::Printf(TEXT("Timed out at supply step %d"), Step));
        else if (!Play(*World, *Mode, *Player, *Controller))
            return false;

        Controller->FlushPressedKeys();
        Mode->RestartDrill();
        Test.TestFalse(TEXT("Restart hangs the shotgun back up"), Mode->Drill().State().HasShotgun);
        return true;
    }

private:
    // Each step waits for the last key to act, checks it, then presses the next.
    bool Play(UWorld& World, AZombGameMode& Mode, AZombPlayer& Player, APlayerController& Controller)
    {
        const auto& Run = Mode.Drill();
        const auto& State = Run.State();
        const bool bReady = State.ElapsedUs >= State.NextAttackUs;
        switch (Step)
        {
        case 0:
            Tap(Controller, EKeys::Enter);
            Player.SetActorLocation(Zomb::World(Zomb::Cathedral().Vestry) + FVector(110, 0, 91),
                false, nullptr, ETeleportType::TeleportPhysics);
            Controller.SetControlRotation(FRotator(-10, 180, 0));
            break;
        case 1:
            if (State.ElapsedUs == 0)
                return false;
            Tap(Controller, EKeys::Three);
            Tap(Controller, EKeys::E);
            break;
        case 2:
            if (!State.HasShotgun)
                return false;
            Test.TestTrue(TEXT("The shotgun comes off the wall loaded, before the cache opens"),
                State.Equipped == Zomb::Weapon::Shotgun && State.Shells == 4 && !Run.Claimed(Zomb::Cache::Vestry));
            Tap(Controller, EKeys::E);
            break;
        case 3:
            if (!Run.Claimed(Zomb::Cache::Vestry))
                return false;
            Test.TestTrue(TEXT("The cache adds rounds, shells and two planks"),
                State.Reserve == 36 && State.ShellReserve == 4 &&
                State.Planks[4] == Zomb::PlankState::Staged && State.Planks[5] == Zomb::PlankState::Staged);
            Tap(Controller, EKeys::E);
            break;
        case 4:
            if (State.CarriedPlank < 0)
                return false;
            Test.TestTrue(TEXT("The open cache gives nothing more"), State.Reserve == 36 && State.ShellReserve == 4);
            Tap(Controller, EKeys::LeftMouseButton);
            Tap(Controller, EKeys::Q);
            break;
        case 5:
        {
            if (State.CarriedPlank >= 0)
                return false;
            Test.TestEqual(TEXT("A plank blocks the shotgun"), State.Shells, 4);
            // Stand one of the opening pair 2.5 m down the aisle.
            Controller.SetControlRotation(FRotator(-6, 0, 0));
            for (TActorIterator<AZombWalker> It(&World); It; ++It)
                if (It->Id() == 0)
                    It->SetActorLocation(Player.GetActorLocation() + FVector(250, 0, 0),
                        false, nullptr, ETeleportType::TeleportPhysics);
            Tap(Controller, EKeys::LeftMouseButton);
            break;
        }
        case 6:
            if (State.Shells == 4)
                return false;
            Test.TestTrue(FString::Printf(TEXT("A close blast lands most pellets (%d damage)"), State.Walkers[0].LastDamage),
                State.Walkers[0].Health == 0 && State.Walkers[0].LastDamage >= 150);
            Test.TestEqual(TEXT("The other walker is untouched"), State.Walkers[1].Health, 50);
            break;
        case 7:
        case 8:
            if (!bReady)
                return false;
            Tap(Controller, EKeys::LeftMouseButton);
            break;
        case 9:
            if (State.Shells != 1 || !bReady)
                return false;
            Tap(Controller, EKeys::R);
            break;
        case 10:
            if (State.Shells != 2)
                return false;
            Test.TestTrue(TEXT("The next shell follows"), State.ReloadUntilUs > State.ElapsedUs && State.ShellReserve == 3);
            Tap(Controller, EKeys::LeftMouseButton);
            break;
        case 11:
            if (State.Shells != 1)
                return false;
            Test.TestTrue(TEXT("Firing stops the reload"), State.ReloadUntilUs == 0 && State.ShellReserve == 3);
            MarkUs = State.ElapsedUs;
            break;
        case 12:
            if (State.ElapsedUs < MarkUs + 2 * Zomb::Encounter::ShellDurationUs)
                return false;
            Test.TestTrue(TEXT("No shell arrives later"), State.Shells == 1 && State.ShellReserve == 3);
            Tap(Controller, EKeys::Two);
            Controller.SetControlRotation(FRotator::ZeroRotator);
            Send(Controller, EKeys::W, IE_Pressed);
            Send(Controller, EKeys::LeftShift, IE_Pressed);
            MarkUs = State.ElapsedUs;
            break;
        case 13:
        {
            if (Run.Stamina() > 45)
                return false;
            const auto SprintUs = State.ElapsedUs - MarkUs;
            Test.TestTrue(FString::Printf(TEXT("Sprinting drains 20 stamina a second (%lld us)"), static_cast<long long>(SprintUs)),
                SprintUs >= 2'750'000 && SprintUs < 3'100'000);
            Send(Controller, EKeys::W, IE_Released, 0.f);
            Send(Controller, EKeys::LeftShift, IE_Released, 0.f);
            Tap(Controller, EKeys::LeftMouseButton);
            MarkStamina = Run.Stamina();
            break;
        }
        case 14:
        {
            if (bReady)
                return false;
            // The cost lands with the blow, after a moment of rest.
            const double Spent = MarkStamina - Run.Stamina();
            Test.TestTrue(FString::Printf(TEXT("A swing costs 25 stamina (%.1f after rest)"), Spent), Spent > 15 && Spent <= 25);
            return true;
        }
        }
        ++Step;
        return false;
    }

    FAutomationTestBase& Test;
    int32 Step = 0;
    int64 MarkUs = 0;
    double MarkStamina = 0;
};

// Plays from the first bell to dawn. The defender stands in the nave, aims by itself and
// is moved to supplies and doors, so this says nothing about difficulty. With bEvade it
// never fires and keeps away instead, so everyone who ever arrives is alive at dawn.
// Fixed 60 Hz steps run as fast as the machine allows and never skip a frame.
// Fires one real blast down the open nave at each range.
class FZombShotgunRanges final : public IAutomationLatentCommand
{
public:
    explicit FZombShotgunRanges(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        auto* World = GameWorld();
        auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
        auto* Player = World ? Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
        auto* Controller = Player ? Cast<APlayerController>(Player->GetController()) : nullptr;
        if (!Test.TestNotNull(TEXT("Game mode"), Mode) || !Test.TestNotNull(TEXT("Player controller"), Controller))
            return true;
        if (GetCurrentRunTime() > 30)
        {
            Test.AddError(FString::Printf(TEXT("Timed out at range %d step %d"), Shot, Step));
            Mode->RestartDrill();
            return true;
        }

        const auto& State = Mode->Drill().State();
        switch (Step)
        {
        case 0: // Each range starts fresh and takes the shotgun off the wall.
            Mode->RestartDrill();
            Tap(*Controller, EKeys::Enter);
            Player->SetActorLocation(Zomb::World(Zomb::Cathedral().Vestry) + FVector(110, 0, 91),
                false, nullptr, ETeleportType::TeleportPhysics);
            Controller->SetControlRotation(FRotator(-10, 180, 0));
            break;
        case 1:
            if (State.ElapsedUs == 0)
                return false;
            Tap(*Controller, EKeys::E);
            break;
        case 2:
        {
            if (!State.HasShotgun || State.Equipped != Zomb::Weapon::Shotgun)
                return false;
            Player->SetActorLocation({275, 0, 91}, false, nullptr, ETeleportType::TeleportPhysics);
            AZombWalker* Target = nullptr;
            for (TActorIterator<AZombWalker> It(World); It; ++It)
                if (It->Id() == 0)
                    Target = *It;
            if (!Target)
                return false;
            Target->SetActorLocationAndRotation(
                FVector(275 + Ranges[Shot].Distance, 0, Player->GetActorLocation().Z),
                FRotator(0, 180, 0), false, nullptr, ETeleportType::TeleportPhysics);
            const FVector Chest = Target->GetActorLocation() + FVector(0, 0, 20);
            Controller->SetControlRotation((Chest - Player->AimOrigin()).Rotation());
            break;
        }
        case 3:
            Tap(*Controller, EKeys::LeftMouseButton);
            break;
        default:
        {
            if (State.Shells == 4)
                return false;
            const auto& Range = Ranges[Shot];
            const int32 Damage = State.Walkers[0].LastHitUs >= 0 ? State.Walkers[0].LastDamage : 0;
            Test.TestTrue(FString::Printf(TEXT("Blast at %.0f cm does %d to %d, got %d"),
                Range.Distance, Range.Least, Range.Most, Damage), Damage >= Range.Least && Damage <= Range.Most);
            if (++Shot == UE_ARRAY_COUNT(Ranges))
            {
                Controller->FlushPressedKeys();
                Mode->RestartDrill();
                return true;
            }
            Step = 0;
            return false;
        }
        }
        ++Step;
        return false;
    }

private:
    struct FRange
    {
        double Distance;
        int32 Least, Most; // A pistol shot does 25, or 50 to the head.
    };
    static constexpr FRange Ranges[] = {{90, 200, 200}, {250, 175, 200},
        {600, 175, 200}, {1200, 50, 150}, {1800, 25, 100}};
    FAutomationTestBase& Test;
    int32 Shot = 0;
    int32 Step = 0;
};

class FZombFullSiege : public IAutomationLatentCommand
{
public:
    FZombFullSiege(FAutomationTestBase& InTest, uint32 InSeed, bool bInEvade = false)
        : Test(InTest), Seed(InSeed), bEvade(bInEvade) {}

    bool Update() override
    {
        auto* World = GameWorld();
        auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
        auto* Player = World ? Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
        if (!Test.TestNotNull(TEXT("Game mode"), Mode) || !Test.TestNotNull(TEXT("Defender"), Player))
            return true;

        if (bEnded)
            return CheckReset(World, Mode);
        const auto& State = Mode->Drill().State();
        if (Mode->Preparing())
        {
            FApp::SetFixedDeltaTime(1.0 / 60);
            FApp::SetUseFixedTimeStep(true);
            Mode->StartSiege(Zomb::PlanSiege(Seed));
            Place(*Player, Zomb::World(Zomb::Cathedral().Breaker) - FVector(110, 0, 0));
            Mode->Use();
            Test.TestTrue(TEXT("Breaker cache opens in wave one"), Mode->Drill().Claimed(Zomb::Cache::Breaker));
            Place(*Player, Home);
            return false;
        }

        Observe(*World, *Mode);
        if (State.Result == Zomb::Outcome::Running && GetCurrentRunTime() < 120)
        {
            if (bEvade)
                Evade(*World, *Player);
            else
                Defend(*World, *Mode, *Player);
            return false;
        }

        FApp::SetUseFixedTimeStep(false);
        Test.TestTrue(FString::Printf(TEXT("Dawn at 550 s (t=%.3f, wave %d, health %d, %d rounds, %d shells)"),
            State.ElapsedUs / 1e6, Mode->Drill().WaveIndex() + 1, State.Health, State.Loaded + State.Reserve,
            State.Shells + State.ShellReserve),
            State.Result == Zomb::Outcome::Dawn && State.ElapsedUs == Zomb::Encounter::DawnUs && State.Health > 0);
        Test.TestEqual(TEXT("Every attacker entered the world"), Seen.Num(), static_cast<int32>(Zomb::WalkerCount));
        Test.TestEqual(TEXT("Four lulls"), Lulls, 4);
        if (bEvade)
            Test.TestEqual(TEXT("Everyone is still alive at dawn"), MostAlive, static_cast<int32>(Zomb::WalkerCount));
        else
            Test.TestTrue(TEXT("A plank staged in wave one was fitted after the second bell"), bCachePlankFitted);
        UE_LOG(LogTemp, Display, TEXT("Zomb full siege: seed %u, health %d, most alive %d, %.0f s of wall time"),
            Seed, State.Health, MostAlive, GetCurrentRunTime());

        // One press of T is enough once the siege is over.
        Tap(*CastChecked<APlayerController>(Player->GetController()), EKeys::T);
        bEnded = true;
        return false;
    }

protected:
    // The key lands on the next frame.
    bool CheckReset(UWorld* World, AZombGameMode* Mode)
    {
        const auto& State = Mode->Drill().State();
        const Zomb::Encounter Fresh;
        const auto& Clean = Fresh.State();
        Test.TestTrue(TEXT("Restart returns to the start screen"), Mode->Preparing() && State.ElapsedUs == 0 &&
            State.Result == Zomb::Outcome::Running && Mode->Drill().WaveIndex() == 0 && Mode->BellCaption().IsEmpty());
        Test.TestTrue(TEXT("Restart restores health, boards and supplies"), State.Health == Clean.Health &&
            State.Boards == Clean.Boards && State.SideBoards == Clean.SideBoards && State.Planks == Clean.Planks &&
            State.Loaded == Clean.Loaded && State.Reserve == Clean.Reserve && !State.HasShotgun);
        Test.TestTrue(TEXT("Restart clears the cathedral"), !TActorIterator<AZombWalker>(World));
        Test.TestTrue(TEXT("Restart moves the cache planks back"),
            Mode->Scene()->PlankLocation(2).Equals(PlankHome(0), 1) && Mode->Scene()->PlankLocation(3).Equals(PlankHome(1), 1));
        Mode->StartSiege(Zomb::PlanSiege(51), 4);
        Test.TestFalse(TEXT("Wave five starts dark"), Mode->LightsOn());
        Test.TestTrue(TEXT("Wave five can start on its own"), State.ElapsedUs == 4 * Zomb::Encounter::WaveUs &&
            Mode->BellCaption() == TEXT("BELL   /   WEST DOORS + SIDE GATE   /   BRUTE"));
        Mode->RestartDrill();
        return true;
    }

    static FVector PlankHome(int32 Index)
    {
        return Zomb::World(Zomb::Cathedral().BreakerPlanks[Index]) + FVector(0, 0, 4);
    }

    static void Place(AZombPlayer& Player, FVector Feet)
    {
        Player.SetActorLocation(Feet + FVector(0, 0, 91), false, nullptr, ETeleportType::TeleportPhysics);
    }

    void Observe(UWorld& World, AZombGameMode& Mode)
    {
        const auto& Run = Mode.Drill();
        const auto& State = Run.State();
        int32 Alive = 0;
        for (TActorIterator<AZombWalker> It(&World); It; ++It, ++Alive)
        {
            if (Seen.Contains(It->Id()))
                continue;
            Seen.Add(It->Id());
            const bool bWest = State.Walkers[It->Id()].Door == Zomb::Entrance::West;
            Test.TestTrue(TEXT("Attackers arrive outside their own entrance"),
                bWest ? It->Feet().X < -400 : It->Feet().X > Zomb::Cathedral().SideGate.X + 400);
        }
        MostAlive = FMath::Max(MostAlive, Alive);
        if (Run.Lull() && !bLull && State.Result == Zomb::Outcome::Running)
        {
            Test.TestEqual(TEXT("Power stays out across bells without a reset"), Mode.LightsOn(), Run.WaveIndex() < 2);
            constexpr int32 Arrived[] = {6, 14, 24, 33};
            Test.TestEqual(TEXT("Arrivals by the lull"), Seen.Num(), Arrived[Lulls]);
            Test.TestEqual(TEXT("The lull names the next pressure point"), Mode.BellCaption(), FString(Lulls < 2 ?
                TEXT("NEXT   /   WEST DOORS + SIDE GATE") : TEXT("NEXT   /   WEST DOORS + SIDE GATE   /   BRUTE")));
            if (bEvade)
                Test.TestEqual(TEXT("Everyone lives on into the lull"), Alive, Arrived[Lulls]);
            ++Lulls;
        }
        bLull = Run.Lull();
        if (Run.WaveIndex() == 1 && Wave == 0)
            for (int32 I = 0; I < 2; ++I)
                Test.TestTrue(TEXT("Cache planks wait in place across the second bell"),
                    State.Planks[2 + I] == Zomb::PlankState::Staged && Mode.Scene()->PlankLocation(2 + I).Equals(PlankHome(I), 1));
        Wave = Run.WaveIndex();
        bCachePlankFitted |= Wave > 0 && State.Planks[2] == Zomb::PlankState::Used;
    }

    // Move to whichever spot is farthest from the crowd before anyone comes close.
    static void Evade(UWorld& World, AZombPlayer& Player)
    {
        const auto Gap = [&World](FVector Feet)
        {
            double Nearest = UE_DOUBLE_BIG_NUMBER;
            for (TActorIterator<AZombWalker> It(&World); It; ++It)
                Nearest = FMath::Min(Nearest, FVector::Dist(It->Feet(), Feet));
            return Nearest;
        };
        if (Gap(Player.Feet()) > 450)
            return;
        const FVector Spots[] = {{1200, 0, 0}, {400, 0, 0}, {2000, 0, 0}, {600, 740, 0}, {1800, 740, 0},
            {400, 660, 500}, {1200, 660, 500}, {2000, 660, 500}};
        FVector Best = Spots[0];
        for (const FVector& Spot : Spots)
            if (Gap(Spot) > Gap(Best))
                Best = Spot;
        Place(Player, Best);
    }

    void Defend(UWorld& World, AZombGameMode& Mode, AZombPlayer& Player)
    {
        const auto& State = Mode.Drill().State();
        const AZombWalker* Mark = nullptr;
        FVector Head;
        double Best = UE_DOUBLE_BIG_NUMBER;
        bool bAlive = false;
        for (TActorIterator<AZombWalker> It(&World); It; ++It)
        {
            bAlive = true;
            const FVector Spot = It->GetActorLocation() + It->GetActorForwardVector() * 7 +
                FVector(0, 0, 65 * Zomb::Stats(State.Walkers[It->Id()].Kind).HalfHeight / 88);
            FHitResult Hit;
            const FCollisionQueryParams Query(SCENE_QUERY_STAT(ZombAim), false, &Player);
            const double Range = FVector::Dist(Spot, Player.AimOrigin());
            if (Range < Best && World.LineTraceSingleByChannel(Hit, Player.AimOrigin(), Spot, ECC_Visibility, Query)
                && Hit.GetActor() == *It)
            {
                Best = Range;
                Mark = *It;
                Head = Spot;
            }
        }
        if (Mark)
            Shoot(Mode, Player, Head, Best);
        else if (!bAlive)
            Refit(Mode, Player);
        else if (State.CarriedPlank < 0)
            Place(Player, Home);
    }

    void Shoot(AZombGameMode& Mode, AZombPlayer& Player, FVector Head, double Range)
    {
        const auto& State = Mode.Drill().State();
        if (State.CarriedPlank >= 0)
            Mode.Release();
        if (State.ReloadUntilUs || State.ElapsedUs < NextShotUs)
            return;
        if (State.Loaded + State.Reserve > 0)
            Mode.EquipPistol();
        else if (State.HasShotgun && State.CarriedPlank < 0 && Range < 450)
            Mode.EquipShotgun();
        Player.GetController()->SetControlRotation((Head - Player.AimOrigin()).Rotation());
        const bool bPistol = State.Equipped == Zomb::Weapon::Pistol;
        if (bPistol ? State.Loaded == 0 : State.Shells == 0)
            Mode.Reload();
        else
            Mode.Attack();
        NextShotUs = State.ElapsedUs + 700'000;
    }

    // With nobody left alive, stock up, then take a plank to a door that lost a board.
    void Refit(AZombGameMode& Mode, AZombPlayer& Player)
    {
        const auto& State = Mode.Drill().State();
        const auto& Plan = Zomb::Cathedral();
        const bool bWestGap = State.Boards[0] == 0;
        if (State.CarriedPlank >= 0)
        {
            if (State.RepairUs > 0)
                return;
            Place(Player, bWestGap ? FVector(130, 0, 0) : Zomb::World(Plan.SideGate) - FVector(130, 0, 0));
            Mode.Use();
            return;
        }
        // Stock up in the first quiet moment of wave two.
        if (Wave > 0 && !Mode.Drill().Claimed(Zomb::Cache::Vestry))
        {
            Place(Player, Zomb::World(Plan.Vestry) + FVector(110, 0, 0));
            Mode.Use(); // Shotgun
            Mode.Use(); // Cache
            return;
        }
        if (!bWestGap && State.SideBoards[0] > 0)
        {
            Place(Player, Home);
            return;
        }
        // From wave two, spend the planks staged beside the breaker in wave one first.
        for (int32 Offset = 0; Offset < 6; ++Offset)
        {
            const int32 Id = (Offset + (Wave > 0 ? 2 : 0)) % 6;
            if (State.Planks[Id] != Zomb::PlankState::Staged)
                continue;
            const FVector Plank = Mode.Scene()->PlankLocation(Id);
            Place(Player, {Plank.X + (Plank.X < 1200 ? 90 : -90), Plank.Y, 0});
            Mode.Use();
            return;
        }
    }

    const FVector Home{1200, 0, 0};
    FAutomationTestBase& Test;
    const uint32 Seed;
    const bool bEvade;
    TSet<int32> Seen;
    int32 MostAlive = 0;
    int32 Lulls = 0;
    int32 Wave = 0;
    int64 NextShotUs = 0;
    bool bLull = false;
    bool bCachePlankFitted = false;
    bool bEnded = false;
};

// Holds wave one and its lull in real time, reports frame times and memory, then
// captures both starting weapons and the pause screen. Meant for the packaged app.
class FZombPackagedWave final : public FZombFullSiege
{
public:
    explicit FZombPackagedWave(FAutomationTestBase& InTest) : FZombFullSiege(InTest, 51) {}

    bool Update() override
    {
        auto* World = GameWorld();
        auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
        auto* Player = World ? Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
        if (!Test.TestNotNull(TEXT("Game mode"), Mode) || !Test.TestNotNull(TEXT("Defender"), Player))
            return true;
        auto& Controller = *CastChecked<APlayerController>(Player->GetController());
        const auto& State = Mode->Drill().State();
        if (Mode->Active() && Mode->Drill().WaveIndex() == 0)
        {
            int32 Alive = 0;
            for (TActorIterator<AZombWalker> It(World); It; ++It, ++Alive)
                Seen.Add(It->Id());
            Profile.Tick(FPlatformTime::Seconds(), Alive);
            Profile.ObserveMemory(FPlatformMemory::GetStats().UsedPhysical);
            // Sweep the view between shots so the timing covers the whole nave.
            Player->AddControllerYawInput(World->GetDeltaSeconds() * 20);
            Defend(*World, *Mode, *Player);
            return false;
        }
        // Let the scene settle, and leave time for each key and capture.
        if (GetCurrentRunTime() < NextStep)
            return false;
        NextStep = GetCurrentRunTime() + 1.5;
        switch (Step++)
        {
        case 0:
            Mode->CaptureView();
            break;
        case 1:
            Test.TestTrue(TEXT("Opens on the siege"), Mode->Preparing());
            Tap(Controller, EKeys::Enter);
            break;
        case 2:
            Report(*Mode);
            Controller.SetControlRotation(FRotator(0, 180, 0));
            Tap(Controller, EKeys::One);
            break;
        case 3:
            Mode->CaptureView();
            break;
        case 4:
            Tap(Controller, EKeys::Two);
            break;
        case 5:
            Mode->CaptureView();
            break;
        case 6:
            Tap(Controller, EKeys::Escape);
            break;
        case 7:
            Test.TestTrue(TEXT("Escape pauses"), UGameplayStatics::IsGamePaused(World) && !Mode->Preparing());
            Mode->CaptureView();
            break;
        default:
            Test.TestTrue(TEXT("Survived wave one"), State.Result == Zomb::Outcome::Running);
            return true;
        }
        return false;
    }

private:
    void Report(const AZombGameMode& Mode)
    {
        Test.TestTrue(TEXT("Reached wave two"), Mode.Active() && Mode.Drill().WaveIndex() == 1);
        Test.TestEqual(TEXT("All of wave one arrived"), Seen.Num(), 6);
        int32 Sounds = 0, Playing = 0;
        for (TObjectIterator<USoundWave> It; It; ++It)
            Sounds += It->GetPathName().StartsWith(TEXT("/Game/Audio/Drill/"));
        for (TObjectIterator<UAudioComponent> It; It; ++It)
            Playing += It->IsPlaying();
        Test.TestEqual(TEXT("Every sound loaded"), Sounds, static_cast<int32>(Zomb::Cue::Count));
        Test.TestTrue(TEXT("Sounds are playing"), Playing > 0);
        Profile.Finish();
        UE_LOG(LogTemp, Display, TEXT("Zomb packaged wave n=%d p50=%.3f p95=%.3f p99=%.3f ms ")
            TEXT("max memory=%.1f MiB peak walkers=%d health=%d sounds=%d playing=%d"),
            static_cast<int32>(Profile.Samples()), Profile.Percentile(50), Profile.Percentile(95),
            Profile.Percentile(99), Profile.MaxResidentBytes() / 1048576.0, Profile.PeakEnemies(),
            Mode.Drill().State().Health, Sounds, Playing);
    }

    Zomb::DrillProfile Profile;
    double NextStep = 10;
    int32 Step = 0;
};

// Pauses and resumes with Escape, then quits through the question. The app closes,
// so the only verdict in the log is a failure.
class FZombPackagedQuit final : public IAutomationLatentCommand
{
public:
    explicit FZombPackagedQuit(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        auto* World = GameWorld();
        auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
        auto* Controller = World ? World->GetFirstPlayerController() : nullptr;
        if (!Test.TestNotNull(TEXT("Game mode"), Mode) || !Test.TestNotNull(TEXT("Player controller"), Controller))
            return true;
        // Capture the pause screen and the question a second before the next key.
        if (Step >= 4 && Captured < Step && GetCurrentRunTime() > 2 * Step + 1)
        {
            Captured = Step;
            Mode->CaptureView();
        }
        if (GetCurrentRunTime() < 2 * (Step + 1))
            return false;
        const FKey Keys[] = {EKeys::Enter, EKeys::Escape, EKeys::Escape, EKeys::Escape, EKeys::Q, EKeys::Enter};
        const bool bPaused = UGameplayStatics::IsGamePaused(World);
        if (Step == UE_ARRAY_COUNT(Keys))
            Test.AddError(TEXT("Enter did not quit"));
        else if (Step > 0 && !Test.TestEqual(TEXT("Escape pauses and resumes"), bPaused, Step != 1 && Step != 3))
            return true;
        else if (!Test.TestEqual(TEXT("Only Q asks to quit"), Mode->ConfirmingQuit(), Step == 5))
            return true;
        if (Step == UE_ARRAY_COUNT(Keys))
            return true;
        UE_LOG(LogTemp, Display, TEXT("Zomb quit test step %d, paused %d, asking %d, next key %s"), Step, bPaused,
            Mode->ConfirmingQuit(), *Keys[Step].ToString());
        Tap(*Controller, Keys[Step++]);
        return false;
    }

private:
    FAutomationTestBase& Test;
    int32 Step = 0, Captured = 0;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombWorldSmoke, "Zomb.Greybox.World",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombWorldSmoke::RunTest(const FString& Parameters)
{
    UWorld* World = GameWorld();
    if (!TestNotNull(TEXT("Start the game with -game"), World))
        return false;

    auto* Mode = World->GetAuthGameMode<AZombGameMode>();
    auto* Player = Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0));
    if (!TestNotNull(TEXT("Game mode"), Mode) || !TestNotNull(TEXT("Defender"), Player) ||
        !TestNotNull(TEXT("Cathedral"), Mode->Scene()) || !TestTrue(TEXT("Fresh drill"), Mode->Preparing()))
        return false;

    const auto& Plan = Zomb::Cathedral();
    TestTrue(TEXT("Spawn feet at west"), Player->Feet().Equals(Zomb::World(Plan.PlayerStart), 5.f));
    TestTrue(TEXT("Facing the doors"), Player->GetControlRotation().Vector().X < -0.99);
    TestTrue(TEXT("Floor blocks movement"), World->LineTraceTestByObjectType(Player->AimOrigin(),
        Player->Feet() - FVector(0, 0, 15), FCollisionObjectQueryParams(ECC_WorldStatic)));
    // Check the chipped block and both sides of each pier at player height.
    for (double X : {180., 550., 650., 1150., 1250., 1750., 1850.})
        for (ECollisionChannel Channel : {ECC_Pawn, ECC_Visibility, ECC_GameTraceChannel1})
        {
            FHitResult Hit;
            const bool bHit = World->LineTraceSingleByChannel(Hit, {X, -460, 140}, {X, -520, 140}, Channel);
            TestTrue(FString::Printf(TEXT("Nave wall blocks channel %d at X %.0f"), int32(Channel), X),
                     bHit && FMath::IsNearlyEqual(Hit.ImpactPoint.Y, -480., .1));
        }
    for (const auto& Link : Plan.Edges)
    {
        const auto A = Plan.Nodes[static_cast<std::size_t>(Link.From)];
        const auto B = Plan.Nodes[static_cast<std::size_t>(Link.To)];
        TestTrue(FString::Printf(TEXT("Clear static edge %d - %d"), Link.From, Link.To),
            AZombWalker::ClearPath(*World, A, B) && AZombWalker::ClearPath(*World, B, A));
    }

    // Stand at player clearance from the nave wall. The brute must still
    // approach even though its own capsule cannot occupy the goal.
    auto* Heavy = World->SpawnActor<AZombWalker>(FVector(900, -100, 102), FRotator::ZeroRotator);
    if (!TestNotNull(TEXT("Brute in nave"), Heavy))
        return false;
    Heavy->Assemble(*Mode->Scene(), 0, Zomb::EnemyKind::Brute);
    Zomb::Encounter WallRun;
    WallRun.Restart({Zomb::Spawn(Zomb::Entrance::West, Zomb::EnemyKind::Brute)});
    const FVector WallGoal(900, -445, 0);
    TestFalse(TEXT("Too tight for brute"), AZombWalker::ClearPath(*World,
        Zomb::Position(Heavy->Feet()), Zomb::Position(WallGoal)));
    TestTrue(TEXT("Room for player"), AZombWalker::ClearPath(*World,
        Zomb::Position(Heavy->Feet()), Zomb::Position(WallGoal), 33));
    Heavy->Pursue(WallRun, Zomb::Routes(Plan), WallGoal, 0);
    TestTrue(TEXT("Pursue player against wall"), Heavy->ConsumeMovementInputVector().Y < 0);
    Heavy->Destroy();

    TArray<UPointLightComponent*> Lamps;
    Mode->Scene()->GetComponents(Lamps);
    const auto CheckLights = [&](bool bPowered)
    {
        int32 Visible = 0;
        for (auto* Light : Lamps)
        {
            if (!Light->IsVisible())
                continue;
            ++Visible;
            if (!bPowered && !Light->IsA<USpotLightComponent>())
                TestTrue(TEXT("Full emergency coverage"), Light->AttenuationRadius == Zomb::Lamp::EmergencyRadius &&
                         Light->LightFalloffExponent == 2.f);
        }
        // Power runs ten work lamps beside the stair, gallery and exterior lights.
        // An outage runs all eleven emergency lamps, two shafts, the breaker and vestry lamps.
        TestEqual(TEXT("Visible cathedral lights"), Visible, bPowered ? 16 : 15);
        for (const auto& Lamp : Plan.Lamps)
            for (auto* Light : Lamps)
                if (!Lamp.IsEmergency() && Zomb::World(Lamp.Center).Equals(Light->GetRelativeLocation(), 1))
                    TestEqual(TEXT("Work lamp follows the power"), Light->IsVisible(), bPowered);
    };
    CheckLights(true);
    Mode->ToggleLights();
    CheckLights(false);
    Mode->ToggleLights();
    CheckLights(true);

    // Exercise the actual collision components, including visibility at
    // board height. The grille must never admit the player.
    const FVector Outside(-100, 0, 132), Inside(100, 0, 132);
    auto Blocked = [&](ECollisionChannel Channel)
    {
        return World->LineTraceTestByChannel(Outside, Inside, Channel);
    };
    for (const auto Door : {Plan.WestDoor, Plan.SideGate})
        for (const double Height : {74., 132.})
        {
            const FVector Center = Zomb::World(Door) + FVector(0, 0, Height);
            for (const double Sign : {-1., 1.})
            {
                FHitResult Hit;
                TestTrue(TEXT("Board has query collision"), World->LineTraceSingleByChannel(Hit,
                    Center + FVector(Sign * 30, 0, 0), Center, ECC_Visibility));
                TestTrue(TEXT("Board face is 2.5 cm from centre"),
                    FMath::IsNearlyEqual(Hit.ImpactPoint.X - Center.X, Sign * 2.5, .05));
            }
        }
    auto Damaged = Mode->Drill().State();
    Damaged.Boards[0] = 30;
    Mode->Scene()->Sync(Damaged);
    TestTrue(TEXT("Torn board intercepts shots"), Blocked(ECC_Visibility));
    // The hit area must sag with both halves of each board.
    Damaged.Boards = {30, 30};
    const auto CheckSag = [&](bool bSagging)
    {
        const auto Struck = [&](double Y, double Z)
        {
            return World->LineTraceTestByChannel({100, Y, Z}, {-100, Y, Z}, ECC_Visibility);
        };
        for (int32 I = 0; I < 2; ++I)
        {
            const double Height = I == 0 ? 132 : 74;
            for (const double Y : {0., I == 0 ? -60. : 60.})
            {
                TestEqual(TEXT("Wood below the old lower edge"), Struck(Y, Height - 26), bSagging);
                TestEqual(TEXT("Wood at the old upper edge"), Struck(Y, Height + 18), !bSagging);
            }
        }
    };
    Mode->Scene()->Sync(Damaged);
    CheckSag(true);
    Mode->Scene()->Sync(Mode->Drill().State());
    CheckSag(false);
    // Keep the same collision components across all cycles. The first plank
    // must stop a full walker capsule even with the upper board still absent.
    const Zomb::Routes Paths(Plan);
    for (auto Door : {Zomb::Entrance::West, Zomb::Entrance::Side})
    {
        const FVector Base = Zomb::World(Door == Zomb::Entrance::West ? Plan.WestDoor : Plan.SideGate);
        const auto CanEnter = [&]()
        {
            const FVector Lift(0, 62, 91); // Sweep the lane opposite the waiting walker.
            return !World->SweepTestByChannel(Base + Lift - FVector(100, 0, 0), Base + Lift + FVector(100, 0, 0),
                FQuat::Identity, ECC_GameTraceChannel1, FCollisionShape::MakeCapsule(34, 88));
        };
        const FVector Slot = Zomb::World(Zomb::QueueSlot(0, 0, Door)) + FVector(0, 0, 91);
        auto* Waiting = World->SpawnActor<AZombWalker>(Slot, FRotator::ZeroRotator);
        if (!TestNotNull(TEXT("Waiting walker"), Waiting))
            return false;
        Waiting->Assemble(*Mode->Scene(), 0);
        Zomb::Encounter Cycle;
        for (int32 Pass = 0; Pass < 10; ++Pass)
        {
            Cycle.Restart({Door});
            Cycle.Advance(17'000'000, {}, {Zomb::Target::Board});
            Mode->Scene()->Sync(Cycle.State());
            Waiting->Pursue(Cycle, Paths, Player->Feet(), 0);
            TestTrue(TEXT("Waiting walker heads inward on breach"),
                Waiting->ConsumeMovementInputVector().X * (Base.X - Slot.X) > 0);
            TestTrue(TEXT("Infected can enter"), CanEnter());
            TestFalse(TEXT("No invisible board"), World->LineTraceTestByChannel(Base + Outside, Base + Inside, ECC_Visibility));
            TestTrue(TEXT("Player stays inside"), World->LineTraceTestByChannel(Base + Outside, Base + Inside, ECC_Pawn));
            Waiting->SetActorLocation(Zomb::World(Zomb::QueueSlot(0, 1, Door)) + FVector(0, 0, 91));
            const bool bClear = !Zomb::OccupiesDoor(Zomb::Position(Waiting->Feet()), Door);
            Cycle.PickUp(0);
            Cycle.Advance(Zomb::Encounter::RepairDurationUs, {true, true, bClear, false, Door});
            Mode->Scene()->Sync(Cycle.State());
            TestFalse(TEXT("Inner board stops infected"), CanEnter());
            Waiting->SetActorLocation(Slot);
            TestTrue(TEXT("Walker switches back to attacking the board"),
                Waiting->Pursue(Cycle, Paths, Player->Feet(), 0) == Zomb::Target::Board);
            Mode->Scene()->Sync(Mode->Drill().State());
            TestTrue(TEXT("Restored board intercepts shots"),
                World->LineTraceTestByChannel(Base + Outside, Base + Inside, ECC_Visibility));
        }
        Waiting->Destroy();
    }

    // Break and refit the west doors until all six planks are gone.
    Zomb::Encounter Stock;
    const auto Advice = [&]() { return AZombGameMode::Objective(Stock); };
    const auto Break = [&]()
    {
        for (int32 Hit = 0; Hit < 6; ++Hit)
        {
            Stock.AttackBoard(0);
            Stock.Advance(Zomb::Encounter::WalkerCooldownUs);
        }
    };
    const auto Fit = [&](int32 Id)
    {
        Stock.PickUp(Id);
        Stock.Advance(Zomb::Encounter::RepairDurationUs, {true, true, true});
        TestEqual(TEXT("Fitted boards need nothing"), Advice(), FString(TEXT("Hold both entrances until dawn")));
        Break();
    };
    Break();
    TestEqual(TEXT("Staged planks"), Advice(), FString(TEXT("Take a plank and refit the west doors")));
    Fit(0);
    Fit(1);
    TestEqual(TEXT("Both caches closed"), Advice(), FString(TEXT("Open the breaker or vestry cache for more planks")));
    Zomb::Encounter Other = Stock;
    Stock.Claim(Zomb::Cache::Vestry);
    Fit(4);
    Fit(5);
    TestEqual(TEXT("Breaker cache closed"), Advice(), FString(TEXT("Open the breaker cache for more planks")));
    Swap(Stock, Other);
    Stock.Claim(Zomb::Cache::Breaker);
    Fit(2);
    Fit(3);
    TestEqual(TEXT("Vestry cache closed"), Advice(), FString(TEXT("Open the vestry cache for more planks")));
    Stock.Claim(Zomb::Cache::Vestry);
    Fit(4);
    Fit(5);
    TestEqual(TEXT("No planks with a board missing"), Advice(), FString(TEXT("No planks left. Survive until dawn")));
    Break();
    TestTrue(TEXT("No planks with the doors open"), Stock.Breached() &&
        Advice() == TEXT("No planks left. Survive until dawn"));

    Mode->StartDrill();
    int32 Living = 0;
    for (TActorIterator<AZombWalker> It(World); It; ++It)
    {
        ++Living;
        TestTrue(TEXT("Spawn outside"), It->Feet().X < 0);
    }
    TestEqual(TEXT("Opening pair"), Living, 2);
    Mode->Attack();
    TestEqual(TEXT("Pistol spent one round"), Mode->Drill().State().Loaded, 11);
    Mode->RestartDrill();
    TestTrue(TEXT("Ready after restart"), Mode->Preparing());
    TestEqual(TEXT("Reset ammunition"), Mode->Drill().State().Loaded, 12);
    TestTrue(TEXT("Reset time"), Mode->Drill().State().ElapsedUs == 0);
    return !HasAnyErrors();
}

// Start one walker per entrance. Move the defender between test positions
// while the attackers move, hit, breach and pursue on real game frames.
DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FZombBothEntrances, FAutomationTestBase*, Test);

bool FZombBothEntrances::Update()
{
    auto* World = GameWorld();
    auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
    auto* Player = World ? Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
    if (!Test->TestNotNull(TEXT("Game mode"), Mode) || !Test->TestNotNull(TEXT("Defender"), Player))
        return true;
    const auto& State = Mode->Drill().State();
    const double GateX = Zomb::Cathedral().SideGate.X;
    if (GetCurrentRunTime() > 60 || State.ElapsedUs > 35'000'000)
        Test->AddError(TEXT("Timed out waiting for both attackers to enter and the side repair to finish"));
    else if (Mode->Preparing())
    {
        Mode->StartSiege({Zomb::Entrance::West, Zomb::Entrance::Side});
        Player->SetActorLocation({112, -130, 91});
        Mode->Use();
        Test->TestEqual(TEXT("Picked up west plank"), State.CarriedPlank, 0);
        Player->SetActorLocation({GateX - 160, 0, 91});
        return false;
    }
    else if (State.FirstRepairUs >= 0)
    {
        Test->TestTrue(TEXT("Side repair leaves west open"),
            State.SideBoards[1] == 60 && Mode->Drill().Breached() && State.CarriedPlank == -1);
    }
    else
    {
        if (State.SideBoards[0] == 0 && State.SideBoards[1] > 0 && Player->Feet().X > GateX - 200)
        {
            Test->TestEqual(TEXT("Occupied threshold prompt"), Mode->Prompt(), FString(TEXT("Clear the threshold first")));
            Mode->Use();
            Test->TestTrue(TEXT("Blocked repair keeps the plank"), State.Planks[0] == Zomb::PlankState::Carried);
            Player->SetActorLocation({GateX / 2, 0, 91});
        }
        if (Mode->Drill().Breached() && Mode->Drill().Breached(Zomb::Entrance::Side) && State.RepairUs == 0)
        {
            int32 Inside = 0;
            for (TActorIterator<AZombWalker> It(World); It; ++It)
                if (!It->IsOutside() && It->Feet().X > 750 && It->Feet().X < GateX - 750)
                    ++Inside;
            if (Inside == 2)
            {
                Player->SetActorLocation({GateX - 160, 0, 91});
                Mode->Use();
            }
        }
        return false;
    }
    Mode->RestartDrill();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombEntrancesSmoke, "Zomb.Greybox.Entrances",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombEntrancesSmoke::RunTest(const FString& Parameters)
{
    AddCommand(new FZombBothEntrances(this));
    return true;
}

// Drive the character into each obstacle at speed. Walk away after landing
// to catch capsule perches and snags as well as outright escapes.
class FZombJumpRoutes final : public IAutomationLatentCommand
{
public:
    explicit FZombJumpRoutes(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        auto* World = GameWorld();
        auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
        auto* Player = Mode ? Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
        if (!Test.TestNotNull(TEXT("Defender"), Player))
            return true;
        auto& Controller = *CastChecked<APlayerController>(Player->GetController());
        auto& Movement = *Player->GetCharacterMovement();
        if (bAwaitingHit && Mode->Drill().State().Health == 100 && GetCurrentRunTime() < 45)
            return false;
        if (GetCurrentRunTime() > 50 || Index == UE_ARRAY_COUNT(Routes))
        {
            Test.TestTrue(TEXT("Walker reaches landing site and attacks"), Mode->Drill().State().Health < 100);
            Test.TestEqual(TEXT("All jump routes completed"), Index, int32(UE_ARRAY_COUNT(Routes)));
            if (Bench.IsValid())
                Bench->DestroyComponent();
            Controller.FlushPressedKeys();
            Mode->RestartDrill();
            return true;
        }
        const auto& Route = Routes[Index];
        if (Time == 0)
        {
            if (Mode->Preparing())
            {
                Mode->StartDrill();
                // The greybox has no pews. Use a 45 cm seat to exercise the lip.
                Bench = NewObject<UBoxComponent>(Mode->Scene());
                Bench->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Bench->SetCollisionResponseToAllChannels(ECR_Block);
                Bench->SetBoxExtent({24, 110, 22.5});
                Bench->SetWorldLocation({1500, -220, 22.5});
                Bench->RegisterComponent();
            }
            if (Route.Limit)
                Send(Controller, EKeys::LeftShift, IE_Pressed);
            if (Route.bDrop)
            {
                Mode->RestartDrill();
                Mode->StartSiege({Zomb::Spawn()});
                Player->SetActorLocation({112, -130, 91});
                Mode->Use();
                Test.TestEqual(TEXT("Carrying plank"), Mode->Drill().State().CarriedPlank, 0);
                bPaused = bDropped = false;
            }
            Movement.StopMovementImmediately();
            Player->SetActorLocation(Route.Start + FVector(0, 0, 91), false, nullptr, ETeleportType::TeleportPhysics);
            Movement.SetMovementMode(MOVE_Walking);
            if (Route.Start.Z == 250)
            {
                if (Route.Start.X < 0)
                    Mode->PlaceSnare();
                else
                    Mode->PlacePlate();
                Test.TestTrue(TEXT("Trap placed"), Mode->Drill().State().Traps[Route.Start.X < 0 ? 0 : 1] != Zomb::Trap::None);
            }
            bJumped = bAirborne = false;
            Peak = Furthest = 0;
        }
        const FVector Delta = Player->Feet() - Route.Start;
        const double Distance = Delta.Dot(Route.Direction);
        Furthest = FMath::Max(Furthest, Distance);
        if (Time >= .12 && !bJumped)
        {
            Tap(Controller, EKeys::SpaceBar);
            bJumped = true;
        }
        if (bJumped)
        {
            Peak = FMath::Max(Peak, Delta.Z);
            bAirborne |= Movement.IsFalling();
        }
        if (Route.bDrop && !bPaused && Player->Feet().Y < 510)
        {
            BeforePause = Player->GetVelocity();
            Mode->PauseDrill();
            bPaused = true;
            return false;
        }
        if (UGameplayStatics::IsGamePaused(World))
        {
            Mode->PauseDrill();
            Test.TestTrue(TEXT("Pause keeps the arc"), Movement.IsFalling() && Player->GetVelocity().Equals(BeforePause));
        }
        if (Route.bDrop && !bDropped && Player->Feet().Z < 300)
        {
            Test.TestTrue(TEXT("Release above ground"), Player->Feet().Z > 200);
            Mode->Drop();
            Test.TestTrue(TEXT("Plank rests on nave floor"), FMath::IsNearlyEqual(Mode->Scene()->PlankLocation(0).Z, 4., .1));
            bDropped = true;
            if (Index == UE_ARRAY_COUNT(Routes) - 1)
                for (TActorIterator<AZombWalker> It(World); It; ++It)
                    if (It->Id() == 0)
                        It->SetActorLocation({1610, 180, 91});
        }
        const double Turn = Route.bDrop ? 1.85 : 1.15;
        if (Time < Turn)
            Player->AddMovementInput(Route.Direction);
        else if (Time < Turn + .5)
            Player->AddMovementInput(-Route.Direction);
        else
        {
            Test.TestTrue(Route.Name, bAirborne && Movement.IsMovingOnGround() && Furthest - Distance > 35);
            if (Route.bDrop)
            {
                Test.TestTrue(Route.Name, bPaused && bDropped && Player->Feet().Z < 5 && Player->Feet().Z > 0
                    && Mode->Drill().State().Health == 100 && Player->Feet().Y < 410);
                Mode->Use();
                Test.TestEqual(TEXT("Recover dropped plank"), Mode->Drill().State().CarriedPlank, 0);
            }
            else if (Route.Limit)
            {
                Send(Controller, EKeys::LeftShift, IE_Released, 0);
                Test.TestTrue(Route.Name, Furthest > Route.Limit - 50 && Furthest <= Route.Limit
                    && Peak >= 100 && Peak < 118 && Delta.Z < 5);
            }
            else
                Test.TestTrue(Route.Name, Furthest > 180);
            UE_LOG(LogTemp, Display, TEXT("Jump %s travel %.1f rise %.1f return %.1f"), Route.Name, Furthest, Peak,
                Furthest - Distance);
            ++Index;
            bAwaitingHit = Index == UE_ARRAY_COUNT(Routes);
            Time = 0;
            return false;
        }
        Time += World->GetDeltaSeconds();
        return false;
    }

private:
    struct FRoute
    {
        const TCHAR* Name;
        FVector Start, Direction;
        double Limit;
        bool bDrop = false;
    };
    const FRoute Routes[15] = {
        {TEXT("West boards"), {215, 0, 0}, {-1, 0, 0}, 167},
        {TEXT("Side gate"), {2185, 0, 0}, {1, 0, 0}, 167},
        {TEXT("North pier base"), {1200, -210, 0}, {0, -1, 0}, 168},
        {TEXT("South pier base"), {600, 210, 0}, {0, 1, 0}, 168},
        {TEXT("Choir screen"), {1906, 666, 500}, {0, 1, 0}, 168},
        {TEXT("Aisle parapet"), {820, 285, 0}, {0, 1, 0}, 163},
        {TEXT("Pew seat"), {1330, -220, 0}, {1, 0, 0}, 0},
        {TEXT("West stair"), {60, 380, 0}, {-1, 0, 0}, 0},
        {TEXT("East stair"), {2340, 380, 0}, {1, 0, 0}, 0},
        {TEXT("Snare"), {-644, 420, 250}, {0, 1, 0}, 0},
        {TEXT("Plate"), {3044, 420, 250}, {0, 1, 0}, 0},
        {TEXT("From the rail"), {860, 533, 500}, {0, -1, 0}, 0, true},
        {TEXT("Loft drop"), {300, 696, 500}, {0, -1, 0}, 0, true},
        {TEXT("Beside pier"), {690, 696, 500}, {0, -1, 0}, 0, true},
        {TEXT("Choir drop"), {2050, 696, 500}, {0, -1, 0}, 0, true}
    };
    FAutomationTestBase& Test;
    TWeakObjectPtr<UBoxComponent> Bench;
    FVector BeforePause;
    int32 Index = 0;
    double Time = 0, Peak = 0, Furthest = 0;
    bool bJumped = false, bAirborne = false;
    bool bPaused = false, bDropped = false, bAwaitingHit = false;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombJumpSmoke, "Zomb.Greybox.Jump",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombJumpSmoke::RunTest(const FString& Parameters)
{
    AddCommand(new FZombJumpRoutes(*this));
    return true;
}

// Stop on the first landing so a second step cannot hide a perch. Let
// the pair break in and follow the normal routes to the idle defender.
class FZombGalleryDrops final : public IAutomationLatentCommand
{
public:
    explicit FZombGalleryDrops(FAutomationTestBase& InTest) : Test(InTest)
    {
        for (double Side : {-1., 1.})
        {
            // Include the two 15 degree jumps from (40,620) and (2360,620)
            // that catch a door blocker if it stops at the lintel.
            for (double Offset : {40., 150., 260.})
                for (int32 Angle = 0; Angle <= 60; Angle += 5)
                    Cases.Add({1200 + Side * (1200 - Offset), Side * Angle, Offset == 40 && Angle == 15});

            // Both shoulders of each pier and the aisle wall below the rail.
            for (double Pier : {600., 1200., 1800.})
            {
                Cases.Add({Pier + Side * 40, 0.});
                for (double Angle : {-30., -15., 0., 15., 30.})
                    Cases.Add({Pier + Side * 95, Side * Angle});
            }
            for (double Angle : {-20., 0., 20.})
            {
                Cases.Add({1200 + Side * 380, Angle});
                // Turn away from the nave and jump at the organ or choir sill.
                Cases.Add({1200 + Side * 900, 180 + Angle});
            }
        }
    }

    bool Update() override
    {
        auto* World = GameWorld();
        auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
        auto* Player = Mode ? Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
        if (!Test.TestNotNull(TEXT("Defender"), Player))
        {
            if (Index || Frame)
                RestoreClock();
            return true;
        }

        const auto& Route = Cases[Index];
        auto& Movement = *Player->GetCharacterMovement();
        if (Frame == 0)
        {
            if (Index == 0)
            {
                PreviousDelta = FApp::GetFixedDeltaTime();
                bWasFixed = FApp::UseFixedTimeStep();
                FApp::SetFixedDeltaTime(1.0 / 60);
                FApp::SetUseFixedTimeStep(true);
            }
            const auto Door = Route.X < 1200 ? Zomb::Entrance::West : Zomb::Entrance::Side;
            Mode->StartSiege({Zomb::Spawn(Door), Zomb::Spawn(Door)});
            Player->SetActorLocation({Route.X, 620, 591}, false, nullptr, ETeleportType::TeleportPhysics);
            Movement.SetMovementMode(MOVE_Walking);
            bAirborne = bLanded = false;
        }
        const FVector Feet = Player->Feet();
        bAirborne |= Frame > 10 && Movement.IsFalling();
        if (Frame == 10) // About 30 cm of walking from rest.
            Tap(*World->GetFirstPlayerController(), EKeys::SpaceBar);
        if (!bLanded && bAirborne && Movement.IsMovingOnGround())
        {
            bLanded = true;
            Movement.StopMovementImmediately();
            Test.TestEqual(TEXT("No fall damage"), Mode->Drill().State().Health, 100);
            // A steep turn can put us on the stairs or the rail. Once
            // past the gallery lip the only safe landing is the nave.
            if (Route.bExpectNave || Feet.Y < 446)
                Test.TestTrue(FString::Printf(TEXT("Nave landing from X %.0f angle %.0f at %s"),
                    Route.X, Route.Angle, *Feet.ToString()), FMath::Abs(Feet.Z) < 5);
        }
        if (!bLanded)
            Player->AddMovementInput(FRotator(0, Route.Angle - 90, 0).Vector());
        const bool bHit = Mode->Drill().State().Health < 100;
        if (++Frame < 60 * 50 && !bHit)
            return false;

        Test.TestTrue(FString::Printf(TEXT("Walker reaches X %.0f angle %.0f at %s"),
            Route.X, Route.Angle, *Feet.ToString()), bLanded && bHit);
        UE_LOG(LogTemp, Verbose, TEXT("Drop X %.0f angle %.0f: %s hit %d in %d frames"),
            Route.X, Route.Angle, *Feet.ToString(), bHit, Frame);
        Mode->RestartDrill();
        Frame = 0;
        if (++Index < Cases.Num())
            return false;
        RestoreClock();
        UE_LOG(LogTemp, Display, TEXT("Gallery landing and attack checks: %d"), Index);
        return true;
    }

private:
    void RestoreClock() const
    {
        FApp::SetUseFixedTimeStep(bWasFixed);
        FApp::SetFixedDeltaTime(PreviousDelta);
    }

    struct FRoute
    {
        double X, Angle;
        bool bExpectNave = false;
    };
    FAutomationTestBase& Test;
    TArray<FRoute> Cases;
    double PreviousDelta = 0;
    bool bWasFixed = false;
    int32 Index = 0, Frame = 0;
    bool bAirborne = false, bLanded = false;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombGallerySmoke, "Zomb.Greybox.Gallery",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombGallerySmoke::RunTest(const FString& Parameters)
{
    AddCommand(new FZombGalleryDrops(*this));
    return true;
}

// Run with -ZombSightCaptures on a rendered viewport to record the same
// sight pictures used for the live fire checks.
class FZombSights final : public IAutomationLatentCommand
{
public:
    explicit FZombSights(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        auto* World = GameWorld();
        auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
        auto* Player = Mode ? Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
        if (!Test.TestNotNull(TEXT("Defender"), Player))
            return true;
        auto& Controller = *CastChecked<APlayerController>(Player->GetController());
        const auto& State = Mode->Drill().State();
        if (GetCurrentRunTime() > 40)
        {
            Test.AddError(FString::Printf(TEXT("Aim timed out at step %d"), Step));
            Step = 99;
        }
        else if (GetCurrentRunTime() < Next)
            return false;
        Next = GetCurrentRunTime() + .32;
        const bool bCapture = FParse::Param(FCommandLine::Get(), TEXT("ZombSightCaptures"));
        switch (Step++)
        {
        case 0:
            Mode->StartSiege({Zomb::Spawn(), Zomb::Spawn()});
            Player->SetActorLocation(Zomb::World(Zomb::Cathedral().Vestry) + FVector(110, 0, 91));
            Controller.SetControlRotation(FRotator(-10, 180, 0));
            break;
        case 1:
            Mode->Use();
            Send(Controller, EKeys::RightMouseButton, IE_Pressed);
            break;
        case 2:
            Test.TestTrue(TEXT("Aim shotgun"), State.HasShotgun && Player->AimFraction() == 1);
            Test.TestTrue(TEXT("Shotgun bead sits on the shot axis"), BeadInView(*Player).IsNearlyZero(.05));
            Touches(*Player, TEXT("RightHand"), {TEXT("index3")}, TEXT("ShotgunTrigger"));
            Touches(*Player, TEXT("LeftHand"), {TEXT("middle3"), TEXT("thumb3")}, TEXT("ShotgunPump"));
            Mode->Use();
            break;
        case 3:
            Mode->Use();
            break;
        case 4:
            Test.TestTrue(TEXT("Plank lowers sights"), State.CarriedPlank >= 0 && Player->AimFraction() == 0);
            // Straight fingers lie along the flat of the board, so their joints are further from it.
            Touches(*Player, TEXT("RightHand"), {TEXT("middle3"), TEXT("thumb3")}, TEXT("OakBoard"), 1.7);
            Touches(*Player, TEXT("LeftHand"), {TEXT("middle3"), TEXT("thumb3")}, TEXT("OakBoard"), 1.7);
            Tap(Controller, EKeys::SpaceBar);
            Next = GetCurrentRunTime() + .45;
            break;
        case 5:
            Test.TestTrue(TEXT("Drop from apex"), Player->Feet().Z > 100);
            Mode->Drop();
            Test.TestTrue(TEXT("Plank on floor"), FMath::IsNearlyEqual(Mode->Scene()->PlankLocation(4).Z, 4., .1));
            Next = GetCurrentRunTime() + .7;
            Mode->EquipAxe();
            break;
        case 6:
            Test.TestEqual(TEXT("Axe ignores aim"), Player->AimFraction(), 0.f);
            Touches(*Player, TEXT("RightHand"), {TEXT("middle3"), TEXT("thumb3")}, TEXT("WoodenAxe"));
            Touches(*Player, TEXT("LeftHand"), {TEXT("middle3"), TEXT("thumb3")}, TEXT("WoodenAxe"));
            Mode->EquipPistol();
            Player->SetActorLocation({300, 0, 91});
            Controller.SetControlRotation(FRotator::ZeroRotator);
            Send(Controller, EKeys::LeftShift, IE_Pressed);
            Send(Controller, EKeys::W, IE_Pressed);
            break;
        case 7:
            Test.TestTrue(TEXT("Aim overrides sprint and scales look"), Player->GetCharacterMovement()->MaxWalkSpeed == 180
                && FMath::IsNearlyEqual(Player->LookScale(), .637f, .002f));
            Tap(Controller, EKeys::SpaceBar);
            Next = GetCurrentRunTime() + .72;
            break;
        case 8:
            Test.TestTrue(TEXT("Jump lowers sights"), Player->GetCharacterMovement()->IsFalling() && Player->AimFraction() == 0);
            Test.TestTrue(TEXT("Held aim keeps walking speed in flight"), !Player->Sprinting()
                && Player->GetVelocity().Size2D() > 170 && Player->GetVelocity().Size2D() <= 181
                && Mode->Drill().Stamina() == 100);
            Send(Controller, EKeys::W, IE_Released, 0);
            Next = GetCurrentRunTime() + .65;
            break;
        case 9:
            Test.TestEqual(TEXT("Aim resumes on landing"), Player->AimFraction(), 1.f);
            Send(Controller, EKeys::RightMouseButton, IE_Released, 0);
            break;
        case 10:
            Test.TestTrue(TEXT("Release restores hip view and sprint"), Player->LookScale() > .99f &&
                Player->SpreadDegrees() > 0 && Player->GetCharacterMovement()->MaxWalkSpeed == 600);
            Send(Controller, EKeys::LeftShift, IE_Released, 0);
            Player->SetActorLocation({300, 0, 90.15});
            Send(Controller, EKeys::RightMouseButton, IE_Pressed);
            for (TActorIterator<AZombWalker> It(World); It; ++It)
            {
                It->GetCharacterMovement()->DisableMovement();
                It->SetActorLocationAndRotation({900. + 150 * It->Id(), 0, 90}, FRotator(0, 180, 0));
            }
            Controller.SetControlRotation((FVector(893, 0, 155) - Player->AimOrigin()).Rotation());
            if (bCapture)
                Next = GetCurrentRunTime() + 2;
            break;
        case 11:
        case 15:
        case 17:
            Test.TestEqual(TEXT("Fully sighted"), Player->AimFraction(), 1.f);
            if (bCapture)
            {
                Mode->CaptureView();
                Next = GetCurrentRunTime() + 1;
            }
            break;
        case 12:
            Test.TestEqual(TEXT("Pistol fires on sight axis"), Player->SpreadDegrees(), 0.);
            Touches(*Player, TEXT("RightHand"), {TEXT("index3")}, TEXT("PistolTrigger"));
            Mode->Attack();
            Test.TestEqual(TEXT("Sighted headshot"), State.Walkers[0].LastDamage, 50);
            break;
        case 13:
            Mode->Reload();
            break;
        case 14:
            Test.TestTrue(TEXT("Reload lowers sights"), State.ReloadUntilUs > State.ElapsedUs && Player->AimFraction() == 0);
            Touches(*Player, TEXT("LeftHand"), {TEXT("index3"), TEXT("thumb3")}, TEXT("PistolMagazine"));
            Mode->EquipShotgun();
            Player->SetActorLocation({962, 0, 90.15});
            Controller.SetControlRotation((FVector(1050, 0, 155) - Player->AimOrigin()).Rotation());
            Next = GetCurrentRunTime() + 2;
            break;
        case 16:
            Player->SetActorLocation({300, 0, 90.15});
            Controller.SetControlRotation((FVector(1050, 0, 103) - Player->AimOrigin()).Rotation());
            Next = GetCurrentRunTime() + 1.5;
            break;
        case 18:
            Test.TestTrue(TEXT("Shotgun tightens"), Player->SpreadDegrees() < Zomb::ShotgunSpreadDegrees);
            Mode->Attack();
            Test.TestTrue(TEXT("Shotgun hits sighted chest"), State.Walkers[1].LastDamage >= 25);
            Player->SetActorLocation({50.1, 0, 90.15});
            Controller.SetControlRotation(FRotator(-29, 180, 0));
            Next = GetCurrentRunTime() + 1.25;
            break;
        case 19:
            Test.TestTrue(TEXT("Shotgun settles back on the shot axis with the pump home"),
                BeadInView(*Player).IsNearlyZero(.05) && Piece(*Player, TEXT("ShotgunPump")).IsNearlyZero());
            if (bCapture)
                Mode->CaptureView();
            break;
        case 20:
            Mode->PauseDrill();
            Send(Controller, EKeys::RightMouseButton, IE_Released, 0);
            break;
        case 21:
            Test.TestTrue(TEXT("Pause clears zoom"), Player->LookScale() > .99f);
            Mode->PauseDrill();
            break;
        default:
            Test.TestEqual(TEXT("Resume stays unzoomed"), Player->AimFraction(), 0.f);
            Controller.FlushPressedKeys();
            Mode->RestartDrill();
            return true;
        }
        return false;
    }

private:
    static FVector Piece(AZombPlayer& Player, const TCHAR* Name)
    {
        return CastChecked<USceneComponent>(Player.GetDefaultSubobjectByName(Name))->GetRelativeLocation();
    }

    // The last joints of these fingers are a finger's thickness from the surface they hold, and a 16:9 view shows them.
    void Touches(AZombPlayer& Player, const TCHAR* Hand, std::initializer_list<FName> Joints, const TCHAR* Part, double Reach = 1)
    {
        auto* Holder = CastChecked<UPoseableMeshComponent>(Player.GetDefaultSubobjectByName(Hand));
        const auto* Held = CastChecked<UStaticMeshComponent>(Player.GetDefaultSubobjectByName(Part));
        const auto* Camera = Player.FindComponentByClass<UCameraComponent>();
        const FTransform& Place = Held->GetComponentTransform();
        for (const FName Joint : Joints)
        {
            const FVector Knuckle = Holder->GetBoneLocationByName(Joint, EBoneSpaces::WorldSpace);
            const FVector Eye = Camera->GetComponentTransform().InverseTransformPosition(Knuckle);
            const double Edge = Eye.X * FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView / 2));
            double Gap = 0;
#if WITH_EDITOR // Cooked meshes do not keep their vertices in memory.
            const auto& Mesh = Held->GetStaticMesh()->GetRenderData()->LODResources[0];
            const auto& Points = Mesh.VertexBuffers.PositionVertexBuffer;
            const FIndexArrayView Corners = Mesh.IndexBuffer.GetArrayView();
            const auto Corner = [&](int32 I) { return Place.TransformPosition(FVector(Points.VertexPosition(Corners[I]))); };
            Gap = MAX_dbl;
            for (int32 I = 0; I < Corners.Num(); I += 3)
                Gap = FMath::Min(Gap, FVector::Dist(Knuckle,
                    FMath::ClosestPointOnTriangleToPoint(Knuckle, Corner(I), Corner(I + 1), Corner(I + 2))));
#endif
            Test.TestTrue(FString::Printf(TEXT("%s %s holds %s, gap %.2f cm"), Hand, *Joint.ToString(), Part, Gap),
                Held->IsVisible() && Holder->IsVisible() && Gap < Reach);
            Test.TestTrue(FString::Printf(TEXT("%s %s is in view at %s"), Hand, *Joint.ToString(), *Eye.ToString()),
                FMath::Abs(Eye.Y) < Edge && FMath::Abs(Eye.Z) < Edge * 9 / 16);
        }
    }

    // How far right and up of the view axis the top of the front bead is, in centimetres.
    // The bead is the highest point of the gun, so nothing may stand above it.
    static FVector2D BeadInView(AZombPlayer& Player)
    {
        const auto* Body = CastChecked<UStaticMeshComponent>(Player.GetDefaultSubobjectByName(TEXT("ShotgunBody")));
        FVector Top(50, 0, Body->GetStaticMesh()->GetBoundingBox().Max.Z);
#if WITH_EDITOR // Cooked meshes do not keep their vertices in memory.
        const auto& Points = Body->GetStaticMesh()->GetRenderData()->LODResources[0].VertexBuffers.PositionVertexBuffer;
        Top.Z = -1;
        for (uint32 I = 0; I < Points.GetNumVertices(); ++I)
            if (Points.VertexPosition(I).Z > Top.Z)
                Top = FVector(Points.VertexPosition(I));
#endif
        const FVector Bead = Body->GetAttachParent()->GetRelativeTransform().TransformPosition(Top);
        return {Bead.Y, Bead.Z};
    }

    FAutomationTestBase& Test;
    int32 Step = 0;
    double Next = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombAimSmoke, "Zomb.Greybox.Aim",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombAimSmoke::RunTest(const FString& Parameters)
{
    AddCommand(new FZombSights(*this));
    return true;
}

class FZombMixedBreach final : public IAutomationLatentCommand
{
public:
    explicit FZombMixedBreach(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        auto* World = GameWorld();
        auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
        if (!Test.TestNotNull(TEXT("Game mode"), Mode))
            return true;
        if (Mode->Preparing())
            Mode->StartSiege({Zomb::Spawn(Zomb::Entrance::West, Zomb::EnemyKind::Runner),
                Zomb::Spawn(Zomb::Entrance::West, Zomb::EnemyKind::Brute)});
        const auto& State = Mode->Drill().State();
        const auto& Runner = State.Walkers[0];
        const auto& Brute = State.Walkers[1];
        bCrouch |= Runner.Tell.Aim == Zomb::Target::Player && !Runner.Tell.Dashing;
        bDash |= Runner.Tell.Dashing;
        bLift |= Brute.Tell.Aim == Zomb::Target::Player;
        auto* Player = CastChecked<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0));
        if (!bJump && bLift && Brute.Tell.DueUs - State.ElapsedUs <= 250'000)
        {
            Tap(*World->GetFirstPlayerController(), EKeys::SpaceBar);
            bJump = true;
        }
        if (State.Health <= 70 && Player->Feet().Z > 20)
            bHitAirborne = true;
        if (State.Health > 55 && GetCurrentRunTime() < 25)
            return false;
        Test.TestTrue(TEXT("Mixed pair breached"), Mode->Drill().Breached());
        Test.TestTrue(TEXT("Runner crouched and charged"), bCrouch && bDash);
        Test.TestTrue(TEXT("Brute began a player slam"), bLift);
        Test.TestTrue(TEXT("Slam connects in midair"), bHitAirborne);
        Test.TestTrue(TEXT("Both attackers connected"), State.Health == 55);
        Mode->RestartDrill();
        return true;
    }

private:
    FAutomationTestBase& Test;
    bool bJump = false, bHitAirborne = false;
    bool bCrouch = false, bDash = false, bLift = false;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombMixedSmoke, "Zomb.Greybox.Mixed",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombMixedSmoke::RunTest(const FString& Parameters)
{
    AddCommand(new FZombMixedBreach(*this));
    return true;
}

// Run one opposing pair per tower on real character movement frames.
// The drill stays idle so each attacker can have a different goal.
class FZombStairTraffic final : public IAutomationLatentCommand
{
public:
    explicit FZombStairTraffic(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        using namespace Zomb;
        auto* WorldPtr = GameWorld();
        auto* Mode = WorldPtr ? WorldPtr->GetAuthGameMode<AZombGameMode>() : nullptr;
        if (!Test.TestNotNull(TEXT("Game mode"), Mode))
            return true;
        static const Routes Paths(Cathedral());
        const Entrance Doors[] = {Entrance::West, Entrance::Side};
        constexpr EnemyKind Types[] = {EnemyKind::Runner, EnemyKind::Walker, EnemyKind::Brute};
        const EnemyKind Up = Types[Round], Down = Types[Round == 2 ? 2 : 1 - Round];
        if (!Actors[0].IsValid())
        {
            Start = WorldPtr->GetTimeSeconds();
            for (int32 Tower = 0; Tower < 2; ++Tower)
            {
                Runs[Tower].Restart({Spawn(Doors[Tower], Up), Spawn(Doors[Tower], Down)});
                for (int32 I = 0; I < 2; ++I)
                {
                    const int32 Index = Tower * 2 + I;
                    const auto Kind = I ? Down : Up;
                    const double X = Tower ? 2175 : 225;
                    const FVector Feet(X, I ? 660 : 380, I ? 500 : 0);
                    Goals[Index] = {X, I ? 380.0 : 660.0, I ? 0.0 : 500.0};
                    auto* Actor = WorldPtr->SpawnActor<AZombWalker>(
                        Feet + FVector(0, 0, 104), FRotator::ZeroRotator);
                    if (!Test.TestNotNull(TEXT("Stair attacker"), Actor))
                        return Finish();
                    Actor->Assemble(*Mode->Scene(), I, Kind);
                    Actors[Index] = Actor;
                }
            }
        }
        bool bDone = true;
        for (int32 Tower = 0; Tower < 2; ++Tower)
        {
            Encounter::Targets Contacts{};
            const int32 Base = Tower * 2;
            const double Gap = FVector::Dist2D(Actors[Base]->Feet(), Actors[Base + 1]->Feet());
            if (Gap + 1 < Stats(Up).Radius + Stats(Down).Radius)
            {
                Test.AddError(TEXT("Opposing capsules overlap"));
                return Finish();
            }
            for (int32 I = 0; I < 2; ++I)
            {
                const int32 Index = Base + I;
                auto* Actor = Actors[Index].Get();
                Contacts[I] = Actor->Pursue(Runs[Tower], Paths, Goals[Index], 0);
                if (Contacts[I] == Target::Player)
                    continue;
                if (WorldPtr->GetTimeSeconds() - Start > 25)
                {
                    Test.AddError(FString::Printf(TEXT("Stalled round %d actor %d at %s, other %s"), Round,
                        Index, *Actor->Feet().ToString(), *Actors[Base + 1 - I]->Feet().ToString()));
                    return Finish();
                }
                bDone = false;
            }
            Runs[Tower].Advance(FMath::RoundToInt64(WorldPtr->GetDeltaSeconds() * 1e6), {}, Contacts);
        }
        if (!bDone)
            return false;
        Finish();
        return ++Round == 3;
    }

private:
    bool Finish()
    {
        for (auto& Actor : Actors)
            if (Actor.IsValid())
                Actor->Destroy();
        return true;
    }

    FAutomationTestBase& Test;
    int32 Round = 0;
    double Start = 0;
    Zomb::Encounter Runs[2];
    TWeakObjectPtr<AZombWalker> Actors[4];
    FVector Goals[4];
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombTrafficSmoke, "Zomb.Greybox.Traffic",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombTrafficSmoke::RunTest(const FString& Parameters)
{
    AddCommand(new FZombStairTraffic(*this));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombPlaySmoke, "Zomb.Greybox.Play",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombPlaySmoke::RunTest(const FString& Parameters)
{
    const UWorld* World = GameWorld();
    const auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
    if (!TestNotNull(TEXT("Start the game with -game"), Mode) || !TestTrue(TEXT("Fresh drill"), Mode->Preparing()))
        return false;
    AddCommand(new FZombPlayDrill(*this));
    return true;
}

// Presses T in every state. Only a paused siege or a finished one may give way to it.
class FZombResetKey final : public IAutomationLatentCommand
{
public:
    explicit FZombResetKey(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        auto* World = GameWorld();
        auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
        auto* Player = World ? Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
        if (!Test.TestNotNull(TEXT("Game mode"), Mode) || !Test.TestNotNull(TEXT("Defender"), Player))
            return true;
        // Give each key a few frames to land.
        if (GFrameCounter < MarkFrame + 3)
            return false;
        MarkFrame = GFrameCounter;

        const auto& State = Mode->Drill().State();
        const auto Press = [&](FKey Key) { Tap(*CastChecked<APlayerController>(Player->GetController()), Key); };
        const bool bPaused = UGameplayStatics::IsGamePaused(World);
        switch (Step)
        {
        case 0:
            Mode->StartSiege(Zomb::PlanSiege(51), 4);
            break;
        case 1:
        case 2:
            MarkUs = State.ElapsedUs;
            Press(EKeys::T);
            break;
        case 3:
            Test.TestTrue(TEXT("T does nothing during play, even twice"),
                Mode->Active() && !Mode->ConfirmingReset() && State.ElapsedUs > MarkUs);
            Press(EKeys::P);
            break;
        case 4:
            Test.TestTrue(TEXT("P pauses without asking"), bPaused && !Mode->ConfirmingReset());
            Press(EKeys::T);
            break;
        case 5:
            Test.TestTrue(TEXT("The first T while paused only asks"),
                bPaused && !Mode->Preparing() && Mode->ConfirmingReset() && State.ElapsedUs > MarkUs);
            Press(EKeys::P);
            break;
        case 6:
            Test.TestTrue(TEXT("P keeps playing"), Mode->Active() && !Mode->ConfirmingReset());
            Press(EKeys::T);
            break;
        case 7:
            Test.TestTrue(TEXT("The question does not outlast the pause"), Mode->Active());
            Press(EKeys::Escape);
            break;
        case 8:
            Test.TestTrue(TEXT("Escape pauses"), bPaused && !Mode->ConfirmingQuit());
            Press(EKeys::Escape);
            break;
        case 9:
            Test.TestTrue(TEXT("A second Escape resumes"), Mode->Active());
            Press(EKeys::Q);
            break;
        case 10:
            Test.TestTrue(TEXT("Q never asks during play"), Mode->Active() && !Mode->ConfirmingQuit());
            Press(EKeys::Escape);
            break;
        case 11:
            Test.TestTrue(TEXT("Escape pauses again"), bPaused && !Mode->ConfirmingQuit());
            Press(EKeys::Enter);
            break;
        case 12:
            Test.TestTrue(TEXT("Enter does nothing without the question"), bPaused && !Mode->ConfirmingQuit());
            Press(EKeys::Q);
            break;
        case 13:
            Test.TestTrue(TEXT("Q asks before quitting"), bPaused && Mode->ConfirmingQuit());
            Press(EKeys::T);
            break;
        case 14:
            Test.TestTrue(TEXT("T asks its own question"), bPaused && Mode->ConfirmingReset() && !Mode->ConfirmingQuit());
            Press(EKeys::Q);
            break;
        case 15:
            Test.TestTrue(TEXT("Q takes the question back"), bPaused && Mode->ConfirmingQuit() && !Mode->ConfirmingReset());
            Press(EKeys::Escape);
            break;
        case 16:
            Test.TestTrue(TEXT("Escape keeps playing"), Mode->Active() && !Mode->ConfirmingQuit());
            Press(EKeys::P);
            break;
        case 17:
        case 18:
            Test.TestTrue(TEXT("Still paused in the same siege"), bPaused && !Mode->Preparing());
            Press(EKeys::T);
            break;
        case 19:
            Test.TestTrue(TEXT("The second T while paused starts over"),
                Mode->Preparing() && !bPaused && !Mode->ConfirmingReset() && State.ElapsedUs == 0);
            // Then stand still in wave five until the attackers win.
            FApp::SetFixedDeltaTime(1.0 / 60);
            FApp::SetUseFixedTimeStep(true);
            Mode->StartSiege(Zomb::PlanSiege(51), 4);
            break;
        case 20:
            if (State.Result == Zomb::Outcome::Running && GetCurrentRunTime() < 60)
                return false;
            FApp::SetUseFixedTimeStep(false);
            Test.TestTrue(TEXT("The defender died"), State.Result == Zomb::Outcome::Dead);
            Press(EKeys::T);
            break;
        default:
            Test.TestTrue(TEXT("One T after death starts over"), Mode->Preparing() && State.Health == 100);
            Mode->RestartDrill();
            return true;
        }
        ++Step;
        return false;
    }

private:
    FAutomationTestBase& Test;
    int32 Step = 0;
    uint64 MarkFrame = 0;
    int64 MarkUs = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombResetSmoke, "Zomb.Greybox.Reset",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombResetSmoke::RunTest(const FString& Parameters)
{
    AddCommand(new FZombResetKey(*this));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombSuppliesSmoke, "Zomb.Greybox.Supplies",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombSuppliesSmoke::RunTest(const FString& Parameters)
{
    const UWorld* World = GameWorld();
    const auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
    if (!TestNotNull(TEXT("Start the game with -game"), Mode) || !TestTrue(TEXT("Fresh drill"), Mode->Preparing()))
        return false;
    AddCommand(new FZombPlaySupplies(*this));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombShotgunSmoke, "Zomb.Greybox.Shotgun",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombShotgunSmoke::RunTest(const FString& Parameters)
{
    const UWorld* World = GameWorld();
    const auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
    if (!TestNotNull(TEXT("Start the game with -game"), Mode))
        return false;
    AddCommand(new FZombShotgunRanges(*this));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombSiegeSmoke, "Zomb.Greybox.Siege",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombSiegeSmoke::RunTest(const FString& Parameters)
{
    const UWorld* World = GameWorld();
    const auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
    if (!TestNotNull(TEXT("Start the game with -game"), Mode) || !TestTrue(TEXT("Fresh siege"), Mode->Preparing()))
        return false;
    for (const uint32 Seed : {1, 7, 51})
        AddCommand(new FZombFullSiege(*this, Seed));
    AddCommand(new FZombFullSiege(*this, 51, true));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombPackagedWaveSmoke, "Zomb.Packaged.Wave",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombPackagedWaveSmoke::RunTest(const FString& Parameters)
{
    AddCommand(new FZombPackagedWave(*this));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombPackagedQuitSmoke, "Zomb.Packaged.Quit",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombPackagedQuitSmoke::RunTest(const FString& Parameters)
{
    AddCommand(new FZombPackagedQuit(*this));
    return true;
}

class FZombBreakerRun final : public IAutomationLatentCommand
{
public:
    explicit FZombBreakerRun(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        auto* World = GameWorld();
        auto* Mode = World ? World->GetAuthGameMode<AZombGameMode>() : nullptr;
        auto* Player = World ? Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
        if (!Test.TestNotNull(TEXT("Game mode"), Mode) || !Test.TestNotNull(TEXT("Player"), Player))
            return true;
        auto& Controller = *CastChecked<APlayerController>(Player->GetController());
        const auto& State = Mode->Drill().State();
        const auto& Layout = Zomb::Cathedral();
        const FVector A = Zomb::World(Layout.Landings[0]), B = Zomb::World(Layout.Landings[1]);
        auto Place = [&](FVector Feet, FRotator View)
        {
            Player->SetActorLocation(Feet + FVector(0, 0, 91), false, nullptr, ETeleportType::TeleportPhysics);
            Controller.SetControlRotation(View);
        };
        if (GetCurrentRunTime() > 45)
        {
            Test.AddError(TEXT("Breaker run timed out"));
            Mode->RestartDrill();
            return true;
        }
        if (State.ElapsedUs < WaitUntil)
            return false;
        switch (Step)
        {
        case 0:
            Mode->StartSiege(Zomb::PlanSiege(51), 2);
            Mode->ToggleLights();
            Test.TestFalse(TEXT("L cannot bypass a wave trip"), Mode->LightsOn());
            Place(A - FVector(0, 95, 0), FRotator(-49, 90, 0));
            Tap(Controller, EKeys::X);
            WaitUntil = State.ElapsedUs + 800'000;
            break;
        case 1:
            if (bShots)
                Mode->CaptureView();
            ++Step;
            return false;
        case 2:
            Test.TestTrue(TEXT("Player leaves dark plate armed"), State.Traps[0] == Zomb::Trap::Plate);
            Place(Zomb::World(Layout.Breaker) - FVector(110, 0, 0), FRotator(-7, 0, 0));
            Send(Controller, EKeys::F, IE_Pressed);
            WaitUntil = State.ElapsedUs + 1'500'000;
            break;
        case 3:
            Test.TestTrue(TEXT("Holding the breaker"), State.BreakerStartUs >= 0 && !Mode->LightsOn());
            if (bShots)
                Mode->CaptureView();
            break;
        case 4:
            Place(B, FRotator::ZeroRotator);
            break;
        case 5:
            Test.TestTrue(TEXT("Leaving the panel cancels work"), State.BreakerStartUs < 0);
            Send(Controller, EKeys::F, IE_Released, 0);
            Place(Zomb::World(Layout.Breaker) - FVector(110, 0, 0), FRotator(-7, 0, 0));
            break;
        case 6:
            Send(Controller, EKeys::F, IE_Pressed);
            WaitUntil = State.ElapsedUs + 2'900'000;
            break;
        case 7:
            Test.TestFalse(TEXT("No partial credit from first hold"), Mode->LightsOn());
            if (TActorIterator<AZombWalker> It{World})
            {
                Victim = It->Id();
                It->SetActorLocation(A + FVector(0, 0, 91), false, nullptr, ETeleportType::TeleportPhysics);
            }
            break;
        case 8:
            if (!Mode->LightsOn())
                return false;
            Send(Controller, EKeys::F, IE_Released, 0);
            Test.TestTrue(TEXT("Restoration fires occupied plate"), Victim >= 0 &&
                State.Walkers[Victim].Health == 0 && State.Traps[0] == Zomb::Trap::None);
            Place(B - FVector(0, 95, 0), FRotator(-48, 90, 0));
            Tap(Controller, EKeys::Z);
            WaitUntil = State.ElapsedUs + 800'000;
            break;
        case 9:
            Test.TestTrue(TEXT("Other landing takes last kit"), State.Kits == 0 && State.Traps[1] == Zomb::Trap::Snare);
            if (bShots)
                Mode->CaptureView();
            break;
        default:
            Mode->RestartDrill();
            Test.TestTrue(TEXT("Restart clears traps"), State.Kits == 2 && State.Traps[1] == Zomb::Trap::None);
            return true;
        }
        ++Step;
        return false;
    }

private:
    FAutomationTestBase& Test;
    const bool bShots = FParse::Param(FCommandLine::Get(), TEXT("ZombPowerShots"));
    int32 Step = 0, Victim = -1;
    int64 WaitUntil = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombPowerSmoke, "Zomb.Greybox.Power",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombPowerSmoke::RunTest(const FString& Parameters)
{
    AddCommand(new FZombBreakerRun(*this));
    return true;
}

#endif
