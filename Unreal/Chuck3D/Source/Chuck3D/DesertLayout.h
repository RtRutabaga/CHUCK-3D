#pragma once
#include "CoreMinimal.h"
#include "DesertAreasData.h"
#include "DesertEastData.h"

// The Collided Desert's layout (Claude, 2026-12-16; docs/regions/COLLIDED-DESERT.md): the opening desert's walkable ground, the dune
// field over it, the rock that closes it, and the points beyond it that its dunes and mesas must hide. Everything is in the desert's
// own frame (DesertOrigin): X east, Y north, Z up, centimetres; the hub's middle at (0, 0).
//
// The walkable opening area is a union of five shapes (the 2D game's five maps): the hub, the orc camp's canyon to the north, the
// oasis cove to the west, the ruins' pan to the south, and the slot canyon that winds east toward the collision. Rock (buttes and mesas,
// DesertSetting.cpp) fills everything else near them; their faces are the area's edge.
namespace Desert
{
    struct FCapsule { FVector2D A, B; float R; };
    struct FOval { FVector2D C; float Rx, Ry; };

    // ---- the walkable shapes
    inline const TArray<FOval>& Ovals()
    {
        static const TArray<FOval> All = {
            {FVector2D(0.f, 0.f), 9500.f, 8500.f},              // the hub
            {FVector2D(1500.f, 14800.f), 6500.f, 4600.f},       // north: the orc camp's canyon floor
            {FVector2D(-15500.f, 1500.f), 5200.f, 4800.f},      // west: the oasis cove
            {FVector2D(0.f, -15200.f), 7000.f, 5200.f},         // south: the ruins' pan
        };
        return All;
    }
    inline const TArray<FCapsule>& Capsules()
    {
        static const TArray<FCapsule> All = {
            {FVector2D(1200.f, 7000.f), FVector2D(1500.f, 10800.f), 1900.f},     // the necks between the hub and the spokes
            {FVector2D(-8000.f, 1300.f), FVector2D(-11000.f, 1500.f), 1800.f},
            {FVector2D(0.f, -7200.f), FVector2D(0.f, -10600.f), 2300.f},
            // the slot canyon east: narrow, winding, its bends blind (a few metres wide)
            {FVector2D(8200.f, 600.f), FVector2D(10600.f, -300.f), 700.f},
            {FVector2D(10600.f, -300.f), FVector2D(12600.f, 900.f), 420.f},
            {FVector2D(12600.f, 900.f), FVector2D(14600.f, 2100.f), 330.f},
            {FVector2D(14600.f, 2100.f), FVector2D(16800.f, 900.f), 360.f},
            {FVector2D(16800.f, 900.f), FVector2D(19200.f, 1500.f), 420.f},
            {FVector2D(19200.f, 1500.f), FVector2D(21000.f, 1200.f), 520.f},   // (its end: sand-choked until E1 is built)
        };
        return All;
    }
    inline float OvalIn(const FOval& O, const FVector2D& P)   // > 0 inside, roughly centimetres
    {
        const FVector2D D = (P - O.C) / FVector2D(O.Rx, O.Ry); const float L = D.Size(); return (1.f - L) * FMath::Min(O.Rx, O.Ry);
    }
    inline float CapsuleIn(const FCapsule& C, const FVector2D& P)
    {
        const FVector2D AB = C.B - C.A; const float T = FMath::Clamp(FVector2D::DotProduct(P - C.A, AB) / FMath::Max(AB.SizeSquared(), 1.f), 0.f, 1.f);
        return C.R - FVector2D::Distance(P, C.A + AB * T);
    }
    /** How far (cm) a point is inside the walkable opening area; below 0, outside (in rock). */
    inline float Walk(float X, float Y)
    {
        const FVector2D P(X, Y); float Best = -1e9f;
        for (const FOval& O : Ovals()) Best = FMath::Max(Best, OvalIn(O, P));
        for (const FCapsule& C : Capsules()) Best = FMath::Max(Best, CapsuleIn(C, P));
        return Best;
    }
    /** The slot canyon's share of a point (1 in it, 0 away): its floor is flat and its walls are tall fins. */
    inline float Slot(float X, float Y)
    {
        const FVector2D P(X, Y); float Best = -1e9f;
        for (int32 I = 3; I < Capsules().Num(); ++I) Best = FMath::Max(Best, CapsuleIn(Capsules()[I], P) + 900.f);
        return FMath::Clamp(Best / 600.f, 0.f, 1.f) * FMath::Clamp((X - 7600.f) / 1200.f, 0.f, 1.f);
    }

    // ---- noise (deterministic, no tables)
    inline float Hash(int32 X, int32 Y) { uint32 H = uint32(X) * 374761393u + uint32(Y) * 668265263u; H = (H ^ (H >> 13)) * 1274126177u; return float(H ^ (H >> 16)) / 4294967295.f; }
    inline float Noise(float X, float Y)
    {
        const int32 Ix = FMath::FloorToInt(X), Iy = FMath::FloorToInt(Y); float Fx = X - Ix, Fy = Y - Iy; Fx = Fx * Fx * (3 - 2 * Fx); Fy = Fy * Fy * (3 - 2 * Fy);
        return FMath::Lerp(FMath::Lerp(Hash(Ix, Iy), Hash(Ix + 1, Iy), Fx), FMath::Lerp(Hash(Ix, Iy + 1), Hash(Ix + 1, Iy + 1), Fx), Fy);
    }
    inline float Fbm(float X, float Y) { return Noise(X, Y) * .55f + Noise(X * 2.03f + 7.1f, Y * 2.03f + 3.3f) * .3f + Noise(X * 4.1f + 1.7f, Y * 4.1f + 9.2f) * .15f; }

    // ---- the dunes. The wind blows from the west a little north of it, so the crests run roughly north-south, the long gentle
    // windward faces look west into the late sun, and the steep slipfaces (32 degrees, the angle sand rests at) drop away east.
    inline const FVector2D& Wind() { static const FVector2D W = FVector2D(.97f, -.24f).GetSafeNormal(); return W; }
    constexpr float SlipSlope = .62f;   // the lee face's rise over run (about 32 degrees)
    /** One transverse dune train: Period apart, Amp tall (its crest), the slipface on the lee side. */
    inline float DuneTrain(float X, float Y, float Period, float Amp, float Seed, bool bDraa = false)
    {
        const FVector2D P(X, Y), W = Wind(), Q(-W.Y, W.X);
        const float S = FVector2D::DotProduct(P, W) + 1400.f * (Fbm(X / 9000.f + Seed, Y / 9000.f) - .5f) * 2.f, T = FVector2D::DotProduct(P, Q);
        const float Phase = S / Period + .22f * FMath::Sin(T / 6100.f + Seed) + .1f * FMath::Sin(T / 2300.f + Seed * 3.f);
        const float A = Amp * (.45f + .9f * Noise(T / 5200.f + Seed * 5.f, FMath::FloorToFloat(Phase) * .37f));   // the crest's height changes along it (barchanoid)
        const float U0 = Phase - FMath::FloorToFloat(Phase);
        if (bDraa) return A * .5f * (1.f - FMath::Cos(UE_TWO_PI * U0));   // (12-16) a draa: a broad rolling swell the dunes ride on, no slipface of its own
        // (2026-12-16: faces stacked and warped reached 50 deg) the face laid out at .5 so the warp and the dunes riding a draa stay under repose
        const float Lee = FMath::Clamp(A / (.5f * Period), .08f, .45f), U = U0, C = 1.f - Lee;
        if (U < C) { const float V = U / C; return A * (1.f - FMath::Pow(1.f - V, 1.7f)); }   // the windward back: convex up to the brink
        const float V = (U - C) / Lee; return A * (V < .8f ? (.9f - V) / .9f : 2.5f * FMath::Square(1.f - V) / .9f);   // the slipface, straight, its toe rounded
    }
    // ---- (2026-12-16, slice 2) the oasis's pool: a soft blob over the 2D map's water cells, its banks level, its bed a gentle bowl
    constexpr float PoolLevel = -150.f;   // the water's face
    constexpr float PoolDepth = 38.f;     // at its deepest (he wades: it reaches his chest)
    /** The pool's field at a point: 0 well away, 1 deep inside; Wide, a wider one for the level bank and the turf. */
    inline float PoolField(float X, float Y, float Sigma)
    {
        if (X < -17800.f || X > -13200.f || Y < -400.f || Y > 4000.f) return 0.f;
        float F = 0.f;
        for (int32 I = 0; I < DesertAreasData::OasisWaterN; ++I)
        {
            const float Dx = X - DesertAreasData::OasisWater[I][0], Dy = Y - DesertAreasData::OasisWater[I][1];
            F += FMath::Exp(-(Dx * Dx + Dy * Dy) / (2.f * Sigma * Sigma));
        }
        return F;
    }
    inline float Pool(float X, float Y) { return FMath::SmoothStep(.3f, 1.2f, PoolField(X, Y, 190.f)); }
    inline float PoolBank(float X, float Y) { return FMath::SmoothStep(.04f, .35f, PoolField(X, Y, 330.f)); }

    // ---- (2026-12-17, slice 3: DesertEast.cpp) the road east. Past the slot canyon's last bend the way turns north and then east again
    // (the bend blind, so the opening area still sees nothing) into E1: the 2D game's desert_east_1 map, 225 cm a tile, its Astral
    // tear running north-south through the middle with a slab of rained-on city road the only way over.
    inline const TArray<FCapsule>& EastWays()
    {
        static const TArray<FCapsule> All = {
            // (e1b: a first bend north then east let a line from the hub thread the slot) it dips south, then turns back north-east
            {FVector2D(20600.f, 1250.f), FVector2D(21400.f, -250.f), 430.f},
            {FVector2D(21400.f, -250.f), FVector2D(22600.f, 700.f), 450.f},
            {FVector2D(22600.f, 700.f), FVector2D(23700.f, 1850.f), 520.f},
        };
        return All;
    }
    /** E1's open ground (the map inside its border), its edges a little ragged: how far inside (cm). */
    inline float E1In(float X, float Y)
    {
        using namespace DesertEastData;
        const float Xa = E1X0 + .5f * Tile, Xb = E1X0 + (E1W - 1.5f) * Tile, Yb = E1Y0 - .5f * Tile, Ya = E1Y0 - (E1H - 1.5f) * Tile;
        return FMath::Min(FMath::Min(X - Xa, Xb - X), FMath::Min(Y - Ya, Yb - Y)) + 260.f * (Noise(X / 1700.f + 3.1f, Y / 1700.f) - .5f) * 2.f;
    }
    /** (2026-12-17) E2's open ground, as E1In. */
    inline float E2In(float X, float Y)
    {
        using namespace DesertEastData;
        const float Xa = E2X0 + .5f * Tile, Xb = E2X0 + (E2W - 1.5f) * Tile, Yb = E2Y0 - .5f * Tile, Ya = E2Y0 - (E2H - 1.5f) * Tile;
        return FMath::Min(FMath::Min(X - Xa, Xb - X), FMath::Min(Y - Ya, Yb - Y)) + 260.f * (Noise(X / 1700.f + 7.3f, Y / 1700.f + 1.1f) - .5f) * 2.f;
    }
    /** E2's walkable ground: the map, and the gap through the two stages' borders where E1's way out meets E2's way in (Y 1800). */
    inline float E2Walk(float X, float Y)
    {
        if (X < 36500.f) return -1e9f;
        static const FCapsule Gate{FVector2D(37300.f, 1800.f), FVector2D(43300.f, 1800.f), 560.f};   // (the gate canyon through the rock between them)
        return FMath::Max(E2In(X, Y), CapsuleIn(Gate, FVector2D(X, Y)));
    }
    /** The bend and E1 alone (E1's rim was laid out against this, so it stays as it was). */
    inline float EastWalkE1(float X, float Y)
    {
        if (X < 19000.f) return -1e9f;
        float Best = E1In(X, Y); const FVector2D P(X, Y);
        for (const FCapsule& C : EastWays()) Best = FMath::Max(Best, CapsuleIn(C, P));
        return Best;
    }
    /** The bend, E1 and E2 alone (E2's rim was laid out against this, so it stays as it was). */
    inline float EastWalkE2(float X, float Y) { return X < 19000.f ? -1e9f : FMath::Max(EastWalkE1(X, Y), E2Walk(X, Y)); }
    /** (2026-12-19) E3's open ground, as E1In. */
    inline float E3In(float X, float Y)
    {
        using namespace DesertEastData;
        const float Xa = E3X0 + .5f * Tile, Xb = E3X0 + (E3W - 1.5f) * Tile, Yb = E3Y0 - .5f * Tile, Ya = E3Y0 - (E3H - 1.5f) * Tile;
        return FMath::Min(FMath::Min(X - Xa, Xb - X), FMath::Min(Y - Ya, Yb - Y)) + 260.f * (Noise(X / 1700.f + 11.7f, Y / 1700.f + 4.4f) - .5f) * 2.f;
    }
    /** E3's walkable ground: the map, and the gate canyon through the rock between E2's way out and E3's way in (Y 1800). */
    inline float E3Walk(float X, float Y)
    {
        if (X < 56500.f) return -1e9f;
        static const FCapsule Gate{FVector2D(57300.f, 1800.f), FVector2D(63300.f, 1800.f), 560.f};
        return FMath::Max(E3In(X, Y), CapsuleIn(Gate, FVector2D(X, Y)));
    }
    // E4 has its own floor beyond the end of the sand grid at 84000.
    constexpr float E4Top = 900.f, E4Lava = 735.f, E4Lane = 1800.f;
    inline float E4Gate(float X, float Y)
    {
        static const FCapsule Gate{FVector2D(78000, E4Lane), FVector2D(84600, E4Lane), 650.f};
        return CapsuleIn(Gate, FVector2D(X,Y));
    }
    // (2026-12-22, E5: DesertEast5.cpp) the courtyard of a world he never visited, past E4's last bank. Its ground is E4's
    // height; the courtyard's walls 7.5 m to the wall-walk, square towers at its corners; east of it the tear (lava pours into
    // its north end), crossed only on a ship's fallen yard from the east wall-walk to a length of ship's deck on the far bank.
    constexpr float E5G = 900.f;                                       // the ground, both banks
    constexpr float CourtX0 = 102200.f, CourtX1 = 107000.f, CourtY0 = -600.f, CourtY1 = 4200.f;   // the walls' outer faces
    constexpr float CourtWall = 240.f, CourtWalk = 1650.f, CourtTower = 380.f, CourtTowerTop = 2350.f;
    constexpr float E5TearX0 = 107200.f, E5TearX1 = 110800.f;        // the west patch ends, the east patch's ground begins
    constexpr float E5DeckTop = 1400.f;                                // the wreck's deck at the checkpoint (110400, 1800); it slopes
    constexpr float E5SparX0 = 106780.f, E5SparX1 = 109640.f, E5SparZ0 = 1652.f, E5SparZ1 = 1475.f, E5SparHalf = 20.f;
    // (2026-12-23, DesertWreck.cpp) a point of the ship (ShipSetting.h's frame) where she lies; the deck's edge over the sail he
    // climbs down; the sand thrown up round her
    FVector Wreck(float X, float Y, float Z);
    FVector WreckSail();
    float WreckBerm(float X, float Y);
    // (2026-12-23, DesertEast6.cpp) E6, the frozen world: its ground from E5's east patch on; the glacier's top at its west face, the
    // frozen fall he climbs there, the pool's ice; how much snow is at a point, its ground's height, the ice channel's middle
    constexpr float E6X0 = 116850.f, E6X1 = 133200.f, E6Y0 = -6800.f, E6Y1 = 8200.f, E6Top = 1520.f, E6PoolZ = 880.f, E6FallY = 1950.f;
    float E6Snow(float X, float Y);
    float E6Z(float X, float Y);
    float E6Ground(float X, float Y);
    float E6ChuteY(float X);
    // (2026-12-24, DesertEast7.cpp) E7, nine worlds: its ground from the frozen range's pass on; the mast's top, the jungle's ledge, the
    // awning, the shop's roof
    constexpr float E7X0 = 136900.f, E7X1 = 153600.f, E7Y0 = -3400.f, E7Y1 = 7000.f, E7G = 900.f, E7Top = 1350.f, E7Ledge = 1340.f, E7Awn = 1080.f, E7Roof = 1500.f;
    float E7Z(float X, float Y);
    // (2026-12-25, DesertEast8.cpp) E8, the archipelago: its islands' ground, and where the piece adrift K is T seconds into its clock
    float E8Ground(float X, float Y);
    FVector E8Drift(int32 K, float T);
    constexpr float E8WallZ = 1740.f;   // the castle's wall-walk
    constexpr float E5EastX1 = 117000.f;                               // the east patch's end (E6 follows)
    // (2026-12-23, DesertCastle.cpp) the woodland the court came with: how much of it is at a point (0 the desert's sand .. 1), the
    // raggedness of its torn edges, and the castle's island over the Astral
    constexpr float E5WoodY0 = -2200.f, E5WoodY1 = 5800.f, E5RoofRise = 560.f;
    inline const FVector E5CastleAt(111500.f, -9500.f, 400.f);
    float Wood(float X, float Y);
    float WoodEdge(float X, float Y);
    inline bool InCourt(float X, float Y) { return X > CourtX0 && X < CourtX1 && Y > CourtY0 && Y < CourtY1; }
    /** How far (cm) a point is inside the road east's sandy ground, through E3. */
    inline float EastWalk(float X, float Y) { return X < 19000.f ? -1e9f : FMath::Max(EastWalkE2(X, Y), E3Walk(X, Y)); }
    /** (E3) the rift torn through the Feywild mass from rim to rim, jumped on a sand skate from the ramp dune (BowlZ): its middle
     * line's X at a Y, and its half width (cm); at the crossing (Y 1800) both are fixed, so the hops are what they were built for. */
    constexpr float RiftY = 1800.f, RiftX0 = 74675.f, RiftHalfW = 860.f, RiftHalfE = 720.f;
    inline float RiftCalm(float Y) { return FMath::SmoothStep(500.f, 1500.f, FMath::Abs(Y - RiftY)); }
    inline float RiftX(float Y) { return RiftX0 + RiftCalm(Y) * 250.f * (Noise(Y / 2600.f + 3.3f, 1.7f) - .5f) * 2.f; }
    /** How far inside the rift a point is (cm; below 0 outside), the west and east half widths apart. */
    inline float RiftIn(float X, float Y)
    {
        const float K = RiftCalm(Y), D = X - RiftX(Y);
        const float W = (D < 0.f ? RiftHalfW : RiftHalfE) + K * 120.f * (Noise(Y / 900.f + 8.1f, X / 4000.f) - .5f) * 2.f;
        return W - FMath::Abs(D);
    }
    /** E1's tile at a point ('#' outside it): the mask's letters (DesertEastData.h). */
    char E1Tile(float X, float Y);
    char E2Tile(float X, float Y);
    char E3Tile(float X, float Y);
    /** (E3) how much of the Feywild's mass is at a point (0..1), and of its glow pools. */
    float Fey(float X, float Y);
    float GlowPool(float X, float Y);
    /** (E2) how much of Chult's jungle is at a point (0..1, the map's jungle cells softened) and of its stream. */
    float Jungle(float X, float Y);
    float Stream(float X, float Y);
    /** The Astral tear's share of a point (0 sound ground, 1 open Astral); its ragged edge lies about .5. */
    float Tear(float X, float Y);
    /** E1's sand: low dunes on a floor that climbs gently east, the 2D game's dune cells heaped up. */
    float EastZ(float X, float Y);
    /** The slab's top at a point (desert frame) if the road slab is under it; else a very low number. */
    float SlabTop(float X, float Y);

    // (2026-12-16, slice 2) Form: 0 a butte or mesa, its foot in a talus apron; 1 the same with a narrower upper tier over a bench;
    // 2 a hoodoo: a thin pinnacle under a wider cap of harder rock
    struct FMesa { FVector2D C; float R, Height, Yaw, Squash, Seed; int32 Form = 0; };
    /** (slice 2) The natural arch over the hub's south-east: its feet, its rise. */
    inline FVector2D ArchA() { return FVector2D(3300.f, -7300.f); }
    inline FVector2D ArchB() { return FVector2D(5200.f, -5900.f); }
    constexpr float ArchRise = 1150.f;
    const TArray<FMesa>& Mesas();   // DesertSetting.cpp
    /** The rock's footprint at the ground: how far outside every mesa (cm); below 0 under one. */
    float RockOut(float X, float Y);
    // ---- (2026-12-30) the trough in the hub's south-east: a blowout the wind has scoured along its own way between two banks, each
    // steep on the inside (the angle sand rests at) and gentle outside: the sand skates' half pipe (SandSkate.cpp). In its frame S
    // runs along it, T across.
    constexpr float TroughHalf = 1300.f, TroughRise = 470.f, TroughLen = 1250.f;   // its middle to a crest; floor to crest; the full height kept this far each way
    inline const FVector2D& TroughAt() { static const FVector2D C(2900.f, -2900.f); return C; }
    inline FVector2D TroughST(float X, float Y) { const FVector2D D = FVector2D(X, Y) - TroughAt(), W = Wind(); const float S = FVector2D::DotProduct(D, W); return FVector2D(S, FVector2D::DotProduct(D, FVector2D(-W.Y, W.X)) - 110.f * FMath::Sin(S / 900.f)); }
    inline float TroughZ(float X, float Y, float Z)
    {
        const FVector2D Q = TroughST(X, Y); const float S = FMath::Abs(float(Q.X)), D = FMath::Abs(float(Q.Y)); if (S > 2500.f || D > 3200.f) return Z;
        const float Keep = 1.f - FMath::SmoothStep(TroughLen, 2450.f, S), Top = TroughRise + 45.f * FMath::Sin(Q.X / 610.f + (Q.Y > 0.f ? 0.f : 2.1f));
        // across: a level floor, a curve up to the slope (its steepness growing evenly), the slope straight to the crest
        constexpr float Floor = 230.f, Curve = 560.f, Straight = TroughHalf - Floor - Curve; const float M = Top / (Curve * .5f + Straight);
        const float U = FMath::Clamp(D - Floor, 0.f, Curve), In = M * U * U / (2.f * Curve) + M * FMath::Max(0.f, D - Floor - Curve);
        const float Want = D <= TroughHalf ? 5.f + In : FMath::Max(Z, 5.f + Top - (D - TroughHalf) * .3f);
        return FMath::Lerp(Z, Want, Keep);
    }
    // ---- (2026-12-31) E3's half pipe and its jump (the user: "rework this sandy area into half pipe-esque dunes ... then have a ramp-esque
    // dune to the side that after building up speed chuck can sandskate on and jump making a big jump to the other side of the astral
    // canyon"): south of the Feywild's ground, on the rift's west bank. A trough running north and south; its east bank is a wall to
    // the south and, beside it, lower and straighter, the ramp out over the rift; on the far bank the sand lies banked to land on.
    constexpr float BowlX = 71800.f, BowlHalf = 1300.f, BowlRise = 470.f, BowlFloor = 690.f, BowlY0 = -3300.f, BowlY1 = -1600.f;   // its middle; to a crest; full height between Y0 and Y1
    constexpr float RampY0 = -2500.f, RampLen = 1400.f, RampRise = 335.f;   // the ramp north of Y0: its lip this far east of the middle, this high
    inline float BowlMid(float Y) { return BowlX + 55.f * FMath::Sin(Y / 520.f); }
    inline float BowlRamp(float Y) { return FMath::SmoothStep(RampY0 - 260.f, RampY0, Y); }   // 0 the wall, 1 the ramp
    inline float BowlKeep(float Y) { return FMath::SmoothStep(-3900.f, BowlY0, Y) * (1.f - FMath::SmoothStep(BowlY1, -1020.f, Y)); }
    /** On the way off the ramp and over the rift to the far bank: he may leave the ground here. */
    inline bool BowlJump(float X, float Y) { return X > BowlX + 700.f && X < 76200.f && Y > RampY0 - 220.f && Y < -900.f; }
    inline bool InBowl(float X, float Y) { return X > 69300.f && X < 78000.f && Y > -4000.f && Y < -900.f; }
    inline float BowlZ(float X, float Y, float Z)
    {
        if (!InBowl(X, Y)) return Z;
        if (X > 74700.f)   // the far bank: highest at the brink, falling gently away from it
        {
            const float K = FMath::SmoothStep(-4000.f, -3300.f, Y) * (1.f - FMath::SmoothStep(-1500.f, -900.f, Y)) * (1.f - FMath::SmoothStep(77000.f, 78000.f, X));
            return FMath::Lerp(Z, 705.f + 150.f * (1.f - FMath::SmoothStep(75200.f, 77300.f, X)), K);
        }
        const float Keep = BowlKeep(Y), D = X - BowlMid(Y), A = FMath::Abs(D);
        const auto Bank = [A](float Top, float Half, float Curve, float Back, float Round)
        {
            constexpr float Floor = 230.f; const float M = Top / (Half - Floor - Curve * .5f), U = FMath::Clamp(A - Floor, 0.f, Curve);
const float In = M * U * U / (2.f * Curve) + M * FMath::Max(0.f, A - Floor - Curve), Off = Top - (A - Half) * Back;
            const float T = FMath::Max(0.f, 1.f - FMath::Abs(In - Off) / Round); return FMath::Min(In, Off) - .25f * Round * T * T;   // (the brink a little rounded)
        };
        const float Wall = Bank(BowlRise + 30.f * FMath::Sin(Y / 430.f + (D > 0.f ? 0.f : 2.1f)), BowlHalf, 560.f, D > 0.f ? .6f : .3f, 70.f);
        const float Up = D > 0.f ? FMath::Lerp(Wall, Bank(RampRise, RampLen, 620.f, .62f, 30.f), BowlRamp(Y)) : Wall;
        const float Want = A <= BowlHalf ? BowlFloor + Up : FMath::Max(Z, BowlFloor + Up);
        return FMath::Lerp(Z, Want, Keep);
    }
    /** The sand's height at a point (under rock too: it runs on beneath the buttes, and banks up against them as talus). */
    inline float SandZ(float X, float Y)
    {
        const float In = Walk(X, Y), Hub = FMath::Clamp(1.f - FVector2D(X / 9500.f, Y / 8500.f).Size(), 0.f, 1.f);
        // the dune field: three trains, low in the hub's middle (an open pan with the ruins on it), tall where the ground rises to the rock
        const float Edge = FMath::Clamp(1.f - In / 4500.f, 0.f, 1.2f);
        const float Field = FMath::Lerp(.18f, 1.f, FMath::SmoothStep(.05f, .75f, Edge)) * (1.f - .8f * FMath::Clamp((In - 1500.f) / 2000.f, 0.f, 1.f) * FMath::SmoothStep(.45f, .9f, Hub));
        // (2026-12-16: summed, their slipfaces stacked to 54 deg) the small dunes and the big ones meet rather than stack, and they ride half a
        // draa's swell: the steepest sand anywhere in the opening area is about 40 deg (Python port of this function, 300 cm grid)
        // Bow successive brinks across the wind. Fade the displacement out at the arrival slide,
        // the cove and the eastern slot. Smaller dunes curl past the ends of the larger ones.
        const float Across = X * .24f + Y * .97f;
        const float Bend = Field * (1.f - FMath::SmoothStep(9500.f, 15000.f, X))
            * FMath::SmoothStep(-13500.f, -10500.f, X)
            * FMath::SmoothStep(3600.f, 6000.f, float(FVector2D(X + 6400.f, Y - 2600.f).Size()));
        const float Bow = Bend * (310.f * FMath::Sin(Across / 1700.f + X / 4300.f)
            + 95.f * FMath::Sin(Across / 710.f));
        const float High = DuneTrain(X + Bow, Y, 5600.f, 780.f, 0.f) * Field;
        const float Low = DuneTrain(X - .6f * Bow, Y, 2300.f, 160.f, 4.3f) * (.5f + .5f * Field);
        float Z = FMath::Max(High, Low) + .5f * DuneTrain(X * .8f + 900.f, Y, 11000.f, 1300.f, 9.1f, true) * Field * FMath::Clamp(1.f - In / 6000.f, 0.f, 1.f);
        // the arrival dune: a big barchan on the hub's west side, its slipface toward the hub (he comes down it when he arrives).
        // (2026-12-16: the first one's face reached 50 deg where its height fell off toward the horns) the brink's height falls
        // toward the horns, the back rises to it, and the face falls from it at the repose slope measured along the steepest way
        {
            const FVector2D W = Wind(), Pp(X, Y), C0(-6400.f, 2600.f);
            const auto ShAt = [&](const FVector2D& Q) { const FVector2D D = Q - C0; const float S = FVector2D::DotProduct(D, W), T = FVector2D::DotProduct(D, FVector2D(-W.Y, W.X)); return S + .9f * FMath::Square(T / 3600.f) * 1500.f; };
            const FVector2D D = Pp - C0; const float T = FVector2D::DotProduct(D, FVector2D(-W.Y, W.X));
            const float Sh = ShAt(Pp), G = FMath::Max(.5f, FVector2D(ShAt(Pp + FVector2D(10.f, 0.f)) - Sh, ShAt(Pp + FVector2D(0.f, 10.f)) - Sh).Size() / 10.f);
            const float Brink = 950.f * FMath::Square(FMath::Clamp(1.f - FMath::Square(T / 3600.f), 0.f, 1.f));
            float H = 0.f; if (Sh > -4200.f && Sh <= 0.f) H = Brink * (1.f - FMath::Pow(-Sh / 4200.f, 1.7f)); else if (Sh > 0.f) H = FMath::Max(0.f, Brink - Sh * G * SlipSlope * .92f);
            Z = FMath::Max(Z, H + Z * .25f * (1.f - H / 950.f));
        }
        Z = TroughZ(X, Y, Z);
        Z += 220.f * (Fbm(X / 14000.f, Y / 14000.f) - .5f) + 300.f * FMath::SmoothStep(0.f, 1.f, FMath::Clamp(-In / 4000.f, 0.f, 1.f));
        // the spokes' floors: the camp's canyon a hard gravel floor, the oasis a hollow, the ruins' pan level
        const auto Flat = [&](const FOval& O, float Level, float Keep) { const float K = FMath::SmoothStep(0.f, 1.f, FMath::Clamp(OvalIn(O, FVector2D(X, Y)) / 2200.f, 0.f, 1.f)); Z = FMath::Lerp(Z, Level + Z * Keep, K); };
        Flat(Ovals()[1], 60.f, .25f); Flat(Ovals()[2], -160.f, .2f); Flat(Ovals()[3], 40.f, .15f);
        // (2026-12-16, the sightline audit) the cove's rim sand kept low: from 15 m up there the east's high fragments showed over the hub's far wall
        { const float K = FMath::SmoothStep(0.f, 1.f, FMath::Clamp((OvalIn(Ovals()[2], FVector2D(X, Y)) + 2500.f) / 2000.f, 0.f, 1.f)); Z = FMath::Lerp(Z, FMath::Min(Z, 950.f + .15f * FMath::Max(Z - 950.f, 0.f)), K); }
        // (2026-12-16, slice 2) the oasis's pool: a level bank round it, then its bed
        { const float B = PoolBank(X, Y); if (B > 0.f) { Z = FMath::Lerp(Z, PoolLevel + 7.f, B); Z = FMath::Lerp(Z, PoolLevel - PoolDepth, Pool(X, Y)); } }
        // the slot canyon's floor: wind-packed, level, climbing a little toward the east
        Z = FMath::Lerp(Z, 120.f + (X - 8000.f) * .02f, Slot(X, Y));
        // (2026-12-17, slice 3) the road east's own floor past the slot canyon
        if (X > 19000.f) { const float E = EastWalk(X, Y); if (E > -3000.f) Z = FMath::Lerp(Z, EastZ(X, Y), FMath::SmoothStep(-3000.f, -200.f, E)); }
        // talus: sand banked against the foot of the rock, highest at the face
        const float Out = RockOut(X, Y); if (Out < 2400.f) Z += 300.f * FMath::Square(1.f - FMath::Max(Out, 0.f) / 2400.f) * (1.f - Slot(X, Y) * .8f);
        Z = BowlZ(X, Y, Z);
        // The camp approach crosses the toe of a dune. Ease the steep slipface
        // into a curved apron between the north checkpoint and the tent floor.
        if (X > -2100.f && X < 2350.f && Y > 9200.f && Y < 12700.f)
        {
            const float BlendX = FMath::SmoothStep(-2100.f, -600.f, X) * (1.f - FMath::SmoothStep(1400.f, 2350.f, X));
            const float BlendY = FMath::SmoothStep(9200.f, 10400.f, Y) * (1.f - FMath::SmoothStep(11700.f, 12700.f, Y));
            const float T = (Y - 10800.f) / 1500.f;
            const float Toe = X + 380.f * T + 460.f * T * T;
            const float Floor = 312.f - 185.f * FMath::SmoothStep(10000.f, 12300.f, Y);
            const float Shoulder = 310.f * (1.f - FMath::SmoothStep(-950.f, 1500.f, Toe));
            Z = FMath::Lerp(Z, Floor + Shoulder, BlendX * BlendY);
        }
        // (slice 3) the tear: the sand breaks off and drops away into the Astral
        if (X > 26000.f && X < 82000.f) { const float T = Tear(X, Y); if (T > .3f) { const float Lip = (X > 72500.f && X < 77000.f) ? FMath::Lerp(.12f, 1.f, RiftCalm(Y)) : 1.f; /* (12-19: at E3's crossing the banks' brinks are crisp, to jump from) */ Z -= 120.f * Lip * FMath::SmoothStep(.35f, .6f, T) + 2000.f * FMath::SmoothStep(.6f, .8f, T); } }   // (the brink rounded; past .6 no sand is built)
        if (X > 79000.f)
            Z = FMath::Lerp(Z, E4Top, FMath::SmoothStep(79000.f, 83200.f, X)
                * (1.f - FMath::SmoothStep(1800.f, 3500.f, FMath::Abs(Y - E4Lane))));
        return Z;
    }

    // ---- what the opening area must never see: points across the whole collision to the east (E1-E8 and the trio's rift, the
    // fragments that hang over them) and the opening area's own torn edges, which only the spokes that hold them may see.
    struct FMark { FVector At; bool bLocal; };
    inline const TArray<FMark>& Marks()
    {
        static const TArray<FMark> All = []()
        {
            TArray<FMark> M;
            for (int32 I = 0; I < 8; ++I) for (int32 J = 0; J < 4; ++J)   // the collision east: a box of fragments, some of them high
                M.Add({FVector(26000.f + I * 9000.f, -14000.f + J * 9500.f, (J % 2 ? 400.f : 1600.f) + 900.f * I * (I % 3 == 2)), false});
            M.Add({FVector(30850.f, 4500.f, 200.f), false});       // (slice 3) E1's tear north of the slab, the slab's lamps, its south
            M.Add({FVector(29900.f, 2500.f, 1050.f), false});
            M.Add({FVector(31800.f, 1600.f, 1000.f), false});
            M.Add({FVector(30850.f, -1500.f, 200.f), false});
            M.Add({FVector(23900.f, 1850.f, 500.f), false});       // E1's way in, past the bend
            M.Add({FVector(40000.f, 0.f, 6000.f), false});         // the big floating pieces over the middle of it
            M.Add({FVector(70000.f, 4000.f, 9000.f), false});
            M.Add({FVector(94500, 4400, 4600), false}); // E4 lava fall
            M.Add({FVector(89000, E4Lane, E4Top), false});
            M.Add({FVector(CourtX1, CourtY1, CourtTowerTop + 110.f), false});   // (E5) the courtyard's NE tower and the castle across the Astral
            M.Add({FVector(CourtX1, CourtY1, CourtTowerTop + E5RoofRise), false});   // (12-23) its slate roof
            M.Add({FVector(111500.f, -9500.f, 3600.f), false});
            M.Add({FVector(126000.f, 9700.f, 4600.f), false}); M.Add({FVector(135200.f, 5000.f, 4600.f), false});       // (E6) the frozen world's peaks
            M.Add({FVector(143150.f, 1400.f, 2660.f), false}); M.Add({FVector(145500.f, 1420.f, 2800.f), false}); M.Add({FVector(149400.f, 1250.f, 2240.f), false});   // (E7) the city block, the mast, the shop's gable
            M.Add({FVector(158000.f, -4300.f, 2260.f), false}); M.Add({FVector(165300.f, 1350.f, 1950.f), false}); M.Add({FVector(170600.f, 9800.f, 3600.f), false}); M.Add({FVector(187000.f, 2600.f, 5100.f), false}); M.Add({FVector(189300.f, 8200.f, 2900.f), false}); M.Add({FVector(186200.f, 7100.f, 2900.f), false}); M.Add({FVector(188900.f, -4600.f, 3000.f), false});   // (E8) the city's piece, the castle's firs, the far jungle, the trio's light
            M.Add({FVector(-15500.f, -5200.f, 0.f), true});        // the oasis's southern Astral edge
            M.Add({FVector(-7400.f, -15500.f, 0.f), true});        // the ruins' western and southern edges
            M.Add({FVector(0.f, -21000.f, 0.f), true});
            return M;
        }();
        return All;
    }

    /** Where he comes and goes (the menu's spots and respawns). At on the sand (Z filled by SandZ), Yaw the engine's. */
    struct FSpot { const TCHAR* Key; const TCHAR* Label; FVector2D At; float Yaw; float Z = -1e9f; };   // (12-22) Z: a floor above the sand's (E5's wall-walk, the ship's deck)
    inline const TArray<FSpot>& Spots()
    {
        static const TArray<FSpot> All = {
            {TEXT("DesertArrival"), TEXT("Desert Arrival"), FVector2D(-5700.f, 2450.f), -14.f},
            {TEXT("DesertHub"), TEXT("Desert Hub"), FVector2D(0.f, 0.f), 0.f},
            {TEXT("DesertNorth"), TEXT("Desert North Canyon"), FVector2D(1400.f, 9200.f), 90.f},
            {TEXT("DesertWest"), TEXT("Desert West Cove"), FVector2D(-9800.f, 1400.f), 180.f},
            {TEXT("DesertSouth"), TEXT("Desert South Pan"), FVector2D(0.f, -9200.f), -90.f},
            {TEXT("DesertEast"), TEXT("Desert Slot Canyon"), FVector2D(9000.f, 300.f), 0.f},
            {TEXT("DesertE1"), TEXT("Desert First Tear"), FVector2D(24400.f, 1850.f), 0.f},   // (slice 3)
            {TEXT("DesertE2"), TEXT("Desert Jungle Wedge"), FVector2D(43000.f, 1800.f), 0.f},   // (2026-12-17, E2)
            {TEXT("DesertE3"), TEXT("Desert Feywild Mass"), FVector2D(63200.f, 1800.f), 0.f},   // (2026-12-19, E3)
            {TEXT("DesertE3Rift"), TEXT("Desert Feywild Rift"), FVector2D(72150.f, -960.f), -90.f},   // (E3: the rift's west bank, at the north end of the half pipe)
            {TEXT("DesertE3East"), TEXT("Desert Feywild East"), FVector2D(77300.f, 1800.f), 0.f},   // (E3: past the rift; far enough east that a fall from the cap or the butte comes back west of it)
            {TEXT("DesertE4"), TEXT("Desert Phlegethos"), FVector2D(85200, E4Lane), 0.f},
            {TEXT("DesertE5"), TEXT("Desert Courtyard"), FVector2D(100900.f, E4Lane), 0.f},   // (2026-12-22, E5) before the west gate
            {TEXT("DesertE5Wall"), TEXT("Desert Battlements"), FVector2D(106100.f, CourtY1 - CourtWall * .5f), 0.f, CourtWalk},   // on the north wall-walk by the NE tower
            {TEXT("DesertE5Deck"), TEXT("Desert Ship Deck"), FVector2D(110400.f, E4Lane), 0.f, E5DeckTop},   // past the yard, on the deck
            {TEXT("DesertE6"), TEXT("Desert Frozen World"), FVector2D(117700.f, E4Lane), 0.f, E5G},   // (2026-12-23, E6)
            {TEXT("DesertE6Ice"), TEXT("Desert Glacier"), FVector2D(120650.f, 2300.f), 30.f, E6Top + 8.f},   // on the glacier, before the ice channel
            {TEXT("DesertE7"), TEXT("Desert Nine Worlds"), FVector2D(137300.f, E4Lane), 0.f, E7G},   // (2026-12-24, E7)
            {TEXT("DesertE7Ship"), TEXT("Desert Mast"), FVector2D(144050.f, E4Lane + 60.f), 0.f, E7G},   // past the wall run, before the ratlines
            {TEXT("DesertE8"), TEXT("Desert Archipelago"), FVector2D(153150.f, E4Lane), 0.f, E7G},   // (2026-12-25, E8) at the torn shore, the causeway before him
            {TEXT("DesertE8Jungle"), TEXT("Desert Jungle Island"), FVector2D(157400.f, 2400.f), 0.f, 930.f},   // before the pieces adrift
            {TEXT("DesertE8Temple"), TEXT("Desert Temple Floor"), FVector2D(160500.f, 2400.f), 0.f, 940.f},   // before the wind
            {TEXT("DesertE8Castle"), TEXT("Desert Broken Tower"), FVector2D(163700.f, 2400.f), 0.f, E8WallZ},   // on it, the wall and the leaf ahead
            {TEXT("DesertE8Ice"), TEXT("Desert Frozen Island"), FVector2D(168700.f, 2400.f), 0.f, 950.f},
            {TEXT("DesertE8Shore"), TEXT("Desert Last Shore"), FVector2D(173500.f, 2000.f), 0.f, 980.f},
            {TEXT("DesertTrio"), TEXT("Desert Rift Shelf"), FVector2D(180350.f, 2350.f), 0.f, 976.f},   // (2026-12-25) the middle of the last fight's floor
        };
        return All;
    }
}
