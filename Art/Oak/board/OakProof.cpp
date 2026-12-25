// Standalone capture harness. Compile in the private game module for a proof run only.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"
#include "ZombCathedral.h"
#include "ZombGameMode.h"

namespace
{
class FOakSequence final : public IAutomationLatentCommand
{
    ACameraActor* Camera = nullptr;
    UStaticMeshComponent* Sample = nullptr;
    UPointLightComponent* Key = nullptr;
    UMaterialInstanceDynamic* Finish = nullptr;
    int32 Shot = 0;
    int32 Wait = 0;
    FString Label;
    TArray<UTexture2D*> Maps;
    int32 Walk = 0;
    const FVector Origin{0, 0, 5000};

    // Report the mip levels still missing from memory, summed over the maps.
    int32 Missing(const TCHAR* When) const
    {
        int32 Count = 0;
        FString Levels;
        for (const auto* Map : Maps)
        {
            Count += Map->GetNumMips() - Map->GetNumResidentMips();
            Levels += FString::Printf(TEXT(" %s %d/%d"), *Map->GetName(), Map->GetNumResidentMips(), Map->GetNumMips());
        }
        UE_LOG(LogTemp, Display, TEXT("Oak mips %s%s"), When, *Levels);
        return Count;
    }

public:
    bool Update() override
    {
        auto* World = GEngine->GetCurrentPlayWorld();
        auto* Mode = World->GetAuthGameMode<AZombGameMode>();
        auto* PC = World->GetFirstPlayerController();
        if (!Camera)
        {
            Camera = World->SpawnActor<ACameraActor>();
            Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
            Camera->GetCameraComponent()->bOverrideAspectRatioAxisConstraint = true;
            Camera->GetCameraComponent()->AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
            PC->SetViewTarget(Camera);
            PC->GetPawn()->SetActorHiddenInGame(true);
            PC->GetHUD()->bShowHUD = false;
            Sample = NewObject<UStaticMeshComponent>(Camera);
            Sample->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Sample->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Oak/SM_OakBoard.SM_OakBoard")));
            Sample->SetWorldLocation(Origin);
            Sample->RegisterComponent();
            Finish = Sample->CreateDynamicMaterialInstance(0);
            Key = NewObject<UPointLightComponent>(Camera);
            Key->SetUseInverseSquaredFalloff(false);
            Key->SetAttenuationRadius(1100);
            Key->SetLightFalloffExponent(2);
            Key->SetCastShadows(false);
            Key->RegisterComponent();
            Sample->SetVisibility(false);
            Key->SetVisibility(false);
            for (const TCHAR* Name : {TEXT("T_Oak_BC"), TEXT("T_Oak_N"), TEXT("T_Oak_ORM"), TEXT("T_OakDetail")})
                Maps.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Oak/%s.%s"), Name, Name)));
        }
        if (Walk <= 300)
        {
            // Walk from 5 m to 50 cm at 4 m/s under ordinary streaming.
            const double X = FMath::Clamp(FMath::Lerp(500., 53., (Walk - 180) / 67.), 53., 500.);
            Camera->SetActorLocationAndRotation(FVector(X, -110, 133), FRotator(0, 180, 0));
            if (Walk == 1 || Walk == 180 || Walk >= 210 && Walk % 15 == 0)
                Missing(*FString::Printf(TEXT("walk frame %d at %.0f cm"), Walk, X));
            if (++Walk > 300)
                for (auto* Map : Maps)
                    Map->SetForceMipLevelsToBeResident(3600);
            return false;
        }
        if (FScreenshotRequest::IsScreenshotRequested())
            return false;
        if (Wait > 0)
        {
            if (--Wait == 0)
            {
                // Never capture a view before its maps are complete.
                if (Missing(*Label) > 0)
                {
                    Wait = 5;
                    return false;
                }
                FScreenshotRequest::RequestScreenshot(Label + TEXT(".png"), false, false);
                ++Shot;
            }
            return false;
        }
        if (Shot == 102)
            return true;
        auto* Lens = Camera->GetCameraComponent();
        const bool Studio = Shot < 10 || Shot >= 90;
        Sample->SetVisibility(Studio);
        Key->SetVisibility(Studio);
        Lens->SetProjectionMode(ECameraProjectionMode::Perspective);
        Lens->SetFieldOfView(90);
        Wait = Shot == 0 ? 180 : (Shot < 16 || Shot >= 88 ? 15 : 2);
        Label = FString::Printf(TEXT("Oak%03d"), Shot);
        if (Studio)
        {
            // The last twelve shots face the wood at 50 cm. Front then back, left then right
            // end, dry and damp. Then front middle, back middle, and both front views grazed.
            const bool End = Shot >= 90;
            const bool Middle = Shot >= 98 && Shot <= 100;
            const int View = End ? 5 : Shot % 5;
            const double Sign = View == 1 || (End && Shot < 98 && (Shot - 90) % 4 >= 2) || Shot == 99 ? -1 : 1;
            const bool Graze = View == 4 || Shot >= 100;
            Finish->SetScalarParameterValue(TEXT("Dampness"), (End ? Shot >= 94 && Shot < 98 : Shot >= 5) ? 1 : 0);
            FVector Target = Origin;
            FVector Delta(400 * Sign, 0, 0);
            if (End)
            {
                Target.Y += Middle ? -30 : (Shot % 2 ? -128 : 128) * Sign;
                Delta = FVector(50 * Sign, 0, 0);
                Lens->SetFieldOfView(2 * FMath::RadiansToDegrees(FMath::Atan(18.f / 34)));
            }
            else if (View == 2 || View == 3)
            {
                Target += View == 2 ? FVector(0, 0, 19) : FVector(0, -141, 0);
                Delta = View == 2 ? FVector(50, 0, 9) : FVector(40, -31, 5);
                Lens->SetFieldOfView(2 * FMath::RadiansToDegrees(FMath::Atan(18.f / 34)));
            }
            else
            {
                Lens->SetProjectionMode(ECameraProjectionMode::Orthographic);
                Lens->SetOrthoWidth(312);
            }
            Camera->SetActorLocationAndRotation(Target + Delta, (-Delta).Rotation());
            Key->SetWorldLocation(Target + (Graze ? FVector(60,-300,95) : FVector(300 * Sign,-55,160)));
            Key->SetIntensity(Graze ? 7.f : 1.95f);
        }
        else
        {
            auto State = Mode->Drill().State();
            if (Shot >= 88)
            {
                Wait = 15;
                Mode->Scene()->SetWorkLights(Shot == 88);
                Lens->SetProjectionMode(ECameraProjectionMode::Orthographic);
                Lens->SetOrthoWidth(312);
                Camera->SetActorLocationAndRotation(FVector(180,0,132), FRotator(0,180,0));
            }
            else if (Shot < 16)
            {
                const bool Close = Shot % 2;
                Camera->SetActorLocationAndRotation(Close ? FVector(53,-110,133) : FVector(225,0,138),
                    FRotator(Close ? 0 : -8, 180, 0));
                Mode->Scene()->SetWorkLights(Shot < 14);
                TArray<UStaticMeshComponent*> Parts;
                Mode->Scene()->GetComponents(Parts);
                for (auto* Part : Parts)
                    if (Part->GetStaticMesh() == Sample->GetStaticMesh())
                        Part->SetScalarParameterValueOnMaterials(TEXT("Dampness"), Shot == 12 || Shot == 13 ? 1 : 0);
            }
            else
            {
                Mode->Scene()->SetWorkLights(true);
                const int Frame = Shot - 16;
                State.ElapsedUs = Frame * 41667;
                State.Boards[0] = Frame < 8 || Frame >= 62 ? 60 : Frame < 16 ? 30 : 0;
                State.Boards[1] = Frame < 28 || Frame >= 54 ? 60 : Frame < 34 ? 30 : 0;
                const FVector Eye(234, 42 - Frame * 1.2, 130);
                Camera->SetActorLocationAndRotation(Eye, (FVector(0,0,94) - Eye).Rotation());
            }
            Mode->Scene()->Sync(State);
        }
        return false;
    }
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOakProof, "Zomb.Oak.Proof",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FOakProof::RunTest(const FString& Parameters)
{
    AddCommand(new FOakSequence);
    return true;
}
#endif
