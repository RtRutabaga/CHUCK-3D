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
// each frame, the stage is the playable map (the stair, its rider tread, the tower and its platform are FeyMap's). Positions
// are local. The stair is drawn up by AFeyMap::PoseStair; his step, once it is the last, is the rider tread.
using namespace FeyMap;

int32 AFeyAscension::Started = 0;
int32 AFeyAscension::Finished = 0;
int32 AFeyAscension::Skipped = 0;

namespace
{
    using F = AFeyAscension;
    float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    float Span(float T, float A, float B) { return FMath::Clamp((T - A) / (B - A), 0.f, 1.f); }
    FVector2D Dir2(float A) { return FVector2D(FMath::Cos(A), FMath::Sin(A)); }
    constexpr float Pace = 72.f / 430.f;                    // (his walk, 72 cm/s, in the lower treads' 430 cm steps)
    constexpr float WalkS0 = .5f, ClimbS0 = 3.7f;           // (the step at the start of each walking shot)
    constexpr float HoldS = ClimbS0 + (F::JoltAt - F::Climb) * Pace;   // (where the jolt stops him)
    // (scene time, step) from the moment his step lifts: slow away, quickening up the spiral, slowing onto the platform
    const float RideT[] = {F::Catch, F::Lift, F::Reel, F::Look, F::Over, F::Ahead, F::Loom, F::Draw, F::Arrive, F::Docked};
    const float RideS[] = {HoldS, 7.5f, 20.f, 50.f, 75.f, 100.f, 118.f, 132.f, 147.6f, 149.5f};   // (149.5: the middle of the last tread, level with the platform)
    constexpr int32 RideN = UE_ARRAY_COUNT(RideT);
    float Ride(float T)   // (monotone cubic through the keys, still at both ends)
    {
        if (T <= RideT[0]) return RideS[0];
        if (T >= RideT[RideN - 1]) return RideS[RideN - 1];
        float D[RideN - 1], M[RideN];
        for (int32 I = 0; I + 1 < RideN; ++I) D[I] = (RideS[I + 1] - RideS[I]) / (RideT[I + 1] - RideT[I]);
        M[0] = M[RideN - 1] = 0.f;
        for (int32 I = 1; I + 1 < RideN; ++I) M[I] = .5f * (D[I - 1] + D[I]);
        for (int32 I = 0; I + 1 < RideN; ++I)
        {
            const float A = M[I] / D[I], B = M[I + 1] / D[I], Q = A * A + B * B;
            if (Q > 9.f) { const float Tau = 3.f / FMath::Sqrt(Q); M[I] = Tau * A * D[I]; M[I + 1] = Tau * B * D[I]; }
        }
        int32 I = 0; while (I + 2 < RideN && T >= RideT[I + 1]) ++I;
        const float H = RideT[I + 1] - RideT[I], U = (T - RideT[I]) / H, U2 = U * U, U3 = U2 * U;
        return (2 * U3 - 3 * U2 + 1) * RideS[I] + (U3 - 2 * U2 + U) * H * M[I] + (-2 * U3 + 3 * U2) * RideS[I + 1] + (U3 - U2) * H * M[I + 1];
    }
    /** The middle of the tread at step S with its rise spread evenly from step to step (the rider's smooth path). */
    FVector RideTop(float S)
    {
        const float Ns = float(StairCount()), U = FMath::Clamp(S - .5f, 0.f, Ns - 1.f), I = FMath::Min(FMath::FloorToFloat(U), Ns - 2.f);
        const float Za = StairTop(I + .5f).Z, Zb = StairTop(I + 1.5f).Z;
        const FVector P = StairTop(S);
        return FVector(P.X, P.Y, FMath::Lerp(Za, Zb, FMath::Clamp(U - I, 0.f, 1.f)));
    }
    float TanYaw(float S)
    {
        const float Last = float(StairCount() - 1), Sa = FMath::Clamp(S - .4f, 0.f, Last), Sb = FMath::Clamp(S + .4f, 0.f, Last);
        const FVector D = StairTop(Sb) - StairTop(Sa);
        return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
    }
    float JoltOf(float T)
    {
        float J = 0;
        if (T > F::JoltAt - .8f && T < F::JoltAt) J += 2.5f * Span(T, F::JoltAt - .8f, F::JoltAt);                // (a tremor first)
        if (T >= F::JoltAt && T < F::JoltAt + 3.5f) J += 24.f * FMath::Exp(-(T - F::JoltAt) * 1.8f);
        if (T >= F::Catch && T < F::Catch + 2.f) J += 9.f * FMath::Exp(-(T - F::Catch) * 3.f);
        return J;
    }
}

float AFeyAscension::StepAt(float T)
{
    if (T < Climb) return WalkS0 + T * Pace;
    if (T < JoltAt) return ClimbS0 + (T - Climb) * Pace;
    if (T < Catch) return HoldS + .03f * Ease(Span(T, JoltAt, JoltAt + .35f));   // (a stumble forward)
    return Ride(T) + .03f * (1.f - Ease(Span(T, Catch, Catch + 1.f)));
}

float AFeyAscension::FrontAt(float T, float S)
{
    if (T < Unravel) return -1.f;
    if (T < Catch) return (HoldS - .6f) * FMath::Pow(Span(T, Unravel, Catch - .4f), 1.6f);
    const float Lead = S + FMath::Lerp(-.6f, 1.f, Ease(Span(T, Catch, Catch + 2.f)));   // (from the step behind him to the one past his)
    return FMath::Max(FMath::Max(Lead, (HoldS - .6f)), FMath::Lerp(Lead, float(StairCount()), Ease(Span(T, Arrive, Docked))));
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
    // (the user's own track for this scene; its first 91 s, faded out at the end)
    if (auto* Song = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SW_ZephyrosAscension.SW_ZephyrosAscension")))
    {
        Scene->Music = UGameplayStatics::CreateSound2D(World, Song, .6f, 1.f, 0.f, nullptr, false, true);
        if (Scene->Music) Scene->Music->FadeIn(.6f, .6f);
    }
    if (AFeyMap* Map = AFeyMap::Get(World)) Map->SetStairFrom(-1.f);   // (all of it, should it have been drawn up before)
    Scene->WalkFrom = StairTop(float(StairCount()) - .5f);
    Scene->WalkTo = Scene->WalkFrom + FVector((PlatformCentre() - FVector2D(Scene->WalkFrom)).GetSafeNormal() * 72.f * (End - StepOff - .4f), 0.f);
    Scene->WalkTo.Z = TowerFoot();
    Scene->Yaw = TanYaw(WalkS0);
    ++Started;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ASCENSION_START music=%d from=%s to=%s hold=%.2f"), Scene->Music != nullptr, *Scene->WalkFrom.ToCompactString(), *Scene->WalkTo.ToCompactString(), HoldS);
    return Scene;
}

bool AFeyAscension::IsMusicPlaying() const { return Music && Music->IsPlaying(); }

const TCHAR* AFeyAscension::GetShot() const
{
    const float T = Clock;
    return T < Climb ? TEXT("Foot") : T < Lurch ? TEXT("Climb") : T < Unravel ? TEXT("Lurch") : T < Brink ? TEXT("Unravel") : T < Catch ? TEXT("Brink")
        : T < Lift ? TEXT("Catch") : T < Reel ? TEXT("Lift") : T < Look ? TEXT("Reel") : T < Over ? TEXT("Look") : T < Ahead ? TEXT("Over")
        : T < Loom ? TEXT("Ahead") : T < Draw ? TEXT("Loom") : T < Arrive ? TEXT("Draw") : TEXT("Arrive");
}

void AFeyAscension::Skip()
{
    if (bSkipping || bFinished) return;
    SkipAt = Clock; bSkipping = true; ++Skipped;
    if (auto* PC = Chuck.IsValid() ? Cast<APlayerController>(Chuck->GetController()) : nullptr)
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, .45f, FLinearColor::Black, false, true);
    if (Music) Music->FadeOut(.5f, 0.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ASCENSION_SKIP at=%.2f"), Clock);
}

void AFeyAscension::UpdateStair()
{
    AFeyMap* Map = AFeyMap::Get(GetWorld());
    if (!Map) return;
    Front = FrontAt(Clock, StepNow);
    Map->PoseStair(Front, Jolt, Clock);
    // The rider: his step, from a little before the drawing-up reaches it; at the top it swells into a cloud platform.
    const bool bShow = Front > StepNow - 3.f;
    const float Grow = Ease(Span(Clock, Arrive + .5f, Docked + .5f));
    const float S = FMath::Min(StepNow, float(StairCount()) - .5f);
    const FVector At = (Clock < Catch ? StairTop(S) : RideTop(S)) + FVector(0, 0, AFeyMap::StairRipple(int32(S) / 3, Jolt, Clock));
    Map->PoseStairRider(bShow, At - FVector(0, 0, 4.f * Grow), TanYaw(S), FVector(FMath::Lerp(1.f, 2.4f, Grow), FMath::Lerp(1.f, 2.4f, Grow), FMath::Lerp(1.f, 1.4f, Grow)));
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
    // A brace (the landing clip, once, slowed) at T0; true while it plays.
    auto Brace = [&](float T0, float Rate, bool& bStarted) -> bool
    {
        const UAnimSequence* Seq = C->Clips[static_cast<int32>(EClip::JumpLand)];
        const float Len = Seq ? Seq->GetPlayLength() : .6f;
        if (Clock < T0 || Clock > T0 + Len / Rate) return false;
        if (!bStarted) { C->SetClip(EClip::JumpLand, 0, .1f); bStarted = true; }
        C->BaseTime = FMath::Min((Clock - T0) * Rate, Len - .01f);
        return true;
    };
    const float Hh = C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 1.f;   // (not GetSimpleCollisionHalfHeight: 0 while his collision is off)
    const float T = Clock;
    StepNow = StepAt(T);
    const float S = FMath::Min(StepNow, float(StairCount()) - .5f);
    float Want = TanYaw(S);
    if (T < StepOff)
    {
        Feet = (T < Catch ? StairTop(S) : RideTop(S)) + FVector(0, 0, AFeyMap::StairRipple(int32(S) / 3, Jolt, T));
        // Where he looks: forward; back down the stair after the jolt until his step lifts; left and right high up; the tower.
        float Off = 0;
        if (T > JoltAt + 1.4f && T < Catch + .7f) Off = 160.f;
        if (T > Look + 1.f && T < Look + 7.f) Off = T < Look + 3.8f ? -65.f : 70.f;
        if (T > Arrive + 1.8f) { const FVector2D To = TowerHub() - FVector2D(Feet); Want = FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)); Off = 0; }
        Want += Off;
        if (T < JoltAt) Loop(EClip::WalkLoop, 1.f);
        else if (!Brace(JoltAt, .45f, bBraced) && !Brace(Catch, .4f, bCaught)) Loop(EClip::Idle, 1.f);
    }
    else
    {
        const float U = Span(T, StepOff, End - .4f);
        Feet = FMath::Lerp(WalkFrom, WalkTo, U);
        const FVector To = WalkTo - WalkFrom; Want = FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X));
        if (U < 1.f) Loop(EClip::WalkLoop, 1.f); else Loop(EClip::Idle, 1.f);
    }
    // (turning as a body turns: quick to start, easing in)
    { const float D = FMath::FindDeltaAngleDegrees(Yaw, Want); Yaw += FMath::Clamp(D * (1.f - FMath::Exp(-5.f * DeltaSeconds)), -200.f * DeltaSeconds, 200.f * DeltaSeconds); }
    C->SetActorLocationAndRotation(FeyWorld(Feet + FVector(0, 0, Hh)), FRotator(0.f, Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
}

void AFeyAscension::Aim(const FVector& From, const FVector& At, float FocalMM)
{
    UCameraComponent* Lens = Camera->GetCameraComponent();
    const float Sh = Jolt * .22f;   // (the camera feels the jolts)
    const FVector Fw = FeyWorld(From + FVector(FMath::Sin(Clock * 37.f), FMath::Cos(Clock * 29.f), FMath::Sin(Clock * 23.f + 1.f)) * Sh), Aw = FeyWorld(At);
    Camera->SetActorLocationAndRotation(Fw, (Aw - Fw).Rotation());
    Lens->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(36.f / (2.f * FocalMM))));
}

void AFeyAscension::UpdateCamera()
{
    if (!Camera) return;
    const FVector2D Hub = TowerHub(), Face = TowerFace(), Side(-Face.Y, Face.X);
    const float S = FMath::Min(StepNow, float(StairCount()) - .5f);
    const FVector Tan = FVector(Dir2(FMath::DegreesToRadians(TanYaw(S))), 0.f);
    const FVector Out = FVector((FVector2D(Feet) - Hub).GetSafeNormal(), 0.f), Up(0, 0, 1);
    const FVector B = Feet + Up * 28.f;   // (his middle)
    const float T = Clock;
    auto TanAt = [&](float Sx) { return FVector(Dir2(FMath::DegreesToRadians(TanYaw(Sx))), 0.f); };
    auto OutAt = [&](float Sx) { return FVector((FVector2D(StairTop(Sx)) - Hub).GetSafeNormal(), 0.f); };
    if (T < Climb)   // low behind him on the courtyard's floor, rising a little, tilting up the stair ahead
    {
        const FVector P0 = StairTop(WalkS0), T0 = TanAt(WalkS0), O0 = OutAt(WalkS0);
        const float U = Ease(T / Climb);
        Aim(P0 - T0 * (430.f - 80.f * U) + O0 * 90.f + Up * (30.f + 50.f * U), B + T0 * 150.f + Up * (20.f + 110.f * Ease(Span(T, 2.f, Climb))), 28.f);
    }
    else if (T < Lurch)   // beside him, outside the spiral, tracking; the fountain behind
        Aim(Feet + Out * 300.f - Tan * 110.f + Up * 50.f, B + Tan * 70.f - Out * 20.f, 35.f);
    else if (T < Unravel)   // ahead of him on the stair: he walks toward it; the jolt; he braces and looks back
    {
        const FVector Q = StairTop(HoldS + 1.05f);
        Aim(Q + OutAt(HoldS + 1.05f) * 190.f + Up * 42.f, B, 45.f);
    }
    else if (T < Brink)   // wide from the courtyard: the stair drawn up from its foot toward him
    {
        // (craned up over the fountain, looking out across the heart at the stair's first turn)
        const float A = FMath::Atan2(StairTop(3.6f).Y - Hub.Y, StairTop(3.6f).X - Hub.X);
        const float U = Ease(Span(T, Unravel, Brink));
        Aim(FVector(Hub - Dir2(A) * (260.f + 60.f * U), 560.f - 60.f * U), StairTop(3.6f) + Up * 30.f, 20.f);
    }
    else if (T < Catch)   // over his shoulder as he looks back: it reaches the step behind him
        Aim(B + Tan * 120.f + Out * 55.f + Up * 60.f, Feet - Tan * 380.f - Up * 40.f, 28.f);
    else if (T < Lift)   // low, outside: his step lifts away up the spiral, him on it
    {
        const FVector P = StairTop(HoldS), O = OutAt(HoldS), Tn = TanAt(HoldS);
        Aim(P - O * 520.f - Tn * 160.f + Up * 120.f, B + Up * 10.f, 26.f);   // (from the heart's side, level with him: the hedges are close outside)
    }
    else if (T < Reel)   // beside him, riding up; the hedges sink away
        Aim(B - Out * 420.f - Tan * 160.f + Up * 170.f, B + Tan * 110.f - Up * 40.f, 35.f);
    else if (T < Look)   // far and wide: the band reeling up into the sky, a speck at its end
    {
        const FVector2D D = Dir2(FMath::Atan2(StairTop(35.f).Y - Hub.Y, StairTop(35.f).X - Hub.X) + .9f);
        Aim(FVector(Hub + D * 5600.f, 2300.f + 600.f * Span(T, Reel, Look)), B + Up * 150.f, 50.f);
    }
    else if (T < Over)   // close on him, high up: he looks back and forth
        Aim(B + Tan * 190.f + Out * 85.f + Up * 25.f, B + Up * 6.f, 40.f);
    else if (T < Ahead)   // high behind him: the Feywild far below
        Aim(B - Tan * 420.f - Out * 120.f + Up * 220.f, B + Out * 900.f + Tan * 250.f - Up * 380.f, 22.f);
    else if (T < Loom)   // from out to the side: he rides on, the stair winding up beyond him into the tower's cloud
        Aim(B - Out * 1300.f - Tan * 300.f + Up * 60.f, B + Up * 300.f + Tan * 350.f, 35.f);
    else if (T < Draw)   // from far out under the tower's cloud: the tower above, he a speck on the band
    {
        const FVector2D D = Dir2(FMath::Atan2(StairTop(100.f).Y - Hub.Y, StairTop(100.f).X - Hub.X) - .35f);
        const float Push = Ease(Span(T, Loom, Draw));
        Aim(FVector(Hub + D * (24000.f - 2000.f * Push), 14000.f + 2000.f * Push), FVector(Hub + D * 2500.f, 36000.f), 26.f);
    }
    else if (T < Arrive)   // the 2D game's side view: the tower on its cloud, the stair drawing in after him
        Aim(FVector(Hub + Side * 23000.f + Face * 2600.f, 36400.f), FVector(Hub + Face * 2400.f, 40600.f), 16.f);
    else   // beyond the platform's mouth: his step rises to it and swells into a cloud platform; he looks to the tower, steps onto the stone
    {
        const FVector Top = StairTop(float(StairCount()) - .5f), F3(Face, 0.f), S3(Side, 0.f);
        const FVector Tower(Hub + Face * 1800.f, TowerFoot() + 900.f);
        // (out in the air beyond the platform's mouth, above the cloud's heaps: he rises past the platform's wall on his step,
        // it swells into a cloud platform at the mouth, he turns to the tower and steps onto the stone toward the doors)
        Aim(Top + F3 * 650.f + S3 * 470.f + Up * 200.f, FMath::Lerp(B, Tower, .2f * Ease(Span(T, StepOff, End))), 28.f);
    }
}

void AFeyAscension::Finish()
{
    if (bFinished) return;
    bFinished = true; ++Finished;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ASCENSION_END at=%.2f skipped=%d step=%.1f music=%d"), Clock, bSkipping, StepNow, IsMusicPlaying());
    AFeyMap::bAscended = true;
    if (AFeyMap* Map = AFeyMap::Get(GetWorld())) { Map->SetStairFrom(float(StairCount())); Map->PoseStairLanded(); }
    if (Music) Music->FadeOut(bSkipping ? .3f : 1.f, 0.f);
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
    Jolt = JoltOf(Clock);
    UpdateChuck(DeltaSeconds);
    UpdateStair();
    UpdateCamera();
    if (Music && Clock >= End - 3.f && !bFaded) { Music->FadeOut(3.f, 0.f); bFaded = true; }
    if (Clock >= End) Finish();
}
