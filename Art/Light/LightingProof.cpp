// Standalone lighting capture and timing harness. See docs/lighting/README.md.
// Copy into Source/Zomb/Private and add "RHI" to Zomb.Build.cs for a proof run only.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CathedralLayout.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SphereReflectionCaptureComponent.h"
#include "Components/SpotLightComponent.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "ZombCathedral.h"
#include "ZombGameMode.h"
#include "ZombWalker.h"

namespace
{
struct FView
{
    const TCHAR* Name;
    FVector Eye;
    FRotator Aim;
};

// Fixed cameras. Horizontal field of view is 90 degrees in all of them.
const FView Views[] = {
    {TEXT("board"), {53, -110, 133}, {0, 180, 0}},
    {TEXT("doors"), {225, 0, 138}, {-8, 180, 0}},
    {TEXT("gallery"), {1797.6, 660, 663}, {-15, 215, 0}},
    {TEXT("stair"), {138, 380, 160}, {15, 180, 0}},
    {TEXT("nave"), {275, -60, 160}, {4, 14, 0}},
    {TEXT("breaker"), {1500, 720, 160}, {-3, 0, 0}},
};

struct FKey
{
    double Time;
    FVector Eye;
    double Yaw, Pitch;
};

// West doors, nave, south aisle, then a cut to the gallery.
constexpr double PathSeconds = 12;
const FKey Path[] = {
    {0, {225, 0, 160}, 180, -4}, {2, {240, 0, 160}, 360, 2}, {4.5, {1300, 0, 160}, 372, 4},
    {6, {2150, 60, 160}, 440, 2}, {7, {2150, 600, 160}, 500, 0}, {8.5, {1300, 740, 160}, 540, 0},
    {8.51, {1900, 660, 663}, 215, -15}, {10.5, {1000, 640, 663}, 250, -25}, {12, {400, 660, 663}, 330, -10},
};

void Along(double Time, FVector& Eye, FRotator& Aim)
{
    int32 I = 1;
    while (I + 1 < UE_ARRAY_COUNT(Path) && Time > Path[I].Time)
        ++I;
    const auto &A = Path[I - 1], &B = Path[I];
    const double T = FMath::Clamp((Time - A.Time) / (B.Time - A.Time), 0., 1.);
    Eye = FMath::Lerp(A.Eye, B.Eye, T);
    Aim = FRotator(FMath::Lerp(A.Pitch, B.Pitch, T), FMath::Lerp(A.Yaw, B.Yaw, T), 0);
}

// Runs one text command per line from the file given by -LightPlan=.
class FLightingPlan final : public IAutomationLatentCommand
{
    TArray<FString> Lines;
    int32 Line = 0;
    ACameraActor* Camera = nullptr;
    UDirectionalLightComponent* Key = nullptr;
    TMap<FString, TArray<TWeakObjectPtr<UActorComponent>>> Groups;
    int32 Wait = 0;
    FString Pending;

    TArray<double> Frames, Gpu;
    double Began = -1, Last = 0;
    int32 Frame = 0;

    void Look(FVector Eye, FRotator Aim) const { Camera->SetActorLocationAndRotation(Eye, Aim); }

    void Group(AZombCathedral& Scene)
    {
        // Lamps are created in layout order, with the two door lights last.
        TArray<UPointLightComponent*> Lamps;
        Scene.GetComponents(Lamps);
        Lamps.Sort([](const auto& A, const auto& B) { return A.GetFName().Compare(B.GetFName()) < 0; });
        const auto& Plan = Zomb::Cathedral().Lamps;
        for (auto* Lamp : Lamps)
        {
            const TCHAR* Kind = TEXT("outside");
            for (const auto& Known : Plan)
                if (Zomb::World(Known.Center).Equals(Lamp->GetRelativeLocation(), 1))
                    Kind = Known.Kind == Zomb::LampKind::Work ? TEXT("work")
                        : Known.Kind == Zomb::LampKind::NavePendant ? TEXT("pendant")
                        : Known.Kind == Zomb::LampKind::Emergency ? TEXT("stair") : TEXT("fill");
            if (Lamp->IsA<USpotLightComponent>() && FCString::Strcmp(Kind, TEXT("outside")) == 0)
                Kind = TEXT("spot");
            Groups.FindOrAdd(Kind).Add(Lamp);
            Groups.FindOrAdd(TEXT("lamps")).Add(Lamp);
            for (size_t I = 0; I < Plan.size(); ++I)
                if (Zomb::World(Plan[I].Center).Equals(Lamp->GetRelativeLocation(), 1))
                    Groups.FindOrAdd(FString::Printf(TEXT("lamp%d"), static_cast<int32>(I))).Add(Lamp);
        }
        TArray<UStaticMeshComponent*> Meshes;
        Scene.GetComponents(Meshes);
        for (auto* Mesh : Meshes)
            Groups.FindOrAdd(TEXT("meshes")).Add(Mesh);
    }

    void Set(const TArray<FString>& Words)
    {
        for (auto& Item : Groups.FindOrAdd(Words[1]))
        {
            auto* Component = Item.Get();
            auto* Property = Component ? Component->GetClass()->FindPropertyByName(*Words[2]) : nullptr;
            if (!Property)
            {
                UE_LOG(LogTemp, Error, TEXT("Lighting: no property %s"), *Words[2]);
                return;
            }
            Property->ImportText_InContainer(*Words[3], Component, Component, PPF_None);
            Component->MarkRenderStateDirty();
        }
    }

    // Neutral stone for judging bounce. Albedo is linear 0.45, 0.42, 0.37.
    void Limestone(AZombCathedral& Scene) const
    {
        TArray<UInstancedStaticMeshComponent*> Batches;
        Scene.GetComponents(Batches);
        for (auto* Batch : Batches)
        {
            auto* Paint = Cast<UMaterialInstanceDynamic>(Batch->GetMaterial(0));
            FLinearColor Color;
            if (!Paint || !Paint->GetVectorParameterValue(FName(TEXT("Color")), Color))
                continue;
            const FColor Old = Color.ToFColor(true);
            const FColor Stone[] = {{116, 124, 135}, {183, 187, 191}, {152, 159, 172}, {137, 151, 161}};
            if (!MakeArrayView(Stone).Contains(Old))
                continue;
            Paint->SetVectorParameterValue(TEXT("Color"), FLinearColor(.45f, .42f, .37f)
                * (Old == Stone[0] || Old == Stone[3] ? .8f : 1.f));
            Paint->SetScalarParameterValue(TEXT("Roughness"), .82f);
        }
    }

    void Report(const FString& Label)
    {
        const auto At = [](TArray<double>& Values, double P)
        {
            Values.Sort();
            return Values.Num() ? Values[FMath::Clamp(FMath::CeilToInt(P * Values.Num()) - 1, 0, Values.Num() - 1)] : 0;
        };
        double Sum = 0;
        for (const double Ms : Frames)
            Sum += Ms;
        const auto Memory = FPlatformMemory::GetStats();
        UE_LOG(LogTemp, Display,
            TEXT("Lighting bench %s n=%d fps=%.2f p50=%.2f p95=%.2f p99=%.2f gpu50=%.2f gpu95=%.2f ms mem=%.0f peak=%.0f MiB"),
            *Label, Frames.Num(), Frames.Num() * 1000 / Sum, At(Frames, .5), At(Frames, .95), At(Frames, .99),
            At(Gpu, .5), At(Gpu, .95), Memory.UsedPhysical / 1048576., Memory.PeakUsedPhysical / 1048576.);
    }

    bool Bench(const FString& Label)
    {
        // Two seconds hold the first view so caches settle, then one timed pass.
        const double Now = FPlatformTime::Seconds();
        if (Began < 0)
        {
            Began = Now;
            Frames.Reset();
            Gpu.Reset();
        }
        const double Time = Now - Began - 2;
        FVector Eye;
        FRotator Aim;
        Along(FMath::Max(Time, 0.), Eye, Aim);
        Look(Eye, Aim);
        if (Time > 0)
        {
            Frames.Add((Now - Last) * 1000);
            Gpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
        }
        Last = Now;
        if (Time < PathSeconds)
            return false;
        Began = -1;
        Report(Label);
        return true;
    }

public:
    explicit FLightingPlan(TArray<FString> InLines) : Lines(MoveTemp(InLines)) {}

    bool Update() override
    {
        auto* World = GEngine->GetCurrentPlayWorld();
        auto* Mode = World->GetAuthGameMode<AZombGameMode>();
        auto& Scene = *Mode->Scene();
        if (!Camera)
        {
            Camera = World->SpawnActor<ACameraActor>();
            auto* Lens = Camera->GetCameraComponent();
            Lens->SetConstraintAspectRatio(false);
            Lens->bOverrideAspectRatioAxisConstraint = true;
            Lens->AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
            Lens->SetFieldOfView(90);
            auto* PC = World->GetFirstPlayerController();
            PC->SetViewTarget(Camera);
            PC->GetPawn()->SetActorHiddenInGame(true);
            PC->GetHUD()->bShowHUD = false;
            Group(Scene);
            Look(Views[0].Eye, Views[0].Aim);
        }
        if (FScreenshotRequest::IsScreenshotRequested())
            return false;
        if (Wait > 0)
        {
            if (--Wait == 0 && !Pending.IsEmpty())
            {
                FScreenshotRequest::RequestScreenshot(Pending + TEXT(".png"), false, false);
                Pending.Reset();
            }
            return false;
        }
        if (Line >= Lines.Num())
            return true;

        TArray<FString> Words;
        Lines[Line].ParseIntoArrayWS(Words);
        if (Words.IsEmpty() || Words[0].StartsWith(TEXT("#")))
        {
            ++Line;
            return false;
        }
        const FString& Verb = Words[0];
        const auto Num = [&](int32 I) { return FCString::Atod(*Words[I]); };
        if (Verb == TEXT("bench"))
        {
            if (Bench(Words[1]))
                ++Line;
            return false;
        }
        if (Verb == TEXT("cost"))
        {
            // cost <name>: median GPU time over 50 frames of the current view.
            if (Frame++ == 0)
                Gpu.Reset();
            if (Frame > 15)
                Gpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
            if (Frame > 65)
            {
                Gpu.Sort();
                UE_LOG(LogTemp, Display, TEXT("Lighting bench cost %s gpu=%.2f ms"), *Words[1], Gpu[Gpu.Num() / 2]);
                Frame = 0;
                ++Line;
            }
            return false;
        }
        if (Verb == TEXT("clip") || Verb == TEXT("ashlar"))
        {
            // clip <name> <frames per second> <start> <end>
            const double Time = Num(3) + Frame / Num(2);
            if (Time > Num(4))
            {
                FApp::SetUseFixedTimeStep(false);
                Frame = 0;
                ++Line;
                return false;
            }
            FApp::SetUseFixedTimeStep(true);
            FApp::SetFixedDeltaTime(1 / Num(2));
            FVector Eye;
            FRotator Aim;
            Along(Time, Eye, Aim);
            if (Verb == TEXT("ashlar"))
            {
                const double T = Time / 4.;
                Eye = FVector(180 + 650 * T, -415 + 357 * FMath::Square(FMath::Sin(PI * T)), 142);
                Aim = FRotator(0, -90 + 27 * FMath::Sin(2 * PI * T), 0);
            }
            Look(Eye, Aim);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%04d.png"), *Words[1], Frame++), false, false);
            return false;
        }

        UE_LOG(LogTemp, Display, TEXT("Lighting plan: %s"), *Lines[Line]);
        ++Line;
        if (Verb == TEXT("exec"))
        {
            FString Command = Lines[Line - 1].TrimStart();
            Command.RightChopInline(5);
            GEngine->Exec(World, *Command);
        }
        else if (Verb == TEXT("wait"))
            Wait = static_cast<int32>(Num(1));
        else if (Verb == TEXT("power"))
            Scene.SetWorkLights(Num(1) != 0);
        else if (Verb == TEXT("stone"))
            Limestone(Scene);
        else if (Verb == TEXT("set"))
            Set(Words);
        else if (Verb == TEXT("post"))
        {
            // post <setting> <value>, with its override switched on.
            auto& Look = Camera->GetCameraComponent()->PostProcessSettings;
            auto* Type = FPostProcessSettings::StaticStruct();
            if (auto* Toggle = CastField<FBoolProperty>(Type->FindPropertyByName(*(TEXT("bOverride_") + Words[1]))))
                Toggle->SetPropertyValue_InContainer(&Look, true);
            Type->FindPropertyByName(*Words[1])->ImportText_InContainer(*Words[2], &Look, nullptr, PPF_None);
        }
        else if (Verb == TEXT("isolate"))
        {
            // Final studio pass only. Leave just the west lift in the scene.
            TArray<USceneComponent*> Parts;
            Scene.GetComponents(Parts);
            for (auto* Part : Parts)
            {
                auto* Mesh = Cast<UStaticMeshComponent>(Part);
                if (Mesh && Mesh->GetStaticMesh() && Mesh->GetStaticMesh()->GetName() == TEXT("SM_Caen_00"))
                    continue;
                if (Part != Scene.GetRootComponent())
                    Part->SetVisibility(false);
            }
            Key = NewObject<UDirectionalLightComponent>(&Scene);
            Key->SetMobility(EComponentMobility::Movable);
            Key->RegisterComponent();
        }
        else if (Verb == TEXT("sun") && Key)
        {
            Key->SetWorldRotation(FRotator(Num(1), Num(2), 0));
            Key->SetIntensity(Num(3));
        }
        else if (Verb == TEXT("spot"))
        {
            // spot <group> <x> <y> <z> <pitch> <yaw>
            auto* Light = NewObject<USpotLightComponent>(&Scene);
            Light->SetupAttachment(Scene.GetRootComponent());
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetRelativeLocationAndRotation({Num(2), Num(3), Num(4)}, FRotator(Num(5), Num(6), 0));
            Light->RegisterComponent();
            Groups.FindOrAdd(Words[1]).Add(Light);
        }
        else if (Verb == TEXT("reflect"))
        {
            // reflect <x> <y> <z> <radius>
            auto* Probe = NewObject<USphereReflectionCaptureComponent>(&Scene);
            Probe->SetupAttachment(Scene.GetRootComponent());
            Probe->bRuntimeCapture = true;
            Probe->InfluenceRadius = static_cast<float>(Num(4));
            Probe->SetRelativeLocation({Num(1), Num(2), Num(3)});
            Probe->RegisterComponent();
            Groups.FindOrAdd(TEXT("probes")).Add(Probe);
        }
        else if (Verb == TEXT("refresh"))
        {
            for (auto& Item : Groups.FindOrAdd(TEXT("probes")))
                Cast<UReflectionCaptureComponent>(Item.Get())->RefreshCapture(true, false);
            Wait = 60;
        }
        else if (Verb == TEXT("walker"))
        {
            // walker <x> <y> <feet z> <yaw>
            if (auto* Enemy = World->SpawnActor<AZombWalker>(FVector(Num(1), Num(2), Num(3) + 91), FRotator(0, Num(4), 0)))
                Enemy->Assemble(Scene, 0);
        }
        else if (Verb == TEXT("view"))
        {
            // view <camera> <settle frames> <file>
            for (const auto& View : Views)
                if (Words[1] == View.Name)
                    Look(View.Eye, View.Aim);
            Wait = static_cast<int32>(Num(2));
            Pending = Words[3];
        }
        else if (Verb == TEXT("look"))
        {
            // look <x> <y> <z> <pitch> <yaw> <settle frames> <file>
            Look({Num(1), Num(2), Num(3)}, FRotator(Num(4), Num(5), 0));
            Wait = static_cast<int32>(Num(6));
            Pending = Words[7];
        }
        else
            UE_LOG(LogTemp, Error, TEXT("Lighting: unknown command %s"), *Verb);
        return false;
    }
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombLighting, "Zomb.Lighting.Proof",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombLighting::RunTest(const FString& Parameters)
{
    FString File;
    TArray<FString> Lines;
    if (!TestTrue(TEXT("Give -LightPlan=<file>"), FParse::Value(FCommandLine::Get(), TEXT("LightPlan="), File)
            && FFileHelper::LoadFileToStringArray(Lines, *File)))
        return false;
    AddCommand(new FLightingPlan(MoveTemp(Lines)));
    return true;
}
#endif
