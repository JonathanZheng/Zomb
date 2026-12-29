#include "ZombHand.h"

#include "AnimationRuntime.h"
#include "Engine/SkinnedAsset.h"
#include "ReferenceSkeleton.h"

namespace
{
FTransform Flip(const FTransform& Item)
{
    const FQuat Turn = Item.GetRotation();
    const FVector At = Item.GetLocation();
    return FTransform(FQuat(-Turn.X, Turn.Y, -Turn.Z, Turn.W), FVector(At.X, -At.Y, At.Z));
}

FTransform Hinge(FVector Joint, const FQuat& Turn)
{
    return FTransform(Turn, Joint - Turn.RotateVector(Joint));
}

constexpr const TCHAR* Fingers[] = {TEXT("thumb"), TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("little")};
// Each finger joint has a turn and a half turn, then come these three.
enum { Forearm = 30, UpperArm, HalfHand, TurnCount };
}

UZombHand::UZombHand()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    // There is no body to cast a matching shadow.
    SetCastShadow(false);
    // The mesh sits at the eye while its bones reach out to the weapon.
    SetBoundsScale(4.f);
}

FHandPose UZombHand::Grip(const Zomb::FHandGrip& Grip, const FTransform& Holder, FVector Elbow) const
{
    FHandPose Pose;
    Pose.Wrist = FTransform(Grip.Turn, Grip.At) * (bLeft ? Flip(Holder) : Holder);
    Pose.Elbow = bLeft ? FVector(Elbow.X, -Elbow.Y, Elbow.Z) : Elbow;
    FMemory::Memcpy(Pose.Bend, Grip.Bend, sizeof(Pose.Bend));
    return Pose;
}

FHandPose UZombHand::Blend(const FHandPose& From, const FHandPose& To, double Alpha)
{
    FHandPose Pose;
    Pose.Wrist.Blend(From.Wrist, To.Wrist, Alpha);
    Pose.Elbow = FMath::Lerp(From.Elbow, To.Elbow, Alpha);
    for (int32 I = 0; I < UE_ARRAY_COUNT(Pose.Bend); ++I)
        Pose.Bend[I] = FMath::Lerp(From.Bend[I], To.Bend[I], Alpha);
    return Pose;
}

void UZombHand::Learn()
{
    const FReferenceSkeleton& Bones = GetSkinnedAsset()->GetRefSkeleton();
    FAnimationRuntime::FillUpComponentSpaceTransforms(Bones, Bones.GetRefBonePose(), Rest);
    TurnOf.Init(INDEX_NONE, Rest.Num());
    for (int32 Finger = 0; Finger < 5; ++Finger)
        for (int32 I = 0; I < 3; ++I)
        {
            const FString Name = FString::Printf(TEXT("%s%d"), Fingers[Finger], I + 1);
            Joints[Finger][I] = Bones.FindBoneIndex(FName(Name));
            TurnOf[Joints[Finger][I]] = Finger * 6 + I * 2;
            TurnOf[Bones.FindBoneIndex(FName(Name + TEXT("h")))] = Finger * 6 + I * 2 + 1;
        }
    TurnOf[Bones.FindBoneIndex(TEXT("forearm"))] = Forearm;
    TurnOf[Bones.FindBoneIndex(TEXT("upperarm"))] = UpperArm;
    TurnOf[Bones.FindBoneIndex(TEXT("handh"))] = HalfHand;
}

void UZombHand::Hold(const FHandPose& Pose)
{
    if (!GetSkinnedAsset() || BoneSpaceTransforms.IsEmpty())
        return;
    if (Rest.IsEmpty())
        Learn();

    // Turns of each bone away from the scan, worked out as a right hand.
    FTransform Turns[TurnCount];
    int32 Next = 0;
    for (int32 Finger = 0; Finger < 5; ++Finger)
    {
        const double* Bend = Pose.Bend + Next;
        Next += Finger ? 4 : 5;
        FTransform Parent;
        for (int32 I = 0; I < 3; ++I)
        {
            FVector Joint = Rest[Joints[Finger][I]].GetLocation();
            if (bLeft)
                Joint.Y *= -1;
            FQuat Turn(Zomb::HandFlex[Finger][I], FMath::DegreesToRadians(Bend[I ? I + 1 : 0]));
            if (!I)
            {
                Turn = FQuat(Zomb::HandSpread[Finger], FMath::DegreesToRadians(Bend[1])) * Turn;
                if (!Finger)
                    Turn *= FQuat(Zomb::ThumbAxis, FMath::DegreesToRadians(Bend[4]));
            }
            // The half turned bone keeps the bent joint from collapsing.
            Turns[Finger * 6 + I * 2 + 1] = Hinge(Joint, FQuat::Slerp(FQuat::Identity, Turn, .5)) * Parent;
            Parent = Hinge(Joint, Turn) * Parent;
            Turns[Finger * 6 + I * 2] = Parent;
        }
    }
    const FQuat Arm = FQuat::FindBetweenVectors(Zomb::HandElbow, Pose.Wrist.InverseTransformPosition(Pose.Elbow));
    Turns[Forearm] = FTransform(Arm);
    // The upper arm runs on to the shoulder, so a long reach never shows an open sleeve.
    const FVector Shoulder = Arm.UnrotateVector(Pose.Wrist.InverseTransformPosition(FVector(-4, 19, -24)));
    Turns[UpperArm] = Hinge(Zomb::HandElbow,
        FQuat::FindBetweenVectors(Zomb::HandElbow, Shoulder - Zomb::HandElbow)) * FTransform(Arm);
    Turns[HalfHand] = FTransform(FQuat::Slerp(FQuat::Identity, Arm, .5));

    const FReferenceSkeleton& Bones = GetSkinnedAsset()->GetRefSkeleton();
    TArray<FTransform, TInlineAllocator<48>> Posed;
    Posed.SetNum(Rest.Num());
    for (int32 I = 0; I < Rest.Num(); ++I)
    {
        const FTransform Move = (TurnOf[I] < 0 ? FTransform::Identity : Turns[TurnOf[I]]) * Pose.Wrist;
        Posed[I] = Rest[I] * (bLeft ? Flip(Move) : Move);
        const int32 Parent = Bones.GetParentIndex(I);
        BoneSpaceTransforms[I] = Parent < 0 ? Posed[I] : Posed[I].GetRelativeTransform(Posed[Parent]);
    }
    RefreshBoneTransforms();
}
