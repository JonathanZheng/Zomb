#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace Zomb
{
enum class Power { On, DiagnosticOff, Tripped };
enum class Trap { None, Snare, Plate };
enum class Outcome { Running, Dawn, Dead };
enum class Weapon { Pistol, Axe, Shotgun };
enum class Cache { Breaker, Vestry };
enum class Hit { Miss, Body, Head };
enum class PlankState { Stored, Staged, Carried, Dropped, Reserved, Used };
enum class Entrance { West, Side };
enum class DoorStatus { Boarded, Attacked, Breached };
enum class Target { None, Board, Player, DashRange };
enum class EnemyKind { Walker, Runner, Brute };

// The table in docs/game.md. Every wave uses the west doors.
struct Wave
{
    int Walkers, Runners, Brutes;
    bool SideGate, PowerTrips;
};
inline constexpr std::array<Wave, 5> Waves{{
    {6, 0, 0, false, false},
    {6, 2, 0, true, false},
    {7, 3, 0, true, true},
    {6, 2, 1, true, false},
    {8, 4, 2, true, true},
}};

// Everyone who attacks during the siege, in order of arrival.
inline constexpr std::size_t WalkerCount = []
{
    int Sum = 0;
    for (const Wave& Now : Waves)
        Sum += Now.Walkers + Now.Runners + Now.Brutes;
    return static_cast<std::size_t>(Sum);
}();

struct Spawn
{
    Entrance Door;
    EnemyKind Kind;
    constexpr Spawn(Entrance At = Entrance::West, EnemyKind Type = EnemyKind::Walker)
        : Door(At), Kind(Type) {}
};
using SpawnPlan = std::array<Spawn, WalkerCount>;

// The seed only shuffles walkers with runners inside a group, which decides the
// door each runner uses. Counts, times and the order of doors never change.
SpawnPlan PlanSiege(std::uint32_t Seed);

struct EnemyStats
{
    int Health, PlayerDamage, BoardDamage;
    float Radius, HalfHeight, Speed;
    std::int64_t TellUs;
};

constexpr EnemyStats Stats(EnemyKind Kind)
{
    switch (Kind)
    {
    case EnemyKind::Runner: return {50, 15, 5, 29, 82, 225, 600'000};
    case EnemyKind::Brute: return {200, 30, 60, 44, 99, 110, 900'000};
    default: return {50, 10, 10, 34, 88, 138, 500'000};
    }
}

inline constexpr std::size_t PelletCount = 8;
using Pellets = std::array<int, PelletCount>; // The walker each pellet hits, or -1.

// Half the angle of the cone that pellets leave in from the hip.
inline constexpr double ShotgunSpreadDegrees = 3.5;

struct PelletOffset
{
    double Right = 0, Up = 0; // Inside the unit circle, which is the edge of the cone.
};

// One pellet goes where the player aims. The rest wind out to the edge of the
// circle. Roll is in radians and turns the whole pattern, so no two blasts match.
inline std::array<PelletOffset, PelletCount> PelletSpread(double Roll)
{
    constexpr double GoldenAngle = 2.399963229728653;
    std::array<PelletOffset, PelletCount> Spread{};
    for (std::size_t I = 0; I < PelletCount; ++I)
    {
        const double Out = std::sqrt(static_cast<double>(I) / static_cast<double>(PelletCount - 1));
        const double Turn = Roll + GoldenAngle * static_cast<double>(I);
        Spread[I] = {Out * std::cos(Turn), Out * std::sin(Turn)};
    }
    return Spread;
}

struct Windup
{
    Target Aim = Target::None;
    std::int64_t DueUs = 0;
    bool Dashing = false;
};

struct Conditions
{
    bool RepairHeld = false;
    bool InReach = false;
    bool Clear = false;
    bool Sprinting = false; // A sprint request. Carrying forces rest instead.
    Entrance Door = Entrance::West; // InReach and Clear refer to this threshold.
};

// Array indices are permanent IDs. Spawned stays true after death.
// All timestamps are absolute microseconds from the start of the siege.
struct Walker
{
    EnemyKind Kind = EnemyKind::Walker;
    Entrance Door = Entrance::West;
    int Lane = 0; // Alternate the two attack slots independently at each entrance.
    std::int64_t ReleaseUs = 0;
    int Health = 0;
    bool Spawned = false;
    int LastDamage = 0;
    std::int64_t LastHitUs = -1;
    std::int64_t StaggerUntilUs = 0; // Hit reaction blocks attacks for 200 ms.
    std::int64_t NextAttackUs = 0;
    Windup Tell;
    std::int64_t LastAttackUs = -1;
    bool LowStrike = false;
};

struct EncounterState
{
    Outcome Result = Outcome::Running;
    std::int64_t ElapsedUs = 0;
    std::array<Walker, WalkerCount> Walkers{};
    using BoardPair = std::array<int, 2>; // Outer first. Rebuild the inner board first.
    BoardPair Boards{60, 60}; // West
    BoardPair SideBoards{60, 60};
    BoardPair& BoardsAt(Entrance Door) { return Door == Entrance::West ? Boards : SideBoards; }
    const BoardPair& BoardsAt(Entrance Door) const { return Door == Entrance::West ? Boards : SideBoards; }
    std::array<std::int64_t, 2> LastBoardHitUs{-1, -1}; // West, side. The breach time while a door is open.
    std::int64_t HitUsAt(Entrance Door) const { return LastBoardHitUs[Door == Entrance::West ? 0 : 1]; }
    int Health = 100;
    std::int64_t LastDamageUs = -1;
    Power Mains = Power::On;
    std::int64_t BreakerStartUs = -1;
    int Kits = 2;
    std::array<Trap, 2> Traps{}; // Stair A, stair B.
    Weapon Equipped = Weapon::Pistol;
    int Loaded = 12;
    int Reserve = 24;
    std::int64_t NextAttackUs = 0;
    std::int64_t ReloadUntilUs = 0; // Zero outside a reload. The shotgun sets it per shell.
    bool HasShotgun = false;
    int Shells = 0; // In the tube.
    int ShellReserve = 0; // Can be collected before the shotgun.

    // IDs 0 to 1 west, 2 to 3 breaker, 4 to 5 vestry. The caller tracks world positions.
    std::array<PlankState, 6> Planks{PlankState::Staged, PlankState::Staged};
    int CarriedPlank = -1; // Still carried while reserved. -1 means empty hands.
    Entrance RepairDoor = Entrance::West;
    std::int64_t RepairUs = 0; // Elapsed uninterrupted work on the current board.
    std::int64_t FirstRepairUs = -1; // First completion, retained even if breached again.
};

struct Arrivals
{
    bool West = false, Side = false, Brute = false;
};
Arrivals ArrivalsBetween(const EncounterState& State, std::int64_t FromUs, std::int64_t ToUs); // Excludes ToUs.

class Encounter
{
public:
    static constexpr std::int64_t AssaultUs = 90'000'000;
    static constexpr std::int64_t WaveUs = 115'000'000; // An assault and the lull after it.
    static constexpr std::int64_t DawnUs = (static_cast<std::int64_t>(Waves.size()) - 1) * WaveUs + AssaultUs;
    static constexpr std::int64_t BreakerDurationUs = 3'000'000;
    static constexpr std::int64_t RepairDurationUs = 3'000'000;
    static constexpr std::int64_t PistolCooldownUs = 250'000;
    static constexpr std::int64_t AxeCooldownUs = 800'000;
    static constexpr std::int64_t ReloadDurationUs = 1'500'000;
    static constexpr std::int64_t PumpCooldownUs = 900'000;
    static constexpr std::int64_t ShellDurationUs = 600'000;
    static constexpr std::int64_t WalkerCooldownUs = 1'000'000;
    static constexpr std::int64_t WindupUs = Stats(EnemyKind::Walker).TellUs;
    static constexpr std::int64_t DashUs = 550'000;
    using Targets = std::array<Target, WalkerCount>;

    Encounter();
    const EncounterState& State() const { return Run; }
    // Starts a new siege. A later first wave is for testing. It skips earlier attackers.
    void Restart(const SpawnPlan& Plan = PlanSiege(0), int FirstWave = 0);
    int WaveIndex() const; // From 0. A lull belongs to the wave before it.
    bool Lull() const;

    // Supply one reachable target per walker for this interval. Split at changes.
    // At equal timestamps, resolve contacts, finish uninterrupted work, then dawn breaks.
    // Zero time only changes the repair reservation. Terminal states freeze.
    void Advance(std::int64_t DeltaUs, Conditions Input = {}, const Targets& InReach = {});
    void TripPower();
    void ToggleDiagnostic();
    void HoldBreaker();
    void ReleaseBreaker() { Run.BreakerStartUs = -1; }
    bool PlaceTrap(std::size_t Landing, Trap Kind);
    using Occupants = std::array<bool, WalkerCount>;
    Trap Trigger(std::size_t Landing, const Occupants& Present);
    bool Breached(Entrance Door = Entrance::West) const;
    DoorStatus Status(Entrance Door) const;
    double Stamina() const; // 0 to 100, tracked internally as integer sprint time.
    bool CanSprint() const;

    // The caller resolves reach, occlusion and a single target at impact.
    // True means an action was accepted. A miss still spends ammo or stamina.
    // Switching weapons or starting a repair interrupts reload without spending
    // rounds. Release a repair before firing. Player attacks share a cooldown.
    bool Equip(Weapon Choice);
    bool FirePistol(int WalkerId, Hit Contact); // Use -1 for a miss.
    // Requires empty hands. Firing stops a shell reload and keeps loaded shells.
    bool FireShotgun(const Pellets& WalkerIds);
    bool Reload(); // Starts a timed magazine reload, or loads shells one by one.
    bool SwingAxe(int WalkerId); // -1 for a miss. Requires empty hands.
    bool CanWalkerAttack(int WalkerId) const;
    // Damage to the remaining board or the player immediately releases the
    // reserved plank. A rejected attack has no effect on work in progress.
    bool AttackBoard(int WalkerId);
    bool AttackPlayer(int WalkerId);
    bool DamagePlayer(int Amount);

    // Taken once, with a full tube. Equips it unless a plank fills both hands.
    bool TakeShotgun();

    // A claim works once, even while carrying. It stages both planks, adds rounds
    // and shells, and applies the dressing. Health above the cap is lost.
    // Only staged or dropped planks can be picked up. Drop cancels work.
    bool Claim(Cache Which);
    bool Claimed(Cache Which) const;
    bool PlankLeft() const; // Staged, dropped or in hand. A closed cache does not count.
    bool PickUp(int PlankId);
    bool Drop();

private:
    static constexpr std::int64_t FullSprintUs = 5'000'000;
    EncounterState Run;
    std::int64_t SprintRemainingUs = FullSprintUs;

    void AdvanceClock(std::int64_t DeltaUs, bool Sprinting);
    std::int64_t NextContactEvent(const Targets& InReach, std::int64_t EndUs);
    void ResolveContacts(const Targets& InReach);
    void RecordAttack(int WalkerId, bool LowStrike);
    void CompleteRepair();
    void LoadShells();
    bool CanLoadShell() const;
    bool LiveWalker(int WalkerId) const;
    void HitWalker(int WalkerId, int Damage);
    void CancelRepair();
    bool RepairReserved() const;
    bool CanRepair(Conditions Input) const;
};
}
