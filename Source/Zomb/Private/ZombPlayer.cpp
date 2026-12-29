#include "ZombPlayer.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ZombCathedral.h"
#include "ZombGameMode.h"
#include "ZombHand.h"

AZombPlayer::AZombPlayer()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
    GetCapsuleComponent()->CanCharacterStepUpOn = ECB_No;
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
    GetCharacterMovement()->MaxWalkSpeed = 360.f;
    GetCharacterMovement()->MaxStepHeight = 40.f;
    // About 110 cm at world gravity, enough clearance over the 92 cm rail.
    GetCharacterMovement()->JumpZVelocity = 465.f;
    GetCharacterMovement()->AirControl = .35f;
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
    auto AddPart = [this](USceneComponent* Parent, const TCHAR* Weapon, const TCHAR* Name)
    {
        const FString Label = FString(Weapon) + Name;
        auto* Piece = CreateDefaultSubobject<UStaticMeshComponent>(*Label);
        Piece->SetupAttachment(Parent);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
        const FString Path = FString::Printf(TEXT("/Game/%s/SM_%s.SM_%s"), Weapon, *Label, *Label);
        ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(*Path);
        Piece->SetStaticMesh(Mesh.Object);
        return Piece;
    };
    AddPart(Pistol, TEXT("Pistol"), TEXT("Frame"));
    Slide = AddPart(Pistol, TEXT("Pistol"), TEXT("Slide"));
    Magazine = AddPart(Pistol, TEXT("Pistol"), TEXT("Magazine"));
    Hammer = AddPart(Pistol, TEXT("Pistol"), TEXT("Hammer"));
    Trigger = AddPart(Pistol, TEXT("Pistol"), TEXT("Trigger"));
    Axe = CreateDefaultSubobject<USceneComponent>(TEXT("Axe"));
    Axe->SetupAttachment(Camera);
    auto* Tool = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WoodenAxe"));
    Tool->SetupAttachment(Axe);
    Tool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Tool->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Game/Axe/SM_WoodenAxe.SM_WoodenAxe"));
    Tool->SetStaticMesh(Mesh.Object);
    Shotgun = CreateDefaultSubobject<USceneComponent>(TEXT("Shotgun"));
    Shotgun->SetupAttachment(Camera);
    AddPart(Shotgun, TEXT("Shotgun"), TEXT("Body"));
    Pump = AddPart(Shotgun, TEXT("Shotgun"), TEXT("Pump"));
    Carrier = AddPart(Shotgun, TEXT("Shotgun"), TEXT("Carrier"));
    ShotgunTrigger = AddPart(Shotgun, TEXT("Shotgun"), TEXT("Trigger"));
    Shell = AddPart(Shotgun, TEXT("Shotgun"), TEXT("Shell"));
    Hull = AddPart(Shotgun, TEXT("Shotgun"), TEXT("Hull"));
    Plank = AddPart(Camera, TEXT("Oak"), TEXT("Board"));
    auto AddHand = [this](const TCHAR* Side)
    {
        auto* Hand = CreateDefaultSubobject<UZombHand>(*(FString(Side) + TEXT("Hand")));
        Hand->SetupAttachment(Camera);
        ConstructorHelpers::FObjectFinder<USkeletalMesh> Skin(
            *FString::Printf(TEXT("/Game/Hands/SK_Hand%s.SK_Hand%s"), Side, Side));
        Hand->SetSkinnedAssetAndUpdate(Skin.Object);
        return Hand;
    };
    RightHand = AddHand(TEXT("Right"));
    LeftHand = AddHand(TEXT("Left"));
    LeftHand->Mirror();
}

void AZombPlayer::BeginPlay()
{
    Super::BeginPlay();
    Mode = GetWorld()->GetAuthGameMode<AZombGameMode>();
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
    Input->BindAction(TEXT("Jump"), IE_Pressed, this, &AZombPlayer::StartJump);
    Input->BindAction(TEXT("Aim"), IE_Pressed, this, &AZombPlayer::StartAim);
    Input->BindAction(TEXT("Aim"), IE_Released, this, &AZombPlayer::EndAim).bExecuteWhenPaused = true;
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

void AZombPlayer::StartJump()
{
    if (Mode && Mode->Active() && GetCharacterMovement()->IsMovingOnGround())
        Jump();
}

void AZombPlayer::StartAim()
{
    bAimHeld = Mode && Mode->Active();
}

float AZombPlayer::LookScale() const
{
    // Match screen motion at the centre to the 90 degree hip view.
    return FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView * .5f));
}

double AZombPlayer::SpreadDegrees() const
{
    if (Mode->Drill().State().Equipped == Zomb::Weapon::Shotgun)
        return FMath::Lerp(Zomb::ShotgunSpreadDegrees, 2., AimAlpha);
    return .25 * (1. - AimAlpha);
}

void AZombPlayer::Turn(float Value)
{
    if (Mode && Mode->Active())
        AddControllerYawInput(Value * LookScale());
}

void AZombPlayer::Look(float Value)
{
    if (Mode && Mode->Active())
        AddControllerPitchInput(Value * LookScale());
}

FVector AZombPlayer::Feet() const
{
    return GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

FVector AZombPlayer::PursuitFeet() const
{
    // Pursue the floor under a jump. A gallery drop only comes into
    // striking range near the bottom, never through the gallery slab.
    const FVector Here = Feet();
    // A player balancing on the rail is still reachable from the gallery.
    // Route to the nearest capsule centre on that side of the lip.
    if (Here.X > 0 && Here.X < 2400 && Here.Z >= 500 && Here.Z <= 620 && Here.Y >= 446 && Here.Y < 532)
        return {Here.X, 532, 500};
    FHitResult Floor;
    if (GetCharacterMovement()->IsFalling() && GetWorld()->LineTraceSingleByObjectType(
        Floor, Here, Here - FVector(0, 0, 120), FCollisionObjectQueryParams(ECC_WorldStatic)))
        return Floor.ImpactPoint;
    return Here;
}

FVector AZombPlayer::AimOrigin() const
{
    return Camera->GetComponentLocation();
}

FVector AZombPlayer::Muzzle() const
{
    return AimOrigin() + GetControlRotation().RotateVector(
        FMath::Lerp(FVector(42, 13, -12), FVector(42, 0, -2), AimAlpha));
}

bool AZombPlayer::AimingWeapon() const
{
    if (!bAimHeld || !Mode || !Mode->Active())
        return false;
    const auto& State = Mode->Drill().State();
    return State.Equipped != Zomb::Weapon::Axe && State.CarriedPlank < 0 && State.ReloadUntilUs <= State.ElapsedUs;
}

bool AZombPlayer::Sprinting() const
{
    return bSprint && Mode && Mode->CanSprint() && !AimingWeapon() && AimAlpha == 0
        && GetVelocity().SizeSquared2D() > 1;
}

void AZombPlayer::StopInput(bool bPause)
{
    bSprint = false;
    EndAim();
    StopJumping();
    AimAlpha = 0;
    Camera->SetFieldOfView(90.f);
    ConsumeMovementInputVector();
    if (!bPause || !GetCharacterMovement()->IsFalling())
        GetCharacterMovement()->StopMovementImmediately();
}

void AZombPlayer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Mode)
        return;

    const auto& Run = Mode->Drill();
    const auto& State = Run.State();
    if (Run.Stamina() <= 0)
        bSprint = false;
    const bool bReload = State.ReloadUntilUs > State.ElapsedUs;
    // Lower the sights in flight without granting sprint or extra air speed.
    const bool bSlow = AimingWeapon();
    const bool bAim = bSlow && GetCharacterMovement()->IsMovingOnGround();
    AimAlpha = FMath::FInterpConstantTo(AimAlpha, bAim ? 1.f : 0.f, DeltaSeconds, 6.f);
    Camera->SetFieldOfView(FMath::Lerp(90.f, 65.f, AimAlpha));
    // Keep the 92 cm sight line inside the 34 cm capsule, even flush
    // against a board. First person scale preserves its angular size.
    // The axe reaches further out, so it shrinks the most.
    Camera->SetFirstPersonScale(State.Equipped == Zomb::Weapon::Shotgun ? .36f
        : State.Equipped == Zomb::Weapon::Axe ? .30f : .54f);
    GetCharacterMovement()->MaxWalkSpeed = bSlow ? 180.f
        : AimAlpha > 0 ? FMath::Lerp(360.f, 180.f, AimAlpha)
        : bSprint && Mode->CanSprint() ? 600.f : 360.f;

    // A plank fills both hands, so the two-handed weapons go away.
    const bool bHandsFree = State.CarriedPlank < 0;
    Pistol->SetVisibility(State.Equipped == Zomb::Weapon::Pistol, true);
    Axe->SetVisibility(State.Equipped == Zomb::Weapon::Axe && bHandsFree, true);
    Shotgun->SetVisibility(State.Equipped == Zomb::Weapon::Shotgun && bHandsFree, true);
    Plank->SetVisibility(!bHandsFree);
    // A board on edge, held by its top. Middle is the offset of its centre from the hand.
    const auto Carry = [this](const FTransform& Board, double Middle)
    {
        const FTransform Mesh(FQuat::Identity, FVector(0, Middle, -5.4), FVector(.54, .37, .257));
        Plank->SetRelativeTransform(Mesh * Board);
    };

    // Rotate about the source pins. The exported meshes share one origin per weapon.
    auto Pivot = [](UStaticMeshComponent* Part, FVector Pin, double Angle)
    {
        const FRotator Rotation(Angle, 0, 0);
        Part->SetRelativeLocationAndRotation(Pin - Rotation.RotateVector(Pin), Rotation);
    };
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
        // Rear notch (-0.81, 7.85) and front blade (16.18, 7.77) in the
        // frame XZ plane. Raise the barrel a quarter degree to level them.
        const FVector Grip = FMath::Lerp(FVector(32, 13, -17), FVector(44, 0, -7.85), AimAlpha);
        Pistol->SetRelativeLocationAndRotation(Grip + FVector(-2 * Recoil + 3 * Tilt, 3 * Tilt, 10 * Tilt),
            FRotator(FMath::Lerp(3.f, .28f, AimAlpha) + 9 * Recoil + 9 * Tilt, -5 * (1 - AimAlpha) + 38 * Tilt,
                -42 * Tilt - 2 * Recoil));
        Slide->SetRelativeLocation({-3.6 * Travel, 0, 0});
        Magazine->SetRelativeLocation({-4 * Drop, 0, -18 * Drop});
        Pivot(Hammer, {-2.9, 0, 4.94}, -32 * (1. - FMath::SmoothStep(0., .044, Shot)));
        const double Pull = 1. - FMath::SmoothStep(.05, .17, Shot);
        Pivot(Trigger, {5.12, 0, 3.58}, -9 * Pull);
        const FTransform Gun = Pistol->GetRelativeTransform();
        const FVector RightElbow = FMath::Lerp(FVector(-2, 18, -22), FVector(13, 6, -17), AimAlpha);
        const FVector LeftElbow = FMath::Lerp(FVector(3, -4, -22), FVector(14.5, -12, -13), AimAlpha);
        FHandPose Right = RightHand->Grip(Zomb::PistolRGrip, Gun, RightElbow);
        Right.Bend[Zomb::TriggerJoint] += 9 * Pull;
        RightHand->Hold(Right);
        FHandPose Left = LeftHand->Grip(Zomb::PistolLGrip, Gun, LeftElbow);
        // The left hand lets go to change the magazine.
        const double Reach = FMath::SmoothStep(.02, .17, Reload) - FMath::SmoothStep(.74, .95, Reload);
        if (!bHandsFree)
        {
            // The board waits under the arm while the hand is busy.
            const FTransform Board(FRotator(-12, -62, -6), FVector(31, -19, -17) + Reach * FVector(-6, -8, -26));
            Carry(Board, -30);
            Left = LeftHand->Grip(Zomb::BoardGrip, Board, FVector(8, -14, -32));
        }
        LeftHand->Hold(UZombHand::Blend(Left,
            LeftHand->Grip(Zomb::MagLGrip, Magazine->GetRelativeTransform() * Gun, LeftElbow), Reach));
    }
    else if (!bHandsFree)
    {
        const FTransform Board(FRotator(-22, 0, 2), FVector(40, 0, -19));
        Carry(Board, 0);
        RightHand->Hold(RightHand->Grip(Zomb::BoardGrip,
            FTransform(FVector(0, 14, 0)) * Board, FVector(12, 25, -30)));
        LeftHand->Hold(LeftHand->Grip(Zomb::BoardGrip,
            FTransform(FVector(0, -13, 0)) * Board, FVector(12, -25, -30)));
    }
    if (Shotgun->IsVisible())
    {
        const double Shot = (State.ElapsedUs - Mode->ShotgunShotUs()) / 1000000.;
        const double Home = .66; // The pump is back, well before the next shot at 0.9 s.
        // A load that starts right after a shot has less time to show its first shell, or none.
        const double Left = (State.ReloadUntilUs - State.ElapsedUs) / 1000000.;
        const double Span = FMath::Min(Zomb::Encounter::ShellDurationUs / 1000000., Shot + Left - Home);
        const bool bLoad = bReload && Shot > Home && Span > .3;
        // Stay rolled over between shells. A shot catches the gun mostly upright.
        LoadAlpha = FMath::FInterpConstantTo(Shot < .1 ? FMath::Min(LoadAlpha, .35f) : LoadAlpha,
            bLoad ? 1.f : 0.f, DeltaSeconds, 5.f);
        const double Tilt = FMath::SmoothStep(0., 1., double(LoadAlpha));
        const double Insert = bLoad ? 1. - Left / Span : 0.;
        const double Recoil = FMath::SmoothStep(0., .045, Shot) - FMath::SmoothStep(.045, .30, Shot);
        const double Back = FMath::SmoothStep(.28, .42, Shot) - FMath::SmoothStep(.50, Home, Shot);
        const double Work = (FMath::SmoothStep(.24, .40, Shot) - FMath::SmoothStep(.52, .80, Shot))
            * (1. - .6 * AimAlpha);
        // Aimed, the eye is 8 cm above the bead line and just behind the receiver. That keeps
        // the stock below the view, and the pitch puts the bead at (50, 5.5) on the centre.
        const FVector Hold = FMath::Lerp(FVector(28, 14, -16), FVector(33.65, 0, -10.3), AimAlpha);
        const FVector Angles = FMath::Lerp(FVector(1, -4, 0), FVector(5.54, 0, 0), AimAlpha); // Pitch, yaw, roll
        // To load, the gun rolls over until the port underneath faces the eye.
        const FVector RolledAngles(25, -22, 150), RolledHold(36, 6, -8);
        const FVector Pose = FMath::Lerp(Angles, RolledAngles, Tilt)
            + Recoil * FVector(7, 0, 0) + Work * FVector(3, 2, 8);
        Shotgun->SetRelativeLocationAndRotation(FMath::Lerp(Hold, RolledHold, Tilt)
            + Recoil * FVector(-5, 0, 0) + Work * FVector(-1, -1, 1), FRotator(Pose.X, Pose.Y, Pose.Z));
        Pump->SetRelativeLocation({-7.05 * Back, 0, 0}); // The bolt rides on the same bars.
        const double Rise = FMath::SmoothStep(.12, .50, Insert);
        const double Push = FMath::SmoothStep(.54, .86, Insert);
        const double Lift = FMath::Max(FMath::SmoothStep(.44, .54, Shot) - FMath::SmoothStep(.62, .72, Shot),
            FMath::SmoothStep(.48, .62, Insert) - FMath::SmoothStep(.90, 1., Insert));
        Pivot(Carrier, {-12.19, 0, 1.28}, 17 * Lift);
        const double Pull = 1. - FMath::SmoothStep(.05, .17, Shot);
        Pivot(ShotgunTrigger, {-16.12, 0, .09}, -12 * Pull);
        // From below the view to the loading port, then forward into the tube. The rim is
        // 2 mm wider than the bore, so the shell narrows on the way in.
        Shell->SetHiddenInGame(Insert < .1 || Insert > .9);
        const FTransform Gun = Shotgun->GetRelativeTransform();
        // The hand and its shell wait where the port will be, while the gun still rolls.
        const FTransform Rolled(FRotator(RolledAngles.X, RolledAngles.Y, RolledAngles.Z), RolledHold);
        const FVector Low(-11, 16, -1), Port(-11, 0, -1.2), Tube(14, 0, 2.475);
        Shell->SetRelativeTransform(FTransform(FRotator(30 - 16 * Rise - 14 * Push, 0, 0),
            FMath::Lerp(Low, Port, Rise) + Push * Tube, FVector(1. - .1 * Push)) * Rolled.GetRelativeTransform(Gun));
        // The spent hull leaves by the port on the right and drops out of view.
        const double Air = Shot - .40;
        Hull->SetHiddenInGame(Air < 0 || Air > .6);
        Hull->SetRelativeLocationAndRotation(FVector(-9 - 30 * Air, 190 * Air, 3.9 + 110 * Air - 490 * Air * Air),
            FRotator(-500 * Air, -700 * Air, 0));

        FHandPose Right = RightHand->Grip(Zomb::ShotgunRGrip, Gun,
            FMath::Lerp(FMath::Lerp(FVector(-14, 26, -18), FVector(-8, 18, -18), AimAlpha), FVector(0, 32, -40), Tilt));
        Right.Bend[Zomb::TriggerJoint] += 10 * Pull;
        RightHand->Hold(Right);
        // The left hand brings each shell up to the port, starts it into the tube and goes back for the next.
        const double Start = FMath::Min(Push, .3);
        const double Away = FMath::SmoothStep(.66, 1., Insert);
        const FTransform Held(FRotator(FMath::Lerp(30 - 16 * Rise - 14 * Start, 30., Away), 0, 0),
            FMath::Lerp(FMath::Lerp(Low, Port, Rise) + Start * Tube, Low, Away));
        LeftHand->Hold(UZombHand::Blend(
            LeftHand->Grip(Zomb::PumpLGrip, Pump->GetRelativeTransform() * Gun,
                FMath::Lerp(FVector(13, -14, -24), FVector(20, -22, -20), AimAlpha)),
            LeftHand->Grip(Zomb::ShellLGrip, Held * Rolled, FVector(0, -18, -30)),
            FMath::SmoothStep(0., .6, double(LoadAlpha))));
    }
    else
        LoadAlpha = 0;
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
        Axe->SetRelativeLocationAndRotation(Grip, Pose);
        // The wrists straighten as the arms reach out.
        const FTransform Tool(Pose, Grip);
        const FVector RightElbow = FMath::Lerp(FVector(20, 30, -46), FVector(35, 18, -14), Strike);
        const FVector LeftElbow = FMath::Lerp(FVector(16, 6, -56), FVector(20, -8, -16), Strike);
        RightHand->Hold(UZombHand::Blend(RightHand->Grip(Zomb::AxeRGrip, Tool, RightElbow),
            RightHand->Grip(Zomb::AxeRStrikeGrip, Tool, RightElbow), Strike));
        LeftHand->Hold(UZombHand::Blend(LeftHand->Grip(Zomb::AxeLGrip, Tool, LeftElbow),
            LeftHand->Grip(Zomb::AxeLStrikeGrip, Tool, LeftElbow), Strike));
    }
}
