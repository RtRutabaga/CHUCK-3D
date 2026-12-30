// Waterdeep at midday (DockMidday.h).
#include "DockMidday.h"
#include "DockQuarter.h"
#include "DockShips.h"
#include "DockTownsfolk.h"
#include "DockSurface.h"
#include "DockNPC.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"

namespace
{
    constexpr float SunPitch = -47.f, SunYaw = -52.f, SunStrength = 2.7f, SkyStrength = 1.f;
    const FVector Smithy(-865.f, -3940.f, 0.f);
    const FVector Hatch(-1580.f, 3900.f, 0.f);

    bool Outdoors(const AActor* A) { return A && (A->ActorHasTag(TEXT("DockSetting")) || A->ActorHasTag(TEXT("WaterdeepPlaza"))); }

    struct FYard
    {
        AActor* Owner; USceneComponent* Root; TMap<FString, UInstancedStaticMeshComponent*> Batches;
        void Add(UStaticMesh* Mesh, UMaterialInterface* Mat, const FTransform& At, bool bSolid)
        {
            if (!Mesh) return; auto*& B = Batches.FindOrAdd(Mesh->GetName() + (Mat ? Mat->GetName() : TEXT("-")) + (bSolid ? TEXT("1") : TEXT("0")));
            if (!B) { B = NewObject<UInstancedStaticMeshComponent>(Owner); B->SetupAttachment(Root); B->SetStaticMesh(Mesh); if (Mat) B->SetMaterial(0, Mat); B->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision")); B->RegisterComponent(); }
            B->AddInstance(At);
        }
        void Box(const FVector& P, const FVector& Size, const TCHAR* Mat, bool bSolid = false, const FRotator& R = FRotator::ZeroRotator) { Add(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")), DockSurface(Mat), FTransform(R, P, Size / 100.f), bSolid); }
        void Beam(const FVector& A, const FVector& B, float W, const TCHAR* Mat, bool bSolid = false) { const FVector D = B - A; Box((A + B) * .5f, FVector(D.Size(), W, W), Mat, bSolid, D.Rotation()); }
        void Prop(const TCHAR* Path, const FVector& P, float Yaw, float Scale = 1.f, bool bSolid = true) { auto* M = LoadObject<UStaticMesh>(nullptr, Path); if (!M) { UE_LOG(LogTemp, Error, TEXT("CHUCK_MIDDAY_MISSING %s"), Path); return; } Add(M, nullptr, FTransform(FRotator(0, Yaw, 0), P, FVector(Scale)), bSolid); }
    };

    void LadePier(UWorld* World)
    {
        AActor* Load = World->SpawnActor<AActor>(); Load->Tags.Add(TEXT("PierLoad")); auto* Root = NewObject<USceneComponent>(Load); Load->SetRootComponent(Root); Root->RegisterComponent();
        FYard Y{Load, Root};
        // goods landed, along the pier's far edge
        const TCHAR *Crate = TEXT("/Game/Art/Props/SM_DockCrate.SM_DockCrate"), *Barrel = TEXT("/Game/Art/Waterdeep/Kit/SM_WdWineBarrel.SM_WdWineBarrel"), *Basket = TEXT("/Game/Art/Waterdeep/Kit/SM_WdBasket.SM_WdBasket");
        for (const FVector& P : {FVector(1560, 3190, 0), FVector(1612, 3196, 0), FVector(1584, 3192, 46), FVector(2060, 3195, 0)}) Y.Prop(Crate, P, P.X * 1.3f);
        for (const FVector& P : {FVector(2000, 3180, 0), FVector(2290, 3150, 0)}) Y.Prop(Barrel, P, P.X);
        Y.Prop(Basket, FVector(1880, 3206, 0), 30, 1.3f);   // the fisherman's catch
        Y.Prop(TEXT("/Game/Art/Waterdeep/Kit/SM_WdBucket.SM_WdBucket"), FVector(1735, 3200, 0), 0);
    }
}

bool IsDockFlameOut(const AActor* Owner, const FVector& At) { return Outdoors(Owner) && IsWaterdeepReturn(Owner->GetWorld()) && FVector::DistSquared2D(At, Smithy) > FMath::Square(320.f); }

void ShutSewerHatch(UWorld* World)
{
    for (TActorIterator<AActor> It(World); It; ++It) if (It->ActorHasTag(TEXT("SewerHatchLid")))
    {
        It->SetActorRotation(FRotator::ZeroRotator); TArray<UStaticMeshComponent*> Parts; It->GetComponents(Parts);
        for (auto* P : Parts)
        {
            if (P->ComponentHasTag(TEXT("OpenHatchStay"))) { P->SetHiddenInGame(true); P->SetCollisionProfileName(TEXT("NoCollision")); }
            if (P->ComponentHasTag(TEXT("ClosedHatchFloor"))) P->SetCollisionProfileName(TEXT("BlockAll"));
        }
    }
}

void BuildDockMidday(UWorld* World)
{
    ShutSewerHatch(World);
    for (TActorIterator<ADirectionalLight> It(World); It; ++It)
    {
        auto* L = It->GetLightComponent(); It->SetActorRotation(FRotator(SunPitch, SunYaw, 0)); L->SetIntensity(SunStrength); L->SetLightColor(FLinearColor(1.f, .945f, .85f));
        if (auto* D = Cast<UDirectionalLightComponent>(L)) { D->SetDynamicShadowDistanceMovableLight(9000.f); D->SetDynamicShadowCascades(4); }
    }
    for (TActorIterator<AExponentialHeightFog> It(World); It; ++It) { auto* F = It->GetComponent(); F->SetFogDensity(.0045f); F->SetStartDistance(3500.f); F->SetFogInscatteringColor(FLinearColor(.46f, .60f, .78f)); }
    if (auto* Mpc = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Art/Waterdeep/MPC_Waterdeep.MPC_Waterdeep")))
    {
        const FVector To = -FRotator(SunPitch, SunYaw, 0).Vector();
        UKismetMaterialLibrary::SetScalarParameterValue(World, Mpc, TEXT("Day"), 1.f); UKismetMaterialLibrary::SetVectorParameterValue(World, Mpc, TEXT("Sun"), FLinearColor(To.X, To.Y, To.Z, 1.f));
        UKismetMaterialLibrary::SetVectorParameterValue(World, Mpc, TEXT("SeaScatter"), FLinearColor(.0035f, .011f, .0135f, 1.f)); UKismetMaterialLibrary::SetVectorParameterValue(World, Mpc, TEXT("SeaAbsorb"), FLinearColor(.0125f, .0052f, .0042f, 1.f));
    }
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It) if (It->ActorHasTag(TEXT("Horizon")))
        if (auto* Dome = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Waterdeep/M_WdSky.M_WdSky"))) if (auto* M = It->GetStaticMeshComponent()->CreateAndSetMaterialInstanceDynamicFromMaterial(0, Dome))
        {
            if (auto* T = LoadObject<UTexture>(nullptr, TEXT("/Game/Art/Waterdeep/Tex/T_kloofendal_48d_partly_cloudy_puresky.T_kloofendal_48d_partly_cloudy_puresky"))) M->SetTextureParameterValue(TEXT("Sky"), T); else UE_LOG(LogTemp, Error, TEXT("CHUCK_MIDDAY_MISSING sky"));
            M->SetScalarParameterValue(TEXT("SunU"), .595f); M->SetScalarParameterValue(TEXT("SunYaw"), SunYaw + 180.f); M->SetScalarParameterValue(TEXT("Exposure"), .62f);
            M->SetVectorParameterValue(TEXT("Haze"), FLinearColor(.56f, .69f, .84f)); M->SetScalarParameterValue(TEXT("HazeAmount"), .35f);
        }
    // the lamps are out (their flames were never lit: AddDockFlame), all but the smithy's fire and what burns indoors
    int32 Out = 0;
    for (TActorIterator<AActor> It(World); It; ++It) if (Outdoors(*It))
    {
        TArray<UPointLightComponent*> Lights; It->GetComponents(Lights);
        for (auto* L : Lights) if (IsDockFlameOut(*It, L->GetComponentLocation())) { L->SetVisibility(false); ++Out; }
    }
    // Bobert is up and about: his barrel is empty, his blanket still in it
    for (TActorIterator<ADockNPC> It(World); It; ++It) if (It->IsBobert() && !It->ActorHasTag(TEXT("BobertAwake"))) It->Destroy();   // (not All(): they only join that as play begins)
    LadePier(World); ADockShips::Open(World);
    ADockTownsfolk::Open(World);
    // in the high sun less light comes up through skin than by lantern light
    for (TActorIterator<ADockNPC> Entry(World); Entry; ++Entry)
    {
        TArray<USkeletalMeshComponent*> Bodies; Entry->GetComponents(Bodies);
        for (auto* B : Bodies) if (const int32 Slot = B->GetMaterialIndex(TEXT("Skin")); Slot != INDEX_NONE) if (auto* M = B->CreateAndSetMaterialInstanceDynamic(Slot))
        {   // (the darker skins' photographs are a strong orange brown, which the sun turns to rust: cooled more)
            UTexture* Photo = nullptr; M->GetTextureParameterValue(TEXT("Diffuse"), Photo); const bool bDark = Photo && Photo->GetName().Contains(TEXT("darkskinned"));
            M->SetVectorParameterValue(TEXT("SubsurfaceColor"), bDark ? FLinearColor(.16f, .13f, .12f) : FLinearColor(.42f, .2f, .15f)); M->SetVectorParameterValue(TEXT("Tint"), bDark ? FLinearColor(.5f, .74f, .92f) : FLinearColor(.66f, .76f, .82f));
        }
    }
    for (TActorIterator<ASkyLight> It(World); It; ++It) { It->GetLightComponent()->SetIntensity(SkyStrength); It->GetLightComponent()->RecaptureSky(); }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_MIDDAY_APPLIED lamps_out=%d"), Out);
}

bool CheckDockMidday(UWorld* World)
{
    FHitResult Hit; FCollisionQueryParams Q; if (auto* PC = World->GetFirstPlayerController()) if (PC->GetPawn()) Q.AddIgnoredActor(PC->GetPawn());
    int32 Grate = 0; for (const float X : {-1660.f, -1580.f, -1500.f}) Grate += World->LineTraceSingleByChannel(Hit, FVector(X, Hatch.Y, 50), FVector(X, Hatch.Y, -100), ECC_Visibility, Q) && Hit.ImpactPoint.Z > 5.f && Hit.ImpactPoint.Z < 18.f;
    const bool bGate = !World->SweepSingleByChannel(Hit, FVector(260, -4000, 36), FVector(260, -4700, 36), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(15.f, 32.5f), Q); const FString At = bGate ? FString() : Hit.GetActor() ? Hit.GetActor()->GetName() : TEXT("?");
    bool bSun = false; for (TActorIterator<ADirectionalLight> It(World); It; ++It) bSun = FMath::IsNearlyEqual(It->GetLightComponent()->Intensity, SunStrength, .01f);
    int32 Sleepers = 0, Bobs = 0; for (const TWeakObjectPtr<ADockNPC>& E : ADockNPC::All()) if (E.IsValid()) { Sleepers += E->IsBobert() && !E->ActorHasTag(TEXT("BobertAwake")); Bobs += E->ActorHasTag(TEXT("BobertAwake")) && FVector::Dist2D(E->GetActorLocation(), WardData::Bobert) < 30.f; }
    const ADockTownsfolk* Folk = ADockTownsfolk::Get(World); const int32 People = Folk ? Folk->Count() : 0;
    const ADockShips* Ships = ADockShips::Get(World); const bool bShips = Ships && Ships->Check(); const bool bOk = Grate == 3 && bGate && bSun && !Sleepers && Bobs == 1 && People >= 20 && bShips;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_MIDDAY_CHECK failures=%d grate_shut=%d gate_open=%d blocked_by=%s sun=%d bobert=%d sleepers=%d people=%d ship=%d"), !bOk, Grate, bGate, *At, bSun, Bobs, Sleepers, People, bShips);
    return bOk;
}
