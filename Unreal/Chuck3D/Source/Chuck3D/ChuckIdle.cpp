// Left standing (2026-12-27, the user: "Add an idle animation for Chuck when player is idle for long enough ... Chuck pulls his
// cigarette out and exhales while holding his cigarette in a natural way and generally smokes in a natural and cool looking
// way, also add version for when he's close to a wall for where he leans against the wall").
// After IdleAfter seconds with no move asked of him he takes the cigarette from his mouth and smokes it (SmokeIn, then
// SmokeLoop). With a flat wall close by he turns his back to it, steps back to it and smokes leaning on it (LeanIn, LeanLoop).
// His gait stays Idle throughout, so any move starts at once; the clips key the cigarette's own bone, so the fade out of
// them hands it back to his mouth. Looking round with the camera does not disturb him.
// -ChuckIdleAfter=<s> changes the wait; ChuckIdleTest.cpp tries it.
#include "ChuckCharacter.h"
#include "ChuckAnimInstance.h"
#include "ChuckClipData.h"
#include "FeywildSetting.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
    constexpr float IdleLeanReach = 24.f;    // how far from the capsule's side a wall may be
    constexpr float IdleBackSpeed = 15.f;    // cm/s, in small steps, back to the wall
    constexpr float IdleTurnSpeed = 90.f;    // degrees/s, the last of the turn, as he steps
    float IdleAfter()
    {
        static const float Wait = []() { float S = 20.f; FParse::Value(FCommandLine::Get(), TEXT("ChuckIdleAfter="), S); return S; }();
        return Wait;
    }
    bool IdleTest() { static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("ChuckIdleTest")); return bTest; }
}

bool AChuckCharacter::IsSmokeClip(EClip Clip) { return Clip == EClip::SmokeIn || Clip == EClip::SmokeLoop || Clip == EClip::LeanIn || Clip == EClip::LeanLoop; }
bool AChuckCharacter::IsIdleSmoking() const { return IsSmokeClip(Base) && Gait == EGait::Idle; }
bool AChuckCharacter::IsLeaning() const { return IsIdleSmoking() && (Base == EClip::LeanIn || Base == EClip::LeanLoop); }
const TCHAR* AChuckCharacter::GetIdleActName() const
{
    static const TCHAR* Names[] = {TEXT("None"), TEXT("Turn"), TEXT("Back"), TEXT("In"), TEXT("Loop")};
    return Names[static_cast<int32>(IdleAct)];
}

bool AChuckCharacter::FindLeanWall(const FVector& From, FVector& Spot, FVector& Normal) const
{
    const float Half = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), Radius = GetCapsuleComponent()->GetUnscaledCapsuleRadius();
    const FVector Feet = From - FVector(0, 0, Half);
    FCollisionQueryParams Solid(SCENE_QUERY_STAT(ChuckLeanWall), false, this), Seen(SCENE_QUERY_STAT(ChuckLeanSeen), true, this);
    const auto Still = [](const FHitResult& H)
    {
        const UPrimitiveComponent* C = H.GetComponent();
        return C && !Cast<APawn>(H.GetActor()) && !C->ComponentHasTag(TEXT("Drift")) && !C->IsSimulatingPhysics();
    };
    // The nearest upright face round him, at chest height.
    FHitResult Best; float Nearest = Radius + IdleLeanReach;
    for (int32 I = 0; I < 24; ++I)
    {
        const FVector Dir = FRotator(0, I * 15.f, 0).Vector(), Eye = Feet + FVector(0, 0, 34);
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Dir * Nearest, ECC_Pawn, Solid) && Still(Hit) && FMath::Abs(Hit.ImpactNormal.Z) < .1f && Hit.Distance < Nearest)
        { Best = Hit; Nearest = Hit.Distance; }
    }
    if (!Best.bBlockingHit) return false;
    Normal = Best.ImpactNormal.GetSafeNormal2D();
    const FVector Side = FVector::CrossProduct(FVector::UpVector, Normal);
    // Flat behind all of him, from his foot on it to his shoulders, both what stops him and what is drawn.
    float SolidOut = -1e6f, SeenLow = 1e6f, SeenHigh = -1e6f;
    const FVector Mid(Best.ImpactPoint.X, Best.ImpactPoint.Y, Feet.Z);
    for (const float H : {5.f, 14.f, 30.f, 46.f, 56.f})
        for (const float Across : {-11.f, 0.f, 11.f})
        {
            const FVector Eye = Mid + Normal * 22.f + Side * Across + FVector(0, 0, H), End = Eye - Normal * 27.f;
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, End, ECC_Pawn, Solid) || !Still(Hit)) return false;
            SolidOut = FMath::Max(SolidOut, 22.f - Hit.Distance);
            if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, End, ECC_Visibility, Seen) || !Still(Hit)) return false;
            SeenLow = FMath::Min(SeenLow, 22.f - Hit.Distance); SeenHigh = FMath::Max(SeenHigh, 22.f - Hit.Distance);
        }
    if (SeenHigh - SeenLow > 2.2f || SolidOut - SeenHigh > 1.f) return false;   // (rough, or its collision stands off it: he would lean on air)
    Spot = From; { const FVector At = Mid + Normal * (SeenHigh + ChuckClipData::LeanWall); Spot.X = At.X; Spot.Y = At.Y; }
    // Along the wall he stays where he is: only the way to it is his to go.
    Spot += Side * FVector::DotProduct(From - Spot, Side);
    // Level ground there, and nothing in the way.
    for (const FVector& Under : {Spot, Spot + Normal * 8.f + Side * 7.f, Spot + Normal * 8.f - Side * 7.f, Spot - Normal * 10.f})
    {
        FHitResult Floor;
        const FVector Top(Under.X, Under.Y, Feet.Z + 10.f);
        if (!GetWorld()->LineTraceSingleByChannel(Floor, Top, Top - FVector(0, 0, 14), ECC_Pawn, Solid) || Floor.ImpactNormal.Z < .97f || FMath::Abs(Floor.ImpactPoint.Z - Feet.Z) > 3.f) return false;
    }
    FHitResult Way;
    return !GetWorld()->SweepSingleByChannel(Way, From + FVector(0, 0, 3), Spot + FVector(0, 0, 3), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius - .5f, Half - 1.f), Solid);
}

void AChuckCharacter::EndIdleAct()
{
    if (IdleAct == EIdleAct::None) return;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_IDLE_END act=%s lean=%d gait=%s after=%.1f"), GetIdleActName(), bIdleLean ? 1 : 0, GetGaitName(), IdleClock);
    if (bIdleLean && (IdleAct == EIdleAct::In || IdleAct == EIdleAct::Loop)) LeanLeave = .3f;   // his foot comes off the wall with the fade, never held there
    IdleAct = EIdleAct::None;
    if (IsSmokeClip(Base)) SetClip(EClip::Idle, 0, .4f);   // (a move has set its own clip already)
}

void AChuckCharacter::UpdateIdleAct(float DeltaSeconds, bool bInput)
{
    LeanLeave = FMath::Max(0.f, LeanLeave - DeltaSeconds);
    auto* Movement = GetCharacterMovement();
    const auto* PC = Cast<APlayerController>(Controller);
    const FVector Here = GetActorLocation();
    const FVector Carried = GetChuckAnim()->Params.Carried;
    const bool bTurning = IdleAct == EIdleAct::Turn && Gait == EGait::Turn;
    const bool bSmoking = IdleAct == EIdleAct::In || IdleAct == EIdleAct::Loop;
    const bool bStick = FVector2D(InputRight, InputForward).SizeSquared() > .01f || FMath::Abs(StrafeKeys) > .1f;
    bool bQuiet = (bTurning || (Gait == EGait::Idle && Movement->IsMovingOnGround())) && !bInput && !bStick && !StrafeHeld() && !IsTalking() && !bAstralHidden && !bIsCrouched && !bOnIce
        && !bPendingVanish && !bSlashHeld && LayerTime < 0 && Sanity == IdleSanity && FVector::Dist2D(Here, IdleAt + Carried - IdleCarried) < 1.5f && !FeyWading(Here)
        && (!bSmoking || IsSmokeClip(Base));   // (something else has posed him)
    // Only while the player has him: not in a scene, nor under another camera.
    if (!IdleTest()) bQuiet = bQuiet && PC && InputEnabled() && !bLookLocked && !PC->IsMoveInputIgnored() && PC->GetViewTarget() == this;
    IdleSanity = Sanity; IdleAt = Here; IdleCarried = Carried;
    if (!bQuiet) { EndIdleAct(); IdleClock = 0; return; }
    IdleClock += DeltaSeconds; IdleActClock += DeltaSeconds;
    const auto LightUp = [&](bool bLean)
    {
        bIdleLean = bLean; IdleAct = EIdleAct::In; IdleActClock = 0;
        SetClip(bLean ? EClip::LeanIn : EClip::SmokeIn, 0, .4f);
        ++IdleSmokes;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_IDLE_SMOKE n=%d lean=%d at=%s yaw=%.0f"), IdleSmokes, bLean ? 1 : 0, *Here.ToString(), GetActorRotation().Yaw);
    };
    if (IdleAct == EIdleAct::None)
    {
        if (IdleClock < IdleAfter()) return;
        FVector Normal;
        if (DriftUnder.IsValid() || !FindLeanWall(Here, LeanSpot, Normal)) { LightUp(false); return; }
        LeanYaw = static_cast<float>(Normal.Rotation().Yaw);
        bIdleLean = true; IdleActClock = 0;
        const float Delta = FMath::FindDeltaAngleDegrees(static_cast<float>(GetActorRotation().Yaw), LeanYaw);
        IdleAct = FMath::Abs(Delta) > 25.f ? EIdleAct::Turn : EIdleAct::Back;
        if (IdleAct == EIdleAct::Turn)
        {
            // Round on the spot, as when the stick asks it of him.
            Gait = EGait::Turn; TurnStartYaw = GetActorRotation().Yaw; TurnDelta = Delta;
            SetClip(Delta > 0 ? EClip::TurnRight90 : EClip::TurnLeft90, 0, .2f);
            Movement->StopMovementImmediately();
            Movement->DisableMovement();
        }
        return;
    }
    if (IdleAct == EIdleAct::Turn && Gait == EGait::Idle) { IdleAct = EIdleAct::Back; IdleActClock = 0; return; }
    if (IdleAct == EIdleAct::Back)
    {
        // Back to it: he drifts, and his paws take the small steps that asks of them (the settle steps of standing).
        const FVector To(LeanSpot.X - Here.X, LeanSpot.Y - Here.Y, 0);
        const float Left = static_cast<float>(To.Size()), Yaw = static_cast<float>(GetActorRotation().Yaw);
        const float Turned = FMath::FixedTurn(Yaw, LeanYaw, IdleTurnSpeed * DeltaSeconds);
        const float Speed = IdleBackSpeed * FMath::Min(1.f, IdleActClock / .25f) * FMath::Clamp(Left / 3.f, .25f, 1.f);
        FHitResult Hit;
        SetActorLocationAndRotation(Here + To.GetSafeNormal() * FMath::Min(Left, Speed * DeltaSeconds), FRotator(0, Turned, 0), true, &Hit);
        IdleAt = GetActorLocation();
        const bool bThere = Left < .3f && FMath::Abs(FMath::FindDeltaAngleDegrees(Turned, LeanYaw)) < .5f;
        if (bThere) LightUp(true);
        else if (Hit.bBlockingHit || IdleActClock > 4.f) LightUp(false);
        return;
    }
    if (IdleAct == EIdleAct::In && BaseTime >= Clips[static_cast<int32>(Base)]->GetPlayLength() - .02f)
    {
        IdleAct = EIdleAct::Loop;
        SetClip(bIdleLean ? EClip::LeanLoop : EClip::SmokeLoop, 0, .25f);
    }
}

void AChuckCharacter::BeginTitlePose(const FVector& At, float Yaw, bool bLean)
{
    EndTitlePose(); ResetAtLocation(At); SetActorRotation(FRotator(0, Yaw, 0));
    // His paws on what is drawn there (walking, his mesh's drop sees to it).
    FHitResult Floor; const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if (GetWorld()->LineTraceSingleByChannel(Floor, At, At - FVector(0, 0, Half + 12.f), ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(ChuckTitleFloor), true, this)))
        GetMesh()->SetRelativeLocation(FVector(0, 0, Floor.ImpactPoint.Z - At.Z));
    GetCharacterMovement()->DisableMovement();
    bTitlePose = true; bIdleLean = bLean; IdleAct = EIdleAct::Loop; IdleActClock = IdleClock = 0.f; LeanLeave = 0.f; LeanSpot = At; LeanYaw = Yaw; SmokeWas = -1.f;
    SetClip(bLean ? EClip::LeanLoop : EClip::SmokeLoop, 0.f, 0.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TITLE_POSE lean=%d at=%s yaw=%.0f"), bLean, *At.ToCompactString(), Yaw);
}

void AChuckCharacter::EndTitlePose()
{
    if (!bTitlePose) return;
    bTitlePose = bIdleLean = false; IdleAct = EIdleAct::None; IdleClock = 0.f; SmokeWas = -1.f; SmokePuffs.Reset();
    if (IsSmokeClip(Base)) SetClip(EClip::Idle, 0.f, 0.f);
    if (GetCharacterMovement()->MovementMode == MOVE_None) GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

void AChuckCharacter::UpdateTitlePose(float DeltaSeconds)
{
    BaseTime += DeltaSeconds;
    UpdateCutscenePose(DeltaSeconds);
    UpdateExhale(DeltaSeconds);
}

void AChuckCharacter::ApplyIdlePose(FChuckAnimParams& P) const
{
    // Leaning, the paws are the clip's: one out before him, one up on the wall.
    if (!IsLeaning() && LeanLeave <= 0.f) return;
    P.bStance[0] = P.bStance[1] = false;
    P.GroundOffset[0] = 0.f;
}

float AChuckCharacter::UpdateSmoking()
{
    // His breaths and draws are the clip's while he smokes; NextExhaleAt keeps the everyday ones off. Returns how hard he is drawing on it.
    if (!IsIdleSmoking()) { SmokeWas = -1.f; return 0.f; }
    NextExhaleAt = GetWorld()->GetTimeSeconds() + 4.f;
    const int32 K = Base == EClip::SmokeIn ? 0 : Base == EClip::SmokeLoop ? 1 : Base == EClip::LeanIn ? 2 : 3;
    const float Len = Clips[static_cast<int32>(Base)]->GetPlayLength(), T = FMath::Fmod(BaseTime, Len);
    float Draw = 0.f;
    for (int32 I = 0; I < 2; ++I)
    {
        const float* B = ChuckClipData::SmokeBreaths[K][I];
        if (B[0] > 0.f && SmokeWas >= 0.f && SmokeWas < B[0] && T >= B[0]) Exhale(B[1] - B[0]);
        const float* D = ChuckClipData::SmokeDrags[K][I];
        if (D[0] > 0.f) Draw = FMath::Max(Draw, FMath::SmoothStep(D[0] - .1f, D[0] + .35f, T) * (1.f - FMath::SmoothStep(D[1] - .1f, D[1] + .5f, T)));
    }
    SmokeWas = T;
    return Draw;
}
