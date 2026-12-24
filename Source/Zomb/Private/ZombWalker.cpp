#include "ZombWalker.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ZombCathedral.h"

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

void AZombWalker::Assemble(AZombCathedral& Scene, int32 Index)
{
    Slot = Index;
    auto* Root = GetRootComponent();
    const FColor Coat(149, 50, 56);
    const FColor Limbs(93, 55, 66);
    Scene.Part(Root, {0, 0, 14}, {36, 44, 68}, Coat, true);
    Head = Scene.Part(Root, {7, 0, 65}, {30, 29, 31}, {238, 185, 148}, true);
    Scene.Part(Root, {22, 0, 68}, {2, 26, 6}, {43, 29, 32});
    for (int32 Side : {-1, 1})
    {
        Arms.Add(Scene.Part(Root, {14, Side * 29.0, 12}, {70, 14, 14}, Coat, true));
        Legs.Add(Scene.Part(Root, {0, Side * 12.0, -53}, {19, 17, 68}, Limbs, true));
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

bool AZombWalker::ClearPath(const UWorld& World, Zomb::Point From, Zomb::Point To)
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
        FCollisionShape::MakeCapsule(Zomb::ProbeRadius, Zomb::ProbeHalfHeight));
}

void AZombWalker::Pursue(Zomb::Encounter& Run, const Zomb::Routes& Paths, FVector PlayerFeet, int32 Ahead)
{
    using Zomb::Target;
    const auto& State = Run.State();
    const auto Now = State.ElapsedUs;
    const FVector Here = Feet();
    const bool bStaggered = Now < State.Walkers[Slot].StaggerUntilUs;
    if (!bEntered && Here.X >= 45)
        bEntered = true;

    Target Strike = Target::None;
    if (!bEntered && !Run.Breached())
    {
        Destination = Zomb::World(Zomb::QueueSlot(Slot, Ahead));
        if (Ahead == 0 && FVector::Dist2D(Here, Destination) <= 14)
            Strike = Target::Board;
    }
    else if (FVector::Dist(Here, PlayerFeet) <= 96 &&
        !GetWorld()->LineTraceTestByObjectType(Here + FVector(0, 0, 110), PlayerFeet + FVector(0, 0, 110),
            FCollisionObjectQueryParams(ECC_WorldStatic)))
    {
        Destination = PlayerFeet;
        Strike = Target::Player;
        ReplanUs = 0;
    }
    else if (!bEntered)
    {
        Destination = {100, Zomb::QueueSlot(Slot, 0).Y, 0};
    }
    else if (Now >= ReplanUs || FVector::Dist2D(Here, Destination) < 22)
    {
        Destination = Zomb::World(Paths.Next(Zomb::Position(Here), Zomb::Position(PlayerFeet),
            [this](auto A, auto B) { return ClearPath(*GetWorld(), A, B); }));
        ReplanUs = Now + 160'000;
    }

    const Target Impact = Tell.Update(Now, Run.CanWalkerAttack(Slot) ? Strike : Target::None);
    if (Impact != Target::None)
        bLowStrike = Impact == Target::Board && State.Boards[0] == 0;
    if ((Impact == Target::Board && Run.AttackBoard(Slot)) ||
        (Impact == Target::Player && Run.AttackPlayer(Slot)))
        FollowThroughUs = Now + 140'000;

    const FVector Direction = (Destination - Here).GetSafeNormal2D();
    if (!bStaggered && Strike == Target::None && FVector::Dist2D(Here, Destination) > 10)
        AddMovementInput(Direction, 1.f, true);
    else
        GetCharacterMovement()->StopMovementImmediately();

    if (Strike == Target::Board)
        SetActorRotation(FRotator::ZeroRotator);
    else if (!Direction.IsNearlyZero())
        SetActorRotation(Direction.Rotation());
    Pose(Now, bStaggered);
}

void AZombWalker::Pose(int64 NowUs, bool bStaggered)
{
    const double Phase = NowUs * 0.000008 + Slot * 1.5;
    const double Stride = FMath::Sin(Phase) * FMath::Min(1.0, GetVelocity().Size2D() / 138.0);
    for (int32 I = 0; I < 2; ++I)
    {
        const double Side = I == 0 ? -1.0 : 1.0;
        const bool bContact = !bStaggered && NowUs < FollowThroughUs;
        const double Angle = bContact ? (bLowStrike ? -28.0 : 0.0) : Tell.Raised() ? 42.0 :
            bStaggered ? -85.0 : -57.0 + Side * Stride * 12.0;
        const FRotator Swing(Angle, 0, 0);
        const FVector Shoulder(bContact && bLowStrike ? 9 : 0, Side * (bContact ? 22.0 : 29.0), 38);
        Arms[I]->SetRelativeLocationAndRotation(Shoulder + Swing.Vector() * 35, Swing);
        Legs[I]->SetRelativeRotation(FRotator(Side * Stride * 19.0, 0, 0));
    }
    Head->SetRelativeLocation({bStaggered ? -8.0 : 7.0, 0, 65});
}
