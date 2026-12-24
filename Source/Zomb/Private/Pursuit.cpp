#include "Pursuit.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace Zomb
{
namespace
{
double PathLength(Point A, Point B)
{
    return std::hypot(A.X - B.X, A.Y - B.Y, A.Z - B.Z);
}
}

Point QueueSlot(int WalkerId, int Ahead)
{
    return {-62.0 - 112.0 * Ahead, (WalkerId % 2 == 0) ? -62.0 : 62.0, 0.0};
}

bool OccupiesDoor(Point Feet)
{
    return std::abs(Feet.X) <= 115 && std::abs(Feet.Y) <= 184 && std::abs(Feet.Z) < 300;
}

bool InRepairRange(Point Feet)
{
    return Feet.X >= 0 && Feet.X <= 200 && std::abs(Feet.Y) <= 155 && std::abs(Feet.Z) < 45;
}

Target Windup::Update(std::int64_t NowUs, Target InReach)
{
    if (Pending != InReach)
    {
        Pending = InReach;
        DueUs = NowUs + DurationUs;
    }
    if (Pending == Target::None || NowUs < DueUs)
        return Target::None;

    Pending = Target::None;
    return InReach;
}

Routes::Routes(const CathedralLayout& InLayout)
    : Layout(InLayout), Cost(Layout.Nodes.size(), std::vector<double>(
          Layout.Nodes.size(), std::numeric_limits<double>::infinity()))
{
    for (const Edge& Link : Layout.Edges)
    {
        const auto A = static_cast<std::size_t>(Link.From);
        const auto B = static_cast<std::size_t>(Link.To);
        Cost[A][B] = Cost[B][A] = PathLength(Layout.Nodes[A], Layout.Nodes[B]);
    }

    // The static graph is small. Compute once, then replan only the two
    // moving endpoints as the player changes floors or turns a corner.
    for (std::size_t K = 0; K < Cost.size(); ++K)
    {
        Cost[K][K] = 0;
        for (auto& Row : Cost)
            for (std::size_t J = 0; J < Row.size(); ++J)
                Row[J] = (std::min)(Row[J], Row[K] + Cost[K][J]);
    }
}

std::vector<std::size_t> Routes::Connections(Point Feet, const ClearPath& Clear) const
{
    std::vector<std::size_t> Candidates(Layout.Nodes.size());
    std::iota(Candidates.begin(), Candidates.end(), std::size_t{0});
    std::sort(Candidates.begin(), Candidates.end(), [&](auto A, auto B)
    {
        return PathLength(Feet, Layout.Nodes[A]) < PathLength(Feet, Layout.Nodes[B]);
    });

    std::vector<std::size_t> Nearby;
    for (auto Index : Candidates)
    {
        if (Clear(Feet, Layout.Nodes[Index]))
            Nearby.push_back(Index);
        if (Nearby.size() == 5)
            break;
    }
    return Nearby;
}

Point Routes::Next(Point From, Point Goal, const ClearPath& Clear) const
{
    if (Clear(From, Goal))
        return Goal;

    const auto Ends = Connections(Goal, Clear);
    struct Choice
    {
        Point Node;
        double CostToGoal;
        double Total;
    };
    std::vector<Choice> Choices;
    Choices.reserve(Layout.Nodes.size());
    for (std::size_t I = 0; I < Layout.Nodes.size(); ++I)
    {
        const double Distance = PathLength(From, Layout.Nodes[I]);
        if (Distance < 25)
            continue;
        double Tail = std::numeric_limits<double>::infinity();
        for (auto J : Ends)
            Tail = (std::min)(Tail, Cost[I][J] + PathLength(Layout.Nodes[J], Goal));
        if (std::isfinite(Tail))
            Choices.push_back({Layout.Nodes[I], Tail, Distance + Tail});
    }
    // A long straight segment may have many closer nodes behind us. Rank
    // every start by total distance, preferring progress when costs tie.
    std::sort(Choices.begin(), Choices.end(), [](const Choice& A, const Choice& B)
    {
        return A.Total == B.Total ? A.CostToGoal < B.CostToGoal : A.Total < B.Total;
    });
    for (const auto& Choice : Choices)
        if (Clear(From, Choice.Node))
            return Choice.Node;
    return From;
}
}
