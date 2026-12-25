// Collided Desert E6 (Claude, 2026-12-23; docs/regions/COLLIDED-DESERT.md, the 2D game's desert_east_6.txt), slice 1: a fragment of a
// frozen world set down past the wreck. It snows, and only over it. Two ways east:
//  - the quick way: up a frozen fall in the glacier's west face, over its back into the melt channel worn down it (an ice slide),
//    out across the frozen pool between ridges of upheaved ice, and on over the snow;
//  - the long way: south round the glacier's snout on the desert's sand, winding between three walls of rock. It costs time, not danger.
// The blue dragon (its lightning sweeping the pool from the east) is slice 2: the pool's ridges are placed to shelter from it, and
// the rise at the pool's head is its own.
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "FeyMesh.h"
#include "ChuckCharacter.h"
#include "DesertDragon.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "ChuckClimbable.h"
#include "ProceduralMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    using namespace Desert;
    constexpr float FaceX = 119900.f, BackX0 = 121300.f, BackX1 = 124200.f, Rise = E6Top - 888.f;   // the glacier: its west face, and its long slope down to the pool
    const FColor Ice(255, 255, 255, 255), DeepIce(205, 225, 235, 255), Slate(255, 255, 255, 0);
    float Smooth(float A, float B, float X) { return FMath::SmoothStep(A, B, X); }
    // how far inside the pool (cm): the pool itself, and the channel's mouth into it
    float PoolIn(float X, float Y)
    {
        const float Er = 1.f - FVector2D((X - 126200.f) / 2300.f, (Y - 3700.f) / 1150.f).Size(), Rag = 90.f * (Noise(X / 330.f, Y / 330.f) - .5f);
        return FMath::Max(Er * 1150.f + Rag, CapsuleIn(FCapsule{FVector2D(123300.f, 2700.f), FVector2D(125000.f, 3400.f), 300.f}, FVector2D(X, Y)));
    }
    float Back(float X, float Y)   // the glacier's share of its full height
    {
        const float Ns = Smooth(420.f, 980.f, Y + 160.f * (Noise(X / 420.f, 2.f) - .5f));
        return Ns * (1.f - Smooth(BackX0, BackX1, X));
    }
    float Brow(float Y) { return (110.f * (Noise(Y / 760.f, 9.f) - .5f) + 46.f * (Noise(Y / 170.f, 4.f) - .5f)) * Smooth(260.f, 620.f, FMath::Abs(Y - E6FallY)); }
    float Glacier(float X, float Y)
    {
        const float B = Back(X, Y), D = FMath::Abs(Y - E6ChuteY(X)), On = Smooth(120950.f, 121600.f, X);
        const float Flat = X < BackX0 ? 1.f : .35f;   // (its top level enough to walk; hummocks away from the ways)
        float Z = 868.f + (Rise + 20.f) * B + 46.f * Flat * (Fbm(X / 520.f, Y / 520.f) - .5f) * Smooth(150.f, 700.f, FMath::Abs(Y - 2300.f)) * B;
        Z += Brow(Y) * B * (1.f - Smooth(FaceX + 150.f, FaceX + 900.f, X)); Z -= 34.f * B * (1.f - Smooth(FaceX, FaceX + 130.f, X)) * Smooth(150.f, 330.f, FMath::Abs(Y - E6FallY));   // (its brow uneven, and rounded over)
        const float Cut = On * FMath::Min(1.f, B * 5.f);
        Z -= Cut * 95.f * (1.f - Smooth(70.f, 330.f, D)); Z += Cut * 46.f * FMath::Exp(-FMath::Square((D - 390.f) / 95.f));
        return Z;
    }
    float ChuteIn(float X, float Y) { return X > 120950.f && X < BackX1 + 300.f ? 1.f - Smooth(250.f, 340.f, FMath::Abs(Y - E6ChuteY(X))) : 0.f; }
    // a crag: buttresses and gullies round it, ledges up it, a broken flat top (DesertEast5.cpp's, for the rock this place stands among)
    void Crag(FMapSurf& S, float X, float Y, float Rad, float Top, float Foot, float Seed, float Squash, const FColor& Col)
    {
        const float Hgt = Top - Foot; constexpr int32 Na = 44, Nz = 30; TArray<FVector> Pp; Pp.SetNum((Nz + 1) * Na);
        for (int32 K = 0; K <= Nz; ++K) for (int32 J = 0; J < Na; ++J)
        {
            const float A = UE_TWO_PI * J / Na, Cx = FMath::Cos(A), Sx = FMath::Sin(A), Dn = Hgt * FMath::Pow(float(K) / Nz, 1.35f), Zz = Top - Dn;
            const float Butt = Noise(Cx * 2.4f + Seed, Sx * 2.4f + Zz / 5200.f), Gully = FMath::Abs(Noise(Cx * 5.5f + Seed * 2.f, Sx * 5.5f + Zz / 2600.f) - .5f) * 2.f, Bed = Noise(Zz / 210.f, Y / 9000.f + 4.f);
            const float Rr = Rad * (.82f + .3f * Dn / Hgt + .5f * (Butt - .5f) + .22f * (Gully - .4f) + .13f * (Smooth(.42f, .58f, Bed) - .5f)) * FMath::Lerp(.9f, 1.f, FMath::Min(1.f, Dn / 120.f));
            Pp[K * Na + J] = FVector(X + Cx * Rr, Y + Sx * Rr * Squash, Zz + (K ? 0.f : 200.f * (Noise(Cx * 3.1f + Seed, Sx * 3.1f) - .5f)));
        }
        for (int32 K = 0; K < Nz; ++K) for (int32 J = 0; J < Na; ++J)
        {
            const FVector& P0 = Pp[K * Na + J]; const FVector& P1 = Pp[K * Na + (J + 1) % Na]; const FVector& P2 = Pp[(K + 1) * Na + (J + 1) % Na]; const FVector& P3 = Pp[(K + 1) * Na + J];
            FVector N = FVector::CrossProduct(P1 - P3, P2 - P0).GetSafeNormal(); if (FVector::DotProduct(N, FVector((P0.X + P2.X) * .5f - X, (P0.Y + P2.Y) * .5f - Y, 0.f)) < 0.f) N = -N;
            S.Face(P0, P1, P2, P3, N, Col, 600.f);
        }
        for (int32 J = 0; J < Na; ++J) { const FVector Ce(X, Y, Top + 30.f); S.Face(Ce, Pp[J], Pp[(J + 1) % Na], Ce, FVector::UpVector, Col, 600.f); }
    }
    // the frozen world's range, round its north and east: one body of rock, its ridges branching down from the tops
    float RangeIn(float X, float Y) { return FMath::Max((Y - 7250.f) / 2500.f * Smooth(118300.f, 119600.f, X), (X - 132650.f) / 2500.f * Smooth(-100.f, 700.f, Y)); }
    float S7(float X, float Y) { return Smooth(400.f, 1150.f, FMath::Abs(Y - E4Lane - 90.f * (Noise(X / 520.f, 5.f) - .5f)) + 110.f * (Noise(X / 210.f, Y / 210.f) - .5f)); }
    float RangeZ(float X, float Y)
    {
        const float D = RangeIn(X, Y), Wx = X + 700.f * (Noise(X / 1700.f, Y / 1700.f) - .5f), Wy = Y + 700.f * (Noise(X / 1700.f + 7.f, Y / 1700.f) - .5f); float Sum = 0.f, Amp = 1.f, Fr = 1.f / 3100.f, W = 1.f, Tot = 0.f;
        for (int32 O = 0; O < 6; ++O) { float N = 1.f - FMath::Abs(2.f * Noise(Wx * Fr + O * 3.7f, Wy * Fr + O * 1.9f) - 1.f); N *= N; Sum += N * Amp * W; Tot += Amp; W = FMath::Clamp(N * 1.7f, 0.f, 1.f); Amp *= .5f; Fr *= 2.13f; }   // (ridged: each octave strongest on the last one's crests)
        const float Rs = Smooth(-.02f, .16f, D) * .24f + Smooth(.05f, .95f, D) * .76f, Fall = Smooth(1.15f, 1.9f, D), West = Smooth(118300.f, 120400.f, X);
        const float Pass = X > 131500.f ? S7(X, Y) : 1.f;   // (2026-12-24) the pass through it to E7
        return FMath::Lerp(760.f + Pass * Rs * FMath::Max(West, D > .9f && Y < 7000.f ? 1.f : 0.f) * (620.f + 5200.f * Sum / Tot * (.22f + .78f * Smooth(-100.f, 3600.f, Y))), -1500.f, Fall);
    }
    // a slab of ice, tilted: its frame's axes and half sizes; its top edge chipped
    void Slab(FMapSurf& S, const FVector& C, const FRotator& Rot, const FVector& H, float Seed, const FColor& Col)
    {
        const FQuat Q(Rot); constexpr int32 N = 6; TArray<FVector2D> O;   // its outline in its own plane (Y across, Z up)
        for (int32 I = 0; I <= N; ++I) { const float U = float(I) / N; O.Add(FVector2D((U * 2.f - 1.f) * H.Y, H.Z * (.55f + .45f * Noise(Seed + U * 4.f, Seed)) * (I == 0 || I == N ? .7f : 1.f))); }
        for (const float Sx : {-1.f, 1.f}) for (int32 I = 0; I < N; ++I)
        {
            auto P = [&](float Y, float Z) { return C + Q.RotateVector(FVector(Sx * H.X, Y, Z)); };
            S.Face(P(O[I].X, -H.Z), P(O[I + 1].X, -H.Z), P(O[I + 1].X, O[I + 1].Y), P(O[I].X, O[I].Y), Q.RotateVector(FVector(Sx, 0, 0)), Col);
        }
        auto P = [&](float X, float Y, float Z) { return C + Q.RotateVector(FVector(X * H.X, Y, Z)); };
        for (int32 I = 0; I < N; ++I) { const FVector2D D = O[I + 1] - O[I]; S.Face(P(-1, O[I].X, O[I].Y), P(1, O[I].X, O[I].Y), P(1, O[I + 1].X, O[I + 1].Y), P(-1, O[I + 1].X, O[I + 1].Y), Q.RotateVector(FVector(0, -D.Y, D.X).GetSafeNormal()), Col); }
        for (const int32 I : {0, N}) S.Face(P(-1, O[I].X, -H.Z), P(1, O[I].X, -H.Z), P(1, O[I].X, O[I].Y), P(-1, O[I].X, O[I].Y), Q.RotateVector(FVector(0, I ? 1 : -1, 0)), Col);
    }
}

namespace Desert
{
    float E6ChuteY(float X) { return 2900.f - 400.f * FMath::Sin(PI * FMath::Clamp((X - BackX0) / 2600.f, 0.f, 1.f)) + .47f * FMath::Max(0.f, X - 123900.f); }
    /** How much of the frozen world is at a point (0 the desert's sand .. 1 its snow), its edge ragged. */
    float E6Snow(float X, float Y)
    {
        if (X < E6X0 || X > E6X1 + 1500.f || Y < -2500.f) return 0.f;
        const float N = 700.f * (Noise(X / 1500.f + 2.f, Y / 1500.f) - .5f) + 180.f * (Noise(X / 330.f, Y / 330.f + 5.f) - .5f);
        const float West = X - (118150.f + N), South = Y - (-60.f + 420.f * Smooth(122000.f, 125000.f, X) + .6f * N);
        return FMath::Clamp(FMath::Min(West, South) / 320.f + .5f, 0.f, 1.f);
    }
    float E6Z(float X, float Y)
    {
        const float Sn = E6Snow(X, Y), Lane = Smooth(160.f, 800.f, FMath::Abs(Y - E4Lane)) + Smooth(119000.f, 116900.f, X) * 0.f;
        float Z = E5G + 9.f * (Fbm(X / 800.f, Y / 800.f) - .5f) * Lane;
        Z += (1.f - Sn) * 150.f * FMath::Square(Smooth(.42f, .85f, Noise(X / 1350.f + 6.f, Y / 900.f))) * Smooth(300.f, 1500.f, E4Lane - Y);             // the sand's low dunes, off the way in
        Z += Sn * Lane * (78.f * Smooth(.4f, .8f, Fbm(X / 950.f + 3.f, Y / 700.f)) + 14.f * Noise(X / 230.f, Y / 160.f)) * Smooth(118600.f, 119400.f, X);   // drifts
        Z = FMath::Lerp(Z, 1088.f, 1.f - Smooth(.72f, 1.5f, float(FVector2D((X - 129400.f) / 760.f, (Y - 3900.f) / 900.f).Size())));                        // the rise at the pool's head, level where the dragon lies
        if (const float P = PoolIn(X, Y); P > -260.f) Z = FMath::Lerp(Z, E6PoolZ, Smooth(-260.f, 10.f, P));
        Z = FMath::Lerp(E5G - 2.f, Z, Smooth(60.f, 330.f, float(FVector2D((X - FaceX) * .8f, Y - E6FallY).Size())));                                        // level under the frozen fall
        return Z;
    }
    float E6Ground(float X, float Y) { return X > FaceX ? FMath::Max(E6Z(X, Y), Glacier(X, Y)) : E6Z(X, Y); }
}

void ADesertSetting::BuildEast6()
{
    using namespace Desert;
    FRandomStream R(231226); const FVector Up = FVector::UpVector; FMapSurf Sand, Snow, IceS, BackSnow, BackIce, Rock, Frosted, Crust, Sea;
    auto Normal = [](auto&& Z, float X, float Y, float E) { return FVector(Z(X - E, Y) - Z(X + E, Y), Z(X, Y - E) - Z(X, Y + E), 2.f * E).GetSafeNormal(); };

    // ---- the ground: sand, and the snow over it, the two running into each other; the pool's ice
    {
        constexpr float Cell = 110.f; const int32 Nx = FMath::CeilToInt((E6X1 - E6X0) / Cell), Ny = FMath::CeilToInt((E6Y1 - E6Y0) / Cell);
        auto Edge = [](float X, float Y) { return 170.f * (Noise(X / 700.f + 3.f, Y / 700.f) - .5f); };
        TArray<int32> Sa, Sn, Ic; const int32 Num = (Nx + 1) * (Ny + 1); Sa.Init(-1, Num); Sn.Init(-1, Num); Ic.Init(-1, Num);
        for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I)
        {
            float X = E6X0 + I * Cell, Y = E6Y0 + J * Cell; if (I == 0) X -= 260.f; if (I == Nx) X -= FMath::Abs(Edge(X, Y)); if (J == 0) Y += FMath::Abs(Edge(X, Y)); if (J == Ny) Y -= FMath::Abs(Edge(X, Y));
            const float W = E6Snow(X, Y), P = PoolIn(X, Y), Z = E6Z(X, Y) - 9.f * (I == 0); const FVector N = Normal(E6Z, X, Y, 40.f); const int32 K = J * (Nx + 1) + I;   // (its west edge under E5's sand)
            if (W < 1.f) Sa[K] = Sand.Vert(FVector(X, Y, Z - (W > 0.f ? 8.f * W : 0.f)), N, FVector2D(X, Y) / 100.f, FColor::White);
            if (W > 0.f) Sn[K] = Snow.Vert(FVector(X, Y, Z + FMath::Lerp(-16.f, 0.f, Smooth(0.f, .45f, W)) - 34.f * Smooth(-110.f, 40.f, P)), N, FVector2D(X, Y) / 100.f, FColor::White);
            if (P > -190.f) Ic[K] = IceS.Vert(FVector(X, Y, E6PoolZ), Up, FVector2D(X, Y) / 100.f, FColor(255, 255, 255, uint8(140.f + 115.f * Smooth(-60.f, 170.f, P + 150.f * (Noise(X / 190.f, Y / 190.f) - .5f)))));   // (alpha: 1 clear .. .55 under snow)
        }
        for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
            for (int32 L = 0; L < 3; ++L)
            {
                TArray<int32>& G = L == 0 ? Sa : L == 1 ? Sn : Ic; FMapSurf& S = L == 0 ? Sand : L == 1 ? Snow : IceS;
                const int32 A = G[J * (Nx + 1) + I], B = G[J * (Nx + 1) + I + 1], C = G[(J + 1) * (Nx + 1) + I + 1], D = G[(J + 1) * (Nx + 1) + I];
                if (A >= 0 && B >= 0 && C >= 0) S.TriFacing(A, B, C, Up); if (A >= 0 && C >= 0 && D >= 0) S.TriFacing(A, C, D, Up);
            }
        // what hangs under its torn edges, and the Astral's film along them
        auto Hang = [&](const FVector& A, const FVector& B, const FVector& Out)
        {
            const int32 Segs = FMath::CeilToInt(FVector::Dist(A, B) / 200.f);
            for (int32 K = 0; K < Segs; ++K)
            {
                FVector P0 = FMath::Lerp(A, B, double(K) / Segs), P1 = FMath::Lerp(A, B, double(K + 1) / Segs); const bool bIce = E6Snow(P0.X, FMath::Clamp(P0.Y, E6Y0 + 100.f, E6Y1 - 100.f)) > .5f; P0.Z = E6Z(P0.X, P0.Y) + 4.f; P1.Z = E6Z(P1.X, P1.Y) + 4.f;
                const float D0 = 900.f + 1700.f * Noise(P0.X / 500.f, P0.Y / 500.f), D1 = 900.f + 1700.f * Noise(P1.X / 500.f, P1.Y / 500.f);
                (bIce ? Frosted : Crust).Face(P0, P1, P1 - FVector(0, 0, D1) - Out * 220.f, P0 - FVector(0, 0, D0) - Out * 220.f, Out, bIce ? (K % 3 ? Slate : DeepIce) : FColor(170, 120, 80, 255), 400.f);
            }
        };
        Hang({E6X0, E6Y0, 0}, {E6X1, E6Y0, 0}, -FVector::RightVector); Hang({E6X0, E6Y1, 0}, {E6X1, E6Y1, 0}, FVector::RightVector);
        Hang({E6X0 + 4.f, E6Y0, 0}, {E6X0 + 4.f, -200.f, 0}, -FVector::ForwardVector); Hang({E6X0 + 4.f, 3800.f, 0}, {E6X0 + 4.f, E6Y1, 0}, -FVector::ForwardVector); Hang({E6X1, E6Y0, 0}, {E6X1, 1150.f, 0}, FVector::ForwardVector); Hang({E6X1, 2450.f, 0}, {E6X1, E6Y1, 0}, FVector::ForwardVector);   // (12-24: open where the pass to E7 leaves it)
        for (const float Yy : {E6Y0, E6Y1}) { TArray<FVector> L; for (float X = E6X0; X <= E6X1; X += Cell) { const float E = FMath::Abs(Edge(X, Yy)) * (Yy < 0 ? 1.f : -1.f); L.Add(FVector(X, Yy + E, E6Z(X, Yy) - 8.f)); } VeilLine(6, L, 170.f, false); }
        VeilField(6, [](float X, float Y) { return E6Snow(X, Y); }, .3f, E6X0, E6X1, E6Y0 + 3000.f, E6Y1 - 150.f, 190.f, [](float X, float Y) { return E6Ground(X, Y); }, [](float X, float Y) { return true; });
        const float Zs = -3190.f; const int32 V = Sea.Vert({100000, -26000, Zs}, Up, {0, 0}, FColor::White); Sea.Vert({152000, -26000, Zs}, Up, {52, 0}, FColor::White); Sea.Vert({152000, 28000, Zs}, Up, {52, 54}, FColor::White); Sea.Vert({100000, 28000, Zs}, Up, {0, 54}, FColor::White); Sea.TriFacing(V, V + 1, V + 2, Up); Sea.TriFacing(V, V + 2, V + 3, Up);
    }

    // ---- the glacier: snow on its back, blue ice where it is steep or worn; the channel down it
    {
        constexpr float Cell = 62.f; const float Y0 = 250.f; const int32 Nx = FMath::CeilToInt((BackX1 + 400.f - FaceX) / Cell), Ny = FMath::CeilToInt((E6Y1 - 120.f - Y0) / Cell); TArray<int32> A_, B_; A_.Init(-1, (Nx + 1) * (Ny + 1)); B_ = A_;
        for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I)
        {
            const float X = FaceX + I * Cell, Y = Y0 + J * Cell, Z = Glacier(X, Y); const FVector N = Normal(Glacier, FMath::Max(X, FaceX + 1.f), Y, 25.f), P(X, Y, Z); const int32 K = J * (Nx + 1) + I;
            const float W = FMath::Max(ChuteIn(X, Y), 1.f - Smooth(.8f, .87f, float(N.Z)));   // ice's share
            if (W < .5f) A_[K] = BackSnow.Vert(P, N, FVector2D(X, Y) / 100.f, FColor::White); B_[K] = W >= .5f ? BackIce.Vert(P, N, FVector2D(X, Y) / 100.f, FColor(255, 255, 255, uint8(140.f + 115.f * Smooth(.5f, .95f, W)))) : -1;
        }
        for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
        {
            const int32 C[4] = {J * (Nx + 1) + I, J * (Nx + 1) + I + 1, (J + 1) * (Nx + 1) + I + 1, (J + 1) * (Nx + 1) + I}; int32 Icy = 0; for (const int32 K : C) Icy += B_[K] >= 0;
            FMapSurf& S = Icy >= 2 ? BackIce : BackSnow; TArray<int32>& G = Icy >= 2 ? B_ : A_; const FMapSurf& O = Icy >= 2 ? BackSnow : BackIce; const TArray<int32>& H = Icy >= 2 ? A_ : B_;
            for (const int32 K : C) if (G[K] < 0) { const FVector P = O.V[H[K]], N = O.N[H[K]]; G[K] = S.Vert(P, N, FVector2D(P.X, P.Y) / 100.f, FColor(255, 255, 255, 140)); }
            S.TriFacing(G[C[0]], G[C[1]], G[C[2]], Up); S.TriFacing(G[C[0]], G[C[2]], G[C[3]], Up);
        }
        // its west face: ribs and hollows, bulging over its foot, smooth at the frozen fall
        constexpr float Dy = 55.f; constexpr int32 Nz = 16; const int32 Nf = FMath::CeilToInt((E6Y1 - 120.f - Y0) / Dy); const int32 Base = Frosted.V.Num();
        auto Face = [&](float Y, float T)
        {
            const float Zt = Glacier(FaceX, Y), Zb = E6Z(FaceX - 60.f, Y) - 30.f, Z = FMath::Lerp(Zb, Zt, T), Calm = Smooth(130.f, 420.f, FMath::Abs(Y - E6FallY)), Amp = FMath::Clamp((Zt - Zb) / 500.f, 0.f, 1.f) * FMath::Sin(PI * FMath::Min(1.f, T * 1.02f));
            const float Rib = 230.f * (Noise(Y / 620.f, 1.f) - .45f) + 85.f * (Noise(Y / 210.f, Z / 900.f) - .35f) + 46.f * (FMath::Abs(Noise(Y / 74.f + 3.f, Z / 420.f) - .5f) * 2.f - .4f) + 30.f * (Noise(Z / 95.f, Y / 700.f) - .5f);
            return FVector(FaceX - Amp * Rib * Calm - (1.f - Calm) * Amp * (5.f + 5.f * FMath::Sin(Y / 9.f + 2.f * Noise(Y / 30.f, Z / 160.f))), Y, Z);
        };
        for (int32 J = 0; J <= Nf; ++J) for (int32 K = 0; K <= Nz; ++K)
        {
            const float Y = Y0 + J * Dy, T = float(K) / Nz; const FVector P = Face(Y, T), N = FVector::CrossProduct(Face(Y, FMath::Min(1.f, T + .03f)) - Face(Y, FMath::Max(0.f, T - .03f)), Face(Y + 14.f, T) - Face(Y - 14.f, T)).GetSafeNormal();
            Frosted.Vert(P, N.X > 0.f ? -N : N, FVector2D(Y, P.Z) / 100.f, Ice);
        }
        for (int32 J = 0; J < Nf; ++J) for (int32 K = 0; K < Nz; ++K) { const int32 A = Base + J * (Nz + 1) + K, D = A + Nz + 1; Frosted.TriFacing(A, D, D + 1, -FVector::ForwardVector); Frosted.TriFacing(A, D + 1, A + 1, -FVector::ForwardVector); }
        // the fall's columns of ice either side of where he climbs, and icicles along the brow
        for (int32 K = 0; K < 26; ++K)
        {
            const float Y = E6FallY + (K % 2 ? 1.f : -1.f) * (150.f + 11.f * K + R.FRandRange(-8.f, 8.f)), Zt = Glacier(FaceX, Y), Rr = R.FRandRange(12.f, 30.f);
            const FVector2D Prof[] = {{Rr * .35f, 6.f}, {Rr * .8f, -30.f}, {Rr, -160.f}, {Rr * .75f, -(Zt - 900.f) * .55f}, {Rr * 1.1f, -(Zt - 900.f) + 60.f}, {Rr * 1.9f, -(Zt - 900.f) - 20.f}}; Frosted.LatheSmooth(FVector(FaceX - 6.f, Y, Zt), Prof, 9, DeepIce, 3);
        }
        for (int32 K = 0; K < 420; ++K)
        {
            const float Y = R.FRandRange(1000.f, E6Y1 - 200.f); if (FMath::Abs(Y - E6FallY) < 190.f) continue; if (Noise(Y / 130.f, 8.f) < .48f) continue; const float T = 1.f, Len = R.FRandRange(25.f, 60.f) + 170.f * FMath::Square(R.FRand()) * Noise(Y / 130.f, 8.f); const FVector P = Face(Y, T) - FVector(R.FRandRange(4.f, 16.f), 0, 6.f);
            const FVector2D Prof[] = {{Len * .07f, 8.f}, {Len * .055f, -Len * .3f}, {Len * .025f, -Len * .75f}, {.3f, -Len}}; Frosted.LatheSmooth(P + FVector(-4.f, 0, 0), Prof, 6, DeepIce, 2);
        }
        const float Zt = Glacier(FaceX + 25.f, E6FallY); FChuckClimbable C; C.Foot = DesertWorld(FVector(FaceX - 31.f, E6FallY, E5G - 2.f)); C.TopZ = DesertWorld(FVector(0, 0, Zt)).Z; C.Out = -FVector::ForwardVector; C.HalfWidth = 110.f; C.Lip = DesertWorld(FVector(FaceX, E6FallY, Zt)); AddChuckClimbable(C); ++E6Climbs;
    }

    // ---- ridges of upheaved ice across the pool, each tall and wide enough to stand behind (from the east)
    for (const FVector2D& Q : {FVector2D(125050.f, 3450.f), FVector2D(125750.f, 4180.f), FVector2D(126450.f, 3300.f), FVector2D(127150.f, 4060.f), FVector2D(127800.f, 3380.f)})
    {
        for (int32 K = 0; K < 5; ++K) Slab(IceS, FVector(Q.X + R.FRandRange(-26.f, 26.f), Q.Y - 150.f + K * 75.f, E6PoolZ + 48.f), FRotator(R.FRandRange(-24.f, 24.f), R.FRandRange(-16.f, 16.f), R.FRandRange(-14.f, 14.f)), FVector(R.FRandRange(13.f, 22.f), R.FRandRange(48.f, 66.f), R.FRandRange(95.f, 150.f)), R.FRandRange(0.f, 50.f), K % 2 ? Ice : DeepIce);
        for (int32 K = 0; K < 9; ++K) Slab(IceS, FVector(Q.X + R.FRandRange(-190.f, 190.f), Q.Y + R.FRandRange(-260.f, 260.f), E6PoolZ + 2.f), FRotator(R.FRandRange(-70.f, 70.f), R.FRandRange(0.f, 180.f), R.FRandRange(-40.f, 40.f)), FVector(6.f, R.FRandRange(10.f, 24.f), R.FRandRange(9.f, 22.f)), R.FRandRange(0.f, 50.f), DeepIce);
        ++E6Ridges;
    }
    // seracs along the glacier's snout and round the pool
    for (int32 K = 0; K < 70; ++K)
    {
        const float X = R.FRandRange(119950.f, 131500.f), Y = R.FRandRange(60.f, 7600.f); if (E6Snow(X, Y) < .9f || PoolIn(X, Y) > -170.f || ChuteIn(X, Y) > 0.f || (X < BackX1 && Y > 380.f) || FMath::Abs(Y - E4Lane) < 420.f || (X > 127000.f && Y < 3500.f)) continue;
        const float H = R.FRandRange(60.f, 230.f); for (int32 N = 0; N < 3; ++N) Slab(IceS, FVector(X + R.FRandRange(-60.f, 60.f), Y + R.FRandRange(-60.f, 60.f), E6Z(X, Y) + H * .25f), FRotator(R.FRandRange(-28.f, 28.f), R.FRandRange(0.f, 180.f), R.FRandRange(-20.f, 20.f)), FVector(H * .3f, H * .42f, H * R.FRandRange(.6f, 1.f)), R.FRandRange(0.f, 50.f), N % 2 ? Ice : DeepIce);
        ++E6Seracs;
    }

    // ---- the rock: along the glacier's snout and the pool's south (frosted), the two walls the long way winds round, the far sides
    for (float X = 121300.f; X < 129700.f; X += 560.f) Crag(Rock, X + R.FRandRange(-90.f, 90.f), -480.f + R.FRandRange(-110.f, 110.f), R.FRandRange(360.f, 500.f), 900.f + R.FRandRange(750.f, 1500.f), -900.f, R.FRandRange(0.f, 90.f), R.FRandRange(.7f, .95f), FColor(240, 227, 207, 255));
    for (float Y = -1050.f; Y > -4500.f; Y -= 560.f) Crag(Rock, 122700.f + R.FRandRange(-120.f, 120.f), Y, R.FRandRange(360.f, 480.f), 900.f + R.FRandRange(700.f, 1500.f), -900.f, R.FRandRange(0.f, 90.f), R.FRandRange(.8f, 1.f), FColor(240, 227, 207, 255));
    for (float Y = E6Y0 + 100.f; Y < -2700.f; Y += 560.f) Crag(Rock, 126300.f + R.FRandRange(-120.f, 120.f), Y, R.FRandRange(360.f, 480.f), 900.f + R.FRandRange(700.f, 1500.f), -900.f, R.FRandRange(0.f, 90.f), R.FRandRange(.8f, 1.f), FColor(240, 227, 207, 255));
    for (float Y = E6Y0 + 200.f; Y < E6Y1; Y += 620.f)   // the east, shut until E7
    {
        const bool bCold = Y > 200.f; if (bCold) continue; Crag(Rock, E6X1 - 120.f + R.FRandRange(-120.f, 160.f), Y, R.FRandRange(470.f, 700.f), 900.f + R.FRandRange(900.f, 2200.f), -1200.f, R.FRandRange(0.f, 90.f), R.FRandRange(.75f, 1.f), FColor(240, 227, 207, 255));
    }
    {
        constexpr float Cell = 125.f, X0 = 118300.f, Y0 = -100.f; const int32 Nx = 148, Ny = 98; TArray<int32> G; G.Init(-1, (Nx + 1) * (Ny + 1));
        for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I) { const float X = X0 + I * Cell, Y = Y0 + J * Cell, D = RangeIn(X, Y); if (D > -.12f && D < 2.f && !(FMath::Abs(Y - E4Lane) < 200.f && X > 132500.f)) G[J * (Nx + 1) + I] = Frosted.Vert(FVector(X, Y, RangeZ(X, Y)), Normal(RangeZ, X, Y, 60.f), FVector2D(X, Y) / 600.f, Slate); }
        for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I) { const int32 A = G[J * (Nx + 1) + I], B = G[J * (Nx + 1) + I + 1], C = G[(J + 1) * (Nx + 1) + I + 1], D = G[(J + 1) * (Nx + 1) + I]; if (A < 0 || B < 0 || C < 0 || D < 0) continue; Frosted.TriFacing(A, B, C, Up); Frosted.TriFacing(A, C, D, Up); }
    }

    auto Tag = [](UProceduralMeshComponent* M, std::initializer_list<const TCHAR*> T) { for (const TCHAR* N : T) M->ComponentTags.Add(N); };
    Tag(Emit(TEXT("E6Sand"), Sand, TEXT("M_DesertWindSand"), true, true), {TEXT("Sand")});
    Tag(Emit(TEXT("E6Snow"), Snow, TEXT("M_DesertSnow"), true, false), {TEXT("Sand"), TEXT("Snow")});
    Tag(Emit(TEXT("E6Ice"), IceS, TEXT("M_DesertFrost"), true, true), {TEXT("Ice")});
    Tag(Emit(TEXT("E6BackSnow"), BackSnow, TEXT("M_DesertSnow"), true, false), {TEXT("Sand"), TEXT("Snow")}); Tag(Emit(TEXT("E6BackIce"), BackIce, TEXT("M_DesertFrost"), true, false), {TEXT("Ice")});
    Emit(TEXT("E6Frost"), Frosted, TEXT("M_DesertFrost"), true, true); Emit(TEXT("E6Rock"), Rock, TEXT("M_DesertWeatheredRock"), true, true); Emit(TEXT("E6Crust"), Crust, TEXT("M_DesertWeatheredRock"), false, true);
    Emit(TEXT("E6Astral"), Sea, TEXT("M_DesertAstral"), false, false);   /* (12-25: E8's Sea, one with it) */

    // (2026-12-24) the blue dragon on the rise at the pool's head, facing down it; the ice's sounds
    {
        FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Sp.Owner = this;
        Dragon = GetWorld()->SpawnActor<ADesertDragon>(DesertWorld(FVector(129500.f, 3900.f, E6Z(129500.f, 3900.f) - 3.f)), FRotator(0.f, 180.f, 0.f), Sp);
        if (auto* W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_IceSlide_Loop.SFX_IceSlide_Loop")))
        {
            W->bLooping = true; IceSound = NewObject<UAudioComponent>(this); IceSound->SetupAttachment(RootComponent); IceSound->bAutoActivate = false; IceSound->bAutoDestroy = false; IceSound->bAllowSpatialization = false; IceSound->SetSound(W); IceSound->RegisterComponent();
        }
        else ++Missing;
        for (int32 I = 0; I < 4; ++I) if (auto* G = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_IceGroan_%02d.SFX_IceGroan_%02d"), I, I))) IceGroans.Add(G); else ++Missing;
    }

    // the snowfall: flakes kept in a box round the eye, only over the frozen world
    auto* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")); auto* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Desert/M_DesertGrain.M_DesertGrain"));
    if (Plane && Mat)
    {
        Snowfall = NewObject<UInstancedStaticMeshComponent>(this, TEXT("E6Snowfall")); Snowfall->SetupAttachment(RootComponent); Snowfall->SetStaticMesh(Plane); Snowfall->SetMaterial(0, Mat); Snowfall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Snowfall->SetCastShadow(false); Snowfall->NumCustomDataFloats = 6; Snowfall->bNeverDistanceCull = true; Snowfall->SetVisibility(false); Snowfall->RegisterComponent();
        TArray<FTransform> Xf; Xf.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), 3200); Snowfall->AddInstances(Xf, false, true);
        for (int32 I = 0; I < 3200; ++I) { const float D[] = {0.f, 0.f, R.FRandRange(.55f, .95f), .93f, .96f, 1.f}; Snowfall->SetCustomData(I, MakeArrayView(D), false); Flakes.Add(FVector(R.FRandRange(0.f, 2000.f), R.FRandRange(0.f, 2000.f), R.FRandRange(0.f, 1100.f))); }
        Snowfall->MarkRenderStateDirty();
    }
    else ++Missing;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E6_BUILT snow=%d ice=%d ridges=%d seracs=%d climbs=%d top=%.0f"), Snow.T.Num() / 3, IceS.T.Num() / 3, E6Ridges, E6Seracs, E6Climbs, Glacier(FaceX + 25.f, E6FallY));
}

void ADesertSetting::TickEast6(float Dt)
{
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (Chuck)   // ---- ice underfoot: little grip, and down the channel it takes him
    {
        UCharacterMovementComponent* Move = Chuck->GetCharacterMovement(); const FFindFloorResult& Floor = Move->CurrentFloor; const UPrimitiveComponent* On = Floor.bBlockingHit ? Floor.HitResult.GetComponent() : nullptr;
        const bool bIce = Move->IsMovingOnGround() && On && On->GetOwner() == this && On->ComponentHasTag(TEXT("Ice")) && !Chuck->IsHelpless();
        if (bIce)
        {
            if (!bIceSaved) { IceFriction = Move->GroundFriction; bIceSaved = true; }
            const FVector N = Floor.HitResult.ImpactNormal, Down = FVector(N.X, N.Y, 0.f).GetSafeNormal(); const float Slope = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(float(N.Z), -1.f, 1.f))); float V = Move->Velocity.Size2D();
            const FVector Want = Move->GetCurrentAcceleration().GetSafeNormal2D(); const float Up = FMath::Clamp(-float(FVector::DotProduct(Want, Down)), 0.f, 1.f) * (V < 260.f ? 1.f : 0.f);   // (going up it slowly he digs his claws in)
            Move->GroundFriction = V > 360.f ? .02f : FMath::Lerp(.9f, 3.f, Up);
            if (Slope > 4.f) Move->Velocity += Down * 980.f * FMath::Sin(FMath::DegreesToRadians(Slope)) * FMath::Lerp(1.05f, .2f, Up) * Dt;
            if (V = Move->Velocity.Size2D(); V > 200.f) Move->Velocity -= Move->Velocity.GetSafeNormal2D() * FMath::Min(V, (V > 360.f ? 34.f : 0.f) + .00033f * V * V) * Dt;
            if (V > 360.f && !Want.IsNearlyZero())   // he leans to steer: his way turned, not his speed
            {
                const FVector D = Move->Velocity.GetSafeNormal2D(), Sd(-D.Y, D.X, 0.f); const float T = float(FVector::DotProduct(Want, Sd)) * .9f * Dt; const FVector Nd = (D + Sd * T).GetSafeNormal2D(); const float Z = Move->Velocity.Z; Move->Velocity = Nd * V; Move->Velocity.Z = Z;
            }
            const bool bFast = V > (bIceSliding ? 250.f : Slope > 6.f ? 290.f : 430.f); if (bFast) IceSeconds += Dt; IceTop = FMath::Max(IceTop, V);
            if (bFast != bIceSliding) { bIceSliding = bFast; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_ICE slide=%d speed=%.0f slope=%.1f total=%.1f"), bFast, V, Slope, IceSeconds); }
        }
        else { if (bIceSaved) { Move->GroundFriction = IceFriction; bIceSaved = false; } bIceSliding = false; }
        Chuck->SetOnIce(bIce, bIceSliding);
        // (2026-12-24) the scrape of it under him, louder with his speed; and on the pool, now and then, the ice ringing as it takes his weight
        IceVol = FMath::FInterpTo(IceVol, bIceSliding ? FMath::GetMappedRangeValueClamped(FVector2f(220.f, 600.f), FVector2f(.14f, .5f), float(Move->Velocity.Size2D())) : 0.f, Dt, bIceSliding ? 9.f : 5.f);
        if (IceSound)
        {
            if (IceVol > .01f && !IceSound->IsPlaying()) IceSound->Play(FMath::FRandRange(0.f, 5.f)); else if (IceVol <= .01f && IceSound->IsPlaying()) IceSound->Stop();
            IceSound->SetVolumeMultiplier(FMath::Max(IceVol, .001f)); IceSound->SetPitchMultiplier(.86f + .3f * FMath::Min(1.f, float(Move->Velocity.Size2D()) / 650.f));
        }
        const FVector At = DesertLocal(Chuck->GetActorLocation());
        if (bIce && IceGroans.Num() && PoolIn(At.X, At.Y) > 60.f && (NextGroan -= Dt) <= 0.f)
        {
            NextGroan = FMath::FRandRange(5.f, 12.f); ++Groans; const float A = FMath::FRandRange(0.f, UE_TWO_PI);
            UGameplayStatics::PlaySoundAtLocation(this, IceGroans[FMath::RandRange(0, IceGroans.Num() - 1)], Chuck->GetActorLocation() + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * FMath::FRandRange(200.f, 900.f), FMath::FRandRange(.2f, .4f), FMath::FRandRange(.8f, 1.1f));
        }
    }
    if (!Snowfall) return;
    auto* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); if (!Cam) return; const FVector Eye = DesertLocal(Cam->GetCameraLocation());
    const bool bNear = Eye.X > E6X0 - 1500.f && Eye.X < E6X1 + 1500.f && Eye.Y > -2500.f && Eye.Y < E6Y1 + 1500.f; if (Snowfall->IsVisible() != bNear) Snowfall->SetVisibility(bNear); if (!bNear) { FlakesShown = 0; return; }
    const float Clock = GetWorld()->GetTimeSeconds(); const FVector2D W = Desert::Wind(); const FVector Box(2000.f, 2000.f, 1100.f), Lo = Eye - FVector(1000.f, 1000.f, 450.f); TArray<FTransform> Xf; Xf.SetNum(Flakes.Num()); FlakesShown = 0;
    for (int32 I = 0; I < Flakes.Num(); ++I)
    {
        FVector& F = Flakes[I]; const float Ph = I * 1.7f; F += FVector(W.X * 95.f + 30.f * FMath::Sin(Clock * 1.3f + Ph), W.Y * 95.f + 30.f * FMath::Cos(Clock * 1.1f + Ph), -(70.f + (I % 7) * 9.f)) * Dt;
        FVector P; for (int32 A = 0; A < 3; ++A) { double M = FMath::Fmod(F[A] - Lo[A], Box[A]); if (M < 0) M += Box[A]; P[A] = Lo[A] + M; }
        const FVector Rel = Eye - P; const bool bShow = Rel.SizeSquared() > 55.f * 55.f && E6Snow(P.X, P.Y) > .35f && P.Z > E5G - 30.f; FlakesShown += bShow;
        Xf[I] = FTransform(FRotationMatrix::MakeFromZ(Rel).ToQuat(), P, bShow ? FVector((1.9f + (I % 5) * .5f) * FMath::Max(1.f, float(Rel.Size()) / 420.f) / 100.f) : FVector::ZeroVector);
    }
    Snowfall->BatchUpdateInstancesTransforms(0, Xf, false, true, true);
}
