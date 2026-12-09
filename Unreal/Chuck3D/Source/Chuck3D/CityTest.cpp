// -ChuckChultTest -ChuckCityThrowTest (Claude, 2026-12-08; CityThrow.h): the dev checkpoint "CityThrow" (on Zephyros' desk), his
// lines, the whole throw with its stills (CityThrow/), the handoff by the curbside bin, then a short walk under his own control.
#include "CitySetting.h"
#include "DockNPC.h"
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
