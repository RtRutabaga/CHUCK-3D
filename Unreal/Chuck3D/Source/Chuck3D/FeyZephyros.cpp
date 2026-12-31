#include "FeyZephyros.h"
#include "ChuckCharacter.h"
#include "FeyTowerInside.h"
#include "FeywildSetting.h"
#include "CityThrow.h"
#include "VoiceTalk.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Misc/CommandLine.h"
#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GroomComponent.h"
#include "NPCGroom.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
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
        TEXT("index_01_l"), TEXT("index_01_r"), TEXT("middle_01_l"), TEXT("middle_01_r"), TEXT("pinky_01_l"), TEXT("pinky_01_r"),
        TEXT("jaw"), TEXT("lid_upper_l"), TEXT("lid_upper_r"), TEXT("brow_l"), TEXT("brow_r") };
    // The 2D game's first panels (CHUCK-game chuck/chuck/data/dialogue/zephyros.json; docs/development/PHASE-10.md section 8: "Use
    // this dialogue exactly in wording and order"). Seconds from his noticing Chuck, and how long each shows.
    struct FLine { float At, For; const TCHAR* Text; };
    // (2026-12-29: only in the Feywild's life trials now, which go on from the desk; in play the scene speaks for him.)
    const FLine Lines[] = { {1.2f, 2.8f, TEXT("Hello little friend!")}, {4.4f, 2.0f, TEXT("...")}, {6.8f, 3.0f, TEXT("Yes... YES!")} };
    constexpr float TalkEnd = 10.8f;
    int32 MutterLine(int32 I) { static const int32 L[2] = {VoiceTalk::Find(TEXT("Zephyros"), TEXT("mutter_00")), VoiceTalk::Find(TEXT("Zephyros"), TEXT("mutter_01"))}; return L[I & 1]; }
    int32 SceneLine() { static const int32 L = VoiceTalk::Find(TEXT("Zephyros"), TEXT("scene_00")); return L; }
    constexpr float MutterPause = 7.f;

    // What he does with each sentence, from V (s into the recording) until the next: his back's lean, his head tilted (to his right
    // +), nodding (down +) and turned aside (right +), his brows; where his left hand goes (his forward, right, up from his feet, cm),
    // its palm (0 down, 1 up, .5 inward, 2 to the front), how closed it is, and how far its forefinger stays out; the right palm's place.
    struct FBeat { float V, Lean, Tilt, Nod, Turn, Brow; FVector L; float Palm, Fist, Point; FVector R; };
    const FVector LHang(30, -175, 400), RUp(246, 62, 682);
    const FBeat SceneBeats[] = {
        {-9.f, 10, 0, 0, 0, 0, LHang, .5f, .2f, 0, RUp},
        {2.2f, 8, -5, -8, 0, 1.f, FVector(215, -170, 560), 1.f, .1f, 0, RUp},                      // "Yes... YES!"
        {4.3f, 8, 0, 4, 0, .3f, FVector(120, -190, 440), .5f, .2f, 0, RUp},                         // "The Entity said you would be coming."
        {7.0f, 5, 3, 0, 0, .4f, FVector(200, -190, 690), 1.f, .1f, 0, RUp},                         // "Now, as you know, the worlds"
        {8.5f, 7, -4, 0, -6, .4f, FVector(210, -118, 712), .5f, .1f, 0, RUp},                        // "have been shuffled."
        {9.95f, 13, 0, 9, 0, 0, FVector(200, -112, 610), .5f, 1.f, 0, RUp},                          // "Smashed."
        {11.1f, 17, 8, 2, 0, .8f, FVector(195, -84, 735), .5f, .72f, .35f, RUp},                    // "A little bit crinkled."
        {12.7f, 6, 0, -3, 24, .1f, FVector(150, -190, 500), 1.f, .15f, 0, RUp},                     // "Most don't know. Most don't see."
        {15.5f, 19, -6, 4, 0, .3f, FVector(172, -62, 735), .4f, .75f, 1.f, RUp},                    // "like the halfling leaf inside a cigarette"
        {20.2f, 14, 5, 2, 0, .3f, FVector(200, -105, 680), .5f, .45f, 0, RUp},                      // "still neat inside the pack..."
        {23.2f, 15, -4, 8, 0, 0, FVector(215, -75, 690), 0.f, 1.f, 0, RUp},                         // "or whether they've already been"
        {24.7f, 18, -4, 14, 0, 0, FVector(215, -75, 575), 0.f, 1.f, 0, RUp},                        // "smashed together in the ashtray."
        {26.7f, 22, 5, 2, 0, .7f, FVector(120, -190, 470), .5f, .25f, 0, FVector(238, 50, 675)},   // "But you, Chuck..."
        {29.0f, 24, -3, 7, 0, .5f, FVector(120, -190, 470), .5f, .25f, 0, FVector(238, 50, 675)},  // "You're part of the ashtray. You see."
        {31.2f, 9, 0, -10, -20, .2f, FVector(150, -98, 700), .5f, .45f, 0, RUp},                     // "The Entity has gone quiet." (his hand to his beard)
        {34.4f, 15, 0, 6, 0, .6f, FVector(160, -96, 690), .5f, .45f, 0, RUp},                        // "It is frightened, Chuck. Yes... Yes..."
        {37.8f, 9, 0, 0, 0, -.2f, FVector(190, -110, 600), .5f, 1.f, 0, RUp},                       // "Something must be done."
        {39.9f, 0, 4, -8, 0, 1.f, FVector(205, -165, 745), 2.f, .05f, 0, FVector(255, 62, 625)},   // "Oh... No."
        {41.3f, 6, -5, 0, 9, .6f, FVector(225, -125, 770), 2.f, .05f, 0, RUp},                      // "Not you. Heavens, no."
        {43.8f, 13, 9, 2, 0, .5f, FVector(120, -190, 480), .5f, .25f, 0, RUp},                      // "more of a fighter than a winner"
        {46.5f, 5, -3, -2, -22, .3f, FVector(170, -230, 650), 1.f, .1f, 0, RUp},                    // "I have my best people working on it."
        {49.7f, 16, 0, 5, 0, .3f, FVector(150, -170, 560), 1.f, .15f, 0, RUp},                      // "Your role in all this..."
        {51.3f, 20, 5, 4, 0, .5f, FVector(190, -120, 640), 1.f, .1f, 0, FVector(238, 52, 665)},    // "is simply to make it through."
        {53.4f, 17, -4, 9, 0, .6f, FVector(130, -180, 500), .5f, .2f, 0, RUp},                      // "As you always do."
        {54.9f, 0, 0, -4, 0, .4f, FVector(110, -290, 560), 0.f, .1f, 0, FVector(225, 85, 660)},    // he rises
    };
    // The overarm throw, V keys: the right hand, then lean, twist of the shoulders and of the hips (right shoulder back +), the left hand.
    struct FThrowKey { float V; FVector R; float Lean, Twist, Hips; FVector L, FootL, FootR; };
    const FThrowKey ThrowKeys[] = {
        {56.80f, FVector(225, 85, 660), 0, 0, 0, FVector(110, -290, 560), FVector(-10, 0, 0), FVector(-35, 0, 15)},
        {57.60f, FVector(170, 130, 690), -2, 12, 8, FVector(190, -120, 660), FVector(20, 0, 30), FVector(-35, 0, 10)},
        {58.15f, FVector(-30, 250, 800), -7, 40, 26, FVector(255, -60, 760), FVector(150, 0, 190), FVector(-20, 0, 0)},
        {58.65f, FVector(-165, 235, 945), -11, 60, 34, FVector(275, -55, 850), FVector(200, 0, 150), FVector(-30, 0, 0)},
        {58.95f, FVector(-150, 225, 985), -8, 50, 4, FVector(240, -100, 800), FVector(200, 0, 40), FVector(-60, 0, 10)},
        {59.13f, FVector(40, 185, 1045), 6, 12, -18, FVector(150, -150, 700), FVector(180, 0, 20), FVector(-100, 0, 30)},
        {59.30f, FVector(235, 100, 1000), 20, -24, -28, FVector(80, -170, 620), FVector(150, 0, 20), FVector(-140, 0, 70)},
        {59.50f, FVector(290, -60, 700), 33, -46, -30, FVector(20, -190, 560), FVector(120, 0, 20), FVector(-120, 0, 130)},
        {59.85f, FVector(150, -170, 470), 36, -50, -26, FVector(-20, -200, 520), FVector(80, 0, 10), FVector(-30, 0, 110)},
        {60.80f, FVector(150, -140, 470), 20, -30, -14, FVector(30, -200, 480), FVector(20, 0, 10), FVector(-30, 0, 40)}};
    template <class T, class FGet> T KeyAt(float V, FGet Get)   // a smooth curve through the keys (Hermite, by the keys' own spacing)
    {
        constexpr int32 N = UE_ARRAY_COUNT(ThrowKeys); if (V <= ThrowKeys[0].V) return Get(ThrowKeys[0]); if (V >= ThrowKeys[N - 1].V) return Get(ThrowKeys[N - 1]);
        int32 I = 0; while (V >= ThrowKeys[I + 1].V) ++I;
        auto Slope = [&](int32 K) { const int32 A = FMath::Max(K - 1, 0), B = FMath::Min(K + 1, N - 1); return (Get(ThrowKeys[B]) - Get(ThrowKeys[A])) * (1.f / (ThrowKeys[B].V - ThrowKeys[A].V)); };
        const float D = ThrowKeys[I + 1].V - ThrowKeys[I].V, U = (V - ThrowKeys[I].V) / D, U2 = U * U, U3 = U2 * U;
        return Get(ThrowKeys[I]) * (2 * U3 - 3 * U2 + 1) + Slope(I) * (D * (U3 - 2 * U2 + U)) + Get(ThrowKeys[I + 1]) * (3 * U2 - 2 * U3) + Slope(I + 1) * (D * (U3 - U2));
    }
    // His trunk at rest (its robe): height, how far out it is in front and to the side (measured: -ChuckZephyrosClip).
    struct FTrunkRow { float Z, Front, Side; };
    const FTrunkRow Trunk[] = {{60, 13.1f, 21.6f}, {68, 13.2f, 21.2f}, {76, 13.2f, 20.8f}, {84, 13.5f, 19.8f}, {92, 14.5f, 20.f}, {100, 17.3f, 19.8f}, {108, 17.7f, 18.4f}, {116, 15.7f, 15.8f}, {124, 15.5f, 16.1f}, {132, 15.4f, 18.5f}, {140, 13.7f, 18.4f}, {148, 10.8f, 17.9f}};
    constexpr float HoverUp = 385.f, HoverFrom = 54.8f, HoverTo = 57.7f;   // up to where his hand lets go level with the window's middle
    constexpr int32 NumLines = UE_ARRAY_COUNT(Lines);
    constexpr int32 MaxPuffs = 260;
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
    GSpeaker = this;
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
            Thumb[S] = (Pose.RestHead[Ix] - Pose.RestHead[Pk]).GetSafeNormal();
        }
    }
    FingerOf.Init(INDEX_NONE, Pose.Names.Num());
    static const TCHAR* const Digits[] = {TEXT("thumb"), TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky")};
    for (int32 S = 0; S < 2; ++S) for (int32 D = 0; D < 5; ++D) for (int32 J = 0; J < 3; ++J)
    {
        const int32 B = Pose.Find(*FString::Printf(TEXT("%s_%02d_%s"), Digits[D], J + 1, S ? TEXT("r") : TEXT("l")));
        if (B >= 0) { FingerOf[B] = Fingers.Num(); Fingers.Add({B, S, D, J}); }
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
    if (Voice) Voice->Stop();
    if (Grooms.Num()) ChuckGroom::Release();
    Super::EndPlay(Reason);
}

bool AFeyZephyros::GetSubtitle(FString& Speaker, FString& Text)
{
    const AFeyZephyros* Z = GSpeaker.Get();
    if (!Z) return false;
    Speaker = TEXT("Zephyros");
    if (Z->SceneSpeech >= 0.f) return VoiceTalk::Words(SceneLine(), Z->SceneSpeech, Text);
    if (Z->MutterAt >= 0.f) return Z->bHeard && VoiceTalk::Words(MutterLine(Z->Mutter), Z->MutterAt, Text);
    if (Z->TalkClock < 0.f) return false;
    for (const FLine& L : Lines)
        if (Z->TalkClock >= L.At && Z->TalkClock < L.At + L.For) { Speaker = TEXT("Zephyros"); Text = L.Text; return true; }
    return false;
}

bool AFeyZephyros::IsHeard()
{
    const AFeyZephyros* Z = GSpeaker.Get();
    return Z && (Z->SceneSpeech >= 0.f || (Z->MutterAt >= 0.f && Z->bHeard));
}

void AFeyZephyros::Hush(float Fade) { if (Voice) Voice->FadeOut(Fade, 0.f); Voice = nullptr; MutterAt = SceneSpeech = -1.f; }

void AFeyZephyros::SpeakScene(float Seconds)
{
    Hush(.1f); USoundBase* Sound = VoiceTalk::Sound(SceneLine());
    Voice = Sound ? UGameplayStatics::CreateSound2D(this, Sound, 1.f, 1.f, 0.f, nullptr, false, false) : nullptr;   // (close as the camera is, whichever way it looks)
    if (Voice) Voice->Play(Seconds);
    SceneSpeech = Seconds;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ZEPHYROS_SPEAKS sound=%d seconds=%.1f"), Sound != nullptr, VoiceTalk::Seconds(SceneLine()));
}

void AFeyZephyros::ThinkMutter(float Dt)
{
    // Over his work, until he looks up: one recording, a pause, the other, a pause.
    const AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    const FVector L = Chuck ? FeyLocal(Chuck->GetActorLocation()) : FVector(0, 0, -1e6f);
    const bool bIn = Chuck && FeyTowerInside::Inside(L); bHeard = bIn && FeyTowerInside::FloorOf(static_cast<float>(L.Z)) == 1;
    if (State != EState::Work || !bIn) { if (MutterAt >= 0.f) { Hush(State != EState::Work ? .15f : 1.f); } MutterWait = FMath::Max(MutterWait, 1.5f); return; }
    if (MutterAt >= 0.f)
    {
        if ((MutterAt += Dt) > VoiceTalk::Seconds(MutterLine(Mutter)) + .1f) { MutterAt = -1.f; MutterWait = MutterPause; }
        return;
    }
    if (FMath::Abs(FeyLocal(Feet).Z - L.Z) > 2600.f || (MutterWait -= Dt) > 0.f) return;
    Mutter = (Mutter + 1) % 2; MutterAt = 0.f; ++Mutters;
    if (USoundBase* Sound = VoiceTalk::Sound(MutterLine(Mutter)))
        Voice = UGameplayStatics::SpawnSoundAttached(Sound, Body, TEXT("head"), FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, .95f, 1.f, 0.f, VoiceTalk::Falloff(this, 1300.f, 2400.f));
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ZEPHYROS_MUTTER %d count=%d sound=%d"), Mutter, Mutters, Voice != nullptr);
}

void AFeyZephyros::ThinkFace(float Dt)
{
    const float Loud = SceneSpeech >= 0.f ? VoiceTalk::Loudness(SceneLine(), SceneSpeech) : MutterAt >= 0.f ? .7f * VoiceTalk::Loudness(MutterLine(Mutter), MutterAt) : 0.f;
    const float Want = 9.5f * FMath::Pow(Loud, .8f);
    Jaw = FMath::FInterpTo(Jaw, Want, Dt, Want > Jaw ? 28.f : 16.f); JawWidest = FMath::Max(JawWidest, Jaw);
    Brow = FMath::FInterpTo(Brow, Ch[CBrow] + .5f * FMath::Clamp((Loud - .7f) / .3f, 0.f, 1.f), Dt, 7.f);
    if ((NextBlink -= Dt) < -.24f) NextBlink = FMath::FRandRange(2.f, 5.5f);
    const float B = -NextBlink; Blink = B < 0.f ? 0.f : B < .08f ? B / .08f : B < .11f ? 1.f : FMath::Max(0.f, 1.f - (B - .11f) / .13f);
}

FVector AFeyZephyros::GetFace() const
{
    if (!Pose.bReady) return GetHead();
    const FTransform C = Body->GetComponentTransform(); const FQuat H = Pose.Turned[Bone[BHead]];
    return C.TransformPosition(Pose.Head[Bone[BHead]] + H.RotateVector(FVector::UpVector * (Height * .052f / Scale) + Fw * (Height * .05f / Scale)));
}

FTransform AFeyZephyros::Hold(float HalfHeight) const
{
    FVector At, N; if (!GetPalm(At, N)) return FTransform(GetHand());
    const FTransform C = Body->GetComponentTransform(); const FQuat H = Pose.Turned[Bone[BHandR]]; const float G = Smooth01(Grip);
    // Standing on the palm he keeps upright, his face to the giant's; in the closing fingers he goes with the hand, his head past the thumb.
    const FVector To = (GetFace() - At).GetSafeNormal2D(), Along = C.TransformVectorNoScale(H.RotateVector(Pose.RestDir[Bone[BHandR]])).GetSafeNormal(), Th = C.TransformVectorNoScale(H.RotateVector(Thumb[1])).GetSafeNormal();
    const FQuat Upright_ = FRotationMatrix::MakeFromZX(FVector::UpVector, To).ToQuat(), Held = FRotationMatrix::MakeFromZX(Th, -Along).ToQuat();
    const FQuat Q = FQuat::Slerp(Upright_, Held, G); const FVector Stood = At + FVector(0, 0, HalfHeight + 1.f), Fist = At + N * 17.f + Th * 9.f;
    return FTransform(Q, FMath::Lerp(Stood, Fist, G));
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
    const FVector Tip = BeardAt + BeardDir * (62.f * Scale);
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
    if (bDriven) return;   // (the scene moves him, before it puts Chuck in his hand)
    Clock += Dt; StateClock += Dt;
    Think(Dt);
    ThinkMutter(Dt); ThinkFace(Dt);
    Animate(Dt);
    HangBeard(); AuditClip(Dt);
    UpdateMist(Dt);
    if (Grooms.Num()) ChuckGroom::Want(this, GetHead());   // (strands stay white near the study's unshadowed lights)
}

void AFeyZephyros::Drive(float T, float Dt)
{
    Clock += Dt; StateClock += Dt; ThrowClock = T;
    if (SceneSpeech >= 0.f) { SceneSpeech = T - ACityThrow::Speech; if (SceneSpeech > VoiceTalk::Seconds(SceneLine()) + .3f) SceneSpeech = -1.f; }
    ThinkThrow(Dt); ThinkFace(Dt); Animate(Dt); HangBeard(); AuditClip(Dt); UpdateMist(Dt);
    if (Grooms.Num()) ChuckGroom::Want(this, GetHead());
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
        // (2026-12-29) Landed on his desk: the scene, at once.
        if (bNear && ThrowsChuck()) { if (!Chuck->GetCharacterMovement()->IsFalling() && (AwayClock += Dt) > .35f) { AwayClock = 0.f; ++Notices; Chuck->BeginCityThrow(this); } }
        else if (bNear) { State = EState::Notice; StateClock = 0.f; AwayClock = 0.f; ++Notices; if (!bSpoken) TalkClock = 0.f; }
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
            if (TalkClock >= TalkEnd) { TalkClock = -1.f; bSpoken = true; Excite = 0.f; break; }
            for (int32 I = LastLine + 1; I < NumLines; ++I) if (TalkClock >= Lines[I].At) { LastLine = I; ++LinesSpoken; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ZEPHYROS_LINE %d \"%s\""), I, Lines[I].Text); }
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
        if (bNear && StateClock > 1.5f) { State = EState::Notice; StateClock = 0.f; ++Notices; }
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
    const float Lean = FMath::Lerp(FMath::Lerp(FMath::Lerp(36.f, 14.f, Think_), 64.f, Kneel), Ch[CLean], Upright) + 1.2f * Breath - 6.f * Excite;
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
        else G = FMath::Lerp(G, (Fw * Ch[CLx] + (Up ^ Fw) * Ch[CLy] + Up * Ch[CLz]) / Scale, Upright);
        return G;
    };
    // The scene's: his own forward, right and up (cm) to this space; what turns about his spine, and about the line across him.
    const FVector Rt = Up ^ Fw;
    auto Own = [&](const FVector& P) { return (Fw * P.X + Rt * P.Y + Up * P.Z) / Scale; };
    auto Deg = [](const FVector& Axis, float D) { return FQuat(Axis, FMath::DegreesToRadians(D)); };
    const FVector FootAt[2] = {Own(LegOff[0]), Own(LegOff[1])};
    const int32 N = Pose.Names.Num();
    for (int32 B = 0; B < N; ++B)
    {
        Pose.Begin(B);
        if (FingerOf[B] != INDEX_NONE)
        {
            const FFinger& F = Fingers[FingerOf[B]]; const int32 H = Bone[F.Side ? BHandR : BHandL];
            const float Fist = F.Side ? FMath::Max(.13f * Reach, .92f * Grip) : FMath::Lerp(Ch[CLFist], .06f, F.Digit == 1 ? Ch[CLPoint] : 0.f) * Upright;
            const FQuat Hq = Pose.Turned[H]; const FVector D = Pose.RestDir[H].GetSafeNormal();
            static const float Curl[3] = {62.f, 82.f, 48.f}; 
            if (F.Digit) Pose.Turn(B, Deg(Hq.RotateVector(D ^ Palm[F.Side]).GetSafeNormal(), Curl[F.Joint] * Fist));
            else { const FVector Tw = Hq.RotateVector(Thumb[F.Side] ^ Palm[F.Side]).GetSafeNormal(); Pose.Turn(B, Deg(Tw, (F.Joint ? 34.f : 40.f) * Fist)); }
            continue;
        }
        if (B == Bone[BPelvis])
        {
            Pose.Turn(B, Deg(Up, Ch[CHips]));
            Pose.Head[B] += -Up * Drop - Fw * (Drop * .4f) + Up * (.4f * Breath);
            Pose.Turn(B, Bend(Lean * .45f));
        }
        else if (B == Bone[BJaw]) Pose.Turn(B, Deg(Pose.Turned[Bone[BHead]].RotateVector(Rt), Jaw));
        else if (B == Bone[BLidL] || B == Bone[BLidR]) Pose.Turn(B, Deg(Pose.Turned[Bone[BHead]].RotateVector(Rt), 38.f * Blink));
        else if (B == Bone[BBrowL] || B == Bone[BBrowR]) Pose.Head[B] += Pose.Turned[Bone[BHead]].RotateVector(Up) * (.55f * Brow);
        else if (B == Bone[BSpine1] || B == Bone[BSpine2] || B == Bone[BSpine3])
        {
            Pose.Turn(B, Deg(Up, (Ch[CTwist] - Ch[CHips]) / 3.f));
            Pose.Turn(B, Bend(Lean * .55f / 3.f + (B == Bone[BSpine3] ? .6f * Breath : 0.f)));
        }
        else if (B == Bone[BNeck]) LookTurn(B, .4f, 50.f);
        else if (B == Bone[BHead]) { LookTurn(B, 1.f, 60.f); Pose.Turn(B, Bend(-8.f * Excite));
            if (Upright > 0.f || State == EState::Throw)
            {
                const FQuat Hq = Pose.Turned[B]; const FVector Af = Hq.RotateVector(Fw), Ar = Hq.RotateVector(Rt), Au = Hq.RotateVector(Up);
                Pose.Turn(B, Deg(Au, Ch[CTurn]) * Deg(Af, -Ch[CTilt]) * Deg(Ar, Ch[CNod] + 2.5f * Jaw * .3f));
            }
            // (2026-12-31) However far down he looks, his chin stays out of his collar: his head comes up by what that needs.
            const FQuat Hq = Pose.Turned[B]; const FVector Ar = Hq.RotateVector(Rt), Chin = Fw * 13.f + Up * 151.f - Pose.RestHead[B]; const int32 Sp = Bone[BSpine3];
            const auto Clear = [&](float Up_)
            {
                const FVector D = Pose.Turned[Sp].UnrotateVector(Pose.Head[B] + (Deg(Ar, -Up_) * Hq).RotateVector(Chin) - Pose.Head[Sp]) + Pose.RestHead[Sp]; const float Z = float(D.Z), F = float(D | Fw);
                return Z > 155.f || F > (Z > 148.f ? FMath::Lerp(11.2f, 8.5f, (Z - 148.f) / 7.f) : FMath::Lerp(14.f, 11.2f, FMath::Clamp((Z - 140.f) / 8.f, 0.f, 1.f))) + .5f;
            };
            if (!Clear(0.f)) { float Lo = 0.f, Hi = 48.f; for (int32 I = 0; I < 8; ++I) { const float M = (Lo + Hi) * .5f; if (Clear(M)) Hi = M; else Lo = M; } Pose.Turn(B, Deg(Ar, -Hi)); }
        }
        else if (B == Bone[BThighL] || B == Bone[BThighR])
        {
            const int32 S = B == Bone[BThighR] ? 1 : 0;
            const int32 Cf = Bone[S ? BCalfR : BCalfL], Ft = Bone[S ? BFootR : BFootL];
            const FVector K = FChuckBonePose::Knee(Pose.Head[B], Pose.RestHead[Ft] + FootAt[S], Pose.Len[B], Pose.Len[Cf], Fw + Out[S] * .3f);
            Pose.Aim(B, K - Pose.Head[B]);
        }
        else if (B == Bone[BCalfL] || B == Bone[BCalfR]) Pose.Aim(B, Pose.RestHead[Bone[B == Bone[BCalfR] ? BFootR : BFootL]] + FootAt[B == Bone[BCalfR]] - Pose.Head[B]);
        else if (B == Bone[BFootL] || B == Bone[BFootR]) Pose.Turned[B] = Deg(Rt, 34.f * HoverLegs);   // flat on the floor, as at rest (off it, the toes hang)
        else if (B == Bone[BUpL] || B == Bone[BUpR])
        {
            const int32 S = B == Bone[BUpR] ? 1 : 0;
            const int32 Lo = Bone[S ? BLoR : BLoL];
            HandGoal[S] = GoalFor(S, Pose.Head[B]); if (!S || State != EState::Throw) HandGoal[S] = KeepOff(S, HandGoal[S]);   // (in the scene the right hand is where Chuck is)
            const FVector K = FChuckBonePose::Knee(Pose.Head[B], HandGoal[S], Pose.Len[B], Pose.Len[Lo], FMath::Lerp(Out[S] * .7f - Fw * .5f - Up * .2f, Out[S] - Fw * .35f + Up * .3f, S ? Overarm : 0.f));
            Pose.Aim(B, K - Pose.Head[B]);
        }
        else if (B == Bone[BLoL] || B == Bone[BLoR]) Pose.Aim(B, HandGoal[B == Bone[BLoR] ? 1 : 0] - Pose.Head[B]);
        else if (B == Bone[BHandL] || B == Bone[BHandR])
        {
            const int32 S = B == Bone[BHandR] ? 1 : 0;
            // The hand along the forearm, laid flatter; the palm down on the desk, up held out to Chuck.
            FVector Along = Pose.Turned[Bone[S ? BLoR : BLoL]].RotateVector(Pose.RestDir[Bone[S ? BLoR : BLoL]]).GetSafeNormal();
            const float Open = S ? Reach : 0.f;
            FVector Flat = Along; Flat.Z = FMath::Lerp(Along.Z, Upright > 0.f ? .05 : -.15, FMath::Max(AtDesk, Open) * (1.f - Overarm));
            if (S && Overarm > 0.f) Flat = FMath::Lerp(Flat, (Along - Fw * .9f + Up * .1f).GetSafeNormal(), Cock);   // (the wrist laid back, then snapped through)
            Pose.Aim(B, Flat);
            if (Upright > 0.f && !Palm[S].IsZero())
            {   // the scene: the right palm up under him, turned on edge as the fingers close, then to the front; the left as the beat has it
                const float P = Ch[CLPalm]; const FVector In = -Out[S];
                const FVector Left = P > 1.f ? FMath::Lerp(Up, Fw + Up * .2f, P - 1.f) : P > .5f ? FMath::Lerp(In, Up, P * 2.f - 1.f) : FMath::Lerp(-Up, In, P * 2.f);
                const FVector Right = FMath::Lerp(FMath::Lerp(Up + Out[S] * .08f, In + Up * .15f, Smooth01(Grip)), Fw + Up * .15f, Overarm);
                Pose.Roll(B, Palm[S], S ? Right : Left, Upright); continue;
            }
            if (!Palm[S].IsZero()) Pose.Roll(B, Palm[S], FMath::Lerp(-Up, Up, Open) + Out[S] * .1f, FMath::Max(AtDesk, Open));
        }
    }
    for (int32 S = 0; S < 2; ++S) { const int32 H = Bone[S ? BHandR : BHandL], M = Bone[S ? BMiddleR : BMiddleL]; HandWay[S] = (M >= 0 ? Pose.Head[M] - Pose.Head[H] : Pose.Tip(H) - Pose.Head[H]).GetSafeNormal(); }
    Pose.Apply(Body);
}

int32 AFeyZephyros::TrunkBone(float Z) const { return Bone[Z < 104.f ? BPelvis : Z < 112.f ? BSpine1 : Z < 120.f ? BSpine2 : BSpine3]; }

FVector AFeyZephyros::KeepOff(int32 S, const FVector& Wrist) const
{
    // The hand as three balls from the wrist to the fingers' middle joints; where one is inside him it is moved out the short way.
    const FVector Way = HandWay[S].IsZero() ? FVector::ZeroVector : HandWay[S], Rt = FVector::UpVector ^ Fw; const FTransform C = Body->GetComponentTransform();
    const FVector Chin = C.InverseTransformPosition(BeardAt), Hang = C.InverseTransformVectorNoScale(BeardDir).GetSafeNormal(), Skull = Pose.Head[Bone[BHead]] + Pose.Turned[Bone[BHead]].RotateVector(FVector::UpVector * 9.f + Fw * 2.f);
    FVector Off = FVector::ZeroVector;
    for (int32 Pass = 0; Pass < 4; ++Pass)
    {
        FVector Push = FVector::ZeroVector; const auto Take = [&Push](const FVector& Q) { if (Q.SizeSquared() > Push.SizeSquared()) Push = Q; };
        for (int32 J = 0; J < 3; ++J)
        {
            const float R = J == 2 ? 4.5f : 5.f; const FVector P = Wrist + Off + Way * (8.f * J);
            for (const FTrunkRow& T : Trunk)
            {
                const int32 B = TrunkBone(T.Z); const FQuat& Q = Pose.Turned[B]; const FVector D = Q.UnrotateVector(P - Pose.Head[B]) + Pose.RestHead[B];
                if (FMath::Abs(D.Z - T.Z) > 4.5f) continue;
                const float X = float(D | Fw), Y = float(D | Rt), Ax = T.Front + R, Ay = T.Side + R, E = FMath::Sqrt(FMath::Square(X / Ax) + FMath::Square(Y / Ay));
                if (E < 1.f && X > -4.f) { const FVector N = (Fw * FMath::Max(X, 1.f) / (Ax * Ax) + Rt * Y / (Ay * Ay)).GetSafeNormal(); Take(Q.RotateVector(N) * ((1.f - E) * FMath::Min(Ax, Ay))); }
            }
            if (const FVector D = P - Skull; D.Size() < 10.5f + R) Take(D.GetSafeNormal() * (10.5f + R - D.Size()));
            if (!BeardAt.IsZero())
            {
                const float U = FMath::Clamp(float((P - Chin) | Hang), 0.f, 60.f), Rb = FMath::Lerp(8.5f, 6.f, U / 60.f) + R; FVector D = P - Chin - Hang * U;
                if (D.Size() < Rb) { FVector N = D + Out[S] * 1.5f + Fw; N = (N - Hang * (N | Hang)).GetSafeNormal(); Take(N * (Rb - D.Size())); }   // (to his own side of it, and before it)
            }
        }
        if (Push.SizeSquared() < .01f) break;
        Off += Push;
    }
    return Wrist + Off;
}

bool AFeyZephyros::ThrowsChuck()
{
    static const bool bLife = FCString::Strifind(FCommandLine::Get(), TEXT("ChuckFeyMapTest")) != nullptr;   // (function-local: see packaged static init)
    return !bLife;
}

void AFeyZephyros::BeginThrow(const FVector& WindowWorld)
{
    Hush(.15f); State = EState::Throw; StateClock = 0.f; ThrowWindow = WindowWorld; TalkClock = -1.f; bDriven = true; JawWidest = 0.f;
    Hover = HoverLegs = Grip = Overarm = Cock = Upright = 0.f; Stand = FVector::ZeroVector; FMemory::Memzero(Ch); FMemory::Memzero(ChV); LegOff[0] = LegOff[1] = FVector::ZeroVector;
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
    // By the recording (V, s into it): he turns to the voice at his elbow and bends (to 4.3), lays his hand under Chuck (to 6.2),
    // straightens with him on his palm, steps back from the desk and round into the room (to 9); speaks, SceneBeats; at "Now then!"
    // he has begun to rise, turning to the window; at "I shall fling you ONWARD!" he throws.
    const float V = ThrowClock - ACityThrow::Speech;
    auto Span = [](float X, float A, float B) { return Smooth01((X - A) / (B - A)); };
    const FTransform C = Body->GetComponentTransform();
    const FVector Up3 = FVector::UpVector, ToWin = (ThrowWindow - Feet).GetSafeNormal2D();
    // his stance
    const float WinYaw = float(ToWin.Rotation().Yaw), TalkYaw = WinYaw + 112.f, DeskYaw = float((ThrowFrom - Feet).Rotation().Yaw);
    if (V < 6.3f) Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, DeskYaw), -45.f * Dt, 45.f * Dt);
    else if (V < HoverFrom) { const float K = Span(V, 6.3f, 9.2f); Yaw = DeskYaw + FMath::FindDeltaAngleDegrees(DeskYaw, TalkYaw) * K; }
    else Yaw = TalkYaw - 112.f * Span(V, HoverFrom + .2f, HoverTo - .1f);
    const float Turning = V > 6.3f && V < 9.2f ? FMath::Sin(PI * (V - 6.3f) / 2.9f) : 0.f;
    const float Recoil = V > 59.3f ? 70.f * (1.f - FMath::Exp(-(V - 59.3f) * 2.6f)) : 0.f;   // thrown back by his own throw, with nothing under him
    Stand = -ToWin * (130.f * Span(V, 6.5f, 9.1f) + 70.f * Span(V, HoverFrom, HoverTo) + Recoil);
    HoverLegs = Span(V, HoverFrom, HoverFrom + 1.1f);
    Hover = HoverUp * Span(V, HoverFrom, HoverTo) + HoverLegs * (6.f * FMath::Sin(V * 1.9f) - .12f * Recoil);
    // the springs
    const FBeat* B = &SceneBeats[0]; for (const FBeat& X : SceneBeats) if (V >= X.V) B = &X;
    const float Goal[CChannels] = {B->Lean, 0.f, 0.f, B->Tilt, B->Nod, B->Turn, B->Brow, float(B->L.X), float(B->L.Y), float(B->L.Z), B->Palm, B->Fist, B->Point, float(B->R.X), float(B->R.Y), float(B->R.Z)};
    for (int32 I = 0; I < CChannels; ++I)
    {
        const float Soft = I == CLFist && B->Fist > .9f ? .07f : I >= CLx && I <= CLz ? .3f : .34f, W = 2.f / Soft, X = W * Dt, E = 1.f / (1.f + X + .48f * X * X + .235f * X * X * X);   // critically damped
        const float D = Ch[I] - Goal[I], Q = (ChV[I] + W * D) * Dt; ChV[I] = (ChV[I] - W * Q) * E; Ch[I] = Goal[I] + (D + Q) * E;
        if (V < 2.f && I >= CLx) { Ch[I] = Goal[I]; ChV[I] = 0.f; }
    }
    if (V < HoverFrom) { Ch[CLz] += 5.f * FMath::Sin(V * 1.3f) * Dt; Ch[CNod] += 14.f * Jaw * .1f * Dt; }   // (never quite still)
    FVector RightHand(Ch[CRx], Ch[CRy], Ch[CRz] + 3.f * FMath::Sin(V * 1.1f));
    LegOff[0] = FVector(0, 0, 26.f * Turning * FMath::Max(0.f, FMath::Sin((V - 6.3f) * 6.5f))); LegOff[1] = FVector(0, 0, 26.f * Turning * FMath::Max(0.f, -FMath::Sin((V - 6.3f) * 6.5f)));
    LegOff[0] += HoverLegs * FVector(-10.f, 0, 6.f * FMath::Sin(V * 1.4f)); LegOff[1] += HoverLegs * FVector(-35.f, 0, 15.f + 6.f * FMath::Sin(V * 1.4f + 1.2f));
    if (const float K = Span(V, 56.8f, 57.3f); K > 0.f)   // the throw's own curves
    {
        RightHand = FMath::Lerp(RightHand, KeyAt<FVector>(V, [](const FThrowKey& Y) { return Y.R; }), K);
        const FVector L = KeyAt<FVector>(V, [](const FThrowKey& Y) { return Y.L; }); Ch[CLx] = FMath::Lerp(Ch[CLx], float(L.X), K); Ch[CLy] = FMath::Lerp(Ch[CLy], float(L.Y), K); Ch[CLz] = FMath::Lerp(Ch[CLz], float(L.Z), K);
        Ch[CLean] = FMath::Lerp(Ch[CLean], KeyAt<float>(V, [](const FThrowKey& Y) { return Y.Lean; }), K); Ch[CTwist] = KeyAt<float>(V, [](const FThrowKey& Y) { return Y.Twist; }) * K; Ch[CHips] = KeyAt<float>(V, [](const FThrowKey& Y) { return Y.Hips; }) * K;
        LegOff[0] = FMath::Lerp(LegOff[0], KeyAt<FVector>(V, [](const FThrowKey& Y) { return Y.FootL; }), K); LegOff[1] = FMath::Lerp(LegOff[1], KeyAt<FVector>(V, [](const FThrowKey& Y) { return Y.FootR; }), K);
        Ch[CNod] = Ch[CTurn] = Ch[CTilt] = 0.f;
    }
    Grip = V < 59.3f ? Span(V, 56.75f, 57.55f) : 1.f - .85f * Span(V, 59.3f, 59.36f);
    Overarm = Span(V, 57.55f, 58.25f); Cock = V < 59.f ? .8f * Span(V, 58.f, 58.8f) : .8f * (1.f - Span(V, 59.05f, 59.32f));
    // the hand: under him on the desk, then his own place for it as he straightens
    const float Rise = Span(V, 6.2f, 8.4f);
    Kneel = V < 6.2f ? FMath::FInterpTo(Kneel, V > .3f ? (V < 3.9f ? .55f : 1.f) : 0.f, Dt, 1.9f) : FMath::Min(Kneel, 1.f - Rise);
    Upright = Rise; Reach = FMath::FInterpTo(Reach, V > 3.7f ? 1.f : 0.f, Dt, 2.6f);
    const FVector Under = ThrowFrom + (Feet - ThrowFrom).GetSafeNormal2D() * FMath::Lerp(110.f, 12.f, Span(V, 4.6f, 6.1f)) - Up3 * 6.f;
    SetActorLocationAndRotation(Feet + Stand + Up3 * Hover, FRotator(0.f, Yaw, 0.f));
    const FTransform Now = Body->GetComponentTransform(); const FVector Mine = (Fw * RightHand.X + (Up3 ^ Fw) * RightHand.Y + Up3 * RightHand.Z) / Scale;
    ReachGoal = FMath::Lerp(Now.InverseTransformPosition(Under), Mine, Rise);
    Excite = V > 3.f && V < 4.3f ? FMath::Sin(PI * (V - 3.f) / 1.3f) : 0.f;
    const APawn* Chuck = UGameplayStatics::GetPlayerPawn(this, 0); FVector P, N;
    const FVector AtChuck = V > 6.f && GetPalm(P, N) ? P + Up3 * 45.f : Chuck ? Chuck->GetActorLocation() + Up3 * 15.f : ThrowFrom;
    LookGoal = Now.InverseTransformPosition(FMath::Lerp(AtChuck, ThrowWindow, Span(V, 57.f, 57.8f))); if (V > 6.3f) LookAt = FMath::VInterpTo(LookAt, LookGoal, Dt, 6.f);
    if (ThrowClock > ACityThrow::Release + 2.5f)   // out of sight by now: back on his feet at his desk
    {
        State = EState::Return; StateClock = 0.f; bDriven = false; Upright = Hover = HoverLegs = Grip = Overarm = Cock = 0.f; FMemory::Memzero(Ch); LegOff[0] = LegOff[1] = FVector::ZeroVector; SetActorLocation(Feet);
        Hush(.1f);
    }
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
        // straight down, out in front of him as far as his chest and belly need (2026-12-31)
        const FVector Front = Body->GetComponentTransform().TransformVectorNoScale(Fw).GetSafeNormal2D();
        if (I == 0)
        {
            const FTransform C = Body->GetComponentTransform(); float Need = 7.f;
            for (const FTrunkRow& R : Trunk)
            {
                const int32 B = TrunkBone(R.Z); const FVector P = C.TransformPosition(Pose.Head[B] + Pose.Turned[B].RotateVector(FVector::UpVector * R.Z - Pose.RestHead[B])) - Pivot;
                const FVector A = C.TransformVectorNoScale(Pose.Turned[B].RotateVector(Fw)), S = C.TransformVectorNoScale(Pose.Turned[B].RotateVector(FVector::UpVector ^ Fw));   // (the oval's furthest out, however he is twisted)
                const float Dn = -float(P.Z) / Scale - R.Front * float(A.Z), Fr = float(P | Front) / Scale + FMath::Sqrt(FMath::Square(R.Front * float(A | Front)) + FMath::Square(R.Side * float(S | Front))); if (Dn > 13.f && Dn < 64.f) Need = FMath::Max(Need, FMath::RadiansToDegrees(FMath::Atan2(Fr + 1.4f, Dn)));
            }
            BeardOut = FMath::FInterpTo(BeardOut, FMath::Min(Need, 55.f), GetWorld()->GetDeltaSeconds(), Need > BeardOut ? 45.f : 5.f);
            // his right hand going by beneath him (laid down for Chuck, and up again) puts it aside
            const FVector Rtw = FVector::UpVector ^ Front, Dn0 = FVector(0, 0, -1) * FMath::Cos(FMath::DegreesToRadians(BeardOut)) + Front * FMath::Sin(FMath::DegreesToRadians(BeardOut)); float Aside = 0.f;
            if (State == EState::Throw) for (int32 J = 0; J < 3; ++J)
            {
                const FVector D = (C.TransformPosition(Pose.Head[Bone[BHandR]] + HandWay[1] * (8.f * J)) - Pivot) / Scale; const float U = float(D | Dn0), Fr = float((D - Dn0 * U) | Front), Sd = float(D | Rtw), R0 = FMath::Lerp(5.f, 2.f, FMath::Clamp(U / 60.f, 0.f, 1.f)) + 6.f;
                if (U > 8.f && U < 64.f && FMath::Abs(Fr) < R0 && FMath::Abs(Sd) < R0 + 12.f) { const float Half = FMath::Sqrt(R0 * R0 - Fr * Fr); if (Sd - Half < 0.f && Sd > -4.f) Aside = FMath::Min(Aside, -FMath::RadiansToDegrees(FMath::Atan2(Half - Sd, U))); }
            }
            BeardAside = FMath::FInterpTo(BeardAside, FMath::Max(Aside, -28.f), GetWorld()->GetDeltaSeconds(), 9.f);
        }
        const FVector Down = (FVector(0, 0, -1) * FMath::Cos(FMath::DegreesToRadians(BeardOut)) + Front * FMath::Sin(FMath::DegreesToRadians(BeardOut)) + (FVector::UpVector ^ Front) * FMath::Tan(FMath::DegreesToRadians(BeardAside))).GetSafeNormal();
        const FQuat Q = FQuat::FindBetweenNormals(Along, Down);
        FTransform T = Rigid;
        T.SetRotation(Q * Rigid.GetRotation());
        T.SetLocation(Pivot + Q.RotateVector(Rigid.GetLocation() - Pivot));
        G->SetWorldTransform(T);
        if (I == 0) { BeardHang = Q; BeardAt = Pivot; BeardDir = Down; BeardTilt = FMath::RadiansToDegrees(static_cast<float>(Q.GetAngle())); }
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
    // (2026-12-29) As he rises, cloud gathers under his feet and trails down from them.
    if (HoverLegs > .05f && bNear)
        for (CloudCarry += Dt * 42.f; CloudCarry >= 1.f && Puffs.Num() < MaxPuffs; CloudCarry -= 1.f)
        {
            FPuff P; P.bUnder = true; const float A = MistRand.FRand() * 2.f * PI, Q = 130.f * FMath::Sqrt(MistRand.FRand());
            P.L = GetActorLocation() + FVector(FMath::Cos(A) * Q, FMath::Sin(A) * Q, MistRand.FRandRange(-45.f, 25.f));
            P.V = FVector(-FMath::Sin(A) * 60.f + FMath::Cos(A) * 25.f, FMath::Cos(A) * 60.f + FMath::Sin(A) * 25.f, -MistRand.FRandRange(25.f, 90.f));
            P.Life = MistRand.FRandRange(1.8f, 3.f); P.Size0 = MistRand.FRandRange(120.f, 190.f); P.Size1 = P.Size0 * 1.8f; P.Frame = MistRand.FRand() * 64.f; P.Rate = 3.f; P.Spin = MistRand.FRand() * 2.f * PI; P.SpinRate = MistRand.FRandRange(-.3f, .3f);
            P.Peak = MistRand.FRandRange(.4f, .6f); Puffs.Add(P);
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
        const FVector At = P.bUnder ? P.L : P.bBeard && BeardAt != FVector::ZeroVector ? BeardAt + BeardHang.RotateVector(World(P.L) - BeardAt) : World(P.L);
        X[N] = Billboard(At, Eye, P.Spin, (P.bUnder ? 1.f : R) * FMath::Lerp(P.Size0, P.Size1, Smooth01(A * 1.2f)));
        const float Op = P.Peak * Smooth01(A / .2f) * (1.f - Smooth01((A - .45f) / .55f));
        const float Data[6] = {P.Frame, P.bBeard ? .3f : .6f, Op, .96f, .97f, 1.f};
        Mist->SetCustomData(N, MakeArrayView(Data, 6), false);
        if (!P.bUnder) (P.bBeard ? BeardPuffs : HairPuffs)++;
        ++N;
    }
    Mist->BatchUpdateInstancesTransforms(0, X, true, false, true);
    Mist->MarkRenderStateDirty();
    if (FMath::Fmod(Clock, 4.f) < Dt)
        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ZEPHYROS_MIST hair=%d beard=%d skull=%s first=%s eye_d=%.0f r=%.0f mat=%s instances=%d"), HairPuffs, BeardPuffs, *O.ToCompactString(),
            Puffs.Num() ? *World(Puffs[0].L).ToCompactString() : TEXT("-"), FVector::Dist(Eye, O), R, Mist->GetMaterial(0) ? *Mist->GetMaterial(0)->GetName() : TEXT("none"), Mist->GetInstanceCount());
}
