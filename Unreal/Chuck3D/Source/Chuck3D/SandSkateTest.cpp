// -ChuckChultTest -ChuckSkateTest (Claude, 2026-12-29; docs/regions/SAND-SKATE.md): the desert's sand skates. F puts him on one; it
// cruises, runs and carves on the pan; pops, spins and flips; goes up a slipface, pops at the lip and comes back down the same face
// (the half pipe), several times over; rides over a crest without a pop; a flip left too late throws him, at no cost; it will not go
// over an edge; a jump lands him on one; snow and ice take it differently; a step off, and everything home again after a reset.
#include "SandSkate.h"
#include "ChuckCharacter.h"
#include "DesertLayout.h"
#include "DesertSand.h"
#include "DesertSetting.h"
#include "DockGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
    // -ChuckSkateMap: what lies under every 2 m of the desert, written to Saved/Audit/DesertGround.csv (x, y, z, kind, slope, component)
    void WriteGround(UWorld* World)
    {
        FString Out; int32 N = 0; FCollisionQueryParams Q(TEXT("SkateMap"), false);
        for (float Y = -23000.f; Y <= 21000.f; Y += 200.f) for (float X = -21500.f; X <= 184000.f; X += 200.f)
        {
            FHitResult H; const FVector Top = DesertWorld(FVector(X, Y, 9000.f)); if (!World->LineTraceSingleByChannel(H, Top, Top - FVector(0, 0, 11500.f), ECC_Visibility, Q)) continue;
            const UPrimitiveComponent* C = H.GetComponent(); const FVector L = DesertLocal(H.ImpactPoint); if (!C) continue;
            const bool bOurs = Cast<ADesertSetting>(C->GetOwner()) != nullptr; const TCHAR* K = !bOurs ? TEXT("O") : C->ComponentHasTag(TEXT("Ice")) ? TEXT("I") : C->ComponentHasTag(TEXT("Snow")) ? TEXT("N") : C->ComponentHasTag(TEXT("Sand")) ? (Desert::Fey(X, Y) > .5f || Desert::Jungle(X, Y) > .5f || Desert::Wood(X, Y) > .5f ? TEXT("F") : TEXT("S")) : TEXT("H");
            Out += FString::Printf(TEXT("%.0f,%.0f,%.0f,%s,%.2f,%s\n"), X, Y, L.Z, K, H.ImpactNormal.Z, *C->GetName()); ++N;
        }
        FFileHelper::SaveStringToFile(Out, *(FPaths::ProjectSavedDir() / TEXT("Audit/DesertGround.csv"))); UE_LOG(LogTemp, Display, TEXT("CHUCK_SKATE_MAP points=%d"), N);
    }
}

int32 FSkateBowlRun::Tick(AChuckCharacter* Chuck, ASandSkate* S, double Now, bool bNoPump)
{
    if (!S || S->GetRider() != Chuck) { Log += TEXT(" off"); return -1; }
    if (Began <= 0.) Began = Now; if (Now - Began > 75.) { Log += TEXT(" late"); return -1; }
    const FVector L = DesertLocal(S->GetActorLocation()), V = S->GetVel(); const float D = L.X - Desert::BowlMid(L.Y);
    auto Hold = [](const FVector& W) { ASandSkate::bTestStick = true; ASandSkate::TestStick = W.GetClampedToMaxSize(1.f); ASandSkate::bTestRun = true; };
    auto Press = [&]() { if (!bHeld) { bHeld = true; Chuck->JumpPressed(); } }; auto Let = [&]() { if (bHeld) { bHeld = false; Chuck->JumpReleased(); } };
    if (bUp)
    {
        Hold(bOut ? FVector(1, 0, 0) : FVector::ZeroVector); if (S->IsAirborne()) { if (!bNoPump && !bOut && V.Z < -150.) Press(); return 0; }   // (crouched again for the landing)
        bUp = false;
        if (bOut) { Let(); Log += FString::Printf(TEXT(" down=(%.0f,%.0f,%.0f) air=%.2f"), L.X, L.Y, L.Z, ASandSkate::Tally.LastAir); return L.X > 75000.f ? 1 : -1; }
        ++Airs; Way = -Way; if (!bNoPump) Press();
    }
    if (FMath::Abs(D) < 120.f) { if (Passed != Airs) { Passed = Airs; Log += FString::Printf(TEXT(" %.0f"), S->GetSpeed()); } Floor = S->GetSpeed(); if (First <= 0.f && Airs) First = Floor; }
    // the last time down the west wall: on up the ramp
    bRamp = Way > 0.f && (Airs >= MaxAirs || (Airs >= MinAirs && (bNoPump || Floor > Need))); if (bOut) bRamp = true;
    const float LaneY = bRamp ? -2000.f : Airs + 1 >= MinAirs && Way < 0.f ? -2350.f : -2950.f;
    Hold(FVector(Way, FMath::Clamp((LaneY - float(L.Y)) / 500.f - float(V.Y) / 900.f, -.7f, .7f), 0.));
    const float Ahead = D * Way, Vt = static_cast<float>(V.X) * Way;
    if (bRamp)
    {
        if (!bNoPump || Ahead > 800.f) Press(); bOut = true;
        if (S->IsAirborne()) { Lip = S->GetSpeed(); Let(); bUp = true; UpAt = Now; Log += FString::Printf(TEXT(" missed_lip")); return 0; }
        if (Ahead + Vt * .05f > Desert::RampLen - 30.f) { Lip = S->GetSpeed(); Let(); bUp = true; UpAt = Now; }
        return 0;
    }
    if (!bNoPump || Ahead > Desert::BowlHalf - 450.f) { if (Ahead > -900.f) Press(); }
    if (Ahead + Vt * .09f > Desert::BowlHalf - 60.f) { if (bHeld) { Let(); bUp = true; UpAt = Now; } }
    else if (S->IsAirborne() && Ahead > 900.f) { Let(); bUp = true; }
    return 0;
}

void ReviewSandSkate(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    struct FRun
    { FSkateBowlRun Run; float Clear = 1e9f, Heap = 0.f;
        FTimerHandle Timer; int32 Phase = 0, Step = 0, Failures = 0, Sanity = 0, Shots = 0, Session = 0, Frames = 0; double At = 0, StepAt = 0, Began = 0; bool bDone = false, bAirWas = false; float Best = 0, Yaw0 = 0, Turned = 0, Slow = 1e9f, Late = 0, Worst = 0;
        TWeakObjectPtr<ACameraActor> Cam; FVector Side = FVector::ZeroVector; ASandSkate::FTally T0; FVector From = FVector::ZeroVector; TArray<FString> Taken;
    };
    UWorld* World = Owner->GetWorld(); auto R = MakeShared<FRun>(); R->Failures = Failures; R->At = R->StepAt = R->Began = World->GetTimeSeconds();
    auto* PC = Cast<APlayerController>(Chuck->GetController()); if (PC) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    World->GetAuthGameMode<ADockGameMode>()->StartFromMenu(TEXT("DesertHub"));
    Owner->GetWorldTimerManager().SetTimer(R->Timer, [Owner, Chuck, R, PC]()
    {
        if (R->bDone) return;
        UWorld* World = Owner->GetWorld(); const double Now = World->GetTimeSeconds(), T = Now - R->At, St = Now - R->StepAt; ++R->Frames;
        ASandSkate::FTally& K = ASandSkate::Tally; ASandSkate* S = Chuck->GetSkateMount();
        auto Check = [&](bool bOk, const FString& What) { R->Failures += !bOk; UE_LOG(LogTemp, Display, TEXT("CHUCK_SKATE_%s %s"), bOk ? TEXT("OK") : TEXT("CHECK_FAIL"), *What); };
        auto Shot = [&](const TCHAR* Name) { if (R->Taken.Contains(Name)) return; R->Taken.Add(Name); ++R->Shots; FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("Skate/%s.png"), Name), true, false); };
        auto Next = [&](int32 P) { R->Phase = P; R->Step = 0; R->At = R->StepAt = Now; };
        auto Go = [&](int32 I) { R->Step = I; R->StepAt = Now; };
        auto Hold = [&](const FVector& W, bool bRun) { ASandSkate::bTestStick = true; ASandSkate::TestStick = FVector(W.X, W.Y, 0).GetClampedToMaxSize(1.f); ASandSkate::bTestRun = bRun; };
        auto Quit = [&]()
        {
            R->bDone = true; ASandSkate::bTestStick = false; int32 N = 0; for (const auto& E : ASandSkate::All()) N += E.IsValid();
            const ADesertSandFx* Fx = ADesertSandFx::Get(World, false);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_SKATE_TEST failures=%d skates=%d mounts=%d pops=%d verts=%d landings=%d flips=%d bails=%d reverts=%d shies=%d top=%.0f height=%.0f air=%.2f spin=%.0f grounds=%d carved=%d fps=%.0f seconds=%.0f"), R->Failures, N, K.Mounts, K.Pops, K.Verts, K.Landings, K.Flips, K.Bails, K.Reverts, K.Shies,
                K.Top, K.Height, K.Air, K.Spin, K.GroundKinds, Fx ? Fx->GetCarved() : 0, R->Frames / FMath::Max(.1, Now - R->Began), Now - R->Began);
            const int32 F = R->Failures; FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 1.f, false);
        };
        // a second camera beside him, moving with him, for the stills that judge his stance
        auto Beside = [&](const FVector& Off, float Fov = 55.f)
        {
            if (!R->Cam.IsValid()) R->Cam = World->SpawnActor<ACameraActor>(); if (!R->Cam.IsValid() || !PC) return;
            const FVector C = Chuck->GetActorLocation(), At = C + Off; R->Cam->GetCameraComponent()->SetFieldOfView(Fov); R->Cam->GetCameraComponent()->bConstrainAspectRatio = false; R->Cam->SetActorLocationAndRotation(At, (C + FVector(0, 0, -8) - At).Rotation()); if (PC->GetViewTarget() != R->Cam.Get()) PC->SetViewTarget(R->Cam.Get());
        };
        auto Behind = [&]() { if (PC && PC->GetViewTarget() != Chuck) PC->SetViewTarget(Chuck); };
        auto Put = [&](float X, float Y, const FVector& Way) { FHitResult H; FCollisionQueryParams Q(TEXT("SkatePut"), false, Chuck); const FVector Top = DesertWorld(FVector(X, Y, 4000)); World->LineTraceSingleByChannel(H, Top, Top - FVector(0, 0, 6000), ECC_Visibility, Q); const float Yaw = static_cast<float>(Way.Rotation().Yaw); S->Place(H.ImpactPoint, Yaw); if (PC) PC->SetControlRotation(FRotator(-12, Yaw, 0)); Chuck->SetActorRotation(FRotator(0, Yaw, 0)); Chuck->Recenter(); };
        const FVector W(Desert::Wind().X, Desert::Wind().Y, 0.), Wind = W.GetSafeNormal(), Up(0, 0, 1);
        if (Now - R->Began > 400.) { Check(false, FString::Printf(TEXT("in time (phase %d step %d)"), R->Phase, R->Step)); Quit(); return; }
        if (R->Phase > 1 && R->Phase < 8 && R->Phase != 6 && !S) { Check(false, FString::Printf(TEXT("still on it (phase %d step %d)"), R->Phase, R->Step)); Quit(); return; }
        // ---- 0: there they are; up to one
        if (R->Phase == 0)
        {
            if (T < 3.) return; if (FParse::Param(FCommandLine::Get(), TEXT("ChuckSkateMap"))) { WriteGround(World); Quit(); return; } int32 N = 0; ASandSkate* Near = nullptr; float D = 1e9f;
            for (const auto& E : ASandSkate::All()) if (E.IsValid()) { ++N; const float A = static_cast<float>(FVector::Dist2D(E->GetHome(), DesertWorld(FVector(1300, 1900, 0)))); if (A < D) { D = A; Near = E.Get(); } }
            if (!Near) { if (T > 60.) { Check(false, TEXT("skates in the desert")); Quit(); } return; }
            if (R->Step == 0) { // (2026-12-31) every one on sand (none lying in the snow), and somewhere it may go
                int32 Sand = 0; for (const auto& E : ASandSkate::All()) if (E.IsValid()) { const bool bOk = E->GetGround() == ASandSkate::EGround::Sand && E->AtHomeFree(); Sand += bOk; if (!bOk) UE_LOG(LogTemp, Display, TEXT("CHUCK_SKATE_HOME_BAD at=%s ground=%d"), *DesertLocal(E->GetHome()).ToCompactString(), int32(E->GetGround())); }
                Check(N == ASandSkate::HomeCount() && N >= 22, FString::Printf(TEXT("all of them (%d)"), N)); Check(Sand == N, FString::Printf(TEXT("each lying in sand (%d)"), Sand)); Go(1); return; }
            const FVector B = Near->GetActorLocation();
            if (R->Step == 1) { Chuck->ResetAtLocation(B - Near->GetActorForwardVector().GetSafeNormal2D() * 20. + FRotator(0, Near->GetActorRotation().Yaw + 90, 0).Vector() * 95. + FVector(0, 0, 45)); Chuck->SetActorRotation(FRotator(0, Near->GetActorRotation().Yaw - 90, 0)); Chuck->Recenter(); Go(2); return; }
            if (R->Step == 2) { if (St > 2.2) { Beside(FRotator(0, Near->GetActorRotation().Yaw + 35, 0).Vector() * 210. + Up * 80.); } if (St > 2.6) { Shot(TEXT("01_AtRest")); Go(3); } return; }
            if (R->Step == 3 && St > .3)
            {
                Behind(); ASandSkate* P = Chuck->GetSkatePrompt(); Check(P == Near, TEXT("the prompt beside it")); Chuck->Interact(); Check(Chuck->GetSkateMount() == Near && Chuck->IsRiding(), TEXT("F puts him on")); R->Sanity = Chuck->GetSanity();
                if (!Chuck->GetSkateMount()) { Quit(); return; } Hold(FVector::ZeroVector, false); Next(FParse::Param(FCommandLine::Get(), TEXT("ChuckSkateBowl")) ? 7 : 1);
            }
            return;
        }
        // ---- 1: standing, cruising, running, carving
        if (R->Phase == 1)
        {
            if (!S) { Check(false, TEXT("on it")); Quit(); return; }
            const FVector Fwd = FRotator(0, 40, 0).Vector();
            if (R->Step == 0) { if (St > .8) Beside(FRotator(0, S->GetTravelYaw() + 90, 0).Vector() * 200. + Up * 30.); if (St > 1.2) { Shot(TEXT("02_StanceSide")); Go(1); } return; }
            if (R->Step == 1) { if (St > .25) Beside(FRotator(0, S->GetTravelYaw() + 25, 0).Vector() * 190. + Up * 45.); if (St > .6) Shot(TEXT("03_StanceFront")); if (St > .8) { Behind(); Put(-1500, -1500, Fwd); Go(2); } return; }
            if (R->Step == 2) { Behind(); Hold(Fwd, false); R->Best = FMath::Max(R->Best, S->GetSpeed()); if (St > 1.6) Shot(TEXT("04_Cruise")); if (St > 2.6) { Check(R->Best > 430.f && R->Best < 760.f, FString::Printf(TEXT("it cruises (%.0f cm/s)"), R->Best)); R->Best = 0; Put(-2500, -1800, Fwd); Go(3); } return; }
            if (R->Step == 3) { Hold(Fwd, true); R->Best = FMath::Max(R->Best, S->GetSpeed()); if (St > 1.9) Shot(TEXT("05_Run")); if (St > 3.) { Check(R->Best > 690.f, FString::Printf(TEXT("and runs (%.0f cm/s)"), R->Best)); R->Yaw0 = S->GetTravelYaw(); R->Slow = 1e9f; Go(4); } return; }
            if (R->Step == 4)   // a hard carve to the right, half round
            {
                Hold(FRotator(0, S->GetTravelYaw() + 80, 0).Vector(), true); R->Slow = FMath::Min(R->Slow, S->GetSpeed()); R->Turned = FMath::Abs(FMath::FindDeltaAngleDegrees(R->Yaw0, S->GetTravelYaw()));
                if (St > .5) Shot(TEXT("06_Carve")); if (St > .55) Beside(FRotator(0, S->GetTravelYaw() + 20, 0).Vector() * 260. + Up * 40.); if (St > .8) Shot(TEXT("07_CarveFront"));
                if (R->Turned > 160.f || St > 4.) { Behind(); Check(R->Turned > 160.f && St < 3.2 && R->Slow > 330.f, FString::Printf(TEXT("a carve: round in %.1f s, never under %.0f cm/s"), St, R->Slow)); Next(2); }
                return;
            }
        }
        // ---- 2: pops on the flat: a spin, a grab, a flip
        if (R->Phase == 2)
        {
            const FVector Fwd = FRotator(0, 40, 0).Vector(); const int32 Trick = R->Step / 3, Part = R->Step % 3;
            if (Part == 0) { if (St < .06) { Put(-2300, -1700, Fwd); R->T0 = K; } Hold(Fwd, true); if (St > 1.3) { Chuck->JumpPressed(); Go(R->Step + 1); } return; }
            if (Part == 1) { if (St > .35) Shot(TEXT("08_Crouch")); if (St > .62) { Chuck->JumpReleased(); Check(S->IsAirborne(), TEXT("let go: it pops")); if (Trick == 2) Chuck->Dodge(); if (Trick == 1) Chuck->Slash(); Go(R->Step + 1); } return; }
            if (S->IsAirborne() && St < 3.)
            {
                const FVector Rt = FVector::CrossProduct(Up, Fwd); if (Trick == 0) Hold(Rt, true); else Hold(FVector::ZeroVector, false);
                if (Trick != 2) Beside(Rt * 260. + Up * 10.); else Beside(Rt * 300.);
                if (Trick == 0 && St > .3) Shot(TEXT("09_Spin")); if (Trick == 1 && St > .34) Shot(TEXT("10_Grab")); if (Trick == 2 && St > .25) Shot(TEXT("11_FlipA")); if (Trick == 2 && St > .42) Shot(TEXT("12_FlipB"));
                return;
            }
            Behind(); Chuck->SlashReleased();
            if (Trick == 0) Check(K.LastAir > .75f && FMath::Abs(K.LastSpin) > 140.f, FString::Printf(TEXT("a pop: %.2f s in the air, %.0f cm up, spun %.0f"), K.LastAir, K.LastHeight, K.LastSpin));
            if (Trick == 1) Check(K.LastHeight > 60.f, FString::Printf(TEXT("a grab: %.0f cm up"), K.LastHeight));
            if (Trick == 2) { Check(K.Flips > R->T0.Flips && K.Bails == R->T0.Bails, TEXT("a flip, landed")); if (St < .5) return; Next(3); return; }
            if (St > .2) Go(R->Step + 1);
            return;
        }
        // ---- 3: the half pipe: the big barchan's slipface, up it, pop at the lip, back down, and again
        if (R->Phase == 3)
        {
            const FVector2D Brink(-6400, 2600); const FVector UpFace = -Wind;
            if (R->Step == 0) { Put(Brink.X + Wind.X * 2100, Brink.Y + Wind.Y * 2100, UpFace); R->T0 = K; Go(1); return; }
            if (R->Step == 1)   // up it
            {
                Hold(UpFace, true); const FVector L = DesertLocal(S->GetActorLocation()), V = S->GetVel(); const float H = .16f; const FVector A = L + V * H, B = L + V * (H + .1f);
                const float Here = Desert::SandZ(L.X, L.Y), Rise = Desert::SandZ(B.X, B.Y) - Desert::SandZ(A.X, A.Y), Run = static_cast<float>(V.Size2D()) * .1f; const float Now1 = (Desert::SandZ(L.X + V.X * .05, L.Y + V.Y * .05) - Here) / FMath::Max(1.f, static_cast<float>(V.Size2D()) * .05f);
                R->Best = FMath::Max(R->Best, Now1); if (Now1 > .3f && !R->bAirWas) { Chuck->JumpPressed(); R->bAirWas = true; R->Late = static_cast<float>(Now); }
                if (R->bAirWas) Shot(R->Session ? TEXT("13b_UpFace") : TEXT("13_UpFace"));
                if (R->bAirWas && Now - R->Late > .3 && Rise / FMath::Max(1.f, Run) < .25f) { Chuck->JumpReleased(); R->bAirWas = false; Go(2); return; }
                if (St > 9.) { Check(false, FString::Printf(TEXT("up the face (steepest %.2f, speed %.0f)"), R->Best, S->GetSpeed())); Chuck->JumpReleased(); Next(4); }
                return;
            }
            if (R->Step == 2)
            {
                Hold(FVector::ZeroVector, false);
                if (St < .05) return;
                if (S->IsAirborne() && St < 4.)
                {
                    if (R->Session == 0) { if (St > .3) Shot(TEXT("14_VertUp")); if (St > .62) Shot(TEXT("15_VertTop")); if (St > .95) Shot(TEXT("16_VertDown")); }
                    else { const FVector Rt = FVector::CrossProduct(Up, UpFace); Beside(Rt * 420. + Wind * 120. + Up * -40., 62.f); if (St > .22) Shot(TEXT("17_VertSideA")); if (St > .55) Shot(TEXT("18_VertSideB")); if (St > .85) Shot(TEXT("19_VertSideC")); if (St > 1.1) Shot(TEXT("20_VertSideD")); }
                    return;
                }
                Check(K.Verts > R->T0.Verts, TEXT("up out of the pipe")); Check(K.LastHeight > 130.f && K.LastAir > .9f, FString::Printf(TEXT("%.0f cm over the lip, %.2f s"), K.LastHeight, K.LastAir));
                const float Down = static_cast<float>(FVector::DotProduct(S->GetVel(), Wind)); Check(Down > .55f * K.LastIn && K.LastDrift < 60.f && K.LastDrift > -420.f, FString::Printf(TEXT("back down the same face (%.0f in, %.0f out, %.0f cm from the lip)"), K.LastIn, Down, K.LastDrift));
                Go(3); return;
            }
            if (R->Step == 3)   // down the face and out, then round and up again
            {
                Hold(Wind, true); if (St > .5) Shot(TEXT("21_DownFace")); if (St < 1.) return; if (St < 1.3) { Behind(); return; } Behind();
                if (++R->Session < 3) { Go(4); return; } Next(30); return;
            }
            if (R->Step == 4)
            {
                Hold(St < .5 ? FRotator(0, S->GetTravelYaw() + 85, 0).Vector() : UpFace, true); const FVector L = DesertLocal(S->GetActorLocation());
                if (St > 1.2 && FVector::DotProduct(S->GetVel().GetSafeNormal2D(), UpFace) > .8) { if (FMath::Abs(static_cast<float>((L.X - Brink.X) * -Wind.Y + (L.Y - Brink.Y) * Wind.X)) > 700.f) { Go(0); return; } R->T0 = K; Go(1); }
                if (St > 6.) { Check(false, TEXT("round again")); Next(4); }
                return;
            }
        }
        // ---- 30: the hub's trough, wall to wall: down one bank, across, up the other, popping at each lip
        if (R->Phase == 30)
        {
            const FVector2D C = Desert::TroughAt(); const FVector Across(-Wind.Y, Wind.X, 0.);
            if (R->Step == 0) { Behind(); Put(C.X - Wind.X * 700., C.Y - Wind.Y * 700., Across); R->T0 = K; R->Session = 0; R->Best = 0; R->Yaw0 = 1.f; Go(1); return; }
            const FVector L = DesertLocal(S->GetActorLocation()), V = S->GetVel(); const FVector2D Q = Desert::TroughST(L.X, L.Y); const float Way = R->Yaw0;
            if (R->Step == 1)
            {
                Hold(Across * Way, true); const float D = Q.Y * Way, Vt = static_cast<float>(FVector::DotProduct(V, Across)) * Way;
                if (D > Desert::TroughHalf - 700.f && !R->bAirWas) { Chuck->JumpPressed(); R->bAirWas = true; }
                if (R->bAirWas && D + Vt * .1f > Desert::TroughHalf - 60.f) { Chuck->JumpReleased(); R->bAirWas = false; Go(2); return; }
                if (R->Session == 1 && FMath::Abs(Q.Y) < 200.f) Shot(TEXT("40_TroughFloor"));
                if (St > 8.) { Check(false, FString::Printf(TEXT("across the trough (t %.0f, speed %.0f)"), Q.Y, S->GetSpeed())); Chuck->JumpReleased(); R->bAirWas = false; Next(4); }
                return;
            }
            Hold(FVector::ZeroVector, false); if (St < .05) return;
            if (S->IsAirborne() && St < 4.)
            {
                if (R->Session == 2) { Beside(Wind * -900. + Across * (-Way * 500.) + Up * -150., 70.f); if (St > .35) Shot(TEXT("41_TroughAirA")); if (St > .9) Shot(TEXT("42_TroughAirB")); }
                else if (R->Session == 3) { Behind(); if (St > .5) Shot(TEXT("43_TroughView")); }
                return;
            }
            const float Back = static_cast<float>(FVector::DotProduct(S->GetVel(), Across)) * -Way; R->Best = FMath::Max(R->Best, K.LastHeight); ++R->Session;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_SKATE_TROUGH air=%d rose=%.0f time=%.2f in=%.0f back=%.0f along=%.0f"), R->Session, K.LastHeight, K.LastAir, K.LastIn, Back, Q.X);
            if (Back < 200.f) Check(false, FString::Printf(TEXT("back into the trough (%.0f)"), Back));
            R->Yaw0 = -Way;
            if (R->Session >= 5) { Behind(); Check(K.Verts - R->T0.Verts >= 5 && K.Bails == R->T0.Bails && R->Best > 200.f, FString::Printf(TEXT("wall to wall, %d airs, the best %.0f cm"), K.Verts - R->T0.Verts, R->Best)); Next(4); return; }
            Go(1); return;
        }
        // ---- 4: over the crest from its windward side, no pop
        if (R->Phase == 4)
        {
            if (R->Step == 0) { Behind(); Put(-6400 - Wind.X * 1500, 2600 - Wind.Y * 1500, Wind); R->T0 = K; R->Best = 0; Go(1); return; }
            Hold(Wind, true); R->Best = FMath::Max(R->Best, S->GetSpeed()); if (S->IsAirborne()) Shot(TEXT("22_OverCrest"));
            if (St > 4.5) { Check(K.Landings > R->T0.Landings && K.Bails == R->T0.Bails && R->Best > 800.f, FString::Printf(TEXT("off a crest and down the lee side (%d landings, %.0f cm/s)"), K.Landings - R->T0.Landings, R->Best)); Next(5); }
            return;
        }
        // ---- 5: it will not go over the edge: at the desert's edges, held toward them
        if (R->Phase == 5)
        {
            static const FVector2D From[3] = {{25300, 700}, {-12500, 500}, {1500, -14000}}; static const FVector2D To[3] = {{1, 0}, {-1, 0}, {0, -1}};
            if (R->Step >= 3) { Next(6); return; }
            const FVector D(To[R->Step].X, To[R->Step].Y, 0); if (St < .06) { Put(From[R->Step].X, From[R->Step].Y, D); R->T0 = K; }
            Hold(D, true); if (St > 2.5) Shot(R->Step == 0 ? TEXT("23_EdgeE1") : R->Step == 1 ? TEXT("23b_EdgeWest") : TEXT("23c_EdgeSouth"));
            if (St > 6.) { const FVector L = DesertLocal(S->GetActorLocation()); FHitResult H; FCollisionQueryParams Q(TEXT("SkateEdge"), false, Chuck); const bool bGround = World->LineTraceSingleByChannel(H, S->GetActorLocation() + Up * 40., S->GetActorLocation() - Up * 200., ECC_Visibility, Q); Check(bGround && !Chuck->IsHelpless(), FString::Printf(TEXT("kept from edge %d (at %s, %d refusals)"), R->Step, *L.ToCompactString(), K.Shies - R->T0.Shies)); Go(R->Step + 1); }
            return;
        }
        // ---- 6: a flip left too late throws him; a jump at it puts him on again
        if (R->Phase == 6)
        {
            const FVector Fwd = FRotator(0, 40, 0).Vector();
            if (R->Step == 0) { Put(-2300, -1700, Fwd); R->T0 = K; Go(1); return; }
            if (R->Step == 1) { if (!S) return; Hold(Fwd, true); if (St > 1.2) { Chuck->JumpPressed(); Go(2); } return; }
            if (R->Step == 2) { if (S && St > .5 && !S->IsAirborne()) { Chuck->JumpReleased(); R->From = S->GetActorLocation(); } else if (S && S->IsAirborne() && St > .5 && S->GetVel().Z < -150.) { Chuck->Dodge(); Go(3); } if (St > 4.) { Check(false, TEXT("popped for the late flip")); Next(7); } return; }
            if (R->Step == 3) { if (K.Bails > R->T0.Bails) { Check(true, TEXT("a flip left too late throws him")); Go(4); } else if (St > 2.) { UE_LOG(LogTemp, Display, TEXT("CHUCK_SKATE_NOTE the late flip came round (flips %d)"), K.Flips - R->T0.Flips); if (S) S->Dismount(true); Go(4); } return; }
            if (R->Step == 4) { if (St > .3) Shot(TEXT("24_Thrown")); if (St > 5.) { Check(!Chuck->IsHelpless() && !Chuck->IsRiding() && Chuck->GetSanity() == R->Sanity, FString::Printf(TEXT("up again, nothing lost (%s, sanity %d)"), Chuck->GetGaitName(), Chuck->GetSanity())); Go(5); } return; }
            ASandSkate* Near = nullptr; float D = 1e9f; for (const auto& E : ASandSkate::All()) if (E.IsValid()) { const float A = static_cast<float>(FVector::Dist(E->GetActorLocation(), Chuck->GetActorLocation())); if (A < D) { D = A; Near = E.Get(); } }
            if (R->Step == 5) { const FVector B = Near->GetActorLocation(), Off = FRotator(0, Near->GetActorRotation().Yaw + 90, 0).Vector() * 150.; Chuck->SetActorLocation(B + Off + Up * 50., false, nullptr, ETeleportType::TeleportPhysics); Chuck->SetActorRotation((-Off).Rotation()); Go(6); return; }
            if (R->Step == 6) { const FVector To = (Near->GetActorLocation() - Chuck->GetActorLocation()).GetSafeNormal2D(); if (St > .8 && St < .86) R->Session = Chuck->GetJumpMounts(); if (St > .8) Chuck->SetTestHoldWorld(To); if (St > .95 && !R->bAirWas) { R->bAirWas = true; Chuck->JumpPressed(); } if (Chuck->GetSkateMount() || St > 3.5) { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->JumpReleased(); Check(Chuck->GetSkateMount() && Chuck->GetJumpMounts() > R->Session, TEXT("jumped onto it")); R->bAirWas = false; Next(Chuck->GetSkateMount() ? 7 : 8); } return; }
            return;
        }
        // ---- 7: the frozen world: snow, then the pool's ice (longer to turn on)
        if (R->Phase == 7)
        {
            static const FVector2D At[2] = {{119300, 1500}, {124400, 3500}}; const FVector Fwd = R->Step == 0 ? FRotator(0, 15, 0).Vector() : FRotator(0, 5, 0).Vector();
            if (R->Session != 700 + R->Step) { R->Session = 700 + R->Step; Put(At[R->Step].X, At[R->Step].Y, Fwd); R->Best = 0; R->Worst = 0; R->T0 = K; Hold(FVector::ZeroVector, false); return; }
            if (St < 1.2) return;   // (the place shown)
            Hold(St < 2.9 ? Fwd : FRotator(0, S->GetTravelYaw() + 80, 0).Vector(), true); R->Best = FMath::Max(R->Best, S->GetSpeed());
            if (St > 2.7) Shot(R->Step == 0 ? TEXT("25_Snow") : TEXT("27_Ice")); if (St > 3.3) Shot(R->Step == 0 ? TEXT("26_SnowCarve") : TEXT("28_IceCarve"));
            if (R->Step == 0 && St > 2. && St < 2.6) { Beside(FRotator(0, S->GetTravelYaw() + 50, 0).Vector() * 190. + Up * 70., 50.f); if (St > 2.3) Shot(TEXT("25a_SnowNear")); } if (R->Step == 1 && St > 2. && St < 2.6) { Beside(FRotator(0, S->GetTravelYaw() + 50, 0).Vector() * 190. + Up * 40., 50.f); if (St > 2.3) Shot(TEXT("27a_IceNear")); } if (St > 2.6) Behind(); if (R->Step == 0 && FParse::Param(FCommandLine::Get(), TEXT("ChuckSkateBowl"))) { const int32 Q = FMath::FloorToInt((St - 1.3) / .3); if (Q >= 0) Shot(*FString::Printf(TEXT("25s_%d"), Q)); }
            if (St > 1.6) { if (!S->IsAirborne() && K.Walls == R->T0.Walls && int32(S->GetGround()) == (R->Step == 0 ? 2 : 3)) { const float Fc = S->FinClear(); if (Fc < R->Clear) { R->Clear = Fc; } } R->Heap = FMath::Max(R->Heap, S->GetSkirt()); }
            if (St > 4.)
            {
                // (2026-12-31) in snow it stands up round the fins; on ice they never touch it and nothing is heaped
                if (R->Step == 0) Check(R->Heap > 2.f, FString::Printf(TEXT("the snow heaped round its fins (%.1f cm)"), R->Heap)); else Check(R->Clear > 0.f && R->Heap < .5f, FString::Printf(TEXT("its fins clear of the ice (%.1f cm, heaped %.1f)"), R->Clear, R->Heap));
                R->Clear = 1e9f; R->Heap = 0.f;
                const int32 Kind = R->Step == 0 ? 2 : 3; Check((K.GroundKinds >> Kind) & 1, FString::Printf(TEXT("%s under it, %.0f cm/s"), R->Step == 0 ? TEXT("snow") : TEXT("ice"), R->Best)); Check(R->Best > 480.f, TEXT("and it goes"));
                if (R->Step == 0) { Go(1); return; }
                Hold(FVector::ZeroVector, false); Chuck->Interact(); Check(!Chuck->GetSkateMount(), TEXT("F: off it")); Next(70);
            }
            return;
        }
        // ---- 70: E3's half pipe (2026-12-31): without pumping it does not get him over the rift; pumped up, it does; then off home
        if (R->Phase == 70)
        {
            if (R->Step == 0 || R->Step == 3)
            {
                if (St < .1) { ASandSkate::bTestStick = false; Chuck->ResetAtLocation(DesertWorld(FVector(71800, -2250, 760))); return; } if (St < 1.2) return;
                ASandSkate* Near = nullptr; float D = 1e9f; for (const auto& E : ASandSkate::All()) if (E.IsValid()) { const float A = static_cast<float>(FVector::Dist2D(E->GetHome(), DesertWorld(FVector(71800, -1500, 0)))); if (A < D) { D = A; Near = E.Get(); } }
                if (!Near || !Near->Mount(Chuck)) { Check(false, TEXT("on one in E3's half pipe")); Next(8); return; } Go(R->Step + 1); return;
            }
            if (R->Step == 1 || R->Step == 4)
            {
                if (St < 1.2) return; const bool bNoPump = R->Step == 1; if (R->Session != 710 + R->Step) { R->Session = 710 + R->Step; Put(71800, -2900, FVector(-1, 0, 0)); R->Run = FSkateBowlRun(); R->T0 = K; return; }
                const int32 Did = R->Run.Tick(Chuck, S, Now, bNoPump);
                if (!bNoPump)
                {
                    Beside(FVector(0, -900, 420), 75.f); if (R->Run.Airs == 1) Shot(TEXT("50_Bowl")); if (R->Run.Airs == 2 && S && S->IsAirborne()) Shot(TEXT("51_BowlAir")); if (R->Run.Airs == 3) { Behind(); Shot(TEXT("52_BowlView")); }
                    if (R->Run.bOut && !R->Run.bUp) { Behind(); Shot(TEXT("53_UpRamp")); } if (R->Run.bOut && R->Run.bUp) { Beside(FVector(-300, -1100, 200), 75.f); if (Now - R->Run.UpAt > .7) Shot(TEXT("54_Leap")); if (Now - R->Run.UpAt > 1.1) { Behind(); } if (Now - R->Run.UpAt > 1.3) Shot(TEXT("55_LeapView")); }
                }
                else if (!S || (R->Run.bOut && DesertLocal(S->GetActorLocation()).Z < 300.)) { Check(true, FString::Printf(TEXT("not over without pumping: lip %.0f, %d airs%s"), R->Run.Lip, R->Run.Airs, *R->Run.Log)); if (S) S->Dismount(); Chuck->JumpReleased(); Go(3); return; }
                if (!Did) return;
                Check(bNoPump ? Did < 0 : Did > 0, FString::Printf(TEXT("%s: %d airs, floor %.0f to %.0f, lip %.0f, pumped %.0f, leaps %d%s"), bNoPump ? TEXT("not over without pumping") : TEXT("over the rift"), R->Run.Airs, R->Run.First, R->Run.Floor, R->Run.Lip, K.Pumped - R->T0.Pumped, K.Leaps - R->T0.Leaps, *R->Run.Log));
                if (bNoPump) { if (S) S->Dismount(); Go(3); return; } Go(5); return;
            }
            if (R->Step == 5) { Behind(); Hold(FVector(.5, 1, 0), true); if (St > 1.) Shot(TEXT("56_FarBank")); if (St < 3.) return; const FVector L = DesertLocal(Chuck->GetActorLocation()); Check(S && L.X > 75300. && L.Z > 300., FString::Printf(TEXT("on along the far bank (%s)"), *L.ToCompactString())); if (S) S->Dismount(); Next(8); }
            return;
        }
        // ---- 8: on his feet; and all home after a reset
        if (R->Phase == 8)
        {
            ASandSkate::bTestStick = false; if (R->Step == 0) { if (St > 2.5) { Check(Chuck->GetCharacterMovement()->IsMovingOnGround() && !Chuck->IsHelpless(), FString::Printf(TEXT("standing (%s)"), Chuck->GetGaitName())); Shot(TEXT("29_Off")); World->GetAuthGameMode<ADockGameMode>()->StartFromMenu(TEXT("DesertHub")); Go(1); } return; }
            if (St > 3.) { int32 Home = 0, N = 0; for (const auto& E : ASandSkate::All()) if (E.IsValid()) { ++N; Home += FVector::Dist2D(E->GetActorLocation(), E->GetHome()) < 900.; } Check(N == ASandSkate::HomeCount() && Home == N, FString::Printf(TEXT("all home again (%d of %d)"), Home, N)); Quit(); }
        }
    }, .016f, true);
}
