// The blue dragon (see DesertDragon.h).
#include "DesertDragon.h"
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "ChuckCharacter.h"
#include "ProceduralMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"

bool ADesertDragon::bCalm = false;

namespace
{
    enum EKind : uint8 { KOther, KHips, KChest, KNeck, KHead, KJaw, KTail, KFrill, KEye, KArm, KFore, KFinger, KTip };
    constexpr int32 Strands = 11;                                  // across the lane
    constexpr float RunZ = 48.f;                                   // the height over the ice at which it runs, and a ridge stops it
    const FVector MouthRel(119.f, 0.f, -52.f);                    // from the head's joint, in the pose it was sculpted in (blue-dragon.json)
    constexpr float HeadRestPitch = 16.f;                          // the head's, down
    float Ease(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); }
    FQuat Pitch(float Deg) { return FQuat(FVector::YAxisVector, FMath::DegreesToRadians(Deg)); }   // positive: down
    FQuat Yaw(float Deg) { return FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(Deg)); }
    FQuat Roll(float Deg) { return FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Deg)); }
}

ADesertDragon::ADesertDragon()
{
    PrimaryActorTick.bCanEverTick = true;
    Body = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Body")); RootComponent = Body;
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); Body->SetBoundsScale(1.5f);
    auto Proc = [this](const TCHAR* Name)
    {
        auto* P = CreateDefaultSubobject<UProceduralMeshComponent>(Name); P->SetupAttachment(RootComponent); P->SetUsingAbsoluteRotation(true); P->SetUsingAbsoluteScale(true);
        P->SetCollisionEnabled(ECollisionEnabled::NoCollision); P->SetCastShadow(false); P->bUseAsyncCooking = false; return P;
    };
    Bolts = Proc(TEXT("Bolts")); Lane = Proc(TEXT("Lane"));
    auto Light = [this](const TCHAR* Name, float Reach)
    {
        auto* L = CreateDefaultSubobject<UPointLightComponent>(Name); L->SetupAttachment(RootComponent); L->SetUsingAbsoluteLocation(true); L->SetIntensityUnits(ELightUnits::Candelas);
        L->SetLightColor(FLinearColor(.5f, .72f, 1.f)); L->SetIntensity(0.f); L->SetAttenuationRadius(Reach); L->SetCastShadows(false); return L;
    };
    MouthLight = Light(TEXT("MouthLight"), 2400.f); LaneLight = Light(TEXT("LaneLight"), 2800.f); LaneLight->SetCastShadows(true);   // (a ridge's lee stays dark)
    // what of it he cannot walk through: only him, so nothing of it is taken for a ledge or a wall to climb
    auto Solid = [this](UPrimitiveComponent* C) { C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); C->CanCharacterStepUpOn = ECB_No; };
    auto* Trunk = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Trunk")); Trunk->SetCapsuleSize(82.f, 250.f); Trunk->SetRelativeLocationAndRotation(FVector(-55.f, 0.f, 150.f), FRotator(90.f, 0.f, 0.f)); Solid(Trunk);
    const FVector4 Legs[] = {FVector4(115.f, 114.f, 34.f, 90.f), FVector4(-105.f, 116.f, 52.f, 80.f)};
    for (int32 I = 0; I < 2; ++I) for (const float Sd : {1.f, -1.f})
    {
        auto* C = CreateDefaultSubobject<UCapsuleComponent>(*FString::Printf(TEXT("Leg%d%s"), I, Sd > 0 ? TEXT("R") : TEXT("L"))); C->SetCapsuleSize(Legs[I].Z, Legs[I].W); C->SetRelativeLocation(FVector(Legs[I].X, Legs[I].Y * Sd, Legs[I].W)); Solid(C);
    }
    Rand.Initialize(20261224);
}

void ADesertDragon::ReadRig()
{
    Bones.Reset(); Head = INDEX_NONE; const auto* M = Cast<USkeletalMesh>(Body->GetSkinnedAsset()); if (!M) return;
    const FReferenceSkeleton& Ref = M->GetRefSkeleton(); TArray<FTransform> Cs;
    for (int32 I = 0; I < Ref.GetNum(); ++I)
    {
        FBone B; B.Name = Ref.GetBoneName(I); B.Parent = Ref.GetParentIndex(I); const FTransform T = Ref.GetRefBonePose()[I] * (B.Parent == INDEX_NONE ? FTransform::Identity : Cs[B.Parent]); Cs.Add(T);
        B.RefPos = T.GetLocation(); B.RefRot = T.GetRotation(); B.RefScale = T.GetScale3D(); B.Side = B.RefPos.Y > 1. ? 1.f : B.RefPos.Y < -1. ? -1.f : 0.f;
        const FString N = B.Name.ToString(); auto Is = [&](const TCHAR* P) { return N.StartsWith(P); }; auto Num = [&](int32 At) { return int32(N[At] - TEXT('0')); };
        if (N == TEXT("hips")) B.Kind = KHips; else if (N == TEXT("chest")) B.Kind = KChest; else if (Is(TEXT("neck_"))) { B.Kind = KNeck; B.Seg = Num(5); } else if (N == TEXT("head")) { B.Kind = KHead; Head = I; }
        else if (N == TEXT("jaw")) B.Kind = KJaw; else if (Is(TEXT("tail_"))) { B.Kind = KTail; B.Seg = Num(5); } else if (Is(TEXT("frill"))) B.Kind = KFrill; else if (Is(TEXT("eye"))) B.Kind = KEye;
        else if (Is(TEXT("wing_arm"))) B.Kind = KArm; else if (Is(TEXT("wing_fore"))) B.Kind = KFore; else if (Is(TEXT("wing_f"))) { B.Kind = KFinger; B.Seg = Num(6); } else if (Is(TEXT("wing_g"))) { B.Kind = KTip; B.Seg = Num(6); }
        Bones.Add(B);
    }
    Delta.Init(FQuat::Identity, Bones.Num()); Pos.SetNum(Bones.Num()); for (int32 I = 0; I < Bones.Num(); ++I) Pos[I] = Bones[I].RefPos;
}

FVector ADesertDragon::GetMouth() const { return Head == INDEX_NONE ? GetActorLocation() : Body->GetComponentTransform().TransformPosition(Pos[Head] + Delta[Head].RotateVector(MouthRel)); }

void ADesertDragon::Play(const TArray<TObjectPtr<USoundBase>>& Set, const FVector& At, float Volume, float PitchMul)
{
    if (Set.Num()) UGameplayStatics::PlaySoundAtLocation(this, Set[Rand.RandRange(0, Set.Num() - 1)], At, FRotator::ZeroRotator, Volume, PitchMul * Rand.FRandRange(.96f, 1.04f), 0.f, Far);
}

// ---------------------------------------------------------------- the lane
void ADesertDragon::Aim(const FVector& Local)
{
    const FVector2D From(DesertLocal(GetActorLocation())); LaneDir = (FVector2D(Local) - From).GetSafeNormal(); const FVector2D Side(-LaneDir.Y, LaneDir.X);
    Stops.Init(LaneTo, Strands); FCollisionQueryParams Q(SCENE_QUERY_STAT(DragonLane), true, this); if (const AActor* Chuck = UGameplayStatics::GetPlayerPawn(this, 0)) Q.AddIgnoredActor(Chuck);
    for (int32 I = 0; I < Strands; ++I)
    {
        const FVector2D O = From + Side * LaneHalf * (2.f * I / (Strands - 1) - 1.f); FHitResult Hit; const float Z = Desert::E6PoolZ + RunZ;
        if (GetWorld()->LineTraceSingleByChannel(Hit, DesertWorld(FVector(O + LaneDir * (LaneFrom + 100.f), Z)), DesertWorld(FVector(O + LaneDir * LaneTo, Z)), ECC_Visibility, Q)) Stops[I] = LaneFrom + 100.f + Hit.Distance;
    }
}

bool ADesertDragon::InLane(const FVector& Local) const
{
    const FVector2D D = FVector2D(Local) - FVector2D(DesertLocal(GetActorLocation())); const float Along = FVector2D::DotProduct(D, LaneDir), Across = FMath::Abs(FVector2D::CrossProduct(LaneDir, D));
    return Along > LaneFrom - 100.f && Along < LaneTo && Across < LaneHalf + 14.f && Local.Z < Desert::E6PoolZ + 170.f;
}

bool ADesertDragon::IsSheltered(const FVector& Local) const
{
    const FVector2D From(DesertLocal(GetActorLocation())), D = FVector2D(Local) - From; const float Along = FVector2D::DotProduct(D, LaneDir); if (Along < LaneFrom + 120.f) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(DragonShelter), true, this); if (const AActor* Chuck = UGameplayStatics::GetPlayerPawn(this, 0)) Q.AddIgnoredActor(Chuck);
    const float Z = Desert::E6PoolZ + RunZ; FHitResult Hit; const FVector2D To(Local);
    return GetWorld()->LineTraceSingleByChannel(Hit, DesertWorld(FVector(To - LaneDir * (Along - LaneFrom - 100.f), Z)), DesertWorld(FVector(To, Z)), ECC_Visibility, Q);
}

// the lane as it shows in the ice: a strip laid on the ground, cut off where each strand is
void ADesertDragon::BuildLane()
{
    const FVector2D From(DesertLocal(GetActorLocation())), Side(-LaneDir.Y, LaneDir.X); constexpr int32 Along = 90; TArray<FVector> V, N; TArray<int32> T; TArray<FVector2D> Uv; TArray<FLinearColor> C;
    for (int32 J = 0; J <= Along; ++J) for (int32 I = 0; I < Strands; ++I)
    {
        const float A = FMath::Lerp(LaneFrom, LaneTo, float(J) / Along), U = 2.f * I / (Strands - 1) - 1.f, At = FMath::Min(A, Stops[I]); const FVector2D P = From + LaneDir * At + Side * LaneHalf * U;
        V.Add(DesertWorld(FVector(P, Desert::E6Ground(P.X, P.Y) + 2.5f)) - GetActorLocation()); N.Add(FVector::UpVector); Uv.Add(FVector2D(At / 100.f, U)); C.Add(FLinearColor(1.f, 1.f, 1.f, Ease((A - LaneFrom) / 300.f) * Ease((LaneTo - A) / 500.f)));
    }
    for (int32 J = 0; J < Along; ++J) for (int32 I = 0; I < Strands - 1; ++I) { const int32 A = J * Strands + I; T.Append({A, A + Strands, A + Strands + 1, A, A + Strands + 1, A + 1}); }
    Lane->CreateMeshSection_LinearColor(0, V, T, N, Uv, C, TArray<FProcMeshTangent>(), false); if (LaneMat) Lane->SetMaterial(0, LaneMat);
}

// the bolt itself, drawn anew twenty-odd times a second: from the mouth down to the ice, along it in strands that wander and fork,
// and up the face of whatever ice stops them
void ADesertDragon::BuildBolts(float Front)
{
    const auto* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); if (!Cam) return; const FVector Eye = Cam->GetCameraLocation(), O = GetActorLocation();
    const FVector2D From(DesertLocal(O)), Side(-LaneDir.Y, LaneDir.X); const FVector Mouth = DesertLocal(GetMouth());
    struct FPath { TArray<FVector> P; float W; bool bFork = false; }; TArray<FPath> Paths;
    auto At = [&](float A, float U, float Up) { const FVector2D P = From + LaneDir * A + Side * LaneHalf * U; return FVector(P, Desert::E6Ground(P.X, P.Y) + Up); };
    auto Stop = [&](float U) { return Stops[FMath::Clamp(FMath::RoundToInt((U + 1.f) * .5f * (Strands - 1)), 0, Strands - 1)]; };
    for (int32 K = 0; K < 7; ++K)
    {
        FPath Main; Main.W = K % 3 == 0 ? 1.f : .4f; float U = FMath::Clamp((K / 6.f * 2.f - 1.f) * .8f + Rand.FRandRange(-.15f, .15f), -.95f, .95f); const float Foot = LaneFrom + Rand.FRandRange(-60.f, 160.f); const FVector Down = At(Foot, U, 4.f);
        for (int32 I = 0; I <= 12; ++I) { const float S = I / 12.f; Main.P.Add(FMath::Lerp(Mouth, Down, S) + FVector(Rand.GetUnitVector()) * (I == 0 || I == 12 ? 0.f : 30.f)); }
        float A = Foot;
        while (A < Front)
        {
            A += Rand.FRandRange(35.f, 85.f); U = FMath::Clamp(U + Rand.FRandRange(-.24f, .24f), -.97f, .97f); const float End = Stop(U);
            if (A >= End - 8.f)   // against the ice: up its face, and out
            {
                if (End < LaneTo - 1.f) for (int32 I = 1; I <= 4; ++I) Main.P.Add(At(End - 6.f - 5.f * I, FMath::Clamp(U + Rand.FRandRange(-.3f, .3f), -1.f, 1.f), 24.f * I + Rand.FRandRange(0.f, 14.f)));
                break;
            }
            Main.P.Add(At(A, U, 3.f + 26.f * FMath::Pow(Rand.FRand(), 3.f)));
            if (Rand.FRand() < .16f)
            {
                FPath F; F.W = .34f; F.bFork = true; F.P.Add(Main.P.Last()); float Fu = U, Fa = A; const float Turn = Rand.FRand() < .5f ? -1.f : 1.f;
                for (int32 I = 0; I < 5; ++I) { Fa += Rand.FRandRange(14.f, 40.f); Fu = FMath::Clamp(Fu + Turn * Rand.FRandRange(.05f, .22f), -1.f, 1.f); if (Fa > Stop(Fu) - 6.f) break; F.P.Add(At(Fa, Fu, 2.f + 44.f * FMath::Square(Rand.FRand()))); }
                if (F.P.Num() > 2) Paths.Add(F);
            }
        }
        Paths.Add(Main);
    }
    // each straight run broken, and its pieces broken again: jagged at every size, as lightning is
    for (FPath& Q : Paths) for (int32 Pass = 0; Pass < (Q.W > .5f ? 3 : 2); ++Pass)
    {
        TArray<FVector> P2; P2.Reserve(Q.P.Num() * 2);
        for (int32 I = 0; I + 1 < Q.P.Num(); ++I) { P2.Add(Q.P[I]); const float Len = float(FVector::Dist(Q.P[I], Q.P[I + 1])); FVector M = (Q.P[I] + Q.P[I + 1]) * .5 + FVector(Rand.GetUnitVector()) * Len * .2f; M.Z = FMath::Max(M.Z, double(Desert::E6PoolZ + 2.f)); P2.Add(M); }
        P2.Add(Q.P.Last()); Q.P = MoveTemp(P2);
    }
    for (int32 Sec = 0; Sec < 2; ++Sec)
    {
        TArray<FVector> V, N; TArray<int32> T; TArray<FVector2D> Uv;
        for (const FPath& Q : Paths) for (int32 I = 0; I < Q.P.Num(); ++I)
        {
            const FVector P = DesertWorld(Q.P[I]), Dir = (Q.P[FMath::Min(I + 1, Q.P.Num() - 1)] - Q.P[FMath::Max(I - 1, 0)]).GetSafeNormal(), To = Eye - P; FVector Sd = FVector::CrossProduct(Dir, To.GetSafeNormal()); if (!Sd.Normalize()) Sd = FVector::RightVector;
            const float W = Q.W * (Q.bFork ? 1.f - .85f * I / Q.P.Num() : 1.f) * FMath::Max(1.7f, float(To.Size()) * .0013f) * (Sec ? 9.f : 1.f); const int32 B = V.Num(); V.Add(P - Sd * W - O); V.Add(P + Sd * W - O); N.Add(FVector::UpVector); N.Add(FVector::UpVector); Uv.Add(FVector2D(0, I)); Uv.Add(FVector2D(1, I));
            if (I) T.Append({B - 2, B, B - 1, B - 1, B, B + 1, B - 2, B - 1, B, B - 1, B + 1, B});   // (both windings, as the storm's bolt)
        }
        Bolts->CreateMeshSection(Sec, V, T, N, Uv, TArray<FColor>(), TArray<FProcMeshTangent>(), false);
    }
    if (BoltMat) Bolts->SetMaterial(0, BoltMat); if (HaloMat) Bolts->SetMaterial(1, HaloMat);
}

// ---------------------------------------------------------------- what it does
bool ADesertDragon::CanSee(const AChuckCharacter* Chuck) const
{
    if (!Chuck || bCalm || Chuck->IsAstral()) return false;
    const FVector L = DesertLocal(Chuck->GetActorLocation()), D = L - DesertLocal(GetActorLocation()); const float Off = FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(float(D.Y)), -float(D.X)));
    return L.X > 124650.f && D.X < -1050.f && Off < 33.f && L.Z < Desert::E6PoolZ + 260.f;   // on the pool (not in the channel, where he cannot help where he goes), before it
}

void ADesertDragon::SetState(EState To) { State = To; StateTime = 0.f; }

void ADesertDragon::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!Bones.Num())
    {
        if (auto* M = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/BlueDragon/SK_BlueDragon.SK_BlueDragon"))) Body->SetSkinnedAssetAndUpdate(M); else ++Missing;
        ReadRig(); if (Head != INDEX_NONE) HeadRest = float((Pos[Head] + MouthRel).Z);
        auto Mid = [this](const TCHAR* Path) -> UMaterialInstanceDynamic* { auto* M = LoadObject<UMaterialInterface>(nullptr, Path); if (!M) { ++Missing; return nullptr; } return UMaterialInstanceDynamic::Create(M, this); };
        BoltMat = Mid(TEXT("/Game/Art/Ship/M_ShipBolt.M_ShipBolt")); HaloMat = Mid(TEXT("/Game/Art/Ship/M_ShipBolt.M_ShipBolt")); LaneMat = Mid(TEXT("/Game/Art/Desert/M_DesertLane.M_DesertLane"));
        auto Load = [this](TArray<TObjectPtr<USoundBase>>& Set, const TCHAR* Stem, int32 Count) { for (int32 I = 0; I < Count; ++I) if (auto* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s_%02d.%s_%02d"), Stem, I, Stem, I))) Set.Add(S); Missing += Set.Num() != Count; };
        Load(Growls, TEXT("SFX_DragonGrowl"), 3); Load(Roars, TEXT("SFX_DragonRoar"), 2); Load(Charges, TEXT("SFX_DragonCharge"), 1); Load(Strikes, TEXT("SFX_DragonBreath"), 3);
        Far = NewObject<USoundAttenuation>(this); Far->Attenuation.bSpatialize = true; Far->Attenuation.bAttenuate = true; Far->Attenuation.AttenuationShapeExtents = FVector(1500.f); Far->Attenuation.FalloffDistance = 8000.f;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_DRAGON bones=%d head=%d missing=%d at=%s"), Bones.Num(), Head, Missing, *DesertLocal(GetActorLocation()).ToCompactString());
        if (!Bones.Num()) { SetActorTickEnabled(false); return; }
    }
    Clock += Dt; StateTime += Dt; auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    const float Away = Chuck ? float(FVector::Dist(Chuck->GetActorLocation(), GetActorLocation())) : 1e9f;
    if (Away > 16000.f && State == EState::Watch) return;
    const FVector L = Chuck ? DesertLocal(Chuck->GetActorLocation()) : FVector::ZeroVector;
    switch (State)
    {
    case EState::Watch:
        if (CanSee(Chuck))
        {
            if (!bSeen) { bSeen = true; NoticeLeft = 1.8f; Play(Roars, GetMouth(), .9f); }
            if ((NoticeLeft -= Dt) <= 0.f) { Aim(L); BuildLane(); SetState(EState::WindUp); Play(Charges, GetMouth(), .9f); }
        }
        else if (bSeen && Away > 9000.f) bSeen = false;
        else if (Away < 7000.f && Clock > NextGrowl) { NextGrowl = Clock + Rand.FRandRange(11.f, 20.f); Play(Growls, GetMouth(), .45f); }
        break;
    case EState::WindUp:
        if (StateTime >= WindUpSeconds) { ++Breaths; bHitThis = bShelterThis = false; NextBolt = 0.f; SetState(EState::Breath); Play(Strikes, GetMouth(), 1.f); if (Chuck) Play(Strikes, DesertWorld(FVector(FVector2D(DesertLocal(GetActorLocation())) + LaneDir * 2600.f, Desert::E6PoolZ)), .5f, 1.1f); }
        break;
    case EState::Breath:
    {
        const float Front = FMath::Lerp(LaneFrom, LaneTo, FMath::Min(1.f, StateTime / .14f));
        if ((NextBolt -= Dt) <= 0.f) { NextBolt = .042f; BuildBolts(Front); }
        const FVector2D D = FVector2D(L) - FVector2D(DesertLocal(GetActorLocation()));
        if (Chuck && !bHitThis && InLane(L) && FVector2D::DotProduct(D, LaneDir) < Front)
        {
            if (IsSheltered(L)) { if (!bShelterThis) { bShelterThis = true; ++Sheltered; } }
            else
            {
                const FVector From = GetActorLocation(); if (Chuck->TakeBite(From, 1)) { bHitThis = true; ++Hits; Chuck->Blasted(From, 380.f, 230.f); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_DRAGON_HIT n=%d sanity=%d at=%s"), Hits, Chuck->GetSanity(), *L.ToCompactString()); }
            }
        }
        if (StateTime >= BreathSeconds) { SetState(EState::Spent); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_DRAGON_BREATH n=%d hits=%d sheltered=%d dir=%.2f,%.2f"), Breaths, Hits, Sheltered, LaneDir.X, LaneDir.Y); }
        break;
    }
    case EState::Spent: if (StateTime >= SpentSeconds) { NoticeLeft = 0.f; SetState(EState::Watch); } break;
    }
    Pose(Dt, Chuck);
    // ---- its light: in the ice through the wind-up, then the bolt's own, dying away after
    const float W = State == EState::WindUp ? StateTime / WindUpSeconds : 0.f, Flick = .7f + .3f * FMath::Sin(Clock * 71.f) * FMath::Sin(Clock * 43.f);
    const float Live = State == EState::Breath ? 1.f : State == EState::Spent ? FMath::Exp(-StateTime / .07f) : 0.f;
    if (LaneMat) { LaneMat->SetScalarParameterValue(TEXT("Warn"), W); LaneMat->SetScalarParameterValue(TEXT("Live"), Live); }
    Lane->SetVisibility(W > 0.f || (Live > .01f)); Bolts->SetVisibility(Live > .02f);
    if (BoltMat) BoltMat->SetScalarParameterValue(TEXT("Intensity"), Live * Flick); if (HaloMat) HaloMat->SetScalarParameterValue(TEXT("Intensity"), Live * Flick * .035f);
    MouthLight->SetWorldLocation(GetMouth()); MouthLight->SetIntensity(Live * Flick * 420.f + 130.f * W * W * (.6f + .4f * Flick));
    LaneLight->SetWorldLocation(DesertWorld(FVector(FVector2D(DesertLocal(GetActorLocation())) + LaneDir * 2700.f, Desert::E6PoolZ + 170.f))); LaneLight->SetIntensity(Live * Flick * 240.f);
}

// ---------------------------------------------------------------- how it moves: every bone turned from the pose it was sculpted in
void ADesertDragon::Pose(float Dt, const AChuckCharacter* Chuck)
{
    const float T = Clock, W = State == EState::WindUp ? StateTime / WindUpSeconds : 0.f; const bool bOut = State == EState::Breath;
    // it draws itself up, then throws its head down along the lane and opens its jaws; spent, it lifts it again slowly
    auto To = [Dt](float& V, float Want, float Up, float Down) { V = FMath::FInterpTo(V, Want, Dt, Want > V ? Up : Down); };
    To(Rear, W > 0.f && W < .55f ? 1.f : 0.f, 4.5f, 9.f); To(Lunge, W >= .55f || bOut ? 1.f : 0.f, 8.5f, 1.7f); To(Jaw, bOut ? 1.f : W >= .55f ? .75f : (State == EState::Watch && bSeen && NoticeLeft > .5f) ? .6f : 0.f, 10.f, 3.2f);
    To(Flare, W > 0.f || bOut || (bSeen && NoticeLeft > 0.f) ? 1.f : bSeen ? .35f : 0.f, 6.f, 1.5f);
    // where it looks: down the lane while it breathes, else at him, else about
    const FTransform& X = Body->GetComponentTransform(); FVector At(3000.f, 700.f * FMath::Sin(T * .21f), 150.f);
    if (Chuck && FVector::Dist(Chuck->GetActorLocation(), GetActorLocation()) < 7500.f) At = X.InverseTransformPosition(Chuck->GetActorLocation());
    if (W > 0.f || bOut) At = X.InverseTransformPosition(DesertWorld(FVector(FVector2D(DesertLocal(GetActorLocation())) + LaneDir * (LaneFrom + 350.f), Desert::E6PoolZ)));
    const FVector From = Pos[Head]; const FVector D = At - From; const float WantYaw = FMath::Clamp(FMath::RadiansToDegrees(float(FMath::Atan2(At.Y, FMath::Max(At.X, 1.)))), -78.f, 78.f) * (At.X < 0. ? .55f : 1.f);
    const float Rate = W > 0.f || bOut ? 6.f : 2.2f; NeckYaw = FMath::FInterpTo(NeckYaw, WantYaw * .8f, Dt, Rate);
    HeadYaw = FMath::FInterpTo(HeadYaw, FMath::Clamp(FMath::RadiansToDegrees(float(FMath::Atan2(D.Y, FMath::Max(D.X, 60.)))), NeckYaw - 34.f, NeckYaw + 34.f), Dt, Rate * 1.3f);
    HeadPitch = FMath::FInterpTo(HeadPitch, FMath::Clamp(FMath::RadiansToDegrees(float(FMath::Atan2(-D.Z, D.Size2D()))), -12.f, 46.f) - 12.f * Rear, Dt, Rate * 1.3f);
    const float Breath = FMath::Sin(T * 1.15f), Shiver = bOut ? FMath::Sin(T * 61.f) : 0.f;
    static const float Down[] = {25.f, 21.f, 18.f, 9.f, 0.f}, Up[] = {-9.f, -9.f, -6.f, 4.f, 6.f};
    for (int32 I = 0; I < Bones.Num(); ++I)
    {
        const FBone& B = Bones[I]; const int32 P = B.Parent; const FQuat DP = P == INDEX_NONE ? FQuat::Identity : Delta[P]; FQuat Own = FQuat::Identity; FVector Scale = B.RefScale;
        switch (B.Kind)
        {
        case KHips: Scale *= 1.f + .006f * Breath; break;
        case KChest: Own = Pitch(-.8f * Breath - 3.f * Rear + 4.f * Lunge + .3f * Shiver); Scale *= 1.f + .014f * Breath + .03f * Rear; break;
        case KNeck: Own = Yaw(NeckYaw / 5.f + 1.2f * FMath::Sin(T * .53f - B.Seg * .7f)) * Pitch(Down[B.Seg] * Lunge + Up[B.Seg] * Rear + .9f * FMath::Sin(T * 1.15f - .5f * B.Seg - .6f) + .5f * Shiver); break;
        case KHead: Own = DP.Inverse() * (Yaw(HeadYaw) * Pitch(HeadPitch - HeadRestPitch + .7f * Shiver)); break;
        case KJaw: Own = Pitch(30.f * Jaw + 1.4f * FMath::Max(0.f, Breath) + 1.2f * Shiver); break;
        case KFrill: Own = Yaw(-B.Side * (46.f * Flare - 8.f + 3.f * FMath::Sin(T * 9.f) * Flare)); break;
        case KEye: { const FVector E = DP.Inverse().RotateVector((At - (Pos[P] + DP.RotateVector(B.RefPos - Bones[P].RefPos))).GetSafeNormal()); Own = Yaw(FMath::Clamp(FMath::RadiansToDegrees(float(FMath::Atan2(E.Y, FMath::Max(E.X, .05)))), -9.f, 9.f)); break; }
        case KTail: Own = Yaw((1.f + .75f * B.Seg) * FMath::Sin(T * .62f - B.Seg * .62f) + (B.Seg > 3 ? 5.f * Flare * FMath::Sin(T * 3.1f - B.Seg * .7f) : 0.f)); break;
        case KArm: Own = Roll(B.Side * (2.2f * FMath::Sin(T * .8f + .4f * B.Side) + 9.f * Rear + 5.f * Lunge)) * Yaw(B.Side * (-3.f * Rear + 1.f * Breath)); break;
        case KFore: Own = Roll(B.Side * (1.6f * FMath::Sin(T * .8f - .7f + .4f * B.Side) + 7.f * Flare - 5.f)); break;
        case KFinger: Own = Roll(B.Side * (1.5f * FMath::Sin(T * .8f - 1.2f - .3f * B.Seg) + (Flare - .6f) * (4.f - 2.5f * B.Seg))); break;
        case KTip: Own = Roll(B.Side * (2.4f * FMath::Sin(T * .8f - 2.f - .3f * B.Seg) + 1.2f * Shiver)); break;
        default: break;
        }
        Delta[I] = DP * Own; Pos[I] = P == INDEX_NONE ? B.RefPos : Pos[P] + DP.RotateVector(B.RefPos - Bones[P].RefPos);
        Body->SetBoneTransformByName(B.Name, FTransform(Delta[I] * B.RefRot, Pos[I], Scale), EBoneSpaces::ComponentSpace);
    }
    Body->MarkRefreshTransformDirty();
    if (bOut) HeadDrop = FMath::Max(HeadDrop, HeadRest - float((Pos[Head] + Delta[Head].RotateVector(MouthRel)).Z));
}
