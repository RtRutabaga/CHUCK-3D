// -ChuckWardTest (Claude, 2026-12-28): Merchants' Ward's ways up, each done at the controls, and its edges swept for gaps. With
// -ChuckReturned the gate is open; without it only the edges are looked at (nothing may lead over from the docks).
#include "DockQuarter.h"
#include "WardAmbience.h"
#include "ChuckCharacter.h"
#include "ChuckClimbable.h"
#include "DockShips.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
    enum class EGo : uint8 { Walk, Run, Climb, Chimney, Ladder, Leap, Swing };
    struct FGo { EGo Go; FVector P; FVector Edge = FVector::ZeroVector; float Top = 0.f; };   // Climb/Chimney: Edge the wall's way in; Ladder: Edge the way out of it; Leap/Swing: Edge where he jumps
    struct FWay { const TCHAR* Name; TArray<FGo> Steps; };
    TArray<FWay> WardWays()
    {
        const float Z = WardData::TerraceZ; TArray<FWay> W; const FVector B = WardData::BellTower, M = WardData::MageTower;
        W.Add({TEXT("gate"), {{EGo::Walk, FVector(260, -4200, 0)}, {EGo::Run, FVector(260, -4700, 0)}, {EGo::Run, FVector(260, -5600, 0)}, {EGo::Run, FVector(-200, -6650, 0)}, {EGo::Run, FVector(-700, -6900, 0)}, {EGo::Walk, FVector(-1090, -6900, Z)}}});
        W.Add({TEXT("house"), {{EGo::Walk, FVector(1450, -5325, 0)}, {EGo::Climb, FVector(1385, -5325, 0), FVector(-1, 0, 0), 546.f}, {EGo::Walk, FVector(1200, -5222, 614)}}});
        W.Add({TEXT("bell"), {{EGo::Walk, FVector(800, -7690, 0)}, {EGo::Climb, FVector(800, -7740, 0), FVector(0, -1, 0), 1250.f}, {EGo::Walk, B + FVector(0, 229, 1260)}, {EGo::Walk, B + FVector(0, 172, 1260)}, {EGo::Chimney, B + FVector(130, 160, 1760), FVector(1, 0, 0)},
            {EGo::Walk, B + FVector(172, 120, 1760)}, {EGo::Walk, B + FVector(172, -172, 1760)}, {EGo::Walk, B + FVector(-172, -172, 1760)}, {EGo::Walk, B + FVector(-172, 0, 1760)}, {EGo::Ladder, B + FVector(-157, 0, 1760), FVector(-1, 0, 0), WardData::BellFloor}, {EGo::Walk, B + FVector(-60, 40, WardData::BellFloor)}}});
        {   // the winding ledge, its two breaks leapt (the same sums as FWard::MageTower)
            const float R0 = 190.f, Rm = R0 + 38.f, Along = Rm * FMath::DegreesToRadians(10.f), Up = Along * FMath::Tan(FMath::DegreesToRadians(19.f)), Ring = WardData::MageRing - Z; const int32 N = FMath::CeilToInt(Ring / Up), G1 = N * 2 / 5, G2 = N * 3 / 4;
            const auto At = [&](float I) { const float A = FMath::DegreesToRadians(60.f + (I + .5f) * 10.f); return M + FVector(FMath::Cos(A) * (Rm + 4), FMath::Sin(A) * (Rm + 4), (I + .5f) * Up); };
            FWay Way{TEXT("mage"), {{EGo::Walk, At(-1.6f) * FVector(1, 1, 0) + FVector(0, 0, Z)}}};
            for (int32 I = 0; I < N; ++I) { if (I == G1 || I == G2) { Way.Steps.Add({EGo::Leap, At(I + 2.3f), At(I - .72f)}); I += 2; } else Way.Steps.Add({EGo::Walk, At(I)}); }
            const float E = FMath::DegreesToRadians(60.f + N * 10.f + 40.f); Way.Steps.Add({EGo::Walk, At(N + .6f) * FVector(1, 1, 0) + FVector(0, 0, WardData::MageRing)}); Way.Steps.Add({EGo::Walk, M + FVector(FMath::Cos(E) * (R0 + 48), FMath::Sin(E) * (R0 + 48), Ring)}); W.Add(Way);
        }
        W.Add({TEXT("lamps"), {{EGo::Walk, FVector(-340, -5720, 538)}, {EGo::Swing, FVector(-430, -4570, 460), FVector(-374, -5636, 484)}}});
        return W;
    }
}

void StartWardTest(UWorld* World)
{
    struct FRun { FTimerHandle H; TArray<FWay> Ways; int32 Way = -1, Step = 0, Sub = 0, Failures = 0, Reached = 0, Deaths0 = 0, Grip = -1; double At = 0, Kick = -1, Jump = -1, Fwd = -1; float Best = 0; bool bOn = false, bBack = false, bDone = false; }; auto W = MakeShared<FRun>();
    World->GetTimerManager().SetTimer(W->H, [W, World]()
    {
        auto* C = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World, 0)); if (!C || W->bDone) return; const double Now = World->GetTimeSeconds(), T = Now - W->At;
        if (W->Way == -1)
        {
            if (Now < 4.0) return;
            // the edges: a body his size must be stopped at every height, all along
            const bool bOpen = IsWaterdeepReturn(World); int32 Gaps = 0, Tried = 0; FCollisionQueryParams Q; Q.AddIgnoredActor(C); const FCollisionShape Body = FCollisionShape::MakeSphere(9.f);
            const auto Sweep = [&](const FVector& A, const FVector& B) { ++Tried; FHitResult H; if (!World->SweepSingleByChannel(H, A, B, FQuat::Identity, ECC_Pawn, Body, Q)) { if (++Gaps <= 12) UE_LOG(LogTemp, Display, TEXT("CHUCK_WARD_GAP from=%s to=%s"), *A.ToCompactString(), *B.ToCompactString()); } };
            using namespace WardData;
            for (float Z = 14; Z < 5900; Z += Z < 1200 ? 40 : 300)
            {
                for (float Y = Y0 + 20; Y < Y1; Y += 45) { Sweep(FVector(X0 + 40, Y, Z), FVector(X0 - 260, Y, Z)); Sweep(FVector(X1 - 40, Y, Z), FVector(X1 + 260, Y, Z)); }
                for (float X = X0 + 20; X < X1; X += 45) { Sweep(FVector(X, Y0 + 40, Z), FVector(X, Y0 - 260, Z)); if (!bOpen) Sweep(FVector(X, -4180, Z), FVector(X, -4560, Z)); }
            }
            UE_LOG(LogTemp, Display, TEXT("CHUCK_WARD_EDGES open=%d swept=%d gaps=%d"), bOpen, Tried, Gaps); W->Failures += Gaps > 0;
            // (2026-12-29, the user) The ships off the mouth are the return's alone, one to be seen at a time.
            const ADockShips* Sea = ADockShips::Get(World); const bool bSea = bOpen ? Sea && Sea->Shown() <= 1 : !Sea; W->Failures += !bSea; UE_LOG(LogTemp, Display, TEXT("CHUCK_WARD_SHIPS open=%d ok=%d shown=%d"), bOpen, bSea, Sea ? Sea->Shown() : 0);
            // (2026-12-30) what is heard there: none of it at the docks' start, silent from the harbour, all of it from the square (checked at the end)
            { const AWardAmbience* A = AWardAmbience::Get(); const bool bA = bOpen ? A && !A->GetMissing() && A->GetPlaces() == 7 : !A; W->Failures += !bA; UE_LOG(LogTemp, Display, TEXT("CHUCK_WARD_SOUND open=%d ok=%d places=%d missing=%d bed=%.2f playing=%d"), bOpen, bA, A ? A->GetPlaces() : 0, A ? A->GetMissing() : 0, A ? A->GetBed() : 0.f, A ? A->GetPlaying() : 0); }
            if (bOpen) W->Ways = WardWays(); W->Way = 0; W->Step = -1; return;
        }
        if (W->Way >= W->Ways.Num()) { W->bDone = true; if (const AWardAmbience* A = AWardAmbience::Get()) { const bool bA = A->GetBed() > .9f && A->GetHeard() >= 12 && A->GetPlaying() >= 7; W->Failures += !bA; UE_LOG(LogTemp, Display, TEXT("CHUCK_WARD_HEARD ok=%d bed=%.2f playing=%d heard=%d"), bA, A->GetBed(), A->GetPlaying(), A->GetHeard()); } UE_LOG(LogTemp, Display, TEXT("CHUCK_WARD_TEST_COMPLETE failures=%d reached=%d of=%d"), W->Failures, W->Reached, W->Ways.Num()); const int32 F = W->Failures; FTimerHandle K; World->GetTimerManager().SetTimer(K, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 1.5f, false); return; }
        const FWay& Way = W->Ways[W->Way];
        if (W->Step < 0) { C->ResetAtLocation(Way.Steps[0].P + FVector(0, 0, 38.f)); C->Recenter(); C->SetTestHoldWorld(FVector::ZeroVector); C->SetRunHeld(false); W->Deaths0 = C->GetFallDeaths(); W->Step = 1; W->Sub = 0; W->At = Now + .6; W->Best = 0; return; }
        if (T < 0) return;
        const FGo& S = Way.Steps[W->Step]; const FVector L = C->GetActorLocation(); const float Feet = float(L.Z) - 36.65f; const bool bGround = C->GetCharacterMovement()->IsMovingOnGround(); bool bNext = false; W->Best = FMath::Max(W->Best, Feet); const FVector To = (S.P - L).GetSafeNormal2D();
        switch (S.Go)
        {
        case EGo::Walk: case EGo::Run: C->SetRunHeld(S.Go == EGo::Run); C->SetTestHoldWorld(To); bNext = FVector::Dist2D(L, S.P) < (S.Go == EGo::Run ? 40.f : 24.f) && FMath::Abs(Feet - S.P.Z) < 30.f; break;
        case EGo::Climb:
            // from a step back (a hold juts out over whoever stands right under it) in at the wall, a jump on the way and another whenever he hangs, until he is on top
            C->SetRunHeld(false);
            {
                const FVector Side(-S.Edge.Y, S.Edge.X, 0); const float Off = FVector::DotProduct(S.P - L, S.Edge), Along = FVector::DotProduct(S.P - L, Side);
                if (bGround && Feet < 20) { if (Off < 30.f && W->Sub == 0) W->Sub = 1; if (Off > 45.f && FMath::Abs(Along) < 8.f) W->Sub = 0; const bool bIn = W->Sub == 0; C->SetTestHoldWorld((S.Edge * (bIn ? 1.f : -1.f) + Side * FMath::Clamp(Along / 25.f, -1.f, 1.f)).GetSafeNormal()); if (bIn && Off < 63.f && Now - W->Jump > .5) { C->JumpPressed(); W->Jump = Now; } }
                else { C->SetTestHoldWorld(S.Edge); if ((bGround || C->IsHanging()) && Now - W->Jump > .55) { C->JumpPressed(); W->Jump = Now; } }
            }
            bNext = bGround && Feet > S.Top; break;
        case EGo::Chimney:
            C->SetRunHeld(false);
            if (W->Sub == 0) { C->SetTestHoldWorld(S.Edge); if (bGround && T > .3) { C->JumpPressed(); W->Sub = 1; W->Kick = -1; } }
            else if (W->Sub == 1)
            {
                const bool bWall = C->IsWallRunning(); if (bWall && W->Kick < 0) { W->Kick = Now; C->SetTestHoldWorld(FVector::ZeroVector); C->SetTestStick(FVector2D::ZeroVector); } if (!bWall) W->Kick = -1;
                if (bWall && W->Kick > 0 && Now - W->Kick > .25) { C->JumpPressed(); W->Kick = -1; }
                if (C->IsHanging()) { C->JumpPressed(); W->Sub = 2; } else if (bGround && Feet > S.P.Z - 20) W->Sub = 2; else if (bGround && Feet < S.P.Z - 100 && W->Kick < 0 && C->GetVelocity().Size() < 5) W->Sub = 0;
            }
            else { C->SetTestHoldWorld(C->IsHanging() ? S.Edge : To); if (C->IsHanging() && Now - W->Jump > .6) { C->JumpPressed(); W->Jump = Now; } }
            bNext = W->Sub == 2 && bGround && FMath::Abs(Feet - S.P.Z) < 30 && FVector::Dist2D(L, S.P) < 90; break;
        case EGo::Ladder: C->SetRunHeld(false); W->bOn |= C->IsOnLadder(); C->SetTestHoldWorld(W->bOn || FVector::Dist2D(L, S.P) < 30 ? -S.Edge : To); bNext = W->bOn && !C->IsOnLadder() && Feet > S.Top - 8 && bGround; break;
        case EGo::Leap:
        {
            const FVector D = (S.P - S.Edge).GetSafeNormal2D(); const float A = FVector::DotProduct(L - S.Edge, D); C->SetRunHeld(true);
            if (W->Sub == 0) { C->SetTestHoldWorld(A < -10 ? (S.Edge - L).GetSafeNormal2D() : D); if (bGround && A > -10) { C->JumpPressed(); W->Sub = 1; W->Jump = Now; } } else C->SetTestHoldWorld(To);
            if (C->IsHanging() && Now - W->Jump > .4) { C->JumpPressed(); W->Jump = Now; } bNext = W->Sub == 1 && bGround && Now - W->Jump > .25 && FVector::Dist2D(L, S.P) < 30 && FMath::Abs(Feet - S.P.Z) < 30; break;
        }
        case EGo::Swing:
        {   // as the city's driver (CityTest.cpp, Move 8)
            const FVector D = (S.P - S.Edge).GetSafeNormal2D(); const float A = FVector::DotProduct(L - S.Edge, D); const FVector Off = FVector::VectorPlaneProject(L - S.Edge - D * A, FVector::UpVector); const auto& Grips = GetChuckSwingGrips(); const int32 G = C->GetSwingGrip(); C->SetRunHeld(W->Sub == 1 && !C->IsSwinging() || W->Sub == 0);
            if (W->Sub == 0) { C->SetTestHoldWorld(A < -14 ? (S.Edge - L).GetSafeNormal2D() : D); if (bGround && A > -10) { C->JumpPressed(); W->Sub = 1; W->Grip = -1; W->Jump = Now; } }
            else if (C->IsSwinging() && Grips.IsValidIndex(G))
            {
                if (G != W->Grip) { W->Grip = G; W->Kick = Now; W->bBack = false; W->Fwd = -1; }
                float Next = 1e9f; for (const FChuckSwingGrip& O : Grips) { const FVector E = O.Grip - Grips[G].Grip; const float N = FVector::DotProduct(E, D); if (N > 30 && N < 320 && FVector::VectorPlaneProject(E - D * N, FVector::UpVector).Size() < 80 && FMath::Abs(E.Z) < 80) Next = FMath::Min(Next, float(E.Size())); }
                const float Rate = C->GetSwingRate();
                if (Next > 1e8f) { C->SetTestHoldWorld(FVector::ZeroVector); if (Now - W->Kick > .6 && Rate > .2f) { C->JumpPressed(); W->Sub = 3; W->Jump = Now; } }
                else if (Next <= AChuckCharacter::SwingEasyLeap) { C->SetTestHoldWorld(D); if (Now - W->Kick > .55) { C->JumpPressed(); W->Jump = Now; W->Kick = Now + 100; } }
                else if (Now - W->Kick > .3) { if (Rate < -.3f) W->bBack = true; if (W->bBack && Rate > 0 && W->Fwd < 0) W->Fwd = Now; C->SetTestHoldWorld(W->Fwd >= 0 && Now - W->Fwd >= .12 ? D : -D); if (W->Fwd >= 0 && Now - W->Fwd >= .22 && Rate > .3f) { C->JumpPressed(); W->Jump = Now; W->Kick = Now + 100; } }
                else C->SetTestHoldWorld(FVector::ZeroVector);
            }
            else if (W->Sub == 3 && bGround) C->SetTestHoldWorld(To); bNext = W->Sub == 3 && bGround && FVector::Dist2D(L, S.P) < 70 && FMath::Abs(Feet - S.P.Z) < 30; break;
        }
        }
        const auto Shot = [&](const TCHAR* End) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("Ward") / FString::Printf(TEXT("%s_%s.png"), Way.Name, End), true, false); };
        if (bNext) { W->At = Now; W->Sub = 0; W->bOn = false; if (++W->Step >= Way.Steps.Num()) { ++W->Reached; UE_LOG(LogTemp, Display, TEXT("CHUCK_WARD_WAY %s reached=1 at=%s"), Way.Name, *L.ToCompactString()); Shot(TEXT("Top")); C->SetTestHoldWorld(FVector::ZeroVector); ++W->Way; W->Step = -1; } return; }
        const double Limit = S.Go == EGo::Climb ? 14 + S.Top / 22 : S.Go == EGo::Chimney || S.Go == EGo::Swing ? 40 : S.Go == EGo::Ladder ? 24 : 14;
        if (T > Limit || C->GetFallDeaths() > W->Deaths0)
        {
            ++W->Failures; UE_LOG(LogTemp, Display, TEXT("CHUCK_WARD_WAY %s reached=0 step=%d of=%d want=%s at=%s best=%.0f sub=%d gait=%s"), Way.Name, W->Step, Way.Steps.Num(), *S.P.ToCompactString(), *L.ToCompactString(), W->Best, W->Sub, C->GetGaitName()); Shot(TEXT("Stuck")); C->SetTestHoldWorld(FVector::ZeroVector); ++W->Way; W->Step = -1;
        }
    }, 1.f / 60.f, true);
}
