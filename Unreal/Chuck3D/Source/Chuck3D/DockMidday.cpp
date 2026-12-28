// Waterdeep at midday (DockMidday.h).
#include "DockMidday.h"
#include "DockQuarter.h"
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
#include "PhysicsEngine/BodySetup.h"
#include "TimerManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"

namespace
{
    constexpr float SunPitch = -47.f, SunYaw = -52.f, SunStrength = 2.7f, SkyStrength = 1.f;
    const FVector Smithy(-865.f, -3940.f, 0.f);
    // the ship: alongside the big pier's near edge (its deck X 1490..2330, Y 2930..3230), her bow out to sea, floating at her waterline
    const FVector ShipAt(2620.f, 2632.f, -292.f);
    const FVector Hatch(-1580.f, 3900.f, 0.f);
    TWeakObjectPtr<AActor> Moored;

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
        void Rope(const FVector& A, const FVector& B, float Sag) { FVector Prev = A; for (int32 I = 1; I <= 14; ++I) { const float U = I / 14.f; const FVector N = FMath::Lerp(A, B, U) - FVector(0, 0, Sag * 4.f * U * (1.f - U)); Beam(Prev, N, 5.f, TEXT("WoodLight")); Prev = N; } }
    };

    // the gangplank: from the pier's far half up over her rail, wherever that is along her waist (her hull answers a trace only some frames after she is made)
    void LayGangplank(UWorld* World, TWeakObjectPtr<AActor> Ship, int32 Try)
    {
        if (!Ship.IsValid()) return;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(Midday), true); FVector Rail = FVector::ZeroVector; FHitResult Hit; const float GangX = 2190.f; const FVector A(GangX, 3215.f, 2.f);
        for (float At = 2930.f; At > 2700.f; At -= 4.f)
            if (World->LineTraceSingleByChannel(Hit, FVector(GangX, At, 700), FVector(GangX, At, 20), ECC_Visibility, Q) && Hit.GetActor() == Ship.Get()) { if (Hit.ImpactPoint.Z > Rail.Z + 2.f) Rail = Hit.ImpactPoint; else if (Rail.Z > 0.f) break; }
        if (Rail.Z <= 0.f && Try < 20) { FTimerHandle H; World->GetTimerManager().SetTimer(H, [World, Ship, Try]() { LayGangplank(World, Ship, Try + 1); }, .25f, false); return; }
        TArray<UStaticMeshComponent*> Parts; Ship->GetComponents(Parts); auto* Hull = Parts.Num() ? Parts[0] : nullptr; auto* Setup = Hull ? Hull->GetBodySetup() : nullptr;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_MIDDAY_SHIP at=%s rail=%s tries=%d physics=%d tris=%d flag=%d"), *ShipAt.ToCompactString(), *Rail.ToCompactString(), Try, Hull && Hull->IsPhysicsStateCreated(), Setup ? Setup->TriMeshGeometries.Num() : -1, Setup ? int32(Setup->CollisionTraceFlag) : -1);
        if (Rail.Z <= 0.f) { UE_LOG(LogTemp, Error, TEXT("CHUCK_MIDDAY_NO_RAIL")); return; }
        FYard Y{Ship.Get(), Ship->GetRootComponent()}; const FVector B = Rail + FVector(0, -14.f, 5.f), D = B - A; const FRotator R = D.Rotation();
        for (const float S : {-1.f, 1.f}) Y.Beam(A + FVector(S * 27, 0, 0), B + FVector(S * 27, 0, 0), 7.f, TEXT("Wood"), true);
        Y.Box((A + B) * .5f, FVector(D.Size(), 60, 5), TEXT("WoodLight"), true, R); const int32 N = FMath::FloorToInt(D.Size() / 32.f);
        for (int32 I = 1; I < N; ++I) Y.Box(FMath::Lerp(A, B, float(I) / N) + R.RotateVector(FVector(0, 0, 3.4f)), FVector(3, 56, 2), TEXT("Wood"), false, R);
    }

    void MoorShip(UWorld* World)
    {
        AActor* Ship = World->SpawnActor<AActor>(); Ship->Tags.Add(TEXT("MooredShip")); auto* Root = NewObject<USceneComponent>(Ship); Ship->SetRootComponent(Root); Root->RegisterComponent();
        for (const TCHAR* Name : {TEXT("SM_WdShipHull"), TEXT("SM_WdShipRig")})
        {
            auto* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Waterdeep/Kit/%s.%s"), Name, Name)); if (!M) { UE_LOG(LogTemp, Error, TEXT("CHUCK_MIDDAY_MISSING %s"), Name); continue; }
            auto* C = NewObject<UStaticMeshComponent>(Ship); C->SetupAttachment(Root); C->SetStaticMesh(M); C->SetWorldLocation(ShipAt); C->SetCollisionProfileName(FString(Name).EndsWith(TEXT("Hull")) ? TEXT("BlockAll") : TEXT("NoCollision")); C->RegisterComponent();
        }
        Moored = Ship; FYard Y{Ship, Root};
        // made fast fore and aft to the pier's own posts
        for (const auto& L : {TPair<FVector, FVector>(FVector(1750, 2945, 52), FVector(1660, 2852, 210)), TPair<FVector, FVector>(FVector(2280, 2945, 52), FVector(2920, 2850, 190)), TPair<FVector, FVector>(FVector(2280, 2945, 44), FVector(1990, 2872, 140))}) Y.Rope(L.Key, L.Value, 26.f);
        // what is being loaded, along the pier's far edge
        const TCHAR *Crate = TEXT("/Game/Art/Props/SM_DockCrate.SM_DockCrate"), *Barrel = TEXT("/Game/Art/Waterdeep/Kit/SM_WdWineBarrel.SM_WdWineBarrel"), *Basket = TEXT("/Game/Art/Waterdeep/Kit/SM_WdBasket.SM_WdBasket");
        for (const FVector& P : {FVector(1560, 3190, 0), FVector(1612, 3196, 0), FVector(1584, 3192, 46), FVector(2060, 3195, 0)}) Y.Prop(Crate, P, P.X * 1.3f);
        for (const FVector& P : {FVector(2000, 3180, 0), FVector(2290, 3150, 0)}) Y.Prop(Barrel, P, P.X);
        Y.Prop(Basket, FVector(1880, 3206, 0), 30, 1.3f);   // the fisherman's catch
        Y.Prop(TEXT("/Game/Art/Waterdeep/Kit/SM_WdBucket.SM_WdBucket"), FVector(1735, 3200, 0), 0);
        LayGangplank(World, Ship, 0);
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
        UKismetMaterialLibrary::SetVectorParameterValue(World, Mpc, TEXT("SeaScatter"), FLinearColor(.0035f, .011f, .0135f, 1.f));
    }
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It) if (It->ActorHasTag(TEXT("Horizon")))
        if (auto* M = It->GetStaticMeshComponent()->CreateAndSetMaterialInstanceDynamic(0))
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
    MoorShip(World);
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
    const bool bOk = Grate == 3 && bGate && bSun && !Sleepers && Bobs == 1 && People >= 20 && Moored.IsValid();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_MIDDAY_CHECK failures=%d grate_shut=%d gate_open=%d blocked_by=%s sun=%d bobert=%d sleepers=%d people=%d ship=%d"), !bOk, Grate, bGate, *At, bSun, Bobs, Sleepers, People, Moored.IsValid());
    return bOk;
}
