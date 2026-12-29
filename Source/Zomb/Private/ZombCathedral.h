#pragma once

#include "CoreMinimal.h"
#include "CathedralLayout.h"
#include "Encounter.h"
#include "GameFramework/Actor.h"
#include "ZombCathedral.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

namespace Zomb
{
inline FVector World(Point P) { return {P.X, P.Y, P.Z}; }
inline Point Position(FVector V) { return {V.X, V.Y, V.Z}; }
}

USTRUCT()
struct FWestBoard
{
    GENERATED_BODY()

    UPROPERTY()
    TObjectPtr<UBoxComponent> Hits;
    UPROPERTY()
    TObjectPtr<UBoxComponent> LongHits;
    UPROPERTY()
    TObjectPtr<UBoxComponent> ShortHits;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Whole;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Long;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Short;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Nail;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> LooseNail;

    bool bReverse = false;
    int64 BrokenAt = -1;
};

// One resident blockout, built before the game mode selects a player start.
UCLASS()
class AZombCathedral final : public AActor
{
    GENERATED_BODY()

public:
    AZombCathedral();
    bool Build();
    void SetWorkLights(bool bEnabled);
    void SetDawn(bool bEnabled); // The windows warm up. Placeholder for a real sunrise.
    void Sync(const Zomb::EncounterState& State);
    void ResetPlanks();
    FVector PlankLocation(int32 Id) const;
    void DropAt(int32 Id, FVector Feet);

    UStaticMeshComponent* Part(USceneComponent* Parent, FVector Center, FVector Size,
        FColor Color, bool bHitTest = false);
    void Tint(UStaticMeshComponent* Mesh, FColor Color);

private:
    UPROPERTY()
    TArray<TObjectPtr<UStaticMesh>> Ashlar;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMesh>> ShotgunParts; // 100 cm long together, pointing along +X.

    void BuildLanding(FVector Centre);
    UPROPERTY()
    TArray<TObjectPtr<USceneComponent>> Snares;
    UPROPERTY()
    TArray<TObjectPtr<USceneComponent>> Plates;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> PlateStrips;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> BreakerHandle;

    void BuildDoor(FVector Base, bool bWest);
    void SyncBoard(int32 Index, const Zomb::EncounterState& State);
    UPointLightComponent* AddLamp(const Zomb::Lamp& Lamp);
    void AddOutageSpot(FVector From, FVector To, float HalfAngle, float Reach, FLinearColor Color, float Intensity);
    void AddAir();
    UMaterialInstanceDynamic* Glow(FColor Color, float Strength);

    UPROPERTY()
    TObjectPtr<UStaticMesh> Cube;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> BaseMaterial;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> GlowMaterial;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> Bulbs;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> LanternGlass;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> Panes;
    UPROPERTY()
    TMap<FColor, TObjectPtr<UMaterialInstanceDynamic>> Materials;
    UPROPERTY()
    TArray<TObjectPtr<UPointLightComponent>> WorkLights;
    UPROPERTY()
    TArray<TObjectPtr<UPointLightComponent>> Lanterns;
    UPROPERTY()
    TArray<TObjectPtr<UPointLightComponent>> OutageLights;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Planks;
    UPROPERTY()
    TArray<FWestBoard> Boards;
    UPROPERTY()
    TObjectPtr<UStaticMesh> Oak;
    UPROPERTY()
    TObjectPtr<UStaticMesh> OakLong;
    UPROPERTY()
    TObjectPtr<UStaticMesh> OakShort;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> CacheLids;
    UPROPERTY()
    TObjectPtr<USceneComponent> WallShotgun;
    UPROPERTY()
    TObjectPtr<UBoxComponent> WestBlocker;
    UPROPERTY()
    TObjectPtr<UBoxComponent> SideBlocker;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> SideBoards;
    std::array<int, 2> LastBoards{-1, -1};
};
