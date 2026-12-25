#include "ZombCathedral.h"

#include "Components/BoxComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const FColor PlankColor(237, 168, 78);
const FColor SupplyColor(124, 220, 154);
const FColor IronColor(54, 67, 75);

// Emission of the visible sources, as a multiple of their tint.
constexpr float BulbGlow = 9;
const FLinearColor NightColor(0.42f, 0.62f, 1.f);

float SurfaceGlow(Zomb::Surface Kind)
{
    using Zomb::Surface;
    switch (Kind)
    {
    case Surface::Bulb:    return BulbGlow;
    case Surface::Lantern: return 2.5f;
    case Surface::Window:  return 0.3f;
    case Surface::Nosing:  return 0.03f; // Photoluminescent strips.
    default:               return 0;
    }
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
    case Surface::Lantern: return {255, 188, 98};
    case Surface::Window:  return {140, 172, 214};
    case Surface::Iron:    return IronColor;
    case Surface::Bulb:    return {255, 224, 178};
    case Surface::Nosing:  return {242, 226, 176};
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
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Lit(TEXT("/Game/Light/M_Glow.M_Glow"));
    GlowMaterial = Lit.Object;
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

UMaterialInstanceDynamic* AZombCathedral::Glow(FColor Color, float Strength)
{
    auto* Material = UMaterialInstanceDynamic::Create(GlowMaterial, this);
    Material->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Color));
    Material->SetScalarParameterValue(TEXT("Glow"), Strength);
    return Material;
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
    Tint(Mesh, Color);
    Mesh->RegisterComponent();
    return Mesh;
}

bool AZombCathedral::Build()
{
    if (!Cube || !BaseMaterial || !GlowMaterial || !Oak || !OakLong || !OakShort)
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
            if (const float Strength = SurfaceGlow(Item.Kind); Strength > 0)
            {
                // A light sits inside or beside each of these, so none may block it.
                Batch->SetCastShadow(false);
                Batch->SetMaterial(0, Glow(SurfaceTint(Item.Kind), Strength));
                if (Item.Kind == Surface::Bulb)
                    Bulbs = CastChecked<UMaterialInstanceDynamic>(Batch->GetMaterial(0));
            }
            else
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
    // Night sky through the north lancets and the east gable. The south aisle
    // has no windows, so its lanterns and bounced light carry an outage.
    // The glowing panes give the soft part. Two shafts give it direction.
    AddWindowLight({1500, -462, 700}, {1050, 330, 0}, 32, 1500);
    AddWindowLight({Layout.SideGate.X - 20, -164, 860}, {0, 0, 100}, 13, 3000);
    AddAir();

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
    SetWorkLights(true);

    // The medium tier is the lighting this map is designed and timed for. Saved
    // settings from earlier builds ask for the much slower epic tier.
    if (auto* Tier = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.GlobalIlluminationQuality")))
        Tier->Set(1, ECVF_SetByCode);
    return true;
}

UPointLightComponent* AZombCathedral::AddLamp(const Zomb::Lamp& Lamp)
{
    using Zomb::LampKind;
    // The iron cap of a pendant only lets light down. Bounce shows the vault.
    const bool bPendant = Lamp.Kind == LampKind::NavePendant;
    auto* Light = bPendant ? NewObject<USpotLightComponent>(this) : NewObject<UPointLightComponent>(this);
    Light->SetupAttachment(GetRootComponent());
    Light->SetRelativeLocationAndRotation(Zomb::World(Lamp.Center), FRotator(bPendant ? -90 : 0, 0, 0));
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetUseInverseSquaredFalloff(false);
    if (Lamp.IsEmergency())
    {
        // Oil lanterns burn through an outage and match their amber glass.
        const bool bFill = Lamp.Kind == LampKind::EmergencyFill;
        Light->SetLightColor(FLinearColor(1.f, 0.6f, 0.3f));
        Light->SetAttenuationRadius(Zomb::Lamp::EmergencyRadius);
        Light->SetLightFalloffExponent(2.f);
        Light->SetIntensity(1.6f);
        Light->SetCastShadows(!bFill);
        if (bFill)
            OutageLights.Add(Light);
    }
    else
    {
        // The pendants throw the moving shadows. Bounce fills between the pools.
        if (auto* Shade = Cast<USpotLightComponent>(Light))
        {
            Shade->SetOuterConeAngle(76.f);
            Shade->SetInnerConeAngle(45.f);
        }
        Light->SetLightColor(FLinearColor(1.f, 0.76f, 0.5f));
        Light->SetAttenuationRadius(bPendant ? 800.f : 620.f);
        Light->SetLightFalloffExponent(bPendant ? 1.6f : 1.4f);
        Light->SetIntensity(bPendant ? 3.4f : 2.9f);
        Light->SetCastShadows(bPendant);
        WorkLights.Add(Light);
    }
    Light->RegisterComponent();
    return Light;
}

void AZombCathedral::AddWindowLight(FVector From, FVector To, float HalfAngle, float Reach)
{
    auto* Light = NewObject<USpotLightComponent>(this);
    Light->SetupAttachment(GetRootComponent());
    Light->SetRelativeLocationAndRotation(From, (To - From).Rotation());
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetUseInverseSquaredFalloff(false);
    Light->SetLightColor(NightColor);
    Light->SetIntensity(2.2f);
    Light->SetLightFalloffExponent(1.f);
    Light->SetAttenuationRadius(Reach);
    Light->SetOuterConeAngle(HalfAngle);
    Light->SetInnerConeAngle(HalfAngle * 0.4f);
    Light->SetVolumetricScatteringIntensity(3.f);
    Light->RegisterComponent();
    OutageLights.Add(Light);
}

void AZombCathedral::AddAir()
{
    auto* Haze = NewObject<UExponentialHeightFogComponent>(this);
    Haze->SetupAttachment(GetRootComponent());
    Haze->SetFogDensity(0.03f);
    Haze->SetFogHeightFalloff(0.05f);
    Haze->SetFogInscatteringColor(FLinearColor::Black);
    Haze->SetVolumetricFog(true);
    Haze->SetVolumetricFogDistance(3500.f);
    Haze->RegisterComponent();

    // Eyes adjust by about half a stop, so an outage stays dark. Without the
    // extended luminance range these limits are linear and 1 is no change.
    auto* Eyes = NewObject<UPostProcessComponent>(this);
    Eyes->SetupAttachment(GetRootComponent());
    Eyes->bUnbound = true;
    auto& Look = Eyes->Settings;
    Look.bOverride_AutoExposureMethod = Look.bOverride_AutoExposureMinBrightness = true;
    Look.bOverride_AutoExposureMaxBrightness = Look.bOverride_AutoExposureSpeedUp = true;
    Look.bOverride_AutoExposureSpeedDown = Look.bOverride_AutoExposureBias = true;
    Look.AutoExposureMethod = AEM_Histogram;
    Look.AutoExposureMinBrightness = 0.7f;
    Look.AutoExposureMaxBrightness = 1.f;
    Look.AutoExposureSpeedUp = 2.f;
    Look.AutoExposureSpeedDown = 0.5f;
    Look.AutoExposureBias = 0.f;
    Eyes->RegisterComponent();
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
    auto* Night = AddLamp({Zomb::Position(Base + FVector(Outside * 740, 0, 250)), Zomb::LampKind::Emergency});
    Night->SetLightColor(NightColor);
    Night->SetIntensity(3.f);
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
    Bulbs->SetScalarParameterValue(TEXT("Glow"), bEnabled ? BulbGlow : 0.f);

    // The work lamps drown the window shafts, and under them the interior
    // lanterns only show their lit glass, so neither costs a light then.
    // Stair landings and exterior silhouettes always keep their full light.
    for (auto& Light : OutageLights)
        Light->SetVisibility(!bEnabled);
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
