#include "ZombGameMode.h"

#include <algorithm>

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/World.h"
#include "ZombCathedral.h"
#include "ZombPlayer.h"
#include "ZombWalker.h"

void AZombGameMode::EquipPistol()
{
    if (Active() && Run.Equip(Zomb::Weapon::Pistol))
        bSwingPending = false;
}

void AZombGameMode::EquipAxe()
{
    if (Active())
        Run.Equip(Zomb::Weapon::Axe);
}

void AZombGameMode::EquipShotgun()
{
    if (Active() && Run.Equip(Zomb::Weapon::Shotgun))
        bSwingPending = false;
}

void AZombGameMode::Reload()
{
    const auto* Player = Defender();
    // Shells click home one at a time instead. See Tick.
    if (Active() && Run.Reload() && Player && Run.State().Equipped == Zomb::Weapon::Pistol)
        PlayCue(Zomb::Cue::Reload, Player->Muzzle(), 0.75f);
}

double AZombGameMode::SwingSeconds() const
{
    return SwingStartUs < 0 ? 0. : (Run.State().ElapsedUs - SwingStartUs) / 1000000.;
}

void AZombGameMode::Attack()
{
    if (!Active() || bSwingPending)
        return;
    const auto& State = Run.State();
    if (State.Equipped == Zomb::Weapon::Pistol)
        ResolveAttack(false);
    else if (State.Equipped == Zomb::Weapon::Shotgun)
        FireShotgun();
    else if (State.CarriedPlank < 0 && State.NextAttackUs <= State.ElapsedUs && Run.Stamina() >= 25)
    {
        bAxeHit = false;
        SwingStartUs = State.ElapsedUs;
        bSwingPending = true;
        if (const auto* Player = Defender())
            PlayCue(Zomb::Cue::Swing, Player->Muzzle(), 0.7f);
    }
}

// The aim point comes from the eyes. Anything between it and the muzzle stops the shot.
FHitResult AZombGameMode::TraceShot(const AZombPlayer& Player, FVector Aim) const
{
    const FVector Eye = Player.AimOrigin();
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(ZombAim), false, &Player);
    FHitResult Contact;
    if (GetWorld()->LineTraceSingleByChannel(Contact, Eye, Player.Muzzle(), ECC_Visibility, Query))
        return Contact;
    const FVector Far = Eye + Aim * 8000;
    GetWorld()->LineTraceSingleByChannel(Contact, Eye, Far, ECC_Visibility, Query);
    const FVector Target = Contact.bBlockingHit ? Contact.ImpactPoint : Far;
    FHitResult Block;
    if (GetWorld()->LineTraceSingleByChannel(Block, Player.Muzzle(), Target, ECC_Visibility, Query)
        && Block.GetActor() != Contact.GetActor())
        return Block;
    return Contact;
}

void AZombGameMode::FireShotgun()
{
    const auto* Player = Defender();
    if (!Player)
        return;
    const auto& State = Run.State();
    if (State.Shells == 0 && !State.ReloadUntilUs && State.CarriedPlank < 0 && State.ElapsedUs >= State.NextAttackUs)
        PlayCue(Zomb::Cue::Click, Player->Muzzle(), 0.76f, 0.8f);
    Zomb::Pellets Struck{};
    const FRotationMatrix View(Player->GetControlRotation());
    const auto Spread = Zomb::PelletSpread(FMath::FRand() * UE_DOUBLE_TWO_PI);
    const double Edge = FMath::Tan(FMath::DegreesToRadians(Player->SpreadDegrees()));
    for (std::size_t I = 0; I < Struck.size(); ++I)
    {
        const FVector Aim = View.GetScaledAxis(EAxis::X) + Edge *
            (Spread[I].Right * View.GetScaledAxis(EAxis::Y) + Spread[I].Up * View.GetScaledAxis(EAxis::Z));
        const auto* Enemy = Cast<AZombWalker>(TraceShot(*Player, Aim.GetSafeNormal()).GetActor());
        Struck[I] = Enemy ? Enemy->Id() : -1;
    }
    if (!Run.FireShotgun(Struck))
        return;
    LastShotgunShotUs = State.ElapsedUs;
    // The pistol report, pitched down until there is a shotgun recording.
    PlayCue(Zomb::Cue::Shot, Player->Muzzle(), 1.f, 0.68f);
    for (const auto& Enemy : Walkers)
        if (Enemy && std::find(Struck.begin(), Struck.end(), Enemy->Id()) != Struck.end())
        {
            PlayCue(Zomb::Cue::Impact, Enemy->GetActorLocation(), 0.9f, 0.9f);
            PlayCue(State.Walkers[Enemy->Id()].Health == 0 ? Zomb::Cue::Death : Zomb::Cue::Hurt,
                Enemy->GetActorLocation(), 0.75f);
        }
    SyncActors();
}

void AZombGameMode::ResolveAttack(bool bAxe)
{
    const auto* Player = Defender();
    if (!Player)
        return;

    const auto& State = Run.State();
    const bool bRepairing = State.CarriedPlank >= 0 &&
        State.Planks[State.CarriedPlank] == Zomb::PlankState::Reserved;
    if (!bAxe && State.Loaded == 0 && !State.ReloadUntilUs && !bRepairing &&
        State.ElapsedUs >= State.NextAttackUs)
    {
        if (LastDryFireUs < 0 || State.ElapsedUs - LastDryFireUs >= Zomb::Encounter::PistolCooldownUs)
        {
            LastDryFireUs = State.ElapsedUs;
            PlayCue(Zomb::Cue::Click, Player->Muzzle(), 0.76f);
        }
        return;
    }

    const FVector Aim = Player->GetControlRotation().Vector();
    FHitResult Contact;
    if (bAxe)
    {
        const FVector Eye = Player->AimOrigin();
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(ZombAim), false, Player);
        // Exactly one sweep at the contact pose. The closest blocking hit
        // consumes this swing, including a rail or a remaining board.
        GetWorld()->SweepSingleByChannel(Contact, Eye, Eye + Aim * 102, FQuat::Identity,
            ECC_Visibility, FCollisionShape::MakeSphere(14.f), Query);
    }
    else
    {
        const double Cone = FMath::DegreesToRadians(Player->SpreadDegrees());
        Contact = TraceShot(*Player, Cone > 0 ? FMath::VRandCone(Aim, Cone) : Aim);
    }

    const auto* Enemy = Cast<AZombWalker>(Contact.GetActor());
    const int32 Id = Enemy ? Enemy->Id() : -1;
    const auto Hit = !Enemy ? Zomb::Hit::Miss :
        Enemy->IsHead(Contact.GetComponent()) ? Zomb::Hit::Head : Zomb::Hit::Body;
    if (bAxe ? Run.SwingAxe(Id) : Run.FirePistol(Id, Hit))
    {
        if (bAxe)
            bAxeHit = Contact.bBlockingHit;
        else
        {
            LastPistolShotUs = State.ElapsedUs;
            PlayCue(Zomb::Cue::Shot, Player->Muzzle(), 0.88f);
        }
        if (Enemy)
        {
            PlayCue(Zomb::Cue::Impact, Contact.ImpactPoint, bAxe ? 0.97f : 0.70f, bAxe ? 0.82f : 1.12f);
            PlayCue(State.Walkers[Id].Health == 0 ? Zomb::Cue::Death : Zomb::Cue::Hurt,
                Enemy->GetActorLocation(), 0.75f);
        }
        SyncActors();
    }
}

bool AZombGameMode::NearBreaker() const
{
    const auto* Player = Defender();
    if (!Player || Run.State().Mains != Zomb::Power::Tripped)
        return false;
    const FVector Handle = Zomb::World(Zomb::Cathedral().Breaker) + FVector(66, 0, 140);
    return FVector::Dist(Player->AimOrigin(), Handle) <= 190 &&
        !GetWorld()->LineTraceTestByObjectType(Player->AimOrigin(), Handle,
            FCollisionObjectQueryParams(ECC_WorldStatic));
}

void AZombGameMode::HoldBreaker()
{
    if (Active() && NearBreaker())
        Run.HoldBreaker();
}

int32 AZombGameMode::LandingAt(FVector Feet) const
{
    const auto& Landings = Zomb::Cathedral().Landings;
    for (std::size_t I = 0; I < Landings.size(); ++I)
    {
        const FVector Offset = Feet - Zomb::World(Landings[I]);
        if (FMath::Abs(Offset.X) <= 130 && FMath::Abs(Offset.Y) <= 110 && FMath::Abs(Offset.Z) <= 20)
            return static_cast<int32>(I);
    }
    return INDEX_NONE;
}

void AZombGameMode::PlaceTrap(Zomb::Trap Kind)
{
    if (!Active() || !Defender())
        return;
    const int32 Id = LandingAt(Defender()->Feet());
    if (Id == INDEX_NONE || !Run.PlaceTrap(Id, Kind))
        return;
    PlayCue(Zomb::Cue::Reload, Zomb::World(Zomb::Cathedral().Landings[Id]), 0.6f);
    RecordPose(*FString::Printf(TEXT("stair %s placed %s"), Id ? TEXT("B") : TEXT("A"),
        Kind == Zomb::Trap::Snare ? TEXT("snare") : TEXT("plate")));
    Cathedral->Sync(Run.State());
}

FString AZombGameMode::TrapCaption() const
{
    return LastTrapUs >= 0 && Run.State().ElapsedUs - LastTrapUs < 3'000'000 ? TrapMessage : FString();
}

void AZombGameMode::CheckTraps()
{
    const auto& State = Run.State();
    for (int32 Id = 0; Id < static_cast<int32>(State.Traps.size()); ++Id)
    {
        if (State.Traps[Id] == Zomb::Trap::None)
            continue;
        Zomb::Encounter::Occupants Present{};
        for (int32 I = 0; I < Walkers.Num(); ++I)
            Present[I] = Walkers[I] && LandingAt(Walkers[I]->Feet()) == Id;
        const auto Fired = Run.Trigger(Id, Present);
        if (Fired == Zomb::Trap::None)
            continue;
        const bool bWire = Fired == Zomb::Trap::Snare;
        PlayCue(bWire ? Zomb::Cue::Crack : Zomb::Cue::PowerTrip,
            Zomb::World(Zomb::Cathedral().Landings[Id]), 0.8f, bWire ? 1.2f : 1.8f);
        LastTrapUs = State.ElapsedUs;
        TrapMessage = FString::Printf(TEXT("STAIR %s   /   %s"), Id ? TEXT("B") : TEXT("A"),
            bWire ? TEXT("SNARE CAUGHT") : TEXT("PLATE FIRED"));
        RecordPose(*TrapMessage);
    }
}

bool AZombGameMode::DoorClear(Zomb::Entrance Door) const
{
    for (const auto& Enemy : Walkers)
        if (Enemy && Zomb::OccupiesDoor(Zomb::Position(Enemy->Feet()), Door))
            return false;
    return true;
}

AZombGameMode::Focus AZombGameMode::FindUse() const
{
    const auto* Player = Defender();
    if (!Active() || !Player)
        return {};

    const FVector Feet = Player->Feet();
    const auto& State = Run.State();
    if (State.CarriedPlank >= 0)
        for (auto Door : {Zomb::Entrance::West, Zomb::Entrance::Side})
            if (State.BoardsAt(Door)[0] == 0 && Zomb::InRepairRange(Zomb::Position(Feet), Door))
                return {Action::Repair, -1, Door};

    // Nearest reachable supply wins. Tracing to its top keeps the two
    // floors and opposite sides of a wall from sharing an interaction.
    double Best = 175.0;
    Focus Selection;
    auto Consider = [&](FVector Spot, Focus Candidate)
    {
        const double Distance = FVector::Dist2D(Feet, Spot);
        if (Distance < Best && FMath::Abs(Feet.Z - Spot.Z) < 100 &&
            !GetWorld()->LineTraceTestByObjectType(Player->AimOrigin(), Spot,
                FCollisionObjectQueryParams(ECC_WorldStatic)))
        {
            Best = Distance;
            Selection = Candidate;
        }
    };
    const auto& Plan = Zomb::Cathedral();
    // The shotgun hangs over the vestry cache. An equal distance goes to the first
    // one considered, so the gun comes off the wall before the cache opens.
    if (!State.HasShotgun)
        Consider(Zomb::World(Plan.Vestry) + FVector(0, 0, 65), {Action::Shotgun});
    if (!Run.Claimed(Zomb::Cache::Breaker))
        Consider(Zomb::World(Plan.Breaker) + FVector(0, 0, 65), {Action::Breaker});
    if (!Run.Claimed(Zomb::Cache::Vestry))
        Consider(Zomb::World(Plan.Vestry) + FVector(0, 0, 65), {Action::Vestry});
    if (State.CarriedPlank < 0)
    {
        for (int32 Id = 0; Id < static_cast<int32>(State.Planks.size()); ++Id)
        {
            if (State.Planks[Id] == Zomb::PlankState::Staged || State.Planks[Id] == Zomb::PlankState::Dropped)
                Consider(Cathedral->PlankLocation(Id), {Action::Plank, Id});
        }
    }
    return Selection;
}

void AZombGameMode::Use()
{
    if (!Active() || bSwingPending)
        return;
    const Focus Selection = FindUse();
    switch (Selection.Kind)
    {
    case Action::Repair:
        bRepairHeld = DoorClear(Selection.Door);
        Run.Advance(0, {bRepairHeld, true, bRepairHeld, false, Selection.Door});
        break;
    case Action::Plank:
        if (Run.PickUp(Selection.Id))
        {
            PlayCue(Zomb::Cue::Wood, Cathedral->PlankLocation(Selection.Id), 0.42f, 1.14f);
            RecordPose(TEXT("picked up plank"));
        }
        break;
    case Action::Breaker:
        if (Run.Claim(Zomb::Cache::Breaker))
        {
            PlayCue(Zomb::Cue::Wood, Zomb::World(Zomb::Cathedral().Breaker), 0.40f, 1.2f);
            RecordPose(TEXT("breaker cache"));
        }
        break;
    case Action::Vestry:
        if (Run.Claim(Zomb::Cache::Vestry))
        {
            PlayCue(Zomb::Cue::Wood, Zomb::World(Zomb::Cathedral().Vestry), 0.40f, 1.2f);
            RecordPose(TEXT("vestry cache"));
        }
        break;
    case Action::Shotgun:
        if (Run.TakeShotgun())
        {
            PlayCue(Zomb::Cue::Wood, Zomb::World(Zomb::Cathedral().Vestry), 0.42f, 1.f);
            RecordPose(TEXT("took shotgun"));
        }
        break;
    case Action::None:
        return;
    }
    Cathedral->Sync(Run.State());
}

void AZombGameMode::Release()
{
    bRepairHeld = false;
    Run.Advance(0);
}

void AZombGameMode::Drop()
{
    const int32 Id = Run.State().CarriedPlank;
    const auto* Player = Defender();
    if (!Active() || !Player || Id < 0)
        return;

    // Trace past the full gallery drop. If directly over the rail, leave
    // the plank on the gallery floor just inside it, within pickup reach.
    FVector Start = Player->Feet() + FVector(0, 0, 5);
    if (Start.Z > 500 && Start.Y >= 480 && Start.Y < 520)
        Start.Y = 520;
    FHitResult Floor;
    if (GetWorld()->LineTraceSingleByObjectType(Floor, Start, Start - FVector(0, 0, 800),
        FCollisionObjectQueryParams(ECC_WorldStatic)) && Run.Drop())
    {
        bRepairHeld = false;
        Cathedral->DropAt(Id, Floor.ImpactPoint);
        PlayCue(Zomb::Cue::Wood, Cathedral->PlankLocation(Id), 0.56f, 0.96f);
        Cathedral->Sync(Run.State());
        RecordPose(TEXT("dropped plank"));
    }
}

FString AZombGameMode::Objective(const Zomb::Encounter& Run)
{
    const bool bWestGap = Run.State().Boards[0] == 0, bSideGap = Run.State().SideBoards[0] == 0;
    if (!bWestGap && !bSideGap)
        return TEXT("Hold both entrances until dawn");
    if (!Run.PlankLeft())
    {
        const bool bBreaker = !Run.Claimed(Zomb::Cache::Breaker), bVestry = !Run.Claimed(Zomb::Cache::Vestry);
        return bBreaker && bVestry ? TEXT("Open the breaker or vestry cache for more planks") :
            bBreaker ? TEXT("Open the breaker cache for more planks") :
            bVestry ? TEXT("Open the vestry cache for more planks") : TEXT("No planks left. Survive until dawn");
    }
    const bool bWestOpen = Run.Breached(), bSideOpen = Run.Breached(Zomb::Entrance::Side);
    return bWestOpen && bSideOpen ? TEXT("Both entrances are open. Clear one and fit a plank") :
        bWestOpen ? TEXT("Clear the west doors and fit a plank") :
        bSideOpen ? TEXT("Clear the side gate and fit a plank") :
        bWestGap ? TEXT("Take a plank and refit the west doors") : TEXT("Take a plank and refit the side gate");
}

FString AZombGameMode::Prompt() const
{
    if (NearBreaker())
        return FindUse().Kind == Action::Breaker ? TEXT("Hold F   /   Restore power   3 s      E   /   Cache") :
            TEXT("Hold F   /   Restore power   3 s");
    if (const auto* Player = Defender())
    {
        const int32 Id = LandingAt(Player->Feet());
        if (Id != INDEX_NONE)
        {
            const auto& State = Run.State();
            if (State.Traps[Id] == Zomb::Trap::Snare)
                return TEXT("Wire snare armed");
            if (State.Traps[Id] == Zomb::Trap::Plate)
                return LightsOn() ? TEXT("Arc plate live") : TEXT("Arc plate waiting for power");
            if (State.Kits > 0)
                return TEXT("Z   /   Wire snare      X   /   Arc plate");
        }
    }
    const Focus Selection = FindUse();
    switch (Selection.Kind)
    {
    case Action::Repair:
        return DoorClear(Selection.Door) ? TEXT("Hold E   /   Fit board   3 s") : TEXT("Clear the threshold first");
    case Action::Plank:
        return TEXT("E   /   Take plank");
    case Action::Breaker:
        return TEXT("E   /   Open breaker cache");
    case Action::Vestry:
        return TEXT("E   /   Open vestry cache");
    case Action::Shotgun:
        return TEXT("E   /   Take shotgun");
    case Action::None:
        break;
    }

    if (Run.State().CarriedPlank >= 0)
        return TEXT("Carrying plank    Q   /   Drop");
    if (Run.State().Equipped == Zomb::Weapon::Shotgun)
    {
        if (Run.State().ReloadUntilUs)
            return Run.State().Shells > 0 ? TEXT("Loading shells   /   Fire to stop") : TEXT("Loading shells");
        if (Run.State().Shells == 0)
            return Run.State().ShellReserve > 0 ? TEXT("R   /   Load shells") : TEXT("2   /   Equip axe");
        return {};
    }
    if (Run.State().ReloadUntilUs)
        return TEXT("Reloading");
    if (Run.State().Equipped == Zomb::Weapon::Pistol && Run.State().Loaded == 0)
        return Run.State().Reserve > 0 ? TEXT("R   /   Reload") : TEXT("2   /   Equip axe");
    return {};
}
