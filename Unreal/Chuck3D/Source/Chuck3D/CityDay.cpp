#include "CitySetting.h"
#include "Components/PointLightComponent.h"
#include "ChuckCharacter.h"
#include "CigarettePickup.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "FeyMesh.h"
#include "CabinSetting.h"
#include "CityDayKit.h"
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
using namespace CityDayKit;


bool InCityDay(const FVector& World)
{
    const FVector L = CityLocal(World) - DayAt;
    if (L.Z < -6000.f || L.Z > 400000.f) return false;
    return (L.X > DayX0 && L.X < DayX1 && L.Y > DayY0 && L.Y < DayY1)
        || (FMath::Abs(L.X) < DTowerHalf && L.Y >= DayY1 && L.Y < DTowerY1);   // (2026-12-13) and the tallest tower's ground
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
        {DPlazaHalf, DInnerY, D4X0, DLaneY0, 1, 7, 16, 2400.f, 3600.f, false, true},
        {DPlazaHalf, DLaneY1, D4X0, DayY1, 1, 7, 16, 2400.f, 3600.f, false, true},
        {-DPlazaHalf, DPlazaY1, DPlazaHalf, DayY1, 3, 6, 12, 2400.f, 3400.f, false, false},
    };
    constexpr float GapX0 = 3400.f, GapX1 = 7800.f;
    FRandomStream RKept(1307); TArray<FCityLot> Kept;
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
            // (2026-12-13) the overpass's on-ramp and the glass tower stand in the south row now, the overpass where the row
            // behind it was, and the way to the tallest tower through the plaza's north row (CityHeights.cpp): those lots are
            // made all the same, so that the same numbers are drawn and every other building stays as it was, and taken out
            const int32 RowI = static_cast<int32>(&Rw - Rows);
            const bool bOut = RowI == 3 || RowI == 7 || (RowI == 0 && A < GapX1 && A + Wd > GapX0);
            const int32 NW[] = {Walls.V.Num(), Walls.T.Num()}, NS[] = {Solid.V.Num(), Solid.T.Num()}, Lots1 = Lots, Fac1 = Facades.Num(), Lamps1 = Lamps.Num();
            ACityAwnings* const Aw = Awnings;
            if (bOut) Awnings = nullptr;   // (nor an awning left hanging)
            BuildLot(Walls, Solid, L, R);
            Awnings = Aw;
            if (bOut)
            {
                for (FMapSurf* S : {&Walls, &Solid})
                {
                    const int32* N = S == &Walls ? NW : NS;
                    S->V.SetNum(N[0]); S->N.SetNum(N[0]); S->UV.SetNum(N[0]); S->Tan.SetNum(N[0]); S->C.SetNum(N[0]); S->T.SetNum(N[1]);
                }
                Lots = Lots1; Facades.SetNum(Fac1);
                while (Lamps.Num() > Lamps1) Lamps.Pop()->DestroyComponent();
                if (RowI == 0)   // (what is left of it either side of the gap)
                    for (const FVector2D& Sp : {FVector2D(A, FMath::Min(A + Wd, GapX0)), FVector2D(FMath::Max(A, GapX1), A + Wd)})
                        if (Sp.Y - Sp.X > 60.f) { Kept.Add(L); Kept.Last().Min.X = DayAt.X + Sp.X; Kept.Last().Max.X = DayAt.X + Sp.Y; }
            }
            A += Wd;
        }
    }
    for (FCityLot& L : Kept)
    {
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAY_KEPT x0=%.0f x1=%.0f rows=%d"), L.Min.X - DayAt.X, L.Max.X - DayAt.X, L.Rows);
        BuildLot(Walls, Solid, L, RKept);
    }
    for (const float Sd : {-1.f, 1.f})   // the plaza's north side: two blocks, the way to the tallest tower between them
    {
        FCityLot L;
        L.Min = FVector2D(DayAt.X + (Sd < 0.f ? -DPlazaHalf : 450.f), DayAt.Y + DPlazaY1); L.Max = FVector2D(DayAt.X + (Sd < 0.f ? -450.f : DPlazaHalf), DayAt.Y + DayY1);
        L.Front = 3; L.Style = 3; L.bInner = false; L.bFireEscape = false; L.bLadder = false; L.bShops = false;
        L.Rows = Sd < 0.f ? 8 : 6; L.Floor = 390.f; L.H = 480.f + L.Rows * L.Floor + 110.f;
        BuildLot(Walls, Solid, L, RKept);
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
                          FBox(FVector(D4LaneEnd, DInnerY, -2600.f), FVector(DRowX1, D4LaneY0, 0.f)), FBox(FVector(D4LaneEnd, D4LaneY1, -2600.f), FVector(DRowX1, DayY1, 0.f))})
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
            if (Sd > 0) { DBlock(Ground, D(Sp.X, Sd * (DRoadHalf + CurbW), -300.f), D(Sp.Y, Sd * DWalkOut, CurbH), DaySlab); continue; }
            // (2026-12-12) the south sidewalk parts round the manhole's chamber (BuildManhole: 3.8 m by 5.8 m to its walls' outsides)
            const FVector Mo = CityManholeDay() - DayAt;
            const float Cx0 = Mo.X - 190.f, Cx1 = Mo.X + 190.f, Cy0 = Mo.Y - 500.f, Cy1 = Mo.Y + 40.f;
            DBlock(Ground, D(Sp.X, -(DRoadHalf + CurbW), -300.f), D(Cx0, -DWalkOut, CurbH), DaySlab);
            DBlock(Ground, D(Cx1, -(DRoadHalf + CurbW), -300.f), D(Sp.Y, -DWalkOut, CurbH), DaySlab);
            DBlock(Ground, D(Cx0, Cy1, -300.f), D(Cx1, -(DRoadHalf + CurbW), CurbH), DaySlab);
            if (Cy0 > -DWalkOut) DBlock(Ground, D(Cx0, -DWalkOut, -300.f), D(Cx1, Cy0, CurbH), DaySlab);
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

    // ---- the Astral where the streets run out: D1's two ends (past the skybridge in the east) and D4's lane at its east end
    struct FBreak { float X0, Y0, X1, Y1; int32 Dir; float Edge; };   // Dir: 0 -X, 1 +X, 2 +Y
    // (2026-12-12) the chasm east of D4 to the building site, and round the site's island (Dir 3: -Y)
    for (const FBreak& B : {FBreak{DRowX0, -DWalkOut, D1X0, DWalkOut, 0, D1X0}, FBreak{D1X1, -DWalkOut, DRowX1, DWalkOut, 1, D1X1}, FBreak{D4LaneEnd, D4LaneY0, DRowX1, D4LaneY1, 1, D4LaneEnd},
                            FBreak{DRowX1, DInnerY, SiteX0, DayY1, 1, D4LaneEnd},
                            FBreak{SiteX0, SiteY1, D6X0, DayY1, 2, SiteY1}, FBreak{SiteX0, DInnerY, D6X0, SiteY0, 3, SiteY0}, FBreak{SiteX1, SiteY0, D6X0, SiteY1, 1, SiteX1},
                            // (2026-12-12) the Astral sea between the site and D6, south of the site, and round D6's island
                            FBreak{DRowX1, D6RoadY0 - D6Walk - D6RowDepth - 3000.f, D6X0, DInnerY, 3, DInnerY},
                            FBreak{D6X0, D6RoadY1 + D6Walk + D6RowDepth, D6X1 + 3000.f, DayY1, 2, D6RoadY1 + D6Walk + D6RowDepth},
                            FBreak{D6X0, D6RoadY0 - D6Walk - D6RowDepth - 3000.f, D6X1 + 3000.f, D6RoadY0 - D6Walk - D6RowDepth, 3, D6RoadY0 - D6Walk - D6RowDepth},
                            FBreak{D6X1, D6RoadY0 - D6Walk - D6RowDepth, D6X1 + 3000.f, D6RoadY1 + D6Walk + D6RowDepth, 1, D6X1}})
        for (float X = B.X0 + 150.f; X < B.X1; X += 300.f)
            for (float Y = B.Y0 + 150.f; Y < B.Y1; Y += 300.f)
            {
                const float Dist = B.Dir == 0 ? B.Edge - X : B.Dir == 1 ? X - B.Edge : B.Dir == 2 ? Y - B.Edge : B.Edge - Y;
                const int32 Row = FMath::Max(0, FMath::FloorToInt(Dist / 300.f));
                const float Top = R.FRandRange(-80.f, 40.f) - Row * 130.f;
                Astral.Box(D(X + R.FRandRange(-30.f, 30.f), Y + R.FRandRange(-30.f, 30.f), Top - 600.f), FVector(150.f, 150.f, 600.f), R.FRandRange(-8.f, 8.f), DayAstral);
            }
    // (2026-12-13, the user: "add the oil slick effect to some but not all of the astral sea in the city") the veil along some
    // of the edges where the ground breaks off into it: D1's east end, D4's lane end, the building site's east edge (the
    // crane's side, toward D6) and D6's west end
    for (const FVector4f& E : {FVector4f(D1X1, -DWalkOut, D1X1, DWalkOut), FVector4f(D4LaneEnd, D4LaneY0, D4LaneEnd, D4LaneY1),
                               FVector4f(SiteX1, SiteY0, SiteX1, SiteY1), FVector4f(D6X0, D6RoadY0, D6X0, D6RoadY1 + D6Walk)})   /* (2026-12-18: not across the south sidewalk, which the fallen tower's rubble now reaches) */
    {
        const FVector Line[] = {D(E.X, E.Y, -20.f), D(E.Z, E.W, -20.f)};
        OilVeil(Line, 140.f, false, E.X * .001f + E.Y * .002f);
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
            DBeam(Props, Fork - FVector(0, 0, 12.f), Mid, 9.f, DayBark); DBeam(Props, Mid, Tip, 5.f, DayBark);   // (2026-12-13: true slanted limbs; the steep ones stood as loose uprights)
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
            if (Sd > 0.f || FMath::Abs(X - 4000.f) > 700.f)   // (2026-12-13: none in the mouth of the overpass's on-ramp)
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

    // ---- the manhole he climbs out of: (2026-12-12) open, its chamber and ladder under it (BuildManhole, the same as the
    // sewer's: he can climb back down), the lid slid aside on the slabs
    {
        BuildManhole(Ground, Props, CityManholeDay(), true);
        const FVector M = D(DayManhole.X, DayManhole.Y, CurbH);
        DCan(Props, M + FVector(92.f, 62.f, 0.f), 34.f, 2.5f, 20, DayIron);
        for (int32 I = -2; I <= 2; ++I) DBlock(Props, M + FVector(92.f + I * 12.f - 1.5f, 34.f, 2.5f), M + FVector(92.f + I * 12.f + 1.5f, 90.f, 3.2f), DK(DMetal, .1f, .09f, .08f));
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
            for (const FVector2D& Sp : Yr > DArchY1 ? TArray<FVector2D>{{-DPlazaHalf, -2670.f}, {-2330.f, DPlazaHalf}} : TArray<FVector2D>{{-DPlazaHalf, DPlazaHalf}})
                DBlock(Walls, D(Sp.X, Yr - 12.f, ArchTop + 145.f), D(Sp.Y, Yr + 12.f, ArchTop + 160.f), DayGranite);
            // (2026-12-13) the north one is open at the head of the climb up the arch (CityHeights.cpp, the clock tower)
            const bool bGap = Yr > DArchY1;
            if (bGap) { DBlock(Solid, D(-DPlazaHalf, Yr - 12.f, ArchTop + 50.f), D(-2670.f, Yr + 12.f, ArchTop + 160.f), DayGranite); DBlock(Solid, D(-2330.f, Yr - 12.f, ArchTop + 50.f), D(DPlazaHalf, Yr + 12.f, ArchTop + 160.f), DayGranite); }
            else DBlock(Solid, D(-DPlazaHalf, Yr - 12.f, ArchTop + 50.f), D(DPlazaHalf, Yr + 12.f, ArchTop + 160.f), DayGranite);
            for (float X = -DPlazaHalf + 30.f; X < DPlazaHalf - 20.f; X += 40.f)
            {
                if (Yr > DArchY1 && X > -2680.f && X < -2320.f) continue;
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
        // the lane east toward the scaffold quarter (D4), its lamp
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

    // ---- D4, the scaffold quarter (References/City/day-rooftops.png; 2026-12-11, building order 3): east of the plaza along
    // its lane. Rendered and brick walk-ups of three to six floors either side of the lane, an alley of crates across it;
    // fire escapes, shopfronts with awnings (they bounce), three scaffolds (plank decks, blue tarps, ladders up through
    // them), and plank bridges between four roofs round the lane and alley's crossing; the lane breaks off into the Astral at
    // its east end. Everything he climbs here is in DayRoutes (the trial -ChuckCityEscapeTest -ChuckEscapeDay).
    int32 Scaffolds = 0, Links = 0, Cranes = 0;
    {
        constexpr float Q0 = D4X0, AX0 = D4AlleyX0, AX1 = D4AlleyX1, LY0 = D4LaneY0, LY1 = D4LaneY1, QX1 = DRowX1, QY1 = DayY1, Fl = 340.f, Par = 30.f;
        auto RoofH = [](int32 Rows) { return 480.f + Rows * 340.f + 110.f; };
        struct FWalk { float X0, Y0, X1, Y1; int32 Front, Rows, Kind; };   // Kind: 0 shops, 1 a fire escape, 2 plain, 3 plain with a bare roof (a route crosses it)
        const FWalk Walks[] = {
            {Q0, DInnerY, 9100.f, LY0, 2, 4, 1}, {9100.f, DInnerY, 10000.f, LY0, 2, 3, 0}, {10000.f, DInnerY, AX0, LY0, 2, 4, 3},       // 0-2 south-west
            {AX1, DInnerY, 12600.f, LY0, 2, 4, 3}, {12600.f, DInnerY, 13700.f, LY0, 2, 3, 0}, {13700.f, DInnerY, QX1, LY0, 2, 5, 1},  // 3-5 south-east
            {Q0, LY1, 9200.f, QY1, 3, 5, 1}, {9200.f, LY1, 10100.f, QY1, 3, 3, 2}, {10100.f, LY1, AX0, QY1, 3, 4, 3},                // 6-8 north-west
            {AX1, LY1, 12500.f, QY1, 3, 4, 3}, {12500.f, LY1, 13600.f, QY1, 3, 6, 1}, {13600.f, LY1, QX1, QY1, 3, 4, 0},             // 9-11 north-east
            {AX0, 15600.f, AX1, QY1, 3, 4, 2},                                                                                      // 12 the alley's end
        };
        TArray<FFacade> QF;
        for (int32 I = 0; I < UE_ARRAY_COUNT(Walks); ++I)
        {
            const FWalk& Wk = Walks[I];
            FCityLot L;
            L.Min = FVector2D(DayAt.X + Wk.X0, DayAt.Y + Wk.Y0); L.Max = FVector2D(DayAt.X + Wk.X1, DayAt.Y + Wk.Y1);
            L.Front = Wk.Front; L.Style = (I % 3 == 1) ? 0 : 3;   // (brick and pale stone: the render kind's grime read as rust by day) L.bInner = true; L.bFireEscape = Wk.Kind == 1; L.bLadder = false; L.bShops = Wk.Kind == 0;
            L.bBareRoof = Wk.Kind == 3; L.Rows = Wk.Rows; L.Floor = Fl; L.H = RoofH(Wk.Rows);
            BuildLot(Walls, Solid, L, R);
            QF.Add(Facades.Last());
        }
        // the ground: setts in the lane and the alley, at the sidewalks' height
        DBlock(Ground, D(Q0 - 2.f, LY0, -300.f), D(D4LaneEnd, LY1, CurbH), DaySetts);
        DBlock(Ground, D(AX0, DInnerY, -300.f), D(AX1, LY0, CurbH), DaySetts);
        DBlock(Ground, D(AX0, LY1, -300.f), D(AX1, 15600.f, CurbH), DaySetts);

        const FColor Galv = DK(DPaint, .24f, .25f, .26f), Board = DK(DCard, .46f, .33f, .19f), Tarp = DK(DPaint, .07f, .17f, .42f);
        // A scaffold on the face Fa from U0 to U1, up to TopZ (its top deck level with the parapet): decks out 130 cm at even
        // heights, each reached by a ladder against the deck's outer edge at alternate ends, standing on a short landing of the
        // deck below (the street for the first); tube standards, ledgers and braces; toe boards and rails (gaps at the
        // ladders); blue tarps on some bays. Its way up goes into DayRoutes (Way, to be continued by the caller).
        auto Scaffold = [&](const FFacade& Fa, float U0, float U1, float TopZ, TArray<FEscapeStep>& Way)
        {
            constexpr float Dep = 130.f;
            const int32 Decks = FMath::Max(2, FMath::RoundToInt((TopZ - CurbH) / 380.f));
            auto Zk = [&](int32 K) { return K == 0 ? CurbH : CurbH + (TopZ - CurbH) * K / Decks; };
            auto Uk = [&](int32 K) { return (K % 2) ? U1 - 55.f : U0 + 55.f; };   // ladder K, up to deck K
            const FVector Z0(0, 0, 0);
            // standards and their ledgers and transoms
            for (float U = U0; U <= U1 + 1.f; U += (U1 - U0) / FMath::Max(1, FMath::RoundToInt((U1 - U0) / 210.f)))
            {
                for (const float O : {6.f, Dep - 4.f}) DBar(Props, Fa.P(U, O, 0.f), Fa.P(U, O, TopZ + 105.f), 5.f, Galv);
                for (int32 K = 1; K <= Decks; ++K) DBar(Props, Fa.P(U, 6.f, Zk(K) - 8.f), Fa.P(U, Dep - 4.f, Zk(K) - 8.f), 4.f, Galv);
            }
            const int32 Bays = FMath::Max(1, FMath::RoundToInt((U1 - U0) / 210.f));
            const float Bw = (U1 - U0) / Bays;
            for (int32 K = 1; K <= Decks; ++K)
            {
                const float Z = Zk(K);
                for (const float O : {6.f, Dep - 4.f}) DBar(Props, Fa.P(U0, O, Z - 8.f), Fa.P(U1, O, Z - 8.f), 4.f, Galv);
                // the deck: boards along it, a toe board on its outer edge
                for (float O = 2.f; O < Dep - 1.f; O += 26.f) DBlock(Props, Fa.P(U0 - 20.f, O, Z - 5.f), Fa.P(U1 + 20.f, FMath::Min(O + 24.f, Dep), Z), Board);
                // the landing for the ladder up from here (out beyond the outer edge)
                if (K < Decks) { const float U = Uk(K + 1); DBlock(Props, Fa.P(U - 48.f, Dep - 2.f, Z - 5.f), Fa.P(U + 48.f, Dep + 62.f, Z), Board); }
                // rails on the outer edge, gaps where a ladder arrives and where one leaves
                TArray<FVector2D> Gaps = {FVector2D(Uk(K) - 42.f, Uk(K) + 42.f)};
                if (K < Decks) Gaps.Add(FVector2D(Uk(K + 1) - 42.f, Uk(K + 1) + 42.f));
                Gaps.Sort([](const FVector2D& A, const FVector2D& B) { return A.X < B.X; });
                float A = U0 - 20.f;
                for (const FVector2D& G : Gaps)
                {
                    if (G.X - A > 20.f) for (const float H : {48.f, 98.f}) DBar(Props, Fa.P(A, Dep - 4.f, Z + H), Fa.P(G.X, Dep - 4.f, Z + H), 4.f, Galv);
                    A = FMath::Max(A, G.Y);
                }
                if (U1 + 20.f - A > 20.f) for (const float H : {48.f, 98.f}) DBar(Props, Fa.P(A, Dep - 4.f, Z + H), Fa.P(U1 + 20.f, Dep - 4.f, Z + H), 4.f, Galv);
                for (const float U : {U0 - 20.f, U1 + 20.f}) for (const float H : {48.f, 98.f}) DBar(Props, Fa.P(U, 0.f, Z + H), Fa.P(U, Dep, Z + H), 4.f, Galv);
                DBlock(Walls, Fa.P(U0 - 20.f, Dep - 6.f, Z), Fa.P(U1 + 20.f, Dep - 3.f, Z + 15.f), Board);
                // braces across some bays of the outer face; tarps over others
                for (int32 B = 0; B < Bays; ++B)
                {
                    const float Ua = U0 + B * Bw, Ub = Ua + Bw;
                    const bool bLadderBay = (Uk(K) > Ua - 50.f && Uk(K) < Ub + 50.f) || (K < Decks && Uk(K + 1) > Ua - 50.f && Uk(K + 1) < Ub + 50.f);
                    if (K < Decks && !bLadderBay && (B * 3 + K) % 4 == 1)
                    {
                        const FVector P0 = Fa.P(Ua + 6.f, Dep + 2.f, Z + 112.f), P1 = Fa.P(Ub - 6.f, Dep + 2.f, Z + 112.f), P2 = Fa.P(Ub - 6.f, Dep + 6.f, Zk(K + 1) - 14.f), P3 = Fa.P(Ua + 6.f, Dep + 6.f, Zk(K + 1) - 14.f);
                        Walls.Face(P0, P1, P2, P3, Fa.Out, Tarp); Walls.Face(P0 - Fa.Out, P1 - Fa.Out, P2 - Fa.Out, P3 - Fa.Out, -Fa.Out, Tarp);
                    }
                    else if (K < Decks && !bLadderBay && (B + K) % 3 == 0) DBar(Props, Fa.P(Ua, Dep + 1.f, Z + 10.f), Fa.P(Ub, Dep + 1.f, Zk(K + 1) - 10.f), 3.f, Galv);
                }
            }
            // the ladders, and the way up them
            Way.Add({Fa.P(Uk(1), Dep + 110.f, CurbH)});
            for (int32 K = 1; K <= Decks; ++K)
            {
                const float U = Uk(K);
                if (K > 1) Way.Add({Fa.P(U, Dep + 45.f, Zk(K - 1))});   // (out on the landing, past the ladder's line)
                AddLadder(Walls, Fa.P(U, Dep + 20.5f, Zk(K - 1)), Fa.Out, Zk(K), Fa.P(U, Dep, Zk(K)));
                Way.Add({Fa.P(U, Dep + 20.5f, Zk(K - 1)), Fa.Out, Zk(K)});
            }
            ++Scaffolds;
        };
        // A plank bridge between two parapets (A to B, day-local, at the parapets' top), 70 cm wide, a rail along one side;
        // and timber wedges up onto each parapet from its roof (he cannot step 30 cm)
        auto Plank = [&](const FVector& A, const FVector& B, float RoofZ)
        {
            const FVector Dir = (B - A).GetSafeNormal2D(), Side(-Dir.Y, Dir.X, 0.f);
            for (const float S : {-24.f, 0.f, 24.f}) DBlock(Props, D(0, 0, 0) + A - Dir * 10.f + Side * (S - 11.f) - FVector(0, 0, 6.f), D(0, 0, 0) + B + Dir * 10.f + Side * (S + 11.f), Board);
            const float Len = static_cast<float>(FVector::Dist2D(A, B));
            for (float T = 0.f; T <= Len + 1.f; T += FMath::Max(120.f, Len / FMath::Max(1.f, FMath::RoundToFloat(Len / 160.f))))
                DBar(Props, DayAt + A + Dir * T + Side * 36.f, DayAt + A + Dir * T + Side * 36.f + FVector(0, 0, 100.f), 4.f, Galv);
            for (const float H : {50.f, 100.f}) DBar(Props, DayAt + A + Side * 36.f + FVector(0, 0, H), DayAt + B + Side * 36.f + FVector(0, 0, H), 4.f, Galv);
            for (const float Sg : {-1.f, 1.f})
            {
                const FVector End = Sg < 0 ? A - Dir * 8.f : B + Dir * 8.f, Foot = End + Dir * Sg * 130.f;
                const FVector P0 = DayAt + End + Side * 40.f, P1 = DayAt + End - Side * 40.f, P2 = DayAt + FVector(Foot.X, Foot.Y, RoofZ) - Side * 40.f, P3 = DayAt + FVector(Foot.X, Foot.Y, RoofZ) + Side * 40.f;
                Props.Face(P0, P1, P2, P3, (FVector::UpVector + Dir * Sg * (Par / 130.f)).GetSafeNormal(), Board);
            }
            ++Links;
        };
        // The scaffold on the south-west walk-up (lot 2) up to its roof, then the roof round: a plank over the alley to lot 3,
        // one over the lane to lot 9, one back over the alley to lot 8
        {
            const float H = RoofH(4);
            TArray<FEscapeStep>& Way = DayRoutes.AddDefaulted_GetRef();
            const FFacade& Fa = QF[2];
            Scaffold(Fa, 140.f, Fa.W - 140.f, H + Par, Way);
            Way.Add({Fa.P(Fa.W * .5f, 40.f, H + Par)});
            Way.Add({Fa.P(Fa.W * .5f, -320.f, H)});
            Plank(FVector(AX0 - 25.f, 9500.f, H + Par), FVector(AX1 + 25.f, 9500.f, H + Par), H);
            Plank(FVector(12050.f, LY0 - 25.f, H + Par), FVector(12050.f, LY1 + 25.f, H + Par), H);
            Plank(FVector(AX1 + 25.f, 13500.f, H + Par), FVector(AX0 - 25.f, 13500.f, H + Par), H);
            for (const FVector& P : {FVector(AX0 - 260.f, 9500.f, H), FVector(AX1 + 260.f, 9500.f, H), FVector(12050.f, LY0 - 260.f, H), FVector(12050.f, LY1 + 260.f, H),
                                     FVector(AX1 + 260.f, 13500.f, H), FVector(AX0 - 260.f, 13500.f, H)})
                Way.Add({DayAt + P});
        }
        // two more scaffolds: on the low north-west walk-up's front (lot 7) and up the alley side of lot 3
        {
            TArray<FEscapeStep>& Way = DayRoutes.AddDefaulted_GetRef();
            const FFacade& Fa = QF[7];
            Scaffold(Fa, 120.f, Fa.W - 120.f, RoofH(3) + Par, Way);
            Way.Add({Fa.P(Fa.W * .5f, 40.f, RoofH(3) + Par)});
        }
        {
            // (lot 3's alley side: its own frame, the face at X = AX1 looking -X into the alley)
            FFacade Fa; Fa.Face0 = D(AX1, 7700.f, 0.f); Fa.Along = FVector(0, 1, 0); Fa.Out = FVector(-1, 0, 0); Fa.W = 1500.f;   // (clear of the plank at Y 9500)
            TArray<FEscapeStep>& Way = DayRoutes.AddDefaulted_GetRef();
            Scaffold(Fa, 0.f, Fa.W, RoofH(4) + Par, Way);
            Way.Add({Fa.P(Fa.W * .5f, 40.f, RoofH(4) + Par)});
        }
        // the alley: crates in stacks, two dumpsters, drainpipes; wall lamps along the lane; AC units on the walls
        {
            FRandomStream C(1211);
            const FColor Crate = DK(DCard, .5f, .37f, .22f), Bin = DK(DPaint, .1f, .2f, .16f);
            for (const FVector2D& At : {FVector2D(11120.f, 8300.f), FVector2D(11380.f, 10350.f), FVector2D(11130.f, 10150.f), FVector2D(11370.f, 12800.f), FVector2D(11140.f, 14400.f), FVector2D(11360.f, 15200.f)})
            {
                const int32 N = C.RandRange(1, 3);
                for (int32 K = 0; K < N; ++K)
                {
                    const float S = C.FRandRange(34.f, 46.f), Z = CurbH + (K == 2 ? 2 * S : K == 1 ? 0.f : 0.f) + (K == 2 ? 0.f : 0.f);
                    const FVector Cc = D(At.X + (K == 1 ? C.FRandRange(-90.f, 90.f) : 0.f), At.Y + (K == 1 ? (C.FRand() < .5f ? -1.f : 1.f) * 95.f : 0.f), Z + S);
                    Props.Box(Cc, FVector(S, S, S), C.FRandRange(-12.f, 12.f), Crate);
                    for (const float Hh : {-.6f, .6f}) Walls.Box(Cc + FVector(0, 0, Hh * S), FVector(S + 1.f, S + 1.f, 3.f), 0.f, DK(DCard, .3f, .21f, .12f));
                }
            }
            for (const FVector2D& At : {FVector2D(11140.f, 9700.f), FVector2D(11360.f, 14000.f)})
            {
                DBlock(Props, D(At.X - 65.f, At.Y - 110.f, CurbH), D(At.X + 65.f, At.Y + 110.f, CurbH + 125.f), Bin);
                DBlock(Walls, D(At.X - 70.f, At.Y - 115.f, CurbH + 122.f), D(At.X + 70.f, At.Y + 115.f, CurbH + 130.f), DK(DPaint, .05f, .1f, .08f));
            }
            for (const FVector2D& At : {FVector2D(AX0 - 6.f, 9000.f), FVector2D(AX1 + 6.f, 13000.f), FVector2D(AX0 - 6.f, 14800.f)})
                DBar(Walls, D(At.X, At.Y, 0.f), D(At.X, At.Y, 1900.f), 9.f, DK(DPaint, .2f, .21f, .22f));
            for (float X = 8600.f; X < D4LaneEnd - 300.f; X += 1500.f)
                for (const float Sd : {-1.f, 1.f})
                {
                    const float Y = Sd < 0 ? LY0 : LY1, Yo = Y - Sd * 46.f;
                    if (X > AX0 - 200.f && X < AX1 + 200.f) continue;
                    DBar(Props, D(X, Y, 560.f), D(X, Yo, 560.f), 3.f, DayIron);
                    const FVector2D Shade[] = {{0.f, 18.f}, {6.f, 17.f}, {20.f, 4.f}, {22.f, 0.f}};
                    Props.Lathe(D(X, Yo, 538.f), Shade, 10, DayIron);
                    DCan(Props, D(X, Yo, 534.f), 12.f, 4.f, 8, DayLantern);
                    AddLamp(D(X, Yo - Sd * 10.f, 510.f), 45.f, 700.f, false);
                    // an AC unit on the wall one floor up
                    DBlock(Props, D(X + 420.f, Y - Sd * 2.f, 800.f), D(X + 520.f, Y - Sd * 62.f, 870.f), DK(DPaint, .62f, .63f, .62f));
                }
            // roof gardens: maples in planters on the two walk-ups without a route over them, AC units and a water tower
            Tree(D(9550.f, 9300.f, RoofH(3)), 1);
            Tree(D(13150.f, 9200.f, RoofH(3)), 1);
            Planter(D(9650.f, 13600.f, RoofH(3)), FVector(1, 0, 0), FVector(0, 1, 0), 260.f, 50.f);
            for (const FVector2D& At : {FVector2D(10400.f, 9000.f), FVector2D(12300.f, 8600.f), FVector2D(10500.f, 14600.f), FVector2D(12000.f, 14800.f)})
            {
                const FVector Ac = D(At.X, At.Y, RoofH(4));
                DBlock(Props, Ac - FVector(60.f, 45.f, 0.f), Ac + FVector(60.f, 45.f, 75.f), DK(DPaint, .62f, .63f, .62f));
                DCan(Props, Ac + FVector(0, 0, 75.f), 30.f, 4.f, 10, DayIron);
            }
            {
                const FVector Tw = D(13050.f, 14700.f, RoofH(6));
                for (const FVector2D Lg : {FVector2D(-130, -130), FVector2D(130, -130), FVector2D(130, 130), FVector2D(-130, 130)})
                    DBar(Props, Tw + FVector(Lg.X, Lg.Y, 0), Tw + FVector(Lg.X * .8f, Lg.Y * .8f, 380.f), 10.f, DayIron);
                DCan(Props, Tw + FVector(0, 0, 380.f), 190.f, 420.f, 16, DK(DCard, .3f, .2f, .14f));
                const FVector2D Cone[] = {{0.f, 560.f}, {205.f, 420.f}, {205.f, 410.f}};
                Props.Lathe(Tw + FVector(0, 0, 400.f), Cone, 16, DayIron);
            }
        }

        // ---- (2026-12-12, building order 4) The building site and its crane, across the Astral east of the lane's end. The
        // lane and the ground past the walk-ups' ends have fallen into the Astral; what still spans it is what the old
        // building on the site left standing when it came down: two pairs of party walls 1.8 m apart, with a stub of the
        // lane between them. No stair, no ladder: a run along one wall, a kick across to the other, down on the stub; again
        // onto the site (the user: "astral sea prevents regular straightforward walking ... possible to get further through
        // parkour ... a realistic need for actual parkour"). On the site: a five-floor steel frame being built (no stairs in
        // it yet, a scaffold up its west face), the tower crane beside it; its mast's ladder is fenced off below the frame's
        // top floor, so the way on is out along a beam stub and a committed leap to the mast's landing, the ladder up inside
        // the mast to the slewing deck. The summit: the deck beside the cab, 42 m up.
        {
            const FColor Brick = DK(DBrick, .42f, .3f, .24f), Plaster = DK(DRender, .62f, .58f, .5f), Paper = DK(DPaint, .45f, .52f, .48f), Rock = DayDark;
            const FColor Steel = DK(DPaint, .2f, .27f, .36f), Yellow = DK(DPaint, .78f, .58f, .06f), Concrete = DK(DSlab, .55f, .54f, .5f), Grate = DK(DPaint, .3f, .3f, .3f);
            const FColor Hoard = DK(DPaint, .12f, .22f, .3f), Cabin = DK(DPaint, .7f, .7f, .66f);
            // the party walls: brick, plaster and old wallpaper on their inner faces where rooms stood, a fireplace's ghost;
            // down into the Astral; 3.8 m over the lane's level
            const float Wt = 45.f, WallTop = CurbH + 380.f;
            const FVector2D Pairs[] = {{14000.f, 14760.f}, {14850.f, 15560.f}};   // (each from solid ground: the lane, the stub)
            for (const FVector2D& Pr : Pairs)
                for (const float Sg : {-1.f, 1.f})
                {
                    const float Yi = PartyY + Sg * PartyHalfGap, Yo = Yi + Sg * Wt;
                    DBlock(Ground, D(Pr.X, FMath::Min(Yi, Yo), -1400.f), D(Pr.Y, FMath::Max(Yi, Yo), WallTop), Brick);
                    // the inner face's ghosts of rooms: plaster bands and a paper panel, a hearth's soot
                    DBlock(Walls, D(Pr.X + 30.f, Yi - Sg * 1.f, CurbH + 60.f), D(Pr.Y - 30.f, Yi - Sg * 1.5f, WallTop - 20.f), Plaster);
                    DBlock(Walls, D(Pr.X + 140.f, Yi - Sg * 1.5f, CurbH + 90.f), D(Pr.X + 380.f, Yi - Sg * 2.f, WallTop - 60.f), Paper);
                    DBlock(Walls, D(Pr.Y - 230.f, Yi - Sg * 1.5f, CurbH - 120.f), D(Pr.Y - 120.f, Yi - Sg * 2.f, CurbH + 40.f), DK(DAsphalt, .05f, .05f, .05f));
                    // its broken top: a few bricks stepped down at the ends
                    DBlock(Ground, D(Pr.X, FMath::Min(Yi, Yo), WallTop), D(Pr.X + 90.f, FMath::Max(Yi, Yo), WallTop + 40.f), Brick);
                    DBlock(Ground, D(Pr.Y - 160.f, FMath::Min(Yi, Yo), WallTop), D(Pr.Y - 60.f, FMath::Max(Yi, Yo), WallTop + 25.f), Brick);
                }
            // the lane's stub between them, adrift, its setts and kerb, the rock under it
            DBlock(Ground, D(14700.f, 10950.f, -60.f), D(15000.f, 12050.f, CurbH), DaySetts);
            DBlock(Walls, D(14720.f, 10990.f, -900.f), D(14980.f, 12010.f, -60.f), Rock);
            // the site: an island of the old ground, its edges broken, the rock under it
            DBlock(Ground, D(SiteX0, SiteY0, -300.f), D(SiteX1, SiteY1, CurbH), Concrete);
            DBlock(Walls, D(SiteX0 + 40.f, SiteY0 + 40.f, -2600.f), D(SiteX1 - 40.f, SiteY1 - 40.f, -300.f), Rock);
            // hoarding round it but on the chasm's side (blue plywood on posts), a gate on the north
            for (const float Y : {SiteY0 + 15.f, SiteY1 - 15.f})
                for (float X = SiteX0 + 300.f; X < SiteX1 - 20.f; X += 244.f)
                {
                    if (Y > PartyY && X > 17800.f && X < 18300.f) continue;   // (the gate)
                    DBlock(Props, D(X, Y - 2.f, CurbH), D(FMath::Min(X + 242.f, SiteX1 - 15.f), Y + 2.f, CurbH + 240.f), Hoard);
                    DBar(Props, D(X, Y + (Y > PartyY ? 6.f : -6.f), CurbH), D(X, Y + (Y > PartyY ? 6.f : -6.f), CurbH + 245.f), 8.f, DK(DCard, .4f, .3f, .2f));
                }
            for (float Y = SiteY0 + 15.f; Y < SiteY1 - 20.f; Y += 244.f) DBlock(Props, D(SiteX1 - 17.f, Y, CurbH), D(SiteX1 - 13.f, FMath::Min(Y + 242.f, SiteY1 - 15.f), CurbH + 240.f), Hoard);

            // the steel frame: columns on a 6 m grid, beams round each floor, concrete decks on floors one to four, the top
            // floor decked only down its middle (bare beams north and south of it)
            constexpr float Fx0 = 16600.f, Fx1 = 18400.f, Fy0 = 10000.f, Fy1 = 13000.f, Fh = 400.f;
            constexpr int32 Floors = 5;
            const float TopF = CurbH + Fh * Floors;
            for (float X = Fx0; X <= Fx1 + 1.f; X += 600.f)
                for (float Y = Fy0; Y <= Fy1 + 1.f; Y += 600.f)
                    DBlock(Props, D(X - 15.f, Y - 15.f, CurbH), D(X + 15.f, Y + 15.f, TopF + 110.f), Steel);
            for (int32 K = 1; K <= Floors; ++K)
            {
                const float Z = CurbH + Fh * K;
                for (float Y = Fy0; Y <= Fy1 + 1.f; Y += 600.f) DBlock(Props, D(Fx0 - 12.f, Y - 10.f, Z - 60.f), D(Fx1 + 12.f, Y + 10.f, Z - 25.f), Steel);
                for (float X = Fx0; X <= Fx1 + 1.f; X += 600.f) DBlock(Props, D(X - 10.f, Fy0 - 12.f, Z - 60.f), D(X + 10.f, Fy1 + 12.f, Z - 25.f), Steel);
                if (K < Floors) DBlock(Props, D(Fx0 - 15.f, Fy0 - 15.f, Z - 25.f), D(Fx1 + 15.f, Fy1 + 15.f, Z), Concrete);
                else DBlock(Props, D(Fx0 - 15.f, 10600.f - 15.f, Z - 25.f), D(Fx1 + 15.f, 12400.f + 15.f, Z), Concrete);
                // edge-protection rails on the decked floors' north and south edges (the west has the scaffold, the east is open)
                if (K < Floors) for (const float Y : {Fy0 - 10.f, Fy1 + 10.f}) for (const float H : {50.f, 100.f}) DBar(Props, D(Fx0, Y, Z + H), D(Fx1, Y, Z + H), 4.f, Yellow);
            }
            // the bundles waiting on the top floor, a welder's screens
            DBlock(Props, D(17300.f, 12000.f, TopF), D(17700.f, 12150.f, TopF + 45.f), Steel);
            DBlock(Props, D(17000.f, 10700.f, TopF), D(17150.f, 10850.f, TopF + 90.f), DK(DPaint, .5f, .1f, .08f));
            // the scaffold up its west face to the top floor (its decks at the floors)
            {
                FFacade Fa; Fa.Face0 = D(Fx0, 10600.f, 0.f); Fa.Along = FVector(0, 1, 0); Fa.Out = FVector(-1, 0, 0); Fa.W = 1200.f;
                TArray<FEscapeStep>& Way = DayRoutes.AddDefaulted_GetRef();
                Scaffold(Fa, 0.f, Fa.W, TopF, Way);
                // across the top floor to the beam stub, out along it, the leap to the mast's landing, the ladder up the mast
                Way.Add({D(Fx0 + 200.f, 11200.f, TopF)});
                Way.Add({D(Fx1 - 320.f, PartyY, TopF)});
                FEscapeStep Leap; Leap.P = D(18730.f, PartyY, TopF); Leap.Move = 1; Leap.Edge = D(18525.f, PartyY, TopF);
                Way.Add(Leap);
                Way.Add({D(CraneMast.X, PartyY + 30.f, TopF)});
                Way.Add({D(CraneMast.X, PartyY - 64.5f, TopF), FVector(0, 1, 0), CurbH + 4235.f});
                Way.Add({D(CraneMast.X + 150.f, PartyY - 230.f, CurbH + 4235.f)});
            }
            // the beam stub out of the frame's east side toward the mast, and the gap
            DBlock(Props, D(Fx1, PartyY - 20.f, TopF - 35.f), D(18540.f, PartyY + 20.f, TopF), Steel);
            DBlock(Walls, D(Fx1, PartyY - 4.f, TopF - 60.f), D(18540.f, PartyY + 4.f, TopF - 35.f), Steel);

            // the tower crane: a yellow lattice mast 2 m square to the slewing deck at 42.5 m; its ladder up the inside of its
            // south face from a landing at the frame's top floor (below it the ladder is caged and locked); the deck, the cab,
            // the apex, the jib west over the frame and the counter-jib east with its weights; a red light at the top
            const float Mx = CraneMast.X, My = CraneMast.Y, Deck = CurbH + 4235.f, H = 100.f;
            for (const FVector2D C : {FVector2D(-H, -H), FVector2D(H, -H), FVector2D(H, H), FVector2D(-H, H)})
                DBlock(Props, D(Mx + C.X - 8.f, My + C.Y - 8.f, CurbH), D(Mx + C.X + 8.f, My + C.Y + 8.f, Deck), Yellow);
            DBlock(Props, D(Mx - 180.f, My - 180.f, CurbH), D(Mx + 180.f, My + 180.f, CurbH + 60.f), Concrete);   // its base
            for (float Z = CurbH + 60.f; Z < Deck - 150.f; Z += 300.f)
                for (int32 F = 0; F < 4; ++F)
                {
                    const FVector2D A = F == 0 ? FVector2D(-H, -H) : F == 1 ? FVector2D(H, -H) : F == 2 ? FVector2D(H, H) : FVector2D(-H, H);
                    const FVector2D B = F == 0 ? FVector2D(H, -H) : F == 1 ? FVector2D(H, H) : F == 2 ? FVector2D(-H, H) : FVector2D(-H, -H);
                    // (the west face left open at the landing for him to step in; the south face's top bay left open over the ladder)
                    if (F == 3 && Z > TopF - 300.f && Z < TopF + 200.f) continue;
                    if (F == 0 && Z > Deck - 400.f) continue;
                    DBar(Walls, D(Mx + A.X, My + A.Y, Z), D(Mx + B.X, My + B.Y, Z), 6.f, Yellow);
                    DBar(Walls, D(Mx + A.X, My + A.Y, Z), D(Mx + B.X, My + B.Y, Z + 300.f), 5.f, Yellow);
                }
            // the landing outside its west face at the top floor's level, and its floor inside
            DBlock(Props, D(18660.f, My - 80.f, TopF - 6.f), D(Mx - H, My + 80.f, TopF), Grate);
            DBlock(Props, D(Mx - H, My - H, TopF - 6.f), D(Mx + H, My + H, TopF), Grate);
            for (const float Sg : {-1.f, 1.f}) for (const float Hh : {50.f, 100.f}) DBar(Props, D(18660.f, My + Sg * 80.f, TopF + Hh), D(Mx - H, My + Sg * 80.f, TopF + Hh), 4.f, Yellow);
            // the lower ladder's cage and its locked gate (no way up from the ground)
            for (float Z = CurbH + 200.f; Z < TopF - 50.f; Z += 120.f) DBar(Walls, D(Mx - 40.f, My - H + 4.f, Z), D(Mx + 40.f, My - H + 4.f, Z), 3.f, Grate);
            DBlock(Props, D(Mx - H, My - H, CurbH + 60.f), D(Mx + H, My - H + 6.f, CurbH + 260.f), DK(DPaint, .7f, .12f, .08f));
            // the ladder up inside the south face, its rails 15 cm in from the face's line, from the landing's floor to the deck
            AddLadder(Walls, D(Mx, My - H + 35.5f, TopF), FVector(0, 1, 0), Deck, D(Mx, My - H - 60.f, Deck));
            // the slewing deck round the mast's top (grated, railed), the cab on its north, the apex, the jibs
            // (the ladder comes up through the deck: its hole over the ladder's line)
            DBlock(Props, D(Mx - 300.f, My - 260.f, Deck - 15.f), D(Mx - 45.f, My + 260.f, Deck), Grate);
            DBlock(Props, D(Mx + 45.f, My - 260.f, Deck - 15.f), D(Mx + 300.f, My + 260.f, Deck), Grate);
            DBlock(Props, D(Mx - 45.f, My - 260.f, Deck - 15.f), D(Mx + 45.f, My - 105.f, Deck), Grate);
            DBlock(Props, D(Mx - 45.f, My - 25.f, Deck - 15.f), D(Mx + 45.f, My + 260.f, Deck), Grate);
            DBlock(Walls, D(Mx - 110.f, My - 10.f, Deck - 140.f), D(Mx + 110.f, My + 110.f, Deck - 15.f), Yellow);   // the slewing ring's housing
            for (const float Sg : {-1.f, 1.f}) for (const float Hh : {55.f, 105.f})
            {
                DBar(Props, D(Mx - 300.f, My + Sg * 260.f, Deck + Hh), D(Mx + 300.f, My + Sg * 260.f, Deck + Hh), 4.f, Yellow);
                // (2026-12-12) the east rail parted over the counter-jib's walk
                if (Sg > 0.f) for (const FVector2D& Y : {FVector2D(-260.f, -80.f), FVector2D(80.f, 260.f)}) DBar(Props, D(Mx + 300.f, My + Y.X, Deck + Hh), D(Mx + 300.f, My + Y.Y, Deck + Hh), 4.f, Yellow);
                else DBar(Props, D(Mx + Sg * 300.f, My - 260.f, Deck + Hh), D(Mx + Sg * 300.f, My + 260.f, Deck + Hh), 4.f, Yellow);
            }
            DBlock(Props, D(Mx - 120.f, My + 120.f, Deck), D(Mx + 80.f, My + 250.f, Deck + 230.f), Yellow);   // the cab
            DBlock(Walls, D(Mx - 122.f, My + 150.f, Deck + 110.f), D(Mx + 82.f, My + 252.f, Deck + 210.f), DK(DWindow, .2f, .25f, .3f));
            for (const FVector2D C : {FVector2D(-70.f, -70.f), FVector2D(70.f, -70.f), FVector2D(70.f, 70.f), FVector2D(-70.f, 70.f)})
                DBar(Walls, D(Mx + C.X, My + C.Y, Deck), D(Mx + C.X * .2f, My + C.Y * .2f, Deck + 1100.f), 8.f, Yellow);   // the apex
            const float Jz = Deck + 160.f, JibEnd = 15400.f, CounterEnd = 20300.f;
            for (const float Sg : {-1.f, 1.f})
            {
                DBar(Walls, D(Mx - 100.f, My + Sg * 70.f, Jz), D(JibEnd, My + Sg * 70.f, Jz), 7.f, Yellow);
                DBar(Walls, D(Mx + 100.f, My + Sg * 90.f, Jz), D(CounterEnd, My + Sg * 90.f, Jz), 9.f, Yellow);
            }
            DBar(Walls, D(Mx - 100.f, My, Jz + 140.f), D(JibEnd + 80.f, My, Jz + 140.f), 7.f, Yellow);
            for (float X = Mx - 100.f; X > JibEnd + 100.f; X -= 200.f)
                for (const float Sg : {-1.f, 1.f})
                {
                    DBar(Walls, D(X, My + Sg * 70.f, Jz), D(X - 100.f, My, Jz + 140.f), 4.f, Yellow);
                    DBar(Walls, D(X - 100.f, My, Jz + 140.f), D(X - 200.f, My + Sg * 70.f, Jz), 4.f, Yellow);
                }
            for (float X = Mx - 100.f; X > JibEnd; X -= 200.f) DBar(Walls, D(X, My - 70.f, Jz), D(X, My + 70.f, Jz), 4.f, Yellow);
            // (2026-12-12, the user's D6 approach) the counter-jib's walk at the deck's level, railed, out over the Astral to its
            // end (open: the golden leaf's leap goes off it, east); its weights slung under it
            DBlock(Props, D(Mx + 300.f, My - 80.f, Deck - 15.f), D(CounterEnd, My + 80.f, Deck), Grate);
            for (const float Sg : {-1.f, 1.f}) for (const float Hh : {55.f, 105.f}) DBar(Props, D(Mx + 300.f, My + Sg * 80.f, Deck + Hh), D(CounterEnd - 10.f, My + Sg * 80.f, Deck + Hh), 4.f, Yellow);
            for (float X = Mx + 500.f; X < CounterEnd; X += 300.f) for (const float Sg : {-1.f, 1.f}) DBar(Props, D(X, My + Sg * 80.f, Deck), D(X, My + Sg * 80.f, Deck + 105.f), 4.f, Yellow);
            for (float X = Mx + 300.f; X < CounterEnd; X += 200.f) for (const float Sg : {-1.f, 1.f}) DBar(Walls, D(X, My + Sg * 80.f, Deck - 15.f), D(X + 100.f, My + Sg * 90.f, Jz), 4.f, Yellow);
            DBlock(Walls, D(CounterEnd - 400.f, My - 110.f, Deck - 275.f), D(CounterEnd - 20.f, My + 110.f, Deck - 15.f), Concrete);   // its weights
            for (const float Tx : {JibEnd + 400.f, 16900.f, CounterEnd - 200.f}) DBar(Walls, D(Mx, My, Deck + 1100.f), D(Tx, My, Jz + 140.f), 3.f, Grate);   // the pendants
            // the trolley out on the jib, the hoist rope down to a hook block lifting a bundle of beams over the frame
            const float Tx = 17300.f, HookZ = TopF + 700.f;
            DBlock(Walls, D(Tx - 50.f, My - 80.f, Jz - 40.f), D(Tx + 50.f, My + 80.f, Jz), Grate);
            for (const float Sg : {-1.f, 1.f}) DBar(Walls, D(Tx, My + Sg * 15.f, Jz - 40.f), D(Tx, My + Sg * 15.f, HookZ + 60.f), 2.f, DayIron);
            DBlock(Walls, D(Tx - 25.f, My - 30.f, HookZ), D(Tx + 25.f, My + 30.f, HookZ + 60.f), Yellow);
            for (const float Sg : {-1.f, 1.f}) DBar(Walls, D(Tx, My, HookZ), D(Tx + Sg * 180.f, My, HookZ - 160.f), 2.f, DayIron);
            DBlock(Walls, D(Tx - 300.f, My - 40.f, HookZ - 200.f), D(Tx + 300.f, My + 40.f, HookZ - 160.f), Steel);
            // the aircraft warning lights
            for (const FVector& Lt : {D(Mx, My, Deck + 1110.f), D(JibEnd + 20.f, My, Jz + 150.f), D(CounterEnd - 20.f, My, Jz + 20.f)})
            {
                DCan(Props, Lt, 9.f, 12.f, 8, DK(DGlow, .9f, .06f, .03f));
                AddColorLamp(Lt + FVector(0, 0, 20.f), FLinearColor(1.f, .08f, .04f), 8.f, 500.f);
            }
            ++Cranes;
            // the summit (CITY.md "High points"): the deck beside the cab, a lookout over the day city; a cigarette there
            {
                FCitySummit Sm; Sm.Key = TEXT("CityDayCrane"); Sm.Foot = D(Mx, My - H + 35.5f, TopF); Sm.Out = FVector(0, 1, 0); Sm.Top = Deck;
                Sm.Stand = D(Mx + 150.f, My - 180.f, Deck); Summits.Add(Sm);
            }
            // the ground: site cabins stacked two high with steps, a skip, pallets of blocks, a stack of beams, rebar,
            // a cement mixer, cones
            for (int32 K = 0; K < 2; ++K)
            {
                const float Z = CurbH + K * 260.f;
                DBlock(Props, D(16200.f, 13100.f, Z), D(16800.f, 13850.f, Z + 255.f), Cabin);
                for (float Y = 13200.f; Y < 13800.f; Y += 160.f) DBlock(Walls, D(16802.f, Y, Z + 110.f), D(16804.f, Y + 110.f, Z + 200.f), DK(DWindow, .2f, .25f, .3f));
            }
            DBlock(Props, D(18900.f, 9200.f, CurbH), D(19300.f, 9800.f, CurbH + 150.f), Yellow);   // the skip
            for (const FVector2D& Pl : {FVector2D(16300.f, 9300.f), FVector2D(16500.f, 9300.f), FVector2D(16300.f, 9520.f)})
                DBlock(Props, D(Pl.X, Pl.Y, CurbH), D(Pl.X + 160.f, Pl.Y + 160.f, CurbH + 110.f), DK(DStone, .6f, .58f, .54f));
            for (int32 K = 0; K < 4; ++K) DBlock(Props, D(17000.f, 9200.f + K * 40.f, CurbH + (K % 2) * 0.f), D(18200.f, 9230.f + K * 40.f, CurbH + 35.f + (K > 1 ? 35.f : 0.f)), Steel);
            for (int32 K = 0; K < 9; ++K) DBar(Props, D(18700.f, 13300.f + K * 9.f, CurbH + 4.f), D(19300.f, 13300.f + K * 9.f, CurbH + 4.f), 3.f, DK(DMetal, .35f, .18f, .08f));
            DCan(Props, D(19100.f, 12600.f, CurbH + 60.f), 70.f, 110.f, 12, DK(DPaint, .7f, .35f, .08f));
            for (const FVector2D& Cn : {FVector2D(16150.f, 11900.f), FVector2D(16150.f, 11100.f), FVector2D(18600.f, 9900.f)})
            {
                const FVector2D Cone[] = {{0.f, 70.f}, {6.f, 66.f}, {18.f, 6.f}, {24.f, 0.f}};
                Props.Lathe(D(Cn.X, Cn.Y, CurbH), Cone, 10, DK(DPaint, .85f, .3f, .04f));
            }
            // floodlights on masts at the site's corners (off by day: their heads only)
            for (const FVector2D& Fq : {FVector2D(SiteX0 + 150.f, SiteY0 + 150.f), FVector2D(SiteX1 - 150.f, SiteY1 - 150.f)})
            {
                DBar(Props, D(Fq.X, Fq.Y, CurbH), D(Fq.X, Fq.Y, CurbH + 900.f), 10.f, Grate);
                DBlock(Props, D(Fq.X - 50.f, Fq.Y - 15.f, CurbH + 900.f), D(Fq.X + 50.f, Fq.Y + 15.f, CurbH + 960.f), Grate);
            }
            // the party walls' way, from D4's lane across onto the site: a run-up in the lane by the north wall's line, the
            // first pair, the stub, the second pair
            {
                TArray<FEscapeStep>& Way = DayRoutes.AddDefaulted_GetRef();
                const float Wy = PartyY + PartyHalfGap - 32.f;
                Way.Add({D(13500.f, Wy, CurbH)});
                FEscapeStep A; A.Move = 2; A.Edge = D(14150.f, Wy, CurbH); A.P = D(14790.f, Wy, CurbH); Way.Add(A);
                Way.Add({D(14720.f, Wy, CurbH)});
                FEscapeStep B; B.Move = 2; B.Edge = D(14955.f, Wy, CurbH); B.P = D(15590.f, Wy, CurbH); Way.Add(B);
                Way.Add({D(15900.f, 11300.f, CurbH)});
            }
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
    BuildCollided(Walls, Solid, Ground, Props, Astral);
    BuildOverpass(Walls, Solid, Ground, Props, Astral);
    BuildInterchange(Walls, Solid, Ground, Props, Astral);   // (2026-12-18)
    BuildHeights(Walls, Solid, Ground, Props, Astral);
    DayLots = Lots - Lots0;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAY_BUILT lots=%d posts=%d trees=%d doors=%d planters=%d lamps=%d banners=%d arcades=%d scaffolds=%d links=%d routes=%d cranes=%d"), DayLots, Posts, DayTrees, Doors, Planters, Lamps.Num() - Lamps0, Banners, Arcades, Scaffolds, Links, DayRoutes.Num(), Cranes);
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
    if (FarSpire) FarSpire->SetVisibility(!bOn);   // (2026-12-13: by day the real one stands there, CityHeights.cpp)
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAYLIGHT day=%d"), bOn ? 1 : 0);
}

void ACitySetting::TickDay(float Dt)
{
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Chuck) return;
    const FVector P = Chuck->GetActorLocation();
    if (ClimbOutAt < 0.f && InCityDay(P) != bDay) SetDay(InCityDay(P));
    // (2026-12-13, CABIN.md) The tear's forest leads on to the cabin's: the old fir in it and the one at the head of the cabin's
    // drive are the same tree, a burnt passage through its foot. The cabin's region is built a piece a frame while he is in
    // the tear; halfway through the passage he is carried across into the other, walking on in the same dark. No fade.
    if (InCityD6(P))
    {
        const FVector D = CityLocal(P) - DayAt, Rel = D - TearFir();
        if (D.X > D6X1 - 300.f && FMath::Abs(D.Y - TearY) < 900.f && D.Z > -100.f && D.Z < 600.f) ACabinSetting::Ready(GetWorld());
        if (FMath::Abs(Rel.X) < 45.f && FMath::Abs(Rel.Y) < 70.f && Rel.Z > -20.f && Rel.Z < 170.f)
        {
            const FVector Over = CabinWorld(CabinFir()) - CityWorld(DayAt + TearFir());
            ACabinSetting::Enter(GetWorld()); Chuck->ShiftAcross(Over);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_FIR_THROUGH rel=%s gait=%s"), *Rel.ToCompactString(), Chuck->GetGaitName());
            return;
        }
    }
    // The climb out of the sewer (CITY.md "Day city layout"): up the short ladder under the lid he pushes it up; the view
    // goes dark a moment and he is out of the manhole on D1, beside it, in the day
    const float Now = GetWorld()->GetTimeSeconds();
    auto Fade = [Chuck](float From, float To, float Seconds)
    {
        if (auto* PC = Cast<APlayerController>(Chuck->GetController()))
            if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(From, To, Seconds, FLinearColor::Black, false, true);
    };
    // (2026-12-12, the user: "you should be able to climb back down the manhole into the sewer ... transitions to work like
    // modern 3d games") The manhole's chamber is built twice, alike (BuildManhole): in the sewer and under the open manhole on
    // D1. Below 1.5 m down the day's he is moved into the sewer's, at the same place on the same ladder; above 1 m down the
    // sewer's, into the day's. No fade: the walls round him and the camera are the same.
    (void)Now; (void)Fade;
    FVector Rel;
    const FVector Across = CityManholeSewer() - CityManholeDay();
    if (InCityManhole(P, true, &Rel) && Rel.Z < -150.f)
    {
        Chuck->ShiftAcross(Across);
        ++ClimbDowns;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_MANHOLE down rel=%s gait=%s"), *Rel.ToCompactString(), Chuck->GetGaitName());
    }
    else if (InCityManhole(P, false, &Rel) && Rel.Z > -100.f)
    {
        Chuck->ShiftAcross(-Across);
        ++ClimbOuts;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_MANHOLE up rel=%s gait=%s"), *Rel.ToCompactString(), Chuck->GetGaitName());
    }
    if (InCityDay(Chuck->GetActorLocation()) != bDay) SetDay(InCityDay(Chuck->GetActorLocation()));
}

// ======================================================================================================================
// (2026-12-12) D6, the collided street (CITY.md "D6"; the 2D game's City Day 6), first slice. The user chose the way in: the
// crane's golden leaf, picked up on its slewing deck, and a long leap off the counter-jib's end east across the Astral onto
// the roof of the torn north building, then down its fire escape to the street. Built here: the landing building, the street
// between two rows (its road broken into the Astral in places), Chult's ground come up through the asphalt with its ferns,
// rocks and a tree, Astral blocks smashed into the buildings and hanging over the street. The raptors, the businessmen they
// chase, the dinosaur, the police and the portal come next.
// ======================================================================================================================
void ACitySetting::BuildCollided(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Astral)
{
    FRandomStream R(1213);
    auto D = [](float X, float Y, float Z) { return DayLocal(X, Y, Z); };
    const float SY0 = D6RoadY0 - D6Walk, NY1 = D6RoadY1 + D6Walk, SRow0 = SY0 - D6RowDepth;
    // where the street is broken: two breaches into the Astral, and Chult's patch (its own ground, below)
    struct FRect { float X0, Y0, X1, Y1; };
    const FRect Breaches[] = {{25900.f, 9150.f, 27300.f, 10300.f}, {32600.f, SY0, 34000.f, 9800.f}};
    const FRect Chult = {28300.f, SY0, 31300.f, D6RoadY1 + 200.f};
    TArray<FRect> Cuts(Breaches, UE_ARRAY_COUNT(Breaches)); Cuts.Add(Chult);
    // a rectangle less the cuts, as blocks (split along X at the cuts' edges, then along Y round those in each strip)
    auto Paved = [&](FMapSurf& S, const FRect& Rc, float Z0, float Z1, const FColor& Col)
    {
        TArray<float> Xs = {Rc.X0, Rc.X1};
        for (const FRect& C : Cuts) for (const float X : {C.X0, C.X1}) if (X > Rc.X0 && X < Rc.X1) Xs.AddUnique(X);
        Xs.Sort();
        for (int32 I = 0; I + 1 < Xs.Num(); ++I)
        {
            const float Xa = Xs[I], Xb = Xs[I + 1], Xm = (Xa + Xb) * .5f;
            TArray<FVector2D> Spans = {FVector2D(Rc.Y0, Rc.Y1)};
            for (const FRect& C : Cuts)
            {
                if (Xm < C.X0 || Xm > C.X1) continue;
                TArray<FVector2D> Next;
                for (const FVector2D& Sp : Spans)
                {
                    if (C.Y1 <= Sp.X || C.Y0 >= Sp.Y) { Next.Add(Sp); continue; }
                    if (C.Y0 > Sp.X) Next.Add(FVector2D(Sp.X, C.Y0));
                    if (C.Y1 < Sp.Y) Next.Add(FVector2D(C.Y1, Sp.Y));
                }
                Spans = Next;
            }
            for (const FVector2D& Sp : Spans) if (Sp.Y - Sp.X > 1.f) DBlock(S, D(Xa, Sp.X, Z0), D(Xb, Sp.Y, Z1), Col);
        }
    };
    // ---- the ground: road, curbs, sidewalks (the street's west end open on the Astral toward the building site)
    Paved(Ground, {D6X0, D6RoadY0, D6X1, D6RoadY1}, -300.f, 0.f, DayAsphalt);
    for (const float Sd : {-1.f, 1.f})
    {
        const float Yc = Sd < 0 ? D6RoadY0 : D6RoadY1;
        Paved(Ground, {D6X0, FMath::Min(Yc, Yc + Sd * CurbW), D6X1, FMath::Max(Yc, Yc + Sd * CurbW)}, -300.f, CurbH, DayCurb);
        Paved(Ground, {D6X0, Sd < 0 ? SY0 : D6RoadY1 + CurbW, D6X1, Sd < 0 ? D6RoadY0 - CurbW : NY1}, -300.f, CurbH, DaySlab);
    }
    for (float X = D6X0 + 300.f; X < D6X1 - 300.f; X += 900.f)
        if (!Cuts.ContainsByPredicate([&](const FRect& C) { return X + 450.f > C.X0 - 60.f && X < C.X1 + 60.f && C.Y1 > (D6RoadY0 + D6RoadY1) * .5f && C.Y0 < (D6RoadY0 + D6RoadY1) * .5f; }))
        DBlock(Ground, D(X, (D6RoadY0 + D6RoadY1) * .5f - 6.f, 0.f), D(X + 450.f, (D6RoadY0 + D6RoadY1) * .5f + 6.f, .5f), DayLine);
    // the breaches' broken lips, and the Astral under them
    for (const FRect& B : Breaches)
    {
        for (float X = B.X0 + 40.f; X < B.X1; X += 110.f) for (const float Y : {B.Y0, B.Y1}) DBlock(Props, D(X - 35.f, Y - 20.f, -60.f + R.FRandRange(0.f, 40.f)), D(X + 35.f, Y + 20.f, R.FRandRange(-30.f, 10.f)), DayAsphalt);
        // (its torn sides down to the Astral filling it from 6 m down, so the hole never opens on the void under the street)
        DBlock(Walls, D(B.X0 - 20.f, B.Y0 - 20.f, -600.f), D(B.X0, B.Y1 + 20.f, -1.f), DayDark); DBlock(Walls, D(B.X1, B.Y0 - 20.f, -600.f), D(B.X1 + 20.f, B.Y1 + 20.f, -1.f), DayDark);
        DBlock(Walls, D(B.X0, B.Y0 - 20.f, -600.f), D(B.X1, B.Y0, -1.f), DayDark); DBlock(Walls, D(B.X0, B.Y1, -600.f), D(B.X1, B.Y1 + 20.f, -1.f), DayDark);
        Astral.Box(D((B.X0 + B.X1) * .5f, (B.Y0 + B.Y1) * .5f, -900.f), FVector((B.X1 - B.X0) * .5f, (B.Y1 - B.Y0) * .5f, 300.f), 0.f, DayAstral);
        // (2026-12-13, the user: "between crane and chult ground there's a big empty gray space, fill this in with astral sea")
        // the Astral sea up in it as round the city's other breaks: blocks just under the lip, sinking toward the middle
        for (float X = B.X0 + 150.f; X < B.X1; X += 300.f) for (float Y = B.Y0 + 150.f; Y < B.Y1; Y += 300.f)
        {
            const float Dist = FMath::Min(FMath::Min(X - B.X0, B.X1 - X), FMath::Min(Y - B.Y0, B.Y1 - Y));
            const float Top = R.FRandRange(-90.f, -30.f) - FMath::Max(0.f, Dist - 150.f) * .35f;
            Astral.Box(D(X + R.FRandRange(-30.f, 30.f), Y + R.FRandRange(-30.f, 30.f), Top - 300.f), FVector(150.f, 150.f, 300.f), R.FRandRange(-8.f, 8.f), DayAstral);
        }
        const FVector Rim[] = {D(B.X0 + 8.f, B.Y0 + 8.f, -25.f), D(B.X1 - 8.f, B.Y0 + 8.f, -25.f), D(B.X1 - 8.f, B.Y1 - 8.f, -25.f), D(B.X0 + 8.f, B.Y1 - 8.f, -25.f)};
        OilVeil(Rim, 120.f, true, B.X0 * .01f);
    }

    // ---- the rows: the landing building (north, the street's west end: brick, six floors, a fire escape down its front to
    // the sidewalk), towers east of it; towers along the south
    {
        FCityLot L;
        L.Min = FVector2D(DayAt.X + D6X0, DayAt.Y + NY1); L.Max = FVector2D(DayAt.X + D6LandX1, DayAt.Y + D6LandY1);
        L.Front = 3; L.Style = 0; L.bInner = false; L.bFireEscape = true; L.bLadder = false; L.bShops = true; L.bBareRoof = true;
        L.Rows = 6; L.Floor = 335.f; L.H = D6LandH;
        const int32 Esc0 = EscapeRoutes.Num();
        BuildLot(Walls, Solid, L, R);
        // its fire escape's way up is a day route (the trial drives every one)
        while (EscapeRoutes.Num() > Esc0) { DayRoutes.Add(EscapeRoutes.Last()); EscapeRoutes.Pop(); }
    }
    for (const FRect& Row : {FRect{D6LandX1, NY1, D6X1, NY1 + D6RowDepth}, FRect{D6X0, SRow0, D6X1, SY0}})
    {
        const bool bNorth = Row.Y0 > D6RoadY1;
        float A = Row.X0;
        while (Row.X1 - A > 1.f)
        {
            float Wd = R.FRandRange(1800.f, 3200.f);
            if (Row.X1 - (A + Wd) < 1800.f) Wd = Row.X1 - A;
            FCityLot L;
            L.Min = FVector2D(DayAt.X + A, DayAt.Y + Row.Y0); L.Max = FVector2D(DayAt.X + A + Wd, DayAt.Y + Row.Y1);
            L.Front = bNorth ? 3 : 2; L.Style = 3; L.bInner = false; L.bFireEscape = false; L.bLadder = false; L.bShops = true;
            L.Rows = R.RandRange(8, 18); L.Floor = R.FRandRange(370.f, 410.f); L.H = 480.f + L.Rows * L.Floor + 110.f;
            BuildLot(Walls, Solid, L, R);
            A += Wd;
        }
    }
    // the rows' foundations where the Astral has the ground from round them
    for (const FRect& F : {FRect{D6X0, NY1, D6X1, NY1 + D6RowDepth}, FRect{D6X0, SRow0, D6X1, SY0}})
    {
        DBlock(Walls, D(F.X0, F.Y0, -2600.f), D(F.X1, F.Y1, 0.f), DayDark);
        DBlock(Solid, D(F.X0, F.Y0, -2600.f), D(F.X1, F.Y1, 0.f), DayDark);
    }

    // ---- the Astral come into the street (the 2D game's "street-view Astral Sea blocks"): blocks smashed into the landing
    // building's front and roof edge, and into the towers; a few hanging over the road (no collision: the Astral's)
    // (2026-12-13, the user: "I want all of the sky astral blocks to have it") each with the oil veil standing up off its top
    // edge and hanging from its bottom one
    int32 SkyBlocks = 0;
    auto SkyBlock = [&](const FVector& C, const FVector& H, float Yaw, bool bFloating = false)
    {
        Astral.Box(C, H, Yaw, DayAstral);
        // (2026-12-14, the user) the floating ones are a fall hazard: into one is into the Astral. Only those hanging over the road;
        // the ones smashed into the fronts and towers stand in climbable walls (the package's D4 ladder route ran into one)
        if (bFloating) CityAddFloatingAstral(C, H, Yaw);
        const FQuat Q(FRotator(0.f, Yaw, 0.f));
        for (const float Sz : {1.f, -1.f})
        {
            const FVector Ring[] = {C + Q.RotateVector(FVector(-H.X - 4.f, -H.Y - 4.f, Sz * H.Z)), C + Q.RotateVector(FVector(H.X + 4.f, -H.Y - 4.f, Sz * H.Z)),
                                    C + Q.RotateVector(FVector(H.X + 4.f, H.Y + 4.f, Sz * H.Z)), C + Q.RotateVector(FVector(-H.X - 4.f, H.Y + 4.f, Sz * H.Z))};
            OilVeil(Ring, Sz * FMath::Clamp(static_cast<float>(H.Z) * .7f, 55.f, 120.f), true, static_cast<float>(C.X) * .013f + Sz);
        }
        ++SkyBlocks;
    };
    for (int32 I = 0; I < 9; ++I)
    {
        const float X = R.FRandRange(D6X0 + 300.f, D6LandX1 - 300.f), Z = R.FRandRange(900.f, D6LandH + 100.f);
        SkyBlock(D(X, NY1 + R.FRandRange(-60.f, 120.f), Z), FVector(R.FRandRange(80.f, 170.f), R.FRandRange(80.f, 170.f), R.FRandRange(80.f, 160.f)), R.FRandRange(0.f, 40.f));
    }
    for (int32 I = 0; I < 26; ++I)
    {
        const bool bNorth = R.FRand() < .5f;
        const float X = R.FRandRange(D6LandX1 + 200.f, D6X1 - 200.f), Z = R.FRandRange(500.f, 3500.f);
        SkyBlock(D(X, bNorth ? NY1 + R.FRandRange(-80.f, 150.f) : SY0 - R.FRandRange(-80.f, 150.f), Z), FVector(R.FRandRange(90.f, 220.f), R.FRandRange(90.f, 220.f), R.FRandRange(90.f, 200.f)), R.FRandRange(0.f, 40.f));
    }
    for (int32 I = 0; I < 7; ++I)
        SkyBlock(D(R.FRandRange(D6X0 + 1500.f, D6X1 - 500.f), R.FRandRange(D6RoadY0 + 200.f, D6RoadY1 - 200.f), R.FRandRange(700.f, 1600.f)), FVector(R.FRandRange(70.f, 140.f), R.FRandRange(70.f, 140.f), R.FRandRange(60.f, 120.f)), R.FRandRange(0.f, 90.f), true);

    // ---- Chult come up through the street: the asphalt heaved up in slabs round a mound of its red-brown ground, with its
    // ferns, mossy rocks and a tree (Chult's own meshes and its cliff material)
    {
        FMapSurf Soil;
        const int32 NX = 20, NY = 14;
        auto Hz = [&](float U, float V) { const float Rx = FMath::Abs(U * 2.f - 1.f), Ry = FMath::Abs(V * 2.f - 1.f); const float E = 1.f - FMath::Max(Rx, Ry); return -20.f + 160.f * FMath::SmoothStep(0.f, .6f, E) + 25.f * FMath::Sin(U * 13.f) * FMath::Sin(V * 9.f) * E; };
        auto P = [&](int32 I, int32 J) { const float U = float(I) / NX, V = float(J) / NY; return D(FMath::Lerp(Chult.X0, Chult.X1, U), FMath::Lerp(Chult.Y0, Chult.Y1, V), Hz(U, V)); };
        const FColor Earth = FColor(255, 255, 255, 255);
        for (int32 I = 0; I < NX; ++I) for (int32 J = 0; J < NY; ++J)
        {
            const FVector A = P(I, J), B = P(I + 1, J), C = P(I + 1, J + 1), E = P(I, J + 1);
            const FVector N = FVector::CrossProduct(C - A, E - B).GetSafeNormal();
            Soil.Face(A, B, C, E, N.Z < 0.f ? -N : N, Earth);
        }
        // its skirt down to the depth (no gap under its edges)
        for (int32 I = 0; I < NX; ++I) for (const int32 J : {0, NY})
            Soil.Face(P(I, J), P(I + 1, J), P(I + 1, J) - FVector(0, 0, 400.f), P(I, J) - FVector(0, 0, 400.f), FVector(0, J == 0 ? -1.f : 1.f, 0), Earth);
        for (int32 J = 0; J < NY; ++J) for (const int32 I : {0, NX})
            Soil.Face(P(I, J), P(I, J + 1), P(I, J + 1) - FVector(0, 0, 400.f), P(I, J) - FVector(0, 0, 400.f), FVector(I == 0 ? -1.f : 1.f, 0, 0), Earth);
        // (2026-12-13, the user) the oil veil all round where Chult's ground meets the street
        {
            TArray<FVector> Edge;
            for (int32 I = 0; I < NX; ++I) Edge.Add(P(I, 0) + FVector(0, 0, 4.f));
            for (int32 J = 0; J < NY; ++J) Edge.Add(P(NX, J) + FVector(0, 0, 4.f));
            for (int32 I = NX; I > 0; --I) Edge.Add(P(I, NY) + FVector(0, 0, 4.f));
            for (int32 J = NY; J > 0; --J) Edge.Add(P(0, J) + FVector(0, 0, 4.f));
            for (FVector& E : Edge) E.Z = FMath::Max(E.Z, static_cast<double>(DayAt.Z + 2.f));
            OilVeil(Edge, 150.f, true, 3.7f);
        }
        if (UProceduralMeshComponent* M = Emit(TEXT("CityCollidedChultGround"), Soil, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Cutscenes/FallToChult/M_FallGround.M_FallGround")), true, true)) (void)M;   // (the jungle floor of the fall into Chult)
        // the heaved asphalt round it: slabs tipped up at its edges (as blocks stood on end, leaning by their height)
        for (float X = Chult.X0 + 120.f; X < Chult.X1; X += 260.f) for (const float Y : {Chult.Y0 + 40.f, Chult.Y1 - 40.f})
            if (Y > D6RoadY0 - 40.f) DBlock(Props, D(X - 110.f + R.FRandRange(-20.f, 20.f), Y - 40.f, -40.f), D(X + 110.f, Y + 40.f, R.FRandRange(30.f, 110.f)), DayAsphalt);
        // ferns, rocks and a tree
        auto Mesh = [&](const TCHAR* Path, const FVector& At, float Yaw, float Scale, bool bCollide)
        {
            UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, Path);
            if (!SM) { ++Missing; return; }
            auto* C = NewObject<UStaticMeshComponent>(this);
            C->SetStaticMesh(SM); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable);
            C->SetRelativeLocationAndRotation(At, FRotator(0, Yaw, 0)); C->SetRelativeScale3D(FVector(Scale));
            C->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
            C->RegisterComponent();
        };
        auto GroundAt = [&](float X, float Y) { return Hz((X - Chult.X0) / (Chult.X1 - Chult.X0), (Y - Chult.Y0) / (Chult.Y1 - Chult.Y0)); };
        // (as the Chult canyon's planting: ferns, elephant ears and shrubs, with a palm)
        for (int32 I = 0; I < 46; ++I)
        {
            const float X = R.FRandRange(Chult.X0 + 150.f, Chult.X1 - 150.f), Y = R.FRandRange(Chult.Y0 + 120.f, Chult.Y1 - 120.f);
            const int32 Type = I % 6;
            const FString Path = Type < 4 ? FString::Printf(TEXT("/Game/Art/ChultNature/SM_ChultFern%d.SM_ChultFern%d"), Type, Type) : Type == 4 ? FString(TEXT("/Game/Art/Cutscenes/FallToChult/SM_FallElephantEar.SM_FallElephantEar")) : FString(TEXT("/Game/Art/Cutscenes/FallToChult/SM_FallShrub.SM_FallShrub"));
            Mesh(*Path, D(X, Y, GroundAt(X, Y) - 4.f), R.FRandRange(0.f, 360.f), R.FRandRange(1.4f, 2.4f) * (Type < 4 ? 1.f : .6f), false);
        }
        Mesh(TEXT("/Game/Art/Cutscenes/FallToChult/SM_FallPalm.SM_FallPalm"), D(Chult.X0 + 700.f, Chult.Y0 + 500.f, GroundAt(Chult.X0 + 700.f, Chult.Y0 + 500.f) - 20.f), 120.f, .8f, false);
        for (int32 I = 0; I < 5; ++I)
        {
            const float X = R.FRandRange(Chult.X0 + 300.f, Chult.X1 - 300.f), Y = R.FRandRange(Chult.Y0 + 250.f, Chult.Y1 - 250.f);
            Mesh(*FString::Printf(TEXT("/Game/Art/ChultNature/SM_ChultRock%d.SM_ChultRock%d"), I, I), D(X, Y, GroundAt(X, Y) - 20.f), R.FRandRange(0.f, 360.f), R.FRandRange(.6f, 1.f), true);
        }
        Mesh(TEXT("/Game/Art/ChultNature/SM_ChultIslandTree.SM_ChultIslandTree"), D((Chult.X0 + Chult.X1) * .5f + 200.f, (Chult.Y0 + Chult.Y1) * .5f, GroundAt((Chult.X0 + Chult.X1) * .5f + 200.f, (Chult.Y0 + Chult.Y1) * .5f) - 30.f), 30.f, .5f, false);
        Mesh(TEXT("/Game/Art/ChultNature/SM_ChultIslandTrunkCollision.SM_ChultIslandTrunkCollision"), D((Chult.X0 + Chult.X1) * .5f + 200.f, (Chult.Y0 + Chult.Y1) * .5f, GroundAt((Chult.X0 + Chult.X1) * .5f + 200.f, (Chult.Y0 + Chult.Y1) * .5f) - 30.f), 30.f, .5f, true);
    }

    BuildTear(Walls, Solid, Ground, Props, Astral, R);

    // ---- the crossing: the run out along the counter-jib and the leap (TickCraneLeap), for the trial
    CraneLeapRoute.Reset();
    {
        FEscapeStep A; A.P = D(CraneMast.X + 360.f, CraneMast.Y, CraneDeckZ); CraneLeapRoute.Add(A);
        FEscapeStep B; B.Move = 1; B.Edge = D(CraneJibEnd - 40.f, CraneMast.Y, CraneDeckZ); B.P = D(D6X0 + 800.f, CraneMast.Y, D6LandH); CraneLeapRoute.Add(B);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_COLLIDED_BUILT breaches=%d chult=1 landing_roof=%.0f jib_end=%.0f sky_blocks=%d"), int32(UE_ARRAY_COUNT(Breaches)), D6LandH, CraneJibEnd, SkyBlocks);
}

void ACitySetting::TickCraneLeap(float Dt)
{
    UWorld* World = GetWorld();
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
    // the leaf on the deck by the counter-jib's walk; another 2 s after he has none and none is lit
    const bool bLeafThere = CraneLeaf.IsValid() && CraneLeaf->IsGoldenAvailable();
    if (!bLeafThere && !(Chuck && Chuck->IsStaminaLocked()))
    {
        if ((CraneLeafWait += Dt) > 2.f)
        {
            CraneLeafWait = 0.f;
            CraneLeaf = ACigarettePickup::SpawnGolden(World, CityWorld(DayLocal(CraneMast.X + 220.f, CraneMast.Y, CraneDeckZ + 2.f)));
            ++CraneLeaves;
        }
    }
    else CraneLeafWait = 0.f;
    if (!Chuck) return;
    auto* M = Chuck->GetCharacterMovement();
    const FVector L = CityLocal(Chuck->GetActorLocation()) - DayAt;
    const float Feet = static_cast<float>(L.Z) - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const bool bGround = M->IsMovingOnGround();
    const bool bFree = !bGround && FCString::Strcmp(Chuck->GetGaitName(), TEXT("Air")) == 0;
    // off the counter-jib's end on the golden leaf, heading east (a running jump, a sprint leap or a step off): the long leap
    if (bCraneOnJib && bFree && !bCraneLeaping && L.X > CraneJibEnd - 250.f && L.X < CraneJibEnd + 200.f && Feet > CraneDeckZ - 80.f)
    {
        const FVector H(M->Velocity.X, M->Velocity.Y, 0.f);
        const bool bGo = Chuck->IsStaminaLocked() && M->Velocity.Z > -150.f && H.Size() > 120.f && H.GetSafeNormal().X > .6f;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CRANE_TAKEOFF go=%d locked=%d at=%s v=%s"), bGo, Chuck->IsStaminaLocked(), *L.ToCompactString(), *M->Velocity.ToCompactString());
        if (bGo) { M->Velocity = H.GetSafeNormal() * CraneLeapForward + FVector(0, 0, CraneLeapUp); bCraneLeaping = true; ++CraneLeaps; }
        bCraneOnJib = false;
    }
    if (bGround || Chuck->IsOnLadder() || Chuck->IsHanging())
        bCraneOnJib = bGround && L.X > CraneMast.X + 300.f && L.X < CraneJibEnd && FMath::Abs(L.Y - CraneMast.Y) < 90.f && FMath::Abs(Feet - CraneDeckZ) < 40.f;
    if (!bCraneLeaping) return;
    if (bGround || Chuck->IsOnLadder() || Chuck->IsHanging() || Chuck->IsAstral() || L.Z < -2000.f)
    {
        bCraneLeaping = false;
        const bool bRoof = bGround && L.X > D6X0 && L.X < D6LandX1 && Feet > D6LandH - 60.f;
        if (bRoof) { ++CraneLandings; M->Velocity = FVector(M->Velocity.X, M->Velocity.Y, 0.f).GetClampedToMaxSize(40.f); }
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CRANE_LEAP_END roof=%d at=%s"), bRoof, *L.ToCompactString());
        return;
    }
    // drawn gently onto the roof when aimed near it (the ship's foremast leap's way): the horizontal speed eased toward
    // what lands 10 m in from its west edge
    const float G = -static_cast<float>(M->GetGravityZ());
    const FVector Target(D6X0 + 1000.f, FMath::Clamp(static_cast<float>(L.Y), D6RoadY1 + D6Walk + 400.f, D6LandY1 - 400.f), D6LandH + 36.65f);
    const float Vz = static_cast<float>(M->Velocity.Z), Drop = static_cast<float>(L.Z - Target.Z);
    const float Disc = Vz * Vz + 2.f * G * Drop;
    if (G <= 0.f || Disc < 0.f || L.X > Target.X - 100.f) return;
    const float T = (Vz + FMath::Sqrt(Disc)) / G;
    if (T < .08f) return;
    const FVector Want = FVector(Target.X - L.X, Target.Y - L.Y, 0.f) / T;
    const FVector H(M->Velocity.X, M->Velocity.Y, 0.f);
    const float Cos = static_cast<float>(FVector::DotProduct(H.GetSafeNormal(), Want.GetSafeNormal()));
    if (Cos < FMath::Cos(FMath::DegreesToRadians(25.f)) || Want.Size() > H.Size() * 1.5f || Want.Size() < H.Size() * .55f) return;
    const FVector NewH = FMath::Lerp(H, Want, FMath::Min(1.f, 4.f * Dt));
    M->Velocity = FVector(NewH.X, NewH.Y, M->Velocity.Z);
}

// (2026-12-13, the user: "take our faint vertical transparentish oil slick like in the pantry and add it around the edges of
// the chult ground in the city ... any time land from another world is collided into a world there's this oil slick around
// its boundaries"; and round all the Astral's blocks in the sky, some of its ground) The pantry's upright veil (DockPantry.cpp
// OilRim) along a line: a ribbon rising Height from it (hanging, if Height < 0), waving a little out from it, in pieces about
// 6.5 m long (the material's film is drawn to that size, its ends faded: the pieces overlap so no seam shows), two-sided.
void ACitySetting::OilVeil(TArrayView<const FVector> Line, float Height, bool bClosed, float Seed)
{
    if (!DayOil || Line.Num() < 2) return;
    FMapSurf& S = *DayOil;
    TArray<FVector> P(Line.GetData(), Line.Num());
    if (bClosed) P.Add(Line[0]);
    TArray<float> Acc = {0.f};
    for (int32 I = 1; I < P.Num(); ++I) Acc.Add(Acc.Last() + static_cast<float>(FVector::Dist2D(P[I], P[I - 1])));
    const float Total = Acc.Last();
    if (Total < 10.f) return;
    auto At = [&](float Dd, FVector& Dir)
    {
        Dd = bClosed ? FMath::Fmod(Dd + Total * 4.f, Total) : FMath::Clamp(Dd, 0.f, Total);
        int32 I = 0;
        while (I + 2 < Acc.Num() && Acc[I + 1] < Dd) ++I;
        Dir = (P[I + 1] - P[I]).GetSafeNormal2D();
        return FMath::Lerp(P[I], P[I + 1], FMath::Clamp((Dd - Acc[I]) / FMath::Max(Acc[I + 1] - Acc[I], 1.f), 0.f, 1.f));
    };
    const int32 Pieces = FMath::Max(1, FMath::RoundToInt(Total / 650.f));
    const float Len = Total / Pieces, Over = FMath::Min(140.f, Len * .22f), Hh = FMath::Abs(Height), Sg = Height < 0.f ? -1.f : 1.f;
    constexpr int32 Levels = 5;
    for (int32 K = 0; K < Pieces; ++K)
    {
        float D0 = K * Len - Over, D1 = (K + 1) * Len + Over;
        if (!bClosed) { D0 = FMath::Max(D0, 0.f); D1 = FMath::Min(D1, Total); }
        const int32 Steps = FMath::Max(4, FMath::CeilToInt((D1 - D0) / 65.f));
        const int32 Base = S.V.Num();
        for (int32 I = 0; I <= Steps; ++I)
        {
            const float U = float(I) / Steps;
            FVector Dir; const FVector Q = At(FMath::Lerp(D0, D1, U), Dir);
            const FVector Side = FVector::CrossProduct(Dir, FVector::UpVector);
            const float Tall = Hh * (.8f + .2f * FMath::Sin(U * 2.f * PI * 2.f + Seed + K * 1.3f));
            for (int32 J = 0; J <= Levels; ++J)
            {
                const float H = float(J) / Levels;
                const FVector Off = Side * (H * H * 9.f * FMath::Sin(U * 2.f * PI * 3.f + Seed * 1.7f + K));
                S.Vert(Q + Off + FVector(0, 0, Sg * (2.f + H * Tall)), Side, FVector2D(U, H), FColor::White);
            }
        }
        for (int32 I = 0; I < Steps; ++I) for (int32 J = 0; J < Levels; ++J)
        {
            const int32 A = Base + I * (Levels + 1) + J, B = A + Levels + 1;
            S.Quad(A, A + 1, B + 1, B); S.Quad(A, B, B + 1, A + 1);
        }
    }
    ++OilVeils;
}

// ======================================================================================================================
// D6 slice 4 (Claude, 2026-12-13): the tear out. CITY.md: "a ragged tear where the two worlds' edges grind together: street
// and jungle torn and folded into each other at its rim, chunks of asphalt and earth hanging and turning in it, the forest
// beyond seen through it, uneven light and wind spilling out. No ring, frame, runes or magic glow." An Astral mass stands
// across the street's east end (as the sky's blocks, its veil off its top); its west face is torn open from the road up, the
// asphalt and Chult's earth folded back round the rim; inside, the Douglas fir forest at night: needle floor, firs, a dark
// sky with a few stars, cool light. The pocket is a placeholder: the forest region has no approved plan. The turning chunks
// and the wind are ACityCarnage's (CityCarnage.cpp).
// ======================================================================================================================
void ACitySetting::BuildTear(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Astral, FRandomStream& R)
{
    auto D = [](float X, float Y, float Z) { return DayLocal(X, Y, Z); };
    const float X0 = D6X1, X1 = D6X1 + TearDeep, Y0 = D6RoadY0 - 100.f, Y1 = D6RoadY1 + 100.f, Zb = -300.f, Zt = TearRoof, Th = 60.f;
    const FColor Night = DK(DCard, .012f, .014f, .02f), Torn = DK(DStone, .1f, .085f, .075f), Needles = DK(DCard, .07f, .05f, .035f);
    const FColor NightSky = DK(DPaint, .006f, .009f, .022f), Star = DK(DGlow, .55f, .6f, .75f), Bark = DK(DCard, .09f, .06f, .045f);
    const FColor Fir[] = {DK(DCard, .022f, .05f, .032f), DK(DCard, .018f, .042f, .03f), DK(DCard, .03f, .058f, .036f)};
    const FColor Earth = DK(DCard, .2f, .09f, .05f);
    // ---- the opening: ragged, from the road up, wider low, pinched toward its top and torn off to one side
    TArray<FVector2D> Hole;   // (Y, Z), round from the ground's right end anticlockwise seen from the street
    {
        constexpr int32 N = 34;
        for (int32 I = 0; I <= N; ++I)
        {
            const float U = float(I) / N;                      // 0 right foot, .5 top, 1 left foot
            const float A = U * PI;
            const float Up = FMath::Sin(A);
            float Y = TearY + (U < .5f ? 1.f : -1.f) * FMath::Abs(FMath::Cos(A)) * (TearHalfW + 40.f * (1.f - Up)) * (U < .5f ? 1.05f : .95f);
            float Z = TearH * FMath::Pow(Up, .8f);
            // the rim's tears: jags in and out, the top tipped toward the north
            const float Jag = (I % 2 ? 1.f : -.6f) * R.FRandRange(12.f, 46.f) * Up;
            Y += Jag * FMath::Cos(A) + 120.f * Up * Up * Up;
            Z += Jag * .6f * Up;
            if (I == 0 || I == N) Z = -40.f;
            Hole.Add(FVector2D(Y, Z));
        }
    }
    const FVector2D Mid(TearY + 30.f, TearH * .42f);
    // the face round it: from each rim point out to the face's edge along the line from the opening's middle
    auto Edge = [&](const FVector2D& P)
    {
        const FVector2D Dd = (P - Mid).GetSafeNormal();
        float T = 1e9f;
        if (Dd.X > 1e-4f) T = FMath::Min(T, (Y1 - Mid.X) / Dd.X); if (Dd.X < -1e-4f) T = FMath::Min(T, (Y0 - Mid.X) / Dd.X);
        if (Dd.Y > 1e-4f) T = FMath::Min(T, (Zt - Mid.Y) / Dd.Y); if (Dd.Y < -1e-4f) T = FMath::Min(T, (Zb - Mid.Y) / Dd.Y);
        return Mid + Dd * T;
    };
    auto Ring = [&](FMapSurf& S, float X, const FVector& Nn, const FColor& Col)
    {
        for (int32 I = 0; I + 1 < Hole.Num(); ++I)
        {
            const FVector2D A = Hole[I], B = Hole[I + 1], Ea = Edge(A), Eb = Edge(B);
            S.Face(D(X, A.X, A.Y), D(X, B.X, B.Y), D(X, Eb.X, Eb.Y), D(X, Ea.X, Ea.Y), Nn, Col);
        }
        // under the opening's foot: the face down from the road to the mass's bottom
        S.Face(D(X, Hole.Last().X, Hole.Last().Y), D(X, Hole[0].X, Hole[0].Y), D(X, Edge(Hole[0]).X, Edge(Hole[0]).Y), D(X, Edge(Hole.Last()).X, Edge(Hole.Last()).Y), Nn, Col);
        // the corners the fan misses
        for (const FVector2D& C : {FVector2D(Y0, Zb), FVector2D(Y1, Zb), FVector2D(Y0, Zt), FVector2D(Y1, Zt)})
        {
            int32 Best = 0; float BestD = 1e12f;
            for (int32 I = 0; I < Hole.Num(); ++I) { const float Dd = static_cast<float>(FVector2D::DistSquared(Edge(Hole[I]), C)); if (Dd < BestD) { BestD = Dd; Best = I; } }
            const int32 Nb = FMath::Clamp(Best + 1, 0, Hole.Num() - 1), Pb = FMath::Clamp(Best - 1, 0, Hole.Num() - 1);
            for (const int32 O : {Nb, Pb})
            {
                const FVector2D E1 = Edge(Hole[Best]), E2 = Edge(Hole[O]);
                S.Face(D(X, E1.X, E1.Y), D(X, E2.X, E2.Y), D(X, C.X, C.Y), D(X, C.X, C.Y), Nn, Col);
            }
        }
    };
    // its west face: the Astral outside, the night inside, the torn thickness between; and the same for collision
    Ring(Astral, X0 - 3.f, FVector(-1, 0, 0), DayAstral);
    Ring(Walls, X0, FVector(-1, 0, 0), Night);
    Ring(Walls, X0 + Th, FVector(1, 0, 0), Night);
    Ring(Solid, X0, FVector(-1, 0, 0), Night); Ring(Solid, X0 + Th, FVector(1, 0, 0), Night);
    for (int32 I = 0; I + 1 < Hole.Num(); ++I)
    {
        const FVector2D A = Hole[I], B = Hole[I + 1];
        const FVector2D Out = FVector2D(-(B.Y - A.Y), B.X - A.X).GetSafeNormal();   // (toward the opening's middle)
        const FVector Nn = D(0, Out.X, Out.Y) - D(0, 0, 0);
        Walls.Face(D(X0, A.X, A.Y), D(X0 + Th, A.X, A.Y), D(X0 + Th, B.X, B.Y), D(X0, B.X, B.Y), (FVector2D::DotProduct(Out, Mid - A) > 0 ? 1.f : -1.f) * Nn, Torn);
    }
    // the rest of the mass: slabs (night inside, collision), wrapped in the Astral outside
    DBlock(Walls, D(X1, Y0, Zb), D(X1 + Th, Y1, Zt), Night); DBlock(Solid, D(X1, Y0, Zb), D(X1 + Th, Y1, Zt), Night);
    for (const float Y : {Y0 - Th, Y1}) { DBlock(Walls, D(X0, Y, Zb), D(X1 + Th, Y + Th, Zt), Night); DBlock(Solid, D(X0, Y, Zb), D(X1 + Th, Y + Th, Zt), Night); }
    DBlock(Walls, D(X0, Y0 - Th, Zt), D(X1 + Th, Y1 + Th, Zt + Th), NightSky); DBlock(Solid, D(X0, Y0 - Th, Zt), D(X1 + Th, Y1 + Th, Zt + Th), NightSky);
    {
        // (its west face is the ring's: a box here would close the opening from behind)
        const float Ax0 = X0 - 3.f, Ax1 = X1 + Th + 4.f, Ay0 = Y0 - Th - 4.f, Ay1 = Y1 + Th + 4.f, Az0 = Zb - 4.f, Az1 = Zt + Th + 4.f;
        Astral.Face(D(Ax1, Ay0, Az0), D(Ax1, Ay1, Az0), D(Ax1, Ay1, Az1), D(Ax1, Ay0, Az1), FVector(1, 0, 0), DayAstral);
        Astral.Face(D(Ax0, Ay0, Az0), D(Ax1, Ay0, Az0), D(Ax1, Ay0, Az1), D(Ax0, Ay0, Az1), D(0, -1, 0) - D(0, 0, 0), DayAstral);
        Astral.Face(D(Ax0, Ay1, Az0), D(Ax1, Ay1, Az0), D(Ax1, Ay1, Az1), D(Ax0, Ay1, Az1), D(0, 1, 0) - D(0, 0, 0), DayAstral);
        Astral.Face(D(Ax0, Ay0, Az1), D(Ax1, Ay0, Az1), D(Ax1, Ay1, Az1), D(Ax0, Ay1, Az1), FVector(0, 0, 1), DayAstral);
        // (the ring's own face stops at the mass's edge: close the thin strip round it)
        Astral.Face(D(Ax0, Ay0, Az0), D(Ax0, Y0, Az0), D(Ax0, Y0, Az1), D(Ax0, Ay0, Az1), FVector(-1, 0, 0), DayAstral);
        Astral.Face(D(Ax0, Y1, Az0), D(Ax0, Ay1, Az0), D(Ax0, Ay1, Az1), D(Ax0, Y1, Az1), FVector(-1, 0, 0), DayAstral);
        Astral.Face(D(Ax0, Y0, Zt), D(Ax0, Y1, Zt), D(Ax0, Y1, Az1), D(Ax0, Y0, Az1), FVector(-1, 0, 0), DayAstral);
    }
    {
        const FVector Top[] = {D(X0 - 4.f, Y0 - Th - 4.f, Zt + Th + 4.f), D(X1 + Th + 4.f, Y0 - Th - 4.f, Zt + Th + 4.f), D(X1 + Th + 4.f, Y1 + Th + 4.f, Zt + Th + 4.f), D(X0 - 4.f, Y1 + Th + 4.f, Zt + Th + 4.f)};
        OilVeil(Top, 130.f, true, 8.1f);
        // and along the forest's floor where it meets the road (the brief's rule for every collided patch)
        const FVector Foot[] = {D(X0 + 4.f, Hole[0].X, 0.f), D(X0 + 4.f, Hole.Last().X, 0.f)};
        OilVeil(Foot, 110.f, false, 2.2f);
    }
    // ---- inside: the forest floor (needles, a little heaved), the night sky's stars, the firs
    DBlock(Ground, D(X0 + Th * .5f, Y0, -300.f), D(X1, Y1, 2.f), Needles);
    for (int32 I = 0; I < 60; ++I)
    {
        const float X = R.FRandRange(X0 + 300.f, X1 - 80.f), Y = R.FRandRange(Y0 + 60.f, Y1 - 60.f);
        Props.Box(D(X, Y, 3.f), FVector(R.FRandRange(30.f, 90.f), R.FRandRange(30.f, 90.f), R.FRandRange(2.f, 6.f)), R.FRandRange(0.f, 180.f), I % 3 ? Needles : DK(DCard, .045f, .04f, .03f));
    }
    for (int32 I = 0; I < 70; ++I)
        Props.Box(D(R.FRandRange(X0 + 100.f, X1 - 50.f), R.FRandRange(Y0 + 30.f, Y1 - 30.f), Zt - 3.f), FVector(R.FRandRange(1.5f, 3.5f), R.FRandRange(1.5f, 3.5f), .5f), 0.f, Star);
    auto Tree = [&](float X, float Y, float H, float Rr, int32 Seed)
    {
        // a trunk (eight sides, tapering), and tiers of drooping, ragged boughs from a third of the way up
        constexpr int32 Sides = 8;
        for (int32 K = 0; K < Sides; ++K)
        {
            const float A0 = UE_TWO_PI * K / Sides, A1 = UE_TWO_PI * (K + 1) / Sides;
            const FVector2D P0(FMath::Cos(A0), FMath::Sin(A0)), P1(FMath::Cos(A1), FMath::Sin(A1));
            const FVector Nn = FVector(FMath::Cos((A0 + A1) * .5f), FMath::Sin((A0 + A1) * .5f), 0.f);
            Walls.Face(D(X + P0.X * Rr, Y + P0.Y * Rr, -10.f), D(X + P1.X * Rr, Y + P1.Y * Rr, -10.f), D(X + P1.X * Rr * .25f, Y + P1.Y * Rr * .25f, H), D(X + P0.X * Rr * .25f, Y + P0.Y * Rr * .25f, H), Nn, Bark);
        }
        DBlock(Solid, D(X - Rr * .8f, Y - Rr * .8f, 0.f), D(X + Rr * .8f, Y + Rr * .8f, H), Bark);
        const int32 Tiers = FMath::Clamp(FMath::RoundToInt(H / 150.f), 4, 10);
        for (int32 T = 0; T < Tiers; ++T)
        {
            const float U = float(T) / Tiers;
            const float Zt0 = H * (.3f + .68f * U), Rad = (H * .32f) * (1.f - U) + 60.f, Drop = 110.f + 60.f * (1.f - U);
            constexpr int32 Boughs = 11;
            const FColor& Col = Fir[(Seed + T) % 3];
            for (int32 K = 0; K < Boughs; ++K)
            {
                const float A0 = UE_TWO_PI * (K + .5f * (T & 1)) / Boughs, A1 = UE_TWO_PI * (K + 1 + .5f * (T & 1)) / Boughs;
                const float Rk = Rad * (.82f + .3f * FMath::Frac(FMath::Sin(Seed * 12.9f + T * 7.1f + K * 3.3f) * 4375.f));
                const FVector Tip = D(X, Y, Zt0 + 70.f);
                const FVector L0 = D(X + FMath::Cos(A0) * Rk, Y + FMath::Sin(A0) * Rk, Zt0 - Drop), L1 = D(X + FMath::Cos(A1) * Rk * .86f, Y + FMath::Sin(A1) * Rk * .86f, Zt0 - Drop * .8f);
                const FVector Nn = FVector::CrossProduct(L1 - Tip, L0 - Tip).GetSafeNormal();
                Walls.Face(Tip, L0, L1, L1, Nn.Z < 0 ? -Nn : Nn, Col);
                Walls.Face(Tip, L0, L1, L1, Nn.Z < 0 ? Nn : -Nn, Col);
            }
        }
    };
    // the big one straight through the opening (the 2D game's Douglas fir he walked out of), and others round it
    // (2026-12-13, CABIN.md) the same tree as the one at the cabin, its burnt passage in line with the opening
    auto Kit = [&](const TCHAR* Mesh, const FVector& At, float Yaw, float Scale, bool bSolid)
    {
        auto* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Cabin/%s.%s"), Mesh, Mesh)); Missing += !M; if (!M) return (UStaticMeshComponent*)nullptr;
        auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(M); C->SetRelativeTransform(FTransform(FRotator(0, Yaw, 0), DayAt + At, FVector(Scale)));
        C->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); if (bSolid) C->SetCollisionProfileName(TEXT("BlockAll")); C->RegisterComponent(); return C;
    };
    Kit(TEXT("SM_CabinGiantStub"), TearFir(), 90.f, 1.f, false); if (auto* C = Kit(TEXT("SM_CabinGiantCollision"), TearFir(), 90.f, 1.f, true)) C->SetVisibility(false);
    for (const FVector& F : {FVector(X0 + 700.f, TearY - 330.f, 1.f), FVector(X0 + 780.f, TearY + 420.f, 2.f), FVector(X0 + 1330.f, TearY + 400.f, 3.f), FVector(X0 + 1380.f, TearY - 240.f, 4.f)}) Kit(TEXT("SM_CabinHuckle0"), FVector(F.X, F.Y, 0.f), F.Z * 77.f, 1.f, false);
    for (int32 I = 0; I < 16; ++I) { const float A = I * 2.4f, Rr = 230.f + 42.f * I; const FVector F(TearFir().X + Rr * .8f * FMath::Cos(A), TearFir().Y + Rr * .9f * FMath::Sin(A), 1.f); if (FMath::Abs(F.Y - TearFir().Y) > 110.f && F.X > X0 + 250.f && F.X < X1 - 60.f && F.Y > Y0 + 60.f && F.Y < Y1 - 60.f) Kit(I % 2 ? TEXT("SM_CabinSwordFern0") : TEXT("SM_CabinSwordFern1"), F, A * 57.f, .9f, false); }
    const FVector4f Others[] = {FVector4f(X0 + 420.f, Y0 + 230.f, 1300.f, 42.f), FVector4f(X0 + 480.f, Y1 - 200.f, 1450.f, 50.f), FVector4f(X0 + 900.f, Y0 + 120.f, 1550.f, 55.f),
                                FVector4f(X0 + 1500.f, Y1 - 150.f, 1580.f, 60.f), FVector4f(X0 + 1700.f, Y0 + 300.f, 1500.f, 48.f), FVector4f(X0 + 1750.f, TearY + 500.f, 1600.f, 52.f),
                                FVector4f(X0 + 820.f, Y1 - 60.f, 1250.f, 38.f)};
    for (int32 I = 0; I < UE_ARRAY_COUNT(Others); ++I) Tree(Others[I].X, Others[I].Y, FMath::Min(Others[I].Z, TearRoof - 40.f), Others[I].W, I + 2);
    // ---- the rim: the road's asphalt and Chult's earth torn and folded back round the opening (slabs tipped out of the face)
    for (int32 I = 1; I + 1 < Hole.Num(); I += 2)
    {
        const FVector2D P = Hole[I], Out = (P - Mid).GetSafeNormal();
        const float Up = FMath::Clamp(P.Y / TearH, 0.f, 1.f);
        const FQuat Tip = FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(R.FRandRange(-25.f, 25.f))) * FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(R.FRandRange(-35.f, 35.f)));
        const FVector C = D(X0 - R.FRandRange(10.f, 50.f), P.X + Out.X * 40.f, P.Y + Out.Y * 40.f);
        const FVector Hx(R.FRandRange(12.f, 30.f), R.FRandRange(50.f, 110.f) * (1.f - .4f * Up), R.FRandRange(30.f, 70.f));
        const FColor& Col = I % 4 == 1 ? DayAsphalt : Earth;
        const FVector Ax[] = {Tip.RotateVector(FVector(1, 0, 0)) * Hx.X, Tip.RotateVector(FVector(0, 1, 0)) * Hx.Y, Tip.RotateVector(FVector(0, 0, 1)) * Hx.Z};
        for (int32 F = 0; F < 6; ++F)
        {
            const int32 A = F / 2; const float Sg = F % 2 ? -1.f : 1.f;
            const FVector N = Ax[A] * Sg, U = Ax[(A + 1) % 3], V = Ax[(A + 2) % 3];
            Props.Face(C + N - U - V, C + N + U - V, C + N + U + V, C + N - U + V, N.GetSafeNormal(), Col);
        }
    }
    // the road's last stretch broken up toward the opening (its edge lifted in plates), and earth spilled out over it
    for (int32 I = 0; I < 7; ++I)
    {
        const float Y = TearY - 360.f + I * 120.f + R.FRandRange(-20.f, 20.f);
        Props.Box(D(X0 - 60.f - R.FRandRange(0.f, 80.f), Y, R.FRandRange(4.f, 14.f)), FVector(R.FRandRange(40.f, 80.f), R.FRandRange(40.f, 70.f), R.FRandRange(5.f, 12.f)), R.FRandRange(-20.f, 20.f), I % 2 ? Earth : DayAsphalt);
    }
    // ---- its light: cool, low, uneven (two lights, one deep in the trees), spilling out onto the road; no glow on the rim
    for (int32 I = 0; I < 2; ++I)
    {
        auto* L = NewObject<UPointLightComponent>(this);
        L->SetupAttachment(RootComponent); L->RegisterComponent();
        L->SetMobility(EComponentMobility::Movable);
        L->SetRelativeLocation(I == 0 ? D(X0 + 500.f, TearY - 150.f, 700.f) : D(X0 + 1500.f, TearY + 300.f, 1200.f));
        L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(I == 0 ? 150.f : 240.f);
        L->SetAttenuationRadius(I == 0 ? 2200.f : 1800.f);
        L->SetLightColor(I == 0 ? FLinearColor(.5f, .6f, .9f) : FLinearColor(.38f, .5f, .8f));
        L->SetCastShadows(I == 1);
        TearLights.Add(L);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TEAR built=1 rim=%d firs=%d"), Hole.Num(), 1 + UE_ARRAY_COUNT(Others));
}
