// The dense woods' chwingas (Claude, 2026-11-29). See FeyChwinga.h and docs/regions/FEYWILD-CHWINGAS.md.
#include "FeyChwinga.h"
#include "FeyMap.h"
#include "FeyMesh.h"
#include "FeyDeepCrossing.h"
#include "FeywildSetting.h"
#include "ChuckCharacter.h"
#include "Engine/World.h"
#include "Components/PrimitiveComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

int32 AFeyChwingas::Built = 0, AFeyChwingas::Shelters = 0, AFeyChwingas::Emerges = 0, AFeyChwingas::Peeks = 0, AFeyChwingas::Bows = 0, AFeyChwingas::AcornSlips = 0, AFeyChwingas::LeafTurns = 0, AFeyChwingas::Watches = 0;

namespace
{
    TArray<TWeakObjectPtr<AFeyChwingas>> GChwingas;
    FColor Lc(float R, float G, float B, float A = 0.f) { return FLinearColor(R, G, B, A).ToFColor(false); }
    // M_FeyPlant: RGB albedo (linear), A glow. M_FeyRoot: R moss, G light.
    const FColor Black = Lc(.011f, .011f, .013f), Hair = Lc(.008f, .008f, .01f), Mask = Lc(.78f, .76f, .71f), Dot = Lc(.7f, .69f, .64f), Ink = Lc(.004f, .004f, .005f);
    const FColor StemC = Lc(.62f, .58f, .47f), CapC = Lc(.5f, .24f, .08f), CapRim = Lc(.62f, .4f, .17f), GillC = Lc(.55f, .48f, .36f);
    const FColor LeafC = Lc(.11f, .34f, .05f), RibC = Lc(.2f, .4f, .1f), ConeC = Lc(.17f, .085f, .035f), ScaleC = Lc(.26f, .14f, .055f);
    const FColor NutC = Lc(.36f, .19f, .06f), CupC = Lc(.17f, .12f, .06f), StalkC = Lc(.12f, .3f, .06f), BulbC = Lc(.88f, .88f, .82f, .14f);
    const FColor StoneC = FLinearColor(.75f, .9f, 0.f, 1.f).ToFColor(false);
    enum EPart { PBody, PHead0, PHead1, PHead2, PArm, PLeg, PMush, PLeaf, PCone, PAcorn, PBulb, PStone, PartCount };
    constexpr float HipZ = 6.1f, AcornR = 2.2f;
    // (2026-11-29, the user: they must read as about 6 inches beside a human) Built a little large; drawn at this scale, so the
    // whole figure, hair and all, stands about 15.5 cm (6 in) and the mask's crown about 14 cm (measured in life step 128).
    constexpr float Scale = .94f;

    void Blob(FMapSurf& S, const FVector& C, const FVector& R, float Seed, const FColor& Col, int32 Rings = 8, int32 Segs = 12, float Lumps = .04f)
    {
        TArray<FVector> P, Out; TArray<FColor> Cs; TArray<int32> Tri;
        for (int32 I = 0; I <= Rings; ++I)
        {
            const float Ph = FMath::Lerp(-PI * .5f + .05f, PI * .5f - .05f, float(I) / Rings);
            for (int32 J = 0; J < Segs; ++J)
            {
                const float Th = 2 * PI * J / Segs; const FVector U(FMath::Cos(Ph) * FMath::Cos(Th), FMath::Cos(Ph) * FMath::Sin(Th), FMath::Sin(Ph));
                const float N = 1.f + Lumps * FMath::PerlinNoise3D(U * 2.3f + FVector(Seed, Seed * .7f, -Seed));
                P.Add(C + U * R * N); Out.Add(U); Cs.Add(Col);
                if (I < Rings) { const int32 A = I * Segs + J, B = I * Segs + (J + 1) % Segs; Tri.Append({A, B, B + Segs, A, B + Segs, A + Segs}); }
            }
        }
        S.Closed(P, Out, Tri, Cs);
    }
    void Spike(FMapSurf& Sf, const FVector& Bs, const FVector& Dir, float Len, float Rad, const FColor& Col)
    {
        FVector Ax = FVector::CrossProduct(Dir, FVector::UpVector).GetSafeNormal(); if (Ax.IsNearlyZero()) Ax = FVector::ForwardVector;
        const FVector Ay = FVector::CrossProduct(Dir, Ax).GetSafeNormal(), Tip = Bs + Dir * Len; FVector Q[3];
        for (int32 K = 0; K < 3; ++K) Q[K] = Bs + (Ax * FMath::Cos(2 * PI * K / 3) + Ay * FMath::Sin(2 * PI * K / 3)) * Rad;
        for (int32 K = 0; K < 3; ++K)
        {
            const FVector& A = Q[K]; const FVector& B = Q[(K + 1) % 3]; FVector Nn = FVector::CrossProduct(B - A, Tip - A).GetSafeNormal();
            if (FVector::DotProduct(Nn, (A + B + Tip) / 3.f - Bs) < 0.f) Nn = -Nn;
            Sf.TriFacing(Sf.Vert(A, Nn, FVector2D(0, 0), Col), Sf.Vert(B, Nn, FVector2D(1, 0), Col), Sf.Vert(Tip, Nn, FVector2D(.5f, 1), Col), Nn);
        }
    }
    void Leaf(FMapSurf& Sf, const FVector& P0, const FVector& Dir, const FVector& Hint, float Len, float Wd, const FColor& Col, float Curl = .15f)
    {
        FVector Sd = FVector::CrossProduct(Hint, Dir).GetSafeNormal(); if (Sd.IsNearlyZero()) Sd = FVector::CrossProduct(FVector::UpVector, Dir).GetSafeNormal();
        const FVector Nn = FVector::CrossProduct(Sd, Dir).GetSafeNormal();
        for (const float F : {1.f, -1.f})
        {
            const int32 B = Sf.V.Num(); constexpr int32 NU = 6;
            for (int32 U = 0; U <= NU; ++U) for (int32 J = 0; J <= 2; ++J)
            { const float Uf = float(U) / NU, W = Wd * FMath::Sin(PI * FMath::Max(Uf, .06f)) * (J - 1.f); Sf.Vert(P0 + Dir * (Uf * Len) + Sd * W + Nn * (F * .08f + Curl * Len * Uf * Uf + .04f * FMath::Abs(W)), Nn * F, FVector2D(Uf, J * .5f), Col); }
            for (int32 U = 0; U < NU; ++U) for (int32 J = 0; J < 2; ++J) { const int32 Q = B + U * 3 + J; if (F > 0.f) Sf.Quad(Q, Q + 1, Q + 4, Q + 3); else Sf.Quad(Q, Q + 3, Q + 4, Q + 1); }
        }
    }
    // A point on an ellipsoid's front (+X) at (Y, Z) from its centre.
    float FrontX(const FVector& C, const FVector& R, float Y, float Z) { return C.X + R.X * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square((Y - C.Y) / R.Y) - FMath::Square((Z - C.Z) / R.Z))); }

    // ---- the chwinga's parts (cm; each about its own pivot)
    void MakeBody(FMapSurf& S)   // (pivot at the hips)
    {
        const FVector C(0, 0, 2.5f), R(1.15f, 1.35f, 2.55f);
        Blob(S, C, R, 1.3f, Black, 10, 14);
        Blob(S, FVector(0, 0, .35f), FVector(1.f, 1.2f, .8f), 2.1f, Black);
        Blob(S, FVector(.1f, 0, 4.7f), FVector(.5f, .5f, .7f), 3.f, Black);
        // white dots down the chest and over the shoulders (the painting's markings)
        const FVector2D Dots[] = {{0.f, 3.2f}, {.35f, 2.6f}, {-.35f, 2.6f}, {0.f, 1.9f}, {.75f, 3.7f}, {-.75f, 3.7f}, {.5f, 1.3f}};
        for (const FVector2D& D : Dots) Blob(S, FVector(FrontX(C, R, D.X, D.Y) - .05f, D.X, D.Y), FVector(.1f, .17f, .17f), .5f, Dot, 4, 6, 0.f);
    }
    void MakeHead(FMapSurf& S, int32 Variant)   // (pivot at the top of the neck)
    {
        FRandomStream R(71 + Variant * 13);
        Blob(S, FVector(-.4f, 0, 1.9f), FVector(1.8f, 1.9f, 1.9f), 4.f + Variant, Black, 10, 14);
        const FVector Mc(.45f, 0, 1.8f), Mr(1.35f, 1.65f, 2.2f);
        Blob(S, Mc, Mr, 5.f + Variant, Mask, 12, 16, .02f);
        for (const float Sd : {-1.f, 1.f})   // eyes: tall dark ovals; under each a faint streak
        {
            const float Y = .6f * Sd, Z = 2.25f + (Variant == 1 ? .1f : 0.f);
            Blob(S, FVector(FrontX(Mc, Mr, Y, Z) - .1f, Y, Z), FVector(.2f, .26f, .44f), 6.f, Ink, 6, 8, 0.f);
            if (Variant != 2) Blob(S, FVector(FrontX(Mc, Mr, Y, 1.25f) - .05f, Y * 1.05f, 1.25f), FVector(.07f, .07f, .26f), 7.f, Ink, 4, 6, 0.f);
        }
        Blob(S, FVector(FrontX(Mc, Mr, 0.f, .75f) - .06f, 0, .75f), FVector(.09f, Variant == 0 ? .34f : .22f, .08f), 8.f, Ink, 4, 8, 0.f);
        // the hair: black tendrils curling out from the back, the crown and the sides
        const int32 N = 26 + Variant * 3;
        for (int32 K = 0; K < N; ++K)
        {
            FVector D(R.FRandRange(-1.f, .25f), R.FRandRange(-1.f, 1.f), R.FRandRange(-.4f, .75f)); D.Normalize();   // (more out to the sides and back than up)
            const FVector Start = FVector(-.4f, 0, 1.9f) + D * 1.65f;
            FVector E1 = FVector::CrossProduct(D, FVector::UpVector).GetSafeNormal(); if (E1.IsNearlyZero()) E1 = FVector::RightVector;
            const FVector E2 = FVector::CrossProduct(D, E1);
            const float L = R.FRandRange(1.8f, 3.4f), Spin = R.FRandRange(1.2f, 2.2f) * (R.FRand() < .5f ? -1.f : 1.f), A0 = R.FRandRange(0.f, 2 * PI);
            TArray<FVector> Pts;
            for (int32 I = 0; I <= 10; ++I)
            {
                const float T = I / 10.f, Rr = .1f + .75f * FMath::Pow(T, 1.4f), A = A0 + Spin * 2 * PI * T;
                Pts.Add(Start + D * (L * T) + (E1 * FMath::Cos(A) + E2 * FMath::Sin(A)) * Rr - FVector(0, 0, .5f * T * T));
            }
            S.Pipe(Pts, .2f, .06f, 5, 2, Hair, R.FRand() * 9.f);
        }
    }
    void MakeArm(FMapSurf& S)    // (pivot at the shoulder, hanging down)
    {
        const FVector Pts[] = {FVector(0, 0, 0), FVector(.18f, 0, -2.9f), FVector(.14f, 0, -5.5f)};   // (long and thin, as in the pictures: they reach over their hair to hold the leaf)
        S.Pipe(Pts, .34f, .24f, 6, 3, Black, 1.f);
        Blob(S, FVector(.17f, 0, -5.85f), FVector(.42f, .3f, .5f), 2.f, Black, 6, 8);
        for (const float Y : {-.2f, 0.f, .2f}) Spike(S, FVector(.22f, Y, -6.1f), FVector(.15f, Y * .5f, -1.f).GetSafeNormal(), .55f, .1f, Black);
        Blob(S, FVector(.32f, 0, -1.5f), FVector(.08f, .12f, .12f), 3.f, Dot, 4, 6, 0.f);
    }
    void MakeLeg(FMapSurf& S)    // (pivot at the hip)
    {
        const FVector Pts[] = {FVector(0, 0, 0), FVector(.08f, 0, -3.f), FVector(0, 0, -5.65f)};
        S.Pipe(Pts, .5f, .32f, 6, 3, Black, 2.f);
        Blob(S, FVector(.45f, 0, -5.95f), FVector(.85f, .42f, .3f), 3.f, Black, 6, 8);
        Blob(S, FVector(.5f, 0, -3.f), FVector(.08f, .13f, .13f), 4.f, Dot, 4, 6, 0.f);
    }
    // (2026-12-02, the user: make the chwinga mushrooms look better) Each toadstool its own shape and lean: a swollen, earthy
    // foot under a pale stem with a skirt, a chestnut cap darkest at its crown and golden at its wavy, down-curled rim, flecked
    // with pale warts, and pleated gills beneath (smooth lathes, as asked 2026-12-02 before).
    void Toadstool(FMapSurf& S, const FVector& At, float K, float Seed)
    {
        FRandomStream R(int32(Seed * 977.f) + 13); const int32 Base = S.V.Num();
        const float H = (22.f + R.FRandRange(-1.5f, 2.f)) * K, W = (12.f + R.FRandRange(-1.2f, 1.6f)) * K, Top = (17.3f + R.FRandRange(-.8f, .8f)) * K;
        const float Sr = R.FRandRange(.9f, 1.12f);
        const FVector2D Stem[] = {{3.2f * K * Sr, Top}, {3.4f * K * Sr, Top * .76f}, {3.8f * K * Sr, Top * .42f}, {4.7f * K * Sr, Top * .15f}, {5.9f * K * Sr, Top * .035f}, {5.3f * K * Sr, 0.f}, {0.f, 0.f}};
        const FColor StemCols[] = {Lc(.76f, .72f, .6f), Lc(.73f, .68f, .55f), Lc(.66f, .59f, .45f), Lc(.5f, .41f, .27f), Lc(.3f, .23f, .13f), Lc(.22f, .17f, .1f), Lc(.22f, .17f, .1f)};
        S.LatheSmooth(At, Stem, 28, StemC, 4, 1.f, StemCols, .05f, 3, R.FRandRange(0.f, 6.f), .2f);
        if (K > .5f)   // (a torn skirt round the stem's top)
        {
            const FVector2D Skirt[] = {{3.5f * K * Sr, Top * .86f}, {4.9f * K * Sr, Top * .81f}, {5.1f * K * Sr, Top * .74f}, {4.2f * K * Sr, Top * .77f}};
            const FColor SkC[] = {Lc(.74f, .7f, .58f), Lc(.7f, .65f, .52f), Lc(.6f, .54f, .4f), Lc(.56f, .5f, .37f)};
            S.LatheSmooth(At, Skirt, 28, StemC, 3, 1.f, SkC, .12f, 6, R.FRandRange(0.f, 6.f), .3f);
        }
        const FVector2D Cap[] = {{0.f, H + .7f * K}, {2.6f * K, H + .55f * K}, {5.6f * K, H - .35f * K}, {8.6f * K, H - 2.1f * K}, {W - .7f * K, H - 4.4f * K}, {W, H - 6.f * K}, {W - .45f * K, H - 6.7f * K}};
        const FColor CapCols[] = {Lc(.2f, .075f, .025f), Lc(.24f, .09f, .03f), Lc(.34f, .15f, .05f), Lc(.48f, .25f, .085f), Lc(.62f, .38f, .15f), Lc(.7f, .48f, .22f), Lc(.66f, .54f, .34f)};
        const float WaveT = R.FRandRange(0.f, 6.f);
        S.LatheSmooth(At, Cap, 40, CapC, 4, 1.f, CapCols, .07f, R.RandRange(4, 6), WaveT, .45f);
        const FVector2D Gill[] = {{W - .45f * K, H - 6.7f * K}, {(W + 3.3f * K) * .5f, H - 6.1f * K}, {3.3f * K * Sr, H - 5.5f * K}};
        const FColor GillCols[] = {Lc(.6f, .52f, .4f), Lc(.56f, .48f, .36f), Lc(.46f, .38f, .27f)};
        S.LatheSmooth(At, Gill, 40, GillC, 4, 1.f, GillCols);
        // the gills: thin blades radiating under the cap, deepest midway, both faces
        const int32 Ng = K > .4f ? 44 : 26; const float G0 = 3.4f * K * Sr, G1 = W - .7f * K;
        for (int32 Q = 0; Q < Ng; ++Q)
        {
            const float A = 2 * PI * (Q + .5f) / Ng; const FVector Rd(FMath::Cos(A), FMath::Sin(A), 0.f), Nside(-Rd.Y, Rd.X, 0.f);
            auto Under = [&](float Rr) { const float T = (Rr - G0) / FMath::Max(G1 - G0, .01f); return FMath::Lerp(H - 5.55f * K, H - 6.55f * K, T) - .02f * K; };
            FVector Pt[6]; const float Ts[3] = {0.f, .5f, 1.f};
            for (int32 Kk = 0; Kk < 3; ++Kk)
            {
                const float Rr = FMath::Lerp(G0, G1, Ts[Kk]), Z = Under(Rr);
                Pt[Kk] = At + Rd * Rr + FVector(0, 0, Z); Pt[Kk + 3] = Pt[Kk] - FVector(0, 0, .75f * K * FMath::Sin(PI * FMath::Lerp(.12f, .88f, Ts[Kk])));
            }
            for (const float Sd : {1.f, -1.f})
            {
                const FVector Nn = Nside * Sd; int32 Id[6];
                for (int32 Kk = 0; Kk < 6; ++Kk) Id[Kk] = S.Vert(Pt[Kk], Nn, FVector2D(0, 0), Kk < 3 ? Lc(.58f, .5f, .38f) : Lc(.5f, .42f, .3f));
                S.TriFacing(Id[0], Id[1], Id[4], Nn); S.TriFacing(Id[0], Id[4], Id[3], Nn); S.TriFacing(Id[1], Id[2], Id[5], Nn); S.TriFacing(Id[1], Id[5], Id[4], Nn);
            }
        }
        // pale warts over the cap
        const int32 Nw = K > .4f ? R.RandRange(5, 9) : R.RandRange(2, 4);
        for (int32 Q = 0; Q < Nw; ++Q)
        {
            const float A = R.FRandRange(0.f, 2 * PI), T = R.FRandRange(.15f, .78f), Rr = T * (W - .7f * K);
            float Z = H + .7f * K;   // (the cap's height there, from its profile)
            for (int32 Pi = 0; Pi + 1 < 5; ++Pi) if (Rr >= Cap[Pi].X && Rr <= Cap[Pi + 1].X) Z = FMath::Lerp(Cap[Pi].Y, Cap[Pi + 1].Y, (Rr - Cap[Pi].X) / FMath::Max(Cap[Pi + 1].X - Cap[Pi].X, .01f));
            const float Rw = R.FRandRange(.35f, .7f) * K;
            Blob(S, At + FVector(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, Z + .05f * K), FVector(Rw, Rw * R.FRandRange(.8f, 1.2f), Rw * .35f), Seed + Q, Lc(.8f, .76f, .64f), 4, 8, .15f);
        }
        // its lean, about its foot
        const FQuat Lean(FRotator(R.FRandRange(-9.f, 9.f), R.FRandRange(0.f, 360.f), R.FRandRange(-9.f, 9.f)));
        for (int32 V = Base; V < S.V.Num(); ++V)
        {
            S.V[V] = At + Lean.RotateVector(S.V[V] - At); S.N[V] = Lean.RotateVector(S.N[V]);
            S.Tan[V].TangentX = Lean.RotateVector(S.Tan[V].TangentX);
        }
    }
    void MakeMush(FMapSurf& S)   // (pivot on the ground; the cluster a chwinga hides behind)
    {
        Toadstool(S, FVector(0, 0, 0), 1.f, 0.f);
        Toadstool(S, FVector(-1.5f, 8.f, 0), .62f, 1.f);
        Toadstool(S, FVector(1.5f, -7.5f, 0), .48f, 2.f);
        Toadstool(S, FVector(-4.f, -3.f, 0), .3f, 3.f);
        Toadstool(S, FVector(5.f, 4.5f, 0), .22f, 4.f);
        // fallen leaves and moss about their feet
        FRandomStream R(71);
        for (int32 Q = 0; Q < 9; ++Q)
        {
            const float A = R.FRandRange(0.f, 2 * PI), D = R.FRandRange(3.f, 11.f);
            Blob(S, FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, .15f), FVector(R.FRandRange(1.4f, 2.4f), R.FRandRange(.8f, 1.4f), .18f), 50.f + Q, Q % 3 ? Lc(.2f, .11f, .04f) : Lc(.06f, .16f, .03f), 3, 8, .3f);
        }
    }
    void MakeLeaf(FMapSurf& S)   // (pivot at its middle; along X)
    {
        Leaf(S, FVector(-19.f, 0, 0), FVector(1, 0, 0), FVector(0, 0, 1), 38.f, 9.f, LeafC, .05f);
        const FVector Rib[] = {FVector(-20.f, 0, .25f), FVector(0, 0, .35f), FVector(18.f, 0, -.6f)};
        S.Pipe(Rib, .32f, .12f, 4, 3, RibC, 1.f);
    }
    void MakeCone(FMapSurf& S)   // (an ordinary pinecone, standing on its base)
    {
        const FVector2D Body[] = {{0.f, 8.4f}, {1.f, 8.f}, {1.9f, 6.4f}, {2.3f, 4.f}, {2.1f, 1.8f}, {1.3f, .4f}, {0.f, 0.f}};
        S.Lathe(FVector::ZeroVector, Body, 10, ConeC);
        for (int32 Ring = 0; Ring < 8; ++Ring)
        {
            const float Z = .9f + Ring * .95f, Rr = FMath::Sin(PI * FMath::Clamp(Z / 8.6f, .08f, .95f)) * 2.3f;
            for (int32 K = 0; K < 9; ++K)
            {
                const float A = 2 * PI * (K + .5f * (Ring % 2)) / 9; const FVector Out(FMath::Cos(A), FMath::Sin(A), 0.f);
                Spike(S, FVector(0, 0, Z) + Out * Rr * .85f, (Out + FVector(0, 0, -.35f)).GetSafeNormal(), 1.3f, .55f, ScaleC);
            }
        }
    }
    void MakeAcorn(FMapSurf& S)  // (lying on its side, its length along Y: it rolls about Y)
    {
        Blob(S, FVector(0, .5f, 0), FVector(AcornR, 2.7f, AcornR), 1.f, NutC, 10, 14, .02f);
        Spike(S, FVector(0, 3.1f, 0), FVector(0, 1, 0), .5f, .3f, NutC);
        Blob(S, FVector(0, -1.4f, 0), FVector(AcornR + .2f, 1.35f, AcornR + .2f), 2.f, CupC, 8, 14, .16f);
        Spike(S, FVector(0, -2.6f, 0), FVector(0, -1, 0), 1.f, .25f, CupC);
    }
    void MakeBulb(FMapSurf& S)   // (a glowing white bulb on a long stalk, its foot at the pivot: the painting's flowers)
    {
        const FVector Stalk[] = {FVector(0, 0, 0), FVector(.8f, 0, 12.f), FVector(2.6f, 0, 23.f), FVector(4.f, 0, 29.f)};
        S.Pipe(Stalk, .35f, .2f, 5, 3, StalkC, 1.f);
        Blob(S, FVector(4.6f, 0, 31.7f), FVector(1.6f, 1.6f, 2.7f), 3.f, BulbC, 8, 12, .03f);
        Spike(S, FVector(4.9f, 0, 34.f), FVector(.15f, 0, 1.f).GetSafeNormal(), 1.3f, .55f, BulbC);
        Leaf(S, FVector(.2f, 0, .5f), FVector(.25f, .5f, 1.f).GetSafeNormal(), FVector(1, 0, 0), 16.f, 1.6f, StalkC, .25f);
        Leaf(S, FVector(.2f, 0, .5f), FVector(.3f, -.6f, 1.f).GetSafeNormal(), FVector(1, 0, 0), 13.f, 1.4f, StalkC, .3f);
    }
    void MakeStone(FMapSurf& S) { Blob(S, FVector(0, 0, 3.f), FVector(15.f, 11.f, 9.f), 7.f, StoneC, 10, 14, .22f); }

    const TArray<FMapSurf>& Parts()
    {
        static const TArray<FMapSurf> S = []()
        {
            TArray<FMapSurf> O; O.SetNum(PartCount);
            MakeBody(O[PBody]); for (int32 V = 0; V < 3; ++V) MakeHead(O[PHead0 + V], V); MakeArm(O[PArm]); MakeLeg(O[PLeg]);
            MakeMush(O[PMush]); MakeLeaf(O[PLeaf]); MakeCone(O[PCone]); MakeAcorn(O[PAcorn]); MakeBulb(O[PBulb]); MakeStone(O[PStone]);
            return O;
        }();
        return S;
    }
    float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    float Approach(float V, float To, float Rate, float Dt) { return FMath::FInterpTo(V, To, Dt, Rate); }
    float YawTo(const FVector2D& D) { return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); }
}

const TArray<TWeakObjectPtr<AFeyChwingas>>& AFeyChwingas::All() { return GChwingas; }

AFeyChwingas::AFeyChwingas()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

AFeyChwingas* AFeyChwingas::Spawn(UWorld* World, int32 InDistrict)
{
    if (!World || !FeyMap::IsDenseWood(InDistrict)) return nullptr;
    FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AFeyChwingas* A = World->SpawnActor<AFeyChwingas>(FeyWorld(FVector::ZeroVector), FRotator::ZeroRotator, Sp);
    if (!A) return nullptr;
    A->District = InDistrict;
    A->Build();
    GChwingas.Add(A);
    return A;
}

void AFeyChwingas::EndPlay(const EEndPlayReason::Type Reason)
{
    GChwingas.RemoveAll([this](const TWeakObjectPtr<AFeyChwingas>& P) { return !P.IsValid() || P.Get() == this; });
    Super::EndPlay(Reason);
}

int32 AFeyChwingas::Count(int32 InRole) const { int32 N = 0; for (const FImp& C : Imps) N += InRole < 0 || C.Role == InRole; return N; }

FVector AFeyChwingas::LeafAt() const
{
    for (const FGroup& G : Groups) if (G.Role == Procession && G.Prop) return G.Prop->GetRelativeLocation();
    return FVector::ZeroVector;
}

float AFeyChwingas::ImpHeight(int32 I, float* OutHead) const
{
    const FImp& C = Imps[I]; const float Feet = FeyWorld(C.Pos).Z;
    TArray<USceneComponent*> Kids; C.Root->GetChildrenComponents(true, Kids);
    float Top = Feet;
    for (USceneComponent* K : Kids)
        if (const UPrimitiveComponent* P = Cast<UPrimitiveComponent>(K))
            if (!C.Held || (K != C.Held && !K->IsAttachedTo(C.Held))) Top = FMath::Max(Top, P->Bounds.Origin.Z + P->Bounds.BoxExtent.Z);
    if (OutHead) *OutHead = C.Head->GetComponentTransform().TransformPosition(FVector(.45f, 0.f, 1.8f + 2.2f)).Z - Feet;   // (the mask's crown)
    return Top - Feet;
}

float AFeyChwingas::Ground(const FVector2D& P) const { return FeyMap::LandZ(District, P.X, P.Y); }

USceneComponent* AFeyChwingas::Scene(USceneComponent* Parent, const FName& Name)
{
    auto* C = NewObject<USceneComponent>(this, Name); C->SetupAttachment(Parent); C->RegisterComponent(); return C;
}

UProceduralMeshComponent* AFeyChwingas::Mesh(USceneComponent* Parent, int32 Which, const FName& Name)
{
    UMaterialInterface* Plant = nullptr; UMaterialInterface* Root = nullptr;   // (2026-12-25: not kept: a level can be loaded twice)
    Plant = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyPlant.M_FeyPlant"));
    if (!Root) Root = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyRoot.M_FeyRoot"));
    const FMapSurf& S = Parts()[Which];
    auto* Pm = NewObject<UProceduralMeshComponent>(this, Name); Pm->SetupAttachment(Parent); Pm->bUseAsyncCooking = false;
    Pm->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false);
    Pm->SetMaterial(0, Which == PStone ? Root : Plant);
    Pm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Pm->SetCastShadow(Which == PBody || Which >= PHead0 && Which <= PHead2 || Which >= PMush);
    Pm->SetCullDistance(Which >= PMush ? 7000.f : 5000.f);
    Pm->RegisterComponent(); Meshes.Add(Pm);
    return Pm;
}

int32 AFeyChwingas::AddImp(int32 InRole, const FVector2D& At, float Yaw, int32 Group, int32 Slot, const FVector& Shelter)
{
    const int32 I = Imps.Num(); FImp& C = Imps.AddDefaulted_GetRef();
    C.Role = InRole; C.Group = Group; C.Slot = Slot; C.Yaw = Yaw; C.Seed = FMath::Frac(At.X * .0137f + At.Y * .0071f + I * .37f) * 10.f;
    C.Pos = C.Home = FVector(At, Ground(At)); C.Shelter = Shelter; C.Goal = At; C.Wait = 1.f + FMath::Frac(C.Seed) * 3.f;
    const FName Base = *FString::Printf(TEXT("Chwinga%d"), I);
    C.Root = Scene(GetRootComponent(), *(Base.ToString() + TEXT("Root")));
    C.Hips = Scene(C.Root, *(Base.ToString() + TEXT("Hips"))); C.Hips->SetRelativeLocation(FVector(0, 0, HipZ));
    Mesh(C.Hips, PBody, *(Base.ToString() + TEXT("Body")));
    C.Head = Scene(C.Hips, *(Base.ToString() + TEXT("Head"))); C.Head->SetRelativeLocation(FVector(.1f, 0, 4.9f));
    Mesh(C.Head, PHead0 + I % 3, *(Base.ToString() + TEXT("HeadMesh")));
    for (int32 K = 0; K < 2; ++K)
    {
        const float Sd = K ? 1.f : -1.f;
        C.Arm[K] = Scene(C.Hips, *FString::Printf(TEXT("%sArm%d"), *Base.ToString(), K)); C.Arm[K]->SetRelativeLocation(FVector(.1f, 1.45f * Sd, 4.f));
        Mesh(C.Arm[K], PArm, *FString::Printf(TEXT("%sArmMesh%d"), *Base.ToString(), K));
        C.Leg[K] = Scene(C.Root, *FString::Printf(TEXT("%sLeg%d"), *Base.ToString(), K)); C.Leg[K]->SetRelativeLocation(FVector(0, .72f * Sd, HipZ));
        Mesh(C.Leg[K], PLeg, *FString::Printf(TEXT("%sLegMesh%d"), *Base.ToString(), K));
    }
    if (InRole == Bulb)
    {
        C.Held = Scene(C.Root, *(Base.ToString() + TEXT("Held"))); C.Held->SetRelativeLocationAndRotation(FVector(2.9f, 1.7f, 3.2f), FRotator(-6.f, 0.f, -8.f)); C.Held->SetRelativeScale3D(FVector(.75f));
        Mesh(C.Held, PBulb, *(Base.ToString() + TEXT("Bulb")));
    }
    if (Group >= 0) Groups[Group].Members.Add(I);
    return I;
}

UE_DISABLE_OPTIMIZATION   // (2026-11-29: built once per wood; the long layout function is kept out of the optimiser, as AFeyMound::Build)
void AFeyChwingas::Build()
{
    Chime = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FeyFairyBell_00.SFX_FeyFairyBell_00"));
    Falloff = NewObject<USoundAttenuation>(this); Falloff->Attenuation.bAttenuate = Falloff->Attenuation.bSpatialize = true;
    Falloff->Attenuation.FalloffDistance = 900.f; Falloff->Attenuation.AttenuationShapeExtents = FVector(60.f, 0, 0);
    // ---- the path, as the trials read it, and the places along it already taken
    int32 Tin = -1, Tout = -1;
    for (int32 Th = 0; Th < FeyMap::Thresholds; ++Th) { if (FeyMap::Threshold(Th).B == District) Tin = Th; if (FeyMap::Threshold(Th).A == District) Tout = Th; }
    TArray<FVector2D> Route; for (const FVector& P : FeyMap::Walk(District, Tin, Tout)) if (!Route.Num() || FVector2D::Distance(Route.Last(), FVector2D(P)) > 10.f) Route.Add(FVector2D(P));
    TArray<float> Cum; Cum.Add(0.f); for (int32 I = 1; I < Route.Num(); ++I) Cum.Add(Cum.Last() + FVector2D::Distance(Route[I - 1], Route[I]));
    const float Total = Cum.Num() ? Cum.Last() : 0.f;
    auto At = [&](float S, FVector2D& OutP, FVector2D& OutT)
    {
        int32 I = 1; while (I + 1 < Route.Num() && Cum[I] < S) ++I;
        const float U = FMath::Clamp((S - Cum[I - 1]) / FMath::Max(1.f, Cum[I] - Cum[I - 1]), 0.f, 1.f);
        OutP = FMath::Lerp(Route[I - 1], Route[I], U); OutT = (Route[I] - Route[I - 1]).GetSafeNormal();
    };
    auto Clear = [&](const FVector2D& P, float Pad)
    {
        for (const FeyDeep::FCrossing& X : FeyDeep::Crossings()) if (X.D == District && FVector2D::Distance(P, X.Centre) < X.HalfLen + Pad) return false;
        for (const FeyDeep::FSlot& Sl : FeyDeep::Slots()) if (Sl.D == District && FVector2D::Distance(P, Sl.Centre) < 900.f + Pad) return false;
        if (FVector2D::Distance(P, FVector2D(FeyMap::Checkpoint(District))) < 600.f + Pad) return false;
        if (FVector2D::Distance(P, FeyMap::District(District).Hub) < 800.f + Pad) return false;
        return true;
    };
    // Straight stretches: the path's way the same 3 m before and after.
    TArray<float> Places;
    for (float S = 1800.f; S < Total - 1800.f; S += 100.f)
    {
        FVector2D P, T, P0, T0, P1, T1; At(S, P, T); At(S - 300.f, P0, T0); At(S + 300.f, P1, T1);
        if (FVector2D::DotProduct(T0, T1) < .85f || !Clear(P, 250.f)) continue;
        if (Places.Num() && S - Places.Last() < 900.f) continue;
        Places.Add(S);
    }
    // (and a looser pass for those on their own: curves allowed, nearer the pieces; filled in after the groups)
    TArray<float> Loose;
    for (float S = 1500.f; S < Total - 1500.f; S += 100.f)
    {
        FVector2D P, T; At(S, P, T);
        if (!Clear(P, 0.f)) continue;
        bool bNear = false; for (const float Q : Places) bNear |= FMath::Abs(Q - S) < 700.f; for (const float Q : Loose) bNear |= FMath::Abs(Q - S) < 700.f;
        if (!bNear) Loose.Add(S);
    }
    const int32 Order[] = {Procession, Peek, Ceremony, Wander, Peek, Peek, Wander, Peek, Wander, Peek};
    int32 Made[Roles] = {0};
    const int32 Want[Roles] = {4, 3, 1, 1, 0, 0, 0};   // (peekers, wanderers, one procession, one ceremony)
    int32 Oi = 0;
    const int32 Strict = Places.Num(); Places.Append(Loose);
    for (int32 Pi = 0; Pi < Places.Num(); ++Pi)
    {
        // the next role still wanted, in the order above
        int32 Rl = -1; for (int32 Tries = 0; Tries < UE_ARRAY_COUNT(Order) && Rl < 0; ++Tries, ++Oi) { const int32 Rr = Order[Oi % UE_ARRAY_COUNT(Order)]; if (Made[Rr] < Want[Rr]) Rl = Rr; }
        if (Rl < 0) break;
        if (Pi >= Strict && (Rl == Procession || Rl == Ceremony)) { for (int32 Rr : {int32(Peek), int32(Wander)}) if (Made[Rr] < Want[Rr]) { Rl = Rr; break; } if (Rl == Procession || Rl == Ceremony) continue; }   // (the groups only where it is straight and open)
        FVector2D P, T; At(Places[Pi], P, T); const FVector2D Pp(-T.Y, T.X); const float Side = Pi % 2 ? 1.f : -1.f;
        const FVector2D Out = Pp * Side;   // (away from the path's line, on this side)
        auto Shelt = [&](const FVector2D& Q) { return FVector(Q, Ground(Q)); };
        if (Rl == Peek)
        {
            const FVector2D Mq = P + Out * 205.f; UProceduralMeshComponent* M = Mesh(GetRootComponent(), PMush, *FString::Printf(TEXT("ChwingaMush%d"), Pi));
            M->SetRelativeLocationAndRotation(FVector(Mq, Ground(Mq) - 1.f), FRotator(0.f, YawTo(-Out) + 20.f * Side, 0.f));
            const FVector2D Hide = Mq + Out * 15.f - T * 4.f;
            const int32 I = AddImp(Peek, Hide, YawTo(-Out), -1, 0, Shelt(Mq));
            Imps[I].PeekOut = (Pi % 4 < 2 ? T : -T);
        }
        else if (Rl == Wander)
        {
            const FVector2D H = P + Out * 165.f;
            AddImp(Wander, H, YawTo(T), -1, 0, Shelt(P + Out * 300.f));
        }
        else if (Rl == Procession)
        {
            FGroup& G = Groups.AddDefaulted_GetRef(); const int32 Gi = Groups.Num() - 1; G.Role = Procession; G.A = P - Out * 320.f; G.B = P + Out * 320.f; G.U = .15f;
            G.Prop = Mesh(GetRootComponent(), PLeaf, TEXT("ChwingaLeaf")); G.AlarmT = YawTo(G.B - G.A);
            for (int32 K = 0; K < 5; ++K) AddImp(Procession, FMath::Lerp(G.A, G.B, G.U) - (G.B - G.A).GetSafeNormal() * (K * 9.5f), YawTo(G.B - G.A), Gi, K, Shelt(G.A - Out * 60.f));
        }
        else if (Rl == Ceremony)
        {
            FGroup& G = Groups.AddDefaulted_GetRef(); const int32 Gi = Groups.Num() - 1; G.Role = Ceremony; G.A = P + Out * 170.f;
            G.Prop = Mesh(GetRootComponent(), PCone, TEXT("ChwingaCone"));
            G.Prop->SetRelativeLocationAndRotation(FVector(G.A, Ground(G.A) - .4f), FRotator(4.f, 30.f, -3.f));
            for (int32 K = 0; K < 4; ++K)
            {
                const float A = YawTo(-Out) + (K - 1.5f) * 32.f; const FVector2D D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A)));
                AddImp(Ceremony, G.A + D * (K % 2 ? 25.f : 22.f), YawTo(-D), Gi, K, Shelt(P + Out * 320.f));
            }
        }
        ++Made[Rl];
    }
    // ---- (Dense Wood 1) the glade at the side path's end (FeyMap::Glade)
    if (District == FeyMap::DenseWood1)
    {
        bGlade = true; const FeyMap::FGlade& Gl = FeyMap::Glade();
        const FVector2D Kn(Gl.Knoll), Sp(Gl.Spring), Down = (Gl.C - Kn).GetSafeNormal(), Side(-Down.Y, Down.X);
        // the knoll and the acorn: from the floor below it up toward its crest
        Acorn.Bottom = Kn + Down * (Gl.KnollR + 20.f); Acorn.Top = Kn + Down * 30.f; Acorn.U = 0.f;
        Acorn.Comp = Mesh(GetRootComponent(), PAcorn, TEXT("ChwingaAcorn"));
        FGroup& G = Groups.AddDefaulted_GetRef(); const int32 Gi = Groups.Num() - 1; G.Role = Relocation;
        for (int32 K = 0; K < 4; ++K) AddImp(Relocation, Acorn.Bottom + Down * 6.f + Side * ((K - 1.5f) * 4.f), YawTo(-Down), Gi, K, FVector(Gl.Tree, Ground(Gl.Tree)));
        // the spring: mossy stones round its back, glowing bulbs at its edge, two sitting at the water, one holding a bulb
        FRandomStream R(53);
        const FVector2D Front = -Gl.In;   // (the spring's side toward the glade)
        for (int32 K = 0; K < 8; ++K)
        {
            const float A = YawTo(Gl.In) + FMath::Lerp(-110.f, 110.f, K / 7.f) + R.FRandRange(-8.f, 8.f); const FVector2D D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A)));
            const FVector2D Q = Sp + D * (Gl.Spring.Z + R.FRandRange(10.f, 35.f));
            UProceduralMeshComponent* St = Mesh(GetRootComponent(), PStone, *FString::Printf(TEXT("ChwingaStone%d"), K));
            St->SetRelativeLocationAndRotation(FVector(Q, Ground(Q) - 4.f), FRotator(R.FRandRange(-8.f, 8.f), R.FRandRange(0.f, 360.f), R.FRandRange(-8.f, 8.f))); St->SetRelativeScale3D(FVector(R.FRandRange(.8f, 1.7f), R.FRandRange(.8f, 1.4f), R.FRandRange(.8f, 1.5f)));
        }
        for (int32 K = 0; K < 5; ++K)
        {
            const float A = YawTo(Gl.In) + FMath::Lerp(-75.f, 75.f, K / 4.f); const FVector2D D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A)));
            const FVector2D Q = Sp + D * (Gl.Spring.Z + 55.f + 25.f * (K % 2));
            UProceduralMeshComponent* B = Mesh(GetRootComponent(), PBulb, *FString::Printf(TEXT("ChwingaBulbPlant%d"), K));
            B->SetRelativeLocationAndRotation(FVector(Q, Ground(Q) - 1.f), FRotator(0.f, YawTo(-D) + R.FRandRange(-30.f, 30.f), 0.f)); B->SetRelativeScale3D(FVector(R.FRandRange(1.f, 1.4f)));
        }
        const FVector Water(Sp, Gl.WaterZ);
        for (int32 K = 0; K < 2; ++K)
        {
            const float A = YawTo(Front) + (K ? 28.f : -34.f); const FVector2D D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A)));
            const int32 I = AddImp(Sit, Sp + D * (Gl.Spring.Z + (K ? 4.f : 12.f)), YawTo(-D), -1, K, Water); Imps[I].bSit = true;
        }
        { const float A = YawTo(Front) + 62.f; const FVector2D D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A)));
          AddImp(Bulb, Sp + D * (Gl.Spring.Z + 30.f), YawTo(-D) + 25.f, -1, 0, Water); }
        for (int32 K = 0; K < 2; ++K) { const FVector2D H = Gl.C + Side * (K ? -260.f : -120.f) + Gl.In * (K ? -150.f : 120.f); AddImp(Wander, H, R.FRandRange(0.f, 360.f), -1, 0, FVector(Gl.Tree, Ground(Gl.Tree))); }
    }
    for (FImp& C : Imps) Pose(C, FVector(1e9f, 1e9f, 0.f));
    Built += Imps.Num();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_CHWINGAS district=%s total=%d peek=%d wander=%d procession=%d ceremony=%d relocation=%d spring=%d places=%d path_m=%.0f meshes=%d"),
        FeyMap::District(District).Name, Imps.Num(), Count(Peek), Count(Wander), Count(Procession), Count(Ceremony), Count(Relocation), Count(Sit) + Count(Bulb), Places.Num(), Total / 100.f, Meshes.Num());
}
UE_ENABLE_OPTIMIZATION

void AFeyChwingas::Play(const FVector& Local, float Volume, float Pitch)
{
    if (Chime) UGameplayStatics::PlaySoundAtLocation(this, Chime, FeyWorld(Local), Volume, Pitch * FMath::FRandRange(.95f, 1.05f), 0.f, Falloff);
}

void AFeyChwingas::Tick(float Dt)
{
    Super::Tick(Dt);
    Dt = FMath::Min(Dt, .1f); Clock += Dt;
    const AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    const bool bHim = Chuck != nullptr;
    const FVector Him = bHim ? FeyLocal(Chuck->GetActorLocation()) - FVector(0, 0, 34.f) : FVector(1e9f, 1e9f, 0.f);
    for (FGroup& G : Groups) TickGroup(G, Dt, Him, bHim);
    for (FImp& C : Imps)
    {
        TickImp(C, Dt, Him, bHim);
        Pose(C, Him);
    }
}

// The group's activity, while all of it is about its business; its alarm shared.
void AFeyChwingas::TickGroup(FGroup& G, float Dt, const FVector& Him, bool bHim)
{
    bool bWatch = false, bFlee = false, bAllBusy = true;
    for (const int32 I : G.Members)
    {
        const FImp& C = Imps[I]; const float D = FVector::Dist2D(C.Pos, Him);
        bWatch |= D < WatchR; bFlee |= D < FleeR || C.Mode == Flee;
        bAllBusy &= C.Mode == Busy || C.Mode == Watch;
    }
    for (const int32 I : G.Members)
    {
        FImp& C = Imps[I];
        if (bFlee && (C.Mode == Busy || C.Mode == Watch)) { C.Mode = Flee; C.ModeT = 0.f; }
        else if (bWatch && C.Mode == Busy) { C.Mode = Watch; C.ModeT = 0.f; ++Watches; }
        else if (!bWatch && C.Mode == Watch) { C.Mode = Busy; C.ModeT = 0.f; }
    }
    const bool bGo = bAllBusy && !bWatch && !bFlee;
    G.T += Dt;
    if (G.Role == Procession)
    {
        const FVector2D Way = (G.B - G.A).GetSafeNormal() * G.Dir; const float Len = FVector2D::Distance(G.A, G.B);
        if (bGo)
        {
            if (G.Phase == 0)
            {
                G.U += G.Dir * 21.f * Dt / Len;
                if (G.U > .96f || G.U < .04f) { G.U = FMath::Clamp(G.U, .04f, .96f); G.Phase = 1; G.T = 0.f; }
            }
            else if (G.T > 2.2f) { G.Dir = -G.Dir; G.Phase = 0; G.T = 0.f; ++LeafTurns; }   // (a solemn pause, then back the way they came)
        }
        const FVector2D Lead = FMath::Lerp(G.A, G.B, G.U);
        FVector Mid = FVector::ZeroVector; int32 N = 0;
        for (const int32 I : G.Members)
        {
            FImp& C = Imps[I];
            if (C.Mode == Busy || C.Mode == Watch) C.Goal = Lead - Way * (C.Slot * 9.5f);
            if (C.Mode == Busy && G.Phase == 1) C.Goal = FVector2D(C.Pos);
            Mid += C.Pos; ++N;
        }
        Mid /= FMath::Max(1, N);
        const bool bAloft = bAllBusy && !bFlee;
        const FVector2D Lp = bAloft ? FVector2D(Mid) : FVector2D(G.Prop->GetRelativeLocation());
        const float Z = bAloft ? Mid.Z + 16.f + .3f * FMath::Sin(G.T * 3.f) : Ground(Lp) + .6f;
        const FVector Was = G.Prop->GetRelativeLocation();
        G.AlarmT += FMath::FindDeltaAngleDegrees(G.AlarmT, YawTo(Way)) * FMath::Min(1.f, Dt * 1.5f);   // (the leaf's yaw: it swings round as they turn)
        G.Prop->SetRelativeLocationAndRotation(FVector(FMath::Lerp(FVector2D(Was), Lp, FMath::Min(1.f, Dt * 8.f)), FMath::FInterpTo(Was.Z, Z, Dt, 6.f)), FRotator(bAloft ? 2.f * FMath::Sin(G.T * 2.1f) : 0.f, G.AlarmT, bAloft ? 3.f * FMath::Sin(G.T * 1.7f) : 0.f));
    }
    else if (G.Role == Relocation)
    {
        // The acorn: pushed up from the floor below the knoll toward its crest; near the top it gets away from them, rolls back
        // down past where they began and leaves them flat on their faces; they get up, go down after it and begin again.
        const FVector2D Up = (Acorn.Top - Acorn.Bottom).GetSafeNormal(), Side(-Up.Y, Up.X); const float Len = FVector2D::Distance(Acorn.Bottom, Acorn.Top);
        Acorn.T += Dt;
        float Move = 0.f;
        if (Acorn.Phase == 0)   // pushing (in fits and starts)
        {
            if (bGo) { const float V = 14.f * (.55f + .45f * FMath::Sin(Acorn.T * 2.4f)) * (Acorn.U < 0.f ? 1.3f : 1.f); Move = V * Dt; Acorn.U += Move / Len; }
            if (Acorn.U > .8f) { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ACORN slip t=%.1f"), Clock); Acorn.Phase = 1; Acorn.T = 0.f; Acorn.V = 0.f; ++AcornSlips; Play(FVector(FMath::Lerp(Acorn.Bottom, Acorn.Top, Acorn.U), Ground(Acorn.Top)), .12f, .8f); }
        }
        else if (Acorn.Phase == 1)   // rolling back down, then on across the floor, slowing
        {
            Acorn.V = Acorn.U > 0.f ? FMath::Min(Acorn.V + 95.f * Dt, 85.f) : FMath::Max(Acorn.V - 70.f * Dt, 0.f);
            Move = -Acorn.V * Dt; Acorn.U += Move / Len;
            if (Acorn.U < 0.f && Acorn.V <= 0.f) { Acorn.Phase = 2; Acorn.T = 0.f; }
        }
        else if (Acorn.Phase == 2 && Acorn.T > 1.6f) { Acorn.Phase = 3; Acorn.T = 0.f; }   // (lying there a moment)
        else if (Acorn.Phase == 3 && Acorn.T > 1.4f) { Acorn.Phase = 4; Acorn.T = 0.f; }   // (getting up)
        const FVector2D Ap = FMath::Lerp(Acorn.Bottom, Acorn.Top, Acorn.U);
        Acorn.Roll += Move / AcornR * 57.3f;
        Acorn.Pos = FVector(Ap, Ground(Ap) + AcornR - .3f);
        if (Acorn.Comp) Acorn.Comp->SetRelativeLocationAndRotation(Acorn.Pos, FQuat(FRotator(0.f, YawTo(Up), 0.f)) * FQuat(FRotator(-Acorn.Roll, 0.f, 0.f)));
        bool bThere = true;
        for (const int32 I : G.Members)
        {
            FImp& C = Imps[I];
            const float Back = C.Slot < 2 ? 5.6f : 3.4f, Across = C.Slot < 2 ? (C.Slot ? 2.3f : -2.3f) : (C.Slot == 2 ? -5.f : 5.2f);
            const FVector2D Spot = Ap - Up * Back * Scale + Side * Across * Scale;
            if (C.Mode != Busy && C.Mode != Watch) continue;
            if (Acorn.Phase == 0) { C.Goal = Spot; }
            if (Acorn.Phase == 1 && C.Fall < .01f && Acorn.T < .3f) C.Fall = .02f;   // (it gets away: they go down)
            if (Acorn.Phase == 4) { C.Goal = Spot; bThere &= FVector2D::Distance(FVector2D(C.Pos), Spot) < 2.5f; }
        }
        if (Acorn.Phase == 4 && bThere && bGo) { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ACORN again t=%.1f u=%.2f"), Clock, Acorn.U); Acorn.Phase = 0; Acorn.T = 0.f; }
    }
}

void AFeyChwingas::TickImp(FImp& C, float Dt, const FVector& Him, bool bHim)
{
    C.T += Dt; C.ModeT += Dt;
    const float D = FVector::Dist2D(C.Pos, Him);
    float Moved = 0.f;
    auto MoveTo = [&](const FVector2D& Goal, float Speed)
    {
        const FVector2D P(C.Pos), To = Goal - P; const float L = To.Size();
        if (L < .4f) return true;
        const float Step = FMath::Min(L, Speed * Dt); const FVector2D Np = P + To / L * Step; Moved += Step;
        C.Pos = FVector(Np, Ground(Np));
        C.Yaw = FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)) - FMath::FindDeltaAngleDegrees(FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)), C.Yaw) * FMath::Exp(-10.f * Dt);
        return L - Step < .4f;
    };
    // ---- shyness (for those not in a group: the groups decide theirs in TickGroup)
    if (C.Group < 0)
    {
        if ((C.Mode == Busy || C.Mode == Watch) && D < FleeR) { C.Mode = Flee; C.ModeT = 0.f; }
        else if (C.Mode == Busy && D < WatchR && C.Role != Peek) { C.Mode = Watch; C.ModeT = 0.f; ++Watches; }
        else if (C.Mode == Watch && D > WatchR + 30.f) { C.Mode = Busy; C.ModeT = 0.f; }
    }
    switch (C.Mode)
    {
    case Flee:   // to its shelter, and into it
        C.Fall = Approach(C.Fall, 0.f, 8.f, Dt); C.Bend = Approach(C.Bend, -15.f, 10.f, Dt);
        if (MoveTo(FVector2D(C.Shelter), 75.f) || C.ModeT > 4.f)
        {
            C.Show = Approach(C.Show, 0.f, 14.f, Dt);
            if (C.Show < .03f) { C.Show = 0.f; C.Mode = Hidden; C.ModeT = 0.f; ++Shelters; Play(C.Shelter, .16f, 1.8f); }
        }
        break;
    case Hidden:   // inside it until he has been 4 m off a few seconds
        if (FVector::Dist2D(C.Shelter, Him) < ComeBackR) C.ModeT = 0.f;
        if (C.ModeT > 3.f + FMath::Frac(C.Seed) * 2.f) { C.Mode = Emerge; C.ModeT = 0.f; C.Pos = C.Shelter; ++Emerges; Play(C.Shelter, .12f, 2.1f); }
        break;
    case Emerge:   // out, and back to what it was doing
    {
        C.Show = Approach(C.Show, 1.f, 6.f, Dt);
        FVector2D Back = FVector2D(C.Home);
        if (C.Group >= 0) Back = C.Goal;
        if (C.Show > .97f) { C.Show = 1.f; if (MoveTo(Back, 40.f)) { C.Mode = Busy; C.ModeT = 0.f; C.Fall = 0.f; } }
        if (C.Show > .97f && FVector::Dist2D(C.Pos, Him) < FleeR) { C.Mode = Flee; C.ModeT = 0.f; }
        break;
    }
    case Watch:   // stock still, watching him
        C.Bend = Approach(C.Bend, 0.f, 5.f, Dt); C.Fall = Approach(C.Fall, 0.f, 4.f, Dt);
        break;
    default:   // Busy: what each does
        switch (C.Role)
        {
        case Peek:
        {
            const bool bNear = bHim && D < 900.f && D > 250.f;
            C.Wait -= Dt;
            if (C.Wait <= 0.f)
            {
                if (C.Out < .5f && bNear) { C.Out = .51f; C.Wait = FMath::FRandRange(1.6f, 3.2f); ++Peeks; }
                else if (C.Out >= .5f) { C.Out = .49f; C.Wait = FMath::FRandRange(1.4f, 3.f); }
                else C.Wait = .4f;
            }
            if (!bNear && C.Out >= .5f) { C.Out = .49f; C.Wait = 1.f; }
            C.Lean = Approach(C.Lean, C.Out >= .5f ? 1.f : 0.f, 5.f, Dt);
            // out past the cluster's side, across his line of sight to it (on its own side where it can)
            if (C.Lean < .05f && bHim) { const FVector2D To = (FVector2D(Him) - FVector2D(C.Home)).GetSafeNormal(); FVector2D Pp(-To.Y, To.X); if (FVector2D::DotProduct(Pp, C.PeekOut) < 0.f) Pp = -Pp; C.PeekNow = Pp + To * .25f; }
            const FVector2D Spot = FVector2D(C.Home) + C.PeekNow * (C.Lean * 18.f);
            C.Pos = FVector(Spot, Ground(Spot));
            break;
        }
        case Wander:
            C.Wait -= Dt;
            if (C.Wait > 0.f) break;
            if (MoveTo(C.Goal, 22.f)) { C.Wait = FMath::FRandRange(1.5f, 5.f); const float A = FMath::FRandRange(0.f, 2 * PI); C.Goal = FVector2D(C.Home) + FVector2D(FMath::Cos(A), FMath::Sin(A)) * FMath::FRandRange(15.f, 75.f); }
            break;
        case Procession: case Relocation:
            if (C.Fall > 0.f)   // (flat on its face where the acorn got away from them)
            {
                const bool bUp = Acorn.Phase >= 3;
                C.Fall = bUp ? Approach(C.Fall, 0.f, 3.f, Dt) : FMath::Min(1.f, C.Fall + Dt * 3.f);
                if (bUp && C.Fall < .02f) C.Fall = 0.f;
                break;
            }
            MoveTo(C.Goal, C.Role == Relocation && Acorn.Phase == 0 ? 30.f : 26.f);
            if (C.Role == Relocation && Acorn.Phase == 0) C.Yaw = YawTo(Acorn.Top - Acorn.Bottom);
            else if (C.Role == Procession) { const FGroup& G = Groups[C.Group]; C.Yaw = Approach(C.Yaw, C.Yaw + FMath::FindDeltaAngleDegrees(C.Yaw, YawTo((G.B - G.A) * G.Dir)), 4.f, Dt); }
            break;
        default: break;
        }
        break;
    }
    // ---- the gait from how far it went
    C.Speed = Dt > 0.f ? Moved / Dt : 0.f;
    C.Gait += Moved / 6.5f * 2.f * PI;
    if (C.Mode == Hidden) C.Show = 0.f;
}

void AFeyChwingas::Pose(FImp& C, const FVector& Him)
{
    const bool bShow = C.Show > .02f;
    if (bShow != C.bVisible) { C.Root->SetVisibility(bShow, true); C.bVisible = bShow; }
    if (!bShow) return;
    const float T = C.T + C.Seed, Walk = FMath::Clamp(C.Speed / 15.f, 0.f, 1.f), Sw = FMath::Sin(C.Gait);
    float Bend = C.Bend, Sink = 0.f, Roll = 0.f, Hy = 0.f, Hp = 0.f;
    float Arm[2] = {-Sw * 24.f * Walk + 4.f, Sw * 24.f * Walk + 4.f}, Leg[2] = {Sw * 30.f * Walk, -Sw * 30.f * Walk}, Splay = 7.f;
    // looking at him when he is near (always while watching), else about
    const FVector To = Him - C.Pos; const float Dh = To.Size2D();
    const float Look = C.Mode == Watch || C.Mode == Emerge ? 1.f : C.Role == Peek ? C.Lean : Dh < 500.f ? .6f : 0.f;
    const float Yl = FMath::Clamp(FMath::FindDeltaAngleDegrees(C.Yaw, YawTo(FVector2D(To))), -80.f, 80.f), Pl = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(To.Z + 40.f, FMath::Max(Dh, 1.f))), -10.f, 40.f);
    Hy = FMath::Lerp(12.f * FMath::Sin(T * .7f) + 8.f * FMath::Sin(T * 1.9f), Yl, Look); Hp = FMath::Lerp(4.f * FMath::Sin(T * 1.1f), Pl, Look);
    if (C.Mode == Busy || C.Mode == Watch)
        switch (C.Role)
        {
        case Procession:   // arms up, holding the leaf overhead
            Arm[0] = Arm[1] = 172.f + 3.f * FMath::Sin(T * 2.3f); Splay = 30.f; Hp = FMath::Lerp(-6.f, Hp, Look); break;   // (out past the head and hair)
        case Ceremony:     // bowing, again and again, not quite together
        {
            const float Cy = FMath::Fmod(T * .36f + C.Slot * .09f, 1.f), Bw = Cy < .3f ? Ease(Cy / .3f) : Cy < .45f ? 1.f : Cy < .75f ? 1.f - Ease((Cy - .45f) / .3f) : 0.f;
            const bool bStill = C.Mode == Watch || FMath::Fmod(T * .045f + C.Slot * .23f, 1.f) < .12f;   // (now and then one stops and looks about)
            const float Want = bStill ? 0.f : -68.f * Bw;
            if (!bStill && Bw > .98f && C.Wait < .5f) { ++Bows; C.Wait = 1.f; } else if (Bw < .5f) C.Wait = 0.f;   // (one bow counted at its lowest)
            Bend = Want; Arm[0] = Arm[1] = -6.f * Bw; Hp = bStill ? Hp : -15.f * Bw; Hy = bStill ? Hy : 0.f;
            break;
        }
        case Relocation:
            if (Acorn.Phase == 0 && C.Mode == Busy) { Bend = -32.f; Arm[0] = Arm[1] = 78.f + 6.f * Sw; Hp = 10.f; Hy = 0.f; Leg[0] = FMath::Max(Leg[0], -10.f) - 18.f; Leg[1] = FMath::Max(Leg[1], -10.f) - 18.f; }
            break;
        case Peek:   // crouched behind the cap; leaning out along the path to look
            Sink = 2.2f * (1.f - C.Lean); Bend = -18.f * (1.f - C.Lean); Leg[0] = Leg[1] = 28.f * (1.f - C.Lean);
            Roll = 22.f * C.Lean * FMath::Sign(FVector2D::DotProduct(C.PeekNow, FVector2D(-FMath::Sin(FMath::DegreesToRadians(C.Yaw)), FMath::Cos(FMath::DegreesToRadians(C.Yaw)))));
            break;
        case Sit:   // at the water's edge, one kicking its feet in it
            Sink = 4.3f; Leg[0] = Leg[1] = C.Slot ? 62.f + 10.f * FMath::Sin(T * 2.6f) : 84.f; if (C.Slot) Leg[1] = 62.f + 10.f * FMath::Sin(T * 2.6f + 2.f);
            Arm[0] = Arm[1] = -22.f; Bend = 6.f; Hp = FMath::Lerp(-14.f, Hp, Look);
            break;
        case Bulb:   // holding up its bulb
            Arm[1] = 38.f; break;
        default: break;
        }
    if (C.Mode == Flee) { Arm[0] = -Sw * 40.f - 20.f; Arm[1] = Sw * 40.f - 20.f; }
    const float Bob = FMath::Abs(Sw) * .4f * Walk;
    C.Root->SetRelativeLocationAndRotation(C.Pos + FVector(0, 0, Bob + (C.Fall > 0.f ? 1.3f * C.Fall : 0.f)), FRotator(-80.f * Ease(C.Fall), C.Yaw, Roll));
    C.Root->SetRelativeScale3D(FVector(FMath::Max(C.Show, .01f) * Scale));
    C.Hips->SetRelativeLocationAndRotation(FVector(0, 0, HipZ - Sink), FRotator(Bend, 0.f, 0.f));
    C.Head->SetRelativeRotation(FRotator(Hp - Bend * .3f, Hy, 3.f * FMath::Sin(T * .9f)));
    for (int32 K = 0; K < 2; ++K)
    {
        const float Sd = K ? 1.f : -1.f;
        const float Pa = FMath::DegreesToRadians(Arm[K]), Sa = FMath::DegreesToRadians(Splay);   // (forward by Arm, out to its side by Splay)
        const FVector Dir(FMath::Sin(Pa) * FMath::Cos(Sa), Sd * FMath::Sin(Sa), -FMath::Cos(Pa) * FMath::Cos(Sa));
        C.Arm[K]->SetRelativeRotation(FQuat::FindBetweenNormals(FVector(0, 0, -1), Dir));
        C.Leg[K]->SetRelativeLocationAndRotation(FVector(0, .72f * Sd, HipZ - Sink), FRotator(Leg[K], 0.f, 0.f));
    }
}
