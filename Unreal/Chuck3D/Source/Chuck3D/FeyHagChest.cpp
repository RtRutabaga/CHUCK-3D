#include "FeyHagChest.h"
#include "DockEnding.h"
#include "CigarettePickup.h"
#include "ProceduralMeshComponent.h"
#include "EngineUtils.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"

bool AFeyHagChest::bTaken = false;

namespace
{
    // A box (A..B) into a section's arrays (planar UVs in 60 cm; UE draws the reversed winding).
    void HBox(TArray<FVector>& V, TArray<int32>& T, TArray<FVector>& N, TArray<FVector2D>& UV, const FVector& A, const FVector& B)
    {
        const FVector C[8] = {{A.X, A.Y, A.Z}, {B.X, A.Y, A.Z}, {B.X, B.Y, A.Z}, {A.X, B.Y, A.Z}, {A.X, A.Y, B.Z}, {B.X, A.Y, B.Z}, {B.X, B.Y, B.Z}, {A.X, B.Y, B.Z}};
        const int32 F[6][4] = {{4, 5, 6, 7}, {3, 2, 1, 0}, {0, 1, 5, 4}, {2, 3, 7, 6}, {1, 2, 6, 5}, {3, 0, 4, 7}};
        const FVector Nn[6] = {{0, 0, 1}, {0, 0, -1}, {0, -1, 0}, {0, 1, 0}, {1, 0, 0}, {-1, 0, 0}};
        for (int32 I = 0; I < 6; ++I)
        {
            const int32 Base = V.Num();
            for (int32 K = 0; K < 4; ++K)
            {
                const FVector& P = C[F[I][K]];
                V.Add(P); N.Add(Nn[I]);
                const FVector2D Q = FMath::Abs(Nn[I].Z) > .5 ? FVector2D(P.X, P.Y) : FMath::Abs(Nn[I].Y) > .5 ? FVector2D(P.X, P.Z) : FVector2D(P.Y, P.Z);
                UV.Add(Q / 60.f);
            }
            T.Append({Base, Base + 2, Base + 1, Base, Base + 3, Base + 2});
        }
    }
    struct FSec { TArray<FVector> V, N; TArray<int32> T; TArray<FVector2D> UV; };
    void Emit(UProceduralMeshComponent* Mesh, int32 Index, const FSec& S, const TCHAR* Material, bool bCollide)
    {
        Mesh->CreateMeshSection(Index, S.V, S.T, S.N, S.UV, TArray<FColor>(), TArray<FProcMeshTangent>(), bCollide);
        if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, Material)) Mesh->SetMaterial(Index, M);
    }
    const TCHAR* Timber = TEXT("/Game/Art/Materials/M_AgedDockTimber.M_AgedDockTimber");
    const TCHAR* Iron = TEXT("/Game/Art/Materials/M_RustIron.M_RustIron");
    const TCHAR* Brass = TEXT("/Game/Art/Materials/M_Metal.M_Metal");
}

AFeyHagChest::AFeyHagChest()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    HitRadius = 50.f; HitHeight = Body + Dome; bCentred = false;
}

AFeyHagChest* AFeyHagChest::Get(const UWorld* World)
{
    if (World) for (TActorIterator<AFeyHagChest> It(const_cast<UWorld*>(World)); It; ++It) if (!It->IsActorBeingDestroyed() && !It->bCarton) return *It;
    return nullptr;
}

AFeyHagChest* AFeyHagChest::Reachable(const UWorld* World, const AActor* Chuck)
{
    if (World) for (TActorIterator<AFeyHagChest> It(const_cast<UWorld*>(World)); It; ++It) if (!It->IsActorBeingDestroyed() && It->CanInteract(Chuck)) return *It;
    return nullptr;
}

AFeyHagChest* AFeyHagChest::SpawnDesert(UWorld* World, const FVector& At, float Yaw)
{
    if (!World) return nullptr;
    FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* C = World->SpawnActor<AFeyHagChest>(At, FRotator(0, Yaw, 0), P);
    if (C) { C->bCarton = true; C->Build(); }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_CHEST at=%s yaw=%.0f"), *At.ToCompactString(), Yaw);
    return C;
}

AFeyHagChest* AFeyHagChest::Spawn(UWorld* World, const FVector& At, float Yaw)
{
    if (!World) return nullptr;
    FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* C = World->SpawnActor<AFeyHagChest>(At, FRotator(0, Yaw, 0), P);
    if (C) C->Build();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HAG_CHEST at=%s yaw=%.0f taken=%d"), *At.ToCompactString(), Yaw, bTaken ? 1 : 0);
    return C;
}

void AFeyHagChest::Build()
{
    const float HW = W * .5f, HD = D * .5f;
    // The body: planks, iron straps down the front and the ends, brass corners; dark inside (the lid lifts on it).
    BodyMesh = NewObject<UProceduralMeshComponent>(this, TEXT("Body"));
    BodyMesh->SetupAttachment(RootComponent); BodyMesh->RegisterComponent();
    FSec Wood, Bands, Fit;
    HBox(Wood.V, Wood.T, Wood.N, Wood.UV, FVector(-HD, -HW, 0), FVector(HD, HW, 3));                 // the floor of it
    HBox(Wood.V, Wood.T, Wood.N, Wood.UV, FVector(HD - 3, -HW, 0), FVector(HD, HW, Body));          // front
    HBox(Wood.V, Wood.T, Wood.N, Wood.UV, FVector(-HD, -HW, 0), FVector(-HD + 3, HW, Body));        // back
    for (const float S : {-1.f, 1.f}) HBox(Wood.V, Wood.T, Wood.N, Wood.UV, FVector(-HD, S > 0 ? HW - 3 : -HW, 0), FVector(HD, S > 0 ? HW : -HW + 3, Body));
    HBox(Wood.V, Wood.T, Wood.N, Wood.UV, FVector(-HD - 1, -HW - 1, -1), FVector(HD + 1, HW + 1, 4)); // the plinth
    for (const float Y : {-HW * .55f, HW * .55f})
    {
        HBox(Bands.V, Bands.T, Bands.N, Bands.UV, FVector(HD, Y - 3, 2), FVector(HD + .8f, Y + 3, Body));
        HBox(Bands.V, Bands.T, Bands.N, Bands.UV, FVector(-HD - .8f, Y - 3, 2), FVector(-HD, Y + 3, Body));
    }
    for (const float S : {-1.f, 1.f}) HBox(Bands.V, Bands.T, Bands.N, Bands.UV, FVector(-HD, S * HW - (S > 0 ? 0.f : .8f), Body - 6), FVector(HD, S * HW + (S > 0 ? .8f : 0.f), Body - 1));
    HBox(Fit.V, Fit.T, Fit.N, Fit.UV, FVector(HD, -5, Body - 14), FVector(HD + 1.8f, 5, Body - 2));    // the lock plate
    for (const float X : {-HD - 1.f, HD - 5.f}) for (const float Y : {-HW - 1.f, HW - 5.f}) HBox(Fit.V, Fit.T, Fit.N, Fit.UV, FVector(X, Y, -1), FVector(X + 6, Y + 6, 7));
    Emit(BodyMesh, 0, Wood, Timber, true); Emit(BodyMesh, 1, Bands, Iron, false); Emit(BodyMesh, 2, Fit, Brass, false);
    BodyMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    // The lid on its hinge along the back top edge: a low barrel (staves along Y), its bands, the hasp.
    Hinge = NewObject<USceneComponent>(this, TEXT("Hinge"));
    Hinge->SetupAttachment(RootComponent); Hinge->SetRelativeLocation(FVector(-HD, 0, Body)); Hinge->RegisterComponent();
    Lid = NewObject<UProceduralMeshComponent>(this, TEXT("Lid"));
    Lid->SetupAttachment(Hinge); Lid->RegisterComponent();
    FSec LW, LB, LF;
    constexpr int32 NP = 12;
    auto Arc = [&](float Phi, float Grow) { return FVector2D(D * .5f - (D * .5f + Grow) * FMath::Cos(Phi), (Dome + Grow) * FMath::Sin(Phi)); };   // X from the hinge, Z
    auto Strip = [&](FSec& S, float Y0, float Y1, float Grow)
    {
        for (int32 I = 0; I < NP; ++I)
        {
            const float P0 = PI * I / NP, P1 = PI * (I + 1) / NP;
            const FVector2D A = Arc(P0, Grow), B = Arc(P1, Grow);
            const FVector Na = FVector(-FMath::Cos(P0) / (D * .5f), 0, FMath::Sin(P0) / Dome).GetSafeNormal(), Nb = FVector(-FMath::Cos(P1) / (D * .5f), 0, FMath::Sin(P1) / Dome).GetSafeNormal();
            const int32 Base = S.V.Num();
            S.V.Append({FVector(A.X, Y0, A.Y), FVector(A.X, Y1, A.Y), FVector(B.X, Y1, B.Y), FVector(B.X, Y0, B.Y)});
            S.N.Append({Na, Na, Nb, Nb});
            S.UV.Append({FVector2D(Y0, P0 * 20.f) / 60.f, FVector2D(Y1, P0 * 20.f) / 60.f, FVector2D(Y1, P1 * 20.f) / 60.f, FVector2D(Y0, P1 * 20.f) / 60.f});
            S.T.Append({Base, Base + 1, Base + 2, Base, Base + 2, Base + 3});
        }
        // its two ends: fans over the half ellipse
        for (const float Y : {Y0, Y1})
        {
            const FVector Nn(0, Y > (Y0 + Y1) * .5f ? 1.f : -1.f, 0), Mid(D * .5f, Y, 0);
            for (int32 I = 0; I < NP; ++I)
            {
                const FVector2D A = Arc(PI * I / NP, Grow), B = Arc(PI * (I + 1) / NP, Grow);
                const int32 Base = S.V.Num();
                S.V.Append({Mid, FVector(A.X, Y, A.Y), FVector(B.X, Y, B.Y)}); S.N.Append({Nn, Nn, Nn});
                S.UV.Append({FVector2D(Mid.X, 0) / 60.f, FVector2D(A.X, A.Y) / 60.f, FVector2D(B.X, B.Y) / 60.f});
                if (Nn.Y > 0) S.T.Append({Base, Base + 2, Base + 1}); else S.T.Append({Base, Base + 1, Base + 2});
            }
        }
    };
    Strip(LW, -HW, HW, 0.f);
    HBox(LW.V, LW.T, LW.N, LW.UV, FVector(0, -HW, -2.5f), FVector(D, HW, 0.f));   // the lid's board, its underside
    for (const float Y : {-HW * .55f, HW * .55f}) Strip(LB, Y - 3, Y + 3, .8f);
    for (const float S : {-1.f, 1.f}) Strip(LB, S > 0 ? HW - 3.f : -HW - .6f, S > 0 ? HW + .6f : -HW + 3.f, .8f);
    HBox(LF.V, LF.T, LF.N, LF.UV, FVector(D, -4.5f, -9), FVector(D + 1.8f, 4.5f, 4));      // the hasp over the lock
    HBox(LF.V, LF.T, LF.N, LF.UV, FVector(D + 1.8f, -2, -7), FVector(D + 2.8f, 2, -3));
    Emit(Lid, 0, LW, Timber, true); Emit(Lid, 1, LB, Iron, false); Emit(Lid, 2, LF, Brass, false);
    // The gold inside: a warm light that comes up as the lid lifts.
    Glow = NewObject<UPointLightComponent>(this, TEXT("Glow"));
    Glow->SetupAttachment(RootComponent); Glow->SetRelativeLocation(FVector(0, 0, Body + 8));
    Glow->SetIntensityUnits(ELightUnits::Candelas); Glow->SetIntensity(0.f); Glow->SetAttenuationRadius(240.f);
    Glow->SetLightColor(FLinearColor(1.f, .66f, .25f)); Glow->SetCastShadows(false); Glow->RegisterComponent();
    if (bTaken) { bOpen = bDropped = bBroken = true; OpenClock = LidTime + 3.f; LidAngle = LidOpen; Hinge->SetRelativeRotation(FRotator(LidAngle, 0, 0)); }
}

bool AFeyHagChest::CanInteract(const AActor* Chuck) const
{
    if (!Chuck || bOpen) return false;
    const FVector To = GetActorLocation() - Chuck->GetActorLocation();
    return To.Size2D() < 100.f && FMath::Abs(To.Z) < 90.f && FVector::DotProduct(To.GetSafeNormal2D(), Chuck->GetActorForwardVector().GetSafeNormal2D()) > .3f;
}

void AFeyHagChest::Break(const FVector& Swing) { Open(); }

void AFeyHagChest::EndPlay(const EEndPlayReason::Type Reason)
{
    // (its leaf, if still lying there, goes with the district; untaken, the chest is shut again when it comes back)
    if (Leaf.IsValid() && Leaf->IsGoldenAvailable()) Leaf->Destroy();
    Super::EndPlay(Reason);
}

void AFeyHagChest::Open()
{
    if (bOpen) return;
    bOpen = true; bBroken = true; OpenClock = 0.f; ADockEnding::Opened(bCarton ? ADockEnding::DesertChest : ADockEnding::HagChest);
    if (USoundBase* S = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_ShipCreak_02.SFX_ShipCreak_02")))
        UGameplayStatics::PlaySoundAtLocation(this, S, GetActorLocation() + FVector(0, 0, 40), .45f, .9f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HAG_CHEST_OPEN desert=%d"), bCarton ? 1 : 0);
}

void AFeyHagChest::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!bCarton && bDropped && !bTaken && (!Leaf.IsValid() || !Leaf->IsGoldenAvailable()))   // (a carton is gone once collected)
        { bTaken = true; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HAG_LEAF_TAKEN")); }
    if (!bOpen || OpenClock >= LidTime + 3.f) return;
    OpenClock += Dt;
    // The lid swings back past upright and settles (ease out, a little overshoot): about the hinge's Y, its front up.
    const float U = FMath::Clamp(OpenClock / LidTime, 0.f, 1.f);
    LidAngle = LidOpen * (1.f + 2.2f * FMath::Pow(U - 1.f, 3) + 1.2f * FMath::Pow(U - 1.f, 2));
    if (Hinge) Hinge->SetRelativeRotation(FRotator(LidAngle, 0, 0));
    if (Glow) Glow->SetIntensity(FMath::Lerp(0.f, 20.f, FMath::Clamp(OpenClock / .7f, 0.f, 1.f)) * (1.f - .5f * FMath::Clamp((OpenClock - 1.5f) / 2.f, 0.f, 1.f)));
    // The golden carton, out onto the floor before it (he steps up and it is his).
    if (!bDropped && OpenClock > .6f)
    {
        bDropped = true;
        if (bCarton)   // (the desert's: a carton tossed out over its front, as the captain's)
        {
            const FVector Front = GetActorForwardVector();
            ACigarettePickup::SpawnCarton(GetWorld(), GetActorLocation() + FVector(0, 0, Body + 10.f), Front * 110.f + FVector(0, 0, 220.f), static_cast<float>(GetActorLocation().Z));
            UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_CARTON dropped=1"));
            return;
        }
        if (!bTaken)
        {
            const FVector Front = GetActorForwardVector();
            // (2026-12-30, the user: a golden carton, as the other two chests', not a single gold cigarette) tossed gently: the room is small
            Leaf = ACigarettePickup::SpawnCarton(GetWorld(), GetActorLocation() + FVector(0, 0, Body + 8.f), Front * 75.f - GetActorRightVector() * 105.f + FVector(0, 0, 200.f), static_cast<float>(GetActorLocation().Z));   // (to the open side, not into him)
            if (Leaf.IsValid()) { Leaf->SetSoftAura(); Leaf->SetCollectDelay(1.3f); }
        }
        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HAG_LEAF dropped=%d"), Leaf.IsValid() ? 1 : 0);
    }
}
