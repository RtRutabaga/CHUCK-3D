#include "FeyAscension.h"
#include "FeyMap.h"
#include "FeywildSetting.h"
#include "ChuckCharacter.h"
#include "DockGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

// The Ascension (Claude, 2026-11-30; FeyAscension.h). As the river's scene: the clock is scene time, Chuck is placed and posed
// each frame, the stage is the playable map (the stair, the tower and its platform are FeyMap's). Positions are local.
using namespace FeyMap;

int32 AFeyAscension::Started = 0;
int32 AFeyAscension::Finished = 0;
int32 AFeyAscension::Skipped = 0;

namespace
{
    float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    float Span(float T, float A, float B) { return FMath::Clamp((T - A) / (B - A), 0.f, 1.f); }
    using F = AFeyAscension;
    constexpr float RideEnd = 40.6f, WalkEnd = 44.f;
    // (scene time, step): slow away from the foot, quicker as the steps grow, slowing onto the platform
    const FVector2D Keys[] = {{0.f, .5f}, {1.6f, .5f}, {F::Rise, 5.f}, {F::Band, 18.f}, {F::Over, 40.f}, {F::Loom, 74.f}, {F::Draw, 128.f}, {F::Platform, 148.4f}, {RideEnd, 149.f}};
    FVector2D Dir2(float A) { return FVector2D(FMath::Cos(A), FMath::Sin(A)); }
}

AFeyAscension::AFeyAscension()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PrePhysics;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AFeyAscension* AFeyAscension::Start(AChuckCharacter* Chuck)
{
    UWorld* World = Chuck ? Chuck->GetWorld() : nullptr;
    if (!World) return nullptr;
    auto* Scene = World->SpawnActor<AFeyAscension>(FVector::ZeroVector, FRotator::ZeroRotator);
    Scene->Chuck = Chuck;
    Chuck->AddTickPrerequisiteActor(Scene);
    Scene->Camera = World->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator);
    Scene->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
    if (auto* PC = Cast<APlayerController>(Chuck->GetController()))
    {
        PC->SetViewTargetWithBlend(Scene->Camera, .8f, VTBlend_EaseInOut, 2.f);
    }
    if (auto* Mode = World->GetAuthGameMode<ADockGameMode>()) Mode->HoldMusic(End + 60.f);
    if (auto* Song = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SW_ZephyrosTower.SW_ZephyrosTower")))
    {
        Scene->Music = UGameplayStatics::CreateSound2D(World, Song, .55f, 1.f, 0.f, nullptr, false, true);
        if (Scene->Music) Scene->Music->FadeIn(1.5f, .55f);
    }
    if (AFeyMap* Map = AFeyMap::Get(World)) Map->SetStairFrom(-1.f);   // (all of it, should it have been drawn up before)
    const FVector2D Face = TowerFace();
    Scene->WalkFrom = StairTop(149.f);
    Scene->WalkTo = FVector(PlatformCentre() + Face * 300.f, TowerFoot());
    ++Started;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ASCENSION_START music=%d from=%s to=%s"), Scene->Music != nullptr, *Scene->WalkFrom.ToCompactString(), *Scene->WalkTo.ToCompactString());
    return Scene;
}

bool AFeyAscension::IsMusicPlaying() const { return Music && Music->IsPlaying(); }

const TCHAR* AFeyAscension::GetShot() const
{
    const float T = Clock;
    return T < Rise ? TEXT("Foot") : T < Band ? TEXT("Rise") : T < Over ? TEXT("Band") : T < Loom ? TEXT("Over") : T < Draw ? TEXT("Loom") : T < Platform ? TEXT("Draw") : TEXT("Platform");
}

float AFeyAscension::StepAt(float T)
{
    if (T <= Keys[0].X) return Keys[0].Y;
    for (int32 I = 1; I < UE_ARRAY_COUNT(Keys); ++I)
        if (T < Keys[I].X)
        {
            const FVector2D& A = Keys[I - 1]; const FVector2D& B = Keys[I]; const float U = (T - A.X) / (B.X - A.X);
            return FMath::Lerp(A.Y, B.Y, I == 2 ? U * U : I == UE_ARRAY_COUNT(Keys) - 1 ? 1.f - (1.f - U) * (1.f - U) : U);   // (eased away and in)
        }
    return Keys[UE_ARRAY_COUNT(Keys) - 1].Y;
}

void AFeyAscension::Skip()
{
    if (bSkipping || bFinished) return;
    SkipAt = Clock; bSkipping = true; ++Skipped;
    if (auto* PC = Chuck.IsValid() ? Cast<APlayerController>(Chuck->GetController()) : nullptr)
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, .45f, FLinearColor::Black, false, true);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ASCENSION_SKIP at=%.2f"), Clock);
}

void AFeyAscension::UpdateChuck(float DeltaSeconds)
{
    AChuckCharacter* C = Chuck.Get();
    if (!C) return;
    using EClip = AChuckCharacter::EClip;
    auto Loop = [&](EClip Clip, float Rate)
    {
        if (C->Base != Clip) C->SetClip(Clip, 0, .3f);
        const UAnimSequence* Seq = C->Clips[static_cast<int32>(Clip)];
        C->BaseTime = FMath::Fmod(C->BaseTime + DeltaSeconds * Rate, Seq ? FMath::Max(Seq->GetPlayLength(), .1f) : 1.f);
    };
    const float Hh = C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 1.f;   // (not GetSimpleCollisionHalfHeight: 0 while his collision is off)
    FVector At; float Yaw;
    if (Clock < RideEnd)
    {
        StepNow = StepAt(Clock);
        At = StairTop(StepNow);
        const FVector Ahead = StairTop(FMath::Min(StepNow + .4f, float(StairCount() - 1))) - StairTop(FMath::Max(StepNow - .4f, 0.f));
        Yaw = FMath::RadiansToDegrees(FMath::Atan2(Ahead.Y, Ahead.X));
        if (Clock > Platform) { const FVector To = WalkTo - At; Yaw = FMath::Lerp(Yaw, FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)), Ease(Span(Clock, Platform, RideEnd))); }
        Loop(EClip::Idle, 1.f);
    }
    else
    {
        StepNow = float(StairCount());
        const float U = Span(Clock, RideEnd, WalkEnd);
        At = FMath::Lerp(WalkFrom, WalkTo, U < 1.f ? U : 1.f);
        const FVector To = WalkTo - WalkFrom; Yaw = FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X));
        if (Clock < WalkEnd) Loop(EClip::WalkLoop, 1.1f); else Loop(EClip::Idle, 1.f);
    }
    C->SetActorLocationAndRotation(FeyWorld(At + FVector(0, 0, Hh)), FRotator(0.f, Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
}

void AFeyAscension::Aim(const FVector& From, const FVector& At, float FocalMM)
{
    UCameraComponent* Lens = Camera->GetCameraComponent();
    const FVector Fw = FeyWorld(From), Aw = FeyWorld(At);
    Camera->SetActorLocationAndRotation(Fw, (Aw - Fw).Rotation());
    Lens->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(36.f / (2.f * FocalMM))));
}

void AFeyAscension::UpdateCamera()
{
    const AChuckCharacter* Ch = Chuck.Get();
    if (!Ch || !Camera) return;
    const FVector C = FeyLocal(Ch->GetActorLocation());
    const FVector2D Hub = TowerHub(), Face = TowerFace(), Side(-Face.Y, Face.X);
    const float S = FMath::Min(StepNow, float(StairCount() - 1));
    const FVector Ahead = StairTop(FMath::Min(S + .4f, float(StairCount() - 1))) - StairTop(FMath::Max(S - .4f, 0.f));
    const FVector Tan = FVector(FVector2D(Ahead).GetSafeNormal(), 0.f);
    const FVector Out = FVector((FVector2D(C) - Hub).GetSafeNormal(), 0.f), Up(0, 0, 1);
    const float T = Clock;
    if (T < Rise)
    {
        const FVector Foot = StairTop(.5f), T0 = (StairTop(1.f) - StairTop(0.f)).GetSafeNormal2D();
        const FVector O0 = FVector((FVector2D(Foot) - Hub).GetSafeNormal(), 0.f);
        Aim(Foot - T0 * 470.f - O0 * 90.f + Up * (180.f + 40.f * Ease(Span(T, 2.f, Rise))), C + Up * 20.f, 32.f);
    }
    else if (T < Band) Aim(C - Out * 340.f - Tan * 100.f + Up * (130.f + 40.f * Span(T, Rise, Band)), C + Out * 260.f + Tan * 80.f - Up * 90.f, 30.f);
    else if (T < Over)
    {
        const FVector2D D = Dir2(FMath::Atan2(StairTop(28.f).Y - Hub.Y, StairTop(28.f).X - Hub.X) + .9f);
        Aim(FVector(Hub + D * 5600.f, 2500.f + 300.f * Span(T, Band, Over)), C + Up * 10.f, 55.f);
    }
    else if (T < Loom) Aim(C - Tan * 300.f - Out * 70.f + Up * 130.f, C + Out * 900.f + Tan * 250.f - Up * 380.f, 22.f);
    else if (T < Draw)
    {
        const FVector2D D = Dir2(FMath::Atan2(StairTop(100.f).Y - Hub.Y, StairTop(100.f).X - Hub.X) - .35f);
        const float Push = Ease(Span(T, Loom, Draw));
        // (from far enough out that the tower shows over the cloud's rim; he is a speck on the band below it)
        Aim(FVector(Hub + D * (24000.f - 2000.f * Push), 14000.f + 2000.f * Push), FVector(Hub + D * 2500.f, 36000.f), 26.f);
    }
    else if (T < Platform)
    {
        Aim(FVector(Hub + Side * 23000.f + Face * 2600.f, 36400.f), FVector(Hub + Face * 2400.f, 40600.f), 16.f);
    }
    else
    {
        const FVector F3(Face, 0.f);
        Aim(C + F3 * 330.f + Up * 95.f - FVector(Side, 0.f) * 70.f, C - F3 * 500.f + Up * (60.f + 420.f * Ease(Span(T, WalkEnd - .5f, End))), 30.f);
    }
}

void AFeyAscension::Finish()
{
    if (bFinished) return;
    bFinished = true; ++Finished;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ASCENSION_END at=%.2f skipped=%d step=%.1f music=%d"), Clock, bSkipping, StepNow, IsMusicPlaying());
    AFeyMap::bAscended = true;
    if (AFeyMap* Map = AFeyMap::Get(GetWorld())) Map->SetStairFrom(float(StairCount()));
    AChuckCharacter* C = Chuck.Get();
    const FVector To = FVector(TowerHub(), 0.f) - WalkTo;
    if (C) C->EndFeyAscension(FeyWorld(WalkTo + FVector(0, 0, C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f)), FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)));
    if (auto* PC = C ? Cast<APlayerController>(C->GetController()) : nullptr)
    {
        PC->SetViewTargetWithBlend(C, bSkipping ? 0.f : 1.4f, VTBlend_EaseInOut, 2.f);
        if (bSkipping && PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 1.f, FLinearColor::Black, false, false);
    }
    if (Camera) Camera->SetLifeSpan(2.f);
    Destroy();
}

void AFeyAscension::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bFinished) return;
    Clock += DeltaSeconds;
    if (bSkipping)
    {
        if (Clock - SkipAt > .5f) Finish();
        return;
    }
    UpdateChuck(DeltaSeconds);
    UpdateCamera();
    if (Clock > Draw - 1.f)
        if (AFeyMap* Map = AFeyMap::Get(GetWorld())) Map->SetStairFrom(StepNow - 7.f);   // (drawn up behind him)
    if (Clock >= End) Finish();
}
