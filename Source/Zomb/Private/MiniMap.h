#pragma once

#include "CathedralLayout.h"

#include <algorithm>
#include <cmath>
#include <vector>

// The plan behind the mini map, cut from the cathedral's own blocks. It holds
// no attackers on purpose, so finding them by sound still matters.
namespace Zomb
{
struct MapRect
{
    double MinX, MinY, MaxX, MaxY; // World centimetres.
};

struct MapFlight
{
    MapRect Area;
    bool FromThisFloor; // Its near end is on the floor being drawn.
    char Letter;        // Matches the signs, A by the west doors and B by the side gate.
};

struct MapPlan
{
    std::vector<MapRect> Floors, Walls;
    std::vector<MapFlight> Flights;
};

struct MapPoint
{
    double X, Y;
};

// The part of the world shown. Both towers, and a stub of each outside approach.
inline constexpr MapRect MapWorld{-816, -512, 3216, 992};

// HUD units, before the HUD scale.
inline constexpr double MapPanelLeft = 26, MapPanelTop = 24, MapPanelWidth = 296;
inline constexpr double MapWidth = 280;
inline constexpr double MapScale = MapWidth / (MapWorld.MaxX - MapWorld.MinX);
inline constexpr double MapHeight = MapScale * (MapWorld.MaxY - MapWorld.MinY);
inline constexpr double MapHeader = 24; // The floor's name.
inline constexpr double MapPanelHeight = MapHeader + MapHeight + 8;

// East is right and south is down.
inline constexpr MapPoint MapSpot(double X, double Y)
{
    return {(X - MapWorld.MinX) * MapScale, (Y - MapWorld.MinY) * MapScale};
}

// Feet heights. The landings are at 250 and the gallery floor at 500.
inline constexpr bool MapUpper(double FeetZ) { return FeetZ >= 250; }

inline constexpr const char* MapFloorName(double FeetZ)
{
    return FeetZ > 20 && FeetZ < 480 ? "STAIRS" : MapUpper(FeetZ) ? "GALLERY" : "GROUND FLOOR";
}

inline MapPlan MapOf(const CathedralLayout& Layout, bool Upper)
{
    const double Base = Upper ? 500 : 0;
    const double Cut = Base + 45; // Above a step, below the gallery rail.
    MapPlan Plan;
    const auto Add = [](std::vector<MapRect>& To, double MinX, double MinY, double MaxX, double MaxY)
    {
        const MapRect Clipped{(std::max)(MinX, MapWorld.MinX), (std::max)(MinY, MapWorld.MinY),
                              (std::min)(MaxX, MapWorld.MaxX), (std::min)(MaxY, MapWorld.MaxY)};
        if (Clipped.MinX < Clipped.MaxX && Clipped.MinY < Clipped.MaxY)
            To.push_back(Clipped);
    };
    for (const auto& B : Layout.Blocks)
    {
        if (!B.Solid)
            continue;
        const double HalfY = B.Size.Y / 2;
        if (B.Pitch != 0) // The only pitched solids are the four flights.
        {
            const double HalfX = B.Size.X / 2 * std::cos(B.Pitch * 3.14159265358979323846 / 180);
            const bool StartsOnGround = B.Center.Z < 250;
            Plan.Flights.push_back({{B.Center.X - HalfX, B.Center.Y - HalfY, B.Center.X + HalfX, B.Center.Y + HalfY},
                                    StartsOnGround != Upper, B.Center.X < 1200 ? 'A' : 'B'});
            continue;
        }
        const double MinX = B.Center.X - B.Size.X / 2, MaxX = B.Center.X + B.Size.X / 2;
        const double Top = B.Center.Z + B.Size.Z / 2, Bottom = B.Center.Z - B.Size.Z / 2;
        if (B.Kind == Surface::Floor)
        {
            if (Top == Base || Top == 250) // This floor and the stair landings.
                Add(Plan.Floors, MinX, B.Center.Y - HalfY, MaxX, B.Center.Y + HalfY);
        }
        else if (Bottom < Cut && Top > Cut)
            Add(Plan.Walls, MinX, B.Center.Y - HalfY, MaxX, B.Center.Y + HalfY);
    }
    return Plan;
}
}
