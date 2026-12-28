#include "ZombPlayer.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ZombCathedral.h"
#include "ZombGameMode.h"

AZombPlayer::AZombPlayer()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
    GetCapsuleComponent()->CanCharacterStepUpOn = ECB_No;
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
    GetCharacterMovement()->MaxWalkSpeed = 360.f;
    GetCharacterMovement()->MaxStepHeight = 40.f;
    bUseControllerRotationYaw = true;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Camera->SetupAttachment(GetRootComponent());
    Camera->SetRelativeLocation({0, 0, 72});
    Camera->bUsePawnControlRotation = true;
    Camera->SetFieldOfView(90.f);
    Camera->bOverrideAspectRatioAxisConstraint = true;
    Camera->AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
    Pistol = CreateDefaultSubobject<USceneComponent>(TEXT("Pistol"));
    Pistol->SetupAttachment(Camera);
    Camera->SetEnableFirstPersonScale(true);
    Camera->SetFirstPersonScale(.54f);
    auto AddPart = [this](const TCHAR* Name)
    {
        auto* Piece = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Piece->SetupAttachment(Pistol);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
        const FString Path = FString::Printf(TEXT("/Game/Pistol/SM_Pistol%s.SM_Pistol%s"), Name, Name);
        ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(*Path);
        Piece->SetStaticMesh(Mesh.Object);
        return Piece;
    };
    AddPart(TEXT("Frame"));
    Slide = AddPart(TEXT("Slide"));
    Magazine = AddPart(TEXT("Magazine"));
    Hammer = AddPart(TEXT("Hammer"));
    Trigger = AddPart(TEXT("Trigger"));
    Axe = CreateDefaultSubobject<USceneComponent>(TEXT("Axe"));
    Axe->SetupAttachment(Camera);
    auto* Tool = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WoodenAxe"));
    Tool->SetupAttachment(Axe);
    Tool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Game/Axe/SM_WoodenAxe.SM_WoodenAxe"));
    Tool->SetStaticMesh(Mesh.Object);
    Shotgun = CreateDefaultSubobject<USceneComponent>(TEXT("Shotgun"));
    Shotgun->SetupAttachment(Camera);
}

void AZombPlayer::BeginPlay()
{
    Super::BeginPlay();
    Mode = GetWorld()->GetAuthGameMode<AZombGameMode>();
    if (!Mode || !Mode->Scene())
        return;

    auto& Scene = *Mode->Scene();
    Scene.AddShotgun(Shotgun);
    Plank = Scene.Part(Camera, {34, -23, -20}, {67, 8, 10}, {237, 168, 78});
    Plank->SetRelativeRotation(FRotator(5, 8, 0));
    Plank->SetVisibility(false);
    // There is no body to cast a matching shadow.
    for (auto* Held : {Pistol.Get(), Axe.Get(), Shotgun.Get()})
        for (auto& Piece : Held->GetAttachChildren())
            CastChecked<UStaticMeshComponent>(Piece)->SetCastShadow(false);
    Plank->SetCastShadow(false);
    Axe->SetVisibility(false, true);
    Shotgun->SetVisibility(false, true);
}

void AZombPlayer::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Mode = GetWorld()->GetAuthGameMode<AZombGameMode>();
    if (!Mode)
        return;

    Input->BindAxis(TEXT("Forward"), this, &AZombPlayer::Forward);
    Input->BindAxis(TEXT("Strafe"), this, &AZombPlayer::Strafe);
    Input->BindAxis(TEXT("Turn"), this, &AZombPlayer::Turn);
    Input->BindAxis(TEXT("Look"), this, &AZombPlayer::Look);
    Input->BindAction(TEXT("Sprint"), IE_Pressed, this, &AZombPlayer::StartSprint);
    Input->BindAction(TEXT("Sprint"), IE_Released, this, &AZombPlayer::EndSprint);
    Input->BindAction(TEXT("StartDrill"), IE_Pressed, Mode.Get(), &AZombGameMode::PressEnter).bExecuteWhenPaused = true;
    Input->BindAction(TEXT("Attack"), IE_Pressed, Mode.Get(), &AZombGameMode::Attack);
    Input->BindAction(TEXT("Pistol"), IE_Pressed, Mode.Get(), &AZombGameMode::EquipPistol);
    Input->BindAction(TEXT("Axe"), IE_Pressed, Mode.Get(), &AZombGameMode::EquipAxe);
    Input->BindAction(TEXT("Shotgun"), IE_Pressed, Mode.Get(), &AZombGameMode::EquipShotgun);
    Input->BindAction(TEXT("Reload"), IE_Pressed, Mode.Get(), &AZombGameMode::Reload);
    Input->BindAction(TEXT("Interact"), IE_Pressed, Mode.Get(), &AZombGameMode::Use);
    Input->BindAction(TEXT("Interact"), IE_Released, Mode.Get(), &AZombGameMode::Release).bExecuteWhenPaused = true;
    Input->BindAction(TEXT("Drop"), IE_Pressed, Mode.Get(), &AZombGameMode::Drop);
    Input->BindAction(TEXT("Breaker"), IE_Pressed, Mode.Get(), &AZombGameMode::HoldBreaker);
    Input->BindAction(TEXT("Breaker"), IE_Released, Mode.Get(), &AZombGameMode::ReleaseBreaker).bExecuteWhenPaused = true;
    Input->BindAction(TEXT("Snare"), IE_Pressed, Mode.Get(), &AZombGameMode::PlaceSnare);
    Input->BindAction(TEXT("Plate"), IE_Pressed, Mode.Get(), &AZombGameMode::PlacePlate);
    Input->BindAction(TEXT("WorkLights"), IE_Pressed, Mode.Get(), &AZombGameMode::ToggleLights);
    Input->BindAction(TEXT("PauseDrill"), IE_Pressed, Mode.Get(), &AZombGameMode::PauseDrill).bExecuteWhenPaused = true;
    Input->BindAction(TEXT("Escape"), IE_Pressed, Mode.Get(), &AZombGameMode::PressEscape).bExecuteWhenPaused = true;
    Input->BindAction(TEXT("QuitSiege"), IE_Pressed, Mode.Get(), &AZombGameMode::PressQuit).bExecuteWhenPaused = true;
    Input->BindAction(TEXT("RestartDrill"), IE_Pressed, Mode.Get(), &AZombGameMode::PressReset).bExecuteWhenPaused = true;
    Input->BindAction(TEXT("HudScale"), IE_Pressed, Mode.Get(), &AZombGameMode::ToggleHud).bExecuteWhenPaused = true;
    Input->BindAction(TEXT("CaptureView"), IE_Pressed, Mode.Get(), &AZombGameMode::CaptureView);
}

void AZombPlayer::Forward(float Value)
{
    if (Mode && Mode->Active())
        AddMovementInput(GetActorForwardVector(), Value);
}

void AZombPlayer::Strafe(float Value)
{
    if (Mode && Mode->Active())
        AddMovementInput(GetActorRightVector(), Value);
}

void AZombPlayer::Turn(float Value)
{
    if (Mode && Mode->Active())
        AddControllerYawInput(Value);
}

void AZombPlayer::Look(float Value)
{
    if (Mode && Mode->Active())
        AddControllerPitchInput(Value);
}

FVector AZombPlayer::Feet() const
{
    return GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

FVector AZombPlayer::AimOrigin() const
{
    return Camera->GetComponentLocation();
}

FVector AZombPlayer::Muzzle() const
{
    return AimOrigin() + GetControlRotation().RotateVector({42, 13, -12});
}

bool AZombPlayer::Sprinting() const
{
    return bSprint && Mode && Mode->CanSprint() && GetVelocity().SizeSquared2D() > 1;
}

void AZombPlayer::StopInput()
{
    bSprint = false;
    ConsumeMovementInputVector();
    GetCharacterMovement()->StopMovementImmediately();
}

void AZombPlayer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Mode || !Plank)
        return;

    const auto& Run = Mode->Drill();
    const auto& State = Run.State();
    if (Run.Stamina() <= 0)
        bSprint = false;
    GetCharacterMovement()->MaxWalkSpeed = bSprint && Mode->CanSprint() ? 600.f : 360.f;

    // A plank fills both hands, so the two-handed weapons go away.
    const bool bHandsFree = State.CarriedPlank < 0;
    Pistol->SetVisibility(State.Equipped == Zomb::Weapon::Pistol, true);
    Axe->SetVisibility(State.Equipped == Zomb::Weapon::Axe && bHandsFree, true);
    Shotgun->SetVisibility(State.Equipped == Zomb::Weapon::Shotgun && bHandsFree, true);
    Plank->SetVisibility(State.CarriedPlank >= 0);

    const bool bReload = State.ReloadUntilUs > State.ElapsedUs;
    const float Kick = FMath::Clamp(static_cast<float>(State.NextAttackUs - State.ElapsedUs) / 250000.f, 0.f, 1.f);
    if (Pistol->IsVisible())
    {
        const double Reload = bReload ? 1. - double(State.ReloadUntilUs - State.ElapsedUs)
            / Zomb::Encounter::ReloadDurationUs : 0.;
        const double Tilt = FMath::SmoothStep(0., .23, Reload) - FMath::SmoothStep(.76, 1., Reload);
        const double Drop = FMath::SmoothStep(.18, .39, Reload) - FMath::SmoothStep(.49, .71, Reload);
        const double Shot = (State.ElapsedUs - Mode->PistolShotUs()) / 1000000.;
        const double Recoil = FMath::SmoothStep(0., .045, Shot) - FMath::SmoothStep(.045, .25, Shot);
        const double Cycle = FMath::SmoothStep(0., .03, Shot) - FMath::SmoothStep(.04, .112, Shot);
        const double Lock = State.Loaded == 0 ? FMath::SmoothStep(0., .03, Shot)
            * (1. - FMath::SmoothStep(.73, .79, Reload)) : 0.;
        const double Travel = FMath::Max(Cycle, Lock);
        Pistol->SetRelativeLocationAndRotation({32 - 2 * Recoil + 3 * Tilt, 13 + 3 * Tilt, -17 + 10 * Tilt},
            FRotator(3 + 9 * Recoil + 9 * Tilt, -5 + 38 * Tilt, -42 * Tilt - 2 * Recoil));
        Slide->SetRelativeLocation({-3.6 * Travel, 0, 0});
        Magazine->SetRelativeLocation({-4 * Drop, 0, -18 * Drop});
        // Rotate about the source pins. The exported meshes share the frame origin.
        auto Pivot = [](UStaticMeshComponent* Part, FVector Pin, double Angle)
        {
            const FRotator Rotation(Angle, 0, 0);
            Part->SetRelativeLocationAndRotation(Pin - Rotation.RotateVector(Pin), Rotation);
        };
        Pivot(Hammer, {-2.9, 0, 4.94}, -32 * (1. - FMath::SmoothStep(0., .044, Shot)));
        Pivot(Trigger, {5.12, 0, 3.58}, -9 * (1. - FMath::SmoothStep(.05, .17, Shot)));
    }
    Shotgun->SetRelativeLocationAndRotation({(bReload ? 22.0 : 28.0) - Kick * 6, 14, bReload ? -22.0 : -16.0},
        FRotator(bReload ? 24.f : Kick * 9.f, -4, bReload ? -35.f : 0.f));
    if (Axe->IsVisible())
    {
        // The cutting edge reaches the centre of the sweep at 175 ms. A hit
        // checks the head there, while a miss carries it past the target.
        const double Time = Mode->SwingSeconds();
        const double Windup = FMath::SmoothStep(0., .065, Time) - FMath::SmoothStep(.065, .175, Time);
        const double Strike = FMath::SmoothStep(.055, .175, Time) - FMath::SmoothStep(.30, .76, Time);
        const double Follow = FMath::SmoothStep(.175, .29, Time) - FMath::SmoothStep(.29, .58, Time);
        const double Finish = Mode->AxeHit() ? -.18 * Follow : Follow;
        const FVector Grip = FVector(45, 23, -30) + Windup * FVector(1, -1, 8)
            + Strike * FVector(17, -17, 28) + Finish * FVector(-4, -12, -10);
        const FRotator Pose(-11 + 14 * Windup - 49 * Strike - 21 * Finish,
            -24 + 13 * Windup + 15 * Strike - 14 * Finish, 10 + 6 * Windup - 10 * Strike);
        // Project the whole tool toward the eye, preserving its angular size
        // while keeping the extended head inside the player capsule.
        constexpr double ViewScale = .30;
        Axe->SetRelativeTransform(FTransform(Pose, Grip * ViewScale, FVector(ViewScale)));
    }
}
