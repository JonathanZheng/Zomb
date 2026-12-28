#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ZombPlayer.generated.h"

class AZombGameMode;
class UCameraComponent;
class UStaticMeshComponent;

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
    FVector AimOrigin() const;
    FVector Muzzle() const;
    bool Sprinting() const;
    void StopInput();

private:
    void Forward(float Value);
    void Strafe(float Value);
    void Turn(float Value);
    void Look(float Value);
    void StartSprint() { bSprint = true; }
    void EndSprint() { bSprint = false; }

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
    TObjectPtr<UStaticMeshComponent> Plank;
};
