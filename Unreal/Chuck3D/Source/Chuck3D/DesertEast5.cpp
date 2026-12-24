// Collided Desert E5 (Claude, 2026-12-22; docs/regions/COLLIDED-DESERT.md, the 2D game's desert_east_5.txt): a kept courtyard of
// a world Chuck has never been to, set down in the desert past E4's last bank. Flagstones, ashlar walls with a wall-walk and
// crenellations, a square tower at each corner, a gate on each side (only the west one open), armoured knights walking rounds of
// the yard. East of it the desert is torn open into the Astral, Hell's lava pouring into the tear's north end; across it lies a
// length of a ship's deck, and the ship's yard has come down across the gap from the deck to the east wall-walk.
//
// The way: in at the west gate; past the knights (they are not to be fought: a scratch skids off their plate); up onto the
// wall-walk by the banner hung down the north wall (or the stone stair on the south wall, a knight's round at its foot); along
// the walls and through the towers to the east wall's broken embrasure; along the yard over the tear and the lava fall; onto
// the deck; down the torn sail hung over the deck's far end; east toward E6.
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "FeyMesh.h"
#include "ChuckClimbable.h"
#include "TempleSkeleton.h"
#include "ChultTempleInterior.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMesh.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Engine/World.h"

namespace
{
    using namespace Desert;
    constexpr float G = E5G, T = CourtWall, WalkZ = CourtWalk, Tw = CourtTower;
    constexpr float GateHalf = 160.f, GateTop = 1320.f;
    constexpr float NSGateX = 103560.f;                    // the north and south gates' middles (shut)
    constexpr float BannerX = 105400.f;                    // the banner he climbs, down the north wall's inner face
    constexpr float StairX0 = 104300.f, StairX1 = 106100.f, StairY0 = CourtY0 + CourtWall, StairY1 = CourtY0 + CourtWall + 160.f;
    constexpr float SailY = 1800.f;                        // the torn sail down the deck's east end
    // vertex colours: alpha picks the court material's surface (DesertSetting's M_DesertCourt)
    // (2026-12-23: grey rubble walls 0, large dressed blocks 64, mossy cobbles 128, slates 190, planks 232)
    const FColor Ashlar(255, 255, 255, 0), AshlarDark(255, 255, 255, 64), Flag(255, 255, 255, 128), Roofing(255, 255, 255, 190), Deck(255, 255, 255, 232), DeckDark(170, 160, 150, 232), Oaken(168, 146, 122, 232);
    // M_DesertPaint: sRGB albedo, alpha 1 for cloth
    const FColor Crimson(140, 20, 26, 255), Gold(196, 150, 56, 255), Iron(46, 46, 50, 0), Straw(150, 130, 84, 255), Canvas(206, 196, 170, 255);

    void Sheet(FMapSurf& S, FVector A, FVector B, FVector C, FVector D, FVector N, FColor Color, float Scale)
    {
        const float U = FVector::Distance(A, B) / Scale, V = FVector::Distance(A, D) / Scale;
        const int32 I = S.Vert(A, N, {0, 0}, Color);
        S.Vert(B, N, {U, 0}, Color); S.Vert(C, N, {U, V}, Color); S.Vert(D, N, {0, V}, Color);
        S.TriFacing(I, I + 1, I + 2, N); S.TriFacing(I, I + 2, I + 3, N);
    }
    // An axis-aligned block from its two corners.
    void Block(FMapSurf& S, float X0, float Y0, float Z0, float X1, float Y1, float Z1, const FColor& C)
    {
        S.Box(FVector((X0 + X1) * .5f, (Y0 + Y1) * .5f, (Z0 + Z1) * .5f), FVector((X1 - X0) * .5f, (Y1 - Y0) * .5f, (Z1 - Z0) * .5f), 0.f, C);
    }
    // A hanging cloth (a banner, a torn sail): Top the middle of its top edge, Side along it, Out its face, Width, Drop; gently folded.
    void Cloth(FMapSurf& S, const FVector& Top, const FVector& Side, const FVector& Out, float Width, float Drop, const FColor& Field, const FColor& Trim, float Seed, bool bTorn = false)
    {
        constexpr int32 NU = 8, NV = 14;
        const int32 Base = S.V.Num();
        for (int32 J = 0; J <= NV; ++J) for (int32 I = 0; I <= NU; ++I)
        {
            const float U = float(I) / NU - .5f, V = float(J) / NV;
            const float Fold = (5.f + 9.f * V) * FMath::Sin(U * 9.f + Seed) + 3.f * FMath::Sin(V * 5.f + Seed * 2.f);
            float Bottom = 1.f;
            if (bTorn) Bottom = .82f + .18f * FMath::Abs(FMath::Sin(U * 17.f + Seed * 3.f));
            const FVector P = Top + Side * (U * Width) - FVector::UpVector * (V * Drop * Bottom) + Out * Fold;
            const bool bTrim = FMath::Abs(U) > .41f || V > .93f || (V < .06f);
            S.Vert(P, Out, FVector2D(U, V), bTrim ? Trim : Field);
        }
        for (int32 J = 0; J < NV; ++J) for (int32 I = 0; I < NU; ++I)
        {
            const int32 A = Base + J * (NU + 1) + I;
            S.TriFacing(A, A + 1, A + NU + 2, Out); S.TriFacing(A, A + NU + 2, A + NU + 1, Out);
        }
    }
    // A banner with the sword's symbol in its cloth (12-23, the user: "banners with the symbol of a sword on them", not swords hung on
    // banners). One sheet, hung and folded as Cloth is but finer and shaded by its folds; the emblem and the gold border are dyed into
    // it by M_DesertBanner, so they bend with it and cast nothing. UV: cm from the guard's middle (across, up), over the emblem's
    // scale; colour, raw bytes: width in cm, drop / 4, the guard's place below the top / 4, the scale x 100.
    void SwordBanner(FMapSurf& S, const FVector& Top, const FVector& Side, const FVector& Out, float Width, float Drop, float Seed, float Scale)
    {
        constexpr int32 NU = 28; const int32 NV = FMath::CeilToInt(Drop / 12.f), Base = S.V.Num();
        const int32 Guard = FMath::RoundToInt((FMath::Min(Drop * .45f, 235.f) + 49.f * Scale) / 4.f);
        const FColor Data(uint8(Width), uint8(FMath::RoundToInt(Drop / 4.f)), uint8(Guard), uint8(FMath::RoundToInt(Scale * 100.f)));
        for (int32 J = 0; J <= NV; ++J) for (int32 I = 0; I <= NU; ++I)
        {
            const float U = float(I) / NU - .5f, V = float(J) / NV, Amp = 3.5f + 4.5f * V;   // (shallow: deep folds went black in the raking sun and hid the border)
            const float Fold = FMath::Max(Amp * FMath::Sin(U * 9.f + Seed) + 3.f * FMath::Sin(V * 5.f + Seed * 2.f), -12.f);   // (the wall is 16 behind: deeper folds went into it)
            const float Du = Amp * 9.f * FMath::Cos(U * 9.f + Seed) / Width, Dv = (9.f * FMath::Sin(U * 9.f + Seed) + 15.f * FMath::Cos(V * 5.f + Seed * 2.f)) / Drop;
            S.Vert(Top + Side * (U * Width) - FVector::UpVector * (V * Drop) + Out * Fold, (Out - Side * Du + FVector::UpVector * Dv).GetSafeNormal(), FVector2D(U * Width, Guard * 4.f - V * Drop) / Scale, Data);
        }
        for (int32 J = 0; J < NV; ++J) for (int32 I = 0; I < NU; ++I)
        {
            const int32 A = Base + J * (NU + 1) + I;
            S.TriFacing(A, A + 1, A + NU + 2, Out); S.TriFacing(A, A + NU + 2, A + NU + 1, Out);
        }
    }
}

void ADesertSetting::BuildEast5()
{
    FRandomStream R(130005);
    FMapSurf Stone, Floor, Sand, Crust, Hidden, Cloths, Banners, Iron_, Props, Lava, Sea, Basalt, Castle, Isle, DeckS, SparV, Gate, Forest, Earth, Timber;
    E5Banners = E5Merlons = E5Props = E5Climbs = 0;
    const FVector Up = FVector::UpVector;

    // ---- the ground: two patches of desert sand and stone over the Astral, the west one under the courtyard
    struct FPatch { float X0, X1, Y0, Y1; };
    const FPatch West{100000.f, E5TearX0, E5WoodY0, E5WoodY1}, East{E5TearX1, E5EastX1, -200.f, 3800.f};
    for (const FPatch& P : {West, East})
    {
        constexpr float Cell = 150.f;
        const int32 Nx = FMath::CeilToInt((P.X1 - P.X0) / Cell), Ny = FMath::CeilToInt((P.Y1 - P.Y0) / Cell);
        // ragged edges: each edge row pushed in by noise, so the patch tears off rather than ending on a ruler line
        auto Edge = [](float X, float Y) { return WoodEdge(X, Y); };
        const bool bWood = P.X0 < 100500.f;   // (12-23) the west patch is the castle's own ground, the desert's sand under it and along its west side
        auto Z = [&](float X, float Y) {
            const float D = FMath::Min(FMath::Min(X - P.X0, P.X1 - X), FMath::Min(Y - P.Y0, P.Y1 - Y));
            // a little sand heaped against the walls and drifted on the open ground (never inside the yard)
            float H = 9.f * Fbm(X / 900.f, Y / 900.f) + 14.f * FMath::SmoothStep(300.f, 0.f, D);
            if (X > CourtX0 - 400.f && X < CourtX1 + 400.f && Y > CourtY0 - 400.f && Y < CourtY1 + 400.f)
            {
                const float Out = FMath::Max(FMath::Max(CourtX0 - X, X - CourtX1), FMath::Max(CourtY0 - Y, Y - CourtY1));
                H += 28.f * FMath::SmoothStep(400.f, 0.f, Out);
            }
            if (FMath::Abs(Y - E4Lane) < 260.f && X < CourtX0 + T + 160.f) H *= .6f * FMath::SmoothStep(120.f, 260.f, FMath::Abs(Y - E4Lane));   // the road in, level through the gate
            { const float Ds = FVector2D::Distance(FVector2D(X, Y), FVector2D(E5DeckX1 + 20.f, SailY)); H *= FMath::SmoothStep(120.f, 280.f, Ds); }   // level under the sail's foot (its climb ends at G)
            return G + H - 6.f;
        };
        TArray<int32> Grid, Leaf; Grid.SetNum((Nx + 1) * (Ny + 1)); Leaf.Init(-1, Grid.Num());
        for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I)
        {
            float X = P.X0 + I * Cell, Y = P.Y0 + J * Cell;
            if (I == 0 && P.X0 > 100500.f) X += Edge(X, Y); if (I == Nx) X -= FMath::Abs(Edge(X, Y));
            if (J == 0) Y += FMath::Abs(Edge(X, Y)); if (J == Ny) Y -= FMath::Abs(Edge(X, Y));
            X = FMath::Clamp(X, P.X0 - 80.f, P.X1); Y = FMath::Clamp(Y, P.Y0, P.Y1);
            const float E = 40.f;
            const FVector N = FVector(Z(X - E, Y) - Z(X + E, Y), Z(X, Y - E) - Z(X, Y + E), 2.f * E).GetSafeNormal();
            Grid[J * (Nx + 1) + I] = Sand.Vert(FVector(X, Y, Z(X, Y)), N, FVector2D(X, Y) / 100.f, FColor::White);
            if (const float Wd = bWood ? Wood(FMath::Max(X, 100000.f), Y) : 0.f; bWood)   // (everywhere, sunk under the sand outside it, so its edge is where the two surfaces cross)
                Leaf[J * (Nx + 1) + I] = Forest.Vert(FVector(X, Y, Z(X, Y) + FMath::Lerp(-14.f, 3.f, FMath::SmoothStep(.02f, .22f, Wd))), N, FVector2D(X, Y) / 200.f, FColor(255, 255, 255, uint8(255.f * FMath::SmoothStep(.2f, .85f, Wd))));
        }
        for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
        {
            const float Cx = P.X0 + (I + .5f) * Cell, Cy = P.Y0 + (J + .5f) * Cell;
            if (Cx > CourtX0 + T && Cx < CourtX1 - T && Cy > CourtY0 + T && Cy < CourtY1 - T) continue;   // the yard has its flagstones
            const int32 A = Grid[J * (Nx + 1) + I], B = A + 1, C = Grid[(J + 1) * (Nx + 1) + I + 1], D = C - 1;
            Sand.TriFacing(A, B, C, Up); Sand.TriFacing(A, C, D, Up);
            const int32 La = Leaf[J * (Nx + 1) + I], Lb = Leaf[J * (Nx + 1) + I + 1], Lc = Leaf[(J + 1) * (Nx + 1) + I + 1], Ld = Leaf[(J + 1) * (Nx + 1) + I];
            auto In = [&](int32 V) { return Forest.C[V].A > 0; };
            if (La >= 0 && (In(La) || In(Lb) || In(Lc) || In(Ld))) { Forest.TriFacing(La, Lb, Lc, Up); Forest.TriFacing(La, Lc, Ld, Up); }
        }
        // the crust under each edge: earth and rock hanging into the Astral, deeper toward the middle of each side
        auto Hang = [&](FVector A, FVector B, const FVector& Out)
        {
            const int32 Segs = FMath::Max(2, FMath::CeilToInt(FVector::Dist(A, B) / 200.f));
            for (int32 K = 0; K < Segs; ++K)
            {
                const FVector P0 = FMath::Lerp(A, B, double(K) / Segs), P1 = FMath::Lerp(A, B, double(K + 1) / Segs);
                const float D0 = 900.f + 1800.f * Noise(P0.X / 500.f, P0.Y / 500.f), D1 = 900.f + 1800.f * Noise(P1.X / 500.f, P1.Y / 500.f);
                (bWood ? Earth : Crust).Face(P0 + FVector(0, 0, 10), P1 + FVector(0, 0, 10), P1 - FVector(0, 0, D1) - Out * 220.f, P0 - FVector(0, 0, D0) - Out * 220.f, Out, bWood ? FColor(104, 84, 62, 255) : FColor(170, 120, 80, 255), 400.f);
            }
        };
        const float Zt = G - 4.f;
        Hang({P.X0, P.Y0, Zt}, {P.X1, P.Y0, Zt}, -FVector::RightVector);
        Hang({P.X0, P.Y1, Zt}, {P.X1, P.Y1, Zt}, FVector::RightVector);
        if (P.X0 > 100500.f) Hang({P.X0, P.Y0, Zt}, {P.X0, P.Y1, Zt}, -FVector::ForwardVector);
        if (P.X1 < 116000.f) Hang({P.X1, P.Y0, Zt}, {P.X1, P.Y1, Zt}, FVector::ForwardVector);
        // the Astral's oily slick along each torn edge (the rule for every collided patch; 12-23: the city's veil, DesertVeil.cpp)
        auto Film = [&](bool bAlongX, float Fixed, float Sign, float From, float To)
        {
            TArray<FVector> L; const int32 N = FMath::CeilToInt((To - From) / Cell);
            for (int32 K = 0; K <= N; ++K) { const float A = FMath::Lerp(From, To, float(K) / N), X = bAlongX ? A : Fixed, Y = bAlongX ? Fixed : A, In = Sign * FMath::Abs(Edge(X, Y)); L.Add(FVector(bAlongX ? X : X + In, bAlongX ? Y + In : Y, G - 10.f)); }
            VeilLine(5, L, 150.f, false);
        };
        Film(true, P.Y0, 1.f, P.X0, P.X1); Film(true, P.Y1, -1.f, P.X0, P.X1);
        if (!bWood) Film(false, P.X0, 1.f, P.Y0, P.Y1);
        if (P.X1 < 116000.f) Film(false, P.X1, -1.f, P.Y0, P.Y1);
    }
    // the castle's woodland where it runs into the desert's sand, and Hell's basalt before it where that ends
    VeilField(5, [](float X, float Y) { return Wood(X, Y); }, .3f, 100050.f, 102000.f, E5WoodY0 + 60.f, E5WoodY1 - 60.f, 150.f, [](float X, float Y) { return G + 2.f; }, [](float X, float Y) { return X > 100130.f && X < 101900.f && Y > E5WoodY0 + 140.f && Y < E5WoodY1 - 140.f; });
    { TArray<FVector> L; for (float Y = -1350.f; Y <= 4950.f; Y += 90.f) L.Add(FVector(100000.f + 24.f * FMath::Sin(Y / 210.f), Y, G - 4.f)); VeilLine(4, L, 150.f, false); }
    // the tear's own film over the gap, both banks
    Sheet(Sea, {107000, -16000, -3150}, {125000, -16000, -3150}, {125000, 16000, -3150}, {107000, 16000, -3150}, Up, FColor::White, 1000.f);

    // ---- the courtyard's flagstones
    Block(Floor, CourtX0 + T - 20.f, CourtY0 + T - 20.f, G - 30.f, CourtX1 - T + 20.f, CourtY1 - T + 20.f, G, Flag);

    // ---- the walls: four runs with a gate in each, the wall-walk on top, crenellations on the outer edge
    struct FRun { bool bAlongX; float Fixed0, Fixed1, From, To, Gate; bool bOpen; };   // Fixed0..1 its thickness span; From..To along it; the gate's middle
    const FRun Runs[] = {
        {true, CourtY1 - T, CourtY1, CourtX0, CourtX1, NSGateX, false},   // north
        {true, CourtY0, CourtY0 + T, CourtX0, CourtX1, NSGateX, false},   // south
        {false, CourtX0, CourtX0 + T, CourtY0, CourtY1, E4Lane, true},    // west: the way in
        {false, CourtX1 - T, CourtX1, CourtY0, CourtY1, E4Lane, false},   // east: shut over the tear
    };
    auto RunBlock = [&](FMapSurf& S, const FRun& Rn, float A, float B, float Z0, float Z1, const FColor& C)
    {
        if (Rn.bAlongX) Block(S, A, Rn.Fixed0, Z0, B, Rn.Fixed1, Z1, C); else Block(S, Rn.Fixed0, A, Z0, Rn.Fixed1, B, Z1, C);
    };
    for (int32 W = 0; W < 4; ++W)
    {
        const FRun& Rn = Runs[W];
        const float G0 = Rn.Gate - GateHalf, G1 = Rn.Gate + GateHalf;
        RunBlock(Stone, Rn, Rn.From + Tw, G0, G, WalkZ, Ashlar);
        RunBlock(Stone, Rn, G1, Rn.To - Tw, G, WalkZ, Ashlar);
        RunBlock(Stone, Rn, G0, G1, GateTop, WalkZ, Ashlar);
        // the arch: a round head, its curve cut through the wall's whole thickness, a ring of dressed stones proud of each face
        // (12-23: it was four stepped blocks a side, which showed as saw teeth against the sky)
        {
            constexpr int32 N = 22, Stones = 11; const float Rad = GateHalf, Spring = GateTop - Rad;
            auto Pt = [&](float A, float Rr, float D) { const float Al = Rn.Gate - FMath::Cos(A) * Rr, Zz = Spring + FMath::Sin(A) * Rr; return Rn.bAlongX ? FVector(Al, D, Zz) : FVector(D, Al, Zz); };
            auto Dir = [&](float A) { return Rn.bAlongX ? FVector(-FMath::Cos(A), 0, FMath::Sin(A)) : FVector(0, -FMath::Cos(A), FMath::Sin(A)); };
            for (int32 K = 0; K < N; ++K)
            {
                const float A0 = UE_PI * K / N, A1 = UE_PI * (K + 1) / N;
                Stone.Face(Pt(A0, Rad, Rn.Fixed0), Pt(A1, Rad, Rn.Fixed0), Pt(A1, Rad, Rn.Fixed1), Pt(A0, Rad, Rn.Fixed1), -Dir((A0 + A1) * .5f), AshlarDark);
                for (const float S : {-1.f, 1.f})
                {
                    const float D = S < 0 ? Rn.Fixed0 : Rn.Fixed1; FVector P0 = Pt(A0, Rad, D), P1 = Pt(A1, Rad, D), Q0 = P0, Q1 = P1; Q0.Z = Q1.Z = GateTop + 1.f;
                    Stone.Face(P0, P1, Q1, Q0, Rn.bAlongX ? FVector(0, S, 0) : FVector(S, 0, 0), Ashlar);
                }
            }
            for (int32 K = 0; K < Stones; ++K) for (const float S : {-1.f, 1.f})
            {
                const float A0 = UE_PI * (K + .03f) / Stones, A1 = UE_PI * (K + .97f) / Stones, Ro = Rad + (K == Stones / 2 ? 66.f : K % 2 ? 50.f : 42.f), D0 = S < 0 ? Rn.Fixed0 : Rn.Fixed1, D1 = D0 + S * 9.f;
                const FVector Fc = Rn.bAlongX ? FVector(0, S, 0) : FVector(S, 0, 0); const uint8 Sh = uint8(R.FRandRange(205.f, 255.f)); const FColor C(Sh, Sh, Sh, 64); const float Am = (A0 + A1) * .5f;
                Stone.Face(Pt(A0, Rad, D1), Pt(Am, Rad, D1), Pt(Am, Ro, D1), Pt(A0, Ro, D1), Fc, C); Stone.Face(Pt(Am, Rad, D1), Pt(A1, Rad, D1), Pt(A1, Ro, D1), Pt(Am, Ro, D1), Fc, C);
                for (const FVector2D& H : {FVector2D(A0, Am), FVector2D(Am, A1)}) { Stone.Face(Pt(H.X, Ro, D0), Pt(H.Y, Ro, D0), Pt(H.Y, Ro, D1), Pt(H.X, Ro, D1), Dir(Am), C); Stone.Face(Pt(H.X, Rad, D0), Pt(H.Y, Rad, D0), Pt(H.Y, Rad, D1), Pt(H.X, Rad, D1), -Dir(Am), C); }
                const FVector Tan = FVector::CrossProduct(Dir(A0), Fc).GetSafeNormal(); const FVector T0 = FVector::DotProduct(Tan, Pt(A0, Rad, D0) - Pt(A1, Rad, D0)) > 0 ? Tan : -Tan;
                Stone.Face(Pt(A0, Rad, D0), Pt(A0, Ro, D0), Pt(A0, Ro, D1), Pt(A0, Rad, D1), T0, C); Stone.Face(Pt(A1, Rad, D0), Pt(A1, Ro, D0), Pt(A1, Ro, D1), Pt(A1, Rad, D1), -T0, C);
            }
        }
        // a plinth along the foot, outside and in
        const float Mid = (Rn.Fixed0 + Rn.Fixed1) * .5f;
        for (const float Side : {-1.f, 1.f})
        {
            const float F0 = Side < 0 ? Rn.Fixed0 - 22.f : Rn.Fixed1, F1 = Side < 0 ? Rn.Fixed0 : Rn.Fixed1 + 22.f;
            for (const FVector2D Span : {FVector2D(Rn.From + Tw, G0), FVector2D(G1, Rn.To - Tw)})
                if (Rn.bAlongX) Block(Stone, Span.X, F0, G - 10.f, Span.Y, F1, G + 55.f, AshlarDark); else Block(Stone, F0, Span.X, G - 10.f, F1, Span.Y, G + 55.f, AshlarDark);
        }
        (void)Mid;
        // the gate's leaf: the west one's portcullis drawn up (its teeth showing under the lintel), the rest down and solid
        const float In0 = Rn.Fixed0 + 70.f, In1 = In0 + 14.f;
        if (Rn.bOpen)
        {
            for (float A = G0 + 50.f; A < G1 - 40.f; A += 32.f) RunBlock(Iron_, Rn, A - 3.f, A + 3.f, GateTop - 34.f, GateTop, Iron);
        }
        else
        {
            for (float A = G0 + 10.f; A < G1 - 5.f; A += 32.f) { if (Rn.bAlongX) Block(Gate, A - 3.5f, In0, G, A + 3.5f, In1, GateTop, Iron); else Block(Gate, In0, A - 3.5f, G, In1, A + 3.5f, GateTop, Iron); }
            for (float Z = G + 60.f; Z < GateTop; Z += 48.f) RunBlock(Gate, Rn, G0, G1, Z - 3.f, Z + 3.f, Iron);
            // solid behind the grid: the gate leaves are shut (dark oak)
            if (Rn.bAlongX) Block(Timber, G0, In1 + 6.f, G, G1, In1 + 22.f, GateTop, Oaken); else Block(Timber, In1 + 6.f, G0, G, In1 + 22.f, G1, GateTop, Oaken);
        }
        // crenellations on the outer edge between the towers (the east wall's broken embrasure left open for the yard)
        const bool bOuterLow = (W == 1 || W == 2);   // south and west: the outer edge is the low side of the span
        const float E0 = bOuterLow ? Rn.Fixed0 : Rn.Fixed1 - 45.f, E1 = E0 + 45.f;
        for (float A = Rn.From + Tw + 20.f; A + 70.f < Rn.To - Tw - 10.f; A += 125.f)
        {
            if (W == 3 && A + 70.f > E4Lane - 240.f && A < E4Lane + 240.f) continue;
            const float H = 110.f - (W == 3 && FMath::Abs(A - E4Lane) < 600.f ? R.FRandRange(0.f, 70.f) : 0.f);
            if (Rn.bAlongX) Block(Stone, A, E0, WalkZ, A + 70.f, E1, WalkZ + H, Ashlar); else Block(Stone, E0, A, WalkZ, E1, A + 70.f, WalkZ + H, Ashlar);
            ++E5Merlons;
        }
        // the low parapet's coping on the yard side is left open: the wall-walk is 2.4 m wide
    }
    // rubble from the broken embrasure: blocks fallen on the walk to either side of the yard's end, and down the outer face
    for (int32 K = 0; K < 7; ++K)
    {
        const float Y = E4Lane + (K % 2 ? 1.f : -1.f) * R.FRandRange(300.f, 520.f), S = R.FRandRange(18.f, 34.f);
        const float Sm = S * .6f;   // (kept to the outer edge: the walk stays clear)
        Stone.Box(FVector(CourtX1 - 40.f, Y, WalkZ + Sm), FVector(Sm * 1.3f, Sm, Sm), R.FRandRange(-20.f, 20.f), AshlarDark);
    }

    // ---- the towers: a solid base to the wall-walk, a room at its height with a door to each wall-walk, a roof and merlons
    for (const FVector2D Cn : {FVector2D(CourtX0, CourtY0), FVector2D(CourtX1, CourtY0), FVector2D(CourtX0, CourtY1), FVector2D(CourtX1, CourtY1)})
    {
        const float Sx = Cn.X == CourtX0 ? 1.f : -1.f, Sy = Cn.Y == CourtY0 ? 1.f : -1.f;
        const float X0 = Cn.X - Tw, X1 = Cn.X + Tw, Y0 = Cn.Y - Tw, Y1 = Cn.Y + Tw, Rw = 100.f, Top = CourtTowerTop;
        Block(Stone, X0, Y0, G - 10.f, X1, Y1, WalkZ, Ashlar);
        Block(Stone, X0 - 25.f, Y0 - 25.f, G - 10.f, X1 + 25.f, Y1 + 25.f, G + 80.f, AshlarDark);   // its battered foot
        const float DoorZ = WalkZ + 280.f;
        // the X faces (one has a door at the wall-walk's middle on the yard's side in Y) and the Y faces likewise
        const float DoorY = Cn.Y + Sy * T * .5f, DoorX = Cn.X + Sx * T * .5f;
        for (const float FaceX : {X0, X1 - Rw})
        {
            const bool bDoor = (Sx > 0) == (FaceX > Cn.X);
            if (!bDoor) { Block(Stone, FaceX, Y0, WalkZ, FaceX + Rw, Y1, Top, Ashlar); continue; }
            Block(Stone, FaceX, Y0, WalkZ, FaceX + Rw, DoorY - 80.f, Top, Ashlar);
            Block(Stone, FaceX, DoorY + 80.f, WalkZ, FaceX + Rw, Y1, Top, Ashlar);
            Block(Stone, FaceX, DoorY - 80.f, DoorZ, FaceX + Rw, DoorY + 80.f, Top, Ashlar);
        }
        for (const float FaceY : {Y0, Y1 - Rw})
        {
            const bool bDoor = (Sy > 0) == (FaceY > Cn.Y);
            if (!bDoor) { Block(Stone, X0 + Rw, FaceY, WalkZ, X1 - Rw, FaceY + Rw, Top, Ashlar); continue; }
            Block(Stone, X0 + Rw, FaceY, WalkZ, DoorX - 80.f, FaceY + Rw, Top, Ashlar);
            Block(Stone, DoorX + 80.f, FaceY, WalkZ, X1 - Rw, FaceY + Rw, Top, Ashlar);
            Block(Stone, DoorX - 80.f, FaceY, DoorZ, DoorX + 80.f, FaceY + Rw, Top, Ashlar);
        }
        Block(Stone, X0, Y0, Top - 40.f, X1, Y1, Top, AshlarDark);   // the roof
        {   // (2026-12-23) a steep slate roof inside its parapet, its foot flared, a gutter's width in from the merlons
            const float Hs[] = {330.f, 262.f, 0.f}, Zs[] = {Top + 6.f, Top + 74.f, Top + E5RoofRise};
            for (int32 L = 0; L < 2; ++L) for (int32 F = 0; F < 4; ++F)
            {
                const FVector2D D(F == 0 ? 1 : F == 1 ? -1 : 0, F == 2 ? 1 : F == 3 ? -1 : 0), E(-D.Y, D.X);
                auto Pt = [&](float H, float Sd, float Z) { return FVector(Cn.X + D.X * H + E.X * H * Sd, Cn.Y + D.Y * H + E.Y * H * Sd, Z); };
                const FVector Nn = FVector(D.X * (Zs[L + 1] - Zs[L]), D.Y * (Zs[L + 1] - Zs[L]), Hs[L] - Hs[L + 1]).GetSafeNormal();
                Stone.Face(Pt(Hs[L], -1, Zs[L]), Pt(Hs[L], 1, Zs[L]), Pt(Hs[L + 1], 1, Zs[L + 1]), Pt(Hs[L + 1], -1, Zs[L + 1]), Nn, Roofing);
            }
        }
        // its merlons all round the roof's edge
        for (int32 Side = 0; Side < 4; ++Side)
            for (float A = -Tw + 10.f; A + 60.f <= Tw; A += 110.f)
            {
                if (Side < 2) { const float Yy = Side ? Y1 - 40.f : Y0; Block(Stone, Cn.X + A, Yy, Top, Cn.X + A + 60.f, Yy + 40.f, Top + 110.f, Ashlar); }
                else { const float Xx = Side == 3 ? X1 - 40.f : X0; Block(Stone, Xx, Cn.Y + A, Top, Xx + 40.f, Cn.Y + A + 60.f, Top + 110.f, Ashlar); }
                ++E5Merlons;
            }
        // arrow slits on its outer faces (dark recesses)
        for (const float Zs : {G + 260.f, WalkZ + 120.f})
        {
            Block(Props, Cn.X - Sx * (Tw + 2.f) - 1.f, Cn.Y - 8.f, Zs, Cn.X - Sx * (Tw + 2.f) + 1.f, Cn.Y + 8.f, Zs + 110.f, FColor(12, 12, 14, 0));
            Block(Props, Cn.X - 8.f, Cn.Y - Sy * (Tw + 2.f) - 1.f, Zs, Cn.X + 8.f, Cn.Y - Sy * (Tw + 2.f) + 1.f, Zs + 110.f, FColor(12, 12, 14, 0));
        }
        // a pennant on a pole from its roof
        const FVector Pole(Cn.X, Cn.Y, Top + E5RoofRise - 230.f);
        Iron_.Box(Pole + FVector(0, 0, 330.f), FVector(4.f, 4.f, 130.f), 0.f, Iron);
        Cloth(Cloths, Pole + FVector(60.f, 0, 440.f), FVector::ForwardVector, FVector::RightVector, 110.f, 70.f, Crimson, Gold, Cn.X * .001f + Cn.Y * .003f, true);
        ++E5Banners;
    }

    // ---- banners: on the gatehouse, along the walls' inner faces, and the long one down the north wall that he climbs
    auto Banner = [&](const FVector& Top, const FVector& Out, float Width, float Drop, float Seed, bool bClimb)
    {
        const FVector Side = FVector::CrossProduct(Up, Out).GetSafeNormal();
        Iron_.Box(Top + Out * 18.f, FVector(Side.X * (Width * .5f + 14.f) + Out.X * 3.f, Side.Y * (Width * .5f + 14.f) + Out.Y * 3.f, 3.f).GetAbs(), 0.f, Iron);   // its rod
        SwordBanner(Banners, Top + Out * 16.f, Side, Out, Width, Drop, Seed, bClimb ? 1.15f : 1.f);
        ++E5Swords;
        ++E5Banners;
        if (!bClimb) return;
        // hand over hand up the cloth to the wall-walk's edge (a ladder's climb: AChuckCharacter's Ladder gait)
        FChuckClimbable C;
        const FVector Foot(Top.X, Top.Y, G);
        C.Foot = DesertWorld(Foot + Out * 20.5f); C.TopZ = DesertWorld(FVector(0, 0, WalkZ)).Z; C.Out = Out; C.HalfWidth = Width * .5f - 10.f;
        C.Lip = DesertWorld(FVector(Top.X, Top.Y, WalkZ));
        AddChuckClimbable(C); ++E5Climbs;
    };
    const FVector South = -FVector::RightVector, North = FVector::RightVector, WestV = -FVector::ForwardVector;
    Banner({BannerX, CourtY1 - T, WalkZ - 8.f}, South, 120.f, WalkZ - 8.f - G - 62.f, 1.3f, true);   // (its hem clear of the wall's plinth, in reach of him)
    for (const float X : {103000.f, 104300.f, 106300.f}) Banner({X, CourtY1 - T, WalkZ - 30.f}, South, 110.f, 420.f, X * .01f, false);
    for (const float X : {103000.f, 105200.f}) Banner({X, CourtY0 + T, WalkZ - 30.f}, North, 110.f, 420.f, X * .013f, false);
    for (const float Y : {E4Lane - 420.f, E4Lane + 420.f}) Banner({CourtX0, Y, WalkZ - 40.f}, WestV, 120.f, 560.f, Y * .01f, false);   // flanking the west gate outside
    for (const float Y : {400.f, 3200.f}) Banner({CourtX1 - T, Y, WalkZ - 30.f}, WestV, 110.f, 420.f, Y * .02f, false);

    // ---- the stone stair up the south wall's inner face (a ramp under it: he has no step to speak of)
    {
        const float Rise = WalkZ - G, Run = StairX1 - StairX0; const int32 Treads = 25;
        for (int32 K = 0; K < Treads; ++K)
        {
            const float X0 = StairX0 + Run * K / Treads, Z1 = G + Rise * (K + 1) / Treads;
            Block(Stone, X0, StairY0, G, X0 + Run / Treads + 1.f, StairY1, Z1, AshlarDark);
        }
        Block(Stone, StairX1, StairY0, G, CourtX1 - Tw, StairY1, WalkZ, AshlarDark);   // its landing, against the SE tower
        // the walking surface: a smooth ramp just over the steps' noses, hidden
        const FVector A(StairX0 - 30.f, StairY0, G + 2.f), B(StairX1, StairY0, WalkZ + 1.f), C(StairX1, StairY1, WalkZ + 1.f), D(StairX0 - 30.f, StairY1, G + 2.f);
        const FVector N = FVector::CrossProduct(B - A, D - A).GetSafeNormal() * (FVector::CrossProduct(B - A, D - A).Z < 0 ? -1.f : 1.f);
        Hidden.Face(A, B, C, D, N, FColor::White);
    }

    // ---- inside the yard: a low inner wall stub, the well, a trough, carts, hay, barrels, a weapon rack, a quintain
    Block(Stone, 104520.f, 2600.f, G, 104700.f, CourtY1 - T, G + 300.f, Ashlar);                  // the north stub
    Block(Stone, 103300.f, 260.f, G, 104800.f, 440.f, G + 300.f, Ashlar);                          // the south stub
    for (const FVector2D P : {FVector2D(104610.f, 2600.f), FVector2D(103300.f, 350.f), FVector2D(104800.f, 350.f)})
        Block(Stone, P.X - 110.f, P.Y - 110.f, G, P.X + 110.f, P.Y + 110.f, G + 340.f, AshlarDark);   // their end piers
    {
        // the well: a round stone curb, two posts, the beam, a bucket
        const FVector W(103600.f, 1500.f, G);
        const FVector2D Curb[] = {{118, 90}, {124, 82}, {124, 0}, {0, 0}};
        Stone.Lathe(W, Curb, 18, Ashlar);
        const FVector2D Hole[] = {{96, 91}, {96, -200}};
        Props.Lathe(W, Hole, 18, FColor(20, 18, 16, 0));
        for (const float S : {-1.f, 1.f}) Timber.Box(W + FVector(0, S * 110.f, 190.f), FVector(8, 8, 100), 0.f, Oaken);
        Timber.Box(W + FVector(0, 0, 292.f), FVector(8, 125, 8), 0.f, Oaken);
        Timber.Box(W + FVector(0, 0, 160.f), FVector(18, 18, 20), 0.f, Oaken);
        ++E5Props;
    }
    Block(Stone, 105700.f, 700.f, G, 106200.f, 900.f, G + 70.f, AshlarDark);                       // the horse trough
    Block(Props, 105716.f, 716.f, G + 62.f, 106184.f, 884.f, G + 63.f, FColor(60, 70, 70, 0));
    auto Barrel = [&](const FVector& At, float S)
    {
        const FVector2D Prof[] = {{0, 0}, {26 * S, 0}, {30 * S, -18 * S}, {32 * S, -40 * S}, {30 * S, -62 * S}, {26 * S, -80 * S}, {0, -80 * S}};
        Timber.Lathe(At + FVector(0, 0, 80.f * S), Prof, 12, Oaken); ++E5Props;
    };
    // a stack of split logs (12-23: it was a bale of hay)
    auto Logs = [&](const FVector& At, float Yaw)
    {
        const FVector Ax = FRotator(0.f, Yaw, 0.f).Vector(), Sd = FVector::CrossProduct(Up, Ax);
        for (int32 Rw = 0; Rw < 4; ++Rw) for (int32 K = 0; K < 5 - Rw; ++K)
        {
            const FVector C = At + Sd * ((K - (4 - Rw) * .5f) * 23.f) + Up * (11.f + Rw * 19.f); const float Hl = R.FRandRange(58.f, 72.f), Rd = R.FRandRange(10.f, 12.5f); constexpr int32 N = 7; const float Ph = R.FRandRange(0.f, 1.f);
            auto Rp = [&](int32 I) { const float A = UE_TWO_PI * I / N + Ph; return Sd * (FMath::Cos(A) * Rd) + Up * (FMath::Sin(A) * Rd); };
            for (int32 I = 0; I < N; ++I)
            {
                const FVector P0 = Rp(I), P1 = Rp(I + 1); Timber.Face(C - Ax * Hl + P0, C + Ax * Hl + P0, C + Ax * Hl + P1, C - Ax * Hl + P1, (P0 + P1).GetSafeNormal(), FColor(120, 102, 84, 232));
                for (const float S : {-1.f, 1.f}) Timber.Face(C + Ax * Hl * S, C + Ax * Hl * S + P0, C + Ax * Hl * S + P1, C + Ax * Hl * S, Ax * S, FColor(255, 236, 200, 232));
            }
        }
        ++E5Props;
    };
    auto Cart = [&](const FVector& At, float Yaw)
    {
        const FQuat Q(Up, FMath::DegreesToRadians(Yaw));
        auto P = [&](float X, float Y, float Z) { return At + Q.RotateVector(FVector(X, Y, Z)); };
        Timber.Box(P(0, 0, 70), FVector(140, 75, 6), Yaw, Oaken);
        for (const float S : {-1.f, 1.f}) { Timber.Box(P(0, S * 72, 100), FVector(140, 4, 30), Yaw, Oaken); }
        Timber.Box(P(-140, 0, 100), FVector(4, 75, 30), Yaw, Oaken);
        for (const float S : {-1.f, 1.f})
        {
            const FVector Hub = P(20, S * 88, 62);
            for (int32 K = 0; K < 8; ++K) { const float A = K * PI / 8; Timber.Box(Hub, FVector(60 * FMath::Abs(FMath::Cos(A)) * FMath::Abs(Q.GetForwardVector().X) + 2, 3, 60 * FMath::Abs(FMath::Sin(A)) + 2), Yaw, Oaken); }
        }
        for (const float S : {-1.f, 1.f}) Timber.Box(P(230, S * 30, 55), FVector(100, 3, 3), Yaw, Oaken);   // the shafts
        ++E5Props;
    };
    Cart({102900.f, 2900.f, G}, 20.f); Cart({106100.f, 2400.f, G}, -100.f);
    for (const FVector& H : {FVector(102700, 3400, G), FVector(102700, 3260, G), FVector(102860, 3330, G), FVector(106350, 3550, G), FVector(106230, 3690, G)}) Logs(H, R.FRandRange(-8.f, 8.f));
    for (const FVector& B : {FVector(102620, 120, G), FVector(102680, 40, G), FVector(102560, 60, G), FVector(106460, 1300, G), FVector(106520, 1220, G), FVector(104950, 3700, G)}) Barrel(B, R.FRandRange(.9f, 1.1f));
    for (const FVector& C : {FVector(103900, 3720, G), FVector(103980, 3720, G + 70)}) { Timber.Box(C + FVector(0, 0, 35), FVector(38, 38, 35), 10.f, Oaken); ++E5Props; }
    {
        // the weapon rack against the west wall: spears and a shield
        const FVector Rk(CourtX0 + T + 30.f, 3000.f, G);
        Timber.Box(Rk + FVector(0, 0, 60), FVector(8, 120, 4), 0.f, Oaken); Timber.Box(Rk + FVector(0, 0, 140), FVector(8, 120, 4), 0.f, Oaken);
        for (int32 K = 0; K < 6; ++K) Iron_.Box(Rk + FVector(6, -100 + K * 40, 130), FVector(2, 2, 130), 0.f, Iron);
        const FVector2D Shield[] = {{0, 0}, {45, 0}, {45, -6}, {0, -6}};
        Props.Lathe(Rk + FVector(12, 70, 260), Shield, 16, Crimson);
        ++E5Props;
        // the quintain: a post, a turning arm with a shield on one end and a bag on the other
        const FVector Qn(104900.f, 1700.f, G);
        Timber.Box(Qn + FVector(0, 0, 100), FVector(9, 9, 100), 0.f, Oaken);
        Timber.Box(Qn + FVector(0, 0, 196), FVector(9, 110, 6), 0.f, Oaken);
        Props.Box(Qn + FVector(0, 100, 170), FVector(4, 30, 36), 0.f, Crimson);
        Props.Box(Qn + FVector(0, -104, 150), FVector(18, 18, 26), 0.f, Canvas);
        ++E5Props;
    }

    // ---- the tear's north end: a slab of Hell (basalt columns) with its lava running off its lip into the Astral
    {
        auto Column = [&](float X, float Y, float Top, float Rad)
        {
            const FVector2D Prof[] = {{0, 0}, {Rad - 10.f, 0}, {Rad, -10.f}, {Rad * 1.02f, -Top - 2600.f}, {0, -Top - 2600.f}};
            Basalt.Lathe(FVector(X, Y, Top), Prof, 6, FColor(38, 135, 95));
        };
        for (int32 K = 0; K < 26; ++K) Column(R.FRandRange(107500.f, 110300.f), R.FRandRange(4750.f, 6600.f), R.FRandRange(1900.f, 2700.f), R.FRandRange(150.f, 320.f));
        for (int32 K = 0; K < 10; ++K) Column(R.FRandRange(107400.f, 110500.f), R.FRandRange(-2600.f, -900.f), R.FRandRange(-600.f, 500.f), R.FRandRange(150.f, 260.f));   // and drifting low at the south end
        // the channel on top, then the fall: three braided curtains from its lip down past the deck into the depth
        Sheet(Lava, {108300, 6600, 2420}, {108900, 6600, 2420}, {108950, 4620, 2330}, {108250, 4620, 2330}, Up, FColor(0, 65, 0), 400.f);
        Block(Basalt, 108150.f, 4560.f, 1500.f, 108250.f, 6600.f, 2470.f, FColor(154, 86, 20)); Block(Basalt, 108950.f, 4560.f, 1500.f, 109050.f, 6600.f, 2470.f, FColor(154, 86, 20));
        for (int32 K = 0; K < 3; ++K)
        {
            const float X = 108300.f + K * 210.f, W = 170.f + K * 20.f, Y = 4610.f - 40.f * K;
            Sheet(Lava, {X, Y, 2330}, {X + W, Y, 2330}, {X + W + 60, Y - 260, -3200}, {X - 50, Y - 260, -3200}, -FVector::RightVector, FColor(0, 255, 0), 400.f);
        }
    }

    // ---- the ship's yard across the tear: a round spar, tapered, footropes hanging from it, a strip of sail; walked on its flat top
    {
        const FVector A(E5SparX0, E4Lane, E5SparZ0), B(E5SparX1, E4Lane, E5SparZ1);
        const FVector Dir = (B - A).GetSafeNormal(), Side = FVector::CrossProduct(Up, Dir).GetSafeNormal(), Lift = FVector::CrossProduct(Dir, Side).GetSafeNormal();
        constexpr int32 Segs = 24, Around = 12;
        const int32 Base = SparV.V.Num();
        for (int32 I = 0; I <= Segs; ++I)
        {
            const float T0 = float(I) / Segs, Rad = 24.f - 7.f * FMath::Square(2.f * T0 - 1.f);
            const FVector C = FMath::Lerp(A, B, double(T0)) - Lift * 24.f;   // its top along the line he walks
            for (int32 J = 0; J <= Around; ++J)
            {
                const float Ang = 2.f * PI * J / Around; const FVector N = Side * FMath::Cos(Ang) + Lift * FMath::Sin(Ang);
                SparV.Vert(C + N * Rad, N, FVector2D(J / float(Around), T0 * 12.f), Deck);
            }
        }
        for (int32 I = 0; I < Segs; ++I) for (int32 J = 0; J < Around; ++J)
        {
            const int32 P0 = Base + I * (Around + 1) + J, P1 = P0 + Around + 1;
            const FVector Out = (SparV.V[P0] - FMath::Lerp(A, B, double(I) / Segs)).GetSafeNormal();
            SparV.TriFacing(P0, P1, P1 + 1, Out); SparV.TriFacing(P0, P1 + 1, P0 + 1, Out);
        }
        // iron bands, the stirrups and footropes sagging below, a torn strip of furled sail lashed under it
        for (int32 I = 1; I < 9; ++I) { const FVector C = FMath::Lerp(A, B, I / 9.) - Lift * 24.f; Iron_.Box(C, FVector(4, 26, 26), Dir.Rotation().Yaw, Iron); }
        for (int32 K = 0; K < 14; ++K)
        {
            const float T0 = (K + .5f) / 14.f; const FVector C = FMath::Lerp(A, B, double(T0)) - Lift * 48.f;
            const float Sag = 60.f + 30.f * FMath::Sin(T0 * PI);
            Iron_.Box(C - Up * Sag * .5f + Side * 26.f, FVector(1.5f, 1.5f, Sag * .5f), 0.f, FColor(120, 100, 70, 0));
        }
        Cloth(Cloths, FMath::Lerp(A, B, .35) - Lift * 40.f - Side * 10.f, Dir, Side, 900.f, 140.f, Canvas, Canvas, 2.7f, true);
        // the flat walking top (hidden), 40 cm across, a hand's depth under its round top
        const FVector Ha(A - Side * E5SparHalf), Hb(B - Side * E5SparHalf), Hc(B + Side * E5SparHalf), Hd(A + Side * E5SparHalf);
        Hidden.Face(Ha, Hb, Hc, Hd, Lift, FColor::White);
        Hidden.Face(Ha - Up * 30.f, Hb - Up * 30.f, Hb, Ha, -Side, FColor::White);
        Hidden.Face(Hd, Hc, Hc - Up * 30.f, Hd - Up * 30.f, Side, FColor::White);
    }

    // ---- the length of ship's deck on the far bank: planks, bulwarks with a rail, a hatch grating, the mast's stump, a cannon
    {
        const float X0 = E5DeckX0, X1 = E5DeckX1, Y0 = E5DeckY0, Y1 = E5DeckY1, Z = E5DeckTop;
        Block(DeckS, X0, Y0, Z - 40.f, X1, Y1, Z, Deck);
        // the hull under it: planked sides falling to a ragged, broken keel over the tear, resting on the bank to the east
        for (const float Yh : {Y0, Y1})
        {
            const float S = Yh == Y0 ? -1.f : 1.f;
            for (int32 K = 0; K < 18; ++K)
            {
                const float Xa = X0 + (X1 - X0) * K / 18.f, Xb = X0 + (X1 - X0) * (K + 1) / 18.f;
                const float Drop = Xa < E5TearX1 ? 700.f + 900.f * Noise(Xa / 300.f, S) : Z - G + 30.f;
                Block(DeckS, Xa, Yh - (S < 0 ? 20.f : 0.f), Z - Drop, Xb + 1.f, Yh + (S > 0 ? 20.f : 0.f), Z, DeckDark);
            }
        }
        // its broken west end: splintered planks sticking out over the tear
        for (int32 K = 0; K < 11; ++K) { const float Y = Y0 + 80.f + K * 160.f, L = R.FRandRange(30.f, 160.f); DeckS.Box(FVector(X0 - L * .5f, Y, Z - 6.f), FVector(L * .5f, 9.f, 5.f), R.FRandRange(-6.f, 6.f), DeckDark); }
        // bulwarks and their rail along both sides (not across the broken end, nor the east end where the sail hangs)
        for (const float Yb : {Y0 + 10.f, Y1 - 10.f})
        {
            Block(DeckS, X0 + 200.f, Yb - 10.f, Z, X1 - 120.f, Yb + 10.f, Z + 75.f, DeckDark);
            Block(DeckS, X0 + 200.f, Yb - 16.f, Z + 75.f, X1 - 120.f, Yb + 16.f, Z + 88.f, Deck);
            for (float X = X0 + 260.f; X < X1 - 140.f; X += 180.f) Block(DeckS, X - 7.f, Yb - 14.f, Z, X + 7.f, Yb + 14.f, Z + 80.f, DeckDark);
        }
        // the hatch's grating, the mast stump with its iron hoops, a cannon on its carriage, coiled rope, a barrel
        Block(Props, 110900.f, 1450.f, Z, 111500.f, 2150.f, Z + 2.f, DeckDark);   // (flush: a hatch he walks over)
        for (float X = 110930.f; X < 111480.f; X += 46.f) Block(Props, X, 1460.f, Z + 2.f, X + 10.f, 2140.f, Z + 3.f, FColor(40, 30, 22, 0));
        const FVector2D Mast[] = {{0, 0}, {30, -8}, {36, -60}, {38, -200}, {40, -(Z - G)}, {0, -(Z - G)}};
        Timber.Lathe(FVector(111900.f, E4Lane, Z + 200.f), Mast, 14, Oaken);
        for (const float Zh : {Z + 40.f, Z + 120.f}) { const FVector2D Hoop[] = {{40, 0}, {40, -8}}; Iron_.Lathe(FVector(111900.f, E4Lane, Zh), Hoop, 14, Iron); }
        for (const float Yc : {Y0 + 140.f, Y1 - 140.f})
        {
            const float S = Yc < E4Lane ? -1.f : 1.f;
            Timber.Box(FVector(110300.f, Yc, Z + 22.f), FVector(55, 40, 22), 0.f, Oaken);
            const FVector2D Barrel_[] = {{0, 0}, {11, 0}, {14, -40}, {18, -150}, {0, -150}};
            Iron_.Lathe(FVector(110300.f, Yc + S * 40.f, Z + 58.f), Barrel_, 10, Iron);
        }
        const FVector2D Coil[] = {{0, 0}, {30, 0}, {32, -14}, {30, -16}, {0, -16}};
        Props.Lathe(FVector(112200.f, 2350.f, Z + 16.f), Coil, 14, FColor(160, 130, 90, 0));
        Barrel(FVector(112300.f, 1250.f, Z), 1.f);
        // the torn sail over the east end, down to the sand: he climbs down it (or drops)
        Cloth(Cloths, FVector(X1 + 4.f, SailY, Z + 10.f), FVector::RightVector, FVector::ForwardVector, 150.f, Z - G + 10.f, Canvas, Canvas, 4.1f, true);
        Iron_.Box(FVector(X1 + 6.f, SailY, Z + 8.f), FVector(4.f, 100.f, 4.f), 0.f, FColor(120, 100, 70, 0));
        FChuckClimbable C;
        C.Foot = DesertWorld(FVector(X1 + 20.5f, SailY, G)); C.TopZ = DesertWorld(FVector(0, 0, Z)).Z; C.Out = FVector::ForwardVector; C.HalfWidth = 55.f;
        C.Lip = DesertWorld(FVector(X1, SailY, Z));
        AddChuckClimbable(C); ++E5Climbs;
    }
    // the east patch: a few stones, scrub and blown sand, then the rock that closes it (E6 lies past it)
    // two broken rows of weathered rock: a low front row over the patch's end, a taller one behind it (not one sheer wall)
    for (int32 Row = 0; Row < 2; ++Row)
        for (int32 I = 0; I < (Row ? 9 : 13); ++I)
        {
            const float Rad = Row ? R.FRandRange(900.f, 1300.f) : R.FRandRange(420.f, 760.f);
            const float X = E5EastX1 + (Row ? 2600.f : Rad * .45f) + R.FRandRange(-250.f, 250.f), Y = (Row ? -2600.f : -1400.f) + I * (Row ? 1100.f : 470.f) + R.FRandRange(-120.f, 120.f);
            const float Top = G + (Row ? R.FRandRange(2600.f, 4400.f) : R.FRandRange(900.f, 2300.f));
            // (12-23: they were smooth lathed domes, seen over the castle's wall) a crag: buttresses and gullies round it, ledges
            // up it where harder beds stand out, a broken flat top
            const float Squash = R.FRandRange(.65f, 1.f), Seed = R.FRandRange(0.f, 90.f), Hgt = Top - G + 2400.f; constexpr int32 Na = 44, Nz = 34; TArray<FVector> Pp; Pp.SetNum((Nz + 1) * Na);
            for (int32 K = 0; K <= Nz; ++K) for (int32 J = 0; J < Na; ++J)
            {
                const float A = UE_TWO_PI * J / Na, Cx = FMath::Cos(A), Sx = FMath::Sin(A), Dn = Hgt * FMath::Pow(float(K) / Nz, 1.35f), Zz = Top - Dn;
                const float Butt = Noise(Cx * 2.4f + Seed, Sx * 2.4f + Zz / 5200.f), Gully = FMath::Abs(Noise(Cx * 5.5f + Seed * 2.f, Sx * 5.5f + Zz / 2600.f) - .5f) * 2.f, Bed = Noise(Zz / 210.f, Y / 9000.f + 4.f);
                const float Rr = Rad * (.82f + .3f * Dn / Hgt + .5f * (Butt - .5f) + .22f * (Gully - .4f) + .13f * (FMath::SmoothStep(.42f, .58f, Bed) - .5f)) * FMath::Lerp(.9f, 1.f, FMath::Min(1.f, Dn / 120.f));
                const float Rim = K ? 0.f : 260.f * (Noise(Cx * 3.1f + Seed, Sx * 3.1f) - .5f);
                Pp[K * Na + J] = FVector(X + Cx * Rr, Y + Sx * Rr * Squash, Zz + Rim * (Row ? 1.f : .5f));
            }
            const FColor Rk(240, 227, 207, 255);
            for (int32 K = 0; K < Nz; ++K) for (int32 J = 0; J < Na; ++J)
            {
                const FVector& P0 = Pp[K * Na + J]; const FVector& P1 = Pp[K * Na + (J + 1) % Na]; const FVector& P2 = Pp[(K + 1) * Na + (J + 1) % Na]; const FVector& P3 = Pp[(K + 1) * Na + J];
                FVector Nn = FVector::CrossProduct(P1 - P3, P2 - P0).GetSafeNormal(); if (FVector::DotProduct(Nn, FVector((P0.X + P2.X) * .5f - X, (P0.Y + P2.Y) * .5f - Y, 0.f)) < 0.f) Nn = -Nn;
                Isle.Face(P0, P1, P2, P3, Nn, Rk, 600.f);
            }
            for (int32 J = 0; J < Na; ++J) { const FVector Ce(X, Y, Top + 30.f); Isle.Face(Ce, Pp[J], Pp[(J + 1) % Na], Ce, FVector::UpVector, Rk, 600.f); }
        }

    // ---- across the Astral to the south: a castle on its own torn island (the courtyard's world, seen whole; no way to it)
    {
        const FVector C0 = E5CastleAt;
        // (12-23: its island is DesertCastle.cpp's, wooded)
        Block(Castle, C0.X - 900.f, C0.Y - 700.f, C0.Z, C0.X + 900.f, C0.Y + 700.f, C0.Z + 1100.f, Ashlar);       // the curtain
        Block(Castle, C0.X - 450.f, C0.Y - 400.f, C0.Z, C0.X + 450.f, C0.Y + 400.f, C0.Z + 2400.f, Ashlar);       // the keep
        for (float A = -450.f; A < 450.f; A += 110.f) for (const float S : {-1.f, 1.f})
            Block(Castle, C0.X + A, C0.Y + S * 400.f - (S > 0 ? 40.f : 0.f), C0.Z + 2400.f, C0.X + A + 60.f, C0.Y + S * 400.f + (S < 0 ? 40.f : 0.f), C0.Z + 2510.f, Ashlar);
        for (const FVector2D Off : {FVector2D(-900, -700), FVector2D(900, -700), FVector2D(-900, 700), FVector2D(900, 700), FVector2D(0, -760)})
        {
            const FVector Tc(C0.X + Off.X, C0.Y + Off.Y, C0.Z);
            const float H = Off.X == 0 ? 2200.f : 1700.f;
            const FVector2D TowerProf[] = {{0, 0}, {230, 0}, {230, -H}, {0, -H}};
            Castle.Lathe(Tc + FVector(0, 0, H), TowerProf, 14, Ashlar);
            const FVector2D Roof[] = {{0, 0}, {40, -180}, {260, -760}, {0, -760}};
            Castle.Lathe(Tc + FVector(0, 0, H + 760.f), Roof, 14, Roofing);
        }
    }

    // the slick round the ship's length of deck and round the slab of Hell over the tear's north end
    VeilLine(5, {{E5DeckX0 - 30.f, E5DeckY0 - 34.f, E5DeckTop - 50.f}, {E5DeckX1 + 24.f, E5DeckY0 - 34.f, E5DeckTop - 50.f}, {E5DeckX1 + 24.f, E5DeckY1 + 34.f, E5DeckTop - 50.f}, {E5DeckX0 - 30.f, E5DeckY1 + 34.f, E5DeckTop - 50.f}}, 190.f, true);
    { TArray<FVector> L; for (int32 K = 0; K < 28; ++K) { const float A = UE_TWO_PI * K / 28.f; L.Add(FVector(108900.f + 1800.f * FMath::Cos(A), 5700.f + 1330.f * FMath::Sin(A), 1250.f)); } VeilLine(5, L, 280.f, true); }

    Emit(TEXT("E5Sand"), Sand, TEXT("M_DesertWindSand"), true, true)->ComponentTags.Add(TEXT("Sand"));
    Emit(TEXT("E5Crust"), Crust, TEXT("M_DesertWeatheredRock"), false, true);
    Emit(TEXT("E5Walls"), Stone, TEXT("M_DesertCourt"), true, true);
    Emit(TEXT("E5Yard"), Floor, TEXT("M_DesertCourt"), true, true);
    Emit(TEXT("E5Deck"), DeckS, TEXT("M_DesertCourt"), true, true);
    Emit(TEXT("E5Spar"), SparV, TEXT("M_DesertCourt"), false, true);
    Emit(TEXT("E5Gates"), Gate, TEXT("M_DesertPaint"), true, true);
    Emit(TEXT("E5Iron"), Iron_, TEXT("M_DesertPaint"), false, true);
    Emit(TEXT("E5Banners"), Banners, TEXT("M_DesertBanner"), false, true);
    Emit(TEXT("E5Cloth"), Cloths, TEXT("M_DesertPaint"), false, true);
    Emit(TEXT("E5Props"), Props, TEXT("M_DesertPaint"), true, true);
    Emit(TEXT("E5Lava"), Lava, TEXT("/Game/Art/Phlegethos/M_PhlegLava.M_PhlegLava"), false, false);
    Emit(TEXT("E5Basalt"), Basalt, TEXT("/Game/Art/Phlegethos/M_PhlegBasalt.M_PhlegBasalt"), true, true);
    Emit(TEXT("E5Astral"), Sea, TEXT("/Game/Art/Materials/M_AstralDepth.M_AstralDepth"), false, false);
    Emit(TEXT("E5Rock"), Isle, TEXT("M_DesertWeatheredRock"), true, true);
    Emit(TEXT("E5Castle"), Castle, TEXT("M_DesertCourt"), false, true);
    Emit(TEXT("E5Woodland"), Forest, TEXT("M_DesertWood"), false, true);
    Emit(TEXT("E5Earth"), Earth, TEXT("M_DesertWeatheredRock"), false, true);
    Emit(TEXT("E5Timber"), Timber, TEXT("M_DesertCourt"), true, true);
    BuildCastleWoods();
    if (UProceduralMeshComponent* H = Emit(TEXT("E5Walking"), Hidden, TEXT("M_DesertCourt"), true, false)) H->SetVisibility(false);

    // the lava fall's glow and roar, and its embers
    auto* Glow = NewObject<UPointLightComponent>(this);
    Glow->SetupAttachment(RootComponent); Glow->SetRelativeLocation({108600, 4300, 1500});
    Glow->SetLightColor(FLinearColor(1, .3f, .07f)); Glow->SetIntensityUnits(ELightUnits::Candelas);
    Glow->SetAttenuationRadius(2600); Glow->SetIntensity(160); Glow->SetCastShadows(false); Glow->SetVisibility(false); Glow->RegisterComponent(); Day.Add(Glow);
    if (auto* Roar = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_ForgeLoop_00.SFX_ForgeLoop_00")))
    {
        auto* Audio = NewObject<UAudioComponent>(this);
        Audio->SetupAttachment(RootComponent); Audio->SetRelativeLocation({108600, 4500, 1800});
        Audio->bAutoActivate = false; Audio->bAutoDestroy = false; Audio->SetSound(Roar); Audio->SetVolumeMultiplier(.45f); Audio->SetPitchMultiplier(.62f);
        Audio->bOverrideAttenuation = true; auto& Att = Audio->AttenuationOverrides;
        Att.bAttenuate = true; Att.bSpatialize = true; Att.AttenuationShape = EAttenuationShape::Sphere; Att.AttenuationShapeExtents = FVector(600, 0, 0); Att.FalloffDistance = 3200;
        Audio->RegisterComponent(); Loops.Add(Audio);
    }
    else ++Missing;
    auto* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* Ember = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Phlegethos/M_PhlegEmber.M_PhlegEmber"));
    if (!Plane || !Ember) { ++Missing; return; }
    E5Embers = NewObject<UInstancedStaticMeshComponent>(this, TEXT("E5Cinders"));
    E5Embers->SetupAttachment(RootComponent); E5Embers->SetStaticMesh(Plane); E5Embers->SetMaterial(0, Ember);
    E5Embers->SetCollisionEnabled(ECollisionEnabled::NoCollision); E5Embers->NumCustomDataFloats = 1; E5Embers->SetCastShadow(false); E5Embers->RegisterComponent();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E5_BUILT merlons=%d banners=%d swords=%d props=%d climbs=%d"), E5Merlons, E5Banners, E5Swords, E5Props, E5Climbs);
}

void ADesertSetting::TickEast5()
{
    if (!E5Embers) return;
    auto* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); if (!Cam) return;
    const FVector Eye = DesertLocal(Cam->GetCameraLocation());
    if (Eye.X < 101500.f || Eye.X > 118000.f || Eye.Y < -6000.f || Eye.Y > 9000.f) { if (E5Embers->GetInstanceCount()) E5Embers->ClearInstances(); return; }
    // sparks thrown off the falling lava, drifting up the tear on its heat
    const float Clock = GetWorld()->GetTimeSeconds();
    FRandomStream R(13505); constexpr int32 Count = 260;
    TArray<FTransform> Frames; Frames.Reserve(Count);
    const bool bInit = !E5Embers->GetInstanceCount();
    for (int32 I = 0; I < Count; ++I)
    {
        const float Age = FMath::Frac(Clock / R.FRandRange(3.f, 7.f) + R.FRand());
        const FVector P(R.FRandRange(108100.f, 109100.f) + 120.f * Age, 4500.f - Age * R.FRandRange(200.f, 900.f), R.FRandRange(-1500.f, 2200.f) + Age * R.FRandRange(300.f, 900.f));
        const float Size = R.FRandRange(.02f, .06f) * FMath::Sin(PI * Age);
        Frames.Emplace(FRotationMatrix::MakeFromZ(Eye - P).ToQuat(), P, FVector(Size));
    }
    if (bInit) { E5Embers->AddInstances(Frames, false, false); for (int32 I = 0; I < Count; ++I) E5Embers->SetCustomDataValue(I, 0, I % 4 ? .8f : .35f, I == Count - 1); }
    else E5Embers->BatchUpdateInstancesTransforms(0, Frames, false, true, true);
}

void ADesertSetting::WakeEast5()
{
    // Five knights walking their rounds of the yard, each kept to it (its leash the yard inside the walls).
    E5Knights = 0;
    const FBox2D Yard(FVector2D(CourtX0 + T + 60.f, CourtY0 + T + 60.f), FVector2D(CourtX1 - T - 60.f, CourtY1 - T - 60.f));
    const TArray<TArray<FVector2D>> Rounds = {
        {{103000, 700}, {103000, 3200}, {104100, 3200}, {104100, 900}},          // the west half, round the well
        {{105300, 1100}, {106350, 1100}, {106350, 3250}, {105300, 3250}},        // the east half
        {{104100, 60}, {106350, 60}},                                             // up and down by the stair's foot
        {{104900, 3550}, {106300, 3550}},                                         // along the north wall, past the banner
        {{102800, 1800}, {104300, 1800}, {106400, 1800}, {104300, 2050}},        // across the middle from the gate
    };
    for (int32 I = 0; I < Rounds.Num(); ++I)
    {
        FTempleSkeletonPost Post; Post.Kind = 7; Post.Space = TEXT("desert_court"); Post.bDormant = false; Post.Leash = Yard;
        static const int32 First[] = {0, 1, 0, 1, 2};   // where each stands at first (the fifth off the way in from the gate)
        const FVector2D Start = Rounds[I][First[I]];
        Post.Feet = DesertWorld(FVector(Start.X, Start.Y, G)); Post.Yaw = I * 70.f;
        for (const FVector2D& P : Rounds[I]) Post.Route.Add(DesertWorld(FVector(P.X, P.Y, G)));
        if (ATempleSkeleton* K = ATempleSkeleton::SpawnAt(GetWorld(), Post)) { Life.Add(K); ++E5Knights; }
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E5_LIFE knights=%d"), E5Knights);
}
