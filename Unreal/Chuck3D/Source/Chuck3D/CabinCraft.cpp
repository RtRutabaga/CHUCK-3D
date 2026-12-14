// The cabin's two wall hangings (Claude, 2026-12-14; docs/regions/CABIN.md), after the user's photographs of them: the woven one
// on the closed side's wall, and the knotted jute owl between two sticks that hangs by the front door. Each is laid out in its
// photograph's own pixels, so the numbers below read straight off the picture.
#include "CabinKit.h"

using namespace CabinKit;

namespace
{
    const FColor Jute = CK(KCloth, .46f, .34f, .19f), JuteDark = CK(KCloth, .33f, .21f, .11f), Gold = CK(KCloth, .52f, .4f, .24f), White = CK(KCloth, .7f, .67f, .59f), Black = CK(KCloth, .03f, .027f, .031f), Plum = CK(KCloth, .11f, .045f, .055f);
    const FColor Rust = CK(KCloth, .5f, .23f, .065f), Slate = CK(KCloth, .26f, .29f, .33f), Oat = CK(KCloth, .4f, .33f, .25f), Tweed = CK(KCloth, .3f, .17f, .09f), NoYarn(0, 0, 0, 0);
    const FQuat Level = FQuat::Identity;

    // Two strands laid round each other along a line: R the strand, Pitch one full turn.
    void Twist(FMapSurf& S, TArrayView<const FVector> Pts, float R, float Pitch, const FColor& A, const FColor& B)
    {
        float Gone = 0.f;
        for (int32 I = 0; I + 1 < Pts.Num(); ++I)
        {
            const FVector D = Pts[I + 1] - Pts[I]; const float L = static_cast<float>(D.Size()); if (L < .05f) continue;
            const FVector X = D / L, Y = FVector::CrossProduct(X, FMath::Abs(X.Z) < .9f ? FVector::UpVector : FVector::RightVector).GetSafeNormal(), Z = FVector::CrossProduct(X, Y);
            const int32 N = FMath::Max(2, FMath::CeilToInt(L / Pitch * 7.f));
            for (int32 K = 0; K < N; ++K) for (const float Ph : {0.f, PI})
            {
                auto P = [&](int32 Q) { const float U = L * Q / N, An = (Gone + U) / Pitch * UE_TWO_PI + Ph; return Pts[I] + X * U + (Y * FMath::Cos(An) + Z * FMath::Sin(An)) * R * .95f; };
                Rod(S, P(K), P(K + 1), R, R, Ph > 0 ? B : A, 7, false);
            }
            Gone += L;
        }
    }
    // A flat braid of square knots from A to B, Wd wide, lying on a wall that faces Out.
    void Sennit(FMapSurf& S, const FVector& A, const FVector& B, const FVector& Out, float Wd, const FColor& Col)
    {
        const FVector D = B - A; const float L = static_cast<float>(D.Size()); const FVector X = D / L, Sd = FVector::CrossProduct(X, Out).GetSafeNormal();
        const int32 N = FMath::Max(1, FMath::RoundToInt(L / 1.15f)); const FQuat Q = FRotationMatrix::MakeFromXZ(Sd, Out).ToQuat();
        for (int32 I = 0; I < N; ++I)
        {
            const FVector C = A + X * (L * (I + .5f) / N); const float F = I % 2 ? 1.f : -1.f;
            Puff(S, C + Out * .25f, FVector(Wd * .34f, .62f, .55f), Col, 2.4f, Q, 10, 6);
            for (const float T : {-1.f, 1.f}) Puff(S, C + Sd * (T * Wd * .38f) + X * (T * F * .22f), FVector(Wd * .17f, .64f, .6f), Col, 2.f, Q, 8, 6);
        }
    }
    // One loose fibre, curling as it goes.
    void Fibre(FMapSurf& S, FRandomStream& R, const FVector& From, FVector Dir, const FVector& Out, float Ln, const FColor& Col, float Droop)
    {
        constexpr int32 N = 6; FVector P = From; const FVector Cu(R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f)); const float Ph = R.FRandRange(0.f, 6.f);
        for (int32 I = 0; I < N; ++I)
        {
            Dir = (Dir + Cu * (.85f * FMath::Sin(Ph + I * 1.9f)) + FVector(0, 0, -Droop) + Out * (I < 2 ? .1f : -.12f)).GetSafeNormal();
            const FVector Q = P + Dir * (Ln / N); Rod(S, P, Q, .08f - .01f * I, .07f - .01f * I, Col, 3, false); P = Q;
        }
    }
    FVector2D Along(TArrayView<const FVector2D> L, float X)
    {
        for (int32 I = 0; I + 1 < L.Num(); ++I) if (X <= L[I + 1].X) return FMath::Lerp(L[I], L[I + 1], (X - L[I].X) / (L[I + 1].X - L[I].X));
        return L[L.Num() - 1];
    }
}

namespace CabinProps
{
// The owl ("it depicts.... something? It's hairy and it has eyes"): its cord's top at Top, on a wall whose way out is Out.
void Owl(FMapSurf& S, const FVector& Top, const FVector& Right, const FVector& Out)
{
    constexpr float K = .105f; FRandomStream R(77);
    auto P = [&](float X, float Y, float O = 0.f) { return Top + Right * ((X - 328.f) * K) - FVector(0, 0, Y * K) + Out * (1.6f + O); };
    const FColor Twine = CK(KCloth, .37f, .235f, .115f), TwineDark = CK(KCloth, .27f, .155f, .07f);   // (darker than the woven one's)
    const FColor Bark = CK(KWood, .085f, .062f, .048f), Cut = CK(KWood, .34f, .24f, .14f);
    auto Stick = [&](TArrayView<const FVector2D> Pts, TArrayView<const float> Rs)
    {
        const int32 N = Pts.Num();
        for (int32 I = 0; I + 1 < N; ++I)
        {
            Rod(S, P(Pts[I].X, Pts[I].Y), P(Pts[I + 1].X, Pts[I + 1].Y), Rs[I], Rs[I + 1], Bark, 10);
            if (I) Puff(S, P(Pts[I].X, Pts[I].Y), FVector(Rs[I] * 1.04f), Bark, 2.f, Level, 10, 7);
        }
        for (const int32 E : {0, N - 1})   // the cut ends
        {
            const FVector A = P(Pts[E].X, Pts[E].Y), D = (A - P(Pts[E ? E - 1 : 1].X, Pts[E ? E - 1 : 1].Y)).GetSafeNormal(); Rod(S, A, A + D * .5f, Rs[E] * .9f, Rs[E] * .55f, Cut, 10);
        }
    };
    const FVector2D Up[] = {{130, 160}, {190, 179}, {262, 192}, {330, 191}, {395, 184}, {452, 168}, {505, 141}}; const float Ur[] = {.85f, 1.f, .95f, .85f, .85f, .75f, .55f}; Stick(Up, Ur);
    const FVector2D Lo[] = {{72, 541}, {150, 548}, {235, 571}, {325, 598}, {405, 646}, {498, 668}}; const float Lr[] = {.95f, 1.15f, 1.1f, 1.2f, 1.15f, 1.15f}; Stick(Lo, Lr);
    Rod(S, P(168, 182), P(160, 166), .35f, .15f, Bark, 6); Rod(S, P(452, 170), P(462, 180), .4f, .2f, Bark, 6);   // twigs broken off
    auto Wrap = [&](TArrayView<const FVector2D> L, float X)
    {
        const FVector2D A = Along(L, X - 4.f), B = Along(L, X + 4.f); Rod(S, P(A.X, A.Y), P(B.X, B.Y), 1.4f, 1.4f, Twine, 10); Puff(S, P(X, (A.Y + B.Y) * .5f, 1.1f), FVector(.45f), Twine, 2.f, Level, 8, 5);
    };
    for (const float X : {205.f, 219.f, 237.f, 251.f, 283.f, 297.f, 316.f, 331.f, 347.f, 363.f, 378.f, 392.f, 410.f, 426.f}) Wrap(Up, X);
    for (const float X : {216.f, 228.f, 241.f, 299.f, 312.f, 325.f}) Wrap(Lo, X);
    const FVector Hl[] = {P(326, 0), P(300, 42), P(262, 66), P(236, 108), P(225, 150), P(204, 184)}, Hr[] = {P(332, 0), P(352, 28), P(374, 68), P(388, 108), P(414, 140), P(432, 174)}, Ht[] = {P(405, 190), P(432, 206), P(438, 196)};
    Twist(S, Hl, .62f, 3.4f, Twine, TwineDark); Twist(S, Hr, .62f, 3.4f, Twine, TwineDark); Twist(S, Ht, .5f, 3.f, Twine, TwineDark); Puff(S, P(329, 0), FVector(1.2f, 1.f, 1.2f), Twine, 2.f, Level, 10, 7);
    for (const float X : {237.f, 293.f, 328.f, 367.f}) Sennit(S, P(X, 198), P(X + (298 - X) * .1f, 250), Out, 2.5f, Twine);
    // the body: two outer braids drawing in, a net of knots between them, its cords tied round the lower stick
    for (const FVector4f& C : {FVector4f(247, 385, 249, 470), FVector4f(249, 470, 262, 532), FVector4f(343, 380, 338, 470), FVector4f(338, 470, 312, 545)}) Sennit(S, P(C.X, C.Y), P(C.Z, C.W), Out, 2.5f, Twine);
    for (int32 Row = 0; Row < 11; ++Row)
    {
        const float Y = 395.f + Row * 11.5f, Half = Row < 7 ? 1.f : 1.f - (Row - 6) * .16f;
        for (int32 C = 0; C < (Row % 2 ? 2 : 3); ++C)
        {
            const float X = 294.f + (C - (Row % 2 ? .5f : 1.f)) * 25.f * Half; Sennit(S, P(X, Y - 5.f, .3f), P(X, Y + 6.f, .3f), Out, 1.9f, Row % 3 ? Twine : TwineDark);
            for (const float Sd : {-1.f, 1.f}) Rod(S, P(X, Y, .1f), P(X + Sd * 12.f * Half, Y + 12.f, .1f), .28f, .28f, TwineDark, 5, false);
        }
    }
    for (const FVector4f& C : {FVector4f(258, 530, 219, 566), FVector4f(266, 530, 238, 570), FVector4f(285, 515, 300, 586), FVector4f(300, 515, 246, 574), FVector4f(296, 515, 322, 596), FVector4f(315, 540, 309, 590), FVector4f(282, 515, 262, 600), FVector4f(304, 515, 278, 604)})
        Rod(S, P(C.X, C.Y, .5f), P(C.Z, C.W, 1.f), .36f, .36f, Twine, 6, false);
    // the face: a thick ruff of teased fibre round two wooden beads, a tuft hanging between them
    const FColor Furs[] = {CK(KCloth, .3f, .15f, .07f), CK(KCloth, .37f, .2f, .095f), CK(KCloth, .22f, .1f, .045f), CK(KCloth, .45f, .28f, .14f)}; const FVector2D Eye[] = {{259, 297}, {322, 304}};
    Puff(S, P(298, 312, 1.2f), FVector(9.2f, 1.6f, 7.6f), Furs[2], 2.2f, Level, 20, 12);
    for (int32 I = 0; I < 2300; ++I)
    {
        const float A = R.FRandRange(0.f, UE_TWO_PI), Rr = FMath::Sqrt(R.FRand()); const FVector2D At(298 + FMath::Cos(A) * Rr * 92.f, 312 + FMath::Sin(A) * Rr * 76.f), D = At - Eye[At.X > 290. ? 1 : 0];
        const float Dist = static_cast<float>(D.Size()); if (Dist < 13.f) continue; const bool bBeak = FMath::Abs(At.X - 291.) < 15. && At.Y > 285.;
        const FVector Dir = bBeak ? Right * R.FRandRange(-.2f, .2f) + FVector(0, 0, -1) + Out * .5f : Right * (D.X / Dist + R.FRandRange(-.6f, .6f)) - FVector(0, 0, D.Y / Dist) + Out * R.FRandRange(0.f, .5f);
        Fibre(S, R, P(static_cast<float>(At.X), static_cast<float>(At.Y), 1.4f + 2.f * (1.f - Rr * Rr)), Dir.GetSafeNormal(), Out, R.FRandRange(2.2f, 5.f) * (Dist < 26.f ? .55f : 1.f), Furs[R.RandRange(0, 3)], .16f);
    }
    for (const FVector2D& E : Eye)
    {
        const float Ex = static_cast<float>(E.X), Ey = static_cast<float>(E.Y); Puff(S, P(Ex, Ey, 2.7f), FVector(1.05f), CK(KCounter, .21f, .055f, .022f), 2.f, Level, 18, 12); Puff(S, P(Ex, Ey, 3.68f), FVector(.22f), CK(KPaint, .01f, .006f, .005f), 2.f, Level, 8, 6);
    }
    // the tail: a wrapped neck and its tassel
    Rod(S, P(269, 600, .4f), P(271, 628, .4f), 1.f, 1.2f, TwineDark, 10); for (int32 I = 0; I < 4; ++I) Rod(S, P(269, 606.f + I * 5, .4f), P(269, 609.f + I * 5, .4f), 1.3f, 1.3f, Twine, 10);
    for (int32 I = 0; I < 620; ++I) { const float A = R.FRandRange(-1.f, 1.f), O = R.FRandRange(-.5f, 1.f); Fibre(S, R, P(270.f + A * 9.f, 622, .4f + O), (Right * A * 1.5f - FVector(0, 0, 1.f) + Out * O * .7f).GetSafeNormal(), Out, R.FRandRange(5.f, 8.6f), Furs[R.RandRange(0, 3)], .22f); }
}

// The woven hanging, its cord's top at Top on the closed side's wall (its way out +X, the viewer's right +Y).
void Tapestry(FMapSurf& S, const FVector& Top)
{
    const FVector Right(0, 1, 0), Out(1, 0, 0); constexpr float K = .125f;
    auto P = [&](float X, float Y, float O = 0.f) { return Top + Right * ((X - 285.f) * K) - FVector(0, 0, (Y - 38.f) * K) + Out * (.9f + O); };
    auto Knot = [&](float X, float Y, float O, float Wd, float H, float Dp, const FColor& C) { Puff(S, P(X, Y, O), FVector(Dp, Wd, H), C, 2.2f, Level, 8, 6); };
    auto Nub = [&](float X, float Y, float Wd, float H, const FColor& C, float O, float Up)   // one stitch: a small raised pad
    {
        const FVector2D Uv(X * .01, Y * .01); const int32 M = S.Vert(P(X, Y, O + Up), Out, Uv, C); const FVector V[] = {P(X - Wd, Y - H, O), P(X + Wd, Y - H, O), P(X + Wd, Y + H, O), P(X - Wd, Y + H, O)};
        int32 I[4]; for (int32 Q = 0; Q < 4; ++Q) I[Q] = S.Vert(V[Q], (Out + (V[Q] - P(X, Y, O)).GetSafeNormal() * .9f).GetSafeNormal(), Uv, C);
        for (int32 Q = 0; Q < 4; ++Q) S.TriFacing(M, I[Q], I[(Q + 1) % 4], Out);
    };
    // a woven field: rows of stitches, every other row half a stitch over; Col decides each one's yarn (NoYarn: none there)
    auto Weave = [&](float X0, float X1, float Y0, float Y1, float Sx, float Sy, float O, TFunctionRef<FColor(float, float, int32)> Col)
    {
        int32 J = 0; for (float Y = Y0 + Sy * .5f; Y < Y1; Y += Sy, ++J) for (float X = X0 + (J % 2 ? Sx : Sx * .5f); X < X1; X += Sx) { const FColor C = Col(X, Y, J); if (C.A) Nub(X, Y, Sx * .52f, Sy * .52f, C, O, .28f); }
    };
    auto Plain = [&](float X0, float X1, float Y0, float Y1, const FColor& C, const FColor& D, float O = 0.f, float Sx = 9.f, float Sy = 6.f) { Weave(X0, X1, Y0, Y1, Sx, Sy, O, [&](float, float, int32 J) { return J % 3 ? C : D; }); };
    auto Cord = [&](float X0, float X1, float Y, const FColor& C, float R = .42f, float O = .5f)   // a yarn laid out and back, its turn showing
    {
        for (const float T : {-.5f, .5f}) Rod(S, P(X0, Y + T * R * 12.f, O), P(X1, Y + T * R * 12.f, O), R, R, C, 7, false); for (const float X : {X0, X1}) Knot(X, Y, O, R * 1.3f, R * 1.5f, R * 1.2f, C);
    };
    auto Tassel = [&](float X, float Y0, float Y1, const FColor& C, float Wd)
    {
        Knot(X, Y0 + 4.f, .5f, Wd * .75f, Wd * .8f, Wd * .7f, C); FRandomStream R(int32(X * 7 + Y0));
        for (int32 I = 0; I < 26; ++I)
        {
            const float A = R.FRandRange(-1.f, 1.f), O = R.FRandRange(-.4f, 1.f); const FVector M = P(X + A * Wd * 6.f, FMath::Lerp(Y0, Y1, .35f), .5f + O * .6f), E = P(X + A * Wd * 9.f, Y1 - R.FRandRange(0.f, 14.f), .4f + O * .5f);
            Rod(S, P(X + A * 2.f, Y0 + 4.f, .5f), M, .16f, .17f, C, 4, false); Rod(S, M, E, .17f, .12f, C, 4, false);
        }
    };
    const FColor Wound = CK(KCloth, .4f, .29f, .16f), String = CK(KCloth, .3f, .13f, .06f), RustPale = CK(KCloth, .56f, .3f, .1f), OatPale = CK(KCloth, .52f, .46f, .37f), Coal = CK(KCloth, .075f, .075f, .085f);
    for (const FVector& G : {FVector(68, 490, 95), FVector(58, 495, 153), FVector(50, 520, 340)})   // the three rods, wound in yarn
    {
        const float A = static_cast<float>(G.X), B = static_cast<float>(G.Y), Y = static_cast<float>(G.Z); Rod(S, P(A, Y, .3f), P(B, Y, .3f), .75f, .75f, Wound, 10); for (float X = A + 6.f; X < B - 4.f; X += 9.f) Rod(S, P(X, Y, .3f), P(X + 4.f, Y, .3f), .86f, .86f, Wound, 8, false);
    }
    Rod(S, P(74, 92), P(281, 38), .22f, .22f, String, 6); Rod(S, P(486, 92), P(281, 38), .22f, .22f, String, 6);
    // ---- the top band: orange ends with their flowers, the pale middle and its white steps
    Plain(76, 187, 102, 149, Rust, RustPale); Plain(373, 485, 102, 149, Rust, RustPale); Plain(187, 373, 102, 149, Oat, OatPale);
    for (const FVector& F : {FVector(103, 123, 0), FVector(156, 123, 1), FVector(404, 123, 1), FVector(456, 123, 0)})
        for (int32 I = -2; I <= 2; ++I) for (int32 J = -2; J <= 2; ++J) if (FMath::Abs(I) + FMath::Abs(J) <= 3) Knot(static_cast<float>(F.X) + I * 10.5f, static_cast<float>(F.Y) + J * 9.f, .55f, .62f, .55f, .5f, F.Z > 0 ? Black : Jute);
    Cord(268, 296, 108, White, .34f); Cord(255, 312, 119, White, .34f); Cord(238, 330, 130, White, .34f); Cord(228, 345, 141, White, .34f);
    // ---- the middle band, its two sides alike
    for (const float Sd : {-1.f, 1.f})
    {
        auto M = [&](float X) { return 281.f + Sd * (281.f - X); }; auto Span = [&](float A, float B, TFunctionRef<void(float, float)> Fn) { Fn(FMath::Min(M(A), M(B)), FMath::Max(M(A), M(B))); };
        Span(72, 157, [&](float A, float B)   // a dark half round, a white wedge let into it
        {
            const float C = (A + B) * .5f;
            Weave(A, B, 160, 226, 7.5f, 5.5f, 0.f, [&](float X, float Y, int32 J) { const float U = FMath::Abs(X - C); if (Y > 196.f && FMath::Square(U / 43.f) + FMath::Square((Y - 196.f) / 28.f) > 1.f) return NoYarn; return U < 22.f - (Y - 160.f) * .72f ? White : J % 2 ? Black : Coal; });
        });
        for (int32 I = 0; I < 17; ++I) { const float X = 72.f + I * 5.2f, U = (X - 114.5f) / 43.f, Y0 = 196.f + 28.f * FMath::Sqrt(FMath::Max(0.f, 1.f - U * U)); Rod(S, P(M(X), Y0, .1f), P(M(X - (I % 3)), 330, .1f), .1f, .1f, White, 4, false); }   // the bare warp under it
        for (int32 I = 0; I < 17; ++I)   // the fat looped cords sweeping out
        {
            const float T = I / 16.f, In = FMath::Lerp(234.f, 162.f, FMath::Pow(T, .8f)), Ou = FMath::Lerp(166.f, 64.f, FMath::Min(1.f, T * 1.25f)) + 4.f * FMath::Sin(I * 1.9f); Cord(M(Ou), M(In), 166.f + T * 160.f, I % 4 == 2 ? Gold : Jute, .4f, .9f);
        }
        Span(165, 283, [&](float A, float B)
        {
            Weave(A, B, 264, 330, 7.f, 5.5f, 0.f, [&](float X, float Y, int32 J) { if (FMath::Square((X - M(229)) / 38.f) + FMath::Square((Y - 297) / 33.f) < 1.f) return NoYarn; return FMath::Abs(X - 281) < 20.f ? (J % 2 ? Tweed : Rust) : J % 3 == 0 ? Rust : J % 3 == 1 ? Tweed : Black; });
        });
        for (int32 I = -5; I <= 5; ++I)   // the two open rounds of bare thread
        {
            const float U = I / 5.6f, H = 33.f * FMath::Sqrt(1.f - U * U), X = M(229) + U * 38.f, Xm = X + (I % 2 ? 3.f : -3.f); Rod(S, P(X, 297 - H, .15f), P(Xm, 297, .3f), .2f, .2f, White, 5, false); Rod(S, P(Xm, 297, .3f), P(X, 297 + H, .15f), .2f, .2f, White, 5, false);
        }
        // the outer tabs with their pile triangles and tassels; the braids between
        Span(61, 122, [&](float A, float B)
        {
            const float C = (A + B) * .5f;
            Weave(A, B, 347, 511, 7.5f, 5.5f, 0.f, [&](float X, float Y, int32 J) { if (Y < 380) return J % 3 ? Rust : RustPale; if (Y < 392) return White; if (Y < 446) return J % 2 ? Black : Coal; if (Y < 461) return White; if (Y < 476) return Black; return FMath::Abs(X - C) < 31.f * (511 - Y) / 35.f + 3.f ? White : NoYarn; });
            for (int32 I = 0; I < 5; ++I) Knot(C, 397.f + I * 10.f, .7f, (5.f + I * 5.f) * K, .75f, .7f, CK(KCloth, .36f, .25f, .14f)); Tassel(C, 508, 612, Jute, .95f);
        });
        Span(122, 187, [&](float A, float B)
        {
            Plain(A, B, 347, 396, Oat, OatPale);
            for (const float F : {.27f, .73f})
            {
                const float X = FMath::Lerp(A, B, F); for (int32 L = 0; L < 3; ++L) for (int32 I = 0; I < 30; ++I) { auto At = [&](int32 Q) { const float W = Q * .42f + L * UE_TWO_PI / 3.f; return P(X + 6.5f * FMath::Sin(W), 397.f + Q * 3.3f, .7f + .45f * FMath::Sin(W * 2.f)); }; Rod(S, At(I), At(I + 1), .52f, .52f, L == 0 ? Plum : L == 1 ? Jute : Black, 7, false); } Tassel(X, 492, 522, F < .5f ? Black : Plum, .9f);
            }
        });
    }
    Weave(232, 336, 164, 229, 9.f, 7.f, .1f, [&](float X, float, int32 J) { return J % 2 && FMath::Abs(X - 284) > 34 ? Black : Plum; }); for (int32 I = -2; I <= 2; ++I) for (const float Y : {168.f, 224.f}) Knot(284.f + I * 22.f, Y, .5f, .75f, .7f, .6f, I % 2 ? Black : Plum);
    Puff(S, P(284, 196, .7f), FVector(.8f, 2.7f, 1.8f), Jute, 2.2f, Level, 16, 10);
    Cord(228, 336, 234, White); Cord(220, 346, 242, White); Plain(212, 354, 246, 255, Plum, Black, .1f); Plain(200, 366, 255, 264, Slate, CK(KCloth, .33f, .36f, .4f), .1f);
    // ---- the long middle panel, the steps on it, its point and the great tassel
    Plain(187, 390, 347, 458, Jute, Gold, 0.f, 6.5f, 4.5f);
    for (int32 I = 0; I < 6; ++I) { const float Hw = 7.f + I * 9.5f; Cord(289 - Hw, 289 + Hw, 352.f + I * 7.8f, White, .34f); } for (const float Y : {400.f, 407.f}) Cord(220, 357, Y, Slate, .3f);
    for (int32 J = 0; J < 4; ++J) for (int32 I = -6; I <= 6; ++I) { const float X = 289 + I * 11.f; if (FMath::Abs(FMath::Abs(X - 289) - 33.f) <= 40.f - J * 11.f) Knot(X, 416 + J * 8.5f, .5f, .65f, .55f, .5f, Plum); }
    Plain(187, 392, 458, 479, Plum, Black, .1f, 7.f, 5.f);
    for (int32 I = 0; I < 13; ++I)
    {
        const float Hw = 101.f - I * 7.9f, Y = 485.f + I * 9.6f; Cord(290 - Hw, 290 + Hw, Y, I % 4 == 1 ? Gold : Jute, .42f, .6f);
        if (I < 12) for (float X = 290 - Hw + 8.f; X < 290 + Hw - 4.f; X += 9.f) Rod(S, P(X, Y, .5f), P(X, Y + 9.6f, .5f), .12f, .12f, White, 4, false);
    }
    Rod(S, P(290, 604, .5f), P(286, 622, .5f), .9f, .7f, Jute, 8); Tassel(286, 618, 752, CK(KCloth, .52f, .42f, .27f), 1.5f);
}
}
