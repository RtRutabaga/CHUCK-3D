#include "SandSkate.h"
#include "ChuckCharacter.h"
#include "DesertLayout.h"
#include "DesertSand.h"
#include "DesertSetting.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ReferenceSkeleton.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

// The desert's sand skate (Claude, 2026-12-29). See SandSkate.h and docs/regions/SAND-SKATE.md.
FVector ASandSkate::TestStick = FVector::ZeroVector;
bool ASandSkate::bTestStick = false, ASandSkate::bTestRun = false;
ASandSkate::FTally ASandSkate::Tally;

namespace
{
    TArray<TWeakObjectPtr<ASandSkate>> GSkates;
    constexpr float SkG = 980.f;
    const TCHAR* SkBones[] = {TEXT("body"), TEXT("head"), TEXT("wing1_l"), TEXT("wing2_l"), TEXT("wing3_l"), TEXT("wing1_r"), TEXT("wing2_r"), TEXT("wing3_r"), TEXT("tail1"), TEXT("tail2"), TEXT("tail3"), TEXT("tail4"), TEXT("tail5"), TEXT("tail6")};
    // How each ground takes it: the edge's hold sideways (1/s), rolling drag (cm/s2) and drag by the square of the speed, turning (x),
    // how hard its wings drive it (x).
    struct FFeel { float Grip, Roll, Square, Turn, Drive; };
    const FFeel SkFeel[] = {{5.5f, 45.f, .00021f, 1.f, 1.f}, {5.5f, 45.f, .00021f, 1.f, 1.f}, {4.2f, 28.f, .00018f, .95f, 1.f}, {1.15f, 6.f, .00013f, .8f, .75f}, {8.f, 420.f, .0006f, .8f, .45f}};   // none, sand, snow, ice, hard
    FVector SkFlat(const FVector& V) { return FVector(V.X, V.Y, 0.); }
    FVector SkTangent(const FVector& V, const FVector& N) { return V - N * FVector::DotProduct(V, N); }
    float SkAngleAbout(const FVector& A, const FVector& B, const FVector& N) { return static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(FVector::CrossProduct(A, B), N), FVector::DotProduct(A, B)))); }
    // where they live (desert frame), and which way they lie
    struct FSkHome { float X, Y, Yaw; };
    const FSkHome SkHomes[] = {
        {-4150.f, 1950.f, 200.f},      // the hub's west, near the foot of the slipface he arrives on
        {1300.f, 1900.f, 40.f},        // the hub's pan
        {400.f, -2330.f, -14.f},       // the mouth of the hub's trough (Desert::TroughZ), the half pipe
        {1100.f, 7300.f, 90.f},        // the neck north
        {-10300.f, 700.f, 180.f},      // the cove
        {1900.f, -11600.f, 300.f},     // the ruins' pan
        {25300.f, 700.f, 0.f},         // E1, before the tear
        {118900.f, 1050.f, 20.f},      // the frozen world's snow
        {124700.f, 4350.f, -20.f},     // by its pool
    };
}

ASandSkate::ASandSkate()
{
    PrimaryActorTick.bCanEverTick = true;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;
    Body = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Root);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetCastShadow(true);
    for (int32& B : Bone) B = INDEX_NONE;
}

const TArray<TWeakObjectPtr<ASandSkate>>& ASandSkate::All()
{
    GSkates.RemoveAll([](const TWeakObjectPtr<ASandSkate>& E) { return !E.IsValid(); });
    return GSkates;
}

void ASandSkate::SpawnAll(ADesertSetting* Setting)
{
    UWorld* World = Setting ? Setting->GetWorld() : nullptr;
    if (!World) return;
    for (const TWeakObjectPtr<ASandSkate>& E : All()) if (E.IsValid() && E->GetWorld() == World) return;
    int32 N = 0;
    for (const FSkHome& H : SkHomes)
    {
        FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(SkateHome), false);
        const FVector Top = DesertWorld(FVector(H.X, H.Y, 4000.f));
        if (!World->LineTraceSingleByChannel(Hit, Top, Top - FVector(0, 0, 6000.f), ECC_Visibility, Q)) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_SKATE_NO_GROUND at=(%.0f,%.0f)"), H.X, H.Y); continue; }
        FActorSpawnParameters P; P.Owner = Setting; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if (ASandSkate* S = World->SpawnActor<ASandSkate>(Hit.ImpactPoint, FRotator(0, H.Yaw, 0), P)) { S->Home = Hit.ImpactPoint; S->HomeYaw = H.Yaw; S->ResetHome(); ++N; }
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SKATES n=%d of=%d"), N, int32(UE_ARRAY_COUNT(SkHomes)));
}

void ASandSkate::BeginPlay()
{
    Super::BeginPlay();
    GSkates.Add(this);
    Rand.Initialize(static_cast<int32>(GetUniqueID()));
    Clock = Rand.FRandRange(0.f, 20.f);
    USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Art/Desert/Skate/SK_SandSkate.SK_SandSkate"));
    if (Mesh)
    {
        Body->SetSkinnedAssetAndUpdate(Mesh);
        const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton(); const int32 N = Ref.GetNum();
        const TArray<FTransform>& L = Ref.GetRefBonePose(); RestT.SetNum(N); Parent.SetNum(N); Names.SetNum(N);
        for (int32 B = 0; B < N; ++B) { Parent[B] = Ref.GetParentIndex(B); Names[B] = Ref.GetBoneName(B); RestT[B] = Parent[B] >= 0 ? L[B] * RestT[Parent[B]] : L[B]; }
        bRig = true;
        for (int32 I = 0; I < BCount; ++I) { Bone[I] = Ref.FindBoneIndex(SkBones[I]); bRig &= Bone[I] != INDEX_NONE; }
        if (UMaterialInterface* M = Body->GetMaterial(0)) { Skin = UMaterialInstanceDynamic::Create(M, this); Body->SetMaterial(0, Skin); }
    }
    if (!bRig) UE_LOG(LogTemp, Warning, TEXT("CHUCK_SKATE_RIG_MISSING mesh=%d"), Mesh != nullptr);
    Attenuation = NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bAttenuate = true; Attenuation->Attenuation.bSpatialize = true;
    Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Attenuation->Attenuation.AttenuationShapeExtents = FVector(350.f, 0, 0); Attenuation->Attenuation.FalloffDistance = 1800.f;
    auto Loop = [this](const TCHAR* Path) -> UAudioComponent*
    {
        USoundWave* W = LoadObject<USoundWave>(nullptr, Path); if (!W) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_SKATE_SOUND_MISSING %s"), Path); return nullptr; }
        W->bLooping = true; auto* C = NewObject<UAudioComponent>(this); C->SetupAttachment(Root); C->bAutoActivate = false; C->bAutoDestroy = false; C->SetSound(W); C->AttenuationSettings = Attenuation; C->SetVolumeMultiplier(.001f); C->RegisterComponent(); return C;
    };
    SandLoop = Loop(TEXT("/Game/Art/Audio/SFX/SFX_DesertSlide_Loop.SFX_DesertSlide_Loop"));
    IceLoop = Loop(TEXT("/Game/Art/Audio/SFX/SFX_IceSlide_Loop.SFX_IceSlide_Loop"));
    AirLoop = Loop(TEXT("/Game/Art/Audio/SFX/SFX_FallWind_00.SFX_FallWind_00"));
    for (int32 I = 0; I < 8; ++I) if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_DesertPour_%02d.SFX_DesertPour_%02d"), I, I), nullptr, LOAD_NoWarn | LOAD_Quiet)) PourSounds.Add(S);
}

void ASandSkate::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Rider.IsValid()) Rider->EndSkate(false, FVector::ZeroVector);
    Rider.Reset(); GSkates.Remove(this);
    Super::EndPlay(Reason);
}

void ASandSkate::Place(const FVector& At, float Yaw)
{
    Pos = At; Vel = FVector::ZeroVector; bFrame = bAir = bVert = bCrouch = bGrab = bBrake = false; Charge = CrouchW = Lean = Squash = SquashV = FlipLeft = RevertLeft = 0.f; bGroove = false;
    const FFloor F = Under(At); if (F.bHit) { Pos = F.P; Up = F.N; Ground = F.Kind; } else Up = FVector::UpVector;
    Nose = SkTangent(FRotator(0, Yaw, 0).Vector(), Up).GetSafeNormal(); TravelYaw = LastNoseYaw = Yaw; Anchor = Pos;
    Show(0.f);
}

void ASandSkate::ResetHome()
{
    if (Rider.IsValid()) { AChuckCharacter* C = Rider.Get(); Rider.Reset(); if (C->GetSkateMount() == this) C->EndSkate(false, FVector::ZeroVector); }
    Place(Home, HomeYaw); Bury = 7.f; AwayTime = 0.f; SetState(EState::Rest, Rand.FRandRange(6.f, 16.f));
}

// ------------------------------------------------------------------ the ground
ASandSkate::FFloor ASandSkate::Under(const FVector& At, float Above, float Below) const
{
    FFloor F; FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(SkateGround), false, this);
    if (Rider.IsValid()) Q.AddIgnoredActor(Rider.Get());
    if (!GetWorld()->LineTraceSingleByChannel(H, At + FVector(0, 0, Above), At - FVector(0, 0, Below), ECC_Visibility, Q) || H.bStartPenetrating) return F;
    F.bHit = true; F.P = H.ImpactPoint; F.N = H.ImpactNormal; F.Kind = EGround::Hard;
    const UPrimitiveComponent* C = H.GetComponent();
    if (C && Cast<ADesertSetting>(C->GetOwner()))
    {
        if (C->ComponentHasTag(TEXT("Ice"))) F.Kind = EGround::Ice;
        else if (C->ComponentHasTag(TEXT("Snow"))) F.Kind = EGround::Snow;
        else if (C->ComponentHasTag(TEXT("Sand")))
        {
            const FVector L = DesertLocal(F.P);
            if (Desert::Fey(L.X, L.Y) <= .5f && Desert::Jungle(L.X, L.Y) <= .5f && Desert::Wood(L.X, L.Y) <= .5f) F.Kind = EGround::Sand;
        }
    }
    return F;
}

// the slope over its own length and width, not one triangle's
FVector ASandSkate::SmoothNormal(const FFloor& F) const
{
    const FVector A = SkTangent(Nose, F.N).GetSafeNormal(), S = FVector::CrossProduct(F.N, A);
    const FFloor X0 = Under(F.P - A * 26.f), X1 = Under(F.P + A * 26.f), Y0 = Under(F.P - S * 20.f), Y1 = Under(F.P + S * 20.f);
    if (!X0.bHit || !X1.bHit || !Y0.bHit || !Y1.bHit) return F.N;
    FVector N = FVector::CrossProduct(X1.P - X0.P, Y1.P - Y0.P).GetSafeNormal(); if (N.Z < 0) N = -N;
    return N.Z > .35 && FVector::DotProduct(N, F.N) > .6 ? N : F.N;
}

bool ASandSkate::Allowed(const FVector& World) const
{
    const FVector L = DesertLocal(World);
    if (L.X < 28600.f) return FMath::Max(Desert::Walk(L.X, L.Y), Desert::EastWalkE1(L.X, L.Y)) > -350.f && (L.X < 26000.f || Desert::Tear(L.X, L.Y) < .12f);
    // the frozen world, from the sand before it to its pass; not onto the rise where the dragon lies
    return L.X > 117150.f && L.X < 134600.f && L.Y > -2350.f && L.Y < 7000.f && FVector2D((L.X - 129400.f) / 760.f, (L.Y - 3900.f) / 900.f).Size() > 1.25f;
}

// ------------------------------------------------------------------ on and off
ASandSkate* ASandSkate::MountPrompt(const AChuckCharacter* Chuck)
{
    if (!Chuck) return nullptr;
    const FVector At = Chuck->GetActorLocation(); const float Feet = static_cast<float>(At.Z) - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    ASandSkate* Best = nullptr; float BestD = MountReach;
    for (const TWeakObjectPtr<ASandSkate>& E : All())
    {
        ASandSkate* S = E.Get(); if (!S || S->Rider.IsValid() || S->bAir || S->GetWorld() != Chuck->GetWorld()) continue;
        const float Dz = Feet - static_cast<float>(S->Pos.Z); if (Dz < -45.f || Dz > 130.f) continue;
        const float D = static_cast<float>(FVector::Dist2D(At, S->Pos)); if (D < BestD) { BestD = D; Best = S; }
    }
    return Best;
}

bool ASandSkate::Mount(AChuckCharacter* Chuck)
{
    if (!Chuck || Rider.IsValid() || !Chuck->BeginSkate(this)) return false;
    Rider = Chuck; ++Tally.Mounts; bCrouch = bGrab = false; Charge = 0.f; SquashV = -55.f; SetState(EState::Ridden); SeenGeneration = Chuck->GetResetGeneration();
    TravelYaw = static_cast<float>(Nose.Rotation().Yaw);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SKATE_MOUNT at=%s"), *DesertLocal(Pos).ToCompactString());
    return true;
}

void ASandSkate::Dismount(bool bBail)
{
    AChuckCharacter* Chuck = Rider.Get(); Rider.Reset(); bCrouch = bGrab = false; bVert = false; FlipLeft = 0.f; Anchor = Pos; AwayTime = 0.f;
    SetState(EState::Coast);
    if (!Chuck) return;
    FVector Out = Vel * (bBail ? .55f : .6f); Out = SkFlat(Out).GetClampedToMaxSize(bBail ? 520.f : 330.f) + FVector(0, 0, bBail ? 230.f : bAir ? FMath::Max(Vel.Z, 120.) : 170.f);
    if (bBail) { ++Tally.Bails; } else ++Tally.Dismounts;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SKATE_%s speed=%.0f at=%s"), bBail ? TEXT("BAIL") : TEXT("DISMOUNT"), GetSpeed(), *DesertLocal(Pos).ToCompactString());
    Chuck->EndSkate(bBail, Out);
}

void ASandSkate::Crouch(bool bDown)
{
    const float Now = GetWorld()->GetTimeSeconds();
    if (bDown) { bCrouch = true; return; }
    if (!bCrouch) return;
    bCrouch = false;
    if (bAir || State != EState::Ridden || Now - LandAt < .05f) { Charge = 0.f; return; }
    Launch(true, 290.f + 270.f * Charge); Charge = 0.f;
}

void ASandSkate::Flip()
{
    if (!bAir) { if (GetWorld()->GetTimeSeconds() - LandAt > .45f) Dismount(); return; }   // (pressed a moment late: not off it)
    if (FlipLeft > 0.f || AirLeft < .3f) return;
    const FVector S = Stick(); const FVector Way = SkFlat(Vel).Size() > 60. && !bVert ? SkFlat(Vel).GetSafeNormal() : AirOut;
    FlipDir = FVector::DotProduct(S, Way) > .35 ? 1.f : -1.f;   // forward pushed: over the nose
    FlipLeft = 360.f; ++Tally.Flips;
}

void ASandSkate::Grab(bool bDown) { bGrab = bDown; }

FVector ASandSkate::Stick() const
{
    FVector S = bTestStick ? TestStick : Rider.IsValid() ? Rider->GetRideStick() : FVector::ZeroVector; S.Z = 0.f;
    if (bFrame && !bTestStick && Rider.IsValid()) { if (S.Size() < .1f) bFrame = false; else S = FRotator(0, FMath::FindDeltaAngleDegrees(Rider->GetViewYaw(), FrameYaw), 0).RotateVector(S); }
    return S.GetClampedToMaxSize(1.f);
}

float ASandSkate::FollowView(float ViewYaw, float Dt) const
{
    const float V = static_cast<float>(SkFlat(Vel).Size()); const float Behind = FMath::FindDeltaAngleDegrees(ViewYaw, bFrame ? FrameYaw : TravelYaw);
    if (bFrame && FMath::Abs(Behind) < 28.f) bFrame = false;
    if (bAir || (V < 60.f && !bFrame)) return ViewYaw;
    // (riding toward the lens, on purpose, leaves it be, but for the way back down)
    const float W = bFrame ? 4.2f : 2.3f * FMath::Clamp((FMath::Cos(FMath::DegreesToRadians(Behind)) + .35f) / .8f, 0.f, 1.f) * FMath::Min(1.f, V / 350.f);
    return FRotator::NormalizeAxis(ViewYaw + Behind * FMath::Min(1.f, Dt * W));
}

// ------------------------------------------------------------------ riding
void ASandSkate::Ride(float Dt)
{
    const AChuckCharacter* Chuck = Rider.Get(); const bool bOn = Chuck && !Chuck->IsSkateMounting();
    const FVector S = bOn ? Stick() : FVector::ZeroVector; const bool bRun = bTestStick ? bTestRun : Chuck && Chuck->IsRunToggled();
    Charge = bCrouch && !bAir ? FMath::Min(1.f, Charge + Dt / .55f) : bAir ? Charge : 0.f;
    const int32 Steps = FMath::Clamp(FMath::CeilToInt(Dt / .0125f), 1, 8); const float H = FMath::Min(Dt, .1f) / Steps;
    for (int32 I = 0; I < Steps && State == EState::Ridden; ++I) { if (bAir) StepAir(H, S); else StepGround(H, S, bRun); }
    if (State != EState::Ridden) return;
    if (bAir) Predict();
    Tally.Top = FMath::Max(Tally.Top, GetSpeed());
    if (!bAir) Tally.GroundKinds |= 1 << int32(Ground);
    // the way it goes, for him and the camera: held through the air
    if (!bAir && SkFlat(Vel).Size() > 70.) TravelYaw = FMath::FixedTurn(TravelYaw, static_cast<float>(Vel.Rotation().Yaw), 520.f * Dt);
    else if (!bAir) TravelYaw = FMath::FixedTurn(TravelYaw, static_cast<float>(Nose.Rotation().Yaw), 300.f * Dt);
}

void ASandSkate::StepGround(float Dt, const FVector& S, bool bRun)
{
    const FFeel& K = SkFeel[int32(Ground)]; const bool bHard = Ground == EGround::Hard;
    const float Now = GetWorld()->GetTimeSeconds(), Push = static_cast<float>(S.Size());
    Nose = SkTangent(Nose, Up).GetSafeNormal(); float V = GetSpeed();
    // ---- its nose turned toward the stick; the faster, the wider
    float Turn = 0.f, Delta = 0.f; bBrake = false;
    if (RevertLeft > 0.f)   // (landed backward: it swings round under him, still going)
    {
        const float A = FMath::Min(RevertLeft, 620.f * Dt); RevertLeft -= A; Nose = FQuat(Up, FMath::DegreesToRadians(A * RevertDir)).RotateVector(Nose);
    }
    else if (Push > .1f)
    {
        const FVector Want = SkTangent(S, Up).GetSafeNormal(); Delta = SkAngleAbout(Nose, Want, Up);
        bBrake = FMath::Abs(Delta) > 125.f && V > 160.f;
        const float Rate = FMath::Lerp(250.f, 105.f, FMath::Clamp(V / 950.f, 0.f, 1.f)) * K.Turn * (bBrake ? 1.35f : 1.f);
        Turn = FMath::Clamp(Delta * 7.f, -Rate, Rate);
        Nose = FQuat(Up, FMath::DegreesToRadians(Turn * Dt)).RotateVector(Nose).GetSafeNormal();
    }
    TurnRate = FMath::FInterpTo(TurnRate, Turn, Dt, 9.f);
    // ---- driven along its nose, pulled down the slope
    const float Along = static_cast<float>(FVector::DotProduct(Vel, Nose));
    float Top = (bRun ? RunSpeed : CruiseSpeed) * (bCrouch ? 1.12f : 1.f); if (bHard) Top = 150.f;
    if (Push > .1f && !bBrake) Vel += Nose * (Push * (bRun ? 900.f : 620.f) * (bCrouch ? 1.15f : 1.f) * K.Drive * FMath::Clamp(FMath::Cos(FMath::DegreesToRadians(Delta)) * 1.5f, .2f, 1.f) * FMath::Clamp(1.f - Along / Top, 0.f, 1.f) * Dt);
    const FVector Pull = SkTangent(FVector(0, 0, -SkG), Up);
    const bool bHeld = Push < .1f && V < 45.f && Up.Z > .9f && Ground != EGround::Ice;   // (at rest on a gentle slope it stays)
    if (!bHeld) Vel += Pull * Dt;
    // ---- its edge: the sideways part of the way it goes turned into way ahead (a carve), or, past the edge's hold, scrubbed off (a skid)
    {
        const float A0 = static_cast<float>(FVector::DotProduct(Vel, Nose)); const FVector Side = Vel - Nose * A0; const float L0 = static_cast<float>(Side.Size());
        const float Grip = RevertLeft > 0.f ? .2f : K.Grip * (bBrake ? .8f : 1.f), L1 = L0 * FMath::Exp(-Grip * Dt);
        const float Carry = L0 < FMath::Abs(A0) * 1.2f ? .82f : .1f;
        const float A1 = (A0 < 0.f ? -1.f : 1.f) * FMath::Sqrt(A0 * A0 + Carry * (L0 * L0 - L1 * L1));
        Vel = Nose * A1 + (L0 > .01f ? Side * (L1 / L0) : FVector::ZeroVector);
        SkidW = FMath::FInterpTo(SkidW, FMath::Clamp(L0 / 380.f, 0.f, 1.f), Dt, 10.f);
        if (A1 < -30.f && RevertLeft <= 0.f && V > 120.f && FMath::Abs(A1) > L0) { RevertLeft = 180.f; RevertDir = Turn < 0.f ? -1.f : 1.f; }   // (sliding back down a face: it swings its nose downhill)
    }
    V = GetSpeed();
    if (V > .01f)
    {
        float Drag = K.Roll + K.Square * V * V + (Push < .1f ? 55.f * (Ground == EGround::Ice ? .2f : 1.f) : 0.f) + (bBrake ? 620.f * (Ground == EGround::Ice ? .3f : 1.f) : 0.f);
        if (!bHard && bCrouch) Drag *= .75f;
        if (bHard && V > 150.f) Drag += 700.f;
        Vel *= FMath::Max(0.f, V - Drag * Dt) / V;
    }
    if (bHeld) Vel *= FMath::Exp(-8.f * Dt);
    Vel = Vel.GetClampedToMaxSize(MaxSpeed);
    Shy(Dt);
    // ---- on
    FVector To = Pos + Vel * Dt;
    if (Bump(To, Dt)) return;
    const FFloor F = Under(To, 70.f, 400.f);
    // does the ground fall away faster than it would? (looked for a little way ahead, so that a crease in the sand does not throw it)
    V = GetSpeed();
    if (!F.bHit || To.Z - F.P.Z > 26.f) { Pos = To; Launch(false, 0.f); return; }
    if (V > 200.f)
    {
        constexpr float Look = .11f; const FVector A = To + Vel * Look - FVector(0, 0, .5f * SkG * Look * Look); const FFloor G = Under(A, 60.f, 400.f);
        if (!G.bHit ? !Allowed(A) : A.Z - G.P.Z > 13.f && G.N.Z > .3) { if (G.bHit) { Pos = To; Pos.Z = FMath::Max(Pos.Z, F.P.Z); Launch(false, 0.f); return; } }
    }
    const FVector N = SmoothNormal(F); const FVector Was = Up;
    Up = FMath::VInterpTo(Up, N, Dt, 22.f).GetSafeNormal(); Pos = F.P; Ground = F.Kind;
    // its way bent to the slope: kept through a curve, some of it lost in a sharp corner
    const FVector T = SkTangent(Vel, Up); const float Tl = static_cast<float>(T.Size());
    if (Tl > .01f) { const float Bend = Tl / FMath::Max(V, .01f); Vel = T * (FMath::Lerp(Tl, V, Bend > .85f ? 1.f : .4f) / Tl); }
    // pressed into it where the ground curves up under him (his knees give)
    const float Press = static_cast<float>(FVector::DotProduct(Up - Was, -Vel.GetSafeNormal())) / FMath::Max(Dt, .001f) * V; SquashV -= FMath::Clamp(Press, -1500.f, 1500.f) * .05f * Dt * 60.f * .05f;
    ShoveAt = Now;
}

void ASandSkate::Shy(float Dt)
{
    const float V = static_cast<float>(SkFlat(Vel).Size()); if (V < 5.f) return;
    const FVector D = SkFlat(Vel) / V; const float Reach = 70.f + V * .32f;
    auto Bad = [&](const FVector& Way, float R) { const FVector A = Pos + Way * R + FVector(0, 0, 20.f); return !Allowed(A) || !Under(A, 200.f, 900.f).bHit; };
    if (!Bad(D, Reach)) { ShyClock = FMath::Max(0.f, ShyClock - Dt); return; }
    if (ShyClock <= 0.f) { ++Tally.Shies; UE_LOG(LogTemp, Display, TEXT("CHUCK_SKATE_SHY at=%s"), *DesertLocal(Pos).ToCompactString()); }
    ShyClock = .5f;
    // it turns along the edge, whichever way is the more open, slowing; at the edge itself it stops
    const FVector Side(-D.Y, D.X, 0.f); const bool bL = !Bad((D + Side * 1.4f).GetSafeNormal(), Reach), bR = !Bad((D - Side * 1.4f).GetSafeNormal(), Reach);
    const float T = bL == bR ? 0.f : bL ? 1.f : -1.f;
    const FQuat Q(Up, T * FMath::DegreesToRadians(260.f) * Dt); Vel = Q.RotateVector(Vel); Nose = Q.RotateVector(Nose);
    Vel *= FMath::Max(0.f, 1.f - (900.f + V * 1.6f) * Dt / V);
    if (Bad(D, 45.f)) { Vel = FVector::ZeroVector; if (Rider.IsValid() && !Bad(-D, 80.f)) Vel = -D * 60.f; }
}

bool ASandSkate::Bump(FVector& To, float Dt)
{
    // a ball about his knees, ahead of it: rock, ruins, bodies
    const FVector Lift = Up * 40.f; FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(SkateWall), false, this); if (Rider.IsValid()) Q.AddIgnoredActor(Rider.Get());
    if (State == EState::Coast && StateTime < 1.5f) Q.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this, 0));   // (just off it: it slides on from under him)
    if (!GetWorld()->SweepSingleByChannel(H, Pos + Lift, To + Lift, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(23.f), Q)) return false;
    FVector N = H.ImpactNormal; if (H.bStartPenetrating) { N = H.Normal; To = Pos + N * FMath::Min(H.PenetrationDepth + 1.f, 12.f); }
    const bool bFloor = N.Z > .62 && !bAir;   // (only the ground rising)
    if (bFloor) return false;
    const FVector Side = SkFlat(N).GetSafeNormal(); if (Side.IsNearlyZero()) return false;
    const float Into = -static_cast<float>(FVector::DotProduct(Vel, Side)); if (Into <= 0.f) return false;
    ++Tally.Walls;
    if (Into > 680.f && Rider.IsValid()) { Vel += Side * Into * 1.35f; Vel *= .4f; Dismount(true); return true; }
    Vel += Side * Into * 1.15f; if (!H.bStartPenetrating) To = Pos + Vel * Dt * .5f;
    return false;
}

// ------------------------------------------------------------------ off the ground
void ASandSkate::Launch(bool bPop, float Pop)
{
    const float Now = GetWorld()->GetTimeSeconds(), V = GetSpeed();
    bAir = true; AirClock = 0.f; AirStart = Pos; AirTop = static_cast<float>(Pos.Z); LaunchSpeed = V; Spin = SpinRate = SpinAuto = 0.f; FlipLeft = 0.f; FlipAt = 0.f; RevertLeft = 0.f; bGroove = false;
    AirUp = Up; ++Tally.Launches;
    // up which slope? (the way up it, level)
    const FVector Rise = -SkFlat(Up).GetSafeNormal(); const float Climb = static_cast<float>(FVector::DotProduct(Vel, Rise)); const bool bSteep = Up.Z < .93f && Ground != EGround::Hard;
    AirOut = SkFlat(Vel).Size() > 40. ? SkFlat(Vel).GetSafeNormal() : SkFlat(Nose).GetSafeNormal();
    bVert = bPop && bSteep && Climb > 190.f;
    if (bPop)
    {
        PopAt = Now; FlickW = 1.f; ++Tally.Pops;
        Vel += (FVector::UpVector * .8f + Up * .2f).GetSafeNormal() * Pop;
        if (PourSounds.Num()) UGameplayStatics::PlaySoundAtLocation(this, PourSounds[Rand.RandRange(0, PourSounds.Num() - 1)], Pos, .3f, Rand.FRandRange(1.1f, 1.3f), 0.f, Attenuation);
        if (ADesertSandFx* Fx = ADesertSandFx::Get(GetWorld(), false)) if (Ground != EGround::Hard) Fx->Burst(Pos, 22, 130.f, 2, 60.f, Vel * .15f);
    }
    if (bVert)
    {
        // out of the pipe: what carried it on over the crest carries it up instead, less a share, and it comes back down just
        // inside the lip; its way along the crest stays
        ++Tally.Verts; AirOut = Rise;
        Vel.Z = FMath::Min(1150., FMath::Sqrt(FMath::Square(FMath::Max(Vel.Z, 0.)) + .55 * Climb * Climb));
        const float Time = 2.f * static_cast<float>(Vel.Z) / SkG;
        Vel -= Rise * FVector::DotProduct(Vel, Rise); Vel -= Rise * (70.f / FMath::Max(Time, .4f));
        // it turns half round on the way, toward the side it was already going
        const FVector Right(-Rise.Y, Rise.X, 0.f); const float Drift = static_cast<float>(FVector::DotProduct(Vel, Right)); SpinDir = Drift < -20.f ? -1.f : 1.f;
    }
    Pos += FVector(0, 0, 2.f);
    AirFrom = FRotationMatrix::MakeFromXZ(Nose, Up).ToQuat(); AirLen = AirLeft = 1.f; Predict(); AirLen = FMath::Max(.15f, AirLeft);
    UE_LOG(LogTemp, Verbose, TEXT("CHUCK_SKATE_LAUNCH pop=%d vert=%d speed=%.0f vz=%.0f len=%.2f"), bPop, bVert, V, Vel.Z, AirLen);
}

// where and when it comes down (the arc followed until it meets ground)
void ASandSkate::Predict()
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(SkateArc), false, this); if (Rider.IsValid()) Q.AddIgnoredActor(Rider.Get());
    FVector A = Pos + FVector(0, 0, 3.f), V = Vel; AirLeft = 3.f; LandN = FVector::UpVector; constexpr float H = .09f;
    for (float T = 0.f; T < 3.f; T += H)
    {
        const FVector B = A + V * H - FVector(0, 0, .5f * SkG * H * H); FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit, A, B, ECC_Visibility, Q) && Hit.ImpactNormal.Z > .4 && V.Z < 300.) { AirLeft = T + H * Hit.Time; LandN = Hit.ImpactNormal; return; }
        A = B; V.Z -= SkG * H;
    }
}

void ASandSkate::StepAir(float Dt, const FVector& S)
{
    AirClock += Dt; AirLeft = FMath::Max(0.f, AirLeft - Dt); AirTop = FMath::Max(AirTop, static_cast<float>(Pos.Z));
    // ---- left and right spin it; let go near the ground, it comes round to the nearest way that lands well
    const FVector Right(-AirOut.Y, AirOut.X, 0.f); const float Side = static_cast<float>(FVector::DotProduct(S, Right));
    const bool bSpin = FMath::Abs(Side) > .3f && AirClock > .06f;
    SpinRate = FMath::FInterpTo(SpinRate, bSpin ? Side * 440.f : 0.f, Dt, bSpin ? 6.f : 3.f);
    Spin += SpinRate * Dt;
    if (!bSpin && AirLeft < .55f) { const float Near = FMath::RoundToFloat(Spin / 180.f) * 180.f; Spin = FMath::FInterpTo(Spin, Near, Dt, FMath::Clamp(4.f / FMath::Max(AirLeft, .1f), 5.f, 20.f)); }
    if (bVert) { const float U = FMath::Clamp(AirClock / FMath::Max(AirClock + AirLeft, .1f), 0.f, 1.f); SpinAuto = 180.f * SpinDir * FMath::SmoothStep(.12f, .88f, U); }
    if (FlipLeft > 0.f) { const float R = FMath::Clamp(FlipLeft / FMath::Max(AirLeft - .1f, .22f), 430.f, 900.f) * Dt; FlipLeft = FMath::Max(0.f, FlipLeft - R); }
    // ---- the arc, a little steered
    if (!bVert) Vel += S * 110.f * Dt;
    Vel.Z -= SkG * Dt;
    const FVector Ahead = Pos + SkFlat(Vel) * .25f;
    if (!Allowed(Ahead)) { if (ShyClock <= 0.f) ++Tally.Shies; ShyClock = .5f; Vel.X *= FMath::Exp(-14.f * Dt); Vel.Y *= FMath::Exp(-14.f * Dt); }
    FVector To = Pos + Vel * Dt;
    if (Bump(To, Dt)) return;
    // ---- down?
    if (AirClock > .05f)
    {
        FFloor F = Under(To, 40.f, 30.f);
        if (F.bHit && To.Z <= F.P.Z + 1.f && (FVector::DotProduct(Vel, F.N) < 0. || To.Z < F.P.Z - 4.f)) { Land(F); return; }
    }
    Pos = To;
    if (AirClock > 6.f || DesertLocal(Pos).Z < -1500.f) { AChuckCharacter* C = Rider.Get(); Dismount(); if (C) C->FallToDeath(); ResetHome(); }   // (never meant to happen: off the world)
}

void ASandSkate::Land(const FFloor& F)
{
    const float Now = GetWorld()->GetTimeSeconds(), V = GetSpeed(); const FVector N = SmoothNormal(F); const float Hit = -static_cast<float>(FVector::DotProduct(Vel, N));
    const bool bWasVert = bVert; bAir = bVert = false; LandAt = Now; Pos = F.P; Ground = F.Kind; ++Tally.Landings;
    const float Rose = AirTop - static_cast<float>(AirStart.Z);
    Tally.LastAir = AirClock; Tally.LastHeight = Rose; Tally.LastSpin = Spin; Tally.LastDrift = static_cast<float>(FVector::DotProduct(Pos - AirStart, AirOut)); Tally.LastIn = LaunchSpeed;
    Tally.Air = FMath::Max(Tally.Air, AirClock); Tally.Height = FMath::Max(Tally.Height, Rose); Tally.Spin = FMath::Max(Tally.Spin, FMath::Abs(Spin));
    if (ADesertSandFx* Fx = ADesertSandFx::Get(GetWorld(), false)) if (Ground != EGround::Hard) Fx->Land(Pos, FMath::Clamp(Hit * Hit / (2.f * SkG), 10.f, 420.f));
    // ---- which way up is it, and which way round?
    if (FlipLeft > 75.f && FlipLeft < 300.f && AirClock > .25f && Rider.IsValid()) { Up = N; Nose = SkTangent(Nose, N).GetSafeNormal(); Vel = SkTangent(Vel, N) * .5f; FlipLeft = 0.f; Dismount(true); return; }   // (on his head)
    FlipLeft = 0.f;
    const FQuat Q = FQuat(AirUp, FMath::DegreesToRadians(Spin + SpinAuto)) * AirFrom; FVector Was = SkTangent(Q.GetForwardVector(), N).GetSafeNormal();
    // ---- its speed down the slope: a good landing on a steep face keeps nearly all of it, one on the flat only what it had along it
    FVector T = SkTangent(Vel, N); float Tl = static_cast<float>(T.Size()); const float Steep = FMath::Clamp((1.f - static_cast<float>(N.Z)) / .15f, 0.f, 1.f);
    if (bWasVert && Steep > .3f) { const FVector Down = SkTangent(FVector(0, 0, -1), N).GetSafeNormal(); const FVector Along = T - Down * FVector::DotProduct(T, Down); const float D = FMath::Max(float(FVector::DotProduct(T, Down)), .88f * V * FMath::Lerp(.7f, 1.f, Steep)); T = Down * D + Along * .9f; Tl = static_cast<float>(T.Size()); bFrame = true; FrameYaw = static_cast<float>(T.Rotation().Yaw); TravelYaw = FrameYaw; }
    else if (Tl > .01f) { const float Keep = Tl + .4f * Steep * (V - Tl); T *= Keep / Tl; Tl = Keep; }
    Vel = T.GetClampedToMaxSize(MaxSpeed); Up = N; Nose = Was; Tally.LastOut = GetSpeed();
    if (Tl > 90.f)
    {
        const float E = SkAngleAbout(Was, T.GetSafeNormal(), N);
        if (FMath::Abs(E) > 118.f) { ++Tally.Reverts; RevertLeft = FMath::Abs(E); RevertDir = E < 0.f ? -1.f : 1.f; }   // backward: it swings round
        else if (FMath::Abs(E) < 50.f) Nose = T.GetSafeNormal();
    }
    SquashV -= FMath::Clamp(Hit * .32f, 0.f, 260.f); SpinRate = 0.f;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SKATE_LAND air=%.2f rose=%.0f spin=%.0f vert=%d drift=%.0f in=%.0f out=%.0f ground=%d"), AirClock, Rose, Spin, bWasVert, Tally.LastDrift, LaunchSpeed, GetSpeed(), int32(Ground));
}

// ------------------------------------------------------------------ left to itself
void ASandSkate::Idle(float Dt)
{
    const AChuckCharacter* Player = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); const float Away = Player ? static_cast<float>(FVector::Dist(Player->GetActorLocation(), Pos)) : 1e9f;
    StateTime += Dt; float Want = 7.f;
    if (bAir)   // left in the air: down it comes
    {
        Vel.Z -= SkG * Dt; Vel.X *= FMath::Exp(-1.5f * Dt); Vel.Y *= FMath::Exp(-1.5f * Dt); FVector To = Pos + Vel * Dt; Bump(To, Dt); const FFloor F = Under(To, 60.f, 30.f);
        Up = FMath::VInterpTo(Up, FVector::UpVector, Dt, 4.f).GetSafeNormal();
        if (F.bHit && To.Z <= F.P.Z + 1.f) { bAir = false; Pos = F.P; Up = F.N; Ground = F.Kind; Nose = SkTangent(FRotator(0, TravelYaw, 0).Vector(), Up).GetSafeNormal(); Vel = SkTangent(Vel, Up) * .6f; if (ADesertSandFx* Fx = ADesertSandFx::Get(GetWorld(), false)) Fx->Land(Pos, 120.f); }
        else Pos = To;
        if (StateTime > 6.f) ResetHome();
        return;
    }
    float Sp = 0.f; FVector Way = SkFlat(Nose).GetSafeNormal();
    if (State == EState::Coast)
    {
        Sp = FMath::Max(0.f, GetSpeed() - 380.f * Dt); Want = 3.f; if (GetSpeed() > 20.f) Way = SkFlat(Vel).GetSafeNormal();
        if (Sp < 10.f && StateTime > 1.5f) SetState(EState::Rest, Rand.FRandRange(8.f, 18.f));
    }
    else if (State == EState::Glide)
    {
        const FVector To = SkFlat(Goal - Pos); Want = 4.5f; const float D = static_cast<float>(To.Size());
        if (D < 40.f || StateTime > 9.f || Away < 420.f) SetState(EState::Rest, Rand.FRandRange(10.f, 24.f));
        else { Way = FMath::VInterpNormalRotationTo(Way, To / D, Dt, 70.f); Sp = FMath::FInterpTo(GetSpeed(), FMath::Min(150.f, D * 1.4f), Dt, 2.f); }
    }
    else if (Player && Away < 650.f && !Player->IsRiding())
    {
        // he is near: up out of the sand a little, and it turns its side to him (somewhere to step on)
        Want = 2.f; const FVector To = SkFlat(Player->GetActorLocation() - Pos).GetSafeNormal(), A(-To.Y, To.X, 0.f), B = -A; if (Away > 130.f) Way = FMath::VInterpNormalRotationTo(Way, FVector::DotProduct(Way, A) > FVector::DotProduct(Way, B) ? A : B, Dt, 40.f);
    }
    else if (StateTime > StateLen)
    {
        SetState(EState::Rest, Rand.FRandRange(8.f, 20.f));
        for (int32 I = 0; I < 5; ++I)
        {
            const FVector P = Anchor + FRotator(0, Rand.FRandRange(0.f, 360.f), 0).Vector() * Rand.FRandRange(250.f, 850.f); const FFloor F = Under(P, 500.f, 500.f), M = Under((P + Pos) * .5f, 500.f, 500.f);
            if (Allowed(P) && F.bHit && M.bHit && F.Kind != EGround::Hard && M.Kind != EGround::Hard && F.N.Z > .95) { Goal = F.P; SetState(EState::Glide); break; }
        }
    }
    if (Sp > 0.f && !Allowed(Pos + Way * 90.f)) Sp = 0.f;
    Vel = Way * Sp; FVector To = Pos + Vel * Dt; if (Sp > 0.f) { const FVector V0 = Vel; Bump(To, Dt); if (Vel != V0) { To = Pos; Vel = FVector::ZeroVector; } }
    const FFloor F = Under(To, 90.f, 300.f);
    if (F.bHit && F.N.Z > .6) { Pos = F.P; Up = FMath::VInterpTo(Up, SmoothNormal(F), Dt, 8.f).GetSafeNormal(); Ground = F.Kind; Vel = SkTangent(Vel, Up); } else Vel = FVector::ZeroVector;
    Nose = SkTangent(Way, Up).GetSafeNormal(); TravelYaw = static_cast<float>(Nose.Rotation().Yaw); TurnRate = FMath::FInterpTo(TurnRate, 0.f, Dt, 4.f);
    if (Ground == EGround::Ice || Ground == EGround::Hard) Want = 0.f;
    Bury = FMath::FInterpTo(Bury, Want, Dt, 1.6f);
    // left far from home, and him gone: it swims back where it lives
    AwayTime = FVector::Dist2D(Pos, Home) > 1200. && Away > 5000.f ? AwayTime + Dt : 0.f; if (AwayTime > 30.f) ResetHome();
}

// ------------------------------------------------------------------ the frame
void ASandSkate::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    AChuckCharacter* Player = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (Player && Player->GetResetGeneration() != SeenGeneration)
    {
        const bool bFirst = SeenGeneration == MAX_uint32; SeenGeneration = Player->GetResetGeneration();
        if (!bFirst) { Rider.Reset(); ResetHome(); }   // (he died, or was moved: every one is back where it lives)
    }
    if (Rider.IsValid() && Rider->GetSkateMount() != this) { Rider.Reset(); SetState(EState::Coast); }
    const float Dt = FMath::Min(DeltaSeconds, .1f); Clock += Dt;
    const bool bFar = !Rider.IsValid() && (!Player || FVector::Dist(Player->GetActorLocation(), Pos) > 9000.);
    if (Body->IsVisible() == bFar) Body->SetVisibility(!bFar);
    if (bFar && !bAir) { AwayTime += Dt; if (AwayTime > 30.f && FVector::Dist2D(Pos, Home) > 1200.) ResetHome(); if (SandLoop && SandLoop->IsPlaying()) SandLoop->Stop(); if (IceLoop && IceLoop->IsPlaying()) IceLoop->Stop(); if (AirLoop && AirLoop->IsPlaying()) AirLoop->Stop(); return; }
    if (State == EState::Ridden) { Bury = FMath::FInterpTo(Bury, 0.f, Dt, 7.f); Ride(Dt); } else Idle(Dt);
    CrouchW = FMath::FInterpTo(CrouchW, State != EState::Ridden ? 0.f : bAir ? FMath::Clamp(1.f - AirLeft / .22f, 0.f, .5f) : bCrouch ? 1.f : FMath::Clamp(GetSpeed() / RunSpeed - .55f, 0.f, .35f), Dt, bCrouch ? 9.f : 6.f);
    // his knees: a spring under his weight
    { const int32 Steps = FMath::Max(1, FMath::CeilToInt(Dt / .01f)); const float H = Dt / Steps; for (int32 I = 0; I < Steps; ++I) { SquashV += (-Squash * 190.f - SquashV * 17.f) * H; Squash = FMath::Clamp(Squash + SquashV * H, -9.f, 3.f); } }
    Effects(Dt);
    Show(Dt);
}

FQuat ASandSkate::BoardQuat() const
{
    if (!bAir || State != EState::Ridden)
    {
        const FQuat Q = FRotationMatrix::MakeFromXZ(Nose, Up).ToQuat();
        return Q * FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-Lean));
    }
    // in the air: from how it left, spun about its own up; out of the pipe that up stays the face's, so it goes up nose first, turns half
    // round and comes down nose first; else it levels, its nose a little up, and lies to the ground it is coming to
    const float In = 1.f - FMath::Clamp(AirLeft / .4f, 0.f, 1.f), Out = FMath::Clamp(AirClock / .3f, 0.f, 1.f);
    FQuat Q = FQuat(AirUp, FMath::DegreesToRadians(Spin + SpinAuto)) * AirFrom;
    if (bVert)
    {
        // steeper than the face, up and down
        const float U = FMath::Clamp(AirClock / FMath::Max(AirClock + AirLeft, .1f), 0.f, 1.f);
        const FVector Axis = FVector::CrossProduct(AirOut, FVector::UpVector).GetSafeNormal(); Q = FQuat(Axis, FMath::DegreesToRadians(30.f * FMath::Sin(PI * U))) * Q;
    }
    else
    {
        const FVector UpNow = FMath::Lerp(FMath::Lerp(AirUp, FVector::UpVector, Out * .7f), LandN, FMath::SmoothStep(0.f, 1.f, In)).GetSafeNormal();
        Q = FQuat::FindBetweenNormals(AirUp, UpNow) * Q;
        const float Lift = 9.f * Out * (1.f - In) * FMath::Clamp(static_cast<float>(Vel.Z) / 300.f + .5f, -.4f, 1.f); Q = Q * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-Lift));
    }
    if (FlipLeft > 0.f) Q = Q * FQuat(FVector::YAxisVector, FMath::DegreesToRadians((360.f - FlipLeft) * FlipDir));
    if (bGrab) Q = Q * FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-16.f * FMath::Clamp(AirClock / .25f, 0.f, 1.f)));
    return Q;
}

FTransform ASandSkate::GetStand() const
{
    const FQuat Q = GetActorQuat();
    // (he leans into the turn a little more than it does; the flip turns them both about his middle, not its belly)
    return FTransform(Q * FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-Lean * .45f)), GetActorLocation() + Q.RotateVector(FVector(0, 0, StandZ + FMath::Min(Squash, 0.f) * .25f)));
}

void ASandSkate::Show(float Dt)
{
    const float V = GetSpeed(); const float LeanWant = bAir ? 0.f : FMath::Clamp(TurnRate * FMath::Min(V, 900.f) * .00034f, -24.f, 24.f);
    Lean = Dt > 0.f ? FMath::FInterpTo(Lean, LeanWant, Dt, 7.f) : 0.f;
    const FQuat Q = BoardQuat(); FVector At = Pos - Up * Bury;
    if (bAir && FlipLeft > 0.f) { const FQuat Q0 = Q * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-(360.f - FlipLeft) * FlipDir)); const FVector C(0, 0, 34.f); At = At + Q0.RotateVector(C) - Q.RotateVector(C); }   // (about his middle)
    SetActorLocationAndRotation(At, Q, false, nullptr, ETeleportType::TeleportPhysics);
    FlickW = FMath::Max(0.f, FlickW - Dt * 3.f);
    Pose(Dt);
}

void ASandSkate::Pose(float Dt)
{
    if (!bRig) return;
    const float V = GetSpeed(), Drive = State == EState::Ridden ? 1.f : FMath::Clamp(V / 150.f, 0.f, 1.f);
    // the wave that swims it: down its wings from nose to tail, quicker with its speed, still in the air
    WavePhase = FMath::Fmod(WavePhase + Dt * (bAir ? 5.f : FMath::Lerp(1.6f, 17.f, FMath::Clamp(V / 800.f, 0.f, 1.f))), 2.f * PI);
    const float AmpWant = bAir ? 1.f : State == EState::Rest ? .5f + 1.6f * FMath::Square(FMath::Max(0.f, FMath::Sin(Clock * .7f))) * FMath::Max(0.f, FMath::Sin(Clock * .31f)) : FMath::Lerp(2.4f, 3.4f, FMath::Clamp(V / 500.f, 0.f, 1.f));
    WaveAmp = FMath::FInterpTo(WaveAmp, AmpWant, Dt, 5.f);
    if (Skin)
    {
        Skin->SetScalarParameterValue(TEXT("Wave"), WaveAmp); Skin->SetScalarParameterValue(TEXT("Phase"), WavePhase);
        const bool bCold = Ground == EGround::Snow || Ground == EGround::Ice; Skin->SetScalarParameterValue(TEXT("Frost"), bCold ? 1.f : 0.f); Skin->SetScalarParameterValue(TEXT("Dusting"), State == EState::Ridden ? .25f : .8f);
    }
    // wings: spread and lifted in the air like a kite's, cupped to brake, one edge down in a carve
    WingUp = FMath::FInterpTo(WingUp, bAir ? FMath::Clamp(9.f - static_cast<float>(Vel.Z) * .012f, 0.f, 20.f) : bBrake ? 12.f : State == EState::Rest ? 0.f : 3.f, Dt, 7.f);
    // the tail: each joint lags the turn, streaming behind; up like a sickle when it lies watching him
    const float Yaw = static_cast<float>(Nose.Rotation().Yaw), YawRate = Dt > 0.f ? FMath::Clamp(FMath::FindDeltaAngleDegrees(LastNoseYaw, Yaw) / Dt, -400.f, 400.f) + (bAir ? SpinRate : 0.f) : 0.f; LastNoseYaw = Yaw;
    const float Raise = State == EState::Ridden ? (bAir ? 7.f : 3.f + 7.f * FlickW) : State == EState::Rest ? 11.f - .6f * Bury : 6.f;
    for (int32 I = 0; I < 6; ++I)
    {
        TailYaw[I] = FMath::FInterpTo(TailYaw[I], FMath::Clamp(-YawRate * .035f, -14.f, 14.f) + (2.5f + 3.f * Drive) * FMath::Sin(WavePhase * .5f - I * .8f + Clock * .6f), Dt, 9.f - I);
        TailPitch[I] = FMath::FInterpTo(TailPitch[I], Raise + 1.5f * FMath::Sin(Clock * 1.3f - I * .5f), Dt, 6.f);
    }
    const int32 N = RestT.Num(); TArray<FQuat> Turned; Turned.Init(FQuat::Identity, N); TArray<FVector> Head; Head.SetNum(N);
    auto X = [](float D) { return FQuat(FVector::XAxisVector, FMath::DegreesToRadians(D)); }; auto Y = [](float D) { return FQuat(FVector::YAxisVector, FMath::DegreesToRadians(D)); }; auto Z = [](float D) { return FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(D)); };
    for (int32 B = 0; B < N; ++B)
    {
        const int32 Pa = Parent[B]; const FVector R = RestT[B].GetTranslation();
        if (Pa >= 0) { Turned[B] = Turned[Pa]; Head[B] = Head[Pa] + Turned[Pa].RotateVector(R - RestT[Pa].GetTranslation()); } else Head[B] = R;
        auto Turn = [&](const FQuat& Q) { Turned[B] = (Turned[B] * Q).GetNormalized(); };
        if (B == Bone[BHead]) Turn(Y(bAir ? 4.f : -1.5f * FMath::Sin(WavePhase)) * Z(FMath::Clamp(TurnRate * .05f, -9.f, 9.f)));
        else if (B == Bone[BBody] && Squash < 0.f) Head[B].Z += Squash * .12f;
        for (int32 I = 0; I < 6; ++I) if (B == Bone[BW1L + I])
        {
            const float S = R.Y < 0. ? -1.f : 1.f; const int32 J = I % 3;   // (which side is which from its own rest: the import mirrors)
            const float Flap = WingUp * (J == 0 ? .35f : J == 1 ? .6f : .9f) + (.6f + .8f * J) * Drive * FMath::Sin(WavePhase - J * .7f) * (bAir ? 2.f : 1.f) + Lean * S * .12f;
            Turn(X(S * Flap));   // (+X turns +Y toward +Z)
        }
        for (int32 I = 0; I < 6; ++I) if (B == Bone[BT1 + I]) Turn(Z(TailYaw[I]) * Y(TailPitch[I] * (I < 2 ? .6f : 1.15f)));   // (+Y about: the tail, behind, goes up)
        Body->SetBoneTransformByName(Names[B], FTransform(Turned[B] * RestT[B].GetRotation(), Head[B], RestT[B].GetScale3D()), EBoneSpaces::ComponentSpace);
    }
    Body->MarkRefreshTransformDirty();
}

void ASandSkate::Effects(float Dt)
{
    const float V = GetSpeed(); const bool bSoft = Ground == EGround::Sand || Ground == EGround::Snow; ADesertSandFx* Fx = ADesertSandFx::Get(GetWorld(), false);
    if (Fx && !bAir && bSoft)
    {
        if (!bGroove) { LastGroove = Pos; bGroove = true; }
        const float D = static_cast<float>(FVector::Dist2D(LastGroove, Pos)); if (D > 500.f) LastGroove = Pos; else if (D > 9.f) { Fx->Groove(LastGroove, Pos, FMath::Lerp(46.f, 62.f, SkidW), .16f + .2f * SkidW); LastGroove = Pos; }
        if (V > 60.f)
        {
            // thrown out from under the outside wing in a turn, a fan of it in a skid, a wisp behind when it runs straight
            const FVector Way = Vel / V, Side = FVector::CrossProduct(Up, Nose); const float Out = FMath::Abs(TurnRate) > 12.f || SkidW > .1f ? (FVector::DotProduct(Vel, Side) > 0. ? 1.f : -1.f) : 0.f;
            const float K = FMath::Clamp(V / 900.f, 0.f, 1.f), Hard = FMath::Clamp(SkidW + FMath::Abs(TurnRate) * V / 160000.f, 0.f, 1.f);
            Fx->Carve(Pos, Way, Side * Out, V, K * (.25f + .75f * Hard), Hard, Dt);
        }
    }
    else bGroove = false;
    auto Level = [Dt](UAudioComponent* C, float Want, float Pitch)
    {
        if (!C) return; const float Vol = FMath::FInterpTo(C->VolumeMultiplier, Want, Dt, Want > C->VolumeMultiplier ? 9.f : 6.f);
        if (Vol > .006f && !C->IsPlaying()) C->Play(FMath::FRandRange(0.f, 4.f)); else if (Vol <= .006f && C->IsPlaying()) C->Stop();
        C->SetVolumeMultiplier(FMath::Max(Vol, .001f)); C->SetPitchMultiplier(Pitch);
    };
    const float K = FMath::Clamp(V / 900.f, 0.f, 1.2f);
    Level(SandLoop, !bAir && bSoft && V > 25.f ? .05f + .26f * K + .2f * SkidW : 0.f, .8f + .4f * K);
    Level(IceLoop, !bAir && Ground == EGround::Ice && V > 25.f ? .05f + .3f * K + .15f * SkidW : 0.f, .8f + .35f * K);
    Level(AirLoop, State == EState::Ridden ? (bAir ? .16f : .1f * K) * FMath::Clamp(V / 500.f, 0.f, 1.f) : 0.f, .9f + .25f * K);
}
