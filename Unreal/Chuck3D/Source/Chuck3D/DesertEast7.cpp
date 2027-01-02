// Collided Desert E7 (Claude, 2026-12-24; docs/regions/COLLIDED-DESERT.md, the 2D game's desert_east_7.txt): nine worlds, no majority.
// Past the frozen world's range the ground is a patchwork, each world a few steps wide and running into the next along a ragged border
// of oil slick, the whole of it cut north to south by four tears. One flowing line through it, each move out of the world it crosses:
//  - hedge to hedge over the first tear, on the Feywild's topiary drifting on its clods of earth;
//  - along the wall of a city block over the second;
//  - up the ratlines of a ship's mast to its top;
//  - from vine to vine under a Chultan bough over the third;
//  - off the jungle's ledge onto a Waterdeep shop's awning, and up from it onto the shop's roof; down its stair to the desert again.
// North and south of the line lie the side branches, each world's own creatures in it. The east ends at a torn edge, E8's causeway leaving it.
#include "DesertSetting.h"
#include "ChuckSfx.h"
#include "DesertLayout.h"
#include "DesertSack.h"
#include "FeyMesh.h"
#include "CityDayKit.h"
#include "ShipRope.h"
#include "ChuckCharacter.h"
#include "ChuckClimbable.h"
#include "TempleSkeleton.h"
#include "TempleSnake.h"
#include "ChultTempleInterior.h"
#include "PhlegethosCreatures.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    using namespace Desert;
    using namespace CityDayKit;
    enum EWorld7 : int32 { WFrost, WFey, WSand, WCity, WHell, WShip, WCastle, WChult, WHarbour, WCount };
    struct FSeed7 { int32 W; float X, Y; };
    // where each world lies (the 2D map's own places, drawn together; the line runs along Y 1800)
    const FSeed7 Seeds7[] = {
        {WFrost, 136300, 1800}, {WFey, 138500, 1750}, {WFey, 138000, -900}, {WSand, 138200, 4600}, {WSand, 137900, 6300},
        {WCity, 142100, 1900}, {WCity, 141900, 4600}, {WCity, 142300, 6500}, {WHell, 141900, -1000}, {WHell, 142600, -3000},
        {WShip, 144900, 1700}, {WCastle, 144700, 5000}, {WCastle, 145200, 6900}, {WSand, 145000, -1500},
        {WChult, 148000, 1500}, {WChult, 148200, -1600}, {WHarbour, 149000, 2300}, {WFrost, 149000, 5600}, {WFrost, 151600, 5900},
        {WHarbour, 150500, 1900}, {WSand, 152700, 1800}, {WChult, 151500, -1900}, {WSand, 153200, 3900}};
    float S01(float A, float B, float X) { return FMath::SmoothStep(A, B, X); }
    /** Every world's distance at a point (cm), the point pushed about so their borders wander. */
    void Dist7(float X, float Y, float (&D)[WCount])
    {
        for (float& V : D) V = 1e9f; const float Px = X + 420.f * (Noise(X / 640.f, Y / 640.f + 3.f) - .5f) + 130.f * (Noise(X / 170.f + 5.f, Y / 170.f) - .5f), Py = Y + 420.f * (Noise(X / 640.f + 9.f, Y / 640.f) - .5f) + 130.f * (Noise(X / 170.f, Y / 170.f + 8.f) - .5f);
        for (const FSeed7& S : Seeds7) D[S.W] = FMath::Min(D[S.W], static_cast<float>(FVector2D(Px - S.X, Py - S.Y).Size()));
    }
    float Share7(const float (&D)[WCount], int32 W, int32* Other = nullptr)   // > 0 in it, roughly centimetres from its border (doubled)
    {
        float Near = 1e9f; for (int32 K = 0; K < WCount; ++K) if (K != W && D[K] < Near) { Near = D[K]; if (Other) *Other = K; } return Near - D[W];
    }
    int32 World7(float X, float Y) { float D[WCount]; Dist7(X, Y, D); int32 B = 0; for (int32 K = 1; K < WCount; ++K) if (D[K] < D[B]) B = K; return B; }
    // the four tears, west and east brinks at a row: straight where the line crosses, wandering and wider away from it
    constexpr float Gaps7[4][2] = {{139400.f, 140800.f}, {143100.f, 143340.f}, {146200.f, 147500.f}, {149300.f, 149800.f}};
    float Brink(int32 K, float Y, bool bEast)
    {
        const float Away = S01(620.f, 1400.f, FMath::Abs(Y - E4Lane)), N = Noise(Y / 520.f + K * 7.f, bEast ? 3.f : 11.f), F = Noise(Y / 120.f + K * 3.f, bEast ? 6.f : 14.f);
        return Gaps7[K][bEast] + (bEast ? 1.f : -1.f) * Away * ((K == 1 ? 170.f : 20.f) + 260.f * N + 70.f * F);
    }
    float SegW(int32 K, float Y) { return K ? Brink(K - 1, Y, true) : E7X0 + 260.f * (Noise(Y / 480.f, 21.f) - .5f) * S01(500.f, 900.f, FMath::Abs(Y - E4Lane)); }
    float SegE(int32 K, float Y) { return K < 4 ? Brink(K, Y, false) : E7X1 + 420.f * (Noise(Y / 480.f, 31.f) - .5f) + 120.f * (Noise(Y / 120.f, 33.f) - .5f); }
    bool OnGround7(float X, float Y) { if (Y < E7Y0 + 60.f || Y > E7Y1 - 60.f) return false; for (int32 K = 0; K < 5; ++K) if (X > SegW(K, Y) && X < SegE(K, Y)) return true; return false; }
    // Hell's pools of lava in the ground (the middle, half sizes): ringed with basalt, but he can get in
    const FVector4f Pools7[] = {FVector4f(141500.f, -900.f, 260.f, 330.f), FVector4f(142250.f, -2350.f, 250.f, 300.f)};
    float PoolIn7(float X, float Y) { float B = -1e9f; for (const FVector4f& P : Pools7) B = FMath::Max(B, (1.f - static_cast<float>(FVector2D((X - P.X) / P.Z, (Y - P.Y) / P.W).Size())) * FMath::Min(P.Z, P.W) + 50.f * (Noise(X / 110.f, Y / 110.f) - .5f)); return B; }
    // the hedges over the first tear: their tops
    const FVector Hops7[] = {{139570.f, 1800.f, 908.f}, {139835.f, 1782.f, 914.f}, {140100.f, 1818.f, 920.f}, {140365.f, 1786.f, 914.f}, {140630.f, 1800.f, 906.f}};
    constexpr float HopHalf = 102.f;
    constexpr float TopX0 = 145100.f, TopX1 = 145900.f, TopY0 = 1480.f, TopY1 = 2120.f;            // the mast's top
    constexpr float LedgeX0 = 147500.f, LedgeX1 = 148500.f, LedgeY0 = 1180.f, LedgeY1 = 2420.f;    // the jungle's ledge
    constexpr float AwnX0 = 148580.f, ShopX0 = 149000.f, ShopX1 = 149900.f, AwnY0 = 1600.f, AwnY1 = 2000.f, StairX1 = 150920.f;
    FVector Grip7(int32 K) { return FVector(145880.f + 165.f * K, 1800.f + 14.f * FMath::Sin(K * 1.3f), 1448.f + 9.f * FMath::Sin(K * 1.7f)); }
    constexpr int32 GripN = 11;
    FVector Bough(float T) { const FVector P[] = {{148120, 1430, 1850}, {147500, 1690, 1800}, {146800, 1805, 1745}, {146200, 1800, 1700}, {145700, 1815, 1672}}; const float F = FMath::Clamp(T, 0.f, .9999f) * 4.f; const int32 I = int32(F); return FMath::Lerp(P[I], P[I + 1], double(F - I)); }
}

namespace Desert
{
    float E7Z(float X, float Y)
    {
        float D[WCount]; Dist7(X, Y, D); const float Off = S01(260.f, 900.f, FMath::Abs(Y - E4Lane)); float Z = E7G;
        const float Sandy = S01(0.f, 700.f, Share7(D, WSand)), Snowy = S01(0.f, 500.f, Share7(D, WFrost)), Wild = FMath::Max(S01(0.f, 500.f, Share7(D, WFey)), S01(0.f, 500.f, Share7(D, WChult)));
        Z += Off * (Sandy * 120.f * FMath::Square(S01(.4f, .85f, Noise(X / 1200.f + 6.f, Y / 850.f))) + Snowy * 60.f * S01(.35f, .8f, Fbm(X / 900.f, Y / 700.f)) + Wild * 46.f * (Fbm(X / 620.f + 4.f, Y / 620.f) - .4f));
        if (const float P = PoolIn7(X, Y); P > -60.f) Z = FMath::Lerp(Z, E7G - 60.f, S01(-60.f, 30.f, P));
        return Z;
    }
}

bool DesertLava7(const FVector& L) { return L.Z < E7G - 12.f && L.Z > E7G - 200.f && PoolIn7(L.X, L.Y) > 6.f; }

void ADesertSetting::BuildEast7()
{
    FRandomStream R(241226); const FVector Up = FVector::UpVector, Fwd = FVector::ForwardVector, Rt = FVector::RightVector;
    FMapSurf G[WCount], Crust, Sea, Ghost, Earth, Roots, Hedges, Street, Wood, Stone, Paint, Lava, Basalt, Ice, Cloth, Vines, Bark, Cliff;
    ShipRope::FMesh Ropes;
    const FColor Plank(255, 255, 255, 232), Flag(255, 255, 255, 128), Ashlar(255, 255, 255, 0), Slates(255, 255, 255, 190), Oak(150, 122, 96, 232), SparC(172, 146, 112, 232);
    auto Normal = [](float X, float Y) { constexpr float E = 45.f; return FVector(E7Z(X - E, Y) - E7Z(X + E, Y), E7Z(X, Y - E) - E7Z(X, Y + E), 2.f * E).GetSafeNormal(); };
    auto Block = [](FMapSurf& S, float X0, float Y0, float Z0, float X1, float Y1, float Z1, const FColor& C) { S.Box(FVector(X0 + X1, Y0 + Y1, Z0 + Z1) * .5f, FVector(X1 - X0, Y1 - Y0, Z1 - Z0) * .5f, 0.f, C); };
    auto Rope = [&](const FVector& A, const FVector& B, float Rr, float Sag = 0.f) { TArray<FVector> P; const int32 N = Sag > 0.f ? 10 : 2; for (int32 I = 0; I <= N; ++I) { const float T = float(I) / N; P.Add(FMath::Lerp(A, B, double(T)) - Up * (Sag * 4.f * T * (1.f - T))); } ShipRope::Tube(Ropes, P, Rr, 0.f, 6); };
    auto Ism = [&](const TCHAR* Path, bool bCollide, float Cull) -> UInstancedStaticMeshComponent*
    {
        UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, Path); if (!SM) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), Path); return nullptr; }
        auto* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetStaticMesh(SM); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); if (Cull > 0.f) C->SetCullDistances(0, Cull); C->RegisterComponent(); return C;
    };
    auto Put = [&](UInstancedStaticMeshComponent* C, const FVector& P, float Scale, const FRotator& Rot) { if (C) C->AddInstance(FTransform(Rot, P, FVector(Scale)), false); };
    auto Lamp = [&](const FVector& P, const FLinearColor& C, float Cd, float Reach) { auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetRelativeLocation(P); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(Cd); L->SetLightColor(C); L->SetAttenuationRadius(Reach); L->SetCastShadows(false); L->RegisterComponent(); };

    // ---- the ground: five strips between the tears, each world's own surface over them, sinking under its neighbours at the borders
    for (int32 Sg = 0; Sg < 5; ++Sg)
    {
        const int32 Ny = FMath::CeilToInt((E7Y1 - E7Y0) / 100.f), Nx = FMath::CeilToInt((Gaps7[FMath::Min(Sg, 3)][0] * (Sg < 4) + E7X1 * (Sg == 4) - (Sg ? Gaps7[Sg - 1][1] : E7X0)) / 100.f);
        TArray<FVector> P, N; TArray<float> Sh; const int32 Num = (Nx + 1) * (Ny + 1); P.SetNum(Num); N.SetNum(Num); Sh.SetNum(Num * WCount);
        for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I)
        {
            const float Yr = E7Y0 + J * 100.f, X = FMath::Lerp(SegW(Sg, Yr), SegE(Sg, Yr), float(I) / Nx), Y = Yr + (J == 0 ? 1.f : J == Ny ? -1.f : 0.f) * 90.f * Noise(X / 210.f, 41.f); const int32 K = J * (Nx + 1) + I;
            P[K] = FVector(X, Y, E7Z(X, Y)); N[K] = Normal(X, Y); float D[WCount]; Dist7(X, Y, D); for (int32 W = 0; W < WCount; ++W) Sh[K * WCount + W] = Share7(D, W);
        }
        for (int32 W = 0; W < WCount; ++W)
        {
            TArray<int32> Id; Id.Init(-1, Num); FMapSurf& S = G[W];
            auto V = [&](int32 K)
            {
                if (Id[K] >= 0) return Id[K]; const FVector& Q = P[K]; const float E = Sh[K * WCount + W], Sc = W == WFey || W == WChult ? 420.f : W == WCity || W == WHarbour || W == WCastle || W == WShip ? 200.f : W == WHell ? 400.f : 100.f;
                FColor C = FColor::White;
                if (W == WFey) C = FColor(0, uint8(110.f + 120.f * Noise(Q.X / 500.f, Q.Y / 500.f)), 0, 255); else if (W == WCity) C = DayAsphalt; else if (W == WHarbour) C = DaySetts; else if (W == WCastle) C = Flag; else if (W == WShip) C = Plank;
                else if (W == WHell) { const float H = S01(100.f, 600.f, FMath::Abs(Q.Y - E4Lane)) * FMath::Max(Noise(Q.X / 400.f, Q.Y / 330.f), S01(-160.f, 0.f, PoolIn7(Q.X, Q.Y))); C = FColor(uint8(55 + 160 * H), 125, uint8(95 - 65 * H), 255); }
                return Id[K] = S.Vert(Q + FVector(0, 0, FMath::Clamp(E / 160.f, -1.f, 1.f) * 7.f - 7.f), N[K], FVector2D(Q.X, Q.Y) / Sc, C);
            };
            for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
            {
                const int32 K[4] = {J * (Nx + 1) + I, J * (Nx + 1) + I + 1, (J + 1) * (Nx + 1) + I + 1, (J + 1) * (Nx + 1) + I}; float Most = -1e9f; for (const int32 Q : K) Most = FMath::Max(Most, Sh[Q * WCount + W]);
                if (Most <= 0.f) continue; const int32 A = V(K[0]), B = V(K[1]), C = V(K[2]), D = V(K[3]); S.TriFacing(A, B, C, Up); S.TriFacing(A, C, D, Up);
            }
        }
        // what hangs under its edges, and the Astral's film: hanging down along the tears, so no jump is hidden; standing at the far sides
        auto Hang = [&](int32 Ia, int32 Ja, int32 Di, int32 Dj, int32 Count, const FVector& Out, bool bTall)
        {
            TArray<FVector> Line; for (int32 K = 0; K <= Count; ++K) Line.Add(P[(Ja + Dj * K) * (Nx + 1) + Ia + Di * K] - FVector(0, 0, 2.f));
            for (int32 K = 0; K < Count; ++K)
            {
                const FVector &A = Line[K], &B = Line[K + 1]; const auto Dp = [&](const FVector& Q) { return 700.f + 1500.f * Noise(Q.X / 420.f, Q.Y / 420.f); };
                const FVector A1 = A - FVector(0, 0, 160.f) - Out * (30.f + 90.f * Noise(A.X / 90.f, A.Y / 90.f)), B1 = B - FVector(0, 0, 160.f) - Out * (30.f + 90.f * Noise(B.X / 90.f, B.Y / 90.f)); const int32 Wd = World7(A.X - Out.X * 60.f, A.Y - Out.Y * 60.f); const FColor C = Wd == WSand ? FColor(170, 120, 80, 255) : Wd == WFrost ? FColor(130, 168, 205, 255) : Wd == WHell ? FColor(58, 66, 74, 255) : Wd == WCity || Wd == WHarbour || Wd == WCastle ? FColor(104, 132, 150, 255) : FColor(92, 100, 88, 255);   // (the rock is orange: cool tints make it soil and grey stone)
                Crust.Face(A, B, B1, A1, Out, C, 400.f); Crust.Face(A1, B1, B1 - Out * 240.f - FVector(0, 0, Dp(B)), A1 - Out * 240.f - FVector(0, 0, Dp(A)), Out, C, 400.f);
            }
            VeilLine(7, Line, bTall ? 150.f : -130.f, false);
        };
        if (Sg) Hang(0, 0, 0, 1, Ny, -Fwd, false); else { Hang(0, 0, 0, 1, 45, -Fwd, false); Hang(0, 59, 0, 1, Ny - 59, -Fwd, false); }
        if (Sg < 4) Hang(Nx, 0, 0, 1, Ny, Fwd, false); else { Hang(Nx, 0, 0, 1, 46, Fwd, true); Hang(Nx, 58, 0, 1, Ny - 58, Fwd, true); }   // (12-25: open where E8's causeway leaves it)
        Hang(0, 0, 1, 0, Nx, -Rt, true); Hang(0, Ny, 1, 0, Nx, Rt, true);
    }
    for (int32 W = 1; W < WCount; ++W)
        VeilField(7, [W](float X, float Y) { float D[WCount]; Dist7(X, Y, D); return Share7(D, W); }, 0.f, E7X0 + 100.f, E7X1 - 150.f, E7Y0 + 100.f, E7Y1 - 100.f, 95.f, [](float X, float Y) { return E7Z(X, Y); },
            [W](float X, float Y) { float D[WCount]; Dist7(X, Y, D); int32 O = 0; Share7(D, W, &O); return O < W && OnGround7(X, Y) && FMath::Abs(Y - E4Lane) > 90.f; });
    // the pass through the frozen range: its snow, from E6's edge to here
    {
        constexpr float X0 = 132880.f; const int32 Nx = FMath::CeilToInt((E7X0 + 60.f - X0) / 90.f), Ny = 14; const int32 Base = G[WFrost].V.Num();
        auto Z = [](float X, float Y) { return E7G - 3.f + 60.f * FMath::Square(FMath::Clamp((FMath::Abs(Y - E4Lane) - 170.f) / 420.f, 0.f, 1.f)) * (.6f + .8f * Noise(X / 260.f, Y / 260.f)) * S01(132950.f, 133500.f, X) * (1.f - S01(E7X0 - 500.f, E7X0, X)); };
        for (int32 I = 0; I <= Nx; ++I) for (int32 J = 0; J <= Ny; ++J) { const float X = X0 + (E7X0 + 60.f - X0) * I / Nx, Y = E4Lane + (J - Ny / 2) * 88.f; G[WFrost].Vert(FVector(X, Y, Z(X, Y) - 5.f * (I == 0 || I == Nx)), FVector(Z(X - 40.f, Y) - Z(X + 40.f, Y), Z(X, Y - 40.f) - Z(X, Y + 40.f), 80.f).GetSafeNormal(), FVector2D(X, Y) / 100.f, FColor::White); }
        for (int32 I = 0; I < Nx; ++I) for (int32 J = 0; J < Ny; ++J) { const int32 A = Base + I * (Ny + 1) + J, D = A + Ny + 1; G[WFrost].TriFacing(A, D, D + 1, Up); G[WFrost].TriFacing(A, D + 1, A + 1, Up); }
        for (const float Sd : {-1.f, 1.f}) for (int32 I = 0; I < Nx; ++I) { const FVector A(X0 + 90.f * I, E4Lane + Sd * 616.f, E7G + 10.f), B = A + Fwd * 90.f; Crust.Face(A, B, B - FVector(0, Sd * 200.f, 1300.f), A - FVector(0, Sd * 200.f, 1300.f), Rt * Sd, FColor(170, 160, 150, 255), 400.f); }
    }
    { const float Zs = -3190.f; const int32 V = Sea.Vert({152000, -26000, Zs}, Up, {0, 0}, FColor::White); Sea.Vert({190000, -26000, Zs}, Up, {38, 0}, FColor::White); Sea.Vert({190000, 28000, Zs}, Up, {38, 54}, FColor::White); Sea.Vert({152000, 28000, Zs}, Up, {0, 54}, FColor::White); Sea.TriFacing(V, V + 1, V + 2, Up); Sea.TriFacing(V, V + 2, V + 3, Up); }

    // ---- 1. the Feywild's hedges over the first tear, each clipped square on its own clod of earth
    for (int32 K = 0; K < UE_ARRAY_COUNT(Hops7); ++K)
    {
        const FVector& H = Hops7[K]; const float Tall = 130.f + 26.f * (K % 3), Zb = H.Z - Tall;
        Hedges.Hedge(FVector(H.X, H.Y, H.Z - Tall * .5f - 1.f), FVector(HopHalf, HopHalf + 12.f, Tall * .5f), 0.f, K * .73f); Block(Ghost, H.X - HopHalf, H.Y - HopHalf - 12.f, Zb, H.X + HopHalf, H.Y + HopHalf + 12.f, H.Z, FColor::White);
        const FVector2D Prof[] = {{0.f, 14.f}, {110.f, 9.f}, {136.f, -4.f}, {128.f, -45.f}, {82.f, -120.f}, {30.f, -190.f}, {0.f, -215.f}}; const FColor Cols[] = {FColor(0, 220, 0, 255), FColor(0, 210, 0, 255), FColor(0, 170, 0, 255), FColor(0, 40, 0, 255), FColor(0, 20, 0, 255), FColor(0, 10, 0, 255), FColor(0, 10, 0, 255)};
        Earth.LatheSmooth(FVector(H.X, H.Y, Zb), Prof, 18, Cols[0], 3, 1.f, Cols, .1f, 5, K * 1.9f);
        TArray<FVector> Rim; for (int32 I = 0; I < 14; ++I) { const float A = UE_TWO_PI * I / 14; Rim.Add(FVector(H.X + 134.f * FMath::Cos(A), H.Y + 134.f * FMath::Sin(A), Zb - 8.f)); } VeilLine(7, Rim, -110.f, true);
        for (int32 I = 0; I < 7; ++I)
        {
            const float A = UE_TWO_PI * I / 7 + R.FRandRange(-.3f, .3f), Len = R.FRandRange(220.f, 700.f); TArray<FVector> Pt; FVector Q(H.X + 62.f * FMath::Cos(A), H.Y + 62.f * FMath::Sin(A), Zb - 100.f); Pt.Add(Q);
            for (int32 J = 0; J < 4; ++J) { Q += FVector(FMath::Cos(A) * R.FRandRange(0.f, 34.f) + R.FRandRange(-22.f, 22.f), FMath::Sin(A) * R.FRandRange(0.f, 34.f) + R.FRandRange(-22.f, 22.f), -Len * .25f); Pt.Add(Q); } Roots.Pipe(Pt, R.FRandRange(4.f, 8.f), .8f, 6, 3, FColor(160, 255, 0, 255), R.FRandRange(0.f, 9.f));
        }
        ++E7Hops;
    }

    // ---- 2. the city block: brick over a rendered shopfront, standing across the second tear, its broken footing in the air
    {
        const float X0 = 142300.f, X1 = 144000.f, Y0 = 1040.f, Y1 = 1778.f; const FColor Brick = DK(DBrick, .60f, .38f, .32f), Front = DK(DStone, .66f, .62f, .55f);
        Block(Street, X0, Y0, 560.f, X1, Y1, 1290.f, Front); Block(Street, X0, Y0, 1290.f, X1, Y1, 2600.f, Brick);
        for (int32 K = 0; K < 26; ++K) { const float X = R.FRandRange(X0, X1), Y = R.FRandRange(Y0, Y1), S = R.FRandRange(50.f, 130.f); Street.Box(FVector(X, Y, 560.f - S * .3f), FVector(S, S * .8f, S * R.FRandRange(.6f, 1.6f)), R.FRandRange(-20.f, 20.f), DayDark); }
        FMapSurf& S = Paint;   // (nothing proud of the wall he runs on has collision)
        Block(S, X0 - 14.f, Y1, 1282.f, X1 + 14.f, Y1 + 12.f, 1306.f, FColor(150, 144, 132, 255)); Block(Street, X0 - 24.f, Y0 - 24.f, 2600.f, X1 + 24.f, Y1 + 24.f, 2660.f, DayGranite);
        auto Win = [&](const FVector& A, const FVector& B, float Z0, float Z1, const FVector& Out, int32 Cols, int32 Rows) { const FColor F = DK(DWindow, .5f, .48f, .42f); const int32 I = Street.Vert(FVector(A.X, A.Y, Z0), Out, {0, 0}, F); Street.Vert(FVector(B.X, B.Y, Z0), Out, {double(Cols), 0}, F); Street.Vert(FVector(B.X, B.Y, Z1), Out, {double(Cols), double(Rows)}, F); Street.Vert(FVector(A.X, A.Y, Z1), Out, {0, double(Rows)}, F); Street.TriFacing(I, I + 1, I + 2, Out); Street.TriFacing(I, I + 2, I + 3, Out); };
        Win({X0 + 60.f, Y1 + 1.f, 0}, {X1 - 60.f, Y1 + 1.f, 0}, 1340.f, 2560.f, Rt, 8, 4); Win({X0 - 1.f, Y0 + 60.f, 0}, {X0 - 1.f, Y1 - 60.f, 0}, 1340.f, 2560.f, -Fwd, 3, 4); Win({X1 + 1.f, Y0 + 60.f, 0}, {X1 + 1.f, Y1 - 60.f, 0}, 1340.f, 2560.f, Fwd, 3, 4);
        // the pavement along its foot, flush with the road, broken off at the tear
        for (const FVector2D& Q : {FVector2D(142300.f, 143100.f), FVector2D(143340.f, 143760.f)}) Block(Street, Q.X, Y1, 780.f, Q.Y, Y1 + 200.f, E7G + 1.5f, DaySlab);
        Block(Paint, 142900.f, Y1 + .2f, 1010.f, 143560.f, Y1 + .8f, 1020.f, FColor(196, 150, 60, 255));   // (a worn yellow line: the way along it)
        // street lamps, and the road's own dashes going nowhere
        for (const FVector2D& Q : {FVector2D(141300.f, 2150.f), FVector2D(142000.f, 4200.f), FVector2D(141500.f, 5700.f), FVector2D(142800.f, 6300.f)})
        {
            const float Z = E7Z(Q.X, Q.Y) - 6.f; if (!OnGround7(Q.X, Q.Y)) continue; DCan(Street, FVector(Q.X, Q.Y, Z), 13.f, 40.f, 10, DayIron); DCan(Street, FVector(Q.X, Q.Y, Z), 6.f, 560.f, 10, DayIron); DBar(Street, FVector(Q.X, Q.Y, Z + 556.f), FVector(Q.X + 130.f, Q.Y, Z + 556.f), 7.f, DayIron); Block(Street, Q.X + 90.f, Q.Y - 14.f, Z + 538.f, Q.X + 165.f, Q.Y + 14.f, Z + 551.f, DayLantern); ++E7Props;
        }
        for (float Y = 2700.f; Y < 6700.f; Y += 420.f) { const float X = 142000.f; if (OnGround7(X, Y) && World7(X, Y) == WCity) { const float Z = E7Z(X, Y) + .8f; Street.Face({X - 7.f, Y, Z}, {X + 7.f, Y, Z}, {X + 7.f, Y + 190.f, Z}, {X - 7.f, Y + 190.f, Z}, Up, DayLine); } }
    }

    // ---- 3. the ship: her deck about the foot of her mast, the ratlines up to its top, a yard and what is left of its sail
    {
        const FVector Mast(145500.f, 1420.f, 0.f); const FVector2D Prof[] = {{0.f, 1900.f}, {22.f, 1900.f}, {27.f, 1200.f}, {34.f, 500.f}, {37.f, -30.f}}; Wood.LatheSmooth(Mast + Up * E7G, Prof, 18, SparC, 4); Block(Ghost, Mast.X - 27.f, Mast.Y - 27.f, 860.f, Mast.X + 27.f, Mast.Y + 27.f, 2780.f, FColor::White);
        for (float X = TopX0; X < TopX1 - 1.f; X += 40.f) Block(Wood, X, TopY0 + 5.f * Noise(X, 1.f), E7Top - 9.f, X + 39.f, TopY1 - 5.f * Noise(X, 2.f), E7Top, FColor(uint8(200 + 50 * Noise(X, 4.f)), 236, 226, 232));
        for (const float Y : {TopY0 + 30.f, 1660.f, 1940.f, TopY1 - 50.f}) Block(Wood, TopX0 + 4.f, Y, E7Top - 32.f, TopX1 - 4.f, Y + 22.f, E7Top - 9.f, Oak);
        for (const FVector2D& Q : {FVector2D(TopX0 + 30.f, TopY0 + 40.f), FVector2D(TopX1 - 30.f, TopY0 + 40.f), FVector2D(TopX0 + 30.f, TopY1 - 40.f), FVector2D(TopX1 - 30.f, TopY1 - 40.f)}) Block(Wood, Q.X - 11.f, Q.Y - 11.f, E7G - 20.f, Q.X + 11.f, Q.Y + 11.f, E7Top - 9.f, Oak);   // (shores under it)
        const float X = TopX0 - 7.f, Y = E4Lane; for (int32 K = 0; K < 7; ++K) { const float U = K / 3.f - 1.f; Rope({X, Y + U * 104.f, E7G - 4.f}, {X, Y + U * 74.f, E7Top - 6.f}, 2.1f); }
        for (float Z = E7G + 34.f; Z < E7Top - 10.f; Z += 33.f) { const float W = FMath::Lerp(104.f, 74.f, (Z - E7G) / (E7Top - E7G)) + 3.f; for (int32 K = 0; K < 6; ++K) Rope({X - 1.5f, Y + (K / 3.f - 1.f) * W, Z}, {X - 1.5f, Y + ((K + 1) / 3.f - 1.f) * W, Z}, 1.2f, 1.4f); }
        Block(Wood, X - 9.f, Y - 118.f, E7G - 20.f, X + 9.f, Y + 118.f, E7G + 3.5f, Oak);
        FChuckClimbable C; C.Foot = DesertWorld({TopX0 - 31.f, Y, E7G}); C.TopZ = DesertWorld({0, 0, E7Top}).Z; C.Out = -Fwd; C.HalfWidth = 72.f; C.Lip = DesertWorld({TopX0, Y, E7Top}); AddChuckClimbable(C); ++E7Climbs;
        for (int32 K = 0; K < 4; ++K) { const float Yy = K < 2 ? TopY0 + 20.f : TopY1 - 20.f, Xx = K % 2 ? TopX1 - 25.f : TopX0 + 25.f; Rope({Xx, Yy, E7Top}, Mast + Up * (2560.f - 20.f * K), 2.f); }
        const FVector Ya(145400.f, 520.f, 2230.f), Yb(145620.f, 2560.f, 2330.f); { const FVector Pt[] = {Ya, FMath::Lerp(Ya, Yb, .3), FMath::Lerp(Ya, Yb, .7), Yb}; Wood.Pipe(Pt, 11.f, 11.f, 10, 4, SparC, 2.f, nullptr, nullptr, .03f); }
        const int32 Nu = 34, Nv = 22, Base = Cloth.V.Num(); auto Sail = [&](float U, float V) { const FVector A = FMath::Lerp(Ya, Yb, double(.06f + .7f * U)); return A + FVector(24.f + 70.f * FMath::Sin(V * 2.2f) * FMath::Sin(U * PI) + 13.f * FMath::Sin(U * 17.f + V * 2.f), 0.f, -14.f - V * (420.f + 160.f * Noise(U * 5.f, 3.f))); };
        for (int32 F = 0; F < 2; ++F) for (int32 J = 0; J <= Nv; ++J) for (int32 I = 0; I <= Nu; ++I) { const float U = float(I) / Nu, V = float(J) / Nv; const FVector N = FVector::CrossProduct(Sail(U + .01f, V) - Sail(U - .01f, V), Sail(U, V + .01f) - Sail(U, V - .01f)).GetSafeNormal() * (F ? -1.f : 1.f); Cloth.Vert(Sail(U, V) + N * .4f, N, FVector2D(U * 1400.f, V * 500.f) / 150.f, FColor::White); }
        for (int32 F = 0; F < 2; ++F) for (int32 J = 0; J < Nv; ++J) for (int32 I = 0; I < Nu; ++I) { const float U = (I + .5f) / Nu, V = (J + .5f) / Nv; if (V > .8f + .3f * (Noise(U * 13.f, 6.f) - .4f) || Noise(U * 9.f, V * 7.f + 3.f) > .84f) continue; const int32 A = Base + F * (Nu + 1) * (Nv + 1) + J * (Nu + 1) + I; const FVector N = Cloth.N[A]; Cloth.TriFacing(A, A + 1, A + Nu + 2, N); Cloth.TriFacing(A, A + Nu + 2, A + Nu + 1, N); }
        // her cargo about the deck: crates and casks
        for (int32 K = 0; K < 16; ++K)
        {
            const float Cx = R.FRandRange(143900.f, 145950.f), Cy = R.FRand() < .5f ? R.FRandRange(500.f, 1050.f) : R.FRandRange(2350.f, 3300.f); if (World7(Cx, Cy) != WShip || !OnGround7(Cx, Cy)) continue; const float Z = E7Z(Cx, Cy) - 6.f, S = R.FRandRange(26.f, 44.f);
            if (K % 2) Wood.Box(FVector(Cx, Cy, Z + S), FVector(S), R.FRandRange(0.f, 90.f), Oak); else PlaceDockBarrel(this, RootComponent, FVector(Cx, Cy, Z + S * 1.2f), Up, Cx * 3.f, S / 37.5f); ++E7Props;
        }
    }

    // ---- 4. Chult: a ledge of mossed rock with a great tree on it, its bough over the third tear, vines looped down from it
    {
        for (int32 Side = 0; Side < 4; ++Side)   // the ledge's faces, worn into ribs, its brink where the collision has it
        {
            const float Len = Side % 2 ? LedgeX1 - LedgeX0 : LedgeY1 - LedgeY0; const FVector O = Side == 0 ? FVector(LedgeX0, LedgeY0, 0) : Side == 1 ? FVector(LedgeX0, LedgeY1, 0) : Side == 2 ? FVector(LedgeX1, LedgeY0, 0) : FVector(LedgeX0, LedgeY0, 0), Al = Side % 2 ? Fwd : Rt, Ou = Side == 0 ? -Fwd : Side == 1 ? Rt : Side == 2 ? Fwd : -Rt;
            const int32 Na = FMath::CeilToInt(Len / 40.f), Nz = 15, Base = Cliff.V.Num(); const float Foot = Side == 0 ? 300.f : 860.f;
            auto At = [&](float A, float T) { const float Z = FMath::Lerp(E7Ledge, Foot, T); const FVector Q = O + Al * A; const float Bulge = FMath::Min(1.f, T * 6.f) * (34.f * Noise((Q.X + Q.Y) / 130.f, Z / 300.f) + 20.f * Noise((Q.X - Q.Y) / 47.f, Z / 90.f) + 26.f * T); return Q + Ou * Bulge + FVector(0, 0, Z); };
            for (int32 I = 0; I <= Na; ++I) for (int32 J = 0; J <= Nz; ++J) { const float A = Len * I / Na, T = float(J) / Nz; FVector N = FVector::CrossProduct(At(A + 8.f, T) - At(A - 8.f, T), At(A, T + .02f) - At(A, T - .02f)).GetSafeNormal(); if ((N | Ou) < 0.f) N = -N; Cliff.Vert(At(A, T), N, FVector2D(A, T * (E7Ledge - Foot)) / 300.f, FColor::White); }
            for (int32 I = 0; I < Na; ++I) for (int32 J = 0; J < Nz; ++J) { const int32 A = Base + I * (Nz + 1) + J, D = A + Nz + 1; Cliff.TriFacing(A, D, D + 1, Ou); Cliff.TriFacing(A, D + 1, A + 1, Ou); }
        }
        Block(Ghost, LedgeX0, LedgeY0, 300.f, LedgeX1, LedgeY1, E7Ledge - .5f, FColor::White);
        { const int32 I = G[WChult].Vert({LedgeX0, LedgeY0, E7Ledge}, Up, FVector2D(LedgeX0, LedgeY0) / 420.f, FColor::White); G[WChult].Vert({LedgeX1, LedgeY0, E7Ledge}, Up, FVector2D(LedgeX1, LedgeY0) / 420.f, FColor::White); G[WChult].Vert({LedgeX1, LedgeY1, E7Ledge}, Up, FVector2D(LedgeX1, LedgeY1) / 420.f, FColor::White); G[WChult].Vert({LedgeX0, LedgeY1, E7Ledge}, Up, FVector2D(LedgeX0, LedgeY1) / 420.f, FColor::White); G[WChult].TriFacing(I, I + 1, I + 2, Up); G[WChult].TriFacing(I, I + 2, I + 3, Up); }
        const FVector Trunk[] = {{148190, 1330, 1290}, {148170, 1350, 1500}, {148130, 1410, 1760}, {148160, 1440, 2060}, {148230, 1400, 2380}, {148330, 1430, 2700}}; Bark.Pipe(Trunk, 92.f, 34.f, 16, 6, FColor::White, 3.f); Block(Ghost, 148120.f, 1270.f, E7Ledge - 20.f, 148250.f, 1400.f, 1700.f, FColor::White);
        for (int32 K = 0; K < 6; ++K) { const float A = K * 1.05f; const FVector Pt[] = {FVector(148190 + 60 * FMath::Cos(A), 1330 + 60 * FMath::Sin(A), 1420), FVector(148190 + 110 * FMath::Cos(A), 1330 + 110 * FMath::Sin(A), 1366), FVector(148190 + 190 * FMath::Cos(A + .2f), 1330 + 145 * FMath::Sin(A + .2f), 1330)}; Bark.Pipe(Pt, 30.f, 9.f, 9, 4, FColor::White, K * 2.f); }
        TArray<FVector> Limb; for (int32 K = 0; K <= 8; ++K) Limb.Add(Bough(K / 8.f) + FVector(0, 0, 8.f * FMath::Sin(K * 1.9f))); Bark.Pipe(Limb, 44.f, 9.f, 12, 4, FColor::White, 5.f);
        const FColor Vine(74, 88, 40, 255);
        for (int32 K = 0; K < GripN; ++K)
        {
            const FVector Gr = Grip7(K); float Best = 0.f, Near = 1e9f; for (float T = 0.f; T <= 1.f; T += .01f) { const float Dx = FMath::Abs(float(Bough(T).X - Gr.X)); if (Dx < Near) { Near = Dx; Best = T; } } const FVector Hi = Bough(Best);
            const FVector Pt[] = {Hi + FVector(-4, -14, 0), FVector(Gr.X - 3.f, Gr.Y - 30.f, Gr.Z + 120.f), FVector(Gr.X, Gr.Y - 21.f, Gr.Z + 24.f), Gr, FVector(Gr.X, Gr.Y + 21.f, Gr.Z + 24.f), FVector(Gr.X + 4.f, Gr.Y + 32.f, Gr.Z + 126.f), Hi + FVector(5, 14, 0)};
            Vines.Pipe(Pt, 2.6f, 2.4f, 7, 5, Vine, K * 1.3f); FChuckSwingGrip S; S.Grip = DesertWorld(Gr); S.Along = Fwd; AddChuckSwingGrip(S); ++E7Grips;
            if (K % 2) { const FVector Q = Bough(FMath::Max(0.f, Best - .03f)); const FVector P2[] = {Q, Q + FVector(8, 60, -120), Q + FVector(-6, 74, -R.FRandRange(190.f, 330.f))}; Vines.Pipe(P2, 1.9f, .6f, 6, 4, Vine, K * 2.1f); }
        }
        UInstancedStaticMeshComponent* Leaf[2] = {Ism(TEXT("/Game/Art/Cutscenes/FallToChult/SM_FallElephantEar.SM_FallElephantEar"), false, 9000.f), Ism(TEXT("/Game/Art/Cutscenes/FallToChult/SM_FallShrub.SM_FallShrub"), false, 9000.f)};
        UInstancedStaticMeshComponent* Fern[4]; for (int32 K = 0; K < 4; ++K) Fern[K] = Ism(*FString::Printf(TEXT("/Game/Art/ChultNature/SM_ChultFern%d.SM_ChultFern%d"), K, K), false, 9000.f);
        for (int32 K = 0; K < 15; ++K) Put(Fern[K % 4], Bough(K / 15.f) + FVector(0, R.FRandRange(-12.f, 12.f), 16.f), R.FRandRange(.5f, .9f), FRotator(0, R.FRandRange(0.f, 360.f), 0));
        for (int32 K = 0; K < 26; ++K) { const float X = R.FRandRange(LedgeX0 + 60.f, LedgeX1 - 60.f), Y = R.FRandRange(LedgeY0 + 40.f, LedgeY1 - 40.f); if (FMath::Abs(Y - E4Lane) > 190.f && FMath::Abs(Y - 1350.f) > 70.f) Put(Fern[K % 4], FVector(X, Y, E7Ledge - 3.f), R.FRandRange(.8f, 1.6f), FRotator(0, R.FRandRange(0.f, 360.f), 0)); }
        auto* Tree = Ism(TEXT("/Game/Art/ChultNature/SM_ChultIslandTree.SM_ChultIslandTree"), false, 0.f); auto* Solid = Ism(TEXT("/Game/Art/ChultNature/SM_ChultIslandTrunkCollision.SM_ChultIslandTrunkCollision"), true, 0.f); if (Solid) Solid->SetHiddenInGame(true);
        auto Grow = [&](float X, float Y, float Z, float Sc) { const FRotator Ro(0, R.FRandRange(0.f, 360.f), 0); Put(Tree, FVector(X, Y, Z), Sc, Ro); Put(Solid, FVector(X, Y, Z), Sc, Ro); ++E7Trees; };
        Put(Tree, FVector(148330.f, 1430.f, 2560.f), .62f, FRotator(0, 40.f, 0)); Put(Tree, FVector(148160.f, 1440.f, 2040.f), .34f, FRotator(-38.f, 100.f, 0));   // (the great tree's crown)
        Grow(148060.f, 2310.f, E7Ledge - 26.f, .46f); Grow(147760.f, 1250.f, E7Ledge - 26.f, .4f);
        for (int32 K = 0; K < 170; ++K)
        {
            const float X = R.FRandRange(147500.f, 153300.f), Y = R.FRandRange(E7Y0 + 200.f, 900.f); if (World7(X, Y) != WChult || !OnGround7(X, Y) || !OnGround7(X - 200.f, Y) || !OnGround7(X + 200.f, Y)) continue;
            if (E7Trees < 24 && K % 3 != 2) Grow(X, Y, E7Z(X, Y) - 30.f, R.FRandRange(.42f, .6f)); for (int32 J = 0; J < 4; ++J) { const float Fx = X + R.FRandRange(-260.f, 260.f), Fy = Y + R.FRandRange(-260.f, 260.f); if (OnGround7(Fx, Fy) && World7(Fx, Fy) == WChult) { const bool bLeaf = (K + J) % 2 == 0; Put(bLeaf ? Leaf[K % 4 == 0] : Fern[(K + J / 2) % 4], FVector(Fx, Fy, E7Z(Fx, Fy) - 6.f), R.FRandRange(1.2f, 2.2f) * (bLeaf ? .6f : 1.f), FRotator(0, R.FRandRange(0.f, 360.f), 0)); } }
        }
        // a curtain of vines down its east face: the way back up from the street
        for (int32 K = 0; K < 13; ++K) { const float Y = 1350.f + (K - 6) * 11.f + R.FRandRange(-4.f, 4.f), Zb = E7G + R.FRandRange(0.f, 90.f) * (K % 3 == 0); const FVector Pt[] = {{LedgeX1 - 40.f, Y, E7Ledge + 1.f}, {LedgeX1 + 14.f, Y, E7Ledge - 6.f}, {LedgeX1 + 66.f + R.FRandRange(-5.f, 5.f), Y + R.FRandRange(-6.f, 6.f), 1110.f}, {LedgeX1 + 76.f, Y, Zb}}; Vines.Pipe(Pt, 2.8f, 1.6f, 7, 6, Vine, K * .9f); }
        Block(Ghost, LedgeX1 - 5.f, 1290.f, 860.f, LedgeX1 + 62.f, 1410.f, E7Ledge - 1.f, FColor::White);
        FChuckClimbable C; C.Foot = DesertWorld({LedgeX1 + 62.f + 31.f, 1350.f, E7G}); C.TopZ = DesertWorld({0, 0, E7Ledge}).Z; C.Out = Fwd; C.HalfWidth = 55.f; C.Lip = DesertWorld({LedgeX1 + 62.f, 1350.f, E7Ledge}); AddChuckClimbable(C); ++E7Climbs;
    }

    // ---- 5. Waterdeep: a shop over the fourth tear, plaster and black timber, its awning toward the ledge, its flat roof between two gables, a stair down behind
    {
        const FColor Plaster = DK(DPaint, .50f, .42f, .30f), Beam(66, 50, 38, 232), Glass(30, 27, 20, 255);
        const float Y0 = 1100.f, Y1 = 2700.f, Ya = 1400.f, Yb = 2300.f; Block(Street, ShopX0, Y0, 520.f, ShopX1, Y1, E7Roof - 10.f, Plaster); Block(Wood, ShopX0 - 6.f, Ya, E7Roof - 10.f, ShopX1 + 6.f, Yb, E7Roof, Plank);
        for (const FVector2D& Q : {FVector2D(Y0, Ya), FVector2D(Yb, Y1)})
        {
            Block(Street, ShopX0, Q.X, E7Roof - 10.f, ShopX1, Q.Y, 1900.f, Plaster); const float M = (Q.X + Q.Y) * .5f, H = 1900.f, Hr = 2240.f, Ov = 34.f;   // its gable end to the street, the ridge running back
            for (const float Sd : {-1.f, 1.f}) { const float E = Sd < 0 ? Q.X - Ov : Q.Y + Ov, Dz = 80.f; const FVector N = FVector(0, Sd * (Hr - H + Dz), FMath::Abs(E - M)).GetSafeNormal(); Stone.Face({ShopX0 - Ov, M, Hr}, {ShopX1 + Ov, M, Hr}, {ShopX1 + Ov, E, H - Dz}, {ShopX0 - Ov, E, H - Dz}, N, Slates); Stone.Face({ShopX0 - Ov, M, Hr - 14.f}, {ShopX1 + Ov, M, Hr - 14.f}, {ShopX1 + Ov, E, H - Dz - 14.f}, {ShopX0 - Ov, E, H - Dz - 14.f}, -N, FColor(110, 90, 70, 232)); }
            for (const float X : {ShopX0, ShopX1}) Street.Face({X, Q.X, H}, {X, Q.Y, H}, {X, M, Hr - 14.f}, {X, M, Hr - 14.f}, X == ShopX0 ? -Fwd : Fwd, Plaster);
        }
        auto Post = [&](float Y, float Z0, float Z1) { Block(Paint, ShopX0 - 5.f, Y - 11.f, Z0, ShopX0, Y + 11.f, Z1, FColor(38, 27, 20, 255)); }; auto Rail = [&](float Ya_, float Yb_, float Z) { Block(Paint, ShopX0 - 6.f, Ya_, Z - 11.f, ShopX0, Yb_, Z + 11.f, FColor(38, 27, 20, 255)); };
        for (float Y = Y0 + 11.f; Y <= Y1; Y += 143.4f) Post(Y, E7G, Y < Ya || Y > Yb ? 1900.f : E7Roof - 10.f); Rail(Y0, Y1, 1190.f); Rail(Y0, Y1, E7Roof - 24.f); Rail(Y0, Ya, 1720.f); Rail(Yb, Y1, 1720.f);
        auto Pane = [&](float A, float B, float Z0, float Z1)   // leaded glass in a timber frame
        {
            const FColor Fr(58, 40, 28, 255), Lead(12, 12, 13, 255); Block(Paint, ShopX0 - 2.f, A, Z0, ShopX0 - .5f, B, Z1, Glass);
            for (const float Z : {Z0, Z1}) Block(Paint, ShopX0 - 7.f, A - 5.f, Z - 5.f, ShopX0, B + 5.f, Z + 5.f, Fr); for (const float Y : {A, B}) Block(Paint, ShopX0 - 6.5f, Y - 4.f, Z0, ShopX0, Y + 4.f, Z1, Fr);
            const int32 Nc = FMath::Max(3, FMath::RoundToInt((B - A) / 19.f)), Nr = FMath::RoundToInt((Z1 - Z0) / 24.f); for (int32 K = 1; K < Nc; ++K) { const float Y = FMath::Lerp(A, B, float(K) / Nc); Block(Paint, ShopX0 - 3.f, Y - .7f, Z0, ShopX0 - 1.f, Y + .7f, Z1, Lead); } for (int32 K = 1; K < Nr; ++K) { const float Z = FMath::Lerp(Z0, Z1, float(K) / Nr); Block(Paint, ShopX0 - 3.f, A, Z - .7f, ShopX0 - 1.f, B, Z + .7f, Lead); }
        };
        for (const float Y : {1180.f, 1326.f, 2340.f, 2486.f, 2610.f}) for (const float Z : {1250.f, 1560.f}) Pane(Y, Y + 76.f, Z, Z + 118.f);
        Block(Paint, ShopX0 - 4.f, 1650.f, E7G, ShopX0 - .5f, 1760.f, 1118.f, FColor(70, 46, 30, 255)); for (const FVector2D& Q : {FVector2D(1240.f, 1560.f), FVector2D(1850.f, 2200.f)}) Pane(Q.X, Q.Y, 960.f, 1110.f);
        for (const float Y : {Ya, Yb - 14.f}) Block(Wood, ShopX0, Y, E7Roof, ShopX1, Y + 14.f, E7Roof + 44.f, Beam); Block(Wood, ShopX1 - 14.f, Ya, E7Roof, ShopX1, AwnY0, E7Roof + 44.f, Beam); Block(Wood, ShopX1 - 14.f, AwnY1, E7Roof, ShopX1, Yb, E7Roof + 44.f, Beam);
        for (const float Y : {AwnY0 + 6.f, AwnY1 - 6.f}) { Block(Paint, AwnX0 + 4.f, Y - 4.f, E7G - 10.f, AwnX0 + 12.f, Y + 4.f, E7Awn - 24.f, FColor(38, 27, 20, 255)); Rope({AwnX0 + 8.f, Y, E7Awn - 24.f}, {ShopX0 - 4.f, Y, E7Awn + 14.f}, 2.2f); }
        // the stair: treads for the eye, a slope under his feet (he takes 4 cm at a step)
        const int32 Ns = 34; for (int32 K = 0; K < Ns; ++K) { const float X = ShopX1 + (StairX1 - ShopX1) * K / Ns, Z = E7Roof - (E7Roof - E7G) * (K + 1) / Ns; Block(Paint, X, AwnY0, K < Ns - 8 ? Z - 60.f : 860.f, X + (StairX1 - ShopX1) / Ns, AwnY1, Z + 6.f, K % 2 ? FColor(126, 118, 104, 255) : FColor(134, 126, 112, 255)); }
        Ghost.Face({ShopX1 - 4.f, AwnY0, E7Roof}, {ShopX1 - 4.f, AwnY1, E7Roof}, {StairX1, AwnY1, E7G - 4.f}, {StairX1, AwnY0, E7G - 4.f}, FVector(E7Roof - E7G, 0, StairX1 - ShopX1).GetSafeNormal(), FColor::White);
        for (const float Y : {AwnY0 - 16.f, AwnY1}) for (int32 K = 0; K < 10; ++K) { const float X = ShopX1 + (StairX1 - ShopX1) * K * .1f, Z = E7Roof - (E7Roof - E7G) * K * .1f; Block(Stone, X, Y, 800.f, X + (StairX1 - ShopX1) * .1f, Y + 16.f, Z + 14.f, Ashlar); }
        // the awning: striped canvas, bellied, scalloped at its lip; TickEast7 throws him off it
        const int32 Nu = 28, Nv = 20; FMapSurf Aw; auto At = [&](float U, float V) { return FVector(FMath::Lerp(AwnX0, ShopX0 - 2.f, U), FMath::Lerp(AwnY0, AwnY1, V), E7Awn - 20.f + 34.f * U - 9.f * FMath::Sin(U * PI) * (.6f + .4f * FMath::Sin(V * PI * 5.f)) - E7Awn); };
        for (int32 F = 0; F < 2; ++F) { const int32 Base = Aw.V.Num(); for (int32 J = 0; J <= Nv; ++J) for (int32 I = 0; I <= Nu; ++I) { const float U = float(I) / Nu, V = float(J) / Nv; const FVector N = FVector::CrossProduct(At(U + .01f, V) - At(U - .01f, V), At(U, V + .01f) - At(U, V - .01f)).GetSafeNormal() * (F ? -1.f : 1.f); Aw.Vert(At(U, V) + N * .3f, N, {U, V}, FColor::White); }
            for (int32 J = 0; J < Nv; ++J) for (int32 I = 0; I < Nu; ++I) { const int32 K[4] = {Base + J * (Nu + 1) + I, Base + J * (Nu + 1) + I + 1, Base + (J + 1) * (Nu + 1) + I + 1, Base + (J + 1) * (Nu + 1) + I}; const FColor C = (J / 2) % 2 ? FColor(146, 34, 30, 255) : FColor(206, 192, 160, 255); int32 Q[4]; for (int32 M = 0; M < 4; ++M) Q[M] = Aw.Vert(FVector(Aw.V[K[M]]), FVector(Aw.N[K[M]]), {0, 0}, C); Aw.TriFacing(Q[0], Q[1], Q[2], Aw.N[Q[0]]); Aw.TriFacing(Q[0], Q[2], Q[3], Aw.N[Q[0]]); } }
        for (int32 K = 0; K < 10; ++K) { const float A = FMath::Lerp(AwnY0, AwnY1, K / 10.f), B = FMath::Lerp(AwnY0, AwnY1, (K + 1) / 10.f); const FColor C = K % 2 ? FColor(146, 34, 30, 255) : FColor(206, 192, 160, 255); for (const float Sd : {-1.f, 1.f}) { Aw.Face({AwnX0, A, -20.f}, {AwnX0, B, -20.f}, {AwnX0, B, -40.f}, {AwnX0, A, -40.f}, Fwd * Sd, C); Aw.Face({AwnX0, A, -40.f}, {AwnX0, B, -40.f}, {AwnX0, (A + B) * .5f, -50.f}, {AwnX0, (A + B) * .5f, -50.f}, Fwd * Sd, C); } }
        E7Awning = Emit(TEXT("E7Awning"), Aw, TEXT("M_DesertPaint"), false, true); if (E7Awning) E7Awning->SetRelativeLocation(FVector(0, 0, E7Awn));
        E7FlapSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_StormFlap_00.SFX_StormFlap_00")); if (!E7FlapSound) ++Missing;
        Lamp({ShopX0 - 40.f, 1500.f, 1170.f}, FLinearColor(1.f, .66f, .34f), 9.f, 500.f);
    }

    // ---- the side branches. Hell: pools of lava ringed in basalt, its columns along the south edge
    for (const FVector4f& P : Pools7)
    {
        const int32 Mid = Lava.Vert({P.X, P.Y, E7G - 26.f}, Up, FVector2D(0.f, 0.f), FColor(0, 65, 0)); TArray<int32> Rg; for (int32 K = 0; K < 28; ++K) { const float A = UE_TWO_PI * K / 28; const FVector Q(P.X + FMath::Cos(A) * P.Z * 1.25f, P.Y + FMath::Sin(A) * P.W * 1.25f, E7G - 26.f); Rg.Add(Lava.Vert(Q, Up, FVector2D(Q.X - P.X, Q.Y - P.Y) / 400.f, FColor(0, 65, 0))); }
        for (int32 K = 0; K < 28; ++K) Lava.TriFacing(Mid, Rg[K], Rg[(K + 1) % 28], Up); Lamp({P.X, P.Y, E7G + 90.f}, FLinearColor(1.f, .32f, .08f), 60.f, 900.f);
    }
    auto Column = [&](float X, float Y, float Z, float Rad, float Hgt, const FColor& C) { const FVector2D Prof[] = {{0, 0}, {Rad - 8.f, 0}, {Rad, -8.f}, {Rad * 1.02f, -Hgt}}; Basalt.Lathe(FVector(X, Y, Z), Prof, 6 + int32(Rad) % 2, C); };
    for (int32 K = 0; K < 190; ++K)
    {
        const float X = R.FRandRange(140900.f, 143100.f), Y = R.FRandRange(E7Y0 + 60.f, 400.f); if (World7(X, Y) != WHell || !OnGround7(X, Y)) continue; const float P = PoolIn7(X, Y), Edge = S01(-2300.f, E7Y0, Y); if (P > -70.f || (P < -190.f && R.FRand() > .16f + .8f * Edge)) continue;
        const float H = P > -190.f ? R.FRandRange(14.f, 52.f) : R.FRandRange(60.f, 260.f) + 700.f * Edge * R.FRand(); Column(X, Y, E7G + H, R.FRandRange(32.f, 74.f) * (1.f + Edge), H + 400.f, R.FRand() < .5f ? FColor(154, 86, 20) : FColor(38, 135, 95)); ++E7Props;
    }
    // the castle's corner: a length of its wall with merlons, a round tower at its end
    {
        const float Yw = 6350.f, X0 = 143900.f, X1 = 145900.f; Block(Stone, X0, Yw, 860.f, X1, Yw + 150.f, 1420.f, Ashlar); for (float X = X0; X < X1 - 60.f; X += 150.f) Block(Stone, X, Yw - 8.f, 1420.f, X + 84.f, Yw + 34.f, 1506.f, Ashlar);
        const FVector2D Prof[] = {{0.f, 960.f}, {205.f, 960.f}, {205.f, 880.f}, {180.f, 850.f}, {176.f, 0.f}, {200.f, -60.f}}; Stone.Lathe(FVector(X0, Yw + 75.f, E7G), Prof, 24, Ashlar); const FVector2D Cone[] = {{0.f, 1420.f}, {236.f, 940.f}}; Stone.Lathe(FVector(X0, Yw + 75.f, E7G), Cone, 24, Slates);
        for (int32 K = 0; K < 9; ++K) { const float X = R.FRandRange(144100.f, 145800.f), Y = R.FRandRange(3800.f, 6200.f), S = R.FRandRange(18.f, 42.f); if (World7(X, Y) == WCastle && OnGround7(X, Y)) Stone.Box(FVector(X, Y, E7Z(X, Y) + S * .4f), FVector(S * 1.6f, S, S * .8f), R.FRandRange(0.f, 90.f), Ashlar); }
        E7Props += 2;
    }
    // the desert's ruin, half under its sand, in the north-west
    for (int32 K = 0; K < 11; ++K)
    {
        const float A = K * .61f, X = 138150.f + 760.f * FMath::Cos(A), Y = 4900.f + 620.f * FMath::Sin(A); if (!OnGround7(X, Y) || World7(X, Y) != WSand || K % 4 == 3) continue; const float Z = E7Z(X, Y) - 40.f, H = R.FRandRange(120.f, 460.f);
        const FVector2D Prof[] = {{0.f, H}, {39.f, H}, {42.f, H * .5f}, {44.f, 60.f}, {54.f, 40.f}, {56.f, 0.f}}; Crust.Lathe(FVector(X, Y, Z), Prof, 16, FColor(240, 214, 176, 255)); Block(Ghost, X - 38.f, Y - 38.f, Z, X + 38.f, Y + 38.f, Z + H, FColor::White); ++E7Props;
    }
    // ice heaved up through the snow in the north-east
    for (int32 K = 0; K < 60; ++K)
    {
        const float X = R.FRandRange(147700.f, 153300.f), Y = R.FRandRange(3900.f, E7Y1 - 150.f); if (World7(X, Y) != WFrost || !OnGround7(X, Y)) continue; const float H = R.FRandRange(40.f, 150.f);
        for (int32 J = 0; J < 3; ++J) { const int32 B = Ice.V.Num(); const FVector C(X + R.FRandRange(-60.f, 60.f), Y + R.FRandRange(-60.f, 60.f), E7Z(X, Y)); const float Hj = H * R.FRandRange(.45f, 1.f), Wj = R.FRandRange(.5f, 1.1f); const FVector2D Prof[] = {{0.f, Hj}, {Hj * .3f * Wj, Hj * R.FRandRange(.8f, .95f)}, {Hj * .44f * Wj, 0.f}, {Hj * .5f * Wj, -50.f}}; Ice.Lathe(C, Prof, 5 + J, J ? FColor(205, 225, 235, 255) : FColor::White, R.FRandRange(.35f, .8f)); const FQuat Q(FRotator(R.FRandRange(-24.f, 24.f), R.FRandRange(0.f, 180.f), R.FRandRange(-20.f, 20.f))); for (int32 V = B; V < Ice.V.Num(); ++V) { Ice.V[V] = C + Q.RotateVector(Ice.V[V] - C); Ice.N[V] = Q.RotateVector(Ice.N[V]); } } ++E7Props;
    }
    // the Feywild's caps, glowing a little
    {
        const TCHAR* Names[] = {TEXT("/Game/Art/Feywild/SM_FeyCapAmber.SM_FeyCapAmber"), TEXT("/Game/Art/Feywild/SM_FeyCapBlue.SM_FeyCapBlue"), TEXT("/Game/Art/Feywild/SM_FeyCapViolet.SM_FeyCapViolet"), TEXT("/Game/Art/Feywild/SM_FeyFoxglove.SM_FeyFoxglove"), TEXT("/Game/Art/Feywild/SM_FeyBroadLeaf.SM_FeyBroadLeaf")}; UInstancedStaticMeshComponent* C[5]; float Tall[5];
        for (int32 K = 0; K < 5; ++K) { C[K] = Ism(Names[K], false, 9000.f); Tall[K] = C[K] ? FMath::Max(1.f, float(C[K]->GetStaticMesh()->GetBoundingBox().GetSize().Z)) : 1.f; }
        for (int32 K = 0; K < 210; ++K)
        {
            const float X = R.FRandRange(E7X0, 139400.f), Y = R.FRandRange(E7Y0 + 100.f, 3400.f); if (World7(X, Y) != WFey || !OnGround7(X, Y) || FMath::Abs(Y - E4Lane) < 230.f) continue; const int32 T = K % 7 < 3 ? K % 3 : 3 + K % 2; float H = T < 3 ? R.FRandRange(40.f, 210.f) : R.FRandRange(30.f, 90.f); if (T < 3 && FMath::Abs(Y - E4Lane) < 400.f) H = FMath::Min(H, 66.f);   // (12-27: the large ones are solid, and stand clear of the way)
            Put(C[T], FVector(X, Y, E7Z(X, Y) - 5.f), H / Tall[T], FRotator(0, R.FRandRange(0.f, 360.f), 0)); if (T < 3 && H > 165.f) Lamp({X, Y, E7G + H * .7f}, T == 0 ? FLinearColor(1.f, .62f, .25f) : T == 1 ? FLinearColor(.3f, .7f, 1.f) : FLinearColor(.7f, .35f, 1.f), 6.f, 380.f); ++E7Plants;
        }
    }

    auto Tag = [](UProceduralMeshComponent* M, std::initializer_list<const TCHAR*> T) { if (M) for (const TCHAR* N : T) M->ComponentTags.Add(N); };
    // the city's streets, here where it never rains
    auto Dry = [this](UProceduralMeshComponent* M, float Dim) { if (UMaterialInterface* Mat = M ? M->GetMaterial(0) : nullptr) { auto* Mid = UMaterialInstanceDynamic::Create(Mat, this); Mid->SetScalarParameterValue(TEXT("Wet"), .06f); Mid->SetScalarParameterValue(TEXT("RainK"), 0.f); Mid->SetScalarParameterValue(TEXT("Puddles"), 0.f); Mid->SetScalarParameterValue(TEXT("Dim"), Dim); M->SetMaterial(0, Mid); if (M->GetNumSections() > 1) M->SetMaterial(1, Mid); } };
    Tag(Emit(TEXT("E7Snow"), G[WFrost], TEXT("M_DesertSnow"), true, false), {TEXT("Sand"), TEXT("Snow")}); Tag(Emit(TEXT("E7Sand"), G[WSand], TEXT("M_DesertWindSand"), true, true), {TEXT("Sand")});
    Emit(TEXT("E7Fey"), G[WFey], TEXT("/Game/Art/Feywild/M_FeyGround.M_FeyGround"), true, true); Dry(Emit(TEXT("E7Road"), G[WCity], TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"), true, true), 1.9f); Emit(TEXT("E7Hell"), G[WHell], TEXT("/Game/Art/Phlegethos/M_PhlegBasalt.M_PhlegBasalt"), true, true);
    Emit(TEXT("E7Deck"), G[WShip], TEXT("M_DesertCourt"), true, true); Emit(TEXT("E7Yard"), G[WCastle], TEXT("M_DesertCourt"), true, true); Emit(TEXT("E7Jungle"), G[WChult], TEXT("/Game/Art/Cutscenes/FallToChult/M_FallGround.M_FallGround"), true, true); Dry(Emit(TEXT("E7Setts"), G[WHarbour], TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"), true, true), 1.4f);
    Emit(TEXT("E7Crust"), Crust, TEXT("M_DesertWeatheredRock"), false, true); Emit(TEXT("E7Astral"), Sea, TEXT("M_DesertAstral"), false, false);   /* (12-25: E8's Sea, one with it) */ Emit(TEXT("E7Clods"), Earth, TEXT("/Game/Art/Feywild/M_FeyGround.M_FeyGround"), false, true);
    Emit(TEXT("E7Roots"), Roots, TEXT("/Game/Art/Feywild/M_FeyRoot.M_FeyRoot"), false, true); Emit(TEXT("E7Hedges"), Hedges, TEXT("/Game/Art/Feywild/M_FeyHedge.M_FeyHedge"), false, true); Dry(Emit(TEXT("E7Street"), Street, TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"), true, true), 1.f);
    Emit(TEXT("E7Wood"), Wood, TEXT("M_DesertCourt"), true, true); Emit(TEXT("E7Stone"), Stone, TEXT("M_DesertCourt"), true, true); Emit(TEXT("E7Paint"), Paint, TEXT("M_DesertPaint"), false, true); Emit(TEXT("E7Lava"), Lava, TEXT("/Game/Art/Phlegethos/M_PhlegLava.M_PhlegLava"), false, false);
    Emit(TEXT("E7Basalt"), Basalt, TEXT("/Game/Art/Phlegethos/M_PhlegBasalt.M_PhlegBasalt"), true, true); Emit(TEXT("E7Ice"), Ice, TEXT("M_DesertFrost"), true, true); Emit(TEXT("E7Sail"), Cloth, TEXT("M_DesertSail"), false, true); Emit(TEXT("E7Vines"), Vines, TEXT("M_DesertPaint"), false, true);
    Emit(TEXT("E7Bark"), Bark, TEXT("/Game/Art/ChultNature/M_ChultIslandBark.M_ChultIslandBark"), false, true); Emit(TEXT("E7Cliff"), Cliff, TEXT("/Game/Art/ChultTerrain/M_ChultCliff.M_ChultCliff"), false, true);
    { FMapSurf Rp; Rp.V = Ropes.V; Rp.N = Ropes.N; Rp.T = Ropes.T; Rp.UV = Ropes.UV; Rp.Tan = Ropes.Tan; Rp.C.Init(FColor::White, Ropes.V.Num()); Emit(TEXT("E7Rigging"), Rp, TEXT("/Game/Art/Materials/M_Rope.M_Rope"), false, true); }
    if (auto* M = Emit(TEXT("E7Ghost"), Ghost, TEXT("M_DesertCourt"), true, false)) M->SetVisibility(false);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E7_BUILT hops=%d climbs=%d grips=%d trees=%d plants=%d props=%d"), E7Hops, E7Climbs, E7Grips, E7Trees, E7Plants, E7Props);
}

// six kinds of creature, each kept to its own world's ground
void ADesertSetting::WakeEast7()
{
    E7Life = 0; UWorld* World = GetWorld(); auto Feet = [](float X, float Y) { return DesertWorld(FVector(X, Y, E7Z(X, Y))); };
    auto Stand = [&](int32 Kind, float X, float Y, float Yaw, const FBox2D& Leash, bool bLying, const TCHAR* Space) { FTempleSkeletonPost P; P.Kind = Kind; P.Space = Space; P.bDormant = bLying; P.Feet = Feet(X, Y); P.Yaw = Yaw; P.Leash = Leash; return P; };
    auto Add = [&](const FTempleSkeletonPost& P) { if (ATempleSkeleton* S = ATempleSkeleton::SpawnAt(World, P)) { Life.Add(S); ++E7Life; } };
    const FBox2D Ruin(FVector2D(137300, 3900), FVector2D(139050, 6500)), Fey(FVector2D(137300, -2200), FVector2D(138900, 300)), Yard(FVector2D(144050, 3900), FVector2D(145650, 6150));
    Add(Stand(5, 138100.f, 4700.f, 200.f, Ruin, true, TEXT("desert_e7_ruin"))); Add(Stand(4, 138250.f, 6000.f, -90.f, Ruin, false, TEXT("desert_e7_orc"))); Add(Stand(6, 138100.f, -1000.f, 60.f, Fey, false, TEXT("desert_e7_fey")));
    { FTempleSkeletonPost P = Stand(7, 144400.f, 4400.f, 0.f, Yard, false, TEXT("desert_e7_court")); for (const FVector2D& Q : {FVector2D(144400, 4400), FVector2D(145350, 4400), FVector2D(145350, 5900), FVector2D(144400, 5900)}) P.Route.Add(Feet(Q.X, Q.Y)); Add(P); }
    { FTempleSnakePost P; P.bDesert = true; P.bWander = true; P.Feet = Feet(148200.f, -1300.f); P.Yaw = 90.f; P.Leash = FBox2D(FVector2D(147800, -1700), FVector2D(148600, -900)); if (ATempleSnake* S = ATempleSnake::SpawnAt(World, P)) { Life.Add(S); ++E7Life; } }
    {
        FActorSpawnParameters Sp; Sp.Owner = this; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; APhlegSpinedDevil::FPerch P; P.Seat = DesertWorld({141900.f, -1750.f, E7Z(141900.f, -1750.f) + 2.f}); P.Yaw = 90.f; P.Aim = DesertWorld({141900.f, -300.f, 935.f}); P.Delay = 1.f;
        if (auto* D = World->SpawnActor<APhlegSpinedDevil>(P.Seat, FRotator(0, P.Yaw, 0), Sp)) { D->Init(P); Life.Add(D); ++E7Life; }
    }
    // what the side branches are worth: a sack in each of three
    for (const FVector& Q : {FVector(138450.f, 5450.f, 71), FVector(145500.f, 6100.f, 72), FVector(151700.f, -2300.f, 73)}) if (ADesertSack* S = ADesertSack::Spawn(World, Feet(Q.X, Q.Y) - FVector(0, 0, 3.f), Q.Z * 40.f, int32(Q.Z), 1)) Life.Add(S);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E7_LIFE creatures=%d"), E7Life);
}

// the awning's throw (TickEast3's, for a sheet of canvas)
void ADesertSetting::TickEast7(float Dt)
{
    if (!E7Awning) return;
    if (E7Squash > 0.f) { E7Squash = FMath::Max(0.f, E7Squash - Dt * 2.f); E7Awning->SetRelativeLocation(FVector(0, 0, E7Awn - 26.f * E7Squash * FMath::Sin(E7Squash * 11.f))); }
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); if (!Chuck) return;
    const FVector L = DesertLocal(Chuck->GetActorLocation()); const float Feet = L.Z - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Prev = E7PrevFeet; const bool bMoved = FVector::DistSquared(L, E7PrevAt) > 400.f * 400.f; E7PrevFeet = Feet; E7PrevAt = L;
    const float Vz = static_cast<float>(Chuck->GetVelocity().Z); if (bMoved || Vz > 0.f || !Chuck->GetCharacterMovement()->IsFalling()) return;
    if (L.X < AwnX0 - 12.f || L.X > ShopX0 || L.Y < AwnY0 - 12.f || L.Y > AwnY1 + 12.f || Prev < E7Awn - 4.f || Feet > E7Awn + 1.f) return;
    const FVector Was = Chuck->GetActorLocation(); Chuck->SetActorLocation(Was + FVector(0, 0, E7Awn + 1.f - Feet), false, nullptr, ETeleportType::TeleportPhysics);
    const float Fall = FMath::Max(-Vz, 0.f), Went = Chuck->AwningBounce(Fall); if (Went <= 0.f) { Chuck->SetActorLocation(Was, false, nullptr, ETeleportType::TeleportPhysics); return; }
    E7PrevFeet = E7Awn + 1.f; ++E7Bounces; E7Squash = 1.f; if (E7FlapSound) ChuckSfx::Burst(this, E7FlapSound, DesertWorld({148790.f, L.Y, E7Awn}), FMath::Clamp(.35f + Fall / 1400.f, .35f, .9f), FMath::FRandRange(.85f, 1.f));
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E7_BOUNCE fall=%.0f up=%.0f at=%s"), Fall, Went, *L.ToCompactString());
}
