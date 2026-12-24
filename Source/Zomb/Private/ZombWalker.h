#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Pursuit.h"
#include "ZombWalker.generated.h"

class AZombCathedral;
class UPrimitiveComponent;
class UStaticMeshComponent;
namespace Zomb { class Encounter; }

UCLASS()
class AZombWalker final : public ACharacter
{
    GENERATED_BODY()

public:
    AZombWalker();
    void Assemble(AZombCathedral& Scene, int32 Index);
    void Pursue(Zomb::Encounter& Run, const Zomb::Routes& Paths, FVector PlayerFeet, int32 Ahead);
    static bool ClearPath(const UWorld& World, Zomb::Point From, Zomb::Point To);
    FVector Feet() const;
    int32 Id() const { return Slot; }
    bool IsHead(const UPrimitiveComponent* Piece) const;
    bool IsOutside() const { return !bEntered; }

private:
    void Pose(int64 NowUs, bool bStaggered);

    int32 Slot = -1;
    bool bEntered = false;
    bool bLowStrike = false;
    int64 ReplanUs = 0;
    int64 FollowThroughUs = 0;
    FVector Destination = FVector::ZeroVector;
    Zomb::Windup Tell;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Arms;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Legs;
};
