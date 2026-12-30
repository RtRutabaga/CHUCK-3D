#include "TempleSkeleton.h"
#include "ChuckCharacter.h"
#include "DesertSand.h"
#include "TempleBeholder.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"

// The orcs' blow (Claude, 2026-12-30). The user: "make it so ... the orcs don't pick up and throw chuck but instead deliver a
// powerful cool looking weapon strike". The axe or the great thighbone let drop back past the right hip, swung up over the head in
// both fists, held there a moment, and brought down on him with a step into it, the knees giving and the whole back behind it: the
// sand bursts where it lands and it stands in the ground before the orc heaves it out. Under it he is struck down and sent
// tumbling; a step or a roll aside once it is over the orc's head and it hits only sand. Driven as the Pit Fiend's mace
// (PitFiendMotion.cpp): the weapon's own path is what is laid down here, and the arms, back and legs follow it (FArmsPose).
namespace
{
    constexpr float Back = .36f, Up = .80f, Go = .98f, Hit = 1.13f, Stay = 1.62f, Done = 2.3f;   // (s: let back, over the head, let go, in the ground, left there, up again)
    constexpr float Haft = 57.f;   // cm from the fist to the weapon's head (Tools/build_desert_orcs.py: axe, club)
    float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    FVector Swing(const FVector& A, const FVector& B, float U)   // from one direction to another, round the shorter way
    {
        return FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(A.GetSafeNormal(), B.GetSafeNormal()), U).RotateVector(A.GetSafeNormal());
    }
}

void ATempleSkeleton::EaseCleave(float DeltaSeconds)
{
    FArmsPose& A = Animator.Arms;
    if (State == EState::Attack && Attack == EAttack::Cleave) return;
    // (struck dead in the middle of it, or done: whatever is left of the pose goes)
    for (float& W : A.Weight) W = FMath::FInterpTo(W, 0.f, DeltaSeconds, 9.f);
    A.Lean = FMath::FInterpTo(A.Lean, 0.f, DeltaSeconds, 8.f); A.Twist = FMath::FInterpTo(A.Twist, 0.f, DeltaSeconds, 8.f); A.Crouch = FMath::FInterpTo(A.Crouch, 0.f, DeltaSeconds, 8.f);
    A.Shift = FMath::VInterpTo(A.Shift, FVector::ZeroVector, DeltaSeconds, 8.f); for (FVector& F : A.Foot) F = FMath::VInterpTo(F, FVector::ZeroVector, DeltaSeconds, 8.f);
    CleaveTrail(false);
}

void ATempleSkeleton::TickCleave(AChuckCharacter* Chuck, float DeltaSeconds)
{
    if (SwordBone == INDEX_NONE) { SetState(EState::Recover); return; }
    const float T = StateTime, Dt = FMath::Min(DeltaSeconds, .05f), Sc = KindScale();
    FArmsPose& A = Animator.Arms;
    const FTransform Act(GetActorRotation(), GetActorLocation() - FVector(0, 0, HalfHeightNow()), FVector(Sc)), Comp = GetMesh()->GetComponentTransform();   // (X ahead, Y to its right, Z up from its feet)
    if (T <= Dt * 1.5f || !bCleaveOn) { bCleaveOn = true; bCleaveHit = false; CleaveG = Act.InverseTransformPosition(GetSwordGrip()); CleaveD = Act.InverseTransformVectorNoScale(GetSwordTip() - GetSwordGrip()).GetSafeNormal(); CleaveAim = FVector(92.f, 2.f, 3.f); }
    // Until it is let go it turns onto him and chooses where the head comes down; from then it is committed.
    if (T < Go - .06f && Chuck)
    {
        const FVector To = Chuck->GetActorLocation() - GetActorLocation(); Face(To.GetSafeNormal2D(), T < Up ? 230.f : 110.f, Dt);
        const FVector L = Act.InverseTransformPosition(Chuck->GetActorLocation()); const float X = FMath::Clamp(float(L.X), 62.f, 112.f), Y = FMath::Clamp(float(L.Y), -16.f, 20.f);
        FHitResult G; FCollisionQueryParams Q(SCENE_QUERY_STAT(OrcCleaveGround), false, this); Q.AddIgnoredActor(Chuck); for (const TWeakObjectPtr<ATempleSkeleton>& S : All()) if (S.IsValid()) Q.AddIgnoredActor(S.Get());
        const FVector W = Act.TransformPosition(FVector(X, Y, 0.f)); float Z = 0.f;
        if (GetWorld()->LineTraceSingleByChannel(G, W + FVector(0, 0, 90.f), W - FVector(0, 0, 90.f), ECC_Pawn, Q)) Z = float(Act.InverseTransformPosition(G.ImpactPoint).Z);
        CleaveAim = FVector(X, Y, FMath::Clamp(Z, -22.f, 30.f) + 3.f);
    }
    const float Far = (float(CleaveAim.X) - 62.f) / 50.f;   // (0 at its feet, 1 at the end of its reach: it steps and bends further)
    const FVector DownD = FVector(FMath::Lerp(.42f, .66f, Far), 0.f, -FMath::Lerp(.91f, .75f, Far)).GetSafeNormal(), DownG = CleaveAim - DownD * Haft;
    const FVector BackG(-4.f, 42.f, 88.f), BackD(-.74f, .42f, -.52f), UpG(-2.f, 13.f, 188.f), UpD(-.80f, .10f, .59f), TopG(-9.f, 10.f, 189.f), TopD(-.90f, .06f, .43f);
    FVector G, D; float Lean, Twist, Crouch, Left, Step = 0.f, Lift = 0.f, Fwd, W = 1.f, Jaw = 6.f;
    if (T < Back)
    {
        const float U = Ease(T / Back); G = FMath::Lerp(CleaveG, BackG, U); D = Swing(CleaveD, BackD, U); W = Ease(T / .22f); Lean = 10.f * U; Twist = 34.f * U; Crouch = 9.f * U; Fwd = -4.f * U; Left = 0.f;
    }
    else if (T < Up)
    {
        const float U = Ease((T - Back) / (Up - Back)); G = FMath::Lerp(BackG, UpG, U) + FVector(-6.f, 13.f, 0.f) * FMath::Sin(PI * U);
        const FVector Side(-.35f, .93f, .1f); D = U < .5f ? Swing(BackD, Side, U * 2.f) : Swing(Side, UpD, U * 2.f - 1.f);   // (round by the outside, never through his own back)
        Lean = FMath::Lerp(10.f, -15.f, U); Twist = FMath::Lerp(34.f, 10.f, U); Crouch = FMath::Lerp(9.f, 1.f, U); Fwd = FMath::Lerp(-4.f, -7.f, U); Left = Ease((T - Back - .14f) / .26f); Jaw = 14.f;
    }
    else if (T < Go)
    {
        const float U = Ease((T - Up) / (Go - Up)); G = FMath::Lerp(UpG, TopG, U); D = Swing(UpD, TopD, U); Lean = FMath::Lerp(-15.f, -21.f, U); Twist = FMath::Lerp(10.f, 7.f, U); Crouch = FMath::Lerp(1.f, 5.f, U); Fwd = FMath::Lerp(-7.f, -9.f, U); Left = 1.f; Jaw = 32.f;
        Step = .35f * U; Lift = U;
    }
    else if (T < Hit)
    {
        // Down, quicker and quicker, out over the front in an arc, the left foot driven into the ground as it lands.
        const float U = FMath::Pow((T - Go) / (Hit - Go), 1.8f), Out = FMath::Sin(PI * U);
        G = FMath::Lerp(TopG, DownG, U) + FVector(30.f, 0.f, 16.f) * Out; D = Swing(TopD, FVector(.72f, .0f, .69f), FMath::Min(1.f, U * 1.8f)); if (U > .55f) D = Swing(FVector(.72f, 0.f, .69f), DownD, (U - .55f) / .45f);
        Lean = FMath::Lerp(-21.f, FMath::Lerp(52.f, 62.f, Far), U); Twist = FMath::Lerp(7.f, -9.f, U); Crouch = FMath::Lerp(5.f, FMath::Lerp(25.f, 30.f, Far), U); Fwd = FMath::Lerp(-9.f, FMath::Lerp(4.f, 20.f, Far), U); Left = 1.f; Jaw = 34.f;
        Step = FMath::Lerp(.35f, 1.f, U); Lift = 1.f - U;
    }
    else
    {
        const float U = Ease((T - Stay) / (Done - Stay)), Jar = T < Stay ? FMath::Exp(-(T - Hit) * 9.f) * FMath::Sin((T - Hit) * 70.f) : 0.f;
        G = FMath::Lerp(DownG, FVector(26.f, 34.f, 88.f), U) + FVector(0, 0, 1.6f * Jar); D = Swing(DownD, FVector(.45f, .3f, .84f), U);
        const float K = 1.f - U; Lean = (FMath::Lerp(52.f, 62.f, Far) + 2.f * Jar) * K; Twist = -9.f * K; Crouch = FMath::Lerp(25.f, 30.f, Far) * K; Fwd = FMath::Lerp(4.f, 20.f, Far) * K; Left = 1.f - Ease((T - Stay - .1f) / .3f); W = 1.f - Ease((T - Stay - .28f) / .4f);
        Step = K; Lift = FMath::Sin(PI * U) * .6f; Jaw = 12.f * K;
    }
    auto Dir = [&](const FVector& V) { return Comp.InverseTransformVectorNoScale(Act.TransformVectorNoScale(V)); };
    // The fists' places: the weapon's grip lies off the wrist by whatever the hand's turn now makes it.
    const FVector Off = GetSwordGrip() - GetMesh()->GetBoneLocation(TEXT("hand_r"));
    const FVector GripW = Act.TransformPosition(G), AxisW = Act.TransformVectorNoScale(D).GetSafeNormal();
    A.Weight[1] = W; A.Goal[1] = Comp.InverseTransformPosition(GripW - Off.GetClampedToMaxSize(11.f)); A.Pole[1] = Dir(FVector(.1f, .8f, -.35f)) * 45.f; A.HaftLocal = (TipLocal - GripLocal).GetSafeNormal(); A.HaftDir = Dir(D); A.Follow = 0.f;
    A.Weight[0] = Left * W; A.Goal[0] = Comp.InverseTransformPosition(GripW - AxisW * 13.f - Act.TransformVectorNoScale(FVector(3.f, 6.f, 0.f))); A.Pole[0] = Dir(FVector(.1f, -.8f, -.35f)) * 45.f;
    A.Lean = Lean; A.Twist = Twist; A.Crouch = Crouch; A.Shift = Dir(FVector(Fwd, 0.f, 0.f));
    A.Foot[0] = Dir(FVector(FMath::Lerp(12.f, 27.f, Far) * Step, -4.f * Step, 9.f * Lift)); A.Foot[1] = Dir(FVector(-9.f * Step, 5.f * Step, 0.f));
    Animator.SetJaw(Jaw);
    if (!bSwung && T >= Go - .02f)
    {
        bSwung = true; const TCHAR* Whoosh = TEXT("/Game/Art/Audio/SFX/SFX_TempleRunAxeSwoosh_01.SFX_TempleRunAxeSwoosh_01");
        if (USoundBase* S = LoadObject<USoundBase>(nullptr, Whoosh)) UGameplayStatics::PlaySoundAtLocation(this, S, GetActorLocation(), 1.f, Random.FRandRange(.95f, 1.1f), 0.f, Attenuation);
        Sound(RoarSounds.Num() ? RoarSounds : RattleSounds, .9f);   // (a grunt with it)
    }
    CleaveTrail(T > Go - .05f && T < Hit + .02f);
    if (!bCleaveHit && T >= Hit + .03f)   // (what is drawn is a frame or two behind)
    {
        // (judged on where the weapon is laid down, not on the bones, which lag this fast a swing by a frame)
        bCleaveHit = bStruck = true; const FVector Head = Act.TransformPosition(CleaveAim), Grip = Act.TransformPosition(DownG); bool bLanded = false; float Gap = 1e9f;
        if (Chuck)
        {
            const float Half = Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), R = Chuck->GetCapsuleComponent()->GetScaledCapsuleRadius(); const FVector C = Chuck->GetActorLocation(); FVector P0, P1;
            FMath::SegmentDistToSegmentSafe(FMath::Lerp(Grip, Head, .35), Head, C - FVector(0, 0, Half - R), C + FVector(0, 0, Half - R), P0, P1); Gap = float(FVector::Dist(P0, P1)) - R; LastStrikeGap = Gap;
            if (Gap < 15.f && CanReach(Chuck)) bLanded = Chuck->Hewn(GetActorLocation(), CleaveDamage, 470.f, 330.f);
        }
        if (bLanded) { ++Landed[int32(EAttack::Cleave)]; HitStopUntil = GetWorld()->GetTimeSeconds() + .07f; Sound(HitSounds, 1.f); }
        if (USoundBase* S = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FallThud_00.SFX_FallThud_00"))) UGameplayStatics::PlaySoundAtLocation(this, S, Head, 1.f, Random.FRandRange(.85f, 1.f), 0.f, Attenuation);
        const FVector Ahead = GetActorForwardVector(); BeholderShake(GetWorld(), Head, .45f, 900.f, 0);
        if (ADesertSandFx* Fx = ADesertSandFx::Get(GetWorld(), false)) { Fx->Burst(Head, 46, 330.f, 12, 62.f, Ahead * 90.f); Fx->Groove(Head - Ahead * 14.f, Head + Ahead * 12.f, 16.f, 1.f); }
        UE_LOG(LogTemp, Display, TEXT("CHUCK_ORC_CLEAVE landed=%d gap=%.0f axe=%d head_off=%.0f grip_off=%.0f sanity=%d"), bLanded, Gap, Post.bAxe, FVector::Dist(GetSwordTip(), Head), FVector::Dist(GetSwordGrip(), Grip), Chuck ? Chuck->GetSanity() : -1);
    }
    if (T >= Done)
    {
        bCleaveOn = false; ++Strikes; AttackReadyAt = GetWorld()->GetTimeSeconds() + Random.FRandRange(PauseMin, PauseMax) * 1.25f; Animator.Play(TEXT("Idle"), true, 1.f, false, .3f); SetState(EState::Recover);
    }
}

void ATempleSkeleton::CleaveTrail(bool bLive)
{
    // The smear its head leaves in the air: a broad blade of light through the arc, gone in a moment.
    const float Now = float(GetWorld()->GetTimeSeconds()); constexpr float Life = .2f;
    if (bLive)
    {
        if (!Smear)
        {
            Smear = NewObject<UProceduralMeshComponent>(this, TEXT("Smear")); Smear->SetupAttachment(RootComponent); Smear->SetUsingAbsoluteLocation(true); Smear->SetUsingAbsoluteRotation(true); Smear->SetUsingAbsoluteScale(true);
            Smear->SetCollisionEnabled(ECollisionEnabled::NoCollision); Smear->SetCastShadow(false); Smear->RegisterComponent(); Smear->SetWorldTransform(FTransform::Identity);
            if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Characters/Heroes/FX/M_HeroTrail.M_HeroTrail"))) SmearMat = M;
        }
        const FVector G = GetSwordGrip(), H = GetSwordTip(); SmearAt.Add({FMath::Lerp(G, H, .45), H + (H - G) * .12, Now});
    }
    if (!Smear) return;
    SmearAt.RemoveAll([Now](const FSmear& S) { return Now - S.At > Life; });
    if (SmearAt.Num() < 2) { if (Smear->GetNumSections()) Smear->ClearAllMeshSections(); return; }
    TArray<FVector> V, N; TArray<int32> I; TArray<FLinearColor> C; TArray<FVector2D> UV; TArray<FProcMeshTangent> Tan; const FVector O = GetActorLocation(); Smear->SetWorldLocation(O);
    for (int32 K = 0; K + 1 < SmearAt.Num(); ++K)   // (each frame's step rounded off with a few in between: the head goes a metre a frame)
        for (int32 J = 0; J < 5; ++J)
        {
            const double U = J / 4.; const FSmear &P = SmearAt[FMath::Max(K - 1, 0)], &A = SmearAt[K], &B = SmearAt[K + 1], &Q = SmearAt[FMath::Min(K + 2, SmearAt.Num() - 1)];
            const float Age = 1.f - (Now - FMath::Lerp(A.At, B.At, float(U))) / Life;
            V.Add(FMath::CubicInterp(A.In, (B.In - P.In) * .5, B.In, (Q.In - A.In) * .5, U) - O); V.Add(FMath::CubicInterp(A.Out, (B.Out - P.Out) * .5, B.Out, (Q.Out - A.Out) * .5, U) - O);
            C.Add(FLinearColor(1.f, .9f, .75f, 0.f)); C.Add(FLinearColor(1.f, .9f, .75f, FMath::Square(FMath::Clamp(Age, 0.f, 1.f)))); N.Add(FVector::UpVector); N.Add(FVector::UpVector); UV.Add(FVector2D(0, 0)); UV.Add(FVector2D(1, 0));
        }
    for (int32 K = 0; K + 3 < V.Num(); K += 2) { I.Append({K, K + 1, K + 3, K, K + 3, K + 2, K, K + 3, K + 1, K, K + 2, K + 3}); }
    Smear->CreateMeshSection_LinearColor(0, V, I, N, UV, C, Tan, false); if (SmearMat) Smear->SetMaterial(0, SmearMat);
}
