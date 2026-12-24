#include "ZombCathedral.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const FColor PlankColor(237, 168, 78);
const FColor SupplyColor(124, 220, 154);
const FColor IronColor(54, 67, 75);

void SetLanternRange(UPointLightComponent& Light, bool bLocal)
{
    Light.SetAttenuationRadius(bLocal ? 510.f : Zomb::Lamp::EmergencyRadius);
    Light.SetLightFalloffExponent(bLocal ? 0.8f : 2.f);
}

FColor SurfaceTint(Zomb::Surface Kind)
{
    using Zomb::Surface;
    switch (Kind)
    {
    case Surface::Floor:   return {116, 124, 135};
    case Surface::Wall:    return {183, 187, 191};
    case Surface::Trim:    return {152, 159, 172};
    case Surface::Step:    return {137, 151, 161};
    case Surface::Rail:    return {87, 99, 116};
    case Surface::Marker:  return {242, 226, 176};
    case Surface::West:    return {225, 130, 66};
    case Surface::East:    return {53, 182, 210};
    case Surface::Supply:  return SupplyColor;
    case Surface::Lantern: return {255, 211, 122};
    case Surface::Window:  return {160, 207, 238};
    case Surface::Iron:    return IronColor;
    }
    return FColor::White;
}
}

AZombCathedral::AZombCathedral()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Blockout")));
    GetRootComponent()->SetMobility(EComponentMobility::Static);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Cube = Shape.Object;
    BaseMaterial = Paint.Object;
}

void AZombCathedral::Tint(UStaticMeshComponent* Mesh, FColor Color)
{
    auto& Material = Materials.FindOrAdd(Color);
    if (!Material)
    {
        Material = UMaterialInstanceDynamic::Create(BaseMaterial, this);
        Material->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Color));
    }
    Mesh->SetMaterial(0, Material);
}

UStaticMeshComponent* AZombCathedral::Part(USceneComponent* Parent, FVector Center, FVector Size,
                                         FColor Color, bool bHitTest)
{
    auto* Mesh = NewObject<UStaticMeshComponent>(Parent->GetOwner());
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetupAttachment(Parent);
    Mesh->SetStaticMesh(Cube);
    Mesh->SetRelativeLocation(Center);
    Mesh->SetRelativeScale3D(Size / 100.0);
    Mesh->SetCollisionEnabled(bHitTest ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
    Mesh->SetCollisionObjectType(ECC_WorldDynamic);
    Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCastShadow(false);
    Tint(Mesh, Color);
    Mesh->RegisterComponent();
    return Mesh;
}

bool AZombCathedral::Build()
{
    if (!Cube || !BaseMaterial)
        return false;
    using namespace Zomb;
    const auto& Layout = Cathedral();
    // Hundreds of repeated bays and distance marks need only one instance
    // group per surface and collision policy.
    TMap<int32, UInstancedStaticMeshComponent*> Groups;
    for (const Block& Item : Layout.Blocks)
    {
        const int32 Key = static_cast<int32>(Item.Kind) * 2 + (Item.Solid ? 1 : 0);
        auto*& Batch = Groups.FindOrAdd(Key);
        if (!Batch)
        {
            Batch = NewObject<UInstancedStaticMeshComponent>(this);
            Batch->SetMobility(EComponentMobility::Static);
            Batch->SetupAttachment(GetRootComponent());
            Batch->SetStaticMesh(Cube);
            Batch->SetCollisionObjectType(ECC_WorldStatic);
            Batch->SetCollisionResponseToAllChannels(ECR_Block);
            Batch->SetCollisionEnabled(Item.Solid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
            Batch->SetGenerateOverlapEvents(false);
            Batch->SetCastShadow(false);
            Tint(Batch, SurfaceTint(Item.Kind));
        }
        Batch->AddInstance(FTransform(FRotator(Item.Pitch, Item.Yaw, Item.Roll),
            World(Item.Center), World(Item.Size) / 100.0), false);
    }
    for (const auto& Group : Groups)
        Group.Value->RegisterComponent();

    for (const Sign& Label : Layout.Signs)
    {
        auto* Text = NewObject<UTextRenderComponent>(this);
        Text->SetupAttachment(GetRootComponent());
        Text->SetRelativeLocationAndRotation(World(Label.Center), FRotator(0, Label.Yaw, 0));
        Text->SetHorizontalAlignment(EHTA_Center);
        Text->SetVerticalAlignment(EVRTA_TextCenter);
        Text->SetWorldSize(static_cast<float>(Label.Height));
        Text->SetText(FText::FromString(UTF8_TO_TCHAR(Label.Text)));
        Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Text->RegisterComponent();
    }
    for (const Lamp& Light : Layout.Lamps)
        AddLamp(Light);

    BuildDoor(World(Layout.WestDoor), true);
    BuildDoor(World(Layout.SideGate), false);
    for (const Point& Anchor : {Layout.Breaker, Layout.Vestry})
    {
        const FVector Base = World(Anchor);
        Part(GetRootComponent(), Base + FVector(0, 0, 31), {80, 55, 62}, IronColor);
        CacheLids.Add(Part(GetRootComponent(), Base + FVector(0, 0, 64), {84, 59, 8}, SupplyColor));
    }
    for (int32 Id = 0; Id < 6; ++Id)
        Planks.Add(Part(GetRootComponent(), FVector::ZeroVector, {120, 24, 7}, PlankColor));
    ResetPlanks();
    return true;
}

void AZombCathedral::AddLamp(const Zomb::Lamp& Lamp)
{
    const bool bEmergency = Lamp.IsEmergency();
    auto* Light = NewObject<UPointLightComponent>(this);
    Light->SetupAttachment(GetRootComponent());
    Light->SetRelativeLocation(Zomb::World(Lamp.Center));
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetCastShadows(false);
    Light->SetLightColor(bEmergency ? FLinearColor(0.52f, 0.72f, 1.f) : FLinearColor(1.f, 0.83f, 0.65f));

    Light->SetUseInverseSquaredFalloff(false);
    if (bEmergency)
    {
        const bool bFill = Lamp.Kind == Zomb::LampKind::EmergencyFill;
        SetLanternRange(*Light, bFill);
        Light->SetIntensity(1.35f);
        if (bFill)
            EmergencyFill.Add(Light);
    }
    else
    {
        // Longer throws preserve the ribs above the nave. Gentler falloff
        // maintains the pools on the floor with less spill into adjacent bays.
        const bool bPendant = Lamp.Kind == Zomb::LampKind::NavePendant;
        Light->SetAttenuationRadius(bPendant ? 870.f : 760.f);
        Light->SetLightFalloffExponent(bPendant ? 1.25f : 0.95f);
        Light->SetIntensity(bPendant ? 3.6f : 3.8f);
        WorkLights.Add(Light);
    }
    Light->RegisterComponent();
}

void AZombCathedral::BuildDoor(FVector Base, bool bWest)
{
    // The grille blocks players even after a breach. Only the west opening
    // admits infected. Visibility tests hit the actual slats and boards.
    auto* Barrier = NewObject<UBoxComponent>(this);
    Barrier->SetupAttachment(GetRootComponent());
    Barrier->SetRelativeLocation(Base + FVector(0, 0, 150));
    Barrier->SetBoxExtent({16, 150, 150});
    Barrier->SetCollisionObjectType(ECC_WorldDynamic);
    Barrier->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Barrier->SetCollisionResponseToAllChannels(ECR_Ignore);
    Barrier->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
    Barrier->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
    Barrier->SetGenerateOverlapEvents(false);
    Barrier->RegisterComponent();
    if (bWest)
        WestBlocker = Barrier;

    const double Outside = bWest ? -1.0 : 1.0;
    // Separate the approaching silhouettes from the back wall in both
    // lighting states, even with the unlit exterior of the empty map.
    AddLamp({Zomb::Position(Base + FVector(Outside * 740, 0, 250)), Zomb::LampKind::Emergency});
    for (int32 Y = -135; Y <= 135; Y += 30)
        Part(GetRootComponent(), Base + FVector(Outside * 16, Y, 247), {8, 6, 106}, IronColor, true);
    Part(GetRootComponent(), Base + FVector(Outside * 16, 0, 193), {9, 300, 10}, IronColor, true);
    for (int32 Index = 0; Index < 2; ++Index)
    {
        auto* Board = Part(GetRootComponent(), Base + FVector(0, 0, Index == 0 ? 132 : 74),
            {16, 300, 42}, PlankColor, true);
        if (bWest)
            Boards.Add(Board);
    }
}

void AZombCathedral::ResetPlanks()
{
    const auto& Layout = Zomb::Cathedral();
    for (int32 I = 0; I < 2; ++I)
    {
        DropAt(I, Zomb::World(Layout.WestPlanks[I]));
        DropAt(2 + I, Zomb::World(Layout.BreakerPlanks[I]));
        DropAt(4 + I, Zomb::World(Layout.VestryPlanks[I]));
    }
}

void AZombCathedral::DropAt(int32 Id, FVector Feet)
{
    Planks[Id]->SetWorldLocation(Feet + FVector(0, 0, 4));
}

FVector AZombCathedral::PlankLocation(int32 Id) const
{
    return Planks[Id]->GetComponentLocation();
}

void AZombCathedral::SetWorkLights(bool bEnabled)
{
    for (auto& Light : WorkLights)
        Light->SetVisibility(bEnabled);

    // In an outage the interior lanterns cover the full route again.
    // Stair landings and exterior silhouettes always keep their full light.
    for (auto& Light : EmergencyFill)
        SetLanternRange(*Light, bEnabled);
}

void AZombCathedral::Sync(const Zomb::EncounterState& State)
{
    using Zomb::PlankState;
    for (int32 I = 0; I < Planks.Num(); ++I)
    {
        const auto Status = State.Planks[I];
        Planks[I]->SetVisibility(Status == PlankState::Staged || Status == PlankState::Dropped);
    }
    for (int32 I = 0; I < 2; ++I)
    {
        CacheLids[I]->SetVisibility(State.Planks[2 + I * 2] == PlankState::Stored);
        const int32 Health = State.Boards[I];
        if (LastBoards[I] == Health)
            continue;
        Boards[I]->SetVisibility(Health > 0);
        Boards[I]->SetCollisionEnabled(Health > 0 ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
        Tint(Boards[I], Health > 30 ? PlankColor : FColor(206, 83, 55));
    }
    if (LastBoards[1] != State.Boards[1])
        WestBlocker->SetCollisionResponseToChannel(ECC_GameTraceChannel1,
            State.Boards[1] > 0 ? ECR_Block : ECR_Ignore);
    LastBoards = State.Boards;
}
