// Collided Desert E8 (Claude, 2026-12-25; docs/regions/COLLIDED-DESERT.md, the 2D game's desert_east_8.txt): the archipelago, "where the
// ground has mostly gone". The Astral Sea is the map; what is left of the worlds is islands in it, some joined by causeways a few paces
// wide that change from one world to the next halfway across. The way over, each stretch asking for a move he already has:
//  - a causeway of sand turning to jungle, onto Chult's island;
//  - four pieces of four worlds adrift between it and a temple's floor, one of them a ferry: his jumps timed to them;
//  - a wind that rises out of the Sea off the temple's brink: up it, and flung out of its side onto a castle's broken tower;
//  - along the castle's wall over two breaks to its end, where a golden leaf lies: on it, the long leap down to a frozen island;
//  - three more pieces adrift, to the last shore. Beyond that the trio's light stands over the Sea (the arena is the next slice).
// Two islands lie off the line, down causeways of their own (the Feywild's, a ship's deck), and three can only be looked at.
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "DesertSack.h"
#include "FeyMesh.h"
#include "CityDayKit.h"
#include "ShipRope.h"
#include "CigarettePickup.h"
#include "ChuckCharacter.h"
#include "ChuckClimbable.h"
#include "ProceduralMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"

namespace Desert { void HangSword(FMapSurf& S, const FVector& Top, const FVector& Side, const FVector& Out, float Width, float Drop, float Seed, float Scale); }   // DesertEast5.cpp

namespace DesertE8
{
    using namespace Desert;
    using namespace CityDayKit;
    enum EWorld8 : int32 { VFrost, VFey, VSand, VCity, VHell, VShip, VCastle, VChult, VTemple, VCount };
    // An island: its middle and its ground's height, half sizes, how square it is (2 an ellipse, 6 nearly a rectangle), how rough its
    // ground is away from the way over it, how deep it hangs.
    struct FIsle { int32 W; FVector C; float Rx, Ry, P, Relief, Depth, Seed; };
    enum EIsle : int32 { IJungle, ITemple, ICastle, IIce, IShore, IFey, IDeck, IRoad, IWild, IHell, ICount };
    const FIsle Isles[ICount] = {
        {VChult, {157000, 2400, 930}, 1100, 1050, 4.f, 60, 1900, 1.3f}, {VTemple, {161182, 2400, 940}, 1317, 1200, 6.f, 0, 2100, 2.7f}, {VCastle, {165000, 2400, 950}, 1500, 1450, 5.f, 26, 2400, 3.9f},
        {VFrost, {169000, 2400, 950}, 1350, 1250, 3.f, 70, 1800, 5.1f}, {VSand, {174740, 2000, 980}, 2000, 2100, 5.f, 150, 2600, 6.4f}, {VFey, {158300, 6700, 960}, 1150, 1100, 2.6f, 60, 2000, 7.7f},
        {VShip, {169600, -1700, 935}, 1250, 640, 7.f, 0, 900, 8.2f},
        {VCity, {157400, -5600, 760}, 2300, 760, 8.f, 0, 1500, 9.6f}, {VChult, {170600, 9800, 1750}, 1700, 1450, 3.f, 160, 3000, 10.9f}, {VHell, {163600, -8200, 1450}, 1500, 1300, 4.f, 90, 2800, 12.3f}};
    // the middle line of the way over: the ground is level along it
    const FVector2D Way[] = {{155900, 2350}, {158300, 2400}, {162500, 2400}, {166600, 2400}, {170200, 2400}, {171300, 2000}, {174300, 2000}, {176200, 1900}};
    float FromSeg(const FVector2D& Q, const FVector2D& A, const FVector2D& B) { const FVector2D D = B - A; const double T = FMath::Clamp(FVector2D::DotProduct(Q - A, D) / D.SizeSquared(), 0., 1.); return float(FVector2D::Distance(Q, A + D * T)); }
    float OffWay(float X, float Y)
    {
        const FVector2D Q(X, Y); float B = 1e9f; for (int32 I = 0; I + 1 < UE_ARRAY_COUNT(Way); ++I) B = FMath::Min(B, FromSeg(Q, Way[I], Way[I + 1]));
        B = FMath::Min(B, FromSeg(Q, {157050, 2400}, {157100, 3500})); B = FMath::Min(B, FromSeg(Q, {158200, 5600}, {158250, 6300})); return FMath::Min(B, FromSeg(Q, {169000, 2400}, {169000, 1000}));
    }
    float Rim(const FIsle& I, float A, float Rough = 1.f)   // its edge's distance from the middle that way
    {
        const float C = FMath::Cos(A), S = FMath::Sin(A), R = FMath::Pow(FMath::Pow(FMath::Abs(C) / I.Rx, I.P) + FMath::Pow(FMath::Abs(S) / I.Ry, I.P), -1.f / I.P);
        const float Loose = FMath::SmoothStep(.18f, .5f, FMath::Abs(S)) * Rough;   // (east and west, where he jumps, it runs true)
        return R * (1.f + Loose * (.13f * (Noise(C * 2.3f + I.Seed, S * 2.3f + 5.f) - .6f) + .07f * (Noise(C * 8.f + I.Seed, S * 8.f) - .5f)));
    }
    float Rho(const FIsle& I, float X, float Y) { const float Dx = X - I.C.X, Dy = Y - I.C.Y, D = FMath::Sqrt(Dx * Dx + Dy * Dy); return D < 1.f ? 0.f : D / Rim(I, FMath::Atan2(Dy, Dx)); }
    float Top(const FIsle& I, float X, float Y)
    {
        if (I.Relief <= 0.f) return I.C.Z; const float K = FMath::SmoothStep(170.f, 620.f, OffWay(X, Y)) * (1.f - FMath::SmoothStep(.72f, 1.f, Rho(I, X, Y)));
        return I.C.Z + I.Relief * K * (1.5f * Fbm(X / 640.f + I.Seed, Y / 560.f) - .35f);
    }
    // the pieces adrift: where each lies, how far it goes either way, its time there and back
    struct FDrift { int32 W; FVector Home, Swing; float Period, Phase; };
    const FDrift Drifts[] = {
        {VCity, {158300, 2400, 932}, {0, 150, 0}, 8.f, 0.f}, {VShip, {158820, 2400, 934}, {200, 0, 0}, 9.f, 1.f}, {VFey, {159340, 2400, 936}, {0, -150, 0}, 8.f, .6f}, {VHell, {159665, 2400, 938}, {0, 120, 12}, 7.f, 2.f},
        {VCastle, {171500, 2000, 960}, {0, 150, 0}, 7.5f, .4f}, {VFrost, {172010, 2000, 966}, {200, 0, 0}, 9.f, 2.2f}, {VChult, {172530, 2000, 972}, {0, -140, 14}, 7.f, 0.f}};
    constexpr int32 DriftN = UE_ARRAY_COUNT(Drifts); constexpr float DriftHalf = 130.f;
    const FVector WindAt(162680.f, 2400.f, 940.f); constexpr float WindR = 200.f, WallZ = 1740.f, WallX0 = 163450.f, WallX1 = 164350.f, WallEnd = 166600.f, LeafX = 165900.f;
    constexpr float LeapForward = 750.f, LeapUp = 450.f;   // the city's crane's, off the wall's end
    const FVector LeapTo(168100.f, 2400.f, 950.f), RiftAt(187000.f, 2600.f, 900.f);
}
using namespace DesertE8;

namespace Desert
{
    FVector E8Drift(int32 K, float T) { const FDrift& D = Drifts[K]; const float A = UE_TWO_PI * T / D.Period + D.Phase; return D.Home + D.Swing * FMath::Sin(A) + FVector(0, 0, 3.f * FMath::Sin(T * .9f + K)); }
    float E8Ground(float X, float Y) { float Z = E7G; float Best = 1.02f; for (const FIsle& I : Isles) if (const float R = Rho(I, X, Y); R < Best) { Best = R; Z = Top(I, X, Y); } return Z; }
}

void ADesertSetting::BuildEast8()
{
    FRandomStream R(251226); const FVector Up = FVector::UpVector, Fwd = FVector::ForwardVector, Rt = FVector::RightVector;
    FMapSurf G[VCount], Rock, Street, Wood, Stone, Paint, Basalt, Ice, Lava, Bark, Roots, Ghost, Sea, Banner, Cloth, Ruin; ShipRope::FMesh Ropes;
    const FColor Plank(255, 255, 255, 232), Flag(255, 255, 255, 128), Ashlar(255, 255, 255, 0), Oak(150, 122, 96, 232), SparC(172, 146, 112, 232), Slates(255, 255, 255, 190);
    auto Block = [](FMapSurf& S, float X0, float Y0, float Z0, float X1, float Y1, float Z1, const FColor& C) { S.Box(FVector(X0 + X1, Y0 + Y1, Z0 + Z1) * .5f, FVector(X1 - X0, Y1 - Y0, Z1 - Z0) * .5f, 0.f, C); };
    auto Rope = [&](const FVector& A, const FVector& B, float Rr, float Sag = 0.f) { TArray<FVector> P; const int32 N = Sag > 0.f ? 10 : 2; for (int32 I = 0; I <= N; ++I) { const float T = float(I) / N; P.Add(FMath::Lerp(A, B, double(T)) - Up * (Sag * 4.f * T * (1.f - T))); } ShipRope::Tube(Ropes, P, Rr, 0.f, 6); };
    TMap<FString, UInstancedStaticMeshComponent*> Kinds;
    auto Ism = [&](const TCHAR* Dir, const TCHAR* Name, bool bCollide, float Cull) -> UInstancedStaticMeshComponent*
    {
        const FString Path = FString::Printf(TEXT("/Game/Art/%s/%s.%s"), Dir, Name, Name); if (auto** Known = Kinds.Find(Path)) return *Known;
        UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *Path); if (!SM) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), *Path); return Kinds.Add(Path, nullptr); }
        auto* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetStaticMesh(SM); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable); C->SetHiddenInGame(bCollide);
        C->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); if (Cull > 0.f) C->SetCullDistances(0, Cull); C->RegisterComponent(); return Kinds.Add(Path, C);
    };
    auto Put = [&](const TCHAR* Dir, const TCHAR* Name, const FVector& P, float Scale, const FRotator& Rot, float Cull = 0.f, bool bCollide = false) { if (auto* C = Ism(Dir, Name, bCollide, Cull)) C->AddInstance(FTransform(Rot, P, FVector(Scale)), false); };
    auto Tall = [&](const TCHAR* Dir, const TCHAR* Name, const FVector& P, float Height, float Yaw, float Cull = 0.f) { if (auto* C = Ism(Dir, Name, false, Cull)) C->AddInstance(FTransform(FRotator(0, Yaw, 0), P, FVector(Height / FMath::Max(1.f, float(C->GetStaticMesh()->GetBoundingBox().GetSize().Z)))), false); };
    auto Lamp = [&](const FVector& P, const FLinearColor& C, float Cd, float Reach) { auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetRelativeLocation(P); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(Cd); L->SetLightColor(C); L->SetAttenuationRadius(Reach); L->SetCastShadows(false); L->RegisterComponent(); };
    auto Spin = [&]() { return FRotator(0, R.FRandRange(0.f, 360.f), 0); };

    // ---- a world's ground: its colour data and its photo's size, as E7 has them; what hangs under it
    auto Skin = [](int32 W, float X, float Y) { switch (W) { case VFey: return FColor(0, uint8(110.f + 120.f * Noise(X / 500.f, Y / 500.f)), 0, 255); case VCity: return DayAsphalt; case VCastle: return FColor(255, 255, 255, 128); case VShip: return FColor(255, 255, 255, 232); case VHell: return FColor(uint8(55 + 120 * Noise(X / 400.f, Y / 330.f)), 125, 70, 255); default: return FColor::White; } };
    auto Uv = [](int32 W) { return W == VFey || W == VChult ? 420.f : W == VCity || W == VCastle || W == VShip || W == VTemple ? 200.f : W == VHell ? 400.f : 100.f; };
    auto Under = [](int32 W) { switch (W) { case VSand: return FColor(170, 120, 80, 255); case VFrost: return FColor(130, 168, 205, 255); case VHell: return FColor(58, 66, 74, 255); case VCity: case VCastle: case VTemple: return FColor(84, 118, 142, 255); default: return FColor(66, 84, 82, 255); } };
    // An island (or a piece adrift, about its own middle): its ground out to the rim, then rock drawing in and down to a ragged root.
    auto Isle = [&](FMapSurf& S, FMapSurf& Un, const FIsle& I, const FVector& O, float Cell, float Rough)
    {
        const int32 Nr = FMath::Max(3, FMath::CeilToInt(FMath::Max(I.Rx, I.Ry) / Cell)), Ns = FMath::Clamp(FMath::CeilToInt(UE_TWO_PI * FMath::Max(I.Rx, I.Ry) / Cell), 28, 120); const float Sc = Uv(I.W);
        auto At = [&](int32 J, float A) { const float D = Rim(I, A, Rough) * J / Nr, X = I.C.X + D * FMath::Cos(A), Y = I.C.Y + D * FMath::Sin(A); return FVector(X, Y, Top(I, X, Y)); };
        auto Nn = [&](const FVector& Q) { constexpr float E = 40.f; return FVector(Top(I, Q.X - E, Q.Y) - Top(I, Q.X + E, Q.Y), Top(I, Q.X, Q.Y - E) - Top(I, Q.X, Q.Y + E), 2.f * E).GetSafeNormal(); };
        const int32 Mid = S.Vert(FVector(I.C.X, I.C.Y, Top(I, I.C.X, I.C.Y)) - O, Up, FVector2D(I.C.X, I.C.Y) / Sc, Skin(I.W, I.C.X, I.C.Y)), Base = S.V.Num();
        for (int32 J = 1; J <= Nr; ++J) for (int32 K = 0; K < Ns; ++K) { const FVector Q = At(J, UE_TWO_PI * K / Ns); S.Vert(Q - O, Nn(Q), FVector2D(Q.X, Q.Y) / Sc, Skin(I.W, Q.X, Q.Y)); }
        for (int32 K = 0; K < Ns; ++K)
        {
            const int32 K1 = (K + 1) % Ns; S.TriFacing(Mid, Base + K, Base + K1, Up);
            for (int32 J = 0; J + 1 < Nr; ++J) { const int32 A = Base + J * Ns + K, B = Base + J * Ns + K1, C = B + Ns, D = A + Ns; S.TriFacing(A, B, C, Up); S.TriFacing(A, C, D, Up); }
        }
        const float Share[] = {1.f, .985f, .9f, .74f, .5f, .3f, .1f, 0.f}, Down[] = {0.f, .035f, .14f, .3f, .52f, .72f, .92f, 1.f}; const int32 Nu = UE_ARRAY_COUNT(Share), Ub = Un.V.Num(); const FColor Cu = Under(I.W);
        // (2026-12-30, the user: "the top of them has a gap") the rock begins at the very rim of the ground: it began 3 cm under it, and one saw through
        auto Ur = [&](int32 J, float A)
        {
            const float C = FMath::Cos(A), Sn = FMath::Sin(A), Rag = J > 0 && J + 1 < Nu ? .5f + .66f * Noise(C * 3.f + I.Seed + J * .5f, Sn * 3.f + J * .6f) + .34f * Noise(C * 9.f + I.Seed, Sn * 9.f + J * .9f) : 1.f, D = Rim(I, A, Rough) * Share[J] * (J > 1 ? Rag : 1.f);
            const float Lean = I.Depth * Down[J] * .34f; return FVector(I.C.X + D * C + Lean * FMath::Sin(I.Seed * 7.f), I.C.Y + D * Sn + Lean * FMath::Cos(I.Seed * 5.f), (J == 0 ? I.C.Z : I.C.Z - 3.f) - I.Depth * Down[J] * (J > 0 && J + 1 < Nu ? .7f + .6f * Noise(C * 3.f + I.Seed * 2.f, Sn * 3.f + J) : 1.f));
        };
        for (int32 J = 0; J < Nu; ++J) for (int32 K = 0; K <= Ns; ++K)
        {
            const float A = UE_TWO_PI * K / Ns, E = UE_TWO_PI / Ns; FVector N = FVector::CrossProduct(Ur(J, A + E) - Ur(J, A - E), Ur(FMath::Min(J + 1, Nu - 1), A) - Ur(FMath::Max(J - 1, 0), A)).GetSafeNormal(); const FVector Out(FMath::Cos(A), FMath::Sin(A), -.35f); if ((N | Out) < 0.f) N = -N; if (N.IsNearlyZero()) N = -Up;
            const FVector Q = Ur(J, A); Un.Vert(Q - O, N, FVector2D(A * I.Rx, Q.Z) / 400.f, Cu);
        }
        for (int32 J = 0; J + 1 < Nu; ++J) for (int32 K = 0; K < Ns; ++K) { const int32 A = Ub + J * (Ns + 1) + K, D = A + Ns + 1; const FVector N = Un.N[A] + Un.N[D]; Un.TriFacing(A, A + 1, D + 1, N); Un.TriFacing(A, D + 1, D, N); }
    };
    for (int32 K = 0; K < ICount; ++K)
    {
        const FIsle& I = Isles[K]; Isle(G[I.W], Rock, I, FVector::ZeroVector, 95.f, 1.f); ++E8Isles;
        TArray<FVector> Line; for (int32 J = 0; J < 72; ++J) { const float A = UE_TWO_PI * J / 72, D = Rim(I, A) + 2.f; Line.Add(FVector(I.C.X + D * FMath::Cos(A), I.C.Y + D * FMath::Sin(A), I.C.Z - 2.f)); } VeilLine(8, Line, K >= IRoad ? 260.f : -150.f, true);
    }

    // ---- the causeways: what is left of the ground between two worlds, the one's turning to the other's halfway
    auto Causeway = [&](TArrayView<const FVector> P, int32 Wa, int32 Wb, float Half)
    {
        TArray<FVector> L; const int32 N = P.Num();
        for (int32 I = 0; I + 1 < N; ++I) { const FVector &A = P[FMath::Max(I - 1, 0)], &B = P[I], &C = P[I + 1], &D = P[FMath::Min(I + 2, N - 1)]; const int32 M = FMath::CeilToInt(FVector::Dist(B, C) / 38.); for (int32 K = 0; K < M; ++K) { const double T = double(K) / M; L.Add((B * 2. + (C - A) * T + (A * 2. - B * 5. + C * 4. - D) * T * T + (B * 3. - A - C * 3. + D) * T * T * T) * .5); } }
        L.Add(P[N - 1]); constexpr int32 Nc = 6; const int32 Nl = L.Num();
        auto Dir = [&](int32 I) { return (L[FMath::Min(I + 1, Nl - 1)] - L[FMath::Max(I - 1, 0)]).GetSafeNormal2D(); };
        auto At = [&](int32 I, int32 J) { const FVector D = Dir(I), Sd(-D.Y, D.X, 0); const float U = 2.f * J / Nc - 1.f, H = Half * (.86f + .3f * Noise(I * .21f + Half, U > 0 ? 4.f : 9.f) + .1f * Noise(I * .9f, U > 0 ? 2.f : 7.f)); return L[I] + Sd * (U * H); };
        for (const int32 W : {Wa, Wb})
        {
            TArray<float> E; for (int32 I = 0; I < Nl; ++I) for (int32 J = 0; J <= Nc; ++J) { const FVector Q = At(I, J); const float T = (float(I) / (Nl - 1) - .5f) * Nl * 38.f + 170.f * (Noise(Q.X / 90.f, Q.Y / 90.f) - .5f); E.Add(W == Wa ? -T : T); }
            FMapSurf& S = G[W]; const float Sc = Uv(W); TArray<int32> Id; Id.Init(-1, E.Num());
            auto V = [&](int32 K) { if (Id[K] >= 0) return Id[K]; const FVector Q = At(K / (Nc + 1), K % (Nc + 1)); return Id[K] = S.Vert(Q + FVector(0, 0, FMath::Clamp(E[K] / 80.f, -1.f, 1.f) * 5.f - 5.f), Up, FVector2D(Q.X, Q.Y) / Sc, Skin(W, Q.X, Q.Y)); };
            for (int32 I = 0; I + 1 < Nl; ++I) for (int32 J = 0; J < Nc; ++J) { const int32 A = I * (Nc + 1) + J, B = A + 1, C = B + Nc + 1, D = A + Nc + 1; if (FMath::Max(FMath::Max(E[A], E[B]), FMath::Max(E[C], E[D])) <= 0.f) continue; S.TriFacing(V(A), V(B), V(C), Up); S.TriFacing(V(A), V(C), V(D), Up); }
        }
        for (const int32 J : {0, int32(Nc)})
        {
            TArray<FVector> Line; for (int32 I = 0; I < Nl; ++I) Line.Add(At(I, J) - Up * 2.f); VeilLine(8, Line, -120.f, false);
            for (int32 I = 0; I + 1 < Nl; ++I)
            {
                const FVector D = Dir(I), Out = FVector(-D.Y, D.X, 0) * (J ? 1.f : -1.f), &A = Line[I], &B = Line[I + 1]; auto Dp = [&](int32 K) { return 190.f + 420.f * Noise(K * .13f, Half) + 90.f * Noise(K * .6f, 3.f); }; auto In = [&](int32 K) { return 12.f + 34.f * Noise(K * .5f, J + 1.f); };
                const FVector A1 = A - Up * (70.f + 40.f * Noise(I * .4f, J + 5.f)) + Out * (In(I) - 20.f), B1 = B - Up * (70.f + 40.f * Noise((I + 1) * .4f, J + 5.f)) + Out * (In(I + 1) - 20.f), A2 = L[I] - Up * Dp(I), B2 = L[I + 1] - Up * Dp(I + 1); const FColor C = Under(I < Nl / 2 ? Wa : Wb);
                Rock.Face(A, B, B1, A1, Out, C, 300.f); Rock.Face(A1, B1, B2, A2, (Out - Up * .4f).GetSafeNormal(), C, 300.f);
            }
        }
        ++E8Causeways;
    };
    { const FVector P[] = {{153000, 1800, 899}, {153900, 1810, 900}, {154700, 1980, 905}, {155300, 2280, 918}, {156150, 2360, 929}}; Causeway(P, VSand, VChult, 88.f); }
    { const FVector P[] = {{157100, 3200, 929}, {157250, 4000, 936}, {157800, 4850, 950}, {158200, 5850, 959}}; Causeway(P, VChult, VFey, 80.f); }
    { const FVector P[] = {{170050, 2400, 949}, {170600, 2300, 952}, {170950, 2060, 955}, {171300, 2000, 957}}; Causeway(P, VFrost, VCity, 84.f); }
    { const FVector P[] = {{169000, 1350, 949}, {169100, 500, 946}, {169450, -400, 940}, {169600, -1300, 934}}; Causeway(P, VFrost, VShip, 80.f); }

    // ---- the pieces adrift: each a clod of its world on a box that carries him
    for (int32 K = 0; K < DriftN; ++K)
    {
        const FDrift& D = Drifts[K]; const FIsle I{D.W, FVector(D.Home.X, D.Home.Y, D.Home.Z), DriftHalf, DriftHalf, 7.f, 0.f, 330.f + 90.f * (K % 3), 20.f + K * 1.9f}; FMapSurf S, U; Isle(S, U, I, D.Home, 40.f, 0.f);
        auto* Box = NewObject<UBoxComponent>(this, *FString::Printf(TEXT("E8Drift%d"), K)); Box->SetupAttachment(RootComponent); Box->SetMobility(EComponentMobility::Movable); Box->InitBoxExtent(FVector(DriftHalf, DriftHalf, 30.f)); Box->SetCollisionProfileName(TEXT("BlockAll")); Box->SetCanEverAffectNavigation(false);
        Box->ComponentTags.Add(TEXT("Drift")); Box->SetRelativeLocation(E8Drift(K, 0.f) - Up * 30.f); Box->RegisterComponent(); E8Boxes.Add(Box);
        for (FVector& V : S.V) V.Z += 30.f; for (FVector& V : U.V) V.Z += 30.f;
        if (D.W == VCity) { S.Face({-6, -130, 30.7f}, {6, -130, 30.7f}, {6, 40, 30.7f}, {-6, 40, 30.7f}, Up, DayLine); U.Box({-122, 0, 34}, {9, 112, 4}, 0.f, FColor(150, 150, 146, 255)); }
        TArray<UProceduralMeshComponent*> M; M.Add(E8Skin(*FString::Printf(TEXT("E8DriftTop%d"), K), S, D.W, false)); M.Add(Emit(*FString::Printf(TEXT("E8DriftRock%d"), K), U, TEXT("M_DesertWeatheredRock"), false, true));
        // something of its world on each, off the middle: a hydrant's stump, a cask, caps, a fern, broken stone, ice
        FMapSurf X; const TCHAR* Mat = TEXT("M_DesertPaint");
        if (D.W == VCity) { const FVector2D Pf[] = {{0, 62}, {9, 60}, {13, 50}, {13, 14}, {19, 12}, {19, 0}}; X.LatheSmooth({-96, 92, 30}, Pf, 16, FColor(118, 40, 30, 255), 3); X.Box({-96, 92, 70}, {17, 6, 6}, 0.f, FColor(118, 40, 30, 255)); }
        else if (D.W == VShip) { Mat = TEXT("M_DesertCourt"); PlaceDockBarrel(this, Box, {-92, -92, 75}, Up, 40.f * K, 1.f, false); X.Box({0, 124, 52}, {120, 4, 5}, 0.f, Oak); for (const float Q : {-110.f, 0.f, 110.f}) X.Box({Q, 124, 40}, {5, 4, 12}, 0.f, Oak); }
        else if (D.W == VCastle) { Mat = TEXT("M_DesertCourt"); for (int32 J = 0; J < 5; ++J) X.Box({-108.f + 8.f * J, 98.f - 14.f * (J % 2), 42.f + 22.f * (J / 2)}, {24, 18, 13}, 23.f * J, Ashlar); }
        else if (D.W == VFrost || D.W == VHell) { Mat = D.W == VFrost ? TEXT("M_DesertFrost") : TEXT("/Game/Art/Phlegethos/M_PhlegBasalt.M_PhlegBasalt"); for (int32 J = 0; J < 5; ++J) { const float H = 24.f + 60.f * R.FRand(), W = D.W == VHell ? 20.f : H * .28f; const float Ws = D.W == VHell ? .95f : .66f; const FVector2D Pf[] = {{0, H}, {W * Ws, H * (D.W == VHell ? 1.f : .84f)}, {W, 0}}; X.Lathe({-112.f + (D.W == VHell ? 22.f : 41.f) * (J % 3), (K % 2 ? 1.f : -1.f) * (106.f - 16.f * (J / 2)), 28}, Pf, D.W == VHell ? 6 : 5 + J % 2, D.W == VHell ? FColor(154, 86, 20) : FColor(215, 230, 240, 255), D.W == VHell ? 1.f : .6f + .1f * J); } }
        if (X.V.Num()) M.Add(Emit(*FString::Printf(TEXT("E8DriftBit%d"), K), X, Mat, false, true));
        for (UProceduralMeshComponent* Q : M) if (Q) Q->AttachToComponent(Box, FAttachmentTransformRules::KeepRelativeTransform);
        if (D.W == VFey || D.W == VChult) for (int32 J = 0; J < 9; ++J)
        {
            const TCHAR* Names[] = {TEXT("SM_FeyCapBlue"), TEXT("SM_FeyCapViolet"), TEXT("SM_FeyFoxglove")}; const FString Path = D.W == VFey ? FString::Printf(TEXT("/Game/Art/Feywild/%s.%s"), Names[J % 3], Names[J % 3]) : FString::Printf(TEXT("/Game/Art/ChultNature/SM_ChultFern%d.SM_ChultFern%d"), J % 4, J % 4);
            UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *Path); if (!SM) { ++Missing; continue; } auto* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(SM); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(Box); const float Sd = J % 2 ? 1.f : -1.f;
            C->SetRelativeLocationAndRotation({R.FRandRange(-115.f, 95.f), Sd * R.FRandRange(98.f, 122.f), 27.f}, Spin()); C->SetRelativeScale3D(FVector(R.FRandRange(26.f, 62.f) / FMath::Max(1.f, float(SM->GetBoundingBox().GetSize().Z)))); C->RegisterComponent();
        }
    }

    // ---- Chult's island: its trees either side of the way, ferns under them
    auto Grow = [&](const FIsle& I, float X, float Y, float Sc) { const FRotator Ro = Spin(); const FVector P(X, Y, Top(I, X, Y) - 28.f); Put(TEXT("ChultNature"), TEXT("SM_ChultIslandTree"), P, Sc, Ro); Put(TEXT("ChultNature"), TEXT("SM_ChultIslandTrunkCollision"), P, Sc, Ro, 0.f, true); ++E8Trees; };
    auto Scatter = [&](const FIsle& I, int32 N, float Clear, float Most, TFunctionRef<void(float, float, int32)> Do) { for (int32 K = 0; K < N; ++K) { const float A = R.FRandRange(0.f, UE_TWO_PI), D = FMath::Sqrt(R.FRand()) * Most * Rim(I, A), X = I.C.X + D * FMath::Cos(A), Y = I.C.Y + D * FMath::Sin(A); if (OffWay(X, Y) > Clear) Do(X, Y, K); } };
    for (const FVector& Q : {FVector(156500, 3130, .85), FVector(157700, 3080, 1.), FVector(156350, 1650, .9), FVector(157350, 1560, 1.1), FVector(157850, 1700, .8), FVector(156850, 1750, .75)}) Grow(Isles[IJungle], Q.X, Q.Y, Q.Z);
    Scatter(Isles[IWild], 24, 0.f, .85f, [&](float X, float Y, int32) { Grow(Isles[IWild], X, Y, R.FRandRange(.9f, 1.7f)); });
    for (const int32 W : {int32(IJungle), int32(IWild)}) Scatter(Isles[W], W == IJungle ? 150 : 90, 150.f, .95f, [&](float X, float Y, int32 K)
    {
        const FVector P(X, Y, Top(Isles[W], X, Y) - 5.f); if (K % 3 == 0) Put(TEXT("Cutscenes/FallToChult"), K % 2 ? TEXT("SM_FallElephantEar") : TEXT("SM_FallShrub"), P, R.FRandRange(.7f, 1.2f), Spin(), 14000.f); else Put(TEXT("ChultNature"), *FString::Printf(TEXT("SM_ChultFern%d"), K % 4), P, R.FRandRange(1.f, 2.f), Spin(), 14000.f); ++E8Plants;
    });

    // ---- the temple's floor: its slabs, broken columns down both sides, steps to its brink where the wind stands
    {
        const FIsle& I = Isles[ITemple]; const float Z = I.C.Z;
        auto Column = [&](float X, float Y, float H, bool bWhole)
        {
            const FVector2D Pf[] = {{0.f, H}, {42.f, H}, {46.f, H * .5f}, {48.f, 46.f}, {60.f, 40.f}, {60.f, 0.f}}; Ruin.Lathe(FVector(X, Y, Z), Pf, 14, FColor::White); if (bWhole) { Block(Ruin, X - 66.f, Y - 66.f, Z + H, X + 66.f, Y + 66.f, Z + H + 34.f, FColor::White); } ++E8Props;
        };
        for (int32 K = 0; K < 6; ++K) for (const float Sd : {-1.f, 1.f}) { const float X = 160240.f + 390.f * K, H = R.FRandRange(150.f, 520.f); const bool bWhole = K % 3 == 1; Column(X, 2400.f + Sd * 640.f, bWhole ? 620.f : H, bWhole); }
        Block(Ruin, 160565.f, 1690.f, Z + 654.f, 160695.f, 3110.f, Z + 730.f, FColor::White);   // (one lintel still up, over the way)
        for (int32 K = 0; K < 16; ++K) { const float X = R.FRandRange(160150.f, 162200.f), Y = 2400.f + (R.FRand() < .5f ? -1.f : 1.f) * R.FRandRange(420.f, 1050.f), S = R.FRandRange(16.f, 44.f); Ruin.Box(FVector(X, Y, Z + S * .4f), FVector(S * 1.5f, S, S * .8f), R.FRandRange(0.f, 90.f), FColor::White); ++E8Props; }
        for (const float Sd : {-1.f, 1.f}) { Block(Ruin, 162330.f, 2400.f + Sd * 330.f - 60.f, Z, 162470.f, 2400.f + Sd * 330.f + 60.f, Z + 60.f, FColor::White); const FVector2D Bowl[] = {{0.f, 96.f}, {44.f, 104.f}, {52.f, 92.f}, {20.f, 64.f}, {20.f, 58.f}}; Ruin.LatheSmooth(FVector(162400.f, 2400.f + Sd * 330.f, Z), Bowl, 18, FColor::White, 3); }
        Scatter(I, 46, 330.f, .92f, [&](float X, float Y, int32 K) { Put(TEXT("ChultNature"), *FString::Printf(TEXT("SM_ChultFern%d"), K % 4), {X, Y, Z - 4.f}, R.FRandRange(.5f, 1.1f), Spin(), 9000.f); ++E8Plants; });
    }

    // ---- the castle's island: a broken square tower where the wind throws him, the wall-walk east from it over two breaks, its end over the Sea
    {
        const FIsle& I = Isles[ICastle]; const float Y0 = 1950.f, Y1 = 2850.f, Yw0 = 2300.f, Yw1 = 2500.f;
        Block(Stone, WallX0, Y0, 620.f, WallX1, Y1, WallZ - .5f, Ashlar); Stone.Face({WallX0, Y0, WallZ}, {WallX1, Y0, WallZ}, {WallX1, Y1, WallZ}, {WallX0, Y1, WallZ}, Up, Flag, 200.f); Block(Stone, WallX0 - 14.f, Y0 - 14.f, WallZ - 60.f, WallX1 + 14.f, Y1 + 14.f, WallZ - 34.f, Ashlar);
        for (float X = WallX0 + 30.f; X < WallX1 - 60.f; X += 150.f) for (const float Y : {Y0, Y1 - 34.f}) { const float H = 40.f + 60.f * R.FRand(); Block(Stone, X, Y, WallZ, X + 88.f, Y + 34.f, WallZ + H, Ashlar); }
        for (const float Y : {Y0 + 40.f, Y1 - 120.f}) Block(Stone, WallX1 - 34.f, Y, WallZ, WallX1, Y + 90.f, WallZ + 92.f, Ashlar);
        const FVector2D Runs[] = {{WallX1, 164860}, {164935, 165500}, {165580, WallEnd}};
        for (const FVector2D& Q : Runs)
        {
            const bool bEnd = Q.Y > 166000.; const float Xe = bEnd ? 166330.f : Q.Y; Block(Stone, Q.X, Yw0, 780.f, Xe, Yw1, WallZ - .5f, Ashlar); if (bEnd) Block(Stone, Xe, Yw0, WallZ - 130.f, Q.Y, Yw1, WallZ - .5f, Ashlar); Stone.Face({Q.X, Yw0, WallZ}, {Q.Y, Yw0, WallZ}, {Q.Y, Yw1, WallZ}, {Q.X, Yw1, WallZ}, Up, Flag, 200.f);
            for (float X = Q.X + 24.f; X < Q.Y - 90.f; X += 150.f) if (!bEnd || X < 166300.f) Block(Stone, X, Yw1 - 30.f, WallZ, X + 84.f, Yw1, WallZ + 88.f, Ashlar);
        }
        for (const float X : {164860.f, 165500.f}) { const float W = X < 165000.f ? 75.f : 80.f; Block(Stone, X, Yw0, 780.f, X + W, Yw1, 1390.f + R.FRandRange(0.f, 60.f), Ashlar); }   // (each break: the wall fallen to a stump)
        for (int32 K = 0; K < 26; ++K) { const float X = K < 9 ? 164900.f + R.FRandRange(-120.f, 160.f) : K < 18 ? 165540.f + R.FRandRange(-140.f, 160.f) : R.FRandRange(163700.f, 166200.f), Y = K < 18 ? 2300.f - R.FRandRange(30.f, 330.f) : 2560.f + R.FRandRange(0.f, 700.f), S = R.FRandRange(14.f, 40.f); if (Rho(I, X, Y) < .95f && FMath::Abs(X - 164650.f) > 130.f) { Stone.Box(FVector(X, Y, Top(I, X, Y) + S * .4f), FVector(S * 1.6f, S, S * .8f), R.FRandRange(0.f, 90.f), Ashlar); ++E8Props; } }
        // arrow slits, the tower's string course; the banner down its south face, the way back up from the ground
        for (const FVector2D& Q : {FVector2D(163900, 1300), FVector2D(163700, 1300), FVector2D(164100, 1300)}) for (const float Sd : {-1.f, 1.f}) Block(Paint, Q.X - 7.f, Sd < 0 ? Y0 - 1.f : Y1, Q.Y, Q.X + 7.f, Sd < 0 ? Y0 : Y1 + 1.f, Q.Y + 110.f, FColor(14, 13, 14, 255));
        for (float X = 165120.f; X < 166200.f; X += 240.f) if (FMath::Abs(X - 165540.f) > 90.f) Block(Paint, X - 6.f, Yw0 - 1.f, 1330.f, X + 6.f, Yw0, 1420.f, FColor(14, 13, 14, 255));
        const FVector Lip(164650.f, Yw0, WallZ); HangSword(Banner, Lip - Up * 12.f - Rt * 16.f, Fwd, -Rt, 150.f, 760.f, 5.44f, 1.15f); Block(Paint, 164565.f, Yw0 - 20.f, WallZ - 16.f, 164735.f, Yw0, WallZ - 8.f, FColor(92, 70, 48, 255));   // (not solid: it stopped his pull-up)
        FChuckClimbable C; C.Foot = DesertWorld(FVector(164650.f, Yw0 - 31.f, I.C.Z)); C.TopZ = DesertWorld({0, 0, WallZ}).Z; C.Out = -Rt; C.HalfWidth = 62.f; C.Lip = DesertWorld(Lip); AddChuckClimbable(C); ++E8Climbs;
        for (const FVector& Q : {FVector(164050, 1450, 820), FVector(165300, 1350, 980), FVector(165900, 1650, 700), FVector(165750, 3300, 1050), FVector(164750, 3450, 900), FVector(163950, 3350, 760), FVector(166050, 2900, 640)}) { static const TCHAR* N[] = {TEXT("SM_CabinFir0"), TEXT("SM_CabinHemlock1"), TEXT("SM_CabinPine0"), TEXT("SM_CabinFir1")}; Tall(TEXT("Cabin"), N[E8Trees % 4], {Q.X, Q.Y, Top(I, Q.X, Q.Y) - 8.f}, Q.Z, R.FRandRange(0.f, 360.f)); Block(Ghost, Q.X - 16.f, Q.Y - 16.f, I.C.Z - 20.f, Q.X + 16.f, Q.Y + 16.f, I.C.Z + 300.f, FColor::White); ++E8Trees; }
        Scatter(I, 70, 300.f, .95f, [&](float X, float Y, int32 K) { if (X < WallX1 + 60.f && Y > Y0 - 60.f && Y < Y1 + 60.f) return; Put(K % 3 ? TEXT("Feywild") : TEXT("Cabin"), K % 3 == 1 ? TEXT("SM_FeyGrass0") : K % 3 == 2 ? TEXT("SM_FeyMoss") : TEXT("SM_CabinSwordFern0"), {X, Y, Top(I, X, Y) - 3.f}, R.FRandRange(.9f, 1.7f), Spin(), 9000.f); ++E8Plants; });
    }

    // ---- the frozen island: ice heaved up through its snow
    Scatter(Isles[IIce], 40, 330.f, .93f, [&](float X, float Y, int32)
    {
        const float H = R.FRandRange(50.f, 230.f); for (int32 J = 0; J < 3; ++J) { const int32 B = Ice.V.Num(); const FVector C(X + R.FRandRange(-50.f, 50.f), Y + R.FRandRange(-50.f, 50.f), Top(Isles[IIce], X, Y)); const float Hj = H * R.FRandRange(.45f, 1.f), Wj = R.FRandRange(.5f, 1.f); const FVector2D Pf[] = {{0.f, Hj}, {Hj * .26f * Wj, Hj * .88f}, {Hj * .4f * Wj, 0.f}, {Hj * .46f * Wj, -50.f}}; Ice.Lathe(C, Pf, 5 + J, FColor(215, 230, 240, 255), R.FRandRange(.4f, .8f)); const FQuat Q(FRotator(R.FRandRange(-22.f, 22.f), R.FRandRange(0.f, 180.f), R.FRandRange(-18.f, 18.f))); for (int32 V = B; V < Ice.V.Num(); ++V) { Ice.V[V] = C + Q.RotateVector(Ice.V[V] - C); Ice.N[V] = Q.RotateVector(Ice.N[V]); } } ++E8Props;
    });

    // ---- the last shore: a piece of the desert, its ruin's columns either side of the way, looking out to the light
    {
        const FIsle& I = Isles[IShore];
        for (int32 K = 0; K < 8; ++K) for (const float Sd : {-1.f, 1.f}) { const float X = 173500.f + 370.f * K, Y = 2000.f + Sd * (560.f + 60.f * (K % 2)), H = (K * 7 + (Sd > 0) * 3) % 5 < 2 ? 560.f : R.FRandRange(90.f, 380.f); const FVector2D Pf[] = {{0.f, H}, {39.f, H}, {43.f, H * .5f}, {45.f, 50.f}, {56.f, 40.f}, {58.f, 0.f}}; const FVector P(X, Y, Top(I, X, Y) - 24.f); Rock.Lathe(P, Pf, 18, FColor(240, 214, 176, 255)); Block(Ghost, X - 38.f, Y - 38.f, P.Z, X + 38.f, Y + 38.f, P.Z + H, FColor::White); ++E8Props; }
        for (int32 K = 0; K < 34; ++K) { const float X = 173400.f + 170.f * (K % 17), Y = 2000.f + (K < 17 ? -1.f : 1.f) * R.FRandRange(60.f, 200.f), S = R.FRandRange(44.f, 74.f); if (R.FRand() < .35f) continue; Rock.Box(FVector(X, Y, I.C.Z - 6.f), FVector(S, S * .8f, 7.2f), R.FRandRange(-9.f, 9.f), FColor(226, 200, 164, 255)); }   // (what is left of a paved way, flush with the sand)
        Scatter(I, 26, 420.f, .9f, [&](float X, float Y, int32) { const float S = R.FRandRange(20.f, 70.f); Rock.Box(FVector(X, Y, Top(I, X, Y) + S * .2f), FVector(S * 1.4f, S, S * .7f), R.FRandRange(0.f, 90.f), FColor(220, 184, 146, 255)); ++E8Props; });
    }

    // ---- off the line: the Feywild's grove
    {
        const FIsle& I = Isles[IFey]; for (const FVector& Q : {FVector(157750, 7200, .42), FVector(158800, 7300, .5), FVector(158950, 6300, .38)}) { const FRotator Ro = Spin(); const FVector P(Q.X, Q.Y, Top(I, Q.X, Q.Y) - 20.f); Put(TEXT("Feywild"), TEXT("SM_FeyOakDense0"), P, Q.Z, Ro); Put(TEXT("Feywild"), TEXT("SM_FeyOakDense0Collision"), P, Q.Z, Ro, 0.f, true); ++E8Trees; }
        Scatter(I, 110, 170.f, .95f, [&](float X, float Y, int32 K)
        {
            static const TCHAR* N[] = {TEXT("SM_FeyCapAmber"), TEXT("SM_FeyCapBlue"), TEXT("SM_FeyCapViolet"), TEXT("SM_FeyFoxglove"), TEXT("SM_FeyBroadLeaf"), TEXT("SM_FeyGrass0"), TEXT("SM_FeyGrass1")}; const int32 T = K % 7; float H = T < 3 ? R.FRandRange(40.f, 200.f) : R.FRandRange(30.f, 80.f); if (T < 3 && OffWay(X, Y) < 340.f) H = FMath::Min(H, 66.f); const FVector P(X, Y, Top(I, X, Y) - 5.f);
            Tall(TEXT("Feywild"), N[T], P, H, R.FRandRange(0.f, 360.f), 14000.f); if (T < 3 && H > 150.f) Lamp(P + Up * H * .7f, T == 0 ? FLinearColor(1.f, .62f, .25f) : T == 1 ? FLinearColor(.3f, .7f, 1.f) : FLinearColor(.7f, .35f, 1.f), 6.f, 380.f); ++E8Plants;
        });
    }
    // ---- a length of ship's deck: rails, a stump of mast with its shrouds, her cargo
    {
        const FIsle& I = Isles[IDeck]; const float Z = I.C.Z, X0 = I.C.X - 1190.f, X1 = I.C.X + 1190.f;
        for (const float Y : {I.C.Y - 590.f, I.C.Y + 590.f}) for (float X = X0; X < X1; X += 120.f) { if (Y > I.C.Y && FMath::Abs(X + 60.f - 169600.f) < 190.f) continue; Block(Wood, X - 5.f, Y - 5.f, Z - 6.f, X + 5.f, Y + 5.f, Z + 74.f, Oak); Block(Wood, X, Y - 8.f, Z + 70.f, X + 120.f, Y + 8.f, Z + 82.f, Oak); }
        const FVector Mast(169100.f, I.C.Y, Z); const FVector2D Pf[] = {{0.f, 1180.f}, {20.f, 1150.f}, {30.f, 600.f}, {36.f, 0.f}}; Wood.LatheSmooth(Mast, Pf, 18, SparC, 4); Block(Ghost, Mast.X - 28.f, Mast.Y - 28.f, Z, Mast.X + 28.f, Mast.Y + 28.f, Z + 1100.f, FColor::White);
        const FVector Ya = Mast + FVector(40, -480, 900), Yb = Mast + FVector(-30, 470, 830); { const FVector Pt[] = {Ya, FMath::Lerp(Ya, Yb, .5), Yb}; Wood.Pipe(Pt, 11.f, 9.f, 10, 5, SparC, 2.f); }
        for (const float Sd : {-1.f, 1.f}) for (int32 K = 0; K < 4; ++K) Rope(Mast + FVector(-90.f + 60.f * K, Sd * 585.f, 80.f), Mast + FVector(0, Sd * 20.f, 1080.f), 2.f);
        const int32 Nu = 24, Nv = 16, Base = Cloth.V.Num(); auto Sail = [&](float U, float V) { return FMath::Lerp(Ya, Yb, double(.08f + .84f * U)) + FVector(20.f + 50.f * FMath::Sin(V * 2.4f) * FMath::Sin(U * PI) + 10.f * FMath::Sin(U * 15.f + V * 2.f), 0, -10.f - V * (300.f + 170.f * Noise(U * 5.f, 8.f))); };
        for (int32 F = 0; F < 2; ++F) for (int32 J = 0; J <= Nv; ++J) for (int32 K = 0; K <= Nu; ++K) { const float U = float(K) / Nu, V = float(J) / Nv; const FVector N = FVector::CrossProduct(Sail(U + .01f, V) - Sail(U - .01f, V), Sail(U, V + .01f) - Sail(U, V - .01f)).GetSafeNormal() * (F ? -1.f : 1.f); Cloth.Vert(Sail(U, V) + N * .4f, N, FVector2D(U * 900.f, V * 400.f) / 150.f, FColor::White); }
        for (int32 F = 0; F < 2; ++F) for (int32 J = 0; J < Nv; ++J) for (int32 K = 0; K < Nu; ++K) { if ((J + .5f) / Nv > .75f + .4f * (Noise(K * .6f, 6.f) - .4f)) continue; const int32 A = Base + F * (Nu + 1) * (Nv + 1) + J * (Nu + 1) + K; const FVector N = Cloth.N[A]; Cloth.TriFacing(A, A + 1, A + Nu + 2, N); Cloth.TriFacing(A, A + Nu + 2, A + Nu + 1, N); }
        for (int32 K = 0; K < 11; ++K) { const float X = 169900.f + 85.f * (K % 6) + R.FRandRange(-12.f, 12.f), Y = I.C.Y - 420.f + 96.f * (K / 6), S = R.FRandRange(26.f, 40.f); if (K % 2) Wood.Box(FVector(X, Y, Z + S), FVector(S), R.FRandRange(0.f, 40.f), Oak); else PlaceDockBarrel(this, RootComponent, FVector(X, Y, Z + S * 1.2f), Up, X * 3.f, S / 37.5f); ++E8Props; }
    }
    // ---- three he can only look at: a city's road under its lamps; Chult's crag (above); Hell's, its lava running off into the Sea
    {
        const FIsle& I = Isles[IRoad]; const float Z = I.C.Z; for (float X = I.C.X - 2000.f; X < I.C.X + 2000.f; X += 420.f) Street.Face({X, I.C.Y - 7.f, Z + .8f}, {X + 190.f, I.C.Y - 7.f, Z + .8f}, {X + 190.f, I.C.Y + 7.f, Z + .8f}, {X, I.C.Y + 7.f, Z + .8f}, Up, DayLine);
        for (const float Sd : {-1.f, 1.f}) Block(Street, I.C.X - 2080.f, I.C.Y + Sd * 600.f - 90.f, Z - 20.f, I.C.X + 2080.f, I.C.Y + Sd * 600.f + 90.f, Z + 14.f, DaySlab);
        for (int32 K = 0; K < 6; ++K) { const float X = I.C.X - 1750.f + 700.f * K, Sd = K % 2 ? 1.f : -1.f, Y = I.C.Y + Sd * 620.f; DCan(Street, FVector(X, Y, Z), 13.f, 40.f, 10, DayIron); DCan(Street, FVector(X, Y, Z), 6.f, 560.f, 10, DayIron); DBar(Street, FVector(X, Y, Z + 556.f), FVector(X, Y - Sd * 130.f, Z + 556.f), 7.f, DayIron); Block(Street, X - 14.f, Y - Sd * 128.f - 38.f, Z + 538.f, X + 14.f, Y - Sd * 128.f + 38.f, Z + 551.f, DayLantern); Lamp({X, Y - Sd * 128.f, Z + 500.f}, FLinearColor(1.f, .74f, .42f), 60.f, 900.f); ++E8Props; }
        Block(Street, I.C.X - 300.f, I.C.Y + 560.f, Z - 400.f, I.C.X + 900.f, I.C.Y + 1300.f, Z + 1500.f, DK(DBrick, .60f, .38f, .32f)); for (int32 K = 0; K < 2; ++K) { const float Y = K ? I.C.Y + 1301.f : I.C.Y + 559.f; const FVector Out = Rt * (K ? 1.f : -1.f); const FColor F = DK(DWindow, .5f, .48f, .42f); const int32 V = Street.Vert({I.C.X - 240.f, Y, Z + 190.f}, Out, {0, 0}, F); Street.Vert({I.C.X + 840.f, Y, Z + 190.f}, Out, {5, 0}, F); Street.Vert({I.C.X + 840.f, Y, Z + 1410.f}, Out, {5, 4}, F); Street.Vert({I.C.X - 240.f, Y, Z + 1410.f}, Out, {0, 4}, F); Street.TriFacing(V, V + 1, V + 2, Out); Street.TriFacing(V, V + 2, V + 3, Out); }
        const FIsle& H = Isles[IHell]; Scatter(H, 90, 0.f, .97f, [&](float X, float Y, int32) { const float T = R.FRandRange(60.f, 520.f) * (1.f - .6f * Rho(H, X, Y)), Rd = R.FRandRange(50.f, 105.f); const FVector2D Pf[] = {{0, 0}, {Rd - 8.f, 0}, {Rd, -8.f}, {Rd, -T - 500.f}}; Basalt.Lathe(FVector(X, Y, H.C.Z + T), Pf, 6, R.FRand() < .5f ? FColor(154, 86, 20) : FColor(38, 135, 95)); });
        const float Fy = H.C.Y + H.Ry + 70.f; for (int32 K = 0; K < 12; ++K) { const float Za = H.C.Z + 24.f - 400.f * K, Wa = 210.f - 9.f * K, Wb = Wa - 9.f, Oa = 40.f * FMath::Sqrt(float(K)), Ob = 40.f * FMath::Sqrt(K + 1.f); const int32 V = Lava.Vert({H.C.X - Wa, Fy + Oa, Za}, Rt, {0, K * 1.}, FColor(0, 65, 0)); Lava.Vert({H.C.X + Wa, Fy + Oa, Za}, Rt, {1, K * 1.}, FColor(0, 65, 0)); Lava.Vert({H.C.X + Wb, Fy + Ob, Za - 400.f}, Rt, {1, K + 1.}, FColor(0, 65, 0)); Lava.Vert({H.C.X - Wb, Fy + Ob, Za - 400.f}, Rt, {0, K + 1.}, FColor(0, 65, 0)); Lava.TriFacing(V, V + 1, V + 2, Rt); Lava.TriFacing(V, V + 2, V + 3, Rt); }
        { const int32 V = Lava.Vert({H.C.X - 210.f, H.C.Y, H.C.Z + 24.f}, Up, {0, 0}, FColor(0, 65, 0)); Lava.Vert({H.C.X + 210.f, H.C.Y, H.C.Z + 24.f}, Up, {1, 0}, FColor(0, 65, 0)); Lava.Vert({H.C.X + 210.f, Fy, H.C.Z + 24.f}, Up, {1, 3}, FColor(0, 65, 0)); Lava.Vert({H.C.X - 210.f, Fy, H.C.Z + 24.f}, Up, {0, 3}, FColor(0, 65, 0)); Lava.TriFacing(V, V + 1, V + 2, Up); Lava.TriFacing(V, V + 2, V + 3, Up); } Lamp({H.C.X, Fy + 200.f, H.C.Z - 100.f}, FLinearColor(1.f, .32f, .08f), 400.f, 3000.f);
    }

    // ---- crumbs of every world hanging in the Sea about the way, in three drifts that rise and sink a little
    for (int32 Cl = 0; Cl < 3; ++Cl)
    {
        FMapSurf S, T; const int32 Wc = Cl == 0 ? VChult : Cl == 1 ? VSand : VFrost;
        for (int32 K = 0; K < 26; ++K)
        {
            const float X = R.FRandRange(154500.f, 180000.f), Sd = R.FRand() < .5f ? -1.f : 1.f, Y = 2200.f + Sd * R.FRandRange(1000.f, 6500.f), Z = R.FRandRange(-1500.f, 1900.f); bool bIn = false; for (const FIsle& I : Isles) bIn |= Rho(I, X, Y) < 1.3f; if (bIn) continue;
            const float Rr = R.FRand() < .25f ? R.FRandRange(150.f, 330.f) : R.FRandRange(30.f, 130.f); const FIsle I{Wc, FVector(X, Y, Z), Rr, Rr * R.FRandRange(.45f, 1.f), 2.2f, 0.f, Rr * R.FRandRange(.5f, 1.5f), 40.f + K + 50.f * Cl}; const int32 B0 = S.V.Num(), B1 = T.V.Num(); Isle(T, S, I, FVector::ZeroVector, Rr * .5f, 4.f); ++E8Crumbs;
            const FQuat Q(FRotator(R.FRandRange(-16.f, 16.f), R.FRandRange(0.f, 360.f), R.FRandRange(-16.f, 16.f))); auto Tip = [&](FMapSurf& M, int32 From) { for (int32 V = From; V < M.V.Num(); ++V) { M.V[V] = I.C + Q.RotateVector(M.V[V] - I.C); M.N[V] = Q.RotateVector(M.N[V]); } }; Tip(S, B0); Tip(T, B1);
        }
        if (auto* M = Emit(*FString::Printf(TEXT("E8Crumbs%d"), Cl), S, TEXT("M_DesertWeatheredRock"), false, true)) { E8Clouds.Add(M); if (auto* Tp = E8Skin(*FString::Printf(TEXT("E8CrumbTops%d"), Cl), T, Wc, false)) Tp->AttachToComponent(M, FAttachmentTransformRules::KeepRelativeTransform); }
    }

    // ---- the wind out of the Sea: ribbons wound round its axis (the tower's own), turning; its sound
    {
        FMapSurf S[2]; for (int32 L = 0; L < 2; ++L) for (int32 B = 0; B < (L ? 6 : 10); ++B)
        {
            const float Rr = L ? R.FRandRange(180.f, 235.f) : R.FRandRange(80.f, 190.f), Pitch = L ? 2100.f : R.FRandRange(900.f, 1400.f), W = L ? R.FRandRange(150.f, 300.f) : R.FRandRange(60.f, 170.f), Ph = UE_TWO_PI * B / (L ? 6 : 10), Z0 = -1500.f + R.FRandRange(0.f, 300.f), Z1 = 1500.f - R.FRandRange(0.f, 300.f); int32 P0 = -1, P1 = -1; float Arc = 0.f; FVector Pv(0.f);
            for (float Z = Z0; Z <= Z1; Z += 30.f)
            {
                const float A = Ph + UE_TWO_PI * Z / Pitch; const FVector N(FMath::Cos(A), FMath::Sin(A), 0), P = N * Rr * (1.f + .12f * FMath::Sin(Z * .0021f + B)) + Up * Z; if (P0 >= 0) Arc += float(FVector::Dist(P, Pv)); Pv = P;
                const float Fd = FMath::SmoothStep(Z0, Z0 + 700.f, Z) * (1.f - FMath::SmoothStep(Z1 - 500.f, Z1, Z)) * (.6f + .4f * FMath::Sin(Z * .0013f + B * 2.1f)); const FColor C(170, 214, 255, uint8(255.f * FMath::Clamp((L ? .5f : .85f) * Fd, 0.f, 1.f)));
                const int32 V0 = S[L].Vert(P - Up * W * .5f, N, {Arc / 600.f, 0.}, C), V1 = S[L].Vert(P + Up * W * .5f, N, {Arc / 600.f, 1.}, C); if (P0 >= 0) S[L].Quad(P0, P1, V1, V0); P0 = V0; P1 = V1;
            }
        }
        for (int32 L = 0; L < 2; ++L) if (auto* M = Emit(L ? TEXT("E8WindSlow") : TEXT("E8Wind"), S[L], TEXT("/Game/Art/Feywild/Tower/M_FeyVortex.M_FeyVortex"), false, false)) { M->SetRelativeLocation(WindAt); auto* Mid = UMaterialInstanceDynamic::Create(M->GetMaterial(0), this); Mid->SetScalarParameterValue(TEXT("Strength"), 1.5f); Mid->SetScalarParameterValue(TEXT("Flow"), 1.f); M->SetMaterial(0, Mid); E8Wind.Add(M); }
        if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FallWind_00.SFX_FallWind_00")))
        {
            auto* F = NewObject<USoundAttenuation>(this); F->Attenuation.bAttenuate = true; F->Attenuation.AttenuationShape = EAttenuationShape::Sphere; F->Attenuation.AttenuationShapeExtents = FVector(500.f, 0, 0); F->Attenuation.FalloffDistance = 2200.f;
            E8WindSound = NewObject<UAudioComponent>(this); E8WindSound->SetupAttachment(RootComponent); E8WindSound->SetRelativeLocation(WindAt + Up * 400.f); E8WindSound->SetSound(Sound); E8WindSound->AttenuationSettings = F; E8WindSound->SetVolumeMultiplier(.35f); E8WindSound->bAutoActivate = false; E8WindSound->RegisterComponent(); Loops.Add(E8WindSound);
        }
        else ++Missing;
    }

    // ---- the trio's light, over the Sea to the east: a tall seam open on the Astral, light streaming off its edges
    {
        FMapSurf Card; const float Hw = 2700.f, Hgt = 5000.f; const int32 V = Card.Vert({0, -Hw, 0}, -Fwd, {0, 1}, FColor::White); Card.Vert({0, Hw, 0}, -Fwd, {1, 1}, FColor::White); Card.Vert({0, Hw, Hgt}, -Fwd, {1, 0}, FColor::White); Card.Vert({0, -Hw, Hgt}, -Fwd, {0, 0}, FColor::White); Card.TriFacing(V, V + 1, V + 2, -Fwd); Card.TriFacing(V, V + 2, V + 3, -Fwd);
        if (auto* M = Emit(TEXT("E8Rift"), Card, TEXT("M_DesertRift"), false, false)) { M->SetRelativeLocation(RiftAt); E8Rift = M; }
        Lamp(RiftAt + FVector(-300.f, 0, 1900.f), FLinearColor(1.f, .84f, .62f), 9000.f, 16000.f);
    }
    { const float Zs = -3180.f; const int32 V = Sea.Vert({152000, -130000, Zs}, Up, {0, 0}, FColor::White); Sea.Vert({420000, -130000, Zs}, Up, {1, 0}, FColor::White); Sea.Vert({420000, 134000, Zs}, Up, {1, 1}, FColor::White); Sea.Vert({152000, 134000, Zs}, Up, {0, 1}, FColor::White); Sea.TriFacing(V, V + 1, V + 2, Up); Sea.TriFacing(V, V + 2, V + 3, Up); }

    for (int32 W = 0; W < VCount; ++W) if (G[W].V.Num()) E8Skin(*FString::Printf(TEXT("E8Ground%d"), W), G[W], W, true);
    auto Dry = [this](UProceduralMeshComponent* M) { if (M) { auto* Mid = UMaterialInstanceDynamic::Create(M->GetMaterial(0), this); for (const TCHAR* N : {TEXT("RainK"), TEXT("Puddles")}) Mid->SetScalarParameterValue(N, 0.f); Mid->SetScalarParameterValue(TEXT("Wet"), .06f); M->SetMaterial(0, Mid); if (M->GetNumSections() > 1) M->SetMaterial(1, Mid); } };
    Emit(TEXT("E8Rock"), Rock, TEXT("M_DesertWeatheredRock"), true, true); Dry(Emit(TEXT("E8Street"), Street, TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"), false, true)); Emit(TEXT("E8Wood"), Wood, TEXT("M_DesertCourt"), true, true); Emit(TEXT("E8Stone"), Stone, TEXT("M_DesertCourt"), true, true);
    Emit(TEXT("E8Ruin"), Ruin, TEXT("/Game/Art/ChultTemple/M_TempleDungeonStone.M_TempleDungeonStone"), true, true); Emit(TEXT("E8Paint"), Paint, TEXT("M_DesertPaint"), false, false); Emit(TEXT("E8Basalt"), Basalt, TEXT("/Game/Art/Phlegethos/M_PhlegBasalt.M_PhlegBasalt"), false, true); Emit(TEXT("E8Lava"), Lava, TEXT("/Game/Art/Phlegethos/M_PhlegLava.M_PhlegLava"), false, false);
    Emit(TEXT("E8Ice"), Ice, TEXT("M_DesertFrost"), true, true); Emit(TEXT("E8Sail"), Cloth, TEXT("M_DesertSail"), false, true); Emit(TEXT("E8Banner"), Banner, TEXT("M_DesertBanner"), false, true); Emit(TEXT("E8Astral"), Sea, TEXT("M_DesertAstral"), false, false);
    { FMapSurf Rp; Rp.V = Ropes.V; Rp.N = Ropes.N; Rp.T = Ropes.T; Rp.UV = Ropes.UV; Rp.Tan = Ropes.Tan; Rp.C.Init(FColor::White, Ropes.V.Num()); Emit(TEXT("E8Rigging"), Rp, TEXT("/Game/Art/Materials/M_Rope.M_Rope"), false, true); }
    if (auto* M = Emit(TEXT("E8Ghost"), Ghost, TEXT("M_DesertCourt"), true, false)) M->SetVisibility(false);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E8_BUILT isles=%d causeways=%d drifts=%d climbs=%d trees=%d plants=%d props=%d crumbs=%d"), E8Isles, E8Causeways, E8Boxes.Num(), E8Climbs, E8Trees, E8Plants, E8Props, E8Crumbs);
}

// a world's ground in its own material
UProceduralMeshComponent* ADesertSetting::E8Skin(const TCHAR* Name, FMapSurf& S, int32 W, bool bSolid)
{
    static const TCHAR* Mats[VCount] = {TEXT("M_DesertSnow"), TEXT("/Game/Art/Feywild/M_FeyGround.M_FeyGround"), TEXT("M_DesertWindSand"), TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"), TEXT("/Game/Art/Phlegethos/M_PhlegBasalt.M_PhlegBasalt"), TEXT("M_DesertCourt"), TEXT("M_DesertCourt"),
        TEXT("/Game/Art/Cutscenes/FallToChult/M_FallGround.M_FallGround"), TEXT("/Game/Art/ChultTemple/M_TempleDungeonStone.M_TempleDungeonStone")};
    UProceduralMeshComponent* M = Emit(Name, S, Mats[W], bSolid, true); if (!M) return M;
    if (W == VFrost || W == VSand) M->ComponentTags.Add(TEXT("Sand")); if (W == VFrost) M->ComponentTags.Add(TEXT("Snow"));
    if (W == VCity) { auto* Mid = UMaterialInstanceDynamic::Create(M->GetMaterial(0), this); for (const TCHAR* N : {TEXT("RainK"), TEXT("Puddles")}) Mid->SetScalarParameterValue(N, 0.f); Mid->SetScalarParameterValue(TEXT("Wet"), .06f); Mid->SetScalarParameterValue(TEXT("Dim"), 1.9f); M->SetMaterial(0, Mid); if (M->GetNumSections() > 1) M->SetMaterial(1, Mid); }
    return M;
}

// what the two islands off the line are worth: a sack in each
void ADesertSetting::WakeEast8()
{
    for (const FVector& Q : {FVector(158500.f, 7150.f, 81), FVector(170350.f, -1500.f, 82)}) if (ADesertSack* S = ADesertSack::Spawn(GetWorld(), DesertWorld(FVector(Q.X, Q.Y, E8Ground(Q.X, Q.Y) - 3.f)), Q.Z * 40.f, int32(Q.Z), 1)) Life.Add(S);
}

void ADesertSetting::EndPlay(const EEndPlayReason::Type Why) { if (bE8Column) SetChuckWindColumn(nullptr); bE8Column = false; Super::EndPlay(Why); }

void ADesertSetting::TickEast8(float Dt)
{
    if (!E8Boxes.Num()) return; auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); if (!Chuck) return;
    E8Clock += Dt; const FVector L = DesertLocal(Chuck->GetActorLocation()); const bool bNear = L.X > 151000.f && L.X < 200000.f && FMath::Abs(L.Y) < 40000.f;
    // the pieces go on their ways (their speed told to them, so a jump off one keeps it)
    if (Dt > 0.f) for (int32 K = 0; K < E8Boxes.Num(); ++K) if (UBoxComponent* B = E8Boxes[K]) { const FVector Was = B->GetRelativeLocation(), To = E8Drift(K, E8Clock) - FVector(0, 0, 30.f); B->SetRelativeLocation(To); B->ComponentVelocity = (To - Was) / Dt; }
    // the wind: one column in the world at a time, so his only while he is out here
    if (bNear != bE8Column)
    {
        bE8Column = bNear; if (!bNear) SetChuckWindColumn(nullptr);
        else { FChuckWindColumn C; C.Base = DesertWorld(WindAt); C.Radius = WindR; C.BottomZ = C.Base.Z + 32.5f + 40.f; C.TopZ = DesertWorld({0, 0, WallZ + 32.5f + 150.f}).Z; SetChuckWindColumn(&C); }
    }
    if (!bNear) return;
    for (int32 K = 0; K < E8Wind.Num(); ++K) E8Wind[K]->SetRelativeRotation(FRotator(0, E8Clock * (K ? 22.f : 55.f), 0));
    for (int32 K = 0; K < E8Clouds.Num(); ++K) E8Clouds[K]->SetRelativeLocation(FVector(30.f * FMath::Sin(E8Clock * .11f + K), 40.f * FMath::Sin(E8Clock * .13f + K * 2.f), 46.f * FMath::Sin(E8Clock * .21f + K * 2.1f)));
    if (E8WindSound) { E8WindLevel = FMath::FInterpTo(E8WindLevel, Chuck->IsInVortex() ? 1.f : 0.f, Dt, 2.f); E8WindSound->SetVolumeMultiplier(.35f + .45f * E8WindLevel); if (!E8WindSound->IsPlaying()) E8WindSound->Play(); }

    // ---- the leaf at the wall's end, and the leap on it (the city's crane's: CityDay.cpp TickCraneLeap)
    const bool bThere = E8Leaf.IsValid() && E8Leaf->IsGoldenAvailable();
    if (!bThere && !Chuck->IsStaminaLocked()) { if ((E8LeafWait += Dt) > 2.f) { E8LeafWait = 0.f; E8Leaf = ACigarettePickup::SpawnGolden(GetWorld(), DesertWorld({LeafX, 2385.f, WallZ + 2.f})); ++E8Leaves; } } else E8LeafWait = 0.f;
    auto* M = Chuck->GetCharacterMovement(); const float Feet = float(L.Z) - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(); const bool bGround = M->IsMovingOnGround(), bFree = !bGround && FCString::Strcmp(Chuck->GetGaitName(), TEXT("Air")) == 0;
    if (bE8OnWall && bFree && !bE8Leaping && L.X > WallEnd - 250.f && L.X < WallEnd + 200.f && Feet > WallZ - 80.f)
    {
        const FVector H(M->Velocity.X, M->Velocity.Y, 0.f); const bool bGo = Chuck->IsStaminaLocked() && M->Velocity.Z > -150.f && H.Size() > 120.f && H.GetSafeNormal().X > .6f;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E8_TAKEOFF go=%d locked=%d at=%s v=%s"), bGo, Chuck->IsStaminaLocked(), *L.ToCompactString(), *M->Velocity.ToCompactString());
        if (bGo) { M->Velocity = H.GetSafeNormal() * LeapForward + FVector(0, 0, LeapUp); bE8Leaping = true; ++E8Leaps; } bE8OnWall = false;
    }
    if (bGround || Chuck->IsOnLadder() || Chuck->IsHanging()) bE8OnWall = bGround && L.X > WallEnd - 600.f && L.X < WallEnd + 20.f && FMath::Abs(Feet - WallZ) < 40.f;
    if (!bE8Leaping) return;
    if (bGround || Chuck->IsOnLadder() || Chuck->IsHanging() || Chuck->IsAstral() || L.Z < 0.f)
    {
        bE8Leaping = false; const bool bOn = bGround && L.X > 167600.f && L.X < 170400.f; if (bOn) { ++E8Landings; M->Velocity = FVector(M->Velocity.X, M->Velocity.Y, 0.f).GetClampedToMaxSize(60.f); }
        UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E8_LEAP_END ice=%d at=%s"), bOn, *L.ToCompactString()); return;
    }
    const float Gr = -float(M->GetGravityZ()), Vz = float(M->Velocity.Z), Disc = Vz * Vz + 2.f * Gr * float(L.Z - LeapTo.Z - 36.f); if (Gr <= 0.f || Disc < 0.f || L.X > LeapTo.X - 60.f) return;
    const float T = (Vz + FMath::Sqrt(Disc)) / Gr; if (T < .08f) return; const FVector Want = FVector(LeapTo.X - L.X, FMath::Clamp(float(L.Y), 2100.f, 2700.f) - L.Y, 0.f) / T, H(M->Velocity.X, M->Velocity.Y, 0.f);
    if ((H.GetSafeNormal() | Want.GetSafeNormal()) < FMath::Cos(FMath::DegreesToRadians(25.f)) || Want.Size() > H.Size() * 1.5f || Want.Size() < H.Size() * .55f) return;
    const FVector Now = FMath::Lerp(H, Want, FMath::Min(1.f, 4.f * Dt)); M->Velocity = FVector(Now.X, Now.Y, M->Velocity.Z);
}
