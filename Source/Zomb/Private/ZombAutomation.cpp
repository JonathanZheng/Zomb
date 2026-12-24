#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CollisionQueryParams.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "ZombCathedral.h"
#include "ZombGameMode.h"
#include "ZombPlayer.h"
#include "ZombWalker.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZombWorldSmoke, "Zomb.Greybox.World",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FZombWorldSmoke::RunTest(const FString& Parameters)
{
    UWorld* World = nullptr;
    for (const auto& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType == EWorldType::Game && Context.World())
        {
            World = Context.World();
            break;
        }
    }
    if (!TestNotNull(TEXT("Start the game with -game"), World))
        return false;

    auto* Mode = World->GetAuthGameMode<AZombGameMode>();
    auto* Player = Cast<AZombPlayer>(UGameplayStatics::GetPlayerCharacter(World, 0));
    if (!TestNotNull(TEXT("Game mode"), Mode) || !TestNotNull(TEXT("Defender"), Player) ||
        !TestNotNull(TEXT("Cathedral"), Mode->Scene()) || !TestTrue(TEXT("Fresh drill"), Mode->Preparing()))
        return false;

    const auto& Plan = Zomb::Cathedral();
    TestTrue(TEXT("Spawn feet at west"), Player->Feet().Equals(Zomb::World(Plan.PlayerStart), 5.f));
    TestTrue(TEXT("Facing the doors"), Player->GetControlRotation().Vector().X < -0.99);
    TestTrue(TEXT("Floor blocks movement"), World->LineTraceTestByObjectType(Player->AimOrigin(),
        Player->Feet() - FVector(0, 0, 15), FCollisionObjectQueryParams(ECC_WorldStatic)));
    for (const auto& Link : Plan.Edges)
    {
        const auto A = Plan.Nodes[static_cast<std::size_t>(Link.From)];
        const auto B = Plan.Nodes[static_cast<std::size_t>(Link.To)];
        TestTrue(FString::Printf(TEXT("Clear static edge %d - %d"), Link.From, Link.To),
            AZombWalker::ClearPath(*World, A, B) && AZombWalker::ClearPath(*World, B, A));
    }

    // Exercise the actual collision components, including visibility at
    // board height. The grille must never admit the player.
    const FVector Outside(-100, 0, 132), Inside(100, 0, 132);
    auto Blocked = [&](ECollisionChannel Channel)
    {
        return World->LineTraceTestByChannel(Outside, Inside, Channel);
    };
    auto Open = Mode->Drill().State();
    Open.Boards = {0, 0};
    for (int32 Pass = 0; Pass < 10; ++Pass)
    {
        Mode->Scene()->Sync(Open);
        TestFalse(TEXT("Infected can enter"), Blocked(ECC_GameTraceChannel1));
        TestFalse(TEXT("No invisible board"), Blocked(ECC_Visibility));
        TestTrue(TEXT("Player stays inside"), Blocked(ECC_Pawn));
        Mode->Scene()->Sync(Mode->Drill().State());
        TestTrue(TEXT("Restored collision"), Blocked(ECC_GameTraceChannel1));
        TestTrue(TEXT("Restored board intercepts shots"), Blocked(ECC_Visibility));
    }

    Mode->StartDrill();
    int32 Living = 0;
    for (TActorIterator<AZombWalker> It(World); It; ++It)
    {
        ++Living;
        TestTrue(TEXT("Spawn outside"), It->Feet().X < 0);
    }
    TestEqual(TEXT("Opening pair"), Living, 2);
    Mode->Attack();
    TestEqual(TEXT("Pistol spent one round"), Mode->Drill().State().Loaded, 11);
    Mode->RestartDrill();
    TestTrue(TEXT("Ready after restart"), Mode->Preparing());
    TestEqual(TEXT("Reset ammunition"), Mode->Drill().State().Loaded, 12);
    TestTrue(TEXT("Reset time"), Mode->Drill().State().ElapsedUs == 0);
    return !HasAnyErrors();
}

#endif
