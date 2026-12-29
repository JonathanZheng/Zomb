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
    bool LightsOn() const { return Run.State().Mains == Zomb::Power::On; }
    FString BellCaption() const; // Who comes next. Empty when there is nothing to announce.
    FString BreachCaption() const;
    FString Bearing(Zomb::Entrance Door) const; // Where that entrance is from the defender's view.
    bool CanSprint() const { return Run.CanSprint() && !bSwingPending; }
    double SwingSeconds() const;
    bool AxeHit() const { return bAxeHit; }
    int64 PistolShotUs() const { return LastPistolShotUs; }
    int64 ShotgunShotUs() const { return LastShotgunShotUs; }
    FString Prompt() const;
    static FString Objective(const Zomb::Encounter& Run); // The line at the bottom of the HUD.
    bool ConfirmingReset() const { return Asking == Question::Reset; }
    bool ConfirmingQuit() const { return Asking == Question::Quit; }

    void StartDrill();
    void StartSiege(const Zomb::SpawnPlan& Plan, int32 Wave = 0);
    void RestartDrill();
    void PressReset(); // The T key.
    void PauseDrill();
    void PressEscape();
    void PressQuit(); // The Q key, which drops a plank during play.
    void PressEnter();
    void ToggleLights();
    void HoldBreaker();
    void ReleaseBreaker() { Run.ReleaseBreaker(); }
    void PlaceSnare() { PlaceTrap(Zomb::Trap::Snare); }
    void PlacePlate() { PlaceTrap(Zomb::Trap::Plate); }
    FString TrapCaption() const;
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
    enum class Question { None, Reset, Quit }; // Asked on the pause screen.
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
    void QuitGame();
    void SyncActors();
    void ResolveAttack(bool bAxe);
    FHitResult TraceShot(const AZombPlayer& Player, FVector Aim) const;
    void FireShotgun();
    void RecordPose(const TCHAR* Event) const;
    void SampleProfile(int64 Before);
    void LoadDrillAudio();
    USoundWave* Wave(Zomb::Cue Sound) const;
    void PlayCue(Zomb::Cue Sound, FVector Where, float Volume = 1.f, float Pitch = 1.f);
    void PlayGasp(FVector Where);
    void StopDrillCues();
    void SetPowerAudio();
    void ApplyPower();
    bool NearBreaker() const;
    int32 LandingAt(FVector Feet) const;
    void PlaceTrap(Zomb::Trap Kind);
    void CheckTraps();
    void BeginWave();
    void PlayBell(Zomb::Arrivals Coming);
    void PlayBoardChange(Zomb::Entrance Entrance, std::size_t Index, int OldHealth, int NewHealth, bool bBreach);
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
    TArray<TWeakObjectPtr<UAudioComponent>> OneShots;

    Zomb::Encounter Run;
    Zomb::Footfalls PlayerSteps;
    std::array<Zomb::Footfalls, Zomb::WalkerCount> EnemySteps;
    std::array<int64, Zomb::WalkerCount> LastLungeUs{};
    Zomb::DrillProfile Profile;
    Zomb::DrillClock Clock;
    bool bAxeHit = false;
    int64 LastPistolShotUs = -Zomb::Encounter::PistolCooldownUs;
    int64 LastShotgunShotUs = -2 * Zomb::Encounter::PumpCooldownUs; // Long enough ago for the hull to have landed.
    int64 SwingStartUs = -1;
    int64 LastDryFireUs = -1;
    int64 LastBellUs = -1;
    Zomb::Arrivals Announced;
    int32 FirstWave = 0; // From -ZombWave, for testing.
    bool bSwingPending = false;
    bool bStarted = false;
    bool bRepairHeld = false;
    Question Asking = Question::None;
    int64 LastTrapUs = -1;
    FString TrapMessage;
    bool bLargeHud = false;
    bool bProfile = false;
};
