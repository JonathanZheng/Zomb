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

Point Threshold(Entrance Door)
{
    return Door == Entrance::West ? Cathedral().WestDoor : Cathedral().SideGate;
}

Point DoorLocal(Point Feet, Entrance Door)
{
    const Point Base = Threshold(Door);
    return {Door == Entrance::West ? Feet.X - Base.X : Base.X - Feet.X, Feet.Y - Base.Y, Feet.Z - Base.Z};
}
}

Point ApproachPoint(Entrance Door, int Lane, double Depth)
{
    const Point Base = Threshold(Door);
    return {Base.X + (Door == Entrance::West ? Depth : -Depth), Base.Y + (Lane == 0 ? -62 : 62), Base.Z};
}

Point QueueSlot(int Lane, int Ahead, Entrance Door)
{
    return ApproachPoint(Door, Lane, -62.0 - 112.0 * Ahead);
}

int QueueAhead(const EncounterState& State, const QueuePositions& Outside, std::size_t Id)
{
    const auto& Enemy = State.Walkers[Id];
    if (!Outside[Id])
        return 0;
    const double Depth = DoorLocal(*Outside[Id], Enemy.Door).X;
    int Ahead = 0;
    for (std::size_t I = 0; I < Outside.size(); ++I)
    {
        const auto& Other = State.Walkers[I];
        if (!Outside[I] || Other.Door != Enemy.Door || Other.Lane != Enemy.Lane)
            continue;
        const double OtherDepth = DoorLocal(*Outside[I], Enemy.Door).X;
        if (OtherDepth > Depth || (OtherDepth == Depth && I < Id))
            ++Ahead;
    }
    return Ahead;
}

bool InStrikeArc(EnemyKind Kind, Point From, Point Forward, Point Player)
{
    const double Reach = Kind == EnemyKind::Brute ? 130 : 96;
    if (PathLength(From, Player) > Reach)
        return false;
    const double X = Player.X - From.X, Y = Player.Y - From.Y;
    // A 90 degree slam and a narrower 60 degree dash.
    const double Cosine = Kind == EnemyKind::Brute ? 0.707107 : 0.866025;
    return X * Forward.X + Y * Forward.Y >= Cosine * std::hypot(X, Y);
}

bool Entered(Point Feet, Entrance Door)
{
    return DoorLocal(Feet, Door).X >= 45;
}

bool OccupiesDoor(Point Feet, Entrance Door)
{
    const Point P = DoorLocal(Feet, Door);
    return std::abs(P.X) <= 115 && std::abs(P.Y) <= 184 && std::abs(P.Z) < 300;
}

bool InRepairRange(Point Feet, Entrance Door)
{
    const Point P = DoorLocal(Feet, Door);
    return P.X >= 0 && P.X <= 200 && std::abs(P.Y) <= 155 && std::abs(P.Z) < 45;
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
