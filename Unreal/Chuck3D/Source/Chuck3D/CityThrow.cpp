#include "CityThrow.h"
#include "DockGameMode.h"
#include "CitySetting.h"
#include "FeyZephyros.h"
#include "FeyTowerInside.h"
#include "FeyTower.h"
#include "FeywildSetting.h"
#include "FeyMesh.h"
#include "AstralSummon.h"
#include "ChuckCharacter.h"
#include "ChuckClipData.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"

// Zephyros' throw into the rainy city (Claude, 2026-12-08; CityThrow.h). The pattern is PhlegethosFall.cpp's: the clock
// drives everything, Chuck is placed and posed each frame, the cuts land on the beats.
using namespace City;

namespace
{
    float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    float Span(float T, float A, float B) { return FMath::Clamp((T - A) / (B - A), 0.f, 1.f); }
    using F = ACityThrow;
    const TCHAR* ShotName(float T)
    {
        return T < F::Wind ? TEXT("Scoop") : T < F::Outside ? TEXT("Throw") : T < F::Flight ? TEXT("Tower") : T < 16.5f ? TEXT("FlightSide") : T < 21.5f ? TEXT("FlightAhead")
            : T < 26.5f ? TEXT("FlightAbove") : T < F::Hit ? TEXT("FlightWide") : T < F::Descent ? TEXT("Hit") : T < 37.5f ? TEXT("Canyon") : T < F::Impact ? TEXT("Down")
            : T < F::Drag ? TEXT("Sidewalk") : TEXT("Drag");
    }
    const float ShotTimes[] = {1.f, 2.8f, 4.4f, 5.1f, 7.5f, 9.5f, 13.f, 17.5f, 20.f, 24.f, 28.f, 31.2f, 32.3f, 35.f, 39.f, 41.f, 42.2f, 44.f, 46.4f, 50.f, 54.f};
    constexpr float Half = 34.65f;
    // The flight's line: along +X over the street, from far back up the street's axis.
    const FVector FlightStart(-90000.f, 0.f, ACityThrow::FlightZ);
    // Down the street: from high over its start to the sidewalk.
    const FVector DescentStart(-7400.f, -200.f, 5600.f);
}

ACityThrow::ACityThrow()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PrePhysics;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ACityThrow* ACityThrow::Start(AChuckCharacter* Chuck, AFeyZephyros* Zephyros)
{
    UWorld* World = Chuck ? Chuck->GetWorld() : nullptr;
    if (!World) return nullptr;
    auto* Scene = World->SpawnActor<ACityThrow>(Chuck->GetActorLocation(), FRotator::ZeroRotator);
    Scene->Chuck = Chuck;
    Scene->Zephyros = Zephyros;
    Chuck->AddTickPrerequisiteActor(Scene);
    Scene->Camera = World->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator);
    Scene->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->SetViewTarget(Scene->Camera);
    // The window over the desk he throws him through, and the tower's axis and foot (the far shot).
    const FeyTowerInside::FLayout& L = FeyTowerInside::Layout();
    FVector Best = L.DeskC + FVector(0, 0, 1400.f); float BestD = 1e12f;
    for (const FVector& W : L.StudyWindows) { const float D = static_cast<float>(FVector::DistSquared2D(W, L.DeskC)); if (D < BestD) { BestD = D; Best = W; } }
    Scene->Window = FeyWorld(Best);
    Scene->Out = (Scene->Window - FeyWorld(L.Hub)).GetSafeNormal2D();
    Scene->TowerFoot = FeyWorld(L.Hub);
    if (Zephyros) Zephyros->BeginThrow(Scene->Window);
    // (2026-12-08) The user's own track for the throw (Tools/import_city_music.py), from the scene's start: its first swell
    // meets the wind-up. The Feywild's music goes, and the region music waits for the scene's end (DockGameMode).
    if (auto* Mode = World->GetAuthGameMode<ADockGameMode>()) Mode->FadeOutMusic(1.5f);
    if (auto* Song = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SW_CityThrow.SW_CityThrow")))
        Scene->Music = UGameplayStatics::CreateSound2D(World, Song, .6f, 1.f, 0.f, nullptr, false, false);
    if (Scene->Music) Scene->Music->Play();
    if (auto* Wave = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FallRush_00.SFX_FallRush_00")))
        Scene->Air = UGameplayStatics::CreateSound2D(World, Wave, 0.f, 1.f, 0.f, nullptr, false, false);
    Scene->ThudSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FallThud_00.SFX_FallThud_00"));
    Scene->LandSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_Land_02.SFX_Land_02"));
    // the speck the far shot sees (he is too small at that distance to be more than a dot)
    Scene->Speck = NewObject<UStaticMeshComponent>(Scene, TEXT("Speck"));
    Scene->Speck->SetupAttachment(Scene->RootComponent); Scene->Speck->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    Scene->Speck->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_Dark.M_Dark")));
    Scene->Speck->SetCollisionEnabled(ECollisionEnabled::NoCollision); Scene->Speck->SetCastShadow(false);
    Scene->Speck->SetUsingAbsoluteLocation(true); Scene->Speck->SetWorldScale3D(FVector(1.1f)); Scene->Speck->SetVisibility(false);
    Scene->Speck->RegisterComponent();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_START music=%d zephyros=%d window=%s out=%s"), Scene->Music != nullptr, Zephyros != nullptr, *FeyLocal(Scene->Window).ToCompactString(), *Scene->Out.ToCompactString());
    return Scene;
}

bool ACityThrow::IsMusicPlaying() const { return Music && Music->IsPlaying(); }

void ACityThrow::Skip()
{
    if (bSkipping || bFinished) return;
    SkipAt = Clock; bSkipping = true;
    if (auto* PC = Chuck.IsValid() ? Cast<APlayerController>(Chuck->GetController()) : nullptr)
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, .45f, FLinearColor::Black, false, true);
    if (Music) Music->FadeOut(.5f, 0.f);
    if (Air) Air->FadeOut(.3f, 0.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_SKIP at=%.2f"), Clock);
}

FVector ACityThrow::FlightAt(float T) const
{
    // Level at first, then slowly dropping; the speed bleeding from 32 to 19 m/s; a slow weave.
    const float S = FMath::Clamp(T - Flight, 0.f, Hit - Flight);
    const float V0 = 3200.f, V1 = 1900.f, D = Hit - Flight;
    const float X = V0 * S + (V1 - V0) * S * S / (2.f * D);
    const float U = S / D;
    const float Drop = 2600.f * FMath::Square(FMath::Max(0.f, U - .25f) / .75f);
    return CityWorld(FlightStart + FVector(X, 260.f * FMath::Sin(S * .35f), -Drop + 90.f * FMath::Sin(S * .8f)));
}

FVector ACityThrow::DescentAt(float T) const
{
    const float S = Span(T, Descent, Impact);
    const FVector To = ImpactAt + FVector(0, 0, 14.f);
    const float X = FMath::Lerp(DescentStart.X, To.X, 1.f - FMath::Square(1.f - S));
    const float Y = FMath::Lerp(DescentStart.Y, To.Y, S);
    const float Z = FMath::Lerp(DescentStart.Z, To.Z, S * S * (.4f + .6f * S));
    return CityWorld(FVector(X, Y, Z + Half * (1.f - S)));
}

FVector ACityThrow::Target() const
{
    const AChuckCharacter* C = Chuck.Get();
    return C ? C->GetMesh()->GetComponentLocation() + C->GetMesh()->GetComponentQuat().RotateVector(FVector(0, 0, 32.f)) : FVector::ZeroVector;
}

void ACityThrow::Aim(const FVector& From, const FVector& At, float FocalMM, float FStop)
{
    UCameraComponent* Lens = Camera->GetCameraComponent();
    Camera->SetActorLocationAndRotation(From, (At - From).Rotation());
    Lens->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(36.f / (2.f * FocalMM))));
    FPostProcessSettings& P = Lens->PostProcessSettings;
    Lens->PostProcessBlendWeight = 1.f;
    P.bOverride_DepthOfFieldFstop = true; P.DepthOfFieldFstop = FStop;
    P.bOverride_DepthOfFieldFocalDistance = true; P.DepthOfFieldFocalDistance = FMath::Max(10.f, static_cast<float>(FVector::Dist(From, At)));
    P.bOverride_DepthOfFieldSensorWidth = true; P.DepthOfFieldSensorWidth = 36.f;
}

void ACityThrow::BuildFlight()
{
    // The sky between worlds and what hangs in it: Astral blocks, and pieces of a modern city, more of them as he goes on.
    FlightSet = NewObject<USceneComponent>(this, TEXT("FlightSet"));
    FlightSet->SetupAttachment(RootComponent); FlightSet->SetUsingAbsoluteLocation(true); FlightSet->SetWorldLocation(CityWorld(FlightStart)); FlightSet->RegisterComponent();
    UMaterialInterface* Void = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityVoid.M_CityVoid"));
    UMaterialInterface* Street = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"));
    UMaterialInterface* Depth = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_AstralDepth.M_AstralDepth"));
    auto Emit = [&](const TCHAR* Name, FMapSurf& S, UMaterialInterface* M, const FVector& At) -> UProceduralMeshComponent*
    {
        auto* Mesh = NewObject<UProceduralMeshComponent>(this, FName(Name));
        Mesh->SetupAttachment(FlightSet); Mesh->SetUsingAbsoluteLocation(true); Mesh->SetUsingAbsoluteRotation(true);
        Mesh->bUseAsyncCooking = false; Mesh->RegisterComponent();
        Mesh->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false);
        Mesh->SetMaterial(0, M); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(true); Mesh->bNeverDistanceCull = true;
        Mesh->SetWorldLocation(At);
        return Mesh;
    };
    {   // the sky: a sphere round the whole line, facing in
        FMapSurf Dome; constexpr int32 Segs = 48, Bands = 24; constexpr float Rad = 250000.f;
        TArray<TArray<int32>> Grid; Grid.SetNum(Bands + 1);
        for (int32 I = 0; I <= Bands; ++I)
            for (int32 J = 0; J <= Segs; ++J)
            {
                const float Th = PI * (-.5f + float(I) / Bands) * .999f, Ph = 2.f * PI * J / Segs;
                const FVector D(FMath::Cos(Ph) * FMath::Cos(Th), FMath::Sin(Ph) * FMath::Cos(Th), FMath::Sin(Th));
                Grid[I].Add(Dome.Vert(D * Rad, -D, FVector2D::ZeroVector, FColor::White));
            }
        for (int32 I = 0; I < Bands; ++I) for (int32 J = 0; J < Segs; ++J) Dome.Quad(Grid[I][J], Grid[I][J + 1], Grid[I + 1][J + 1], Grid[I + 1][J]);
        auto* Sky = Emit(TEXT("ThrowVoid"), Dome, Void, (FlightAt(Flight) + FlightAt(Hit)) * .5f);
        Sky->SetCastShadow(false); Sky->SetBoundsScale(4.f);
    }
    // the dusk light on the pieces
    FlightLight = NewObject<UDirectionalLightComponent>(this, TEXT("FlightLight"));
    FlightLight->SetupAttachment(FlightSet); FlightLight->SetUsingAbsoluteRotation(true); FlightLight->SetMobility(EComponentMobility::Movable);
    FlightLight->SetIntensity(3.2f); FlightLight->SetLightColor(FLinearColor(1.f, .78f, .6f)); FlightLight->SetAtmosphereSunLight(false);
    FlightLight->DynamicShadowDistanceMovableLight = 8000.f;
    FlightLight->SetWorldRotation(FRotator(-25.f, 20.f, 0.f));
    FlightLight->RegisterComponent();
    auto K = [](uint8 Kind, float R, float G, float B) { return FColor(uint8(R * 255.f), uint8(G * 255.f), uint8(B * 255.f), uint8(12 + 25 * Kind)); };
    FRandomStream R(1208);
    auto Piece = [&](int32 Kind, FMapSurf& S)
    {
        switch (Kind)
        {
        case 0: case 1:   // a wall with office windows (brick or stone), a broken top edge
        {
            const float W = R.FRandRange(500.f, 1100.f), H = R.FRandRange(450.f, 900.f);
            const FColor Wall = Kind == 0 ? K(2, .9f, .85f, .8f) : K(3, .85f, .83f, .8f);
            S.Box(FVector::ZeroVector, FVector(20.f, W * .5f, H * .5f), 0.f, Wall);
            for (const float Sd : {-1.f, 1.f})
            {
                const int32 Cols = FMath::Max(1, FMath::FloorToInt(W / 260.f)), Rows = FMath::Max(1, FMath::FloorToInt(H / 340.f));
                const FVector Nn(Sd, 0, 0);
                const int32 I0 = S.Vert(FVector(Sd * 21.f, -Cols * 130.f, -Rows * 170.f), Nn, FVector2D(0, 0), K(5, .1f, .1f, .1f)), I1 = S.Vert(FVector(Sd * 21.f, Cols * 130.f, -Rows * 170.f), Nn, FVector2D(Cols, 0), K(5, .1f, .1f, .1f));
                const int32 I2 = S.Vert(FVector(Sd * 21.f, Cols * 130.f, Rows * 170.f), Nn, FVector2D(Cols, Rows), K(5, .1f, .1f, .1f)), I3 = S.Vert(FVector(Sd * 21.f, -Cols * 130.f, Rows * 170.f), Nn, FVector2D(0, Rows), K(5, .1f, .1f, .1f));
                S.TriFacing(I0, I1, I2, Nn); S.TriFacing(I0, I2, I3, Nn);
            }
            for (int32 J = 0; J < 5; ++J) S.Box(FVector(0, R.FRandRange(-W * .45f, W * .45f), H * .5f + R.FRandRange(10.f, 60.f)), FVector(22.f, R.FRandRange(30.f, 90.f), R.FRandRange(20.f, 70.f)), R.FRandRange(-20.f, 20.f), Wall);
            break;
        }
        case 2:   // a slab of road with its curb and a strip of sidewalk
        {
            S.Box(FVector(0, -60.f, 0), FVector(260.f, 300.f, 20.f), 0.f, K(0, .5f, .5f, .5f));
            S.Box(FVector(0, 255.f, 8.f), FVector(260.f, 15.f, 28.f), 0.f, K(3, .82f, .82f, .8f));
            S.Box(FVector(0, 380.f, 8.f), FVector(260.f, 110.f, 28.f), 0.f, K(1, 1.f, 1.f, 1.f));
            S.Box(FVector(0, -200.f, 20.5f), FVector(240.f, 5.f, .5f), 0.f, K(7, .8f, .58f, .08f));
            break;
        }
        case 3:   // a lamp post, its lamp lit
        {
            S.Box(FVector(0, 0, 0), FVector(7.f, 7.f, 300.f), 0.f, K(4, .05f, .05f, .06f));
            S.Box(FVector(0, 80.f, 300.f), FVector(5.f, 80.f, 4.f), 0.f, K(4, .05f, .05f, .06f));
            S.Box(FVector(0, 160.f, 285.f), FVector(16.f, 16.f, 12.f), 0.f, K(6, 1.f, .7f, .38f));
            break;
        }
        case 4:   // a street sign on its pole
        {
            S.Box(FVector(0, 0, 0), FVector(5.f, 5.f, 220.f), 0.f, K(4, .3f, .32f, .33f));
            S.Box(FVector(0, 0, 200.f), FVector(3.f, 90.f, 22.f), 0.f, K(7, .05f, .3f, .14f));
            S.Box(FVector(0, 0, 200.f), FVector(3.5f, 82.f, 2.f), 0.f, K(7, .85f, .85f, .82f));
            break;
        }
        case 5:   // a fire hydrant
        {
            S.Box(FVector(0, 0, 0), FVector(14.f, 14.f, 40.f), 0.f, K(4, .5f, .08f, .05f));
            S.Box(FVector(0, 0, 44.f), FVector(10.f, 10.f, 6.f), 0.f, K(4, .5f, .08f, .05f));
            S.Box(FVector(0, 0, 12.f), FVector(22.f, 6.f, 6.f), 0.f, K(4, .5f, .08f, .05f));
            break;
        }
        case 6:   // a fire escape's landing and stair
        {
            S.Box(FVector::ZeroVector, FVector(220.f, 65.f, 3.f), 0.f, K(4, .05f, .055f, .06f));
            for (const float Y : {-65.f, 65.f}) S.Box(FVector(0, Y, 48.f), FVector(220.f, 2.f, 2.f), 0.f, K(4, .05f, .055f, .06f));
            for (int32 St = 0; St < 9; ++St) S.Box(FVector(-200.f + St * 40.f, 0.f, -40.f - St * 32.f), FVector(16.f, 55.f, 2.f), 0.f, K(4, .05f, .055f, .06f));
            break;
        }
        default:  // a chunk of concrete with rebar
        {
            S.Box(FVector::ZeroVector, FVector(R.FRandRange(90.f, 200.f), R.FRandRange(90.f, 200.f), R.FRandRange(50.f, 120.f)), R.FRandRange(0.f, 90.f), K(9, .45f, .44f, .42f));
            for (int32 J = 0; J < 4; ++J) S.Box(FVector(R.FRandRange(-60.f, 60.f), R.FRandRange(-60.f, 60.f), 120.f), FVector(2.f, 2.f, R.FRandRange(40.f, 90.f)), R.FRandRange(0.f, 90.f), K(4, .3f, .14f, .07f));
            break;
        }
        }
    };
    // Along the line: one every third of a second each side, never on it (he passes them), mostly blocks at first.
    int32 Ix = 0;
    for (float T = Flight + .6f; T < Hit - .4f; T += .3f)
    {
        const FVector At = FlightAt(T);
        const float CityK = FMath::Lerp(.1f, .8f, Ease(Span(T, Flight + 3.f, Hit - 2.f)));
        for (int32 Rep = 0; Rep < 2; ++Rep)
        {
            const float Side = (R.FRand() < .5f ? -1.f : 1.f) * R.FRandRange(500.f, 5000.f);
            const float Up = R.FRandRange(-3000.f, 2600.f);
            if (FMath::Abs(Side) < 700.f && FMath::Abs(Up) < 700.f) continue;
            const FVector P = At + FVector(R.FRandRange(-600.f, 600.f), Side, Up);
            FMapSurf S; UMaterialInterface* M;
            if (R.FRand() > CityK)
            {
                const float E = R.FRandRange(150.f, 650.f);
                S.Box(FVector::ZeroVector, FVector(E), 0.f, FColor::White); M = Depth; ++Blocks;
            }
            else { Piece(R.RandRange(0, 7), S); M = Street; ++Fragments_; }
            auto* Mesh = Emit(*FString::Printf(TEXT("ThrowPiece%d"), Ix++), S, M, P);
            Mesh->SetWorldRotation(FRotator(R.FRandRange(-40.f, 40.f), R.FRandRange(0.f, 360.f), R.FRandRange(-40.f, 40.f)));
            FDrift D; D.C = Mesh; D.Home = P; D.Spin = FRotator(R.FRandRange(-6.f, 6.f), R.FRandRange(-9.f, 9.f), R.FRandRange(-6.f, 6.f)); D.Bob = FVector(R.FRandRange(-30.f, 30.f), R.FRandRange(-30.f, 30.f), R.FRandRange(-40.f, 40.f));
            Drifts.Add(D);
        }
    }
    {   // the wall he hits: square across his line, a little ahead of where he is at Hit
        FMapSurf S;
        const FColor Wall = K(2, .95f, .88f, .8f);
        S.Box(FVector::ZeroVector, FVector(25.f, 450.f, 380.f), 0.f, Wall);
        const FVector Nn(-1, 0, 0);
        const int32 I0 = S.Vert(FVector(-26.f, -390.f, -340.f), Nn, FVector2D(0, 0), K(5, .08f, .09f, .1f)), I1 = S.Vert(FVector(-26.f, 390.f, -340.f), Nn, FVector2D(3, 0), K(5, .08f, .09f, .1f));
        const int32 I2 = S.Vert(FVector(-26.f, 390.f, 340.f), Nn, FVector2D(3, 2), K(5, .08f, .09f, .1f)), I3 = S.Vert(FVector(-26.f, -390.f, 340.f), Nn, FVector2D(0, 2), K(5, .08f, .09f, .1f));
        S.TriFacing(I0, I1, I2, Nn); S.TriFacing(I0, I2, I3, Nn);
        auto* Mesh = Emit(TEXT("ThrowHitWall"), S, Street, FlightAt(Hit) + FVector(Half + 30.f, 120.f, -60.f));
        Mesh->SetWorldRotation(FRotator(0.f, 8.f, 4.f));
        ++Fragments_;
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_FLIGHT blocks=%d fragments=%d void=%d street=%d depth=%d"), Blocks, Fragments_, Void != nullptr, Street != nullptr, Depth != nullptr);
}

void ACityThrow::UpdateChuck(float Dt)
{
    AChuckCharacter* C = Chuck.Get();
    if (!C) return;
    using EClip = AChuckCharacter::EClip;
    const float T = Clock;
    AFeyZephyros* Z = Zephyros.Get();
    if (T < Release)
    {
        // On the desk until the palm is under him; then on the palm, facing the giant's face.
        FVector At = C->GetActorLocation();
        FRotator Rot = C->GetActorRotation();
        FVector Palm, Up;
        if (Z && T >= Lift - .25f && Z->GetPalm(Palm, Up))
        {
            const float Settle = Ease(Span(T, Lift - .25f, Lift + .1f));
            At = FMath::Lerp(At, Palm + FVector(0, 0, Half + 1.f), Settle);
            const FVector ToFace = (Z->GetHead() - At).GetSafeNormal2D();
            if (!ToFace.IsNearlyZero()) Rot = FMath::RInterpTo(Rot, FRotator(0.f, ToFace.Rotation().Yaw, 0.f), Dt, 3.f);
            ReleaseAt = At;
        }
        else if (Z)
        {
            const FVector ToFace = (Z->GetHead() - At).GetSafeNormal2D();
            if (!ToFace.IsNearlyZero()) Rot = FMath::RInterpTo(Rot, FRotator(0.f, ToFace.Rotation().Yaw, 0.f), Dt, 2.f);
        }
        C->SetActorLocationAndRotation(At, Rot);
        if (C->Base != EClip::Idle) C->SetClip(EClip::Idle, 0, .3f); else C->BaseTime += Dt;
        if (ReleaseV.IsZero() || T < Release) ReleaseV = (Window - At).GetSafeNormal() * 2800.f;
        return;
    }
    if (T < Outside)
    {
        // Flung out through the glass, tumbling.
        const float S = T - Release;
        const FVector At = ReleaseAt + ReleaseV * S;
        C->SetActorLocationAndRotation(At, FRotator(-30.f - 400.f * S, ReleaseV.Rotation().Yaw, 200.f * S));
        if (C->Base != EClip::FallFlail) C->SetClip(EClip::FallFlail, 0, .1f); else C->BaseTime += Dt;
        return;
    }
    if (T < Flight)
    {
        // Out of sight (the far shot shows the speck); kept by the window so nothing near him unloads.
        C->SetActorLocation(Window);
        return;
    }
    if (T < Hit)
    {
        // Flying level, belly down, his head the way he goes, turning slowly over and back.
        const float S = T - Flight;
        const float Roll = 25.f * FMath::Sin(S * .55f) + 10.f * FMath::Sin(S * 1.7f);
        C->SetActorLocationAndRotation(FlightAt(T), FRotator(-90.f + 8.f * FMath::Sin(S * .9f), 0.f, Roll));
        if (C->Base != EClip::JumpLoop) C->SetClip(EClip::JumpLoop, 0, .3f);
        C->BaseTime += Dt * .45f;
        return;
    }
    if (T < Descent)
    {
        // Off the wall: knocked back and dropping, tumbling.
        const float S = T - Hit;
        const FVector At = FlightAt(Hit) + FVector(-320.f * S + 120.f * S * S, 0.f, -650.f * S * S);
        C->SetActorLocationAndRotation(At, FRotator(60.f - 300.f * S, 180.f, 140.f * S));
        if (C->Base != EClip::FallFlail) C->SetClip(EClip::FallFlail, 0, .05f); else C->BaseTime += Dt;
        return;
    }
    if (T < Impact)
    {
        // Down the street canyon, tumbling less as he goes.
        const float S = Span(T, Descent, Impact);
        const float Tumble = 1.f - Ease(S * 1.2f);
        C->SetActorLocationAndRotation(DescentAt(T), FRotator(-70.f + 120.f * Tumble * FMath::Sin(T * 2.1f), 10.f + 60.f * Tumble * FMath::Sin(T * 1.3f), 30.f * FMath::Sin(T * 1.7f)));
        if (C->Base != EClip::FallFlail) C->SetClip(EClip::FallFlail, 0, .2f); else C->BaseTime += Dt;
        return;
    }
    const float Rise = Summon + AAstralSummon::SummonPeak;
    if (T < Rise - .11f)
    {
        // Flat on his front on the wet slabs: a hard bounce and a short skid, then still.
        const float Since = T - Impact;
        const float Lift_ = Since < .3f ? 24.f * FMath::Sin(PI * Since / .3f) : Since < .46f ? 6.f * FMath::Sin(PI * (Since - .3f) / .16f) : 0.f;
        const FVector Skid(40.f * (1.f - FMath::Exp(-Since * 7.f)), 0.f, 0.f);
        if (C->Base != EClip::Hang) C->SetClip(EClip::Hang, 0, .06f);
        C->BaseTime = 0;
        const float Settle = FMath::Exp(-Since * 4.5f);
        C->SetActorLocationAndRotation(CityWorld(ImpactAt + Skid + FVector(0, 0, 14.f + Lift_)), FRotator(-90.f + 10.f * Settle * FMath::Sin(Since * 22.f), 8.f * (1.f - Settle), 14.f + 20.f * Settle * FMath::Cos(Since * 17.f)));
        return;
    }
    // Back on his feet by the curbside bin: he looks left, right, then back, and takes his drag.
    const float TurnLength = C->Clips[static_cast<int32>(EClip::TurnLeft90)]->GetPlayLength();
    auto Turn = [&](float From, float Start, float Delta)
    {
        const float Frame = FMath::Clamp((T - Start) * 30.f, 0.f, static_cast<float>(ChuckClipData::TurnYawFrames));
        const int32 I = FMath::Min(FMath::FloorToInt(Frame), ChuckClipData::TurnYawFrames - 1);
        return From + FMath::Lerp(ChuckClipData::TurnYaw[I], ChuckClipData::TurnYaw[I + 1], Frame - I) / 90.f * Delta;
    };
    constexpr float LookLeft = Look + .2f, LookRight = Look + 1.6f, LookBack = Look + 3.0f;
    float Yaw = SpotYaw;
    if (T >= LookBack) Yaw = Turn(SpotYaw + 60.f, LookBack, -60.f);
    else if (T >= LookRight) Yaw = Turn(SpotYaw - 70.f, LookRight, 130.f);
    else if (T >= LookLeft) Yaw = Turn(SpotYaw, LookLeft, -70.f);
    C->SetActorLocationAndRotation(CitySpawn(), FRotator(0, Yaw, 0));
    const float Clip = C->Clips[static_cast<int32>(EClip::Summon)]->GetPlayLength();
    if (T < Rise) { if (C->Base != EClip::Summon) C->SetClip(EClip::Summon, 0, 0.f); C->BaseTime = 0; }
    else if (T < Rise + Clip) { C->BaseTime = T - Rise; }
    else if (T >= LookLeft && T < LookLeft + TurnLength) { if (C->Base != EClip::TurnLeft90) C->SetClip(EClip::TurnLeft90, 0, .15f); C->BaseTime = T - LookLeft; }
    else if (T >= LookRight && T < LookRight + TurnLength) { if (C->Base != EClip::TurnRight90) C->SetClip(EClip::TurnRight90, 0, .15f); C->BaseTime = T - LookRight; }
    else if (T >= LookBack && T < LookBack + TurnLength) { if (C->Base != EClip::TurnLeft90) C->SetClip(EClip::TurnLeft90, 0, .15f); C->BaseTime = T - LookBack; }
    else { if (C->Base != EClip::Idle) C->SetClip(EClip::Idle, 0, .3f); else C->BaseTime += Dt; }
}

void ACityThrow::UpdateCamera()
{
    const float T = Clock;
    const FVector C = Target();
    FVector From, At = C;
    float Focal = 35.f, Stop = 4.f;
    AFeyZephyros* Z = Zephyros.Get();
    const FVector Up = FVector::UpVector;
    if (T < Wind)
    {
        // Low on the desk's far side: Chuck, the great hand coming for him, the giant's face above.
        // (always on the room's side of the desk: the desk stands at the wall)
        const FVector Head = Z ? Z->GetHead() : C + FVector(0, 0, 500.f);
        const FVector In = FVector(TowerFoot.X - C.X, TowerFoot.Y - C.Y, 0.f).GetSafeNormal(), Sd(-In.Y, In.X, 0.f);
        const float U = Ease(Span(T, 0.f, Wind));
        From = C + In * FMath::Lerp(260.f, 420.f, U) + Sd * FMath::Lerp(520.f, 640.f, U) + Up * FMath::Lerp(90.f, 300.f, U);
        At = FMath::Lerp(C + Up * 30.f, (C + Head) * .5f, .25f + .35f * U);
        Focal = 22.f; Stop = 5.6f;
    }
    else if (T < Outside)
    {
        // From the window's side, looking back at him in the palm, the giant drawn up behind; the flick comes at us.
        // Low in the room behind the giant's shoulder, up past the palm to the stained glass he flings him through.
        const FVector In = FVector(TowerFoot.X - Window.X, TowerFoot.Y - Window.Y, 0.f).GetSafeNormal(), Sd(-In.Y, In.X, 0.f);
        From = FVector(Window.X, Window.Y, ReleaseAt.Z) + In * 1250.f + Sd * 420.f - Up * 120.f;
        At = T < Release ? FMath::Lerp(C, Window, .3f) : FMath::Lerp(C, Window, .5f);
        Focal = 20.f; Stop = 11.f;
    }
    else if (T < Flight)
    {
        // The whole tower from far off, side on to the line he is thrown along: a speck crossing the sky.
        const FVector Sd(-Out.Y, Out.X, 0.f);
        From = TowerFoot + Sd * 62000.f + Out * 9000.f + Up * 3500.f;
        At = TowerFoot + Out * 11000.f + Up * 6200.f;
        Focal = 30.f; Stop = 22.f;
    }
    else if (T < 16.5f)
    {
        const float U = Span(T, Flight, 16.5f);
        From = C + FVector(FMath::Lerp(-60.f, 80.f, U), FMath::Lerp(-520.f, -460.f, U), 70.f);
        At = C + FVector(140.f, 0, 0);
        Focal = 26.f; Stop = 6.f;
    }
    else if (T < 21.5f)
    {
        From = C + FVector(720.f, 160.f, 110.f);
        At = C + FVector(0, 0, 10.f);
        Focal = 32.f; Stop = 5.6f;
    }
    else if (T < 26.5f)
    {
        From = C + FVector(-420.f, 130.f, 260.f);
        At = C + FVector(900.f, 0.f, -160.f);
        Focal = 22.f; Stop = 11.f;
    }
    else if (T < 30.8f)
    {
        const float U = Span(T, 26.5f, 30.8f);
        From = C + FVector(FMath::Lerp(200.f, -100.f, U), 1500.f, -220.f);
        At = C + FVector(500.f, 0, 60.f);
        Focal = 24.f; Stop = 11.f;
    }
    else if (T < Hit)
    {
        // behind him, the wall coming
        From = C + FVector(-520.f, -140.f, 90.f);
        At = FlightAt(Hit) + FVector(60.f, 0, 0);
        Focal = 26.f; Stop = 8.f;
    }
    else if (T < Descent)
    {
        From = FlightAt(Hit) + FVector(-380.f, -420.f, 80.f);
        At = C;
        Focal = 28.f; Stop = 5.6f;
    }
    else if (T < 37.5f)
    {
        // From low in the street ahead, up the canyon at him coming down between the lit fronts.
        From = CityWorld(FVector(1300.f, 240.f, 150.f));
        At = FMath::Lerp(C, CityWorld(FVector(-3000.f, -400.f, 1600.f)), .3f);
        Focal = 24.f; Stop = 11.f;
    }
    else if (T < Impact)
    {
        const float U = Span(T, 37.5f, Impact);
        From = C + FVector(FMath::Lerp(-300.f, -200.f, U), FMath::Lerp(520.f, 360.f, U), FMath::Lerp(160.f, 60.f, U));
        From.Z = FMath::Max(From.Z, CityOrigin().Z + 40.f);
        At = C + FVector(160.f, 0, -40.f);
        Focal = 26.f; Stop = 5.6f;
    }
    else if (T < Drag)
    {
        // Fixed, low on the sidewalk: where he lies, and the bin he re-forms beside.
        From = CityWorld(FVector(-1250.f, -260.f, 130.f));
        At = CityWorld(FVector((ImpactAt.X + SpotAt.X) * .5f, -900.f, 45.f));
        Focal = 30.f; Stop = 5.6f;
    }
    else
    {
        const FVector Head = Chuck->GetMesh()->GetSocketLocation(TEXT("socket_cigarette"));
        const FVector Face = Chuck->GetActorForwardVector();
        From = Head + Face * 85.f + FVector(Face.Y, -Face.X, 0.f) * 45.f + FVector(0, 0, 6.f);
        At = Head + FVector(0, 0, 1.f);
        Focal = 45.f; Stop = 2.2f;
    }
    if (T < ShakeUntil)
    {
        const float K = FMath::Square((ShakeUntil - T) / .6f);
        From += FVector(FMath::Sin(T * 91.f), FMath::Sin(T * 77.f + 1.f), FMath::Sin(T * 113.f + 2.f)) * 14.f * K;
    }
    Aim(From, At, Focal, Stop);
    // the speck in the far shot
    if (Speck)
    {
        const bool bOn = T >= Outside && T < Flight;
        Speck->SetVisibility(bOn);
        if (bOn)
        {
            const float S = T - Outside + .6f;
            Speck->SetWorldLocation(Window + Out * (9000.f * S) + Up * (900.f * S - 60.f * S * S));
        }
    }
}

void ACityThrow::Events(float From, float To)
{
    auto Crossed = [&](float At) { return From < At && At <= To; };
    APlayerController* PC = Chuck.IsValid() ? Cast<APlayerController>(Chuck->GetController()) : nullptr;
    APlayerCameraManager* Lens = PC ? PC->PlayerCameraManager : nullptr;
    auto Cut = [Lens]() { if (Lens) Lens->SetGameCameraCutThisFrame(); };
    AChuckCharacter* C = Chuck.Get();
    for (float At : {Wind, Outside, Flight, 16.5f, 21.5f, 26.5f, 30.8f, Hit, Descent, 37.5f, Impact, Drag}) if (Crossed(At)) Cut();
    if (Crossed(Release))
    {
        if (auto* Whoosh = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_HeroSwordWhoosh_01.SFX_HeroSwordWhoosh_01"))) UGameplayStatics::PlaySound2D(this, Whoosh, .8f, .7f);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_RELEASE at=%.2f from=%s"), To, *FeyLocal(ReleaseAt).ToCompactString());
    }
    if (Crossed(Outside))
    {
        if (C) C->SetActorHiddenInGame(true);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_SCORE at=%.2f playing=%d"), To, IsMusicPlaying());
    }
    if (Crossed(FadeOut) && Lens) Lens->StartCameraFade(0.f, 1.f, Flight - FadeOut, FLinearColor::Black, false, true);
    if (Crossed(Flight))
    {
        // Under the dark: the street is built (the Feywild goes dark), and the flight's sky over it.
        ACitySetting* Street = ACitySetting::Enter(GetWorld());
        if (Street) Street->SetStreetVisible(false);
        BuildFlight();
        bCity = true;
        if (C) C->SetActorHiddenInGame(false);
        if (Air) Air->FadeIn(1.f, .7f);
        if (Lens) Lens->StartCameraFade(1.f, 0.f, .9f, FLinearColor::Black, false, false);
    }
    if (Crossed(Hit))
    {
        if (ThudSound) UGameplayStatics::PlaySound2D(this, ThudSound, 1.f, 1.1f);
        ShakeUntil = Hit + .6f; bHit = true;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_HIT at=%.2f"), To);
    }
    if (Crossed(Descent))
    {
        // The rain: the flight's sky goes, the street's night and its rain come.
        if (FlightSet) FlightSet->SetVisibility(false, true);
        if (FlightLight) FlightLight->SetVisibility(false);
        if (ACitySetting* Street = ACitySetting::Get(GetWorld())) Street->SetStreetVisible(true);
        if (Air) Air->SetVolumeMultiplier(.45f);
    }
    if (Crossed(Impact))
    {
        if (Air) Air->FadeOut(.2f, 0.f);
        if (ThudSound) UGameplayStatics::PlaySound2D(this, ThudSound, 1.f, .9f);
        if (LandSound) UGameplayStatics::PlaySound2D(this, LandSound, .5f, .6f);
        ShakeUntil = Impact + .6f; bLanded = true;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_IMPACT at=%.2f chuck=%s"), To, C ? *CityLocal(C->GetActorLocation()).ToCompactString() : TEXT("-"));
    }
    // His Sanity gone, he vanishes as in any death; he re-forms by the curbside bin.
    if (Crossed(Vanish)) AAstralSummon::Start(GetWorld(), CityWorld(ImpactAt + FVector(40.f, 0, 0)), false);
    if (C && Crossed(Vanish + AAstralSummon::VanishPeak)) { C->SetAstralHidden(true); bVanished = true; }
    if (Crossed(Summon)) { AAstralSummon::Start(GetWorld(), CityWorld(SpotAt), true); bSummoned = true; }
    if (C && Crossed(Summon + AAstralSummon::SummonPeak - .11f)) C->SetAstralHidden(false);
    if (C && (Crossed(Drag + .55f) || Crossed(Drag + 3.0f))) { C->Exhale(); ++Exhales; }
    if (Crossed(MusicFade) && Music) Music->FadeOut(End - MusicFade, 0.f);
    if (Crossed(Black) && Lens) Lens->StartCameraFade(0.f, 1.f, End - Black, FLinearColor::Black, false, true);
    if (FParse::Param(FCommandLine::Get(), TEXT("ChuckCityThrowTest")))
        for (float At : ShotTimes)
            if (Crossed(At))
            {
                FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("CityThrow/T%04.1f_%s.png"), At, ShotName(At)), true, false);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_SHOT t=%.1f shot=%s chuck=%s"), At, ShotName(At), C ? *C->GetActorLocation().ToCompactString() : TEXT("-"));
            }
}

void ACityThrow::Finish()
{
    if (bFinished) return;
    bFinished = true;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_END at=%.2f skipped=%d hit=%d landed=%d vanished=%d summoned=%d exhales=%d blocks=%d fragments=%d music_playing=%d"),
        Clock, bSkipping, bHit, bLanded, bVanished, bSummoned, Exhales, Blocks, Fragments_, IsMusicPlaying());
    if (Music) Music->Stop();
    if (Air) Air->Stop();
    ACitySetting* Street = ACitySetting::Get(GetWorld());
    if (!Street) Street = ACitySetting::Enter(GetWorld());
    if (Street) Street->SetStreetVisible(true);
    if (AChuckCharacter* C = Chuck.Get()) { C->SetActorHiddenInGame(false); C->EndCityThrow(); }
    if (auto* PC = Chuck.IsValid() ? Cast<APlayerController>(Chuck->GetController()) : nullptr)
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 1.2f, FLinearColor::Black, false, false);
    if (Camera) Camera->Destroy();
    Destroy();
}

void ACityThrow::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bFinished) return;
    const float Dt = FMath::Min(DeltaSeconds, .1f);
    const float Before = Clock;
    // (the frame that builds the street and the flight is not scene time)
    Clock += Dt;
    Events(Before, Clock);
    if (bSkipping && Clock - SkipAt >= .5f) { Finish(); return; }
    if (Clock >= End) { Finish(); return; }
    for (FDrift& D : Drifts)
        if (D.C) { D.C->AddWorldRotation(D.Spin * Dt); D.C->SetWorldLocation(D.Home + D.Bob * FMath::Sin(Clock * .7f + D.Home.Y * .001f)); }
    UpdateChuck(Dt);
    if (Camera && Chuck.IsValid()) UpdateCamera();
}
