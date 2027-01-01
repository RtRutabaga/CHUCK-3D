// The red dragon (see DesertRedDragon.h).
#include "DesertRedDragon.h"
#include "DesertSetting.h"
#include "DesertTrio.h"
#include "ChuckCharacter.h"
#include "TempleBeholder.h"
#include "TempleSanctumBattle.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace RedDragonData
{
    enum EPart : uint8 { ROther, RHips, RChest, RNeck, RHead, RJaw, RTail, RFrill, REye, RArm, RFore, RFinger, RTip };   // (DesertDragon.cpp's kinds, in their order)
    constexpr float FloorZ = 976.f;
    // what a pass keeps off: the heroes' shelf (a line within so much of any of them), and the pieces hung in the air round the floor
    const FVector2D Holders[] = {{181560, 2560}, {182120, 2100}, {181620, 1560}}; constexpr float HoldersClear = 340.f;
    const FVector Hung[] = {{179600, 7300, 900}, {182900, 7900, 760}, {186200, 7100, 1000}, {177300, 6500, 600}, {181200, 6100, 640}, {178700, -3700, 880}, {182000, -3300, 940}, {185600, -3400, 980}, {176900, -2700, 640}, {184200, -2100, 500}};
    const FVector2D Landings2[] = {{180650, 3700}, {180750, 520}, {179900, 3000}, {179950, 1250}};
    FQuat PitchQ(float Deg) { return FQuat(FVector::YAxisVector, FMath::DegreesToRadians(Deg)); }
    FQuat YawQ(float Deg) { return FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(Deg)); }
    FQuat RollQ(float Deg) { return FQuat(FVector::XAxisVector, FMath::DegreesToRadians(Deg)); }
    float Smooth(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); }
    double OffLine(const FVector2D& P, const FVector2D& O, const FVector2D& D) { return FMath::Abs(FVector2D::CrossProduct(D, P - O)); }
}

bool ADesertRedDragon::Prepare()
{
    if (bPrepared) return IsReady();
    bPrepared = true; SetActorScale3D(FVector(Size)); SetActorHiddenInGame(true); SetSolid(false);
    if (auto* M = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/BlueDragon/SK_BlueDragon.SK_BlueDragon"))) Body->SetSkinnedAssetAndUpdate(M); else ++Missing;
    ReadRig();
    for (int32 I = 0; I < Body->GetNumMaterials(); ++I) if (UMaterialInterface* Was = Body->GetMaterial(I))
    {
        FString N = Was->GetName(); N.ReplaceInline(TEXT("Blue"), TEXT("Red")); if (auto* Red = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Art/Desert/%s.%s"), *N, *N))) Body->SetMaterial(I, Red); else { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), *N); }
    }
    auto Load = [this](TArray<TObjectPtr<USoundBase>>& Set, const TCHAR* Stem, int32 Count) { for (int32 I = 0; I < Count; ++I) if (auto* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s_%02d.%s_%02d"), Stem, I, Stem, I))) Set.Add(S); Missing += Set.Num() != Count; };
    TArray<TObjectPtr<USoundBase>> Roar4, Loop; Load(Roar4, TEXT("SFX_RedDragonRoar"), 4); auto Of = [this](ESnd W) -> TArray<TObjectPtr<USoundBase>>& { return Set[int32(W)]; };
    if (Roar4.Num() == 4) { Of(ESnd::Arrive) = {Roar4[0]}; Of(ESnd::Roar) = {Roar4[1], Roar4[2]}; Of(ESnd::Leave) = {Roar4[3]}; }
    Load(Of(ESnd::Growl), TEXT("SFX_RedDragonGrowl"), 3); Load(Of(ESnd::Intake), TEXT("SFX_RedDragonIntake"), 1); Load(Of(ESnd::Burst), TEXT("SFX_RedDragonFireBurst"), 1); Load(Of(ESnd::Tail), TEXT("SFX_RedDragonFireTail"), 1); Load(Of(ESnd::Wing), TEXT("SFX_RedDragonWing"), 4);
    Load(Of(ESnd::FlyBy), TEXT("SFX_RedDragonFlyBy"), 1); Load(Of(ESnd::Land), TEXT("SFX_RedDragonLand"), 1); Load(Of(ESnd::Spit), TEXT("SFX_RedDragonSpit"), 3); for (const auto& S : Set) Kept.Append(S);
    if (auto* S = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_RedDragonFire_Loop.SFX_RedDragonFire_Loop"))) Loop.Add(S); else ++Missing;
    Far = NewObject<USoundAttenuation>(this); Far->Attenuation.bSpatialize = true; Far->Attenuation.bAttenuate = true; Far->Attenuation.AttenuationShapeExtents = FVector(3200.f); Far->Attenuation.FalloffDistance = 15000.f;
    FireLoop = NewObject<UAudioComponent>(this); FireLoop->bAutoActivate = false; FireLoop->bAutoDestroy = false; FireLoop->SetupAttachment(GetRootComponent()); FireLoop->RegisterComponent(); FireLoop->AttenuationSettings = Far; if (Loop.Num()) FireLoop->SetSound(Loop[0]);
    MouthLight->SetLightColor(FLinearColor(1.f, .5f, .16f)); MouthLight->SetCastShadows(false); LaneLight->SetVisibility(false); Bolts->SetVisibility(false); Lane->SetVisibility(false);
    Rand.Initialize(20261226); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_RED_DRAGON bones=%d missing=%d"), Bones.Num(), Missing); return IsReady();
}

void ADesertRedDragon::SetSolid(bool b) { TArray<UCapsuleComponent*> C; GetComponents(C); for (auto* K : C) K->SetCollisionEnabled(b ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); }
void ADesertRedDragon::SetFlight(EFlight To) { UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_RED_DRAGON_FLIGHT %d passes=%d landings=%d at=%s"), int32(To), Passes, Landings, *At.ToString()); Flight = To; FlightTime = 0.f; if (To != EFlight::Pass) bBreathing = false; SetSolid(To == EFlight::Ground); }
void ADesertRedDragon::Vanish() { SetFlight(EFlight::Away); SetActorHiddenInGame(true); MouthLight->SetIntensity(0.f); Passes = Landings = 0; SpitLeft = IntakeLeft = FireFor = 0.f; bFireHeard = false; if (FireLoop) FireLoop->Stop(); DrewOn = BurstOn = FlewOn = GrowledOn = 0; }
void ADesertRedDragon::Speak() { Sound(ESnd::Growl, .8f); }

// going with it, from its mouth (its wings, its weight and the air it moves: from its middle); never the same one twice running
void ADesertRedDragon::Sound(ESnd What, float Volume, float Pitch)
{
    const int32 W = int32(What); TArray<TObjectPtr<USoundBase>>& Of = Set[W]; if (!Of.Num()) return;
    int32 K = Rand.RandRange(0, Of.Num() - 1); if (Of.Num() > 1 && K == LastPick[W]) K = (K + 1) % Of.Num(); LastPick[W] = K; ++Heard[W];
    const bool bMouth = What != ESnd::Wing && What != ESnd::FlyBy && What != ESnd::Land; const FVector From = bMouth ? GetMouth() : GetActorLocation();
    UGameplayStatics::SpawnSoundAttached(Of[K], GetRootComponent(), NAME_None, From, FRotator::ZeroRotator, EAttachLocation::KeepWorldPosition, false, Volume, Pitch * Rand.FRandRange(.97f, 1.03f), 0.f, Far);
}

void ADesertRedDragon::DrawBreath() { if (DrewOn == Passes || bBreathing) return; DrewOn = Passes; IntakeLeft = IntakeSeconds; Sound(ESnd::Intake, .85f); }

// its fire: catching once a pass, burning as long as it falls (over the gaps in the floor it only sinks), and dying away
void ADesertRedDragon::HearFire()
{
    if (!FireLoop) return;
    if (bBreathing) { FVector2D Foot; const FVector M = GetMouth(); FireLoop->SetWorldLocation(GetFoot(Foot) ? (M + DesertWorld(FVector(Foot, RedDragonData::FloorZ + 100.))) * .5 : M); }
    if (bBreathing == bFireHeard) return;
    bFireHeard = bBreathing;
    if (bBreathing) { FireFor = Clock; if (BurstOn != Passes) { BurstOn = Passes; Sound(ESnd::Burst, 1.f); } FireLoop->FadeIn(.18f, .8f, Rand.FRandRange(0.f, 4.f)); }
    else { FireLoop->FadeOut(.35f, 0.f); if (Clock - FireFor > .5f) Sound(ESnd::Tail, .9f); }
}

void ADesertRedDragon::LogHeard() const
{
    auto N = [this](ESnd W) { return Heard[int32(W)]; };
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_RED_DRAGON_HEARD roars=%d growls=%d intakes=%d bursts=%d tails=%d flybys=%d landings=%d spits=%d wings=%d"), N(ESnd::Arrive) + N(ESnd::Roar) + N(ESnd::Leave), N(ESnd::Growl), N(ESnd::Intake), N(ESnd::Burst), N(ESnd::Tail), N(ESnd::FlyBy), N(ESnd::Land), N(ESnd::Spit), N(ESnd::Wing));
}

void ADesertRedDragon::Begin(const FVector2D& Over, const FVector2D& Dir)
{
    bLocked = true; Through = Over; PassDir = Dir.GetSafeNormal(); Along = Along0 = -9500.f; Height0 = 2500.f; At = FVector(Through + PassDir * Along, RedDragonData::FloorZ + Height0); Vel = FVector(PassDir * PassSpeed, 0.);
    YawNow = float(FMath::RadiansToDegrees(FMath::Atan2(PassDir.Y, PassDir.X))); PitchNow = BankNow = 0.f; SetActorHiddenInGame(false); SetActorLocationAndRotation(DesertWorld(At), FRotator(0, YawNow, 0)); ++Passes; SetFlight(EFlight::Pass); Sound(ESnd::Arrive, 1.f);
}

void ADesertRedDragon::Course(const FVector& To, const FVector& V, float Seconds) { P0 = At; V0 = Vel; P1 = To; V1 = V; Span = FMath::Max(.5f, Seconds); }

// the line from From at him, turned as little as will keep it off the heroes; what it costs in crossing them or what hangs in the air
FVector2D ADesertRedDragon::Clear(const FVector2D& From, const FVector2D& Him, float& Cost)
{
    using namespace RedDragonData; const FVector2D To = (Him - From).GetSafeNormal(); FVector2D Best = To; Cost = 1e9f;
    for (int32 K = 0; K < 25; ++K)
    {
        const float A = FMath::DegreesToRadians(((K + 1) / 2) * (K % 2 ? 1.f : -1.f) * 1.2f); const FVector2D D(To.X * FMath::Cos(A) - To.Y * FMath::Sin(A), To.X * FMath::Sin(A) + To.Y * FMath::Cos(A)); float C = FMath::Abs(A) * float(FVector2D::Distance(From, Him)) * .3f;   // (a line that misses him by its own half width: 40)
        for (const FVector2D& H : Holders) if (OffLine(H, From, D) < HoldersClear) C += 100.f;
        for (const FVector& H : Hung) if (OffLine(FVector2D(H), From, D) < H.Z + 250.) C += 30.f;
        if (C < Cost) { Cost = C; Best = D; }
    }
    return Best;
}

// off the floor and round to where the next line starts from: of twenty-four ways in, the clearest, and not the one it has just flown
void ADesertRedDragon::ChooseClimb(const FVector2D& Him)
{
    float Best = 1e9f; FVector2D From(Him), Dir(1.f, 0.f);
    for (int32 K = 0; K < 24; ++K)
    {
        const float A = K * UE_TWO_PI / 24.f; const FVector2D S = Him + FVector2D(FMath::Cos(A), FMath::Sin(A)) * 7200.; float C; const FVector2D D = Clear(S, Him, C);
        C += 14.f * float(FMath::Abs(FVector2D::DotProduct(D, PassDir))) + Rand.FRandRange(0.f, 10.f); const FVector2D Fw(FMath::Cos(FMath::DegreesToRadians(YawNow)), FMath::Sin(FMath::DegreesToRadians(YawNow))); C -= 8.f * float(FVector2D::DotProduct((S - FVector2D(At)).GetSafeNormal(), Fw));
        if (C < Best) { Best = C; From = S; Dir = D; }
    }
    Vel = FVector(FRotator(0, YawNow, 0).Vector() * 420. + FVector(0, 0, 520)); Course(FVector(From, RedDragonData::FloorZ + 1900.), FVector(Dir * PassSpeed, -120.), 6.6f); SetFlight(EFlight::Climb);
}

void ADesertRedDragon::GoAway()
{
    if (Flight == EFlight::Away || Flight == EFlight::Leave) return;
    const FVector2D D = Flight == EFlight::Ground ? FVector2D(FRotator(0, YawNow, 0).Vector()) : FVector2D(Vel).GetSafeNormal(); if (Flight == EFlight::Ground) Vel = FVector(D * 420., 520.);
    Course(FVector(FVector2D(At) + D * 9000. + FVector2D(-D.Y, D.X) * 3500., 6500.), FVector(D * 1100., 500.), 9.f); SetFlight(EFlight::Leave); Sound(ESnd::Leave, 1.f); LogHeard();
}

bool ADesertRedDragon::GetFoot(FVector2D& Out) const { if (Flight != EFlight::Pass) return false; Out = Through + PassDir * (Along + FootAhead); return true; }
bool ADesertRedDragon::GetFootIn(float Seconds, FVector2D& Out) const { const float A = Along + FootAhead + PassSpeed * Seconds; if (Flight != EFlight::Pass || (!bLocked && A <= -1700.f)) return false; Out = Through + PassDir * A; return true; }

void ADesertRedDragon::Tick(float Dt)
{
    AActor::Tick(Dt); if (!bPrepared || Flight == EFlight::Away || !Bones.Num()) return;
    using namespace RedDragonData; Clock += Dt; FlightTime += Dt; SpitLeft = FMath::Max(0.f, SpitLeft - Dt); IntakeLeft = FMath::Max(0.f, IntakeLeft - Dt); auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); const FVector Was = At; const FVector2D Him = Chuck ? FVector2D(DesertLocal(Chuck->GetActorLocation())) : FVector2D(180350, 2350);
    auto OnCourse = [&]()
    {
        const float U = FMath::Clamp(FlightTime / Span, 0.f, 1.f), U2 = U * U, U3 = U2 * U; const FVector T0 = V0 * Span, T1 = V1 * Span;
        At = P0 * (2 * U3 - 3 * U2 + 1) + T0 * (U3 - 2 * U2 + U) + P1 * (-2 * U3 + 3 * U2) + T1 * (U3 - U2); return U >= 1.f;
    };
    switch (Flight)
    {
    case EFlight::Pass:
    {
        Along += PassSpeed * Dt;
        if (!bLocked)
        {
            // coming in, it turns after him, a little; from 17 m short of him its line is set (his cue is the floor's glow, a second before the fire)
            float C; const FVector2D S = Through + PassDir * Along, D = Clear(S, Him, C); const float A0 = float(FMath::Atan2(PassDir.Y, PassDir.X)), Turn = FMath::Clamp(FMath::FindDeltaAngleRadians(A0, float(FMath::Atan2(D.Y, D.X))), -.35f * Dt, .35f * Dt);
            PassDir = FVector2D(FMath::Cos(A0 + Turn), FMath::Sin(A0 + Turn)); const float Was0 = Along; Along = -float(FVector2D::DotProduct(Him - S, PassDir)); Through = S - PassDir * Along; Along0 += Along - Was0; bLocked = Along + FootAhead > -1700.f;
            if (bLocked) UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_RED_DRAGON_LINE pass=%d misses=%.0f dir=%.0f from=%s him=%s"), Passes, OffLine(Him, Through, PassDir), YawNow, *At.ToString(), *Him.ToString());
        }
        const float High = Low + 2600.f * Smooth((FMath::Abs(Along) - 3600.f) / 6500.f), Own = Smooth((Along - Along0) / 3200.f);
        At = FVector(Through + PassDir * Along, FloorZ + FMath::Lerp(FMath::Max(Height0 - (Along - Along0) * .1f, High), High, Own));
        if (FlewOn != Passes && FVector2D::DotProduct(Him - FVector2D(At), PassDir) < 1.7 * PassSpeed) { FlewOn = Passes; Sound(ESnd::FlyBy, .8f); }   // (the recording is nearest 1.7 s in)
        if (Along > PassHalf)
        {
            Vel = (At - Was) / FMath::Max(Dt, .001f); const ADesertTrio* Trio = ADesertTrio::Get(GetWorld()); float Best = 1e9f; FVector2D Spot = Landings2[0];
            for (const FVector2D& S : Landings2) { bool bFloor = Trio != nullptr; for (int32 K = 0; K < 6 && bFloor; ++K) bFloor = !Trio->OpenAt(DesertWorld(FVector(S + FVector2D(FMath::Cos(K * 1.05), FMath::Sin(K * 1.05)) * 230., FloorZ)), 0.f); const float D = float(FVector2D::Distance(S, Him)), C = (bFloor ? 0.f : 1e6f) + FMath::Abs(D - 1450.f) + (D < 900.f ? 5000.f : 0.f); if (C < Best) { Best = C; Spot = S; } }
            const FVector2D Face = (Him - Spot).GetSafeNormal(); Course(FVector(Spot, FloorZ - 2.), FVector(Face * 260., -260.), FMath::Clamp(float(FVector::Dist(At, FVector(Spot, FloorZ))) / 900.f, 5.2f, 7.f)); bTouched = false; SetFlight(EFlight::Descent);
        }
        break;
    }
    case EFlight::Descent:
        if (OnCourse()) { ++Landings; Vel = FVector::ZeroVector; SetFlight(EFlight::Ground); Sound(ESnd::Land, 1.f); BeholderShake(GetWorld(), DesertWorld(At), .6f, 3500.f, 1); if (auto* B = ATempleSanctumBattle::GetDesert(GetWorld())) for (int32 K = 0; K < 10; ++K) B->Dust(DesertWorld(At + FVector(FMath::Cos(K * .63f) * 260., FMath::Sin(K * .63f) * 260., 8.)), FVector(FMath::Cos(K * .63f), FMath::Sin(K * .63f), .3f), 3, 90.f); }
        break;
    case EFlight::Ground: if (FlightTime > .7f && GrowledOn != Landings) { GrowledOn = Landings; Speak(); } if (FlightTime >= GroundSeconds) { ChooseClimb(Him); Sound(ESnd::Roar, .9f); } break;
    case EFlight::Climb:
        if (OnCourse()) { float C; const FVector2D S(At); PassDir = Clear(S, Him, C); const double T = FVector2D::DotProduct(Him - S, PassDir); Through = S + PassDir * T; Along = Along0 = float(-T); Height0 = float(At.Z) - FloorZ; ++Passes; bLocked = false; SetFlight(EFlight::Pass); Sound(ESnd::Roar, 1.f); }
        break;
    case EFlight::Leave: if (OnCourse()) { const int32 A = Passes, B = Landings; Vanish(); Passes = A; Landings = B; return; } break;
    default: break;
    }
    // ---- the way it is turned: along its going, leaning into its turns; on the ground, slowly after him
    const float Before = YawNow;
    if (Flight == EFlight::Ground)
    {
        const float Want = float((FVector(Him, 0.) - FVector(At.X, At.Y, 0.)).Rotation().Yaw); YawNow += FMath::Clamp(FMath::FindDeltaAngleDegrees(YawNow, Want), -38.f * Dt, 38.f * Dt); PitchNow = FMath::FInterpTo(PitchNow, 0.f, Dt, 5.f); BankNow = FMath::FInterpTo(BankNow, 0.f, Dt, 5.f);
    }
    else
    {
        const FVector Go = (At - Was) / FMath::Max(Dt, .001f); Vel = Go; const float Flat = float(Go.Size2D());
        if (Flat > 40.f) YawNow += FMath::Clamp(FMath::FindDeltaAngleDegrees(YawNow, float(Go.Rotation().Yaw)), -130.f * Dt, 130.f * Dt);
        const float Rate = FMath::FindDeltaAngleDegrees(Before, YawNow) / FMath::Max(Dt, .001f), Brake = Flight == EFlight::Descent ? Smooth((FlightTime - Span + 1.6f) / 1.2f) : 0.f, Lift = Flight == EFlight::Climb || Flight == EFlight::Leave ? 1.f - Smooth(FlightTime / 1.8f) : 0.f;
        PitchNow = FMath::FInterpTo(PitchNow, FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(float(Go.Z), FMath::Max(Flat, 300.f))), -26.f, 34.f) * (1.f - Brake) + 27.f * Brake + 10.f * Lift, Dt, 3.5f); BankNow = FMath::FInterpTo(BankNow, FMath::Clamp(Rate * .8f, -48.f, 48.f), Dt, 2.6f);
    }
    // (settling onto its feet as it lands)
    SetActorLocationAndRotation(DesertWorld(At + FVector(0, 0, Flight == EFlight::Ground ? 0.f : 14.f * FMath::Sin(FlapPhase + .6f) * FlapAmp)), FRotator(PitchNow, YawNow, BankNow));
    FlyPose(Dt, Chuck); HearFire();
    const float Flick = .75f + .25f * FMath::Sin(Clock * 43.f) * FMath::Sin(Clock * 29.f); MouthLight->SetWorldLocation(GetMouth()); MouthLight->SetIntensity((bBreathing ? 520.f : SpitLeft > 0.f ? 300.f : IntakeLeft > 0.f ? 170.f * (1.f - IntakeLeft / IntakeSeconds) : 0.f) * Flick);
}

// every bone turned from the pose it was sculpted in: sitting, its neck up and its wings half raised
void ADesertRedDragon::FlyPose(float Dt, const AChuckCharacter* Chuck)
{
    using namespace RedDragonData; const bool bDown = Flight == EFlight::Ground; const float T = Clock;
    const bool bHard = Flight == EFlight::Climb || Flight == EFlight::Leave || (Flight == EFlight::Descent && FlightTime > Span - 2.2f);
    auto To = [Dt](float& V, float Want, float Rate) { V = FMath::FInterpTo(V, Want, Dt, Rate); };
    To(FlapAmp, bDown ? 0.f : bHard ? 1.f : Flight == EFlight::Pass && FMath::Abs(Along) < 3300.f ? .42f : .75f, 2.6f); To(NeckOut, bDown ? 0.f : 1.f, 2.4f); To(JawNow, bBreathing || SpitLeft > 0.f ? 1.f : IntakeLeft > 0.f ? .35f : bDown && FlightTime < 1.9f ? .4f : 0.f, 11.f);
    const float Before = FMath::Fmod(FlapPhase, UE_TWO_PI); FlapPhase += Dt * UE_TWO_PI * (bHard ? 1.25f : .85f); if (FlapAmp > .3f && Before < 1.6f && FMath::Fmod(FlapPhase, UE_TWO_PI) >= 1.6f) Sound(ESnd::Wing, .65f * FlapAmp, bHard ? 1.1f : .95f);
    // the ground target for its head: where its fire falls, or him
    const FTransform& X = Body->GetComponentTransform(); FVector Look(2500.f, 0.f, 200.f); FVector2D Foot; if (GetFoot(Foot) && bBreathing) Look = X.InverseTransformPosition(DesertWorld(FVector(Foot, FloorZ))); else if (bDown && Chuck) Look = X.InverseTransformPosition(Chuck->GetActorLocation());
    const FVector From = Pos[Head], D = Look - From; To(HeadYaw, FMath::Clamp(FMath::RadiansToDegrees(float(FMath::Atan2(D.Y, FMath::Max(D.X, 60.)))), -45.f, 45.f), 4.f); To(HeadPitch, FMath::Clamp(FMath::RadiansToDegrees(float(FMath::Atan2(-D.Z, D.Size2D()))), -14.f, 52.f), 5.f); To(NeckYaw, HeadYaw * .7f, 3.f);
    const float Spit = SpitLeft > 0.f ? FMath::Sin(UE_PI * (1.f - SpitLeft / .5f)) : 0.f, S1 = FMath::Sin(FlapPhase), S2 = FMath::Sin(FlapPhase - .85f), S3 = FMath::Sin(FlapPhase - 1.5f), S4 = FMath::Sin(FlapPhase - 2.1f), Breath = FMath::Sin(T * 1.2f), Up = 1.f - NeckOut;
    static const float Reach[] = {21.f, 17.f, 13.f, 9.f, 5.f}, Low5[] = {10.f, 9.f, 8.f, 3.f, 0.f};
    for (int32 I = 0; I < Bones.Num(); ++I)
    {
        const FBone& B = Bones[I]; const int32 P = B.Parent; const FQuat DP = P == INDEX_NONE ? FQuat::Identity : Delta[P]; FQuat Own = FQuat::Identity; FVector Scale = B.RefScale;
        switch (B.Kind)
        {
        case RHips: Scale *= 1.f + .006f * Breath; break;
        case RChest: Own = PitchQ(-.9f * Breath + 2.5f * S1 * FlapAmp + 5.f * Spit); Scale *= 1.f + .014f * Breath; break;
        case RNeck: Own = YawQ(NeckYaw / 5.f + 1.3f * FMath::Sin(T * .7f - B.Seg * .7f)) * PitchQ(Reach[B.Seg] * NeckOut + Low5[B.Seg] * (Up * .55f + Spit) - 2.2f * S2 * FlapAmp); break;
        case RHead: Own = DP.Inverse() * (YawQ(HeadYaw) * PitchQ(HeadPitch - 16.f)); break;
        case RJaw: Own = PitchQ(31.f * JawNow + 1.2f * FMath::Max(0.f, Breath)); break;
        case RFrill: Own = YawQ(-B.Side * (30.f * JawNow - 8.f + 14.f * Up)); break;
        case RTail: Own = YawQ((1.f + .6f * B.Seg) * FMath::Sin(T * .9f - B.Seg * .6f) - .5f * BankNow / 7.f) * PitchQ(1.6f * FMath::Sin(FlapPhase - 1.f - B.Seg * .5f) * FlapAmp); break;
        // (positive lifts the wing; it was sculpted with them lifted)
        case RArm: Own = RollQ(B.Side * ((-20.f + 40.f * S1) * FlapAmp + (1.f - FlapAmp) * (NeckOut * -20.f + Up * 6.f) + 2.f * Breath)) * YawQ(B.Side * (-6.f * S2 * FlapAmp)); break;
        case RFore: Own = RollQ(B.Side * ((-4.f + 26.f * S2) * FlapAmp - 6.f * NeckOut)); break;
        case RFinger: Own = RollQ(B.Side * (9.f * S3 * FlapAmp)); break;
        case RTip: Own = RollQ(B.Side * (8.f * S4 * FlapAmp + 1.6f * FMath::Sin(T * 7.f - B.Seg) * NeckOut)); break;
        default: break;
        }
        Delta[I] = DP * Own; Pos[I] = P == INDEX_NONE ? B.RefPos : Pos[P] + DP.RotateVector(B.RefPos - Bones[P].RefPos);
        Body->SetBoneTransformByName(B.Name, FTransform(Delta[I] * B.RefRot, Pos[I], Scale), EBoneSpaces::ComponentSpace);
    }
    Body->MarkRefreshTransformDirty();
}
