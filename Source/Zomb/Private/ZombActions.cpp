#include "ZombGameMode.h"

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

void AZombGameMode::Reload()
{
    if (Active())
        Run.Reload();
}

float AZombGameMode::SwingPhase() const
{
    if (SwingStartUs < 0)
        return 0;
    return FMath::Clamp(static_cast<float>(Run.State().ElapsedUs - SwingStartUs) / 350000.f, 0.f, 1.f);
}

void AZombGameMode::Attack()
{
    if (!Active() || bSwingPending)
        return;
    const auto& State = Run.State();
    if (State.Equipped == Zomb::Weapon::Pistol)
        ResolveAttack(false);
    else if (State.CarriedPlank < 0 && State.NextAttackUs <= State.ElapsedUs && Run.Stamina() >= 25)
    {
        SwingStartUs = State.ElapsedUs;
        bSwingPending = true;
    }
}

void AZombGameMode::ResolveAttack(bool bAxe)
{
    const auto* Player = Defender();
    if (!Player)
        return;

    const FVector Eye = Player->AimOrigin();
    const FVector Aim = Player->GetControlRotation().Vector();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ZombAim), false, Player);
    FHitResult Contact;
    if (bAxe)
    {
        // Exactly one sweep at the contact pose. The closest blocking hit
        // consumes this swing, including a rail or a remaining board.
        GetWorld()->SweepSingleByChannel(Contact, Eye, Eye + Aim * 102, FQuat::Identity,
            ECC_Visibility, FCollisionShape::MakeSphere(14.f), Query);
    }
    else if (!GetWorld()->LineTraceSingleByChannel(Contact, Eye, Player->Muzzle(), ECC_Visibility, Query))
    {
        const FVector Far = Eye + Aim * 8000;
        GetWorld()->LineTraceSingleByChannel(Contact, Eye, Far, ECC_Visibility, Query);
        const FVector Target = Contact.bBlockingHit ? Contact.ImpactPoint : Far;
        FHitResult Block;
        if (GetWorld()->LineTraceSingleByChannel(Block, Player->Muzzle(), Target, ECC_Visibility, Query)
            && Block.GetActor() != Contact.GetActor())
            Contact = Block;
    }

    const auto* Enemy = Cast<AZombWalker>(Contact.GetActor());
    const int32 Id = Enemy ? Enemy->Id() : -1;
    const auto Hit = !Enemy ? Zomb::Hit::Miss :
        Enemy->IsHead(Contact.GetComponent()) ? Zomb::Hit::Head : Zomb::Hit::Body;
    if (bAxe ? Run.SwingAxe(Id) : Run.FirePistol(Id, Hit))
        SyncActors();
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
            RecordPose(TEXT("picked up plank"));
        break;
    case Action::Breaker:
        if (Run.Claim(Zomb::Cache::Breaker))
            RecordPose(TEXT("breaker cache"));
        break;
    case Action::Vestry:
        if (Run.Claim(Zomb::Cache::Vestry))
            RecordPose(TEXT("vestry cache"));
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
    if (Active() && Defender() && Run.Drop())
    {
        bRepairHeld = false;
        Cathedral->DropAt(Id, Defender()->Feet());
        Cathedral->Sync(Run.State());
        RecordPose(TEXT("dropped plank"));
    }
}

FString AZombGameMode::Prompt() const
{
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
    case Action::None:
        break;
    }

    if (Run.State().CarriedPlank >= 0)
        return TEXT("Carrying plank    Q   /   Drop");
    if (Run.State().ReloadUntilUs)
        return TEXT("Reloading");
    if (Run.State().Equipped == Zomb::Weapon::Pistol && Run.State().Loaded == 0)
        return Run.State().Reserve > 0 ? TEXT("R   /   Reload") : TEXT("2   /   Equip axe");
    return {};
}
