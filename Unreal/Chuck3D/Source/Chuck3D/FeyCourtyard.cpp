#include "FeyCourtyard.h"
#include "FeyMesh.h"

// The maze's heart as a ruined fey courtyard (Claude, 2026-11-30). See FeyCourtyard.h.

namespace
{
    FVector2D Dir2(float A) { return FVector2D(FMath::Cos(A), FMath::Sin(A)); }
    FVector Up3(const FVector2D& P, float Z) { return FVector(P.X, P.Y, Z); }

    // Another surface's triangles into this one, moved (uniform scale only).
    void AppendXf(FMapSurf& D, const FMapSurf& Sr, const FTransform& X)
    {
        const int32 B = D.V.Num();
        for (int32 I = 0; I < Sr.V.Num(); ++I)
        {
            D.V.Add(X.TransformPosition(Sr.V[I])); D.N.Add(X.TransformVectorNoScale(Sr.N[I])); D.UV.Add(Sr.UV[I]); D.C.Add(Sr.C[I]);
            FProcMeshTangent Tg = Sr.Tan[I]; Tg.TangentX = X.TransformVectorNoScale(Tg.TangentX); D.Tan.Add(Tg);
        }
        for (const int32 T : Sr.T) D.T.Add(B + T);
    }

    // A box turned any way.
    void OBox(FMapSurf& Sf, const FVector& Ce, const FVector& H, const FQuat& Q, const FColor& Col)
    {
        auto P = [&](float X, float Y, float Z) { return Ce + Q.RotateVector(FVector(X * H.X, Y * H.Y, Z * H.Z)); };
        const FVector Xa = Q.GetAxisX(), Ya = Q.GetAxisY(), Za = Q.GetAxisZ();
        Sf.Face(P(-1, -1, 1), P(-1, 1, 1), P(1, 1, 1), P(1, -1, 1), Za, Col);
        Sf.Face(P(-1, -1, -1), P(1, -1, -1), P(1, 1, -1), P(-1, 1, -1), -Za, Col);
        Sf.Face(P(1, -1, -1), P(1, -1, 1), P(1, 1, 1), P(1, 1, -1), Xa, Col);
        Sf.Face(P(-1, -1, -1), P(-1, 1, -1), P(-1, 1, 1), P(-1, -1, 1), -Xa, Col);
        Sf.Face(P(-1, 1, -1), P(1, 1, -1), P(1, 1, 1), P(-1, 1, 1), Ya, Col);
        Sf.Face(P(-1, -1, -1), P(-1, -1, 1), P(1, -1, 1), P(1, -1, -1), -Ya, Col);
    }

    // A drum of stone from A to B (radius R0 to R1), fluted (Flutes concave channels) or plain, its far end broken off
    // (Jag cm of ragged fracture) or capped; its near end capped if bCapA.
    void Drum(FMapSurf& Sf, const FVector& A, const FVector& B, float R0, float R1, int32 Flutes, float Jag, bool bCapA, const FColor& Col, float Seed)
    {
        const FVector Ax = (B - A).GetSafeNormal(); const float Len = FVector::Dist(A, B);
        const FVector U = FVector::CrossProduct(Ax, FMath::Abs(Ax.Z) < .9f ? FVector::UpVector : FVector::ForwardVector).GetSafeNormal(), Vv = FVector::CrossProduct(Ax, U);
        const int32 Ns = Flutes > 0 ? Flutes * 4 : 20; constexpr int32 Rings = 4;
        auto Frac = [&](float Ang) { return Jag > 0.f ? Jag * (.55f + .45f * FMath::Sin(Ang * 3.f + Seed) * FMath::Cos(Ang * 5.f - Seed * 2.f)) : 0.f; };
        TArray<int32> Ix; Ix.Reserve((Rings + 1) * (Ns + 1));
        TArray<FVector> TopRing;
        for (int32 K = 0; K <= Rings; ++K)
        {
            const float T = float(K) / Rings, R = FMath::Lerp(R0, R1, T);
            for (int32 J = 0; J <= Ns; ++J)
            {
                const float Ang = 2.f * PI * J / Ns, Cf = FMath::Max(0.f, FMath::Cos(Flutes * Ang));
                const float Rr = Flutes > 0 ? R * (1.f - .06f * Cf * Cf) : R, Dr = Flutes > 0 ? .12f * R * Flutes * Cf * FMath::Sin(Flutes * Ang) : 0.f;
                const FVector Rad = U * FMath::Cos(Ang) + Vv * FMath::Sin(Ang), Tg = -U * FMath::Sin(Ang) + Vv * FMath::Cos(Ang);
                const float Along = Len * T - (K == Rings ? Frac(Ang) : 0.f);
                const FVector P = A + Ax * Along + Rad * Rr;
                Ix.Add(Sf.Vert(P, (Rad * Rr - Tg * Dr).GetSafeNormal(), FVector2D(Ang * R0 / 100.f, Along / 100.f), Col));
                if (K == Rings) TopRing.Add(P);
            }
        }
        for (int32 K = 0; K < Rings; ++K)
            for (int32 J = 0; J < Ns; ++J)
            {
                const int32 I0 = K * (Ns + 1) + J, I1 = I0 + Ns + 1; const float Am = 2.f * PI * (J + .5f) / Ns;
                const FVector Nm = U * FMath::Cos(Am) + Vv * FMath::Sin(Am);
                Sf.TriFacing(Ix[I0], Ix[I0 + 1], Ix[I1 + 1], Nm); Sf.TriFacing(Ix[I0], Ix[I1 + 1], Ix[I1], Nm);
            }
        // The far end: flat, or a fracture dipping to its middle.
        {
            const FVector Ce = B - Ax * (Jag > 0.f ? Jag * .9f : 0.f);
            const int32 C0 = Sf.Vert(Ce, Ax, FVector2D(0, 0), Col);
            TArray<int32> Rim; for (int32 J = 0; J <= Ns; ++J) Rim.Add(Sf.Vert(TopRing[J], Ax, FVector2D(FVector::DotProduct(TopRing[J] - Ce, U), FVector::DotProduct(TopRing[J] - Ce, Vv)) / 100.f, Col));
            for (int32 J = 0; J < Ns; ++J) Sf.TriFacing(C0, Rim[J], Rim[J + 1], Ax);
        }
        if (bCapA)
        {
            const int32 C0 = Sf.Vert(A, -Ax, FVector2D(0, 0), Col);
            TArray<int32> Rim; for (int32 J = 0; J <= Ns; ++J) { const float Ang = 2.f * PI * J / Ns; Rim.Add(Sf.Vert(A + (U * FMath::Cos(Ang) + Vv * FMath::Sin(Ang)) * R0, -Ax, FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * R0 / 100.f, Col)); }
            for (int32 J = 0; J < Ns; ++J) Sf.TriFacing(C0, Rim[J], Rim[J + 1], -Ax);
        }
    }

}

void FeyCourtyard::Way(const FVector2D& Hub, float InA, float StairA, TArray<FVector2D>& Out)
{
    auto At = [&](float R, float A) { return Hub + Dir2(A) * R; };
    Out.Reset();
    Out.Add(At(1750.f, InA)); Out.Add(At(700.f, InA));
    const float Ae = StairA - .8f, Dl = FMath::FindDeltaAngleRadians(InA, Ae);
    const int32 N = FMath::Max(1, FMath::CeilToInt(FMath::Abs(Dl) * 700.f / 140.f));
    for (int32 I = 1; I <= N; ++I) Out.Add(At(700.f, InA + Dl * I / N));
    Out.Add(At(900.f, StairA - .66f));
    for (int32 I = 0; I <= 5; ++I) Out.Add(At(1100.f, StairA - .55f + .55f * I / 5.f));
}

FString FeyCourtyard::Build(const FSink& S, const FVector2D& Hub, float InA, float StairA)
{
    FRandomStream Rn(7310);
    FMapSurf& Marble = *S.Marble; FMapSurf& Stone = *S.Stone; FMapSurf& Runes = *S.Runes;
    FMapSurf& Water = *S.Water; FMapSurf& Jet = *S.Jet; FMapSurf& Ivy = *S.Ivy; FMapSurf& Stems = *S.Stems;
    auto Land = [&](const FVector2D& P) { return S.Land(P.X, P.Y); };
    // M_FeyCourt's vertex colour: R a shade, G 0 marble to 1 limestone, B runes, A moss.
    auto Shade = [&]() { return FColor(uint8(Rn.FRandRange(50.f, 205.f)), 255, 0, uint8(Rn.FRandRange(140.f, 235.f))); };   // limestone
    auto Mc = [&](float Moss) { return FColor(uint8(Rn.FRandRange(60.f, 200.f)), 0, 0, uint8(FMath::Clamp(Moss, 0.f, 1.f) * 255.f)); };   // marble
    const FColor White(140, 0, 0, 160), JetCol = FColor::White, RuneCol(90, 0, 255, 140);
    const FColor IvyCol = FLinearColor(.2f, .4f, .12f, 0.f).ToFColor(false), IvyDark = FLinearColor(.1f, .24f, .07f, 0.f).ToFColor(false), StemCol = FLinearColor(.22f, 1.f, 0.f, 1.f).ToFColor(false);
    TArray<FVector2D> WayPts; Way(Hub, InA, StairA, WayPts);
    auto WayDist = [&](const FVector2D& P) { float Best = 1e9f; for (int32 I = 0; I + 1 < WayPts.Num(); ++I) Best = FMath::Min(Best, FMath::Sqrt(FMath::PointDistToSegmentSquared(FVector(P, 0.f), FVector(WayPts[I], 0.f), FVector(WayPts[I + 1], 0.f)))); return Best; };
    auto Kit = [&](int32 K, const FVector2D& P, float Yaw, float Sc, float Sink) { S.Kit(K, FTransform(FRotator(0, Yaw, 0), Up3(P, Land(P) - Sink), FVector(Sc))); };
    int32 NCols = 0, NWhole = 0, NArches = 0, NLintels = 0, NBal = 0, NDrums = 0, NSlabs = 0, NPlants = 0;

    // ------------------------------ ivy (as the maze's parkour builds it)
    auto LeafCard = [&](const FVector& P0, const FVector& Dr, const FVector& Hint, float Len, float Wd, const FColor& Col)
    {
        FVector Sd = FVector::CrossProduct(Hint, Dr).GetSafeNormal(); if (Sd.IsNearlyZero()) Sd = FVector::CrossProduct(FVector::UpVector, Dr).GetSafeNormal();
        const FVector Nn = FVector::CrossProduct(Sd, Dr).GetSafeNormal();
        for (const float F : {1.f, -1.f})
        {
            const int32 B = Ivy.V.Num();
            for (int32 U = 0; U <= 2; ++U) for (int32 J = 0; J <= 2; ++J)
            { const float Uf = U / 2.f, W = Wd * FMath::Sin(PI * FMath::Max(Uf, .1f)) * (J - 1.f); Ivy.Vert(P0 + Dr * (Uf * Len) + Sd * W + Nn * (F * .15f + .8f * Uf * Uf), Nn * F, FVector2D(Uf, J * .5f), Col); }
            for (int32 U = 0; U < 2; ++U) for (int32 J = 0; J < 2; ++J) { const int32 Q = B + U * 3 + J; if (F > 0.f) Ivy.Quad(Q, Q + 1, Q + 4, Q + 3); else Ivy.Quad(Q, Q + 3, Q + 4, Q + 1); }
        }
    };
    auto IvyStem = [&](TArrayView<const FVector> Pts, const FVector& Hint, int32 Leaves)
    {
        Stems.Pipe(Pts, .9f, .6f, 4, 2, StemCol, Rn.FRand() * 9.f);
        for (int32 K = 0; K < Leaves; ++K)
        {
            const float U = Rn.FRand() * (Pts.Num() - 1); const int32 I0 = FMath::Min(int32(U), Pts.Num() - 2);
            const FVector P = FMath::Lerp(Pts[I0], Pts[I0 + 1], U - I0);
            const FVector Dr = (Rn.VRand() * .7f + FVector(0, 0, -.6f) + (Pts[I0 + 1] - Pts[I0]).GetSafeNormal() * .3f).GetSafeNormal();
            LeafCard(P + Hint * 2.f, Dr, Hint, Rn.FRandRange(6.f, 10.f), Rn.FRandRange(3.f, 4.5f), Rn.FRand() < .4f ? IvyDark : IvyCol);
        }
    };
    // Ivy hanging from an edge (From to To), strands dropping toward the ground, Out the way the face looks.
    auto IvyCurtain = [&](const FVector& From, const FVector& To, const FVector& Out, float MaxDrop, int32 Strands)
    {
        for (int32 K = 0; K < Strands; ++K)
        {
            const FVector P0 = FMath::Lerp(From, To, Rn.FRand()); const float Drop = Rn.FRandRange(.25f, 1.f) * MaxDrop, Wx = Rn.FRandRange(-12.f, 12.f);
            TArray<FVector> Pts; for (int32 J = 0; J <= 6; ++J) { const float T = J / 6.f; Pts.Add(P0 + Out * (2.f + 3.f * FMath::Sin(T * 3.f)) + (To - From).GetSafeNormal() * Wx * T - FVector(0, 0, Drop * FMath::Pow(T, 1.15f))); }
            IvyStem(Pts, Out, FMath::Max(6, int32(Drop / 5.f)));
        }
    };
    auto IvyClimb = [&](const FVector2D& C, float R, float Z0, float Z1)   // round a column
    {
        TArray<FVector> Pts; const float A0 = Rn.FRandRange(0.f, 2 * PI), Turns = Rn.FRandRange(.3f, .9f);
        for (int32 J = 0; J <= 8; ++J) { const float T = J / 8.f, Ang = A0 + Turns * 2 * PI * T; Pts.Add(Up3(C + Dir2(Ang) * (R + 2.f), FMath::Lerp(Z0, Z1, T))); }
        const FVector2D Mid = Dir2(A0 + Turns * PI); IvyStem(Pts, FVector(Mid, 0.f), int32((Z1 - Z0) / 2.2f));
        for (int32 J = 0; J < 6; ++J)   // and sprays off it
        {
            const float T = Rn.FRandRange(.3f, 1.f), Ang = A0 + Turns * 2 * PI * T; const FVector P = Up3(C + Dir2(Ang) * (R + 3.f), FMath::Lerp(Z0, Z1, T));
            const FVector Ot(Dir2(Ang), 0.f); const FVector Sp[] = {P, P + Ot * 8.f - FVector(0, 0, 14.f), P + Ot * 12.f - FVector(0, 0, 34.f)};
            IvyStem(Sp, Ot, 9);
        }
    };
    // A lantern of amber glass in a gilt frame, hung from Hook on a short chain, lit warm (2026-11-30: the heart lies in the
    // tower cloud's cool shade; these are the courtyard's warmth, kept by whoever keeps the stair).
    int32 NLamps = 0;
    auto Lantern = [&](const FVector& Hook, float Chain)
    {
        const FColor Gilt = FLinearColor(.5f, .34f, .1f, 0.f).ToFColor(false), Amber(255, 168, 70, 140);
        const FVector Ce = Hook - FVector(0, 0, Chain + 13.f);
        const FVector Ch[] = {Hook, Ce + FVector(0, 0, 13.f)}; Stems.Pipe(Ch, 1.2f, 1.2f, 4, 1, StemCol, 0.f);
        const FVector2D Cap[] = {{.5f, 0.f}, {3.f, -1.f}, {9.f, -6.f}, {13.5f, -10.f}, {14.f, -12.f}, {10.5f, -13.f}};
        const FVector2D Pane[] = {{10.5f, -13.f}, {11.5f, -16.f}, {11.5f, -36.f}, {9.5f, -40.f}};
        const FVector2D Foot[] = {{9.5f, -40.f}, {12.f, -41.5f}, {11.f, -44.f}, {5.f, -48.f}, {.5f, -56.f}};
        Ivy.Lathe(Ce, Cap, 8, Gilt); Ivy.Lathe(Ce, Pane, 8, Amber); Ivy.Lathe(Ce, Foot, 8, Gilt);
        for (int32 K = 0; K < 8; ++K) { const float A = 2.f * PI * K / 8.f; Ivy.Box(Ce + FVector(11.8f * FMath::Cos(A), 11.8f * FMath::Sin(A), -26.f), FVector(1.f, 1.f, 12.5f), FMath::RadiansToDegrees(A), Gilt); }
        S.Light(Ce - FVector(0, 0, 26.f), 22.f, FLinearColor(1.f, .6f, .28f, 1000.f)); ++NLamps;
    };
    // (2026-11-30, the user: "more wear and age ... with ivy reclaiming parts") Ivy creeping over the ground and the stones from
    // From, out toward Toward (or any way): stems wandering a little, leaves lying open to the sky.
    int32 NCreep = 0;
    auto IvyCreep = [&](const FVector2D& From, const FVector2D& Toward, float Reach, int32 N)
    {
        for (int32 K = 0; K < N; ++K)
        {
            FVector2D P = From + FVector2D(Rn.FRandRange(-30.f, 30.f), Rn.FRandRange(-30.f, 30.f));
            FVector2D D = Toward.IsNearlyZero() ? Dir2(Rn.FRandRange(0.f, 2 * PI)) : (Toward + Dir2(Rn.FRandRange(0.f, 2 * PI)) * .75f).GetSafeNormal();
            const float L = Reach * Rn.FRandRange(.45f, 1.f); const int32 Np = FMath::Max(3, int32(L / 30.f));
            TArray<FVector> Pts;
            for (int32 J = 0; J <= Np; ++J) { Pts.Add(Up3(P, Land(P) + 2.8f)); D = (D + Dir2(Rn.FRandRange(0.f, 2 * PI)) * .4f).GetSafeNormal(); P += D * (L / Np); }
            Stems.Pipe(Pts, .8f, .45f, 4, 2, StemCol, Rn.FRand() * 9.f);
            const FColor Lit = FLinearColor(.27f, .5f, .14f, 0.f).ToFColor(false), Mid = FLinearColor(.2f, .4f, .1f, 0.f).ToFColor(false);
            for (int32 J = 0, Nl = int32(L / 3.2f); J < Nl; ++J)
            {
                const float U = Rn.FRand() * Np; const int32 I0 = FMath::Min(int32(U), Np - 1); const FVector Q = FMath::Lerp(Pts[I0], Pts[I0 + 1], U - I0);
                const FVector Dr = (FVector(Dir2(Rn.FRandRange(0.f, 2 * PI)), 0.f) + FVector(0, 0, Rn.FRandRange(.1f, .45f))).GetSafeNormal();
                { const float Rc = Rn.FRand(); LeafCard(Q + FVector(0, 0, Rn.FRandRange(.5f, 4.f)), Dr, FVector::UpVector, Rn.FRandRange(9.f, 15.f), Rn.FRandRange(5.f, 8.f), Rc < .35f ? Lit : Rc < .75f ? Mid : IvyCol); }
            }
            ++NCreep;
        }
    };
    auto Plant = [&](int32 K, const FVector2D& P, float S0, float S1) { S.Kit(K, FTransform(FRotator(Rn.FRandRange(-4.f, 4.f), Rn.FRandRange(0.f, 360.f), Rn.FRandRange(-4.f, 4.f)), Up3(P, Land(P) - 2.f), FVector(Rn.FRandRange(S0, S1)))); ++NPlants; };

    // ------------------------------ the fountain
    const FVector F0 = Up3(Hub, Land(Hub));
    const int32 BrokenSide = Rn.RandRange(0, 11);
    {
        constexpr int32 Sides = 12; constexpr float Rw = 300.f, Hw = 52.f, WaterZ = 40.f;
        const float Half = Rw * FMath::Tan(PI / Sides) + 7.f;
        for (int32 K = 0; K < Sides; ++K)
        {
            const float A = 2 * PI * K / Sides, Yaw = FMath::RadiansToDegrees(A); const FVector2D P = Hub + Dir2(A) * Rw;
            const bool bBroken = K == BrokenSide; const float Top = bBroken ? 34.f : Hw;
            Runes.Box(Up3(P, F0.Z + (Top - 12.f) * .5f), FVector(18.f, Half, (Top + 12.f) * .5f), Yaw, FColor(uint8(40 + K * 17), 0, 255, 110));
            if (!bBroken) Marble.Box(Up3(Hub + Dir2(A) * (Rw + 4.f), F0.Z + Hw + 5.f), FVector(28.f, Half + 4.f, 5.f), Yaw, White);
            else
            {
                // the coping's stones fallen outside, a ragged wall top, the water spilling through to a puddle
                for (int32 J = 0; J < 2; ++J)
                {
                    const FVector2D Q = Hub + Dir2(A + Rn.FRandRange(-.12f, .12f)) * Rn.FRandRange(390.f, 470.f);
                    OBox(Marble, Up3(Q, Land(Q) + 6.f), FVector(26.f, 40.f, 5.f), FQuat(FRotator(Rn.FRandRange(-14.f, 14.f), Yaw + Rn.FRandRange(-50.f, 50.f), Rn.FRandRange(-10.f, 10.f))), White);
                    S.Wall(Up3(Q, Land(Q) + 6.f), FVector(26.f, 40.f, 7.f), Yaw);
                }
                for (int32 J = 0; J < 3; ++J) { const FVector2D Q = P + Dir2(A + PI * .5f) * Rn.FRandRange(-60.f, 60.f) + Dir2(A) * 26.f; OBox(Runes, Up3(Q, F0.Z + Rn.FRandRange(32.f, 40.f)), FVector(14.f, 12.f, 6.f), FQuat(FRotator(Rn.FRandRange(-20.f, 20.f), Rn.FRandRange(0.f, 360.f), 0)), FColor(uint8(Rn.RandRange(0, 255)), 0, 255, 120)); }
                for (int32 J = 0; J < 5; ++J)   // the spill: thin trickles over the break
                {
                    const FVector2D Q0 = P + Dir2(A + PI * .5f) * Rn.FRandRange(-55.f, 55.f);
                    const FVector Pts[] = {Up3(Q0 - Dir2(A) * 14.f, F0.Z + 36.f), Up3(Q0 + Dir2(A) * 18.f, F0.Z + 35.f), Up3(Q0 + Dir2(A) * 30.f, F0.Z + 18.f), Up3(Q0 + Dir2(A) * 34.f, F0.Z + 1.f)};
                    Jet.Pipe(Pts, Rn.FRandRange(1.2f, 2.2f), 1.f, 5, 3, JetCol, J * 1.7f);
                }
                // the puddle below the break
                {
                    const FVector2D Pc = Hub + Dir2(A) * 390.f; const int32 N = 20, B0 = Water.V.Num();
                    Water.Vert(Up3(Pc, Land(Pc) + 1.2f), FVector::UpVector, Pc / 200.f, FLinearColor(.8f, .25f, 0, 1).ToFColor(false));
                    for (int32 J = 0; J <= N; ++J) { const float Ang = 2 * PI * J / N; const FVector2D Q = Pc + FVector2D(FMath::Cos(Ang) * 95.f, FMath::Sin(Ang) * 60.f).GetRotated(Yaw) * (1.f + .18f * FMath::Sin(Ang * 3.f)); Water.Vert(Up3(Q, Land(Q) + 1.2f), FVector::UpVector, Q / 200.f, FLinearColor(1.f, 0, 0, 1).ToFColor(false)); }
                    for (int32 J = 0; J < N; ++J) Water.TriFacing(B0, B0 + 1 + J, B0 + 2 + J, FVector::UpVector);
                }
                // ivy over the broken stretch
                IvyCurtain(Up3(P - Dir2(A + PI * .5f) * (Half - 10.f), F0.Z + 34.f), Up3(P + Dir2(A + PI * .5f) * (Half - 10.f), F0.Z + 34.f), FVector(Dir2(A), 0.f) , 40.f, 5);
            }
            S.Wall(Up3(P, F0.Z + Top * .5f), FVector(18.f, Half, Top * .5f), Yaw);
        }
        // the basin's floor (under the water) and its water: foam where the spouts fall
        { const FVector2D Floor[] = {{.5f, 18.f}, {290.f, 18.f}}; Marble.Lathe(F0, Floor, 24, White); }
        S.Wall(F0 + FVector(0, 0, 12.f), FVector(205.f, 205.f, 18.f), 0.f); S.Wall(F0 + FVector(0, 0, 12.f), FVector(205.f, 205.f, 18.f), 45.f);
        auto Pool = [&](float R, float Z, float Foam, float Deep)
        {
            constexpr int32 Na = 48; const int32 Nr = FMath::Max(2, int32(R / 22.f)), B0 = Water.V.Num();
            for (int32 I = 0; I <= Nr; ++I) for (int32 J = 0; J <= Na; ++J)
            {
                const float Rr = R * I / Nr, Ang = 2 * PI * J / Na; const FVector P = F0 + FVector(Rr * FMath::Cos(Ang), Rr * FMath::Sin(Ang), Z);
                const float Churn = .85f * FMath::Clamp(1.f - FMath::Abs(Rr - Foam) / 40.f, 0.f, 1.f);
                Water.Vert(P, FVector::UpVector, FVector2D(P) / 200.f, FLinearColor(Deep, Churn, 0, 1).ToFColor(false));
            }
            for (int32 I = 0; I < Nr; ++I) for (int32 J = 0; J < Na; ++J) { const int32 Q = B0 + I * (Na + 1) + J, Rr = Q + Na + 1; Water.TriFacing(Q, Q + 1, Rr + 1, FVector::UpVector); Water.TriFacing(Q, Rr + 1, Rr, FVector::UpVector); }
        };
        Pool(288.f, WaterZ, 238.f, .45f);
        // the pedestal: a fluted shaft, the wide lower bowl, a stem, the upper bowl, a pine-cone finial
        const FVector2D Shaft[] = {{30.f, 108.f}, {27.f, 98.f}, {25.f, 64.f}, {29.f, 56.f}, {40.f, 48.f}, {50.f, 40.f}, {50.f, 18.f}};
        Marble.Lathe(F0, Shaft, 24, White);
        const FVector2D Low[] = {{.5f, 152.f}, {144.f, 155.f}, {148.f, 160.f}, {157.f, 160.f}, {160.f, 155.f}, {152.f, 147.f}, {122.f, 133.f}, {82.f, 121.f}, {42.f, 112.f}, {30.f, 108.f}};
        Marble.Lathe(F0, Low, 40, White);
        const FVector2D Stem[] = {{14.f, 208.f}, {11.f, 194.f}, {10.f, 178.f}, {15.f, 170.f}, {19.f, 164.f}, {19.f, 154.f}};
        Marble.Lathe(F0, Stem, 18, White);
        const FVector2D Upper[] = {{.5f, 229.f}, {70.f, 232.f}, {74.f, 237.f}, {80.f, 237.f}, {82.f, 233.f}, {73.f, 226.f}, {50.f, 216.f}, {24.f, 208.f}, {14.f, 205.f}};
        Marble.Lathe(F0, Upper, 32, White);
        const FVector2D Cone[] = {{.5f, 304.f}, {6.f, 300.f}, {12.f, 292.f}, {16.f, 280.f}, {15.f, 268.f}, {10.f, 260.f}, {13.f, 256.f}, {13.f, 251.f}, {8.f, 247.f}, {8.f, 230.f}};
        Marble.Lathe(F0, Cone, 16, White);
        // the cone's scales: little rings of stone round it
        for (int32 K = 0; K < 4; ++K) { const float Z = 262.f + K * 9.f, R = 15.f - FMath::Abs(K - 1.5f) * 2.f; const FVector2D Sc[] = {{R - 2.f, Z + 4.f}, {R + 1.5f, Z}, {R - 1.f, Z - 3.f}}; Marble.Lathe(F0, Sc, 16, White); }
        Pool(76.f, 234.f, 0.f, .65f);
        Pool(150.f, 157.f, 96.f, .55f);
        // the upper bowl's overflow: thin streams off its lip into the lower bowl
        for (int32 K = 0; K < 12; ++K)
        {
            const float A = 2 * PI * K / 12 + .13f; const FVector2D D2 = Dir2(A);
            TArray<FVector> Pts; for (int32 J = 0; J <= 6; ++J) { const float T = J / 6.f; Pts.Add(Up3(Hub + D2 * (81.f + 15.f * FMath::Sqrt(T)), F0.Z + 236.f - 78.f * T * T)); }
            Jet.Pipe(Pts, 1.3f, .9f, 5, 2, JetCol, K * .7f);
        }
        // eight spouts from the lower bowl's lip, arcing into the basin
        for (int32 K = 0; K < 8; ++K)
        {
            const float A = 2 * PI * (K + .5f) / 8; const FVector2D D2 = Dir2(A);
            Marble.Box(Up3(Hub + D2 * 160.f, F0.Z + 152.f), FVector(9.f, 7.f, 6.f), FMath::RadiansToDegrees(A), White);   // the spout's lip
            TArray<FVector> Pts; for (int32 J = 0; J <= 10; ++J) { const float T = J / 10.f; Pts.Add(Up3(Hub + D2 * (166.f + 72.f * T), F0.Z + 152.f + 26.f * T - 132.f * T * T)); }
            Jet.Pipe(Pts, 2.4f, 1.8f, 6, 2, JetCol, K * 1.3f);
        }
        S.Wall(F0 + FVector(0, 0, 160.f), FVector(32.f, 32.f, 145.f), 0.f);
        S.Wall(F0 + FVector(0, 0, 152.f), FVector(108.f, 108.f, 7.f), 0.f); S.Wall(F0 + FVector(0, 0, 152.f), FVector(108.f, 108.f, 7.f), 45.f);
        S.Light(F0 + FVector(0, 0, 95.f), 16.f, FLinearColor(.25f, .62f, 1.f, 1000.f));
        // petals on the water's edge and round the basin, moss in its angles
        for (int32 K = 0; K < 10; ++K) { const FVector2D Q = Hub + Dir2(Rn.FRandRange(0.f, 2 * PI)) * Rn.FRandRange(345.f, 420.f); if (S.Clear(Q, 20.f, 10.f, true)) Plant(KitPetals, Q, .8f, 1.3f); }
        for (int32 K = 0; K < 5; ++K) { const FVector2D Q = Hub + Dir2(2 * PI * (BrokenSide + Rn.FRandRange(-1.5f, 1.5f)) / 12.f) * Rn.FRandRange(335.f, 360.f); Plant(KitMoss, Q, .5f, .9f); }
        // flowers in the angles of the basin, foxgloves and celandine, a few blue caps where the spill keeps it damp
        for (int32 K = 0; K < 12; ++K)
        {
            const float A = 2 * PI * (K + .5f) / 12.f + Rn.FRandRange(-.06f, .06f); const FVector2D Q = Hub + Dir2(A) * Rn.FRandRange(338.f, 352.f);
            if (Rn.FRand() < .55f) Plant(K % 3 == 0 ? KitFox : KitCel, Q, .6f, 1.f);
        }
        for (int32 K = 0; K < 4; ++K) Plant(KitBlue, Hub + Dir2(2 * PI * BrokenSide / 12.f + Rn.FRandRange(-.25f, .25f)) * Rn.FRandRange(450.f, 520.f), .5f, .8f);
    }

    // ------------------------------ the floor: broken stones sinking into the earth (2026-11-30, the user: "a little too
    // fresh and artificial ... more ruined stone floor"). Each stone's corners may be chipped, it may be cracked into two or
    // three pieces, and each piece leans and sits at its own height, some sunk into the soil; their tops are bevelled; grass
    // and moss fill the seams. The rosette round the basin: a ring of pale marble, then a ring of pale and dark by turns;
    // flagstones beyond, fewer the farther out; the way in keeps more of its marble.
    auto Piece = [&](FMapSurf& Sf, const TArray<FVector2D>& Pts, float Lift, const FVector2D& LeanDir, float Lean, const FColor& Col)
    {
        const int32 N = Pts.Num(); FVector2D C(0, 0); for (const FVector2D& P : Pts) C += P; C /= N;
        const float Zc = Land(C) + Lift;
        auto Z = [&](const FVector2D& P) { return Zc + FVector2D::DotProduct(P - C, LeanDir) * Lean / 100.f; };
        TArray<FVector2D> In; for (const FVector2D& P : Pts) In.Add(P + (C - P).GetSafeNormal() * FMath::Min(3.f, (C - P).Size() * .3f));
        const int32 C0 = Sf.Vert(Up3(C, Z(C)), FVector::UpVector, C / 100.f, Col);
        TArray<int32> Ri; for (const FVector2D& P : In) Ri.Add(Sf.Vert(Up3(P, Z(P)), FVector::UpVector, P / 100.f, Col));
        for (int32 K = 0; K < N; ++K) Sf.TriFacing(C0, Ri[K], Ri[(K + 1) % N], FVector::UpVector);
        constexpr float Th = 12.f, Bev = 1.8f;
        for (int32 K = 0; K < N; ++K)
        {
            const FVector2D& A = Pts[K]; const FVector2D& B = Pts[(K + 1) % N]; FVector2D Out(B.Y - A.Y, A.X - B.X); Out.Normalize(); if (FVector2D::DotProduct(Out, A - C) < 0.f) Out = -Out;
            const FVector O3(Out, 0.f);
            const FVector Ai = Up3(In[K], Z(In[K])), Bi = Up3(In[(K + 1) % N], Z(In[(K + 1) % N])), Ao = Up3(A, Z(A) - Bev), Bo = Up3(B, Z(B) - Bev);
            Sf.Face(Ai, Bi, Bo, Ao, (O3 + FVector::UpVector).GetSafeNormal(), Col, 100.f);
            Sf.Face(Ao, Bo, Bo - FVector(0, 0, Th), Ao - FVector(0, 0, Th), O3, Col, 100.f);
        }
    };
    auto Seam = [&](const FVector2D& A, const FVector2D& B, float Moss)
    {
        if (Rn.FRand() < .55f) Plant(KitGrass, FMath::Lerp(A, B, Rn.FRandRange(.2f, .8f)), .45f, .85f);
        if (Rn.FRand() < Moss) Plant(KitMoss, FMath::Lerp(A, B, Rn.FRandRange(.2f, .8f)), .35f, .6f);
    };
    auto Break = [&](FMapSurf& Sf, TArray<FVector2D> Q, const FColor& Col, float Chip, float Split, float Sink)
    {
        // chipped corners
        for (int32 K = Q.Num() - 1; K >= 0; --K)
            if (Rn.FRand() < Chip)
            {
                const int32 N = Q.Num(); const FVector2D P = Q[K], Pp = Q[(K + N - 1) % N], Pn = Q[(K + 1) % N];
                Q[K] = P + (Pp - P) * Rn.FRandRange(.1f, .32f); Q.Insert(P + (Pn - P) * Rn.FRandRange(.1f, .32f), K + 1);
            }
        // cracked across, perhaps twice
        TArray<TArray<FVector2D>> Parts; Parts.Add(Q);
        for (int32 Pass = 0; Pass < 2; ++Pass)
        {
            if (Rn.FRand() > (Pass == 0 ? Split : Split * .4f)) break;
            const int32 Pi = Rn.RandRange(0, Parts.Num() - 1); const TArray<FVector2D> P = Parts[Pi]; const int32 N = P.Num(); if (N < 3) break;
            const int32 I = Rn.RandRange(0, N - 1), J = (I + Rn.RandRange(1, N - 1)) % N; if (I == J) break;
            const FVector2D A = FMath::Lerp(P[I], P[(I + 1) % N], Rn.FRandRange(.3f, .7f)), B = FMath::Lerp(P[J], P[(J + 1) % N], Rn.FRandRange(.3f, .7f));
            TArray<FVector2D> P1, P2; P1.Add(A); for (int32 K = (I + 1) % N; ; K = (K + 1) % N) { P1.Add(P[K]); if (K == J) break; } P1.Add(B);
            P2.Add(B); for (int32 K = (J + 1) % N; ; K = (K + 1) % N) { P2.Add(P[K]); if (K == I) break; } P2.Add(A);
            Parts.RemoveAt(Pi); Parts.Add(P1); Parts.Add(P2);
            Seam(A, B, .3f);
        }
        for (TArray<FVector2D>& P : Parts)
        {
            FVector2D C(0, 0); for (const FVector2D& V : P) C += V; C /= P.Num();
            const float Gap = Rn.FRandRange(.8f, 2.6f); for (FVector2D& V : P) V += (C - V).GetSafeNormal() * Gap;
            const float Lift = FMath::Lerp(Rn.FRandRange(.6f, 2.2f), Rn.FRandRange(-3.5f, .4f), Sink);   // (some sunk into the soil)
            Piece(Sf, P, Lift, Dir2(Rn.FRandRange(0.f, 2 * PI)), Rn.FRandRange(0.f, 3.5f), Col); ++NSlabs;
        }
        if (Rn.FRand() < .5f) { const int32 K = Rn.RandRange(0, Q.Num() - 1); Seam(Q[K], Q[(K + 1) % Q.Num()], .25f); }
    };
    auto Quad = [&](float R0, float R1, float A0, float A1)
    {
        TArray<FVector2D> Q; Q.Add(Hub + Dir2(A0) * R0); Q.Add(Hub + Dir2(A0) * R1);
        if ((A1 - A0) * R1 > 160.f) Q.Add(Hub + Dir2((A0 + A1) * .5f) * R1);   // (a wide one keeps its curve)
        Q.Add(Hub + Dir2(A1) * R1); Q.Add(Hub + Dir2(A1) * R0); return Q;
    };
    auto Gone = [&](const FVector2D& Mid)   // a stone gone: earth, and what grows in it
    {
        const float R = Rn.FRand();
        if (R < .45f) Plant(KitGrass, Mid, .6f, 1.1f); else if (R < .6f) Plant(KitCel, Mid, .6f, 1.f); else if (R < .7f) Plant(KitMoss, Mid, .5f, .9f);
    };
    {
        const float Rings[] = {345.f, 400.f, 520.f, 640.f, 705.f, RoseR};
        for (int32 Ri = 0; Ri + 1 < UE_ARRAY_COUNT(Rings); ++Ri)
        {
            const bool bCurb = Ri == 0 || Ri == UE_ARRAY_COUNT(Rings) - 2; const int32 N = bCurb ? 32 : 24;
            for (int32 J = 0; J < N; ++J)
            {
                const float A0 = 2 * PI * J / N, A1 = 2 * PI * (J + 1) / N;
                const FVector2D Mid = Hub + Dir2((A0 + A1) * .5f) * ((Rings[Ri] + Rings[Ri + 1]) * .5f);
                const float Side = FMath::Max(0.f, FMath::Cos((A0 + A1) * .5f - InA - PI * .6f));   // (worse on the far side from the arch)
                const float Keep = (bCurb ? .72f : (Ri == 1 ? .78f : .62f)) - .25f * Side;
                if (Rn.FRand() > Keep) { Gone(Mid); continue; }
                const bool bDark = Ri == 2 && J % 2 == 1;   // (the middle ring pale and dark by turns)
                const FColor Col = bCurb ? Shade() : bDark ? FColor(uint8(Rn.FRandRange(10.f, 50.f)), 255, 0, uint8(Rn.FRandRange(130.f, 220.f))) : Mc(Rn.FRandRange(.4f, .8f));
                Break(bCurb || bDark ? Stone : Marble, Quad(Rings[Ri], Rings[Ri + 1], A0, A1), Col, .45f, bCurb ? .25f : .4f, .35f + .4f * Side);
            }
        }
    }
    {
        for (float R = RoseR + 4.f; R < 1700.f; R += 80.f)
        {
            float A = Rn.FRandRange(0.f, 1.f);
            const float End = A + 2 * PI;
            while (A < End - .02f)
            {
                const float Len = Rn.FRandRange(80.f, 135.f), Da = FMath::Min(Len / (R + 40.f), End - A);
                const FVector2D Mid = Hub + Dir2(A + Da * .5f) * (R + 39.f);
                const float Out = FMath::Clamp((R - RoseR) / 900.f, 0.f, 1.f); const bool bWay = WayDist(Mid) < 150.f;
                const float Keep = bWay ? .78f : FMath::Lerp(.5f, .12f, Out);
                if (Rn.FRand() < Keep) Break(bWay ? Marble : Stone, Quad(R, R + 78.f, A, A + Da), bWay ? Mc(Rn.FRandRange(.45f, .85f)) : Shade(), .5f, .45f, .4f + .45f * Out);
                else if (Rn.FRand() < .3f) Gone(Mid);
                A += Da;
            }
        }
    }

    // ------------------------------ the colonnade against the hedge
    struct FCol { FVector2D P; float A = 0, H = 0; int32 State = -1; };   // State: -1 none, 0 stump, 1 broken, 2 whole, 3 an arch's place
    constexpr int32 Slots = 22; constexpr float ShaftTop = 400.f, ColTop = ShaftTop + 40.f; TArray<FCol> Cols; Cols.SetNum(Slots);
    // the archways: one whole opposite the arch in, one broken a quarter round (wherever the stair leaves room)
    for (const int32 Want : {Slots / 2, Slots / 4, 3 * Slots / 4, Slots / 2 + 2, Slots / 2 - 2})
    {
        if (NArches >= 2) break;
        const float A = InA + 2 * PI * Want / Slots; const FVector2D P = Hub + Dir2(A) * ColonnadeR;
        if (Cols[Want].State == 3 || (Want > 0 && Cols[Want - 1].State == 3) || (Want + 1 < Slots && Cols[Want + 1].State == 3)) continue;
        const FVector2D Tn = Dir2(A + PI * .5f);
        if (!S.Clear(P, 70.f, 480.f, false) || !S.Clear(P + Tn * 212.f, 70.f, 480.f, false) || !S.Clear(P - Tn * 212.f, 70.f, 480.f, false)) continue;
        Kit(NArches == 0 ? KitArch0 : KitArch1, P, FMath::RadiansToDegrees(A) + 90.f, 1.f, 18.f);
        if (NArches == 0) Lantern(Up3(P, Land(P) - 18.f + 412.f), 55.f);   // (under the whole one's crown; the broken one has none)
        Cols[Want].State = 3; Cols[Want].P = P; Cols[Want].A = A; ++NArches;
        for (const float Sd : {-1.f, 1.f}) { const FVector2D Q = P + Dir2(A + PI * .5f) * Sd * Rn.FRandRange(150.f, 260.f) - Dir2(A) * Rn.FRandRange(60.f, 140.f); if (S.Clear(Q, 30.f, 50.f, false)) Plant(Rn.FRand() < .5f ? KitFern : KitFox, Q, .8f, 1.2f); }
    }
    for (int32 I = 1; I < Slots; ++I)   // (slot 0 is the arch in, between the satyrs)
    {
        FCol& C = Cols[I]; if (C.State == 3) continue;
        C.A = InA + 2 * PI * I / Slots; C.P = Hub + Dir2(C.A) * ColonnadeR;
        float Hmax = 0.f; for (float H = ColTop; H >= 60.f; H -= 40.f) if (S.Clear(C.P, 42.f, H + 20.f, false)) { Hmax = H; break; }
        if (Hmax <= 0.f) continue;
        const float R = Rn.FRand();
        if (Hmax >= ColTop && R < .5f) { C.State = 2; C.H = ColTop; }
        else if (R < .84f && Hmax >= 160.f) { C.State = 1; C.H = Rn.FRandRange(140.f, FMath::Min(Hmax, 360.f)); }
        else { C.State = 0; C.H = Rn.FRandRange(60.f, FMath::Min(Hmax, 115.f)); }
    }
    for (int32 I = 0; I < Slots; ++I)
    {
        const FCol& C = Cols[I]; if (C.State < 0 || C.State == 3) continue;
        const float Z = Land(C.P), Yaw = FMath::RadiansToDegrees(C.A); ++NCols; const FColor Cm = Mc(Rn.FRandRange(.55f, .95f));
        Stone.Box(Up3(C.P, Z + 8.f), FVector(48.f, 48.f, 16.f), Yaw, Shade());   // the plinth
        const FVector2D Base[] = {{30.f, 44.f}, {34.f, 41.f}, {38.f, 35.f}, {35.f, 31.f}, {40.f, 27.f}, {41.f, 24.f}};
        Marble.Lathe(Up3(C.P, Z), Base, 32, Cm);
        const float Top = C.State == 2 ? ShaftTop : C.H;
        Drum(Marble, Up3(C.P, Z + 43.f), Up3(C.P, Z + Top), 31.f, FMath::Lerp(31.f, 27.5f, (Top - 43.f) / (ShaftTop - 43.f)), 16, C.State == 2 ? 0.f : (C.State == 1 ? 26.f : 14.f), false, Cm, float(I) * 2.3f);
        if (C.State == 2)
        {
            const FVector2D Cap[] = {{38.f, ShaftTop + 28.f}, {38.f, ShaftTop + 24.f}, {34.f, ShaftTop + 16.f}, {29.f, ShaftTop + 6.f}, {27.5f, ShaftTop}};
            Marble.Lathe(Up3(C.P, Z), Cap, 32, Cm);
            Marble.Box(Up3(C.P, Z + ShaftTop + 34.f), FVector(44.f, 44.f, 6.f), Yaw, Cm);
            for (const float Sd : {-1.f, 1.f})   // the volutes, either face
                Drum(Marble, Up3(C.P + Dir2(C.A) * (Sd * 34.f) + Dir2(C.A + PI * .5f) * -40.f, Z + ShaftTop + 16.f), Up3(C.P + Dir2(C.A) * (Sd * 34.f) + Dir2(C.A + PI * .5f) * 40.f, Z + ShaftTop + 16.f), 9.f, 9.f, 0, 0.f, true, Cm, 0.f);
            ++NWhole;
        }
        S.Wall(Up3(C.P, Z + C.H * .5f), FVector(34.f, 34.f, C.H * .5f), Yaw);
        if (Rn.FRand() < .85f) IvyClimb(C.P, 31.f, Z + 10.f, Z + FMath::Min(C.H, 500.f) * Rn.FRandRange(.55f, 1.f));
        if (C.H > 250.f && Rn.FRand() < .5f) IvyClimb(C.P, 31.f, Z + 10.f, Z + C.H * Rn.FRandRange(.4f, .95f));
        if (Rn.FRand() < .8f) IvyCreep(C.P, FVector2D::ZeroVector, Rn.FRandRange(120.f, 220.f), Rn.RandRange(2, 4));
        if (Rn.FRand() < .6f) Plant(Rn.FRand() < .5f ? KitMoss : KitFern, C.P + Dir2(C.A + PI + Rn.FRandRange(-1.f, 1.f)) * 60.f, .6f, 1.f);
        if (Rn.FRand() < .5f) Plant(Rn.FRand() < .5f ? KitFox : KitCel, C.P + Dir2(C.A + PI * .5f * (Rn.FRand() < .5f ? 1.f : -1.f)) * 62.f, .7f, 1.1f);
        // fallen drums by the broken ones, and a capital by one
        if (C.State < 2)
            for (int32 K = 0, Nd = Rn.RandRange(C.State == 0 ? 1 : 0, 2); K < Nd; ++K)
            {
                const FVector2D Q = C.P - Dir2(C.A + Rn.FRandRange(-.9f, .9f)) * Rn.FRandRange(90.f, 260.f); if (!S.Clear(Q, 55.f, 70.f, false)) continue;
                const float Yd = Rn.FRandRange(0.f, 2 * PI), L = Rn.FRandRange(55.f, 85.f); const FVector2D Ax = Dir2(Yd); const float Zq = Land(Q) + 25.f;
                Drum(Marble, Up3(Q - Ax * L * .5f, Zq), Up3(Q + Ax * L * .5f, Zq), 29.f, 29.f, 16, Rn.FRand() < .5f ? 10.f : 0.f, true, White, Yd);
                S.Wall(Up3(Q, Zq), FVector(L * .5f, 27.f, 27.f), FMath::RadiansToDegrees(Yd)); ++NDrums;
                if (Rn.FRand() < .8f) { IvyCurtain(Up3(Q - Ax * L * .4f, Zq + 28.f), Up3(Q + Ax * L * .4f, Zq + 28.f), FVector(Ax.Y, -Ax.X, 0.f), 40.f, 3); IvyCurtain(Up3(Q - Ax * L * .4f, Zq + 28.f), Up3(Q + Ax * L * .4f, Zq + 28.f), FVector(-Ax.Y, Ax.X, 0.f), 40.f, 2); }
                if (Rn.FRand() < .6f) IvyCreep(Q, FVector2D::ZeroVector, 150.f, 2);
            }
    }
    // lintels on whole neighbours, a rune frieze under a cornice; balustrades between other neighbours
    for (int32 I = 1; I < Slots; ++I)
    {
        const FCol& C0 = Cols[I]; const FCol& C1 = Cols[(I + 1) % Slots];
        if ((I + 1) % Slots == 0 || C0.State < 0 || C1.State < 0 || C0.State == 3 || C1.State == 3) continue;
        const FVector2D Mid = (C0.P + C1.P) * .5f, Al = (C1.P - C0.P).GetSafeNormal(); const float Chord = FVector2D::Distance(C0.P, C1.P), Yaw = FMath::RadiansToDegrees(FMath::Atan2(Al.Y, Al.X));
        const FVector2D In = -Dir2((C0.A + C1.A) * .5f); const float Z = FMath::Min(Land(C0.P), Land(C1.P));
        if (C0.State == 2 && C1.State == 2 && S.Clear(Mid, 60.f, ColTop + 62.f, false))
        {
            const float Lz = Z + ColTop + 26.f;
            Stone.Box(Up3(Mid, Lz), FVector(Chord * .5f + 46.f, 40.f, 26.f), Yaw, Mc(.7f));
            Runes.Box(Up3(Mid, Lz), FVector(Chord * .5f + 30.f, 41.5f, 10.f), Yaw, RuneCol);
            Marble.Box(Up3(Mid, Lz + 31.f), FVector(Chord * .5f + 54.f, 47.f, 5.f), Yaw, Mc(.9f));
            S.Wall(Up3(Mid, Lz + 5.f), FVector(Chord * .5f + 46.f, 40.f, 31.f), Yaw);
            IvyCurtain(Up3(C0.P + Al * 30.f + In * 42.f, Lz - 26.f), Up3(C1.P - Al * 30.f + In * 42.f, Lz - 26.f), FVector(In, 0.f), 240.f, 7);
            IvyCurtain(Up3(C0.P + Al * 30.f - In * 42.f, Lz - 26.f), Up3(C1.P - Al * 30.f - In * 42.f, Lz - 26.f), FVector(-In, 0.f), 200.f, 4);
            Lantern(Up3(Mid, Lz - 26.f), 60.f);
            ++NLintels; continue;
        }
        if (Rn.FRand() > .6f || !S.Clear(Mid, 60.f, 110.f, false)) continue;
        const FVector2D A0 = C0.P + Al * 40.f, A1 = C1.P - Al * 40.f; const float Len = FVector2D::Distance(A0, A1);
        const bool bBroken = Rn.FRand() < .45f; const float Keep = bBroken ? Rn.FRandRange(.3f, .55f) : 1.f;
        const FVector2D Kend = FMath::Lerp(A0, A1, Keep), Km = (A0 + Kend) * .5f;
        Stone.Box(Up3(Km, Z + 8.f), FVector(Len * Keep * .5f, 20.f, 10.f), Yaw, Shade());
        for (float U = 12.f; U < Len - 6.f; U += 24.f)
        {
            if (U > Len * Keep && Rn.FRand() < .85f) continue;
            const FVector2D Q = A0 + Al * U; const bool bStanding = U <= Len * Keep;
            const FVector2D Vase[] = {{9.f, 80.f}, {10.f, 77.f}, {7.f, 73.f}, {5.f, 66.f}, {9.f, 53.f}, {11.f, 42.f}, {9.f, 31.f}, {5.f, 25.f}, {8.f, 21.f}, {9.f, 18.f}};
            if (bStanding) Marble.Lathe(Up3(Q, Z), Vase, 10, White);
            else { FMapSurf T; T.Lathe(FVector(0, 0, -49.f), Vase, 10, White); AppendXf(Marble, T, FTransform(FRotator(90.f, Rn.FRandRange(0.f, 360.f), 0.f), Up3(Q - In * Rn.FRandRange(25.f, 70.f), Land(Q) + 9.f))); }
        }
        Marble.Box(Up3(Km, Z + 86.f), FVector(Len * Keep * .5f, 13.f, 6.f), Yaw, White);
        S.Wall(Up3(Km, Z + 46.f), FVector(Len * Keep * .5f, 14.f, 46.f), Yaw);
        IvyCurtain(Up3(A0 + In * 14.f, Z + 92.f), Up3(Kend + In * 14.f, Z + 92.f), FVector(In, 0.f), 70.f, 4);
        if (bBroken)   // the rest of its rail, fallen inward
        {
            const FVector2D Q = (Kend + A1) * .5f + In * Rn.FRandRange(40.f, 80.f);
            OBox(Marble, Up3(Q, Land(Q) + 7.f), FVector(Len * (1.f - Keep) * .4f, 13.f, 6.f), FQuat(FRotator(Rn.FRandRange(-6.f, 6.f), Yaw + Rn.FRandRange(-20.f, 20.f), Rn.FRandRange(-12.f, 12.f))), White);
            Plant(KitFern, Q + In * 50.f, .7f, 1.1f);
        }
        ++NBal;
    }

    // ------------------------------ an arch over the way to the stair's foot, if the stair leaves room for it
    {
        for (const float Back : {.42f, .3f, .55f})
        {
            const float A = StairA - Back; const FVector2D P = Hub + Dir2(A) * 1100.f, Tn = Dir2(A + PI * .5f);
            if (!S.Clear(P + Dir2(A) * 212.f, 70.f, 500.f, true) || !S.Clear(P - Dir2(A) * 212.f, 70.f, 500.f, true) || !S.Clear(P, 60.f, 500.f, true)) continue;
            Kit(KitArch0, P, FMath::RadiansToDegrees(FMath::Atan2(Tn.Y, Tn.X)) - 90.f, 1.f, 18.f); ++NArches;
            Lantern(Up3(P, Land(P) - 18.f + 412.f), 70.f);
            for (const float Sd : {-1.f, 1.f}) Plant(KitFox, P + Dir2(A) * (Sd * 290.f), .8f, 1.1f);
            break;
        }
    }

    // ------------------------------ urns on plinths, flowers spilling; two benches by the fountain
    for (int32 K = 0; K < 4; ++K)
    {
        const float A = InA + PI * .25f + K * PI * .5f; const FVector2D P = Hub + Dir2(A) * 880.f;
        if (!S.Clear(P, 70.f, 190.f, false)) continue;
        const float Z = Land(P);
        const FVector2D Urn[] = {{36.f, 152.f}, {41.f, 150.f}, {37.f, 143.f}, {31.f, 136.f}, {38.f, 120.f}, {46.f, 102.f}, {44.f, 84.f}, {33.f, 70.f}, {19.f, 63.f}, {16.f, 56.f}, {26.f, 50.f}, {27.f, 44.f}};
        const FVector2D Soil[] = {{.5f, 140.f}, {33.f, 140.f}};
        if (K == 2 && Rn.FRand() < .8f)   // one toppled off its plinth, cracked open, its flowers gone wild
        {
            Stone.Box(Up3(P, Z + 22.f), FVector(32.f, 32.f, 22.f), FMath::RadiansToDegrees(A), Shade());
            const FVector2D Q = P - Dir2(A) * 95.f; FMapSurf T; T.Lathe(FVector(0, 0, -100.f), Urn, 24, White);
            AppendXf(Marble, T, FTransform(FRotator(84.f, FMath::RadiansToDegrees(A) + 180.f + 25.f, 0.f), Up3(Q, Z + 38.f)));
            S.Wall(Up3(Q, Z + 30.f), FVector(55.f, 42.f, 30.f), FMath::RadiansToDegrees(A) + 25.f); S.Wall(Up3(P, Z + 22.f), FVector(32.f, 32.f, 22.f), FMath::RadiansToDegrees(A));
            for (int32 J = 0; J < 5; ++J) Plant(J % 2 ? KitCel : KitFox, Q - Dir2(A + .4f) * Rn.FRandRange(50.f, 120.f) + Dir2(A + PI * .5f) * Rn.FRandRange(-50.f, 50.f), .7f, 1.2f);
            continue;
        }
        Stone.Box(Up3(P, Z + 22.f), FVector(32.f, 32.f, 22.f), FMath::RadiansToDegrees(A), Shade());
        Marble.Lathe(Up3(P, Z), Urn, 24, White); Stone.Lathe(Up3(P, Z), Soil, 16, FColor(30, 0, 0, 255));
        S.Wall(Up3(P, Z + 76.f), FVector(40.f, 40.f, 76.f), 45.f);
        Plant(KitFox, P, .6f, .8f); S.Kit(KitCel, FTransform(FRotator(0, Rn.FRandRange(0.f, 360.f), 0), Up3(P, Z + 140.f), FVector(1.4f)));
        IvyCurtain(Up3(P + Dir2(A + 2.f) * 38.f, Z + 148.f), Up3(P + Dir2(A + 2.6f) * 38.f, Z + 148.f), FVector(Dir2(A + 2.3f), 0.f), 110.f, 3);
        IvyCurtain(Up3(P + Dir2(A + .3f) * 34.f, Z + 44.f), Up3(P + Dir2(A + .9f) * 34.f, Z + 44.f), FVector(Dir2(A + .6f), 0.f), 40.f, 3);
        IvyCreep(P, FVector2D::ZeroVector, 170.f, 3);
    }
    for (const float Off : {PI * .5f, -PI * .5f, PI * .75f, -PI * .75f})
    {
        const float A = InA + Off; const FVector2D P = Hub + Dir2(A) * 575.f, Tn = Dir2(A + PI * .5f);
        if (!S.Clear(P, 100.f, 60.f, false)) continue;
        const float Z = Land(P), Yaw = FMath::RadiansToDegrees(FMath::Atan2(Tn.Y, Tn.X));
        Marble.Box(Up3(P, Z + 42.f), FVector(70.f, 20.f, 4.5f), Yaw, White);
        for (const float Sd : {-1.f, 1.f}) Marble.Box(Up3(P + Tn * (Sd * 50.f), Z + 19.f), FVector(7.f, 17.f, 19.f), Yaw, White);
        S.Wall(Up3(P, Z + 23.f), FVector(70.f, 20.f, 23.f), Yaw);
        if (Rn.FRand() < .7f) { const float Sd = Rn.FRand() < .5f ? 1.f : -1.f; IvyCurtain(Up3(P + Tn * (Sd * 30.f) + Dir2(A) * 20.f, Z + 47.f), Up3(P + Tn * (Sd * 68.f) + Dir2(A) * 20.f, Z + 47.f), FVector(Dir2(A), 0.f), 45.f, 3); IvyCreep(P + Tn * (Sd * 55.f), FVector2D::ZeroVector, 140.f, 2); }
    }

    // ------------------------------ ivy reclaiming it: in from the hedge's foot, up over the basin
    for (int32 K = 0; K < 30; ++K)
    {
        const float A = 2 * PI * (K + Rn.FRandRange(0.f, .8f)) / 30.f; const FVector2D From = Hub + Dir2(A) * 1695.f;
        if (FMath::Abs(FMath::FindDeltaAngleRadians(A, InA)) < .2f) continue;   // (the arch in stays open)
        IvyCreep(From, -Dir2(A), Rn.FRandRange(220.f, 520.f), Rn.RandRange(3, 6));
    }
    for (int32 K = 0; K < 5; ++K)
    {
        const int32 Sd = (BrokenSide + (K == 0 ? 0 : Rn.RandRange(2, 10))) % 12; const float A = 2 * PI * Sd / 12;
        const FVector2D P = Hub + Dir2(A) * 334.f, Tn = Dir2(A + PI * .5f);
        IvyCurtain(Up3(P - Tn * 60.f, F0.Z + (Sd == BrokenSide ? 34.f : 62.f)), Up3(P + Tn * 60.f, F0.Z + (Sd == BrokenSide ? 34.f : 62.f)), FVector(Dir2(A), 0.f), 55.f, 4);
        IvyCreep(Hub + Dir2(A) * 345.f, Dir2(A), 260.f, 3);
    }

    // ------------------------------ green at the hedge's foot and in the corners
    for (int32 K = 0; K < 70; ++K)
    {
        const FVector2D Q = Hub + Dir2(Rn.FRandRange(0.f, 2 * PI)) * Rn.FRandRange(1640.f, 1700.f);
        if (!S.Clear(Q, 25.f, 40.f, false)) continue;
        const float R = Rn.FRand();
        Plant(R < .3f ? KitFern : R < .5f ? KitBroad : R < .7f ? KitMoss : R < .85f ? KitFox : KitBlue, Q, .7f, 1.25f);
    }
    for (int32 K = 0; K < 26; ++K) { const FVector2D Q = Hub + Dir2(Rn.FRandRange(0.f, 2 * PI)) * Rn.FRandRange(450.f, 1500.f); if (S.Clear(Q, 20.f, 10.f, true)) Plant(KitPetals, Q, .8f, 1.5f); }

    return FString::Printf(TEXT("columns=%d whole=%d lintels=%d balustrades=%d arches=%d drums=%d slabs=%d plants=%d lanterns=%d creepers=%d leaves=%d broken_side=%d in=%.3f stair=%.3f"),
        NCols, NWhole, NLintels, NBal, NArches, NDrums, NSlabs, NPlants, NLamps, NCreep, Ivy.V.Num() / 18, BrokenSide, InA, StairA);
}
