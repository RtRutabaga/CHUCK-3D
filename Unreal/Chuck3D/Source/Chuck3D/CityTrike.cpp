#include "CityTrike.h"
#include "ChuckCharacter.h"
#include "FeyMesh.h"
#include "ProceduralMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"

// The city's tricycle (Claude, 2026-12-10). See CityTrike.h.
FVector ACityTrike::TestStick = FVector::ZeroVector;
bool ACityTrike::bTestStick = false, ACityTrike::bTestRun = false;
int32 ACityTrike::Mounts = 0, ACityTrike::Dismounts = 0, ACityTrike::Squeaks = 0, ACityTrike::Brinks = 0;
float ACityTrike::TopSpeed = 0.f;

namespace
{
    TArray<TWeakObjectPtr<ACityTrike>> TrikeRegistry;
    // M_CityCar's surfaces (Tools/create_city_assets.py; CityTraffic.cpp's KC): vertex alpha the kind, RGB the tint.
    enum ETrikeKind : uint8 { TPaint, TGlass, TGlow, TRubber, TChrome, TTrim };
    FColor TK(ETrikeKind Kind, float R, float G, float B) { return FColor(uint8(R * 255.f + .5f), uint8(G * 255.f + .5f), uint8(B * 255.f + .5f), uint8(12 + 25 * Kind)); }
    const FColor Red = TK(TPaint, .62f, .05f, .04f), Chrome = TK(TChrome, .8f, .8f, .82f), Tyre = TK(TRubber, .035f, .035f, .035f),
                 Wall = TK(TTrim, .86f, .85f, .8f), Black = TK(TTrim, .04f, .04f, .045f), Grey = TK(TTrim, .32f, .33f, .34f),
                 Pink = TK(TPaint, .9f, .25f, .55f), Blue = TK(TPaint, .15f, .45f, .9f), Yellow = TK(TPaint, .95f, .8f, .1f);

    // A tube from A to B, its radius R, Segs round (no end caps).
    void TrikeTube(FMapSurf& S, const FVector& A, const FVector& B, float R, int32 Segs, const FColor& Col)
    {
        const FVector Ax = (B - A).GetSafeNormal();
        if (Ax.IsNearlyZero()) return;
        const FVector U = FVector::CrossProduct(Ax, FMath::Abs(Ax.Z) > .9f ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal(), V = FVector::CrossProduct(Ax, U);
        for (int32 J = 0; J < Segs; ++J)
        {
            const float A0 = 2.f * PI * J / Segs, A1 = 2.f * PI * (J + 1) / Segs;
            const FVector D0 = U * FMath::Cos(A0) + V * FMath::Sin(A0), D1 = U * FMath::Cos(A1) + V * FMath::Sin(A1);
            S.Face(A + D0 * R, A + D1 * R, B + D1 * R, B + D0 * R, (D0 + D1).GetSafeNormal(), Col, 60.f);
        }
    }
    // A wheel about the local Y axis at the origin: a rubber tread and outer sidewall, a white wall, a red hub, a chrome cap.
    void TrikeWheel(FMapSurf& S, float R, float W, int32 Segs)
    {
        const float H = W * .5f;
        auto P = [](float Rr, float A, float Y) { return FVector(Rr * FMath::Cos(A), Y, Rr * FMath::Sin(A)); };
        const float Rings[] = {R, R * .8f, R * .5f, R * .22f, 0.f};
        const FColor Cols[] = {Tyre, Wall, Red, Chrome};
        for (int32 J = 0; J < Segs; ++J)
        {
            const float A0 = 2.f * PI * J / Segs, A1 = 2.f * PI * (J + 1) / Segs, Am = (A0 + A1) * .5f;
            // the tread, rounded a little at its edges
            const float Rs = R - .6f, Hs = H + .4f;
            S.Face(P(R, A0, -H * .6f), P(R, A1, -H * .6f), P(R, A1, H * .6f), P(R, A0, H * .6f), FVector(FMath::Cos(Am), 0, FMath::Sin(Am)), Tyre, 40.f);
            for (const float Sd : {-1.f, 1.f})
            {
                S.Face(P(R, A0, Sd * H * .6f), P(R, A1, Sd * H * .6f), P(Rs, A1, Sd * H), P(Rs, A0, Sd * H), FVector(FMath::Cos(Am), Sd, FMath::Sin(Am)).GetSafeNormal(), Tyre, 40.f);
                for (int32 K = 0; K < 4; ++K)
                {
                    const float Ro = K == 0 ? Rs : Rings[K], Ri = Rings[K + 1], Y = Sd * (K == 3 ? Hs : H);
                    S.Face(P(Ro, A0, Y), P(Ro, A1, Y), P(Ri, A1, Y), P(Ri, A0, Y), FVector(0, Sd, 0), Cols[K], 40.f);
                }
            }
        }
    }
}

ACityTrike::ACityTrike()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(Radius, HalfHeight);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);   // (his camera's probe would pull in and hide him)
    auto* Move = GetCharacterMovement();
    Move->bRunPhysicsWithNoController = true;
    Move->bOrientRotationToMovement = false;
    Move->MaxWalkSpeed = PedalSpeed;
    Move->MaxAcceleration = 520.f;
    Move->BrakingDecelerationWalking = 260.f;
    Move->GroundFriction = 6.f;
    Move->MaxStepHeight = 17.f;                 // (up a kerb)
    Move->SetWalkableFloorAngle(32.f);
    bUseControllerRotationYaw = false;
    GetMesh()->SetVisibility(false);
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Root->SetupAttachment(GetCapsuleComponent());
    Root->SetRelativeLocation(FVector(0, 0, -HalfHeight));
    auto MakePart = [this](const TCHAR* Name, USceneComponent* Parent)
    {
        auto* M = CreateDefaultSubobject<UProceduralMeshComponent>(Name);
        M->SetupAttachment(Parent); M->bUseAsyncCooking = false;
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(true);
        return M;
    };
    Frame = MakePart(TEXT("Frame"), Root);
    Fork = CreateDefaultSubobject<USceneComponent>(TEXT("Fork"));
    Fork->SetupAttachment(Root);
    Fork->SetRelativeLocation(FVector(9.f, 0.f, 0.f));        // the steering axis, through the front hub
    ForkMesh = MakePart(TEXT("ForkMesh"), Fork);
    FrontWheel = MakePart(TEXT("FrontWheel"), Fork);
    FrontWheel->SetRelativeLocation(FVector(0.f, 0.f, WheelR));
    RearWheels = MakePart(TEXT("RearWheels"), Root);
    RearWheels->SetRelativeLocation(FVector(-14.f, 0.f, RearR));
}

void ACityTrike::Build()
{
    // (all in the frame's own space: X ahead, Y to his right, the ground under the seat at the origin; his TrikePedal clip
    // sits on it: the hub 9 ahead and 10 up, the grips 14 ahead, 10 out and 31 up, the hips over the saddle)
    FMapSurf F;
    TrikeTube(F, FVector(11.f, 0, 24.f), FVector(4.f, 0, 21.f), 1.5f, 10, Red);           // the main tube, down from the head
    TrikeTube(F, FVector(4.f, 0, 21.f), FVector(-3.f, 0, 14.f), 1.5f, 10, Red);           // under the saddle
    TrikeTube(F, FVector(-3.f, 0, 14.f), FVector(-14.f, 0, RearR), 1.5f, 10, Red);        // to the back axle
    TrikeTube(F, FVector(9.f, 0, 23.f), FVector(12.f, 0, 26.f), 2.f, 10, Red);            // the head tube's top
    TrikeTube(F, FVector(-4.f, 0, 14.f), FVector(-4.f, 0, 17.f), 1.2f, 8, Chrome);        // the seat post
    F.Box(FVector(-4.f, 0, 18.f), FVector(6.f, 6.f, 1.6f), 0.f, Black);                    // the saddle
    F.Box(FVector(-8.5f, 0, 18.3f), FVector(2.f, 5.f, 1.4f), 0.f, Black);                  // its raised back edge
    TrikeTube(F, FVector(-14.f, -14.f, RearR), FVector(-14.f, 14.f, RearR), 1.f, 8, Chrome);   // the back axle
    // the step between the back wheels (a grey ribbed plate on two struts)
    F.Box(FVector(-17.f, 0, 9.5f), FVector(5.f, 11.f, .8f), 0.f, Grey);
    for (int32 I = -3; I <= 3; ++I) F.Box(FVector(-17.f, I * 3.f, 10.4f), FVector(4.6f, .5f, .2f), 0.f, Black);
    for (const float Y : {-8.f, 8.f}) TrikeTube(F, FVector(-14.f, Y, RearR), FVector(-17.f, Y, 9.f), .8f, 6, Red);
    Frame->CreateMeshSection(0, F.V, F.T, F.N, F.UV, F.C, F.Tan, false);
    // the fork (in the fork's space: the steering axis through the hub, the hub at Z = WheelR), the stem, the handlebar
    FMapSurf K;
    for (const float Y : {-2.6f, 2.6f}) TrikeTube(K, FVector(0, Y, WheelR), FVector(2.f, Y * .6f, 24.f), 1.f, 8, Red);
    TrikeTube(K, FVector(2.f, 0, 23.f), FVector(3.f, 0, 31.f), 1.1f, 8, Chrome);           // the stem
    TrikeTube(K, FVector(3.f, 0, 31.f), FVector(5.5f, 0, 31.f), 1.f, 8, Chrome);
    TrikeTube(K, FVector(5.5f, -11.5f, 31.f), FVector(5.5f, 11.5f, 31.f), .9f, 8, Chrome);   // the bar
    for (const float Sd : {-1.f, 1.f})
    {
        TrikeTube(K, FVector(5.5f, Sd * 7.5f, 31.f), FVector(5.5f, Sd * 12.5f, 31.f), 1.5f, 10, Wall);   // the grips
        K.Box(FVector(5.5f, Sd * 12.7f, 31.f), FVector(1.8f, .3f, 1.8f), 0.f, Wall);
        // streamers from the grips' ends
        for (int32 I = 0; I < 4; ++I)
        {
            const FColor C = I % 3 == 0 ? Pink : I % 3 == 1 ? Blue : Yellow;
            const FVector At(5.5f + (I - 1.5f) * .9f, Sd * 13.f, 31.f);
            const FVector End = At + FVector(-1.5f - I * .6f, Sd * (1.f + I * .4f), -6.f - I * .7f);
            K.Face(At + FVector(-.3f, 0, 0), At + FVector(.3f, 0, 0), End + FVector(.3f, 0, 0), End + FVector(-.3f, 0, 0), FVector(0, Sd, 0), C, 20.f);
            K.Face(At + FVector(-.3f, 0, 0), At + FVector(.3f, 0, 0), End + FVector(.3f, 0, 0), End + FVector(-.3f, 0, 0), FVector(0, -Sd, 0), C, 20.f);
        }
    }
    ForkMesh->CreateMeshSection(0, K.V, K.T, K.N, K.UV, K.C, K.Tan, false);
    // the front wheel with its cranks and pedals (they turn with it); his left pedal (-Y) at the top at the turn's 0
    FMapSurf W;
    TrikeWheel(W, WheelR, 3.4f, 24);
    TrikeTube(W, FVector(0, -2.6f, 0), FVector(0, 2.6f, 0), .9f, 8, Chrome);
    for (const float Sd : {-1.f, 1.f})
    {
        const FVector Arm(0.f, Sd * 2.6f, -Sd * 4.5f);   // (the left, -Y, up)
        TrikeTube(W, FVector(0, Sd * 2.4f, 0), Arm, .7f, 6, Chrome);
        TrikeTube(W, Arm, Arm + FVector(0, Sd * 3.2f, 0), .45f, 6, Chrome);
        W.Box(Arm + FVector(0, Sd * 5.f, 0), FVector(2.4f, 1.7f, .7f), 0.f, Black);
    }
    FrontWheel->CreateMeshSection(0, W.V, W.T, W.N, W.UV, W.C, W.Tan, false);
    FMapSurf B;
    for (const float Y : {-14.f, 14.f})
    {
        FMapSurf One; TrikeWheel(One, RearR, 3.f, 20);
        const int32 Base = B.V.Num();
        for (int32 I = 0; I < One.V.Num(); ++I) { B.V.Add(One.V[I] + FVector(0, Y, 0)); B.N.Add(One.N[I]); B.UV.Add(One.UV[I]); B.C.Add(One.C[I]); B.Tan.Add(One.Tan[I]); }
        for (const int32 T : One.T) B.T.Add(Base + T);
    }
    RearWheels->CreateMeshSection(0, B.V, B.T, B.N, B.UV, B.C, B.Tan, false);
    UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityCar.M_CityCar"));
    for (UProceduralMeshComponent* M : {Frame, ForkMesh, FrontWheel, RearWheels}) M->SetMaterial(0, Mat);
}

void ACityTrike::BeginPlay()
{
    Super::BeginPlay();
    TrikeRegistry.Add(this);
    Home = GetActorLocation(); HomeYaw = LastYaw = static_cast<float>(GetActorRotation().Yaw);
    Build();
    for (int32 I = 0; I < 8; ++I)
        if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_TrikeSqueak_%02d.SFX_TrikeSqueak_%02d"), I, I))) SqueakSounds.Add(S);
    Attenuation = NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bAttenuate = true; Attenuation->Attenuation.bSpatialize = true;
    Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Attenuation->Attenuation.AttenuationShapeExtents = FVector(250.f, 0, 0);
    Attenuation->Attenuation.FalloffDistance = 1400.f;
    if (USoundWave* Roll = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_TrikeRoll_00.SFX_TrikeRoll_00")))
    {
        Roll->bLooping = true;
        RollSound = UGameplayStatics::SpawnSoundAttached(Roll, Root, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, false, .001f, 1.f, 0.f, Attenuation, nullptr, false);
    }
}

void ACityTrike::EndPlay(const EEndPlayReason::Type Reason)
{
    TrikeRegistry.Remove(this);
    Super::EndPlay(Reason);
}

const TArray<TWeakObjectPtr<ACityTrike>>& ACityTrike::All()
{
    TrikeRegistry.RemoveAll([](const TWeakObjectPtr<ACityTrike>& Entry) { return !Entry.IsValid(); });
    return TrikeRegistry;
}

ACityTrike* ACityTrike::MountPrompt(const AChuckCharacter* Chuck)
{
    if (!Chuck) return nullptr;
    const FVector At = Chuck->GetActorLocation();
    const float Feet = static_cast<float>(At.Z) - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    ACityTrike* Best = nullptr; float BestD = MountReach;
    for (const TWeakObjectPtr<ACityTrike>& Entry : All())
    {
        ACityTrike* T = Entry.Get();
        if (!T || T->Rider.IsValid() || T->GetWorld() != Chuck->GetWorld()) continue;
        const float Dz = Feet - (static_cast<float>(T->GetActorLocation().Z) - HalfHeight);
        if (Dz < -40.f || Dz > 120.f) continue;   // (on its level, or coming down at it from his jump)
        const float D = static_cast<float>(FVector::Dist2D(At, T->GetActorLocation()));
        if (D < BestD) { BestD = D; Best = T; }
    }
    return Best;
}

bool ACityTrike::Mount(AChuckCharacter* Chuck)
{
    if (!Chuck || Rider.IsValid() || !Chuck->BeginTrike(this)) return false;
    Rider = Chuck; ++Mounts;
    MoveIgnoreActorAdd(Chuck);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TRIKE_MOUNT at=%s"), *GetActorLocation().ToCompactString());
    return true;
}

void ACityTrike::Dismount()
{
    AChuckCharacter* Chuck = Rider.Get();
    Rider.Reset();
    if (Chuck) { MoveIgnoreActorRemove(Chuck); Chuck->EndTrike(); ++Dismounts; }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TRIKE_DISMOUNT at=%s"), *GetActorLocation().ToCompactString());
}

void ACityTrike::GetGrips(FVector& Left, FVector& Right, FVector& Fwd, FVector& Up) const
{
    const FTransform X = Fork->GetComponentTransform();
    Left = X.TransformPosition(FVector(5.5f, -10.f, 31.f)); Right = X.TransformPosition(FVector(5.5f, 10.f, 31.f));
    Fwd = X.TransformVectorNoScale(FVector::XAxisVector); Up = X.TransformVectorNoScale(FVector::ZAxisVector);
}

FTransform ACityTrike::GetSeatTransform() const
{
    return Root->GetComponentTransform();
}

bool ACityTrike::BrinkAhead() const
{
    // the ground a little past its front wheel: none within a kerb's drop and more, and it stops (it will not ride off a
    // drop: a roof, the works pit, a sewer grate's hole)
    const FVector F = GetActorForwardVector().GetSafeNormal2D();
    const FVector At = GetActorLocation() + F * (Radius + 22.f);
    const float Feet = static_cast<float>(GetActorLocation().Z) - HalfHeight;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(TrikeBrink), false, this);
    if (Rider.IsValid()) Q.AddIgnoredActor(Rider.Get());
    FHitResult Hit;
    return !GetWorld()->LineTraceSingleByChannel(Hit, FVector(At.X, At.Y, Feet + 30.f), FVector(At.X, At.Y, Feet - 45.f), ECC_Visibility, Q);
}

void ACityTrike::Ride(float Dt)
{
    AChuckCharacter* Chuck = Rider.Get();
    auto* Move = GetCharacterMovement();
    const FVector F = GetActorForwardVector().GetSafeNormal2D();
    const float Speed = static_cast<float>(FVector::DotProduct(GetVelocity(), F));
    float Yaw = static_cast<float>(GetActorRotation().Yaw), Throttle = 0.f;
    if (Chuck && !Chuck->IsTrikeMounting())
    {
        FVector Stick = bTestStick ? TestStick.GetClampedToMaxSize(1.f) : Chuck->GetRideStick();
        Stick.Z = 0.f;
        const bool bRun = bTestStick ? bTestRun : Chuck->IsRunToggled();
        const float Push = static_cast<float>(Stick.Size());
        if (Push > .1f)
        {
            // round a turning circle toward the stick: tight at a crawl, wide at speed
            const float Delta = FMath::FindDeltaAngleDegrees(Yaw, static_cast<float>(Stick.Rotation().Yaw));
            const float Frac = FMath::Clamp(FMath::Abs(Speed) / RunSpeed, 0.f, 1.f);
            const float Rate = FMath::Min(FMath::Lerp(70.f, 210.f, FMath::Clamp(FMath::Abs(Speed) / 110.f, 0.f, 1.f)), FMath::Lerp(210.f, 105.f, Frac));
            Yaw += FMath::Clamp(Delta, -Rate * Dt, Rate * Dt);
            Throttle = Push * (FMath::Abs(Delta) > 110.f ? .55f : 1.f);
            Move->MaxWalkSpeed = bRun ? RunSpeed : PedalSpeed * FMath::Clamp(Push * 1.3f, .4f, 1.f);
            Move->MaxAcceleration = bRun ? 620.f : 520.f;
        }
    }
    SetActorRotation(FRotator(0, Yaw, 0));
    const FVector Ahead = GetActorForwardVector().GetSafeNormal2D();
    if (Throttle > 0.f && Move->IsMovingOnGround() && BrinkAhead())
    {
        if (FVector::DotProduct(GetVelocity(), Ahead) > 5.f) { Move->StopMovementImmediately(); ++Brinks; }
        Throttle = 0.f;
    }
    if (Throttle > 0.f) AddMovementInput(Ahead, Throttle);
    // (no sliding sideways: its wheels carry it along its length)
    if (Move->IsMovingOnGround())
    {
        const FVector V = GetVelocity();
        const float Along = static_cast<float>(FVector::DotProduct(V, Ahead));
        Move->Velocity = FVector(Ahead.X * Along, Ahead.Y * Along, V.Z);
        TopSpeed = FMath::Max(TopSpeed, FMath::Abs(Along));
    }
}

void ACityTrike::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    AChuckCharacter* Player = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (Player && Player->GetResetGeneration() != SeenGeneration)
    {
        const bool bFirst = SeenGeneration == MAX_uint32;
        SeenGeneration = Player->GetResetGeneration();
        if (!bFirst)
        {
            // he died (or was moved): it is back where it stood
            if (Rider.IsValid()) { MoveIgnoreActorRemove(Rider.Get()); Rider.Reset(); }
            GetCharacterMovement()->StopMovementImmediately();
            SetActorLocationAndRotation(Home, FRotator(0, HomeYaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
            LastYaw = HomeYaw; Steer = Lean = 0.f;
        }
    }
    if (Rider.IsValid() && Rider->GetTrikeMount() != this) { MoveIgnoreActorRemove(Rider.Get()); Rider.Reset(); }
    Ride(DeltaSeconds);
    // the wheels: the back ones at their true turn, the front one and its pedals at his cadence (at most MaxCadence)
    const FVector F = GetActorForwardVector().GetSafeNormal2D();
    const float Speed = static_cast<float>(FVector::DotProduct(GetVelocity(), F));
    const float Turns = FMath::Clamp(Speed / (2.f * PI * WheelR), -MaxCadence, MaxCadence) * DeltaSeconds;
    const float Before = CrankPhase;
    CrankPhase = FMath::Frac(CrankPhase + Turns);
    RearAngle = FMath::Fmod(RearAngle + Speed / RearR * DeltaSeconds, 2.f * PI);
    FrontWheel->SetRelativeRotation(FQuat(FVector::YAxisVector, 2.f * PI * CrankPhase));
    RearWheels->SetRelativeRotation(FQuat(FVector::YAxisVector, RearAngle));
    // the handlebar turned into the turn, the whole leaned a little into it
    const float Yaw = static_cast<float>(GetActorRotation().Yaw);
    const float YawRate = DeltaSeconds > 0.f ? FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / DeltaSeconds : 0.f;
    LastYaw = Yaw;
    Steer = FMath::FInterpTo(Steer, FMath::Clamp(YawRate * .12f, -16.f, 16.f), DeltaSeconds, 8.f);
    Lean = FMath::FInterpTo(Lean, FMath::Clamp(YawRate * FMath::Abs(Speed) * .00012f, -7.f, 7.f), DeltaSeconds, 5.f);
    Fork->SetRelativeRotation(FRotator(0, Steer, 0));
    Root->SetRelativeRotation(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-Lean)));
    // the squeak at each half turn of the pedals; the roll under it by speed (both quiet: "not too loud")
    const float Frac = FMath::Clamp(FMath::Abs(Speed) / RunSpeed, 0.f, 1.f);
    if (FMath::Abs(Speed) > 15.f && FMath::FloorToInt(Before * 2.f) != FMath::FloorToInt(CrankPhase * 2.f) && SqueakSounds.Num())
    {
        UGameplayStatics::PlaySoundAtLocation(this, SqueakSounds[FMath::RandRange(0, SqueakSounds.Num() - 1)], GetActorLocation(), FMath::FRandRange(.13f, .2f) * (.7f + .3f * Frac), FMath::FRandRange(.94f, 1.06f) * (.95f + .15f * Frac), 0.f, Attenuation);
        ++Squeaks;
    }
    if (RollSound)
    {
        const float Vol = .09f * FMath::Clamp(FMath::Abs(Speed) / 120.f, 0.f, 1.f) * (.7f + .3f * Frac);
        if (Vol > .002f && !RollSound->IsPlaying()) RollSound->Play();
        RollSound->SetVolumeMultiplier(FMath::Max(.001f, Vol));
        RollSound->SetPitchMultiplier(.85f + .35f * Frac);
    }
}

ACityTrike* ACityTrike::PlaceAt(UWorld* World, const FVector& Above, float Yaw)
{
    FHitResult Hit;
    if (!World->LineTraceSingleByChannel(Hit, Above, Above - FVector(0, 0, 600.f), ECC_Visibility) || Hit.ImpactNormal.Z < .8f) return nullptr;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    return World->SpawnActor<ACityTrike>(Hit.ImpactPoint + FVector(0, 0, HalfHeight + 1.f), FRotator(0, Yaw, 0), Params);
}
