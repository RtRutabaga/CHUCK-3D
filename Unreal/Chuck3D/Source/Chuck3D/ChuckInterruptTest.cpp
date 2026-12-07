// Interrupted moves (2026-12-06, the user: "when a lemure grabbed me during the fiend encounter i hit roll while being
// grabbed and then i floated on my side"). Every way a hold or a throw can be cut into, on the Chult landing:
//   0  flung (Blasted) and pressing roll, jump, slash and talk all through the flight and the crash landing
//   1  hit in mid-flight (TakeBite after the throw's immunity)
//   2  held by the leg, pressing roll and jump, then the holder gone (destroyed) without a throw
//   3  a grab tried while he is flung
// Each must end with him upright on his feet: no roll out of the crash, no body turn left on, never a jump out of it.
// Run: -ChuckInterruptTest (DockGameMode starts it on the Chult landing). Pass line: CHUCK_INTERRUPT_TEST_COMPLETE failures=0.
#include "ChuckCharacter.h"
#include "ChultLanding.h"
#include "Engine/World.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
    struct FInterruptRun
    {
        int32 Case = 0, Step = 0, Failures = 0, Blocked0 = 0, Cleared0 = 0, Sanity0 = 0;
        float Time = 0, Tick = -1, At = 0, TopZ = -1e9f, CrashZ = 0;
        bool bRolled = false, bThrownSeen = false, bCrashSeen = false, bTurnedOutside = false, bHeldStayed = true, bGrabRefused = true, bStayedThrown = true;
        TWeakObjectPtr<AActor> Holder;
        FTimerHandle Timer;
    };
}

void StartChuckInterruptReview(UWorld* World)
{
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
    if (!Chuck) { UE_LOG(LogTemp, Error, TEXT("CHUCK_INTERRUPT_TEST_COMPLETE failures=1 missing=chuck")); FPlatformMisc::RequestExitWithStatus(false, 1); return; }
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) Chuck->DisableInput(PC);
    Chuck->SetLookLocked(true);
    TSharedRef<FInterruptRun> Run = MakeShared<FInterruptRun>();
    Run->Cleared0 = Chuck->GetBodyTurnsCleared();
    const FVector G = AChultLanding::FloorOrigin();
    World->GetTimerManager().SetTimer(Run->Timer, FTimerDelegate::CreateLambda([World, Chuck, Run, G]()
    {
        const float Now = World->GetTimeSeconds(); if (Now == Run->Tick || Run->Case > 4) return; Run->Tick = Now;
        const float Dt = World->GetDeltaSeconds(); Run->Time += Dt;
        auto* M = Chuck->GetCharacterMovement();
        auto Check = [&](bool bOk, const FString& What) { Run->Failures += !bOk; UE_LOG(LogTemp, Display, TEXT("CHUCK_INTERRUPT_CHECK %s case=%d %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), Run->Case, *What); };
        auto Place = [&]()
        {
            Chuck->SetActorLocationAndRotation(FVector(G.X, G.Y, G.Z + 40.f), FRotator(0, 0, 0), false, nullptr, ETeleportType::TeleportPhysics);
            M->StopMovementImmediately(); Chuck->SetSanity(AChuckCharacter::MaxSanity);
            Run->Blocked0 = Chuck->GetBlockedInputs(); Run->Sanity0 = AChuckCharacter::MaxSanity;
            Run->bRolled = Run->bThrownSeen = Run->bCrashSeen = Run->bTurnedOutside = false; Run->bHeldStayed = Run->bGrabRefused = Run->bStayedThrown = true;
            Run->TopZ = -1e9f; Run->At = Run->Time; Run->Step = 1;
        };
        auto PressAll = [&]() { Chuck->DodgeToward(FVector2D(0.f, 1.f)); Chuck->JumpPressed(); Chuck->Slash(); Chuck->Interact(); };
        // Watched every frame: the body turn only ever on in a hold or a throw; never a roll.
        if (Chuck->IsBodyTurned() && !Chuck->IsThrown() && !Chuck->IsHeld()) Run->bTurnedOutside = true;
        Run->bRolled |= Chuck->IsRolling();
        const float T = Run->Time - Run->At;
        // Back on his feet: a second of standing, then the case's checks.
        auto Upright = [&]() { return !Chuck->IsThrown() && !Chuck->IsHeld() && M->IsMovingOnGround(); };
        auto Finish = [&](const TCHAR* Name)
        {
            const FVector Up = Chuck->GetMesh()->GetUpVector();
            Check(Run->bThrownSeen, FString::Printf(TEXT("%s thrown"), Name));
            Check(!Run->bRolled, FString::Printf(TEXT("%s no roll came out of it"), Name));
            Check(!Run->bTurnedOutside && !Chuck->IsBodyTurned(), FString::Printf(TEXT("%s no body turn left on"), Name));
            Check(Up.Z > .98f, FString::Printf(TEXT("%s upright mesh_up_z=%.3f gait=%s"), Name, Up.Z, Chuck->GetGaitName()));
            Check(M->MovementMode == MOVE_Walking, FString::Printf(TEXT("%s walking mode=%d"), Name, int32(M->MovementMode)));
            ++Run->Case; Run->Step = 0; Run->At = Run->Time;
        };
        switch (Run->Case)
        {
        case 0:   // flung, pressing everything
            if (Run->Step == 0) { if (T > 1.f) Place(); break; }
            if (Run->Step == 1 && T > .6f) { Check(Chuck->Blasted(Chuck->GetActorLocation() - FVector(60, 0, 0), 450.f, 300.f), TEXT("blasted")); Run->Step = 2; Run->At = Run->Time; break; }
            if (Run->Step == 2)
            {
                if (Chuck->IsThrown())
                {
                    Run->bThrownSeen = true;
                    if (!M->IsFalling() && !Run->bCrashSeen) { Run->bCrashSeen = true; Run->CrashZ = float(Chuck->GetActorLocation().Z); }
                    if (Run->bCrashSeen) Run->TopZ = FMath::Max(Run->TopZ, float(Chuck->GetActorLocation().Z));
                    PressAll();
                    // A grab tried while he is flung (case 3 folded in here).
                    if (!Run->Holder.IsValid()) Run->Holder = World->SpawnActor<AActor>(AActor::StaticClass(), Chuck->GetActorTransform());
                    if (Run->Holder.IsValid() && Chuck->BeginLegHeld(Run->Holder.Get())) Run->bGrabRefused = false;
                }
                else if (Upright() && T > .3f) { Run->Step = 3; Run->At = Run->Time; }
                if (T > 8.f) { Check(false, FString::Printf(TEXT("flung case timed out gait=%s"), Chuck->GetGaitName())); Run->Step = 3; }
                break;
            }
            if (Run->Step == 3 && T > 1.f)
            {
                Check(Run->bCrashSeen, TEXT("crash-landed"));
                Check(Run->TopZ - Run->CrashZ < 15.f, FString::Printf(TEXT("no jump out of the crash rise=%.1f"), Run->TopZ - Run->CrashZ));
                Check(Chuck->GetBlockedInputs() - Run->Blocked0 >= 8, FString::Printf(TEXT("presses refused blocked=%d"), Chuck->GetBlockedInputs() - Run->Blocked0));
                Check(Run->bGrabRefused, TEXT("no grab while flung"));
                Finish(TEXT("flung"));
            }
            break;
        case 1:   // hit mid-flight
            if (Run->Step == 0) { if (T > .5f) Place(); break; }
            if (Run->Step == 1 && T > .6f) { Chuck->Blasted(Chuck->GetActorLocation() - FVector(60, 0, 0), 300.f, 520.f); Run->Step = 2; Run->At = Run->Time; break; }
            if (Run->Step == 2)
            {
                Run->bThrownSeen |= Chuck->IsThrown();
                if (T > .7f && Chuck->IsThrown())
                {
                    const bool bHit = Chuck->TakeBite(Chuck->GetActorLocation() + FVector(40, 0, 0), 1, true, false);
                    Check(bHit, TEXT("the hit landed"));
                    Check(Chuck->IsThrown(), FString::Printf(TEXT("still flung after the hit gait=%s"), Chuck->GetGaitName()));
                    Check(Chuck->GetSanity() == Run->Sanity0 - 1, FString::Printf(TEXT("hurt sanity=%d"), Chuck->GetSanity()));
                    Run->Step = 3; Run->At = Run->Time;
                }
                else if (T > .7f) { Check(false, TEXT("landed before the hit (no flight to test)")); Run->Step = 3; Run->At = Run->Time; }
                break;
            }
            if (Run->Step == 3) { if (Upright() && T > .3f) { Run->Step = 4; Run->At = Run->Time; } else if (T > 8.f) { Check(false, TEXT("hit case timed out")); Run->Step = 4; } break; }
            if (Run->Step == 4 && T > 1.f) Finish(TEXT("hit"));
            break;
        case 2:   // held by the leg, then the holder gone
            if (Run->Step == 0) { if (T > .8f) Place(); break; }
            if (Run->Step == 1 && T > .8f)
            {
                if (!Run->Holder.IsValid()) Run->Holder = World->SpawnActor<AActor>(AActor::StaticClass(), Chuck->GetActorTransform());
                Check(Chuck->BeginLegHeld(Run->Holder.Get()), TEXT("leg held"));
                Run->Step = 2; Run->At = Run->Time; break;
            }
            if (Run->Step == 2)
            {
                Chuck->SetLegHold(FVector(G.X, G.Y, G.Z + 150.f), 0.f, Dt);
                PressAll();
                Run->bHeldStayed &= Chuck->IsHeld();
                if (T > .6f)
                {
                    Check(Run->bHeldStayed, TEXT("the presses left the hold alone"));
                    if (AActor* H = Run->Holder.Get()) H->Destroy();
                    Run->Holder.Reset(); Run->Step = 3; Run->At = Run->Time;
                }
                break;
            }
            if (Run->Step == 3) { Run->bThrownSeen |= Chuck->IsThrown(); if (Upright() && T > .3f) { Run->Step = 4; Run->At = Run->Time; } else if (T > 8.f) { Check(false, FString::Printf(TEXT("dropped case timed out gait=%s"), Chuck->GetGaitName())); Run->Step = 4; } break; }
            if (Run->Step == 4 && T > 1.f) Finish(TEXT("dropped"));
            break;
        default:
            Check(Chuck->GetBodyTurnsCleared() == Run->Cleared0, FString::Printf(TEXT("the safety net never needed cleared=%d"), Chuck->GetBodyTurnsCleared() - Run->Cleared0));
            UE_LOG(LogTemp, Display, TEXT("CHUCK_INTERRUPT_TEST_COMPLETE failures=%d"), Run->Failures);
            Run->Case = 5;
            FPlatformMisc::RequestExitWithStatus(false, Run->Failures ? 1 : 0);
            break;
        }
    }), .016f, true);
}
