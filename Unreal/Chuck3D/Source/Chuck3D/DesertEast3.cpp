// The Collided Desert, E3: the Feywild mass (Claude, 2026-12-19; docs/regions/COLLIDED-DESERT.md, docs/regions/DESERT-OVERNIGHT.md).
// The 2D game's desert_east_3 (Tools/make_desert_east_data.py, DesertEastData.h), 40 m east of E2 behind a rock band and a gate
// canyon: a mass of the Feywild shoved into the dunes, its mossy turf over the sand, its grove oaks, ferns, foxgloves and glowing caps,
// glow pools, pollen beds and redcaps; the hub's kind of ruins at both ends; the desert surviving as a strip north and a wider way
// south. The approved plan's parkour: the mass was torn apart when the worlds collided, and a rift of Astral runs through it from rim
// to rim. Clods of its sod still hang in the rift on their own roots; he hops across them, and a giant amber cap growing out of the
// last one throws him up onto a butte of the desert's rock standing in the rift, from which he drops to the far bank.
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "DesertEastData.h"
#include "FeyMesh.h"
#include "FeySpores.h"
#include "TempleSkeleton.h"
#include "ChultTempleInterior.h"
#include "ChuckCharacter.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"

using namespace DesertEastData;

namespace
{
    constexpr float E3Half = 34.65f;   // his capsule's half height
    void E3Stone(FMapSurf& S, const FVector& At, const FVector& Rad, float Seed, const FColor& Col)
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
    /** A ragged ring's radius at an angle: R, Lumps its unevenness. */
    float RingR(float A, float R, float Seed, float Lumps) { return R * (1.f + Lumps * (Desert::Noise(FMath::Cos(A) * 1.7f + Seed, FMath::Sin(A) * 1.7f + Seed * .3f) - .5f) * 2.f); }
}

// ---------------------------------------------------------------- building it
void ADesertSetting::BuildEast3()
{
    FRandomStream R(20261219);
    const float Xa = E3X0 - Tile, Xb = E3X0 + E3W * Tile, Ya = E3Y0 - E3H * Tile, Yb = E3Y0 + Tile;
    // the torn edges of its scars and of the rift, which runs on under the rims north and south (the crusts kept short: it stays open)
    { const int32 Before = TornEdges; BuildTorn(Xa, Xb, Ya - 3200.f, Yb + 3200.f, TEXT("DesertE3"), 150.f); E3Torn = TornEdges - Before; }
    auto G = [](float X, float Y) { return Desert::SandZ(X, Y); };
    auto Normal = [&](float X, float Y) { constexpr float E = 50.f; return FVector(G(X - E, Y) - G(X + E, Y), G(X, Y - E) - G(X, Y + E), 2.f * E).GetSafeNormal(); };
    auto Ism = [&](const TCHAR* Path, bool bCollide, float Cull, const TCHAR* Override = nullptr) -> UInstancedStaticMeshComponent*
    {
        UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, Path); if (!SM) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), Path); return nullptr; }
        auto* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetStaticMesh(SM); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); if (Cull > 0.f) C->SetCullDistances(0, Cull);
        if (Override) if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, Override)) for (int32 K = 0; K < SM->GetStaticMaterials().Num(); ++K) C->SetMaterial(K, Mat);
        C->RegisterComponent(); return C;
    };
    // he comes in through the gate at Y 1800 and goes on east along it: the way is kept clear of trees and walls
    auto OnWay = [](float X, float Y) { return FMath::Abs(Y - Desert::RiftY) < 360.f && X > E3X0 - 2000.f && X < E3X0 + E3W * Tile; };

    // ---- the Feywild's floor: its own mossy turf over the sand where its cells are, the edge sinking raggedly under the sand; damp
    // round the glow pools, the moss thickest on its dense growth
    {
        FMapSurf S; constexpr float Step = 100.f; const int32 Nx = FMath::CeilToInt((Xb - Xa) / Step), Ny = FMath::CeilToInt((Yb - Ya) / Step);
        TArray<int32> Idx; Idx.Init(-1, (Nx + 1) * (Ny + 1));
        for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I)
        {
            const float X = Xa + I * Step, Y = Ya + J * Step, Fy = Desert::Fey(X, Y); if (Fy < .02f || Desert::Tear(X, Y) > .45f) continue;
            const float Edge = Fy + .25f * (Desert::Noise(X / 260.f + 6.f, Y / 260.f) - .5f);
            const char Ch = Desert::E3Tile(X, Y);
            const uint8 Moss = uint8(FMath::Clamp(110.f + 120.f * Desert::Noise(X / 500.f, Y / 500.f + 3.f) + (Ch == 'H' ? 70.f : 0.f), 0.f, 255.f));
            const uint8 Damp = uint8(255.f * FMath::SmoothStep(.05f, .45f, Desert::GlowPool(X, Y)));
            Idx[J * (Nx + 1) + I] = S.Vert(FVector(X, Y, G(X, Y) + FMath::Lerp(-14.f, 3.f, FMath::SmoothStep(.1f, .35f, Edge))), Normal(X, Y), FVector2D(X, Y) / 420.f, FColor(0, Moss, Damp, 255));
        }
        for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
        {
            const int32 A = Idx[J * (Nx + 1) + I], B = Idx[J * (Nx + 1) + I + 1], C = Idx[(J + 1) * (Nx + 1) + I + 1], D = Idx[(J + 1) * (Nx + 1) + I];
            if (A < 0 || B < 0 || C < 0 || D < 0) continue;
            S.TriFacing(A, B, C, FVector::UpVector); S.TriFacing(A, C, D, FVector::UpVector);
        }
        Emit(TEXT("DesertE3FeyFloor"), S, TEXT("/Game/Art/Feywild/M_FeyGround.M_FeyGround"), false, true);
    }
    // ---- the glow pools: still water in their hollows, each lit from within (teal and violet by turns)
    {
        FMapSurf S; constexpr float Step = 60.f; const int32 Nx = FMath::CeilToInt((Xb - Xa) / Step), Ny = FMath::CeilToInt((Yb - Ya) / Step);
        TArray<int32> Idx; Idx.Init(-1, (Nx + 1) * (Ny + 1));
        for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I)
        {
            const float X = Xa + I * Step, Y = Ya + J * Step, Gp = Desert::GlowPool(X, Y); if (Gp < .3f) continue;
            Idx[J * (Nx + 1) + I] = S.Vert(FVector(X, Y, G(X, Y) + 55.f * FMath::SmoothStep(.15f, .7f, Gp) - 30.f), FVector::UpVector, FVector2D(X / 300.f, Y / 300.f), FColor::White);
        }
        for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
        {
            const int32 A = Idx[J * (Nx + 1) + I], B = Idx[J * (Nx + 1) + I + 1], C = Idx[(J + 1) * (Nx + 1) + I + 1], D = Idx[(J + 1) * (Nx + 1) + I];
            if (A < 0 || B < 0 || C < 0 || D < 0) continue;
            S.TriFacing(A, B, C, FVector::UpVector); S.TriFacing(A, C, D, FVector::UpVector);
        }
        Emit(TEXT("DesertE3Pools"), S, TEXT("/Game/Art/Feywild/M_FeyWater.M_FeyWater"), false, false);
        TArray<FVector2D> Lit;
        for (int32 Ro = 0; Ro < E3H; ++Ro) for (int32 Co = 0; Co < E3W; ++Co)
        {
            if (E3Mask[Ro][Co] != 'P') continue;
            ++E3Pools; const FVector2D P(E3X0 + Co * Tile, E3Y0 - Ro * Tile);
            bool bNear = false; for (const FVector2D& Q : Lit) bNear |= FVector2D::Distance(P, Q) < 600.f; if (bNear) continue;
            Lit.Add(P);
            auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent);
            L->SetRelativeLocation(FVector(P.X, P.Y, G(P.X, P.Y) + 60.f));
            L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(18.f); L->SetLightColor(Lit.Num() % 2 ? FLinearColor(.35f, 1.f, .85f) : FLinearColor(.72f, .45f, 1.f));
            L->SetAttenuationRadius(650.f); L->SetSourceRadius(60.f); L->SetCastShadows(false); L->RegisterComponent();
        }
    }
    // ---- the grove's oaks on its growth (the map's own), with their trunks' collision; ferns, broad leaves, foxgloves, celandines and
    // grass over its turf; its shrubs; clusters of glowing caps; the amber giants here and there
    {
        UInstancedStaticMeshComponent* Oak[2] = {Ism(TEXT("/Game/Art/Feywild/SM_FeyOak0.SM_FeyOak0"), false, 0.f), Ism(TEXT("/Game/Art/Feywild/SM_FeyOak1.SM_FeyOak1"), false, 0.f)};
        UInstancedStaticMeshComponent* Trunk[2] = {Ism(TEXT("/Game/Art/Feywild/SM_FeyOak0Collision.SM_FeyOak0Collision"), true, 0.f), Ism(TEXT("/Game/Art/Feywild/SM_FeyOak1Collision.SM_FeyOak1Collision"), true, 0.f)};
        for (UInstancedStaticMeshComponent* T : Trunk) if (T) T->SetHiddenInGame(true);
        for (int32 I = 0; I < E3FeyTreeN; ++I)
        {
            const float X = E3FeyTree[I][0] + R.FRandRange(-70.f, 70.f), Y = E3FeyTree[I][1] + R.FRandRange(-70.f, 70.f);
            if (Desert::Tear(X, Y) > .05f || Desert::RiftIn(X, Y) > -700.f || Desert::EastWalk(X, Y) < 200.f || OnWay(X, Y)) continue;
            const int32 K = R.RandRange(0, 1); const float S = R.FRandRange(.36f, .52f);
            const FTransform T(FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), FVector(X, Y, G(X, Y) - 24.f), FVector(S));
            if (Oak[K]) Oak[K]->AddInstance(T, false); if (Trunk[K]) Trunk[K]->AddInstance(T, false); ++E3Trees;
        }
        const TCHAR* FernMat = TEXT("/Game/Art/Feywild/M_FeyFern.M_FeyFern");
        struct FPlant { UInstancedStaticMeshComponent* C; float S0, S1; };
        TArray<FPlant> Low = {
            {Ism(TEXT("/Game/Art/ChultNature/SM_ChultFern0.SM_ChultFern0"), false, 9000.f, FernMat), 1.f, 1.8f}, {Ism(TEXT("/Game/Art/ChultNature/SM_ChultFern2.SM_ChultFern2"), false, 9000.f, FernMat), 1.f, 1.8f},
            {Ism(TEXT("/Game/Art/Feywild/SM_FeyBroadLeaf.SM_FeyBroadLeaf"), false, 9000.f), .8f, 1.6f}, {Ism(TEXT("/Game/Art/Feywild/SM_FeyCrimsonLeaf.SM_FeyCrimsonLeaf"), false, 9000.f), .8f, 1.5f},
            {Ism(TEXT("/Game/Art/Feywild/SM_FeyFoxglove.SM_FeyFoxglove"), false, 11000.f), .9f, 1.5f}, {Ism(TEXT("/Game/Art/Feywild/SM_FeyCelandine0.SM_FeyCelandine0"), false, 5000.f), 1.6f, 2.6f},
            {Ism(TEXT("/Game/Art/Feywild/SM_FeyCelandine1.SM_FeyCelandine1"), false, 5000.f), 1.6f, 2.6f}, {Ism(TEXT("/Game/Art/Feywild/SM_FeyMoss.SM_FeyMoss"), false, 7000.f), 1.f, 2.f}};
        UInstancedStaticMeshComponent* Grass[2] = {Ism(TEXT("/Game/Art/Feywild/SM_FeyGrass0.SM_FeyGrass0"), false, 5400.f), Ism(TEXT("/Game/Art/Feywild/SM_FeyGrass1.SM_FeyGrass1"), false, 5400.f)};
        auto Sound = [&](float X, float Y) { return Desert::Tear(X, Y) < .2f && Desert::GlowPool(X, Y) < .3f && Desert::Fey(X, Y) > .35f; };
        auto Plant = [&](const FPlant& P, float X, float Y, float Big)
        {
            if (!P.C || !Sound(X, Y)) return;
            P.C->AddInstance(FTransform(FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), FVector(X, Y, G(X, Y) - 3.f), FVector(R.FRandRange(P.S0, P.S1) * Big)), false); ++E3Plants;
        };
        for (int32 Ro = 0; Ro < E3H; ++Ro) for (int32 Co = 0; Co < E3W; ++Co)
        {
            const char Ch = E3Mask[Ro][Co]; if (Ch != 'F' && Ch != 'H') continue;
            const float X0 = E3X0 + Co * Tile, Y0 = E3Y0 - Ro * Tile;
            for (int32 K = 0, N = Ch == 'H' ? 4 : 1; K < N; ++K) Plant(Low[R.RandRange(0, Low.Num() - 1)], X0 + R.FRandRange(-110.f, 110.f), Y0 + R.FRandRange(-110.f, 110.f), 1.f);
            for (int32 K = 0; K < 5; ++K) { const float X = X0 + R.FRandRange(-112.f, 112.f), Y = Y0 + R.FRandRange(-112.f, 112.f); if (Grass[K % 2] && Sound(X, Y)) Grass[K % 2]->AddInstance(FTransform(FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), FVector(X, Y, G(X, Y) - 2.f), FVector(R.FRandRange(2.2f, 3.8f))), false); }
        }
        for (int32 I = 0; I < E3FeyShrubN; ++I) for (int32 K = 0; K < 3; ++K) Plant(Low[R.RandRange(2, 4)], E3FeyShrub[I][0] + R.FRandRange(-70.f, 70.f), E3FeyShrub[I][1] + R.FRandRange(-70.f, 70.f), 1.4f);
        UInstancedStaticMeshComponent* Caps[2] = {Ism(TEXT("/Game/Art/Feywild/SM_FeyCapBlue.SM_FeyCapBlue"), false, 11000.f), Ism(TEXT("/Game/Art/Feywild/SM_FeyCapViolet.SM_FeyCapViolet"), false, 11000.f)};
        UInstancedStaticMeshComponent* Amber = Ism(TEXT("/Game/Art/Feywild/SM_FeyCapAmber.SM_FeyCapAmber"), false, 30000.f);
        for (int32 I = 0; I < E3MushroomN; ++I)
        {
            const float Cx = E3Mushroom[I][0], Cy = E3Mushroom[I][1];
            for (int32 K = 0, N = R.RandRange(4, 8); K < N; ++K)
            {
                const float X = Cx + R.FRandRange(-90.f, 90.f), Y = Cy + R.FRandRange(-90.f, 90.f); UInstancedStaticMeshComponent* C = Caps[K % 2];
                if (!C || Desert::Tear(X, Y) > .2f) continue;
                C->AddInstance(FTransform(FRotator(R.FRandRange(-8.f, 8.f), R.FRandRange(0.f, 360.f), R.FRandRange(-8.f, 8.f)), FVector(X, Y, G(X, Y) - 2.f), FVector(R.FRandRange(.7f, 2.f))), false); ++E3Caps;
            }
            if (I % 4 == 1 && Amber && !OnWay(Cx, Cy) && Desert::RiftIn(Cx, Cy) < -500.f) { Amber->AddInstance(FTransform(FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), FVector(Cx, Cy, G(Cx, Cy) - 6.f), FVector(R.FRandRange(.9f, 1.4f))), false); ++E3Caps; }
        }
        // the bell-flower lamps of the Feywild along the way through, the near ones with a small real light
        if (UInstancedStaticMeshComponent* Bells = Ism(TEXT("/Game/Art/Feywild/SM_FeyBellLamp.SM_FeyBellLamp"), false, 14000.f))
        {
            const float Along[] = {65600.f, 67400.f, 69200.f, 71000.f, 72800.f, 76900.f};
            for (int32 I = 0; I < UE_ARRAY_COUNT(Along); ++I)
            {
                const float X = Along[I], Y = Desert::RiftY + (I % 2 ? 300.f : -300.f); if (Desert::Fey(X, Y) < .3f) continue;
                Bells->AddInstance(FTransform(FRotator(0.f, I % 2 ? -90.f : 90.f, 0.f), FVector(X, Y, G(X, Y) - 2.f), FVector(1.35f)), false);
                if (I % 2) continue;
                auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent);
                L->SetRelativeLocation(FVector(X, Y + (I % 2 ? -95.f : 95.f), G(X, Y) + 145.f));
                L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(22.f); L->SetLightColor(FLinearColor(1.f, .66f, .32f)); L->SetAttenuationRadius(560.f); L->SetSourceRadius(14.f);
                L->SetCastShadows(false); L->RegisterComponent();
            }
        }
    }
    // ---- the pollen beds: spores hanging over them (the Feywild's own, gold)
    if (AFeySpores* Sp = AFeySpores::Get(GetWorld()))
        for (int32 I = 0; I < E3PollenN; ++I)
        {
            const float X = E3Pollen[I][0], Y = E3Pollen[I][1];
            Sp->AddField(this, DesertWorld(FVector(X, Y, G(X, Y))), FVector2D(R.FRandRange(220.f, 320.f), R.FRandRange(220.f, 320.f)), R.FRandRange(0.f, 180.f), FLinearColor(1.f, .82f, .35f)); ++E3PollenBeds;
        }
    // ---- the hub's kind of ruins at both ends, as E2's; the way through them left open
    {
        FMapSurf S; const FColor Dressed(232, 214, 186, 0), Twig(104, 86, 64, 0), Dry(132, 118, 74, 0);
        for (int32 I = 0; I < E3FloorN; ++I)
        {
            const float X = E3Floor[I][0], Y = E3Floor[I][1]; if (Desert::Tear(X, Y) > .2f) continue;
            for (int32 Q = 0; Q < 4; ++Q)
            {
                if (Desert::Noise(X / 300.f + Q, Y / 300.f + 6.f) < .3f) continue;
                const float Qx = X + (Q % 2 ? 56.f : -56.f), Qy = Y + (Q / 2 ? 56.f : -56.f);
                S.Box(FVector(Qx, Qy, G(Qx, Qy) - 2.f), FVector(R.FRandRange(46.f, 53.f), R.FRandRange(46.f, 53.f), 6.f), R.FRandRange(-4.f, 4.f), Dressed);
            }
        }
        for (int32 I = 0; I < E3WallN; ++I)
        {
            const float X = E3Wall[I][0], Y = E3Wall[I][1]; if (OnWay(X, Y)) continue;
            const float H = Desert::Noise(X / 500.f, Y / 500.f + 2.f) < .35f ? R.FRandRange(50.f, 110.f) : R.FRandRange(140.f, 330.f);
            S.Box(FVector(X, Y, G(X, Y) - 30.f + (H + 30.f) * .5f), FVector(112.f, 112.f, (H + 30.f) * .5f) * FVector(R.FRandRange(.7f, 1.f), R.FRandRange(.7f, 1.f), 1.f), 0.f, Dressed); ++E3Walls;
        }
        for (int32 I = 0; I < E3ColumnN; ++I)
        {
            const float X = E3Column[I][0], Y = E3Column[I][1], Ht = R.FRandRange(260.f, 640.f), Rad = 42.f, Z = G(X, Y) - 60.f;
            const FVector2D Prof[] = {FVector2D(Rad * .93f, Ht), FVector2D(Rad, Ht * .6f), FVector2D(Rad * 1.05f, 60.f), FVector2D(Rad * 1.25f, 40.f), FVector2D(Rad * 1.3f, 0.f)};
            S.Lathe(FVector(X, Y, Z), Prof, 16, Dressed); S.Box(FVector(X, Y, Z + Ht + 2.f), FVector(Rad * .9f, Rad * .9f, 3.f), R.FRandRange(0.f, 90.f), Dressed);
        }
        for (int32 I = 0; I < E3FallenN; ++I) { const float X = E3Fallen[I][0], Y = E3Fallen[I][1]; if (!OnWay(X, Y)) S.Box(FVector(X, Y, G(X, Y) + 16.f), FVector(R.FRandRange(110.f, 180.f), 42.f, 40.f), R.FRandRange(0.f, 180.f), Dressed); }
        for (int32 I = 0; I < E3BlockN; ++I)
            for (int32 B = 0; B < 3; ++B)
            {
                const float X = E3Block[I][0] + R.FRandRange(-90.f, 90.f), Y = E3Block[I][1] + R.FRandRange(-90.f, 90.f); const FVector Half(R.FRandRange(35.f, 60.f), R.FRandRange(28.f, 45.f), R.FRandRange(22.f, 34.f));
                if (Desert::Tear(X, Y) < .2f && !OnWay(X, Y)) S.Box(FVector(X, Y, G(X, Y) + Half.Z * .6f), Half, R.FRandRange(0.f, 90.f), Dressed);
            }
        Emit(TEXT("DesertE3Ruins"), S, TEXT("M_DesertRock"), true, true);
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
                if (R.FRand() < .7f) E3Stone(Sc, Tip, FVector(Size * .1f, Size * .1f, Size * .07f), R.FRandRange(0.f, 9.f), Dry);
            }
        };
        for (int32 I = 0; I < E3ScrubN; ++I) { const float X = E3Scrub[I][0], Y = E3Scrub[I][1]; AddTail(X, Y, 34.f); if (Desert::Tear(X, Y) < .2f) Bush(X, Y, R.FRandRange(45.f, 70.f)); }
        for (int32 I = 0; I < E3GrassN; ++I) { const float X = E3Grass[I][0] + R.FRandRange(-80.f, 80.f), Y = E3Grass[I][1] + R.FRandRange(-80.f, 80.f); if (I % 3 == 0 && Desert::Tear(X, Y) < .2f && Desert::Fey(X, Y) < .3f) Bush(X, Y, R.FRandRange(22.f, 38.f)); }
        UProceduralMeshComponent* M = Emit(TEXT("DesertE3Scrub"), Sc, TEXT("M_DesertPaint"), false, true); M->SetCullDistance(16000.f);
    }

    // ---- the redcaps: in the Feywild's own ground, each kept to the turf round its post
    for (int32 I = 0; I < E3RedcapN; ++I)
    {
        FTempleSkeletonPost P; P.Kind = 6; P.Space = TEXT("desert_fey"); P.bDormant = false;
        const float X = E3Redcap[I][0], Y = E3Redcap[I][1];
        P.Feet = DesertWorld(FVector(X, Y, G(X, Y))); P.Yaw = R.FRandRange(0.f, 360.f);
        P.Leash = FBox2D(FVector2D(X - 650.f, Y - 650.f), FVector2D(X + 650.f, Y + 650.f));
        if (ATempleSkeleton* S = ATempleSkeleton::SpawnAt(GetWorld(), P)) { E3RedcapActors.Add(S); ++E3Redcaps; }
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E3 torn=%d trees=%d plants=%d caps=%d pools=%d pollen=%d walls=%d redcaps=%d"), E3Torn, E3Trees, E3Plants, E3Caps, E3Pools, E3PollenBeds, E3Walls, E3Redcaps);
}
