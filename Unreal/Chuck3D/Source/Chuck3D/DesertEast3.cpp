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

    // ---- the crossing. Sod islands hanging in the rift on their roots (70 cm apart: a running hop is about a metre), the last with a
    // giant amber cap growing out of its far side, lower than its sod; past it a butte of the desert's rock stands up out of the deep,
    // 3 m over the banks, against the far bank. A fall from the cap carries him up onto the butte with the jump held.
    {
        const float Xc = Desert::RiftX0, Yr = Desert::RiftY;
        const float Z0 = G(Xc - Desert::RiftHalfW - 260.f, Yr);   // the west bank's top at the crossing
        struct FIsle { float Dx, Dy, R, Dz; };
        const FIsle Isles[] = {{-665.f, 20.f, 95.f, 5.f}, {-410.f, -30.f, 90.f, 12.f}, {-150.f, 25.f, 100.f, 2.f}, {135.f, -10.f, 115.f, -8.f}};
        FMapSurf Sod, Roots;
        for (int32 Ii = 0; Ii < UE_ARRAY_COUNT(Isles); ++Ii)
        {
            const FIsle& Is = Isles[Ii]; const FVector C(Xc + Is.Dx, Yr + Is.Dy, Z0 + Is.Dz); const float Seed = 3.f + Ii * 7.f;
            E3Hops.Add({C, Is.R}); ++E3Islands;
            {   // (2026-12-23) the slick round the clod, hanging off its lip (nothing over the sod: the hops stay clear)
                TArray<FVector> Rim; for (int32 K = 0; K < 16; ++K) { const float A = UE_TWO_PI * K / 16.f, Rr = RingR(A, Is.R, Seed, .07f) * 1.08f; Rim.Add(C + FVector(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, -6.f)); }
                VeilLine(3, Rim, -130.f, true);
            }
            // the sod: a level top with a ragged edge, a lip of turf curling over, the earth beneath it narrowing to a root ball
            constexpr int32 N = 20; const float Depths[] = {0.f, 10.f, 28.f, 60.f, 110.f}, Shrink[] = {1.f, 1.04f, .96f, .72f, .38f};
            TArray<int32> Rings; const int32 Mid = Sod.Vert(C, FVector::UpVector, FVector2D(C.X, C.Y) / 420.f, FColor(0, 200, 0, 255));
            for (int32 Ri = 0; Ri < UE_ARRAY_COUNT(Depths); ++Ri) for (int32 K = 0; K < N; ++K)
            {
                const float A = UE_TWO_PI * K / N, Rr = RingR(A, Is.R, Seed + Ri * .4f, Ri == 0 ? .07f : .14f) * Shrink[Ri];
                const FVector P(C.X + FMath::Cos(A) * Rr, C.Y + FMath::Sin(A) * Rr, C.Z - Depths[Ri] - (Ri == 4 ? 20.f * Desert::Noise(A * 2.f + Seed, Seed) : 0.f));
                const FVector Nn = Ri == 0 ? FVector::UpVector : FVector(FMath::Cos(A), FMath::Sin(A), Ri == 1 ? .4f : -.3f).GetSafeNormal();
                Rings.Add(Sod.Vert(P, Nn, FVector2D(P.X + P.Z * .3f, P.Y + P.Z * .3f) / 420.f, FColor(0, uint8(Ri == 0 ? 220 : Ri == 1 ? 150 : 40), 0, 255)));
            }
            for (int32 K = 0; K < N; ++K) Sod.TriFacing(Mid, Rings[K], Rings[(K + 1) % N], FVector::UpVector);
            for (int32 Ri = 0; Ri + 1 < UE_ARRAY_COUNT(Depths); ++Ri) for (int32 K = 0; K < N; ++K)
            {
                const int32 A = Rings[Ri * N + K], B = Rings[Ri * N + (K + 1) % N], Cc = Rings[(Ri + 1) * N + (K + 1) % N], D = Rings[(Ri + 1) * N + K];
                const FVector Out = ((Sod.V[A] + Sod.V[Cc]) * .5f - FVector(C.X, C.Y, Sod.V[A].Z)).GetSafeNormal();
                Sod.TriFacing(A, B, Cc, Out); Sod.TriFacing(A, Cc, D, Out);
            }
            { const int32 Bot = Sod.Vert(C - FVector(0, 0, 150.f), -FVector::UpVector, FVector2D(C.X, C.Y) / 420.f, FColor(0, 20, 0, 255)); const int32 L = (UE_ARRAY_COUNT(Depths) - 1) * N; for (int32 K = 0; K < N; ++K) Sod.TriFacing(Bot, Rings[L + (K + 1) % N], Rings[L + K], -FVector::UpVector); }
            // its roots: out of the root ball, twisting down into the deep; a few reach out to the rift's walls as if they still held on
            for (int32 K = 0; K < 9; ++K)
            {
                const float A = UE_TWO_PI * K / 9.f + R.FRandRange(-.3f, .3f), Out = Is.R * R.FRandRange(.15f, .5f);
                TArray<FVector> Pts; FVector P(C.X + FMath::Cos(A) * Out, C.Y + FMath::Sin(A) * Out, C.Z - 90.f); Pts.Add(P);
                const float Len = R.FRandRange(500.f, 1400.f); const int32 Seg = 6;
                for (int32 Sg = 1; Sg <= Seg; ++Sg) { P += FVector(FMath::Cos(A) * R.FRandRange(10.f, 60.f) + R.FRandRange(-40.f, 40.f), FMath::Sin(A) * R.FRandRange(10.f, 60.f) + R.FRandRange(-40.f, 40.f), -Len / Seg); Pts.Add(P); }
                Roots.Pipe(Pts, R.FRandRange(7.f, 13.f), 1.2f, 6, 3, FColor(160, 255, 0, 255), R.FRandRange(0.f, 9.f));
            }
            for (int32 Side = 0; Side < 2; ++Side)
            {
                const float Sy = Side ? 1.f : -1.f, WallX = Xc + (Is.Dx < 0.f ? -1.f : 1.f) * 900.f;
                const FVector A0(C.X, C.Y + Sy * Is.R * .6f, C.Z - 70.f), A3(C.X + (WallX - C.X) * .25f, C.Y + Sy * R.FRandRange(600.f, 1100.f), C.Z - R.FRandRange(250.f, 500.f));
                const FVector Pts[] = {A0, FMath::Lerp(A0, A3, .35f) - FVector(0, 0, 60.f), FMath::Lerp(A0, A3, .7f) - FVector(0, 0, 50.f), A3};
                Roots.Pipe(Pts, 9.f, 4.f, 6, 3, FColor(160, 255, 0, 255), R.FRandRange(0.f, 9.f));
            }
        }
        Emit(TEXT("DesertE3Sod"), Sod, TEXT("/Game/Art/Feywild/M_FeyGround.M_FeyGround"), true, true);
        Emit(TEXT("DesertE3Roots"), Roots, TEXT("/Game/Art/Feywild/M_FeyRoot.M_FeyRoot"), false, true);
        // the cap: the Feywild's amber giant, out of the last island's far side, its top under the island's sod; no collision on it (a
        // fall through its top is caught by TickEast3, as the city's awnings), its stem into the root ball
        {
            const FE3Hop& Last = E3Hops.Last();
            E3Cap = FVector(Xc + 320.f, Yr - 5.f, Last.At.Z - 27.f); E3CapR = 78.f;
            if (UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Feywild/SM_FeyCapAmber.SM_FeyCapAmber")))
            {
                const FBox B = SM->GetBoundingBox(); const float Wide = FMath::Max(B.GetExtent().X, B.GetExtent().Y), Sc = E3CapR / FMath::Max(Wide, 1.f);
                auto* C = NewObject<UStaticMeshComponent>(this, TEXT("DesertE3Cap")); C->SetStaticMesh(SM); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable);
                C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                C->SetRelativeLocation(FVector(E3Cap.X, E3Cap.Y, E3Cap.Z - B.Max.Z * Sc)); C->SetRelativeRotation(FRotator(0.f, 35.f, -6.f)); C->SetRelativeScale3D(FVector(Sc));
                C->RegisterComponent(); E3CapMesh = C; ++E3Caps;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E3_CAP scale=%.2f extent=%s top=%.0f"), Sc, *B.GetExtent().ToCompactString(), E3Cap.Z);
            }
            else ++Missing;
            auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetRelativeLocation(E3Cap - FVector(0, 0, 60.f));
            L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(14.f); L->SetLightColor(FLinearColor(1.f, .62f, .25f)); L->SetAttenuationRadius(420.f); L->SetCastShadows(false); L->RegisterComponent();
            E3BounceSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_StormFlap_00.SFX_StormFlap_00"));
        }
        // the butte: the desert's own rock standing up out of the deep, against the far bank, its top a little uneven but level
        // enough to land on. (2026-12-19, the user: "make the butte look better"; it was a plain drum) A rounded caprock rim (kept where the old one was: the cap's bounce lands on it);
        // below it, hard beds that jut and soft beds worn back, fins and gullies running down its faces, two lobes in plan;
        // under the banks' level it narrows, jagged, and breaks off into the Astral, a few broken pieces drifting under it
        {
            FMapSurf S; E3Butte = FVector(Xc + 560.f, Yr, Z0 + 300.f);
            constexpr int32 N = 64;
            TArray<float> Levels = {0.f, -9.f, -26.f}; for (float Z = -50.f; Z > -900.f; Z -= 32.f) Levels.Add(Z);
            for (const float Z : {-1050.f, -1250.f, -1500.f, -1800.f, -2150.f, -2550.f, -3000.f, -3400.f}) Levels.Add(Z);
            auto Widen = [](float Z, int32 Li) { if (Li == 0) return .88f; if (Li == 1) return .95f; if (Li == 2) return .98f; if (Z > -900.f) return FMath::Lerp(.99f, 1.04f, FMath::Clamp(-Z / 800.f, 0.f, 1.f)); return FMath::Lerp(1.04f, .42f, FMath::Clamp((-Z - 900.f) / 2500.f, 0.f, 1.f)); };
            // the top: a slightly domed, cracked cap (rings in from its rim), then the faces ring by ring
            TArray<int32> Ring;
            const int32 Top = S.Vert(E3Butte + FVector(0, 0, 3.f), FVector::UpVector, FVector2D(E3Butte.X, E3Butte.Y) / 300.f, FColor::White);
            auto PlanR = [&](float Cx, float Sy) { const float Fin = (Desert::Noise(Cx * 4.6f + 11.f, Sy * 4.6f + 3.f) - .5f) * 2.f, Lump = (Desert::Noise(Cx * 1.6f + 2.f, Sy * 1.6f + 5.f) - .5f) * 2.f; return 1.f + .2f * Lump + .13f * Fin - .06f * FMath::Abs(Cx); };
            TArray<int32> Inner;
            for (const float In : {.35f, .7f})
                for (int32 K = 0; K < N; ++K)
                {
                    const float A = UE_TWO_PI * K / N, Cx = FMath::Cos(A), Sy = FMath::Sin(A), Rr = FMath::Max(PlanR(Cx, Sy), .98f) * .88f * In;
                    const FVector P(E3Butte.X + Cx * 160.f * Rr, E3Butte.Y + Sy * 430.f * Rr, E3Butte.Z + 2.f * (1.f - In) + 4.f * (Desert::Noise(Cx * 7.f + In * 5.f, Sy * 7.f) - .5f));
                    Inner.Add(S.Vert(P, FVector::UpVector, FVector2D(P.X, P.Y) / 300.f, FColor::White));
                }
            for (int32 Li = 0; Li < Levels.Num(); ++Li) for (int32 K = 0; K < N; ++K)
            {
                const float A = UE_TWO_PI * K / N, Cx = FMath::Cos(A), Sy = FMath::Sin(A), Z = Levels[Li];
                const float Flute = (Desert::Noise(Cx * 11.f + 1.f, Sy * 11.f + 7.f) - .5f) * 2.f, Gully = FMath::Max(0.f, Desert::Noise(Cx * 6.f + 21.f, Sy * 6.f + 2.f) - .62f) * 2.6f;
                const float Hard = Desert::Noise(-Z / 95.f + 4.2f, 1.3f + Cx * .4f), Bed = (Li < 3 || Z > -150.f) ? 0.f : (Hard > .56f ? .055f : Hard < .4f ? -.075f : 0.f) * FMath::Clamp(1.f + Z / 1200.f, 0.f, 1.f);
                const float Jag = Z < -900.f ? .16f * (Desert::Noise(Cx * 6.f + Z / 230.f, Sy * 6.f + 4.f) - .5f) * 2.f : 0.f;
                float Rr = (PlanR(Cx, Sy) + (Li < 3 ? 0.f : .05f * Flute - .12f * Gully) + Bed + Jag) * Widen(Z, Li);
                if (Li <= 2) Rr = FMath::Max(Rr, .98f * Widen(Z, Li));   // (the top no smaller than planned: it is a landing)
                const FVector P(E3Butte.X + Cx * 160.f * Rr, E3Butte.Y + Sy * 430.f * Rr, E3Butte.Z + Z + (Li == 0 ? 6.f * (Desert::Noise(Cx * 3.f, Sy * 3.f) - .5f) : 0.f));
                Ring.Add(S.Vert(P, FVector(Cx, Sy * .35f, 0.f).GetSafeNormal(), FVector2D(P.X + P.Y, P.Z) / 300.f, FColor::White));
            }
            for (int32 K = 0; K < N; ++K) S.TriFacing(Top, Inner[K], Inner[(K + 1) % N], FVector::UpVector);
            for (int32 K = 0; K < N; ++K) { const int32 A = Inner[K], B = Inner[(K + 1) % N], Cc = Inner[N + (K + 1) % N], D = Inner[N + K]; S.TriFacing(A, B, Cc, FVector::UpVector); S.TriFacing(A, Cc, D, FVector::UpVector); }
            for (int32 K = 0; K < N; ++K) { const int32 A = Inner[N + K], B = Inner[N + (K + 1) % N], Cc = Ring[(K + 1) % N], D = Ring[K]; S.TriFacing(A, B, Cc, FVector::UpVector); S.TriFacing(A, Cc, D, FVector::UpVector); }
            for (int32 Li = 0; Li + 1 < Levels.Num(); ++Li) for (int32 K = 0; K < N; ++K)
            {
                const int32 A = Ring[Li * N + K], B = Ring[Li * N + (K + 1) % N], Cc = Ring[(Li + 1) * N + (K + 1) % N], D = Ring[(Li + 1) * N + K];
                const FVector Out = ((S.V[A] + S.V[Cc]) * .5f - FVector(E3Butte.X, E3Butte.Y, S.V[A].Z)).GetSafeNormal();
                S.TriFacing(A, B, Cc, Out); S.TriFacing(A, Cc, D, Out);
            }
            // smooth normals from the faces round each point (the fins and beds catch the low sun)
            { TArray<FVector> Nn; Nn.Init(FVector::ZeroVector, S.V.Num()); for (int32 I = 0; I + 2 < S.T.Num(); I += 3) { const FVector Fn = FVector::CrossProduct(S.V[S.T[I + 2]] - S.V[S.T[I]], S.V[S.T[I + 1]] - S.V[S.T[I]]); for (int32 J = 0; J < 3; ++J) Nn[S.T[I + J]] += Fn; }
              for (int32 I = 0; I < S.V.Num(); ++I) { FVector V = Nn[I].GetSafeNormal(); if (FVector::DotProduct(V, S.N[I]) < 0.f) V = -V; if (!V.IsNearlyZero()) S.N[I] = V; } }
            Emit(TEXT("DesertE3Butte"), S, TEXT("M_DesertRock"), true, true);
            // on its top: loose stones, sand lying in a hollow, dry grass; under it, broken pieces adrift in the Astral
            FMapSurf T; for (int32 K = 0; K < 6; ++K) E3Stone(T, E3Butte + FVector(R.FRandRange(-90.f, 90.f), R.FRandRange(-330.f, 330.f), 4.f), FVector(R.FRandRange(10.f, 24.f), R.FRandRange(10.f, 20.f), R.FRandRange(6.f, 10.f)), R.FRandRange(0.f, 9.f), FColor(150, 130, 100, 0));
            Emit(TEXT("DesertE3ButteStones"), T, TEXT("M_DesertRock"), true, true);
            FMapSurf BG; const FColor Straw = FColor(150, 132, 84, 0), Olive = FColor(112, 112, 64, 0);
            for (int32 K = 0; K < 9; ++K)
            {
                const FVector B0 = E3Butte + FVector(R.FRandRange(-100.f, 100.f), R.FRandRange(-340.f, 340.f), 0.f);
                for (int32 J = 0; J < 8; ++J)
                {
                    const float A = R.FRandRange(0.f, UE_TWO_PI), H = R.FRandRange(14.f, 30.f); const FVector Out(FMath::Cos(A), FMath::Sin(A), 0.f), Sd(-Out.Y, Out.X, 0.f);
                    const FVector Tip = B0 + FVector(0, 0, H) + Out * H * R.FRandRange(.2f, .6f);
                    const FColor C = R.FRand() < .6f ? Straw : Olive;
                    const int32 I0 = BG.Vert(B0 - Sd * .9f, Out, FVector2D::ZeroVector, C), I1 = BG.Vert(B0 + Sd * .9f, Out, FVector2D::ZeroVector, C), I2 = BG.Vert(Tip, Out, FVector2D::ZeroVector, C);
                    BG.T.Append({I0, I2, I1});
                }
            }
            Emit(TEXT("DesertE3ButteGrass"), BG, TEXT("M_DesertPaint"), false, false);
            FMapSurf Fr;
            for (int32 K = 0; K < 5; ++K)
            {
                const float A = R.FRandRange(0.f, UE_TWO_PI);
                E3Stone(Fr, E3Butte + FVector(FMath::Cos(A) * R.FRandRange(150.f, 320.f), FMath::Sin(A) * R.FRandRange(300.f, 600.f), R.FRandRange(-2400.f, -1100.f)), FVector(R.FRandRange(50.f, 120.f), R.FRandRange(50.f, 110.f), R.FRandRange(40.f, 90.f)), R.FRandRange(0.f, 9.f), FColor::White);
            }
            Emit(TEXT("DesertE3ButteShards"), Fr, TEXT("M_DesertRock"), false, true);
        }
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
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E3 torn=%d trees=%d plants=%d caps=%d pools=%d pollen=%d islands=%d walls=%d redcaps=%d z0=%.0f"), E3Torn, E3Trees, E3Plants, E3Caps, E3Pools, E3PollenBeds, E3Islands, E3Walls, E3Redcaps, E3Hops.Num() ? E3Hops[0].At.Z : 0.f);
}

// ---------------------------------------------------------------- the cap's bounce
void ADesertSetting::TickEast3(float Dt)
{
    if (E3CapSquash > 0.f && E3CapMesh)
    {
        E3CapSquash = FMath::Max(0.f, E3CapSquash - Dt * 2.2f);
        const float W = FMath::Sin(E3CapSquash * 9.f) * E3CapSquash * .18f; const FVector S = E3CapMesh->GetRelativeScale3D();
        const float Base = FMath::Max(S.X, S.Y); E3CapMesh->SetRelativeScale3D(FVector(Base, Base, Base * (1.f - W)));
    }
    if (E3CapR <= 0.f) return;
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); if (!Chuck) return;
    const FVector L = DesertLocal(Chuck->GetActorLocation());
    const float Feet = L.Z - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const float Prev = E3PrevFeet; const bool bJumped = FVector::DistSquared(L, E3PrevAt) > 400.f * 400.f;
    E3PrevFeet = Feet; E3PrevAt = L;
    const float Vz = static_cast<float>(Chuck->GetVelocity().Z);
    if (bJumped || Vz > 0.f || !Chuck->GetCharacterMovement()->IsFalling()) return;
    if (FVector2D::Distance(FVector2D(L), FVector2D(E3Cap)) > E3CapR + 10.f) return;
    if (Prev < E3Cap.Z - 4.f || Feet > E3Cap.Z + 1.f) return;   // (above it last frame, on or through it now)
    const FVector Was = Chuck->GetActorLocation();
    Chuck->SetActorLocation(Was + FVector(0, 0, E3Cap.Z + 1.f - Feet), false, nullptr, ETeleportType::TeleportPhysics);
    const float Fall = FMath::Max(-Vz, 0.f);
    const float Up = Chuck->AwningBounce(Fall);
    if (Up <= 0.f) { Chuck->SetActorLocation(Was, false, nullptr, ETeleportType::TeleportPhysics); return; }
    E3PrevFeet = E3Cap.Z + 1.f; ++E3Bounces; E3CapSquash = 1.f;
    if (E3BounceSound) UGameplayStatics::PlaySoundAtLocation(this, E3BounceSound, DesertWorld(E3Cap), FMath::Clamp(.35f + Fall / 1400.f, .35f, .9f), FMath::RandRange(.7f, .85f));
    if (AFeySpores* Sp = AFeySpores::Get(GetWorld())) Sp->Puff(DesertWorld(E3Cap + FVector(0, 0, 10.f)), 40, 160.f, FLinearColor(1.f, .7f, .3f), 60.f, 3, 90.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E3_BOUNCE fall=%.0f up=%.0f at=%s"), Fall, Up, *L.ToCompactString());
}
