#include "ZombGameMode.h"

#include "BoardAudio.h"
#include "CollisionShape.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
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
    bProfile = FParse::Param(FCommandLine::Get(), TEXT("ZombProfile"));
    Cathedral = GetWorld()->SpawnActor<AZombCathedral>();
    if (!Cathedral || !Cathedral->Build())
    {
        ErrorMessage = TEXT("Could not create the cathedral. Check the engine BasicShapes content.");
        return;
    }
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

bool AZombGameMode::BellCaption() const
{
    return LastBellUs >= 0 && Run.State().ElapsedUs - LastBellUs < 2'000'000;
}

void AZombGameMode::StartDrill()
{
    Zomb::SpawnPlan Plan{};
    if (FParse::Param(FCommandLine::Get(), TEXT("ZombBothEntrances")))
        for (std::size_t I = 1; I < Plan.size(); I += 2)
            Plan[I].Door = Zomb::Entrance::Side;
    if (FParse::Param(FCommandLine::Get(), TEXT("ZombMixed")))
    {
        Plan[0].Kind = Zomb::EnemyKind::Runner;
        Plan[1].Kind = Zomb::EnemyKind::Brute;
    }
    StartAssault(Plan);
}

void AZombGameMode::StartAssault(const Zomb::SpawnPlan& Plan)
{
    if (bStarted || !Defender())
        return;

    Run.Restart(Plan);
    LastLungeUs.fill(-1);
    bStarted = true;
    if (!SoundSpace)
        LoadDrillAudio();
    SetPowerAudio();
    SyncActors();
    PlayBell();
    RecordPose(TEXT("assault"));
}

void AZombGameMode::RestartDrill()
{
    UGameplayStatics::SetGamePaused(this, false);
    for (auto& Enemy : Walkers)
    {
        if (Enemy)
            Enemy->Destroy();
        Enemy = nullptr;
    }
    Run.Restart();
    StopDrillCues();
    Profile = {};
    bStarted = false;
    bLights = true;
    bSwingPending = bRepairHeld = false;
    SwingStartUs = -1;
    LastDryFireUs = LastBellUs = -1;
    PlayerSteps = {};
    EnemySteps = {};
    Clock = {};
    Cathedral->ResetPlanks();
    Cathedral->Sync(Run.State());
    Cathedral->SetWorkLights(bLights);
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
        Player->StopInput();
    Profile.Discontinuity();
    UGameplayStatics::SetGamePaused(this, !UGameplayStatics::IsGamePaused(this));
}

void AZombGameMode::ToggleLights()
{
    bLights = !bLights;
    Cathedral->SetWorkLights(bLights);
    SetPowerAudio();
    if (!bLights)
        PlayCue(Zomb::Cue::PowerTrip, Zomb::World(Zomb::Cathedral().Breaker) + FVector(0, 0, 90), 0.55f);
    RecordPose(bLights ? TEXT("work lights") : TEXT("emergency lights"));
}

void AZombGameMode::CaptureView()
{
    const auto* Client = GetWorld()->GetGameViewport();
    if (!Client || !Client->Viewport || FScreenshotRequest::IsScreenshotRequested())
        return;
    const FIntPoint Viewport = Client->Viewport->GetSizeXY();
    UE_LOG(LogTemp, Display, TEXT("Zomb capture requested. Viewport %d x %d, lights %s, HUD %s"),
        Viewport.X, Viewport.Y, bLights ? TEXT("on") : TEXT("off"), bLargeHud ? TEXT("large") : TEXT("default"));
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
    for (int32 I = 0; I < Walkers.Num(); ++I)
    {
        if (auto* Enemy = Walkers[I].Get())
        {
            Contacts[I] = Enemy->Pursue(Run, Paths, Player->Feet(), Zomb::QueueAhead(State, Outside, I));
        }
    }

    const bool bNear = Zomb::InRepairRange(Zomb::Position(Player->Feet()), Door);
    const bool bClear = DoorClear(Door);
    if (!bNear || !bClear)
        bRepairHeld = false;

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
    bool bNewPair = false;
    for (int32 I = 0; I < Walkers.Num(); ++I)
    {
        const auto& Old = BeforeContacts[I];
        const auto& Now = State.Walkers[I];
        bNewPair |= !Old.Spawned && Now.Spawned;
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
    if (bNewPair)
        PlayBell();
    // A press lost to damage or obstruction must be repeated.
    if (State.CarriedPlank < 0 || State.Health != Health || State.BoardsAt(Door) != Boards)
        bRepairHeld = false;
    SyncActors();
    PlayMovementAudio(*Player);

    if (Before < Zomb::Encounter::AssaultUs && State.ElapsedUs >= Zomb::Encounter::AssaultUs)
        RecordPose(TEXT("lull"));
    if (!bWasOpen && Run.Breached())
        RecordPose(TEXT("west breach"));
    if (!bSideWasOpen && Run.Breached(Zomb::Entrance::Side))
        RecordPose(TEXT("side breach"));
    if (State.FirstRepairUs != FirstRepair)
        RecordPose(TEXT("board fitted"));
    if (bProfile)
        SampleProfile(Before);
    if (State.Result != Zomb::Outcome::Running)
    {
        Player->StopInput();
        for (auto& Enemy : Walkers)
            if (Enemy)
                Enemy->GetMovementComponent()->StopMovementImmediately();
        RecordPose(State.Result == Zomb::Outcome::Dead ? TEXT("dead") :
            State.Result == Zomb::Outcome::Passed ? TEXT("passed") :
            State.Result == Zomb::Outcome::Held ? TEXT("held") : TEXT("missed deadline"));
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
