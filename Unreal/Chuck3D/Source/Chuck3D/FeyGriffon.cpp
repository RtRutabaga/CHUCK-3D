#include "FeyGriffon.h"
#include "ChuckSfx.h"
#include "ChuckCharacter.h"
#include "FeywildSetting.h"
#include "FeyTowerInside.h"
#include "Components/BoxComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace
{
    constexpr float GScale = 1.15f;   // a little over the build's Large griffon: the giant's pets
    const TCHAR* const BoneNames[] = { TEXT("root"), TEXT("spine"), TEXT("chest"), TEXT("neck"), TEXT("head"), TEXT("hips"), TEXT("tail1"), TEXT("tail2"), TEXT("tail3"),
        TEXT("fupper_l"), TEXT("flower_l"), TEXT("ffoot_l"), TEXT("fupper_r"), TEXT("flower_r"), TEXT("ffoot_r"),
        TEXT("thigh_l"), TEXT("shin_l"), TEXT("hfoot_l"), TEXT("htoe_l"), TEXT("thigh_r"), TEXT("shin_r"), TEXT("hfoot_r"), TEXT("htoe_r"),
        TEXT("wing1_l"), TEXT("wing2_l"), TEXT("wing3_l"), TEXT("wing1_r"), TEXT("wing2_r"), TEXT("wing3_r") };
    FQuat PQ(float D) { return FRotator(D, 0.f, 0.f).Quaternion(); }
    float Ease(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); }
    FVector Mix(const FVector& A, float Wa, const FVector& B, float Wb, const FVector& C, float Wc)
    {
        const FVector V = A.GetSafeNormal() * Wa + B.GetSafeNormal() * Wb + C.GetSafeNormal() * Wc;
        return V.IsNearlyZero() ? A.GetSafeNormal() : V.GetSafeNormal();
    }
    float Approach(float From, float To, float Rate, float Dt) { return FMath::FInterpTo(From, To, Dt, Rate); }
}

AFeyGriffon::AFeyGriffon()
{
    PrimaryActorTick.bCanEverTick = true;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);
    Body = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Root);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetRelativeScale3D(FVector(GScale));
    Body->SetCastShadow(true);
    Block = CreateDefaultSubobject<UBoxComponent>(TEXT("Block"));
    Block->SetupAttachment(Root);
    Block->SetBoxExtent(FVector(105.f, 58.f, 45.f) * GScale);
    Block->SetRelativeLocation(FVector(-5.f, 0.f, 45.f) * GScale);
    Block->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Block->SetCollisionObjectType(ECC_WorldDynamic);
    Block->SetCollisionResponseToAllChannels(ECR_Block);
    Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    for (int32& B : Bone) B = INDEX_NONE;
}

const TCHAR* AFeyGriffon::GetStateName() const
{
    switch (State) { case EState::Rest: return TEXT("rest"); case EState::Warn: return TEXT("warn"); case EState::Strike: return TEXT("strike"); default: return TEXT("fly"); }
}

void AFeyGriffon::Setup(int32 Seed)
{
    Rand.Initialize(Seed);
    if (USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Art/Feywild/Creatures/Griffon/SK_FeyGriffon.SK_FeyGriffon")))
    {
        Body->SetSkinnedAssetAndUpdate(Mesh);
        if (Pose.Init(Mesh))
        {
            bool bAll = true;
            for (int32 I = 0; I < BCount; ++I) { Bone[I] = Pose.Find(BoneNames[I]); bAll &= Bone[I] != INDEX_NONE; }
            if (bAll)
            {
                // Each chain's own next bone (the chest branches to the neck, the forelegs and the wings), and the ends'
                // directions from Tools/build_fey_griffon.py BONES (component space: +X forward, +Z up).
                Pose.PreferChild(Bone[BSpine], Bone[BChest]); Pose.PreferChild(Bone[BChest], Bone[BNeck]); Pose.PreferChild(Bone[BNeck], Bone[BHead]);
                Pose.PreferChild(Bone[BHips], Bone[BTail1]); Pose.PreferChild(Bone[BTail1], Bone[BTail2]); Pose.PreferChild(Bone[BTail2], Bone[BTail3]);
                for (int32 S = 0; S < 2; ++S)
                {
                    const int32 O = S ? 3 : 0, H = S ? 4 : 0, W = S ? 3 : 0;
                    Pose.PreferChild(Bone[BFUpL + O], Bone[BFLoL + O]); Pose.PreferChild(Bone[BFLoL + O], Bone[BFFootL + O]);
                    Pose.PreferChild(Bone[BThighL + H], Bone[BShinL + H]); Pose.PreferChild(Bone[BShinL + H], Bone[BHFootL + H]); Pose.PreferChild(Bone[BHFootL + H], Bone[BToeL + H]);
                    Pose.PreferChild(Bone[BWing1L + W], Bone[BWing2L + W]); Pose.PreferChild(Bone[BWing2L + W], Bone[BWing3L + W]);
                    SideY[S] = Pose.RestHead[Bone[BWing2L + W]].Y >= 0.f ? 1.f : -1.f;
                    Pose.SetDir(Bone[BFFootL + O], FVector(14.f, 0.f, -12.f));
                    Pose.SetDir(Bone[BToeL + H], FVector(14.f, 0.f, -2.5f));
                    Pose.SetDir(Bone[BWing3L + W], FVector(-24.f, 87.f * SideY[S], -10.f));
                }
                Pose.SetDir(Bone[BHead], FVector(34.f, 0.f, -3.f));
                Pose.SetDir(Bone[BTail3], FVector(-28.f, 0.f, -12.f));
            }
            else { UE_LOG(LogTemp, Warning, TEXT("CHUCK_FEY_GRIFFON_RIG_MISSING bones")); Pose.bReady = false; }
        }
    }
    else UE_LOG(LogTemp, Warning, TEXT("CHUCK_FEY_GRIFFON_MISSING mesh"));
    auto Load = [](const TCHAR* Stem, int32 Count, TArray<USoundBase*>& Out)
    {
        for (int32 I = 0; I < Count; ++I)
            if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s_%02d.%s_%02d"), Stem, I, Stem, I))) Out.Add(S);
    };
    // (no griffon recordings in the project: the Feywild's crow calls, pitched down to a big raptor's, and its caws for the screech)
    Load(TEXT("SFX_FeyCrowCall"), 6, Cry);
    Load(TEXT("SFX_FeyCrowCaw"), 2, Screech);
    Flap = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FallFlap_00.SFX_FallFlap_00"));
    Lash = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FeyBeastLash_00.SFX_FeyBeastLash_00"));
    Attenuation = NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bAttenuate = true; Attenuation->Attenuation.bSpatialize = true;
    Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Attenuation->Attenuation.AttenuationShapeExtents = FVector(400.f, 0, 0);
    Attenuation->Attenuation.FalloffDistance = 4500.f;
    NextGroom = Rand.FRandRange(4.f, 12.f); NextShift = Rand.FRandRange(6.f, 16.f); NextCry = Rand.FRandRange(5.f, 20.f); NextLook = 0.f;
    GroomSide = Rand.FRand() < .5f ? 1.f : -1.f;
}

void AFeyGriffon::InitNest(const FVector& Centre, float NestR, float InYaw, int32 Seed)
{
    Setup(Seed);
    bFlying = false; State = EState::Rest;
    Nest = Centre; NestRadius = NestR; HomeYaw = Yaw = InYaw;
    Lie = 1.f; FlapW = 0.f;
    SetActorLocationAndRotation(Nest + FVector(0, 0, 30.f), FRotator(0.f, Yaw, 0.f));   // on the straw (FeyTowerInside's bed: 30 high)
    LookAt = LookGoal = FVector(150.f, 0.f, 120.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_GRIFFON nest=%s r=%.0f yaw=%.0f rig=%d"), *Nest.ToCompactString(), NestR, Yaw, Pose.bReady ? 1 : 0);
}

void AFeyGriffon::InitFlying(const FVector& InAxis, float Radius, float Speed, float Start, int32 Seed)
{
    Setup(Seed);
    bFlying = true; State = EState::Fly;
    Axis = InAxis; OrbitR = Radius; OrbitSpeed = Speed; OrbitA = Start;
    Lie = 0.f; FlapW = 1.f;
    Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LookAt = LookGoal = FVector(200.f, 0.f, 90.f);
}

FVector AFeyGriffon::GetBeak() const
{
    if (!Pose.bReady) return GetActorLocation() + GetActorForwardVector() * 130.f + FVector(0, 0, 150.f);
    return Body->GetComponentTransform().TransformPosition(Pose.Tip(Bone[BHead]));
}

float AFeyGriffon::GetBackHeight() const
{
    if (!Pose.bReady) return 0.f;
    const FTransform C = Body->GetComponentTransform();
    float Top = -1e9f;
    for (const int32 B : {Bone[BSpine], Bone[BChest], Bone[BHips]}) Top = FMath::Max(Top, static_cast<float>(C.TransformPosition(Pose.Head[B]).Z));
    return Top - static_cast<float>(Nest.Z);
}

void AFeyGriffon::Sound(USoundBase* S, float Volume, float Pitch)
{
    // (2026-12-30, the user: "don't have the griffins audible until you're in the aire rn they're too distracting when Zephyros talks")
    const APawn* Him = UGameplayStatics::GetPlayerPawn(this, 0); const FVector L = Him ? FeyLocal(Him->GetActorLocation()) : FVector(0, 0, -1e6f);
    if (!Him || !FeyTowerInside::Inside(L) || FeyTowerInside::FloorOf(static_cast<float>(L.Z)) != 2) { ++Hushed; return; }
    if (S && S->IsLooping()) { ChuckSfx::Burst(this, S, GetBeak(), Volume, Pitch, Attenuation, .6f); ++Heard; }   // (a wing beat: a cut of the cloth loop)
    else if (S) { UGameplayStatics::PlaySoundAtLocation(this, S, GetBeak(), Volume, Pitch, 0.f, Attenuation); ++Heard; }
}

void AFeyGriffon::Tick(float Dt)
{
    Super::Tick(Dt);
    Dt = FMath::Min(Dt, .1f);
    Clock += Dt; StateClock += Dt;
    Think(Dt);
    Animate(Dt);
}

void AFeyGriffon::Think(float Dt)
{
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    const FTransform C = Body->GetComponentTransform();
    if (bFlying)
    {
        // Round the tower: beating for a while, then gliding; banked into the turn, rising and falling a little.
        OrbitA += OrbitSpeed / OrbitR * Dt;
        const float Cycle = FMath::Fmod(Clock + Rand.GetCurrentSeed() % 7, 9.f);
        FlapW = Approach(FlapW, Cycle < 3.6f ? 1.f : 0.f, 2.5f, Dt);
        FlapPhase += Dt * 2.f * PI * 1.15f * FMath::Max(FlapW, .15f);
        const FVector Dir(FMath::Cos(OrbitA), FMath::Sin(OrbitA), 0.f);
        const float Bob = 120.f * FMath::Sin(Clock * .31f + OrbitR) - 40.f * FlapW * FMath::Sin(FlapPhase);
        const FVector P = Axis + Dir * OrbitR + FVector(0, 0, Bob);
        const FVector Along = FVector(-Dir.Y, Dir.X, 0.f) * FMath::Sign(OrbitSpeed);
        Yaw = static_cast<float>(Along.Rotation().Yaw);
        Bank = -22.f * FMath::Sign(OrbitSpeed) + 4.f * FMath::Sin(Clock * .7f);
        SetActorLocationAndRotation(P, FRotator(4.f * (1.f - FlapW), Yaw, Bank));
        if (FlapW > .5f && FMath::Fmod(FlapPhase, 2.f * PI) < Dt * 2.f * PI * 1.15f && Flap) Sound(Flap, .35f, .75f);
        if ((NextCry -= Dt) < 0.f) { NextCry = Rand.FRandRange(14.f, 30.f); if (Cry.Num()) { Sound(Cry[Rand.RandHelper(Cry.Num())], 1.2f, Rand.FRandRange(.5f, .6f)); ++Cries; } }
        LookGoal = FVector(200.f, 25.f * FMath::Sin(Clock * .4f), 70.f);
        return;
    }

    // Where Chuck is: on the Aerie's floor near this nest, and not out of play.
    float D = 1e9f;
    bool bCanHit = false;
    FVector ChuckAt = FVector::ZeroVector;
    if (Chuck && !Chuck->IsAstral() && !Chuck->IsInVortex())
    {
        ChuckAt = Chuck->GetActorLocation();
        if (FMath::Abs(ChuckAt.Z - Nest.Z) < 300.f) D = static_cast<float>(FVector::Dist2D(ChuckAt, Nest));
        bCanHit = !Chuck->IsHelpless();
    }
    Near = D;
    ScreechCooldown -= Dt;
    auto FaceChuck = [&](float Rate)
    {
        const float Want = static_cast<float>((ChuckAt - GetActorLocation()).Rotation().Yaw);
        Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, Want), -Rate * Dt, Rate * Dt);
    };
    auto DoScreech = [&]() { if (ScreechCooldown <= 0.f && Screech.Num()) { Sound(Screech[Rand.RandHelper(Screech.Num())], 1.6f, Rand.FRandRange(.62f, .72f)); ScreechCooldown = 3.5f; } };

    switch (State)
    {
    case EState::Rest:
    {
        Lie = Approach(Lie, 1.f, 1.6f, Dt); Mantle = Approach(Mantle, 0.f, 1.8f, Dt); Lunge = Approach(Lunge, 0.f, 4.f, Dt);
        Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, HomeYaw), -20.f * Dt, 20.f * Dt);
        // Attentive: its eyes on him while he is about the Aerie, else looking round.
        const bool bWatch = D < 1600.f;
        if (bWatch) LookGoal = C.InverseTransformPosition(ChuckAt + FVector(0, 0, 25.f));
        else if ((NextLook -= Dt) < 0.f)
        {
            NextLook = Rand.FRandRange(2.f, 5.f);
            const float A = Rand.FRandRange(-100.f, 100.f), Up = Rand.FRandRange(-10.f, 45.f);
            LookGoal = FVector(FMath::Cos(FMath::DegreesToRadians(A)) * 300.f, FMath::Sin(FMath::DegreesToRadians(A)) * 300.f, 120.f + 300.f * FMath::Sin(FMath::DegreesToRadians(Up)));
        }
        Track = Approach(Track, 1.f, 3.f, Dt);
        // Grooming a wing, shifting its wings, a cry: not while he is close.
        GroomClock += Dt; ShiftClock += Dt;
        if (!bWatch || D > 900.f)
        {
            if ((NextGroom -= Dt) < 0.f) { NextGroom = Rand.FRandRange(8.f, 16.f); GroomClock = 0.f; GroomSide = Rand.FRand() < .5f ? 1.f : -1.f; ++Grooms; }
            if ((NextShift -= Dt) < 0.f) { NextShift = Rand.FRandRange(10.f, 20.f); ShiftClock = 0.f; if (Flap) Sound(Flap, .5f, .9f); }
        }
        if ((NextCry -= Dt) < 0.f) { NextCry = Rand.FRandRange(14.f, 28.f); if (Cry.Num()) { Sound(Cry[Rand.RandHelper(Cry.Num())], 1.f, Rand.FRandRange(.5f, .62f)); ++Cries; } }
        GroomW = Approach(GroomW, GroomClock < 3.2f ? 1.f : 0.f, 3.f, Dt);
        ShiftW = Approach(ShiftW, ShiftClock < 1.3f ? 1.f : 0.f, 4.f, Dt);
        if (D < WarnRadius() && bCanHit) { State = EState::Warn; StateClock = 0.f; AwayClock = 0.f; ++Warnings; DoScreech(); GroomClock = ShiftClock = 9.f; }
        break;
    }
    case EState::Warn:
    {
        // Up on its forelegs, wings raised, the head low toward him; the screech.
        Lie = Approach(Lie, .4f, 3.f, Dt); Mantle = Approach(Mantle, 1.f, 4.f, Dt); Lunge = Approach(Lunge, 0.f, 4.f, Dt);
        GroomW = Approach(GroomW, 0.f, 6.f, Dt); ShiftW = Approach(ShiftW, 0.f, 6.f, Dt);
        if (D < 1e8f) { FaceChuck(140.f); LookGoal = C.InverseTransformPosition(ChuckAt + FVector(0, 0, 25.f)); }
        if (StateClock > 1.6f && D < WarnRadius()) DoScreech();
        const bool bIn = D < StrikeRadius();
        if (bCanHit && ((bIn && StateClock > 1.f) || (StateClock > 2.2f && D < WarnRadius() - 30.f)))
        {
            State = EState::Strike; StateClock = 0.f; bStruck = false; ++Strikes;
            DoScreech();
        }
        if (D > WarnRadius() + 60.f) { if ((AwayClock += Dt) > 1.5f) { State = EState::Rest; StateClock = 0.f; } }
        else AwayClock = 0.f;
        break;
    }
    case EState::Strike:
    {
        // A wind-up back, the lunge with the beak, held a moment, and back.
        const float T = StateClock;
        const float Want = T < .3f ? -.25f * Ease(T / .3f) : T < .48f ? FMath::Lerp(-.25f, 1.f, Ease((T - .3f) / .18f)) : T < .68f ? 1.f : FMath::Lerp(1.f, 0.f, Ease((T - .68f) / .3f));
        Lunge = Want;
        Lie = Approach(Lie, .3f, 5.f, Dt); Mantle = Approach(Mantle, 1.f, 6.f, Dt);
        if (D < 1e8f && T < .35f) { FaceChuck(220.f); LookGoal = C.InverseTransformPosition(ChuckAt + FVector(0, 0, 25.f)); }
        if (!bStruck && T >= .44f)
        {
            bStruck = true;
            if (Lash) Sound(Lash, .9f, 1.3f);
            if (Chuck && bCanHit && D < 1e8f && FVector::Dist2D(GetBeak(), ChuckAt) < 170.f && FMath::Abs(GetBeak().Z - ChuckAt.Z) < 230.f && Chuck->TakeBite(GetBeak(), 1)) ++Hits;
        }
        if (T > .98f) { State = EState::Warn; StateClock = 0.f; Lunge = 0.f; }
        break;
    }
    default: break;
    }
    SetActorRotation(FRotator(0.f, Yaw, 0.f));
}

void AFeyGriffon::Animate(float Dt)
{
    if (!Pose.bReady) return;
    LookAt = FMath::VInterpTo(LookAt, LookGoal, Dt, State == EState::Rest ? 2.5f : 6.f);
    const float Breath = FMath::Sin(Clock * 1.7f);
    const float Fly = bFlying ? 1.f : 0.f;
    const float Drop = 60.f * Lie * (1.f - Fly);
    const float Reach = State == EState::Strike ? FMath::Clamp((static_cast<float>(Near) - 150.f) / GScale, 40.f, 170.f) : 60.f;   // (the beak lies about 130 ahead of the middle: brought to just short of him)
    const float Fold = (1.f - Fly) * (1.f - Mantle);
    const float Mant = (1.f - Fly) * Mantle;
    const int32 N = Pose.Names.Num();
    for (int32 B = 0; B < N; ++B)
    {
        Pose.Begin(B);
        if (B == Bone[BSpine])
        {
            Pose.Head[B] += FVector(Reach * Lunge, 0.f, -Drop + .8f * Breath + 12.f * FMath::Max(Lunge, 0.f) * (1.f - Fly));
            Pose.Turn(B, PQ(3.f * Lie * (1.f - Mantle) - 10.f * Lunge + 8.f * Mant * (1.f - Lie) - 6.f * Fly));
        }
        else if (B == Bone[BChest]) Pose.Turn(B, PQ(.6f * Breath + 4.f * Mant));
        else if (B == Bone[BNeck])
        {
            const FVector ToLook = LookAt - Pose.Head[B];
            const FVector Rest = FVector(.45f, 0.f, 1.f);
            const FVector Look = Mix(Rest, 1.f - .4f * Track, ToLook, .4f * Track, FVector(1, 0, 0), 0.f);
            const FVector Groom = FVector(-.35f, .9f * GroomSide * SideY[0], .25f);
            const FVector Low = FVector(1.f, 0.f, .15f);       // the lunge: neck thrust forward
            const FVector High = FVector(.25f, 0.f, 1.f);      // warning: drawn up
            FVector Dir = Mix(Look, (1.f - GroomW) * (1.f - Fly), Groom, GroomW * (1.f - Fly), FVector(1.f, 0.f, .35f), Fly);
            Dir = Mix(Dir, 1.f - Mant * .6f, High, Mant * .6f, Low, 0.f);
            Dir = Mix(Dir, 1.f - FMath::Max(Lunge, 0.f), Low, FMath::Max(Lunge, 0.f), Low, 0.f);
            Pose.Aim(B, Dir);
        }
        else if (B == Bone[BHead])
        {
            const FVector ToLook = (LookAt - Pose.Head[B]).GetSafeNormal();
            const float Nib = FMath::Sin(Clock * 19.f);
            const FVector Groom = FVector(-.55f, -.25f * GroomSide * SideY[0], -.8f + .12f * Nib);
            FVector Dir = Mix(ToLook, Track * (1.f - GroomW), Groom, GroomW * (1.f - Fly), FVector(1.f, 0.f, -.1f), (1.f - Track) * (1.f - GroomW) + Fly);
            Pose.Aim(B, Dir);
            Pose.Turn(B, PQ(1.5f * FMath::Sin(Clock * 3.1f) * (1.f - GroomW)));   // the small quick movements of a bird's head
        }
        else if (B == Bone[BTail1] || B == Bone[BTail2] || B == Bone[BTail3])
        {
            const int32 K = B == Bone[BTail1] ? 0 : B == Bone[BTail2] ? 1 : 2;
            const float Sway = FMath::Sin(Clock * 1.1f - K * .7f) * (.15f + .1f * Mant);
            const float Cs = SideY[0];
            const FVector Curl[3] = {FVector(-1.f, 0.f, -.55f), FVector(-.5f, .9f * Cs, -.3f), FVector(.35f, 1.f * Cs, -.1f)};
            const FVector Stand[3] = {FVector(-1.f, 0.f, -.4f), FVector(-1.f, 0.f, -.6f), FVector(-1.f, 0.f, -.2f)};
            const FVector Flight[3] = {FVector(-1.f, 0.f, .05f), FVector(-1.f, 0.f, 0.f), FVector(-1.f, 0.f, .05f)};
            FVector Dir = Mix(Curl[K], Lie * (1.f - Fly), Stand[K], (1.f - Lie) * (1.f - Fly), Flight[K], Fly);
            Dir.Y += Sway; Dir.Z += .25f * Mant * (K == 2 ? 1.f : 0.f);
            Pose.Aim(B, Dir);
        }
        // The forelegs: forearms flat on the straw forward lying, the rest pose standing, tucked back in flight.
        else if (B == Bone[BFUpL] || B == Bone[BFUpR])
        {
            const int32 O = B == Bone[BFUpL] ? 0 : 3;
            const int32 Lo = Bone[BFLoL + O], Ft = Bone[BFFootL + O];
            const float Y = static_cast<float>(Pose.RestHead[Ft].Y);
            const FVector Lying(80.f, Y, 5.f), Stand = Pose.RestHead[Ft], Tuck(18.f, Y * .8f, 64.f);
            const float Up = 1.f - Lie;
            const FVector Wrist = FMath::Lerp(FMath::Lerp(Lying, Stand, Up), Tuck, Fly);
            const FVector K = FChuckBonePose::Knee(Pose.Head[B], Wrist, Pose.Len[B], Pose.Len[Lo], FVector(-1.f, 0.f, -.2f));
            Pose.Aim(B, K - Pose.Head[B]);
        }
        else if (B == Bone[BFLoL] || B == Bone[BFLoR])
        {
            const int32 O = B == Bone[BFLoL] ? 0 : 3;
            const int32 Ft = Bone[BFFootL + O];
            const float Y = static_cast<float>(Pose.RestHead[Ft].Y);
            const FVector Lying(80.f, Y, 5.f), Stand = Pose.RestHead[Ft], Tuck(18.f, Y * .8f, 64.f);
            Pose.Aim(B, FMath::Lerp(FMath::Lerp(Lying, Stand, 1.f - Lie), Tuck, Fly) - Pose.Head[B]);
        }
        else if (B == Bone[BFFootL] || B == Bone[BFFootR])
            Pose.Aim(B, Mix(FVector(1.f, 0.f, -.12f), Lie * (1.f - Fly), FVector(14.f, 0.f, -12.f), (1.f - Lie) * (1.f - Fly), FVector(-.3f, 0.f, -1.f), Fly));
        // The hind legs: folded beside the body lying (knee forward, hock behind on the straw, the foot forward along it).
        else if (B == Bone[BThighL] || B == Bone[BThighR])
        {
            const int32 H = B == Bone[BThighL] ? 0 : 4;
            const int32 Sh = Bone[BShinL + H], Ft = Bone[BHFootL + H];
            const float Y = static_cast<float>(Pose.RestHead[Ft].Y);
            const FVector Lying(-82.f, Y * 1.25f, 7.f), Stand = Pose.RestHead[Ft], Trail(-95.f, Y * .8f, 66.f);
            const float Up = 1.f - Lie;
            const FVector Hock = FMath::Lerp(FMath::Lerp(Lying, Stand, Up), Trail, Fly);
            const FVector K = FChuckBonePose::Knee(Pose.Head[B], Hock, Pose.Len[B], Pose.Len[Sh], FVector(1.f, .35f * FMath::Sign(Y), -.2f * Fly));
            Pose.Aim(B, K - Pose.Head[B]);
        }
        else if (B == Bone[BShinL] || B == Bone[BShinR])
        {
            const int32 H = B == Bone[BShinL] ? 0 : 4;
            const int32 Ft = Bone[BHFootL + H];
            const float Y = static_cast<float>(Pose.RestHead[Ft].Y);
            const FVector Lying(-82.f, Y * 1.25f, 7.f), Stand = Pose.RestHead[Ft], Trail(-95.f, Y * .8f, 66.f);
            Pose.Aim(B, FMath::Lerp(FMath::Lerp(Lying, Stand, 1.f - Lie), Trail, Fly) - Pose.Head[B]);
        }
        else if (B == Bone[BHFootL] || B == Bone[BHFootR])
        {
            const FVector Rest = Pose.RestDir[B];
            Pose.Aim(B, Mix(FVector(1.f, 0.f, -.06f), Lie * (1.f - Fly), Rest, (1.f - Lie) * (1.f - Fly), FVector(-1.f, 0.f, -.2f), Fly));
        }
        else if (B == Bone[BToeL] || B == Bone[BToeR])
            Pose.Aim(B, Mix(FVector(1.f, 0.f, -.15f), 1.f - Fly, FVector(-1.f, 0.f, -.1f), Fly, FVector(1, 0, 0), 0.f));
        // The wings: folded along the flanks (their feathers hanging down them), raised half-open in warning, or beating.
        else if (B == Bone[BWing1L] || B == Bone[BWing2L] || B == Bone[BWing3L] || B == Bone[BWing1R] || B == Bone[BWing2R] || B == Bone[BWing3R])
        {
            const int32 S = (B == Bone[BWing1L] || B == Bone[BWing2L] || B == Bone[BWing3L]) ? 0 : 1;
            const int32 K = (B == Bone[BWing1L] || B == Bone[BWing1R]) ? 0 : (B == Bone[BWing2L] || B == Bone[BWing2R]) ? 1 : 2;
            const float Y = SideY[S];
            // (2026-12-07) Closer along the back: held out half their length they stood off the flanks as a box.
            const FVector Folded[3] = {FVector(-.7f, .22f * Y, .2f), FVector(-1.f, -.02f * Y, -.05f), FVector(-1.f, -.1f * Y, -.1f)};
            const FVector Raised[3] = {FVector(-.25f, .55f * Y, .8f), FVector(-.35f, .8f * Y, .4f), FVector(-.55f, .8f * Y, -.15f)};
            const float Phi = FMath::DegreesToRadians(FlapW * 42.f * FMath::Sin(FlapPhase - K * .4f) * (1.f + .2f * K) + (1.f - FlapW) * 7.f);
            const FVector Beat = FVector(-.07f - .1f * K, Y * FMath::Cos(Phi), FMath::Sin(Phi));
            // A shift: the folded wings lifted from the body a moment and settled; grooming lifts the groomed side.
            const float Lift = FMath::Max(ShiftW * .5f * (1.f + .3f * FMath::Sin(Clock * 22.f)), GroomW * .4f * (GroomSide * SideY[0] * Y > 0.f ? 1.f : 0.f));
            FVector F = Folded[K];
            F = Mix(F, 1.f - Lift, Raised[K], Lift, F, 0.f);
            Pose.Aim(B, Mix(F, Fold, Raised[K], Mant, Beat, Fly));
            if (Fly < 1.f)
            {
                // Their faces: the feathers (rest: back, -X) hang down the flank folded, back and down raised.
                const FVector Hang = Mix(FVector(-.2f, -.22f * Y, -1.f), Fold, FVector(-1.f, 0.f, -.6f), Mant, FVector(-1, 0, 0), 0.f);
                Pose.Roll(B, FVector(-1.f, 0.f, 0.f), Hang, 1.f - Fly);
            }
            Pose.Scale[B] = FMath::Lerp(1.f, K == 0 ? 1.f : K == 1 ? .85f : .7f, Fold);
        }
    }
    Pose.Apply(Body);
    if (Lie < .99f || Fly > 0.f) Block->SetRelativeLocation(FVector(-5.f, 0.f, 45.f + 40.f * (1.f - Lie) * (1.f - Fly)) * GScale);
}
