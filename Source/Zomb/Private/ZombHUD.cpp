#include "ZombHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "ZombGameMode.h"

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
    const bool bOpen = Drill.Breached();
    const bool bSideOpen = Drill.Breached(Zomb::Entrance::Side);
    const bool bLull = State.ElapsedUs >= Zomb::Encounter::AssaultUs;
    const bool bEnded = State.Result != Zomb::Outcome::Running;
    const bool bPaused = UGameplayStatics::IsGamePaused(this);

    Box(26, 24, 248, 77, Dark);
    Label(bOpen ? TEXT("WEST   /   BREACHED") : TEXT("WEST   /   BOARDED"),
        39, 36, 222, 24, bOpen ? Red : Chalk);
    for (int32 I = 0; I < 2; ++I)
    {
        Box(43 + 111 * I, 73, 103, 8, FLinearColor(0.19f, 0.22f, 0.24f));
        Box(43 + 111 * I, 73, 103 * State.Boards[I] / 60.f, 8, Amber);
    }
    if (bSideOpen)
    {
        Box(26, 108, 248, 44, Dark);
        Label(TEXT("SIDE GATE   /   BREACHED"), 39, 119, 222, 21, Red);
    }
    Box(CX - 157, 24, 314, 51, Dark);
    Label(FString::Printf(TEXT("%s    %05.1f / 115 s"), bLull ? TEXT("LULL") : TEXT("WAVE  1"),
        State.ElapsedUs / 1e6), CX - 140, 37, 280, 25, Chalk);
    Box(Width - 241, 24, 215, 77, Dark);
    Label(FString::Printf(TEXT("%d   HEALTH"), State.Health), Width - 229, 34, 191, 26,
        State.Health <= 30 ? Red : Chalk);
    Label(Mode->LightsOn() ? TEXT("WORK LIGHTS") : TEXT("EMERGENCY ONLY"),
        Width - 229, 66, 191, 18, Mode->LightsOn() ? Muted : Amber);

    if (Mode->Preparing() || bPaused || bEnded)
    {
        const bool bHeld = State.Result == Zomb::Outcome::Held;
        const bool bSuccess = bHeld || State.Result == Zomb::Outcome::Passed;
        const float Top = bEnded ? CY - 90 : Height - 264;
        Box(CX - 356, Top, 712, bEnded ? 180 : 234, Dark);
        Box(CX - 356, Top, 5, bEnded ? 180 : 234, bEnded ? (bSuccess ? Green : Red) : Amber);
        if (bEnded)
        {
            const FString Title = bHeld ? TEXT("West doors held") :
                bSuccess ? TEXT("Board refitted") :
                State.Result == Zomb::Outcome::Dead ? TEXT("Overrun") : TEXT("Repair window closed");
            Label(Title, CX - 310, Top + 24, 620, 35, Chalk);
            Label(bHeld ? FString(TEXT("No repair needed")) :
                State.FirstRepairUs >= 0 ? FString::Printf(TEXT("First repair at %.3f s"), State.FirstRepairUs / 1e6) :
                FString(TEXT("No board fitted")), CX - 310, Top + 74, 620, 23, Muted);
            Label(TEXT("T    /    Reset drill"), CX - 300, Top + 124, 600, 24, Amber);
        }
        else
        {
            Label(bPaused ? TEXT("Drill paused") : TEXT("Defend the west doors"),
                CX - 320, Top + 17, 640, 34, Chalk);
            Label(TEXT("Hold the west doors. Refit a board if they break. Survive until 115 s."),
                CX - 332, Top + 62, 664, 23, Chalk);
            Label(TEXT("WASD  Move      Shift  Sprint      Mouse  Aim      Left click  Attack"),
                CX - 330, Top + 100, 660, 20, Muted);
            Label(TEXT("1  Pistol      2  Axe      3  Shotgun      R  Reload      E  Take / hold to repair      Q  Drop"),
                CX - 330, Top + 128, 660, 20, Muted);
            Label(TEXT("L  Lights      H  HUD size      P  Pause      T  Reset"),
                CX - 330, Top + 156, 660, 20, Muted);
            Label(bPaused ? TEXT("P    /    Resume") : TEXT("ENTER    /    Begin assault"),
                CX - 320, Top + 192, 640, 24, Amber);
        }
        return;
    }

    bool bHit = false;
    if (Mode->BellCaption())
    {
        Box(CX - 122, 82, 244, 29, Dark);
        Label(TEXT("BELL  /  INCOMING WALKERS"), CX - 112, 88, 224, 17, Amber);
    }
    for (const auto& Enemy : State.Walkers)
        bHit |= Enemy.LastHitUs >= 0 && State.ElapsedUs - Enemy.LastHitUs < 130'000;
    Box(CX - 3, CY - 3, 6, 6, Dark);
    Box(CX - 1.5f, CY - 1.5f, 3, 3, Chalk);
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
        if (State.RepairUs > 0)
            Box(CX - 210, CY + 126, 420.f * State.RepairUs / Zomb::Encounter::RepairDurationUs, 5, Green);
    }
    const bool bRepaired = State.FirstRepairUs >= 0;
    Box(CX - 233, Height - 76, 466, 50, Dark);
    Label(bRepaired ? TEXT("Board fitted    /    Survive until 115 s") :
        (bOpen || bSideOpen) ? TEXT("Clear the breach and fit a plank") :
        State.Boards[0] == 0 ? TEXT("Take a plank and replace the board") : TEXT("Hold west until a board breaks"),
        CX - 213, Height - 63, 426, 24, bRepaired ? Green : Amber);
}
