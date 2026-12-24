#pragma once

#include <cmath>
#include <cstdint>

namespace Zomb
{
// Preserve sub-microsecond fractions. A float 1/60 step would otherwise put
// frame 6720 at 112.000006 s and falsely fail a three-second repair. Respect
// world dilation or clamping whenever it differs from the app's frame delta.
class DrillClock
{
public:
    std::int64_t Tick(float WorldSeconds, double AppSeconds)
    {
        const double Seconds = static_cast<float>(AppSeconds) == WorldSeconds ? AppSeconds : WorldSeconds;
        const auto Before = std::llround(Microseconds);
        Microseconds += Seconds * 1'000'000.0;
        return std::llround(Microseconds) - Before;
    }

private:
    double Microseconds = 0;
};
}
