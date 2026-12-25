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
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Board(TEXT("/Game/Oak/SM_OakBoard.SM_OakBoard"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Left(TEXT("/Game/Oak/SM_OakBoard_Left.SM_OakBoard_Left"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Right(TEXT("/Game/Oak/SM_OakBoard_Right.SM_OakBoard_Right"));
    Oak = Board.Object;
    OakLong = Left.Object;
    OakShort = Right.Object;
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
    if (!Cube || !BaseMaterial || !Oak || !OakLong || !OakShort)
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
    if (bWest)
        for (double Y : {-130., 130.})
            Part(GetRootComponent(), Base + FVector(-6, Y, 96), {7, 8, 192}, IronColor);
    for (int32 Index = 0; Index < 2; ++Index)
    {
        const FVector Center = Base + FVector(0, 0, Index == 0 ? 132 : 74);
        const FVector Size(5, 300, 42);
        if (!bWest)
        {
            Part(GetRootComponent(), Center, Size, PlankColor, true);
            continue;
        }

        FWestBoard& Board = Boards.AddDefaulted_GetRef();
        const auto HitBox = [&](USceneComponent* Parent, FVector Middle, FVector Extent)
        {
            auto* Box = NewObject<UBoxComponent>(this);
            Box->SetupAttachment(Parent);
            Box->SetRelativeLocation(Middle);
            Box->SetBoxExtent(Extent);
            Box->SetCollisionObjectType(ECC_WorldDynamic);
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->SetCollisionResponseToAllChannels(ECR_Ignore);
            Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
            Box->SetGenerateOverlapEvents(false);
            Box->RegisterComponent();
            return Box;
        };
        Board.Hits = HitBox(GetRootComponent(), Center, Size / 2);

        const auto Piece = [&](UStaticMesh* Shape)
        {
            auto* Mesh = NewObject<UStaticMeshComponent>(this);
            Mesh->SetupAttachment(Board.Hits);
            Mesh->SetStaticMesh(Shape);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetGenerateOverlapEvents(false);
            Mesh->SetCastShadow(false);
            Mesh->RegisterComponent();
            return Mesh;
        };
        Board.Whole = Piece(Oak);
        Board.Long = Piece(OakLong);
        Board.Short = Piece(OakShort);
        // Each half is hit where it sags. The pieces meet 180 cm along the board.
        Board.LongHits = HitBox(Board.Long, {0, -70.4, 0}, {2.5, 90, 21});
        Board.ShortHits = HitBox(Board.Short, {0, 39.9, -.35}, {2.5, 60, 21});
        Board.Nail = Part(Board.Hits, FVector::ZeroVector, {1, 2.4, 2.4}, IronColor);
        Board.LooseNail = Part(Board.Hits, FVector::ZeroVector, {1, 2.4, 2.4}, IronColor);
    }
}

void AZombCathedral::SyncBoard(int32 Index, const Zomb::EncounterState& State)
{
    auto& Board = Boards[Index];
    const int32 Health = State.Boards[Index];
    if (LastBoards[Index] != Health)
    {
        if (LastBoards[Index] == 0 && Health > 0)
            Board.bReverse = !Board.bReverse;
        Board.BrokenAt = Health > 0 ? -1 : State.ElapsedUs;
        const auto Query = [](bool bOn) { return bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision; };
        const bool bTorn = Health > 0 && Health <= 30;
        Board.Hits->SetCollisionEnabled(Query(Health > 30));
        Board.LongHits->SetCollisionEnabled(Query(bTorn));
        Board.ShortHits->SetCollisionEnabled(Query(bTorn));
        Board.Whole->SetVisibility(Health > 30);
        Board.Long->SetVisibility(Health <= 30);
        Board.Short->SetVisibility(Health <= 30);
        Board.Whole->SetRelativeRotation(FRotator(0, Board.bReverse ? 180 : 0, 0));
    }
    else if (Board.BrokenAt < 0)
        return;

    // The FBX pivots are at the two nail holes. A turn about Z swaps ends
    // and shows the other face without mirroring the wood.
    const double Side = Board.bReverse ? -1 : 1;
    const double Yaw = Board.bReverse ? 180 : 0;
    const double T = Health > 0 ? 0 : FMath::Clamp((State.ElapsedUs - Board.BrokenAt) / 550000.0, 0., 1.);
    const double Fall = T * T;
    const double Swing = FMath::InterpEaseInOut(0., 1., T, 2.);
    const double Height = Board.Hits->GetRelativeLocation().Z;
    // The lower fragment hits the floor sooner. Leave the torn tip just above the stone.
    const double Angle = Index == 0 ? 86 : 33;
    Board.Short->SetRelativeLocationAndRotation({Swing * (Index == 0 ? 7 : 0), -129.9 * Side, .35},
        FRotator(0, Yaw - Side * 4 * (1 - Swing), FMath::Lerp(7., Angle, Swing)));
    // The holes leave the rear face slightly off the pivots.
    Board.Nail->SetRelativeLocation(Board.Short->GetRelativeLocation()
        + (Board.bReverse ? FVector(2.8, -1.3, -.45) : FVector(2.8, 0, 0)));
    Board.LooseNail->SetRelativeLocation(Board.bReverse ? FVector(2.8, -130.7, -.45) : FVector(2.8, 130.4, 0));
    Board.LooseNail->SetVisibility(Health > 0);
    // Drop the long piece along the wall, outside the approach lane.
    const FVector Start(0, 130.4 * Side, 0);
    // A single replacement can put both long ends on the same side.
    const bool bStacked = Index == 1 && State.Boards[0] == 0 && Boards[0].bReverse == Board.bReverse;
    const FVector End(42, 178 * Side, (bStacked ? 7.8 : 2.6) - Height);
    Board.Long->SetRelativeLocationAndRotation(
        FVector(FMath::Lerp(Start.X, End.X, T), FMath::Lerp(Start.Y, End.Y, T), End.Z * Fall),
        FRotator(90 * T, FMath::Lerp(Yaw, 90., T), -3 * (1 - T)));
    if (T >= 1)
        Board.BrokenAt = -1;
}

void AZombCathedral::ResetPlanks()
{
    const auto& Layout = Zomb::Cathedral();
    for (int32 I = 0; I < 2; ++I)
    {
        LastBoards[I] = -1;
        Boards[I].bReverse = I == 1;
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
        SyncBoard(I, State);
    }
    if (LastBoards[1] != State.Boards[1])
        WestBlocker->SetCollisionResponseToChannel(ECC_GameTraceChannel1,
            State.Boards[1] > 0 ? ECR_Block : ECR_Ignore);
    LastBoards = State.Boards;
}
