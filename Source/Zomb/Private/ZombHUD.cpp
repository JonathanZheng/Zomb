#include "ZombHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "MiniMap.h"
#include "ZombGameMode.h"
#include "ZombPlayer.h"
#include "ZombMiniMap.h"

void AZombHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Mode = GetWorld()->GetAuthGameMode<AZombGameMode>();
    if (!Canvas || Canvas->SizeX <= 0 || Canvas->SizeY <= 0 || !Mode)
        return;

    const FIntPoint Size(Canvas->SizeX, Canvas->SizeY);
    if (LastSize != Size)
    {
        LastSize = Size;
        UE_LOG(LogTemp, Display, TEXT("Zomb HUD canvas %d x %d. Verify display and scene extents separately."),
            Size.X, Size.Y);
    }

    const float Unit = FMath::Min(Size.X / 1440.f, Size.Y / 900.f) * (Mode->LargeHud() ? 1.28f : 1.f);
    const float Width = Size.X / Unit, Height = Size.Y / Unit;
    const float CX = Width / 2, CY = Height / 2;
    const FLinearColor Dark(0.012f, 0.021f, 0.029f, 0.91f);
    const FLinearColor Chalk(0.95f, 0.94f, 0.87f);
    const FLinearColor Muted(0.62f, 0.72f, 0.78f);
    const FLinearColor Amber(1.f, 0.53f, 0.16f);
    const FLinearColor Red(1.f, 0.20f, 0.15f);
    const FLinearColor Green(0.42f, 0.94f, 0.64f);
    auto Box = [&](float X, float Y, float W, float H, FLinearColor Color)
    {
        DrawRect(Color, X * Unit, Y * Unit, W * Unit, H * Unit);
    };
    auto Label = [&](const FString& Text, float X, float Y, float W, float H, FLinearColor Color)
    {
        UFont* Font = GEngine->GetLargeFont();
        float TextW = 0, TextH = 0;
        GetTextSize(Text, TextW, TextH, Font, 1.f);
        if (TextW > 0 && TextH > 0)
        {
            const float Scale = FMath::Min(W / TextW, H / TextH);
            DrawText(Text, Color, (X + (W - TextW * Scale) / 2) * Unit, Y * Unit, Font, Scale * Unit);
        }
    };

    const auto& Drill = Mode->Drill();
    const auto& State = Drill.State();
    const bool bLull = Drill.Lull();
    const int32 Wave = Drill.WaveIndex();
    const int32 LastWave = static_cast<int32>(Zomb::Waves.size()) - 1;
    const bool bEnded = State.Result != Zomb::Outcome::Running;
    const bool bPaused = UGameplayStatics::IsGamePaused(this);

    // The map takes the corner and the entrance panels sit under it. The end
    // screen needs that room, so the map is left off there.
    if (!bEnded)
        DrawMiniMap(*this, *Canvas, *Mode, Unit);
    const float PanelTop = bEnded ? 24.f : static_cast<float>(Zomb::MapPanelTop + Zomb::MapPanelHeight) + 8;

    // One panel per entrance. The words carry the state without the colours.
    const Zomb::Entrance Doors[] = {Zomb::Entrance::West, Zomb::Entrance::Side};
    for (int32 Row = 0; Row < 2; ++Row)
    {
        const auto Door = Doors[Row];
        const auto Status = Drill.Status(Door);
        const float Top = PanelTop + 84.f * Row;
        const FLinearColor Shade = Status == Zomb::DoorStatus::Breached ? Red :
            Status == Zomb::DoorStatus::Attacked ? Amber : Chalk;
        Box(26, Top, 268, 77, Dark);
        if (Status != Zomb::DoorStatus::Boarded)
            Box(26, Top, 5, 77, Shade);
        Label(FString::Printf(TEXT("%s   /   %s"), Row == 0 ? TEXT("WEST DOORS") : TEXT("SIDE GATE"),
            Status == Zomb::DoorStatus::Breached ? TEXT("BREACHED") :
            Status == Zomb::DoorStatus::Attacked ? TEXT("UNDER ATTACK") : TEXT("BOARDED")),
            39, Top + 11, 242, 21, Shade);
        for (int32 I = 0; I < 2; ++I)
        {
            Box(43 + 78 * I, Top + 51, 72, 8, FLinearColor(0.19f, 0.22f, 0.24f));
            Box(43 + 78 * I, Top + 51, 72 * State.BoardsAt(Door)[I] / 60.f, 8, Amber);
        }
        Label(Mode->Bearing(Door), 205, Top + 46, 76, 17, Muted);
    }
    // Round up, so the count reaches zero as the bell rings.
    const auto NextUs = Wave * Zomb::Encounter::WaveUs + (bLull ? Zomb::Encounter::WaveUs : Zomb::Encounter::AssaultUs);
    const int32 Left = static_cast<int32>((NextUs - State.ElapsedUs + 999'999) / 1'000'000);
    Box(CX - 157, 24, 314, 51, Dark);
    Label(State.Result == Zomb::Outcome::Dawn ? FString(TEXT("DAWN")) :
        bLull ? FString::Printf(TEXT("LULL   /   WAVE %d IN %d s"), Wave + 2, Left) :
        FString::Printf(TEXT("WAVE %d OF %d   /   %s %d s"), Wave + 1, LastWave + 1,
            Wave == LastWave ? TEXT("DAWN IN") : TEXT("LULL IN"), Left), CX - 143, 38, 286, 23, Chalk);
    Box(Width - 241, 24, 215, 77, Dark);
    Label(FString::Printf(TEXT("%d   HEALTH"), State.Health), Width - 229, 34, 191, 26,
        State.Health <= 30 ? Red : Chalk);
    Label(Mode->LightsOn() ? TEXT("WORK LIGHTS") : TEXT("EMERGENCY ONLY"),
        Width - 229, 66, 191, 18, Mode->LightsOn() ? Muted : Amber);

    Box(Width - 241, 108, 215, 38, Dark);
    Label(FString::Printf(TEXT("TRAP KITS    %d"), State.Kits), Width - 229, 117, 191, 20, Chalk);
    if (State.Mains == Zomb::Power::Tripped && !bEnded)
    {
        Box(Width - 241, 153, 215, 61, Dark);
        Box(Width - 241, 153, 5, 61, Amber);
        Label(TEXT("POWER OUT"), Width - 228, 161, 189, 19, Amber);
        Label(TEXT("Breaker below stair B"), Width - 228, 185, 189, 18, Chalk);
    }
    if (const FString Trap = Mode->TrapCaption(); !Trap.IsEmpty())
    {
        // Under the two entrance panels, wherever those sit.
        Box(26, PanelTop + 168, 268, 38, Dark);
        Label(Trap, 39, PanelTop + 177, 242, 20, Amber);
    }

    if (Mode->Preparing() || bPaused || bEnded)
    {
        const bool bSuccess = State.Result == Zomb::Outcome::Dawn;
        const float Top = bEnded ? CY - 90 : Height - 330;
        Box(CX - 356, Top, 712, bEnded ? 180 : 234, Dark);
        Box(CX - 356, Top, 5, bEnded ? 180 : 234, bEnded ? (bSuccess ? Green : Red) : Amber);
        if (bEnded)
        {
            int32 Fallen = 0;
            for (const auto& Enemy : State.Walkers)
                Fallen += Enemy.LastHitUs >= 0 && Enemy.Health == 0;
            Label(bSuccess ? TEXT("Dawn. You held the cathedral") : TEXT("Overrun"), CX - 310, Top + 24, 620, 35, Chalk);
            const FString Kills = FString::Printf(TEXT("%d infected killed"), Fallen);
            Label(bSuccess ? FString::Printf(TEXT("%s, %d health left"), *Kills, State.Health) :
                FString::Printf(TEXT("%s. You fell in wave %d of %d"), *Kills, Wave + 1, LastWave + 1),
                CX - 310, Top + 74, 620, 23, Muted);
            Label(TEXT("T    /    Start again            ESC    /    Quit"), CX - 300, Top + 124, 600, 24, Amber);
        }
        else
        {
            Label(Mode->ConfirmingQuit() ? TEXT("Quit and lose this siege?") :
                Mode->ConfirmingReset() ? TEXT("Give up this siege?") :
                bPaused ? TEXT("Siege paused") : TEXT("Hold the cathedral until dawn"),
                CX - 320, Top + 17, 640, 34, Chalk);
            Label(TEXT("Five waves. They come to the west doors first, then to the side gate behind you as well."),
                CX - 332, Top + 62, 664, 23, Chalk);
            Label(TEXT("WASD  Move    Shift  Sprint    Space  Jump    Right click  Aim    Left click  Attack"),
                CX - 330, Top + 100, 660, 20, Muted);
            Label(TEXT("1  Pistol      2  Axe      3  Shotgun      R  Reload      E  Take / hold to repair      Q  Drop"),
                CX - 330, Top + 128, 660, 20, Muted);
            Label(TEXT("Z / X  Landing traps      Hold F  Breaker      H  HUD size      P  Pause, then T to reset"),
                CX - 330, Top + 156, 660, 20, Muted);
            Label(Mode->ConfirmingQuit() ? TEXT("ENTER    /    Quit            ESC    /    Keep playing") :
                Mode->ConfirmingReset() ? TEXT("T    /    Start over            ESC    /    Keep playing") :
                bPaused ? TEXT("ESC    /    Resume            Q    /    Quit") :
                TEXT("ENTER    /    Begin the siege            ESC    /    Quit"),
                CX - 320, Top + 192, 640, 24, Amber);
            // The licence asks for these wherever the models are used.
            Box(CX - 356, Height - 90, 712, 78, Dark);
            Label(TEXT("Shotgun: \"Remington 870 Wingmaster (1978) DeLuxe\" by deadcomrade, sketchfab.com/models/2ed20e236b9742dab476216f6d98b6a3"),
                CX - 344, Height - 85, 688, 15, Muted);
            Label(TEXT("Shells: \"Ithaca Model 37 Riot Shotgun\" by 8sianDude, sketchfab.com/models/8caca0af16a74184bb63758f7b58c22a"),
                CX - 344, Height - 67, 688, 15, Muted);
            Label(TEXT("Hands: \"Arm\" by Just8, sketchfab.com/models/76c7f128c3fd427ca939c3050ae95e26. Rigged, mirrored, marked and given sleeves."),
                CX - 344, Height - 49, 688, 15, Muted);
            Label(TEXT("All CC BY 4.0, creativecommons.org/licenses/by/4.0. Gun: maker's marks removed, steel darkened, parts split. Maps and meshes reduced."),
                CX - 344, Height - 31, 688, 15, Muted);
        }
        return;
    }

    bool bHit = false;
    if (const FString Bell = Mode->BellCaption(); !Bell.IsEmpty())
    {
        Box(CX - 190, 82, 380, 34, Dark);
        Label(Bell, CX - 178, 89, 356, 20, Amber);
    }
    if (const FString Breach = Mode->BreachCaption(); !Breach.IsEmpty())
    {
        Box(CX - 230, 123, 460, 44, Dark);
        Box(CX - 230, 123, 5, 44, Red);
        Label(Breach, CX - 214, 132, 428, 26, Red);
    }
    for (const auto& Enemy : State.Walkers)
        bHit |= Enemy.LastHitUs >= 0 && State.ElapsedUs - Enemy.LastHitUs < 130'000;
    const auto* Player = Cast<AZombPlayer>(GetOwningPawn());
    // The circle the pellets land in. The camera holds its horizontal field of view.
    if (const auto* View = GetOwningPlayerController(); View && View->PlayerCameraManager
        && Player && State.Equipped == Zomb::Weapon::Shotgun)
    {
        const float Radius = static_cast<float>(Size.X / 2.0 *
            FMath::Tan(FMath::DegreesToRadians(Player->SpreadDegrees())) /
            FMath::Tan(FMath::DegreesToRadians(View->PlayerCameraManager->GetFOVAngle() / 2.0)));
        const auto Ring = [&](float Width, FLinearColor Color)
        {
            constexpr int32 Sides = 48;
            FVector2f From(Size.X / 2.f + Radius, Size.Y / 2.f);
            for (int32 I = 1; I <= Sides; ++I)
            {
                const float Turn = UE_TWO_PI * I / Sides;
                const FVector2f To(Size.X / 2.f + Radius * FMath::Cos(Turn), Size.Y / 2.f + Radius * FMath::Sin(Turn));
                DrawLine(From.X, From.Y, To.X, To.Y, Color, Width * Unit);
                From = To;
            }
        };
        Ring(4, Dark);
        Ring(2, Chalk);
    }
    if (!Player || Player->AimFraction() < 1)
    {
        Box(CX - 3, CY - 3, 6, 6, Dark);
        Box(CX - 1.5f, CY - 1.5f, 3, 3, Chalk);
    }
    if (bHit)
    {
        Box(CX - 17, CY - 2, 10, 4, Amber);
        Box(CX + 7, CY - 2, 10, 4, Amber);
    }
    if (State.LastDamageUs >= 0 && State.ElapsedUs - State.LastDamageUs < 450'000)
        Box(Width - 241, 101, 215, 6, Red);

    Box(26, Height - 102, 245, 76, Dark);
    const FString Weapon = State.Equipped == Zomb::Weapon::Pistol ?
        FString::Printf(TEXT("PISTOL    %02d / %02d"), State.Loaded, State.Reserve) :
        State.Equipped == Zomb::Weapon::Shotgun ?
        FString::Printf(TEXT("SHOTGUN    %d / %d"), State.Shells, State.ShellReserve) : FString(TEXT("AXE"));
    Label(Weapon, 39, Height - 92, 219, 26, Chalk);
    Label(TEXT("STA"), 40, Height - 58, 38, 17, Muted);
    Box(88, Height - 53, 165, 7, FLinearColor(0.19f, 0.22f, 0.24f));
    // Red means too tired to swing the axe.
    Box(88, Height - 53, 1.65f * static_cast<float>(Drill.Stamina()), 7, Drill.Stamina() < 25 ? Red : Green);

    const FString Prompt = Mode->Prompt();
    if (!Prompt.IsEmpty())
    {
        Box(CX - 210, CY + 78, 420, 52, Dark);
        Label(Prompt, CX - 196, CY + 92, 392, 24, Chalk);
        if (State.BreakerStartUs >= 0)
            Box(CX - 210, CY + 126, 420.f * (State.ElapsedUs - State.BreakerStartUs) /
                Zomb::Encounter::BreakerDurationUs, 5, Green);
        else if (State.RepairUs > 0)
            Box(CX - 210, CY + 126, 420.f * State.RepairUs / Zomb::Encounter::RepairDurationUs, 5, Green);
    }
    Box(CX - 233, Height - 76, 466, 50, Dark);
    Label(Mode->Objective(Drill), CX - 213, Height - 63, 426, 24,
        State.Boards[0] == 0 || State.SideBoards[0] == 0 ? Amber : Green);
}
