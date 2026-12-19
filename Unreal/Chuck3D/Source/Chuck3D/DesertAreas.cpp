// The Collided Desert, slice 2: the four opening areas (Claude, 2026-12-16; docs/regions/COLLIDED-DESERT.md, docs/regions/DESERT-OVERNIGHT.md).
// After the 2D game's PHASE-13.md sections 4-6 and its maps (placed by Tools/make_desert_areas_data.py, DesertAreasData.h):
//  - the orc camp in the north canyon: hide tents, weapon racks, a war drum, burnt-out fire pits in scorched ground, scratchable
//    sacks, orcs (some asleep by the fires, the rest on their feet) kept to the canyon;
//  - the oasis in the west cove: a pool (carved in DesertLayout.h), green turf round it, palms, reeds, scratchable cigarette grass,
//    no enemies;
//  - the undead ruins on the south pan: one building, its walls standing and broken round rooms and a courtyard, great pillars, the
//    one gate arch still whole, columns standing and fallen, spilled blocks, the chest in the courtyard, skeletons kept to the ruin;
//  - dry scrub and a few dead acacias over the whole opening desert.
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "DesertAreasData.h"
#include "DesertSack.h"
#include "FeyMesh.h"
#include "FeyHagChest.h"
#include "GrassTuft.h"
#include "TempleSkeleton.h"
#include "ChultTempleInterior.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace DesertAreasData;

namespace
{
    float Ground(float X, float Y) { return Desert::SandZ(X, Y); }
    FColor Lin(int32 R, int32 G, int32 B, bool bWeave) { return FColor(uint8(R), uint8(G), uint8(B), bWeave ? 255 : 0); }
    FColor Vary(const FColor& C, FRandomStream& R, float By) { const float K = R.FRandRange(1.f - By, 1.f + By); return FColor(uint8(FMath::Clamp(C.R * K, 0.f, 255.f)), uint8(FMath::Clamp(C.G * K, 0.f, 255.f)), uint8(FMath::Clamp(C.B * K, 0.f, 255.f)), C.A); }
    // A sheet laid over the sand (scorch, ash, turf): a polar grid round Centre whose rim is Radius(angle), lifted Lift over the sand.
    void Drape(FMapSurf& S, const FVector2D& Centre, TFunctionRef<float(float)> Radius, TFunctionRef<FColor(const FVector2D&, float)> Colour, float Lift, int32 Rings = 6, int32 Segs = 28)
    {
        const int32 Mid = S.Vert(FVector(Centre.X, Centre.Y, Ground(Centre.X, Centre.Y) + Lift), FVector::UpVector, FVector2D::ZeroVector, Colour(Centre, 0.f));
        TArray<int32> Prev;
        for (int32 K = 1; K <= Rings; ++K)
        {
            TArray<int32> Cur; const float T = float(K) / Rings;
            for (int32 J = 0; J < Segs; ++J)
            {
                const float A = UE_TWO_PI * J / Segs, Rr = Radius(A) * T; const FVector2D Q = Centre + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Rr;
                const float E = 25.f; const FVector Nn = FVector(Ground(Q.X - E, Q.Y) - Ground(Q.X + E, Q.Y), Ground(Q.X, Q.Y - E) - Ground(Q.X, Q.Y + E), 2.f * E).GetSafeNormal();
                Cur.Add(S.Vert(FVector(Q.X, Q.Y, Ground(Q.X, Q.Y) + Lift), Nn, FVector2D::ZeroVector, Colour(Q, T)));
            }
            for (int32 J = 0; J < Segs; ++J)
            {
                if (K == 1) S.TriFacing(Mid, Cur[J], Cur[(J + 1) % Segs], FVector::UpVector);
                else { S.TriFacing(Prev[J], Cur[J], Cur[(J + 1) % Segs], FVector::UpVector); S.TriFacing(Prev[J], Cur[(J + 1) % Segs], Prev[(J + 1) % Segs], FVector::UpVector); }
            }
            Prev = Cur;
        }
    }
    // A stone: a squashed lumpy ball.
    void Stone(FMapSurf& S, const FVector& At, const FVector& Rad, float Seed, const FColor& Col)
    {
        constexpr int32 Ns = 10, Nr = 6; TArray<int32> Grid;
        for (int32 I = 0; I <= Nr; ++I) for (int32 J = 0; J <= Ns; ++J)
        {
            const float Th = PI * I / Nr, Ph = UE_TWO_PI * (J % Ns) / Ns; const FVector D(FMath::Sin(Th) * FMath::Cos(Ph), FMath::Sin(Th) * FMath::Sin(Ph), FMath::Cos(Th));
            const float L = 1.f + .22f * (Desert::Noise(D.X * 2.f + Seed, D.Y * 2.f + D.Z * 1.7f) - .5f) * 2.f;
            Grid.Add(S.Vert(At + D * Rad * L, D, FVector2D::ZeroVector, Col));
        }
        for (int32 I = 0; I < Nr; ++I) for (int32 J = 0; J < Ns; ++J)
        {
            const int32 A = Grid[I * (Ns + 1) + J], B = Grid[I * (Ns + 1) + J + 1], C = Grid[(I + 1) * (Ns + 1) + J + 1], D = Grid[(I + 1) * (Ns + 1) + J];
            const FVector Out = (S.V[A] + S.V[C]) * .5f - At;   // (the poles' rows meet in a point: no zero-area triangles there, for the collision)
            if (I > 0) S.TriFacing(A, B, C, Out);
            if (I < Nr - 1) S.TriFacing(A, C, D, Out);
        }
    }
    // A strip with two sides of geometry (a leaf, a frond, a rag): along a path, its width by Wf(t), its up the given side vector.
    void Strip(FMapSurf& S, TArrayView<const FVector> Path, TArrayView<const FVector> Side, TFunctionRef<float(float)> Wf, const FColor& Col)
    {
        TArray<int32> L, R;
        for (int32 I = 0; I < Path.Num(); ++I)
        {
            const float T = float(I) / FMath::Max(Path.Num() - 1, 1); const FVector Along = (Path[FMath::Min(I + 1, Path.Num() - 1)] - Path[FMath::Max(I - 1, 0)]).GetSafeNormal();
            const FVector Nn = FVector::CrossProduct(Along, Side[I]).GetSafeNormal(); const float Wd = Wf(T);
            L.Add(S.Vert(Path[I] - Side[I] * Wd, Nn, FVector2D(0, T), Col)); R.Add(S.Vert(Path[I] + Side[I] * Wd, Nn, FVector2D(1, T), Col));
        }
        for (int32 I = 0; I + 1 < Path.Num(); ++I) S.TriFacing(L[I], R[I], R[I + 1], S.N[L[I]]), S.TriFacing(L[I], R[I + 1], L[I + 1], S.N[L[I]]);
    }
}

// ---------------------------------------------------------------- scrub and dead acacias over the opening desert
void ADesertSetting::BuildScrub()
{
    FMapSurf S; FRandomStream R(31216);
    const FColor Twig = Lin(104, 86, 64, false), Dry = Lin(132, 118, 74, false), Grey = Lin(150, 140, 120, false);
    auto Bush = [&](float X, float Y, float Size)
    {
        const float Z = Ground(X, Y) - 4.f; const int32 Stems = R.RandRange(7, 12);
        for (int32 K = 0; K < Stems; ++K)
        {
            const float A = R.FRandRange(0.f, UE_TWO_PI), Out = R.FRandRange(.35f, 1.f), Up = R.FRandRange(.5f, 1.f);
            const FVector Base(X + R.FRandRange(-6.f, 6.f), Y + R.FRandRange(-6.f, 6.f), Z);
            const FVector Tip = Base + FVector(FMath::Cos(A) * Out, FMath::Sin(A) * Out, Up).GetSafeNormal() * Size * R.FRandRange(.7f, 1.1f);
            const FVector Mid = (Base + Tip) * .5f + FVector(R.FRandRange(-8.f, 8.f), R.FRandRange(-8.f, 8.f), R.FRandRange(0.f, 8.f));
            const FVector Pts[] = {Base, Mid, Tip}; S.Pipe(Pts, 1.6f, .4f, 4, 2, Twig, R.FRandRange(0.f, 9.f));
            // little dry leaf clusters at the tips
            if (R.FRand() < .7f) Stone(S, Tip, FVector(Size * .1f, Size * .1f, Size * .07f), R.FRandRange(0.f, 9.f), Vary(Dry, R, .15f));
        }
    };
    auto Acacia = [&](float X, float Y)
    {
        const float Z = Ground(X, Y) - 20.f, H = R.FRandRange(300.f, 420.f), Lean = R.FRandRange(0.f, UE_TWO_PI);
        const FVector Base(X, Y, Z), Fork = Base + FVector(FMath::Cos(Lean) * 40.f, FMath::Sin(Lean) * 40.f, H * .45f);
        const FVector Trunk[] = {Base, Base + FVector(0, 0, H * .2f), Fork}; S.Pipe(Trunk, 16.f, 10.f, 7, 3, Grey, R.FRandRange(0.f, 9.f));
        for (int32 K = 0; K < 5; ++K)
        {
            const float A = Lean + K * 1.26f + R.FRandRange(-.3f, .3f), L = R.FRandRange(160.f, 260.f);
            const FVector End = Fork + FVector(FMath::Cos(A) * L, FMath::Sin(A) * L, H * R.FRandRange(.35f, .6f));
            const FVector Br[] = {Fork, (Fork + End) * .5f + FVector(0, 0, 30.f), End}; S.Pipe(Br, 8.f, 2.f, 5, 3, Grey, R.FRandRange(0.f, 9.f));
            for (int32 T = 0; T < 3; ++T) { const float B = A + R.FRandRange(-1.f, 1.f); const FVector Tw[] = {End, End + FVector(FMath::Cos(B) * 70.f, FMath::Sin(B) * 70.f, R.FRandRange(-10.f, 30.f))}; S.Pipe(Tw, 2.f, .5f, 4, 1, Grey, 1.f); }
        }
    };
    // the 2D game's scrub cells in the camp, then sparse bushes over the flat sand (never on a slipface, never in the slot canyon)
    for (int32 I = 0; I < CampScrubN; ++I) if (Desert::Walk(CampScrub[I][0], CampScrub[I][1]) > 200.f) { Bush(CampScrub[I][0], CampScrub[I][1], R.FRandRange(45.f, 70.f)); ++Scrubs; }
    for (int32 Try = 0; Try < 900 && Scrubs < 110; ++Try)
    {
        const float X = R.FRandRange(-20000.f, 9000.f), Y = R.FRandRange(-20000.f, 19000.f); if (Desert::Walk(X, Y) < 600.f || Desert::Slot(X, Y) > .05f) continue;
        const float E = 60.f, Gx = (Ground(X + E, Y) - Ground(X - E, Y)) / (2.f * E), Gy = (Ground(X, Y + E) - Ground(X, Y - E)) / (2.f * E);
        if (FMath::Sqrt(Gx * Gx + Gy * Gy) > .25f || Desert::PoolBank(X, Y) > .05f) continue;
        if (FVector2D::Distance(FVector2D(X, Y), FVector2D(1500.f, 14800.f)) < 3000.f || FVector2D::Distance(FVector2D(X, Y), FVector2D(0.f, -15200.f)) < 4200.f) continue;   // (not in the camp's middle or over the ruin)
        Bush(X, Y, R.FRandRange(30.f, 62.f)); ++Scrubs;
    }
    for (const FVector2D& A : {FVector2D(-4200.f, -5200.f), FVector2D(5200.f, 4800.f), FVector2D(-12400.f, 4300.f), FVector2D(4800.f, -12000.f), FVector2D(-1200.f, 11600.f), FVector2D(-17900.f, -1100.f)})
        if (Desert::Walk(A.X, A.Y) > 300.f) { Acacia(A.X, A.Y); ++Acacias; }
    UProceduralMeshComponent* M = Emit(TEXT("DesertScrub"), S, TEXT("M_DesertPaint"), false, true);
    M->SetCullDistance(16000.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SCRUB bushes=%d acacias=%d"), Scrubs, Acacias);
}

// ---------------------------------------------------------------- the natural arch over the hub's south-east (slice 2)
void ADesertSetting::BuildArch()
{
    FMapSurf S; const FColor Rock(255, 248, 240, 255);   // (alpha 1: M_DesertRock's strata)
    const FVector2D A = Desert::ArchA(), B = Desert::ArchB(); const float Za = Ground(A.X, A.Y), Zb = Ground(B.X, B.Y);
    TArray<FVector> Path; TArray<float> Radii; constexpr int32 N = 40;
    for (int32 I = 0; I <= N; ++I)
    {
        const float T = -.07f + 1.14f * I / N, Tc = FMath::Clamp(T, 0.f, 1.f); const FVector2D Q = FMath::Lerp(A, B, T);
        const float Up = Desert::ArchRise * FMath::Pow(FMath::Max(FMath::Sin(PI * Tc), 0.f), .72f) - (T < 0.f || T > 1.f ? 260.f * FMath::Abs(T < 0.f ? T : T - 1.f) / .07f : 0.f);
        Path.Add(FVector(Q.X, Q.Y, FMath::Lerp(Za, Zb, Tc) - 80.f + Up));
        Radii.Add(FMath::Lerp(330.f, 165.f, FMath::Pow(FMath::Max(FMath::Sin(PI * Tc), 0.f), .6f)));
    }
    S.PipeR(Path, Radii, 14, Rock, 7.3f, .32f);
    // its feet: broad buttresses of the same rock, half buried
    Stone(S, FVector(A.X, A.Y, Za + 60.f) + FVector((A - B).GetSafeNormal() * 150.f, 0.f), FVector(520.f, 430.f, 330.f), 2.1f, Rock);
    Stone(S, FVector(B.X, B.Y, Zb + 60.f) + FVector((B - A).GetSafeNormal() * 150.f, 0.f), FVector(480.f, 420.f, 300.f), 4.7f, Rock);
    Emit(TEXT("DesertArch"), S, TEXT("M_DesertRock"), true, true);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_ARCH span=%.0f rise=%.0f"), FVector2D::Distance(A, B), Desert::ArchRise);
}

// ---------------------------------------------------------------- the orc camp
void ADesertSetting::BuildCamp()
{
    FMapSurf S, Hides; FRandomStream R(41216);
    const FColor Pole = Lin(96, 70, 44, false), Bone = Lin(212, 198, 166, false), Rope = Lin(120, 96, 62, true), Ash = Lin(70, 66, 60, false), Char = Lin(30, 26, 22, false);
    const FColor HideTones[] = {Lin(150, 112, 74, true), Lin(126, 90, 58, true), Lin(168, 132, 92, true), Lin(110, 80, 56, true)};
    // ---- the tents: ridge tents of stitched hides, the ridge along X (the 2D tents stand three tiles wide), the camp's side open
    for (int32 I = 0; I < CampTentN; ++I)
    {
        const float X = CampTent[I][0], Y = CampTent[I][1], Z0 = Ground(X, Y); const float L = 300.f, Wd = 210.f, Ht = 270.f;
        const bool bOpenEast = X < 1500.f;   // (the open end toward the camp's middle)
        auto G = [&](float Lx, float Ly) { return Ground(X + Lx, Y + Ly); };
        // the two roof panels: patches of hide in a 4 x 3 grid, each its own tone, sagging between the poles, the hem ragged
        for (int32 Side = -1; Side <= 1; Side += 2)
        {
            constexpr int32 Nx = 16, Nz = 8; TArray<int32> Grid;
            for (int32 Iz = 0; Iz <= Nz; ++Iz) for (int32 Ix = 0; Ix <= Nx; ++Ix)
            {
                const float U = float(Ix) / Nx, V = float(Iz) / Nz, Lx = -L + 2.f * L * U;
                const float Sag = 14.f * FMath::Sin(PI * U) * FMath::Sin(PI * V) + 4.f * Desert::Noise(Lx / 40.f + I, V * 5.f);
                const float Ly = Side * Wd * V * (1.f + .04f * Desert::Noise(Lx / 60.f, Side * 3.f)), Hem = V > .95f ? 8.f * Desert::Noise(Lx / 25.f, 2.f) : 0.f;
                const float Zr = Z0 + Ht, Zg = G(Lx, Side * Wd) + 4.f; const float Zz = FMath::Lerp(Zr, Zg, V) - Sag * .6f + Hem;
                const FVector P(X + Lx, Y + Ly - Side * Sag * .5f, Zz);
                const int32 Patch = (int32(U * 4.f) + int32(V * 3.f) * 2 + I) % 4;
                Grid.Add(Hides.Vert(P, FVector(0, Side * Ht, Wd).GetSafeNormal(), FVector2D(U, V), HideTones[Patch]));
            }
            for (int32 Iz = 0; Iz < Nz; ++Iz) for (int32 Ix = 0; Ix < Nx; ++Ix)
            {
                const int32 A = Grid[Iz * (Nx + 1) + Ix], B = A + 1, C = A + Nx + 2, D = A + Nx + 1;
                Hides.TriFacing(A, B, C, FVector(0, Side, 1)); Hides.TriFacing(A, C, D, FVector(0, Side, 1));
            }
        }
        // the closed end: a triangle of hide; the open end's flaps tied back to its poles
        {
            const float Ex = bOpenEast ? -L : L; const FVector Top(X + Ex, Y, Z0 + Ht), Lf(X + Ex, Y - Wd, G(Ex, -Wd) + 4.f), Rt(X + Ex, Y + Wd, G(Ex, Wd) + 4.f);
            const int32 A = Hides.Vert(Top, FVector(bOpenEast ? -1 : 1, 0, 0), FVector2D::ZeroVector, HideTones[(I + 1) % 4]), B = Hides.Vert(Lf, FVector(bOpenEast ? -1 : 1, 0, 0), FVector2D::ZeroVector, HideTones[(I + 1) % 4]), C = Hides.Vert(Rt, FVector(bOpenEast ? -1 : 1, 0, 0), FVector2D::ZeroVector, HideTones[(I + 1) % 4]);
            Hides.TriFacing(A, B, C, FVector(bOpenEast ? -1 : 1, 0, 0));
            const float Ox = bOpenEast ? L : -L;
            for (int32 Side = -1; Side <= 1; Side += 2)
            {
                const FVector F0(X + Ox, Y, Z0 + Ht - 10.f), F1(X + Ox + (bOpenEast ? 30.f : -30.f), Y + Side * Wd * .9f, Z0 + 80.f), F2(X + Ox + (bOpenEast ? 12.f : -12.f), Y + Side * Wd * 1.05f, G(Ox, Side * Wd) + 4.f);
                const int32 A2 = Hides.Vert(F0, FVector(0, Side, 0), FVector2D::ZeroVector, HideTones[(I + 2) % 4]), B2 = Hides.Vert(F1, FVector(0, Side, 0), FVector2D::ZeroVector, HideTones[(I + 2) % 4]), C2 = Hides.Vert(F2, FVector(0, Side, 0), FVector2D::ZeroVector, HideTones[(I + 2) % 4]);
                Hides.TriFacing(A2, B2, C2, FVector(bOpenEast ? 1 : -1, Side, 0));
            }
            // a bedroll and a sack's shape inside, a skull hung over the door
            S.Box(FVector(X + (bOpenEast ? -120.f : 120.f), Y + 60.f, G(0, 60) + 6.f), FVector(90.f, 38.f, 7.f), 4.f, Vary(HideTones[3], R, .1f));
            Stone(S, FVector(X + Ox + (bOpenEast ? 6.f : -6.f), Y, Z0 + Ht - 36.f), FVector(11.f, 9.f, 10.f), 3.f + I, Bone);
        }
        // the poles: a forked upright at each end, the ridge pole over them, its ends out past the hides
        for (const float Ex : {-L, L}) { const FVector Up[] = {FVector(X + Ex, Y, G(Ex, 0) - 30.f), FVector(X + Ex, Y, Z0 + Ht + 22.f)}; S.Pipe(Up, 5.f, 4.f, 6, 1, Pole, I + Ex); }
        { const FVector Ridge[] = {FVector(X - L - 40.f, Y, Z0 + Ht + 4.f), FVector(X + L + 40.f, Y, Z0 + Ht + 4.f)}; S.Pipe(Ridge, 4.5f, 4.f, 6, 1, Pole, I * 3.f); }
        // guy ropes to stakes
        for (const float Ex : {-L - 10.f, L + 10.f}) for (int32 Side = -1; Side <= 1; Side += 2)
        {
            const FVector Stake(X + Ex * 1.25f, Y + Side * (Wd + 90.f), G(Ex * 1.25f, Side * (Wd + 90.f)));
            const FVector Rp[] = {FVector(X + Ex, Y, Z0 + Ht + 10.f), Stake + FVector(0, 0, 18.f)}; S.Pipe(Rp, .9f, .9f, 4, 1, Rope, 1.f);
            const FVector St[] = {Stake - FVector(0, 0, 10.f), Stake + FVector(0, 0, 22.f)}; S.Pipe(St, 2.2f, 1.6f, 5, 1, Pole, 2.f);
        }
        ++Tents;
    }
    // ---- weapon racks: a pole frame, spears and bone clubs leaning on it
    for (int32 I = 0; I < CampRackN; ++I)
    {
        const float X = CampRack[I][0], Y = CampRack[I][1], Z0 = Ground(X, Y);
        for (const float Dx : {-90.f, 90.f}) { const FVector Up[] = {FVector(X + Dx, Y, Z0 - 20.f), FVector(X + Dx, Y, Z0 + 130.f)}; S.Pipe(Up, 4.f, 3.5f, 6, 1, Pole, Dx); }
        { const FVector Bar[] = {FVector(X - 100.f, Y, Z0 + 118.f), FVector(X + 100.f, Y, Z0 + 118.f)}; S.Pipe(Bar, 3.5f, 3.5f, 6, 1, Pole, 5.f); }
        for (int32 K = 0; K < 6; ++K)
        {
            const float Px = X - 75.f + K * 30.f; const FVector Foot(Px + R.FRandRange(-6.f, 6.f), Y - 34.f, Z0), Top(Px, Y + 3.f, Z0 + 150.f + R.FRandRange(-10.f, 30.f));
            const FVector Sp[] = {Foot, Top}; S.Pipe(Sp, 2.2f, 1.8f, 5, 1, K % 2 ? Pole : Bone, K);
            if (K % 2 == 0) { const FVector Hd[] = {Top, Top + (Top - Foot).GetSafeNormal() * 26.f}; S.Pipe(Hd, 3.2f, .3f, 4, 1, Lin(84, 80, 76, false), 1.f); }   // a spearhead
            else Stone(S, Foot + FVector(0, 0, 8.f), FVector(8.f, 8.f, 10.f), K, Bone);                                                            // a club's knob, down
        }
        ++Racks;
    }
    // ---- the war drum: a great hide drum on crossed legs, two bone beaters on its head
    for (int32 I = 0; I < CampDrumN; ++I)
    {
        const float X = CampDrum[I][0], Y = CampDrum[I][1], Z0 = Ground(X, Y);
        for (int32 K = 0; K < 4; ++K) { const float A = K * HALF_PI + .4f; const FVector Lg[] = {FVector(X + FMath::Cos(A) * 70.f, Y + FMath::Sin(A) * 70.f, Z0 - 10.f), FVector(X - FMath::Cos(A) * 18.f, Y - FMath::Sin(A) * 18.f, Z0 + 92.f)}; S.Pipe(Lg, 4.5f, 4.f, 6, 1, Pole, K); }
        const FVector2D Shell[] = {FVector2D(64.f, 60.f), FVector2D(70.f, 30.f), FVector2D(60.f, 0.f), FVector2D(48.f, -10.f)};
        S.Lathe(FVector(X, Y, Z0 + 92.f), Shell, 20, Lin(112, 76, 48, false));
        const FVector2D Head[] = {FVector2D(0.f, 61.f), FVector2D(66.f, 60.f)}; S.Lathe(FVector(X, Y, Z0 + 92.f), Head, 20, Lin(196, 166, 122, true));
        for (int32 K = 0; K < 2; ++K) { const FVector Bt[] = {FVector(X - 30.f + K * 40.f, Y - 20.f, Z0 + 154.f), FVector(X - 10.f + K * 50.f, Y + 30.f, Z0 + 158.f)}; S.Pipe(Bt, 2.2f, 2.8f, 5, 1, Bone, K); }
        ++Drums;
    }
    // ---- the fire pits: scorched ground ragged round each, a ring of stones, charred logs fallen in on cold ash; a spit over one
    FMapSurf Burn;
    for (int32 I = 0; I < CampFireN; ++I)
    {
        const float X = CampFire[I][0], Y = CampFire[I][1];
        Drape(Burn, FVector2D(X, Y), [&](float A) { return 420.f * (1.f + .14f * FMath::Sin(A * 3.f + I) + .09f * FMath::Sin(A * 7.f - I * 2.f)); },
            [&](const FVector2D& Q, float T) { const float K = FMath::SmoothStep(.55f, 1.f, T) * .9f + .1f * Desert::Noise(Q.X / 60.f, Q.Y / 60.f); return FColor(uint8(FMath::Lerp(40.f, 120.f, K)), uint8(FMath::Lerp(34.f, 92.f, K)), uint8(FMath::Lerp(30.f, 60.f, K)), 0); }, 1.6f);
        Drape(Burn, FVector2D(X, Y), [&](float A) { return 95.f * (1.f + .1f * FMath::Sin(A * 5.f + I)); }, [&](const FVector2D&, float T) { return T < .8f ? Ash : Lin(90, 84, 76, false); }, 3.f, 3, 18);
        for (int32 K = 0; K < 11; ++K) { const float A = UE_TWO_PI * K / 11 + R.FRandRange(-.1f, .1f); const FVector2D Q(X + FMath::Cos(A) * 108.f, Y + FMath::Sin(A) * 108.f); Stone(S, FVector(Q.X, Q.Y, Ground(Q.X, Q.Y) + 6.f), FVector(R.FRandRange(14.f, 20.f), R.FRandRange(12.f, 17.f), R.FRandRange(9.f, 13.f)), R.FRandRange(0.f, 9.f), Vary(Lin(140, 116, 88, false), R, .15f)); }
        for (int32 K = 0; K < 4; ++K)
        {
            const float A = R.FRandRange(0.f, UE_TWO_PI); const FVector C(X, Y, Ground(X, Y) + 8.f);
            const FVector Lg[] = {C + FVector(FMath::Cos(A) * 70.f, FMath::Sin(A) * 70.f, 6.f), C - FVector(FMath::Cos(A) * 20.f, FMath::Sin(A) * 20.f, -18.f)}; S.Pipe(Lg, 7.f, 5.f, 6, 2, Char, R.FRandRange(0.f, 9.f), nullptr, nullptr, .35f);
        }
        if (I == 1)
        {
            for (const float Dx : {-130.f, 130.f}) { const FVector Up[] = {FVector(X + Dx, Y, Ground(X + Dx, Y) - 15.f), FVector(X + Dx, Y, Ground(X, Y) + 120.f)}; S.Pipe(Up, 3.5f, 3.f, 5, 1, Pole, Dx); }
            const FVector Rod[] = {FVector(X - 150.f, Y, Ground(X, Y) + 112.f), FVector(X + 150.f, Y, Ground(X, Y) + 112.f)}; S.Pipe(Rod, 2.f, 2.f, 5, 1, Char, 1.f);
        }
        ++Fires;
    }
    // ---- bones: a few beasts' skulls and long bones over the camp's sand
    for (int32 K = 0; K < 16; ++K)
    {
        const float X = 1500.f + R.FRandRange(-5200.f, 5200.f), Y = 14800.f + R.FRandRange(-3600.f, 3600.f); if (Desert::Walk(X, Y) < 300.f) continue;
        const float Z = Ground(X, Y), A = R.FRandRange(0.f, UE_TWO_PI);
        if (K % 3 == 0) Stone(S, FVector(X, Y, Z + 8.f), FVector(16.f, 11.f, 10.f), K, Bone);
        else { const FVector Bn[] = {FVector(X, Y, Z + 3.f), FVector(X + FMath::Cos(A) * 55.f, Y + FMath::Sin(A) * 55.f, Z + 3.f)}; S.Pipe(Bn, 2.6f, 2.f, 5, 1, Bone, K); }
    }
    UProceduralMeshComponent* Tent = Emit(TEXT("DesertCampHides"), Hides, TEXT("M_DesertPaint"), true, true); (void)Tent;
    Emit(TEXT("DesertCampProps"), S, TEXT("M_DesertPaint"), true, true);
    UProceduralMeshComponent* B = Emit(TEXT("DesertCampBurn"), Burn, TEXT("M_DesertPaint"), false, false); B->SetCastShadow(false);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_CAMP tents=%d racks=%d drums=%d fires=%d"), Tents, Racks, Drums, Fires);
}

// ---------------------------------------------------------------- the oasis
void ADesertSetting::BuildOasis()
{
    FRandomStream R(51216);
    // ---- the pool's face: a grid over its box, kept where the bed is under the level; vertex alpha its depth
    {
        FMapSurf W; constexpr float G = 60.f; const float X0 = -17600.f, Y0 = -200.f; constexpr int32 Nx = 72, Ny = 64; TArray<int32> Grid; Grid.Init(-1, (Nx + 1) * (Ny + 1));
        for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I)
        {
            const float X = X0 + I * G, Y = Y0 + J * G, Bed = Ground(X, Y); if (Bed > Desert::PoolLevel + 4.f) continue;
            const float Depth = FMath::Clamp((Desert::PoolLevel - Bed) / Desert::PoolDepth, 0.f, 1.f);
            Grid[J * (Nx + 1) + I] = W.Vert(FVector(X, Y, Desert::PoolLevel), FVector::UpVector, FVector2D(X, Y) / 400.f, FColor(255, 255, 255, uint8(Depth * 255.f)));
        }
        for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
        {
            const int32 A = Grid[J * (Nx + 1) + I], B = Grid[J * (Nx + 1) + I + 1], C = Grid[(J + 1) * (Nx + 1) + I + 1], D = Grid[(J + 1) * (Nx + 1) + I];
            if (A >= 0 && B >= 0 && C >= 0) W.TriFacing(A, B, C, FVector::UpVector);
            if (A >= 0 && C >= 0 && D >= 0) W.TriFacing(A, C, D, FVector::UpVector);
        }
        PoolTris = W.T.Num() / 3;
        UProceduralMeshComponent* M = Emit(TEXT("DesertPool"), W, TEXT("M_DesertWater"), false, false); M->ComponentTags.Add(TEXT("Water"));
    }
    // ---- turf: green over the pool's level bank and the 2D map's turf cells, ragged where it gives out to sand
    {
        FMapSurf T; constexpr float G = 50.f; const float X0 = -18400.f, Y0 = -900.f; constexpr int32 Nx = 112, Ny = 100; TArray<int32> Grid; Grid.Init(-1, (Nx + 1) * (Ny + 1));
        auto TurfAt = [&](float X, float Y)
        {
            float F = 0.f; for (int32 I = 0; I < OasisTurfN; ++I) { const float Dx = X - OasisTurf[I][0], Dy = Y - OasisTurf[I][1]; F += FMath::Exp(-(Dx * Dx + Dy * Dy) / (2.f * 200.f * 200.f)); }
            return FMath::Max(FMath::SmoothStep(.35f, .8f, F), Desert::PoolBank(X, Y)) * (1.f - FMath::SmoothStep(.55f, .75f, Desert::Pool(X, Y) + .12f * (Desert::Noise(X / 90.f, Y / 90.f) - .5f))) - .35f * (Desert::Noise(X / 140.f, Y / 140.f) - .3f);
        };
        for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I)
        {
            const float X = X0 + I * G, Y = Y0 + J * G, F = TurfAt(X, Y); if (F < .25f) continue;
            const float E = 25.f; const FVector Nn = FVector(Ground(X - E, Y) - Ground(X + E, Y), Ground(X, Y - E) - Ground(X, Y + E), 2.f * E).GetSafeNormal();
            const float Lush = FMath::Clamp(F, 0.f, 1.f), Mott = Desert::Noise(X / 70.f, Y / 70.f);
            Grid[J * (Nx + 1) + I] = T.Vert(FVector(X, Y, Ground(X, Y) + 1.2f), Nn, FVector2D::ZeroVector, FColor(uint8(FMath::Lerp(122.f, 62.f, Lush) * (.85f + .3f * Mott)), uint8(FMath::Lerp(116.f, 96.f, Lush) * (.85f + .3f * Mott)), uint8(FMath::Lerp(64.f, 40.f, Lush)), 255));
        }
        for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
        {
            const int32 A = Grid[J * (Nx + 1) + I], B = Grid[J * (Nx + 1) + I + 1], C = Grid[(J + 1) * (Nx + 1) + I + 1], D = Grid[(J + 1) * (Nx + 1) + I];
            if (A >= 0 && B >= 0 && C >= 0) T.TriFacing(A, B, C, FVector::UpVector);
            if (A >= 0 && C >= 0 && D >= 0) T.TriFacing(A, C, D, FVector::UpVector);
        }
        UProceduralMeshComponent* M = Emit(TEXT("DesertTurf"), T, TEXT("M_DesertTurf"), false, false);   // (2026-12-18) its own photo-textured turf (was flat paint) M->SetCastShadow(false);
    }
    // ---- reeds along the water's edge and in its shallows
    {
        FMapSurf Rd; const FColor Reed = Lin(108, 118, 62, false), Dry = Lin(150, 136, 84, false);
        for (int32 Try = 0; Try < 2600 && Reeds < 120; ++Try)
        {
            const float X = R.FRandRange(-17400.f, -13600.f), Y = R.FRandRange(0.f, 3600.f); const float Bed = Ground(X, Y);
            if (Bed > Desert::PoolLevel + 5.f || Bed < Desert::PoolLevel - 16.f) continue;
            const int32 Blades = R.RandRange(5, 9);
            for (int32 K = 0; K < Blades; ++K)
            {
                const float A = R.FRandRange(0.f, UE_TWO_PI), H = R.FRandRange(70.f, 150.f), Bend = R.FRandRange(.05f, .3f);
                const FVector Base(X + R.FRandRange(-10.f, 10.f), Y + R.FRandRange(-10.f, 10.f), Bed), Out(FMath::Cos(A), FMath::Sin(A), 0.f);
                const FVector Pts[] = {Base, Base + FVector(0, 0, H * .5f) + Out * H * Bend * .3f, Base + FVector(0, 0, H) + Out * H * Bend};
                const FVector Sd[] = {FVector(-Out.Y, Out.X, 0), FVector(-Out.Y, Out.X, 0), FVector(-Out.Y, Out.X, 0)};
                Strip(Rd, Pts, Sd, [](float T) { return 1.6f * (1.f - T) + .2f; }, R.FRand() < .25f ? Dry : Vary(Reed, R, .12f));
            }
            ++Reeds;
        }
        UProceduralMeshComponent* M = Emit(TEXT("DesertReeds"), Rd, TEXT("M_DesertPaint"), false, true); M->SetCullDistance(9000.f);
    }
    // ---- palms (the Chult fall's palm), each with a trunk he cannot walk through; stones by the water
    if (UStaticMesh* PalmMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Cutscenes/FallToChult/SM_FallPalm.SM_FallPalm")))
    {
        auto* H = NewObject<UHierarchicalInstancedStaticMeshComponent>(this, TEXT("DesertPalms")); H->SetupAttachment(RootComponent); H->SetStaticMesh(PalmMesh);
        H->SetCollisionEnabled(ECollisionEnabled::NoCollision); H->RegisterComponent();
        for (int32 I = 0; I < OasisPalmN; ++I)
        {
            const float X = OasisPalm[I][0] + R.FRandRange(-60.f, 60.f), Y = OasisPalm[I][1] + R.FRandRange(-60.f, 60.f); const float Sc = R.FRandRange(.75f, 1.05f);
            H->AddInstance(FTransform(FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), DesertWorld(FVector(X, Y, Ground(X, Y) - 8.f)), FVector(Sc)), true);
            auto* Trunk = NewObject<UCapsuleComponent>(this); Trunk->SetupAttachment(RootComponent); Trunk->InitCapsuleSize(14.f * Sc + 4.f, 260.f); Trunk->SetCollisionProfileName(TEXT("BlockAll"));
            Trunk->SetRelativeLocation(FVector(X, Y, Ground(X, Y) + 250.f)); Trunk->RegisterComponent();
            ++Palms;
        }
    }
    else ++Missing;
    {
        FMapSurf St;
        for (int32 K = 0; K < 22; ++K)
        {
            const float A = R.FRandRange(0.f, UE_TWO_PI); FVector2D Q(-15500.f + FMath::Cos(A) * R.FRandRange(1500.f, 2400.f), 1800.f + FMath::Sin(A) * R.FRandRange(900.f, 1600.f));
            if (Desert::Pool(Q.X, Q.Y) > .5f || Desert::Walk(Q.X, Q.Y) < 300.f) continue;
            Stone(St, FVector(Q.X, Q.Y, Ground(Q.X, Q.Y) + 4.f), FVector(R.FRandRange(20.f, 55.f), R.FRandRange(18.f, 45.f), R.FRandRange(12.f, 26.f)), K * 1.3f, Vary(Lin(150, 126, 96, false), R, .15f));
        }
        Emit(TEXT("DesertOasisStones"), St, TEXT("M_DesertPaint"), true, true);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_OASIS pool_tris=%d reeds=%d palms=%d"), PoolTris, Reeds, Palms);
}

// ---------------------------------------------------------------- the undead ruins: one building
void ADesertSetting::BuildRuinHouse()
{
    FMapSurf S; FRandomStream R(61216);
    const FColor Stone0(246, 212, 168, 0);   // (dressed stone: M_DesertRock's alpha 0)
    constexpr float T = RuinsTile, Thick = 92.f;
    // the wall cells on the map's grid: a pier in each, joined to its neighbours east and north; each cell's height its own (broken),
    // taller by the gate arch and at the corners
    TMap<FIntPoint, float> Walls;
    auto Cell = [&](float X, float Y) { return FIntPoint(FMath::RoundToInt(X / T * 2.f), FMath::RoundToInt(Y / T * 2.f)); };   // (half-tile grid: the data sits on half tiles)
    const FVector2D Arch(RuinsArch[0][0], RuinsArch[0][1]);
    for (int32 I = 0; I < RuinsWallN; ++I)
    {
        const float X = RuinsWall[I][0], Y = RuinsWall[I][1];
        float H = 140.f + 360.f * Desert::Noise(X / 520.f + 3.f, Y / 520.f) + 120.f * (Desert::Noise(X / 140.f, Y / 140.f) - .5f);
        if (Desert::Noise(X / 300.f + 9.f, Y / 300.f) < .28f) H = 50.f + 60.f * Desert::Noise(X / 90.f, Y / 90.f);       // fallen to its footing
        H = FMath::Max(H, 560.f * (1.f - FMath::SmoothStep(150.f, 700.f, float(FVector2D::Distance(FVector2D(X, Y), Arch)))));          // the arch's piers stand whole
        Walls.Add(Cell(X, Y), H);
    }
    auto Course = [&](const FVector2D& A, const FVector2D& B, float H, float Seed)
    {
        // a run of wall from A to B, its top stepped in blocks, its foot sunk in the sand
        const FVector2D D = B - A; const float Len = D.Size(); if (Len < 1.f) return; const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
        const int32 Blocks = FMath::Max(1, FMath::RoundToInt(Len / 75.f));
        for (int32 K = 0; K < Blocks; ++K)
        {
            const FVector2D M = A + D * ((K + .5f) / Blocks); const float Hk = FMath::Max(40.f, H - (K % 2) * 22.f * Desert::Noise(Seed + K, 1.f));
            const float Zf = Ground(M.X, M.Y) - 60.f; S.Box(FVector(M.X, M.Y, Zf + (Hk + 60.f) * .5f), FVector(Len / Blocks * .5f + 1.f, Thick * .5f, (Hk + 60.f) * .5f), Yaw, Vary(Stone0, R, .06f));
        }
    };
    for (const TPair<FIntPoint, float>& Wc : Walls)
    {
        const FVector2D P(Wc.Key.X * T * .5f, Wc.Key.Y * T * .5f);
        const float Zf = Ground(P.X, P.Y) - 60.f; S.Box(FVector(P.X, P.Y, Zf + (Wc.Value + 60.f) * .5f), FVector(Thick * .5f + 2.f, Thick * .5f + 2.f, (Wc.Value + 60.f) * .5f), 0.f, Vary(Stone0, R, .06f));
        ++WallPiers;
        for (const FIntPoint Step : {FIntPoint(2, 0), FIntPoint(0, 2)})
            if (const float* Hn = Walls.Find(Wc.Key + Step)) { const FVector2D Q = P + FVector2D(Step.X, Step.Y) * T * .5f; Course(P, Q, FMath::Min(Wc.Value, *Hn), P.X * .01f + P.Y * .013f); }
    }
    // the gate arch: two piers either side of the gap and a round arch of voussoirs over it, its keystone at about 4.6 m
    {
        const float Span = T * .5f + 20.f, Spring = 330.f, Zg = Ground(Arch.X, Arch.Y);
        for (const float S2 : {-1.f, 1.f}) { const FVector2D Pq = Arch + FVector2D(S2 * (Span + 50.f), 0.f); S.Box(FVector(Pq.X, Pq.Y, Zg - 60.f + (Spring + 120.f + 60.f) * .5f), FVector(56.f, Thick * .5f + 10.f, (Spring + 120.f + 60.f) * .5f), 0.f, Stone0); }
        constexpr int32 Vs = 13;
        for (int32 K = 0; K < Vs; ++K)
        {
            const float A0 = PI * K / Vs, A1 = PI * (K + 1) / Vs, Am = (A0 + A1) * .5f; const float Ri = Span, Ro = Span + 60.f;
            const FVector C(Arch.X + FMath::Cos(Am) * (Ri + Ro) * .5f, Arch.Y, Zg + Spring + FMath::Sin(Am) * (Ri + Ro) * .5f);
            // each voussoir a box turned to the arch's radius (built from its corners as faces)
            const FVector Ia(Arch.X + FMath::Cos(A0) * Ri, 0, Zg + Spring + FMath::Sin(A0) * Ri), Ib(Arch.X + FMath::Cos(A1) * Ri, 0, Zg + Spring + FMath::Sin(A1) * Ri);
            const FVector Oa(Arch.X + FMath::Cos(A0) * Ro, 0, Zg + Spring + FMath::Sin(A0) * Ro), Ob(Arch.X + FMath::Cos(A1) * Ro, 0, Zg + Spring + FMath::Sin(A1) * Ro);
            const float Hy = Thick * .5f + 8.f; const FColor Vc = Vary(Stone0, R, .05f);
            auto Pt = [&](const FVector& Q, float Yo) { return FVector(Q.X, Arch.Y + Yo, Q.Z); };
            S.Face(Pt(Ia, -Hy), Pt(Ib, -Hy), Pt(Ob, -Hy), Pt(Oa, -Hy), FVector(0, -1, 0), Vc); S.Face(Pt(Ia, Hy), Pt(Ib, Hy), Pt(Ob, Hy), Pt(Oa, Hy), FVector(0, 1, 0), Vc);
            S.Face(Pt(Oa, -Hy), Pt(Ob, -Hy), Pt(Ob, Hy), Pt(Oa, Hy), FVector(FMath::Cos(Am), 0, FMath::Sin(Am)), Vc); S.Face(Pt(Ia, -Hy), Pt(Ib, -Hy), Pt(Ib, Hy), Pt(Ia, Hy), -FVector(FMath::Cos(Am), 0, FMath::Sin(Am)), Vc);
            S.Face(Pt(Ia, -Hy), Pt(Oa, -Hy), Pt(Oa, Hy), Pt(Ia, Hy), FVector(FMath::Sin(A0), 0, -FMath::Cos(A0)), Vc); S.Face(Pt(Ib, -Hy), Pt(Ob, -Hy), Pt(Ob, Hy), Pt(Ib, Hy), -FVector(FMath::Sin(A1), 0, -FMath::Cos(A1)), Vc);
            (void)C;
        }
        // the course over the arch, level, its ends on the piers
        S.Box(FVector(Arch.X, Arch.Y, Zg + Spring + Span + 60.f + 34.f), FVector(Span + 110.f, Thick * .5f + 6.f, 34.f), 0.f, Stone0);
    }
    // the floor: flagstones over the building's inside, half under drifted sand
    for (int32 I = 0; I < RuinsFloorN; ++I)
    {
        const float X = RuinsFloor[I][0], Y = RuinsFloor[I][1]; if (Walls.Contains(Cell(X, Y))) continue;
        for (int32 K = 0; K < 4; ++K)
        {
            if (Desert::Noise(X / 260.f + K, Y / 260.f) < .38f) continue;   // (drifted over)
            const float Qx = X + ((K & 1) ? 1.f : -1.f) * T * .25f, Qy = Y + ((K & 2) ? 1.f : -1.f) * T * .25f;
            S.Box(FVector(Qx, Qy, Ground(Qx, Qy) - 2.f), FVector(T * .25f - 3.f, T * .25f - 3.f, 4.f), R.FRandRange(-2.f, 2.f), Vary(Stone0, R, .08f)); ++Flags;
        }
    }
    // the great pillars: fluted drums up to 8-9 m, some broken off, each with its base and a capital on the whole ones
    for (int32 I = 0; I < RuinsPillarN; ++I)
    {
        const float X = RuinsPillar[I][0], Y = RuinsPillar[I][1], Z = Ground(X, Y) - 40.f; const bool bWhole = I % 3 != 1; const float H = bWhole ? R.FRandRange(780.f, 900.f) : R.FRandRange(320.f, 520.f); const float Rad = 62.f;
        TArray<FVector2D> Prof = {FVector2D(Rad * .95f, H), FVector2D(Rad, H * .7f), FVector2D(Rad * 1.04f, 80.f), FVector2D(Rad * 1.3f, 60.f), FVector2D(Rad * 1.42f, 0.f)};
        S.Lathe(FVector(X, Y, Z), Prof, 20, Stone0);
        if (bWhole) S.Box(FVector(X, Y, Z + H + 22.f), FVector(Rad * 1.35f, Rad * 1.35f, 22.f), 0.f, Stone0);
        else S.Box(FVector(X, Y, Z + H + 2.f), FVector(Rad * .9f, Rad * .9f, 3.f), R.FRandRange(0.f, 90.f), Stone0);
        ++Pillars;
    }
    // columns standing, fallen drums, spilled blocks
    for (int32 I = 0; I < RuinsColumnN; ++I)
    {
        const float X = RuinsColumn[I][0], Y = RuinsColumn[I][1], Z = Ground(X, Y) - 60.f, H = R.FRandRange(260.f, 560.f), Rad = 42.f;
        TArray<FVector2D> Prof = {FVector2D(Rad * .93f, H), FVector2D(Rad, H * .6f), FVector2D(Rad * 1.05f, 80.f), FVector2D(Rad * 1.3f, 60.f), FVector2D(Rad * 1.3f, 0.f)};
        S.Lathe(FVector(X, Y, Z), Prof, 16, Stone0); S.Box(FVector(X, Y, Z + H + 2.f), FVector(Rad * .9f, Rad * .9f, 3.f), R.FRandRange(0.f, 90.f), Stone0);
    }
    for (int32 I = 0; I < RuinsFallenN; ++I)
    {
        const float X = RuinsFallen[I][0], Y = RuinsFallen[I][1], A = R.FRandRange(0.f, 180.f);
        for (int32 K = 0; K < 4; ++K) { const FVector2D Q(X + FMath::Cos(FMath::DegreesToRadians(A)) * (K - 1.5f) * 95.f, Y + FMath::Sin(FMath::DegreesToRadians(A)) * (K - 1.5f) * 95.f); S.Box(FVector(Q.X, Q.Y, Ground(Q.X, Q.Y) + 22.f), FVector(44.f, 40.f, 38.f), A + R.FRandRange(-8.f, 8.f), Stone0); }
    }
    for (int32 I = 0; I < RuinsBlockN; ++I)
        for (int32 K = 0; K < 3; ++K)
        {
            const float X = RuinsBlock[I][0] + R.FRandRange(-90.f, 90.f), Y = RuinsBlock[I][1] + R.FRandRange(-90.f, 90.f); const FVector Hf(R.FRandRange(35.f, 62.f), R.FRandRange(28.f, 46.f), R.FRandRange(22.f, 36.f));
            S.Box(FVector(X, Y, Ground(X, Y) + Hf.Z * .55f), Hf, R.FRandRange(0.f, 90.f), Vary(Stone0, R, .07f));
        }
    Emit(TEXT("DesertRuinHouse"), S, TEXT("M_DesertRock"), true, true);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_RUIN piers=%d flags=%d pillars=%d"), WallPiers, Flags, Pillars);
}

// ---------------------------------------------------------------- the areas' life: orcs, skeletons, sacks, grass, the chest
void ADesertSetting::SpawnLife()
{
    UWorld* World = GetWorld(); if (!World) return;
    for (AActor* A : Life) if (IsValid(A)) A->Destroy();
    Life.Reset(); FRandomStream R(71216);
    auto Feet = [&](float X, float Y) { return DesertWorld(FVector(X, Y, Ground(X, Y))); };
    // the orcs: kept to the canyon; the three nearest a fire asleep on the sand, the rest standing
    {
        const FBox2D Camp(FVector2D(1500.f - 5600.f, 14800.f - 3900.f), FVector2D(1500.f + 5600.f, 14800.f + 4100.f));
        TArray<int32> Order; for (int32 I = 0; I < CampOrcN; ++I) Order.Add(I);
        auto FireGap = [&](int32 I) { float B = 1e9f; for (int32 F = 0; F < CampFireN; ++F) B = FMath::Min(B, float(FVector2D::Distance(FVector2D(CampOrc[I][0], CampOrc[I][1]), FVector2D(CampFire[F][0], CampFire[F][1])))); return B; };
        Order.Sort([&](int32 A, int32 B) { return FireGap(A) < FireGap(B); });
        for (int32 K = 0; K < Order.Num(); ++K)
        {
            const int32 I = Order[K]; FTempleSkeletonPost Post; Post.Kind = 4; Post.Space = TEXT("desert_camp"); Post.bDormant = K < 3;
            Post.Feet = Feet(CampOrc[I][0], CampOrc[I][1]); Post.Yaw = R.FRandRange(0.f, 360.f); Post.Leash = Camp;
            if (ATempleSkeleton* O = ATempleSkeleton::SpawnAt(World, Post)) { Life.Add(O); ++Orcs; }
        }
    }
    // the ruins' skeletons: kept to the building; four lying in the drifted sand of its rooms
    {
        const FBox2D House(FVector2D(-3262.5f - 80.f, -18575.f - 80.f), FVector2D(3712.5f + 80.f, -12500.f + 80.f));
        for (int32 I = 0; I < RuinsSkeletonN; ++I)
        {
            FTempleSkeletonPost Post; Post.Kind = 5; Post.Space = TEXT("desert_ruins"); Post.bDormant = I % 3 == 0;
            Post.Feet = Feet(RuinsSkeleton[I][0], RuinsSkeleton[I][1]); Post.Yaw = R.FRandRange(0.f, 360.f); Post.Leash = House;
            if (ATempleSkeleton* S = ATempleSkeleton::SpawnAt(World, Post)) { Life.Add(S); ++Skeletons; }
        }
    }
    // the sacks: every third with a cigarette in it
    for (int32 I = 0; I < CampSackN; ++I)
        if (ADesertSack* S = ADesertSack::Spawn(World, Feet(CampSack[I][0], CampSack[I][1]) - FVector(0, 0, 3.f), R.FRandRange(0.f, 360.f), I + 1, I % 3 == 0 ? 1 : 0)) { Life.Add(S); ++Sacks; }
    // the oasis's cigarette grass (each gives one), and plain grass over its turf
    for (int32 I = 0; I < OasisGrassN; ++I)
        if (AGrassTuft* T = AGrassTuft::PlantAt(World, Feet(OasisGrass[I][0], OasisGrass[I][1]), R.RandRange(0, 2), R.FRandRange(0.f, 360.f), R.FRandRange(1.1f, 1.35f))) { T->Cigarettes = 1; Life.Add(T); ++CigGrass; }
    for (int32 I = 0; I < OasisTurfN; I += 2)
        if (AGrassTuft* T = AGrassTuft::PlantAt(World, Feet(OasisTurf[I][0] + R.FRandRange(-80.f, 80.f), OasisTurf[I][1] + R.FRandRange(-80.f, 80.f)), R.RandRange(0, 2), R.FRandRange(0.f, 360.f), R.FRandRange(.8f, 1.2f))) Life.Add(T);
    // the chest in the courtyard, its front to the gate
    if (RuinsChestN) if (AFeyHagChest* C = AFeyHagChest::SpawnDesert(World, Feet(RuinsChest[0][0], RuinsChest[0][1]) + FVector(0, 0, 1.f), 90.f)) { Life.Add(C); ++Chests; }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_LIFE orcs=%d skeletons=%d sacks=%d cig_grass=%d chests=%d"), Orcs, Skeletons, Sacks, CigGrass, Chests);
}
