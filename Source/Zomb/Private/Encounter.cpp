#include "Encounter.h"

#include <algorithm>
#include <cstddef>

namespace Zomb
{
namespace
{
constexpr int EncounterMagazineSize = 12;
constexpr int EncounterTubeSize = 4;
constexpr int EncounterPelletDamage = 15;
constexpr int EncounterFullHealth = 100;
constexpr int EncounterDressing = 30;

// Public IDs are signed to support -1. Only index an array after validation.
constexpr std::size_t EncounterSlot(int Id)
{
    return static_cast<std::size_t>(Id);
}

int FirstCachePlank(Cache Which)
{
    switch (Which)
    {
    case Cache::Breaker: return 2;
    case Cache::Vestry: return 4;
    }
    return -1;
}
}

Encounter::Encounter()
{
    Restart();
}

void Encounter::Restart(const SpawnPlan& Plan)
{
    Run = {};
    SprintRemainingUs = FullSprintUs;
    int NextLane[2]{};
    for (std::size_t Id = 0; Id < Plan.size(); ++Id)
    {
        auto& Enemy = Run.Walkers[Id];
        Enemy.Door = Plan[Id].Door;
        Enemy.Kind = Plan[Id].Kind;
        Enemy.Lane = NextLane[static_cast<std::size_t>(Enemy.Door)]++ % 2;
    }
    Advance(0); // Release the opening pair before the first input.
}

void Encounter::AdvanceClock(std::int64_t DeltaUs, bool Sprinting)
{
    Run.ElapsedUs += DeltaUs;
    const bool Sprint = Sprinting && Run.CarriedPlank < 0;
    SprintRemainingUs = std::clamp<std::int64_t>(
        SprintRemainingUs + (Sprint ? -DeltaUs : DeltaUs), 0, FullSprintUs);
}

std::int64_t Encounter::NextContactEvent(const Targets& InReach, std::int64_t EndUs)
{
    for (std::size_t Id = 0; Id < Run.Walkers.size(); ++Id)
    {
        Walker& Enemy = Run.Walkers[Id];
        // Special attacks commit to a heading. Losing reach spends the attack
        // even if the player comes back into view on the other side.
        if (Enemy.Tell.Aim == Target::Player && Enemy.Kind != EnemyKind::Walker)
        {
            if (Enemy.Tell.Dashing && InReach[Id] == Target::Player)
                return Run.ElapsedUs;
            EndUs = (std::min)(EndUs, Enemy.Tell.DueUs);
            continue;
        }
        const Target Aim = InReach[Id] != Target::DashRange ? InReach[Id] :
            Enemy.Kind == EnemyKind::Runner ? Target::Player : Target::None;
        if (Enemy.Health <= 0 || Aim == Target::None || (Aim == Target::Board && Breached(Enemy.Door)))
        {
            Enemy.Tell = {};
            continue;
        }

        // A long frame can contain both the end of a cooldown and a new tell.
        const auto ReadyUs = (std::max)(Enemy.NextAttackUs, Enemy.StaggerUntilUs);
        if (ReadyUs > Run.ElapsedUs)
        {
            Enemy.Tell = {};
            EndUs = (std::min)(EndUs, ReadyUs);
            continue;
        }
        if (Enemy.Tell.Aim != Aim)
            Enemy.Tell = {Aim, Run.ElapsedUs + Stats(Enemy.Kind).TellUs};
        EndUs = (std::min)(EndUs, Enemy.Tell.DueUs);
    }
    return EndUs;
}

void Encounter::ResolveContacts(const Targets& InReach)
{
    for (std::size_t Id = 0; Id < Run.Walkers.size(); ++Id)
    {
        auto& Enemy = Run.Walkers[Id];
        auto& Tell = Enemy.Tell;
        if (Tell.DueUs != Run.ElapsedUs && !(Tell.Dashing && InReach[Id] == Target::Player))
            continue;

        const Target Aim = Tell.Aim;
        if (Aim == Target::Player && Enemy.Kind == EnemyKind::Runner && !Tell.Dashing
            && InReach[Id] != Target::Player)
        {
            Tell.Dashing = true;
            Tell.DueUs += DashUs;
            continue;
        }
        Tell = {};
        if (Aim == Target::Player && InReach[Id] != Target::Player)
            RecordAttack(static_cast<int>(Id), false); // Committed miss.
        else if (Aim == Target::Board)
            AttackBoard(static_cast<int>(Id));
        else if (Aim == Target::Player)
            AttackPlayer(static_cast<int>(Id));
    }
}

void Encounter::CompleteRepair()
{
    Run.BoardsAt(Run.RepairDoor)[Breached(Run.RepairDoor) ? 1 : 0] = 60;
    Run.Planks[EncounterSlot(Run.CarriedPlank)] = PlankState::Used;
    Run.CarriedPlank = -1;
    Run.RepairUs = 0;
    if (Run.FirstRepairUs < 0)
        Run.FirstRepairUs = Run.ElapsedUs;
}

void Encounter::Advance(std::int64_t DeltaUs, Conditions Input, const Targets& InReach)
{
    if (Run.Result != Outcome::Running || DeltaUs < 0)
        return;

    // Clamp before adding so even a very long frame cannot wrap or grant extra time.
    const auto EndUs = Run.ElapsedUs + (std::min)(DeltaUs, CutoffUs - Run.ElapsedUs);
    if (CanRepair(Input))
    {
        Run.RepairDoor = Input.Door;
        Run.Planks[EncounterSlot(Run.CarriedPlank)] = PlankState::Reserved;
        Run.ReloadUntilUs = 0;
    }
    else
    {
        CancelRepair();
    }

    // Include the clamped endpoint. Earlier completions stand, but simultaneous
    // damage releases the reservation before it can consume the plank.
    while (Run.ElapsedUs < EndUs && Run.Result == Outcome::Running)
    {
        auto NextUs = NextContactEvent(InReach, EndUs);
        if (RepairReserved())
        {
            NextUs = (std::min)(NextUs, Run.ElapsedUs + RepairDurationUs - Run.RepairUs);
            Run.RepairUs += NextUs - Run.ElapsedUs;
        }
        AdvanceClock(NextUs - Run.ElapsedUs, Input.Sprinting);
        ResolveContacts(InReach);
        if (RepairReserved() && Run.RepairUs == RepairDurationUs)
            CompleteRepair();
    }

    for (std::size_t Id = 0; Id < Run.Walkers.size(); ++Id)
    {
        Walker& Enemy = Run.Walkers[Id];
        const auto ReleaseUs = static_cast<std::int64_t>(Id / 2) * (AssaultUs / 3);
        if (!Enemy.Spawned && Run.ElapsedUs >= ReleaseUs)
        {
            Enemy.Spawned = true;
            Enemy.Health = Stats(Enemy.Kind).Health;
            Enemy.NextAttackUs = ReleaseUs;
        }
    }

    if (Run.Equipped == Weapon::Shotgun)
        LoadShells();
    else if (Run.ReloadUntilUs && Run.ElapsedUs >= Run.ReloadUntilUs)
    {
        const int Rounds = (std::min)(Run.Reserve, EncounterMagazineSize - Run.Loaded);
        Run.Loaded += Rounds;
        Run.Reserve -= Rounds;
        Run.ReloadUntilUs = 0;
    }

    if (Run.Result == Outcome::Running && Run.ElapsedUs == CutoffUs)
    {
        CancelRepair();
        Run.Result = Run.FirstRepairUs >= 0 ? Outcome::Passed :
            Breached() || Breached(Entrance::Side) ? Outcome::Failed : Outcome::Held;
    }
}

bool Encounter::Breached(Entrance Door) const
{
    const auto& Boards = Run.BoardsAt(Door);
    return Boards[0] == 0 && Boards[1] == 0;
}

double Encounter::Stamina() const
{
    return 100.0 * static_cast<double>(SprintRemainingUs) / FullSprintUs;
}

bool Encounter::CanSprint() const
{
    return Run.Result == Outcome::Running && Run.CarriedPlank < 0 && SprintRemainingUs > 0;
}

bool Encounter::Equip(Weapon Choice)
{
    if (Run.Result != Outcome::Running || (Choice != Weapon::Pistol && Choice != Weapon::Axe
            && !(Choice == Weapon::Shotgun && Run.HasShotgun)))
        return false;
    if (Choice != Run.Equipped)
    {
        Run.ReloadUntilUs = 0;
        Run.Equipped = Choice;
    }
    return true;
}

bool Encounter::LiveWalker(int WalkerId) const
{
    return WalkerId >= 0 && EncounterSlot(WalkerId) < Run.Walkers.size()
        && Run.Walkers[EncounterSlot(WalkerId)].Health > 0;
}

void Encounter::HitWalker(int WalkerId, int Damage)
{
    Walker& Enemy = Run.Walkers[EncounterSlot(WalkerId)];
    Enemy.LastDamage = Damage;
    Enemy.LastHitUs = Run.ElapsedUs;
    Enemy.Health = (std::max)(0, Enemy.Health - Damage);
    if (Enemy.Kind != EnemyKind::Brute)
        Enemy.StaggerUntilUs = Run.ElapsedUs + 200'000;
    if (Enemy.Kind != EnemyKind::Brute || !Enemy.Health)
        Enemy.Tell = {};
}

bool Encounter::FirePistol(int WalkerId, Hit Contact)
{
    if (Run.Result != Outcome::Running || Run.Equipped != Weapon::Pistol || Run.Loaded == 0
        || Run.ReloadUntilUs || Run.ElapsedUs < Run.NextAttackUs || RepairReserved())
        return false;
    if (Contact == Hit::Miss)
    {
        if (WalkerId != -1)
            return false;
    }
    else
    {
        if ((Contact != Hit::Head && Contact != Hit::Body) || !LiveWalker(WalkerId))
            return false;
        HitWalker(WalkerId, Contact == Hit::Head ? 50 : 25);
    }
    --Run.Loaded;
    Run.NextAttackUs = Run.ElapsedUs + PistolCooldownUs;
    return true;
}

bool Encounter::FireShotgun(const Pellets& WalkerIds)
{
    if (Run.Result != Outcome::Running || Run.Equipped != Weapon::Shotgun || Run.CarriedPlank >= 0
        || Run.Shells == 0 || Run.ElapsedUs < Run.NextAttackUs)
        return false;
    // Total the pellets first, so a bad ID rejects the shot before anyone is hurt.
    std::array<int, WalkerCount> Damage{};
    for (const int Id : WalkerIds)
    {
        if (Id == -1)
            continue;
        if (!LiveWalker(Id))
            return false;
        Damage[EncounterSlot(Id)] += EncounterPelletDamage;
    }
    for (std::size_t Id = 0; Id < Damage.size(); ++Id)
        if (Damage[Id] > 0)
            HitWalker(static_cast<int>(Id), Damage[Id]);
    --Run.Shells;
    Run.ReloadUntilUs = 0; // The shell in hand never left the reserve.
    Run.NextAttackUs = Run.ElapsedUs + PumpCooldownUs;
    return true;
}

bool Encounter::CanLoadShell() const
{
    return Run.Shells < EncounterTubeSize && Run.ShellReserve > 0;
}

// A long frame can finish several shells.
void Encounter::LoadShells()
{
    while (Run.ReloadUntilUs && Run.ElapsedUs >= Run.ReloadUntilUs)
    {
        ++Run.Shells;
        --Run.ShellReserve;
        Run.ReloadUntilUs = CanLoadShell() ? Run.ReloadUntilUs + ShellDurationUs : 0;
    }
}

bool Encounter::TakeShotgun()
{
    if (Run.Result != Outcome::Running || Run.HasShotgun)
        return false;
    Run.HasShotgun = true;
    Run.Shells = EncounterTubeSize;
    if (Run.CarriedPlank < 0)
        Equip(Weapon::Shotgun);
    return true;
}

bool Encounter::Reload()
{
    if (Run.Equipped == Weapon::Shotgun)
    {
        if (Run.Result != Outcome::Running || Run.CarriedPlank >= 0 || Run.ReloadUntilUs || !CanLoadShell())
            return false;
        Run.ReloadUntilUs = Run.ElapsedUs + ShellDurationUs;
        return true;
    }
    if (Run.Result != Outcome::Running || Run.Equipped != Weapon::Pistol || Run.ReloadUntilUs
        || Run.Loaded == EncounterMagazineSize || Run.Reserve == 0 || RepairReserved())
        return false;
    Run.ReloadUntilUs = Run.ElapsedUs + ReloadDurationUs;
    return true;
}

bool Encounter::SwingAxe(int WalkerId)
{
    constexpr auto SwingCostUs = FullSprintUs / 4;
    if (Run.Result != Outcome::Running || Run.Equipped != Weapon::Axe || Run.CarriedPlank >= 0
        || Run.ElapsedUs < Run.NextAttackUs || SprintRemainingUs < SwingCostUs
        || (WalkerId != -1 && !LiveWalker(WalkerId)))
        return false;

    SprintRemainingUs -= SwingCostUs;
    Run.NextAttackUs = Run.ElapsedUs + AxeCooldownUs;
    if (WalkerId != -1)
        HitWalker(WalkerId, 50);
    return true;
}

bool Encounter::CanWalkerAttack(int WalkerId) const
{
    if (Run.Result != Outcome::Running || !LiveWalker(WalkerId))
        return false;
    const Walker& Enemy = Run.Walkers[EncounterSlot(WalkerId)];
    return Run.ElapsedUs >= Enemy.NextAttackUs && Run.ElapsedUs >= Enemy.StaggerUntilUs;
}

void Encounter::RecordAttack(int WalkerId, bool LowStrike)
{
    Walker& Enemy = Run.Walkers[EncounterSlot(WalkerId)];
    Enemy.Tell = {};
    Enemy.LastAttackUs = Run.ElapsedUs;
    Enemy.LowStrike = LowStrike;
    Enemy.NextAttackUs = Run.ElapsedUs + WalkerCooldownUs;
}

bool Encounter::AttackBoard(int WalkerId)
{
    if (!CanWalkerAttack(WalkerId))
        return false;
    const auto& Enemy = Run.Walkers[EncounterSlot(WalkerId)];
    const Entrance Door = Enemy.Door;
    if (Breached(Door))
        return false;
    auto& Boards = Run.BoardsAt(Door);
    RecordAttack(WalkerId, Boards[0] == 0);
    auto& Board = Boards[Boards[0] > 0 ? 0 : 1];
    Board = (std::max)(0, Board - Stats(Enemy.Kind).BoardDamage);
    if (Door == Run.RepairDoor)
        CancelRepair();
    return true;
}

bool Encounter::AttackPlayer(int WalkerId)
{
    if (!CanWalkerAttack(WalkerId))
        return false;
    RecordAttack(WalkerId, false);
    return DamagePlayer(Stats(Run.Walkers[EncounterSlot(WalkerId)].Kind).PlayerDamage);
}

bool Encounter::DamagePlayer(int Amount)
{
    if (Run.Result != Outcome::Running || Amount <= 0)
        return false;
    Run.Health = (std::max)(0, Run.Health - Amount);
    Run.LastDamageUs = Run.ElapsedUs;
    CancelRepair();
    if (Run.Health == 0)
        Run.Result = Outcome::Dead;
    return true;
}

bool Encounter::Claim(Cache Which)
{
    const int First = FirstCachePlank(Which);
    if (Run.Result != Outcome::Running || First < 0 || Run.Planks[EncounterSlot(First)] != PlankState::Stored)
        return false;
    Run.Planks[EncounterSlot(First)] = PlankState::Staged;
    Run.Planks[EncounterSlot(First + 1)] = PlankState::Staged;
    Run.Reserve += 12;
    Run.ShellReserve += 4;
    Run.Health = (std::min)(EncounterFullHealth, Run.Health + EncounterDressing);
    return true;
}

bool Encounter::Claimed(Cache Which) const
{
    const int First = FirstCachePlank(Which);
    return First >= 0 && Run.Planks[EncounterSlot(First)] != PlankState::Stored;
}

bool Encounter::PickUp(int PlankId)
{
    if (Run.Result != Outcome::Running || Run.CarriedPlank >= 0
        || PlankId < 0 || EncounterSlot(PlankId) >= Run.Planks.size())
        return false;
    PlankState& Plank = Run.Planks[EncounterSlot(PlankId)];
    if (Plank != PlankState::Staged && Plank != PlankState::Dropped)
        return false;
    if (Run.Equipped == Weapon::Shotgun)
        Run.ReloadUntilUs = 0;
    Plank = PlankState::Carried;
    Run.CarriedPlank = PlankId;
    return true;
}

bool Encounter::Drop()
{
    if (Run.Result != Outcome::Running || Run.CarriedPlank < 0)
        return false;
    CancelRepair();
    Run.Planks[EncounterSlot(Run.CarriedPlank)] = PlankState::Dropped;
    Run.CarriedPlank = -1;
    return true;
}

bool Encounter::RepairReserved() const
{
    return Run.CarriedPlank >= 0 && Run.Planks[EncounterSlot(Run.CarriedPlank)] == PlankState::Reserved;
}

bool Encounter::CanRepair(Conditions Input) const
{
    return Run.Result == Outcome::Running && Run.Health > 0 && Run.BoardsAt(Input.Door)[0] == 0
        && Input.RepairHeld && Input.InReach && Input.Clear && Run.CarriedPlank >= 0
        && (Run.Planks[EncounterSlot(Run.CarriedPlank)] == PlankState::Carried
            || (RepairReserved() && Run.RepairDoor == Input.Door));
}

void Encounter::CancelRepair()
{
    if (RepairReserved())
        Run.Planks[EncounterSlot(Run.CarriedPlank)] = PlankState::Carried;
    Run.RepairUs = 0;
}
}
