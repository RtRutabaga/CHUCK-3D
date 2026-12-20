#include "CitySetting.h"
#include "CityDayKit.h"
#include "CityTraffic.h"
#include "FeySpores.h"
#include "ChuckClimbable.h"
#include "ChuckCharacter.h"
#include "Animation/AnimSequence.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

// The day city's heights (Claude, 2026-12-13; docs/regions/CITY.md building orders 4 and 7): D5, the broken overpass south
// of D1 (the 2D game's City Day 5: "the point at which the committed jump becomes load-bearing"), and the four high points
// the crane left: the clock tower on D2's arch, the statue's column in the plaza, the window cleaners' cradle on a glass
// tower on D1, and the spire of the city's tallest tower north of the plaza. All day-local (DayLocal), as CityDay.cpp.
//
// Walls: drawn only. Solid: hidden collision. Ground, Props: both. Each way up is a route in HighRoutes, which the trial
// -ChuckCityEscapeTest -ChuckEscapeHigh climbs as a player does.
using namespace City;
using namespace CityDayKit;

namespace
{
    const FColor HConc = DK(DSlab, .6f, .59f, .56f), HConcDark = DK(DSlab, .42f, .41f, .39f), HGalv = DK(DPaint, .24f, .25f, .26f), HYellow = DK(DPaint, .78f, .58f, .06f);
    const FColor HGirder = DK(DPaint, .16f, .22f, .2f), HRebar = DK(DMetal, .35f, .18f, .08f), HGreen = DK(DPaint, .03f, .2f, .11f), HWhite = DK(DPaint, .8f, .8f, .78f);
    const FColor HRed = DK(DPaint, .55f, .06f, .04f), HGrate = DK(DPaint, .3f, .3f, .3f), HPale = DK(DStone, .9f, .88f, .83f), HFin = DK(DStone, .7f, .68f, .64f);
    const FColor HSlate = DK(DSlab, .22f, .25f, .27f), HVerdigris = DK(DPaint, .1f, .16f, .13f), HBand = DK(DGlow, .9f, .68f, .4f), HDial = DK(DGlow, .62f, .58f, .5f);
    constexpr float OvZ = 900.f, OvY0 = -12400.f, OvY1 = -10600.f, RampX0 = 3400.f, RampX1 = 4600.f;

    // The field of Astral blocks over a rectangle (day-local), stepping down with the distance from what still stands.
    void AstralField(FMapSurf& S, FRandomStream& R, float X0, float Y0, float X1, float Y1, TFunctionRef<float(float, float)> Dist, float Cell = 300.f)
    {
        const float Hc = Cell * .5f;
        for (float X = X0 + Hc; X < X1; X += Cell)
            for (float Y = Y0 + Hc; Y < Y1; Y += Cell)
            {
                // (blocks of every size, so that from above it is no grid: a cell whole, in halves or in quarters, some stood up)
                const int32 Cut = R.RandRange(0, 5), Nx = Cut == 1 || Cut >= 4 ? 2 : 1, Ny = Cut == 2 || Cut >= 4 ? 2 : 1;
                for (int32 I = 0; I < Nx; ++I) for (int32 J = 0; J < Ny; ++J)
                {
                    const float Bx = X + ((I + .5f) / Nx - .5f) * Cell, By = Y + ((J + .5f) / Ny - .5f) * Cell, Dd = Dist(Bx, By);
                    if (Dd < 0.f) continue;
                    const float Top = R.FRandRange(-120.f, 40.f) - FMath::FloorToInt(Dd / 300.f) * 130.f - (R.FRand() < .16f && Dd > 600.f ? R.FRandRange(120.f, 320.f) : 0.f);
                    S.Box(DayLocal(Bx + R.FRandRange(-30.f, 30.f), By + R.FRandRange(-30.f, 30.f), Top - 700.f), FVector(Hc / Nx + 22.f, Hc / Ny + 22.f, 700.f), R.FRandRange(-11.f, 11.f), DayAstral);
                }
            }
    }
    // One tier of a tower: its mass, windows on its four sides, piers between every few of them.
    void Tier(FMapSurf& Walls, FMapSurf& Solid, float X0, float Y0, float X1, float Y1, float Z0, float Z1, const FColor& Col, const FColor& Frame, float ColW = 270.f, float RowH = 400.f, float Piers = 0.f)
    {
        DBlock(Walls, DayLocal(X0, Y0, Z0), DayLocal(X1, Y1, Z1), Col); DBlock(Solid, DayLocal(X0, Y0, Z0), DayLocal(X1, Y1, Z1), Col);
        const int32 Rows = FMath::Max(1, FMath::FloorToInt((Z1 - Z0 - 260.f) / RowH));
        const float Za = Z0 + (Z1 - Z0 - Rows * RowH) * .5f, Zb = Za + Rows * RowH;
        const int32 Cx = FMath::Max(1, FMath::FloorToInt((X1 - X0 - 200.f) / ColW)), Cy = FMath::Max(1, FMath::FloorToInt((Y1 - Y0 - 200.f) / ColW));
        const float Mx = (X0 + X1) * .5f, My = (Y0 + Y1) * .5f, Hx = Cx * ColW * .5f, Hy = Cy * ColW * .5f;
        DWindows(Walls, DayLocal(Mx - Hx, Y0 - 3.f, 0), DayLocal(Mx + Hx, Y0 - 3.f, 0), Za, Zb, FVector(0, -1, 0), Cx, Rows, Frame);
        DWindows(Walls, DayLocal(Mx + Hx, Y1 + 3.f, 0), DayLocal(Mx - Hx, Y1 + 3.f, 0), Za, Zb, FVector(0, 1, 0), Cx, Rows, Frame);
        DWindows(Walls, DayLocal(X0 - 3.f, My + Hy, 0), DayLocal(X0 - 3.f, My - Hy, 0), Za, Zb, FVector(-1, 0, 0), Cy, Rows, Frame);
        DWindows(Walls, DayLocal(X1 + 3.f, My - Hy, 0), DayLocal(X1 + 3.f, My + Hy, 0), Za, Zb, FVector(1, 0, 0), Cy, Rows, Frame);
        if (Piers > 1.f)
        {
            for (float U = -Hx; U <= Hx + 1.f; U += ColW * 3.f) for (const float Y : {Y0 - Piers, Y1}) DBlock(Walls, DayLocal(Mx + U - 22.f, Y, Z0), DayLocal(Mx + U + 22.f, Y + Piers, Z1), Col);
            for (float U = -Hy; U <= Hy + 1.f; U += ColW * 3.f) for (const float X : {X0 - Piers, X1}) DBlock(Walls, DayLocal(X, My + U - 22.f, Z0), DayLocal(X + Piers, My + U + 22.f, Z1), Col);
        }
    }
    // A flat disc facing Nn, its plane across Ax and Up.
    void Disc(FMapSurf& S, const FVector& C, const FVector& Ax, const FVector& Nn, float R0, float R1, const FColor& Col)
    {
        constexpr int32 N = 40;
        for (int32 K = 0; K < N; ++K)
        {
            auto P = [&](int32 I, float R) { const float A = 2.f * PI * I / N; return C + Ax * (FMath::Cos(A) * R) + FVector(0, 0, FMath::Sin(A) * R); };
            S.Face(P(K, R0), P(K + 1, R0), P(K + 1, R1), P(K, R1), Nn, Col);
        }
    }
    // A clock face: a pale lit dial in a stone ring, hour marks, two hands.
    void Clock(FMapSurf& S, const FVector& C, const FVector& Ax, const FVector& Nn, float R)
    {
        Disc(S, C + Nn * 2.f, Ax, Nn, 0.f, R, HDial); Disc(S, C + Nn * 5.f, Ax, Nn, R * .94f, R * 1.12f, DayCurb); Disc(S, C + Nn * 3.f, Ax, Nn, R * .68f, R * .7f, DayIron);
        auto Hand = [&](float Deg, float L0, float L1, float W, float Lift)   // (degrees clockwise from twelve)
        {
            const float A = FMath::DegreesToRadians(Deg);
            const FVector Dir = Ax * FMath::Sin(A) + FVector(0, 0, FMath::Cos(A)), Sd = Ax * FMath::Cos(A) - FVector(0, 0, FMath::Sin(A));
            S.Face(C + Nn * Lift + Dir * L0 - Sd * W, C + Nn * Lift + Dir * L0 + Sd * W, C + Nn * Lift + Dir * L1 + Sd * W * .6f, C + Nn * Lift + Dir * L1 - Sd * W * .6f, Nn, DayIron);
        };
        for (int32 H = 0; H < 12; ++H) Hand(H * 30.f, R * .73f, R * .91f, H % 3 ? R * .022f : R * .04f, 4.f);
        Hand(296.f, -R * .14f, R * .55f, R * .04f, 7.f); Hand(312.f, -R * .18f, R * .82f, R * .026f, 9.f);   // (eight minutes to ten)
        Disc(S, C + Nn * 10.f, Ax, Nn, 0.f, R * .06f, DayIron);
    }
    ACitySetting::FEscapeStep Go(float X, float Y, float Z) { ACitySetting::FEscapeStep S; S.P = DayLocal(X, Y, Z); return S; }
    ACitySetting::FEscapeStep Leap(float Ex, float Ey, float X, float Y, float Z, uint8 Move = 1, float Top = 0.f) { ACitySetting::FEscapeStep S = Go(X, Y, Z); S.Edge = DayLocal(Ex, Ey, Z); S.Move = Move; S.Top = Top; return S; }
    ACitySetting::FEscapeStep Climb(float X, float Y, float Z, const FVector& Out, float Top) { ACitySetting::FEscapeStep S = Go(X, Y, Z); S.LadderOut = Out; S.Top = Top; return S; }
    ACitySetting::FEscapeStep Chimney(const FVector& Fin, float X, float Y, float Z) { ACitySetting::FEscapeStep S = Go(X, Y, Z); S.Edge = Fin; S.Move = 3; return S; }
}

// ---- D5 ---------------------------------------------------------------------------------------------------------------
// An expressway on-ramp opens between two of D1's south towers and climbs between their flanks, out over nothing: the block
// behind has fallen into the Astral, and an elevated road crosses the gap on what piers it has left. East, its stub, with the
// traffic that stopped on it. West, the way: a crack across the deck (a running leap); a span out (a leap from a sprint); a
// span whose deck fell and left one girder, snapped in the middle; a span whose deck fell and left its sound wall (a side
// wall run); four slabs adrift; then the last length, a bus over its broken end, and the sign gantry to climb for the view.
void ACitySetting::BuildOverpass(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Astral)
{
    auto D = [](float X, float Y, float Z) { return DayLocal(X, Y, Z); };
    FRandomStream R(1305);
    // the Astral under it all, down from the avenue's block; that block's broken edge in section
    AstralField(Astral, R, DRowX0, DayY0, DRowX1, -DInnerY, [](float, float Y) { return -DInnerY - Y; }, 620.f);
    // (with the row behind gone, and from the heights, the day city's surroundings show: the Astral on round it to the edges of
    // the block the metropolis leaves clear, and that block's broken sides)
    auto Far = [](float X, float Y) { return FVector2D(FMath::Max3(DRowX0 - X, X - DRowX1, 0.f), FMath::Max(-DInnerY - Y, 0.f)).Size(); };
    AstralField(Astral, R, DayX0, DayY0, DRowX0, DayY1, [](float X, float) { return DRowX0 - X; }, 600.f);
    AstralField(Astral, R, DRowX1, DayY0, DayX1, 2400.f, [&](float X, float Y) { return static_cast<float>(FMath::Min(Far(X, Y), 6000.0)); }, 600.f);
    for (const FVector4f& E : {FVector4f(DayX0, DayY0 - 200.f, DayX1, DayY0), FVector4f(DayX0 - 200.f, DayY0, DayX0, DayY1), FVector4f(DayX1, DayY0, DayX1 + 200.f, DayY1), FVector4f(DayX0, DayY1, -DTowerHalf, DayY1 + 200.f), FVector4f(DTowerHalf, DayY1, DayX1, DayY1 + 200.f),
                               FVector4f(-DTowerHalf - 200.f, DayY1, -DTowerHalf, DTowerY1), FVector4f(DTowerHalf, DayY1, DTowerHalf + 200.f, DTowerY1), FVector4f(-DTowerHalf, DTowerY1, DTowerHalf, DTowerY1 + 200.f)})
        DBlock(Walls, D(E.X, E.Y, -5200.f), D(E.Z, E.W, -6.f), DayDark);
    for (const FVector2D& Sp : {FVector2D(D1X0, RampX0), FVector2D(RampX1, D1X1)}) DBlock(Walls, D(Sp.X, -DInnerY, -2600.f), D(Sp.Y, -DInnerY + 900.f, 0.f), DayDark);
    {
        const FVector Line[] = {D(D1X0, -DInnerY - 30.f, -10.f), D(RampX0 - 60.f, -DInnerY - 30.f, -10.f)};
        OilVeil(Line, 160.f, false, 2.3f);
    }

    // the on-ramp: level off D1, then a steady 8 degrees up to the deck; parapets where it is clear of the buildings
    const float Ry0 = -3000.f, Ry1 = -9400.f, Slope = (OvZ - CurbH) / (Ry0 - Ry1);
    auto RampZ = [&](float Y) { return Y > Ry0 ? CurbH : Y < Ry1 ? OvZ : CurbH + (Ry0 - Y) * Slope; };
    DBlock(Ground, D(RampX0, Ry0, -300.f), D(RampX1, -DWalkOut, CurbH), DayAsphalt);
    {
        const FVector Nn = FVector(0.f, Slope, 1.f).GetSafeNormal();
        Ground.Face(D(RampX0, Ry0, CurbH), D(RampX1, Ry0, CurbH), D(RampX1, Ry1, OvZ), D(RampX0, Ry1, OvZ), Nn, DayAsphalt);
        // its body: filled as far as the block goes, then a deck 1.1 m deep on piers
        for (const float X : {RampX0, RampX1})
        {
            const FVector Sd(X < 4000.f ? -1.f : 1.f, 0, 0);
            Ground.Face(D(X, Ry0, CurbH), D(X, -DInnerY, RampZ(-DInnerY)), D(X, -DInnerY, -2600.f), D(X, Ry0, -300.f), Sd, HConc);
            Ground.Face(D(X, -DInnerY, RampZ(-DInnerY)), D(X, Ry1, OvZ), D(X, Ry1, OvZ - 110.f), D(X, -DInnerY, RampZ(-DInnerY) - 110.f), Sd, HConc);
            // the parapet (a sloped one, then level to the deck)
            const float In = X < 4000.f ? X + 28.f : X - 28.f;
            for (float Y = Ry0; Y > OvY1 + 1.f; Y -= 400.f)
            {
                const float Yb = FMath::Max(Y - 400.f, OvY1), Za = RampZ(Y), Zb = RampZ(Yb);
                const FVector Up(0, 0, 82.f), Tn = FVector(0, Slope, 1).GetSafeNormal();
                Props.Face(D(X, Y, Za) + Up, D(In, Y, Za) + Up, D(In, Yb, Zb) + Up, D(X, Yb, Zb) + Up, Tn, HConc);
                Props.Face(D(In, Y, Za), D(In, Yb, Zb), D(In, Yb, Zb) + Up, D(In, Y, Za) + Up, -Sd, HConc);
                Props.Face(D(X, Y, Za), D(X, Yb, Zb), D(X, Yb, Zb) + Up, D(X, Y, Za) + Up, Sd, HConc);
            }
        }
        Ground.Face(D(RampX0, -DInnerY, RampZ(-DInnerY) - 110.f), D(RampX1, -DInnerY, RampZ(-DInnerY) - 110.f), D(RampX1, Ry1, OvZ - 110.f), D(RampX0, Ry1, OvZ - 110.f), -Nn, HConcDark);
        Ground.Face(D(RampX0, -DInnerY, RampZ(-DInnerY)), D(RampX1, -DInnerY, RampZ(-DInnerY)), D(RampX1, -DInnerY, -2600.f), D(RampX0, -DInnerY, -2600.f), FVector(0, -1, 0), HConcDark);
        for (float Y = -3300.f; Y > Ry1; Y -= 900.f)   // the dashed line up its middle
        {
            const FVector Lf(0, 0, .6f);
            Walls.Face(D(3993.f, Y, RampZ(Y)) + Lf, D(4007.f, Y, RampZ(Y)) + Lf, D(4007.f, Y - 450.f, RampZ(Y - 450.f)) + Lf, D(3993.f, Y - 450.f, RampZ(Y - 450.f)) + Lf, Nn, DayLine);
        }
    }
    DSlabB(Ground, D(RampX0, OvY1, OvZ - 110.f), D(RampX1, Ry1, OvZ), DayAsphalt);
    auto Pier = [&](float X, float Y, float Half, float Top)
    {
        DBlock(Props, D(X - 90.f, Y - 120.f, -4200.f), D(X + 90.f, Y + 120.f, Top - 90.f), HConc);
        DSlabB(Props, D(X - 110.f, Y - Half, Top - 190.f), D(X + 110.f, Y + Half, Top), HConc);
    };
    Pier(4000.f, -9100.f, 450.f, RampZ(-9100.f) - 110.f);
    // closed off at the street: striped barriers with a way past, cones, a sign on a post
    {
        for (const FVector2D& Sp : {FVector2D(RampX0 + 30.f, 3850.f), FVector2D(4150.f, RampX1 - 30.f)})
        {
            for (const float Z : {40.f, 85.f})
            {
                DBlock(Props, D(Sp.X, -1960.f, CurbH + Z), D(Sp.Y, -1955.f, CurbH + Z + 26.f), HWhite);
                for (float X = Sp.X + 10.f; X < Sp.Y - 30.f; X += 70.f) DBlock(Walls, D(X, -1954.f, CurbH + Z + 2.f), D(X + 35.f, -1953.f, CurbH + Z + 24.f), HRed);
            }
            for (const float X : {Sp.X + 25.f, Sp.Y - 25.f}) { DBar(Props, D(X, -1965.f, CurbH), D(X, -1965.f, CurbH + 118.f), 6.f, HGalv); DBar(Props, D(X, -2010.f, CurbH + 3.f), D(X, -1910.f, CurbH + 3.f), 6.f, HGalv); }
        }
        const FVector2D Cone[] = {{0.f, 70.f}, {6.f, 66.f}, {18.f, 6.f}, {24.f, 0.f}};
        for (const FVector2D& P : {FVector2D(3800.f, -1850.f), FVector2D(4230.f, -2150.f), FVector2D(4330.f, -1830.f)}) Props.Lathe(D(P.X, P.Y, CurbH), Cone, 10, DK(DPaint, .85f, .3f, .04f));
        DBar(Props, D(RampX0 + 50.f, -1680.f, CurbH), D(RampX0 + 50.f, -1680.f, CurbH + 420.f), 8.f, HGalv);
        DBlock(Props, D(RampX0 + 10.f, -1672.f, CurbH + 270.f), D(RampX0 + 190.f, -1668.f, CurbH + 410.f), HGreen);
        const FVector Ac = D(RampX0 + 100.f, -1667.f, CurbH + 340.f);   // an arrow up
        Walls.Face(Ac + FVector(-7, 0, -50), Ac + FVector(7, 0, -50), Ac + FVector(7, 0, 15), Ac + FVector(-7, 0, 15), FVector(0, 1, 0), HWhite);
        Walls.Face(Ac + FVector(-30, 0, 12), Ac + FVector(30, 0, 12), Ac + FVector(3, 0, 52), Ac + FVector(-3, 0, 52), FVector(0, 1, 0), HWhite);
    }

    // A length of the deck: asphalt on concrete, girders along under it, both broken ends ragged with rebar and crumbs; its
    // lane lines; parapets along its sides (SideS, SideN: whether there)
    auto Deck = [&](float X0, float X1, float Z, bool bS, bool bN)
    {
        DBlock(Ground, D(X0, OvY0, Z - 14.f), D(X1, OvY1, Z), DayAsphalt);
        DSlabB(Ground, D(X0 + 6.f, OvY0, Z - 62.f), D(X1 - 6.f, OvY1, Z - 14.f), HConc);
        for (float Y = OvY0 + 220.f; Y < OvY1; Y += 450.f) DSlabB(Walls, D(X0 + 40.f, Y - 16.f, Z - 170.f), D(X1 - 40.f, Y + 16.f, Z - 62.f), HGirder);
        for (const float Y : {OvY0 + 600.f, OvY0 + 1200.f}) for (float X = X0 + 120.f; X + 300.f < X1; X += 750.f) DBlock(Walls, D(X, Y - 7.f, Z), D(X + 300.f, Y + 7.f, Z + .6f), DayLine);
        if (bS) DBlock(Props, D(X0 + 10.f, OvY0, Z), D(X1 - 10.f, OvY0 + 28.f, Z + 82.f), HConc);
        if (bN) DBlock(Props, D(X0 + 10.f, OvY1 - 28.f, Z), D(X1 - 10.f, OvY1, Z + 82.f), HConc);
    };
    auto Ragged = [&](float X, float Sg, float Y0, float Y1, float Z)   // (Sg: the way out over the gap)
    {
        for (float Y = Y0 + 20.f; Y < Y1 - 20.f; Y += R.FRandRange(38.f, 90.f))
        {
            const float L = R.FRandRange(18.f, 62.f), Zz = Z - R.FRandRange(24.f, 54.f);
            DBeam(Walls, D(X - Sg * 4.f, Y, Zz), D(X + Sg * L, Y + R.FRandRange(-10.f, 10.f), Zz - R.FRandRange(4.f, 34.f)), 2.2f, HRebar);
            if (R.FRand() < .45f) Walls.Box(D(X + Sg * R.FRandRange(-2.f, 12.f), Y + 14.f, Z - R.FRandRange(30.f, 70.f)), FVector(R.FRandRange(8.f, 20.f), R.FRandRange(10.f, 24.f), R.FRandRange(8.f, 18.f)), R.FRandRange(0.f, 80.f), HConcDark);
        }
    };
    // east: the stub, its last cars, its end
    Deck(RampX0, 9500.f, OvZ, true, false);
    DBlock(Props, D(RampX1, OvY1 - 28.f, OvZ), D(9490.f, OvY1, OvZ + 82.f), HConc);
    Ragged(9500.f, 1.f, OvY0, OvY1, OvZ);
    // west: to the crack
    Deck(-1000.f, RampX0, OvZ, true, true); Ragged(-1000.f, -1.f, OvY0, OvY1, OvZ);
    Deck(-3000.f, -1095.f, OvZ, true, true); Ragged(-1095.f, 1.f, OvY0, OvY1, OvZ); Ragged(-3000.f, -1.f, OvY0, OvY1, OvZ);   // a span gone past it: 1.9 m
    Deck(-4700.f, -3190.f, OvZ, true, true); Ragged(-3190.f, 1.f, OvY0, OvY1, OvZ); Ragged(-4700.f, -1.f, OvY0, OvY1, OvZ);
    // the girder left of the next span, snapped in the middle (and another, gone at one end)
    auto Girder = [&](float X0, float X1, float Y, float Z)
    {
        DSlabB(Props, D(X0, Y - 24.f, Z - 8.f), D(X1, Y + 24.f, Z), HGirder); DBlock(Props, D(X0, Y - 5.f, Z - 88.f), D(X1, Y + 5.f, Z - 8.f), HGirder); DSlabB(Props, D(X0, Y - 24.f, Z - 96.f), D(X1, Y + 24.f, Z - 88.f), HGirder);
        for (float X = X0 + 60.f; X < X1; X += 160.f) for (const float Sg : {-1.f, 1.f}) DBlock(Walls, D(X, Y + Sg * 5.f, Z - 88.f), D(X + 4.f, Y + Sg * 22.f, Z - 8.f), HGirder);
    };
    Girder(-5550.f, -4690.f, -11900.f, OvZ); Girder(-6310.f, -5645.f, -11900.f, OvZ);
    Girder(-5200.f, -4690.f, -11200.f, OvZ); Girder(-6310.f, -6050.f, -11200.f, OvZ);
    for (const float X : {-5560.f, -5635.f}) Ragged(X, X < -5600.f ? 1.f : -1.f, -11925.f, -11875.f, OvZ - 20.f);
    // the next length and, past its end, only its sound wall going on
    Deck(-7300.f, -6300.f, OvZ, true, false); Ragged(-6300.f, 1.f, OvY0, OvY1, OvZ); Ragged(-7300.f, -1.f, OvY0, OvY1 - 60.f, OvZ);
    Deck(-8600.f, -7580.f, OvZ, true, false); Ragged(-7580.f, 1.f, OvY0, OvY1 - 60.f, OvZ); Ragged(-8600.f, -1.f, OvY0, OvY1, OvZ);
    DSlabB(Props, D(-8600.f, OvY1 - 30.f, OvZ - 90.f), D(-6300.f, OvY1 - 8.f, OvZ + 420.f), DK(DSlab, .5f, .54f, .55f));
    for (float X = -8580.f; X < -6290.f; X += 285.f) { DBlock(Walls, D(X - 8.f, OvY1 - 33.f, OvZ - 90.f), D(X + 8.f, OvY1 - 4.f, OvZ + 428.f), HGalv); }
    for (const float Z : {130.f, 260.f, 390.f}) DBlock(Walls, D(-8600.f, OvY1 - 32.f, OvZ + Z), D(-6300.f, OvY1 - 29.f, OvZ + Z + 5.f), HGalv);
    // four slabs of it adrift, each a hand lower, off to the south and back
    struct FSlab { float X, Y, Z; };
    for (const FSlab& Sl : {FSlab{-8815.f, -11300.f, 886.f}, FSlab{-9150.f, -11300.f, 872.f}, FSlab{-9150.f, -11635.f, 858.f}, FSlab{-9485.f, -11635.f, 850.f}})
    {
        DBlock(Ground, D(Sl.X - 120.f, Sl.Y - 120.f, Sl.Z - 14.f), D(Sl.X + 120.f, Sl.Y + 120.f, Sl.Z), DayAsphalt);
        DSlabB(Ground, D(Sl.X - 114.f, Sl.Y - 114.f, Sl.Z - 62.f), D(Sl.X + 114.f, Sl.Y + 114.f, Sl.Z - 14.f), HConc);
        for (const float Sg : {-1.f, 1.f}) { Ragged(Sl.X + Sg * 120.f, Sg, Sl.Y - 115.f, Sl.Y + 115.f, Sl.Z); DSlabB(Walls, D(Sl.X - 95.f, Sl.Y + Sg * 60.f - 12.f, Sl.Z - 150.f), D(Sl.X + 80.f, Sl.Y + Sg * 60.f + 12.f, Sl.Z - 62.f), HGirder); }
        // an Astral block holding each up, its oil round it
        {
            const float Yb = R.FRandRange(-9.f, 9.f);
            Astral.Box(D(Sl.X, Sl.Y, Sl.Z - 520.f), FVector(95.f, 95.f, 360.f), Yb, DayAstral);
            CityAddFloatingAstral(D(Sl.X, Sl.Y, Sl.Z - 520.f), FVector(95.f, 95.f, 360.f), Yb);   // (2026-12-14) a fall hazard
        }
        const FVector Rim[] = {D(Sl.X - 122.f, Sl.Y - 122.f, Sl.Z - 160.f), D(Sl.X + 122.f, Sl.Y - 122.f, Sl.Z - 160.f), D(Sl.X + 122.f, Sl.Y + 122.f, Sl.Z - 160.f), D(Sl.X - 122.f, Sl.Y + 122.f, Sl.Z - 160.f)};
        OilVeil(Rim, 90.f, true, Sl.X * .01f);
    }
    // the last length, to its broken end
    constexpr float LastZ = 850.f, LastX0 = -12400.f, LastX1 = -9700.f;
    Deck(LastX0, LastX1, LastZ, true, true); Ragged(LastX1, 1.f, OvY0, OvY1, LastZ); Ragged(LastX0, -1.f, OvY0, OvY1, LastZ);
    for (const float X : {8300.f, 5600.f, 1900.f, -600.f, -2100.f, -4000.f, -6800.f, -8100.f}) Pier(X, (OvY0 + OvY1) * .5f, 820.f, OvZ - 170.f);
    for (const float X : {-10300.f, -11900.f}) Pier(X, (OvY0 + OvY1) * .5f, 820.f, LastZ - 170.f);
    // the sign gantry over it: two posts, a truss, green panels facing the way he came, a catwalk behind them reached by a
    // ladder at its north end: the lookout, back along the road to the avenue's towers
    {
        constexpr float Gx = -11200.f, Gz = LastZ + 620.f;
        for (const float Y : {OvY0 + 60.f, OvY1 - 60.f}) DBlock(Props, D(Gx - 18.f, Y - 18.f, LastZ), D(Gx + 18.f, Y + 18.f, Gz + 260.f), HGalv);
        DSlabB(Props, D(Gx - 35.f, OvY0 + 70.f, Gz - 6.f), D(Gx + 35.f, OvY1 - 70.f, Gz), HGrate);
        for (const float Z : {60.f, 230.f}) DBar(Walls, D(Gx - 46.f, OvY0 + 60.f, Gz + Z), D(Gx - 46.f, OvY1 - 60.f, Gz + Z), 8.f, HGalv);
        for (float Y = OvY0 + 60.f; Y + 160.f < OvY1; Y += 160.f) { DBeam(Walls, D(Gx - 46.f, Y, Gz + 60.f), D(Gx - 46.f, Y + 80.f, Gz + 230.f), 4.f, HGalv); DBeam(Walls, D(Gx - 46.f, Y + 80.f, Gz + 230.f), D(Gx - 46.f, Y + 160.f, Gz + 60.f), 4.f, HGalv); }
        for (const FVector2D& Sp : {FVector2D(OvY0 + 70.f, -10990.f), FVector2D(-10910.f, OvY1 - 70.f)}) for (const float H : {50.f, 100.f}) DBar(Props, D(Gx + 33.f, Sp.X, Gz + H), D(Gx + 33.f, Sp.Y, Gz + H), 4.f, HGalv);
        for (const float H : {50.f, 100.f}) DBar(Props, D(Gx - 33.f, OvY0 + 70.f, Gz + H), D(Gx - 33.f, OvY1 - 70.f, Gz + H), 4.f, HGalv);
        for (const FVector2D& Sp : {FVector2D(-12280.f, -11760.f), FVector2D(-11680.f, -11120.f)})
        {
            DBlock(Walls, D(Gx + 40.f, Sp.X, Gz - 250.f), D(Gx + 46.f, Sp.Y, Gz - 14.f), HGreen);
            DBlock(Walls, D(Gx + 36.f, Sp.X - 4.f, Gz - 254.f), D(Gx + 41.f, Sp.Y + 4.f, Gz - 10.f), HWhite);
            const FVector A = D(Gx + 47.f, (Sp.X + Sp.Y) * .5f, Gz - 130.f);   // its arrow, down to the lane
            Walls.Face(A + FVector(0, -12, 85), A + FVector(0, 12, 85), A + FVector(0, 12, -20), A + FVector(0, -12, -20), FVector(1, 0, 0), HWhite);
            Walls.Face(A + FVector(0, -48, -16), A + FVector(0, 48, -16), A + FVector(0, 4, -82), A + FVector(0, -4, -82), FVector(1, 0, 0), HWhite);
        }
        AddLadder(Walls, D(Gx + 55.5f, -10950.f, LastZ), FVector(1, 0, 0), Gz, D(Gx + 35.f, -10950.f, Gz));
    }
    // lamp posts along the south parapet, some leaning
    for (const float X : {8800.f, 6600.f, 2400.f, 200.f, -2400.f, -4300.f, -7000.f, -10500.f})
    {
        const float Z = X < LastX1 ? LastZ : OvZ, Lean = X < -2000.f ? R.FRandRange(-70.f, 70.f) : 0.f;
        const FVector A = D(X, OvY0 + 14.f, Z + 80.f), B = A + FVector(Lean, 0.f, 760.f), C = B + FVector(0.f, 260.f, 40.f);
        DBeam(Walls, A, B, 13.f, HGalv); DBeam(Walls, B, C, 8.f, HGalv); Walls.Box(C, FVector(14.f, 40.f, 6.f), 0.f, HGalv);
        Solid.Box(A + FVector(0, 0, 200.f), FVector(8.f, 8.f, 200.f), 0.f, HGalv);
    }
    // the cars left on it when the city broke (2026-12-19, the user: fewer, lights off, abandoned, some crashes): a rear-end
    // pile-up at the stub with its skid marks, one swerved into the south parapet, one on its roof, a taxi left with its
    // door open and a suitcase burst beside it; west, two left askew with doors open, and the bus over the end. All dark.
    {
        FMapSurf Cars;
        struct FWreck { float X, Y, Z, Yaw, Pitch, Roll; int32 Kind, Paint; float CrushF, CrushR; int32 Door; bool bCrazed; };
        // a car's own extent (rear x, front x, half width, roof z) before it is placed
        auto Extent = [](int32 Kind) { FMapSurf One; ACityTraffic::Shape(One, static_cast<ACityTraffic::EType>(Kind), 0, true); FBox B(ForceInit); for (const FVector& V : One.V) B += V; return B; };
        const FBox SedanB = Extent(0), VanB = Extent(2);
        const float PileX = 8350.f, VanX = PileX - (SedanB.Max.X - 70.f * .62f) - (-VanB.Min.X - 60.f * .62f) - 14.f;   // (the van's crushed tail at the sedan's crushed nose)
        const FWreck Wrecks[] = {
            {PileX, -11300.f, OvZ, 178.f, 0.f, 0.f, 0, 2, 70.f, 0.f, 0, true},           // the pile-up: the sedan that ran into the van
            {VanX, -11330.f, OvZ, 171.f, 0.f, 0.f, 2, 6, 0.f, 60.f, 1, false},             // (its driver's door open)
            {6650.f, -12150.f, OvZ, -125.f, 4.f, 0.f, 0, 4, 85.f, 0.f, -1, true},          // swerved into the parapet
            {5600.f, -11200.f, OvZ, 96.f, 0.f, 180.f, 0, 3, 0.f, 0.f, 0, true},            // on its roof
            {7300.f, -10900.f, OvZ, 200.f, 0.f, 0.f, 1, 0, 0.f, 0.f, 1, false},            // the taxi, left
            {-1750.f, -11020.f, OvZ, 158.f, 0.f, 0.f, 0, 1, 0.f, 0.f, -1, false},
            {-10150.f, -10960.f, LastZ, 195.f, 0.f, 0.f, 0, 5, 0.f, 0.f, 1, false},
            {-12260.f, -11950.f, LastZ - 36.f, 180.f, -9.f, 0.f, 3, 0, 0.f, 0.f, 0, true}};   // the bus over the end
        for (const FWreck& C : Wrecks)
        {
            FMapSurf One; ACityTraffic::Shape(One, static_cast<ACityTraffic::EType>(C.Kind), C.Paint, true, C.bCrazed);
            FBox B(ForceInit); for (const FVector& V : One.V) B += V;
            // crumpled: the crushed end pushed in, its top buckled down, its sides bulged
            for (FVector& V : One.V)
                for (const float Sgn : {1.f, -1.f})
                {
                    const float Crush = Sgn > 0 ? C.CrushF : C.CrushR; if (Crush <= 0.f) continue;
                    const float Edge = Sgn > 0 ? B.Max.X - Crush : B.Min.X + Crush, In = (V.X - Edge) * Sgn; if (In <= 0.f) continue;
                    const float F = FMath::Min(In / Crush, 1.f);
                    V.X = Edge + Sgn * In * .38f; V.Y *= 1.f + .06f * F;
                    if (V.Z > 55.f) V.Z -= F * (V.Z > 95.f ? 24.f : 9.f) - 4.f * F * FMath::Sin(V.Y * .09f + V.X * .05f);
                }
            // a door left open: its panel swung out about its front edge (the window down)
            if (C.Door != 0)
            {
                const FColor Paint = ACityTraffic::BodyPaint(static_cast<ACityTraffic::EType>(C.Kind), C.Paint), Trim = DK(DPaint, .02f, .02f, .022f);
                const FVector Hinge(B.Max.X * .28f, C.Door * B.Max.Y, 0.f); const float A = FMath::DegreesToRadians(58.f);
                const FVector Dir(-FMath::Cos(A), C.Door * FMath::Sin(A), 0.f); const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
                One.Box(Hinge + Dir * 52.f + FVector(0, 0, 66.f), FVector(52.f, 2.5f, 32.f), Yaw, Paint);
                One.Box(Hinge + Dir * 52.f + FVector(0, 0, 130.f), FVector(52.f, 1.5f, 2.5f), Yaw, Paint);
                One.Box(Hinge + Dir * 102.f + FVector(0, 0, 114.f), FVector(2.5f, 1.5f, 18.f), Yaw, Paint);
                One.Box(Hinge + Dir * 92.f + FVector(0, 0, 82.f) + FVector(Dir.Y, -Dir.X, 0) * -3.f * C.Door, FVector(7.f, 1.f, 2.f), Yaw, Trim);   // (its handle)
            }
            const FTransform X(FRotator(C.Pitch, C.Yaw, C.Roll), D(C.X, C.Y, C.Z + (C.Roll > 90.f ? B.Max.Z - 6.f : 0.f)));
            const int32 Base = Cars.V.Num();
            for (int32 I = 0; I < One.V.Num(); ++I) Cars.Vert(X.TransformPosition(One.V[I]), X.TransformVectorNoScale(One.N[I]), One.UV[I], One.C[I]);
            for (const int32 I : One.T) Cars.T.Add(Base + I);
        }
        Emit(TEXT("CityDayParked"), Cars, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityCar.M_CityCar")), true, true);
        // what the crashes and the flight left on the deck (no collision: nothing to trip on)
        const FColor Skid = DK(DPaint, .012f, .012f, .013f), Chip = DK(DMetal, .72f, .74f, .76f), Black = DK(DPaint, .02f, .02f, .022f), Paper = DK(DPaint, .8f, .79f, .75f);
        auto Marks = [&](const FVector2D& A, const FVector2D& Bm, const FVector2D& Bend, float Gauge)
        {
            constexpr int32 N = 14;
            for (int32 K = 0; K < N; ++K)
            {
                auto P = [&](float T) { return FMath::Lerp(FMath::Lerp(A, Bend, T), FMath::Lerp(Bend, Bm, T), T); };
                const FVector2D P0 = P(float(K) / N), P1 = P(float(K + 1) / N), Dv = (P1 - P0), Side = FVector2D(-Dv.Y, Dv.X).GetSafeNormal() * Gauge * .5f;
                const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dv.Y, Dv.X)), L = static_cast<float>(Dv.Size()) * .5f + 2.f, Fade = K < 3 ? .4f + .2f * K : 1.f;
                for (const float S : {-1.f, 1.f}) Walls.Box(D(float((P0.X + P1.X) * .5f + S * Side.X), float((P0.Y + P1.Y) * .5f + S * Side.Y), OvZ + .6f), FVector(L, 11.f * Fade, .3f), Yaw, Skid);
            }
        };
        Marks(FVector2D(9050.f, -11240.f), FVector2D(PileX + 230.f, -11295.f), FVector2D(8800.f, -11330.f), 150.f);
        Marks(FVector2D(7900.f, -11420.f), FVector2D(6790.f, -11960.f), FVector2D(7300.f, -11500.f), 150.f);
        Marks(FVector2D(6300.f, -10950.f), FVector2D(5720.f, -11180.f), FVector2D(6000.f, -11000.f), 150.f);
        for (const FVector2D& At : {FVector2D(PileX - 230.f, -11310.f), FVector2D(6560.f, -12290.f), FVector2D(5600.f, -11200.f)})
        {
            for (int32 K = 0; K < 70; ++K) { const float A = R.FRandRange(0.f, 2.f * PI), Rr = 30.f + 160.f * FMath::Square(R.FRand()); Walls.Box(D(float(At.X + FMath::Cos(A) * Rr), float(At.Y + FMath::Sin(A) * Rr), OvZ + .5f), FVector(R.FRandRange(1.f, 3.5f), R.FRandRange(1.f, 3.f), .4f), R.FRandRange(0.f, 180.f), Chip); }
            for (int32 K = 0; K < 5; ++K) Walls.Box(D(float(At.X + R.FRandRange(-70.f, 70.f)), float(At.Y + R.FRandRange(-70.f, 70.f)), OvZ + .4f), FVector(R.FRandRange(20.f, 45.f), R.FRandRange(12.f, 30.f), .25f), R.FRandRange(0.f, 180.f), Black);   // (oil)
        }
        Walls.Box(D(6420.f, -12010.f, OvZ + 6.f), FVector(80.f, 7.f, 6.f), 34.f, Black);    // the swerved car's bumper
        Walls.Box(D(PileX - 420.f, -11180.f, OvZ + 3.f), FVector(48.f, 6.f, 3.f), 81.f, Black);   // a trim strip
        // the taxi's fare's suitcase, burst open, clothes out of it; papers blown along the deck
        Props.Box(D(7180.f, -10760.f, OvZ + 11.f), FVector(36.f, 24.f, 11.f), 23.f, DK(DPaint, .05f, .08f, .2f));
        Walls.Box(D(7212.f, -10790.f, OvZ + 30.f), FVector(36.f, 2.f, 24.f), 23.f + 0.f, DK(DPaint, .05f, .08f, .2f));   // (its lid up)
        for (const FColor& Cl : {DK(DPaint, .6f, .1f, .1f), DK(DPaint, .8f, .78f, .7f), DK(DPaint, .1f, .2f, .35f), DK(DPaint, .3f, .3f, .3f)})
            Walls.Box(D(7180.f + R.FRandRange(-90.f, 60.f), -10760.f + R.FRandRange(-60.f, 80.f), OvZ + 1.5f), FVector(R.FRandRange(14.f, 26.f), R.FRandRange(10.f, 20.f), 1.2f), R.FRandRange(0.f, 180.f), Cl);
        for (int32 K = 0; K < 40; ++K) Walls.Box(D(R.FRandRange(4800.f, 8900.f), R.FRandRange(-12300.f, -10700.f), OvZ + .5f + K * .01f), FVector(10.5f, 14.8f, .2f), R.FRandRange(0.f, 180.f), Paper);
    }
    CigPockets.Add(D(9300.f, -11700.f, OvZ));
    // the way (the trial's): up the ramp, west along the road, up the gantry
    {
        TArray<FEscapeStep>& W = HighRoutes.AddDefaulted_GetRef();
        W = {Go(4000.f, -1450.f, CurbH), Go(4000.f, -2900.f, CurbH), Go(4000.f, -5000.f, RampZ(-5000.f)), Go(4000.f, -7200.f, RampZ(-7200.f)), Go(4000.f, -9300.f, RampZ(-9300.f)), Go(3700.f, -11300.f, OvZ),
             Go(1500.f, -11400.f, OvZ), Go(-500.f, -11500.f, OvZ), Leap(-985.f, -11500.f, -1160.f, -11500.f, OvZ), Go(-2300.f, -11500.f, OvZ), Leap(-2984.f, -11500.f, -3270.f, -11500.f, OvZ, 4),
             Go(-4350.f, -11800.f, OvZ), Go(-4640.f, -11900.f, OvZ), Go(-5150.f, -11900.f, OvZ), Leap(-5536.f, -11900.f, -5710.f, -11900.f, OvZ), Go(-6240.f, -11900.f, OvZ), Go(-6420.f, -11600.f, OvZ), Go(-6460.f, -10662.f, OvZ),
             Leap(-7285.f, -10662.f, -7650.f, -10662.f, OvZ, 2, 1e6f), Go(-8000.f, -11300.f, OvZ), Leap(-8586.f, -11300.f, -8750.f, -11300.f, 886.f), Leap(-8921.f, -11300.f, -9090.f, -11300.f, 872.f),
             Go(-9150.f, -11215.f, 872.f), Leap(-9150.f, -11406.f, -9150.f, -11580.f, 858.f), Go(-9060.f, -11635.f, 858.f), Leap(-9256.f, -11635.f, -9430.f, -11635.f, 850.f), Leap(-9591.f, -11635.f, -9770.f, -11635.f, LastZ),
             Go(-10900.f, -11300.f, LastZ), Go(-11060.f, -10950.f, LastZ), Climb(-11144.5f, -10950.f, LastZ, FVector(1, 0, 0), LastZ + 620.f), Go(-11200.f, -11500.f, LastZ + 620.f)};
    }
}

// ---- the four high points ---------------------------------------------------------------------------------------------
void ACitySetting::BuildHeights(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Astral)
{
    auto D = [](float X, float Y, float Z) { return DayLocal(X, Y, Z); };
    FRandomStream R(1306);
    auto Both = [&](const FVector& A, const FVector& B, const FColor& Col) { DSlabB(Walls, A, B, Col); DBlock(Solid, A, B, Col); };
    auto Rail = [&](const FVector& A, const FVector& B, const FColor& Col) { for (const float H : {50.f, 100.f}) DBar(Props, A + FVector(0, 0, H), B + FVector(0, 0, H), 4.f, Col); for (const FVector& P : {A, B}) DBar(Props, P, P + FVector(0, 0, 100.f), 4.f, Col); };
    auto Summit = [&](const TCHAR* Key, const FVector& Foot, const FVector& Out, float Top, const FVector& Lip, const FVector& Stand)
    {
        AddLadder(Walls, Foot, Out, Top, Lip);
        FCitySummit Sm; Sm.Key = Key; Sm.Foot = Foot; Sm.Out = Out; Sm.Top = Top; Sm.Stand = Stand; Summits.Add(Sm);
    };
    const FColor Frame = DK(DWindow, .16f, .15f, .13f);

    // 1. The clock tower on D2's double arch. Up between a pilaster on the arch's plaza side and a thin buttress standing a
    // metre off it (wall jumps), through the gap in the balustrade onto the bridge; the tower's ladder to the ledge under the
    // dials; round under the north dial to its east side, up between the wall and another buttress into the belfry; past the
    // bell and up the ladder to the gallery round the spire's foot.
    {
        constexpr float Cy = 8300.f, B0 = 1550.f, L1 = 2350.f, L2 = 3300.f, L3 = 4000.f;
        Both(D(-2650.f, DArchY1, 0.f), D(-2350.f, DArchY1 + 25.f, B0), DayGranite);                        // the pilaster
        Both(D(-2620.f, DArchY1 + 125.f, 0.f), D(-2380.f, DArchY1 + 145.f, B0 + 150.f), HFin);             // the buttress
        DBlock(Walls, D(-2640.f, DArchY1 + 115.f, 0.f), D(-2360.f, DArchY1 + 155.f, 12.f), DayCurb);
        DBlock(Walls, D(-2632.f, DArchY1 + 118.f, B0 + 150.f), D(-2368.f, DArchY1 + 152.f, B0 + 162.f), DayCurb);
        Both(D(-500.f, DArchY0, B0), D(500.f, DArchY1, L1), HPale);                                         // the base
        Both(D(-340.f, Cy - 340.f, L1), D(340.f, Cy + 340.f, L2), HPale);                                   // the clock's stage
        for (const float Sx : {-1.f, 1.f}) for (const float Sy : {-1.f, 1.f})                               // quoins up its corners
            for (float Z = L1 + 10.f; Z < L2 - 60.f; Z += 110.f) DBlock(Walls, D(Sx * 345.f, Cy + Sy * 345.f, Z), D(Sx * 290.f, Cy + Sy * 290.f, Z + 55.f), DayCurb);
        for (const float Sx : {-1.f, 1.f}) for (const float Y : {Cy - 210.f, Cy, Cy + 210.f})                // slit windows in the base
            if (!(Sx < 0.f && Y == Cy)) DBlock(Walls, D(Sx * 500.f, Y - 22.f, B0 + 250.f), D(Sx * 503.f, Y + 22.f, B0 + 560.f), DK(DWindow, .1f, .1f, .1f));
        for (const float Sy : {-1.f, 1.f}) for (const float X : {-260.f, 0.f, 260.f}) { const float Yf = Sy < 0 ? DArchY0 : DArchY1; DBlock(Walls, D(X - 26.f, Yf, B0 + 250.f), D(X + 26.f, Yf + Sy * 3.f, B0 + 560.f), DK(DWindow, .1f, .1f, .1f)); }
        DBlock(Walls, D(-506.f, DArchY0 - 6.f, L1 - 34.f), D(506.f, DArchY1 + 6.f, L1 - 8.f), DayCurb);
        for (const float Sy : {-1.f, 1.f}) Clock(Walls, D(0.f, Cy + Sy * 340.f, L1 + 470.f), FVector(-Sy, 0, 0), FVector(0, Sy, 0), 262.f);
        Clock(Walls, D(-340.f, Cy, L1 + 470.f), FVector(0, -1, 0), FVector(-1, 0, 0), 262.f);
        for (const float Sy : {-1.f, 1.f}) AddLamp(D(0.f, Cy + Sy * 520.f, L1 + 470.f), 70.f, 900.f, false);
        Both(D(440.f, Cy - 120.f, L1), D(460.f, Cy + 120.f, L2 + 150.f), HFin);                             // the east buttress
        // the belfry: four piers, the bell between them, the gallery's slab on top, the slate spire
        for (const float Sx : {-1.f, 1.f}) for (const float Sy : {-1.f, 1.f}) Both(D(Sx * 150.f, Cy + Sy * 150.f, L2), D(Sx * 230.f, Cy + Sy * 230.f, L3 - 30.f), HPale);
        Both(D(-240.f, Cy - 240.f, L3 - 30.f), D(240.f, Cy + 240.f, L3), DayCurb);
        {
            const FVector2D Bell[] = {{0.f, 250.f}, {30.f, 248.f}, {62.f, 226.f}, {74.f, 170.f}, {84.f, 90.f}, {104.f, 30.f}, {120.f, 0.f}};
            Walls.Lathe(D(0.f, Cy, L2 + 230.f), Bell, 24, DK(DMetal, .4f, .3f, .14f));
            const FVector2D In[] = {{116.f, 0.f}, {80.f, 90.f}, {0.f, 200.f}};
            Walls.Lathe(D(0.f, Cy, L2 + 230.f), In, 24, DK(DMetal, .1f, .08f, .05f));
            DBar(Walls, D(-150.f, Cy, L2 + 500.f), D(150.f, Cy, L2 + 500.f), 14.f, DayBark); DCan(Walls, D(0.f, Cy, L2 + 190.f), 14.f, 120.f, 8, DayIron);
        }
        {
            const FVector Tip = D(0.f, Cy, L3 + 900.f);
            for (int32 K = 0; K < 4; ++K)
            {
                const FVector Out = FRotator(0, K * 90.f, 0).Vector(), Ac = FVector::CrossProduct(FVector::UpVector, Out), Mid = D(0.f, Cy, L3) + Out * 110.f;
                const FVector Nn = (Out + FVector(0, 0, 110.f / 900.f)).GetSafeNormal();
                for (FMapSurf* S : {&Walls, &Solid}) S->Face(Mid - Ac * 110.f, Mid + Ac * 110.f, Tip + Ac * 1.f, Tip - Ac * 1.f, Nn, HSlate);
            }
            DBar(Walls, Tip - FVector(0, 0, 20.f), Tip + FVector(0, 0, 160.f), 5.f, DayBrass); DBar(Walls, Tip + FVector(-50.f, 0, 90.f), Tip + FVector(50.f, 0, 90.f), 4.f, DayBrass);
        }
        Rail(D(-236.f, Cy - 236.f, L3), D(236.f, Cy - 236.f, L3), DayIron); Rail(D(-236.f, Cy + 236.f, L3), D(236.f, Cy + 236.f, L3), DayIron); Rail(D(236.f, Cy - 236.f, L3), D(236.f, Cy + 236.f, L3), DayIron);
        Rail(D(-236.f, Cy - 236.f, L3), D(-236.f, Cy - 45.f, L3), DayIron); Rail(D(-236.f, Cy + 45.f, L3), D(-236.f, Cy + 236.f, L3), DayIron);
        AddLadder(Walls, D(-520.5f, Cy, B0), FVector(-1, 0, 0), L1, D(-500.f, Cy, L1));
        Summit(TEXT("CityDayClock"), D(-260.5f, Cy, L2), FVector(-1, 0, 0), L3, D(-240.f, Cy, L3), D(175.f, Cy - 60.f, L3));
        TArray<FEscapeStep>& W = HighRoutes.AddDefaulted_GetRef();
        W = {Go(-2100.f, 9150.f, CurbH), Go(-2300.f, 8775.f, CurbH), Go(-2500.f, 8799.f, CurbH), Chimney(FVector(0, 1, 0), -2500.f, 8600.f, B0), Go(-900.f, Cy, B0), Climb(-520.5f, Cy, B0, FVector(-1, 0, 0), L1),
             Go(-430.f, 8560.f, L1), Go(-410.f, 8670.f, L1), Go(395.f, 8670.f, L1), Go(392.f, 8470.f, L1), Go(414.f, Cy, L1), Chimney(FVector(1, 0, 0), 255.f, Cy, L2),
             Go(-190.f, 8395.f, L2), Go(-305.f, 8390.f, L2), Go(-305.f, Cy, L2), Climb(-260.5f, Cy, L2, FVector(-1, 0, 0), L3), Go(-180.f, 8130.f, L3), Go(150.f, 8130.f, L3)};
    }

    // 2. The statue's column in the plaza: a stepped plinth, and round the column a stone stair's worth of ledge winding up it
    // with no stair to it, broken out in five places (running leaps round the curve); from its end a ladder up to the capital,
    // where a bronze banker stands with his briefcase.
    {
        const FVector C = D(-2800.f, 10550.f, 0.f);
        constexpr float Shaft = 170.f, Rim = 280.f, Mid = 225.f, Cap = 2400.f, Plinth = CurbH + 108.f;
        for (int32 K = 0; K < 3; ++K) { const float H = 460.f - K * 36.f; Props.Box(C + FVector(0, 0, CurbH + 18.f + K * 36.f), FVector(H, H, 18.f), 0.f, DayGranite); }
        {
            const FVector2D Prof[] = {{Shaft, Cap - 120.f}, {Shaft, Plinth}};
            Props.Lathe(C, Prof, 32, HPale);
            const FVector2D Neck[] = {{0.f, Cap - 30.f}, {190.f, Cap - 30.f}, {192.f, Cap - 62.f}, {178.f, Cap - 84.f}, {Shaft + 8.f, Cap - 108.f}, {Shaft, Cap - 130.f}};
            Walls.Lathe(C, Neck, 32, DayCurb);
            for (const float Z : {Plinth + 2.f, 900.f, 1450.f}) { const FVector2D Band[] = {{Shaft, Z + 16.f}, {Shaft + 5.f, Z + 14.f}, {Shaft + 5.f, Z + 2.f}, {Shaft, Z}}; Walls.Lathe(C, Band, 32, DayCurb); }
        }
        DSlabB(Props, C + FVector(-200.f, -200.f, Cap - 30.f), C + FVector(200.f, 200.f, Cap), DayGranite);
        // the winding ledge: rises, then (five times) level, broken out, level; its last of all level toward the fountain
        constexpr float Rise = 330.f / (2.f * PI), Up = 5.6f, FlatA = .5f, Gap = .43f, FlatB = .71f, End = .9f;
        constexpr int32 Gaps = 5;
        const float Total = Up * (Gaps + 1) + (FlatA + Gap + FlatB) * Gaps + End, A0 = .45f - Total;
        auto At = [&](float A, float Rr, float Z) { return C + FVector(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, Z); };
        TArray<FEscapeStep>& W = HighRoutes.AddDefaulted_GetRef();
        auto Step = [&](float A, float Z) { FEscapeStep S; S.P = At(A, Mid, Z); W.Add(S); };
        float A = A0, Z = Plinth;
        auto Run = [&](float Da, float Dz)
        {
            const int32 N = FMath::Max(2, FMath::CeilToInt(Da / .13f));
            for (int32 K = 0; K < N; ++K)
            {
                const float Aa = A + Da * K / N, Ab = A + Da * (K + 1) / N, Za = Z + Dz * K / N, Zb = Z + Dz * (K + 1) / N, Am = (Aa + Ab) * .5f;
                const FVector Rd(FMath::Cos(Am), FMath::Sin(Am), 0.f), Tg(-Rd.Y, Rd.X, 0.f);
                const float Sl = Dz / (Da * Mid);
                Props.Face(At(Aa, Shaft - 8.f, Za), At(Aa, Rim, Za), At(Ab, Rim, Zb), At(Ab, Shaft - 8.f, Zb), (FVector::UpVector - Tg * Sl).GetSafeNormal(), DayGranite);
                Props.Face(At(Aa, Rim, Za), At(Ab, Rim, Zb), At(Ab, Rim, Zb - 22.f), At(Aa, Rim, Za - 22.f), Rd, DayCurb);
                Walls.Face(At(Aa, Shaft - 8.f, Za - 46.f), At(Aa, Rim, Za - 22.f), At(Ab, Rim, Zb - 22.f), At(Ab, Shaft - 8.f, Zb - 46.f), -FVector::UpVector, DayGranite);
            }
            A += Da; Z += Dz;
        };
        auto EndFace = [&](float Aa, float Za, float Sg) { const FVector Tg(-FMath::Sin(Aa), FMath::Cos(Aa), 0.f); Props.Face(At(Aa, Shaft - 8.f, Za), At(Aa, Rim, Za), At(Aa, Rim, Za - 22.f), At(Aa, Shaft - 8.f, Za - 46.f), Tg * Sg, DayGranite); };
        {   // from the paving up the plinth's steps to the ledge's foot
            FEscapeStep S; S.P = At(A0 - .25f, 640.f, CurbH); W.Add(S);
            S.P = At(A0 - .12f, 330.f, Plinth); W.Add(S);
        }
        for (int32 G = 0; G <= Gaps; ++G)
        {
            const float Aa = A, Za = Z;
            Run(Up, Up * Rise);
            for (float T = .35f; T < Up - (G < Gaps ? .45f : .05f); T += .42f) Step(Aa + T, Za + T * Rise);
            if (G == Gaps) break;
            Run(FlatA, 0.f); EndFace(A, Z, 1.f);
            const float Edge = A;
            A += Gap; EndFace(A, Z, -1.f);
            FEscapeStep S; S.Move = 6; S.P = At(A + .22f, Mid, Z); S.Edge = C; S.Top = Edge - .07f; W.Add(S);
            Run(FlatB, 0.f);
        }
        Run(End, 0.f); EndFace(A, Z, 1.f);
        const float EndZ = Z;
        Step(-.22f, EndZ); { FEscapeStep S; S.P = C + FVector(252.f, 0.f, EndZ); W.Add(S); }
        Summit(TEXT("CityDayColumn"), C + FVector(220.5f, 0.f, EndZ), FVector(1, 0, 0), Cap, C + FVector(200.f, 0.f, Cap), C + FVector(130.f, -140.f, Cap));
        { FEscapeStep S; S.P = C + FVector(220.5f, 0.f, EndZ); S.LadderOut = FVector(1, 0, 0); S.Top = Cap; W.Add(S); S = FEscapeStep(); S.P = C + FVector(135.f, 130.f, Cap); W.Add(S); }
        // the statue: a kit human stood still in bronze gone green, twice life size, on a drum
        DCan(Props, C + FVector(0, 0, Cap), 82.f, 46.f, 24, DayGranite); DCan(Walls, C + FVector(0, 0, Cap), 90.f, 10.f, 24, DayCurb);
        USkeletalMesh* Man = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Humans/Businessman/SK_Businessman.SK_Businessman"));
        UAnimSequence* Pose = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Humans/Anim/AS_Human_StandHip.AS_Human_StandHip"));
        UMaterialInterface* Metal = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Characters/Heroes/Fighter/MI_Fighter_Hero_gilt.MI_Fighter_Hero_gilt"));
        Missing += !Man + !Pose + !Metal;
        if (Man && Metal)
        {
            Statue = NewObject<USkeletalMeshComponent>(this, TEXT("CityStatue"));
            Statue->SetupAttachment(RootComponent); Statue->SetSkeletalMeshAsset(Man);
            Statue->SetRelativeLocationAndRotation(C + FVector(0, 0, Cap + 46.f), FRotator(0.f, -90.f, 0.f)); Statue->SetRelativeScale3D(FVector(2.1f));
            Statue->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Statue->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
            Statue->RegisterComponent();
            // (dark bronze, greened more on the coat than the rest, each piece with its own folds: its material's normal map)
            for (int32 I = 0; I < Statue->GetNumMaterials(); ++I)
            {
                auto* Bronze = UMaterialInstanceDynamic::Create(Metal, this);
                const FString Was = Statue->GetMaterial(I) ? Statue->GetMaterial(I)->GetName() : FString();
                const bool bCoat = Was.Contains(TEXT("Coat")), bDark = Was.Contains(TEXT("Trousers")) || Was.Contains(TEXT("Boots")) || Was.Contains(TEXT("Tie")) || Was.Contains(TEXT("Hair")) || Was.Contains(TEXT("Scalp"));
                Bronze->SetVectorParameterValue(TEXT("Tint"), bDark ? FLinearColor(.1f, .085f, .05f) : FLinearColor(.2f, .165f, .09f)); Bronze->SetScalarParameterValue(TEXT("SkyOcclusion"), .7f); Bronze->SetScalarParameterValue(TEXT("RoughScale"), 1.7f);
                Bronze->SetVectorParameterValue(TEXT("GrimeColor"), FLinearColor(.035f, .075f, .058f)); Bronze->SetScalarParameterValue(TEXT("GrimeAmount"), bCoat ? .62f : bDark ? .4f : .5f); Bronze->SetScalarParameterValue(TEXT("MetalScale"), .7f);
                if (UMaterialInterface* Mi = Statue->GetMaterial(I))
                {
                    TArray<FMaterialParameterInfo> Infos; TArray<FGuid> Ids; Mi->GetAllTextureParameterInfo(Infos, Ids);
                    for (const FMaterialParameterInfo& In : Infos) if (In.Name.ToString().Contains(TEXT("Normal"))) { UTexture* Nm = nullptr; if (Mi->GetTextureParameterValue(In, Nm) && Nm) { Bronze->SetTextureParameterValue(TEXT("Normal"), Nm); break; } }
                }
                Statue->SetMaterial(I, Bronze);
            }
            if (Pose) { Statue->PlayAnimation(Pose, false); Statue->SetPosition(.6f, false); Statue->SetPlayRate(0.f); }
            // his bowler, on the head as posed
            Statue->TickAnimation(0.f, false); Statue->RefreshBoneTransforms();
            const FVector Hd = Statue->GetBoneTransform(FName(TEXT("head")), RTS_Component).GetLocation() * 2.1f;
            const FVector Hat = C + FVector(0, 0, Cap + 46.f) + FRotator(0.f, -90.f, 0.f).RotateVector(Hd) + FVector(4.f, 0.f, 19.f);
            const FVector2D Bowler[] = {{0.f, 25.f}, {9.f, 24.f}, {17.f, 19.f}, {21.f, 10.f}, {21.5f, 2.f}, {23.f, 1.f}, {30.f, 3.f}, {32.f, 5.f}, {31.f, 2.f}, {22.f, -2.f}, {0.f, -2.f}};
            Props.LatheSmooth(Hat, Bowler, 28, DK(DPaint, .075f, .085f, .06f), 3, .84f);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_STATUE head=%s"), *Hd.ToCompactString());
            Statue->SetCullDistance(0.f);
        }
        Solid.Box(C + FVector(0, 0, Cap + 230.f), FVector(48.f, 48.f, 190.f), 0.f, DayGranite);
        Props.Box(C + FVector(10.f, 96.f, Cap + 80.f), FVector(34.f, 8.f, 24.f), 0.f, HVerdigris);   // his briefcase, set down by him
        DBar(Props, C + FVector(2.f, 96.f, Cap + 108.f), C + FVector(18.f, 96.f, Cap + 108.f), 4.f, HVerdigris);
        Props.Box(C + FVector(10.f, 96.f, Cap + 28.f), FVector(40.f, 14.f, 28.f), 0.f, DayGranite);
    }

    // 3. The glass tower east of the on-ramp: a granite podium, up its flank from the ramp by wall jumps off a sign pylon; on
    // its terrace the window cleaners' cradle, which starts up its ropes when he stands on it, 74 m up the glass; a running leap
    // off its end to the maintenance ledge, another over where the ledge is out, a ladder to the roof, and the cradle's own
    // crane to climb.
    {
        constexpr float Px0 = RampX1, Px1 = 7800.f, Py0 = -DInnerY, Py1 = -DWalkOut, Pod = 1240.f, Gx0 = 5400.f, Gx1 = 7600.f, Gy0 = -7200.f, Gy1 = -2000.f, Roof = 9000.f, LedgeZ = 8600.f;
        const FColor Glass = DK(DWindow, .1f, .14f, .17f), Mull = DK(DPaint, .13f, .16f, .18f);
        Tier(Walls, Solid, Px0, Py0, Px1, Py1, 0.f, Pod, DayGranite, Frame, 320.f, 420.f);
        Both(D(Gx0, Gy0, Pod), D(Gx1, Gy1, Roof), Mull);
        const int32 Rows = 19; const float Rh = (Roof - Pod - 160.f) / Rows;
        DWindows(Walls, D(Gx0 + 40.f, Gy1 + 3.f, 0), D(Gx1 - 40.f, Gy1 + 3.f, 0), Pod + 80.f, Roof - 80.f, FVector(0, 1, 0), 12, Rows, Glass); DWindows(Walls, D(Gx0 + 40.f, Gy0 - 3.f, 0), D(Gx1 - 40.f, Gy0 - 3.f, 0), Pod + 80.f, Roof - 80.f, FVector(0, -1, 0), 12, Rows, Glass);
        DWindows(Walls, D(Gx0 - 3.f, Gy1 - 40.f, 0), D(Gx0 - 3.f, Gy0 + 40.f, 0), Pod + 80.f, Roof - 80.f, FVector(-1, 0, 0), 28, Rows, Glass); DWindows(Walls, D(Gx1 + 3.f, Gy0 + 40.f, 0), D(Gx1 + 3.f, Gy1 - 40.f, 0), Pod + 80.f, Roof - 80.f, FVector(1, 0, 0), 28, Rows, Glass);
        for (float Y = Gy0 + 40.f; Y < Gy1; Y += (Gy1 - Gy0 - 80.f) / 14.f) for (const float X : {Gx0 - 12.f, Gx1}) DBlock(Walls, D(X, Y - 4.f, Pod), D(X + 12.f, Y + 4.f, Roof), Mull);
        for (float X = Gx0 + 40.f; X < Gx1; X += (Gx1 - Gx0 - 80.f) / 6.f) for (const float Y : {Gy0 - 12.f, Gy1}) DBlock(Walls, D(X - 4.f, Y, Pod), D(X + 4.f, Y + 12.f, Roof), Mull);
        for (int32 K = 1; K < Rows; ++K) { const float Z = Pod + 80.f + K * Rh; DBlock(Walls, D(Gx0 - 7.f, Gy0 - 7.f, Z - 9.f), D(Gx1 + 7.f, Gy1 + 7.f, Z + 9.f), Mull); }
        for (const FVector4f& E : {FVector4f(Gx0, Gy0, Gx0 + 25.f, Gy1), FVector4f(Gx1 - 25.f, Gy0, Gx1, Gy1), FVector4f(Gx0, Gy0, Gx1, Gy0 + 25.f), FVector4f(Gx0, Gy1 - 25.f, Gx1, Gy1)}) Both(D(E.X, E.Y, Roof), D(E.Z, E.W, Roof + 30.f), Mull);
        // the lobby: the podium's doors on D1, its canopy; the pylon on the ramp with the tower's mark (no words)
        DBlock(Walls, D(5500.f, Py1, CurbH), D(6900.f, Py1 + 5.f, 420.f), DayShopGlow); for (float X = 5500.f; X < 6910.f; X += 200.f) DBlock(Walls, D(X - 5.f, Py1, CurbH), D(X + 5.f, Py1 + 12.f, 420.f), DayIron);
        DSlabB(Props, D(5350.f, Py1, 440.f), D(7050.f, Py1 + 260.f, 465.f), DayCanopy); for (const float X : {5700.f, 6200.f, 6700.f}) DCan(Walls, D(X, Py1 + 150.f, 436.f), 9.f, 4.f, 8, DayDownlight);
        AddLamp(D(6200.f, Py1 + 170.f, 400.f), 70.f, 900.f, false);
        Both(D(Px0 - 120.f, -2420.f, 0.f), D(Px0 - 100.f, -2180.f, Pod + 150.f), HFin);
        for (const float Z : {700.f, 780.f, 860.f}) DBlock(Walls, D(Px0 - 124.f, -2370.f + (Z - 700.f) * .4f, Z), D(Px0 - 120.f, -2230.f - (Z - 700.f) * .4f, Z + 46.f), DK(DGlow, .35f, .55f, .7f));
        // the terrace: rails but over the way up, planters, the ropes
        Rail(D(Px0 + 6.f, Py0 + 10.f, Pod), D(Px0 + 6.f, -2440.f, Pod), HGalv); Rail(D(Px0 + 6.f, -2160.f, Pod), D(Px0 + 6.f, Py1 - 10.f, Pod), HGalv); Rail(D(Px0 + 6.f, Py1 - 6.f, Pod), D(Px1 - 6.f, Py1 - 6.f, Pod), HGalv);
        for (const float Y : {-3300.f, -5700.f, -6700.f}) DBlock(Props, D(Px0 + 60.f, Y - 110.f, Pod), D(Px0 + 150.f, Y + 110.f, Pod + 58.f), DayGranite);
        constexpr float Cx0 = 5278.f, Cx1 = 5386.f, Cy0 = -4700.f, Cy1 = -4100.f;
        for (const float Y : {Cy0 + 60.f, Cy1 - 60.f}) for (const float X : {Cx0 + 8.f}) DBar(Walls, D(X, Y, Pod), D(X, Y, Roof + 480.f), 2.2f, DayIron);
        {   // the cradle itself (its own mesh: it moves): a decked trough, its rails, a motor at each end, open at its north end
            FMapSurf S; const FColor Cr = DK(DPaint, .72f, .42f, .05f);
            DSlabB(S, D(Cx0, Cy0, Pod - 3.f), D(Cx1, Cy1, Pod + 3.f), HGrate);
            for (const float H : {14.f, 55.f, 100.f}) DBar(S, D(Cx0 + 3.f, Cy0, Pod + H), D(Cx0 + 3.f, Cy1 - 130.f, Pod + H), H < 20.f ? 6.f : 4.f, Cr);
            for (const float H : {55.f, 100.f}) DBar(S, D(Cx0 + 3.f, Cy0 + 2.f, Pod + H), D(Cx1 - 3.f, Cy0 + 2.f, Pod + H), 4.f, Cr);
            for (float Y = Cy0 + 4.f; Y < Cy1 - 100.f; Y += 155.f) DBar(S, D(Cx0 + 3.f, Y, Pod), D(Cx0 + 3.f, Y, Pod + 100.f), 4.f, Cr);
            for (const float Y : {Cy0 + 60.f, Cy1 - 150.f}) S.Box(D(Cx0 - 12.f, Y, Pod + 70.f), FVector(12.f, 20.f, 26.f), 0.f, HGalv);
            S.Lathe(D(Cx1 - 24.f, Cy0 + 40.f, Pod + 3.f), TArray<FVector2D>{{0.f, 2.f}, {12.f, 26.f}, {14.f, 26.f}, {11.f, 0.f}}, 12, DK(DPaint, .08f, .2f, .42f));   // a bucket
            AddLift(TEXT("CityCradle"), S, nullptr, FBox2D(FVector2D(DayAt.X + Cx0, DayAt.Y + Cy0), FVector2D(DayAt.X + Cx1, DayAt.Y + Cy1)), Pod + 3.f, LedgeZ + 3.f, 420.f);
        }
        // the maintenance ledge at the top, out in one place
        for (const FVector2D& Sp : {FVector2D(-4005.f, -3300.f), FVector2D(-3205.f, -2400.f)})
        {
            DSlabB(Props, D(5292.f, Sp.X, LedgeZ - 6.f), D(Gx0, Sp.Y, LedgeZ), HGrate);
            for (float Y = Sp.X + 20.f; Y < Sp.Y; Y += 165.f) DBeam(Walls, D(5300.f, Y, LedgeZ - 8.f), D(Gx0, Y, LedgeZ - 95.f), 5.f, Mull);
            for (const float H : {50.f, 100.f}) DBar(Props, D(5295.f, Sp.X + 140.f, LedgeZ + H), D(5295.f, Sp.Y - (Sp.X < -4000.f ? 140.f : 0.f), LedgeZ + H), 4.f, HGalv);
        }
        AddLadder(Walls, D(Gx0 - 20.5f, -2600.f, LedgeZ), FVector(-1, 0, 0), Roof + 30.f, D(Gx0, -2600.f, Roof + 30.f));
        // the roof: plant, and the cradle's crane on its rails: a carriage, a mast, two arms out over the edge, a deck on top
        for (const FVector4f& B : {FVector4f(6500.f, -6600.f, 7200.f, -5600.f), FVector4f(6700.f, -3300.f, 7200.f, -2700.f)}) { DBlock(Props, D(B.X, B.Y, Roof), D(B.Z, B.W, Roof + 260.f), HGalv); for (float X = B.X + 90.f; X < B.Z - 60.f; X += 190.f) DCan(Walls, D(X, (B.Y + B.W) * .5f, Roof + 260.f), 70.f, 10.f, 14, DayIron); }
        for (const float X : {5960.f, 6240.f}) DBlock(Walls, D(X - 6.f, Gy0 + 100.f, Roof), D(X + 6.f, Gy1 - 100.f, Roof + 8.f), HGalv);
        {
            constexpr float Mx = 6100.f, My = -4400.f, Top = Roof + 560.f;
            DBlock(Props, D(Mx - 170.f, My - 190.f, Roof + 14.f), D(Mx + 170.f, My + 90.f, Roof + 110.f), HYellow);
            DBlock(Props, D(Mx - 40.f, My - 40.f, Roof + 110.f), D(Mx + 40.f, My + 40.f, Top - 8.f), HYellow);
            DSlabB(Props, D(Mx - 115.f, My - 115.f, Top - 8.f), D(Mx + 115.f, My + 115.f, Top), HGrate);
            for (const float Y : {Cy0 + 60.f, Cy1 - 60.f}) { DBeam(Walls, D(Mx, My, Roof + 420.f), D(Cx0 + 8.f, Y, Roof + 480.f), 18.f, HYellow); DBeam(Walls, D(Mx, My, Roof + 540.f), D(Cx0 + 200.f, Y, Roof + 486.f), 5.f, HYellow); }
            Rail(D(Mx - 112.f, My - 112.f, Top), D(Mx + 112.f, My - 112.f, Top), HYellow); Rail(D(Mx - 112.f, My - 112.f, Top), D(Mx - 112.f, My + 112.f, Top), HYellow); Rail(D(Mx + 112.f, My - 112.f, Top), D(Mx + 112.f, My + 112.f, Top), HYellow);
            Rail(D(Mx - 112.f, My + 112.f, Top), D(Mx - 42.f, My + 112.f, Top), HYellow); Rail(D(Mx + 42.f, My + 112.f, Top), D(Mx + 112.f, My + 112.f, Top), HYellow);
            Summit(TEXT("CityDayCradle"), D(Mx, My + 135.5f, Roof), FVector(0, 1, 0), Top, D(Mx, My + 115.f, Top), D(Mx - 60.f, My - 50.f, Top));
            TArray<FEscapeStep>& W = HighRoutes.AddDefaulted_GetRef();
            W = {Go(4000.f, -1450.f, CurbH), Go(4000.f, -2060.f, CurbH), Go(4540.f, -2100.f, CurbH), Go(4526.f, -2300.f, CurbH), Chimney(FVector(-1, 0, 0), 4700.f, -2300.f, Pod), Go(5150.f, -3900.f, Pod), Go(5330.f, -4000.f, Pod), Go(5334.f, -4200.f, Pod + 3.f),
                 Leap(0.f, 0.f, 5338.f, -4450.f, Pod + 3.f, 5, LedgeZ + 3.f), Go(5338.f, -4600.f, LedgeZ + 3.f), Leap(5338.f, -4113.f, 5342.f, -3945.f, LedgeZ), Go(5342.f, -3600.f, LedgeZ), Leap(5342.f, -3313.f, 5342.f, -3140.f, LedgeZ), Go(5336.f, -2620.f, LedgeZ),
                 Climb(Gx0 - 20.5f, -2600.f, LedgeZ, FVector(-1, 0, 0), Roof + 30.f), Go(5650.f, -2700.f, Roof), Go(Mx, My + 230.f, Roof), Climb(Mx, My + 135.5f, Roof, FVector(0, 1, 0), Top), Go(Mx - 70.f, My - 60.f, Top)};
        }
        for (const float Sx : {0.f, 1.f}) AddColorLamp(D(FMath::Lerp(Gx0 + 60.f, Gx1 - 60.f, Sx), Gy1 - 60.f, Roof + 120.f), FLinearColor(1.f, .08f, .04f), 8.f, 500.f);
    }

    // 4. The tallest tower, north of the plaza down a slot between its north buildings (it replaces the metropolis' far one,
    // SpireAt). A builders' hoist up its front, for the crown's repairs, takes him 340 m to its second setback. Then by hand:
    // between the next setback and a buttress; along its ledge, over where that has fallen, round the corner, along the bare
    // wall where more of it has (a side wall run); up another pair; a ladder, the next ledge, a third pair; the lit crown's
    // ladder; and the mast's, to the lamp deck at 406 m.
    {
        const float Cy = TowerAt.Y;
        constexpr float T0 = 3400.f, T1 = 2400.f, T2 = 1500.f, T2b = 1400.f, T3 = 900.f, T3b = 820.f, T4 = 500.f;
        constexpr float Z0 = 22000.f, Z1 = 34000.f, Z2 = 35200.f, Z2b = 36400.f, Z3 = 37400.f, Z3b = 38400.f, Z4 = 39600.f, Deck = 40600.f, Cut = 300.f;
        const FColor St = HPale;
        // the forecourt and the slot to it; the Astral either side of it
        DBlock(Ground, D(-DPlazaHalf, DPlazaY1, -300.f), D(DPlazaHalf, Cy - T0 + 20.f, CurbH), DaySlab);
        AstralField(Astral, R, -DTowerHalf, DayY1, -DPlazaHalf, DTowerY1, [](float X, float) { return -DPlazaHalf - X; });
        AstralField(Astral, R, DPlazaHalf, DayY1, DTowerHalf, DTowerY1, [](float X, float) { return X - DPlazaHalf; });
        Tier(Walls, Solid, -T0, Cy - T0, T0, Cy + T0, 0.f, Z0, St, Frame, 270.f, 400.f, 34.f);
        Tier(Walls, Solid, -T1, Cy - T1, T1, Cy + T1, Z0, Z1, St, Frame, 270.f, 400.f, 34.f);
        for (const float X : {-900.f, 900.f}) Both(D(X - 300.f, Cy - T0 - 1.f, Z0 * 0.f), D(X + 300.f, Cy - T1 + 1.f, Z1), St);   // the front's two piers, up past the first setback
        for (const float X : {-900.f, 900.f}) DWindows(Walls, D(X - 200.f, Cy - T0 - 4.f, 0), D(X + 200.f, Cy - T0 - 4.f, 0), Z0 + 400.f, Z1 - 400.f, FVector(0, -1, 0), 2, 28, Frame);
        // its doors, under a great arch of glass between the piers
        {
            const FVector2D Op[] = {{600.f, 420.f}};
            DArchWall(Walls, &Solid, D(-600.f, Cy - T0 - 60.f, 0.f), FVector(1, 0, 0), FVector(0, 1, 0), 1200.f, 60.f, 2200.f, Op, 1300.f, DayGranite, 20);
            Walls.Face(D(-420.f, Cy - T0 - 8.f, CurbH), D(420.f, Cy - T0 - 8.f, CurbH), D(420.f, Cy - T0 - 8.f, 1720.f), D(-420.f, Cy - T0 - 8.f, 1720.f), FVector(0, -1, 0), DayShopGlow);
            for (float X = -280.f; X < 300.f; X += 140.f) DBlock(Walls, D(X - 5.f, Cy - T0 - 16.f, CurbH), D(X + 5.f, Cy - T0 - 8.f, 1720.f), DayIron);
            for (float Z = 330.f; Z < 1700.f; Z += 300.f) DBlock(Walls, D(-420.f, Cy - T0 - 16.f, Z), D(420.f, Cy - T0 - 8.f, Z + 8.f), DayIron);
            AddLamp(D(0.f, Cy - T0 - 160.f, 500.f), 120.f, 1400.f, false);
        }
        // the third setback in two stages, the lower a ledge 1 m wide round the upper, fallen in two places
        Tier(Walls, Solid, -T2, Cy - T2, T2, Cy + T2, Z1, Z2 - Cut, St, Frame, 270.f, 380.f);
        Tier(Walls, Solid, -T2b, Cy - T2b, T2b, Cy + T2b, Z2 - Cut, Z2b, St, Frame, 270.f, 400.f);
        auto Ledge = [&](float X0, float Y0, float X1, float Y1) { Both(D(X0, Y0, Z2 - Cut), D(X1, Y1, Z2), DayGranite); };
        const float S0 = Cy - T2, S1 = Cy - T2b, N0 = Cy + T2b, N1 = Cy + T2;
        Ledge(-T2, S0, -1095.f, S1); Ledge(-1000.f, S0, T2, S1);                                   // the south, out at -1095..-1000
        Ledge(T2b, S1, T2, N0); Ledge(-T2, N0, T2, N1);
        Ledge(-T2, S1, -T2b, Cy - 1000.f); Ledge(-T2, Cy - 720.f, -T2b, N0);                       // the west, out over 2.8 m
        for (const float Y : {Cy - 1000.f, Cy - 720.f}) for (int32 K = 0; K < 5; ++K) Walls.Box(D(-T2 + 12.f + K * 18.f, Y, Z2 - 40.f - K * 37.f), FVector(16.f, 14.f, 14.f), K * 31.f, HFin);
        Both(D(-1640.f, Cy - 200.f, Z2 - 60.f), D(-T2, Cy + 200.f, Z2), DayGranite);               // a corbelled landing for the next pair
        for (const float Y : {Cy - 150.f, Cy, Cy + 150.f}) DBeam(Walls, D(-1620.f, Y, Z2 - 60.f), D(-T2, Y, Z2 - 230.f), 22.f, DayGranite);
        Both(D(-720.f, S0 - 120.f, Z1), D(-480.f, S0 - 100.f, Z2 + 150.f), HFin);                  // buttress 1
        Both(D(-1520.f, Cy - 120.f, Z2), D(-1500.f, Cy + 120.f, Z2b + 150.f), HFin);               // buttress 2 (a metre off T2b's west)
        // the fourth setback, the same in two stages
        Tier(Walls, Solid, -T3, Cy - T3, T3, Cy + T3, Z2b, Z3, St, Frame, 270.f, 360.f);
        Tier(Walls, Solid, -T3b, Cy - T3b, T3b, Cy + T3b, Z3, Z3b, St, Frame, 270.f, 360.f);
        Both(D(-200.f, Cy - T3 - 120.f, Z3 - 60.f), D(200.f, Cy - T3, Z3), DayGranite);
        for (const float X : {-150.f, 0.f, 150.f}) DBeam(Walls, D(X, Cy - T3 - 100.f, Z3 - 60.f), D(X, Cy - T3, Z3 - 210.f), 22.f, DayGranite);
        Both(D(-120.f, Cy - T3b - 120.f, Z3), D(120.f, Cy - T3b - 100.f, Z3b + 150.f), HFin);      // buttress 3
        // the crown: ribs over a lit band, the mast's deck, the spire over it
        Both(D(-T4, Cy - T4, Z3b), D(T4, Cy + T4, Z4), St);
        for (const float Sg : {-1.f, 1.f})
        {
            DBlock(Walls, D(-T4 + 30.f, Cy + Sg * (T4 + 1.5f) - 1.5f, Z3b + 180.f), D(T4 - 30.f, Cy + Sg * (T4 + 1.5f) + 1.5f, Z4 - 60.f), HBand);
            DBlock(Walls, D(Sg * (T4 + 1.5f) - 1.5f, Cy - T4 + 30.f, Z3b + 180.f), D(Sg * (T4 + 1.5f) + 1.5f, Cy + T4 - 30.f, Z4 - 60.f), HBand);
            for (float U = -T4 + 30.f; U < T4; U += 94.f)
            {
                if (!(Sg < 0.f && FMath::Abs(U - 150.f) < 60.f)) DBlock(Walls, D(U - 9.f, Cy + Sg * T4, Z3b), D(U + 9.f, Cy + Sg * (T4 + 16.f), Z4 + 70.f), DayGranite);
                DBlock(Walls, D(Sg * T4, Cy + U - 9.f, Z3b), D(Sg * (T4 + 16.f), Cy + U + 9.f, Z4 + 70.f), DayGranite);
            }
        }
        for (const FVector2D& Z : {FVector2D(Z0, T0), FVector2D(Z1, T1)})   // a lit band under each great setback
            for (const float Sg : {-1.f, 1.f})
            {
                DBlock(Walls, D(-Z.Y + 60.f, Cy + Sg * Z.Y - 5.f, Z.X - 170.f), D(Z.Y - 60.f, Cy + Sg * Z.Y + 5.f, Z.X - 60.f), HBand);
                DBlock(Walls, D(Sg * Z.Y - 5.f, Cy - Z.Y + 60.f, Z.X - 170.f), D(Sg * Z.Y + 5.f, Cy + Z.Y - 60.f, Z.X - 60.f), HBand);
            }
        {
            const FVector Ax = D(0.f, Cy, 0.f);
            const FVector2D Mast[] = {{0.f, 45200.f}, {7.f, 45000.f}, {16.f, 43200.f}, {34.f, 41600.f}, {58.f, Deck}, {70.f, Z4}};
            Props.Lathe(Ax, Mast, 12, HGalv);
            for (float Z = Deck + 250.f; Z < 44000.f; Z += 420.f) { const float Rr = FMath::Lerp(60.f, 14.f, (Z - Deck) / 4000.f) + 10.f; DCan(Walls, Ax + FVector(0, 0, Z), Rr, 12.f, 12, HGalv); }
            DSlabB(Props, D(-160.f, Cy - 160.f, Deck - 12.f), D(160.f, Cy + 160.f, Deck), HGrate);
            for (const float Sx : {-1.f, 1.f}) for (const float Sy : {-1.f, 1.f}) DBeam(Walls, D(Sx * 150.f, Cy + Sy * 150.f, Deck - 12.f), D(Sx * 40.f, Cy + Sy * 40.f, Deck - 230.f), 7.f, HGalv);
            Rail(D(-157.f, Cy + 157.f, Deck), D(157.f, Cy + 157.f, Deck), HGalv); for (const float Sg : {-1.f, 1.f}) { Rail(D(Sg * 157.f, Cy - 157.f, Deck), D(Sg * 157.f, Cy + 157.f, Deck), HGalv); Rail(D(Sg * 157.f, Cy - 157.f, Deck), D(Sg * 42.f, Cy - 157.f, Deck), HGalv); }
            for (const FVector& P : {D(-150.f, Cy + 150.f, Deck + 104.f), D(150.f, Cy + 150.f, Deck + 104.f), D(0.f, Cy, 45200.f)}) { DCan(Walls, P, 9.f, 14.f, 8, DK(DGlow, .9f, .06f, .03f)); AddColorLamp(P + FVector(0, 0, 20.f), FLinearColor(1.f, .08f, .04f), 8.f, 600.f); }
        }
        // the hoist: a lattice mast up the east pier, the platform beside it
        constexpr float Hx0 = 780.f, Hx1 = 1020.f; const float Hy0 = Cy - T0 - 232.f, Hy1 = Cy - T0 - 8.f;
        for (const float X : {Hx0 - 70.f, Hx0 - 22.f}) for (const float Y : {Hy1 - 70.f, Hy1 - 22.f}) DBlock(Props, D(X - 4.f, Y - 4.f, CurbH), D(X + 4.f, Y + 4.f, Z1 + 260.f), HYellow);
        for (float Z = CurbH; Z < Z1 + 200.f; Z += 150.f)
        {
            DBeam(Walls, D(Hx0 - 70.f, Hy1 - 70.f, Z), D(Hx0 - 22.f, Hy1 - 70.f, Z + 150.f), 3.f, HYellow); DBeam(Walls, D(Hx0 - 22.f, Hy1 - 22.f, Z), D(Hx0 - 70.f, Hy1 - 22.f, Z + 150.f), 3.f, HYellow);
            if (static_cast<int32>(Z / 150.f) % 8 == 0) DBar(Walls, D(Hx0 - 46.f, Hy1 - 22.f, Z), D(Hx0 - 46.f, Cy - T0, Z), 5.f, HGalv);
        }
        {
            FMapSurf S, G; const float Z = CurbH;
            DSlabB(S, D(Hx0, Hy0, Z - 9.f), D(Hx1, Hy1, Z + 3.f), HGrate);
            for (const float X : {Hx0 + 3.f, Hx1 - 3.f}) { for (const float H : {14.f, 55.f, 105.f}) DBar(S, D(X, Hy0, Z + H), D(X, Hy1, Z + H), H < 20.f ? 6.f : 4.f, HYellow); for (const float Y : {Hy0 + 3.f, (Hy0 + Hy1) * .5f, Hy1 - 3.f}) DBar(S, D(X, Y, Z), D(X, Y, Z + 105.f), 4.f, HYellow); }
            S.Box(D(Hx0 - 12.f, Hy1 - 46.f, Z + 80.f), FVector(14.f, 24.f, 46.f), 0.f, HRed);   // its motor, on the mast's side
            for (const float H : {55.f, 105.f}) DBar(G, D(Hx0 + 4.f, Hy0 + 3.f, Z + H), D(Hx1 - 4.f, Hy0 + 3.f, Z + H), 4.f, HRed);
            for (float X = Hx0 + 8.f; X < Hx1; X += 55.f) DBar(G, D(X, Hy0 + 3.f, Z + 5.f), D(X, Hy0 + 3.f, Z + 105.f), 3.f, HRed);
            AddLift(TEXT("CityHoist"), S, &G, FBox2D(FVector2D(DayAt.X + Hx0, DayAt.Y + Hy0), FVector2D(DayAt.X + Hx1, DayAt.Y + Hy1)), Z + 3.f, Z1 + 3.f, 1100.f);
        }
        // the way
        AddLadder(Walls, D(-T3 - 20.5f, Cy, Z2b), FVector(-1, 0, 0), Z3, D(-T3, Cy, Z3));
        AddLadder(Walls, D(150.f, Cy - T4 - 20.5f, Z3b), FVector(0, -1, 0), Z4, D(150.f, Cy - T4, Z4));
        Summit(TEXT("CityDaySpire"), D(0.f, Cy - 180.5f, Z4), FVector(0, -1, 0), Deck, D(0.f, Cy - 160.f, Deck), D(105.f, Cy - 110.f, Deck));
        TArray<FEscapeStep>& W = HighRoutes.AddDefaulted_GetRef();
        W = {Go(0.f, 13400.f, CurbH), Go(0.f, 15600.f, CurbH), Go(900.f, 16150.f, CurbH), Go(900.f, Hy0 + 110.f, CurbH + 3.f), Leap(0.f, 0.f, 900.f, Hy0 + 110.f, CurbH + 3.f, 5, Z1 + 3.f), Go(900.f, Cy - T0 + 250.f, Z1), Go(900.f, Cy - T1 + 200.f, Z1), Go(0.f, 18100.f, Z1), Go(-430.f, S0 - 60.f, Z1), Go(-600.f, S0 - 74.f, Z1),
             Chimney(FVector(0, -1, 0), -600.f, S0 + 55.f, Z2), Go(-760.f, S0 + 48.f, Z2), Leap(-987.f, S0 + 48.f, -1160.f, S0 + 48.f, Z2), Go(-1445.f, S0 + 55.f, Z2), Go(-1434.f, S0 + 190.f, Z2), Leap(-1434.f, Cy - 1015.f, -1434.f, Cy - 650.f, Z2, 2, 1e6f),
             Go(-1445.f, Cy - 260.f, Z2), Go(-1474.f, Cy, Z2), Chimney(FVector(-1, 0, 0), -1320.f, Cy, Z2b), Go(-990.f, Cy, Z2b), Climb(-T3 - 20.5f, Cy, Z2b, FVector(-1, 0, 0), Z3),
             Go(-860.f, Cy - 200.f, Z3), Go(-858.f, Cy - 858.f, Z3), Go(-260.f, Cy - 862.f, Z3), Go(0.f, Cy - T3b - 74.f, Z3), Chimney(FVector(0, -1, 0), 0.f, Cy - T3b + 70.f, Z3b), Go(150.f, Cy - T4 - 100.f, Z3b), Climb(150.f, Cy - T4 - 20.5f, Z3b, FVector(0, -1, 0), Z4),
             Go(0.f, Cy - 270.f, Z4), Climb(0.f, Cy - 180.5f, Z4, FVector(0, -1, 0), Deck), Go(108.f, Cy - 100.f, Deck)};
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_HEIGHTS routes=%d summits=%d lifts=%d missing=%d"), HighRoutes.Num(), Summits.Num(), Lifts.Num(), Missing);
}

// ---- the lifts --------------------------------------------------------------------------------------------------------
// A platform that goes by itself (no prompts): a moment after he steps on it, it carries him to its other end; left alone a
// few seconds, it comes to whichever end he is nearer. It never comes down on him.
void ACitySetting::AddLift(const TCHAR* Name, FMapSurf& S, FMapSurf* Gate, const FBox2D& Area, float Lo, float Hi, float Speed)
{
    UMaterialInterface* Mat = StreetMid ? static_cast<UMaterialInterface*>(StreetMid) : Street;
    FLift L; L.Area = Area; L.Lo = L.Z = Lo; L.Hi = Hi; L.Speed = Speed;
    L.Mesh = Emit(Name, S, Mat, true, true); LiftMeshes.Add(L.Mesh);
    if (Gate) { L.Gate = Emit(*(FString(Name) + TEXT("Gate")), *Gate, Mat, true, true); LiftMeshes.Add(L.Gate); L.Gate->SetRelativeLocation(FVector(0, 0, -115.f)); }
    if (USoundWave* Hum = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_BusDry_00.SFX_BusDry_00")))
    {
        Hum->bLooping = true;
        auto* Att = NewObject<USoundAttenuation>(this);
        Att->Attenuation.bAttenuate = true; Att->Attenuation.bSpatialize = true;
        Att->Attenuation.AttenuationShape = EAttenuationShape::Sphere; Att->Attenuation.AttenuationShapeExtents = FVector(250.f, 0, 0); Att->Attenuation.FalloffDistance = 1800.f;
        L.Hum = NewObject<UAudioComponent>(this); L.Hum->SetupAttachment(L.Mesh); L.Hum->bAutoActivate = false; L.Hum->AttenuationSettings = Att;
        L.Hum->SetSound(Hum); L.Hum->SetRelativeLocation(FVector(Area.Min.X, Area.Max.Y, Lo + 80.f)); L.Hum->SetPitchMultiplier(1.55f); L.Hum->RegisterComponent(); LiftHums.Add(L.Hum);
    }
    else ++Missing;
    Lifts.Add(L);
}

void ACitySetting::TickLifts(float Dt)
{
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Chuck) return;
    const FVector P = CityLocal(Chuck->GetActorLocation());
    const float Feet = static_cast<float>(P.Z) - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    for (FLift& L : Lifts)
    {
        const bool bOver = L.Area.IsInside(FVector2D(P.X, P.Y));
        const bool bOn = bOver && Feet > L.Z - 12.f && Feet < L.Z + 40.f && Chuck->GetCharacterMovement()->IsMovingOnGround();
        const bool bRest = L.V == 0.f && (L.Z == L.Lo || L.Z == L.Hi);
        if (bOn) { L.On += Dt; L.Off = 0.f; } else { L.Off += Dt; if (L.Off > .5f) { L.On = 0.f; L.bRode = false; } }
        if (bRest && bOn && L.On > .7f && !L.bRode) { L.bRode = true; L.Goal = L.Z == L.Lo ? L.Hi : L.Lo; UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_LIFT go to=%.0f"), L.Goal); ++LiftRides; }
        if (bRest && L.Off > 4.f && FVector2D::Distance(L.Area.GetCenter(), FVector2D(P.X, P.Y)) < 9000.f) L.Goal = FMath::Abs(Feet - L.Lo) < FMath::Abs(Feet - L.Hi) ? L.Lo : L.Hi;
        if (L.Goal < -1e5f) L.Goal = L.Z;
        const float Left = L.Goal - L.Z;
        if (FMath::Abs(Left) > .01f)
        {
            const bool bUnder = Left < 0.f && L.Area.ExpandBy(40.f).IsInside(FVector2D(P.X, P.Y)) && Feet < L.Z - 12.f && Feet > L.Z - 400.f;
            constexpr float Acc = 260.f;
            const float Want = bUnder ? 0.f : FMath::Min(L.Speed, FMath::Sqrt(2.f * Acc * FMath::Abs(Left)) + 6.f);
            L.V = FMath::FInterpConstantTo(L.V, Want, Dt, L.V > Want ? 1e5f : Acc);
            L.Z += FMath::Sign(Left) * FMath::Min(L.V * Dt, FMath::Abs(Left));
            if (FMath::Abs(L.Goal - L.Z) < .02f) { L.Z = L.Goal; L.V = 0.f; }
            L.Mesh->SetRelativeLocation(FVector(0, 0, L.Z - L.Lo));
            if (L.Gate) L.Gate->SetRelativeLocation(FVector(0, 0, L.Z - L.Lo - 115.f * (1.f - FMath::Clamp((L.Z - L.Lo) / 60.f, 0.f, 1.f))));
        }
        else L.V = 0.f;
        if (L.Hum)
        {
            const float Vol = .16f * FMath::Clamp(L.V / 200.f, 0.f, 1.f);
            if (Vol > .004f) { if (!L.Hum->IsPlaying()) L.Hum->Play(); L.Hum->SetVolumeMultiplier(Vol); } else if (L.Hum->IsPlaying()) L.Hum->Stop();
        }
    }
    // the wind, the higher he is over the day city
    const float Wind = bDay ? FMath::GetMappedRangeValueClamped(FVector2f(2600.f, 16000.f), FVector2f(0.f, .42f), Feet) : 0.f;
    if (Wind > .01f && !HighWind)
    {
        if (USoundWave* S = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_StormWind_00.SFX_StormWind_00")))
        { S->bLooping = true; HighWind = NewObject<UAudioComponent>(this); HighWind->SetupAttachment(RootComponent); HighWind->bAllowSpatialization = false; HighWind->bAutoActivate = false; HighWind->SetSound(S); HighWind->RegisterComponent(); }
    }
    if (HighWind) { if (Wind > .01f) { if (!HighWind->IsPlaying()) HighWind->Play(); HighWind->SetVolumeMultiplier(Wind); } else if (HighWind->IsPlaying()) HighWind->Stop(); }
}

bool ACitySetting::IsLiftAtRest(const FVector& Local, float Z) const
{
    for (const FLift& L : Lifts) if (L.Area.IsInside(FVector2D(Local.X, Local.Y))) return L.V == 0.f && FMath::Abs(L.Z - Z) < 1.f;
    return false;
}

// ---- the crumbling deck panels (2026-12-19, CITY.md "The overpass's parkour") -----------------------------------------
// Phlegethos' bleed slabs' look (PhlegethosBleed.cpp) on the day city's material: a crack's warning (violet Astral light in
// its cracks, a shudder, dust, the crack's sound), then the drop, tumbling, with an earth rumble.
void ACitySetting::AddCrumble(const TCHAR* Name, FMapSurf& Body, FMapSurf& Glow, const FVector& Top, const FVector2D& Half, int32 Group, float Delay)
{
    UMaterialInterface* Mat = StreetMid ? static_cast<UMaterialInterface*>(StreetMid) : Street;
    FCrumble C; C.C = Top; C.Half = Half; C.Group = Group; C.Delay = Delay;
    C.Mesh = Emit(Name, Body, Mat, true, true);
    C.Mesh->CreateMeshSection(1, Glow.V, Glow.T, Glow.N, Glow.UV, Glow.C, Glow.Tan, false);
    C.Mesh->SetMaterial(1, Mat); C.Mesh->SetMeshSectionVisible(1, false);
    CrumbleMeshes.Add(C.Mesh);
    if (CrumbleSounds.Num() == 0)
        for (const TCHAR* S : {TEXT("SFX_TempleSlabCrack_00"), TEXT("SFX_TempleSlabCrack_01"), TEXT("SFX_EarthRumble_00"), TEXT("SFX_EarthRumble_01"), TEXT("SFX_EarthRumble_02"), TEXT("SFX_EarthRumble_03")})
        {
            USoundBase* Snd = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s.%s"), S, S));
            Missing += !Snd; CrumbleSounds.Add(Snd);
        }
    Crumbles.Add(C);
}

void ACitySetting::TickCrumbles(float Dt)
{
    if (Crumbles.Num() == 0) return;
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Chuck) return;
    CrumbleClock += Dt;
    const float Now = CrumbleClock;
    const FVector P = CityLocal(Chuck->GetActorLocation());
    UPrimitiveComponent* Floor = Chuck->GetCharacterMovement()->IsMovingOnGround() ? Chuck->GetCharacterMovement()->CurrentFloor.HitResult.GetComponent() : nullptr;
    auto Place = [](FCrumble& C)
    {
        const FQuat Q(C.Rot);
        C.Mesh->SetRelativeLocationAndRotation(C.C + C.Drop - Q.RotateVector(C.C), Q);
    };
    auto Play = [&](int32 I, const FVector& Local, float Vol, float Pitch)
    {
        if (CrumbleSounds.IsValidIndex(I) && CrumbleSounds[I]) UGameplayStatics::PlaySoundAtLocation(this, CrumbleSounds[I], CityWorld(Local), Vol, Pitch);
    };
    auto Crack = [&](FCrumble& C, float Due)
    {
        if (C.State != 0) return;
        C.State = 1; C.At = Now; C.Due = Due; ++CrumbleCracks;
        C.Mesh->SetMeshSectionVisible(1, true);
        Play(FMath::RandBool() ? 0 : 1, C.C, .75f, FMath::FRandRange(.8f, .95f));
        if (AFeySpores* Fx = AFeySpores::Get(GetWorld())) Fx->Puff(CityWorld(C.C + FVector(0, 0, 4.f)), 8, 70.f, FLinearColor(.42f, .4f, .38f), 18.f, 2, 40.f);
    };
    // back after a death, or (each group) once he is 15 m from all of it
    const int32 Deaths = Chuck->GetFallDeaths() + Chuck->GetRespawns();
    const bool bDied = CrumbleDeaths >= 0 && Deaths != CrumbleDeaths;
    CrumbleDeaths = Deaths;
    TMap<int32, bool> Far;
    for (const FCrumble& C : Crumbles) { bool& F = Far.FindOrAdd(C.Group, true); F = F && FVector::Dist2D(P, C.C) > 1500.f; }
    for (int32 I = 0; I < Crumbles.Num(); ++I)
    {
        FCrumble& C = Crumbles[I];
        if (C.State == 0 || !(bDied || Far[C.Group])) continue;
        C.State = 0; C.Drop = C.Vel = FVector::ZeroVector; C.Rot = C.Spin = FRotator::ZeroRotator; Place(C);
        C.Mesh->SetVisibility(true); C.Mesh->SetMeshSectionVisible(1, false); C.Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        ++CrumbleRearms;
    }
    // stood on: a lone panel cracks, to drop Delay later; a group's panels all crack, each to drop Delay after
    for (FCrumble& C : Crumbles)
    {
        if (C.State != 0 || !Floor || Floor != C.Mesh) continue;
        if (C.Group < 0) { Crack(C, Now + C.Delay); continue; }
        for (FCrumble& O : Crumbles) if (O.Group == C.Group) { if (O.Delay < 1.2f) ++CrumbleEarly; Crack(O, Now + O.Delay); }
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CRUMBLE_GROUP group=%d at=%s"), C.Group, *P.ToCompactString());
    }
    for (FCrumble& C : Crumbles)
    {
        if (C.State == 1)
        {
            // a shudder growing toward the drop, sinking a little (not shaken from under him: a moving floor's velocity goes
            // into his jump, and a shaken one flung him sideways off the lane)
            const float K = FMath::Clamp((Now - C.At) / FMath::Max(.3f, C.Due - C.At), 0.f, 1.f), J = Floor == C.Mesh ? 0.f : 1.6f * K;
            C.Drop = FVector(FMath::FRandRange(-J, J), FMath::FRandRange(-J, J), -6.f * K);
            C.Rot = FRotator(FMath::FRandRange(-J, J) * .3f, 0.f, FMath::FRandRange(-J, J) * .3f);
            Place(C);
            if (Now >= C.Due)
            {
                C.State = 2; C.At = Now; ++CrumbleFalls;
                C.Vel = FVector(0, 0, -80.f);
                C.Spin = FRotator(FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(-40.f, 40.f));
                C.Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Play(2 + FMath::RandRange(0, 3), C.C, .95f, FMath::FRandRange(.85f, 1.05f));
                if (AFeySpores* Fx = AFeySpores::Get(GetWorld())) Fx->Puff(CityWorld(C.C), 14, 120.f, FLinearColor(.4f, .38f, .36f), 30.f, 3, 70.f);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CRUMBLE_FALL at=%s on_it=%d"), *C.C.ToCompactString(), Floor == C.Mesh ? 1 : 0);
            }
        }
        else if (C.State == 2)
        {
            C.Vel.Z -= 980.f * Dt; C.Drop += C.Vel * Dt; C.Rot += C.Spin * Dt;
            Place(C);
            if (Now - C.At > 5.f) { C.State = 3; C.Mesh->SetVisibility(false); }
        }
    }
}

// ---- D5 on to D6 (2026-12-18) ------------------------------------------------------------------------------------------
// The user: "continue playable area past the broken overpass ... in a way that involves a parkour (not just jumps but full
// parkour ...) thematically appropriate that doesn't feel like a contrived obstacle course ... a route that eventually connects
// it to the collided street and doug fir forest portal". Past the overpass' east stub the expressway's next span has dropped at
// its far end; the sign gantry that stood over the next one fell across the gap where that span went; a short span still
// crosses the elevated railway, sagged. On the railway a train stopped where its viaduct broke, its middle car bridging the
// break; past it the line runs north along the downtown's east edge, one span gone with only its two rails left hanging, to
// where the viaduct ends, under a signal gantry, against a tower that fell from D6's south row and lies across the Astral on
// its side. Along its windows (it snapped in two as it fell), onto what is left of its foot, and down its rubble onto D6's
// south sidewalk. Walking down, balancing, running leaps, a sprint leap, a ladder, drops.
void ACitySetting::BuildInterchange(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Astral)
{
    auto D = [](float X, float Y, float Z) { return DayLocal(X, Y, Z); };
    FRandomStream R(1218);
    int32 SwingArms = 0;
    const FColor Silver = DK(DMetal, .62f, .64f, .67f), Stripe = DK(DPaint, .06f, .18f, .5f), Rubber = DK(DPaint, .04f, .04f, .045f), Rail = DK(DMetal, .4f, .36f, .33f);
    const FColor Sleeper = DK(DCard, .16f, .13f, .1f), Ballast = DK(DSlab, .36f, .35f, .33f), Frame = DK(DWindow, .2f, .22f, .25f), TowerStone = DK(DStone, .74f, .72f, .68f);
    const FColor SignalLamp = DK(DGlow, .9f, .08f, .04f), CabGlass = DK(DWindow, .1f, .12f, .14f);
    // a slab whose top runs from Z0 at X0 to Z1 at X1 (or along Y), Thick deep, every face
    auto Sloped = [&](FMapSurf& S, float X0, float X1, float Y0, float Y1, float Z0, float Z1, float Thick, const FColor& Top, const FColor& Body, bool bAlongY = false)
    {
        auto P = [&](float U, float V, bool bTop) { const float X = bAlongY ? FMath::Lerp(X0, X1, V) : FMath::Lerp(X0, X1, U), Y = bAlongY ? FMath::Lerp(Y0, Y1, U) : FMath::Lerp(Y0, Y1, V); return D(X, Y, FMath::Lerp(Z0, Z1, U) - (bTop ? 0.f : Thick)); };
        const FVector Up = (bAlongY ? FVector(0, Z0 - Z1, Y1 - Y0) : FVector(Z0 - Z1, 0, X1 - X0)).GetSafeNormal();
        const FVector Al = bAlongY ? FVector(0, 1, 0) : FVector(1, 0, 0), Ac = bAlongY ? FVector(1, 0, 0) : FVector(0, 1, 0);
        S.Face(P(0, 0, true), P(1, 0, true), P(1, 1, true), P(0, 1, true), Up, Top);
        S.Face(P(0, 0, false), P(0, 1, false), P(1, 1, false), P(1, 0, false), -Up, Body);
        S.Face(P(0, 0, false), P(1, 0, false), P(1, 0, true), P(0, 0, true), -Ac, Body); S.Face(P(0, 1, false), P(0, 1, true), P(1, 1, true), P(1, 1, false), Ac, Body);
        S.Face(P(0, 0, false), P(0, 0, true), P(0, 1, true), P(0, 1, false), -Al, Body); S.Face(P(1, 0, false), P(1, 1, false), P(1, 1, true), P(1, 0, true), Al, Body);
    };
    // a broken edge: rebar and crumbs out of it (Sg the way out over the gap; along X at X, or along Y at Y)
    auto Ragged = [&](float At, float Sg, float A0, float A1, float Z, bool bAlongX)
    {
        for (float A = A0 + 20.f; A < A1 - 20.f; A += R.FRandRange(38.f, 90.f))
        {
            const float L = R.FRandRange(18.f, 62.f), Zz = Z - R.FRandRange(24.f, 54.f), Dz = R.FRandRange(4.f, 34.f), Wo = R.FRandRange(-10.f, 10.f);
            if (bAlongX) DBeam(Walls, D(At - Sg * 4.f, A, Zz), D(At + Sg * L, A + Wo, Zz - Dz), 2.2f, HRebar);
            else DBeam(Walls, D(A, At - Sg * 4.f, Zz), D(A + Wo, At + Sg * L, Zz - Dz), 2.2f, HRebar);
            if (R.FRand() < .45f) Walls.Box(bAlongX ? D(At + Sg * R.FRandRange(-2.f, 12.f), A + 14.f, Z - R.FRandRange(30.f, 70.f)) : D(A + 14.f, At + Sg * R.FRandRange(-2.f, 12.f), Z - R.FRandRange(30.f, 70.f)), FVector(R.FRandRange(8.f, 20.f), R.FRandRange(10.f, 24.f), R.FRandRange(8.f, 18.f)), R.FRandRange(0.f, 80.f), HConcDark);
        }
    };
    auto WinQuad = [&](FMapSurf& S, const FVector& P0, const FVector& P1, const FVector& P2, const FVector& P3, const FVector& Nn, float Cols, float Rows)
    {
        const int32 I0 = S.Vert(P0, Nn, FVector2D(0, 0), Frame), I1 = S.Vert(P1, Nn, FVector2D(Cols, 0), Frame), I2 = S.Vert(P2, Nn, FVector2D(Cols, Rows), Frame), I3 = S.Vert(P3, Nn, FVector2D(0, Rows), Frame);
        S.TriFacing(I0, I1, I2, Nn); S.TriFacing(I0, I2, I3, Nn);
    };
    auto Pier = [&](float X, float Y, float HalfX, float HalfY, float Top)
    {
        DBlock(Props, D(X - HalfX * .5f, Y - HalfY * .5f, -4200.f), D(X + HalfX * .5f, Y + HalfY * .5f, Top - 90.f), HConc);
        DSlabB(Props, D(X - HalfX, Y - HalfY, Top - 190.f), D(X + HalfX, Y + HalfY, Top), HConc);
    };
    constexpr float Ym = (OvY0 + OvY1) * .5f;

    // ---- the expressway: the dropped span, the fallen gantry, the sagged span over the railway
    constexpr float S1X0 = 9520.f, S1X1 = 12300.f, S1Z0 = 890.f, S1Z1 = 640.f, S3X0 = 15000.f, S3X1 = 16300.f, S3Z = 780.f, TrY = -11150.f;
    auto S1Z = [&](float X) { return FMath::Lerp(S1Z0, S1Z1, (X - S1X0) / (S1X1 - S1X0)); };
    // (2026-12-19, CITY.md "The overpass's parkour") most of its deck gone into the Astral: its foot and its far end on its pier
    // stand, and between them a lane of cracked panels on what is left of its girders
    constexpr float FootX = 9900.f, FarX = 11520.f, LaneY0 = -11300.f, LaneY1 = -11000.f;
    const FColor Violet = DK(DGlow, .62f, .3f, 1.f);
    int32 PanelN = 0;
    // a panel that crumbles: its top from Za to Zb along X (or Y), its girder's piece under it, the lines of its cracks
    auto Panel = [&](float X0, float X1, float Y0, float Y1, float Za, float Zb, bool bAlongY, int32 Group, float Delay)
    {
        FMapSurf B, G;
        Sloped(B, X0 + (bAlongY ? 0.f : 4.f), X1 - (bAlongY ? 0.f : 4.f), Y0 + (bAlongY ? 4.f : 0.f), Y1 - (bAlongY ? 4.f : 0.f), Za, Zb, 62.f, DayAsphalt, HConc, bAlongY);
        const float Mx = (X0 + X1) * .5f, My = (Y0 + Y1) * .5f;
        if (bAlongY) DBeam(B, D(Mx, Y0 + 8.f, Za - 90.f), D(Mx, Y1 - 8.f, Zb - 90.f), 32.f, HGirder);
        else DBeam(B, D(X0 + 8.f, My, Za - 90.f), D(X1 - 8.f, My, Zb - 90.f), 32.f, HGirder);
        auto TopZ = [&](float X, float Y) { return bAlongY ? FMath::Lerp(Za, Zb, (Y - Y0) / (Y1 - Y0)) : FMath::Lerp(Za, Zb, (X - X0) / (X1 - X0)); };
        for (int32 K = 0; K < 3; ++K)   // three cracks across it, zigzag
        {
            float U = R.FRandRange(.15f, .85f), V = .04f;
            for (int32 Sg = 0; Sg < 6; ++Sg)
            {
                const float Un = FMath::Clamp(U + R.FRandRange(-.16f, .16f), .05f, .95f), Vn = V + .92f / 6.f;
                auto At = [&](float Uu, float Vv) { const float X = bAlongY ? FMath::Lerp(X0, X1, Uu) : FMath::Lerp(X0, X1, Vv), Y = bAlongY ? FMath::Lerp(Y0, Y1, Vv) : FMath::Lerp(Y0, Y1, Uu); return D(X, Y, TopZ(X, Y) + .9f); };
                const FVector A = At(U, V), Bp = At(Un, Vn), Sd = FVector::CrossProduct((Bp - A).GetSafeNormal(), FVector::UpVector) * 3.f;
                G.Face(A - Sd, Bp - Sd, Bp + Sd, A + Sd, FVector::UpVector, Violet);
                U = Un; V = Vn;
            }
        }
        AddCrumble(*FString::Printf(TEXT("CityCrumble%d"), PanelN++), B, G, D(Mx, My, TopZ(Mx, My)), FVector2D((X1 - X0) * .5f, (Y1 - Y0) * .5f), Group, Delay);
    };
    for (const FVector2D& Part : {FVector2D(S1X0, FootX), FVector2D(FarX, S1X1)})
    {
        Sloped(Ground, Part.X, Part.Y, OvY0, OvY1, S1Z(Part.X), S1Z(Part.Y), 62.f, DayAsphalt, HConc);
        for (float Y = OvY0 + 220.f; Y < OvY1; Y += 450.f) DBeam(Walls, D(Part.X + 40.f, Y, S1Z(Part.X) - 120.f), D(Part.Y - 40.f, Y, S1Z(Part.Y) - 120.f), 32.f, HGirder);
        for (float X = Part.X + 60.f; X + 300.f < Part.Y; X += 750.f) for (const float Y : {OvY0 + 600.f, OvY0 + 1200.f}) Walls.Face(D(X, Y - 7.f, S1Z(X) + .8f), D(X + 300.f, Y - 7.f, S1Z(X + 300.f) + .8f), D(X + 300.f, Y + 7.f, S1Z(X + 300.f) + .8f), D(X, Y + 7.f, S1Z(X) + .8f), FVector::UpVector, DayLine);
        Sloped(Props, Part.X + 10.f, Part.Y - 10.f, OvY0, OvY0 + 28.f, S1Z(Part.X) + 82.f, S1Z(Part.Y) + 82.f, 82.f, HConc, HConc);   // its south parapet (the north one went with the gantry)
    }
    Ragged(S1X0, -1.f, OvY0, OvY1, S1Z0, true); Ragged(S1X1, 1.f, OvY0, OvY1, S1Z1, true);
    Ragged(FootX, 1.f, OvY0, OvY1, S1Z(FootX), true); Ragged(FarX, -1.f, OvY0, OvY1, S1Z(FarX), true);
    // the lane: one panel alone; a piece held on a pier; a run of five that crack together as he steps on the first, each
    // dropping a second after a runner would have left it, and the short third going at once, to be jumped
    Panel(FootX, 10120.f, LaneY0, LaneY1, S1Z(FootX), S1Z(10120.f), false, -1, 1.4f);
    Sloped(Ground, 10120.f, 10600.f, LaneY0 - 60.f, LaneY1 + 60.f, S1Z(10120.f), S1Z(10600.f), 62.f, DayAsphalt, HConc);
    Ragged(10120.f, -1.f, LaneY0 - 60.f, LaneY1 + 60.f, S1Z(10120.f), true); Ragged(10600.f, 1.f, LaneY0 - 60.f, LaneY1 + 60.f, S1Z(10600.f), true);
    Pier(10360.f, (LaneY0 + LaneY1) * .5f, 110.f, 220.f, S1Z(10360.f) - 62.f);
    {
        constexpr float RunX0 = 10600.f, Pace = 225.f;   // (his run, cm/s)
        const float Cuts[] = {10600.f, 10800.f, 11000.f, 11120.f, 11320.f, FarX};
        for (int32 K = 0; K + 1 < UE_ARRAY_COUNT(Cuts); ++K)
            Panel(Cuts[K], Cuts[K + 1], LaneY0, LaneY1, S1Z(Cuts[K]), S1Z(Cuts[K + 1]), false, 0, K == 2 ? .9f : (Cuts[K + 1] - RunX0) / Pace + 1.f);
    }
    Pier(12100.f, Ym, 110.f, 820.f, S1Z1 - 70.f);   // (its far end come down on its pier's cap, cracked)
    // the gantry, fallen across: its catwalk the way, rising to the next span; its truss under it, its signs hanging off
    constexpr float TrX0 = 12240.f, TrX1 = 15060.f;
    auto TrZ = [&](float X) { return FMath::Lerp(S1Z1, S3Z, (X - TrX0) / (TrX1 - TrX0)); };
    Sloped(Props, TrX0, TrX1, TrY - 32.f, TrY + 32.f, S1Z1, S3Z, 8.f, HGrate, HGalv);
    for (const float Sy : {-1.f, 1.f})
    {
        DBeam(Walls, D(TrX0, TrY + Sy * 30.f, S1Z1 - 12.f), D(TrX1, TrY + Sy * 30.f, S3Z - 12.f), 9.f, HGalv);
        DBeam(Walls, D(TrX0, TrY + Sy * 30.f, S1Z1 - 150.f), D(TrX1, TrY + Sy * 30.f, S3Z - 150.f), 9.f, HGalv);
        for (float X = TrX0; X + 160.f < TrX1; X += 160.f) { DBeam(Walls, D(X, TrY + Sy * 30.f, TrZ(X) - 150.f), D(X + 80.f, TrY + Sy * 30.f, TrZ(X + 80.f) - 12.f), 4.f, HGalv); DBeam(Walls, D(X + 80.f, TrY + Sy * 30.f, TrZ(X + 80.f) - 12.f), D(X + 160.f, TrY + Sy * 30.f, TrZ(X + 160.f) - 150.f), 4.f, HGalv); }
    }
    for (const FVector2D& Sp : {FVector2D(12700.f, 13180.f), FVector2D(13500.f, 13980.f), FVector2D(14300.f, 14780.f)})   // the signs, swung down
    {
        const float Z = TrZ((Sp.X + Sp.Y) * .5f) - 160.f;
        Walls.Face(D(Sp.X, TrY - 40.f, Z), D(Sp.Y, TrY - 40.f, Z), D(Sp.Y, TrY - 120.f, Z - 220.f), D(Sp.X, TrY - 120.f, Z - 220.f), FVector(0, -1, .4f).GetSafeNormal(), HGreen);
        Walls.Face(D(Sp.X, TrY - 41.f, Z), D(Sp.X, TrY - 121.f, Z - 220.f), D(Sp.Y, TrY - 121.f, Z - 220.f), D(Sp.Y, TrY - 41.f, Z), FVector(0, 1, -.4f).GetSafeNormal(), HGalv);
    }
    Pier(13650.f, TrY - 300.f, 110.f, 500.f, TrZ(13650.f) - 160.f);   // the old pier between, still under it
    // the sagged span over the railway, ragged at both ends and along its north side
    // (2026-12-19) its north side over the tracks fallen back to S3Y1; a hole across it, crossed on a noise wall left standing
    // beside it (a single wall run); a piece of it hanging down beside the stopped train into the corridor to the second
    constexpr float S3Y1 = -11000.f, HoleX0 = 15300.f, HoleX1 = 15530.f;
    for (const FVector2D& Part : {FVector2D(S3X0, HoleX0), FVector2D(HoleX1, S3X1)})
    {
        DBlock(Ground, D(Part.X, OvY0, S3Z - 14.f), D(Part.Y, S3Y1, S3Z), DayAsphalt);
        DSlabB(Ground, D(Part.X + 6.f, OvY0, S3Z - 62.f), D(Part.Y - 6.f, S3Y1, S3Z - 14.f), HConc);
        for (float Y = OvY0 + 220.f; Y < S3Y1; Y += 450.f) DSlabB(Walls, D(Part.X + 40.f, Y - 16.f, S3Z - 170.f), D(Part.Y - 40.f, Y + 16.f, S3Z - 62.f), HGirder);
        DBlock(Props, D(Part.X + 10.f, OvY0, S3Z), D(Part.Y - 10.f, OvY0 + 28.f, S3Z + 82.f), HConc);
    }
    Ragged(S3X0, -1.f, OvY0, S3Y1, S3Z, true); Ragged(S3X1, 1.f, OvY0, S3Y1, S3Z, true); Ragged(S3Y1, 1.f, S3X0, S3X1, S3Z, false);
    Ragged(HoleX0, 1.f, OvY0, S3Y1, S3Z, true); Ragged(HoleX1, -1.f, OvY0, S3Y1, S3Z, true);
    for (const float X : {S3X0 + 80.f, S3X1 - 80.f}) Pier(X, Ym, 140.f, 820.f, S3Z - 170.f);
    {
        // the noise wall: grey-green panels between steel posts on a concrete footing, its run along the hole's north side
        constexpr float NwY = -11300.f, NwX0 = 15150.f, NwX1 = 15700.f, NwH = 300.f;
        const FColor NwPanel = DK(DPaint, .36f, .41f, .38f);
        DBlock(Props, D(NwX0, NwY, S3Z - 40.f), D(NwX1, NwY + 20.f, S3Z + NwH), NwPanel);
        DBlock(Walls, D(NwX0, NwY - 4.f, S3Z - 40.f), D(NwX1, NwY + 24.f, S3Z + 30.f), HConc);
        for (float X = NwX0; X <= NwX1 + 1.f; X += 275.f) DBlock(Walls, D(X - 9.f, NwY - 8.f, S3Z - 60.f), D(X + 9.f, NwY + 28.f, S3Z + NwH + 12.f), HGalv);
        for (float X = NwX0 + 20.f; X + 20.f < NwX1; X += 55.f) DBlock(Walls, D(X, NwY + 20.f, S3Z + 34.f), D(X + 3.f, NwY + 21.5f, S3Z + NwH - 6.f), DK(DPaint, .3f, .35f, .32f));   // its ribs
    }
    // the piece hanging down: from the span's broken edge to the viaduct's deck between the trains
    Sloped(Ground, 15810.f, 15945.f, S3Y1, -10300.f, S3Z, 300.f, 40.f, HConc, HConcDark, true);
    for (float X = 15830.f; X < 15940.f; X += 50.f) DBeam(Walls, D(X, S3Y1 + 10.f, S3Z - 30.f), D(X + R.FRandRange(-10.f, 10.f), S3Y1 - 30.f, S3Z - 20.f), 2.2f, HRebar);
    // two cars slid down the dropped span to its foot, against the parapet
    {
        FMapSurf Cars;
        struct FCar { float X, Y, Yaw; int32 Kind, Paint; };
        const float Pitch = -FMath::RadiansToDegrees(FMath::Atan2(S1Z0 - S1Z1, S1X1 - S1X0));
        for (const FCar& C : {FCar{11900.f, -12000.f, 8.f, 0, 5}})   // (2026-12-19: the other went with the deck)
        {
            FMapSurf One; ACityTraffic::Shape(One, static_cast<ACityTraffic::EType>(C.Kind), C.Paint, true);
            const FTransform X(FRotator(Pitch, C.Yaw, 0.f), D(C.X, C.Y, S1Z(C.X)));
            const int32 Base = Cars.V.Num();
            for (int32 I = 0; I < One.V.Num(); ++I) Cars.Vert(X.TransformPosition(One.V[I]), X.TransformVectorNoScale(One.N[I]), One.UV[I], One.C[I]);
            for (const int32 I : One.T) Cars.T.Add(Base + I);
            Solid.Box(D(C.X, C.Y, S1Z(C.X) + 70.f), FVector(220.f, 95.f, 70.f), C.Yaw, HGalv);
        }
        Emit(TEXT("CityDayParkedEast"), Cars, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityCar.M_CityCar")), true, true);
    }

    // (2026-12-19) the second train's cars parted here (the corridor), and where the trial kicks first (cm along from the lip)
    constexpr float CorridorGapY0 = -8840.f, CorridorGapY1 = -8700.f, ChainKickAlong = 200.f;
    // ---- the elevated railway: north along the downtown's east edge on its viaduct, broken under the train and once more
    constexpr float VX0 = 15350.f, VX1 = 15950.f, VXm = 15650.f, VZ = 300.f, VY0 = -12800.f, VY1 = 7000.f;
    // (2026-12-19) from under the sagged span's broken edge; the first break 10 m (the corridor's chained run), the second
    // crossed by the fallen catenary, a third on before the signal gantry (the finale)
    const FVector2D Decks[] = {{-10700.f, -8950.f}, {-7950.f, -1500.f}, {-500.f, 2900.f}, {4480.f, VY1}};
    for (const FVector2D& Dk : Decks)
    {
        DBlock(Ground, D(VX0, Dk.X, VZ - 20.f), D(VX1, Dk.Y, VZ), Ballast);
        DSlabB(Ground, D(VX0 + 20.f, Dk.X, VZ - 150.f), D(VX1 - 20.f, Dk.Y, VZ - 20.f), HConc);
        for (const float X : {VX0 + 140.f, VX1 - 140.f}) DSlabB(Walls, D(X - 30.f, Dk.X + 10.f, VZ - 260.f), D(X + 30.f, Dk.Y - 10.f, VZ - 150.f), HConcDark);
        for (const float X : {VX0, VX1 - 22.f}) DBlock(Props, D(X, Dk.X, VZ), D(X + 22.f, Dk.Y, VZ + 55.f), HConc);   // low parapets
        for (float Y = Dk.X + 30.f; Y + 26.f < Dk.Y; Y += 75.f) DBlock(Walls, D(VXm - 130.f, Y, VZ), D(VXm + 130.f, Y + 26.f, VZ + 6.f), Sleeper);
        for (const float X : {VXm - 72.f, VXm + 72.f}) DBlock(Walls, D(X - 4.f, Dk.X, VZ + 6.f), D(X + 4.f, Dk.Y, VZ + 15.f), Rail);
        // the third rail's cover, solid (2026-12-19, the user: no collision where it met the ladder), parted at the two ladders' feet
        {
            const float Gaps[] = {-10300.f, 6540.f}; float Y0 = Dk.X;   // (each gap 1.6 m)
            for (const float G : Gaps) if (G > Dk.X && G < Dk.Y) { DBlock(Props, D(VXm + 150.f, Y0, VZ + 6.f), D(VXm + 175.f, G - 80.f, VZ + 22.f), DK(DPaint, .5f, .42f, .12f)); Y0 = G + 80.f; }
            DBlock(Props, D(VXm + 150.f, Y0, VZ + 6.f), D(VXm + 175.f, Dk.Y, VZ + 22.f), DK(DPaint, .5f, .42f, .12f));
        }
        for (float Y = Dk.X + 900.f; Y < Dk.Y - 300.f; Y += 2400.f) Pier(VXm, Y, 180.f, 140.f, VZ - 150.f);
    }
    for (const FVector2D& Dk : Decks) { Ragged(Dk.X, -1.f, VX0, VX1, VZ, false); Ragged(Dk.Y, 1.f, VX0, VX1, VZ, false); }
    // (2026-12-19) the overhead wire, fallen across the second break: a mast on each broken end, the wire sagging between, its
    // droppers hanging with their arms at his grip's height (swing grips: brachiation, CITY.md "The overpass's parkour")
    auto Catenary = [&](float Ya, float Yb, TArrayView<const float> GripY, float Gz)
    {
        const FColor Wire = DK(DMetal, .3f, .24f, .18f);
        for (const float Y : {Ya, Yb})
        {
            DBlock(Props, D(VX0 + 16.f, Y - 14.f, VZ), D(VX0 + 44.f, Y + 14.f, VZ + 640.f), HGalv);
            DBar(Walls, D(VX0 + 30.f, Y, VZ + 610.f), D(VXm + 20.f, Y, VZ + 610.f), 8.f, HGalv);
            DBar(Walls, D(VX0 + 30.f, Y, VZ + 520.f), D(VXm - 60.f, Y, VZ + 600.f), 5.f, HGalv);
        }
        auto Zw = [&](float Y) { const float T = (Y - Ya) / (Yb - Ya); return VZ + 600.f - 200.f * 4.f * T * (1.f - T); };
        for (int32 K = 0; K < 16; ++K) { const float A = FMath::Lerp(Ya, Yb, K / 16.f), B = FMath::Lerp(Ya, Yb, (K + 1) / 16.f); DBeam(Walls, D(VXm, A, Zw(A)), D(VXm, B, Zw(B)), 2.4f, Wire); }
        for (const float Y : GripY)
        {
            DBar(Walls, D(VXm, Y, Zw(Y)), D(VXm, Y, Gz + 4.f), 2.4f, Wire);   // the dropper
            DBar(Walls, D(VXm - 30.f, Y, Gz), D(VXm + 30.f, Y, Gz), 4.5f, HGalv);   // its arm, across the line he swings along
            DBar(Walls, D(VXm - 30.f, Y, Gz), D(VXm - 30.f, Y, Gz + 22.f), 3.f, HGalv);
            FChuckSwingGrip Sg; Sg.Grip = CityWorld(D(VXm, Y, Gz)); Sg.Along = FVector(0, 1, 0); AddChuckSwingGrip(Sg); ++SwingArms;
        }
    };
    {
        // a low first arm over the deck's end (jumped up to), five at 140 cm, one gap of 200 (a real swing back, then forward),
        // two more, the last over the far deck's end (step down)
        const float Arms[] = {-1560.f, -1420.f, -1280.f, -1140.f, -940.f, -800.f, -660.f, -520.f};
        Catenary(-1640.f, -420.f, Arms, VZ + 108.f);
    }
    // the finale's break: two panels that crumble as one, a relay hut fallen across beside the gap after them (a wall run),
    // a piece of deck on a pier, two arms to swing from down onto the deck beyond
    Panel(15525.f, 15775.f, 2900.f, 3300.f, VZ, VZ, true, 1, (3300.f - 2900.f) / 225.f + 1.f);
    Panel(15525.f, 15775.f, 3300.f, 3700.f, VZ, VZ, true, 1, (3700.f - 2900.f) / 225.f + 1.f);
    {
        const FColor Hut = DK(DRender, .55f, .52f, .47f), HutRoof = DK(DMetal, .3f, .31f, .32f);
        DBlock(Props, D(15330.f, 3540.f, VZ - 180.f), D(15520.f, 4070.f, VZ + 300.f), Hut);
        DBlock(Walls, D(15320.f, 3530.f, VZ + 300.f), D(15530.f, 4080.f, VZ + 318.f), HutRoof);
        DBlock(Walls, D(15521.f, 3880.f, VZ + 60.f), D(15523.f, 3990.f, VZ + 250.f), DK(DPaint, .3f, .33f, .3f));   // its door
        for (const float Y : {3640.f, 4000.f}) Walls.Box(D(15522.f, Y, VZ + 220.f), FVector(1.f, 30.f, 22.f), 0.f, Frame);
    }
    DBlock(Ground, D(15420.f, 3920.f, VZ - 20.f), D(15820.f, 4170.f, VZ), Ballast);
    DSlabB(Ground, D(15440.f, 3925.f, VZ - 150.f), D(15800.f, 4165.f, VZ - 20.f), HConc);
    Ragged(3920.f, -1.f, 15420.f, 15820.f, VZ, false); Ragged(4170.f, 1.f, 15420.f, 15820.f, VZ, false);
    Pier(15620.f, 4045.f, 150.f, 100.f, VZ - 150.f);
    {
        const float Arms[] = {4170.f, 4310.f, 4450.f};
        Catenary(4060.f, 4560.f, Arms, VZ + 108.f);
    }
    // the train: three cars stopped over the first break, the middle one riding up on its broken ends
    struct FCarT { float Y0, Y1, Roof; bool bCabS, bCabN; };
    const FCarT Cars3[] = {{-10510.f, -9000.f, 750.f, true, false}, {-8930.f, -7450.f, 790.f, false, false}, {-7380.f, -5900.f, 740.f, false, true}};
    for (int32 Ci = 0; Ci < 3; ++Ci)
    {
        const FCarT& C = Cars3[Ci];
        constexpr float CX0 = 15500.f, CX1 = 15800.f;
        const float Floor = C.Roof - 400.f;
        DBlock(Props, D(CX0, C.Y0, Floor), D(CX1, C.Y1, C.Roof), Silver);
        DBlock(Walls, D(CX0 + 20.f, C.Y0 + 40.f, C.Roof), D(CX1 - 20.f, C.Y1 - 40.f, C.Roof + 6.f), DK(DMetal, .48f, .5f, .52f));   // the roof's sheet
        for (const float Sx : {-1.f, 1.f})
        {
            const float X = Sx < 0 ? CX0 - 3.f : CX1 + 3.f;
            DBlock(Walls, D(X - 1.f, C.Y0 + 10.f, Floor + 70.f), D(X + 1.f, C.Y1 - 10.f, Floor + 100.f), Stripe);
            const int32 Bays = FMath::FloorToInt((C.Y1 - C.Y0 - 200.f) / 190.f);
            DWindows(Walls, D(X, Sx < 0 ? C.Y1 - 100.f : C.Y0 + 100.f, 0.f), D(X, Sx < 0 ? C.Y0 + 100.f : C.Y1 - 100.f, 0.f), Floor + 150.f, Floor + 290.f, FVector(Sx, 0, 0), Bays, 1, Frame);
            for (const float Y : {C.Y0 + 380.f, C.Y1 - 380.f}) DBlock(Walls, D(X - 1.5f, Y - 60.f, Floor + 20.f), D(X + 1.5f, Y + 60.f, Floor + 330.f), DK(DMetal, .5f, .52f, .55f));   // doors
        }
        for (const float Y : {C.Y0 + 260.f, C.Y1 - 260.f}) DBlock(Walls, D(CX0 + 40.f, Y - 120.f, Floor - 90.f), D(CX1 - 40.f, Y + 120.f, Floor), Rubber);   // bogies
        DBlock(Walls, D(CX0 + 30.f, (C.Y0 + C.Y1) * .5f - 160.f, C.Roof), D(CX0 + 80.f, (C.Y0 + C.Y1) * .5f + 160.f, C.Roof + 24.f), DK(DMetal, .4f, .42f, .44f));   // a vent along the roof's west side
        if (C.bCabS || C.bCabN)
        {
            const float Y = C.bCabS ? C.Y0 - 2.f : C.Y1 + 2.f, Sy = C.bCabS ? -1.f : 1.f;
            DBlock(Walls, D(CX0 + 30.f, Y - 1.f, Floor + 160.f), D(CX1 - 30.f, Y + 1.f, Floor + 300.f), CabGlass);
            for (const float X : {CX0 + 50.f, CX1 - 50.f}) DBlock(Walls, D(X - 14.f, Y + Sy * 1.f, Floor + 70.f), D(X + 14.f, Y + Sy * 2.f, Floor + 90.f), DK(DGlow, .9f, .85f, .7f));
        }
        // (2026-12-19) its underframe's skirt down the corridor's side: the wall the chained run starts on is there at his height
        // (the middle car rides up on the break's ends, its body's side from 390)
        // (unbroken across the coupling over the break's lip, where he takes off)
        DBlock(Props, D(CX1 - 12.f, Ci == 1 ? Cars3[0].Y1 : C.Y0 + 30.f, VZ + 20.f), D(CX1, Ci == 0 ? C.Y1 : C.Y1 - 30.f, Floor + 2.f), DK(DMetal, .22f, .23f, .24f));
        if (Ci == 1) DBlock(Props, D(CX1 - 12.f, -8950.f, VZ - 260.f), D(CX1, -7960.f, VZ + 20.f), DK(DMetal, .2f, .21f, .22f));   // (over the break: its equipment hanging lower)
        if (Ci < 2)   // the gangway's bellows to the next (its top a step down from the roofs)
        {
            const FCarT& Nx = Cars3[Ci + 1];
            DBlock(Props, D(15540.f, C.Y1, Floor + 40.f), D(15760.f, Nx.Y0, FMath::Min(C.Roof, Nx.Roof) - 90.f), Rubber);
        }
    }
    // (2026-12-19: no ladder up the stopped train; its roofs are no longer the way) the second train, derailed against the
    // viaduct's east side: 1.5 m from the first, the corridor the chained wall run crosses the first break in; its two cars
    // parted where a kick across too soon would come
    {
        const FColor Silver2 = DK(DMetal, .56f, .58f, .61f), Stripe2 = DK(DPaint, .45f, .06f, .05f);
        for (const FVector2D& C : {FVector2D(-10250.f, CorridorGapY0), FVector2D(CorridorGapY1, -6500.f)})
        {
            constexpr float CX0 = 15950.f, CX1 = 16250.f, Floor = 290.f, Roof = 690.f;
            DBlock(Props, D(CX0, C.X, Floor), D(CX1, C.Y, Roof), Silver2);
            DBlock(Props, D(CX0, C.X + 30.f, VZ - 260.f), D(CX0 + 12.f, C.Y - 30.f, Floor + 2.f), DK(DMetal, .2f, .21f, .22f));   // (its underframe's skirt, hanging off the edge)
            DBlock(Walls, D(CX0 + 20.f, C.X + 40.f, Roof), D(CX1 - 20.f, C.Y - 40.f, Roof + 6.f), DK(DMetal, .46f, .48f, .5f));
            DBlock(Walls, D(CX0 - 4.f, C.X + 10.f, Floor + 70.f), D(CX0 - 2.f, C.Y - 10.f, Floor + 100.f), Stripe2);
            const int32 Bays = FMath::FloorToInt((C.Y - C.X - 200.f) / 190.f);
            DWindows(Walls, D(CX0 - 3.f, C.Y - 100.f, 0.f), D(CX0 - 3.f, C.X + 100.f, 0.f), Floor + 150.f, Floor + 290.f, FVector(-1, 0, 0), Bays, 1, Frame);
            for (const float Y : {C.X + 260.f, C.Y - 260.f}) DBlock(Walls, D(CX0 + 40.f, Y - 120.f, Floor - 110.f), D(CX1 - 40.f, Y + 120.f, Floor), Rubber);   // bogies, off the rails
            for (const float Y : {C.X, C.Y}) Walls.Box(D(16100.f, Y, Floor + 200.f), FVector(110.f, 6.f, 170.f), 0.f, Rubber);   // the torn bellows
        }
    }
    // what he gets down by off the last car's nose: a signal cabinet, a cable drum on its side
    DBlock(Props, D(15530.f, -5880.f, VZ), D(15770.f, -5560.f, 550.f), HGrate);
    {
        const FVector2D Prof[] = {{0.f, 120.f}, {120.f, 120.f}, {120.f, 0.f}, {0.f, 0.f}};
        Props.Lathe(D(15650.f, -5520.f, 300.f), Prof, 14, Sleeper, 1.f);   // (a squat drum: its lid the step)
    }
    DBlock(Props, D(15560.f, -5600.f, VZ), D(15740.f, -5440.f, 420.f), Sleeper);   // (its collision, a flat top)
    // the signal gantry at the viaduct's end: two posts, a grated walk across over the tracks and on out over the fallen tower,
    // signals hanging off it, a ladder up from the ballast
    constexpr float GY = 6600.f, GZ = 850.f;
    for (const float X : {VX0 + 30.f, VX1 - 30.f}) DBlock(Props, D(X - 16.f, GY - 16.f, VZ), D(X + 16.f, GY + 16.f, GZ - 8.f), HGalv);
    DSlabB(Props, D(VX0 - 50.f, GY - 40.f, GZ - 8.f), D(16100.f, GY + 40.f, GZ), HGrate);
    for (const float H : {50.f, 100.f}) DBar(Props, D(VX0 - 40.f, GY + 38.f, GZ + H), D(16090.f, GY + 38.f, GZ + H), 4.f, HGalv);
    for (const float X : {VX0 - 40.f, 15990.f, 16090.f}) DBar(Props, D(X, GY + 38.f, GZ), D(X, GY + 38.f, GZ + 100.f), 4.f, HGalv);
    for (const float X : {15560.f, 15740.f})
    {
        DBlock(Walls, D(X - 18.f, GY - 50.f, GZ - 170.f), D(X + 18.f, GY - 42.f, GZ - 30.f), Rubber);
        for (const float Z : {-60.f, -100.f, -140.f}) Walls.Box(D(X, GY - 52.f, GZ + Z), FVector(8.f, 2.f, 8.f), 0.f, Z < -120.f ? SignalLamp : Rubber);
    }
    AddLadder(Walls, D(15800.f, GY - 60.5f, VZ), FVector(0, -1, 0), GZ, D(15800.f, GY - 40.f, GZ));

    // ---- the fallen tower: on its side along X, its roof against the viaduct's end, its foot at the stump in D6's row; its
    // top the windows of what was its south face (sloping down to its foot), snapped across in the middle
    constexpr float TX0 = 16000.f, TX1 = 19900.f, TY0 = 6000.f, TY1 = 7400.f, TZ0 = 800.f, TZ1 = 640.f, CrX0 = 17700.f, CrX1 = 17880.f, Sag = 20.f, Depth = 1400.f;
    auto Tz = [&](float X) { return FMath::Lerp(TZ0, TZ1, (X - TX0) / (TX1 - TX0)) - (X > CrX1 - 1.f ? Sag : 0.f); };
    for (const FVector2D& Pc : {FVector2D(TX0, CrX0), FVector2D(CrX1, TX1)})
    {
        const float Za = Tz(Pc.X), Zb = Tz(Pc.Y), Floors = FMath::RoundToFloat((Pc.Y - Pc.X) / 380.f), Cols = FMath::RoundToFloat((TY1 - TY0) / 280.f);
        const FVector Up = FVector(Za - Zb, 0, Pc.Y - Pc.X).GetSafeNormal();
        WinQuad(Ground, D(Pc.X, TY0, Za), D(Pc.X, TY1, Za), D(Pc.Y, TY1, Zb), D(Pc.Y, TY0, Zb), Up, Cols, Floors);   // (UV: columns across, floors along)
        // its sides (what were its east and west faces) down into the Astral, and the stone at its corners
        for (const float Y : {TY0, TY1})
        {
            const FVector Out(0, Y < 6500.f ? -1.f : 1.f, 0);
            const float Yo = Y + Out.Y * 2.f;
            WinQuad(Walls, D(Pc.X, Yo, Za - Depth), D(Pc.Y, Yo, Zb - Depth), D(Pc.Y, Yo, Zb - 40.f), D(Pc.X, Yo, Za - 40.f), Out, Floors, FMath::RoundToFloat(Depth / 280.f));
            Walls.Face(D(Pc.X, Yo + Out.Y, Za - 40.f), D(Pc.Y, Yo + Out.Y, Zb - 40.f), D(Pc.Y, Yo + Out.Y, Zb + 2.f), D(Pc.X, Yo + Out.Y, Za + 2.f), Out, TowerStone);
        }
        Walls.Face(D(Pc.X, TY0, Za - Depth), D(Pc.Y, TY0, Zb - Depth), D(Pc.Y, TY1, Zb - Depth), D(Pc.X, TY1, Za - Depth), -FVector::UpVector, TowerStone);
        // (its frames and spandrels are the window surface's own: nothing laid on it, nothing to fight it for depth)
    }
    // the roof end against the viaduct: its slab and parapet (the roof was its west face's top), a water tank fallen off it
    DBlock(Props, D(TX0 - 60.f, TY0, TZ0 - Depth), D(TX0, TY1, TZ0 + 4.f), TowerStone);
    DBlock(Walls, D(TX0 - 110.f, TY0 - 20.f, TZ0 - Depth + 200.f), D(TX0 - 60.f, TY1 + 20.f, TZ0 - Depth + 320.f), TowerStone);
    {
        const FVector2D Tank[] = {{0.f, 380.f}, {170.f, 380.f}, {170.f, 0.f}, {0.f, 0.f}};
        Walls.Lathe(D(TX0 - 400.f, 7650.f, TZ0 - 900.f), Tank, 12, DK(DCard, .3f, .22f, .15f));
    }
    // the break: both ends ragged, a floor slab or two hanging out, rebar
    Ragged(CrX0, 1.f, TY0, TY1, Tz(CrX0), true); Ragged(CrX1, -1.f, TY0, TY1, Tz(CrX1), true);
    for (const float X : {CrX0, CrX1}) for (float Z = 0.f; Z < Depth - 200.f; Z += 380.f) { const float Sg = X < 17800.f ? 1.f : -1.f; DBlock(Walls, D(X + Sg * (X < 17800.f ? 0.f : -30.f), TY0 + 30.f, Tz(X) - Z - 40.f), D(X + Sg * 30.f, TY1 - 30.f, Tz(X) - Z - 20.f), HConcDark); }
    // the stump in D6's row it broke from: its ground floor's slab, the shell round it broken off in steps
    constexpr float SX0 = TX1, SX1 = 21300.f, SY0 = 5900.f, SY1 = 7420.f, SZ = 600.f;
    DBlock(Walls, D(SX0, SY0, -2600.f), D(SX1, SY1, SZ - 40.f), DayDark); DBlock(Solid, D(SX0, SY0, -2600.f), D(SX1, SY1, SZ - 40.f), DayDark);
    DSlabB(Ground, D(SX0 - 10.f, SY0 + 120.f, SZ - 40.f), D(SX1 - 120.f, SY1, SZ), HConc);
    for (int32 K = 0; K < 9; ++K)   // the south shell, broken off in steps
    {
        const float X = SX0 + K * (SX1 - SX0) / 9.f, H = 220.f + 380.f * FMath::Abs(FMath::Sin(K * 1.7f + .3f));
        DBlock(Props, D(X, SY0, SZ - 40.f), D(X + (SX1 - SX0) / 9.f - 10.f, SY0 + 110.f, SZ + H), TowerStone);
    }
    DBlock(Props, D(SX1 - 110.f, SY0, SZ - 40.f), D(SX1, SY1 - 120.f, SZ + 650.f), TowerStone);
    for (float X = SX0 + 300.f; X < SX1 - 200.f; X += 380.f) DBeam(Walls, D(X, SY1 - 10.f, SZ - 20.f), D(X + R.FRandRange(-30.f, 30.f), SY1 + 60.f, SZ - R.FRandRange(20.f, 90.f)), 2.4f, HRebar);
    // its rubble down to the street: slabs fallen in a heap over a crushed car, each a step down, to a piece of the sidewalk
    struct FRubble { float X0, X1, Y0, Y1, Top, Yaw; };
    const FRubble Heap[] = {{20350.f, 21150.f, 7420.f, 7880.f, 470.f, 4.f}, {20450.f, 21100.f, 7880.f, 8240.f, 340.f, -5.f}, {20400.f, 21220.f, 8240.f, 8560.f, 210.f, 3.f}, {20320.f, 21260.f, 8560.f, 8760.f, 100.f, -2.f}};
    for (const FRubble& Hp : Heap)
    {
        const FVector C = D((Hp.X0 + Hp.X1) * .5f, (Hp.Y0 + Hp.Y1) * .5f, Hp.Top - 22.f);
        Props.Box(C, FVector((Hp.X1 - Hp.X0) * .5f, (Hp.Y1 - Hp.Y0) * .5f, 22.f), Hp.Yaw, HConc);
        Walls.Box(C - FVector(0, 0, 60.f), FVector((Hp.X1 - Hp.X0) * .45f, (Hp.Y1 - Hp.Y0) * .4f, 40.f), Hp.Yaw + 9.f, HConcDark);
        for (int32 K = 0; K < 5; ++K) Walls.Box(D(R.FRandRange(Hp.X0, Hp.X1), R.FRandRange(Hp.Y0, Hp.Y1), Hp.Top - R.FRandRange(-6.f, 14.f)), FVector(R.FRandRange(10.f, 24.f), R.FRandRange(8.f, 20.f), R.FRandRange(6.f, 14.f)), R.FRandRange(0.f, 90.f), HConcDark);
    }
    {
        FMapSurf Crushed; FMapSurf One; ACityTraffic::Shape(One, static_cast<ACityTraffic::EType>(0), 2, true, true);
        const FTransform X(FRotator(-6.f, 75.f, 8.f), D(20780.f, 8030.f, -60.f), FVector(1.f, 1.f, .55f));
        for (int32 I = 0; I < One.V.Num(); ++I) Crushed.Vert(X.TransformPosition(One.V[I]), X.TransformVectorNoScale(One.N[I]).GetSafeNormal(), One.UV[I], One.C[I]);
        Crushed.T = One.T;
        Emit(TEXT("CityDayCrushedCar"), Crushed, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityCar.M_CityCar")), false, true);
    }
    DBlock(Ground, D(19900.f, D6RoadY0 - D6Walk, -300.f), D(D6X0, D6RoadY0 - CurbW, CurbH), DaySlab);   // the sidewalk's broken-off end
    DBlock(Ground, D(19900.f, D6RoadY0 - CurbW, -300.f), D(D6X0, D6RoadY0, CurbH), DayCurb);
    Ragged(19900.f, -1.f, D6RoadY0 - D6Walk, D6RoadY0, CurbH, true);
    CigPockets.Add(D(15880.f, -7600.f, VZ));   // (2026-12-19: past the corridor's chained run; the roof is no longer the way)

    // ---- two Astral blocks adrift beside the way (hazards, like the overpass')
    for (const FVector4f& Bk : {FVector4f(14300.f, -9700.f, 980.f, 120.f), FVector4f(17300.f, 4200.f, 760.f, 150.f)})
    {
        const FVector C = D(Bk.X, Bk.Y, Bk.Z), H(Bk.W, Bk.W, Bk.W * .8f);
        Astral.Box(C, H, 17.f, DayAstral); CityAddFloatingAstral(C, H, 17.f);
        const FQuat Q(FRotator(0.f, 17.f, 0.f));
        for (const float Sz : {1.f, -1.f})
        {
            const FVector Ring[] = {C + Q.RotateVector(FVector(-H.X - 4.f, -H.Y - 4.f, Sz * H.Z)), C + Q.RotateVector(FVector(H.X + 4.f, -H.Y - 4.f, Sz * H.Z)), C + Q.RotateVector(FVector(H.X + 4.f, H.Y + 4.f, Sz * H.Z)), C + Q.RotateVector(FVector(-H.X - 4.f, H.Y + 4.f, Sz * H.Z))};
            OilVeil(Ring, Sz * 80.f, true, Bk.X * .01f + Sz);
        }
    }

    // ---- the way (the trial's): from the stub down the dropped span, along the gantry, onto the train, over its roofs, down
    // to the ballast, across a hanging rail, up the signal gantry, onto the fallen tower, over its break, down its rubble
    {
        TArray<FEscapeStep>& W = HighRoutes.AddDefaulted_GetRef();
        // (2026-12-19) over the crumbling lane at a run (the short panel jumped), along the noise wall over the hole (a wall
        // run), down the hanging piece, the corridor's break on two kicks, the catenary's arms (a wide gap pumped), the finale
        W = {Go(9000.f, -11500.f, OvZ), Go(9700.f, -11150.f, S1Z(9700.f)), Go(10400.f, -11150.f, S1Z(10400.f)), Leap(10985.f, -11150.f, 11230.f, -11150.f, S1Z(11230.f)),
             Go(11700.f, TrY, S1Z(11700.f)), Go(12150.f, TrY, S1Z(12150.f)), Go(12500.f, TrY, TrZ(12500.f)), Go(13700.f, TrY, TrZ(13700.f)), Go(14950.f, TrY, TrZ(14950.f)),
             Go(15150.f, -11240.f, S3Z), Leap(15285.f, -11240.f, 15650.f, -11240.f, S3Z, 2, 1e6f), Go(15878.f, -11080.f, S3Z), Go(15878.f, -10200.f, VZ), Go(15830.f, -9500.f, VZ),
             Leap(15830.f, -8960.f, 15840.f, -7500.f, VZ, 7, ChainKickAlong), Go(15865.f, -5300.f, VZ), Go(15600.f, -3500.f, VZ), Go(15650.f, -1700.f, VZ),
             Leap(15650.f, -1575.f, 15650.f, -380.f, VZ, 8), Go(15650.f, 1400.f, VZ), Go(15650.f, 2700.f, VZ),
             Leap(15560.f, 3690.f, 15580.f, 4010.f, VZ, 2, 1e6f), Leap(15650.f, 4150.f, 15650.f, 4620.f, VZ, 8), Go(15720.f, 4800.f, VZ), Go(15740.f, 6360.f, VZ),
             Climb(15800.f, GY - 60.5f, VZ, FVector(0, -1, 0), GZ), Go(15800.f, GY, GZ), Go(16060.f, GY, GZ), Go(16400.f, 6700.f, Tz(16400.f)),
             Go(17500.f, 6700.f, Tz(17500.f)), Leap(17684.f, 6700.f, 18060.f, 6700.f, Tz(18060.f), 4), Go(19600.f, 6700.f, Tz(19600.f)), Go(20400.f, 6900.f, SZ),
             Go(20750.f, 7300.f, SZ), Go(20750.f, 7680.f, 470.f), Go(20780.f, 8060.f, 340.f), Go(20800.f, 8400.f, 210.f), Go(20800.f, 8660.f, 100.f), Go(21000.f, 8830.f, CurbH),
             Go(21900.f, D6RoadY0 - D6Walk * .5f, CurbH)};
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_INTERCHANGE cars=%d route=%d crumbles=%d arms=%d"), 3, HighRoutes.Last().Num(), Crumbles.Num(), SwingArms);
}
