#include "ZombWalker.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "ZombCathedral.h"

namespace
{
// A short inhalation from filtered noise, one voice per dash.
void Gasp(USceneComponent* Root)
{
    constexpr int32 Rate = 24000;
    FRandomStream Noise(52);
    TArray<int16> Samples;
    float Breath = 0;
    for (int32 I = 0; I < Rate / 3; ++I)
    {
        const float T = 3.f * I / Rate;
        Breath += (Noise.FRandRange(-1.f, 1.f) - Breath) * (0.15f + T * 0.3f);
        Samples.Add(static_cast<int16>(Breath * 26000 * FMath::Sin(PI * T)));
    }
    auto* Wave = NewObject<USoundWaveProcedural>();
    Wave->SetSampleRate(Rate);
    Wave->NumChannels = 1;
    Wave->Duration = 1.f / 3;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
    auto* Falloff = NewObject<USoundAttenuation>();
    Falloff->Attenuation.AttenuationShapeExtents.X = 200;
    Falloff->Attenuation.FalloffDistance = 800;
    if (auto* Voice = UGameplayStatics::SpawnSoundAttached(Wave, Root, NAME_None, FVector::ZeroVector,
        EAttachLocation::KeepRelativeOffset, true, 1, 1, 0, Falloff))
        Voice->FadeOut(0.4f, 0);
}
}

AZombWalker::AZombWalker()
{
    AutoPossessAI = EAutoPossessAI::Disabled;
    auto* Body = GetCapsuleComponent();
    Body->InitCapsuleSize(34.f, 88.f);
    Body->SetCollisionObjectType(ECC_GameTraceChannel1);
    Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
    Body->CanCharacterStepUpOn = ECB_No;
    auto* Movement = GetCharacterMovement();
    Movement->bRunPhysicsWithNoController = true;
    Movement->MaxWalkSpeed = 138.f;
    Movement->MaxStepHeight = 40.f;
    Movement->bUseRVOAvoidance = true;
    Movement->AvoidanceConsiderationRadius = 150.f;
}

void AZombWalker::Assemble(AZombCathedral& Scene, int32 Index, Zomb::EnemyKind Kind)
{
    Slot = Index;
    const auto Size = Zomb::Stats(Kind);
    GetCapsuleComponent()->SetCapsuleSize(Size.Radius, Size.HalfHeight);
    GetCharacterMovement()->MaxWalkSpeed = Size.Speed;
    auto* Root = GetRootComponent();
    const double W = Size.Radius / 34.0, H = Size.HalfHeight / 88.0;
    const FColor Coat = Kind == Zomb::EnemyKind::Runner ? FColor(210, 133, 34) :
        Kind == Zomb::EnemyKind::Brute ? FColor(65, 100, 121) : FColor(149, 50, 56);
    const FColor Limbs(93, 55, 66);
    Torso = Scene.Part(Root, {0, 0, 14 * H}, {36 * W, 44 * W, 68 * H}, Coat, true);
    Head = Scene.Part(Root, {7, 0, 65 * H}, {30, 29, 31}, {238, 185, 148}, true);
    Eyes = Scene.Part(Root, {22, 0, 65 * H + 3}, {2, 26, 6}, {43, 29, 32});
    for (int32 Side : {-1, 1})
    {
        Arms.Add(Scene.Part(Root, {}, {70 * H, 14 * W, 14 * W}, Coat, true));
        Legs.Add(Scene.Part(Root, {0, Side * 12.0 * W, -53 * H}, {19 * W, 17 * W, 68 * H}, Limbs, true));
    }
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

bool AZombWalker::IsHead(const UPrimitiveComponent* Piece) const
{
    return Piece == Head.Get();
}

FVector AZombWalker::Feet() const
{
    return GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

bool AZombWalker::ClearPath(const UWorld& World, Zomb::Point From, Zomb::Point To, float Radius)
{
    const FVector A = Zomb::World(From);
    const FVector B = Zomb::World(To);
    if (FMath::Abs(A.Z - B.Z) > FVector::Dist2D(A, B) * 0.8 + 35)
        return false;

    // Follow the walkable grade without treating a stair nosing as a wall.
    // Actual movement still uses the full grounded character capsule.
    const FVector Lift(0, 0, Zomb::ProbeLift);
    return !World.SweepTestByObjectType(A + Lift, B + Lift, FQuat::Identity,
        FCollisionObjectQueryParams(ECC_WorldStatic),
        FCollisionShape::MakeCapsule(Radius, Zomb::ProbeHalfHeight));
}

Zomb::Target AZombWalker::Pursue(const Zomb::Encounter& Run, const Zomb::Routes& Paths,
                                FVector PlayerFeet, int32 Ahead)
{
    using Zomb::Target;
    const auto& State = Run.State();
    const auto Now = State.ElapsedUs;
    const FVector Here = Feet();
    const auto& Enemy = State.Walkers[Slot];
    const bool bStaggered = Now < Enemy.StaggerUntilUs;
    if (!bEntered && Zomb::Entered(Zomb::Position(Here), Enemy.Door))
        bEntered = true;

    const bool bCommitted = Enemy.Kind != Zomb::EnemyKind::Walker && Enemy.Tell.Aim == Target::Player;
    const FVector Heading = bCommitted ? GetActorForwardVector() : (PlayerFeet - Here).GetSafeNormal2D();
    const bool bDashRange = Enemy.Kind == Zomb::EnemyKind::Runner && bEntered && !bCommitted &&
        Run.CanWalkerAttack(Slot) && FVector::Dist(Here, PlayerFeet) <= 325 &&
        ClearPath(*GetWorld(), Zomb::Position(Here), Zomb::Position(PlayerFeet));
    const bool bInArc = Zomb::InStrikeArc(Enemy.Kind, Zomb::Position(Here), Zomb::Position(Heading),
        Zomb::Position(PlayerFeet));
    GetCharacterMovement()->MaxWalkSpeed = Enemy.Tell.Dashing ? 620.f : Zomb::Stats(Enemy.Kind).Speed;

    Target Strike = Target::None;
    if (!bEntered && !Run.Breached(Enemy.Door))
    {
        Destination = Zomb::World(Zomb::QueueSlot(Enemy.Lane, Ahead, Enemy.Door));
        if (Ahead == 0 && FVector::Dist2D(Here, Destination) <= 14)
            Strike = Target::Board;
    }
    else if ((bInArc || bDashRange) &&
        !GetWorld()->LineTraceTestByObjectType(Here + FVector(0, 0, 110), PlayerFeet + FVector(0, 0, 110),
            FCollisionObjectQueryParams(ECC_WorldStatic)))
    {
        Destination = PlayerFeet;
        Strike = bInArc ? Target::Player : Target::DashRange;
        ReplanUs = 0;
    }
    else if (bCommitted)
    {
        Destination = Here + Heading * 100;
    }
    else if (!bEntered)
    {
        Destination = Zomb::World(Zomb::ApproachPoint(Enemy.Door, Enemy.Lane, 100));
    }
    else if (Now >= ReplanUs || FVector::Dist2D(Here, Destination) < 22)
    {
        const float Radius = Zomb::Stats(Enemy.Kind).Radius - 1;
        // A defender against a wall may not fit the brute's sweep. Use
        // player clearance on links to that endpoint only. Sweeping out
        // of an initial overlap need not give the same result as sweeping in.
        const bool bTightGoal = Enemy.Kind == Zomb::EnemyKind::Brute &&
            GetWorld()->OverlapAnyTestByObjectType(PlayerFeet + FVector(0, 0, Zomb::ProbeLift),
                FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic),
                FCollisionShape::MakeCapsule(Radius, Zomb::ProbeHalfHeight));
        Destination = Zomb::World(Paths.Next(Zomb::Position(Here), Zomb::Position(PlayerFeet),
            [&](auto A, auto B)
            {
                const bool bEndpoint = bTightGoal && (Zomb::World(A) == PlayerFeet || Zomb::World(B) == PlayerFeet);
                return ClearPath(*GetWorld(), A, B, bEndpoint ? Zomb::Stats(Zomb::EnemyKind::Walker).Radius - 1 : Radius);
            }));
        ReplanUs = Now + 160'000;
    }

    const FVector Direction = (Destination - Here).GetSafeNormal2D();
    if (bCommitted)
    {
        if (Enemy.Tell.Dashing && Strike != Target::Player)
            AddMovementInput(Heading, 1.f, true);
        else
            GetCharacterMovement()->StopMovementImmediately();
        return Strike;
    }
    if (!bStaggered && Strike == Target::None && FVector::Dist2D(Here, Destination) > 10)
        AddMovementInput(Direction, 1.f, true);
    else
        GetCharacterMovement()->StopMovementImmediately();

    if (Strike == Target::Board)
        SetActorRotation(FRotator(0, Enemy.Door == Zomb::Entrance::West ? 0 : 180, 0));
    else if (!Direction.IsNearlyZero())
        SetActorRotation(Direction.Rotation());
    return Strike;
}

void AZombWalker::Pose(int64 NowUs, const Zomb::Walker& State)
{
    const bool bStaggered = NowUs < State.StaggerUntilUs;
    const bool bContact = !bStaggered && State.LastAttackUs >= 0 && NowUs - State.LastAttackUs < 140'000;
    const bool bRaised = State.Tell.Aim != Zomb::Target::None;
    const auto Size = Zomb::Stats(State.Kind);
    const double W = Size.Radius / 34.0, H = Size.HalfHeight / 88.0;
    const bool bCrouch = State.Kind == Zomb::EnemyKind::Runner &&
        State.Tell.Aim == Zomb::Target::Player && !State.Tell.Dashing;
    if (bCrouch && GaspDueUs != State.Tell.DueUs)
    {
        GaspDueUs = State.Tell.DueUs;
        Gasp(GetRootComponent());
    }
    const double Lean = bCrouch ? 48 : State.Tell.Dashing ? 26 : 0;
    const double Drop = bCrouch ? 24 : 0;
    Torso->SetRelativeLocationAndRotation({Lean / 3, 0, 14 * H - Drop * 0.6}, FRotator(-Lean, 0, 0));
    const double Raise = State.Kind == Zomb::EnemyKind::Brute ? 83 : 42;
    const double Phase = NowUs * 0.000008 + Slot * 1.5;
    const double Stride = FMath::Sin(Phase) * FMath::Min(1.0, GetVelocity().Size2D() / 138.0);
    for (int32 I = 0; I < 2; ++I)
    {
        const double Side = I == 0 ? -1.0 : 1.0;
        const double Angle = bContact ? (State.LowStrike ? -28.0 : 0.0) : bCrouch ? -125.0 : bRaised ? Raise :
            bStaggered ? -85.0 : -57.0 + Side * Stride * 12.0;
        const FRotator Swing(Angle, 0, 0);
        const FVector Shoulder(bContact && State.LowStrike ? 9 : 0, Side * (bContact ? 22.0 : 29.0) * W, 38 * H - Drop);
        Arms[I]->SetRelativeLocationAndRotation(Shoulder + Swing.Vector() * (35 * H), Swing);
        Legs[I]->SetRelativeRotation(FRotator(Side * Stride * 19.0, 0, 0));
    }
    const FVector Crown(bStaggered ? -8.0 : 7.0 + Lean * 0.65, 0, 65 * H - Drop - Lean / 3);
    Head->SetRelativeLocation(Crown);
    Eyes->SetRelativeLocation(Crown + FVector(15, 0, 3));
}
