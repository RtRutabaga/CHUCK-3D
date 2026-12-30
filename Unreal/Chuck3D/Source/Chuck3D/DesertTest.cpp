// -ChuckChultTest -ChuckDesertTest (Claude, 2026-12-16; docs/regions/COLLIDED-DESERT.md, slice 1): he arrives as he would through the
// cabin's portal and comes down the arrival dune's slipface; the sightline audit (nothing of the collision to be seen from anywhere he
// can stand in the opening desert); a walk from the hub out to each of the four ways; stills of the place in its late light.
#include "DesertSetting.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "DesertDragon.h"
#include "DesertTrio.h"
#include "DesertSiege.h"
#include "DesertRedDragon.h"
#include "TempleSanctumBattle.h"
#include "EngineUtils.h"
#include "TempleSkeleton.h"
#include "DesertSand.h"
#include "DesertLayout.h"
#include "PhlegethosCreatures.h"
#include "ChuckCharacter.h"
#include "DockGameMode.h"
#include "DesertSack.h"
#include "FeyHagChest.h"
#include "TempleSkeleton.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"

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
    // (2026-12-30, the user: "some of the transitions have small gaps similar to the floor gaps we formerly fixed in feywild canyons")
    // Straight down every 6 cm along the way through the whole desert and every 6 cm across it: a slit is a narrow place (under 90 cm)
    // where the ground is missing or drops away between two sides at about one height; a step is where one ground's edge stands over
    // another's.
    int32 AuditGaps(UWorld* World, const ADesertSetting* D, const AActor* Chuck)
    {
        const double T0 = FPlatformTime::Seconds(); FCollisionQueryParams Q(TEXT("DesertGaps"), true); if (Chuck) Q.AddIgnoredActor(Chuck);
        TInlineComponentArray<UPrimitiveComponent*> All(D); for (UPrimitiveComponent* C : All) { const FString N = C->GetName(); if (N.Contains(TEXT("Walking")) || N.Contains(TEXT("Ghost")) || N.Contains(TEXT("CarBlock")) || N.Contains(TEXT("Trunks"))) Q.AddIgnoredComponent(C); }
        for (AActor* A : D->GetLife()) if (A) Q.AddIgnoredActor(A);
        struct FAt { float Z = -1e9f; const UPrimitiveComponent* C = nullptr; };
        TMap<FString, TPair<int32, FString>> Slits, Steps; int32 Rays = 0, Slit = 0;
        auto Line = [&](const FVector2D& A, const FVector2D& Dir, int32 Num, float Pace, float Top)
        {
            TArray<FAt> Row; Row.SetNum(Num);
            for (int32 I = 0; I < Num; ++I)
            {
                const FVector2D P = A + Dir * (I * Pace); FHitResult H; ++Rays;
                if (World->LineTraceSingleByChannel(H, DesertWorld(FVector(P.X, P.Y, Top)), DesertWorld(FVector(P.X, P.Y, Top - 1700.f)), ECC_Visibility, Q)) { Row[I].Z = float(DesertLocal(H.ImpactPoint).Z); Row[I].C = H.GetComponent(); }
            }
            auto Note = [&](TMap<FString, TPair<int32, FString>>& M, const FAt& X, const FAt& Y, int32 I, float V)
            {
                const FVector2D P = A + Dir * (I * Pace); const FString K = FString::Printf(TEXT("%s|%s|%d"), *GetNameSafe(X.C), *GetNameSafe(Y.C), int32(P.X / 1500.)); auto& R = M.FindOrAdd(K);
                if (R.Key < 4) R.Value += FString::Printf(TEXT(" (%.0f %.0f z%.0f v%.0f)"), P.X, P.Y, X.Z, V); ++R.Key;
            };
            for (int32 I = 0; I + 1 < Num; ++I)
            {
                if (Row[I].Z < -1e8f) continue; const FAt &X = Row[I], &Y = Row[I + 1];
                if (X.Z - Y.Z > 45.f)
                    for (int32 J = I + 2; J < Num && (J - I) * Pace < 90.f; ++J) if (FMath::Abs(Row[J].Z - X.Z) < 40.f) { ++Slit; Note(Slits, X, Row[J], I, (J - I) * Pace); break; }
                if (X.C != Y.C && Y.C && FMath::Abs(X.Z - Y.Z) > 5.f && FMath::Abs(X.Z - Y.Z) < 70.f) Note(Steps, X, Y, I, Y.Z - X.Z);
            }
        };
        for (float Off = -700.f; Off <= 700.f; Off += 100.f) { Line(FVector2D(12000.f, 1800.f + Off), FVector2D(1, 0), int32(166000.f / 6.f), 6.f, 1690.f); }
        for (float X = 14000.f; X < 176000.f; X += 150.f) Line(FVector2D(X, 300.f), FVector2D(0, 1), 500, 6.f, 1690.f);
        for (const auto& P : Slits) UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SLIT %s n=%d%s"), *P.Key, P.Value.Key, *P.Value.Value);
        for (const auto& P : Steps) UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_STEP %s n=%d%s"), *P.Key, P.Value.Key, *P.Value.Value);
        // and what the eye can get under: from his height and the camera's all along the way, low lines all round; one that ends below a
        // ground it never struck has gone in at a seam
        TMap<FString, TPair<int32, FString>> Unders; int32 Under = 0;
        auto IsGround = [](const UPrimitiveComponent* C) { const FString N = C ? C->GetName() : FString(); for (const TCHAR* G : {TEXT("Sand"), TEXT("Snow"), TEXT("Ice"), TEXT("Frost"), TEXT("E4Gate"), TEXT("Basalt"), TEXT("Street"), TEXT("Yard"), TEXT("Torn"), TEXT("Slab"), TEXT("Ground"), TEXT("E7Fey"), TEXT("E7Road"), TEXT("E7Deck"), TEXT("Setts"), TEXT("Sod")}) if (N.Contains(G)) return true; return false; };
        for (float X = 20000.f; X < 176000.f; X += 130.f) for (float Yo = -600.f; Yo <= 600.f; Yo += 200.f)
        {
            FHitResult F; const float Y = 1800.f + Yo; if (!World->LineTraceSingleByChannel(F, DesertWorld(FVector(X, Y, 1690.f)), DesertWorld(FVector(X, Y, -300.f)), ECC_Visibility, Q) || !IsGround(F.GetComponent()) || F.ImpactNormal.Z < .6f) continue;
            for (const float Eye : {32.f, 120.f}) for (int32 Az = 0; Az < 12; ++Az) for (const float Pt : {-5.f, -14.f, -32.f})
            {
                const FVector A = F.ImpactPoint + FVector(0, 0, Eye), Dir = FRotator(Pt, Az * 30.f + 7.f + X * .13f, 0.f).Vector(); FHitResult H; ++Rays; const bool bHit = World->LineTraceSingleByChannel(H, A, A + Dir * 900.f, ECC_Visibility, Q); const FVector E = bHit ? FVector(H.ImpactPoint) - Dir * 1.5f : A + Dir * 900.f;
                if (bHit && H.ImpactNormal.Z > .3f && IsGround(H.GetComponent())) { FHitResult Q2; if (H.Distance < 60.f) continue; }
                if (bHit) { FHitResult In; const FVector B = E - Dir * 25.f; if (!World->LineTraceSingleByChannel(In, B + FVector(0, 0, 160.f), B + FVector(0, 0, 2.f), ECC_Visibility, Q) || !IsGround(In.GetComponent()) || In.ImpactNormal.Z < .5f || In.bStartPenetrating) continue; }   // (a side struck at its own edge is a side)
                FHitResult Up; if (!World->LineTraceSingleByChannel(Up, E + FVector(0, 0, 160.f), E + FVector(0, 0, 4.f), ECC_Visibility, Q) || Up.bStartPenetrating || Up.ImpactNormal.Z < .5f || !IsGround(Up.GetComponent())) continue;
                ++Under; const FVector L = DesertLocal(E), Lu = DesertLocal(Up.ImpactPoint), Le = DesertLocal(A); auto& R = Unders.FindOrAdd(FString::Printf(TEXT("%s|%s|%d"), *GetNameSafe(F.GetComponent()), *GetNameSafe(Up.GetComponent()), int32(L.X / 1000.)));
                if (R.Key < 4) R.Value += FString::Printf(TEXT(" (at %.0f %.0f %.0f under %.0f from %.0f %.0f %.0f)"), L.X, L.Y, L.Z, Lu.Z, Le.X, Le.Y, Le.Z); ++R.Key;
            }
        }
        for (const auto& P : Unders) UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_UNDER %s n=%d%s"), *P.Key, P.Value.Key, *P.Value.Value);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_UNDERS n=%d kinds=%d skirts=%d"), Under, Unders.Num(), D->GetSkirts());
        UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_GAPS slits=%d kinds=%d steps=%d rays=%d seconds=%.1f"), Slit, Slits.Num(), Steps.Num(), Rays, FPlatformTime::Seconds() - T0);
        return Slit > 460 || Under > 700 || !D->GetSkirts() ? 1 : 0;   // (the reviewed ones: undersides, rocks, plates; no more than those)
    }
}

void ReviewDesert(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    UWorld* World = Owner->GetWorld(); auto* PC = Cast<APlayerController>(Chuck->GetController()); if (PC) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    struct FRun { FTimerHandle Timer; double At = 0, Began = 0, Stuck = 0; int32 Phase = 0, Step = 0, Leg = 0, Failures = 0, Frames = 0, Reached = 0, Shots = 0; float Longest = 0, Fps = 0, Best = 1e9f; bool bDone = false; FSight Sight; FString Areas; TWeakObjectPtr<AActor> Pick; bool bShot = false; };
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
            Chuck->ResetAtLocation(DesertWorld(FVector(At.X, At.Y, FMath::Max(Desert::SandZ(At.X, At.Y), Desert::SlabTop(At.X, At.Y)) + 40.f))); Chuck->SetActorRotation(FRotator(0.f, Yaw, 0.f));
            if (PC) PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f)); Chuck->Recenter();
        };
        if (W->Phase == 0)   // through the portal: the arrival
        {
            if (T < 2.) return;
            if (W->Step == 0) { ATempleSkeleton::bDesertCalm = true; /* (the walks: the orcs and skeletons hold still until the areas' checks) */ const double T0 = FPlatformTime::Seconds(); ADesertSetting::Arrive(World); W->Step = 1; W->At = Now; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TEST arrive_seconds=%.2f"), FPlatformTime::Seconds() - T0); return; }
            if (W->Step == 1 && T > .5) { Shot(TEXT("01_ArriveFalling")); W->Step = 2; return; }
            if (W->Step == 2 && T > 2.5) { Shot(TEXT("02_ArriveSlipface")); W->Step = 3; return; }
            if (W->Step == 3 && T > 7.)
            {
                const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround(), bIn = Desert::Walk(L.X, L.Y) > 0.f, bSlid = D && D->GetSlideSeconds() > .3f;
                const bool bNear = L.X < -2600.f;   // (2026-12-25) down the slipface, not flung across the basin (a long frame in the landing roll: CatchUpSpeed)
                W->Failures += !D || D->GetMissing() || !bGround || !bIn || !bSlid || !bNear;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TEST arrived=1 ground=%d in=%d near=%d slid=%.1f at=%s"), bGround, bIn, bNear, D ? D->GetSlideSeconds() : 0.f, *L.ToCompactString());
                Shot(TEXT("03_Arrived")); if (FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertArrive"))) { Quit(TEXT("arrive_only=1")); return; }   // (2026-12-25) the arrival alone
                Next(1);
            }
            return;
        }
        if (W->Phase == 1)   // the audit
        {
            if (T < 1.) return;
            static const bool bLooks = FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertLooks"));   // (2026-12-20) stills only, for look passes: no audit, no walks
            if (bLooks) { Next(3); return; }
            static const bool bSandLook = FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertSand"));   // (2026-12-23) the sand set only
            if (bSandLook) { Next(11); return; }
            if (FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertGaps"))) { if (D) { const int32 N = AuditGaps(World, D, Chuck); W->Failures += N > 0; Quit(FString::Printf(TEXT("gaps_only=1 slits=%d"), N)); } return; }   // (2026-12-30)
            if (FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertOrc"))) { Next(16); return; }   // (2026-12-30) the orcs' blow alone
            const double T0 = FPlatformTime::Seconds(); W->Sight = AuditSightlines(World, Chuck);
            W->Failures += W->Sight.Seen > 0 || W->Sight.Samples < 1500;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SIGHT samples=%d lines=%d seen=%d seconds=%.1f"), W->Sight.Samples, W->Sight.Lines, W->Sight.Seen, FPlatformTime::Seconds() - T0);
            Next(FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertTrio")) || FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertBlast")) ? 15 : FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertE8")) ? 14 : FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertE7")) ? 13 : FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertE6")) ? 12 : FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertE5")) ? 10 : FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertE4")) ? 9 : 2); return;
        }
        if (W->Phase == 11)   // (2026-12-23) the sand set: along a brink and back, then look back down his trail
        {
            ADesertSandFx* Fx = ADesertSandFx::Get(World, false);
            const FVector2D Wd = Desert::Wind(), Across(-Wd.Y, Wd.X);
            static FVector2D Brink, Start; static int32 Stamps0 = 0, Sloughs0 = 0;
            if (W->Step == 0)
            {
                if (T < 1.) return;
                FVector C; const FVector From = DesertWorld(FVector(0.f, 0.f, 0.f));
                if (!Fx || !Fx->NearestCrest(From, C)) { W->Failures += 1; Quit(TEXT("sand_look=0 no_crest=1")); return; }
                Brink = FVector2D(DesertLocal(C)); Start = Brink - Wd * 70.f - Across * 450.f;
                Stand(Start, static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Across.Y, Across.X))), -15.f);
                Stamps0 = Fx->GetTrailStamps(); Sloughs0 = Fx->GetSloughs(); W->Step = 1; W->At = Now;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SAND brink=%s start=%s"), *Brink.ToString(), *Start.ToString());
                return;
            }
            if (W->Step == 1)   // along the brink, a little upwind of the lip
            {
                if (T < 1.) return;
                const FVector2D Off = FVector2D(L) - Brink; const float Lat = static_cast<float>(FVector2D::DotProduct(Off, Wd)) + 70.f;
                Chuck->SetRunHeld(false); Chuck->SetTestHoldWorld(FVector(Across - Wd * FMath::Clamp(Lat / 60.f, -.5f, .5f), 0.f));
                if (!W->bShot && T > 4.) { W->bShot = true; Shot(TEXT("90_SandBrink")); }
                if (T > 9.) { Chuck->SetTestHoldWorld(FVector::ZeroVector); W->Step = 2; W->At = Now; W->bShot = false; }
                return;
            }
            if (W->Step == 2)   // turn and look back down the trail
            {
                const float Back = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(-Across.Y, -Across.X)));
                // (his camera follows his own view yaw, not the controller's: turn him, then recentre on him)
                auto Face = [&](float Yaw, float Pitch) { Chuck->SetActorRotation(FRotator(0.f, Yaw, 0.f)); if (PC) PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f)); Chuck->Recenter(); };
                // (straight back, his body hid the line: look back across it from one side, then the other)
                if (T < .2) { Face(Back + 38.f, -18.f); return; }
                if (T > 1.5 && !W->bShot) { W->bShot = true; Shot(TEXT("91_SandTrail")); }
                if (T > 2. && T < 2.2) Face(Back - 32.f, -38.f);
                if (T > 3.5) { Shot(TEXT("92_SandTrailNear")); W->Step = 3; W->At = Now; }
                return;
            }
            if (T < 1.) return;
            const int32 Stamps = Fx ? Fx->GetTrailStamps() - Stamps0 : 0, Sloughs = Fx ? Fx->GetSloughs() - Sloughs0 : 0;
            float TrailR = 0.f;   // (the target read back along the line he walked: the trail is really in it)
            if (Fx) for (int32 I = 1; I < 24; ++I) { const FVector2D P = FMath::Lerp(Start, FVector2D(L), I / 24.f); for (int32 J = -2; J <= 2; ++J) TrailR = FMath::Max(TrailR, Fx->TrailAt(P + Wd * (J * 6.f)).R); }
            UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SAND trail_r=%.3f at=%s"), TrailR, *FVector2D(L).ToString());
            const bool bOk = Fx && Fx->HasTrail() && !Fx->GetMissing() && Stamps >= 40 && Sloughs >= 1 && Chuck->GetMaxSandSink() > 1.f && TrailR > .05f;
            W->Failures += !bOk;
            Quit(FString::Printf(TEXT("sand_look=%d trail=%d stamps=%d sloughs=%d sink=%.1f max_sink=%.1f"), bOk, Fx && Fx->HasTrail(), Stamps, Sloughs, Chuck->GetSandSink(), Chuck->GetMaxSandSink()));
            return;
        }
        if (W->Phase == 2)   // from the hub out each way, on his own feet
        {
            struct FLeg { const TCHAR* Name; TArray<FVector2D> Way; };
            static const TArray<FLeg> Legs = {
                {TEXT("North"), {FVector2D(1300.f, 6000.f), FVector2D(1500.f, 10500.f), FVector2D(1500.f, 13500.f)}},
                {TEXT("West"), {FVector2D(-7000.f, 1000.f), FVector2D(-11000.f, 1400.f), FVector2D(-14000.f, 1500.f)}},
                {TEXT("South"), {FVector2D(0.f, -6500.f), FVector2D(0.f, -10500.f), FVector2D(-1460.f, -11700.f), FVector2D(-1460.f, -13400.f)}},   // (slice 2: in under the ruin's gate arch)
                {TEXT("East"), {FVector2D(6500.f, 500.f), FVector2D(8200.f, 600.f), FVector2D(10600.f, -300.f), FVector2D(12600.f, 900.f), FVector2D(14600.f, 2100.f), FVector2D(16800.f, 900.f), FVector2D(19200.f, 1500.f)}},
            };
            if (W->Leg >= Legs.Num())
            {
                Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); W->Fps = W->Frames / FMath::Max(.1f, static_cast<float>(Now - W->Began));
                // (2026-12-18) the sand in motion: his steps on the sand made their dust, prints and sound, the arrival's landing and
                // slide threw sand, the wind's sheets were blowing round him
                const ADesertSandFx* Fx = ADesertSandFx::Get(World, false);
                // (2026-12-23) and the trail pressed under him, his paws sunk in the sand
                const bool bSand = Fx && !Fx->GetMissing() && Fx->GetSteps() >= 20 && Fx->GetPrints() >= 20 && Fx->GetLandings() >= 1 && Fx->GetSlideSprays() >= 1 && Fx->GetDriftDrawn() >= 1
                    && Fx->HasTrail() && Fx->GetTrailStamps() >= 200 && Chuck->GetMaxSandSink() > 1.f;
                W->Areas += FString::Printf(TEXT(" trail_stamps=%d trail_moves=%d sloughs=%d max_sink=%.1f"), Fx ? Fx->GetTrailStamps() : 0, Fx ? Fx->GetTrailRecentres() : 0, Fx ? Fx->GetSloughs() : 0, Chuck->GetMaxSandSink());
                // (2026-12-19) the crests' plumes and the motes in the gusts
                const bool bPlumes = Fx && Fx->GetCrests() >= 60 && Fx->GetPlumesMade() >= 50 && Fx->GetMotesMade() >= 20;
                W->Failures += !bSand || !bPlumes;
                W->Areas += FString::Printf(TEXT(" plumes=%d crests=%d plumes_made=%d motes_made=%d"), bPlumes, Fx ? Fx->GetCrests() : 0, Fx ? Fx->GetPlumesMade() : 0, Fx ? Fx->GetMotesMade() : 0);
                {   // (2026-12-23) the grounds his steps have met, and the wind on him
                    int32 Kinds = 0; if (Fx) for (int32 K = 0; K < ADesertSandFx::GroundKinds; ++K) Kinds += Fx->GetGroundSteps(K) > 0;
                    const bool bWind = Fx && Fx->IsJacketBlown() && Fx->GetWindOn() > 0.f; W->Failures += !bWind || Kinds < 2;
                    W->Areas += FString::Printf(TEXT(" wind_on=%d wind=%.2f grounds=%d soft=%d packed=%d crust=%d gravel=%d turf=%d boom=%.2f"), bWind, Fx ? Fx->GetWindOn() : 0.f, Kinds, Fx ? Fx->GetGroundSteps(0) : 0, Fx ? Fx->GetGroundSteps(1) : 0, Fx ? Fx->GetGroundSteps(2) : 0, Fx ? Fx->GetGroundSteps(3) : 0, Fx ? Fx->GetGroundSteps(4) : 0, Fx ? Fx->GetBoomPeak() : 0.f);
                }
                W->Areas += FString::Printf(TEXT(" sand_fx=%d sand_steps=%d prints=%d sand_landings=%d slide_sprays=%d drift=%d dust=%d grains=%d gust=%.2f sand_missing=%d boulders=%d"), bSand,
                    Fx ? Fx->GetSteps() : 0, Fx ? Fx->GetPrints() : 0, Fx ? Fx->GetLandings() : 0, Fx ? Fx->GetSlideSprays() : 0, Fx ? Fx->GetDriftDrawn() : 0, Fx ? Fx->GetDustDrawn() : 0, Fx ? Fx->GetGrainsDrawn() : 0,
                    Fx ? Fx->GetGust() : 0.f, Fx ? Fx->GetMissing() : -1, D ? D->GetBoulders() : 0);
                W->bShot = false; Next(5); return;
            }
            const FLeg& Leg = Legs[W->Leg];
            if (W->Step == 0) { if (T < .5) return; Stand(FVector2D(0.f, 0.f), 0.f, -10.f); W->Step = 1; W->Stuck = Now; W->Best = 1e9f; return; }
            const int32 Wi = W->Step - 1;
            if (Wi >= Leg.Way.Num()) { ++W->Reached; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_WAY %s reached=1 t=%.1f"), Leg.Name, T); Shot(FString::Printf(TEXT("1%d_Way%s"), W->Leg, Leg.Name)); ++W->Leg; W->Step = 0; W->At = Now; return; }
            if (W->Leg == 1 && Wi == 1 && !W->bShot && T > 4.) { W->bShot = true; Shot(TEXT("15_SandWalk")); }   // (2026-12-18) his steps' dust and prints, the blown sand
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
        if (W->Phase == 16)   // (2026-12-30, -ChuckDesertOrc) the orcs' blow: the axe's and the club's land and send him off, a step aside once it is let go is missed, and left to themselves they never pick him up
        {
            static TArray<ATempleSkeleton*> Orcs; static ACameraActor* Cam = nullptr; static int32 Trial = 0, Landed0 = 0, Sanity0 = 5, Snap = 0, Placed = 0; static float Far = 0.f, High = 0.f; static bool bHit = false;
            static const float Snaps[] = {.2f, .36f, .58f, .8f, .96f, 1.04f, 1.09f, 1.14f, 1.2f, 1.35f, 1.8f};
            if (!D) { ++W->Failures; Quit(TEXT("orc=0")); return; }
            if (W->Step == 0)
            {
                for (AActor* A : D->GetLife()) if (auto* S = Cast<ATempleSkeleton>(A)) if (S->IsOrc() && !S->GetPost().bDormant) { S->ResetToPost(); S->SetHeld(true); Orcs.Add(S); }
                Orcs.StableSort([](const ATempleSkeleton& A, const ATempleSkeleton& B) { return A.GetPost().bAxe && !B.GetPost().bAxe; });
                Cam = World->SpawnActor<ACameraActor>(); Cam->GetCameraComponent()->SetFieldOfView(55.f); Cam->GetCameraComponent()->bConstrainAspectRatio = false;
                if (Orcs.Num() < 2 || !Orcs[0]->GetPost().bAxe || Orcs.Last()->GetPost().bAxe) { ++W->Failures; Quit(FString::Printf(TEXT("orc=0 orcs=%d"), Orcs.Num())); return; }
                ATempleSkeleton::bDesertCalm = false; W->Step = 1; W->At = Now; return;
            }
            // trials: 0 axe, 1 club, 2 club from the front quarter, 3 the step aside (axe), 4 left to itself for 25 s (club)
            ATempleSkeleton* O = Trial == 0 || Trial == 3 ? Orcs[0] : Orcs.Last(); const FVector F = O->GetActorForwardVector(), Rt = O->GetActorRightVector();
            if (W->Step == 1)
            {
                if (T < .1) return;
                O->ResetToPost(); O->SetHeld(false); Chuck->SetSanity(5); const FVector Fo = O->GetActorForwardVector(); Chuck->ResetAtLocation(O->GetActorLocation() + Fo * 98.f + FVector(0, 0, -30.f)); Chuck->SetActorRotation((-Fo).Rotation()); Chuck->Recenter();
                O->ForceAttack(Trial == 4 ? ATempleSkeleton::EAttack::None : ATempleSkeleton::EAttack::Cleave); Landed0 = O->GetLanded(ATempleSkeleton::EAttack::Cleave); Sanity0 = Chuck->GetSanity(); Snap = 0; Far = High = 0.f; bHit = false; W->Step = 2; W->At = Now; W->Stuck = 0; return;
            }
            if (Trial < 4)
            {
                const bool bOn = O->GetState() == ATempleSkeleton::EState::Attack && O->GetLastAttack() == ATempleSkeleton::EAttack::Cleave; if (bOn) O->ForceAttack(ATempleSkeleton::EAttack::None);
                if (!bOn && !W->Stuck) { if (T > 8.) { ++W->Failures; W->Areas += FString::Printf(TEXT(" orc%d_never=1"), Trial); W->Stuck = Now; } return; }
                if (!W->Stuck) { W->Stuck = Now; const FVector Mid = O->GetActorLocation() + F * 55.f; const FVector Eye = Mid + (Trial == 2 ? F * 330.f + Rt * 150.f + FVector(0, 0, -20.f) : Rt * (Trial == 1 ? -370.f : 370.f) + F * 60.f + FVector(0, 0, 10.f)); Cam->SetActorLocationAndRotation(Eye, (Mid + FVector(0, 0, 10.f) - Eye).Rotation()); if (PC) PC->SetViewTarget(Cam); }
                const float S = float(Now - W->Stuck);
                if (Snap < UE_ARRAY_COUNT(Snaps) && S >= Snaps[Snap]) { static const TCHAR* Names[] = {TEXT("axe"), TEXT("club"), TEXT("front"), TEXT("aside")}; Shot(FString::Printf(TEXT("Orc_%s_%03d"), Names[Trial], int32(Snaps[Snap] * 100))); ++Snap; }
                if (Trial == 3 && S > 1.f && !bHit) { bHit = true; Chuck->ResetAtLocation(O->GetActorLocation() + F * 80.f + Rt * 95.f + FVector(0, 0, -30.f)); }
                Far = FMath::Max(Far, float(FVector::Dist2D(Chuck->GetActorLocation(), O->GetActorLocation()))); High = FMath::Max(High, float(Chuck->GetActorLocation().Z - O->GetActorLocation().Z));
                if (S < 3.2f) return;
                const int32 Hits = O->GetLanded(ATempleSkeleton::EAttack::Cleave) - Landed0; const bool bOk = Trial == 3 ? Hits == 0 && Chuck->GetSanity() == Sanity0 : Hits == 1 && Chuck->GetSanity() == Sanity0 - ATempleSkeleton::CleaveDamage && Far > 220.f;
                W->Failures += !bOk; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_ORC trial=%d ok=%d hits=%d gap=%.0f sanity=%d far=%.0f high=%.0f"), Trial, bOk, Hits, O->GetLastStrikeGap(), Chuck->GetSanity(), Far, High);
                O->ResetToPost(); O->SetHeld(true); ++Trial; W->Step = 1; W->At = Now; if (PC) PC->SetViewTarget(Chuck); return;
            }
            Chuck->SetSanity(5); if (T - Placed * 3. > 3.) { ++Placed; Chuck->ResetAtLocation(O->GetActorLocation() + F * (Placed % 2 ? 104.f : 80.f) + FVector(0, 0, -30.f)); }
            if (T < 25.) return;
            const int32 Cl = O->GetAttacks(ATempleSkeleton::EAttack::Cleave), Gr = O->GetAttacks(ATempleSkeleton::EAttack::Grab); const bool bOk = Cl >= 4 && !Gr; W->Failures += !bOk;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_ORC own ok=%d cleave=%d kick=%d swat=%d grab=%d"), bOk, Cl, O->GetAttacks(ATempleSkeleton::EAttack::Kick), O->GetAttacks(ATempleSkeleton::EAttack::Swat), Gr);
            Quit(TEXT("orc=1")); return;
        }
        if (W->Phase == 5)   // (slice 2) the four areas: what was built, a sack split, the chest opened, an orc and a skeleton after him, an orc put down, the pool waded
        {
            if (!D) { ++W->Failures; Next(3); return; }
            const TArray<TObjectPtr<AActor>>& Life = D->GetLife();
            auto First = [&](auto Pred) -> AActor* { for (AActor* A : Life) if (IsValid(A) && Pred(A)) return A; return nullptr; };
            if (W->Step == 0)
            {
                if (T < .5) return;
                const bool bOk = D->GetTents() == 3 && D->GetFires() == 4 && D->GetPalms() >= 24 && D->GetOasisPapyrus() >= 20 && D->GetOasisLilies() >= 40 && D->GetOasisShrubs() >= 10 && D->GetOasisTufts() >= 600 && D->GetOasisFlies() == 7 && D->GetPoolTris() > 200 && D->GetWallPiers() > 150 && D->GetPillars() == 10 && D->GetScrubs() >= 60
                    && D->GetOrcs() == 7 && D->GetSkeletons() == 10 && D->GetSacks() == 10 && D->GetCigGrass() >= 8 && D->GetChests() == 1 && !D->GetMissing();
                W->Failures += !bOk;
                W->Areas += FString::Printf(TEXT(" papyrus=%d lilies=%d oleander=%d tufts=%d flies=%d"), D->GetOasisPapyrus(), D->GetOasisLilies(), D->GetOasisShrubs(), D->GetOasisTufts(), D->GetOasisFlies());
                W->Areas += FString::Printf(TEXT(" tents=%d fires=%d palms=%d pool=%d piers=%d pillars=%d scrub=%d orcs=%d skeletons=%d sacks=%d cig_grass=%d chests=%d"), D->GetTents(), D->GetFires(), D->GetPalms(), D->GetPoolTris(), D->GetWallPiers(), D->GetPillars(), D->GetScrubs(), D->GetOrcs(), D->GetSkeletons(), D->GetSacks(), D->GetCigGrass(), D->GetChests());
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_AREAS built=%d%s"), bOk, *W->Areas);
                ATempleSkeleton::bDesertCalm = true;   // (they hold still while he goes about the sack and the chest)
                W->Pick = First([](AActor* A) { return A->IsA<ADesertSack>(); }); W->Step = 1; W->At = Now; return;
            }
            if (W->Step == 1)   // a sack: he stands at it and scratches
            {
                AActor* S = W->Pick.Get(); if (!S) { ++W->Failures; W->Step = 3; return; }
                if (T < .1) return;
                if (T < .3) { const FVector At = S->GetActorLocation() - FVector(55.f, 0.f, 0.f); Chuck->ResetAtLocation(At + FVector(0, 0, 40.f)); Chuck->SetActorRotation(FRotator::ZeroRotator); Chuck->Recenter(); return; }
                if (T > 1.2 && T < 1.4) { Chuck->Slash(); Chuck->SlashReleased(); return; }
                if (T < 3.4) return;
                const bool bSplit = Cast<ADesertSack>(S)->IsBroken(); W->Failures += !bSplit; W->Areas += FString::Printf(TEXT(" sack_split=%d"), bSplit);
                Shot(TEXT("50_SackSplit")); W->Pick = First([](AActor* A) { return A->IsA<AFeyHagChest>(); }); W->Step = 2; W->At = Now; return;
            }
            if (W->Step == 2)   // the chest: he faces it and opens it
            {
                AFeyHagChest* C = Cast<AFeyHagChest>(W->Pick.Get()); if (!C) { ++W->Failures; W->Step = 3; return; }
                if (T < .3) { const FVector Front = C->GetActorForwardVector(); Chuck->ResetAtLocation(C->GetActorLocation() + Front * 80.f + FVector(0, 0, 40.f)); Chuck->SetActorRotation((-Front).Rotation()); if (PC) PC->SetControlRotation(FRotator(-15.f, (-Front).Rotation().Yaw, 0.f)); Chuck->Recenter(); return; }
                if (T > 1.0 && T < 1.2) { Chuck->Interact(); return; }
                if (T < 3.5) return;
                const bool bOpen = C->IsOpen() && C->HasDroppedCarton(); W->Failures += !bOpen; W->Areas += FString::Printf(TEXT(" chest_open=%d"), bOpen);
                Shot(TEXT("51_ChestOpen")); W->Step = 3; W->At = Now; return;
            }
            if (W->Step == 3)   // an orc and a skeleton: each, on its feet, notices him in front of it and comes for him, and keeps to its ground
            {
                if (T < .2) { ATempleSkeleton::bDesertCalm = false; for (AActor* A : Life) if (auto* S = Cast<ATempleSkeleton>(A)) S->ResetToPost(); return; }
                if (T < .5) return;
                if (!W->Pick.IsValid() || !W->Pick->IsA<ATempleSkeleton>())
                {
                    W->Pick = First([](AActor* A) { const auto* S = Cast<ATempleSkeleton>(A); return S && S->IsOrc() && !S->GetPost().bDormant; });
                    if (ATempleSkeleton* O = Cast<ATempleSkeleton>(W->Pick.Get())) { const FVector F = O->GetActorForwardVector(); Chuck->ResetAtLocation(O->GetActorLocation() + F * 420.f + FVector(0, 0, -40.f)); Chuck->SetActorRotation((-F).Rotation()); Chuck->Recenter(); }
                    W->At = Now; return;
                }
                if (T < 4.5) return;
                if (!W->bShot) { W->bShot = true; Shot(TEXT("52_OrcComes")); return; }   // (the still before he is moved on: a still is taken at the frame's end)
                W->bShot = false;
                ATempleSkeleton* O = Cast<ATempleSkeleton>(W->Pick.Get());
                const bool bCame = O && O->GetNotices() > 0; W->Failures += !bCame; W->Areas += FString::Printf(TEXT(" orc_notice=%d orc_speed=%.0f"), bCame, O ? O->GetTopSpeed() : 0.f);
                // ten-odd scratches: it goes down
                if (O) { int32 N = 0; while (!O->IsDead() && N < 20) { O->TakeSlash(FVector(0, 1, 0)); ++N; } W->Areas += FString::Printf(TEXT(" orc_down=%d scratches=%d"), O->IsDead(), N); W->Failures += !O->IsDead() || N < 11; }
                W->Pick = First([](AActor* A) { const auto* S = Cast<ATempleSkeleton>(A); return S && !S->IsOrc() && !S->GetPost().bDormant; });
                if (ATempleSkeleton* S = Cast<ATempleSkeleton>(W->Pick.Get())) { const FVector F = S->GetActorForwardVector(); Chuck->ResetAtLocation(S->GetActorLocation() + F * 420.f + FVector(0, 0, -40.f)); Chuck->SetActorRotation((-F).Rotation()); Chuck->Recenter(); }
                W->Step = 4; W->At = Now; return;
            }
            if (W->Step == 4)
            {
                if (T < 4.) return;
                ATempleSkeleton* S = Cast<ATempleSkeleton>(W->Pick.Get()); const bool bCame = S && S->GetNotices() > 0; W->Failures += !bCame;
                float Worst = 0.f; for (AActor* A : Life) if (auto* K = Cast<ATempleSkeleton>(A)) Worst = FMath::Max(Worst, K->GetWorstLeash());
                W->Failures += Worst > 150.f;
                W->Areas += FString::Printf(TEXT(" skeleton_notice=%d worst_leash=%.0f"), bCame, Worst); Shot(TEXT("53_SkeletonComes"));
                ATempleSkeleton::bDesertCalm = true; W->Step = 5; W->At = Now; return;
            }
            if (W->Step == 5)   // the pool: he wades in to its middle and stands on its bed
            {
                if (T < .3) { Stand(FVector2D(-15550.f, 1800.f), 90.f, -12.f); return; }
                if (T < 3.) return;
                const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround(); const float Feet = L.Z - 34.65f;
                const bool bWade = bGround && Feet < Desert::PoolLevel - 10.f && Feet > Desert::PoolLevel - Desert::PoolDepth - 15.f;
                W->Failures += !bWade; W->Areas += FString::Printf(TEXT(" pool_wade=%d feet=%.0f"), bWade, Feet); Shot(TEXT("54_PoolWade"));
                Next(6); return;
            }
            return;
        }
        if (W->Phase == 6)   // (2026-12-17, slice 3) E1, the first tear: what was built; round the bend and over the slab on his own feet; the rain
        {                    // only near the slab; a fall into the tear brings him back at E1's checkpoint
            if (!D) { ++W->Failures; Next(3); return; }
            if (W->Step == 0)
            {
                if (T < .3) return;
                const bool bOk = D->GetTornEdges() > 300 && D->GetSlabPieces() == 2 && D->GetSlabLamps() == 3 && D->GetE1Cars() == 1 && D->GetE1Walls() > 40 && D->GetE1Columns() >= 10 && D->GetGoneMesas() > 0 && !D->GetMissing();
                W->Failures += !bOk;
                W->Areas += FString::Printf(TEXT(" e1_built=%d torn=%d pieces=%d lamps=%d cars=%d walls=%d columns=%d bushes=%d gone=%d"), bOk, D->GetTornEdges(), D->GetSlabPieces(), D->GetSlabLamps(), D->GetE1Cars(), D->GetE1Walls(), D->GetE1Columns(), D->GetE1Bushes(), D->GetGoneMesas());
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E1 built=%d%s"), bOk, *W->Areas);
                Stand(FVector2D(19200.f, 1500.f), 0.f, -8.f); W->Step = 1; W->Leg = 0; W->Stuck = Now; W->Best = 1e9f; W->At = Now; return;
            }
            if (W->Step == 1)   // the walk: the bend, E1's floor, onto the slab, over the crack, off its far end
            {
                static const FVector2D Way[] = {FVector2D(20700.f, 1150.f), FVector2D(21350.f, -150.f), FVector2D(22600.f, 700.f), FVector2D(23700.f, 1850.f), FVector2D(26200.f, 1950.f), FVector2D(28900.f, 2025.f),
                                                FVector2D(29700.f, 2025.f), FVector2D(30700.f, 2025.f), FVector2D(31400.f, 2025.f), FVector2D(32300.f, 2025.f), FVector2D(33600.f, 2025.f)};
                if (T < .5) return;
                if (L.Z < -600.f) { ++W->Failures; W->Areas += TEXT(" e1_cross=0 fell=1"); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E1 fell at=%s way=%d"), *L.ToCompactString(), W->Leg); Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); W->Step = 2; W->At = Now; return; }
                if (W->Leg >= UE_ARRAY_COUNT(Way))
                {
                    Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false);
                    W->Areas += FString::Printf(TEXT(" e1_cross=1 cross_t=%.0f"), T); Shot(TEXT("60_E1Crossed")); W->Step = 2; W->At = Now; return;
                }
                const FVector2D To = Way[W->Leg] - FVector2D(L);
                if (To.Size() < 200.f) { ++W->Leg; W->Stuck = Now; W->Best = 1e9f; if (W->Leg == 8) Shot(TEXT("61_E1Crack")); return; }
                if (To.Size() < W->Best - 100.f) { W->Best = To.Size(); W->Stuck = Now; }
                if (W->Frames % 50 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E1 trace at=%s way=%d speed=%.0f slab=%.0f"), *L.ToCompactString(), W->Leg, Chuck->GetCharacterMovement()->Velocity.Size2D(), Desert::SlabTop(L.X, L.Y));
                Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(To.GetSafeNormal(), 0.f));
                if (Now - W->Stuck > 30.) { ++W->Failures; W->Areas += FString::Printf(TEXT(" e1_cross=0 stuck_way=%d"), W->Leg); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E1 stuck at=%s way=%d"), *L.ToCompactString(), W->Leg); Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); W->Step = 2; W->At = Now; }
                return;
            }
            if (W->Step == 2)   // the rain: falling round him on the slab, none of it outside its box; away from it, none drawn and none heard
            {
                if (T < .3) { Stand(FVector2D(30200.f, 2025.f), 20.f, 4.f); return; }
                if (T < 2.5) return;
                if (!W->bShot) { W->bShot = true; Shot(TEXT("62_E1Rain")); return; }
                W->bShot = false;
                const int32 On = D->GetRainShown(), Outside = D->GetRainOutside(); const bool bHeard = D->IsRainHeard();
                W->Areas += FString::Printf(TEXT(" rain_on=%d rain_shown=%d rain_out=%d rain_heard=%d"), On > 300, On, Outside, bHeard); W->Failures += On <= 300 || Outside > 0 || !bHeard;
                Stand(FVector2D(24400.f, 1850.f), 0.f, -4.f); W->Step = 3; W->At = Now; return;
            }
            if (W->Step == 3)
            {
                if (T < 1.) return;
                W->Areas += FString::Printf(TEXT(" rain_away=%d"), D->GetRainShown()); W->Failures += D->GetRainShown() > 0;
                Chuck->ResetAtLocation(DesertWorld(FVector(30850.f, 4500.f, 350.f))); W->Step = 4; W->At = Now; return;   // over the tear, north of the slab
            }
            if (W->Step == 4)
            {
                if (T < 1.2) { if (!W->bShot && T > .5) { W->bShot = true; Shot(TEXT("63_E1Falling")); } return; }
                if (T < 9.) return;
                W->bShot = false;
                const bool bBack = Chuck->GetCharacterMovement()->IsMovingOnGround() && L.Z > 0.f && Desert::EastWalk(L.X, L.Y) > 0.f && FVector2D::Distance(FVector2D(L), FVector2D(24400.f, 1850.f)) < 1500.f;
                W->Failures += !bBack; W->Areas += FString::Printf(TEXT(" tear_fall=%d back_at=%s"), bBack, *FVector2D(L).ToString().Replace(TEXT(" "), TEXT("")));
                Next(7); return;
            }
            return;
        }
        if (W->Phase == 7)   // (2026-12-17) E2, the jungle wedge: what was built; from E1's far bank through the gate and across it on
        {                    // his own feet; a fall into a scar brings him back at E2's checkpoint
            if (!D) { ++W->Failures; Next(3); return; }
            if (W->Step == 0)
            {
                if (T < .3) return;
                const bool bOk = D->GetE2Torn() > 50 && D->GetE2Trees() > 40 && D->GetE2Ferns() > 300 && D->GetE2Snakes() == 8 && D->GetE2Debris() > 5 && D->GetE2Walls() > 20 && D->GetE2Stream() > 100 && !D->GetMissing();
                W->Failures += !bOk;
                W->Areas += FString::Printf(TEXT(" e2_built=%d e2_torn=%d trees=%d ferns=%d snakes=%d debris=%d e2_walls=%d stream=%d"), bOk, D->GetE2Torn(), D->GetE2Trees(), D->GetE2Ferns(), D->GetE2Snakes(), D->GetE2Debris(), D->GetE2Walls(), D->GetE2Stream());
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E2 built=%d%s"), bOk, *W->Areas);
                Stand(FVector2D(33600.f, 2025.f), 0.f, -4.f); W->Step = 1; W->Leg = 0; W->Stuck = Now; W->Best = 1e9f; W->At = Now; return;
            }
            if (W->Step == 1)
            {
                static const FVector2D Way[] = {FVector2D(35800.f, 1900.f), FVector2D(37300.f, 1800.f), FVector2D(40000.f, 1800.f), FVector2D(42600.f, 1800.f), FVector2D(44500.f, 1750.f), FVector2D(47000.f, 1700.f),
                                                FVector2D(50000.f, 1650.f), FVector2D(53000.f, 1650.f), FVector2D(56000.f, 1750.f), FVector2D(57700.f, 1800.f)};
                if (T < .5) return;
                if (L.Z < -600.f) { ++W->Failures; W->Areas += TEXT(" e2_cross=0 fell=1"); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E2 fell at=%s way=%d"), *L.ToCompactString(), W->Leg); Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); W->Step = 2; W->At = Now; return; }
                if (W->Leg >= UE_ARRAY_COUNT(Way)) { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); W->Areas += FString::Printf(TEXT(" e2_cross=1 e2_t=%.0f"), T); Shot(TEXT("70_E2Crossed")); W->Step = 2; W->At = Now; return; }
                const FVector2D To = Way[W->Leg] - FVector2D(L);
                if (To.Size() < 200.f) { ++W->Leg; W->Stuck = Now; W->Best = 1e9f; if (W->Leg == 3) Shot(TEXT("70a_E2Gate")); return; }
                if (To.Size() < W->Best - 100.f) { W->Best = To.Size(); W->Stuck = Now; }
                if (W->Frames % 50 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E2 trace at=%s way=%d speed=%.0f"), *L.ToCompactString(), W->Leg, Chuck->GetCharacterMovement()->Velocity.Size2D());
                Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(To.GetSafeNormal(), 0.f));
                if (Now - W->Stuck > 30.) { ++W->Failures; W->Areas += FString::Printf(TEXT(" e2_cross=0 stuck_way=%d"), W->Leg); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E2 stuck at=%s way=%d"), *L.ToCompactString(), W->Leg); Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); W->Step = 2; W->At = Now; }
                return;
            }
            if (W->Step == 2) { Chuck->ResetAtLocation(DesertWorld(FVector(54450.f, -560.f, 350.f))); W->Step = 3; W->At = Now; return; }   // over the big scar
            if (W->Step == 3)
            {
                if (T < 9.) return;
                const bool bBack = Chuck->GetCharacterMovement()->IsMovingOnGround() && L.Z > 0.f && Desert::EastWalk(L.X, L.Y) > 0.f && FVector2D::Distance(FVector2D(L), FVector2D(43000.f, 1800.f)) < 1500.f;
                W->Failures += !bBack; W->Areas += FString::Printf(TEXT(" scar_fall=%d"), bBack); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E2 scar_fall=%d at=%s tear=%.2f"), bBack, *L.ToCompactString(), Desert::Tear(54450.f, -560.f));
                Next(8); return;
            }
            return;
        }
        if (W->Phase == 8)   // (2026-12-19) E3, the Feywild mass: what was built; from E2's east end through the gate to the rift; over the
        {                    // sod islands, off the cap onto the butte, down to the far bank; a fall into the rift brings him back at its west bank
            if (!D) { ++W->Failures; Next(3); return; }
            const auto& Hops = D->GetE3Hops();
            auto Halt = [&]() { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); Chuck->SetTestJumpHeld(false); };
            auto Fail = [&](const TCHAR* What) { ++W->Failures; W->Areas += FString::Printf(TEXT(" e3_cross=0 %s=1 hop=%d"), What, W->Leg); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E3 %s at=%s hop=%d gait=%s"), What, *L.ToCompactString(), W->Leg, Chuck->GetGaitName()); Halt(); W->Step = 6; W->At = Now; };
            const float Feet = L.Z - 34.65f; const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround();
            if (W->Step == 0)
            {
                if (T < .3) return;
                const bool bOk = D->GetE3Torn() > 100 && D->GetE3Trees() > 25 && D->GetE3Plants() > 300 && D->GetE3Caps() > 60 && D->GetE3Pools() >= 15 && D->GetE3Islands() == 4 && D->GetE3Redcaps() == 6 && D->GetE3Walls() > 10 && D->GetE3Pollen() == 5 && D->GetE3CapR() > 0.f && !D->GetMissing();
                W->Failures += !bOk;
                W->Areas += FString::Printf(TEXT(" e3_built=%d e3_torn=%d e3_trees=%d plants=%d caps=%d pools=%d islands=%d redcaps=%d e3_walls=%d pollen=%d"), bOk, D->GetE3Torn(), D->GetE3Trees(), D->GetE3Plants(), D->GetE3Caps(), D->GetE3Pools(), D->GetE3Islands(), D->GetE3Redcaps(), D->GetE3Walls(), D->GetE3Pollen());
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E3 built=%d%s"), bOk, *W->Areas);
                Stand(FVector2D(57700.f, 1800.f), 0.f, -4.f); W->Step = 1; W->Leg = 0; W->Stuck = Now; W->Best = 1e9f; W->At = Now; return;
            }
            if (W->Step == 1)   // the walk in: the gate canyon, the ruins' way, the turf, to the rift's west brink
            {
                const float Xw = Desert::RiftX0 - Desert::RiftHalfW;
                const FVector2D Way[] = {FVector2D(60000.f, 1800.f), FVector2D(63300.f, 1800.f), FVector2D(66000.f, 1800.f), FVector2D(69000.f, 1800.f), FVector2D(72000.f, 1800.f), FVector2D(Xw - 260.f, Desert::RiftY)};
                if (T < .5) return;
                if (L.Z < -600.f) { Fail(TEXT("fell_walk")); return; }
                if (W->Leg >= UE_ARRAY_COUNT(Way)) { Halt(); Shot(TEXT("80a_E3Brink")); W->Step = 2; W->Leg = 0; W->Pick = nullptr; W->Stuck = Now; W->At = Now; W->bShot = false; return; }
                const FVector2D To = Way[W->Leg] - FVector2D(L);
                if (To.Size() < (W->Leg + 1 == UE_ARRAY_COUNT(Way) ? 60.f : 200.f)) { ++W->Leg; W->Stuck = Now; W->Best = 1e9f; if (W->Leg == 2) Shot(TEXT("80_E3Gate")); return; }
                if (To.Size() < W->Best - 100.f) { W->Best = To.Size(); W->Stuck = Now; }
                if (W->Frames % 50 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E3 trace at=%s way=%d speed=%.0f"), *L.ToCompactString(), W->Leg, Chuck->GetCharacterMovement()->Velocity.Size2D());
                Chuck->SetRunHeld(W->Leg + 1 < UE_ARRAY_COUNT(Way)); Chuck->SetTestHoldWorld(FVector(To.GetSafeNormal(), 0.f));
                if (Now - W->Stuck > 30.) Fail(TEXT("stuck_walk"));
                return;
            }
            if (W->Step == 2)   // the hops: run at the next island, leap 25 cm short of the edge he is on; settle on it, then the next
            {
                if (T < .6) return;
                const float Z0 = Hops.Num() ? Hops[0].At.Z - 5.f : 0.f;
                if (Feet < Z0 - 250.f) { Fail(TEXT("fell_hop")); return; }
                if (W->Leg >= Hops.Num()) { Halt(); W->Areas += FString::Printf(TEXT(" e3_hops=%d"), Hops.Num()); Shot(TEXT("81_E3Islands")); W->Step = 3; W->Leg = 0; W->At = Now; W->bShot = false; return; }
                const ADesertSetting::FE3Hop& H = Hops[W->Leg]; const FVector2D To = FVector2D(H.At) - FVector2D(L);
                if (bGround && To.Size() < H.R - 15.f && FMath::Abs(Feet - H.At.Z) < 20.f) { ++W->Leg; W->bShot = false; W->Stuck = Now; Halt(); W->At = Now; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E3 landed hop=%d at=%s"), W->Leg, *L.ToCompactString()); return; }
                if (T < .35) return;   // (a breath on each island)
                Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(To.GetSafeNormal(), 0.f));
                if (bGround && !W->bShot && To.Size() < H.R + 70.f + 25.f) { W->bShot = true; Chuck->JumpPressed(); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E3 jump hop=%d from=%s speed=%.0f"), W->Leg, *L.ToCompactString(), Chuck->GetCharacterMovement()->Velocity.Size2D()); }
                if (W->bShot && bGround && To.Size() > H.R + 40.f && Now - W->At > 3.) W->bShot = false;   // (short of it, still on his island: again)
                if (Now - W->Stuck > 20.) Fail(TEXT("stuck_hop"));
                return;
            }
            if (W->Step == 3)   // the cap: off the last island's far edge onto it, the jump held; let the bounce carry him, steering at the butte as he comes down
            {
                const FVector Cap = D->GetE3Cap(), Bu = D->GetE3Butte();
                if (Feet < Cap.Z - 350.f) { Fail(TEXT("fell_cap")); return; }
                if (D->GetE3Bounces() == 0)
                {
                    // (a walk from a standstill at the island's edge reached the cap at 36 cm/s on some landings and bounced on it till
                    //  lost; a run went off it. Back to the same spot on the island each time, then walk: the passing runs' ~296 cm/s)
                    if (W->Leg == 0 && Hops.Num())
                    {
                        const ADesertSetting::FE3Hop& H = Hops.Last(); const FVector2D Back = FVector2D(H.At) - (FVector2D(Cap) - FVector2D(H.At)).GetSafeNormal() * H.R * .55f;
                        const FVector2D To = Back - FVector2D(L);
                        if (To.Size() < 20.f) { Halt(); W->Leg = 1; W->At = Now; return; }
                        Chuck->SetRunHeld(false); Chuck->SetTestHoldWorld(FVector(To.GetSafeNormal(), 0.f));
                        if (Now - W->At > 8.) Fail(TEXT("no_backup"));
                        return;
                    }
                    if (Now - W->At < .4) return;   // (settle)
                    Chuck->SetTestJumpHeld(true); Chuck->SetRunHeld(false); Chuck->SetTestHoldWorld(FVector((FVector2D(Cap) - FVector2D(L)).GetSafeNormal(), 0.f));
                    if (Now - W->At > 12.) Fail(TEXT("no_bounce"));
                    return;
                }
                if (!W->bShot) { W->bShot = true; Shot(TEXT("82_E3Bounce")); W->At = Now; }
                const float Vz = Chuck->GetVelocity().Z, Off = FVector2D::Distance(FVector2D(L), FVector2D(Bu));
                // (over the top, steer back onto it as he comes down. Packaged runs whose first bounce fell back onto the cap bounced
                //  higher each time and were still in the air over the butte at 8 s: 14 s now. Steering on at the butte on the way up
                //  instead put him down in the gap short of it)
                Chuck->SetTestHoldWorld(Vz < 0.f && FMath::Abs(L.X - Bu.X) > 40.f ? FVector(FMath::Sign(Bu.X - L.X), 0.f, 0.f) : FVector::ZeroVector);
                if (bGround && Now - W->At > .3)
                {
                    const bool bOn = Feet > Bu.Z - 40.f && FMath::Abs(L.X - Bu.X) < 170.f && FMath::Abs(L.Y - Bu.Y) < 440.f;
                    W->Areas += FString::Printf(TEXT(" e3_bounce=%d e3_butte=%d"), D->GetE3Bounces(), bOn ? 1 : 0); W->Failures += !bOn;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E3 down_from_bounce butte=%d at=%s butte_top=%s off=%.0f"), bOn ? 1 : 0, *L.ToCompactString(), *Bu.ToCompactString(), Off);
                    Halt(); Shot(TEXT("83_E3Butte")); W->Step = 4; W->At = Now; return;
                }
                if (Now - W->At > 14.) Fail(TEXT("bounce_lost"));
                return;
            }
            if (W->Step == 4)   // off the butte's east side down to the far bank, and on east a way
            {
                if (T < .5) return;
                const FVector2D Goal(Desert::RiftX0 + 1500.f, Desert::RiftY); const FVector2D To = Goal - FVector2D(L);
                if (Feet < D->GetE3Butte().Z - 900.f) { Fail(TEXT("fell_bank")); return; }
                if (To.Size() < 150.f && bGround) { Halt(); W->Areas += TEXT(" e3_cross=1"); Shot(TEXT("84_E3FarBank")); W->Step = 5; W->At = Now; return; }
                Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(To.GetSafeNormal(), 0.f));
                if (Now - W->At > 20.) Fail(TEXT("stuck_bank"));
                return;
            }
            if (W->Step == 5)   // the redcaps stand on their turf (none fallen through it)
            {
                int32 Ok = 0, All = 0;
                for (TActorIterator<ATempleSkeleton> It(World); It; ++It) if (It->IsRedcap() && It->IsDesert()) { ++All; const FVector Q = DesertLocal(It->GetActorLocation()); Ok += FMath::Abs(Q.Z - It->HalfHeightNow() - Desert::SandZ(Q.X, Q.Y)) < 120.f; }
                W->Areas += FString::Printf(TEXT(" redcaps_ground=%d/%d"), Ok, All); W->Failures += Ok < 6;
                W->Step = 6; W->At = Now; return;
            }
            if (W->Step == 6) { Halt(); Chuck->ResetAtLocation(DesertWorld(FVector(Desert::RiftX0, 4200.f, (Hops.Num() ? Hops[0].At.Z : 700.f) + 250.f))); W->Step = 7; W->At = Now; return; }   // over the rift, north of the crossing
            if (W->Step == 7)
            {
                if (T < 9.) return;
                const bool bBack = bGround && L.Z > 0.f && Desert::EastWalk(L.X, L.Y) > 0.f && FVector2D::Distance(FVector2D(L), FVector2D(73300.f, 1800.f)) < 1500.f;
                W->Failures += !bBack; W->Areas += FString::Printf(TEXT(" rift_fall=%d"), bBack); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E3 rift_fall=%d at=%s"), bBack, *L.ToCompactString());
                Next(9); return;
            }
            return;
        }
        if (W->Phase == 9)
        {
            const bool bOnly = FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertE4"));
            auto Stop = [&]() {
                Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetTestStickWorld(FVector::ZeroVector);
                Chuck->SetRunHeld(false); Chuck->SetTestJumpHeld(false);
            };
            auto Finish = [&](bool Pass) {
                Stop(); W->Failures += !Pass;
                W->Areas += FString::Printf(TEXT(" e4_ok=%d"), Pass);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E4 pass=%d step=%d at=%s gait=%s"),Pass,W->Step,*L.ToCompactString(),Chuck->GetGaitName());
                if (bOnly) Quit(W->Areas); else Next(10);
            };
            auto Step = [&](int32 S) { W->Step=S; W->At=Now; W->bShot=false; };
            auto Run = [&](float Y) {
                Chuck->SetRunHeld(true);
                Chuck->SetTestHoldWorld(FVector(1,FMath::Clamp((Y-L.Y)/65.,-1.,1.),0));
            };
            const bool Ground=Chuck->GetCharacterMovement()->IsMovingOnGround();
            if (!D || D->GetE4Devils()!=4 || D->GetMissing() || T>65. || (W->Step>0 && W->Step<10 && Chuck->IsAstral()))
            { Finish(false); return; }
            if (Now-W->Stuck>.5)
            {
                W->Stuck=Now;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E4 step=%d t=%.1f at=%s gait=%s"),W->Step,T,*L.ToCompactString(),Chuck->GetGaitName());
            }
            switch (W->Step)
            {
            case 0:
                Stop(); Stand({77300,1800},0,-7); W->Leg=0; Step(1); break;
            case 1:
                if (T<.6) break;
                Run(1800);
                if (L.X>85000 && !W->bShot) { Shot(TEXT("90_E4Gate")); W->bShot=true; }
                if (L.X>88000) { Shot(TEXT("91_E4Ford")); Stop(); Step(2); }
                break;
            case 2:
            {
                if (T<.45) break;
                const float Goal=W->Leg<4 ? 88600+275*W->Leg : 89750;
                Run(1800);
                if (!W->bShot && Ground && L.X>Goal-215) { Chuck->JumpPressed(); W->bShot=true; }
                if (Ground && W->bShot && L.X>Goal-75)
                {
                    Stop(); ++W->Leg;
                    if (W->Leg==5) { W->Areas+=TEXT(" e4_hops=4"); Step(3); }
                    else Step(2);
                }
                else if (T>5) Finish(false);
                break;
            }
            case 3:
                Run(1800);
                if (Ground && L.X>91578) { Chuck->JumpPressed(); Step(4); }
                break;
            case 4:
                Run(1800);
                if (Chuck->IsWallSideRunning() && !W->bShot) { W->bShot=true; Shot(TEXT("92_E4Wall")); }
                if (Ground && L.X>91850)
                {
                    if (!W->bShot) { Finish(false); return; }
                    W->Areas+=TEXT(" e4_wall=1"); Step(5);
                }
                break;
            case 5:
                Run(1810);
                if (L.X>93700 && !W->bShot) { Shot(TEXT("93_E4Fall")); W->bShot=true; }
                if (L.X>94150) { Stop(); Step(6); }
                break;
            case 6:
                if (T<.5) break;
                Chuck->SetTestHoldWorld({0,-1,0});
                if (Ground && !W->bShot && L.Y<1738) { Chuck->JumpPressed(); W->bShot=true; }
                if (Chuck->IsHanging()) { Stop(); Step(7); }
                else if (T>5) Finish(false);
                break;
            case 7:
                if (T<.45) break;
                if (!Chuck->IsHanging()) { Finish(false); return; }
                Chuck->SetTestHoldWorld({1,0,0});
                if (L.X>94430 && !W->bShot) { Shot(TEXT("94_E4Shimmy")); W->bShot=true; }
                if (L.X>94800) { Stop(); Chuck->JumpPressed(); Step(8); }
                break;
            case 8:
                if (T<1.2) break;
                if (Ground && L.Z>1010) { W->Areas+=TEXT(" e4_shimmy=1"); W->Leg=APhlegSpinedDevil::Thrown; Step(9); }
                else if (T>4) Finish(false);
                break;
            case 9:
                Run(L.X<95450 ? 1570 : 1800);
                if (L.X>96600 && !W->bShot) { Shot(TEXT("95_E4Devils")); W->bShot=true; }
                if (Ground && L.X>98900 && APhlegSpinedDevil::Thrown>W->Leg)
                {
                    Stop(); W->Areas+=TEXT(" e4_devils=4 e4_cross=1"); W->Leg=Chuck->GetFallDeaths();
                    Chuck->ResetAtLocation(DesertWorld({88900,2400,1100})); Step(10);
                }
                break;
            case 10:
                if (T<9.) break;
                if (Ground && Chuck->GetFallDeaths()>W->Leg && FVector2D::Distance(FVector2D(L),{85200,1800})<100 && L.Z>900)
                { W->Areas+=TEXT(" e4_lava=1"); Finish(true); }
                else Finish(false);
                break;
            }
            return;
        }
        if (W->Phase == 10)   // (2026-12-22) E5, the courtyard: the knights' rounds, notice and plate; in at the gate, up the banner, the walls, the yard over the tear, the deck, down the sail
        {
            static const bool bOnly = FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertE5"));
            constexpr float G5 = Desert::E5G; static TArray<FVector> Starts; static TArray<float> Phases;
            auto Stop = [&]() { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); Chuck->SetTestJumpHeld(false); };
            auto Finish = [&](bool Pass, const TCHAR* Why) {
                Stop(); W->Failures += !Pass; W->Areas += FString::Printf(TEXT(" e5_ok=%d"), Pass);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E5 pass=%d step=%d why=%s at=%s gait=%s"), Pass, W->Step, Why, *L.ToCompactString(), Chuck->GetGaitName());
                ATempleSkeleton::bDesertCalm = true;
                if (bOnly) Quit(W->Areas); else Next(12);
            };
            auto Step = [&](int32 S) { W->Step = S; W->At = Now; W->bShot = false; W->Leg = 0; };
            auto Put = [&](const FVector& At, float Yaw) { Chuck->ResetAtLocation(DesertWorld(At + FVector(0, 0, 40.f))); Chuck->SetActorRotation(FRotator(0.f, Yaw, 0.f)); if (PC) PC->SetControlRotation(FRotator(-8.f, Yaw, 0.f)); Chuck->Recenter(); };
            auto Look = [&](float Yaw, float Pitch) { if (PC) PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f)); };
            // along a list of points at a run; true when the last is reached
            auto Follow = [&](TArrayView<const FVector2D> Way, float Near = 55.f) {
                if (W->Leg >= Way.Num()) return true;
                const FVector2D To = Way[W->Leg] - FVector2D(L);
                if (To.Size() < Near) { ++W->Leg; return W->Leg >= Way.Num(); }
                Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(To.GetSafeNormal(), 0.f)); return false;
            };
            TArray<ATempleSkeleton*> Knights;
            for (TActorIterator<ATempleSkeleton> It(World); It; ++It) if (It->IsKnight() && DesertLocal(It->GetActorLocation()).X < Desert::E6X0) Knights.Add(*It);   // (E7 has a knight of its own)
            static float SwordNear = 1e9f; static FString SwordNearIn;   // (12-27: the nearest any knight's blade has come to his own body, and doing what)
            if (W->Step == 1 || W->Step == 2 || W->Step == 22) for (ATempleSkeleton* K : Knights) { const float C = K->GetSwordClearance(); if (T > .5 && C < SwordNear) { SwordNear = C; SwordNearIn = FString::Printf(TEXT("step%d_state%d_phase%d"), W->Step, int32(K->GetState()), K->GetFinishPhase()); } }
            const bool Ground = Chuck->GetCharacterMovement()->IsMovingOnGround();
            if (!D || D->GetMissing() || T > 70.) { Finish(false, TEXT("timeout")); return; }
            if (Now - W->Stuck > .5) { W->Stuck = Now; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E5 step=%d t=%.1f at=%s gait=%s"), W->Step, T, *L.ToCompactString(), Chuck->GetGaitName()); }
            switch (W->Step)
            {
            case 20:   // (2026-12-23, alone only) a round of stills: the castle and its wood
            {
                struct FView { const TCHAR* Name; FVector At; float Yaw, Pitch; };
                static const FView Views[] = {
                    {TEXT("95a_E5FromSand"), {100200.f, 1700.f, G5}, 4.f, 2.f}, {TEXT("95b_E5Gate"), {101150.f, 2050.f, G5}, -8.f, 8.f}, {TEXT("95c_E5Edge"), {100900.f, 3300.f, G5}, 215.f, -12.f},
                    {TEXT("95d_E5WoodS"), {101500.f, -900.f, G5}, 35.f, 2.f}, {TEXT("95e_E5YardIn"), {102700.f, 1800.f, G5}, 25.f, 3.f}, {TEXT("95f_E5YardNE"), {104900.f, 1500.f, G5}, 60.f, 4.f},
                    {TEXT("95g_E5YardBack"), {105900.f, 2200.f, G5}, 200.f, 5.f}, {TEXT("95h_E5Banner"), {105900.f, 2300.f, G5}, 100.f, 14.f}, {TEXT("95h2_E5BannerS"), {105500.f, 1500.f, G5}, -100.f, 14.f}, {TEXT("95h3_E5BannerW"), {100950.f, 2300.f, G5}, 0.f, 14.f}, {TEXT("95i_E5WalkOut"), {104300.f, 4080.f, Desert::CourtWalk}, 200.f, -8.f},
                    {TEXT("95j_E5WalkIn"), {104300.f, 4080.f, Desert::CourtWalk}, -60.f, -14.f}, {TEXT("95k_E5WoodN"), {104000.f, 5000.f, G5}, 60.f, 0.f},
                    {TEXT("95n_E5WreckSE"), {113300.f, 150.f, G5}, 140.f, 2.f}, {TEXT("95o_E5WreckNE"), {112300.f, 3500.f, G5}, -130.f, 2.f}, {TEXT("95p_E5WreckWall"), {106880.f, 700.f, Desert::CourtWalk}, 18.f, -4.f},
                    {TEXT("95q_E5Stern"), {106880.f, 900.f, Desert::CourtWalk}, -42.f, -14.f}, {TEXT("95r_E5Tween"), {110950.f, 1850.f, 1005.f}, 180.f, 2.f}, {TEXT("95s_E5Bow"), {114300.f, 2300.f, G5}, 190.f, 2.f}};
                const int32 I = W->Leg / 2; if (I >= UE_ARRAY_COUNT(Views)) { Step(0); break; }
                if (W->Leg % 2 == 0) { ATempleSkeleton::bDesertCalm = true; Stop(); Put(Views[I].At, Views[I].Yaw); Look(Views[I].Yaw, Views[I].Pitch); ++W->Leg; W->At = Now; }
                else if (T > 2.4) { Shot(Views[I].Name); ++W->Leg; W->At = Now; }
                break;
            }
            case 21:   // (2026-12-27, -ChuckDesertShimmer) the wreck from six places, the camera still, a run of frames each: what flickers between them (Local/shimmer.py)
            {
                struct FView { FVector At; float Yaw, Pitch; };
                static const FView Views[] = {{{113300.f, 150.f, G5}, 140.f, 2.f}, {{112300.f, 3500.f, G5}, -130.f, 2.f}, {{106880.f, 700.f, Desert::CourtWalk}, 18.f, -4.f}, {{110950.f, 1850.f, 1005.f}, 180.f, 2.f}, {{109950.f, 1960.f, Desert::E5DeckTop + 10.f}, 0.f, -4.f}, {{110100.f, 1700.f, 1040.f}, 5.f, 2.f}};
                static const bool bWhy = FParse::Param(FCommandLine::Get(), TEXT("ChuckShimmerWhy"));   // (and again without its shadows, in another material, without contact shadows)
                static int32 Count = 0; const int32 Modes = bWhy ? 4 : 1, V = W->Leg / Modes, M = W->Leg % Modes;
                if (V >= UE_ARRAY_COUNT(Views)) { Quit(TEXT("shimmer=1")); return; }
                if (!W->bShot)
                {
                    W->bShot = true; Count = 0; W->At = Now; ATempleSkeleton::bDesertCalm = true; Stop(); if (M == 0) Put(Views[V].At, Views[V].Yaw); Look(Views[V].Yaw, Views[V].Pitch);
                    TArray<UProceduralMeshComponent*> Ms; const_cast<ADesertSetting*>(D)->GetComponents(Ms);
                    for (UProceduralMeshComponent* C : Ms) if (const FString N = C->GetName(); N == TEXT("E5Hull") || N == TEXT("E5Timbers") || N == TEXT("E5Mast") || N == TEXT("E5Stern"))
                    { C->SetCastShadow(M != 1); C->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, M == 2 ? TEXT("/Game/Art/Desert/M_DesertCourt.M_DesertCourt") : TEXT("/Game/Art/Desert/M_DesertWreck.M_DesertWreck"))); }
                    if (bWhy) World->Exec(World, M == 3 ? TEXT("r.ContactShadows 0") : TEXT("r.ContactShadows 1"));
                }
                else if (T > (M == 0 ? 3. : 1.5) + Count * .17) { Shot(FString::Printf(TEXT("Shimmer/v%d_m%d_f%d"), V, M, Count)); if (++Count >= 8) { ++W->Leg; W->bShot = false; } }
                break;
            }
            case 0:   // what was built; the knights let go to walk their rounds, Chuck outside the gate
            {
                { static bool bToured = false; if (bOnly && !bToured) { bToured = true; Step(FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertShimmer")) ? 21 : 20); break; } }
                {
                    const int32 Regions = D->GetVeilRegions();
                    W->Areas += FString::Printf(TEXT(" veils=%d veil_regions=%d e5_swords=%d e5_trees=%d e5_ivy=%d"), D->GetVeils(), Regions, D->GetE5Swords(), D->GetE5Trees(), D->GetE5Ivy());
                    if (Regions != 8 || D->GetE5Swords() < 10 || D->GetE5Trees() < 80 || D->GetE5Ivy() < 3000) { Finish(false, TEXT("woodland")); return; }
                }
                W->Areas += FString::Printf(TEXT(" e5_knights=%d e5_banners=%d e5_merlons=%d e5_props=%d e5_climbs=%d"), Knights.Num(), D->GetE5Banners(), D->GetE5Merlons(), D->GetE5Props(), D->GetE5Climbs());
                if (Knights.Num() != 5 || D->GetE5Climbs() != 2 || D->GetE5Merlons() < 100) { Finish(false, TEXT("built")); return; }
                Stop(); Put({101400.f, 1800.f, G5}, 0.f);
                ATempleSkeleton::bDesertCalm = false; for (ATempleSkeleton* K : Knights) K->ResetToPost();
                Starts.Reset(); Phases.Reset(); for (ATempleSkeleton* K : Knights) { Starts.Add(K->GetActorLocation()); Phases.Add(K->GetWalkPhase()); }
                Step(1); W->Best = 0.f; break;
            }
            case 1:   // their rounds: each walks on from where he stood
            {
                if (bOnly && T > 1.5 && W->Leg < 3 && T > 1.5 + W->Leg * 1.1)   // (12-23) stills of a knight on his round, from beside his way, out of his notice
                {
                    ATempleSkeleton* K = Knights[0]; const FVector Kq = DesertLocal(K->GetActorLocation()); FVector Fw = K->GetVelocity().GetSafeNormal2D(); if (Fw.IsNearlyZero()) Fw = K->GetActorForwardVector();
                    if (!W->bShot) { FVector At = Kq + FVector(-Fw.Y, Fw.X, 0) * 870.f; if (At.X < Desert::CourtX0 + 250.f || At.X > Desert::CourtX1 - 250.f || At.Y < Desert::CourtY0 + 250.f || At.Y > Desert::CourtY1 - 250.f) At = Kq - FVector(-Fw.Y, Fw.X, 0) * 870.f; At.Z = G5; Put(At, (Kq - At).Rotation().Yaw + 9.f); W->bShot = true; }
                    else if (T > 2.2 + W->Leg * 1.1) { Shot(FString::Printf(TEXT("95m%d_E5KnightWalk"), W->Leg)); ++W->Leg; W->bShot = false; }
                }
                if (T < 5.) break;
                int32 Moved = 0; for (int32 I = 0; I < Knights.Num() && I < Starts.Num(); ++I) Moved += FVector::Dist2D(Knights[I]->GetActorLocation(), Starts[I]) > 150.f;
                int32 Strode = 0; for (int32 I = 0; I < Knights.Num() && I < Phases.Num(); ++I) Strode += Knights[I]->IsOnHumanWalk() && FMath::Abs(Knights[I]->GetWalkPhase() - Phases[I]) > .02f;   // (their legs going, on the townspeople's walk: in the package too)
                W->Areas += FString::Printf(TEXT(" e5_patrol=%d e5_strides=%d"), Moved, Strode); W->Failures += Moved < 4 || Strode < 4;
                // in front of the first, 5 m off, in his way
                ATempleSkeleton* K = Knights[0]; const FVector Kq = DesertLocal(K->GetActorLocation()); FVector Fw = K->GetActorForwardVector(); Fw.Z = 0; Fw.Normalize();
                FVector At = Kq + Fw * 500.f; At.X = FMath::Clamp(At.X, Desert::CourtX0 + 400.f, Desert::CourtX1 - 400.f); At.Y = FMath::Clamp(At.Y, Desert::CourtY0 + 400.f, Desert::CourtY1 - 400.f); At.Z = G5;
                Put(At, (Kq - At).Rotation().Yaw); W->Pick = K; Step(2); break;
            }
            case 2:   // notice: a knight comes for him
            {
                ATempleSkeleton* Chaser = nullptr; for (ATempleSkeleton* K : Knights) if (K->GetState() == ATempleSkeleton::EState::Chase || K->GetState() == ATempleSkeleton::EState::Attack) Chaser = K;
                static float ChasePhase = 0.f; static int32 ChaseLegs = 0;   // (12-23, the user: "when their agro they have the ridgid skeleton/redcap walk") his legs as he comes, watched for a second
                if (Chaser && !W->bShot) { ChasePhase = Chaser->GetWalkPhase(); ChaseLegs = 0; W->bShot = true; W->At = Now; W->Leg = 0; break; }
                if (W->bShot && Chaser && T < 1.3)
                {
                    Look((Chaser->GetActorLocation() - Chuck->GetActorLocation()).Rotation().Yaw, -4.f);
                    if (Chaser->IsOnHumanWalk() && FMath::Abs(Chaser->GetWalkPhase() - ChasePhase) > .002f) ++ChaseLegs; ChasePhase = Chaser->GetWalkPhase();
                    if (T > .45 + .4 * W->Leg && W->Leg < 2) { Shot(FString::Printf(TEXT("96%s_E5Knight"), W->Leg ? TEXT("b") : TEXT(""))); ++W->Leg; }
                    break;
                }
                if (!Chaser && T < 6.) break;
                W->Areas += FString::Printf(TEXT(" e5_notice=%d e5_chase_legs=%d"), Chaser != nullptr, ChaseLegs); W->Failures += !Chaser || ChaseLegs < 8;
                // the plate: a scratch skids off
                ATempleSkeleton* K = Chaser ? Chaser : Knights[0]; for (int32 N = 0; N < 6; ++N) K->TakeSlash(FVector(0, 1, 0));
                const bool bImmune = !K->IsDead() && K->GetKnightScratches() >= 6;
                W->Areas += FString::Printf(TEXT(" e5_scratch_immune=%d"), bImmune); W->Failures += !bImmune;
                for (ATempleSkeleton* Q : Knights) Q->ResetToPost(); W->Pick = K; Step(22); break;
            }
            case 22:   // (2026-12-27, the user) he stands where he is: a kick puts him on his back, the sword goes through him, and that is all his sanity; never a hold nor a throw; the sword clear of every knight all the while
            {
                ATempleSkeleton* K = nullptr; for (ATempleSkeleton* Q : Knights) if (Q == W->Pick) K = Q; if (!K) { Finish(false, TEXT("knight")); return; }
                static int32 Ran = 0, Sanity0 = 0; static FVector Lay; static bool bLay = false; static float Alone = 0.f;
                if (!W->bShot)   // (4 m before him, in the open yard)
                {
                    W->bShot = true; W->Leg = 0; Ran = Chuck->GetRunThroughs(); bLay = false; Alone = 0.f; ATempleSkeleton::bDesertCalm = false; const FVector Kq = DesertLocal(K->GetActorLocation()); FVector In = (FVector(103700.f, 2300.f, 0.f) - FVector(Kq.X, Kq.Y, 0.f)).GetSafeNormal2D(); FVector At = Kq + In * 400.f; At.Z = G5; Put(At, (Kq - At).Rotation().Yaw); Sanity0 = Chuck->GetSanity(); break;
                }
                const bool bDown = Chuck->IsDowned(); AActor* By = Chuck->GetDownedBy(); ATempleSkeleton* F = nullptr; for (ATempleSkeleton* Q : Knights) if (Q == By) F = Q; const int32 Ph = F ? F->GetFinishPhase() : 0;
                if (bDown && F) { const FVector Ln = (F->GetActorLocation() - Chuck->GetActorLocation()).GetSafeNormal2D(); Look(Ln.Rotation().Yaw + (Ln.Y > 0 ? 78.f : -78.f), -10.f); } else if (!Chuck->GetRunThroughs()) Look((K->GetActorLocation() - Chuck->GetActorLocation()).Rotation().Yaw + 35.f, -4.f);
                if (Chuck->IsLyingDown() && !bLay) { bLay = true; Lay = L; }
                static const TCHAR* Names[] = {TEXT("96c_E5Kicked"), TEXT("96d_E5OnHisBack"), TEXT("96e_E5SwordRaised"), TEXT("96f_E5RunThrough"), TEXT("96g_E5Held")}; static double Lit = 0.; static int32 Seen = -1; if (Seen != W->Leg) { Seen = W->Leg; Lit = 0.; }
                const bool bDue = W->Leg == 0 ? bDown : W->Leg == 1 ? Chuck->IsLyingDown() : W->Leg == 2 ? Ph == 1 : W->Leg == 3 ? Chuck->GetRunThroughs() > Ran : W->Leg == 4 ? Ph == 3 : false; if (bDue && Lit == 0.) Lit = Now;
                static const double After[] = {.18, .5, .6, .06, .5}; if (Lit > 0. && Now - Lit > After[FMath::Min(W->Leg, 4)] && W->Leg < 5) { Shot(Names[W->Leg]); ++W->Leg; }
                if (Chuck->GetRunThroughs() > Ran && !bDown && Ground && Chuck->GetSanity() == AChuckCharacter::MaxSanity) Alone += World->GetDeltaSeconds();
                if (Alone < 1.f && T < 30.) break;
                int32 Threw = 0, Held = 0; for (ATempleSkeleton* Q : Knights) { Threw += Q->GetThrows(); Held += Q->GetAttacks(ATempleSkeleton::EAttack::Grab); }
                W->Areas += FString::Printf(TEXT(" e5_floored=%d e5_run_through=%d e5_back=%d e5_no_throw=%d e5_sword_clear=%.0f"), Chuck->GetKnockDowns() > 0, Chuck->GetRunThroughs() - Ran, Alone >= 1.f, !Threw && !Held, SwordNear); W->Failures += Chuck->GetRunThroughs() - Ran != 1 || Alone < 1.f || Threw || Held || SwordNear < 0.f;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_KNIGHT_TRIAL floored=%d through=%d sanity=%d lay=%s now=%s sword_near=%.1f in=%s t=%.1f"), Chuck->GetKnockDowns(), Chuck->GetRunThroughs() - Ran, Sanity0, *Lay.ToCompactString(), *L.ToCompactString(), SwordNear, *SwordNearIn, T);
                ATempleSkeleton::bDesertCalm = true; for (ATempleSkeleton* Q : Knights) Q->ResetToPost();
                Stop(); Put({101400.f, 1800.f, G5}, 0.f); Step(3); break;
            }
            case 3:   // in at the west gate, across the yard round the north stub to the banner's foot
            {
                if (T < .6) break;
                static const FVector2D Way[] = {{102300.f, 1800.f}, {102900.f, 1900.f}, {104000.f, 2350.f}, {105000.f, 2350.f}, {105400.f, 3600.f}, {105400.f, 3800.f}};
                if (L.X > 102500.f && !W->bShot) { Look(20.f, -6.f); Shot(TEXT("97_E5Yard")); W->bShot = true; }
                if (Chuck->IsOnLadder() || Follow(Way)) { Chuck->SetRunHeld(false); Chuck->SetTestHoldWorld({0, 1, 0}); Step(4); }
                else if (T > 30.) Finish(false, TEXT("yard"));
                break;
            }
            case 4:   // up the banner to the wall-walk
            {
                Chuck->SetTestHoldWorld({0, 1, 0});
                if (Chuck->IsOnLadder()) W->Leg = 1;
                if (W->Leg && T > 4. && !W->bShot) { Look(150.f, 10.f); Shot(TEXT("98_E5Banner")); W->bShot = true; }
                if (W->Leg && !Chuck->IsOnLadder() && Ground && L.Z > Desert::CourtWalk - 10.f) { W->Areas += TEXT(" e5_banner=1"); Stop(); Step(5); }
                else if (T > 25.) Finish(false, W->Leg ? TEXT("banner_top") : TEXT("banner_hold"));
                break;
            }
            case 5:   // along the north wall-walk, through the NE tower, down the east walk to the broken embrasure
            {
                if (T < .4) break;
                static const FVector2D Way[] = {{105400.f, 4080.f}, {106500.f, 4080.f}, {106880.f, 4080.f}, {106880.f, 3700.f}, {106860.f, 2400.f}, {106840.f, 1800.f}};
                if (L.X > 105900.f && !W->bShot) { Look(0.f, -8.f); Shot(TEXT("99_E5Walk")); W->bShot = true; }
                if (L.Z < Desert::CourtWalk - 30.f) { Finish(false, TEXT("walk_fell")); return; }
                if (Follow(Way, 45.f)) { Stop(); W->Areas += TEXT(" e5_walls=1"); Step(6); }
                else if (T > 30.) Finish(false, TEXT("walls"));
                break;
            }
            case 6:   // along the fallen yard over the tear onto the deck
            {
                if (T < .4) break;
                Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(1.f, FMath::Clamp((Desert::E4Lane - L.Y) / 30.f, -.6f, .6f), 0.f).GetSafeNormal());
                if (L.X > 107900.f && !W->bShot) { Shot(TEXT("99b_E5Spar")); W->bShot = true; }
                if (L.Z < Desert::E5DeckTop - 80.f) { Finish(false, TEXT("spar_fell")); return; }
                if (Ground && L.X > Desert::E5SparX1 + 200.f && L.Z > Desert::E5DeckTop - 10.f) { W->Areas += TEXT(" e5_spar=1"); Stop(); Step(7); }
                else if (T > 30.) Finish(false, TEXT("spar"));
                break;
            }
            case 7:   // across the deck round the mast to the sail over its east end; down it
            {
                if (T < .4) break;
                static const FVector2D Way[] = {{109950.f, 1960.f}, {110450.f, 1980.f}, {111250.f, 1800.f}, {111300.f, 1450.f}, {111300.f, 1150.f}};
                if (L.X > 110200.f && !W->bShot) { Look(-150.f, -4.f); Shot(TEXT("99c_E5Deck")); W->bShot = true; }
                if (Chuck->IsOnLadder() || FCString::Strcmp(Chuck->GetGaitName(), TEXT("Climb")) == 0) { W->Areas += TEXT(" e5_sail=1"); Stop(); Step(8); }
                else if (Follow(Way, 40.f) && T > 12.) Finish(false, TEXT("sail_hold"));
                else if (T > 25.) Finish(false, TEXT("deck"));
                break;
            }
            case 8:
            {
                Chuck->SetTestHoldWorld({0, -1, 0});
                if (T > 3. && !W->bShot) { Look(180.f, 5.f); Shot(TEXT("99d_E5Sail")); W->bShot = true; }
                if (!Chuck->IsOnLadder() && FCString::Strcmp(Chuck->GetGaitName(), TEXT("Climb")) != 0 && Ground && L.Z < G5 + 80.f && L.X > Desert::E5TearX1) { W->Areas += TEXT(" e5_down=1 e5_cross=1"); Stop(); Put({108300.f, 2200.f, 1650.f}, 0.f); Step(9); W->Best = Chuck->GetFallDeaths(); }
                else if (T > 25.) Finish(false, TEXT("sail_down"));
                break;
            }
            case 9:   // off the yard into the tear: back on the battlements
            {
                if (T < 9.) break;
                const bool bBack = Ground && Chuck->GetFallDeaths() > W->Best && FVector2D::Distance(FVector2D(L), FVector2D(106100.f, Desert::CourtY1 - Desert::CourtWall * .5f)) < 200.f && L.Z > Desert::CourtWalk - 20.f;
                W->Areas += FString::Printf(TEXT(" e5_spar_fall=%d"), bBack);
                Finish(bBack, TEXT("done"));
                break;
            }
            }
            return;
        }
        if (W->Phase == 12)   // (2026-12-23) E6, the frozen world: up the frozen fall, down the ice channel, over the pool, east; then the long way round
        {
            static const bool bOnly = FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertE6")); static double Quick = 0., Long = 0., Away0 = 0.; static float Top0 = 0.f; ADesertDragon* Wyrm = D ? D->GetDragon() : nullptr;
            auto Stop = [&]() { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); };
            auto Finish = [&](bool Pass, const TCHAR* Why) {
                Stop(); W->Failures += !Pass; W->Areas += FString::Printf(TEXT(" e6_ok=%d"), Pass);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E6 pass=%d step=%d why=%s at=%s gait=%s"), Pass, W->Step, Why, *L.ToCompactString(), Chuck->GetGaitName());
                if (bOnly) Quit(W->Areas); else Next(13);
            };
            auto Step = [&](int32 S) { W->Step = S; W->At = Now; W->bShot = false; W->Leg = 0; };
            auto Put = [&](const FVector2D& At, float Yaw) { Chuck->ResetAtLocation(DesertWorld(FVector(At.X, At.Y, Desert::E6Ground(At.X, At.Y) + 42.f))); Chuck->SetActorRotation(FRotator(0.f, Yaw, 0.f)); if (PC) PC->SetControlRotation(FRotator(-8.f, Yaw, 0.f)); Chuck->Recenter(); };
            auto Look = [&](float Yaw, float Pitch) { if (PC) PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f)); };
            auto Follow = [&](TArrayView<const FVector2D> Way, float Near = 90.f) {
                if (W->Leg >= Way.Num()) return true;
                const FVector2D To = Way[W->Leg] - FVector2D(L); if (To.Size() < Near) { ++W->Leg; return W->Leg >= Way.Num(); }
                Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(To.GetSafeNormal(), 0.f)); if (To.Size() > 250.f) Look(static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X))), -9.f); return false;
            };
            const bool Ground = Chuck->GetCharacterMovement()->IsMovingOnGround();
            if (!D || D->GetMissing() || T > 130.) { Finish(false, TEXT("timeout")); return; }
            if (W->Step < 4) ADesertDragon::bCalm = true;
            if (Now - W->Stuck > .5) { W->Stuck = Now; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E6 step=%d t=%.1f at=%s v=%.0f gait=%s slide=%d"), W->Step, T, *L.ToCompactString(), Chuck->GetVelocity().Size2D(), Chuck->GetGaitName(), D->IsIceSliding()); }
            switch (W->Step)
            {
            case 0:   // what was built; alone, a round of stills
            {
                struct FView { const TCHAR* Name; FVector2D At; float Yaw, Pitch; };
                static const FView Views[] = {{TEXT("a0_E6Gap"), {116300.f, 1800.f}, 2.f, 2.f}, {TEXT("a1_E6Face"), {118900.f, 1900.f}, 5.f, 10.f}, {TEXT("a2_E6FaceN"), {118800.f, 3300.f}, 40.f, 8.f}, {TEXT("a3_E6Top"), {120600.f, 2300.f}, 20.f, -10.f},
                    {TEXT("a4_E6Chute"), {121250.f, 2880.f}, -12.f, -14.f}, {TEXT("a5_E6Pool"), {124500.f, 3150.f}, 14.f, -4.f}, {TEXT("a6_E6PoolBack"), {128700.f, 3700.f}, 180.f, -6.f}, {TEXT("a7_E6East"), {130300.f, 1500.f}, 100.f, 0.f},
                    {TEXT("a8_E6South"), {119300.f, -900.f}, -20.f, 0.f}, {TEXT("a9_E6Border"), {118500.f, -500.f}, 60.f, -10.f}, {TEXT("aa_E6Crag"), {124500.f, -3500.f}, 20.f, 2.f}, {TEXT("ab_E6Slab"), {125350.f, 3250.f}, 140.f, -8.f},
                    {TEXT("ac_E6Dragon"), {128350.f, 3500.f}, 20.f, 12.f}, {TEXT("ad_E6DragonS"), {129250.f, 2750.f}, 75.f, 8.f}, {TEXT("ae_E6DragonFar"), {126900.f, 3680.f}, 4.f, 3.f}, {TEXT("af_E6DragonN"), {130300.f, 4500.f}, 215.f, 8.f}};
                const int32 I = W->Leg / 2;
                if (!bOnly || I >= UE_ARRAY_COUNT(Views))
                {
                    const bool bBuilt = D->GetE6Climbs() == 1 && D->GetE6Ridges() == 5 && D->GetE6Seracs() >= 8; W->Areas += FString::Printf(TEXT(" e6_built=%d e6_seracs=%d"), bBuilt, D->GetE6Seracs()); if (!bBuilt) { Finish(false, TEXT("built")); return; }
                    Put({117700.f, Desert::E4Lane}, 0.f); Quick = Now; Step(1); break;
                }
                if (W->Leg % 2 == 0) { Stop(); Put(Views[I].At, Views[I].Yaw); Look(Views[I].Yaw, Views[I].Pitch); ++W->Leg; W->At = Now; } else if (T > 2.4) { Shot(Views[I].Name); ++W->Leg; W->At = Now; }
                break;
            }
            case 1:   // over the snow to the frozen fall, and hold of it
            {
                static const FVector2D Way[] = {{119000.f, 1850.f}, {119700.f, Desert::E6FallY}, {119990.f, Desert::E6FallY}};
                if (Chuck->IsOnLadder()) { W->Areas += FString::Printf(TEXT(" e6_snowfall=%d"), D->GetFlakesShown() > 100); W->Failures += D->GetFlakesShown() <= 100; Step(2); break; }
                if (L.X > 118900.f && !W->bShot) { Shot(TEXT("b0_E6Snow")); W->bShot = true; }
                if (Follow(Way) && T > 20.) Finish(false, TEXT("fall_hold")); else if (T > 30.) Finish(false, TEXT("fall_way"));
                break;
            }
            case 2:   // up it, onto the glacier
            {
                Chuck->SetTestHoldWorld({1, 0, 0}); if (T > 3. && !W->bShot) { Look(20.f, 14.f); Shot(TEXT("b1_E6Climb")); W->bShot = true; }
                if (!Chuck->IsOnLadder() && Ground && L.Z > Desert::E6Top - 20.f) { W->Areas += TEXT(" e6_climb=1"); Stop(); Top0 = D->GetIceSeconds(); Step(3); } else if (T > 40.) Finish(false, TEXT("climb"));
                break;
            }
            case 3:   // into the channel; it carries him down onto the pool, no hand on him past its mouth
            {
                static const FVector2D Way[] = {{120650.f, 2350.f}, {121200.f, 2860.f}, {121700.f, 2700.f}};
                if (L.X < 121700.f && W->Leg < 3) { Follow(Way, 120.f); if (T > 25.) Finish(false, TEXT("channel_way")); break; }
                Chuck->SetRunHeld(false); { const FVector V = Chuck->GetVelocity(); if (V.Size2D() > 60.f) Look(V.Rotation().Yaw, -10.f); Chuck->SetTestHoldWorld(V.Size2D() < 120.f && L.X < 124000.f ? FVector(1, 0, 0) : FVector::ZeroVector); }
                if (L.X > 122500.f && !W->bShot) { Shot(TEXT("b2_E6Slide")); W->bShot = true; } if (L.X > 123600.f && W->Leg < 9) { W->Leg = 9; Shot(TEXT("b3_E6SlideOut")); }
                if (L.X > 124600.f || (L.X > 124000.f && Chuck->GetVelocity().Size2D() < 60.f))
                {
                    const float Sec = D->GetIceSeconds() - Top0; const bool bOk = Sec > 2.f && D->GetIceTop() > 500.f && L.Z < Desert::E6PoolZ + 80.f; W->Areas += FString::Printf(TEXT(" e6_slide=%d ice_s=%.1f ice_top=%.0f"), bOk, Sec, D->GetIceTop());
                    if (!bOk) { Finish(false, TEXT("slide")); return; } Step(4);
                }
                else if (T > 45.) Finish(false, TEXT("slide_stuck"));
                break;
            }
            case 4:   // the dragon: in the open its lightning finds him; behind a ridge it does not; out of the lane in time, it does not
            {
                if (!Wyrm) { Finish(false, TEXT("no_dragon")); return; }
                using ES = ADesertDragon::EState; const ES St = Wyrm->GetState(); static int32 Hits0 = 0, Breaths0 = 0, Shelter0 = 0, Sub = -1, OpenHit = 0, Safe = 0, Dodged = 0; static double SubAt = 0.; static bool bArmed = false;
                auto Sub_ = [&](int32 N, const FVector2D& At) { Sub = N; SubAt = Now; bArmed = false; Chuck->SetSanity(AChuckCharacter::MaxSanity); Stop(); Put(At, 0.f); Hits0 = Wyrm->GetHits(); Breaths0 = Wyrm->GetBreaths(); Shelter0 = Wyrm->GetSheltered(); };
                if (W->Leg == 0) { W->Leg = 1; Away0 = Now; ADesertDragon::bCalm = false; Sub_(0, {126900.f, 3700.f}); break; }
                Look(4.f, -1.f); const int32 New = Wyrm->GetBreaths() - Breaths0; const bool bDone = New > 0 && St == ES::Spent && Wyrm->GetStateTime() > .3f;
                if (Sub == 0)
                {
                    if (St == ES::WindUp && Wyrm->GetStateTime() > 1.25f && !W->bShot) { W->bShot = true; Shot(TEXT("c0_E6WindUp")); }
                    if (bDone) { OpenHit = Wyrm->GetHits() - Hits0; W->bShot = false; Sub_(1, {126345.f, 3280.f}); }
                }
                else if (Sub == 1)
                {
                    if (St == ES::Breath && Wyrm->GetStateTime() > .3f && !W->bShot) { W->bShot = true; Shot(TEXT("c1_E6Shelter")); }
                    if (New >= 2 && bDone) { Safe = Wyrm->GetHits() == Hits0 && Wyrm->GetSheltered() - Shelter0 >= 2; W->bShot = false; Sub_(2, {126900.f, 3700.f}); }
                }
                else if (Sub == 2)
                {
                    if (St == ES::WindUp && Wyrm->GetStateTime() < .4f) bArmed = true;
                    if (bArmed && L.Y > 3250.f) { Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(0, -1, 0)); } else Chuck->SetTestHoldWorld(FVector::ZeroVector);
                    if (St == ES::Breath && Wyrm->GetStateTime() > .25f && !W->bShot) { W->bShot = true; Shot(TEXT("c2_E6Dodge")); }
                    if (bArmed && bDone)
                    {
                        Dodged = Wyrm->GetHits() == Hits0; const bool bOk = Wyrm->IsReady() && OpenHit == 1 && Safe && Dodged && Wyrm->GetHeadDrop() > 120.f;
                        W->Areas += FString::Printf(TEXT(" e6_dragon=%d dr_open=%d dr_ridge=%d dr_dodge=%d dr_drop=%.0f dr_groans=%d"), bOk, OpenHit, Safe, Dodged, Wyrm->GetHeadDrop(), D->GetIceGroans()); W->Failures += !bOk;
                        Sub_(3, {124900.f, 3420.f}); Quick += Now - Away0; Step(6);
                    }
                }
                if (Now - SubAt > 22.) Finish(false, *FString::Printf(TEXT("dragon_%d"), Sub));
                break;
            }
            case 6:   // from ridge to ridge across the pool under its lightning, out of its sight round the south, east over the snow
            {
                static const FVector2D Way[] = {{124900.f, 3420.f}, {124880.f, 3790.f}, {125640.f, 4190.f}, {125540.f, 3830.f}, {126345.f, 3280.f}, {126240.f, 3640.f}, {127040.f, 4060.f}, {126940.f, 3700.f}, {127690.f, 3350.f}, {127590.f, 3000.f}, {128100.f, 2600.f}, {128700.f, 2600.f}, {130600.f, 1900.f}, {131900.f, 1800.f}};
                static int32 Hits0 = 0; if (T < .1) { Hits0 = Wyrm->GetHits(); Chuck->SetSanity(AChuckCharacter::MaxSanity); }
                const bool bCover = W->Leg < 9 && W->Leg % 2 == 1 && FVector2D::Distance(Way[W->Leg - 1], FVector2D(L)) < 170.f, bWait = bCover && (Wyrm->GetState() == ADesertDragon::EState::WindUp || Wyrm->GetState() == ADesertDragon::EState::Breath);
                if (L.X > 126300.f && !W->bShot) { Shot(TEXT("b4_E6Pool")); W->bShot = true; }
                if (bWait) { Chuck->SetTestHoldWorld(FVector::ZeroVector); }
                else if (Follow(Way, W->Leg < 9 ? 95.f : 160.f))
                {
                    const int32 Took = Wyrm->GetHits() - Hits0; const bool bOk = Took <= 1; Quick = Now - Quick; W->Areas += FString::Printf(TEXT(" e6_quick=%d quick_s=%.0f dash_hits=%d"), bOk, Quick, Took); if (!bOk) { Finish(false, TEXT("dash")); return; }
                    ADesertDragon::bCalm = true; Chuck->SetSanity(AChuckCharacter::MaxSanity); Stop(); Put({117700.f, Desert::E4Lane}, -30.f); Long = Now; Step(5);
                }
                else if (T > 90.) Finish(false, TEXT("pool"));
                break;
            }
            case 5:   // the long way: south over the sand, round the two walls of rock
            {
                static const FVector2D Way[] = {{118600.f, 200.f}, {119800.f, -1500.f}, {121500.f, -4300.f}, {122700.f, -5700.f}, {124300.f, -4600.f}, {125300.f, -2300.f}, {126400.f, -1650.f}, {128500.f, -1900.f}, {130600.f, -900.f}, {131600.f, 700.f}, {131900.f, 1700.f}};
                if (L.X > 124000.f && !W->bShot) { Shot(TEXT("b5_E6Long")); W->bShot = true; }
                if (Follow(Way, 160.f)) { Long = Now - Long; const bool bLonger = Long > Quick; W->Areas += FString::Printf(TEXT(" e6_long=1 long_s=%.0f longer=%d"), Long, bLonger); Finish(bLonger, TEXT("done")); } else if (T > 125.) Finish(false, TEXT("long"));
                break;
            }
            }
            return;
        }
        if (W->Phase == 13)   // (2026-12-24) E7, nine worlds: the pass, the hedges, the wall, the ratlines, the vines, the awning, the stair; the ways back
        {
            static const bool bOnly = FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertE7")); static int32 Grip = -1, Deaths = 0, Catches = 0; static double Jumped = 0.;
            auto Stop = [&]() { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetTestStickWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); Chuck->SetTestJumpHeld(false); };
            auto Finish = [&](bool Pass, const TCHAR* Why) {
                Stop(); Chuck->SetTestSwingPump(false); W->Failures += !Pass; W->Areas += FString::Printf(TEXT(" e7_ok=%d"), Pass);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E7 pass=%d step=%d leg=%d why=%s at=%s gait=%s"), Pass, W->Step, W->Leg, Why, *L.ToCompactString(), Chuck->GetGaitName());
                if (bOnly) Quit(W->Areas); else Next(14);
            };
            auto Step = [&](int32 S) { W->Step = S; W->At = Now; W->bShot = false; };
            auto Look = [&](float Yaw, float Pitch) { if (PC) PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f)); };
            auto Put = [&](const FVector& At, float Yaw) { Stop(); Chuck->ResetAtLocation(DesertWorld(At + FVector(0, 0, 42.f))); Chuck->SetActorRotation(FRotator(0.f, Yaw, 0.f)); Look(Yaw, -8.f); Chuck->Recenter(); };
            auto Run = [&](float Y) { Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(1, FMath::Clamp((Y - L.Y) / 65., -1., 1.), 0)); };
            auto Snap = [&](bool bWhen, const TCHAR* Name) { if (bWhen && !W->bShot) { W->bShot = true; Shot(Name); } };
            const bool Ground = Chuck->GetCharacterMovement()->IsMovingOnGround();
            if (!D || D->GetMissing() || T > 60.) { Finish(false, TEXT("timeout")); return; }
            if (Now - W->Stuck > .5) { W->Stuck = Now; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E7 step=%d leg=%d t=%.1f at=%s v=%.0f gait=%s"), W->Step, W->Leg, T, *L.ToCompactString(), Chuck->GetVelocity().Size2D(), Chuck->GetGaitName()); }
            switch (W->Step)
            {
            case 0:   // what was built; alone, a round of stills
            {
                struct FView { const TCHAR* Name; FVector2D At; float Yaw, Pitch, Z; };
                static const FView Views[] = {{TEXT("d0_E7Pass"), {133600.f, 1800.f}, 0.f, 2.f, 0.f}, {TEXT("d1_E7First"), {137400.f, 1800.f}, 2.f, -2.f, 0.f}, {TEXT("d2_E7Hedges"), {139250.f, 1700.f}, 6.f, -8.f, 0.f}, {TEXT("d3_E7FeyS"), {138300.f, 900.f}, -80.f, -4.f, 0.f},
                    {TEXT("d4_E7Ruin"), {138000.f, 3700.f}, 75.f, 0.f, 0.f}, {TEXT("d5_E7City"), {141150.f, 1900.f}, -8.f, 6.f, 0.f}, {TEXT("d6_E7Road"), {142000.f, 3000.f}, 95.f, 0.f, 0.f}, {TEXT("d7_E7Hell"), {141700.f, 750.f}, -95.f, -4.f, 0.f},
                    {TEXT("d8_E7Mast"), {143700.f, 1900.f}, -2.f, 14.f, 0.f}, {TEXT("d9_E7Castle"), {144700.f, 3700.f}, 85.f, 4.f, 0.f}, {TEXT("da_E7Vines"), {145400.f, 1800.f}, 0.f, 4.f, Desert::E7Top}, {TEXT("dk_E7Bough"), {145700.f, 2080.f}, -18.f, 12.f, Desert::E7Top}, {TEXT("db_E7Back"), {145200.f, 1900.f}, 175.f, -8.f, Desert::E7Top},
                    {TEXT("dc_E7Awning"), {148300.f, 1900.f}, -6.f, -12.f, Desert::E7Ledge}, {TEXT("dd_E7Shop"), {148700.f, 2900.f}, -60.f, 10.f, 0.f}, {TEXT("de_E7Roof"), {149500.f, 1800.f}, 0.f, -8.f, Desert::E7Roof}, {TEXT("df_E7Stair"), {151700.f, 1700.f}, 180.f, 6.f, 0.f},
                    {TEXT("dg_E7Ice"), {151400.f, 4300.f}, 100.f, 0.f, 0.f}, {TEXT("dh_E7Jungle"), {151000.f, 300.f}, -75.f, 2.f, 0.f}, {TEXT("di_E7East"), {152600.f, 1800.f}, 20.f, 0.f, 0.f}, {TEXT("dj_E7Border"), {150900.f, 2700.f}, 40.f, -14.f, 0.f}};
                const int32 I = W->Leg / 2;
                if (!bOnly || I >= UE_ARRAY_COUNT(Views))
                {
                    const bool bBuilt = D->IsE7Built() && D->GetE7Life() == 6; W->Areas += FString::Printf(TEXT(" e7_built=%d e7_life=%d"), bBuilt, D->GetE7Life()); if (!bBuilt) { Finish(false, TEXT("built")); return; }
                    Put({131900.f, 1800.f, Desert::E6Ground(131900.f, 1800.f)}, 0.f); W->Leg = 0; Step(1); break;
                }
                if (W->Leg % 2 == 0) { const FView& V = Views[I]; Put(FVector(V.At, V.Z > 0.f ? V.Z : V.At.X < Desert::E7X0 ? Desert::E7G + 20.f : Desert::E7Z(V.At.X, V.At.Y) + 6.f), V.Yaw); Look(V.Yaw, V.Pitch); ++W->Leg; W->At = Now; } else if (T > 2.2) { Shot(Views[I].Name); ++W->Leg; W->At = Now; }
                break;
            }
            case 1:   // through the range's pass to the first tear
                if (T < .5) break;
                Run(1800.f); if (L.X > 139150.) { Stop(); W->Areas += TEXT(" e7_pass=1"); W->Leg = 0; Step(2); }
                break;
            case 2:   // hedge to hedge
            {
                if (T < .45) break;
                static const FVector2D Goals[] = {{139570.f, 1800.f}, {139835.f, 1782.f}, {140100.f, 1818.f}, {140365.f, 1786.f}, {140630.f, 1800.f}, {140902.f, 1800.f}}; const FVector2D& Goal = Goals[W->Leg];
                Run(Goal.Y); if (L.Z < Desert::E7G - 60.f) { Finish(false, TEXT("hedge_fell")); return; }
                if (!W->bShot && Ground && L.X > Goal.X - 187.) { Chuck->JumpPressed(); W->bShot = true; if (W->Leg == 2) Shot(TEXT("e0_E7Hop")); }
                if (Ground && W->bShot && L.X > Goal.X - 85.) { Stop(); if (++W->Leg == 6) { W->Areas += TEXT(" e7_hops=5"); Step(3); } else Step(2); } else if (T > 6.) Finish(false, TEXT("hedge"));
                break;
            }
            case 3: Run(1800.f); if (Ground && L.X > 143078.) { Chuck->JumpPressed(); Step(4); } break;
            case 4:   // along the city's wall
                Run(1800.f); Snap(Chuck->IsWallSideRunning(), TEXT("e1_E7Wall"));
                if (Ground && L.X > 143350.) { if (!W->bShot) { Finish(false, TEXT("no_wall")); return; } W->Areas += TEXT(" e7_wall=1"); Step(5); } else if (T > 4.) Finish(false, TEXT("wall"));
                break;
            case 5:   // to the ratlines, and up
                if (!Chuck->IsOnLadder() && T < 14.) { Run(1800.f); break; }
                if (!Chuck->IsOnLadder()) { Finish(false, TEXT("ratlines_hold")); return; }
                Chuck->SetRunHeld(false); Step(6); break;
            case 6:
                Chuck->SetTestHoldWorld({1, 0, 0}); Snap(T > 2.5, TEXT("e2_E7Ratlines"));
                if (!Chuck->IsOnLadder() && Ground && L.Z > Desert::E7Top) { W->Areas += TEXT(" e7_climb=1"); Step(7); } else if (T > 35.) Finish(false, TEXT("ratlines"));
                break;
            case 7:   // to the top's edge, and up to the first vine
                if (Chuck->IsSwinging()) { Chuck->SetTestSwingPump(true); Grip = -1; Jumped = Now; Catches = Chuck->GetSwingCatches(); Step(8); break; }
                Chuck->SetRunHeld(false); if (Ground && L.X < 145856.) Chuck->SetTestHoldWorld(FVector(1, FMath::Clamp((1800. - L.Y) / 65., -1., 1.), 0)); else { Chuck->SetTestHoldWorld(FVector::ZeroVector); if (Ground && Now - Jumped > .8) { Jumped = Now; Chuck->JumpPressed(); } }
                if (T > 15.) Finish(false, TEXT("first_vine"));
                break;
            case 8:   // vine to vine, and a hop down onto the ledge from the last
            {
                if (L.Z < Desert::E7Ledge - 120.f) { Finish(false, TEXT("vines_fell")); return; }
                const bool bLast = L.X > 147500.; Chuck->SetTestHoldWorld(bLast ? FVector::ZeroVector : FVector(1, 0, 0)); Snap(Chuck->IsSwinging() && L.X > 146600., TEXT("e3_E7Vines"));
                if (Chuck->IsSwinging() && Now - Jumped > (Chuck->GetSwingGrip() != Grip ? .55 : 3.)) { Grip = Chuck->GetSwingGrip(); Jumped = Now; Chuck->JumpPressed(); }
                if (Ground && L.X > 147490. && L.Z > Desert::E7Ledge) { const int32 N = Chuck->GetSwingCatches() - Catches; W->Areas += FString::Printf(TEXT(" e7_vines=1 catches=%d"), N); Stop(); Chuck->SetTestSwingPump(false); Step(9); }
                break;
            }
            case 9:   // off the ledge onto the awning, jump held, up onto the shop's roof
            {
                const bool bUp = D->GetE7Bounces() > 0; if (!bUp) { if (L.X < 148440.) Run(1800.f); else { Chuck->SetTestJumpHeld(true); Chuck->SetTestHoldWorld({1, 0, 0}); } if (Ground && L.Z < Desert::E7Awn) { Finish(false, TEXT("missed_awning")); return; } }
                else { Chuck->SetTestHoldWorld(L.X < 149350. ? FVector(1, 0, 0) : FVector::ZeroVector); Snap(L.Z > Desert::E7Roof, TEXT("e4_E7Bounce")); if (Ground) { const bool bOn = L.Z > Desert::E7Roof && L.X > 149000.; W->Areas += FString::Printf(TEXT(" e7_bounce=%d"), bOn); if (!bOn) { Finish(false, TEXT("roof")); return; } Stop(); Step(10); } }
                break;
            }
            case 10:   // down the stair into the desert
                if (T < .5) break; Run(1800.f); if (Ground && L.X > 151500.) { const bool bDown = L.Z < Desert::E7G + 90.f; W->Areas += FString::Printf(TEXT(" e7_line=%d"), bDown); if (!bDown) { Finish(false, TEXT("stair")); return; } Put({148850.f, 1350.f, Desert::E7G + 4.f}, 180.f); Step(11); }
                break;
            case 11:   // the vines up the ledge's east face, for a missed bounce
                Chuck->SetTestHoldWorld({-1, 0, 0}); if (Ground && !Chuck->IsOnLadder() && L.Z > Desert::E7Ledge) { W->Areas += TEXT(" e7_back=1"); Put({146750.f, 2300.f, 1100.f}, 0.f);   /* (clear of the vines: over the lane he only caught one) */ Deaths = Chuck->GetFallDeaths(); Step(12); }
                break;
            case 12:   // down the third tear: back before the mast; into Hell's lava: back at the stage's start
            case 13:
            {
                if (T < 9.) break; const FVector2D Back = W->Step == 12 ? FVector2D(144050.f, 1860.f) : FVector2D(137300.f, 1800.f); const bool bBack = Ground && Chuck->GetFallDeaths() > Deaths && FVector2D::Distance(FVector2D(L), Back) < 200.;
                W->Areas += FString::Printf(TEXT(" e7_%s=%d"), W->Step == 12 ? TEXT("fall") : TEXT("lava"), bBack); if (!bBack || W->Step == 13) { Finish(bBack, TEXT("done")); return; }
                Put({141500.f, -900.f, Desert::E7G}, -90.f); Deaths = Chuck->GetFallDeaths(); Step(13);
                break;
            }
            }
            return;
        }
        if (W->Phase == 14)   // (2026-12-25) E8, the archipelago: the causeway, the pieces adrift, the wind, the wall, the leaf's leap, the ice, the shore; the ways off the line and back
        {
            static const bool bOnly = FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertE8")); static int32 Deaths = 0, Flings = 0, Leaps = 0, Lands = 0, On = -1, Stage = 0; static FVector Rel0(0.f); static float Worst = 0.f;
            auto Stop = [&]() { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetTestStickWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); Chuck->SetTestJumpHeld(false); };
            auto Finish = [&](bool Pass, const TCHAR* Why) {
                Stop(); Chuck->SetTestVortexLift(0.f, false); W->Failures += !Pass; W->Areas += FString::Printf(TEXT(" e8_ok=%d"), Pass);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E8 pass=%d step=%d leg=%d why=%s at=%s gait=%s"), Pass, W->Step, W->Leg, Why, *L.ToCompactString(), Chuck->GetGaitName());
                if (bOnly) Quit(W->Areas); else Next(3);
            };
            auto Step = [&](int32 S) { W->Step = S; W->At = Now; W->bShot = false; };
            auto Look = [&](float Yaw, float Pitch) { if (PC) PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f)); };
            auto Put = [&](const FVector& At, float Yaw) { Stop(); Chuck->ResetAtLocation(DesertWorld(At + FVector(0, 0, 42.f))); Chuck->SetActorRotation(FRotator(0.f, Yaw, 0.f)); Look(Yaw, -8.f); Chuck->Recenter(); };
            auto Snap = [&](bool bWhen, const TCHAR* Name) { if (bWhen && !W->bShot) { W->bShot = true; Shot(Name); } };
            auto Toward = [&](const FVector2D& Q, bool bRun) { Chuck->SetRunHeld(bRun); const FVector2D Dir = (Q - FVector2D(L)).GetSafeNormal(); Chuck->SetTestHoldWorld(FVector(Dir, 0.)); };
            auto Follow = [&](TArrayView<const FVector2D> Pts) { if (W->Leg >= Pts.Num()) return true; Toward(Pts[W->Leg], true); if (FVector2D::Distance(FVector2D(L), Pts[W->Leg]) < 45.) ++W->Leg; return W->Leg >= Pts.Num(); };
            const bool Ground = Chuck->GetCharacterMovement()->IsMovingOnGround();
            if (!D || D->GetMissing() || T > 60.) { Finish(false, TEXT("timeout")); return; }
            if (Now - W->Stuck > .5) { W->Stuck = Now; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E8 step=%d leg=%d t=%.1f at=%s v=%.0f gait=%s"), W->Step, W->Leg, T, *L.ToCompactString(), Chuck->GetVelocity().Size2D(), Chuck->GetGaitName()); }
            switch (W->Step)
            {
            case 0:   // what was built; alone, a round of stills
            {
                struct FView { const TCHAR* Name; FVector2D At; float Yaw, Pitch, Z; };
                static const FView Views[] = {{TEXT("f0_E8Shore"), {153000.f, 1800.f}, 6.f, -4.f, 0.f}, {TEXT("f1_E8Causeway"), {154700.f, 1980.f}, 20.f, -10.f, 905.f}, {TEXT("f2_E8Jungle"), {156300.f, 2360.f}, 0.f, 0.f, 0.f}, {TEXT("f3_E8Adrift"), {157980.f, 2400.f}, 0.f, -10.f, 0.f},
                    {TEXT("f4_E8Temple"), {159960.f, 2400.f}, 0.f, 4.f, 0.f}, {TEXT("f5_E8Wind"), {161500.f, 2250.f}, 8.f, 10.f, 0.f}, {TEXT("f6_E8Tower"), {163550.f, 2400.f}, 0.f, -10.f, Desert::E8WallZ}, {TEXT("f7_E8Wall"), {164900.f - 200.f, 2390.f}, 0.f, -8.f, Desert::E8WallZ},
                    {TEXT("f8_E8Leaf"), {165750.f, 2390.f}, 0.f, -14.f, Desert::E8WallZ}, {TEXT("f9_E8Castle"), {165000.f, 1300.f}, 110.f, 12.f, 0.f}, {TEXT("fa_E8Ice"), {168500.f, 2400.f}, 0.f, 0.f, 0.f}, {TEXT("fb_E8IceBack"), {169300.f, 2300.f}, 180.f, 8.f, 0.f},
                    {TEXT("fc_E8Last"), {171150.f, 2000.f}, 0.f, -8.f, 957.f}, {TEXT("fd_E8LastShore"), {173200.f, 2000.f}, 0.f, 0.f, 0.f}, {TEXT("fe_E8Rift"), {176300.f, 1900.f}, 4.f, 6.f, 0.f}, {TEXT("ff_E8Fey"), {158150.f, 5750.f}, 85.f, 0.f, 959.f},
                    {TEXT("fg_E8Deck"), {169600.f, -1200.f}, -115.f, 6.f, 0.f}, {TEXT("fh_E8Road"), {157000.f, 1500.f}, -88.f, -2.f, 0.f}, {TEXT("fi_E8Hell"), {164000.f, 1100.f}, -92.f, 2.f, 0.f}, {TEXT("fj_E8Wild"), {169300.f, 3500.f}, 80.f, 4.f, 0.f}, {TEXT("fk_E8WestSide"), {157900.f, 1700.f}, -30.f, -10.f, 0.f}, {TEXT("fl_E8Under"), {161900.f, 1300.f}, -40.f, -30.f, 0.f}};
                const int32 I = W->Leg / 2;
                if (!bOnly || I >= UE_ARRAY_COUNT(Views))
                {
                    const bool bBuilt = D->IsE8Built(); W->Areas += FString::Printf(TEXT(" e8_built=%d"), bBuilt); if (!bBuilt) { Finish(false, TEXT("built")); return; }
                    Put({153000.f, 1800.f, Desert::E7G}, 0.f); W->Leg = 0; Step(1); break;
                }
                if (W->Leg % 2 == 0) { const FView& V = Views[I]; Put(FVector(V.At, (V.Z > 0.f ? V.Z : Desert::E8Ground(V.At.X, V.At.Y)) + 6.f), V.Yaw); Look(V.Yaw, V.Pitch); ++W->Leg; W->At = Now; } else if (T > 2.2) { Shot(Views[I].Name); ++W->Leg; W->At = Now; }
                break;
            }
            case 1:   // over the causeway onto the jungle's island, to its brink
            {
                if (T < .5) break; static const FVector2D Pts[] = {{153900, 1810}, {154700, 1980}, {155300, 2280}, {156150, 2360}, {157000, 2400}, {157940, 2400}};
                Snap(L.X > 154900., TEXT("g0_E8Cross")); if (L.Z < 850.) { Finish(false, TEXT("causeway_fell")); return; }
                if (Follow(Pts)) { Stop(); W->Areas += TEXT(" e8_causeway=1"); On = -1; Stage = 0; Step(2); }
                break;
            }
            case 2:   // piece to piece, each jump timed to where the next one will be; the second time over, the last three
            {
                const bool bSecond = L.X > 170000.; const int32 First = bSecond ? 4 : 0, Last = bSecond ? 6 : 3; const double Shore0 = bSecond ? 171300. : 158100., Shore1 = bSecond ? 172740. : 159865., Lane = bSecond ? 2000. : 2400.; const float C = D->GetE8Clock();
                const bool bOnPiece = On >= First; auto Mid = [&](int32 K, float Ahead) { return K < First ? FVector(Shore0 - 130., Lane, 0.) : K > Last ? FVector(Shore1 + 130., Lane, 0.) : Desert::E8Drift(K, C + Ahead); };
                const int32 Me = bOnPiece ? On : First - 1, To = Me + 1; const FVector Mine = Mid(Me, 0.f), Next_ = Mid(To, 0.f);
                if (L.Z < 860.) { Finish(false, TEXT("adrift_fell")); return; }
                if (Stage == 0)   // stand well back on this one, over the lane the next will cross; go when it will be near
                {
                    const FVector2D Wait(Mine.X - 70., Mine.Y + FMath::Clamp(Next_.Y - Mine.Y, -60., 60.)); if (FVector2D::Distance(Wait, FVector2D(L)) > 22.) Toward(Wait, false); else Chuck->SetTestHoldWorld(FVector::ZeroVector);
                    const FVector M1 = Mid(Me, .95f), N1 = Mid(To, 1.35f); const double Gap = (N1.X - 130.) - (M1.X + 130.); if (Ground && T > .6 && L.X < Mine.X - 30. && Gap < 82. && FMath::Abs(N1.Y - M1.Y) < 95.) { Stage = 1; Step(2); }
                }
                else
                {
                    const FVector N1 = Mid(To, .4f); Chuck->SetRunHeld(true); const double Yt = Ground && Stage == 1 ? FMath::Clamp(N1.Y, Mine.Y - 95., Mine.Y + 95.) : N1.Y; Chuck->SetTestHoldWorld(FVector(1, FMath::Clamp((Yt - L.Y) / 60., -.8, .8), 0.));
                    if (Stage == 1 && Ground && L.X > Mine.X + 108.) { Chuck->JumpPressed(); Stage = 2; if (To == 1) Shot(TEXT("g1_E8Adrift")); if (To == 5) Shot(TEXT("g7_E8Last")); }
                    else if (Stage == 2 && Ground && L.X > Next_.X - 145.) { Stop(); Stage = 0; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E8 landed=%d rel=%s"), To, *(L - Next_).ToCompactString());
                        if (To > Last) { W->Areas += bSecond ? TEXT(" e8_last=1") : TEXT(" e8_adrift=1"); W->Leg = 0; Step(bSecond ? 9 : 4); } else { On = To; if (To == 0) { Rel0 = L - Next_; Worst = 0.f; Step(3); } else Step(2); } }
                    else if (T > 6.) Finish(false, TEXT("adrift"));
                }
                break;
            }
            case 3:   // stood on the first: it carries him, and he does not walk
            {
                const FVector Rel = L - Desert::E8Drift(0, D->GetE8Clock()); static float TurnYaw = 0.f; static FVector TurnRel; static bool bStood = false; if (T < .8) { Rel0 = Rel; bStood = false; break; }
                if (T < 5.) { Worst = FMath::Max(Worst, float(FVector::Dist2D(Rel, Rel0))); break; }
                if (!bStood) { bStood = true; TurnRel = Rel; TurnYaw = Chuck->GetActorRotation().Yaw; }   // (then a turn about on the spot: it carries him through that too)
                Chuck->SetTestHoldWorld(T < 5.12 ? -FRotator(0, TurnYaw, 0).Vector() : FVector::ZeroVector); if (T < 6.6) break;
                const float Slip = float(FVector::Dist2D(Rel, TurnRel)); const bool bTurn = Slip < 14.f && FMath::Abs(FMath::FindDeltaAngleDegrees(TurnYaw, float(Chuck->GetActorRotation().Yaw))) > 60.f; W->Areas += FString::Printf(TEXT(" e8_turn=%d turn_slip=%.1f"), bTurn, Slip); if (!bTurn) { Finish(false, TEXT("turn")); return; }
                const bool bCarry = Worst < 6.f && FCString::Strcmp(Chuck->GetGaitName(), TEXT("Idle")) == 0; W->Areas += FString::Printf(TEXT(" e8_carry=%d slip=%.1f"), bCarry, Worst); if (!bCarry) { Finish(false, TEXT("carry")); return; } Step(2);
                break;
            }
            case 4:   // over the temple's floor to its brink, and up on the wind
            {
                if (Chuck->IsInVortex()) { Flings = Chuck->GetVortexFlings(); Step(5); break; } static const FVector2D Pts[] = {{160800, 2400}, {162300, 2400}, {162680, 2400}}; Follow(Pts); if (L.Z < 850.) Finish(false, TEXT("wind_missed"));
                break;
            }
            case 5:   // up; pushed out of its side toward the tower
                Chuck->SetTestVortexLift(1.f); Chuck->SetTestHoldWorld(L.Z > Desert::E8WallZ - 60. || !Chuck->IsInVortex() ? FVector(1, 0, 0) : FVector::ZeroVector); Snap(L.Z > 1500., TEXT("g2_E8Wind"));
                if (Ground) { const bool bOn = Chuck->GetVortexFlings() == Flings + 1 && L.Z > Desert::E8WallZ && L.X > 163440.; Stop(); Chuck->SetTestVortexLift(0.f, false); W->Areas += FString::Printf(TEXT(" e8_wind=%d"), bOn); if (!bOn) { Finish(false, TEXT("fling")); return; } W->Leg = 0; Step(6); }
                break;
            case 6:   // along the wall over its breaks, through the leaf
            {
                if (T < .5) break; static const double Edges[] = {164860., 165500.}; Toward({L.X + 300., L.X < 164500. ? FMath::Lerp(L.Y, 2385., .5) : 2385.}, true); if (L.Z < Desert::E8WallZ - 60.) { Finish(false, TEXT("wall_fell")); return; }
                if (W->Leg < 2 && Ground && L.X > Edges[W->Leg] - 20.) { Chuck->JumpPressed(); if (!W->Leg) Shot(TEXT("g3_E8Break")); ++W->Leg; }
                if (L.X > 166000.) { const bool bLit = Chuck->IsStaminaLocked(); W->Areas += FString::Printf(TEXT(" e8_wall=1 e8_leaf=%d"), bLit); if (!bLit) { Finish(false, TEXT("leaf")); return; } Leaps = D->GetE8Leaps(); Lands = D->GetE8Landings(); Step(7); }
                break;
            }
            case 7:   // off its end
                Toward({L.X + 300., 2400.}, true); if (!W->Leg) break; if (W->Leg == 2 && Ground && L.X > 166580.) { Chuck->JumpPressed(); W->Leg = 3; } Snap(W->Leg == 3 && L.X > 167100., TEXT("g4_E8Leap"));
                if (W->Leg == 3 && Ground && L.X > 166650.) { W->Leg = 4; W->At = Now; Stop(); } if (W->Leg == 4) Chuck->SetTestHoldWorld(FVector::ZeroVector);
                if (W->Leg == 4 && Now - W->At > .3) { const bool bOn = D->GetE8Leaps() == Leaps + 1 && D->GetE8Landings() == Lands + 1; Stop(); W->Areas += FString::Printf(TEXT(" e8_leap=%d"), bOn); if (!bOn) { Finish(false, TEXT("leap")); return; } W->Leg = 0; Step(8); } else if (L.Z < 850.) Finish(false, TEXT("leap_fell"));
                break;
            case 8:   // over the ice and its causeway to the last pieces
            {
                static const FVector2D Pts[] = {{169000, 2400}, {170050, 2400}, {170600, 2300}, {170950, 2060}, {171120, 2005}}; if (L.Z < 860.) { Finish(false, TEXT("ice_fell")); return; } if (Follow(Pts)) { Stop(); On = -1; Stage = 0; Step(2); }
                break;
            }
            case 9:   // up the last shore, to look at the light
            {
                static const FVector2D Pts[] = {{174000, 2000}, {175300, 1960}, {176200, 1900}}; if (Follow(Pts)) { Stop(); W->Areas += TEXT(" e8_line=1"); W->Leg = 0; Put({164650.f, 2200.f, 955.f}, 90.f); Step(10); }
                break;
            }
            case 10:   // the banner up the castle's wall, for a fall inside it
                if (T < .5) break; Chuck->SetTestHoldWorld({0, 1, 0}); Snap(Chuck->IsOnLadder() && L.Z > 1200., TEXT("g5_E8Banner")); if (Ground && !Chuck->IsOnLadder() && L.Z > Desert::E8WallZ) { W->Areas += TEXT(" e8_climb=1"); Put({157100.f, 3150.f, 935.f}, 90.f); W->Leg = 0; Step(11); }
                break;
            case 11:   // off the line: out to the Feywild's grove, and to the deck
            case 12:
            {
                if (T < .5) break; static const FVector2D A[] = {{157140, 3550}, {157250, 4000}, {157490, 4400}, {157800, 4850}, {158040, 5350}, {158200, 5800}, {158250, 6300}}, B[] = {{169030, 900}, {169100, 500}, {169270, 40}, {169450, -400}, {169550, -850}, {169600, -1300}, {169750, -1650}}; if (L.Z < 850.) { Finish(false, TEXT("side_fell")); return; }
                if (W->Step == 11 ? Follow(A) : Follow(B)) { Stop(); W->Areas += W->Step == 11 ? TEXT(" e8_grove=1") : TEXT(" e8_deck=1"); W->Leg = 0; if (W->Step == 11) { Put({169000.f, 1350.f, 955.f}, -90.f); Step(12); } else { Deaths = Chuck->GetFallDeaths(); Put({161000.f, -400.f, 940.f}, -90.f); Step(13); } }
                break;
            }
            case 13:   // off the temple into the Sea: back on its floor before the wind
            {
                if (T < 9.) break; const bool bBack = Ground && Chuck->GetFallDeaths() > Deaths && FVector2D::Distance(FVector2D(L), FVector2D(160500., 2400.)) < 200.; W->Areas += FString::Printf(TEXT(" e8_fall=%d"), bBack); if (!bBack) { Finish(false, TEXT("fall")); return; }
                Deaths = Chuck->GetFallDeaths(); Put({166150.f, 2400.f, Desert::E8WallZ}, 0.f); W->Leg = 0; Step(14);
                break;
            }
            case 14:   // the same leap with no leaf in him: short, and back up on the tower
            {
                if (T < .5 || (!W->Leg && Chuck->IsStaminaLocked() && T < 50.)) break; if (!W->Leg) { W->Leg = 1; Leaps = D->GetE8Leaps(); } if (W->Leg < 2) Toward({L.X + 300., 2400.}, true); if (W->Leg == 1 && Ground && L.X > 166580.) { Chuck->JumpPressed(); W->Leg = 2; W->At = Now; }
                if (W->Leg == 2 && T > .6) Chuck->SetTestHoldWorld(T < 3. ? FVector(1, 0, 0) : FVector::ZeroVector); if (W->Leg != 2 || T < 10.) break;
                const bool bShort = D->GetE8Leaps() == Leaps && Ground && Chuck->GetFallDeaths() > Deaths && FVector2D::Distance(FVector2D(L), FVector2D(163700., 2400.)) < 250.; W->Areas += FString::Printf(TEXT(" e8_short=%d"), bShort); Finish(bShort, TEXT("done")); return;
            }
            }
            return;
        }
        if (W->Phase == 15)   // (2026-12-25) the last fight, its own launch (-ChuckDesertTrio): onto the floor, the clock run through as it is played, him moved to where each thing it promises can be seen
        {
            ADesertTrio* Trio = ADesertTrio::Get(World); ATempleSanctumBattle* B = Trio ? Trio->GetBattle() : nullptr;
            static int32 Deaths = 0, Touch0 = 0, Snaps = 0, Turned = -1, FpsN = 0; static float Clock0 = 0.f, WorstGap = 0.f; static double FpsT = 0.; static bool bFront = false, bRift = false, bTouch = false, bDeath = false;
            auto Stop = [&]() { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); };
            auto Look = [&](float Yaw, float Pitch) { if (PC) PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f)); };
            auto Put = [&](const FVector& At, float Yaw, float Pitch = -6.f) { Stop(); Chuck->ResetAtLocation(DesertWorld(At + FVector(0, 0, 42.f))); Chuck->SetActorRotation(FRotator(0.f, Yaw, 0.f)); Look(Yaw, Pitch); Chuck->Recenter(); };
            auto Step = [&](int32 S) { W->Step = S; W->At = Now; W->bShot = false; };
            auto Finish = [&](bool Pass, const TCHAR* Why)
            {
                Stop(); W->Failures += !Pass; if (FpsT > 0.) W->Fps = float(FpsN / FpsT); W->Areas += FString::Printf(TEXT(" trio_ok=%d"), Pass);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRIO pass=%d step=%d why=%s clock=%.1f at=%s"), Pass, W->Step, Why, Trio ? Trio->GetClock() : -9.f, *L.ToCompactString()); Quit(W->Areas);
            };
            if (Chuck->IsInDesertBlast() && W->Step != 14) { Finish(false, TEXT("blast_early")); return; }
            if (!Trio || !D || T > 200.) { Finish(false, TEXT("timeout")); return; }
            const float C = Trio->GetClock(); const bool Ground = Chuck->GetCharacterMovement()->IsMovingOnGround();
            if (W->Step >= 3 && W->Step < 12) { ++FpsN; FpsT = Now - Clock0; }
            // stills as it goes: the clock's second, and where he stands and looks for it (none: where he is)
            struct FView { float At; const TCHAR* Name; float Yaw, Pitch; };
            static const FView Views[] = {{2.f, TEXT("t02_Opening"), 0, -4}, {9.f, TEXT("t03_Horde"), 8, -5}, {16.5f, TEXT("u01_Archers"), 38, 1}, {21.f, TEXT("t04_Early"), 180, -6}, {38.f, TEXT("t05_WestGoing"), 200, -10}, {46.f, TEXT("t06_Midpoint"), 160, -8}, {50.f, TEXT("u02_Catapult"), -44, 0}, {56.9f, TEXT("u03_Rock"), -30, 4}, {67.6f, TEXT("t07_RiftTakes"), 95, -6}, {74.f, TEXT("u04_FromEast"), 188, 0}, {87.f, TEXT("u05_Coming"), 999, 8}, {91.f, TEXT("u06_Pass"), 999, 4}, {93.f, TEXT("u07_Burning"), 185, -2}, {98.5f, TEXT("u08_Descent"), 999, 8}, {102.f, TEXT("u09_Down"), 999, 4}, {104.6f, TEXT("u10_Balls"), 999, 0}, {109.f, TEXT("u11_Climb"), 999, 10}, {117.f, TEXT("u12_Again"), 999, 10}, {118.1f, TEXT("u15_Glow"), 999, -14}, {121.5f, TEXT("u16_Embers"), 999, -14}, {126.f, TEXT("u17_Soot"), 999, -14}, {130.f, TEXT("u13_Down2"), 999, 4}, {135.f, TEXT("u14_Balls2"), 999, 0}, {158.f, TEXT("t11_Resolution"), 0, 2}, {171.f, TEXT("t13_Caught"), 10, 4}, {178.f, TEXT("t14_Held"), 10, 6}};
            static const bool bBlastOnly = FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertBlast"));   // (2026-12-25: straight to its end)
            if (W->Step >= 3 && W->Step < 12 && Snaps < UE_ARRAY_COUNT(Views)) { const FView& V = Views[Snaps]; if (C > V.At - 1.2f && Ground && Turned != Snaps) { Turned = Snaps; float Yw = V.Yaw; if (Yw > 900.f) { const ADesertSiege* Sg = Trio->GetSiege(); Yw = Sg && Sg->GetDragon() ? float((Sg->GetDragon()->GetActorLocation() - Chuck->GetActorLocation()).Rotation().Yaw) : 0.f; } Chuck->SetActorRotation(FRotator(0.f, Yw, 0.f)); Look(Yw, V.Pitch); Chuck->Recenter(); } if (C >= V.At) { Shot(V.Name); ++Snaps; } }
            if (Now - W->Stuck > 5.) { W->Stuck = Now; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRIO step=%d clock=%.1f at=%s plates=%d up=%d charges=%d fallen=%d sanity=%d fps=%.0f"), W->Step, C, *L.ToCompactString(), Trio->GetCells(), B ? B->GetUp() : -1, B ? B->GetCharges() : -1, B ? B->GetFallen() : -1, Chuck->GetSanity(), FpsT > 0. ? FpsN / FpsT : 0.); }
            switch (W->Step)
            {
            case 0: W->Areas += FString::Printf(TEXT(" trio_built=%d"), Trio->IsBuilt()); if (!Trio->IsBuilt()) { Finish(false, TEXT("built")); return; } Put({175900.f, 1950.f, 980.f}, 2.f, 1.f); Step(1); break;
            case 1:   // from the last shore: the whole of it; the fight's things streamed in
                if (T > 3. && !W->bShot) { W->bShot = true; Shot(TEXT("t00_FromShore")); } if (T > 4. && T < 4.1) Look(30.f, 8.f); if (T > 6. && Snaps == 0) { Snaps = -1; Shot(TEXT("t01_Crags")); }
                if (T > 7. && B && B->IsReady()) { Snaps = 0; Deaths = Chuck->GetFallDeaths(); Step(bBlastOnly ? 13 : 2); } else if (T > 40.) { Finish(false, TEXT("not_ready")); return; } break;
            case 2:   // over the join and on: his foot on the floor starts it
                Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(1, 0, 0)); if (L.Z < 900.) { Finish(false, TEXT("join_fell")); return; }
                if (C >= 0.f && L.X > 178100.) { Stop(); Clock0 = float(Now); W->Areas += TEXT(" trio_start=1"); Step(3); } else if (T > 15.) { Finish(false, TEXT("no_start")); return; } break;
            case 3:   // in an orc's way: it costs him
            {
                if (C < 10.5f) break; if (!B) { Finish(false, TEXT("no_battle")); return; }
                if (!W->bShot || (T > W->Leg * 1.5 && W->Leg < 12 && !bTouch))
                {
                    if (!W->bShot) { Touch0 = B->GetHordeTouches(); W->Leg = 0; } W->bShot = true; ++W->Leg; W->At = W->Leg == 1 ? Now : W->At;
                    for (const auto& F : B->Foes()) if (F.IsValid() && F->IsStanding() && F->GetVelocity().Size2D() > 120.) { const FVector To = DesertLocal(F->GetActorLocation() + F->GetVelocity().GetSafeNormal2D() * 190.f); if (!Trio->OpenAt(DesertWorld(To), 40.f)) { Put({To.X, To.Y, 976.}, 180.f); break; } }
                }
                bTouch = B->GetHordeTouches() > Touch0; if (!bTouch && W->Leg < 12) break; W->Areas += FString::Printf(TEXT(" trio_touch=%d"), bTouch); if (!bTouch) { Finish(false, TEXT("touch")); return; } W->Leg = 0; Put({177900.f, 2350.f, 976.f}, 180.f); Deaths = Chuck->GetFallDeaths(); Step(4); break;
            }
            case 4:   // on the west of it as the Sea comes: the plates round his go first, his last, and he with it; back in the middle, the clock not turned back
                if (Chuck->GetFallDeaths() == Deaths) { if (C > 40.f && !bFront) bFront = Ground && Trio->GetEatenWest() >= 12; if (C > 75.f) { Finish(false, TEXT("front")); return; } WorstGap = C; break; }
                if (!Ground || L.X < 179800. || Chuck->IsAstral()) { if (C > 85.f) { Finish(false, TEXT("no_return")); return; } break; }
                bDeath = Trio->IsRunning() && C > WorstGap; W->Areas += FString::Printf(TEXT(" trio_front=%d trio_death=%d"), bFront, bDeath); if (!bFront || !bDeath) { Finish(false, TEXT("death")); return; } Step(5); break;
            case 5:   // at the easternmost plate of a row when the rift takes the next: not his
                if (T < .5) break; if (!W->bShot) { W->bShot = true; Put({C < 64.f ? 183350.f : 182850.f, 850.f, 976.f}, 95.f); W->Leg = C < 64.f ? 3 : 4; } if (Trio->GetBeat() < W->Leg || C < Trio->BeatAt(W->Leg) + 7.f) break;
                bRift = Ground && L.Z > 950. && Trio->GetUnderHim() == 0 && Trio->GetEatenEast() >= 14; W->Areas += FString::Printf(TEXT(" trio_rift=%d"), bRift); if (!bRift) { Finish(false, TEXT("rift")); return; } Step(7); break;
            case 7:   // the siege: he stands in the open as the dragon's second line comes over him, and it burns him
            {
                ADesertSiege* Sg = Trio->GetSiege(); if (!Sg || !Sg->GetDragon()) { Finish(false, TEXT("no_siege")); return; } if (C < 97.f) break; if (Chuck->GetSanity() < 4) Chuck->SetSanity(AChuckCharacter::MaxSanity);
                if (!W->bShot) { W->bShot = true; Put({180900.f, 2050.f, 976.f}, 180.f); W->Leg = Sg->GetFireHits(); }
                if (Sg->GetFireHits() > W->Leg) { W->Areas += TEXT(" siege_burnt_him=1"); W->Leg = 0; Step(8); } else if (C > 140.f) { Finish(false, TEXT("no_fire_hit")); return; } break;
            }
            case 8:   // the third: he sees the ground glow and gets off it to one side
            {
                ADesertSiege* Sg = Trio->GetSiege(); static int32 Fire0 = 0; static FVector Run = FVector::ZeroVector; if (Chuck->GetSanity() < 4) Chuck->SetSanity(AChuckCharacter::MaxSanity);
                if (W->Leg == 0 && (Sg->GetDragon()->GetPasses() >= 3 || (Sg->GetDragon()->GetLandings() >= 2 && Sg->GetDragon()->GetFlight() == ADesertRedDragon::EFlight::Ground && Sg->GetDragon()->GetFlightTime() > ADesertRedDragon::GroundSeconds - .5f))) { W->Leg = 1; Put({180900.f, 2050.f, 976.f}, 180.f); }
                if (W->Leg == 1 && Sg->IsAlight(FVector2D(L), 10.f, true)) { W->Leg = 2; Fire0 = Sg->GetFireHits(); const FVector2D Pd = Sg->GetDragon()->GetPassDir(), Off = FVector2D(L) - Sg->GetDragon()->GetPassThrough(); Run = FVector(-Pd.Y, Pd.X, 0.) * (FVector2D::CrossProduct(Pd, Off) >= 0. ? 1. : -1.); W->At = Now; }
                if (W->Leg == 2) { if (T < 1.15) { Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(Run); } else Stop(); if (T > 3.5) { const bool bDodge = Sg->GetFireHits() == Fire0; W->Areas += FString::Printf(TEXT(" siege_dodge=%d"), bDodge); if (!bDodge) { Finish(false, TEXT("dodge")); return; } Put({182330.f, 2850.f, 976.f}, 180.f); W->Leg = 0; Step(6); break; } }
                if (C > 163.f) { Finish(false, TEXT("no_third_pass")); return; } break;
            }
            case 6:   // on the shelf behind the fighter, to just before the end
            {
                if (C < ADesertTrio::HoldAt - 1.f) break; if (!B) { Finish(false, TEXT("battle_gone")); return; }
                const bool bShelf = Trio->IsShelfWhole(), bTaken = Trio->GetEatenWest() == 50 && Trio->GetEatenEast() >= 24, bChurn = Trio->GetChurns() >= 60 && Trio->GetWorldsUnderfoot() >= 4, bFight = B->GetFallen() >= 25 && B->GetPeakUp() >= 5 && B->GetArrowsFlying() >= 0, bHold = !Trio->IsHordeOn() && Trio->GetSwell() > .8f && Trio->IsRunning() && Trio->GetUnderHim() == 0 && World->GetAuthGameMode<ADockGameMode>()->CountMusicPlaying() == 1 /* (its track, through all that noise) */;
                W->Areas += FString::Printf(TEXT(" trio_shelf=%d trio_taken=%d trio_churn=%d trio_fight=%d trio_hold=%d trio_west=%d trio_east=%d trio_churns=%d trio_worlds=%d trio_charges=%d trio_fallen=%d trio_peak=%d trio_lost=%d trio_plates=%d trio_deaths=%d"), bShelf, bTaken, bChurn, bFight, bHold, Trio->GetEatenWest(), Trio->GetEatenEast(), Trio->GetChurns(), Trio->GetWorldsUnderfoot(), B->GetCharges(), B->GetFallen(), B->GetPeakUp(), B->GetHordeLost(), Trio->GetCells(), Chuck->GetFallDeaths());
                const ADesertSiege* Sg = Trio->GetSiege(); const bool bSiege = Sg->GetPosted() == 5 && Sg->GetShots() >= 25 && Sg->GetRocks() >= 8 && Sg->GetRolled() >= 7 && Sg->IsWreck() && Sg->GetBurned() >= 3 && Sg->GetBalls() >= 20 && Sg->GetDragon()->GetPasses() == 3 && Sg->GetDragon()->GetLandings() >= 2 && !Sg->GetDragon()->IsShown();
                W->Areas += FString::Printf(TEXT(" siege_ok=%d siege_posted=%d siege_shots=%d siege_rocks=%d siege_rolled=%d siege_wreck=%d siege_burned=%d siege_balls=%d siege_passes=%d siege_landings=%d siege_gone=%d siege_fire_hits=%d siege_ball_hits=%d siege_rock_hits=%d siege_arrow_hits=%d"), bSiege, Sg->GetPosted(), Sg->GetShots(), Sg->GetRocks(), Sg->GetRolled(), Sg->IsWreck(), Sg->GetBurned(), Sg->GetBalls(), Sg->GetDragon()->GetPasses(), Sg->GetDragon()->GetLandings(), !Sg->GetDragon()->IsShown(), Sg->GetFireHits(), Sg->GetBallHits(), Sg->GetRockHits(), Sg->GetArrowHits());
                if (!bShelf || !bTaken || !bChurn || !bFight || !bHold || !bSiege) { Finish(false, TEXT("end")); return; } Put({173500.f, 2000.f, 980.f}, 0.f); Step(12); break;
            }
            case 12:   // gone back to the last shore: it is all as it was
            {
                if (T < 2.) break; const bool bAgain = !Trio->IsRunning() && Trio->GetCells() == ADesertTrio::Nx * ADesertTrio::Ny && B && B->GetUp() == 0; W->Areas += FString::Printf(TEXT(" trio_again=%d"), bAgain); if (!bAgain) { Finish(false, TEXT("again")); return; } Put({175900.f, 1950.f, 980.f}, 2.f, 1.f); Step(13); break;
            }
            case 13:   // and on to it once more, the clock moved on to its last quarter of a minute
                if (T < 1.) break; Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(1, 0, 0)); if (L.Z < 900. || T > 15.) { Finish(false, TEXT("again_start")); return; }
                if (C >= 0.f && L.X > 178100.) { Trio->SkipTo(bBlastOnly ? 172.f : 168.f); Put({180350.f, 2350.f, 976.f}, 10.f, 2.f); Step(14); } break;
            case 14:   // the blast takes him: from here the scene is its own test, on into the docks (DesertBlast.cpp)
            {
                if (T > 30.) { Finish(false, TEXT("no_blast")); return; } if (!Chuck->IsInDesertBlast()) break; const bool bHeld = Trio->IsHeld() && Trio->IsApart(); W->Areas += FString::Printf(TEXT(" trio_blast=%d"), bHeld); if (!bHeld) { Finish(false, TEXT("blast")); return; }
                W->bDone = true; if (FpsT > 0.) W->Fps = float(FpsN / FpsT); W->Areas += TEXT(" trio_ok=1"); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRIO pass=1 step=14 why=blast clock=%.1f"), C);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TEST failures=%d samples=0 lines=0 seen=0 slide=0.0 reached=0 mesas=%d triangles=%d missing=%d fps=%.1f longest_frame=%.2f seconds=%.0f %s"), W->Failures, D->GetMesas(), D->GetTriangles(), D->GetMissing(), W->Fps, W->Longest, Now - W->Began, *W->Areas); return;
            }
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
                // (slice 2) the areas
                {TEXT("40_Camp"), FVector2D(1400.f, 11800.f), 95.f, -6.f}, {TEXT("41_CampTents"), FVector2D(-1500.f, 13500.f), 40.f, -5.f}, {TEXT("42_CampFire"), FVector2D(3400.f, 12800.f), 120.f, -14.f},
                {TEXT("43_Oasis"), FVector2D(-12400.f, 1600.f), 180.f, -6.f}, {TEXT("44_OasisPool"), FVector2D(-15400.f, -400.f), 95.f, -10.f}, {TEXT("45_OasisPalms"), FVector2D(-17600.f, 3000.f), -20.f, -2.f},
                {TEXT("46_RuinGate"), FVector2D(-1460.f, -10400.f), -90.f, 4.f}, {TEXT("47_RuinCourt"), FVector2D(400.f, -14600.f), -110.f, -2.f}, {TEXT("48_RuinPillars"), FVector2D(1200.f, -15800.f), 200.f, 8.f},
                {TEXT("49_Arch"), FVector2D(1200.f, -3200.f), -55.f, 6.f}, {TEXT("49b_Hoodoos"), FVector2D(3000.f, -2400.f), -40.f, 4.f},
                // (slice 3) E1
                {TEXT("64_E1WayIn"), FVector2D(22200.f, 350.f), 45.f, 2.f}, {TEXT("65_E1Tear"), FVector2D(29500.f, 4300.f), 10.f, -14.f}, {TEXT("66_E1SlabWest"), FVector2D(28300.f, 1500.f), 15.f, -4.f},
                {TEXT("67_E1OnSlab"), FVector2D(29700.f, 2025.f), 0.f, -6.f}, {TEXT("68_E1Down"), FVector2D(30600.f, 2450.f), 80.f, -50.f}, {TEXT("69_E1Back"), FVector2D(33400.f, 2300.f), 185.f, -3.f},
                {TEXT("69b_E1Ruins"), FVector2D(24300.f, 3300.f), 40.f, -4.f}, {TEXT("69c_E1South"), FVector2D(29300.f, -1800.f), 20.f, -8.f},
                // (2026-12-17) E2
                {TEXT("71_E2Jungle"), FVector2D(48525.f, 4500.f), 60.f, -2.f}, {TEXT("72_E2Stream"), FVector2D(49825.f, 3000.f), 70.f, -6.f}, {TEXT("73_E2Road"), FVector2D(47525.f, -1100.f), 180.f, -4.f},
                {TEXT("74_E2Scar"), FVector2D(53225.f, -600.f), 0.f, -12.f}, {TEXT("74b_E2ScarNear"), FVector2D(54100.f, -600.f), 0.f, -14.f}, {TEXT("74c_E2JungleEdge"), FVector2D(46900.f, 1500.f), 40.f, -8.f}, {TEXT("75_E2Ruins"), FVector2D(51225.f, -2300.f), 0.f, -2.f}, {TEXT("76_E2Back"), FVector2D(57525.f, 1800.f), 180.f, -2.f},
                {TEXT("77_E2Into"), FVector2D(42325.f, 1800.f), 15.f, 0.f},
                // (2026-12-19) E3
                {TEXT("85_E3Into"), FVector2D(62900.f, 1800.f), 10.f, -2.f}, {TEXT("86_E3Grove"), FVector2D(66500.f, 3900.f), 20.f, -4.f}, {TEXT("87_E3Pool"), FVector2D(69600.f, 2500.f), 40.f, -10.f},
                {TEXT("88_E3Rift"), FVector2D(73500.f, 3600.f), -30.f, -14.f}, {TEXT("89_E3Islands"), FVector2D(73300.f, 2300.f), -20.f, -12.f}, {TEXT("89b_E3Back"), FVector2D(76900.f, 2200.f), 190.f, -6.f},
                {TEXT("89c_E3South"), FVector2D(70000.f, -2500.f), 30.f, -4.f},
            };
            // (2026-12-24, the second sand set) the wind's tails seen across the wind: a big boulder's, a small one's, a bush's; a scoured
            // hollow's gravel; the arrival dune's slipface from its foot
            static TArray<FView> Sands;
            if (!Sands.Num() && D)
            {
                static const TCHAR* Names[] = {TEXT("93_TailBig"), TEXT("93b_TailMid"), TEXT("93c_TailBush")}; const float Want[] = {150.f, 70.f, 33.f}; const FVector2D Wd = Desert::Wind(), Qd(-Wd.Y, Wd.X);
                for (int32 K = 0; K < 3; ++K)
                {
                    float Best = 1e9f; FVector Pick(0.f); for (const FVector& Q : D->GetTailsBuilt()) if (Desert::Walk(Q.X, Q.Y) > (K == 2 ? 300.f : -300.f) && Q.X < 9000.f) { const float S = FMath::Abs(Q.Z - Want[K]); if (S < Best) { Best = S; Pick = Q; } }
                    const FVector2D Mid = FVector2D(Pick) + Wd * Pick.Z * 3.f; const bool bFlip = Desert::Walk(Mid.X + Qd.X * 400.f, Mid.Y + Qd.Y * 400.f) < Desert::Walk(Mid.X - Qd.X * 400.f, Mid.Y - Qd.Y * 400.f);
                    const FVector2D At = Mid + Qd * (bFlip ? -1.f : 1.f) * (110.f + Pick.Z * 2.2f), To = Mid - At; Sands.Add({Names[K], At, static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X))) + 18.f, -14.f});
                }
                float Low = 0.f; FVector2D Hollow(0.f, 0.f);
                for (float X = -7000.f; X < 7000.f; X += 150.f) for (float Y = -6500.f; Y < 6500.f; Y += 150.f)
                {
                    if (Desert::Walk(X, Y) < 600.f) continue; const float Z = Desert::SandZ(X, Y), K = .5f * (Desert::SandZ(X - 300.f, Y) + Desert::SandZ(X + 300.f, Y)) - Z; const float G = FMath::Abs(Desert::SandZ(X, Y + 150.f) - Z);
                    if (K > Low && K < 60.f && G < 12.f) { Low = K; Hollow = FVector2D(X, Y); }
                }
                Sands.Add({TEXT("94_Hollow"), Hollow, 100.f, -22.f}); Sands.Add({TEXT("94b_Slipface"), FVector2D(-4300.f, 2050.f), 165.f, 4.f});
                UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SANDVIEWS tails=%d hollow=%s k=%.0f"), D->GetTails(), *Hollow.ToString(), Low);
            }
            const int32 I = W->Step / 2, Ns = Sands.Num(); if (I >= UE_ARRAY_COUNT(Views) + Ns) { Quit(W->Areas); return; }
            const FView& V = I < Ns ? Sands[I] : Views[I - Ns];
            // (-ChuckDesertViews=93,94: only the stills whose names begin so, for a quick look)
            static const TArray<FString> Only = []() { FString A; TArray<FString> P; if (FParse::Value(FCommandLine::Get(), TEXT("ChuckDesertViews="), A, false)) A.ParseIntoArray(P, TEXT(",")); return P; }();
            if (Only.Num() && !Only.ContainsByPredicate([&](const FString& P) { return FString(V.Name).StartsWith(P); })) { W->Step += 2; return; }
            if (W->Step % 2 == 0) { Stand(V.At, V.Yaw, V.Pitch); W->Step++; W->At = Now; return; }
            if (T > 2.2) { Shot(V.Name); W->Step++; W->At = Now; }
            return;
        }
    }, .02f, true);
}
