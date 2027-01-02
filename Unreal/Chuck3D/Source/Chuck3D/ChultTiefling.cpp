#include "ChultTiefling.h"
#include "ChuckCharacter.h"
#include "ChultLanding.h"
#include "ChultPath.h"
#include "DockNPC.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

// (2027-01-02) The lost tiefling at the old road's dead end: see ChultTiefling.h.
namespace
{
    constexpr float FeetDown = 90.f, HomeAlong = 620.f, Reach = 560.f;   // his home this far up the road from where it ends; how far from it he strays
    constexpr float NearChuck = 270.f;
    bool Floor(UWorld* World, const FVector& Local, FVector& Feet)
    {
        const FVector G = AChultLanding::FloorOrigin();
        FCollisionQueryParams Q(SCENE_QUERY_STAT(ChultTieflingPlace), false); FHitResult Hit;
        const FCollisionObjectQueryParams Static(ECC_WorldStatic);
        if (!World->LineTraceSingleByObjectType(Hit, G + Local + FVector(0, 0, 260), G + Local - FVector(0, 0, 260), Static, Q) || Hit.ImpactNormal.Z < .88f) return false;
        if (World->OverlapAnyTestByObjectType(Hit.ImpactPoint + FVector(0, 0, 105), FQuat::Identity, Static, FCollisionShape::MakeCapsule(42.f, 75.f), Q)) return false;
        Feet = Hit.ImpactPoint; return true;
    }
    // His feet have worn a clearing where the road ends, and a narrow way along the road to it: no leaves standing there (the
    // road's last stretch was waist deep in them, and he could not be seen). Only plants without collision; trees and stones stay.
    int32 Trample(UWorld* World, const TArray<FVector>& Road)
    {
        constexpr float Yard = 1150.f, Way = 5600.f; int32 Gone = 0;
        const FVector G = AChultLanding::FloorOrigin(); const FBox2D Near(FVector2D(G.X - 7400., G.Y - 7400.), FVector2D(G.X - 1000., G.Y - 800.));
        for (TActorIterator<AChultLanding> It(World); It; ++It)
        {
            TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Sets(*It);
            for (UHierarchicalInstancedStaticMeshComponent* H : Sets)
            {
                const UStaticMesh* M = H->GetStaticMesh(); if (!M || H->GetCollisionEnabled() != ECollisionEnabled::NoCollision) continue;
                const FString Name = M->GetName();
                if (!Name.Contains(TEXT("Fern")) && !Name.Contains(TEXT("ElephantEar")) && !Name.Contains(TEXT("Shrub")) && !Name.Contains(TEXT("Palm"))) continue;
                TArray<int32> Out; FTransform X;
                for (int32 I = 0; I < H->GetInstanceCount(); ++I)
                {
                    if (!H->GetInstanceTransform(I, X, true) || !Near.IsInside(FVector2D(X.GetLocation()))) continue;
                    const FVector P = X.GetLocation() - G; float Along = 0.f;
                    for (int32 K = 1; K < Road.Num() && Along < Way; ++K)
                    {
                        const FVector2D A(Road[K - 1]), B(Road[K]), Q(P); const double L = FVector2D::Distance(A, B), U = FMath::Clamp(FVector2D::DotProduct(Q - A, B - A) / FMath::Max(1., L * L), 0., 1.);
                        const double Off = FVector2D::Distance(Q, FMath::Lerp(A, B, U)), At = Along + L * U;
                        if (Off < (At < Yard ? 400. : FMath::Lerp(300., 190., FMath::Clamp((At - Yard) / 1200., 0., 1.)))) { Out.Add(I); break; }
                        Along += static_cast<float>(L);
                    }
                }
                if (Out.Num()) { H->RemoveInstances(Out); Gone += Out.Num(); }
            }
        }
        return Gone;
    }
    bool Open(UWorld* World, const FVector& A, const FVector& B)
    {
        FCollisionQueryParams Q(SCENE_QUERY_STAT(ChultTieflingWay), false); FHitResult Hit;
        return !World->SweepSingleByObjectType(Hit, A + FVector(0, 0, 110), B + FVector(0, 0, 110), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeCapsule(34.f, 74.f), Q);
    }
}

AChultTiefling::AChultTiefling()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AChultTiefling::Spawn(UWorld* World)
{
    if (!World) return;
    for (TActorIterator<AChultTiefling> It(World); It; ++It) return;   // once
    World->SpawnActor<AChultTiefling>();
}

bool AChultTiefling::Place()
{
    const TArray<FVector>& Road = ChultNearRoad();
    if (Road.Num() < 2) return false;   // (the road is laid .6 s after the set)
    UWorld* World = GetWorld();
    float Left = HomeAlong; FVector P = Road[0], D = (Road[1] - Road[0]).GetSafeNormal2D();
    for (int32 I = 1; I < Road.Num(); ++I)
    {
        const float L = static_cast<float>(FVector::Dist2D(Road[I - 1], Road[I])); D = (Road[I] - Road[I - 1]).GetSafeNormal2D();
        if (Left <= L) { P = Road[I - 1] + D * Left; break; }
        Left -= L;
    }
    const FVector Side(-D.Y, D.X, 0.); FVector Feet; Spots.Reset();
    if (!Floor(World, P, Feet)) return false;
    Home = Feet; Spots.Add(Feet); const int32 Gone = Trample(World, Road);
    for (int32 Try = 0; Try < 160 && Spots.Num() < 14; ++Try)
    {
        const FVector L = P + D * R.FRandRange(-Reach * .95f, Reach * .9f) + Side * R.FRandRange(-210.f, 210.f);
        if (!Floor(World, L, Feet)) continue;
        bool bGood = FMath::Abs(Feet.Z - Home.Z) < 90.;
        for (const FVector& S : Spots) bGood &= FVector::Dist2D(S, Feet) > 130.;
        if (bGood) Spots.Add(Feet);
    }
    if (Spots.Num() < 4) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_TIEFLING_NO_ROOM spots=%d"), Spots.Num()); }
    ADockNPC* N = ADockNPC::SpawnHuman(World, EDockHuman::Tiefling, Home, static_cast<float>((-D).Rotation().Yaw));
    if (!N) return false;
    N->DisplayName = TEXT("Tiefling");   // (no lines yet: the user's to give)
    N->Tags.Add(TEXT("ChultTiefling"));
    N->BeginWalker(false, true); N->SetWalkTurn(70.f);
    Him = N;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TIEFLING placed=1 spots=%d trampled=%d home=%s"), Spots.Num(), Gone, *(Home - AChultLanding::FloorOrigin()).ToString());
    FString Way; float Gone2 = 0.f;   // (for stills along it: Tools/shots)
    for (int32 I = 1; I < Road.Num() && Gone2 < 9500.f; ++I) { Way += FString::Printf(TEXT(" %.0f,%.0f"), Road[I].X, Road[I].Y); Gone2 += static_cast<float>(FVector::Dist2D(Road[I], Road[I - 1])); }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TIEFLING_ROAD%s"), *Way);
    Begin(EBeat::Look);
    return true;
}

void AChultTiefling::Begin(EBeat Next)
{
    if (Beat != EBeat::Walk || Next != EBeat::Walk) Before = Beat;
    Beat = Next; Clock = 0.f; bBack = false; TurnBackAt = -1.f;
    const FVector Here = Him->GetActorLocation() - FVector(0, 0, FeetDown);
    const auto Far = [&](float Yaw, float Up) { return Here + FRotator(0.f, Yaw, 0.f).Vector() * 900. + FVector(0, 0, 160.f + Up); };
    const float Face = static_cast<float>(Him->GetActorRotation().Yaw);
    switch (Next)
    {
    case EBeat::Walk:
    {
        // somewhere else he can get to straight; now and then he thinks better of it half way
        TArray<int32> Ways; for (int32 I = 0; I < Spots.Num(); ++I) if (I != At && FVector::Dist2D(Spots[I], Here) > 180. && Open(GetWorld(), Here, Spots[I])) Ways.Add(I);
        if (!Ways.Num()) { Begin(EBeat::Look); return; }
        To = Ways[R.RandRange(0, Ways.Num() - 1)]; Speed = R.FRandRange(58.f, 82.f); Length = 16.f;
        if (R.FRand() < .35f) TurnBackAt = R.FRandRange(1.8f, 3.2f);
        ++Told.Walks; break;
    }
    case EBeat::Look: Length = R.FRandRange(3.6f, 5.6f); Aim = Far(Face + 70.f, 60.f); ++Told.Looks; break;
    case EBeat::Shade: Length = R.FRandRange(4.2f, 5.6f); Aim = Far(Face + R.FRandRange(-20.f, 20.f), 120.f); ++Told.Shades; break;
    case EBeat::Chin: Length = R.FRandRange(4.f, 6.f); Aim = Far(Face + R.FRandRange(-25.f, 25.f), -260.f); ++Told.Chins; break;
    case EBeat::Shrug: Length = 2.6f; Aim = Far(Face + 30.f, 0.f); ++Told.Shrugs; break;
    case EBeat::Meet: Length = R.FRandRange(4.5f, 6.5f); ++Told.Meets; break;
    }
}

void AChultTiefling::Choose()
{
    // never the same thing twice running; after standing a while he sets off again
    if (Beat != EBeat::Walk && (Before != EBeat::Walk || R.FRand() < .8f)) { Begin(EBeat::Walk); return; }
    if (!Bag.Num()) Bag = {EBeat::Look, EBeat::Shade, EBeat::Chin, EBeat::Shrug};
    int32 I = R.RandRange(0, Bag.Num() - 1); if (Bag.Num() > 1 && (Bag[I] == Beat || Bag[I] == Before)) I = (I + 1) % Bag.Num();
    const EBeat Next = Bag[I]; Bag.RemoveAt(I); Begin(Next);
}

void AChultTiefling::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Him.IsValid())
    {
        if (Waited < 0.f) return;   // (he was there and is gone: the set is being taken down)
        if ((Waited += DeltaSeconds) > 1.5f && FMath::Fmod(Waited, .5f) < DeltaSeconds && Place()) Waited = -1.f;
        return;
    }
    ADockNPC* N = Him.Get(); Clock += DeltaSeconds; MeetRest -= DeltaSeconds;
    const FVector Here = N->GetActorLocation() - FVector(0, 0, FeetDown);
    Told.Farthest = FMath::Max(Told.Farthest, static_cast<float>(FVector::Dist2D(Here, Home)));
    const auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    const float Off = Chuck ? static_cast<float>(FVector::Dist2D(Chuck->GetActorLocation(), Here)) : 1e6f;
    if (Off < NearChuck && MeetRest <= 0.f && Beat != EBeat::Meet) { Begin(EBeat::Meet); MeetRest = 16.f; }
    const float U = FMath::Clamp(Clock / FMath::Max(Length, .1f), 0.f, 1.f);
    const float Held = FMath::SmoothStep(.02f, .2f, U) * (1.f - FMath::SmoothStep(.8f, .97f, U));
    EHandGesture G = EHandGesture::None; float W = 0.f;
    const auto Glance = [&](float Yaw, float Up) { N->SetGlanceAt(Here + FRotator(0.f, static_cast<float>(N->GetActorRotation().Yaw) + Yaw, 0.f).Vector() * 600. + FVector(0, 0, 165.f + Up), true); };
    switch (Beat)
    {
    case EBeat::Walk:
    {
        FVector D = Spots[To] - Here; D.Z = 0.;
        if (TurnBackAt > 0.f && Clock > TurnBackAt && D.Size() > 120.)
        {
            // he stops, looks back the way he came, and goes back
            if (Clock < TurnBackAt + 1.4f) { N->SetWalk(FVector::ZeroVector, 0.f); Glance(Clock < TurnBackAt + .7f ? 65.f : -65.f, 0.f); return N->SetGesture(G, 0.f); }
            if (!bBack) { bBack = true; ++Told.TurnedBack; Swap(To, At); D = Spots[To] - Here; D.Z = 0.; TurnBackAt = -1.f; }
        }
        N->SetWalk(D, Speed);
        Glance(38.f * FMath::Sin(Clock * 1.15f + Speed), 10.f);   // from side to side as he goes
        if (Clock > 2.f && N->IsWalkBlocked()) { ++Told.Blocked; N->SetWalk(FVector::ZeroVector, 0.f); Begin(EBeat::Look); return; }
        if (D.Size() < 30. || Clock > Length) { At = To; N->SetWalk(FVector::ZeroVector, 0.f); Choose(); return; }
        break;
    }
    case EBeat::Look:   // one way, the other, up into the trees
        N->SetWalk(FVector::ZeroVector, 0.f);
        Glance(U < .32f ? 68.f : U < .66f ? -68.f : 12.f, U < .66f ? 0.f : 260.f);
        break;
    case EBeat::Shade:
        N->SetWalk(FVector::ZeroVector, 0.f); G = EHandGesture::Shade; W = Held;
        Glance(30.f * FMath::Sin((U - .2f) * 7.f), 14.f);
        break;
    case EBeat::Chin:   // his eyes on the ground before him
        N->SetWalk(FVector::ZeroVector, 0.f); G = EHandGesture::Chin; W = Held;
        Glance(16.f * FMath::Sin(Clock * .9f), -190.f);
        break;
    case EBeat::Shrug:   // both hands out, and let fall
        N->SetWalk(FVector::ZeroVector, 0.f); G = EHandGesture::Shrug; W = FMath::SmoothStep(.06f, .3f, U) * (1.f - FMath::SmoothStep(.55f, .92f, U));
        Glance(26.f * FMath::Sin(Clock * 3.6f) * W, 0.f);
        break;
    case EBeat::Meet:   // the rat: he stops and looks at it, and has nothing to offer
    {
        const FVector D = Chuck ? Chuck->GetActorLocation() - Here : FVector::ZeroVector;
        const float Turn = FMath::Abs(FMath::FindDeltaAngleDegrees(static_cast<float>(N->GetActorRotation().Yaw), static_cast<float>(D.Rotation().Yaw)));
        N->SetWalk(D, Turn > 25.f && Off > 40.f && Clock < 3.f ? 12.f : 0.f);   // (round to face him, on the spot)
        N->SetGlanceAt(FVector::ZeroVector, false);
        const float K = Clock - 2.2f; G = EHandGesture::Shrug; W = FMath::SmoothStep(0.f, .6f, K) * (1.f - FMath::SmoothStep(1.1f, 2.f, K));
        break;
    }
    }
    N->SetGesture(G, W);
    if (Beat != EBeat::Walk && Clock > Length && !N->IsBeingTalkedTo()) { N->SetGesture(EHandGesture::None, 0.f); Choose(); }
}

// ------------------------------------------------------------------ the check
void StartChultTieflingReview(UWorld* World)
{
    struct FRun { float Time = 0.f, Shot = 0.f, Worst = 0.f; int32 Shots = 0, Floating = 0, Samples = 0; bool bMet = false; FTimerHandle Timer; TWeakObjectPtr<ACameraActor> Eye; AChultTiefling::FTold Last; };
    auto Run = MakeShared<FRun>();
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
    AChultTiefling* T = nullptr; for (TActorIterator<AChultTiefling> It(World); It; ++It) T = *It;
    if (!Chuck || !T || !T->GetHim())
    {
        UE_LOG(LogTemp, Error, TEXT("CHUCK_TIEFLING_TEST_COMPLETE failures=1 there=0")); FPlatformMisc::RequestExitWithStatus(false, 1); return;
    }
    const bool bCapture = FParse::Param(FCommandLine::Get(), TEXT("ChuckTieflingCapture"));
    auto* PC = Cast<APlayerController>(Chuck->GetController()); Chuck->DisableInput(PC);
    const FVector Home = T->GetHome(); const ADockNPC* N0 = T->GetHim();
    Chuck->ResetAtLocation(Home + FVector(1500, 1500, 60));
    if (bCapture) { Run->Eye = World->SpawnActor<ACameraActor>(); Run->Eye->GetCameraComponent()->SetFieldOfView(48.f); PC->SetViewTarget(Run->Eye.Get()); }
    World->GetTimerManager().SetTimer(Run->Timer, [World, Chuck, T, Run, Home, bCapture, N0]()
    {
        const float Dt = World->GetDeltaSeconds(); Run->Time += Dt; Chuck->SetSanity(5);
        const ADockNPC* N = T->GetHim(); const auto& Told = T->GetTold();
        const FVector Feet = N->GetActorLocation() - FVector(0, 0, FeetDown);
        FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(TieflingFeet), false, N);
        const float Gap = World->LineTraceSingleByObjectType(Hit, Feet + FVector(0, 0, 60), Feet - FVector(0, 0, 120), FCollisionObjectQueryParams(ECC_WorldStatic), Q) ? static_cast<float>(Feet.Z - Hit.ImpactPoint.Z) : 999.f;
        ++Run->Samples; Run->Floating += FMath::Abs(Gap) > 9.f; Run->Worst = FMath::Max(Run->Worst, FMath::Abs(Gap));
        if (bCapture && Run->Eye.IsValid())
        {
            const FVector F = N->GetActorForwardVector(), S = N->GetActorRightVector();
            const bool bClose = Run->Shots % 3 == 1; const FVector At = Feet + FVector(0, 0, bClose ? 150 : 95);
            const FVector From = Feet + F * (bClose ? 170. : 420.) + S * (bClose ? 60. : Run->Shots % 3 ? -190. : 150.) + FVector(0, 0, bClose ? 160 : 130);
            Run->Eye->SetActorLocationAndRotation(From, (At - From).Rotation());
            // a frame in the middle of each thing he does
            if ((Run->Shot += Dt) > 3.f && Run->Shots < 30) { Run->Shot = 0.f; FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("Tiefling/t%02d_w%d_l%d_s%d_c%d_h%d.png"), Run->Shots, Told.Walks, Told.Looks, Told.Shades, Told.Chins, Told.Shrugs), false, false); ++Run->Shots; }
        }
        if (!Run->bMet && Run->Time > 88.f) { Run->bMet = true; Chuck->ResetAtLocation(Feet + N->GetActorForwardVector() * 190. + FVector(0, 0, 50)); }
        if (Run->Time < 96.f) return;
        int32 Failures = 0;
        const auto Check = [&](bool bOk, const FString& What) { Failures += !bOk; UE_LOG(LogTemp, Display, TEXT("CHUCK_TIEFLING_CHECK %s %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What); };
        Check(N->HasMocap(), TEXT("he moves with the recorded clips"));
        Check(Told.Walks >= 4 && N->GetWalked() > 500.f, FString::Printf(TEXT("wanders walks=%d cm=%.0f back=%d blocked=%d"), Told.Walks, N->GetWalked(), Told.TurnedBack, Told.Blocked));
        Check(Told.Looks && Told.Shades && Told.Chins && Told.Shrugs, FString::Printf(TEXT("lost: looks=%d shades=%d chins=%d shrugs=%d"), Told.Looks, Told.Shades, Told.Chins, Told.Shrugs));
        Check(Told.Farthest < 720.f, FString::Printf(TEXT("keeps to the dead end farthest=%.0f"), Told.Farthest));
        Check(Run->Floating < Run->Samples / 50, FString::Printf(TEXT("on the ground off=%d of %d worst=%.1f"), Run->Floating, Run->Samples, Run->Worst));
        Check(Told.Meets >= 1, FString::Printf(TEXT("stops for Chuck meets=%d"), Told.Meets));
        Check(Told.Blocked <= 2, TEXT("his ways are clear"));
        UE_LOG(LogTemp, Display, TEXT("CHUCK_TIEFLING_TEST_COMPLETE failures=%d there=1"), Failures);
        FPlatformMisc::RequestExitWithStatus(false, Failures ? 1 : 0);
        FTimerHandle Done = Run->Timer; World->GetTimerManager().ClearTimer(Done);   // (last: it destroys this lambda)
    }, .016f, true);
}
