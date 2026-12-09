// -ChuckChultTest -ChuckCityThrowTest (Claude, 2026-12-08; CityThrow.h): the dev checkpoint "CityThrow" (on Zephyros' desk), his
// lines, the whole throw with its stills (CityThrow/), the handoff by the curbside bin, then a short walk under his own control.
#include "CitySetting.h"
#include "CityThrow.h"
#include "ChuckCharacter.h"
#include "DockGameMode.h"
#include "FeyZephyros.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "ChuckClimbable.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"

void ReviewCityThrow(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CityThrow"));
    struct FWait { FTimerHandle Timer; double Start = 0, Began = -1, Ended = -1; int32 Phase = 0, Failures = 0; FVector Walk0 = FVector::ZeroVector; bool bDone = false; };
    auto W = MakeShared<FWait>(); W->Start = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        const double Now = World->GetTimeSeconds(), T = Now - W->Start;
        auto Quit = [Owner, W](bool bPass, const FString& Note)
        {
            W->bDone = true; W->Failures += !bPass;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        if (W->Phase == 0)   // on the desk: noticed, his lines, the throw begins
        {
            if (Chuck->IsInCityThrow()) { W->Began = T; W->Phase = 1; UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_TEST began t=%.1f"), T); return; }
            if (T > 45) Quit(false, TEXT("began=0"));
            return;
        }
        if (W->Phase == 1)   // the scene runs to its end
        {
            if (Chuck->IsInCityThrow()) { if (T - W->Began > 90) Quit(false, TEXT("ended=0")); return; }
            W->Ended = T; W->Phase = 2; return;
        }
        if (W->Phase == 2)   // settled by the curbside bin, then a short walk under his own control
        {
            if (T - W->Ended < 2.5) return;
            const ACitySetting* S = ACitySetting::Get(World);
            const float Off = static_cast<float>(FVector::Dist2D(Chuck->GetActorLocation(), CitySpawn()));
            const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround();
            FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("CityThrow/Handoff.png"), true, false);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_TEST handoff city=%d missing=%d in_city=%d off=%.0f ground=%d sanity=%d lamps=%d rain=%d triangles=%d"),
                S != nullptr, S ? S->GetMissing() : -1, InCity(Chuck->GetActorLocation()) ? 1 : 0, Off, bGround ? 1 : 0, Chuck->GetSanity(), S ? S->GetLamps() : 0, S ? S->GetRainDrops() : 0, S ? S->GetTriangles() : 0);
            const bool bOk = S && S->GetMissing() == 0 && InCity(Chuck->GetActorLocation()) && Off < 60.f && bGround && Chuck->GetSanity() == AChuckCharacter::MaxSanity && S->GetRainDrops() > 100;
            W->Failures += !bOk;
            W->Walk0 = Chuck->GetActorLocation(); W->Phase = 3; W->Ended = T;
            Chuck->SetTestHoldWorld(FVector(1, 0, 0));
            return;
        }
        if (W->Phase == 3)
        {
            if (T - W->Ended < 3.5) return;
            Chuck->SetTestHoldWorld(FVector::ZeroVector);
            const float Moved = static_cast<float>(FVector::Dist2D(Chuck->GetActorLocation(), W->Walk0));
            FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("CityThrow/Walk.png"), true, false);
            const int32 Handoff = W->Failures == 0 ? 1 : 0;
            Quit(Moved > 150.f, FString::Printf(TEXT("handoff=%d walked=%.0f seconds=%.1f"), Handoff, Moved, T));
        }
    }, .1f, true);
}

// -ChuckChultTest -ChuckCityTourTest (Claude, 2026-12-08; CITY.md "Night city layout"): each night city spot from the menu
// (standing on the ground, in the city, the respawn there being his own spot), a still from each, high stills over the
// city, the frame rate, then a wall ladder climbed from the sidewalk to a roof.
void ReviewCityTour(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    struct FTour { FTimerHandle Timer; double Start = 0, StepAt = 0; int32 Phase = 0, Spot = -1, Failures = 0, Frames = 0, Ladder = -1; double FpsAt = 0; float MaxZ = 0; bool bDone = false; bool bGrabbed = false, bShot = false; int32 Hold = 0; ACameraActor* Cam = nullptr; };
    auto W = MakeShared<FTour>(); W->Start = W->StepAt = World->GetTimeSeconds(); W->Failures = Failures;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        auto* PC = Cast<APlayerController>(Chuck->GetController());
        ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        ++W->Frames;
        if (W->Hold > 0) { --W->Hold; return; }   // (a still is taken at the frame's end: stay put for it)
        auto Quit = [Owner, W](const FString& Note)
        {
            W->bDone = true;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOUR_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CityTour/") + Name + TEXT(".png")), true, false); };
        if (W->Phase == 0)   // the spots, one by one: start there, settle, check, still
        {
            if (W->Spot >= 0 && T < 3.0) return;
            if (W->Spot >= 0 && !W->bShot)
            {
                const FCitySpot& Sp = CitySpots()[W->Spot];
                const FVector At = Chuck->GetActorLocation();
                const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround();
                const float Off = static_cast<float>(FVector::Dist2D(At, CitySpotWorld(W->Spot)));
                const float Back = static_cast<float>(FVector::Dist2D(Chuck->GetAreaStartLocation(), CitySpotWorld(W->Spot)));
                const bool bOk = bGround && InCity(At) && Off < 60.f && Back < 1.f && CityLocal(At).Z > 0.f;
                W->Failures += !bOk;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOUR_SPOT key=%s pass=%d ground=%d off=%.0f respawn_off=%.0f at=%s"), Sp.Key, bOk ? 1 : 0, bGround ? 1 : 0, Off, Back, *CityLocal(At).ToCompactString());
                Shot(Sp.Key);
                W->Hold = 3; W->bShot = true;
                return;
            }
            W->bShot = false;
            if (++W->Spot < CitySpots().Num())
            {
                const bool bStarted = Mode && Mode->StartFromMenu(CitySpots()[W->Spot].Key);
                W->Failures += !bStarted; W->StepAt = Now;
                return;
            }
            W->Phase = 1; W->StepAt = Now; W->Spot = 0;
            if (const ACitySetting* S = ACitySetting::Get(World))
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOUR_BUILD lots=%d ladders=%d lamps=%d triangles=%d missing=%d"), S->GetLots(), S->GetLadders(), S->GetLamps(), S->GetTriangles(), S->GetMissing());
            FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            W->Cam = World->SpawnActor<ACameraActor>(P);
            W->Cam->GetCameraComponent()->SetFieldOfView(70.f); W->Cam->GetCameraComponent()->bConstrainAspectRatio = false;
            return;
        }
        if (W->Phase == 1)   // high views over the city (local: from, to)
        {
            static const FVector Views[][2] = {
                {FVector(-12000.f, -12000.f, 12000.f), FVector(6000.f, 5000.f, 0.f)},
                {FVector(16000.f, -9000.f, 9000.f), FVector(20000.f, 5000.f, 0.f)},
                {FVector(-2500.f, 4800.f, 4000.f), FVector(300.f, 4800.f, 0.f)},
                {FVector(12000.f, 4000.f, 7000.f), FVector(-20000.f, 4000.f, 4000.f)},
                {FVector(18000.f, 4700.f, 300.f), FVector(22000.f, 4700.f, 200.f)},
            };
            constexpr int32 NV = UE_ARRAY_COUNT(Views);
            if (T < 1.5) return;
            if (W->Spot > 0 && !W->bShot) { Shot(FString::Printf(TEXT("High%d"), W->Spot - 1)); W->Hold = 3; W->bShot = true; return; }
            W->bShot = false;
            if (W->Spot < NV && W->Cam && PC)
            {
                const FVector From = CityWorld(Views[W->Spot][0]), To = CityWorld(Views[W->Spot][1]);
                W->Cam->SetActorLocationAndRotation(From, (To - From).Rotation());
                PC->SetViewTarget(W->Cam);
                ++W->Spot; W->StepAt = Now;
                return;
            }
            if (PC) PC->SetViewTarget(Chuck);
            W->Phase = 2; W->StepAt = Now; W->Frames = 0; W->FpsAt = FPlatformTime::Seconds();
            if (Mode) Mode->StartFromMenu(TEXT("CityArrival"));
            return;
        }
        if (W->Phase == 2)   // the frame rate at the arrival, looking up the street (5 s)
        {
            if (T < 5.0) return;
            const double Real = FPlatformTime::Seconds() - W->FpsAt;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOUR_FPS ticks=%d seconds=%.1f"), W->Frames, Real);
            // a wall ladder from the sidewalk to a roof (the lowest, nearest the arrival)
            const TArray<FChuckClimbable>& All = GetChuckClimbables();
            float Best = 1e30f;
            for (int32 I = 0; I < All.Num(); ++I)
            {
                const FVector L = CityLocal(All[I].Foot);
                if (!InCity(All[I].Foot) || FMath::Abs(L.Z - City::CurbH) > 1.f || All[I].TopZ - All[I].Foot.Z < 300.f) continue;
                const float D = static_cast<float>(L.Size2D());
                if (D < Best) { Best = D; W->Ladder = I; }
            }
            if (W->Ladder < 0) { W->Failures++; Quit(TEXT("ladder=none")); return; }
            const FChuckClimbable& C = All[W->Ladder];
            Chuck->ResetAtLocation(C.Foot + C.Out * 110.f + FVector(0, 0, 36.65f));
            Chuck->SetActorRotation((-C.Out).Rotation()); Chuck->Recenter();
            Chuck->SetTestHoldWorld(-C.Out);
            W->MaxZ = 0; W->Phase = 3; W->StepAt = Now;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOUR_LADDER index=%d foot=%s top=%.0f"), W->Ladder, *CityLocal(C.Foot).ToCompactString(), C.TopZ - C.Foot.Z);
            return;
        }
        if (W->Phase == 3)
        {
            const FChuckClimbable& C = GetChuckClimbables()[W->Ladder];
            W->bGrabbed |= Chuck->IsOnLadder();
            W->MaxZ = FMath::Max(W->MaxZ, static_cast<float>(Chuck->GetActorLocation().Z - C.Foot.Z));
            if (FMath::IsNearlyEqual(T, 4.0, .06)) Shot(TEXT("LadderClimb"));
            const bool bTop = !Chuck->IsOnLadder() && Chuck->GetActorLocation().Z > C.TopZ - 5.f && Chuck->GetCharacterMovement()->IsMovingOnGround();
            if (!bTop && T < 40.0) return;
            Chuck->SetTestHoldWorld(FVector::ZeroVector);
            Shot(TEXT("LadderTop"));
            W->Failures += !bTop;
            Quit(FString::Printf(TEXT("ladder_grab=%d ladder_top=%d rise=%.0f of=%.0f seconds=%.1f gait=%s"), W->bGrabbed ? 1 : 0, bTop ? 1 : 0, W->MaxZ, C.TopZ - C.Foot.Z, T, Chuck->GetGaitName()));
        }
    }, 1.f / 60.f, true);
}
