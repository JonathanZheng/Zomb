#include "MiniMap.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace
{
using namespace Zomb;

void Expect(bool Passed, const char* Message)
{
    if (!Passed)
    {
        std::fprintf(stderr, "Mini map failure: %s\n", Message);
        std::exit(EXIT_FAILURE);
    }
}

bool Covers(const std::vector<MapRect>& Rects, double X, double Y)
{
    for (const auto& R : Rects)
        if (X > R.MinX && X < R.MaxX && Y > R.MinY && Y < R.MaxY)
            return true;
    return false;
}

void Floors()
{
    Expect(!MapUpper(0) && !MapUpper(125) && MapUpper(375) && MapUpper(500), "floor by height");
    Expect(std::string_view(MapFloorName(0)) == "GROUND FLOOR", "ground name");
    Expect(std::string_view(MapFloorName(500)) == "GALLERY", "gallery name");
    Expect(std::string_view(MapFloorName(250)) == "STAIRS", "stair name");
}

void Walls()
{
    const auto Ground = MapOf(Cathedral(), false), Gallery = MapOf(Cathedral(), true);
    // Both entrances are openings on the ground and solid wall above.
    for (double X : {-16.0, 2416.0})
    {
        Expect(!Covers(Ground.Walls, X, 0), "entrance opening");
        Expect(Covers(Gallery.Walls, X, 0), "wall above the entrance");
    }
    Expect(Covers(Ground.Walls, 600, -450), "pier");
    Expect(Covers(Ground.Walls, 1200, 500), "aisle screen");
    Expect(Covers(Gallery.Walls, 1200, 494), "gallery rail");
    Expect(!Covers(Ground.Walls, 1200, 744), "open south aisle");
    Expect(Covers(Gallery.Floors, 1200, 700) && !Covers(Gallery.Floors, 1200, 0), "nave is open below the gallery");
    Expect(Covers(Ground.Floors, 1200, 0), "nave floor");

    // Everywhere a walker can stand on a level floor is clear of the mapped walls.
    for (const Point& Node : Cathedral().Nodes)
        if (Node.Z == 0 || Node.Z == 500)
        {
            const auto& Plan = Node.Z == 0 ? Ground : Gallery;
            Expect(!Covers(Plan.Walls, Node.X, Node.Y), "route crosses a mapped wall");
        }
}

void Stairs()
{
    for (bool Upper : {false, true})
    {
        const auto Plan = MapOf(Cathedral(), Upper);
        Expect(Plan.Flights.size() == 4, "four flights");
        int Here = 0, West = 0;
        for (const auto& Flight : Plan.Flights)
        {
            Here += Flight.FromThisFloor;
            West += Flight.Letter == 'A';
            Expect(Flight.Area.MaxX - Flight.Area.MinX > 480, "flight length");
            Expect(std::abs(Flight.Area.MaxY - Flight.Area.MinY - 240) < 1, "flight width");
        }
        Expect(Here == 2 && West == 2, "one flight from this floor in each tower");
    }
}

void Fit()
{
    // Everything the map marks lands inside the drawing.
    const auto& Plan = Cathedral();
    for (const Point& At : {Plan.WestDoor, Plan.SideGate, Plan.Breaker, Plan.Vestry, Point{-784, 780, 250},
                            Point{3184, 260, 250}})
    {
        const auto Spot = MapSpot(At.X, At.Y);
        Expect(Spot.X >= 0 && Spot.X <= MapWidth && Spot.Y >= 0 && Spot.Y <= MapHeight, "off the map");
    }
    // East is right and south is down, the same way up as the world.
    Expect(MapSpot(100, 0).X > MapSpot(0, 0).X && MapSpot(0, 100).Y > MapSpot(0, 0).Y, "orientation");
    // The large HUD leaves 1125 units across. The panel must stay left of the widest centred caption.
    Expect(MapPanelLeft + MapPanelWidth <= 1440 / 1.28 / 2 - 230, "panel reaches the captions");
}
}

int main()
{
    Floors();
    Walls();
    Stairs();
    Fit();
    std::puts("Mini map checks passed.");
}
