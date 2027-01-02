#include "DesertRaven.h"
#include "ChuckCharacter.h"
#include "DesertLayout.h"
#include "DesertSetting.h"
#include "FeyMesh.h"
#include "DockGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
    TWeakObjectPtr<ADesertRaven> TheRaven;
    // The rock canyons: the one out of the open desert, the gates between the worlds on the road east, the neck north, the great gap.
    struct FRavenCanyon { FVector2D A, B; float R; };
    const FRavenCanyon RavenCanyons[] = {{{9000.f, 300.f}, {20800.f, 1300.f}, 1500.f}, {{37300.f, 1800.f}, {43300.f, 1800.f}, 800.f}, {{57300.f, 1800.f}, {63300.f, 1800.f}, 800.f},
                                         {{78000.f, 1800.f}, {84600.f, 1800.f}, 850.f}, {{1200.f, 7000.f}, {1500.f, 10800.f}, 1900.f}, {{75000.f, -5200.f}, {75000.f, 1200.f}, 1700.f}};
    constexpr float RavenSpeed = 800.f, RavenRing = 950.f, RavenScale = 1.9f, RavenHigh = 3900.f;
    FColor RvCol(float R, float G, float B) { return FLinearColor(R, G, B, 0.f).ToFColor(false); }   // (M_Dark is one colour: a leaf material let the sun through its wings)
    void RvBlob(FMapSurf& S, const FVector& C, const FVector& H, const FColor& Col, int32 Rings = 8)
    {
        const int32 B = S.V.Num(), Ar = 12;
        for (int32 I = 0; I <= Rings; ++I) for (int32 J = 0; J < Ar; ++J)
        {
            const float Ph = PI * I / Rings, Th = 2 * PI * J / Ar; const FVector U(FMath::Cos(Ph), FMath::Sin(Ph) * FMath::Cos(Th), FMath::Sin(Ph) * FMath::Sin(Th));
            S.Vert(C + U * H, (U / H).GetSafeNormal(), FVector2D(J / float(Ar), I / float(Rings)), Col);
        }
        for (int32 I = 0; I < Rings; ++I) for (int32 J = 0; J < Ar; ++J) { const int32 A = B + I * Ar + J, A1 = B + I * Ar + (J + 1) % Ar; S.TriFacing(A, A1, A + Ar, S.N[A]); S.TriFacing(A1, A1 + Ar, A + Ar, S.N[A1]); }
    }
    void RvFeather(FMapSurf& S, TArrayView<const FVector> P, const FColor& Col)
    {
        for (const float F : {1.f, -1.f}) { const int32 B = S.V.Num(); for (const FVector& Q : P) S.Vert(Q + FVector(0, 0, F * .15f), FVector(0, 0, F), FVector2D::ZeroVector, Col); for (int32 I = 1; I + 1 < P.Num(); ++I) S.TriFacing(B, B + I, B + I + 1, FVector(0, 0, F)); }
    }
    constexpr float RvInner = 25.f;   // (to the wrist)
}

ADesertRaven::ADesertRaven()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}
ADesertRaven* ADesertRaven::Get() { return TheRaven.Get(); }
int32 ADesertRaven::CanyonCount() { return UE_ARRAY_COUNT(RavenCanyons); }
FVector ADesertRaven::CanyonMiddle(int32 I) { const FVector2D M = (RavenCanyons[I].A + RavenCanyons[I].B) * .5f; return FVector(M, 0.f); }
int32 ADesertRaven::CanyonAt(const FVector& Local)
{
    for (int32 I = 0; I < UE_ARRAY_COUNT(RavenCanyons); ++I)
    {
        const FRavenCanyon& C = RavenCanyons[I]; const FVector2D P(Local), D = C.B - C.A; const float T = FMath::Clamp(FVector2D::DotProduct(P - C.A, D) / D.SizeSquared(), 0., 1.);
        if (FVector2D::Distance(P, C.A + D * T) < C.R) return I;
    }
    return -1;
}

ADesertRaven* ADesertRaven::Spawn(ADesertSetting* Setting)
{
    if (!Setting) return nullptr; if (TheRaven.IsValid() && TheRaven->GetWorld() == Setting->GetWorld()) return TheRaven.Get();
    FActorSpawnParameters P; P.Owner = Setting; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* R = Setting->GetWorld()->SpawnActor<ADesertRaven>(DesertOrigin(), FRotator::ZeroRotator, P); if (!R) return nullptr;
    TheRaven = R; R->Build();
    // (a scripted run has none but where it asks for one)
    R->bQuiet = FString(FCommandLine::Get()).Contains(TEXT("-Chuck"));
    return R;
}

void ADesertRaven::Build()
{
    Rand.Initialize(static_cast<int32>(FPlatformTime::Cycles()));
    UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_Dark.M_Dark"));
    UMaterialInterface* Matte = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/ChultTemple/M_TempleVoid.M_TempleVoid"));   // (the flat wings and tail would flash in the low sun)
    Frame = NewObject<USceneComponent>(this); Frame->SetupAttachment(RootComponent); Frame->SetMobility(EComponentMobility::Movable); Frame->RegisterComponent(); Frame->SetRelativeScale3D(FVector(RavenScale));
    auto Mesh = [&](USceneComponent* On, const FVector& Off, FMapSurf& S)
    {
        auto* M = NewObject<UProceduralMeshComponent>(this); M->SetupAttachment(On); M->bUseAsyncCooking = false; M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetRelativeLocation(Off); M->RegisterComponent();
        M->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); M->SetMaterial(0, On == Frame && Off.IsZero() ? Mat : Matte); M->SetCastShadow(true); return M;
    };
    const FColor Black = RvCol(.012f, .012f, .016f), Sheen = RvCol(.02f, .021f, .03f), Bill = RvCol(.01f, .01f, .01f);
    FMapSurf B;
    RvBlob(B, FVector(0, 0, 0), FVector(19.f, 6.6f, 6.4f), Black); RvBlob(B, FVector(17.f, 0, 1.2f), FVector(9.f, 4.6f, 4.8f), Black); RvBlob(B, FVector(26.f, 0, 1.6f), FVector(5.6f, 3.5f, 3.6f), Black);   // the body, the shaggy throat, the head
    RvBlob(B, FVector(33.f, 0, 1.f), FVector(5.5f, 1.3f, 1.7f), Bill, 6);
    FMapSurf Tl;
    for (int32 K = -3; K <= 3; ++K)   // the wedge of its tail: the middle feathers the longest
    {
        const float A = FMath::DegreesToRadians(7.5f * K), L = 27.f - 3.4f * FMath::Abs(K); const FVector D(-FMath::Cos(A), FMath::Sin(A), 0), T(D.Y, -D.X, 0), O(-14.f, .9f * K, .2f * FMath::Abs(K));
        const FVector P[] = {O - T * 1.5f, O + D * L * .7f - T * 2.5f, O + D * L - T * .9f, O + D * L + T * .9f, O + D * L * .7f + T * 2.5f, O + T * 1.5f}; RvFeather(Tl, P, K & 1 ? Sheen : Black);
    }
    Mesh(Frame, FVector(0, 0, .01f), Tl);
    Body = Mesh(Frame, FVector::ZeroVector, B);
    for (int32 W = 0; W < 2; ++W)
    {
        const float Sd = W ? 1.f : -1.f; FMapSurf I, O;
        const FVector Arm[] = {FVector(7.f, 0, 0), FVector(11.f, Sd * RvInner * .55f, 0), FVector(10.5f, Sd * RvInner, 0), FVector(-11.f, Sd * RvInner, 0), FVector(-13.5f, Sd * RvInner * .5f, 0), FVector(-11.f, 0, 0)}; RvFeather(I, Arm, Black);
        for (int32 K = 0; K < 6; ++K) { const float Y = (K + .5f) * RvInner / 6.f; const FVector P[] = {FVector(-8.f, Sd * (Y - 2.4f), .2f), FVector(-15.5f, Sd * (Y - 1.6f), .2f), FVector(-15.5f, Sd * (Y + 1.6f), .2f), FVector(-8.f, Sd * (Y + 2.4f), .2f)}; RvFeather(I, P, K & 1 ? Sheen : Black); }
        const FVector Hand[] = {FVector(10.5f, 0, 0), FVector(8.f, Sd * 11.f, 0), FVector(3.f, Sd * 19.f, 0), FVector(-5.f, Sd * 15.f, 0), FVector(-11.f, 0, 0)}; RvFeather(O, Hand, Black);
        for (int32 K = 0; K < 9; ++K)   // the long feathers of the hand: the outer five stand apart like fingers
        {
            const float U = K / 8.f, A = FMath::DegreesToRadians(FMath::Lerp(8.f, 88.f, U)), L = FMath::Lerp(25.f, 15.f, FMath::Abs(U - .22f) * 1.25f); const FVector D(-FMath::Sin(A) * .96f + .1f, Sd * FMath::Cos(A), 0), T = FVector(D.Y, -D.X, 0);
            const FVector C = FMath::Lerp(FVector(5.f, Sd * 16.f, .1f * K), FVector(-8.f, Sd * 2.f, .1f * K), U); const float Wd = K < 5 ? 1.45f : 2.3f;
            const FVector P[] = {C - T * 2.f, C + D * L * .8f - T * Wd, C + D * L, C + D * L * .8f + T * Wd, C + T * 2.f}; RvFeather(O, P, K & 1 ? Sheen : Black);
        }
        WingIn[W] = Mesh(Frame, FVector(5.f, Sd * 4.5f, 3.f), I); WingOut[W] = Mesh(WingIn[W], FVector(0, Sd * RvInner, 0), O);
    }
    for (int32 I = 0; I < 6; ++I) { const FString N = FString::Printf(TEXT("SFX_FeyCrowCall_%02d"), I); if (auto* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s.%s"), *N, *N))) Croaks.Add(S); }
    Falloff = NewObject<USoundAttenuation>(this); Falloff->Attenuation.bAttenuate = true; Falloff->Attenuation.bSpatialize = true; Falloff->Attenuation.AttenuationShapeExtents = FVector(2500.f, 0, 0); Falloff->Attenuation.FalloffDistance = 9000.f;
    Frame->SetVisibility(false, true);
}

void ADesertRaven::Come(int32 Canyon, const FVector& Over)
{
    if (!Frame || Canyon < 0 || Canyon >= CanyonCount()) return;
    const FRavenCanyon& C = RavenCanyons[Canyon]; Way = (C.B - C.A).GetSafeNormal() * (Rand.FRand() < .5f ? 1.f : -1.f); TurnWay = Rand.FRand() < .5f ? 1.f : -1.f;
    // (it wheels round him, as low as leaves the ring and the way in and out clear of the rock)
    Aside = FVector2D(-Way.Y, Way.X) * -TurnWay * RavenRing; float High = 0.f;
    auto Clear = [&](const FVector& A, const FVector& B) { FHitResult H; return !GetWorld()->SweepSingleByChannel(H, DesertWorld(A), DesertWorld(B), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(160.f)); };
    for (float Up = RavenHigh; Up <= 9500.f; Up += 350.f)
    {
        High = static_cast<float>(Over.Z) + Up; bool bClear = true; const FVector Mid(FVector2D(Over), High);
        for (int32 K = 0; bClear && K < 16; ++K) { const float A0 = K * PI / 8.f, A1 = A0 + PI / 8.f; bClear = Clear(Mid + FVector(FMath::Cos(A0), FMath::Sin(A0), 0.f) * RavenRing * 1.1f, Mid + FVector(FMath::Cos(A1), FMath::Sin(A1), 0.f) * RavenRing * 1.1f); }
        for (const float End : {-3500.f, 3500.f}) bClear = bClear && Clear(Mid + FVector(Aside, 0.), Mid + FVector(Aside + Way * End, 0.));
        if (bClear) break;
    }
    Goal = FVector(FVector2D(Over) + Aside, High); At = Goal - FVector(Way, 0.) * 11500.f + FVector(0, 0, 250.f);
    Heading = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)); Stage = 0; Turned = 0.f; TurnGoal = Rand.FRandRange(1, 3) >= 2 ? 720.f : 360.f; Bank = 0.f; Clock = 0.f; Gone = 0.f; FlapAt = 1.f; FlapLeft = 0.f; Strength = 0.f; CallAt = 0.f;
    bFlying = true; ++Visits; Since = 0.f; Frame->SetVisibility(true, true);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_RAVEN canyon=%d high=%.0f turns=%.0f"), Canyon, High - Over.Z, TurnGoal / 360.f);
}
void ADesertRaven::Leave() { bFlying = false; if (Frame) Frame->SetVisibility(false, true); }

void ADesertRaven::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); if (!Chuck || !Frame) return;
    const FVector L = DesertLocal(Chuck->GetActorLocation()); Since += Dt;
    if (!bFlying)
    {
        // seldom: on going into a canyon, every other time, and never twice within two and a half minutes
        const int32 Now = InDesert(Chuck->GetActorLocation()) && !Chuck->IsInDesertArrival() && !Chuck->IsInDesertBlast() ? CanyonAt(L) : -1;
        if (Now != In) { In = Now; Wait = Now >= 0 && Since > 150.f && Rand.FRand() < .5f ? Rand.FRandRange(2.f, 9.f) : -1.f; }
        if (Wait > 0.f && !bQuiet && (Wait -= Dt) <= 0.f) Come(In, L);
        return;
    }
    Dt = FMath::Min(Dt, .1f); Clock += Dt;
    float Rate = 0.f;   // deg/s
    const float Full = FMath::RadiansToDegrees(RavenSpeed / RavenRing);
    if (Stage == 0)
    {
        if (!bQuiet) Goal = FVector(FMath::VInterpTo(Goal, FVector(L.X + Aside.X, L.Y + Aside.Y, Goal.Z), Dt, .4f));   // (it has seen him)
        const FVector D = Goal - At; const float Want = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); Rate = FMath::Clamp(FMath::FindDeltaAngleDegrees(Heading, Want) * .8f, -Full * .5f, Full * .5f);
        if (D.Size2D() < 300.f || FVector2D::DotProduct(FVector2D(D), FVector2D(FMath::Cos(FMath::DegreesToRadians(Heading)), FMath::Sin(FMath::DegreesToRadians(Heading)))) < 0.f) { Stage = 1; CallAt = Clock + Rand.FRandRange(.6f, 1.6f); }
    }
    else if (Stage == 1) { Rate = Full * TurnWay; Turned += Full * Dt; if (Turned >= TurnGoal) Stage = 2; }
    else { Gone += RavenSpeed * Dt; Rate = FMath::Sin(Clock * .5f) * 4.f; if (Gone > 13000.f) { Leave(); return; } }
    const float Lean = FMath::RadiansToDegrees(FMath::Atan(RavenSpeed * FMath::DegreesToRadians(Rate) / 980.f)); Bank = FMath::FInterpTo(Bank, Lean, Dt, 1.6f);
    // (it turns as it has banked, so a turn eases in and out)
    Heading += FMath::RadiansToDegrees(980.f * FMath::Tan(FMath::DegreesToRadians(Bank)) / RavenSpeed) * Dt;
    const float H = FMath::DegreesToRadians(Heading); At += FVector(FMath::Cos(H), FMath::Sin(H), 0.f) * RavenSpeed * Dt;
    // wings: long glides held a little up, now and then a few deep slow beats
    if (Clock >= FlapAt && FlapLeft <= 0.f) { FlapLeft = Rand.RandRange(3, 6) / 2.9f; FlapAt = Clock + FlapLeft + Rand.FRandRange(4.f, 8.f); }
    if (FlapLeft > 0.f) FlapLeft -= Dt; Strength = FMath::FInterpTo(Strength, FlapLeft > .15f ? 1.f : 0.f, Dt, 5.f); Beat += Dt * 2.9f * 2.f * PI;
    const float Stir = 1.2f * FMath::Sin(Clock * 1.7f) + .8f * FMath::Sin(Clock * 2.9f + 1.f), Up = 7.f + Stir + Strength * 27.f * FMath::Sin(Beat), Tip = 5.f + Stir * .5f - Strength * 20.f * FMath::Cos(Beat);
    for (int32 W = 0; W < 2; ++W) { const float Sd = W ? 1.f : -1.f; WingIn[W]->SetRelativeRotation(FRotator(0, 0, -Sd * Up)); WingOut[W]->SetRelativeRotation(FRotator(0, Sd * -3.f, -Sd * Tip)); }
    Frame->SetRelativeLocationAndRotation(At + FVector(0, 0, Strength * -2.5f * FMath::Sin(Beat) + 20.f * FMath::Sin(Clock * .6f)), FRotator(1.5f + 1.5f * FMath::Sin(Clock * .6f), Heading, Bank + Stir * .6f));
    if (CallAt > 0.f && Clock >= CallAt && Croaks.Num())
    {
        ++Calls; CallAt = Calls % 2 && Rand.FRand() < .6f ? Clock + Rand.FRandRange(.9f, 4.f) : 0.f;
        UGameplayStatics::PlaySoundAtLocation(this, Croaks[Rand.RandRange(0, Croaks.Num() - 1)], DesertWorld(At), .6f, Rand.FRandRange(.6f, .68f), 0.f, Falloff);   // (a crow's caw, deepened to a raven's croak)
    }
}

void ReviewDesertRaven(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    UWorld* World = Owner->GetWorld(); auto* PC = World->GetFirstPlayerController(); if (PC) Chuck->DisableInput(PC);
    struct FRun { double Start = 0, Wheel = 0; int32 Stage = 0, Shots = 0, Failures = 0; bool bIn = false; float High = 0, Nearest = 1e9f; TWeakObjectPtr<ACameraActor> Cam; };
    auto R = MakeShared<FRun>(); R->Failures = Failures; R->Start = FPlatformTime::Seconds(); auto Handle = MakeShared<FTimerHandle>();
    ADesertSetting::Enter(World); const int32 Sp = DesertSpotOf(TEXT("DesertE3")); const FVector Stand = DesertSpotWorld(Sp) + FVector(0, 0, 30.f);
    Chuck->ResetAtLocation(Stand); Chuck->SetActorRotation(FRotator(0, 180, 0));
    for (int32 I = 0; I < ADesertRaven::CanyonCount(); ++I) R->Failures += ADesertRaven::CanyonAt(ADesertRaven::CanyonMiddle(I)) != I;
    World->GetTimerManager().SetTimer(*Handle, [=]()
    {
        const double Now = FPlatformTime::Seconds(), T = Now - R->Start; ADesertRaven* B = ADesertRaven::Get(); const FVector P = Chuck->GetActorLocation();
        auto Shoot = [&](const FString& N) { const FString Dir = FPaths::ScreenShotDir() / TEXT("Raven"); IFileManager::Get().MakeDirectory(*Dir, true); FScreenshotRequest::RequestScreenshot(Dir / N + TEXT(".png"), false, false); ++R->Shots; };
        if (R->Stage == 0 && T > 11. && !R->bIn)   // (into the canyon's middle, once its floor is there)
        {
            FHitResult H; const FVector Top = DesertWorld(ADesertRaven::CanyonMiddle(1) + FVector(0, 0, 2500.f)); FCollisionQueryParams Q; Q.AddIgnoredActor(Chuck);
            if (World->LineTraceSingleByChannel(H, Top, Top - FVector(0, 0, 4500.f), ECC_Visibility, Q)) { Chuck->ResetAtLocation(H.ImpactPoint + FVector(0, 0, 45.f)); R->bIn = true; }
        }
        if (R->Stage == 0 && T > 14. && B && R->bIn)
        {
            if (!R->Cam.IsValid()) { FActorSpawnParameters Sp2; Sp2.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; auto* C = World->SpawnActor<ACameraActor>(P + FVector(0, 0, 60.f), FRotator(70, 180, 0), Sp2); C->GetCameraComponent()->SetFieldOfView(85.f); R->Cam = C; if (PC) PC->SetViewTarget(C); }
            R->Failures += ADesertRaven::CanyonAt(DesertLocal(P)) != 1; UE_LOG(LogTemp, Display, TEXT("CHUCK_RAVEN_STAND at=%s canyon=%d failures=%d"), *DesertLocal(P).ToString(), ADesertRaven::CanyonAt(DesertLocal(P)), R->Failures); B->Come(1, DesertLocal(P)); R->Stage = 1;
        }
        else if (R->Stage == 1 && B)
        {
            const USceneComponent* F = B->GetRootComponent()->GetChildComponent(0); const FVector At = F ? F->GetComponentLocation() : FVector::ZeroVector; const float D2 = FVector::Dist2D(At, P);
            if (D2 < R->Nearest) R->Nearest = D2; if (D2 < 1500.f) R->High = At.Z - P.Z;
            if (R->Cam.IsValid()) { const FVector Eye = R->Cam->GetActorLocation(); R->Cam->SetActorRotation((At - Eye).Rotation()); R->Cam->GetCameraComponent()->SetFieldOfView(R->Shots % 2 ? 9.f : 80.f); }
            if (B->IsWheeling() && R->Wheel <= 0.) R->Wheel = Now;
            if (R->Wheel > 0. && Now - R->Wheel > .8 + R->Shots * 1.1 && R->Shots < 8) Shoot(FString::Printf(TEXT("Raven%d"), R->Shots));
            if (!B->IsFlying() || T > 90.)
            {
                R->Failures += B->IsFlying() || B->Visits != 1 || B->Calls < 1 || R->Nearest > 1500.f || R->High < 2500.f || R->Shots < 8;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_RAVEN_TEST_COMPLETE failures=%d canyons=%d visits=%d calls=%d over=%.0f high=%.0f gone=%d"), R->Failures, ADesertRaven::CanyonCount(), B->Visits, B->Calls, R->Nearest, R->High, !B->IsFlying());
                FPlatformMisc::RequestExitWithStatus(false, R->Failures ? 1 : 0);
                const auto Keep = Handle; World->GetTimerManager().ClearTimer(*Keep);   // (last: clearing it destroys this lambda and all it holds)
            }
        }
        else if (T > 60.) { UE_LOG(LogTemp, Display, TEXT("CHUCK_RAVEN_TEST_COMPLETE failures=1 no_raven")); FPlatformMisc::RequestExitWithStatus(false, 1); const auto Keep = Handle; World->GetTimerManager().ClearTimer(*Keep); }
    }, .02f, true);
}
