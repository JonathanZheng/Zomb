#pragma once

#include "CathedralLayout.h"
#include "Encounter.h"

#include <cstddef>
#include <functional>

namespace Zomb
{
// Ignore small stair lips below the character's 40 cm step budget.
inline constexpr double ProbeLift = 106;
inline constexpr double ProbeRadius = 33;
inline constexpr double ProbeHalfHeight = 71;

// Depth is positive inside the nave. Each entrance has two independent queues.
// The first member attacks until the boards fall, then heads through the grille.
Point ApproachPoint(Entrance Door, int Lane, double Depth);
Point QueueSlot(int Lane, int Ahead, Entrance Door = Entrance::West);
bool Entered(Point Feet, Entrance Door);
bool OccupiesDoor(Point Feet, Entrance Door = Entrance::West);
bool InRepairRange(Point Feet, Entrance Door = Entrance::West);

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
