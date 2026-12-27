// The ship at Collided Desert E5 (Claude, 2026-12-23; the user: "make the ship look more naturally like a real ship of this style that
// fell from the sky and partially broke here"). The pirate ship's own hull lines (ShipSetting.h) at one and a half times her size.
// She came down bow first across the tear and broke her back on its lip. The forward part lies on the east bank, ploughed in to
// about her waterline, bow down and heeled to the south; her midships end is torn open over the Astral, strakes and deck planks
// ending each at its own splintered length, bare frames standing past them. Her mainmast lies across the tear on the castle's
// wall (the way over). The foremast has gone by the board to the south, through the bulwark, and its sail hangs down her side to
// the sand (the way down). Under the deck, the lower deck runs from the break to a hole stove in her side at the sand. The stern
// has gone on over the edge and hangs in the Astral, her cabin's windows up.
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "FeyMesh.h"
#include "ChuckClimbable.h"
#include "ShipSetting.h"
#include "ShipRope.h"
#include "ProceduralMeshComponent.h"

namespace
{
    struct FHulk   // a piece of the ship, lying where it fell: ship frame (ShipSetting.h) to the desert's
    {
        FVector At, Pivot; FQuat Q; float S = 1.5f;
        FVector P(float X, float Y, float Z) const { return At + Q.RotateVector((FVector(X, Y, Z) - Pivot) * S); }
        FVector D(const FVector& V) const { return Q.RotateVector(V); }
        FVector Inv(const FVector& W) const { return Q.UnrotateVector(W - At) / S + Pivot; }
    };
    const FHulk& Fore() { static const FHulk H{FVector(110400.f, Desert::E4Lane, Desert::E5DeckTop), FVector(600.f, 0.f, Ship::DeckZ), FQuat(FRotator(-4.f, 0.f, -7.f))}; return H; }
    const FHulk& Aft() { static const FHulk H{FVector(109050.f, -1350.f, 330.f), FVector(-1000.f, 0.f, 400.f), FQuat(FRotator(-24.f, -58.f, 13.f))}; return H; }

    float Bottom(float X) { if (X > 900.f) return 260.f * FMath::Square((X - 900.f) / 850.f); if (X < -1050.f) return 120.f * FMath::Square((-1050.f - X) / 550.f); return 0.f; }
    float Rnd(float A, float B) { const float V = FMath::Sin(A * 127.1f + B * 311.7f) * 43758.5453f; return V - FMath::FloorToFloat(V); }

    // M_DesertWreck: UV.x cm along the grain, UV.y planks across (whole numbers their edges), colour a tint, alpha a plank's width / 100
    const FColor Topside(150, 128, 104, 82), Wale(66, 56, 48, 82), Under_(112, 108, 98, 82), Band(168, 126, 72, 82), DeckP(178, 164, 142, 75), Raw(255, 222, 170, 60), Rib(118, 98, 78, 52), Spar(172, 146, 112, 100), Inside(116, 100, 84, 82);
    int32 GPlank = 0;
    // (2026-12-27, the user: "the broken ship in collided desert has shimmering timbers") A plank's number, 0..57: the engine keeps a procedural
    // mesh's UVs in half floats, whose steps pass 1 above 1024 and 2 above 2048. Numbered to 4000 as they were, a plank's two edges fell on one
    // number, and the shader took it for one plank or its neighbour as the picture shook. Under 64 the steps are a thirty-second of a plank.
    int32 NextPlank() { return int32(Rnd(float(++GPlank), 3.7f) * 57.99f); }

    void Quad4(FMapSurf& S, const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& N, float U0, float U1, int32 Id, const FColor& Col)
    {
        const int32 I = S.Vert(A, N, {U0, double(Id)}, Col); S.Vert(B, N, {U1, double(Id)}, Col); S.Vert(C, N, {U1, Id + 1.}, Col); S.Vert(D, N, {U0, Id + 1.}, Col);
        S.TriFacing(I, I + 1, I + 2, N); S.TriFacing(I, I + 2, I + 3, N);
    }
    // A squared timber from A to B (desert frame), half W wide and H high; its ends raw broken wood.
    void Beam(FMapSurf& S, const FVector& A, const FVector& B, const FVector& UpHint, float W, float H, const FColor& Col, int32 Known = -1, float U0 = 0.f)
    {
        const FVector X = (B - A).GetSafeNormal(), Y = FVector::CrossProduct(UpHint, X).GetSafeNormal() * W, Z = FVector::CrossProduct(X, Y).GetSafeNormal() * H; const float L = U0 + FVector::Dist(A, B); const int32 Id = Known >= 0 ? Known : NextPlank();
        Quad4(S, A - Y + Z, B - Y + Z, B + Y + Z, A + Y + Z, Z.GetSafeNormal(), U0, L, Id, Col); Quad4(S, A - Y - Z, B - Y - Z, B + Y - Z, A + Y - Z, -Z.GetSafeNormal(), U0, L, Id + 1, Col);
        Quad4(S, A + Y - Z, B + Y - Z, B + Y + Z, A + Y + Z, Y.GetSafeNormal(), U0, L, Id + 2, Col); Quad4(S, A - Y - Z, B - Y - Z, B - Y + Z, A - Y + Z, -Y.GetSafeNormal(), U0, L, Id + 3, Col);
        const FColor E(FMath::Min(255, Col.R + 60), FMath::Min(255, Col.G + 50), FMath::Min(255, Col.B + 36), Col.A);
        Quad4(S, A - Y - Z, A - Y + Z, A + Y + Z, A + Y - Z, -X, 0, 2 * H, Id + 4, E); Quad4(S, B - Y - Z, B - Y + Z, B + Y + Z, B + Y - Z, X, 0, 2 * H, Id + 4, E);
    }
    // A round spar along a path, radius R0 to R1; Snap: that end broken into a crown of splinters (raw wood)
    void Round(FMapSurf& S, const FVector& A, const FVector& B, float R0, float R1, const FColor& Col, bool bSnapA, bool bSnapB, float Seed)
    {
        constexpr int32 N = 14; const FVector X = (B - A).GetSafeNormal(), Y = FVector::CrossProduct(FMath::Abs(X.Z) > .8f ? FVector::ForwardVector : FVector::UpVector, X).GetSafeNormal(), Z = FVector::CrossProduct(X, Y);
        const float L = FVector::Dist(A, B); const double Round_ = UE_TWO_PI * FMath::Max(R0, R1) / 100.;   /* (the wood at its own size round it, in staves a metre wide; it was one plank drawn all the way round) */ const int32 Segs = FMath::Max(1, FMath::CeilToInt(L / 160.f)), Id = NextPlank(), Base = S.V.Num();
        for (int32 I = 0; I <= Segs; ++I) for (int32 J = 0; J <= N; ++J)
        {
            const float T = float(I) / Segs, An = UE_TWO_PI * J / N, Rr = FMath::Lerp(R0, R1, T); const FVector Nn = Y * FMath::Cos(An) + Z * FMath::Sin(An);
            S.Vert(FMath::Lerp(A, B, double(T)) + Nn * Rr, Nn, {T * L, Id + J / double(N) * Round_}, FColor(Col.R, Col.G, Col.B, 255));
        }
        for (int32 I = 0; I < Segs; ++I) for (int32 J = 0; J < N; ++J) { const int32 P = Base + I * (N + 1) + J; const FVector Nn = S.N[P] + S.N[P + 1]; S.TriFacing(P, P + 1, P + N + 2, Nn); S.TriFacing(P, P + N + 2, P + N + 1, Nn); }
        for (int32 E = 0; E < 2; ++E)
        {
            const FVector C = E ? B : A, Ox = E ? X : -X; const float Rr = E ? R1 : R0; const bool bSnap = E ? bSnapB : bSnapA;
            for (int32 J = 0; J < N; ++J)   // the core, and a tooth of wood at each step round
            {
                const float A0 = UE_TWO_PI * J / N, A1 = UE_TWO_PI * (J + 1) / N; const FVector N0 = Y * FMath::Cos(A0) + Z * FMath::Sin(A0), N1 = Y * FMath::Cos(A1) + Z * FMath::Sin(A1), Nm = (N0 + N1).GetSafeNormal();
                const FVector P0 = C + N0 * Rr, P1 = C + N1 * Rr; const float Tooth = bSnap ? Rr * (.4f + 3.2f * FMath::Square(Rnd(J + Seed, Seed))) : 0.f; const FVector Tip = C + Nm * Rr * .72f + Ox * Tooth, In = C + Ox * (bSnap ? Rr * .15f : 0.f);
                S.Face(P0, P1, Tip, Tip, Nm, Raw, 100.f); S.Face(P0, In, Tip, Tip, (Ox * .4f - Nm).GetSafeNormal(), Raw, 100.f); S.Face(P1, In, Tip, Tip, (Ox * .4f - Nm).GetSafeNormal(), Raw, 100.f); S.Face(In, P0, P1, In, Ox, Raw, 100.f);
            }
        }
    }
    const TArray<float>& Stations()   // the sections the planking is drawn through, close together round the bow
    {
        static const TArray<float> X = []() { TArray<float> A; for (float V = Ship::SternX + 1.f; V < 1380.f; V += 50.f) A.Add(V); for (int32 K = 0; K <= 18; ++K) A.Add(1380.f + 369.5f * FMath::Sin(UE_HALF_PI * K / 18.f)); return A; }();
        return X;
    }
    // One strake of planking on one side, from X0 to X1: outside, inside and edges. Broken ends narrow to a splinter.
    void Strake(const FHulk& H, FMapSurf& S, float Sd, float Z0, float Z1, float X0, float X1, float Proud, const FColor& Col, bool bSnap0, bool bSnap1)
    {
        if (X1 - X0 < 12.f) return;
        TArray<float> Xs; Xs.Add(X0); if (bSnap0) Xs.Add(X0 + 16.f); for (const float X : Stations()) if (X > Xs.Last() + 5.f && X < X1 - (bSnap1 ? 21.f : 5.f)) Xs.Add(X); if (bSnap1) Xs.Add(X1 - 16.f); Xs.Add(X1);
        const int32 Id = NextPlank(), N = Xs.Num(), Base = S.V.Num(); const float Bite0 = Rnd(X0, Z0), Bite1 = Rnd(X1, Z0 + 5.f);
        const FColor Back(uint8(Col.R * .8f), uint8(Col.G * .78f), uint8(Col.B * .76f), Col.A);
        for (int32 I = 0; I < N; ++I)
        {
            const float X = Xs[I], B = Bottom(X); float Za = FMath::Max(Z0, B + .2f), Zb = FMath::Max(Z1, B + .2f);
            if ((I == 0 && bSnap0) || (I == N - 1 && bSnap1)) { const float M = FMath::Lerp(Za, Zb, .2f + .6f * (I ? Bite1 : Bite0)); Za = FMath::Lerp(Za, M, .86f); Zb = FMath::Lerp(Zb, M, .86f); }
            const bool bEnd = (I == 0 && bSnap0) || (I == N - 1 && bSnap1); const FColor C0 = bEnd ? FColor(230, 196, 150, Col.A) : Col, C1 = bEnd ? C0 : Back;
            const float Ha = ShipOuterHalf(X, Za) + Proud, Hb = ShipOuterHalf(X, Zb) + Proud, E = 6.f, Xm = FMath::Clamp(X, Ship::SternX + 8.f, Ship::BowX - 2.f), Zm = FMath::Max((Za + Zb) * .5f, Bottom(Xm) + 8.f);
            const float Hx = (ShipOuterHalf(FMath::Min(Xm + E, Ship::BowX - .2f), Zm) - ShipOuterHalf(Xm - E, Zm)) / (FMath::Min(Xm + E, Ship::BowX - .2f) - Xm + E), Hz = (ShipOuterHalf(Xm, Zm + E) - ShipOuterHalf(Xm, Zm - E)) / (2.f * E);
            const FVector Nn = H.D(FVector(-Hx, Sd, -Hz).GetSafeNormal()); const float In = 7.f + Proud;
            S.Vert(H.P(X, Sd * Ha, Za), Nn, {X * H.S, double(Id)}, C0); S.Vert(H.P(X, Sd * Hb, Zb), Nn, {X * H.S, Id + 1.}, C0);
            S.Vert(H.P(X, Sd * FMath::Max(0.f, Ha - In), Za), -Nn, {X * H.S, Id + 1.}, C1); S.Vert(H.P(X, Sd * FMath::Max(0.f, Hb - In), Zb), -Nn, {X * H.S, Id + 2.}, C1);
            S.Vert(FVector(S.V[Base + I * 8 + 1]), H.D(FVector::UpVector), {X * H.S, Id + 2.}, C0); S.Vert(FVector(S.V[Base + I * 8 + 3]), H.D(FVector::UpVector), {X * H.S, Id + 2.2}, C0);
            S.Vert(FVector(S.V[Base + I * 8]), -H.D(FVector::UpVector), {X * H.S, Id + 3.}, C1); S.Vert(FVector(S.V[Base + I * 8 + 2]), -H.D(FVector::UpVector), {X * H.S, Id + 3.2}, C1);
        }
        for (int32 I = 0; I + 1 < N; ++I) for (int32 K = 0; K < 4; ++K)
        {
            const int32 A = Base + I * 8 + K * 2, B = A + 1, C = A + 9, D = A + 8; const FVector Nn = S.N[A] + S.N[D];
            S.TriFacing(A, B, C, Nn); S.TriFacing(A, C, D, Nn);
        }
    }
    // Canvas from a surface: both faces, holes and torn edges where Keep says; UV in the sail material's 150 cm.
    void Canvas(FMapSurf& S, int32 Nu, int32 Nv, TFunctionRef<FVector(float, float)> At, TFunctionRef<bool(float, float)> Keep, const FVector2D& Size)
    {
        const int32 Base = S.V.Num();
        for (int32 F = 0; F < 2; ++F) for (int32 J = 0; J <= Nv; ++J) for (int32 I = 0; I <= Nu; ++I)
        {
            const float U = float(I) / Nu, V = float(J) / Nv, E = .004f; const FVector N = FVector::CrossProduct(At(U + E, V) - At(U - E, V), At(U, V + E) - At(U, V - E)).GetSafeNormal() * (F ? -1.f : 1.f);
            S.Vert(At(U, V) + N * .4f, N, FVector2D(U * Size.X, V * Size.Y) / 150.f, FColor::White);
        }
        for (int32 F = 0; F < 2; ++F) for (int32 J = 0; J < Nv; ++J) for (int32 I = 0; I < Nu; ++I)
        {
            if (!Keep((I + .5f) / Nu, (J + .5f) / Nv)) continue;
            const int32 A = Base + F * (Nu + 1) * (Nv + 1) + J * (Nu + 1) + I; const FVector N = S.N[A] + S.N[A + Nu + 2];
            S.TriFacing(A, A + 1, A + Nu + 2, N); S.TriFacing(A, A + Nu + 2, A + Nu + 1, N);
        }
    }
    void Rope(ShipRope::FMesh& M, const FVector& A, const FVector& B, float Sag, float R)
    {
        TArray<FVector> P; const int32 N = 14; for (int32 I = 0; I <= N; ++I) { const float T = float(I) / N; P.Add(FMath::Lerp(A, B, double(T)) - FVector::UpVector * (Sag * 4.f * T * (1.f - T))); }
        ShipRope::Tube(M, P, R, 0.f, 8);
    }
    constexpr float SmashX0 = 850.f, SmashX1 = 1330.f;      // the south bulwark the foremast went through
    constexpr float StoveX0 = 985.f, StoveX1 = 1120.f, StoveZ0 = 318.f, StoveZ1 = 425.f;   // stove in at the sand, south side
    constexpr float BreakX = -272.f, LowerBreakX = -215.f;  // where the decks he can stand on end
}

namespace Desert
{
    FVector Wreck(float X, float Y, float Z) { return Fore().P(X, Y, Z); }
    /** The deck's edge over the sail he climbs down. */
    FVector WreckSail() { static const FVector P = Fore().P(1200.f, -ShipOuterHalf(1200.f, Ship::DeckZ) - 2.f, Ship::DeckZ); return P; }
    /** The sand she threw up as she ploughed in: how much higher the bank is at a point, highest round the bow. */
    float WreckBerm(float X, float Y)
    {
        if (X < E5TearX1 - 200.f || X > 113600.f) return 0.f;
        const FVector L = Fore().Inv(FVector(X, Y, E5G)); const float Z = FMath::Max(float(L.Z), Bottom(FMath::Min(float(L.X), 1749.f)) + 1.f);
        const float D = (L.X > 1700.f ? FVector2D(L.X - 1690.f, L.Y).Size() - 60.f : FMath::Abs(L.Y) - ShipOuterHalf(L.X, Z)) * 1.5f, Bow = FMath::SmoothStep(700.f, 1700.f, float(L.X));
        float H = FMath::Lerp(45.f, 150.f, Bow) * (.7f + .6f * Noise(X / 210.f, Y / 210.f)) * (D > 0.f ? FMath::Exp(-FMath::Square(D / FMath::Lerp(170.f, 330.f, Bow))) : FMath::Exp(-FMath::Square(D / 90.f)));
        // level where he steps off the sail, and where he walks out through her side
        const FVector S = WreckSail(), O = Fore().P((StoveX0 + StoveX1) * .5f, -ShipOuterHalf(1050.f, 330.f), 330.f);
        for (const FVector& F : {S, O}) H *= FMath::SmoothStep(110.f, 290.f, float(FVector2D::Distance(FVector2D(X, Y), FVector2D(F.X, F.Y - 40.f))));
        return H;
    }
}

void ADesertSetting::BuildWreck()
{
    using namespace Desert; using namespace Ship;
    FRandomStream R(231224); GPlank = 0; const FVector Up = FVector::UpVector;
    FMapSurf Hull, Guts, Walk, Ghost, Sail, Iron; ShipRope::FMesh Ropes;
    const FColor IronC(50, 44, 40, 0), Glass(150, 116, 60, 0);

    // the planking of a piece of her from Xa to Xb, broken at the Broken end (-1 aft, 1 forward)
    auto Planking = [&](const FHulk& H, FMapSurf& S, float Xa, float Xb, int32 Broken)
    {
        for (const float Sd : {-1.f, 1.f})
        {
            constexpr float Wide = 22.f; const float Top = 800.f;
            for (float Z = 0.f; Z < Top; Z += Wide)
            {
                float X0 = Xa, X1 = Xb; const float Mid = Z + Wide * .5f;
                if (Z >= WaistTopZ - 4.f) { X1 = FMath::Min(X1, QuarterFore + 30.f * Rnd(Z, 3.f)); if (Z > QuarterTopZ) continue; }   // over the waist only the quarterdeck is planked
                // each strake lets go at its own length; the bottom ones hold on longest
                const float Tear_ = 34.f + 150.f * FMath::Square(Rnd(Z, Sd + 2.f)) + 46.f * FMath::Sin(Z / 74.f + Sd);
                if (Broken < 0) X0 += Tear_; else if (Broken > 0) X1 -= Tear_;
                const bool bWale = FMath::Abs(Mid - (LowerZ - 20.f)) < 12.f || FMath::Abs(Mid - (DeckZ + 6.f)) < 12.f;
                FColor C = bWale ? Wale : Mid < 285.f ? Under_ : Mid > DeckZ - 40.f ? Band : Topside; const float K = .84f + .3f * Rnd(Z + 9.f, Sd); C = FColor(uint8(FMath::Min(255.f, C.R * K)), uint8(FMath::Min(255.f, C.G * K)), uint8(FMath::Min(255.f, C.B * K)), 100 * Wide * H.S * 2.55f / 100.f);
                // what has been stove in: X from, to
                TArray<FVector2D> Gone;
                if (Broken < 0)
                {
                    if (Sd < 0.f && Z + Wide > StoveZ0 && Z < StoveZ1) Gone.Add(FVector2D(StoveX0 - 60.f * Rnd(Z, 7.f), StoveX1 + 60.f * Rnd(Z, 8.f)));
                    if (Sd < 0.f && Z >= DeckZ - 2.f) Gone.Add(FVector2D(SmashX0 + 70.f * Rnd(Z, 1.f), SmashX1 - 10.f + 60.f * Rnd(Z, 4.f)));
                    if (Sd > 0.f && Z > 360.f && Z < 470.f) Gone.Add(FVector2D(300.f - 90.f * Rnd(Z, 5.f), 420.f + 110.f * Rnd(Z, 6.f)));
                    if (Rnd(Z, Sd * 3.f + 11.f) > .8f && Z > 330.f && Z < 560.f && !(Sd < 0.f && Z < StoveZ1)) { const float G0 = 40.f + 1100.f * Rnd(Z, 12.f + Sd); Gone.Add(FVector2D(G0, G0 + 60.f + 130.f * Rnd(Z, 13.f))); }   // a sprung plank here and there
                }
                Gone.Sort([](const FVector2D& A, const FVector2D& B) { return A.X < B.X; });
                float From = X0; bool bSn = Broken < 0;
                for (const FVector2D& Gp : Gone) { if (Gp.X > From) Strake(H, S, Sd, Z, Z + Wide - .3f, From, Gp.X, bWale ? 5.f : 0.f, C, bSn, true); From = FMath::Max(From, float(Gp.Y)); bSn = true; }
                Strake(H, S, Sd, Z, Z + Wide - .3f, From, X1, bWale ? 5.f : 0.f, C, bSn, Broken > 0);
            }
        }
        // her flat bottom and the keel under it
        const TArray<float>& Xs = Stations();
        for (int32 I = 0; I + 1 < Xs.Num(); ++I)
        {
            const float A = Xs[I], B = Xs[I + 1]; if (A < Xa + 40.f || B > Xb - (Broken > 0 ? 40.f : 0.f)) continue;
            const float Ha = ShipOuterHalf(A, Bottom(A) + .2f), Hb = ShipOuterHalf(B, Bottom(B) + .2f);
            const FVector P0 = H.P(A, -Ha, Bottom(A)), P1 = H.P(B, -Hb, Bottom(B)), P2 = H.P(B, Hb, Bottom(B)), P3 = H.P(A, Ha, Bottom(A));
            for (int32 K = 0; K < 16; ++K) { const double T0 = K / 16., T1 = (K + 1) / 16.; for (const float N : {-1.f, 1.f}) Quad4(S, FMath::Lerp(P0, P3, T0), FMath::Lerp(P1, P2, T0), FMath::Lerp(P1, P2, T1), FMath::Lerp(P0, P3, T1), H.D(FVector(0, 0, N)), A * H.S, B * H.S, K * 3, Under_); }
        }
        Beam(Guts, H.P(FMath::Max(Xa - 60.f, -1500.f), 0, -14.f), H.P(FMath::Min(Xb, 900.f), 0, -14.f), Up, 16.f * H.S, 15.f * H.S, Wale);
        // her frames, standing bare past the torn planking, some snapped short
        for (float X = Xa - (Broken < 0 ? 70.f : -20.f); X < FMath::Min(Xb + (Broken > 0 ? 70.f : 0.f), 1650.f); X += 58.f)
            for (const float Sd : {-1.f, 1.f})
            {
                const float Past = Broken < 0 ? (Xa + 90.f - X) : (X - Xb + 90.f); float TopZ_ = X < QuarterFore ? 715.f : 596.f; if (Past > 0.f) TopZ_ = FMath::Lerp(230.f, 640.f, Rnd(X, Sd));
                if (Broken < 0 && Sd < 0.f && X > SmashX0 && X < SmashX1) TopZ_ = DeckZ - 26.f;
                const float B = Bottom(X) + 4.f; constexpr int32 N = 9; FVector Last = FVector::ZeroVector; const int32 Id = NextPlank(); float Run = 0.f;   // (one timber: its pieces overlap a little, so they carry the same wood)
                for (int32 K = 0; K <= N; ++K)
                {
                    const float Z = FMath::Lerp(B, TopZ_, float(K) / N); const FVector P = H.P(X, Sd * FMath::Max(0.f, ShipOuterHalf(X, Z) - 16.f), Z);
                    if (K && !(Broken < 0 && Sd < 0.f && X > StoveX0 - 5.f && X < StoveX1 + 5.f && Z > StoveZ0 - 20.f && Z < StoveZ1 + 60.f)) Beam(Guts, Last, P + (P - Last) * .04f, H.D(FVector::ForwardVector), 9.f * H.S, 8.f * H.S, Rib, Id, Run);
                    if (K) Run += FVector::Dist(Last, P);
                    Last = P;
                }
            }
    };
    // a deck: planks run fore and aft, each broken off at its own length, on beams across her
    auto Decking = [&](const FHulk& H, float Z, float Xa, float Xb, int32 Broken, const FColor& Col)
    {
        constexpr float W = 20.f; const float Ends = Broken < 0 ? 78.f : 120.f;
        for (int32 K = -23; K < 23; ++K)
        {
            const float Y0 = K * W, Y1 = Y0 + W - .5f, Far = FMath::Max(FMath::Abs(Y0), FMath::Abs(Y1)); float A = Xa, B = Xb;
            while (B > A && ShipInnerHalf(B, Z) < Far - 8.f) B -= 6.f; while (A < B && ShipInnerHalf(A, Z) < Far - 8.f) A += 6.f; if (B - A < 40.f) continue;
            const float J = Ends * FMath::Square(Rnd(K, Z)); if (Broken < 0) A -= J; else if (Broken > 0) B += J;
            const float T = .82f + .32f * Rnd(K, Z + 1.f); const FColor C(uint8(FMath::Min(255.f, Col.R * T)), uint8(FMath::Min(255.f, Col.G * T)), uint8(FMath::Min(255.f, Col.B * T)), Col.A);
            Beam(Guts, H.P(A, (Y0 + Y1) * .5f, Z - 3.f), H.P(B, (Y0 + Y1) * .5f, Z - 3.f), H.D(Up), W * .5f * H.S - .3f, 3.f * H.S, C);
        }
        for (float X = Xa + 14.f; X < FMath::Min(Xb, 1600.f); X += 58.f) { const float Hw = ShipInnerHalf(X, Z - 14.f) - 4.f; if (Hw > 20.f) Beam(Guts, H.P(X, -Hw, Z - 15.f), H.P(X, Hw, Z - 15.f), H.D(Up), 8.f * H.S, 9.f * H.S, Rib); }
    };
    // what he stands on: one flat face each, under the planks' tops
    auto Floor = [&](const FHulk& H, float Z, float Xa)
    {
        const TArray<float>& Xs = Stations(); float A = Xa;
        for (const float X : Xs) { if (X <= A + 4.f) continue; const float Ha = ShipInnerHalf(A, Z) + 4.f, Hb = ShipInnerHalf(X, Z) + 4.f; Ghost.Face(H.P(A, -Ha, Z), H.P(X, -Hb, Z), H.P(X, Hb, Z), H.P(A, Ha, Z), H.D(Up), FColor::White); A = X; }
        const float He = ShipInnerHalf(Xa, Z); Ghost.Face(H.P(Xa, -He, Z), H.P(Xa, He, Z), H.P(Xa, He, Z - 18.f), H.P(Xa, -He, Z - 18.f), -H.D(FVector::ForwardVector), FColor::White);
    };

    // ---- the forward part, on the bank
    const FHulk& F = Fore();
    Planking(F, Hull, -300.f, BowX - .5f, -1);
    Decking(F, DeckZ, BreakX, 1735.f, -1, DeckP); Decking(F, LowerZ, LowerBreakX, 1640.f, -1, Inside);
    Floor(F, DeckZ, BreakX); Floor(F, LowerZ, LowerBreakX);
    Beam(Hull, F.P(1744.f, 0, 236.f), F.P(1762.f, 0, 700.f), F.D(FVector::ForwardVector), 13.f * F.S, 15.f * F.S, Wale);   // the stem
    // the waist's posts and cap rail; the rail sprung and gone in places
    for (const float Sd : {-1.f, 1.f})
    {
        auto Side_ = [&](float X, float Z) { return F.P(X, Sd * (ShipOuterHalf(X, Z) - 9.f), Z); };
        for (float X = -210.f; X < 1700.f; X += X < 1400.f ? 74.f : 48.f)
        {
            if (Sd < 0.f && X > SmashX0 - 10.f && X < SmashX1 + 20.f) continue;
            const bool bShort = Rnd(X, Sd + 21.f) > .84f || X < -150.f; Beam(Hull, Side_(X, DeckZ - 4.f), Side_(X, bShort ? DeckZ + 46.f : RailZ - 8.f), F.D(FVector::ForwardVector), 6.f * F.S, 6.f * F.S, Topside);
        }
        const TArray<float>& Xs = Stations();
        for (int32 I = 0; I + 1 < Xs.Num(); ++I)
        {
            const float A = Xs[I], B = Xs[I + 1]; if (A < -130.f || (Sd < 0.f && B > SmashX0 - 30.f && A < SmashX1 + 50.f) || (Sd > 0.f && A > 520.f && A < 690.f)) continue;
            Beam(Hull, Side_(A, RailZ - 4.f), Side_(B, RailZ - 4.f), F.D(Up), 13.f * F.S, 4.5f * F.S, Band);
        }
    }
    Beam(Hull, F.P(520.f, 352.f, DeckZ + 6.f), F.P(700.f, 418.f, RailZ - 6.f), F.D(Up), 12.f * F.S, 4.5f * F.S, Band);   // the north rail's missing length, one end down on the deck

    // ---- the mainmast across the tear: her heel driven through the deck, her head on the castle's broken embrasure
    {
        const FVector A(E5SparX0, E4Lane, E5SparZ0), B(E5SparX1, E4Lane, E5SparZ1), Dir = (B - A).GetSafeNormal(), Side = FVector::CrossProduct(Up, Dir).GetSafeNormal(), Lift = FVector::CrossProduct(Dir, Side).GetSafeNormal();
        // (its top runs along the line he walks, whatever its thickness there)
        const auto C = [&](float T, float Rr) { return FMath::Lerp(A, B, double(T)) - Lift * Rr; };
        Round(Walk, C(-.03f, 21.f), C(1.f, 36.f), 21.f, 36.f, Spar, true, true, 3.f);
        for (const float T : {.06f, .22f, .38f, .385f, .55f, .72f, .88f}) { const float Rr = FMath::Lerp(21.f, 36.f, T) + 1.6f; const FVector M = FMath::Lerp(A, B, double(T)) - Lift * (Rr - 1.f); TArray<FVector> P; for (int32 K = 0; K <= 20; ++K) { const float An = UE_TWO_PI * K / 20.f; P.Add(M + Side * (FMath::Cos(An) * Rr) + Lift * (FMath::Sin(An) * Rr)); } for (int32 K = 0; K < 4; ++K) { TArray<FVector> Q; for (const FVector& V : P) Q.Add(V + Dir * (K * 5.f)); ShipRope::Tube(Ropes, Q, 2.6f, 0.f, 6); } }   // rope wooldings round it
        // the shrouds and stays that came down with it, trailing over the gap
        for (int32 K = 0; K < 9; ++K)
        {
            const float T0 = .08f + .09f * K, Sd = K % 2 ? 1.f : -1.f; const FVector P = C(T0, 24.f) + Side * (Sd * 24.f);
            if (K % 3 == 0) Rope(Ropes, P, P + Dir * R.FRandRange(420.f, 700.f) , R.FRandRange(150.f, 320.f), 2.8f); else Rope(Ropes, P, P - Up * R.FRandRange(260.f, 620.f) + Dir * R.FRandRange(-60.f, 60.f), -14.f, 2.8f);
        }
        // its yard, hanging under it by one lift, a rag of the course on it
        const FVector Y0 = C(.46f, 30.f) - Up * 250.f - Side * 560.f, Y1 = C(.62f, 30.f) - Up * 520.f + Side * 420.f; Round(Guts, Y0, Y1, 13.f, 16.f, Spar, false, true, 8.f);
        Rope(Ropes, C(.5f, 34.f), FMath::Lerp(Y0, Y1, .42), 0.f, 3.2f); Rope(Ropes, C(.52f, 34.f), FMath::Lerp(Y0, Y1, .58), 0.f, 3.2f);
        const FVector Yd = Y1 - Y0;
        Canvas(Sail, 26, 22, [&](float U, float V) { const float Fold = (10.f + 26.f * V) * FMath::Sin(U * 21.f + 2.f * V) + 14.f * FMath::Sin(V * 6.f + U * 4.f); return Y0 + Yd * (.08 + .66 * U) - Up * (14.f + V * (300.f + 240.f * Noise(U * 5.f, 2.f))) + FVector::CrossProduct(Up, Yd).GetSafeNormal() * Fold; },
            [&](float U, float V) { return V < .5f + .5f * Noise(U * 13.f, 7.f) && Noise(U * 6.f + 3.f, V * 5.f) < .8f; }, FVector2D(700.f, 420.f));
        // the deck stove in round its heel: planks started up on end
        for (int32 K = 0; K < 16; ++K) { const float X = R.FRandRange(-60.f, 128.f), Y = (K % 2 ? 1.f : -1.f) * R.FRandRange(30.f, 46.f), Lean = R.FRandRange(18.f, 62.f); const FVector P = F.P(X, Y, DeckZ - 6.f), O = (F.D(FVector(R.FRandRange(-.8f, .8f), Y > 0 ? .8f : -.8f, 0.f)) * FMath::Cos(FMath::DegreesToRadians(Lean)) + Up * FMath::Sin(FMath::DegreesToRadians(Lean))); Beam(Guts, P, P + O * R.FRandRange(30.f, 85.f), F.D(FVector::ForwardVector), 9.f, 2.6f, Raw); }
        const FVector Sd = Side * E5SparHalf, D3 = Up * 30.f; Ghost.Face(A - Sd, B - Sd, B + Sd, A + Sd, Lift, FColor::White);
        Ghost.Face(A - Sd - D3, B - Sd - D3, B - Sd, A - Sd, -Side, FColor::White); Ghost.Face(A + Sd, B + Sd, B + Sd - D3, A + Sd - D3, Side, FColor::White); Ghost.Face(B - Sd, B + Sd, B + Sd - D3, B - Sd - D3, Dir, FColor::White);
    }

    // ---- the foremast: a stump, and the rest of it gone over the south side through the bulwark, its head in the sand
    const FVector St = F.P(ForeMastX, 0, DeckZ), StUp = F.D(Up);
    Round(Hull, St - StUp * 380.f, St + StUp * 235.f, 46.f, 43.f, Spar, false, true, 5.f);
    for (const float Z : {30.f, 150.f}) { TArray<FVector> P; for (int32 K = 0; K <= 24; ++K) { const float A = UE_TWO_PI * K / 24.f; P.Add(St + StUp * Z + F.D(FVector(FMath::Cos(A), FMath::Sin(A), 0.f)) * 47.f); } for (int32 K = 0; K < 5; ++K) { TArray<FVector> Q; for (const FVector& V : P) Q.Add(V + StUp * (K * 5.6f)); ShipRope::Tube(Ropes, Q, 3.f, 0.f, 6); } }
    const FVector Rail = F.P(925.f, -ShipOuterHalf(925.f, DeckZ) + 8.f, DeckZ) + Up * 36.f, Butt = F.P(520.f, -70.f, DeckZ) + Up * 44.f, FDir = (Rail - Butt).GetSafeNormal();
    FVector Head = Rail; { const FVector Fl = (FVector(FDir.X, FDir.Y, 0.f)).GetSafeNormal(); Head = Rail + Fl * 820.f; Head.Z = E5G + 6.f; }
    Round(Hull, Butt, Rail + FDir * 60.f, 40.f, 33.f, Spar, true, true, 9.f);               // (it broke again over her side)
    Round(Hull, Rail + FDir * 70.f - Up * 26.f, Head, 32.f, 20.f, Spar, true, false, 12.f);
    {
        // her yard, athwart it on the sand, the topsail still bent to it and half buried
        const FVector M = FMath::Lerp(Rail, Head, .72) + Up * 20.f, Ax = FVector(.93f, .3f, 0.f).GetSafeNormal(); Round(Hull, FVector(M.X, M.Y, E5G + 34.f) - Ax * 430.f, FVector(M.X, M.Y, E5G + 60.f) + Ax * 500.f, 12.f, 15.f, Spar, true, false, 15.f);
        const FVector Y0 = FVector(M.X, M.Y, E5G) + Ax * 60.f, Sw(.3f, -.93f, 0.f);
        Canvas(Sail, 40, 26, [&](float U, float V) { const FVector P = Y0 + Ax * (U * 430.f) + Sw * (V * 400.f + 30.f * FMath::Sin(U * 7.f)); const float Lump = 34.f * Fbm(P.X / 90.f, P.Y / 90.f) + 9.f * FMath::Sin((P.X + P.Y * .4f) / 17.f) * Noise(P.X / 60.f, P.Y / 60.f); return FVector(P.X, P.Y, E5G + FMath::Lerp(44.f, 0.f, FMath::SmoothStep(0.f, .3f, V)) + Lump - 8.f); },
            [&](float U, float V) { return Noise(U * 7.f, V * 6.f + 4.f) < .84f && V < .86f + .2f * Noise(U * 15.f, 1.f); }, FVector2D(430.f, 400.f));
    }
    // ---- the fore course, dragged across the deck and over the side: he climbs down it
    const FVector Edge = WreckSail();
    {
        const float Drop = Edge.Z - E5G; const FVector Back = F.D(FVector(-.35f, .94f, 0.f)), Un = F.D(Up);
        Canvas(Sail, 30, 64, [&](float U, float V)
            {
                const float S = V * (Drop + 520.f) - 380.f, Us = (U - .5f) * (S < 0.f ? 172.f + .35f * -S : 172.f + .06f * S), Rk = 5.f * FMath::Sin(U * 23.f + S / 130.f) + 2.5f * FMath::Sin(U * 47.f);   // (rucks running down it)
                if (S < 0.f) { const FVector P = Edge + Back * -S + FVector(Us, 0, 0); const float K = FMath::SmoothStep(0.f, 60.f, -S); return P + Un * (3.5f + FMath::Abs(Rk) * .7f + K * 16.f * Fbm(P.X / 60.f, P.Y / 60.f)); }
                const float Rr = 9.f, Ov = FMath::Min(S / (Rr * UE_HALF_PI), 1.f) * UE_HALF_PI; const FVector Lipp = FVector(Us, -Rr * FMath::Sin(Ov) - 3.f * FMath::Sin(Ov), -Rr * (1.f - FMath::Cos(Ov)) + 4.f);
                const float Dn = FMath::Max(0.f, S - Rr * UE_HALF_PI), Hang = FMath::Min(Dn, Drop - 6.f), Run = Dn - Hang;
                return Edge + Lipp + FVector(0, -Rk * .8f * FMath::Min(1.f, Dn / 60.f) - Run, -Hang + (Run > 0.f ? 4.f + FMath::Abs(Rk) : 0.f));
            },
            [&](float U, float V) { return V < .94f + .1f * Noise(U * 14.f, 5.f) && V > .02f + .16f * Noise(U * 9.f, 8.f) && !(FMath::Abs(U - .5f) > .36f && Noise(U * 9.f, V * 14.f) > .7f); }, FVector2D(180.f, Drop + 520.f));
        FChuckClimbable C; C.Foot = DesertWorld(FVector(Edge.X, Edge.Y - 28.f, E5G)); C.TopZ = DesertWorld(FVector(0, 0, Edge.Z)).Z; C.Out = -FVector::RightVector; C.HalfWidth = 55.f; C.Lip = DesertWorld(Edge);
        AddChuckClimbable(C); ++E5Climbs;
    }
    // ropes over her sides, a tangle of rigging by the stump, the forestay's end off the bowsprit
    for (int32 K = 0; K < 12; ++K)
    {
        const float X = 60.f + K * 128.f, Sd = K % 3 == 1 ? -1.f : 1.f; if (Sd < 0.f && X > SmashX0 - 60.f && X < SmashX1 + 60.f) continue;
        const float O = ShipOuterHalf(X, RailZ); const FVector P = F.P(X, Sd * (O + 6.f), RailZ), In = F.P(X - 40.f, Sd * (O - 130.f), DeckZ + 2.f); Rope(Ropes, In, P, -8.f, 2.8f);
        const float Hang = R.FRandRange(160.f, 420.f); Rope(Ropes, P, FVector(P.X + R.FRandRange(-30.f, 30.f), P.Y + Sd * 10.f, FMath::Max(P.Z - Hang, X > 330.f ? E5G + 12.f : 500.f)), -5.f, 2.8f);
    }
    for (int32 K = 0; K < 8; ++K) { const float A = K * .8f; Rope(Ropes, St + StUp * R.FRandRange(120.f, 225.f) + F.D(FVector(FMath::Cos(A), FMath::Sin(A), 0)) * 46.f, F.P(ForeMastX + FMath::Cos(A) * R.FRandRange(60.f, 190.f), FMath::Sin(A) * R.FRandRange(60.f, 220.f), DeckZ + 2.f), R.FRandRange(10.f, 40.f), 2.8f); }
    // the bowsprit, snapped at the cap: the outer end hanging from its stays, its point in the sand
    {
        const FVector A = F.P(1500.f, 0, DeckZ - 8.f), Dn = F.D(FVector(820.f, 0, 322.f).GetSafeNormal()), B = A + Dn * 800.f; Round(Hull, A, B, 36.f, 30.f, Spar, false, true, 17.f);
        const FVector Tip(B.X + 330.f, B.Y - 90.f, E5G + 40.f), Hn = B + FVector(60.f, -14.f, -70.f); Round(Hull, Hn, Tip, 26.f, 15.f, Spar, true, false, 19.f);
        Rope(Ropes, B - Dn * 40.f, Hn + (Tip - Hn) * .2, 20.f, 3.2f); Rope(Ropes, F.P(1735.f, 30.f, 420.f), B - Dn * 90.f, 34.f, 3.2f); Rope(Ropes, F.P(1735.f, -30.f, 420.f), B - Dn * 90.f, 60.f, 3.2f);
    }
    // the hatch and its grating; a gun run down against the south bulwark, one on its side to the north; barrels gone the same way
    for (int32 K = 0; K < 9; ++K) Beam(Guts, F.P(640.f + K * 20.f, -75.f, DeckZ + .6f), F.P(640.f + K * 20.f, 75.f, DeckZ + .6f), F.D(Up), 5.f, 1.4f, Rib);
    for (int32 K = 0; K < 8; ++K) Beam(Guts, F.P(630.f, -70.f + K * 20.f, DeckZ + .9f), F.P(810.f, -70.f + K * 20.f, DeckZ + .9f), F.D(Up), 5.f, 1.4f, Rib);
    auto Gun = [&](const FVector& At, const FVector& Along, const FVector& Uph)
    {
        const FVector Sd = FVector::CrossProduct(Uph, Along).GetSafeNormal(); Beam(Hull, At - Along * 55.f + Uph * 22.f, At + Along * 45.f + Uph * 22.f, Uph, 32.f, 13.f, Topside);
        for (const float Xw : {-38.f, 32.f}) for (const float S : {-1.f, 1.f}) Round(Hull, At + Along * Xw + Uph * 13.f + Sd * (S * 34.f), At + Along * Xw + Uph * 13.f + Sd * (S * 43.f), 13.f, 13.f, Wale, false, false, 1.f);
        const FVector2D Prof[] = {{0, 0}, {13, 0}, {15, -8}, {12.5f, -14}, {15, -80}, {19, -150}, {21, -172}, {12, -180}, {6, -190}, {0, -192}};
        FMapSurf G; G.LatheSmooth(FVector::ZeroVector, Prof, 16, IronC, 3); const FQuat Q = FRotationMatrix::MakeFromZX(Along, Uph).ToQuat(); const int32 Base = Iron.V.Num();
        for (int32 I = 0; I < G.V.Num(); ++I) Iron.Vert(At + Along * 105.f + Uph * 50.f + Q.RotateVector(G.V[I]), Q.RotateVector(G.N[I]), G.UV[I], G.C[I]); for (const int32 T : G.T) Iron.T.Add(Base + T);
    };
    Gun(F.P(300.f, -355.f, DeckZ), F.D(FVector(.35f, -.94f, 0.f)), F.D(Up)); Gun(F.P(820.f, 330.f, DeckZ) + F.D(Up) * 34.f, F.D(FVector(.8f, .6f, 0.f)), F.D(FVector(.5f, -.7f, .5f).GetSafeNormal()));
    int32 Casks = 0; auto Cask = [&](const FVector& At, const FVector& Ax, bool bSolid) { PlaceDockBarrel(this, RootComponent, At, Ax, 47.f * Casks++, 1.f, bSolid); };   // (2026-12-27: the dock's own barrels)
    Cask(F.P(150.f, -395.f, DeckZ + 21.f), F.D(FVector::ForwardVector), true); Cask(F.P(225.f, -398.f, DeckZ + 21.f), F.D(FVector(.96f, .28f, 0)), true); Cask(F.P(1420.f, -190.f, DeckZ + 21.f), F.D(FVector(.7f, .7f, 0)), true);
    // between decks: her stores slid to the low side
    for (int32 K = 0; K < 9; ++K) { const float X = -120.f + K * 105.f, Y = -ShipInnerHalf(X, LowerZ + 30.f) + 42.f + 36.f * (K % 2); if (K % 3 == 2) Cask(F.P(X, Y, LowerZ + 30.f), F.D(Up), true); else Cask(F.P(X, Y, LowerZ + 21.f), F.D(FVector(.94f, .34f * (K % 2 ? 1 : -1), 0)), true); }
    for (int32 K = 0; K < 5; ++K) { const FVector P = F.P(60.f + K * 170.f, 210.f + 60.f * (K % 2), LowerZ + 19.f), Ax = F.D(FVector(.97f, .24f * (K % 2 ? 1 : -1), 0)); Beam(Hull, P - Ax * 32.f, P + Ax * 32.f, F.D(Up), 30.f, 28.f, Topside); }
    // what broke off her on the sand: strakes, a rib, casks, the anchor on its cable
    for (int32 K = 0; K < 34; ++K)
    {
        const float Sd = K % 2 ? 1.f : -1.f, X = R.FRandRange(110960.f, 113400.f), Y = E4Lane + Sd * R.FRandRange(660.f, 1500.f); if (Y < 60.f || (Sd < 0.f && FMath::Abs(X - Edge.X) < 260.f && Y > 700.f) || (X > 110850.f && X < 111260.f && Sd < 0.f)) continue;
        const float A = R.FRandRange(0.f, UE_PI), L = R.FRandRange(50.f, 230.f); const FVector Ax(FMath::Cos(A), FMath::Sin(A), R.FRandRange(-.1f, .16f)), P(X, Y, E5G + WreckBerm(X, Y) + R.FRandRange(3.f, 12.f)); Beam(Guts, P - Ax * L * .5f, P + Ax * L * .5f, Up, R.FRandRange(8.f, 16.f), 3.4f, K % 4 ? Topside : Raw);
    }
    Cask(FVector(112350.f, 780.f, E5G + 24.f), FVector(.8f, .6f, .1f).GetSafeNormal(), true); Cask(FVector(112900.f, 2650.f, E5G + 20.f), FVector(.3f, .95f, -.1f).GetSafeNormal(), true); Cask(FVector(111900.f, 2760.f, E5G + 30.f), Up, true);
    {
        const FVector O(112560.f, 2560.f, E5G + 26.f), Ax = FVector(.86f, .42f, .2f).GetSafeNormal(), Sd = FVector::CrossProduct(Up, Ax).GetSafeNormal(), Uz = FVector::CrossProduct(Ax, Sd); const FColor Rust(98, 58, 38, 0); FVector Last;
        auto Bar = [&](const FVector& A, const FVector& B, float W) { const FVector X = (B - A).GetSafeNormal(), Yy = FVector::CrossProduct(FMath::Abs(X.Z) > .9f ? FVector::ForwardVector : Up, X).GetSafeNormal() * W, Zz = FVector::CrossProduct(X, Yy).GetSafeNormal() * W; for (const float S : {-1.f, 1.f}) { Iron.Face(A + Yy * S - Zz, B + Yy * S - Zz, B + Yy * S + Zz, A + Yy * S + Zz, Yy.GetSafeNormal() * S, Rust); Iron.Face(A + Zz * S - Yy, B + Zz * S - Yy, B + Zz * S + Yy, A + Zz * S + Yy, Zz.GetSafeNormal() * S, Rust); } };
        Bar(O - Ax * 130.f, O + Ax * 130.f, 9.f); Beam(Hull, O - Ax * 112.f - Uz * 110.f, O - Ax * 112.f + Uz * 110.f, Ax, 13.f, 13.f, Topside);
        for (int32 K = 0; K <= 12; ++K) { const float T = (K / 12.f - .5f) * 2.f; const FVector P = O + Ax * (130.f - 46.f * T * T) + Sd * (T * 104.f); if (K) Bar(Last, P, 8.f); Last = P; }
        for (const float S : {-1.f, 1.f}) { const FVector P = O + Ax * 92.f + Sd * (S * 92.f); Iron.Face(P + Uz * 24.f, P - Uz * 24.f, P - Ax * 40.f + Sd * S * 14.f, P + Uz * 24.f, Uz * 0.f + Sd * -S, Rust); Iron.Face(P + Uz * 24.f, P - Uz * 24.f, P - Ax * 40.f + Sd * S * 14.f, P + Uz * 24.f, Sd * S, Rust); }
        Rope(Ropes, F.P(1560.f, ShipOuterHalf(1560.f, 540.f) + 3.f, 540.f), O - Ax * 134.f, 60.f, 5.f);
    }

    // ---- her stern, over the edge in the Astral (nothing to stand on)
    const FHulk& A = Aft(); FMapSurf Far;
    Planking(A, Far, SternX + 1.f, -420.f, 1);
    Decking(A, DeckZ, -900.f, -470.f, 1, DeckP); Decking(A, QuarterZ, SternX + 6.f, -905.f, 0, DeckP); Decking(A, LowerZ, SternX + 6.f, -510.f, 1, Inside);
    for (float Z = Bottom(SternX) + 4.f; Z < 790.f; Z += 20.f)   // the transom's planks, and the wall under the quarterdeck's break
    {
        const float W = ShipOuterHalf(SternX + 1.f, FMath::Min(Z + 10.f, RailZ)) * (Z > RailZ ? .96f : 1.f); const bool bLights = Z > 420.f && Z < 530.f;
        if (!bLights) Beam(Far, A.P(SternX - 2.f, -W, Z + 10.f), A.P(SternX - 2.f, W, Z + 10.f), A.D(FVector::ForwardVector), 9.9f * A.S, 5.f * A.S, Z > 400.f ? Band : Z < 285.f ? Under_ : Topside);
        if (Z > DeckZ && Z < QuarterZ - 8.f) for (const float S : {-1.f, 1.f}) Beam(Far, A.P(-900.f, S * 50.f, Z + 10.f), A.P(-900.f, S * (ShipInnerHalf(-900.f, Z) - 2.f), Z + 10.f), A.D(FVector::ForwardVector), 9.9f * A.S, 4.f * A.S, Topside);
    }
    for (int32 K = -3; K <= 3; ++K)   // the cabin's stern lights: seven, leaded, some of the glass out
    {
        const float Y = K * 82.f; for (const float S : {-1.f, 1.f}) Beam(Far, A.P(SternX - 6.f, Y + S * 36.f, 418.f), A.P(SternX - 6.f, Y + S * 36.f, 548.f), A.D(FVector::ForwardVector), 6.f * A.S, 8.f * A.S, Band);
        if (K != -1 && K != 2) Iron.Face(A.P(SternX, Y - 33.f, 424.f), A.P(SternX, Y + 33.f, 424.f), A.P(SternX, Y + 33.f, 544.f), A.P(SternX, Y - 33.f, 544.f), -A.D(FVector::ForwardVector), Glass);
        for (int32 J = 1; J < 4; ++J) Beam(Far, A.P(SternX - 3.f, Y - 33.f, 424.f + J * 30.f), A.P(SternX - 3.f, Y + 33.f, 424.f + J * 30.f), A.D(FVector::ForwardVector), 1.6f, 2.f, Wale); Beam(Far, A.P(SternX - 3.f, Y, 424.f), A.P(SternX - 3.f, Y, 544.f), A.D(FVector::ForwardVector), 1.6f, 2.f, Wale);
    }
    for (const float Z : {412.f, 552.f, 796.f}) Beam(Far, A.P(SternX - 10.f, -ShipOuterHalf(SternX + 1.f, 560.f) - 8.f, Z), A.P(SternX - 10.f, ShipOuterHalf(SternX + 1.f, 560.f) + 8.f, Z), A.D(Up), 13.f * A.S, 6.f * A.S, Wale);
    Beam(Far, A.P(SternX - 34.f, 0, 40.f), A.P(SternX - 24.f, 0, 420.f), A.D(FVector::ForwardVector), 6.f * A.S, 27.f * A.S, Wale);   // the rudder
    for (const float Sd : {-1.f, 1.f}) for (float X = SternX + 20.f; X < -500.f; X += 74.f)
    {
        const bool bQ = X < QuarterFore; const float Z0 = bQ ? 716.f : DeckZ, Z1 = bQ ? QuarterRailZ : RailZ; if (Rnd(X, Sd + 31.f) > .86f) continue; auto Pp = [&](float Xx, float Z) { return A.P(Xx, Sd * (ShipOuterHalf(Xx, FMath::Min(Z, 720.f)) - 9.f), Z); };
        Beam(Far, Pp(X, Z0), Pp(X, Z1), A.D(FVector::ForwardVector), 9.f, 9.f, Topside); if (X + 74.f < (bQ ? QuarterFore : -500.f)) Beam(Far, Pp(X, Z1), Pp(X + 74.f, Z1), A.D(Up), 19.f, 6.5f, Band);
    }
    Round(Far, A.P(-1000.f, 40.f, DeckZ), A.P(-700.f, 90.f, 1050.f), 20.f, 14.f, Spar, false, true, 23.f);   // the mizzen's stump, leaning
    for (int32 K = 0; K < 7; ++K) { const FVector P = A.P(-470.f - 60.f * K, (K % 2 ? 1.f : -1.f) * 440.f, 600.f); Rope(Ropes, P, P + FVector(R.FRandRange(-90.f, 90.f), R.FRandRange(-90.f, 90.f), -R.FRandRange(200.f, 700.f)), -20.f, 3.f); }

    // ---- between the two, adrift: strakes, frames, casks
    for (int32 K = 0; K < 74; ++K)
    {
        const FVector P(R.FRandRange(107500.f, 110500.f), R.FRandRange(-2700.f, 3300.f), R.FRandRange(-500.f, 1250.f)); if (FMath::Abs(P.Y - E4Lane) < 760.f && P.Z > 500.f) continue;
        const FVector Ax = R.GetUnitVector(); if (K % 9 == 4) { Cask(P, Ax, false); continue; }
        const float L = R.FRandRange(60.f, 330.f); Beam(Far, P - Ax * L * .5f, P + Ax * L * .5f, R.GetUnitVector(), K % 5 ? R.FRandRange(9.f, 16.f) : 13.f, K % 5 ? 4.f : 12.f, K % 5 ? (K % 3 ? Topside : Under_) : Rib);
    }

    // the oil slick where her world meets this one: all round her at the sand's height, and round the stern's torn end
    {
        TArray<FVector> L; const TArray<float>& Xs = Stations(); constexpr float Z = 268.f;
        for (const float X : Xs) if (X > -240.f) L.Add(F.P(X, ShipOuterHalf(X, Z) + 7.f, Z)); for (int32 I = Xs.Num() - 1; I >= 0; --I) if (Xs[I] > -240.f) L.Add(F.P(Xs[I], -ShipOuterHalf(Xs[I], Z) - 7.f, Z));
        VeilLine(5, L, 150.f, true); L.Reset();
        for (float X = -760.f; X < -500.f; X += 50.f) L.Add(A.P(X, ShipOuterHalf(X, 300.f) + 7.f, 300.f)); for (float Y = 300.f; Y >= -300.f; Y -= 60.f) L.Add(A.P(-500.f, Y, 300.f)); for (float X = -510.f; X > -770.f; X -= 50.f) L.Add(A.P(X, -ShipOuterHalf(X, 300.f) - 7.f, 300.f));
        VeilLine(5, L, 200.f, false);
    }

    Emit(TEXT("E5Hull"), Hull, TEXT("M_DesertWreck"), true, true); Emit(TEXT("E5Timbers"), Guts, TEXT("M_DesertWreck"), false, true); Emit(TEXT("E5Mast"), Walk, TEXT("M_DesertWreck"), false, true); Emit(TEXT("E5Stern"), Far, TEXT("M_DesertWreck"), false, true);
    Emit(TEXT("E5Sails"), Sail, TEXT("M_DesertSail"), false, true); Emit(TEXT("E5Guns"), Iron, TEXT("M_DesertPaint"), false, true);
    FMapSurf Rp; Rp.V = Ropes.V; Rp.N = Ropes.N; Rp.T = Ropes.T; Rp.UV = Ropes.UV; Rp.Tan = Ropes.Tan; Rp.C.Init(FColor::White, Ropes.V.Num()); Emit(TEXT("E5Rigging"), Rp, TEXT("/Game/Art/Materials/M_Rope.M_Rope"), false, true);
    if (UProceduralMeshComponent* H = Emit(TEXT("E5Decks"), Ghost, TEXT("M_DesertWreck"), true, false)) H->SetVisibility(false);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_WRECK hull=%d timbers=%d stern=%d ropes=%d sail_edge=%s hole=%s"), Hull.T.Num() / 3, Guts.T.Num() / 3, Far.T.Num() / 3, Ropes.T.Num() / 3, *Edge.ToString(), *F.P(1050.f, -ShipOuterHalf(1050.f, LowerZ), LowerZ).ToString());
}

// (2026-12-27, DesertMend.cpp) The same ship whole, in the pieces she comes back together from: her own lines and planking, afloat (the
// waterline at Z 0, her bow to +X, at S of her size). Wood: a mesh for each piece. Sails: each hung from its yard at SailAt (its own frame).
namespace Desert
{
    void MendShip(float S, TArray<FMapSurf>& Wood, TArray<FMapSurf>& Sails, TArray<FVector>& SailAt)
    {
        using namespace Ship; const FHulk H{FVector::ZeroVector, FVector(75.f, 0.f, WaterZ), FQuat::Identity, S}; const FVector Up = FVector::UpVector;
        const float Cut[] = {SternX + 2.f, -1190.f, -780.f, -360.f, 60.f, 480.f, 900.f, 1330.f, BowX - .5f}; constexpr int32 Ns = UE_ARRAY_COUNT(Cut) - 1; Wood.SetNum(Ns * 5 + 3);
        constexpr float Wide = 22.f;
        for (int32 G = 0; G < Ns; ++G)
        {
            const float A = Cut[G], B = Cut[G + 1];
            for (int32 Sd = 0; Sd < 2; ++Sd) for (float Z = 0.f; Z < QuarterTopZ; Z += Wide)
            {
                float X1 = B; if (Z >= WaistTopZ - 4.f) X1 = FMath::Min(X1, QuarterFore); const float Mid = Z + Wide * .5f, K = .86f + .28f * Rnd(Z + 9.f, float(Sd)); const bool bWale = FMath::Abs(Mid - (LowerZ - 20.f)) < 12.f || FMath::Abs(Mid - (DeckZ + 6.f)) < 12.f;
                FColor C = bWale ? Wale : Mid < 285.f ? Under_ : Mid > DeckZ - 40.f ? Band : Topside; C = FColor(uint8(FMath::Min(255.f, C.R * K)), uint8(FMath::Min(255.f, C.G * K)), uint8(FMath::Min(255.f, C.B * K)), 82);
                Strake(H, Wood[G * 5 + Sd + (Mid > 330.f ? 2 : 0)], Sd ? 1.f : -1.f, Z, Z + Wide - .3f, A, X1, bWale ? 5.f : 0.f, C, false, false);
            }
            FMapSurf& D = Wood[G * 5 + 4]; auto Deck = [&](float Z, float Xa, float Xb)   // the deck's planks, and the beams under them
            {
                for (int32 K = -23; K < 23; ++K)
                {
                    const float Y0 = K * 20.f, Y1 = Y0 + 19.5f, Far = FMath::Max(FMath::Abs(Y0), FMath::Abs(Y1)); float P = Xa, Q = Xb; while (Q > P && ShipInnerHalf(Q, Z) < Far - 8.f) Q -= 6.f; while (P < Q && ShipInnerHalf(P, Z) < Far - 8.f) P += 6.f; if (Q - P < 20.f) continue;
                    const float T = .84f + .28f * Rnd(K, Z + G); Beam(D, H.P(P, (Y0 + Y1) * .5f, Z - 3.f), H.P(Q, (Y0 + Y1) * .5f, Z - 3.f), Up, 9.7f * S, 3.f * S, FColor(uint8(DeckP.R * T), uint8(DeckP.G * T), uint8(DeckP.B * T), DeckP.A));
                }
                for (float X = Xa + 20.f; X < Xb; X += 90.f) { const float Hw = ShipInnerHalf(X, Z - 14.f) - 4.f; if (Hw > 20.f) Beam(D, H.P(X, -Hw, Z - 15.f), H.P(X, Hw, Z - 15.f), Up, 8.f * S, 9.f * S, Rib); }
            };
            if (A < QuarterFore) Deck(QuarterZ, A, FMath::Min(B, QuarterFore)); if (B > QuarterFore) Deck(DeckZ, FMath::Max(A, QuarterFore), FMath::Min(B, 1700.f));
            for (const float Sd : {-1.f, 1.f})   // her rail
            {
                auto Side_ = [&](float X, float Z) { return H.P(X, Sd * (ShipOuterHalf(X, Z) - 9.f), Z); }; FMapSurf& R = Wood[G * 5 + (Sd > 0.f ? 3 : 2)];
                for (float X = A + 20.f; X < FMath::Min(B, 1700.f); X += 74.f) { const bool bQ = X < QuarterFore; Beam(R, Side_(X, (bQ ? QuarterTopZ : DeckZ) - 4.f), Side_(X, (bQ ? QuarterRailZ : RailZ) - 8.f), FVector::ForwardVector, 6.f * S, 6.f * S, Topside); }
                for (float X = A; X < B - 1.f; X += 60.f) { const float Xe = FMath::Min(X + 60.f, B), Rz = X < QuarterFore ? QuarterRailZ : RailZ; Beam(R, Side_(X, Rz - 4.f), Side_(Xe, Rz - 4.f), Up, 13.f * S, 4.5f * S, Band); }
            }
        }
        // the transom, the break of the quarterdeck, and the stem
        for (float Z = 130.f; Z < QuarterRailZ - 12.f; Z += Wide) { const float Hw = ShipOuterHalf(SternX + 3.f, Z + 10.f); if (Hw > 10.f) Beam(Wood[0], H.P(SternX + 3.f, -Hw, Z + 11.f), H.P(SternX + 3.f, Hw, Z + 11.f), Up, 6.f * S, 10.8f * S, Z > DeckZ ? Band : Topside); }
        for (float Z = DeckZ; Z < QuarterZ - 8.f; Z += Wide) { const float Hw = ShipInnerHalf(QuarterFore, Z + 10.f); Beam(Wood[9], H.P(QuarterFore, -Hw, Z + 11.f), H.P(QuarterFore, Hw, Z + 11.f), Up, 5.f * S, 10.8f * S, Inside); }
        Beam(Wood[(Ns - 1) * 5 + 1], H.P(1744.f, 0, 236.f), H.P(1762.f, 0, 700.f), FVector::ForwardVector, 13.f * S, 15.f * S, Wale);
        // her masts with their yards and shrouds, and the bowsprit
        const float Mx[2] = {MainMastX, ForeMastX}, Top[2] = {2420.f, 2230.f}, Yd[2][2] = {{1530.f, 2260.f}, {1430.f, 2080.f}}, Foot[2][2] = {{800.f, 1590.f}, {790.f, 1490.f}}, Half[2][2] = {{620.f, 430.f}, {560.f, 390.f}};
        for (int32 M = 0; M < 2; ++M)
        {
            FMapSurf& W = Wood[Ns * 5 + M]; Round(W, H.P(Mx[M], 0, DeckZ - 60.f), H.P(Mx[M], 0, Top[M]), MastR * S, 13.f * S, Spar, false, false, 3.f + M); Round(W, H.P(Mx[M], 0, Yd[M][0] + 60.f), H.P(Mx[M], 0, Yd[M][0] + 72.f), 120.f * S, 120.f * S, Rib, false, false, 8.f);
            for (int32 K = 0; K < 2; ++K)
            {
                const FVector C = H.P(Mx[M] + 44.f, 0, Yd[M][K]); const float Hf = Half[M][K] * S; for (const float Sd : {-1.f, 1.f}) Round(W, C, C + FVector(0, Sd * Hf, 0), 15.f * S, 7.f * S, Spar, false, false, 5.f + K);
                const float Drop = (Yd[M][K] - Foot[M][K]) * S, Wf = K ? 1.35f : 1.05f; FMapSurf& Sl = Sails.AddDefaulted_GetRef(); SailAt.Add(C + FVector(14.f * S, 0, -10.f * S));
                Canvas(Sl, 22, 18, [&](float U, float V) { const float Q = 2.f * U - 1.f; return FVector((40.f + 190.f * FMath::Sin(PI * FMath::Clamp(V * .92f + .04f, 0.f, 1.f))) * S * (1.f - .55f * Q * Q) * FMath::Min(1.f, .2f + V * 3.f), Q * Hf * .94f * FMath::Lerp(1.f, Wf, V), -V * Drop + 60.f * S * V * V * (1.f - Q * Q)); }, [](float, float) { return true; }, FVector2D(Hf * 2.f, Drop));
            }
            for (const float Sd : {-1.f, 1.f}) for (int32 K = 0; K < 5; ++K) { const float X = Mx[M] - 90.f + 45.f * K; Round(W, H.P(X, Sd * (ShipOuterHalf(X, RailZ) + 6.f), RailZ), H.P(Mx[M], Sd * 60.f, Yd[M][0] + 60.f), 2.6f * S, 2.6f * S, Wale, false, false, 1.f); if (K < 3) Round(W, H.P(Mx[M] - 40.f + 40.f * K, Sd * 116.f, Yd[M][0] + 72.f), H.P(Mx[M], 0, Top[M] - 60.f), 2.2f * S, 2.2f * S, Wale, false, false, 1.f); }
        }
        FMapSurf& Bw = Wood[Ns * 5 + 2]; const FVector Bs = H.P(1500.f, 0, DeckZ - 8.f), Be = Bs + FVector(1050.f, 0, 410.f) * S; Round(Bw, Bs, Be, 27.f * S, 13.f * S, Spar, false, false, 7.f);
        Round(Bw, Be, H.P(ForeMastX, 0, Top[1] - 40.f), 3.f * S, 3.f * S, Wale, false, false, 1.f); Round(Bw, FMath::Lerp(Bs, Be, .6), H.P(ForeMastX, 0, Yd[1][0] + 60.f), 3.f * S, 3.f * S, Wale, false, false, 1.f); Round(Bw, H.P(ForeMastX, 0, Yd[1][0] + 60.f), H.P(MainMastX, 0, Yd[0][1]), 2.6f * S, 2.6f * S, Wale, false, false, 1.f);
    }
}
