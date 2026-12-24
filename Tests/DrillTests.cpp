#include "DrillClock.h"
#include "DrillProfile.h"
#include "Encounter.h"
#include "Pursuit.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>

namespace
{
using namespace Zomb;

#define REQUIRE(Condition) do { if (!(Condition)) { \
    std::fprintf(stderr, "line %d failed: %s\n", __LINE__, #Condition); std::exit(1); \
} } while (false)

double Distance(Point A, Point B)
{
    return std::hypot(A.X - B.X, A.Y - B.Y, A.Z - B.Z);
}

// Conservative analytical proxy for the pursuit sweep. It deliberately
// uses square corners instead of Chaos capsule/box contact manifolds.
struct Obstacle
{
    Point Center;
    double Sine, Cosine;
    Point Extents;

    Point Local(Point Feet) const
    {
        const double X = Feet.X - Center.X, Z = Feet.Z + ProbeLift - Center.Z;
        return {Cosine * X + Sine * Z, Feet.Y - Center.Y, Cosine * Z - Sine * X};
    }

    bool Blocks(Point Start, Point End) const
    {
        const Point A = Local(Start), B = Local(End);
        double Min = 0, Max = 1;
        auto Clip = [&](double P, double Q, double R)
        {
            if (std::abs(Q - P) < 1e-8)
                return std::abs(P) < R;
            double First = (-R - P) / (Q - P), Last = (R - P) / (Q - P);
            if (First > Last)
                std::swap(First, Last);
            Min = std::max(First, Min);
            Max = std::min(Last, Max);
            return Min <= Max;
        };
        return Clip(A.X, B.X, Extents.X) && Clip(A.Y, B.Y, Extents.Y) && Clip(A.Z, B.Z, Extents.Z);
    }
};

Point WalkStep(Point Feet, Point Target)
{
    const double XY = std::hypot(Target.X - Feet.X, Target.Y - Feet.Y);
    if (XY < 0.001)
        return Feet;

    // Replan at the walker's cadence. Follow the top face of the nearest
    // walkable slab rather than interpolating through air between floors.
    const double T = std::min(1.0, 22.0 / XY);
    Point Next{std::lerp(Feet.X, Target.X, T), std::lerp(Feet.Y, Target.Y, T), Feet.Z};
    double BestStep = 40;
    for (const auto& B : Cathedral().Blocks)
    {
        if (!B.Solid || (B.Kind != Surface::Floor && B.Kind != Surface::Step) ||
            std::abs(B.Center.Y - Next.Y) > B.Size.Y / 2)
            continue;
        const double Radians = B.Pitch * std::numbers::pi / 180.0;
        const double S = std::sin(Radians), C = std::cos(Radians);
        const double DX = Next.X - B.Center.X;
        const double DZ = (B.Size.Z / 2 + S * DX) / C;
        const double Step = std::abs(B.Center.Z + DZ - Feet.Z);
        if (std::abs(C * DX + S * DZ) <= B.Size.X / 2 + 1e-6 && Step < BestStep)
        {
            BestStep = Step;
            Next.Z = B.Center.Z + DZ;
        }
    }
    if (BestStep == 40)
    {
        std::fprintf(stderr, "unsupported walk from %.0f,%.0f,%.0f towards %.0f,%.0f,%.0f\n",
            Feet.X, Feet.Y, Feet.Z, Target.X, Target.Y, Target.Z);
        std::exit(1);
    }
    return Next;
}

void CheckRoutes()
{
    const auto& Layout = Cathedral();
    const Routes Paths(Layout);
    std::vector<Obstacle> Solids;
    for (const auto& B : Layout.Blocks)
    {
        if (!B.Solid)
            continue;
        REQUIRE(B.Yaw == 0 && B.Roll == 0);
        const double Radians = B.Pitch * std::numbers::pi / 180.0;
        const double S = std::sin(Radians), C = std::cos(Radians);
        constexpr double Axis = ProbeHalfHeight - ProbeRadius;
        Solids.push_back({B.Center, S, C, {B.Size.X / 2 + ProbeRadius + Axis * std::abs(S),
            B.Size.Y / 2 + ProbeRadius, B.Size.Z / 2 + ProbeRadius + Axis * C}});
    }
    const Routes::ClearPath Clear = [&](Point A, Point B)
    {
        if (std::abs(A.Z - B.Z) > std::hypot(A.X - B.X, A.Y - B.Y) * 0.8 + 35)
            return false;
        for (const auto& Solid : Solids)
            if (Solid.Blocks(A, B))
                return false;
        return true;
    };

    for (const auto& Link : Layout.Edges)
    {
        const Point A = Layout.Nodes.at(static_cast<std::size_t>(Link.From));
        const Point B = Layout.Nodes.at(static_cast<std::size_t>(Link.To));
        if (!Clear(A, B))
        {
            for (const auto& Solid : Solids)
                if (Solid.Blocks(A, B))
                    std::fprintf(stderr, "obstructed link %d -> %d by (%.0f,%.0f,%.0f)\n",
                        Link.From, Link.To, Solid.Center.X, Solid.Center.Y, Solid.Center.Z);
            std::exit(1);
        }
    }

    std::size_t RoutesChecked = 0;
    for (const auto Start : Layout.Nodes)
    {
        for (const auto End : Layout.Nodes)
        {
            if (Distance(Start, End) < 1)
                continue;
            Point Here = Start;
            for (std::size_t Step = 0; Distance(Here, End) > 1; ++Step)
            {
                const Point Next = Paths.Next(Here, End, Clear);
                if (Step > Layout.Nodes.size() || Distance(Here, Next) < 1 || !Clear(Here, Next))
                {
                    std::fprintf(stderr, "stalled (%.0f,%.0f,%.0f) to (%.0f,%.0f,%.0f) at (%.0f,%.0f,%.0f)\n",
                        Start.X, Start.Y, Start.Z, End.X, End.Y, End.Z, Here.X, Here.Y, Here.Z);
                    std::exit(1);
                }
                Here = Next;
            }
            ++RoutesChecked;
        }
    }
    std::printf("Pursuit: %zu ordered node pairs with static clearance checks\n", RoutesChecked);

    for (const auto Start : {Layout.PlayerStart, Layout.Vestry, Layout.Breaker, Point{1200, 660, 500}})
    {
        for (const auto End : Layout.Nodes)
        {
            Point Here = Start;
            for (int I = 0; Distance(Here, End) > 30; ++I)
            {
                const Point Waypoint = Paths.Next(Here, End, Clear);
                if (I >= 350 || Distance(Here, Waypoint) < 1)
                {
                    std::fprintf(stderr, "replan stalled from (%.0f,%.0f,%.0f) to (%.0f,%.0f,%.0f) at (%.0f,%.0f,%.0f)\n",
                        Start.X, Start.Y, Start.Z, End.X, End.Y, End.Z, Here.X, Here.Y, Here.Z);
                    std::exit(1);
                }
                Here = WalkStep(Here, Waypoint);
            }
        }
    }
    std::printf("Pursuit: %zu fixed-goal walks replanned every 22 cm\n", Layout.Nodes.size() * 4);
}

void CheckFrameBoundaries()
{
    for (int Fps : {24, 30, 60, 90, 120, 144, 240})
    {
        const double Seconds = 1.0 / Fps;
        const auto Step = static_cast<float>(Seconds);
        for (int LateUs : {0, 1})
        {
            Encounter Run;
            DrillClock Clock;
            for (int I = 0; I < Fps * 112; ++I)
            {
                if (I < Fps * 6 && I % Fps == 0)
                    REQUIRE(Run.AttackBoard(0));
                Run.Advance(Clock.Tick(Step, Seconds));
            }
            REQUIRE(Run.State().ElapsedUs == 112'000'000 && Run.PickUp(0));
            if (LateUs)
                Run.Advance(Clock.Tick(1e-6f, 1e-6));
            for (int I = 0; I < Fps * 3; ++I)
                Run.Advance(Clock.Tick(Step, Seconds), {true, true, true, false});
            REQUIRE(Run.State().ElapsedUs == 115'000'000);
            REQUIRE(Run.State().Result == (LateUs ? Outcome::Failed : Outcome::Passed));
        }
    }
    DrillClock Clock;
    REQUIRE(Clock.Tick(0.f, 0.02) == 0);
    REQUIRE(Clock.Tick(0.125f, 0.25) == 125'000);
    std::puts("Clock: exact and 1 us late starts at 24, 30, 60, 90, 120, 144 and 240 Hz passed");
}

void CheckProfile()
{
    // Synthetic inputs check the arithmetic only. Never report these as
    // measured timing data. A pause must not become a frame-time spike.
    DrillProfile Profile;
    REQUIRE(Profile.Percentile(95) < 0);
    double Time = 0;
    Profile.Tick(Time, 2);
    for (int I = 100; I > 0; --I)
    {
        if (I == 50)
        {
            Profile.Discontinuity();
            Time += 10;
            Profile.Tick(Time, 6);
        }
        Time += I / 1000.0;
        Profile.Tick(Time, 0);
        Profile.ObserveMemory(static_cast<std::uint64_t>(I * 4096));
    }
    Profile.Finish();
    REQUIRE(Profile.Samples() == 100 && Profile.PeakEnemies() == 6);
    REQUIRE(Profile.MaxResidentBytes() == 409600);
    for (std::size_t Rank : {50U, 95U, 99U})
        REQUIRE(std::abs(Profile.Percentile(Rank) - static_cast<double>(Rank)) < 1e-6);
}

void CheckDoor()
{
    REQUIRE(!InRepairRange(Cathedral().PlayerStart));
    REQUIRE(InRepairRange({100, 0, 0}));
    REQUIRE(!InRepairRange({100, 0, 500}));
    REQUIRE(!InRepairRange({-80, 0, 0}));
    REQUIRE(!OccupiesDoor({0, 0, 500}));
    REQUIRE(OccupiesDoor(QueueSlot(0, 0)));
    REQUIRE(!OccupiesDoor(QueueSlot(0, 1)));
    REQUIRE(Distance(QueueSlot(0, 0), QueueSlot(1, 0)) > 68);
    REQUIRE(Distance(QueueSlot(0, 0), QueueSlot(2, 1)) > 68);

    Windup Tell;
    REQUIRE(Tell.Update(0, Target::Board) == Target::None && Tell.Raised());
    REQUIRE(Tell.Update(499'999, Target::None) == Target::None && !Tell.Raised());
    REQUIRE(Tell.Update(500'000, Target::Player) == Target::None);
    REQUIRE(Tell.Update(999'999, Target::Player) == Target::None);
    REQUIRE(Tell.Update(1'000'000, Target::Player) == Target::Player && !Tell.Raised());
    REQUIRE(Tell.Update(1'000'001, Target::Player) == Target::None);
}

void CheckDrill(std::int64_t StartUs, bool ShouldPass)
{
    Encounter Run;
    const auto& State = Run.State();
    Windup Hands[2];
    while (!Run.Breached() && State.ElapsedUs < 20'000'000)
    {
        for (int Id = 0; Id < 2; ++Id)
        {
            const auto Goal = Run.CanWalkerAttack(Id) ? Target::Board : Target::None;
            if (Hands[Id].Update(State.ElapsedUs, Goal) == Target::Board)
                REQUIRE(Run.AttackBoard(Id));
        }
        Run.Advance(10'000);
    }
    REQUIRE(Run.Breached() && Run.FirePistol(0, Hit::Head));
    REQUIRE(Run.Claim(Cache::Breaker) && Run.PickUp(2));
    REQUIRE(Run.Drop() && Run.Equip(Weapon::Axe));
    Run.Advance(1'000'000);
    REQUIRE(Run.SwingAxe(1) && Run.PickUp(2));
    REQUIRE(Run.Equip(Weapon::Pistol));
    for (int Id = 2; Id < 6; ++Id)
    {
        Run.Advance(60'000'000 + Id * 1'000'000 - State.ElapsedUs);
        REQUIRE(Run.FirePistol(Id, Hit::Head));
    }

    const Point West{130, 0, 0};
    Run.Advance(StartUs - State.ElapsedUs);
    // The final frame crosses the deadline. Never grant time past the edge.
    const Conditions Use{true, InRepairRange(West), !OccupiesDoor({420, 0, 0}), false};
    for (int Frame = 0; State.Result == Outcome::Running && Frame < 1200; ++Frame)
        Run.Advance(16'667, Use);
    REQUIRE(State.ElapsedUs == Encounter::CutoffUs);
    REQUIRE(State.Result == (ShouldPass ? Outcome::Passed : Outcome::Failed));
    REQUIRE(State.FirstRepairUs == (ShouldPass ? StartUs + Encounter::RepairDurationUs : -1));
    REQUIRE(State.Planks[2] == (ShouldPass ? PlankState::Used : PlankState::Carried));
    REQUIRE(ShouldPass != Run.Breached());
    Run.Restart();
    REQUIRE(State.ElapsedUs == 0 && State.Health == 100 && State.Boards[0] == 60 && State.Boards[1] == 60);
}
}

int main()
{
    CheckFrameBoundaries();
    CheckProfile();
    CheckDoor();
    CheckRoutes();
    CheckDrill(97'000'000, true);
    CheckDrill(112'000'000, true);
    CheckDrill(112'000'001, false);
    std::puts("Drill: contact, breach, supplies, repair at 100 s / 115 s / late, reset passed");
}
