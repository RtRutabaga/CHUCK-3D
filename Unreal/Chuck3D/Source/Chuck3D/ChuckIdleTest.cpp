// Left standing (2026-12-27; ChuckIdle.cpp), in Waterdeep by day, waiting only a few seconds (-ChuckIdleAfter=2):
//   0  in the open: he smokes; the cigarette goes mouth -> hand -> mouth, he breathes out three times, his paws stay put
//   1  walks off mid-smoke: moving at once, the cigarette back at his mouth
//   2  a real wall of the docks, facing it: he turns, backs to it and leans; his back near it, one paw on it, never in it
//   3  jumps out of the lean: off the ground at once, no paw left on the wall
//   4  the same wall, a move asked while he is turning or stepping back to it: he goes where he is told
//   5  a stick held all the while: he never starts
// Run: -ChuckIdleTest -ChuckIdleAfter=2 [-ChuckIdleStills]. Pass line: CHUCK_IDLE_TEST_COMPLETE failures=0.
#include "ChuckCharacter.h"
#include "ChuckAnimInstance.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
    struct FIdleRun
    {
        int32 Case = 0, Step = 0, Failures = 0, Exhales0 = 0, Smokes0 = 0, Shots = 0;
        float Time = 0, Tick = -1, At = 0, NextShot = 0, InHand = 0, MouthOff = 99.f, HandOff = 0, Slip = 0, Wall = 0, WallPaw = 99.f, Up = 0, Head = 0;
        FVector Open, Home, Spot, Normal, Ball[2], LastCig;
        float CigJump = 0;
        bool bOut = false, bSawTurn = false, bSawBack = false;
        TWeakObjectPtr<ACameraActor> Cam;
        FTimerHandle Timer;
    };
}

void StartChuckIdleReview(UWorld* World)
{
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
    auto* PC = UGameplayStatics::GetPlayerController(World, 0);
    if (!Chuck || !PC) { UE_LOG(LogTemp, Error, TEXT("CHUCK_IDLE_TEST_COMPLETE failures=1 missing=chuck")); FPlatformMisc::RequestExitWithStatus(false, 1); return; }
    Chuck->DisableInput(PC);
    const bool bStills = FParse::Param(FCommandLine::Get(), TEXT("ChuckIdleStills"));
    TSharedRef<FIdleRun> Run = MakeShared<FIdleRun>();
    Run->Home = Chuck->GetActorLocation();
    // Walls to lean on round about: how many of the standing places near one would do.
    {
        int32 Stood = 0, Near = 0; float Best = 1e9f, BestOpen = 1e9f; Run->Open = Run->Home;
        const float Half = Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        FCollisionQueryParams Q(SCENE_QUERY_STAT(ChuckIdleTest), false, Chuck);
        for (int32 X = -60; X <= 60; ++X)
            for (int32 Y = -60; Y <= 60; ++Y)
            {
                const FVector Over = Run->Home + FVector(X * 25.f, Y * 25.f, 0);
                FHitResult Floor;
                if (!World->LineTraceSingleByChannel(Floor, Over + FVector(0, 0, 30), Over - FVector(0, 0, 60), ECC_Pawn, Q) || Floor.bStartPenetrating || Floor.ImpactNormal.Z < .98f) continue;
                const FVector P = Floor.ImpactPoint + FVector(0, 0, Half + 2.2f);
                if (World->OverlapBlockingTestByChannel(P, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(14.5f, Half - 1.f), Q)) continue;
                ++Stood;
                FVector S, N;
                const float Way = FVector::Dist2D(P, Run->Home);
                if (Way < BestOpen && !World->OverlapBlockingTestByChannel(P + FVector(0, 0, 45), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeBox(FVector(190, 190, 35)), Q)) { BestOpen = Way; Run->Open = P; }
                if (!Chuck->FindLeanWall(P, S, N)) continue;
                ++Near;
                const float D = FVector::Dist2D(P, Run->Home), Gap = FVector::Dist2D(P, S);
                if (Gap > 8.f && D < Best) { Best = D; Run->Spot = P; Run->Normal = N; }
            }
        UE_LOG(LogTemp, Display, TEXT("CHUCK_IDLE_WALLS stood=%d lean=%d nearest_cm=%.0f at=%s normal=%s"), Stood, Near, Best, *Run->Spot.ToString(), *Run->Normal.ToString());
        if (Near == 0) { UE_LOG(LogTemp, Error, TEXT("CHUCK_IDLE_TEST_COMPLETE failures=1 missing=wall")); FPlatformMisc::RequestExitWithStatus(false, 1); return; }
    }
    if (bStills)
    {
        Run->Cam = World->SpawnActor<ACameraActor>();
        Run->Cam->GetCameraComponent()->SetFieldOfView(42.f); Run->Cam->GetCameraComponent()->bConstrainAspectRatio = false;
        PC->SetViewTarget(Run->Cam.Get());
    }
    World->GetTimerManager().SetTimer(Run->Timer, FTimerDelegate::CreateLambda([World, Chuck, Run, bStills]()
    {
        const float Now = World->GetTimeSeconds(); if (Now == Run->Tick || Run->Case > 5) return; Run->Tick = Now;
        const float Dt = World->GetDeltaSeconds(); Run->Time += Dt;
        const float T = Run->Time - Run->At;
        auto Check = [&](bool bOk, const FString& What) { Run->Failures += !bOk; UE_LOG(LogTemp, Display, TEXT("CHUCK_IDLE_CHECK %s case=%d %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), Run->Case, *What); };
        auto Place = [&](const FVector& At, float Yaw)
        {
            Chuck->SetTestStick(FVector2D::ZeroVector);
            Chuck->ResetAtLocation(At); Chuck->SetActorRotation(FRotator(0, Yaw, 0));
            Run->At = Run->Time; Run->Step = 1; Run->Exhales0 = Chuck->GetExhales(); Run->Smokes0 = Chuck->GetIdleSmokes();
            Run->MouthOff = 99.f; Run->HandOff = Run->InHand = Run->Slip = Run->CigJump = 0; Run->WallPaw = 99.f; Run->bOut = Run->bSawTurn = Run->bSawBack = false; Run->LastCig = FVector::ZeroVector;
        };
        auto Next = [&]() { ++Run->Case; Run->Step = 0; Run->At = Run->Time; };
        const USkeletalMeshComponent* Body = Chuck->GetMesh();
        const FVector Cig = Chuck->GetCigarette()->GetComponentLocation(), Mouth = Chuck->GetMouth(), Fingers = Body->GetBoneLocation(TEXT("fingers_L"));
        const float ToMouth = FVector::Dist(Cig, Mouth), ToHand = FVector::Dist(Cig, Fingers);
        const FString Act = Chuck->GetIdleActName();
        const FVector CigLocal = Chuck->GetActorTransform().InverseTransformPosition(Cig);
        if (Act == TEXT("In") || Act == TEXT("Loop"))
        {
            if (!Run->LastCig.IsZero()) Run->CigJump = FMath::Max(Run->CigJump, static_cast<float>(FVector::Dist(CigLocal, Run->LastCig)) / FMath::Max(Dt, 1.f / 120.f));
            Run->LastCig = CigLocal;
        }
        if (bStills && Run->Cam.IsValid())
        {
            const FVector C = Chuck->GetActorLocation(), F = Run->Case >= 2 && Run->Case <= 4 ? Run->Normal : Chuck->GetActorForwardVector(), L = FVector::CrossProduct(F, FVector::UpVector);
            const int32 View = static_cast<int32>(Run->Time / 3.f) % 3;
            const FVector From = C + (View == 0 ? F * 150.f + L * 35.f + FVector(0, 0, 14) : View == 1 ? F * 75.f + L * 120.f + FVector(0, 0, 18) : F * 78.f + L * 42.f + FVector(0, 0, 22));
            Run->Cam->SetActorLocationAndRotation(From, (C + FVector(0, 0, View == 2 ? 12.f : 0.f) - From).Rotation());
            if (Run->Case <= 4 && Run->Time >= Run->NextShot && Chuck->GetIdleActName() != FString(TEXT("None")))
            {
                Run->NextShot = Run->Time + (Run->Case == 0 || Run->Case == 2 ? .75f : .2f);
                FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("Idle/C%d_%03d_v%d_%s.png"), Run->Case, Run->Shots++, View, *Act), false, false);
            }
        }
        const FChuckAnimResult Pose = Chuck->GetChuckAnim()->GetResult();
        switch (Run->Case)
        {
        case 0:
            if (Run->Step == 0) { Place(Run->Open, 0.f); break; }
            if (Run->Step == 1 && Act == TEXT("In")) { Check(T > 1.8f && T < 3.5f, FString::Printf(TEXT("starts after the wait s=%.2f"), T)); Run->Step = 2; Run->Ball[0] = Pose.BallWorld[0]; Run->Ball[1] = Pose.BallWorld[1]; }
            else if (Run->Step == 1 && T > 6.f) { Check(false, FString::Printf(TEXT("never started act=%s gait=%s"), *Act, Chuck->GetGaitName())); Next(); }
            if (Run->Step >= 2)
            {
                if (ToMouth > 8.f) Run->bOut = true;
                if (Act == TEXT("In") && !Run->bOut) Run->MouthOff = FMath::Min(Run->MouthOff, ToMouth);
                if (Run->bOut) Run->HandOff = FMath::Max(Run->HandOff, ToHand);
                Run->InHand = FMath::Max(Run->InHand, ToMouth);
                for (int32 I = 0; I < 2; ++I) Run->Slip = FMath::Max(Run->Slip, static_cast<float>(FVector::Dist2D(Pose.BallWorld[I], Run->Ball[I])));
            }
            if (Run->Step == 2 && T > 27.5f)
            {
                Check(Act == TEXT("Loop"), TEXT("goes on smoking"));
                Check(Run->MouthOff < .3f, FString::Printf(TEXT("taken from his mouth cm=%.2f"), Run->MouthOff));
                Check(Run->bOut && Run->InHand > 12.f && Run->HandOff < 6.f, FString::Printf(TEXT("held in his fingers from_mouth=%.1f from_fingers=%.1f"), Run->InHand, Run->HandOff));
                Check(Chuck->GetExhales() - Run->Exhales0 >= 3, FString::Printf(TEXT("breathes out n=%d"), Chuck->GetExhales() - Run->Exhales0));
                Check(Run->Slip < .6f, FString::Printf(TEXT("paws stay put slip=%.2f"), Run->Slip));
                Check(Run->CigJump < 160.f, FString::Printf(TEXT("no jump of the cigarette cm_s=%.0f"), Run->CigJump));
                Next();
            }
            break;
        case 1:
            if (Run->Step == 0) { Run->Step = 1; Run->Spot.Z += 0; Run->Head = Chuck->GetActorLocation().X; Chuck->SetTestStickWorld(FVector(1, 0, 0)); }
            Chuck->AddMovementInput(FVector(1, 0, 0), 1.f, true);
            if (Run->Step == 1 && T > .3f) { Check(!Chuck->IsIdleSmoking() && Chuck->GetVelocity().Size2D() > 30.f, FString::Printf(TEXT("off at once speed=%.0f gait=%s"), Chuck->GetVelocity().Size2D(), Chuck->GetGaitName())); Run->Step = 2; }
            if (Run->Step == 2 && T > .7f) { Check(ToMouth < .3f, FString::Printf(TEXT("cigarette back at his mouth cm=%.2f"), ToMouth)); Next(); }
            break;
        case 2:
            if (Run->Step == 0) { Place(Run->Spot, static_cast<float>((-Run->Normal).Rotation().Yaw)); break; }
            Run->bSawTurn |= Act == TEXT("Turn"); Run->bSawBack |= Act == TEXT("Back");
            if (Run->Step == 1 && Chuck->IsLeaning()) { Run->Step = 2; Run->Head = Run->Time; }
            else if (Run->Step == 1 && T > 9.f) { Check(false, FString::Printf(TEXT("never leaned act=%s gait=%s at=%s"), *Act, Chuck->GetGaitName(), *Chuck->GetActorLocation().ToString())); Next(); break; }
            if (Run->Step == 2 && Run->Time - Run->Head > 25.5f)
            {
                FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(ChuckIdleTest), true, Chuck);
                const FVector C = Chuck->GetActorLocation();
                World->LineTraceSingleByChannel(Hit, C, C - Run->Normal * 40.f, ECC_Visibility, Q);
                const float Plane = static_cast<float>(FVector::DotProduct(Hit.ImpactPoint, Run->Normal));
                const auto Off = [&](const TCHAR* Bone) { return static_cast<float>(FVector::DotProduct(Body->GetBoneLocation(Bone), Run->Normal)) - Plane; };
                const float Chest = Off(TEXT("chest")), Toes = Off(TEXT("toes_L")), Out = Off(TEXT("toes_R"));
                float Tail = 99.f; for (const TCHAR* B : {TEXT("tail_1"), TEXT("tail_2"), TEXT("tail_3"), TEXT("tail_4"), TEXT("tail_5")}) Tail = FMath::Min(Tail, Off(B));
                Check(Run->bSawTurn && Run->bSawBack, TEXT("turned and stepped back to it"));
                Check(FVector::DotProduct(Chuck->GetActorForwardVector(), Run->Normal) > .999f, TEXT("his back to the wall"));
                Check(Hit.bBlockingHit && FMath::Abs(Hit.Distance - 16.5f) < 1.2f, FString::Printf(TEXT("against it wall_cm=%.1f"), Hit.Distance));
                Check(Chest > 6.f && Chest < 12.f && Tail > .2f, FString::Printf(TEXT("resting on it, not in it chest=%.1f tail=%.1f"), Chest, Tail));
                Check(Toes > .4f && Toes < 3.f && Out > 14.f, FString::Printf(TEXT("one paw on the wall toes=%.1f other=%.1f"), Toes, Out));
                Check(!World->EncroachingBlockingGeometry(Chuck, C, Chuck->GetActorRotation()), TEXT("not inside anything"));
                Check(Act == TEXT("Loop") && ToMouth > 8.f && ToHand < 6.f, FString::Printf(TEXT("smoking from_mouth=%.1f from_fingers=%.1f"), ToMouth, ToHand));
                Check(Chuck->GetExhales() - Run->Exhales0 >= 3, FString::Printf(TEXT("breathes out n=%d"), Chuck->GetExhales() - Run->Exhales0));
                Next();
            }
            break;
        case 3:
            if (Run->Step == 0) { Run->Step = 1; Run->Head = Chuck->GetActorLocation().Z; Run->Up = 0; Chuck->JumpPressed(); }
            Run->Up = FMath::Max(Run->Up, static_cast<float>(Chuck->GetActorLocation().Z) - Run->Head);
            if (Run->Step == 1 && T > .15f) { Check(Chuck->GetCharacterMovement()->IsFalling() && !Chuck->IsIdleSmoking(), FString::Printf(TEXT("jumps at once gait=%s"), Chuck->GetGaitName())); Run->Step = 2; }
            if (Run->Step == 2 && T > 1.6f)
            {
                Check(Run->Up > 8.f && ToMouth < .3f, FString::Printf(TEXT("jumped cm=%.1f cigarette_cm=%.2f"), Run->Up, ToMouth));
                Check(FMath::Abs(Pose.BallWorld[0].Z - Pose.BallWorld[1].Z) < 1.5f, FString::Printf(TEXT("both paws down dz=%.1f"), Pose.BallWorld[0].Z - Pose.BallWorld[1].Z));
                Next();
            }
            break;
        case 4:
            if (Run->Step == 0) { Place(Run->Spot, static_cast<float>((-Run->Normal).Rotation().Yaw)); break; }
            if (Run->Step == 1 && Act == TEXT("Back")) { Run->Step = 2; Run->Head = Run->Time; Chuck->SetTestStickWorld(Run->Normal); }
            else if (Run->Step == 1 && T > 8.f) { Check(false, TEXT("never stepped back")); Next(); break; }
            if (Run->Step == 2)
            {
                Chuck->AddMovementInput(Run->Normal, 1.f, true);
                if (Run->Time - Run->Head > .6f) { Check(Act == TEXT("None") && FVector::DotProduct(Chuck->GetVelocity(), Run->Normal) > 30.f, FString::Printf(TEXT("goes where he is told act=%s speed=%.0f"), *Act, Chuck->GetVelocity().Size2D())); Next(); }
            }
            break;
        case 5:
            if (Run->Step == 0) { Place(Run->Home, 0.f); break; }
            Chuck->SetTestStickWorld(FVector(0, 1, 0)); Chuck->AddMovementInput(FVector(0, FMath::Sin(T * 2.f) > 0 ? 1 : -1, 0), 1.f, true);
            if (T > 5.f)
            {
                Check(Chuck->GetIdleSmokes() == Run->Smokes0, TEXT("never while he is moving"));
                Chuck->SetTestStick(FVector2D::ZeroVector);
                ++Run->Case;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_IDLE_TEST_COMPLETE failures=%d stills=%d"), Run->Failures, Run->Shots);
                FPlatformMisc::RequestExitWithStatus(false, Run->Failures ? 1 : 0);
            }
            break;
        }
    }), .001f, true);
}
