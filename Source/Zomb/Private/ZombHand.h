#pragma once

#include "Components/PoseableMeshComponent.h"
#include "CoreMinimal.h"
#include "HandGrips.h"
#include "ZombHand.generated.h"

// One hand in the space of the eye.
struct FHandPose
{
    FTransform Wrist;
    FVector Elbow;
    double Bend[21];
};

// A forearm that reaches from an elbow to whatever the hand holds.
UCLASS()
class UZombHand final : public UPoseableMeshComponent
{
    GENERATED_BODY()

public:
    UZombHand();
    void Mirror() { bLeft = true; }
    // Holder is the held object in the space of the eye.
    FHandPose Grip(const Zomb::FHandGrip& Grip, const FTransform& Holder, FVector Elbow) const;
    static FHandPose Blend(const FHandPose& From, const FHandPose& To, double Alpha);
    void Hold(const FHandPose& Pose);

private:
    void Learn();

    bool bLeft = false;
    TArray<FTransform> Rest; // Component space, as scanned.
    TArray<int32> TurnOf; // Which turn moves each bone, or none.
    int32 Joints[5][3];
};
