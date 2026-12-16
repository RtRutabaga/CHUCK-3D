// The cabin's grounds (Claude, 2026-12-13; docs/regions/CABIN.md), in the cabin's frame (CabinKit.h), after the user's drawn map
// and photographs: the drive from the old fir, the forest along one side with its colour-changing mushroom lights, the craft in
// the clearing's corner, the fire behind the rear steps, the firewood shed, and the Astral breaking in close along the other side.
#include "CabinSetting.h"
#include "CabinKit.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace CabinKit;
using namespace Cabin;

namespace
{
    const TCHAR* const AstralDepth = TEXT("/Game/Art/Materials/M_AstralDepth.M_AstralDepth");
    const FVector2D FireAt(250.f, 1740.f), CraftAt(1010.f, -330.f), LineTree0(905.f, 1560.f), LineTree1(700.f, 2330.f);
    // (2026-12-15, the user: "start in the forest trail to the side and behind of the ufo. The ufo should be the position of the silver
    // suv ... with the dirt and moss driveway to driver door side of the car and the forest trail to the passenger door side";
    // their video: "you start at lower elevation and walk up to the cabin through the forest trail") The craft stands where the car
    // parks, facing the cabin: the drive on its -X side, the trail coming up out of the woods on its +X side. The old fir he walks
    // out of stands at the trail's foot, down the hillside behind and beside the craft; the drive keeps its course out to the road.
    const FVector2D DriveHead(900.f, -1900.f), FirAt(1650.f, -1350.f), TrailTop(1430.f, -300.f);
    // (2026-12-15, the user: "The openish area that the ufo is in needs to be a bit bigger (you'll need to move the trail back a bit
    // to accommodate this since i want the trail to look the same)") The craft's ground reaches out past it on the trail's side,
    // not toward the drive, so the corner of underbrush between them stays; the trail's upper half moved back 100-140 to suit.
    const FVector2D LandAt(1080.f, -350.f); constexpr float LandR = 410.f;
    // (2026-12-15, the user: "This Douglas fir tree on the drivers side of the suv at the start of the trail is a very special tree, try
    // to match its shape and moss and lichen as closely as possible"; then "the special fir needs to be the tree right at the corner of
    // underbrush that sticks out between the ufo and the driveway") It stands at that corner's tip, its moss side toward the drive
    // (away from the craft), as in their photographs.
    const FVector2D SpecialAt(785.f, -700.f);
    const FVector2D Trail[] = {FirAt, FVector2D(1690.f, -1070.f), FVector2D(1630.f, -800.f), FVector2D(1530.f, -560.f), TrailTop};
    constexpr float FirDrop = 300.f;   // how far below the craft's ground the trail's foot lies (the video: a steady climb of a few metres)
    const FVector2D ShedLo(-400.f, 1480.f), ShedHi(-110.f, 1800.f);
    float Smooth(float A, float B, float V) { const float T = FMath::Clamp((V - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    float Capsule(const FVector2D& P, const FVector2D& A, const FVector2D& B, float R)
    {
        const FVector2D D = B - A; const double T = FMath::Clamp(FVector2D::DotProduct(P - A, D) / D.SizeSquared(), 0., 1.);
        return R - static_cast<float>((P - (A + D * T)).Size());
    }
    // the Astral's line along the closed side, as the map draws it: close by the cabin, wandering off from it in front and behind
    float Brink(float Y)
    {
        const float Off = 170.f * Smooth(-150.f, -1100.f, Y) + 140.f * Smooth(1150.f, 1500.f, Y) + 160.f * Smooth(1850.f, 2500.f, Y);
        return -215.f - Off + 26.f * FMath::Sin(Y * .0093f) + 14.f * FMath::Sin(Y * .031f + 1.f);
    }
    // corrugated sheet: from A, its waves across U (Lu long), its length down V (Lv)
    void Corrugated(FMapSurf& S, const FVector& A, const FVector& U, const FVector& V, float Lu, float Lv, const FColor& Col, float Wave = 7.6f, float Amp = .9f)
    {
        const FVector N = FVector::CrossProduct(U, V).GetSafeNormal(); const int32 Nu = FMath::CeilToInt(Lu / Wave * 8.f);
        for (const float Sd : {1.f, -1.f})
        {
            const int32 Base = S.V.Num();
            for (int32 I = 0; I <= Nu; ++I)
            {
                const float D = Lu * I / Nu, Ph = UE_TWO_PI * D / Wave; const FVector P = A + U * D + N * (Amp * FMath::Sin(Ph) + Sd * .12f), Nn = (N - U * (Amp * UE_TWO_PI / Wave * FMath::Cos(Ph))).GetSafeNormal() * Sd;
                S.Vert(P, Nn, FVector2D(D / 100.f, 0.f), Col); S.Vert(P + V * Lv, Nn, FVector2D(D / 100.f, Lv / 100.f), Col);
            }
            for (int32 I = 0; I < Nu; ++I) { const int32 P = Base + I * 2; const FVector Nm = S.N[P] + S.N[P + 2]; S.TriFacing(P, P + 1, P + 3, Nm); S.TriFacing(P, P + 3, P + 2, Nm); }
        }
    }
    FVector OnGround(float X, float Y, float Up = 0.f) { return FVector(X, Y, ACabinSetting::GroundZ(X, Y) + Up); }
    // the hillside the trail climbs, 0 at the craft's level to 1 at the fir's: falling away behind and beside the craft, and back up
    // before the drive (2026-12-15, the user: the drive not "so dramatically sloped to the side", only slightly down)
    float Hill(float X, float Y)
    {
        const FVector2D D = FirAt - TrailTop; const float L = static_cast<float>(D.Size()); const FVector2D U = D / L, Q = FVector2D(X, Y) - TrailTop;
        const float S = static_cast<float>(FVector2D::DotProduct(Q, U)) / L, Side = static_cast<float>(-U.Y * Q.X + U.X * Q.Y);
        return Smooth(0.f, 1.f, S) * Smooth(-800.f, -250.f, Side);   // (12-15: back up by the drive's edge, the user)
    }
    float TrailOpen(const FVector2D& P, float R) { float O = -999.f; for (int32 K = 0; K + 1 < UE_ARRAY_COUNT(Trail); ++K) O = FMath::Max(O, Capsule(P, Trail[K], Trail[K + 1], R)); return O; }
}

FVector CabinFir() { return FVector(FirAt.X, FirAt.Y, ACabinSetting::GroundZ(FirAt.X, FirAt.Y)); }

float ACabinSetting::Open(float X, float Y)
{
    const FVector2D P(X, Y);
    float O = FMath::Max3(Capsule(P, DriveHead - FVector2D(0, 120), FVector2D(790.f, -1400.f), 185.f), Capsule(P, FVector2D(790.f, -1400.f), FVector2D(600.f, -900.f), 200.f), Capsule(P, FVector2D(600.f, -900.f), FVector2D(360.f, -480.f), 225.f));
    O = FMath::Max3(O, Capsule(P, FVector2D(60.f, -330.f), FVector2D(700.f, -330.f), 300.f), LandR - static_cast<float>((P - LandAt).Size()));   // the yard before the porch; the craft's ground
    O = FMath::Max3(O, Capsule(P, FVector2D(735.f, -150.f), FVector2D(735.f, 1150.f), 150.f), 620.f - static_cast<float>((P - FVector2D(270.f, 1740.f)).Size()));   // the way down the side; the clearing
    O = FMath::Max3(O, Capsule(P, FVector2D(60.f, 1200.f), FVector2D(560.f, 1200.f), 260.f), FMath::Min(FMath::Min(X + 400.f, 700.f - X), FMath::Min(Y + 250.f, 1150.f - Y)));   // between; the cabin's own ground
    O = FMath::Max3(O, TrailOpen(P, 85.f), 270.f - static_cast<float>((P - FirAt).Size()));   // the trail, narrow between the salal; room round the old fir
    return O + 26.f * FMath::Sin(X * .013f + Y * .006f) + 18.f * FMath::Sin(Y * .021f - X * .008f);
}

float ACabinSetting::Land(float X, float Y)
{
    const FVector2D C(900.f, 200.f), D = FVector2D(X, Y) - C; const float A = static_cast<float>(FMath::Atan2(D.Y, D.X));
    return FMath::Min(X - Brink(Y), 3000.f + 240.f * FMath::Sin(A * 3.f) + 130.f * FMath::Sin(A * 7.f + 1.f) + 45.f * FMath::Sin(A * 19.f) - static_cast<float>(D.Size()));
}

float ACabinSetting::GroundZ(float X, float Y)
{
    const float Base = FMath::Lerp(FrontGround, RearGround, Smooth(-150.f, 1050.f, Y)), F = Smooth(40.f, -700.f, Open(X, Y));
    const float Away = Smooth(700.f, 900.f, X) + Smooth(-200.f, -500.f, Y) + Smooth(1150.f, 1400.f, Y);
    const float H = Hill(X, Y);
    float Z = Base - FirDrop * H - 50.f * Smooth(-600.f, -1900.f, Y) * (1.f - H) + F * (52.f * FMath::Sin(X * .0021f + 1.f) * FMath::Cos(Y * .0017f) + 20.f * FMath::Sin(X * .006f + Y * .004f) + 70.f * Smooth(900.f, 2800.f, X));
    Z += FMath::Min(Away, 1.f) * 3.2f * FMath::Sin(X * .013f + Y * .007f) * FMath::Sin(Y * .017f + .6f);
    const float D = static_cast<float>((FVector2D(X, Y) - FirAt).Size());   // level round the old fir: its twin in the city stands on a flat floor
    return FMath::Lerp(Z, FrontGround - FirDrop, Smooth(430.f, 230.f, D));
}

void ACabinSetting::BuildGround()
{
    constexpr float X0 = -700.f, Y0 = -3200.f, St = 50.f; constexpr int32 Nx = 96, Ny = 134;
    FMapSurf S; TArray<int32> Id; Id.Init(INDEX_NONE, (Nx + 1) * (Ny + 1)); TArray<uint8> Kept; Kept.Init(0, Nx * Ny);
    const FVector2D Trod[] = {DriveHead, FVector2D(790.f, -1400.f), FVector2D(600.f, -900.f), FVector2D(340.f, -450.f), FVector2D(305.f, -150.f)};
    auto Vtx = [&](int32 I, int32 J)
    {
        int32& V = Id[J * (Nx + 1) + I]; if (V != INDEX_NONE) return V;
        FVector2D P(X0 + I * St, Y0 + J * St);
        for (int32 K = 0; K < 3; ++K)   // the last row slid back onto the brink itself
        {
            const float L = Land(P.X, P.Y); if (L >= 0.f) break;
            const FVector2D G(Land(P.X + 4.f, P.Y) - Land(P.X - 4.f, P.Y), Land(P.X, P.Y + 4.f) - Land(P.X, P.Y - 4.f)); P += G.GetSafeNormal() * (-L + .5f);
        }
        const float Xx = static_cast<float>(P.X), Yy = static_cast<float>(P.Y), Op = Open(Xx, Yy);
        const FVector N = FVector(GroundZ(Xx - 10.f, Yy) - GroundZ(Xx + 10.f, Yy), GroundZ(Xx, Yy - 10.f) - GroundZ(Xx, Yy + 10.f), 20.f).GetSafeNormal();
        float Way = -999.f; for (int32 K = 0; K + 1 < UE_ARRAY_COUNT(Trod); ++K) Way = FMath::Max(Way, Capsule(P, Trod[K], Trod[K + 1], 120.f));
        Way = FMath::Max(Way, Capsule(P, FVector2D(735.f, -250.f), FVector2D(735.f, 1250.f), 70.f)); Way = FMath::Max(Way, 260.f - static_cast<float>((P - FireAt).Size()));
        Way = FMath::Max3(Way, TrailOpen(P, 50.f), Capsule(P, FVector2D(560.f, -860.f), FVector2D(820.f, -400.f), 105.f));   // the trail's trodden earth; the drive's spur to the craft's driver side
        const float Moss = Smooth(150.f, -60.f, Op) * .85f + .34f * (.5f + .5f * FMath::Sin(Xx * .0071f + 2.f) * FMath::Sin(Yy * .0063f)), T = Smooth(-40.f, 60.f, Way);
        // how far from the drive's middle, and to which side: it crosses the coarse grid truly, and the material draws the moss strip between the ruts
        float Mid = 999.f;
        for (int32 K = 0; K < 3; ++K)
        {
            const FVector2D A = Trod[K], D = Trod[K + 1] - A; const double U = FMath::Clamp(FVector2D::DotProduct(P - A, D) / D.SizeSquared(), K ? 0. : .2, K == 2 ? .9 : 1.);
            const FVector2D Off = P - (A + D * U); const float Ds = static_cast<float>(Off.Size()); if (Ds < FMath::Abs(Mid)) Mid = D.X * Off.Y - D.Y * Off.X > 0 ? Ds : -Ds;
        }
        return V = S.Vert(FVector(Xx, Yy, GroundZ(Xx, Yy)), N, FVector2D(Xx, Yy) / 100., FColor(uint8(255.f * FMath::Clamp(Moss * (1.f - .8f * T), 0.f, 1.f)), uint8(255.f * T), uint8(FMath::Clamp(128.f + Mid * .5f, 1.f, 255.f)), 255));
    };
    for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
    {
        auto In = [&](int32 A, int32 B) { return Land(X0 + A * St, Y0 + B * St) > 0.f; };
        if (In(I, J) + In(I + 1, J) + In(I, J + 1) + In(I + 1, J + 1) < 2) continue;
        Kept[J * Nx + I] = 1; const int32 A = Vtx(I, J), B = Vtx(I + 1, J), C = Vtx(I + 1, J + 1), D = Vtx(I, J + 1);
        S.TriFacing(A, B, C, FVector::UpVector); S.TriFacing(A, C, D, FVector::UpVector);
    }
    // the broken edge: the soil's cut face, ragged, drawing in under itself, and closed across the bottom
    auto Edge = [&](int32 Ia, int32 Ja, int32 Ib, int32 Jb, const FVector& Out)
    {
        const FVector A = S.V[Id[Ja * (Nx + 1) + Ia]], B = S.V[Id[Jb * (Nx + 1) + Ib]]; FVector N = FVector::CrossProduct(B - A, FVector::UpVector).GetSafeNormal(); if (FVector::DotProduct(N, Out) < 0) N = -N;
        auto Drop = [](const FVector& P, int32 K) { const float H = Hash(P * .013f), D[] = {0.f, 34.f, 110.f, 230.f}; return P - FVector(0, 0, D[K] * (.7f + .6f * H)); };
        auto Back = [&](const FVector& P, int32 K) { const FVector2D G(Land(P.X + 4.f, P.Y) - Land(P.X - 4.f, P.Y), Land(P.X, P.Y + 4.f) - Land(P.X, P.Y - 4.f)); const FVector2D In = G.GetSafeNormal(); const float D[] = {0.f, 12.f, 70.f, 260.f}; return FVector(In.X, In.Y, 0) * D[K] * (.6f + .8f * Hash(P * .021f + FVector(K, 0, 0))); };
        for (int32 K = 0; K < 3; ++K)
        {
            const FVector P[] = {Drop(A, K) + Back(A, K), Drop(B, K) + Back(B, K), Drop(B, K + 1) + Back(B, K + 1), Drop(A, K + 1) + Back(A, K + 1)}; const FVector Nn = (N - FVector(0, 0, K * .45f)).GetSafeNormal();
            int32 V[4]; for (int32 Q = 0; Q < 4; ++Q) V[Q] = S.Vert(P[Q], Nn, FVector2D((P[Q].X + P[Q].Y) / 100.f, P[Q].Z / 100.f), FColor(0, 150, 0, 255));
            S.TriFacing(V[0], V[1], V[2], Nn); S.TriFacing(V[0], V[2], V[3], Nn);
        }
    };
    auto Has = [&](int32 I, int32 J) { return I >= 0 && J >= 0 && I < Nx && J < Ny && Kept[J * Nx + I]; };
    for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
    {
        if (!Has(I, J)) continue;
        if (!Has(I - 1, J)) Edge(I, J, I, J + 1, FVector(-1, 0, 0)); if (!Has(I + 1, J)) Edge(I + 1, J, I + 1, J + 1, FVector(1, 0, 0));
        if (!Has(I, J - 1)) Edge(I, J, I + 1, J, FVector(0, -1, 0)); if (!Has(I, J + 1)) Edge(I, J + 1, I + 1, J + 1, FVector(0, 1, 0));
    }

    // ---- the Astral along it: blocks come up through the break and hanging out beyond it, some with their piece of forest
    FMapSurf Deep; FRandomStream R(812);
    auto Block = [&](const FVector& C, const FVector& H, const FQuat& Q)
    {
        const FVector Ax[] = {Q.RotateVector(FVector(H.X, 0, 0)), Q.RotateVector(FVector(0, H.Y, 0)), Q.RotateVector(FVector(0, 0, H.Z))};
        for (int32 F = 0; F < 6; ++F) { const FVector N = Ax[F / 2] * (F % 2 ? -1.f : 1.f), U = Ax[(F / 2 + 1) % 3], V = Ax[(F / 2 + 2) % 3]; CabinKit::Face(Deep, C + N - U - V, C + N + U - V, C + N + U + V, C + N - U + V, N, FColor::White, U.GetSafeNormal(), V.GetSafeNormal()); }
    };
    for (float Y = -2500.f; Y < 3000.f; Y += R.FRandRange(55.f, 120.f))   // along the closed side, close and steep
    {
        const float Xe = Brink(Y); if (Land(Xe + 30.f, Y) < 0.f) continue; const bool bBeside = Y > -150.f && Y < 1150.f;
        const FVector H(R.FRandRange(30.f, 85.f), R.FRandRange(35.f, 90.f), R.FRandRange(50.f, 160.f)); Block(FVector(Xe - H.X - R.FRandRange(-8.f, 22.f), Y, GroundZ(Xe, Y) - H.Z + (bBeside ? R.FRandRange(-40.f, 95.f) : R.FRandRange(-70.f, 45.f))), H, FQuat(FVector(0, 0, 1), R.FRandRange(-.12f, .12f)));
        if (R.FRand() < .55f) { const FVector G(R.FRandRange(60.f, 190.f), R.FRandRange(60.f, 190.f), R.FRandRange(60.f, 260.f)); Block(FVector(Xe - 160.f - G.X - R.FRandRange(0.f, 420.f), Y + R.FRandRange(-60.f, 60.f), GroundZ(Xe, Y) + R.FRandRange(-420.f, 210.f)), G, FQuat(FVector(R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f), 2.f).GetSafeNormal(), R.FRandRange(-.5f, .5f))); }
    }
    for (int32 I = 0; I < 120; ++I)   // round the forest's far side
    {
        const float A = -2.35f + 4.7f * I / 119.f; FVector2D P(900.f, 200.f); const FVector2D D(FMath::Cos(A), FMath::Sin(A)); float Rr = 2400.f; while (Rr < 3700.f && Land(P.X + D.X * Rr, P.Y + D.Y * Rr) > 0.f) Rr += 12.f; P += D * Rr;
        if (P.X < Brink(P.Y) + 60.f) continue;
        const FVector H(R.FRandRange(50.f, 130.f), R.FRandRange(50.f, 130.f), R.FRandRange(60.f, 200.f)); const FQuat Q(FVector(0, 0, 1), A + R.FRandRange(-.2f, .2f));
        Block(FVector(P.X + D.X * (H.X + R.FRandRange(-12.f, 40.f)), P.Y + D.Y * (H.X + R.FRandRange(-12.f, 40.f)), GroundZ(P.X, P.Y) - H.Z + R.FRandRange(-60.f, 110.f)), H, Q);
        if (I % 3 == 0) { const float F = R.FRandRange(350.f, 1500.f); Block(FVector(P.X + D.X * F, P.Y + D.Y * F, R.FRandRange(-700.f, 400.f)), FVector(R.FRandRange(90.f, 300.f), R.FRandRange(90.f, 300.f), R.FRandRange(90.f, 320.f)), Q * FQuat(FVector(1, 0, 0), R.FRandRange(-.25f, .25f))); }
    }
    for (int32 I = 0; I < 11; ++I)   // pieces of the forest carried off on theirs
    {
        const FVector C(R.FRandRange(-2600.f, -900.f), -2300.f + I * 520.f + R.FRandRange(-120.f, 120.f), R.FRandRange(-520.f, 60.f)), H(R.FRandRange(180.f, 330.f), R.FRandRange(180.f, 330.f), R.FRandRange(90.f, 240.f)); Block(C - FVector(0, 0, H.Z + 22.f), H, FQuat::Identity);
        constexpr int32 N = 6; const int32 Base = S.V.Num(); auto Zz = [&](int32 A, int32 B) { const float U = A / float(N) * 2.f - 1.f, V = B / float(N) * 2.f - 1.f; return -22.f + 34.f * (1.f - U * U) * (1.f - V * V) + 6.f * FMath::Sin(A * 2.f + B * 3.f + I); };
        for (int32 B = 0; B <= N; ++B) for (int32 A = 0; A <= N; ++A) S.Vert(C + FVector((A / float(N) * 2.f - 1.f) * H.X, (B / float(N) * 2.f - 1.f) * H.Y, Zz(A, B)), FVector(0, 0, 1), FVector2D(A, B), FColor(130, 0, 0, 255));
        for (int32 B = 0; B < N; ++B) for (int32 A = 0; A < N; ++A) { const int32 P = Base + B * (N + 1) + A; S.TriFacing(P, P + 1, P + N + 2, FVector::UpVector); S.TriFacing(P, P + N + 2, P + N + 1, FVector::UpVector); }
        for (int32 K = 0; K < 3; ++K) { const FVector P = C + FVector(R.FRandRange(-.6f, .6f) * H.X, R.FRandRange(-.6f, .6f) * H.Y, -6.f); Plant(*FString::Printf(TEXT("SM_CabinFir%d"), R.RandRange(0, 2)), P, R.FRandRange(0.f, 360.f), R.FRandRange(.45f, .85f), R.FRandRange(-5.f, 5.f)); Plant(TEXT("SM_CabinHuckle0"), P + FVector(R.FRandRange(-90.f, 90.f), R.FRandRange(-90.f, 90.f), 0), R.FRandRange(0.f, 360.f), 1.f); }
    }
    Turn(S); Emit(TEXT("CabinGround"), S, TEXT("M_CabinGround"), true, true);
    Turn(Deep); Emit(TEXT("CabinAstral"), Deep, AstralDepth, false, false);
}

// A log lying with its middle over At, its foot at At's height, along Deg (0 along +X, 90 along +Y); the mesh runs on from its end.
void ACabinSetting::LogAt(const FVector& At, float Deg, float Scale)
{
    const float A = FMath::DegreesToRadians(Deg); Place(TEXT("SM_CabinLog"), At - FVector(FMath::Cos(A), FMath::Sin(A), 0) * 100.f * Scale, 90.f - Deg, Scale, true);
}

void ACabinSetting::BuildWoods()
{
    FRandomStream R(1213); FMapSurf Trunk; TArray<FVector> Put;   // (X, Y, its room)
    auto Stem = [&](const FVector& P, float Rr, float H) { Rod(Trunk, P - FVector(0, 0, 30.f), P + FVector(0, 0, H), Rr, Rr * .85f, FColor::White, 10, false); };
    auto Fir = [&](float X, float Y, int32 Kind, float Sc, float Yaw) { const FVector P = OnGround(X, Y, -6.f); Plant(*FString::Printf(TEXT("SM_CabinFir%d"), Kind), P, Yaw, Sc, R.FRandRange(-1.6f, 1.6f)); const float Rs[] = {27.f, 22.f, 33.f}; Stem(P, Rs[Kind] * Sc, 700.f); Put.Add(FVector(X, Y, 150.f)); ++Trees; };
    const FVector Old = CabinFir(); Put.Add(FVector(Old.X, Old.Y, 260.f));
    Place(TEXT("SM_CabinGiant"), Old, 90.f, 1.f, false); if (auto* C = Place(TEXT("SM_CabinGiantCollision"), Old, 90.f, 1.f, true)) C->SetVisibility(false);
    {   // the special fir (its own stream, so the rest of the woods keeps its draw); salal close round its foot, the dirt bare on the craft's side
        FRandomStream Rs(1215); const FVector P = OnGround(SpecialAt.X, SpecialAt.Y, -6.f); const FVector2D Away = (SpecialAt - CraftAt).GetSafeNormal(); const float Yaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Away.X, Away.Y)));
        Place(TEXT("SM_CabinOldFir"), P, Yaw, 1.f, false); if (auto* C = Place(TEXT("SM_CabinOldFirCollision"), P, Yaw, 1.f, true)) C->SetVisibility(false); Put.Add(FVector(SpecialAt.X, SpecialAt.Y, 240.f)); ++Trees;
        for (int32 K = 0; K < 9; ++K) { const float A = static_cast<float>(FMath::Atan2(Away.Y, Away.X)) + (K - 4) * .5f + Rs.FRandRange(-.15f, .15f), D = Rs.FRandRange(70.f, 120.f); const FVector2D Q = SpecialAt + FVector2D(FMath::Cos(A), FMath::Sin(A)) * D; Plant(K % 4 == 2 ? TEXT("SM_CabinSwordFern0") : TEXT("SM_CabinSalal"), OnGround(Q.X, Q.Y, -3.f), Rs.FRandRange(0.f, 360.f), Rs.FRandRange(.7f, 1.f)); }
    }
    Fir(LineTree0.X, LineTree0.Y, 0, 1.f, 40.f); Fir(LineTree1.X, LineTree1.Y, 2, .95f, 10.f);
    // the trunks: standing close along every edge of the open ground, thinning out deeper in
    for (int32 K = 0; K < 9000 && Trees < 190; ++K)
    {
        const float X = R.FRandRange(-600.f, 4000.f), Y = R.FRandRange(-3100.f, 3500.f), O = Open(X, Y); if (O > -40.f || Land(X, Y) < 90.f) continue;
        const float Room = O > -500.f ? 205.f : O > -1100.f ? 300.f : 390.f; bool bClear = true; for (const FVector& P : Put) if (FVector2D::DistSquared(FVector2D(P.X, P.Y), FVector2D(X, Y)) < FMath::Square(Room * .5f + P.Z * .5f + 30.f)) { bClear = false; break; }
        if (!bClear) continue; const float Kind = R.FRand(), Sc = R.FRandRange(.78f, 1.14f), Yaw = R.FRandRange(0.f, 360.f);   // Douglas fir, western hemlock, western white pine (the user, 2026-12-14)
        if (Kind < .46f) Fir(X, Y, R.RandRange(0, 2), Sc, Yaw);
        else { struct FKind { const TCHAR* M; float Rr; }; const FKind Ks[] = {{TEXT("SM_CabinHemlock0"), 21.f}, {TEXT("SM_CabinHemlock1"), 17.f}, {TEXT("SM_CabinPine0"), 24.f}, {TEXT("SM_CabinPine1"), 20.f}}; const FKind& T = Ks[(Kind < .82f ? 0 : 2) + R.RandRange(0, 1)]; const FVector P = OnGround(X, Y, -6.f); Plant(T.M, P, Yaw, Sc, R.FRandRange(-1.6f, 1.6f)); Stem(P, T.Rr * Sc, 700.f); Put.Add(FVector(X, Y, 150.f)); ++Trees; }
        Put.Last().Z = Room;
    }
    for (int32 K = 0, N = 0; K < 3000 && N < 60; ++K)   // the young ones in the light at the edge
    {
        const float X = R.FRandRange(-500.f, 2200.f), Y = R.FRandRange(-2300.f, 2700.f), O = Open(X, Y); if (O > -165.f || O < -560.f || Land(X, Y) < 60.f) continue;
        bool bClear = true; for (const FVector& P : Put) if (FVector2D::DistSquared(FVector2D(P.X, P.Y), FVector2D(X, Y)) < FMath::Square(95.f)) { bClear = false; break; } if (!bClear) continue;
        const float V = R.FRand(), Sc = R.FRandRange(.6f, 1.15f); const FVector P = OnGround(X, Y, -3.f); Plant(V < .35f ? TEXT("SM_CabinHemYoung0") : V < .62f ? TEXT("SM_CabinHemYoung1") : V < .74f ? TEXT("SM_CabinPineYoung0") : V < .88f ? TEXT("SM_CabinFirYoung1") : TEXT("SM_CabinFirYoung0"), P, R.FRandRange(0.f, 360.f), Sc); Stem(P, 8.f * Sc, 260.f);   // (mostly hemlock: it grows in the shade) Put.Add(FVector(X, Y, 80.f)); ++N;
    }
    // old felled giants' stumps, mossed over, huckleberry grown out of them
    for (int32 K = 0, N = 0; K < 2000 && N < 14; ++K)
    {
        const float X = R.FRandRange(-450.f, 2200.f), Y = R.FRandRange(-2400.f, 2700.f), O = Open(X, Y); if (O > -120.f || O < -480.f || Land(X, Y) < 140.f) continue;
        bool bClear = true; for (const FVector& P : Put) if (FVector2D::DistSquared(FVector2D(P.X, P.Y), FVector2D(X, Y)) < FMath::Square(N % 2 ? 120.f : 135.f)) { bClear = false; break; } if (!bClear) continue;
        const float Sc = R.FRandRange(.75f, 1.2f), Yaw = R.FRandRange(0.f, 360.f); const FVector P = OnGround(X, Y, -4.f); Place(TEXT("SM_CabinOldStump"), P, Yaw, Sc, true); Plant(N % 3 ? TEXT("SM_CabinHuckle0") : TEXT("SM_CabinSalal"), P + FVector(0, 0, 88.f * Sc), Yaw, .8f); if (N % 4 == 1) Plant(TEXT("SM_CabinHemYoung0"), P + FVector(8.f, 5.f, 84.f * Sc), Yaw, .7f); Put.Add(FVector(X, Y, 120.f)); ++N;
    }
    // the undergrowth: salal and evergreen huckleberry, a sword fern here and there, thick where the light reaches (rhododendron only by the cabin)
    TArray<FVector2D> Low;
    for (int32 K = 0; K < 26000 && Low.Num() < 1250; ++K)
    {
        const float X = R.FRandRange(-600.f, 3600.f), Y = R.FRandRange(-2900.f, 3200.f), O = Open(X, Y); if (O > 2.f || Land(X, Y) < 35.f || FVector2D::DistSquared(FVector2D(X, Y), SpecialAt) < 75.f * 75.f) continue; if (O < -350.f && R.FRand() < .72f) continue;
        bool bClear = true; const float Gap = O > -200.f ? 62.f : 95.f; for (const FVector2D& P : Low) if (FMath::Abs(P.X - X) < Gap && FVector2D::DistSquared(P, FVector2D(X, Y)) < Gap * Gap) { bClear = false; break; } if (!bClear) continue;
        const float Patch = .5f + .5f * FMath::Sin(X * .0048f + 1.f) * FMath::Sin(Y * .0055f + 2.f), V = R.FRand(), Yaw = R.FRandRange(0.f, 360.f), Sc = R.FRandRange(.72f, 1.2f) * (O > -60.f ? .8f : 1.f); const FVector P = OnGround(X, Y, -2.f);
        const TCHAR* M = V < .13f ? (K % 2 ? TEXT("SM_CabinSwordFern0") : TEXT("SM_CabinSwordFern1")) : V < .3f + .45f * Patch ? TEXT("SM_CabinSalal") : K % 3 ? TEXT("SM_CabinHuckle0") : TEXT("SM_CabinHuckle1");
        Plant(M, P, Yaw, Sc); Low.Add(FVector2D(X, Y));
    }
    // the drive's two sides (the user's photograph): salal and huckleberry right up to the ruts, last year's ferns gone brown among them
    const FVector2D Dr[] = {FVector2D(875.f, -1780.f), FVector2D(790.f, -1400.f), FVector2D(600.f, -900.f), FVector2D(400.f, -540.f)};
    for (int32 K = 0; K < 3; ++K) for (const float Sd : {-1.f, 1.f}) for (float U = 30.f; U < (Dr[K + 1] - Dr[K]).Size(); U += R.FRandRange(44.f, 70.f))
    {
        const FVector2D D = (Dr[K + 1] - Dr[K]).GetSafeNormal(), P = Dr[K] + D * U + FVector2D(-D.Y, D.X) * Sd * R.FRandRange(152.f, 188.f); if (FVector2D::Distance(P, DriveHead) < 190.f || (K == 2 && U > 300.f)) continue;
        const float V = R.FRand(); Plant(V < .26f ? TEXT("SM_CabinFernDead") : V < .7f ? TEXT("SM_CabinSalal") : V < .95f ? TEXT("SM_CabinHuckle0") : TEXT("SM_CabinRhodo"), OnGround(static_cast<float>(P.X), static_cast<float>(P.Y), -3.f), R.FRandRange(0.f, 360.f), R.FRandRange(.5f, .78f));
    }
    // the trail's two sides (the user's video): salal, Oregon-grape-like huckleberry and sword fern crowding in, leaning over it
    for (int32 K = 0; K + 1 < UE_ARRAY_COUNT(Trail); ++K) for (const float Sd : {-1.f, 1.f}) for (float U = 40.f; U < (Trail[K + 1] - Trail[K]).Size(); U += R.FRandRange(36.f, 58.f))
    {
        const FVector2D D = (Trail[K + 1] - Trail[K]).GetSafeNormal(), P = Trail[K] + D * U + FVector2D(-D.Y, D.X) * Sd * R.FRandRange(84.f, 128.f); if (FVector2D::Distance(P, FirAt) < 260.f) continue;
        const float V = R.FRand(); Plant(V < .2f ? TEXT("SM_CabinSwordFern0") : V < .62f ? TEXT("SM_CabinSalal") : TEXT("SM_CabinHuckle0"), OnGround(static_cast<float>(P.X), static_cast<float>(P.Y), -3.f), R.FRandRange(0.f, 360.f), R.FRandRange(.62f, .95f));
    }
    // the photographs' own: rhododendrons and salal along the front rails and under the bay's window
    struct FBush { float X, Y, Sc; const TCHAR* M; }; const TCHAR* const Rh = TEXT("SM_CabinRhodo"); const TCHAR* const Sa = TEXT("SM_CabinSalal");
    for (const FBush& B : {FBush{70.f, -120.f, 1.1f, Rh}, FBush{-85.f, -70.f, 1.f, Rh}, FBush{600.f, -160.f, .95f, Rh}, FBush{165.f, -80.f, .9f, Sa}, FBush{490.f, -125.f, 1.05f, Rh}, FBush{590.f, -80.f, .95f, Sa}, FBush{430.f, -200.f, .7f, Sa}, FBush{-30.f, -190.f, .9f, Sa}, FBush{60.f, 1085.f, .78f, Rh}, FBush{165.f, 1060.f, .6f, Sa}, FBush{-70.f, 1010.f, .8f, Sa}, FBush{-80.f, 420.f, .7f, Sa}, FBush{-90.f, 700.f, .6f, Sa}})
        Plant(B.M, OnGround(B.X, B.Y, -3.f), B.X * 3.f, B.Sc);
    for (const FVector& B : {FVector(690.f, 60.f, .8f), FVector(655.f, 250.f, .55f), FVector(20.f, -250.f, .9f), FVector(520.f, -180.f, .8f), FVector(-95.f, 250.f, .8f), FVector(-100.f, 880.f, .75f), FVector(640.f, 1130.f, .7f)}) Plant(TEXT("SM_CabinSwordFern0"), OnGround(B.X, B.Y, -2.f), B.Y, B.Z);
    // fallen timber in the forest, cones and the odd windfall on the open ground
    for (const FVector& L : {FVector(1900.f, -620.f, 20.f), FVector(1350.f, 620.f, 75.f), FVector(1700.f, 1500.f, -30.f), FVector(1250.f, -1650.f, 110.f), FVector(-120.f, -1250.f, 80.f), FVector(1010.f, -700.f, 62.f), FVector(1130.f, 1950.f, 100.f), FVector(-230.f, 2050.f, 120.f)}) { Place(L.X > 1400.f ? TEXT("SM_CabinWindfall0") : TEXT("SM_CabinWindfall1"), OnGround(L.X, L.Y, -6.f), 90.f - L.Z, 1.f, true); Plant(TEXT("SM_CabinSalal"), OnGround(L.X + 60.f, L.Y + 60.f, -4.f), L.Y, .8f); }
    for (int32 K = 0, N = 0; K < 900 && N < 170; ++K) { const float X = R.FRandRange(-250.f, 1300.f), Y = R.FRandRange(-2000.f, 2300.f); if (Open(X, Y) < -60.f || (X > -40.f && X < 660.f && Y > -230.f && Y < 1060.f) || Land(X, Y) < 30.f) continue; Plant(TEXT("SM_CabinCone"), OnGround(X, Y, .6f), R.FRandRange(0.f, 360.f), R.FRandRange(.8f, 1.5f)); ++N; }
    Turn(Trunk); if (auto* C = Emit(TEXT("CabinTrunkBlock"), Trunk, TEXT("M_CabinBark"), true, false)) C->SetVisibility(false);
}

void ACabinSetting::BuildYard(FMapSurf& S, FMapSurf& Look)
{
    const FVector X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1); FRandomStream R(77); FMapSurf Wall;   // (Wall: what blocks, unseen)
    const FColor Grey = CK(KWood, .2f, .17f, .135f), Old = CK(KWood, .26f, .19f, .13f), Tin = CK(KMetal, .34f, .35f, .35f), Mossy = CK(KMetal, .16f, .19f, .1f), Red = CK(KMetal, .42f, .1f, .03f), Iron = CK(KMetal, .03f, .03f, .032f), Char = CK(KWood, .022f, .017f, .014f), Stone = CK(KPaint, .17f, .165f, .155f);
    // ---- the fire behind the rear steps: its ring of stones, the logs leaned in, the embers
    const FVector F = OnGround(FireAt.X, FireAt.Y);
    for (int32 I = 0; I < 13; ++I) { const float A = UE_TWO_PI * I / 13.f + R.FRandRange(-.08f, .08f), Rr = R.FRandRange(57.f, 63.f); const float Sh = R.FRandRange(.78f, 1.15f) * (.8f + .4f * Hash(FVector(I, 3, 1))); Puff(S, F + FVector(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, 6.f), FVector(12.5f, 15.f, 11.f) * Sh, CK(KPaint, .12f + .07f * Hash(FVector(I, 1, 7)), .12f + .06f * Hash(FVector(I, 1, 7)), .11f + .06f * Hash(FVector(I, 1, 7))), 2.7f, FQuat(Z, A) * FQuat(X, R.FRandRange(-.3f, .3f)), 18, 11); }
    Puff(Look, F + FVector(0, 0, 1.f), FVector(50.f, 50.f, 5.f), CK(KPaint, .06f, .057f, .054f), 2.2f, FQuat::Identity, 28, 8); Puff(Look, F + FVector(0, 0, 4.f), FVector(26.f, 26.f, 5.f), CK(KGlow, .55f, .1f, .015f), 2.2f, FQuat::Identity, 22, 8);
    for (int32 I = 0; I < 7; ++I) { const float A = UE_TWO_PI * I / 7.f + .3f; const FVector D(FMath::Cos(A), FMath::Sin(A), 0); Rod(S, F + D * R.FRandRange(34.f, 46.f) + Z * 5.f, F - D * 4.f + Z * R.FRandRange(30.f, 44.f), R.FRandRange(3.6f, 5.4f), R.FRandRange(2.6f, 3.8f), Char, 9); }
    Fire(F + Z * 9.f, 58.f, 78.f); Loop(TEXT("SFX_FeyFireLoop_00"), F + Z * 30.f, .55f, 900.f);
    // round it: log benches on their stumps, loose stumps, the cable-spool table, a roasting stick against it
    for (const FVector& B : {FVector(62.f, 1790.f, 95.f), FVector(225.f, 1935.f, 8.f), FVector(435.f, 1850.f, -62.f)})
    {
        const float A = FMath::DegreesToRadians(B.Z); const FVector D(FMath::Cos(A), FMath::Sin(A), 0); LogAt(OnGround(B.X, B.Y, 22.f), B.Z, .9f);
        for (const float Sd : {-1.f, 1.f}) { const FVector P = OnGround(B.X + D.X * Sd * 62.f, B.Y + D.Y * Sd * 62.f, 0.f); Rod(S, P - Z * 6.f, P + Z * 24.f, 14.f, 13.f, Grey, 14); }
    }
    for (const FVector& B : {FVector(105.f, 1615.f, 1.f), FVector(455.f, 1690.f, .9f), FVector(500.f, 1960.f, 1.05f), FVector(-30.f, 1960.f, 1.1f)}) Place(TEXT("SM_CabinStump"), OnGround(B.X, B.Y, -2.f), B.X, B.Z, true);
    { const FVector C = OnGround(560.f, 1790.f); Rod(S, C, C + Z * 4.f, 40.f, 40.f, Old, 30); Rod(S, C + Z * 4.f, C + Z * 50.f, 17.f, 17.f, Old, 18); Rod(S, C + Z * 50.f, C + Z * 54.f, 40.f, 40.f, Old, 30); Rod(Look, C + Z * 54.f, C + Z * 54.3f, 3.6f, 3.6f, Iron, 12); Rod(Look, C + FVector(14.f, -9.f, 54.f), C + FVector(14.f, -9.f, 64.f), 3.8f, 4.2f, CK(KPaint, .05f, .12f, .25f), 14); Rod(Look, C + FVector(-43.f, -6.f, 1.f), C + FVector(-36.f, 2.f, 96.f), .9f, .6f, Old, 6); }
    // the strip of turf from the rear steps to the fire
    for (int32 I = 0; I < 14; ++I)
    {
        auto P = [&](int32 K, float Sd) { const float T = K / 14.f, Yy = FMath::Lerp(1062.f, 1640.f, T), Xx = FMath::Lerp(393.f, 292.f, T * T) + Sd * 54.f; return OnGround(Xx, Yy, 1.4f); };
        CabinKit::Face(Look, P(I, -1.f), P(I, 1.f), P(I + 1, 1.f), P(I + 1, -1.f), Z, CK(KTurf, .075f, .17f, .045f), X, Y);
    }
    // ---- the firewood shed across the Astral's line, its open side to the fire: rough posts, tin roof, split fir stacked to the beam
    {
        const float G = GroundZ(ShedHi.X, 1640.f), Xa = ShedLo.X, Xb = ShedHi.X, Ya = ShedLo.Y, Yb = ShedHi.Y, Zf = G + 14.f, Hf = G + 218.f, Hb = G + 168.f; auto Top = [&](float U) { return FMath::Lerp(Hb, Hf, (U - Xa) / (Xb - Xa)); };
        for (float U = Xa; U < Xb - 2.f; U += 15.f) Box(S, FVector(U, Ya, Zf - 4.f), FVector(U + 14.2f, Yb, Zf), Grey, 1); for (const float V : {Ya + 14.f, (Ya + Yb) * .5f, Yb - 14.f}) Box(S, FVector(Xa, V - 5.f, Zf - 18.f), FVector(Xb, V + 5.f, Zf - 4.f), Grey, 0);
        for (const float U : {Xa + 5.f, Xb - 5.f}) for (const float V : {Ya + 5.f, (Ya + Yb) * .5f, Yb - 5.f}) Rod(S, FVector(U, V, G - 25.f), FVector(U, V, Top(U) - 4.f), 5.6f, 5.f, Old, 10); for (const float U : {Xa + 5.f, Xb - 5.f}) Bar(S, FVector(U, Ya - 18.f, Top(U) - 4.f), FVector(U, Yb + 18.f, Top(U) - 4.f), 7.f, 12.f, Grey);
        for (float V = Ya; V <= Yb + 1.f; V += 64.f) Bar(Look, FVector(Xa - 26.f, V, Top(Xa - 26.f) + 5.f), FVector(Xb + 34.f, V, Top(Xb + 34.f) + 5.f), 5.f, 8.f, Grey);
        for (int32 K = 0; K < 5; ++K) { const FVector U(0, 1, 0), V = FVector(-(Xb - Xa), 0, Hb - Hf).GetSafeNormal(); Corrugated(Look, FVector(Xb + 36.f + (K % 2) * 4.f, Ya - 22.f + K * 74.f, Top(Xb + 36.f) + 11.f + (K % 2) * 1.4f), U, V, 78.f, 356.f, K == 3 ? Red : K == 1 ? Mossy : Tin); } CabinKit::Face(Wall, FVector(Xb + 36.f, Ya - 22.f, Top(Xb + 36.f) + 11.f), FVector(Xb + 36.f, Yb + 30.f, Top(Xb + 36.f) + 11.f), FVector(Xa - 28.f, Yb + 30.f, Top(Xa - 28.f) + 11.f), FVector(Xa - 28.f, Ya - 22.f, Top(Xa - 28.f) + 11.f), Z, Grey, X, Y);
        for (float V = Ya + 2.f; V < Yb - 8.f; V += 19.f) Box(S, FVector(Xa - 1.f, V, Zf), FVector(Xa + 1.6f, V + 17.f, Top(Xa) - 12.f), Grey, 2); for (const float V : {Ya, Yb}) for (float U = Xa + 2.f; U < Xb - 14.f; U += 19.f) Box(S, FVector(U, V - 1.3f, Zf), FVector(U + 17.f, V + 1.3f, Top(U) - 14.f), Grey, 2);
        int32 N = 0; for (int32 D = 0; D < 4; ++D) for (float V = Ya + 14.f; V < Yb - 10.f; V += 8.7f) { const float High = FMath::Lerp(146.f, D ? 120.f : 66.f, Smooth(Ya + 150.f, Yb - 30.f, V)) + 14.f * FMath::Sin(V * .05f + D); for (float Zz = Zf + 6.f; Zz < Zf + High; Zz += 7.7f) if (D == 0 || Zz > Zf + High - 30.f || V < Ya + 30.f) Plant(*FString::Printf(TEXT("SM_CabinSplit%d"), (N++) % 3), FVector(Xb - 34.f - D * 47.f + R.FRandRange(-3.f, 3.f), V + R.FRandRange(-1.f, 1.f), Zz), 90.f + R.FRandRange(-3.f, 3.f), R.FRandRange(.92f, 1.08f), R.FRandRange(0.f, 360.f)); }
        Box(Wall, FVector(Xb - 205.f, Ya + 6.f, Zf), FVector(Xb - 16.f, Ya + 170.f, Zf + 140.f), Grey); Box(Wall, FVector(Xb - 205.f, Ya + 170.f, Zf), FVector(Xb - 16.f, Yb - 8.f, Zf + 72.f), Grey);
        // the chopping block before it, the maul standing in it, chips about
        const FVector C = OnGround(5.f, 1560.f, -2.f); Place(TEXT("SM_CabinStump"), C, 30.f, 1.15f, true); Rod(Look, C + FVector(3.f, 0, 48.f), C + FVector(36.f, 12.f, 118.f), 1.5f, 1.6f, Old, 8); Bar(Look, C + FVector(-5.f, -3.f, 51.f), C + FVector(10.f, 3.f, 52.f), 4.4f, 6.f, Iron); for (int32 I = 0; I < 5; ++I) Plant(*FString::Printf(TEXT("SM_CabinSplit%d"), I % 3), OnGround(C.X + R.FRandRange(-75.f, 60.f), C.Y + R.FRandRange(-70.f, 70.f), 5.f), R.FRandRange(0.f, 360.f), 1.f, R.FRandRange(0.f, 360.f));
    }
    // ---- round the cabin's rear: the hoop of split wood under the kitchen window, the pail, the tin lean-to by the corner, the
    // sheets on their pallet along the side, the folding chairs under the bay
    {
        const FVector C(524.f, Rear + 24.f, 45.f); constexpr int32 N = 28; for (const float V : {-14.f, 14.f}) for (int32 I = 0; I < N; ++I) { const float A = UE_TWO_PI * I / N, B = UE_TWO_PI * (I + 1) / N; Rod(S, C + FVector(FMath::Cos(A) * 43.f, V, FMath::Sin(A) * 43.f), C + FVector(FMath::Cos(B) * 43.f, V, FMath::Sin(B) * 43.f), 1.2f, 1.2f, Iron, 6, false); } for (const float Sd : {-1.f, 1.f}) Bar(S, C + FVector(Sd * 22.f, -18.f, -43.f), C + FVector(Sd * 22.f, 18.f, -43.f), 4.f, 4.f, Iron);
        int32 K = 0; for (float Zz = -36.f; Zz < 24.f; Zz += 7.6f) for (float U = -38.f; U <= 38.f; U += 8.6f) if (U * U + Zz * Zz < 37.f * 37.f) Plant(*FString::Printf(TEXT("SM_CabinSplit%d"), (K++) % 3), C + FVector(U + (FMath::RoundToInt(Zz / 7.6f) & 1) * 4.f, 0, Zz), R.FRandRange(-3.f, 3.f), 1.f, R.FRandRange(0.f, 360.f)); Box(Wall, C + FVector(-38.f, -18.f, -43.f), C + FVector(38.f, 18.f, 16.f), Iron);
        for (const FVector& P : {FVector(318.f, 812.f, 4.f), FVector(317.f, 829.f, 4.6f)}) Puff(S, P, FVector(7.f, 9.f, P.Z), CK(KPaint, .2f, .2f, .18f), 2.3f, FQuat(Z, P.Z), 16, 10);   // the two river stones by the bay's wall
        const FVector2D Pl[] = {{14.f, 30.f}, {13.f, 16.f}, {10.5f, 0.f}}; S.LatheSmooth(FVector(580.f, 900.f, 0.f), Pl, 22, CK(KPaint, .46f, .45f, .4f), 3); const FVector2D Pi[] = {{10.f, 1.f}, {12.4f, 16.f}, {13.4f, 30.f}}; S.LatheSmooth(FVector(580.f, 900.f, 0.f), Pi, 22, CK(KPaint, .3f, .3f, .27f), 3);
        {   // the upright tin closet by the rear corner, its sloped top deep in moss
            const float G = GroundZ(665.f, 840.f), Xa = 626.f, Xb = 716.f, Ya = 792.f, Yb = 884.f; for (const float V : {Ya, Yb}) Corrugated(Look, FVector(Xa, V, G - 4.f), X, Z, Xb - Xa, 152.f, Tin); for (const float U : {Xa, Xb}) Corrugated(Look, FVector(U, Ya, G - 4.f), Y, Z, Yb - Ya, U < 650.f ? 168.f : 152.f, U > 700.f ? Mossy : Tin);
            Box(Wall, FVector(Xa, Ya, G - 5.f), FVector(Xb, Yb, G + 150.f), Grey); const FVector V = FVector(Xb - Xa + 22.f, 0, -20.f).GetSafeNormal(); Corrugated(Look, FVector(Xa - 8.f, Ya - 8.f, G + 169.f), Y, V, Yb - Ya + 16.f, 116.f, Mossy); Puff(S, FVector((Xa + Xb) * .5f, (Ya + Yb) * .5f, G + 162.f), FVector(50.f, 48.f, 5.f), CK(KTurf, .13f, .17f, .025f), 4.f, FQuat(Y, .18f), 30, 10);
        }
        const float Gs = GroundZ(655.f, 440.f); for (int32 I = 0; I < 6; ++I) Box(S, FVector(628.f, 340.f + I * 40.f, Gs + 9.f), FVector(690.f, 352.f + I * 40.f, Gs + 12.f), Grey, 0); for (const float U : {630.f, 686.f}) Box(S, FVector(U - 3.f, 338.f, Gs - 4.f), FVector(U + 3.f, 556.f, Gs + 9.f), Grey, 1); for (int32 I = 0; I < 5; ++I) Corrugated(Look, FVector(626.f + I * 1.5f, 330.f + (I % 3) * 7.f, Gs + 14.f + I * 1.9f), X, Y, 64.f, 226.f - I * 6.f, I == 4 ? Red : I == 2 ? Mossy : Tin); Box(Wall, FVector(627.f, 332.f, Gs + 10.f), FVector(691.f, 560.f, Gs + 23.f), Grey);
        const FColor Teal = CK(KPaint, .035f, .2f, .2f); for (int32 I = 0; I < 4; ++I) { const float U = 24.f + I * 5.f, Gc = GroundZ(40.f, 1000.f); const FVector T(-.1f, -.16f, 1.f); auto P = [&](float Wd, float H) { return FVector(U + Wd, End + 24.f + I * 4.f, Gc) + T * H; }; for (const float Wd : {0.f, 42.f}) Bar(Look, P(Wd, 2.f), P(Wd, 82.f), 2.f, 2.f, Iron); Bar(Look, P(1.f, 66.f), P(41.f, 66.f), 2.f, 26.f, Teal); Bar(Look, P(1.f, 34.f), P(41.f, 34.f), 2.f, 30.f, Teal); }
    }
    // ---- the front porch's chairs, its lamp and the rear's; the power line off into the trees
    CabinProps::Armchair(S, Look, FVector(84.f, 178.f, 0), -78.f, CK(KCloth, .035f, .12f, .36f)); CabinProps::Armchair(S, Look, FVector(176.f, 186.f, 0), -96.f, CK(KCloth, .035f, .12f, .36f)); for (const FVector2D& P : {FVector2D(86.f, 172.f), FVector2D(175.f, 180.f)}) Puff(Look, FVector(P.X, P.Y, 51.f), FVector(19.f, 8.f, 15.f), CK(KCloth, .5f, .5f, .46f), 3.f, FQuat(X, .6f)); CabinProps::Armchair(S, Look, FVector(548.f, 176.f, 0), -108.f, CK(KCloth, .04f, .2f, .2f)); CabinProps::Bench(S, FVector(448.f, 214.f, 0), 0.f, 74.f, 26.f, 44.f, Old);
    FMapSurf Jar; auto Lantern = [&](const FVector& C, float Out, float Cd)
    {
        Rod(Jar, C + FVector(0, -Out * 8.6f, 8.f), C + FVector(0, -Out * 7.f, 8.f), 5.f, 5.f, Iron, 16); Bar(Jar, C + FVector(0, -Out * 8.f, 8.f), C + FVector(0, 0, 8.f), 3.f, 3.f, Iron); Rod(Jar, C + Z * 4.f, C + Z * 10.f, 4.6f, 4.2f, Iron, 16); Puff(Jar, C - Z * 4.f, FVector(3.9f, 3.9f, 8.f), CK(KGlow, 1.f, .6f, .27f), 3.f, FQuat::Identity, 16, 12);   // a plain jar lamp (no shadow of its own)
        Lamp(C + FVector(0, Out * 13.f, -2.f), FLinearColor(1.f, .58f, .27f), Cd, 1300.f, true, 6.f);
    };
    Lantern(FVector(228.f, Front - 9.f, 168.f), -1.f, 6.f); Lantern(FVector(418.f, Rear + 9.f, 168.f), 1.f, 6.f); Turn(Jar); Emit(TEXT("CabinJarLamps"), Jar, TEXT("M_CabinSurface"), false, false);
    { const FVector A(W + 4.f, 707.f, 214.f), B(1720.f, 1180.f, 620.f); TArray<FVector> C; for (int32 I = 0; I <= 16; ++I) { const float T = I / 16.f; C.Add(FMath::Lerp(A, B, double(T)) - Z * (90.f * 4.f * T * (1.f - T))); } Pipe(Look, C, 1.f, CK(KPaint, .01f, .01f, .01f), 6); const FVector G = OnGround(1720.f, 1180.f); Rod(S, G - Z * 20.f, FVector(1720.f, 1180.f, 690.f), 14.f, 10.f, CK(KWood, .12f, .09f, .065f), 14); Bar(Look, FVector(1665.f, 1180.f, 640.f), FVector(1775.f, 1180.f, 640.f), 9.f, 11.f, Grey); }
    // ---- the craft, standing where the map has it, dark
    Place(TEXT("SM_CabinSaucer"), OnGround(CraftAt.X, CraftAt.Y), 20.f, 1.f, true);
    Turn(Wall); if (auto* C = Emit(TEXT("CabinYardBlock"), Wall, TEXT("M_CabinSurface"), true, false)) C->SetVisibility(false);
}

void ACabinSetting::BuildMushrooms(FMapSurf& S)
{
    // the map's ring of lights: down the forest's edge, and down the cabin's side; a few on down the trail into the woods
    const FVector2D At[] = {{1010.f, 60.f}, {880.f, 180.f}, {868.f, 560.f}, {872.f, 930.f}, {850.f, 1230.f}, {560.f, -165.f}, {668.f, 95.f}, {640.f, 300.f}, {722.f, 730.f}, {660.f, 1015.f}, {1530.f, -370.f}, {1640.f, -660.f}, {1735.f, -925.f}}; const FColor Stem = CK(KPaint, .5f, .48f, .42f);
    UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Cabin/M_CabinGlow.M_CabinGlow"));
    for (int32 I = 0; I < UE_ARRAY_COUNT(At); ++I)
    {
        const float H = 22.f + 7.f * Hash(FVector(I, 5, 2)), Rr = 8.f + 2.6f * Hash(FVector(I, 2, 9)); const FVector G = OnGround(At[I].X, At[I].Y), T = G + FVector(1.5f, 0, H); Rod(S, G - FVector(0, 0, 8.f), T, 1.7f, 1.2f, Stem, 10);
        FMapSurf Cap; const FVector2D P[] = {{0.f, Rr * .74f}, {Rr * .55f, Rr * .62f}, {Rr * .95f, Rr * .2f}, {Rr, 0.f}, {Rr * .8f, -Rr * .08f}, {0.f, Rr * .12f}}; Cap.LatheSmooth(T, P, 24, FColor::White, 4); Turn(Cap);
        UProceduralMeshComponent* M = Emit(*FString::Printf(TEXT("CabinMushroom%d"), I), Cap, TEXT("M_CabinGlow"), false, false);
        UMaterialInstanceDynamic* Mid = Glow ? UMaterialInstanceDynamic::Create(Glow, this) : nullptr; if (Mid && M) M->SetMaterial(0, Mid); Caps.Add(Mid); CapPhase.Add(I * .213f);
        CapLights.Add(Lamp(T + FVector(0, 0, Rr + 4.f), FLinearColor::White, .55f, 260.f, false, 5.f));
    }
}

void ACabinSetting::BuildStrings(FMapSurf& Look)
{
    const FVector P[] = {FVector(601.f, 968.f, 224.f), FVector(LineTree0.X - 22.f, LineTree0.Y - 10.f, 238.f), FVector(LineTree1.X - 10.f, LineTree1.Y - 28.f, 262.f)}; const FColor Wire = CK(KPaint, .012f, .014f, .012f), Bulb = CK(KGlow, 1.f, .62f, .26f);
    for (int32 K = 0; K + 1 < UE_ARRAY_COUNT(P); ++K)
    {
        const float Ln = static_cast<float>((P[K + 1] - P[K]).Size()), Sag = Ln * .07f; const int32 N = FMath::RoundToInt(Ln / 42.f); auto At = [&](float T) { return FMath::Lerp(P[K], P[K + 1], double(T)) - FVector(0, 0, Sag * 4.f * T * (1.f - T)); };
        TArray<FVector> L; for (int32 I = 0; I <= N; ++I) L.Add(At(float(I) / N)); Pipe(Look, L, .4f, Wire, 5);
        for (int32 I = 1; I < N; ++I) { const FVector B = L[I]; Rod(Look, B, B - FVector(0, 0, 3.2f), .9f, 1.1f, Wire, 8); Puff(Look, B - FVector(0, 0, 6.f), FVector(2.f, 2.f, 3.f), Bulb, 2.2f, FQuat::Identity, 10, 8); }
        for (const float T : {.2f, .5f, .8f}) Lamp(At(T) - FVector(0, 0, 12.f), FLinearColor(1.f, .62f, .3f), 1.6f, 620.f, false, 14.f);
    }
}
