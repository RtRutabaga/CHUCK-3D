#include "CityRaccoon.h"
#include "ChuckCharacter.h"
#include "CitySetting.h"
#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

// The night city's raccoons (Claude, 2026-12-09; docs/regions/CITY.md building order 5). See CityRaccoon.h.
namespace
{
    TArray<TWeakObjectPtr<ACityRaccoon>> RaccoonRegistry;
    // Bones posed each frame (SK_Raccoon, Tools/build_city_raccoon.py: the rat's names).
    enum EBone { Pelvis, Spine, Chest, Neck, Head, ArmL, ForearmL, HandL, ArmR, ForearmR, HandR,
                 ThighL, ShinL, FootL, ThighR, ShinR, FootR, Tail0, Tail1, Tail2, Tail3, Tail4, Tail5, BoneCount };
    const TCHAR* BoneNames[] = { TEXT("pelvis"), TEXT("spine"), TEXT("chest"), TEXT("neck"), TEXT("head"),
        TEXT("arm_L"), TEXT("forearm_L"), TEXT("hand_L"), TEXT("arm_R"), TEXT("forearm_R"), TEXT("hand_R"),
        TEXT("thigh_L"), TEXT("shin_L"), TEXT("foot_L"), TEXT("thigh_R"), TEXT("shin_R"), TEXT("foot_R"),
        TEXT("tail_0"), TEXT("tail_1"), TEXT("tail_2"), TEXT("tail_3"), TEXT("tail_4"), TEXT("tail_5") };
    // Component axes: X forward, Y right, Z up. A positive pitch swings a hanging limb backward and tips a forward bone down.
    FQuat Pitch(float Degrees) { return FQuat(FVector::YAxisVector, FMath::DegreesToRadians(Degrees)); }
    FQuat Yaw(float Degrees) { return FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(Degrees)); }
    constexpr float Pitched = .66f;   // the rat's sounds, lower: a bigger animal
}

ACityRaccoon::ACityRaccoon()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(20.f, HalfHeight);
    auto* Move = GetCharacterMovement();
    Move->bRunPhysicsWithNoController = true;   // driven by its own Tick, no AI controller
    Move->bOrientRotationToMovement = true;
    Move->RotationRate = FRotator(0, 600, 0);
    Move->MaxWalkSpeed = RoamSpeed;
    Move->MaxFlySpeed = 400.f;
    Move->MaxAcceleration = 1600;
    Move->BrakingDecelerationWalking = 1600;
    Move->BrakingDecelerationFlying = 2000;
    Move->MaxStepHeight = 12;
    Move->SetWalkableFloorAngle(45);
    bUseControllerRotationYaw = false;
    GetMesh()->SetVisibility(false);
    Body = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(GetCapsuleComponent());
    Body->SetRelativeLocation(FVector(0, 0, -HalfHeight));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> RaccoonMesh(TEXT("/Game/Characters/Raccoon/SK_Raccoon.SK_Raccoon"));
    Body->SetSkinnedAssetAndUpdate(RaccoonMesh.Object);
}

void ACityRaccoon::BeginPlay()
{
    Super::BeginPlay();
    RaccoonRegistry.Add(this);
    Home = GetActorLocation(); HomeYaw = static_cast<float>(GetActorRotation().Yaw);
    RoamTarget = Home;
    NextChitter = FMath::FRandRange(1.f, 5.f);
    auto Load = [](TArray<USoundBase*>& Set, const TCHAR* Stem, int32 Count)
    {
        for (int32 I = 0; I < Count; ++I)
            if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s_%02d.%s_%02d"), Stem, I, Stem, I))) Set.Add(Sound);
    };
    Load(ChitterSounds, TEXT("SFX_RatChitter"), 3); Load(HissSounds, TEXT("SFX_RaccoonGrowl"), 3);   // (recorded: a cat's growl, raised; Tools/build_city_recorded_sfx.py)
    Load(BiteSounds, TEXT("SFX_RatBite"), 2); Load(HurtSounds, TEXT("SFX_RatHurt"), 2); Load(DeathSounds, TEXT("SFX_RatDeath"), 1);
    Attenuation = NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bAttenuate = true;
    Attenuation->Attenuation.bSpatialize = true;
    Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Attenuation->Attenuation.AttenuationShapeExtents = FVector(250.f, 0.f, 0.f);
    Attenuation->Attenuation.FalloffDistance = 1200.f;
    BoneIndex.Init(INDEX_NONE, BoneCount);
    if (const USkinnedAsset* Asset = Body->GetSkinnedAsset())
        for (int32 I = 0; I < BoneCount; ++I) BoneIndex[I] = Asset->GetRefSkeleton().FindBoneIndex(BoneNames[I]);
}

void ACityRaccoon::EndPlay(const EEndPlayReason::Type Reason)
{
    RaccoonRegistry.Remove(this);
    Super::EndPlay(Reason);
}

const TArray<TWeakObjectPtr<ACityRaccoon>>& ACityRaccoon::All()
{
    RaccoonRegistry.RemoveAll([](const TWeakObjectPtr<ACityRaccoon>& Entry) { return !Entry.IsValid(); });
    return RaccoonRegistry;
}

const TCHAR* ACityRaccoon::GetStateName() const
{
    static const TCHAR* Names[] = { TEXT("Roam"), TEXT("Chase"), TEXT("Windup"), TEXT("Lunge"), TEXT("Recover"), TEXT("Hurt"), TEXT("Climb"), TEXT("Wait"), TEXT("Dead") };
    return Names[static_cast<int32>(State)];
}

void ACityRaccoon::SetState(EState NewState)
{
    State = NewState; StateTime = 0;
    GetCharacterMovement()->bOrientRotationToMovement = State == EState::Roam || State == EState::Chase;
    if (State == EState::Windup) Play(HissSounds, .7f, 1.f);
    if (State == EState::Lunge) bBit = false;
}

void ACityRaccoon::Play(const TArray<USoundBase*>& Set, float Volume, float Pitch)
{
    if (Set.Num()) UGameplayStatics::PlaySoundAtLocation(this, Set[FMath::RandRange(0, Set.Num() - 1)], GetActorLocation(), Volume, (Pitch > 0.f ? Pitch : Pitched) * FMath::FRandRange(.94f, 1.06f), 0.f, Attenuation);
}

void ACityRaccoon::FaceToward(const FVector& Target, float DeltaSeconds, float Rate)
{
    const FVector To = (Target - GetActorLocation()).GetSafeNormal2D();
    if (To.IsNearlyZero()) return;
    SetActorRotation(FMath::RInterpTo(GetActorRotation(), To.Rotation(), DeltaSeconds, Rate));
}

void ACityRaccoon::TakeSlash(const FVector& Swing)
{
    if (State == EState::Dead) return;
    ++HitsTaken;
    if (State == EState::Climb) GetCharacterMovement()->SetMovementMode(MOVE_Falling);   // knocked off the face
    if (HitsTaken >= Health)
    {
        SetState(EState::Dead);
        Play(DeathSounds, .7f);
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->DisableMovement();
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return;
    }
    SetState(EState::Hurt);
    Play(HurtSounds, .65f);
    LaunchCharacter(Swing.GetSafeNormal2D() * 220.f + FVector(0, 0, 120.f), true, true);
}

void ACityRaccoon::ResetHome()
{
    SetActorHiddenInGame(false);
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    auto* Move = GetCharacterMovement();
    Move->SetMovementMode(MOVE_Walking);
    Move->StopMovementImmediately();
    SetActorLocationAndRotation(Home, FRotator(0, HomeYaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
    HitsTaken = 0; RoamTarget = Home; RoamPause = 0; bOverTop = false;
    Crouch = Stretch = Flinch = DeathRoll = Rear = Upright = 0;
    Body->SetRelativeScale3D(FVector(1.f));
    SetState(EState::Roam);
}

bool ACityRaccoon::FindClimb(const FVector& Target)
{
    const FVector Location = GetActorLocation();
    const float Feet = static_cast<float>(Location.Z) - HalfHeight;
    const FVector Dir = (Target - Location).GetSafeNormal2D();
    if (Dir.IsNearlyZero()) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(RaccoonClimb), false, this);
    if (APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0)) Q.AddIgnoredActor(Player);
    FHitResult Face;
    const FVector Low = Location + FVector(0, 0, 8.f);
    if (!GetWorld()->LineTraceSingleByChannel(Face, Low, Low + Dir * (HitRadius + 40.f), ECC_Visibility, Q)) return false;
    if (FMath::Abs(Face.ImpactNormal.Z) > .4f) return false;
    const FVector In = -FVector(Face.ImpactNormal.X, Face.ImpactNormal.Y, 0).GetSafeNormal();
    const FVector Probe = Face.ImpactPoint + In * 18.f;
    FHitResult Top;
    if (!GetWorld()->LineTraceSingleByChannel(Top, FVector(Probe.X, Probe.Y, Feet + ClimbMax + 40.f), FVector(Probe.X, Probe.Y, Feet + 10.f), ECC_Visibility, Q)) return false;
    const float Rise = static_cast<float>(Top.ImpactPoint.Z) - Feet;
    if (Top.ImpactNormal.Z < .7f || Rise < 20.f || Rise > ClimbMax) return false;
    ClimbNormal = -In; ClimbTop = static_cast<float>(Top.ImpactPoint.Z);
    return true;
}

void ACityRaccoon::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    StateTime += DeltaSeconds;
    auto* Move = GetCharacterMovement();
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    // He died (or was moved by a spot or a test): everyone home, the dead alive again.
    if (Chuck && Chuck->GetResetGeneration() != SeenGeneration)
    {
        const bool bFirst = SeenGeneration == MAX_uint32;
        SeenGeneration = Chuck->GetResetGeneration();
        if (!bFirst) ResetHome();
    }
    if (State == EState::Dead)
    {
        if (StateTime >= 2.4f && !IsHidden()) SetActorHiddenInGame(true);
        UpdatePose(DeltaSeconds);
        return;
    }
    const FVector Location = GetActorLocation();
    const float Feet = static_cast<float>(Location.Z) - HalfHeight;
    float Distance = 1e6f, Up = 1e6f;
    FVector ToChuck = FVector::ZeroVector;
    if (Chuck)
    {
        ToChuck = Chuck->GetActorLocation() - Location;
        Distance = static_cast<float>(ToChuck.Size2D());
        Up = static_cast<float>(Chuck->GetActorLocation().Z - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()) - Feet;
    }
    const bool bPresent = Chuck && !Chuck->IsAstral() && Up > -400.f;
    const bool bLevel = FMath::Abs(Up) < 55.f;
    switch (State)
    {
    case EState::Roam:
    {
        Move->MaxWalkSpeed = RoamSpeed;
        if (bPresent && Distance < NoticeRange && Up > -55.f && Up < ClimbMax + 40.f) { SetState(EState::Chase); break; }
        NextChitter -= DeltaSeconds;
        if (NextChitter <= 0) { Play(ChitterSounds, .4f); NextChitter = FMath::FRandRange(3.f, 7.f); }
        if (RoamPause > 0) { RoamPause -= DeltaSeconds; break; }
        const FVector To = RoamTarget - Location;
        if (To.Size2D() < 14.f || StateTime > 5.f)
        {
            RoamPause = FMath::FRandRange(1.2f, 3.f);
            const FVector2D Off = FMath::RandPointInCircle(150.f);
            RoamTarget = Home + FVector(Off.X, Off.Y, 0);
            StateTime = 0;
        }
        else AddMovementInput(To.GetSafeNormal2D(), 1.f);
        break;
    }
    case EState::Chase:
        Move->MaxWalkSpeed = ChaseSpeed;
        if (!bPresent || Distance > LoseRange) { RoamTarget = Home; SetState(EState::Roam); break; }
        if (bLevel)
        {
            if (Distance <= StrikeRange) { SetState(EState::Windup); break; }
            AddMovementInput(ToChuck.GetSafeNormal2D(), 1.f);
        }
        else if (Up > 0.f)
        {
            // He is up on something: climb after him, or wait under him.
            if (Up > ClimbMax + 40.f) { SetState(EState::Wait); break; }
            if (Move->IsMovingOnGround() && FindClimb(Chuck->GetActorLocation()))
            {
                Move->SetMovementMode(MOVE_Flying);
                SetActorRotation((-ClimbNormal).Rotation());
                bOverTop = false; ++Climbs;
                SetState(EState::Climb);
                break;
            }
            if (Distance < 45.f) { SetState(EState::Wait); break; }
            AddMovementInput(ToChuck.GetSafeNormal2D(), 1.f);
        }
        else AddMovementInput(ToChuck.GetSafeNormal2D(), 1.f);   // below: after him, off the edge if need be
        break;
    case EState::Climb:
        if (!bOverTop)
        {
            Move->Velocity = -ClimbNormal * 60.f + FVector(0, 0, ClimbSpeed);
            if (Feet >= ClimbTop + 3.f) { bOverTop = true; StateTime = 0; }
            else if (StateTime > ClimbMax / ClimbSpeed + 1.5f) { Move->SetMovementMode(MOVE_Falling); SetState(EState::Chase); }   // stuck under a lip: drop
        }
        else
        {
            Move->Velocity = -ClimbNormal * 170.f + FVector(0, 0, 25.f);
            if (StateTime >= .3f) { Move->SetMovementMode(MOVE_Falling); SetState(EState::Chase); }
        }
        break;
    case EState::Wait:
        // Sat up under him, looking up; back to it if he comes down or within reach, home after a while.
        if (Chuck) FaceToward(Chuck->GetActorLocation(), DeltaSeconds, 6.f);
        if (!bPresent || Distance > LoseRange || StateTime > 5.f) { RoamTarget = Home; SetState(EState::Roam); break; }
        if (bLevel || (Up > 0.f && Up < ClimbMax + 40.f && Distance > 60.f && StateTime > .6f)) SetState(EState::Chase);
        break;
    case EState::Windup:
        if (Chuck) FaceToward(Chuck->GetActorLocation(), DeltaSeconds, 12.f);
        if (StateTime >= WindupTime)
        {
            LungeDirection = GetActorForwardVector().GetSafeNormal2D();
            SetState(EState::Lunge);
        }
        break;
    case EState::Lunge:
        Move->Velocity = FVector(LungeDirection.X * LungeSpeed, LungeDirection.Y * LungeSpeed, Move->Velocity.Z);
        if (!bBit && StateTime >= .12f)
        {
            bBit = true;
            Play(BiteSounds, .65f);
            if (Chuck && bLevel && Distance <= BiteRange && FVector::DotProduct(LungeDirection, ToChuck.GetSafeNormal2D()) > .3f
                && Chuck->TakeBite(Location, 1, true)) ++Bites;
        }
        if (StateTime >= LungeTime) SetState(EState::Recover);
        break;
    case EState::Recover:
        if (Chuck)
        {
            FaceToward(Chuck->GetActorLocation(), DeltaSeconds, 8.f);
            Move->MaxWalkSpeed = 80.f;
            AddMovementInput(-ToChuck.GetSafeNormal2D(), 1.f);
        }
        if (StateTime >= RecoverTime) SetState(EState::Chase);
        break;
    case EState::Hurt:
        if (StateTime >= .55f) SetState(EState::Chase);
        break;
    case EState::Dead:
        break;
    }
    UpdatePose(DeltaSeconds);
}

void ACityRaccoon::UpdatePose(float DeltaSeconds)
{
    if (!Body->GetSkinnedAsset() || BoneIndex.Contains(INDEX_NONE)) return;
    const float Now = GetWorld()->GetTimeSeconds();
    const bool bClimbing = State == EState::Climb && !bOverTop;
    const float Speed = static_cast<float>(bClimbing ? FMath::Abs(GetVelocity().Z) : GetVelocity().Size2D());
    const bool bGround = GetCharacterMovement()->IsMovingOnGround() || bClimbing;
    const float Amp = State == EState::Dead ? 0.f : FMath::Clamp(Speed / 200.f, 0.f, 1.f);
    if (bGround) GaitPhase = FMath::Frac(GaitPhase + Speed * DeltaSeconds / (22.f + .12f * Speed));
    auto Ease = [DeltaSeconds](float& Value, float Target, float Rate) { Value = FMath::FInterpTo(Value, Target, DeltaSeconds, Rate); };
    Ease(Crouch, State == EState::Windup ? 1.f : 0.f, State == EState::Windup ? 7.f : 12.f);
    Ease(Stretch, State == EState::Lunge ? 1.f : 0.f, 18.f);
    Ease(Flinch, State == EState::Hurt && StateTime < .3f ? 1.f : 0.f, 14.f);
    Ease(Sniff, State == EState::Roam && Speed < 5.f ? 1.f : 0.f, 4.f);
    Ease(DeathRoll, State == EState::Dead ? 1.f : 0.f, 8.f);
    Ease(Rear, State == EState::Wait ? 1.f : 0.f, 6.f);
    Ease(Upright, bClimbing ? 1.f : 0.f, 14.f);
    const float W = UE_TWO_PI * GaitPhase;
    TArray<FQuat> Delta; Delta.Init(FQuat::Identity, BoneCount);
    // A rolling, hunched lope: more back bob than the rat; it rears its head to look up when it waits.
    Delta[Spine] = Pitch(4.f * Amp * FMath::Sin(2 * W) + 8.f * Crouch - 6.f * Stretch) * Yaw(3.f * Amp * FMath::Sin(W) + 20.f * Flinch);
    Delta[Chest] = Yaw(-4.f * Amp * FMath::Sin(W) - 9.f * Flinch) * Pitch(-10.f * Rear);
    const float Look = (1.f - Amp) * (1.f - Crouch) * (1.f - Rear) * 14.f * FMath::Sin(Now * .7f + GetUniqueID());
    Delta[Neck] = Yaw(Look) * Pitch(-12.f * Rear);
    Delta[Head] = Pitch(-2.f * Amp * FMath::Sin(2 * W) + 6.f * Sniff * FMath::Sin(Now * UE_TWO_PI * 5.f) - 10.f * Crouch - 12.f * Stretch + 10.f * Flinch - 18.f * Rear - 20.f * Upright);
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const float Front = W + (Side == 0 ? 0.f : PI);
        const float Hind = W + (Side == 0 ? PI : 0.f);
        const int32 Arm = Side == 0 ? ArmL : ArmR, Forearm = Side == 0 ? ForearmL : ForearmR;
        const int32 Thigh = Side == 0 ? ThighL : ThighR, Shin = Side == 0 ? ShinL : ShinR, Foot = Side == 0 ? FootL : FootR;
        // Climbing: the arms reach up the face alternately (they hang forward of the body, now up), the hind legs push.
        const float Reach = Upright * (-55.f - 30.f * FMath::Sin(Front));
        Delta[Arm] = Pitch((1.f - Upright) * (-26.f * Amp * FMath::Cos(Front)) - 10.f * Crouch - 50.f * Stretch - 25.f * DeathRoll + Reach - 35.f * Rear);
        Delta[Forearm] = Pitch((1.f - Upright) * 34.f * Amp * FMath::Max(0.f, FMath::Sin(Front)) + 25.f * Crouch - 10.f * Stretch + 40.f * DeathRoll + 30.f * Upright + 50.f * Rear);
        Delta[Thigh] = Pitch(-24.f * Amp * FMath::Cos(Hind) - 20.f * Crouch + 38.f * Stretch - 30.f * DeathRoll - 25.f * Upright - 40.f * Rear);
        Delta[Shin] = Pitch(-28.f * Amp * FMath::Max(0.f, FMath::Sin(Hind)) - 30.f * Crouch + 20.f * Stretch - 20.f * Rear);
        Delta[Foot] = Pitch(18.f * Amp * FMath::Max(0.f, FMath::Sin(Hind)) + 30.f * Rear);
    }
    // The bushy tail: low and swaying, lifted a little in the lope, flicking when it winds up.
    const float Lash = 1.f + 2.f * Crouch;
    for (int32 I = 0; I < 6; ++I)
        Delta[Tail0 + I] = Yaw(6.f * FMath::Sin(Now * 2.4f * Lash - I * .55f) * (.4f + .5f * Amp + .5f * Crouch)) * Pitch(I == 0 ? -6.f * Amp + 4.f * Crouch - 20.f * Rear : 2.f);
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
    // Whole body: up the face nose-first (paws to the wall: forward of the capsule), sat up on its haunches, the
    // crouch, the recoil, the death roll and the sink away.
    const float Sink = State == EState::Dead ? FMath::Clamp((StateTime - 1.7f) / .6f, 0.f, 1.f) : 0.f;
    Body->SetRelativeLocation(FVector(16.f * Upright - 7.f * Rear - 4.f * Flinch, 0, -HalfHeight - 3.f * Crouch - 8.f * Sink + 5.f * DeathRoll));
    Body->SetRelativeRotation(FRotator(75.f * Upright + 38.f * Rear, 0, 95.f * DeathRoll));
    Body->SetRelativeScale3D(FVector(1.f - Sink));
}

ACityRaccoon* ACityRaccoon::PlaceAt(UWorld* World, const FVector& Above, float Yaw)
{
    FHitResult Hit;
    if (!World->LineTraceSingleByChannel(Hit, Above, Above - FVector(0, 0, 600.f), ECC_Visibility) || Hit.ImpactNormal.Z < .8f) return nullptr;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    return World->SpawnActor<ACityRaccoon>(Hit.ImpactPoint + FVector(0, 0, HalfHeight + 1.f), FRotator(0, Yaw, 0), Params);
}

// ------------------------------------------------------------------------------------------------------------- placing
// (CITY.md: "they climb bins and walls") Where they live: round the bins and dumpsters, down the alleys, in the courtyard
// and the works yard, away from the spots (each home is over 10 m from the nearest).
void ACitySetting::BuildRaccoons()
{
    using namespace City;
    struct FHome { FVector2D At; float Yaw; };
    const FHome Homes[] = {
        {FVector2D(-1500.f, -WalkOut + 320.f), 0.f},             // N1: the arrival's dumpster and bin bags
        {FVector2D(-4000.f, 2600.f), 90.f},                      // N3's west alley
        {FVector2D(-4000.f, 7200.f), -90.f},
        {FVector2D(3000.f, 2400.f), 90.f},                       // N3's east alley
        {FVector2D(1150.f, 5600.f), 200.f},                      // the courtyard's far corner
        {FVector2D(14800.f, 5300.f), 180.f},                     // the east block's car lot
        {FVector2D(24800.f, 8200.f), 225.f},                     // the works yard, past the pit
        {FVector2D(DecoX0 + 1800.f, DecoY0 + DecoSize + DecoAlley * .5f), 0.f},   // the alley behind the Art Deco tower
    };
    for (const FHome& H : Homes)
        if (ACityRaccoon* R = ACityRaccoon::PlaceAt(GetWorld(), CityWorld(FVector(H.At.X, H.At.Y, 120.f)), H.Yaw)) Raccoons.Add(R);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_RACCOONS placed=%d of=%d"), Raccoons.Num(), static_cast<int32>(UE_ARRAY_COUNT(Homes)));
}
