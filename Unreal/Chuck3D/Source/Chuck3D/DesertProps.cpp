// The desert's shared props (Claude, 2026-12-27; the user: "we have existing barrels that look better so please swap these", "give large
// mushrooms collision objects"). The dock's own barrel wherever a ship, a castle yard or a drifting piece of either has casks; and the
// Feywild's caps, the large of them, solid in their own shape.
#include "DesertSetting.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "PhysicsEngine/BodySetup.h"

// Centre and long axis in Parent's space; 90 cm long, 58 across. Solid: a box beside it on the same parent (the mesh has no shape of its own).
UStaticMeshComponent* PlaceDockBarrel(AActor* Owner, USceneComponent* Parent, const FVector& Centre, const FVector& Axis, float Turn, float Scale, bool bSolid)
{
    static TWeakObjectPtr<UStaticMesh> Known; UStaticMesh* SM = Known.Get(); if (!SM) { SM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Props/SM_DockBarrel.SM_DockBarrel")); Known = SM; }
    if (!SM || !Owner || !Parent) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING SM_DockBarrel")); return nullptr; }
    const FQuat Q = FQuat::FindBetweenNormals(FVector::UpVector, Axis.GetSafeNormal()) * FQuat(FVector::UpVector, FMath::DegreesToRadians(Turn));
    auto* C = NewObject<UStaticMeshComponent>(Owner); C->SetStaticMesh(SM); C->SetupAttachment(Parent); C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetRelativeLocationAndRotation(Centre, Q); C->SetRelativeScale3D(FVector(Scale)); C->ComponentTags.Add(TEXT("DesertBarrel")); C->RegisterComponent();
    if (bSolid)
    {
        auto* B = NewObject<UBoxComponent>(Owner); B->SetupAttachment(Parent); B->SetMobility(EComponentMobility::Movable); B->SetBoxExtent(FVector(25.f, 25.f, 45.f) * Scale); B->SetCollisionProfileName(TEXT("BlockAll")); B->SetCanEverAffectNavigation(false);
        B->SetRelativeLocationAndRotation(Centre, Q); B->SetHiddenInGame(true); B->RegisterComponent();
    }
    return C;
}

// Every cap that stands 70 cm or more gets a hidden twin that is solid, its own mesh its collision (stem, gills and dome, so he can walk under
// a tall one). Not the third rift's: a fall goes through its top and is thrown back (DesertEast3.cpp). The lens passes through them.
void ADesertSetting::SolidCaps()
{
    constexpr float Large = 70.f; TArray<UStaticMeshComponent*> All; GetComponents<UStaticMeshComponent>(All); TMap<UStaticMesh*, UInstancedStaticMeshComponent*> Twins; TArray<TPair<FVector, float>> Probe; int32 Small = 0;
    for (UStaticMeshComponent* C : All)
    {
        UStaticMesh* SM = C ? C->GetStaticMesh() : nullptr; if (!SM || !SM->GetName().StartsWith(TEXT("SM_FeyCap")) || C == E3CapMesh) continue;
        const float Tall = float(SM->GetBoundingBox().GetSize().Z); TArray<FTransform> At;
        if (auto* I = Cast<UInstancedStaticMeshComponent>(C)) { for (int32 K = 0; K < I->GetInstanceCount(); ++K) { FTransform T; I->GetInstanceTransform(K, T, true); At.Add(T); } } else if (C->GetAttachParent() == GetRootComponent()) At.Add(C->GetComponentTransform());
        for (const FTransform& T : At)
        {
            if (Tall * T.GetScale3D().Z < Large) { ++Small; continue; }
            UInstancedStaticMeshComponent*& Twin = Twins.FindOrAdd(SM);
            if (!Twin)
            {
                if (UBodySetup* B = SM->GetBodySetup()) B->CollisionTraceFlag = CTF_UseComplexAsSimple;   // (its triangles are cooked with it; nothing else in the game asks this mesh for collision)
                Twin = NewObject<UInstancedStaticMeshComponent>(this, *FString::Printf(TEXT("DesertCaps_%s"), *SM->GetName())); Twin->SetStaticMesh(SM); Twin->SetupAttachment(GetRootComponent()); Twin->SetMobility(EComponentMobility::Movable);
                Twin->SetCollisionProfileName(TEXT("BlockAll")); Twin->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); Twin->SetCanEverAffectNavigation(false); Twin->SetCastShadow(false); Twin->SetHiddenInGame(true); Twin->RegisterComponent();
            }
            Twin->AddInstance(T, true); ++CapsSolid; Probe.Emplace(T.TransformPosition(SM->GetBoundingBox().GetCenter()), Tall * float(T.GetScale3D().Z));
        }
    }
    // each met from above by a body like his, or it is not solid
    CapsHollow = 0; for (const auto& P : Probe) { FHitResult Hit; FCollisionQueryParams Q(TEXT("DesertCaps"), false); if (!GetWorld()->SweepSingleByChannel(Hit, P.Key + FVector(0, 0, P.Value), P.Key - FVector(0, 0, P.Value * .5f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(20.f), Q) || Hit.ImpactPoint.Z < P.Key.Z - P.Value * .48f) ++CapsHollow; }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_CAPS solid=%d hollow=%d small=%d kinds=%d"), CapsSolid, CapsHollow, Small, Twins.Num());
}
