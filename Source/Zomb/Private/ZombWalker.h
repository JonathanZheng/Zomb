#pragma once

#include "CoreMinimal.h"
#include "Encounter.h"
#include "GameFramework/Character.h"
#include "Pursuit.h"
#include "ZombWalker.generated.h"

class AZombCathedral;
class UPrimitiveComponent;
class UStaticMeshComponent;

UCLASS()
class AZombWalker final : public ACharacter
{
    GENERATED_BODY()

public:
    AZombWalker();
    void Assemble(AZombCathedral& Scene, int32 Index, Zomb::EnemyKind Kind = Zomb::EnemyKind::Walker);
    Zomb::Target Pursue(const Zomb::Encounter& Run, const Zomb::Routes& Paths, FVector PlayerFeet, int32 Ahead);
    void Pose(int64 NowUs, const Zomb::Walker& State);
    static bool ClearPath(const UWorld& World, Zomb::Point From, Zomb::Point To,
        float Radius = Zomb::ProbeRadius);
    FVector Feet() const;
    int32 Id() const { return Slot; }
    bool IsHead(const UPrimitiveComponent* Piece) const;
    bool IsOutside() const { return !bEntered; }

private:
    int32 Slot = -1;
    bool bEntered = false;
    int64 GaspDueUs = -1;
    int64 ReplanUs = 0;
    FVector Destination = FVector::ZeroVector;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Torso;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Eyes;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Arms;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Legs;
};
