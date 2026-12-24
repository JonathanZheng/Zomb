#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Zomb
{
// Opt-in wall-clock intervals between game ticks. A profiler trace is still
// needed to distinguish game-thread and GPU work, or certify presentation.
class DrillProfile
{
public:
    void Discontinuity() { LastTime = -1; }
    void Tick(double WallSeconds, int Enemies)
    {
        if (LastTime >= 0 && WallSeconds > LastTime)
            Intervals.push_back((WallSeconds - LastTime) * 1000);
        LastTime = WallSeconds;
        MostEnemies = (std::max)(MostEnemies, Enemies);
    }
    void ObserveMemory(std::uint64_t Bytes)
    {
        LargestSample = (std::max)(LargestSample, Bytes);
    }
    void Finish() { std::sort(Intervals.begin(), Intervals.end()); }
    std::size_t Samples() const { return Intervals.size(); }
    int PeakEnemies() const { return MostEnemies; }
    std::uint64_t MaxResidentBytes() const { return LargestSample; }

    // Nearest rank after Finish. An empty run has no percentiles.
    double Percentile(std::size_t Percent) const
    {
        if (Intervals.empty() || Percent > 100 || Percent == 0)
            return -1;
        return Intervals[(Percent * Intervals.size() + 99) / 100 - 1];
    }

private:
    double LastTime = -1;
    std::vector<double> Intervals;
    std::uint64_t LargestSample = 0;
    int MostEnemies = 0;
};
}
