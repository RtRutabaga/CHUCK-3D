#include "ChultRaptor.h"
#include "ChuckCharacter.h"
#include "ChultCanopy.h"
#include "ChultLanding.h"
#include "RaptorClipData.h"
#include "DinoAnim.h"
#include "DockNPC.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    TArray<TWeakObjectPtr<AChultRaptor>> RaptorRegistry;
    constexpr float HalfHeight = 70.f, Radius = 42.f;
}

const TArray<TWeakObjectPtr<AChultRaptor>>& AChultRaptor::All() { return RaptorRegistry; }

const TArray<FVector>& AChultRaptor::PatrolPoints()
{
    // Between the loop's trees and out along the staggered line, weaving round
    // its trunks: every leg keeps at least 5.2 m from every trunk (clear of the
    // buttresses). Ping-ponged.
    static const TArray<FVector> Points={{6100,700,0},{6950,1600,0},{8650,2620,0},{9550,2834,0},{9700,3725,0},{9802,4550,0},
        {10500,4975,0},{11216,5430,0},{11175,6175,0}};
    return Points;
}

bool AChultRaptor::bTestIgnorePlayer = false;

AChultRaptor::AChultRaptor()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(Radius, HalfHeight);
    auto* Move = GetCharacterMovement();
    Move->bRunPhysicsWithNoController = true;   // driven by its own Tick, no AI controller
    Move->MaxWalkSpeed = PatrolSpeed;
    Move->MaxAcceleration = 1800;
    Move->BrakingDecelerationWalking = 1600;
    Move->MaxStepHeight = 40;
    Move->SetWalkableFloorAngle(44);
    bUseControllerRotationYaw = false;
    GetMesh()->SetRelativeLocation(FVector(0, 0, -HalfHeight));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetAnimInstanceClass(UDinoAnimInstance::StaticClass());
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> RaptorMesh(TEXT("/Game/Characters/Raptor/SK_Raptor.SK_Raptor"));
    GetMesh()->SetSkinnedAssetAndUpdate(RaptorMesh.Object);
    // The clips by hard reference: loaded by path alone, a packaged game would not contain them.
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/Characters/Raptor/Animations/AS_Raptor_Idle.AS_Raptor_Idle"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(TEXT("/Game/Characters/Raptor/Animations/AS_Raptor_Walk.AS_Raptor_Walk"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> RunClip(TEXT("/Game/Characters/Raptor/Animations/AS_Raptor_Run.AS_Raptor_Run"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Attack(TEXT("/Game/Characters/Raptor/Animations/AS_Raptor_Attack.AS_Raptor_Attack"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Jump(TEXT("/Game/Characters/Raptor/Animations/AS_Raptor_Jump.AS_Raptor_Jump"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Death(TEXT("/Game/Characters/Raptor/Animations/AS_Raptor_Death.AS_Raptor_Death"));
    Clips.Add(TEXT("Idle"), Idle.Object); Clips.Add(TEXT("Walk"), Walk.Object); Clips.Add(TEXT("Run"), RunClip.Object);
    Clips.Add(TEXT("Attack"), Attack.Object); Clips.Add(TEXT("Jump"), Jump.Object); Clips.Add(TEXT("Death"), Death.Object);
}

void AChultRaptor::BeginPlay()
{
    Super::BeginPlay();
    RaptorRegistry.Add(this);
    // Its cycles, measured in the engine (24 fps): the walk is one stride
    // (frames 0-28: each foot planted 81-87 cm) and then a second of standing,
    // which looped made it glide; the run is frames 0-13. Strides: ground covered per cycle.
    FDinoGait Gait;
    Gait.IdlePeriod = RaptorClipData::IdleLength;
    Gait.WalkEnd = Gait.WalkPeriod = 28.f / 24.f; Gait.WalkStride = 168.f;
    Gait.RunEnd = Gait.RunPeriod = RaptorClipData::RunLength; Gait.RunStride = RaptorClipData::RunGroundSpeed * Gait.RunPeriod;
    Gait.RunFrom = 170.f; Gait.RunTo = 300.f;
    Gait.FadeTime = .2f; Gait.IKUp = 25.f; Gait.IKDown = 35.f; Gait.FootRestZ = 2.6f; Gait.TraceUp = 60.f;
    Animator.Init(GetMesh(), Clips, Gait);
    Play(TEXT("Idle"), true, 1.f, true);
    // Synthetic sounds (Tools/gen_raptor_sfx.py), heard well across the trees.
    auto Load = [](TArray<USoundBase*>& Set, const TCHAR* Stem, int32 Count)
    {
        for (int32 I = 0; I < Count; ++I)
            if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s_%02d.%s_%02d"), Stem, I, Stem, I))) Set.Add(S);
    };
    Load(StepSounds, TEXT("SFX_RaptorStep"), 3); Load(HissSounds, TEXT("SFX_RaptorHiss"), 1); Load(SnapSounds, TEXT("SFX_RaptorSnap"), 2);
    Load(CallSounds, TEXT("SFX_RaptorCall"), 1); Load(DeathSounds, TEXT("SFX_RaptorDeath"), 1);
    Attenuation = NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bAttenuate = true;
    Attenuation->Attenuation.bSpatialize = true;
    Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Attenuation->Attenuation.AttenuationShapeExtents = FVector(400.f, 0.f, 0.f);
    Attenuation->Attenuation.FalloffDistance = 2500.f;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_RAPTOR_SOUNDS steps=%d hiss=%d snap=%d call=%d death=%d"), StepSounds.Num(), HissSounds.Num(), SnapSounds.Num(), CallSounds.Num(), DeathSounds.Num());
    int32 Loaded = 0;
    for (const auto& Clip : Clips) Loaded += Clip.Value != nullptr;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_RAPTOR_SPAWN at=%s clips=%d mesh=%d"), *(GetActorLocation() - AChultLanding::FloorOrigin()).ToString(), Loaded, GetMesh()->GetSkinnedAsset() != nullptr);
}

void AChultRaptor::EndPlay(const EEndPlayReason::Type Reason)
{
    RaptorRegistry.RemoveAll([this](const TWeakObjectPtr<AChultRaptor>& R) { return !R.IsValid() || R.Get() == this; });
    Super::EndPlay(Reason);
}

AChultRaptor* AChultRaptor::SpawnCanopyRaptor(UWorld* World)
{
    if (!World) return nullptr;
    for (TActorIterator<AChultRaptor> It(World); It; ++It) return *It;
    // The traversal tests assume nothing hunts him; the raptor has its own test.
    const TCHAR* Cmd = FCommandLine::Get();
    if ((FParse::Param(Cmd, TEXT("ChuckChultTest")) || FParse::Param(Cmd, TEXT("ChuckCanopyTest"))) && !FParse::Param(Cmd, TEXT("ChuckRaptorTest"))) return nullptr;
    FActorSpawnParameters Params; Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    const FVector At = AChultLanding::FloorOrigin() + PatrolPoints()[1] + FVector(0, 0, HalfHeight + 40);
    return World->SpawnActor<AChultRaptor>(At, FRotator(0, 30, 0), Params);
}

const TCHAR* AChultRaptor::GetStateName() const
{
    switch (State)
    {
    case EState::Patrol: return TEXT("Patrol");
    case EState::Alert: return TEXT("Alert");
    case EState::Chase: return TEXT("Chase");
    case EState::Windup: return TEXT("Windup");
    case EState::Lunge: return TEXT("Lunge");
    case EState::Recover: return TEXT("Recover");
    case EState::Prowl: return TEXT("Prowl");
    case EState::Return: return TEXT("Return");
    case EState::Hurt: return TEXT("Hurt");
    case EState::Shake: return TEXT("Shake");
    case EState::Hunt: return TEXT("Hunt");
    case EState::Pounce: return TEXT("Pounce");
    case EState::Maul: return TEXT("Maul");
    default: return TEXT("Dead");
    }
}

void AChultRaptor::SetState(EState To)
{
    if (State == EState::Windup) LastWindup = StateTime;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_RAPTOR_STATE from=%s to=%s after=%.2f at=%s"), GetStateName(),
        To == EState::Patrol ? TEXT("Patrol") : To == EState::Alert ? TEXT("Alert") : To == EState::Chase ? TEXT("Chase") : To == EState::Windup ? TEXT("Windup")
        : To == EState::Lunge ? TEXT("Lunge") : To == EState::Recover ? TEXT("Recover") : To == EState::Prowl ? TEXT("Prowl") : To == EState::Return ? TEXT("Return")
        : To == EState::Hurt ? TEXT("Hurt") : To == EState::Shake ? TEXT("Shake") : To == EState::Hunt ? TEXT("Hunt") : To == EState::Pounce ? TEXT("Pounce")
        : To == EState::Maul ? TEXT("Maul") : TEXT("Dead"), StateTime, *(GetActorLocation() - AChultLanding::FloorOrigin()).ToString());
    State = To; StateTime = 0;
    if (To == EState::Prowl) { bSnapping = false; NextSnap = 1.f; }
    if (To == EState::Alert) Sound(CallSounds, 1.f);
    else if (To == EState::Windup) Sound(HissSounds, .85f);
    else if (To == EState::Dead) Sound(DeathSounds, 1.f);
}

void AChultRaptor::Sound(const TArray<USoundBase*>& Set, float Volume)
{
    if (!Set.Num()) return;
    UGameplayStatics::PlaySoundAtLocation(this, Set[FMath::RandRange(0, Set.Num() - 1)], GetActorLocation(), Volume, FMath::FRandRange(.94f, 1.06f), 0.f, Attenuation);
    ++SoundsPlayed;
}

void AChultRaptor::Play(FName Clip, bool bLoop, float Rate, bool bRestart)
{
    Animator.Play(Clip, bLoop, Rate, bRestart);
}

void AChultRaptor::Locomotion()
{
    // Walk blending into run by speed, the stride's phase kept by the distance covered (DinoAnim).
    Animator.Locomote(static_cast<float>(GetVelocity().Size2D()));
}

void AChultRaptor::Face(const FVector& Dir, float DegPerSecond, float DeltaSeconds)
{
    if (Dir.IsNearlyZero()) return;
    const float Yaw = FMath::FixedTurn(GetActorRotation().Yaw, Dir.Rotation().Yaw, DegPerSecond * DeltaSeconds);
    SetActorRotation(FRotator(0, Yaw, 0));
}

float AChultRaptor::FeetZ() const { return static_cast<float>(GetActorLocation().Z) - HalfHeight; }

bool AChultRaptor::CanReach(const AChuckCharacter* Chuck) const
{
    if (!Chuck || Chuck->IsAstral() || Chuck->IsSwinging() || Chuck->IsSwingLeaping()) return false;
    const float ChuckFeet = static_cast<float>(Chuck->GetActorLocation().Z) - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    return ChuckFeet - FeetZ() < ReachHeight;
}

bool AChultRaptor::InTerritory(const FVector& World) const
{
    if (bCity) return CityArea.ExpandBy(300.f).IsInside(FVector2D(World));
    return InChultCanopyReserve(World - AChultLanding::FloorOrigin(), Territory);
}

bool AChultRaptor::Sees(const AChuckCharacter* Chuck) const
{
    const FVector Eye = GetActorLocation() + FVector(0, 0, 70) + GetActorForwardVector() * 120;
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(RaptorSight), false, this);
    Q.AddIgnoredActor(Chuck);
    return !GetWorld()->LineTraceSingleByChannel(Hit, Eye, Chuck->GetActorLocation() + FVector(0, 0, 10), ECC_Visibility, Q);
}

FVector AChultRaptor::Steer(const FVector& Want, const AActor* Ignore) const
{
    // Round trunks, buttresses and rocks: the first clear heading near the one wanted.
    const FVector Dir = Want.GetSafeNormal2D();
    if (Dir.IsNearlyZero()) return Dir;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(RaptorSteer), false, this);
    if (Ignore) Q.AddIgnoredActor(Ignore);
    for (const TWeakObjectPtr<AChultRaptor>& R : RaptorRegistry) if (R.IsValid()) Q.AddIgnoredActor(R.Get());
    const FVector From = GetActorLocation() + FVector(0, 0, 15);
    for (const float Turn : {0.f, 35.f, -35.f, 70.f, -70.f, 110.f, -110.f})
    {
        const FVector Try = Dir.RotateAngleAxis(Turn, FVector::UpVector);
        FHitResult Hit;
        if (!GetWorld()->SweepSingleByChannel(Hit, From, From + Try * 170.f, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Radius - 4.f), Q)
            || Hit.ImpactNormal.Z > .7f) return Try;
    }
    return Dir;
}

void AChultRaptor::ResetTo(const FVector& At, float Yaw)
{
    SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
    SetActorRotation(FRotator(0, Yaw, 0));
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    HitsTaken = 0; NoticeCooldown = 0; OutOfReach = 0; SightLost = 0; bSnapping = false;
    float Best = 1e9f;
    for (int32 I = 0; I < PatrolPoints().Num(); ++I)
    {
        const float D = static_cast<float>(FVector::Dist2D(At - AChultLanding::FloorOrigin(), PatrolPoints()[I]));
        if (D < Best) { Best = D; Waypoint = I; }
    }
    SetState(EState::Patrol);
    Play(TEXT("Idle"), true, 1.f, true);
}

void AChultRaptor::TakeSlash(const FVector& Swing)
{
    if (State == EState::Dead) return;
    ++HitsTaken;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_RAPTOR_HIT hits=%d of=%d"), HitsTaken, Health);
    if (HitsTaken >= Health)
    {
        SetState(EState::Dead);
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->DisableMovement();
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Play(TEXT("Death"), false, 1.f, true);
        return;
    }
    Knock = Swing.GetSafeNormal2D() * 260.f;
    SetState(EState::Hurt);
}

void AChultRaptor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Animator.Tick(DeltaSeconds, GetVelocity(), GetCharacterMovement()->IsMovingOnGround() && State != EState::Dead);
    if (State == EState::Dead) return;
    StateTime += DeltaSeconds;
    NoticeCooldown = FMath::Max(0.f, NoticeCooldown - DeltaSeconds);
    auto* Move = GetCharacterMovement();
    TopSpeed = FMath::Max(TopSpeed, static_cast<float>(GetVelocity().Size2D()));
    // Footfalls: one per half stride of whichever gait it is in.
    {
        const float Speed = static_cast<float>(GetVelocity().Size2D());
        StepDistance += Speed * DeltaSeconds;
        const float HalfStride = Speed < 230.f ? RaptorClipData::WalkGroundSpeed * RaptorClipData::WalkLength * .5f : RaptorClipData::RunGroundSpeed * RaptorClipData::RunLength * .5f;
        if (Speed > 20.f && Move->IsMovingOnGround() && StepDistance > HalfStride) { StepDistance = 0; Sound(StepSounds, Speed < 230.f ? .5f : .8f); }
    }
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    const FVector Here = GetActorLocation();
    const FVector ToChuck = Chuck ? Chuck->GetActorLocation() - Here : FVector::ZeroVector;
    const float Dist = static_cast<float>(ToChuck.Size2D());
    const bool bReach = CanReach(Chuck);
    const bool bTheirs = Chuck && !bTestIgnorePlayer && (!bCity || bGuard) && !Chuck->IsAstral() && InTerritory(Chuck->GetActorLocation());

    // Noticing him, from its round (in view, or close by all round).
    auto Notices = [&]()
    {
        if (!bTheirs || NoticeCooldown > 0 || Dist > (bCity ? CityNotice : NoticeRange)) return false;
        const bool bInView = FVector::DotProduct(ToChuck.GetSafeNormal2D(), GetActorForwardVector()) > .2f || Dist < CloseNotice;
        // Close by it senses him without seeing him (a limb over its head hides him from view).
        return (Dist < CloseNotice || (bInView && Sees(Chuck))) && (bReach || Dist < CloseNotice * 1.6f);
    };
    auto Walk = [&](const FVector& Target, float Speed, float TurnRate)
    {
        Move->MaxWalkSpeed = Speed;
        const FVector Want = Target - Here;
        const FVector Dir = Steer(Want, Chuck);
        AddMovementInput(Dir, 1.f);
        Face(GetVelocity().Size2D() > 20.f ? GetVelocity() : Dir, TurnRate, DeltaSeconds);
    };

    switch (State)
    {
    case EState::Patrol:
    {
        const FVector Target = AChultLanding::FloorOrigin() + PatrolPoints()[Waypoint];
        if (FVector::Dist2D(Here, Target) < 90.f)
        {
            // A pause at each point, looking about; then on (back the way it came at the ends).
            Move->MaxWalkSpeed = 0;
            if (StateTime > 1.6f)
            {
                if (Waypoint + WaypointStep < 0 || Waypoint + WaypointStep >= PatrolPoints().Num()) WaypointStep = -WaypointStep;
                Waypoint += WaypointStep; StateTime = 0;
            }
        }
        else
        {
            Walk(Target, PatrolSpeed, 160.f);
            StateTime = FMath::Min(StateTime, 0.f);
            // Wedged against something on its round: on to the next point.
            StuckTime = GetVelocity().Size2D() < 20.f ? StuckTime + DeltaSeconds : 0.f;
            if (StuckTime > 2.f) { StuckTime = 0; WaypointStep = -WaypointStep; Waypoint = FMath::Clamp(Waypoint + WaypointStep, 0, PatrolPoints().Num() - 1); }
        }
        Locomotion();
        if (Notices()) SetState(EState::Alert);
        break;
    }
    case EState::Alert:
        // A beat to turn and fix on him (and for him to see it has).
        Move->MaxWalkSpeed = 0;
        Face(ToChuck, 420.f, DeltaSeconds);
        Play(TEXT("Idle"), true, 1.6f);
        if (StateTime > .45f) SetState(bReach ? EState::Chase : EState::Prowl);
        break;
    case EState::Chase:
    {
        if (!bTheirs || Dist > (bCity ? CityLose : LoseRange)) { SetState(EState::Return); break; }
        SightLost = Sees(Chuck) ? 0.f : SightLost + DeltaSeconds;
        if (SightLost > LoseSightTime) { SightLost = 0; SetState(EState::Return); break; }
        if (!bReach) { OutOfReach = 0; SetState(EState::Prowl); break; }
        Walk(Chuck->GetActorLocation(), ChaseSpeed, 300.f);
        Locomotion();
        if (Dist < StrikeRange) { Play(TEXT("Attack"), false, .75f, true); SetState(EState::Windup); }
        break;
    }
    case EState::Windup:
        // The tell: it stops, crouches into the strike, fixed on him.
        Move->MaxWalkSpeed = 0;
        Face(ToChuck, 500.f, DeltaSeconds);
        if (StateTime >= WindupTime)
        {
            LungeDir = GetActorForwardVector().GetSafeNormal2D();
            bBit = false; ++Lunges;
            SetState(EState::Lunge);
        }
        break;
    case EState::Lunge:
    {
        Move->MaxWalkSpeed = LungeSpeed;
        Move->Velocity = FVector(LungeDir.X * LungeSpeed, LungeDir.Y * LungeSpeed, Move->Velocity.Z);
        // The jaws close at the clip's reach (its 0.375 s, played at 0.75).
        if (!bBit && WindupTime + StateTime >= RaptorClipData::AttackReachMoment / .75f)
        {
            bBit = true;
            Sound(SnapSounds, 1.f);
            const FVector Snout = Here + LungeDir * (RaptorClipData::SnoutXCm - 20.f);
            if (Chuck && bReach && FVector::Dist2D(Snout, Chuck->GetActorLocation()) < BiteReach)
            {
                // (2026-12-13) the first bite that lands and every other one after: it takes him up in its jaws
                if (!bNeverGrab && (bAlwaysGrab || Landed % 2 == 0) && Chuck->BeginMouthHeld(this))
                {
                    ++Landed; ++Bites; ++Grabs; bFlung = false; MouthLast = FVector::ZeroVector;
                    Chuck->MouthBite(BiteDamage);
                    Move->StopMovementImmediately();
                    Play(TEXT("Idle"), true, 1.f);
                    SetState(EState::Shake);
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_RAPTOR_GRAB grabs=%d sanity=%d"), Grabs, Chuck->GetSanity());
                    break;
                }
                if (Chuck->TakeBite(Here, BiteDamage))
                {
                    ++Bites; ++Landed;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_RAPTOR_BITE bites=%d sanity=%d"), Bites, Chuck->GetSanity());
                }
            }
        }
        if (StateTime >= LungeTime) SetState(EState::Recover);
        break;
    }
    case EState::Recover:
        Move->MaxWalkSpeed = 0;
        Face(ToChuck, 200.f, DeltaSeconds);
        if (StateTime > .4f) Play(TEXT("Idle"), true, 1.2f);
        // (after a fling it lets him get up off the ground before it comes again)
        if (StateTime >= RecoverTime + (bFlung ? 1.6f : 0.f)) { bFlung = false; SetState(bTheirs && bReach ? EState::Chase : bTheirs ? EState::Prowl : EState::Return); }
        break;
    case EState::Prowl:
    {
        // He is up out of reach: circle under him, head up, snapping; then give up.
        if (!bTheirs || Dist > LoseRange) { SetState(EState::Return); break; }
        if (bReach) { SetState(EState::Chase); break; }
        OutOfReach += DeltaSeconds;
        if (OutOfReach > Patience * (bCity ? .4f : 1.f)) { NoticeCooldown = 5.f; SetState(EState::Return); break; }
        if (bSnapping)
        {
            Move->MaxWalkSpeed = 0;
            Face(ToChuck, 400.f, DeltaSeconds);
            if (StateTime >= NextSnap) { bSnapping = false; NextSnap = StateTime + SnapEvery; }
            break;
        }
        ProwlAngle += .55f * DeltaSeconds;
        const FVector Around = Chuck->GetActorLocation() + FVector(FMath::Cos(ProwlAngle), FMath::Sin(ProwlAngle), 0) * 220.f;
        Walk(Around, ProwlSpeed, 240.f);
        Locomotion();
        if (Dist < 450.f && StateTime >= NextSnap)
        {
            // A leap and a snap up at him (the jump clip, on the spot).
            bSnapping = true; ++Snaps;
            Play(TEXT("Jump"), false, 1.3f, true);
            NextSnap = StateTime + RaptorClipData::JumpLength / 1.3f;   // (while snapping: when it lands)
            UE_LOG(LogTemp, Display, TEXT("CHUCK_RAPTOR_SNAP snaps=%d"), Snaps);
            Sound(SnapSounds, .9f);
        }
        break;
    }
    case EState::Return:
    {
        if (bCity) { SetState(EState::Hunt); break; }
        // Back to the nearest point of its round.
        float Best = 1e9f;
        for (int32 I = 0; I < PatrolPoints().Num(); ++I)
        {
            const float D = static_cast<float>(FVector::Dist2D(Here - AChultLanding::FloorOrigin(), PatrolPoints()[I]));
            if (D < Best) { Best = D; Waypoint = I; }
        }
        Walk(AChultLanding::FloorOrigin() + PatrolPoints()[Waypoint], ReturnSpeed, 180.f);
        Locomotion();
        if (Best < 120.f) SetState(EState::Patrol);
        else if (StateTime > 1.5f && Notices() && bReach) SetState(EState::Alert);
        break;
    }
    case EState::Hurt:
        // A flinch back from the scratch; then straight back at him.
        Move->MaxWalkSpeed = 0;
        Move->Velocity = FVector(Knock.X, Knock.Y, Move->Velocity.Z) * FMath::Max(0.f, 1.f - StateTime / .35f);
        Play(TEXT("Idle"), true, 2.f);
        if (StateTime >= .45f) SetState(bTheirs && bReach ? EState::Chase : EState::Return);
        break;
    case EState::Shake:
        Move->MaxWalkSpeed = 0;
        Move->Velocity = FVector(0, 0, Move->Velocity.Z);
        TickShake(Chuck, DeltaSeconds);
        break;
    case EState::Hunt:
    case EState::Pounce:
    case EState::Maul:
        if (State != EState::Pounce && Notices() && bReach)
        {
            // he came too close: it leaves the man to him
            if (ADockNPC* Man = Prey.Get()) Man->SetMauled(0.f);
            Prey = nullptr;
            SetState(EState::Alert);
            break;
        }
        TickCity(Chuck, DeltaSeconds);
        break;
    default: break;
    }
    if (State != EState::Shake && State != EState::Maul)
    {
        ShakeYaw = FMath::FInterpTo(ShakeYaw, 0.f, DeltaSeconds, 8.f); ShakeLift = FMath::FInterpTo(ShakeLift, 0.f, DeltaSeconds, 6.f);
        Animator.SetHeadShake(ShakeYaw, ShakeLift * 12.f);
    }
}

void AChultRaptor::TickShake(AChuckCharacter* Chuck, float DeltaSeconds)
{
    // (2026-12-13) as the sewer alligator's (CityAlligator.cpp TickShake): up, a hard shaking, a wind-back and the whip that
    // lets him go part way through it
    const float T = StateTime, Shake0 = ShakeLiftTime, Shake1 = Shake0 + ShakeTime, Wind1 = Shake1 + FlingWind, Whip1 = Wind1 + FlingWhip;
    ShakeLift = FMath::SmoothStep(0.f, Shake0, T);
    if (T < Shake0) ShakeYaw = 0.f;
    else if (T < Shake1)
    {
        const float U = T - Shake0, Env = FMath::SmoothStep(0.f, .12f, U) * (1.f - .3f * FMath::SmoothStep(ShakeTime - .2f, ShakeTime, U));
        ShakeYaw = ShakeYawMax * Env * FMath::Sin(UE_TWO_PI * ShakeHz * U);
    }
    else if (T < Wind1) ShakeYaw = FMath::Lerp(ShakeYaw, -55.f, FMath::Min(1.f, DeltaSeconds * 18.f));
    else ShakeYaw = FMath::Lerp(-55.f, 60.f, FMath::SmoothStep(0.f, 1.f, (T - Wind1) / FlingWhip));
    Animator.SetHeadShake(ShakeYaw, ShakeLift * 12.f);
    if (T >= Shake0 && T < Shake1 && FMath::Fmod(T - Shake0, 1.f / ShakeHz) < DeltaSeconds) Sound(SnapSounds, .5f);
    // his middle in its jaws: out along the head from its bone (as posed last frame)
    USkeletalMeshComponent* M = GetMesh();
    const FVector Head = M->GetBoneLocation(TEXT("Head")), Neck = M->GetBoneLocation(TEXT("Neck"));
    FVector Dir = (Head - Neck).GetSafeNormal2D();
    if (Dir.IsNearlyZero()) Dir = GetActorForwardVector();
    const FVector Mouth = Head + (Head - Neck).GetSafeNormal() * 26.f + FVector(0, 0, -16.f);
    const FVector MouthVel = MouthLast.IsZero() ? FVector::ZeroVector : (Mouth - MouthLast) / FMath::Max(DeltaSeconds, 1e-3f);
    MouthLast = Mouth;
    const bool bHolding = Chuck && Chuck->IsMouthHeld();
    if (bHolding && !bFlung)
    {
        Chuck->SetMouthHold(Mouth, Dir.Rotation().Yaw, DeltaSeconds);
        if (T >= Wind1 + FlingWhip * .6f)
        {
            const FVector Out = (MouthVel.GetSafeNormal2D() + GetActorForwardVector() * .4f).GetSafeNormal2D();
            Chuck->ThrowFromMouth(Out * FlingSpeed + FVector(0, 0, FlingUp));
            bFlung = true; ++Flings;
            Sound(HissSounds, .8f);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_RAPTOR_FLING flings=%d dir=%s sanity=%d"), Flings, *Out.ToCompactString(), Chuck->GetSanity());
        }
    }
    if (T >= Whip1 + .2f || (!bHolding && !bFlung && T > .1f)) SetState(EState::Recover);
}

// ======================================================================================================================
// (2026-12-13) D6, the collided street: the raptors loose among the businessmen (CityCarnage.cpp gives each its prey). It
// runs him down, pounces, and stands over him tearing at him (its head down and worrying, a snap at each bite) for a few
// seconds, then leaves him and takes the next. PG-13 (the user): no wounds are shown; the man struggles under it, and later
// he gets up and runs again.
// ======================================================================================================================
void AChultRaptor::SetCityHunt(const FBox2D& Area)
{
    bCity = true; CityArea = Area;
    SetState(EState::Hunt);
    Play(TEXT("Idle"), true, 1.f, true);
}

void AChultRaptor::SetPrey(ADockNPC* Man)
{
    Prey = Man; bDowned = false;
    if (State == EState::Hunt) StateTime = 0.f;
}

void AChultRaptor::TickCity(AChuckCharacter* Chuck, float DeltaSeconds)
{
    auto* Move = GetCharacterMovement();
    const FVector Here = GetActorLocation();
    ADockNPC* Man = Prey.Get();
    auto Walk = [&](const FVector& Target, float Speed, float TurnRate)
    {
        Move->MaxWalkSpeed = Speed;
        const FVector Dir = Steer(Target - Here, Man);
        AddMovementInput(Dir, 1.f);
        Face(GetVelocity().Size2D() > 20.f ? GetVelocity() : Dir, TurnRate, DeltaSeconds);
    };
    switch (State)
    {
    case EState::Hunt:
    {
        if (Man && (Man->IsDown() || StateTime > 14.f)) { Prey = nullptr; Man = nullptr; }   // another has him, or he got away
        if (!Man)
        {
            // between kills: a quick prowl round the street (the director gives it the next)
            HuntWander += DeltaSeconds * .35f;
            const FVector2D C = CityArea.GetCenter(), E = CityArea.GetExtent() * .55f;
            Walk(FVector(C.X + E.X * FMath::Cos(HuntWander), C.Y + E.Y * FMath::Sin(HuntWander * 1.7f), Here.Z), ProwlSpeed, 240.f);
            Locomotion();
            break;
        }
        const FVector At = Man->GetActorLocation();
        Walk(At, HuntSpeed, 380.f);
        Locomotion();
        if (FVector::Dist2D(At, Here) < PounceRange)
        {
            LungeDir = (At - Here).GetSafeNormal2D();
            Play(TEXT("Jump"), false, 1.5f, true);
            Sound(HissSounds, 1.f);
            bDowned = false;
            SetState(EState::Pounce);
        }
        break;
    }
    case EState::Pounce:
    {
        const float Fade = FMath::Max(0.f, 1.f - StateTime / PounceTime);
        Move->MaxWalkSpeed = PounceSpeed;
        Move->Velocity = FVector(LungeDir.X * PounceSpeed * Fade, LungeDir.Y * PounceSpeed * Fade, Move->Velocity.Z);
        if (!bDowned && Man && StateTime > .12f && FVector::Dist2D(Here + LungeDir * 90.f, Man->GetActorLocation()) < 200.f && !Man->IsDown())
        {
            Man->TakeDown(Here);
            bDowned = true; ++Takedowns;
            Sound(SnapSounds, 1.f);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_RAPTOR_TAKEDOWN raptor=%s takedowns=%d man=%s"), *GetName(), Takedowns, *Man->GetName());
        }
        if (StateTime >= PounceTime)
        {
            if (bDowned && Man) { MaulFor = FMath::FRandRange(3.6f, 5.4f); NextTear = .15f; Play(TEXT("Idle"), true, 1.4f, true); SetState(EState::Maul); }
            else { Play(TEXT("Idle"), true, 1.f); SetState(EState::Hunt); }
        }
        break;
    }
    case EState::Maul:
    {
        if (!Man) { SetState(EState::Hunt); break; }
        // over him, its snout at his chest
        const FVector At = Man->GetActorLocation();
        FVector Fwd = (At - Here).GetSafeNormal2D();
        if (Fwd.IsNearlyZero()) Fwd = GetActorForwardVector();
        const FVector Stand = At - Fwd * (RaptorClipData::SnoutXCm - 45.f);
        const float Off = static_cast<float>(FVector::Dist2D(Stand, Here));
        Move->MaxWalkSpeed = Off > 25.f ? FMath::Min(160.f, Off * 3.f) : 0.f;
        if (Off > 25.f) AddMovementInput((Stand - Here).GetSafeNormal2D(), 1.f);
        Face(Fwd, 300.f, DeltaSeconds);
        Locomotion();
        // tearing at him: the head down, worried side to side, a bite and a snap every second or so
        const float T = StateTime, Env = FMath::SmoothStep(0.f, .25f, T) * (1.f - FMath::SmoothStep(MaulFor - .4f, MaulFor, T));
        ShakeYaw = Env * (30.f * FMath::Sin(UE_TWO_PI * 3.1f * T) + 10.f * FMath::Sin(UE_TWO_PI * 7.3f * T));
        ShakeLift = Env;
        Animator.SetHeadShake(ShakeYaw, Env * (-42.f + 12.f * FMath::Sin(UE_TWO_PI * 1.6f * T)));
        if (T >= NextTear)
        {
            Play(TEXT("Attack"), false, 1.1f, true);
            Sound(SnapSounds, .85f);
            NextTear = T + FMath::FRandRange(.9f, 1.4f);
        }
        else if (T > NextTear - .55f && T < NextTear - .45f) Play(TEXT("Idle"), true, 1.4f);
        Man->SetMauled(Env);
        MaulSeconds += DeltaSeconds;
        if (T >= MaulFor)
        {
            Man->SetMauled(0.f);
            Prey = nullptr;
            Play(TEXT("Idle"), true, 1.f);
            Sound(CallSounds, .9f);
            SetState(EState::Hunt);
        }
        break;
    }
    default: break;
    }
}
