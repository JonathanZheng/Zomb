#pragma once

#include <array>
#include <vector>

namespace Zomb
{
// Centimetres in world space. East is +X, south is +Y and up is +Z.
// The nave floor is at Z = 0 and the gallery floor is at Z = 500.
struct Point
{
    double X, Y, Z;
};

enum class Surface
{
    Floor, Wall, Trim, Step, Rail, Marker, West, East, Supply, Lantern, Window, Iron, Bulb, Nosing, Ashlar
};

struct Block
{
    Point Center, Size; // Full local lengths before rotation about Center.
    Surface Kind;
    double Yaw = 0, Pitch = 0, Roll = 0; // Unreal degrees.
    bool Solid = true; // Only solid blocks participate in collision.
    double PlayerFenceTop = 0; // Extend pawn collision above a low obstacle to this world Z.
};

struct Sign
{
    Point Center;
    double Yaw; // The text faces local +X before yaw.
    const char* Text;
    double Height; // Character height in centimetres.
};

enum class LampKind { Work, NavePendant, Emergency, EmergencyFill };

struct Lamp
{
    static constexpr float EmergencyRadius = 760; // Full reach during an outage.
    Point Center;
    LampKind Kind;
    bool ByStair = false; // Needs shadows, or it shines through the tower wall.

    bool IsEmergency() const { return Kind == LampKind::Emergency || Kind == LampKind::EmergencyFill; }
};

struct Edge
{
    int From, To; // Undirected indices into CathedralLayout::Nodes.
};

struct CathedralLayout
{
    std::vector<Block> Blocks;
    std::vector<Sign> Signs;
    std::vector<Lamp> Lamps;

    // Interior pursuit paths for radius 34, half-height 88, step height 40.
    // Positions are on the floor. Interpolate all three coordinates along
    // each edge. The 240 cm flights use solid pitched slabs with decorative
    // treads. Neither exterior approach nor door state is part of this graph.
    std::vector<Point> Nodes;
    std::vector<Edge> Edges;

    // Floor anchors, with no half-height or mesh offset applied. The caller
    // owns the doors, grilles, caches (80 x 55 x 65) and loose planks
    // (120 x 24 x 7 along X). Both openings are 300 wide along Y and 300
    // high. PlayerStart faces west (-X). The side gate opens to the east.
    std::array<Point, 2> Landings; // Centre of each stair turn, A then B.
    Point PlayerStart, WestDoor, SideGate, Breaker, Vestry;
    std::array<Point, 2> WestPlanks, BreakerPlanks, VestryPlanks;
};

// Shared immutable descriptors. Sign text has static lifetime.
const CathedralLayout& Cathedral();
}
