#pragma once

#include "CoreMinimal.h"
#include "DrillAudio.h"
#include "DrillClock.h"
#include "DrillProfile.h"
#include "Encounter.h"
#include "GameFramework/GameModeBase.h"
#include "ZombGameMode.generated.h"

class APlayerStart;
class AZombCathedral;
class AZombPlayer;
class AZombWalker;
class UAudioComponent;
class USoundAttenuation;
class USoundWave;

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
    bool BellCaption() const;
    bool CanSprint() const { return Run.CanSprint() && !bSwingPending; }
    float SwingPhase() const;
    FString Prompt() const;

    void StartDrill();
    void RestartDrill();
    void PauseDrill();
    void ToggleLights();
    void CaptureView();
    void ToggleHud() { bLargeHud = !bLargeHud; }
    void Attack();
    void EquipPistol();
    void EquipAxe();
    void Reload();
    void Use();
    void Release();
    void Drop();

private:
    enum class Action { None, Repair, Plank, Breaker, Vestry };
    struct Focus
    {
        Action Kind = Action::None;
        int32 Id = -1;
    };

    AZombPlayer* Defender() const;
    Focus FindUse() const;
    bool DoorClear() const;
    void SyncActors();
    void ResolveAttack(bool bAxe);
    void RecordPose(const TCHAR* Event) const;
    void SampleProfile(int64 Before);
    void LoadDrillAudio();
    USoundWave* Wave(Zomb::Cue Sound) const;
    void PlayCue(Zomb::Cue Sound, FVector Where, float Volume = 1.f, float Pitch = 1.f) const;
    void SetPowerAudio();
    void PlayBell();
    void PlayBoardChanges(const std::array<int, 2>& Before, const std::array<int, 2>& After, FVector Door);
    void PlayMovementAudio(const AZombPlayer& Player);

    UPROPERTY()
    TObjectPtr<AZombCathedral> Cathedral;
    UPROPERTY()
    TObjectPtr<APlayerStart> StartPoint;
    UPROPERTY()
    TArray<TObjectPtr<AZombWalker>> Walkers;
    UPROPERTY()
    TArray<TObjectPtr<USoundWave>> Waves;
    UPROPERTY()
    TObjectPtr<USoundAttenuation> SoundSpace;
    UPROPERTY()
    TObjectPtr<UAudioComponent> PowerAudio;

    Zomb::Encounter Run;
    Zomb::Footfalls PlayerSteps;
    std::array<Zomb::Footfalls, Zomb::WalkerCount> EnemySteps;
    Zomb::DrillProfile Profile;
    Zomb::DrillClock Clock;
    int64 SwingStartUs = -1;
    int64 LastDryFireUs = -1;
    int64 LastBellUs = -1;
    bool bSwingPending = false;
    bool bStarted = false;
    bool bRepairHeld = false;
    bool bLights = true;
    bool bLargeHud = false;
    bool bProfile = false;
};
