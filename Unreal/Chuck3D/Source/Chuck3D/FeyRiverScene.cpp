#include "FeyRiverScene.h"
#include "FeywildSetting.h"
#include "ChuckCharacter.h"
#include "ChuckClipData.h"
#include "DockGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ScopeExit.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"

// The river into the Feywild (Claude, 2026-11-19; FeyRiverScene.h). The pattern is PhlegethosFall.cpp's: the clock is scene
// time, the cuts land on the score's bars, Chuck is placed and posed each frame, and the stage is the playable one
// (FeywildSetting, with the river's set added), built under the dark at the start.
using namespace Fey;

namespace
{
    float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    float Span(float T, float A, float B) { return FMath::Clamp((T - A) / (B - A), 0.f, 1.f); }
    using F = AFeyRiverScene;
    const TCHAR* ShotName(float T)
    {
        return T < F::Glimpse ? TEXT("Dark") : T < F::Out ? TEXT("Glimpse") : T < F::Face ? TEXT("Mouth") : T < F::Ahead ? TEXT("Face") : T < F::Banks ? TEXT("Ahead") : T < F::Falls ? TEXT("Banks")
            : T < F::Shelf ? TEXT("Lip") : T < F::Wide ? TEXT("Plunge") : T < F::Drift ? TEXT("Wide") : T < F::Wade ? TEXT("Drift") : T < F::Wash ? TEXT("Wade") : T < F::Last ? TEXT("Shore") : TEXT("Glade");
    }
    const float ShotTimes[] = {2.5f, 5.3f, 7.f, 9.5f, 12.f, 13.5f, 16.f, 17.7f, 19.5f, 21.6f, 24.f, 25.4f, 26.2f, 27.f, 27.35f, 28.6f, 29.4f, 31.f, 32.3f, 33.f, 34.2f, 35.2f, 37.5f, 39.f, 41.5f, 42.8f, 43.8f, 44.6f, 45.6f, 46.6f, 47.4f, 49.5f, 51.f, 51.9f, 52.5f, 54.f, 55.9f};
    // (2026-12-30) Out of the pond: he is on all fours from CrawlFrom before the shore spot, in the water to his shoulders, and slows
    // as his arms go; the last of it he falls forward.
    constexpr float CrawlFrom = 150.f, CrawlFall = 12.f;
    constexpr float LieSink = 1.5f, LiePitch = 4.f;   // (cm, degrees: CrashLand's sprawl brought onto the ground, CHUCK_FEY_RIVER_LIE)
    // His head goes under here (the first seconds' dunks, at no steady rhythm, and the plunge).
    const FVector2D Dunks[] = {{0.f, 1.15f}, {2.05f, 2.9f}, {3.55f, 4.95f}, {5.6f, 6.05f}, {F::Plunge, F::Surface}};
    // The slice's stream above the falls, its shelf, and the pond (local): the water's surface and his centre on it.
    constexpr float UpperZ = Ledge2Top - 14.f, ShelfZ = LedgeTop - 14.f, Float = -10.f;   // (his centre against the surface: head and shoulders out)
    constexpr float StreamX0 = 7050.f, UpperLipX = Ledge2X + 46.f, ShelfX = 6146.f, LowerLipX = LedgeX + 46.f, PlungeX = 4737.f, SurfaceX = 4590.f;
    constexpr float Gravity = 490.f;   // (half of g, cm/s2)
}

// (test only, 2026-12-30, the user: "it looks like he's floating an inch of the ground") how far his skin is off the ground under it,
// in twelve lengths from his nose to his tail's end: the lowest of each.
static void MeasureLie(AChuckCharacter* C, float T)
{
#if WITH_EDITOR
    USkeletalMeshComponent* M = C ? C->GetMesh() : nullptr; if (!M || !M->GetSkeletalMeshRenderData()) return;
    TArray<FMatrix44f> Ref; M->CacheRefToLocalMatrices(Ref); TArray<FVector3f> P;
    USkinnedMeshComponent::ComputeSkinnedPositions(M, P, Ref, M->GetSkeletalMeshRenderData()->LODRenderData[0], *M->GetSkinWeightBuffer(0));
    const FTransform X = M->GetComponentTransform(); const FVector At = C->GetActorLocation(), Fwd = C->GetActorForwardVector().GetSafeNormal2D();
    FVector Low[12]; for (FVector& L : Low) L = FVector(0, 0, 1e9f);
    for (const FVector3f& V : P) { const FVector W = X.TransformPosition(FVector(V)); const int32 B = FMath::Clamp(FMath::FloorToInt32((FVector::DotProduct(W - At, Fwd) + 72.) / 12.), 0, 11); if (W.Z < Low[B].Z) Low[B] = W; }
    FString S; FCollisionQueryParams Q(TEXT("Lie"), true, C);
    for (const FVector& L : Low) { FHitResult H; if (L.Z > 1e8f) { S += TEXT(" -"); continue; } S += C->GetWorld()->LineTraceSingleByChannel(H, L + FVector(0, 0, 40), L - FVector(0, 0, 60), ECC_Visibility, Q) ? FString::Printf(TEXT(" %.1f"), L.Z - H.ImpactPoint.Z) : TEXT(" ?"); }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_RIVER_LIE t=%.1f off_ground_cm(tail..nose)%s"), T, *S);
#endif
}

AFeyRiverScene::AFeyRiverScene()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PrePhysics;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AFeyRiverScene* AFeyRiverScene::Start(AChuckCharacter* Chuck)
{
    UWorld* World = Chuck ? Chuck->GetWorld() : nullptr;
    if (!World) return nullptr;
    auto* Scene = World->SpawnActor<AFeyRiverScene>(FVector::ZeroVector, FRotator::ZeroRotator);
    Scene->Chuck = Chuck;
    Chuck->AddTickPrerequisiteActor(Scene);
    Scene->Camera = World->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator);
    Scene->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
    if (auto* PC = Cast<APlayerController>(Chuck->GetController()))
    {
        PC->SetViewTarget(Scene->Camera);
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(1.f, 1.f, .01f, FLinearColor::Black, false, true);
    }
    if (auto* Mode = World->GetAuthGameMode<ADockGameMode>()) Mode->FadeOutMusic(.6f);
    if (auto* Song = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SW_FeywildArrival.SW_FeywildArrival")))
        Scene->Music = UGameplayStatics::CreateSound2D(World, Song, .6f, 1.f, 0.f, nullptr, false, false);
    auto Loop = [World](const TCHAR* Name) -> UAudioComponent*
    {
        auto* Wave = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s.%s"), Name, Name));
        return Wave ? UGameplayStatics::CreateSound2D(World, Wave, 0.f, 1.f, 0.f, nullptr, false, false) : nullptr;
    };
    // (2026-12-01, the user: better sounds) Recorded CC0 water (BigSoundBank; Tools/build_fey_river_sfx.py): a mountain
    // torrent for the wash, a mill weir's roar slowed for the falls, a hydrophone in a waterfall for under it, big
    // splashes for his body, a board slapped and pulled through water for his paws.
    Scene->Rush = Loop(TEXT("SFX_FeyRiverTorrent_Loop"));
    Scene->Roar = Loop(TEXT("SFX_FeyRiverFalls_Loop"));
    Scene->Under = Loop(TEXT("SFX_FeyRiverUnder_Loop"));
    for (int32 I = 0; I < 8; ++I)
    {
        if (auto* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_FeyBodySplash_%02d.SFX_FeyBodySplash_%02d"), I, I))) Scene->Splashes.Add(S);
        if (auto* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_FeyPaddle_%02d.SFX_FeyPaddle_%02d"), I, I))) Scene->Paddles.Add(S);
    }
    Scene->LandSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_Land_02.SFX_Land_02"));
    Scene->Glow = NewObject<UPointLightComponent>(Scene); Scene->Glow->SetupAttachment(Scene->RootComponent);
    Scene->Glow->SetMobility(EComponentMobility::Movable); Scene->Glow->SetIntensityUnits(ELightUnits::Candelas); Scene->Glow->SetIntensity(0.f);
    Scene->Glow->SetLightColor(FLinearColor(.45f, .66f, 1.f)); Scene->Glow->SetAttenuationRadius(420.f); Scene->Glow->SetCastShadows(false); Scene->Glow->SetVolumetricScatteringIntensity(0.f);
    Scene->Glow->RegisterComponent();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_RIVER_START music=%d rush=%d roar=%d under=%d splashes=%d paddles=%d"), Scene->Music != nullptr, Scene->Rush != nullptr, Scene->Roar != nullptr, Scene->Under != nullptr, Scene->Splashes.Num(), Scene->Paddles.Num());
    return Scene;
}

bool AFeyRiverScene::IsMusicPlaying() const { return Music && Music->IsPlaying(); }

void AFeyRiverScene::Skip()
{
    if (bSkipping || bFinished) return;
    SkipAt = Clock; bSkipping = true;
    if (auto* PC = Chuck.IsValid() ? Cast<APlayerController>(Chuck->GetController()) : nullptr)
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, .45f, FLinearColor::Black, false, true);
    if (Music) Music->FadeOut(.5f, 0.f);
    for (UAudioComponent* A : {Rush, Roar}) if (A) A->FadeOut(.3f, 0.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_RIVER_SKIP at=%.2f"), Clock);
}

float AFeyRiverScene::RiverS(float T)
{
    // Slow in the tunnel, gathering speed out of it, quick toward the falls.
    if (T <= 9.8f) return 250.f + 115.f * T;
    if (T <= 11.8f) { const float U = T - 9.8f; return 1377.f + 115.f * U + 50.f * U * U; }
    const float U = T - 11.8f; return 1807.f + 315.f * U + 110.f * U * U / (Falls - 11.8f);
}

bool AFeyRiverScene::IsUnder(float T) const
{
    for (const FVector2D& D : Dunks) if (T >= D.X && T < D.Y) return true;
    return false;
}

void AFeyRiverScene::BuildStage()
{
    AFeywildSetting* S = AFeywildSetting::Enter(GetWorld());
    if (S) { S->BuildRiver(); S->SetShade(.05f); }
    ShoreAt = FeyWorld(ShoreSpot()); ShoreYawDeg = ShoreYaw();
    for (UAudioComponent* A : {Rush, Roar}) if (A) { A->SetLowPassFilterEnabled(true); A->SetLowPassFilterFrequency(420.f); }
    if (Rush) Rush->FadeIn(.4f, .55f);
    if (Roar) Roar->FadeIn(.4f, .25f);
    if (Under) Under->FadeIn(.2f, 0.f);
    bStage = true;
}

FVector AFeyRiverScene::ChuckTarget() const
{
    const AChuckCharacter* C = Chuck.Get();
    return C ? C->GetActorLocation() + FVector(0, 0, 10.f) : FVector::ZeroVector;
}

void AFeyRiverScene::Aim(const FVector& From, const FVector& At, float FocalMM, float FStop, float Bias)
{
    UCameraComponent* Lens = Camera->GetCameraComponent();
    Camera->SetActorLocationAndRotation(From, (At - From).Rotation());
    Lens->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(36.f / (2.f * FocalMM))));
    FPostProcessSettings& P = Lens->PostProcessSettings;
    Lens->PostProcessBlendWeight = 1.f;
    P.bOverride_DepthOfFieldFstop = true; P.DepthOfFieldFstop = FStop;
    P.bOverride_DepthOfFieldFocalDistance = true; P.DepthOfFieldFocalDistance = FMath::Max(10.f, static_cast<float>(FVector::Dist(From, At)));
    P.bOverride_DepthOfFieldSensorWidth = true; P.DepthOfFieldSensorWidth = 36.f;
    P.bOverride_AutoExposureBias = true; P.AutoExposureBias = Bias;
}

void AFeyRiverScene::UpdateChuck(float DeltaSeconds)
{
    AChuckCharacter* C = Chuck.Get();
    if (!C) return;
    using EClip = AChuckCharacter::EClip;
    const float T = Clock;
    auto Loop = [&](EClip Clip, float Rate)
    {
        if (C->Base != Clip) C->SetClip(Clip, 0, .25f);
        const UAnimSequence* Seq = C->Clips[static_cast<int32>(Clip)];
        C->BaseTime = FMath::Fmod(C->BaseTime + DeltaSeconds * Rate, Seq ? FMath::Max(Seq->GetPlayLength(), .1f) : 1.f);
    };
    // (2026-12-01, the user: the flail "looks like he's dancing at a rave") Struggling in the water (RiverStruggle: tipped
    // forward, chin up, quick uneven dog-paddle strokes at and under the surface). The current turns and rolls him slowly
    // and at no beat (incommensurate swells), not the old regular swing.
    auto Tossed = [T](float Yaw, float Calm)
    {
        return FRotator((2.5f * FMath::Sin(T * 1.1f) + 2.f * FMath::Sin(T * 2.9f + .6f)) * Calm,
            Yaw + Calm * (16.f * FMath::Sin(T * .53f) + 8.f * FMath::Sin(T * 1.37f + .8f)),
            Calm * (7.f * FMath::Sin(T * .81f + .3f) + 3.5f * FMath::Sin(T * 2.27f + 1.f)));
    };
    const float Bob = 2.6f * FMath::Sin(T * 4.1f) + 1.8f * FMath::Sin(T * 7.3f + .5f) + 1.2f * FMath::Sin(T * 1.7f);
    const float BeforeTime = C->Base == EClip::RiverStruggle ? C->BaseTime : -1.f;
    ON_SCOPE_EXIT { StrokeFrom = BeforeTime; StrokeTo = C->Base == EClip::RiverStruggle ? C->BaseTime : -1.f; };
    if (T < Falls)
    {
        const float S = RiverS(T);
        const FVector Mid = RiverAt(S), Side = RiverSide(S), Fwd = FVector::CrossProduct(Side, FVector::UpVector);
        // Under: down a hand's depth, eased in; out of it at once (the surfacings are sharp).
        float Dunk = 0.f;
        for (const FVector2D& D : Dunks) if (T >= D.X && T < D.Y) Dunk = Ease(Span(T, D.X, D.X + .25f));
        const float Across = 55.f * FMath::Sin(T * .9f) + 25.f * FMath::Sin(T * 2.3f + 1.f);
        const FVector Local = Mid + Side * Across + FVector(0, 0, Float + Bob - 46.f * Dunk);
        C->SetActorLocationAndRotation(FeyWorld(Local), Tossed(Fwd.Rotation().Yaw, 1.f), false, nullptr, ETeleportType::TeleportPhysics);
        Loop(EClip::RiverStruggle, 1.f);
        return;
    }
    const float Weave = 30.f * FMath::Sin(T * 1.3f);
    FVector L; FRotator R = Tossed(180.f, 1.f);
    if (T < UpperLip) { L = FVector(StreamX0 - (StreamX0 - UpperLipX) * Span(T, Falls, UpperLip), FallY + Weave, UpperZ + Float + Bob); Loop(EClip::RiverStruggle, 1.15f); }
    else if (T < Shelf)
    {
        // Over the upper lip, turning over as he drops onto the shelf.
        const float D = T - UpperLip;
        L = FVector(UpperLipX - (UpperLipX - ShelfX) * D / (Shelf - UpperLip), FallY + Weave, UpperZ + Float - Gravity * D * D);
        R = FRotator(-12.f - 75.f * FMath::Sin(PI * D / (Shelf - UpperLip)), 180.f + 20.f * D, 30.f * FMath::Sin(D * 5.f));
        Loop(EClip::Tumble, 1.f);
    }
    else if (T < LowerLip) { L = FVector(ShelfX - (ShelfX - LowerLipX) * Span(T, Shelf, LowerLip), FallY + Weave, ShelfZ + Float + Bob); Loop(EClip::RiverStruggle, 1.2f); }
    else if (T < Plunge)
    {
        // The big drop, out in front of the curtain, into the pond.
        const float D = T - LowerLip;
        L = FVector(LowerLipX - (LowerLipX - PlungeX) * D / (Plunge - LowerLip), FallY + Weave, FMath::Max(ShelfZ + Float - Gravity * D * D, WaterZ - 4.f));
        R = FRotator(-12.f - 95.f * FMath::Sin(PI * .5f * D / (Plunge - LowerLip)), 180.f - 25.f * D, 40.f * FMath::Sin(D * 4.f));
        Loop(EClip::Tumble, 1.1f);
    }
    else if (T < Surface)
    {
        // Under, all of him, and up.
        const float U = Span(T, Plunge, Surface);
        L = FVector(FMath::Lerp(PlungeX, SurfaceX, Ease(U)), FallY + Weave, FMath::Lerp(WaterZ + Float, WaterZ - 44.f, FMath::Sin(PI * FMath::Pow(U, .6f))));
        R = Tossed(170.f, 1.f);
        Loop(EClip::RiverStruggle, .8f);
        DriftFrom = FVector(SurfaceX, FallY + Weave, WaterZ + Float);
    }
    else if (T < Wade)
    {
        // The current calms; he swims in to the south shore.
        const FVector Shore = FeyLocal(ShoreAt), Dir = (Shore - DriftFrom).GetSafeNormal2D();
        const FVector Edge = Shore - Dir * (CrawlFrom + 25.f);
        const float U = Span(T, Surface, Wade), E = 1.f - FMath::Pow(1.f - U, 1.35f);
        L = FMath::Lerp(DriftFrom, FVector(Edge.X, Edge.Y, WaterZ + Float), E) + FVector(0, 0, Bob * (1.f - .5f * U));
        R = Tossed(Dir.Rotation().Yaw, 1.f - .6f * U);
        Loop(EClip::RiverStruggle, 1.f - .3f * U);
    }
    else
    {
        // Out of it under his own strength: on all fours over the bottom and up the bank, slower and slower, till his arms give
        // way; down, still; then up onto all fours, and up (CrashLand: sprawled at .95 s, up by 2.2 s).
        const FVector Shore = FeyLocal(ShoreAt);
        const FVector Dir = (Shore - DriftFrom).GetSafeNormal2D();
        const float U = Span(T, Wade, Drop), Way = CrawlFrom * (1.f - FMath::Pow(1.f - U, 1.45f));   // (cm crawled, less the fall)
        const float Go = FMath::Lerp(-CrawlFrom, -CrawlFall, Way / CrawlFrom) + CrawlFall * Ease(Span(T, Drop, Drop + .5f));
        const FVector Mid = Shore + Dir * Go;
        // (2026-12-30, the user: "when Chuck is laying on his stomach it looks like he's floating an inch of the ground") The ground as it
        // is drawn, which lies up to 3 cm under its formula here; and lying, he is let down onto it and laid level, chin, belly and legs.
        const auto Drawn = [&](double X, double Y)
        {
            const float G = Ground(X, Y); FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(ChuckRiverShore), true, C); const FVector At = FeyWorld(FVector(X, Y, G));
            const bool bHit = GetWorld()->LineTraceSingleByChannel(H, At + FVector(0, 0, 25), At - FVector(0, 0, 25), ECC_Visibility, Q); return bHit ? static_cast<float>(FeyLocal(H.ImpactPoint).Z) : G;
        };
        const float Lying = Ease(Span(T, Drop + .1f, Drop + .6f)) * (1.f - Ease(Span(T, Rise, Rise + .4f * (Stood - Rise))));
        const float Fore = Drawn(Mid.X + Dir.X * 17.f, Mid.Y + Dir.Y * 17.f), Hind = Drawn(Mid.X - Dir.X * 17.f, Mid.Y - Dir.Y * 17.f);
        const float Flat = Ease(Span(T, Rise, Stood));   // (on his feet he is upright, and stands where the game sets him)
        L = FVector(Mid.X, Mid.Y, FMath::Lerp((Fore + Hind) * .5f, Drawn(Mid.X, Mid.Y), Flat) - static_cast<float>(C->GetMesh()->GetRelativeLocation().Z) - LieSink * Lying);   // (the scenes hold his body 32.5 under him, not the capsule's 36.65: he went 4 cm over the ground)
        const float Weary = Ease(Span(T, Wade, Drop));
        R = FRotator(FMath::RadiansToDegrees(FMath::Atan2(Fore - Hind, 34.f)) * (1.f - Flat) + LiePitch * Lying, FMath::Lerp(Dir.Rotation().Yaw, ShoreYawDeg, U) + 3.f * FMath::Sin(T * 2.1f) * (1.f - Weary),
            2.5f * FMath::Sin(T * 3.3f) * (T < Drop ? 1.f : 1.f - Ease(Span(T, Drop, Drop + .4f))));
        if (T < Drop)
        {
            // (its paws keep pace with the ground: the clip's phase follows the way made)
            if (C->Base != EClip::Crawl) C->SetClip(EClip::Crawl, 0, 0.f);
            C->BaseTime = FMath::Fmod(Way * (CrawlFrom - CrawlFall) / CrawlFrom / ChuckClipData::CrawlStride, 1.f) * ChuckClipData::CrawlPeriod;
        }
        else if (T < Stood)
        {
            if (C->Base != EClip::CrashLand) C->SetClip(EClip::CrashLand, .95f, .55f);
            C->BaseTime = T < Rise ? .95f : .95f + (T - Rise) * (2.2f - .95f) / (Stood - Rise);
        }
        else Loop(EClip::Idle, 1.f);
    }
    C->SetActorLocationAndRotation(FeyWorld(L), R, false, nullptr, ETeleportType::TeleportPhysics);
}

void AFeyRiverScene::UpdateCamera()
{
    const float T = Clock;
    const FVector Him = ChuckTarget(), Up = FVector::UpVector;
    FVector From, At = Him;
    float Focal = 35.f, Stop = 4.f, Bias = 0.f;
    if (T < Falls)
    {
        const float S = RiverS(T);
        const FVector Side = RiverSide(S), Fwd = FVector::CrossProduct(Side, Up);
        if (T < Glimpse)
        {
            // In the dark, close in front of him: the water and his head, barely.
            From = Him + Fwd * 135.f + Side * 45.f + Up * (12.f + 4.f * FMath::Sin(T * 1.7f));
            At = Him + Up * 4.f;
            Focal = 35.f; Stop = 2.2f; Bias = -1.f;
        }
        else if (T < Out)
        {
            // Behind him: the light ahead.
            From = Him - Fwd * 160.f - Side * 35.f + Up * 48.f;
            At = FeyWorld(RiverAt(RiverMouth)) + Up * 70.f;
            Focal = 28.f; Stop = 5.6f; Bias = -1.5f;
        }
        else if (T < Face)
        {
            // Outside the mouth, low over the water, on the dark opening: he comes out of it into the light; as he nears, the
            // view swings round behind him and follows him on, rising a little to the banks.
            const float Sc = RiverMouth + 650.f;
            const FVector Fixed = FeyWorld(RiverAt(Sc) + RiverSide(Sc) * 70.f + Up * 85.f);
            const FVector Trail = Him - Fwd * 320.f + Side * 70.f + Up * FMath::Lerp(90.f, 150.f, Ease(Span(T, 15.4f, Face)));
            const float Swing = Ease(Span(T, 14.3f, 15.7f));
            From = FMath::Lerp(Fixed, Trail, Swing);
            const FVector Mouth = FeyWorld(RiverAt(RiverMouth)) + Up * 52.f;
            At = FMath::Lerp(FMath::Lerp(Mouth, Him + Up * 12.f, Ease(Span(T, Out + .6f, Out + 1.6f))), Him + Fwd * 200.f + Up * 20.f, Swing);
            Focal = 24.f; Stop = 8.f;
        }
        else if (T >= Banks)
        {
            // From the water's edge: he comes, is swept past, and is gone toward the falls.
            const float Sc = RiverS(FMath::Lerp(Banks, Falls, .52f));
            From = FeyWorld(RiverAt(Sc) + RiverSide(Sc) * (RiverHalf(Sc) * .42f) + Up * 46.f);   // (2026-12-30: in from the bank, whose rock and roots crossed the lens)
            At = Him + Up * 8.f;
            Focal = 30.f; Stop = 5.6f;
        }
        else if (T < Ahead)
        {
            // Close on him among the banks, the sun on his face.
            From = Him + Fwd * 105.f + Side * 34.f + Up * 20.f;
            At = Him + Up * 16.f + Fwd * 10.f;
            Focal = 50.f; Stop = 2.f;
        }
        else
        {
            // Behind and above him: the river ahead quickening, the low sun.
            // (2026-12-30: nearer and lower, so that he is still someone in it)
            const float In = Ease(Span(T, Ahead, Banks));
            From = Him - Fwd * FMath::Lerp(300.f, 220.f, In) + Side * 45.f + Up * FMath::Lerp(170.f, 105.f, In);
            At = Him + Fwd * 420.f + Up * 15.f;
            Focal = 24.f; Stop = 11.f;
        }
    }
    else if (T < Shelf)
    {
        // Low behind him on the stream as it runs to the lip, the glade opening below it; then at the lip, down at him.
        // (over the lip he drops below the stream's edge: the view comes up to the lip and looks down after him)
        const float Over = Ease(Span(T, UpperLip - .15f, UpperLip + .35f));
        const float X = FMath::Lerp(FMath::Max(static_cast<float>(FeyLocal(Him).X), UpperLipX) + 170.f, UpperLipX + 60.f, Over);
        From = FeyWorld(FVector(X, FallY - FMath::Lerp(45.f, 70.f, Over), UpperZ + FMath::Lerp(48.f, 170.f, Over)));
        At = FMath::Lerp(Him + FVector(-420.f, 0, -90.f), Him, Over);
        Focal = 24.f; Stop = 8.f; Bias = FMath::Lerp(-1.6f, 0.f, Ease(Span(T, Falls + .2f, Falls + 1.8f)));   // (2026-12-30: his jacket was bleached pink after the cut out of the river's shade)
    }
    else if (T < Wide)
    {
        // From the pond, up at the falls: the lip, him coming over it, the plunge, the water.
        From = FeyWorld(FVector(4300.f, 760.f, WaterZ + 65.f));
        const FVector Lip = FeyWorld(FVector(LowerLipX, FallY, LedgeTop - 40.f));
        At = FMath::Lerp(Lip, Him, Ease(Span(T, LowerLip - .1f, LowerLip + .35f)));
        Focal = 28.f; Stop = 8.f;
    }
    else if (T < Drift)
    {
        // High over the pond, sinking slowly: the falls, the still water, and him small on it.
        const float U = Span(T, Wide, Drift);
        From = FeyWorld(FVector(FMath::Lerp(3480.f, 3560.f, U), FMath::Lerp(1020.f, 960.f, U), FMath::Lerp(430.f, 300.f, U)));
        At = FMath::Lerp(FeyWorld(FVector(4750.f, FallY, 60.f)), Him, .35f + .3f * Ease(U));
        Focal = 28.f; Stop = 11.f;
    }
    else if (T < Wade)
    {
        // Beside him on the pond's side, the lens at the water, as he swims in.
        const FVector Dir = (ShoreAt - FeyWorld(DriftFrom)).GetSafeNormal2D(), Perp(Dir.Y, -Dir.X, 0.f);
        const float U = Span(T, Drift, Wade);
        From = Him + Perp * 150.f + Dir * FMath::Lerp(70.f, 30.f, U); From.Z = FeyWorld(FVector(0, 0, WaterZ)).Z + 24.f;
        At = Him + Up * 6.f;
        Focal = 40.f; Stop = 2.8f;
    }
    else if (T < Last)
    {
        const FVector Dir = (ShoreAt - FeyWorld(DriftFrom)).GetSafeNormal2D(), Perp(Dir.Y, -Dir.X, 0.f);
        auto Low = [](FVector P, float Over) { const FVector G = FeyLocal(P); P.Z = FeyWorld(FVector(0, 0, FMath::Max(Fey::Ground(G.X, G.Y), WaterZ))).Z + Over; return P; };
        if (T < Wash)
        {
            // From the shore, low: his head and shoulders come up out of the pond toward us, the falls behind.
            From = Low(ShoreAt + Dir * 34.f + Perp * 50.f, 30.f);
            At = Him + Dir * 22.f - Up * 2.f;
            Focal = 40.f; Stop = 2.8f;
        }
        else if (T < Drop + .9f)
        {
            // From his side, as low: up the bank on all fours, and down.
            From = Low(ShoreAt + Perp * 165.f - Dir * 25.f, 26.f);
            At = FMath::Lerp(Him - Up * 8.f, ShoreAt + Up * 12.f, Ease(Span(T, Drop - .3f, Drop + .6f)));
            Focal = 38.f; Stop = 2.8f;
        }
        else
        {
            // Down by his head, creeping in while he lies there; it lifts with him as he gets up.
            const float Lie = Span(T, Drop + .9f, Rise), Lift = Ease(Span(T, Rise + .2f, Stood));
            From = Low(ShoreAt + Dir * FMath::Lerp(62.f, 54.f, Lie) + Perp * FMath::Lerp(88.f, 74.f, Lie), FMath::Lerp(13.f, 30.f, Lift)) + (Perp * 60.f) * Lift;
            At = ShoreAt + Dir * FMath::Lerp(16.f, 4.f, Lift) + Up * FMath::Lerp(11.f, 36.f, Lift);
            Focal = 38.f; Stop = 2.f;
        }
    }
    else
    {
        // Behind him, rising to where the game's camera takes over: the glade ahead of him.
        const FVector Dir = FRotator(0, ShoreYawDeg, 0).Vector();
        const float U = Ease(Span(T, Last, End));
        const float Crane = FMath::Sin(PI * FMath::Min(U * 1.15f, 1.f));   // (up over him as the score opens, and down to where the game's camera is)
        From = FMath::Lerp(ShoreAt - Dir * 120.f + Up * 40.f, ShoreAt - Dir * 320.f + Up * 140.f, U) + Up * 45.f * Crane - Dir * 90.f * Crane;
        At = ShoreAt + Dir * FMath::Lerp(600.f, 330.f, Crane) + Up * FMath::Lerp(75.f, 60.f, U) * (1.f - .45f * Crane);   // (looking down with the rise, so he stays in it)
        Focal = 28.f; Stop = 8.f;
    }
    Aim(From, At, Focal, Stop, Bias);
    if (Glow) { Glow->SetWorldLocation(From + (Him - From) * .3f + Up * 30.f); Glow->SetIntensity(T < Glimpse ? .5f * Ease(Span(T, Light, Light + 2.5f)) : T < Out ? .3f : 0.f); }
}

void AFeyRiverScene::UpdateSound(float DeltaSeconds)
{
    const float T = Clock;
    const bool bUnderNow = IsUnder(T);
    if (bUnderNow != bUnder)
    {
        // Muffled under; at once sharp and loud as he comes up.
        for (UAudioComponent* A : {Rush, Roar}) if (A) { A->SetLowPassFilterEnabled(bUnderNow); A->SetLowPassFilterFrequency(420.f); }
        bUnder = bUnderNow;
    }
    const float RushWant = T < Glimpse ? (bUnderNow ? .5f : 1.f) : T < Falls ? .8f : T < Plunge ? .7f : T < Surface ? .4f : FMath::Lerp(.3f, 0.f, Span(T, Surface + 1.f, Wade));
    const float RoarWant = T < Glimpse ? (bUnderNow ? .2f : .38f) : T < Ahead ? .3f : T < Falls ? FMath::Lerp(.3f, .85f, Span(T, Ahead, Falls)) : 0.f;
    const float Rate = bUnderNow ? 6.f : 20.f;
    if (Rush) Rush->SetVolumeMultiplier(FMath::FInterpTo(Rush->VolumeMultiplier, RushWant, DeltaSeconds, Rate));
    if (Roar) Roar->SetVolumeMultiplier(FMath::FInterpTo(Roar->VolumeMultiplier, RoarWant, DeltaSeconds, T < Falls ? Rate : 3.f));
    // Under: the hydrophone's dull churn and thump comes up as the wash goes muffled; out, it is gone at once.
    if (Under) Under->SetVolumeMultiplier(FMath::FInterpTo(Under->VolumeMultiplier, bUnderNow ? .8f : 0.f, DeltaSeconds, bUnderNow ? 8.f : 25.f));
    // His paws on the water: one small splash each time a forepaw comes down at the front of its stroke (RiverStruggle's
    // stroke_entries_s, Tools/build_chuck_v1.py), a bigger one for the lunge's slap. Not under, not falling.
    static constexpr float StrokeAt[] = {0.f, .149f, .297f, .446f, .595f, .743f, .892f, 1.041f, 1.207f, 2.03f, 2.329f, 2.629f, 2.875f, 3.038f};
    static constexpr float SlapAt = 1.808f;
    if (StrokeFrom >= 0.f && StrokeTo >= 0.f && !bUnderNow && Paddles.Num())
    {
        auto Passed = [this](float At) { return StrokeTo >= StrokeFrom ? (StrokeFrom < At && At <= StrokeTo) : (At > StrokeFrom || At <= StrokeTo); };
        const float Near = T < Glimpse ? .55f : T < Falls ? .42f : .32f;   // (under the torrent's wash; quieter once the falls roar)
        // ...and a small splash where the paw comes down: ahead of him, to the side of the paw (the strokes alternate, left first).
        AFeywildSetting* Set = AFeywildSetting::Get(GetWorld());
        const AChuckCharacter* C = Chuck.Get();
        const FVector WaterTop = ChuckTarget(), Fore = C ? C->GetActorForwardVector().GetSafeNormal2D() : FVector::ForwardVector, Side = FVector::CrossProduct(FVector::UpVector, Fore);
        for (int32 I = 0; I < UE_ARRAY_COUNT(StrokeAt); ++I)
            if (Passed(StrokeAt[I]))
            {
                UGameplayStatics::PlaySound2D(this, Paddles[PaddleCount++ % Paddles.Num()], Near * FMath::FRandRange(.75f, 1.f), FMath::FRandRange(.92f, 1.12f)); ++Strokes;
                if (Set) Set->PawSplash(WaterTop + Fore * 22.f + Side * ((I % 2) ? -9.f : 9.f));
            }
        if (Passed(SlapAt))
        {
            PlaySplash(WaterTop, Near * 1.1f, FMath::FRandRange(1.05f, 1.2f));
            if (Set) { Set->PawSplash(WaterTop + Fore * 26.f + Side * 9.f); Set->PawSplash(WaterTop + Fore * 26.f - Side * 9.f); }
        }
    }
}

void AFeyRiverScene::PlaySplash(const FVector& World, float Volume, float Pitch)
{
    if (Splashes.Num()) UGameplayStatics::PlaySound2D(this, Splashes[SplashCount++ % Splashes.Num()], Volume, Pitch);
}

void AFeyRiverScene::Events(float From, float To)
{
    auto Crossed = [&](float At) { return From < At && At <= To; };
    APlayerController* PC = Chuck.IsValid() ? Cast<APlayerController>(Chuck->GetController()) : nullptr;
    APlayerCameraManager* Lens = PC ? PC->PlayerCameraManager : nullptr;
    auto Cut = [Lens]() { if (Lens) Lens->SetGameCameraCutThisFrame(); };
    AFeywildSetting* S = AFeywildSetting::Get(GetWorld());
    if (!bStage) { BuildStage(); Cut(); return; }
    const FVector Him = ChuckTarget();
    if (Crossed(Light) && Lens) Lens->StartCameraFade(1.f, 0.f, 2.6f, FLinearColor::Black, false, false);
    for (int32 I = 0; I < 4; ++I)
        if (Crossed(Dunks[I].Y)) { PlaySplash(Him, FMath::FRandRange(.7f, .95f), FMath::FRandRange(.86f, 1.1f)); ++Surfacings; }
    if (Crossed(Score) && Music) { Music->Play(To - Score); UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_RIVER_SCORE at=%.2f song=%.2f"), To, To - Score); }
    for (float At : {Glimpse, Out, Face, Ahead, Banks, Falls, Shelf, Wide, Drift, Wade, Wash, Drop + .9f, Last}) if (Crossed(At)) Cut();
    if (Crossed(Falls) && S) { S->ShowRiver(false); S->SetShade(1.f); }
    if (Crossed(Shelf)) PlaySplash(Him, .75f, .95f);
    if (Crossed(Plunge))
    {
        if (S) S->Splash(Him, 1.f);
        PlaySplash(Him, 1.f, .72f); PlaySplash(Him, .8f, .95f);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_RIVER_PLUNGE at=%.2f where=%s"), To, *FeyLocal(Him).ToString());
    }
    if (Crossed(Surface)) { if (S) S->Splash(Him, .35f); PlaySplash(Him, .55f, 1.08f); ++Surfacings; }
    if (Crossed(Wade)) { if (S) S->Splash(Him, .12f); PlaySplash(Him, .4f, 1.15f); }
    if (Crossed(Wash)) { if (S) S->Splash(Him, .15f); PlaySplash(Him, .5f, 1.f); }
    // his paws in the shallows, then on the bank: one sound for each hind-and-fore pair put down
    if (To > Wade && From < Drop)
        if (const AChuckCharacter* C = Chuck.Get())
        {
            const int32 Step = FMath::FloorToInt((FeyLocal(Him) - (FeyLocal(ShoreAt) - (FeyLocal(ShoreAt) - DriftFrom).GetSafeNormal2D() * CrawlFrom)).Size2D() / (ChuckClipData::CrawlStride * .5f));
            if (Step > CrawlSteps)
            {
                CrawlSteps = Step; const FVector Fwd = C->GetActorForwardVector().GetSafeNormal2D(), P = FeyLocal(Him + Fwd * 18.f);
                if (Fey::Ground(P.X, P.Y) < WaterZ - 1.f)
                {
                    if (Paddles.Num()) UGameplayStatics::PlaySound2D(this, Paddles[PaddleCount++ % Paddles.Num()], .5f, FMath::FRandRange(.85f, 1.f));
                    if (S) S->PawSplash(FVector(Him.X, Him.Y, FeyWorld(FVector(0, 0, WaterZ)).Z + 1.f) + Fwd * 18.f);
                }
                else if (LandSound) UGameplayStatics::PlaySound2D(this, LandSound, .12f, FMath::FRandRange(1.05f, 1.25f));
            }
        }
    if (Crossed(Drop + .3f))
    {
        if (LandSound) UGameplayStatics::PlaySound2D(this, LandSound, .35f, .8f);
        bWashed = true;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_RIVER_WASHED at=%.2f shore=%s"), To, *FeyLocal(ShoreAt).ToString());
    }
    if (Crossed(Rise)) bRose = true;
    if (FParse::Param(FCommandLine::Get(), TEXT("ChuckFeyRiverTest")))
    {
        AChuckCharacter* C = Chuck.Get();
        for (float At : ShotTimes)
            if (Crossed(At))
            {
                FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("FeyRiver/T%04.1f_%s.png"), At, ShotName(At)), true, false);
                if (At > 46.f && At < 52.f) MeasureLie(C, At);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_RIVER_SHOT t=%.1f shot=%s chuck=%s camera=%s"), At, ShotName(At), C ? *FeyLocal(C->GetActorLocation()).ToString() : TEXT("-"), *FeyLocal(Camera->GetActorLocation()).ToString());
            }
        if (Crossed(10.f)) UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_RIVER_MUSIC playing=%d"), IsMusicPlaying());
        // (2026-12-01) For reviewing his motion: CHUCK_FEY_RIVER_BURST=<from>,<to> also takes a still every 0.2 s between.
        static const FString Burst = FPlatformMisc::GetEnvironmentVariable(TEXT("CHUCK_FEY_RIVER_BURST"));
        FString B0, B1;
        if (Burst.Split(TEXT(","), &B0, &B1))
            for (float At = FCString::Atof(*B0); At <= FCString::Atof(*B1) + .001f; At += .2f)
                if (Crossed(At)) FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("FeyRiver/Burst/B%05.2f.png"), At), true, false);
    }
}

void AFeyRiverScene::Finish()
{
    if (bFinished) return;
    bFinished = true;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_RIVER_END at=%.2f skipped=%d surfacings=%d washed=%d rose=%d music_playing=%d strokes=%d"), Clock, bSkipping, Surfacings, bWashed, bRose, IsMusicPlaying(), Strokes);
    for (int32 I = 0; I < 3; ++I)
        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_RIVER_FPS part=%s average=%.1f worst_frame_ms=%.1f"), I == 0 ? TEXT("river") : I == 1 ? TEXT("falls") : TEXT("shore"),
            PartTime[I] > 0 ? PartFrames[I] / PartTime[I] : 0.f, PartWorst[I] * 1000.f);
    if (Music && !bSkipping) Music->FadeOut(5.f, 0.f);   // (it goes on under the glade as the region's own comes up)
    for (UAudioComponent* A : {Rush, Roar}) if (A) A->Stop();
    if (AFeywildSetting* S = AFeywildSetting::Get(GetWorld())) { S->ShowRiver(false); S->SetShade(1.f); }
    AChuckCharacter* C = Chuck.Get();
    if (C) C->EndFeyRiver();
    if (auto* PC = C ? Cast<APlayerController>(C->GetController()) : nullptr)
    {
        // Into the game's own camera behind him; after a skip, up out of the black.
        PC->SetViewTargetWithBlend(C, bSkipping ? 0.f : 1.2f, VTBlend_EaseInOut, 2.f);
        if (bSkipping && PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 1.f, FLinearColor::Black, false, false);
    }
    if (Camera) Camera->SetLifeSpan(2.f);
    Destroy();
}

void AFeyRiverScene::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bFinished) return;
    const float Before = Clock;
    // (The first frame builds the stage under the black: its hitch is not scene time.)
    Clock += bStage ? DeltaSeconds : 0.f;
    Events(Before, Clock);
    if (bSkipping && Clock - SkipAt >= .5f) { Finish(); return; }
    if (Clock >= End) { Finish(); return; }
    // In the tunnel the sky's light is all but gone; at the glimpse some of the day outside shows; out of it, all of it.
    if (AFeywildSetting* S = AFeywildSetting::Get(GetWorld()); S && Clock < Falls) S->SetShade(Clock < Glimpse ? .05f : FMath::Lerp(.3f, 1.f, Ease(Span(Clock, Out, Out + 1.4f))));
    const int32 Part = Clock < Falls ? 0 : Clock < Wade ? 1 : 2;
    if (Clock > .5f) { PartFrames[Part] += 1; PartTime[Part] += DeltaSeconds; PartWorst[Part] = FMath::Max(PartWorst[Part], DeltaSeconds); }
    UpdateChuck(DeltaSeconds);
    UpdateSound(DeltaSeconds);
    if (Camera && Chuck.IsValid()) UpdateCamera();
}
