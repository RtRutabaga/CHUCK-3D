#include "CityAlligator.h"
#include "ChuckCharacter.h"
#include "FeySpores.h"
#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

// The sewer's radioactive alligator (Claude, 2026-12-10; docs/regions/CITY.md S4). See CityAlligator.h.
namespace
{
    TArray<TWeakObjectPtr<ACityAlligator>> GatorRegistry;
    // Bones posed each frame (SK_Alligator, Tools/build_city_alligator.py).
    enum EBone { Pelvis, Spine, Chest, Neck, Head, JawBone, ArmL, ForearmL, HandL, ArmR, ForearmR, HandR,
                 ThighL, ShinL, FootL, ThighR, ShinR, FootR, Tail0, Tail1, Tail2, Tail3, Tail4, Tail5, Tail6, Tail7, BoneCount };
    const TCHAR* BoneNames[] = { TEXT("pelvis"), TEXT("spine"), TEXT("chest"), TEXT("neck"), TEXT("head"), TEXT("jaw"),
        TEXT("arm_L"), TEXT("forearm_L"), TEXT("hand_L"), TEXT("arm_R"), TEXT("forearm_R"), TEXT("hand_R"),
        TEXT("thigh_L"), TEXT("shin_L"), TEXT("foot_L"), TEXT("thigh_R"), TEXT("shin_R"), TEXT("foot_R"),
        TEXT("tail_0"), TEXT("tail_1"), TEXT("tail_2"), TEXT("tail_3"), TEXT("tail_4"), TEXT("tail_5"), TEXT("tail_6"), TEXT("tail_7") };
    // Component axes: X forward, Y to a side, Z up. Pitch: a forward bone's tip down. Yaw: X toward +Y. Roll: +Y toward +Z.
    FQuat Pitch(float Degrees) { return FQuat(FVector::YAxisVector, FMath::DegreesToRadians(Degrees)); }
    FQuat Yaw(float Degrees) { return FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(Degrees)); }
    FQuat Roll(float Degrees) { return FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Degrees)); }
    constexpr float SnoutAhead = 150.f, TailBehind = 175.f;   // its body along its forward line (the slash's reach)
}

ACityAlligator::ACityAlligator()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(Radius, HalfHeight);
    auto* Move = GetCharacterMovement();
    Move->bRunPhysicsWithNoController = true;   // driven by its own Tick, no AI controller
    Move->bOrientRotationToMovement = true;
    Move->RotationRate = FRotator(0, 170, 0);   // a long body turns slowly
    Move->MaxWalkSpeed = LurkSpeed;
    Move->MaxFlySpeed = 300.f;
    Move->MaxAcceleration = 900;
    Move->BrakingDecelerationWalking = 900;
    Move->BrakingDecelerationFlying = 1500;
    Move->MaxStepHeight = 20;
    Move->SetWalkableFloorAngle(40);
    bUseControllerRotationYaw = false;
    GetMesh()->SetVisibility(false);
    Body = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(GetCapsuleComponent());
    Body->SetRelativeLocation(FVector(0, 0, -HalfHeight));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> GatorMesh(TEXT("/Game/Characters/Alligator/SK_Alligator.SK_Alligator"));
    Body->SetSkinnedAssetAndUpdate(GatorMesh.Object);
}

void ACityAlligator::BeginPlay()
{
    Super::BeginPlay();
    GatorRegistry.Add(this);
    Home = GetActorLocation(); HomeYaw = static_cast<float>(GetActorRotation().Yaw);
    LurkTarget = Home;
    NextGrowl = FMath::FRandRange(6.f, 12.f);
    auto Load = [](TArray<USoundBase*>& Set, const TCHAR* Stem, int32 Count)
    {
        for (int32 I = 0; I < Count; ++I)
            if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s_%02d.%s_%02d"), Stem, I, Stem, I))) Set.Add(Sound);
    };
    Load(HissSounds, TEXT("SFX_RaccoonGrowl"), 3); Load(SnapSounds, TEXT("SFX_BeholderSnap"), 2);
    Load(SplashSounds, TEXT("SFX_FeyBodySplash"), 6); Load(GrowlSounds, TEXT("SFX_FeyBeastGrowl"), 3);
    Attenuation = NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bAttenuate = true;
    Attenuation->Attenuation.bSpatialize = true;
    Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Attenuation->Attenuation.AttenuationShapeExtents = FVector(400.f, 0.f, 0.f);
    Attenuation->Attenuation.FalloffDistance = 2000.f;
    BoneIndex.Init(INDEX_NONE, BoneCount);
    SideSign.Init(1.f, BoneCount);
    if (const USkinnedAsset* Asset = Body->GetSkinnedAsset())
    {
        const FReferenceSkeleton& Ref = Asset->GetRefSkeleton();
        for (int32 I = 0; I < BoneCount; ++I) BoneIndex[I] = Ref.FindBoneIndex(BoneNames[I]);
        // which side each limb stands out to, from the reference pose in component space
        const TArray<FTransform>& RefPose = Ref.GetRefBonePose();
        TArray<FTransform> Space; Space.SetNum(Ref.GetNum());
        for (int32 B = 0; B < Ref.GetNum(); ++B) { const int32 P = Ref.GetParentIndex(B); Space[B] = P >= 0 ? RefPose[B] * Space[P] : RefPose[B]; }
        for (int32 I = ArmL; I <= FootR; ++I)
            if (BoneIndex[I] != INDEX_NONE) SideSign[I] = Space[BoneIndex[I]].GetLocation().Y >= 0.f ? 1.f : -1.f;
    }
}

void ACityAlligator::EndPlay(const EEndPlayReason::Type Reason)
{
    GatorRegistry.Remove(this);
    Super::EndPlay(Reason);
}

const TArray<TWeakObjectPtr<ACityAlligator>>& ACityAlligator::All()
{
    GatorRegistry.RemoveAll([](const TWeakObjectPtr<ACityAlligator>& Entry) { return !Entry.IsValid(); });
    return GatorRegistry;
}

const TCHAR* ACityAlligator::GetStateName() const
{
    static const TCHAR* Names[] = { TEXT("Lurk"), TEXT("Chase"), TEXT("Windup"), TEXT("Lunge"), TEXT("Recover"), TEXT("Hurt"), TEXT("Climb"), TEXT("Return"), TEXT("Dead"), TEXT("Shake") };
    return Names[static_cast<int32>(State)];
}

bool ACityAlligator::IsInWater() const
{
    return static_cast<float>(GetActorLocation().Z) - HalfHeight < WaterZ - 15.f;
}

float ACityAlligator::BodyGap(const FVector& From) const
{
    const FVector F = GetActorForwardVector().GetSafeNormal2D();
    const FVector C = GetActorLocation();
    const FVector2D A(C + F * SnoutAhead), B(C - F * TailBehind), P(From);
    const FVector2D D = B - A;
    const float T = FMath::Clamp(static_cast<float>(FVector2D::DotProduct(P - A, D) / FMath::Max(1., D.SizeSquared())), 0.f, 1.f);
    // half width: 28 cm over the body, thinner at the snout and the tail's end
    const float Half = T < .12f ? 12.f + 120.f * T : T > .55f ? FMath::Lerp(26.f, 6.f, (T - .55f) / .45f) : 28.f;
    return static_cast<float>(FVector2D::Distance(P, A + D * T)) - Half;
}

void ACityAlligator::SetState(EState NewState)
{
    State = NewState; StateTime = 0;
    GetCharacterMovement()->bOrientRotationToMovement = State == EState::Lurk || State == EState::Chase || State == EState::Return;
    if (State == EState::Windup) Play(HissSounds, .9f, .42f);
    if (State == EState::Lunge) { bBit = false; ++Snaps; }
}

void ACityAlligator::Play(const TArray<USoundBase*>& Set, float Volume, float Pitch)
{
    if (Set.Num()) UGameplayStatics::PlaySoundAtLocation(this, Set[FMath::RandRange(0, Set.Num() - 1)], GetActorLocation(), Volume, Pitch * FMath::FRandRange(.94f, 1.06f), 0.f, Attenuation);
}

void ACityAlligator::FaceToward(const FVector& Target, float DeltaSeconds, float Rate)
{
    const FVector To = (Target - GetActorLocation()).GetSafeNormal2D();
    if (To.IsNearlyZero()) return;
    SetActorRotation(FMath::RInterpTo(GetActorRotation(), To.Rotation(), DeltaSeconds, Rate));
}

void ACityAlligator::TakeSlash(const FVector& Swing)
{
    if (State == EState::Dead) return;
    ++HitsTaken;
    if (HitsTaken >= Health)
    {
        SetState(EState::Dead);
        Play(GrowlSounds, 1.f, .5f);
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->DisableMovement();
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return;
    }
    // a flinch and a growl; it does not stop coming (a zombie's durability: he cannot stun-lock it)
    if (State != EState::Lunge && State != EState::Climb) SetState(EState::Hurt);
    if (HitsTaken % 3 == 1) Play(GrowlSounds, .8f, .55f);
}

void ACityAlligator::ResetHome()
{
    SetActorHiddenInGame(false);
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    auto* Move = GetCharacterMovement();
    Move->SetMovementMode(MOVE_Walking);
    Move->StopMovementImmediately();
    SetActorLocationAndRotation(Home, FRotator(0, HomeYaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
    HitsTaken = 0; LurkTarget = Home; LurkPause = 0; bOverTop = false; AwayTime = 0;
    Jaw = Crouch = Stretch = Flinch = DeathRoll = Upright = ShakeYaw = ShakeLift = 0; Swim = Float = 1; bFlung = false;
    Body->SetRelativeScale3D(FVector(1.f));
    SetState(EState::Lurk);
}

bool ACityAlligator::FindClimb(const FVector& Target)
{
    const FVector Location = GetActorLocation();
    const float Feet = static_cast<float>(Location.Z) - HalfHeight;
    const FVector Dir = (Target - Location).GetSafeNormal2D();
    if (Dir.IsNearlyZero()) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(GatorClimb), false, this);
    if (APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0)) Q.AddIgnoredActor(Player);
    FHitResult Face;
    const FVector Low = Location + FVector(0, 0, 4.f);
    // its snout reaches the wall first: look as far ahead as it
    if (!GetWorld()->LineTraceSingleByChannel(Face, Low, Low + Dir * (Radius + 130.f), ECC_Visibility, Q)) return false;
    if (FMath::Abs(Face.ImpactNormal.Z) > .4f) return false;
    const FVector In = -FVector(Face.ImpactNormal.X, Face.ImpactNormal.Y, 0).GetSafeNormal();
    const FVector Probe = Face.ImpactPoint + In * 40.f;
    FHitResult Top;
    if (!GetWorld()->LineTraceSingleByChannel(Top, FVector(Probe.X, Probe.Y, Feet + ClimbMax + 40.f), FVector(Probe.X, Probe.Y, Feet + 10.f), ECC_Visibility, Q)) return false;
    const float Rise = static_cast<float>(Top.ImpactPoint.Z) - Feet;
    if (Top.ImpactNormal.Z < .7f || Rise < 30.f || Rise > ClimbMax) return false;
    ClimbNormal = -In; ClimbTop = static_cast<float>(Top.ImpactPoint.Z);
    return true;
}

void ACityAlligator::Drip()
{
    // green drips off it when it is out of the sludge (CITY.md: "green drips"): a few glowing grains falling from its flanks
    if (AFeySpores* Fx = AFeySpores::Get(GetWorld()))
    {
        const FVector F = GetActorForwardVector(), Rt = GetActorRightVector();
        const FVector At = GetActorLocation() + F * FMath::FRandRange(-120.f, 90.f) + Rt * (FMath::RandBool() ? 26.f : -26.f) + FVector(0, 0, 2.f);
        Fx->Puff(At, 3, 20.f, FLinearColor(.35f, 1.f, .2f), -160.f, 0, 0.f);
    }
}

void ACityAlligator::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    StateTime += DeltaSeconds;
    auto* Move = GetCharacterMovement();
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (Chuck && Chuck->GetResetGeneration() != SeenGeneration)
    {
        const bool bFirst = SeenGeneration == MAX_uint32;
        SeenGeneration = Chuck->GetResetGeneration();
        if (!bFirst) ResetHome();
    }
    if (State == EState::Dead)
    {
        if (StateTime >= 3.f && !IsHidden()) SetActorHiddenInGame(true);
        UpdatePose(DeltaSeconds);
        return;
    }
    const FVector Location = GetActorLocation();
    const float Feet = static_cast<float>(Location.Z) - HalfHeight;
    const bool bWater = IsInWater();
    if (bWater != bWasInWater && StateTime > .2f) { Play(SplashSounds, .8f, .7f); bWasInWater = bWater; }
    float Distance = 1e6f, Up = 1e6f;
    FVector ToChuck = FVector::ZeroVector;
    bool bInRange = false;
    if (Chuck)
    {
        ToChuck = Chuck->GetActorLocation() - Location;
        Distance = static_cast<float>(ToChuck.Size2D());
        Up = static_cast<float>(Chuck->GetActorLocation().Z - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()) - Feet;
        bInRange = Range.bIsValid ? Range.IsInside(FVector2D(Chuck->GetActorLocation())) : true;
    }
    const bool bPresent = Chuck && !Chuck->IsAstral() && Up > -100.f && bInRange;
    // can reach him: on its level, or over it by the channel's side (from the water it snaps at the bridge and the stones)
    const bool bReach = Up > -60.f && Up < (bWater ? 150.f : 60.f);
    Move->MaxWalkSpeed = State == EState::Lurk ? LurkSpeed : bWater ? WaterSpeed : LandSpeed;
    if (!bWater && Move->IsMovingOnGround()) { NextDrip -= DeltaSeconds; if (NextDrip <= 0.f) { Drip(); NextDrip = FMath::FRandRange(.25f, .6f); } }
    switch (State)
    {
    case EState::Lurk:
    {
        if (bPresent && Distance < NoticeRange && Up < 200.f) { Play(HissSounds, .7f, .4f); SetState(EState::Chase); AwayTime = 0; break; }
        NextGrowl -= DeltaSeconds;
        if (NextGrowl <= 0) { Play(GrowlSounds, .35f, .45f); NextGrowl = FMath::FRandRange(9.f, 16.f); }
        if (LurkPause > 0) { LurkPause -= DeltaSeconds; break; }
        const FVector To = LurkTarget - Location;
        if (To.Size2D() < 30.f || StateTime > 9.f)
        {
            LurkPause = FMath::FRandRange(2.f, 5.f);
            LurkTarget = Home + FVector(FMath::FRandRange(-450.f, 450.f), FMath::FRandRange(-120.f, 120.f), 0);
            StateTime = 0;
        }
        else AddMovementInput(To.GetSafeNormal2D(), 1.f);
        break;
    }
    case EState::Chase:
    {
        // out of its reach (up high, away down the hall, out of its stretch) for a while: it gives up
        const bool bAway = !bPresent || Distance > LoseRange || Up > 200.f;
        AwayTime = bAway ? AwayTime + DeltaSeconds : FMath::Max(0.f, AwayTime - DeltaSeconds);
        if (AwayTime > 2.5f) { SetState(EState::Return); break; }
        if (!Chuck) break;
        if (bReach && Distance <= StrikeRange)
        {
            const float Facing = static_cast<float>(FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), ToChuck.GetSafeNormal2D()));
            if (Facing > .75f) { SetState(EState::Windup); break; }
            FaceToward(Chuck->GetActorLocation(), DeltaSeconds, 4.f);
            break;
        }
        if (bWater && Up > 60.f && Up < 200.f && Distance < 420.f && Move->IsMovingOnGround() && FindClimb(Chuck->GetActorLocation()))
        {
            Move->SetMovementMode(MOVE_Flying);
            SetActorRotation((-ClimbNormal).Rotation());
            bOverTop = false; ++HaulOuts;
            SetState(EState::Climb);
            break;
        }
        AddMovementInput(ToChuck.GetSafeNormal2D(), 1.f);
        break;
    }
    case EState::Climb:
        if (!bOverTop)
        {
            Move->Velocity = -ClimbNormal * 70.f + FVector(0, 0, ClimbSpeed);
            if (Feet >= ClimbTop + 3.f) { bOverTop = true; StateTime = 0; }
            else if (StateTime > ClimbMax / ClimbSpeed + 1.5f) { Move->SetMovementMode(MOVE_Falling); SetState(EState::Chase); }
        }
        else
        {
            Move->Velocity = -ClimbNormal * 200.f + FVector(0, 0, 20.f);
            if (StateTime >= .55f) { Move->SetMovementMode(MOVE_Falling); SetState(EState::Chase); }
        }
        break;
    case EState::Return:
    {
        // back to the channel and home along it (over the edge if need be); the chase again if he comes back near
        if (bPresent && Distance < NoticeRange * .6f && Up < 150.f && StateTime > 1.5f) { SetState(EState::Chase); AwayTime = 0; break; }
        const FVector To = Home - Location;
        if (To.Size2D() < 60.f || StateTime > 30.f) { LurkTarget = Home; SetState(EState::Lurk); break; }
        AddMovementInput(To.GetSafeNormal2D(), .8f);
        break;
    }
    case EState::Windup:
        if (Chuck) FaceToward(Chuck->GetActorLocation(), DeltaSeconds, 6.f);
        if (StateTime >= WindupTime)
        {
            LungeDirection = GetActorForwardVector().GetSafeNormal2D();
            SetState(EState::Lunge);
        }
        break;
    case EState::Lunge:
        Move->Velocity = FVector(LungeDirection.X * LungeSpeed, LungeDirection.Y * LungeSpeed, Move->Velocity.Z);
        if (!bBit && StateTime >= .14f)
        {
            bBit = true;
            Play(SnapSounds, 1.f, .6f);
            if (Chuck && bReach && Distance <= BiteRange && FVector::DotProduct(LungeDirection, ToChuck.GetSafeNormal2D()) > .6f)
            {
                // (2026-12-13) the first snap that lands and every other one after: it seizes him (from the sludge too: it
                // flings him on ahead, out over the walk)
                const bool bGrab = (bAlwaysGrab || Landed % 2 == 0) && Chuck->BeginMouthHeld(this);
                if (bGrab)
                {
                    ++Landed; ++Bites; ++Grabs; bFlung = false; MouthLast = FVector::ZeroVector;
                    Chuck->MouthBite(Bite);
                    Play(GrowlSounds, 1.f, .5f);
                    Move->StopMovementImmediately();
                    SetState(EState::Shake);
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_GRAB grabs=%d sanity=%d"), Grabs, Chuck->GetSanity());
                    UpdatePose(DeltaSeconds);
                    return;
                }
                if (Chuck->TakeBite(Location + LungeDirection * 100.f, Bite, true)) { ++Bites; ++Landed; }
            }
        }
        if (StateTime >= LungeTime) SetState(EState::Recover);
        break;
    case EState::Recover:
        if (Chuck) FaceToward(Chuck->GetActorLocation(), DeltaSeconds, 3.f);
        // (after a fling it lets him get up off the floor before it comes again)
        if (StateTime >= RecoverTime + (bFlung ? 1.6f : 0.f)) { bFlung = false; SetState(EState::Chase); }
        break;
    case EState::Hurt:
        if (StateTime >= .35f) SetState(EState::Chase);
        break;
    case EState::Dead:
        break;
    case EState::Shake:
        Move->Velocity = FVector(0, 0, Move->Velocity.Z);
        TickShake(Chuck, DeltaSeconds);
        break;
    }
    UpdatePose(DeltaSeconds);
}

void ACityAlligator::TickShake(AChuckCharacter* Chuck, float DeltaSeconds)
{
    // up, a hard shaking (the head and neck thrown side to side, the turns quickest through the middle), a wind-back to one
    // side, the whip the other way and the let-go part way through it
    const float T = StateTime, Shake0 = ShakeLiftTime, Shake1 = Shake0 + ShakeTime, Wind1 = Shake1 + FlingWind, Whip1 = Wind1 + FlingWhip;
    ShakeLift = FMath::SmoothStep(0.f, Shake0, T);
    if (T < Shake0) ShakeYaw = 0.f;
    else if (T < Shake1)
    {
        const float U = T - Shake0, Env = FMath::SmoothStep(0.f, .15f, U) * (1.f - .3f * FMath::SmoothStep(ShakeTime - .2f, ShakeTime, U));
        ShakeYaw = ShakeYawMax * Env * FMath::Sin(UE_TWO_PI * ShakeHz * U);
    }
    else if (T < Wind1) ShakeYaw = FMath::Lerp(ShakeYaw, -50.f, FMath::Min(1.f, DeltaSeconds * 18.f));
    else ShakeYaw = FMath::Lerp(-50.f, 55.f, FMath::SmoothStep(0.f, 1.f, (T - Wind1) / FlingWhip));
    // a growl and the jaws' clatter each way of the shake
    if (T >= Shake0 && T < Shake1 && FMath::Fmod(T - Shake0, 1.f / ShakeHz) < DeltaSeconds) Play(SnapSounds, .55f, .5f);
    // his middle in its jaws: from the head bone out along the snout (as posed last frame)
    const FVector Head = Body->GetBoneLocation(TEXT("head")), Neck = Body->GetBoneLocation(TEXT("neck"));
    FVector Dir = (Head - Neck).GetSafeNormal2D();
    if (Dir.IsNearlyZero()) Dir = GetActorForwardVector();
    const FVector Mouth = Head + Dir * 46.f + FVector(0, 0, -8.f + 30.f * ShakeLift);   // (between the jaws, under the head bone)
    const FVector MouthVel = MouthLast.IsZero() ? FVector::ZeroVector : (Mouth - MouthLast) / FMath::Max(DeltaSeconds, 1e-3f);
    MouthLast = Mouth;
    const bool bHolding = Chuck && Chuck->IsMouthHeld();
    if (bHolding && !bFlung)
    {
        Chuck->SetMouthHold(Mouth, Dir.Rotation().Yaw, DeltaSeconds);
        if (T >= Wind1 + FlingWhip * .6f)
        {
            // flung across the head's whip and a little ahead
            const FVector Out = (MouthVel.GetSafeNormal2D() * .6f + GetActorForwardVector()).GetSafeNormal2D();
            Chuck->ThrowFromMouth(Out * FlingSpeed + FVector(0, 0, FlingUp));
            bFlung = true; ++Flings;
            Play(HissSounds, .8f, .5f);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_FLING flings=%d dir=%s sanity=%d"), Flings, *Out.ToCompactString(), Chuck->GetSanity());
        }
    }
    if (T >= Whip1 + .15f || (!bHolding && !bFlung && T > .1f))
    {
        ShakeYaw = 0.f;
        SetState(EState::Recover);
    }
}

void ACityAlligator::UpdatePose(float DeltaSeconds)
{
    if (!Body->GetSkinnedAsset() || BoneIndex.Contains(INDEX_NONE)) return;
    const float Now = GetWorld()->GetTimeSeconds();
    const bool bClimbing = State == EState::Climb && !bOverTop;
    const bool bWater = IsInWater() && !bClimbing;
    const float Speed = static_cast<float>(bClimbing ? FMath::Abs(GetVelocity().Z) : GetVelocity().Size2D());
    const float Amp = State == EState::Dead ? 0.f : FMath::Clamp(Speed / 160.f, 0.f, 1.f);
    GaitPhase = FMath::Frac(GaitPhase + Speed * DeltaSeconds / (bWater ? 140.f : 75.f + .15f * Speed));
    SidePhase = FMath::Frac(SidePhase + DeltaSeconds * (bWater ? .25f + Amp * .9f : .15f));
    auto Ease = [DeltaSeconds](float& Value, float Target, float Rate) { Value = FMath::FInterpTo(Value, Target, DeltaSeconds, Rate); };
    // the jaws: wide in the tell, shut hard in the snap; a slow gape when it lies still
    const float Gape = State == EState::Lurk && Speed < 10.f ? 6.f * FMath::Max(0.f, FMath::Sin(Now * .3f + GetUniqueID())) : 0.f;
    Ease(Jaw, State == EState::Shake ? 16.f : State == EState::Windup ? 38.f : State == EState::Lunge && StateTime < .1f ? 44.f : State == EState::Hurt ? 14.f : Gape, State == EState::Lunge ? 40.f : 9.f);
    Ease(Crouch, State == EState::Windup ? 1.f : 0.f, 7.f);
    Ease(Stretch, State == EState::Lunge ? 1.f : 0.f, 16.f);
    Ease(Flinch, State == EState::Hurt && StateTime < .25f ? 1.f : 0.f, 16.f);
    Ease(DeathRoll, State == EState::Dead ? 1.f : 0.f, 3.f);
    Ease(Swim, bWater ? 1.f : 0.f, 5.f);
    Ease(Float, bWater ? 1.f : 0.f, 3.f);
    Ease(Upright, bClimbing ? 1.f : 0.f, 10.f);
    const float W = UE_TWO_PI * GaitPhase;
    const float Land = 1.f - Swim;
    TArray<FQuat> Delta; Delta.Init(FQuat::Identity, BoneCount);
    // The body's side-to-side wave (a walking crocodilian bends its spine with each stride); the head held level against it.
    const float Bend = Land * 7.f * Amp * FMath::Sin(W) + Swim * 4.f * FMath::Sin(UE_TWO_PI * SidePhase);
    Delta[Pelvis] = Yaw(-Bend * .6f);
    Delta[Spine] = Yaw(Bend) * Pitch(-6.f * Upright);
    Delta[Chest] = Yaw(Bend * .6f + 10.f * Flinch) * Pitch(-8.f * Upright);
    if (State != EState::Shake) { Ease(ShakeYaw, 0.f, 8.f); Ease(ShakeLift, 0.f, 6.f); }
    Delta[Neck] = Yaw(-Bend * 1.2f + ShakeYaw * .45f) * Pitch(-6.f * Crouch - 8.f * Upright + 4.f * Stretch - 16.f * ShakeLift);
    Delta[Head] = Yaw(-Bend * .5f + ShakeYaw * .55f) * Pitch(-Jaw * .35f - 4.f * Crouch + 3.f * Flinch - 10.f * ShakeLift);
    Delta[JawBone] = Pitch(Jaw * .65f);
    for (int32 Side = 0; Side < 2; ++Side)
    {
        // diagonal pairs: the front left with the hind right
        const float Front = W + (Side == 0 ? 0.f : PI), Hind = W + (Side == 0 ? PI : 0.f);
        const int32 Arm = Side == 0 ? ArmL : ArmR, Forearm = Side == 0 ? ForearmL : ForearmR, Hand = Side == 0 ? HandL : HandR;
        const int32 Thigh = Side == 0 ? ThighL : ThighR, Shin = Side == 0 ? ShinL : ShinR, Foot = Side == 0 ? FootL : FootR;
        const float S = SideSign[Arm];
        // sprawled: the upper limb swings forward and back about the vertical (yaw), lifts by rolling up off the floor;
        // swimming, the legs fold back along the flanks; the tell and the climb set the forelegs wide and forward
        const float ArmSwing = Land * 28.f * Amp * FMath::Cos(Front);
        const float ArmLift = Land * 18.f * Amp * FMath::Max(0.f, FMath::Sin(Front));
        Delta[Arm] = Yaw(-S * (ArmSwing - 55.f * Swim + 14.f * Crouch + 30.f * Upright)) * Roll(S * (ArmLift + 25.f * Swim - 30.f * DeathRoll));
        Delta[Forearm] = Roll(S * (-10.f * Land * Amp * FMath::Max(0.f, FMath::Sin(Front)) - 40.f * Swim));
        Delta[Hand] = Pitch(-20.f * Land * Amp * FMath::Max(0.f, FMath::Sin(Front)));
        const float LegSwing = Land * 30.f * Amp * FMath::Cos(Hind);
        const float LegLift = Land * 20.f * Amp * FMath::Max(0.f, FMath::Sin(Hind));
        const float Ts = SideSign[Thigh];
        Delta[Thigh] = Yaw(-Ts * (LegSwing - 70.f * Swim - 12.f * Stretch)) * Roll(Ts * (LegLift + 20.f * Swim - 30.f * DeathRoll));
        Delta[Shin] = Roll(Ts * (-12.f * Land * Amp * FMath::Max(0.f, FMath::Sin(Hind)) - 35.f * Swim));
        Delta[Foot] = Pitch(-24.f * Land * Amp * FMath::Max(0.f, FMath::Sin(Hind)));
    }
    // The tail: an S-wave from its root, sculling hard when it swims, lashing in the tell, dragging behind on land.
    const float Scull = Swim * (8.f + 20.f * Amp), Drag = Land * (5.f + 6.f * Amp);
    for (int32 I = 0; I < 8; ++I)
    {
        const float Ph = (Swim > .5f ? UE_TWO_PI * SidePhase * 3.f : W) - I * .55f;
        const float Lash = 10.f * Crouch * FMath::Sin(Now * 9.f - I * .7f);
        Delta[Tail0 + I] = Yaw((Scull + Drag) * FMath::Sin(Ph) * (.35f + I * .1f) + Lash) * Pitch(I < 3 ? 2.f * Land - 3.f * Upright : .5f);
    }
    const FReferenceSkeleton& Ref = Body->GetSkinnedAsset()->GetRefSkeleton();
    const TArray<FTransform>& RefPose = Ref.GetRefBonePose();
    const int32 Count = Ref.GetNum();
    TArray<FTransform> Space; Space.SetNum(Count);
    TArray<int32> Which; Which.Init(INDEX_NONE, Count);
    for (int32 I = 0; I < BoneCount; ++I) Which[BoneIndex[I]] = I;
    for (int32 B = 0; B < Count; ++B)
    {
        const int32 Parent = Ref.GetParentIndex(B);
        Space[B] = Parent >= 0 ? RefPose[B] * Space[Parent] : RefPose[B];
        if (Which[B] != INDEX_NONE) Space[B].SetRotation(Delta[Which[B]] * Space[B].GetRotation());
        Body->SetBoneTransformByName(Ref.GetBoneName(B), Space[B], EBoneSpaces::ComponentSpace);
    }
    Body->MarkRefreshTransformDirty();
    // Whole body: afloat in the sludge (only the back, the eyes and the snout's tip over it, bobbing), nose up the
    // channel's side as it hauls out, low in the tell, the snap's thrust, rolled belly up and sinking when dead.
    const float Sink = State == EState::Dead ? FMath::Clamp((StateTime - 2.f) / 1.f, 0.f, 1.f) : 0.f;
    const float Afloat = Float * (WaterZ - 19.f - (static_cast<float>(GetActorLocation().Z) - HalfHeight));
    const float Bob = Float * 1.5f * FMath::Sin(Now * 1.3f + GetUniqueID());
    Body->SetRelativeLocation(FVector(30.f * Stretch - 8.f * Flinch, 0, -HalfHeight + FMath::Max(0.f, Afloat) + Bob - 6.f * Crouch - 20.f * Sink + 10.f * DeathRoll));
    Body->SetRelativeRotation(FRotator(40.f * Upright + 9.f * ShakeLift, 0, 170.f * DeathRoll));
    Body->SetRelativeScale3D(FVector(1.f - Sink * .9f));
}

ACityAlligator* ACityAlligator::PlaceAt(UWorld* World, const FVector& Above, float Yaw)
{
    FHitResult Hit;
    if (!World->LineTraceSingleByChannel(Hit, Above, Above - FVector(0, 0, 600.f), ECC_Visibility) || Hit.ImpactNormal.Z < .8f) return nullptr;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    return World->SpawnActor<ACityAlligator>(Hit.ImpactPoint + FVector(0, 0, HalfHeight + 1.f), FRotator(0, Yaw, 0), Params);
}
