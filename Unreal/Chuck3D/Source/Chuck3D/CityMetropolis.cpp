#include "CitySetting.h"
#include "FeyMesh.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

// The distant metropolis (Claude, 2026-12-09; docs/regions/CITY.md "One big city in the distance", building order 3).
//
// One model, about 11 km across, round the night city. The night city stands in the old east side by the viaduct, with the
// river 800 m to its west and the downtown towers 2-3 km beyond (where the day city will stand). Everything here is
// M_CityFar (Tools/create_city_assets.py): unlit, its windows lit at random and averaged where they are smaller than a
// pixel, hazed with distance and the tallest tops lost in the low cloud. Nothing here has collision.
//
// The ground is the avenue grid (80 m blocks): M_CityFar draws the avenues and their street lights from the world position,
// so buildings stand only inside the blocks and the lights trace the avenues for kilometres. Blocks are filled more sparsely
// with distance (2-4 lots near, one lot or none far out), so the whole thing stays near 100,000 triangles.
using namespace City;

namespace
{
    enum EFar : uint8 { FBody, FWin, FGlow, FBlink, FWater, FGround, FTraffic };
    FColor KF(EFar Kind, float R, float G, float B)
    {
        return FColor(uint8(FMath::Clamp(R, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(G, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(B, 0.f, 1.f) * 255.f + .5f), uint8(12 + 25 * Kind));
    }
    constexpr float Block = 8000.f;          // the avenue grid (M_CityFar's ground draws the same)
    constexpr float AvenueHalf = 600.f;      // half an avenue: road and sidewalks
    constexpr float FloorH = 360.f, BayW = 340.f;
    const FVector2D CityMid((MinX + EastX) * .5f, (OuterS + OuterN) * .5f);

    struct FFar
    {
        FMapSurf& S;
        FRandomStream& R;
        int32 Buildings = 0, Lights = 0;
        // A building's walls of windows from Z0 to Z1 over the rectangle (corners anticlockwise from above), and its roof.
        void Walls(float X0, float Y0, float X1, float Y1, float Z0, float Z1, const FColor& Win)
        {
            const FVector C[4] = {{X0, Y0, 0}, {X1, Y0, 0}, {X1, Y1, 0}, {X0, Y1, 0}};
            const float U0 = static_cast<float>(R.RandRange(0, 40)), V0 = FMath::RoundToFloat(Z0 / FloorH);
            for (int32 I = 0; I < 4; ++I)
            {
                const FVector A = C[I], B = C[(I + 1) % 4], D = B - A;
                const FVector Out = FVector(D.Y, -D.X, 0).GetSafeNormal();
                const float Cols = FMath::Max(1.f, FMath::RoundToFloat(static_cast<float>(D.Size()) / BayW)), Rows = FMath::Max(1.f, FMath::RoundToFloat((Z1 - Z0) / FloorH));
                const int32 I0 = S.Vert(A + FVector(0, 0, Z0), Out, FVector2D(U0, V0), Win), I1 = S.Vert(B + FVector(0, 0, Z0), Out, FVector2D(U0 + Cols, V0), Win);
                const int32 I2 = S.Vert(B + FVector(0, 0, Z1), Out, FVector2D(U0 + Cols, V0 + Rows), Win), I3 = S.Vert(A + FVector(0, 0, Z1), Out, FVector2D(U0, V0 + Rows), Win);
                S.TriFacing(I0, I1, I2, Out); S.TriFacing(I0, I2, I3, Out);
            }
        }
        void Roof(float X0, float Y0, float X1, float Y1, float Z, const FColor& Col)
        {
            S.Face(FVector(X0, Y0, Z), FVector(X1, Y0, Z), FVector(X1, Y1, Z), FVector(X0, Y1, Z), FVector::UpVector, Col);
        }
        void Building(float X0, float Y0, float X1, float Y1, float H, const FColor& Win, const FColor& Top)
        {
            Walls(X0, Y0, X1, Y1, 0.f, H, Win); Roof(X0, Y0, X1, Y1, H, Top); ++Buildings;
        }
        // A plain box (piers, decks, cranes, containers).
        void Box(const FVector& A, const FVector& B, const FColor& Col)
        {
            S.Box((A + B) * .5f, (B - A).GetAbs() * .5f, 0.f, Col);
        }
        void Bar(const FVector& A, const FVector& B, float W, const FColor& Col)
        {
            const FVector D = B - A; const float L = static_cast<float>(D.Size());
            if (L < 1.f) return;
            const FVector X = D / L;
            const FVector Y = (FMath::Abs(X.Z) > .95f ? FVector::RightVector : FVector::CrossProduct(FVector::UpVector, X)).GetSafeNormal();
            const FVector Z = FVector::CrossProduct(X, Y);
            const FVector Ce = (A + B) * .5f; const float H = W * .5f;
            auto P = [&](float U, float V, float Wd) { return Ce + X * (U * L * .5f) + Y * (V * H) + Z * (Wd * H); };
            S.Face(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z, Col);
            S.Face(P(-1, 1, -1), P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), Y, Col);
            S.Face(P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1), -Y, Col);
            S.Face(P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), P(1, -1, -1), -Z, Col);
        }
        void Blink(const FVector& At, float Size = 600.f)
        {
            Box(At - FVector(Size * .5f), At + FVector(Size * .5f), KF(FBlink, 1, 0, 0)); ++Lights;
        }
        // Moving head and tail lights along a road from A to B (two strips: one each way), Z above its deck.
        void Traffic(const FVector& A, const FVector& B, float HalfW)
        {
            const FVector D = B - A; const float L = static_cast<float>(D.Size()) / 100.f;
            const FVector Side = FVector::CrossProduct(FVector::UpVector, D.GetSafeNormal());
            for (const float Way : {0.f, 1.f})
            {
                const FVector O = Side * (Way > .5f ? HalfW * .5f : -HalfW * .5f);
                const FVector Wd = Side * (HalfW * .35f);
                const FColor Col = KF(FTraffic, 1, 1, 1);
                const int32 I0 = S.Vert(A + O - Wd, FVector::UpVector, FVector2D(0, Way), Col), I1 = S.Vert(B + O - Wd, FVector::UpVector, FVector2D(L, Way), Col);
                const int32 I2 = S.Vert(B + O + Wd, FVector::UpVector, FVector2D(L, Way), Col), I3 = S.Vert(A + O + Wd, FVector::UpVector, FVector2D(0, Way), Col);
                S.TriFacing(I0, I1, I2, FVector::UpVector); S.TriFacing(I0, I2, I3, FVector::UpVector);
            }
        }
    };

    bool InCityHole(float X0, float Y0, float X1, float Y1)
    {
        // (2026-12-10) and the day city's footprint downtown (CityDay.cpp builds it)
        const bool bDay = X1 > DayAt.X + DayX0 && X0 < DayAt.X + DayX1 && Y1 > DayAt.Y + DayY0 && Y0 < DayAt.Y + DayY1;
        return bDay || (X1 > MinX - 8000.f && X0 < EastX + 8000.f && Y1 > OuterS - 8000.f && Y0 < OuterN + 8000.f);
    }
    // (2026-12-13) the block the day city's tallest tower stands on (CityHeights.cpp), past the day city's north edge
    bool InTowerBlock(float X0, float Y0, float X1, float Y1)
    {
        return X1 > DayAt.X - DTowerHalf && X0 < DayAt.X + DTowerHalf && Y1 > DayAt.Y + DayY1 && Y0 < DayAt.Y + DTowerY1;
    }
    bool InRiver(float X) { return X > RiverX0 && X < RiverX1; }
}

void ACitySetting::BuildMetropolis()
{
    FMapSurf S;
    FRandomStream R(1209);
    FFar F{S, R};
    const float HwyMid = (HwyX0 + HwyX1) * .5f;
    const int32 N = FMath::CeilToInt(MetroRadius / Block);
    // The ground and the water: row by row over the block grid, runs of like blocks as one quad.
    const FColor Ground = KF(FGround, 1, 1, 1), Water = KF(FWater, 1, 1, 1);
    for (int32 J = -N; J < N; ++J)
    {
        const float Y0 = J * Block, Y1 = Y0 + Block;
        int32 RunKind = 0; float RunX0 = 0.f;
        auto Close = [&](float X1)
        {
            if (RunKind) S.Face(FVector(RunX0, Y0, -4.f), FVector(X1, Y0, -4.f), FVector(X1, Y1, -4.f), FVector(RunX0, Y1, -4.f), FVector::UpVector, RunKind == 1 ? Ground : Water, 1e6f);
        };
        for (int32 I = -N; I <= N; ++I)
        {
            const float X0 = I * Block, X1 = X0 + Block;
            int32 Kind = 0;
            if (I < N && FVector2D(X0 + Block * .5f, Y0 + Block * .5f).Size() < MetroRadius && !InCityHole(X0, Y0, X1, Y1) && !InTowerBlock(X0, Y0, X1, Y1))
                Kind = (InRiver(X0 + Block * .5f) || Y0 + Block * .5f < BayY) ? 2 : 1;
            if (Kind != RunKind) { Close(X0); RunKind = Kind; RunX0 = X0; }
        }
    }
    // The blocks' buildings.
    const FColor Roofs[] = {KF(FBody, .5f, .5f, .52f), KF(FBody, .42f, .4f, .38f), KF(FBody, .55f, .52f, .48f)};
    auto WinTint = [&](float Cool) { return KF(FWin, R.FRandRange(.05f, .95f), R.FRandRange(.05f, .95f), FMath::Lerp(R.FRandRange(.05f, .6f), .95f, Cool)); };
    int32 WaterTowers = 0;
    for (int32 J = -N; J < N; ++J)
        for (int32 I = -N; I < N; ++I)
        {
            const float X0 = I * Block + AvenueHalf, Y0 = J * Block + AvenueHalf, X1 = (I + 1) * Block - AvenueHalf, Y1 = (J + 1) * Block - AvenueHalf;
            const FVector2D Mid((X0 + X1) * .5f, (Y0 + Y1) * .5f);
            const float Out = static_cast<float>(FVector2D::Distance(Mid, CityMid));
            if (Mid.Size() > MetroRadius - 20000.f || InCityHole(X0 - AvenueHalf, Y0 - AvenueHalf, X1 + AvenueHalf, Y1 + AvenueHalf)) continue;
            if (InRiver(Mid.X) || Mid.Y < BayY || (FMath::Abs(Mid.X - HwyMid) < 4000.f && (Mid.Y > OuterN || Mid.Y < OuterS))) continue;
            if (FMath::Abs(Mid.Y - RailY) < 1000.f) continue;
            // the landmarks' own blocks
            bool bLandmark = false;
            for (const FVector2D& L : {SpireAt, ClockAt, GlassAt[0], GlassAt[1], GlassAt[2]}) bLandmark |= FMath::Abs(L.X - Mid.X) < Block * .5f && FMath::Abs(L.Y - Mid.Y) < Block * .5f;
            if (bLandmark) continue;
            const int32 V1 = S.V.Num(), T1 = S.T.Num();
            const float Fill = Out < 150000.f ? 1.f : Out < 300000.f ? .8f : .45f;
            if (R.FRand() > Fill) continue;
            const float Down = FMath::Exp(-FMath::Square(static_cast<float>(FVector2D::Distance(Mid, DowntownAt)) / 115000.f));
            const bool bWest = Mid.X < RiverX0, bWarehouse = !bWest && Mid.Y < -90000.f && Mid.Y > BayY + 20000.f;
            const int32 Split = Out < 150000.f ? R.RandRange(1, 3) : Out < 300000.f ? R.RandRange(0, 1) : 0;   // 0 one lot, 1 halves, 2-3 quarters
            TArray<FBox2D> Parts;
            const float G = 150.f;
            if (Split == 0 || bWarehouse) Parts.Add(FBox2D(FVector2D(X0, Y0), FVector2D(X1, Y1)));
            else if (Split == 1) { const float Xm = FMath::Lerp(X0, X1, R.FRandRange(.35f, .65f)); Parts.Add(FBox2D(FVector2D(X0, Y0), FVector2D(Xm - G, Y1))); Parts.Add(FBox2D(FVector2D(Xm + G, Y0), FVector2D(X1, Y1))); }
            else
            {
                const float Xm = FMath::Lerp(X0, X1, R.FRandRange(.35f, .65f)), Ym = FMath::Lerp(Y0, Y1, R.FRandRange(.35f, .65f));
                Parts.Add(FBox2D(FVector2D(X0, Y0), FVector2D(Xm - G, Ym - G))); Parts.Add(FBox2D(FVector2D(Xm + G, Y0), FVector2D(X1, Ym - G)));
                Parts.Add(FBox2D(FVector2D(X0, Ym + G), FVector2D(Xm - G, Y1))); Parts.Add(FBox2D(FVector2D(Xm + G, Ym + G), FVector2D(X1, Y1)));
            }
            for (FBox2D L : Parts)
            {
                float H;
                if (bWarehouse) H = R.FRandRange(800.f, 1500.f);
                else if (bWest) H = R.FRandRange(2000.f, 6000.f) + Down * R.FRandRange(6000.f, 30000.f);
                else H = (R.FRand() < .18f ? R.FRandRange(3500.f, 7500.f) : R.FRandRange(1000.f, 3000.f)) + (Out > 300000.f ? R.FRandRange(0.f, 5000.f) : 0.f);
                // tall towers are slimmer than their lot
                if (H > 9000.f) { const FVector2D C = L.GetCenter(), E = L.GetExtent() * R.FRandRange(.55f, .85f); L = FBox2D(C - E, C + E); }
                const FColor Win = bWarehouse ? KF(FBody, .3f, .29f, .28f) : WinTint(H > 12000.f && R.FRand() < .4f ? 1.f : 0.f);
                const FColor Top = Roofs[R.RandRange(0, 2)];
                // a setback on some of the taller ones
                if (H > 8000.f && R.FRand() < .55f)
                {
                    const float Z0 = H * R.FRandRange(.55f, .75f);
                    F.Walls(L.Min.X, L.Min.Y, L.Max.X, L.Max.Y, 0.f, Z0, Win); F.Roof(L.Min.X, L.Min.Y, L.Max.X, L.Max.Y, Z0, Top);
                    const FVector2D C = L.GetCenter(), E = L.GetExtent() * .7f;
                    F.Walls(C.X - E.X, C.Y - E.Y, C.X + E.X, C.Y + E.Y, Z0, H, Win); F.Roof(C.X - E.X, C.Y - E.Y, C.X + E.X, C.Y + E.Y, H, Top); ++F.Buildings;
                }
                else F.Building(L.Min.X, L.Min.Y, L.Max.X, L.Max.Y, H, Win, Top);
                if (bWarehouse && R.FRand() < .3f)   // a lit loading door or two
                    F.Box(FVector(L.Min.X + 400.f, L.Min.Y - 5.f, 0.f), FVector(L.Min.X + 900.f, L.Min.Y, 450.f), KF(FGlow, .9f, .7f, .4f));
                if (H > 15000.f) F.Blink(FVector(L.GetCenter(), H + 400.f));
                // the old east side's water towers, near
                if (!bWest && !bWarehouse && Out < 160000.f && H < 3500.f && R.FRand() < .2f)
                {
                    const FVector2D C = L.GetCenter() + FVector2D(R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f)) * (L.GetExtent() * .5f);
                    const FColor Wood = KF(FBody, .35f, .26f, .18f);
                    const FVector2D Prof[] = {{0.f, 1050.f}, {230.f, 820.f}, {230.f, 820.f}, {230.f, 350.f}, {0.f, 350.f}};
                    S.Lathe(FVector(C, H), Prof, 8, Wood);
                    for (const FVector2D Leg : {FVector2D(-140, -140), FVector2D(140, -140), FVector2D(140, 140), FVector2D(-140, 140)})
                        F.Bar(FVector(C + Leg, H), FVector(C + Leg, H + 360.f), 30.f, Wood);
                    ++WaterTowers;
                }
                // neon on the near streets
                if (Out < 120000.f && R.FRand() < .25f)
                {
                    const FLinearColor Neon[] = {{1.f, .15f, .25f}, {.2f, .5f, 1.f}, {1.f, .55f, .1f}, {.3f, 1.f, .5f}, {.9f, .3f, 1.f}};
                    const FLinearColor& Nc = Neon[R.RandRange(0, 4)];
                    const float Z = R.FRandRange(450.f, 900.f), X = R.FRandRange(L.Min.X + 300.f, L.Max.X - 700.f);
                    F.Box(FVector(X, L.Min.Y - 30.f, Z), FVector(X + 400.f, L.Min.Y - 10.f, Z + 140.f), KF(FGlow, Nc.R, Nc.G, Nc.B));
                    ++F.Lights;
                }
            }
            // (the tower's block: its old buildings drawn up for the random numbers, so all the others stay, and taken out)
            if (InTowerBlock(X0 - AvenueHalf, Y0 - AvenueHalf, X1 + AvenueHalf, Y1 + AvenueHalf))
            { S.V.SetNum(V1); S.N.SetNum(V1); S.UV.SetNum(V1); S.Tan.SetNum(V1); S.C.SetNum(V1); S.T.SetNum(T1); }
        }
    FMapSurf Spire;
    // The landmarks downtown (seen from the night city's summits; the day city will stand among them).
    {
        // the tallest skyscraper: three setbacks and a spire, its top in the cloud
        const FColor Win = KF(FWin, .6f, .45f, .9f), Stone = KF(FBody, .62f, .6f, .56f);
        FMapSurf SpireS; FFar Fs{SpireS, R};   // (2026-12-13) its own mesh: by night only (by day the real one stands there, CityHeights.cpp)
        const float Tiers[][2] = {{3600.f, 22000.f}, {2600.f, 34000.f}, {1800.f, 42000.f}};
        float Z = 0.f;
        for (const auto& T : Tiers)
        {
            Fs.Walls(SpireAt.X - T[0], SpireAt.Y - T[0], SpireAt.X + T[0], SpireAt.Y + T[0], Z, T[1], Win);
            Fs.Roof(SpireAt.X - T[0], SpireAt.Y - T[0], SpireAt.X + T[0], SpireAt.Y + T[0], T[1], Stone);
            Fs.Box(FVector(SpireAt.X - T[0] - 10.f, SpireAt.Y - T[0] - 10.f, T[1] - 500.f), FVector(SpireAt.X + T[0] + 10.f, SpireAt.Y + T[0] + 10.f, T[1] - 250.f), KF(FGlow, 1.f, .85f, .6f));
            Z = T[1];
        }
        Fs.Bar(FVector(SpireAt, Z), FVector(SpireAt, Z + 12000.f), 300.f, Stone);
        Fs.Blink(FVector(SpireAt, Z + 12200.f), 700.f);
        Spire = MoveTemp(SpireS);
        ++F.Buildings;
        // the clock tower: a lit face on each side under a pyramid roof
        const float Cw = 1000.f, Ct = 10000.f;
        const FColor Brick = KF(FWin, .3f, .2f, .15f), Pale = KF(FBody, .6f, .56f, .5f);
        F.Walls(ClockAt.X - Cw, ClockAt.Y - Cw, ClockAt.X + Cw, ClockAt.Y + Cw, 0.f, Ct, Brick);
        F.Box(FVector(ClockAt.X - Cw - 100.f, ClockAt.Y - Cw - 100.f, Ct), FVector(ClockAt.X + Cw + 100.f, ClockAt.Y + Cw + 100.f, Ct + 2200.f), Pale);
        for (int32 Side = 0; Side < 4; ++Side)
        {
            const FVector Out = FQuat(FVector::UpVector, Side * HALF_PI).RotateVector(FVector::ForwardVector), Across = FVector::CrossProduct(FVector::UpVector, Out);
            const FVector C = FVector(ClockAt, Ct + 1100.f) + Out * (Cw + 110.f);
            S.Face(C - Across * 700.f - FVector(0, 0, 700.f), C + Across * 700.f - FVector(0, 0, 700.f), C + Across * 700.f + FVector(0, 0, 700.f), C - Across * 700.f + FVector(0, 0, 700.f), Out, KF(FGlow, 1.f, .92f, .7f));
            // its roof's face
            const FVector Apex(ClockAt, Ct + 2200.f + 3200.f);
            const FVector A = FVector(ClockAt, Ct + 2200.f) + Out * (Cw + 100.f) - Across * (Cw + 100.f), B = FVector(ClockAt, Ct + 2200.f) + Out * (Cw + 100.f) + Across * (Cw + 100.f);
            const FVector Nn = FVector::CrossProduct(B - A, Apex - A).GetSafeNormal() * (FVector::DotProduct(FVector::CrossProduct(B - A, Apex - A), Out) > 0 ? 1.f : -1.f);
            const int32 I0 = S.Vert(A, Nn, FVector2D::ZeroVector, Pale), I1 = S.Vert(B, Nn, FVector2D::ZeroVector, Pale), I2 = S.Vert(Apex, Nn, FVector2D::ZeroVector, Pale);
            S.TriFacing(I0, I1, I2, Nn);
        }
        F.Blink(FVector(ClockAt, Ct + 5600.f));
        ++F.Buildings;
        // three glass towers
        const float GlassH[] = {33000.f, 29000.f, 36000.f}, GlassW[] = {1700.f, 2000.f, 1500.f};
        for (int32 I = 0; I < 3; ++I)
        {
            const FVector2D& At = GlassAt[I];
            F.Building(At.X - GlassW[I], At.Y - GlassW[I] * .8f, At.X + GlassW[I], At.Y + GlassW[I] * .8f, GlassH[I], KF(FWin, .25f + .2f * I, .55f, .97f), KF(FBody, .3f, .34f, .38f));
            F.Blink(FVector(At, GlassH[I] + 400.f));
        }
    }
    // The river's bridges (west of the night city), each with its lamps and traffic.
    int32 Bridges = 0;
    {
        const FColor Steel = KF(FBody, .3f, .3f, .32f), Lamp = KF(FGlow, 1.f, .75f, .45f), Cable = KF(FGlow, .45f, .38f, .28f);
        const float X0 = RiverX0 - 2000.f, X1 = RiverX1 + 2000.f;
        auto Deck = [&](float Y, float Z, float HalfW)
        {
            F.Box(FVector(X0, Y - HalfW, Z - 250.f), FVector(X1, Y + HalfW, Z), Steel);
            F.Traffic(FVector(X0, Y, Z + 5.f), FVector(X1, Y, Z + 5.f), HalfW * .8f);
            for (float X = X0; X <= X1; X += 2500.f) for (const float Sd : {-1.f, 1.f}) F.Box(FVector(X - 40.f, Y + Sd * HalfW - 40.f, Z + 700.f), FVector(X + 40.f, Y + Sd * HalfW + 40.f, Z + 780.f), Lamp);
            ++Bridges;
        };
        // the suspension bridge
        {
            const float Y = -40000.f, Z = 1600.f, Hw = 1300.f, TowerH = 14000.f;
            Deck(Y, Z, Hw);
            const float Tx[] = {RiverX0 + 6000.f, RiverX1 - 6000.f};
            for (const float X : Tx)
            {
                for (const float Sd : {-1.f, 1.f}) F.Bar(FVector(X, Y + Sd * Hw, 0.f), FVector(X, Y + Sd * Hw, TowerH), 500.f, Steel);
                F.Box(FVector(X - 250.f, Y - Hw, TowerH - 600.f), FVector(X + 250.f, Y + Hw, TowerH - 200.f), Steel);
                F.Blink(FVector(X, Y, TowerH + 300.f));
            }
            for (const float Sd : {-1.f, 1.f})
            {
                auto CableAt = [&](float X)
                {
                    if (X < Tx[0]) { const float T = (X - X0) / (Tx[0] - X0); return FVector(X, Y + Sd * Hw, FMath::Lerp(Z + 300.f, TowerH, T * T)); }
                    if (X > Tx[1]) { const float T = (X1 - X) / (X1 - Tx[1]); return FVector(X, Y + Sd * Hw, FMath::Lerp(Z + 300.f, TowerH, T * T)); }
                    const float T = (X - (Tx[0] + Tx[1]) * .5f) / ((Tx[1] - Tx[0]) * .5f);
                    return FVector(X, Y + Sd * Hw, FMath::Lerp(Z + 500.f, TowerH, T * T));
                };
                const int32 Segs = 40;
                for (int32 K = 0; K < Segs; ++K)
                {
                    const FVector A = CableAt(FMath::Lerp(X0, X1, float(K) / Segs)), B = CableAt(FMath::Lerp(X0, X1, float(K + 1) / Segs));
                    F.Bar(A, B, 120.f, Cable);
                    if (K % 2 == 0 && A.Z > Z + 400.f) F.Bar(FVector(A.X, A.Y, Z), A, 25.f, Steel);
                }
            }
        }
        // the rail bridge (a truss) carries the elevated line
        {
            const float Z = 850.f, Hw = 600.f;
            F.Box(FVector(X0, RailY - Hw, Z - 300.f), FVector(X1, RailY + Hw, Z), Steel);
            for (float X = X0; X < X1; X += 1500.f)
                for (const float Sd : {-1.f, 1.f})
                {
                    F.Bar(FVector(X, RailY + Sd * Hw, Z), FVector(X + 750.f, RailY + Sd * Hw, Z + 1200.f), 60.f, Steel);
                    F.Bar(FVector(X + 750.f, RailY + Sd * Hw, Z + 1200.f), FVector(X + 1500.f, RailY + Sd * Hw, Z), 60.f, Steel);
                    F.Bar(FVector(X + 750.f, RailY + Sd * Hw, Z + 1200.f), FVector(X + 2250.f, RailY + Sd * Hw, Z + 1200.f), 60.f, Steel);
                }
            ++Bridges;
        }
        // a girder bridge north and an arch bridge south
        Deck(150000.f, 1100.f, 1100.f);
        {
            const float Y = -170000.f, Z = 1200.f, Hw = 1200.f;
            Deck(Y, Z, Hw);
            const int32 Segs = 24;
            for (const float Sd : {-1.f, 1.f})
                for (int32 K = 0; K < Segs; ++K)
                {
                    auto At = [&](int32 Kk) { const float T = float(Kk) / Segs; return FVector(FMath::Lerp(RiverX0, RiverX1, T), Y + Sd * Hw, Z + 5200.f * 4.f * T * (1.f - T)); };
                    F.Bar(At(K), At(K + 1), 250.f, Cable);
                    if (K > 0) F.Bar(FVector(At(K).X, At(K).Y, Z), At(K), 40.f, Steel);
                }
        }
    }
    // The elevated highway runs on out of the night city north and south; the rail line crosses east-west.
    {
        const FColor Concrete = KF(FBody, .4f, .4f, .4f), Lamp = KF(FGlow, 1.f, .72f, .4f);
        auto Run = [&](float Ya, float Yb)
        {
            const float Z = 1100.f, Hw = 1750.f;
            F.Box(FVector(HwyMid - Hw, Ya, Z - 250.f), FVector(HwyMid + Hw, Yb, Z), Concrete);
            F.Traffic(FVector(HwyMid, Ya, Z + 5.f), FVector(HwyMid, Yb, Z + 5.f), Hw);
            for (float Y = FMath::Min(Ya, Yb); Y < FMath::Max(Ya, Yb); Y += 4000.f) F.Box(FVector(HwyMid - 300.f, Y - 300.f, 0.f), FVector(HwyMid + 300.f, Y + 300.f, Z - 250.f), Concrete);
            for (float Y = FMath::Min(Ya, Yb); Y < FMath::Max(Ya, Yb); Y += 6000.f) for (const float Sd : {-1.f, 1.f}) F.Box(FVector(HwyMid + Sd * Hw - 50.f, Y - 50.f, Z + 800.f), FVector(HwyMid + Sd * Hw + 50.f, Y + 50.f, Z + 880.f), Lamp);
        };
        Run(OuterN + 8000.f, FMath::Sqrt(FMath::Square(MetroRadius - 30000.f) - FMath::Square(HwyMid)));
        Run(BayY + 4000.f, OuterS - 8000.f);
        const float Z = 850.f, Hw = 600.f, Xr = FMath::Sqrt(FMath::Square(MetroRadius - 30000.f) - FMath::Square(RailY));
        for (const auto& Span : {FVector2D(-Xr, RiverX0 - 2000.f), FVector2D(RiverX1 + 2000.f, Xr)})
        {
            F.Box(FVector(Span.X, RailY - Hw, Z - 300.f), FVector(Span.Y, RailY + Hw, Z), Concrete);
            for (float X = Span.X; X < Span.Y; X += 3000.f) F.Box(FVector(X - 200.f, RailY - 250.f, 0.f), FVector(X + 200.f, RailY + 250.f, Z - 300.f), Concrete);
        }
    }
    // The harbour on the bay south of the east side: piers, container stacks and cranes.
    {
        const FColor Pier = KF(FBody, .3f, .3f, .3f), Crane = KF(FBody, .55f, .35f, .12f);
        const FColor Boxes[] = {KF(FBody, .5f, .12f, .08f), KF(FBody, .1f, .25f, .45f), KF(FBody, .15f, .35f, .18f), KF(FBody, .6f, .5f, .2f)};
        for (int32 P = 0; P < 4; ++P)
        {
            const float X0 = -40000.f + P * 36000.f, X1 = X0 + 14000.f, Y0 = BayY - 30000.f;
            F.Box(FVector(X0, Y0, -100.f), FVector(X1, BayY, 150.f), Pier);
            for (int32 K = 0; K < 40; ++K)
            {
                const float X = R.FRandRange(X0 + 800.f, X1 - 1400.f), Y = R.FRandRange(Y0 + 2000.f, BayY - 2000.f);
                const int32 Stack = R.RandRange(1, 4);
                F.Box(FVector(X, Y, 150.f), FVector(X + 1220.f, Y + 250.f, 150.f + Stack * 260.f), Boxes[R.RandRange(0, 3)]);
            }
            for (int32 C = 0; C < 2; ++C)
            {
                const float Cx = X0 + 3500.f + C * 7000.f, Cy = Y0 + 600.f;
                for (const float Sx : {-600.f, 600.f}) { F.Bar(FVector(Cx + Sx, Cy, 150.f), FVector(Cx + Sx, Cy, 4500.f), 120.f, Crane); F.Bar(FVector(Cx + Sx, Cy + 1400.f, 150.f), FVector(Cx + Sx, Cy + 1400.f, 4500.f), 120.f, Crane); }
                F.Bar(FVector(Cx, Cy + 2500.f, 4600.f), FVector(Cx, Cy - 5000.f, 4600.f), 300.f, Crane);
                F.Blink(FVector(Cx, Cy - 5000.f, 4900.f), 300.f);
            }
        }
    }
    // M_CityFar, its origin and the cloud's floor in world space.
    UMaterialInterface* Far = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityFar.M_CityFar"));
    if (Far)
    {
        FarMid = UMaterialInstanceDynamic::Create(Far, this);
        const FVector O = GetActorLocation();
        FarMid->SetVectorParameterValue(TEXT("Origin"), FLinearColor(O.X, O.Y, O.Z, 0.f));
        FarMid->SetScalarParameterValue(TEXT("CloudZ"), static_cast<float>(O.Z) + 34000.f);
    }
    FarSpire = Emit(TEXT("CityFarSpire"), Spire, FarMid ? static_cast<UMaterialInterface*>(FarMid) : Far, false, false);
    auto* Mesh = Emit(TEXT("CityMetropolis"), S, FarMid ? static_cast<UMaterialInterface*>(FarMid) : Far, false, false);
    Mesh->SetBoundsScale(2.f);
    FarBuildings = F.Buildings; FarTriangles = S.T.Num() / 3;
    // The elevated train: eight cars along the rail line, lit windows, going round (TickTrain).
    {
        FMapSurf T;
        FRandomStream TR(5);
        FFar TF{T, TR};
        const FColor Body = KF(FBody, .4f, .42f, .45f), Win = KF(FWin, .5f, .5f, .9f);
        for (int32 Car = 0; Car < 8; ++Car)
        {
            const float X0 = Car * 2100.f, X1 = X0 + 2000.f;
            TF.Box(FVector(X0, -150.f, 0.f), FVector(X1, 150.f, 120.f), Body);
            TF.Walls(X0, -150.f, X1, 150.f, 120.f, 300.f, Win);
            TF.Roof(X0, -150.f, X1, 150.f, 300.f, Body);
            TF.Box(FVector(X0, -160.f, 300.f), FVector(X1, 160.f, 340.f), Body);
        }
        Train = Emit(TEXT("CityTrain"), T, FarMid ? static_cast<UMaterialInterface*>(FarMid) : Far, false, false);
        Train->SetBoundsScale(2.f);
        TrainX = -MetroRadius * .5f;
        Train->SetRelativeLocation(FVector(TrainX, RailY, 850.f));
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_METROPOLIS buildings=%d water_towers=%d lights=%d bridges=%d triangles=%d material=%d"),
        F.Buildings, WaterTowers, F.Lights, Bridges, FarTriangles, Far ? 1 : 0);
}

void ACitySetting::TickTrain(float Dt)
{
    if (!Train) return;
    const float Xr = FMath::Sqrt(FMath::Square(MetroRadius - 30000.f) - FMath::Square(RailY));
    TrainX += 1800.f * Dt;
    if (TrainX > Xr) TrainX = -Xr - 17000.f;
    Train->SetRelativeLocation(FVector(TrainX, RailY, 850.f));
}
