// -ChuckChultTest -ChuckDesertTest (Claude, 2026-12-16; docs/regions/COLLIDED-DESERT.md, slice 1): he arrives as he would through the
// cabin's portal and comes down the arrival dune's slipface; the sightline audit (nothing of the collision to be seen from anywhere he
// can stand in the opening desert); a walk from the hub out to each of the four ways; stills of the place in its late light.
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "ChuckCharacter.h"
#include "DockGameMode.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
    struct FSight { int32 Samples = 0, Lines = 0, Seen = 0; };
    // every 3 m over the opening desert, at his eye and at the camera's: a line to every mark must be stopped by the sand or the rock
    FSight AuditSightlines(UWorld* World, const AActor* Chuck)
    {
        FSight Out; FCollisionQueryParams Q(TEXT("DesertSight"), false); if (Chuck) Q.AddIgnoredActor(Chuck);
        const TArray<Desert::FMark>& Marks = Desert::Marks();
        for (float Y = -21000.f; Y <= 20000.f; Y += 300.f) for (float X = -21500.f; X <= 21500.f; X += 300.f)
        {
            if (Desert::Walk(X, Y) < 0.f) continue;
            // where he can actually stand: the first thing down from high above is the sand (not inside or on top of the rock)
            FHitResult Floor; const FVector Top = DesertWorld(FVector(X, Y, 12000.f));
            if (!World->LineTraceSingleByChannel(Floor, Top, DesertWorld(FVector(X, Y, -3000.f)), ECC_Visibility, Q) || !Floor.GetComponent() || !Floor.GetComponent()->ComponentHasTag(TEXT("Sand")) || Floor.ImpactNormal.Z < .7f) continue;
            const bool bHub = Desert::OvalIn(Desert::Ovals()[0], FVector2D(X, Y)) > 0.f || Desert::Slot(X, Y) > .5f;
            ++Out.Samples;
            for (const float Eye : {45.f, 300.f})
            {
                const FVector From = Floor.ImpactPoint + FVector(0, 0, Eye);
                for (const Desert::FMark& M : Marks)
                {
                    if (M.bLocal && !bHub) continue;   // a spoke's own torn edge is its own to see
                    ++Out.Lines; FHitResult Hit;
                    if (!World->LineTraceSingleByChannel(Hit, From, DesertWorld(M.At), ECC_Visibility, Q))
                    {
                        if (++Out.Seen <= 12) UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SEEN from=%s eye=%.0f mark=%s"), *DesertLocal(From).ToCompactString(), Eye, *M.At.ToCompactString());
                    }
                }
            }
        }
        return Out;
    }
}

void ReviewDesert(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    UWorld* World = Owner->GetWorld(); auto* PC = Cast<APlayerController>(Chuck->GetController()); if (PC) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    struct FRun { FTimerHandle Timer; double At = 0, Began = 0, Stuck = 0; int32 Phase = 0, Step = 0, Leg = 0, Failures = 0, Frames = 0, Reached = 0, Shots = 0; float Longest = 0, Fps = 0, Best = 1e9f; bool bDone = false; FSight Sight; };
    auto W = MakeShared<FRun>(); W->At = W->Began = World->GetTimeSeconds(); W->Failures = Failures;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, Mode, PC, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld(); const double Now = World->GetTimeSeconds(), T = Now - W->At; W->Longest = FMath::Max(W->Longest, World->GetDeltaSeconds()); ++W->Frames;
        auto Shot = [W](const FString& N) { ++W->Shots; FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("Desert/") + N + TEXT(".png")), true, false); };
        auto Next = [&](int32 P) { W->Phase = P; W->At = Now; W->Step = 0; W->Stuck = Now; };
        const ADesertSetting* D = ADesertSetting::Get(World); const FVector L = DesertLocal(Chuck->GetActorLocation());
        auto Quit = [&](const FString& Note)
        {
            W->bDone = true; Chuck->SetTestHoldWorld(FVector::ZeroVector);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TEST failures=%d samples=%d lines=%d seen=%d slide=%.1f reached=%d mesas=%d triangles=%d missing=%d fps=%.1f longest_frame=%.2f seconds=%.0f %s"),
                W->Failures, W->Sight.Samples, W->Sight.Lines, W->Sight.Seen, D ? D->GetSlideSeconds() : 0.f, W->Reached, D ? D->GetMesas() : 0, D ? D->GetTriangles() : 0, D ? D->GetMissing() : -1, W->Fps, W->Longest, Now - W->Began, *Note);
            const int32 F = W->Failures; FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        auto Stand = [&](const FVector2D& At, float Yaw, float Pitch)
        {
            Chuck->ResetAtLocation(DesertWorld(FVector(At.X, At.Y, Desert::SandZ(At.X, At.Y) + 40.f))); Chuck->SetActorRotation(FRotator(0.f, Yaw, 0.f));
            if (PC) PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f)); Chuck->Recenter();
        };
        if (W->Phase == 0)   // through the portal: the arrival
        {
            if (T < 2.) return;
            if (W->Step == 0) { const double T0 = FPlatformTime::Seconds(); ADesertSetting::Arrive(World); W->Step = 1; W->At = Now; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TEST arrive_seconds=%.2f"), FPlatformTime::Seconds() - T0); return; }
            if (W->Step == 1 && T > .5) { Shot(TEXT("01_ArriveFalling")); W->Step = 2; return; }
            if (W->Step == 2 && T > 2.5) { Shot(TEXT("02_ArriveSlipface")); W->Step = 3; return; }
            if (W->Step == 3 && T > 7.)
            {
                const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround(), bIn = Desert::Walk(L.X, L.Y) > 0.f, bSlid = D && D->GetSlideSeconds() > .3f;
                W->Failures += !D || D->GetMissing() || !bGround || !bIn || !bSlid;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TEST arrived=1 ground=%d in=%d slid=%.1f at=%s"), bGround, bIn, D ? D->GetSlideSeconds() : 0.f, *L.ToCompactString());
                Shot(TEXT("03_Arrived")); Next(1);
            }
            return;
        }
        if (W->Phase == 1)   // the audit
        {
            if (T < 1.) return;
            const double T0 = FPlatformTime::Seconds(); W->Sight = AuditSightlines(World, Chuck);
            W->Failures += W->Sight.Seen > 0 || W->Sight.Samples < 1500;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SIGHT samples=%d lines=%d seen=%d seconds=%.1f"), W->Sight.Samples, W->Sight.Lines, W->Sight.Seen, FPlatformTime::Seconds() - T0);
            Next(2); return;
        }
        if (W->Phase == 2)   // from the hub out each way, on his own feet
        {
            struct FLeg { const TCHAR* Name; TArray<FVector2D> Way; };
            static const TArray<FLeg> Legs = {
                {TEXT("North"), {FVector2D(1300.f, 6000.f), FVector2D(1500.f, 10500.f), FVector2D(1500.f, 13500.f)}},
                {TEXT("West"), {FVector2D(-7000.f, 1000.f), FVector2D(-11000.f, 1400.f), FVector2D(-14000.f, 1500.f)}},
                {TEXT("South"), {FVector2D(0.f, -6500.f), FVector2D(0.f, -10500.f), FVector2D(0.f, -13500.f)}},
                {TEXT("East"), {FVector2D(6500.f, 500.f), FVector2D(8200.f, 600.f), FVector2D(10600.f, -300.f), FVector2D(12600.f, 900.f), FVector2D(14600.f, 2100.f), FVector2D(16800.f, 900.f), FVector2D(19200.f, 1500.f)}},
            };
            if (W->Leg >= Legs.Num()) { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); W->Fps = W->Frames / FMath::Max(.1f, static_cast<float>(Now - W->Began)); Next(3); return; }
            const FLeg& Leg = Legs[W->Leg];
            if (W->Step == 0) { if (T < .5) return; Stand(FVector2D(0.f, 0.f), 0.f, -10.f); W->Step = 1; W->Stuck = Now; W->Best = 1e9f; return; }
            const int32 Wi = W->Step - 1;
            if (Wi >= Leg.Way.Num()) { ++W->Reached; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_WAY %s reached=1 t=%.1f"), Leg.Name, T); Shot(FString::Printf(TEXT("1%d_Way%s"), W->Leg, Leg.Name)); ++W->Leg; W->Step = 0; W->At = Now; return; }
            const FVector2D To = Leg.Way[Wi] - FVector2D(L); if (To.Size() < 220.f) { ++W->Step; W->Stuck = Now; W->Best = 1e9f; return; }
            if (To.Size() < W->Best - 100.f) { W->Best = To.Size(); W->Stuck = Now; }   // stuck = no headway for 30 s
            Chuck->SetRunHeld(true);
            if (W->Frames % 50 == 0) { const auto* Mv = Chuck->GetCharacterMovement(); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRACE leg=%s at=%s speed=%.0f floor_z=%.2f walkable=%d gait=%s"), Leg.Name, *L.ToCompactString(), Mv->Velocity.Size2D(), Mv->CurrentFloor.HitResult.ImpactNormal.Z, Mv->CurrentFloor.bWalkableFloor ? 1 : 0, Chuck->GetGaitName());
                FHitResult Hf; FCollisionQueryParams Qp; Qp.AddIgnoredActor(Chuck); const FVector Fw = FVector(To.GetSafeNormal(), 0.f);
                if (Mv->Velocity.Size2D() < 60.f && World->SweepSingleByChannel(Hf, L, L + Fw * 120.f, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(20.f), Qp))
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_BLOCK by=%s/%s at=%s n=%s"), Hf.GetActor() ? *Hf.GetActor()->GetName() : TEXT("-"), Hf.GetComponent() ? *Hf.GetComponent()->GetName() : TEXT("-"), *Hf.ImpactPoint.ToCompactString(), *Hf.ImpactNormal.ToCompactString()); }
            Chuck->SetTestHoldWorld(FVector(To.GetSafeNormal().X, To.GetSafeNormal().Y, 0.f));
            if (Now - W->Stuck > 30.)
            {
                ++W->Failures; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_WAY %s reached=0 stuck_to=%s at=%s gait=%s"), Leg.Name, *Leg.Way[Wi].ToString(), *L.ToCompactString(), Chuck->GetGaitName());
                ++W->Leg; W->Step = 0; W->At = Now;
            }
            return;
        }
        if (W->Phase == 3)   // stills: the place in its late light, from the ground at his height
        {
            struct FView { const TCHAR* Name; FVector2D At; float Yaw, Pitch; };
            static const FView Views[] = {
                {TEXT("20_HubNorth"), FVector2D(-1500.f, -2500.f), 80.f, -6.f}, {TEXT("21_HubEast"), FVector2D(-3000.f, 0.f), 0.f, -4.f}, {TEXT("22_HubSun"), FVector2D(2000.f, 500.f), 202.f, -2.f},
                {TEXT("23_DuneTop"), FVector2D(-6450.f, 2600.f), -10.f, -12.f}, {TEXT("24_Ruins"), FVector2D(-1000.f, -3800.f), 140.f, -8.f}, {TEXT("25_SlotMouth"), FVector2D(7000.f, 600.f), -5.f, 2.f},
                {TEXT("26_SlotInside"), FVector2D(13400.f, 1400.f), 30.f, 8.f}, {TEXT("27_NorthCanyon"), FVector2D(1400.f, 11000.f), 90.f, -2.f}, {TEXT("28_WestCove"), FVector2D(-13000.f, 1500.f), 180.f, -3.f},
                {TEXT("29_SouthPan"), FVector2D(0.f, -12000.f), -90.f, -3.f}, {TEXT("30_HubSouthWest"), FVector2D(3500.f, 3000.f), 225.f, -5.f},
            };
            const int32 I = W->Step / 2; if (I >= UE_ARRAY_COUNT(Views)) { Quit(TEXT("done")); return; }
            if (W->Step % 2 == 0) { Stand(Views[I].At, Views[I].Yaw, Views[I].Pitch); W->Step++; W->At = Now; return; }
            if (T > 2.2) { Shot(Views[I].Name); W->Step++; W->At = Now; }
            return;
        }
    }, .02f, true);
}
