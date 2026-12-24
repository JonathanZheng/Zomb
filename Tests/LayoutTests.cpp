#include "CathedralLayout.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <numbers>
#include <string_view>
#include <vector>

namespace
{
using namespace Zomb;
constexpr double Radius = 34;
constexpr double HalfHeight = 88;
constexpr double MaxStep = 40;
constexpr double Eye = HalfHeight + 72;
constexpr double Epsilon = 1e-6;

void Expect(bool Passed, const char* Message, Point At = {})
{
    if (!Passed)
    {
        std::fprintf(stderr, "Layout failure at (%.1f, %.1f, %.1f): %s\n", At.X, At.Y, At.Z, Message);
        std::exit(EXIT_FAILURE);
    }
}

Point Above(Point P, double Height)
{
    return {P.X, P.Y, P.Z + Height};
}

double Separation(Point A, Point B)
{
    return std::hypot(B.X - A.X, B.Y - A.Y, B.Z - A.Z);
}

bool Finite(Point P)
{
    return std::isfinite(P.X) && std::isfinite(P.Y) && std::isfinite(P.Z);
}

// Probe the exported boxes independently of the layout builder. Transform
// rays and capsules into local coordinates using Unreal's positive pitch.
struct Hull
{
    const Block& Part;
    Point Half;
    double CY, SY, CP, SP;

    explicit Hull(const Block& B) : Part(B), Half{B.Size.X / 2, B.Size.Y / 2, B.Size.Z / 2}
    {
        constexpr double Radians = std::numbers::pi / 180;
        CY = std::cos(B.Yaw * Radians);
        SY = std::sin(B.Yaw * Radians);
        CP = std::cos(B.Pitch * Radians);
        SP = std::sin(B.Pitch * Radians);
        Expect(Finite(B.Center) && Finite(B.Size) && Half.X > 0 && Half.Y > 0 && Half.Z > 0,
               "invalid block dimensions", B.Center);
        Expect(std::isfinite(B.Yaw) && std::isfinite(B.Pitch) && B.Roll == 0,
               "unexpected rotation in geometry probe", B.Center);
    }

    Point Local(Point World) const
    {
        const double X = World.X - Part.Center.X;
        const double Y = World.Y - Part.Center.Y;
        const double Z = World.Z - Part.Center.Z;
        const double Forward = CY * X + SY * Y;
        return {Forward * CP + SP * Z, CY * Y - SY * X, CP * Z - SP * Forward};
    }

    bool Intersects(Point Start, Point End) const
    {
        double First = 0, Last = 1;
        const auto Slab = [&](double A, double B, double Extent)
        {
            if (std::abs(B - A) < Epsilon)
                return std::abs(A) <= Extent;
            double Enter = (-Extent - A) / (B - A);
            double Exit = (Extent - A) / (B - A);
            if (Enter > Exit)
                std::swap(Enter, Exit);
            First = std::max(First, Enter);
            Last = std::min(Last, Exit);
            return First <= Last;
        };
        const Point A = Local(Start), B = Local(End);
        return Slab(A.X, B.X, Half.X) && Slab(A.Y, B.Y, Half.Y) && Slab(A.Z, B.Z, Half.Z);
    }

    bool FloorAt(Point Feet) const
    {
        const Point P = Local(Feet);
        return std::abs(P.X) <= Half.X + Epsilon && std::abs(P.Y) <= Half.Y + Epsilon &&
               std::abs(P.Z - Half.Z) <= Epsilon;
    }

    bool BlocksCapsule(Point Feet) const
    {
        // The foot sphere tangent to a 250:504 incline sits at most 4 cm
        // higher than the floor directly under its axis. Include that lift
        // when probing headroom, also across the two slope transitions.
        const Point P = Local(Above(Feet, HalfHeight + 4));
        constexpr double Spine = HalfHeight - Radius;
        // The local bounds of the capsule spine are exact for level boxes
        // and conservative for pitched slabs. Tangential contact is legal.
        const double X = std::max(0.0, std::abs(P.X) - Half.X - Spine * std::abs(SP));
        const double Y = std::max(0.0, std::abs(P.Y) - Half.Y);
        const double Z = std::max(0.0, std::abs(P.Z) - Half.Z - Spine * std::abs(CP));
        return X * X + Y * Y + Z * Z < Radius * Radius - Epsilon;
    }

    bool Overlaps(Point Center, Point Size) const
    {
        // Test both sets of face normals. This is exact for our solids (no
        // yaw), conservative for decorative ribs with both pitch and yaw.
        const double Along = Half.X * std::abs(CP) + Half.Z * std::abs(SP);
        if (std::abs(Center.X - Part.Center.X) + Epsilon >= Size.X / 2 + Along * std::abs(CY) + Half.Y * std::abs(SY) ||
            std::abs(Center.Y - Part.Center.Y) + Epsilon >= Size.Y / 2 + Along * std::abs(SY) + Half.Y * std::abs(CY) ||
            std::abs(Center.Z - Part.Center.Z) + Epsilon >= Size.Z / 2 + Half.X * std::abs(SP) + Half.Z * std::abs(CP))
            return false;
        const Point P = Local(Center);
        const double Breadth = std::abs(CY) * Size.X + std::abs(SY) * Size.Y;
        return std::abs(P.X) + Epsilon < Half.X + (std::abs(CP) * Breadth + std::abs(SP) * Size.Z) / 2 &&
               std::abs(P.Y) + Epsilon < Half.Y + (std::abs(SY) * Size.X + std::abs(CY) * Size.Y) / 2 &&
               std::abs(P.Z) + Epsilon < Half.Z + (std::abs(SP) * Breadth + std::abs(CP) * Size.Z) / 2;
    }
};

struct Probes
{
    const CathedralLayout& Plan = Cathedral();
    std::vector<Hull> Shapes;

    Probes()
    {
        for (const Block& B : Plan.Blocks)
            Shapes.emplace_back(B);
    }

    bool Occupied(Point Center, Point Size = {}, bool IncludeTrim = false) const
    {
        for (const Hull& H : Shapes)
            if ((IncludeTrim || H.Part.Solid) && H.Overlaps(Center, Size))
                return true;
        return false;
    }

    bool Visible(Point From, Point To) const
    {
        for (const Hull& H : Shapes)
            if (H.Intersects(From, To))
                return false;
        return true;
    }

    void Stand(Point Feet) const
    {
        bool Supported = false;
        for (const Hull& H : Shapes)
        {
            if (!H.Part.Solid)
                continue;
            if (H.Part.Kind == Surface::Floor || H.Part.Kind == Surface::Step)
                Supported |= H.FloorAt(Feet);
            Expect(!H.BlocksCapsule(Feet), "capsule intersects solid geometry", Feet);
        }
        Expect(Supported, "foot path leaves the walking surface", Feet);
    }

    void Walk(Point A, Point B) const
    {
        const double Distance = Separation(A, B);
        Expect(Distance > Epsilon && std::abs(B.Z - A.Z) <= std::hypot(B.X - A.X, B.Y - A.Y) * 0.55,
               "degenerate or unwalkable edge", A);
        const int Count = static_cast<int>(std::ceil(Distance / 6));
        for (int I = 0; I <= Count; ++I)
        {
            const double T = static_cast<double>(I) / Count;
            Stand({std::lerp(A.X, B.X, T), std::lerp(A.Y, B.Y, T), std::lerp(A.Z, B.Z, T)});
        }
    }
};

void CheckThresholds(const Probes& P)
{
    const auto& L = P.Plan;
    Expect(Separation(L.WestDoor, {}) == 0 && Separation(L.SideGate, {2400, 0, 0}) == 0,
           "24 m nave or threshold positions changed");
    Expect(L.PlayerStart.X >= 150 && L.PlayerStart.X <= 250 && L.PlayerStart.Y == 0 &&
           L.PlayerStart.Z == 0, "incorrect west spawn", L.PlayerStart);
    P.Stand(L.PlayerStart);
    for (double Inward : {1.0, -1.0})
    {
        const double X = Inward > 0 ? 0 : 2400;
        Expect(!P.Occupied({X - Inward * 400, 0, 150}, {800, 300, 300}, true),
               "threshold or approach blocked");
        Expect(P.Occupied({X - Inward * 16, 0, 301}), "missing 300 cm lintel");
        Expect(P.Occupied({X - Inward * 905, 0, 80}), "open back of enemy approach");
        for (double Side : {-1.0, 1.0})
        {
            Expect(P.Occupied({X - Inward * 16, Side * 151, 150}), "missing door jamb");
            for (int D = 20; D <= 880; D += 20)
                Expect(P.Occupied({X - Inward * D, Side * 200, 80}), "unfenced approach");
        }
        for (double Y : {-116.0, 0.0, 116.0})
        {
            const Point Outside{X - Inward * 800, Y, 0}, Inside{X + Inward * 200, Y, 0};
            P.Walk(Outside, Inside);
            P.Walk(Inside, Outside);
        }
    }
}

void CheckContainment(const Probes& P)
{
    // Sample much more closely than a capsule diameter. At every cut the
    // solid curb must continue above step height, including at the end walls.
    for (double X = 5; X < 2400; X += 10)
    {
        Expect(P.Occupied({X, 490, 500 + MaxStep + 1}) && P.Occupied({X, 494, 588}),
               "break in gallery parapet", {X, 490, 500});
        Expect(P.Occupied({X, -490, 100}) && P.Occupied({X, 970, 100}) && P.Occupied({X, 970, 600}),
               "opening in outer wall", {X, 0, 0});
    }
    for (double X : {-16.0, 2416.0})
    {
        for (double Y = -475; Y < 960; Y += 10)
        {
            if (std::abs(Y) > 150 && (Y < 260 || Y > 500))
                Expect(P.Occupied({X, Y, 100}), "ungated exterior exit", {X, Y, 100});
            if (Y < 540 || Y > 780)
                Expect(P.Occupied({X, Y, 600}), "opening in gallery return", {X, Y, 600});
        }
    }
}

void CheckStairways(const Probes& P)
{
    int Ramps = 0, Treads = 0;
    for (const Block& B : P.Plan.Blocks)
    {
        if (B.Kind != Surface::Step)
            continue;
        if (B.Solid)
        {
            ++Ramps;
            Expect(B.Size.Y >= 240 && std::abs(B.Pitch) < 30 && B.Yaw == 0, "unsafe grade", B.Center);
        }
        else
        {
            ++Treads;
            Expect(B.Size.Z >= 16 && B.Size.Z <= 20 && B.Size.X >= 30 && B.Size.Z < MaxStep,
                   "invalid tread dimensions", B.Center);
        }
    }
    Expect(Ramps == 4 && Treads == 56, "expected two switchbacks with 14 treads per flight");
    for (double End : {0.0, 2400.0})
    {
        const double Out = End == 0 ? -1.0 : 1.0;
        const double Bend = End + Out * 504;
        Expect(!P.Occupied({End + Out * 644, 520, 370}, {280, 520, 240}),
               "obstructed switchback landing");
        for (double Y = 265; Y < 780; Y += 10)
            Expect(P.Occupied({End + Out * 800, Y, 360}), "open stair return");
        for (double D = 5; D < 784; D += 10)
        {
            const double X = End + Out * D;
            Expect(P.Occupied({X, 250, 300}) && P.Occupied({X, 790, 600}) &&
                   (D > 504 || P.Occupied({X, 520, 365})), "missing stair enclosure", {X, 520, 365});
        }
        for (int I = 0; I <= 84; ++I)
        {
            const double X = End + Out * I * 6;
            const double Rise = 250.0 * I / 84;
            for (Point Feet : {Point{X, 380, Rise}, Point{X, 660, 500 - Rise}})
                Expect(!P.Occupied(Above(Feet, 120), {0, 240, 240}), "stair clearance under 240 cm", Feet);
        }
        // Walk two opposed tracks with the capsules tangent to the side walls.
        for (double Offset : {Radius - 120, 120 - Radius})
        {
            const double Far = End + Out * (644 + Offset);
            const double Low = 380 - Offset, High = 660 + Offset;
            const Point Track[] = {{End - Out * 200, Low, 0}, {End, Low, 0}, {Bend, Low, 250},
                                   {Far, Low, 250}, {Far, High, 250}, {Bend, High, 250},
                                   {End, High, 500}, {End - Out * 200, High, 500}};
            for (std::size_t I = 1; I < std::size(Track); ++I)
            {
                P.Walk(Track[I - 1], Track[I]);
                P.Walk(Track[I], Track[I - 1]);
            }
        }
    }
}

struct Network
{
    const std::vector<Point>& Nodes;
    std::vector<std::vector<std::size_t>> Links;

    explicit Network(const Probes& P) : Nodes(P.Plan.Nodes), Links(Nodes.size())
    {
        Expect(!Nodes.empty(), "missing pursuit graph");
        for (Point Feet : Nodes)
        {
            Expect(Finite(Feet) && Feet.Z >= 0 && Feet.Z <= 500, "invalid foot position", Feet);
            Expect(Feet.Y > 150 || (Feet.X > 0 && Feet.X < 2400), "exterior pursuit node", Feet);
        }
        for (const Edge Link : P.Plan.Edges)
        {
            const auto A = static_cast<std::size_t>(Link.From), B = static_cast<std::size_t>(Link.To);
            Expect(A < Nodes.size() && B < Nodes.size() && A != B, "invalid node index");
            Expect(std::find(Links[A].begin(), Links[A].end(), B) == Links[A].end(), "duplicate edge");
            Links[A].push_back(B);
            Links[B].push_back(A);
            P.Walk(Nodes[A], Nodes[B]);
            P.Walk(Nodes[B], Nodes[A]);
        }
    }

    std::size_t Near(Point Feet, double Limit = Epsilon) const
    {
        const auto It = std::min_element(Nodes.begin(), Nodes.end(), [&](Point A, Point B)
        {
            return Separation(A, Feet) < Separation(B, Feet);
        });
        Expect(Separation(*It, Feet) <= Limit, "missing route node", Feet);
        return static_cast<std::size_t>(It - Nodes.begin());
    }

    template <typename Allowed>
    std::vector<bool> Reachable(std::size_t Start, Allowed Permitted) const
    {
        std::vector<bool> Seen(Nodes.size(), false);
        std::vector<std::size_t> Pending{Start};
        Seen[Start] = true;
        while (!Pending.empty())
        {
            const std::size_t Current = Pending.back();
            Pending.pop_back();
            for (const auto Next : Links[Current])
            {
                if (!Seen[Next] && Permitted(Nodes[Next]))
                {
                    Seen[Next] = true;
                    Pending.push_back(Next);
                }
            }
        }
        return Seen;
    }
};

void CheckRetreats(const Probes& P)
{
    const Network Routes(P);
    const auto West = Routes.Near(P.Plan.WestDoor, 120);
    const auto All = Routes.Reachable(West, [](Point) { return true; });
    Expect(std::all_of(All.begin(), All.end(), [](bool B) { return B; }), "isolated pursuit component");
    const auto A = Routes.Near({225, 380, 0}), B = Routes.Near({2175, 380, 0});
    for (const auto From : {A, B})
    {
        const auto To = From == A ? B : A;
        const auto Nave = Routes.Reachable(From, [](Point N) { return N.Z == 0 && N.Y <= 380; });
        const auto Aisle = Routes.Reachable(From, [](Point N) { return N.Z == 0 && N.Y >= 380; });
        const auto Upper = Routes.Reachable(From, [](Point N)
        {
            return N.Z == 500 || N.X <= 225 || N.X >= 2175;
        });
        const auto Tower = Routes.Reachable(From, [From, A](Point N)
        {
            return From == A ? N.X <= 225 : N.X >= 2175;
        });
        const auto Landing = Routes.Near({Routes.Nodes[From].X, 660, 500});
        Expect(Tower[Landing], "missing access through the local stair tower");
        Expect(Nave[To] && Nave[West] && Nave[Routes.Near(P.Plan.SideGate, 120)], "nave route broken");
        Expect(Aisle[To] && Aisle[Routes.Near(P.Plan.Vestry, 145)] && Aisle[Routes.Near(P.Plan.Breaker, 145)],
               "ground return via supplies broken");
        Expect(Upper[To] && Upper[Routes.Near({1200, 660, 500})], "gallery retreat broken");
    }
    const auto Gallery = Routes.Reachable(Routes.Near({225, 660, 500}), [](Point N) { return N.Z == 500; });
    Expect(Gallery[Routes.Near({2175, 660, 500})], "gallery requires detour downstairs");
}

void CheckSupplies(const Probes& P)
{
    const auto& L = P.Plan;
    const auto CheckStock = [&](Point Item, Point Size, double Facing)
    {
        Expect(Item.Z == 0 && !P.Occupied(Above(Item, Size.Z / 2), Size, true),
               "supply intersects greybox", Item);
        const Point Approach{Item.X + 110 * Facing, Item.Y, Item.Z};
        P.Stand(Approach);
        const Point Aim = Above(Item, Size.Z > 10 ? 65 : 4);
        Expect(P.Visible(Above(Approach, Eye), Aim), "pickup aim point occluded", Item);
        Expect(std::any_of(L.Nodes.begin(), L.Nodes.end(), [&](Point Feet)
        {
            return Separation(Feet, Item) < 175 && P.Visible(Above(Feet, Eye), Aim);
        }), "no pickup access from route", Item);
    };
    for (Point Cache : {L.Breaker, L.Vestry})
        CheckStock(Cache, {84, 59, 68}, Cache.X < 1200 ? 1 : -1);
    for (const auto& Pair : {L.WestPlanks, L.BreakerPlanks, L.VestryPlanks})
    {
        Expect(std::abs(Pair[0].Y - Pair[1].Y) > 24, "staged planks overlap");
        for (Point Plank : Pair)
            CheckStock(Plank, {120, 24, 7}, Plank.X < 1200 ? 1 : -1);
    }
}

void CheckViews(const Probes& P)
{
    const auto& L = P.Plan;
    const Point Spawn = Above(L.PlayerStart, Eye);
    for (double Z : {74.0, 132.0})
        Expect(P.Visible(Spawn, Above(L.WestDoor, Z)), "board hidden from spawn");
    Expect(P.Visible(Spawn, Above(L.SideGate, Eye)), "nave sightline interrupted");
    Expect(P.Visible({225, 660, 500 + Eye}, {2175, 660, 500 + Eye}), "gallery lane occluded");
    Expect(!P.Visible({1200, 740, Eye}, {1200, 0, Eye}), "no cover along the return route");
    Expect(P.Visible({225, 538, 500 + Eye}, Above(L.WestDoor, 132)), "west breach hidden from organ loft");
    Expect(P.Visible({2175, 538, 500 + Eye}, Above(L.SideGate, 132)), "gate hidden from choir rail");
    for (double X : {225.0, 900.0, 1500.0, 2175.0})
    {
        const Point AtRail{X, 538, 500};
        P.Stand(AtRail);
        const Point Head{X, 0, 153};
        const Point Sight = Above(AtRail, Eye);
        const double Pitch = std::atan2(Head.Z - Sight.Z, AtRail.Y);
        const Point Muzzle{X + 13, Sight.Y - 42 * std::cos(Pitch) - 12 * std::sin(Pitch),
                           Sight.Z + 42 * std::sin(Pitch) - 12 * std::cos(Pitch)};
        Expect(P.Visible(Sight, Head) && P.Visible(Sight, Muzzle) && P.Visible(Muzzle, Head),
               "cannot cover nave from gallery", AtRail);
    }
    for (const Sign& S : L.Signs)
    {
        Expect(S.Text && S.Text[0] && Finite(S.Center) && std::isfinite(S.Yaw) && S.Height > 0,
               "invalid sign", S.Center);
        const double Angle = S.Yaw * std::numbers::pi / 180;
        const Point Reader{S.Center.X + 200 * std::cos(Angle), S.Center.Y + 200 * std::sin(Angle), S.Center.Z};
        Expect(P.Visible(Reader, S.Center), "sign buried in geometry", S.Center);
    }
    for (const Lamp& Light : L.Lamps)
        Expect(Finite(Light.Center) && !P.Occupied(Light.Center, {}, true), "buried lamp", Light.Center);
}

void CheckWayfinding(const Probes& P)
{
    const auto& L = P.Plan;
    // Level view at 90 degrees horizontal FOV, 16:9. The two directions
    // share a camera plane, looking east (+1) or west (-1).
    const auto Read = [&](Point Feet, double Facing, std::string_view Label)
    {
        P.Stand(Feet);
        const Point Origin = Above(Feet, Eye);
        for (const Sign& S : L.Signs)
        {
            if (S.Text != Label || std::cos(S.Yaw * std::numbers::pi / 180) * Facing > -0.99)
                continue;
            const double Depth = (S.Center.X - Origin.X) * Facing;
            if (std::abs(S.Center.Y - Origin.Y) < Depth && std::abs(S.Center.Z - Origin.Z) < Depth * 9 / 16 &&
                P.Visible(Origin, S.Center))
                return;
        }
        Expect(false, "route label outside view or occluded", Feet);
    };
    Read(L.PlayerStart, -1, "A");
    Read(L.PlayerStart, 1, "B   CHOIR");
    Read(L.PlayerStart, 1, "BREAKER");
    Read({1200, 660, 500}, -1, "A   WEST DOORS");
    Read({1200, 660, 500}, 1, "B   BREAKER");
    Read({1200, 740, 0}, -1, "VESTRY");
    Read({1200, 740, 0}, 1, "BREAKER");

    for (Point Feet : L.Nodes)
    {
        Expect(std::any_of(L.Lamps.begin(), L.Lamps.end(), [&](const Lamp& Light)
        {
            const Point Body = Above(Feet, 100);
            return Light.IsEmergency() && Separation(Body, Light.Center) < Lamp::EmergencyRadius &&
                   P.Visible(Body, Light.Center);
        }), "no unobstructed emergency lamp in range", Feet);
    }
    for (double X = 100; X < 2400; X += 100)
    {
        for (Point Mark : {Point{X, 150, 0}, Point{X, 620, 0}, Point{X, 754, 500}})
            Expect(std::any_of(L.Blocks.begin(), L.Blocks.end(), [&](const Block& B)
            {
                return !B.Solid && B.Kind == Surface::Marker && Separation(Mark, B.Center) < 1;
            }), "missing metre interval", Mark);
    }
}
}

int main()
{
    const Probes P;
    CheckThresholds(P);
    CheckContainment(P);
    CheckStairways(P);
    CheckRetreats(P);
    CheckSupplies(P);
    CheckViews(P);
    CheckWayfinding(P);
    std::printf("Layout passed (%zu blocks, %zu nodes, %zu undirected edges).\n",
                P.Plan.Blocks.size(), P.Plan.Nodes.size(), P.Plan.Edges.size());
    return EXIT_SUCCESS;
}
