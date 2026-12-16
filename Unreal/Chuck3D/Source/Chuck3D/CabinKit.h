#pragma once
#include "CoreMinimal.h"
#include "FeyMesh.h"

// The cabin's builders (Claude, 2026-12-13; docs/regions/CABIN.md): M_CabinSurface's kinds and colours, boards, walls with
// openings, round bars, stuffed shapes. UVs are metres with V along the grain.
//
// THE CABIN'S FRAME, used by every Cabin*.cpp: X from the closed-room side to the old boardwalk side as seen from the front,
// Y from the front to the rear, Z up from the porch deck, centimetres. It is the mirror of the engine's hand, so a surface is
// built in it and turned over as it is emitted (CabinKit::Turn); CabinWorld() and CabinLocal() carry points across.
// (2026-12-14, the user: "just a little too small ... a little longer and a little wider while still being within the dimension
// proportions", "not quite enough floor space") The house, its porches and steps are built to the measured plan and then grown
// by Grow as they are emitted (2026-12-15, the user: "slightly increase the cabin size": 12% then 17%; then, "Looking at the human npcs I can tell the cabin is still a bit too small so make the cabin a bit bigger overall": 26%, and 12% taller over the porch floor): longer and wider about the plan's middle, everything above the floor taller (Rise), what is under it unchanged; the ground, the yard and the woods
// are drawn after it over 7 m, so the old fir (and the city's tear) stay where they were. Every point that leaves the cabin's
// frame goes through it (CabinKit::Turn, CabinWorld, the lamps, sounds and props); CabinLocal undoes it (Shrink).
namespace CabinGrow
{
    constexpr float Scale = 1.26f, Rise = 1.12f, X0 = -80.f, X1 = 690.f, Y0 = -120.f, Y1 = 1180.f, Band = 700.f;
    const FVector2D Mid(305.f, 530.f);
    inline FVector2D Shift(const FVector2D& P)
    {
        const float Dx = FMath::Max3(X0 - static_cast<float>(P.X), 0.f, static_cast<float>(P.X) - X1), Dy = FMath::Max3(Y0 - static_cast<float>(P.Y), 0.f, static_cast<float>(P.Y) - Y1);
        const float T = FMath::Clamp(FMath::Sqrt(Dx * Dx + Dy * Dy) / Band, 0.f, 1.f), W = 1.f - T * T * (3.f - 2.f * T);
        return (P - Mid) * ((Scale - 1.f) * W);
    }
    // how much taller over the porch floor at a plan point: Rise in the house, nothing out in the woods (the same band as Shift)
    inline float Up(const FVector2D& P)
    {
        const float Dx = FMath::Max3(X0 - static_cast<float>(P.X), 0.f, static_cast<float>(P.X) - X1), Dy = FMath::Max3(Y0 - static_cast<float>(P.Y), 0.f, static_cast<float>(P.Y) - Y1);
        const float T = FMath::Clamp(FMath::Sqrt(Dx * Dx + Dy * Dy) / Band, 0.f, 1.f); return 1.f + (Rise - 1.f) * (1.f - T * T * (3.f - 2.f * T));
    }
    inline FVector Grow(const FVector& P) { const FVector2D D = Shift(FVector2D(P.X, P.Y)); return FVector(P.X + D.X, P.Y + D.Y, P.Z > 0.f ? P.Z * Up(FVector2D(P.X, P.Y)) : P.Z); }
    inline FVector Shrink(const FVector& P)
    {
        FVector2D Q(P.X, P.Y); for (int32 I = 0; I < 8; ++I) Q = FVector2D(P.X, P.Y) - Shift(Q);
        return FVector(Q.X, Q.Y, P.Z > 0.f ? P.Z / Up(Q) : P.Z);
    }
}

namespace CabinKit
{
    enum ECabinKind : uint8 { KSiding, KWood, KPanel, KPly, KTile, KCarpet, KFloor, KCounter, KPaint, KCloth, KGlow, KShingle, KQuilt, KMetal, KTurf };
    inline FColor CK(ECabinKind Kind, float R, float G, float B)
    {
        auto C = [](float V) { return uint8(FMath::Clamp(V, 0.f, 1.f) * 255.f + .5f); };
        return FColor(C(R), C(G), C(B), uint8(10 + 17 * Kind));
    }
    inline float Hash(const FVector& P) { return static_cast<float>(FMath::Frac(FMath::Abs(FMath::Sin(P.X * 12.9898 + P.Y * 78.233 + P.Z * 37.719) * 43758.5453))); }

    // A four-cornered face toward Nn, its UVs along Ua and Va (metres, plus an offset).
    inline void Face(FMapSurf& S, const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Nn, const FColor& Col, const FVector& Ua, const FVector& Va, const FVector2D& Off = FVector2D::ZeroVector)
    {
        const FVector N = Nn.GetSafeNormal();
        auto V = [&](const FVector& P) { const int32 I = S.Vert(P, N, FVector2D(FVector::DotProduct(P, Ua), FVector::DotProduct(P, Va)) / 100. + Off, Col); S.Tan[I] = FProcMeshTangent(Ua, false); return I; };
        const int32 I0 = V(A), I1 = V(B), I2 = V(C), I3 = V(D);
        S.TriFacing(I0, I1, I2, N); S.TriFacing(I0, I2, I3, N);
    }
    // A bar from A to B, W wide and H deep (H along Up), all six faces, the grain along it.
    inline void Bar(FMapSurf& S, const FVector& A, const FVector& B, float W, float H, const FColor& Col, const FVector& Up = FVector::UpVector)
    {
        const FVector D = B - A; const float L = static_cast<float>(D.Size()); if (L < .05f) return;
        const FVector X = D / L; FVector Z = (Up - X * FVector::DotProduct(Up, X)).GetSafeNormal(); if (Z.IsNearlyZero()) Z = (FVector::ForwardVector - X * X.X).GetSafeNormal();
        const FVector Y = FVector::CrossProduct(Z, X), C = (A + B) * .5f; const float h = Hash(C); const FVector2D Off(h * 7.f, FMath::Frac(h * 13.7f) * 9.f);
        auto P = [&](float U, float V, float T) { return C + X * (U * L * .5f) + Y * (V * W * .5f) + Z * (T * H * .5f); };
        Face(S, P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z, Col, Y, X, Off); Face(S, P(-1, -1, -1), P(1, -1, -1), P(1, 1, -1), P(-1, 1, -1), -Z, Col, Y, X, Off);
        Face(S, P(-1, 1, -1), P(1, 1, -1), P(1, 1, 1), P(-1, 1, 1), Y, Col, Z, X, Off); Face(S, P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1), -Y, Col, Z, X, Off);
        Face(S, P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), P(1, -1, 1), X, Col, Y, Z, Off); Face(S, P(-1, -1, -1), P(-1, 1, -1), P(-1, 1, 1), P(-1, -1, 1), -X, Col, Y, Z, Off);
    }
    // An upright box from corner to corner; Grain: which axis its grain runs along (0 X, 1 Y, 2 Z).
    inline void Box(FMapSurf& S, const FVector& A, const FVector& B, const FColor& Col, int32 Grain = 2)
    {
        const FVector Lo = A.ComponentMin(B), Hi = A.ComponentMax(B), C = (Lo + Hi) * .5f, H = Hi - Lo;
        if (Grain == 0) Bar(S, FVector(Lo.X, C.Y, C.Z), FVector(Hi.X, C.Y, C.Z), H.Y, H.Z, Col);
        else if (Grain == 1) Bar(S, FVector(C.X, Lo.Y, C.Z), FVector(C.X, Hi.Y, C.Z), H.X, H.Z, Col);
        else Bar(S, FVector(C.X, C.Y, Lo.Z), FVector(C.X, C.Y, Hi.Z), H.X, H.Y, Col, FVector(0, 1, 0));
    }
    // A round bar (or a cone), closed at both ends, smooth round it.
    inline void Rod(FMapSurf& S, const FVector& A, const FVector& B, float R0, float R1, const FColor& Col, int32 Segs = 12, bool bCaps = true)
    {
        const FVector D = B - A; const float L = static_cast<float>(D.Size()); if (L < .01f) return;
        const FVector X = D / L, Y = FVector::CrossProduct(X, FMath::Abs(X.Z) < .9f ? FVector::UpVector : FVector::ForwardVector).GetSafeNormal(), Z = FVector::CrossProduct(X, Y);
        const int32 Base = S.V.Num(); const float Round = UE_TWO_PI * FMath::Max(R0, R1) / 100.f;
        for (int32 K = 0; K <= Segs; ++K)
        {
            const float An = UE_TWO_PI * K / Segs; const FVector N = Y * FMath::Cos(An) + Z * FMath::Sin(An), Nn = (N * L + X * (R0 - R1)).GetSafeNormal();
            S.Vert(A + N * R0, Nn, FVector2D(Round * K / Segs, 0.f), Col); S.Vert(B + N * R1, Nn, FVector2D(Round * K / Segs, L / 100.f), Col);
        }
        for (int32 K = 0; K < Segs; ++K) { const int32 I = Base + K * 2; const FVector Nm = S.N[I] + S.N[I + 2]; S.TriFacing(I, I + 1, I + 3, Nm); S.TriFacing(I, I + 3, I + 2, Nm); }
        if (bCaps) for (int32 E = 0; E < 2; ++E)
        {
            const FVector C = E ? B : A, N = E ? X : -X; const float R = E ? R1 : R0; if (R < .05f) continue;
            const int32 M = S.Vert(C, N, FVector2D(.5f, .5f), Col); const int32 F = S.V.Num();
            for (int32 K = 0; K <= Segs; ++K) { const float An = UE_TWO_PI * K / Segs; S.Vert(C + (Y * FMath::Cos(An) + Z * FMath::Sin(An)) * R, N, FVector2D(.5f + FMath::Cos(An) * R / 100.f, .5f + FMath::Sin(An) * R / 100.f), Col); }
            for (int32 K = 0; K < Segs; ++K) S.TriFacing(M, F + K, F + K + 1, N);
        }
    }
    // A bent round bar through points.
    inline void Pipe(FMapSurf& S, TArrayView<const FVector> Pts, float R, const FColor& Col, int32 Segs = 8) { for (int32 I = 0; I + 1 < Pts.Num(); ++I) Rod(S, Pts[I], Pts[I + 1], R, R, Col, Segs); }
    // Something stuffed: a box with its corners rounded away (E 2 an egg .. 8 nearly square), turned by Q. UVs lie flat over its top
    // and run on down its sides.
    inline void Puff(FMapSurf& S, const FVector& C, const FVector& H, const FColor& Col, float E = 5.f, const FQuat& Q = FQuat::Identity, int32 Nu = 28, int32 Nv = 16, float UvScale = 100.f)
    {
        const int32 Base = S.V.Num(); auto Pw = [](float V, float P) { return FMath::Sign(V) * FMath::Pow(FMath::Abs(V), P); };
        for (int32 I = 0; I <= Nv; ++I)
            for (int32 J = 0; J <= Nu; ++J)
            {
                const float Th = PI * (float(I) / Nv - .5f), Ph = UE_TWO_PI * J / Nu; const FVector D(FMath::Cos(Th) * FMath::Cos(Ph), FMath::Cos(Th) * FMath::Sin(Ph), FMath::Sin(Th));
                const float M = FMath::Pow(FMath::Pow(FMath::Abs(static_cast<float>(D.X)), E) + FMath::Pow(FMath::Abs(static_cast<float>(D.Y)), E) + FMath::Pow(FMath::Abs(static_cast<float>(D.Z)), E), -1.f / E);
                const FVector U = D * M; FVector N(Pw(U.X, E - 1.f) / H.X, Pw(U.Y, E - 1.f) / H.Y, Pw(U.Z, E - 1.f) / H.Z); N = N.GetSafeNormal(); const FVector P = U * H;
                const float Down = static_cast<float>(H.Z - P.Z);
                S.Vert(C + Q.RotateVector(P), Q.RotateVector(N), FVector2D((P.X + FMath::Sign(P.X) * Down * FMath::Abs(N.X)) / UvScale + 3.f, (P.Y + FMath::Sign(P.Y) * Down * FMath::Abs(N.Y)) / UvScale + 3.f), Col);
            }
        for (int32 I = 0; I < Nv; ++I) for (int32 J = 0; J < Nu; ++J)
        {
            const int32 A = Base + I * (Nu + 1) + J, B = A + 1, Cc = A + Nu + 1, D = Cc + 1; const FVector Nm = S.N[A] + S.N[B] + S.N[Cc] + S.N[D];
            if (I > 0) S.TriFacing(A, B, D, Nm); if (I < Nv - 1) S.TriFacing(A, D, Cc, Nm);
        }
    }
    // A hanging cloth from A to B (its top edge), Drop long, its folds Depth deep and Wave cm apart, swelling toward the hem.
    inline void Cloth(FMapSurf& S, const FVector& A, const FVector& B, float Drop, float Depth, float Wave, const FColor& Col, float HemFlare = 1.35f, float Seed = 0.f)
    {
        const FVector X = (B - A).GetSafeNormal(), N = FVector::CrossProduct(X, FVector::UpVector); const float L = static_cast<float>((B - A).Size()); const int32 Nu = FMath::Max(8, FMath::CeilToInt(L / Wave * 8.f)), Nv = 10, Base = S.V.Num();
        for (int32 J = 0; J <= Nv; ++J) for (int32 I = 0; I <= Nu; ++I)
        {
            const float U = float(I) / Nu, V = float(J) / Nv, Ph = UE_TWO_PI * U * L / Wave + .8f * FMath::Sin(U * 11.f + Seed), K = Depth * FMath::Lerp(.65f, HemFlare, V);
            const float Z = -Drop * V + (J == Nv ? FMath::Sin(U * 23.f + Seed) * 1.2f : 0.f), O = FMath::Sin(Ph + V * .5f) * K; const float Sl = FMath::Cos(Ph + V * .5f) * K * UE_TWO_PI / Wave;
            S.Vert(A + X * (U * L) + FVector(0, 0, Z) + N * O, (N - X * Sl).GetSafeNormal(), FVector2D(U * L / 100.f * 1.5f, -Z / 100.f), Col);
        }
        for (int32 J = 0; J < Nv; ++J) for (int32 I = 0; I < Nu; ++I) { const int32 P = Base + J * (Nu + 1) + I; const FVector Nm = S.N[P] + S.N[P + 1]; S.TriFacing(P, P + 1, P + Nu + 2, Nm); S.TriFacing(P, P + Nu + 2, P + Nu + 1, Nm); }
    }
    struct FHole { float A, B, Z0, Z1; };   // an opening: from A to B along the wall, its sill and its head
    // One face of a wall lying along X (bX) or Y at the fixed coordinate At, from A to B, from Zb to Top(along), its openings left out.
    inline void WallFace(FMapSurf& S, bool bX, float At, float A, float B, float Zb, TFunctionRef<float(float)> Top, TArrayView<const FHole> Holes, const FVector& Nn, const FColor& Col, TArrayView<const float> Breaks = {})
    {
        TArray<float> Cut = {A, B}; for (const FHole& H : Holes) { Cut.Add(H.A); Cut.Add(H.B); } for (const float K : Breaks) Cut.Add(K); Cut.Sort();
        const FVector Ua = bX ? FVector::ForwardVector : FVector::RightVector; auto P = [&](float U, float Z) { return bX ? FVector(U, At, Z) : FVector(At, U, Z); };
        for (int32 I = 0; I + 1 < Cut.Num(); ++I)
        {
            const float U0 = FMath::Max(Cut[I], A), U1 = FMath::Min(Cut[I + 1], B); if (U1 - U0 < .01f) continue; const float M = (U0 + U1) * .5f; float Z = Zb;
            TArray<FHole> In; for (const FHole& H : Holes) if (M > H.A && M < H.B) In.Add(H); In.Sort([](const FHole& X, const FHole& Y) { return X.Z0 < Y.Z0; });
            for (const FHole& H : In) { if (H.Z0 - Z > .01f) Face(S, P(U0, Z), P(U1, Z), P(U1, H.Z0), P(U0, H.Z0), Nn, Col, Ua, FVector::UpVector); Z = H.Z1; }
            if (Top(M) - Z > .01f) Face(S, P(U0, Z), P(U1, Z), P(U1, Top(U1)), P(U0, Top(U0)), Nn, Col, Ua, FVector::UpVector);
        }
    }
    // The four reveals of an opening through a wall from At0 to At1.
    inline void Reveal(FMapSurf& S, bool bX, float At0, float At1, const FHole& H, const FColor& Col)
    {
        auto P = [&](float U, float W, float Z) { return bX ? FVector(U, W, Z) : FVector(W, U, Z); }; const FVector Ua = bX ? FVector::RightVector : FVector::ForwardVector, Al = bX ? FVector::ForwardVector : FVector::RightVector;
        Face(S, P(H.A, At0, H.Z0), P(H.A, At1, H.Z0), P(H.A, At1, H.Z1), P(H.A, At0, H.Z1), Al, Col, Ua, FVector::UpVector); Face(S, P(H.B, At0, H.Z0), P(H.B, At1, H.Z0), P(H.B, At1, H.Z1), P(H.B, At0, H.Z1), -Al, Col, Ua, FVector::UpVector);
        Face(S, P(H.A, At0, H.Z0), P(H.B, At0, H.Z0), P(H.B, At1, H.Z0), P(H.A, At1, H.Z0), FVector::UpVector, Col, Ua, Al); Face(S, P(H.A, At0, H.Z1), P(H.B, At0, H.Z1), P(H.B, At1, H.Z1), P(H.A, At1, H.Z1), -FVector::UpVector, Col, Ua, Al);
    }
    // The cabin's frame into the engine's: X and Y changed over, every triangle turned to keep its face.
    // (2026-12-14) Grown first (CabinGrow): normals by the inverse transpose of the stretch where each point is, tangents by it.
    inline void Turn(FMapSurf& S)
    {
        for (int32 I = 0; I < S.V.Num(); ++I)
        {
            const FVector P = S.V[I]; constexpr float E = 5.f;
            const FVector Gx = (CabinGrow::Grow(P + FVector(E, 0, 0)) - CabinGrow::Grow(P - FVector(E, 0, 0))) / (2.f * E), Gy = (CabinGrow::Grow(P + FVector(0, E, 0)) - CabinGrow::Grow(P - FVector(0, E, 0))) / (2.f * E);
            const float A = Gx.X, B = Gy.X, C = Gx.Y, D = Gy.Y, Det = A * D - B * C;   // [A B; C D] maps (dx, dy)
            S.V[I] = CabinGrow::Grow(P);
            const float Hz = P.Z > 0.f ? CabinGrow::Up(FVector2D(P.X, P.Y)) : 1.f;   // (taller: normals' Z by its inverse, tangents' by it)
            if (S.N.IsValidIndex(I) && FMath::Abs(Det) > 1e-4f) { const FVector N = S.N[I]; S.N[I] = FVector((D * N.X - C * N.Y) / Det, (-B * N.X + A * N.Y) / Det, N.Z / Hz).GetSafeNormal(); }
            if (S.Tan.IsValidIndex(I)) { FVector& T = S.Tan[I].TangentX; T = FVector(A * T.X + B * T.Y, C * T.X + D * T.Y, T.Z * Hz).GetSafeNormal(); }
        }
        for (FVector& V : S.V) Swap(V.X, V.Y); for (FVector& N : S.N) Swap(N.X, N.Y);
        for (FProcMeshTangent& T : S.Tan) { Swap(T.TangentX.X, T.TangentX.Y); T.bFlipTangentY = !T.bFlipTangentY; }
        for (int32 I = 0; I + 2 < S.T.Num(); I += 3) Swap(S.T[I + 1], S.T[I + 2]);
    }
}

// Shared furniture (CabinRoom.cpp): a four-legged bench; a low wooden armchair with loose cushions, facing Yaw (0 toward +X).
namespace CabinProps
{
    void Bench(FMapSurf& S, const FVector& C, float Yaw, float Ln, float Wd, float H, const FColor& Col);
    void Armchair(FMapSurf& S, FMapSurf& Look, const FVector& C, float Yaw, const FColor& Cloth);
    // the two wall hangings (CabinCraft.cpp), each from its cord's top: the owl on a wall facing Out, the woven one on the closed side's
    void Owl(FMapSurf& S, const FVector& Top, const FVector& Right, const FVector& Out);
    void Tapestry(FMapSurf& S, const FVector& Top);
}

// The cabin's measures (docs/regions/CABIN.md "How it was measured"): a clean four-foot module, 20 ft by 32 ft over the porches.
namespace Cabin
{
    constexpr float W = 610.f, Front = 244.f, Rear = 732.f, End = 975.f, Thick = 11.f;   // the porch edge is Y 0; the two walls; the bay's end
    constexpr float Bay = 305.f;                      // the closed bay's width: half the cabin, under the ridge
    constexpr float Plate = 230.f, Pitch = .4f;       // the side walls' top, and the roof's rise (4.8 in 12)
    constexpr float Eave = 45.f, Gable = 40.f;        // the roof past the walls
    constexpr float PartX = 300.f, PartY = 545.f, PartTop = 230.f;   // the closed rooms' two faces in the room, and their low tops under the open loft
    constexpr float AlcX = 214.f, AlcY = 640.f;       // the corner by the rear door where the two shut doors meet (the user, 2026-12-14): the bathroom's faces +X, the bedroom's -Y
    constexpr float SlotX = 425.f;                    // the dark wiring slot along the ceiling that the lamps hang from
    constexpr float SlotL = 206.f, JointY = 497.f;    // the fireplace side's slot, which stops at the sheets' joint (8 ft from the front wall) short of the flue
    constexpr float FrontGround = -140.f, RearGround = -65.f;
    inline float RoofZ(float X) { return Plate + Pitch * FMath::Min(X, W - X); }
}
