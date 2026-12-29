#include "ZombGameMode.h"

#include "BoardAudio.h"
#include "CollisionShape.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "ZombCathedral.h"
#include "ZombHUD.h"
#include "ZombPlayer.h"
#include "ZombWalker.h"

namespace
{
constexpr int64 AxeContactUs = 175'000;
constexpr int64 CaptionUs = 4'000'000;
const FRotator FaceWest(0, 180, 0);
}

AZombGameMode::AZombGameMode()
{
    DefaultPawnClass = AZombPlayer::StaticClass();
    HUDClass = AZombHUD::StaticClass();
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
}

void AZombGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
#if !WITH_EDITOR
    // The app has no launch script, so match the scale of ue-mac.sh play here. -dpcvars still wins.
    if (auto* Scale = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
        Scale->Set(50, ECVF_SetBySystemSettingsIni);
#endif
    bProfile = FParse::Param(FCommandLine::Get(), TEXT("ZombProfile"));
    Cathedral = GetWorld()->SpawnActor<AZombCathedral>();
    if (!Cathedral || !Cathedral->Build())
    {
        ErrorMessage = TEXT("Could not create the cathedral. Check the engine BasicShapes content.");
        return;
    }
    int32 Wave = 1;
    FParse::Value(FCommandLine::Get(), TEXT("ZombWave="), Wave);
    FirstWave = FMath::Clamp(Wave, 1, static_cast<int32>(Zomb::Waves.size())) - 1;
    Run.Restart(Zomb::PlanSiege(0), FirstWave);
    Cathedral->Sync(Run.State());
    const FVector Spawn = Zomb::World(Zomb::Cathedral().PlayerStart) + FVector(0, 0, 91);
    StartPoint = GetWorld()->SpawnActor<APlayerStart>(Spawn, FaceWest);
    if (!StartPoint)
        ErrorMessage = TEXT("Could not create the west door player start.");
    Walkers.SetNum(static_cast<int32>(Run.State().Walkers.size()));
}

AActor* AZombGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    return StartPoint ? StartPoint.Get() : Super::ChoosePlayerStart_Implementation(Player);
}

AZombPlayer* AZombGameMode::Defender() const
{
    return Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(this, 0));
}

bool AZombGameMode::Active() const
{
    return bStarted && Run.State().Result == Zomb::Outcome::Running && !UGameplayStatics::IsGamePaused(this);
}

FString AZombGameMode::BellCaption() const
{
    // The lull's bell names the next wave until it arrives.
    if (LastBellUs < 0 || (!Run.Lull() && Run.State().ElapsedUs - LastBellUs >= CaptionUs))
        return {};
    return FString::Printf(TEXT("%s   /   %s%s"), Run.Lull() ? TEXT("NEXT") : TEXT("BELL"),
        Announced.West && Announced.Side ? TEXT("WEST DOORS + SIDE GATE") :
        Announced.West ? TEXT("WEST DOORS") : TEXT("SIDE GATE"),
        Announced.Brute ? TEXT("   /   BRUTE") : TEXT(""));
}

FString AZombGameMode::BreachCaption() const
{
    const auto Fresh = [this](Zomb::Entrance Door)
    {
        return Run.Breached(Door) && Run.State().ElapsedUs - Run.State().HitUsAt(Door) < CaptionUs;
    };
    const bool bWest = Fresh(Zomb::Entrance::West), bSide = Fresh(Zomb::Entrance::Side);
    if (bWest && bSide)
        return TEXT("BOTH ENTRANCES BREACHED");
    if (bWest)
        return TEXT("WEST DOORS BREACHED   /   ") + Bearing(Zomb::Entrance::West);
    return bSide ? TEXT("SIDE GATE BREACHED   /   ") + Bearing(Zomb::Entrance::Side) : FString();
}

FString AZombGameMode::Bearing(Zomb::Entrance Door) const
{
    const auto* Player = Defender();
    if (!Player)
        return {};
    const auto& Plan = Zomb::Cathedral();
    const FVector Way = Zomb::World(Door == Zomb::Entrance::West ? Plan.WestDoor : Plan.SideGate) - Player->Feet();
    const double Turn = FRotator::NormalizeAxis(Way.Rotation().Yaw - Player->GetControlRotation().Yaw);
    return FMath::Abs(Turn) <= 45 ? TEXT("AHEAD") : FMath::Abs(Turn) >= 135 ? TEXT("BEHIND") :
        Turn > 0 ? TEXT("RIGHT") : TEXT("LEFT");
}

void AZombGameMode::StartDrill()
{
    // Each siege shuffles its runners. Pass the logged seed back to repeat one.
    int32 Seed = 0;
    if (!FParse::Value(FCommandLine::Get(), TEXT("ZombSeed="), Seed))
        Seed = FMath::Rand();
    UE_LOG(LogTemp, Display, TEXT("Zomb siege from wave %d. Repeat it with -ZombSeed=%d"), FirstWave + 1, Seed);
    StartSiege(Zomb::PlanSiege(static_cast<uint32>(Seed)), FirstWave);
}

void AZombGameMode::StartSiege(const Zomb::SpawnPlan& Plan, int32 Wave)
{
    if (bStarted || !Defender())
        return;

    const bool bDiagnostic = !LightsOn();
    Run.Restart(Plan, Wave);
    if (bDiagnostic)
        Run.ToggleDiagnostic();
    LastLungeUs.fill(-1);
    bStarted = true;
    if (!SoundSpace)
        LoadDrillAudio();
    SyncActors();
    const auto Now = Run.State().ElapsedUs;
    PlayBell(Zomb::ArrivalsBetween(Run.State(), Now, Now + 1));
    BeginWave();
    SetPowerAudio();
}

// Runs once at the bell that opens each wave. The siege itself carries on, so
// nothing here may restart the run.
void AZombGameMode::BeginWave()
{
    const auto& Wave = Zomb::Waves[static_cast<std::size_t>(Run.WaveIndex())];
    RecordPose(*FString::Printf(TEXT("wave %d%s"), Run.WaveIndex() + 1,
        Wave.PowerTrips ? TEXT(" (power trip)") : TEXT("")));
    if (Wave.PowerTrips)
    {
        const bool bWasOn = LightsOn();
        Run.TripPower();
        if (bWasOn)
            ApplyPower();
    }
}

// T sits beside R, so it does nothing during a siege. Pause first, then press it twice.
void AZombGameMode::PressReset()
{
    if (bStarted && Run.State().Result == Zomb::Outcome::Running && !ConfirmingReset())
        Asking = UGameplayStatics::IsGamePaused(this) ? Question::Reset : Question::None;
    else
        RestartDrill();
}

void AZombGameMode::RestartDrill()
{
    UGameplayStatics::SetGamePaused(this, false);
    Asking = Question::None;
    for (auto& Enemy : Walkers)
    {
        if (Enemy)
            Enemy->Destroy();
        Enemy = nullptr;
    }
    Run.Restart(Zomb::PlanSiege(0), FirstWave);
    StopDrillCues();
    Profile = {};
    bStarted = false;
    LastTrapUs = -1;
    bSwingPending = bRepairHeld = false;
    LastPistolShotUs = -Zomb::Encounter::PistolCooldownUs;
    LastShotgunShotUs = -2 * Zomb::Encounter::PumpCooldownUs;
    SwingStartUs = -1;
    LastDryFireUs = LastBellUs = -1;
    Announced = {};
    PlayerSteps = {};
    EnemySteps = {};
    Clock = {};
    Cathedral->ResetPlanks();
    Cathedral->Sync(Run.State());
    Cathedral->SetWorkLights(LightsOn());
    Cathedral->SetDawn(false);
    SetPowerAudio();
    if (auto* Player = Defender())
    {
        Player->StopInput();
        Player->SetActorLocationAndRotation(StartPoint->GetActorLocation(), FaceWest,
            false, nullptr, ETeleportType::TeleportPhysics);
        if (auto* Controller = Player->GetController())
            Controller->SetControlRotation(FaceWest);
    }
    RecordPose(TEXT("reset"));
}

void AZombGameMode::PauseDrill()
{
    if (!bStarted || Run.State().Result != Zomb::Outcome::Running)
        return;
    if (auto* Player = Defender())
        Player->StopInput(true);
    Profile.Discontinuity();
    Asking = Question::None;
    UGameplayStatics::SetGamePaused(this, !UGameplayStatics::IsGamePaused(this));
}

// During a siege Escape only pauses and resumes. The start and end screens have nothing to lose.
void AZombGameMode::PressEscape()
{
    if (bStarted && Run.State().Result == Zomb::Outcome::Running)
        PauseDrill();
    else
        QuitGame();
}

void AZombGameMode::PressQuit()
{
    if (bStarted && UGameplayStatics::IsGamePaused(this))
        Asking = Question::Quit;
}

// A different key confirms, so a double tap cannot lose a siege.
void AZombGameMode::PressEnter()
{
    if (ConfirmingQuit())
        QuitGame();
    else if (!bStarted)
        StartDrill();
}

void AZombGameMode::QuitGame()
{
    UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}

void AZombGameMode::ToggleLights()
{
    const bool bWasOn = LightsOn();
    Run.ToggleDiagnostic();
    if (bWasOn != LightsOn())
        ApplyPower();
}

void AZombGameMode::ApplyPower()
{
    Cathedral->SetWorkLights(LightsOn());
    SetPowerAudio();
    if (LightsOn())
    {
        PlayCue(Zomb::Cue::Click, Zomb::World(Zomb::Cathedral().Breaker) + FVector(0, 0, 150), 0.85f);
        CheckTraps();
    }
    else
        PlayCue(Zomb::Cue::PowerTrip, Zomb::World(Zomb::Cathedral().Breaker) + FVector(0, 0, 90), 0.55f);
    RecordPose(LightsOn() ? TEXT("work lights") : TEXT("emergency lights"));
}

void AZombGameMode::CaptureView()
{
    const auto* Client = GetWorld()->GetGameViewport();
    if (!Client || !Client->Viewport || FScreenshotRequest::IsScreenshotRequested())
        return;
    const FIntPoint Viewport = Client->Viewport->GetSizeXY();
    UE_LOG(LogTemp, Display, TEXT("Zomb capture requested. Viewport %d x %d, lights %s, HUD %s"),
        Viewport.X, Viewport.Y, LightsOn() ? TEXT("on") : TEXT("off"), bLargeHud ? TEXT("large") : TEXT("default"));
    RecordPose(TEXT("capture"));
    FScreenshotRequest::RequestScreenshot(true, true);
}

void AZombGameMode::SyncActors()
{
    Cathedral->Sync(Run.State());
    for (int32 I = 0; I < Walkers.Num(); ++I)
    {
        auto& Enemy = Walkers[I];
        if (Run.State().Walkers[I].Health <= 0)
        {
            if (Enemy)
                Enemy->Destroy();
            Enemy = nullptr;
        }
        else if (!Enemy)
        {
            // Failed spawns stay queued at the exterior grille. Never adjust
            // through the wall to an open space inside the cathedral.
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
            const auto& Walker = Run.State().Walkers[I];
            const auto Size = Zomb::Stats(Walker.Kind);
            const FVector Spawn = Zomb::World(Zomb::ApproachPoint(Walker.Door, Walker.Lane, -570))
                + FVector(0, 0, FMath::Max(Size.HalfHeight, 88.f) + 3);
            // Check the actual size before growing the default capsule.
            if (GetWorld()->OverlapBlockingTestByChannel(Spawn, FQuat::Identity, ECC_GameTraceChannel1,
                FCollisionShape::MakeCapsule(Size.Radius, Size.HalfHeight)))
                continue;
            const FRotator Facing = Walker.Door == Zomb::Entrance::West ? FRotator::ZeroRotator : FaceWest;
            Enemy = GetWorld()->SpawnActor<AZombWalker>(Spawn, Facing, Params);
            if (Enemy)
                Enemy->Assemble(*Cathedral, I, Walker.Kind);
        }
        if (Enemy)
            Enemy->Pose(Run.State().ElapsedUs, Run.State().Walkers[I]);
    }
}

void AZombGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* Player = Defender();
    if (!Active() || !Player)
        return;

    const auto& State = Run.State();
    const auto Before = State.ElapsedUs;
    const auto FirstRepair = State.FirstRepairUs;
    const int32 Wave = Run.WaveIndex();
    const bool bWasLull = Run.Lull();
    const bool bWasOpen = Run.Breached();
    const bool bSideWasOpen = Run.Breached(Zomb::Entrance::Side);
    const auto Door = State.RepairDoor;
    const auto Boards = State.BoardsAt(Door);
    const int32 Health = State.Health;

    if (bSwingPending && Before - SwingStartUs >= AxeContactUs)
    {
        bSwingPending = false;
        ResolveAttack(true);
    }

    static const Zomb::Routes Paths(Zomb::Cathedral());
    Zomb::Encounter::Targets Contacts{};
    Zomb::QueuePositions Outside{};
    for (int32 I = 0; I < Walkers.Num(); ++I)
        if (Walkers[I] && Walkers[I]->IsOutside())
            Outside[I] = Zomb::Position(Walkers[I]->Feet());
    const FVector Goal = Player->PursuitFeet();
    for (int32 I = 0; I < Walkers.Num(); ++I)
    {
        if (auto* Enemy = Walkers[I].Get())
        {
            Contacts[I] = Enemy->Pursue(Run, Paths, Goal, Zomb::QueueAhead(State, Outside, I));
        }
    }

    const bool bNear = Zomb::InRepairRange(Zomb::Position(Player->Feet()), Door);
    const bool bClear = DoorClear(Door);
    if (!bNear || !bClear)
        bRepairHeld = false;

    if (State.BreakerStartUs >= 0 && !NearBreaker())
        ReleaseBreaker();
    const bool bWasPowered = LightsOn();
    const auto BeforeContacts = State.Walkers;
    const Zomb::BoardAudioSnapshot BeforeBoards(State);
    const int32 Shells = State.Shells;
    Run.Advance(Clock.Tick(DeltaSeconds, FApp::GetDeltaTime()),
        {bRepairHeld, bNear, bClear, Player->Sprinting(), Door}, Contacts);
    BeforeBoards.ForEachChange(State, [this](Zomb::Entrance Entrance, std::size_t Index,
        int OldHealth, int NewHealth, bool bBreach)
    {
        PlayBoardChange(Entrance, Index, OldHealth, NewHealth, bBreach);
    });
    if (State.Shells > Shells)
        PlayCue(Zomb::Cue::Click, Player->Muzzle(), 0.6f, 0.9f);
    for (int32 I = 0; I < Walkers.Num(); ++I)
    {
        const auto& Old = BeforeContacts[I];
        const auto& Now = State.Walkers[I];
        if (!Walkers[I])
            continue;
        if (Now.Kind == Zomb::EnemyKind::Runner && Now.Tell.Aim == Zomb::Target::Player)
        {
            if (!Now.Tell.Dashing && Now.Tell.DueUs != Old.Tell.DueUs)
                PlayGasp(Walkers[I]->GetActorLocation());
        }
        else if (Now.Tell.Aim != Zomb::Target::None && Now.Tell.DueUs != Old.Tell.DueUs &&
            (LastLungeUs[I] < 0 || State.ElapsedUs - LastLungeUs[I] >= Zomb::Encounter::WalkerCooldownUs))
        {
            LastLungeUs[I] = State.ElapsedUs;
            PlayCue(Now.Kind == Zomb::EnemyKind::Brute ? Zomb::Cue::Brute : Zomb::Cue::Lunge,
                Walkers[I]->GetActorLocation(), 0.72f);
        }
        if (Now.LastAttackUs != Old.LastAttackUs && Contacts[I] == Zomb::Target::Player)
            PlayCue(Zomb::Cue::Impact, Player->AimOrigin(), 0.9f, 0.83f);
    }
    const bool bRunning = State.Result == Zomb::Outcome::Running;
    const auto Arrived = Zomb::ArrivalsBetween(State, Before + 1, State.ElapsedUs + 1);
    if (Arrived.West || Arrived.Side)
        PlayBell(Arrived);
    if (!bWasPowered && LightsOn())
        ApplyPower();
    if (bRunning && Run.WaveIndex() != Wave)
        BeginWave();
    if (bRunning && !bWasLull && Run.Lull())
    {
        const auto NextUs = (Run.WaveIndex() + 1) * Zomb::Encounter::WaveUs;
        PlayBell(Zomb::ArrivalsBetween(State, NextUs, NextUs + Zomb::Encounter::AssaultUs));
        RecordPose(TEXT("lull"));
    }
    CheckTraps();
    // A press lost to damage or obstruction must be repeated.
    if (State.CarriedPlank < 0 || State.Health != Health || State.BoardsAt(Door) != Boards)
        bRepairHeld = false;
    SyncActors();
    PlayMovementAudio(*Player);

    if (!bWasOpen && Run.Breached())
        RecordPose(TEXT("west breach"));
    if (!bSideWasOpen && Run.Breached(Zomb::Entrance::Side))
        RecordPose(TEXT("side breach"));
    if (State.FirstRepairUs != FirstRepair)
        RecordPose(TEXT("board fitted"));
    if (bProfile)
        SampleProfile(Before);
    if (!bRunning)
    {
        Player->StopInput();
        if (State.Result == Zomb::Outcome::Dawn)
        {
            PlayBell({true, true});
            Cathedral->SetDawn(true);
        }
        for (auto& Enemy : Walkers)
            if (Enemy)
                Enemy->GetMovementComponent()->StopMovementImmediately();
        RecordPose(State.Result == Zomb::Outcome::Dawn ? TEXT("dawn") : TEXT("dead"));
    }
}

void AZombGameMode::SampleProfile(int64 Before)
{
    const auto& State = Run.State();
    int32 Living = 0;
    for (const auto& Enemy : Walkers)
        if (Enemy)
            ++Living;
    Profile.Tick(FPlatformTime::Seconds(), Living);
    const bool bFinished = State.Result != Zomb::Outcome::Running;
    if (Before == 0 || Before / 1'000'000 != State.ElapsedUs / 1'000'000 || bFinished)
        Profile.ObserveMemory(FPlatformMemory::GetStats().UsedPhysical);
    if (bFinished && Profile.Samples())
    {
        Profile.Finish();
        UE_LOG(LogTemp, Display,
            TEXT("Zomb profile (game tick intervals) n=%d p50=%.3f p95=%.3f p99=%.3f ms ")
            TEXT("max sampled process memory=%.1f MiB peak walkers=%d"),
            static_cast<int32>(Profile.Samples()), Profile.Percentile(50), Profile.Percentile(95),
            Profile.Percentile(99), static_cast<double>(Profile.MaxResidentBytes()) / 1048576.0, Profile.PeakEnemies());
    }
}

void AZombGameMode::RecordPose(const TCHAR* Event) const
{
    if (const auto* Player = Defender())
    {
        UE_LOG(LogTemp, Display, TEXT("Zomb %s  t=%.6f  hp=%d  eyes=%s  aim=%s"),
            Event, Run.State().ElapsedUs / 1e6, Run.State().Health,
            *Player->AimOrigin().ToString(), *Player->GetControlRotation().ToString());
    }
}
