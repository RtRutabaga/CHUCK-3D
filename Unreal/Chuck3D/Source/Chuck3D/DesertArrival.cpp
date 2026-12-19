// Through the cabin's portal into the Collided Desert (Claude, 2026-12-17): DesertArrival.h.
#include "DesertArrival.h"
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "CabinAwakening.h"
#include "DockGameMode.h"
#include "ChuckCharacter.h"
#include "FeyMesh.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"

namespace
{
    constexpr float Radius = 430.f, Length = 9600.f, FarZ = 9050.f;   // the vortex: its radius, its length, the far mouth under its top
    float Span(float T, float A, float B) { return FMath::Clamp((T - A) / (B - A), 0.f, 1.f); }
    float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
}

ADesertArrival::ADesertArrival()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ADesertArrival* ADesertArrival::Start(AChuckCharacter* Chuck)
{
    UWorld* World = Chuck ? Chuck->GetWorld() : nullptr;
    if (!World) return nullptr;
    ADesertSetting::Enter(World);   // (built a piece a frame while the portal was open: Ready)
    auto* Scene = World->SpawnActor<ADesertArrival>(Chuck->GetActorLocation(), FRotator::ZeroRotator);
    if (!Scene) return nullptr;
    Scene->Chuck = Chuck;
    Chuck->AddTickPrerequisiteActor(Scene);
    Scene->Camera = World->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator);
    Scene->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->SetViewTarget(Scene->Camera);
    const FVector2D Spot = Desert::Spots()[0].At;
    Scene->Top = DesertWorld(FVector(Spot.X, Spot.Y, 150000.f));
    Scene->Build();
    // the user's arrival track from its start (it plays on in the desert to its end); the awakening's track goes
    if (ACabinAwakening* A = ACabinAwakening::Get(World)) A->FadeSong(1.2f);
    if (auto* Mode = World->GetAuthGameMode<ADockGameMode>()) Mode->PlayDesertArrival();
    if (auto* Wave = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FallRush_00.SFX_FallRush_00")))
        Scene->Air = UGameplayStatics::CreateSound2D(World, Wave, 0.f, 1.f, 0.f, nullptr, false, false);
    if (Scene->Air) Scene->Air->FadeIn(.6f, .45f);
    Chuck->SetActorLocationAndRotation(Scene->FallAt(0.f), FRotator(-60.f, 0.f, 0.f));
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_ARRIVAL_START rings=%d top=%s"), Scene->Rings, *DesertLocal(Scene->Top).ToCompactString());
    return Scene;
}

FVector ADesertArrival::FallAt(float T) const
{
    // from the top mouth, quicker and quicker down the vortex's axis, a slow wander off it
    return Top + FVector(28.f * FMath::Sin(T * .9f), 22.f * FMath::Sin(T * 1.3f + 1.f), -(250.f * T + 260.f * T * T));
}

void ADesertArrival::Build()
{
    Set = NewObject<USceneComponent>(this, TEXT("Vortex")); Set->SetupAttachment(RootComponent); Set->RegisterComponent();
    auto Emit = [&](const TCHAR* Name, FMapSurf& S, UMaterialInterface* M) -> UProceduralMeshComponent*
    {
        auto* Mesh = NewObject<UProceduralMeshComponent>(this, FName(Name));
        Mesh->SetupAttachment(Set); Mesh->SetUsingAbsoluteLocation(true); Mesh->SetUsingAbsoluteRotation(true);
        Mesh->bUseAsyncCooking = false; Mesh->RegisterComponent();
        Mesh->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false);
        Mesh->SetMaterial(0, M); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false); Mesh->bNeverDistanceCull = true;
        Mesh->SetWorldLocation(Top);
        return Mesh;
    };
    UMaterialInterface* Void = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityVoid.M_CityVoid"));
    UMaterialInterface* Light = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Cabin/M_CabinEntity.M_CabinEntity"));
    UMaterialInterface* GlowM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Cabin/M_CabinGlow.M_CabinGlow"));
    UMaterialInterface* PortalM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Cabin/M_CabinPortal.M_CabinPortal"));
    {   // the between-worlds void round it all, facing in
        FMapSurf Dome; constexpr int32 Segs = 40, Bands = 20; constexpr float Rad = 30000.f;
        TArray<TArray<int32>> Grid; Grid.SetNum(Bands + 1);
        for (int32 I = 0; I <= Bands; ++I)
            for (int32 J = 0; J <= Segs; ++J)
            {
                const float Th = PI * (-.5f + float(I) / Bands) * .999f, Ph = 2.f * PI * J / Segs;
                const FVector D(FMath::Cos(Ph) * FMath::Cos(Th), FMath::Sin(Ph) * FMath::Cos(Th), FMath::Sin(Th));
                Grid[I].Add(Dome.Vert(D * Rad + FVector(0, 0, -Length * .5f), -D, FVector2D::ZeroVector, FColor::White));
            }
        for (int32 I = 0; I < Bands; ++I) for (int32 J = 0; J < Segs; ++J) Dome.Quad(Grid[I][J], Grid[I][J + 1], Grid[I + 1][J + 1], Grid[I + 1][J]);
        Emit(TEXT("ArrivalVoid"), Dome, Void)->SetBoundsScale(4.f);
    }
    {   // the vortex: seven ribbons of the Entities' light winding down, gaps between them onto the void
        FMapSurf S; constexpr int32 Ribbons = 7; constexpr float Step = 120.f, Half = .2f;
        for (int32 K = 0; K < Ribbons; ++K)
        {
            int32 Prev[2] = {-1, -1};
            for (float Z = 0.f; Z <= Length; Z += Step)
            {
                const float A = K * UE_TWO_PI / Ribbons + Z / 1700.f, R = Radius * (1.f + .08f * FMath::Sin(Z / 900.f + K));
                int32 Now[2];
                for (int32 E = 0; E < 2; ++E)
                {
                    const float Ae = A + (E ? Half : -Half);
                    const FVector P(FMath::Cos(Ae) * R, FMath::Sin(Ae) * R, -Z);
                    Now[E] = S.Vert(P, -FVector(P.X, P.Y, 0.f).GetSafeNormal(), FVector2D(E, Z / 400.f), FColor::White);
                }
                if (Prev[0] >= 0) S.Quad(Prev[0], Prev[1], Now[1], Now[0]);
                Prev[0] = Now[0]; Prev[1] = Now[1];
            }
        }
        Emit(TEXT("ArrivalRibbons"), S, Light);
    }
    // rings of light going past, each its own hue
    for (float Z = 300.f; Z < FarZ - 200.f; Z += 700.f)
    {
        FMapSurf S; constexpr int32 Around = 40, Tube = 6; constexpr float Rr = 7.f;
        const float R = Radius + 12.f;
        TArray<int32> Idx;
        for (int32 I = 0; I <= Around; ++I)
            for (int32 J = 0; J <= Tube; ++J)
            {
                const float A = UE_TWO_PI * I / Around, B = UE_TWO_PI * J / Tube;
                const FVector Out(FMath::Cos(A), FMath::Sin(A), 0.f), Nn = Out * FMath::Cos(B) + FVector(0, 0, FMath::Sin(B));
                Idx.Add(S.Vert(Out * R + Nn * Rr + FVector(0, 0, -Z), Nn, FVector2D(float(I) / Around, float(J) / Tube), FColor::White));
            }
        for (int32 I = 0; I < Around; ++I) for (int32 J = 0; J < Tube; ++J) S.Quad(Idx[I * (Tube + 1) + J], Idx[(I + 1) * (Tube + 1) + J], Idx[(I + 1) * (Tube + 1) + J + 1], Idx[I * (Tube + 1) + J + 1]);
        UMaterialInstanceDynamic* M = GlowM ? UMaterialInstanceDynamic::Create(GlowM, this) : nullptr;
        if (M) { M->SetVectorParameterValue(TEXT("Color"), FLinearColor(360.f * FMath::Frac(Rings * .13f + .55f), .45f, 1.f).HSVToLinearRGB()); M->SetScalarParameterValue(TEXT("Bright"), 5.f); }
        Emit(*FString::Printf(TEXT("ArrivalRing%d"), Rings), S, M);
        ++Rings;
    }
    // the two mouths: the cabin's over him, the far one under him (the portal's spiral, as in the cabin)
    auto Disc = [&](const TCHAR* Name, float Z, float Size, UMaterialInstanceDynamic*& Mid) -> UProceduralMeshComponent*
    {
        FMapSurf S;
        const int32 A = S.Vert(FVector(-Size, -Size, -Z), FVector::UpVector, FVector2D(0, 0), FColor::White), B = S.Vert(FVector(Size, -Size, -Z), FVector::UpVector, FVector2D(1, 0), FColor::White);
        const int32 C = S.Vert(FVector(Size, Size, -Z), FVector::UpVector, FVector2D(1, 1), FColor::White), D = S.Vert(FVector(-Size, Size, -Z), FVector::UpVector, FVector2D(0, 1), FColor::White);
        S.Quad(A, B, C, D);
        Mid = PortalM ? UMaterialInstanceDynamic::Create(PortalM, this) : nullptr;
        if (Mid) { Mid->SetScalarParameterValue(TEXT("Open"), 1.f); Mid->SetScalarParameterValue(TEXT("Bright"), 2.f); }
        return Emit(Name, S, Mid);
    };
    Disc(TEXT("ArrivalTopMouth"), -140.f, 330.f, TopMouth);
    FarDisc = Disc(TEXT("ArrivalFarMouth"), FarZ, Radius * 1.25f, FarMouth);
    // a light that goes with him (the void and the vortex are unlit)
    Glow = NewObject<UPointLightComponent>(this, TEXT("ArrivalGlow"));
    Glow->SetupAttachment(Set); Glow->SetUsingAbsoluteLocation(true); Glow->SetMobility(EComponentMobility::Movable);
    Glow->SetIntensityUnits(ELightUnits::Candelas); Glow->SetIntensity(55.f); Glow->SetAttenuationRadius(900.f);
    Glow->SetLightColor(FLinearColor(.85f, .8f, 1.f)); Glow->SetCastShadows(false); Glow->RegisterComponent();
}

void ADesertArrival::Aim(const FVector& From, const FVector& At, float FocalMM)
{
    UCameraComponent* L = Camera->GetCameraComponent();
    Camera->SetActorLocationAndRotation(From, (At - From).Rotation());
    L->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(36.f / (2.f * FocalMM))));
}

void ADesertArrival::GoToSky(bool bTumble)
{
    if (bSky) return;
    bSky = true; SkyAt = Clock;
    if (UWorld* W = GetWorld()) if (auto* Mode = W->GetAuthGameMode<ADockGameMode>()) Mode->DesertArrived();   // (2026-12-18) the music crosses now
    if (Set) Set->SetVisibility(false, true);
    if (Air) Air->FadeOut(1.2f, 0.f);
    AChuckCharacter* C = Chuck.Get(); UWorld* World = GetWorld();
    ADesertSetting::Arrive(World, bTumble ? SkyDrop : 420.f, &Landing, &Down);
    const FVector2D Flat = FVector2D(Down).GetSafeNormal();
    if (C && bTumble) C->DesertSkyDrop(FVector(Flat.X, Flat.Y, 0.f) * 200.f + FVector(0, 0, -260.f));
    // the camera low on the dune below the slipface and off to one side, looking up at him coming out of the sky
    const FVector2D Side(-Flat.Y, Flat.X), At = FVector2D(Landing) + Flat * 1050.f + Side * 480.f;
    Lens = DesertWorld(FVector(At.X, At.Y, FMath::Max(Desert::SandZ(At.X, At.Y), static_cast<float>(Landing.Z) - 600.f) + 95.f));
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_ARRIVAL_SKY at=%.2f tumble=%d landing=%s down=%s"), Clock, bTumble, *Landing.ToCompactString(), *Down.ToCompactString());
}

void ADesertArrival::Skip()
{
    if (bDone) return;
    bSkipped = true;
    if (!bSky) GoToSky(false);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_ARRIVAL_SKIP at=%.2f"), Clock);
    Finish();
}

void ADesertArrival::Finish()
{
    if (bDone) return;
    bDone = true;
    AChuckCharacter* C = Chuck.Get();
    if (C)
    {
        if (C->bCutscene) { C->bCutscene = false; C->SetActorEnableCollision(true); C->GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
        if (AController* Ctl = C->GetController()) Ctl->SetControlRotation(FRotator(-12.f, C->GetActorRotation().Yaw, 0.f));
        C->Recenter();
        C->EndDesertArrival();
    }
    if (Air) Air->FadeOut(.4f, 0.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_ARRIVAL_END at=%.2f skipped=%d sky=%d landed=%d rings=%d"), Clock, bSkipped, bSky, bLanded, Rings);
    if (Camera) Camera->SetLifeSpan(2.5f);
    SetActorTickEnabled(false); SetLifeSpan(3.f);
}

void ADesertArrival::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bDone) return;
    const float Dt = FMath::Min(DeltaSeconds, .1f);
    Clock += Dt;
    AChuckCharacter* C = Chuck.Get();
    if (!C) { Finish(); return; }
    using EClip = AChuckCharacter::EClip;
    if (!bSky)
    {
        const float T = Clock; const FVector At = FallAt(T);
        // turning slowly over as he goes, his arms and legs flailing
        C->SetActorLocationAndRotation(At, FRotator(-70.f + 40.f * FMath::Sin(T * 1.1f), 35.f * T, 25.f * FMath::Sin(T * .8f)));
        if (C->Base != EClip::FallFlail) C->SetClip(EClip::FallFlail, 0, .1f); else C->BaseTime += Dt * .8f;
        if (Glow) Glow->SetWorldLocation(At + FVector(0, 0, 160.f));
        const float Near = Span(T, Turn, Sky);
        if (FarMouth) { FarMouth->SetScalarParameterValue(TEXT("Open"), .35f + .65f * Ease(Near * 1.3f)); FarMouth->SetScalarParameterValue(TEXT("Bright"), 2.f + 7.f * FMath::Pow(Near, 3.f)); }
        if (TopMouth) TopMouth->SetScalarParameterValue(TEXT("Bright"), 2.f + 2.f * FMath::Exp(-T * 2.f));
        if (T < Turn)   // from under him: the cabin's mouth above him going away
            Aim(At + FVector(-95.f, 60.f, -470.f - 60.f * T), At + FVector(0, 0, 40.f), 21.f);
        else            // from over him: down past him at the far mouth coming up
            Aim(At + FVector(80.f, -55.f, 300.f + 40.f * Near), At - FVector(0, 0, 700.f), 17.f);
        if (T >= Sky) GoToSky(true);
        return;
    }
    // the desert: watching him come down from low on the dune, the lens opening out as he nears
    const FVector Him = C->GetActorLocation();
    const float S = Clock - SkyAt;
    Aim(Lens, Him + FVector(0, 0, 10.f), FMath::Lerp(50.f, 28.f, Ease(S / 2.2f)));
    if (!bLanded && C->IsThrown() && C->ThrownPhase == AChuckCharacter::EThrown::Crash) { bLanded = true; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_ARRIVAL_LANDED at=%.2f where=%s"), Clock, *DesertLocal(Him).ToCompactString()); }
    if (bLanded && UpAt < 0.f && !C->IsThrown()) UpAt = Clock;
    if ((UpAt >= 0.f && Clock - UpAt >= Hold) || Clock > Longest) Finish();
}
