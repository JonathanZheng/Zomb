#include "Encounter.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace Zomb;

#define REQUIRE(...) do { if (!(__VA_ARGS__)) { \
    std::fprintf(stderr, "line %d failed: %s\n", __LINE__, #__VA_ARGS__); std::exit(1); \
} } while (false)

constexpr std::int64_t Second = 1'000'000;
constexpr std::int64_t Frame = 16'667;
constexpr std::uint32_t Seeds[] = {0, 1, 7, 51, 2024, 0xffffffff};

struct Count
{
    int Walkers = 0, Runners = 0, Brutes = 0, West = 0, Side = 0;

    void Add(const Walker& Enemy)
    {
        ++(Enemy.Kind == EnemyKind::Walker ? Walkers : Enemy.Kind == EnemyKind::Runner ? Runners : Brutes);
        ++(Enemy.Door == Entrance::West ? West : Side);
    }
    bool Is(int W, int R, int B) const { return Walkers == W && Runners == R && Brutes == B; }
};

Count Between(const EncounterState& State, std::int64_t From, std::int64_t To)
{
    Count Sum;
    for (const Walker& Enemy : State.Walkers)
        if (Enemy.ReleaseUs >= From && Enemy.ReleaseUs < To)
            Sum.Add(Enemy);
    return Sum;
}

// Written out from the table in docs/game.md, independently of the code's own table.
void CheckSchedule()
{
    struct Row { int Total[3]; int Groups[3][3]; };
    constexpr Row Table[] = {
        {{6, 0, 0}, {{2, 0, 0}, {2, 0, 0}, {2, 0, 0}}},
        {{6, 2, 0}, {{2, 0, 0}, {2, 0, 0}, {2, 2, 0}}},
        {{7, 3, 0}, {{2, 1, 0}, {2, 1, 0}, {3, 1, 0}}},
        {{6, 2, 1}, {{2, 0, 1}, {2, 0, 0}, {2, 2, 0}}},
        {{8, 4, 2}, {{2, 1, 2}, {2, 1, 0}, {4, 2, 0}}},
    };
    REQUIRE(WalkerCount == 47 && Encounter::DawnUs == 550 * Second);
    for (auto Seed : Seeds)
    {
        Encounter Run;
        Run.Restart(PlanSiege(Seed));
        const auto& State = Run.State();
        for (int Wave = 0; Wave < 5; ++Wave)
        {
            const auto StartUs = Wave * 115 * Second;
            const auto& Row = Table[Wave];
            const Count All = Between(State, StartUs, StartUs + 115 * Second);
            REQUIRE(All.Is(Row.Total[0], Row.Total[1], Row.Total[2]));
            for (int Third = 0; Third < 3; ++Third)
            {
                const auto AtUs = StartUs + Third * 30 * Second;
                REQUIRE(Between(State, AtUs, AtUs + 1).Is(Row.Groups[Third][0], Row.Groups[Third][1], Row.Groups[Third][2]));
            }

            // Wave one is west only. Later arrivals alternate, starting west.
            // Brutes stand outside that order: west first, then one per lane.
            Entrance Next = Entrance::West, NextBrute = Entrance::West;
            for (const Walker& Enemy : State.Walkers)
            {
                if (Enemy.ReleaseUs < StartUs || Enemy.ReleaseUs >= StartUs + 115 * Second)
                    continue;
                Entrance& Expected = Enemy.Kind == EnemyKind::Brute ? NextBrute : Next;
                REQUIRE(Enemy.Door == Expected);
                if (Wave > 0)
                    Expected = Expected == Entrance::West ? Entrance::Side : Entrance::West;
            }
            // A runner sharing a brute's lane would overtake it and take its place at the boards.
            for (const Walker& Heavy : State.Walkers)
                for (const Walker& Other : State.Walkers)
                    if (Heavy.Kind == EnemyKind::Brute && &Other != &Heavy && Other.ReleaseUs == Heavy.ReleaseUs
                        && Other.Door == Heavy.Door)
                        REQUIRE(Other.Lane != Heavy.Lane);
            const auto Coming = ArrivalsBetween(State, StartUs, StartUs + 115 * Second);
            REQUIRE(Coming.West && Coming.Side == (Wave > 0) && Coming.Brute == (Wave >= 3));
            REQUIRE(Waves[static_cast<std::size_t>(Wave)].PowerTrips == (Wave == 2 || Wave == 4));
        }
    }

    // A seed always gives the same plan. Different seeds move the runners between doors.
    bool RunnerDoors[2]{};
    for (std::uint32_t Seed = 0; Seed < 40; ++Seed)
    {
        const auto Plan = PlanSiege(Seed), Again = PlanSiege(Seed);
        for (std::size_t Id = 0; Id < Plan.size(); ++Id)
        {
            REQUIRE(Plan[Id].Door == Again[Id].Door && Plan[Id].Kind == Again[Id].Kind);
            if (Id >= 14 && Id < 17 && Plan[Id].Kind == EnemyKind::Runner) // Wave three's opening.
                RunnerDoors[Plan[Id].Door == Entrance::West ? 0 : 1] = true;
        }
    }
    REQUIRE(RunnerDoors[0] && RunnerDoors[1]);
    std::puts("Siege: documented counts, thirds, entrances and seeds passed");
}

// Everyone stays alive outside. The clock alone must carry the run through every bell.
void CheckTransitions()
{
    Encounter Run;
    const auto& State = Run.State();
    REQUIRE(Run.DamagePlayer(40) && Run.FirePistol(0, Hit::Body) && Run.AttackBoard(1));
    REQUIRE(Run.TakeShotgun() && Run.Claim(Cache::Vestry) && Run.PickUp(0));
    int Arrived[] = {6, 14, 24, 33, 47};
    for (int Wave = 0; Wave < 5; ++Wave)
    {
        const auto StartUs = Wave * Encounter::WaveUs;
        const auto Before = State;
        REQUIRE(State.ElapsedUs == StartUs && Run.WaveIndex() == Wave && !Run.Lull());
        Run.Advance(Encounter::AssaultUs - 1);
        REQUIRE(Run.WaveIndex() == Wave && !Run.Lull());
        const auto Spawned = [&]() { return std::count_if(State.Walkers.begin(), State.Walkers.end(),
            [](const Walker& Enemy) { return Enemy.Spawned; }); };
        REQUIRE(Spawned() == Arrived[Wave]);
        if (Wave == 4)
            break;
        Run.Advance(1);
        REQUIRE(Run.WaveIndex() == Wave && Run.Lull());
        Run.Advance(25 * Second - 1);
        REQUIRE(Run.WaveIndex() == Wave && Run.Lull() && Spawned() == Arrived[Wave]);

        // Nothing resets at the bell.
        const auto Lull = State;
        Run.Advance(1);
        REQUIRE(State.Result == Outcome::Running && Run.WaveIndex() == Wave + 1 && Spawned() > Arrived[Wave]);
        REQUIRE(State.Health == Lull.Health && State.Boards == Lull.Boards && State.SideBoards == Lull.SideBoards);
        REQUIRE(State.Loaded == Lull.Loaded && State.Reserve == Lull.Reserve && State.Planks == Lull.Planks);
        REQUIRE(State.HasShotgun && State.Shells == 4 && State.ShellReserve == 4 && State.CarriedPlank == 0);
        for (std::size_t Id = 0; Id < State.Walkers.size(); ++Id)
            if (Before.Walkers[Id].Spawned)
                REQUIRE(State.Walkers[Id].Health == Before.Walkers[Id].Health && State.Walkers[Id].Health > 0);
    }
    REQUIRE(State.ElapsedUs == Encounter::DawnUs - 1 && State.Result == Outcome::Running);
    Run.Advance(1);
    REQUIRE(State.Result == Outcome::Dawn && State.ElapsedUs == Encounter::DawnUs && State.Health == 90);
    REQUIRE(!Run.DamagePlayer(100) && !Run.AttackPlayer(0) && !Run.Drop());
    Run.Advance(Second);
    REQUIRE(State.ElapsedUs == Encounter::DawnUs && State.Result == Outcome::Dawn);
    Run.Restart();
    REQUIRE(State.Result == Outcome::Running && State.ElapsedUs == 0 && State.Health == 100 && Run.WaveIndex() == 0);
    REQUIRE(State.Planks[0] == PlankState::Staged && State.Planks[4] == PlankState::Stored && !State.HasShotgun);
    for (std::size_t Id = 0; Id < State.Walkers.size(); ++Id)
        REQUIRE(State.Walkers[Id].Spawned == (Id < 2) && State.Walkers[Id].LastHitUs == -1);
    std::puts("Siege: four bells without a reset, survivors, dawn and restart passed");
}

// Both stocks of cache planks wait beside their caches until each is taken.
void CheckCachePlanks()
{
    const Conditions Side{true, true, true, false, Entrance::Side};
    Encounter Run;
    const auto& State = Run.State();
    REQUIRE(Run.Claim(Cache::Breaker) && Run.Claim(Cache::Vestry));
    REQUIRE(Run.PickUp(4) && Run.Drop()); // One dropped away from its cache.
    Run.Advance(Encounter::WaveUs);
    REQUIRE(Run.WaveIndex() == 1 && !Run.Lull());
    for (std::size_t Id : {2U, 3U, 5U})
        REQUIRE(State.Planks[Id] == PlankState::Staged);
    REQUIRE(State.Planks[4] == PlankState::Dropped);
    REQUIRE(!Run.Claim(Cache::Breaker) && !Run.Claim(Cache::Vestry));

    // A plank staged in wave one repairs the side gate in wave two.
    const auto Opener = std::find_if(State.Walkers.begin(), State.Walkers.end(),
        [](const Walker& Enemy) { return Enemy.Health > 0 && Enemy.Door == Entrance::Side; });
    REQUIRE(Opener != State.Walkers.end());
    const int Id = static_cast<int>(Opener - State.Walkers.begin());
    for (int Hits = 0; Hits < 6; ++Hits)
    {
        REQUIRE(Run.AttackBoard(Id));
        Run.Advance(Encounter::WalkerCooldownUs);
    }
    REQUIRE(State.SideBoards[0] == 0 && Run.PickUp(3));
    Run.Advance(Encounter::RepairDurationUs, Side);
    REQUIRE(State.SideBoards[0] == 60 && State.Planks[3] == PlankState::Used);

    // The rest are still there after three more bells.
    Run.Advance(4 * Encounter::WaveUs - State.ElapsedUs);
    REQUIRE(Run.WaveIndex() == 4 && State.Planks[2] == PlankState::Staged);
    REQUIRE(State.Planks[4] == PlankState::Dropped && State.Planks[5] == PlankState::Staged && Run.PickUp(2));
    std::puts("Siege: staged and dropped cache planks across every bell passed");
}

// The HUD must know when there is nothing left to fit, and when a closed cache still has some.
void CheckPlankStock()
{
    const Conditions Work{true, true, true, false};
    Encounter Run;
    const auto& State = Run.State();
    const auto Fit = [&](int Id)
    {
        for (int Hits = 0; Hits < 6; ++Hits)
        {
            REQUIRE(Run.AttackBoard(0));
            Run.Advance(Encounter::WalkerCooldownUs);
        }
        REQUIRE(Run.PlankLeft() && Run.PickUp(Id) && Run.PlankLeft());
        Run.Advance(Encounter::RepairDurationUs - 1, Work);
        REQUIRE(State.Planks[static_cast<std::size_t>(Id)] == PlankState::Reserved && Run.PlankLeft());
        Run.Advance(1, Work);
        REQUIRE(State.Planks[static_cast<std::size_t>(Id)] == PlankState::Used);
    };
    REQUIRE(Run.PlankLeft());
    Fit(0);
    REQUIRE(Run.PickUp(1) && Run.Drop() && Run.PlankLeft()); // One on the floor still counts.
    Fit(1);
    REQUIRE(!Run.PlankLeft() && !Run.Claimed(Cache::Breaker) && !Run.Claimed(Cache::Vestry));
    REQUIRE(Run.Claim(Cache::Vestry));
    Fit(4);
    Fit(5);
    REQUIRE(!Run.PlankLeft() && !Run.Claimed(Cache::Breaker));
    REQUIRE(Run.Claim(Cache::Breaker));
    Fit(2);
    Fit(3);
    REQUIRE(!Run.PlankLeft() && Run.Claimed(Cache::Breaker) && Run.Claimed(Cache::Vestry));
    Run.Restart();
    REQUIRE(Run.PlankLeft());
    std::puts("Siege: plank stock from two staged to none passed");
}

// Repairs and shell loading are actions of the run, so a bell must not cut them short.
void CheckWorkAcrossBells()
{
    const Conditions Work{true, true, true, false};
    for (int Wave = 1; Wave < 5; ++Wave)
    {
        Encounter Run;
        const auto& State = Run.State();
        for (int Hits = 0; Hits < 6; ++Hits)
        {
            REQUIRE(Run.AttackBoard(0));
            Run.Advance(Second);
        }
        REQUIRE(State.Boards[0] == 0 && Run.PickUp(0));
        Run.Advance(Wave * Encounter::WaveUs - 1'500'000 - State.ElapsedUs);
        Run.Advance(1'500'000, Work);
        REQUIRE(Run.WaveIndex() == Wave && State.RepairUs == 1'500'000);
        Run.Advance(1'500'000, Work);
        REQUIRE(State.Boards[0] == 60 && State.FirstRepairUs == State.ElapsedUs);

        REQUIRE(Run.TakeShotgun() && Run.FireShotgun({-1, -1, -1, -1, -1, -1, -1, -1}) && Run.Claim(Cache::Vestry));
        Run.Advance(Encounter::PumpCooldownUs);
        REQUIRE(Run.Reload());
        Run.Advance(Encounter::ShellDurationUs);
        REQUIRE(State.Shells == 4 && State.ShellReserve == 3);
    }
    std::puts("Siege: repairs across each bell passed");
}

void CheckDawnDamage()
{
    // A final hit landing with dawn kills. One microsecond later never lands.
    for (int LateUs : {-1, 0, 1})
    {
        Encounter Run;
        const auto& State = Run.State();
        REQUIRE(Run.DamagePlayer(90));
        Run.Advance(Encounter::DawnUs - Encounter::WindupUs + LateUs);
        while (State.Result == Outcome::Running)
            Run.Advance(Frame, {}, {Target::Player});
        REQUIRE(State.Result == (LateUs > 0 ? Outcome::Dawn : Outcome::Dead));
        REQUIRE(State.Health == (LateUs > 0 ? 10 : 0));
        REQUIRE(State.ElapsedUs == Encounter::DawnUs + (LateUs < 0 ? LateUs : 0));
    }
    // Open doors and a full cathedral do not matter. Only health does.
    Encounter Run;
    Run.Advance(8 * Second, {}, {Target::Board, Target::Board});
    REQUIRE(Run.Breached());
    Run.Advance(Encounter::DawnUs);
    REQUIRE(Run.State().Result == Outcome::Dawn && Run.Breached());
    // Death in a later wave ends the run at once.
    Run.Restart();
    Run.Advance(3 * Encounter::WaveUs);
    REQUIRE(Run.DamagePlayer(100) && Run.State().Result == Outcome::Dead);
    Run.Advance(Encounter::DawnUs);
    REQUIRE(Run.State().Result == Outcome::Dead && Run.State().ElapsedUs == 3 * Encounter::WaveUs);
    std::puts("Siege: damage before dawn, open doors at dawn and later deaths passed");
}

// The debug start skips to a bell with fresh supplies and none of the earlier attackers.
void CheckLaterStart()
{
    constexpr int Alive[] = {2, 2, 3, 3, 5};
    for (int Wave = 0; Wave < 5; ++Wave)
    {
        Encounter Run;
        Run.Restart(PlanSiege(51), Wave);
        const auto& State = Run.State();
        REQUIRE(State.ElapsedUs == Wave * Encounter::WaveUs && Run.WaveIndex() == Wave && !Run.Lull());
        REQUIRE(State.Health == 100 && State.Loaded == 12 && State.Reserve == 24 && Run.Stamina() == 100);
        const auto Living = [&]() { return std::count_if(State.Walkers.begin(), State.Walkers.end(),
            [](const Walker& Enemy) { return Enemy.Health > 0; }); };
        REQUIRE(Living() == Alive[Wave]);
        Run.Advance(Encounter::DawnUs);
        REQUIRE(State.Result == Outcome::Dawn);
        const Count Left = Between(State, Wave * Encounter::WaveUs, Encounter::DawnUs);
        REQUIRE(Living() == Left.West + Left.Side);
    }
    Encounter Run;
    Run.Restart(PlanSiege(0), 99);
    REQUIRE(Run.WaveIndex() == 4);
    Run.Restart(PlanSiege(0), -3);
    REQUIRE(Run.WaveIndex() == 0);
    std::puts("Siege: starts at each wave passed");
}

void CheckEntranceStatus()
{
    for (auto Door : {Entrance::West, Entrance::Side})
    {
        const auto Other = Door == Entrance::West ? Entrance::Side : Entrance::West;
        Encounter Run;
        const auto& State = Run.State();
        SpawnPlan Plan{};
        Plan[0].Door = Door;
        Run.Restart(Plan);
        REQUIRE(Run.Status(Door) == DoorStatus::Boarded && State.HitUsAt(Door) == -1);
        REQUIRE(Run.AttackBoard(0) && Run.Status(Door) == DoorStatus::Attacked);
        REQUIRE(Run.Status(Other) == DoorStatus::Boarded && State.HitUsAt(Other) == -1);
        // The warning lasts between the slowest attacker's blows, then clears.
        Run.Advance(2 * Second - 1);
        REQUIRE(Run.Status(Door) == DoorStatus::Attacked);
        Run.Advance(1);
        REQUIRE(Run.Status(Door) == DoorStatus::Boarded);
        for (int Hits = 0; Hits < 11; ++Hits)
        {
            REQUIRE(Run.AttackBoard(0));
            Run.Advance(Second);
        }
        REQUIRE(Run.Status(Door) == DoorStatus::Breached && Run.Status(Other) == DoorStatus::Boarded);
        REQUIRE(State.HitUsAt(Door) == State.ElapsedUs - Second);
        Run.Advance(100 * Second);
        REQUIRE(Run.Status(Door) == DoorStatus::Breached);
    }
    std::puts("Siege: separate status for both entrances passed");
}

struct Tally
{
    EncounterState End;
    int Kills = 0;
};

// Play a whole siege. Attackers take four seconds to reach their boards and four more
// to reach the defender, who stands still and shoots one at a time, opens a cache when
// short of anything, and refits boards once the cathedral is clear.
Tally Play(std::uint32_t Seed, std::int64_t ShotEveryUs)
{
    Encounter Run;
    Run.Restart(PlanSiege(Seed));
    const auto& State = Run.State();
    Tally Result;
    std::array<std::int64_t, WalkerCount> OpenUs;
    OpenUs.fill(-1);
    auto NextShotUs = ShotEveryUs;
    while (State.Result == Outcome::Running)
    {
        Encounter::Targets Aims{};
        int Mark = -1;
        for (std::size_t Id = 0; Id < WalkerCount; ++Id)
        {
            const Walker& Enemy = State.Walkers[Id];
            if (Enemy.Health <= 0 || State.ElapsedUs < Enemy.ReleaseUs + 4 * Second)
                continue;
            if (!Run.Breached(Enemy.Door) && OpenUs[Id] < 0)
                Aims[Id] = Target::Board;
            else
            {
                if (OpenUs[Id] < 0)
                    OpenUs[Id] = State.ElapsedUs;
                if (State.ElapsedUs >= OpenUs[Id] + 4 * Second)
                    Aims[Id] = Target::Player;
            }
            if (Mark < 0)
                Mark = static_cast<int>(Id);
        }
        if (Mark >= 0 && State.ElapsedUs >= NextShotUs)
        {
            if (State.Loaded == 0)
                Run.Reload();
            else if (Run.FirePistol(Mark, Hit::Head))
            {
                NextShotUs = State.ElapsedUs + ShotEveryUs;
                Result.Kills += State.Walkers[static_cast<std::size_t>(Mark)].Health == 0;
            }
        }
        if (State.Health <= 40 || State.Loaded + State.Reserve == 0)
            Run.Claim(Run.Claimed(Cache::Breaker) ? Cache::Vestry : Cache::Breaker);
        Conditions Work;
        for (auto Door : {Entrance::Side, Entrance::West})
            if (Mark < 0 && State.BoardsAt(Door)[0] == 0)
                Work = {true, true, true, false, Door};
        for (int Plank = 0; Work.RepairHeld && State.CarriedPlank < 0 && Plank < 6; ++Plank)
            Run.PickUp(Plank);
        if (Work.RepairHeld && State.CarriedPlank < 0)
            Run.Claim(Run.Claimed(Cache::Breaker) ? Cache::Vestry : Cache::Breaker);
        Run.Advance(Frame, Work, Aims);
    }
    Result.End = State;
    return Result;
}

void CheckPowerAndTraps()
{
    Encounter Run;
    Run.Restart({Spawn(Entrance::West, EnemyKind::Brute), Spawn(Entrance::Side, EnemyKind::Runner)});
    const auto& State = Run.State();
    const Encounter::Occupants Both{true, true};
    REQUIRE(State.Kits == 2 && State.Mains == Power::On);
    REQUIRE(!Run.PlaceTrap(2, Trap::Plate) && !Run.PlaceTrap(0, Trap::None));
    REQUIRE(Run.PlaceTrap(0, Trap::Plate) && !Run.PlaceTrap(0, Trap::Snare));
    REQUIRE(State.Kits == 1 && Run.Trigger(0, {}) == Trap::None);
    Run.TripPower();
    REQUIRE(Run.Trigger(0, Both) == Trap::None);
    Run.TripPower();
    Run.ToggleDiagnostic();
    REQUIRE(State.Mains == Power::Tripped && State.Traps[0] == Trap::Plate);
    REQUIRE(State.Walkers[0].Health == 200 && State.Walkers[1].Health == 50);

    Run.HoldBreaker();
    Run.Advance(3 * Second - 1);
    Run.ReleaseBreaker();
    Run.Advance(Second);
    REQUIRE(State.Mains == Power::Tripped);
    Run.HoldBreaker();
    Run.Advance(3 * Second - Stats(EnemyKind::Brute).TellUs);
    Run.Advance(Stats(EnemyKind::Brute).TellUs, {}, {Target::Player});
    REQUIRE(State.Health == 70 && State.BreakerStartUs < 0 && State.Mains == Power::Tripped);
    Run.HoldBreaker();
    Run.Advance(3 * Second - 1);
    REQUIRE(State.Mains == Power::Tripped && Run.Trigger(0, Both) == Trap::None);
    Run.Advance(1);
    REQUIRE(State.Mains == Power::On && Run.Trigger(0, Both) == Trap::Plate);
    REQUIRE(State.Walkers[0].Health == 100 && State.Walkers[1].Health == 0);
    REQUIRE(Run.Trigger(0, Both) == Trap::None && State.Walkers[0].Health == 100);
    Run.TripPower();
    REQUIRE(State.Mains == Power::Tripped && Run.PlaceTrap(0, Trap::Plate));
    Run.HoldBreaker();
    Run.Advance(3 * Second);
    REQUIRE(Run.Trigger(0, {false, true}) == Trap::None && State.Traps[0] == Trap::Plate);
    REQUIRE(Run.Trigger(0, Both) == Trap::Plate && State.Walkers[0].Health == 0);
    REQUIRE(!Run.PlaceTrap(1, Trap::Snare));

    Run.Restart({Spawn(Entrance::West, EnemyKind::Brute), Spawn(Entrance::Side, EnemyKind::Runner)});
    Run.TripPower();
    Run.Advance(600'000, {}, {Target::Player, Target::DashRange});
    REQUIRE(State.Walkers[1].Tell.Dashing);
    REQUIRE(Run.PlaceTrap(1, Trap::Snare) && Run.Trigger(1, Both) == Trap::Snare);
    REQUIRE(!State.Walkers[1].Tell.Dashing && State.Walkers[0].Tell.Aim == Target::None);
    REQUIRE(Run.FirePistol(1, Hit::Body));
    Run.Advance(4 * Second - 1, {}, {Target::Player, Target::Player});
    REQUIRE(State.Health == 100 && !Run.CanWalkerAttack(0) && !Run.CanWalkerAttack(1));
    REQUIRE(Run.Trigger(1, Both) == Trap::None);
    Run.Advance(1);
    REQUIRE(Run.CanWalkerAttack(0) && Run.CanWalkerAttack(1));
}

void CheckFullSieges()
{
    for (auto Seed : Seeds)
    {
        const Tally Good = Play(Seed, 700'000), Again = Play(Seed, 700'000);
        REQUIRE(Good.End.Result == Outcome::Dawn && Good.End.ElapsedUs == Encounter::DawnUs);
        REQUIRE(Good.End.Health > 0 && Good.Kills == 47);
        REQUIRE(Good.End.Health == Again.End.Health && Good.Kills == Again.Kills);
        // Every plank, four of them from the caches, went into a door along the way.
        for (const PlankState Plank : Good.End.Planks)
            REQUIRE(Plank == PlankState::Used);
        REQUIRE(Good.End.Boards == Again.End.Boards && Good.End.SideBoards == Again.End.SideBoards);
        const Tally Slow = Play(Seed, 25 * Second);
        REQUIRE(Slow.End.Result == Outcome::Dead && Slow.End.Health == 0 && Slow.End.ElapsedUs < Encounter::DawnUs);
        std::printf("Siege: seed %u reached dawn with %d health and %d kills, a slow defender fell at %.1f s\n",
            Seed, Good.End.Health, Good.Kills, static_cast<double>(Slow.End.ElapsedUs) / 1e6);
    }
}
}

int main()
{
    CheckPowerAndTraps();
    CheckSchedule();
    CheckTransitions();
    CheckCachePlanks();
    CheckPlankStock();
    CheckWorkAcrossBells();
    CheckDawnDamage();
    CheckLaterStart();
    CheckEntranceStatus();
    CheckFullSieges();
}
