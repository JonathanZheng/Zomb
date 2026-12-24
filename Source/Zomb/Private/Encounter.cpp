#include "Encounter.h"

#include <algorithm>
#include <cstddef>

namespace Zomb
{
namespace
{
constexpr int EncounterMagazineSize = 12;
constexpr int EncounterMeleeDamage = 10;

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
    Advance(0); // Release the opening pair before the first input.
}

void Encounter::Restart()
{
    *this = Encounter{};
}

void Encounter::AdvanceClock(std::int64_t DeltaUs, bool Sprinting)
{
    Run.ElapsedUs += DeltaUs;
    const bool Sprint = Sprinting && Run.CarriedPlank < 0;
    SprintRemainingUs = std::clamp<std::int64_t>(
        SprintRemainingUs + (Sprint ? -DeltaUs : DeltaUs), 0, FullSprintUs);
}

void Encounter::Advance(std::int64_t DeltaUs, Conditions Input)
{
    if (Run.Result != Outcome::Running || DeltaUs < 0)
        return;

    // Clamp before adding so even a very long frame cannot wrap or grant extra time.
    auto RemainingUs = (std::min)(DeltaUs, CutoffUs - Run.ElapsedUs);
    if (CanRepair(Input))
    {
        const auto Plank = EncounterSlot(Run.CarriedPlank);
        Run.Planks[Plank] = PlankState::Reserved;
        Run.ReloadUntilUs = 0;

        // Empty hands can allow sprinting for the rest of an oversized frame.
        const auto WorkUs = (std::min)(RemainingUs, RepairDurationUs - Run.RepairUs);
        AdvanceClock(WorkUs, Input.Sprinting);
        Run.RepairUs += WorkUs;
        RemainingUs -= WorkUs;
        if (Run.RepairUs == RepairDurationUs)
        {
            if (CanRepair(Input) && Run.Planks[Plank] == PlankState::Reserved)
            {
                Run.Boards[Breached() ? 1 : 0] = 60;
                Run.Planks[Plank] = PlankState::Used;
                Run.CarriedPlank = -1;
                if (Run.FirstRepairUs < 0)
                    Run.FirstRepairUs = Run.ElapsedUs;
            }
            CancelRepair();
        }
    }
    else
    {
        CancelRepair();
    }
    AdvanceClock(RemainingUs, Input.Sprinting);

    for (std::size_t Id = 0; Id < Run.Walkers.size(); ++Id)
    {
        Walker& Enemy = Run.Walkers[Id];
        const auto ReleaseUs = static_cast<std::int64_t>(Id / 2) * (AssaultUs / 3);
        if (!Enemy.Spawned && Run.ElapsedUs >= ReleaseUs)
        {
            Enemy.Spawned = true;
            Enemy.Health = 50;
            Enemy.NextAttackUs = ReleaseUs;
        }
    }

    if (Run.ReloadUntilUs && Run.ElapsedUs >= Run.ReloadUntilUs)
    {
        const int Rounds = (std::min)(Run.Reserve, EncounterMagazineSize - Run.Loaded);
        Run.Loaded += Rounds;
        Run.Reserve -= Rounds;
        Run.ReloadUntilUs = 0;
    }

    if (Run.ElapsedUs == CutoffUs)
    {
        CancelRepair();
        Run.Result = Run.FirstRepairUs >= 0 ? Outcome::Passed : Outcome::Failed;
    }
}

bool Encounter::Breached() const
{
    return Run.Boards[0] == 0 && Run.Boards[1] == 0;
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
    if (Run.Result != Outcome::Running || (Choice != Weapon::Pistol && Choice != Weapon::Axe))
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
    Enemy.StaggerUntilUs = Run.ElapsedUs + 200'000;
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

bool Encounter::Reload()
{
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

bool Encounter::AttackBoard(int WalkerId)
{
    if (!CanWalkerAttack(WalkerId) || Breached())
        return false;
    Run.Walkers[EncounterSlot(WalkerId)].NextAttackUs = Run.ElapsedUs + WalkerCooldownUs;
    Run.Boards[Run.Boards[0] > 0 ? 0 : 1] -= EncounterMeleeDamage;
    CancelRepair();
    return true;
}

bool Encounter::AttackPlayer(int WalkerId)
{
    if (!CanWalkerAttack(WalkerId))
        return false;
    Run.Walkers[EncounterSlot(WalkerId)].NextAttackUs = Run.ElapsedUs + WalkerCooldownUs;
    return DamagePlayer(EncounterMeleeDamage);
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
    return Run.Result == Outcome::Running && Run.Health > 0 && Run.Boards[0] == 0
        && Input.RepairHeld && Input.InReach && Input.Clear && Run.CarriedPlank >= 0
        && (Run.Planks[EncounterSlot(Run.CarriedPlank)] == PlankState::Carried || RepairReserved());
}

void Encounter::CancelRepair()
{
    if (RepairReserved())
        Run.Planks[EncounterSlot(Run.CarriedPlank)] = PlankState::Carried;
    Run.RepairUs = 0;
}
}
