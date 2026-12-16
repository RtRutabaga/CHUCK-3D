// The cabin in the fir forest (Claude, 2026-12-13; CabinSetting.h, docs/regions/CABIN.md): the region's actor, its night and its
// lamps, the spots, and the way in from the city's torn end.
#include "CabinSetting.h"
#include "CabinKit.h"
#include "ChuckCharacter.h"
#include "ChuckFlames.h"
#include "ChultFoliageFade.h"
#include "CabinAwakening.h"
#include "FallCutscene.h"
#include "EngineUtils.h"
#include "ProceduralMeshComponent.h"
#include "TimerManager.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Info.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

// (7 m up: a fall off the broken edge ends at the world's Z -100, ChuckCharacter's Tick)
FVector CabinOrigin() { return AFallCutscene::LandingSpot() + FVector(0, -5600000, 700); }
FVector CabinWorld(const FVector& L) { const FVector G = CabinGrow::Grow(L); return CabinOrigin() + FVector(G.Y, G.X, G.Z); }   // (2026-12-14: grown, CabinKit.h)
FVector CabinLocal(const FVector& W) { const FVector D = W - CabinOrigin(); return CabinGrow::Shrink(FVector(D.Y, D.X, D.Z)); }
bool InCabin(const FVector& W) { const FVector L = CabinLocal(W); return FMath::Abs(L.X) < 200000.f && FMath::Abs(L.Y) < 200000.f && FMath::Abs(L.Z) < 200000.f; }

const TArray<FCabinSpot>& CabinSpots()
{
    // (engine yaw: 0 front to rear, 180 back toward the drive, 90 toward the kitchen's side)
    static const TArray<FCabinSpot> All = {
        {TEXT("CabinFir"), TEXT("Cabin Douglas Fir"), CabinFir(), 0.f},
        {TEXT("CabinFront"), TEXT("Cabin Front Steps"), FVector(305.f, -330.f, ACabinSetting::GroundZ(305.f, -330.f)), 0.f},
        {TEXT("CabinRoom"), TEXT("Cabin Common Room"), FVector(300.f, 300.f, 0.f), 0.f},
        {TEXT("CabinKitchen"), TEXT("Cabin Kitchen"), FVector(430.f, 620.f, 0.f), 90.f},
        {TEXT("CabinRear"), TEXT("Cabin Rear Porch"), FVector(380.f, 850.f, 0.f), 0.f},
        {TEXT("CabinFire"), TEXT("Cabin Fire"), FVector(345.f, 1500.f, ACabinSetting::GroundZ(345.f, 1500.f)), 0.f},
    };
    return All;
}
int32 CabinSpotOf(const FString& Key) { return CabinSpots().IndexOfByPredicate([&](const FCabinSpot& S) { return Key == S.Key; }); }
FVector CabinSpotWorld(int32 I) { const TArray<FCabinSpot>& A = CabinSpots(); return CabinWorld((A.IsValidIndex(I) ? A[I] : A[0]).At + FVector(0, 0, 34.65f + 2.f)); }
FVector CabinRespawn(const FVector& World)
{
    if (const ACabinAwakening* A = ACabinAwakening::Active()) { FVector Safe; if (A->SafeSpot(Safe)) return Safe; }   // (2026-12-15, the activation)
    const FVector L = CabinLocal(World); int32 Near = 0; double Best = 1e30;
    for (int32 I = 0; I < CabinSpots().Num(); ++I) { const double D = FVector::DistSquared2D(CabinSpots()[I].At, L); if (D < Best) { Best = D; Near = I; } }
    return CabinSpotWorld(Near);
}

ACabinSetting::ACabinSetting()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}
ACabinSetting* ACabinSetting::Get(const UWorld* World)
{
    if (World) for (TActorIterator<ACabinSetting> It(const_cast<UWorld*>(World)); It; ++It) return *It;
    return nullptr;
}
ACabinSetting* ACabinSetting::Ready(UWorld* World)
{
    if (!World) return nullptr;
    if (ACabinSetting* Existing = Get(World)) return Existing;
    FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Stage = World->SpawnActor<ACabinSetting>(CabinOrigin(), FRotator::ZeroRotator, P);
    Stage->Build();   // (queued a piece a frame; Enter runs out what is left)
    return Stage;
}
ACabinSetting* ACabinSetting::Enter(UWorld* World)
{
    ACabinSetting* Stage = Ready(World);
    if (!Stage || Stage->bAwake) return Stage;
    const double T0 = FPlatformTime::Seconds(); const int32 Left = Stage->Steps.Num();
    while (Stage->Steps.Num()) Stage->RunStep();
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World, 0)); int32 Hidden = 0;
    for (TActorIterator<AActor> It(World); It; ++It)   // whatever stage stood goes dark, still and silent (as ACitySetting::Enter)
    {
        AActor* A = *It;
        if (A == Stage || A == Chuck || A->GetAttachParentActor() == Chuck || A->IsA<AController>() || A->IsA<APlayerCameraManager>() || A->IsA<AHUD>()) continue;
        const FString Class = A->GetClass()->GetName();
        if (Class.Contains(TEXT("CameraActor")) || Class.Contains(TEXT("AstralSummon")) || Class.Contains(TEXT("ChuckFlames"))) continue;
        TInlineComponentArray<UActorComponent*> Parts(A);
        auto Dark = [](UActorComponent* Part) { if (Part->IsA<ULightComponentBase>() || Part->IsA<UExponentialHeightFogComponent>() || Part->IsA<USkyAtmosphereComponent>() || Part->IsA<UVolumetricCloudComponent>()) Cast<USceneComponent>(Part)->SetVisibility(false); };
        if (A->IsA<AInfo>()) { for (auto* Part : Parts) Dark(Part); continue; }
        if (auto* Volume = Cast<APostProcessVolume>(A)) Volume->bEnabled = false;
        A->SetActorHiddenInGame(true); A->SetActorEnableCollision(false); A->SetActorTickEnabled(false);
        for (auto* Part : Parts)
        {
            if (auto* Audio = Cast<UAudioComponent>(Part)) Audio->Stop();
            else if (auto* Post = Cast<UPostProcessComponent>(Part)) Post->bEnabled = false;
            else Dark(Part);
            if (Part != A->GetRootComponent()) Part->SetComponentTickEnabled(false);
        }
        ++Hidden;
    }
    Stage->Wake();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_ENTER hidden=%d triangles=%d trees=%d lamps=%d mushrooms=%d missing=%d steps_left=%d seconds=%.2f"), Hidden, Stage->Triangles, Stage->Trees, Stage->Lamps.Num(), Stage->Caps.Num(), Stage->Missing, Left, FPlatformTime::Seconds() - T0);
    return Stage;
}

UProceduralMeshComponent* ACabinSetting::Emit(const TCHAR* Name, FMapSurf& S, const TCHAR* Material, bool bSolid, bool bShadow)
{
    const FString Path = Material[0] == TEXT('/') ? FString(Material) : FString::Printf(TEXT("/Game/Art/Cabin/%s.%s"), Material, Material);
    auto* M = LoadObject<UMaterialInterface>(nullptr, *Path); if (!M) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_CABIN_MISSING %s"), *Path); }
    auto* Mesh = NewObject<UProceduralMeshComponent>(this, FName(Name)); Mesh->SetupAttachment(RootComponent);
    Mesh->bUseComplexAsSimpleCollision = true; Mesh->bUseAsyncCooking = false; Mesh->RegisterComponent();
    Mesh->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, bSolid); Mesh->SetMaterial(0, M);
    Mesh->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); if (bSolid) Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    Mesh->SetCastShadow(bShadow); Mesh->bNeverDistanceCull = true; Triangles += S.T.Num() / 3;
    return Mesh;
}
UStaticMeshComponent* ACabinSetting::Place(const TCHAR* Mesh, const FVector& At, float Yaw, float Scale, bool bSolid, const FRotator& Tilt)
{
    auto* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Cabin/%s.%s"), Mesh, Mesh)); if (!M) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_CABIN_MISSING %s"), Mesh); return nullptr; }
    auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(M);
    const FVector G = CabinGrow::Grow(At); C->SetRelativeTransform(FTransform(FRotator(Tilt.Pitch, Yaw, Tilt.Roll), FVector(G.Y, G.X, G.Z), FVector(Scale)));
    C->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); if (bSolid) C->SetCollisionProfileName(TEXT("BlockAll"));
    C->RegisterComponent(); Triangles += M->GetNumTriangles(0);
    return C;
}
void ACabinSetting::Plant(const TCHAR* Mesh, const FVector& At, float Yaw, float Scale, float Roll)
{
    const FVector G = CabinGrow::Grow(At); Planted.FindOrAdd(FName(Mesh)).Add(FTransform(FRotator(0.f, Yaw, Roll), FVector(G.Y, G.X, G.Z), FVector(Scale)));
}
UPointLightComponent* ACabinSetting::Lamp(const FVector& At, const FLinearColor& Col, float Candelas, float Radius, bool bShadow, float Source)
{
    auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); const FVector G = CabinGrow::Grow(At); L->SetRelativeLocation(FVector(G.Y, G.X, G.Z)); L->SetMobility(EComponentMobility::Movable);
    L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(Candelas); L->SetAttenuationRadius(Radius); L->SetLightColor(Col); L->SetSourceRadius(Source); L->SetCastShadows(bShadow); L->SetVolumetricScatteringIntensity(.5f);
    L->RegisterComponent(); Lamps.Add(L);
    return L;
}
void ACabinSetting::Fire(const FVector& At, float Width, float Height)
{
    if (AChuckFlames* F = AChuckFlames::Get(GetWorld())) F->Add(this, CabinWorld(At), Width, Height);
    UPointLightComponent* L = Lamp(At + FVector(0, 0, Height * .6f), FLinearColor(1.f, .46f, .16f), Width * .42f, Width * 22.f, true, 10.f);
    Flickers.Add(L); FlickerBase.Add(L->Intensity);
}
void ACabinSetting::Loop(const TCHAR* Wave, const FVector& At, float Volume, float Reach)
{
    auto* W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s.%s"), Wave, Wave)); if (!W) { ++Missing; return; }
    W->bLooping = true; auto* A = NewObject<USoundAttenuation>(this); A->Attenuation.bAttenuate = A->Attenuation.bSpatialize = true; A->Attenuation.AttenuationShape = EAttenuationShape::Sphere; A->Attenuation.AttenuationShapeExtents = FVector(Reach * .15f, 0, 0); A->Attenuation.FalloffDistance = Reach;
    auto* C = NewObject<UAudioComponent>(this); C->SetupAttachment(RootComponent); const FVector G = CabinGrow::Grow(At); C->SetRelativeLocation(FVector(G.Y, G.X, G.Z)); C->bAutoActivate = false; C->bAutoDestroy = false; C->SetSound(W); C->AttenuationSettings = A; C->SetVolumeMultiplier(Volume); C->RegisterComponent(); Loops.Add(C);
}

void ACabinSetting::RunStep() { if (Steps.Num()) { TFunction<void()> Do = MoveTemp(Steps[0]); Steps.RemoveAt(0); Do(); } }

void ACabinSetting::Build()
{
    struct FParts { FMapSurf S, Look, Clear, Curtain, Block; };
    auto Put = [this](const TCHAR* Tag, TFunction<void(FParts&)> Fn)
    {
        Steps.Add([this, Tag, Fn]()
        {
            FParts P; Fn(P); auto Out = [&](const TCHAR* Part, FMapSurf& M, const TCHAR* Mat, bool bSolid, bool bShadow) { if (!M.V.Num()) return (UProceduralMeshComponent*)nullptr; CabinKit::Turn(M); return Emit(*FString::Printf(TEXT("Cabin%s%s"), Tag, Part), M, Mat, bSolid, bShadow); };
            Out(TEXT("Solid"), P.S, TEXT("M_CabinSurface"), true, true); Out(TEXT("Look"), P.Look, TEXT("M_CabinSurface"), false, true); Out(TEXT("Clear"), P.Clear, TEXT("M_CabinClear"), false, false); Out(TEXT("Curtain"), P.Curtain, TEXT("M_CabinCurtain"), false, true);
            if (auto* B = Out(TEXT("Block"), P.Block, TEXT("M_CabinSurface"), true, false)) B->SetVisibility(false);
        });
    };
    Steps.Add([this]() { BuildGround(); });
    Put(TEXT("Shell"), [this](FParts& P) { BuildShell(P.S, P.Look, P.Clear, P.Curtain, P.Block); });
    Put(TEXT("Porch"), [this](FParts& P) { BuildPorches(P.S, P.Look, P.Block); });
    Put(TEXT("Under"), [this](FParts& P) { BuildUnder(P.S, P.Look, P.Block); });
    Put(TEXT("Room"), [this](FParts& P) { BuildRoom(P.S, P.Look, P.Clear, P.Curtain); });
    Put(TEXT("Yard"), [this](FParts& P) { BuildYard(P.S, P.Look); BuildMushrooms(P.S); BuildStrings(P.Look); });
    Steps.Add([this]() { BuildWoods(); });
    Steps.Add([this]()
    {
        for (const TPair<FName, TArray<FTransform>>& G : Planted)
        {
            const FString N = G.Key.ToString(); const bool bDead = N == TEXT("SM_CabinFernDead"); const FString File = bDead ? FString(TEXT("SM_CabinSwordFern1")) : N; auto* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Cabin/%s.%s"), *File, *File)); if (!M) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_CABIN_MISSING %s"), *N); continue; }
            auto* C = NewObject<UInstancedStaticMeshComponent>(this, FName(*(TEXT("Plants_") + N))); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->NumCustomDataFloats = 0; if (bDead) if (auto* Brown = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Cabin/M_CabinDead.M_CabinDead"))) for (int32 Slot = 0; Slot < M->GetStaticMaterials().Num(); ++Slot) C->SetMaterial(Slot, Brown); else ++Missing;
            const bool bTree = N.Contains(TEXT("Fir")) || N.Contains(TEXT("Hem")) || N.Contains(TEXT("Pine")); if (!bTree) C->SetCullDistances(2600, 3400); C->bWorldPositionOffsetWritesVelocity = false;
            C->RegisterComponent(); C->AddInstances(G.Value, false); Plants.Add(G.Key, C); Triangles += M->GetNumTriangles(0) * G.Value.Num();
        }
        Planted.Empty();
    });
    Steps.Add([this]() { BuildLight(); });
}

void ACabinSetting::BuildLight()
{
    auto Attach = [&](USceneComponent* C, const FVector& At = FVector::ZeroVector, const FRotator& Rot = FRotator::ZeroRotator) { C->SetupAttachment(RootComponent); C->SetRelativeLocationAndRotation(At, Rot); C->SetVisibility(false); C->RegisterComponent(); Night.Add(C); };
    // ---- the sky: a clear moonless night, its stars the only light over the trees (a faint cold fill, for the eye)
    {
        FMapSurf Dome; constexpr int32 Segs = 48, Bands = 24; constexpr float Rad = 600000.f; TArray<TArray<int32>> Grid; Grid.SetNum(Bands + 1);
        for (int32 I = 0; I <= Bands; ++I) for (int32 J = 0; J <= Segs; ++J) { const float Th = PI * (-.5f + float(I) / Bands) * .999f, Ph = UE_TWO_PI * J / Segs; const FVector D(FMath::Cos(Ph) * FMath::Cos(Th), FMath::Sin(Ph) * FMath::Cos(Th), FMath::Sin(Th)); Grid[I].Add(Dome.Vert(D * Rad, -D, FVector2D::ZeroVector, FColor::White)); }
        for (int32 I = 0; I < Bands; ++I) for (int32 J = 0; J < Segs; ++J) Dome.Quad(Grid[I][J], Grid[I][J + 1], Grid[I + 1][J + 1], Grid[I + 1][J]);
        auto* M = Emit(TEXT("CabinSky"), Dome, TEXT("M_CabinSky"), false, false); M->SetBoundsScale(4.f); M->SetVisibility(false); Night.Add(M);
    }
    auto* Star = NewObject<UDirectionalLightComponent>(this); Star->SetMobility(EComponentMobility::Movable); Star->SetAtmosphereSunLight(false); Star->SetForwardShadingPriority(1); Star->SetIntensity(.24f); Star->SetLightColor(FLinearColor(.5f, .66f, 1.f)); Star->DynamicShadowDistanceMovableLight = 5000; Attach(Star, FVector::ZeroVector, FRotator(-58.f, -140.f, 0.f));
    auto* Sky = NewObject<USkyLightComponent>(this); Sky->SetMobility(EComponentMobility::Movable); Sky->bRealTimeCapture = false; Sky->SourceType = ESkyLightSourceType::SLS_CapturedScene; Sky->SkyDistanceThreshold = 150000.f; Sky->SetIntensity(3.2f); Sky->SetLightColor(FLinearColor(.75f, .86f, 1.f)); Sky->bLowerHemisphereIsBlack = true; Sky->SetLowerHemisphereColor(FLinearColor(.002f, .0025f, .004f)); Attach(Sky); SkyFill = Sky;
    auto* Fog = NewObject<UExponentialHeightFogComponent>(this); Fog->SetFogDensity(.018f); Fog->SetFogHeightFalloff(.12f); Fog->SetFogMaxOpacity(.5f); Fog->SetStartDistance(500.f); Fog->SetFogInscatteringColor(FLinearColor(.0035f, .0055f, .011f)); Fog->SetFogCutoffDistance(60000.f);
    Fog->SetVolumetricFog(true); Fog->SetVolumetricFogScatteringDistribution(.4f); Fog->SetVolumetricFogExtinctionScale(.55f); Fog->SetVolumetricFogDistance(4500.f); Fog->SetVolumetricFogAlbedo(FColor(150, 160, 175)); Attach(Fog, FVector(0, 0, -140.f));
    NightLook = NewObject<UPostProcessComponent>(this); NightLook->bUnbound = true; NightLook->bEnabled = false; NightLook->Priority = 60.f; FPostProcessSettings& P = NightLook->Settings;
    P.bOverride_AutoExposureMethod = true; P.AutoExposureMethod = AEM_Histogram; P.bOverride_AutoExposureMinBrightness = true; P.AutoExposureMinBrightness = .12f; P.bOverride_AutoExposureMaxBrightness = true; P.AutoExposureMaxBrightness = 1.6f; P.bOverride_AutoExposureBias = true; P.AutoExposureBias = -1.1f;
    P.bOverride_BloomIntensity = true; P.BloomIntensity = .9f; P.bOverride_BloomThreshold = true; P.BloomThreshold = .8f; P.bOverride_VignetteIntensity = true; P.VignetteIntensity = .4f; P.bOverride_ColorContrast = true; P.ColorContrast = FVector4(1, 1, 1, 1.06f);
    Attach(NightLook); NightLook->SetVisibility(true);
    // ---- the room's lamps: the four globes, the floor lamp, the swing-arm lamp, the stove's fire
    const FLinearColor Warm(1.f, .78f, .54f);
    for (const FVector& G : {FVector(Cabin::SlotL, 368.f, 186.f), FVector(Cabin::SlotX, 368.f, 186.f), FVector(Cabin::SlotX, 505.f, 186.f), FVector(Cabin::SlotX, 611.f, 186.f)}) Lamp(G, Warm, 3.2f, 640.f, true, 12.f);
    Lamp(FVector(352.f, 520.f, 262.f), Warm, .45f, 260.f, false, 10.f);   // (what the ceiling throws back into the loft)
    Lamp(FVector(582.f, 372.f, 132.f), Warm, 1.2f, 300.f, false, 8.f); Lamp(FVector(39.f, 462.f, 170.f), Warm, 1.4f, 320.f, false, 8.f); Lamp(FVector(106.f, 522.f, 69.f), FLinearColor(1.f, .12f, .3f), .22f, 170.f, false, 6.f);
    Lamp(FVector(222.f, 462.f, 50.f), FLinearColor(1.f, .4f, .12f), 2.2f, 380.f, false, 12.f); Flickers.Add(Lamps.Last()); FlickerBase.Add(Lamps.Last()->Intensity);
    if (AChuckFlames* F = AChuckFlames::Get(GetWorld())) F->Add(this, CabinWorld(FVector(222.f, 494.f, 39.f)), 24.f, 20.f);
    Loop(TEXT("SFX_FeyFireLoop_00"), FVector(222.f, 480.f, 50.f), .3f, 420.f); Loop(TEXT("SFX_FallWind_00"), FVector(1500.f, 400.f, 900.f), .12f, 9000.f);
}

void ACabinSetting::Wake()
{
    bAwake = true; for (USceneComponent* C : Night) if (C) C->SetVisibility(true); if (NightLook) NightLook->bEnabled = true;
    for (UAudioComponent* A : Loops) if (A) A->Play();
    FTimerHandle Capture; TWeakObjectPtr<USkyLightComponent> Sky = SkyFill; GetWorldTimerManager().SetTimer(Capture, [Sky]() { if (Sky.IsValid()) Sky->RecaptureSky(); }, .3f, false);
    NextWink = GetWorld()->GetTimeSeconds() + 6.f;
    AChultFoliageFade::Spawn(GetWorld());   // (2026-12-15, the user) the undergrowth goes see-through round him, as Chult's
    SpawnEntities();
    ACabinAwakening::Spawn(this);   // (2026-12-15) the activation, armed once all four are heard
}

void ACabinSetting::Tick(float Dt)
{
    Super::Tick(Dt);
    if (Steps.Num()) { RunStep(); return; }
    if (!bAwake) return;
    const float T = GetWorld()->GetTimeSeconds();
    for (int32 I = 0; I < Flickers.Num(); ++I) if (Flickers[I]) Flickers[I]->SetIntensity(FlickerBase[I] * (.86f + .1f * FMath::PerlinNoise1D(T * 3.1f + I * 17.f) * 2.f + .08f * FMath::PerlinNoise1D(T * 9.7f + I * 5.f) * 2.f));
    TickEntities(T);
    for (int32 I = 0; I < Caps.Num(); ++I)   // the solar mushrooms: each slowly through the colours, out of step
    {
        const FLinearColor C = FLinearColor(360.f * FMath::Frac(T / 21.f + CapPhase[I]), .86f, 1.f).HSVToLinearRGB(); if (Caps[I]) Caps[I]->SetVectorParameterValue(TEXT("Color"), C); if (CapLights.IsValidIndex(I) && CapLights[I]) CapLights[I]->SetLightColor(C);
    }
    // the goose over the counter: one eye, once in a while, if he is in the room with it ("did it just wink?")
    const APawn* Chuck = UGameplayStatics::GetPlayerPawn(this, 0); if (!GooseLid || !Chuck) return;
    const FVector L = CabinLocal(Chuck->GetActorLocation()); const bool bNear = L.X > 60.f && L.X < 600.f && L.Y > 250.f && L.Y < 560.f && L.Z > -20.f;
    if (WinkAt >= 0.f) { if (T - WinkAt > .22f) { GooseLid->SetVisibility(false); WinkAt = -1.f; NextWink = T + FMath::FRandRange(18.f, 45.f); } }
    else if (bNear && T > NextWink) { WinkAt = T; ++Winks; GooseLid->SetVisibility(true); UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_WINK n=%d"), Winks); }
}
