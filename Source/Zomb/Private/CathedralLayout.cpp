#include "CathedralLayout.h"

#include <cmath>
#include <cstddef>
#include <numbers>

namespace Zomb
{
namespace
{
// Longitudinal section: ground nave at Y = 0, screened aisle below the
// south gallery. Both end walls have a stair tower outside the nave footprint.
struct CathedralBuilder
{
    static constexpr double Length = 2400;
    static constexpr double Gallery = 500;
    static constexpr double Turn = Gallery / 2;
    static constexpr double Width = 240;
    static constexpr double LowerY = 380;
    static constexpr double UpperY = 660;
    static constexpr int Treads = 14;
    static constexpr double Going = 36;
    static constexpr double Run = Going * Treads;
    static constexpr double TowerDepth = Run + 280;
    static constexpr double Degrees = 180 / std::numbers::pi;

    CathedralLayout& Plan;

    // Opposite corners, in either order, keep the east and west reveals
    // identical. All collision except the four ramp slabs is axis aligned.
    void Mass(Surface Kind, Point A, Point B, double PlayerFenceTop = 0)
    {
        Plan.Blocks.push_back({{(A.X + B.X) / 2, (A.Y + B.Y) / 2, (A.Z + B.Z) / 2},
                               {std::abs(A.X - B.X), std::abs(A.Y - B.Y), std::abs(A.Z - B.Z)}, Kind, 0, 0, 0, true, PlayerFenceTop});
    }

    void Detail(Surface Kind, Point Center, Point Size)
    {
        Plan.Blocks.push_back({Center, Size, Kind, 0, 0, 0, false});
    }

    // Local X joins the two ends. A small overlap hides the mitre at rib joints.
    void Rib(Surface Kind, Point A, Point B, double Breadth, double Depth)
    {
        const double Dx = B.X - A.X, Dy = B.Y - A.Y, Dz = B.Z - A.Z;
        const double Span = std::hypot(Dx, Dy);
        Plan.Blocks.push_back({{(A.X + B.X) / 2, (A.Y + B.Y) / 2, (A.Z + B.Z) / 2},
                               {std::hypot(Span, Dz) + 2, Breadth, Depth}, Kind,
                               std::atan2(Dy, Dx) * Degrees, std::atan2(Dz, Span) * Degrees, 0, false});
    }

    void Plaque(Point Wall, double Facing, double Breadth, double Height, Surface Accent, const char* Text)
    {
        Detail(Surface::Iron, {Wall.X + 2 * Facing, Wall.Y, Wall.Z}, {4, Breadth, Height + 18});
        Detail(Accent, {Wall.X + 3 * Facing, Wall.Y, Wall.Z - Height / 2 - 10}, {6, Breadth, 5});
        Plan.Signs.push_back({{Wall.X + 5 * Facing, Wall.Y, Wall.Z}, Facing > 0 ? 0.0 : 180.0, Text, Height});
    }

    void Sconce(Point Wall, double Facing, LampKind Kind)
    {
        Detail(Surface::Iron, {Wall.X + 4 * Facing, Wall.Y, Wall.Z}, {8, 26, 42});
        const Lamp Light{{Wall.X + 44 * Facing, Wall.Y, Wall.Z}, Kind, Kind == LampKind::EmergencyFill};
        Detail(Light.IsEmergency() ? Surface::Lantern : Surface::Bulb,
               {Wall.X + 12 * Facing, Wall.Y, Wall.Z}, {16, 18, 32});
        Plan.Lamps.push_back(Light);
    }

    void Flight(double StartX, double Direction, double Y, double Z, Surface Accent)
    {
        // Offset the box along its normal so the *top* face, including both
        // endpoints of the pursuit edge, runs exactly from Z to Z + Turn.
        const double Slope = std::atan2(Direction * Turn, Run);
        constexpr double Thickness = 32;
        Plan.Blocks.push_back({{StartX + Direction * Run / 2 + std::sin(Slope) * Thickness / 2, Y,
                                Z + Turn / 2 - std::cos(Slope) * Thickness / 2},
                               {std::hypot(Run, Turn), Width, Thickness},
                               Surface::Step, 0, Slope * Degrees});

        // The visible treads and contrasting nosings never catch a capsule.
        constexpr double Rise = Turn / Treads;
        for (int I = 0; I < Treads; ++I)
        {
            const double X = StartX + Direction * I * Going;
            const double Top = Z + (I + 1) * Rise;
            Detail(Surface::Step, {X + Direction * Going / 2, Y, Top - Rise / 2}, {Going, Width, Rise});
            Detail(I % 3 == 0 ? Accent : Surface::Nosing,
                   {X + Direction * 2, Y, Top}, {4, Width - 12, 1});
        }
    }

    void StairTower(double DoorX, double Inward, Surface Accent)
    {
        const double FarX = DoorX - Inward * TowerDepth;
        const double BendX = DoorX - Inward * Run;
        const double BackX = FarX - Inward * 32;
        const double PortalX = DoorX - Inward * 32;
        const bool West = Inward > 0;
        Plan.Landings[West ? 0 : 1] = {(FarX + BendX) / 2, (LowerY + UpperY) / 2, Turn};
        Mass(Surface::Wall, {BackX, 228, 0}, {FarX, 812, 900});
        Mass(Surface::Wall, {FarX, 228, 0}, {PortalX, 260, 900});
        Mass(Surface::Wall, {FarX, 780, 0}, {PortalX, 812, 900});
        Mass(Surface::Wall, {BendX, 500, 0}, {PortalX, 540, 900});
        Mass(Surface::Wall, {BackX, 228, 900}, {PortalX, 812, 932});
        Mass(Surface::Floor, {FarX, 260, Turn - 40}, {BendX, 780, Turn});
        Flight(DoorX, -Inward, LowerY, 0, Accent);
        Flight(BendX, Inward, UpperY, Turn, Accent);

        // A continuous band runs up, around the landing and back out. Arrows
        // on the far wall face the incoming flight in each travel direction.
        const double StripeX = FarX + 2 * Inward;
        Rib(Accent, {DoorX, 261, 90}, {BendX, 261, Turn + 90}, 3, 10);
        Rib(Accent, {BendX, 779, Turn + 90}, {DoorX, 779, Gallery + 90}, 3, 10);
        Detail(Accent, {(BendX + FarX) / 2, 261, Turn + 90}, {280, 3, 10});
        Detail(Accent, {(BendX + FarX) / 2, 779, Turn + 90}, {280, 3, 10});
        Detail(Accent, {StripeX, 520, Turn + 90}, {4, 520, 10});
        Plaque({FarX, LowerY, 435}, Inward, 210, 26, Accent, West ? "<  LOFT" : "CHOIR  >");
        Plaque({FarX, UpperY, 435}, Inward, 210, 26, Accent, West ? "NAVE  >" : "<  NAVE");
        Sconce({FarX, 520, 376}, Inward, LampKind::Emergency);
    }

    void Approach(double DoorX, double Inward)
    {
        const double Jamb = DoorX - Inward * 32;
        const double EndX = DoorX - Inward * 900;
        Mass(Surface::Floor, {EndX, -208, -40}, {DoorX, 208, 0});
        for (double Side : {-1.0, 1.0})
        {
            Mass(Surface::Iron, {EndX, Side * 192, 0}, {Jamb, Side * 208, 100});
            Mass(Surface::Iron, {EndX, Side * 192, 270}, {Jamb, Side * 208, 284});
            for (int I = 1; I <= 15; ++I)
            {
                const double X = DoorX - Inward * I * 60;
                Mass(Surface::Iron, {X - 6, Side * 194, 100}, {X + 6, Side * 206, 270});
            }
        }
        Mass(Surface::Wall, {EndX, -208, 0}, {EndX - Inward * 32, 208, 320});
    }

    void EndWall(double X, double Inward)
    {
        const bool West = Inward > 0;
        const Surface Accent = West ? Surface::West : Surface::East;
        const double Outside = X - Inward * 32;
        // Three independent openings. The lintel above the lower flight and
        // the sill under the upper flight seal the returns on the other floor.
        Mass(Surface::Wall, {Outside, -480, 0}, {X, -150, 1380});
        Mass(Surface::Wall, {Outside, -150, 300}, {X, 150, 1380});
        Mass(Surface::Wall, {Outside, 150, 0}, {X, 260, 1380});
        Mass(Surface::Wall, {Outside, 260, 300}, {X, 500, 1380});
        Mass(Surface::Wall, {Outside, 500, 0}, {X, 540, 1380});
        // Keep the sill below the inclined slab for the whole wall thickness.
        Mass(Surface::Wall, {Outside, 540, 0}, {X, 780, Gallery - 32});
        Mass(Surface::Wall, {Outside, 540, 800}, {X, 780, 1380});
        Mass(Surface::Wall, {Outside, 780, 0}, {X, 960, 1380});
        Approach(X, Inward);
        StairTower(X, Inward, Accent);

        const double Face = X + Inward * 6;
        for (double Side : {-1.0, 1.0})
        {
            Detail(Accent, {Face, Side * 158, 150}, {12, 16, 300});
            Rib(Surface::Trim, {Face, Side * 158, 310}, {Face, Side * 110, 430}, 16, 25);
            Rib(Surface::Trim, {Face, Side * 110, 430}, {Face, 0, 500}, 16, 25);
            Detail(Accent, {Face, LowerY + Side * 128, 150}, {12, 16, 300});
            Detail(Accent, {Face, UpperY + Side * 128, 650}, {12, 16, 300});
        }
        Plaque({X, 0, 348}, Inward, 252, 29, Accent, West ? "WEST DOORS" : "SIDE GATE");
        Plaque({X, 198, 175}, Inward, 56, 42, Accent, West ? "A" : "B");
        Plaque({X, LowerY, 340}, Inward, 254, 25, Accent, West ? "A   ORGAN LOFT" : "B   CHOIR");
        Plaque({X, UpperY, 840}, Inward, 254, 26, Accent, West ? "A   WEST DOORS" : "B   BREAKER");
        Plaque({X, 826, 680}, Inward, 56, 42, Accent, West ? "A" : "B");
        Sconce({X, -355, 220}, Inward, LampKind::Work);
        Sconce({X, 208, 86}, Inward, LampKind::EmergencyFill);
        Sconce({X, 837, 598}, Inward, LampKind::Emergency);
        if (West)
            Plaque({X, -257, 130}, Inward, 160, 25, Surface::Supply, "PLANKS");

        // Three different-height lights in the gable above each breach.
        for (double Y : {-164.0, 0.0, 164.0})
        {
            const double Top = Y == 0 ? 1110 : 944;
            Detail(Surface::Window, {Face, Y, (Top + 590) / 2}, {12, 96, Top - 590});
            for (int I = 0; I < 4; ++I)
                Detail(Surface::Window, {Face, Y, Top + 9 + I * 18}, {12, 82.0 - I * 20, 18});
            Detail(Surface::Iron, {X + 14 * Inward, Y, (Top + 590) / 2}, {5, 7, Top - 590});
            for (double Side : {-1.0, 1.0})
                Rib(Surface::Trim, {Face, Y + Side * 54, Top - 6}, {Face, Y, Top + 86}, 16, 14);
        }
    }

    void SupplyBay(Point Anchor, double Inward)
    {
        const bool West = Inward > 0;
        const double X = West ? 0 : Length;
        const double Y = Anchor.Y;
        Plaque({X, Y, 245}, Inward, 268, 33, Surface::Supply, West ? "VESTRY" : "BREAKER");
        Sconce({X, 571, 190}, Inward, LampKind::Work);
        Detail(Surface::Iron, {X + Inward * 4, Y, 150}, {8, 158, 94});
        const double Face = X + Inward * 12;
        // Each cache has a hooded lamp for outages.
        Detail(Surface::Iron, {X + Inward * 32, Y, 304}, {64, 70, 8});
        Detail(Surface::Lantern, {X + Inward * 44, Y, 296}, {24, 44, 8});
        if (West)
        {
            // The cathedral actor hangs the shotgun here, since it can be taken.
            // The pale board makes its dark outline readable from down the aisle.
            Detail(Surface::Trim, {X + Inward * 8, Y, 162}, {2, 134, 52});
            Plaque({X + Inward * 8, Y, 112}, Inward, 158, 18, Surface::Supply, "SHOTGUN");
        }
        else
        {
            Detail(Surface::Trim, {Face, Y, 150}, {8, 108, 78});
            Detail(Surface::Iron, {Face + Inward * 6, Y, 150}, {6, 22, 62});
            // The cathedral actor moves the breaker handle with the power.
        }
    }

    void Vault()
    {
        // A pointed transverse section, repeated at the piers. The diagonals
        // converge on pendants at the centres of four six-metre bays.
        constexpr Point Profile[] = {{0, 450, 824}, {0, 414, 978}, {0, 316, 1126},
                                     {0, 168, 1240}, {0, 0, 1320}};
        for (double Side : {-1.0, 1.0})
        {
            for (int I = 1; I <= 4; ++I)
            {
                const Point A = Profile[I - 1], B = Profile[I];
                Rib(Surface::Wall, {1200, Side * A.Y, A.Z + 34},
                    {1200, Side * B.Y, B.Z + 34}, Length, 48);
                for (double X : {20.0, 600.0, 1200.0, 1800.0, 2380.0})
                    Rib(Surface::Trim, {X, Side * A.Y, A.Z}, {X, Side * B.Y, B.Z}, 42, 44);
            }
            for (double X : {300.0, 900.0, 1500.0, 2100.0})
            {
                for (double Hand : {-1.0, 1.0})
                {
                    const Point Spring{X + 288 * Hand, Side * 450, 824};
                    const Point Haunch{X + 184 * Hand, Side * 308, 1102};
                    Rib(Surface::Trim, Spring, Haunch, 22, 22);
                    Rib(Surface::Trim, Haunch, {X, 0, 1312}, 22, 22);
                }
            }
        }
        Detail(Surface::Trim, {1200, 0, 1310}, {Length, 32, 36});
        for (double X : {300.0, 900.0, 1500.0, 2100.0})
        {
            Detail(Surface::Iron, {X, 0, 900}, {5, 5, 820});
            Detail(Surface::Iron, {X, 0, 490}, {72, 72, 14});
            Detail(Surface::Bulb, {X, 0, 458}, {36, 36, 50});
            Plan.Lamps.push_back({{X, 0, 394}, LampKind::NavePendant});

            for (double Offset : {-90.0, 90.0})
            {
                const double Pane = X + Offset;
                Detail(Surface::Window, {Pane, -474, 470}, {108, 12, 504});
                for (int I = 0; I < 4; ++I)
                    Detail(Surface::Window, {Pane, -474, 733 + I * 22.0}, {96.0 - I * 24, 12, 22});
                Detail(Surface::Iron, {Pane, -466, 470}, {7, 6, 504});
                Detail(Surface::Trim, {Pane, -462, 480}, {120, 10, 15});
                for (double Hand : {-1.0, 1.0})
                {
                    Detail(Surface::Trim, {Pane + 62 * Hand, -472, 470}, {16, 16, 504});
                    Rib(Surface::Trim, {Pane + 62 * Hand, -472, 718}, {Pane, -472, 824}, 20, 16);
                }
            }
            Detail(Surface::Trim, {X, -466, 207}, {350, 28, 22});
        }
    }

    void Arcade()
    {
        for (double X : {600.0, 1200.0, 1800.0})
        {
            Mass(Surface::Trim, {X - 36, -480, 0}, {X + 36, -426, 840});
            Mass(Surface::Trim, {X - 36, 426, 0}, {X + 36, 480, 840});
            for (double Side : {-1.0, 1.0})
            {
                Mass(Surface::Trim, {X - 48, 410 * Side, 0}, {X + 48, 480 * Side, 106}, 840);
                Detail(Surface::Trim, {X, 448 * Side, 822}, {110, 86, 32});
            }
        }

        // The deep centre bay shields the return route. The outer bays keep
        // sight of each cache sign without creating a third ground crossing.
        Mass(Surface::Wall, {600, 480, 0}, {1800, 514, 112}, 460);
        Mass(Surface::Wall, {1040, 480, 112}, {1360, 514, 460});
        Mass(Surface::Trim, {600, 480, 378}, {1040, 514, 460});
        Mass(Surface::Trim, {1360, 480, 378}, {1800, 514, 460});
        for (double X : {820.0, 1580.0})
        {
            for (double Side : {-1.0, 1.0})
            {
                Rib(Surface::Trim, {X + Side * 193, 473, 256}, {X + Side * 147, 473, 332}, 22, 24);
                Rib(Surface::Trim, {X + Side * 147, 473, 332}, {X, 473, 394}, 22, 24);
            }
        }
        Detail(Surface::Iron, {1200, 957, 180}, {490, 6, 64});
        Plan.Signs.push_back({{1200, 952, 180}, -90, "< B    SOUTH AISLE    A >", 31});
        Plan.Lamps.push_back({{1200, 365, 110}, LampKind::EmergencyFill});
        Detail(Surface::Lantern, {1200, 415, 110}, {26, 20, 42});

        // Separate emergency sources in the aisle and the gallery keep both
        // routes readable even with the slab or the screen blocking the nave.
        for (double Z : {0.0, Gallery})
        {
            const double Ceiling = Z == 0 ? 460 : 900;
            Detail(Surface::Iron, {1200, 740, Ceiling - 5}, {72, 36, 10});
            Detail(Surface::Bulb, {1200, 740, Ceiling - 16}, {64, 26, 12});
            Plan.Lamps.push_back({{1200, 740, Ceiling - 92}, LampKind::Work});
            Detail(Surface::Iron, {1200, 955, Z + 96}, {26, 10, 42});
            Detail(Surface::Lantern, {1200, 942, Z + 96}, {18, 16, 32});
            Plan.Lamps.push_back({{1200, 910, Z + 96}, LampKind::EmergencyFill});
        }
    }

    void UpperWalk()
    {
        Mass(Surface::Floor, {0, 480, 460}, {Length, 960, Gallery});
        // A 50 cm curb exceeds step height. Set the handrail back from the
        // lip so a pistol can depress over it when aiming down into the nave.
        Mass(Surface::Rail, {0, 480, Gallery}, {Length, 498, 550});
        Mass(Surface::Iron, {0, 490, 582}, {Length, 498, 592});
        for (double X = 100; X < Length; X += 200)
            Mass(Surface::Rail, {X - 6, 490, 550}, {X + 6, 498, 582});

        // Rank of organ pipes over a solid case, with the loft axe rack beside it.
        Mass(Surface::Iron, {0, 872, Gallery}, {544, 960, 874});
        Detail(Surface::West, {314, 866, 598}, {464, 16, 120});
        for (int I = -6; I <= 6; ++I)
        {
            const double Height = 204 - 26 * (std::abs(I) % 4);
            Detail(Surface::Trim, {314 + I * 32.0, 860, 657 + Height / 2}, {23, 26, Height});
        }
        Detail(Surface::Iron, {314, 855, 602}, {244, 6, 48});
        Plan.Signs.push_back({{314, 850, 602}, -90, "ORGAN LOFT", 27});
        Detail(Surface::Iron, {720, 950, 652}, {204, 20, 212});
        for (double Side : {-1.0, 1.0})
        {
            Rib(Surface::West, {720 - Side * 56, 932, 610}, {720 + Side * 56, 932, 730}, 12, 10);
            Detail(Surface::Trim, {720 + Side * 56, 927, 724}, {54, 14, 32});
        }
        Plan.Signs.push_back({{720, 936, 568}, -90, "AXE RACK", 24});

        // The east screen has actual openings, with a pale recess behind it.
        Detail(Surface::Window, {2086, 954, 702}, {452, 12, 310});
        Mass(Surface::Trim, {1848, 866, Gallery}, {2324, 908, 576}, 822);
        Mass(Surface::Trim, {1848, 866, 822}, {2324, 908, 866});
        Mass(Surface::Trim, {2324, 866, Gallery}, {Length, 960, 866});
        for (int I = 0; I <= 5; ++I)
        {
            const double X = 1861 + 90.0 * I;
            Mass(Surface::Trim, {X - 13, 866, 576}, {X + 13, 908, 822});
            if (I != 5)
            {
                Rib(Surface::Trim, {X, 886, 750}, {X + 45, 886, 822}, 42, 20);
                Rib(Surface::Trim, {X + 90, 886, 750}, {X + 45, 886, 822}, 42, 20);
            }
        }
        Detail(Surface::East, {2086, 862, 566}, {476, 8, 16});
        Detail(Surface::Iron, {2086, 861, 843}, {248, 10, 40});
        Plan.Signs.push_back({{2086, 854, 843}, -90, "CHOIR RAIL", 26});
    }

    void SurveyMarks()
    {
        for (int Metre = 1; Metre < 24; ++Metre)
        {
            const double X = Metre * 100;
            const double Tick = Metre % 5 == 0 ? 44 : 18;
            for (double Y : {-150.0, 150.0, 620.0})
                Detail(Surface::Marker, {X, Y, 0.4}, {5, Tick, 0.8});
            Detail(Surface::Marker, {X, 754, Gallery + 0.4}, {5, Tick, 0.8});
        }
        for (double X : {54.0, Length - 54})
        {
            const Surface Accent = X < Length / 2 ? Surface::West : Surface::East;
            Detail(Accent, {X, LowerY, 0.5}, {14, Width, 1});
            Detail(Accent, {X, UpperY, Gallery + 0.5}, {14, Width, 1});
        }
        // At the foot of either stair the cache is behind the descending
        // player. Point south at the turn before the nave draws them past it.
        for (double X : {315.0, Length - 315})
            for (double Y : {434.0, 502.0})
                for (double Side : {-1.0, 1.0})
                    Rib(Surface::Supply, {X + 46 * Side, Y, 0.5}, {X, Y + 36, 0.5}, 13, 1);
    }

    int ContinuePath(int Previous, Point Feet)
    {
        const int Index = static_cast<int>(Plan.Nodes.size());
        Plan.Nodes.push_back(Feet);
        Plan.Edges.push_back({Previous, Index});
        return Index;
    }

    int StairPath(int Fork, double X, double Inward)
    {
        // A node on each change of grade prevents interpolation across a
        // landing. The middle pair leave 140 cm either side of the turn.
        const double BendX = X - Inward * Run;
        const double LandingX = BendX - Inward * 140;
        int Tip = ContinuePath(Fork, {X, LowerY, 0});
        Tip = ContinuePath(Tip, {(X + BendX) / 2, LowerY, Turn / 2});
        Tip = ContinuePath(Tip, {BendX, LowerY, Turn});
        Tip = ContinuePath(Tip, {LandingX, LowerY, Turn});
        Tip = ContinuePath(Tip, {LandingX, UpperY, Turn});
        Tip = ContinuePath(Tip, {BendX, UpperY, Turn});
        Tip = ContinuePath(Tip, {(X + BendX) / 2, UpperY, (Turn + Gallery) / 2});
        Tip = ContinuePath(Tip, {X, UpperY, Gallery});
        return ContinuePath(Tip, {Plan.Nodes[static_cast<std::size_t>(Fork)].X, UpperY, Gallery});
    }

    int FollowLane(int West)
    {
        const Point Lane = Plan.Nodes[static_cast<std::size_t>(West)];
        int Tip = West;
        for (double X : {600.0, 1200.0, 1800.0})
            Tip = ContinuePath(Tip, {X, Lane.Y, Lane.Z});
        return Tip;
    }

    void Paths()
    {
        Plan.Nodes.push_back({100, 0, 0});
        const int WestNave = ContinuePath(0, Plan.PlayerStart);
        const int WestFork = ContinuePath(WestNave, {225, LowerY, 0});
        const int WestAisle = ContinuePath(WestFork, {225, Plan.Vestry.Y, 0});
        ContinuePath(WestNave, {225, -250, 0});
        ContinuePath(WestAisle, {225, 866, 0});

        const int EastAisle = ContinuePath(FollowLane(WestAisle), {Length - 225, Plan.Breaker.Y, 0});
        ContinuePath(EastAisle, {Length - 225, 866, 0});
        const int EastFork = ContinuePath(EastAisle, {Length - 225, LowerY, 0});
        const int EastNave = ContinuePath(EastFork, {Length - 225, 0, 0});
        ContinuePath(EastNave, {Length - 100, 0, 0});
        const int LastBay = FollowLane(WestNave);
        Plan.Edges.push_back({LastBay, EastNave});
        const int Loft = StairPath(WestFork, 0, 1);
        const int Choir = StairPath(EastFork, Length, -1);
        const int LastGalleryBay = FollowLane(Loft);
        Plan.Edges.push_back({LastGalleryBay, Choir});
    }

    void Build()
    {
        Plan.PlayerStart = {225, 0, 0};
        Plan.WestDoor = {0, 0, 0};
        Plan.SideGate = {Length, 0, 0};
        Plan.Vestry = {90, 740, 0};
        Plan.Breaker = {Length - 90, 740, 0};
        Plan.WestPlanks = {{{112, -216, 0}, {112, -282, 0}}};
        Plan.VestryPlanks = {{{112, 830, 0}, {112, 896, 0}}};
        Plan.BreakerPlanks = {{{Length - 112, 830, 0}, {Length - 112, 896, 0}}};

        Mass(Surface::Floor, {0, -480, -40}, {Length, 960, 0});
        Mass(Surface::Ashlar, {0, -512, 0}, {Length, -480, 1380});
        Mass(Surface::Wall, {0, 960, 0}, {Length, 992, 932});
        Mass(Surface::Wall, {0, 480, 900}, {Length, 960, 932});
        Mass(Surface::Wall, {0, 480, 932}, {Length, 512, 1380});
        Mass(Surface::Wall, {0, -480, 1380}, {Length, 512, 1412});
        EndWall(0, 1);
        EndWall(Length, -1);
        SupplyBay(Plan.Vestry, 1);
        SupplyBay(Plan.Breaker, -1);
        Vault();
        Arcade();
        UpperWalk();
        SurveyMarks();
        Paths();
    }
};
}

const CathedralLayout& Cathedral()
{
    static const CathedralLayout Layout = []
    {
        CathedralLayout Result{};
        CathedralBuilder{Result}.Build();
        return Result;
    }();
    return Layout;
}
}
