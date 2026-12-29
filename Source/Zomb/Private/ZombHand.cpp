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

void UZombHand::Hold(const FHandPose& Pose)
{
    if (!GetSkinnedAsset() || BoneSpaceTransforms.IsEmpty())
        return;

    // Turns of each bone away from the scan, worked out as a right hand.
    TMap<FName, FTransform> Turns;
    const FReferenceSkeleton& Bones = GetSkinnedAsset()->GetRefSkeleton();
    TArray<FTransform> Rest;
    FAnimationRuntime::FillUpComponentSpaceTransforms(Bones, Bones.GetRefBonePose(), Rest);
    static const TCHAR* Fingers[] = {TEXT("thumb"), TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("little")};
    int32 Next = 0;
    for (int32 Finger = 0; Finger < 5; ++Finger)
    {
        const double* Bend = Pose.Bend + Next;
        Next += Finger ? 4 : 5;
        FTransform Parent;
        for (int32 I = 0; I < 3; ++I)
        {
            const FName Name(FString::Printf(TEXT("%s%d"), Fingers[Finger], I + 1));
            FVector Joint = Rest[Bones.FindBoneIndex(Name)].GetLocation();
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
            Turns.Add(FName(Name.ToString() + TEXT("h")),
                Hinge(Joint, FQuat::Slerp(FQuat::Identity, Turn, .5)) * Parent);
            Parent = Hinge(Joint, Turn) * Parent;
            Turns.Add(Name, Parent);
        }
    }
    const FQuat Arm = FQuat::FindBetweenVectors(Zomb::HandElbow, Pose.Wrist.InverseTransformPosition(Pose.Elbow));
    Turns.Add(TEXT("forearm"), FTransform(Arm));
    // The upper arm runs on to the shoulder, so a long reach never shows an open sleeve.
    const FVector Shoulder = Arm.UnrotateVector(Pose.Wrist.InverseTransformPosition(FVector(-4, 19, -24)));
    Turns.Add(TEXT("upperarm"), Hinge(Zomb::HandElbow,
        FQuat::FindBetweenVectors(Zomb::HandElbow, Shoulder - Zomb::HandElbow)) * FTransform(Arm));
    Turns.Add(TEXT("handh"), FTransform(FQuat::Slerp(FQuat::Identity, Arm, .5)));

    TArray<FTransform> Posed;
    Posed.SetNum(Rest.Num());
    for (int32 I = 0; I < Rest.Num(); ++I)
    {
        const FTransform* Turn = Turns.Find(Bones.GetBoneName(I));
        const FTransform Move = (Turn ? *Turn : FTransform::Identity) * Pose.Wrist;
        Posed[I] = Rest[I] * (bLeft ? Flip(Move) : Move);
        const int32 Parent = Bones.GetParentIndex(I);
        BoneSpaceTransforms[I] = Parent < 0 ? Posed[I] : Posed[I].GetRelativeTransform(Posed[Parent]);
    }
    RefreshBoneTransforms();
}
