#pragma once

#include "CathedralLayout.h"

#include <cstddef>
#include <cstdint>
#include <functional>

namespace Zomb
{
// Ignore small stair lips below the character's 40 cm step budget.
inline constexpr double ProbeLift = 106;
inline constexpr double ProbeRadius = 33;
inline constexpr double ProbeHalfHeight = 71;

// The two exterior lanes have separate queues. Only the first member of each
// lane may attack. The interior graph has no edge back through the grille.
Point QueueSlot(int WalkerId, int Ahead);
bool OccupiesDoor(Point Feet);
bool InRepairRange(Point Feet);

enum class Target { None, Board, Player };

class Windup
{
public:
    static constexpr std::int64_t DurationUs = 500'000;

    // Keep the same target in reach continuously. Losing it or being staggered
    // cancels the pending hit. A successful tell delivers exactly one impact.
    Target Update(std::int64_t NowUs, Target InReach);
    bool Raised() const { return Pending != Target::None; }

private:
    Target Pending = Target::None;
    std::int64_t DueUs = 0;
};

// Fixed greybox walkways, with a fresh capsule sweep at either end. Never
// assume the nearest node is on the same side of a stair wall as the actor.
class Routes
{
public:
    using ClearPath = std::function<bool(Point, Point)>;

    explicit Routes(const CathedralLayout& Layout);
    Point Next(Point From, Point Goal, const ClearPath& Clear) const;

private:
    const CathedralLayout& Layout;
    std::vector<std::vector<double>> Cost;

    std::vector<std::size_t> Connections(Point Feet, const ClearPath& Clear) const;
};
}
