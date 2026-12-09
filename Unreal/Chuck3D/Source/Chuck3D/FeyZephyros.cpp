#include "FeyZephyros.h"
#include "ChuckCharacter.h"
#include "FeyTowerInside.h"
#include "FeywildSetting.h"
#include "CityThrow.h"
#include "Misc/CommandLine.h"
#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GroomComponent.h"
#include "NPCGroom.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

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
    // (2026-12-08) then, while Chuck stays on the desk, the 2D game's last two panels before the throw (PHASE-10.md section 8:
    // "... Now then!", "I shall fling you onward!"); his whole conversation between comes later, with the user's recording.
    const FLine Lines[] = { {1.2f, 2.8f, TEXT("Hello little friend!")}, {4.4f, 2.0f, TEXT("...")}, {6.8f, 3.0f, TEXT("Yes... YES!")},
        {10.8f, 1.6f, TEXT("... Now then!")}, {12.6f, 2.4f, TEXT("I shall fling you onward!")} };
    constexpr int32 FirstFling = 3;
    constexpr float FlingAt = 14.6f;   // the throw begins (ACityThrow)
    constexpr int32 NumLines = UE_ARRAY_COUNT(Lines);
    constexpr int32 MaxPuffs = 220;
    float Smooth01(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); }
    // A quad facing the eye (its +Z), turned Spin about that axis, Size cm across (as AFeySpores).
    FTransform Billboard(const FVector& P, const FVector& Eye, float Spin, float Size)
    {
        FVector Z = Eye - P; if (!Z.Normalize()) Z = FVector::UpVector;
        FVector X0 = FVector::CrossProduct(FMath::Abs(Z.Z) > .98f ? FVector::ForwardVector : FVector::UpVector, Z).GetSafeNormal();
        const FVector Y0 = FVector::CrossProduct(Z, X0);
        float S, C; FMath::SinCos(&S, &C, Spin);
        return FTransform(FMatrix(X0 * C + Y0 * S, Y0 * C - X0 * S, Z, FVector::ZeroVector).ToQuat(), P, FVector(Size / 100.f));
    }
}

AFeyZephyros::AFeyZephyros()
{
    PrimaryActorTick.bCanEverTick = true;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Quad(TEXT("/Engine/BasicShapes/Plane.Plane"));
    Mist = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Mist"));
    Mist->SetupAttachment(Root);
    Mist->SetStaticMesh(Quad.Object);
    Mist->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mist->SetCastShadow(false);
    Mist->SetMobility(EComponentMobility::Movable);
    Mist->SetUsingAbsoluteLocation(true); Mist->SetUsingAbsoluteRotation(true); Mist->SetUsingAbsoluteScale(true);
    Mist->NumCustomDataFloats = 6;
    MistRand.Initialize(1207);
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
    switch (State) { case EState::Work: return TEXT("work"); case EState::Notice: return TEXT("notice"); case EState::Throw: return TEXT("throw"); default: return TEXT("return"); }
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
    if (UMaterialInterface* Cloud = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/Spores/M_FeySporeCloud.M_FeySporeCloud"))) Mist->SetMaterial(0, Cloud);
    {
        TArray<FTransform> Zero; Zero.Init(FTransform(FQuat::Identity, Feet, FVector::ZeroVector), MaxPuffs);
        Mist->AddInstances(Zero, false, true);
    }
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
    // 30 ft: his height measured on the mesh at rest.
    const FBoxSphereBounds Bn = Mesh->GetImportedBounds();
    const float RestH = static_cast<float>(Bn.Origin.Z + Bn.BoxExtent.Z);
    Scale = RestH > 10.f ? TargetHeight / RestH : 4.1f;
    Body->SetRelativeScale3D(FVector(Scale));
    Block->SetCapsuleSize(100.f, TargetHeight * .5f);   // (his legs and robe; the vortex's way to the desk's end passes beside him) Block->SetRelativeLocation(FVector(0.f, 0.f, TargetHeight * .5f));
    Body->SetRelativeRotation(FRotator(0.f, -static_cast<float>(Fw.Rotation().Yaw), 0.f));
    Height = RestH * Scale;
    LookAt = LookGoal = Body->GetComponentTransform().InverseTransformPosition(DeskEdge + Dir * 60.f);
    // (2026-12-07, the user's close reference) His thin, cloud-like beard is strand hair (GR_FeyZephyros_*), rigid on the head and jaw.
    ChuckGroom::Attach(this, Body, Grooms);
    // The beard grooms ride on the body, set each frame by HangBeard (attached to the jaw they swung back through his chest).
    for (UGroomComponent* G : Grooms)
    {
        if (!G || !G->GetName().Contains(TEXT("Beard"))) continue;
        const FTransform Rel = G->GetRelativeTransform();
        const FName BoneName = G->GetAttachSocketName();
        const FBoxSphereBounds Bd = G->CalcBounds(FTransform::Identity);   // its own space: the mesh at rest
        // the root: the top of its front half, under the lip
        BeardRest.Add(Rel); BeardBone.Add(BoneName);
        BeardPivot.Add(FVector(Bd.Origin.X, Bd.Origin.Y, Bd.Origin.Z + Bd.BoxExtent.Z * .8f));
        G->AttachToComponent(Body, FAttachmentTransformRules::KeepWorldTransform);
        G->SetUsingAbsoluteLocation(true); G->SetUsingAbsoluteRotation(true); G->SetUsingAbsoluteScale(true);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ZEPHYROS_BEARD %s bone=%s pivot=%s extent=%s"), *G->GetName(), *BoneName.ToString(), *BeardPivot.Last().ToCompactString(), *Bd.BoxExtent.ToCompactString());
    }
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

float AFeyZephyros::GetBeardClear() const
{
    if (!Pose.bReady || BeardAt == FVector::ZeroVector) return 0.f;
    const FTransform C = Body->GetComponentTransform();
    const FVector Front = C.TransformVectorNoScale(Fw).GetSafeNormal2D();
    const FVector Tip = BeardAt + (FVector(0, 0, -1) + Front * .12f).GetSafeNormal() * (62.f * Scale);
    const FVector Chest = C.TransformPosition(Pose.Head[Bone[BSpine3]]);
    // the spine at the tip's height: from the upper back bone toward the pelvis
    const FVector Pelvis = C.TransformPosition(Pose.Head[Bone[BPelvis]]);
    const float A = FMath::Clamp(static_cast<float>((Chest.Z - Tip.Z) / FMath::Max(1.0, Chest.Z - Pelvis.Z)), 0.f, 1.f);
    return static_cast<float>(FVector::DotProduct(Tip - FMath::Lerp(Chest, Pelvis, A), Front));
}

void AFeyZephyros::Tick(float Dt)
{
    Super::Tick(Dt);
    Dt = FMath::Min(Dt, .1f);
    Clock += Dt; StateClock += Dt;
    Think(Dt);
    Animate(Dt);
    HangBeard();
    UpdateMist(Dt);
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
        // (2026-12-07, the user) Only on his desk: on the floor he pays Chuck no heed.
        const FVector Lf = FeyLocal(At) - FVector(0, 0, Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        bThere = FeyTowerInside::OnDesk(Lf, DeskMargin);
        bNear = FeyTowerInside::OnDesk(Lf, 0.f);
        Low = FMath::Clamp(1.f - static_cast<float>(At.Z - Feet.Z) / (Height * .5f), .15f, 1.f);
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
        if (bNear) { State = EState::Notice; StateClock = 0.f; AwayClock = 0.f; ++Notices; if (!bSpoken) TalkClock = 0.f; else if (ThrowsChuck()) TalkClock = Lines[FirstFling].At - 1.4f; GSpeaker = this; }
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
            // the hand: just before him on the desk, palm up
            const FVector Toward = (Feet - At).GetSafeNormal2D();
            ReachGoal = C.InverseTransformPosition(At + Toward * 80.f - FVector(0, 0, Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 10.f));
        }
        const float Turned = 1.f - FMath::Clamp(FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, static_cast<float>((At - Feet).Rotation().Yaw))) / 60.f, 0.f, 1.f);
        // (2026-12-07) Sooner: at "Hello little friend!" (1.2 s) he had barely begun to bend.
        Kneel = FMath::FInterpTo(Kneel, StateClock > .3f ? 1.f : 0.f, Dt, 1.8f);
        Reach = FMath::FInterpTo(Reach, StateClock > .8f ? Turned : 0.f, Dt, 2.2f);
        if (TalkClock >= 0.f)
        {
            TalkClock += Dt;
            // (the fling lines only while he is on the desk, and not in the life trials; past them, the throw)
            const bool bFling = ThrowsChuck() && bThere;
            if (TalkClock >= Lines[FirstFling].At - .05f && !bFling) { TalkClock = -1.f; bSpoken = true; Excite = 0.f; LastLine = FirstFling - 1; break; }
            for (int32 I = LastLine + 1; I < NumLines; ++I) if (TalkClock >= Lines[I].At) { LastLine = I; ++LinesSpoken; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ZEPHYROS_LINE %d \"%s\""), I, Lines[I].Text); }
            if (TalkClock >= FlingAt)
            {
                TalkClock = -1.f; bSpoken = true; Excite = 0.f; LastLine = FirstFling - 1;
                if (Chuck) Chuck->BeginCityThrow(this);
                break;
            }
            // "Yes... YES!": his delight, a lift of the head and hand
            const float Yes = TalkClock - Lines[2].At - 1.1f;
            Excite = Yes > 0.f && Yes < 1.6f ? FMath::Sin(PI * Yes / 1.6f) : 0.f;

        }
        const bool bGone = !bThere;
        if (bGone && TalkClock < 0.f) { if ((AwayClock += Dt) > 2.f) { State = EState::Return; StateClock = 0.f; } }
        else AwayClock = 0.f;
        break;
    }
    case EState::Return:
    {
        Kneel = FMath::FInterpTo(Kneel, 0.f, Dt, 1.2f); Reach = FMath::FInterpTo(Reach, 0.f, Dt, 2.5f);
        if (StateClock > 1.f) Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, HomeYaw), -30.f * Dt, 30.f * Dt);
        LookGoal = C.InverseTransformPosition(DeskEdge + FRotator(0.f, HomeYaw, 0.f).Vector() * 40.f);
        if (bNear && StateClock > 1.5f) { State = EState::Notice; StateClock = 0.f; ++Notices; if (bSpoken && ThrowsChuck()) { TalkClock = Lines[FirstFling].At - 1.4f; GSpeaker = this; } }
        else if (Kneel < .05f && FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, HomeYaw)) < 2.f) { State = EState::Work; StateClock = 0.f; }
        break;
    }
    case EState::Throw: ThinkThrow(Dt); break;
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
    const float Lean = FMath::Lerp(FMath::Lerp(FMath::Lerp(36.f, 14.f, Think_), 64.f, Kneel), 4.f, Upright) + 1.2f * Breath - 6.f * Excite;
    const float LegLen = Pose.Len[Bone[BThighL]] + Pose.Len[Bone[BCalfL]];
    const float Drop = Kneel * .38f * LegLen * Low;   // (2026-12-07: he crouches to the little one, as low as he is)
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

bool AFeyZephyros::ThrowsChuck()
{
    static const bool bLife = FCString::Strifind(FCommandLine::Get(), TEXT("ChuckFeyMapTest")) != nullptr;   // (function-local: see packaged static init)
    return !bLife;
}

void AFeyZephyros::BeginThrow(const FVector& WindowWorld)
{
    State = EState::Throw; StateClock = 0.f; ThrowClock = 0.f; ThrowWindow = WindowWorld; TalkClock = -1.f; Think_ = 0.f;
    if (AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
        ThrowFrom = Chuck->GetActorLocation() - FVector(0, 0, Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ZEPHYROS_THROW begin window=%s"), *FeyLocal(WindowWorld).ToCompactString());
}

bool AFeyZephyros::GetPalm(FVector& At, FVector& Up) const
{
    if (!Pose.bReady || Palm[1].IsZero()) return false;
    const FTransform C = Body->GetComponentTransform();
    const int32 H = Bone[BHandR];
    const FVector N = C.TransformVectorNoScale(Pose.Turned[H].RotateVector(Palm[1])).GetSafeNormal();
    At = C.TransformPosition(FMath::Lerp(Pose.Head[H], Pose.Tip(H), .55f)) + N * (1.6f * Scale);
    Up = N;
    return true;
}

void AFeyZephyros::ThinkThrow(float Dt)
{
    // On ACityThrow's beats: under him (to 1.4 s), lifting him to his chest as he straightens (to 3.4), turned to the window
    // with the hand drawn back low by his hip (to 4.6), the flick forward and up (the release at 4.85), then the follow-through.
    ThrowClock += Dt;
    const float T = ThrowClock;
    const FTransform C = Body->GetComponentTransform();
    const FVector Up = FVector::UpVector;
    const FVector ToWin = (ThrowWindow - Feet).GetSafeNormal2D();
    const FVector Side(-ToWin.Y, ToWin.X, 0.f);
    auto Ease = [](float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); };
    const FVector Under = ThrowFrom + (Feet - ThrowFrom).GetSafeNormal2D() * 12.f - Up * 6.f;
    const FVector Chest = Feet + (ThrowFrom - Feet).GetSafeNormal2D() * 190.f + Up * (Height * .6f);
    FVector Goal;
    if (T < ACityThrow::Lift) { Goal = Under; Kneel = FMath::FInterpTo(Kneel, 1.f, Dt, 3.f); Upright = 0.f; }
    else if (T < ACityThrow::Wind)
    {
        const float U = Ease((T - ACityThrow::Lift) / (ACityThrow::Wind - ACityThrow::Lift));
        Goal = FMath::Lerp(Under, Chest, U); Kneel = 1.f - U; Upright = U;
    }
    else
    {
        const FVector Back = Feet - ToWin * 60.f + Side * 70.f + Up * (Height * .3f);
        const FVector Fore = Feet + ToWin * 260.f + Side * 30.f + Up * (Height * .62f);
        const float W = Ease((T - ACityThrow::Wind) / 1.0f);
        const float F = Ease((T - (ACityThrow::Release - .25f)) / .3f);
        Goal = FMath::Lerp(FMath::Lerp(Chest, Back, W), Fore, F);
        Kneel = 0.f; Upright = 1.f;
        const float Want = static_cast<float>(ToWin.Rotation().Yaw);
        Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, Want), -70.f * Dt, 70.f * Dt);
    }
    Reach = FMath::FInterpTo(Reach, 1.f, Dt, 4.f);
    ReachGoal = C.InverseTransformPosition(Goal);
    LookGoal = C.InverseTransformPosition(T < ACityThrow::Release + .3f ? GetHand() : ThrowWindow);
    if (T > ACityThrow::Release + 2.5f) { State = EState::Return; StateClock = 0.f; Upright = 0.f; }
}

void AFeyZephyros::HangBeard()
{
    int32 I = 0;
    for (UGroomComponent* G : Grooms)
    {
        if (!G || !G->GetName().Contains(TEXT("Beard"))) continue;
        if (!BeardRest.IsValidIndex(I)) break;
        // Where the jaw would carry it, then turned about its chin root so it hangs down (in the rest pose it hangs along -Z).
        const FTransform Rigid = BeardRest[I] * Body->GetSocketTransform(BeardBone[I], RTS_World);
        const FVector Pivot = Rigid.TransformPosition(BeardPivot[I]);
        const FVector Along = Rigid.TransformVectorNoScale(FVector(0, 0, -1)).GetSafeNormal();
        // straight down, leaning a touch out in front of him
        const FVector Front = Body->GetComponentTransform().TransformVectorNoScale(Fw).GetSafeNormal2D();
        const FVector Down = (FVector(0, 0, -1) + Front * .12f).GetSafeNormal();
        const FQuat Q = FQuat::FindBetweenNormals(Along, Down);
        FTransform T = Rigid;
        T.SetRotation(Q * Rigid.GetRotation());
        T.SetLocation(Pivot + Q.RotateVector(Rigid.GetLocation() - Pivot));
        G->SetWorldTransform(T);
        if (I == 0) { BeardHang = Q; BeardAt = Pivot; BeardTilt = FMath::RadiansToDegrees(static_cast<float>(Q.GetAngle())); }
        ++I;
    }
}

void AFeyZephyros::UpdateMist(float Dt)
{
    // (2026-12-07, the user's reference References/Feywild/zephyros-cloud-hair.png) Cloud for hair, in a receding line: off the
    // sides above the ears and round the back to the crown, none over the brow; and a thin fog drifting down through the beard.
    if (!Mist || !Pose.bReady) return;
    const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    if (!PC || !PC->PlayerCameraManager) return;
    const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
    const FTransform C = Body->GetComponentTransform();
    const FQuat Hq = Pose.Turned[Bone[BHead]];
    const FVector Up = C.TransformVectorNoScale(Hq.RotateVector(FVector::UpVector)).GetSafeNormal();
    FVector Fwd = C.TransformVectorNoScale(Hq.RotateVector(Fw)); Fwd = (Fwd - Up * FVector::DotProduct(Fwd, Up)).GetSafeNormal();
    const FVector Left = FVector::CrossProduct(Up, Fwd);
    const float R = Height * .062f;                               // the skull's half height (world cm)
    const FVector O = GetHead() + Up * (R * .78f) + Fwd * (R * .12f);   // the skull's middle
    auto World = [&](const FVector& L) { return O + Fwd * (L.X * R) + Left * (L.Y * R) + Up * (L.Z * R); };
    const bool bNear = FVector::Dist(Eye, O) < 9000.f;
    // Spawn.
    if (bNear)
    {
        HairCarry += Dt * 22.f; BeardCarry += Dt * 10.f;
        while (HairCarry >= 1.f && Puffs.Num() < MaxPuffs)
        {
            HairCarry -= 1.f;
            FPuff P;
            const float Th = FMath::DegreesToRadians(MistRand.FRandRange(78.f, 180.f)) * (MistRand.FRand() < .5f ? -1.f : 1.f);   // from the brow round
            const float Back = (FMath::Abs(Th) - FMath::DegreesToRadians(78.f)) / FMath::DegreesToRadians(102.f);              // 0 at the temple, 1 behind
            const float H = MistRand.FRandRange(-.4f, FMath::Lerp(.25f, .72f, Back));                                         // receding: higher behind
            const float Rh = FMath::Sqrt(FMath::Max(0.f, 1.f - H * H));
            const FVector Dir(FMath::Cos(Th) * Rh * .95f, FMath::Sin(Th) * Rh * .86f, H);
            P.L = Dir * 1.06f + Dir.GetSafeNormal() * MistRand.FRandRange(0.f, .12f);
            P.V = Dir.GetSafeNormal() * MistRand.FRandRange(.06f, .14f) + FVector(-MistRand.FRandRange(.03f, .08f), 0.f, MistRand.FRandRange(.02f, .07f));
            P.Life = MistRand.FRandRange(3.2f, 5.2f); P.Size0 = MistRand.FRandRange(.75f, 1.05f); P.Size1 = P.Size0 * MistRand.FRandRange(1.35f, 1.7f);
            P.Frame = MistRand.FRand() * 64.f; P.Rate = MistRand.FRandRange(2.f, 3.5f); P.Spin = MistRand.FRand() * 2.f * PI; P.SpinRate = MistRand.FRandRange(-.25f, .25f);
            P.Peak = MistRand.FRandRange(.55f, .75f);
            Puffs.Add(P);
        }
        // (the beard: from under the lower lip down its length, in front of the chest)
        const float BeardLen = 62.f * Scale / R;
        while (BeardCarry >= 1.f && Puffs.Num() < MaxPuffs)
        {
            BeardCarry -= 1.f;
            FPuff P; P.bBeard = true;
            const float S = FMath::Pow(MistRand.FRand(), .8f);
            P.L = FVector(.78f + .25f * S, MistRand.FRandRange(-.28f, .28f) * (1.f - .55f * S), -1.15f - S * BeardLen);
            P.V = FVector(MistRand.FRandRange(-.01f, .04f), MistRand.FRandRange(-.03f, .03f), -MistRand.FRandRange(.03f, .09f));
            P.Life = MistRand.FRandRange(2.8f, 4.2f); P.Size0 = MistRand.FRandRange(.4f, .55f); P.Size1 = P.Size0 * MistRand.FRandRange(1.5f, 1.9f);
            P.Frame = MistRand.FRand() * 64.f; P.Rate = MistRand.FRandRange(2.f, 3.f); P.Spin = MistRand.FRand() * 2.f * PI; P.SpinRate = MistRand.FRandRange(-.2f, .2f);
            P.Peak = MistRand.FRandRange(.24f, .34f);
            Puffs.Add(P);
        }
    }
    // Drift, slowed by the air; the hair's lift and lean back, the beard's slow fall and sway.
    for (int32 I = Puffs.Num() - 1; I >= 0; --I)
    {
        FPuff& P = Puffs[I]; P.Age += Dt;
        if (P.Age >= P.Life || !bNear) { Puffs.RemoveAtSwap(I); continue; }
        P.V *= FMath::Exp(-.35f * Dt);
        if (P.bBeard) P.V.Y += FMath::Sin(Clock * .9f + P.Frame) * .02f * Dt;
        P.L += P.V * Dt; P.Frame += P.Rate * Dt; P.Spin += P.SpinRate * Dt;
    }
    // Draw.
    TArray<FTransform> X; X.Init(FTransform(FQuat::Identity, Eye, FVector::ZeroVector), Mist->GetInstanceCount());
    int32 N = 0; HairPuffs = BeardPuffs = 0;
    for (const FPuff& P : Puffs)
    {
        if (N >= X.Num()) break;
        const float A = P.Age / P.Life;
        const FVector At = P.bBeard && BeardAt != FVector::ZeroVector ? BeardAt + BeardHang.RotateVector(World(P.L) - BeardAt) : World(P.L);
        X[N] = Billboard(At, Eye, P.Spin, R * FMath::Lerp(P.Size0, P.Size1, Smooth01(A * 1.2f)));
        const float Op = P.Peak * Smooth01(A / .2f) * (1.f - Smooth01((A - .45f) / .55f));
        const float Data[6] = {P.Frame, P.bBeard ? .3f : .6f, Op, .96f, .97f, 1.f};
        Mist->SetCustomData(N, MakeArrayView(Data, 6), false);
        (P.bBeard ? BeardPuffs : HairPuffs)++;
        ++N;
    }
    Mist->BatchUpdateInstancesTransforms(0, X, true, false, true);
    Mist->MarkRenderStateDirty();
    if (FMath::Fmod(Clock, 4.f) < Dt)
        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ZEPHYROS_MIST hair=%d beard=%d skull=%s first=%s eye_d=%.0f r=%.0f mat=%s instances=%d"), HairPuffs, BeardPuffs, *O.ToCompactString(),
            Puffs.Num() ? *World(Puffs[0].L).ToCompactString() : TEXT("-"), FVector::Dist(Eye, O), R, Mist->GetMaterial(0) ? *Mist->GetMaterial(0)->GetName() : TEXT("none"), Mist->GetInstanceCount());
}
