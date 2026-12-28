#include "Encounter.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>

namespace
{
using namespace Zomb;

// Keep checks and the actions they exercise active in release builds.
#define VERIFY_DRILL(...) do { if (!(__VA_ARGS__)) { \
    std::fprintf(stderr, "%s line %d failed: %s\n", __func__, __LINE__, #__VA_ARGS__); \
    return false; \
} } while (false)

constexpr std::int64_t Second = 1'000'000;
constexpr auto LongFrame = (std::numeric_limits<std::int64_t>::max)();
constexpr Conditions Working{true, true, true, false};
constexpr Conditions Sprinting{false, false, false, true};

bool FreshRun(const Encounter& Game)
{
    const auto& S = Game.State();
    VERIFY_DRILL(S.Result == Outcome::Running && S.ElapsedUs == 0);
    VERIFY_DRILL(S.Health == 100 && S.LastDamageUs == -1 && Game.Stamina() == 100);
    VERIFY_DRILL(S.Equipped == Weapon::Pistol && S.Loaded == 12 && S.Reserve == 24);
    VERIFY_DRILL(S.NextAttackUs == 0 && S.ReloadUntilUs == 0);
    VERIFY_DRILL(!S.HasShotgun && S.Shells == 0 && S.ShellReserve == 0);
    VERIFY_DRILL(S.Boards[0] == 60 && S.Boards[1] == 60 && !Game.Breached());
    VERIFY_DRILL(S.CarriedPlank == -1 && S.RepairUs == 0 && S.FirstRepairUs == -1);
    VERIFY_DRILL(!Game.Claimed(Cache::Breaker) && !Game.Claimed(Cache::Vestry));
    VERIFY_DRILL(Game.CanSprint());
    for (std::size_t Id = 0; Id < S.Walkers.size(); ++Id)
    {
        const auto& Enemy = S.Walkers[Id];
        VERIFY_DRILL(Enemy.Spawned == (Id < 2) && Enemy.Health == (Id < 2 ? 50 : 0));
        VERIFY_DRILL(Enemy.LastDamage == 0 && Enemy.LastHitUs == -1);
        VERIFY_DRILL(Enemy.StaggerUntilUs == 0 && Enemy.NextAttackUs == 0);
    }
    for (std::size_t Id = 0; Id < S.Planks.size(); ++Id)
        VERIFY_DRILL(S.Planks[Id] == (Id < 2 ? PlankState::Staged : PlankState::Stored));
    return true;
}

bool WaveAndLull()
{
    Encounter Game;
    const auto& S = Game.State();
    VERIFY_DRILL(FreshRun(Game));
    VERIFY_DRILL(!Game.AttackPlayer(-1) && !Game.AttackBoard(47));
    VERIFY_DRILL(!Game.FirePistol(2, Hit::Body) && !Game.AttackPlayer(2));
    VERIFY_DRILL(Game.FirePistol(0, Hit::Head));
    for (std::size_t First : {2U, 4U})
    {
        Game.Advance(30 * Second - 1);
        VERIFY_DRILL(!S.Walkers[First].Spawned && !S.Walkers[First + 1].Spawned);
        Game.Advance(1);
        for (std::size_t Id : {First, First + 1})
        {
            VERIFY_DRILL(S.Walkers[Id].Spawned && S.Walkers[Id].Health == 50);
            VERIFY_DRILL(S.Walkers[Id].NextAttackUs == S.ElapsedUs && Game.CanWalkerAttack(static_cast<int>(Id)));
        }
    }
    Game.Advance(30 * Second);
    VERIFY_DRILL(S.ElapsedUs == Encounter::AssaultUs && S.Result == Outcome::Running);
    VERIFY_DRILL(S.Walkers[0].Spawned && S.Walkers[0].Health == 0 && !Game.AttackBoard(0));
    VERIFY_DRILL(Game.AttackPlayer(5) && S.Health == 90 && S.LastDamageUs == 90 * Second);
    Game.Advance(25 * Second - 1);
    VERIFY_DRILL(S.Result == Outcome::Running && Game.AttackBoard(5));
    Game.Advance(1, Working); // No plank, no missing board.
    VERIFY_DRILL(S.Result == Outcome::Running && S.ElapsedUs == 115 * Second);
    VERIFY_DRILL(S.Health == 90 && S.Loaded == 11 && S.Boards[0] == 50);
    return true;
}

// Resolve two impacts per second from the opening pair. The caller supplies
// reach and target decisions, as it would for each attack tell in the world.
bool BreakBoards(Encounter& Game, int Hits = 12)
{
    for (int Index = 0; Index < Hits; ++Index)
    {
        if (Index > 0 && Index % 2 == 0)
        {
            Game.Advance(Encounter::WalkerCooldownUs - 1);
            VERIFY_DRILL(!Game.CanWalkerAttack(0) && !Game.CanWalkerAttack(1));
            Game.Advance(1);
        }
        const int Id = Index % 2;
        VERIFY_DRILL(Game.AttackBoard(Id) && !Game.AttackPlayer(Id) && !Game.AttackBoard(Id));
        const auto& Boards = Game.State().Boards;
        VERIFY_DRILL(Boards[0] == (Index < 6 ? 50 - Index * 10 : 0));
        VERIFY_DRILL(Boards[1] == (Index < 6 ? 60 : 110 - Index * 10));
        VERIFY_DRILL(Game.Breached() == (Index == 11));
    }
    return true;
}

bool ScriptedDrill()
{
    Encounter Game;
    const auto& S = Game.State();
    VERIFY_DRILL(BreakBoards(Game));
    VERIFY_DRILL(Game.FirePistol(0, Hit::Head));
    Game.Advance(4 * Second, Sprinting);
    VERIFY_DRILL(Game.Stamina() == 20 && !Game.AttackBoard(1) && Game.AttackPlayer(1));
    VERIFY_DRILL(Game.Claim(Cache::Breaker) && Game.PickUp(2) && !Game.CanSprint());
    Game.Advance(55 * Second, Sprinting);
    VERIFY_DRILL(Game.Stamina() == 100 && S.Health == 100 && Game.Breached());
    VERIFY_DRILL(Game.Equip(Weapon::Axe) && !Game.SwingAxe(1));
    VERIFY_DRILL(Game.Drop() && Game.SwingAxe(1) && S.Walkers[1].Health == 0);
    VERIFY_DRILL(Game.Equip(Weapon::Pistol));
    for (int Id = 2; Id < 6; ++Id)
    {
        Game.Advance(Second);
        VERIFY_DRILL(Game.FirePistol(Id, Hit::Head));
    }
    VERIFY_DRILL(Game.PickUp(2));
    Game.Advance(97 * Second - S.ElapsedUs);
    Game.Advance(3 * Second, Working);
    VERIFY_DRILL(S.FirstRepairUs == 100 * Second && S.Result == Outcome::Running);
    VERIFY_DRILL(S.Boards[0] == 0 && S.Boards[1] == 60 && !Game.Breached());
    VERIFY_DRILL(S.CarriedPlank == -1 && S.Planks[2] == PlankState::Used && !Game.PickUp(2));
    VERIFY_DRILL(S.Planks[3] == PlankState::Staged && Game.PickUp(3));
    Game.Advance(3 * Second, Working);
    VERIFY_DRILL(S.Boards[0] == 60 && S.Boards[1] == 60 && S.FirstRepairUs == 100 * Second);
    VERIFY_DRILL(!Game.Claim(Cache::Breaker) && Game.PickUp(0));
    Game.Advance(LongFrame, Working);
    VERIFY_DRILL(S.Result == Outcome::Dawn && S.ElapsedUs == Encounter::DawnUs);
    VERIFY_DRILL(S.Planks[0] == PlankState::Carried && S.FirstRepairUs == 100 * Second);
    VERIFY_DRILL(!Game.Drop() && !Game.DamagePlayer(100) && !Game.Claim(Cache::Vestry));
    Game.Restart();
    return FreshRun(Game);
}

// Dawn freezes the run. Work finished by then counts, and one long frame agrees with short ones.
bool RepairAtDawn()
{
    constexpr auto Dawn = Encounter::DawnUs;
    for (int Offset : {-1, 0, 1})
    {
        Encounter Game;
        const auto& S = Game.State();
        VERIFY_DRILL(BreakBoards(Game) && Game.PickUp(0));
        Game.Advance(Dawn - 3 * Second + Offset - S.ElapsedUs);
        Encounter Oversized = Game;
        Oversized.Advance(LongFrame, Working);
        Game.Advance(3 * Second - 2, Working);
        VERIFY_DRILL(S.Result == Outcome::Running && S.FirstRepairUs == -1);
        VERIFY_DRILL(S.Planks[0] == PlankState::Reserved && S.RepairUs == 3 * Second - 2);
        Game.Advance(2, Working);
        if (Offset < 0)
        {
            VERIFY_DRILL(S.Result == Outcome::Running && S.FirstRepairUs == Dawn - 1);
            Game.Advance(1);
        }
        const auto& Big = Oversized.State();
        VERIFY_DRILL(S.Result == Outcome::Dawn && S.ElapsedUs == Dawn && S.RepairUs == 0);
        VERIFY_DRILL(S.FirstRepairUs == (Offset <= 0 ? Dawn + Offset : -1));
        VERIFY_DRILL(S.Planks[0] == (Offset <= 0 ? PlankState::Used : PlankState::Carried));
        VERIFY_DRILL(Game.Breached() == (Offset > 0));
        VERIFY_DRILL(Big.ElapsedUs == S.ElapsedUs && Big.Result == S.Result);
        VERIFY_DRILL(Big.FirstRepairUs == S.FirstRepairUs && Big.Boards == S.Boards);
        VERIFY_DRILL(Big.Planks == S.Planks && Big.CarriedPlank == S.CarriedPlank);
        Game.Advance(Second, Working);
        VERIFY_DRILL(S.ElapsedUs == Dawn && S.Result == Big.Result && S.Planks == Big.Planks);
        VERIFY_DRILL(!Game.DamagePlayer(100) && !Game.Drop() && !Game.CanSprint());
        Game.Restart();
        VERIFY_DRILL(FreshRun(Game));
    }
    return true;
}

bool Interruptions()
{
    Encounter Game;
    const auto& S = Game.State();
    VERIFY_DRILL(BreakBoards(Game, 7) && Game.PickUp(1));
    for (const auto Lost : {Conditions{false, true, true}, Conditions{true, false, true},
                            Conditions{true, true, false}})
    {
        Game.Advance(3 * Second - 1, Working);
        VERIFY_DRILL(S.Planks[1] == PlankState::Reserved);
        Game.Advance(1, Lost);
        VERIFY_DRILL(S.RepairUs == 0 && S.Planks[1] == PlankState::Carried && S.FirstRepairUs == -1);
        VERIFY_DRILL(S.Boards[0] == 0 && S.Boards[1] == 50);
    }
    Game.Advance(0, Working);
    Game.Advance(-1);
    VERIFY_DRILL(S.Planks[1] == PlankState::Reserved && !Game.FirePistol(-1, Hit::Miss));
    Game.Advance(0);
    VERIFY_DRILL(Game.FirePistol(-1, Hit::Miss) && Game.Reload());
    Game.Advance(2 * Second, Working);
    VERIFY_DRILL(S.ReloadUntilUs == 0 && S.Loaded == 11 && S.Reserve == 24 && !Game.Reload());
    VERIFY_DRILL(!Game.DamagePlayer(0) && !Game.DamagePlayer(-1) && S.RepairUs == 2 * Second);
    Encounter BoardHit = Game;
    VERIFY_DRILL(BoardHit.AttackBoard(0) && BoardHit.State().Boards[1] == 40);
    VERIFY_DRILL(BoardHit.State().RepairUs == 0 && BoardHit.State().Planks[1] == PlankState::Carried);
    VERIFY_DRILL(Game.AttackPlayer(1) && S.Planks[1] == PlankState::Carried && S.RepairUs == 0);
    Game.Advance(3 * Second - 1, Working);
    VERIFY_DRILL(Game.Drop() && S.Planks[1] == PlankState::Dropped && S.RepairUs == 0);
    VERIFY_DRILL(Game.PickUp(1));
    Game.Advance(1, Working);
    VERIFY_DRILL(S.FirstRepairUs == -1 && S.RepairUs == 1);
    Game.Advance(3 * Second - 1, Working);
    VERIFY_DRILL(S.Boards[0] == 60 && S.Boards[1] == 50 && S.Planks[1] == PlankState::Used);
    VERIFY_DRILL(Game.AttackBoard(1) && S.Boards[0] == 50 && Game.PickUp(0));
    Game.Advance(3 * Second, Working);
    VERIFY_DRILL(S.Boards[0] == 50 && S.Planks[0] == PlankState::Carried);
    return true;
}

bool DamagePriorityAndRestart()
{
    Encounter Game;
    const auto& S = Game.State();
    VERIFY_DRILL(BreakBoards(Game) && Game.PickUp(0));
    Game.Advance(Encounter::DawnUs - 3 * Second - S.ElapsedUs);
    Game.Advance(3 * Second - 1, Working);
    Encounter Lethal = Game;
    Encounter Occupied = Game;
    Occupied.Advance(1, {true, true, false});
    VERIFY_DRILL(Occupied.State().Result == Outcome::Dawn && Occupied.Breached());
    VERIFY_DRILL(Occupied.State().Planks[0] == PlankState::Carried);
    VERIFY_DRILL(!Game.AttackBoard(0) && S.RepairUs == 3 * Second - 1);
    VERIFY_DRILL(Game.AttackPlayer(0));
    Game.Advance(1, Working);
    VERIFY_DRILL(S.Result == Outcome::Dawn && Game.Breached() && S.Planks[0] == PlankState::Carried);
    VERIFY_DRILL(Lethal.DamagePlayer(100));
    Lethal.Advance(1, Working);
    VERIFY_DRILL(Lethal.State().Result == Outcome::Dead && Lethal.State().Health == 0);
    VERIFY_DRILL(Lethal.State().ElapsedUs == Encounter::DawnUs - 1 && Lethal.State().FirstRepairUs == -1);
    VERIFY_DRILL(Lethal.State().Planks[0] == PlankState::Carried && !Lethal.Drop());
    Game.Restart();
    VERIFY_DRILL(BreakBoards(Game) && Game.PickUp(1));
    Game.Advance(3 * Second, Working);
    const auto CompletedUs = S.ElapsedUs;
    VERIFY_DRILL(S.FirstRepairUs == CompletedUs);
    for (int Hits = 0; Hits < 6; ++Hits)
    {
        VERIFY_DRILL(Game.AttackBoard(0));
        Game.Advance(Second);
    }
    VERIFY_DRILL(Game.Breached());
    Encounter Survives = Game;
    Survives.Advance(LongFrame);
    VERIFY_DRILL(Survives.State().Result == Outcome::Dawn && Survives.State().FirstRepairUs == CompletedUs);
    VERIFY_DRILL(Game.Claim(Cache::Vestry) && Game.PickUp(4));
    Game.Advance(Second, Working);
    Encounter Interrupted = Game;
    Interrupted.Restart();
    VERIFY_DRILL(FreshRun(Interrupted));
    VERIFY_DRILL(Game.DamagePlayer((std::numeric_limits<int>::max)()));
    VERIFY_DRILL(S.Result == Outcome::Dead && S.Health == 0 && S.FirstRepairUs == CompletedUs);
    VERIFY_DRILL(!Game.Equip(Weapon::Axe) && !Game.FirePistol(1, Hit::Head) && !Game.CanSprint());
    VERIFY_DRILL(!Game.AttackPlayer(1) && !Game.Claim(Cache::Breaker) && !Game.DamagePlayer(1));
    Game.Restart();
    return FreshRun(Game);
}

bool StagedStock()
{
    Encounter Game;
    const auto& S = Game.State();
    VERIFY_DRILL(!Game.Drop() && !Game.PickUp(-1) && !Game.PickUp(6) && !Game.PickUp(2));
    VERIFY_DRILL(!Game.Claim(static_cast<Cache>(99)) && !Game.Claimed(static_cast<Cache>(99)));
    VERIFY_DRILL(Game.PickUp(0) && !Game.PickUp(0) && !Game.PickUp(1));
    VERIFY_DRILL(Game.Claim(Cache::Breaker) && Game.Claim(Cache::Vestry));
    VERIFY_DRILL(S.Reserve == 48 && S.CarriedPlank == 0);
    VERIFY_DRILL(!Game.Claim(Cache::Breaker) && !Game.Claim(Cache::Vestry) && S.Reserve == 48);
    for (std::size_t Id = 1; Id < S.Planks.size(); ++Id)
        VERIFY_DRILL(S.Planks[Id] == PlankState::Staged && !Game.PickUp(static_cast<int>(Id)));
    VERIFY_DRILL(Game.Drop() && Game.PickUp(5) && Game.FirePistol(0, Hit::Body));
    Game.Advance(93 * Second, Working);
    VERIFY_DRILL(S.Planks[0] == PlankState::Dropped && S.Planks[4] == PlankState::Staged);
    VERIFY_DRILL(S.Planks[5] == PlankState::Carried && S.RepairUs == 0 && S.FirstRepairUs == -1);
    VERIFY_DRILL(Game.Drop() && Game.PickUp(0) && S.Planks[5] == PlankState::Dropped);
    return true;
}

bool PistolAndReload()
{
    Encounter Game;
    const auto& S = Game.State();
    VERIFY_DRILL(!Game.Reload() && !Game.SwingAxe(0) && !Game.Equip(static_cast<Weapon>(99)));
    VERIFY_DRILL(!Game.FirePistol(0, Hit::Miss) && !Game.FirePistol(-1, Hit::Body));
    VERIFY_DRILL(!Game.FirePistol(0, static_cast<Hit>(99)) && S.Loaded == 12);
    VERIFY_DRILL(Game.FirePistol(0, Hit::Body) && S.Walkers[0].Health == 25);
    VERIFY_DRILL(S.Walkers[0].LastDamage == 25 && S.Walkers[0].LastHitUs == 0);
    VERIFY_DRILL(!Game.CanWalkerAttack(0) && Game.CanWalkerAttack(1));
    Game.Advance(S.Walkers[0].StaggerUntilUs);
    VERIFY_DRILL(Game.CanWalkerAttack(0));
    Game.Advance(Encounter::PistolCooldownUs - S.ElapsedUs - 1);
    VERIFY_DRILL(!Game.FirePistol(0, Hit::Body) && S.Loaded == 11);
    Game.Advance(1);
    VERIFY_DRILL(Game.FirePistol(0, Hit::Body) && S.Walkers[0].Health == 0);
    Game.Advance(Encounter::PistolCooldownUs);
    VERIFY_DRILL(!Game.FirePistol(0, Hit::Head) && Game.FirePistol(1, Hit::Head));
    VERIFY_DRILL(S.Walkers[1].Health == 0 && S.Walkers[1].LastDamage == 50);
    VERIFY_DRILL(Game.Reload() && !Game.Reload());
    Game.Advance(Encounter::ReloadDurationUs - 1);
    VERIFY_DRILL(S.Loaded == 9 && S.Reserve == 24 && !Game.FirePistol(-1, Hit::Miss));
    VERIFY_DRILL(Game.Equip(Weapon::Axe) && !Game.Reload() && Game.Equip(Weapon::Pistol));
    Game.Advance(1);
    VERIFY_DRILL(S.Loaded == 9 && S.Reserve == 24 && Game.Reload());
    Game.Advance(Encounter::ReloadDurationUs);
    VERIFY_DRILL(S.Loaded == 12 && S.Reserve == 21 && S.ReloadUntilUs == 0);
    for (int Shot = 0; Shot < 33; ++Shot)
    {
        if (S.Loaded == 0)
        {
            VERIFY_DRILL(!Game.FirePistol(-1, Hit::Miss) && Game.Reload());
            Game.Advance(Encounter::ReloadDurationUs);
        }
        VERIFY_DRILL(Game.FirePistol(-1, Hit::Miss));
        Game.Advance(Encounter::PistolCooldownUs);
    }
    VERIFY_DRILL(S.Loaded == 0 && S.Reserve == 0 && !Game.Reload() && !Game.FirePistol(-1, Hit::Miss));
    VERIFY_DRILL(Game.Claim(Cache::Breaker) && Game.Reload());
    Game.Restart();
    return FreshRun(Game);
}

constexpr Pellets AllMiss{-1, -1, -1, -1, -1, -1, -1, -1};

bool ShotgunBlast()
{
    Encounter Game;
    const auto& S = Game.State();
    VERIFY_DRILL(!Game.Equip(Weapon::Shotgun) && !Game.FireShotgun(AllMiss) && S.Equipped == Weapon::Pistol);
    VERIFY_DRILL(Game.TakeShotgun() && !Game.TakeShotgun());
    VERIFY_DRILL(S.Equipped == Weapon::Shotgun && S.Shells == 4 && S.ShellReserve == 0 && S.Loaded == 12);
    VERIFY_DRILL(!Game.FirePistol(0, Hit::Head) && !Game.Reload());

    // Walker 2 has not arrived. One bad pellet rejects the shot and keeps the shell.
    VERIFY_DRILL(!Game.FireShotgun({0, 0, 0, 0, 0, 0, 0, 2}) && !Game.FireShotgun({-2, 0, 0, 0, 0, 0, 0, 0}));
    VERIFY_DRILL(S.Shells == 4 && S.Walkers[0].Health == 50);
    VERIFY_DRILL(Game.FireShotgun({0, 1, 1, 1, 1, -1, -1, -1}));
    VERIFY_DRILL(S.Walkers[0].Health == 25 && S.Walkers[0].LastDamage == 25);
    VERIFY_DRILL(S.Walkers[1].Health == 0 && S.Walkers[1].LastDamage == 100);
    VERIFY_DRILL(S.Shells == 3 && !Game.CanWalkerAttack(0));

    Game.Advance(Encounter::PumpCooldownUs - 1);
    VERIFY_DRILL(!Game.FireShotgun(AllMiss) && S.Shells == 3);
    Game.Advance(1);
    VERIFY_DRILL(Game.FireShotgun(AllMiss) && S.Shells == 2 && S.Walkers[0].Health == 25);
    Game.Advance(Encounter::PumpCooldownUs);

    // The pump needs both hands, like the axe.
    VERIFY_DRILL(Game.PickUp(0) && !Game.FireShotgun(AllMiss) && Game.Drop() && Game.FireShotgun(AllMiss));

    // Taking it with full hands keeps the pistol ready.
    Game.Restart();
    VERIFY_DRILL(FreshRun(Game) && Game.PickUp(0) && Game.TakeShotgun());
    VERIFY_DRILL(S.Equipped == Weapon::Pistol && Game.FirePistol(-1, Hit::Miss));
    VERIFY_DRILL(Game.DamagePlayer(100) && !Game.Equip(Weapon::Shotgun));
    Game.Restart();
    VERIFY_DRILL(Game.DamagePlayer(100) && !Game.TakeShotgun());
    return true;
}

bool ShotgunAgainstSpecials()
{
    Encounter Game;
    Game.Restart({Spawn(Entrance::West, EnemyKind::Runner), Spawn(Entrance::West, EnemyKind::Brute)});
    const auto& Runner = Game.State().Walkers[0];
    const auto& Brute = Game.State().Walkers[1];
    VERIFY_DRILL(Game.TakeShotgun());

    // Both have started their attacks, and the runner is already charging.
    Game.Advance(700'000, {}, {Target::DashRange, Target::Player});
    VERIFY_DRILL(Runner.Tell.Dashing && Brute.Tell.Aim == Target::Player);
    const auto SlamUs = Brute.Tell.DueUs;

    // Seven pellets leave the brute standing, with its slam and the charge beside it intact.
    VERIFY_DRILL(Game.FireShotgun({1, 1, 1, 1, 1, 1, 1, -1}));
    VERIFY_DRILL(Brute.Health == 25 && Brute.LastDamage == 175 && Brute.StaggerUntilUs == 0);
    VERIFY_DRILL(Brute.Tell.Aim == Target::Player && Brute.Tell.DueUs == SlamUs && Runner.Tell.Dashing);
    Game.Advance(SlamUs - Game.State().ElapsedUs, {}, {Target::None, Target::Player});
    VERIFY_DRILL(Game.State().Health == 70 && Brute.LastAttackUs == SlamUs);

    // One pellet stops a charge, and the runner survives it.
    Game.Restart({Spawn(Entrance::West, EnemyKind::Runner)});
    VERIFY_DRILL(Game.TakeShotgun());
    Game.Advance(700'000, {}, {Target::DashRange});
    VERIFY_DRILL(Runner.Tell.Dashing && Game.FireShotgun({0, -1, -1, -1, -1, -1, -1, -1}));
    VERIFY_DRILL(Runner.Health == 25 && Runner.Tell.Aim == Target::None && !Runner.Tell.Dashing);
    Game.Advance(199'999, {}, {Target::Player});
    VERIFY_DRILL(Game.State().Health == 100 && !Game.CanWalkerAttack(0));

    // A full blast fells a fresh brute.
    Game.Restart({Spawn(Entrance::West, EnemyKind::Brute)});
    VERIFY_DRILL(Game.TakeShotgun() && Game.FireShotgun({0, 0, 0, 0, 0, 0, 0, 0}));
    VERIFY_DRILL(Game.State().Walkers[0].Health == 0 && Game.State().Walkers[0].LastDamage == 200);
    return true;
}

// Every blast fills the whole circle, however the pattern is turned.
bool RoundPelletSpread()
{
    for (const double Roll : {0.0, 0.7, 2.0, 3.9, 6.28})
    {
        const auto Spread = PelletSpread(Roll);
        double Nearest = 1, Farthest = 0, Right = 0, Left = 0, Up = 0, Down = 0;
        int Inner = 0;
        for (std::size_t I = 0; I < Spread.size(); ++I)
        {
            const double Out = std::hypot(Spread[I].Right, Spread[I].Up);
            Nearest = std::min(Nearest, Out);
            Farthest = std::max(Farthest, Out);
            Inner += Out < 0.6;
            Right = std::max(Right, Spread[I].Right);
            Left = std::min(Left, Spread[I].Right);
            Up = std::max(Up, Spread[I].Up);
            Down = std::min(Down, Spread[I].Up);
            for (std::size_t J = 0; J < I; ++J)
                VERIFY_DRILL(std::hypot(Spread[I].Right - Spread[J].Right, Spread[I].Up - Spread[J].Up) > 0.35);
        }
        VERIFY_DRILL(Nearest == 0 && Farthest > 0.999 && Farthest < 1.001 && Inner >= 2 && Inner <= 4);
        VERIFY_DRILL(Right > 0.5 && Left < -0.5 && Up > 0.5 && Down < -0.5);
    }
    return true;
}

// Empties the tube with four shells in reserve.
bool EmptyShotgun(Encounter& Game)
{
    VERIFY_DRILL(Game.Claim(Cache::Vestry) && Game.TakeShotgun() && Game.State().ShellReserve == 4);
    for (int Shot = 0; Shot < 4; ++Shot)
    {
        VERIFY_DRILL(Game.FireShotgun(AllMiss));
        Game.Advance(Encounter::PumpCooldownUs);
    }
    VERIFY_DRILL(Game.State().Shells == 0 && !Game.FireShotgun(AllMiss));
    return true;
}

bool InterruptedShellReload()
{
    constexpr auto ShellUs = Encounter::ShellDurationUs;
    Encounter Game;
    const auto& S = Game.State();
    VERIFY_DRILL(EmptyShotgun(Game) && Game.Reload() && !Game.Reload());
    const auto Has = [&S](int Shells, int Reserve) { return S.Shells == Shells && S.ShellReserve == Reserve; };

    // Shells commit one at a time. An empty gun cannot cut its reload short.
    Game.Advance(ShellUs - 1);
    VERIFY_DRILL(Has(0, 4) && !Game.FireShotgun(AllMiss) && S.ReloadUntilUs != 0);
    Game.Advance(1);
    VERIFY_DRILL(Has(1, 3) && S.ReloadUntilUs == S.ElapsedUs + ShellUs);
    Game.Advance(ShellUs);
    VERIFY_DRILL(Has(2, 2));

    // Firing, switching, or taking a plank keeps loaded shells and returns the one in hand.
    Game.Advance(ShellUs - 1);
    Encounter Fired = Game, Switched = Game, Carried = Game, Hurt = Game, Untouched = Game;
    for (auto* Other : {&Fired, &Switched, &Carried})
    {
        const auto& O = Other->State();
        const bool bFired = Other == &Fired;
        VERIFY_DRILL(bFired ? Other->FireShotgun(AllMiss) :
            Other == &Switched ? Other->Equip(Weapon::Axe) : Other->PickUp(0));
        VERIFY_DRILL(O.ReloadUntilUs == 0 && O.Shells == (bFired ? 1 : 2) && O.ShellReserve == 2);
        Other->Advance(10 * Second);
        VERIFY_DRILL(O.Shells == (bFired ? 1 : 2) && O.ShellReserve == 2);
        if (Other != &Fired)
            VERIFY_DRILL(!Other->Reload());
        VERIFY_DRILL(Other != &Carried || Other->Drop());
        VERIFY_DRILL(Other->Equip(Weapon::Shotgun) && Other->Reload());
        Other->Advance(ShellUs - 1);
        VERIFY_DRILL(O.Shells == (bFired ? 1 : 2)); // A restart owes the full time.
        Other->Advance(10 * Second);
        VERIFY_DRILL(O.Shells == (bFired ? 3 : 4) && O.ShellReserve == 0 && O.ReloadUntilUs == 0);
    }

    VERIFY_DRILL(Hurt.DamagePlayer(10) && Hurt.State().ReloadUntilUs != 0);
    VERIFY_DRILL(Hurt.DamagePlayer(100));
    Hurt.Advance(10 * Second);
    VERIFY_DRILL(Hurt.State().Shells == 2 && Hurt.State().ShellReserve == 2);

    // One long frame loads what small steps would, and stops at a full tube.
    VERIFY_DRILL(Untouched.Claim(Cache::Breaker));
    Encounter Stepped = Untouched;
    Untouched.Advance(10 * Second);
    for (int Step = 0; Step < 1000; ++Step)
        Stepped.Advance(Second / 100);
    for (const auto* Done : {&Untouched, &Stepped})
        VERIFY_DRILL(Done->State().Shells == 4 && Done->State().ShellReserve == 4 && Done->State().ReloadUntilUs == 0);
    VERIFY_DRILL(!Untouched.Reload());
    Game.Restart();
    return FreshRun(Game);
}

bool CacheClaims()
{
    for (const Cache First : {Cache::Breaker, Cache::Vestry})
    {
        const Cache Other = First == Cache::Breaker ? Cache::Vestry : Cache::Breaker;
        const std::size_t Plank = First == Cache::Breaker ? 2 : 4;
        Encounter Game;
        const auto& S = Game.State();
        VERIFY_DRILL(Game.DamagePlayer(50) && Game.Claim(First));
        VERIFY_DRILL(S.Reserve == 36 && S.ShellReserve == 4 && S.Health == 80);
        VERIFY_DRILL(Game.PickUp(static_cast<int>(Plank)) && S.Planks[Plank + 1] == PlankState::Staged);

        // Taking or moving a plank never reopens the cache.
        const auto Once = S;
        for (int Try = 0; Try < 3; ++Try)
            VERIFY_DRILL(!Game.Claim(First));
        VERIFY_DRILL(S.Reserve == Once.Reserve && S.ShellReserve == Once.ShellReserve
            && S.Health == Once.Health && S.Planks == Once.Planks);
        VERIFY_DRILL(Game.Drop() && !Game.Claim(First) && S.Planks[Plank] == PlankState::Dropped);

        // The other cache is separate. Its dressing stops at full health.
        VERIFY_DRILL(!Game.Claimed(Other) && Game.Claim(Other) && !Game.Claim(Other));
        VERIFY_DRILL(S.Reserve == 48 && S.ShellReserve == 8 && S.Health == 100);

        // Nothing resets at a lull, at the bell that ends it, or at dawn.
        const auto Stock = S.Planks;
        for (const auto Until : {Encounter::AssaultUs, Encounter::WaveUs, 2 * Encounter::WaveUs, Encounter::DawnUs})
        {
            Game.Advance(Until - S.ElapsedUs);
            VERIFY_DRILL(S.ElapsedUs == Until && S.Planks == Stock && !Game.Claim(First) && !Game.Claim(Other));
            VERIFY_DRILL(S.Reserve == 48 && S.ShellReserve == 8 && S.Health == 100);
        }
        Game.Restart();
        VERIFY_DRILL(FreshRun(Game));
    }
    return true;
}

bool AxeAndStamina()
{
    Encounter Game;
    const auto& S = Game.State();
    VERIFY_DRILL(Game.Equip(Weapon::Axe) && !Game.SwingAxe(47) && !Game.SwingAxe(-2));
    VERIFY_DRILL(Game.SwingAxe(0) && Game.Stamina() == 75 && S.Walkers[0].Health == 0);
    VERIFY_DRILL(S.Walkers[0].LastDamage == 50 && S.Walkers[0].StaggerUntilUs > 0);
    VERIFY_DRILL(Game.Equip(Weapon::Pistol) && !Game.FirePistol(-1, Hit::Miss));
    VERIFY_DRILL(Game.Equip(Weapon::Axe));
    Game.Advance(Encounter::AxeCooldownUs - 1);
    VERIFY_DRILL(!Game.SwingAxe(1));
    Game.Advance(1);
    VERIFY_DRILL(!Game.SwingAxe(0) && Game.SwingAxe(-1) && S.Walkers[1].Health == 50);
    Game.Advance(5 * Second, Sprinting);
    VERIFY_DRILL(Game.Stamina() == 0 && !Game.CanSprint() && !Game.SwingAxe(1));
    Game.Advance(1'249'999);
    VERIFY_DRILL(Game.Stamina() < 25 && !Game.SwingAxe(1));
    Game.Advance(1);
    VERIFY_DRILL(Game.Stamina() == 25 && Game.SwingAxe(1) && Game.Stamina() == 0);
    Game.Advance(Second);
    VERIFY_DRILL(Game.Stamina() == 20 && Game.CanSprint());
    Game.Restart();
    VERIFY_DRILL(BreakBoards(Game) && Game.PickUp(0));
    Encounter Split = Game;
    constexpr Conditions WorkAndSprint{true, true, true, true};
    Game.Advance(5 * Second, WorkAndSprint);
    Split.Advance(3 * Second, WorkAndSprint);
    Split.Advance(2 * Second, WorkAndSprint);
    VERIFY_DRILL(Game.Stamina() == 60 && Game.Stamina() == Split.Stamina());
    VERIFY_DRILL(S.FirstRepairUs == 8 * Second && Split.State().FirstRepairUs == S.FirstRepairUs);
    return true;
}
}

int main()
{
    if (!WaveAndLull() || !ScriptedDrill() || !RepairAtDawn() || !Interruptions()
        || !DamagePriorityAndRestart() || !StagedStock() || !PistolAndReload() || !ShotgunBlast()
        || !ShotgunAgainstSpecials() || !RoundPelletSpread() || !InterruptedShellReload() || !CacheClaims() || !AxeAndStamina())
        return 1;
    std::puts("Encounter passed: wave, combat, shotgun, stamina, stock, caches, repair at 100 s and at dawn, death and restart.");
    return 0;
}
