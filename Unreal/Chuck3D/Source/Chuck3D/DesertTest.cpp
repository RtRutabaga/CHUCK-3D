// -ChuckChultTest -ChuckDesertTest (Claude, 2026-12-16; docs/regions/COLLIDED-DESERT.md, slice 1): he arrives as he would through the
// cabin's portal and comes down the arrival dune's slipface; the sightline audit (nothing of the collision to be seen from anywhere he
// can stand in the opening desert); a walk from the hub out to each of the four ways; stills of the place in its late light.
#include "DesertSetting.h"
#include "DesertSand.h"
#include "DesertLayout.h"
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
                {TEXT("South"), {FVector2D(0.f, -6500.f), FVector2D(0.f, -10500.f), FVector2D(-1460.f, -11700.f), FVector2D(-1460.f, -13400.f)}},   // (slice 2: in under the ruin's gate arch)
                {TEXT("East"), {FVector2D(6500.f, 500.f), FVector2D(8200.f, 600.f), FVector2D(10600.f, -300.f), FVector2D(12600.f, 900.f), FVector2D(14600.f, 2100.f), FVector2D(16800.f, 900.f), FVector2D(19200.f, 1500.f)}},
            };
            if (W->Leg >= Legs.Num())
            {
                Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); W->Fps = W->Frames / FMath::Max(.1f, static_cast<float>(Now - W->Began));
                // (2026-12-18) the sand in motion: his steps on the sand made their dust, prints and sound, the arrival's landing and
                // slide threw sand, the wind's sheets were blowing round him
                const ADesertSandFx* Fx = ADesertSandFx::Get(World, false);
                const bool bSand = Fx && !Fx->GetMissing() && Fx->GetSteps() >= 20 && Fx->GetPrints() >= 20 && Fx->GetLandings() >= 1 && Fx->GetSlideSprays() >= 1 && Fx->GetDriftDrawn() >= 1;
                W->Failures += !bSand;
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
        if (W->Phase == 5)   // (slice 2) the four areas: what was built, a sack split, the chest opened, an orc and a skeleton after him, an orc put down, the pool waded
        {
            if (!D) { ++W->Failures; Next(3); return; }
            const TArray<TObjectPtr<AActor>>& Life = D->GetLife();
            auto First = [&](auto Pred) -> AActor* { for (AActor* A : Life) if (IsValid(A) && Pred(A)) return A; return nullptr; };
            if (W->Step == 0)
            {
                if (T < .5) return;
                const bool bOk = D->GetTents() == 3 && D->GetFires() == 4 && D->GetPalms() == 9 && D->GetPoolTris() > 200 && D->GetWallPiers() > 150 && D->GetPillars() == 10 && D->GetScrubs() >= 60
                    && D->GetOrcs() == 7 && D->GetSkeletons() == 10 && D->GetSacks() == 10 && D->GetCigGrass() >= 8 && D->GetChests() == 1 && !D->GetMissing();
                W->Failures += !bOk;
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
                Next(3); return;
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
                {TEXT("74_E2Scar"), FVector2D(53225.f, -600.f), 0.f, -12.f}, {TEXT("75_E2Ruins"), FVector2D(51225.f, -2300.f), 0.f, -2.f}, {TEXT("76_E2Back"), FVector2D(57525.f, 1800.f), 180.f, -2.f},
                {TEXT("77_E2Into"), FVector2D(42325.f, 1800.f), 15.f, 0.f},
            };
            const int32 I = W->Step / 2; if (I >= UE_ARRAY_COUNT(Views)) { Quit(W->Areas); return; }
            if (W->Step % 2 == 0) { Stand(Views[I].At, Views[I].Yaw, Views[I].Pitch); W->Step++; W->At = Now; return; }
            if (T > 2.2) { Shot(Views[I].Name); W->Step++; W->At = Now; }
            return;
        }
    }, .02f, true);
}
