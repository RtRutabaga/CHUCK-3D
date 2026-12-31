// -ChuckChultTest -ChuckFeyVoiceTest (Claude, 2026-12-29): the Crossroads trio talked to five times (the user's first recording,
// second, third, second, third; each speaker's own jaw on his own words, the words on the HUD, Chuck free to walk meanwhile),
// then Zephyros' muttering at his desk (one recording, a pause, the other), before he has noticed Chuck.
#include "ChuckCharacter.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "DockGameMode.h"
#include "EngineUtils.h"
#include "FeyTowerInside.h"
#include "FeyTrio.h"
#include "FeyZephyros.h"
#include "FeyGriffon.h"
#include "FeywildSetting.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void ReviewFeyVoices(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    struct FRun { FTimerHandle Timer; int32 Phase = 0, Talk = 0, Failures = 0, Turns = 0, Words = 0, Mutters = 0, Frames = 0; double At = 0; TSet<FString> Said; bool bFree = false, bShot = false, bQuiet = true, bDone = false; FVector From = FVector::ZeroVector; float Pause = 0.f; int32 Still = 0, Seen = 0, Raised = 0, Walked = 0; bool bLeft = false; };
    UWorld* World = Owner->GetWorld(); auto R = MakeShared<FRun>(); R->Failures = Failures; R->At = World->GetTimeSeconds();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    World->GetAuthGameMode<ADockGameMode>()->StartFromMenu(TEXT("FeyCrossroads"));
    Owner->GetWorldTimerManager().SetTimer(R->Timer, [Owner, Chuck, R]()
    {
        if (R->bDone) return;
        UWorld* World = Owner->GetWorld(); const double Now = World->GetTimeSeconds(), T = Now - R->At;
        auto Check = [&](bool bOk, const FString& What) { R->Failures += !bOk; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_VOICE_%s %s"), bOk ? TEXT("OK") : TEXT("CHECK_FAIL"), *What); };
        auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("FeyVoice/%s.png"), Name), true, false); };
        auto Next = [&](int32 P) { R->Phase = P; R->At = Now; };
        auto Quit = [&]() { R->bDone = true; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_VOICE_TEST failures=%d talks=%d mutters=%d"), R->Failures, R->Talk, R->Mutters);
            const int32 F = R->Failures; FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 1.f, false); };
        AFeyTrio* Trio = nullptr; for (TActorIterator<AFeyTrio> It(World); It; ++It) { Trio = *It; break; }
        FString Who, Text;
        if (R->Phase == 0)   // beside them, turned to them
        {
            if (T < 2.5) return;
            if (!Trio) { if (T > 40) { Check(false, TEXT("trio there")); Quit(); } return; }
            if (R->Frames++ == 0)
            {
                Check(Trio->GetLoaded() == 3 && Trio->GetJaws() == 3, FString::Printf(TEXT("three of them, each with a jaw (%d, %d)"), Trio->GetLoaded(), Trio->GetJaws()));
            }
            // on the side of the centaur away from the tree, where the ground is
            const FVector B = Trio->GetBodyAt(); FHitResult H; FCollisionQueryParams Q(TEXT("TrioSpot"), true, Chuck); Q.AddIgnoredActor(Trio);
            for (int32 K = 0; K < 8; ++K)
            {
                const FVector P = B + FRotator(0, 45.f * K + 20.f, 0).Vector() * 175.f;
                if (World->LineTraceSingleByChannel(H, FVector(P.X, P.Y, Trio->GetActorLocation().Z + 200.f), FVector(P.X, P.Y, Trio->GetActorLocation().Z - 200.f), ECC_Visibility, Q) && H.ImpactNormal.Z > .8f && FMath::Abs(H.ImpactPoint.Z - Trio->GetActorLocation().Z) < 60.f)
                { Chuck->ResetAtLocation(H.ImpactPoint + FVector(0, 0, 38.f)); Chuck->SetActorRotation(FRotator(0, (B - P).Rotation().Yaw, 0)); Chuck->Recenter(); Next(1); return; }
            }
            if (T > 30) { Check(false, TEXT("a place beside them")); Quit(); }
            return;
        }
        if (R->Phase == 1)
        {
            if (T < .7) return;
            Chuck->SetActorRotation(FRotator(0, (Trio->GetBodyAt() - Chuck->GetActorLocation()).Rotation().Yaw, 0));
            if (Chuck->GetTrioPrompt() != Trio) { if (T > 5) { Next(0); if (++R->Frames > 6) { Check(false, TEXT("the prompt beside them")); Quit(); } } return; }
            Chuck->Interact(); static const int32 Want[5] = {0, 1, 2, 1, 2};
            Check(Trio->GetTake() == Want[R->Talk], FString::Printf(TEXT("talk %d plays recording %d"), R->Talk + 1, Trio->GetTake() + 1));
            Check(!Chuck->GetTrioPrompt(), TEXT("no prompt while they speak"));
            R->Turns = 0; R->Still = R->Seen = R->Raised = R->Walked = 0; R->Said.Reset(); R->bShot = false; R->From = Chuck->GetActorLocation(); ++R->Talk; Next(2); return;
        }
        if (R->Phase == 2)
        {
            if (Trio->IsSpeaking())
            {
                if (Trio->GetTurn() >= 0) R->Turns |= 1 << Trio->GetTurn();
                if (AFeyTrio::GetSubtitle(Chuck->GetActorLocation(), Who, Text)) R->Said.Add(Who + TEXT(": ") + Text);
                if (T > (R->Talk == 1 ? 6.4 : 3.6) && !R->bShot) { R->bShot = true; Shot(*FString::Printf(TEXT("Trio_%d"), R->Talk)); }
                // (2026-12-30) their gestures: the gnome's left arm out to his left as he says LEFT, and not up all the time; the centaur stands to talk
                const float At = Trio->GetVoiceTime(); const FVector L = Trio->GetHand(2, true), Rt = Trio->GetHand(2, false);
                ++R->Seen; R->Raised += Rt.Z > -8.f && Rt.Size2D() > 14.f; R->Walked += Trio->IsWalking() && At > 13.f;
                if (Trio->GetTake() == 1 && At > 18.2f && !R->bLeft) { R->bLeft = true; Check(L.Y > 18.f && L.Y > 2.f * FMath::Abs(L.X) && FMath::Abs(L.Z) < L.Y * .5f, FString::Printf(TEXT("the gnome points left (his left hand %.0f ahead, %.0f to his left, %.0f up)"), L.X, L.Y, L.Z)); }
                static const bool bStills = FParse::Param(FCommandLine::Get(), TEXT("ChuckTrioStills"));
                if (bStills)
                {
                    static const TArray<float> Times[3] = {{1.f, 2.8f, 4.2f, 7.8f, 9.3f, 11.3f, 13.5f, 15.1f}, {1.7f, 2.5f, 4.1f, 5.8f, 8.f, 9.5f, 11.4f, 13.5f, 15.7f, 18.6f, 20.2f, 22.5f, 26.2f}, {2.f, 3.4f, 5.5f, 7.3f, 9.2f, 11.2f, 12.6f, 13.4f, 14.8f, 15.25f, 17.9f, 19.f, 21.5f}};
                    static ACameraActor* Cam = nullptr; if (!Cam) { Cam = World->SpawnActor<ACameraActor>(); Cam->GetCameraComponent()->bConstrainAspectRatio = false; Cam->GetCameraComponent()->SetFieldOfView(34.f); if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->SetViewTarget(Cam); }
                    const FVector Look = Trio->GetBodyAt() + FVector(0, 0, 95.f), Eye = Look + Trio->GetHeading().RotateVector(FVector(430.f, -190.f, 20.f)); Cam->SetActorLocationAndRotation(Eye, (Look - Eye).Rotation());
                    const TArray<float>& W = Times[Trio->GetTake()]; if (R->Talk <= 3 && W.IsValidIndex(R->Still) && At >= W[R->Still]) { Shot(*FString::Printf(TEXT("Talk%d_%04.1f"), Trio->GetTake(), W[R->Still])); ++R->Still; }
                }
                if (R->Talk == 2 && T > 5.) { Chuck->SetTestHoldWorld((R->From - Trio->GetBodyAt()).GetSafeNormal2D()); if (T > 6.) { Chuck->SetTestHoldWorld(FVector::ZeroVector); R->bFree |= FVector::Dist2D(Chuck->GetActorLocation(), R->From) > 30.f; } }
                if (R->Talk > 3 && T > 5. && Trio->GetVoiceTime() < 15.f) Trio->SkipTo(Trio->GetTake() == 1 ? 24.5f : 20.f);   // (heard whole once)
                if (T > 40) { Check(false, TEXT("a talk ends")); Quit(); }
                return;
            }
            FString All; for (const FString& S : R->Said) All += S + TEXT(" | ");
            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_VOICE_SAID %d %s"), R->Talk, *All);
            if (R->Talk <= 3)
            {
                static const int32 Lines[3] = {6, 11, 6};
                Check(R->Turns == 7 && R->Said.Num() == Lines[R->Talk - 1], FString::Printf(TEXT("talk %d: all three speak (%d), its lines shown (%d)"), R->Talk, R->Turns, R->Said.Num()));
                Check(FMath::Min3(Trio->GetWidest(0), Trio->GetWidest(1), Trio->GetWidest(2)) > 3.f, FString::Printf(TEXT("talk %d: each one's jaw moves (%.1f %.1f %.1f)"), R->Talk, Trio->GetWidest(0), Trio->GetWidest(1), Trio->GetWidest(2)));
            }
            if (R->Talk <= 3) Check(R->Raised < R->Seen * .55f && R->Walked == 0, FString::Printf(TEXT("talk %d: the gnome's right hand is up %d of %d looks, not all the while; the centaur walked on in %d"), R->Talk, R->Raised, R->Seen, R->Walked));
            if (R->Talk == 2) Check(R->bLeft, TEXT("LEFT was reached"));
            if (R->Talk == 2) Check(R->bFree, FString::Printf(TEXT("he may walk while they talk (%.0f cm)"), FVector::Dist2D(Chuck->GetActorLocation(), R->From)));
            if (R->Talk < 5) { Next(0); return; }
            World->GetAuthGameMode<ADockGameMode>()->StartFromMenu(TEXT("FeyTowerStudy")); R->Said.Reset(); R->bShot = false; Next(3); return;
        }
        AFeyZephyros* Z = nullptr; for (TActorIterator<AFeyZephyros> It(World); It; ++It) { Z = *It; break; }
        if (!Z) { if (T > 30) { Check(false, TEXT("Zephyros there")); Quit(); } return; }
        if (Z->GetMutters() > R->Mutters) { R->Mutters = Z->GetMutters(); if (R->Mutters == 2) Check(R->Pause > 5.f && Z->GetMutter() == 1, FString::Printf(TEXT("the second mutter after a pause (%.1f s)"), R->Pause)); }
        if (R->Mutters == 1 && Z->GetMutter() < 0) R->Pause += .05f;
        if (Z->GetMutter() >= 0 && AFeyZephyros::GetSubtitle(Who, Text)) R->Said.Add(Text);
        if (R->Said.Num() == 2 && !R->bShot) { R->bShot = true; Shot(TEXT("Mutter")); }
        if (R->Mutters >= 2 && Z->GetMutter() < 0)
        {
            Check(R->Said.Num() == 11, FString::Printf(TEXT("his mutterings shown (%d)"), R->Said.Num())); Check(Z->GetWidestJaw() > 2.5f, FString::Printf(TEXT("his jaw moves (%.1f)"), Z->GetWidestJaw()));
            Check(Z->GetState() == AFeyZephyros::EState::Work && Z->GetNotices() == 0, TEXT("he has not noticed Chuck"));
            { int32 N = 0, Heard = 0, Hushed = 0; for (TActorIterator<AFeyGriffon> G(World); G; ++G) { ++N; Heard += G->Heard; Hushed += G->Hushed; } Check(N > 0 && Heard == 0, FString::Printf(TEXT("the griffons unheard from his study (%d of them, %d heard, %d kept back)"), N, Heard, Hushed)); }
            Quit(); return;
        }
        if (T > 75) { Check(false, FString::Printf(TEXT("he mutters (%d)"), R->Mutters)); Quit(); }
    }, .05f, true);
}
