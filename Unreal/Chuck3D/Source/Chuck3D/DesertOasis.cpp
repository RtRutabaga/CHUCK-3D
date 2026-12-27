// The oasis made lush (Claude, 2026-12-19; the user: "I want the oasis to be more stunning, consult other games for inspo").
// After the desert oases of Assassin's Creed Origins (Siwa's palm groves round clear turquoise water), Breath of the Wild's
// Gerudo springs and Journey's warm light: a grove of full date palms instead of a few thin ones (trunks ringed with old leaf
// bases, some leaning out over the water, crowns of arching pinnate fronds with yellowing tips, a skirt of dead fronds hanging
// under the crown, dates hanging orange; young palms low among them), papyrus standing in the shallows, water lilies and a
// few lotus flowers on the water, flowering oleander and thick grass on the bank, dragonflies darting over the water.
// All procedural on M_DesertPaint (vertex colour, two-sided). The 2D map's nine palm cells keep a palm each.
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "DesertAreasData.h"
#include "FeyMesh.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

using namespace DesertAreasData;

namespace
{
    float OGround(float X, float Y) { return Desert::SandZ(X, Y); }
    FColor Paint(int32 R, int32 G, int32 B) { return FColor(uint8(FMath::Clamp(R, 0, 255)), uint8(FMath::Clamp(G, 0, 255)), uint8(FMath::Clamp(B, 0, 255)), 0); }
    FColor Shade(const FColor& C, float K) { return Paint(int32(C.R * K), int32(C.G * K), int32(C.B * K)); }
    FColor Mix(const FColor& A, const FColor& B, float T) { return Paint(int32(FMath::Lerp(float(A.R), float(B.R), T)), int32(FMath::Lerp(float(A.G), float(B.G), T)), int32(FMath::Lerp(float(A.B), float(B.B), T))); }
    const FVector2D PoolMid(-15500.f, 1800.f);
    // (M_DesertPaint decodes its vertex colour as sRGB: these render as written. Keep trunks and fronds bright enough to hold
    // their colour against the backlit, blue-sky shade of late afternoon, or they read as navy silhouettes.)
    void Tri(FMapSurf& S, const FVector& A, const FVector& B, const FVector& C, const FColor& Col)
    {
        const FVector N = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
        const int32 I = S.Vert(A, N, FVector2D::ZeroVector, Col), J = S.Vert(B, N, FVector2D(1, 0), Col), K = S.Vert(C, N, FVector2D(0, 1), Col);
        S.T.Append({I, K, J});
    }
    // a thin strip along points (stalks, blades, a frond's midrib), Wf its half width
    void Ribbon(FMapSurf& S, TArrayView<const FVector> P, const FVector& Side, TFunctionRef<float(float)> Wf, const FColor& Col0, const FColor& Col1)
    {
        TArray<int32> L, R;
        for (int32 I = 0; I < P.Num(); ++I)
        {
            const float T = float(I) / FMath::Max(1, P.Num() - 1); const FVector Along = (P[FMath::Min(I + 1, P.Num() - 1)] - P[FMath::Max(I - 1, 0)]).GetSafeNormal();
            const FVector N = FVector::CrossProduct(Along, Side).GetSafeNormal(); const FColor C = Mix(Col0, Col1, T);
            L.Add(S.Vert(P[I] - Side * Wf(T), N, FVector2D(0, T), C)); R.Add(S.Vert(P[I] + Side * Wf(T), N, FVector2D(1, T), C));
        }
        for (int32 I = 0; I + 1 < P.Num(); ++I) S.T.Append({L[I], R[I + 1], R[I], L[I], L[I + 1], R[I + 1]});
    }

    // ---- a date palm: Base on the ground, Height to the crown, leaning Lean degrees toward LeanDir (bending upright again above)
    void DatePalm(FMapSurf& Trunk, FMapSurf& Leaves, FRandomStream& R, const FVector& Base, float Height, const FVector& LeanDir, float Lean, bool bYoung)
    {
        const FVector Up(0, 0, 1);
        const float Off = Height * FMath::Tan(FMath::DegreesToRadians(Lean));
        auto Spine = [&](float T) { return Base + Up * Height * T + LeanDir * Off * (T - .35f * T * T); };
        FVector Crown = Spine(1.f);
        if (!bYoung)
        {
            // the trunk: rings of old leaf bases, alternately proud and sunk (its zigzag edge), flared at the foot
            const int32 Rings = FMath::Max(8, FMath::RoundToInt(Height / 13.f)); constexpr int32 Sides = 9;
            const FColor Dark = Paint(150, 112, 76), Light = Paint(192, 152, 106), Fibre = Paint(198, 160, 108);
            TArray<int32> Prev;
            for (int32 K = 0; K <= Rings; ++K)
            {
                const float T = float(K) / Rings; const FVector C = Spine(T), Ax = (Spine(FMath::Min(T + .01f, 1.f)) - Spine(FMath::Max(T - .01f, 0.f))).GetSafeNormal();
                const FVector Xa = FVector::CrossProduct(Ax, FVector(0, 1, 0)).GetSafeNormal(), Ya = FVector::CrossProduct(Ax, Xa);
                const float Rr = (FMath::Lerp(21.f, 16.f, T) + 11.f * FMath::Exp(-T * 14.f)) * (K % 2 ? .93f : 1.07f) * (Height / 800.f * .35f + .75f);
                const FColor Col = T > .9f ? Fibre : Shade(K % 2 ? Dark : Light, .92f + .16f * R.FRand());
                TArray<int32> Cur;
                for (int32 J = 0; J < Sides; ++J)
                {
                    const float A = UE_TWO_PI * J / Sides + K * .35f; const FVector D = Xa * FMath::Cos(A) + Ya * FMath::Sin(A);
                    Cur.Add(Trunk.Vert(C + D * Rr * (1.f + .05f * FMath::Sin(A * 3.f + K)), D, FVector2D(float(J) / Sides, T), Col));
                }
                if (Prev.Num()) for (int32 J = 0; J < Sides; ++J) Trunk.T.Append({Prev[J], Cur[(J + 1) % Sides], Cur[J], Prev[J], Prev[(J + 1) % Sides], Cur[(J + 1) % Sides]});
                Prev = Cur;
            }
        }
        else Crown = Base + Up * Height;
        // the crown's fronds: the youngest upright in the middle, the oldest out and down, arching under their own weight
        const int32 N = bYoung ? R.RandRange(10, 14) : R.RandRange(22, 28);
        const float Scale = bYoung ? R.FRandRange(.5f, .7f) : FMath::Clamp(Height / 800.f, .8f, 1.15f);
        const FColor Green = Paint(92, 140, 52), Tip = Paint(150, 166, 74), Old = Paint(196, 172, 96);
        for (int32 I = 0; I < N; ++I)
        {
            const float U = float(I) / (N - 1), Az = I * 2.39996f + R.FRandRange(-.15f, .15f);
            const float El = FMath::DegreesToRadians(FMath::Lerp(bYoung ? 78.f : 72.f, bYoung ? 8.f : -28.f, FMath::Pow(U, .8f)) + R.FRandRange(-6.f, 6.f));
            const float L = Scale * R.FRandRange(300.f, 400.f) * (bYoung ? 1.f : FMath::Lerp(.8f, 1.08f, U)), Droop = FMath::Lerp(.12f, .42f, U) + R.FRandRange(-.05f, .05f);
            const FVector D0(FMath::Cos(Az) * FMath::Cos(El), FMath::Sin(Az) * FMath::Cos(El), FMath::Sin(El));
            auto At = [&](float S) { return Crown + D0 * L * S - Up * L * Droop * S * S; };
            constexpr int32 Np = 9; FVector Pts[Np]; for (int32 K = 0; K < Np; ++K) Pts[K] = At(float(K) / (Np - 1));
            const FVector Side = FVector::CrossProduct(D0, Up).GetSafeNormal();
            const FColor Base0 = Shade(Green, .85f + .3f * R.FRand()), TipC = U > .7f ? Old : Tip;
            Ribbon(Leaves, Pts, Side, [Scale](float T) { return (2.6f - 1.8f * T) * Scale; }, Paint(140, 150, 84), TipC);
            // leaflets in a V along both sides of the midrib, longest at its middle, drooping at their tips
            const int32 Pairs = 30;
            for (int32 K = 0; K < Pairs; ++K)
            {
                const float S = FMath::Lerp(.14f, .97f, float(K) / (Pairs - 1)); const FVector Q = At(S), Tn = (At(FMath::Min(S + .02f, 1.f)) - At(S - .02f)).GetSafeNormal();
                const FVector Sd = FVector::CrossProduct(Tn, Up).GetSafeNormal(); const float Ll = Scale * 62.f * FMath::Pow(FMath::Sin(PI * (S * .9f + .06f)), .7f);
                const FColor C = Mix(Base0, TipC, FMath::Clamp((S - .5f) * 2.f, 0.f, 1.f) * (.4f + .6f * U));
                for (const float Sg : {-1.f, 1.f})
                {
                    const FVector Dir = (Sd * Sg + Tn * .6f + Up * .38f).GetSafeNormal();
                    const FVector TipP = Q + Dir * Ll - Up * Ll * (.18f + .25f * U);
                    Tri(Leaves, Q - Tn * 1.8f * Scale, Q + Tn * 1.8f * Scale, TipP, C);
                }
            }
        }
        if (bYoung) return;
        // the skirt: dead fronds hanging down the trunk under the crown
        const int32 Dead = R.RandRange(5, 9); const FColor Straw = Paint(150, 124, 86), Brown = Paint(112, 90, 64);
        for (int32 I = 0; I < Dead; ++I)
        {
            const float Az = R.FRandRange(0.f, UE_TWO_PI), L = Scale * R.FRandRange(220.f, 320.f);
            const FVector Out(FMath::Cos(Az), FMath::Sin(Az), 0.f), Top = Crown - Up * 18.f + Out * 14.f;
            const FVector D0 = (Out * .35f - Up).GetSafeNormal();
            FVector Pts[6]; for (int32 K = 0; K < 6; ++K) { const float S = K / 5.f; Pts[K] = Top + D0 * L * S + Out * 22.f * S * S; }
            const FColor C = Shade(R.FRand() < .5f ? Straw : Brown, .9f + .2f * R.FRand());
            Ribbon(Leaves, Pts, FVector::CrossProduct(D0, Up).GetSafeNormal(), [](float T) { return 2.2f - T; }, C, C);
            for (int32 K = 0; K < 18; ++K)
            {
                const float S = FMath::Lerp(.15f, .95f, K / 17.f); const FVector Q = Top + D0 * L * S + Out * 22.f * S * S, Sd = FVector::CrossProduct(D0, Up).GetSafeNormal();
                for (const float Sg : {-1.f, 1.f}) Tri(Leaves, Q, Q + D0 * 4.f, Q + (Sd * Sg * .7f + D0 * .7f).GetSafeNormal() * 34.f * Scale, Shade(C, .92f));
            }
        }
        // dates: two or three bunches hanging from among the fronds' bases
        const int32 Bunches = R.RandRange(2, 3);
        for (int32 B = 0; B < Bunches; ++B)
        {
            const float Az = R.FRandRange(0.f, UE_TWO_PI); const FVector Out(FMath::Cos(Az), FMath::Sin(Az), 0.f);
            const FVector Top = Crown + Out * 30.f - Up * 12.f; const FColor Ripe = R.FRand() < .6f ? Paint(196, 112, 38) : Paint(150, 64, 32);
            const FVector Stalk[] = {Top, Top + Out * 26.f - Up * 30.f, Top + Out * 32.f - Up * 70.f};
            Ribbon(Leaves, Stalk, FVector::CrossProduct(Out, Up), [](float) { return 1.4f; }, Paint(170, 130, 60), Paint(170, 130, 60));
            for (int32 K = 0; K < 26; ++K)
            {
                const float S = R.FRand(); const FVector C = FMath::Lerp(Stalk[1], Stalk[2], S) + FVector(R.FRandRange(-9.f, 9.f), R.FRandRange(-9.f, 9.f), R.FRandRange(-6.f, 6.f)) * (1.f - .5f * S);
                Leaves.Box(C, FVector(1.6f, 1.6f, 2.2f), R.FRandRange(0.f, 90.f), Shade(Ripe, .85f + .3f * R.FRand()));
            }
        }
    }
}

void ADesertSetting::BuildOasisGrove()
{
    FRandomStream R(51219);
    auto TurfNear = [](float X, float Y) { float F = 0.f; for (int32 I = 0; I < OasisTurfN; ++I) { const float Dx = X - OasisTurf[I][0], Dy = Y - OasisTurf[I][1]; F += FMath::Exp(-(Dx * Dx + Dy * Dy) / (2.f * 260.f * 260.f)); } return F; };
    auto Dry = [](float X, float Y) { return Desert::Pool(X, Y) < .03f; };
    auto Green = [&](float X, float Y) { return Desert::PoolBank(X, Y) > .05f || TurfNear(X, Y) > .35f; };
    FMapSurf Trunks, Leaves;
    TArray<FVector2D> Bases;
    // (the west way's walk in to the shore, the trial's and a player's, kept free of trunks)
    auto OnWay = [](const FVector2D& Q) { const FVector2D A(-11000.f, 1400.f), B(-14000.f, 1500.f); const FVector2D Ab = B - A; const float T = FMath::Clamp(float(FVector2D::DotProduct(Q - A, Ab) / Ab.SizeSquared()), 0.f, 1.f); return FVector2D::Distance(Q, A + Ab * T) < 320.f; };
    auto Clear = [&](const FVector2D& Q, float Gap) { if (OnWay(Q)) return false; for (const FVector2D& B : Bases) if (FVector2D::Distance(B, Q) < Gap) return false; return true; };
    auto Plant = [&](const FVector2D& Q, float Height, float Lean, bool bYoung)
    {
        const FVector2D ToPool = (PoolMid - Q).GetSafeNormal(); const FVector2D Away = Q - PoolMid;
        // near the water they lean out over it, as palms at a spring do; inland a little, each its own way
        const bool bShore = Desert::PoolBank(Q.X, Q.Y) > .2f;
        const float A = bShore ? FMath::Atan2(ToPool.Y, ToPool.X) + R.FRandRange(-.5f, .5f) : R.FRandRange(0.f, UE_TWO_PI);
        const FVector LeanDir(FMath::Cos(A), FMath::Sin(A), 0.f);
        DatePalm(Trunks, Leaves, R, FVector(Q.X, Q.Y, OGround(Q.X, Q.Y) - 10.f), Height, LeanDir, bShore ? Lean + 6.f : Lean, bYoung);
        if (!bYoung)
        {
            auto* Trunk = NewObject<UCapsuleComponent>(this); Trunk->SetupAttachment(RootComponent); Trunk->InitCapsuleSize(20.f, 130.f); Trunk->SetCollisionProfileName(TEXT("BlockAll"));
            Trunk->SetRelativeLocation(FVector(Q.X, Q.Y, OGround(Q.X, Q.Y) + 120.f)); Trunk->RegisterComponent();
            ++Palms;
        }
        Bases.Add(Q); (void)Away;
    };
    // the 2D map's palms first, each with one or two more growing from beside it (palms stand in clumps)
    for (int32 I = 0; I < OasisPalmN; ++I)
    {
        const FVector2D Q(OasisPalm[I][0] + R.FRandRange(-50.f, 50.f), OasisPalm[I][1] + R.FRandRange(-50.f, 50.f));
        if (!Dry(Q.X, Q.Y) || OnWay(Q)) continue;
        Plant(Q, R.FRandRange(820.f, 1150.f), R.FRandRange(2.f, 10.f), false);
        const int32 More = R.RandRange(1, 2);
        for (int32 K = 0; K < More; ++K)
        {
            const float A = R.FRandRange(0.f, UE_TWO_PI); const FVector2D P = Q + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R.FRandRange(110.f, 170.f);
            if (Dry(P.X, P.Y) && Clear(P, 100.f)) Plant(P, R.FRandRange(560.f, 900.f), R.FRandRange(10.f, 20.f), false);
        }
    }
    // more round the water and over the turf, spaced like a grove; young palms low between them
    for (int32 Try = 0; Try < 3000 && Palms < 30; ++Try)
    {
        const FVector2D Q(R.FRandRange(-18600.f, -12400.f), R.FRandRange(-1000.f, 4600.f));
        if (!Dry(Q.X, Q.Y) || !Green(Q.X, Q.Y) || Desert::Walk(Q.X, Q.Y) < 250.f || !Clear(Q, 330.f) || FVector2D::Distance(Q, FVector2D(-15550.f, 1800.f)) < 300.f) continue;
        Plant(Q, R.FRandRange(650.f, 1100.f), R.FRandRange(3.f, 14.f), false);
    }
    for (int32 Try = 0, Young = 0; Try < 2000 && Young < 16; ++Try)
    {
        const FVector2D Q(R.FRandRange(-18600.f, -12400.f), R.FRandRange(-1000.f, 4600.f));
        if (!Dry(Q.X, Q.Y) || !Green(Q.X, Q.Y) || Desert::Walk(Q.X, Q.Y) < 250.f || !Clear(Q, 160.f)) continue;
        Plant(Q, R.FRandRange(20.f, 90.f), 0.f, true); ++Young;
    }
        Emit(TEXT("DesertPalmTrunks"), Trunks, TEXT("M_DesertPaint"), false, true);
    { UProceduralMeshComponent* M = Emit(TEXT("DesertPalmFronds"), Leaves, TEXT("M_DesertPaint"), false, true); M->bCastShadowAsTwoSided = true; }

    // ---- papyrus in the shallows: tall bare stalks, each topped with its umbel of fine rays
    {
        FMapSurf P; const FColor Stalk = Paint(104, 142, 60), Ray = Paint(140, 168, 72), RayDry = Paint(180, 168, 96);
        for (int32 Try = 0; Try < 4000 && OasisPapyrus < 30; ++Try)
        {
            const float X = R.FRandRange(-17600.f, -13300.f), Y = R.FRandRange(-200.f, 3600.f); const float Bed = OGround(X, Y);
            if (Bed > Desert::PoolLevel - 3.f || Bed < Desert::PoolLevel - 24.f || FVector2D::Distance(FVector2D(X, Y), FVector2D(-15550.f, 1800.f)) < 350.f) continue;
            const int32 Stalks = R.RandRange(9, 15);
            for (int32 K = 0; K < Stalks; ++K)
            {
                const float A = R.FRandRange(0.f, UE_TWO_PI), H = R.FRandRange(150.f, 270.f), Lean = R.FRandRange(.02f, .16f);
                const FVector Out(FMath::Cos(A), FMath::Sin(A), 0.f), B0(X + R.FRandRange(-18.f, 18.f), Y + R.FRandRange(-18.f, 18.f), Bed);
                const FVector Pts[] = {B0, B0 + FVector(0, 0, H * .5f) + Out * H * Lean * .35f, B0 + FVector(0, 0, H) + Out * H * Lean};
                Ribbon(P, Pts, FVector(-Out.Y, Out.X, 0), [](float T) { return 1.3f - .5f * T; }, Shade(Stalk, .85f), Stalk);
                const FVector Top = Pts[2]; const int32 Rays = 16; const FColor Rc = R.FRand() < .2f ? RayDry : Ray;
                for (int32 J = 0; J < Rays; ++J)
                {
                    const float Ra = UE_TWO_PI * J / Rays + R.FRandRange(-.2f, .2f), Rl = R.FRandRange(26.f, 42.f);
                    const FVector D(FMath::Cos(Ra) * .85f, FMath::Sin(Ra) * .85f, R.FRandRange(.25f, .6f));
                    const FVector Tip = Top + D.GetSafeNormal() * Rl - FVector(0, 0, Rl * .35f);
                    Tri(P, Top - FVector(0, 0, 1.f), Top + FVector(0, 0, 1.f) + FVector(-D.Y, D.X, 0) * .8f, Tip, Rc);
                }
            }
            ++OasisPapyrus;
        }
        UProceduralMeshComponent* M = Emit(TEXT("DesertPapyrus"), P, TEXT("M_DesertPaint"), false, true); M->bNeverDistanceCull = false; M->SetCullDistance(16000.f);
    }
    // ---- water lilies, and lotus flowers open among them
    {
        FMapSurf L; const FColor Pad = Paint(78, 124, 50), PadOld = Paint(136, 132, 60);
        int32 Flowers = 0;
        for (int32 Try = 0; Try < 3000 && OasisLilies < 70; ++Try)
        {
            const float X = R.FRandRange(-17600.f, -13300.f), Y = R.FRandRange(-200.f, 3600.f);
            if (Desert::Pool(X, Y) < .55f || FVector2D::Distance(FVector2D(X, Y), FVector2D(-15550.f, 1800.f)) < 160.f) continue;
            const float Rr = R.FRandRange(10.f, 24.f), Rot = R.FRandRange(0.f, UE_TWO_PI), Z = Desert::PoolLevel + .7f; constexpr int32 Segs = 12;
            const FColor C = Mix(Pad, PadOld, R.FRand() * R.FRand());
            const int32 Mid = L.Vert(FVector(X, Y, Z + .3f), FVector::UpVector, FVector2D::ZeroVector, C);
            for (int32 J = 0; J < Segs - 1; ++J)   // (one wedge left out: the notch)
            {
                const float A0 = Rot + UE_TWO_PI * J / Segs, A1 = Rot + UE_TWO_PI * (J + 1) / Segs;
                const int32 P0 = L.Vert(FVector(X + FMath::Cos(A0) * Rr, Y + FMath::Sin(A0) * Rr, Z), FVector::UpVector, FVector2D::ZeroVector, C);
                const int32 P1 = L.Vert(FVector(X + FMath::Cos(A1) * Rr, Y + FMath::Sin(A1) * Rr, Z), FVector::UpVector, FVector2D::ZeroVector, C);
                L.TriFacing(Mid, P0, P1, FVector::UpVector);
            }
            ++OasisLilies;
            if (Flowers < 16 && R.FRand() < .3f)
            {
                const FColor Petal = R.FRand() < .55f ? Paint(236, 168, 196) : Paint(244, 238, 226); const FVector Fc(X + Rr * .4f, Y, Z + 2.f);
                for (int32 Ring = 0; Ring < 2; ++Ring) for (int32 J = 0; J < 8; ++J)
                {
                    const float A = UE_TWO_PI * (J + Ring * .5f) / 8.f, Up = Ring ? 1.1f : .55f, Len = Ring ? 7.f : 9.f;
                    const FVector D(FMath::Cos(A), FMath::Sin(A), Up); const FVector Sd(-FMath::Sin(A), FMath::Cos(A), 0.f);
                    Tri(L, Fc - Sd * 2.2f, Fc + Sd * 2.2f, Fc + D.GetSafeNormal() * Len, Shade(Petal, Ring ? 1.f : .9f));
                }
                L.Box(Fc + FVector(0, 0, 2.f), FVector(1.6f, 1.6f, 1.2f), 0.f, Paint(230, 196, 60));
                ++Flowers;
            }
        }
        Emit(TEXT("DesertLilies"), L, TEXT("M_DesertPaint"), false, false);
    }
    // ---- oleander on the bank: rounded shrubs of narrow leaves, pink and white flower clusters at the top
    {
        FMapSurf S; const FColor Leaf = Paint(66, 104, 52);
        for (int32 Try = 0; Try < 2000 && OasisShrubs < 16; ++Try)
        {
            const FVector2D Q(R.FRandRange(-18400.f, -12600.f), R.FRandRange(-800.f, 4400.f));
            if (!Dry(Q.X, Q.Y) || Desert::PoolBank(Q.X, Q.Y) < .03f || Desert::Walk(Q.X, Q.Y) < 250.f || !Clear(Q, 170.f)) continue;
            const float Rad = R.FRandRange(70.f, 120.f), H = R.FRandRange(110.f, 170.f), Z = OGround(Q.X, Q.Y);
            const FColor Bloom = R.FRand() < .6f ? Paint(228, 104, 150) : (R.FRand() < .5f ? Paint(240, 232, 226) : Paint(206, 58, 104));
            for (int32 K = 0; K < 280; ++K)
            {
                const float A = R.FRandRange(0.f, UE_TWO_PI), V = FMath::Sqrt(R.FRand());
                const FVector P(Q.X + FMath::Cos(A) * Rad * V, Q.Y + FMath::Sin(A) * Rad * V, Z + H * FMath::Sqrt(FMath::Max(0.f, 1.f - V * V)) * R.FRandRange(.6f, 1.f));
                const FVector Out = (P - FVector(Q.X, Q.Y, Z)).GetSafeNormal(), D = (Out + FVector(R.FRandRange(-.4f, .4f), R.FRandRange(-.4f, .4f), .5f)).GetSafeNormal();
                const FVector Sd = FVector::CrossProduct(D, FVector::UpVector).GetSafeNormal();
                Tri(S, P - Sd * 1.6f, P + Sd * 1.6f, P + D * R.FRandRange(11.f, 17.f), Shade(Leaf, .8f + .4f * R.FRand()));
            }
            for (int32 K = 0; K < 70; ++K)
            {
                const float A = R.FRandRange(0.f, UE_TWO_PI), V = FMath::Sqrt(R.FRand()) * .9f;
                const FVector P(Q.X + FMath::Cos(A) * Rad * V, Q.Y + FMath::Sin(A) * Rad * V, Z + H * FMath::Sqrt(FMath::Max(0.f, 1.f - V * V)) + R.FRandRange(-4.f, 6.f));
                S.Box(P, FVector(R.FRandRange(2.f, 3.4f), R.FRandRange(2.f, 3.4f), 1.6f), R.FRandRange(0.f, 90.f), Shade(Bloom, .9f + .2f * R.FRand()));
            }
            Bases.Add(Q); ++OasisShrubs;
        }
        UProceduralMeshComponent* M = Emit(TEXT("DesertOleander"), S, TEXT("M_DesertPaint"), false, true); M->bNeverDistanceCull = false; M->SetCullDistance(20000.f);
    }
    // ---- grass: thick tufts over the bank and the turf, thinning to its edge
    {
        FMapSurf G; const FColor Blade = Paint(96, 132, 56), DryTip = Paint(176, 164, 98);
        for (int32 Try = 0; Try < 9000 && OasisTufts < 1100; ++Try)
        {
            const float X = R.FRandRange(-18600.f, -12400.f), Y = R.FRandRange(-1000.f, 4600.f);
            const float F = FMath::Max(Desert::PoolBank(X, Y), FMath::Clamp(TurfNear(X, Y), 0.f, 1.f)); if (!Dry(X, Y) || R.FRand() > F) continue;
            const float Z = OGround(X, Y); const int32 Blades = R.RandRange(6, 9); const float H0 = R.FRandRange(16.f, 34.f) * (.6f + .5f * F);
            for (int32 K = 0; K < Blades; ++K)
            {
                const float A = R.FRandRange(0.f, UE_TWO_PI), H = H0 * R.FRandRange(.7f, 1.2f), Bend = R.FRandRange(.15f, .5f);
                const FVector Out(FMath::Cos(A), FMath::Sin(A), 0.f), B0(X + R.FRandRange(-5.f, 5.f), Y + R.FRandRange(-5.f, 5.f), Z - 1.f);
                const FVector Pts[] = {B0, B0 + FVector(0, 0, H * .55f) + Out * H * Bend * .3f, B0 + FVector(0, 0, H) + Out * H * Bend};
                Ribbon(G, Pts, FVector(-Out.Y, Out.X, 0), [](float T) { return 1.1f * (1.f - T) + .1f; }, Shade(Blade, .75f + .35f * R.FRand()), Mix(Blade, DryTip, R.FRand() * .7f));
            }
            ++OasisTufts;
        }
        UProceduralMeshComponent* M = Emit(TEXT("DesertOasisGrass"), G, TEXT("M_DesertPaint"), false, false); M->bNeverDistanceCull = false; M->SetCullDistance(9000.f);
    }
    // ---- dragonflies: a slim metallic body and four glassy wings, darting and hovering over the water
    for (int32 I = 0; I < 7; ++I)
    {
        FMapSurf F; const FColor Body = I % 2 ? Paint(40, 120, 150) : Paint(170, 60, 40), Wing = Paint(214, 226, 236);
        const FVector Path[] = {FVector(-3.5f, 0, 0), FVector(0, 0, 0), FVector(3.5f, 0, 0)};
        F.Pipe(Path, .55f, .3f, 5, 1, Body, I * 1.f);
        F.Box(FVector(4.f, 0, 0), FVector(.7f, .7f, .6f), 0.f, Shade(Body, .7f));
        for (const float Sx : {1.4f, .3f}) for (const float Sy : {-1.f, 1.f}) F.Box(FVector(Sx, Sy * 2.4f, .3f), FVector(.5f, 2.f, .05f), 0.f, Wing);
        auto* M = NewObject<UProceduralMeshComponent>(this); M->SetupAttachment(RootComponent); M->RegisterComponent();
        M->CreateMeshSection(0, F.V, F.T, F.N, F.UV, F.C, F.Tan, false); M->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Desert/M_DesertPaint.M_DesertPaint")));
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->SetCullDistance(6000.f);
        FFly Fl; const float A = R.FRandRange(0.f, UE_TWO_PI); Fl.Home = FVector(PoolMid.X + FMath::Cos(A) * R.FRandRange(300.f, 1400.f), PoolMid.Y + FMath::Sin(A) * R.FRandRange(300.f, 1200.f), Desert::PoolLevel + R.FRandRange(35.f, 90.f));
        Fl.At = Fl.To = Fl.Home; Fl.V = FVector::ZeroVector; Fl.Phase = R.FRand() * 10.f;
        Flies.Add(Fl); FlyMeshes.Add(M); M->SetRelativeLocation(Fl.At);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_OASIS_GROVE palms=%d papyrus=%d lilies=%d shrubs=%d tufts=%d flies=%d"), Palms, OasisPapyrus, OasisLilies, OasisShrubs, OasisTufts, Flies.Num());
}

void ADesertSetting::TickOasis(float Dt)
{
    if (!Flies.Num()) return;
    const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0); if (!P) return;
    const FVector L = DesertLocal(P->GetActorLocation()); if (FVector2D::Distance(FVector2D(L), PoolMid) > 4500.f) return;
    const float Now = GetWorld()->GetTimeSeconds();
    for (int32 I = 0; I < Flies.Num(); ++I)
    {
        FFly& F = Flies[I]; UProceduralMeshComponent* M = FlyMeshes.IsValidIndex(I) ? FlyMeshes[I].Get() : nullptr; if (!M) continue;
        F.Wait -= Dt;
        if (F.Wait <= 0.f && FVector::Dist(F.At, F.To) < 6.f)
        {
            // a new perch in the air near its home, now and then a dart toward him and away
            const uint32 H = uint32(Now * 1000.f) * 2654435761u + I * 97u; FRandomStream Rr(int32(H & 0x7fffffff));
            F.To = F.Home + FVector(Rr.FRandRange(-260.f, 260.f), Rr.FRandRange(-260.f, 260.f), Rr.FRandRange(-25.f, 35.f));
            if (Rr.FRand() < .15f && FVector2D::Distance(FVector2D(L), FVector2D(F.Home)) < 600.f) F.To = FVector(L.X, L.Y, L.Z + 40.f) + FVector(Rr.FRandRange(-60.f, 60.f), Rr.FRandRange(-60.f, 60.f), 0.f);
            F.To.Z = FMath::Max(F.To.Z, Desert::PoolLevel + 20.f);
            F.Wait = Rr.FRandRange(.4f, 2.2f);
        }
        const FVector To = F.To - F.At; const float D = static_cast<float>(To.Size());
        const FVector Want = D > 1.f ? To / D * FMath::Min(420.f, D * 6.f) : FVector::ZeroVector;
        F.V = FMath::Lerp(F.V, Want, FMath::Min(1.f, Dt * 9.f));
        F.At += F.V * Dt;
        const FVector Hover(0.f, 0.f, 1.2f * FMath::Sin(Now * 23.f + F.Phase));
        M->SetRelativeLocation(F.At + Hover);
        if (F.V.SizeSquared2D() > 400.f) M->SetRelativeRotation(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(F.V.Y, F.V.X)), 0.f));
    }
}

namespace Desert { void MendPalm(FMapSurf& Trunk, FMapSurf& Leaves, int32 Seed, float Height, float LeanYaw, float Lean) { FRandomStream R(Seed); DatePalm(Trunk, Leaves, R, FVector::ZeroVector, Height, FRotator(0.f, LeanYaw, 0.f).Vector(), Lean, false); } }   // (DesertMend.cpp)
