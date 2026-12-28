#pragma once

#include "CoreMinimal.h"
#include "DrillClock.h"
#include "DrillProfile.h"
#include "Encounter.h"
#include "GameFramework/GameModeBase.h"
#include "ZombGameMode.generated.h"

class APlayerStart;
class AZombCathedral;
class AZombPlayer;
class AZombWalker;

UCLASS()
class AZombGameMode final : public AGameModeBase
{
    GENERATED_BODY()

public:
    AZombGameMode();
    void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    void Tick(float DeltaSeconds) override;

    const Zomb::Encounter& Drill() const { return Run; }
    AZombCathedral* Scene() const { return Cathedral.Get(); }
    bool Preparing() const { return !bStarted; }
    bool Active() const;
    bool LargeHud() const { return bLargeHud; }
    bool LightsOn() const { return bLights; }
    bool CanSprint() const { return Run.CanSprint() && !bSwingPending; }
    float SwingPhase() const;
    FString Prompt() const;

    void StartDrill();
    void StartAssault(const Zomb::SpawnPlan& Plan);
    void RestartDrill();
    void PauseDrill();
    void ToggleLights();
    void CaptureView();
    void ToggleHud() { bLargeHud = !bLargeHud; }
    void Attack();
    void EquipPistol();
    void EquipAxe();
    void EquipShotgun();
    void Reload();
    void Use();
    void Release();
    void Drop();

private:
    enum class Action { None, Repair, Plank, Breaker, Vestry, Shotgun };
    struct Focus
    {
        Action Kind = Action::None;
        int32 Id = -1;
        Zomb::Entrance Door = Zomb::Entrance::West;
    };

    AZombPlayer* Defender() const;
    Focus FindUse() const;
    bool DoorClear(Zomb::Entrance Door) const;
    void SyncActors();
    void ResolveAttack(bool bAxe);
    FHitResult TraceShot(const AZombPlayer& Player, FVector Aim) const;
    void FireShotgun();
    void RecordPose(const TCHAR* Event) const;
    void SampleProfile(int64 Before);

    UPROPERTY()
    TObjectPtr<AZombCathedral> Cathedral;
    UPROPERTY()
    TObjectPtr<APlayerStart> StartPoint;
    UPROPERTY()
    TArray<TObjectPtr<AZombWalker>> Walkers;

    Zomb::Encounter Run;
    Zomb::DrillProfile Profile;
    Zomb::DrillClock Clock;
    int64 SwingStartUs = -1;
    bool bSwingPending = false;
    bool bStarted = false;
    bool bRepairHeld = false;
    bool bLights = true;
    bool bLargeHud = false;
    bool bProfile = false;
};
