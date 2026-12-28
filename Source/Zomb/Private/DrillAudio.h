#pragma once

#include "CoreMinimal.h"

namespace Zomb
{
enum class Cue
{
    Approach, Lunge, Hurt, Death, Brute, StepA, StepB, StepC, Wood, Crack,
    Shot, Reload, Click, Swing, Impact, Bell, PowerTrip, PowerHum, Scrape, Count
};

struct Footfalls
{
    FVector Previous = FVector::ZeroVector;
    double Distance = 0;
    int32 Step = 0;
    bool bTracking = false;

    bool Moved(FVector Feet, bool bGrounded, double Stride);
};
}
