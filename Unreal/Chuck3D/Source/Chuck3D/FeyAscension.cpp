#include "FeyAscension.h"
#include "FeyMap.h"
#include "FeyMesh.h"
#include "FeyDelights.h"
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
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWave.h"

// The Ascension (Claude, 2026-11-30; FeyAscension.h). As the river's scene: the clock is scene time, Chuck is placed and posed
// each frame, the stage is the playable map (the stair, the tower and its platform are FeyMap's). Positions are local. From the
// cut to his close-up the stair is one spiral lifted and turned about the tower's axis (AFeyMap::PoseStair), his step its last.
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
    constexpr float Underside = 38000.f - 950.f;            // (the tower cloud's underside: FeyMap's TowerBase - 950)
    // (scene time, lift cm) from the music's hit: slow away, quickening, his step drawn up into the cloud's underside by the
    // end of the side view (his feet 3 m inside it)
    const float RideT[] = {F::Catch, F::Lift, F::Reel, F::Look, F::Over, F::Ahead, F::Loom, F::Draw, F::Arrive};
    const float RideL[] = {0.f, 300.f, 2600.f, 8000.f, 15000.f, 22000.f, 28000.f, 33500.f, Underside + 300.f - 204.f};
    constexpr int32 RideN = UE_ARRAY_COUNT(RideT);
    float Ride(float T)   // (monotone cubic through the keys, still at the start)
    {
        if (T <= RideT[0]) return RideL[0];
        if (T >= RideT[RideN - 1]) return RideL[RideN - 1];
        float D[RideN - 1], M[RideN];
        for (int32 I = 0; I + 1 < RideN; ++I) D[I] = (RideL[I + 1] - RideL[I]) / (RideT[I + 1] - RideT[I]);
        M[0] = 0.f; M[RideN - 1] = D[RideN - 2];
        for (int32 I = 1; I + 1 < RideN; ++I) M[I] = .5f * (D[I - 1] + D[I]);
        for (int32 I = 0; I + 1 < RideN; ++I)
        {
            const float A = M[I] / D[I], B = M[I + 1] / D[I], Q = A * A + B * B;
            if (Q > 9.f) { const float Tau = 3.f / FMath::Sqrt(Q); M[I] = Tau * A * D[I]; M[I + 1] = Tau * B * D[I]; }
        }
        int32 I = 0; while (I + 2 < RideN && T >= RideT[I + 1]) ++I;
        const float H = RideT[I + 1] - RideT[I], U = (T - RideT[I]) / H, U2 = U * U, U3 = U2 * U;
        return (2 * U3 - 3 * U2 + 1) * RideL[I] + (U3 - 2 * U2 + U) * H * M[I] + (-2 * U3 + 3 * U2) * RideL[I + 1] + (U3 - U2) * H * M[I + 1];
    }
    float TanYaw(float S)
    {
        const float Last = float(StairCount()) - .5f, Sa = FMath::Clamp(S - .4f, 0.f, Last), Sb = FMath::Clamp(S + .4f, 0.f, Last);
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
    // Where his step comes up out of the tower's cloud at the platform's mouth, and how it swells into a cloud platform.
    FVector MouthAt(float T)
    {
        const float Grow = Ease(Span(T, F::Arrive + 1.f, F::Docked + 1.f));
        return StairTop(float(StairCount()) - .5f) - FVector(0, 0, 650.f * (1.f - Ease(Span(T, F::Arrive, F::Docked))) + 4.f * Grow);
    }
    // The swans' passes: when, how far out from the camera (cm), how high in the frame (-1 its foot, 1 its top), which way.
    struct FPass { float T0, T1, Depth, Height, Way; };
    const FPass Passes[] = {{F::Reel + 1.f, F::Look - 1.f, 3200.f, .1f, 1.f}, {F::Look + .5f, F::Over - .5f, 2400.f, -.1f, -1.f},
                            {F::Over + .5f, F::Ahead - .5f, 2000.f, -.4f, 1.f}, {F::Loom + .4f, F::Draw - .3f, 4500.f, -.45f, -1.f}};
    constexpr int32 NSwans = 5;
}

int32 AFeyAscension::HisStep() { return int32(HoldS); }

float AFeyAscension::StepAt(float T)
{
    if (T < Climb) return WalkS0 + T * Pace;
    if (T < JoltAt) return ClimbS0 + (T - Climb) * Pace;
    return HoldS + .03f * Ease(Span(T, JoltAt, JoltAt + .35f));   // (a stumble forward, then he stays on his step)
}

float AFeyAscension::LiftAt(float T) { return Ride(T); }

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
    // (2026-11-30, the user: the Feywild's music stayed on under the scene's) Faded out, held off until the scene is over.
    if (auto* Mode = World->GetAuthGameMode<ADockGameMode>()) { Mode->FadeOutMusic(1.5f); Mode->HoldMusic(End + 3.f); }
    // (the user's own track for this scene; its first 91 s, faded out at the end)
    if (auto* Song = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SW_ZephyrosAscension.SW_ZephyrosAscension")))
    {
        Scene->Music = UGameplayStatics::CreateSound2D(World, Song, .6f, 1.f, 0.f, nullptr, false, true);
        if (Scene->Music) Scene->Music->FadeIn(.6f, .6f);
    }
    if (AFeyMap* Map = AFeyMap::Get(World)) Map->SetStairFrom(-1.f);   // (all of it, should it have been drawn up before)
    // The swans (hidden until their passes), the Feywild's own (FeyDelights).
    UMaterialInterface* Plant = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyPlant.M_FeyPlant"));
    auto Mesh = [&](USceneComponent* Parent, FMapSurf& S)
    {
        auto* M = NewObject<UProceduralMeshComponent>(Scene); M->SetupAttachment(Parent); M->RegisterComponent();
        M->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); M->SetMaterial(0, Plant); M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->bNeverDistanceCull = true;
    };
    for (int32 I = 0; I < NSwans; ++I)
    {
        auto* Body = NewObject<USceneComponent>(Scene); Body->SetupAttachment(Scene->RootComponent); Body->SetMobility(EComponentMobility::Movable); Body->RegisterComponent();
        FMapSurf S; FeyDelightsKit::SwanBody(S); Mesh(Body, S);
        for (const float Sd : {1.f, -1.f})
        {
            auto* Hinge = NewObject<USceneComponent>(Scene); Hinge->SetupAttachment(Body); Hinge->SetMobility(EComponentMobility::Movable); Hinge->RegisterComponent();
            Hinge->SetRelativeLocation(FVector(14.f, Sd * 12.f, 8.f));
            FMapSurf W; FeyDelightsKit::SwanWing(W, Sd); Mesh(Hinge, W);
            Scene->SwanWings.Add(Hinge);
        }
        Body->SetVisibility(false, true);
        Scene->Swans.Add(Body);
    }
    Scene->WalkFrom = StairTop(float(StairCount()) - .5f);
    Scene->WalkTo = Scene->WalkFrom + FVector((PlatformCentre() - FVector2D(Scene->WalkFrom)).GetSafeNormal() * 72.f * (End - StepOff - .4f), 0.f);
    Scene->WalkTo.Z = TowerFoot();
    Scene->Yaw = TanYaw(WalkS0);
    ++Started;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ASCENSION_START music=%d from=%s to=%s hold=%.2f swans=%d"), Scene->Music != nullptr, *Scene->WalkFrom.ToCompactString(), *Scene->WalkTo.ToCompactString(), HoldS, Scene->Swans.Num());
    return Scene;
}

bool AFeyAscension::IsMusicPlaying() const { return Music && Music->IsPlaying(); }

const TCHAR* AFeyAscension::GetShot() const
{
    const float T = Clock;
    return T < Climb ? TEXT("Foot") : T < Lurch ? TEXT("Climb") : T < Last ? TEXT("Lurch") : T < Catch ? TEXT("Last")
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
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADockGameMode>()) Mode->HoldMusic(1.5f);   // (the Feywild's music back soon after)
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ASCENSION_SKIP at=%.2f"), Clock);
}

void AFeyAscension::UpdateStair(bool bCut)
{
    AFeyMap* Map = AFeyMap::Get(GetWorld());
    if (!Map) return;
    const int32 Mine = HisStep();
    // Before the cut to his close-up the stair stands as built (it only shudders); from it, his step is the end.
    const bool bRide = Clock >= Last;
    Map->PoseStair(LiftNow, TurnOf(LiftNow), Jolt, Clock, bRide ? float(Mine) : -1.f, Mine, bCut && bRide);
    if (Clock >= Arrive)   // (his step alone, coming up out of the cloud at the platform's mouth)
    {
        const float Grow = Ease(Span(Clock, Arrive + 1.f, Docked + 1.f));
        Map->PoseStairPart(Mine, MouthAt(Clock), TanYaw(float(StairCount()) - .9f) - TanYaw(Mine + .5f), FVector(FMath::Lerp(1.f, 2.2f, Grow), FMath::Lerp(1.f, 2.2f, Grow), FMath::Lerp(1.f, 1.3f, Grow)));
    }
}

void AFeyAscension::UpdateSwans()
{
    if (!Camera) return;
    const UCameraComponent* Lens = Camera->GetCameraComponent();
    const FVector Cam = Camera->GetActorLocation(); const FRotator Rot = Camera->GetActorRotation();
    const FVector Fw = Rot.Vector(), Rt = FRotationMatrix(Rot).GetUnitAxis(EAxis::Y), Upv = FRotationMatrix(Rot).GetUnitAxis(EAxis::Z);
    const float Th = FMath::Tan(FMath::DegreesToRadians(Lens->FieldOfView * .5f)), Tv = Th * 9.f / 16.f;
    const FPass* On = nullptr;
    for (const FPass& P : Passes) if (Clock >= P.T0 && Clock < P.T1) On = &P;
    for (int32 I = 0; I < Swans.Num(); ++I)
    {
        USceneComponent* Body = Swans[I];
        if (!On || bSkipping) { if (Body->IsVisible()) Body->SetVisibility(false, true); continue; }
        if (!Body->IsVisible()) Body->SetVisibility(true, true);
        // A loose V across the frame, flying level: the lead first, the others behind it to either side.
        const float U = FMath::Lerp(-1.45f, 1.45f, Span(Clock, On->T0, On->T1));
        const FVector Heading = (Rt * On->Way).GetSafeNormal2D(), Across = FVector(-Heading.Y, Heading.X, 0.f);
        const int32 K = (I + 1) / 2; const float Sd = I % 2 ? 1.f : -1.f;
        const FVector Lead = Cam + Fw * On->Depth + Rt * (U * On->Way * Th * On->Depth) + Upv * (On->Height * Tv * On->Depth);
        const FVector At = Lead - Heading * (K * 210.f) + Across * (Sd * K * 170.f) + FVector(0, 0, K * 18.f + 12.f * FMath::Sin(Clock * 2.1f + I));
        Body->SetWorldLocationAndRotation(At, FRotator(0.f, Heading.Rotation().Yaw, 0.f));
        const float Beat = 24.f * FMath::Sin(Clock * 2.1f * PI + I * .8f);
        SwanWings[I * 2]->SetRelativeRotation(FRotator(0, 0, Beat)); SwanWings[I * 2 + 1]->SetRelativeRotation(FRotator(0, 0, -Beat));
    }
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
    LiftNow = LiftAt(T);
    const float Turn = TurnOf(LiftNow);
    float Want = TanYaw(StepNow) + FMath::RadiansToDegrees(Turn);
    if (T < StepOff)
    {
        if (T < Arrive) Feet = AFeyMap::StairScrew(StairTop(StepNow), LiftNow, Turn) + FVector(0, 0, AFeyMap::StairRipple(int32(StepNow), Jolt, T));
        else { Feet = MouthAt(T) + FVector(0, 0, 4.f * Ease(Span(T, Arrive + 1.f, Docked + 1.f))); Want = TanYaw(float(StairCount()) - .9f); }
        // Where he looks: forward; back down the stair after the jolt until it lifts; left and right high up; the tower.
        float Off = 0;
        if (T > JoltAt + 1.4f && T < Catch + .7f) Off = 160.f;
        if (T > Look + 1.f && T < Look + 7.f) Off = T < Look + 3.8f ? -65.f : 70.f;
        if (T > Arrive + 2.6f) { const FVector2D To = TowerHub() - FVector2D(Feet); Want = FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)); Off = 0; }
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
    // (turning as a body turns: easing in, at most 200 degrees a second; a cut is no reason to snap)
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
    const float Turn = TurnOf(LiftNow);
    const FVector Tan = FVector(Dir2(FMath::DegreesToRadians(TanYaw(StepNow)) + Turn), 0.f);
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
    else if (T < Last)   // ahead of him on the stair: he walks toward it; the jolt; he braces and looks back
    {
        const FVector Q = StairTop(HoldS + 1.05f);
        Aim(Q + OutAt(HoldS + 1.05f) * 190.f + Up * 42.f, B, 45.f);
    }
    else if (T < Catch)   // (cut) close, from just past the stair's new end: he looks back at the air where the steps were
    {
        const FVector P = StairTop(HoldS), Tn = TanAt(HoldS), O = OutAt(HoldS);
        const float U = Ease(Span(T, Last, Catch));
        Aim(P - Tn * (330.f - 40.f * U) + O * 140.f + Up * (75.f + 15.f * U), B + Tn * 160.f + Up * 25.f, 32.f);
    }
    else if (T < Lift)   // from the heart's side, level with him: the stair lifts and turns away, him on its end
    {
        const FVector P = StairTop(HoldS), O = OutAt(HoldS), Tn = TanAt(HoldS);
        Aim(P - O * 520.f - Tn * 160.f + Up * 120.f, B + Up * 10.f, 26.f);
    }
    else if (T < Reel)   // beside him, rising; the hedges sink away
        Aim(B - Out * 420.f - Tan * 160.f + Up * 170.f, B + Tan * 110.f - Up * 40.f, 35.f);
    else if (T < Look)   // far and wide: the spiral rising into the sky, its top in the tower's cloud, a speck at its end
    {
        const FVector2D D = Dir2(.9f + FMath::Atan2(StairTop(HoldS).Y - Hub.Y, StairTop(HoldS).X - Hub.X));
        Aim(FVector(Hub + D * 6200.f, 1500.f + .55f * LiftNow), B + Up * 900.f, 40.f);
    }
    else if (T < Over)   // close on him, high up: he looks back and forth
        Aim(B + Tan * 190.f + Out * 85.f + Up * 25.f, B + Up * 6.f, 40.f);
    else if (T < Ahead)   // high behind him: the Feywild far below
        Aim(B - Tan * 420.f - Out * 120.f + Up * 220.f, B + Out * 900.f + Tan * 250.f - Up * 380.f, 22.f);
    else if (T < Loom)   // from inside the spiral: he rides on, its turns rising above him into the cloud
        Aim(B - Out * 850.f - Tan * 220.f + Up * 60.f, B + Up * 170.f + Tan * 200.f, 24.f);
    else if (T < Draw)   // from far out under the tower's cloud: the tower above, the spiral going up into the cloud
    {
        const FVector2D D = Dir2(FMath::Atan2(StairTop(100.f).Y - Hub.Y, StairTop(100.f).X - Hub.X) - .35f);
        const float Push = Ease(Span(T, Loom, Draw));
        Aim(FVector(Hub + D * (24000.f - 2000.f * Push), 14000.f + 2000.f * Push), FVector(Hub + D * 2500.f, 36000.f), 26.f);
    }
    else if (T < Arrive)   // the 2D game's side view: the tower on its cloud, the stair drawn up into it, him with it
        Aim(FVector(Hub + Side * 23000.f + Face * 2600.f, 36400.f), FVector(Hub + Face * 1200.f, 39600.f), 16.f);
    else   // beyond the platform's mouth: his step rises out of the cloud and swells into a cloud platform; he looks to the tower, steps onto the stone
    {
        const FVector Top = StairTop(float(StairCount()) - .5f), F3(Face, 0.f), S3(Side, 0.f);
        const FVector Tower(Hub + Face * 1800.f, TowerFoot() + 900.f);
        // (out in the air beyond the platform's mouth, above the cloud's heaps)
        Aim(Top + F3 * 650.f + S3 * 470.f + Up * 200.f, FMath::Lerp(B, Tower, .2f * Ease(Span(T, StepOff, End))), 28.f);
    }
}

void AFeyAscension::Finish()
{
    if (bFinished) return;
    bFinished = true; ++Finished;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ASCENSION_END at=%.2f skipped=%d lift=%.0f music=%d"), Clock, bSkipping, LiftNow, IsMusicPlaying());
    AFeyMap::bAscended = true; AFeyMap::LandedPart = HisStep();
    if (AFeyMap* Map = AFeyMap::Get(GetWorld())) { Map->SetStairFrom(float(StairCount())); Map->PoseStairLanded(); }
    if (Music) Music->FadeOut(bSkipping ? .3f : 1.f, 0.f);
    for (USceneComponent* Sw : Swans) if (Sw) Sw->SetVisibility(false, true);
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
    const TCHAR* Shot = GetShot(); const bool bCut = Shot != LastShot; LastShot = Shot;
    UpdateChuck(DeltaSeconds);
    UpdateStair(bCut);
    UpdateCamera();
    UpdateSwans();
    if (Music && Clock >= End - 3.f && !bFaded) { Music->FadeOut(3.f, 0.f); bFaded = true; }
    if (Clock >= End) Finish();
}
