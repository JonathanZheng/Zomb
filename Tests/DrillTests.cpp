#include "BoardAudio.h"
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

    for (auto Door : {Entrance::West, Entrance::Side})
        for (int Lane : {0, 1})
        {
            const auto Spawn = ApproachPoint(Door, Lane, -570);
            const auto Slot = QueueSlot(Lane, 0, Door);
            const auto Inside = ApproachPoint(Door, Lane, 100);
            REQUIRE(Clear(Spawn, Slot) && Clear(Slot, Inside));
            REQUIRE(!Entered(Spawn, Door) && !Entered(Slot, Door) && Entered(Inside, Door));
            REQUIRE(Distance(Paths.Next(Inside, Layout.PlayerStart, Clear), Inside) > 1);
        }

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

void CheckSpecials()
{
    Encounter Run;
    const auto& State = Run.State();
    const auto& Runner = State.Walkers[0];
    const auto& Brute = State.Walkers[1];
    for (auto Door : {Entrance::West, Entrance::Side})
    {
        const Spawn Fast(Door, EnemyKind::Runner), Heavy(Door, EnemyKind::Brute);
        Run.Restart({Fast, Heavy, Door, Door, Fast});
        REQUIRE(Runner.Health == 50 && Brute.Health == 200);
        REQUIRE(Run.AttackBoard(0) && State.BoardsAt(Door)[0] == 55);
        REQUIRE(Run.AttackBoard(1) && State.BoardsAt(Door)[0] == 0 && State.BoardsAt(Door)[1] == 60);
        Run.Advance(Encounter::WalkerCooldownUs);
        REQUIRE(Run.AttackBoard(0) && Run.AttackBoard(1) && Run.Breached(Door));
        Run.Advance(60'000'000);
        QueuePositions Outside{};
        Outside[2] = QueueSlot(0, 1, Door);
        Outside[4] = QueueSlot(0, 0, Door); // Higher ID arrived first.
        Outside[3] = QueueSlot(1, 0, Door);
        REQUIRE(QueueAhead(State, Outside, 2) == 1 && QueueAhead(State, Outside, 4) == 0);
        Outside[4].reset();
        REQUIRE(QueueAhead(State, Outside, 2) == 0);
        Run.Restart({Fast, Heavy});
        Run.Advance(599'999, {}, {Target::DashRange, Target::Player});
        REQUIRE(Runner.Tell.Aim == Target::Player && !Runner.Tell.Dashing && State.Health == 100);
        REQUIRE(Run.FirePistol(1, Hit::Body) && Brute.Health == 175 && Brute.Tell.Aim == Target::Player);
        Run.Advance(1, {}, {Target::DashRange, Target::Player});
        REQUIRE(Runner.Tell.Dashing && State.Health == 100);
        Run.Advance(300'000, {}, {Target::Player, Target::Player});
        REQUIRE(State.Health == 55 && !Runner.Tell.Dashing && Brute.LastAttackUs == 900'000);
        Run.Advance(500'000, {}, {Target::Player, Target::Player});
        REQUIRE(State.Health == 55);
        Run.Restart({Fast, Heavy});
        Run.Advance(1, {}, {Target::DashRange, Target::Player});
        Run.Advance(1'149'999); // Sidestep both attacks.
        REQUIRE(State.Health == 100 && !Run.CanWalkerAttack(0) && !Run.CanWalkerAttack(1));
        Run.Restart({Fast, Heavy});
        Run.Advance(700'000, {}, {Target::DashRange});
        REQUIRE(Runner.Tell.Dashing && Run.FirePistol(0, Hit::Body));
        REQUIRE(!Runner.Tell.Dashing && Runner.Tell.Aim == Target::None);
        Run.Advance(200'000, {}, {Target::Player});
        REQUIRE(State.Health == 100 && Run.CanWalkerAttack(0));
        Run.Advance(50'000);
        REQUIRE(Run.Equip(Weapon::Axe) && Run.SwingAxe(1) && Brute.Health == 150);
        REQUIRE(Brute.StaggerUntilUs == 0);
    }
    REQUIRE(InStrikeArc(EnemyKind::Brute, {}, {1, 0, 0}, {110, 50, 0}));
    REQUIRE(!InStrikeArc(EnemyKind::Brute, {}, {1, 0, 0}, {30, 80, 0}));
    REQUIRE(!InStrikeArc(EnemyKind::Runner, {}, {1, 0, 0}, {-20, 0, 0}));
    REQUIRE(!InStrikeArc(EnemyKind::Runner, {}, {1, 0, 0}, {60, 60, 0}));
    Run.Restart();
    REQUIRE(Runner.Kind == EnemyKind::Walker && Brute.Health == 50);
    std::puts("Specials: queue order, overkill, dash, slam, dodge, stagger and restart passed");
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
                if (I < Fps * 12 && I % Fps == 0)
                    REQUIRE(Run.AttackBoard(0));
                Run.Advance(Clock.Tick(Step, Seconds));
            }
            REQUIRE(Run.State().ElapsedUs == 112'000'000 && Run.Breached() && Run.PickUp(0));
            if (LateUs)
                Run.Advance(Clock.Tick(1e-6f, 1e-6));
            for (int I = 0; I < Fps * 3; ++I)
                Run.Advance(Clock.Tick(Step, Seconds), {true, true, true, false});
            // Frame boundaries land on the second bell and on dawn without drift.
            const auto& State = Run.State();
            REQUIRE(State.ElapsedUs == Encounter::WaveUs + LateUs && State.FirstRepairUs == State.ElapsedUs);
            REQUIRE(Run.WaveIndex() == 1 && State.Walkers[6].Spawned && State.Result == Outcome::Running);
            for (int I = 0; I < Fps * 435 - 1; ++I)
                Run.Advance(Clock.Tick(Step, Seconds));
            REQUIRE(State.Result == Outcome::Running);
            Run.Advance(Clock.Tick(Step, Seconds));
            REQUIRE(State.Result == Outcome::Dawn && State.ElapsedUs == Encounter::DawnUs);
        }
    }
    DrillClock Clock;
    REQUIRE(Clock.Tick(0.f, 0.02) == 0);
    REQUIRE(Clock.Tick(0.125f, 0.25) == 125'000);
    std::puts("Clock: exact and 1 us late repairs, the second bell and dawn at 24, 30, 60, 90, 120, 144 and 240 Hz passed");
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

void CheckBothEntrances()
{
    Encounter Run;
    const auto& State = Run.State();
    const SpawnPlan Plan{Entrance::West, Entrance::Side, Entrance::West, Entrance::Side,
                         Entrance::West, Entrance::Side};
    Run.Restart(Plan);
    for (std::size_t I = 0; I < 6; ++I)
    {
        REQUIRE(State.Walkers[I].Door == Plan[I].Door);
        REQUIRE(State.Walkers[I].Lane == static_cast<int>((I / 2) % 2));
    }
    const Conditions West{true, true, true, false, Entrance::West};
    const Conditions Side{true, true, true, false, Entrance::Side};
    Run.Advance(9'000'000, {}, {Target::Board, Target::Board});
    REQUIRE(State.Boards[0] == 0 && State.SideBoards == State.Boards && State.SideBoards[1] == 60);
    REQUIRE(Run.PickUp(0));
    Run.Advance(1'000'000, Side);
    REQUIRE(Run.AttackBoard(0) && State.RepairUs == 1'000'000 && State.SideBoards[1] == 60);
    REQUIRE(Run.AttackBoard(1) && State.RepairUs == 0 && State.SideBoards[1] == 50);
    Run.Advance(2'000'000, Side);
    Run.Advance(1'000'000, West);
    REQUIRE(State.FirstRepairUs == -1 && State.RepairUs == 0 && State.Planks[0] == PlankState::Carried);

    for (auto Door : {Entrance::West, Entrance::Side})
    {
        const auto Other = Door == Entrance::West ? Entrance::Side : Entrance::West;
        const auto Slot = QueueSlot(0, 0, Door);
        REQUIRE(OccupiesDoor(Slot, Door) && !OccupiesDoor(Slot, Other));
        REQUIRE(!InRepairRange(Slot, Door));
        const auto Inside = ApproachPoint(Door, 0, 160);
        REQUIRE(InRepairRange(Inside, Door) && !InRepairRange(Inside, Other));
        const Conditions Working{true, true, true, false, Door};
        const Conditions Blocked{true, true, !OccupiesDoor(Slot, Door), false, Door};
        Run.Restart({Door, Other});
        Run.Advance(17'000'000, {}, {Target::Board});
        REQUIRE(Run.Breached(Door) && !Run.Breached(Other));
        REQUIRE(!Run.AttackBoard(0) && Run.PickUp(0));
        Run.Advance(Encounter::RepairDurationUs, Blocked);
        REQUIRE(State.Planks[0] == PlankState::Carried && State.RepairUs == 0);
        Run.Advance(Encounter::RepairDurationUs - 1, Working);
        Run.Advance(1, Blocked);
        REQUIRE(State.Planks[0] == PlankState::Carried && Run.Breached(Door));
        const BoardAudioSnapshot BeforeRepair(State);
        Run.Advance(Encounter::RepairDurationUs, Working);
        REQUIRE(!Run.Breached(Door) && State.BoardsAt(Door)[0] == 0 && State.BoardsAt(Door)[1] == 60);
        int RepairCues = 0;
        BeforeRepair.ForEachChange(State, [&](Entrance Source, std::size_t Board, int Old, int New, bool Breach)
        {
            REQUIRE(Source == Door && Board == 1 && Old == 0 && New == 60 && !Breach);
            ++RepairCues;
        });
        REQUIRE(RepairCues == 1);
        for (int Frame = 0; Frame < 4; ++Frame)
        {
            const BoardAudioSnapshot BeforeFrame(State);
            Run.Advance(16'667);
            BeforeFrame.ForEachChange(State, [&](auto...) { ++RepairCues; });
        }
        REQUIRE(RepairCues == 1);
        REQUIRE(State.Planks[0] == PlankState::Used && Run.PickUp(1));
        Run.Advance(Encounter::RepairDurationUs, Working);
        REQUIRE(State.BoardsAt(Door)[0] == 60 && State.BoardsAt(Other)[0] == 60);
        REQUIRE(Run.AttackBoard(0) && State.BoardsAt(Door)[0] == 50 && State.BoardsAt(Other)[0] == 60);
    }
    Run.Restart();
    REQUIRE(State.SideBoards[0] == 60 && State.Walkers[1].Door == Entrance::West);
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
    REQUIRE(Distance(QueueSlot(0, 0), QueueSlot(0, 1)) > 68);

    // One centimetre either side of every limit. Heights exclude the limit itself.
    for (double Side : {-1.0, 1.0})
    {
        REQUIRE(OccupiesDoor({Side * 115, 0, 0}) && !OccupiesDoor({Side * 116, 0, 0}));
        REQUIRE(OccupiesDoor({0, Side * 184, 0}) && !OccupiesDoor({0, Side * 185, 0}));
        REQUIRE(OccupiesDoor({0, 0, Side * 299}) && !OccupiesDoor({0, 0, Side * 300}));
        REQUIRE(InRepairRange({100, Side * 155, 0}) && !InRepairRange({100, Side * 156, 0}));
        REQUIRE(InRepairRange({100, 0, Side * 44}) && !InRepairRange({100, 0, Side * 45}));
    }
    REQUIRE(InRepairRange({0, 0, 0}) && !InRepairRange({-1, 0, 0}));
    REQUIRE(InRepairRange({200, 0, 0}) && !InRepairRange({201, 0, 0}));

    Encounter Run;
    const auto& State = Run.State();
    const auto& Enemy = State.Walkers[0];
    Run.Advance(499'999, {}, {Target::Board});
    REQUIRE(Enemy.Tell.Aim == Target::Board && Enemy.Tell.DueUs == 500'000);
    Run.Advance(1); // Reach lost just before impact.
    REQUIRE(Enemy.Tell.Aim == Target::None && State.Boards[0] == 60);
    Run.Advance(499'999, {}, {Target::Player});
    REQUIRE(State.Health == 100 && Enemy.Tell.Aim == Target::Player);
    Run.Advance(0); // An unrelated input event cannot reset the tell.
    Run.Advance(1, {}, {Target::Player});
    REQUIRE(State.Health == 90 && Enemy.LastAttackUs == 1'000'000 && Enemy.Tell.Aim == Target::None);
    Run.Advance(1'499'999, {}, {Target::Player});
    REQUIRE(State.Health == 90 && Run.FirePistol(0, Hit::Body));
    REQUIRE(Enemy.Tell.Aim == Target::None);
    Run.Advance(699'999, {}, {Target::Player}); // Stagger followed by a fresh tell.
    REQUIRE(State.Health == 90);
    Run.Advance(1, {}, {Target::Player});
    REQUIRE(State.Health == 80);
    Run.Restart();
    Run.Advance(499'999, {}, {Target::Board});
    Run.Advance(1, {}, {Target::Player});
    REQUIRE(State.Health == 100 && State.Boards[0] == 60 && Enemy.Tell.DueUs == 999'999);
}

void CheckDawnContacts()
{
    const Point Player{180, 0, 0}, Attacker{265, 0, 0};
    REQUIRE(Distance(Player, Attacker) <= 96);
    const Conditions Working{true, InRepairRange(Player), !OccupiesDoor(Attacker), false};
    const Encounter::Targets Contact{Target::Player};
    const auto Dawn = Encounter::DawnUs;
    for (int FrameUs : {10'000, 16'667})
    {
        // The same tell spans either 50 exact frames or 30 frames with overshoot.
        for (int OffsetUs : {-1, 0, 1})
        {
            Encounter Run;
            const auto& State = Run.State();
            Run.Advance(8'000'000, {}, {Target::Board, Target::Board});
            REQUIRE(Run.Breached() && State.Walkers[0].LowStrike);
            REQUIRE(Run.DamagePlayer(90) && Run.PickUp(0));
            Run.Advance(Dawn - 3'000'000 - State.ElapsedUs);
            Run.Advance(2'500'000 + OffsetUs, Working);
            REQUIRE(State.Health == 10 && State.ElapsedUs == Dawn - 500'000 + OffsetUs);
            REQUIRE(State.Planks[0] == PlankState::Reserved);
            Run.Advance(FrameUs, Working, Contact);
            REQUIRE(State.Walkers[0].Tell.DueUs == Dawn + OffsetUs);
            while (State.Result == Outcome::Running)
                Run.Advance(FrameUs, Working, Contact);

            if (OffsetUs <= 0)
            {
                REQUIRE(State.Result == Outcome::Dead && State.Health == 0);
                REQUIRE(State.ElapsedUs == Dawn + OffsetUs && State.LastDamageUs == State.ElapsedUs);
                REQUIRE(State.FirstRepairUs == -1 && State.RepairUs == 0 && Run.Breached());
                REQUIRE(State.Planks[0] == PlankState::Carried && State.CarriedPlank == 0);
            }
            else
            {
                REQUIRE(State.Result == Outcome::Dawn && State.Health == 10);
                REQUIRE(State.ElapsedUs == Dawn && State.FirstRepairUs == Dawn);
                REQUIRE(State.Planks[0] == PlankState::Used && !Run.Breached());
            }
        }
    }

    // The last board or the last health can also fall at dawn. Damage resolves
    // first, and a breach at dawn is still a win.
    for (int FrameUs : {10'000, 16'667})
    {
        for (int OffsetUs : {-1, 0, 1})
        {
            for (Target Aim : {Target::Board, Target::Player})
            {
                Encounter Run;
                const auto& State = Run.State();
                Run.Advance(6'500'000, {}, {Target::Board, Target::Board});
                Run.Advance(1'000'000);
                REQUIRE(Run.AttackBoard(0) && State.Boards[0] == 0 && State.Boards[1] == 10);
                REQUIRE(Run.DamagePlayer(90));
                Run.Advance(Dawn - 500'000 + OffsetUs - State.ElapsedUs);
                while (State.Result == Outcome::Running)
                    Run.Advance(FrameUs, {}, {Aim});
                REQUIRE(State.Result == (OffsetUs > 0 || Aim == Target::Board ? Outcome::Dawn : Outcome::Dead));
                REQUIRE(Run.Breached() == (OffsetUs <= 0 && Aim == Target::Board));
                REQUIRE(State.Health == (OffsetUs <= 0 && Aim == Target::Player ? 0 : 10));
                REQUIRE(State.FirstRepairUs == -1);
            }
        }
    }

    // A nonlethal hit tied with work cancels it. A board completed even one
    // microsecond earlier in the same frame must remain fitted.
    for (int LeadUs : {0, 1})
    {
        Encounter Run;
        const auto& State = Run.State();
        Run.Advance(8'000'000, {}, {Target::Board, Target::Board});
        REQUIRE(Run.PickUp(0));
        Run.Advance(Dawn - 3'000'000 - LeadUs - State.ElapsedUs);
        Run.Advance(2'500'000 + LeadUs, Working);
        Run.Advance(600'000, Working, Contact);
        REQUIRE(State.Health == 90 && State.LastDamageUs == Dawn && State.ElapsedUs == Dawn);
        REQUIRE(State.Result == Outcome::Dawn);
        REQUIRE(State.FirstRepairUs == (LeadUs ? Dawn - 1 : -1));
        REQUIRE(State.Planks[0] == (LeadUs ? PlankState::Used : PlankState::Carried));
    }
    std::puts("Contacts: impacts at dawn +/- 1 us, exact and straddling frames, damage before tied repair and dawn passed");
}

// Two ways through wave one. A good shot stops it on arrival, or a late one
// leaves the outer board damaged. E is held at a clear door in both.
void CheckHeldDrill(int DamageHits)
{
    Encounter Run;
    const auto& State = Run.State();
    const Conditions Use{true, InRepairRange({130, 0, 0}), !OccupiesDoor({420, 0, 0}), false};
    REQUIRE(Run.PickUp(0));
    for (int Hit = 0; Hit < DamageHits; ++Hit)
    {
        REQUIRE(Run.AttackBoard(0));
        Run.Advance(1'000'000, Use);
    }
    for (int Id = 0; Id < 6; ++Id)
    {
        const auto ArrivalUs = static_cast<std::int64_t>(Id / 2) * 30'000'000 + 6'000'000 + (Id % 2) * 1'000'000;
        Run.Advance(ArrivalUs - State.ElapsedUs, Use);
        Run.Advance(0); // Release E to fire.
        REQUIRE(Run.FirePistol(Id, Hit::Head));
    }
    Run.Advance(Encounter::WaveUs - State.ElapsedUs, Use);
    REQUIRE(State.Result == Outcome::Running && Run.WaveIndex() == 1);
    REQUIRE(State.Boards[0] == 60 - 10 * DamageHits && State.Boards[1] == 60 && State.Health == 100);
    REQUIRE(State.FirstRepairUs == -1 && State.Planks[0] == PlankState::Carried);
}

// The breach, retreat and return of wave one, with the repair starting at StartUs.
void CheckDrill(std::int64_t StartUs)
{
    Encounter Run;
    const auto& State = Run.State();
    while (!Run.Breached() && State.ElapsedUs < 20'000'000)
        Run.Advance(10'000, {}, {Target::Board, Target::Board});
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
    const Conditions Use{true, InRepairRange(West), !OccupiesDoor({420, 0, 0}), false};
    while (State.FirstRepairUs < 0 && State.ElapsedUs < StartUs + 4'000'000)
        Run.Advance(16'667, Use);
    REQUIRE(State.Result == Outcome::Running && State.FirstRepairUs == StartUs + Encounter::RepairDurationUs);
    REQUIRE(State.Planks[2] == PlankState::Used && !Run.Breached());
    Run.Restart();
    REQUIRE(State.ElapsedUs == 0 && State.Health == 100 && State.Boards[0] == 60 && State.Boards[1] == 60);
}
}

int main()
{
    CheckFrameBoundaries();
    CheckProfile();
    CheckDoor();
    CheckBothEntrances();
    CheckDawnContacts();
    CheckSpecials();
    CheckRoutes();
    CheckHeldDrill(0);
    CheckHeldDrill(5);
    CheckDrill(97'000'000);
    CheckDrill(112'000'000);
    CheckDrill(114'000'000); // Works on through the second bell.
    std::puts("Drill: contact, breach, supplies, repair before, on and across the second bell, reset passed");
}
