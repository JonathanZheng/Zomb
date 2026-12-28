#include "DrillAudio.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundWaveProcedural.h"
#include "ZombCathedral.h"
#include "ZombGameMode.h"
#include "ZombPlayer.h"
#include "ZombWalker.h"

namespace
{
using Zomb::Cue;

constexpr const TCHAR* WaveNames[] = {
    TEXT("Approach"), TEXT("Lunge"), TEXT("Hurt"), TEXT("Death"), TEXT("Brute"),
    TEXT("StepA"), TEXT("StepB"), TEXT("StepC"), TEXT("Wood"), TEXT("Crack"),
    TEXT("Shot"), TEXT("Reload"), TEXT("Click"), TEXT("Swing"), TEXT("Impact"),
    TEXT("Bell"), TEXT("PowerTrip"), TEXT("PowerHum"), TEXT("Scrape")
};
static_assert(UE_ARRAY_COUNT(WaveNames) == static_cast<int32>(Cue::Count));
constexpr Cue Steps[] = {Cue::StepA, Cue::StepB, Cue::StepC};
}

bool Zomb::Footfalls::Moved(FVector Feet, bool bGrounded, double Stride)
{
    const double Travel = bTracking ? FVector::Dist2D(Previous, Feet) : 0;
    Previous = Feet;
    bTracking = bGrounded;
    if (!bGrounded || Travel > 300)
    {
        Distance = 0;
        return false;
    }
    if (Travel < 0.1)
        return false;
    Distance += Travel;
    if (Distance < Stride)
        return false;
    Distance = FMath::Fmod(Distance, Stride);
    return true;
}

void AZombGameMode::LoadDrillAudio()
{
    if (!GetWorld()->AllowAudioPlayback() || !GetWorld()->GetAudioDeviceRaw())
        return;

    Waves.SetNum(UE_ARRAY_COUNT(WaveNames));
    for (int32 I = 0; I < Waves.Num(); ++I)
    {
        const TCHAR* Name = WaveNames[I];
        const FString Path = FString::Printf(TEXT("/Game/Audio/Drill/%s.%s"), Name, Name);
        Waves[I] = LoadObject<USoundWave>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
    }
    SoundSpace = NewObject<USoundAttenuation>(this);
    SoundSpace->Attenuation.bAttenuate = true;
    SoundSpace->Attenuation.bSpatialize = true;
    SoundSpace->Attenuation.AttenuationShapeExtents = FVector(100, 0, 0);
    SoundSpace->Attenuation.FalloffDistance = 3900;
}

USoundWave* AZombGameMode::Wave(Cue Sound) const
{
    const int32 Index = static_cast<int32>(Sound);
    return Waves.IsValidIndex(Index) ? Waves[Index].Get() : nullptr;
}

void AZombGameMode::PlayCue(Cue Sound, FVector Where, float Volume, float Pitch)
{
    if (USoundWave* Clip = Wave(Sound))
    {
        OneShots.RemoveAllSwap([](const auto& Shot) { return !Shot.IsValid(); });
        if (auto* Shot = UGameplayStatics::SpawnSoundAtLocation(this, Clip, Where, FRotator::ZeroRotator,
            Volume, Pitch, 0, SoundSpace.Get()))
            OneShots.Add(Shot);
    }
}

// A short inhalation from filtered noise, one voice per dash.
void AZombGameMode::PlayGasp(FVector Where)
{
    if (!SoundSpace)
        return;
    constexpr int32 Rate = 24000;
    FRandomStream Noise(52);
    TArray<int16> Samples;
    float Breath = 0;
    for (int32 I = 0; I < Rate / 3; ++I)
    {
        const float T = 3.f * I / Rate;
        Breath += (Noise.FRandRange(-1.f, 1.f) - Breath) * (0.15f + T * 0.3f);
        Samples.Add(static_cast<int16>(Breath * 26000 * FMath::Sin(PI * T)));
    }
    auto* Inhale = NewObject<USoundWaveProcedural>();
    Inhale->SetSampleRate(Rate);
    Inhale->NumChannels = 1;
    Inhale->Duration = 1.f / 3;
    Inhale->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
    if (auto* Voice = UGameplayStatics::SpawnSoundAtLocation(this, Inhale, Where, FRotator::ZeroRotator,
        1, 1, 0, SoundSpace.Get()))
    {
        OneShots.Add(Voice);
        Voice->FadeOut(0.4f, 0);
    }
}

void AZombGameMode::StopDrillCues()
{
    for (const auto& Shot : OneShots)
        if (auto* Component = Shot.Get())
            Component->Stop();
    OneShots.Reset();
}

void AZombGameMode::SetPowerAudio()
{
    if (!LightsOn() || !bStarted)
    {
        if (PowerAudio)
            PowerAudio->Stop();
        PowerAudio = nullptr;
    }
    else if (!PowerAudio && Wave(Cue::PowerHum))
    {
        PowerAudio = UGameplayStatics::SpawnSoundAtLocation(this, Wave(Cue::PowerHum),
            Zomb::World(Zomb::Cathedral().Breaker) + FVector(0, 0, 90), FRotator::ZeroRotator,
            0.28f, 1.f, 0.f, SoundSpace.Get());
    }
}

// One toll over each entrance under threat. The side gate's bell is lower.
void AZombGameMode::PlayBell(Zomb::Arrivals Coming)
{
    LastBellUs = Run.State().ElapsedUs;
    Announced = Coming;
    const auto& Plan = Zomb::Cathedral();
    if (Coming.West)
        PlayCue(Cue::Bell, Zomb::World(Plan.WestDoor) + FVector(0, 0, 880), 0.9f);
    if (Coming.Side)
        PlayCue(Cue::Bell, Zomb::World(Plan.SideGate) + FVector(0, 0, 880), 0.9f, 0.8f);
}

void AZombGameMode::PlayBoardChange(Zomb::Entrance Entrance, std::size_t Index,
    int OldHealth, int NewHealth, bool bBreach)
{
    const auto& Plan = Zomb::Cathedral();
    const FVector Door = Zomb::World(Entrance == Zomb::Entrance::West ? Plan.WestDoor : Plan.SideGate);
    const FVector Board = Door + FVector(0, 0, Index == 0 ? 132 : 74);
    PlayCue(Cue::Wood, Board, bBreach ? 1.0f : 0.78f, bBreach ? 0.77f : 1.f);
    if (NewHealth < OldHealth && (NewHealth == 0 || (OldHealth > 30 && NewHealth <= 30)))
        PlayCue(Cue::Crack, Board, bBreach ? 1.0f : 0.82f, bBreach ? 0.73f : 1.f);
}

void AZombGameMode::PlayMovementAudio(const AZombPlayer& Player)
{
    const bool bSprint = Player.Sprinting();
    if (PlayerSteps.Moved(Player.Feet(), Player.GetCharacterMovement()->IsMovingOnGround(),
        bSprint ? 176 : 145))
    {
        PlayCue(Steps[PlayerSteps.Step++ % UE_ARRAY_COUNT(Steps)], Player.Feet(),
            bSprint ? 0.64f : 0.49f, bSprint ? 1.05f : 1.f);
    }

    for (int32 I = 0; I < Walkers.Num(); ++I)
    {
        const AZombWalker* Enemy = Walkers[I].Get();
        auto& Track = EnemySteps[I];
        if (!Enemy)
        {
            Track = {};
            continue;
        }
        if (!Track.Moved(Enemy->Feet(), Enemy->GetCharacterMovement()->IsMovingOnGround(), 96))
            continue;
        const int32 Step = Track.Step++;
        if (Step == 0 && Run.State().Walkers[I].Lane == 0)
            PlayCue(Cue::Approach, Enemy->GetActorLocation(), 0.65f);
        PlayCue(Step % 4 == 2 ? Cue::Scrape : Steps[(Step + I) % UE_ARRAY_COUNT(Steps)],
            Enemy->Feet(), 0.42f, I % 2 == 0 ? 0.82f : 0.94f);
    }
}
