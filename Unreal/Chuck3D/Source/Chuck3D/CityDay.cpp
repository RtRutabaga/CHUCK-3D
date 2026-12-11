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

// The day city (Claude, 2026-12-10; docs/regions/CITY.md "Day city layout", building order 1: the climb out, the daylight and
// D1). Downtown, 2.4 km west of the night city in the same frame (City::DayAt), after References/City/day-avenue.png: a broad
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
    const FColor DayGranite = DK(DStone, .92f, .9f, .86f), DayDark = DK(DStone, .34f, .33f, .32f), DayIron = DK(DMetal, .03f, .035f, .04f);
    const FColor DayBrass = DK(DMetal, .62f, .5f, .28f), DayLine = DK(DPaint, .82f, .82f, .8f), DayLantern = DK(DGlow, 1.f, .78f, .5f);
    const FColor DayBark = DK(DCard, .07f, .055f, .045f), DayEarth = DK(DCard, .05f, .04f, .03f), DayAstral = DK(DGlow, .2f, .5f, .8f);
    const FColor DayCanopy = DK(DMetal, .16f, .17f, .18f), DayDownlight = DK(DGlow, 1.f, .86f, .65f);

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

void ACitySetting::BuildDay(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Leaves, FMapSurf& Astral)
{
    FRandomStream R(1210);
    auto D = [](float X, float Y, float Z) { return DayLocal(X, Y, Z); };
    const int32 Lots0 = Lots, Facades0 = Facades.Num(), Lamps0 = Lamps.Num();
    constexpr float D2End = 4600.f;   // (D2's first stretch north, then the Astral, until D2 is built)

    // ---- the towers: the avenue's two rows (40-90 m) and the taller rows behind them (55-115 m), closing the footprint
    struct FRow { float X0, Y0, X1, Y1; int32 Front, RowsMin, RowsMax; float WMin, WMax; bool bShops; };
    const FRow Rows[] = {
        {DRowX0, -DInnerY, DRowX1, -DWalkOut, 2, 9, 20, 1800.f, 3200.f, true},
        {DRowX0, DWalkOut, -DWalkOut, DInnerY, 3, 9, 20, 1800.f, 3200.f, true},
        {DWalkOut, DWalkOut, DRowX1, DInnerY, 3, 9, 20, 1800.f, 3200.f, true},
        {DRowX0, DayY0, DRowX1, -DInnerY, 3, 13, 28, 2400.f, 4200.f, false},
        {DRowX0, DInnerY, DRowX1, DayY1, 2, 13, 28, 2400.f, 4200.f, false},
    };
    for (const FRow& Rw : Rows)
    {
        float A = Rw.X0;
        while (Rw.X1 - A > 1.f)
        {
            float Wd = R.FRandRange(Rw.WMin, Rw.WMax);
            if (Rw.X1 - (A + Wd) < Rw.WMin) Wd = Rw.X1 - A;
            FCityLot L;
            L.Min = FVector2D(DayAt.X + A, DayAt.Y + Rw.Y0); L.Max = FVector2D(DayAt.X + A + Wd, DayAt.Y + Rw.Y1);
            L.Front = Rw.Front; L.Style = 3; L.bInner = false; L.bFireEscape = false; L.bLadder = false; L.bShops = Rw.bShops;
            L.Rows = R.RandRange(Rw.RowsMin, Rw.RowsMax); L.Floor = R.FRandRange(370.f, 410.f);
            L.H = 480.f + L.Rows * L.Floor + 110.f;
            BuildLot(Walls, Solid, L, R);
            A += Wd;
        }
    }
    DayLots = Lots - Lots0;
    // Foundations under the rows where the ground has broken away beside them (the ends, D2's broken stretch): dark rock
    for (const FBox& F : {FBox(FVector(DRowX0, -DInnerY, -2600.f), FVector(D1X0, -DWalkOut, 0.f)), FBox(FVector(DRowX0, DWalkOut, -2600.f), FVector(D1X0, DInnerY, 0.f)),
                          FBox(FVector(D1X1, -DInnerY, -2600.f), FVector(DRowX1, -DWalkOut, 0.f)), FBox(FVector(D1X1, DWalkOut, -2600.f), FVector(DRowX1, DInnerY, 0.f)),
                          FBox(FVector(-DWalkOut - 3000.f, D2End, -2600.f), FVector(-DWalkOut, DInnerY, 0.f)), FBox(FVector(DWalkOut, D2End, -2600.f), FVector(DWalkOut + 3000.f, DInnerY, 0.f)),
                          FBox(FVector(-DWalkOut, DInnerY, -2600.f), FVector(DWalkOut, DInnerY + 1500.f, 0.f))})
    {
        DBlock(Walls, D(F.Min.X, F.Min.Y, F.Min.Z), D(F.Max.X, F.Max.Y, F.Max.Z), DayDark);
        DBlock(Solid, D(F.Min.X, F.Min.Y, F.Min.Z), D(F.Max.X, F.Max.Y, F.Max.Z), DayDark);
    }

    // ---- the ground: D1's road, curbs and wide sidewalks; D2's mouth north off it
    DBlock(Ground, D(D1X0, -DRoadHalf, -300.f), D(D1X1, DRoadHalf, 0.f), DayAsphalt);
    DBlock(Ground, D(-DRoadHalf, DRoadHalf - 10.f, -300.f), D(DRoadHalf, D2End, 0.f), DayAsphalt);
    for (const float Sd : {-1.f, 1.f})
    {
        // (the north side parts round D2's mouth)
        const TArray<FVector2D> Spans = Sd < 0 ? TArray<FVector2D>{{D1X0, D1X1}} : TArray<FVector2D>{{D1X0, -DRoadHalf - CurbW}, {DRoadHalf + CurbW, D1X1}};
        for (const FVector2D& Sp : Spans)
        {
            DBlock(Ground, D(Sp.X, Sd * DRoadHalf, -300.f), D(Sp.Y, Sd * (DRoadHalf + CurbW), CurbH), DayCurb);
            DBlock(Ground, D(Sp.X, Sd * (DRoadHalf + CurbW), -300.f), D(Sp.Y, Sd * DWalkOut, CurbH), DaySlab);
        }
        // D2's sidewalks and curbs, up to its break
        DBlock(Ground, D(Sd * DRoadHalf, DRoadHalf + CurbW, -300.f), D(Sd * (DRoadHalf + CurbW), D2End, CurbH), DayCurb);
        DBlock(Ground, D(Sd * (DRoadHalf + CurbW), DWalkOut, -300.f), D(Sd * DWalkOut, D2End, CurbH), DaySlab);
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

    // ---- the Astral where the streets run out: D1's two ends (past the skybridge in the east) and D2 past its first stretch
    struct FBreak { float X0, Y0, X1, Y1; int32 Dir; float Edge; };   // Dir: 0 -X, 1 +X, 2 +Y
    for (const FBreak& B : {FBreak{DRowX0, -DWalkOut, D1X0, DWalkOut, 0, D1X0}, FBreak{D1X1, -DWalkOut, DRowX1, DWalkOut, 1, D1X1}, FBreak{-DWalkOut, D2End, DWalkOut, DInnerY, 2, D2End}})
        for (float X = B.X0 + 150.f; X < B.X1; X += 300.f)
            for (float Y = B.Y0 + 150.f; Y < B.Y1; Y += 300.f)
            {
                const float Dist = B.Dir == 0 ? B.Edge - X : B.Dir == 1 ? X - B.Edge : Y - B.Edge;
                const int32 Row = FMath::Max(0, FMath::FloorToInt(Dist / 300.f));
                const float Top = R.FRandRange(-80.f, 40.f) - Row * 130.f;
                Astral.Box(D(X + R.FRandRange(-30.f, 30.f), Y + R.FRandRange(-30.f, 30.f), Top - 600.f), FVector(150.f, 150.f, 600.f), R.FRandRange(-8.f, 8.f), DayAstral);
            }

    // ---- lamp posts (a black post, a lantern on top) and maples in iron railings, alternating down both curbs
    int32 Posts = 0, DayTrees = 0, Planters = 0, Doors = 0;
    auto Clear = [&](float X, float Sd) { return !(Sd > 0 && FMath::Abs(X) < DWalkOut + 250.f) && FMath::Abs(X - D1BridgeX) > 450.f && FMath::Abs(X - DayManhole.X) > 300.f; };
    for (const float Sd : {-1.f, 1.f})
        for (float X = D1X0 + 700.f + (Sd > 0 ? 1300.f : 0.f); X < D1X1 - 500.f; X += 2600.f)
        {
            if (!Clear(X, Sd)) continue;
            const FVector Foot = D(X, Sd * (DRoadHalf + CurbW + 80.f), CurbH);
            const FVector2D Base[] = {{0.f, 95.f}, {9.f, 95.f}, {12.f, 60.f}, {17.f, 22.f}, {20.f, 0.f}};
            Props.Lathe(Foot, Base, 10, DayIron);
            DBar(Props, Foot, Foot + FVector(0, 0, 470.f), 11.f, DayIron);
            const FVector2D Lamp[] = {{0.f, 84.f}, {6.f, 80.f}, {22.f, 62.f}, {19.f, 58.f}, {15.f, 20.f}, {18.f, 14.f}, {10.f, 0.f}};
            Props.Lathe(Foot + FVector(0, 0, 470.f), Lamp, 8, DayIron);
            DCan(Props, Foot + FVector(0, 0, 492.f), 13.5f, 36.f, 8, DayLantern);
            AddLamp(Foot + FVector(0, 0, 510.f), 170.f, 1500.f, false);
            ++Posts;
            // the maple half way to the next post
            const float Tx = X + 1300.f;
            if (!Clear(Tx, Sd) || Tx > D1X1 - 500.f) continue;
            const FVector Pit = D(Tx, Sd * (DRoadHalf + CurbW + 110.f), CurbH);
            FRandomStream T(static_cast<int32>(Tx * 3.f + Sd * 17.f));
            DBlock(Props, Pit + FVector(-75.f, -75.f, -1.f), Pit + FVector(75.f, 75.f, .6f), DayIron);
            DCan(Props, Pit + FVector(0, 0, .2f), 24.f, 1.6f, 12, DayEarth);
            // its railing: a low square of black iron
            for (const float Sx : {-1.f, 1.f})
            {
                DBar(Props, Pit + FVector(Sx * 78.f, -78.f, 44.f), Pit + FVector(Sx * 78.f, 78.f, 44.f), 3.f, DayIron);
                DBar(Props, Pit + FVector(-78.f, Sx * 78.f, 44.f), Pit + FVector(78.f, Sx * 78.f, 44.f), 3.f, DayIron);
                for (const float Sy : {-1.f, 1.f}) DBar(Props, Pit + FVector(Sx * 78.f, Sy * 78.f, 0.f), Pit + FVector(Sx * 78.f, Sy * 78.f, 48.f), 4.f, DayIron);
                for (float K = -52.f; K <= 52.f; K += 26.f) { DBar(Props, Pit + FVector(Sx * 78.f, K, 0.f), Pit + FVector(Sx * 78.f, K, 44.f), 2.f, DayIron); DBar(Props, Pit + FVector(K, Sx * 78.f, 0.f), Pit + FVector(K, Sx * 78.f, 44.f), 2.f, DayIron); }
            }
            Solid.Box(Pit + FVector(0, 0, 24.f), FVector(80.f, 80.f, 24.f), 0.f, DayIron);
            // the trunk and its leaders, and the crown: maple-leaf cards, reds, ambers and yellows (M_CityLeaf)
            const float TrunkH = T.FRandRange(260.f, 320.f);
            const FVector Fork = Pit + FVector(T.FRandRange(-12.f, 12.f), T.FRandRange(-12.f, 12.f), TrunkH);
            const FVector2D Trunk[] = {{9.f, TrunkH}, {11.f, TrunkH * .6f}, {13.f, 30.f}, {17.f, 0.f}};
            Props.Lathe(Pit, Trunk, 10, DayBark);
            Solid.Box(Pit + FVector(0, 0, 150.f), FVector(12.f, 12.f, 150.f), 0.f, DayBark);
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
                for (int32 K = 0; K < 46; ++K)
                {
                    FVector C = Tp + FVector(T.FRandRange(-1.f, 1.f), T.FRandRange(-1.f, 1.f), T.FRandRange(-.7f, .9f)) * 100.f;
                    FVector Rel = C - Crown; Rel.Z *= 1.25f;
                    if (Rel.Size() > 260.f) C = Crown + (C - Crown).GetSafeNormal() * 240.f;
                    if (C.Z < Pit.Z + 380.f) C.Z = Pit.Z + 380.f + T.FRand() * 40.f;
                    DLeaf(Leaves, C, FVector(T.FRandRange(-1.f, 1.f), T.FRandRange(-1.f, 1.f), T.FRandRange(-.2f, 1.f)).GetSafeNormal(), T.FRandRange(38.f, 54.f),
                          FColor(uint8(T.RandRange(0, 255)), uint8(T.RandRange(0, 255)), uint8(FMath::Clamp((C.Z - Pit.Z - 380.f) / 2.5f, 0.f, 255.f)), 255));
                }
            for (int32 K = 0; K < 14; ++K)   // fallen leaves on the wet slabs round it
            {
                const float A = T.FRand() * 2.f * PI;
                const FVector C = Pit + FVector(T.FRandRange(-220.f, 220.f), T.FRandRange(-160.f, 160.f), 1.6f + K * .05f);
                if (FMath::Abs(C.X - Pit.X) < 82.f && FMath::Abs(C.Y - Pit.Y) < 82.f) continue;
                const float Hs = T.FRandRange(14.f, 22.f);
                const FVector U(FMath::Cos(A), FMath::Sin(A), 0), V(-FMath::Sin(A), FMath::Cos(A), 0);
                const FColor Seed(uint8(T.RandRange(0, 255)), uint8(T.RandRange(0, 255)), 0, 255);
                const int32 I0 = Leaves.Vert(C - U * Hs - V * Hs, FVector::UpVector, FVector2D(0, 0), Seed), I1 = Leaves.Vert(C + U * Hs - V * Hs, FVector::UpVector, FVector2D(1, 0), Seed);
                const int32 I2 = Leaves.Vert(C + U * Hs + V * Hs, FVector::UpVector, FVector2D(1, 1), Seed), I3 = Leaves.Vert(C - U * Hs + V * Hs, FVector::UpVector, FVector2D(0, 1), Seed);
                Leaves.Quad(I0, I1, I2, I3);
            }
            ++DayTrees;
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
    for (const float X : {-8800.f, -2300.f, 4200.f})
    {
        const FVector C = D(X, -(DRoadHalf + CurbW + 120.f), CurbH);
        for (const float A : {-80.f, 80.f}) DBlock(Props, C + FVector(A - 3.f, -22.f, 0.f), C + FVector(A + 3.f, 22.f, 44.f), DayIron);
        for (int32 K = 0; K < 4; ++K) DBlock(Props, C + FVector(-95.f, -22.f + K * 11.f, 42.f), C + FVector(95.f, -14.f + K * 11.f, 46.f), DK(DCard, .32f, .2f, .12f));
        for (int32 K = 0; K < 3; ++K) DBlock(Props, C + FVector(-95.f, -26.f, 56.f + K * 12.f), C + FVector(95.f, -22.f, 64.f + K * 12.f), DK(DCard, .32f, .2f, .12f));
        Solid.Box(C + FVector(0, 0, 23.f), FVector(95.f, 22.f, 23.f), 0.f, DayIron);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAY_BUILT lots=%d posts=%d trees=%d doors=%d planters=%d lamps=%d"), DayLots, Posts, DayTrees, Doors, Planters, Lamps.Num() - Lamps0);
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
