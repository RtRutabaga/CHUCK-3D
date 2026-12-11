#include "CitySetting.h"
#include "ChuckCharacter.h"
#include "FeyMesh.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "Components/AudioComponent.h"

// The day city (Claude, 2026-12-10; docs/regions/CITY.md "Day city layout", building order 1: the climb out, the daylight and
// D1; 2026-12-11 building order 2: D2 the arch street and D3 the fountain plaza). Downtown, 2.4 km west of the night city in the same frame (City::DayAt), after References/City/day-avenue.png: a broad
// granite avenue between pale granite towers with lit office windows, entrances up steps under metal canopies, autumn maples
// in iron railings, black lamp posts with lanterns, granite planters, a stone skybridge across its east end. Its ends and D2's
// first stretch north break off into the Astral (the 2D game's rule), until the next places are built.
//
// Everything here is day-local (DayLocal: X east along D1, Y north, Z up from the road) turned into the city's local frame.
using namespace City;

namespace
{
    // M_CityStreet's surfaces (CitySetting.cpp's: vertex alpha the kind, RGB the tint).
    enum EDayKind : uint8 { DAsphalt, DSlab, DBrick, DStone, DMetal, DWindow, DGlow, DPaint, DCard, DRender };
    FColor DK(EDayKind Kind, float R, float G, float B)
    {
        return FColor(uint8(FMath::Clamp(R, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(G, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(B, 0.f, 1.f) * 255.f + .5f), uint8(12 + 25 * Kind));
    }
    const FColor DayAsphalt = DK(DAsphalt, .2f, .2f, .21f), DaySlab = DK(DSlab, .95f, .94f, .92f), DayCurb = DK(DStone, .78f, .77f, .75f);
    const FColor DayGranite = DK(DStone, .92f, .9f, .86f), DayDark = DK(DStone, .34f, .33f, .32f), DayIron = DK(DPaint, .02f, .022f, .025f);   // (2026-12-11: painted black; the metal kind's rust read as orange blotches by day)
    const FColor DayBrass = DK(DMetal, .62f, .5f, .28f), DayLine = DK(DPaint, .82f, .82f, .8f), DayLantern = DK(DGlow, 1.f, .78f, .5f);
    const FColor DayBark = DK(DCard, .07f, .055f, .045f), DayEarth = DK(DCard, .05f, .04f, .03f), DayAstral = DK(DGlow, .2f, .5f, .8f);
    const FColor DayCanopy = DK(DMetal, .16f, .17f, .18f), DayDownlight = DK(DGlow, 1.f, .86f, .65f);
    const FColor DayBanner = DK(DPaint, .05f, .09f, .28f), DayStar = DK(DPaint, .93f, .93f, .9f), DayShopGlow = DK(DGlow, .24f, .17f, .095f);
    const FColor DayMaroon = DK(DPaint, .34f, .05f, .07f), DaySetts = DK(DBrick, .5f, .48f, .46f);

    void DBlock(FMapSurf& S, const FVector& A, const FVector& B, const FColor& Col) { S.Box((A + B) * .5f, (B - A).GetAbs() * .5f, 0.f, Col); }
    void DCan(FMapSurf& S, const FVector& Foot, float R, float H, int32 Segs, const FColor& Col)
    {
        const FVector2D Prof[] = {{0.f, H}, {R, H}, {R, 0.f}};
        S.Lathe(Foot, Prof, Segs, Col);
    }
    void DBar(FMapSurf& S, const FVector& A, const FVector& B, float W, const FColor& Col)
    {
        const FVector D = B - A; const float L = static_cast<float>(D.Size());
        if (L < .5f) return;
        const FVector C = (A + B) * .5f;
        const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
        if (FMath::Abs(D.Z) > L * .7f) { S.Box(C, FVector(W * .5f, W * .5f, L * .5f + W * .5f), 0.f, Col); return; }   // (an upright)
        if (FMath::Abs(D.Z) < 1.f) { S.Box(C, FVector(L * .5f + W * .5f, W * .5f, W * .5f), Yaw, Col); return; }       // (a level bar)
        // a sloped bar: as a run of short level pieces
        const int32 N = FMath::Max(2, FMath::CeilToInt(L / W));
        for (int32 I = 0; I < N; ++I)
        {
            const FVector P = A + D * ((I + .5f) / N);
            S.Box(P, FVector(L / N * .5f + W * .3f, W * .5f, W * .5f), Yaw, Col);
        }
    }
    // (2026-12-11, D2) A wall Len long along Al, Th thick out along Ou, H high, pierced by round-headed arches (Ops: each
    // opening's middle along it and half width), springing at Spring: piers as boxes, over each opening strips of spandrel
    // to the top with the curved soffit under them. Into Sol too (collision) when given.
    void DArchWall(FMapSurf& S, FMapSurf* Sol, const FVector& O, const FVector& Al, const FVector& Ou, float Len, float Th, float H, TArrayView<const FVector2D> Ops, float Spring, const FColor& Col, int32 Strips = 14)
    {
        auto P = [&](float U, float V, float Z) { return O + Al * U + Ou * V + FVector(0, 0, Z); };
        const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Al.Y, Al.X));
        auto Slab = [&](float U0, float U1, float Z0, float Z1)
        {
            if (U1 - U0 < 1.f || Z1 - Z0 < 1.f) return;
            const FVector C = P((U0 + U1) * .5f, Th * .5f, (Z0 + Z1) * .5f), Hf((U1 - U0) * .5f, Th * .5f, (Z1 - Z0) * .5f);
            S.Box(C, Hf, Yaw, Col); if (Sol) Sol->Box(C, Hf, Yaw, Col);
        };
        auto Both = [&](const FVector& A, const FVector& B, const FVector& Cc, const FVector& Dd, const FVector& Nn) { S.Face(A, B, Cc, Dd, Nn, Col); if (Sol) Sol->Face(A, B, Cc, Dd, Nn, Col); };
        float U = 0.f;
        for (const FVector2D& Op : Ops)
        {
            const float C = Op.X, Wd = Op.Y;
            Slab(U, C - Wd, 0.f, H);
            for (int32 K = 0; K < Strips; ++K)
            {
                const float Ua = C - Wd + 2.f * Wd * K / Strips, Ub = C - Wd + 2.f * Wd * (K + 1) / Strips;
                const float Za = Spring + FMath::Sqrt(FMath::Max(0.f, Wd * Wd - (Ua - C) * (Ua - C))), Zb = Spring + FMath::Sqrt(FMath::Max(0.f, Wd * Wd - (Ub - C) * (Ub - C)));
                Both(P(Ua, Th, Za), P(Ub, Th, Zb), P(Ub, Th, H), P(Ua, Th, H), Ou);
                Both(P(Ua, 0.f, Za), P(Ub, 0.f, Zb), P(Ub, 0.f, H), P(Ua, 0.f, H), -Ou);
                const float Um = (Ua + Ub) * .5f, Zm = (Za + Zb) * .5f;
                Both(P(Ua, 0.f, Za), P(Ub, 0.f, Zb), P(Ub, Th, Zb), P(Ua, Th, Za), (Al * (C - Um) + FVector(0, 0, Spring - Zm)).GetSafeNormal());
            }
            Both(P(C - Wd, 0.f, H), P(C + Wd, 0.f, H), P(C + Wd, Th, H), P(C - Wd, Th, H), FVector::UpVector);
            U = C + Wd;
        }
        Slab(U, Len, 0.f, H);
    }
    // A star of Pts points flat on a banner (its plane across Ax and up), facing Nn.
    void DStar(FMapSurf& S, const FVector& C, const FVector& Ax, const FVector& Nn, float R, int32 Pts, const FColor& Col)
    {
        const int32 Ci = S.Vert(C, Nn, FVector2D(.5f, .5f), Col);
        TArray<int32> Rim;
        for (int32 K = 0; K < Pts * 2; ++K)
        {
            const float A = PI * K / Pts + PI * .5f, Rr = K % 2 ? R * .3f : (K % 4 ? R * .62f : R);
            Rim.Add(S.Vert(C + Ax * (FMath::Cos(A) * Rr) + FVector(0, 0, FMath::Sin(A) * Rr), Nn, FVector2D(.5f, .5f), Col));
        }
        for (int32 K = 0; K < Rim.Num(); ++K) S.TriFacing(Ci, Rim[K], Rim[(K + 1) % Rim.Num()], Nn);
    }
    // A leaf card for M_CityLeaf (its colour the card's seed; alpha 255 autumn maple, 60 evergreen).
    void DLeaf(FMapSurf& Leaves, const FVector& C, const FVector& Nn, float Hs, const FColor& Seed)
    {
        const FVector U = FVector::CrossProduct(Nn, FMath::Abs(Nn.Z) > .9f ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal(), V = FVector::CrossProduct(Nn, U);
        const int32 I0 = Leaves.Vert(C - U * Hs - V * Hs, Nn, FVector2D(0, 0), Seed), I1 = Leaves.Vert(C + U * Hs - V * Hs, Nn, FVector2D(1, 0), Seed);
        const int32 I2 = Leaves.Vert(C + U * Hs + V * Hs, Nn, FVector2D(1, 1), Seed), I3 = Leaves.Vert(C - U * Hs + V * Hs, Nn, FVector2D(0, 1), Seed);
        Leaves.Quad(I0, I1, I2, I3);
    }
}

bool InCityDay(const FVector& World)
{
    const FVector L = CityLocal(World) - DayAt;
    return L.X > DayX0 && L.X < DayX1 && L.Y > DayY0 && L.Y < DayY1 && L.Z > -6000.f && L.Z < 400000.f;
}

void ACitySetting::BuildDay(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Leaves, FMapSurf& Astral, FMapSurf& Water, FMapSurf& Falls)
{
    FRandomStream R(1210);
    auto D = [](float X, float Y, float Z) { return DayLocal(X, Y, Z); };
    const int32 Lots0 = Lots, Facades0 = Facades.Num(), Lamps0 = Lamps.Num();

    // ---- the towers: the avenue's two rows (40-90 m) and the taller rows behind them (55-115 m); (2026-12-11) north of the
    // avenue the blocks stand round D3's plaza instead, fronting it, with the lane east to D4 between two of them; the civic
    // building on D2's east (its own lot, below)
    struct FRow { float X0, Y0, X1, Y1; int32 Front, RowsMin, RowsMax; float WMin, WMax; bool bShops, bAlongY; };
    const FRow Rows[] = {
        {DRowX0, -DInnerY, DRowX1, -DWalkOut, 2, 9, 20, 1800.f, 3200.f, true, false},
        {DRowX0, DWalkOut, -DWalkOut, DInnerY, 3, 9, 20, 1800.f, 3200.f, true, false},
        {DCivicX1, DWalkOut, DRowX1, DInnerY, 3, 9, 20, 1800.f, 3200.f, true, false},
        {DRowX0, DayY0, DRowX1, -DInnerY, 3, 13, 28, 2400.f, 4200.f, false, false},
        {DRowX0, DInnerY, -DPlazaHalf, DayY1, 0, 7, 16, 2400.f, 4000.f, false, true},
        {DPlazaHalf, DInnerY, DRowX1, DLaneY0, 1, 7, 16, 2400.f, 3600.f, false, true},
        {DPlazaHalf, DLaneY1, DRowX1, DayY1, 1, 7, 16, 2400.f, 3600.f, false, true},
        {-DPlazaHalf, DPlazaY1, DPlazaHalf, DayY1, 3, 6, 12, 2400.f, 3400.f, false, false},
    };
    for (const FRow& Rw : Rows)
    {
        const float S0 = Rw.bAlongY ? Rw.Y0 : Rw.X0, S1 = Rw.bAlongY ? Rw.Y1 : Rw.X1;
        float A = S0;
        while (S1 - A > 1.f)
        {
            float Wd = R.FRandRange(Rw.WMin, Rw.WMax);
            if (S1 - (A + Wd) < Rw.WMin) Wd = S1 - A;
            FCityLot L;
            if (Rw.bAlongY) { L.Min = FVector2D(DayAt.X + Rw.X0, DayAt.Y + A); L.Max = FVector2D(DayAt.X + Rw.X1, DayAt.Y + A + Wd); }
            else { L.Min = FVector2D(DayAt.X + A, DayAt.Y + Rw.Y0); L.Max = FVector2D(DayAt.X + A + Wd, DayAt.Y + Rw.Y1); }
            L.Front = Rw.Front; L.Style = 3; L.bInner = false; L.bFireEscape = false; L.bLadder = false; L.bShops = Rw.bShops;
            L.Rows = R.RandRange(Rw.RowsMin, Rw.RowsMax); L.Floor = R.FRandRange(370.f, 410.f);
            L.H = 480.f + L.Rows * L.Floor + 110.f;
            BuildLot(Walls, Solid, L, R);
            A += Wd;
        }
    }
    {   // the civic building: low and broad, fronting D2 behind its terrace and colonnade
        FCityLot L;
        L.Min = FVector2D(DayAt.X + DCivicX0, DayAt.Y + DWalkOut); L.Max = FVector2D(DayAt.X + DCivicX1, DayAt.Y + DInnerY);
        L.Front = 1; L.Style = 3; L.bInner = false; L.bFireEscape = false; L.bLadder = false; L.bShops = false;
        L.Rows = 5; L.Floor = 440.f; L.H = 480.f + L.Rows * L.Floor + 110.f;
        BuildLot(Walls, Solid, L, R);
    }
    DayLots = Lots - Lots0;
    // Foundations under the rows where the ground has broken away beside them (the ends, D2's broken stretch): dark rock
    for (const FBox& F : {FBox(FVector(DRowX0, -DInnerY, -2600.f), FVector(D1X0, -DWalkOut, 0.f)), FBox(FVector(DRowX0, DWalkOut, -2600.f), FVector(D1X0, DInnerY, 0.f)),
                          FBox(FVector(D1X1, -DInnerY, -2600.f), FVector(DRowX1, -DWalkOut, 0.f)), FBox(FVector(D1X1, DWalkOut, -2600.f), FVector(DRowX1, DInnerY, 0.f)),
                          FBox(FVector(DLaneEndX, DLaneY0 - 1000.f, -2600.f), FVector(DRowX1, DLaneY0, 0.f)), FBox(FVector(DLaneEndX, DLaneY1, -2600.f), FVector(DRowX1, DLaneY1 + 1000.f, 0.f))})
    {
        DBlock(Walls, D(F.Min.X, F.Min.Y, F.Min.Z), D(F.Max.X, F.Max.Y, F.Max.Z), DayDark);
        DBlock(Solid, D(F.Min.X, F.Min.Y, F.Min.Z), D(F.Max.X, F.Max.Y, F.Max.Z), DayDark);
    }

    // ---- the ground: D1's road, curbs and wide sidewalks; D2's mouth north off it
    DBlock(Ground, D(D1X0, -DRoadHalf, -300.f), D(D1X1, DRoadHalf, 0.f), DayAsphalt);
    DBlock(Ground, D(-DRoadHalf, DRoadHalf - 10.f, -300.f), D(DRoadHalf, DWalkOut, 0.f), DayAsphalt);
    // (2026-12-11) D2: setts from the avenue's edge to the arch, rising under it in a gentle ramp to the plaza's paving
    DBlock(Ground, D(-DRoadHalf, DWalkOut, -300.f), D(DRoadHalf, DArchY1 - 400.f, 0.f), DaySetts);
    Ground.Face(D(-DRoadHalf, DArchY1 - 400.f, 0.f), D(DRoadHalf, DArchY1 - 400.f, 0.f), D(DRoadHalf, DArchY1, CurbH), D(-DRoadHalf, DArchY1, CurbH), FVector(0.f, -CurbH / 400.f, 1.f).GetSafeNormal(), DaySetts);
    DBlock(Ground, D(-DPlazaHalf, DArchY1, -300.f), D(DPlazaHalf, DPlazaY1, CurbH), DaySlab);                 // the plaza
    DBlock(Ground, D(DPlazaHalf, DLaneY0, -300.f), D(DLaneEndX, DLaneY1, CurbH), DaySlab);                   // the lane east
    DBlock(Ground, D(DWalkOut, DWalkOut, -300.f), D(DCivicX0, DInnerY, CurbH), DaySlab);                     // round the terrace
    for (const float Sd : {-1.f, 1.f})   // between the avenue's rows and the arch, out to the plaza's buildings
    {
        DBlock(Ground, D(Sd > 0 ? DRoadHalf : -DRoadHalf - CurbW, DInnerY, -300.f), D(Sd > 0 ? DRoadHalf + CurbW : -DRoadHalf, DArchY1, CurbH), DayCurb);
        DBlock(Ground, D(Sd > 0 ? DRoadHalf + CurbW : -DPlazaHalf, DInnerY, -300.f), D(Sd > 0 ? DPlazaHalf : -DRoadHalf - CurbW, DArchY1, CurbH), DaySlab);
    }
    for (const float Sd : {-1.f, 1.f})
    {
        // (the north side parts round D2's mouth)
        const TArray<FVector2D> Spans = Sd < 0 ? TArray<FVector2D>{{D1X0, D1X1}} : TArray<FVector2D>{{D1X0, -DRoadHalf - CurbW}, {DRoadHalf + CurbW, D1X1}};
        for (const FVector2D& Sp : Spans)
        {
            DBlock(Ground, D(Sp.X, Sd * DRoadHalf, -300.f), D(Sp.Y, Sd * (DRoadHalf + CurbW), CurbH), DayCurb);
            DBlock(Ground, D(Sp.X, Sd * (DRoadHalf + CurbW), -300.f), D(Sp.Y, Sd * DWalkOut, CurbH), DaySlab);
        }
        // D2's sidewalks and curbs, to the avenue's rows' end (then wider paving, above)
        DBlock(Ground, D(Sd * DRoadHalf, DRoadHalf + CurbW, -300.f), D(Sd * (DRoadHalf + CurbW), DInnerY, CurbH), DayCurb);
        DBlock(Ground, D(Sd * (DRoadHalf + CurbW), DWalkOut, -300.f), D(Sd * DWalkOut, DInnerY, CurbH), DaySlab);
    }
    // the markings: dashed lane lines, a double centre line, a zebra crossing over D1 at D2's mouth
    for (float X = D1X0 + 200.f; X < D1X1 - 200.f; X += 900.f)
    {
        if (FMath::Abs(X) < 1700.f) continue;
        for (const float Y : {-450.f, 450.f}) DBlock(Ground, D(X, Y - 6.f, 0.f), D(X + 450.f, Y + 6.f, .5f), DayLine);
    }
    for (const FVector2D& Sp : {FVector2D(D1X0, -1500.f), FVector2D(1500.f, D1X1)})
        for (const float Y : {-14.f, 14.f}) DBlock(Ground, D(Sp.X, Y - 5.f, 0.f), D(Sp.Y, Y + 5.f, .5f), DayLine);
    for (float Y = -DRoadHalf + 60.f; Y < DRoadHalf - 60.f; Y += 100.f) DBlock(Ground, D(1050.f, Y, 0.f), D(1450.f, Y + 50.f, .5f), DayLine);

    // ---- the Astral where the streets run out: D1's two ends (past the skybridge in the east) and the lane east of the plaza
    struct FBreak { float X0, Y0, X1, Y1; int32 Dir; float Edge; };   // Dir: 0 -X, 1 +X, 2 +Y
    for (const FBreak& B : {FBreak{DRowX0, -DWalkOut, D1X0, DWalkOut, 0, D1X0}, FBreak{D1X1, -DWalkOut, DRowX1, DWalkOut, 1, D1X1}, FBreak{DLaneEndX, DLaneY0, DRowX1, DLaneY1, 1, DLaneEndX}})
        for (float X = B.X0 + 150.f; X < B.X1; X += 300.f)
            for (float Y = B.Y0 + 150.f; Y < B.Y1; Y += 300.f)
            {
                const float Dist = B.Dir == 0 ? B.Edge - X : B.Dir == 1 ? X - B.Edge : Y - B.Edge;
                const int32 Row = FMath::Max(0, FMath::FloorToInt(Dist / 300.f));
                const float Top = R.FRandRange(-80.f, 40.f) - Row * 130.f;
                Astral.Box(D(X + R.FRandRange(-30.f, 30.f), Y + R.FRandRange(-30.f, 30.f), Top - 600.f), FVector(150.f, 150.f, 600.f), R.FRandRange(-8.f, 8.f), DayAstral);
            }

    // ---- lamp posts (a black post, a lantern on top) and maples, alternating down both curbs
    int32 Posts = 0, DayTrees = 0, Planters = 0, Doors = 0, Banners = 0;
    // A lamp post at Foot; with Arm (the way out from it, level) a blue banner with a white star hung off two arms under the
    // lantern, facing along the street (D2's, References/City/day-arch-street.png)
    auto Post = [&](const FVector& Foot, const FVector& Arm)
    {
        const FVector2D Base[] = {{0.f, 95.f}, {9.f, 95.f}, {12.f, 60.f}, {17.f, 22.f}, {20.f, 0.f}};
        Props.Lathe(Foot, Base, 10, DayIron);
        DBar(Props, Foot, Foot + FVector(0, 0, 470.f), 11.f, DayIron);
        const FVector2D Lamp[] = {{0.f, 84.f}, {6.f, 80.f}, {22.f, 62.f}, {19.f, 58.f}, {15.f, 20.f}, {18.f, 14.f}, {10.f, 0.f}};
        Props.Lathe(Foot + FVector(0, 0, 470.f), Lamp, 8, DayIron);
        DCan(Props, Foot + FVector(0, 0, 492.f), 13.5f, 36.f, 8, DayLantern);
        AddLamp(Foot + FVector(0, 0, 510.f), 170.f, 1500.f, false);
        if (!Arm.IsNearlyZero())
        {
            const FVector Nn = FVector::CrossProduct(Arm, FVector::UpVector).GetSafeNormal();
            DBar(Props, Foot + FVector(0, 0, 425.f), Foot + Arm * 88.f + FVector(0, 0, 425.f), 4.f, DayIron);
            DBar(Props, Foot + FVector(0, 0, 250.f), Foot + Arm * 88.f + FVector(0, 0, 250.f), 3.f, DayIron);
            const FVector Bc = Foot + Arm * 52.f + FVector(0, 0, 337.f);
            Props.Box(Bc, FVector(34.f, 1.2f, 82.f), FMath::RadiansToDegrees(FMath::Atan2(Arm.Y, Arm.X)), DayBanner);
            for (const float Sg : {-1.f, 1.f}) DStar(Props, Bc + Nn * (Sg * 1.6f) + FVector(0, 0, 10.f), Arm, Nn * Sg, 21.f, 8, DayStar);
            ++Banners;
        }
        ++Posts;
    };
    // A maple: Kind 0 in a grated pit with a low iron railing; Kind 1 in a round raised granite planter ringed with shrubs
    auto Tree = [&](const FVector& Pit, int32 Kind)
    {
        FRandomStream T(static_cast<int32>(Pit.X * 3.f + Pit.Y * 7.f));
        float Rise = 0.f;
        if (Kind == 0)
        {
            DBlock(Props, Pit + FVector(-75.f, -75.f, -1.f), Pit + FVector(75.f, 75.f, .6f), DayIron);
            DCan(Props, Pit + FVector(0, 0, .2f), 24.f, 1.6f, 12, DayEarth);
            for (const float Sx : {-1.f, 1.f})
            {
                DBar(Props, Pit + FVector(Sx * 78.f, -78.f, 44.f), Pit + FVector(Sx * 78.f, 78.f, 44.f), 3.f, DayIron);
                DBar(Props, Pit + FVector(-78.f, Sx * 78.f, 44.f), Pit + FVector(78.f, Sx * 78.f, 44.f), 3.f, DayIron);
                for (const float Sy : {-1.f, 1.f}) DBar(Props, Pit + FVector(Sx * 78.f, Sy * 78.f, 0.f), Pit + FVector(Sx * 78.f, Sy * 78.f, 48.f), 4.f, DayIron);
                for (float K = -52.f; K <= 52.f; K += 26.f) { DBar(Props, Pit + FVector(Sx * 78.f, K, 0.f), Pit + FVector(Sx * 78.f, K, 44.f), 2.f, DayIron); DBar(Props, Pit + FVector(K, Sx * 78.f, 0.f), Pit + FVector(K, Sx * 78.f, 44.f), 2.f, DayIron); }
            }
            Solid.Box(Pit + FVector(0, 0, 24.f), FVector(80.f, 80.f, 24.f), 0.f, DayIron);
        }
        else
        {
            const FVector2D Pl[] = {{150.f, 58.f}, {165.f, 58.f}, {172.f, 52.f}, {172.f, 8.f}, {180.f, 0.f}};
            Props.Lathe(Pit, Pl, 28, DayGranite);
            DCan(Props, Pit + FVector(0, 0, 1.f), 150.f, 54.f, 28, DayEarth);
            Rise = 55.f;
            for (int32 K = 0; K < 60; ++K)
            {
                const float A = T.FRand() * 2.f * PI, Rd = T.FRandRange(95.f, 140.f);
                const FVector Lc = Pit + FVector(FMath::Cos(A) * Rd, FMath::Sin(A) * Rd, 62.f + T.FRandRange(4.f, 34.f));
                DLeaf(Leaves, Lc, FVector(FMath::Cos(A) * .6f + T.FRandRange(-.4f, .4f), FMath::Sin(A) * .6f + T.FRandRange(-.4f, .4f), T.FRandRange(.3f, 1.f)).GetSafeNormal(), T.FRandRange(20.f, 27.f),
                      FColor(uint8(T.RandRange(0, 255)), uint8(T.RandRange(0, 255)), 200, 60));
            }
        }
        const FVector Root = Pit + FVector(0, 0, Rise);
        // the trunk and its leaders, and the crown: maple-leaf cards, reds, ambers and yellows (M_CityLeaf)
        const float TrunkH = T.FRandRange(260.f, 320.f);
        const FVector Fork = Root + FVector(T.FRandRange(-12.f, 12.f), T.FRandRange(-12.f, 12.f), TrunkH);
        const FVector2D Trunk[] = {{9.f, TrunkH}, {11.f, TrunkH * .6f}, {13.f, 30.f}, {17.f, 0.f}};
        Props.Lathe(Root, Trunk, 10, DayBark);
        Solid.Box(Root + FVector(0, 0, 150.f), FVector(12.f, 12.f, 150.f), 0.f, DayBark);
        TArray<FVector> Tips;
        for (int32 K = 0; K < 4; ++K)
        {
            const float A = 2.f * PI * (K + T.FRand() * .5f) / 4.f;
            const FVector Mid = Fork + FVector(FMath::Cos(A) * 60.f, FMath::Sin(A) * 60.f, T.FRandRange(120.f, 170.f));
            const FVector Tip = Mid + FVector(FMath::Cos(A) * 70.f, FMath::Sin(A) * 70.f, T.FRandRange(140.f, 210.f));
            DBar(Props, Fork, Mid, 9.f, DayBark); DBar(Props, Mid, Tip, 5.f, DayBark);
            Tips.Add(Tip); Tips.Add(Mid);
        }
        const FVector Crown = Fork + FVector(0, 0, 270.f);
        for (const FVector& Tp : Tips)
            for (int32 K = 0; K < 64; ++K)   // (2026-12-11: 46 read thin by day)
            {
                FVector C = Tp + FVector(T.FRandRange(-1.f, 1.f), T.FRandRange(-1.f, 1.f), T.FRandRange(-.7f, .9f)) * 105.f;
                FVector Rel = C - Crown; Rel.Z *= 1.25f;
                if (Rel.Size() > 260.f) C = Crown + (C - Crown).GetSafeNormal() * 240.f;
                if (C.Z < Root.Z + 380.f) C.Z = Root.Z + 380.f + T.FRand() * 40.f;
                DLeaf(Leaves, C, FVector(T.FRandRange(-1.f, 1.f), T.FRandRange(-1.f, 1.f), T.FRandRange(-.2f, 1.f)).GetSafeNormal(), T.FRandRange(40.f, 58.f),
                      FColor(uint8(T.RandRange(0, 255)), uint8(T.RandRange(0, 255)), uint8(FMath::Clamp((C.Z - Root.Z - 380.f) / 2.5f, 0.f, 255.f)), 255));
            }
        for (int32 K = 0; K < 14; ++K)   // fallen leaves on the wet slabs round it
        {
            const float A = T.FRand() * 2.f * PI;
            const FVector C = Pit + FVector(T.FRandRange(-260.f, 260.f), T.FRandRange(-200.f, 200.f), 1.6f + K * .05f);
            if (Kind == 0 ? FMath::Abs(C.X - Pit.X) < 82.f && FMath::Abs(C.Y - Pit.Y) < 82.f : FVector::Dist2D(C, Pit) < 186.f) continue;
            const float Hs = T.FRandRange(14.f, 22.f);
            const FVector U(FMath::Cos(A), FMath::Sin(A), 0), V(-FMath::Sin(A), FMath::Cos(A), 0);
            const FColor Seed(uint8(T.RandRange(0, 255)), uint8(T.RandRange(0, 255)), 0, 255);
            const int32 I0 = Leaves.Vert(C - U * Hs - V * Hs, FVector::UpVector, FVector2D(0, 0), Seed), I1 = Leaves.Vert(C + U * Hs - V * Hs, FVector::UpVector, FVector2D(1, 0), Seed);
            const int32 I2 = Leaves.Vert(C + U * Hs + V * Hs, FVector::UpVector, FVector2D(1, 1), Seed), I3 = Leaves.Vert(C - U * Hs + V * Hs, FVector::UpVector, FVector2D(0, 1), Seed);
            Leaves.Quad(I0, I1, I2, I3);
        }
        ++DayTrees;
    };
    // A bench (iron legs, wooden slats and back), its seat facing Yaw + 90
    auto Bench = [&](const FVector& C, float Yaw)
    {
        const FQuat Q(FRotator(0.f, Yaw, 0.f)); auto L = [&](float X, float Y, float Z) { return C + Q.RotateVector(FVector(X, Y, Z)); };
        const FColor Wood = DK(DCard, .32f, .2f, .12f);
        for (const float A : {-80.f, 80.f}) Props.Box(L(A, 0.f, 22.f), FVector(3.f, 22.f, 22.f), Yaw, DayIron);
        for (int32 K = 0; K < 4; ++K) Props.Box(L(0.f, -18.f + K * 11.f, 44.f), FVector(95.f, 4.f, 2.f), Yaw, Wood);
        for (int32 K = 0; K < 3; ++K) Props.Box(L(0.f, -24.f, 60.f + K * 12.f), FVector(95.f, 2.f, 4.f), Yaw, Wood);
        Solid.Box(L(0.f, 0.f, 23.f), FVector(95.f, 22.f, 23.f), Yaw, DayIron);
    };
    // A granite planter of evergreen shrubs (axis-aligned), centred on C on the ground or a terrace
    auto Planter = [&](const FVector& C, const FVector& Al, const FVector& Ou, float HalfL, float HalfW)
    {
        DBlock(Props, C - Al * HalfL - Ou * HalfW, C + Al * HalfL + Ou * HalfW + FVector(0, 0, 66.f), DayGranite);
        DBlock(Props, C - Al * (HalfL - 6.f) - Ou * (HalfW - 6.f) + FVector(0, 0, 60.f), C + Al * (HalfL - 6.f) + Ou * (HalfW - 6.f) + FVector(0, 0, 63.f), DayEarth);
        FRandomStream P(static_cast<int32>(C.X * 3.f + C.Y));
        const int32 N = FMath::RoundToInt(70.f * HalfL / 90.f);
        for (int32 K = 0; K < N; ++K)
        {
            const float Ax = P.FRandRange(-1.f, 1.f), Ay = P.FRandRange(-1.f, 1.f);
            const FVector Lc = C + Al * (Ax * (HalfL - 10.f)) + Ou * (Ay * (HalfW - 8.f)) + FVector(0, 0, 64.f + (1.f - .5f * (Ax * Ax + Ay * Ay)) * P.FRandRange(18.f, 42.f));
            DLeaf(Leaves, Lc, FVector(P.FRandRange(-.6f, .6f), P.FRandRange(-.6f, .6f), P.FRandRange(.3f, 1.f)).GetSafeNormal(), P.FRandRange(20.f, 27.f),
                  FColor(uint8(P.RandRange(0, 255)), uint8(P.RandRange(0, 255)), 200, 60));
        }
        ++Planters;
    };
    auto Clear = [&](float X, float Sd) { return !(Sd > 0 && FMath::Abs(X) < DWalkOut + 250.f) && FMath::Abs(X - D1BridgeX) > 450.f && FMath::Abs(X - DayManhole.X) > 300.f; };
    for (const float Sd : {-1.f, 1.f})
        for (float X = D1X0 + 700.f + (Sd > 0 ? 1300.f : 0.f); X < D1X1 - 500.f; X += 2600.f)
        {
            if (!Clear(X, Sd)) continue;
            Post(D(X, Sd * (DRoadHalf + CurbW + 80.f), CurbH), FVector::ZeroVector);
            const float Tx = X + 1300.f;   // the maple half way to the next post
            if (!Clear(Tx, Sd) || Tx > D1X1 - 500.f) continue;
            Tree(D(Tx, Sd * (DRoadHalf + CurbW + 110.f), CurbH), 0);
        }

    // ---- at the towers' feet: grand doors up granite steps under a canopy with its downlights; granite planters of shrubs
    for (int32 I = Facades0; I < Facades.Num(); ++I)
    {
        const FFacade& Fa = Facades[I];
        const FVector FaceMid = Fa.P(Fa.W * .5f, 0.f, 0.f) - DayAt;
        if (FMath::Abs(FaceMid.Y) > DWalkOut + 10.f || FaceMid.X < D1X0 + 200.f || FaceMid.X > D1X1 - 200.f) continue;   // (D1's faces only)
        if (Fa.Foot == 2 && Fa.W > 1600.f)
        {
            const float U = Fa.W * .5f;
            // three steps out from the door, 15 cm each, the top a landing; brass handrails each side
            for (int32 St = 0; St < 3; ++St)
            {
                const float Out = 150.f - St * 45.f;
                DBlock(Props, Fa.P(U - 320.f, 0.f, 0.f) + FVector(0, 0, CurbH), Fa.P(U + 320.f, Out, 0.f) + FVector(0, 0, CurbH + 15.f * (St + 1)), DayGranite);
            }
            for (const float Sd : {-1.f, 1.f})
            {
                const FVector A = Fa.P(U + Sd * 300.f, 150.f, 0.f) + FVector(0, 0, CurbH), B = Fa.P(U + Sd * 300.f, 20.f, 0.f) + FVector(0, 0, CurbH + 45.f);
                DBar(Props, A, A + FVector(0, 0, 90.f), 4.f, DayBrass); DBar(Props, B, B + FVector(0, 0, 90.f), 4.f, DayBrass);
                DBar(Props, A + FVector(0, 0, 90.f), B + FVector(0, 0, 90.f), 4.f, DayBrass);
            }
            // the canopy: a dark metal slab out over the steps on two rods to the wall, three downlights under it
            DBlock(Props, Fa.P(U - 420.f, 0.f, 520.f), Fa.P(U + 420.f, 240.f, 545.f), DayCanopy);
            for (const float Sd : {-1.f, 1.f}) DBar(Props, Fa.P(U + Sd * 380.f, 230.f, 545.f), Fa.P(U + Sd * 380.f, 0.f, 760.f), 3.f, DayCanopy);
            for (const float K : {-250.f, 0.f, 250.f}) DCan(Props, Fa.P(U + K, 140.f, 517.f), 9.f, 3.f, 8, DayDownlight);
            AddLamp(Fa.P(U, 160.f, 470.f), 60.f, 700.f, false);
            ++Doors;
        }
        // planters against the face either side of the middle (granite boxes of evergreen shrubs)
        for (const float Uf : {.18f, .82f})
        {
            if (Fa.W < 1400.f) continue;
            const FVector C = Fa.P(Fa.W * Uf, 50.f, 0.f) + FVector(0, 0, CurbH);
            if (FMath::Abs(C.X - DayAt.X - DayManhole.X) < 250.f && C.Y - DayAt.Y < 0.f) continue;
            DBlock(Props, C - Fa.Along * 90.f - Fa.Out * 38.f, C + Fa.Along * 90.f + Fa.Out * 38.f + FVector(0, 0, 66.f), DayGranite);
            DBlock(Props, C - Fa.Along * 84.f - Fa.Out * 32.f + FVector(0, 0, 60.f), C + Fa.Along * 84.f + Fa.Out * 32.f + FVector(0, 0, 63.f), DayEarth);
            Solid.Box(C + FVector(0, 0, 33.f), FVector(FMath::Abs(Fa.Along.X) * 90.f + FMath::Abs(Fa.Out.X) * 38.f, FMath::Abs(Fa.Along.Y) * 90.f + FMath::Abs(Fa.Out.Y) * 38.f, 33.f), 0.f, DayGranite);
            FRandomStream P(static_cast<int32>(C.X * 3.f + C.Y));
            for (int32 K = 0; K < 70; ++K)
            {
                const float Ax = P.FRandRange(-1.f, 1.f), Ay = P.FRandRange(-1.f, 1.f);
                const FVector Lc = C + Fa.Along * (Ax * 80.f) + Fa.Out * (Ay * 30.f) + FVector(0, 0, 64.f + (1.f - .5f * (Ax * Ax + Ay * Ay)) * P.FRandRange(18.f, 42.f));
                DLeaf(Leaves, Lc, FVector(Ax * .6f + P.FRandRange(-.5f, .5f), Ay * .6f + P.FRandRange(-.5f, .5f), P.FRandRange(.3f, 1.f)).GetSafeNormal(), P.FRandRange(20.f, 27.f),
                      FColor(uint8(P.RandRange(0, 255)), uint8(P.RandRange(0, 255)), 200, 60));
            }
            ++Planters;
        }
    }

    // ---- the skybridge across D1's east end: a stone deck between the towers, a moulded fascia, a balustrade each side
    {
        const float X0 = D1BridgeX - 420.f, X1 = D1BridgeX + 420.f, Z0 = 1040.f, Z1 = 1220.f;
        DBlock(Walls, D(X0, -DWalkOut, Z0), D(X1, DWalkOut, Z1), DayGranite);
        DBlock(Solid, D(X0, -DWalkOut, Z0), D(X1, DWalkOut, Z1), DayGranite);
        for (const float Sx : {-1.f, 1.f})
        {
            const float Xf = Sx < 0 ? X0 : X1;
            DBlock(Walls, D(Xf - 12.f, -DWalkOut, Z0 + 40.f), D(Xf + 12.f, DWalkOut, Z0 + 70.f), DayCurb);    // a band
            DBlock(Walls, D(Xf - 18.f, -DWalkOut, Z1 - 20.f), D(Xf + 18.f, DWalkOut, Z1), DayCurb);           // the cornice
            const float Xr = Xf - Sx * 25.f;
            DBlock(Walls, D(Xr - 12.f, -DWalkOut, Z1 + 95.f), D(Xr + 12.f, DWalkOut, Z1 + 110.f), DayGranite); // the rail
            DBlock(Solid, D(Xr - 12.f, -DWalkOut, Z1), D(Xr + 12.f, DWalkOut, Z1 + 110.f), DayGranite);
            for (float Y = -DWalkOut + 30.f; Y < DWalkOut - 20.f; Y += 34.f)                                   // balusters
            {
                const FVector2D Bal[] = {{0.f, 95.f}, {6.f, 95.f}, {4.f, 80.f}, {7.f, 45.f}, {4.f, 12.f}, {6.f, 0.f}};
                Walls.Lathe(D(Xr, Y, Z1), Bal, 6, DayGranite);
            }
        }
        // its soffit's coffers and two lanterns under it
        for (float Y = -DWalkOut + 200.f; Y < DWalkOut - 100.f; Y += 400.f) DBlock(Walls, D(X0 + 60.f, Y, Z0 - 12.f), D(X1 - 60.f, Y + 40.f, Z0), DayCurb);
        for (const float Y : {-700.f, 700.f}) { DCan(Props, D(D1BridgeX, Y, Z0 - 60.f), 14.f, 40.f, 8, DayLantern); DBar(Props, D(D1BridgeX, Y, Z0 - 20.f), D(D1BridgeX, Y, Z0), 3.f, DayIron); AddLamp(FVector(DayAt.X + D1BridgeX, DayAt.Y + Y, Z0 - 90.f), 90.f, 1200.f, false); }
    }

    // ---- the manhole he climbs out of: its open hole, the lid slid aside on the slabs
    {
        const FVector M = D(DayManhole.X, DayManhole.Y, CurbH);
        DCan(Props, M + FVector(0, 0, .2f), 36.f, .5f, 20, DayIron);
        DCan(Props, M + FVector(0, 0, .5f), 32.f, .3f, 20, DK(DAsphalt, .01f, .01f, .01f));
        DCan(Props, M + FVector(64.f, 52.f, 0.f), 34.f, 2.5f, 20, DayIron);
        for (int32 I = -2; I <= 2; ++I) DBlock(Props, M + FVector(64.f + I * 12.f - 1.5f, 24.f, 2.5f), M + FVector(64.f + I * 12.f + 1.5f, 80.f, 3.2f), DK(DMetal, .1f, .09f, .08f));
    }
    // a few benches along the south sidewalk's curb, between the trees
    for (const float X : {-8800.f, -2300.f, 4200.f}) Bench(D(X, -(DRoadHalf + CurbW + 120.f), CurbH), 0.f);

    // ---- D2, the arch street (References/City/day-arch-street.png; 2026-12-11, building order 2): north off D1 to the plaza.
    // Setts between its sidewalks, lamp posts with blue banners and a white star, maples; on its east the civic building's
    // raised terrace with a broad stair and a colonnade; on its west shopfronts under a long maroon awning with wall lamps;
    // the double arch carrying a balustraded bridge at its north end; benches by the terrace.
    int32 Arcades = 0;
    {
        for (const float Sd : {-1.f, 1.f})
        {
            for (const float Y : {2700.f, 4700.f, 6700.f}) Post(D(Sd * (DRoadHalf + CurbW + 80.f), Y, CurbH), FVector(-Sd, 0, 0));
            for (const float Y : Sd < 0 ? TArray<float>{3700.f, 5700.f} : TArray<float>{3300.f, 6200.f}) Tree(D(Sd * (DRoadHalf + CurbW + 110.f), Y, CurbH), 0);
        }
        // the civic building's terrace: a granite podium from the sidewalk to its colonnade, cut by the stair
        for (const FBox& B : {FBox(FVector(DWalkOut, DTerraceY0, 0.f), FVector(DCivicX0, 4000.f, DTerraceZ)), FBox(FVector(DWalkOut, 5200.f, 0.f), FVector(DCivicX0, DTerraceY1, DTerraceZ)),
                              FBox(FVector(2400.f, 4000.f, 0.f), FVector(DCivicX0, 5200.f, DTerraceZ))})
            DBlock(Props, D(B.Min.X, B.Min.Y, B.Min.Z), D(B.Max.X, B.Max.Y, B.Max.Z), DayGranite);
        for (const FVector2D& Sp : {FVector2D(DTerraceY0, 4000.f), FVector2D(5200.f, DTerraceY1)})   // its coping
            DBlock(Walls, D(DWalkOut - 8.f, Sp.X, DTerraceZ - 14.f), D(DWalkOut + 30.f, Sp.Y, DTerraceZ + 2.f), DayCurb);
        for (const float Y : {DTerraceY0, DTerraceY1}) DBlock(Walls, D(DWalkOut - 8.f, Y - 8.f, DTerraceZ - 14.f), D(DCivicX0, Y + 8.f, DTerraceZ + 2.f), DayCurb);
        // the stair: ten 15 cm steps up east (drawn), a hidden ramp under them (he cannot step 15 cm)
        for (int32 I = 0; I < 10; ++I) DBlock(Walls, D(DWalkOut + I * 80.f, 4000.f, 0.f), D(2400.f, 5200.f, CurbH + (I + 1) * 15.f), DayGranite);
        Solid.Face(D(DWalkOut - 2.f, 4000.f, CurbH), D(DWalkOut - 2.f, 5200.f, CurbH), D(2400.f, 5200.f, DTerraceZ), D(2400.f, 4000.f, DTerraceZ),
                   FVector(-(DTerraceZ - CurbH) / 800.f, 0.f, 1.f).GetSafeNormal(), DayGranite);
        for (const float Y : {4030.f, 5170.f})
        {
            DBar(Props, D(DWalkOut + 10.f, Y, CurbH), D(DWalkOut + 10.f, Y, CurbH + 90.f), 4.f, DayBrass);
            DBar(Props, D(2400.f, Y, DTerraceZ), D(2400.f, Y, DTerraceZ + 90.f), 4.f, DayBrass);
            DBar(Props, D(DWalkOut + 10.f, Y, CurbH + 90.f), D(2400.f, Y, DTerraceZ + 90.f), 4.f, DayBrass);
        }
        // planters of shrubs along the terrace's edge
        for (const float Y : {2750.f, 3550.f, 5650.f, 6450.f}) Planter(D(DWalkOut + 70.f, Y, DTerraceZ), FVector(0, 1, 0), FVector(1, 0, 0), 330.f, 50.f);
        // the colonnade: square granite pillars with bases and capitals under an entablature, lanterns on every other one
        for (int32 I = 0; I < 9; ++I)
        {
            const float Y = DTerraceY0 + 250.f + I * (DTerraceY1 - DTerraceY0 - 500.f) / 8.f;
            const FVector Base = D(3330.f, Y, DTerraceZ);
            Props.Box(Base + FVector(0, 0, 9.f), FVector(62.f, 62.f, 9.f), 0.f, DayCurb);
            Props.Box(Base + FVector(0, 0, (1560.f - DTerraceZ) * .5f), FVector(45.f, 45.f, (1560.f - DTerraceZ) * .5f), 0.f, DayGranite);
            Props.Box(D(3330.f, Y, 1546.f), FVector(60.f, 60.f, 14.f), 0.f, DayCurb);
            if (I % 2 == 1) { DCan(Props, Base + FVector(-58.f, 0, 300.f), 10.f, 34.f, 8, DayLantern); DBar(Props, Base + FVector(-46.f, 0, 334.f), Base + FVector(-58.f, 0, 334.f), 3.f, DayIron); }
            if (I == 2 || I == 6) AddLamp(Base + FVector(-90.f, 0, 320.f), 45.f, 700.f, false);
        }
        DBlock(Props, D(3240.f, DTerraceY0 + 150.f, 1560.f), D(DCivicX0, DTerraceY1 - 150.f, 1760.f), DayGranite);
        DBlock(Walls, D(3220.f, DTerraceY0 + 130.f, 1760.f), D(DCivicX0, DTerraceY1 - 130.f, 1795.f), DayCurb);
        for (const float Y : {3100.f, 6100.f}) Bench(D(DWalkOut - 60.f, Y, CurbH), 90.f);
        // the west side: shopfronts on the corner tower's flank (warm glass between iron mullions on a granite plinth), a long
        // maroon awning over them and gooseneck lamps above it
        for (float Y = 2000.f; Y < 7300.f; Y += 700.f)
        {
            DBlock(Walls, D(-DWalkOut, Y + 40.f, CurbH + 30.f), D(-DWalkOut + 4.f, Y + 660.f, CurbH + 330.f), DK(DGlow, .13f, .09f, .05f));
            DBlock(Walls, D(-DWalkOut, Y + 40.f, CurbH + 250.f), D(-DWalkOut + 7.f, Y + 660.f, CurbH + 256.f), DayIron);   // a transom
            DBlock(Walls, D(-DWalkOut, Y, 0.f), D(-DWalkOut + 7.f, Y + 40.f, 400.f), DayIron);
            DBlock(Walls, D(-DWalkOut, Y, 0.f), D(-DWalkOut + 10.f, Y + 700.f, CurbH + 30.f), DayGranite);
        }
        DBlock(Walls, D(-DWalkOut, 7300.f, 0.f), D(-DWalkOut + 7.f, 7340.f, 400.f), DayIron);
        {
            const FVector A = D(-DWalkOut, 2000.f, 430.f), B = D(-DWalkOut, 7340.f, 430.f), Cc = D(-DWalkOut + 230.f, 7340.f, 350.f), Dd = D(-DWalkOut + 230.f, 2000.f, 350.f);
            const FVector Nn = FVector(80.f / 230.f, 0.f, 1.f).GetSafeNormal();
            Props.Face(A, B, Cc, Dd, Nn, DayMaroon); Walls.Face(A + FVector(0, 0, -1.f), B + FVector(0, 0, -1.f), Cc + FVector(0, 0, -1.f), Dd + FVector(0, 0, -1.f), -Nn, DayMaroon);
            DBlock(Props, D(-DWalkOut + 226.f, 2000.f, 318.f), D(-DWalkOut + 232.f, 7340.f, 350.f), DayMaroon);
            for (const float Y : {2700.f, 4100.f, 5500.f, 6900.f})
            {
                DBar(Props, D(-DWalkOut, Y, 520.f), D(-DWalkOut + 46.f, Y, 520.f), 3.f, DayIron);
                const FVector2D Shade[] = {{0.f, 18.f}, {6.f, 17.f}, {20.f, 4.f}, {22.f, 0.f}};
                Props.Lathe(D(-DWalkOut + 52.f, Y, 498.f), Shade, 10, DayIron);
                DCan(Props, D(-DWalkOut + 52.f, Y, 494.f), 12.f, 4.f, 8, DayLantern);
                AddLamp(D(-DWalkOut + 60.f, Y, 470.f), 35.f, 600.f, false);
            }
        }
        // the double arch: two round arches over the street on a middle pier, wide abutments to the plaza's buildings, impost
        // bands, keystones, a cornice and a balustraded bridge on top; lanterns hung in the arches, banners on the pier
        const float ArchTop = 1500.f, Spring = 650.f, Th = DArchY1 - DArchY0;
        const FVector2D Ops[] = {{DPlazaHalf - 750.f, 650.f}, {DPlazaHalf + 750.f, 650.f}};
        DArchWall(Walls, &Solid, D(-DPlazaHalf, DArchY0, 0.f), FVector(1, 0, 0), FVector(0, 1, 0), 2.f * DPlazaHalf, Th, ArchTop, Ops, Spring, DayGranite);
        for (const FVector2D& Sp : {FVector2D(-DPlazaHalf, -1400.f), FVector2D(-100.f, 100.f), FVector2D(1400.f, DPlazaHalf)})
            DBlock(Walls, D(Sp.X, DArchY0 - 10.f, Spring - 20.f), D(Sp.Y, DArchY1 + 10.f, Spring + 15.f), DayCurb);
        for (const float X : {-750.f, 750.f})
        {
            DBlock(Walls, D(X - 45.f, DArchY0 - 14.f, Spring + 590.f), D(X + 45.f, DArchY1 + 14.f, Spring + 680.f), DayCurb);
            const FVector Hang = D(X, (DArchY0 + DArchY1) * .5f, 0.f);
            DBar(Props, Hang + FVector(0, 0, 1180.f), Hang + FVector(0, 0, Spring + 650.f), 2.f, DayIron);
            DCan(Props, Hang + FVector(0, 0, 1130.f), 16.f, 50.f, 8, DayLantern);
            AddLamp(Hang + FVector(0, 0, 1110.f), 110.f, 1400.f, false);
        }
        DBlock(Walls, D(-DPlazaHalf, DArchY0 - 20.f, ArchTop), D(DPlazaHalf, DArchY1 + 20.f, ArchTop + 50.f), DayCurb);
        DBlock(Solid, D(-DPlazaHalf, DArchY0 - 20.f, ArchTop), D(DPlazaHalf, DArchY1 + 20.f, ArchTop + 50.f), DayCurb);
        for (const float Yr : {DArchY0 - 4.f, DArchY1 + 4.f})
        {
            DBlock(Walls, D(-DPlazaHalf, Yr - 12.f, ArchTop + 145.f), D(DPlazaHalf, Yr + 12.f, ArchTop + 160.f), DayGranite);
            DBlock(Solid, D(-DPlazaHalf, Yr - 12.f, ArchTop + 50.f), D(DPlazaHalf, Yr + 12.f, ArchTop + 160.f), DayGranite);
            for (float X = -DPlazaHalf + 30.f; X < DPlazaHalf - 20.f; X += 40.f)
            {
                if (FMath::Abs(FMath::Fmod(X + DPlazaHalf, 1000.f)) < 40.f) { DBlock(Walls, D(X - 20.f, Yr - 16.f, ArchTop + 50.f), D(X + 20.f, Yr + 16.f, ArchTop + 165.f), DayGranite); continue; }
                const FVector2D Bal[] = {{0.f, 95.f}, {6.f, 95.f}, {4.f, 80.f}, {7.f, 45.f}, {4.f, 12.f}, {6.f, 0.f}};
                Walls.Lathe(D(X, Yr, ArchTop + 50.f), Bal, 6, DayGranite);
            }
        }
        for (const float Sg : {-1.f, 1.f})   // a banner on each face of the middle pier
        {
            const float Y = Sg < 0 ? DArchY0 - 4.f : DArchY1 + 4.f;
            Props.Box(D(0.f, Y, 430.f), FVector(62.f, 1.5f, 150.f), 0.f, DayBanner);
            DBar(Props, D(-70.f, Y, 585.f), D(70.f, Y, 585.f), 4.f, DayBrass);
            DStar(Props, D(0.f, Y + Sg * 2.f, 470.f), FVector(1, 0, 0), FVector(0, Sg, 0), 34.f, 8, DayStar);
            ++Banners;
        }
    }

    // ---- D3, the fountain plaza (References/City/day-fountain-plaza.png): round its three-tier fountain, dark granite rings in
    // the paving, lamp posts and benches facing it, maples in round raised planters, arcaded granite fronts with warm glass
    {
        const FVector F = D(DayFountain.X, DayFountain.Y, CurbH);
        for (const FVector2D& Rr : {FVector2D(1500.f, 1680.f), FVector2D(2400.f, 2520.f)})
        {
            const FVector2D Band[] = {{Rr.X, .6f}, {Rr.Y, .6f}};
            Ground.Lathe(F, Band, 64, DK(DSlab, .34f, .33f, .32f));
        }
        // the basin: a floor, its wall with a moulded lip, and a low sloped step round it
        const FVector2D Basin[] = {{0.f, 20.f}, {860.f, 20.f}, {860.f, 62.f}, {960.f, 62.f}, {975.f, 50.f}, {975.f, 18.f}, {1000.f, 12.f}, {1200.f, 0.f}};
        Props.Lathe(F, Basin, 48, DayGranite);
        // the pedestal and lower bowl, the upper column and bowl, the finial
        const FVector2D Lower[] = {{0.f, 168.f}, {420.f, 178.f}, {440.f, 186.f}, {450.f, 180.f}, {430.f, 160.f}, {300.f, 140.f}, {90.f, 120.f}, {70.f, 118.f}, {55.f, 100.f}, {65.f, 62.f}, {110.f, 38.f}, {125.f, 20.f}};
        const FVector2D Upper[] = {{0.f, 318.f}, {240.f, 326.f}, {252.f, 332.f}, {258.f, 327.f}, {240.f, 312.f}, {160.f, 298.f}, {45.f, 285.f}, {35.f, 270.f}, {30.f, 230.f}, {45.f, 200.f}, {55.f, 165.f}};
        const FVector2D Finial[] = {{0.f, 402.f}, {10.f, 396.f}, {18.f, 384.f}, {12.f, 370.f}, {16.f, 352.f}, {24.f, 336.f}, {22.f, 314.f}};
        Props.Lathe(F, Lower, 32, DayGranite); Props.Lathe(F, Upper, 28, DayGranite); Props.Lathe(F, Finial, 16, DayGranite);
        // the water: the basin and the two bowls; sheets falling from each bowl's lip; a jet from the finial
        for (const FVector2D& Wr : {FVector2D(862.f, 48.f), FVector2D(424.f, 175.f), FVector2D(245.f, 324.f)})
        {
            const FVector2D Disc[] = {{0.f, Wr.Y}, {Wr.X, Wr.Y}};
            Water.Lathe(F, Disc, 40, FColor::White);
        }
        // (the water over each lip falls in separate streams, not a whole curtain: a curtain of the jet material hid the bowls)
        struct FStreams { float R0, Z0, R1, Z1, Wd; int32 N; };
        for (const FStreams& Sm : {FStreams{452.f, 183.f, 486.f, 48.f, 8.f, 56}, FStreams{259.f, 331.f, 290.f, 176.f, 7.f, 36}})
            for (int32 K = 0; K < Sm.N; ++K)
            {
                const float A = 2.f * PI * (K + .5f * (K % 2)) / Sm.N;
                const FVector Rd(FMath::Cos(A), FMath::Sin(A), 0.f), Tg(-Rd.Y, Rd.X, 0.f);
                const float Wd = Sm.Wd * (K % 3 == 0 ? 1.4f : 1.f);
                const FVector Top = F + Rd * Sm.R0 + FVector(0, 0, Sm.Z0), Bot = F + Rd * Sm.R1 + FVector(0, 0, Sm.Z1);
                for (const float Sg : {-1.f, 1.f}) Falls.Face(Top - Tg * Wd * .5f, Top + Tg * Wd * .5f, Bot + Tg * Wd * .65f, Bot - Tg * Wd * .65f, Rd * Sg, FColor::White);
            }
        {
            const FVector2D Out[] = {{5.f, 402.f}, {9.f, 455.f}}, In[] = {{9.f, 455.f}, {5.f, 402.f}};
            Falls.Lathe(F, Out, 12, FColor::White); Falls.Lathe(F, In, 12, FColor::White);
        }
        FountainAt = F;
        // lamp posts on a ring and benches facing the fountain between them
        for (int32 K = 0; K < 8; ++K)
        {
            const float A = PI / 8.f + K * PI / 4.f;
            Post(F + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * 2050.f, FVector::ZeroVector);
        }
        for (int32 K = 0; K < 6; ++K)
        {
            const float A = K * PI / 3.f;
            Bench(F + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * 1850.f, FMath::RadiansToDegrees(A) + 90.f);
        }
        for (const FVector2D& Tp : {FVector2D(-3300.f, 9700.f), FVector2D(3300.f, 9700.f), FVector2D(-3300.f, 11400.f), FVector2D(3300.f, 13100.f), FVector2D(-3300.f, 13100.f), FVector2D(-1700.f, 13350.f), FVector2D(1700.f, 13350.f)})
            Tree(D(Tp.X, Tp.Y, CurbH), 1);
        // the lane east toward the scaffold quarter (D4), its lamp, until it breaks off into the Astral
        Post(D(5500.f, DLaneY0 + 250.f, CurbH), FVector::ZeroVector);
        // the arcaded fronts: every face round the plaza that looks into it gets a granite arcade over warm glass
        for (int32 I = Facades0; I < Facades.Num(); ++I)
        {
            const FFacade& Fa = Facades[I];
            const FVector Mid = Fa.P(Fa.W * .5f, 0.f, 0.f) - DayAt;
            if (FMath::Abs(Mid.X) > DPlazaHalf + 10.f || Mid.Y < DInnerY || Mid.Y > DPlazaY1 + 10.f) continue;
            if (FVector::DotProduct(FVector(DayFountain.X, DayFountain.Y, 0.f) - FVector(Mid.X, Mid.Y, 0.f), Fa.Out) <= 0.f) continue;
            constexpr float Bay = 560.f, Half = 190.f, ArSpring = 520.f;
            const int32 N = FMath::FloorToInt((Fa.W - 200.f) / Bay);
            if (N < 1) continue;
            const float M = (Fa.W - N * Bay) * .5f;
            TArray<FVector2D> AOps;
            for (int32 K = 0; K < N; ++K) AOps.Add(FVector2D(M + Bay * (K + .5f), Half));
            DArchWall(Walls, &Solid, Fa.P(0.f, 0.f, 0.f), Fa.Along, Fa.Out, Fa.W, 45.f, 900.f, AOps, ArSpring, DayGranite, 10);
            DBlock(Walls, Fa.P(0.f, 0.f, 900.f) - Fa.Out * 0.f, Fa.P(Fa.W, 60.f, 935.f), DayCurb);
            for (const FVector2D& Op : AOps)
            {
                Walls.Face(Fa.P(Op.X - Half, 8.f, CurbH), Fa.P(Op.X + Half, 8.f, CurbH), Fa.P(Op.X + Half, 8.f, ArSpring + Half), Fa.P(Op.X - Half, 8.f, ArSpring + Half), Fa.Out, DayShopGlow);
                DBar(Walls, Fa.P(Op.X, 12.f, CurbH), Fa.P(Op.X, 12.f, ArSpring + Half - 4.f), 5.f, DayIron);
                DBar(Walls, Fa.P(Op.X - Half, 12.f, 340.f), Fa.P(Op.X + Half, 12.f, 340.f), 5.f, DayIron);
            }
            ++Arcades;
        }
    }
    // the fountain's splash, looping, heard across the plaza
    if (USoundWave* Splash = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FeyFalls_00.SFX_FeyFalls_00")))
    {
        Splash->bLooping = true;
        auto* Att = NewObject<USoundAttenuation>(this);
        Att->Attenuation.bAttenuate = true; Att->Attenuation.bSpatialize = true;
        Att->Attenuation.AttenuationShape = EAttenuationShape::Sphere; Att->Attenuation.AttenuationShapeExtents = FVector(600.f, 0, 0);
        Att->Attenuation.FalloffDistance = 2600.f;
        UGameplayStatics::SpawnSoundAttached(Splash, RootComponent, NAME_None, FountainAt + FVector(0, 0, 150.f), EAttachLocation::KeepRelativeOffset, false, .3f, 1.15f, 0.f, Att);
    }
    else ++Missing;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAY_BUILT lots=%d posts=%d trees=%d doors=%d planters=%d lamps=%d banners=%d arcades=%d"), DayLots, Posts, DayTrees, Doors, Planters, Lamps.Num() - Lamps0, Banners, Arcades);
}

void ACitySetting::SetDay(bool bOn)
{
    bDay = bOn;
    // (2026-12-10) an overcast grey day: a soft cold-white light from high in the cloud, a bright sky light, pale grey fog,
    // the sky dome and the metropolis at their day; the night's values otherwise (BuildLight's)
    if (Moon)
    {
        Moon->SetIntensity(bOn ? 3.2f : .12f);
        Moon->SetLightColor(bOn ? FLinearColor(.92f, .94f, 1.f) : FLinearColor(.55f, .66f, 1.f));
        Moon->SetRelativeRotation(bOn ? FRotator(-64.f, 120.f, 0.f) : FRotator(-62.f, 35.f, 0.f));
    }
    if (Sky)
    {
        Sky->SetIntensity(bOn ? 2.4f : .7f);
        Sky->SetLightColor(bOn ? FLinearColor(.86f, .89f, .96f) : FLinearColor(.75f, .82f, 1.f));
        Sky->SetLowerHemisphereColor(bOn ? FLinearColor(.12f, .12f, .13f) : FLinearColor(.02f, .02f, .025f));
        Sky->RecaptureSky();
    }
    if (Fog)
    {
        Fog->SetFogDensity(bOn ? .022f : .035f);
        Fog->SetFogInscatteringColor(bOn ? FLinearColor(.34f, .36f, .4f) : FLinearColor(.035f, .04f, .055f));
    }
    if (PostFx)
    {
        FPostProcessSettings& P = PostFx->Settings;
        P.AutoExposureBias = bOn ? -.35f : -.85f;
        P.VignetteIntensity = bOn ? .3f : .45f;
        P.ColorGainShadows = bOn ? FVector4(.97f, .99f, 1.04f, 1.f) : FVector4(.88f, .95f, 1.15f, 1.f);
        P.ColorGainHighlights = bOn ? FVector4(1.03f, 1.f, .96f, 1.f) : FVector4(1.08f, .98f, .88f, 1.f);
        P.BloomIntensity = bOn ? .8f : 1.4f;
    }
    if (StreetMid)   // (by day the wet road under a bright sky read nearly white: less sheen, fewer puddles)
    {
        StreetMid->SetScalarParameterValue(TEXT("Wet"), bOn ? .6f : 1.f);
        StreetMid->SetScalarParameterValue(TEXT("Puddles"), bOn ? .45f : 1.f);
    }
    if (SkyMid) SkyMid->SetScalarParameterValue(TEXT("Day"), bOn ? 1.f : 0.f);
    if (FarMid) FarMid->SetScalarParameterValue(TEXT("Day"), bOn ? 1.f : 0.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAYLIGHT day=%d"), bOn ? 1 : 0);
}

void ACitySetting::TickDay(float Dt)
{
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Chuck) return;
    const FVector P = Chuck->GetActorLocation();
    if (ClimbOutAt < 0.f && InCityDay(P) != bDay) SetDay(InCityDay(P));
    // The climb out of the sewer (CITY.md "Day city layout"): up the short ladder under the lid he pushes it up; the view
    // goes dark a moment and he is out of the manhole on D1, beside it, in the day
    const float Now = GetWorld()->GetTimeSeconds();
    auto Fade = [Chuck](float From, float To, float Seconds)
    {
        if (auto* PC = Cast<APlayerController>(Chuck->GetController()))
            if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(From, To, Seconds, FLinearColor::Black, false, true);
    };
    if (ClimbOutAt < 0.f && Chuck->IsOnLadder() && CitySewerExitClimbed(P))
    {
        ClimbOutAt = Now;
        Fade(0.f, 1.f, .45f);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CLIMB_OUT begin at=%s"), *CityLocal(P).ToCompactString());
    }
    else if (ClimbOutAt >= 0.f && Now - ClimbOutAt > .55f)
    {
        ClimbOutAt = -1.f; ++ClimbOuts;
        const FVector Out = CityWorld(DayAt + DayManhole + FVector(95.f, -20.f, 34.65f + 2.f));
        Chuck->ResetAtLocation(Out);
        Chuck->SetActorRotation(FRotator(0.f, 10.f, 0.f));
        Chuck->Recenter();
        SetDay(true);
        Fade(1.f, 0.f, 1.1f);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CLIMB_OUT done at=%s"), *(CityLocal(Out) - DayAt).ToCompactString());
    }
}
