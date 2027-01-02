// The Collided Desert, slice 3: the road east (Claude, 2026-12-17; docs/regions/COLLIDED-DESERT.md, docs/regions/DESERT-OVERNIGHT.md).
// E1, the first tear, after the 2D game's desert_east_1 map (Tools/make_desert_east_data.py, DesertEastData.h): past the slot canyon's
// last bend the desert goes on as before, with one wrong thing in it. A tear of Astral runs north-south right through it, the sand
// breaking off at its edges into torn crusts of earth over the starlit deep, and the only way over is a slab of city road hanging
// across it at a tilt, broken in two over the middle (one hop): its kerbs and lane paint, its street lamps lit, a hydrant, a parked
// car, a pipe out of its broken end. It rains on the slab and nowhere else. The 2D map's other things: the hub's kind of ruins
// (floors, broken walls, columns standing and fallen, blocks), scrub, dunes heaped up, rock outcrops (DesertSetting.cpp's mesas).
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "DesertEastData.h"
#include "FeyMesh.h"
#include "CityTraffic.h"
#include "TempleSnake.h"
#include "ChultTempleInterior.h"
#include "ProceduralMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

using namespace DesertEastData;

// ---------------------------------------------------------------- the tear and E1's ground
namespace
{
    int32 E1Col(float X) { return FMath::RoundToInt((X - E1X0) / Tile); }
    int32 E1Row(float Y) { return FMath::RoundToInt((E1Y0 - Y) / Tile); }
    /** The tear's mask softened (two passes of a 3 x 3 blur), a value a tile; outside the map north and south it runs on under the
     * rim's rock for a way (the tear goes into the cliffs), nowhere east or west of it. */
    const TArray<float>& TearGrid()
    {
        static const TArray<float> G = []()
        {
            TArray<float> A; A.SetNumZeroed(E1W * E1H);
            for (int32 R = 0; R < E1H; ++R) for (int32 C = 0; C < E1W; ++C) A[R * E1W + C] = E1Mask[R][C] == 'T' ? 1.f : 0.f;
            for (int32 C = 0; C < E1W; ++C) { A[C] = A[E1W + C]; A[(E1H - 1) * E1W + C] = A[(E1H - 2) * E1W + C]; }   // (the border rows carry the tear on)
            for (int32 Pass = 0; Pass < 2; ++Pass)
            {
                TArray<float> B = A;
                for (int32 R = 0; R < E1H; ++R) for (int32 C = 0; C < E1W; ++C)
                {
                    float Sum = 0.f, Wt = 0.f;
                    for (int32 Dr = -1; Dr <= 1; ++Dr) for (int32 Dc = -1; Dc <= 1; ++Dc)
                    {
                        const int32 Rr = FMath::Clamp(R + Dr, 0, E1H - 1), Cc = FMath::Clamp(C + Dc, 0, E1W - 1); const float K = (Dr == 0 ? 2.f : 1.f) * (Dc == 0 ? 2.f : 1.f);
                        Sum += A[Rr * E1W + Cc] * K; Wt += K;
                    }
                    B[R * E1W + C] = Sum / Wt;
                }
                A = B;
            }
            return A;
        }();
        return G;
    }
    /** (E2) a stage mask's cells with one of Letters as 1, softened by Passes 3 x 3 blurs; sampled bilinearly (0 off the map). */
    struct FField
    {
        TArray<float> A; int32 W = 0, H = 0; float X0 = 0.f, Y0 = 0.f;
        float At(float X, float Y) const
        {
            const float Fc = (X - X0) / Tile, Fr = (Y0 - Y) / Tile; if (Fc < 0.f || Fr < 0.f || Fc > W - 1.f || Fr > H - 1.f) return 0.f;
            const int32 C0 = FMath::Min(FMath::FloorToInt(Fc), W - 2), R0 = FMath::Min(FMath::FloorToInt(Fr), H - 2); const float Tc = Fc - C0, Tr = Fr - R0;
            return FMath::Lerp(FMath::Lerp(A[R0 * W + C0], A[R0 * W + C0 + 1], Tc), FMath::Lerp(A[(R0 + 1) * W + C0], A[(R0 + 1) * W + C0 + 1], Tc), Tr);
        }
    };
    FField MakeField(const char* const* Mask, int32 W, int32 H, float X0, float Y0, const char* Letters, int32 Passes)
    {
        FField F; F.W = W; F.H = H; F.X0 = X0; F.Y0 = Y0; F.A.SetNumZeroed(W * H);
        for (int32 R = 0; R < H; ++R) for (int32 C = 0; C < W; ++C) F.A[R * W + C] = FCStringAnsi::Strchr(Letters, Mask[R][C]) ? 1.f : 0.f;
        for (int32 Pass = 0; Pass < Passes; ++Pass)
        {
            TArray<float> B = F.A;
            for (int32 R = 0; R < H; ++R) for (int32 C = 0; C < W; ++C)
            {
                float Sum = 0.f, Wt = 0.f;
                for (int32 Dr = -1; Dr <= 1; ++Dr) for (int32 Dc = -1; Dc <= 1; ++Dc)
                {
                    const int32 Rr = FMath::Clamp(R + Dr, 0, H - 1), Cc = FMath::Clamp(C + Dc, 0, W - 1); const float K = (Dr == 0 ? 2.f : 1.f) * (Dc == 0 ? 2.f : 1.f);
                    Sum += F.A[Rr * W + Cc] * K; Wt += K;
                }
                B[R * W + C] = Sum / Wt;
            }
            F.A = B;
        }
        return F;
    }
    const FField& E2Scars() { static const FField F = MakeField(E2Mask, E2W, E2H, E2X0, E2Y0, "T", 2); return F; }
    const FField& E2Jungle() { static const FField F = MakeField(E2Mask, E2W, E2H, E2X0, E2Y0, "JGS", 2); return F; }
    const FField& E2Stream() { static const FField F = MakeField(E2Mask, E2W, E2H, E2X0, E2Y0, "S", 1); return F; }
    const FField& E2Dunes() { static const FField F = MakeField(E2Mask, E2W, E2H, E2X0, E2Y0, "D", 1); return F; }
    // (2026-12-19) E3's: its own small scars, the Feywild's mass (ground, growth, pools), its glow pools, its dune cells
    const FField& E3Scars() { static const FField F = MakeField(E3Mask, E3W, E3H, E3X0, E3Y0, "T", 2); return F; }
    const FField& E3Fey() { static const FField F = MakeField(E3Mask, E3W, E3H, E3X0, E3Y0, "FHP", 2); return F; }
    const FField& E3Pools() { static const FField F = MakeField(E3Mask, E3W, E3H, E3X0, E3Y0, "P", 1); return F; }
    const FField& E3Dunes() { static const FField F = MakeField(E3Mask, E3W, E3H, E3X0, E3Y0, "D", 1); return F; }
    // the slab: two pieces of road, each a frame whose origin is its top's west end at the middle of the road, X along it
    struct FPiece { FTransform X; float L = 0.f; };
    constexpr float SlabHalfW = 562.f;
    constexpr float SlabY = 2025.f;
    const TArray<FPiece>& Pieces()
    {
        static const TArray<FPiece> All = []()
        {
            auto Highest = [](float X0, float X1)
            {
                float Most = -1e9f;
                for (float X = X0; X <= X1; X += 100.f) for (float Y = SlabY - SlabHalfW; Y <= SlabY + SlabHalfW; Y += 112.f) if (Desert::Tear(X, Y) < .3f) Most = FMath::Max(Most, Desert::SandZ(X, Y));
                return Most;
            };
            TArray<FPiece> P;
            // the west piece: its end on the west bank, out over the tear, its far end a little lower
            const float Zw = Highest(29390.f, 30150.f) + 16.f; constexpr float Lw = 1600.f;
            FPiece W; W.L = Lw; W.X = FTransform(FRotator(-1.6f, 0.f, 3.f), FVector(29390.f, SlabY, Zw)); P.Add(W);
            // the east piece: across a crack 55 cm wide, its near end 28 cm under the west piece's far end, rising to the east bank
            const FVector WEnd = W.X.TransformPosition(FVector(Lw, 0.f, 0.f)); constexpr float Le = 1490.f;
            const FVector E0(WEnd.X + 55.f, SlabY, WEnd.Z - 28.f); const float Ze = Highest(31650.f, 32540.f) + 16.f;
            FPiece E; E.L = Le; E.X = FTransform(FRotator(FMath::RadiansToDegrees(FMath::Atan2(Ze - E0.Z, Le)), 0.f, 1.5f), E0); P.Add(E);
            return P;
        }();
        return All;
    }
}

namespace Desert
{
    char E1Tile(float X, float Y)
    {
        const int32 C = E1Col(X), R = E1Row(Y);
        return (C < 0 || R < 0 || C >= E1W || R >= E1H) ? '#' : E1Mask[R][C];
    }
    float Tear(float X, float Y)
    {
        // (2026-12-19, E3) its own small scars, and the rift torn through the Feywild mass from rim to rim (DesertLayout.h RiftIn); at
        // the crossing its edges are left unragged, so the sod islands' hops are the ones they were built for
        if (X > E3X0 - 2.f * Tile)
        {
            const float V = (InBowl(X, Y) || (X > 77000.f && X < 79600.f && Y > -4000.f && Y < -900.f)) ? 0.f : E3Scars().At(X, Y);   // (2026-12-31: the scar on the far bank healed, where he lands)
            const float Ts = V <= .05f ? 0.f : FMath::Clamp(V + .26f * (Noise(X / 200.f + 9.f, Y / 200.f) - .5f) + .12f * (Noise(X / 80.f, Y / 80.f + 5.f) - .5f), 0.f, 1.f);
            const float Rin = RiftIn(X, Y); if (Rin < -400.f) return Ts;
            const float Fr = (E3Y0 - Y) / Tile, Beyond = FMath::Max(-Fr, Fr - (E3H - 1.f)) * Tile, Fade = 1.f - FMath::SmoothStep(1500.f, 3000.f, Beyond);
            const float K = RiftCalm(Y);
            const float Rv = FMath::Clamp(.5f + Rin / 300.f + K * (.26f * (Noise(X / 200.f + 2.f, Y / 200.f + 7.f) - .5f) + .12f * (Noise(X / 80.f + 6.f, Y / 80.f) - .5f)), 0.f, 1.f) * Fade;
            return FMath::Max(Ts, Rv);
        }
        // (E2) its scattered scars: small tears, each its own ragged edge
        if (X > E2X0 - Tile) { const float V = E2Scars().At(X, Y); return V <= .05f ? 0.f : FMath::Clamp(V + .26f * (Noise(X / 200.f + 9.f, Y / 200.f) - .5f) + .12f * (Noise(X / 80.f, Y / 80.f + 5.f) - .5f), 0.f, 1.f); }
        const float Fc = (X - E1X0) / Tile, Fr = (E1Y0 - Y) / Tile;
        if (Fc < 0.f || Fc > E1W - 1.f) return 0.f;
        // north and south of the map the tear runs on under the rim for 15-30 m, then closes
        const float Beyond = FMath::Max(-Fr, Fr - (E1H - 1.f)) * Tile, Fade = 1.f - FMath::SmoothStep(1500.f, 3000.f, Beyond);
        if (Fade <= 0.f) return 0.f;
        const float Rc = FMath::Clamp(Fr, 0.f, E1H - 1.001f), Cc = FMath::Clamp(Fc, 0.f, E1W - 1.001f);
        const int32 R0 = FMath::FloorToInt(Rc), C0 = FMath::FloorToInt(Cc); const float Tr = Rc - R0, Tc = Cc - C0;
        const TArray<float>& G = TearGrid();
        const float V = FMath::Lerp(FMath::Lerp(G[R0 * E1W + C0], G[R0 * E1W + C0 + 1], Tc), FMath::Lerp(G[(R0 + 1) * E1W + C0], G[(R0 + 1) * E1W + C0 + 1], Tc), Tr);
        // its edge torn: a ragged line rather than the tiles' steps
        return FMath::Clamp(V + .22f * (Noise(X / 260.f + 4.f, Y / 260.f) - .5f) + .12f * (Noise(X / 90.f, Y / 90.f + 2.f) - .5f), 0.f, 1.f) * Fade;
    }
    char E2Tile(float X, float Y)
    {
        const int32 C = FMath::RoundToInt((X - E2X0) / Tile), R = FMath::RoundToInt((E2Y0 - Y) / Tile);
        return (C < 0 || R < 0 || C >= E2W || R >= E2H) ? '#' : E2Mask[R][C];
    }
    char E3Tile(float X, float Y)
    {
        const int32 C = FMath::RoundToInt((X - E3X0) / Tile), R = FMath::RoundToInt((E3Y0 - Y) / Tile);
        return (C < 0 || R < 0 || C >= E3W || R >= E3H) ? '#' : E3Mask[R][C];
    }
    float Fey(float X, float Y) { return X > E3X0 - 2.f * Tile ? FMath::Clamp(E3Fey().At(X, Y) * 1.6f - .3f, 0.f, 1.f) : 0.f; }
    float GlowPool(float X, float Y) { return X > E3X0 - 2.f * Tile ? E3Pools().At(X, Y) : 0.f; }
    float Jungle(float X, float Y) { return X > E2X0 - 2.f * Tile ? FMath::Clamp(E2Jungle().At(X, Y) * 1.6f - .3f, 0.f, 1.f) : 0.f; }
    float Stream(float X, float Y) { return X > E2X0 - 2.f * Tile ? E2Stream().At(X, Y) : 0.f; }
    float EastZ(float X, float Y)
    {
        if (X > E3X0 - 3.f * Tile)
        {
            // (2026-12-19, E3) the same floor climbing on east, its low dunes flattened under the Feywild's mass (its ground a gentle
            // rolling turf), the glow pools sunk into it, the map's dune cells heaped up. At the gate it is E2's floor exactly (every
            // E3 field is 0 off its map).
            const float Fy = Fey(X, Y), Gp = GlowPool(X, Y);
            float Z = 380.f + (X - 21000.f) * .006f + (1.f - .8f * Fy) * (DuneTrain(X, Y, 2300.f, 150.f, 6.1f) + 140.f * (Fbm(X / 6000.f, Y / 6000.f) - .5f)) + 70.f * Fy * (Fbm(X / 1300.f + 3.f, Y / 1300.f) - .5f);
            Z += 230.f * FMath::Min(E3Dunes().At(X, Y) * 1.6f, 1.6f);
            Z -= 55.f * FMath::SmoothStep(.15f, .7f, Gp);
            return Z;
        }
        if (X > E2X0 - 3.f * Tile)
        {
            // (E2) the floor goes on climbing gently east; low dunes on the sand, the jungle's floor flatter, its stream sunk into it,
            // the map's dune cells heaped up
            const float Jg = Jungle(X, Y), Sm = Stream(X, Y);
            float Z = 380.f + (X - 21000.f) * .006f + (1.f - .75f * Jg) * (DuneTrain(X, Y, 2300.f, 150.f, 6.1f) + 140.f * (Fbm(X / 6000.f, Y / 6000.f) - .5f)) + 40.f * Jg * (Fbm(X / 900.f, Y / 900.f) - .5f);
            Z += 230.f * FMath::Min(E2Dunes().At(X, Y) * 1.6f, 1.6f);
            Z -= 60.f * FMath::SmoothStep(.1f, .75f, Sm);
            // (where E1's floor meets it at the gate: the same floor, so no step)
            if (X < E2X0 + 4.f * Tile) { const float K = FMath::SmoothStep(E2X0 - 3.f * Tile, E2X0 + 4.f * Tile, X); float Z1 = 380.f + (X - 21000.f) * .006f + DuneTrain(X, Y, 2300.f, 150.f, 6.1f) + 140.f * (Fbm(X / 6000.f, Y / 6000.f) - .5f); Z = FMath::Lerp(Z1, Z, K); }
            return Z;
        }
        // the floor: level with the slot canyon's end where the way comes in, climbing a little east; low dunes on it, the 2D game's
        // dune cells heaped up
        const float In = FMath::Clamp((X - 22800.f) / 2500.f, 0.f, 1.f);
        float Z = 380.f + (X - 21000.f) * .006f + In * (DuneTrain(X, Y, 2300.f, 150.f, 6.1f) + 140.f * (Fbm(X / 6000.f, Y / 6000.f) - .5f));
        float Heap = 0.f;
        const int32 C = E1Col(X), R = E1Row(Y);
        for (int32 Dr = -2; Dr <= 2; ++Dr) for (int32 Dc = -2; Dc <= 2; ++Dc)
        {
            const int32 Rr = R + Dr, Cc = C + Dc; if (Rr < 0 || Cc < 0 || Rr >= E1H || Cc >= E1W || E1Mask[Rr][Cc] != 'D') continue;
            const float Dx = X - (E1X0 + Cc * Tile), Dy = Y - (E1Y0 - Rr * Tile); Heap += FMath::Exp(-(Dx * Dx + Dy * Dy) / (2.f * 230.f * 230.f));
        }
        return Z + 230.f * FMath::Min(Heap, 1.6f) * In;
    }
    float SlabTop(float X, float Y)
    {
        for (const FPiece& P : Pieces())
        {
            const FVector Up = P.X.GetRotation().GetUpVector(), O = P.X.GetLocation();
            const float Z = O.Z - (Up.X * (X - O.X) + Up.Y * (Y - O.Y)) / Up.Z;
            const FVector L = P.X.InverseTransformPosition(FVector(X, Y, Z));
            if (L.X >= 0.f && L.X <= P.L && FMath::Abs(L.Y) <= SlabHalfW) return Z;
        }
        return -1e9f;
    }
}

// ---------------------------------------------------------------- building it
namespace
{
    // M_CityStreet's surfaces (CitySetting.cpp): vertex alpha the kind
    enum EStreet : uint8 { KAsphalt, KSlab, KBrick, KStone, KMetal, KWindow, KGlow, KPaint, KCard, KRender };
    FColor K(EStreet Kind, float R, float G, float B) { return FColor(uint8(FMath::Clamp(R, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(G, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(B, 0.f, 1.f) * 255.f + .5f), uint8(12 + 25 * Kind)); }
    const FColor Asphalt = K(KAsphalt, .5f, .5f, .5f), Concrete = K(KSlab, .86f, .85f, .82f), CurbStone = K(KStone, .82f, .82f, .8f), Under = K(KSlab, .48f, .47f, .45f);
    const FColor Iron = K(KMetal, .05f, .055f, .06f), Rust = K(KMetal, .32f, .16f, .08f), Yellow = K(KPaint, .8f, .58f, .08f), White = K(KPaint, .75f, .75f, .72f);
    const FColor LampGlass = K(KGlow, 1.f, .7f, .38f), Red = K(KMetal, .5f, .08f, .05f);

    void Bar(FMapSurf& S, const FVector& A, const FVector& B, float W, const FColor& Col)
    {
        const FVector D = B - A; const float L = float(D.Size()); if (L < 1.f) return;
        const FVector X = D / L, Y = (FMath::Abs(X.Z) > .95f ? FVector::RightVector : FVector::CrossProduct(FVector::UpVector, X)).GetSafeNormal(), Z = FVector::CrossProduct(X, Y);
        const FVector C = (A + B) * .5f; const float H = W * .5f;
        auto P = [&](float U, float V, float Wd) { return C + X * (U * L * .5f) + Y * (V * H) + Z * (Wd * H); };
        S.Face(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z, Col); S.Face(P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), P(1, -1, -1), -Z, Col);
        S.Face(P(-1, 1, -1), P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), Y, Col); S.Face(P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1), -Y, Col);
        S.Face(P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), P(1, -1, 1), X, Col); S.Face(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1), -X, Col);
    }
    /** Src's geometry into Dst, moved by X. */
    void Append(FMapSurf& Dst, const FMapSurf& Src, const FTransform& X)
    {
        const int32 Base = Dst.V.Num(); const FQuat Q = X.GetRotation();
        for (int32 I = 0; I < Src.V.Num(); ++I)
        {
            Dst.V.Add(X.TransformPosition(Src.V[I])); Dst.N.Add(Q.RotateVector(Src.N[I])); Dst.UV.Add(Src.UV[I]); Dst.C.Add(Src.C[I]);
            FProcMeshTangent Tn = Src.Tan[I]; Tn.TangentX = Q.RotateVector(Tn.TangentX); Dst.Tan.Add(Tn);
        }
        for (const int32 T : Src.T) Dst.T.Add(Base + T);
    }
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
            const FVector Out = (S.V[A] + S.V[C]) * .5f - At;
            if (I > 0) S.TriFacing(A, B, C, Out);
            if (I < Nr - 1) S.TriFacing(A, C, D, Out);
        }
    }
    /** A street lamp (the city's): its foot, the way its arm reaches; returns where its light hangs. */
    FVector Post(FMapSurf& S, const FVector& Foot, const FVector& Arm)
    {
        const FVector2D Base[] = {{0.f, 70.f}, {11.f, 70.f}, {16.f, 20.f}, {18.f, 0.f}}; S.Lathe(Foot, Base, 10, Iron);
        Bar(S, Foot, Foot + FVector(0, 0, 560.f), 12.f, Iron);
        const FVector Head = Foot + Arm * 160.f + FVector(0, 0, 590.f);
        Bar(S, Foot + FVector(0, 0, 545.f), Head, 7.f, Iron);
        const FVector2D Shade[] = {{0.f, 26.f}, {34.f, 4.f}, {26.f, 0.f}}; S.Lathe(Head - FVector(0, 0, 18.f), Shade, 12, Iron);
        const FVector2D Glass[] = {{0.f, 18.f}, {18.f, 18.f}, {18.f, 0.f}}; S.Lathe(Head - FVector(0, 0, 34.f), Glass, 10, LampGlass);
        return Head - FVector(0, 0, 60.f);
    }
}

void ADesertSetting::BuildTorn(float X0, float X1, float Y0, float Y1, const TCHAR* Name, float Reach)
{
    // ---- the torn edges: wherever the sand gives out, a crust of earth and stone hanging under it, undercut, its foot ragged
    {
        FMapSurf S; constexpr float G = 75.f, Level = .6f;
        const int32 Nx = FMath::CeilToInt((X1 - X0) / G), Ny = FMath::CeilToInt((Y1 - Y0) / G);
        TArray<float> F; F.SetNum((Nx + 1) * (Ny + 1));
        for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I) F[J * (Nx + 1) + I] = Desert::Tear(X0 + I * G, Y0 + J * G);
        auto At = [&](int32 I, int32 J) { return F[J * (Nx + 1) + I]; };
        auto Cross = [&](int32 I0, int32 J0, int32 I1, int32 J1) { const float A = At(I0, J0), B = At(I1, J1), T = FMath::Clamp((Level - A) / (B - A), 0.f, 1.f); return FVector2D(X0 + FMath::Lerp(float(I0), float(I1), T) * G, Y0 + FMath::Lerp(float(J0), float(J1), T) * G); };
        const FColor Crust(176, 132, 96, 255), Deep(118, 86, 64, 255);
        auto Curtain = [&](const FVector2D& A, const FVector2D& B)
        {
            // the way into the void at each point: up the tear's field, smoothed (the same at a point whichever bit of edge it ends,
            // so the bits join without gaps: e1a's crust showed slivers of light between them)
            auto IntoAt = [](const FVector2D& Q) { constexpr float E = 120.f; FVector2D D(Desert::Tear(Q.X + E, Q.Y) - Desert::Tear(Q.X - E, Q.Y), Desert::Tear(Q.X, Q.Y + E) - Desert::Tear(Q.X, Q.Y - E)); D.Normalize(); return D; };
            const FVector Out(((IntoAt(A) + IntoAt(B)) * .5f).GetSafeNormal(), 0.f);
            // a ledge back under the sand's last cells (the sand stops a cell short of the edge), the brink, the undercut face, its foot
            TArray<int32> Ring; const FVector Ledge(0, 0, 1);
            for (const FVector2D& P : {A, B})
            {
                const FVector2D Into = IntoAt(P), Back = P - Into * 170.f;
                const float Top = Desert::SandZ(P.X, P.Y) - 6.f, Depth = 650.f + 1100.f * Desert::Noise(P.X / 420.f, P.Y / 420.f) + 250.f * Desert::Noise(P.X / 60.f, P.Y / 60.f);
                const FVector L0(Back, Desert::SandZ(Back.X, Back.Y) - 6.f), T0(P.X, P.Y, Top), T1 = FVector(P - Into * FMath::Min(Depth * .18f, Reach * .4f), Top - Depth * .45f), T2 = FVector(P - Into * FMath::Min(Depth * .55f, Reach), Top - Depth);   /* (E2: a small scar's crusts kept from meeting under it) */
                const FVector N0 = (Out + FVector(0, 0, .1f)).GetSafeNormal(), N1 = (Out - FVector(0, 0, .5f)).GetSafeNormal();
                Ring.Add(S.Vert(L0, Ledge, FVector2D(Back.X, Back.Y) / 300.f, Crust)); Ring.Add(S.Vert(T0, N0, FVector2D(P.X, Top) / 300.f, Crust));
                Ring.Add(S.Vert(T1, N1, FVector2D(P.X, T1.Z) / 300.f, Deep)); Ring.Add(S.Vert(T2, N1, FVector2D(P.X, T2.Z) / 300.f, Deep));
            }
            S.TriFacing(Ring[0], Ring[4], Ring[5], Ledge); S.TriFacing(Ring[0], Ring[5], Ring[1], Ledge);
            for (int32 K = 1; K < 3; ++K) { const FVector F = Out - FVector(0, 0, .3f * (K - 1)); S.TriFacing(Ring[K], Ring[4 + K], Ring[5 + K], F); S.TriFacing(Ring[K], Ring[5 + K], Ring[K + 1], F); }
            ++TornEdges;
        };
        for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
        {
            const int32 Code = (At(I, J) > Level) | ((At(I + 1, J) > Level) << 1) | ((At(I + 1, J + 1) > Level) << 2) | ((At(I, J + 1) > Level) << 3);
            if (Code == 0 || Code == 15) continue;
            TArray<FVector2D> Pts;
            if ((Code & 1) != ((Code >> 1) & 1)) Pts.Add(Cross(I, J, I + 1, J));
            if (((Code >> 1) & 1) != ((Code >> 2) & 1)) Pts.Add(Cross(I + 1, J, I + 1, J + 1));
            if (((Code >> 2) & 1) != ((Code >> 3) & 1)) Pts.Add(Cross(I + 1, J + 1, I, J + 1));
            if (((Code >> 3) & 1) != (Code & 1)) Pts.Add(Cross(I, J + 1, I, J));
            for (int32 P = 0; P + 1 < Pts.Num(); P += 2) Curtain(Pts[P], Pts[P + 1]);
        }
        Emit(*FString::Printf(TEXT("%sTorn"), Name), S, TEXT("M_DesertRock"), true, true);
        // the deep under it: the Astral sea, far down
        FMapSurf Sea; const FVector2D C((X0 + X1) * .5f, (Y0 + Y1) * .5f); const float Hx = (X1 - X0) * .5f + 4000.f, Hy = (Y1 - Y0) * .5f + 4000.f, Z = -3200.f;
        const int32 A = Sea.Vert(FVector(C.X - Hx, C.Y - Hy, Z), FVector::UpVector, FVector2D(0, 0), FColor::White), B = Sea.Vert(FVector(C.X + Hx, C.Y - Hy, Z), FVector::UpVector, FVector2D(Hx / 500.f, 0), FColor::White);
        const int32 Cc = Sea.Vert(FVector(C.X + Hx, C.Y + Hy, Z), FVector::UpVector, FVector2D(Hx / 500.f, Hy / 500.f), FColor::White), D = Sea.Vert(FVector(C.X - Hx, C.Y + Hy, Z), FVector::UpVector, FVector2D(0, Hy / 500.f), FColor::White);
        Sea.TriFacing(A, B, Cc, FVector::UpVector); Sea.TriFacing(A, Cc, D, FVector::UpVector);
        Emit(*FString::Printf(TEXT("%sAstral"), Name), Sea, TEXT("/Game/Art/Materials/M_AstralDepth.M_AstralDepth"), false, false);
    }
}

void ADesertSetting::BuildEast1()
{
    FRandomStream R(20261217);
    BuildTorn(28400.f, 33000.f, DesertEastData::E1Y0 - (E1H + 13.f) * Tile, DesertEastData::E1Y0 + 13.f * Tile, TEXT("DesertE1"));
    // ---- the slab of road: two pieces, each built along its own frame (X along, Y across, Z up from its top) and moved into place
    FMapSurf Street, Earth, Car, Block; TArray<FVector> LampAt;
    for (int32 Pi = 0; Pi < Pieces().Num(); ++Pi)
    {
        const FPiece& P = Pieces()[Pi]; FMapSurf L, Le; const float Len = P.L;
        {   // (2026-12-23) the city's slick round the slab, up from its broken edge
            TArray<FVector> Rim; for (const FVector2D& Q : {FVector2D(20.f, -572.f), FVector2D(Len - 20.f, -572.f), FVector2D(Len - 20.f, 572.f), FVector2D(20.f, 572.f)}) Rim.Add(P.X.TransformPosition(FVector(Q.X, Q.Y, -30.f)));
            VeilLine(1, Rim, 120.f, true);
        }
        // across it: sidewalk, kerb, two lanes each way, kerb, sidewalk
        const float Ys[] = {-562.f, -450.f, -385.f, -260.f, -130.f, 0.f, 130.f, 260.f, 385.f, 450.f, 562.f};
        constexpr int32 Ns = UE_ARRAY_COUNT(Ys) - 1; float End0[Ns], End1[Ns], Top[Ns];
        for (int32 K = 0; K < Ns; ++K)
        {
            End0[K] = (Pi == 0 ? 10.f : 0.f) + R.FRandRange(0.f, 70.f); End1[K] = R.FRandRange(0.f, 70.f) + (Pi == 0 ? 0.f : 15.f);
            Top[K] = (Ys[K] < -380.f || Ys[K + 1] > 380.f) ? 15.f : 0.f;
        }
        constexpr float Thick = 45.f;
        for (int32 K = 0; K < Ns; ++K)
        {
            const float Y0 = Ys[K], Y1 = Ys[K + 1], Xa = End0[K], Xb = Len - End1[K], Zt = Top[K]; const FColor Col = Zt > 0.f ? Concrete : Asphalt;
            L.Face(FVector(Xa, Y0, Zt), FVector(Xb, Y0, Zt), FVector(Xb, Y1, Zt), FVector(Xa, Y1, Zt), FVector::UpVector, Col, 100.f);
            L.Face(FVector(Xa, Y0, -Thick), FVector(Xa, Y1, -Thick), FVector(Xb, Y1, -Thick), FVector(Xb, Y0, -Thick), -FVector::UpVector, Under);
            L.Face(FVector(Xa, Y0, -Thick), FVector(Xa, Y0, Zt), FVector(Xa, Y1, Zt), FVector(Xa, Y1, -Thick), -FVector::ForwardVector, Under);   // the broken ends
            L.Face(FVector(Xb, Y0, -Thick), FVector(Xb, Y1, -Thick), FVector(Xb, Y1, Zt), FVector(Xb, Y0, Zt), FVector::ForwardVector, Under);
            if (K == 0) L.Face(FVector(Xa, Y0, -Thick), FVector(Xb, Y0, -Thick), FVector(Xb, Y0, Zt), FVector(Xa, Y0, Zt), -FVector::RightVector, Concrete);
            if (K == Ns - 1) L.Face(FVector(Xa, Y1, -Thick), FVector(Xa, Y1, Zt), FVector(Xb, Y1, Zt), FVector(Xb, Y1, -Thick), FVector::RightVector, Concrete);
            if (K + 1 < Ns)   // where the next strip is broken off shorter, or stands lower (the kerbs), this strip's side shows
            {
                const float Yb = Y1, Zn = Top[K + 1];
                auto Side = [&](float A, float B, float Z0, float Z1, const FVector& N, const FColor& C) { if (B - A > 1.f && Z1 - Z0 > 1.f) L.Face(FVector(A, Yb, Z0), FVector(B, Yb, Z0), FVector(B, Yb, Z1), FVector(A, Yb, Z1), N, C); };
                if (End0[K] < End0[K + 1]) Side(End0[K], End0[K + 1], -Thick, Zt, FVector::RightVector, Under); else Side(End0[K + 1], End0[K], -Thick, Zn, -FVector::RightVector, Under);
                if (End1[K] < End1[K + 1]) Side(Len - End1[K + 1], Len - End1[K], -Thick, Zt, FVector::RightVector, Under); else Side(Len - End1[K], Len - End1[K + 1], -Thick, Zn, -FVector::RightVector, Under);
                const float Xa2 = FMath::Max(End0[K], End0[K + 1]), Xb2 = Len - FMath::Max(End1[K], End1[K + 1]);
                if (Zt > Zn) Side(Xa2, Xb2, Zn, Zt, FVector::RightVector, CurbStone); else if (Zn > Zt) Side(Xa2, Xb2, Zt, Zn, -FVector::RightVector, CurbStone);
            }
        }
        // the paint: the double yellow down the middle, dashed white between the lanes
        {
            const float Xa = 90.f, Xb = Len - 90.f;
            for (const float Y : {-9.f, 9.f}) L.Face(FVector(Xa, Y - 5.f, .6f), FVector(Xb, Y - 5.f, .6f), FVector(Xb, Y + 5.f, .6f), FVector(Xa, Y + 5.f, .6f), FVector::UpVector, Yellow, 100.f);
            for (const float Y : {-192.f, 192.f}) for (float X = 120.f + (Pi ? 210.f : 0.f); X + 300.f < Len - 60.f; X += 900.f)
                L.Face(FVector(X, Y - 6.f, .6f), FVector(X + 300.f, Y - 6.f, .6f), FVector(X + 300.f, Y + 6.f, .6f), FVector(X, Y + 6.f, .6f), FVector::UpVector, White, 100.f);
        }
        // rebar out of the broken ends, a cast-iron pipe out from under the far end, a manhole cover
        for (int32 Sd = 0; Sd < 2; ++Sd) for (int32 B = 0; B < 6; ++B)
        {
            const float Y = R.FRandRange(-520.f, 520.f); int32 Ks = 0; while (Ks + 1 < Ns && Ys[Ks + 1] < Y) ++Ks;
            const float X = Sd ? Len - End1[Ks] : End0[Ks], Out = (Sd ? 1.f : -1.f) * R.FRandRange(18.f, 55.f), Z = -R.FRandRange(12.f, 32.f);
            Bar(L, FVector(X - (Sd ? 10.f : -10.f), Y, Z), FVector(X + Out, Y + R.FRandRange(-8.f, 8.f), Z - R.FRandRange(0.f, 25.f)), 2.2f, Rust);
        }
        Bar(L, FVector(120.f, 230.f, -Thick - 26.f), FVector(Len + 70.f, 250.f, -Thick - 40.f), 40.f, Iron);
        {
            const FVector2D Cover[] = {{0.f, 1.f}, {34.f, 1.f}, {34.f, 0.f}}; L.Lathe(FVector(Len * (Pi ? .45f : .55f), 120.f, 0.f), Cover, 16, K(KMetal, .09f, .09f, .1f));
        }
        // the earth it took with it: a lumpy mass hanging under the slab, deepest in its middle
        {
            constexpr int32 Gx = 14, Gy = 8; const float D = Pi == 0 ? 170.f : 140.f; TArray<int32> Grid;
            for (int32 J = 0; J <= Gy; ++J) for (int32 I = 0; I <= Gx; ++I)
            {
                const float U = float(I) / Gx, V = float(J) / Gy, X = FMath::Lerp(70.f, Len - 70.f, U), Y = FMath::Lerp(-510.f, 510.f, V);
                const float Rr = FMath::Max(FMath::Abs(U * 2.f - 1.f), FMath::Abs(V * 2.f - 1.f)), Hang = D * FMath::Sqrt(FMath::Max(1.f - Rr * Rr, 0.f)) * (.6f + .8f * Desert::Noise(X / 180.f + Pi * 7.f, Y / 180.f));
                const FColor Col = Hang > 70.f ? FColor(120, 92, 70, 255) : FColor(150, 120, 92, 255);
                Grid.Add(Le.Vert(FVector(X, Y, -Thick + 2.f - Hang), -FVector::UpVector, FVector2D(X, Y) / 200.f, Col));
            }
            for (int32 J = 0; J < Gy; ++J) for (int32 I = 0; I < Gx; ++I)
            {
                const int32 A = Grid[J * (Gx + 1) + I], B = A + 1, C = A + Gx + 2, Dd = A + Gx + 1;
                Le.TriFacing(A, B, C, -FVector::UpVector); Le.TriFacing(A, C, Dd, -FVector::UpVector);
            }
            for (int32 St = 0; St < 6; ++St) Stone(Le, FVector(R.FRandRange(150.f, Len - 150.f), R.FRandRange(-400.f, 400.f), -Thick - D * R.FRandRange(.4f, .9f)), FVector(R.FRandRange(25.f, 60.f), R.FRandRange(25.f, 55.f), R.FRandRange(18.f, 40.f)), R.FRandRange(0.f, 9.f), FColor(168, 150, 128, 255));
        }
        // its street things: lamps (lit), the hydrant, the parked car on the west piece
        if (Pi == 0)
        {
            LampAt.Add(P.X.TransformPosition(Post(L, FVector(260.f, 505.f, 15.f), FVector(0, -1, 0))));
            LampAt.Add(P.X.TransformPosition(Post(L, FVector(1320.f, -505.f, 15.f), FVector(0, 1, 0))));
            const FVector2D Hy[] = {{0.f, 82.f}, {9.f, 80.f}, {12.f, 70.f}, {12.f, 60.f}, {14.f, 58.f}, {14.f, 8.f}, {18.f, 6.f}, {18.f, 0.f}};
            const FVector H(820.f, 480.f, 15.f); L.LatheSmooth(H, Hy, 12, Red, 2); Bar(L, H + FVector(-20.f, 0, 50.f), H + FVector(20.f, 0, 50.f), 10.f, Red);
            FMapSurf C; ACityTraffic::Shape(C, ACityTraffic::Sedan, 4, true);
            FBox Bx(ForceInit); for (const FVector& V : C.V) Bx += V;
            const FTransform At(FRotator(0.f, 3.f, 0.f), FVector(640.f, -262.f, 0.f));
            Append(Car, C, At * P.X);
            // its collision: the body to the belt, the cabin over it (he can get up on it)
            FVector Ext = Bx.GetExtent(); const FVector Mid = Bx.GetCenter(); Ext.Y = ACityTraffic::HalfWidth(ACityTraffic::Sedan); const float Belt = FMath::Lerp(Bx.Min.Z, Bx.Max.Z, .6f);
            FMapSurf Bk;
            Bk.Box(FVector(Mid.X, Mid.Y, (Bx.Min.Z + 18.f + Belt) * .5f), FVector(Ext.X * .97f, Ext.Y * .95f, (Belt - Bx.Min.Z - 18.f) * .5f), 0.f, FColor::White);
            Bk.Box(FVector(Mid.X - Ext.X * .05f, Mid.Y, (Belt + Bx.Max.Z) * .5f), FVector(Ext.X * .45f, Ext.Y * .82f, (Bx.Max.Z - Belt) * .5f), 0.f, FColor::White);
            Append(Block, Bk, At * P.X);
            ++E1Cars;
        }
        else
        {
            LampAt.Add(P.X.TransformPosition(Post(L, FVector(900.f, 505.f, 15.f), FVector(0, -1, 0))));
        }
        Append(Street, L, P.X); Append(Earth, Le, P.X);
        ++SlabPieces;
    }
    Emit(TEXT("DesertE1Slab"), Street, TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"), true, true);
    Emit(TEXT("DesertE1SlabEarth"), Earth, TEXT("M_DesertRock"), false, true);
    Emit(TEXT("DesertE1Car"), Car, TEXT("/Game/Art/City/M_CityCar.M_CityCar"), false, true);
    if (UProceduralMeshComponent* Bm = Emit(TEXT("DesertE1CarBlock"), Block, TEXT("M_DesertRock"), true, false)) { Bm->SetVisibility(false); Bm->SetHiddenInGame(true); }
    for (const FVector& At : LampAt)
    {
        auto* Lp = NewObject<UPointLightComponent>(this); Lp->SetupAttachment(RootComponent); Lp->SetRelativeLocation(At); Lp->SetMobility(EComponentMobility::Movable);
        Lp->SetIntensityUnits(ELightUnits::Candelas); Lp->SetIntensity(380.f); Lp->SetAttenuationRadius(1500.f); Lp->SetLightColor(FLinearColor(1.f, .68f, .38f));
        Lp->SetSourceRadius(12.f); Lp->SetCastShadows(false); Lp->RegisterComponent(); Lp->SetVisibility(false); Day.Add(Lp); ++SlabLamps;
    }
    // ---- the 2D map's ruins, scrub, outcrops' rubble: the hub's kind of stone
    {
        FMapSurf S; const FColor Dressed(232, 214, 186, 0), Twig(104, 86, 64, 0), Dry(132, 118, 74, 0);
        auto G = [](float X, float Y) { return Desert::SandZ(X, Y); };
        for (int32 I = 0; I < E1FloorN; ++I)
        {
            const float X = E1Floor[I][0], Y = E1Floor[I][1]; if (Desert::Tear(X, Y) > .2f) continue;
            for (int32 Q = 0; Q < 4; ++Q)
            {
                if (Desert::Noise(X / 300.f + Q, Y / 300.f) < .3f) continue;   // (drifted over)
                const float Qx = X + (Q % 2 ? 56.f : -56.f), Qy = Y + (Q / 2 ? 56.f : -56.f);
                S.Box(FVector(Qx, Qy, G(Qx, Qy) - 2.f), FVector(R.FRandRange(46.f, 53.f), R.FRandRange(46.f, 53.f), 6.f), R.FRandRange(-4.f, 4.f), Dressed);
            }
        }
        for (int32 I = 0; I < E1WallN; ++I)
        {
            const float X = E1Wall[I][0], Y = E1Wall[I][1], H = Desert::Noise(X / 500.f, Y / 500.f) < .35f ? R.FRandRange(50.f, 110.f) : R.FRandRange(140.f, 330.f);
            S.Box(FVector(X, Y, G(X, Y) - 30.f + (H + 30.f) * .5f), FVector(112.f, 112.f, (H + 30.f) * .5f) * FVector(R.FRandRange(.7f, 1.f), R.FRandRange(.7f, 1.f), 1.f), 0.f, Dressed);
            ++E1Walls;
        }
        for (int32 I = 0; I < E1ColumnN; ++I)
        {
            const float X = E1Column[I][0], Y = E1Column[I][1], Ht = R.FRandRange(260.f, 640.f), Rad = 42.f, Z = G(X, Y) - 60.f;
            const FVector2D Prof[] = {FVector2D(Rad * .93f, Ht), FVector2D(Rad, Ht * .6f), FVector2D(Rad * 1.05f, 60.f), FVector2D(Rad * 1.25f, 40.f), FVector2D(Rad * 1.3f, 0.f)};
            S.Lathe(FVector(X, Y, Z), Prof, 16, Dressed); S.Box(FVector(X, Y, Z + Ht + 2.f), FVector(Rad * .9f, Rad * .9f, 3.f), R.FRandRange(0.f, 90.f), Dressed);
            ++E1Columns;
        }
        for (int32 I = 0; I < E1FallenN; ++I) { const float X = E1Fallen[I][0], Y = E1Fallen[I][1]; S.Box(FVector(X, Y, G(X, Y) + 16.f), FVector(R.FRandRange(110.f, 180.f), 42.f, 40.f), R.FRandRange(0.f, 180.f), Dressed); }
        for (int32 I = 0; I < E1BlockN; ++I)
            for (int32 B = 0; B < 3; ++B)
            {
                const float X = E1Block[I][0] + R.FRandRange(-90.f, 90.f), Y = E1Block[I][1] + R.FRandRange(-90.f, 90.f); const FVector Half(R.FRandRange(35.f, 60.f), R.FRandRange(28.f, 45.f), R.FRandRange(22.f, 34.f));
                if (Desert::Tear(X, Y) < .2f) S.Box(FVector(X, Y, G(X, Y) + Half.Z * .6f), Half, R.FRandRange(0.f, 90.f), Dressed);
            }
        Emit(TEXT("DesertE1Ruins"), S, TEXT("M_DesertRock"), true, true);
        FMapSurf Sc;
        auto Bush = [&](float X, float Y, float Size)
        {
            const float Z = G(X, Y) - 4.f; const int32 Stems = R.RandRange(7, 11);
            for (int32 Kk = 0; Kk < Stems; ++Kk)
            {
                const float A = R.FRandRange(0.f, UE_TWO_PI), Out = R.FRandRange(.35f, 1.f), Up = R.FRandRange(.5f, 1.f);
                const FVector Base(X + R.FRandRange(-6.f, 6.f), Y + R.FRandRange(-6.f, 6.f), Z), Tip = Base + FVector(FMath::Cos(A) * Out, FMath::Sin(A) * Out, Up).GetSafeNormal() * Size * R.FRandRange(.7f, 1.1f);
                const FVector Mid = (Base + Tip) * .5f + FVector(R.FRandRange(-8.f, 8.f), R.FRandRange(-8.f, 8.f), R.FRandRange(0.f, 8.f));
                const FVector Pts[] = {Base, Mid, Tip}; Sc.Pipe(Pts, 1.6f, .4f, 4, 2, Twig, R.FRandRange(0.f, 9.f));
                if (R.FRand() < .7f) Stone(Sc, Tip, FVector(Size * .1f, Size * .1f, Size * .07f), R.FRandRange(0.f, 9.f), Dry);
            }
            ++E1Bushes;
        };
        for (int32 I = 0; I < E1ScrubN; ++I) { const float X = E1Scrub[I][0], Y = E1Scrub[I][1]; AddTail(X, Y, 34.f); if (Desert::Tear(X, Y) < .2f) Bush(X, Y, R.FRandRange(45.f, 70.f)); }
        // the map's ',' cells: sparse dry grass and the odd small bush
        for (int32 I = 0; I < E1GrassN; ++I) { const float X = E1Grass[I][0] + R.FRandRange(-80.f, 80.f), Y = E1Grass[I][1] + R.FRandRange(-80.f, 80.f); if (I % 3 == 0 && Desert::Tear(X, Y) < .2f) Bush(X, Y, R.FRandRange(22.f, 38.f)); }
        UProceduralMeshComponent* M = Emit(TEXT("DesertE1Scrub"), Sc, TEXT("M_DesertPaint"), false, true); M->SetCullDistance(16000.f);
    }
    // ---- the rain: streaks over the slab only, and its sound there
    {
        UStaticMesh* Quad = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
        UMaterialInterface* RainMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityRain.M_CityRain")); Missing += !RainMat || !Quad;
        Rain = NewObject<UInstancedStaticMeshComponent>(this, TEXT("DesertE1Rain"));
        Rain->SetupAttachment(RootComponent); Rain->SetStaticMesh(Quad); Rain->SetMobility(EComponentMobility::Movable); Rain->SetMaterial(0, RainMat);
        Rain->SetCollisionEnabled(ECollisionEnabled::NoCollision); Rain->SetCastShadow(false); Rain->SetUsingAbsoluteLocation(true); Rain->SetUsingAbsoluteRotation(true); Rain->SetUsingAbsoluteScale(true);
        Rain->bNeverDistanceCull = true; Rain->RegisterComponent(); Rain->SetVisibility(false);
        constexpr int32 N = 1400; Drops.SetNum(N);
        TArray<FTransform> Zero; Zero.Init(FTransform(FQuat::Identity, GetActorLocation(), FVector::ZeroVector), N); Rain->AddInstances(Zero, false, true);
        for (FVector& D : Drops) D = RainBoxPoint(R, true);
        if (USoundWave* Wave = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_StormRain_00.SFX_StormRain_00")))
        {
            Wave->bLooping = true; RainSound = NewObject<UAudioComponent>(this); RainSound->SetupAttachment(RootComponent);
            RainSound->SetRelativeLocation(FVector(30950.f, SlabY, Pieces()[0].X.GetLocation().Z + 150.f)); RainSound->bAutoActivate = false; RainSound->bAutoDestroy = false; RainSound->bAllowSpatialization = true;
            RainSound->bOverrideAttenuation = true; RainSound->AttenuationOverrides.bAttenuate = true; RainSound->AttenuationOverrides.bSpatialize = true;
            RainSound->AttenuationOverrides.AttenuationShape = EAttenuationShape::Box; RainSound->AttenuationOverrides.AttenuationShapeExtents = FVector(1600.f, 600.f, 800.f); RainSound->AttenuationOverrides.FalloffDistance = 2600.f;
            RainSound->SetSound(Wave); RainSound->SetVolumeMultiplier(.5f); RainSound->RegisterComponent(); Loops.Add(RainSound);
        }
        else ++Missing;
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E1 torn=%d pieces=%d lamps=%d cars=%d walls=%d columns=%d scrub=%d drops=%d slab_w=%s slab_e=%s"), TornEdges, SlabPieces, SlabLamps, E1Cars, E1Walls, E1Columns, E1Bushes, Drops.Num(),
        *Pieces()[0].X.GetLocation().ToCompactString(), *Pieces().Last().X.GetLocation().ToCompactString());
}

/** A point in the rain's box over the slab (desert frame): anywhere in it, or (bTop) up at its top. */
FVector ADesertSetting::RainBoxPoint(FRandomStream& R, bool bAnywhere) const
{
    const float X = R.FRandRange(29380.f, 32560.f), Y = R.FRandRange(SlabY - SlabHalfW - 60.f, SlabY + SlabHalfW + 60.f); const float Floor = FMath::Max(Desert::SlabTop(X, Y), Desert::SandZ(X, Y));
    const float Base = Pieces()[0].X.GetLocation().Z;
    return FVector(X, Y, bAnywhere ? R.FRandRange(FMath::Max(Floor, Base - 300.f), Base + 1500.f) : Base + R.FRandRange(1100.f, 1500.f));
}

void ADesertSetting::TickEastRain(float Dt)
{
    if (!Rain || !Drops.Num()) return;
    FVector Eye = GetActorLocation();
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) if (PC->PlayerCameraManager) Eye = PC->PlayerCameraManager->GetCameraLocation();
    const FVector EyeL = DesertLocal(Eye); const bool bNear = FVector2D::Distance(FVector2D(EyeL), FVector2D(30950.f, SlabY)) < 6000.f;
    if (Rain->IsVisible() != bNear) Rain->SetVisibility(bNear);
    if (!bNear) { RainShown = 0; return; }
    static FRandomStream Rr(1217);
    const FVector Fall(30.f, 12.f, -1000.f);
    TArray<FTransform> Xf; Xf.SetNum(Drops.Num()); int32 Shown = 0; RainOutside = 0;
    for (int32 I = 0; I < Drops.Num(); ++I)
    {
        FVector& D = Drops[I]; D += Fall * Dt;
        const float Floor = FMath::Max(Desert::SlabTop(D.X, D.Y), Desert::SandZ(D.X, D.Y));
        if (D.Z < Floor || D.Z < -1000.f) D = RainBoxPoint(Rr, false);
        if (FMath::Abs(D.Y - SlabY) > SlabHalfW + 120.f || D.X < 29300.f || D.X > 32650.f) ++RainOutside;
        const FVector W = DesertWorld(D), Rel = W - Eye;
        if (Rel.SizeSquared() > 3000.f * 3000.f || Rel.SizeSquared() < 150.f * 150.f) { Xf[I] = FTransform(FQuat::Identity, W, FVector::ZeroVector); continue; }
        const FVector Along = Fall.GetSafeNormal(); FVector Side = FVector::CrossProduct(Along, Rel).GetSafeNormal(); if (Side.IsNearlyZero()) Side = FVector::RightVector;
        const FMatrix M(Side, Along, FVector::CrossProduct(Side, Along), FVector::ZeroVector);
        const float Wd = FMath::Lerp(.8f, 2.6f, FMath::Clamp(float(Rel.Size()) / 1600.f, 0.f, 1.f));
        Xf[I] = FTransform(M.ToQuat(), W, FVector(Wd / 100.f, .7f, 1.f)); ++Shown;
    }
    Rain->BatchUpdateInstancesTransforms(0, Xf, true, true, true);
    RainShown = Shown;
}

// ---- E2, the jungle wedge (2026-12-17): the 2D game's desert_east_2. A wedge of Chult's jungle pushed into its north half (its floor,
// its trees, ferns, a stream, snakes in the cover), the city's road come back as debris out of the west edge, scattered Astral scars
// rather than one tear (none of them blocks), the hub's kind of ruins, scrub and dunes.
void ADesertSetting::BuildEast2()
{
    FRandomStream R(20261218);
    const float Xa = E2X0 - Tile, Xb = E2X0 + E2W * Tile, Ya = E2Y0 - E2H * Tile, Yb = E2Y0 + Tile;
    { const int32 Before = TornEdges; BuildTorn(Xa, Xb, Ya, Yb, TEXT("DesertE2"), 120.f); E2Torn = TornEdges - Before; }
    auto G = [](float X, float Y) { return Desert::SandZ(X, Y); };
    auto Normal = [&](float X, float Y) { constexpr float E = 50.f; return FVector(G(X - E, Y) - G(X + E, Y), G(X, Y - E) - G(X, Y + E), 2.f * E).GetSafeNormal(); };
    // ---- the jungle's floor: Chult's own ground over the sand where its cells are, its ragged edge sinking under the sand
    {
        FMapSurf S; constexpr float Step = 100.f; const int32 Nx = FMath::CeilToInt((Xb - Xa) / Step), Ny = FMath::CeilToInt((Yb - Ya) / Step);
        TArray<int32> Idx; Idx.Init(-1, (Nx + 1) * (Ny + 1));
        for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I)
        {
            const float X = Xa + I * Step, Y = Ya + J * Step, Jg = Desert::Jungle(X, Y); if (Jg < .02f || Desert::Tear(X, Y) > .45f) continue;
            const float Edge = Jg + .25f * (Desert::Noise(X / 260.f + 2.f, Y / 260.f) - .5f);
            Idx[J * (Nx + 1) + I] = S.Vert(FVector(X, Y, G(X, Y) + FMath::Lerp(-14.f, 3.f, FMath::SmoothStep(.1f, .35f, Edge)) + 9.f * FMath::SmoothStep(.1f, .5f, Desert::Stream(X, Y))), Normal(X, Y), FVector2D(X, Y) / 420.f, FColor::White);
        }
        for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
        {
            const int32 A = Idx[J * (Nx + 1) + I], B = Idx[J * (Nx + 1) + I + 1], C = Idx[(J + 1) * (Nx + 1) + I + 1], D = Idx[(J + 1) * (Nx + 1) + I];
            if (A < 0 || B < 0 || C < 0 || D < 0) continue;
            S.TriFacing(A, B, C, FVector::UpVector); S.TriFacing(A, C, D, FVector::UpVector);
        }
        Emit(TEXT("DesertE2JungleFloor"), S, TEXT("/Game/Art/Cutscenes/FallToChult/M_FallGround.M_FallGround"), false, true);
    }
    // ---- the stream: its water in the channel sunk into the jungle floor, running south
    {
        FMapSurf S; constexpr float Step = 75.f; const int32 Nx = FMath::CeilToInt((Xb - Xa) / Step), Ny = FMath::CeilToInt((Yb - Ya) / Step);
        TArray<int32> Idx; Idx.Init(-1, (Nx + 1) * (Ny + 1));
        for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I)
        {
            const float X = Xa + I * Step, Y = Ya + J * Step, Sm = Desert::Stream(X, Y); if (Sm < .4f) continue;
            const float Level = G(X, Y) + 60.f * FMath::SmoothStep(.1f, .75f, Sm) - 36.f;
            Idx[J * (Nx + 1) + I] = S.Vert(FVector(X, Y, Level), FVector::UpVector, FVector2D(X / 300.f, Y / 300.f), FColor::White); ++E2StreamCells;
        }
        for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
        {
            const int32 A = Idx[J * (Nx + 1) + I], B = Idx[J * (Nx + 1) + I + 1], C = Idx[(J + 1) * (Nx + 1) + I + 1], D = Idx[(J + 1) * (Nx + 1) + I];
            if (A < 0 || B < 0 || C < 0 || D < 0) continue;
            S.TriFacing(A, B, C, FVector::UpVector); S.TriFacing(A, C, D, FVector::UpVector);
        }
        Emit(TEXT("DesertE2Stream"), S, TEXT("/Game/Art/ChultTerrain/M_ChultStream.M_ChultStream"), false, false);
    }
    // ---- Chult's trees on the dense growth (the map's own, and more), its ferns and shrubs over the jungle floor, a few mossy rocks
    {
        auto Ism = [&](const TCHAR* Path, bool bCollide, float Cull) -> UInstancedStaticMeshComponent*
        {
            UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, Path); if (!SM) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), Path); return nullptr; }
            auto* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetStaticMesh(SM); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable);
            C->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); if (Cull > 0.f) C->SetCullDistances(0, Cull);
            C->RegisterComponent(); return C;
        };
        UInstancedStaticMeshComponent* Tree = Ism(TEXT("/Game/Art/ChultNature/SM_ChultIslandTree.SM_ChultIslandTree"), false, 0.f);
        UInstancedStaticMeshComponent* Trunk = Ism(TEXT("/Game/Art/ChultNature/SM_ChultIslandTrunkCollision.SM_ChultIslandTrunkCollision"), true, 0.f); if (Trunk) Trunk->SetHiddenInGame(true);
        auto PlaceTree = [&](float X, float Y)
        {
            if (Desert::Tear(X, Y) > .15f || Desert::Stream(X, Y) > .3f || Desert::EastWalkE2(X, Y) < 150.f) return;
            const FTransform T(FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), FVector(X, Y, G(X, Y) - 30.f), FVector(R.FRandRange(.42f, .62f)));
            if (Tree) Tree->AddInstance(T, false); if (Trunk) Trunk->AddInstance(T, false); ++E2Trees;
        };
        for (int32 I = 0; I < E2TreeN; ++I) PlaceTree(E2Tree[I][0] + R.FRandRange(-60.f, 60.f), E2Tree[I][1] + R.FRandRange(-60.f, 60.f));
        for (int32 Ro = 0; Ro < E2H; ++Ro) for (int32 Co = 0; Co < E2W; ++Co)
            if (E2Mask[Ro][Co] == 'G' && R.FRand() < .22f) PlaceTree(E2X0 + Co * Tile + R.FRandRange(-90.f, 90.f), E2Y0 - Ro * Tile + R.FRandRange(-90.f, 90.f));
        UInstancedStaticMeshComponent* Fern[6] = {};
        for (int32 K = 0; K < 4; ++K) Fern[K] = Ism(*FString::Printf(TEXT("/Game/Art/ChultNature/SM_ChultFern%d.SM_ChultFern%d"), K, K), false, 9000.f);
        Fern[4] = Ism(TEXT("/Game/Art/Cutscenes/FallToChult/SM_FallElephantEar.SM_FallElephantEar"), false, 9000.f);
        Fern[5] = Ism(TEXT("/Game/Art/Cutscenes/FallToChult/SM_FallShrub.SM_FallShrub"), false, 9000.f);
        auto PlaceFern = [&](float X, float Y, float Big)
        {
            if (Desert::Tear(X, Y) > .2f || Desert::Stream(X, Y) > .45f || Desert::Jungle(X, Y) < .3f) return;
            const int32 K = R.RandRange(0, 5); if (!Fern[K]) return;
            Fern[K]->AddInstance(FTransform(FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), FVector(X, Y, G(X, Y) - 4.f), FVector(R.FRandRange(1.3f, 2.3f) * Big * (K < 4 ? 1.f : .6f))), false); ++E2Ferns;
        };
        for (int32 Ro = 0; Ro < E2H; ++Ro) for (int32 Co = 0; Co < E2W; ++Co)
        {
            const char Ch = E2Mask[Ro][Co]; if (Ch != 'J' && Ch != 'G' && Ch != 'S') continue;
            const int32 N = Ch == 'G' ? 3 : Ch == 'S' ? 1 : 2;
            for (int32 K = 0; K < N; ++K) PlaceFern(E2X0 + Co * Tile + R.FRandRange(-110.f, 110.f), E2Y0 - Ro * Tile + R.FRandRange(-110.f, 110.f), 1.f);
        }
        for (int32 I = 0; I < E2BushN; ++I) PlaceFern(E2Bush[I][0], E2Bush[I][1], 1.4f);
        for (int32 I = 0; I < 6; ++I)
        {
            const int32 P = R.RandRange(0, E2TreeN - 1); const float X = E2Tree[P][0] + R.FRandRange(-300.f, 300.f), Y = E2Tree[P][1] + R.FRandRange(-300.f, 300.f);
            if (UInstancedStaticMeshComponent* Rock = Desert::Tear(X, Y) < .1f ? Ism(*FString::Printf(TEXT("/Game/Art/ChultNature/SM_ChultRock%d.SM_ChultRock%d"), I % 6, I % 6), true, 0.f) : nullptr)
                Rock->AddInstance(FTransform(FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), FVector(X, Y, G(X, Y) - 20.f), FVector(R.FRandRange(.6f, 1.f))), false);
        }
    }
    // ---- the city's road come back: slabs of it heaved and broken among the sand, out of the west edge, its lanes painted
    {
        FMapSurf S;
        for (int32 Ro = 0; Ro + 1 < E2H; Ro += 2) for (int32 Co = 0; Co + 1 < E2W; Co += 2)
        {
            int32 N = 0; for (int32 Dr = 0; Dr < 2; ++Dr) for (int32 Dc = 0; Dc < 2; ++Dc) N += E2Mask[Ro + Dr][Co + Dc] == 'R';
            if (N < 2) continue;
            const float X = E2X0 + (Co + .5f) * Tile + R.FRandRange(-30.f, 30.f), Y = E2Y0 - (Ro + .5f) * Tile + R.FRandRange(-30.f, 30.f);
            if (Desert::Tear(X, Y) > .2f) continue;
            const float Hx = R.FRandRange(170.f, 225.f), Hy = R.FRandRange(150.f, 215.f);
            const FTransform T(FRotator(R.FRandRange(-7.f, 7.f), R.FRandRange(-9.f, 9.f), R.FRandRange(-6.f, 6.f)), FVector(X, Y, G(X, Y) + R.FRandRange(8.f, 22.f)));
            FMapSurf P; P.Box(FVector(0, 0, -24.f), FVector(Hx, Hy, 24.f), 0.f, Asphalt);
            // the lane paint where the map draws it ('≡'): a dashed white line along the slab
            for (int32 L = 0; L < E2LaneN; ++L) if (FMath::Abs(E2Lane[L][1] - Y) < Hy && FMath::Abs(E2Lane[L][0] - X) < Hx) { P.Box(FVector(0, E2Lane[L][1] - Y, 1.f), FVector(Hx * .4f, 6.f, .6f), 0.f, White); break; }
            Append(S, P, T); ++E2Debris;
            {   // (2026-12-23) the city's slick round each slab, low
                TArray<FVector> Rim; for (const FVector2D& Q : {FVector2D(-1, -1), FVector2D(1, -1), FVector2D(1, 1), FVector2D(-1, 1)}) Rim.Add(T.TransformPosition(FVector(Q.X * (Hx + 6.f), Q.Y * (Hy + 6.f), -22.f)));
                VeilLine(2, Rim, 62.f, true);
            }
        }
        Emit(TEXT("DesertE2Road"), S, TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"), true, true);
    }
    // ---- the ruins, scrub and grass: as E1's
    {
        FMapSurf S; const FColor Dressed(232, 214, 186, 0), Twig(104, 86, 64, 0), Dry(132, 118, 74, 0);
        for (int32 I = 0; I < E2FloorN; ++I)
        {
            const float X = E2Floor[I][0], Y = E2Floor[I][1]; if (Desert::Tear(X, Y) > .2f) continue;
            for (int32 Q = 0; Q < 4; ++Q)
            {
                if (Desert::Noise(X / 300.f + Q, Y / 300.f + 4.f) < .3f) continue;
                const float Qx = X + (Q % 2 ? 56.f : -56.f), Qy = Y + (Q / 2 ? 56.f : -56.f);
                S.Box(FVector(Qx, Qy, G(Qx, Qy) - 2.f), FVector(R.FRandRange(46.f, 53.f), R.FRandRange(46.f, 53.f), 6.f), R.FRandRange(-4.f, 4.f), Dressed);
            }
        }
        for (int32 I = 0; I < E2WallN; ++I)
        {
            const float X = E2Wall[I][0], Y = E2Wall[I][1], H = Desert::Noise(X / 500.f, Y / 500.f + 2.f) < .35f ? R.FRandRange(50.f, 110.f) : R.FRandRange(140.f, 330.f);
            S.Box(FVector(X, Y, G(X, Y) - 30.f + (H + 30.f) * .5f), FVector(112.f, 112.f, (H + 30.f) * .5f) * FVector(R.FRandRange(.7f, 1.f), R.FRandRange(.7f, 1.f), 1.f), 0.f, Dressed); ++E2Walls;
        }
        for (int32 I = 0; I < E2ColumnN; ++I)
        {
            const float X = E2Column[I][0], Y = E2Column[I][1], Ht = R.FRandRange(260.f, 640.f), Rad = 42.f, Z = G(X, Y) - 60.f;
            const FVector2D Prof[] = {FVector2D(Rad * .93f, Ht), FVector2D(Rad, Ht * .6f), FVector2D(Rad * 1.05f, 60.f), FVector2D(Rad * 1.25f, 40.f), FVector2D(Rad * 1.3f, 0.f)};
            S.Lathe(FVector(X, Y, Z), Prof, 16, Dressed); S.Box(FVector(X, Y, Z + Ht + 2.f), FVector(Rad * .9f, Rad * .9f, 3.f), R.FRandRange(0.f, 90.f), Dressed);
        }
        for (int32 I = 0; I < E2FallenN; ++I) { const float X = E2Fallen[I][0], Y = E2Fallen[I][1]; S.Box(FVector(X, Y, G(X, Y) + 16.f), FVector(R.FRandRange(110.f, 180.f), 42.f, 40.f), R.FRandRange(0.f, 180.f), Dressed); }
        for (int32 I = 0; I < E2BlockN; ++I)
            for (int32 B = 0; B < 3; ++B)
            {
                const float X = E2Block[I][0] + R.FRandRange(-90.f, 90.f), Y = E2Block[I][1] + R.FRandRange(-90.f, 90.f); const FVector Half(R.FRandRange(35.f, 60.f), R.FRandRange(28.f, 45.f), R.FRandRange(22.f, 34.f));
                if (Desert::Tear(X, Y) < .2f) S.Box(FVector(X, Y, G(X, Y) + Half.Z * .6f), Half, R.FRandRange(0.f, 90.f), Dressed);
            }
        Emit(TEXT("DesertE2Ruins"), S, TEXT("M_DesertRock"), true, true);
        FMapSurf Sc;
        auto Bush = [&](float X, float Y, float Size)
        {
            const float Z = G(X, Y) - 4.f; const int32 Stems = R.RandRange(7, 11);
            for (int32 Kk = 0; Kk < Stems; ++Kk)
            {
                const float A = R.FRandRange(0.f, UE_TWO_PI), Out = R.FRandRange(.35f, 1.f), Up = R.FRandRange(.5f, 1.f);
                const FVector Base(X + R.FRandRange(-6.f, 6.f), Y + R.FRandRange(-6.f, 6.f), Z), Tip = Base + FVector(FMath::Cos(A) * Out, FMath::Sin(A) * Out, Up).GetSafeNormal() * Size * R.FRandRange(.7f, 1.1f);
                const FVector Mid = (Base + Tip) * .5f + FVector(R.FRandRange(-8.f, 8.f), R.FRandRange(-8.f, 8.f), R.FRandRange(0.f, 8.f));
                const FVector Pts[] = {Base, Mid, Tip}; Sc.Pipe(Pts, 1.6f, .4f, 4, 2, Twig, R.FRandRange(0.f, 9.f));
                if (R.FRand() < .7f) Stone(Sc, Tip, FVector(Size * .1f, Size * .1f, Size * .07f), R.FRandRange(0.f, 9.f), Dry);
            }
        };
        for (int32 I = 0; I < E2ScrubN; ++I) { const float X = E2Scrub[I][0], Y = E2Scrub[I][1]; AddTail(X, Y, 34.f); if (Desert::Tear(X, Y) < .2f) Bush(X, Y, R.FRandRange(45.f, 70.f)); }
        for (int32 I = 0; I < E2GrassN; ++I) { const float X = E2Grass[I][0] + R.FRandRange(-80.f, 80.f), Y = E2Grass[I][1] + R.FRandRange(-80.f, 80.f); if (I % 3 == 0 && Desert::Tear(X, Y) < .2f) Bush(X, Y, R.FRandRange(22.f, 38.f)); }
        UProceduralMeshComponent* M = Emit(TEXT("DesertE2Scrub"), Sc, TEXT("M_DesertPaint"), false, true); M->SetCullDistance(16000.f);
    }
    // ---- the snakes in the jungle's cover: Chult's, each kept to the ground round its post
    for (int32 I = 0; I < E2SnakeN; ++I)
    {
        FTempleSnakePost P; P.bDesert = true; P.bWander = I % 2 == 0;
        const float X = E2Snake[I][0], Y = E2Snake[I][1];
        P.Feet = DesertWorld(FVector(X, Y, G(X, Y))); P.Yaw = R.FRandRange(0.f, 360.f);
        P.Leash = FBox2D(FVector2D(X - 420.f, Y - 420.f), FVector2D(X + 420.f, Y + 420.f));
        if (ATempleSnake* Sn = ATempleSnake::SpawnAt(GetWorld(), P)) { E2SnakeActors.Add(Sn); ++E2Snakes; }
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E2 torn=%d trees=%d ferns=%d stream=%d debris=%d walls=%d snakes=%d"), E2Torn, E2Trees, E2Ferns, E2StreamCells, E2Debris, E2Walls, E2Snakes);
}
