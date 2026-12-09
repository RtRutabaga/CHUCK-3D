// -ChuckChultTest -ChuckCityThrowTest (Claude, 2026-12-08; CityThrow.h): the dev checkpoint "CityThrow" (on Zephyros' desk), his
// lines, the whole throw with its stills (CityThrow/), the handoff by the curbside bin, then a short walk under his own control.
#include "CitySetting.h"
#include "DockNPC.h"
#include "CityRaccoon.h"
#include "CityTraffic.h"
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
    struct FWait { FTimerHandle Timer; double Start = 0, Began = -1, Ended = -1; int32 Phase = 0, Failures = 0, RegionMid = -2; FVector Walk0 = FVector::ZeroVector; bool bDone = false; };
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
            if (Chuck->IsInCityThrow())
            {
                // (2026-12-08) Mid-flight only the throw's own track plays: the Feywild's music is gone (counted by the mode).
                if (W->RegionMid == -2 && T - W->Began > 20)
                {
                    const ADockGameMode* M = World->GetAuthGameMode<ADockGameMode>();
                    const ACityThrow* Scene = Chuck->GetCityThrow();
                    W->RegionMid = M ? M->CountMusicPlaying() : -1;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_TEST mid region_tracks=%d throw_music=%d"), W->RegionMid, Scene && Scene->IsMusicPlaying() ? 1 : 0);
                    W->Failures += W->RegionMid != 0 || !(Scene && Scene->IsMusicPlaying());
                }
                if (T - W->Began > 90) Quit(false, TEXT("ended=0"));
                return;
            }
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
            // (2026-12-08) The night city's own track has come in (DockGameMode's music region 60).
            const ADockGameMode* M = World->GetAuthGameMode<ADockGameMode>();
            const int32 Region = M ? M->GetMusicRegion() : -1;
            Quit(Moved > 150.f && Region == 60, FString::Printf(TEXT("handoff=%d walked=%.0f music_region=%d seconds=%.1f"), Handoff, Moved, Region, T));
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
            {
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOUR_BUILD lots=%d ladders=%d lamps=%d triangles=%d missing=%d"), S->GetLots(), S->GetLadders(), S->GetLamps(), S->GetTriangles(), S->GetMissing());
                // (2026-12-09) the metropolis: thousands of buildings, within its budget
                const bool bMetro = S->GetFarBuildings() >= 4000 && S->GetFarTriangles() < 220000;
                W->Failures += !bMetro;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOUR_METRO pass=%d far_buildings=%d far_triangles=%d"), bMetro ? 1 : 0, S->GetFarBuildings(), S->GetFarTriangles());
                // the people: businessmen and businesswomen with the 2D line, the homeless man seated with his two lines
                int32 Men = 0, Women = 0, Seated = 0, Lines = 0;
                for (const TWeakObjectPtr<ADockNPC>& N : S->GetPeople())
                {
                    if (!N.IsValid()) continue;
                    const EDockHuman K = N->GetKind();
                    Men += K == EDockHuman::Businessman; Women += K == EDockHuman::Businesswoman;
                    if (K == EDockHuman::HomelessMan) { Seated += N->IsSeated(); Lines += N->Lines.Num() == 1 && N->Lines[0] == TEXT("Hey there buddy!") && N->LaterLines.Num() == 1 && N->LaterLines[0].StartsWith(TEXT("The street runs out")); }
                    else Lines += N->Lines.Num() == 1 && N->Lines[0] == TEXT("Ah! A rat!") && N->HasMocap();
                }
                const bool bPeople = Men >= 3 && Women >= 3 && Seated == 1 && Lines == Men + Women + 1;
                W->Failures += !bPeople;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOUR_PEOPLE pass=%d businessmen=%d businesswomen=%d homeless_seated=%d lines_ok=%d"), bPeople ? 1 : 0, Men, Women, Seated, Lines);
            }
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
                {FVector(30000.f, -15000.f, 40000.f), FVector(-200000.f, 0.f, 5000.f)},   // (2026-12-09) the metropolis: west over the river to downtown
                {FVector(5000.f, 30000.f, 25000.f), FVector(0.f, -300000.f, 0.f)},       // and south over the warehouses to the harbour
                {FVector(3640.f, City::N2Y + 760.f, 75.f), FVector(3800.f, City::N2Y + 1110.f, 55.f)},   // the homeless man on the jazz street (CityPeople.cpp)
                {FVector(2900.f, 350.f, 150.f), FVector(3200.f, 950.f, 140.f)},              // a businessman on N1
                {FVector(-4550.f, -450.f, 150.f), FVector(-4200.f, -950.f, 145.f)},          // a businesswoman on N1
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

// -ChuckChultTest -ChuckCitySummitTest (Claude, 2026-12-08; CITY.md "Summits"): each summit's last climb from its foot to the
// top (a still from the top, and one from there out over the city), then the Art Deco tower's first chimney, climbed by wall
// jumps between the setback and its fin as a player would (kick off each wall a quarter second into its run, pull up at the lip).
void ReviewCitySummits(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CityArrival"));
    struct FRun { FTimerHandle Timer; double StepAt = 0, KickAt = -1; int32 Phase = 0, Summit = -1, Failures = 0, Reached = 0, Tries = 0, Jumps0 = 0, Hangs0 = 0; float MaxZ = 0; bool bDone = false, bGrabbed = false, bShot = false; int32 Hold = 0; ACameraActor* Cam = nullptr; };
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        auto* PC = Cast<APlayerController>(Chuck->GetController());
        const ACitySetting* S = ACitySetting::Get(World);
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        if (W->Hold > 0) { --W->Hold; return; }
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CitySummits/") + Name + TEXT(".png")), true, false); };
        auto Quit = [Owner, W](const FString& Note)
        {
            W->bDone = true;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SUMMIT_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        if (!S) { if (T > 10.0) { ++W->Failures; Quit(TEXT("city=0")); } return; }
        const TArray<ACitySetting::FCitySummit>& Summits = S->GetSummits();
        if (W->Phase == 0)   // the next summit: at its last ladder's foot, facing it, the stick toward it
        {
            if (W->Summit < 0 && T < 3.0) return;
            if (++W->Summit >= Summits.Num()) { W->Phase = 3; W->StepAt = Now; return; }
            const ACitySetting::FCitySummit& Sm = Summits[W->Summit];
            if (PC) PC->SetViewTarget(Chuck);
            Chuck->ResetAtLocation(CityWorld(Sm.Foot) + Sm.Out * 45.f + FVector(0, 0, 36.65f));   // (on a catwalk: 70 cm deep)
            Chuck->SetActorRotation((-Sm.Out).Rotation()); Chuck->Recenter();
            Chuck->SetTestHoldWorld(-Sm.Out);
            W->MaxZ = -1e9f; W->bGrabbed = false; W->Phase = 1; W->StepAt = Now;
            return;
        }
        if (W->Phase == 1)   // up it, off at the top
        {
            const ACitySetting::FCitySummit& Sm = Summits[W->Summit];
            W->bGrabbed |= Chuck->IsOnLadder();
            const float Z = static_cast<float>(CityLocal(Chuck->GetActorLocation()).Z);
            if (FMath::Fmod(T, 1.0) < 1.0 / 60.0) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SUMMIT_TRACE key=%s t=%.1f gait=%s at=%s"), Summits[W->Summit].Key, T, Chuck->GetGaitName(), *CityLocal(Chuck->GetActorLocation()).ToCompactString());
            W->MaxZ = FMath::Max(W->MaxZ, Z);
            const bool bTop = !Chuck->IsOnLadder() && Z > Sm.Top - 5.f && Chuck->GetCharacterMovement()->IsMovingOnGround();
            if (!bTop && T < 45.0) return;
            Chuck->SetTestHoldWorld(FVector::ZeroVector);
            W->Reached += bTop; W->Failures += !bTop;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SUMMIT key=%s reached=%d grabbed=%d top=%.0f max=%.0f seconds=%.1f at=%s"), Sm.Key, bTop ? 1 : 0, W->bGrabbed ? 1 : 0, Sm.Top, W->MaxZ, T, *CityLocal(Chuck->GetActorLocation()).ToCompactString());
            Shot(FString(Sm.Key) + TEXT("_Top"));
            W->Hold = 3; W->Phase = 2; W->StepAt = Now;
            return;
        }
        if (W->Phase == 2)   // the view from it, out over the city's middle
        {
            const ACitySetting::FCitySummit& Sm = Summits[W->Summit];
            if (!W->Cam)
            {
                FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                W->Cam = World->SpawnActor<ACameraActor>(P);
                W->Cam->GetCameraComponent()->SetFieldOfView(75.f); W->Cam->GetCameraComponent()->bConstrainAspectRatio = false;
            }
            if (!W->bShot)
            {
                const FVector From = CityWorld(Sm.Stand + FVector(0, 0, 160.f));
                const FVector To = CityWorld(FVector(5000.f, 4800.f, Sm.Top * .35f));
                W->Cam->SetActorLocationAndRotation(From, (To - From).Rotation());
                if (PC) PC->SetViewTarget(W->Cam);
                W->bShot = true; W->StepAt = Now; return;
            }
            if (T < 1.0) return;
            Shot(FString(Sm.Key) + TEXT("_View"));
            W->Hold = 3; W->bShot = false; W->Phase = 21; W->StepAt = Now;
            return;
        }
        if (W->Phase == 21)   // (2026-12-09) and out to the horizon toward downtown: the metropolis (CityMetropolis.cpp)
        {
            const ACitySetting::FCitySummit& Sm = Summits[W->Summit];
            if (!W->bShot)
            {
                const FVector From = CityWorld(Sm.Stand + FVector(0, 0, 160.f));
                const FVector To = CityWorld(FVector(City::DowntownAt.X, City::DowntownAt.Y + 30000.f, Sm.Top * .5f));
                W->Cam->SetActorLocationAndRotation(From, (To - From).Rotation());
                if (PC) PC->SetViewTarget(W->Cam);
                W->bShot = true; W->StepAt = Now; return;
            }
            if (T < 1.0) return;
            Shot(FString(Sm.Key) + TEXT("_Far"));
            W->Hold = 3; W->bShot = false; W->Phase = 0; W->StepAt = Now;
            return;
        }
        if (W->Phase == 3)   // the chimney: at its foot by the fin, facing it
        {
            if (PC) PC->SetViewTarget(Chuck);
            const FVector Foot = CityWorld(S->GetChimneyFoot()), Wall = S->GetChimneyWall();
            Chuck->ResetAtLocation(Foot + FVector(0, 0, 36.65f));
            Chuck->SetActorRotation(Wall.Rotation()); Chuck->Recenter();
            W->Jumps0 = Chuck->GetWallJumps(); W->Hangs0 = Chuck->GetHangs(); W->MaxZ = -1e9f;
            W->Phase = 4; W->StepAt = Now; W->KickAt = -1; ++W->Tries;
            return;
        }
        const FVector Wall = S->GetChimneyWall();
        const float Z = static_cast<float>(CityLocal(Chuck->GetActorLocation()).Z);
        W->MaxZ = FMath::Max(W->MaxZ, Z);
        const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround();
        if (W->Phase == 4)
        {
            if (T < .5) return;
            Shot(TEXT("ChimneyFoot"));
            {
                FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(CitySummitProbe), false, Chuck);
                const FVector From = Chuck->GetActorLocation() + FVector(0, 0, 5.f);
                const bool bHit = World->SweepSingleByChannel(Hit, From, From + Wall * 60.f, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(4.f), Q);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SUMMIT_CHIMNEY_PROBE hit=%d dist=%.1f normal=%s comp=%s"), bHit, bHit ? Hit.Distance : -1.f, *Hit.ImpactNormal.ToCompactString(), Hit.GetComponent() ? *Hit.GetComponent()->GetName() : TEXT("-"));
            }
            Chuck->SetTestHoldWorld(Wall); Chuck->JumpPressed();   // (held until the wall run: a one-off stick is overwritten)
            W->Phase = 5; W->StepAt = Now; return;
        }
        if (W->Phase == 5)
        {
            const bool bWall = Chuck->IsWallRunning();
            if (FMath::Fmod(T, 1.0) < 1.0 / 60.0) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SUMMIT_CHIMNEY_TRACE t=%.2f gait=%s at=%s"), T, Chuck->GetGaitName(), *CityLocal(Chuck->GetActorLocation()).ToCompactString());
            if (bWall && W->KickAt < 0) { W->KickAt = Now; Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetTestStick(FVector2D::ZeroVector); }
            if (!bWall) W->KickAt = -1;
            if (bWall && W->KickAt > 0 && Now - W->KickAt > .25) { Chuck->JumpPressed(); W->KickAt = -1; }
            if (Chuck->IsHanging()) { Shot(TEXT("ChimneyLip")); Chuck->JumpPressed(); W->Phase = 6; W->StepAt = Now; return; }
            if (bGround && Z > S->GetChimneyTop() - 5.f) { W->Phase = 6; W->StepAt = Now - 6.0; return; }   // (the last kick carried him over the lip)
            const bool bBack = bGround && Z < S->GetChimneyTop() - 100.f && T > 2.0;
            if ((bBack || T > 25.0) && W->Tries < 3) { W->Phase = 3; return; }
            if (T > 25.0) { ++W->Failures; Quit(FString::Printf(TEXT("chimney=0 tries=%d max=%.0f wall_jumps=%d"), W->Tries, W->MaxZ, Chuck->GetWallJumps() - W->Jumps0)); }
            return;
        }
        if (W->Phase == 6)   // pulled up onto the setback's roof
        {
            if (Chuck->IsHanging() && T > .4 && T < .5) Chuck->JumpPressed();
            const bool bUp = bGround && Z > S->GetChimneyTop() - 5.f;
            if (!bUp && T < 6.0) return;
            Shot(TEXT("ChimneyTop"));
            W->Failures += !bUp;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SUMMIT_CHIMNEY reached=%d tries=%d wall_jumps=%d hangs=%d max=%.0f top=%.0f"), bUp ? 1 : 0, W->Tries, Chuck->GetWallJumps() - W->Jumps0, Chuck->GetHangs() - W->Hangs0, W->MaxZ, S->GetChimneyTop());
            Quit(FString::Printf(TEXT("summits=%d reached=%d chimney=%d"), Summits.Num(), W->Reached, bUp ? 1 : 0));
        }
    }, 1.f / 60.f, true);
}

// -ChuckChultTest -ChuckCityRaccoonTest (Claude, 2026-12-09; CityRaccoon.h): the raccoons placed, a still of one at home; the
// courtyard's raccoon notices him, gives its tell and bites; three slashes kill it; the arrival's raccoon climbs the
// dumpster after him; and when he dies they are all home and alive again.
void ReviewCityRaccoons(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    using namespace City;
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CityArrival"));
    struct FRun { FTimerHandle Timer; double StepAt = 0; int32 Phase = 0, Failures = 0, Hold = 0, Sanity0 = 0, Slashes = 0, Bites0 = 0;
                  bool bDone = false, bNoticed = false, bWindup = false, bBitten = false, bKilled = false, bClimbed = false, bClimbShot = false, bReset = false;
                  float MaxFeet = -1e9f; ACameraActor* Cam = nullptr; };
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        auto* PC = Cast<APlayerController>(Chuck->GetController());
        const ACitySetting* S = ACitySetting::Get(World);
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        if (W->Hold > 0) { --W->Hold; return; }
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CityRaccoons/") + Name + TEXT(".png")), true, false); };
        auto Quit = [Owner, W](const FString& Note)
        {
            W->bDone = true;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_RACCOON_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        if (!S) { if (T > 20) { W->Failures++; Quit(TEXT("city=0")); } return; }
        const TArray<TWeakObjectPtr<ACityRaccoon>>& All = S->GetRaccoons();
        ACityRaccoon* Yard = All.IsValidIndex(4) ? All[4].Get() : nullptr;     // the courtyard's
        ACityRaccoon* Bins = All.IsValidIndex(0) ? All[0].Get() : nullptr;     // the arrival dumpster's
        auto Look = [W, PC, World](const FVector& From, const FVector& At)
        {
            if (!W->Cam)
            {
                FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                W->Cam = World->SpawnActor<ACameraActor>(P);
                W->Cam->GetCameraComponent()->SetFieldOfView(55.f); W->Cam->GetCameraComponent()->bConstrainAspectRatio = false;
            }
            W->Cam->SetActorLocationAndRotation(From, (At - From).Rotation());
            if (PC) PC->SetViewTarget(W->Cam);
        };
        if (W->Phase == 0)   // placed; a still of the courtyard's at home, Chuck far off
        {
            if (T < 3.0) return;
            int32 Alive = 0; for (const auto& R : All) Alive += R.IsValid() && !R->IsDead();
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_RACCOON_PLACED count=%d alive=%d"), All.Num(), Alive);
            W->Failures += All.Num() != 8 || Alive != 8 || !Yard || !Bins;
            if (!Yard || !Bins) { Quit(TEXT("placed=0")); return; }
            const FVector R = Yard->GetActorLocation();
            Look(R + Yard->GetActorRightVector() * 150.f + Yard->GetActorForwardVector() * 40.f + FVector(0, 0, 35.f), R + FVector(0, 0, 5.f));
            W->Phase = 1; W->StepAt = Now; return;
        }
        if (W->Phase == 1)
        {
            if (T < 1.5) return;
            Shot(TEXT("Raccoon_Home")); W->Hold = 3; W->Phase = 2; W->StepAt = Now; return;
        }
        if (W->Phase == 2)   // Chuck 2.4 m from it, still: it comes, crouches and hisses, bites
        {
            if (PC) PC->SetViewTarget(Chuck);
            const FVector R = Yard->GetHome();
            Chuck->ResetAtLocation(R + FVector(-240.f, 0, 36.65f - ACityRaccoon::HalfHeight + 2.f));
            Chuck->SetActorRotation(FRotator(0, 0, 0)); Chuck->Recenter();
            W->Sanity0 = Chuck->GetSanity(); W->Bites0 = Yard->GetBites();
            W->Phase = 3; W->StepAt = Now; return;
        }
        if (W->Phase == 3)
        {
            const ACityRaccoon::EState St = Yard->GetState();
            W->bNoticed |= St != ACityRaccoon::EState::Roam;
            W->bWindup |= St == ACityRaccoon::EState::Windup;
            if (Yard->GetBites() > W->Bites0 && Chuck->GetSanity() < W->Sanity0) W->bBitten = true;
            if (W->bBitten || T > 10.0)
            {
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_RACCOON_BITE noticed=%d windup=%d bitten=%d sanity=%d->%d seconds=%.1f"), W->bNoticed, W->bWindup, W->bBitten, W->Sanity0, Chuck->GetSanity(), T);
                W->Failures += !(W->bNoticed && W->bWindup && W->bBitten);
                W->Phase = 4; W->StepAt = Now;
            }
            return;
        }
        if (W->Phase == 4)   // three slashes, a little apart
        {
            if (T < .7 * (W->Slashes + 1)) return;
            Yard->TakeSlash(Yard->GetActorLocation() - Chuck->GetActorLocation());
            if (++W->Slashes < ACityRaccoon::Health) { if (Yard->IsDead()) { W->Failures++; } return; }
            W->bKilled = Yard->IsDead();
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_RACCOON_SLASH hits=%d dead=%d"), Yard->GetHitsTaken(), W->bKilled);
            W->Failures += !W->bKilled;
            W->Phase = 5; W->StepAt = Now; return;
        }
        if (W->Phase == 5)   // up on the arrival's dumpster lid: its raccoon climbs after him
        {
            if (T < 2.5) return;
            Chuck->SetSanity(AChuckCharacter::MaxSanity);
            Chuck->ResetAtLocation(CityWorld(FVector(-1500.f, -1040.f, CurbH + 146.f + 36.65f)));
            Chuck->SetActorRotation(FRotator(0, 90, 0)); Chuck->Recenter();
            W->MaxFeet = -1e9f; W->Phase = 6; W->StepAt = Now; return;
        }
        if (W->Phase == 6)
        {
            if (T < .3) return;   // (it is back home after his reset)
            const float Feet = static_cast<float>(Bins->GetActorLocation().Z) - ACityRaccoon::HalfHeight - static_cast<float>(CityOrigin().Z);
            W->MaxFeet = FMath::Max(W->MaxFeet, Feet);
            if (Bins->GetState() == ACityRaccoon::EState::Climb && !W->bClimbShot && Feet > CurbH + 50.f)
            {
                W->bClimbShot = true;
                const FVector R = Bins->GetActorLocation();
                Look(R + FVector(-170.f, 90.f, 30.f), R + FVector(0, 0, 10.f));
                Shot(TEXT("Raccoon_Climb")); W->Hold = 3; return;
            }
            if (PC && W->bClimbShot) PC->SetViewTarget(Chuck);
            const bool bTop = Bins->GetClimbs() > 0 && Feet > CurbH + 146.f - 8.f && Bins->GetCharacterMovement()->IsMovingOnGround();
            if (bTop || T > 10.0)
            {
                W->bClimbed = bTop;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_RACCOON_CLIMB climbed=%d climbs=%d feet=%.0f max=%.0f lid=%.0f state=%s seconds=%.1f"), bTop, Bins->GetClimbs(), Feet, W->MaxFeet, CurbH + 146.f, Bins->GetStateName(), T);
                W->Failures += !bTop;
                if (bTop) { const FVector R = Bins->GetActorLocation(); Look(R + FVector(-120.f, 150.f, 80.f), R); Shot(TEXT("Raccoon_OnLid")); W->Hold = 3; }
                W->Phase = 7; W->StepAt = Now;
            }
            return;
        }
        if (W->Phase == 7)   // he dies: all home and alive again
        {
            if (T < .5) return;
            if (PC) PC->SetViewTarget(Chuck);
            Chuck->RespawnAtAreaStart();
            W->Phase = 8; W->StepAt = Now; return;
        }
        if (W->Phase == 8)
        {
            if (T < 1.0) return;
            int32 Alive = 0, AtHome = 0;
            for (const auto& R : All) if (R.IsValid()) { Alive += !R->IsDead(); AtHome += FVector::Dist2D(R->GetActorLocation(), R->GetHome()) < 80.f; }
            W->bReset = Alive == All.Num() && AtHome == All.Num();
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_RACCOON_RESET alive=%d home=%d of=%d"), Alive, AtHome, All.Num());
            W->Failures += !W->bReset;
            Quit(FString::Printf(TEXT("placed=%d bitten=%d windup=%d killed=%d climbed=%d reset=%d"), All.Num(), W->bBitten, W->bWindup, W->bKilled, W->bClimbed, W->bReset));
        }
    }, 1.f / 60.f, true);
}

// -ChuckChultTest -ChuckCityTrafficTest (Claude, 2026-12-09; CityTraffic.h): the highway's lanes and vehicles, moving; stills
// along the highway, of a vehicle close and of a tunnel mouth; every lane's gaps where N1 crosses it (the crossing can be
// learned: a gap long enough in each lane, no vehicle nose to tail); a vehicle bearing down on him in its lane sounds its
// horn and hits him: thrown clear, two Sanity, never pinned.
void ReviewCityTraffic(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    using namespace City;
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CityHighway"));
    struct FRun { FTimerHandle Timer; double StepAt = 0; int32 Phase = 0, Failures = 0, Hold = 0, Hold0 = 0, Hits0 = 0, Horns0 = 0, Sanity0 = 0, Frames = 0, Lane = 2;
                  bool bDone = false, bMoving = false, bHit = false, bThrown = false, bClear = false, bGaps = false; TArray<FVector> Pos0; ACameraActor* Cam = nullptr; };
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        auto* PC = Cast<APlayerController>(Chuck->GetController());
        ACityTraffic* Tr = ACityTraffic::Get(World);
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        ++W->Frames;
        if (W->Hold > 0) { --W->Hold; return; }
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CityTraffic/") + Name + TEXT(".png")), true, false); };
        auto Quit = [Owner, W](const FString& Note)
        {
            W->bDone = true;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        auto Look = [W, PC, World](const FVector& FromL, const FVector& AtL)
        {
            if (!W->Cam)
            {
                FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                W->Cam = World->SpawnActor<ACameraActor>(P);
                W->Cam->GetCameraComponent()->SetFieldOfView(65.f); W->Cam->GetCameraComponent()->bConstrainAspectRatio = false;
            }
            W->Cam->SetActorLocationAndRotation(CityWorld(FromL), (AtL - FromL).Rotation());
            if (PC) PC->SetViewTarget(W->Cam);
        };
        if (!Tr) { if (T > 20) { W->Failures++; Quit(TEXT("traffic=0")); } return; }
        const TArray<ACityTraffic::FCar>& Cars = Tr->GetCars();
        if (W->Phase == 0)   // built; positions now and a second later
        {
            if (T < 3.0) return;
            W->Pos0.Reset(); for (const auto& C : Cars) W->Pos0.Add(C.Pos);
            W->Phase = 1; W->StepAt = Now; return;
        }
        if (W->Phase == 1)
        {
            if (T < 1.0) return;
            int32 Moved = 0; for (int32 I = 0; I < Cars.Num(); ++I) Moved += FVector::Dist(Cars[I].Pos, W->Pos0[I]) > 300.f;
            W->bMoving = Moved == Cars.Num();
            // the gaps at N1's crossing line, per lane, in seconds (one loop's worth)
            FString Gaps; int32 GoodLanes = 0;
            const TArray<ACityTraffic::FLane>& Lanes = Tr->GetLanes();
            for (int32 L = 0; L < Lanes.Num(); ++L)
            {
                TArray<TPair<float, float>> Along;   // (front, rear) distance along the loop
                for (int32 I = 0; I < Cars.Num(); ++I) if (Cars[I].Lane == L) Along.Add({Cars[I].Start + Cars[I].Len * .5f, Cars[I].Start - Cars[I].Len * .5f});
                Along.Sort([](const TPair<float, float>& A, const TPair<float, float>& B) { return A.Key < B.Key; });
                float MinG = 1e9f, MaxG = 0.f;
                for (int32 I = 0; I < Along.Num(); ++I)
                {
                    const TPair<float, float>& Behind = Along[I], &Ahead = Along[(I + 1) % Along.Num()];
                    float G = Ahead.Value - Behind.Key; if (G < 0) G += Tr->GetLoop();
                    MinG = FMath::Min(MinG, G); MaxG = FMath::Max(MaxG, G);
                }
                const float Sp = Lanes[L].Speed;
                GoodLanes += MinG / Sp >= .6f && MaxG / Sp >= 2.5f;
                Gaps += FString::Printf(TEXT(" L%d=%.1f-%.1fs"), L, MinG / Sp, MaxG / Sp);
            }
            W->bGaps = GoodLanes == Lanes.Num();
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC_BUILT lanes=%d vehicles=%d moved=%d triangles=%d missing=%d gaps_ok=%d%s"), Lanes.Num(), Cars.Num(), Moved, Tr->GetTriangles(), Tr->GetMissing(), GoodLanes, *Gaps);
            W->Failures += !W->bMoving || !W->bGaps || Tr->GetMissing() != 0 || Lanes.Num() != 8;
            Look(FVector(17050.f, 1500.f, 420.f), FVector(19200.f, 7500.f, 40.f));
            W->Phase = 2; W->StepAt = Now; return;
        }
        if (W->Phase == 2) { if (T < 1.0) return; Shot(TEXT("Traffic_Highway")); W->Hold = 3; W->Phase = 3; W->StepAt = Now; return; }
        if (W->Phase == 3)   // a vehicle close, side on (the slowest lane's next one coming up the highway)
        {
            int32 Best = INDEX_NONE; float BestD = 1e9f;
            for (int32 I = 0; I < Cars.Num(); ++I)
                if (Cars[I].Lane == 6 && Cars[I].Pos.Y > -3000.f && Cars[I].Pos.Y < 12000.f && FMath::Abs(Cars[I].Pos.Y - 2500.f) < BestD) { BestD = FMath::Abs(Cars[I].Pos.Y - 2500.f); Best = I; }
            if (Best == INDEX_NONE) { if (T > 30.0) { W->Phase = 4; W->StepAt = Now; } return; }
            const FVector C = Cars[Best].Pos;
            Look(C + FVector(-300.f, -620.f, 260.f), C + FVector(0, 0, 60.f));   // (from the median; following it a moment: the still is taken a frame late)
            if (++W->Hold0 < 20) return;
            Shot(FString::Printf(TEXT("Traffic_Close_%d"), static_cast<int32>(Cars[Best].Type))); W->Hold = 3; W->Phase = 4; W->StepAt = Now; return;
        }
        if (W->Phase == 4) { Look(FVector(19300.f, -1000.f, 260.f), FVector(19000.f, EndS + TunnelLen, 320.f)); W->Phase = 5; W->StepAt = Now; return; }
        if (W->Phase == 5) { if (T < 1.5) return; Shot(TEXT("Traffic_TunnelSouth")); W->Hold = 3; W->Phase = 6; W->StepAt = Now; return; }
        if (W->Phase == 6)   // in lane A3, ahead of its next vehicle coming (8 m off, in the open highway)
        {
            if (PC) PC->SetViewTarget(Chuck);
            int32 Next = INDEX_NONE;
            for (int32 I = 0; I < Cars.Num(); ++I)
            {
                const ACityTraffic::FCar& C = Cars[I];
                if (C.Lane != W->Lane) continue;
                const float Ahead = C.Pos.Y - (C.Len * .5f + 800.f);   // (southbound: he stands south of it)
                if (Ahead > EndS + TunnelLen + 1500.f && Ahead < EndN - TunnelLen - 1500.f && FMath::Abs(Ahead) > WalkOut + 600.f && FMath::Abs(Ahead - N2Y) > WalkOut + 600.f) { Next = I; break; }
            }
            if (Next == INDEX_NONE) { if (T > 20.0) { W->Failures++; Quit(TEXT("hit_setup=0")); } return; }
            const ACityTraffic::FCar& C = Cars[Next];
            Chuck->SetSanity(AChuckCharacter::MaxSanity);
            Chuck->ResetAtLocation(CityWorld(FVector(Tr->GetLanes()[W->Lane].X, C.Pos.Y - (C.Len * .5f + 800.f), 36.65f + 1.f)));
            Chuck->SetActorRotation(FRotator(0, 0, 0)); Chuck->Recenter();
            W->Hits0 = Tr->GetHits(); W->Horns0 = Tr->GetHorns(); W->Sanity0 = Chuck->GetSanity();
            W->Phase = 7; W->StepAt = Now; return;
        }
        if (W->Phase == 7)
        {
            if (!W->bHit && Tr->GetHits() > W->Hits0) { W->bHit = true; W->StepAt = Now; return; }
            if (W->bHit)
            {
                W->bThrown |= Chuck->IsThrown();
                if (T > .25 && T < .3) Shot(TEXT("Traffic_Hit"));
                if (T < 3.5) return;
                const FVector L = CityLocal(Chuck->GetActorLocation());
                bool bInside = false;
                for (const auto& C : Cars)
                    bInside |= FMath::Abs(L.X - C.Pos.X) < C.HalfW && FMath::Abs(L.Y - C.Pos.Y) < C.Len * .5f;
                const float LaneX = Tr->GetLanes()[W->Lane].X;
                bool bInLane = false; for (const auto& Ln : Tr->GetLanes()) bInLane |= FMath::Abs(L.X - Ln.X) < 150.f;
                W->bClear = !bInside && !bInLane && FMath::Abs(L.X - LaneX) > 120.f && Chuck->GetCharacterMovement()->IsMovingOnGround() && !Chuck->IsThrown();
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC_HIT_RESULT hit=%d thrown=%d sanity=%d->%d horns=%d clear=%d inside=%d at=%s gait=%s"),
                    W->bHit, W->bThrown, W->Sanity0, Chuck->GetSanity(), Tr->GetHorns() - W->Horns0, W->bClear, bInside, *L.ToCompactString(), Chuck->GetGaitName());
                W->Failures += !(W->bThrown && Chuck->GetSanity() <= W->Sanity0 - 2 && Tr->GetHorns() > W->Horns0 && W->bClear);
                W->Phase = 8; W->StepAt = Now; W->Frames = 0;
                return;
            }
            if (T > 6.0) { W->Failures++; UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC_HIT_RESULT hit=0 at=%s"), *CityLocal(Chuck->GetActorLocation()).ToCompactString()); W->Phase = 8; W->StepAt = Now; W->Frames = 0; }
            return;
        }
        if (W->Phase == 8)   // the frame rate by the highway, the traffic going by (4 s)
        {
            if (T < .1) { Chuck->SetSanity(AChuckCharacter::MaxSanity); Chuck->ResetAtLocation(CitySpotWorld(CitySpotOf(TEXT("CityHighway")))); W->Frames = 0; return; }
            if (T < 4.1) return;
            const float Fps = W->Frames / 4.f;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC_FPS fps=%.0f"), Fps);
            Quit(FString::Printf(TEXT("lanes=%d vehicles=%d moving=%d gaps=%d hit=%d thrown=%d clear=%d"), Tr->GetLanes().Num(), Cars.Num(), W->bMoving, W->bGaps, W->bHit, W->bThrown, W->bClear));
        }
    }, 1.f / 60.f, true);
}
