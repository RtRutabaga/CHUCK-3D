#include "ChuckCharacter.h"
#include "DesertSand.h"
#include "CabinSetting.h"
#include "DesertSetting.h"
#include "FeyHagChest.h"
#include "FeywildSetting.h"
#include "FeyMap.h"
#include "FeyLife.h"
#include "Engine/OverlapResult.h"
#include "ShipStorm.h"
#include "ChultLanding.h"
#include "ChultCanopy.h"
#include "ChultBridge.h"
#include "ChultUpriver.h"
#include "ChultWreck.h"
#include "ChultTempleInterior.h"
#include "ChultTempleRubble.h"
#include "ShipSetting.h"
#include "ChultRaptor.h"
#include "PhlegethosCreatures.h"
#include "TempleSkeleton.h"
#include "TempleSnake.h"
#include "DockSewer.h"
#include "DockPantry.h"
#include "DockGameMode.h"
#include "SewerSlide.h"
#include "ChuckClimbable.h"
#include "ChuckAnimInstance.h"
#include "ChuckClipData.h"
#include "ChuckBreakable.h"
#include "EnemyRat.h"
#include "CityRaccoon.h"
#include "CityAlligator.h"
#include "AstralSummon.h"
#include "DockNPC.h"
#include "DockEnding.h"
#include "FallCutscene.h"
#include "FeyRiverScene.h"
#include "FeyAscension.h"
#include "CityThrow.h"
#include "FeyTrio.h"
#include "DesertArrival.h"
#include "DesertBlast.h"
#include "DesertLayout.h"
#include "CitySetting.h"
#include "Camera/PlayerCameraManager.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerInput.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "AnimationRuntime.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Curves/CurveFloat.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/PlayerController.h"
#include "GroomAsset.h"
#include "GroomBindingAsset.h"
#include "GroomComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/ConstructorHelpers.h"
#include "PhlegethosSetting.h"
#include "PhlegethosFall.h"
#include "FeyHare.h"
#include "FeyJelly.h"
#include "CityTrike.h"
#include "SandSkate.h"
#include "Components/PointLightComponent.h"

AChuckCharacter::AChuckCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(15.0f, 32.5f);
    bUseControllerRotationYaw = false;
    auto* Movement = GetCharacterMovement();
    Movement->bOrientRotationToMovement = true;
    Movement->RotationRate = FRotator(0, 540, 0);
    Movement->MaxAcceleration = 550;
    // Saunter speed and constant braking over the authored WalkStop travel
    // (v^2 / 2d), both from the clip manifest (ChuckClipData.h), so a stop
    // from full speed takes the clip's own time and is distance-matched.
    Movement->MaxWalkSpeed = ChuckClipData::WalkSpeed;
    Movement->bUseSeparateBrakingFriction = true;
    Movement->BrakingFriction = 0;
    Movement->BrakingDecelerationWalking = ChuckClipData::WalkSpeed * ChuckClipData::WalkSpeed / (2.f * ChuckClipData::StopTravel);
    Movement->JumpZVelocity = 170;
    Movement->GravityScale = 0.8f;
    Movement->AirControl = 0.35f;
    Movement->MaxStepHeight = 4;
    Movement->PerchRadiusThreshold = 1;
    Movement->SetWalkableFloorAngle(45);
    JumpMaxHoldTime = 0;

    // v1 character: SK_Chuck_Groomed (no geometric tufts) plus the strand groom.
    // -ChuckNoGroom swaps in SK_Chuck, whose geometric tufts stand in for fur.
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> GroomedAsset(TEXT("/Game/Characters/Chuck/V1/SK_Chuck_Groomed.SK_Chuck_Groomed"));
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> PlainAsset(TEXT("/Game/Characters/Chuck/V1/SK_Chuck.SK_Chuck"));
    PlainMesh = PlainAsset.Object;
    USkeletalMeshComponent* Body = GetMesh();
    Body->SetSkeletalMeshAsset(GroomedAsset.Object);
    Body->SetRelativeLocationAndRotation(FVector(0, 0, -32.5f), FRotator::ZeroRotator);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetAnimInstanceClass(UChuckAnimInstance::StaticClass());
    Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    static const TCHAR* ClipNames[] = {TEXT("Idle"), TEXT("WalkStart"), TEXT("WalkLoop"), TEXT("WalkStop"), TEXT("TurnLeft90"), TEXT("TurnRight90"), TEXT("JumpStart"), TEXT("JumpLoop"), TEXT("JumpLand"), TEXT("Roll"), TEXT("SideJumpLeft"), TEXT("SideJumpRight"), TEXT("RunLoop"), TEXT("RunJump"), TEXT("SlashRight"), TEXT("SlashLeft"), TEXT("WallRun"), TEXT("WallKick"), TEXT("Hang"), TEXT("PullUp"), TEXT("Mantle"), TEXT("ShimmyLeft"), TEXT("ShimmyRight"), TEXT("StrafeLeft"), TEXT("StrafeRight"), TEXT("StrafeRunLeft"), TEXT("StrafeRunRight"), TEXT("SlashLowRight"), TEXT("SlashLowLeft"), TEXT("Summon"), TEXT("SpeedVault"), TEXT("SprintLoop"), TEXT("SprintLeap"), TEXT("Swing"), TEXT("SwingLeapLeft"), TEXT("SwingLeapRight"), TEXT("Crawl"), TEXT("SwingSlip"), TEXT("FallFlail"), TEXT("HeldLeg"), TEXT("Tumble"), TEXT("CrashLand"), TEXT("WallSlam"), TEXT("RideSit"), TEXT("RideBound"), TEXT("Mount"), TEXT("RiverStruggle"), TEXT("TrikePedal"), TEXT("SmokeIn"), TEXT("SmokeLoop"), TEXT("LeanIn"), TEXT("LeanLoop"), TEXT("SkateStance"), TEXT("SkateCrouch"), TEXT("SkateAir"), TEXT("SkateGrab")};
    for (const TCHAR* Name : ClipNames)
    {
        ConstructorHelpers::FObjectFinder<UAnimSequence> Clip(*FString::Printf(TEXT("/Game/Characters/Chuck/V1/Animations/AS_Chuck_%s.AS_Chuck_%s"), Name, Name));
        Clips.Add(Clip.Object);
    }
    static const TCHAR* Groups[] = {TEXT("Fur_Body"), TEXT("Fur_Back"), TEXT("Fur_Cream")};
    for (const TCHAR* Group : Groups)
    {
        ConstructorHelpers::FObjectFinder<UGroomAsset> GroomAsset(*FString::Printf(TEXT("/Game/Characters/Chuck/V1/GR_Chuck_%s.GR_Chuck_%s"), Group, Group));
        ConstructorHelpers::FObjectFinder<UGroomBindingAsset> Binding(*FString::Printf(TEXT("/Game/Characters/Chuck/V1/GB_Chuck_%s.GB_Chuck_%s"), Group, Group));
        ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(*FString::Printf(TEXT("/Game/Characters/Chuck/V1/M_%s.M_%s"), Group, Group));
        auto* Hair = CreateDefaultSubobject<UGroomComponent>(*FString::Printf(TEXT("Groom_%s"), Group));
        Hair->SetupAttachment(Body);
        Hair->SimulationSettings.bOverrideSettings = true;
        Hair->SimulationSettings.SolverSettings.bEnableSimulation = false;
        // Plain defaults: resources are created when the component registers.
        Hair->GroomAsset = GroomAsset.Object;
        Hair->BindingAsset = Binding.Object;
        Hair->SetMaterial(0, Material.Object);
        Hair->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Grooms.Add(Hair);
    }
    // Cigarette held in the left mouth corner (every goal image), a separate
    // prop on the jaw's socket bone so a future pickup can show or hide it.
    // The smoke wisp rises from the lit end and stays upright in world space.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CigaretteAsset(TEXT("/Game/Characters/Chuck/V1/Cigarette/SM_Cigarette.SM_Cigarette"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SmokeAsset(TEXT("/Game/Characters/Chuck/V1/Cigarette/SM_CigaretteSmoke.SM_CigaretteSmoke"));
    Cigarette = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cigarette"));
    Cigarette->SetupAttachment(Body, TEXT("socket_cigarette"));
    Cigarette->SetStaticMesh(CigaretteAsset.Object);
    Cigarette->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Smoke = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CigaretteSmoke"));
    Smoke->SetupAttachment(Cigarette);
    Smoke->SetStaticMesh(SmokeAsset.Object);
    Smoke->SetUsingAbsoluteRotation(true);
    Smoke->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Smoke->SetCastShadow(false);
    // Exhaled smoke: soft puffs on instanced spheres, each fading on its own
    // (per-instance custom data 0 = opacity; M_SmokePuff). World-space, so a
    // breath stays where it was breathed.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> PuffMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> PuffMaterial(TEXT("/Game/Characters/Chuck/V1/Cigarette/M_SmokePuff.M_SmokePuff"));
    EmberGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("EmberGlow"));
    EmberGlow->SetupAttachment(Cigarette);
    EmberGlow->SetIntensityUnits(ELightUnits::Candelas); EmberGlow->SetIntensity(0.f);
    EmberGlow->SetLightColor(FLinearColor(1.f, .36f, .08f)); EmberGlow->SetAttenuationRadius(26.f); EmberGlow->SetSourceRadius(.4f);
    EmberGlow->SetCastShadows(false); EmberGlow->SetVisibility(false);
    ExhaleSmoke = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("ExhaleSmoke"));
    ExhaleSmoke->SetupAttachment(GetCapsuleComponent());
    ExhaleSmoke->SetUsingAbsoluteLocation(true); ExhaleSmoke->SetUsingAbsoluteRotation(true); ExhaleSmoke->SetUsingAbsoluteScale(true);
    ExhaleSmoke->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ExhaleSmoke->SetCastShadow(false);
    ExhaleSmoke->NumCustomDataFloats = 1;
    ExhaleSmoke->SetStaticMesh(PuffMesh.Object);
    ExhaleSmoke->SetMaterial(0, PuffMaterial.Object);
    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    Boom->SetupAttachment(GetRootComponent());
    Boom->SetUsingAbsoluteRotation(true);
    Boom->bDoCollisionTest = true;
    Boom->ProbeSize = 3;
    Boom->bEnableCameraLag = true;
    Boom->CameraLagSpeed = 14;
    Boom->CameraLagMaxDistance = 8;
    Boom->bUseCameraLagSubstepping = true;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
    Camera->FieldOfView = 65;
    UpdateCamera();
}

void AChuckCharacter::BeginPlay()
{
    Super::BeginPlay();
    if (FParse::Param(FCommandLine::Get(), TEXT("ChuckNoGroom")))
    {
        for (UGroomComponent* Hair : Grooms)
        {
            Hair->DestroyComponent();
        }
        Grooms.Reset();
        GetMesh()->SetSkeletalMeshAsset(PlainMesh);
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("ChuckNoCigarette")))
    {
        Smoke->DestroyComponent(); Cigarette->DestroyComponent(); EmberGlow->DestroyComponent();
        Smoke = Cigarette = nullptr; EmberGlow = nullptr;
    }
    else if (const USkeletalMesh* Asset = GetMesh()->GetSkeletalMeshAsset())
    {
        // The prop is modelled along +X from the filter end. Exported bones all
        // point along one local axis; read it from the imported rest pose
        // (thigh -> knee) rather than hard-coding the FBX axis conversion.
        const FReferenceSkeleton& Ref = Asset->GetRefSkeleton();
        const int32 Thigh = Ref.FindBoneIndex(TEXT("thigh_L")), Knee = Ref.FindBoneIndex(TEXT("calf_L"));
        if (Thigh != INDEX_NONE && Knee != INDEX_NONE)
        {
            const FTransform A = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Thigh);
            const FTransform B = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Knee);
            const FVector BoneAxis = A.InverseTransformVectorNoScale(B.GetLocation() - A.GetLocation()).GetSafeNormal();
            Cigarette->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::XAxisVector, BoneAxis));
        }
        if (const UStaticMesh* Prop = Cigarette->GetStaticMesh())
        {
            Smoke->SetRelativeLocation(FVector(Prop->GetBoundingBox().Max.X, 0, 0)); // the lit end
            EmberGlow->SetRelativeLocation(FVector(Prop->GetBoundingBox().Max.X + .8f, 0, 0));
        }
    }
    // (2026-12-27) Where his mouth's corner is in the jaw, for his breath: the cigarette's own bone may be in his hand.
    if (const USkeletalMesh* Asset = GetMesh()->GetSkeletalMeshAsset())
    {
        const FReferenceSkeleton& Ref = Asset->GetRefSkeleton();
        const int32 Jaw = Ref.FindBoneIndex(TEXT("jaw")), Lips = Ref.FindBoneIndex(TEXT("socket_cigarette"));
        if (Jaw != INDEX_NONE && Lips != INDEX_NONE)
        {
            const FTransform J = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Jaw), L = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Lips);
            MouthLocal = J.InverseTransformPosition(L.GetLocation()); MouthAhead = J.InverseTransformVectorNoScale(FVector::ForwardVector);
        }
    }
    IdleSanity = Sanity;
    SlashRandom.Initialize(FMath::Rand());
    // Movement SFX: variants per kind (names from SourceAssets/Audio/SFX/manifest.json).
    auto Load = [](TArray<USoundBase*>& Set, const TCHAR* Stem, int32 Count)
    {
        for (int32 I = 0; I < Count; ++I)
            if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s_%02d.%s_%02d"), Stem, I, Stem, I))) Set.Add(Sound);
    };
    Load(StepWalkWood, TEXT("SFX_Step_Walk_Wood"), 6); Load(StepWalkStone, TEXT("SFX_Step_Walk_Stone"), 6);
    Load(StepRunWood, TEXT("SFX_Step_Run_Wood"), 6); Load(StepRunStone, TEXT("SFX_Step_Run_Stone"), 6);
    Load(StepIce, TEXT("SFX_IceStep"), 8);
    Load(JumpSounds, TEXT("SFX_Jump"), 3); Load(LandSounds, TEXT("SFX_Land"), 3);
    Load(SlashSounds, TEXT("SFX_Slash"), 4); Load(RollSounds, TEXT("SFX_Roll"), 2);
    Load(ExhaleSounds, TEXT("SFX_Exhale"), 2);
    Load(ClimbSounds, TEXT("SFX_ClimbBark"), 6);
    Load(StreamSplashSounds, TEXT("SFX_StreamSplash"), 6);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_STREAM_AUDIO loaded=%d"), StreamSplashSounds.Num());
    NextExhaleAt = GetWorld()->GetTimeSeconds() + FMath::FRandRange(3.f, 6.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SFX_LOADED %d"), GetSfxLoaded());
    // Stance locks are world positions: pose after this frame's movement.
    GetMesh()->PrimaryComponentTick.AddPrerequisite(this, PrimaryActorTick);
    for (int32 I = 0; I < Clips.Num(); ++I)
    {
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CLIP %s length=%.4f"), Clips[I] ? *Clips[I]->GetName() : TEXT("missing"), Clips[I] ? Clips[I]->GetPlayLength() : -1.f);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_V1_RUNTIME grooms=%d mesh=%s"), Grooms.Num(), *GetNameSafe(GetMesh()->GetSkeletalMeshAsset()));
    UpdateCamera();
    if (auto* PC = Cast<APlayerController>(Controller))
    {
        PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor = false;
    }
}
int32 AChuckCharacter::GetSfxLoaded() const
{
    return StepWalkWood.Num() + StepWalkStone.Num() + StepRunWood.Num() + StepRunStone.Num() + JumpSounds.Num() + LandSounds.Num() + SlashSounds.Num() + RollSounds.Num();
}
namespace
{
    // Mix under the soundtrack (music plays at 0.45); files peak at -3 dBFS.
    constexpr float ClimbVolume = .32f, WalkStepVolume = .3f, RunStepVolume = .4f, JumpVolume = .4f, LandVolume = .5f, SlashVolume = .45f, RollVolume = .45f;
}
void AChuckCharacter::PlaySfx(const TArray<USoundBase*>& Set, ESfx Kind, float Volume, float StartTime)
{
    if (Set.Num() == 0) return;
    // A random variant and a slight pitch spread, so repeats don't read as a loop.
    UGameplayStatics::PlaySound2D(this, Set[FMath::RandRange(0, Set.Num() - 1)], Volume, FMath::FRandRange(.95f, 1.05f), StartTime);
    ++SfxCounts[static_cast<int32>(Kind)];
}
void AChuckCharacter::PlayStep(const FVector& Paw, float Speed)
{
    if((IsInDockSewerStream(Paw) || FeyWading(Paw)) && StreamSplashSounds.Num())
    {
        PlaySfx(StreamSplashSounds, ESfx::Step, Speed>ChuckClipData::WalkSpeed*1.25f ? .4f : .32f);
        ++StreamStepCount;
        UE_LOG(LogTemp, Verbose, TEXT("CHUCK_STREAM_STEP count=%d"), StreamStepCount);
        return;
    }
    // (2026-12-24) the frozen world's ice: his claws tick on it
    if (bOnIce && StepIce.Num()) { PlaySfx(StepIce, ESfx::Step, Speed > ChuckClipData::WalkSpeed * 1.25f ? .34f : .24f); return; }
    // Stone or wood under the paw (dock materials are named M_<Surface>).
    bool bStone = false;
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckStepSurface), false, this);
    if (GetWorld()->LineTraceSingleByChannel(Hit, Paw + FVector(0, 0, 10), Paw - FVector(0, 0, 15), ECC_Visibility, Query)
        && DesertSandStep(this, Hit.ImpactPoint, GetActorForwardVector(), Speed, Hit.GetComponent())) return;   // (2026-12-18) the desert's sand: its own step, dust, a print
    if (Hit.bBlockingHit)
        if (const UPrimitiveComponent* Floor = Hit.GetComponent())
            if (const UMaterialInterface* Surface = Floor->GetMaterial(0))
                bStone = Surface->GetName().Contains(TEXT("Stone")) || Surface->GetName().Contains(TEXT("Plaster")) || Surface->GetName().Contains(TEXT("SewerRock"));
    const bool bRun = Speed > (ChuckClipData::WalkSpeed + ChuckClipData::StrafeRunSpeed) * .5f;
    if (bRun) PlaySfx(bStone ? StepRunStone : StepRunWood, ESfx::Step, RunStepVolume);
    else PlaySfx(bStone ? StepWalkStone : StepWalkWood, ESfx::Step, WalkStepVolume * FMath::Clamp(Speed / ChuckClipData::WalkSpeed, .6f, 1.f));
}
UChuckAnimInstance* AChuckCharacter::GetChuckAnim() const { return Cast<UChuckAnimInstance>(GetMesh()->GetAnimInstance()); }
int32 AChuckCharacter::GetGroomCount() const { return Grooms.Num(); }
const TCHAR* AChuckCharacter::GetGaitName() const
{
    static const TCHAR* Names[] = {TEXT("Idle"), TEXT("Start"), TEXT("Loop"), TEXT("Stop"), TEXT("Turn"), TEXT("Air"), TEXT("Land"), TEXT("Roll"), TEXT("SideJump"), TEXT("Slash"), TEXT("WallRun"), TEXT("Hang"), TEXT("Climb"), TEXT("Strafe"), TEXT("Astral"), TEXT("WallSide"), TEXT("Ladder"), TEXT("Vault"), TEXT("Swing"), TEXT("SwingLeap"), TEXT("Held"), TEXT("Crawl"), TEXT("Thrown"), TEXT("Ride"), TEXT("JellyHang"), TEXT("Vortex"), TEXT("Trike"), TEXT("Skate")};
    static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGait::Skate) + 1, "a name for every gait");
    return Names[static_cast<int32>(Gait)];
}
void AChuckCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("Forward", this, &AChuckCharacter::Forward);
    Input->BindAxis("Right", this, &AChuckCharacter::Right);
    Input->BindAxis("LookMouse", this, &AChuckCharacter::MouseLook);
    Input->BindAxis("TurnKeys", this, &AChuckCharacter::Turn);
    Input->BindAxis("PitchMouse", this, &AChuckCharacter::MousePitch);
    Input->BindAxis("PitchStick", this, &AChuckCharacter::StickPitch);
    Input->BindAxis("StrafeKeys", this, &AChuckCharacter::StrafeKeysAxis);
    Input->BindAxis("StrafeTrigger", this, &AChuckCharacter::StrafeTriggerAxis);
    Input->BindAction("Jump", IE_Pressed, this, &AChuckCharacter::JumpPressed);
    Input->BindAction("Jump", IE_Released, this, &AChuckCharacter::JumpReleased);
    Input->BindAction("Recenter", IE_Pressed, this, &AChuckCharacter::Recenter);
    Input->BindAction("Interact", IE_Pressed, this, &AChuckCharacter::Interact);
    Input->BindAction("Dodge", IE_Pressed, this, &AChuckCharacter::Dodge);
    Input->BindAction("Run", IE_Pressed, this, &AChuckCharacter::RunPressed);
    Input->BindAction("Sprint", IE_Pressed, this, &AChuckCharacter::SprintPressed);
    Input->BindAction("Slash", IE_Pressed, this, &AChuckCharacter::Slash);
    Input->BindAction("Slash", IE_Released, this, &AChuckCharacter::SlashReleased);
    // Esc / Start open the pause menu now (ADockHUD::ShowPause, 2026-11-13), which has Quit Game; they no longer quit in play.
}
// A dodge owns the capsule; the stick is still read to choose the next move.
void AChuckCharacter::Forward(float Value) { InputForward = Value; if (!OwnsCapsule() && !IsTalking()) AddMovementInput(FRotator(0,ViewYaw,0).Vector(),Value); }
void AChuckCharacter::Right(float Value) { InputRight = Value; if (!OwnsCapsule() && !IsTalking()) AddMovementInput(FRotationMatrix(FRotator(0,ViewYaw,0)).GetUnitAxis(EAxis::Y),Value); }
// Q/E strafe: sideways along the camera without turning (the facing is held in UpdateMotion).
void AChuckCharacter::StrafeKeysAxis(float Value) { StrafeKeys = Value; if (!OwnsCapsule() && !IsTalking()) AddMovementInput(FRotationMatrix(FRotator(0,ViewYaw,0)).GetUnitAxis(EAxis::Y),Value); }
void AChuckCharacter::Dodge()
{
    if (Gait == EGait::Skate) { if (!IsSkateMounting() && SkateMount.IsValid()) SkateMount->Flip(); return; }   // (a flip in the air; on the ground, off it)
    if (Gait == EGait::Vortex) return;   // (held, it lowers him in the wind: UpdateVortex)
    if (IsJellyHanging()) { if (JellyMount.IsValid()) JellyMount->Release(false); return; }   // (Roll: he lets go of the jellyfish)
    if (Gait == EGait::Trike) { if (!IsTrikeMounting() && TrikeMount.IsValid()) TrikeMount->Dismount(); return; }
    if (IsRiding()) { if (!IsRideMounting() && RideMount.IsValid()) RideMount->Dismount(); return; }   // (Roll: he slides off)
    // Action events dispatch before this frame's axis events: read the stick
    // directly so a direction pressed together with C counts.
    if (InputComponent) { InputRight = InputComponent->GetAxisValue(TEXT("Right")); InputForward = InputComponent->GetAxisValue(TEXT("Forward")); StrafeKeys = InputComponent->GetAxisValue(TEXT("StrafeKeys")); }
    DodgeToward(FVector2D(SideInput(), InputForward));
}
namespace
{
    // One orbit spans both framings the prototype compared (GTA-style, no
    // switch button): look pitch -48 is the elevated view (400 cm boom, FOV 65)
    // and -5 the rat-height view (220 cm boom, lens just over the ears, FOV 78).
    // Between them boom length, pivot and FOV blend with the pitch; below -48
    // the camera climbs a little higher; above -5 the boom stays level and
    // only the lens looks up, so it never dips under the pier.
    constexpr float ElevatedPitch = -48.f;
    constexpr float RatPitch = -5.f;
    constexpr float HighestPitch = -60.f;
    constexpr float LookUpPitch = 30.f;
    constexpr float AutoFollowDelay = 1.2f;  // s without look input
    constexpr float AutoFollowRate = 1.5f;   // 1/s at full walking speed
}
void AChuckCharacter::MouseLook(float Value) { if (bLookLocked) return; ViewYaw = FRotator::NormalizeAxis(ViewYaw + Value * 0.8f); if (Value != 0) LookIdle = 0; }
void AChuckCharacter::Turn(float Value) { if (bLookLocked) return; ViewYaw = FRotator::NormalizeAxis(ViewYaw + Value * 100 * GetWorld()->GetDeltaSeconds()); if (Value != 0) LookIdle = 0; }
void AChuckCharacter::MousePitch(float Value) { if (bLookLocked) return; LookPitch = FMath::Clamp(LookPitch + Value * 0.8f, HighestPitch, LookUpPitch); if (Value != 0) LookIdle = 0; }
void AChuckCharacter::StickPitch(float Value) { if (bLookLocked) return; LookPitch = FMath::Clamp(LookPitch + Value * 80 * GetWorld()->GetDeltaSeconds(), HighestPitch, LookUpPitch); if (Value != 0) LookIdle = 0; }
bool AChuckCharacter::IsElevated() const { return LookPitch < (ElevatedPitch + RatPitch) * .5f; }
void AChuckCharacter::ToggleCamera() { LookPitch = IsElevated() ? RatPitch : ElevatedPitch; }
void AChuckCharacter::Recenter() { ViewYaw = GetActorRotation().Yaw; LookPitch = FMath::Min(LookPitch, RatPitch); }
void AChuckCharacter::UpdateCamera(float DeltaSeconds)
{
    SmoothLook = DeltaSeconds > 0 ? FMath::FInterpTo(SmoothLook, LookPitch, DeltaSeconds, 14.f) : LookPitch;
    // On all fours in a crawl space (2026-10-26): close behind him and low, looking along the passage.
    CrawlCam = DeltaSeconds > 0 ? FMath::FInterpTo(CrawlCam, Gait == EGait::Crawl ? 1.f : 0.f, DeltaSeconds, 3.f) : (Gait == EGait::Crawl ? 1.f : 0.f);
    const float BoomPitch = FMath::Lerp(FMath::Clamp(SmoothLook, HighestPitch, RatPitch), -7.f, CrawlCam);
    const float CameraBlend = FMath::Clamp((BoomPitch - RatPitch) / (ElevatedPitch - RatPitch), 0.f, 1.f) * (1.f - CrawlCam);
    Boom->TargetArmLength = FMath::Lerp(FMath::Lerp(220.f, 400.f, CameraBlend), 95.f, CrawlCam) + 70.f * RideDraw;   // (drawn back at the hare's bound)
    if (DeltaSeconds > 0 && LookIdle > .3f && Gait == EGait::Crawl)
        ViewYaw = FRotator::NormalizeAxis(ViewYaw + FMath::FindDeltaAngleDegrees(ViewYaw, GetActorRotation().Yaw) * FMath::Min(1.f, DeltaSeconds * 3.f));
    // GTA-style auto-follow: after a moment without look input the orbit eases
    // behind Chuck while he walks away from the camera. Strafing or walking
    // toward the lens leaves it alone.
    LookIdle += DeltaSeconds;
    const FVector Velocity = IsJellyHanging() && JellyMount.IsValid() ? JellyMount->GetDriftVelocity() : IsRiding() && RideMount.IsValid() ? RideMount->GetRideVelocity() : Gait == EGait::Trike && TrikeMount.IsValid() ? TrikeMount->GetVelocity() : GetVelocity();
    const float Speed = Velocity.Size2D();
    if (Gait == EGait::Skate && SkateMount.IsValid())   // (2026-12-29) on the sand skate: behind the way it goes, and right round after it comes back down a face
    {
        if (DeltaSeconds > 0 && LookIdle > .35f) ViewYaw = SkateMount->FollowView(ViewYaw, DeltaSeconds);
    }
    else if (DeltaSeconds > 0 && LookIdle > AutoFollowDelay && Speed > 10.f && (GetCharacterMovement()->IsMovingOnGround() || IsRiding()))
    {
        const float Along = FVector::DotProduct(Velocity.GetSafeNormal2D(), FRotator(0, ViewYaw, 0).Vector());
        const float Weight = FMath::Clamp((Along - .5f) / .5f, 0.f, 1.f) * FMath::Min(Speed / ChuckClipData::WalkSpeed, 1.f);
        const float Behind = FMath::FindDeltaAngleDegrees(ViewYaw, GetActorRotation().Yaw);
        ViewYaw = FRotator::NormalizeAxis(ViewYaw + Behind * FMath::Min(1.f, DeltaSeconds * AutoFollowRate * Weight));
    }
    // On a ledge the camera swings round behind him to face the wall, so the
    // stick reads naturally: up climbs, left and right shimmy. (Not on wall
    // runs: chimney bounces flip his facing every kick.)
    // Between two facing walls (a chimney) the camera turns side-on, looking
    // along the gap, so the bounces read left-right in front of it instead of
    // toward and past the lens.
    if (DeltaSeconds > 0 && LookIdle > .3f && bChimney && (Gait == EGait::WallRun || (Gait == EGait::Air && bWallJumpFlight)))
    {
        const float WallYaw = WallNormal.Rotation().Yaw;
        const float Left = WallYaw + 90.f, Right = WallYaw - 90.f;
        const float Target = FMath::Abs(FMath::FindDeltaAngleDegrees(ViewYaw, Left)) < FMath::Abs(FMath::FindDeltaAngleDegrees(ViewYaw, Right)) ? Left : Right;
        ViewYaw = FRotator::NormalizeAxis(ViewYaw + FMath::FindDeltaAngleDegrees(ViewYaw, Target) * FMath::Min(1.f, DeltaSeconds * 5.f));
    }
    // Swinging ring to ring: behind him, looking down the line of rings.
    if (DeltaSeconds > 0 && LookIdle > .3f && (Gait == EGait::Swing || Gait == EGait::SwingLeap))
        ViewYaw = FRotator::NormalizeAxis(ViewYaw + FMath::FindDeltaAngleDegrees(ViewYaw, GetActorRotation().Yaw) * FMath::Min(1.f, DeltaSeconds * 3.f));
    if (DeltaSeconds > 0 && LookIdle > .3f && (Gait == EGait::Hang || Gait == EGait::Climb))
    {
        const float WallYaw = (-HangNormal).Rotation().Yaw;
        ViewYaw = FRotator::NormalizeAxis(ViewYaw + FMath::FindDeltaAngleDegrees(ViewYaw, WallYaw) * FMath::Min(1.f, DeltaSeconds * 4.f));
    }
    // The pivot ignores the arc of a jump (a 65 cm character's hop otherwise
    // bobs the whole view) but follows landings on a new level and falls.
    const float ActorZ = GetActorLocation().Z;
    if (!bFollowReady || DeltaSeconds <= 0) { FollowZ = ActorZ; bFollowReady = true; }
    else
    {
        const bool bAirborne = GetCharacterMovement()->IsFalling();
        // Hold height through ordinary jumps, but follow a wall climb up.
        FollowZ = FMath::FInterpTo(FollowZ, ActorZ, DeltaSeconds, IsRiding() ? 4.f : bAirborne && !bWallJumpFlight ? 1.5f : 8.f);
        FollowZ = FMath::Clamp(FollowZ, ActorZ - 40.f, ActorZ + 40.f);
    }
    // Rat-height end: chest-high pivot and a 5 degree tilt put the lens about
    // 75 cm up, just over the ears, so Chuck sits low in frame instead of
    // covering the view ahead. Looking further up turns the lens, not the boom.
    Boom->SetRelativeLocation(FVector(0,0,FMath::Lerp(FMath::Lerp(22.f,16.f,CameraBlend), 9.f, CrawlCam) + FollowZ - ActorZ));
    const FRotator TargetRotation(BoomPitch, ViewYaw, 0);
    Boom->SetWorldRotation(DeltaSeconds > 0 ? FMath::RInterpTo(Boom->GetComponentRotation(),TargetRotation,DeltaSeconds,18.f) : TargetRotation);
    Camera->SetRelativeRotation(FRotator((SmoothLook - BoomPitch) * (1.f - CrawlCam),0,0));
    const float HitAge = GetWorld() ? GetWorld()->GetTimeSeconds() - ImpactAt : -1.f;
    if (ImpactAt >= 0 && HitAge >= 0 && HitAge < .2f)
    {
        const float Envelope = FMath::Square(1.f - HitAge / .2f);
        Camera->AddLocalRotation(FRotator(-.9f * Envelope * FMath::Cos(HitAge * 35.f), 0,
            .35f * Envelope * FMath::Sin(HitAge * 32.f)));
    }
    Camera->FieldOfView = FMath::Lerp(FMath::Lerp(78.f,65.f,CameraBlend), 84.f, CrawlCam);
}
void AChuckCharacter::ResetToDock()
{
    if(bDemoEnded || bCutscene) return;
    bSewerRespawn = bPantryRespawn = false;
    ResetAtLocation(StartLocation());
}
FVector AChuckCharacter::GetAreaStartLocation() const
{
    // In Chult: around the brachiation trees, back on the ruin top that leads onto them (user 2026-10-14).
    // Fallen into the canyon's gorge: back on the bank by the bridge (2026-10-14).
    FVector Bridge;
    // In Phlegethos (2026-11-14): the start of the stretch he was in.
    if(PhlegethosRespawn(GetActorLocation(),Bridge)) return Bridge;
    // In the Feywild (2026-11-19): the shore the river left him on; since stage 3, the checkpoint of the district he is in.
    if(InFeywild(GetActorLocation())) return FeyRespawn(GetActorLocation());
    // At the cabin (2026-12-13): its nearest spot.
    if(InCabin(GetActorLocation())) return CabinRespawn(GetActorLocation());
    if(InDesert(GetActorLocation())) return DesertRespawn(GetActorLocation());   // (2026-12-16, docs/regions/COLLIDED-DESERT.md)
    // In the city (2026-12-08): the spot of the place he was in (CityRespawn).
    if(InCity(GetActorLocation())) return CityRespawn(GetActorLocation());
    // Aboard the ship (2026-11-01): the start of the space he was in.
    if(ShipRespawn(GetActorLocation(),Bridge)) return Bridge;
    if(bChultRespawn && ChultBridgeRespawn(GetActorLocation(),Bridge)) return Bridge;
    // In the temple interior (2026-10-20): the start of the space he died in.
    if(bChultRespawn && ChultTempleInteriorRespawn(GetActorLocation(),Bridge)) return Bridge;
    // On the far bank (user 2026-10-15): the spawn point of the stretch he died in.
    if(bChultRespawn && ChultUpriverRespawn(GetActorLocation(),Bridge)) return Bridge;
    if(bChultRespawn) return InChultCanopyDeathArea(GetActorLocation())?ChultCanopyRespawn():AChultLanding::Entrance();
    const bool Sewer=bSewerRespawn || (GetActorLocation().Z<-150 && IsWithinDockSewer(GetActorLocation()));
    if (bPantryRespawn) return DockPantryStartLocation();
    if (!Sewer) return StartLocation();
    // At or beyond the checkpoint before the wall-run rupture: back to it, not the entrance.
    const int32 Sample=DockSewerNearestSample(GetActorLocation());
    if(Sample!=INDEX_NONE && Sample>=DockSewerLeapCheckpointSample()) return DockSewerLeapCheckpointLocation();
    return Sample!=INDEX_NONE && Sample>=DockSewerCheckpointSample() ? DockSewerCheckpointLocation() : DockSewerStartLocation();
}
float AChuckCharacter::AreaStartYaw(const FVector& Location)
{
    if (FVector::Dist(Location, ChultCanopyRespawn()) < 1.f) return ChultCanopyRespawnYaw();   // facing the first tree
    if (IsChultBridgeRespawn(Location)) return ChultBridgeRespawnYaw();   // facing along the bridge
    float UpriverYaw = 0.f;
    if (IsChultUpriverSpawn(Location, UpriverYaw)) return UpriverYaw;     // facing up the road
    if (IsChultTempleInteriorSpawn(Location, UpriverYaw)) return UpriverYaw;   // facing on into the temple
    if (IsShipSpawn(Location, UpriverYaw)) return UpriverYaw;                  // aboard, facing on into the space
    if (IsPhlegethosSpawn(Location, UpriverYaw)) return UpriverYaw;            // in the Hells, facing on along the way
    if (IsFeyCheckpoint(Location, UpriverYaw)) return UpriverYaw;              // in the Feywild: the shore, facing inland, or a district's checkpoint
    if (Location.Z>=-150 || IsWithinDockPantry(Location)) return 0.f;
    if(FVector::Dist(Location,DockSewerLeapCheckpointLocation())<1.f) return DockSewerLeapCheckpointYaw();
    return FVector::Dist(Location,DockSewerCheckpointLocation())<1.f ? DockSewerCheckpointYaw() : 90.f;
}
void AChuckCharacter::ShiftAcross(const FVector& Delta)
{
    const TArray<FChuckClimbable>& All = GetChuckClimbables();
    const bool bLadder = Gait == EGait::Ladder && All.IsValidIndex(LadderIndex);
    const FVector OldFoot = bLadder ? All[LadderIndex].Foot : FVector::ZeroVector;
    SetActorLocation(GetActorLocation() + Delta, false, nullptr, ETeleportType::TeleportPhysics);
    FollowZ += Delta.Z; LadderFrom += Delta; ClimbFrom += Delta;
    if (bLadder)
        for (int32 I = 0; I < All.Num(); ++I)
            if (FVector::Dist(All[I].Foot, OldFoot + Delta) < 5.f) { LadderIndex = I; break; }
    if (auto* PC = Cast<APlayerController>(GetController())) if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}
void AChuckCharacter::RespawnAtAreaStart()
{
    ResetAtLocation(GetAreaStartLocation());
}
void AChuckCharacter::ResetAtLocation(const FVector& Location)
{
    ++ResetGeneration;
    TestHold = FVector::ZeroVector;
    if (Gait == EGait::Ride || RideMount.IsValid()) { if (RideMount.IsValid()) RemoveTickPrerequisiteActor(RideMount.Get()); RideMount.Reset(); SetActorEnableCollision(true); RideDraw = 0; }
    if (Gait == EGait::Trike || TrikeMount.IsValid()) { if (TrikeMount.IsValid()) RemoveTickPrerequisiteActor(TrikeMount.Get()); TrikeMount.Reset(); SetActorEnableCollision(true); RideDraw = 0; }
    if (Gait == EGait::Skate || SkateMount.IsValid()) { if (SkateMount.IsValid()) RemoveTickPrerequisiteActor(SkateMount.Get()); SkateMount.Reset(); SetActorEnableCollision(true); RideDraw = 0; }
    if (Gait == EGait::JellyHang || JellyMount.IsValid()) { if (JellyMount.IsValid()) RemoveTickPrerequisiteActor(JellyMount.Get()); JellyMount.Reset(); SetActorEnableCollision(true); RideDraw = 0; }
    bRideThrown = false;
    GetCharacterMovement()->RemoveRootMotionSource(TEXT("ZombieImpact"));
    ImpactAt = -1;
    GetCharacterMovement()->StopMovementImmediately();
    // Out of a crawl: on his feet again wherever he's put (a respawn is always somewhere with room).
    GetCharacterMovement()->bWantsToCrouch = false;
    if (bIsCrouched) { GetCapsuleComponent()->SetCapsuleSize(15.f, 32.5f); bIsCrouched = false; }
    CrawlPhase = 0;
    SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
    // A checkpoint teleport is not a fall from the previous area's elevation.
    AirApexZ = static_cast<float>(Location.Z);
    bPantryRespawn=IsWithinDockPantry(Location);
    bChultRespawn=AChultLanding::Contains(Location);
    bSewerRespawn=Location.Z<-150 && !bPantryRespawn && !bChultRespawn;   // (the temple's sanctum floor is below -150 too)
    ViewYaw = bSewerRespawn ? AreaStartYaw(Location) : 0.f;
    LadderIndex = -1; bClimbReverse = false;
    bSprinting = false; SprintWeight = 0; Stamina = 1.f; RunupLength = 0; RunupDir = FVector::ZeroVector;   // a fresh start is a rested rat
    SetActorRotation(FRotator(0,ViewYaw,0));
    LookPitch = SmoothLook = FMath::Min(LookPitch, RatPitch);  // keep the chosen height
    Gait = EGait::Idle;
    Base = Fading = EClip::Idle;
    BaseTime = FadingTime = FadeWeight = StateTime = StartDistance = WalkPhase = StopTravel = 0;
    bStopPending = bStopMirror = bDodgeLaunched = bDodgeLanded = false;
    InputForward = InputRight = StrafeKeys = StrafeTrigger = 0;  // refreshed every frame while input is live
    bTestStrafe = bHangNeedsRelease = false; GetCharacterMovement()->bOrientRotationToMovement = true;
    bRunJump = bSprintLeap = bSprintLeapPending = bHardLanding = false;
    bSlashQueued = bSlashHeld = false; LayerTime = FadingLayerTime = -1; FadingLayerWeight = 0; SlashHitAt = -1; BiteImmuneUntil = -1;
    RestoreSlideCamera(); bAutoClimb = false;
    Sanity = MaxSanity; AstralPhase = EAstral::None; bPendingVanish = false; SetAstralHidden(false);
    bHeldVanish = false; HeldBy.Reset(); HeldLimp = 0; HeldBiteAt = -1;
    if (bSceneHold) { bSceneHold = false; SetActorEnableCollision(true); }
    TalkingTo.Reset(); TalkLine = 0;
    if (auto* PC = Cast<APlayerController>(Controller)) if (PC->PlayerCameraManager) PC->PlayerCameraManager->StopCameraFade();
    LastWallNormal = FVector::ZeroVector; bWallJumpFlight = bWallAuto = bChimney = false; WallCoyoteUntil = -1; AirJumpPressedAt = -1e3f; LedgeCooldownUntil = -1;
    StaminaLockUntil = -1.f;
    SwingGrip = SwingTarget = SwingLeft = -1; SwingRegrabAt = -1; bSwingJumpQueued = bHangClimbQueued = bBodyPitchLive = false; BodyPitch = 0; bBodyQuatLive = bLegHeld = bMouthHeld = false;
    SwingWaitSince = -1; bSwingWaitToward = bSwingLeapShort = false; SwingMissed = -1; SwingMissUntil = -1; DuckBlend = 0;
    if (GetCharacterMovement()->MovementMode == MOVE_Flying || GetCharacterMovement()->MovementMode == MOVE_None) GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    GetCharacterMovement()->BrakingDecelerationWalking = ChuckClipData::WalkSpeed * ChuckClipData::WalkSpeed / (2.f * ChuckClipData::StopTravel);
    if (GetCharacterMovement()->MovementMode == MOVE_None) GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    PreviousMotionLocation = GetActorLocation();
    bFollowReady = false;
    UpdateCamera();
}

namespace
{
    struct FCrawlSpace { TWeakObjectPtr<const UWorld> World; FTransform Box; FVector Half; };
    TArray<FCrawlSpace>& CrawlSpaces() { static TArray<FCrawlSpace> List; return List; }
}
void AChuckCharacter::RegisterCrawlSpace(const UWorld* World, const FTransform& Box, const FVector& Half)
{
    CrawlSpaces().RemoveAll([](const FCrawlSpace& C) { return !C.World.IsValid(); });
    CrawlSpaces().Add({World, Box, Half});
}
bool AChuckCharacter::InCrawlSpace(const UWorld* World, const FVector& Location)
{
    for (const FCrawlSpace& C : CrawlSpaces())
    {
        if (C.World.Get() != World) continue;
        const FVector L = C.Box.InverseTransformPositionNoScale(Location);
        if (FMath::Abs(L.X) <= C.Half.X && FMath::Abs(L.Y) <= C.Half.Y && FMath::Abs(L.Z) <= C.Half.Z) return true;
    }
    return false;
}
bool AChuckCharacter::IsCrawling() const { return Gait == EGait::Crawl; }
void AChuckCharacter::ResetCrawlingAt(const FVector& Location)
{
    ResetAtLocation(Location);
    EnterCrawl();   // the capsule drops to its crawling height at once, before anything resolves it against the roof
}
void AChuckCharacter::EnterCrawl()
{
    // Low and slow (the clip's own pace), no sprint; the capsule is 34 cm tall instead of 65.
    if (IsSprinting()) EndSprint(false);
    auto* Movement = GetCharacterMovement();
    if (Movement->MovementMode == MOVE_None) Movement->SetMovementMode(MOVE_Walking);   // (a turn in place holds it)
    Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
    Movement->SetCrouchedHalfHeight(17.f);
    Movement->MaxWalkSpeedCrouched = ChuckClipData::CrawlSpeed;
    Crouch();
    bRunHeld = false; bStopPending = false;
    Gait = EGait::Crawl; CrawlPhase = 0; ++Crawls;
    SetClip(EClip::Crawl, 0, .3f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CRAWL_START n=%d at=%s"), Crawls, *GetActorLocation().ToString());
}
float AChuckCharacter::Period(EClip Clip) const
{
    // The importer keeps the full loop period (Idle 2.0 s, WalkLoop 0.3 s,
    // JumpLoop 0.4 s; logged as CHUCK_CLIP) and interpolates back to frame 0.
    const bool bLoop = Clip == EClip::Idle || Clip == EClip::WalkLoop || Clip == EClip::RunLoop || Clip == EClip::JumpLoop || Clip == EClip::WallRun || Clip == EClip::Hang || Clip == EClip::ShimmyLeft || Clip == EClip::ShimmyRight
        || Clip == EClip::StrafeLeft || Clip == EClip::StrafeRight || Clip == EClip::StrafeRunLeft || Clip == EClip::StrafeRunRight || Clip == EClip::Crawl || Clip == EClip::FallFlail || Clip == EClip::HeldLeg || Clip == EClip::Tumble || Clip == EClip::RideSit || Clip == EClip::RideBound || Clip == EClip::RiverStruggle || Clip == EClip::TrikePedal || Clip == EClip::SkateStance || Clip == EClip::SkateCrouch || Clip == EClip::SkateAir || Clip == EClip::SkateGrab || Clip == EClip::SmokeLoop || Clip == EClip::LeanLoop;
    const UAnimSequence* Sequence = Clips[static_cast<int32>(Clip)];
    return bLoop && Sequence ? Sequence->GetPlayLength() : 0.f;
}

void AChuckCharacter::SetClip(EClip Clip, float Time, float FadeSeconds)
{
    if (IsSmokeClip(Base) && !IsSmokeClip(Clip) && FadeSeconds > 0) FadeSeconds = FMath::Max(FadeSeconds, .28f);   // (2026-12-27: time for the hand to come from his mouth, his back off the wall)
    if (FadeSeconds > 0)
    {
        // A fade begun while another is still under way fades from the pose shown, not the clip that was fading in (that
        // dropped the rest of the blend at once: the body jumped, the tail most - the squiggle, user 2026-11-12).
        bFadeFromSnapshot = FadeWeight > .02f;
        if (bFadeFromSnapshot) ++FadeSnapshotSerial;
        Fading = Base;
        FadingTime = BaseTime;
        FadeWeight = 1;
        FadeRate = 1 / FadeSeconds;
    }
    Base = Clip;
    BaseTime = Time;
    StateTime = 0;
}

float AChuckCharacter::FindGround(const FVector& Near, float Fallback) const
{
    // Visual contact only: it cannot climb a crate or bridge a gap.
    const float FloorZ = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckFootGround), false, this);
    const FVector Top(Near.X, Near.Y, FloorZ + 8.f);
    if (GetWorld()->LineTraceSingleByChannel(Hit, Top, Top - FVector(0, 0, 16), ECC_Visibility, Query)
        && Hit.ImpactNormal.Z >= .7f)
        return Hit.ImpactPoint.Z;
    return Fallback;
}

namespace
{
    using namespace ChuckClipData;  // generated from the clip manifest
    // Capsule travel of the authored start/stop clips (smoothstep speed ramps,
    // Tools/build_chuck_v1.py `travel`): u = t / duration.
    float StartTravelAt(float U) { return WalkSpeed * StartDuration * (U * U * U - U * U * U * U * .5f); }
    float StopTravelAt(float U) { return WalkSpeed * StopDuration * (U - U * U * U + U * U * U * U * .5f); }
    float InvertTravel(float (*Travel)(float), float Duration, float Distance)
    {
        float Low = 0, High = 1;
        for (int32 I = 0; I < 24; ++I)
        {
            const float U = (Low + High) * .5f;
            (Travel(U) < Distance ? Low : High) = U;
        }
        return (Low + High) * .5f * Duration;
    }
    constexpr float StopDeceleration = WalkSpeed * WalkSpeed / (2.f * StopTravel);
    constexpr float LandDeceleration = 1000.f;
    // Letting go mid-run brakes down to the saunter (about 22 cm), then the
    // authored WalkStop takes over. (1000 since the 225 cm/s run; 700 at 190.)
    constexpr float RunBrake = 1000.f;
    // A running landing without the stick: shed the run within a few cm,
    // before the landing paws lock (0.1 s).
    constexpr float RunLandDeceleration = 2500.f;
    // Saunter -> run blend on the capsule speed; the stride follows it.
    float RunBlendAt(float Speed) { return FMath::Clamp((Speed - WalkSpeed) / (RunSpeed - WalkSpeed), 0.f, 1.f); }
    // The sprint pose blends over the run on a timer (he drops onto all fours
    // as the burst starts, not once he is up to speed); the stride follows it.
    float LoopStride(float Speed, float Sprint) { return FMath::Lerp(FMath::Lerp(WalkStride, RunStride, RunBlendAt(Speed)), SprintStride, Sprint); }
    constexpr float SprintBlendIn = 10.f, SprintBlendOut = 7.f;   // 1/s
    constexpr float TurnMinAngle = 60.f;
    bool InStance(const float* Intervals, float End, float Time)
    {
        // Trimmed at interior plant/lift events so locks never catch a moving paw.
        for (int32 I = 0; I + 1 < 6 && Intervals[I] >= 0 && Intervals[I + 1] >= 0; I += 2)
        {
            const float A = Intervals[I] > 0 ? Intervals[I] + .02f : -1.f;
            const float B = Intervals[I + 1] < End ? Intervals[I + 1] - .02f : 1e3f;
            if (Time >= A && Time <= B) return true;
        }
        return false;
    }
    float RollTravelAt(float Time)
    {
        const float Frame = FMath::Clamp(Time * 30.f, 0.f, static_cast<float>(RollFrames));
        const int32 I = FMath::Min(FMath::FloorToInt(Frame), RollFrames - 1);
        return FMath::Lerp(RollTravel[I], RollTravel[I + 1], Frame - I);
    }
    float SlashTravelAt(float Time)
    {
        const float Frame = FMath::Clamp(Time * 30.f, 0.f, static_cast<float>(SlashFrames));
        const int32 I = FMath::Min(FMath::FloorToInt(Frame), SlashFrames - 1);
        return FMath::Lerp(SlashTravel[I], SlashTravel[I + 1], Frame - I);
    }
    // The speed that brings a clip-driven move to its travel by the next frame, making up what the last one missed. (2026-12-25)
    // Never much over the move's own speed: a long frame and then a short one asked for the whole miss at once, and on the desert's
    // slipface, which hardly brakes him, the landing roll left him doing 45 m/s, far out over the dunes.
    float CatchUpSpeed(float (*TravelAt)(float), float Time, float Done, float Dt)
    {
        const float Own = FMath::Max(TravelAt(Time + 1.f / 60.f) - TravelAt(Time), TravelAt(Time) - TravelAt(FMath::Max(0.f, Time - 1.f / 60.f))) * 60.f;
        return FMath::Min(FMath::Max(0.f, TravelAt(Time + Dt) - Done) / FMath::Max(Dt, 1e-4f), Own * 1.5f + 60.f);
    }
    // Upper-body slash layer envelope: in over 0.05 s, out over the last 0.15 s.
    float LayerWeightAt(float Time, float Length) { return FMath::SmoothStep(0.f, .05f, Time) * (1.f - FMath::SmoothStep(Length - .15f, Length, Time)); }
    FVector2D PathAt(const float (*Path)[2], int32 Frames, float Time)
    {
        const float Frame = FMath::Clamp(Time * 30.f, 0.f, static_cast<float>(Frames));
        const int32 I = FMath::Min(FMath::FloorToInt(Frame), Frames - 1);
        return FVector2D(FMath::Lerp(Path[I][0], Path[I + 1][0], Frame - I), FMath::Lerp(Path[I][1], Path[I + 1][1], Frame - I));
    }
    float TurnProfile(float Time)
    {
        const float Frame = FMath::Clamp(Time * 30.f, 0.f, static_cast<float>(TurnYawFrames));
        const int32 I = FMath::Min(FMath::FloorToInt(Frame), TurnYawFrames - 1);
        return FMath::Lerp(TurnYaw[I], TurnYaw[I + 1], Frame - I);
    }
}

void AChuckCharacter::DodgeToward(FVector2D Stick)
{
    if (Gait == EGait::Skate) { if (!IsSkateMounting() && SkateMount.IsValid()) SkateMount->Flip(); return; }   // (a flip in the air; on the ground, off it)
    if (IsJellyHanging()) { if (JellyMount.IsValid()) JellyMount->Release(false); return; }
    if (Gait == EGait::Trike) { if (!IsTrikeMounting() && TrikeMount.IsValid()) TrikeMount->Dismount(); return; }
    if (IsRiding()) { if (!IsRideMounting() && RideMount.IsValid()) RideMount->Dismount(); return; }   // (Roll on the hare: he slides off)
    auto* Movement = GetCharacterMovement();
    // Held or flung: nothing, and nothing kept for after (before, a press in the flight went off on the crash landing,
    // turning the roll on its side with the tumble's body turn still on).
    if (IsHelpless()) { DodgeBufferedAt = -1e3f; ++BlockedInputs; return; }
    if (IsAstral() || IsTalking()) return;
    if (Gait == EGait::Hang) { DropFromHang(); return; }  // dodge while hanging: let go
    if (Gait == EGait::Swing) { LeaveSwing(SwingDir * 30.f, false); return; }
    if (Gait == EGait::SwingLeap) return;
    if (IsDodging() || Movement->IsFalling() || Gait == EGait::Climb)
    {
        // Too soon: held for a moment and done as soon as he can.
        DodgeBufferedAt = GetWorld()->GetTimeSeconds(); DodgeBufferedStick = Stick;
        return;
    }
    if (Gait == EGait::WallRun) return;
    DodgeBufferedAt = -1e3f;
    // A dodge cuts a turn in place short (pressing a direction from standstill
    // starts one).
    if (Gait == EGait::Turn) Movement->SetMovementMode(MOVE_Walking);
    const FRotator View(0, ViewYaw, 0);
    const FVector Ahead = View.Vector(), Side = FRotationMatrix(View).GetUnitAxis(EAxis::Y);
    if (FMath::Abs(Stick.X) > .5f && FMath::Abs(Stick.X) > FMath::Abs(Stick.Y))
    {
        // Side jump: square up down the camera and spring toward the stick
        // (Unreal +Y is right; the source clip's +Y is Chuck's left).
        SetActorRotation(View);
        DodgeDirection = Side * FMath::Sign(Stick.X);
        bSideLong = bRunHeld;  // user 2026-09-29: long out of a run, short out of a walk
        Movement->StopMovementImmediately();
        Gait = EGait::SideJump;
        SetClip(Stick.X > 0 ? EClip::SideJumpRight : EClip::SideJumpLeft, 0, .08f);
    }
    else
    {
        // Roll toward the stick, or straight ahead. Enter the dive where its
        // speed matches the current pace, so a roll from the saunter flows.
        const FVector Wanted = Ahead * Stick.Y + Side * Stick.X;
        DodgeDirection = Wanted.SizeSquared2D() > .04f ? Wanted.GetSafeNormal2D() : GetActorForwardVector().GetSafeNormal2D();
        SetActorRotation(DodgeDirection.Rotation());
        const float Pace = GetVelocity().Size2D();
        float Entry = 0;
        while (Entry < .1f && (RollTravelAt(Entry + 1.f / 60.f) - RollTravelAt(Entry)) * 60.f < Pace) Entry += 1.f / 120.f;
        Gait = EGait::Roll;
        SetClip(EClip::Roll, Entry, .08f);
        PlaySfx(RollSounds, ESfx::Roll, RollVolume, Entry);
        RollDone = RollTravelAt(Entry);
    }
    bDodgeLaunched = bDodgeLanded = bStopPending = false;
}
FVector AChuckCharacter::StickWorld() const
{
    const FRotator View(0, ViewYaw, 0);
    return (View.Vector() * InputForward + FRotationMatrix(View).GetUnitAxis(EAxis::Y) * SideInput()).GetClampedToMaxSize(1.f);
}
void AChuckCharacter::StartSprintLeap()
{
    // Pushing off from the gallop, along the way he's going.
    auto* Movement = GetCharacterMovement();
    const FVector Along = GetVelocity().GetSafeNormal2D().IsNearlyZero() ? GetActorForwardVector().GetSafeNormal2D() : GetVelocity().GetSafeNormal2D();
    Movement->Velocity = Along * FMath::Max(static_cast<float>(GetVelocity().Size2D()), ChuckClipData::SprintLeapSpeed) + FVector(0, 0, ChuckClipData::SprintLeapVerticalSpeed);
    Gait = EGait::Air; bSprintLeap = true; bSprintLeapPending = bRunJump = false; SprintAirTime = 0;
    ++SprintLeaps;
    SetClip(EClip::SprintLeap, 0, .08f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SPRINT_LEAP takeoff=%d at=%s"), SprintLeaps, *GetActorLocation().ToString());
}
bool AChuckCharacter::TrySprint()
{
    auto* Movement = GetCharacterMovement();
    if (IsSprinting() || Stamina < 1.f || IsAstral() || IsTalking() || OwnsCapsule() || Movement->IsFalling() || StrafeHeld()) return false;
    if (Gait != EGait::Idle && Gait != EGait::Start && Gait != EGait::Loop && Gait != EGait::Stop && Gait != EGait::Land) return false;
    // Action events dispatch before this frame's axes: read the stick directly
    // so a direction pressed together with Ctrl counts. Standing still, the
    // press does nothing and costs nothing.
    if (InputComponent)
    {
        const float R = InputComponent->GetAxisValue(TEXT("Right")), F = InputComponent->GetAxisValue(TEXT("Forward"));
        if (R != 0 || F != 0) { InputRight = R; InputForward = F; }
    }
    if (FVector2D(InputRight, InputForward).SizeSquared() <= .04f) return false;
    bSprinting = true;
    RunupDir = FVector::ZeroVector; RunupLength = 0;
    ++Sprints;
    bRunHeld = true;   // he comes out of it still running
    bStopPending = false;
    if (Gait != EGait::Loop)
    {
        Gait = EGait::Loop; StateTime = 0;
        if (Base != EClip::WalkLoop) { WalkPhase = 0; SetClip(EClip::WalkLoop, 0, .12f); }
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SPRINT start=%d speed=%.1f"), Sprints, GetVelocity().Size2D());
    return true;
}
void AChuckCharacter::EndSprint(bool bShed)
{
    bSprinting = false;   // what stamina is left stays, and refills from there
    // Leaps, vaults and wall runs keep their run-speed tuning: the gaps and
    // walls were laid out for it.
    auto* Movement = GetCharacterMovement();
    const FVector Flat(Movement->Velocity.X, Movement->Velocity.Y, 0);
    if (bShed && Flat.Size() > ChuckClipData::RunSpeed)
    {
        const FVector Run = Flat.GetSafeNormal() * ChuckClipData::RunSpeed;
        Movement->Velocity = FVector(Run.X, Run.Y, Movement->Velocity.Z);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SPRINT end=%d shed=%d gait=%s at=%s air_s=%.2f stamina=%.3f"), Sprints, bShed ? 1 : 0, GetGaitName(), *GetActorLocation().ToString(), SprintAirTime, Stamina);
}
float AChuckCharacter::GetWorldTime() const { return GetWorld()->GetTimeSeconds(); }

void AChuckCharacter::LockStamina(float Seconds)
{
    StaminaLockUntil = FMath::Max(StaminaLockUntil, GetWorld()->GetTimeSeconds() + Seconds);
    Stamina = 1.f;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_STAMINA_LOCK seconds=%.1f"), Seconds);
}
bool AChuckCharacter::IsStaminaLocked() const { return GetWorld() && GetWorld()->GetTimeSeconds() < StaminaLockUntil; }
void AChuckCharacter::SpendStamina(float Cost)
{
    if (!IsStaminaLocked()) Stamina = FMath::Max(0.f, Stamina - Cost);
}
bool AChuckCharacter::IsClimbing() const
{
    return Gait == EGait::WallRun || Gait == EGait::WallSide || Gait == EGait::Swing || Gait == EGait::SwingLeap || (Gait == EGait::Air && bWallJumpFlight);
}
float AChuckCharacter::GetSprintCooldownLeft() const
{
    return IsSprinting() ? SprintCooldown : (1.f - Stamina) * SprintCooldown;
}
void AChuckCharacter::JumpReleased()
{
    bJumpDown = false;
    if (Gait == EGait::Skate) { if (SkateMount.IsValid()) SkateMount->Crouch(false); return; }   // (let go: the pop)
    StopJumping();
}
void AChuckCharacter::JumpPressed()
{
    bJumpDown = true;
    auto* Movement = GetCharacterMovement();
    const float Now = GetWorld()->GetTimeSeconds();
    if (Gait == EGait::Trike) { if (!IsTrikeMounting() && TrikeMount.IsValid()) TrikeMount->Dismount(); return; }   // (off the tricycle)
    if (Gait == EGait::Skate) { if (!IsSkateMounting() && SkateMount.IsValid()) SkateMount->Crouch(true); return; }   // (down on his knees, to pop as it is let go)
    if (IsRiding()) { if (RideMount.IsValid()) RideMount->Leap(); return; }   // (the hare's long leap)
    if (Gait == EGait::Vortex) return;   // (held, it lifts him in the wind: UpdateVortex)
    if (IsHelpless()) { AirJumpPressedAt = -1e3f; ++BlockedInputs; return; }   // (a crash landing is on the ground: no jump out of it)
    if (Gait == EGait::Climb || Gait == EGait::Crawl || IsAstral() || IsTalking()) return;
    if (Gait == EGait::Hang)
    {
        // From a hang: pulling away and jumping kicks off backward; otherwise
        // climb up (the stick still held from before the catch doesn't count;
        // pressed during the catch itself, up once he has hold).
        if (!bHangNeedsRelease && FVector::DotProduct(StickWorld(), -HangNormal) < -.3f) { WallNormal = HangNormal; WallJump(); }
        else if (HangClock < HangSnapTime) bHangClimbQueued = true;
        else TryHangUp();
        return;
    }
    if (Gait == EGait::Swing) { SwingJump(); return; }
    // Pressed in the flight between rings: on to the next as soon as he has this one.
    if (Gait == EGait::SwingLeap) { if (SwingLeapClock > SwingLeapTime - .35f) bSwingJumpQueued = true; return; }
    if (Gait == EGait::Ladder && GetChuckClimbables().IsValidIndex(LadderIndex))
    {
        WallNormal = -ChuckClimbFacing(GetChuckClimbables()[LadderIndex], static_cast<float>(GetActorLocation().Z)); LadderIndex = -1;
        LadderCooldownUntil = Now + .6f;
        WallJump(); return;
    }
    if (Gait == EGait::WallRun || Gait == EGait::WallSide || (Movement->IsFalling() && Now < WallCoyoteUntil)) { WallJump(); return; }
    // Off a small step at a sprint (still within its grace): the leap all the same.
    if (Movement->IsFalling() && IsSprinting() && Gait == EGait::Air && !bSprintLeap && SprintAirTime < SprintDropGrace && RunupLength >= SprintLeapRunup) { StartSprintLeap(); PlaySfx(JumpSounds, ESfx::Jump, JumpVolume); return; }
    if (Movement->IsFalling()) { AirJumpPressedAt = Now; return; }  // buffered for a wall reached just after
    // Jump with a strafe key down is a side jump that way, whatever else is
    // held (user 2026-09-30: running forward, press strafe + jump together to
    // hop sideways). Sideways only, never diagonal. The keys are read from the
    // controller's live key state, so a strafe key pressed on the same frame
    // as jump counts (action events run before that frame's axes; the axis
    // bindings themselves go stale once input is switched off).
    const bool bGrounded = Gait == EGait::Idle || Gait == EGait::Start || Gait == EGait::Loop || Gait == EGait::Stop || Gait == EGait::Land || Gait == EGait::Strafe || Gait == EGait::Turn;
    float Side = FMath::Sign(StrafeKeys);
    bool bTrigger = StrafeTrigger > .3f || bTestStrafe;
    if (const APlayerController* PC = Cast<APlayerController>(Controller))
    {
        const float Keys = (PC->IsInputKeyDown(EKeys::E) ? 1.f : 0.f) - (PC->IsInputKeyDown(EKeys::Q) ? 1.f : 0.f);  // DefaultInput.ini StrafeKeys
        if (Keys != 0) Side = Keys;
        bTrigger = bTrigger || PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis) > .3f;
    }
    // Held LT: the stick's sideways push picks the side.
    if (Side == 0 && bTrigger && FMath::Abs(InputRight) > .3f) Side = FMath::Sign(InputRight);
    if (Side != 0 && bGrounded)
    {
        ++StrafeJumps;
        DodgeToward(FVector2D(Side, 0));
        return;
    }
    // Vaults and side wall runs out of a sprint are tuned for the run: try
    // them at run speed (they take over the capsule, which ends the sprint).
    const FVector Before = Movement->Velocity;
    if (IsSprinting())
    {
        const FVector Run = FVector(Before.X, Before.Y, 0).GetClampedToMaxSize(ChuckClipData::RunSpeed);
        Movement->Velocity = FVector(Run.X, Run.Y, Before.Z);
    }
    // At a run at something low and thin: over it in stride.
    if (bGrounded && Gait == EGait::Loop && RunWeight > .5f && TryVault()) return;
    // At a run with a wall right beside him: along the wall (not a side jump, not from a walk).
    if (bGrounded && Gait == EGait::Loop && RunWeight > .5f && TryWallSideRun()) return;
    Movement->Velocity = Before;
    // At a sprint with a run-up behind him: the long leap, carrying on into
    // the gallop. Without one, the ordinary running jump (the sprint ends,
    // keeping its stamina).
    bSprintLeapPending = IsSprinting() && bGrounded && Gait == EGait::Loop && RunupLength >= SprintLeapRunup;
    if (IsSprinting() && !bSprintLeapPending) EndSprint(true);
    if (bGrounded) JumpMountUntil = Now + JumpMountWindow;   // (a mount he jumps at: TryJumpMount)
    Jump();
}
bool AChuckCharacter::TryJumpMount()
{
    // A calm hare or a jellyfish's arms within reach of his jump, and he going at it (or right over it): onto it.
    if (Gait != EGait::Air || GetWorld()->GetTimeSeconds() >= JumpMountUntil || !CanBeginRide()) return false;
    auto Toward = [&](const FVector& At)
    {
        const FVector To = (At - GetActorLocation()) * FVector(1, 1, 0);
        if (To.Size() < 55.f) return true;
        const FVector Way = GetVelocity().Size2D() > 60.f ? GetVelocity().GetSafeNormal2D() : GetActorForwardVector().GetSafeNormal2D();
        return FVector::DotProduct(To.GetSafeNormal(), Way) > .25f;
    };
    if (AFeyHare* Hare = AFeyHare::MountPrompt(this)) if (Toward(Hare->GetActorLocation()) && Hare->Mount(this)) { ++JumpMounts; JumpMountUntil = -1.f; UE_LOG(LogTemp, Display, TEXT("CHUCK_JUMP_MOUNT hare=1")); return true; }
    if (AFeyJelly* Jelly = AFeyJelly::HoldPrompt(this)) if (Toward(Jelly->GetGrip()) && Jelly->Hold(this)) { ++JumpMounts; JumpMountUntil = -1.f; UE_LOG(LogTemp, Display, TEXT("CHUCK_JUMP_MOUNT jelly=1")); return true; }
    if (ACityTrike* Trike = ACityTrike::MountPrompt(this)) if (Toward(Trike->GetActorLocation()) && Trike->Mount(this)) { ++JumpMounts; JumpMountUntil = -1.f; UE_LOG(LogTemp, Display, TEXT("CHUCK_JUMP_MOUNT trike=1")); return true; }
    if (ASandSkate* Skate = ASandSkate::MountPrompt(this)) if (GetVelocity().Z < 60.f && Toward(Skate->GetActorLocation()) && Skate->Mount(this)) { ++JumpMounts; JumpMountUntil = -1.f; UE_LOG(LogTemp, Display, TEXT("CHUCK_JUMP_MOUNT skate=1")); return true; }
    return false;
}
bool AChuckCharacter::TryEnterWallRun()
{
    // Jump into a wall while pushing toward it (or arrive from a wall jump)
    // and Chuck runs up it. Generous: a sphere probe reaching WallReach past
    // the capsule, anything within 60 degrees of head-on, any wall that isn't
    // the one he just left.
    auto* Movement = GetCharacterMovement();
    FVector Probe = (bWallJumpFlight || Gait == EGait::SideJump) ? Movement->Velocity.GetSafeNormal2D() : StickWorld().GetSafeNormal2D();
    // Stopped short by an eave or ledge in a wall jump's flight: still the way he faces.
    if (Probe.IsNearlyZero() && bWallJumpFlight) Probe = GetActorForwardVector().GetSafeNormal2D();
    if (Probe.IsNearlyZero()) return false;
    const float Reach = GetCapsuleComponent()->GetScaledCapsuleRadius() + WallReach;
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckWall), false, this);
    bool bHit = false, bFeetOnly = false;
    for (const float Height : {5.f, -15.f, -21.f, -27.f})  // chest, then hips (a top below his chest), then lower (a top at his hips)
    {
        const FVector From = GetActorLocation() + FVector(0, 0, Height);
        bHit = GetWorld()->SweepSingleByChannel(Hit, From, From + Probe * (Reach - 4.f), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(4.f), Query)
            && Hit.ImpactNormal.Z >= -.3f && Hit.ImpactNormal.Z <= (IsStaminaLocked() ? .85f : .3f);
        if (bHit) { bFeetOnly = Height < -20.f; break; }
    }
    if (!bHit) return TryGrabEdge(Probe);
    const FVector Normal = FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0).GetSafeNormal();
    if (FVector::DotProduct(Probe, -Normal) < .5f) return false;
    // A top edge within reach: grab it (any wall, even the one just left).
    FVector Edge; bool bRoom = false;
    if (Movement->Velocity.Z > -400.f && GetWorld()->GetTimeSeconds() >= LedgeCooldownUntil)
    {
        if (!bFeetOnly && FindLedge(Normal, Hit.ImpactPoint, -15.f, 45.f, Edge, bRoom) && HangFits(Normal, Edge))
        {
            EnterHang(Normal, Edge, bRoom);
            return true;
        }
        // Arriving with the top already at his hips (a leap a little high):
        // scramble straight on rather than bounce off the edge.
        if (FindLedge(Normal, Hit.ImpactPoint, -34.f, -15.f, Edge, bRoom, false) && bRoom)
        {
            StartClimb(true, Normal, Edge);
            ++LedgeScrambles;
            return true;
        }
    }
    if (TryGrabEdge(Probe)) return true;
    if (bFeetOnly || Movement->Velocity.Z < -250.f) return false;   // no wall run off a face below his hips
    if (!LastWallNormal.IsZero() && FVector::DotProduct(Normal, LastWallNormal) > .7f) return false;
    EnterWallRun(Hit, Normal);
    return true;
}
void AChuckCharacter::EnterWallRun(const FHitResult& Hit, const FVector& Normal)
{
    auto* Movement = GetCharacterMovement();
    const bool bFromSideJump = Gait == EGait::SideJump;
    WallNormal = Normal;
    // Snug against the wall (capsule surface 0.5 cm off it), facing it.
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    FVector Location = GetActorLocation();
    Location += Normal * (Radius + .5f - FVector::DotProduct(Location - Hit.ImpactPoint, Normal));
    SetActorLocation(Location, true);
    SetActorRotation((-Normal).Rotation());
    Movement->SetMovementMode(MOVE_Flying);
    Movement->BrakingDecelerationFlying = 0;
    Gait = EGait::WallRun;
    WallRunClock = 0; WallPhase = 0; WallPrevZ = static_cast<float>(GetActorLocation().Z);
    PlaySfx(ClimbSounds, ESfx::Climb, ClimbVolume);   // the first paw bites
    bWallAuto = bWallJumpFlight || bFromSideJump; bWallJumpFlight = false; bRunJump = bSprintLeap = false;
    {
        FHitResult Behind;
        FCollisionQueryParams BehindQuery(SCENE_QUERY_STAT(ChuckChimney), false, this);
        const FVector Center = GetActorLocation();
        bChimney = GetWorld()->LineTraceSingleByChannel(Behind, Center, Center + Normal * 250.f, ECC_Visibility, BehindQuery)
            && FVector::DotProduct(FVector(Behind.ImpactNormal.X, Behind.ImpactNormal.Y, 0).GetSafeNormal(), -Normal) > .8f;
    }
    ++WallRuns;
    SpendStamina(WallRunStaminaCost);
    SetClip(EClip::WallRun, 0, .08f);
    if (GetWorld()->GetTimeSeconds() - AirJumpPressedAt < WallBuffer) { AirJumpPressedAt = -1e3f; WallJump(); }
}
bool AChuckCharacter::FindLedge(const FVector& Normal, const FVector& FacePoint, float MinAbove, float MaxAbove, FVector& OutEdge, bool& bRoom, bool bThin) const
{
    // A walkable top between MinAbove and MaxAbove (relative to his centre),
    // just beyond the face in front of him, where the face really ends.
    const FVector Center = GetActorLocation();
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckLedge), false, this);
    FHitResult Top;
    // 8 cm in from the face; failing that 2.5 cm in, for a thin top (a rail's 6 cm bar, 2026-11-11).
    bool bTop = false;
    for (const float In : {8.f, 2.5f})
    {
        if (In < 8.f && !bThin) break;
        const FVector Over = FacePoint - Normal * In;
        const FVector Start(Over.X, Over.Y, Center.Z + MaxAbove + 5.f), End(Over.X, Over.Y, Center.Z + MinAbove);
        if (GetWorld()->LineTraceSingleByChannel(Top, Start, End, ECC_Visibility, Query) && !Top.bStartPenetrating && Top.ImpactNormal.Z >= .7f) { bTop = true; break; }
    }
    if (!bTop) return false;
    // A "top" with something solid right on it is a face inside a roof or wall (the trace began inside it), not an edge.
    if (GetWorld()->OverlapBlockingTestByChannel(Top.ImpactPoint + FVector(0, 0, 3.f), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(1.5f), Query)) return false;
    // Nothing just above the top: the lip trace follows the top's own slope
    // inward, so a pitched roof's eave counts as an edge (a level trace would
    // run into the rising roof and reject it).
    const float Rise = -FVector::DotProduct(Top.ImpactNormal, -Normal) / Top.ImpactNormal.Z;   // cm up per cm inward
    FHitResult Above;
    const FVector Lip = FVector(FacePoint.X, FacePoint.Y, Top.ImpactPoint.Z + 6.f - 10.f * Rise) + Normal * 2.f;
    if (GetWorld()->LineTraceSingleByChannel(Above, Lip, Lip - Normal * 14.f + FVector(0, 0, 14.f * Rise), ECC_Visibility, Query)) return false;
    // An overhang (a roof's eave, a coping stone): the top carries on out past
    // the face below. His paws take its outer lip, where it really ends.
    FVector LipAt = FacePoint;
    float LipZ = static_cast<float>(Top.ImpactPoint.Z);
    for (float Out = 2.f; Out <= 24.f; Out += 2.f)
    {
        const FVector At = FacePoint + Normal * Out;
        const float Expect = static_cast<float>(Top.ImpactPoint.Z) - Rise * (Out + 8.f);
        FHitResult Eave;
        if (!GetWorld()->LineTraceSingleByChannel(Eave, FVector(At.X, At.Y, Expect + 6.f), FVector(At.X, At.Y, Expect - 6.f), ECC_Visibility, Query)
            || Eave.bStartPenetrating || Eave.ImpactNormal.Z < .7f) break;
        LipAt = At; LipZ = static_cast<float>(Eave.ImpactPoint.Z);
    }
    OutEdge = FVector(LipAt.X, LipAt.Y, LipZ);
    if (IsDockPantrySkyRim(OutEdge)) return false;   // the sky hole's rim crumbles under his paws
    FVector Stand;
    bRoom = FindStand(Normal, OutEdge, Radius + 4.f, Stand);
    return true;
}
bool AChuckCharacter::FindStand(const FVector& Normal, const FVector& Edge, float In, FVector& OutStand) const
{
    // Up on the top, a little in from the edge; on a slope he settles where
    // the capsule's round bottom rests, and a spot that is blocked (a chimney,
    // the roof rising into it) moves him further in.
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckStand), false, this);
    for (const float Extra : {0.f, 6.f, 14.f, 24.f})
    {
        const FVector At = Edge - Normal * (In + Extra);
        FHitResult Floor;
        const FVector From(At.X, At.Y, Edge.Z + 30.f + .9f * (In + Extra)), To(At.X, At.Y, Edge.Z - 12.f);
        if (!GetWorld()->LineTraceSingleByChannel(Floor, From, To, ECC_Visibility, Query) || Floor.bStartPenetrating || Floor.ImpactNormal.Z < .7f) continue;
        const FVector Stand(At.X, At.Y, Floor.ImpactPoint.Z + Half + 1.f + Radius * (1.f / Floor.ImpactNormal.Z - 1.f));
        if (!GetWorld()->OverlapBlockingTestByChannel(Stand + FVector(0, 0, 1.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius, Half), Query))
        {
            OutStand = Stand;
            return true;
        }
    }
    return false;
}
FVector AChuckCharacter::HangHoldAt(const FVector& Edge) const
{
    return Edge + HangNormal * (GetCapsuleComponent()->GetScaledCapsuleRadius() + .5f + HangOut) - FVector(0, 0, HangDrop + HangLower);
}
bool AChuckCharacter::TryDropHang()
{
    // Walked gently off an edge (not jumped, not running): turn round and grab
    // it, GTA-style, if the drop below is more than a step.
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Location = GetActorLocation();
    FVector Out = GetVelocity().GetSafeNormal2D();
    if (Out.IsNearlyZero()) Out = GetActorForwardVector().GetSafeNormal2D();
    const float TopZ = static_cast<float>(Location.Z) - Half;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckDropHang), false, this);
    // The face he just stepped over, a little under the top.
    FHitResult Face;
    const FVector From = Location + Out * (Radius + 6.f) + FVector(0, 0, -Half - 8.f);
    if (!GetWorld()->LineTraceSingleByChannel(Face, From, From - Out * (2.f * Radius + 30.f), ECC_Visibility, Query)
        || Face.bStartPenetrating || FMath::Abs(Face.ImpactNormal.Z) > .3f) return false;
    const FVector Normal = FVector(Face.ImpactNormal.X, Face.ImpactNormal.Y, 0).GetSafeNormal();
    if (FVector::DotProduct(Normal, Out) < .6f) return false;
    // Only worth hanging over a real drop.
    FHitResult Below;
    const FVector Probe = FVector(Face.ImpactPoint.X, Face.ImpactPoint.Y, TopZ - 2.f) + Normal * (Radius + 5.f);
    if (GetWorld()->LineTraceSingleByChannel(Below, Probe, Probe - FVector(0, 0, DropHangMinDrop), ECC_Visibility, Query)) return false;
    FVector Edge; bool bRoom = false;
    if (!FindLedge(Normal, Face.ImpactPoint, -Half - 15.f, -Half + 12.f, Edge, bRoom) || !HangFits(Normal, Edge)) return false;
    const float Yaw = GetActorRotation().Yaw;
    EnterHang(Normal, Edge, bRoom);
    // Swing round to face the wall on the way down rather than snapping.
    SetActorRotation(FRotator(0, Yaw, 0));
    HangYawFrom = Yaw; HangSnapTime = .35f;
    bHangNeedsRelease = true;
    ++DropHangs;
    return true;
}
bool AChuckCharacter::FindHangClear(const FVector& Normal, const FVector& Edge, float Inset, float Feet, float& Out, float& Lower) const
{
    // Where he can hang from this edge without being inside anything: as held, or a little further out and lower. Feet
    // is how far his feet may sink into a floor right under him (a low rail over a deck: as it always was).
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckHangClear), false, this);
    for (const float L : {0.f, 8.f, 16.f, 24.f})
        for (const float O : {0.f, 5.f, 10.f, 15.f})
        {
            const FVector Hold = Edge + Normal * (Radius + .5f + O) - FVector(0, 0, HangDrop + L);
            // His feet may rest in a floor right under him (a low rail over the deck he stands on), up to Feet; not in a
            // wall bellying in under the edge (the hull under a gunport) or anything else.
            float Lift = 0;
            FHitResult Floor;
            if (Feet > 0 && GetWorld()->LineTraceSingleByChannel(Floor, Hold, Hold - FVector(0, 0, Half + 2.f), ECC_Pawn, Query) && !Floor.bStartPenetrating && Floor.ImpactNormal.Z > .7f)
                Lift = FMath::Clamp(static_cast<float>(Floor.ImpactPoint.Z - (Hold.Z - Half)) + 1.f, 0.f, Feet);
            const FVector At = Hold + FVector(0, 0, Lift * .5f);
            if (!GetWorld()->OverlapBlockingTestByChannel(At, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius - Inset, FMath::Max(Radius, Half - Inset - Lift * .5f)), Query)) { Out = O; Lower = L; return true; }
        }
    return false;
}
bool AChuckCharacter::HangFits(const FVector& Normal, const FVector& Edge) const
{
    // An edge with no room under it to hang (a timber's side on a solid stack, a sill over a hull that bellies in) is no
    // edge: hanging there would leave him inside it (the robot playtester, 2026-11-14).
    // (2026-12-06) Not the rims of the openings round Zephyros' vortex: off one, he drops into the wind.
    if (const FChuckWindColumn* W = GetChuckWindColumn())
        if (FVector2D(Edge.X - W->Base.X, Edge.Y - W->Base.Y).Size() < W->Radius + 60.f && Edge.Z > W->Base.Z - 100.f && Edge.Z < W->TopZ + 400.f) return false;
    float Out = 0, Lower = 0;
    if (FindHangClear(Normal, Edge, 3.f, 16.f, Out, Lower)) return true;
    TArray<FOverlapResult> Hits;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckHangFits), false, this);
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius(), Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    GetWorld()->OverlapMultiByChannel(Hits, Edge + Normal * (Radius + .5f) - FVector(0, 0, HangDrop), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius - 3.f, Half - 3.f), Query);
    FString What; for (const FOverlapResult& H : Hits) if (H.bBlockingHit) What += FString::Printf(TEXT("%s/%s "), *GetNameSafe(H.GetActor()), *GetNameSafe(H.GetComponent()));
    UE_LOG(LogTemp, Display, TEXT("CHUCK_HANG_REFUSED at=%s normal=%s in=%s"), *Edge.ToString(), *Normal.ToString(), *What);
    return false;
}
void AChuckCharacter::EnterHang(const FVector& Normal, const FVector& Edge, bool bRoom)
{
    auto* Movement = GetCharacterMovement();
    Movement->SetMovementMode(MOVE_Flying);
    Movement->StopMovementImmediately();
    SetActorRotation((-Normal).Rotation());
    Gait = EGait::Hang;
    HangNormal = Normal; HangEdge = Edge; HangFrom = GetActorLocation();
    // Under an eave the usual hang would put his head in the roof: hang a
    // little further out and lower instead, clear of it.
    // Clear of everything if it can be; else the spot HangFits allowed (a centimetre or two in, or his feet in the floor);
    // never the plain hold when that is further in (seed 7's hull under the gunport, 2026-11-14).
    if (!FindHangClear(Normal, Edge, 1.f, 0.f, HangOut, HangLower))
    {
        if (!FindHangClear(Normal, Edge, 3.f, 16.f, HangOut, HangLower)) HangOut = HangLower = 0;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_HANG_TIGHT at=%s out=%.0f lower=%.0f"), *Edge.ToString(), HangOut, HangLower);
    }
    HangClock = 0; HangHold = 0; bHangRoom = bRoom; HangSnapTime = .12f; HangYawFrom = (-Normal).Rotation().Yaw; bCornerCarry = false;
    // Still pushing the way the last wall jump went (away from this wall): that
    // stick doesn't let go of the edge he just caught; it counts once released.
    bHangNeedsRelease = FVector::DotProduct(StickWorld(), -Normal) < -.3f;
    // Jump pressed on the way up to it: over the top as soon as he has hold.
    FVector PerchAt;
    bHangClimbQueued = GetWorld()->GetTimeSeconds() - AirJumpPressedAt < .3f && (bRoom || FindPerch(Normal, Edge, PerchAt));
    if (bHangClimbQueued) AirJumpPressedAt = -1e3f;
    LastWallNormal = Normal; bWallJumpFlight = false; WallCoyoteUntil = -1; bRunJump = bSprintLeap = false;
    ++Hangs;
    SetClip(EClip::Hang, 0, .1f);
}
bool AChuckCharacter::TryHangCorner(const FVector& Along, float Side)
{
    // The edge ran out while shimmying toward Along. Inside corner: a wall
    // ahead facing back at him with an edge at the same height - turn onto
    // it. Outside corner: the edge wraps round the end of this face onto the
    // side face (facing Along) - go round it. Otherwise he just stops.
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    const FVector Center = GetActorLocation();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckCorner), false, this);
    FVector Edge; bool bRoom = false;
    FHitResult Ahead;
    const FVector Chest = Center + FVector(0, 0, 10);
    if (GetWorld()->LineTraceSingleByChannel(Ahead, Chest, Chest + Along * (Radius + 12.f), ECC_Visibility, Query)
        && FMath::Abs(Ahead.ImpactNormal.Z) < .3f)
    {
        const FVector Normal = FVector(Ahead.ImpactNormal.X, Ahead.ImpactNormal.Y, 0).GetSafeNormal();
        if (FVector::DotProduct(Normal, -Along) > .7f)
        {
            const FVector Face = FVector(Ahead.ImpactPoint.X, Ahead.ImpactPoint.Y, HangEdge.Z) + HangNormal * 8.f;
            if (FindLedge(Normal, Face, HangDrop - 8.f, HangDrop + 8.f, Edge, bRoom))
            {
                ++InnerCorners;
                TurnHangCorner(Normal, Edge, bRoom, Side);
                return true;
            }
        }
        return false;
    }
    // Outside: find where this face's edge ends (2 cm steps), then the side face.
    float Last = -1.f;
    for (float Step = 0.f; Step <= 16.f; Step += 2.f)
    {
        FVector Probe; bool bProbeRoom = false;
        if (FindLedge(HangNormal, HangEdge + Along * Step, HangDrop - 8.f, HangDrop + 8.f, Probe, bProbeRoom)) Last = Step;
        else break;
    }
    if (Last < 0.f) return false;
    const FVector Corner = HangEdge + Along * (Last + 1.f);
    const FVector Face = Corner - HangNormal * (Radius + 8.f);
    if (!FindLedge(Along, Face, HangDrop - 8.f, HangDrop + 8.f, Edge, bRoom)) return false;
    ++OuterCorners;
    TurnHangCorner(Along, Edge, bRoom, Side);
    return true;
}
void AChuckCharacter::TurnHangCorner(const FVector& Normal, const FVector& Edge, bool bRoom, float Side)
{
    bCornerCarry = true; CornerCarrySide = FMath::Sign(Side);
    CornerCarryStick = FVector2D(InputRight, InputForward).GetSafeNormal();
    // Swing round onto the new face over 0.3 s (position and facing blend).
    HangYawFrom = GetActorRotation().Yaw;
    HangFrom = GetActorLocation();
    HangNormal = Normal; HangEdge = Edge; bHangRoom = bRoom;
    HangClock = 0; HangHold = 0; HangSnapTime = .3f;
    LastWallNormal = Normal;
    SetClip(EClip::Hang, BaseTime, .15f);
}
void AChuckCharacter::LandingRoll()
{
    // A fall from more than a short height: tuck into a roll on touchdown,
    // toward the stick, else the way he was going, else straight ahead.
    auto* Movement = GetCharacterMovement();
    FVector Direction = StickWorld().GetSafeNormal2D();
    if (Direction.IsNearlyZero()) Direction = Movement->Velocity.GetSafeNormal2D();
    if (Direction.IsNearlyZero()) Direction = GetActorForwardVector().GetSafeNormal2D();
    DodgeDirection = Direction;
    SetActorRotation(Direction.Rotation());
    Gait = EGait::Roll;
    const float Entry = .12f;  // past the standing dive: straight into the tuck
    SetClip(EClip::Roll, Entry, .06f);
    RollDone = RollTravelAt(Entry);
    bDodgeLaunched = bDodgeLanded = bStopPending = bRunJump = bSprintLeap = bSprintLeapPending = bHardLanding = false;
    PlaySfx(LandSounds, ESfx::Land, LandVolume * .8f);
    PlaySfx(RollSounds, ESfx::Roll, RollVolume, Entry);
    ++LandingRolls;
}
void AChuckCharacter::DropFromHang()
{
    auto* Movement = GetCharacterMovement();
    Movement->SetMovementMode(MOVE_Falling);
    Movement->Velocity = HangNormal * 30.f;
    WallNormal = HangNormal;
    LedgeCooldownUntil = GetWorld()->GetTimeSeconds() + .4f;  // don't re-grab it on the way down
    WallCoyoteUntil = GetWorld()->GetTimeSeconds() + WallCoyote;
    Gait = EGait::Air;
    SetClip(EClip::JumpLoop, 0, .15f);
}
void AChuckCharacter::StartClimb(bool bMantle, const FVector& Normal, const FVector& Edge, const FVector* StandAt)
{
    // The capsule follows the clip's authored path, scaled to the real step:
    // up to standing on the top, and far enough in to stand clear of the edge.
    auto* Movement = GetCharacterMovement();
    Movement->SetMovementMode(MOVE_Flying);
    Movement->StopMovementImmediately();
    ClimbStart = GetActorLocation();
    bClimbReverse = false;
    ClimbDir = -Normal;
    // To where he will stand: the first clear spot in from the edge (on a
    // pitched roof, up the slope); a flat top gives the authored distances.
    FVector Stand;
    if (StandAt) Stand = *StandAt;
    else if (!FindStand(Normal, Edge, bMantle ? 17.f : 18.5f, Stand)) Stand = Edge - Normal * (bMantle ? 17.f : 18.5f) + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 1.f);
    ClimbRise = static_cast<float>(Stand.Z - ClimbStart.Z);
    ClimbAdvance = static_cast<float>(FVector::DotProduct(Stand - ClimbStart, -Normal));
    bClimbMantle = bMantle;
    SetActorRotation((-Normal).Rotation());
    Gait = EGait::Climb;
    if (bMantle) ++Mantles; else ++PullUps;
    SetClip(bMantle ? EClip::Mantle : EClip::PullUp, 0, bMantle ? .08f : .05f);
}
bool AChuckCharacter::TryHangUp()
{
    // Up from a hang (user 2026-11-11: "like in other games ... even if you won't be able to stand easily on the surface
    // you climb up to"): over the top where there is room; else up onto a narrow top (a rail's cap), balanced on it;
    // else (something over that top: a double rail's cap over its middle bar) up to the next edge in reach.
    if (bHangRoom) { StartClimb(false, HangNormal, HangEdge); return true; }
    FVector Perch;
    if (FindPerch(HangNormal, HangEdge, Perch))
    {
        ++PerchClimbs;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_PERCH_CLIMB edge=%s stand=%s"), *HangEdge.ToString(), *Perch.ToString());
        StartClimb(false, HangNormal, HangEdge, &Perch);
        return true;
    }
    return TryHangHop();
}
bool AChuckCharacter::FindPerch(const FVector& Normal, const FVector& Edge, FVector& OutStand) const
{
    // How deep the top runs in from the edge at the edge's own height (a rail's cap, a coping, a beam), then the
    // capsule stood on its middle: room for him there, nothing over it.
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckPerch), false, this);
    float Deep = 0;
    for (float In = 1.f; In <= 40.f; In += 1.5f)
    {
        const FVector At = Edge - Normal * In;
        FHitResult Top;
        if (!GetWorld()->LineTraceSingleByChannel(Top, FVector(At.X, At.Y, Edge.Z + 8.f), FVector(At.X, At.Y, Edge.Z - 5.f), ECC_Visibility, Query)
            || Top.bStartPenetrating || Top.ImpactNormal.Z < .7f || FMath::Abs(Top.ImpactPoint.Z - Edge.Z) > 4.f) break;
        Deep = In;
    }
    if (Deep < 4.f) return false;
    const FVector Mid = Edge - Normal * FMath::Min(Deep * .5f + .5f, Radius + 4.f);
    FHitResult Floor;
    if (!GetWorld()->LineTraceSingleByChannel(Floor, FVector(Mid.X, Mid.Y, Edge.Z + 8.f), FVector(Mid.X, Mid.Y, Edge.Z - 6.f), ECC_Visibility, Query)
        || Floor.bStartPenetrating || Floor.ImpactNormal.Z < .7f) return false;
    const FVector Stand(Mid.X, Mid.Y, Floor.ImpactPoint.Z + Half + 1.f);
    if (GetWorld()->OverlapBlockingTestByChannel(Stand + FVector(0, 0, 1.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius, Half), Query)) return false;
    OutStand = Stand;
    return true;
}
bool AChuckCharacter::TryHangHop()
{
    // A face above the edge he hangs from, a little in front of him, with an edge of its own in reach: up to hang from
    // that one (from a double rail's middle bar to its cap). Searched upward from just over this edge.
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    const FVector Center = GetActorLocation();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckHangHop), false, this);
    for (float Z = static_cast<float>(HangEdge.Z) + 8.f; Z <= static_cast<float>(HangEdge.Z) + 56.f; Z += 4.f)
    {
        const FVector From(Center.X, Center.Y, Z);
        FHitResult Face;
        if (!GetWorld()->LineTraceSingleByChannel(Face, From, From - HangNormal * (Radius + HangOut + 24.f), ECC_Visibility, Query)
            || Face.bStartPenetrating || FMath::Abs(Face.ImpactNormal.Z) > .3f) continue;
        const FVector Normal = FVector(Face.ImpactNormal.X, Face.ImpactNormal.Y, 0).GetSafeNormal();
        if (FVector::DotProduct(Normal, HangNormal) < .7f) continue;
        // Where that face ends going up (a bar may be only a few centimetres deep, too thin for FindLedge's look 8 cm
        // in): a centimetre at a time until the level trace misses it, then its top just in from the face.
        const float FaceDist = static_cast<float>((Face.ImpactPoint - From).Size2D());
        float TopZ = Z; bool bEnds = false;
        for (float Up = 1.f; Up <= 40.f; Up += 1.f)
        {
            FHitResult Still;
            const FVector At(Center.X, Center.Y, Z + Up);
            if (!GetWorld()->LineTraceSingleByChannel(Still, At, At - HangNormal * (FaceDist + 4.f), ECC_Visibility, Query)) { bEnds = true; break; }
            if (Still.Distance < FaceDist - 4.f) { bEnds = true; break; }   // (2026-12-28) something nearer begins here (a gutter out from its wall): looked at next, as a face of its own
            TopZ = Z + Up;
        }
        if (!bEnds) continue;
        FHitResult Top;
        const FVector In = Face.ImpactPoint - Normal * 1.5f;
        if (!GetWorld()->LineTraceSingleByChannel(Top, FVector(In.X, In.Y, TopZ + 3.f), FVector(In.X, In.Y, TopZ - 3.f), ECC_Visibility, Query) || Top.bStartPenetrating || Top.ImpactNormal.Z < .7f) { Z = TopZ; continue; }
        const FVector Edge(Face.ImpactPoint.X, Face.ImpactPoint.Y, Top.ImpactPoint.Z);
        if (Edge.Z < HangEdge.Z + 6.f || Edge.Z > HangEdge.Z + 60.f) { Z = TopZ; continue; }
        // Nothing lying right on it (a top inside a wall is no edge).
        if (GetWorld()->OverlapBlockingTestByChannel(Edge + FVector(0, 0, 3.f) - Normal * 1.5f, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(1.f), Query)) { Z = TopZ; continue; }
        if (!HangFits(Normal, Edge)) { Z = TopZ; continue; }
        FVector Stand;
        const bool bRoom = FindStand(Normal, Edge, Radius + 4.f, Stand);
        const FVector Was = HangEdge;
        EnterHang(Normal, Edge, bRoom);
        HangSnapTime = .3f;   // a reach and a pull up to it, not a snap
        ++HangHops;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_HANG_HOP from=%s to=%s rise=%.1f room=%d"), *Was.ToString(), *Edge.ToString(), Edge.Z - Was.Z, bRoom ? 1 : 0);
        return true;
    }
    return false;
}
bool AChuckCharacter::TryMantle()
{
    // Walking into a knee-high ledge: hop onto it (the only fully automatic
    // move, since it only does what he was already trying to do).
    auto* Movement = GetCharacterMovement();
    const FVector Direction = Movement->GetCurrentAcceleration().GetSafeNormal2D();
    if (Direction.IsNearlyZero()) return false;
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector From = GetActorLocation() + FVector(0, 0, -Half + MantleMin + 3.f);
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckMantle), false, this);
    if (!GetWorld()->SweepSingleByChannel(Hit, From, From + Direction * (Radius + 3.f), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(3.f), Query)) return false;
    if (FMath::Abs(Hit.ImpactNormal.Z) > .3f) return false;
    const FVector Normal = FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0).GetSafeNormal();
    if (FVector::DotProduct(Direction, -Normal) < .6f) return false;
    FVector Edge; bool bRoom = false;
    if (!FindLedge(Normal, Hit.ImpactPoint, -Half + MantleMin, -Half + MantleMax, Edge, bRoom, false) || !bRoom) return false;
    StartClimb(true, Normal, Edge);
    return true;
}
bool AChuckCharacter::TryGrabEdge(const FVector& Probe)
{
    // "Look hard, be easy": any top edge his paws can reach ahead of him is
    // caught - a wall's top, the cut end of a pitched roof's eave, and an eave
    // jutting out over the wall he came up (it stops his head before the
    // usual reach finds its top: he stretches up for its lip instead).
    auto* Movement = GetCharacterMovement();
    if (Probe.IsNearlyZero() || Movement->Velocity.Z < -400.f || GetWorld()->GetTimeSeconds() < LedgeCooldownUntil) return false;
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Center = GetActorLocation();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckGrabEdge), false, this);
    FHitResult Over;
    const FVector Head = Center + Probe * (Radius * .5f) + FVector(0, 0, Half - 2.f);
    const bool bUnder = GetWorld()->LineTraceSingleByChannel(Over, Head, Head + FVector(0, 0, 28.f), ECC_Visibility, Query) && Over.ImpactNormal.Z < -.3f;
    for (const float Height : {24.f, 12.f, 0.f, -12.f})
    {
        FHitResult Hit;
        const FVector From = Center + FVector(0, 0, Height);
        if (!GetWorld()->SweepSingleByChannel(Hit, From, From + Probe * (Radius + WallReach + 2.f), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(4.f), Query)
            || Hit.bStartPenetrating || Hit.ImpactNormal.Z > .3f || Hit.ImpactNormal.Z < -.65f) continue;   // a face: upright, or an eave's cut end sloping under
        const FVector Normal = FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0).GetSafeNormal();
        if (Normal.IsNearlyZero() || FVector::DotProduct(Probe, -Normal) < .5f) continue;
        FVector Edge; bool bRoom = false;
        if (FindLedge(Normal, Hit.ImpactPoint, -15.f, bUnder ? 75.f : 45.f, Edge, bRoom) && Edge.Z - Center.Z <= (bUnder ? 64.f : 45.f) && HangFits(Normal, Edge))
        {
            if (bUnder) ++EaveGrabs;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_EDGE_GRAB under=%d height=%.0f edge_above=%.1f room=%d at=%s"), bUnder ? 1 : 0, Height, Edge.Z - Center.Z, bRoom ? 1 : 0, *Edge.ToString());
            EnterHang(Normal, Edge, bRoom);
            return true;
        }
    }
    return false;
}
FVector AChuckCharacter::SwingCentre(const FVector& Grip, float BodyDeg) const
{
    return SwingCentreFacing(Grip, BodyDeg, GetActorForwardVector());
}
FVector AChuckCharacter::SwingCentreFacing(const FVector& Grip, float BodyDeg, const FVector& Facing) const
{
    // Hands at the grip, the body pitched BodyDeg about it (positive: feet
    // forward); upright, the clip's grip is ahead of and above his centre.
    const FVector Forward = Facing.GetSafeNormal2D();
    const FVector Off = Forward * ChuckClipData::SwingGripX + FVector(0, 0, ChuckClipData::SwingGripZ - GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const FQuat R(FVector::CrossProduct(Forward, FVector::UpVector).GetSafeNormal(), FMath::DegreesToRadians(BodyDeg));
    return Grip - R.RotateVector(Off);
}
namespace
{
    // Upright, the clip's grip is ahead of his centre: this much body pitch puts
    // it straight above (the pendulum's rest). Swing length: grip to centre.
    float SwingRestTilt() { return FMath::RadiansToDegrees(FMath::Atan2(ChuckClipData::SwingGripX, ChuckClipData::SwingGripZ - 32.5f)); }
    float SwingLength() { return FMath::Sqrt(FMath::Square(ChuckClipData::SwingGripX) + FMath::Square(ChuckClipData::SwingGripZ - 32.5f)); }
    constexpr float SwingGravity = 980.f * .8f;   // his GravityScale
}
FVector AChuckCharacter::SwingHoldPoint(int32 Index, const FVector& Facing) const
{
    // A bar or ring: where it is. A board: its near edge going that way, paws
    // under it with the fingers over the edge (about 2.5 cm of it; the grip is
    // the board's mid-thickness, its underside 1.6 cm lower).
    const FChuckSwingGrip& G = GetChuckSwingGrips()[Index];
    if (G.Depth <= 0.f) return G.Grip;
    const FVector Along = G.Along.GetSafeNormal2D() * (FVector::DotProduct(Facing, G.Along) >= 0.f ? 1.f : -1.f);
    return G.Grip - Along * FMath::Max(0.f, G.Depth * .5f - 2.5f) - FVector(0, 0, 1.6f);
}
float AChuckCharacter::GetSwingAmplitude() const
{
    // The angle he'd swing up to on this energy (pendulum: cos A = cos a - rate^2 L / 2g).
    if (Gait != EGait::Swing) return 0.f;
    const float C = FMath::Cos(SwingAngle) - SwingRate * SwingRate * SwingLength() / (2.f * SwingGravity);
    return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(C, -1.f, 1.f)));
}
float AChuckCharacter::SwingReachNow(const FVector& Delta) const
{
    // His centre leaves on the swing's own velocity, L*rate along the arc
    // (forward and up when he lets go on the way up in front), the legs' whip
    // adding SwingReachK times it, plus a throw from the arms; flown to the
    // next grip's height under his gravity. Let go on the back stroke, the
    // swing takes from the throw.
    if (Gait != EGait::Swing) return 0.f;
    return SwingReachAt(Delta, SwingRate, SwingAngle);
}
float AChuckCharacter::SwingStrokeBest(const FVector& Delta) const
{
    // On this swing's energy, the stroke toward Delta released at its best
    // point (as high as the boards, or his arms, let it go): a press anywhere
    // on that stroke, or just after it tops out, lets go with this.
    if (Gait != EGait::Swing || !GetChuckSwingGrips().IsValidIndex(SwingGrip)) return 0.f;
    const float Sign = FVector::DotProduct(Delta.GetSafeNormal2D(), SwingDir) >= 0.f ? 1.f : -1.f;
    const float L = SwingLength();
    const float CosAmp = FMath::Cos(SwingAngle) - SwingRate * SwingRate * L / (2.f * SwingGravity);
    const float Amp = FMath::Acos(FMath::Clamp(CosAmp, -1.f, 1.f));
    const bool bDeck = GetChuckSwingGrips()[SwingGrip].Depth > 0.f;
    const float Top = FMath::Min(Amp, bDeck ? (Sign > 0.f ? SwingDeckLimit : SwingDeckLimitBack) : SwingAngleLimit);
    float Best = 0.f;
    for (float X = 0.f; X <= Top; X += FMath::DegreesToRadians(1.f))
    {
        const float Rate = FMath::Sqrt(FMath::Max(0.f, 2.f * SwingGravity / L * (FMath::Cos(X) - CosAmp)));
        Best = FMath::Max(Best, SwingReachAt(Delta, Rate * Sign, X * Sign));
    }
    return Best;
}
float AChuckCharacter::SwingReachAt(const FVector& Delta, float Rate, float Angle) const
{
    const FVector Dir = Delta.GetSafeNormal2D();
    const float Toward = static_cast<float>(FVector::DotProduct(Dir, SwingDir));
    const float Sign = Toward >= 0.f ? 1.f : -1.f, Along = FMath::Abs(Toward);
    const float V = SwingLength() * Rate * Sign * SwingReachK, A = Angle * Sign;
    const float Forward = SwingThrowAlong + V * FMath::Cos(A) * Along, Up = SwingThrowUp + V * FMath::Sin(A);
    if (Forward <= 0.f) return 0.f;
    const float Root = Up * Up - 2.f * SwingGravity * static_cast<float>(Delta.Z);
    if (Root < 0.f) return 0.f;
    return Forward * (Up + FMath::Sqrt(Root)) / SwingGravity;
}
FVector AChuckCharacter::SwingLeapAt(float T) const
{
    // The leap's centre at T: the swing's velocity blending into the launch
    // over SwingLeapRamp (the throw), gravity throughout.
    const float R = SwingLeapRamp;
    const FVector Gravity(0, 0, -.5f * SwingGravity * T * T);
    if (T < R) return SwingLeapC0 + SwingLeapVs * T + (SwingLeapV0 - SwingLeapVs) * (T * T / (2.f * R)) + Gravity;
    return SwingLeapC0 + (SwingLeapVs + SwingLeapV0) * (R * .5f) + SwingLeapV0 * (T - R) + Gravity;
}
bool AChuckCharacter::TrySwingCatch()
{
    // His paws, reaching up, find a ring near them: he takes it. Generous - a
    // wall jump that passes near one catches it without aiming at it exactly.
    if (Gait == EGait::Swing || Gait == EGait::SwingLeap || Gait == EGait::Hang || Gait == EGait::Climb || IsAstral()) return false;
    if (GetCharacterMovement()->Velocity.Z < -500.f) return false;
    const TArray<FChuckSwingGrip>& Grips = GetChuckSwingGrips();
    const FVector Center = GetActorLocation();
    const FVector Paws = Center + FVector(0, 0, ChuckClipData::SwingGripZ - GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const float Now = GetWorld()->GetTimeSeconds();
    int32 Best = -1; float BestScore = 1e9f;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckSwingCatch), false, this);
    for (int32 I = 0; I < Grips.Num(); ++I)
    {
        if (I == SwingLeft && Now < SwingRegrabAt) continue;
        if (I == SwingMissed && Now < SwingMissUntil) continue;   // the one he just fell short of
        const FVector Delta = Grips[I].Grip - Paws;
        const float Side = static_cast<float>(Delta.Size2D());
        if (Side > SwingCatchReach || Delta.Z > 30.f || Delta.Z < -45.f) continue;
        const float Score = Side + FMath::Abs(static_cast<float>(Delta.Z)) * .5f;
        FHitResult Block;
        if (Score < BestScore && !GetWorld()->LineTraceSingleByChannel(Block, Center, Grips[I].Grip, ECC_Visibility, Query)) { Best = I; BestScore = Score; }
    }
    if (Best < 0) return false;
    EnterSwing(Best, false);
    return true;
}
void AChuckCharacter::EnterSwing(int32 Index, bool bFromLeap)
{
    auto* Movement = GetCharacterMovement();
    const FChuckSwingGrip& Grip = GetChuckSwingGrips()[Index];
    const FVector Velocity = Movement->Velocity;
    // Swung along its line (the lanterns' alley), whichever way he was going or facing.
    // Caught crossing its line (a chimney's wall jump), the way the camera looks along it.
    FVector Heading = bFromLeap ? SwingLeapDir : (Velocity.SizeSquared2D() > 2500.f ? Velocity.GetSafeNormal2D() : GetActorForwardVector().GetSafeNormal2D());
    if (!bFromLeap && FMath::Abs(FVector::DotProduct(Heading, Grip.Along.GetSafeNormal2D())) < .35f) Heading = FRotator(0, ViewYaw, 0).Vector();
    SwingDir = Grip.Along.GetSafeNormal2D() * (FVector::DotProduct(Heading, Grip.Along) >= 0.f ? 1.f : -1.f);
    SwingHold = SwingHoldPoint(Index, SwingDir);
    SwingWaitSince = -1; bSwingWaitToward = false;
    SwingBackAmp = 0; SwingTurnedAt = -1; SwingTurnSign = 0;
    Movement->SetMovementMode(MOVE_Flying);
    Movement->StopMovementImmediately();
    const float L = SwingLength();
    if (bFromLeap)
    {
        // Caught with the body behind the ring, carrying on through: up to
        // SwingCatchCarry in front before it swings back. The arms take the
        // rest of the flight's speed; a leap's momentum alone never carries a
        // big gap, the next one needs its own swing back and forward. His
        // flight's velocity runs on briefly into the swing (SwingFromVel).
        SwingAngle = FMath::DegreesToRadians(SwingCatchDeg);
        SwingRate = FMath::Sqrt(FMath::Max(0.f, 2.f * SwingGravity / L * (FMath::Cos(SwingAngle) - FMath::Cos(FMath::DegreesToRadians(SwingCatchCarry)))));
        SwingBlendTime = .14f;
    }
    else
    {
        SwingFromVel = FVector::ZeroVector;
        // From wherever his centre is: the arc's angle from there, a little of
        // his momentum along it; drawn onto the arc over the catch.
        const FVector Rel = GetActorLocation() - SwingHold;
        SwingAngle = FMath::Clamp(FMath::Atan2(static_cast<float>(FVector::DotProduct(Rel, SwingDir)), FMath::Max(5.f, static_cast<float>(-Rel.Z))), -.7f, .7f);
        SwingRate = FMath::Clamp(static_cast<float>(FVector::DotProduct(Velocity, SwingDir)) / L * .5f, -2.5f, 2.5f);
        SwingBlendTime = .18f;
    }
    SwingFrom = GetActorLocation();
    SwingYawFrom = GetActorRotation().Yaw;
    SwingGrip = Index; SwingTarget = -1; SwingClock = 0;
    Gait = EGait::Swing;
    LastWallNormal = FVector::ZeroVector; bWallJumpFlight = bRunJump = bSprintLeap = bSprintLeapPending = false; WallCoyoteUntil = -1;
    if (!bFromLeap)
    {
        bSwingJumpQueued = GetWorld()->GetTimeSeconds() - AirJumpPressedAt < .25f;
        if (bSwingJumpQueued) AirJumpPressedAt = -1e3f;
    }
    ++SwingCatches;
    SetClip(EClip::Swing, (FMath::Clamp(FMath::RadiansToDegrees(SwingAngle) / ChuckClipData::SwingMaxAngle, -1.f, 1.f) + 1.f) * .5f * Clips[static_cast<int32>(EClip::Swing)]->GetPlayLength(), bFromLeap ? .22f : .12f);   // (after a leap: time for the trailing paw to join the lead one on the bar)
    if (!bFromLeap) PlaySfx(LandSounds, ESfx::Land, LandVolume * .45f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SWING_CATCH grip=%d leap=%d catches=%d angle=%.1f at=%s"), Index, bFromLeap ? 1 : 0, SwingCatches, FMath::RadiansToDegrees(SwingAngle), *GetActorLocation().ToString());
}
int32 AChuckCharacter::FindSwingTarget(const FVector& Want) const
{
    // The nearest ring the way he wants to go, in reach and in plain sight.
    const TArray<FChuckSwingGrip>& Grips = GetChuckSwingGrips();
    if (!Grips.IsValidIndex(SwingGrip)) return -1;
    const FVector From = Grips[SwingGrip].Grip;
    const FVector Dir = Want.GetSafeNormal2D();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckSwingTarget), false, this);
    int32 Best = -1; float BestScore = 1e9f;
    for (int32 I = 0; I < Grips.Num(); ++I)
    {
        if (I == SwingGrip) continue;
        const FVector Delta = Grips[I].Grip - From;
        const float Reach = static_cast<float>(Delta.Size2D());
        const float Range = FMath::Max(SwingLeapRange, FMath::Min(Grips[I].LeapRange, Grips[SwingGrip].LeapRange));
        if (Reach < 40.f || Reach > Range || Delta.Z > 70.f || Delta.Z < -130.f) continue;
        const float Along = static_cast<float>(FVector::DotProduct(Delta.GetSafeNormal2D(), Dir));
        if (Along < .55f) continue;
        const float Score = Reach * (1.6f - Along);
        if (Score >= BestScore) continue;
        FHitResult Block;
        const float Drop = ChuckClipData::SwingGripZ - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if (GetWorld()->LineTraceSingleByChannel(Block, From, Grips[I].Grip, ECC_Visibility, Query)
            || GetWorld()->SweepSingleByChannel(Block, From - FVector(0, 0, Drop), Grips[I].Grip - FVector(0, 0, Drop), FQuat::Identity, ECC_Pawn,
                FCollisionShape::MakeCapsule(GetCapsuleComponent()->GetScaledCapsuleRadius() - 1.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 1.f), Query)) continue;
        Best = I; BestScore = Score;
    }
    return Best;
}
void AChuckCharacter::SwingJump()
{
    // Toward the stick (straight on along the swing with it let go): the next
    // ring that way, flown to and caught for him; none, and he kicks off.
    const TArray<FChuckSwingGrip>& Grips = GetChuckSwingGrips();
    const FVector Stick = StickWorld();
    const bool bAimed = Stick.SizeSquared2D() > .12f;
    const FVector Want = bAimed ? Stick.GetSafeNormal2D() : SwingDir;
    int32 Target = FindSwingTarget(Want);
    // Waiting on the swing for a big leap: still that grip, whatever the
    // stick does meanwhile (pumping back would otherwise aim him back).
    if (SwingWaitSince >= 0 && Grips.IsValidIndex(SwingWaitTarget)) Target = SwingWaitTarget;
    if (Target < 0 && !bAimed && Grips.IsValidIndex(SwingGrip))
    {
        // The end of a line of grips over something to stand on (Chult: the
        // last branch grip above a tree's limb): a small hop down onto it.
        FHitResult Floor;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckSwingStepDown), false, this);
        const FVector Ahead = Grips[SwingGrip].Grip + SwingDir * 40.f;
        if (GetWorld()->LineTraceSingleByChannel(Floor, Ahead, Ahead - FVector(0, 0, 170.f), ECC_Visibility, Query) && Floor.ImpactNormal.Z > .7f)
        {
            UE_LOG(LogTemp, Display, TEXT("CHUCK_SWING_STEP_DOWN grip=%d drop=%.0f"), SwingGrip, Grips[SwingGrip].Grip.Z - Floor.ImpactPoint.Z);
            LeaveSwing(SwingDir * 90.f + FVector(0, 0, 140.f), false);
            return;
        }
    }
    // Let go of the stick at the end of a line of rings: back along it (only a
    // direction held toward no ring kicks him off).
    if (Target < 0 && !bAimed) Target = FindSwingTarget(-SwingDir);
    if (SwingWaitSince < 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_SWING_JUMP grip=%d aimed=%d want=%s target=%d"), SwingGrip, bAimed ? 1 : 0, *Want.ToCompactString(), Target);
    if (Target < 0 || !Grips.IsValidIndex(SwingGrip))
    {
        LeaveSwing(Want * WallJumpOut * .9f + FVector(0, 0, WallJumpUp), true);
        return;
    }
    // A big gap goes as far as his release carries him (SwingReachNow). The
    // jump waits for the swing toward it - pressed on the back stroke, until
    // it turns - and he lets go at the best point of that forward stroke, where
    // the reach stops growing. Short of the grip there, he falls short.
    const FVector Centres = Grips[Target].Grip - Grips[SwingGrip].Grip;
    const FVector To = SwingHoldPoint(Target, Centres.GetSafeNormal2D());
    const float Need = static_cast<float>(Centres.Size2D());
    const float Have = SwingReachNow(Centres);
    bool bShort = false;
    if (Centres.Size() > SwingEasyLeap)
    {
        const float Now = GetWorld()->GetTimeSeconds();
        const float Toward = static_cast<float>(FVector::DotProduct(Centres.GetSafeNormal2D(), SwingDir));
        const float Sign = Toward >= 0.f ? 1.f : -1.f;
        const bool bMovingToward = SwingRate * Sign > .05f, bInFront = SwingAngle * Sign > 0.f;
        const bool bPressedNow = SwingWaitSince < 0;
        if (bPressedNow)
        {
            SwingWaitSince = Now; bSwingWaitToward = false; SwingReachPrev = 0.f; SwingWaitTarget = Target;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_SWING_WAIT grip=%d target=%d need=%.1f have=%.1f amp=%.1f"), SwingGrip, Target, Need, Have, GetSwingAmplitude());
        }
        const float Wait = Now - SwingWaitSince;
        bool bGo;
        // (2026-11-02, "not as tricky of a sweet spot"): a press anywhere on the
        // stroke toward it, or just after it tops out, lets go with that
        // stroke's best (SwingStrokeBest); he still leaves at the swing's own
        // speed where he is. Pressed later on the way back, the jump waits for
        // the next stroke toward it.
        const bool bJustTopped = !bMovingToward && bInFront && SwingAngle * Sign > FMath::DegreesToRadians(12.f)
            && SwingTurnSign == Sign && Now - SwingTurnedAt < SwingTopGrace;
        if (bJustTopped && bPressedNow) bGo = true;
        else if (!bMovingToward) bGo = bSwingWaitToward || (!bTestSwingPump && ((Wait > .45f && GetSwingAmplitude() < 4.f) || Wait > 1.f));
        else
        {
            // In front of the grip and up toward the top of the stroke: its rate fallen well off its peak, or high.
            if (!bSwingWaitToward) SwingStrokePeak = 0.f;
            SwingStrokePeak = FMath::Max(SwingStrokePeak, FMath::Abs(SwingRate));
            // (Under boards - the bridge - no higher than SwingReleaseDegDeck: pitched further, his head would rise through them in the leap.)
            const bool bUnderDeck = Grips[SwingGrip].Depth > 0.f || Grips[Target].Depth > 0.f;
            bGo = bSwingWaitToward && bInFront && (bUnderDeck ? SwingAngle * Sign > FMath::DegreesToRadians(SwingReleaseDegDeck) || FMath::Abs(SwingRate) < SwingReleaseRate * SwingStrokePeak
                                                              : FMath::Abs(SwingRate) < SwingReleaseRate * SwingStrokePeak || SwingAngle * Sign > FMath::DegreesToRadians(SwingReleaseDeg));
            bSwingWaitToward = true;
        }
        // (Released near the stroke's top since 2026-11-12: the reach this stroke has already shown counts, so a swing that
        // could make it does.)
        const float Best = FMath::Max(bMovingToward || bJustTopped ? FMath::Max(Have, SwingStrokeBest(Centres)) : Have, bSwingWaitToward ? SwingReachPrev : 0.f);
        if (bGo && Best < Need && bTestSwingPump && Wait < 6.f) { bGo = false; bSwingWaitToward = false; SwingReachPrev = 0.f; }   // (route tests: the next stroke)
        SwingReachPrev = bMovingToward ? FMath::Max(SwingReachPrev, Have) : 0.f;   // (this stroke's best)
        if (!bGo) { bSwingJumpQueued = true; return; }
        if (bGo && Best > Have) UE_LOG(LogTemp, Display, TEXT("CHUCK_SWING_STROKE_BEST have=%.1f best=%.1f need=%.1f topped=%d"), Have, Best, Need, bJustTopped ? 1 : 0);
        bShort = Best < Need;
    }
    if (SwingWaitSince >= 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_SWING_WAITED seconds=%.2f need=%.1f have=%.1f amp=%.1f angle=%.1f short=%d"), GetWorld()->GetTimeSeconds() - SwingWaitSince, Need, Have, GetSwingAmplitude(), FMath::RadiansToDegrees(SwingAngle), bShort ? 1 : 0);
    SwingWaitSince = -1; bSwingWaitToward = false;
    const bool bDeck = Grips[SwingGrip].Depth > 0.f || Grips[Target].Depth > 0.f;
    SwingLeapFrom = SwingHold;
    SwingTarget = Target;
    SwingLeapDir = (To - SwingLeapFrom).GetSafeNormal2D();
    bSwingLeapShort = bShort;
    SwingLeapTo = To;
    SwingYawFrom = GetActorRotation().Yaw;
    const FVector Along = Grips[Target].Along.GetSafeNormal2D();
    SwingLeapYaw = (Along * (FVector::DotProduct(SwingLeapDir, Along) >= 0.f ? 1.f : -1.f)).Rotation().Yaw;
    // The flight (2026-11-01 later, "really feel the momentum"): his centre
    // leaves where the swing has it, at the swing's own velocity; the arms'
    // throw builds on that over SwingLeapRamp; then only his gravity acts, to
    // hanging behind the next grip. The launch leaves at the angle the swing
    // and throw give (low under a deck, his head kept under the boards), and
    // its speed is what that angle needs to reach the grip.
    const float L = SwingLength();
    const float BodyNow = SwingRestTilt() + FMath::RadiansToDegrees(SwingAngle);
    SwingLeapC0 = GetActorLocation();
    SwingLeapVs = (SwingCentre(SwingHold, BodyNow + 1.f) - SwingCentre(SwingHold, BodyNow - 1.f)) / (2.f * FMath::DegreesToRadians(1.f)) * SwingRate;
    const float CatchDeg = SwingCatchDeg;
    // (Under the boards he comes in a little low, arms reaching, and is
    // taken up onto the swing as they close: his arc can't rise far.)
    const FVector Catch = SwingCentreFacing(To, SwingRestTilt() + CatchDeg, FRotator(0, SwingLeapYaw, 0).Vector()) - FVector(0, 0, bDeck ? 6.f : 0.f);
    const float Toward = static_cast<float>(FVector::DotProduct(Centres.GetSafeNormal2D(), SwingDir));
    const float Sign = Toward >= 0.f ? 1.f : -1.f;
    const float Whip = L * SwingRate * Sign * SwingReachK, Ang = SwingAngle * Sign;
    const float Theta = FMath::Clamp(FMath::Atan2(SwingThrowUp + Whip * FMath::Sin(Ang), FMath::Max(1.f, SwingThrowAlong + Whip * FMath::Cos(Ang) * FMath::Abs(Toward))),
        FMath::DegreesToRadians(bDeck ? 14.f : 20.f), FMath::DegreesToRadians(bDeck ? 27.f : 48.f));
    const FVector Flight = Catch - SwingLeapC0;
    const float Rise = FMath::Max(8.f, static_cast<float>(Flight.Size2D()) * FMath::Tan(Theta) - static_cast<float>(Flight.Z));
    SwingLeapTime = FMath::Clamp(FMath::Sqrt(2.f * Rise / SwingGravity), .28f, .75f);
    if (bDeck)
    {
        // Under the boards his centre can rise only about 15 cm before his head
        // meets them: no longer a flight than that arc allows.
        constexpr float DeckApex = 12.f;
        const float Vz = FMath::Sqrt(2.f * SwingGravity * DeckApex), Dz = static_cast<float>(Flight.Z);
        if (Vz * Vz > 2.f * SwingGravity * Dz) SwingLeapTime = FMath::Clamp(FMath::Min(SwingLeapTime, (Vz + FMath::Sqrt(Vz * Vz - 2.f * SwingGravity * Dz)) / SwingGravity), .28f, .75f);
    }
    SwingLeapV0 = (Flight + FVector(0, 0, .5f * SwingGravity * SwingLeapTime * SwingLeapTime) - SwingLeapVs * (SwingLeapRamp * .5f)) / (SwingLeapTime - SwingLeapRamp * .5f);
    if (bShort)
    {
        // Not enough swing: the launch he has carries him short and low of it.
        const float Part = FMath::Clamp(Have / FMath::Max(Need, 1.f), .5f, .92f);
        SwingLeapV0 = FVector(SwingLeapV0.X * Part, SwingLeapV0.Y * Part, SwingLeapV0.Z * Part);
        SwingMissed = Target; SwingMissUntil = GetWorld()->GetTimeSeconds() + 1.5f;
        ++SwingShorts;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_SWING_SHORT grip=%d target=%d need=%.1f have=%.1f dist=%.1f shorts=%d"), SwingGrip, Target, Need, Have, Centres.Size(), SwingShorts);
    }
    SwingLeapFromAngle = SwingAngle;
    SwingLeapSpin = FMath::RadiansToDegrees(SwingRate);
    SwingLeapClock = 0;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SWING_FLIGHT swing_speed=%.0f launch_speed=%.0f launch_deg=%.1f time=%.2f apex=%.1f deck=%d"),
        SwingLeapVs.Size(), SwingLeapV0.Size(), FMath::RadiansToDegrees(FMath::Atan2(SwingLeapV0.Z, SwingLeapV0.Size2D())), SwingLeapTime,
        FMath::Max(0.f, static_cast<float>(SwingLeapV0.Z)) * FMath::Max(0.f, static_cast<float>(SwingLeapV0.Z)) / (2.f * SwingGravity), bDeck ? 1 : 0);
    SwingLeft = SwingGrip; SwingGrip = -1;
    SwingRegrabAt = GetWorld()->GetTimeSeconds() + .4f;
    bSwingJumpQueued = false;
    Gait = EGait::SwingLeap;
    ++SwingLeapCount;
    SpendStamina(SwingLeapStaminaCost);
    // Reaching for it with the paw on its side (the rings alternate walls).
    const FVector Right = FRotationMatrix(FRotator(0, SwingLeapYaw, 0)).GetUnitAxis(EAxis::Y);
    SetClip(FVector::DotProduct(SwingLeapDir, Right) > 0.f ? EClip::SwingLeapRight : EClip::SwingLeapLeft, 0, .1f);
    PlaySfx(JumpSounds, ESfx::Jump, JumpVolume * .8f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SWING_LEAP from=%d to=%d leaps=%d dist=%.1f time=%.2f reach_need=%.1f reach=%.1f"), SwingLeft, Target, SwingLeapCount, Centres.Size(), SwingLeapTime, Need, Have);
}
void AChuckCharacter::LeaveSwing(const FVector& Velocity, bool bKick)
{
    // Let go (dodge) or kicked off with nowhere to swing to: in the air, the
    // ring out of reach for a moment; a kick runs a wall he reaches like a wall jump.
    auto* Movement = GetCharacterMovement();
    Movement->SetMovementMode(MOVE_Falling);
    Movement->Velocity = Velocity;
    SwingLeft = SwingGrip; SwingGrip = -1;
    SwingRegrabAt = GetWorld()->GetTimeSeconds() + (bKick ? .5f : .7f);
    bSwingJumpQueued = false; SwingWaitSince = -1; bSwingWaitToward = false;
    LastWallNormal = FVector::ZeroVector; WallCoyoteUntil = -1;
    bWallJumpFlight = bKick;
    Gait = EGait::Air;
    if (bKick)
    {
        SetActorRotation(Velocity.GetSafeNormal2D().Rotation());
        ++SwingDismounts;
        PlaySfx(JumpSounds, ESfx::Jump, JumpVolume);
        SetClip(EClip::JumpLoop, 0, .12f);
    }
    else SetClip(EClip::JumpLoop, 0, .15f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SWING_LEAVE grip=%d kick=%d at=%s"), SwingLeft, bKick ? 1 : 0, *GetActorLocation().ToString());
}
bool AChuckCharacter::ProbeSideWall(const FVector& From, const FVector& Side, float Reach, FVector& OutNormal, FVector& OutPoint) const
{
    // A wall out to Side: upright, or leaning over him (a tunnel's arch), or
    // sloping back a little; its horizontal normal faces him.
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckSideWall), false, this);
    if (!GetWorld()->SweepSingleByChannel(Hit, From, From + Side * Reach, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(4.f), Query)
        || Hit.bStartPenetrating || Hit.ImpactNormal.Z > .45f || Hit.ImpactNormal.Z < -.75f) return false;
    OutNormal = FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0).GetSafeNormal();
    OutPoint = Hit.ImpactPoint;
    return FVector::DotProduct(OutNormal, -Side) > .7f;
}
bool AChuckCharacter::TryWallSideRun(bool bInAir)
{
    // Running with a wall beside him, or angled onto one by up to
    // WallSideAngle, that carries on ahead. Steeper than that (or a wall
    // squarely in front) is still the head-on climb.
    const FVector Location = GetActorLocation();
    const FVector Ahead = GetVelocity().GetSafeNormal2D();
    if (Ahead.IsNearlyZero() || GetVelocity().Size2D() < ChuckClipData::WalkSpeed * 1.5f) return false;
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    const float MaxInto = FMath::Sin(FMath::DegreesToRadians(WallSideAngle));
    const FVector Chest = Location + FVector(0, 0, 5);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckSideAhead), false, this);
    FHitResult Front;
    if (GetWorld()->SweepSingleByChannel(Front, Chest, Chest + Ahead * (Radius + 60.f), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(6.f), Query)
        && FVector::DotProduct(FVector(Front.ImpactNormal.X, Front.ImpactNormal.Y, 0).GetSafeNormal(), -Ahead) > MaxInto) return false;
    const FVector Right = FVector::CrossProduct(FVector::UpVector, Ahead);
    float Best = 1e6f; FVector Normal, Point;
    for (const float S : { 1.f, -1.f })
        for (const float Lead : { 0.f, .6f, 1.2f })   // straight out, then angled forward (a wall he is running onto)
        {
            const FVector Dir = (Right * S + Ahead * Lead).GetSafeNormal2D();
            FVector N, P, NAhead, PAhead;
            // (2026-12-05, the user: the back-and-forth logs, "i always fall when jumping to the other log") Found at his chest or
            // lower, as the run itself follows a wall (the WallSide tick): kicked across, his chest rose past a round log's
            // widest, where its side faces up too much to count, and only a late catch on the way down took it. (The lowest,
            // near his feet, only in the air: on the ground a kerb beside him is no wall.)
            float Hz = 0.f; bool bFound = false;
            for (const float Try : { 0.f, -20.f, -35.f })
                if ((Try > -30.f || bInAir) && ProbeSideWall(Chest + FVector(0, 0, Try), Dir, (Radius + WallSideReach) * FMath::Sqrt(1.f + Lead * Lead), N, P)) { Hz = Try; bFound = true; break; }
            if (!bFound) continue;
            if (FVector::DotProduct(N, Right * S) > -.3f) continue;               // on that side, facing him
            const float Into = static_cast<float>(-FVector::DotProduct(N, Ahead));
            if (Into > MaxInto || Into < -.35f) continue;                           // along or onto it, not at it, not away from it
            const float D = static_cast<float>(FVector::DotProduct(Location - P, N));
            if (D > Radius + WallSideReach) continue;                               // close enough, measured straight out from it
            const FVector Along = (Ahead - N * FVector::DotProduct(Ahead, N)).GetSafeNormal2D();
            if (!ProbeSideWall(Chest + FVector(0, 0, Hz) + Along * 120.f, -N, D + 40.f, NAhead, PAhead)) continue;   // and it carries on
            if (D < Best) { Best = D; Normal = N; Point = P; }
        }
    if (Best > 1e5f) return false;
    if (bInAir && !LastWallNormal.IsZero() && FVector::DotProduct(Normal, LastWallNormal) > .7f) return false;   // not the wall just left
    auto* Movement = GetCharacterMovement();
    WallNormal = Normal;
    WallSideAlong = (Ahead - Normal * FVector::DotProduct(Ahead, Normal)).GetSafeNormal2D();
    WallSideSpeed = FMath::Max(static_cast<float>(GetVelocity().Size2D()), ChuckClipData::RunSpeed) * 1.05f;
    WallSideClock = 0; WallSideTravel = 0; WallSideRise = 0;
    WallSideStartZ = static_cast<float>(Location.Z);
    // Close the remaining gap over the first frames (see the WallSide tick) rather than snapping in.
    WallSideGap = FMath::Max(0.f, Best - Radius - 1.f);
    Movement->SetMovementMode(MOVE_Flying);
    Movement->BrakingDecelerationFlying = 0;
    Movement->Velocity = WallSideAlong * WallSideSpeed + FVector(0, 0, WallSideUp) - WallNormal * (40.f + FMath::Min(WallSideGap * 12.f, 500.f));
    Gait = EGait::WallSide; bRunJump = bSprintLeap = false; bWallJumpFlight = false;
    LastWallNormal = FVector::ZeroVector;
    if (Base != EClip::WalkLoop) SetClip(EClip::WalkLoop, WalkPhase * Period(EClip::WalkLoop), .08f);
    RunWeight = 1.f;
    ++WallSideRuns;
    SpendStamina(WallSideStaminaCost);
    if (bInAir) ++WallSideAirCatches;
    else PlaySfx(JumpSounds, ESfx::Jump, JumpVolume);
    return true;
}
bool AChuckCharacter::TryMountLadder()
{
    // Taking hold needs no jump (user 2026-10-03): walk into a ladder's foot,
    // or, on the floor above, walk toward the drop at its top and he turns and
    // lowers himself onto it (the pull-up, backward).
    const FVector Stick = StickWorld();
    if (Stick.SizeSquared() < .16f || GetWorld()->GetTimeSeconds() < LadderCooldownUntil) return false;
    const FVector Location = GetActorLocation();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const float Feet = static_cast<float>(Location.Z) - Half;
    const TArray<FChuckClimbable>& All = GetChuckClimbables();
    for (int32 I = 0; I < All.Num(); ++I)
    {
        const FChuckClimbable& C = All[I];
        if (C.bBlocked) continue;
        // Just stepped off its foot with the stick still held the way that took him down: not straight back on.
        if (I == LadderNoRemount)
        {
            if (FVector::DotProduct(Stick.GetSafeNormal2D(), LadderNoRemountDir) > .7f) continue;
            LadderNoRemount = -1;
        }
        const FVector Side = FVector::CrossProduct(FVector::UpVector, C.Out);
        const FVector Rel = Location - C.Foot;
        // Taken hold of walking toward it (a ladder: -Out; the shrouds: out over the rail).
        const FVector Toward = C.Approach.IsNearlyZero() ? -C.Out : C.Approach;
        const float Front = static_cast<float>(FVector::DotProduct(Rel, -Toward));
        if (FMath::Abs(Feet - static_cast<float>(C.Foot.Z)) < 25.f && FMath::Abs(FVector::DotProduct(Rel, Side)) < FMath::Max(C.HalfWidth, C.SideTravel) + 10.f
            && Front > -10.f && Front < 45.f && FVector::DotProduct(Stick, Toward) > .6f)
        {
            EnterLadder(I); ++LadderMounts;
            return true;
        }
        const FVector Top = Location - C.Lip;
        const float Onto = static_cast<float>(FVector::DotProduct(Top, -C.Out));   // how far onto the floor above
        if (C.bTopOut && FMath::Abs(Feet - C.TopZ) < 20.f && FMath::Abs(FVector::DotProduct(Top, Side)) < FMath::Max(C.HalfWidth, C.TopSideTravel) + 10.f
            && Onto > 0.f && Onto < 55.f && FVector::DotProduct(Stick, C.Out) > .6f)
        {
            auto* Movement = GetCharacterMovement();
            Movement->SetMovementMode(MOVE_Flying);
            Movement->StopMovementImmediately();
            const float TopAt = LadderTopOf(C);
            const float Across = FMath::Clamp(static_cast<float>(FVector::DotProduct(Top, Side)), -C.TopSideTravel, C.TopSideTravel);
            ClimbStart = ChuckClimbPoint(C, TopAt) + Side * Across;
            ClimbDir = -C.Out;
            ClimbRise = static_cast<float>(C.Lip.Z - ClimbStart.Z) + Half + 1.f;
            ClimbAdvance = static_cast<float>(FVector::DotProduct(ClimbStart - C.Lip, C.Out)) + 18.5f;
            bClimbMantle = false; bClimbReverse = true; LadderIndex = I; ClimbFrom = Location;
            SetActorRotation((-C.Out).Rotation());
            Gait = EGait::Climb;
            const float Length = Clips[static_cast<int32>(EClip::PullUp)]->GetPlayLength();
            SetClip(EClip::PullUp, Length, .1f);
            BaseTime = Length;
            ++LadderMounts;
            return true;
        }
    }
    return false;
}
bool AChuckCharacter::TryVault()
{
    // Low enough to go over, thin enough to land beyond, floor on the far side
    // within reach and room to land and run on. Anything that carries on up
    // (a step onto a higher crate) or straight into something else is left to
    // the ordinary jump and its climbs.
    const FVector Location = GetActorLocation();
    const FVector Ahead = GetVelocity().GetSafeNormal2D();
    if (Ahead.IsNearlyZero() || GetVelocity().Size2D() < ChuckClipData::WalkSpeed * 1.6f) { VaultRefusal = 1; return false; }
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const float Feet = static_cast<float>(Location.Z) - Half;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckVault), false, this);
    UWorld* World = GetWorld();
    FHitResult Face;
    const FVector Shin(Location.X, Location.Y, Feet + 12.f);
    if (!World->SweepSingleByChannel(Face, Shin, Shin + Ahead * (Radius + VaultReach), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(5.f), Query)
        || Face.bStartPenetrating || FMath::Abs(Face.ImpactNormal.Z) > .3f) { VaultRefusal = 2; return false; }
    const FVector Normal = FVector(Face.ImpactNormal.X, Face.ImpactNormal.Y, 0).GetSafeNormal();
    if (FVector::DotProduct(Normal, -Ahead) < .6f) { VaultRefusal = 3; return false; }   // at it, not glancing along it
    const float FaceDist = static_cast<float>(FVector::DotProduct(Face.ImpactPoint - Location, Ahead));
    if (FaceDist < Radius + 8.f) { VaultRefusal = 4; return false; }   // already on top of it
    const auto Ground = [&](float Along, float From, float To, float& Z) -> bool
    {
        FHitResult Hit;
        const FVector P = Location + Ahead * Along;
        if (!World->LineTraceSingleByChannel(Hit, FVector(P.X, P.Y, Feet + From), FVector(P.X, P.Y, Feet + To), ECC_Visibility, Query)) return false;
        Z = static_cast<float>(Hit.ImpactPoint.Z) - Feet;
        return Hit.ImpactNormal.Z > .7f;
    };
    float Top = 0.f;
    if (!Ground(FaceDist + 6.f, VaultMaxHeight + 25.f, 2.f, Top) || Top < VaultMinHeight || Top > VaultMaxHeight) { VaultRefusal = 5; return false; }
    // Front to back: the top must end (the floor drops away again) within VaultMaxDepth.
    float Depth = -1.f;
    for (float D = 10.f; D <= VaultMaxDepth + 10.f; D += 8.f)
    {
        float Z = -1e4f;
        const bool bHit = Ground(FaceDist + D, Top + 30.f, -250.f, Z);
        if (!bHit || Z < Top - 12.f) { Depth = D - 4.f; break; }
        if (Z > Top + 10.f) { VaultRefusal = 6; return false; }   // it carries on up: a step, not a vault
    }
    if (Depth < 0.f) { VaultRefusal = 7; return false; }
    // Landing: floor beyond, not higher than a small step and no drop he'd vault off blind.
    const float Land = FaceDist + Depth + Radius + 25.f;
    float LandZ = 0.f;
    if (!Ground(Land, Top + 30.f, -150.f, LandZ) || LandZ > 15.f) { VaultRefusal = 8; return false; }
    // Room to come down and run on, and nothing to hit going over.
    FHitResult Block;
    const FVector LandAt = Location + Ahead * Land + FVector(0, 0, LandZ + 2.f);
    if (World->SweepSingleByChannel(Block, LandAt - Ahead * 18.f, LandAt + Ahead * 30.f, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeCapsule(Radius, Half - 2.f), Query)) { VaultRefusal = 9; return false; }
    const FVector Over = FVector(0, 0, Top + 8.f);
    if (World->SweepSingleByChannel(Block, Location + Over, Location + Ahead * Land + Over, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeCapsule(Radius - 2.f, Half - 2.f), Query)) { VaultRefusal = 10; return false; }
    VaultRefusal = 0;
    auto* Movement = GetCharacterMovement();
    VaultStart = Location; VaultDir = Ahead; VaultTotal = Land;
    VaultRise = Top + ChuckClipData::VaultClear;
    VaultLift = FMath::Max(0.f, LandZ);   // a little higher beyond: end on it; lower: drop off at the end
    VaultIn = FMath::Clamp((FaceDist - Radius) / Land, .1f, .45f);
    VaultOut = FMath::Clamp((FaceDist + Depth + Radius) / Land, VaultIn + .1f, .9f);
    VaultSpeed = FMath::Max(static_cast<float>(GetVelocity().Size2D()), ChuckClipData::RunSpeed);
    VaultTime = FMath::Clamp(Land / VaultSpeed, .32f, .6f);
    VaultClock = 0;
    Movement->SetMovementMode(MOVE_Flying);
    Movement->StopMovementImmediately();
    SetActorRotation(Ahead.Rotation());
    Gait = EGait::Vault; bRunJump = bSprintLeap = false;
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = false;
    SetClip(EClip::SpeedVault, 0, .06f);
    ++Vaults;
    PlaySfx(JumpSounds, ESfx::Jump, JumpVolume);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_VAULT top_cm=%.0f depth_cm=%.0f face_cm=%.0f land_cm=%.0f land_z=%.0f time=%.2f"), Top, Depth, FaceDist, Land, LandZ, VaultTime);
    return true;
}
void AChuckCharacter::EnterLadder(int32 Index)
{
    auto* Movement = GetCharacterMovement();
    Movement->SetMovementMode(MOVE_Flying);
    Movement->StopMovementImmediately();
    LadderIndex = Index; LadderClock = 0; LadderFrom = GetActorLocation();
    Gait = EGait::Ladder;
    const FChuckClimbable& C = GetChuckClimbables()[Index];
    // Across a net he keeps to where he took hold (within its reach there).
    const float Z = FMath::Clamp(static_cast<float>(LadderFrom.Z), LadderBottomOf(C), LadderTopOf(C));
    const float Reach = ChuckClimbSideTravel(C, Z, LadderBottomOf(C), LadderTopOf(C));
    LadderSide = FMath::Clamp(static_cast<float>(FVector::DotProduct(LadderFrom - ChuckClimbPoint(C, Z), FVector::CrossProduct(FVector::UpVector, C.Out))), -Reach, Reach);
    LadderNoRemount = -1;
    // The way he got on holds while the stick stays held (TickLadder): pushed on toward it, up; walked off a top or an
    // edge onto it, away from it, down.
    {
        const FVector Stick = StickWorld();
        const float Toward = static_cast<float>(FVector::DotProduct(Stick, ChuckClimbFacing(C, Z)));
        LadderLatchSign = 0;
        if (Stick.Size2D() >= .3f && FMath::Abs(Toward) > .3f)
        {
            LadderLatchDir = Stick.GetSafeNormal2D();
            LadderLatchSign = FMath::Sign(Toward);
        }
    }
    SetActorRotation(ChuckClimbFacing(C, Z).Rotation());
    SetClip(EClip::WallRun, FMath::Frac(LadderPhase) * Period(EClip::WallRun), .12f);
    LastWallNormal = FVector::ZeroVector; bWallJumpFlight = false; bRunJump = bSprintLeap = false; RunWeight = 0;
}
float AChuckCharacter::LadderBottomOf(const FChuckClimbable& C) const
{
    return C.Line.Num() >= 2 ? static_cast<float>(C.Line[0].Z) : static_cast<float>(C.Foot.Z) + GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 1.f;
}
float AChuckCharacter::LadderTopOf(const FChuckClimbable& C) const
{
    return C.Line.Num() >= 2 ? static_cast<float>(C.Line.Last().Z) : C.TopZ - ChuckClipData::HangDrop;
}
void AChuckCharacter::FallToDeath()
{
    // Off the edge of the world (user 2026-10-03): an Astral death like any
    // other, only there's nothing to see where he fell, so it goes dark at
    // once; then he's summoned back at this area's start.
    if (IsAstral()) return;
    auto* Movement = GetCharacterMovement();
    bPendingVanish = false;
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = bSlashHeld = false; RunWeight = 0;
    RestoreSlideCamera(); LadderIndex = -1; bClimbReverse = false; GorgeFallClock = -1.f; bBodyQuatLive = bLegHeld = bMouthHeld = false;
    Gait = EGait::Astral; AstralPhase = EAstral::Vanishing; AstralClock = .8f; bAstralFaded = true;
    SetAstralHidden(true);
    CameraFade(0.f, 1.f, .35f);
    ++FallDeaths;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FALL_DEATH at=%s return=%s"), *GetActorLocation().ToString(), *GetAreaStartLocation().ToString());
}
void AChuckCharacter::LeaveWallSide()
{
    // Off the end of the arc: carry on falling the way he was going, a touch out from the wall.
    auto* Movement = GetCharacterMovement();
    const FVector V = Movement->Velocity;
    Movement->SetMovementMode(MOVE_Falling);
    Movement->Velocity = FVector(V.X, V.Y, FMath::Min(static_cast<float>(V.Z), 0.f)) * FVector(.92f, .92f, 1.f) + WallNormal * 50.f;
    LastWallNormal = WallNormal;
    WallCoyoteUntil = GetWorld()->GetTimeSeconds() + WallCoyote;
    SideLeftAt = GetWorld()->GetTimeSeconds();
    Gait = EGait::Air; bRunJump = bSprintLeap = false;
    SetClip(EClip::JumpLoop, 0, .15f);
}
void AChuckCharacter::LeaveWall()
{
    // Peel off: drift out from the wall and fall; a jump still kicks off it for a moment.
    auto* Movement = GetCharacterMovement();
    Movement->SetMovementMode(MOVE_Falling);
    Movement->Velocity = WallNormal * 40.f;
    LastWallNormal = WallNormal;
    WallCoyoteUntil = GetWorld()->GetTimeSeconds() + WallCoyote;
    Gait = EGait::Air;
    SetClip(EClip::JumpLoop, 0, .15f);
}
void AChuckCharacter::WallJump()
{
    // Kick away from the wall; the stick along the wall angles it. He turns to
    // face where he's going, so the next wall is in front of him.
    auto* Movement = GetCharacterMovement();
    const float Now = GetWorld()->GetTimeSeconds();
    // Off a side wall run (or just after its end): the chained run's kick keeps
    // his speed along the wall, so an opposite wall is met at a glancing angle
    // and run along rather than climbed.
    const bool bFromSide = Gait == EGait::WallSide || (Gait == EGait::Air && Now < WallCoyoteUntil && Now - SideLeftAt < WallCoyote + .02f);
    const FVector Stick = StickWorld();
    const FVector Along = Stick - WallNormal * FVector::DotProduct(Stick, WallNormal);
    const FVector Direction = (WallNormal + Along * .6f).GetSafeNormal2D();
    Movement->SetMovementMode(MOVE_Falling);
    if (bFromSide)
    {
        const FVector Run = WallSideAlong.GetSafeNormal2D() * FMath::Max(WallSideSpeed, static_cast<float>(ChuckClipData::RunSpeed));
        Movement->Velocity = Run + WallNormal * WallChainOut + FVector(0, 0, WallChainUp);
        SetActorRotation(Movement->Velocity.GetSafeNormal2D().Rotation());
    }
    else
    {
        Movement->Velocity = Direction * WallJumpOut + FVector(0, 0, WallJumpUp);
        SetActorRotation(Direction.Rotation());
    }
    bWallChainFlight = bFromSide; WallChainAt = Now;
    LastWallNormal = WallNormal;
    WallCoyoteUntil = -1;
    bWallJumpFlight = true; bRunJump = bSprintLeap = false;
    Gait = EGait::Air;
    ++WallJumps;
    SpendStamina(WallJumpStaminaCost);
    SetClip(EClip::WallKick, 0, .05f);
    PlaySfx(JumpSounds, ESfx::Jump, JumpVolume);
}
AChuckCharacter::EClip AChuckCharacter::PickPaw(bool bFirst, EClip Previous)
{
    // User 2026-09-28: random paw order, steady timing. Capped at two of one
    // paw in a row so a streak never reads as a stuck arm.
    ++SlashStrikes;
    PlaySfx(SlashSounds, ESfx::Slash, SlashVolume);
    SlashHitAt = GetWorld()->GetTimeSeconds() + SlashStrike;   // what it reaches breaks on the cut
    const bool bPreviousRight = Previous == EClip::SlashRight || Previous == EClip::SlashLowRight;
    bool bRight;
    if (bFirst) { SamePawRun = 0; bRight = SlashRandom.FRand() < .5f; }
    else
    {
        const bool bSame = SamePawRun == 0 && SlashRandom.FRand() < .5f;
        SamePawRun = bSame ? 1 : 0;
        bRight = bSame ? bPreviousRight : !bPreviousRight;
    }
    // Low targets (grass, jars, small rats) get the low rake: same paw, same beat.
    if (LowTargetInReach()) return bRight ? EClip::SlashLowRight : EClip::SlashLowLeft;
    return bRight ? EClip::SlashRight : EClip::SlashLeft;
}
void AChuckCharacter::SlashReleased()
{
    bSlashHeld = false;
    if (SkateMount.IsValid()) SkateMount->Grab(false);
}
void AChuckCharacter::Slash()
{
    if (Gait == EGait::Skate) { if (SkateMount.IsValid()) SkateMount->Grab(true); return; }   // (a hand to its edge, in the air)
    if (IsRiding() || Gait == EGait::Vortex) return;
    if (IsHelpless()) { ++BlockedInputs; return; }
    auto* Movement = GetCharacterMovement();
    bSlashHeld = true;
    const bool bStandingSlash = Gait == EGait::Slash;
    const bool bLayered = LayerTime >= 0;
    if (bStandingSlash || bLayered)
    {
        // Buffer the next paw; it chains once this strike has gone through.
        if ((bStandingSlash ? BaseTime : LayerTime) > .05f) bSlashQueued = true;
        return;
    }
    if (IsDodging() || IsAstral() || IsTalking() || Gait == EGait::Hang || Gait == EGait::Climb || Gait == EGait::WallRun || Gait == EGait::Ladder || Gait == EGait::Vault || Gait == EGait::Crawl) return;
    const EClip Clip = PickPaw(true, EClip::SlashRight);
    bSlashQueued = false;
    if (Gait == EGait::Turn) Movement->SetMovementMode(MOVE_Walking);
    const bool bStanding = !Movement->IsFalling() && GetVelocity().Size2D() < 20.f
        && (Gait == EGait::Idle || Gait == EGait::Stop || Gait == EGait::Land || Gait == EGait::Turn || Gait == EGait::Start);
    if (bStanding)
    {
        // A stepping slash: the capsule follows the clip's 10 cm step-in.
        Movement->StopMovementImmediately();
        Gait = EGait::Slash;
        SetClip(Clip, 0, .06f);
        SlashDone = 0;
    }
    else
    {
        LayerClip = Clip;
        LayerTime = 0;
    }
}
void AChuckCharacter::SlashHit()
{
    // Everything breakable within reach in front (or right against him),
    // from the ground to his chest: grass, and later jars and low enemies.
    // The swing sweeps across his body away from the striking paw.
    const FVector Location = GetActorLocation();
    const float Feet = static_cast<float>(Location.Z) - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Ahead = GetActorForwardVector().GetSafeNormal2D();
    const FVector Right = FVector::CrossProduct(FVector::UpVector, Ahead);
    const bool bRightPaw = FCString::Strstr(GetSlashName(), TEXT("Right")) != nullptr;
    const FVector Swing = (Right * (bRightPaw ? -1.f : 1.f) + Ahead * .6f).GetSafeNormal();
    for (const TWeakObjectPtr<AChuckBreakable>& Entry : AChuckBreakable::All())
    {
        AChuckBreakable* Target = Entry.Get();
        if (!Target || Target->IsBroken()) continue;
        const FVector To = Target->GetActorLocation() - Location;
        const float Reach = static_cast<float>(To.Size2D()) - Target->GetHitRadius();
        const float TargetZ = static_cast<float>(Target->GetActorLocation().Z) - (Target->IsCentred() ? Target->GetHitHeight() * .5f : 0.f);
        if (Reach > SlashReach || TargetZ > Feet + 45.f || TargetZ + Target->GetHitHeight() < Feet - 10.f) continue;
        if (FVector::DotProduct(To.GetSafeNormal2D(), Ahead) < .3f && Reach > 5.f) continue;   // behind him, unless touching
        Target->Break(Swing);
        ++SlashBreaks;
    }
    // Rats: the same reach, ground to chest.
    for (const TWeakObjectPtr<AEnemyRat>& Entry : AEnemyRat::All())
    {
        AEnemyRat* Rat = Entry.Get();
        if (!Rat || Rat->IsDead()) continue;
        const FVector To = Rat->GetActorLocation() - Location;
        const float Reach = static_cast<float>(To.Size2D()) - AEnemyRat::HitRadius;
        if (Reach > SlashReach || FMath::Abs(To.Z) > 45.f) continue;
        if (FVector::DotProduct(To.GetSafeNormal2D(), Ahead) < .3f && Reach > 5.f) continue;
        Rat->TakeSlash(Swing);
        ++SlashRatHits;
    }
    // (2026-12-09) The night city's raccoons: the same, with their bigger body.
    for (const TWeakObjectPtr<ACityRaccoon>& Entry : ACityRaccoon::All())
    {
        ACityRaccoon* Raccoon = Entry.Get();
        if (!Raccoon || Raccoon->IsDead()) continue;
        const FVector To = Raccoon->GetActorLocation() - Location;
        const float Reach = static_cast<float>(To.Size2D()) - ACityRaccoon::HitRadius;
        if (Reach > SlashReach || FMath::Abs(To.Z) > 50.f) continue;
        if (FVector::DotProduct(To.GetSafeNormal2D(), Ahead) < .3f && Reach > 5.f) continue;
        Raccoon->TakeSlash(Swing);
        ++SlashRatHits;
    }
    // (2026-12-10) The sewer's alligator: anywhere along its long body, snout to tail.
    for (const TWeakObjectPtr<ACityAlligator>& Entry : ACityAlligator::All())
    {
        ACityAlligator* Gator = Entry.Get();
        if (!Gator || Gator->IsDead()) continue;
        const float Reach = Gator->BodyGap(Location);
        if (Reach > SlashReach || FMath::Abs(Gator->GetActorLocation().Z - Location.Z) > 90.f) continue;
        Gator->TakeSlash(Swing);
        ++SlashRatHits;
    }
    // The raptor: a scratch at its legs (it stands far taller than his reach).
    for (const TWeakObjectPtr<AChultRaptor>& Entry : AChultRaptor::All())
    {
        AChultRaptor* Raptor = Entry.Get();
        if (!Raptor || Raptor->IsDead()) continue;
        const FVector To = Raptor->GetActorLocation() - Location;
        const float Reach = static_cast<float>(To.Size2D()) - AChultRaptor::HitRadius;
        const float RaptorFeet = static_cast<float>(Raptor->GetActorLocation().Z) - Raptor->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if (Reach > SlashReach || FMath::Abs(RaptorFeet - Feet) > 45.f) continue;
        if (FVector::DotProduct(To.GetSafeNormal2D(), Ahead) < .3f && Reach > 5.f) continue;
        Raptor->TakeSlash(Swing);
        ++SlashRatHits;
    }
    // The temple snakes: one scratch anywhere along one kills it (2026-10-21).
    for (const TWeakObjectPtr<ATempleSnake>& Entry : ATempleSnake::All())
        if (ATempleSnake* Snake = Entry.Get())
            if (Snake->Scratch(Location, Ahead, SlashReach, Swing, true)) ++SlashRatHits;
    // The temple skeletons: a scratch at their shin bones (2026-10-21).
    for (const TWeakObjectPtr<ATempleSkeleton>& Entry : ATempleSkeleton::All())
    {
        ATempleSkeleton* Skeleton = Entry.Get();
        if (!Skeleton || Skeleton->IsDead()) continue;
        const FVector To = Skeleton->GetActorLocation() - Location;
        // (scaled: Phlegethos's lemures and Pit Fiend wear this rig, 2026-11-16)
        const float Reach = static_cast<float>(To.Size2D()) - Skeleton->RadiusNow();
        const float SkeletonFeet = static_cast<float>(Skeleton->GetActorLocation().Z) - Skeleton->HalfHeightNow();
        if (Reach > SlashReach || FMath::Abs(SkeletonFeet - Feet) > 45.f) continue;
        if (FVector::DotProduct(To.GetSafeNormal2D(), Ahead) < .3f && Reach > 5.f) continue;
        Skeleton->TakeSlash(Swing);
        ++SlashRatHits;
    }
    // Phlegethos's spined devils (2026-11-16): a scratch at one is fatal to him.
    if (PhlegethosScratchDevils(this, Location, Ahead, SlashReach)) ++SlashRatHits;
    // The Feywild's reactive flowers (2026-11-21): a scratch makes one pulse and change what it rules.
    FeyScratch(this, Location, Ahead, SlashReach);
    // People: a scratch at the shins of anyone in reach. Nothing breaks; they react.
    for (const TWeakObjectPtr<ADockNPC>& Entry : ADockNPC::All())
    {
        ADockNPC* NPC = Entry.Get();
        if (!NPC || NPC->IsBobert()) continue;   // the sleeper in the barrel is never interacted with (GAME-BIBLE.md)
        const FVector To = NPC->GetActorLocation() - Location;
        if (static_cast<float>(To.Size2D()) - 24.f > SlashReach) continue;
        if (FVector::DotProduct(To.GetSafeNormal2D(), Ahead) < .3f) continue;
        NPC->TakeScratch(Location);
        ++SlashNPCHits;
    }
}
bool AChuckCharacter::TakeBite(const FVector& From, int32 Amount, bool bZombieHit, bool bThroughDodge, bool bThroughImmunity)
{
    const float Now = GetWorld()->GetTimeSeconds();
    if ((Now < BiteImmuneUntil && !bThroughImmunity) || IsAstral() || (IsDodging() && !bThroughDodge) || Gait == EGait::Hang || Gait == EGait::Climb || Gait == EGait::WallRun) return false;
    BiteImmuneUntil = Now + BiteImmunity;
    ++BitesTaken;
    TalkingTo.Reset();
    Sanity = FMath::Max(0, Sanity - Amount);
    if (Sanity == 0) { bPendingVanish = true; PendingVanishAt = Now + .35f; }
    if (IsRiding()) { ImpactAt = Now; return true; }   // (on the hare: no stumble; the hare decides whether he stays on)
    // (2026-12-05, the user: in the Dense Wood he "swinged to a higher point ... and then it made chuck run super super fast
    // into the sky") Hanging from a grip, in the leap between two, or under the jellyfish: no stumble, he holds on. Before,
    // a fey moth's touch mid-leap set a walking gait while his movement stayed flying, and the stick flew him up and away.
    if (Gait == EGait::Swing || Gait == EGait::SwingLeap || Gait == EGait::JellyHang) { ImpactAt = Now; return true; }
    // Flung, crash-landing or slammed (2026-12-06): the hurt only. A stumble set a walking or falling gait with the
    // tumble's body turn left on (on his side, floating), or flew him out of the wall slam's slide.
    if (Gait == EGait::Thrown) { ImpactAt = Now; return true; }
    FVector Away = (GetActorLocation() - From).GetSafeNormal2D();
    if (Away.IsNearlyZero()) Away = -GetActorForwardVector().GetSafeNormal2D();
    // A stumble back out of reach: a short hop away, the slash layer dropped.
    LayerTime = -1; bSlashQueued = false; SlashHitAt = -1;
    if (Gait == EGait::Slash || Gait == EGait::Turn) GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    if (bZombieHit)
    {
        // A human-sized blow pushes this small body back ~23 cm over .22 s.
        // CharacterMovement sweeps the force against walls and follows the floor;
        // no artificial upward launch. Airborne hits retain gravity/vertical speed.
        ImpactAt = Now;
        // (a gait that flies him - a ladder, a wall beside him, a vault - ends in the air: never a walking gait left flying)
        const EMovementMode Mode = GetCharacterMovement()->MovementMode;
        if ((Mode == MOVE_Flying || Mode == MOVE_None) && Gait != EGait::Held && Gait != EGait::Thrown) GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        Gait = GetCharacterMovement()->IsFalling() ? EGait::Air : EGait::Idle;
        if (!HitForceCurve)
        {
            HitForceCurve = NewObject<UCurveFloat>(this);
            HitForceCurve->FloatCurve.AddKey(0.f, 1.f);
            HitForceCurve->FloatCurve.AddKey(1.f, 0.f);
        }
        auto Force = MakeShared<FRootMotionSource_ConstantForce>();
        Force->InstanceName = TEXT("ZombieImpact");
        Force->Priority = 1000;
        Force->AccumulateMode = ERootMotionAccumulateMode::Override;
        Force->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
        Force->Force = Away * 210.f;
        Force->Duration = .22f;
        Force->StrengthOverTime = HitForceCurve;
        GetCharacterMovement()->ApplyRootMotionSource(Force);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_ZOMBIE_IMPACT sanity=%d direction=%s"), Sanity, *Away.ToString());
    }
    else LaunchCharacter(Away * BiteKnockback + FVector(0, 0, 110.f), true, true);
    return true;
}
bool AChuckCharacter::BeginHeld(AActor* By)
{
    // What saves him from a bite saves him from the hands.
    const float Now = GetWorld()->GetTimeSeconds();
    if (!By || Now < BiteImmuneUntil || IsAstral() || IsDodging() || Gait == EGait::Hang || Gait == EGait::Climb || Gait == EGait::WallRun) return false;
    // (2026-12-06) Not out of another's hold, a throw, a mount (the hare or jellyfish keeps him, his collision off) or a
    // grip overhead; nor squeezed into a crawl (the low capsule would stand up inside the hand).
    if (IsHelpless() || IsRiding() || Gait == EGait::Swing || Gait == EGait::SwingLeap || Gait == EGait::Crawl || Gait == EGait::Vault || bCutscene || bSceneHold) return false;
    auto* Movement = GetCharacterMovement();
    HeldBy = By; HeldClock = 0; HeldBiteAt = -1; HeldLimp = 0; ++TimesHeld;
    TalkingTo.Reset();
    DodgeBufferedAt = AirJumpPressedAt = -1e3f; JumpMountUntil = -1.f; LadderIndex = -1; bWallJumpFlight = false; WallCoyoteUntil = -1; BodyPitch = 0; WallSideTilt = 0;
    if (IsSprinting()) EndSprint(false);
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = bSlashHeld = false; RunWeight = SprintWeight = 0;
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    Gait = EGait::Held;
    SetClip(EClip::JumpLoop, 0, .12f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_HELD by=%s sanity=%d"), *GetNameSafe(By), Sanity);
    return true;
}
void AChuckCharacter::SetHeldPose(const FVector& Chest, float Yaw)
{
    if (!IsInGrip()) return;
    // His chest sits 5.5 cm above the capsule's centre (feet 32.5 below it).
    SetActorLocationAndRotation(Chest - FVector(0, 0, 5.5f), FRotator(0, Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
}
void AChuckCharacter::HeldBitten()
{
    if (Gait != EGait::Held) return;
    ++BitesTaken;
    Sanity = 0;
    HeldBiteAt = HeldClock;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_HELD_BITE sanity=%d after=%.2f"), Sanity, HeldClock);
}
void AChuckCharacter::ThrowFromHeld(const FVector& Velocity)
{
    if (Gait != EGait::Held || bHeldVanish) return;
    HeldBy.Reset();
    auto* Movement = GetCharacterMovement();
    Movement->SetMovementMode(MOVE_Falling);
    Movement->Velocity = Velocity;
    Gait = EGait::Air; bRunJump = bSprintLeap = false;
    DodgeBufferedAt = AirJumpPressedAt = -1e3f;
    BiteImmuneUntil = GetWorld()->GetTimeSeconds() + .9f;
    SetClip(EClip::JumpLoop, 0, .1f);
    PreviousMotionLocation = GetActorLocation();
    ++Throws;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_THROWN velocity=%s sanity=%d"), *Velocity.ToCompactString(), Sanity);
}
float AChuckCharacter::AwningBounce(float FallSpeed)
{
    auto* Movement = GetCharacterMovement();
    if (!(Gait == EGait::Air || Gait == EGait::SideJump) || !Movement->IsFalling() || IsAstral() || IsHelpless() || bCutscene || bSceneHold) return 0.f;
    // (2026-12-24) called before his own tick in some runs: a test's held stick then read as let go (the E3 butte missed)
    if (!TestHold.IsNearlyZero()) SetTestStickWorld(TestHold);
    const float Now = GetWorld()->GetTimeSeconds();
    const bool bHeld = bJumpDown || bTestJumpHeld || Now - AirJumpPressedAt < .3f;
    const float Up = FMath::Min(FMath::Max(FallSpeed * AwningGain, AwningMinUp) + (bHeld ? AwningJumpBoost : 0.f), AwningCap);
    const FVector Flat = (FVector(Movement->Velocity.X, Movement->Velocity.Y, 0) * .5f + StickWorld() * AwningDrift).GetClampedToMaxSize(380.f);
    Movement->Velocity = FVector(Flat.X, Flat.Y, Up);
    Gait = EGait::Air; bRunJump = bSprintLeap = bWallJumpFlight = false;
    DodgeBufferedAt = AirJumpPressedAt = -1e3f; WallCoyoteUntil = -1;
    SetClip(EClip::JumpLoop, 0, .1f);
    PlaySfx(JumpSounds, ESfx::Jump, JumpVolume * .6f);
    PreviousMotionLocation = GetActorLocation();
    ++AwningBounces;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_AWNING_BOUNCE fall=%.0f up=%.0f held=%d flat=%s stick=%s"), FallSpeed, Up, bHeld ? 1 : 0, *Flat.ToCompactString(), *StickWorld().ToCompactString());
    return Up;
}
bool AChuckCharacter::BeginLegHeld(AActor* By)
{
    if (!BeginHeld(By)) return false;
    bLegHeld = true; LegHoldFix = FVector::ZeroVector;
    PendC = PendPrev = GetActorLocation();
    BodyQuat = FQuat::Identity; bBodyQuatLive = true;
    SetClip(EClip::HeldLeg, 0, .15f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_LEG_HELD by=%s"), *GetNameSafe(By));
    return true;
}
void AChuckCharacter::SetLegHold(const FVector& Hand, float FaceYaw, float DeltaSeconds)
{
    if (Gait != EGait::Held || !bLegHeld || bHeldVanish) return;
    // His centre hangs from the hand by the held leg: a pendulum the holder's arm swings (Verlet, a little damping).
    const float Dt = FMath::Clamp(DeltaSeconds, 1.f / 240.f, 1.f / 20.f);
    const FVector Vel = (PendC - PendPrev) * .992f;
    PendPrev = PendC;
    PendC += Vel + FVector(0, 0, -980.f) * Dt * Dt;
    FVector U = PendC - Hand;
    if (!U.Normalize()) U = -FVector::UpVector;
    PendC = Hand + U * LegHoldLength;
    PendDt = Dt;
    // Feet toward the hand, head away from it.
    BodyQuat = FQuat::FindBetweenNormals(FVector::UpVector, U);
    SetActorLocationAndRotation(PendC + LegHoldFix, FRotator(0, FaceYaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
    // His real left ankle into the hand (the clip's leg is not quite the pendulum's length): eased, from the pose drawn.
    const FVector Ankle = GetMesh()->GetBoneLocation(TEXT("foot_L"));
    LegHoldFix = FMath::VInterpTo(LegHoldFix, LegHoldFix + (Hand - Ankle), Dt, 20.f);
    LegHoldFix = LegHoldFix.GetClampedToMaxSize(25.f);
}
void AChuckCharacter::ThrowFromLegHold(const FVector& Dir, float MinSpeed, float Up)
{
    if (Gait != EGait::Held || !bLegHeld || bHeldVanish) return;
    const FVector Swing = PendDt > 0.f ? (PendC - PendPrev) / PendDt : FVector::ZeroVector;   // (no swing yet: dropped as he was caught)
    const FVector D = Dir.GetSafeNormal2D();
    const float Along = FMath::Clamp(static_cast<float>(FVector::DotProduct(Swing, D)), MinSpeed, MaxLegThrowSpeed);   // (the hand at the release is ~15 m/s: a rat leaves at under 10)
    const FVector Side = Swing - D * FVector::DotProduct(Swing, D);
    const FVector V = D * Along + FVector(Side.X, Side.Y, 0).GetClampedToMaxSize(150.f) * .3f + FVector(0, 0, FMath::Clamp(static_cast<float>(Swing.Z), Up, Up * 1.6f));
    // The spin he leaves with: the pendulum's own turn about the hand (end over end along the throw).
    const FVector Axis = FVector::CrossProduct(FVector::UpVector, D).GetSafeNormal();
    SpinAxis = Axis.IsNearlyZero() ? FVector::RightVector : Axis;
    SpinRate = FMath::Clamp(Swing.Size() / LegHoldLength, 7.f, 15.f);   // rad/s
    SpinAngle = 0; BodyQuatFrom = BodyQuat;
    HeldBy.Reset(); bLegHeld = false;
    auto* Movement = GetCharacterMovement();
    Movement->SetMovementMode(MOVE_Falling);
    Movement->Velocity = V;
    Gait = EGait::Thrown; ThrownPhase = EThrown::Flight; ThrownClock = 0; ThrowPrevVel = V;
    DodgeBufferedAt = AirJumpPressedAt = -1e3f;
    BiteImmuneUntil = GetWorld()->GetTimeSeconds() + .6f;
    SetActorRotation(FRotator(0, D.Rotation().Yaw + 180.f, 0));   // (facing back along the throw: he goes feet first, tumbling)
    SetClip(EClip::Tumble, 0, .1f);
    PreviousMotionLocation = GetActorLocation();
    ++Throws;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_THROWN_BY_LEG velocity=%s swing=%.0f spin=%.1f"), *V.ToCompactString(), Swing.Size(), SpinRate);
}
bool AChuckCharacter::BeginMouthHeld(AActor* By)
{
    if (!BeginHeld(By)) return false;
    bMouthHeld = true; bMouthFirst = true; MouthWhip = MouthWhipVel = 0.f;
    BodyQuat = FQuat::Identity; bBodyQuatLive = true;
    SetClip(EClip::JumpLoop, 0, .08f);
    ++MouthHolds;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_MOUTH_HELD by=%s sanity=%d"), *GetNameSafe(By), Sanity);
    return true;
}
void AChuckCharacter::SetMouthHold(const FVector& Mouth, float HolderYaw, float DeltaSeconds)
{
    if (Gait != EGait::Held || !bMouthHeld) return;
    const float Dt = FMath::Clamp(DeltaSeconds, 1.f / 240.f, 1.f / 20.f);
    if (bMouthFirst) { MouthYawPrev = HolderYaw; MouthPrev = MouthAt = Mouth; bMouthFirst = false; }
    // The ends trail each turn of the head: a stiff, lightly damped spring on how far they lag (degrees about the vertical),
    // driven by how fast the head turns; past the turn they overshoot and whip back.
    const float Rate = FMath::FindDeltaAngleDegrees(MouthYawPrev, HolderYaw) / Dt;
    MouthYawPrev = HolderYaw;
    const float Target = FMath::Clamp(-Rate * .075f, -75.f, 75.f);
    MouthWhipVel += ((Target - MouthWhip) * 320.f - MouthWhipVel * 16.f) * Dt;
    MouthWhip = FMath::Clamp(MouthWhip + MouthWhipVel * Dt, -85.f, 85.f);
    MouthPrev = MouthAt; MouthAt = Mouth; MouthDt = Dt;
    // Lying across the jaws: his spine turned from upright to across the holder's head, belly out ahead of it, a little
    // head-down. (BodyQuat is world-frame, applied over the actor's yaw.)
    const FVector Fwd = FRotator(0, HolderYaw, 0).Vector();
    BodyQuat = FQuat(Fwd, FMath::DegreesToRadians(80.f)) * FQuat(FVector::CrossProduct(FVector::UpVector, Fwd).GetSafeNormal(), FMath::DegreesToRadians(-8.f));
    SetActorLocationAndRotation(Mouth, FRotator(0, HolderYaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
}
void AChuckCharacter::MouthBite(int32 Amount)
{
    if (Gait != EGait::Held || !bMouthHeld || bHeldVanish) return;
    ++BitesTaken;
    Sanity = FMath::Max(0, Sanity - Amount);
    if (Sanity == 0) HeldBiteAt = HeldClock;   // (limp in the jaws; UpdateHeld hands him to the Astral)
    UE_LOG(LogTemp, Display, TEXT("CHUCK_MOUTH_BITE sanity=%d"), Sanity);
}
void AChuckCharacter::ThrowFromMouth(const FVector& Velocity)
{
    if (Gait != EGait::Held || !bMouthHeld || bHeldVanish) return;
    const FVector D = Velocity.GetSafeNormal2D().IsNearlyZero() ? GetActorForwardVector() : Velocity.GetSafeNormal2D();
    const FVector Axis = FVector::CrossProduct(FVector::UpVector, D).GetSafeNormal();
    SpinAxis = Axis.IsNearlyZero() ? FVector::RightVector : Axis;
    SpinRate = FMath::Clamp(static_cast<float>(Velocity.Size()) / 70.f, 6.f, 13.f);
    SpinAngle = 0; BodyQuatFrom = BodyQuat;
    HeldBy.Reset(); bMouthHeld = false;
    auto* Movement = GetCharacterMovement();
    Movement->SetMovementMode(MOVE_Falling);
    Movement->Velocity = Velocity;
    Gait = EGait::Thrown; ThrownPhase = EThrown::Flight; ThrownClock = 0; ThrowPrevVel = Velocity;
    DodgeBufferedAt = AirJumpPressedAt = -1e3f;
    BiteImmuneUntil = GetWorld()->GetTimeSeconds() + .8f;
    SetActorRotation(FRotator(0, D.Rotation().Yaw + 180.f, 0));
    SetClip(EClip::Tumble, 0, .08f);
    PreviousMotionLocation = GetActorLocation();
    ++Throws; ++MouthThrows;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_THROWN_FROM_MOUTH velocity=%s whip=%.0f sanity=%d"), *Velocity.ToCompactString(), MouthWhip, Sanity);
}
bool AChuckCharacter::Blasted(const FVector& From, float Speed, float Up)
{
    auto* Movement = GetCharacterMovement();
    if (IsAstral() || IsHelpless() || IsRiding() || Gait == EGait::Crawl || bCutscene || bSceneHold || !Movement->IsMovingOnGround()) return false;
    // Whatever he was in the middle of on his feet ends here (a slash's layer, a sprint, a buffered roll or jump).
    if (IsSprinting()) EndSprint(false);
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = bSlashHeld = false; RunWeight = SprintWeight = 0;
    DodgeBufferedAt = AirJumpPressedAt = -1e3f; JumpMountUntil = -1.f; TalkingTo.Reset();
    FVector D = (GetActorLocation() - From).GetSafeNormal2D();
    if (D.IsNearlyZero()) D = -GetActorForwardVector();
    const FVector V = D * Speed + FVector(0, 0, Up);
    // Off his feet, turning end over end away from the blow, as when thrown by the leg (UpdateThrown lands him).
    const FVector Axis = FVector::CrossProduct(FVector::UpVector, D).GetSafeNormal();
    SpinAxis = Axis.IsNearlyZero() ? FVector::RightVector : Axis;
    SpinRate = FMath::Clamp(Speed / 60.f, 5.f, 11.f);
    SpinAngle = 0; BodyQuat = FQuat::Identity; BodyQuatFrom = BodyQuat; bBodyQuatLive = true;
    bLegHeld = bMouthHeld = false; bRunJump = bSprintLeap = false;
    Movement->SetMovementMode(MOVE_Falling);
    Movement->Velocity = V;
    Gait = EGait::Thrown; ThrownPhase = EThrown::Flight; ThrownClock = 0; ThrowPrevVel = V;
    BiteImmuneUntil = GetWorld()->GetTimeSeconds() + .6f;
    SetActorRotation(FRotator(0, D.Rotation().Yaw + 180.f, 0));
    SetClip(EClip::Tumble, 0, .1f);
    PreviousMotionLocation = GetActorLocation();
    ++Blasts;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_BLASTED velocity=%s"), *V.ToCompactString());
    return true;
}
bool AChuckCharacter::Hewn(const FVector& From, int32 Amount, float Speed, float Up)
{
    // (2026-12-30) A great weapon's blow (the orcs'): off his feet and away, end over end. A roll or the moment after another blow
    // saves him; where he cannot be sent flying, or it takes the last of him, it is a blow like the others.
    if (GetWorld()->GetTimeSeconds() < BiteImmuneUntil || IsDodging() || IsAstral()) return false;
    if (Sanity <= Amount || !Blasted(From, Speed, Up)) return TakeBite(From, Amount, true);
    ++BitesTaken; Sanity -= Amount; return true;
}
bool AChuckCharacter::KnockDown(AActor* By, const FVector& From, int32 Amount)
{
    const float Now = GetWorld()->GetTimeSeconds();
    if (!By || Now < BiteImmuneUntil || IsAstral() || IsDodging() || Gait == EGait::Hang || Gait == EGait::Climb || Gait == EGait::WallRun) return false;
    if (IsHelpless() || IsRiding() || Gait == EGait::Swing || Gait == EGait::SwingLeap || Gait == EGait::JellyHang || Gait == EGait::Crawl || Gait == EGait::Vault || Gait == EGait::Ladder || bCutscene || bSceneHold) return false;
    auto* Movement = GetCharacterMovement();
    if (IsSprinting()) EndSprint(false);
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = bSlashHeld = false; RunWeight = SprintWeight = 0; BodyPitch = 0; WallSideTilt = 0;
    DodgeBufferedAt = AirJumpPressedAt = -1e3f; JumpMountUntil = -1.f; bWallJumpFlight = bRunJump = bSprintLeap = false; WallCoyoteUntil = -1; TalkingTo.Reset();
    ++BitesTaken; Sanity = FMath::Max(1, Sanity - Amount);   // (the kick alone never takes the last of it: the sword does)
    FVector D = (GetActorLocation() - From).GetSafeNormal2D(); if (D.IsNearlyZero()) D = -GetActorForwardVector();
    // Over backward: he faces the one who kicked him, and his head goes down away from it.
    SetActorRotation(FRotator(0, (-D).Rotation().Yaw, 0));
    DownQuat = FQuat(FVector::CrossProduct(FVector::UpVector, D).GetSafeNormal(), UE_HALF_PI);
    BodyQuat = BodyQuatFrom = FQuat::Identity; bBodyQuatLive = true; bLegHeld = bMouthHeld = bRideThrown = false;
    const FVector V = D * 290.f + FVector(0, 0, 215.f);
    Movement->SetMovementMode(MOVE_Falling); Movement->Velocity = V;
    Gait = EGait::Thrown; ThrownPhase = EThrown::Flight; ThrownClock = 0; ThrowPrevVel = V;
    bDowned = true; bDownLetUp = false; DownBy = By; DownSink = DownJolt = 0.f;
    SetClip(EClip::Tumble, 0, .1f);
    PreviousMotionLocation = GetActorLocation();
    ++KnockDowns;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_KNOCKED_DOWN by=%s sanity=%d"), *GetNameSafe(By), Sanity);
    return true;
}
FVector AChuckCharacter::GetDownedChest() const
{
    return GetActorLocation() - FVector(0, 0, DownSink) + BodyQuat.RotateVector(FVector(0, 0, 5.5f));
}
void AChuckCharacter::ClearDowned()
{
    if (!bDowned) return;
    bDowned = bDownLetUp = bBodyQuatLive = false; DownSink = DownJolt = 0.f; DownBy.Reset(); BodyQuat = FQuat::Identity;
    GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - MeshDrop), FRotator::ZeroRotator);
}
void AChuckCharacter::RunThrough()
{
    if (!IsLyingDown()) return;
    ++BitesTaken; ++RunThroughs; Sanity = 0; DownJolt = 1.f;
    bPendingVanish = true; PendingVanishAt = GetWorld()->GetTimeSeconds() + .8f;   // (pinned a moment; then the light takes him where he lies)
    UE_LOG(LogTemp, Display, TEXT("CHUCK_RUN_THROUGH at=%s"), *GetActorLocation().ToCompactString());
}
void AChuckCharacter::UpdateThrown(float DeltaSeconds)
{
    ThrownClock += DeltaSeconds;
    if (bDowned)   // (2026-12-27) kicked over onto his back
    {
        auto* Move = GetCharacterMovement(); const float Deep = FMath::Max(0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - DownLie);
        if (ThrownPhase == EThrown::Flight)
        {
            BaseTime += DeltaSeconds;
            const float K = FMath::SmoothStep(0.f, .36f, ThrownClock); BodyQuat = FQuat::Slerp(FQuat::Identity, DownQuat, K); DownSink = Deep * .6f * K;
            if ((Move->IsMovingOnGround() && ThrownClock > .08f) || ThrownClock > 4.f)
            {
                ThrownPhase = EThrown::Down; ThrownClock = 0; BodyQuatFrom = BodyQuat; ThrowSkid = Move->Velocity.GetSafeNormal2D() * FMath::Min(150.f, static_cast<float>(Move->Velocity.Size2D()));
                Move->SetMovementMode(MOVE_Walking); Move->StopMovementImmediately(); PlaySfx(LandSounds, ESfx::Land, LandVolume * 1.7f);
            }
        }
        else if (ThrownPhase == EThrown::Down)
        {
            // winded: the limbs stir and settle; the sword through him jolts them once, then nothing
            if (!bPendingVanish) BaseTime += DeltaSeconds * (.12f + .5f * FMath::Exp(-ThrownClock * 3.f)); else BaseTime += DeltaSeconds * 2.2f * DownJolt;
            DownJolt = FMath::Max(0.f, DownJolt - DeltaSeconds * 5.f);
            const float K = FMath::SmoothStep(0.f, .1f, ThrownClock), Bounce = 5.f * FMath::Sin(PI * FMath::Clamp((ThrownClock - .06f) / .2f, 0.f, 1.f)); BodyQuat = FQuat::Slerp(BodyQuatFrom, DownQuat, K);
            DownSink = FMath::Lerp(Deep * .6f, Deep, K) - Bounce - 2.5f * DownJolt;
            ThrowSkid *= FMath::Exp(-9.f * DeltaSeconds); if (!ThrowSkid.IsNearlyZero(2.f)) { FHitResult Hit; AddActorWorldOffset(ThrowSkid * DeltaSeconds, true, &Hit); if (Hit.bBlockingHit) ThrowSkid = FVector::ZeroVector; }
            Move->Velocity = FVector::ZeroVector;
            if (!bPendingVanish && ((bDownLetUp && ThrownClock > .6f) || !DownBy.IsValid() || ThrownClock > 6.f)) { ThrownPhase = EThrown::Up; ThrownClock = 0; BodyQuatFrom = BodyQuat; SetClip(EClip::WallSlam, 1.2f, .3f); }   // (let be: he sits up, then the wall slam's getting to his feet)
        }
        else
        {
            BaseTime += DeltaSeconds; Move->Velocity = FVector::ZeroVector; const float K = FMath::SmoothStep(0.f, .4f, ThrownClock); BodyQuat = FQuat::Slerp(BodyQuatFrom, FQuat::Identity, K); DownSink = Deep * (1.f - K);
            if (BaseTime >= Clips[static_cast<int32>(EClip::WallSlam)]->GetPlayLength() - .05f) { bBodyQuatLive = bDowned = false; DownSink = 0.f; BiteImmuneUntil = GetWorld()->GetTimeSeconds() + 1.f; Gait = EGait::Idle; SetClip(EClip::Idle, 0, .25f); Move->SetMovementMode(MOVE_Walking); }
        }
        return;
    }
    auto* Movement = GetCharacterMovement();
    BaseTime += DeltaSeconds;
    switch (ThrownPhase)
    {
    case EThrown::Flight:
    {
        SpinAngle += SpinRate * DeltaSeconds;
        SpinRate *= FMath::Exp(-.35f * DeltaSeconds);
        BodyQuat = FQuat(SpinAxis, SpinAngle) * BodyQuatFrom;
        bBodyQuatLive = true;
        const FVector V = Movement->Velocity;
        // Struck a wall: going fast, the speed across the ground cut short, and a wall where he was going.
        if (!bRideThrown && ThrowPrevVel.Size2D() > 220.f && V.Size2D() < ThrowPrevVel.Size2D() * .45f)
        {
            FHitResult Wall;
            FCollisionQueryParams Q(SCENE_QUERY_STAT(ChuckThrownWall), false, this);
            const FVector From = GetActorLocation(), To = From + ThrowPrevVel.GetSafeNormal2D() * (GetCapsuleComponent()->GetScaledCapsuleRadius() + 25.f);
            if (GetWorld()->SweepSingleByChannel(Wall, From, To, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(8.f), Q) && FMath::Abs(Wall.ImpactNormal.Z) < .55f)
            {
                BeginWallSlam(Wall);
                break;
            }
        }
        ThrowPrevVel = V;
        if (Movement->IsMovingOnGround() || ThrownClock > 4.f) BeginCrashLand();
        break;
    }
    case EThrown::Crash:
    {
        // Down on his face, skidding to a stop; the clip gets him up.
        ThrowSkid *= FMath::Exp(-7.f * DeltaSeconds);
        if (!ThrowSkid.IsNearlyZero(2.f)) { FHitResult Hit; AddActorWorldOffset(ThrowSkid * DeltaSeconds, true, &Hit); if (Hit.bBlockingHit) ThrowSkid = FVector::ZeroVector; }
        Movement->Velocity = FVector::ZeroVector;
        BodyQuat = FQuat::Slerp(BodyQuatFrom, FQuat::Identity, FMath::SmoothStep(0.f, .12f, ThrownClock));
        if (ThrownClock >= Clips[static_cast<int32>(EClip::CrashLand)]->GetPlayLength() - .05f)
        {
            bBodyQuatLive = false; bRideThrown = false; Gait = EGait::Idle; SetClip(EClip::Idle, 0, .25f);
            Movement->SetMovementMode(MOVE_Walking);
        }
        break;
    }
    case EThrown::Slam:
    {
        // Down the wall from where he struck it to its foot, limp; then the clip slumps him and gets him up.
        const float U = FMath::SmoothStep(WallSlamSlide0, WallSlamSlide1, ThrownClock);
        FVector At = SlamFrom; At.Z = FMath::Lerp(static_cast<float>(SlamFrom.Z), SlamFloorZ, U * U);
        SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
        Movement->Velocity = FVector::ZeroVector;
        BodyQuat = FQuat::Slerp(BodyQuatFrom, FQuat::Identity, FMath::SmoothStep(0.f, .05f, ThrownClock));
        if (ThrownClock >= Clips[static_cast<int32>(EClip::WallSlam)]->GetPlayLength() - .05f)
        {
            bBodyQuatLive = false; Gait = EGait::Idle; SetClip(EClip::Idle, 0, .25f);
            Movement->SetMovementMode(MOVE_Walking);
        }
        break;
    }
    }
}
void AChuckCharacter::BeginCrashLand()
{
    auto* Movement = GetCharacterMovement();
    const FVector V = Movement->Velocity;
    ThrownPhase = EThrown::Crash; ThrownClock = 0;
    // Face down along the way he was going, his head first (the clip lies him along his facing).
    const FVector Along = V.GetSafeNormal2D().IsNearlyZero() ? GetActorForwardVector() : V.GetSafeNormal2D();
    SetActorRotation(FRotator(0, Along.Rotation().Yaw, 0));
    ThrowSkid = Along * FMath::Min(static_cast<float>(V.Size2D()) * .55f, 320.f);
    BodyQuatFrom = BodyQuat;
    Movement->SetMovementMode(MOVE_Walking);
    Movement->StopMovementImmediately();
    SetClip(EClip::CrashLand, 0, .06f);
    PlaySfx(LandSounds, ESfx::Land, LandVolume * 1.6f);
    ++CrashLands;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_THROWN_CRASH speed=%.0f down_speed=%.0f"), V.Size2D(), -V.Z);
}
void AChuckCharacter::BeginWallSlam(const FHitResult& Wall)
{
    auto* Movement = GetCharacterMovement();
    ThrownPhase = EThrown::Slam; ThrownClock = 0;
    // Back first against it: facing out from it.
    const FVector Out = FVector(Wall.ImpactNormal.X, Wall.ImpactNormal.Y, 0).GetSafeNormal();
    SetActorRotation(FRotator(0, Out.Rotation().Yaw, 0));
    const float R = GetCapsuleComponent()->GetScaledCapsuleRadius(), Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    SlamFrom = FVector(Wall.ImpactPoint.X, Wall.ImpactPoint.Y, GetActorLocation().Z) + Out * (R + 1.f);
    FHitResult Floor;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(ChuckSlamFloor), false, this);
    SlamFloorZ = GetWorld()->LineTraceSingleByChannel(Floor, SlamFrom, SlamFrom - FVector(0, 0, 2000.f), ECC_Pawn, Q) ? static_cast<float>(Floor.ImpactPoint.Z) + Half + .5f : static_cast<float>(SlamFrom.Z);
    SlamFloorZ = FMath::Min(SlamFloorZ, static_cast<float>(SlamFrom.Z));
    BodyQuatFrom = BodyQuat;
    Movement->StopMovementImmediately();
    Movement->SetMovementMode(MOVE_Flying);
    SetClip(EClip::WallSlam, 0, .04f);
    PlaySfx(LandSounds, ESfx::Land, LandVolume * 2.f);
    // It hurts: a sanity (the last one takes him, after he has slid down).
    ++BitesTaken;
    Sanity = FMath::Max(0, Sanity - 1);
    if (Sanity == 0) { bPendingVanish = true; PendingVanishAt = GetWorld()->GetTimeSeconds() + .7f; }
    ++WallSlams;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_THROWN_WALL_SLAM speed=%.0f height=%.0f sanity=%d at=%.0f,%.0f hit=%s"), ThrowPrevVel.Size2D(), SlamFrom.Z - SlamFloorZ, Sanity, SlamFrom.X, SlamFrom.Y, Wall.GetComponent() ? *Wall.GetComponent()->GetName() : TEXT("none"));
}
void AChuckCharacter::UpdateHeld(float DeltaSeconds)
{
    HeldClock += DeltaSeconds;
    // The jump's loose hang under the struggle layer (ChuckAnimInstance), looping.
    BaseTime += DeltaSeconds;
    if (HeldBiteAt >= 0) HeldLimp = FMath::Min(1.f, HeldLimp + DeltaSeconds / .35f);
    // Dropped (the zombie gone): back on his feet's way down.
    if (!HeldBy.IsValid())
    {
        // Dropped by the leg (2026-12-06): he falls tumbling and crash-lands upright, never left upside down in the air.
        if (bLegHeld && !bHeldVanish) { ThrowFromLegHold(GetActorForwardVector(), 0.f, 0.f); return; }
        if (bMouthHeld && !bHeldVanish) { ThrowFromMouth(GetActorForwardVector() * 150.f + FVector(0, 0, 150.f)); return; }
        Gait = EGait::Air; bRunJump = bSprintLeap = false;
        GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        return;
    }
    // A moment limp in its hands after the bite, then the astral light takes him from them.
    if (HeldBiteAt >= 0 && HeldClock >= HeldBiteAt + .65f)
    {
        bHeldVanish = true;
        BeginVanish();
    }
}
void AChuckCharacter::AddCigarettes(int32 Count)
{
    for (int32 I = 0; I < Count; ++I)
    {
        ++PickupsCollected;
        if (Sanity < MaxSanity && !IsAstral()) ++Sanity;
        else ++CigaretteCount;
    }
}
ADockNPC* AChuckCharacter::GetTalkPrompt() const
{
    if (IsTalking() || IsAstral() || GetCharacterMovement()->IsFalling()) return nullptr;
    const FVector Location = GetActorLocation();
    const FVector Ahead = GetActorForwardVector().GetSafeNormal2D();
    ADockNPC* Best = nullptr; float BestDistance = ADockNPC::TalkRadius;
    for (const TWeakObjectPtr<ADockNPC>& Entry : ADockNPC::All())
    {
        ADockNPC* NPC = Entry.Get();
        if (!NPC || !NPC->CanTalk()) continue;
        const FVector To = NPC->GetActorLocation() - Location;
        if(FMath::Abs(To.Z)>100.f) continue; // no talking through floors or ceilings
        const float Distance = static_cast<float>(To.Size2D());
        // In reach and roughly in front (or right up against him).
        if (Distance < BestDistance && (FVector::DotProduct(To.GetSafeNormal2D(), Ahead) > .2f || Distance < 45.f)) { Best = NPC; BestDistance = Distance; }
    }
    return Best;
}
AFeyTrio* AChuckCharacter::GetTrioPrompt() const
{
    return IsTalking() || IsAstral() || IsHelpless() || IsRiding() || GetCharacterMovement()->IsFalling() ? nullptr : AFeyTrio::Reachable(GetWorld(),this);
}
bool AChuckCharacter::GetDialogue(FString& Speaker, FString& Text) const
{
    const ADockNPC* NPC = TalkingTo.Get();
    if (!NPC || !NPC->Lines.IsValidIndex(TalkLine)) return false;
    Speaker = NPC->DisplayName; Text = NPC->GetTalkSubtitle(TalkLine);
    return true;
}
void AChuckCharacter::Interact()
{
    // On the great hare: the talk key slides him off (once he is up).
    if (Gait == EGait::Skate) { if (!IsSkateMounting() && SkateMount.IsValid()) SkateMount->Dismount(); return; }   // (off the sand skate)
    if (IsJellyHanging()) { if (JellyMount.IsValid()) JellyMount->Release(false); return; }   // (the jellyfish: he lets go)
    if (Gait == EGait::Trike) { if (!IsTrikeMounting() && TrikeMount.IsValid()) TrikeMount->Dismount(); return; }
    if (IsRiding()) { if (!IsRideMounting() && RideMount.IsValid()) RideMount->Dismount(); return; }
    if (IsHelpless()) { ++BlockedInputs; return; }
    if (IsTalking())
    {
        // Next line, or the conversation's over.
        if (++TalkLine >= TalkingTo->Lines.Num())
        {
            // (2026-12-09) Someone with something else to say next time (the city's homeless man).
            if (TalkingTo->LaterLines.Num()) { TalkingTo->Lines = TalkingTo->LaterLines; TalkingTo->LaterLines.Reset(); }
            ADockNPC* Said = TalkingTo.Get(); TalkingTo.Reset(); TalkLine = 0;
            if (Said && Said->ActorHasTag(TEXT("BobertAwake"))) ADockEnding::Begin(this, Said);   // (2026-12-28: the end, and the credits)
        }
        return;
    }
    if (ADockNPC* NPC = GetTalkPrompt())
    {
        NPC->ReadyToTalk(); TalkingTo = NPC; TalkLine = 0;
        GetCharacterMovement()->StopMovementImmediately();
        // Chuck turns to face whoever he's listening to.
        SetActorRotation(FRotator(0, (NPC->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0));
        return;
    }
    // The Crossroads trio (2026-12-29): they talk, among themselves mostly; he keeps his feet.
    if (AFeyTrio* Trio = GetTrioPrompt()) { Trio->Talk(this); return; }
    // A calm great hare in reach (the Feywild, 2026-11-25): up onto its back.
    if (AFeyHare* Hare = GetMountPrompt()) { Hare->Mount(this); return; }
    // A Deepwood jellyfish over him (2026-11-26): he takes hold of its arms.
    if (AFeyJelly* Jelly = GetJellyPrompt()) { Jelly->Hold(this); return; }
    // The city's tricycle (2026-12-10): onto its saddle.
    if (ACityTrike* Trike = GetTrikePrompt()) { Trike->Mount(this); return; }
    // The desert's sand skate (2026-12-29): onto its back.
    if (ASandSkate* Skate = GetSkatePrompt()) { Skate->Mount(this); return; }
    // The captain's chest aboard the ship (2026-11-03): interacting opens it, as scratching it does.
    if (AShipChest* Chest = AShipChest::Get(GetWorld()))
        if (Chest->CanInteract(this)) { Chest->Open(); return; }
    // The hag's chest in her cottage (2026-12-06): a golden leaf inside; the desert ruins' (2026-12-16): a carton.
    if (AFeyHagChest* Chest = AFeyHagChest::Reachable(GetWorld(), this)) Chest->Open();
}
FVector AChuckCharacter::GetMouth() const
{
    return GetMesh()->GetSocketTransform(TEXT("jaw")).TransformPosition(MouthLocal);
}
void AChuckCharacter::Exhale(float Seconds)
{
    const float Now = GetWorld()->GetTimeSeconds();
    ++Exhales;
    ExhaleSpan = Seconds; ExhaleUntil = Now + Seconds; ExhaleCarry = 0;
    NextExhaleAt = Now + ExhaleEvery + FMath::FRandRange(0.f, 5.f);
    // A breath out: barely there in the mix.
    if (ExhaleSounds.Num()) UGameplayStatics::PlaySound2D(this, ExhaleSounds[FMath::RandRange(0, ExhaleSounds.Num() - 1)], .14f, FMath::FRandRange(.95f, 1.05f));
}
void AChuckCharacter::UpdateExhale(float DeltaSeconds)
{
    const float Now = GetWorld()->GetTimeSeconds();
    // (2026-12-27) Smoking at his leisure (ChuckIdle.cpp): the clip's own breaths, and the coal glowing as he draws.
    const bool bSmoking = IsIdleSmoking();
    const float Draw = UpdateSmoking();
    if (EmberGlow && (Draw > .01f || EmberGlow->IsVisible()))
    {
        EmberGlow->SetVisibility(Draw > .01f);
        EmberGlow->SetIntensity(.022f * Draw * (.9f + .1f * FMath::Sin(Now * 17.f)));
    }
    // Only when calm: on his feet, not mid-move, not away in the light.
    const bool bCalm = !GetCharacterMovement()->IsFalling() && !bAstralHidden
        && (Gait == EGait::Idle || Gait == EGait::Start || Gait == EGait::Loop || Gait == EGait::Stop || Gait == EGait::Land || Gait == EGait::Strafe || Gait == EGait::Turn);
    if (Now >= NextExhaleAt && ExhaleUntil < Now) { if (bCalm) Exhale(); else NextExhaleAt = Now + 1.f; }
    // The stream: about 16 puffs a second from the corner of his mouth where
    // the cigarette sits, forward and a little down, easing off at the end.
    if (Now < ExhaleUntil && GetMesh()->DoesSocketExist(TEXT("socket_cigarette")))
    {
        const float Left = (ExhaleUntil - Now) / ExhaleSpan;
        ExhaleCarry += DeltaSeconds * (bSmoking ? 24.f : 16.f);
        const FVector Mouth = GetMouth();
        // (smoking, the way his snout points: off to a side, or up)
        const FVector Out = bSmoking ? GetMesh()->GetSocketTransform(TEXT("jaw")).TransformVectorNoScale(MouthAhead).GetSafeNormal() : (GetActorForwardVector() + FVector(0, 0, -.25f)).GetSafeNormal();
        while (ExhaleCarry >= 1.f)
        {
            ExhaleCarry -= 1.f;
            FSmokePuff Puff;
            Puff.Position = Mouth + Out * 2.f;
            Puff.Velocity = Out * FMath::FRandRange(30.f, 50.f) * (.4f + .6f * Left) + FMath::VRand() * 6.f + GetVelocity() * .5f;
            Puff.Age = 0; Puff.Life = FMath::FRandRange(1.7f, 2.4f); Puff.Size = FMath::FRandRange(.8f, 1.2f);
            if (bSmoking)
            {
                // A long thin stream, blown: fast from the lips, narrow, opening and slowing as it goes; thin enough to see him through.
                Puff.Position = Mouth + Out * FMath::FRandRange(2.5f, 5.f);
                Puff.Velocity = Out * FMath::FRandRange(85.f, 115.f) * (.55f + .45f * Left) + FMath::VRand() * 5.f;
                Puff.Life = FMath::FRandRange(1.9f, 2.9f); Puff.Size = FMath::FRandRange(.7f, 1.15f); Puff.Alpha = .085f; Puff.From = 1.6f;
            }
            SmokePuffs.Add(Puff);
            ++SmokePuffsSpawned;
        }
    }
    // Each puff slows, swells, rises and thins away.
    ExhaleSmoke->ClearInstances();
    for (int32 I = SmokePuffs.Num() - 1; I >= 0; --I)
    {
        FSmokePuff& Puff = SmokePuffs[I];
        Puff.Age += DeltaSeconds;
        if (Puff.Age >= Puff.Life) { SmokePuffs.RemoveAtSwap(I); continue; }
        Puff.Velocity *= FMath::Max(0.f, 1.f - 1.6f * DeltaSeconds);
        Puff.Velocity.Z += (Puff.Age > .25f ? 14.f : 0.f) * DeltaSeconds;
        Puff.Position += Puff.Velocity * DeltaSeconds + FVector(2.f, 1.f, 0) * DeltaSeconds;   // a faint dock breeze
    }
    for (const FSmokePuff& Puff : SmokePuffs)
    {
        const float U = Puff.Age / Puff.Life;
        const float Diameter = FMath::Lerp(Puff.From, 18.f, 1.f - FMath::Square(1.f - U)) * Puff.Size;   // cm
        const int32 Index = ExhaleSmoke->AddInstance(FTransform(FRotator(0, Puff.Age * 40.f, 0), Puff.Position, FVector(Diameter / 100.f)), true);
        ExhaleSmoke->SetCustomDataValue(Index, 0, Puff.Alpha * FMath::SmoothStep(0.f, .1f, Puff.Age) * FMath::Pow(1.f - U, 1.5f), false);
    }
    ExhaleSmoke->MarkRenderStateDirty();
}
const TCHAR* AChuckCharacter::GetAstralName() const
{
    static const TCHAR* Names[] = {TEXT("None"), TEXT("Vanishing"), TEXT("Away"), TEXT("Summoning"), TEXT("SlideDown"), TEXT("SlideAway"), TEXT("Carried")};
    return Names[static_cast<int32>(AstralPhase)];
}
void AChuckCharacter::SetAstralHidden(bool bHide)
{
    bAstralHidden = bHide;
    GetMesh()->SetVisibility(!bHide, true);
}
void AChuckCharacter::CameraFade(float From, float To, float Seconds, const FLinearColor& Colour)
{
    // By default the Astral Sea's colour: a deep, quiet indigo.
    if (auto* PC = Cast<APlayerController>(Controller))
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(From, To, Seconds, Colour, false, true);
}
void AChuckCharacter::BeginSlide(float Into)
{
    // Into the water slide at the end of the sewer: carried down it, out of
    // his control, until the view goes dark; then out at the pier.
    auto* Movement = GetCharacterMovement();
    SlideSpeed = FMath::Max(260.f, static_cast<float>(GetVelocity().Size2D()));
    SlideS = Into; SlideFrom = GetActorLocation();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    Gait = EGait::Astral; AstralPhase = EAstral::SlideDown; AstralClock = 0; bAstralFaded = false;
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = bSlashHeld = false; RunWeight = 0;
    TalkingTo.Reset(); TalkLine = 0;
    SetClip(EClip::JumpLoop, 0, .15f);
    // The view stays at the mouth and watches him go.
    SavedCameraRelative = Camera->GetRelativeLocation(); SavedCameraRotation = Camera->GetRelativeRotation();
    SlideCameraAt = Camera->GetComponentLocation();
    bSlideCamera = true;
    ++Slides;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SLIDE_BEGIN into=%.0f speed=%.0f"), Into, SlideSpeed);
}
void AChuckCharacter::BeginCarried()
{
    // Into the Feywild river in Phlegethos's forecourt (2026-11-17): swept off out of his control, flailing.
    if (IsCarried()) return;
    auto* Movement = GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    bPendingVanish = false; GorgeFallClock = -1.f; bBodyQuatLive = bLegHeld = bMouthHeld = false;
    Gait = EGait::Astral; AstralPhase = EAstral::Carried; AstralClock = 0; bAstralFaded = false;
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = bSlashHeld = false; RunWeight = 0;
    TalkingTo.Reset(); TalkLine = 0;
    SetClip(EClip::FallFlail, 0, .2f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CARRIED_BEGIN at=%s"), *GetActorLocation().ToString());
}
void AChuckCharacter::SetCarried(const FVector& Centre, const FRotator& Facing)
{
    if (!IsCarried()) return;
    SetActorLocationAndRotation(Centre, Facing, false, nullptr, ETeleportType::TeleportPhysics);
}
void AChuckCharacter::EndCarried()
{
    if (!IsCarried()) return;
    // Gone into the tear: back at the area's start as from an Astral death (the vanish's last moment: the view is dark).
    SetActorRotation(FRotator(0, GetActorRotation().Yaw, 0));
    SetAstralHidden(true);
    AstralPhase = EAstral::Vanishing; AstralClock = 1.44f; bAstralFaded = true;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CARRIED_END at=%s"), *GetActorLocation().ToString());
}
void AChuckCharacter::HoldSlideCamera()
{
    Camera->SetWorldLocationAndRotation(SlideCameraAt, (GetActorLocation() - SlideCameraAt).Rotation());
}
void AChuckCharacter::RestoreSlideCamera()
{
    if (!bSlideCamera) return;
    bSlideCamera = false;
    Camera->SetRelativeLocationAndRotation(SavedCameraRelative, SavedCameraRotation);
}
bool AChuckCharacter::FindPierExit()
{
    // The pier end's outer face, probed from the water, and its top edge
    // measured from the hanging height there.
    FHitResult Face;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckPierExit), false, this);
    const FVector Probe = DockPierExitProbe();
    if (!GetWorld()->LineTraceSingleByChannel(Face, Probe, Probe - FVector(300, 0, 0), ECC_Visibility, Query) || FMath::Abs(Face.ImpactNormal.Z) > .3f) return false;
    const FVector Normal = FVector(Face.ImpactNormal.X, Face.ImpactNormal.Y, 0).GetSafeNormal();
    const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    SetActorLocation(Face.ImpactPoint + Normal * (Radius + .5f) + FVector(0, 0, -Probe.Z - ChuckClipData::HangDrop), false, nullptr, ETeleportType::TeleportPhysics);
    FVector Edge; bool bRoom = false;
    if (!FindLedge(Normal, Face.ImpactPoint, ChuckClipData::HangDrop - 30.f, ChuckClipData::HangDrop + 30.f, Edge, bRoom, false) || !bRoom) return false;
    ExitNormal = Normal; ExitEdge = Edge;
    SetActorLocation(Edge + Normal * (Radius + .5f) - FVector(0, 0, ChuckClipData::HangDrop), false, nullptr, ETeleportType::TeleportPhysics);
    return true;
}
void AChuckCharacter::BeginVanish()
{
    auto* Movement = GetCharacterMovement();
    bPendingVanish = false;
    Gait = EGait::Astral; AstralPhase = EAstral::Vanishing; AstralClock = 0; bAstralFaded = false;
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = bSlashHeld = false; RunWeight = 0;
    // He sinks down into the light: the summon played backward from standing
    // (or, limp in a zombie's hands, he fades from them as he hangs).
    if (!bHeldVanish && !bDowned) SetClip(EClip::Summon, Clips[static_cast<int32>(EClip::Summon)]->GetPlayLength(), .2f);
    const FVector Feet = GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    AAstralSummon::Start(GetWorld(), Feet, false);
}
void AChuckCharacter::UpdateAstral(float DeltaSeconds)
{
    AstralClock += DeltaSeconds;
    const float Length = Clips[static_cast<int32>(EClip::Summon)]->GetPlayLength();
    switch (AstralPhase)
    {
    case EAstral::Vanishing:
        if (bHeldVanish) BaseTime += DeltaSeconds;
        else if (bDowned) {}   // (run through: he lies where he is as the light takes him)
        else BaseTime = FMath::Max(0.f, Length - AstralClock * 2.2f);
        if (AstralClock >= AAstralSummon::VanishPeak && !bAstralHidden) SetAstralHidden(true);
        if (AstralClock >= .8f && !bAstralFaded) { CameraFade(0.f, 1.f, .6f); bAstralFaded = true; }
        if (AstralClock >= 1.45f)
        {
            // Return to this area's entrance, whole again.
            AstralPhase = EAstral::Away; AstralClock = 0;
            bHeldVanish = false; HeldBy.Reset(); HeldLimp = 0; HeldBiteAt = -1; ClearDowned();
            const FVector Return=GetAreaStartLocation();
            ViewYaw = AreaStartYaw(Return);
            SetActorLocationAndRotation(Return, FRotator(0,ViewYaw,0), false, nullptr, ETeleportType::TeleportPhysics);
            LookPitch = SmoothLook = FMath::Min(LookPitch, -5.f); bFollowReady = false;
            PreviousMotionLocation = GetActorLocation();
            Sanity = MaxSanity; BiteImmuneUntil = -1;
        }
        break;
    case EAstral::Away:
        if (AstralClock >= .35f)
        {
            AstralPhase = EAstral::Summoning; AstralClock = 0;
            SetClip(EClip::Summon, 0, 0);
            const FVector Feet = GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
            AAstralSummon::Start(GetWorld(), Feet, true);
            CameraFade(1.f, 0.f, .9f);
        }
        break;
    case EAstral::SlideDown:
    {
        // Gathering speed down the slide; the view fades to black.
        SlideSpeed = FMath::Min(SlideSpeed + 700.f * DeltaSeconds, 950.f);
        SlideS = FMath::Min(SlideS + SlideSpeed * DeltaSeconds, DockSewerSlideLength());
        const FVector On = DockSewerSlidePoint(SlideS) + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 4.f);
        SetActorLocation(FMath::Lerp(SlideFrom, On, FMath::SmoothStep(0.f, .25f, AstralClock)), false, nullptr, ETeleportType::TeleportPhysics);
        SetActorRotation(FRotator(0, DockSewerSlideDirection(SlideS).Rotation().Yaw, 0));
        if (AstralClock >= .5f && !bAstralFaded) { CameraFade(0.f, 1.f, .45f, FLinearColor::Black); bAstralFaded = true; }
        if (AstralClock >= 1.05f)
        {
            // In the dark: come up at the end of the court pier.
            AstralPhase = EAstral::SlideAway; AstralClock = 0;
            RestoreSlideCamera();
            bExitFound = FindPierExit();
            if (!bExitFound) SetActorLocation(DockPierExitProbe() + FVector(-170, 0, 55), false, nullptr, ETeleportType::TeleportPhysics);
            ViewYaw = bExitFound ? (-ExitNormal).Rotation().Yaw : 180.f;
            SetActorRotation(FRotator(0, ViewYaw, 0));
            LookPitch = SmoothLook = FMath::Min(LookPitch, -5.f); bFollowReady = false;
            PreviousMotionLocation = GetActorLocation();
            bSewerRespawn = false;
            MarkDockSewerExited();
            UE_LOG(LogTemp, Display, TEXT("CHUCK_SLIDE_EXIT found=%d edge=%s"), bExitFound, *ExitEdge.ToString());
        }
        break;
    }
    case EAstral::Carried:
    {
        // (2026-12-04: whoever carries him may play its own clip on him and advance it - the river's struggle, a tumble)
        if (Base == EClip::FallFlail)
        {
            const float FlailLength = Clips[static_cast<int32>(EClip::FallFlail)]->GetPlayLength();
            BaseTime = FMath::Fmod(BaseTime + DeltaSeconds, FMath::Max(FlailLength, .1f));
        }
        break;
    }
    case EAstral::SlideAway:
        if (AstralClock >= .35f)
        {
            // Hanging off the pier's end, he pulls himself out as the view returns.
            AstralPhase = EAstral::None;
            CameraFade(1.f, 0.f, .8f, FLinearColor::Black);
            if (bExitFound) { EnterHang(ExitNormal, ExitEdge, true); bAutoClimb = true; }
            else { Gait = EGait::Idle; SetClip(EClip::Idle, 0, .25f); GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
        }
        break;
    case EAstral::Summoning:
        // Hidden until the column peaks, then he's there, curled, and rises.
        if (AstralClock >= AAstralSummon::SummonPeak && bAstralHidden) SetAstralHidden(false);
        BaseTime = FMath::Max(0.f, AstralClock - AAstralSummon::SummonPeak);
        if (BaseTime >= Length)
        {
            AstralPhase = EAstral::None;
            Gait = EGait::Idle; SetClip(EClip::Idle, 0, .25f);
            GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            ++Respawns; ++ADockEnding::Deaths;
        }
        break;
    default:
        break;
    }
}
bool AChuckCharacter::LowTargetInReach() const
{
    const FVector Location = GetActorLocation();
    const float Feet = static_cast<float>(Location.Z) - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Ahead = GetActorForwardVector().GetSafeNormal2D();
    for (const TWeakObjectPtr<AChuckBreakable>& Entry : AChuckBreakable::All())
    {
        const AChuckBreakable* Target = Entry.Get();
        if (!Target || Target->IsBroken()) continue;
        const FVector To = Target->GetActorLocation() - Location;
        const float Reach = static_cast<float>(To.Size2D()) - Target->GetHitRadius();
        const float Bottom = static_cast<float>(Target->GetActorLocation().Z) - (Target->IsCentred() ? Target->GetHitHeight() * .5f : 0.f);
        if (Reach <= SlashReach + 10.f && (FVector::DotProduct(To.GetSafeNormal2D(), Ahead) >= .3f || Reach <= 5.f)
            && Bottom + Target->GetHitHeight() < Feet + 35.f && Bottom > Feet - 20.f)
            return true;
    }
    for (const TWeakObjectPtr<AEnemyRat>& Entry : AEnemyRat::All())
    {
        const AEnemyRat* Rat = Entry.Get();
        if (!Rat || Rat->IsDead()) continue;
        const FVector To = Rat->GetActorLocation() - Location;
        const float Reach = static_cast<float>(To.Size2D()) - AEnemyRat::HitRadius;
        if (Reach <= SlashReach + 10.f && (FVector::DotProduct(To.GetSafeNormal2D(), Ahead) >= .3f || Reach <= 5.f) && FMath::Abs(To.Z) < 45.f) return true;
    }
    for (const TWeakObjectPtr<ACityRaccoon>& Entry : ACityRaccoon::All())
    {
        const ACityRaccoon* Raccoon = Entry.Get();
        if (!Raccoon || Raccoon->IsDead()) continue;
        const FVector To = Raccoon->GetActorLocation() - Location;
        const float Reach = static_cast<float>(To.Size2D()) - ACityRaccoon::HitRadius;
        if (Reach <= SlashReach + 10.f && (FVector::DotProduct(To.GetSafeNormal2D(), Ahead) >= .3f || Reach <= 5.f) && FMath::Abs(To.Z) < 50.f) return true;
    }
    for (const TWeakObjectPtr<ACityAlligator>& Entry : ACityAlligator::All())
    {
        const ACityAlligator* Gator = Entry.Get();
        if (Gator && !Gator->IsDead() && Gator->BodyGap(Location) <= SlashReach + 10.f && FMath::Abs(Gator->GetActorLocation().Z - Location.Z) < 90.f) return true;
    }
    // The temple snakes lie on the floor: the low rake.
    for (const TWeakObjectPtr<ATempleSnake>& Entry : ATempleSnake::All())
        if (ATempleSnake* Snake = Entry.Get())
            if (Snake->Scratch(Location, Ahead, SlashReach + 10.f, FVector::ZeroVector, false)) return true;
    return false;
}
const TCHAR* AChuckCharacter::GetSlashName() const
{
    const EClip Clip = Gait == EGait::Slash ? Base : (LayerTime >= 0 ? LayerClip : EClip::Num);
    return Clip == EClip::SlashRight ? TEXT("SlashRight") : Clip == EClip::SlashLeft ? TEXT("SlashLeft")
        : Clip == EClip::SlashLowRight ? TEXT("SlashLowRight") : Clip == EClip::SlashLowLeft ? TEXT("SlashLowLeft") : TEXT("");
}
void AChuckCharacter::UpdateSlashLayer(float DeltaSeconds)
{
    if (FadingLayerTime >= 0)
    {
        FadingLayerTime += DeltaSeconds;
        FadingLayerWeight = FMath::Max(0.f, FadingLayerWeight - DeltaSeconds / .08f);
        if (FadingLayerWeight <= 0) FadingLayerTime = -1;
    }
    if (LayerTime < 0) return;
    LayerTime += DeltaSeconds;
    const float LayerLength = Clips[static_cast<int32>(LayerClip)]->GetPlayLength();
    if ((bSlashQueued || bSlashHeld) && LayerTime >= SlashChainAt)
    {
        // Chain: the finished paw fades out under the next one.
        FadingLayerClip = LayerClip; FadingLayerTime = LayerTime; FadingLayerWeight = LayerWeightAt(LayerTime, LayerLength);
        LayerClip = PickPaw(false, LayerClip);
        LayerTime = 0; bSlashQueued = false;
    }
    else if (LayerTime >= LayerLength) { LayerTime = -1; bSlashQueued = false; }
}
bool AChuckCharacter::CanDodgeNow() const
{
    return !IsAstral() && !IsTalking() && !IsDodging() && !IsHelpless() && !IsRiding() && !GetCharacterMovement()->IsFalling()
        && Gait != EGait::Hang && Gait != EGait::Swing && Gait != EGait::SwingLeap && Gait != EGait::WallRun && Gait != EGait::Climb
        && Gait != EGait::WallSide && Gait != EGait::Ladder && Gait != EGait::Vault && Gait != EGait::Crawl;
}
void AChuckCharacter::RunOn()
{
    const FVector Dir = StickWorld().GetSafeNormal2D();
    if (StrafeHeld() || Dir.IsNearlyZero()) { FinishDodge(); return; }
    auto* Movement = GetCharacterMovement();
    const float Pace = bRunHeld ? RunSpeed : WalkSpeed;
    Movement->Velocity = FVector(Dir.X * Pace, Dir.Y * Pace, Movement->Velocity.Z);
    Gait = EGait::Loop; WalkPhase = 0; SetClip(EClip::WalkLoop, 0, .12f);
    RunWeight = RunBlendAt(Pace);
}
void AChuckCharacter::FinishDodge()
{
    // Back to the aplomb stance the clips end on; saunter on if the stick is held.
    if (StrafeHeld() && FVector2D(SideInput(), InputForward).SizeSquared() > .04f) { Gait = EGait::Strafe; StrafePhase = 0; SetClip(EClip::StrafeLeft, 0, .15f); }
    else if (FVector2D(InputRight, InputForward).SizeSquared() > .04f) { Gait = EGait::Start; StartDistance = 0; SetClip(EClip::WalkStart, 0, .15f); }
    else { Gait = EGait::Idle; SetClip(EClip::Idle, 0, .2f); }
}

void AChuckCharacter::UpdateMotion(float DeltaSeconds)
{
    auto* Anim = GetChuckAnim();
    if (!Anim || Clips.Contains(nullptr)) return;
    auto* Movement = GetCharacterMovement();
    const bool bAirborne = Movement->IsFalling();
    const float Speed = GetVelocity().Size2D();
    const bool bInput = Movement->GetCurrentAcceleration().SizeSquared2D() > 1.f;
    FVector Location = GetActorLocation();
    // (2026-12-25) Ground that moves under him (the desert's pieces adrift, tagged "Drift") carries him: not a stride of his.
    {
        // (2026-12-27: a turn on the spot, or anything else done standing, takes him off his movement and its floor; the piece slid out from under him)
        const UPrimitiveComponent* Last_ = Movement->MovementMode == MOVE_None && Gait != EGait::Held && Gait != EGait::Thrown ? DriftUnder.Get() : nullptr;
        const bool bRooted = Last_ && FMath::Abs(Location.Z - Last_->Bounds.Origin.Z) < 160.f && FVector::Dist2D(Location, Last_->Bounds.Origin) < Last_->Bounds.SphereRadius;
        const UPrimitiveComponent* Under = bAirborne ? nullptr : bRooted ? Last_ : Movement->CurrentFloor.HitResult.GetComponent();
        if (Under && !Under->ComponentHasTag(TEXT("Drift"))) Under = nullptr;
        if (Under && DriftUnder.Get() == Under) { const FVector Went = Under->GetComponentLocation() - DriftWas; if (bRooted) { AddActorWorldOffset(Went); Location = GetActorLocation(); } Anim->Params.Carried += Went; PreviousMotionLocation += Went; }
        DriftUnder = Under; if (Under) DriftWas = Under->GetComponentLocation();
    }
    float Travel = FVector::Dist2D(Location, PreviousMotionLocation);
    if (Travel > 50.f) Travel = 0; // teleport or reset
    PreviousMotionLocation = Location;
    StateTime += DeltaSeconds;
    FadeWeight = FMath::Max(0.f, FadeWeight - FadeRate * DeltaSeconds);
    // A dodge pressed a moment too soon goes off now (the stick as it is now, if pushed).
    if (GetWorld()->GetTimeSeconds() - DodgeBufferedAt < DodgeBuffer && CanDodgeNow())
    {
        const FVector2D Now(SideInput(), InputForward);
        ++BufferedDodges;
        DodgeToward(Now.SizeSquared() > .04f ? Now : DodgeBufferedStick);
    }
    if (JumpMountUntil > 0.f && TryJumpMount()) return;
    const EGait GaitBefore = Gait;
    bBodyPitchLive = false;
    // Never left inside anything on his feet (the robot playtester, 2026-11-14): half a second inside solid and he is
    // moved to the nearest clear spot, wherever the cause (a placed move's unswept end, a crouch that can't stand).
    if (Movement->MovementMode == MOVE_Walking && (Gait == EGait::Idle || Gait == EGait::Start || Gait == EGait::Loop || Gait == EGait::Stop
        || Gait == EGait::Turn || Gait == EGait::Land || Gait == EGait::Strafe || Gait == EGait::Crawl)
        && GetWorld()->EncroachingBlockingGeometry(this, Location, GetActorRotation()))
    {
        InsideClock += DeltaSeconds;
        FVector Spot = Location;
        if (InsideClock >= .5f && GetWorld()->FindTeleportSpot(this, Spot, GetActorRotation()))
        {
            UE_LOG(LogTemp, Display, TEXT("CHUCK_UNSTUCK from=%s to=%s gait=%s"), *Location.ToString(), *Spot.ToString(), GetGaitName());
            SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
            InsideClock = 0;
        }
    }
    else InsideClock = 0;
    // Into a crawl space on the ground (2026-10-26, the temple rubble's crevice): down on all fours.
    const bool bInCrawlSpace = InCrawlSpace(GetWorld(), Location);
    if (bInCrawlSpace && !bAirborne && (Gait == EGait::Idle || Gait == EGait::Start || Gait == EGait::Loop || Gait == EGait::Stop || Gait == EGait::Strafe || Gait == EGait::Land || Gait == EGait::Turn)) EnterCrawl();
    const bool bStrafe = StrafeHeld();
    if (!OwnsCapsule()) Movement->MaxWalkSpeed = IsSprinting() ? SprintSpeed : bStrafe ? (bRunHeld ? StrafeRunSpeed : StrafeSpeed) : (bRunHeld ? RunSpeed : WalkSpeed);
    // The Feywild's pollen (2026-11-21): half speed while on the ground in a bed, at once and only while there.
    if (!OwnsCapsule() && Movement->IsMovingOnGround()) Movement->MaxWalkSpeed *= FeyGroundSpeedScale(Location);
    // The city sewer's toxic sludge (2026-12-10, CITY.md S3): the same slowing, while he stands in it.
    if (!OwnsCapsule() && Movement->IsMovingOnGround()) Movement->MaxWalkSpeed *= CityGroundSpeedScale(Location, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    Movement->MaxAcceleration = IsSprinting() ? SprintAcceleration : 550.f;
    // Strafing: the facing is held down the camera (Counter-Strike style)
    // instead of turning toward the movement.
    const bool bHoldFacing = bStrafe && !OwnsCapsule() && Gait != EGait::Turn;
    Movement->bOrientRotationToMovement = !bHoldFacing && GetWorld()->GetTimeSeconds() >= ImpactAt + .22f;
    if (bHoldFacing) SetActorRotation(FRotator(0, FMath::FixedTurn(static_cast<float>(GetActorRotation().Yaw), ViewYaw, 720.f * DeltaSeconds), 0));
    if (bStrafe && bInput && !bAirborne && (Gait == EGait::Idle || Gait == EGait::Start || Gait == EGait::Loop || Gait == EGait::Stop || Gait == EGait::Land))
    {
        Gait = EGait::Strafe; StrafePhase = 0; WalkPhase = 0;
    }
    UpdateSlashLayer(DeltaSeconds);
    if (SlashHitAt >= 0 && GetWorld()->GetTimeSeconds() >= SlashHitAt) { SlashHitAt = -1; SlashHit(); }
    const float Length = Clips[static_cast<int32>(Base)]->GetPlayLength();

    // Distance-matched gait: start, walk and stop clips advance by travelled
    // distance, so the clip's stance paw moves exactly with the ground.
    // Walking into a knee-high ledge: mantle onto it.
    const bool bGroundGait = !bAirborne && (Gait == EGait::Idle || Gait == EGait::Start || Gait == EGait::Loop || Gait == EGait::Stop || Gait == EGait::Strafe || Gait == EGait::Turn || Gait == EGait::Land);
    if (bGroundGait && TryMountLadder()) {}
    else if (bInput && !bAirborne && (Gait == EGait::Idle || Gait == EGait::Start || Gait == EGait::Loop || Gait == EGait::Stop || Gait == EGait::Strafe)) TryMantle();
    if (bPendingVanish && GetWorld()->GetTimeSeconds() >= PendingVanishAt && (Movement->IsMovingOnGround() || GetWorld()->GetTimeSeconds() >= PendingVanishAt + .8f)) BeginVanish();
    // The water slide at the sewer's end takes him once he's in its mouth.
    if (!IsAstral() && Gait != EGait::Hang && Gait != EGait::Climb && GetActorLocation().Z < -700.f)
    {
        const float Into = DockSewerSlideEntry(GetActorLocation());
        if (Into > 35.f) BeginSlide(Into);
    }
    if (Gait == EGait::Held) UpdateHeld(DeltaSeconds);
    else if (Gait == EGait::Thrown) UpdateThrown(DeltaSeconds);
    else if (Gait == EGait::Astral) UpdateAstral(DeltaSeconds);
    else if (Gait == EGait::Vault)
    {
        // Forward evenly, up onto a plateau clear of the top while he's over
        // it, down beyond; the clip runs with the progress. Then he runs on
        // (or drops on down, if the far side is lower).
        VaultClock += DeltaSeconds;
        const float U = FMath::Min(1.f, VaultClock / VaultTime);
        BaseTime = U * Clips[static_cast<int32>(EClip::SpeedVault)]->GetPlayLength();
        const float Plateau = FMath::SmoothStep(0.f, VaultIn, U) * (1.f - FMath::SmoothStep(VaultOut, 1.f, U));
        const float Up = FMath::Max(VaultRise * Plateau, VaultLift * FMath::SmoothStep(VaultIn, 1.f, U));
        SetActorLocation(VaultStart + VaultDir * (VaultTotal * U) + FVector(0, 0, Up), false, nullptr, ETeleportType::TeleportPhysics);
        Movement->Velocity = VaultDir * VaultSpeed;
        if (U >= 1.f)
        {
            Movement->SetMovementMode(MOVE_Falling);
            Movement->Velocity = VaultDir * VaultSpeed;
            Gait = EGait::Air; bRunJump = true;
            PreviousMotionLocation = GetActorLocation();
        }
    }
    else if (Gait == EGait::Ladder && GetChuckClimbables().IsValidIndex(LadderIndex))
    {
        // Up toward it, down away from it, the climb clip stepping with the
        // height covered; out over the top with the pull-up, off at the foot.
        // Across a net (the ratlines) with the stick sideways, within its reach at that height; on a slanted one he
        // follows its line, leaning with it; on the shrouds he turns round going over the rail.
        const FChuckClimbable& C = GetChuckClimbables()[LadderIndex];
        const float Bottom = LadderBottomOf(C), Top = LadderTopOf(C);
        const FVector Side = FVector::CrossProduct(FVector::UpVector, C.Out);   // his right, facing it
        LadderClock += DeltaSeconds;
        const FVector Stick = StickWorld();
        const FVector Facing = ChuckClimbFacing(C, static_cast<float>(Location.Z));
        // Stick up climbs up and stick down climbs down, whichever way the camera looks (user 2026-11-12: going down,
        // the key to press changed with the camera; was the stick's world direction toward the ladder). The way he got on
        // holds while the stick stays held that way (EnterLadder): walked onto it from the top holding on toward it, he
        // keeps going down until the stick is let go or turned.
        (void)Facing;
        float Want = InputForward;
        if (LadderLatchSign != 0)
        {
            if (Stick.Size2D() < .3f || FVector::DotProduct(Stick.GetSafeNormal2D(), LadderLatchDir) < .5f) LadderLatchSign = 0;
            else Want = LadderLatchSign * static_cast<float>(Stick.Size2D());
        }
        const float Climb = FMath::Abs(Want) > .3f ? FMath::Clamp(Want * 1.3f, -1.f, 1.f) : 0.f;
        const float Z = FMath::Clamp(static_cast<float>(Location.Z) + Climb * LadderSpeed * DeltaSeconds, Bottom, Top);
        const float Reach = ChuckClimbSideTravel(C, Z, Bottom, Top);
        const float Across = static_cast<float>(FVector::DotProduct(Stick, Side));
        const float SideBefore = LadderSide;
        if (Reach > 0.f && FMath::Abs(Across) > .3f) LadderSide += FMath::Clamp(Across * 1.3f, -1.f, 1.f) * LadderSideSpeed * DeltaSeconds;
        LadderSide = FMath::Clamp(LadderSide, -Reach, Reach);
        const float Settle = FMath::SmoothStep(0.f, .15f, LadderClock);
        const FVector Point = ChuckClimbPoint(C, Z) + Side * LadderSide;
        const FVector At(FMath::Lerp(LadderFrom.X, Point.X, Settle), FMath::Lerp(LadderFrom.Y, Point.Y, Settle), Z);
        // The climb clip steps with the height covered, or with the way across (forward; backward climbing down).
        const float Rise = Z - static_cast<float>(Location.Z), Moved = FMath::Abs(LadderSide - SideBefore);
        LadderPhase += (FMath::Abs(Rise) >= Moved ? Rise : (Rise < -.01f ? -Moved : Moved)) / LadderStride;
        BaseTime = FMath::Frac(LadderPhase) * Period(EClip::WallRun);
        SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
        if (!C.Approach.IsNearlyZero()) SetActorRotation(ChuckClimbFacing(C, Z).Rotation());
        Movement->Velocity = FVector::ZeroVector;
        if (Climb > 0.f && Z >= Top - .5f && C.bTopOut) { LadderCooldownUntil = GetWorld()->GetTimeSeconds() + .6f; StartClimb(false, C.Out, C.Lip + Side * LadderSide); }
        // At the top of a climb with no lip, still climbing: he reaches up for a yard or ring over him (the topmast
        // shrouds' end under the topsail yard, 2026-11-05).
        else if (Climb > 0.f && Z >= Top - .5f && !C.bTopOut && LadderClock > .3f)
        {
            const int32 Was = LadderIndex;
            const FRotator WasFacing = GetActorRotation();
            SetActorRotation(C.Out.Rotation());   // (he swings out along it, away from the net)
            if (!TrySwingCatch()) SetActorRotation(WasFacing);
            else { LadderCooldownUntil = GetWorld()->GetTimeSeconds() + .6f; if (LadderIndex == Was) LadderIndex = -1; }
        }
        else if (Climb < 0.f && Z <= Bottom + .5f)
        {
            Movement->SetMovementMode(MOVE_Walking);
            if (!C.Approach.IsNearlyZero()) { LadderNoRemount = LadderIndex; LadderNoRemountDir = Stick.GetSafeNormal2D(); }
            Gait = EGait::Idle; LadderIndex = -1;
            LadderCooldownUntil = GetWorld()->GetTimeSeconds() + .6f;
            SetClip(EClip::Idle, 0, .2f);
            PreviousMotionLocation = GetActorLocation();
        }
    }
    else if (Gait == EGait::Swing && GetChuckSwingGrips().IsValidIndex(SwingGrip))
    {
        // A pendulum from the ring (his gravity, the clip's arm length), drawn
        // onto from wherever he caught it; the stick along it pumps the swing
        // and it settles if left alone. The clip is posed by the angle; the
        // whole body pitches about the grip with it.
        SwingClock += DeltaSeconds;
        const FVector Grip = SwingHold;
        const float L = SwingLength();
        float Push = static_cast<float>(FVector::DotProduct(StickWorld(), SwingDir));
        if (bTestSwingPump) Push = SwingRate >= 0.f ? 1.f : -1.f;   // (in time, as a player pumps)
        float Accel = -SwingGravity / L * FMath::Sin(SwingAngle) - SwingDamping * SwingRate;
        // The pump (2026-11-01): the legs driven the way the stick holds,
        // through the bottom of the swing (a kip). It adds to the swing only in
        // time with it; held one way it gains on one stroke what it takes on
        // the other, so swinging back and then forward is what builds it. From a
        // still hang a push starts it.
        const float SwingDeg = FMath::Abs(FMath::RadiansToDegrees(SwingAngle));
        // (Forward, the way he faces, after a good back swing: a harder beat, over a wider arc.)
        const float BackDrive = Push > 0.f && SwingRate > 0.f ? FMath::Clamp((SwingBackAmp - SwingBeatBackFrom) / (SwingBeatBackFull - SwingBeatBackFrom), 0.f, 1.f) : 0.f;
        // (Under boards - the bridge - a little less, over a narrower arc: higher, his head would rise between them.)
        const bool bUnderBoards = GetChuckSwingGrips()[SwingGrip].Depth > 0.f;
        const float WindowDeg = FMath::Lerp(30.f, bUnderBoards ? 35.f : SwingForwardWindow, BackDrive);
        if (FMath::Abs(Push) > .3f && SwingDeg < WindowDeg)
        {
            const float Window = FMath::Square(FMath::Cos(SwingDeg / WindowDeg * HALF_PI));
            const float Beat = 1.f + SwingForwardBeat * (bUnderBoards ? .8f : 1.f) * BackDrive;
            // (A small swing, or none: the push is a lean, the legs drawn that
            // way - held back from a still hang he swings back about 20 degrees
            // and hangs back there; turned forward at the top, he goes. 11-02:
            // before, only a 6-degree kick, and held back he barely moved.)
            const float AmpCos = FMath::Cos(SwingAngle) - SwingRate * SwingRate * L / (2.f * SwingGravity);
            Accel += AmpCos > FMath::Cos(FMath::DegreesToRadians(12.f)) ? SwingPumpGain * .75f * Push : SwingPumpGain * Beat * Push * Window * FMath::Min(1.f, FMath::Abs(SwingRate) / .6f);
        }
        const float RateBefore = SwingRate;
        SwingRate += Accel * DeltaSeconds;
        SwingAngle += SwingRate * DeltaSeconds;
        // Where the swing turns: the back swing's height (for the forward beat), the forward swing topping out.
        if (RateBefore < 0.f && SwingRate >= 0.f && SwingAngle < 0.f) { SwingBackAmp = FMath::RadiansToDegrees(-SwingAngle); SwingTurnedAt = GetWorld()->GetTimeSeconds(); SwingTurnSign = -1.f; }
        else if (RateBefore > 0.f && SwingRate <= 0.f && SwingAngle > 0.f) { SwingBackAmp = 0.f; SwingTurnedAt = GetWorld()->GetTimeSeconds(); SwingTurnSign = 1.f; }
        const float Limit = GetChuckSwingGrips()[SwingGrip].Depth > 0.f ? (SwingAngle < 0.f ? SwingDeckLimitBack : SwingDeckLimit) : SwingAngleLimit;   // (as high as his arms, or the boards, let him swing)
        if (FMath::Abs(SwingAngle) > Limit) { SwingAngle = FMath::Sign(SwingAngle) * Limit; if (SwingRate * SwingAngle > 0.f) SwingRate = 0.f; }
        const float Turn = FMath::SmoothStep(0.f, .2f, SwingClock);
        SetActorRotation(FRotator(0, SwingYawFrom + FMath::FindDeltaAngleDegrees(SwingYawFrom, SwingDir.Rotation().Yaw) * Turn, 0));
        const float Body = SwingRestTilt() + FMath::RadiansToDegrees(SwingAngle);
        constexpr float CatchRunOn = .04f;   // s: the flight's speed dying into the arms at a leap's catch
        const FVector RunOn = SwingFromVel * (CatchRunOn * (1.f - FMath::Exp(-SwingClock / CatchRunOn)));
        SetActorLocation(FMath::Lerp(SwingFrom + RunOn, SwingCentre(Grip, Body), FMath::SmoothStep(0.f, SwingBlendTime, SwingClock)), false, nullptr, ETeleportType::TeleportPhysics);
        Movement->Velocity = FVector::ZeroVector;
        BodyPitch = Body; BodyPitchAxis = FVector::CrossProduct(GetActorForwardVector().GetSafeNormal2D(), FVector::UpVector).GetSafeNormal(); bBodyPitchLive = true;
        BaseTime = (FMath::Clamp(FMath::RadiansToDegrees(SwingAngle) / ChuckClipData::SwingMaxAngle, -1.f, 1.f) + 1.f) * .5f * Length;
        if (bSwingJumpQueued && SwingClock >= .1f) { bSwingJumpQueued = false; SwingJump(); }
    }
    else if (Gait == EGait::SwingLeap && GetChuckSwingGrips().IsValidIndex(SwingTarget))
    {
        // Ring to ring: his paws follow a real flight's arc from one to the
        // other; the body swings from its release through to hanging behind
        // the next ring (the clip's own release and catch angles), turning onto
        // the new ring's line, and the catch carries on into the swing.
        SwingLeapClock += DeltaSeconds;
        const float T = FMath::Min(SwingLeapClock, SwingLeapTime);
        const float U = T / SwingLeapTime;
        // The flight's velocity now (SwingLeapAt's derivative).
        const FVector FlightVel = (T < SwingLeapRamp ? SwingLeapVs + (SwingLeapV0 - SwingLeapVs) * (T / SwingLeapRamp) : SwingLeapV0) - FVector(0, 0, SwingGravity * T);
        // The body carries on turning the way the swing turned it, easing off
        // (the legs thrown through), then hangs down behind the next grip for
        // the catch.
        constexpr float SpinEase = .1f;
        const TArray<FChuckSwingGrip>& LeapGrips = GetChuckSwingGrips();
        const bool bUnderDeck = LeapGrips[SwingTarget].Depth > 0.f || (LeapGrips.IsValidIndex(SwingLeft) && LeapGrips[SwingLeft].Depth > 0.f);
        const float Carry = FMath::Clamp(FMath::RadiansToDegrees(SwingLeapFromAngle) + SwingLeapSpin * SpinEase * (1.f - FMath::Exp(-T / SpinEase)), -40.f, bUnderDeck ? FMath::Max(30.f, FMath::RadiansToDegrees(SwingLeapFromAngle)) : 60.f);   // (laid back further under the boards, his head would rise between them)
        const float Swing = FMath::Lerp(Carry, SwingCatchDeg, FMath::SmoothStep(.35f, 1.f, U));
        SetActorRotation(FRotator(0, SwingYawFrom + FMath::FindDeltaAngleDegrees(SwingYawFrom, SwingLeapYaw) * FMath::SmoothStep(0.f, .6f, U), 0));
        const float Body = SwingRestTilt() + Swing;
        // (2026-11-29) A leap already known to fall short is flown with a sweep: under low grips (the Feywild's roots, a metre
        // up) its arc dips into the ground, and teleported it went through the floor. Meeting the ground, it ends there.
        FHitResult LeapHit;
        SetActorLocation(SwingLeapAt(T), bSwingLeapShort, bSwingLeapShort ? &LeapHit : nullptr, ETeleportType::TeleportPhysics);
        const bool bLeapGrounded = bSwingLeapShort && LeapHit.bBlockingHit && LeapHit.ImpactNormal.Z > .5f;
        Movement->Velocity = FVector::ZeroVector;
        BodyPitch = Body; BodyPitchAxis = FVector::CrossProduct(GetActorForwardVector().GetSafeNormal2D(), FVector::UpVector).GetSafeNormal(); bBodyPitchLive = true;
        BaseTime = U * Length;
        if ((U >= 1.f || bLeapGrounded) && bSwingLeapShort)
        {
            // Short of it: his paws close on nothing and he drops, still carrying on.
            bSwingLeapShort = false; SwingTarget = -1; bBodyPitchLive = false;
            Movement->SetMovementMode(MOVE_Falling);
            Movement->Velocity = FlightVel;
            Gait = EGait::Air;
            SetClip(EClip::JumpLoop, 0, .15f);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_SWING_MISS at=%s"), *GetActorLocation().ToString());
        }
        else if (U >= 1.f) { SwingFromVel = FlightVel; EnterSwing(SwingTarget, true); }
    }
    else if (Gait == EGait::Swing || Gait == EGait::SwingLeap) LeaveSwing(FVector::ZeroVector, false);   // (the grips went away: a world reset)
    else if (Gait == EGait::WallSide)
    {
        // Along the wall on a low arc, following its surface (re-found every
        // frame, so a curving tunnel wall carries him round); the stride runs
        // with the ground covered. Off when the arc's done, the wall ends,
        // something's in the way or the floor comes up under him.
        WallSideClock += DeltaSeconds;
        const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
        FVector N, P;
        bool bWall = false;
        for (const float Height : { 5.f, -15.f, 25.f })
            if (ProbeSideWall(Location + FVector(0, 0, Height), -WallNormal, Radius + 25.f + WallSideGap, N, P)) { bWall = true; break; }
        if (bWall)
        {
            WallNormal = N;
            WallSideGap = FMath::Max(0.f, static_cast<float>(FVector::DotProduct(Location - P, N)) - Radius - 1.f);
        }
        WallSideAlong = (WallSideAlong - WallNormal * FVector::DotProduct(WallSideAlong, WallNormal)).GetSafeNormal2D();
        const bool bLocked = IsStaminaLocked();
        const float Up = WallSideUp - (bLocked ? LockedWallSideGravity : WallSideGravity) * WallSideClock;
        const float Moved = Travel;
        WallSideTravel += Moved;
        WallSideRise = FMath::Max(WallSideRise, static_cast<float>(Location.Z) - WallSideStartZ);
        WalkPhase = FMath::Frac(WalkPhase + Moved / RunStride);
        BaseTime = WalkPhase * WalkPeriod;
        RunWeight = 1.f;
        // Turned along the wall over a few frames (an angled approach turns him up to WallSideAngle).
        SetActorRotation(FMath::RInterpTo(GetActorRotation(), WallSideAlong.Rotation(), DeltaSeconds, 16.f));
        FHitResult Floor;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckSideFloor), false, this);
        const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const bool bFloor = Up < 0.f && GetWorld()->LineTraceSingleByChannel(Floor, Location, Location - FVector(0, 0, Half + 4.f), ECC_Visibility, Query);
        // (Not on a hitch: a long frame's travel reads as a teleport and is dropped, which looked like a stall.)
        const bool bStalled = WallSideClock > .15f && DeltaSeconds < .1f && Moved < WallSideSpeed * DeltaSeconds * .3f;
        if (!bWall || WallSideClock >= (bLocked ? LockedWallSideTime : WallSideTime) || bFloor || bStalled) LeaveWallSide();
        else Movement->Velocity = WallSideAlong * WallSideSpeed + FVector(0, 0, Up) - WallNormal * (40.f + FMath::Min(WallSideGap * 12.f, 500.f));
    }
    else if (Gait == EGait::WallRun)
    {
        // Three steps up: rise speed falls linearly to zero over WallRunTime
        // (WallRunRise in all); the step cycle follows the height gained.
        WallRunClock += DeltaSeconds;
        const float Rise = static_cast<float>(Location.Z) - WallPrevZ;
        WallPrevZ = static_cast<float>(Location.Z);
        const float PrevPhase = WallPhase;
        // (Across the wall as well: the steps follow the way covered either way.)
        const float AcrossMoved = static_cast<float>(FVector::DotProduct(Movement->Velocity, FRotationMatrix((-WallNormal).Rotation()).GetUnitAxis(EAxis::Y))) * DeltaSeconds;
        WallPhase = FMath::Frac(WallPhase + (FMath::Max(0.f, Rise) + FMath::Abs(AcrossMoved)) / WallRunStride);
        BaseTime = WallPhase * Period(EClip::WallRun);
        // A scrabble of claws at each paw contact (two per cycle); the golden
        // leaf's long climbs are no longer silent.
        if ((PrevPhase < .5f) != (WallPhase < .5f)) PlaySfx(ClimbSounds, ESfx::Climb, ClimbVolume * FMath::FRandRange(.8f, 1.f));
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckWallHold), false, this);
        const FVector Chest = Location + FVector(0, 0, 15);
        bool bWall = GetWorld()->LineTraceSingleByChannel(Hit, Chest, Chest - WallNormal * (GetCapsuleComponent()->GetScaledCapsuleRadius() + (IsStaminaLocked() ? 100.f : 8.f)), ECC_Visibility, Query);
        if (IsStaminaLocked())
        {
            // Following a curved face on the long climb: square to the nearest point of it, found by a small fan of lines
            // round the last normal (2026-11-08: the ship's topmasts). The line's own hit normal is not used: on a thin pole
            // a line along the last normal lands off to one side, and the normal there points further round each frame
            // until the line misses the pole.
            const FVector Ahead = -WallNormal;
            float Best = 1e9f;
            for (const float Deg : {0.f, -8.f, 8.f, -16.f, 16.f, -30.f, 30.f})
            {
                FHitResult Ray;
                const FVector Dir = Ahead.RotateAngleAxis(Deg, FVector::UpVector);
                if (!GetWorld()->LineTraceSingleByChannel(Ray, Chest, Chest + Dir * (GetCapsuleComponent()->GetScaledCapsuleRadius() + 100.f), ECC_Visibility, Query)
                    || FMath::Abs(Ray.ImpactNormal.Z) > .9f) continue;
                const float D = static_cast<float>(FVector::Dist2D(Chest, Ray.ImpactPoint));
                if (D < Best - .05f) { Best = D; Hit = Ray; }
            }
            if (Best < 1e8f) { bWall = true; WallNormal = FVector(Chest.X - Hit.ImpactPoint.X, Chest.Y - Hit.ImpactPoint.Y, 0).GetSafeNormal(); }
        }
        const bool bLetGo = !bWallAuto && FVector::DotProduct(StickWorld(), -WallNormal) < -.3f;
        FVector Edge; bool bRoom = false;
        const FVector Face = Location - WallNormal * (GetCapsuleComponent()->GetScaledCapsuleRadius() + .5f);
        if (TrySwingCatch()) {}   // a lantern's ring beside him on the way up
        else if (!bLetGo && FindLedge(WallNormal, Face, 5.f, 45.f, Edge, bRoom) && HangFits(WallNormal, Edge)) EnterHang(WallNormal, Edge, bRoom);
        else if (!bLetGo && TryGrabEdge(-WallNormal)) {}   // an eave over his head
        else if ((WallRunClock >= WallRunTime && !IsStaminaLocked()) || !bWall || bLetGo) LeaveWall();
        else
        {
            // Locked stamina: past the three steps he keeps climbing, steadily.
            float Up = 2.f * WallRunRise / WallRunTime * FMath::Max(0.f, 1.f - WallRunClock / WallRunTime);
            if (IsStaminaLocked()) Up = FMath::Max(Up, LockedWallRunSpeed);
            const float Inward = IsStaminaLocked() ? FMath::Clamp(30.f + 12.f * (static_cast<float>(FVector::DotProduct(Chest-Hit.ImpactPoint,WallNormal)) - GetCapsuleComponent()->GetScaledCapsuleRadius() - .5f),30.f,240.f) : 30.f;
            // Across the wall (user 2026-11-05): the stick sideways carries him along it as he climbs (round a trunk on
            // the golden leaf; held only across, the long climb mostly stops going up). Not in a wall jump's own run.
            const FVector Along = FRotationMatrix((-WallNormal).Rotation()).GetUnitAxis(EAxis::Y);
            const float Across = bWallAuto ? 0.f : static_cast<float>(FVector::DotProduct(StickWorld(), Along));
            const float Toward = static_cast<float>(FVector::DotProduct(StickWorld(), -WallNormal));
            // (Only a push clearly across, 40 degrees or more off the wall: a stick held a little off square to a
            // curved trunk must not drift him round it.)
            const float Sideways = FMath::Abs(Across) > .45f && FMath::Abs(Across) > .8f * Toward ? FMath::Clamp(Across * 1.3f, -1.f, 1.f) * LadderSideSpeed : 0.f;
            if (IsStaminaLocked() && FMath::Abs(Across) > .7f && Toward < .35f) Up *= LockedSideRise;
            Movement->Velocity = FVector(0, 0, Up) - WallNormal * Inward + Along * Sideways;
            if (Sideways != 0.f)
            {
                // Round a curved face: keep square to it.
                if (bWall && FMath::Abs(Hit.ImpactNormal.Z) < .5f) WallNormal = FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0).GetSafeNormal();
                SetActorRotation(FMath::RInterpTo(GetActorRotation(), (-WallNormal).Rotation(), DeltaSeconds, 10.f));
            }
        }
    }
    else if (Gait == EGait::Hang)
    {
        // Snap in over 0.12 s, then hold. Toward the wall (held PullUpHold)
        // climbs up; away lets go.
        HangClock += DeltaSeconds;
        BaseTime += DeltaSeconds;
        const FVector Hold = HangHoldAt(HangEdge);
        const float Snap = FMath::SmoothStep(0.f, HangSnapTime, HangClock);
        SetActorLocation(FMath::Lerp(HangFrom, Hold, Snap), false, nullptr, ETeleportType::TeleportPhysics);
        const float WallYaw = (-HangNormal).Rotation().Yaw;
        SetActorRotation(FRotator(0, HangYawFrom + FMath::FindDeltaAngleDegrees(HangYawFrom, WallYaw) * Snap, 0));
        Movement->Velocity = FVector::ZeroVector;
        const FVector2D Raw(SideInput(), InputForward);
        if (bHangNeedsRelease && Raw.SizeSquared() < .04f) bHangNeedsRelease = false;
        if (bCornerCarry && (Raw.SizeSquared() < .04f || FVector2D::DotProduct(Raw.GetSafeNormal(), CornerCarryStick) < .7f)) bCornerCarry = false;
        const FVector Along = FRotationMatrix((-HangNormal).Rotation()).GetUnitAxis(EAxis::Y);  // his right, along the wall
        const float Toward = (bCornerCarry || bHangNeedsRelease || bAutoClimb) ? 0.f : FVector::DotProduct(StickWorld(), -HangNormal);
        const float Side = (bHangNeedsRelease || bAutoClimb) ? 0.f : bCornerCarry ? CornerCarrySide * FMath::Min(1.f, Raw.Size()) : FVector::DotProduct(StickWorld(), Along);
        float Moved = 0;
        if (HangClock >= HangSnapTime && FMath::Abs(Side) > .4f && FMath::Abs(Side) > Toward)
        {
            // Shimmy: the edge must carry on under both hands (the lead hand
            // 10 cm ahead) at about the same height, and nothing may block him.
            const float Direction = FMath::Sign(Side);
            const FVector Next = HangEdge + Along * Direction * ShimmySpeed * FMath::Min(1.f, FMath::Abs(Side)) * DeltaSeconds;
            FVector Edge, AheadEdge; bool bRoom = false, bAheadRoom = false;
            const bool bLedge = FindLedge(HangNormal, Next, HangDrop - 8.f, HangDrop + 8.f, Edge, bRoom)
                && FindLedge(HangNormal, Next + Along * Direction * 10.f, HangDrop - 8.f, HangDrop + 8.f, AheadEdge, bAheadRoom);
            const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
            const FVector From = HangHoldAt(HangEdge);
            const FVector To = HangHoldAt(Edge);
            FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckShimmy), false, this);
            const bool bBlocked = GetWorld()->SweepTestByChannel(From, To, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius - 1.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 1.f), Query);
            if ((!bLedge || bBlocked) && TryHangCorner(Along * Direction, Direction)) {}
            else if (bLedge && !bBlocked)
            {
                Moved = static_cast<float>(FVector::Dist(HangEdge, Edge));
                HangEdge = Edge; bHangRoom = bRoom; HangFrom = To;
                SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics);
                const EClip Shimmy = Direction > 0 ? EClip::ShimmyRight : EClip::ShimmyLeft;
                ShimmyPhase = FMath::Frac(ShimmyPhase + Moved / ShimmyStride);
                if (Base != Shimmy) SetClip(Shimmy, ShimmyPhase * Period(Shimmy), .1f);
                BaseTime = ShimmyPhase * Period(Shimmy);
            }
        }
        if (Moved <= 0 && (Base == EClip::ShimmyLeft || Base == EClip::ShimmyRight)) SetClip(EClip::Hang, 0, .15f);
        // Up: the stick anywhere toward the wall (within about 70 degrees), held briefly.
        HangHold = Toward > .35f ? HangHold + DeltaSeconds : 0.f;
        if (bAutoClimb && HangClock >= .7f) { bAutoClimb = false; StartClimb(false, HangNormal, HangEdge); }   // out of the water at the pier
        else if (bHangClimbQueued && HangClock >= HangSnapTime) { bHangClimbQueued = false; TryHangUp(); }
        else if (HangHold >= PullUpHold && HangClock >= HangSnapTime) { if (!TryHangUp()) HangHold = -.3f; }   // (nothing up there: look again in a moment)
        else if (Toward < -.5f && HangClock > .15f) DropFromHang();
    }
    else if (Gait == EGait::Climb)
    {
        BaseTime = bClimbReverse ? FMath::Max(0.f, BaseTime - DeltaSeconds) : BaseTime + DeltaSeconds * ClimbRate;
        const FVector2D Path = bClimbMantle ? PathAt(MantlePath, MantleFrames, BaseTime) : PathAt(PullUpPath, PullUpFrames, BaseTime);
        const float Forward = Path.X * ClimbAdvance / (bClimbMantle ? MantleAdvance : PullUpAdvance);
        const float Up = Path.Y * ClimbRise / (bClimbMantle ? MantleRefStep : PullUpRise);
        FVector Along = ClimbStart + ClimbDir * Forward + FVector(0, 0, Up);
        if (bClimbReverse) Along = FMath::Lerp(ClimbFrom, Along, FMath::SmoothStep(0.f, .2f, Length - BaseTime));   // from where he stood at the edge
        SetActorLocation(Along, false, nullptr, ETeleportType::TeleportPhysics);
        Movement->Velocity = FVector::ZeroVector;
        if (bClimbReverse && BaseTime <= 0.f)
        {
            bClimbReverse = false;
            if (GetChuckClimbables().IsValidIndex(LadderIndex)) EnterLadder(LadderIndex);
        }
        else if (!bClimbReverse && (BaseTime >= Length
            // On top with the stick held: off at once (the clip's last frames only settle his stance).
            || (BaseTime >= ((bClimbMantle ? MantleFrames - 1 : PullUpFrames - 3) / 30.f) && StickWorld().SizeSquared2D() > .04f)))
        {
            // Never left inside anything (a roof, an attic): nudge out to the nearest clear spot.
            FVector Spot = GetActorLocation(); const FRotator Facing = GetActorRotation();
            if (GetWorld()->EncroachingBlockingGeometry(this, Spot, Facing) && GetWorld()->FindTeleportSpot(this, Spot, Facing))
            {
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CLIMB_UNSTUCK from=%s to=%s"), *GetActorLocation().ToString(), *Spot.ToString());
                SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
            }
            Movement->SetMovementMode(MOVE_Walking);
            LastWallNormal = FVector::ZeroVector; bWallJumpFlight = false;
            PreviousMotionLocation = GetActorLocation();
            RunOn();
        }
    }
    else if (Gait == EGait::SideJump)
    {
        // Launch at the clip's takeoff, hold just before its landing while in
        // the air, stop the capsule at touchdown (the clip carries the hips on).
        BaseTime += DeltaSeconds;
        if (!bDodgeLaunched)
        {
            if (BaseTime >= SideTakeoff)
            {
                LaunchCharacter(DodgeDirection * (bSideLong ? SideLongLateralSpeed : SideShortLateralSpeed)
                    + FVector(0, 0, bSideLong ? SideLongVerticalSpeed : SideShortVerticalSpeed), true, true);
                PlaySfx(JumpSounds, ESfx::Jump, JumpVolume * (bSideLong ? 1.f : .8f));
                bDodgeLaunched = true;
            }
        }
        else if (!bDodgeLanded)
        {
            if (bAirborne && TryEnterWallRun()) {}  // a side jump into a wall runs up it
            else if (!bAirborne && BaseTime > SideTakeoff + .05f)
            {
                bDodgeLanded = true;
                Movement->StopMovementImmediately();
                PlaySfx(LandSounds, ESfx::Land, LandVolume * .75f);
                BaseTime = FMath::Max(BaseTime, SideLand);
            }
            else BaseTime = FMath::Min(BaseTime, SideLand - 1.f / 30.f);
        }
        // Stick held: walk or run on as soon as the landing has settled a little.
        const bool bStick = FVector2D(SideInput(), InputForward).SizeSquared() > .04f;
        if (bDodgeLanded && bStick && BaseTime >= SideLand + SideRunOn) RunOn();
        else if (bDodgeLanded && BaseTime >= Length) FinishDodge();
    }
    else if (bAirborne)
    {
        // Walked gently off an edge (not a jump, not at a run): grab it.
        const bool bWalkedOff = GetVelocity().Z < 10.f && RunWeight < .5f && Speed > 10.f && Speed < WalkSpeed * 1.2f   // walking, not standing (dropped in)
            && (Gait == EGait::Idle || Gait == EGait::Start || Gait == EGait::Loop || Gait == EGait::Stop || Gait == EGait::Strafe);
        if (Gait != EGait::Air && bWalkedOff && TryDropHang()) {}
        else if (Gait != EGait::Air)
        {
            Gait = EGait::Air;
            // A jump at a sprint is the long leap; at a run (not a fall off an
            // edge) a leap with a little more lift.
            bSprintLeap = bSprintLeapPending && IsSprinting() && GetVelocity().Z > 50.f;
            bSprintLeapPending = false;
            bRunJump = !bSprintLeap && RunWeight > .5f && GetVelocity().Z > 50.f;
            RunTakeoffAt = bRunJump ? GetWorld()->GetTimeSeconds() : -1.f;
            if (GetVelocity().Z > 50.f) PlaySfx(JumpSounds, ESfx::Jump, JumpVolume * (bRunJump || bSprintLeap ? 1.f : .85f));
            if (bSprintLeap) StartSprintLeap();
            else if (bRunJump)
            {
                Movement->Velocity.Z = RunJumpVerticalSpeed;
                SetClip(EClip::RunJump, 0, .08f);
            }
            // Stepping down at a sprint: the gallop carries on over it.
            else if (IsSprinting()) {}
            // Takeoff is runtime-driven, so skip the clip's ground crouch and
            // start at its extension onto the toes.
            else SetClip(EClip::JumpStart, Clips[static_cast<int32>(EClip::JumpStart)]->GetPlayLength() * .5f, .06f);
        }
        // A running jump that reaches a wall along or angled onto it catches it and runs it.
        if (Gait == EGait::Air && bRunJump && GetWorld()->GetTimeSeconds() - RunTakeoffAt < WallSideAirTime
            && GetVelocity().Z > -150.f && TryWallSideRun(true)) {}
        // So does the chained run's kick off one side wall onto the opposite one.
        else if (Gait == EGait::Air && bWallJumpFlight && bWallChainFlight && GetWorld()->GetTimeSeconds() - WallChainAt < WallChainAirTime
            && GetVelocity().Z > -260.f && TryWallSideRun(true)) { ++WallChains; bWallChainFlight = false; }
        else if (Gait == EGait::Hang || TrySwingCatch() || TryEnterWallRun()) {}  // (a drop-hang just caught the edge)
        else if (bSprintLeap)
        {
            const float Progress = FMath::Clamp((SprintLeapVerticalSpeed - static_cast<float>(GetVelocity().Z)) / (2.f * SprintLeapVerticalSpeed), 0.f, 1.f);
            BaseTime = FMath::Max(BaseTime, Progress * Clips[static_cast<int32>(EClip::SprintLeap)]->GetPlayLength());
        }
        else if (bRunJump)
        {
            // Posed over the flight: progress from the vertical speed (0 at
            // takeoff, 1 back at takeoff height), never running backwards.
            const float Progress = FMath::Clamp((RunJumpVerticalSpeed - static_cast<float>(GetVelocity().Z)) / (2.f * RunJumpVerticalSpeed), 0.f, 1.f);
            BaseTime = FMath::Max(BaseTime, Progress * Clips[static_cast<int32>(EClip::RunJump)]->GetPlayLength());
        }
        else
        {
            BaseTime += DeltaSeconds;
            if ((Base == EClip::JumpStart || Base == EClip::WallKick) && BaseTime >= Length)
                SetClip(EClip::JumpLoop, 0, .1f);
        }
    }
    else if (Gait == EGait::Air)
    {
        // The leap ends on the run's foot_L touchdown: with the stick held,
        // land straight into the stride.
        // Back on the ground: every wall is fresh again.
        LastWallNormal = FVector::ZeroVector; bWallJumpFlight = false; WallCoyoteUntil = -1; bChimney = false;
        const bool bStickHeld = bInput || FVector2D(InputRight, InputForward).SizeSquared() > .04f;
        const float Fall = AirApexZ - static_cast<float>(Location.Z);
        DesertSandLand(this, Location - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), Fall);   // (2026-12-18) dust off the desert's sand
        if (Fall <= RollFallHeight) PlaySfx(LandSounds, ESfx::Land, LandVolume * FMath::Clamp(.6f + Fall / 120.f, .6f, 1.f));
        if (Fall > RollFallHeight) LandingRoll();
        // The leap lands on the forepaws, at that point of the gallop (or of
        // the run, if the sprint ran out in the air).
        else if (bSprintLeap && bStickHeld && Speed > WalkSpeed)
        {
            Gait = EGait::Loop; WalkPhase = SprintForeLand; SetClip(EClip::WalkLoop, WalkPhase * WalkPeriod, .06f); RunWeight = 1.f;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_SPRINT_LEAP land=%d at=%s sprinting=%d"), SprintLeaps, *Location.ToString(), IsSprinting() ? 1 : 0);
        }
        // Down a step at a sprint: on in stride.
        else if (IsSprinting() && Base == EClip::WalkLoop && bStickHeld) { Gait = EGait::Loop; RunWeight = 1.f; }
        else if (bRunJump && bStickHeld && Speed > WalkSpeed) { Gait = EGait::Loop; WalkPhase = 0; SetClip(EClip::WalkLoop, 0, .06f); RunWeight = RunBlendAt(Speed); }
        else { Gait = EGait::Land; SetClip(EClip::JumpLand, 0, .06f); bHardLanding = bRunJump || bSprintLeap; }
        bRunJump = bSprintLeap = false;
    }
    else if (Gait == EGait::Crawl)
    {
        // On all fours: the clip steps with the ground covered. Out of the crawl space he stands again as soon as
        // there's room over him (the movement component keeps trying while it is low).
        if (bInCrawlSpace) Crouch(); else UnCrouch();
        if (!bIsCrouched && !bInCrawlSpace)
        {
            if (bInput && Speed > 3.f) { Gait = EGait::Start; StartDistance = 0; SetClip(EClip::WalkStart, 0, .3f); }
            else { Gait = EGait::Idle; SetClip(EClip::Idle, 0, .35f); }
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CRAWL_END at=%s"), *Location.ToString());
        }
        else if (bAirborne) { Gait = EGait::Air; SetClip(EClip::JumpLoop, 0, .2f); }
        else
        {
            CrawlPhase = FMath::Frac(CrawlPhase + Travel / ChuckClipData::CrawlStride);
            BaseTime = CrawlPhase * Period(EClip::Crawl);
        }
    }
    else if (Gait == EGait::Strafe)
    {
        // Sidestep / bounding shuffle while mostly sideways, phase from the
        // sideways travel; forward or back, the stride (played backward for a
        // back-pedal). Letting go of strafe walks on or settles.
        const FVector Facing = GetActorForwardVector().GetSafeNormal2D();
        const FVector Sideways = FVector::CrossProduct(FVector::UpVector, Facing);
        const FVector Velocity = GetVelocity();
        const float Lateral = static_cast<float>(FVector::DotProduct(Velocity, Sideways));
        const float Ahead = static_cast<float>(FVector::DotProduct(Velocity, Facing));
        if (!bStrafe)
        {
            if (Speed > 3.f) { Gait = EGait::Loop; WalkPhase = 0; SetClip(EClip::WalkLoop, 0, .15f); RunWeight = RunBlendAt(Speed); }
            else { Gait = EGait::Idle; SetClip(EClip::Idle, 0, .2f); }
        }
        else if (!bInput && Speed < 3.f) { Gait = EGait::Idle; SetClip(EClip::Idle, 0, .2f); }
        else if (FMath::Abs(Lateral) >= FMath::Abs(Ahead) * .8f)
        {
            const bool bRunClip = Speed > (StrafeSpeed + StrafeRunSpeed) * .5f;
            const EClip Want = Lateral > 0 ? (bRunClip ? EClip::StrafeRunRight : EClip::StrafeRight) : (bRunClip ? EClip::StrafeRunLeft : EClip::StrafeLeft);
            StrafePhase = FMath::Frac(StrafePhase + Travel * FMath::Abs(Lateral) / FMath::Max(Speed, 1.f) / (bRunClip ? StrafeRunStride : StrafeStride));
            if (Base != Want) SetClip(Want, StrafePhase * Period(Want), .12f);
            BaseTime = StrafePhase * Period(Want);
        }
        else
        {
            const float Stride = LoopStride(Speed, SprintWeight);
            WalkPhase = FMath::Frac(WalkPhase + (Ahead >= 0 ? 1.f : -1.f) * Travel / Stride);
            if (Base != EClip::WalkLoop) SetClip(EClip::WalkLoop, WalkPhase * WalkPeriod, .12f);
            BaseTime = WalkPhase * WalkPeriod;
            RunWeight = FMath::FInterpTo(RunWeight, RunBlendAt(Speed), DeltaSeconds, 10.f);
        }
    }
    else if (Gait == EGait::Roll)
    {
        // The capsule follows the clip's authored travel along the roll
        // direction. Movement ticks before the character, so this velocity
        // is next frame's step: aim it at the travel due then (assuming a
        // steady frame time), correcting whatever the last step missed.
        BaseTime += DeltaSeconds;
        RollDone += Travel;
        // Stick held: keep the pace through the roll and come out of it
        // straight into the stride as the paws come round, skipping the rise.
        const bool bCarry = FVector2D(InputRight, InputForward).SizeSquared() > .04f;
        const float Pace = bRunHeld ? RunSpeed : WalkSpeed;
        if (bCarry && BaseTime >= RollPlant)
        {
            Movement->Velocity = FVector(DodgeDirection.X * FMath::Max(Speed, Pace), DodgeDirection.Y * FMath::Max(Speed, Pace), Movement->Velocity.Z);
            Gait = EGait::Loop; WalkPhase = 0; SetClip(EClip::WalkLoop, 0, .12f);
            RunWeight = RunBlendAt(FMath::Max(Speed, Pace));
        }
        else if (BaseTime >= Length) FinishDodge();
        else
        {
            float RollSpeed = CatchUpSpeed(RollTravelAt, BaseTime, RollDone, DeltaSeconds);
            if (bCarry && BaseTime > .1f) RollSpeed = FMath::Max(RollSpeed, Pace);
            Movement->Velocity = FVector(DodgeDirection.X * RollSpeed, DodgeDirection.Y * RollSpeed, Movement->Velocity.Z);
        }
    }
    else if (Gait == EGait::Slash)
    {
        // Standing slash: the capsule follows the clip's step-in (closed loop,
        // as for the roll); a buffered press chains the other paw.
        BaseTime += DeltaSeconds;
        SlashDone += Travel;
        if ((bSlashQueued || bSlashHeld) && BaseTime >= SlashChainAt)
        {
            bSlashQueued = false;
            SetClip(PickPaw(false, Base), 0, .06f);
            SlashDone = 0;
        }
        else if (BaseTime >= Length) FinishDodge();
        if (Gait == EGait::Slash)
        {
            const float Step = CatchUpSpeed(SlashTravelAt, BaseTime, SlashDone, DeltaSeconds);
            const FVector Ahead = GetActorForwardVector().GetSafeNormal2D();
            Movement->Velocity = FVector(Ahead.X * Step, Ahead.Y * Step, Movement->Velocity.Z);
        }
    }
    else if (Gait == EGait::Turn)
    {
        // Turn in place: the capsule yaw follows the clip's profile, scaled to
        // the requested angle; movement resumes after the last plant.
        BaseTime += DeltaSeconds;
        SetActorRotation(FRotator(0, TurnStartYaw + TurnProfile(BaseTime) * FMath::Abs(TurnDelta) / 90.f * FMath::Sign(TurnDelta), 0));
        if (BaseTime >= TurnEnd)
        {
            Movement->SetMovementMode(MOVE_Walking);
            if (GetLastMovementInputVector().SizeSquared2D() > 0) { Gait = EGait::Start; StartDistance = 0; SetClip(EClip::WalkStart, 0, .15f); }
            else { Gait = EGait::Idle; SetClip(EClip::Idle, 0, .15f); }
        }
    }
    else if (Gait == EGait::Land)
    {
        BaseTime += DeltaSeconds;
        // Landing at a run carries straight on into the stride.
        if (bInput && Speed > 10.f && (StateTime > LandRunOn || Speed > WalkSpeed * 1.2f)) { Gait = EGait::Loop; WalkPhase = 0; SetClip(EClip::WalkLoop, 0, .12f); RunWeight = RunBlendAt(Speed); }
        else if (BaseTime >= Length) { Gait = EGait::Idle; SetClip(EClip::Idle, 0, .2f); }
    }
    else if (Gait == EGait::Idle)
    {
        BaseTime += DeltaSeconds;
        const float Delta = bInput ? FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, Movement->GetCurrentAcceleration().Rotation().Yaw) : 0.f;
        if (bInput && Speed < 10.f && FMath::Abs(Delta) > TurnMinAngle)
        {
            // Unreal yaw is clockwise from above: a positive delta turns right.
            Gait = EGait::Turn; TurnStartYaw = GetActorRotation().Yaw; TurnDelta = Delta;
            SetClip(Delta > 0 ? EClip::TurnRight90 : EClip::TurnLeft90, 0, .12f);
            Movement->StopMovementImmediately();
            Movement->DisableMovement();
        }
        else if (Speed > 3.f) { Gait = EGait::Start; StartDistance = 0; SetClip(EClip::WalkStart, 0, .12f); }
    }
    else if (Gait == EGait::Stop)
    {
        if (bInput && Speed > 3.f) { Gait = EGait::Loop; WalkPhase = 0; SetClip(EClip::WalkLoop, 0, .15f); }
        else
        {
            StopTravel += Travel;
            BaseTime = FMath::Max(BaseTime, InvertTravel(StopTravelAt, StopDuration, FMath::Min(StopTravel, ChuckClipData::StopTravel)));
            if (Speed < 1.f) BaseTime += DeltaSeconds; // blocked or already still: finish on time
            if (BaseTime >= Length) { Gait = EGait::Idle; SetClip(EClip::Idle, 0, .1f); }
        }
    }
    else if (Speed < 3.f && !bInput)
    {
        bStopPending = false;
        Gait = EGait::Idle; SetClip(EClip::Idle, 0, .25f);
    }
    else
    {
        // Released input: WalkStop begins from WalkLoop frame 0 (left paw
        // planted), or its mirror at half stride. Coast to the next of those,
        // at most half a stride, then brake through the stop.
        bStopPending = !bInput;
        bool bEnterStop = false;
        if (Gait == EGait::Start)
        {
            StartDistance += Travel;
            BaseTime = InvertTravel(StartTravelAt, StartDuration, StartDistance);
            if (StartDistance >= ChuckClipData::StartTravel)
            {
                // WalkStart ends exactly on WalkLoop frame 0.
                Gait = EGait::Loop; WalkPhase = (StartDistance - ChuckClipData::StartTravel) / WalkStride;
                SetClip(EClip::WalkLoop, 0, 0);
                bEnterStop = bStopPending;
                bStopMirror = false;
            }
        }
        else if (Gait == EGait::Loop)
        {
            const float Previous = WalkPhase;
            WalkPhase = FMath::Frac(WalkPhase + Travel / LoopStride(Speed, SprintWeight));
            if (bStopPending && Speed <= WalkSpeed * 1.05f && (WalkPhase < Previous || (Previous < .5f && WalkPhase >= .5f)))
            {
                bEnterStop = true;
                bStopMirror = WalkPhase >= .5f;
            }
        }
        if (bEnterStop)
        {
            // Enter where the stop's remaining authored travel equals this
            // speed's braking distance (the start of the clip at full speed).
            bStopPending = false;
            Gait = EGait::Stop;
            StopTravel = FMath::Max(0.f, ChuckClipData::StopTravel - Speed * Speed / (2.f * StopDeceleration));
            SetClip(EClip::WalkStop, InvertTravel(StopTravelAt, StopDuration, StopTravel), .06f);
        }
    }
    if (Gait == EGait::Loop)
    {
        BaseTime = WalkPhase * WalkPeriod;
    }
    else if (Gait != EGait::Start)
    {
        bStopPending = false;
    }
    // The fall's apex: the ground (or wall, or ledge) height until airborne.
    AirApexZ = Movement->IsFalling() ? FMath::Max(AirApexZ, static_cast<float>(GetActorLocation().Z)) : static_cast<float>(GetActorLocation().Z);
    // The sprint runs out, or ends with anything but the plain stride.
    if (IsStaminaLocked()) Stamina = 1.f;   // (the golden leaf: full whatever he does)
    if (IsSprinting())
    {
        const bool bLeaping = Gait == EGait::Air && bSprintLeap;
        if (!bLeaping) Stamina = FMath::Max(0.f, Stamina - DeltaSeconds / SprintDuration);   // the leap is free
        // The run-up: straight sprinting on the ground. Off the ground it starts
        // over on landing (what was run up stays for a leap off a small step).
        if (Movement->IsFalling()) RunupDir = FVector::ZeroVector;
        else
        {
            const FVector Dir = GetVelocity().GetSafeNormal2D();
            if (!Dir.IsNearlyZero())
            {
                if (RunupDir.IsNearlyZero() || FVector::DotProduct(Dir, RunupDir) < FMath::Cos(FMath::DegreesToRadians(25.f))) { RunupFrom = GetActorLocation(); RunupDir = Dir; }
                RunupLength = FMath::Max(0.f, static_cast<float>(FVector::DotProduct(GetActorLocation() - RunupFrom, RunupDir)));
            }
        }
        SprintAirTime = Movement->IsFalling() && !bLeaping ? SprintAirTime + DeltaSeconds : 0.f;
        if (Stamina <= 0.f) EndSprint(false);
        else if (bLeaping) {}   // the leap carries the sprint
        else if (Movement->IsFalling()) { if (SprintAirTime > SprintDropGrace) EndSprint(true); }
        else if (Gait != EGait::Loop || bStrafe || !bInput || IsTalking()) { UE_LOG(LogTemp, Display, TEXT("CHUCK_SPRINT_ENDS gait=%s strafe=%d input=%d"), GetGaitName(), bStrafe ? 1 : 0, bInput ? 1 : 0); EndSprint(false); }   // let go of the stick: over
    }
    // Not sprinting, whatever he's doing but climbing or swinging: stamina refills.
    else if (Stamina < 1.f && !IsClimbing())
    {
        Stamina = FMath::Min(1.f, Stamina + DeltaSeconds / SprintCooldown);
        if (Stamina >= 1.f) StaminaFullAt = GetWorld()->GetTimeSeconds();
    }
    // A real fall once the sprint is over: out of the frozen gallop into the jump pose.
    if (!IsSprinting() && Gait == EGait::Air && !bSprintLeap && !bRunJump && Base == EClip::WalkLoop) SetClip(EClip::JumpLoop, 0, .15f);
    // Coming to a stop ends the run latch.
    if (Gait == EGait::Idle && GaitBefore != EGait::Idle) bRunHeld = false;
    // During a dodge nothing brakes the capsule but the dodge itself.
    // A landing without input absorbs its momentum within a few cm, before the
    // landing paws lock (0.1 s), instead of walking on into a stop.
    // Out of a sprint he sheds back down to the run within about 0.15 s.
    Movement->BrakingDecelerationWalking = OwnsCapsule() ? 0.f
        : (!IsSprinting() && Gait == EGait::Loop && Speed > RunSpeed * 1.02f) ? RunBrake
        : bStopPending ? (Speed > WalkSpeed * 1.05f ? RunBrake : 0.f)
        : (Gait == EGait::Land ? (bHardLanding ? RunLandDeceleration : LandDeceleration) : StopDeceleration);
    if (bOnIce && Movement->IsMovingOnGround()) Movement->BrakingDecelerationWalking = FMath::Min(Movement->BrakingDecelerationWalking, bIceSlide ? 25.f : 130.f);   // (2026-12-23)
    // The run layer follows the speed in the stride and is held while the
    // stride fades out under the next clip.
    if (Gait == EGait::Loop) RunWeight = FMath::FInterpTo(RunWeight, RunBlendAt(Speed), DeltaSeconds, 10.f);
    else if (Base != EClip::WalkLoop && !(FadeWeight > 0 && Fading == EClip::WalkLoop)) RunWeight = 0;
    // Held through the leap, so he lands into the gallop.
    SprintWeight = FMath::FInterpTo(SprintWeight, IsSprinting() && (Gait == EGait::Loop || Gait == EGait::Air) ? 1.f : 0.f, DeltaSeconds, IsSprinting() ? SprintBlendIn : SprintBlendOut);
    if (!IsSprinting() && SprintWeight < .01f) SprintWeight = 0;

    UpdateIdleAct(DeltaSeconds, bInput);
    FChuckAnimParams& P = Anim->Params;
    P.GripWeight = 0.f;   // (2026-12-12) off the tricycle the paws are his own again (the ride pose set it; this update never cleared it)
    P.ClipA = Clips[static_cast<int32>(Base)];
    P.TimeA = BaseTime;
    P.PeriodA = Period(Base);
    P.bMirrorA = Base == EClip::WalkStop && bStopMirror;
    P.ClipB = FadeWeight > 0 ? Clips[static_cast<int32>(Fading)] : nullptr;
    P.TimeB = FadingTime;
    P.PeriodB = Period(Fading);
    P.bMirrorB = Fading == EClip::WalkStop && bStopMirror;
    P.WeightB = FadeWeight;
    P.bSnapshotB = bFadeFromSnapshot && FadeWeight > 0; P.SnapshotSerial = FadeSnapshotSerial;
    P.ClipRun = RunWeight > 0 ? Clips[static_cast<int32>(EClip::RunLoop)] : nullptr;
    P.TimeRun = WalkPhase * RunPeriod;
    P.PeriodRun = Period(EClip::RunLoop);
    P.WeightRun = RunWeight;
    P.ClipSprint = SprintWeight > 0 ? Clips[static_cast<int32>(EClip::SprintLoop)] : nullptr;
    P.TimeSprint = WalkPhase * SprintPeriod;
    P.PeriodSprint = Period(EClip::SprintLoop);
    P.WeightSprint = SprintWeight;
    P.bRunOnA = Base == EClip::WalkLoop;
    P.bRunOnB = Fading == EClip::WalkLoop;
    // Slash layers on the move (a standing slash plays as the base clip).
    P.ClipUpper[0] = FadingLayerTime >= 0 ? Clips[static_cast<int32>(FadingLayerClip)] : nullptr;
    P.TimeUpper[0] = FadingLayerTime;
    P.WeightUpper[0] = FadingLayerWeight;
    P.ClipUpper[1] = LayerTime >= 0 ? Clips[static_cast<int32>(LayerClip)] : nullptr;
    P.TimeUpper[1] = LayerTime;
    P.WeightUpper[1] = LayerTime >= 0 ? LayerWeightAt(LayerTime, Clips[static_cast<int32>(LayerClip)]->GetPlayLength()) : 0.f;
    // (2026-12-23) riding the ice: low on his feet (a landing's crouch, held, his balance shifting), whatever his legs were doing fading under it
    IceSlideBlend = FMath::FInterpTo(IceSlideBlend, bOnIce && bIceSlide && (Gait == EGait::Loop || Gait == EGait::Start || Gait == EGait::Stop || Gait == EGait::Idle || Gait == EGait::Land || Gait == EGait::Turn) ? 1.f : 0.f, DeltaSeconds, 9.f);
    if (IceSlideBlend < .01f) IceSlideBlend = 0.f;
    if (IceSlideBlend > 0.f)
    {
        if (P.WeightB < .5f || !P.ClipB) { P.ClipB = P.ClipA; P.TimeB = P.TimeA; P.PeriodB = P.PeriodA; P.bMirrorB = P.bMirrorA; P.bRunOnB = P.bRunOnA; P.bSnapshotB = false; }
        P.ClipA = Clips[static_cast<int32>(EClip::JumpLand)]; { const double S = GetWorld()->GetTimeSeconds(); P.TimeA = static_cast<float>(.095 + .015 * FMath::Sin(S * 3.1) + .012 * FMath::Sin(S * 7.3)); } P.PeriodA = Period(EClip::JumpLand); P.bMirrorA = P.bRunOnA = false; P.WeightB = 1.f - IceSlideBlend;
    }
    P.bFootIK = !bAirborne && AstralPhase != EAstral::SlideDown && AstralPhase != EAstral::Carried;   // nothing to plant on the way down the slide (or in the river)
    // In a zombie's grip: the struggle, the bite's jolt, limp after it.
    P.HeldWeight = IsInGrip() && !bMouthHeld ? FMath::Min(1.f, (bHeldVanish ? 1.f : HeldClock / .15f)) : 0.f;
    // (2026-12-13) in the jaws: the slack body's whip and hang (ChuckAnimInstance)
    P.ShakeWeight = IsInGrip() && bMouthHeld ? FMath::Min(1.f, HeldClock / .1f) : 0.f;
    P.ShakeWhip = MouthWhip; P.ShakeTime = HeldClock;
    P.HeldTime = HeldClock;
    P.HeldBite = HeldBiteAt >= 0 ? HeldClock - HeldBiteAt + (bHeldVanish ? AstralClock : 0.f) : -1.f;
    P.HeldLimp = HeldLimp;
    if (IsInGrip()) P.bFootIK = false;
    // Under a board (the bridge's planks): ears laid back, chin up.
    {
        const TArray<FChuckSwingGrip>& Grips = GetChuckSwingGrips();
        const bool bUnder = (Gait == EGait::Swing && Grips.IsValidIndex(SwingGrip) && Grips[SwingGrip].Depth > 0.f)
            || (Gait == EGait::SwingLeap && Grips.IsValidIndex(SwingTarget) && (Grips[SwingTarget].Depth > 0.f || (Grips.IsValidIndex(SwingLeft) && Grips[SwingLeft].Depth > 0.f)));
        DuckBlend = FMath::FInterpTo(DuckBlend, bUnder ? 1.f : 0.f, DeltaSeconds, 8.f);
        P.DuckWeight = DuckBlend < .01f ? 0.f : DuckBlend;
        // Swung feet-first his body tips back and would tip his snout up into
        // the board; he keeps his head near level (last frame's body pitch).
        // (Levelled harder past 30 degrees: the bigger swings a big gap takes.)
        const float MeshPitch = static_cast<float>(GetMesh()->GetComponentRotation().Pitch);
        { FVector Blow; P.WindWeight = DesertWindOn(GetWorld(), Blow); P.WindDir = GetMesh()->GetComponentTransform().InverseTransformVectorNoScale(Blow); P.WindTime = static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds(), 1000.0)); }   // (2026-12-23)
        P.DuckLevel = P.DuckWeight * FMath::Clamp(MeshPitch * .7f - FMath::Max(0.f, MeshPitch - 30.f) * 1.35f, -20.f, 30.f);
    }
    P.bAllowSettle = Gait == EGait::Idle;
    // Stance from the manifest intervals of whichever clip dominates. WalkLoop:
    // generated from the manifest (ChuckClipData.h), trimmed likewise.
    const bool bLoopDominant = ((Gait == EGait::Loop || (Gait == EGait::Strafe && Base == EClip::WalkLoop)) && FadeWeight < .5f) || (Gait == EGait::Stop && FadeWeight >= .5f);
    const bool bStanding = Gait == EGait::Idle || (Gait == EGait::Astral && AstralPhase != EAstral::SlideDown && AstralPhase != EAstral::Carried) || (Gait == EGait::Land && StateTime > .1f);   // the summon keeps his paws planted
    const FStance* Clip = nullptr;
    if (Gait == EGait::Start) Clip = &StartStance;
    else if (Gait == EGait::Stop && !bLoopDominant) Clip = bStopMirror ? &StopStanceMirrored : &StopStance;
    else if (Gait == EGait::Turn) Clip = Base == EClip::TurnLeft90 ? &TurnLeftStance : &TurnRightStance;
    else if (Gait == EGait::Roll) Clip = &RollStance;
    else if (Gait == EGait::SideJump) Clip = &SideJumpStance;
    else if (Gait == EGait::Slash) Clip = (Base == EClip::SlashRight || Base == EClip::SlashLowRight) ? &SlashRightStance : &SlashLeftStance;   // same footwork
    else if (Gait == EGait::Strafe && Base == EClip::StrafeLeft) Clip = &StrafeLeftStance;
    else if (Gait == EGait::Strafe && Base == EClip::StrafeRight) Clip = &StrafeRightStance;
    else if (Gait == EGait::Strafe && Base == EClip::StrafeRunLeft) Clip = &StrafeRunLeftStance;
    else if (Gait == EGait::Strafe && Base == EClip::StrafeRunRight) Clip = &StrafeRunRightStance;
    for (int32 I = 0; I < 2; ++I)
    {
        bool bStance = bStanding;
        if (Clip) bStance = InStance(I == 0 ? Clip->L : Clip->R, Clip->End, BaseTime);
        // WalkLoop: foot_L stands for [0, StanceFraction) of the cycle, foot_R half a cycle later, trimmed like the clips.
        else if (bLoopDominant && SprintWeight >= .5f) bStance = I == 0 ? (WalkPhase > .02f && WalkPhase < SprintStanceFraction - .02f)
                                                                    : (WalkPhase > SprintHindLag + .02f && WalkPhase < SprintHindLag + SprintStanceFraction - .02f);
        else if (bLoopDominant && RunWeight >= .5f) bStance = I == 0 ? (WalkPhase > .02f && WalkPhase < RunStanceFraction - .02f)
                                                                 : (WalkPhase > .52f && WalkPhase < .5f + RunStanceFraction - .02f);
        else if (bLoopDominant) bStance = I == 0 ? (WalkPhase > .02f && WalkPhase < StanceFraction - .02f)
                                               : (WalkPhase > .52f || WalkPhase < StanceFraction - .52f);
        P.bStance[I] = bStance && IceSlideBlend < .3f;   // (12-23: sliding, no paw is held to a spot of the ice, nor steps)
    }
    // Footsteps: a paw planting (stance begins) on the ground gaits.
    {
        const bool bStepGait = !bAirborne && (Gait == EGait::Start || Gait == EGait::Loop || Gait == EGait::Stop || Gait == EGait::Strafe || Gait == EGait::Turn);
        const FChuckAnimResult Pose = Anim->GetResult();
        for (int32 I = 0; I < 2; ++I)
        {
            if (bStepGait && P.bStance[I] && !bPrevStance[I]) PlayStep(Pose.Evaluations ? Pose.BallWorld[I] : Location, Gait == EGait::Turn ? ChuckClipData::WalkSpeed * .6f : Speed);
            bPrevStance[I] = P.bStance[I];
        }
        // The squiggle (user 2026-11-12): the tail bent back and forth along its length, a zigzag. Measured on the skinned
        // bones each frame: consecutive bends that turn opposite ways, both sharper than 18 degrees. Logged with what was
        // playing (rate-limited); counted for tests. Only with -ChuckTailWatch or -ChuckTailCapture: a dozen bone reads a
        // frame on the game thread are a diagnostic's cost, not play's.
        static const bool bTailWatch = FParse::Param(FCommandLine::Get(), TEXT("ChuckTailWatch")) || FParse::Param(FCommandLine::Get(), TEXT("ChuckTailCapture"));
        if (bTailWatch)
        {
            FVector TP[7]; int32 N = 0;
            static const FName TailNames[] = {TEXT("tail_0"), TEXT("tail_1"), TEXT("tail_2"), TEXT("tail_3"), TEXT("tail_4"), TEXT("tail_5")};
            for (const FName& B : TailNames) if (GetMesh()->GetBoneIndex(B) != INDEX_NONE) TP[N++] = GetMesh()->GetBoneLocation(B);
            float Worst = 0.f; int32 Alternations = 0;
            for (int32 I = 1; I + 2 < N; ++I)
            {
                const FVector D0 = (TP[I] - TP[I - 1]).GetSafeNormal(), D1 = (TP[I + 1] - TP[I]).GetSafeNormal(), D2 = (TP[I + 2] - TP[I + 1]).GetSafeNormal();
                const float A0 = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>(D0 | D1), -1.f, 1.f)));
                const float A1 = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>(D1 | D2), -1.f, 1.f)));
                if (A0 > 18.f && A1 > 18.f && ((D0 ^ D1) | (D1 ^ D2)) < 0.f) { ++Alternations; Worst = FMath::Max(Worst, FMath::Min(A0, A1)); }
            }
            // ...and the tail jumping between frames (in his own body's frame): smeared by the TAA, a squiggle for a moment.
            {
                const FVector Tip = GetMesh()->GetBoneLocation(TEXT("tail_5"), EBoneSpaces::ComponentSpace);
                const FVector Mid = GetMesh()->GetBoneLocation(TEXT("tail_3"), EBoneSpaces::ComponentSpace);
                const float Jump = FMath::Max(static_cast<float>(FVector::Dist(Tip, TailTipPrev)), static_cast<float>(FVector::Dist(Mid, TailMidPrev)));
                const float Allowed = 4.f + 250.f * DeltaSeconds;   // (a whip may go 2.5 m/s at the tip)
                if (TailTipPrev != FVector::ZeroVector && Jump > Allowed && Gait == TailGaitPrev)
                {
                    ++TailJumpFrames;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_TAIL_JUMP frames=%d cm=%.1f pelvis_cm=%.1f head_cm=%.1f tail0_cm=%.1f dt_ms=%.1f gait=%s base=%d fading=%d fade_w=%.2f"), TailJumpFrames, Jump,
                        static_cast<float>(FVector::Dist(GetMesh()->GetBoneLocation(TEXT("pelvis"), EBoneSpaces::ComponentSpace), TailPelvisPrev)),
                        static_cast<float>(FVector::Dist(GetMesh()->GetBoneLocation(TEXT("head"), EBoneSpaces::ComponentSpace), TailHeadPrev)),
                        static_cast<float>(FVector::Dist(GetMesh()->GetBoneLocation(TEXT("tail_1"), EBoneSpaces::ComponentSpace), TailBasePrev)),
                        DeltaSeconds * 1000.f, GetGaitName(), static_cast<int32>(Base), static_cast<int32>(Fading), FadeWeight);
                }
                TailTipPrev = Tip; TailMidPrev = Mid; TailGaitPrev = Gait;
                TailPelvisPrev = GetMesh()->GetBoneLocation(TEXT("pelvis"), EBoneSpaces::ComponentSpace); TailHeadPrev = GetMesh()->GetBoneLocation(TEXT("head"), EBoneSpaces::ComponentSpace); TailBasePrev = GetMesh()->GetBoneLocation(TEXT("tail_1"), EBoneSpaces::ComponentSpace);
            }
            if (Alternations > 0)
            {
                ++TailZigzagFrames;
                const double Now = GetWorld()->GetTimeSeconds();
                if (Now - TailZigzagLoggedAt > .5)
                {
                    TailZigzagLoggedAt = Now;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_TAIL_ZIGZAG frames=%d alternations=%d worst_deg=%.0f gait=%s base=%d fading=%d fade_w=%.2f layer=%d"),
                        TailZigzagFrames, Alternations, Worst, GetGaitName(), static_cast<int32>(Base), static_cast<int32>(Fading), FadeWeight, LayerTime >= 0 ? 1 : 0);
                }
            }
        }
    }
    // On a wall the paws follow the clip (planted on the wall plane).
    if (Gait == EGait::WallRun || Gait == EGait::WallSide || Gait == EGait::Ladder || Gait == EGait::Vault || Gait == EGait::Hang || Gait == EGait::Climb || Gait == EGait::Swing || Gait == EGait::SwingLeap) P.bFootIK = false;
    // On all fours the paws follow the clip (the crevice's floor is level).
    if (Gait == EGait::Crawl) P.bFootIK = false;
    // Tucked in the roll, the paws follow the clip untouched.
    if (Gait == EGait::Roll && !P.bStance[0] && !P.bStance[1]) P.bFootIK = false;

    // Place the mesh on the traced ground under the capsule, then offset each
    // paw by its own traced ground and drop the pelvis for a lower paw.
    const float CapsuleBottom = Location.Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const bool bOffGround = bAirborne || IsInGrip() || Gait == EGait::Thrown || Gait == EGait::WallRun || Gait == EGait::WallSide || Gait == EGait::Ladder || Gait == EGait::Vault || Gait == EGait::Hang || Gait == EGait::Climb || Gait == EGait::Swing || Gait == EGait::SwingLeap;
    const float Ground = bOffGround ? CapsuleBottom : FindGround(Location, CapsuleBottom);
    // (2026-12-23) on the desert's loose sand the paws sink in: the whole body lowered by it, the paws kept that far under the
    // traced sand below (DesertSandSink: shallow on the wind-packed backs, deepest on the lee)
    SandSink = FMath::FInterpTo(SandSink, bOffGround || !P.bFootIK ? 0.f : DesertSandSink(GetCharacterMovement()->CurrentFloor.HitResult), DeltaSeconds, 6.f);
    MaxSandSink = FMath::Max(MaxSandSink, SandSink);
    MeshDrop = FMath::FInterpTo(MeshDrop, FMath::Clamp(CapsuleBottom - Ground, 0.f, 4.f) + SandSink, DeltaSeconds, 20.f);
    GetMesh()->SetRelativeLocation(FVector(0, 0, -GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - MeshDrop));   // (shorter on all fours)
    // On a side wall run his body leans out from the wall, paws toward it.
    WallSideTilt = FMath::FInterpTo(WallSideTilt, Gait == EGait::WallSide ? 1.f : 0.f, DeltaSeconds, Gait == EGait::WallSide ? 14.f : 8.f);
    if (WallSideTilt > .001f && !WallNormal.IsNearlyZero())
    {
        const float A = FMath::DegreesToRadians(WallSideLean * WallSideTilt);
        const FVector Lean = FVector::UpVector * FMath::Cos(A) + WallNormal * FMath::Sin(A);
        GetMesh()->SetWorldRotation(FQuat::FindBetweenNormals(FVector::UpVector, Lean) * GetActorQuat());
    }
    else
    {
        // On a slanted net (the shrouds) his body lies along it, once he faces it.
        FVector LeanTo = FVector::UpVector;
        if (Gait == EGait::Ladder && GetChuckClimbables().IsValidIndex(LadderIndex))
        {
            const FChuckClimbable& C = GetChuckClimbables()[LadderIndex];
            // (Upright while he turns round over the join; along the net below it, the shrouds above.)
            if (C.Line.Num() >= 2 && (C.Approach.IsNearlyZero() || FMath::Abs(Location.Z - C.TurnZ) > 20.f)) LeanTo = ChuckClimbUp(C, static_cast<float>(Location.Z));
        }
        LadderLeanUp = FMath::VInterpNormalRotationTo(LadderLeanUp, LeanTo, DeltaSeconds, 120.f);
        if (FVector::DotProduct(LadderLeanUp, FVector::UpVector) < .9999f) GetMesh()->SetWorldRotation(FQuat::FindBetweenNormals(FVector::UpVector, LadderLeanUp) * GetActorQuat());
        else GetMesh()->SetRelativeRotation(FRotator::ZeroRotator);
    }
    // Swinging: the whole body pitched about his centre (about the ring, since
    // his centre hangs from it); after letting go it eases back upright.
    if (!bBodyPitchLive) BodyPitch = FMath::FInterpTo(BodyPitch, 0.f, DeltaSeconds, 9.f);
    if (FMath::Abs(BodyPitch) > .05f)
    {
        const FQuat R(BodyPitchAxis, FMath::DegreesToRadians(BodyPitch));
        GetMesh()->SetWorldLocationAndRotation(GetActorLocation() + R.RotateVector(FVector(0, 0, -GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - MeshDrop)), R * GetActorQuat());
    }
    else BodyPitch = 0;
    // Held by the leg and thrown (2026-11-12): the whole body turned about his centre.
    // Only ever in a hold or a throw: any other gait with it still on (some move cut in) is set upright at once.
    if (bDowned && Gait != EGait::Thrown && !(Gait == EGait::Astral && AstralPhase == EAstral::Vanishing)) ClearDowned();
    if (bBodyQuatLive && !bDowned && Gait != EGait::Held && Gait != EGait::Thrown)
    {
        UE_LOG(LogTemp, Warning, TEXT("CHUCK_BODY_TURN_CLEARED gait=%s"), GetGaitName());
        bBodyQuatLive = false; BodyQuat = FQuat::Identity; ++BodyTurnsCleared;
        GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - MeshDrop), FRotator::ZeroRotator);
    }
    if (bBodyQuatLive)
        GetMesh()->SetWorldLocationAndRotation(GetActorLocation() - FVector(0, 0, bDowned ? DownSink : 0.f) + BodyQuat.RotateVector(FVector(0, 0, -GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - MeshDrop)), BodyQuat * GetActorQuat());
    const FChuckAnimResult Last = Anim->GetResult();
    const float MeshZ = CapsuleBottom - MeshDrop;
    float Lowest = 0;
    for (int32 I = 0; I < 2; ++I)
    {
        const FVector Near = Last.Evaluations ? Last.BallWorld[I] : Location;
        P.GroundOffset[I] = bOffGround ? 0.f : FMath::Clamp(FindGround(Near, MeshZ) - MeshZ - SandSink, -6.f, 6.f);
        Lowest = FMath::Min(Lowest, P.GroundOffset[I]);
    }
    ApplyIdlePose(P);
    P.PelvisOffset = FMath::Max(IsLeaning() ? FMath::Min(0.f, P.GroundOffset[1]) : Lowest, -4.f);
}

void AChuckCharacter::BeginFallCutscene()
{
    // Through the sky hole: out of his control from here to Chult.
    bCutscene=true;
    auto* Movement=GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    SetActorEnableCollision(false);
    if(auto* PC=Cast<APlayerController>(Controller)) DisableInput(PC);
    TalkingTo.Reset(); TalkLine=0;
    LayerTime=FadingLayerTime=-1; SlashHitAt=-1; bSlashQueued=bSlashHeld=false; RunWeight=SprintWeight=0;
    bSlideCamera=false; BodyPitch=0; WallSideTilt=0; bBodyQuatLive=bLegHeld=bMouthHeld=false;
    Gait=EGait::Air; AstralPhase=EAstral::None;
    NextExhaleAt=1e9f;   // he breathes out when the cutscene says
    SetClip(EClip::JumpLoop,0,.2f);
    GetMesh()->SetVisibility(true,true);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    FallScene=AFallCutscene::Start(this);
}
void AChuckCharacter::CatchSwingGrip(int32 Index)
{
    if (!GetChuckSwingGrips().IsValidIndex(Index)) return;
    const FChuckSwingGrip& G=GetChuckSwingGrips()[Index];
    LadderIndex=-1;
    SetActorLocation(G.Grip-FVector(0,0,ChuckClipData::SwingGripZ-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),false,nullptr,ETeleportType::TeleportPhysics);
    GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    GetCharacterMovement()->StopMovementImmediately();
    Gait=EGait::Air;
    EnterSwing(Index,false);
}
void AChuckCharacter::BeginSceneHold()
{
    EndIdleAct();
    bSceneHold=true;
    auto* Movement=GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    SetActorEnableCollision(false);
    LayerTime=FadingLayerTime=-1; SlashHitAt=-1; bSlashQueued=bSlashHeld=false; RunWeight=SprintWeight=0;
    bBodyPitchLive=false; BodyPitch=0; WallSideTilt=0; bBodyQuatLive=bLegHeld=bMouthHeld=false; LadderIndex=-1;
    Gait=EGait::Air;
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    SetClip(EClip::SwingSlip,0,.12f);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_SCENE_HOLD at=%s"),*GetActorLocation().ToString());
}
void AChuckCharacter::SetSceneClip(int32 Which, float Time, float FadeSeconds)
{
    const EClip Clip=Which==0 ? EClip::SwingSlip : EClip::FallFlail;
    if(Base!=Clip) SetClip(Clip,Time,FadeSeconds);
    BaseTime=Time;
}
float AChuckCharacter::GetSceneClipLength(int32 Which) const
{
    const UAnimSequence* S=Clips[static_cast<int32>(Which==0 ? EClip::SwingSlip : EClip::FallFlail)];
    return S ? S->GetPlayLength() : 1.f;
}
void AChuckCharacter::SetScenePose(const FVector& Centre, const FQuat& Rotation)
{
    SetActorLocationAndRotation(Centre,Rotation,false,nullptr,ETeleportType::TeleportPhysics);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
}
void AChuckCharacter::EndDemo()
{
    bDemoEnded=true;
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    SetActorHiddenInGame(true);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_DEMO_END source=ship"));
}
void AChuckCharacter::BeginHellFall()
{
    // Off the fore topsail yard into the burning rupture: out of his control from here to Phlegethos's plain.
    bSceneHold=false; bDemoEnded=false; bCutscene=true;
    auto* Movement=GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    SetActorEnableCollision(false);
    if(auto* PC=Cast<APlayerController>(Controller)) DisableInput(PC);
    TalkingTo.Reset(); TalkLine=0;
    LayerTime=FadingLayerTime=-1; SlashHitAt=-1; bSlashQueued=bSlashHeld=false; RunWeight=SprintWeight=0;
    bSlideCamera=false; BodyPitch=0; WallSideTilt=0; bBodyQuatLive=bLegHeld=bMouthHeld=false; LadderIndex=-1;
    Gait=EGait::Air; AstralPhase=EAstral::None;
    NextExhaleAt=1e9f;
    SetActorHiddenInGame(false);
    GetMesh()->SetVisibility(true,true);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    SetClip(EClip::JumpLoop,0,.2f);
    HellFallScene=APhlegethosFall::Start(this);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_HELL_FALL_BEGIN"));
}
void AChuckCharacter::EndHellFall()
{
    // Playable where he landed (the hills, 2026-11-16), his sanity and stamina as they were.
    const int32 KeptSanity=Sanity;
    const float KeptStamina=Stamina, KeptLock=StaminaLockUntil;
    APhlegethosSetting* Stage=APhlegethosSetting::Enter(GetWorld(),true);
    bCutscene=false; bDemoEnded=false;
    SetActorEnableCollision(true);
    ResetAtLocation(PhlegethosSpawn(EPhlegSpawn::Landing));
    Sanity=KeptSanity; Stamina=KeptStamina; StaminaLockUntil=KeptLock;
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    NextExhaleAt=GetWorld()->GetTimeSeconds()+8.f;
    if(auto* PC=Cast<APlayerController>(Controller)) { EnableInput(PC); PC->SetViewTarget(this); }
    HellFallScene.Reset();
    UE_LOG(LogTemp,Display,TEXT("CHUCK_PHLEGETHOS_HANDOFF playable=1 live=%d at=%s sanity=%d"),Stage && Stage->IsLive(),*GetActorLocation().ToString(),Sanity);
}
void AChuckCharacter::BeginFeyRiver()
{
    // Gone into the tear at Phlegethos: the river carries him into the Feywild, out of his control.
    bSceneHold=false; bDemoEnded=false; bCutscene=true;
    auto* Movement=GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    SetActorEnableCollision(false);
    if(auto* PC=Cast<APlayerController>(Controller)) DisableInput(PC);
    TalkingTo.Reset(); TalkLine=0;
    LayerTime=FadingLayerTime=-1; SlashHitAt=-1; bSlashQueued=bSlashHeld=false; RunWeight=SprintWeight=0;
    bSlideCamera=false; BodyPitch=0; WallSideTilt=0; bBodyQuatLive=bLegHeld=bMouthHeld=false; LadderIndex=-1;
    Gait=EGait::Air; AstralPhase=EAstral::None; bAstralFaded=false; bPendingVanish=false;
    if(bAstralHidden) SetAstralHidden(false);
    NextExhaleAt=1e9f;
    SetActorHiddenInGame(false);
    GetMesh()->SetVisibility(true,true);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    SetClip(EClip::FallFlail,0,.2f);
    FeyRiverScene=AFeyRiverScene::Start(this);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_FEY_RIVER_BEGIN"));
}
void AChuckCharacter::BeginFeyAscension()
{
    // (2026-11-30, docs/regions/ZEPHYROS-TOWER.md) On the Cloud Staircase's first tread: it carries him up to the tower.
    if(bCutscene || AscensionScene.IsValid()) return;
    bSceneHold=false; bCutscene=true;
    auto* Movement=GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    SetActorEnableCollision(false);
    bAscensionInput=false;
    if(auto* PC=Cast<APlayerController>(Controller)) { bAscensionInput=InputEnabled(); DisableInput(PC); }   // (2026-12-07: the pawn's input is never in the controller's stack, so the old test was always false and play stayed frozen on the platform)
    TalkingTo.Reset(); TalkLine=0;
    LayerTime=FadingLayerTime=-1; SlashHitAt=-1; bSlashQueued=bSlashHeld=false; RunWeight=SprintWeight=0;
    bSlideCamera=false; BodyPitch=0; WallSideTilt=0; bBodyQuatLive=bLegHeld=bMouthHeld=false; LadderIndex=-1;
    Gait=EGait::Idle; NextExhaleAt=1e9f;
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    SetClip(EClip::Idle,0,.2f);
    AscensionScene=AFeyAscension::Start(this);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_FEY_ASCENSION_BEGIN"));
}
void AChuckCharacter::EndFeyAscension(const FVector& At, float Yaw)
{
    const int32 KeptSanity=Sanity;
    const float KeptStamina=Stamina, KeptLock=StaminaLockUntil;
    bCutscene=false;
    SetActorEnableCollision(true);
    ResetAtLocation(At);
    SetActorRotation(FRotator(0,Yaw,0)); Recenter();
    Sanity=KeptSanity; Stamina=KeptStamina; StaminaLockUntil=KeptLock;
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    NextExhaleAt=GetWorld()->GetTimeSeconds()+8.f;
    if(auto* PC=Cast<APlayerController>(Controller)) if(bAscensionInput) EnableInput(PC);
    AscensionScene.Reset();
    UE_LOG(LogTemp,Display,TEXT("CHUCK_FEY_ASCENSION_END at=%s"),*At.ToString());
}
void AChuckCharacter::BeginCityThrow(AFeyZephyros* Zephyros)
{
    // (2026-12-08) On Zephyros' desk, his lines said: he flings Chuck onward to the rainy city, out of his control.
    if(bCutscene || CityThrowScene.IsValid()) return;
    bSceneHold=false; bCutscene=true;
    auto* Movement=GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    SetActorEnableCollision(false);
    bAscensionInput=false;
    if(auto* PC=Cast<APlayerController>(Controller)) { bAscensionInput=InputEnabled(); DisableInput(PC); }
    TalkingTo.Reset(); TalkLine=0;
    LayerTime=FadingLayerTime=-1; SlashHitAt=-1; bSlashQueued=bSlashHeld=false; RunWeight=SprintWeight=0;
    bSlideCamera=false; BodyPitch=0; WallSideTilt=0; bBodyQuatLive=bLegHeld=bMouthHeld=false; LadderIndex=-1;
    Gait=EGait::Idle; AstralPhase=EAstral::None; NextExhaleAt=1e9f;
    if(bAstralHidden) SetAstralHidden(false);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    GetMesh()->SetVisibility(true,true);   // (the play camera's too-close check may have hidden him at the desk)
    SetClip(EClip::Idle,0,.2f);
    CityThrowScene=ACityThrow::Start(this,Zephyros);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_CITY_THROW_BEGIN"));
}
void AChuckCharacter::BeginDesertArrival()
{
    // (2026-12-17) Through the portal over the table map: down the portal's light, out of the desert's sky (DesertArrival.cpp).
    if(bCutscene || DesertArrivalScene.IsValid()) return;
    bSceneHold=false; bCutscene=true;
    auto* Movement=GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    SetActorEnableCollision(false);
    bAscensionInput=false;
    if(auto* PC=Cast<APlayerController>(Controller)) { bAscensionInput=InputEnabled(); DisableInput(PC); }
    TalkingTo.Reset(); TalkLine=0;
    LayerTime=FadingLayerTime=-1; SlashHitAt=-1; bSlashQueued=bSlashHeld=false; RunWeight=SprintWeight=0;
    bSlideCamera=false; BodyPitch=0; WallSideTilt=0; bBodyQuatLive=bLegHeld=bMouthHeld=false; LadderIndex=-1;
    Gait=EGait::Idle; AstralPhase=EAstral::None; NextExhaleAt=1e9f;
    if(bAstralHidden) SetAstralHidden(false);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    GetMesh()->SetVisibility(true,true);
    SetClip(EClip::FallFlail,0,.2f);
    DesertArrivalScene=ADesertArrival::Start(this);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_DESERT_ARRIVAL_BEGIN scene=%d"),DesertArrivalScene.IsValid());
}
void AChuckCharacter::DesertSkyDrop(const FVector& V)
{
    // Out of the sky: his own movement again, turning end over end down onto the slipface (UpdateThrown crash-lands him and
    // gets him up); his input still waits for the scene's end.
    bCutscene=false; SetActorEnableCollision(true);
    auto* Movement=GetCharacterMovement();
    const FVector D=V.GetSafeNormal2D().IsNearlyZero()?GetActorForwardVector():V.GetSafeNormal2D();
    const FVector Axis=FVector::CrossProduct(FVector::UpVector,D).GetSafeNormal();
    SpinAxis=Axis.IsNearlyZero()?FVector::RightVector:Axis; SpinRate=4.5f; SpinAngle=0; BodyQuat=FQuat::Identity; BodyQuatFrom=BodyQuat; bBodyQuatLive=true;
    bLegHeld=bMouthHeld=false; bRunJump=bSprintLeap=false; DodgeBufferedAt=AirJumpPressedAt=-1e3f;
    Movement->SetMovementMode(MOVE_Falling); Movement->Velocity=V;
    Gait=EGait::Thrown; ThrownPhase=EThrown::Flight; ThrownClock=0; ThrowPrevVel=V;
    SetActorRotation(FRotator(0,D.Rotation().Yaw+180.f,0));
    SetClip(EClip::Tumble,0,.1f);
    PreviousMotionLocation=GetActorLocation();
}
void AChuckCharacter::EndDesertArrival()
{
    bCutscene=false; SetActorEnableCollision(true);
    NextExhaleAt=GetWorld()->GetTimeSeconds()+8.f;
    if(auto* PC=Cast<APlayerController>(Controller)) { if(bAscensionInput) EnableInput(PC); PC->SetViewTargetWithBlend(this,1.2f,VTBlend_EaseInOut,2.f); }
    DesertArrivalScene.Reset();
    UE_LOG(LogTemp,Display,TEXT("CHUCK_DESERT_ARRIVAL_END at=%s"),*GetActorLocation().ToCompactString());
}
void AChuckCharacter::TakeForScene()
{
    if(RideMount.IsValid() || TrikeMount.IsValid() || JellyMount.IsValid() || SkateMount.IsValid()) { const FVector At=GetActorLocation(); ResetAtLocation(At); }
    bSceneHold=false; bCutscene=true; bSprinting=false;
    auto* Movement=GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    if(bIsCrouched) { GetCapsuleComponent()->SetCapsuleSize(15.f,32.5f); bIsCrouched=false; }
    Movement->bWantsToCrouch=false;
    SetActorEnableCollision(false);
    bAscensionInput=false;
    if(auto* PC=Cast<APlayerController>(Controller)) { bAscensionInput=InputEnabled(); DisableInput(PC); }
    TestHold=FVector::ZeroVector; TalkingTo.Reset(); TalkLine=0;
    LayerTime=FadingLayerTime=-1; SlashHitAt=-1; bSlashQueued=bSlashHeld=false; RunWeight=SprintWeight=0;
    bSlideCamera=false; BodyPitch=0; WallSideTilt=0; bBodyQuatLive=bLegHeld=bMouthHeld=false; LadderIndex=-1; CrawlPhase=0;
    Gait=EGait::Idle; AstralPhase=EAstral::None; NextExhaleAt=1e9f;
    if(bAstralHidden) SetAstralHidden(false);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    GetMesh()->SetVisibility(true,true);
}
void AChuckCharacter::BeginDesertBlast(ADesertTrio* Trio)
{
    if(bCutscene || BlastScene.IsValid()) return;
    TakeForScene();
    BlastScene=ADesertBlast::StartBlast(this,Trio);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_DESERT_BLAST_BEGIN scene=%d"),BlastScene.IsValid());
}
void AChuckCharacter::BeginDocksReturn()
{
    if(bCutscene || BlastScene.IsValid()) return;
    TakeForScene(); SetClip(EClip::Idle,0,0.f);
    BlastScene=ADesertBlast::StartReturn(this);
}
void AChuckCharacter::EndDocksReturn(const FVector& At,float Yaw)
{
    // on the docks, playable, with what he had; none of the first morning's tips over again
    const int32 KeptSanity=Sanity;
    bCutscene=false; bDemoEnded=false;
    SetActorEnableCollision(true);
    ResetAtLocation(At); SetActorRotation(FRotator(0,Yaw,0)); Recenter();
    Sanity=KeptSanity;
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    NextExhaleAt=GetWorld()->GetTimeSeconds()+8.f;
    if(auto* PC=Cast<APlayerController>(Controller))
    {
        if(bAscensionInput) EnableInput(PC);
        PC->SetControlRotation(FRotator(-10.f,Yaw,0.f));
        PC->SetViewTargetWithBlend(this,1.4f,VTBlend_EaseInOut,2.f);
        if(auto* Hud=Cast<ADockHUD>(PC->GetHUD())) Hud->ReviewTutorial(~0u);
    }
    BlastScene.Reset();
}
void AChuckCharacter::EndCityThrow()
{
    // By the curbside bin, the rainy city's first spot, playable; his sanity whole again (he re-formed there).
    const float KeptStamina=Stamina, KeptLock=StaminaLockUntil;
    if(!ACitySetting::Get(GetWorld())) ACitySetting::Enter(GetWorld());
    bCutscene=false; bDemoEnded=false;
    SetActorEnableCollision(true);
    if(bAstralHidden) SetAstralHidden(false);
    ResetAtLocation(CitySpawn());
    SetActorRotation(FRotator(0,CitySpawnYaw(),0)); Recenter();
    Sanity=MaxSanity; Stamina=KeptStamina; StaminaLockUntil=KeptLock;
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    NextExhaleAt=GetWorld()->GetTimeSeconds()+8.f;
    if(auto* PC=Cast<APlayerController>(Controller)) { if(bAscensionInput) EnableInput(PC); PC->SetViewTarget(this); }
    CityThrowScene.Reset();
    UE_LOG(LogTemp,Display,TEXT("CHUCK_CITY_HANDOFF playable=1 at=%s sanity=%d"),*CityLocal(GetActorLocation()).ToCompactString(),Sanity);
}
void AChuckCharacter::EndFeyRiver()
{
    // On the pond's south shore where the river left him, playable, his sanity and stamina as they were.
    const int32 KeptSanity=Sanity;
    const float KeptStamina=Stamina, KeptLock=StaminaLockUntil;
    if(!AFeywildSetting::Get(GetWorld())) AFeywildSetting::Enter(GetWorld());
    bCutscene=false; bDemoEnded=false;
    SetActorEnableCollision(true);
    ResetAtLocation(FeywildArrival());
    SetActorRotation(FRotator(0,FeywildArrivalYaw(),0)); Recenter();
    Sanity=KeptSanity; Stamina=KeptStamina; StaminaLockUntil=KeptLock;
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    NextExhaleAt=GetWorld()->GetTimeSeconds()+8.f;
    if(auto* PC=Cast<APlayerController>(Controller)) EnableInput(PC);
    FeyRiverScene.Reset();
    UE_LOG(LogTemp,Display,TEXT("CHUCK_FEYWILD_HANDOFF playable=1 at=%s sanity=%d"),*FeyLocal(GetActorLocation()).ToString(),Sanity);
}
void AChuckCharacter::EndFallCutscene()
{
    // The cinematic is finished before the preview helper hides its stage.
    // Reuse its isolated-world setup, then restore gameplay without refilling state.
    const int32 KeptSanity=Sanity;
    const float KeptStamina=Stamina, KeptLock=StaminaLockUntil;
    AChultLanding::EnterPreview(GetWorld());
    bCutscene=false;
    bDemoEnded=false;
    SetActorEnableCollision(true);
    ResetAtLocation(AChultLanding::Entrance());
    Sanity=KeptSanity; Stamina=KeptStamina; StaminaLockUntil=KeptLock;
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-32.5f),FRotator::ZeroRotator);
    NextExhaleAt=GetWorld()->GetTimeSeconds()+8.f;
    if(auto* PC=Cast<APlayerController>(Controller))
    {
        EnableInput(PC);
        PC->SetViewTarget(this);
    }
    FallScene.Reset();
    UE_LOG(LogTemp,Display,TEXT("CHUCK_CHULT_HANDOFF playable=1 at=%s sanity=%d stamina=%.3f"),*GetActorLocation().ToString(),Sanity,Stamina);
}
void AChuckCharacter::UpdateCutscenePose(float DeltaSeconds)
{
    auto* Anim=GetChuckAnim();
    if(!Anim || Clips.Contains(nullptr)) return;
    FadeWeight=FMath::Max(0.f,FadeWeight-FadeRate*DeltaSeconds);
    FChuckAnimParams& P=Anim->Params;
    P=FChuckAnimParams();
    P.ClipA=Clips[static_cast<int32>(Base)]; P.TimeA=BaseTime; P.PeriodA=Period(Base); P.bSnapshotB=false;
    P.ClipB=FadeWeight>0 ? Clips[static_cast<int32>(Fading)] : nullptr; P.TimeB=FadingTime; P.PeriodB=Period(Fading); P.WeightB=FadeWeight;
    // No paw locks or foot IK: he is carried across kilometres, and the floor he lands on is flat.
}
void AChuckCharacter::Quit()
{
    if(bDemoEnded) UE_LOG(LogTemp,Display,TEXT("CHUCK_DEMO_EXIT escape=1"));
    UKismetSystemLibrary::QuitGame(this, Cast<APlayerController>(Controller), EQuitPreference::Quit, false);
}
void AChuckCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!TestHold.IsNearlyZero()) { SetTestStickWorld(TestHold); AddMovementInput(TestHold, 1.f, true); }   // (tests: a held stick)
    if (bTitlePose) { UpdateTitlePose(DeltaSeconds); return; }   // (the start screen)
    auto* PC=Cast<APlayerController>(Controller);
    if(bDemoEnded)
    {
        if(PC && PC->WasInputKeyJustPressed(EKeys::Escape)) Quit();
        return;
    }
    if(bSceneHold)
    {
        UpdateCutscenePose(DeltaSeconds);
        return;
    }
    if(bCutscene)
    {
        if(PC && PC->WasInputKeyJustPressed(EKeys::Escape) && FallScene.IsValid()) FallScene->Skip();
        else if(PC && PC->WasInputKeyJustPressed(EKeys::Escape) && HellFallScene.IsValid()) HellFallScene->Skip();
        else if(PC && PC->WasInputKeyJustPressed(EKeys::Escape) && FeyRiverScene.IsValid()) FeyRiverScene->Skip();
        else if(PC && PC->WasInputKeyJustPressed(EKeys::Escape) && AscensionScene.IsValid()) AscensionScene->Skip();
        else if(PC && PC->WasInputKeyJustPressed(EKeys::Escape) && CityThrowScene.IsValid()) CityThrowScene->Skip();
        else if(PC && PC->WasInputKeyJustPressed(EKeys::Escape) && DesertArrivalScene.IsValid()) DesertArrivalScene->Skip();
        else if(PC && PC->WasInputKeyJustPressed(EKeys::Escape) && BlastScene.IsValid()) BlastScene->Skip();
        UpdateCutscenePose(DeltaSeconds);
        UpdateExhale(DeltaSeconds);
        return;
    }
    const FVector DemoPosition=GetActorLocation();
    const auto* Mode=GetWorld()->GetAuthGameMode<ADockGameMode>();
    // Preserve legacy traversal verification; the isolated demo test uses
    // the real player path, including an actual sky fall and Escape input.
    if((!Mode || !Mode->IsRunningVerification()) && IsWithinDockPantry(DemoPosition)
        && DemoPosition.Z<-440.f && DockPantryHoleAt(FVector2D(DemoPosition.X,DemoPosition.Y))==2
        && GetCharacterMovement()->IsFalling())
    {
        UE_LOG(LogTemp,Display,TEXT("CHUCK_DEMO_END sky=1 at=%s"),*DemoPosition.ToString());
        BeginFallCutscene();
        return;
    }
    // The sewer's NPC-only floor over the Astral openings is not there for him.
    if (!bIgnoringAstralFloor)
        if (UPrimitiveComponent* AstralFloor = DockSewerAstralFloor())
        {
            GetCapsuleComponent()->IgnoreComponentWhenMoving(AstralFloor, true);
            bIgnoringAstralFloor = true;
        }
    // Remember entry before a fall leaves the valid tunnel footprint. Surface
    // travel/reset clears it, so later dock deaths still use the dock spawn.
    if(GetActorLocation().Z>=-100) bSewerRespawn=false;
    else if(IsWithinDockSewer(GetActorLocation())) bSewerRespawn=true;
    if(IsWithinDockPantry(GetActorLocation()) && GetActorLocation().Z<-150) bPantryRespawn=true;
    else if(GetActorLocation().Z>=-100 && !IsWithinDockPantry(GetActorLocation())) bPantryRespawn=false;
    UpdateCamera(DeltaSeconds);
    if (bSlideCamera) HoldSlideCamera();
    // When collision pulls the lens inside Chuck, avoid an obstructing head/jacket.
    GetMesh()->SetVisibility(!bAstralHidden && FVector::Dist(Camera->GetComponentLocation(),GetActorLocation()) > FMath::Lerp(70.f, 30.f, CrawlCam),true);
    if (Gait == EGait::Ride) { UpdateRide(DeltaSeconds); return; }   // (on the great hare: it moves him)
    if (Gait == EGait::Trike) { UpdateTrike(DeltaSeconds); return; }   // (on the city's tricycle: it carries him)
    if (Gait == EGait::Skate) { UpdateSkate(DeltaSeconds); return; }   // (on the desert's sand skate)
    if (Gait == EGait::JellyHang) { UpdateJellyHang(DeltaSeconds); return; }   // (hanging from a jellyfish: it carries him)
    if (Gait != EGait::Vortex && CanEnterVortex()) BeginVortex();
    if (Gait == EGait::Vortex) { UpdateVortex(DeltaSeconds); UpdateExhale(DeltaSeconds); return; }   // (Zephyros' tower: the wind carries him)
    UpdateMotion(DeltaSeconds);
    UpdateExhale(DeltaSeconds);
    // (The temple's sanctum, enlarged on 2026-10-23, has its floor below this line: it is not off the world.)
    // Never left inside one of the sanctum's piers (user 2026-11-12: thrown into one by the beholder's blast, he was
    // held in it by its walls).
    if (bChultRespawn && (InChultTempleSanctum(GetActorLocation()) || InChultTempleRubble(GetActorLocation())) && !IsInGrip())
    {
        FVector Out = GetActorLocation();
        if (ChultTempleSanctumPushOutOfPier(Out, GetCapsuleComponent()->GetScaledCapsuleRadius()))
        {
            SetActorLocation(Out, false, nullptr, ETeleportType::TeleportPhysics);
            if (Gait == EGait::Hang || Gait == EGait::Climb || Gait == EGait::WallRun || Gait == EGait::WallSide) { Gait = EGait::Air; GetCharacterMovement()->SetMovementMode(MOVE_Falling); }
            ++PierPushOuts;
        }
    }
    // Off the canyon bridge into the gorge (user 2026-11-12: "let him fall for a bit before dying"): past the line he
    // keeps falling, the view held at the lip watching him drop away, for GorgeFallTime or until he strikes something.
    FVector GorgeBank;
    const bool bGorge = bChultRespawn && !IsAstral() && ChultBridgeRespawn(GetActorLocation(), GorgeBank);
    if (bGorge && GetActorLocation().Z < -100)
    {
        if (GorgeFallClock < 0.f)
        {
            GorgeFallClock = 0.f;
            if (!bSlideCamera)
            {
                SavedCameraRelative = Camera->GetRelativeLocation(); SavedCameraRotation = Camera->GetRelativeRotation();
                SlideCameraAt = Camera->GetComponentLocation(); bSlideCamera = true;
            }
            UE_LOG(LogTemp, Display, TEXT("CHUCK_GORGE_FALL_BEGIN at=%s"), *GetActorLocation().ToString());
        }
        GorgeFallClock += DeltaSeconds;
        const bool bStruck = GetCharacterMovement()->IsMovingOnGround() && GorgeFallClock > .2f;
        if (GorgeFallClock >= GorgeFallTime || bStruck || GetActorLocation().Z < -4000)
        {
            UE_LOG(LogTemp, Display, TEXT("CHUCK_GORGE_FALL_END after_s=%.2f z=%.0f struck=%d"), GorgeFallClock, GetActorLocation().Z, bStruck ? 1 : 0);
            GorgeFallClock = -1.f;
            FallToDeath();
        }
    }
    else if (GetActorLocation().Z < -100 && !IsWithinDockSewer(GetActorLocation()) && !InCitySewer(GetActorLocation()) && !InCityManhole(GetActorLocation(), true) && !IsWithinDockPantry(GetActorLocation()) && !InChultTempleSanctum(GetActorLocation()) && !InChultTempleRubble(GetActorLocation()) && !(InDesert(GetActorLocation()) && GetActorLocation().Z > -1500.f && !(GetActorLocation().Z < -700.f && Desert::Tear(DesertLocal(GetActorLocation()).X, DesertLocal(GetActorLocation()).Y) > .5f))) FallToDeath();   /* (12-17: or 7 m down in a tear or scar) */   // (the desert: its cove and oasis pool lie under -1 m)
    // Into the city sewer's water (2026-12-09, CITY.md: a fall hazard, no swimming): an Astral death.
    else if (CitySewerWaterSwallows(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()))) FallToDeath();
    // Into one of the day city's floating Astral blocks (2026-12-14, the user: fall hazards): an Astral death.
    else if (!IsAstral() && CityFloatingAstralSwallows(GetActorLocation(), GetCapsuleComponent()->GetScaledCapsuleHalfHeight())) { UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_FLOATING_ASTRAL_DEATH at=%s"), *GetActorLocation().ToString()); FallToDeath(); }
    // Down into one of the Astral ruptures round the jungle wreck (2026-10-18): an Astral death.
    else if (bChultRespawn && ChultWreckRuptureSwallows(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()))) FallToDeath();
    // Off the temple well's stair into its pit, or into the pier hall's rift (2026-10-20): Astral.
    else if (bChultRespawn && ChultTempleInteriorSwallows(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()))) FallToDeath();
    // Over the ship's side into the sea (2026-11-01): Astral, back at the start of the space he went over from.
    else if (ShipSeaSwallows(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()))) FallToDeath();
    // Into the Astral rupture over the companion hatch in the ship's storm (2026-11-04): Astral, back on deck.
    else if (ShipRuptureSwallows(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()))) FallToDeath();
    // Into Phlegethos's molten lake (2026-11-14): Astral, back at the start of the stretch.
    else if (PhlegethosLavaSwallows(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()))
          || DesertLavaSwallows(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()))) FallToDeath();
}

// ------------------------------------------------------------------ riding the great hare (2026-11-25; FeyHare.h)
bool AChuckCharacter::CanBeginRide() const
{
    if (bCutscene || bSceneHold || bDemoEnded || IsTalking() || IsAstral() || bPendingVanish || RideMount.IsValid() || JellyMount.IsValid() || TrikeMount.IsValid() || SkateMount.IsValid()) return false;
    // (2026-12-06, the user: "make it for our fey wild mounts where jumping at them also lets you mount them") In the air
    // from his own jump, for a moment: a calm hare or a jellyfish he jumps at takes him there.
    if (Gait == EGait::Air && GetCharacterMovement()->IsFalling() && GetWorld() && GetWorld()->GetTimeSeconds() < JumpMountUntil && !bWallJumpFlight) return true;
    if (!GetCharacterMovement()->IsMovingOnGround()) return false;
    return Gait == EGait::Idle || Gait == EGait::Start || Gait == EGait::Loop || Gait == EGait::Stop || Gait == EGait::Turn || Gait == EGait::Land || Gait == EGait::Strafe;
}
AFeyHare* AChuckCharacter::GetMountPrompt() const
{
    return CanBeginRide() ? AFeyHare::MountPrompt(this) : nullptr;
}
bool AChuckCharacter::IsRideMounting() const
{
    return IsRiding() && Base == EClip::Mount;
}
bool AChuckCharacter::BeginRide(AFeyHare* Hare)
{
    if (!Hare || !CanBeginRide()) return false;
    auto* Movement = GetCharacterMovement();
    if (IsSprinting()) EndSprint(false);
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = bSlashHeld = false; RunWeight = SprintWeight = 0;
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    SetActorEnableCollision(false);
    RideMount = Hare; RideClock = 0.f; RideIdle = 0.f; bRunHeld = false; bRideThrown = false;
    RideFrom = GetMesh()->GetComponentLocation();
    RideStartYaw = static_cast<float>(GetActorRotation().Yaw);
    AddTickPrerequisiteActor(Hare);
    Gait = EGait::Ride;
    SetClip(EClip::Mount, 0, .12f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_RIDE_BEGIN at=%s"), *GetActorLocation().ToCompactString());
    return true;
}
/** Off a mount over its head: tumbling end over end along the throw, to crash-land (UpdateThrown) at no cost. */
void AChuckCharacter::ThrowFromMount(const FVector& Velocity)
{
    auto* Movement = GetCharacterMovement();
    const FVector D = Velocity.GetSafeNormal2D().IsNearlyZero() ? GetActorForwardVector() : Velocity.GetSafeNormal2D();
    const FVector Axis = FVector::CrossProduct(FVector::UpVector, D).GetSafeNormal();
    SpinAxis = Axis.IsNearlyZero() ? FVector::RightVector : Axis;
    SpinRate = 8.f; SpinAngle = 0; BodyQuat = FQuat::Identity; BodyQuatFrom = BodyQuat; bBodyQuatLive = true; bLegHeld = false;
    SetActorLocation(GetActorLocation() + FVector(0, 0, 10.f), false, nullptr, ETeleportType::TeleportPhysics);
    Movement->SetMovementMode(MOVE_Falling);
    Movement->Velocity = Velocity;
    Gait = EGait::Thrown; ThrownPhase = EThrown::Flight; ThrownClock = 0; ThrowPrevVel = Velocity;
    bRideThrown = true;
    BiteImmuneUntil = GetWorld()->GetTimeSeconds() + .6f;
    SetActorRotation(FRotator(0, D.Rotation().Yaw + 180.f, 0));
    SetClip(EClip::Tumble, 0, .1f);
    ++Throws;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_RIDE_THROWN velocity=%s"), *Velocity.ToCompactString());
}
void AChuckCharacter::EndRide(bool bThrown, const FVector& Velocity)
{
    if (Gait != EGait::Ride) return;
    AFeyHare* Hare = RideMount.Get();
    if (Hare) RemoveTickPrerequisiteActor(Hare);
    RideMount.Reset();
    auto* Movement = GetCharacterMovement();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    SetActorEnableCollision(true);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -Half), FRotator::ZeroRotator);
    bRunJump = bSprintLeap = false; RunWeight = SprintWeight = 0;
    if (bThrown) ThrowFromMount(Velocity);
    else
    {
        // Slid off sideways onto the ground beside it (its left, else its right, else behind it), where he fits.
        FVector At = GetActorLocation();
        if (Hare)
        {
            const FVector Centre = Hare->GetActorLocation();
            const FVector Left = -Hare->GetActorRightVector(), Back = -Hare->GetActorForwardVector();
            FCollisionQueryParams Q(SCENE_QUERY_STAT(ChuckRideOff), false, this); Q.AddIgnoredActor(Hare);
            for (const FVector& Way : {Left, -Left, Back, Left + Back})
            {
                const FVector Try = Centre + Way.GetSafeNormal2D() * (AFeyHare::Radius + GetCapsuleComponent()->GetScaledCapsuleRadius() + 30.f);
                FHitResult Floor;
                if (!GetWorld()->LineTraceSingleByChannel(Floor, Try + FVector(0, 0, 80.f), Try - FVector(0, 0, 200.f), ECC_Visibility, Q) || Floor.ImpactNormal.Z < .6f) continue;
                const FVector Stand = Floor.ImpactPoint + FVector(0, 0, Half + 2.f);
                if (GetWorld()->OverlapAnyTestByChannel(Stand, FQuat::Identity, ECC_Pawn, GetCapsuleComponent()->GetCollisionShape(), Q)) continue;
                At = Stand; break;
            }
        }
        SetActorLocationAndRotation(At, FRotator(0, GetActorRotation().Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
        Movement->SetMovementMode(MOVE_Falling);
        Movement->Velocity = FVector::ZeroVector;
        Gait = EGait::Air;
        SetClip(EClip::JumpLoop, 0, .12f);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_RIDE_OFF at=%s"), *At.ToCompactString());
    }
    PreviousMotionLocation = GetActorLocation();
    RideDraw = 0.f;
}
void AChuckCharacter::UpdateRide(float DeltaSeconds)
{
    AFeyHare* Hare = RideMount.Get();
    const float Now = GetWorld()->GetTimeSeconds();
    // His Sanity gone (a lash), or the hare gone: off it (the vanish follows on the ground).
    if (!Hare || (bPendingVanish && Now >= PendingVanishAt)) { EndRide(false, FVector::ZeroVector); return; }
    RideClock += DeltaSeconds;
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FQuat Seat = Hare->GetSeatQuat();
    const FVector MeshAt = Hare->GetSeat() + Seat.RotateVector(FVector(0, 0, -AFeyHare::SeatZ));
    const FRotator Yaw(0, Hare->GetActorRotation().Yaw, 0);
    const float MountTime = Clips[static_cast<int32>(EClip::Mount)] ? Clips[static_cast<int32>(EClip::Mount)]->GetPlayLength() : .8f;
    if (Base == EClip::Mount)
    {
        // Up its side in an arc, turned to sit as it faces (Tools/build_chuck_v1.py, mount: seated by u = 1).
        const float U = FMath::SmoothStep(.18f, .66f, RideClock);
        FVector P = FMath::Lerp(RideFrom, MeshAt, U); P.Z += 16.f * FMath::Sin(PI * U);
        const FQuat R = FQuat::Slerp(FRotator(0, RideStartYaw, 0).Quaternion(), Seat, FMath::SmoothStep(.1f, .6f, RideClock));
        SetActorLocationAndRotation(P + FVector(0, 0, Half), Yaw, false, nullptr, ETeleportType::TeleportPhysics);
        GetMesh()->SetWorldLocationAndRotation(P, R);
        BaseTime = RideClock;
        if (RideClock >= MountTime) { SetClip(EClip::RideSit, 0, .2f); UE_LOG(LogTemp, Display, TEXT("CHUCK_RIDE_SEATED")); }
    }
    else
    {
        SetActorLocationAndRotation(MeshAt + FVector(0, 0, Half), Yaw, false, nullptr, ETeleportType::TeleportPhysics);
        GetMesh()->SetWorldLocationAndRotation(MeshAt, Seat);
        BaseTime += DeltaSeconds;
    }
    // Letting go of the stick a moment ends the bound (as his own run ends when he stops).
    if (StickWorld().Size() < .1f) { RideIdle += DeltaSeconds; if (RideIdle > .4f) bRunHeld = false; } else RideIdle = 0.f;
    RideDraw = FMath::FInterpTo(RideDraw, Hare->GetBoundWeight(), DeltaSeconds, 2.f);
    UpdateRidePose(DeltaSeconds);
}
void AChuckCharacter::UpdateRidePose(float DeltaSeconds)
{
    auto* Anim = GetChuckAnim();
    if (!Anim || Clips.Contains(nullptr)) return;
    FadeWeight = FMath::Max(0.f, FadeWeight - FadeRate * DeltaSeconds);
    FChuckAnimParams& P = Anim->Params;
    P = FChuckAnimParams();
    P.ClipA = Clips[static_cast<int32>(Base)]; P.TimeA = BaseTime; P.PeriodA = Period(Base); P.bSnapshotB = false;
    P.ClipB = FadeWeight > 0 ? Clips[static_cast<int32>(Fading)] : nullptr; P.TimeB = FadingTime; P.PeriodB = Period(Fading); P.WeightB = FadeWeight;
    // Seated: the bound over the sit by the hare's speed, at its own phase.
    if (Base == EClip::RideSit && RideMount.IsValid())
    {
        UAnimSequence* Bound = Clips[static_cast<int32>(EClip::RideBound)];
        P.ClipRun = Bound; P.PeriodRun = Bound->GetPlayLength(); P.TimeRun = RideMount->GetPhase() * P.PeriodRun;
        P.WeightRun = FMath::Clamp(RideMount->GetBoundWeight() * 1.2f, 0.f, 1.f); P.bRunOnA = true;
    }
    // (2026-12-12) on the tricycle: his paws closed over its grips
    P.GripWeight = 0.f;
    if (Gait == EGait::Trike && TrikeMount.IsValid())
    {
        FVector L, R, F, U;
        TrikeMount->GetGrips(L, R, F, U);
        const FTransform& M = GetMesh()->GetComponentTransform();
        P.GripCS[0] = M.InverseTransformPosition(L); P.GripCS[1] = M.InverseTransformPosition(R);
        P.GripFwdCS = M.InverseTransformVectorNoScale(F); P.GripUpCS = M.InverseTransformVectorNoScale(U);
        P.GripWeight = FMath::Clamp(RideClock / TrikeMountTime, 0.f, 1.f);
    }
}

// ------------------------------------------------------------------ the city's tricycle (2026-12-10; CityTrike.h)
ACityTrike* AChuckCharacter::GetTrikePrompt() const
{
    return CanBeginRide() ? ACityTrike::MountPrompt(this) : nullptr;
}
bool AChuckCharacter::BeginTrike(ACityTrike* Trike)
{
    if (!Trike || !CanBeginRide()) return false;
    auto* Movement = GetCharacterMovement();
    if (IsSprinting()) EndSprint(false);
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = bSlashHeld = false; RunWeight = SprintWeight = 0;
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    SetActorEnableCollision(false);
    TrikeMount = Trike; RideClock = 0.f; RideIdle = 0.f; bRunHeld = false;
    RideFrom = GetMesh()->GetComponentLocation();
    RideStartYaw = static_cast<float>(GetActorRotation().Yaw);
    AddTickPrerequisiteActor(Trike);
    Gait = EGait::Trike;
    SetClip(EClip::TrikePedal, Trike->GetCrankPhase() * Period(EClip::TrikePedal), .25f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TRIKE_BEGIN at=%s"), *GetActorLocation().ToCompactString());
    return true;
}
void AChuckCharacter::EndTrike()
{
    if (Gait != EGait::Trike) return;
    ACityTrike* Trike = TrikeMount.Get();
    if (Trike) RemoveTickPrerequisiteActor(Trike);
    TrikeMount.Reset();
    auto* Movement = GetCharacterMovement();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    SetActorEnableCollision(true);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -Half), FRotator::ZeroRotator);
    bRunJump = bSprintLeap = false; RunWeight = SprintWeight = 0; bRunHeld = false;
    // Off onto his feet beside it (its left, else its right, else behind it), where he fits.
    FVector At = GetActorLocation();
    if (Trike)
    {
        const FVector Centre = Trike->GetActorLocation();
        const FVector Left = -Trike->GetActorRightVector(), Back = -Trike->GetActorForwardVector();
        FCollisionQueryParams Q(SCENE_QUERY_STAT(ChuckTrikeOff), false, this); Q.AddIgnoredActor(Trike);
        for (const FVector& Way : {Left, -Left, Back, Left + Back})
        {
            const FVector Try = Centre + Way.GetSafeNormal2D() * (ACityTrike::Radius + GetCapsuleComponent()->GetScaledCapsuleRadius() + 12.f);
            FHitResult Floor;
            if (!GetWorld()->LineTraceSingleByChannel(Floor, Try + FVector(0, 0, 60.f), Try - FVector(0, 0, 120.f), ECC_Visibility, Q) || Floor.ImpactNormal.Z < .6f) continue;
            const FVector Stand = Floor.ImpactPoint + FVector(0, 0, Half + 2.f);
            if (GetWorld()->OverlapAnyTestByChannel(Stand, FQuat::Identity, ECC_Pawn, GetCapsuleComponent()->GetCollisionShape(), Q)) continue;
            At = Stand; break;
        }
    }
    SetActorLocationAndRotation(At, FRotator(0, GetActorRotation().Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
    Movement->SetMovementMode(MOVE_Falling);
    Movement->Velocity = FVector::ZeroVector;
    Gait = EGait::Air;
    SetClip(EClip::JumpLoop, 0, .12f);
    PreviousMotionLocation = GetActorLocation();
    RideDraw = 0.f;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TRIKE_OFF at=%s"), *At.ToCompactString());
}
void AChuckCharacter::UpdateTrike(float DeltaSeconds)
{
    ACityTrike* Trike = TrikeMount.Get();
    const float Now = GetWorld()->GetTimeSeconds();
    if (!Trike || (bPendingVanish && Now >= PendingVanishAt)) { if (Trike) Trike->Dismount(); else EndTrike(); return; }
    RideClock += DeltaSeconds;
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FTransform Seat = Trike->GetSeatTransform();
    // onto the saddle in a short hop (a leg over), then carried on it
    const float Take = FMath::SmoothStep(0.f, TrikeMountTime, RideClock);
    FVector P = FMath::Lerp(RideFrom, Seat.GetLocation(), Take); P.Z += 10.f * FMath::Sin(PI * Take);
    const FQuat R = FQuat::Slerp(FRotator(0, RideStartYaw, 0).Quaternion(), Seat.GetRotation(), Take);
    SetActorLocationAndRotation(Seat.GetLocation() + FVector(0, 0, Half), FRotator(0, Trike->GetActorRotation().Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
    GetMesh()->SetWorldLocationAndRotation(P, R);
    BaseTime = Trike->GetCrankPhase() * Period(EClip::TrikePedal);
    // Letting go of the stick a moment ends the run (as his own run ends when he stops).
    if (StickWorld().Size() < .1f) { RideIdle += DeltaSeconds; if (RideIdle > .4f) bRunHeld = false; } else RideIdle = 0.f;
    UpdateRidePose(DeltaSeconds);
    // (the falls a ride would skip: off the world, into the sewer's water)
    const FVector Feet = GetActorLocation() - FVector(0, 0, Half);
    if ((GetActorLocation().Z < -100 && !InCitySewer(GetActorLocation())) || CitySewerWaterSwallows(Feet)) { Trike->Dismount(); FallToDeath(); }
}

// ------------------------------------------------------------------ the desert's sand skate (2026-12-29; SandSkate.h)
ASandSkate* AChuckCharacter::GetSkatePrompt() const
{
    return CanBeginRide() ? ASandSkate::MountPrompt(this) : nullptr;
}
bool AChuckCharacter::BeginSkate(ASandSkate* Skate)
{
    if (!Skate || !CanBeginRide()) return false;
    auto* Movement = GetCharacterMovement();
    if (IsSprinting()) EndSprint(false);
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = bSlashHeld = false; RunWeight = SprintWeight = 0;
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    SetActorEnableCollision(false);
    SkateMount = Skate; RideClock = 0.f; RideIdle = 0.f; bRunHeld = false; bRideThrown = false;
    RideFrom = GetMesh()->GetComponentLocation();
    RideStartYaw = static_cast<float>(GetActorRotation().Yaw);
    AddTickPrerequisiteActor(Skate);
    Gait = EGait::Skate;
    SetClip(EClip::SkateAir, 0, .12f);
    return true;
}
void AChuckCharacter::EndSkate(bool bThrown, const FVector& Velocity)
{
    if (Gait != EGait::Skate) return;
    if (ASandSkate* Skate = SkateMount.Get()) RemoveTickPrerequisiteActor(Skate);
    SkateMount.Reset();
    auto* Movement = GetCharacterMovement();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Feet = GetMesh()->GetComponentLocation();
    SetActorEnableCollision(true);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -Half), FRotator::ZeroRotator);
    bRunJump = bSprintLeap = false; RunWeight = SprintWeight = 0; bRunHeld = false; JumpMountUntil = -1.f;
    // Where his feet were, lifted clear of the slope.
    FVector At = Feet + FVector(0, 0, Half + 4.f); FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(ChuckSkateOff), false, this);
    if (GetWorld()->SweepSingleByChannel(Hit, At + FVector(0, 0, 60.f), At, FQuat::Identity, ECC_Pawn, GetCapsuleComponent()->GetCollisionShape(), Q) && !Hit.bStartPenetrating) At = Hit.Location + FVector(0, 0, 1.f);
    SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
    if (bThrown) ThrowFromMount(Velocity);
    else
    {
        const FVector Way = Velocity.GetSafeNormal2D();
        SetActorRotation(FRotator(0, Way.IsNearlyZero() ? GetActorRotation().Yaw : Way.Rotation().Yaw, 0));
        Movement->SetMovementMode(MOVE_Falling);
        Movement->Velocity = Velocity;
        Gait = EGait::Air;
        SetClip(EClip::JumpLoop, 0, .16f);
    }
    PreviousMotionLocation = GetActorLocation();
    RideDraw = 0.f;
}
void AChuckCharacter::UpdateSkate(float DeltaSeconds)
{
    ASandSkate* Skate = SkateMount.Get();
    const float Now = GetWorld()->GetTimeSeconds();
    if (!Skate || (bPendingVanish && Now >= PendingVanishAt)) { if (Skate) Skate->Dismount(); else EndSkate(false, FVector::ZeroVector); return; }
    RideClock += DeltaSeconds;
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    // side-on, his left foot forward: his mesh turned a quarter from the way it goes
    const FTransform Stand = Skate->GetStand();
    const FQuat R = Stand.GetRotation() * FQuat(FVector::ZAxisVector, HALF_PI);
    const float Take = FMath::Clamp(RideClock / SkateMountTime, 0.f, 1.f);
    FVector P = Stand.GetLocation(); FQuat Rt = R;
    if (Take < 1.f)   // a hop up onto its back
    {
        P = FMath::Lerp(RideFrom, P, Take); P.Z += 22.f * 4.f * Take * (1.f - Take);
        Rt = FQuat::Slerp(FRotator(0, RideStartYaw, 0).Quaternion(), R, FMath::SmoothStep(0.f, 1.f, Take));
    }
    // (his capsule stays about his middle: in a flip the camera follows that, not his feet)
    const FVector Middle = Stand.GetLocation() + Stand.GetRotation().GetUpVector() * Half;
    SetActorLocationAndRotation(Middle, FRotator(0, Skate->GetTravelYaw(), 0), false, nullptr, ETeleportType::TeleportPhysics);
    GetMesh()->SetWorldLocationAndRotation(P, Rt);
    const EClip Want = Take < 1.f || Skate->IsAirborne() ? (Skate->IsGrabbing() ? EClip::SkateGrab : EClip::SkateAir) : EClip::SkateStance;
    if (Want != Base) SetClip(Want, Want == EClip::SkateStance ? FMath::Fmod(Now, FMath::Max(Period(EClip::SkateStance), .1f)) : 0.f, Want == EClip::SkateStance ? .16f : Want == EClip::SkateGrab ? .18f : .2f);
    else BaseTime += DeltaSeconds;
    if (FadeWeight > 0) FadingTime += DeltaSeconds;
    if (StickWorld().Size() < .1f && !Skate->IsAirborne()) { RideIdle += DeltaSeconds; if (RideIdle > .8f) bRunHeld = false; } else RideIdle = 0.f;
    RideDraw = FMath::FInterpTo(RideDraw, FMath::GetMappedRangeValueClamped(FVector2f(300.f, 1200.f), FVector2f(.35f, 2.1f), Skate->GetSpeed()) + (Skate->IsVert() ? .5f : 0.f), DeltaSeconds, 1.8f);
    UpdateRidePose(DeltaSeconds);
    if (auto* Anim = GetChuckAnim(); Anim && !Clips.Contains(nullptr))
    {
        FChuckAnimParams& A = Anim->Params; UAnimSequence* Low = Clips[static_cast<int32>(EClip::SkateCrouch)];
        A.ClipRun = Low; A.PeriodRun = Low->GetPlayLength(); A.TimeRun = FMath::Fmod(Now, A.PeriodRun); A.WeightRun = Base == EClip::SkateStance ? Skate->GetKnees() : 0.f; A.bRunOnA = true;
    }
}

// ------------------------------------------------------------------ hanging from a Deepwood jellyfish (2026-11-26; FeyJelly.h)
AFeyJelly* AChuckCharacter::GetJellyPrompt() const
{
    return CanBeginRide() ? AFeyJelly::HoldPrompt(this) : nullptr;
}
bool AChuckCharacter::BeginJellyHang(AFeyJelly* Jelly)
{
    if (!Jelly || !CanBeginRide()) return false;
    auto* Movement = GetCharacterMovement();
    if (IsSprinting()) EndSprint(false);
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = bSlashHeld = false; RunWeight = SprintWeight = 0;
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    SetActorEnableCollision(false);
    JellyMount = Jelly; RideClock = 0.f; bRunHeld = false;
    RideFrom = GetMesh()->GetComponentLocation();
    RideStartYaw = static_cast<float>(GetActorRotation().Yaw);
    AddTickPrerequisiteActor(Jelly);
    Gait = EGait::JellyHang;
    // His brachiation hang (both paws overhead, legs dangling), posed by the swing as on a ring.
    SetClip(EClip::Swing, .5f * Clips[static_cast<int32>(EClip::Swing)]->GetPlayLength(), .3f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_JELLY_HOLD at=%s"), *GetActorLocation().ToCompactString());
    return true;
}
void AChuckCharacter::EndJellyHang(bool bShaken)
{
    if (Gait != EGait::JellyHang) return;
    AFeyJelly* Jelly = JellyMount.Get();
    if (Jelly) RemoveTickPrerequisiteActor(Jelly);
    JellyMount.Reset();
    auto* Movement = GetCharacterMovement();
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    SetActorEnableCollision(true);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -Half), FRotator::ZeroRotator);
    bRunJump = bSprintLeap = false; RunWeight = SprintWeight = 0;
    // He lets go (or is shaken off): down onto his feet, carrying a little of its way.
    FVector At = GetActorLocation();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(ChuckJellyOff), false, this); if (Jelly) Q.AddIgnoredActor(Jelly);
    if (GetWorld()->OverlapAnyTestByChannel(At, FQuat::Identity, ECC_Pawn, GetCapsuleComponent()->GetCollisionShape(), Q))
    {
        FHitResult Floor;
        if (GetWorld()->LineTraceSingleByChannel(Floor, At, At - FVector(0, 0, 400.f), ECC_Visibility, Q)) At = Floor.ImpactPoint + FVector(0, 0, Half + 2.f);
    }
    SetActorLocationAndRotation(At, FRotator(0, GetActorRotation().Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
    Movement->SetMovementMode(MOVE_Falling);
    Movement->Velocity = Jelly ? Jelly->GetDriftVelocity() * FVector(.5f, .5f, 0.f) : FVector::ZeroVector;
    Gait = EGait::Air;
    SetClip(EClip::JumpLoop, 0, .15f);
    PreviousMotionLocation = GetActorLocation();
    RideDraw = 0.f;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_JELLY_OFF shaken=%d at=%s"), bShaken ? 1 : 0, *At.ToCompactString());
}
void AChuckCharacter::UpdateJellyHang(float DeltaSeconds)
{
    AFeyJelly* Jelly = JellyMount.Get();
    const float Now = GetWorld()->GetTimeSeconds();
    if (!Jelly || (bPendingVanish && Now >= PendingVanishAt)) { if (Jelly) Jelly->Release(false); else EndJellyHang(false); return; }
    RideClock += DeltaSeconds;
    const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    // Paws at its grip, his body pitched back to hang straight under it (the swing clip's rest), then swung with it.
    const FVector Forward = FRotator(0, Jelly->GetFacingYaw(), 0).Vector();
    const FQuat Rest(FVector::CrossProduct(Forward, FVector::UpVector).GetSafeNormal(), FMath::Atan2(ChuckClipData::SwingGripX, ChuckClipData::SwingGripZ - 32.5f));
    const FQuat MeshQ = Jelly->GetSwingQuat() * Rest * FRotator(0, Jelly->GetFacingYaw(), 0).Quaternion();
    const FVector MeshAt = Jelly->GetGrip() - MeshQ.RotateVector(FVector(ChuckClipData::SwingGripX, 0.f, ChuckClipData::SwingGripZ));
    const float Take = FMath::SmoothStep(0.f, .35f, RideClock);   // (reaching up and taking hold)
    const FVector P = FMath::Lerp(RideFrom, MeshAt, Take);
    const FQuat R = FQuat::Slerp(FRotator(0, RideStartYaw, 0).Quaternion(), MeshQ, Take);
    SetActorLocationAndRotation(Jelly->GetGrip() - FVector(0, 0, AFeyJelly::PawsUp - Half), FRotator(0, Jelly->GetFacingYaw(), 0), false, nullptr, ETeleportType::TeleportPhysics);
    GetMesh()->SetWorldLocationAndRotation(P, R);
    const float Length = Clips[static_cast<int32>(EClip::Swing)] ? Clips[static_cast<int32>(EClip::Swing)]->GetPlayLength() : 1.f;
    BaseTime = (FMath::Clamp(Jelly->GetSwingForwardDeg() / ChuckClipData::SwingMaxAngle, -1.f, 1.f) + 1.f) * .5f * Length;
    RideDraw = FMath::FInterpTo(RideDraw, Jelly->GetSpeedFraction() * .8f, DeltaSeconds, 2.f);
    UpdateRidePose(DeltaSeconds);
}

// ------------------------------------------------------------------ carried in Zephyros' vortex (2026-12-06; ChuckClimbable.h)
bool AChuckCharacter::IsActionHeld(FName Action) const
{
    const auto* PC = Cast<APlayerController>(Controller);
    if (!PC || !PC->PlayerInput) return false;
    for (const FInputActionKeyMapping& Mapping : PC->PlayerInput->GetKeysForAction(Action))
        if (PC->IsInputKeyDown(Mapping.Key)) return true;
    return false;
}
bool AChuckCharacter::CanEnterVortex() const
{
    const FChuckWindColumn* W = GetChuckWindColumn();
    if (!W || bCutscene || bSceneHold || bDemoEnded || IsTalking() || IsAstral() || IsHelpless() || bPendingVanish || IsRiding() || RideMount.IsValid() || JellyMount.IsValid()) return false;
    if (!(Gait == EGait::Idle || Gait == EGait::Start || Gait == EGait::Loop || Gait == EGait::Stop || Gait == EGait::Turn || Gait == EGait::Air || Gait == EGait::Land || Gait == EGait::Strafe)) return false;
    const FVector At = GetActorLocation();
    return FVector2D(At.X - W->Base.X, At.Y - W->Base.Y).Size() < W->Radius - 10.f && At.Z > W->Base.Z - 50.f && At.Z < W->TopZ + 400.f;
}
void AChuckCharacter::BeginVortex()
{
    auto* Movement = GetCharacterMovement();
    if (IsSprinting()) EndSprint(false);
    LayerTime = FadingLayerTime = -1; SlashHitAt = -1; bSlashQueued = bSlashHeld = false; RunWeight = SprintWeight = 0;
    bRunJump = bSprintLeap = false; bWallJumpFlight = false;
    Movement->SetMovementMode(MOVE_Flying);
    Gait = EGait::Vortex; VortexClock = 0.f; ++VortexEntries;
    // Caught: the jump's float, slowed (UpdateVortex keeps it turning over slowly).
    SetClip(EClip::JumpLoop, 0, .3f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_VORTEX_IN at=%s vz=%.0f"), *GetActorLocation().ToCompactString(), Movement->Velocity.Z);
}
void AChuckCharacter::EndVortex(const FVector& FlingDir)
{
    if (Gait != EGait::Vortex) return;
    auto* Movement = GetCharacterMovement();
    Movement->SetMovementMode(MOVE_Falling);
    Movement->Velocity.Z = FMath::Min(Movement->Velocity.Z, 120.);
    // (2026-12-07, the user: to the bookshelves by jumping out of the vortex) Rising (Jump held) out of its side, the wind flings
    // him out in a long arc, about 9 m: onto a shelf, the desk, a high top, if he leaves at the right height and place.
    if (!FlingDir.IsNearlyZero())
    {
        Movement->Velocity = FlingDir.GetSafeNormal2D() * VortexFlingSpeed + FVector(0, 0, VortexFlingUp);
        ++VortexFlings;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_VORTEX_FLING n=%d at=%s dir=%s"), VortexFlings, *GetActorLocation().ToCompactString(), *FlingDir.GetSafeNormal2D().ToCompactString());
    }
    Gait = EGait::Air;
    AirApexZ = static_cast<float>(GetActorLocation().Z);
    PreviousMotionLocation = GetActorLocation();
    SetClip(EClip::JumpLoop, 0, .2f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_VORTEX_OUT at=%s"), *GetActorLocation().ToCompactString());
}
void AChuckCharacter::UpdateVortex(float DeltaSeconds)
{
    const FChuckWindColumn* W = GetChuckWindColumn();
    auto* Movement = GetCharacterMovement();
    if (!W || IsHelpless() || bPendingVanish) { EndVortex(); return; }
    if (Movement->MovementMode != MOVE_Flying) Movement->SetMovementMode(MOVE_Flying);
    ConsumeMovementInputVector();   // (the wind moves him, not the walk)
    VortexClock += DeltaSeconds;
    const FVector At = GetActorLocation();
    const FVector Off(At.X - W->Base.X, At.Y - W->Base.Y, 0.);
    const float R = static_cast<float>(Off.Size());
    // The stick (camera-relative) drifts him across; let go, the wind draws him back toward its middle and turns him round it.
    FVector Want = TestHold;
    if (Want.IsNearlyZero())
    {
        const FRotator View(0, ViewYaw, 0);
        Want = View.Vector() * InputForward + FRotationMatrix(View).GetUnitAxis(EAxis::Y) * SideInput();
    }
    Want = Want.GetClampedToMaxSize(1.);
    const float Up = bTestVortexLift ? TestVortexLift : (IsActionHeld(TEXT("Jump")) ? 1.f : 0.f) - (IsActionHeld(TEXT("Dodge")) ? 1.f : 0.f);
    // Out of its side: gravity again; rising and pushing out, flung (EndVortex).
    if (R > W->Radius + 15.f)
    {
        const FVector OutDir = Off / FMath::Max(1., static_cast<double>(R));
        const bool bFling = Up > 0.f && Want.SizeSquared() > .25 && FVector::DotProduct(Want.GetSafeNormal2D(), OutDir) > .3;
        EndVortex(bFling ? Want.GetSafeNormal2D() : FVector::ZeroVector);   // (the way he pushes: aimed)
        return;
    }
    FVector HWant = Want * 300.;
    if (Want.SizeSquared() < .01) HWant = -Off * .6;
    HWant += FVector(-Off.Y, Off.X, 0.).GetSafeNormal() * 45. * FMath::Clamp(R / 120.f, 0.f, 1.f);
    FVector V = Movement->Velocity;
    const FVector H = FMath::VInterpTo(FVector(V.X, V.Y, 0.), HWant, DeltaSeconds, 4.f);
    // Up and down: Jump held rises, Roll held sinks; neither, he hangs in it, bobbing. A fall into it is caught.
    const float VzWant = Up > 0 ? 680.f * Up : Up < 0 ? 620.f * Up : 22.f * FMath::Sin(VortexClock * 1.6f);
    float Vz = FMath::FInterpTo(static_cast<float>(V.Z), VzWant, DeltaSeconds, Up == 0 ? 2.6f : 3.5f);
    if (At.Z < W->BottomZ) Vz = FMath::Max(Vz, static_cast<float>(W->BottomZ - At.Z) * 3.f);
    if (At.Z > W->TopZ) Vz = FMath::Min(Vz, static_cast<float>(W->TopZ - At.Z) * 3.f);
    Movement->Velocity = FVector(H.X, H.Y, Vz);
    // He faces the way he drifts (held), else turns slowly with the wind.
    float Yaw = static_cast<float>(GetActorRotation().Yaw);
    if (Want.SizeSquared() > .04) Yaw = FMath::FixedTurn(Yaw, static_cast<float>(Want.Rotation().Yaw), 240.f * DeltaSeconds);
    else Yaw += 25.f * DeltaSeconds;
    SetActorRotation(FRotator(0, Yaw, 0));
    // The jump's float, turning over slowly; faster as he rises.
    if (Base != EClip::JumpLoop) SetClip(EClip::JumpLoop, 0, .25f);
    BaseTime += DeltaSeconds * (Up > 0 ? .8f : .45f);
    UpdateRidePose(DeltaSeconds);
}
