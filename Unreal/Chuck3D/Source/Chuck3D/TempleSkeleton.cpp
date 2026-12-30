#include "TempleSkeleton.h"
#include "ChuckCharacter.h"
#include "SkeletonClipData.h"
#include "TempleHero.h"
#include "TempleSanctumBattle.h"
#include "ChultTempleInterior.h"
#include "ChultTempleWind.h"
#include "PhlegethosSetting.h"
#include "PhlegethosCreatures.h"
#include "FeywildSetting.h"
#include "FeyLife.h"
#include "DesertSetting.h"
#include "ChuckFlames.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    TArray<TWeakObjectPtr<ATempleSkeleton>> SkeletonRegistry;

    // Each attack: its clip's rate, the strike (clip seconds, SkeletonClipData), how far round to
    // the left its striking end is at the strike, the reach it is chosen for (centre to centre, cm),
    // and the window round the strike (clip seconds) in which a touch counts.
    struct FAttackSpec { FName Clip; float Rate, Strike, Aim, Before, After; const TCHAR* Tip; const TCHAR* TipParent; float TipAhead; int32 Damage; };
    const FAttackSpec& Spec(ATempleSkeleton::EAttack Attack)
    {
        static const FAttackSpec Specs[] = {
            {TEXT("Kick"), 1.f, SkeletonClipData::KickStrike, SkeletonClipData::KickAim, .14f, .16f, TEXT("ball_r"), TEXT("foot_r"), 7.f, ATempleSkeleton::KickDamage},
            {TEXT("Grab"), 1.25f, SkeletonClipData::GrabStrike, SkeletonClipData::GrabAim, .2f, .35f, TEXT("middle_03_r"), TEXT("middle_02_r"), 2.f, ATempleSkeleton::GrabDamage},
            {TEXT("Swat"), 1.3f, SkeletonClipData::SwatStrike, SkeletonClipData::SwatAim, .25f, .12f, TEXT("middle_03_l"), TEXT("middle_02_l"), 2.f, ATempleSkeleton::SwatDamage},
            // The sanctum's blow at a hero: a fist driven out at chest height (CMU 02_05).
            {TEXT("Strike"), 1.f, SkeletonClipData::StrikeStrike, SkeletonClipData::StrikeAim, .1f, .12f, TEXT("middle_03_r"), TEXT("middle_02_r"), 2.f, 1},
            // The Pit Fiend's mace (2026-11-16): over the idle, the arm and body driven by TickSmash; the strike at 1.32 s.
            {TEXT("Idle"), 1.f, 1.32f, 0.f, .04f, .1f, TEXT("hand_r"), TEXT("lowerarm_r"), 0.f, ATempleSkeleton::FiendBlow},
            // Its fire hurled at a hero (the trio's battle, 2026-11-16): over the idle, the left arm and body driven by TickHurl.
            {TEXT("Idle"), 1.f, .98f, 0.f, .04f, .1f, TEXT("hand_l"), TEXT("lowerarm_l"), 0.f, 1},
            // Its leap, its mace's sweep, its wings' buffet (the trio's battle, 2026-11-17): over the idle, driven by FortressFiend.cpp.
            {TEXT("Idle"), 1.f, 1.f, 0.f, .04f, .1f, TEXT("hand_r"), TEXT("lowerarm_r"), 0.f, ATempleSkeleton::FiendBlow},
            {TEXT("Idle"), 1.f, 1.12f, 0.f, .04f, .1f, TEXT("hand_r"), TEXT("lowerarm_r"), 0.f, ATempleSkeleton::FiendBlow},
            {TEXT("Idle"), 1.f, 1.4f, 0.f, .04f, .1f, TEXT("hand_r"), TEXT("lowerarm_r"), 0.f, 1},
            // The orcs' axe or club brought down in both fists (2026-12-30): over the idle, driven by TickCleave (OrcStrike.cpp).
            {TEXT("Idle"), 1.f, 1.13f, 0.f, .04f, .1f, TEXT("hand_r"), TEXT("lowerarm_r"), 0.f, ATempleSkeleton::CleaveDamage}};
        return Specs[FMath::Clamp(static_cast<int32>(Attack), 0, 9)];
    }

    // Spawned in play and in its own test only: the other automated runs keep the worlds their checks were written against.
    bool Suppressed()
    {
        const TCHAR* Cmd = FCommandLine::Get();
        if (FParse::Param(Cmd, TEXT("ChuckSkeletonTest")) || FParse::Param(Cmd, TEXT("ChuckSkeletonCapture"))) return false;
        TArray<FString> Words; FString(Cmd).ParseIntoArrayWS(Words);
        for (const FString& Word : Words)
            if (Word.StartsWith(TEXT("-Chuck")) && (Word.Contains(TEXT("Test")) || Word.Contains(TEXT("Capture")) || Word.Contains(TEXT("Review")))) return true;
        return false;
    }

    FTransform RefComponentSpace(const FReferenceSkeleton& Ref, int32 Index)
    {
        FTransform T = Ref.GetRefBonePose()[Index];
        for (int32 P = Ref.GetParentIndex(Index); P != INDEX_NONE; P = Ref.GetParentIndex(P)) T = T * Ref.GetRefBonePose()[P];
        return T;
    }
}

const TArray<TWeakObjectPtr<ATempleSkeleton>>& ATempleSkeleton::All() { return SkeletonRegistry; }

ATempleSkeleton::ATempleSkeleton()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(Radius, HalfHeight);
    auto* Move = GetCharacterMovement();
    Move->bRunPhysicsWithNoController = true;   // driven by its own Tick, no AI controller
    Move->MaxWalkSpeed = ChaseSpeed;
    Move->MaxAcceleration = 600;
    Move->BrakingDecelerationWalking = 900;
    Move->MaxStepHeight = 30;
    bUseControllerRotationYaw = false;
    GetMesh()->SetRelativeLocation(FVector(0, 0, -HalfHeight));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetAnimInstanceClass(USkeletonAnimInstance::StaticClass());
    GetMesh()->SetLightingChannels(false, true, false);   // the interior's torches light channel 1 only
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/Characters/Skeleton/SK_TempleSkeleton.SK_TempleSkeleton"));
    GetMesh()->SetSkinnedAssetAndUpdate(Body.Object);
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_Idle.AS_Skeleton_Idle"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_Walk.AS_Skeleton_Walk"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Kick(TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_Kick.AS_Skeleton_Kick"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Grab(TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_Grab.AS_Skeleton_Grab"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Swat(TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_Swat.AS_Skeleton_Swat"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Rise(TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_Rise.AS_Skeleton_Rise"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Collapse(TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_Collapse.AS_Skeleton_Collapse"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Strike(TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_Strike.AS_Skeleton_Strike"));
    Clips.Add(TEXT("Strike"), Strike.Object);
    static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkK(TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_WalkKnight.AS_Skeleton_WalkKnight"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> IdleK(TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_IdleKnight.AS_Skeleton_IdleKnight"));
    KnightWalk = WalkK.Object; KnightIdle = IdleK.Object;
    static ConstructorHelpers::FObjectFinder<UAnimSequence> RunO(TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_RunOrc.AS_Skeleton_RunOrc"));
    OrcRun = RunO.Object;
    static ConstructorHelpers::FObjectFinder<UAnimSequence> ThrowClip(TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_Throw.AS_Skeleton_Throw"));
    Clips.Add(TEXT("Throw"), ThrowClip.Object);
    Clips.Add(TEXT("Idle"), Idle.Object); Clips.Add(TEXT("Walk"), Walk.Object); Clips.Add(TEXT("Kick"), Kick.Object);
    Clips.Add(TEXT("Grab"), Grab.Object); Clips.Add(TEXT("Swat"), Swat.Object); Clips.Add(TEXT("Rise"), Rise.Object); Clips.Add(TEXT("Collapse"), Collapse.Object);
}

bool ATempleSkeleton::bDesertCalm = false;

ATempleSkeleton* ATempleSkeleton::SpawnAt(UWorld* World, const FTempleSkeletonPost& InPost)
{
    if (!World) return nullptr;
    FActorSpawnParameters Params; Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    Params.bDeferConstruction = true;
    const float Hh = HalfHeight * (InPost.Kind == 2 ? FiendScale : InPost.Kind == 1 ? LemureScale : (InPost.Kind == 3 || InPost.Kind == 6) ? RedcapScale : InPost.Kind == 4 ? OrcScale : 1.f);
    auto* S = World->SpawnActor<ATempleSkeleton>(InPost.Feet + FVector(0, 0, Hh + 2), FRotator(0, InPost.Yaw, 0), Params);
    if (!S) return nullptr;
    S->Post = InPost;
    S->Random.Initialize(static_cast<int32>(InPost.Feet.X * 7 + InPost.Feet.Y * 13));
    UGameplayStatics::FinishSpawningActor(S, FTransform(FRotator(0, InPost.Yaw, 0), InPost.Feet + FVector(0, 0, Hh + 2)));
    return S;
}

void SpawnTempleSkeletons(UWorld* World)
{
    if (!World || Suppressed()) return;
    for (TActorIterator<ATempleSkeleton> It(World); It; ++It) return;   // once
    TArray<FTempleSkeletonPost> Posts; ChultTempleSkeletonPosts(Posts);
    int32 Spawned = 0, Lying = 0;
    for (const FTempleSkeletonPost& P : Posts) if (ATempleSkeleton::SpawnAt(World, P)) { ++Spawned; Lying += P.bDormant; }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TEMPLE_SKELETONS spawned=%d of=%d lying=%d"), Spawned, Posts.Num(), Lying);
}

void ATempleSkeleton::BeginPlay()
{
    Super::BeginPlay();
    SkeletonRegistry.Add(this);
    if (Post.Kind)
    {
        // (2026-11-16) A lemure or the Pit Fiend: its own body on this rig (Tools/build_phleg_creatures.py), its own size,
        // lit by Phlegethos's light (channel 1 is the temple's torches).
        const TCHAR* Path = IsFiend() ? TEXT("/Game/Art/Phlegethos/Creatures/SK_PitFiend.SK_PitFiend") : IsRedcap() ? TEXT("/Game/Art/Feywild/Creatures/SK_Redcap.SK_Redcap") : IsOrc() ? (Post.bAxe ? TEXT("/Game/Art/Desert/Creatures/SK_OrcAxe.SK_OrcAxe") : TEXT("/Game/Art/Desert/Creatures/SK_Orc.SK_Orc")) : IsKnight() ? TEXT("/Game/Art/Desert/Creatures/SK_Knight.SK_Knight") : Post.Kind == 5 ? nullptr : TEXT("/Game/Art/Phlegethos/Creatures/SK_Lemure.SK_Lemure");
        if (USkeletalMesh* Body = Path ? LoadObject<USkeletalMesh>(nullptr, Path) : nullptr) GetMesh()->SetSkinnedAssetAndUpdate(Body);
        GetMesh()->SetLightingChannels(true, false, false);
        SetActorScale3D(FVector(KindScale()));
        GetCharacterMovement()->MaxStepHeight = IsFiend() ? 70.f : 30.f;
        if (IsFiend()) GetCharacterMovement()->SetWalkableFloorAngle(58.f);   // (the wastes' broken ground)
        // The mace's head in the right hand's space. Tools/build_phleg_creatures.py gives it as an affine combination of
        // four joints in the rest pose (creatures.json "mace_head"), true whatever the import's axes and units.
        const USkeletalMesh* M = Cast<USkeletalMesh>(GetMesh()->GetSkinnedAsset());
        if (IsFiend() && M)
        {
            const FReferenceSkeleton& Ref = M->GetRefSkeleton();
            struct FW { const TCHAR* Bone; double W; };
            const FW Head[] = {{TEXT("hand_r"), -3.71716}, {TEXT("upperarm_r"), 8.6268}, {TEXT("pelvis"), -7.10341}, {TEXT("ball_r"), 3.19378}};
            FVector P(0); double Sum = 0; bool bAll = true;
            for (const FW& H : Head)
            {
                const int32 I = Ref.FindBoneIndex(H.Bone);
                if (I == INDEX_NONE) { bAll = false; break; }
                P += RefComponentSpace(Ref, I).GetLocation() * H.W; Sum += H.W;
            }
            MaceBone = Ref.FindBoneIndex(TEXT("hand_r"));
            if (bAll && MaceBone != INDEX_NONE)
            {
                MaceLocal = RefComponentSpace(Ref, MaceBone).InverseTransformPosition(P / Sum);
                MaceLen = static_cast<float>(FVector::Dist(P / Sum, RefComponentSpace(Ref, MaceBone).GetLocation()));
                // (2026-11-17, the user could not see its fire: at 34 x 70 cm from 14 cm over the head's middle it burned inside
                // the iron, 70 cm across at its scale. Now as wide as the head, taller, from its crown, and a second tongue.)
                if (AChuckFlames* Fire = AChuckFlames::Get(GetWorld())) { MaceFlame = Fire->AddMoving(this, GetActorLocation(), 78.f, 165.f); MaceFlame2 = Fire->AddMoving(this, GetActorLocation(), 52.f, 120.f); }
                MaceLight = NewObject<UPointLightComponent>(this, TEXT("MaceLight"));
                MaceLight->SetupAttachment(RootComponent);
                MaceLight->SetLightColor(FLinearColor(1.f, .45f, .12f));
                MaceLight->SetIntensity(700.f);
                MaceLight->SetAttenuationRadius(1100.f);
                MaceLight->SetSourceRadius(20.f);
                MaceLight->SetCastShadows(false);
                MaceLight->SetLightingChannels(true, false, false);
                MaceLight->RegisterComponent();
                // (2026-11-16, the user could not find it: dark crimson in the dark wastes it did not read. A warm fill from
                // in front and above it, as if from the burning ground, moving with it.)
                FillLight = NewObject<UPointLightComponent>(this, TEXT("FiendFill"));
                FillLight->SetupAttachment(RootComponent);
                FillLight->SetRelativeLocation(FVector(140.f, 0.f, 110.f));   // (x2.4: 3.4 m ahead, 2.6 m up)
                FillLight->SetLightColor(FLinearColor(1.f, .52f, .32f));
                FillLight->SetIntensity(1100.f);
                FillLight->SetAttenuationRadius(1000.f);
                FillLight->SetSourceRadius(80.f);
                FillLight->SetCastShadows(false);
                FillLight->SetLightingChannels(true, false, false);
                FillLight->RegisterComponent();
                UE_LOG(LogTemp, Display, TEXT("CHUCK_PHLEG_FIEND_MACE local=(%.1f,%.1f,%.1f)"), MaceLocal.X, MaceLocal.Y, MaceLocal.Z);
            }
        }
    }
    // The mesh's facing (toes ahead of ankles in its rest pose) turned onto the actor's.
    if (const USkeletalMesh* M = Cast<USkeletalMesh>(GetMesh()->GetSkinnedAsset()))
    {
        const FReferenceSkeleton& Ref = M->GetRefSkeleton();
        const int32 BL = Ref.FindBoneIndex(TEXT("ball_l")), BR = Ref.FindBoneIndex(TEXT("ball_r")), FL = Ref.FindBoneIndex(TEXT("foot_l")), FR = Ref.FindBoneIndex(TEXT("foot_r"));
        if (BL != INDEX_NONE && BR != INDEX_NONE && FL != INDEX_NONE && FR != INDEX_NONE)
        {
            FVector F = (RefComponentSpace(Ref, BL).GetLocation() + RefComponentSpace(Ref, BR).GetLocation() - RefComponentSpace(Ref, FL).GetLocation() - RefComponentSpace(Ref, FR).GetLocation());
            F.Z = 0; BodyForward = F.GetSafeNormal();
            GetMesh()->SetRelativeRotation(FRotator(0, -BodyForward.Rotation().Yaw, 0));
        }
    }
    if (IsKnight() || IsOrc())   // (2026-12-30: an orc's axe or club lies in the same fist, its head 57 cm along)
        if (const USkeletalMesh* M = Cast<USkeletalMesh>(GetMesh()->GetSkinnedAsset()))   // (2026-12-27) where the sword is in his right hand: as the fiend's mace, from four joints (creatures.json)
        {
            const FReferenceSkeleton& Ref = M->GetRefSkeleton(); static const TCHAR* Joints[] = {TEXT("hand_r"), TEXT("upperarm_r"), TEXT("pelvis"), TEXT("ball_r")};
            const double Wg[] = {0.91739, 0.16948, -0.20989, 0.12303}, Wt[] = {-9.97797, 15.61686, -12.51713, 7.87824}; FVector G(0), Tp(0); double Sg = 0, St = 0; bool bAll = true;
            for (int32 I = 0; I < 4; ++I) { const int32 J = Ref.FindBoneIndex(Joints[I]); if (J == INDEX_NONE) { bAll = false; break; } const FVector P = RefComponentSpace(Ref, J).GetLocation(); G += P * Wg[I]; Tp += P * Wt[I]; Sg += Wg[I]; St += Wt[I]; }
            const int32 C = Ref.FindBoneIndex(TEXT("spine_03"));
            if (bAll && C != INDEX_NONE) { SwordBone = Ref.FindBoneIndex(TEXT("hand_r")); const FTransform X = RefComponentSpace(Ref, SwordBone); GripLocal = X.InverseTransformPosition(G / Sg); TipLocal = X.InverseTransformPosition(IsOrc() ? G / Sg + (Tp / St - G / Sg).GetSafeNormal() * 57. : Tp / St); ChestRest = RefComponentSpace(Ref, C).GetLocation(); }
            UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_KNIGHT_SWORD bone=%d length=%.1f"), SwordBone, FVector::Dist(G / Sg, Tp / St));
        }
    if (IsKnight())   // (2026-12-23) the city people's walk (CMU 16_15) and stand, not the skeletons' stiff ones
    {
        if (KnightWalk) { Clips.Add(TEXT("Walk"), KnightWalk); WalkStride = SkeletonClipData::WalkKnightSpeed * SkeletonClipData::WalkKnightLength; }
        if (KnightIdle) Clips.Add(TEXT("Idle"), KnightIdle);
        if (const USkeletalMesh* M = Cast<USkeletalMesh>(GetMesh()->GetSkinnedAsset()))
        {
            const FReferenceSkeleton& Ref = M->GetRefSkeleton(); FQuat Toe[2]; float Sole[2] = {0.f, 0.f}; bool bAll = true;
            for (int32 I = 0; I < 2; ++I)
            {
                const int32 F = Ref.FindBoneIndex(I ? TEXT("foot_r") : TEXT("foot_l")), B = Ref.FindBoneIndex(I ? TEXT("ball_r") : TEXT("ball_l"));
                if (F == INDEX_NONE || B == INDEX_NONE) { bAll = false; break; }
                const FTransform TF = RefComponentSpace(Ref, F), TB = RefComponentSpace(Ref, B); const FVector D = TB.GetLocation() - TF.GetLocation();
                Toe[I] = TF.GetRotation().Inverse() * TB.GetRotation(); Sole[I] = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(D.Z, D.Size2D())));
            }
            if (bAll) Animator.SetShod(Toe, Sole);
        }
    }
    if (IsHorde() && OrcRun) { Clips.Add(TEXT("Walk"), OrcRun); WalkStride = SkeletonClipData::RunOrcSpeed * SkeletonClipData::RunOrcLength; }   // (2026-12-25: they charge)
    MeshHome = GetMesh()->GetRelativeLocation();
    Animator.Init(GetMesh(), Clips, WalkStride * KindScale(), BodyForward);
    auto Load = [](TArray<USoundBase*>& Set, const TCHAR* Stem, int32 Count)
    {
        for (int32 I = 0; I < Count; ++I)
            if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s_%02d.%s_%02d"), Stem, I, Stem, I))) Set.Add(S);
    };
    if (IsLemure())
    {
        // (wet groans, no rattle of bone; its feet make no sound)
        Load(RattleSounds, TEXT("SFX_ZombieRasp"), 3); Load(SwingSounds, TEXT("SFX_ZombieSwing"), 2); Load(HitSounds, TEXT("SFX_ZombieClawHit"), 3);
        Load(CollapseSounds, TEXT("SFX_ZombieDeath"), 1); Load(RiseSounds, TEXT("SFX_ZombieRasp"), 3); PitchScale = .78f;
    }
    else if (IsFiend())
    {
        // (heavy treads, a growl; a roar when it sees him; a scratch is a dull thud against it)
        Load(StepSounds, TEXT("SFX_TRexStep"), 3); Load(RattleSounds, TEXT("SFX_BeholderGrowl"), 3); Load(SwingSounds, TEXT("SFX_ZombieSwing"), 2);
        Load(HitSounds, TEXT("SFX_FallThud"), 1); Load(RoarSounds, TEXT("SFX_TRexRoar"), 2); PitchScale = .72f;
    }
    else if (IsOrc())
    {
        // (2026-12-16) a growl when it sees him (the beholder's, pitched up to a man's chest), a club's swing, a grunt as it falls
        Load(StepSounds, TEXT("SFX_SkeletonStep"), 4); Load(RattleSounds, TEXT("SFX_BeholderGrowl"), 3); Load(SwingSounds, TEXT("SFX_ZombieSwing"), 2);
        Load(HitSounds, TEXT("SFX_ZombieClawHit"), 3); Load(CollapseSounds, TEXT("SFX_ZombieDeath"), 1); Load(RiseSounds, TEXT("SFX_BeholderGrowl"), 3); PitchScale = 1.3f;
    }
    else if (IsKnight())
    {
        // (2026-12-23, the user: "better sound for them") recorded boots and harness, steel drawn as he comes, a blade's swing, a
        // scratch skidding off plate (Tools/build_knight_sfx.py, CC0); it never falls
        Load(StepSounds, TEXT("SFX_KnightStep"), 10); Load(RattleSounds, TEXT("SFX_KnightAlert"), 3); Load(SwingSounds, TEXT("SFX_KnightSwing"), 5);
        Load(HitSounds, TEXT("SFX_KnightSkid"), 5); Load(CollapseSounds, TEXT("SFX_KnightAlert"), 1); Load(RiseSounds, TEXT("SFX_KnightAlert"), 1);
    }
    else if (IsRedcap())
    {
        // (iron boots heard before it is seen; a snarl when it sees him; the sickle's swish)
        Load(StepSounds, TEXT("SFX_HeroArmourStep"), 3); Load(RattleSounds, TEXT("SFX_FeyRedcapCackle"), 2); Load(SwingSounds, TEXT("SFX_SwordSwish"), 1);   // (2026-11-22: a cackle, CC0)
        Load(HitSounds, TEXT("SFX_ZombieClawHit"), 3); Load(CollapseSounds, TEXT("SFX_RatDeath"), 1); Load(RiseSounds, TEXT("SFX_FeyRedcapCackle"), 2); PitchScale = .8f;
    }
    else
    {
        Load(StepSounds, TEXT("SFX_SkeletonStep"), 4); Load(RattleSounds, TEXT("SFX_SkeletonRattle"), 2); Load(SwingSounds, TEXT("SFX_SkeletonSwing"), 3);
        Load(HitSounds, TEXT("SFX_SkeletonHit"), 3); Load(CollapseSounds, TEXT("SFX_SkeletonCollapse"), 2); Load(RiseSounds, TEXT("SFX_SkeletonRise"), 2);
    }
    // Heard within the room, not through the masonry from the halls above (as the traps).
    Attenuation = NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bAttenuate = true;
    Attenuation->Attenuation.bSpatialize = true;
    Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Attenuation->Attenuation.AttenuationShapeExtents = FVector(220.f, 0.f, 0.f);
    Attenuation->Attenuation.FalloffDistance = IsFiend() ? 6000.f : IsRedcap() || IsDesert() ? 2800.f : 1800.f;
    ResetToPost();
    int32 Loaded = 0;
    for (const auto& Clip : Clips) Loaded += Clip.Value != nullptr;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TEMPLE_SKELETON_SPAWN space=%s dormant=%d clips=%d mesh=%d sounds=%d forward=%s"), Post.Space, Post.bDormant ? 1 : 0, Loaded,
        GetMesh()->GetSkinnedAsset() != nullptr,
        StepSounds.Num() + RattleSounds.Num() + SwingSounds.Num() + HitSounds.Num() + CollapseSounds.Num() + RiseSounds.Num(), *BodyForward.ToString());
}

void ATempleSkeleton::EndPlay(const EEndPlayReason::Type Reason)
{
    if (bCarrying) ThrowChuck(Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)), 60.f);
    SkeletonRegistry.RemoveAll([this](const TWeakObjectPtr<ATempleSkeleton>& S) { return !S.IsValid() || S.Get() == this; });
    Super::EndPlay(Reason);
}

int32 ATempleSkeleton::GetAnimEvaluations() const
{
    auto* Anim = Cast<USkeletonAnimInstance>(GetMesh()->GetAnimInstance());
    return Anim ? Anim->GetEvaluations() : 0;
}

const TCHAR* ATempleSkeleton::AttackName(EAttack A)
{
    switch (A) { case EAttack::Kick: return TEXT("Kick"); case EAttack::Grab: return TEXT("Grab"); case EAttack::Swat: return TEXT("Swat"); case EAttack::Strike: return TEXT("Strike"); case EAttack::Smash: return TEXT("Smash"); case EAttack::Hurl: return TEXT("Hurl");
        case EAttack::Leap: return TEXT("Leap"); case EAttack::Sweep: return TEXT("Sweep"); case EAttack::Buffet: return TEXT("Buffet"); case EAttack::Cleave: return TEXT("Cleave"); default: return TEXT("None"); }
}

const TCHAR* ATempleSkeleton::GetStateName() const
{
    static const TCHAR* Names[] = {TEXT("Dormant"), TEXT("Rise"), TEXT("Guard"), TEXT("Chase"), TEXT("Attack"), TEXT("Recover"), TEXT("Return"), TEXT("Settle"), TEXT("Dead")};
    return Names[static_cast<int32>(State)];
}

void ATempleSkeleton::SetState(EState To)
{
    const EState From = State;
    State = To; StateTime = 0;
    UE_LOG(LogTemp, Verbose, TEXT("CHUCK_TEMPLE_SKELETON_STATE from=%d to=%s"), static_cast<int32>(From), GetStateName());
    switch (To)
    {
    case EState::Dormant: Animator.Play(TEXT("Rise"), false, 0.f, true, .35f); Animator.SetJaw(0); Animator.SetLook(0, 0); break;
    case EState::Rise: ++Rises; Animator.Play(TEXT("Rise"), false, RiseRate, false, 0.f);   // from where it lies (or from part way down)
        Sound(RiseSounds, .9f); break;
    case EState::Settle: ++Settles; Animator.Play(TEXT("Rise"), false, SettleRate, true, .4f); Sound(RiseSounds, .7f); break;
    case EState::Chase:
        if (From == EState::Guard || From == EState::Rise || (Post.Kind && From == EState::Return)) ++Notices;
        // The Pit Fiend roars when it sees him, and stands a moment before it comes (his warning).
        if (IsFiend() && (From == EState::Guard || From == EState::Return)) { bRoaring = true; Sound(RoarSounds, 1.f); }
        else if (From == EState::Guard || From == EState::Rise) Sound(RattleSounds, .8f);
        break;
    default: break;
    }
}

void ATempleSkeleton::Sound(const TArray<USoundBase*>& Set, float Volume)
{
    if (!Set.Num()) return;
    // Heard only by a rat inside the temple with it (user 2026-11-12: heard from the skull path).
    if (!Post.Kind && !ChultTempleSoundAudible(GetWorld(), GetActorLocation())) return;
    UGameplayStatics::PlaySoundAtLocation(this, Set[Random.RandRange(0, Set.Num() - 1)], GetActorLocation(), Volume, Random.FRandRange(.92f, 1.08f) * PitchScale, 0.f, Attenuation);
    ++SoundsPlayed;
}

float ATempleSkeleton::FeetZ() const { return static_cast<float>(GetActorLocation().Z) - HalfHeightNow(); }

FVector ATempleSkeleton::FrameOf(const FVector& World) const { return IsDesert() ? DesertLocal(World) : IsRedcap() ? FeyLocal(World) : Post.Kind ? PhlegLocal(World) : ChultTempleInteriorFrameOf(World); }
FVector ATempleSkeleton::WorldOf(const FVector& Frame) const { return IsDesert() ? DesertWorld(Frame) : IsRedcap() ? FeyWorld(Frame) : Post.Kind ? PhlegWorld(Frame) : ChultTempleInteriorWorldOf(Frame); }

void ATempleSkeleton::Face(const FVector& Dir, float DegPerSecond, float DeltaSeconds)
{
    if (Dir.IsNearlyZero()) return;
    SetActorRotation(FRotator(0, FMath::FixedTurn(GetActorRotation().Yaw, Dir.Rotation().Yaw, DegPerSecond * DeltaSeconds), 0));
}

bool ATempleSkeleton::InLeash(const FVector& World, float Margin) const
{
    const FVector F = FrameOf(World);
    return F.X >= Post.Leash.Min.X - Margin && F.X <= Post.Leash.Max.X + Margin && F.Y >= Post.Leash.Min.Y - Margin && F.Y <= Post.Leash.Max.Y + Margin;
}

FVector ATempleSkeleton::ClampToLeash(const FVector& World) const
{
    const FVector F = FrameOf(World);
    const FVector C(FMath::Clamp(F.X, Post.Leash.Min.X, Post.Leash.Max.X), FMath::Clamp(F.Y, Post.Leash.Min.Y, Post.Leash.Max.Y), F.Z);
    return WorldOf(C);
}

bool ATempleSkeleton::CanReach(const AChuckCharacter* Chuck) const
{
    if (!Chuck || Chuck->IsAstral() || Chuck->IsSwinging() || Chuck->IsSwingLeaping()) return false;
    if (Chuck->IsDowned() && Chuck->GetDownedBy() != this) return false;   // (on his back under another's sword)
    const float ChuckFeet = static_cast<float>(Chuck->GetActorLocation().Z) - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    // (the Pit Fiend's feet on the wastes' rough ground: a little more give)
    return FMath::Abs(ChuckFeet - FeetZ()) < 45.f + 30.f * (KindScale() - 1.f) * (KindScale() > 1.f) && InLeash(Chuck->GetActorLocation(), 70.f);
}

bool ATempleSkeleton::Sees(const AChuckCharacter* Chuck) const
{
    const FVector Eye = GetMesh()->GetBoneLocation(TEXT("head")) + FVector(0, 0, 8);
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SkeletonSight), false, this);
    Q.AddIgnoredActor(Chuck);
    for (const TWeakObjectPtr<ATempleSkeleton>& S : SkeletonRegistry) if (S.IsValid()) Q.AddIgnoredActor(S.Get());
    return !GetWorld()->LineTraceSingleByChannel(Hit, Eye, Chuck->GetActorLocation() + FVector(0, 0, 10), ECC_Visibility, Q);
}

FVector ATempleSkeleton::Steer(const FVector& Want, const AActor* Ignore) const
{
    // Round piers, jars and fallen drums: the first clear heading near the one wanted.
    const FVector Dir = Want.GetSafeNormal2D();
    if (Dir.IsNearlyZero()) return Dir;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SkeletonSteer), false, this);
    if (Ignore) Q.AddIgnoredActor(Ignore);
    for (const TWeakObjectPtr<ATempleSkeleton>& S : SkeletonRegistry) if (S.IsValid()) Q.AddIgnoredActor(S.Get());
    const FVector From = GetActorLocation() + FVector(0, 0, -20);
    const float Look = FMath::Min(120.f * KindScale(), static_cast<float>(Want.Size2D()));
    for (const float Turn : {0.f, 30.f, -30.f, 60.f, -60.f, 95.f, -95.f})
    {
        const FVector Try = Dir.RotateAngleAxis(Turn, FVector::UpVector);
        // The sanctum's broken floor: a heading that walks it into a hole is not clear.
        if (Battle.IsValid())
        {
            bool bHole = false;
            for (const float Ahead : {35.f, 80.f})
                bHole |= Battle->HoleAt(GetActorLocation() + Try * FMath::Min(Ahead * KindScale(), Look + 30.f), RadiusNow() + 8.f);
            if (bHole) continue;
        }
        FHitResult Hit;
        if (!GetWorld()->SweepSingleByChannel(Hit, From, From + Try * Look, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(RadiusNow() - 4.f), Q)
            || Hit.ImpactNormal.Z > .7f) return Try;
    }
    return Dir;
}

FVector ATempleSkeleton::StrikingTip(EAttack A) const
{
    if (A == EAttack::Smash) return GetMaceHead();
    const FAttackSpec& S = Spec(A);
    const FVector Tip = GetMesh()->GetBoneLocation(S.Tip), Parent = GetMesh()->GetBoneLocation(S.TipParent);
    return Tip + (Tip - Parent).GetSafeNormal() * S.TipAhead;
}

void ATempleSkeleton::SetFeyFill(float Candelas)
{
    if (!IsRedcap()) return;
    GetMesh()->SetLightingChannels(true, false, true);
    if (!FillLight)
    {
        FillLight = NewObject<UPointLightComponent>(this, TEXT("RedcapFill"));
        FillLight->SetupAttachment(RootComponent);
        FillLight->SetRelativeLocation(FVector(160.f, 30.f, 120.f));   // (in its own scale: about 1 m ahead, a little above its head)
        FillLight->SetLightColor(FLinearColor(1.f, .78f, .62f));   // (2026-11-25, the user: less whitewashed: warm, and diffuse only, so no white sheen over the cap and clothes)
        FillLight->SpecularScale = 0.f;
        FillLight->SetIntensityUnits(ELightUnits::Candelas);
        FillLight->SetAttenuationRadius(500.f);
        FillLight->SetSourceRadius(40.f);
        FillLight->SetCastShadows(false);
        FillLight->SetLightingChannels(false, false, true);
        FillLight->RegisterComponent();
    }
    FillLight->SetIntensity(Candelas);
}

void ATempleSkeleton::ResetToPost()
{
    SetActorLocation(Post.Feet + FVector(0, 0, HalfHeightNow() + 2), false, nullptr, ETeleportType::TeleportPhysics);
    GetMesh()->SetRelativeScale3D(FVector(1.f)); MeltT = 0.f; RouteAt = 0; bRoaring = false;
    SetActorRotation(FRotator(0, Post.Yaw, 0));
    auto* Move = GetCharacterMovement();
    Move->StopMovementImmediately();
    Move->SetMovementMode(MOVE_Walking);
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    bFinishing = false; FinishPhase = 0; HitsTaken = 0; Lost = 0; OutOfReach = 0; AttackReadyAt = 0; Attack = EAttack::None; Forced = EAttack::None; LastStrikeGap = 1e9f;
    LastLocation = GetActorLocation();
    if (Post.bDormant) SetState(EState::Dormant);
    else { SetState(EState::Guard); Animator.Play(TEXT("Idle"), true, 1.f, true, 0.f); }
}

void ATempleSkeleton::StartAttack(EAttack Kind)
{
    Attack = Kind; LastAttack = Kind; bStruck = false; bSwung = false; LastStrikeGap = 1e9f;
    Fm.bSmashInit = false; Fm.bImpact = false; bCleaveOn = false;
    ++Attacks[static_cast<int32>(Kind)];
    const FAttackSpec& S = Spec(Kind);
    Animator.Play(S.Clip, false, S.Rate, true, .18f);
    GetCharacterMovement()->StopMovementImmediately();
    Sound(RattleSounds, .65f);   // the teeth chatter: the tell
    SetState(EState::Attack);
}

void ATempleSkeleton::TakeSlash(const FVector& Swing)
{
    if (State == EState::Dead) return;
    // (The Pit Fiend: a scratch at its shin is nothing to it.)
    if (IsFiend()) { Sound(HitSounds, .35f); UE_LOG(LogTemp, Display, TEXT("CHUCK_PHLEG_FIEND_SCRATCHED state=%s"), GetStateName()); return; }
    // (2026-12-22) a knight: claws skid off its plate; it turns on him all the same
    if (IsKnight())
    {
        ++KnightScratches; Sound(HitSounds, .55f); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_KNIGHT_SCRATCHED state=%s"), GetStateName());
        if (State == EState::Guard || State == EState::Return) SetState(EState::Chase);
        return;
    }
    ++HitsTaken;
    Sound(HitSounds, .9f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TEMPLE_SKELETON_HIT hits=%d of=%d state=%s kind=%d"), HitsTaken, GetMaxHealth(), GetStateName(), Post.Kind);
    if (HitsTaken >= GetMaxHealth()) { Die(Swing); return; }
    Animator.Flinch(9.f);
    if (State == EState::Dormant || State == EState::Settle) SetState(EState::Rise);
    else if (State == EState::Guard || State == EState::Return) SetState(EState::Chase);
}

void ATempleSkeleton::TickCarry(AChuckCharacter* Chuck, float DeltaSeconds)
{
    if (!Chuck || !Chuck->IsLegHeld()) { bCarrying = bPitching = false; return; }
    CarryClock += DeltaSeconds;
    // Up out of the stoop with him hanging by the ankle from its right hand, turning to where it will throw him; then
    // the pitch (CMU 124_01): the arm back, the weight driven through, and he goes at the release.
    Face(ThrowDir, 300.f, DeltaSeconds);
    const FVector Hand = GetMesh()->GetSocketLocation(TEXT("hand_r"));
    Chuck->SetLegHold(Hand, static_cast<float>(GetActorRotation().Yaw) + 180.f, DeltaSeconds);
    if (!bPitching && CarryClock >= CarryLift) { bPitching = true; Animator.Play(TEXT("Throw"), false, ThrowRate, true, .2f); }
    if (bPitching && Animator.Playing() == FName(TEXT("Throw")) && Animator.Time() >= SkeletonClipData::ThrowStrike) ThrowChuck(Chuck, ThrowSpeed);
}

// (2026-12-27, the user: "have the knights not intersect their sword through their body") His right arm holds the sword clear of him
// over whatever clip his body plays: upright off his right hip on his round, levelled a little as he comes on, out to the side as he
// kicks or strikes with the other fist; and raised and driven down by TickFinish.
void ATempleSkeleton::TickSword(float DeltaSeconds)
{
    if (SwordBone == INDEX_NONE) return;
    FArmsPose& A = Animator.Arms; const FTransform Act(GetActorRotation(), GetActorLocation() - FVector(0, 0, HalfHeightNow())), Comp = GetMesh()->GetComponentTransform();
    const bool bStab = bFinishing && FinishPhase > 0; float Lean = 0.f, Left = 0.f;
    if (bStab)
    {
        // (the goals are the grip's; the wrist stands off it by what it does now)
        const FVector Off = GetSwordGrip() - GetMesh()->GetBoneLocation(TEXT("hand_r")); SwordHand = Act.InverseTransformPosition(SwordGoal - Off.GetClampedToMaxSize(12.f)); SwordDir = Act.InverseTransformVectorNoScale(SwordGoalDir);
        Lean = FinishPhase == 1 ? 6.f : FinishPhase < 4 ? 40.f : 12.f; Left = FinishPhase < 4 ? 1.f : 0.f;
    }
    else
    {
        FVector H(24.f, 34.f, 102.f), D(.4f, .34f, .85f);
        if (State == EState::Attack) { H = FVector(4.f, 47.f, 114.f); D = FVector(-.05f, .62f, .78f); }
        else if (State == EState::Chase || State == EState::Recover) { H = FVector(33.f, 30.f, 108.f); D = FVector(.62f, .22f, .75f); }
        SwordHand = FMath::VInterpTo(SwordHand, H, DeltaSeconds, 8.f); SwordDir = FMath::VInterpTo(SwordDir, D, DeltaSeconds, 8.f);
    }
    SwordLean = FMath::FInterpTo(SwordLean, Lean, DeltaSeconds, FinishPhase == 2 || FinishPhase == 3 ? 26.f : 7.f); SwordLeft = FMath::FInterpTo(SwordLeft, Left, DeltaSeconds, 9.f); SwordFollow = bStab ? 0.f : FMath::FInterpTo(SwordFollow, .8f, DeltaSeconds, 5.f);
    auto Dir = [&](const FVector& V) { return Comp.InverseTransformVectorNoScale(Act.TransformVectorNoScale(V)); };
    A.Weight[1] = bStab ? 1.f : .94f; A.Goal[1] = Comp.InverseTransformPosition(Act.TransformPosition(SwordHand)); A.Pole[1] = Dir(FVector(-.45f, .75f, -.45f)) * 45.f; A.HaftLocal = (TipLocal - GripLocal).GetSafeNormal(); A.HaftDir = Dir(SwordDir.GetSafeNormal()); A.ChestRest = ChestRest; A.Follow = SwordFollow; A.Lean = SwordLean;
    A.Weight[0] = SwordLeft; const FVector Gr = GetSwordGrip(), Bl = (GetSwordTip() - Gr).GetSafeNormal(); A.Goal[0] = Comp.InverseTransformPosition(Gr - Bl * 9.f - Act.TransformVectorNoScale(FVector(3.f, 5.f, 0.f))); A.Pole[0] = Dir(FVector(-.3f, -.8f, -.4f)) * 45.f;
}

float ATempleSkeleton::GetSwordClearance() const
{
    if (SwordBone == INDEX_NONE) return -99.f;
    const FVector G = GetSwordGrip(), Tp = GetSwordTip(), S0 = FMath::Lerp(G, Tp, .09); auto B = [&](const TCHAR* N) { return GetMesh()->GetBoneLocation(N); };
    float Best = 1e9f; auto Part = [&](const FVector& P0, const FVector& P1, float R) { FVector A, C; FMath::SegmentDistToSegmentSafe(S0, Tp, P0, P1, A, C); Best = FMath::Min(Best, static_cast<float>(FVector::Dist(A, C)) - R - 1.5f); };
    Part(B(TEXT("pelvis")), B(TEXT("spine_03")), 19.f); Part(B(TEXT("neck_01")), B(TEXT("head")) + FVector(0, 0, 14.f), 12.5f);
    for (const TCHAR* S : {TEXT("l"), TEXT("r")}) { auto N = [&](const TCHAR* Stem) { return B(*FString::Printf(TEXT("%s_%s"), Stem, S)); }; Part(N(TEXT("thigh")), N(TEXT("calf")), 9.5f); Part(N(TEXT("calf")), N(TEXT("foot")), 7.f); Part(N(TEXT("upperarm")), N(TEXT("lowerarm")), 7.5f); }
    if (SwordLeft < .05f) Part(B(TEXT("lowerarm_l")), B(TEXT("hand_l")), 6.f);
    return Best;
}

void ATempleSkeleton::EndFinish(AChuckCharacter* Chuck)
{
    if (Chuck && Chuck->IsLyingDown() && Chuck->GetDownedBy() == this) Chuck->LetUp();
    bFinishing = false; FinishPhase = 0; AttackReadyAt = GetWorld()->GetTimeSeconds() + PauseMax; Animator.Play(TEXT("Idle"), true, 1.f, false, .3f); SetState(EState::Recover);
}

void ATempleSkeleton::TickFinish(AChuckCharacter* Chuck, float DeltaSeconds)
{
    auto* Move = GetCharacterMovement(); FinishClock += DeltaSeconds; PhaseClock += DeltaSeconds; Animator.SetJaw(0.f);
    const bool bHis = Chuck && Chuck->IsDowned() && Chuck->GetDownedBy() == this;
    if (FinishPhase < 3 && (!bHis || FinishClock > 5.f)) { UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_KNIGHT_FINISH given_up phase=%d his=%d"), FinishPhase, bHis); EndFinish(Chuck); return; }
    const FVector Here = GetActorLocation(); constexpr float Stand = 64.f, Len = 94.f;
    if (FinishPhase == 0)
    {
        const FVector C = Chuck->GetDownedChest(), To(C.X - Here.X, C.Y - Here.Y, 0.f); const float Off = static_cast<float>(To.Size()) - Stand, Turned = static_cast<float>(FVector::DotProduct(To.GetSafeNormal(), GetActorForwardVector()));
        Face(To, 240.f, DeltaSeconds); Move->MaxWalkSpeed = Off > 0.f ? 150.f : 70.f;
        if (FMath::Abs(Off) > 7.f) AddMovementInput(To.GetSafeNormal() * (Off > 0.f ? 1.f : -1.f), FMath::Clamp(FMath::Abs(Off) / 25.f, .35f, 1.f));
        const float Speed = static_cast<float>(GetVelocity().Size2D()); Animator.Locomote(Speed);
        if (Chuck->IsLyingDown() && Turned > .985f && (FMath::Abs(Off) <= 7.f || (FinishClock > 2.f && Off < 26.f)) && Speed < 45.f)
        {
            FinishPhase = 1; PhaseClock = 0.f; Move->StopMovementImmediately(); Animator.Play(TEXT("Idle"), true, 1.f, false, .25f); StartGrip = GetSwordGrip(); StartDir = (GetSwordTip() - StartGrip).GetSafeNormal(); Sound(RiseSounds, .7f);
        }
        return;
    }
    Move->MaxWalkSpeed = 0.f;
    // the line of the thrust, through his chest and into the ground under him
    if (FinishPhase < 3) { const FVector C = Chuck->GetDownedChest(), Fw = FVector(C.X - Here.X, C.Y - Here.Y, 0.f).GetSafeNormal(); SwordGoalDir = (Fw * .25f - FVector::UpVector * .968f).GetSafeNormal(); ThrowDir = C + SwordGoalDir * (13.f - Len); }
    const FVector Home = ThrowDir, High = Home - SwordGoalDir * 52.f, Down = SwordGoalDir;
    if (FinishPhase == 1)
    {
        const float K = FMath::SmoothStep(0.f, .6f, PhaseClock); SwordGoal = FMath::Lerp(StartGrip, High, double(K)) + GetActorForwardVector() * (14.f * FMath::Sin(PI * K));
        const FVector Out = GetActorForwardVector() * .9f + GetActorRightVector() * .35f; const FVector Mid = K < .5f ? FMath::Lerp(StartDir, Out, double(K * 2.f)) : FMath::Lerp(Out, Down, double(K * 2.f - 1.f)); SwordGoalDir = Mid.GetSafeNormal();   // (the point swung over in front of him, never back through him)
        if (PhaseClock > .82f) { FinishPhase = 2; PhaseClock = 0.f; Sound(SwingSounds, 1.f); }
    }
    else if (FinishPhase == 2)
    {
        const float K = FMath::Clamp(PhaseClock / .13f, 0.f, 1.f); SwordGoal = FMath::Lerp(High, Home, double(K * K));
        if (K >= 1.f)
        {
            Chuck->RunThrough(); ++Finishes; FinishPhase = 3; PhaseClock = 0.f;
            if (USoundBase* S = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_ZombieClawHit_01.SFX_ZombieClawHit_01"))) UGameplayStatics::PlaySoundAtLocation(this, S, Chuck->GetActorLocation(), 1.f, .8f, 0.f, Attenuation);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_KNIGHT_FINISH run_through=1 tip_off=%.1f after=%.2f"), FMath::PointDistToSegment(Chuck->GetDownedChest(), GetSwordGrip(), GetSwordTip()), FinishClock);
        }
    }
    else if (FinishPhase == 3) { SwordGoal = Home; if (PhaseClock > 1.1f) { FinishPhase = 4; PhaseClock = 0.f; } }
    else
    {
        const float K = FMath::SmoothStep(0.f, .45f, PhaseClock); SwordGoal = FMath::Lerp(Home, High, double(K)); if (PhaseClock > .55f) EndFinish(Chuck);
    }
}

void ATempleSkeleton::ThrowChuck(AChuckCharacter* Chuck, float Speed)
{
    bCarrying = false;
    if (!Chuck) return;
    Sound(SwingSounds, 1.f);
    if (Chuck->IsLegHeld()) Chuck->ThrowFromLegHold(ThrowDir, Speed, Speed > 100.f ? ThrowUp : 0.f);
    else Chuck->ThrowFromHeld(ThrowDir * Speed + FVector(0, 0, Speed > 100.f ? ThrowUp : 0.f));
    ++Throws;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TEMPLE_SKELETON_THROW dir=%s speed=%.0f"), *ThrowDir.ToCompactString(), Speed);
}

void ATempleSkeleton::Die(const FVector& Swing)
{
    // Struck down holding him: he drops from its hand.
    if (bCarrying) ThrowChuck(Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)), 60.f);
    SetState(EState::Dead);
    Sound(CollapseSounds, 1.f);
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // It goes down where it stands: the knees go and it drops flat on its back (the motion-captured fall, fast),
    // then lies still, the skull lolled and the jaw hanging open.
    Animator.Play(TEXT("Collapse"), false, CollapseRate, true, .12f);
    Animator.SetLook(0, 0);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TEMPLE_SKELETON_DEAD space=%s from=%s"), Post.Space, *Swing.GetSafeNormal2D().ToCompactString());
}

FVector ATempleSkeleton::GetMaceHead() const
{
    return MaceBone == INDEX_NONE ? FVector::ZeroVector : GetMesh()->GetBoneTransform(MaceBone).TransformPosition(MaceLocal);
}

void ATempleSkeleton::TickMace()
{
    // The fire and its light follow the mace's head as it walks and swings (the flames rise from its crown: started under
    // it they hid the iron in a white blaze); the light flickers.
    const FVector P = GetMaceHead();
    if (AChuckFlames* Fire = AChuckFlames::Get(GetWorld()))
    {
        // (from the crown; the second trailing the swing a little)
        const FVector Trail = (P - MacePrev).GetClampedToMaxSize(60.f);
        Fire->SetBase(MaceFlame, P + FVector(0, 0, 32.f));
        Fire->SetBase(MaceFlame2, P + FVector(0, 0, 20.f) - Trail);
    }
    MacePrev = P;
    if (MaceLight)
    {
        const float T = GetWorld()->GetTimeSeconds();
        MaceLight->SetWorldLocation(P + FVector(0, 0, 140.f));   // (closer and brighter, it burned the head itself out)
        MaceLight->SetIntensity(1500.f * (.82f + .12f * FMath::Sin(T * 15.f) + .07f * FMath::Sin(T * 37.f + 1.3f)) + 5000.f * Fm.Flash);   // (a flare as it strikes)
    }
}

void ATempleSkeleton::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const FVector Here = GetActorLocation();
    const float Travelled = static_cast<float>(FVector::Dist2D(Here, LastLocation));
    LastLocation = Here;
    // (The Pit Fiend steps round as it turns where it stands, rather than sliding round on its feet: the turn's arc at
    // its feet walks the stride on.)
    const float YawNow = static_cast<float>(GetActorRotation().Yaw);
    const float TurnStep = IsFiend() ? FMath::Abs(FMath::FindDeltaAngleDegrees(LastYawTick, YawNow)) * PI / 180.f * 34.f * KindScale() : 0.f;
    LastYawTick = YawNow;
    const float LocoSpeed = static_cast<float>(GetVelocity().Size2D()) + TurnStep / FMath::Max(DeltaSeconds, 1e-3f);
    if (IsFiend()) TickFiend(DeltaSeconds, static_cast<float>(GetVelocity().Size2D()));
    Animator.SetTimeScale(GetWorld()->GetTimeSeconds() < HitStopUntil ? .03f : 1.f);
    const bool bLocoState = State == EState::Chase || State == EState::Return || ((IsFiend() || IsKnight()) && (State == EState::Guard || State == EState::Recover));   // (12-23: a knight's round was left out: its legs stood still as it went)
    if (IsKnight()) TickSword(DeltaSeconds);
    if (IsOrc()) EaseCleave(DeltaSeconds);
    Animator.Tick(DeltaSeconds, bLocoState || (bFinishing && FinishPhase == 0) ? Travelled + TurnStep : 0.f);
    if (MaceBone != INDEX_NONE) TickMace();
    if (IsFortressFiend())
    {
        const bool bDone = TickFortress(DeltaSeconds, LocoSpeed);
        if (FortSpeech >= 0.f) Animator.SetJaw(6.f + FortSpeech);   // (its lines: over whatever it is doing)
        if (bDone) return;
    }
    else if (Battle.IsValid()) { TickSanctum(DeltaSeconds); return; }
    if (State == EState::Dead)
    {
        // A lemure, down, melts into a puddle of itself where it lies (2026-11-16).
        if (IsLemure())
        {
            if (Animator.Finished()) MeltT += DeltaSeconds;
            const float K = FMath::Clamp(1.f - MeltT * .22f, .14f, 1.f);
            GetMesh()->SetRelativeScale3D(FVector(1.f + (1.f - K) * .4f, 1.f + (1.f - K) * .4f, K));
            return;
        }
        // Down: the skull rolls aside and the jaw falls open as it settles.
        if (Animator.Finished()) { Animator.SetJaw(20.f); Animator.SetLook(28.f, -8.f); }
        return;
    }
    if (bHeld) { GetCharacterMovement()->MaxWalkSpeed = 0; return; }
    // (Phlegethos's trials of the moves: its creatures hold still.)
    if (IsDesert() ? bDesertCalm : IsRedcap() ? AFeyLife::bCalm : Post.Kind && APhlegFlameskull::bCalm) { GetCharacterMovement()->MaxWalkSpeed = 0; return; }
    StateTime += DeltaSeconds;
    auto* Move = GetCharacterMovement();
    const float Speed = static_cast<float>(GetVelocity().Size2D());
    TopSpeed = FMath::Max(TopSpeed, Speed);
    if (!InLeash(Here)) WorstLeash = FMath::Max(WorstLeash, static_cast<float>(FVector::Dist2D(Here, ClampToLeash(Here))));
    // Footfalls: one each half cycle of the walk.
    StepDistance += Speed * DeltaSeconds;
    // (The Pit Fiend's are its feet coming down: FiendPlant.)
    if (IsKnight())
    {
        const int32 Quarter = FMath::FloorToInt(Animator.GetPhase() * 4.f);   // (its two strides' four heel strikes)
        if (Quarter != StepQuarter && Speed > 15.f && Animator.IsWalking()) Sound(StepSounds, State == EState::Chase ? .75f : .6f);
        StepQuarter = Quarter;
    }
    else if (!IsFiend() && Speed > 15.f && StepDistance > WalkStride * .5f * KindScale()) { StepDistance = 0; Sound(StepSounds, .55f); }

    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    const FVector ChuckAt = Chuck ? Chuck->GetActorLocation() : Here + FVector(1e6, 0, 0);
    const FVector ToChuck = ChuckAt - Here;
    const float Dist = static_cast<float>(ToChuck.Size2D());
    // Far off (another hall): nothing to do but keep its pose.
    if (Dist > (IsFiend() || IsKnight() ? 12000.f : 4000.f) && (State == EState::Dormant || State == EState::Guard)) return;   // (12-22: the knights walk their rounds as he comes up to the gate)
    const bool bReach = CanReach(Chuck);
    const bool bInSpace = Chuck && !Chuck->IsAstral() && InLeash(ChuckAt, 120.f);

    // The head follows him while it is up and he is near; the jaw rests a little open.
    {
        const bool bUp = State == EState::Guard || State == EState::Chase || State == EState::Recover || (State == EState::Attack && Animator.Time() < Spec(Attack).Strike - .3f);
        float Yaw = 0, Pitch = 0;
        if (bUp && Dist < 1200.f)
        {
            const FVector Head = GetMesh()->GetBoneLocation(TEXT("head"));
            const FVector Local = GetActorTransform().InverseTransformVectorNoScale(ChuckAt - Head);
            Yaw = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Local.Y), static_cast<float>(Local.X))), -65.f, 65.f) * -1.f;
            Pitch = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(-Local.Z), static_cast<float>(Local.Size2D()))) - 15.f, -10.f, 40.f);
        }
        Animator.SetLook(Yaw, Pitch);
        if (State != EState::Attack) Animator.SetJaw(State == EState::Dormant ? 0.f : 4.f);
    }

    auto Walk = [&](const FVector& Target, float MaxSpeed, float TurnRate)
    {
        Move->MaxWalkSpeed = MaxSpeed;
        const FVector Want = Target - Here;
        if (Want.Size2D() < 12.f) { Animator.Locomote(LocoSpeed); return; }
        const FVector Dir = Steer(Want, Chuck);
        AddMovementInput(Dir, FMath::Clamp(static_cast<float>(Want.Size2D()) / 40.f, .25f, 1.f));
        Face(Speed > 15.f ? GetVelocity() : Dir, TurnRate, DeltaSeconds);
        Animator.Locomote(LocoSpeed);
    };
    auto Home = [&]()
    {
        if (FVector::Dist2D(Here, Post.Feet) < 25.f) return true;
        Walk(Post.Feet, ReturnSpeedNow(), 140.f);
        return false;
    };

    switch (State)
    {
    case EState::Dormant:
        if (bInSpace && Dist < WakeRange && (bReach || Dist < WakeRange * .6f)) SetState(EState::Rise);
        break;
    case EState::Rise:
        Move->MaxWalkSpeed = 0;
        if (Animator.Finished())
        {
            Animator.Play(TEXT("Idle"), true, 1.f, false, .4f);
            SetState(bInSpace ? EState::Chase : EState::Return);
        }
        break;
    case EState::Guard:
    {
        const bool bView = FVector::DotProduct(ToChuck.GetSafeNormal2D(), GetActorForwardVector()) > .25f;
        const bool bNotice = bInSpace && ((Dist < NoticeNow() && bView) || Dist < CloseNow()) && Sees(Chuck);
        if (HasRound())
        {
            // Its round through the wastes, slow and heavy (or a knight's round of the courtyard).
            if (bNotice) { SetState(EState::Chase); break; }
            if (FVector::Dist2D(Here, Post.Route[RouteAt]) < 110.f) RouteAt = (RouteAt + 1) % Post.Route.Num();
            Walk(Post.Route[RouteAt], PatrolNow(), 45.f);
            break;
        }
        Move->MaxWalkSpeed = 0;
        Animator.Play(TEXT("Idle"), true, 1.f);
        if (bNotice) SetState(EState::Chase);
        else if (FVector::Dist2D(Here, Post.Feet) > 40.f) SetState(EState::Return);
        else Face(FRotator(0, Post.Yaw, 0).Vector(), 60.f, DeltaSeconds);
        break;
    }
    case EState::Chase:
    {
        Lost = bInSpace && (Dist < 350.f || Sees(Chuck)) ? 0.f : Lost + DeltaSeconds;
        // (Phlegethos's: out of reach only once it is close - far off, on rough ground, it is on its way to him)
        OutOfReach = bReach || !bInSpace || (Post.Kind && Dist > 300.f * KindScale()) ? 0.f : OutOfReach + DeltaSeconds;
        if (Lost > (IsFiend() ? 4.f : LoseTime) || OutOfReach > Patience) { bRoaring = false; SetState(EState::Return); break; }
        if (bRoaring)
        {
            Move->MaxWalkSpeed = 0; Face(ToChuck, 70.f, DeltaSeconds); Animator.Locomote(LocoSpeed);
            // (The Pit Fiend's roar, 2026-11-16: reared back, head up, jaws wide, wings spread and beating - TickFiend.)
            if (IsFiend()) { Animator.SetJaw(StateTime > .35f && StateTime < 2.1f ? 38.f : 6.f); Animator.SetLook(0.f, StateTime > .3f && StateTime < 2.2f ? -26.f : 0.f); }
            if (StateTime > (IsFiend() ? 2.6f : 1.1f)) bRoaring = false;
            break;
        }
        const float Sc = KindScale();
        // To him, but no further than the edge of its own space.
        const FVector Goal = ClampToLeash(ChuckAt);
        const float GoalGap = static_cast<float>(FVector::Dist2D(Here, Goal));
        // In reach and facing him, it strikes: the attack chosen by how far he is.
        const float Facing = FVector::DotProduct(ToChuck.GetSafeNormal2D(), GetActorForwardVector());
        EAttack Kind = Forced;
        // After a blow it stands off a moment before the next (an opening to scratch it).
        // (A lemure picks him up by the leg and throws him as a skeleton does - the user, 2026-11-16. The Pit Fiend swats,
        // stamps, or - most, and from furthest - brings its mace down on him.)
        if (Kind == EAttack::None && GetWorld()->GetTimeSeconds() >= AttackReadyAt)
        {
            if (IsFiend()) Kind = Dist < 58.f * Sc ? EAttack::Swat : Dist < 90.f * Sc ? (Random.FRand() < .4f ? EAttack::Kick : EAttack::Smash) : Dist < 125.f * Sc ? EAttack::Smash : EAttack::None;
            else if (IsKnight()) Kind = Dist < 46.f ? EAttack::Swat : Dist < 98.f ? EAttack::Kick : EAttack::None;   // (2026-12-27, the user: "don't have the knights pick and throw chuck")
            else if (IsOrc()) Kind = Dist < 50.f * Sc ? EAttack::Swat : Dist < 98.f * Sc && Random.FRand() < .3f ? EAttack::Kick : Dist < 116.f * Sc ? EAttack::Cleave : EAttack::None;
            else Kind = Dist < 58.f * Sc ? EAttack::Swat : Dist < 98.f * Sc ? (Random.FRand() < .6f ? EAttack::Kick : EAttack::Grab) : EAttack::None;
        }
        if (IsKnight() && Kind == EAttack::Grab) Kind = EAttack::Kick;
        if (IsOrc() && Kind == EAttack::Grab) Kind = EAttack::Cleave;
        const float Ready = (Kind == EAttack::Swat ? 62.f : Kind == EAttack::Kick ? 100.f : Kind == EAttack::Grab ? 100.f : Kind == EAttack::Smash ? 125.f : Kind == EAttack::Cleave ? 114.f : 0.f) * Sc;
        if (bReach && Kind != EAttack::None && Dist < Ready && Facing > .55f) { Forced = EAttack::None; StartAttack(Kind); break; }
        if (bReach && Dist < 70.f * Sc) { Move->MaxWalkSpeed = 0; Face(ToChuck, 220.f, DeltaSeconds); Animator.Locomote(LocoSpeed); break; }
        if (GoalGap < 15.f) { Move->MaxWalkSpeed = 0; Face(ToChuck, 160.f, DeltaSeconds); Animator.Locomote(LocoSpeed); break; }   // at its edge, watching
        Walk(Goal, ChaseSpeedNow(), IsFiend() ? 90.f : 170.f);
        break;
    }
    case EState::Attack:
    {
        Move->MaxWalkSpeed = 0;
        if (Attack == EAttack::Smash) { TickSmash(Chuck, DeltaSeconds); break; }
        if (Attack == EAttack::Cleave) { TickCleave(Chuck, DeltaSeconds); break; }
        if (bFinishing && (FinishClock > 0.f || Animator.Time() > Spec(Attack).Strike + .3f)) { TickFinish(Chuck, DeltaSeconds); break; }
        const FAttackSpec& S = Spec(Attack);
        const float T = Animator.Time();
        // (The Pit Fiend's stamp and swat shake the ground where they land; the stamp's blast knocks him off his feet.)
        if (IsFiend() && !Fm.bImpact && T >= S.Strike)
        {
            Fm.bImpact = true;
            const FVector Tip = StrikingTip(Attack);
            FiendImpact(FVector(Tip.X, Tip.Y, FeetZ()), Attack == EAttack::Kick ? .55f : .3f, false, Attack == EAttack::Kick && !bStruck ? 230.f : 0.f, Attack == EAttack::Kick ? .55f : .3f);
        }
        // Winding up it turns to bring the strike onto him; from just before the strike it is committed.
        if (T < S.Strike - .22f && Chuck && !bCarrying && !bPitching)
            Face(ToChuck.GetSafeNormal2D().RotateAngleAxis(S.Aim, FVector::UpVector), 260.f, DeltaSeconds);   // (+ yaw turns right: a strike on its left needs it turned right of him)
        // The teeth chatter through the tell; the jaw drops wide at the strike.
        Animator.SetJaw(T < S.Strike - .1f ? (FMath::Fmod(StateTime * 14.f, 1.f) < .5f ? 11.f : 2.f) : T < S.Strike + .25f ? 24.f : 5.f);
        if (!bSwung && T >= S.Strike - .14f) { bSwung = true; Sound(SwingSounds, .8f); }
        if (T >= S.Strike - S.Before && T <= S.Strike + S.After)
        {
            const FVector Tip = StrikingTip(Attack);
            if (Chuck)
            {
                const float Half = Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), R = Chuck->GetCapsuleComponent()->GetScaledCapsuleRadius();
                const FVector A = ChuckAt - FVector(0, 0, Half - R), B = ChuckAt + FVector(0, 0, Half - R);
                const float Gap = FMath::Sqrt(static_cast<float>(FMath::PointDistToSegmentSquared(Tip, A, B))) - R;
                LastStrikeGap = FMath::Min(LastStrikeGap, Gap);
                if (!bStruck && Gap < HitSlack && bReach)
                {
                    bStruck = true;
                    // The stoop's grab (2026-11-12): its hand closes on him, it lifts him and throws him. Unless the grab
                    // would take his last sanity: then it is a blow like the others.
                    bool bLanded = false;
                    if (Attack == EAttack::Grab && Chuck->GetSanity() > S.Damage && Chuck->BeginLegHeld(this))
                    {
                        // (2026-11-12, user: "pick him up by the leg and huck him") by the ankle, in its right hand.
                        Chuck->SetSanity(Chuck->GetSanity() - S.Damage);
                        bCarrying = true; bPitching = false; CarryClock = 0.f; bLanded = true;
                        // Thrown hard in a random direction (user 2026-11-12): wherever he lands - a wall, a trap, a pit, or
                        // just the floor - is his luck; the grab's sanity is the throw's damage.
                        ThrowDir = FVector(1.f, 0.f, 0.f).RotateAngleAxis(Random.FRandRange(0.f, 360.f), FVector::UpVector);
                        // (-ChuckSkeletonTest only: still random, but at floor - a throw into a pit is a fall death, which
                        // the test of the throw itself cannot judge. Each of up to 16 headings from the random one is
                        // traced out to 11 m, stopping at a wall; it needs floor every metre within 50 cm of his.)
                        if ((FParse::Param(FCommandLine::Get(), TEXT("ChuckSkeletonTest")) || FParse::Param(FCommandLine::Get(), TEXT("ChuckPhlegethosTest"))) && !FParse::Param(FCommandLine::Get(), TEXT("ChuckThrowAtWall")))
                        {
                            FCollisionQueryParams FQ(SCENE_QUERY_STAT(SkeletonThrowFloor), false, this); FQ.AddIgnoredActor(Chuck);
                            const FVector From = Here + FVector(0, 0, 40.f);
                            const FVector Rand = ThrowDir;
                            for (int32 K = 0; K < 16; ++K)
                            {
                                const FVector D = Rand.RotateAngleAxis(K * 22.5f, FVector::UpVector);
                                FHitResult W; float Reach = 1100.f;
                                if (GetWorld()->LineTraceSingleByChannel(W, From, From + D * Reach, ECC_Pawn, FQ)) Reach = W.Distance;
                                bool bFloor = true;
                                for (float X = 100.f; X <= Reach - 30.f && bFloor; X += 100.f)
                                {
                                    // Floor within half a metre of his own: a pit's or a rift's bottom is not.
                                    FHitResult G; const FVector P = From + D * X;
                                    bFloor = GetWorld()->LineTraceSingleByChannel(G, P, P - FVector(0, 0, 240.f), ECC_Pawn, FQ) && G.ImpactPoint.Z > Here.Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 50.f;
                                }
                                if (bFloor) { ThrowDir = D; break; }
                            }
                        }
                        // (-ChuckThrowAtWall, tests only: at the nearest wall within 6 m, to see the slam.)
                        if (FParse::Param(FCommandLine::Get(), TEXT("ChuckThrowAtWall")))
                        {
                            float Best = 600.f;
                            FCollisionQueryParams WQ(SCENE_QUERY_STAT(SkeletonThrowWall), false, this); WQ.AddIgnoredActor(Chuck);
                            for (int32 K = 0; K < 16; ++K)
                            {
                                const FVector D = FVector(1.f, 0.f, 0.f).RotateAngleAxis(K * 22.5f, FVector::UpVector);
                                FHitResult W; const FVector From = Here + FVector(0, 0, 40.f);
                                if (GetWorld()->LineTraceSingleByChannel(W, From, From + D * Best, ECC_Pawn, WQ) && FMath::Abs(W.ImpactNormal.Z) < .5f && W.Distance > 150.f) { Best = W.Distance; ThrowDir = D; }
                            }
                        }
                        Sound(HitSounds, .9f);
                    }
                    else if (IsKnight() && Attack == EAttack::Kick && Chuck->KnockDown(this, Here, S.Damage)) { bLanded = bFinishing = true; FinishPhase = 0; FinishClock = PhaseClock = 0.f; Sound(HitSounds, .8f); }
                    else bLanded = Chuck->TakeBite(Here, IsFiend() ? FiendBlow : S.Damage, Attack == EAttack::Kick);
                    if (bLanded) ++Landed[static_cast<int32>(Attack)];
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_TEMPLE_SKELETON_STRIKE attack=%s landed=%d gap=%.1f clip_t=%.2f sanity=%d"), AttackName(Attack), bLanded ? 1 : 0, Gap, T, Chuck->GetSanity());
                }
            }
        }
        if (T > S.Strike + S.After && !bStruck) { bStruck = true; UE_LOG(LogTemp, Display, TEXT("CHUCK_TEMPLE_SKELETON_STRIKE attack=%s landed=0 gap=%.1f clip_t=%.2f miss=1"), AttackName(Attack), LastStrikeGap, T); }
        if (bCarrying) TickCarry(Chuck, DeltaSeconds);
        if (T >= Animator.Length() - .2f && !bCarrying)
        {
            bPitching = false;
        }
        if (T >= Animator.Length() - .2f && !bCarrying)
        {
            ++Strikes;
            AttackReadyAt = GetWorld()->GetTimeSeconds() + Random.FRandRange(PauseMin, PauseMax) * (IsLemure() ? 1.7f : 1.f);   // (a lemure, slow, stands longer between)
            Animator.Play(TEXT("Idle"), true, 1.f, false, .3f);
            SetState(EState::Recover);
        }
        break;
    }
    case EState::Recover:
        Move->MaxWalkSpeed = 0;
        Face(ToChuck, 120.f, DeltaSeconds);
        if (StateTime > .45f) SetState(EState::Chase);
        break;
    case EState::Return:
        if (bInSpace && bReach && Dist < NoticeNow() * .6f && StateTime > 1.f && Sees(Chuck)) { SetState(EState::Chase); break; }
        if (HasRound())
        {
            // Back to the nearest point of its round, then on round it.
            if (StateTime < .1f)
            {
                float Best = 1e12f;
                for (int32 I = 0; I < Post.Route.Num(); ++I) { const float D2 = static_cast<float>(FVector::DistSquared2D(Here, Post.Route[I])); if (D2 < Best) { Best = D2; RouteAt = I; } }
            }
            if (FVector::Dist2D(Here, Post.Route[RouteAt]) < 140.f) SetState(EState::Guard);
            else Walk(Post.Route[RouteAt], ReturnSpeedNow(), 60.f);
            break;
        }
        if (Home())
        {
            Move->StopMovementImmediately();
            Face(FRotator(0, Post.Yaw, 0).Vector(), 120.f, DeltaSeconds);
            if (FMath::Abs(FRotator::NormalizeAxis(GetActorRotation().Yaw - Post.Yaw)) < 5.f)
            {
                if (Post.bDormant) SetState(EState::Settle);
                else { Animator.Play(TEXT("Idle"), true, 1.f); SetState(EState::Guard); }
            }
            else Animator.Locomote(0.f);
        }
        break;
    case EState::Settle:
        Move->MaxWalkSpeed = 0;
        if (bInSpace && Dist < WakeRange) { SetState(EState::Rise); break; }
        if (Animator.Finished()) SetState(EState::Dormant);
        break;
    default: break;
    }
}

// ---------------------------------------------------------------------------
// The sanctum (docs/CHULT-TEMPLE-HEROES.md): the heroes' foes, not Chuck's.

void ATempleSkeleton::SetFoe(ATempleHero* Hero)
{
    Foe = Hero;
    SlotAngle = Random.FRandRange(-60.f, 60.f);   // where round its hero it means to stand (+ to the hero's left)
}

ATempleHero* ATempleSkeleton::GetFoe() const { return Foe.Get(); }

// In the sanctum it never walks off its floor into the broken floor's holes (2026-10-24).
void ATempleSkeleton::Park()
{
    bParked = true; Foe = nullptr; FTempleSkeletonPost P = Post; ResetToReserve(P); Sunk = 0.f; GetMesh()->SetRelativeLocation(MeshHome);
    GetCharacterMovement()->DisableMovement(); GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetActorHiddenInGame(true); SetActorTickEnabled(false); GetCharacterMovement()->SetComponentTickEnabled(false); GetMesh()->SetComponentTickEnabled(false);
}

void ATempleSkeleton::Charge(const FTempleSkeletonPost& InPost, ATempleHero* At)
{
    bParked = false; GetMesh()->SetComponentTickEnabled(true); SetActorTickEnabled(true); GetCharacterMovement()->SetComponentTickEnabled(true); SetActorHiddenInGame(false);
    ResetToReserve(InPost); Post.bDormant = false; Sunk = 0.f; GetMesh()->SetRelativeLocation(MeshHome);
    Animator.Play(TEXT("Idle"), true, 1.f, true, 0.f); SetFoe(At); SetState(EState::Chase); Sound(RoarSounds.Num() ? RoarSounds : RattleSounds, .8f);
}

bool ATempleSkeleton::TickSink(float DeltaSeconds)
{
    if (State != EState::Dead || StateTime < 8.f) return false;
    Sunk += 45.f * DeltaSeconds; GetMesh()->SetRelativeLocation(MeshHome - FVector(0, 0, Sunk / KindScale())); return Sunk > 70.f;
}

void ATempleSkeleton::SetSanctum(ATempleSanctumBattle* InBattle) { Battle = InBattle; GetCharacterMovement()->bCanWalkOffLedges = false; }

void ATempleSkeleton::Wake()
{
    if (State == EState::Dormant || State == EState::Settle) SetState(EState::Rise);
}

float ATempleSkeleton::StrikeIn() const
{
    if (State != EState::Attack) return 1e6f;
    return FMath::Max(0.f, (Spec(Attack).Strike - Animator.Time()) / FMath::Max(.1f, Spec(Attack).Rate));
}

void ATempleSkeleton::HitStop(float Seconds)
{
    HitStopUntil = FMath::Max(HitStopUntil, static_cast<float>(GetWorld()->GetTimeSeconds()) + Seconds);
}

FTransform ATempleSkeleton::SkullTransform() const
{
    const int32 B = GetMesh()->GetBoneIndex(TEXT("head"));
    return B == INDEX_NONE ? GetActorTransform() : GetMesh()->GetBoneTransform(B);
}

bool ATempleSkeleton::TakeHeroBlow(EBlow Kind, const FVector& From, const FVector& At)
{
    if (State == EState::Dead) return false;
    if (IsFiend()) { FiendStruck(Kind, From, At); return false; }   // (nothing the trio has brings it down)
    const FVector Push = (At - From).GetSafeNormal2D();
    const FVector Local = GetActorTransform().InverseTransformVectorNoScale(Push);
    // Turned by a blow from its side (+ twist: to its left; a push from its left turns it right).
    const float Twist = FMath::Clamp(static_cast<float>(-Local.Y) * 18.f, -18.f, 18.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SANCTUM_BLOW kind=%d state=%s arrows=%d"), static_cast<int32>(Kind), GetStateName(), ArrowsIn);
    switch (Kind)
    {
    case EBlow::Bash:
        // Knocked back off its line: it staggers back and comes on again.
        Animator.Flinch(22.f, Twist);
        StaggerVel = Push * 260.f; StaggerTime = .45f;
        if (State == EState::Attack) { Animator.Play(TEXT("Idle"), true, 1.f, false, .15f); SetState(EState::Recover); }
        AttackReadyAt = GetWorld()->GetTimeSeconds() + 1.4f;
        return false;
    case EBlow::Arrow:
        if (++ArrowsIn < (IsHorde() ? 1 : 3) && State != EState::Dormant)   // the third arrow drops it
        {
            Animator.Flinch(14.f, Twist * .6f);
            StaggerVel = Push * 90.f; StaggerTime = .25f;
            return false;
        }
        break;
    default: break;
    }
    Fall(Kind, From);
    return true;
}

void ATempleSkeleton::Fall(EBlow Kind, const FVector& From)
{
    Sound(CollapseSounds, 1.f);
    if (Kind == EBlow::Decapitate) { bHeadless = true; Animator.SetHeadScale(.001f); }
    const FVector Push = (GetActorLocation() - From).GetSafeNormal2D();
    // Struck down where it stands, thrown a little the blow's way: the knees go and it drops.
    Animator.Flinch(Kind == EBlow::Cleave ? 30.f : 18.f);
    StaggerVel = Push * (Kind == EBlow::Bolt ? 220.f : Kind == EBlow::Cleave ? 60.f : 110.f); StaggerTime = .3f;
    SetState(EState::Dead);
    GetCharacterMovement()->StopMovementImmediately();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // Headless, it stands a breath before it goes (the body does not yet know).
    const float Rate = Kind == EBlow::Cleave ? CollapseRate * 1.25f : CollapseRate;
    Animator.Play(TEXT("Collapse"), false, Rate, true, Kind == EBlow::Decapitate ? .35f : .12f);
    Animator.SetLook(0, 0);
}

void ATempleSkeleton::ResetToReserve(const FTempleSkeletonPost& InPost)
{
    Post = InPost; Post.bDormant = true;
    for (UStaticMeshComponent* A : StuckArrows) if (A) A->DestroyComponent();
    StuckArrows.Reset();
    ArrowsIn = 0; bHeadless = false; Animator.SetHeadScale(1.f);
    if (bDust) { bDust = false; SetActorHiddenInGame(false); }
    StaggerVel = FVector::ZeroVector; StaggerTime = 0; HitStopUntil = 0;
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    ResetToPost();
}

void ATempleSkeleton::Disintegrate(const FVector& From)
{
    if (bDust) return;
    if (State != EState::Dead) Fall(EBlow::Bolt, From);
    bDust = true;
    // Gone a moment after the beam's touch (the beholder throws the ash and bone dust).
    FTimerHandle Gone;
    TWeakObjectPtr<ATempleSkeleton> Self(this);
    GetWorldTimerManager().SetTimer(Gone, [Self]() { if (Self.IsValid() && Self->bDust) Self->SetActorHiddenInGame(true); }, .12f, false);
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SANCTUM_DISINTEGRATED"));
}

void ATempleSkeleton::StickArrow(UStaticMesh* Arrow, const FVector& At, const FVector& Dir)
{
    if (!Arrow) return;
    // In the bone nearest where it struck, along its flight, sunk a third of its length.
    static const TCHAR* Bones[] = {TEXT("spine_03"), TEXT("spine_02"), TEXT("pelvis"), TEXT("head"), TEXT("upperarm_l"), TEXT("upperarm_r"), TEXT("thigh_l"), TEXT("thigh_r")};
    FName Best = NAME_None; float BestD = 1e9f;
    for (const TCHAR* B : Bones)
    {
        const float D = static_cast<float>(FVector::Dist(GetMesh()->GetBoneLocation(B), At));
        if (D < BestD) { BestD = D; Best = B; }
    }
    auto* C = NewObject<UStaticMeshComponent>(this);
    C->SetStaticMesh(Arrow);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->LightingChannels = GetMesh()->LightingChannels;   // (the temple's interior channel, or Phlegethos's for the fiend)
    C->RegisterComponent();
    C->SetWorldLocationAndRotation(At - Dir.GetSafeNormal() * 52.f, Dir.Rotation());
    C->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepWorldTransform, Best);
    StuckArrows.Add(C);
}

void ATempleSkeleton::TickSanctum(float DeltaSeconds)
{
    StateTime += DeltaSeconds;
    auto* Move = GetCharacterMovement();
    const FVector Here = GetActorLocation();
    const bool bFrozen = GetWorld()->GetTimeSeconds() < HitStopUntil;
    // A blow's push carries it (a stagger, or the fall's lurch), easing off.
    if (StaggerTime > 0.f && !bFrozen)
    {
        StaggerTime -= DeltaSeconds;
        FHitResult Hit;
        AddActorWorldOffset(StaggerVel * DeltaSeconds, true, &Hit);
        StaggerVel *= FMath::Exp(-6.f * DeltaSeconds);
    }
    if (State == EState::Dead)
    {
        // (a lemure in the trio's battle melts where it fell, as in the wastes)
        if (IsLemure())
        {
            if (Animator.Finished()) MeltT += DeltaSeconds;
            const float K = FMath::Clamp(1.f - MeltT * .22f, .14f, 1.f);
            GetMesh()->SetRelativeScale3D(FVector(1.f + (1.f - K) * .4f, 1.f + (1.f - K) * .4f, K));
            return;
        }
        if (Animator.Finished()) { Animator.SetJaw(bHeadless ? 0.f : 20.f); if (!bHeadless) Animator.SetLook(28.f, -8.f); }
        return;
    }
    const float Speed = static_cast<float>(GetVelocity().Size2D());
    StepDistance += Speed * DeltaSeconds;
    if (Speed > 15.f && StepDistance > SkeletonClipData::WalkSpeed * SkeletonClipData::WalkLength * .5f) { StepDistance = 0; Sound(StepSounds, .5f); }
    ATempleHero* Hero = Foe.Get();
    const FVector HeroAt = Hero ? Hero->GetActorLocation() : Here;
    const FVector ToHero = HeroAt - Here;
    const float Dist = static_cast<float>(ToHero.Size2D());
    // It watches its hero.
    if (Hero && (State == EState::Chase || State == EState::Recover || (State == EState::Attack && Animator.Time() < Spec(Attack).Strike - .3f)))
    {
        const FVector Local = GetActorTransform().InverseTransformVectorNoScale(Hero->HeadLocation() - GetMesh()->GetBoneLocation(TEXT("head")));
        Animator.SetLook(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Local.Y), static_cast<float>(Local.X))), -60.f, 60.f) * -1.f,
                         FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(-Local.Z), static_cast<float>(Local.Size2D()))), -25.f, 25.f));
        if (State != EState::Attack) Animator.SetJaw(4.f);
    }
    switch (State)
    {
    case EState::Dormant: Move->MaxWalkSpeed = 0; break;
    case EState::Rise:
        Move->MaxWalkSpeed = 0;
        if (Animator.Finished()) { Animator.Play(TEXT("Idle"), true, 1.f, false, .4f); SetState(EState::Chase); Sound(RattleSounds, .8f); }
        break;
    case EState::Chase:
    {
        if (!Hero) { Move->MaxWalkSpeed = 0; Animator.Locomote(Speed); break; }
        // To its place beside its hero: round toward the hero's front, by its slot.
        const FVector HeroFwd = Hero->GetActorForwardVector().GetSafeNormal2D();
        const FVector Slot = HeroAt + HeroFwd.RotateAngleAxis(-SlotAngle, FVector::UpVector) * 100.f;
        const float Facing = FVector::DotProduct(ToHero.GetSafeNormal2D(), GetActorForwardVector());
        // Its fist reaches 63 cm ahead of its hips (SkeletonClipData::StrikeReach): it strikes from about a metre.
        if (Dist < 110.f && Facing > .4f && GetWorld()->GetTimeSeconds() >= AttackReadyAt && !bFrozen) { StartAttack(EAttack::Strike); break; }
        const FVector Goal = Dist < 150.f ? Here + ToHero.GetSafeNormal2D() * (Dist - 98.f) : Slot;
        Move->MaxWalkSpeed = IsHorde() ? (Dist < 200.f ? HordeSpeed * .6f : HordeSpeed) : ChaseSpeed * 1.1f;
        const FVector Want = Goal - Here;
        if (Want.Size2D() < 10.f || bFrozen) { Move->MaxWalkSpeed = 0; Face(ToHero, 200.f, DeltaSeconds); Animator.Locomote(Speed); break; }
        const FVector Dir = Steer(Want, Hero);
        AddMovementInput(Dir, FMath::Clamp(static_cast<float>(Want.Size2D()) / 40.f, .25f, 1.f));
        Face(Dist < 160.f ? ToHero : (Speed > 15.f ? GetVelocity() : Dir), 170.f, DeltaSeconds);
        Animator.Locomote(Speed);
        break;
    }
    case EState::Attack:
    {
        Move->MaxWalkSpeed = 0;
        const FAttackSpec& S = Spec(Attack);
        const float T = Animator.Time();
        if (T < S.Strike - .2f && Hero && !bFrozen)
            Face(ToHero.GetSafeNormal2D().RotateAngleAxis(S.Aim, FVector::UpVector), 260.f, DeltaSeconds);
        Animator.SetJaw(T < S.Strike - .1f ? (FMath::Fmod(StateTime * 14.f, 1.f) < .5f ? 11.f : 2.f) : T < S.Strike + .25f ? 24.f : 5.f);
        if (!bSwung && T >= S.Strike - .14f) { bSwung = true; Sound(SwingSounds, .8f); }
        if (!bStruck && Hero && T >= S.Strike - S.Before && T <= S.Strike + S.After)
        {
            const FVector Tip = StrikingTip(Attack);
            const float Gap = Hero->GapTo(Tip);
            LastStrikeGap = FMath::Min(LastStrikeGap, Gap);
            if (Gap < 16.f)
            {
                bStruck = true; ++Landed[static_cast<int32>(Attack)];
                const bool bBlocked = Hero->TakeSkeletonBlow(this, Tip, Random.FRand() < .3f);
                HitStop(bBlocked ? .07f : .05f);
                if (bBlocked) { Animator.Flinch(12.f, Random.FRandRange(-8.f, 8.f)); AttackReadyAt = GetWorld()->GetTimeSeconds() + .6f; }
                UE_LOG(LogTemp, Display, TEXT("CHUCK_SANCTUM_STRIKE hero=%s blocked=%d gap=%.1f"), Hero->GetRoleName(), bBlocked ? 1 : 0, Gap);
            }
        }
        if (T > S.Strike + S.After) bStruck = true;
        if (T >= Animator.Length() - .2f)
        {
            ++Strikes;
            AttackReadyAt = FMath::Max(AttackReadyAt, static_cast<float>(GetWorld()->GetTimeSeconds()) + Random.FRandRange(1.6f, 3.f));
            Animator.Play(TEXT("Idle"), true, 1.f, false, .3f);
            SetState(EState::Recover);
        }
        break;
    }
    case EState::Recover:
        Move->MaxWalkSpeed = 0;
        if (Hero) Face(ToHero, 120.f, DeltaSeconds);
        if (StateTime > .5f) SetState(EState::Chase);
        break;
    default: Move->MaxWalkSpeed = 0; break;
    }
}
