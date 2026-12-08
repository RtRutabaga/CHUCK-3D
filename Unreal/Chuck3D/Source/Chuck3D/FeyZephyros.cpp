#include "FeyZephyros.h"
#include "ChuckCharacter.h"
#include "FeyTowerInside.h"
#include "FeywildSetting.h"
#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GroomComponent.h"
#include "NPCGroom.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    TWeakObjectPtr<AFeyZephyros> GSpeaker;
    const TCHAR* const BoneNames[] = { TEXT("pelvis"), TEXT("spine_01"), TEXT("spine_02"), TEXT("spine_03"), TEXT("neck_01"), TEXT("head"),
        TEXT("upperarm_l"), TEXT("upperarm_r"), TEXT("lowerarm_l"), TEXT("lowerarm_r"), TEXT("hand_l"), TEXT("hand_r"),
        TEXT("thigh_l"), TEXT("thigh_r"), TEXT("calf_l"), TEXT("calf_r"), TEXT("foot_l"), TEXT("foot_r"),
        TEXT("index_01_l"), TEXT("index_01_r"), TEXT("middle_01_l"), TEXT("middle_01_r"), TEXT("pinky_01_l"), TEXT("pinky_01_r") };
    // The 2D game's first panels (CHUCK-game chuck/chuck/data/dialogue/zephyros.json; docs/development/PHASE-10.md section 8: "Use
    // this dialogue exactly in wording and order"). Seconds from his noticing Chuck, and how long each shows.
    struct FLine { float At, For; const TCHAR* Text; };
    const FLine Lines[] = { {1.2f, 2.8f, TEXT("Hello little friend!")}, {4.4f, 2.0f, TEXT("...")}, {6.8f, 3.0f, TEXT("Yes... YES!")} };
    constexpr int32 NumLines = UE_ARRAY_COUNT(Lines);
}

AFeyZephyros::AFeyZephyros()
{
    PrimaryActorTick.bCanEverTick = true;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);
    Body = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Root);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetCastShadow(true);
    Block = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Block"));
    Block->SetupAttachment(Root);
    Block->InitCapsuleSize(115.f, 360.f);
    Block->SetRelativeLocation(FVector(0.f, 0.f, 360.f));
    Block->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Block->SetCollisionObjectType(ECC_WorldDynamic);
    Block->SetCollisionResponseToAllChannels(ECR_Block);
    Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    for (int32& B : Bone) B = INDEX_NONE;
    Out[0] = FVector::LeftVector; Out[1] = FVector::RightVector; Palm[0] = Palm[1] = FVector::ZeroVector;
}

const TCHAR* AFeyZephyros::GetStateName() const
{
    switch (State) { case EState::Work: return TEXT("work"); case EState::Notice: return TEXT("notice"); default: return TEXT("return"); }
}

void AFeyZephyros::Init(const FVector& InFeet, float InYaw, const FVector& DeskTop)
{
    Feet = InFeet; HomeYaw = Yaw = InYaw;
    SetActorLocationAndRotation(Feet, FRotator(0.f, Yaw, 0.f));
    // Where his hands rest: the desk's near edge before him (the desk's top's middle is 105 cm in from it, FeyTowerInside).
    const FVector ToDesk = FVector(DeskTop.X - Feet.X, DeskTop.Y - Feet.Y, 0.f);
    const FVector Dir = FRotator(0.f, Yaw, 0.f).Vector();
    DeskEdge = Feet + Dir * (FVector::DotProduct(ToDesk, Dir) - 70.f);
    DeskEdge.Z = DeskTop.Z + 4.f;
    USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/FeyTrio/FeyZephyros/SK_FeyZephyros.SK_FeyZephyros"));
    if (!Mesh) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_FEY_ZEPHYROS_MISSING mesh")); return; }
    Body->SetSkinnedAssetAndUpdate(Mesh);
    if (!Pose.Init(Mesh)) return;
    bool bAll = true;
    for (int32 I = 0; I < BIndexL; ++I) { Bone[I] = Pose.Find(BoneNames[I]); bAll &= Bone[I] != INDEX_NONE; }
    for (int32 I = BIndexL; I < BCount; ++I) Bone[I] = Pose.Find(BoneNames[I]);
    if (!bAll) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_FEY_ZEPHYROS_RIG_MISSING bones")); Pose.bReady = false; return; }
    // The chains' own next bones (the spine's top branches to the neck and the clavicles; the hand to five fingers).
    Pose.PreferChild(Bone[BSpine3], Bone[BNeck]); Pose.PreferChild(Bone[BNeck], Bone[BHead]);
    Pose.PreferChild(Bone[BUpL], Bone[BLoL]); Pose.PreferChild(Bone[BUpR], Bone[BLoR]); Pose.PreferChild(Bone[BLoL], Bone[BHandL]); Pose.PreferChild(Bone[BLoR], Bone[BHandR]);
    Pose.PreferChild(Bone[BThighL], Bone[BCalfL]); Pose.PreferChild(Bone[BThighR], Bone[BCalfR]); Pose.PreferChild(Bone[BCalfL], Bone[BFootL]); Pose.PreferChild(Bone[BCalfR], Bone[BFootR]);
    if (Bone[BMiddleL] >= 0) Pose.PreferChild(Bone[BHandL], Bone[BMiddleL]);
    if (Bone[BMiddleR] >= 0) Pose.PreferChild(Bone[BHandR], Bone[BMiddleR]);
    // His front: from the heels to the balls of the feet (as ATempleHero finds it); the mesh turned to face the actor's +X.
    const int32 BallL = Pose.Find(TEXT("ball_l")), BallR = Pose.Find(TEXT("ball_r"));
    if (BallL >= 0 && BallR >= 0)
    {
        FVector F = Pose.RestHead[BallL] + Pose.RestHead[BallR] - Pose.RestHead[Bone[BFootL]] - Pose.RestHead[Bone[BFootR]];
        F.Z = 0; if (F.Normalize()) Fw = F;
    }
    const FVector Mid = (Pose.RestHead[Bone[BUpL]] + Pose.RestHead[Bone[BUpR]]) * .5f;
    for (int32 S = 0; S < 2; ++S)
    {
        FVector O = Pose.RestHead[Bone[S ? BUpR : BUpL]] - Mid; O -= Fw * FVector::DotProduct(O, Fw); O.Z = 0;
        Out[S] = O.GetSafeNormal();
        // The palm's normal: across the knuckles and along the hand, turned to face down and in at rest (the A pose).
        const int32 H = Bone[S ? BHandR : BHandL], Ix = Bone[S ? BIndexR : BIndexL], Md = Bone[S ? BMiddleR : BMiddleL], Pk = Bone[S ? BPinkyR : BPinkyL];
        if (Ix >= 0 && Md >= 0 && Pk >= 0)
        {
            FVector N = FVector::CrossProduct(Pose.RestHead[Ix] - Pose.RestHead[Pk], Pose.RestHead[Md] - Pose.RestHead[H]).GetSafeNormal();
            if (FVector::DotProduct(N, FVector(0, 0, -1) - Out[S] * .5f) < 0.f) N = -N;
            Palm[S] = N;
        }
    }
    // 24 ft: his height measured on the mesh at rest.
    const FBoxSphereBounds Bn = Mesh->GetImportedBounds();
    const float RestH = static_cast<float>(Bn.Origin.Z + Bn.BoxExtent.Z);
    Scale = RestH > 10.f ? TargetHeight / RestH : 4.1f;
    Body->SetRelativeScale3D(FVector(Scale));
    Body->SetRelativeRotation(FRotator(0.f, -static_cast<float>(Fw.Rotation().Yaw), 0.f));
    Height = RestH * Scale;
    LookAt = LookGoal = Body->GetComponentTransform().InverseTransformPosition(DeskEdge + Dir * 60.f);
    // (2026-12-07, the user's close reference) His thin, cloud-like beard is strand hair (GR_FeyZephyros_*), rigid on the head and jaw.
    ChuckGroom::Attach(this, Body, Grooms);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ZEPHYROS feet=%s yaw=%.0f scale=%.2f height=%.0f palms=%d,%d grooms=%d"), *Feet.ToCompactString(), Yaw, Scale, Height,
        Palm[0].IsZero() ? 0 : 1, Palm[1].IsZero() ? 0 : 1, Grooms.Num());
}

void AFeyZephyros::EndPlay(const EEndPlayReason::Type Reason)
{
    if (GSpeaker.Get() == this) GSpeaker.Reset();
    if (Grooms.Num()) ChuckGroom::Release();
    Super::EndPlay(Reason);
}

bool AFeyZephyros::GetSubtitle(FString& Speaker, FString& Text)
{
    const AFeyZephyros* Z = GSpeaker.Get();
    if (!Z || Z->TalkClock < 0.f) return false;
    for (const FLine& L : Lines)
        if (Z->TalkClock >= L.At && Z->TalkClock < L.At + L.For) { Speaker = TEXT("Zephyros"); Text = L.Text; return true; }
    return false;
}

FVector AFeyZephyros::GetHand() const
{
    if (!Pose.bReady) return GetActorLocation();
    return Body->GetComponentTransform().TransformPosition(Pose.Tip(Bone[BHandR]));
}

FVector AFeyZephyros::GetHead() const
{
    if (!Pose.bReady) return GetActorLocation() + FVector(0, 0, Height);
    return Body->GetComponentTransform().TransformPosition(Pose.Head[Bone[BHead]]);
}

void AFeyZephyros::Tick(float Dt)
{
    Super::Tick(Dt);
    Dt = FMath::Min(Dt, .1f);
    Clock += Dt; StateClock += Dt;
    Think(Dt);
    Animate(Dt);
    if (Grooms.Num()) ChuckGroom::Want(this, GetHead());   // (strands stay white near the study's unshadowed lights)
}

void AFeyZephyros::Think(float Dt)
{
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    bool bNear = false, bThere = false;
    FVector At = FVector::ZeroVector;
    if (Chuck && !Chuck->IsAstral() && !Chuck->IsInVortex())
    {
        At = Chuck->GetActorLocation();
        bThere = FeyTowerInside::FloorOf(static_cast<float>(FeyLocal(At).Z)) == 1 && At.Z > Feet.Z - 100.f;
        bNear = bThere && FVector::Dist2D(At, Feet) < NoticeR;
    }
    const FTransform C = Body->GetComponentTransform();
    switch (State)
    {
    case EState::Work:
    {
        // Bent over the desk; now and then he straightens to think, looking up.
        Kneel = FMath::FInterpTo(Kneel, 0.f, Dt, 1.5f); Reach = FMath::FInterpTo(Reach, 0.f, Dt, 2.f);
        Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, HomeYaw), -25.f * Dt, 25.f * Dt);
        ThinkClock += Dt;
        if ((NextThink -= Dt) < 0.f) { NextThink = FMath::FRandRange(12.f, 18.f); ThinkClock = 0.f; }
        Think_ = FMath::FInterpTo(Think_, ThinkClock < 3.5f ? 1.f : 0.f, Dt, 1.2f);
        const FVector Dir = FRotator(0.f, HomeYaw, 0.f).Vector();
        const FVector Desk = DeskEdge + Dir * 40.f + FRotator(0.f, HomeYaw + 90.f, 0.f).Vector() * (60.f * FMath::Sin(Clock * .23f));
        LookGoal = C.InverseTransformPosition(FMath::Lerp(Desk, Feet + Dir * 600.f + FVector(0, 0, Height * 1.4f), Think_));
        if (bNear) { State = EState::Notice; StateClock = 0.f; AwayClock = 0.f; ++Notices; if (!bSpoken) { TalkClock = 0.f; GSpeaker = this; } }
        break;
    }
    case EState::Notice:
    {
        // Turned to him, bent down low, his right hand held open to him.
        Think_ = FMath::FInterpTo(Think_, 0.f, Dt, 3.f);
        if (bThere)
        {
            const float Want = static_cast<float>((At - Feet).Rotation().Yaw);
            Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, Want), -45.f * Dt, 45.f * Dt);
            LookGoal = C.InverseTransformPosition(At + FVector(0, 0, 30.f));
            // the hand: just before him, a little over the floor (or what he stands on)
            const FVector Toward = (Feet - At).GetSafeNormal2D();
            ReachGoal = C.InverseTransformPosition(At + Toward * 70.f + FVector(0, 0, 10.f));
        }
        const float Turned = 1.f - FMath::Clamp(FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, static_cast<float>((At - Feet).Rotation().Yaw))) / 60.f, 0.f, 1.f);
        // (2026-12-07) Sooner: at "Hello little friend!" (1.2 s) he had barely begun to bend.
        Kneel = FMath::FInterpTo(Kneel, StateClock > .3f ? 1.f : 0.f, Dt, 1.8f);
        Reach = FMath::FInterpTo(Reach, StateClock > .8f ? Turned : 0.f, Dt, 2.2f);
        if (TalkClock >= 0.f)
        {
            TalkClock += Dt;
            for (int32 I = LastLine + 1; I < NumLines; ++I) if (TalkClock >= Lines[I].At) { LastLine = I; ++LinesSpoken; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ZEPHYROS_LINE %d \"%s\""), I, Lines[I].Text); }
            // "Yes... YES!": his delight, a lift of the head and hand
            const float Yes = TalkClock - Lines[2].At - 1.1f;
            Excite = Yes > 0.f && Yes < 1.6f ? FMath::Sin(PI * Yes / 1.6f) : 0.f;
            if (TalkClock > Lines[NumLines - 1].At + Lines[NumLines - 1].For) { TalkClock = -1.f; bSpoken = true; Excite = 0.f; }
        }
        const bool bGone = !bThere || FVector::Dist2D(At, Feet) > ReleaseR;
        if (bGone && TalkClock < 0.f) { if ((AwayClock += Dt) > 2.f) { State = EState::Return; StateClock = 0.f; } }
        else AwayClock = 0.f;
        break;
    }
    case EState::Return:
    {
        Kneel = FMath::FInterpTo(Kneel, 0.f, Dt, 1.2f); Reach = FMath::FInterpTo(Reach, 0.f, Dt, 2.5f);
        if (StateClock > 1.f) Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, HomeYaw), -30.f * Dt, 30.f * Dt);
        LookGoal = C.InverseTransformPosition(DeskEdge + FRotator(0.f, HomeYaw, 0.f).Vector() * 40.f);
        if (bNear && StateClock > 1.5f) { State = EState::Notice; StateClock = 0.f; ++Notices; }
        else if (Kneel < .05f && FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, HomeYaw)) < 2.f) { State = EState::Work; StateClock = 0.f; }
        break;
    }
    }
    SetActorRotation(FRotator(0.f, Yaw, 0.f));
}

void AFeyZephyros::Animate(float Dt)
{
    if (!Pose.bReady) return;
    LookAt = FMath::VInterpTo(LookAt, LookGoal, Dt, 2.2f);
    const FVector Up = FVector::UpVector;
    const FTransform C = Body->GetComponentTransform();
    const float Breath = FMath::Sin(Clock * 1.1f);
    // At work: bent at the hips over the desk (less while thinking); noticing: bent down low.
    const float AtDesk = (1.f - Kneel) * (State == EState::Work || State == EState::Return ? 1.f : FMath::Max(0.f, 1.f - Reach * 1.5f));
    const float Lean = FMath::Lerp(FMath::Lerp(36.f, 14.f, Think_), 64.f, Kneel) + 1.2f * Breath - 6.f * Excite;
    const float LegLen = Pose.Len[Bone[BThighL]] + Pose.Len[Bone[BCalfL]];
    const float Drop = Kneel * .38f * LegLen;   // (2026-12-07: lower; he crouches to the little one)
    auto Bend = [&](float Deg) { const float A = FMath::DegreesToRadians(Deg); return FQuat::FindBetweenNormals(Up, (Up * FMath::Cos(A) + Fw * FMath::Sin(A)).GetSafeNormal()); };
    auto LookTurn = [&](int32 B, float Weight, float MaxDeg)
    {
        const FVector Cur = Pose.Turned[B].RotateVector(Fw).GetSafeNormal();
        const FVector Want = (LookAt - Pose.Head[B]).GetSafeNormal();
        if (Want.IsNearlyZero()) return;
        FQuat Q = FQuat::FindBetweenNormals(Cur, Want);
        const FVector Ax = Q.GetRotationAxis();
        const float Ang = FMath::Min(static_cast<float>(Q.GetAngle()), FMath::DegreesToRadians(MaxDeg)) * Weight;
        Pose.Turn(B, FQuat(Ax, Ang));
    };
    // The hands' goals (component space): on the desk's edge at work, writing with the right; the right held out to Chuck.
    const FVector Edge = C.InverseTransformPosition(DeskEdge);
    const FVector Write = FVector(3.f * FMath::Sin(Clock * 2.3f), 3.f * FMath::Cos(Clock * 1.7f), 0.f) * (1.f - Think_);
    FVector HandGoal[2] = {Edge, Edge};
    auto GoalFor = [&](int32 S, const FVector& Shoulder)
    {
        const FVector OnDesk = Edge + Out[S] * 22.f + (S ? Write : FVector::ZeroVector);
        // off the desk (thinking, or bent down to Chuck): hanging easy from the shoulder, a little forward
        const FVector Hang = Shoulder + Out[S] * 8.f + Fw * 14.f - Up * (Pose.Len[Bone[BUpL]] + Pose.Len[Bone[BLoL]]) * .85f;
        FVector G = FMath::Lerp(Hang, OnDesk, AtDesk);
        if (S) G = FMath::Lerp(G, ReachGoal + Up * (12.f * Excite), Reach);
        return G;
    };
    const int32 N = Pose.Names.Num();
    for (int32 B = 0; B < N; ++B)
    {
        Pose.Begin(B);
        if (B == Bone[BPelvis])
        {
            Pose.Head[B] += -Up * Drop - Fw * (Drop * .4f) + Up * (.4f * Breath);
            Pose.Turn(B, Bend(Lean * .45f));
        }
        else if (B == Bone[BSpine1] || B == Bone[BSpine2] || B == Bone[BSpine3]) Pose.Turn(B, Bend(Lean * .55f / 3.f + (B == Bone[BSpine3] ? .6f * Breath : 0.f)));
        else if (B == Bone[BNeck]) LookTurn(B, .4f, 50.f);
        else if (B == Bone[BHead]) { LookTurn(B, 1.f, 60.f); Pose.Turn(B, Bend(-8.f * Excite)); }
        else if (B == Bone[BThighL] || B == Bone[BThighR])
        {
            const int32 S = B == Bone[BThighR] ? 1 : 0;
            const int32 Cf = Bone[S ? BCalfR : BCalfL], Ft = Bone[S ? BFootR : BFootL];
            const FVector K = FChuckBonePose::Knee(Pose.Head[B], Pose.RestHead[Ft], Pose.Len[B], Pose.Len[Cf], Fw + Out[S] * .3f);
            Pose.Aim(B, K - Pose.Head[B]);
        }
        else if (B == Bone[BCalfL] || B == Bone[BCalfR]) Pose.Aim(B, Pose.RestHead[Bone[B == Bone[BCalfR] ? BFootR : BFootL]] - Pose.Head[B]);
        else if (B == Bone[BFootL] || B == Bone[BFootR]) Pose.Turned[B] = FQuat::Identity;   // flat on the floor, as at rest
        else if (B == Bone[BUpL] || B == Bone[BUpR])
        {
            const int32 S = B == Bone[BUpR] ? 1 : 0;
            const int32 Lo = Bone[S ? BLoR : BLoL];
            HandGoal[S] = GoalFor(S, Pose.Head[B]);
            const FVector K = FChuckBonePose::Knee(Pose.Head[B], HandGoal[S], Pose.Len[B], Pose.Len[Lo], Out[S] * .7f - Fw * .5f - Up * .2f);
            Pose.Aim(B, K - Pose.Head[B]);
        }
        else if (B == Bone[BLoL] || B == Bone[BLoR]) Pose.Aim(B, HandGoal[B == Bone[BLoR] ? 1 : 0] - Pose.Head[B]);
        else if (B == Bone[BHandL] || B == Bone[BHandR])
        {
            const int32 S = B == Bone[BHandR] ? 1 : 0;
            // The hand along the forearm, laid flatter; the palm down on the desk, up held out to Chuck.
            FVector Along = Pose.Turned[Bone[S ? BLoR : BLoL]].RotateVector(Pose.RestDir[Bone[S ? BLoR : BLoL]]).GetSafeNormal();
            const float Open = S ? Reach : 0.f;
            FVector Flat = Along; Flat.Z = FMath::Lerp(Along.Z, -.15, FMath::Max(AtDesk, Open));
            Pose.Aim(B, Flat);
            if (!Palm[S].IsZero()) Pose.Roll(B, Palm[S], FMath::Lerp(-Up, Up, Open) + Out[S] * .1f, FMath::Max(AtDesk, Open));
        }
    }
    Pose.Apply(Body);
}
