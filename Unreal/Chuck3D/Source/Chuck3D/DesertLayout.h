#pragma once
#include "CoreMinimal.h"
#include "DesertAreasData.h"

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
    /** The sand's height at a point (under rock too: it runs on beneath the buttes, and banks up against them as talus). */
    inline float SandZ(float X, float Y)
    {
        const float In = Walk(X, Y), Hub = FMath::Clamp(1.f - FVector2D(X / 9500.f, Y / 8500.f).Size(), 0.f, 1.f);
        // the dune field: three trains, low in the hub's middle (an open pan with the ruins on it), tall where the ground rises to the rock
        const float Edge = FMath::Clamp(1.f - In / 4500.f, 0.f, 1.2f);
        const float Field = FMath::Lerp(.18f, 1.f, FMath::SmoothStep(.05f, .75f, Edge)) * (1.f - .8f * FMath::Clamp((In - 1500.f) / 2000.f, 0.f, 1.f) * FMath::SmoothStep(.45f, .9f, Hub));
        // (2026-12-16: summed, their slipfaces stacked to 54 deg) the small dunes and the big ones meet rather than stack, and they ride half a
        // draa's swell: the steepest sand anywhere in the opening area is about 40 deg (Python port of this function, 300 cm grid)
        float Z = FMath::Max(DuneTrain(X, Y, 5600.f, 780.f, 0.f) * Field, DuneTrain(X, Y, 2300.f, 160.f, 4.3f) * (.5f + .5f * Field)) + .5f * DuneTrain(X * .8f + 900.f, Y, 11000.f, 1300.f, 9.1f, true) * Field * FMath::Clamp(1.f - In / 6000.f, 0.f, 1.f);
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
        // talus: sand banked against the foot of the rock, highest at the face
        const float Out = RockOut(X, Y); if (Out < 2400.f) Z += 300.f * FMath::Square(1.f - FMath::Max(Out, 0.f) / 2400.f) * (1.f - Slot(X, Y) * .8f);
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
            M.Add({FVector(23500.f, 1200.f, 200.f), false});       // E1's tear, just past the slot canyon's end
            M.Add({FVector(40000.f, 0.f, 6000.f), false});         // the big floating pieces over the middle of it
            M.Add({FVector(70000.f, 4000.f, 9000.f), false});
            M.Add({FVector(-15500.f, -5200.f, 0.f), true});        // the oasis's southern Astral edge
            M.Add({FVector(-7400.f, -15500.f, 0.f), true});        // the ruins' western and southern edges
            M.Add({FVector(0.f, -21000.f, 0.f), true});
            return M;
        }();
        return All;
    }

    /** Where he comes and goes (the menu's spots and respawns). At on the sand (Z filled by SandZ), Yaw the engine's. */
    struct FSpot { const TCHAR* Key; const TCHAR* Label; FVector2D At; float Yaw; };
    inline const TArray<FSpot>& Spots()
    {
        static const TArray<FSpot> All = {
            {TEXT("DesertArrival"), TEXT("Desert Arrival"), FVector2D(-5700.f, 2450.f), -14.f},
            {TEXT("DesertHub"), TEXT("Desert Hub"), FVector2D(0.f, 0.f), 0.f},
            {TEXT("DesertNorth"), TEXT("Desert North Canyon"), FVector2D(1400.f, 9200.f), 90.f},
            {TEXT("DesertWest"), TEXT("Desert West Cove"), FVector2D(-9800.f, 1400.f), 180.f},
            {TEXT("DesertSouth"), TEXT("Desert South Pan"), FVector2D(0.f, -9200.f), -90.f},
            {TEXT("DesertEast"), TEXT("Desert Slot Canyon"), FVector2D(9000.f, 300.f), 0.f},
        };
        return All;
    }
}
