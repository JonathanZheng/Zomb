#include "ZombMiniMap.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "MiniMap.h"
#include "ZombGameMode.h"
#include "ZombPlayer.h"

void DrawMiniMap(AHUD& Hud, UCanvas& Canvas, const AZombGameMode& Mode, float Unit)
{
    using namespace Zomb;
    const auto* Controller = Hud.GetOwningPlayerController();
    const auto* Player = Controller ? Cast<AZombPlayer>(Controller->GetPawn()) : nullptr;
    if (!Player)
        return;

    const FLinearColor Dark(0.012f, 0.021f, 0.029f, 0.91f);
    const FLinearColor Ground(0.085f, 0.11f, 0.13f);
    const FLinearColor Stone(0.45f, 0.53f, 0.58f);
    const FLinearColor Chalk(0.95f, 0.94f, 0.87f);
    const FLinearColor Muted(0.62f, 0.72f, 0.78f);
    const FLinearColor Amber(1.f, 0.53f, 0.16f);
    const FLinearColor Red(1.f, 0.20f, 0.15f);
    const FLinearColor Green(0.42f, 0.94f, 0.64f);

    // All drawing below is in HUD units, measured from the plan's top left.
    const float Left = MapPanelLeft + (MapPanelWidth - MapWidth) / 2;
    const float Top = MapPanelTop + MapHeader;
    const auto Box = [&](float X, float Y, float W, float H, FLinearColor Color)
    {
        Hud.DrawRect(Color, (Left + X) * Unit, (Top + Y) * Unit, W * Unit, H * Unit);
    };
    const auto Line = [&](float X0, float Y0, float X1, float Y1, FLinearColor Color, float Width)
    {
        Hud.DrawLine((Left + X0) * Unit, (Top + Y0) * Unit, (Left + X1) * Unit, (Top + Y1) * Unit,
            Color, Width * Unit);
    };
    const auto Text = [&](const FString& Value, float X, float Y, float Height, FLinearColor Color)
    {
        UFont* Font = GEngine->GetLargeFont();
        float TextW = 0, TextH = 0;
        Hud.GetTextSize(Value, TextW, TextH, Font, 1.f);
        if (TextH > 0)
            Hud.DrawText(Value, Color, (Left + X) * Unit, (Top + Y) * Unit, Font, Height / TextH * Unit);
    };
    const auto Area = [&](const MapRect& R, FLinearColor Color)
    {
        const MapPoint A = MapSpot(R.MinX, R.MinY), B = MapSpot(R.MaxX, R.MaxY);
        // Thin walls and rails still need to show.
        Box(A.X, A.Y, FMath::Max(B.X - A.X, 1.0), FMath::Max(B.Y - A.Y, 1.0), Color);
    };

    const FVector Feet = Player->Feet();
    static const MapPlan Floors[] = {MapOf(Cathedral(), false), MapOf(Cathedral(), true)};
    const MapPlan& Plan = Floors[MapUpper(Feet.Z) ? 1 : 0];

    Hud.DrawRect(Dark, MapPanelLeft * Unit, MapPanelTop * Unit, MapPanelWidth * Unit, MapPanelHeight * Unit);
    Text(UTF8_TO_TCHAR(MapFloorName(Feet.Z)), 2, 5 - MapHeader, 16, Chalk);

    for (const auto& Floor : Plan.Floors)
        Area(Floor, Ground);
    for (const auto& Wall : Plan.Walls)
        Area(Wall, Stone);
    for (const auto& Flight : Plan.Flights)
    {
        const FLinearColor Tread = Flight.FromThisFloor ? Chalk : Stone;
        Area(Flight.Area, FLinearColor(0.17f, 0.22f, 0.26f));
        const MapPoint A = MapSpot(Flight.Area.MinX, Flight.Area.MinY),
            B = MapSpot(Flight.Area.MaxX, Flight.Area.MaxY);
        for (float X = A.X + 5; X < B.X; X += 5)
            Line(X, A.Y + 1, X, B.Y - 1, Tread, 0.7f);
        if (Flight.FromThisFloor)
        {
            const float X = (A.X + B.X) / 2, Y = (A.Y + B.Y) / 2;
            Box(X - 6, Y - 7, 12, 14, Dark);
            Text(FString::Chr(Flight.Letter), X - 4, Y - 7, 14, Chalk);
        }
    }

    // The outer board sits outside the wall line and the inner one inside. Each
    // bar shortens as its board is hit. A cross marks an open entrance.
    const auto& Drill = Mode.Drill();
    const auto& State = Drill.State();
    const auto& Where = Cathedral();
    for (const Entrance Door : {Entrance::West, Entrance::Side})
    {
        const Point At = Door == Entrance::West ? Where.WestDoor : Where.SideGate;
        const float Inward = Door == Entrance::West ? 1.f : -1.f;
        const MapPoint Spot = MapSpot(At.X, At.Y);
        const float X = Spot.X, Y = Spot.Y, Half = 150 * MapScale;
        const DoorStatus Status = Drill.Status(Door);
        if (Status == DoorStatus::Breached)
        {
            Line(X - 7, Y - Half, X + 7, Y + Half, Red, 3);
            Line(X - 7, Y + Half, X + 7, Y - Half, Red, 3);
            continue;
        }
        const FLinearColor Shade = Status == DoorStatus::Attacked ? Amber : Chalk;
        for (int32 I = 0; I < 2; ++I)
        {
            const float Bar = X + Inward * (I == 0 ? -4.f : 4.f) - 2;
            const float Length = 2 * Half * State.BoardsAt(Door)[I] / 60.f;
            Box(Bar, Y - Half, 4, 2 * Half, Dark);
            Box(Bar, Y - Length / 2, 4, Length, Shade);
        }
        if (Status == DoorStatus::Attacked)
        {
            const float L = X - 9, R = X + 9, T = Y - Half - 3, B = Y + Half + 3;
            Line(L, T, R, T, Amber, 1.5f);
            Line(R, T, R, B, Amber, 1.5f);
            Line(R, B, L, B, Amber, 1.5f);
            Line(L, B, L, T, Amber, 1.5f);
        }
    }

    // A filled square is a full cache. It is hollow once opened. Both caches and
    // the breaker are downstairs, so they fade on the gallery plan.
    const float Level = MapUpper(Feet.Z) ? 0.4f : 1.f;
    const auto Supply = [&](const Point& At, Cache Which)
    {
        const MapPoint Spot = MapSpot(At.X, At.Y);
        const float X = Spot.X, Y = Spot.Y;
        Box(X - 5, Y - 5, 10, 10, Green.CopyWithNewOpacity(Level));
        if (Drill.Claimed(Which))
            Box(X - 3, Y - 3, 6, 6, Ground);
    };
    Supply(Where.Vestry, Cache::Vestry);
    Supply(Where.Breaker, Cache::Breaker);
    const MapPoint Vestry = MapSpot(Where.Vestry.X, Where.Vestry.Y), Breaker = MapSpot(Where.Breaker.X, Where.Breaker.Y);
    Text(TEXT("VESTRY"), Vestry.X + 9, Vestry.Y - 6, 12, Muted.CopyWithNewOpacity(Level));
    Text(TEXT("BREAKER"), Breaker.X - 60, Breaker.Y - 6, 12, Muted.CopyWithNewOpacity(Level));
    // A bolt on the wall behind the breaker cache.
    const float BX = Breaker.X + 9, BY = Breaker.Y;
    const FLinearColor Bolt = Amber.CopyWithNewOpacity(Level);
    Line(BX + 2, BY - 8, BX - 2, BY + 1, Bolt, 2);
    Line(BX - 2, BY + 1, BX + 3, BY - 1, Bolt, 2);
    Line(BX + 3, BY - 1, BX - 1, BY + 8, Bolt, 2);

    // The player, pointing the way the view faces.
    const MapPoint Self = MapSpot(Feet.X, Feet.Y);
    const float Yaw = FMath::DegreesToRadians(Player->GetControlRotation().Yaw);
    const FVector2D Ahead(FMath::Cos(Yaw), FMath::Sin(Yaw)), Across(-Ahead.Y, Ahead.X);
    const FVector2D Centre(Left + Self.X, Top + Self.Y);
    const auto Arrow = [&](float Size, FLinearColor Color)
    {
        FCanvasTriangleItem Item((Centre + Ahead * 1.3 * Size) * Unit, (Centre - Ahead * Size + Across * Size) * Unit,
            (Centre - Ahead * Size - Across * Size) * Unit, Canvas.DefaultTexture->GetResource());
        Item.SetColor(Color);
        Canvas.DrawItem(Item);
    };
    Arrow(8, Dark);
    Arrow(5.5f, FLinearColor(0.3f, 0.85f, 1.f));
}
