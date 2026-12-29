#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ZombPlayer.generated.h"

class AZombGameMode;
class UCameraComponent;
class UStaticMeshComponent;
class UZombHand;

UCLASS()
class AZombPlayer final : public ACharacter
{
    GENERATED_BODY()

public:
    AZombPlayer();
    void BeginPlay() override;
    void SetupPlayerInputComponent(UInputComponent* Input) override;
    void Tick(float DeltaSeconds) override;
    FVector Feet() const;
    FVector PursuitFeet() const;
    FVector AimOrigin() const;
    FVector Muzzle() const;
    float AimFraction() const { return AimAlpha; }
    float LookScale() const;
    double SpreadDegrees() const;
    bool Sprinting() const;
    void StopInput(bool bPause = false);

private:
    void Forward(float Value);
    void Strafe(float Value);
    void Turn(float Value);
    void Look(float Value);
    void StartSprint() { bSprint = true; }
    void EndSprint() { bSprint = false; }

    void StartJump();
    void StartAim();
    void EndAim() { bAimHeld = false; }

    bool AimingWeapon() const;
    bool bAimHeld = false;
    float AimAlpha = 0.f;
    float LoadAlpha = 0.f; // How far the shotgun is rolled over to load shells.
    bool bSprint = false;
    UPROPERTY()
    TObjectPtr<AZombGameMode> Mode;
    UPROPERTY()
    TObjectPtr<UCameraComponent> Camera;
    UPROPERTY()
    TObjectPtr<USceneComponent> Pistol;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Slide;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Magazine;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Hammer;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Trigger;
    UPROPERTY()
    TObjectPtr<USceneComponent> Axe;
    UPROPERTY()
    TObjectPtr<USceneComponent> Shotgun;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Pump;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Carrier;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> ShotgunTrigger;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Shell;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Hull;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Plank;
    UPROPERTY()
    TObjectPtr<UZombHand> RightHand;
    UPROPERTY()
    TObjectPtr<UZombHand> LeftHand;
};
