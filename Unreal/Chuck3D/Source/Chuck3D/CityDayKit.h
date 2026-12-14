#pragma once
#include "CoreMinimal.h"
#include "FeyMesh.h"

// The day city's builders (CityDay.cpp, CityHeights.cpp): M_CityStreet's surfaces and colours, boxes, bars, arches, leaves.
namespace CityDayKit
{
    // M_CityStreet's surfaces (CitySetting.cpp's: vertex alpha the kind, RGB the tint).
    enum EDayKind : uint8 { DAsphalt, DSlab, DBrick, DStone, DMetal, DWindow, DGlow, DPaint, DCard, DRender };
    inline FColor DK(EDayKind Kind, float R, float G, float B)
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

    inline void DBlock(FMapSurf& S, const FVector& A, const FVector& B, const FColor& Col) { S.Box((A + B) * .5f, (B - A).GetAbs() * .5f, 0.f, Col); }
    inline void DCan(FMapSurf& S, const FVector& Foot, float R, float H, int32 Segs, const FColor& Col)
    {
        const FVector2D Prof[] = {{0.f, H}, {R, H}, {R, 0.f}};
        S.Lathe(Foot, Prof, Segs, Col);
    }
    inline void DBar(FMapSurf& S, const FVector& A, const FVector& B, float W, const FColor& Col)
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
    inline void DArchWall(FMapSurf& S, FMapSurf* Sol, const FVector& O, const FVector& Al, const FVector& Ou, float Len, float Th, float H, TArrayView<const FVector2D> Ops, float Spring, const FColor& Col, int32 Strips = 14)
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
    inline void DStar(FMapSurf& S, const FVector& C, const FVector& Ax, const FVector& Nn, float R, int32 Pts, const FColor& Col)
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
    inline void DLeaf(FMapSurf& Leaves, const FVector& C, const FVector& Nn, float Hs, const FColor& Seed)
    {
        const FVector U = FVector::CrossProduct(Nn, FMath::Abs(Nn.Z) > .9f ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal(), V = FVector::CrossProduct(Nn, U);
        const int32 I0 = Leaves.Vert(C - U * Hs - V * Hs, Nn, FVector2D(0, 0), Seed), I1 = Leaves.Vert(C + U * Hs - V * Hs, Nn, FVector2D(1, 0), Seed);
        const int32 I2 = Leaves.Vert(C + U * Hs + V * Hs, Nn, FVector2D(1, 1), Seed), I3 = Leaves.Vert(C - U * Hs + V * Hs, Nn, FVector2D(0, 1), Seed);
        Leaves.Quad(I0, I1, I2, I3);
    }

    // (2026-12-13, CityHeights.cpp) A block with its underside (Box has none): what is seen from below.
    inline void DSlabB(FMapSurf& S, const FVector& A, const FVector& B, const FColor& Col)
    {
        DBlock(S, A, B, Col);
        const float Z = static_cast<float>(FMath::Min(A.Z, B.Z));
        S.Face(FVector(A.X, A.Y, Z), FVector(B.X, A.Y, Z), FVector(B.X, B.Y, Z), FVector(A.X, B.Y, Z), -FVector::UpVector, Col);
    }
    // A true slanted bar, W across.
    inline void DBeam(FMapSurf& S, const FVector& A, const FVector& B, float W, const FColor& Col)
    {
        const FVector D = B - A; const float L = static_cast<float>(D.Size());
        if (L < 1.f) return;
        const FVector X = D / L, Y = (FMath::Abs(X.Z) > .95f ? FVector::RightVector : FVector::CrossProduct(FVector::UpVector, X)).GetSafeNormal(), Z = FVector::CrossProduct(X, Y);
        const FVector C = (A + B) * .5f; const float H = W * .5f;
        auto P = [&](float U, float V, float T) { return C + X * (U * L * .5f) + Y * (V * H) + Z * (T * H); };
        S.Face(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z, Col); S.Face(P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), P(1, -1, -1), -Z, Col);
        S.Face(P(-1, 1, -1), P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), Y, Col); S.Face(P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1), -Y, Col);
        S.Face(P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), P(1, -1, 1), X, Col); S.Face(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1), -X, Col);
    }
    // A band of windows (M_CityStreet's kind 5: its UVs in windows).
    inline void DWindows(FMapSurf& S, const FVector& A, const FVector& B, float Z0, float Z1, const FVector& Out, int32 Cols, int32 Rows, const FColor& Frame)
    {
        const int32 I0 = S.Vert(FVector(A.X, A.Y, Z0), Out, FVector2D(0, 0), Frame), I1 = S.Vert(FVector(B.X, B.Y, Z0), Out, FVector2D(Cols, 0), Frame);
        const int32 I2 = S.Vert(FVector(B.X, B.Y, Z1), Out, FVector2D(Cols, Rows), Frame), I3 = S.Vert(FVector(A.X, A.Y, Z1), Out, FVector2D(0, Rows), Frame);
        S.TriFacing(I0, I1, I2, Out); S.TriFacing(I0, I2, I3, Out);
    }
}
