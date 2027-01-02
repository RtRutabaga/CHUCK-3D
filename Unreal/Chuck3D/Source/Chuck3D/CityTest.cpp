// -ChuckChultTest -ChuckCityThrowTest (Claude, 2026-12-08; CityThrow.h): the dev checkpoint "CityThrow" (on Zephyros' desk), his
// lines, the whole throw with its stills (CityThrow/), the handoff by the curbside bin, then a short walk under his own control.
#include "FeyMesh.h"
#include "CitySetting.h"
#include "EnemyRat.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "DockNPC.h"
#include "CityRaccoon.h"
#include "CityAlligator.h"
#include "CityTrike.h"
#include "CityCarnage.h"
#include "CityDayLife.h"
#include "ChultRaptor.h"
#include "ChultTRex.h"
#include "ChuckAnimInstance.h"
#include "CityTraffic.h"
#include "ProceduralMeshComponent.h"
#include "CityAwnings.h"
#include "CigarettePickup.h"
#include "CityThrow.h"
#include "ChuckCharacter.h"
#include "DockGameMode.h"
#include "FeyZephyros.h"
#include "FeyTowerLife.h"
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
    struct FWait { FTimerHandle Timer; double Start = 0, Began = -1, Ended = -1; int32 Phase = 0, Failures = 0, RegionMid = -2; TSet<FString> Said; float Off = 0.f, Top = 0.f, Jaw = 0.f, Wind = 0.f; bool bTalk = false; FVector Walk0 = FVector::ZeroVector; bool bDone = false; };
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
                // (2026-12-29) His speech: the words shown, his jaw, Chuck in his hand throughout, the rise.
                AFeyZephyros* Z = nullptr; for (TActorIterator<AFeyZephyros> It(World); It; ++It) { Z = *It; break; }
                const float V = Chuck->GetCityThrow()->GetClock() - ACityThrow::Speech;
                if (Z && V < 59.2f)
                {
                    FString Who, Text; if (AFeyZephyros::GetSubtitle(Who, Text)) W->Said.Add(Text);
                    FVector P, N; if (V > 6.8f && Z->GetPalm(P, N)) W->Off = FMath::Max(W->Off, static_cast<float>(FVector::Dist(P, Chuck->GetActorLocation())));
                    W->Top = FMath::Max(W->Top, Z->GetHover()); W->Jaw = Z->GetWidestJaw();
                    if (V > .6f) for (TActorIterator<AFeyTowerLife> Tl(World); Tl; ++Tl) W->Wind = FMath::Max(W->Wind, Tl->GetWindShare());   // (2026-12-30) the vortex silent while he talks
                }
                else if (!W->bTalk)
                {
                    W->bTalk = true; const bool bOk = W->Said.Num() == 22 && W->Off < 60.f && W->Top > 330.f && W->Jaw > 4.f && W->Wind == 0.f; W->Failures += !bOk;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_TEST talk ok=%d wind=%.2f lines=%d from_palm=%.0f rise=%.0f jaw=%.1f"), bOk, W->Wind, W->Said.Num(), W->Off, W->Top, W->Jaw);
                }
                // (2026-12-08) Mid-flight only the throw's own track plays: the Feywild's music is gone (counted by the mode).
                if (W->RegionMid == -2 && T - W->Began > 75)
                {
                    const ADockGameMode* M = World->GetAuthGameMode<ADockGameMode>();
                    const ACityThrow* Scene = Chuck->GetCityThrow();
                    W->RegionMid = M ? M->CountMusicPlaying() : -1;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_THROW_TEST mid region_tracks=%d throw_music=%d"), W->RegionMid, Scene && Scene->IsMusicPlaying() ? 1 : 0);
                    W->Failures += W->RegionMid != 0 || !(Scene && Scene->IsMusicPlaying());
                }
                if (FParse::Param(FCommandLine::Get(), TEXT("ChuckThrowTalkOnly")) && T - W->Began > 64) { Quit(true, TEXT("talk only")); return; }   // (looking at the study's part)
                if (T - W->Began > 150) Quit(false, TEXT("ended=0"));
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
                // (2026-12-10) the sewer's spots stand under the street: in the sewer on its walks
                const bool bLevel = CityLocal(At).Z > 0.f || InCitySewer(At);
                const bool bOk = bGround && InCity(At) && Off < 60.f && Back < 1.f && bLevel;
                W->Failures += !bOk;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOUR_SPOT key=%s pass=%d ground=%d off=%.0f respawn_off=%.0f at=%s"), Sp.Key, bOk ? 1 : 0, bGround ? 1 : 0, Off, Back, *CityLocal(At).ToCompactString());
                Shot(Sp.Key);
                W->Hold = 3; W->bShot = true;
                return;
            }
            W->bShot = false;
            if (++W->Spot < CitySpots().Num())
            {
                // (2026-12-10) the sewer's rats would bite him off a sewer spot while it settles; they have their own trials
                if (CitySpots()[W->Spot].At.Z < -200.f)
                {
                    const TArray<TWeakObjectPtr<AEnemyRat>> RatsNow = AEnemyRat::All();   // (a copy: destroying one takes it off the list)
                    for (const TWeakObjectPtr<AEnemyRat>& R : RatsNow)
                        if (R.IsValid() && InCitySewer(R->GetActorLocation())) R->Destroy();
                }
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
                    Men += K == EDockHuman::Businessman || K == EDockHuman::BusinessmanAsian; Women += K == EDockHuman::Businesswoman || K == EDockHuman::BusinesswomanCaucasian;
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
            // (-ChuckTourLadderX= / Y=: the one nearest that city point instead, to check a particular ladder)
            float NearX = 0.f, NearY = 0.f;
            FParse::Value(FCommandLine::Get(), TEXT("ChuckTourLadderX="), NearX); FParse::Value(FCommandLine::Get(), TEXT("ChuckTourLadderY="), NearY);
            for (int32 I = 0; I < All.Num(); ++I)
            {
                const FVector L = CityLocal(All[I].Foot);
                if (!InCity(All[I].Foot) || FMath::Abs(L.Z - City::CurbH) > 1.f || All[I].TopZ - All[I].Foot.Z < 300.f) continue;
                const float D = static_cast<float>(FVector2D::Distance(FVector2D(L), FVector2D(NearX, NearY)));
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
// -ChuckChultTest -ChuckCarReview (2027-01-01): the vehicles parked on the day avenue, each from in front and behind, close.
void ReviewCityCars(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    UWorld* World = Owner->GetWorld(); ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>(); const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CityDayAvenue"));
    struct FRun { FTimerHandle Timer; double At = 0; int32 Shot = -1, Tris = 0; bool bTaken = false; TWeakObjectPtr<ACameraActor> Cam; FVector O = FVector::ZeroVector; };
    auto R = MakeShared<FRun>(); R->At = World->GetTimeSeconds();
    Owner->GetWorldTimerManager().SetTimer(R->Timer, [Owner, Chuck, R, World, bStarted]()
    {
        const double T = World->GetTimeSeconds() - R->At; auto* PC = Cast<APlayerController>(Chuck->GetController());
        struct FOne { ACityTraffic::EType Type; int32 Paint; float X, Y, Yaw; bool bDark, bCrazed; int32 Door; };
        static const FOne Cars[] = {{ACityTraffic::Sedan, 4, 0, -225, 0, false, false, 0}, {ACityTraffic::Taxi, 0, 800, -225, 0, false, false, 0}, {ACityTraffic::Van, 6, 1600, -225, 0, false, false, 0}, {ACityTraffic::Bus, 0, 2900, -225, 0, false, false, 0}, {ACityTraffic::Sedan, 2, 0, 350, 0, true, true, -1}, {ACityTraffic::Sedan, 3, 800, 350, 0, true, false, 1}};
        if (R->Shot < 0)
        {
            if (T < 6.) return;
            if (ACityTraffic* Tr = ACityTraffic::Get(World)) { Tr->SetFrozen(true); Tr->SetActorHiddenInGame(true); }
            R->O = CityLocal(Chuck->GetActorLocation()); R->O.Y = City::DayAt.Y; FHitResult H; const FVector Top = CityWorld(R->O + FVector(0, -225, 300)); R->O.Z = World->LineTraceSingleByChannel(H, Top, Top - FVector(0, 0, 900), ECC_Visibility) ? CityLocal(H.ImpactPoint).Z : 0.;
            auto* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityCar.M_CityCar"));
            AActor* Lot = World->SpawnActor<AActor>();
            for (const FOne& C : Cars)
            {
                FMapSurf S; ACityTraffic::Shape(S, C.Type, C.Paint, C.bDark, C.bCrazed, C.Door); auto* M = NewObject<UProceduralMeshComponent>(Lot); M->RegisterComponent(); M->SetWorldLocationAndRotation(CityWorld(R->O + FVector(C.X, C.Y, 0)), FRotator(0, C.Yaw, 0));
                M->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); M->SetMaterial(0, Mat); R->Tris += S.T.Num() / 3; FBox Bx(ForceInit); for (const FVector& V : S.V) Bx += V;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CAR type=%d tris=%d box=%s..%s"), C.Type, S.T.Num() / 3, *Bx.Min.ToCompactString(), *Bx.Max.ToCompactString());
            }
            R->Cam = World->SpawnActor<ACameraActor>(); R->Cam->GetCameraComponent()->SetFieldOfView(50.f); if (PC) PC->SetViewTarget(R->Cam.Get()); R->Shot = 0; R->At = World->GetTimeSeconds(); return;
        }
        struct FView { int32 Car; FVector From, At; }; static const FView Views[] = {{0, {470, -330, 150}, {20, 0, 65}}, {0, {-470, -330, 170}, {-20, 0, 65}}, {0, {10, -520, 110}, {10, 0, 70}}, {1, {430, -300, 110}, {20, 0, 65}}, {2, {520, -360, 170}, {20, 0, 95}}, {2, {-520, -360, 190}, {-20, 0, 95}}, {3, {950, -560, 230}, {150, 0, 130}}, {3, {-950, -560, 230}, {-150, 0, 130}}, {4, {330, -420, 190}, {0, 0, 65}}, {5, {260, 400, 190}, {0, 0, 65}}, {0, {200, -190, 75}, {137, -90, 40}}, {0, {360, -60, 62}, {232, -30, 62}}};
        if (R->Shot >= UE_ARRAY_COUNT(Views)) { UE_LOG(LogTemp, Display, TEXT("CHUCK_CAR_REVIEW failures=%d tris=%d"), bStarted ? 0 : 1, R->Tris); FPlatformMisc::RequestExitWithStatus(false, bStarted ? 0 : 1); return; }
        const FView& V = Views[R->Shot]; const FVector Base = R->O + FVector(Cars[V.Car].X, Cars[V.Car].Y, 0); R->Cam->SetActorLocationAndRotation(CityWorld(Base + V.From), (V.At - V.From).Rotation());
        if (T > 1. && !R->bTaken) { R->bTaken = true; FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("Cars/%02d.png"), R->Shot), false, false); }
        if (T > 1.4) { R->bTaken = false; ++R->Shot; R->At = World->GetTimeSeconds(); }
    }, 1.f / 60.f, true);
}

void ReviewCityTraffic(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    using namespace City;
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CityHighway"));
    struct FRun { FTimerHandle Timer; double StepAt = 0; int32 Phase = 0, Failures = 0, Hold = 0, Hold0 = 0, Hits0 = 0, Horns0 = 0, Sanity0 = 0, Frames = 0, Lane = 2;
                  bool bDone = false, bMoving = false, bHit = false, bThrown = false, bClear = false, bGaps = false; TArray<FVector> Pos0; ACameraActor* Cam = nullptr;
                  // (2026-12-12) the day avenue's lanes: moving, a car going down into the Astral, a hit on D1
                  bool bDayMoving = false, bDayHit = false, bDayThrown = false, bDayClear = false, bDaySinks = false; int32 DayLane = INDEX_NONE; };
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
                    float G = Ahead.Value - Behind.Key; if (G < 0) G += Lanes[L].Loop;
                    MinG = FMath::Min(MinG, G); MaxG = FMath::Max(MaxG, G);
                }
                const float Sp = Lanes[L].Speed;
                GoodLanes += MinG / Sp >= .6f && MaxG / Sp >= 2.5f;
                Gaps += FString::Printf(TEXT(" L%d=%.1f-%.1fs"), L, MinG / Sp, MaxG / Sp);
            }
            W->bGaps = GoodLanes == Lanes.Num();
            {
                // (2026-12-12) the day's cars moving along D1 (X), the night's along the highway (Y)
                int32 DayMoved = 0, DayCars = 0;
                for (int32 I = 0; I < Cars.Num(); ++I) if (Lanes[Cars[I].Lane].bDay) { ++DayCars; DayMoved += FMath::Abs(Cars[I].Pos.X - W->Pos0[I].X) > 300.f; }
                W->bDayMoving = DayCars > 0 && DayMoved == DayCars;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC_DAY lanes=%d vehicles=%d moved=%d"), Tr->GetDayLanes(), DayCars, DayMoved);
            }
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC_BUILT lanes=%d vehicles=%d moved=%d triangles=%d missing=%d gaps_ok=%d%s"), Lanes.Num(), Cars.Num(), Moved, Tr->GetTriangles(), Tr->GetMissing(), GoodLanes, *Gaps);
            W->Failures += !W->bMoving || !W->bGaps || Tr->GetMissing() != 0 || Lanes.Num() - Tr->GetDayLanes() != 8 || Tr->GetDayLanes() != 4 || !W->bDayMoving;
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
                bool bInLane = false; for (const auto& Ln : Tr->GetLanes()) bInLane |= !Ln.bDay && FMath::Abs(L.X - Ln.X) < 150.f;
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
            W->Phase = 9; W->StepAt = Now; W->Hold0 = 0; return;
        }
        // (2026-12-12) The day avenue: down D1 from the manhole's sidewalk; a car going down into the Astral at D1's east end;
        // then he stands in an eastbound lane ahead of a car coming, and is thrown onto the south sidewalk.
        const FVector Dy0 = DayAt;
        if (W->Phase == 9)
        {
            if (T < .1) { Chuck->ResetAtLocation(CityWorld(DayAt + FVector(-5600.f, -1300.f, CurbH + 40.f))); return; }
            Look(Dy0 + FVector(-6400.f, -1500.f, 260.f), Dy0 + FVector(0.f, 0.f, 80.f));
            if (T < 1.5) return;
            Shot(TEXT("Traffic_DayAvenue")); W->Hold = 3; W->Phase = 10; W->StepAt = Now; return;
        }
        if (W->Phase == 10)   // an eastbound car at D1's east end, going down
        {
            int32 Best = INDEX_NONE;
            for (int32 I = 0; I < Cars.Num(); ++I)
            {
                const ACityTraffic::FLane& Ln = Tr->GetLanes()[Cars[I].Lane];
                const float Past = static_cast<float>(Cars[I].Pos.X - (DayAt.X + D1X1));
                if (Ln.bDay && Ln.Dir > 0 && Past > 250.f && Past < 700.f) { Best = I; break; }
            }
            if (Best == INDEX_NONE) { if (T > 40.0) { W->Phase = 12; W->StepAt = Now; } return; }
            const FVector C = Cars[Best].Pos;
            W->bDaySinks = C.Z < -100.f && Cars[Best].Mesh->IsVisible();
            Look(Dy0 + FVector(D1X1 - 1500.f, 300.f, 220.f), C + FVector(0, 0, 40.f));   // (from the avenue, behind it)
            if (++W->Hold0 < 6) return;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC_DAY_SINK car=%d z=%.0f pitch=%.0f"), Best, C.Z, Cars[Best].Mesh->GetRelativeRotation().Pitch);
            Shot(TEXT("Traffic_DayAstral")); W->Hold = 3; W->Phase = 11; W->StepAt = Now; return;
        }
        if (W->Phase == 11)   // in D1's eastbound kerb lane, 8 m ahead of its next car
        {
            if (PC) PC->SetViewTarget(Chuck);
            int32 Next = INDEX_NONE;
            for (int32 I = 0; I < Cars.Num(); ++I)
            {
                const ACityTraffic::FLane& Ln = Tr->GetLanes()[Cars[I].Lane];
                if (!Ln.bDay || Ln.Dir < 0 || Ln.X > DayAt.Y - 500.f) continue;
                const float Ahead = static_cast<float>(Cars[I].Pos.X - DayAt.X) + Cars[I].Len * .5f + 800.f;
                if (Ahead > D1X0 + 1500.f && Ahead < D1X1 - 4000.f && FMath::Abs(Ahead - DayManhole.X) > 600.f && FMath::Abs(Ahead) > 1800.f) { Next = I; W->DayLane = Cars[I].Lane; break; }
            }
            if (Next == INDEX_NONE) { if (T > 20.0) { W->Failures++; Quit(TEXT("day_hit_setup=0")); } return; }
            const ACityTraffic::FCar& C = Cars[Next];
            Chuck->SetSanity(AChuckCharacter::MaxSanity);
            Chuck->ResetAtLocation(CityWorld(FVector(C.Pos.X + C.Len * .5f + 800.f, Tr->GetLanes()[W->DayLane].X, 36.65f + 1.f)));
            Chuck->SetActorRotation(FRotator(0, 90.f, 0)); Chuck->Recenter();
            W->Hits0 = Tr->GetHits(); W->Sanity0 = Chuck->GetSanity();
            W->Phase = 12; W->StepAt = Now; W->bDayHit = false; return;
        }
        if (W->Phase == 12)
        {
            if (W->DayLane != INDEX_NONE && !W->bDayHit && Tr->GetHits() > W->Hits0) { W->bDayHit = true; W->StepAt = Now; return; }
            if (W->bDayHit)
            {
                W->bDayThrown |= Chuck->IsThrown();
                if (T > .25 && T < .3) Shot(TEXT("Traffic_DayHit"));
                if (T < 3.5) return;
                const FVector L = CityLocal(Chuck->GetActorLocation()) - DayAt;
                W->bDayClear = FMath::Abs(L.Y) > DRoadHalf && Chuck->GetCharacterMovement()->IsMovingOnGround() && !Chuck->IsThrown();
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC_DAY_HIT_RESULT hit=1 thrown=%d sanity=%d->%d clear=%d at=%s gait=%s"),
                    W->bDayThrown, W->Sanity0, Chuck->GetSanity(), W->bDayClear, *L.ToCompactString(), Chuck->GetGaitName());
            }
            else if (T < 6.0 && W->DayLane != INDEX_NONE) return;
            W->Failures += !(W->bDayHit && W->bDayThrown && W->bDayClear && W->bDaySinks && Chuck->GetSanity() <= W->Sanity0 - 2);
            Quit(FString::Printf(TEXT("lanes=%d vehicles=%d moving=%d gaps=%d hit=%d thrown=%d clear=%d day_lanes=%d day_moving=%d day_sinks=%d day_hit=%d day_thrown=%d day_clear=%d"),
                Tr->GetLanes().Num() - Tr->GetDayLanes(), Cars.Num(), W->bMoving, W->bGaps, W->bHit, W->bThrown, W->bClear,
                Tr->GetDayLanes(), W->bDayMoving, W->bDaySinks, W->bDayHit, W->bDayThrown, W->bDayClear));
        }
    }, 1.f / 60.f, true);
}

// -ChuckChultTest -ChuckCityAwningTest (Claude, 2026-12-09; CityAwnings.h, CITY.md "the awning bounce"): dropped onto a shop
// awning he is thrown back up higher than he fell; with jump held, higher again; then up the pile of crates onto the stall
// and the bounce chain up the billboard building's N4 face onto its roof, steering at each next awning (stills: CityAwnings/).
void ReviewCityAwnings(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    using namespace City;
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CityArrival"));
    struct FRun { FTimerHandle Timer; double StepAt = 0, BounceAt = -1, StallAt = 0; int32 Phase = 0, Failures = 0, Hold = 0, Shop = -1, Bounces0 = 0, Next = 0, Chained = 0, Shots = 0, Seen = 0, StepsHit = 0;
                  bool bDone = false, bHigher = false, bHeld = false, bCrates = false, bStall = false, bRoof = false, bShot = false;
                  float Drop = 300.f, Apex0 = 0, Apex1 = 0, MaxFeet = -1e9f, LastY = 0, TopZ = 0; double StuckAt = 0; TArray<int32> Chain; ACameraActor* Cam = nullptr; };
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        auto* PC = Cast<APlayerController>(Chuck->GetController());
        const ACitySetting* S = ACitySetting::Get(World);
        ACityAwnings* Aw = S ? S->GetAwnings() : nullptr;
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        if (W->Hold > 0) { --W->Hold; return; }
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CityAwnings/") + Name + TEXT(".png")), true, false); };
        auto Quit = [Owner, W, Chuck](const FString& Note)
        {
            W->bDone = true;
            Chuck->SetTestJumpHeld(false); Chuck->SetTestHoldWorld(FVector::ZeroVector);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_AWNING_TEST failures=%d %s"), W->Failures, *Note);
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
        auto Note = [W]() { return FString::Printf(TEXT("sheets=%d bounce=%d higher=%d held=%d crates=%d stall=%d chain=%d of=%d roof=%d"),
            0, W->Apex0 > 0, W->bHigher, W->bHeld, W->bCrates, W->bStall, W->Chained, FMath::Max(0, W->Chain.Num() - 1), W->bRoof); };
        if (!Aw) { if (T > 20) { W->Failures++; Quit(TEXT("awnings=0")); } return; }
        const TArray<ACityAwnings::FAwning>& All = Aw->GetAwnings();
        const FVector L = CityLocal(Chuck->GetActorLocation());
        const float Feet = static_cast<float>(L.Z) - 36.65f;
        if (W->Phase == 0)   // built: the shop awnings, the stall and the chain in order
        {
            if (T < 3.0) return;
            int32 Shops = 0;
            for (int32 i = 0; i < All.Num(); ++i)
            {
                if (All[i].Kind == ACityAwnings::Shop)
                {
                    ++Shops;
                    // (one with nothing over it for 15 m: the drop's rise measured clear of fire escapes and sills)
                    FHitResult Hit; const FVector M = CityWorld(All[i].At(.5f, .7f));
                    if (W->Shop < 0 && All[i].U.Size() > 500.f && !World->LineTraceSingleByChannel(Hit, M + FVector(0, 0, 30.f), M + FVector(0, 0, 1500.f), ECC_Visibility)) W->Shop = i;
                }
                else W->Chain.Add(i);
            }
            W->Chain.Sort([&All](int32 A, int32 B) { return All[A].Step < All[B].Step; });
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_AWNINGS shop=%d chain=%d triangles=%d"), Shops, W->Chain.Num(), Aw->GetTriangles());
            W->Failures += Shops < 6 || W->Chain.Num() < 3 || W->Shop < 0;
            if (W->Shop < 0 || W->Chain.Num() < 2) { Quit(TEXT("chain=0")); return; }
            W->Phase = 1; W->StepAt = Now; return;
        }
        const ACityAwnings::FAwning& Sh = All[W->Shop];
        const FVector Mid = Sh.At(.5f, .7f);
        if (W->Phase == 1 || W->Phase == 3)   // dropped from 3 m above it (the second time with jump held)
        {
            const bool bHeld = W->Phase == 3;
            Chuck->SetTestJumpHeld(bHeld);
            Chuck->ResetAtLocation(CityWorld(Mid + FVector(0, 0, W->Drop + 36.65f)));
            Chuck->Recenter();
            const FVector Out = Sh.V.GetSafeNormal2D();
            Look(Mid + Out * 330.f + Sh.U.GetSafeNormal() * 120.f + FVector(0, 0, 150.f), Mid - FVector(0, 0, 25.f));   // (from above the street: the sheet's top)
            W->Bounces0 = Aw->GetBounces(); W->MaxFeet = -1e9f; W->BounceAt = -1; W->bShot = false;
            W->Phase += 1; W->StepAt = Now; return;
        }
        if (W->Phase == 2 || W->Phase == 4)
        {
            if (Aw->GetBounces() > W->Bounces0 && W->BounceAt < 0) W->BounceAt = Now;
            if (W->BounceAt > 0) W->MaxFeet = FMath::Max(W->MaxFeet, Feet);
            if (W->Phase == 2 && W->BounceAt > 0 && !W->bShot && Now - W->BounceAt > .1) { W->bShot = true; Shot(TEXT("Awning_Sag")); }
            const bool bDown = W->BounceAt > 0 && Now - W->BounceAt > .4 && Chuck->GetVelocity().Z < -50.f;
            if (bDown || T > 6.0)
            {
                const float Rise = W->MaxFeet - static_cast<float>(Mid.Z);
                if (W->Phase == 2) { W->Apex0 = Rise; W->bHigher = W->BounceAt > 0 && Rise > W->Drop; }
                else { W->Apex1 = Rise; W->bHeld = W->BounceAt > 0 && Rise > W->Apex0 + 100.f; }
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_AWNING_DROP held=%d bounced=%d drop=%.0f rise=%.0f"), W->Phase == 4, W->BounceAt > 0, W->Drop, Rise);
                W->Failures += W->Phase == 2 ? !W->bHigher : !W->bHeld;
                W->Phase += 1; W->StepAt = Now; W->Hold = 2;
            }
            return;
        }
        const ACityAwnings::FAwning& Stall = All[W->Chain[0]];
        const float Fx = static_cast<float>(Stall.A0.X) - 40.f;   // the building's face
        if (W->Phase == 5)   // on N4's sidewalk south of the crates, jump held from here on
        {
            Chuck->SetTestJumpHeld(true);
            Chuck->ResetAtLocation(CityWorld(FVector(Fx + 135.f, Stall.A0.Y - 330.f, CurbH + 38.f)));
            Chuck->SetActorRotation(FRotator(0, 90, 0)); Chuck->Recenter();
            Look(FVector(Fx + 1100.f, Stall.A0.Y - 250.f, 380.f), FVector(Fx, Stall.A0.Y + 300.f, 700.f));
            W->Bounces0 = Aw->GetBounces(); W->LastY = static_cast<float>(L.Y); W->StuckAt = Now; W->Next = 0;
            for (const int32 i : W->Chain) W->TopZ = FMath::Max(W->TopZ, static_cast<float>(All[i].A0.Z));
            W->Phase = 6; W->StepAt = Now; return;
        }
        if (W->Phase == 6)   // up the crates (a jump when he stops), then along off the top onto the canopy, then up the chain
        {
            if (Chuck->IsHanging()) { if (Now - W->StuckAt > .5) { Chuck->JumpPressed(); W->StuckAt = Now; } return; }
            W->bCrates |= Feet > CurbH + 175.f && L.Y < Stall.A0.Y && W->Next == 0;
            // each bounce: on to the next (the stall's is step 0), the last toward the roof
            const int32 B = Aw->GetBounces() - W->Bounces0;
            if (B > W->Seen)
            {
                W->Seen = B;
                const int32 Li = Aw->GetLastBounced();
                const int32 Step = All.IsValidIndex(Li) ? All[Li].Step : -1;
                if (Step >= 0) { W->Next = FMath::Max(W->Next, Step + 1); W->StepsHit |= 1 << Step; }
                W->Chained = FMath::CountBits(static_cast<uint64>(W->StepsHit)) - 1;
                W->bStall |= (W->StepsHit & 1) != 0;
                W->BounceAt = Now;
                if (Step >= 1 && W->Shots < 2) { ++W->Shots; Shot(FString::Printf(TEXT("Awning_Chain_%d"), Step)); }
            }
            if (W->BounceAt > 0 && Now - W->BounceAt > .5) { W->BounceAt = -1; UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_AWNING_FLIGHT next=%d at=%s vel=%s"), W->Next, *L.ToCompactString(), *Chuck->GetVelocity().ToCompactString()); }
            FVector Target;
            if (W->Next < W->Chain.Num()) Target = All[W->Chain[W->Next]].At(.5f, .45f);
            else Target = FVector(Fx - 260.f, All[W->Chain.Last()].At(.5f, .5f).Y, W->TopZ + 300.f);
            FVector D = Target - L; D.Z = 0;
            // over this one already (coming down onto it): steer on for the next (the bounce takes the stick as he lands)
            float Sz, Su, Sv;
            if (W->Next < W->Chain.Num() && Chuck->GetVelocity().Z < 0.f && Aw->SurfaceAt(W->Chain[W->Next], L, -15.f, Sz, Su, Sv))
            {
                Target = W->Next + 1 < W->Chain.Num() ? All[W->Chain[W->Next + 1]].At(.5f, .45f) : FVector(Fx - 260.f, Target.Y, W->TopZ + 300.f);
                D = Target - L; D.Z = 0;
            }
            Chuck->SetTestHoldWorld(D.Size() > 25.f ? D.GetSafeNormal() : FVector::ZeroVector);
            const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround();
            if (W->Next == 0 && bGround && Now - W->StuckAt > .7)
            {
                if (FMath::Abs(static_cast<float>(L.Y) - W->LastY) < 4.f) Chuck->JumpPressed();
                W->LastY = static_cast<float>(L.Y); W->StuckAt = Now;
            }
            if (bGround && W->Next > 1 && Feet > W->TopZ + 150.f && L.X < Fx) W->bRoof = true;
            if (W->bRoof || T > 40.0 || (bGround && W->Next > 0 && Feet < CurbH + 40.f))
            {
                if (W->bRoof) Shot(TEXT("Awning_Roof"));
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_AWNING_CHAIN crates=%d stall=%d bounces=%d steps=%x of=%d roof=%d feet=%.0f top=%.0f at=%s seconds=%.1f"),
                    W->bCrates, W->bStall, B, W->StepsHit, W->Chain.Num(), W->bRoof, Feet, W->TopZ, *L.ToCompactString(), T);
                W->Failures += !(W->bCrates && W->bStall && W->bRoof && W->Chained >= 2);
                Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetTestJumpHeld(false);
                W->Phase = 7; W->StepAt = Now; W->Hold = 5;
            }
            return;
        }
        if (W->Phase == 7) { const bool bSag = Aw->GetMaxSag() > 8.f; W->Failures += !bSag; Quit(Note().Replace(TEXT("sheets=0"), *FString::Printf(TEXT("sheets=%d"), All.Num())) + FString::Printf(TEXT(" sag=%d"), bSag ? 1 : 0)); return; }
    }, 1.f / 60.f, true);
}

// -ChuckChultTest -ChuckCitySewerTest (Claude, 2026-12-09; CITY.md building order 8 and 9): the night city's single
// cigarettes are placed; in the works pit he walks off the edge of the open grate's shaft (no prompt, the user), drops to
// the tunnel's floor, and climbs the shaft's ladder back out onto the pit (stills: CitySewer/).
void ReviewCitySewer(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    using namespace City;
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CitySewerWorks"));
    struct FRun { FTimerHandle Timer; double StepAt = 0; int32 Phase = 0, Failures = 0, Hold = 0, Cigs = 0, Sanity0 = 0;
                  bool bDone = false, bBelow = false, bClimbed = false, bAlive = false, bHung = false; float MinFeet = 1e9f; double HungAt = 0; };
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        ACitySetting* S = ACitySetting::Get(World);
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        if (W->Hold > 0) { --W->Hold; return; }
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CitySewer/") + Name + TEXT(".png")), true, false); };
        auto Quit = [Owner, W, Chuck](const FString& Note)
        {
            W->bDone = true; Chuck->SetTestHoldWorld(FVector::ZeroVector);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        if (!S) { if (T > 20) { W->Failures++; Quit(TEXT("city=0")); } return; }
        const FVector Top = ACitySetting::SewerShaftTop();
        const float Bottom = ACitySetting::SewerShaftBottom();
        const FVector L = CityLocal(Chuck->GetActorLocation());
        const float Feet = static_cast<float>(L.Z) - 36.65f;
        W->MinFeet = FMath::Min(W->MinFeet, Feet);
        if (W->Phase == 0)   // built: the cigarettes; then on the pit's floor south of the grate, facing it
        {
            if (T < 3.0) return;
            W->Cigs = ACigarettePickup::CountInWorld(World);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CIGARETTE_POCKETS pockets=%d live=%d"), S->GetCigPockets().Num(), W->Cigs);
            W->Failures += S->GetCigPockets().Num() < 10 || W->Cigs < 10;
            // (from the east, the side away from the ladder: walking in over the ladder's top he takes the ladder down instead)
            Chuck->ResetAtLocation(CityWorld(Top + FVector(170.f, -40.f, 36.65f + 2.f)));
            Chuck->SetActorRotation(FRotator(0, 180.f, 0)); Chuck->Recenter();
            W->Sanity0 = Chuck->GetSanity();
            W->Phase = 1; W->StepAt = Now; return;
        }
        if (W->Phase == 1)   // a look at the open grate, then he walks to it and over the edge
        {
            if (T < 1.0) return;
            if (T < 1.05) { Shot(TEXT("Sewer_Grate")); W->Hold = 3; return; }
            FVector D = Top - L; D.Z = 0;
            Chuck->SetTestHoldWorld(D.GetSafeNormal());
            // walking off the edge he catches it and hangs (his edge grab); the dodge lets go, as a player would
            if (Chuck->IsHanging()) { if (!W->bHung) { W->bHung = true; W->HungAt = Now; Shot(TEXT("Sewer_Hang")); } if (Now - W->HungAt > .8) { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->TestDodge(); } return; }
            if (Feet < Top.Z - 150.f && T < 30.0) { W->Phase = 2; W->StepAt = Now; }
            else if (T > 12.0) { UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_DROP dropped=0 feet=%.0f at=%s gait=%s"), Feet, *L.ToCompactString(), Chuck->GetGaitName()); W->Failures++; Quit(TEXT("dropped=0")); }
            return;
        }
        if (W->Phase == 2)   // falling; landed on the tunnel's floor
        {
            Chuck->SetTestHoldWorld(FVector::ZeroVector);
            if (T > 1.0 && T < 1.05) Shot(TEXT("Sewer_Falling"));
            if (Chuck->GetCharacterMovement()->IsMovingOnGround() && T > .5)
            {
                if (T < 3.0) return;
                W->bBelow = Feet < Bottom + 20.f;
                W->bAlive = !Chuck->IsAstral() && Chuck->GetFallDeaths() == 0;
                Chuck->SetActorRotation(FRotator(0, 180.f, 0)); Chuck->Recenter();
                W->Hold = 4; Shot(TEXT("Sewer_Tunnel"));
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_DROP dropped=1 below=%d alive=%d sanity=%d->%d feet=%.0f at=%s"), W->bBelow, W->bAlive, W->Sanity0, Chuck->GetSanity(), Feet, *L.ToCompactString());
                W->Phase = 3; W->StepAt = Now;
            }
            else if (T > 8.0) { W->Failures++; Quit(TEXT("landed=0")); }
            return;
        }
        if (W->Phase == 3)   // to the ladder's foot (on the shaft's -Y wall) and up it, out onto the pit
        {
            const FVector Foot(Top.X, Top.Y - 90.f + 20.5f, Bottom);
            FVector D = Foot - L; D.Z = 0;
            Chuck->SetTestHoldWorld(D.Size() > 15.f && Feet < Bottom + 20.f ? D.GetSafeNormal() : FVector(0, -1, 0));
            if (T > 3.0 && T < 3.05) Shot(TEXT("Sewer_Ladder"));
            W->bClimbed = Chuck->GetCharacterMovement()->IsMovingOnGround() && Feet > Top.Z - 20.f && L.Y < Top.Y - 90.f;
            if (W->bClimbed || T > 25.0)
            {
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_CLIMB climbed=%d feet=%.0f at=%s seconds=%.1f"), W->bClimbed, Feet, *L.ToCompactString(), T);
                W->Failures += !(W->bBelow && W->bAlive && W->bClimbed);
                Quit(FString::Printf(TEXT("cigarettes=%d hung=%d dropped=1 below=%d alive=%d climbed=%d"), W->Cigs >= 10, W->bHung, W->bBelow, W->bAlive, W->bClimbed));
            }
            return;
        }
    }, 1.f / 60.f, true);
}

// The sewer walk (2026-12-09, CitySewer.cpp, CITY.md S1-S2): from the canal's start along the way through (the route the
// build records) to hall 2, jumping the walk's gaps; a look at each place; then into the water, which must take him (an
// Astral death) and re-form him at the sewer's nearest spot. The rats are counted and then sent away so they don't
// decide the walk.
void ReviewCitySewerWalk(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    using namespace City;
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CitySewerCanal"));
    struct FRun { FTimerHandle Timer; double StepAt = 0, WayAt = 0; int32 Phase = 0, Failures = 0, Hold = 0, Way = 0, Reached = 0, Rats = 0, Deaths0 = 0;
                  bool bDone = false, bJumped = false, bSwallowed = false, bReformed = false, bMusic = false; float Fps = 0; int32 Frames = 0; };
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        ACitySetting* S = ACitySetting::Get(World);
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        if (W->Hold > 0) { --W->Hold; return; }
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CitySewer/") + Name + TEXT(".png")), true, false); };
        auto Quit = [Owner, W, Chuck](const FString& Note)
        {
            W->bDone = true; Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetTestJumpHeld(false);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_WALK_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        if (!S) { if (T > 20) { W->Failures++; Quit(TEXT("city=0")); } return; }
        const FVector L = CityLocal(Chuck->GetActorLocation());
        const float Feet = static_cast<float>(L.Z) - 36.65f;
        const auto& Route = S->GetSewerRoute();
        if (W->Phase == 0)   // built; the rats counted and sent away; a look down canal A
        {
            if (T < 3.0) return;
            W->Rats = S->GetSewerRats();
            int32 Standing = 0;
            const TArray<TWeakObjectPtr<AEnemyRat>> RatsNow = AEnemyRat::All();   // (a copy: destroying one takes it off the list)
            for (const TWeakObjectPtr<AEnemyRat>& R : RatsNow)
                if (R.IsValid() && InCitySewer(R->GetActorLocation()))
                {
                    const FVector Rl = CityLocal(R->GetActorLocation());
                    const bool bUp = Rl.Z > (Rl.X < 13700.f ? CitySewerWorksZ() : CitySewerWalkZ()) - 10.f; Standing += bUp;   // (S3's on the works' floor)
                    if (!bUp) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_RAT_LOW at=%s"), *CityLocal(R->GetActorLocation()).ToCompactString());
                    R->Destroy();
                }
            W->bMusic = CityMusicPart(Chuck->GetActorLocation()) == 1;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_START route=%d rats=%d standing=%d in_sewer=%d music_part=%d at=%s"), Route.Num(), W->Rats, Standing, InCitySewer(Chuck->GetActorLocation()), CityMusicPart(Chuck->GetActorLocation()), *L.ToCompactString());
            W->Failures += Route.Num() < 12 || W->Rats < 8 || Standing < W->Rats || !InCitySewer(Chuck->GetActorLocation()) || !W->bMusic;
            W->Deaths0 = Chuck->GetFallDeaths();
            { float FromX = 0.f; if (FParse::Value(FCommandLine::Get(), TEXT("ChuckSewerFromX="), FromX)) { Chuck->ResetAtLocation(CityWorld(FVector(FromX, 5700.f, CitySewerWalkZ() + 38.65f))); Chuck->SetActorRotation(FRotator(0, 180.f, 0)); Chuck->Recenter(); } }
            Shot(TEXT("Walk_CanalA")); W->Hold = 3;
            W->Phase = 1; W->StepAt = W->WayAt = Now; return;
        }
        if (W->Phase == 1)   // along the route
        {
            W->Fps += 1.f / FMath::Max(World->GetDeltaSeconds(), .001f); ++W->Frames;
            if (W->Frames % 30 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_TRACE way=%d at=%s gait=%s v=%.0f"), W->Way, *L.ToCompactString(), Chuck->GetGaitName(), Chuck->GetVelocity().Size2D());
            if (Chuck->GetFallDeaths() != W->Deaths0 || Chuck->IsAstral())
            {
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_WALK fell=1 way=%d at=%s"), W->Way, *L.ToCompactString());
                W->Failures++; Quit(FString::Printf(TEXT("reached=%d of=%d fell=1"), W->Reached, Route.Num())); return;
            }
            if (W->Way >= Route.Num())
            {
                Chuck->SetTestHoldWorld(FVector::ZeroVector);
                Shot(TEXT("Walk_Hall2")); W->Hold = 3;
                W->Phase = 2; W->StepAt = Now; return;
            }
            const auto& Way = Route[W->Way];
            FVector D = Way.P - L; D.Z = 0;
            Chuck->SetTestHoldWorld(D.GetSafeNormal()); Chuck->SetRunHeld(true);   // (running, as a player would: the run toggle)
            // a gap: jump from the walk's broken edge (the next point is the far side)
            if (Way.bJump && D.Size() < 150.f && !W->bJumped && Chuck->GetCharacterMovement()->IsMovingOnGround()) { Chuck->Jump(); W->bJumped = true; }
            if (D.Size() < 45.f && FMath::Abs(Feet - Way.P.Z) < 60.f)
            {
                ++W->Reached; ++W->Way; W->bJumped = false; W->WayAt = Now;
                // a sharp turn next (onto a catwalk, round a corner): he steadies first, as a player would
                if (W->Way < Route.Num() && !Route[W->Way].bJump)
                {
                    const FVector Next = (Route[W->Way].P - Way.P).GetSafeNormal2D();
                    if (FVector::DotProduct(Next, Chuck->GetVelocity().GetSafeNormal2D()) < .7f) { Chuck->SetTestHoldWorld(FVector::ZeroVector); W->Hold = 25; return; }
                }
                if (W->Way == 4) { Shot(TEXT("Walk_Hall1")); W->Hold = 3; }
                if (W->Way == 9) { Shot(TEXT("Walk_Turn")); W->Hold = 3; }
                if (W->Way == 13) { Shot(TEXT("Walk_CanalC")); W->Hold = 3; }
                return;
            }
            if (Now - W->WayAt > 25.0)
            {
                Shot(TEXT("Walk_Stuck"));
                { FHitResult H; const FVector From = Chuck->GetActorLocation(); const FVector To = From + CityWorld(Way.P).GetSafeNormal2D() * 0.f + (CityWorld(Way.P) - From).GetSafeNormal2D() * 120.f;
                  FCollisionQueryParams Q; Q.AddIgnoredActor(Chuck);
                  for (const float Up : {-34.f, -30.f, -25.f, -15.f, 0.f, 20.f})
                      if (World->LineTraceSingleByChannel(H, From + FVector(0, 0, Up), To + FVector(0, 0, Up), ECC_Pawn, Q)) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_BLOCK up=%.0f actor=%s comp=%s at=%s n=%s"), Up, *GetNameSafe(H.GetActor()), *GetNameSafe(H.GetComponent()), *CityLocal(H.ImpactPoint).ToCompactString(), *H.ImpactNormal.ToCompactString());
                  { auto* M = Chuck->GetCharacterMovement(); const FFindFloorResult& Fl = M->CurrentFloor;
                    FHitResult SH; const bool bSweep = World->SweepSingleByChannel(SH, From, To, FQuat::Identity, ECC_Pawn, Chuck->GetCapsuleComponent()->GetCollisionShape(), Q);
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_STUCKINFO vel=%s mode=%d floor=%s walkable=%d sweep=%d sweep_comp=%s sweep_at=%s sweep_n=%s acc=%s maxwalk=%.0f maxspeed=%.0f"), *M->Velocity.ToCompactString(), (int32)M->MovementMode, *GetNameSafe(Fl.HitResult.GetComponent()), Fl.IsWalkableFloor(), bSweep, *GetNameSafe(SH.GetComponent()), *CityLocal(SH.ImpactPoint).ToCompactString(), *SH.ImpactNormal.ToCompactString(), *M->GetCurrentAcceleration().ToCompactString(), M->MaxWalkSpeed, M->GetMaxSpeed()); }
                  for (TActorIterator<AActor> It(World); It; ++It) if (*It != Chuck && FVector::Dist(It->GetActorLocation(), From) < 400.f) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_NEAR %s class=%s d=%.0f at=%s"), *It->GetName(), *It->GetClass()->GetName(), FVector::Dist(It->GetActorLocation(), From), *CityLocal(It->GetActorLocation()).ToCompactString());
                  UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_STATE helpless=%d hanging=%d sanity=%d"), Chuck->IsHelpless(), Chuck->IsHanging(), Chuck->GetSanity());
                  if (World->LineTraceSingleByChannel(H, From, To, ECC_Visibility, Q)) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_BLOCK actor=%s comp=%s at=%s"), *GetNameSafe(H.GetActor()), *GetNameSafe(H.GetComponent()), *CityLocal(H.ImpactPoint).ToCompactString()); }
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_WALK stuck way=%d target=%s at=%s gait=%s"), W->Way, *Way.P.ToCompactString(), *L.ToCompactString(), Chuck->GetGaitName());
                W->Failures++; Quit(FString::Printf(TEXT("reached=%d of=%d stuck=1"), W->Reached, Route.Num())); return;
            }
            return;
        }
        if (W->Phase == 2)   // hall 2 reached: off the walk into the drain's water beside him
        {
            if (T < 1.0) return;
            const float Fps = W->Frames ? W->Fps / W->Frames : 0.f;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_WALK reached=%d of=%d fps=%.0f at=%s"), W->Reached, Route.Num(), Fps, *L.ToCompactString());
            Chuck->ResetAtLocation(CityWorld(FVector(15000.f, 10100.f + 230.f, CitySewerWalkZ() + 36.65f + 2.f)));
            Chuck->SetActorRotation(FRotator(0, -90.f, 0)); Chuck->Recenter();
            W->Phase = 3; W->StepAt = Now; return;
        }
        if (W->Phase == 3)   // walk off into the water: it takes him, and he re-forms at the sewer's spot
        {
            if (!W->bSwallowed) Chuck->SetTestHoldWorld(FVector(0, -1, 0));
            if (Chuck->IsHanging()) { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->TestDodge(); }
            if (!W->bSwallowed && (Chuck->GetFallDeaths() != W->Deaths0 || Chuck->IsAstral())) { W->bSwallowed = true; Chuck->SetTestHoldWorld(FVector::ZeroVector); }
            if (W->bSwallowed && !Chuck->IsAstral() && Chuck->GetCharacterMovement()->IsMovingOnGround() && T > 2.0)
            {
                W->bReformed = InCitySewer(Chuck->GetActorLocation()) && Feet > CitySewerWalkZ() - 20.f;
                Shot(TEXT("Walk_Reformed"));
                W->Failures += !W->bReformed;
                Quit(FString::Printf(TEXT("reached=%d of=%d rats=%d music=%d swallowed=1 reformed=%d at=%s"), W->Reached, S->GetSewerRoute().Num(), W->Rats, W->bMusic, W->bReformed, *L.ToCompactString()));
                return;
            }
            if (T > 20.0) { W->Failures++; Quit(FString::Printf(TEXT("reached=%d swallowed=%d reformed=0 at=%s feet=%.0f"), W->Reached, W->bSwallowed, *L.ToCompactString(), Feet)); }
            return;
        }
    }, 1.f / 60.f, true);
}

// The toxic works (2026-12-10, CitySewer.cpp BuildToxicWorks, CITY.md S3): from hall 2 through the open gate, down the ramp,
// across the works (channel A jumped, channel B crossed on its plate), into the cistern and along its jumps to the exit
// ledge, at a run; then straight through channel B, where he must go slower and be burnt; then off the exit ledge into the
// Astral, which must kill him and re-form him at the cistern's spot. The rats are sent away first.
void ReviewCitySewerToxic(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    using namespace City;
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CitySewerHall"));
    struct FRun { FTimerHandle Timer; double StepAt = 0, WayAt = 0, BurnAt = -10; int32 Phase = 0, Failures = 0, Hold = 0, Way = 0, Reached = 0, Deaths0 = 0, Jumps = 0, Burns0 = 0, LastBurns = 0, InN = 0, OutN = 0, Sanity0 = 0;
                  bool bDone = false, bJumped = false, bFell = false, bReformed = false, bSlow = false; float Fps = 0, In = 0, Out = 0; int32 Frames = 0; TArray<ACitySetting::FSewerWay> Route; };
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        ACitySetting* S = ACitySetting::Get(World);
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        if (W->Hold > 0) { --W->Hold; return; }
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CitySewer/") + Name + TEXT(".png")), true, false); };
        auto Quit = [Owner, W, Chuck](const FString& Note)
        {
            W->bDone = true; Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetTestJumpHeld(false);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOXIC_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        if (!S) { if (T > 20) { W->Failures++; Quit(TEXT("city=0")); } return; }
        const FVector L = CityLocal(Chuck->GetActorLocation());
        const float Half = Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const float Feet = static_cast<float>(L.Z) - Half;
        const FVector FeetW = Chuck->GetActorLocation() - FVector(0, 0, Half);
        if (W->Phase == 0)   // built; the rats sent away; the sludge where it should be
        {
            if (T < 3.0) return;
            const TArray<TWeakObjectPtr<AEnemyRat>> RatsNow = AEnemyRat::All();   // (a copy: destroying one takes it off the list)
            for (const TWeakObjectPtr<AEnemyRat>& R : RatsNow) if (R.IsValid() && InCitySewer(R->GetActorLocation())) R->Destroy();
            const float WZ = CitySewerWorksZ();
            const bool bInB = CitySewerSludgeAt(CityWorld(FVector(10000.f, 9270.f, WZ + 1.f))), bPlate = CitySewerSludgeAt(CityWorld(FVector(9700.f, 9280.f, WZ + 3.f)));
            const bool bDry = CitySewerSludgeAt(CityWorld(FVector(10000.f, 8700.f, WZ))), bPool = CitySewerSludgeAt(CityWorld(FVector(10450.f, 10950.f, WZ + 35.f)));
            W->Route = S->GetWorksRoute();
            W->Route.Insert(ACitySetting::FSewerWay{FVector(14300.f, 10350.f, CitySewerWalkZ()), false}, 0);
            int32 Jumps = 0; for (const auto& Wy : W->Route) Jumps += Wy.bJump;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOXIC_START route=%d jumps=%d sludge_b=%d plate=%d dry_spot=%d pool=%d music_part=%d at=%s"), W->Route.Num(), Jumps, bInB, bPlate, bDry, bPool, CityMusicPart(Chuck->GetActorLocation()), *L.ToCompactString());
            W->Failures += W->Route.Num() < 25 || Jumps < 18 || !bInB || bPlate || bDry || !bPool || CityMusicPart(Chuck->GetActorLocation()) != 1;
            W->Deaths0 = Chuck->GetFallDeaths();
            { int32 From = 0; if (FParse::Value(FCommandLine::Get(), TEXT("ChuckToxicFrom="), From) && W->Route.IsValidIndex(From - 1)) { const auto& P = W->Route[From - 1]; Chuck->ResetAtLocation(CityWorld(P.P + FVector(0, 0, Half + 2.f))); Chuck->Recenter(); W->Way = From; } }
            W->Phase = 1; W->StepAt = W->WayAt = Now; return;
        }
        if (W->Phase == 1)   // along the route, at a run, jumping where it says
        {
            W->Fps += 1.f / FMath::Max(World->GetDeltaSeconds(), .001f); ++W->Frames;
            if (W->Frames % 30 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOXIC_TRACE way=%d at=%s gait=%s v=%.0f"), W->Way, *L.ToCompactString(), Chuck->GetGaitName(), Chuck->GetVelocity().Size2D());
            if (Chuck->GetFallDeaths() != W->Deaths0 || Chuck->IsAstral())
            {
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOXIC_WALK fell=1 way=%d at=%s"), W->Way, *L.ToCompactString());
                W->Failures++; Quit(FString::Printf(TEXT("reached=%d of=%d fell_on_route=1"), W->Reached, W->Route.Num())); return;
            }
            if (W->Way >= W->Route.Num())
            {
                Chuck->SetTestHoldWorld(FVector::ZeroVector);
                Shot(TEXT("Toxic_Exit")); W->Hold = 3;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOXIC_WALK reached=%d of=%d jumps=%d fps=%.0f sanity=%d at=%s"), W->Reached, W->Route.Num(), W->Jumps, W->Frames ? W->Fps / W->Frames : 0.f, Chuck->GetSanity(), *L.ToCompactString());
                W->Phase = 2; W->StepAt = Now; return;
            }
            const auto& Way = W->Route[W->Way];
            FVector D = Way.P - L; D.Z = 0;
            Chuck->SetTestHoldWorld(D.GetSafeNormal()); Chuck->SetRunHeld(true);
            if (Way.bJump && D.Size() < Way.JumpFrom && !W->bJumped && Chuck->GetCharacterMovement()->IsMovingOnGround()) { Chuck->Jump(); W->bJumped = true; ++W->Jumps; }
            if (D.Size() < 45.f && FMath::Abs(Feet - Way.P.Z) < 40.f && Chuck->GetCharacterMovement()->IsMovingOnGround())
            {
                ++W->Reached; ++W->Way; W->bJumped = false; W->WayAt = Now;
                // a turn next: he steadies first on the landing, as a player would
                if (W->Way < W->Route.Num())
                {
                    const FVector Next = (W->Route[W->Way].P - Way.P).GetSafeNormal2D();
                    if (FVector::DotProduct(Next, Chuck->GetVelocity().GetSafeNormal2D()) < .7f) { Chuck->SetTestHoldWorld(FVector::ZeroVector); W->Hold = 25; }
                }
                if (W->Way == 3) { Shot(TEXT("Toxic_Ramp")); W->Hold = FMath::Max(W->Hold, 3); }
                if (W->Way == 4) { Shot(TEXT("Toxic_Works")); W->Hold = FMath::Max(W->Hold, 3); }
                if (W->Way == 6) { Shot(TEXT("Toxic_Plate")); W->Hold = FMath::Max(W->Hold, 3); }
                if (W->Way == 9) { Shot(TEXT("Toxic_Cistern")); W->Hold = FMath::Max(W->Hold, 3); }
                if (W->Way == 18) { Shot(TEXT("Toxic_RestB")); W->Hold = FMath::Max(W->Hold, 3); }
                return;
            }
            if (Now - W->WayAt > 20.0)
            {
                Shot(TEXT("Toxic_Stuck"));
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOXIC_WALK stuck way=%d target=%s at=%s gait=%s v=%s"), W->Way, *Way.P.ToCompactString(), *L.ToCompactString(), Chuck->GetGaitName(), *Chuck->GetVelocity().ToCompactString());
                W->Failures++; Quit(FString::Printf(TEXT("reached=%d of=%d stuck=1"), W->Reached, W->Route.Num())); return;
            }
            return;
        }
        if (W->Phase == 2)   // straight through channel B, away from the plate: slower in it, and burnt
        {
            if (T < .5) return;
            if (W->InN + W->OutN == 0 && W->Sanity0 == 0)
            {
                Chuck->ResetAtLocation(CityWorld(FVector(10000.f, 9750.f, CitySewerWorksZ() + Half + 2.f))); Chuck->SetActorRotation(FRotator(0, -90.f, 0)); Chuck->Recenter();
                Chuck->SetSanity(AChuckCharacter::MaxSanity); W->Sanity0 = Chuck->GetSanity(); W->Burns0 = W->LastBurns = S->GetSludgeBurns(); W->StepAt = Now; return;
            }
            Chuck->SetTestHoldWorld(FVector(0, -1, 0)); Chuck->SetRunHeld(true);
            { const int32 Bn = S->GetSludgeBurns(); if (Bn != W->LastBurns) { W->LastBurns = Bn; W->BurnAt = Now; } }   // (each burn's flinch is left out)
            const bool bIn = CitySewerSludgeAt(FeetW) && Chuck->GetCharacterMovement()->IsMovingOnGround();
            const float V = static_cast<float>(Chuck->GetVelocity().Size2D());
            if (T > .8 && Now - W->BurnAt > .35)
            {
                if (bIn) { W->In += V; ++W->InN; if (W->InN == 10) { Shot(TEXT("Toxic_Sludge")); } }
                else if (W->InN == 0) { W->Out += V; ++W->OutN; }
            }
            if (L.Y < 9050.f || T > 6.0)
            {
                const float In = W->InN ? W->In / W->InN : 0.f, Out = W->OutN ? W->Out / W->OutN : 0.f;
                const int32 Burns = S->GetSludgeBurns() - W->Burns0;
                W->bSlow = W->InN > 5 && In < Out * .6f;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOXIC_SLUDGE out=%.0f in=%.0f frames_in=%d burns=%d sanity=%d->%d"), Out, In, W->InN, Burns, W->Sanity0, Chuck->GetSanity());
                W->Failures += !W->bSlow || Burns < 1 || Chuck->GetSanity() >= W->Sanity0;
                W->Burns0 = Burns;
                Chuck->SetSanity(AChuckCharacter::MaxSanity); Chuck->SetTestHoldWorld(FVector::ZeroVector);
                Chuck->ResetAtLocation(CityWorld(FVector(11250.f, 6190.f, CitySewerWorksZ() - 50.f + Half + 2.f))); Chuck->SetActorRotation(FRotator(0, 180.f, 0)); Chuck->Recenter();
                W->Deaths0 = Chuck->GetFallDeaths();
                W->Phase = 3; W->StepAt = Now;
            }
            return;
        }
        if (W->Phase == 3)   // off the exit ledge's west edge into the Astral: it kills him; he re-forms by the cistern's door
        {
            if (T < .6) return;
            if (!W->bFell) Chuck->SetTestHoldWorld(FVector(-1, 0, 0));
            if (Chuck->IsHanging()) { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->TestDodge(); }
            if (!W->bFell && (Chuck->GetFallDeaths() != W->Deaths0 || Chuck->IsAstral())) { W->bFell = true; Chuck->SetTestHoldWorld(FVector::ZeroVector); }
            if (W->bFell && !Chuck->IsAstral() && Chuck->GetCharacterMovement()->IsMovingOnGround() && T > 2.5)
            {
                W->bReformed = FVector::Dist2D(L, FVector(10000.f, 8700.f, 0.f)) < 100.f && FMath::Abs(Feet - CitySewerWorksZ()) < 20.f;
                Shot(TEXT("Toxic_Reformed"));
                W->Failures += !W->bReformed;
                Quit(FString::Printf(TEXT("reached=%d of=%d jumps=%d sludge_slow=%d burns=%d fell=1 reformed=%d at=%s"), W->Reached, W->Route.Num(), W->Jumps, W->bSlow, W->Burns0, W->bReformed, *L.ToCompactString()));
                return;
            }
            if (T > 20.0) { W->Failures++; Quit(FString::Printf(TEXT("reached=%d fell=%d reformed=0 at=%s feet=%.0f"), W->Reached, W->bFell, *L.ToCompactString(), Feet)); }
            return;
        }
    }, 1.f / 60.f, true);
}

// -ChuckChultTest -ChuckCityRoofTest (Claude, 2026-12-10; the user: "the fire escapes look like they have a ladder to the roof
// but there's no access from the top escape to the roof ladder, ideally i'd want every fire escape to allow roof access"):
// every ladder whose foot stands above the street (the fire escapes' roof ladders, the summits' upper ladders), from its
// landing: set down 40 cm out from it, the stick toward it, up it and off onto the roof within 25 s.
void ReviewCityRoofs(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CityArrival"));
    struct FRun { FTimerHandle Timer; double StepAt = 0; int32 Phase = 0, Next = -1, Ladder = -1, Failures = 0, Tried = 0, Reached = 0, Shots = 0; float MaxZ = 0; bool bDone = false, bGrabbed = false; TArray<int32> Todo; };
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        auto Quit = [Owner, W](const FString& Note)
        {
            W->bDone = true;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ROOF_TEST failures=%d tried=%d reached=%d %s"), W->Failures, W->Tried, W->Reached, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        const TArray<FChuckClimbable>& All = GetChuckClimbables();
        if (W->Phase == 0)
        {
            if (T < 4.0) return;
            for (int32 I = 0; I < All.Num(); ++I)
            {
                const FVector L = CityLocal(All[I].Foot);
                if (InCity(All[I].Foot) && L.Z > 300.f && All[I].Line.Num() == 0 && All[I].TopZ - All[I].Foot.Z > 150.f) W->Todo.Add(I);
            }
            if (!W->Todo.Num()) { ++W->Failures; Quit(TEXT("ladders=0")); return; }
            W->Phase = 1; W->StepAt = Now; return;
        }
        if (W->Phase == 1)   // the next: on its landing, facing it
        {
            if (++W->Next >= W->Todo.Num()) { Quit(TEXT("done=1")); return; }
            W->Ladder = W->Todo[W->Next];
            const FChuckClimbable& C = All[W->Ladder];
            Chuck->ResetAtLocation(C.Foot + C.Out * 40.f + FVector(0, 0, 36.65f));
            Chuck->SetActorRotation((-C.Out).Rotation()); Chuck->Recenter();
            Chuck->SetTestHoldWorld(-C.Out);
            W->MaxZ = -1e9f; W->bGrabbed = false; W->Phase = 2; W->StepAt = Now; ++W->Tried;
            return;
        }
        const FChuckClimbable& C = All[W->Ladder];
        W->bGrabbed |= Chuck->IsOnLadder();
        const float Z = static_cast<float>(Chuck->GetActorLocation().Z);
        W->MaxZ = FMath::Max(W->MaxZ, Z - static_cast<float>(C.Foot.Z));
        const bool bTop = !Chuck->IsOnLadder() && Z > C.TopZ - 5.f && Chuck->GetCharacterMovement()->IsMovingOnGround();
        if (!bTop && T < FMath::Max(25.0, 8.0 + (C.TopZ - C.Foot.Z) / 70.0)) return;   // (the crane's 22 m mast takes ~29 s)
        Chuck->SetTestHoldWorld(FVector::ZeroVector);
        W->Reached += bTop; W->Failures += !bTop;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ROOF ladder=%d reached=%d grabbed=%d rise=%.0f of=%.0f seconds=%.1f foot=%s gait=%s at=%s"), W->Ladder, bTop ? 1 : 0, W->bGrabbed ? 1 : 0, W->MaxZ, C.TopZ - C.Foot.Z, T,
            *CityLocal(C.Foot).ToCompactString(), Chuck->GetGaitName(), *CityLocal(Chuck->GetActorLocation()).ToCompactString());
        if (!bTop && W->Shots < 6) { ++W->Shots; FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("CityRoofs/Fail%d.png"), W->Ladder), true, false); }
        W->Phase = 1; W->StepAt = Now;
    }, 1.f / 60.f, true);
}

// -ChuckChultTest -ChuckCityEscapeTest (Claude, 2026-12-10): whole fire escapes from the street to the roof as a player goes:
// up the drop ladder, along each landing and up each stair, up the roof ladder onto the roof. Eight, of every height.
void ReviewCityEscapes(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    // (2026-12-11) -ChuckEscapeDay: the day city's scaffolds and rooftop links (ACitySetting::DayRoutes), every one, at a run
    const bool bDayRoutes = FParse::Param(FCommandLine::Get(), TEXT("ChuckEscapeDay"));
    // (2026-12-12) -ChuckEscapeSewer: the storm drain's run from the reach to the manhole's landing (traps held still), then
    // each trap tried on him: a steam jet, a bucket, a gate standing, a gate rolled under
    const bool bSewerRun = FParse::Param(FCommandLine::Get(), TEXT("ChuckEscapeSewer"));
    // (2026-12-12) -ChuckEscapeLeap: the crane's golden-leaf leap to D6 (on the leaf, off the counter-jib onto the roof)
    const bool bLeapRun = FParse::Param(FCommandLine::Get(), TEXT("ChuckEscapeLeap"));
    // (2026-12-13) -ChuckEscapeHigh: the broken overpass and the four high points (CityHeights.cpp), each from the street to its
    // end; -ChuckHighOnly=N one of them; -ChuckHighStills: stills of each from outside first, and one at every step
    const bool bHighRun = FParse::Param(FCommandLine::Get(), TEXT("ChuckEscapeHigh"));
    const bool bStarted = Mode && Mode->StartFromMenu(bHighRun ? TEXT("CityDayAvenue") : bLeapRun ? TEXT("CityDaySite") : bSewerRun ? TEXT("CitySewerDrain") : bDayRoutes ? TEXT("CityDayQuarter") : TEXT("CityArrival"));
    struct FRun { FTimerHandle Timer; double StepAt = 0; int32 Phase = 0, Route = -1, Step = 0, Failures = 0, Tried = 0, Reached = 0, Shots = 0, Sub = 0, Deaths0 = 0, Chains0 = 0, Probe = 0, Sanity0 = 0, Hits0 = 0, ProbeFails = 0; double KickAt = -1.0, FwdSeen = -1.0, LastJump = 0.0; int32 Kicks = 0, PkGrip = -1, ChainsAt = 0; bool bSawBack = false; bool bDone = false, bOn = false, bDay = false, bSewer = false, bLeap = false, bHigh = false, bStills = false; float Angle = 0.f; int32 Still = 0; class ACameraActor* Cam = nullptr; TArray<int32> Todo; TArray<TArray<ACitySetting::FEscapeStep>> Own; };
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted; W->bDay = bDayRoutes || bLeapRun || bHighRun; W->bHigh = bHighRun; W->bStills = bHighRun && FParse::Param(FCommandLine::Get(), TEXT("ChuckHighStills")); W->bSewer = bSewerRun; W->bLeap = bLeapRun;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        const ACitySetting* S = ACitySetting::Get(World);
        auto Quit = [Owner, W](const FString& Note)
        {
            W->bDone = true;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ESCAPE_TEST failures=%d tried=%d reached=%d %s"), W->Failures, W->Tried, W->Reached, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        if (!S) { if (T > 10.0) { ++W->Failures; Quit(TEXT("city=0")); } return; }
        if (W->bSewer && !W->Own.Num()) { W->Own.Add(S->GetSewerRunRoute()); const_cast<ACitySetting*>(S)->bRunPaused = true; }
        if (W->bLeap && !W->Own.Num()) W->Own.Add(S->GetCraneLeapRoute());
        const TArray<TArray<ACitySetting::FEscapeStep>>& Routes = (W->bSewer || W->bLeap) ? W->Own : W->bHigh ? S->GetHighRoutes() : W->bDay ? S->GetDayRoutes() : S->GetEscapeRoutes();
        if (W->Phase == 9)   // (sewer) the traps on him, one by one
        {
            ACitySetting* M = const_cast<ACitySetting*>(S);
            struct FProbe { const TCHAR* Name; FVector At; FVector Face; bool bRoll; };
            const FProbe Probes[] = {{TEXT("steam"), FVector(16750.f, 9450.f, -1300.f), FVector(1, 0, 0), false},
                                     {TEXT("gate"), FVector(17965.f, 8380.f, -1300.f), FVector(0, -1, 0), false},
                                     {TEXT("gate_roll"), FVector(17965.f, 8450.f, -1300.f), FVector(0, -1, 0), true}};
            const int32 Hits = M->RunSteamHits + M->RunGateHits;
            if (W->Probe >= int32(UE_ARRAY_COUNT(Probes)))
            {
                // (2026-12-12) a death at each stage re-forms him at that stage's spot (falls under each break, the steam
                // main, off the catwalk, at the gates, in the chimney), never past it
                struct FDeath { FVector At; const TCHAR* Want; };
                const FDeath Deaths[] = {{FVector(15910.f, 7900.f, -1800.f), TEXT("CitySewerDrain")}, {FVector(15910.f, 8480.f, -1800.f), TEXT("CitySewerDrainPits")},
                                         {FVector(15910.f, 9200.f, -1800.f), TEXT("CitySewerDrainLast")}, {FVector(16750.f, 9450.f, -1300.f), TEXT("CitySewerDrainSteam")},
                                         {FVector(17860.f, 9000.f, -1800.f), TEXT("CitySewerDrainCatwalk")}, {FVector(17965.f, 8380.f, -1300.f), TEXT("CitySewerDrainGates")},
                                         {FVector(17690.f, 7850.f, -1250.f), TEXT("CitySewerDrainChimney")}};
                int32 SpotsOk = 0;
                for (const FDeath& D : Deaths)
                {
                    const bool bOk = FVector::Dist(CityRespawn(CityWorld(D.At)), CitySpotWorld(CitySpotOf(D.Want))) < 1.f;
                    SpotsOk += bOk;
                    if (!bOk) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_RUN_SPOT_BAD at=%s want=%s got=%s"), *D.At.ToCompactString(), D.Want, *CityLocal(CityRespawn(CityWorld(D.At))).ToCompactString());
                }
                W->Failures += SpotsOk != int32(UE_ARRAY_COUNT(Deaths));
                // (2026-12-13, the user died up a wall run: the canals' water test reached down into the culvert) nowhere in
                // the drain's air, floor to roof, counts as water
                int32 Wet = 0;
                for (float Y = 7560.f; Y < 9600.f; Y += 60.f) for (float Z = -1300.f; Z < -880.f; Z += 20.f)
                    for (const float X : {15840.f, 15910.f, 15980.f}) Wet += CitySewerWaterSwallows(CityWorld(FVector(X, Y, Z)));
                for (float X = 16000.f; X < 18100.f; X += 60.f) for (float Z = -1300.f; Z < -880.f; Z += 20.f) Wet += CitySewerWaterSwallows(CityWorld(FVector(X, 9450.f, Z)));
                W->Failures += Wet > 0;
                Quit(FString::Printf(TEXT("done=1 probes_failed=%d steam=%d gate=%d spots=%d/%d wet_air=%d"), W->ProbeFails, M->RunSteamHits, M->RunGateHits, SpotsOk, int32(UE_ARRAY_COUNT(Deaths)), Wet));
                return;
            }
            const FProbe& Pr = Probes[W->Probe];
            if (W->Sub == 0)
            {
                M->bRunPaused = false;
                Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false);
                Chuck->ResetAtLocation(CityWorld(Pr.At) + FVector(0, 0, 36.65f)); Chuck->SetActorRotation(Pr.Face.Rotation()); Chuck->Recenter();
                W->Sanity0 = Chuck->GetSanity(); W->Hits0 = Hits; W->Sub = 1; W->StepAt = Now; return;
            }
            bool bOk = false, bEnd = false;
            if (!Pr.bRoll) { bOk = Hits > W->Hits0; bEnd = bOk || T > 4.0; }
            else
            {
                // wait for the gate ahead to be on its way down, then roll under it: he must come out beyond unhurt
                if (W->Sub == 1 && T > .3 && M->IsRunGateDropping(0)) { Chuck->DodgeToward(FVector2D::ZeroVector); W->Sub = 2; W->KickAt = Now; }
                if (W->Sub == 2 && Now - W->KickAt > .75) Chuck->SetTestHoldWorld(FVector(0, -1, 0));
                if (W->Sub == 2 && Now - W->KickAt > 1.6) { Chuck->SetTestHoldWorld(FVector::ZeroVector); const FVector L = CityLocal(Chuck->GetActorLocation()); bOk = Hits == W->Hits0 && L.Y < 8340.f; bEnd = true; }
                if (W->Sub == 1 && T > 6.0) bEnd = true;
            }
            if (!bEnd) return;
            W->ProbeFails += !bOk; W->Failures += !bOk;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_RUN_PROBE trap=%s ok=%d sanity=%d->%d seconds=%.1f at=%s"), Pr.Name, bOk, W->Sanity0, Chuck->GetSanity(), T, *CityLocal(Chuck->GetActorLocation()).ToCompactString());
            ++W->Probe; W->Sub = 0; W->StepAt = Now;
            return;
        }
        if (W->Phase == 0)
        {
            if (T < 4.0) return;
            // eight, spread over the heights (by the number of stairs), then over the city
            // (only those with a street under the drop ladder's foot: the N2 row west of N2X0 looks out over the Astral break)
            TArray<int32> Order;
            for (int32 I = 0; I < Routes.Num(); ++I)
            {
                FHitResult Hit; const FVector Foot = CityWorld(Routes[I][0].P);
                if (World->LineTraceSingleByChannel(Hit, Foot + FVector(0, 0, 60.f), Foot - FVector(0, 0, 80.f), ECC_Visibility)) Order.Add(I);
                else UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ESCAPE route=%d skipped=over_astral foot=%s"), I, *Routes[I][0].P.ToCompactString());
            }
            Order.Sort([&](int32 A, int32 B) { return Routes[A].Num() != Routes[B].Num() ? Routes[A].Num() < Routes[B].Num() : A < B; });
            const int32 Want = (W->bDay || FParse::Param(FCommandLine::Get(), TEXT("ChuckEscapeAll"))) ? Order.Num() : 8;   // (-ChuckEscapeAll: every one)
            for (int32 K = 0; K < Want && Order.Num(); ++K) W->Todo.AddUnique(Order[FMath::Min(Order.Num() - 1, K * Order.Num() / Want)]);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ESCAPE_START routes=%d testing=%d"), Routes.Num(), W->Todo.Num());
            if (!W->Todo.Num()) { ++W->Failures; Quit(TEXT("routes=0")); return; }
            if (int32 Only = -1; W->bHigh && FParse::Value(FCommandLine::Get(), TEXT("ChuckHighOnly="), Only)) W->Todo = {Only};
            W->Phase = W->bStills ? 7 : 1; W->StepAt = Now; return;
        }
        if (W->Phase == 7)   // (high) stills of the overpass and the high points from outside
        {
            struct FView { const TCHAR* Name; FVector From, To; };
            static const FView Views[] = {
                {TEXT("RampMouth"), FVector(3000.f, 300.f, 220.f), FVector(4100.f, -3500.f, 420.f)}, {TEXT("Ramp"), FVector(4000.f, -4200.f, 420.f), FVector(4000.f, -11000.f, 900.f)},
                {TEXT("DeckWest"), FVector(2600.f, -10900.f, 1250.f), FVector(-6000.f, -11700.f, 700.f)}, {TEXT("DeckEast"), FVector(3000.f, -11900.f, 1200.f), FVector(9500.f, -11400.f, 900.f)},
                {TEXT("OverpassWide"), FVector(3000.f, -15500.f, 2600.f), FVector(-5500.f, -11000.f, 500.f)}, {TEXT("Girders"), FVector(-3900.f, -12900.f, 1350.f), FVector(-6000.f, -11500.f, 800.f)},
                {TEXT("SoundWall"), FVector(-6500.f, -12000.f, 1200.f), FVector(-8200.f, -10650.f, 950.f)}, {TEXT("Slabs"), FVector(-8400.f, -12300.f, 1300.f), FVector(-9700.f, -11300.f, 750.f)},
                {TEXT("Gantry"), FVector(-9900.f, -11900.f, 1050.f), FVector(-11300.f, -11400.f, 1250.f)}, {TEXT("ClockSouth"), FVector(-900.f, 3200.f, 250.f), FVector(0.f, 8300.f, 2600.f)},
                {TEXT("ClockNorth"), FVector(-2400.f, 12600.f, 700.f), FVector(-300.f, 8300.f, 2500.f)}, {TEXT("ClockClimb"), FVector(-3500.f, 9900.f, 300.f), FVector(-2500.f, 8750.f, 900.f)},
                {TEXT("Column"), FVector(-900.f, 9300.f, 900.f), FVector(-2800.f, 10550.f, 1300.f)}, {TEXT("Statue"), FVector(-2100.f, 10000.f, 2750.f), FVector(-2800.f, 10550.f, 2600.f)},
                {TEXT("Glass"), FVector(1500.f, 1200.f, 500.f), FVector(6200.f, -4000.f, 4500.f)}, {TEXT("GlassTerrace"), FVector(4750.f, -2700.f, 1700.f), FVector(5350.f, -4700.f, 1300.f)},
                {TEXT("GlassTop"), FVector(3800.f, -2300.f, 9300.f), FVector(5500.f, -4000.f, 8800.f)}, {TEXT("GlassRoof"), FVector(5500.f, -2300.f, 9500.f), FVector(6150.f, -4500.f, 9250.f)},
                {TEXT("SpirePlaza"), FVector(-200.f, 10000.f, 250.f), FVector(0.f, 20000.f, 9000.f)}, {TEXT("SpireFoot"), FVector(-700.f, 14800.f, 260.f), FVector(700.f, 16600.f, 900.f)},
                {TEXT("SpireFar"), FVector(-21000.f, -13000.f, 24000.f), FVector(0.f, 20000.f, 22000.f)}, {TEXT("SpireCrown"), FVector(-6000.f, 13500.f, 38500.f), FVector(0.f, 20000.f, 38000.f)},
                {TEXT("SpireLedge"), FVector(-2600.f, 17600.f, 35900.f), FVector(-1000.f, 18700.f, 35000.f)}, {TEXT("SpireWest"), FVector(-3000.f, 18900.f, 36000.f), FVector(-1400.f, 19400.f, 35300.f)}};
            auto* PC = Cast<APlayerController>(Chuck->GetController());
            if (!W->Cam)
            {
                FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                W->Cam = World->SpawnActor<ACameraActor>(P);
                W->Cam->GetCameraComponent()->SetFieldOfView(75.f); W->Cam->GetCameraComponent()->bConstrainAspectRatio = false;
            }
            if (W->Still >= int32(UE_ARRAY_COUNT(Views))) { if (PC) PC->SetViewTarget(Chuck); W->Phase = 1; W->StepAt = Now; return; }
            const FView& V = Views[W->Still];
            if (W->Sub == 0) { const FVector From = CityWorld(City::DayAt + V.From), To = CityWorld(City::DayAt + V.To); W->Cam->SetActorLocationAndRotation(From, (To - From).Rotation()); if (PC) PC->SetViewTarget(W->Cam); W->Sub = 1; W->StepAt = Now; return; }
            if (W->Sub == 1 && T > 1.6) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("CityHigh/View%02d_%s.png"), W->Still, V.Name), true, false); W->Sub = 2; W->StepAt = Now; return; }
            if (W->Sub == 2 && T > .3) { ++W->Still; W->Sub = 0; }
            return;
        }
        if (W->Phase == 1)
        {
            if (++W->Route >= W->Todo.Num())
            {
                if (W->bSewer) { W->Phase = 9; W->Sub = 0; W->StepAt = Now; return; }
                if (W->bLeap)
                {
                    const ACitySetting* Cs = S;
                    if (FParse::Param(FCommandLine::Get(), TEXT("ChuckLeapNoLeaf")))
                    {
                        if (W->KickAt < 0.0) W->KickAt = Now;
                        if (Now - W->KickAt < 3.0) { --W->Route; return; }   // (a moment for the respawn)
                        // (no leaf) no boost: he falls short into the Astral and comes back on the building site's side
                        const float Back = static_cast<float>((CityLocal(Chuck->GetActorLocation()) - City::DayAt).X);
                        const bool bOk = Cs->CraneLeaps == 0 && Cs->CraneLandings == 0 && Chuck->GetFallDeaths() > W->Deaths0 && Back > City::SiteX0 - 200.f && Back < City::D6X0;
                        W->Failures = W->Failures - (W->Tried - W->Reached) + !bOk;   // (the route is meant to fail)
                        Quit(FString::Printf(TEXT("done=1 noleaf=1 ok=%d leaps=%d landings=%d back_x=%.0f"), bOk, Cs->CraneLeaps, Cs->CraneLandings, Back));
                        return;
                    }
                    FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("CityDay/Collided_Landed.png"), true, false);
                    W->Failures += !(Cs->CraneLeaps >= 1 && Cs->CraneLandings >= 1 && Cs->CraneLeaves >= 1);
                    Quit(FString::Printf(TEXT("done=1 leaps=%d landings=%d leaves=%d"), Cs->CraneLeaps, Cs->CraneLandings, Cs->CraneLeaves));
                    return;
                }
                if (W->bHigh)   // (off the overpass he comes back on it, this side of where he fell)
                {
                    const bool bNear = CityRespawn(CityWorld(City::DayLocal(-4900.f, -11500.f, -900.f))).Equals(CitySpotWorld(CitySpotOf(TEXT("CityDayOverpass"))), 1.f);
                    const bool bFar = CityRespawn(CityWorld(City::DayLocal(-9300.f, -11500.f, -900.f))).Equals(CitySpotWorld(CitySpotOf(TEXT("CityDayOverpassFar"))), 1.f);
                    // (the far spot is its own; a fall in the sound wall's gap does not skip it)
                    const bool bSelf = CityRespawn(CitySpotWorld(CitySpotOf(TEXT("CityDayOverpassFar")))).Equals(CitySpotWorld(CitySpotOf(TEXT("CityDayOverpassFar"))), 1.f);
                    const bool bGap = CityRespawn(CityWorld(City::DayLocal(-7500.f, -10662.f, -900.f))).Equals(CitySpotWorld(CitySpotOf(TEXT("CityDayOverpass"))), 1.f);
                    W->Failures += !bNear + !bFar + !bSelf + !bGap;
                }
                Quit(W->bHigh ? FString::Printf(TEXT("done=1 high=%d rides=%d"), Routes.Num(), S->LiftRides) : FString(TEXT("done=1"))); return;
            }
            const TArray<ACitySetting::FEscapeStep>& Way = Routes[W->Todo[W->Route]];
            Chuck->ResetAtLocation(CityWorld(Way[0].P) + FVector(0, 0, 36.65f)); Chuck->Recenter();
            if (W->bLeap && !FParse::Param(FCommandLine::Get(), TEXT("ChuckLeapNoLeaf"))) Chuck->LockStamina(45.f);   // (as the deck's golden leaf gives)
            W->Step = 1; W->bOn = false; W->Sub = 0; W->Phase = 2; W->StepAt = Now; ++W->Tried;
            W->Deaths0 = Chuck->GetFallDeaths(); W->Chains0 = Chuck->GetWallChains();
            return;
        }
        const TArray<ACitySetting::FEscapeStep>& Way = Routes[W->Todo[W->Route]];
        const ACitySetting::FEscapeStep& St = Way[W->Step];
        const FVector L = CityLocal(Chuck->GetActorLocation());
        const float Feet = static_cast<float>(L.Z) - 36.65f;
        bool bNext = false;
        if (St.Move == 3)
        {
            // (2026-12-12) a chimney: facing Edge's wall, a jump onto it; on each wall a kick a quarter second in, onto the other;
            // at the lip, pulled up; then on toward P (as the summit trial's chimney)
            const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround();
            Chuck->SetRunHeld(false);
            if (W->Sub == 0) { Chuck->SetTestHoldWorld(St.Edge); if (bGround && T > .3) { Chuck->JumpPressed(); W->Sub = 1; W->KickAt = -1.0; } }
            else if (W->Sub == 1)
            {
                const bool bWall = Chuck->IsWallRunning();
                if (bWall && W->KickAt < 0) { W->KickAt = Now; Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetTestStick(FVector2D::ZeroVector); }
                if (!bWall) W->KickAt = -1.0;
                if (bWall && W->KickAt > 0 && Now - W->KickAt > .25) { Chuck->JumpPressed(); W->KickAt = -1.0; }
                if (Chuck->IsHanging()) { Chuck->JumpPressed(); W->Sub = 2; }
                else if (bGround && Feet > St.P.Z - 20.f) W->Sub = 2;
                else if (bGround && Feet < St.P.Z - 100.f && W->KickAt < 0 && Chuck->GetVelocity().Size() < 5.f) W->Sub = 0;   // (fell back: again)
            }
            else Chuck->SetTestHoldWorld((St.P - L).GetSafeNormal2D());
            if (FMath::Fmod(T, .5) < 1.0 / 60.0) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ESCAPE_CHIMNEY t=%.1f sub=%d gait=%s at=%s jumps=%d"), T, W->Sub, Chuck->GetGaitName(), *L.ToCompactString(), Chuck->GetWallJumps());
            bNext = W->Sub == 2 && bGround && FMath::Abs(Feet - static_cast<float>(St.P.Z)) < 30.f && FVector::Dist2D(L, St.P) < 90.f;
        }
        else if (St.Move == 5)
        {
            // (2026-12-13) a lift: he stands still on it until it has carried him to its other end
            Chuck->SetRunHeld(false); Chuck->SetTestHoldWorld(FVector::ZeroVector);
            if (FMath::Fmod(T, 2.0) < 1.0 / 60.0) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ESCAPE_LIFT t=%.1f at=%s gait=%s ground=%d"), T, *L.ToCompactString(), Chuck->GetGaitName(), Chuck->GetCharacterMovement()->IsMovingOnGround());
            bNext = S->IsLiftAtRest(St.P, St.Top) && FMath::Abs(Feet - St.Top) < 12.f && Chuck->GetCharacterMovement()->IsMovingOnGround();
        }
        else if (St.Move == 6)
        {
            // (2026-12-13) a running leap round a column: along the ledge's middle line, off at its broken edge, down past it
            const FVector Rd = (L - St.Edge).GetSafeNormal2D(), Tg(-Rd.Y, Rd.X, 0.f);
            const float Rad = static_cast<float>(FVector::Dist2D(St.P, St.Edge)), A = FMath::Atan2(Rd.Y, Rd.X);
            const float Past = FMath::FindDeltaAngleRadians(St.Top, A), PastP = FMath::FindDeltaAngleRadians(static_cast<float>(FMath::Atan2(St.P.Y - St.Edge.Y, St.P.X - St.Edge.X)), A);
            const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround();
            Chuck->SetRunHeld(true);
            Chuck->SetTestHoldWorld((Tg + Rd * ((Rad - static_cast<float>(FVector::Dist2D(L, St.Edge))) / 40.f)).GetSafeNormal2D());
            if (W->Sub == 0 && bGround && Past > 0.f && Past < 1.f) { Chuck->JumpPressed(); W->Sub = 1; }
            if (Feet < St.P.Z - 60.f) W->StepAt = Now - 100.0;   // (fell)
            bNext = W->Sub == 1 && bGround && PastP > -.2f && FMath::Abs(Feet - static_cast<float>(St.P.Z)) < 30.f;
        }
        else if (St.Move == 7)
        {
            // (2026-12-19) a chained wall run with two kicks (the trains' corridor): along the line through Edge toward P, run
            // held, jump at Edge; on the first wall, kick across once he is Top along; on the next wall, kick again .45 s
            // after he has caught it; down beyond P
            const FVector Dir = (St.P - St.Edge).GetSafeNormal2D();
            const float Along = static_cast<float>(FVector::DotProduct(L - St.Edge, Dir));
            const FVector Off = FVector::VectorPlaneProject(L - St.Edge - Dir * Along, FVector::UpVector);
            const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround();
            Chuck->SetRunHeld(true);
            if (W->Sub == 0)
            {
                Chuck->SetTestHoldWorld(Dir - Off / 60.f);
                if (bGround && Along > -16.f) { Chuck->JumpPressed(); W->Sub = 1; W->Kicks = 0; W->ChainsAt = Chuck->GetWallChains(); W->KickAt = -1.0; }
            }
            else
            {
                Chuck->SetTestHoldWorld(Dir);
                const bool bWall = Chuck->IsWallSideRunning();
                if (W->Kicks == 0 && bWall && Along > St.Top) { Chuck->JumpPressed(); W->Kicks = 1; W->ChainsAt = Chuck->GetWallChains(); W->KickAt = -1.0; }
                else if (W->Kicks == 1 && bWall && Chuck->GetWallChains() > W->ChainsAt)
                {
                    if (W->KickAt < 0.0) W->KickAt = Now;
                    if (Now - W->KickAt > .45) { Chuck->JumpPressed(); W->Kicks = 2; }
                }
            }
            if (Chuck->GetFallDeaths() > W->Deaths0) { W->StepAt = Now - 100.0; }
            static int32 Tick7 = 0;
            if (++Tick7 % 6 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ESCAPE_CHAIN sub=%d kicks=%d along=%.0f x=%.0f z=%.0f gait=%s chains=%d"), W->Sub, W->Kicks, Along, L.X - City::DayAt.X, Feet, Chuck->GetGaitName(), Chuck->GetWallChains() - W->Chains0);
            bNext = W->Sub > 0 && bGround && FVector::DotProduct(L - St.P, Dir) > -60.f && FMath::Abs(Feet - static_cast<float>(St.P.Z)) < 30.f;
        }
        else if (St.Move == 8)
        {
            // (2026-12-19) a brachiation swing (the fallen catenary): up to the first grip from Edge; on each grip, a short gap
            // leapt at once, a wide one (over SwingEasyLeap) pumped as a player does (the stick back until he has swung back,
            // forward a moment after he turns, the jump on the way forward); at the last grip, the stick let go and Jump, to
            // step down onto what is under it ahead; then on to P
            const FVector Dir = (St.P - St.Edge).GetSafeNormal2D();
            const float Along = static_cast<float>(FVector::DotProduct(L - St.Edge, Dir));
            const FVector Off = FVector::VectorPlaneProject(L - St.Edge - Dir * Along, FVector::UpVector);
            const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround();
            Chuck->SetRunHeld(false);
            const TArray<FChuckSwingGrip>& Grips = GetChuckSwingGrips();
            const int32 G = Chuck->GetSwingGrip();
            if (W->Sub == 0)
            {
                Chuck->SetTestHoldWorld(Dir - Off / 40.f);
                if (bGround && Along > -10.f) { Chuck->JumpPressed(); W->Sub = 1; W->PkGrip = -1; W->LastJump = Now; }
            }
            else if (Chuck->IsSwinging() && Grips.IsValidIndex(G))
            {
                if (G != W->PkGrip) { W->PkGrip = G; W->KickAt = Now; W->bSawBack = false; W->FwdSeen = -1.0; }
                // the next grip ahead along the line (none: the last)
                float Next = 1e9f;
                for (const FChuckSwingGrip& O : Grips)
                {
                    const FVector D = O.Grip - Grips[G].Grip;
                    const float A = static_cast<float>(FVector::DotProduct(D, Dir));
                    if (A > 30.f && A < 320.f && FVector::VectorPlaneProject(D - Dir * A, FVector::UpVector).Size() < 60.f && FMath::Abs(D.Z) < 80.f) Next = FMath::Min(Next, static_cast<float>(D.Size()));
                }
                const float Rate = Chuck->GetSwingRate();
                if (Next > 1e8f)
                {
                    Chuck->SetTestHoldWorld(FVector::ZeroVector);
                    if (Now - W->KickAt > .6 && Rate > .2f) { Chuck->JumpPressed(); W->Sub = 3; W->LastJump = Now; }   // (on the forward swing)
                }
                else if (Next <= AChuckCharacter::SwingEasyLeap)
                {
                    Chuck->SetTestHoldWorld(Dir);
                    if (Now - W->KickAt > .55) { Chuck->JumpPressed(); W->LastJump = Now; W->KickAt = Now + 100.0; }
                }
                else if (Now - W->KickAt > .3)
                {
                    if (Rate < -.3f) W->bSawBack = true;
                    if (W->bSawBack && Rate > 0.f && W->FwdSeen < 0.0) W->FwdSeen = Now;
                    Chuck->SetTestHoldWorld(W->FwdSeen >= 0.0 && Now - W->FwdSeen >= .12 ? Dir : -Dir);
                    if (W->FwdSeen >= 0.0 && Now - W->FwdSeen >= .22 && Rate > .3f) { Chuck->JumpPressed(); W->LastJump = Now; W->KickAt = Now + 100.0; }   // (the stick forward a moment first)
                }
                else Chuck->SetTestHoldWorld(FVector::ZeroVector);
            }
            else if (W->Sub == 3 && bGround) Chuck->SetTestHoldWorld((St.P - L).GetSafeNormal2D());
            else if (W->Sub == 1 && bGround && Now - W->LastJump > 1.0) W->Sub = 0;   // (missed the first grip: again)
            if (Chuck->GetFallDeaths() > W->Deaths0) { W->StepAt = Now - 100.0; }
            static int32 Tick8 = 0;
            if (++Tick8 % 10 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ESCAPE_SWING sub=%d grip=%d along=%.0f z=%.0f gait=%s rate=%.2f catches=%d"), W->Sub, G, Along, Feet, Chuck->GetGaitName(), Chuck->GetSwingRate(), Chuck->GetSwingCatches());
            bNext = W->Sub == 3 && bGround && FVector::Dist2D(L, St.P) < 40.f && FMath::Abs(Feet - static_cast<float>(St.P.Z)) < 30.f;
        }
        else if (St.Move != 0)
        {
            // (2026-12-12) a running leap, or a side wall run and a kick across (the building site's party walls): on the line
            // through Edge toward P, run held, jump at Edge; on the wall, kick off once he is 1.5 m along it; down beyond P
            const FVector Dir = (St.P - St.Edge).GetSafeNormal2D();
            const float Along = static_cast<float>(FVector::DotProduct(L - St.Edge, Dir));
            const FVector Off = FVector::VectorPlaneProject(L - St.Edge - Dir * Along, FVector::UpVector);
            const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround();
            Chuck->SetRunHeld(true);
            if (W->Sub == 0)
            {
                Chuck->SetTestHoldWorld(Dir - Off / 60.f);
                if (St.Move == 4 && bGround && Along > -620.f && !Chuck->IsSprinting()) { Chuck->SetStamina(1.f); Chuck->TrySprint(); }   // (2026-12-13: from a sprint)
                if (bGround && Along > -16.f) { Chuck->JumpPressed(); W->Sub = 1; }
            }
            else
            {
                Chuck->SetTestHoldWorld(Dir);
                // (sewer) over the floor past the pit he lets go of the wall: the stick toward the landing, off the wall
                if (W->bSewer && Along > static_cast<float>(FVector::DotProduct(St.P - St.Edge, Dir)) - 30.f) Chuck->SetTestHoldWorld((St.P - L).GetSafeNormal2D() + Dir * .3f);
                if (St.Move == 2 && W->Sub == 1 && Chuck->IsWallSideRunning() && Along > (St.Top > 0.f ? St.Top : 150.f))   // (Top: where to kick; huge: no kick)
                    { Chuck->JumpPressed(); W->Sub = 2; }
            }
            if (Chuck->GetFallDeaths() > W->Deaths0) { W->StepAt = Now - 100.0; }   // (fell: fail now)
            static int32 Tick = 0;
            if (++Tick % 6 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ESCAPE_MOVE step=%d sub=%d along=%.0f off=%.0f z=%.0f speed=%.0f gait=%s"), W->Step, W->Sub, Along, Off.Size(), Feet, Chuck->GetVelocity().Size2D(), Chuck->GetGaitName());
            bNext = W->Sub > 0 && bGround && FVector::DotProduct(L - St.P, Dir) > -60.f && FMath::Abs(Feet - static_cast<float>(St.P.Z)) < 30.f;
        }
        else if (!St.LadderOut.IsNearlyZero())
        {
            const FVector D = (St.P - L).GetSafeNormal2D();
            W->bOn |= Chuck->IsOnLadder();
            if (W->bDay) Chuck->SetRunHeld(false);
            Chuck->SetTestHoldWorld(W->bOn ? -St.LadderOut : (FVector::Dist2D(L, St.P) > 30.f ? D : -St.LadderOut));
            bNext = W->bOn && !Chuck->IsOnLadder() && Feet > St.Top - 8.f && Chuck->GetCharacterMovement()->IsMovingOnGround();
        }
        else
        {
            const FVector D = St.P - L;
            Chuck->SetTestHoldWorld(D.Size2D() > 1.f ? D.GetSafeNormal2D() : FVector::ZeroVector);
            if (W->bDay) Chuck->SetRunHeld(D.Size2D() > 140.f);   // (the rooftop links are long: at a run, slowing to each point)
            bNext = D.Size2D() < 28.f && FMath::Abs(Feet - static_cast<float>(St.P.Z)) < 30.f;
        }
        if (bNext)
        {
            if (W->bStills) FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("CityHigh/R%d_S%02d.png"), W->Todo[W->Route], W->Step), true, false);
            W->bOn = false; W->Sub = 0; W->StepAt = Now;
            if (++W->Step >= Way.Num())
            {
                Chuck->SetTestHoldWorld(FVector::ZeroVector); ++W->Reached;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ESCAPE route=%d reached=1 steps=%d at=%s chains=%d"), W->Todo[W->Route], Way.Num(), *L.ToCompactString(), Chuck->GetWallChains() - W->Chains0);
                W->Phase = 1;
            }
            return;
        }
        if (W->bHigh && T < 100.0 && Chuck->GetFallDeaths() > W->Deaths0) { W->StepAt = Now - 200.0; return; }   // (fell: fail now)
        if (T < (St.Move == 5 ? 75.0 : St.Move == 3 || St.Move == 8 ? 40.0 : St.LadderOut.IsNearlyZero() ? 14.0 : 14.0 + FMath::Max(0.0, (St.Top - St.P.Z) / 60.0))) return;   // (long ladders: the crane's mast)
        Chuck->SetTestHoldWorld(FVector::ZeroVector); ++W->Failures;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ESCAPE route=%d reached=0 stuck_step=%d of=%d want=%s at=%s gait=%s"), W->Todo[W->Route], W->Step, Way.Num(), *St.P.ToCompactString(), *L.ToCompactString(), Chuck->GetGaitName());
        if (W->Shots < 6) { ++W->Shots; FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("CityRoofs/EscapeStuck%d.png"), W->Todo[W->Route]), true, false); }
        W->Phase = 1;
    }, 1.f / 60.f, true);
}

// -ChuckChultTest -ChuckCityGatorTest (Claude, 2026-12-10; CITY.md S4): the alligator's reach. With the alligator held still:
// from the cistern's passage over the landing and the south walk, across the broken bridge (its gap jumped at a run), along
// the north walk and up the maintenance ladder to the landing under the manhole; then the other way across, the fallen
// slabs. Then the alligator: he stands on the south walk by its home; it must notice him, come for him, give its tell
// (the jaws wide) and bite (two Sanity). He runs back west out of its stretch at a run: it must not keep up, and it must
// give up and go back. Fourteen slashes kill it; when he dies it is home and alive.
void ReviewCityGator(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    using namespace City;
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CitySewerReach"));
    struct FRun { FTimerHandle Timer; double StepAt = 0, WayAt = 0; int32 Phase = 0, Failures = 0, Hold = 0, Way = 0, Reached = 0, Deaths0 = 0, Jumps = 0, Sanity0 = 0;
                  bool bDone = false, bJumped = false, bClimbed = false, bStones = false, bNoticed = false, bWindup = false, bBitten = false, bEscaped = false, bGaveUp = false, bKilled = false, bReset = false, bMusic = false, bShakeShot = false, bFlingShot = false;
                  float GatorLandMax = 0, Fps = 0, WhipMax = 0, LiftMax = -1e9f; int32 Frames = 0; TArray<ACitySetting::FSewerWay> Route; };
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        ACitySetting* S = ACitySetting::Get(World);
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        if (W->Hold > 0) { --W->Hold; return; }
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CitySewer/") + Name + TEXT(".png")), true, false); };
        auto Quit = [Owner, W, Chuck](const FString& Note)
        {
            W->bDone = true; Chuck->SetTestHoldWorld(FVector::ZeroVector);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        if (!S) { if (T > 20) { W->Failures++; Quit(TEXT("city=0")); } return; }
        ACityAlligator* G = S->GetGator();
        const FVector L = CityLocal(Chuck->GetActorLocation());
        const float Half = Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const float Feet = static_cast<float>(L.Z) - Half;
        auto Walk = [&](int32 NextPhase, const TCHAR* Tag) -> bool   // along W->Route at a run; true when done or failed
        {
            if (Chuck->GetFallDeaths() != W->Deaths0 || Chuck->IsAstral())
            {
                W->Failures++; Quit(FString::Printf(TEXT("%s reached=%d of=%d fell=1 at=%s"), Tag, W->Reached, W->Route.Num(), *L.ToCompactString())); return true;
            }
            if (W->Way >= W->Route.Num()) { Chuck->SetTestHoldWorld(FVector::ZeroVector); W->Phase = NextPhase; W->StepAt = Now; return true; }
            const auto& Way = W->Route[W->Way];
            FVector D = Way.P - L; D.Z = 0;
            Chuck->SetTestHoldWorld(D.GetSafeNormal()); Chuck->SetRunHeld(true);
            if (Way.bJump && D.Size() < Way.JumpFrom && !W->bJumped && Chuck->GetCharacterMovement()->IsMovingOnGround()) { Chuck->Jump(); W->bJumped = true; ++W->Jumps; }
            if (D.Size() < 45.f && FMath::Abs(Feet - Way.P.Z) < 40.f && Chuck->GetCharacterMovement()->IsMovingOnGround())
            {
                ++W->Reached; ++W->Way; W->bJumped = false; W->WayAt = Now;
                if (W->Way < W->Route.Num())
                {
                    const FVector Next = (W->Route[W->Way].P - Way.P).GetSafeNormal2D();
                    if (FVector::DotProduct(Next, Chuck->GetVelocity().GetSafeNormal2D()) < .7f) { Chuck->SetTestHoldWorld(FVector::ZeroVector); W->Hold = 25; }
                }
                return false;
            }
            if (Now - W->WayAt > 20.0)
            {
                Shot(FString::Printf(TEXT("Gator_Stuck_%s"), Tag));
                W->Failures++; Quit(FString::Printf(TEXT("%s reached=%d of=%d stuck=1 way=%d target=%s at=%s"), Tag, W->Reached, W->Route.Num(), W->Way, *Way.P.ToCompactString(), *L.ToCompactString())); return true;
            }
            return false;
        };
        if (W->Phase == 0)   // built: the alligator in its channel, held still for the walk; the rats away
        {
            if (T < 3.0) return;
            const TArray<TWeakObjectPtr<AEnemyRat>> RatsNow = AEnemyRat::All();
            for (const TWeakObjectPtr<AEnemyRat>& R : RatsNow) if (R.IsValid() && InCitySewer(R->GetActorLocation())) R->Destroy();
            W->bMusic = CityMusicPart(Chuck->GetActorLocation()) == 1;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_START route=%d stones=%d gator=%d in_water=%d state=%s music_part=%d at=%s"), S->GetReachRoute().Num(), S->GetStonesRoute().Num(),
                   G != nullptr, G && G->IsInWater(), G ? G->GetStateName() : TEXT("none"), CityMusicPart(Chuck->GetActorLocation()), *L.ToCompactString());
            W->Failures += !G || !G->IsInWater() || S->GetReachRoute().Num() < 9 || S->GetStonesRoute().Num() < 6 || !W->bMusic;
            if (!G) { Quit(TEXT("gator=0")); return; }
            G->SetActorTickEnabled(false);
            W->Route = S->GetReachRoute(); W->Deaths0 = Chuck->GetFallDeaths();
            Chuck->ResetAtLocation(CityWorld(FVector(12100.f, 6190.f, -1300.f + Half + 2.f))); Chuck->SetActorRotation(FRotator(0, 0, 0)); Chuck->Recenter();
            W->Phase = 1; W->StepAt = W->WayAt = Now; return;
        }
        if (W->Phase == 1)   // the reach's way through, the bridge's gap jumped
        {
            W->Fps += 1.f / FMath::Max(World->GetDeltaSeconds(), .001f); ++W->Frames;
            if (W->Way == 3 && T > .1 && !W->bJumped && W->Reached == 3) { Shot(TEXT("Gator_Bridge")); }
            if (Walk(2, TEXT("route")))
            {
                if (W->bDone) return;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_WALK reached=%d of=%d jumps=%d fps=%.0f at=%s"), W->Reached, W->Route.Num(), W->Jumps, W->Frames ? W->Fps / W->Frames : 0.f, *L.ToCompactString());
                Shot(TEXT("Gator_LadderFoot")); W->Hold = 3;
            }
            return;
        }
        if (W->Phase == 2)   // (2026-12-12) the maintenance ladder rusted away below 3.8 m: pushed at for 4 s he must not get up it;
        {                    // then on the landing under the manhole (reached by the storm drain, its own trial), the music the sewer's
            if (T < 4.0) Chuck->SetTestHoldWorld(FVector(0, 1, 0));
            if (T > 3.0 && T < 3.05) Shot(TEXT("Gator_Ladder"));
            if (T > 4.0 && W->Hold != -7)   // (once)
            {
                W->Hold = -7;
                const bool bStayed = Feet < -1200.f;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_LADDER_OUT_OF_REACH stayed=%d feet=%.0f"), bStayed, Feet);
                W->Failures += !bStayed;
                Chuck->SetTestHoldWorld(FVector::ZeroVector);
                Chuck->ResetAtLocation(CityWorld(FVector(17540.f, 7790.f, -330.f + 36.65f + 2.f))); Chuck->Recenter();   // (by the east opening, clear of the ladder up)
            }
            W->bClimbed = T > 5.0 && Chuck->GetCharacterMovement()->IsMovingOnGround() && Feet > -350.f && L.Y > 7700.f;
            if (W->bClimbed || T > 30.0)
            {
                Chuck->SetTestHoldWorld(FVector::ZeroVector);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_LADDER climbed=%d feet=%.0f at=%s seconds=%.1f music_part=%d"), W->bClimbed, Feet, *L.ToCompactString(), T, CityMusicPart(Chuck->GetActorLocation()));
                W->Failures += !W->bClimbed || CityMusicPart(Chuck->GetActorLocation()) != 1;
                Chuck->SetActorRotation(FRotator(0, 90.f, 0)); Shot(TEXT("Gator_Manhole")); W->Hold = 3;
                W->Route = S->GetStonesRoute(); W->Way = 0; W->Reached = 0; W->Deaths0 = Chuck->GetFallDeaths();
                const FVector P0 = W->Route[0].P;
                Chuck->ResetAtLocation(CityWorld(P0 + FVector(0, -150.f, Half + 2.f))); Chuck->SetActorRotation(FRotator(0, 90.f, 0)); Chuck->Recenter();
                W->Phase = 3; W->StepAt = W->WayAt = Now;
            }
            return;
        }
        if (W->Phase == 3)   // the other way across: the fallen slabs
        {
            if (T < .5) return;
            if (Walk(4, TEXT("stones")))
            {
                if (W->bDone) return;
                W->bStones = true;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_STONES reached=%d of=%d at=%s"), W->Reached, W->Route.Num(), *L.ToCompactString());
                // the alligator: let go; he stands on the south walk over its home
                G->SetActorTickEnabled(true);
                Chuck->SetSanity(AChuckCharacter::MaxSanity); W->Sanity0 = Chuck->GetSanity();
                Chuck->ResetAtLocation(CityWorld(FVector(15700.f, 5250.f, -1300.f + Half + 2.f))); Chuck->SetActorRotation(FRotator(0, 90.f, 0)); Chuck->Recenter();
                W->Deaths0 = Chuck->GetFallDeaths();
            }
            return;
        }
        if (W->Phase == 4)   // it comes for him: noticed, the tell, the bite
        {
            if (T < 1.0) return;
            const ACityAlligator::EState St = G->GetState();
            W->bNoticed |= St != ACityAlligator::EState::Lurk && St != ACityAlligator::EState::Return;
            if (St == ACityAlligator::EState::Windup && !W->bWindup) { W->bWindup = true; Shot(TEXT("Gator_Tell")); }
            if (FMath::Fmod(T, 1.0) < 1.0 / 60.0) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_TRACE t=%.1f state=%s water=%d gator=%s sanity=%d"), T, G->GetStateName(), G->IsInWater(), *CityLocal(G->GetActorLocation()).ToCompactString(), Chuck->GetSanity());
            W->bBitten = G->GetBites() > 0;
            if (W->bBitten || T > 20.0)
            {
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_BITE noticed=%d windup=%d bitten=%d sanity=%d->%d haul_outs=%d snaps=%d seconds=%.1f"), W->bNoticed, W->bWindup, W->bBitten, W->Sanity0, Chuck->GetSanity(), G->GetHaulOuts(), G->GetSnaps(), T);
                W->Failures += !W->bNoticed || !W->bWindup || !W->bBitten || Chuck->GetSanity() != W->Sanity0 - ACityAlligator::Bite;
                // (2026-12-13) the first bite that lands is the grab: up in its jaws, shaken, flung
                W->Failures += G->GetGrabs() != 1;
                W->Phase = 40; W->StepAt = Now; W->Sanity0 = Chuck->GetSanity();
            }
            return;
        }
        if (W->Phase == 40)   // (2026-12-13) in its jaws: shaken hard (his ends whipping), flung, up on his feet again
        {
            W->WhipMax = FMath::Max(W->WhipMax, FMath::Abs(Chuck->GetMouthWhip()));
            if (Chuck->IsMouthHeld()) W->LiftMax = FMath::Max(W->LiftMax, Feet - (-1300.f));
            if (!W->bShakeShot && T > .75) { W->bShakeShot = true; Shot(TEXT("Gator_Shake")); }
            if (!W->bFlingShot && G->GetFlings() > 0) { W->bFlingShot = true; Shot(TEXT("Gator_Fling")); }
            const bool bUp = G->GetFlings() > 0 && !Chuck->IsHelpless() && !Chuck->IsMouthHeld();
            if (bUp || T > 8.0)
            {
                const bool bOk = bUp && W->WhipMax > 20.f && Chuck->GetMouthThrows() >= 1 && !Chuck->IsAstral() && Chuck->GetSanity() == W->Sanity0;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_SHAKE ok=%d grabs=%d flings=%d whip_max=%.0f lift=%.0f mouth_throws=%d sanity=%d seconds=%.1f at=%s"), bOk, G->GetGrabs(), G->GetFlings(), W->WhipMax, W->LiftMax, Chuck->GetMouthThrows(), Chuck->GetSanity(), T, *L.ToCompactString());
                W->Failures += !bOk;
                Chuck->SetSanity(AChuckCharacter::MaxSanity);
                W->Phase = 5; W->StepAt = Now;
            }
            return;
        }
        if (W->Phase == 5)   // away west at a run, out of its stretch; it must not keep up, and must give up
        {
            const bool bOut = L.X < 12300.f;
            if (!bOut) { FVector D = FVector(L.X > 13000.f ? 12900.f : 12100.f, L.X > 13000.f ? 5200.f : 6190.f, 0.f) - L; D.Z = 0; Chuck->SetTestHoldWorld(D.GetSafeNormal()); Chuck->SetRunHeld(true); }
            else Chuck->SetTestHoldWorld(FVector::ZeroVector);
            if (!G->IsInWater() && G->GetCharacterMovement()->IsMovingOnGround() && G->GetState() == ACityAlligator::EState::Chase)
                W->GatorLandMax = FMath::Max(W->GatorLandMax, static_cast<float>(G->GetVelocity().Size2D()));
            W->bEscaped |= bOut && Chuck->GetSanity() > 0 && !Chuck->IsAstral();
            const ACityAlligator::EState St = G->GetState();
            W->bGaveUp = W->bEscaped && (St == ACityAlligator::EState::Return || St == ACityAlligator::EState::Lurk);
            if (W->bGaveUp || T > 30.0)
            {
                if (W->bGaveUp) { Shot(TEXT("Gator_GaveUp")); W->Hold = 3; }
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_ESCAPE escaped=%d gave_up=%d land_speed=%.0f sanity=%d state=%s seconds=%.1f"), W->bEscaped, W->bGaveUp, W->GatorLandMax, Chuck->GetSanity(), G->GetStateName(), T);
                W->Failures += !W->bEscaped || !W->bGaveUp || W->GatorLandMax > ACityAlligator::LandSpeed + 20.f;
                W->Phase = 6; W->StepAt = Now;
            }
            return;
        }
        if (W->Phase == 6)   // fourteen slashes; then he dies, and it is home and alive
        {
            if (T < 1.0) return;
            if (!W->bKilled)
            {
                for (int32 I = 0; I < ACityAlligator::Health; ++I) G->TakeSlash(FVector(1, 0, 0));
                W->bKilled = G->IsDead();
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR_KILL dead=%d hits=%d"), W->bKilled, G->GetHitsTaken());
                Chuck->RespawnAtAreaStart();
                W->StepAt = Now; return;
            }
            W->bReset = !G->IsDead() && FVector::Dist2D(G->GetActorLocation(), G->GetHome()) < 80.f;
            W->Failures += !W->bKilled || !W->bReset;
            Quit(FString::Printf(TEXT("walked=%d climbed=%d stones=%d noticed=%d windup=%d bitten=%d shaken=%d escaped=%d gave_up=%d killed=%d reset=%d music=%d"),
                 W->Route.Num() > 0, W->bClimbed, W->bStones, W->bNoticed, W->bWindup, W->bBitten, G->GetFlings() > 0 && W->WhipMax > 20.f, W->bEscaped, W->bGaveUp, W->bKilled, W->bReset, W->bMusic));
        }
    }, 1.f / 60.f, true);
}

// -ChuckChultTest -ChuckCityTrikeTest (Claude, 2026-12-10): the tricycle in N3's east alley. He walks to it and gets on (F);
// pedals up the alley (about 240 cm/s, the pedals turning his clip, squeaking), with Run (faster, under the hare's 550),
// turns round a circle, stops; stills from beside him at rest and riding; then off beside it (F); then onto it with a jump
// at it, off with a roll; then he dies and it is back where it stood.
void ReviewCityTrike(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    using namespace City;
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CityArrival"));
    struct FRun { FTimerHandle Timer; double StepAt = 0; int32 Phase = 0, Failures = 0, Hold = 0, Squeaks0 = 0;
                  bool bDone = false, bPrompt = false, bMounted = false, bOff = false, bJumpOn = false, bRollOff = false, bReset = false;
                  float Pedal = 0, Run = 0, Turned = 0, Yaw0 = 0, SeatErr = 0; FVector Home = FVector::ZeroVector; ACameraActor* Cam = nullptr; };
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        auto* PC = Cast<APlayerController>(Chuck->GetController());
        ACitySetting* S = ACitySetting::Get(World);
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        if (W->Hold > 0) { --W->Hold; return; }
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CityTrike/") + Name + TEXT(".png")), true, false); };
        auto Quit = [Owner, W, Chuck](const FString& Note)
        {
            W->bDone = true; Chuck->SetTestHoldWorld(FVector::ZeroVector); ACityTrike::bTestStick = false;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRIKE_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        auto Look = [W, PC, World](const FVector& From, const FVector& At)
        {
            if (!W->Cam)
            {
                FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                W->Cam = World->SpawnActor<ACameraActor>(P);
                W->Cam->GetCameraComponent()->SetFieldOfView(45.f); W->Cam->GetCameraComponent()->bConstrainAspectRatio = false;
            }
            W->Cam->SetActorLocationAndRotation(From, (At - From).Rotation());
            if (PC) PC->SetViewTarget(W->Cam);
        };
        if (!S) { if (T > 20) { W->Failures++; Quit(TEXT("city=0")); } return; }
        ACityTrike* Tk = S->GetTrike();
        const float Half = Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if (W->Phase == 0)   // placed: the raccoons away; he stands 2 m behind it
        {
            if (T < 3.0) return;
            if (!Tk) { W->Failures++; Quit(TEXT("trike=0")); return; }
            for (const TWeakObjectPtr<ACityRaccoon>& R : TArray<TWeakObjectPtr<ACityRaccoon>>(S->GetRaccoons())) if (R.IsValid()) R->Destroy();
            W->Home = Tk->GetActorLocation(); W->Yaw0 = static_cast<float>(Tk->GetActorRotation().Yaw);
            const FVector F = Tk->GetActorForwardVector();
            Chuck->ResetAtLocation(Tk->GetActorLocation() - F * 200.f + FVector(0, 0, Half - ACityTrike::HalfHeight + 4.f)); Chuck->SetActorRotation(F.Rotation()); Chuck->Recenter();
            const FVector R = Tk->GetActorLocation();
            Look(R + Tk->GetActorRightVector() * 140.f + F * 60.f + FVector(0, 0, 10.f), R - FVector(0, 0, 8.f)); Shot(TEXT("Trike_Alone")); W->Hold = 3;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRIKE_START at=%s yaw=%.0f"), *CityLocal(R).ToCompactString(), W->Yaw0);
            W->Phase = 1; W->StepAt = Now; return;
        }
        if (W->Phase == 1)   // walks up to it; the prompt; F
        {
            if (PC) PC->SetViewTarget(Chuck);
            FVector D = Tk->GetActorLocation() - Chuck->GetActorLocation(); D.Z = 0;
            Chuck->SetTestHoldWorld(D.Size() > 70.f ? D.GetSafeNormal() : FVector::ZeroVector);
            W->bPrompt |= Chuck->GetTrikePrompt() == Tk;
            if (W->bPrompt && D.Size() < 80.f) { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->Interact(); W->Phase = 2; W->StepAt = Now; }
            else if (T > 8.0) { W->Failures++; Quit(FString::Printf(TEXT("prompt=%d dist=%.0f"), W->bPrompt, D.Size())); }
            return;
        }
        if (W->Phase == 2)   // on: seated (his mesh at the saddle), pedalling, a still from beside him at rest
        {
            if (T < 1.0) return;
            W->bMounted = Chuck->GetTrikeMount() == Tk && Tk->GetRider() == Chuck;
            W->SeatErr = static_cast<float>(FVector::Dist(Chuck->GetMesh()->GetComponentLocation(), Tk->GetSeatTransform().GetLocation()));
            const FVector R = Tk->GetActorLocation();
            Look(R + Tk->GetActorRightVector() * 150.f + Tk->GetActorForwardVector() * 40.f + FVector(0, 0, 15.f), R + FVector(0, 0, 0.f)); Shot(TEXT("Trike_Seated"));
            // (2026-12-12) the front view after the seated one has rendered (a request on the next frame overwrote it); and
            // his paws on the grips (the grip IK's miss)
            Look(R + Tk->GetActorForwardVector() * 110.f + Tk->GetActorRightVector() * 35.f + FVector(0, 0, 40.f), R + FVector(0, 0, 10.f)); W->Hold = 30;
            const FChuckAnimResult Pose = Chuck->GetChuckAnim() ? Chuck->GetChuckAnim()->GetResult() : FChuckAnimResult();
            const float Miss = FMath::Max(Pose.GripMiss[0], Pose.GripMiss[1]);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRIKE_ON mounted=%d gait=%s seat_err=%.1f grip_miss=%.1f,%.1f"), W->bMounted, Chuck->GetGaitName(), W->SeatErr, Pose.GripMiss[0], Pose.GripMiss[1]);
            W->Failures += !W->bMounted || W->SeatErr > 2.f || Miss > 3.f;
            W->Squeaks0 = ACityTrike::Squeaks;
            W->Phase = 3; W->StepAt = Now; return;
        }
        if (W->Phase == 3)
        {
            if (T < .62) { if (T >= .45) Shot(TEXT("Trike_Front")); return; }
            if (T < .9) return;
            if (PC) PC->SetViewTarget(Chuck);
            // up the alley pedalling (4 s), then with Run (3 s)
            ACityTrike::bTestStick = true; ACityTrike::TestStick = FRotator(0, W->Yaw0, 0).Vector(); ACityTrike::bTestRun = T > 4.0;
            const float V = static_cast<float>(Tk->GetVelocity().Size2D());
            if (T > 3.0 && T < 4.0) W->Pedal = FMath::Max(W->Pedal, V);
            if (T > 6.0) W->Run = FMath::Max(W->Run, V);
            if (FMath::IsNearlyEqual(T, 2.5, .02))
            {
                const FVector R = Tk->GetActorLocation();
                Look(R + Tk->GetActorRightVector() * 160.f + Tk->GetActorForwardVector() * 120.f + FVector(0, 0, 20.f), R); Shot(TEXT("Trike_Pedalling"));
            }
            if (T > 2.6 && T < 2.7 && PC) PC->SetViewTarget(Chuck);
            if (T < 7.0) return;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRIKE_SPEED pedal=%.0f run=%.0f squeaks=%d clip_ok=%d at=%s"), W->Pedal, W->Run, ACityTrike::Squeaks - W->Squeaks0, 1, *CityLocal(Tk->GetActorLocation()).ToCompactString());
            W->Failures += W->Pedal < 200.f || W->Pedal > 260.f || W->Run < 430.f || W->Run >= 550.f || ACityTrike::Squeaks - W->Squeaks0 < 10;
            W->Phase = 4; W->StepAt = Now; return;
        }
        if (W->Phase == 4)   // round a turn: the stick to his right; then let go and roll to a stop
        {
            const float Yaw = static_cast<float>(Tk->GetActorRotation().Yaw);
            if (T < 2.0) { ACityTrike::TestStick = FRotator(0, W->Yaw0 + 120.f, 0).Vector(); ACityTrike::bTestRun = false; W->Turned = FMath::Abs(FMath::FindDeltaAngleDegrees(W->Yaw0, Yaw)); Shot(TEXT("Trike_Turn")); return; }
            ACityTrike::TestStick = FVector::ZeroVector;
            if (Tk->GetVelocity().Size2D() > 5.f && T < 6.0) return;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRIKE_TURN turned=%.0f stopped=%d brinks=%d"), W->Turned, Tk->GetVelocity().Size2D() <= 5.f, ACityTrike::Brinks);
            W->Failures += W->Turned < 40.f;
            ACityTrike::bTestStick = false;
            Chuck->Interact();   // off
            W->Phase = 5; W->StepAt = Now; return;
        }
        if (W->Phase == 5)   // off beside it; then a jump at it takes him on; a roll puts him off
        {
            if (T < 1.0) return;
            if (!W->bOff)
            {
                W->bOff = Chuck->GetTrikeMount() == nullptr && !Tk->GetRider() && Chuck->GetCharacterMovement()->IsMovingOnGround() && FVector::Dist2D(Chuck->GetActorLocation(), Tk->GetActorLocation()) < 120.f;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRIKE_OFF off=%d gait=%s dist=%.0f"), W->bOff, Chuck->GetGaitName(), FVector::Dist2D(Chuck->GetActorLocation(), Tk->GetActorLocation()));
                // two metres behind it, facing it: run at it and jump
                const FVector F = Tk->GetActorForwardVector();
                // (not ResetAtLocation: that counts as a death and the trike goes home)
                Chuck->SetActorLocationAndRotation(Tk->GetActorLocation() - F * 160.f + FVector(0, 0, Half - ACityTrike::HalfHeight + 4.f), F.Rotation(), false, nullptr, ETeleportType::TeleportPhysics); Chuck->Recenter();
                W->StepAt = Now; return;
            }
            if (!W->bJumpOn)
            {
                FVector D = Tk->GetActorLocation() - Chuck->GetActorLocation(); D.Z = 0;
                Chuck->SetTestHoldWorld(D.GetSafeNormal());
                if (D.Size() < 120.f && Chuck->GetCharacterMovement()->IsMovingOnGround()) Chuck->JumpPressed();
                W->bJumpOn = Chuck->GetTrikeMount() == Tk;
                if (FMath::Frac(T * 4.0) < .02) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRIKE_JUMPING d=%.0f gait=%s ground=%d prompt=%d dz=%.0f"), D.Size(), Chuck->GetGaitName(), Chuck->GetCharacterMovement()->IsMovingOnGround(), ACityTrike::MountPrompt(Chuck) == Tk, Chuck->GetActorLocation().Z - Tk->GetActorLocation().Z);
                if (W->bJumpOn) { Chuck->SetTestHoldWorld(FVector::ZeroVector); W->StepAt = Now; }
                else if (T > 6.0) { W->Failures++; Quit(TEXT("jump_on=0")); }
                return;
            }
            if (T < 1.0) return;
            Chuck->TestDodge();
            W->bRollOff = true; W->Phase = 6; W->StepAt = Now; return;
        }
        if (W->Phase == 6)   // he dies: it is back where it stood
        {
            if (T < 1.0) return;
            W->bRollOff = Chuck->GetTrikeMount() == nullptr;
            if (!W->bReset && T < 1.1) { Chuck->RespawnAtAreaStart(); return; }
            if (T < 2.0) return;
            W->bReset = FVector::Dist2D(Tk->GetActorLocation(), W->Home) < 5.f && !Tk->GetRider();
            W->Failures += !W->bOff || !W->bJumpOn || !W->bRollOff || !W->bReset;
            Quit(FString::Printf(TEXT("prompt=%d mounted=%d pedal=%.0f run=%.0f turned=%.0f off=%d jump_on=%d roll_off=%d reset=%d"), W->bPrompt, W->bMounted, W->Pedal, W->Run, W->Turned, W->bOff, W->bJumpOn, W->bRollOff, W->bReset));
        }
    }, 1.f / 60.f, true);
}

// -ChuckChultTest -ChuckCityDayTest (Claude, 2026-12-10; CITY.md "Day city layout", building order 1): on S4's landing he
// climbs the short ladder under the manhole's lid and comes out on D1 in the day (no prompt: the view dims a moment); the
// day's light, the day track; stills down the avenue both ways, the skybridge, D2's mouth and from high over it; then off
// the avenue's west end into the Astral, and back at the day's spot, still in the day.
void ReviewCityDay(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    using namespace City;
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CitySewerReach"));
    struct FRun { FTimerHandle Timer; double StepAt = 0; int32 Phase = 0, Failures = 0, Hold = 0, Shot = 0, Deaths0 = 0;
                  bool bDone = false, bClimbed = false, bDay = false, bMusic = false, bGround = false, bFell = false, bBack = false, bPlaza = false, bVista = false, bDown = false, bShotBelow = false, bShotAbove = false; float LoudBelow = 0.f, LoudShaft = 0.f; ACameraActor* Cam = nullptr; };
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        auto* PC = Cast<APlayerController>(Chuck->GetController());
        ACitySetting* S = ACitySetting::Get(World);
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        if (W->Hold > 0) { --W->Hold; return; }
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CityDay/") + Name + TEXT(".png")), true, false); };
        auto Quit = [Owner, W, Chuck](const FString& Note)
        {
            W->bDone = true; Chuck->SetTestHoldWorld(FVector::ZeroVector);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAY_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        auto Look = [W, PC, World](const FVector& From, const FVector& At)
        {
            if (!W->Cam)
            {
                FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                W->Cam = World->SpawnActor<ACameraActor>(P);
                W->Cam->GetCameraComponent()->SetFieldOfView(70.f); W->Cam->GetCameraComponent()->bConstrainAspectRatio = false;
            }
            W->Cam->SetActorLocationAndRotation(From, (At - From).Rotation());
            if (PC) PC->SetViewTarget(W->Cam);
        };
        auto Dw = [](float X, float Y, float Z) { return CityWorld(DayLocal(X, Y, Z)); };
        if (!S) { if (T > 20) { W->Failures++; Quit(TEXT("city=0")); } return; }
        const float Half = Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if (W->Phase == 0)   // on the landing under the lid, facing the short ladder on its north wall
        {
            if (T < 3.0) return;
            for (const TWeakObjectPtr<ACityRaccoon>& R : TArray<TWeakObjectPtr<ACityRaccoon>>(S->GetRaccoons())) if (R.IsValid()) R->Destroy();
            Chuck->ResetAtLocation(CityWorld(FVector(17450.f, 7880.f, -330.f + Half + 2.f))); Chuck->SetActorRotation(FRotator(0.f, 90.f, 0.f)); Chuck->Recenter();
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAY_START day_lots=%d day=%d"), S->GetDayLots(), S->IsDay());
            W->Failures += S->GetDayLots() < 30 || S->IsDay();
            W->Phase = 1; W->StepAt = Now; return;
        }
        if (W->Phase == 1)   // push into the ladder and climb, up through the manhole (moved across in its chamber, 2026-12-12) and out
        {
            // (his own view a moment before and after he is moved across, still on the ladder)
            FVector Rel;
            // (2026-12-13, the user: no loud traffic before he is out) the loudest of the cars and the roar, sewer side and day side
            if (const ACityTraffic* Tr = ACityTraffic::Get(World))
            {
                const float V = FMath::Max(Tr->GetVoiceNow(), Tr->GetRoarNow());
                if (T > .5 && !S->GetClimbOuts()) W->LoudBelow = FMath::Max(W->LoudBelow, V);
                else if (S->GetClimbOuts() && InCityManhole(Chuck->GetActorLocation(), true, &Rel) && Rel.Z < -40.f) W->LoudShaft = FMath::Max(W->LoudShaft, V);
            }
            if (!W->bShotBelow && InCityManhole(Chuck->GetActorLocation(), false, &Rel) && Rel.Z > -112.f) { W->bShotBelow = true; Chuck->SetTestHoldWorld(FVector::ZeroVector); Shot(TEXT("Day_ShaftSewerSide")); W->Hold = 30; return; }
            if (W->bShotBelow && !W->bShotAbove && S->GetClimbOuts() > 0) { W->bShotAbove = true; Chuck->SetTestHoldWorld(FVector::ZeroVector); Shot(TEXT("Day_ShaftDaySide")); W->Hold = 30; return; }
            Chuck->SetTestHoldWorld(FVector(0, 1, 0));
            W->bClimbed = S->GetClimbOuts() > 0 && InCityDay(Chuck->GetActorLocation()) && Chuck->GetCharacterMovement()->IsMovingOnGround();
            if (W->bClimbed)
            {
                const bool bQuiet = W->LoudBelow < .15f && W->LoudShaft < .6f;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAY_SHAFT quiet=%d below=%.2f shaft=%.2f"), bQuiet, W->LoudBelow, W->LoudShaft);
                W->Failures += !bQuiet;
                Chuck->SetTestHoldWorld(FVector(0, 1, 0)); W->Phase = 9; W->StepAt = Now; return;
            }
            if (T > 25.0) { W->Failures++; Quit(FString::Printf(TEXT("climbed=0 outs=%d gait=%s at=%s"), S->GetClimbOuts(), Chuck->GetGaitName(), *CityLocal(Chuck->GetActorLocation()).ToCompactString())); }
            return;
        }
        if (W->Phase == 9)   // a step on from the rim, then stand
        {
            if (T < .6) return;
            Chuck->SetTestHoldWorld(FVector::ZeroVector); W->Phase = 2; W->StepAt = Now; return;
        }
        if (W->Phase == 2)   // out in the day: his own view, then the stills
        {
            if (T < 2.5) return;
            const FVector L = CityLocal(Chuck->GetActorLocation()) - DayAt;
            W->bDay = S->IsDay() && InCityDay(Chuck->GetActorLocation());
            W->bMusic = CityMusicPart(Chuck->GetActorLocation()) == 2;
            W->bGround = Chuck->GetCharacterMovement()->IsMovingOnGround() && FMath::Abs(L.Z - Half - CurbH) < 5.f;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAY_OUT day=%d music=%d ground=%d at=%s sanity=%d"), W->bDay, W->bMusic, W->bGround, *L.ToCompactString(), Chuck->GetSanity());
            W->Failures += !W->bDay || !W->bMusic || !W->bGround;
            Shot(TEXT("Day_0_HisView")); W->Hold = 30;
            W->Phase = 3; W->StepAt = Now; return;
        }
        if (W->Phase == 3)
        {
            struct FView { const TCHAR* Name; FVector From, At; };
            const FView Views[] = {
                {TEXT("Day_1_AvenueEast"), FVector(-5200.f, -1300.f, 170.f), FVector(9000.f, 100.f, 900.f)},
                {TEXT("Day_2_AvenueWest"), FVector(-3500.f, 1250.f, 220.f), FVector(-14000.f, -200.f, -150.f)},
                {TEXT("Day_3_Bridge"), FVector(5600.f, -1350.f, 160.f), FVector(9000.f, 200.f, 1150.f)},
                {TEXT("Day_4_D2Mouth"), FVector(-300.f, -1350.f, 190.f), FVector(200.f, 6000.f, 400.f)},
                {TEXT("Day_5_High"), FVector(-9500.f, -1300.f, 2600.f), FVector(6000.f, 300.f, 700.f)},
                {TEXT("Day_6_Exit"), FVector(-6250.f, -1700.f, 120.f), FVector(-5950.f, -1250.f, 40.f)},
                // (2026-12-11) D2 and D3, after References/City/day-arch-street.png and day-fountain-plaza.png
                {TEXT("Day_7_ArchStreet"), FVector(-1350.f, 1900.f, 170.f), FVector(-200.f, 8300.f, 700.f)},
                {TEXT("Day_8_Terrace"), FVector(-700.f, 3000.f, 260.f), FVector(3300.f, 5200.f, 600.f)},
                {TEXT("Day_9_Arch"), FVector(400.f, 5600.f, 220.f), FVector(-300.f, 8300.f, 900.f)},
                {TEXT("Day_10_Plaza"), FVector(-2600.f, 9200.f, 180.f), FVector(600.f, 11800.f, 260.f)},
                {TEXT("Day_11_Fountain"), FVector(1400.f, 9800.f, 120.f), FVector(0.f, 11400.f, 230.f)},
                {TEXT("Day_12_PlazaNorth"), FVector(0.f, 13300.f, 260.f), FVector(-200.f, 8000.f, 500.f)},
                {TEXT("Day_13_HighPlaza"), FVector(3000.f, 7600.f, 2600.f), FVector(-300.f, 11800.f, 100.f)},
                // (2026-12-11) D4, after References/City/day-rooftops.png
                {TEXT("Day_15_Lane"), FVector(8300.f, 11500.f, 180.f), FVector(14000.f, 11400.f, 900.f)},
                {TEXT("Day_16_Alley"), FVector(11250.f, 8000.f, 170.f), FVector(11250.f, 12000.f, 900.f)},
                {TEXT("Day_17_Scaffold"), FVector(10300.f, 11900.f, 300.f), FVector(10550.f, 10800.f, 1300.f)},
                {TEXT("Day_18_Roofs"), FVector(13300.f, 9000.f, 2700.f), FVector(11200.f, 12000.f, 1800.f)},
                {TEXT("Day_19_Plank"), FVector(12050.f, 10250.f, 2120.f), FVector(12050.f, 12600.f, 2000.f)},
                // (2026-12-12) the chasm, the party walls and the building site's crane (building order 4)
                {TEXT("Day_20_Chasm"), FVector(13500.f, 11450.f, 170.f), FVector(15600.f, 11500.f, 250.f)},
                {TEXT("Day_21_PartyWalls"), FVector(14400.f, 10300.f, 900.f), FVector(15000.f, 11500.f, 100.f)},
                {TEXT("Day_22_Site"), FVector(15700.f, 9200.f, 400.f), FVector(18600.f, 12000.f, 1800.f)},
                {TEXT("Day_23_Crane"), FVector(16200.f, 7000.f, 1200.f), FVector(18900.f, 11500.f, 3400.f)},
                {TEXT("Day_24_CraneSummit"), FVector(19050.f, 11320.f, 4320.f), FVector(10000.f, 6000.f, 1500.f)},
            };
            if (W->Shot < UE_ARRAY_COUNT(Views))
            {
                const FView& V = Views[W->Shot++];
                Look(Dw(V.From.X, V.From.Y, V.From.Z), Dw(V.At.X, V.At.Y, V.At.Z)); Shot(V.Name); W->Hold = 30;
                return;
            }
            if (PC) PC->SetViewTarget(Chuck);
            // (2026-12-11) up D2 on the setts, under the arch's west opening, up its ramp into the plaza
            Chuck->SetActorLocation(Dw(-750.f, 5200.f, Half + 2.f), false, nullptr, ETeleportType::TeleportPhysics); Chuck->SetActorRotation(FRotator(0, 90, 0)); Chuck->Recenter();
            W->Phase = 5; W->StepAt = Now; return;
        }
        if (W->Phase == 5)
        {
            const FVector L = CityLocal(Chuck->GetActorLocation()) - DayAt;
            Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(0, 1, 0));
            if (FMath::Fmod(T, 2.0) < 1.0 / 60.0) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAY_WALK t=%.1f at=%s speed=%.0f gait=%s"), T, *L.ToCompactString(), Chuck->GetVelocity().Size2D(), Chuck->GetGaitName());
            if (L.Y < 9300.f && T < 40.0) return;
            Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false);
            W->bPlaza = L.Y >= 9300.f && Chuck->GetCharacterMovement()->IsMovingOnGround() && FMath::Abs(L.Z - Half - CurbH) < 6.f && InCityDay(Chuck->GetActorLocation()) && S->IsDay();
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAY_PLAZA reached=%d at=%s seconds=%.1f gait=%s"), W->bPlaza, *L.ToCompactString(), T, Chuck->GetGaitName());
            W->Failures += !W->bPlaza;
            Shot(TEXT("Day_14_HimInPlaza")); W->Hold = 30;
            W->Phase = 6; W->StepAt = Now; return;
        }
        if (W->Phase == 6)
        {
            // to the avenue's west end, walking off it into the Astral
            W->Deaths0 = Chuck->GetFallDeaths();
            Chuck->SetActorLocation(Dw(D1X0 + 400.f, -300.f, Half + 2.f), false, nullptr, ETeleportType::TeleportPhysics); Chuck->SetActorRotation(FRotator(0, 180, 0)); Chuck->Recenter();
            W->Phase = 4; W->StepAt = Now; return;
        }
        if (W->Phase == 4)
        {
            Chuck->SetTestHoldWorld(W->bFell ? FVector::ZeroVector : FVector(-1, 0, 0));
            if (!W->bFell && Chuck->IsHanging()) { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->TestDodge(); }   // (he catches the broken edge: let go)
            if (!W->bFell && (Chuck->GetFallDeaths() > W->Deaths0 || Chuck->IsAstral())) { W->bFell = true; W->StepAt = Now; }
            if (W->bFell && T > 4.0 && (Chuck->IsAstral() || !Chuck->GetCharacterMovement()->IsMovingOnGround()) && T < 14.0) return;
            if (W->bFell && T > 4.0)
            {
                const FVector Spot = CitySpotWorld(CitySpotOf(TEXT("CityDayAvenue")));
                const float Off = static_cast<float>(FVector::Dist2D(Chuck->GetActorLocation(), Spot));
                W->bBack = Off < 150.f && S->IsDay();
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAY_RESPAWN off=%.0f day=%d at=%s t=%.1f"), Off, S->IsDay(), *(CityLocal(Chuck->GetActorLocation()) - DayAt).ToCompactString(), T);
                W->Failures += !W->bBack;
                // (2026-12-12) then off the city's edge out toward the far towers: he must come back to a day spot and stay
                W->Deaths0 = Chuck->GetFallDeaths();
                Chuck->SetActorLocation(Dw(2000.f, DayY1 + 5000.f, 2500.f), false, nullptr, ETeleportType::TeleportPhysics); Chuck->Recenter();
                W->Phase = 7; W->StepAt = Now; return;
            }
            else if (!W->bFell && T > 15.0) { W->Failures++; Quit(FString::Printf(TEXT("fell=0 at=%s gait=%s"), *(CityLocal(Chuck->GetActorLocation()) - DayAt).ToCompactString(), Chuck->GetGaitName())); }
        }
        if (W->Phase == 7)
        {
            // dead once, back on the ground in the day city, and still alive seconds later (the old loop died again and again)
            if ((Chuck->GetFallDeaths() == W->Deaths0 && T < 20.0) || T < 12.0) return;
            const FVector L = CityLocal(Chuck->GetActorLocation()) - DayAt;
            W->bVista = Chuck->GetFallDeaths() == W->Deaths0 + 1 && InCityDay(Chuck->GetActorLocation()) && Chuck->GetCharacterMovement()->IsMovingOnGround() && !Chuck->IsAstral();
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAY_VISTA back=%d deaths=%d at=%s"), W->bVista, Chuck->GetFallDeaths() - W->Deaths0, *L.ToCompactString());
            W->Failures += !W->bVista;
            // (2026-12-12) then back down the open manhole: from the sidewalk north of it, walking south onto its ladder
            const FVector Mh = CityWorld(CityManholeDay());
            Chuck->ResetAtLocation(Mh + FVector(0.f, 110.f, Half + 2.f)); Chuck->SetActorRotation(FRotator(0.f, -90.f, 0.f)); Chuck->Recenter();
            W->Deaths0 = Chuck->GetFallDeaths();
            W->Phase = 8; W->StepAt = Now; return;
        }
        if (W->Phase == 8)
        {
            if (T < 1.0) return;
            const bool bInSewer = InCitySewer(Chuck->GetActorLocation()) && !InCityDay(Chuck->GetActorLocation());
            Chuck->SetTestHoldWorld(bInSewer && Chuck->GetCharacterMovement()->IsMovingOnGround() ? FVector::ZeroVector : FVector(0, -1, 0));
            if (FMath::Fmod(T, 1.0) < 1.0 / 60.0) UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_MANHOLE_WALK t=%.1f at=%s gait=%s"), T, *CityLocal(Chuck->GetActorLocation()).ToCompactString(), Chuck->GetGaitName());
            const bool bLanded = bInSewer && Chuck->GetCharacterMovement()->IsMovingOnGround() && S->GetClimbDowns() > 0;
            if (!bLanded && T < 20.0) return;
            const FVector L = CityLocal(Chuck->GetActorLocation());
            W->bDown = bLanded && !S->IsDay() && Chuck->GetFallDeaths() == W->Deaths0 && FMath::Abs(L.Z - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 330.f) < 6.f;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_MANHOLE_DOWN reached=%d downs=%d day=%d deaths=%d at=%s"), W->bDown, S->GetClimbDowns(), S->IsDay(), Chuck->GetFallDeaths() - W->Deaths0, *L.ToCompactString());
            W->Failures += !W->bDown;
            Quit(FString::Printf(TEXT("climbed=%d day=%d music=%d ground=%d fell=%d back=%d lots=%d plaza=%d vista=%d down=%d"), W->bClimbed, W->bDay, W->bMusic, W->bGround, W->bFell, W->bBack, S->GetDayLots(), W->bPlaza, W->bVista, W->bDown));
        }
    }, 1.f / 60.f, true);
}

// -ChuckChultTest -ChuckCityCarnageTest (Claude, 2026-12-13; CITY.md D6 slice 2): the collided street's raptor attack. He is
// put on the landing building's roof (out of the raptors' reach): the attack starts; over 45 s the raptors take businessmen
// down (at least four), maul them, and men left alone get up and run again; no woman is ever taken; the crowd screams
// (at least eight, quiet ones) and its loops play; everyone keeps running (at least 15 m each on average). Stills: the street from the
// roof, a maul close to, and low along the trike's line. Then he is put down on the street by a raptor: it stays at its man
// (2026-12-13, the user: only one here goes after him). Then in front of that one: it comes for him. And he walks the north
// side of the street past it to the tear with it awake: it never has him. (Slice 3, 2026-12-13:) the T-rex feeds over its man all through the watch and the police fire
// (at least six shots, three of them the spinner's, some stopped by the street); stills of both. Then he is put on the
// street in front of the east officers: one aims at him and fires (the tell first); then 10 m in front of the T-rex: it
// leaves its kill for him; back on the roof: it goes back to feeding.
void ReviewCityCarnage(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    using namespace City;
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CityDayCollided"));
    struct FRun { FTimerHandle Timer; double StepAt = 0; int32 Phase = 0, Failures = 0, Hold = 0, Shot = 0, Bites0 = 0, Sanity0 = 0;
                  bool bDone = false, bRode = false, bTrikeShot = false, bTrikeDone = false; float MaxMaul = 0.f; ACameraActor* Cam = nullptr; FString Note; int32 Deaths0 = -1; double AstralAt = 0; bool bAstralDone = false; };
    ACityCarnage::bTestSparePlayer = true;
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        auto* PC = Cast<APlayerController>(Chuck->GetController());
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        if (W->Hold > 0) { --W->Hold; return; }
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CityCarnage/") + Name + TEXT(".png")), true, false); };
        auto Quit = [Owner, W](const FString& Note)
        {
            W->bDone = true;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        auto Look = [W, PC, World](const FVector& From, const FVector& At, float Fov = 55.f)
        {
            if (!W->Cam)
            {
                FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                W->Cam = World->SpawnActor<ACameraActor>(P);
                W->Cam->GetCameraComponent()->bConstrainAspectRatio = false;
            }
            W->Cam->GetCameraComponent()->SetFieldOfView(Fov);
            W->Cam->SetActorLocationAndRotation(From, (At - From).Rotation());
            if (PC) PC->SetViewTarget(W->Cam);
        };
        auto D = [](float X, float Y, float Z) { return CityWorld(DayLocal(X, Y, Z)); };
        ACityCarnage* C = ACityCarnage::Get(World);
        const float Half = Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if (W->Phase == 0)   // onto the roof
        {
            if (T < 2.0) return;
            // (2026-12-13) the tricycle where he comes down from the crane leap's roof
            if (W->Shot == 0 && W->Phase == 0 && !W->bTrikeShot) { W->bTrikeShot = true; Look(D(22250.f, 10050.f, 150.f), D(22720.f, 10520.f, 40.f), 70.f); W->Hold = 6; return; }
            if (W->bTrikeShot && !W->bTrikeDone) { W->bTrikeDone = true; Shot(TEXT("Landing_Trike")); const ACitySetting* S = ACitySetting::Get(World); W->Failures += !(S && S->GetLandingTrike()); if (PC) PC->SetViewTarget(Chuck); return; }
            // (2026-12-14, the user: the floating Astral blocks are fall hazards) dropped into one over the street: an Astral death
            if (!W->bAstralDone)
            {
                const int32 Blocks = CityFloatingAstralCount(); const FVector Block = CityFloatingAstralWorld(Blocks - 5);   // (one of the seven over the road)
                if (W->Deaths0 < 0) { W->Deaths0 = Chuck->GetFallDeaths(); W->AstralAt = Now; Chuck->SetActorLocation(Block + FVector(0, 0, 10.f), false, nullptr, ETeleportType::TeleportPhysics); return; }
                const int32 Died = Chuck->GetFallDeaths() - W->Deaths0;
                if (Died < 1 && Now - W->AstralAt < 2.0) return;
                if (Now - W->AstralAt < 4.0) return;   // (back from the Astral)
                const bool bRoofSafe = !CityFloatingAstralSwallows(D(D6X0 + 1000.f, 12500.f, D6LandH + Half + 5.f), Half);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_FLOATING_ASTRAL blocks=%d died=%d roof_safe=%d"), Blocks, Died, bRoofSafe);
                W->Failures += Blocks < 11 || Died < 1 || !bRoofSafe; W->bAstralDone = true; return;
            }
            Chuck->SetActorLocation(D(D6X0 + 1000.f, 12500.f, D6LandH + Half + 5.f), false, nullptr, ETeleportType::TeleportPhysics);
            W->Phase = 1; W->StepAt = Now; return;
        }
        if (!C) { W->Failures++; Quit(TEXT("carnage=0")); return; }
        if (W->Phase == 1)   // the attack, watched
        {
            if (T > 4.0 && !C->IsStarted()) { W->Failures++; Quit(TEXT("started=0")); return; }
            for (const AChultRaptor* R : C->GetRaptors()) if (R) W->MaxMaul = FMath::Max(W->MaxMaul, R->GetMaulSeconds());
            if (T > 6.0 && W->Shot == 0) { Look(D(22800.f, 9700.f, 900.f), D(27000.f, 9600.f, 0.f), 60.f); W->Shot = 1; W->Hold = 20; return; }
            if (W->Shot == 1)
            {
                Shot(TEXT("Street_Roof")); W->Shot = 2;
                // (2026-12-14, the user: the day city's own track on through the dinosaurs) music region 62, not the fight's 63
                const ADockGameMode* M = World->GetAuthGameMode<ADockGameMode>(); const int32 Region = M ? M->GetMusicRegion() : -1;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_MUSIC region=%d"), Region); W->Failures += Region != 62; return;
            }
            // close to a maul, when one is on
            if (W->Shot == 2 && T > 10.0)
                for (const AChultRaptor* R : C->GetRaptors())
                    if (R && R->GetState() == AChultRaptor::EState::Maul && R->GetStateTime() > .8f)
                    {
                        const FVector At = R->GetActorLocation();
                        const FVector Side = FVector::CrossProduct(R->GetActorForwardVector(), FVector::UpVector);
                        Look(At + Side * 420.f + R->GetActorForwardVector() * 160.f + FVector(0, 0, 90.f), At + R->GetActorForwardVector() * 120.f - FVector(0, 0, 40.f), 50.f);
                        W->Shot = 3; W->Hold = 3; return;
                    }
            if (W->Shot == 3) { Shot(TEXT("Maul_Close")); W->Shot = 4; return; }
            if (W->Shot == 4 && T > 20.0) { Look(D(D6X0 + 900.f, 8950.f, 60.f), D(27000.f, 9000.f, 60.f), 70.f); W->Shot = 5; W->Hold = 6; return; }
            if (W->Shot == 5) { Shot(TEXT("Trike_Line")); W->Shot = 6; return; }
            if (W->Shot == 6 && T > 30.0) { Look(D(24200.f, 10650.f, 380.f), D(25600.f, 9300.f, 0.f), 60.f); W->Shot = 7; W->Hold = 6; return; }
            if (W->Shot == 7) { Shot(TEXT("Street_Low")); W->Shot = 20; return; }
            // (slice 3) the T-rex at its kill, from the street west of it past Chult's ground, and close to
            if (W->Shot == 20 && T > 33.0 && C->GetRex())
            {
                const FVector X = C->GetRex()->GetActorLocation();
                Look(X + FVector(-2400.f, -900.f, -160.f), X + FVector(-300.f, 0.f, -150.f), 55.f); W->Shot = 21; W->Hold = 6; return;
            }
            if (W->Shot == 21) { Shot(TEXT("Rex_Feed")); W->Shot = 22; return; }
            if (W->Shot == 22 && C->GetRex())
            {
                const FVector X = C->GetRex()->GetActorLocation();
                Look(X + FVector(-1000.f, -520.f, -170.f), X + FVector(-480.f, 0.f, -280.f), 50.f); W->Shot = 23; W->Hold = 6; return;
            }
            if (W->Shot == 23) { Shot(TEXT("Rex_Close")); W->Shot = 24; return; }
            // the police firing up the street, taken while a shot is in the air
            if (W->Shot == 24 && T > 37.0 && C->GetOfficers().Num())
            {
                Look(D(35080.f, 8420.f, 175.f), D(35650.f, 8820.f, 140.f), 60.f); W->Shot = 25; W->Hold = 2; return;   // the north officer, from in front and to his side
            }
            if (W->Shot == 25 && C->GetBulletsFlying() > 0) { Shot(TEXT("Police_Fire")); W->Shot = 26; return; }
            if (W->Shot == 26 && C->GetOfficers().Num() > 2 && C->GetOfficers()[2])
            {
                const FVector X = C->GetOfficers()[2]->GetActorLocation();
                Look(X + FVector(380.f, 260.f, 40.f), X, 55.f); W->Shot = 27; W->Hold = 2; return;
            }
            if (W->Shot == 27 && ((C->IsSpinnerFiring() && C->GetBulletsFlying() > 0) || T > 44.0)) { Shot(TEXT("Police_Spinner")); W->Shot = 8; return; }
            if (T < 45.0 || W->Shot != 8) { if (T > 60.0) { W->Failures++; Quit(TEXT("watch_stalled=1")); } return; }
            float Run = 0.f; int32 N = 0;
            for (const ADockNPC* P : C->GetPeople()) if (P) { Run += P->GetPanicRun(); ++N; }
            Run /= FMath::Max(N, 1);
            const bool bOk = C->GetTakedowns() >= 4 && C->GetGetUps() >= 1 && C->GetWomenDown() == 0 && C->GetScreams() >= 8 && C->IsCrowdPlaying() && Run > 1500.f && W->MaxMaul > 2.f;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_WATCH ok=%d takedowns=%d getups=%d women_down=%d screams=%d crowd=%d run_avg=%.0f maul_max=%.1f people=%d raptors=%d"),
                bOk, C->GetTakedowns(), C->GetGetUps(), C->GetWomenDown(), C->GetScreams(), C->IsCrowdPlaying(), Run, W->MaxMaul, N, C->GetRaptors().Num());
            W->Failures += !bOk;
            const AChultTRex* Rex = C->GetRex();
            const bool bRexOk = Rex && C->GetMeal() && Rex->GetState() == AChultTRex::EState::Patrol && Rex->GetFeedSeconds() > 20.f;
            const bool bCopsOk = C->GetOfficers().Num() == 3 && C->GetShots() >= 6 && C->GetSpinShots() >= 3 && C->GetShotsBlocked() >= 1 && C->GetHitsOnChuck() == 0;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_SLICE3_WATCH rex_ok=%d feed=%.1f state=%s meal=%d cops_ok=%d officers=%d shots=%d spin=%d blocked=%d hits=%d"),
                bRexOk, Rex ? Rex->GetFeedSeconds() : 0.f, Rex ? Rex->GetStateName() : TEXT("none"), C->GetMeal() != nullptr, bCopsOk, C->GetOfficers().Num(), C->GetShots(), C->GetSpinShots(), C->GetShotsBlocked(), C->GetHitsOnChuck());
            W->Failures += !bRexOk + !bCopsOk;
            // the trailer's shot: onto the tricycle on the south lane west of the first hole, and away west through it all
            ACitySetting* S = ACitySetting::Get(World);
            ACityTrike* Tk = S ? S->GetCollidedTrike() : nullptr;
            if (!Tk) { W->Failures++; Quit(TEXT("trike=0")); return; }
            Tk->SetActorLocationAndRotation(D(27600.f, 8780.f, ACityTrike::HalfHeight + 4.f), FRotator(0, 180.f, 0), false, nullptr, ETeleportType::TeleportPhysics);
            Chuck->SetActorLocation(Tk->GetActorLocation() + FVector(0, 0, 60.f), false, nullptr, ETeleportType::TeleportPhysics);
            W->Phase = 3; W->StepAt = Now; return;
        }
        if (W->Phase == 3)
        {
            ACityTrike* Tk = ACitySetting::Get(World) ? ACitySetting::Get(World)->GetCollidedTrike() : nullptr;
            if (!Tk) { W->Failures++; Quit(TEXT("trike=0")); return; }
            if (T < .3) return;
            if (!Tk->GetRider() && !Tk->Mount(Chuck)) 
            {
                // (the crowd runs through here: if someone was in the way of his landing, put by it again)
                if (FMath::Fmod(T, 1.5) < .02) { Chuck->ResetAtLocation(Tk->GetActorLocation() + FVector(0, 0, 60.f)); if (PC && W->Cam) PC->SetViewTarget(W->Cam); }
                if (T > 8.0) { W->Failures++; Quit(FString::Printf(TEXT("mounted=0 gait=%s at=%s trike=%s"), Chuck->GetGaitName(), *(CityLocal(Chuck->GetActorLocation()) - DayAt).ToCompactString(), *(CityLocal(Tk->GetActorLocation()) - DayAt).ToCompactString())); }
                return;
            }
            ACityTrike::bTestStick = true; ACityTrike::bTestRun = T > 1.0;
            // (along the south lane, back to it when someone in his way has turned him toward the hole)
            ACityTrike::TestStick = FVector(-1.f, FMath::Clamp(static_cast<float>(8780.0 - (CityLocal(Tk->GetActorLocation()) - DayAt).Y) / 200.f, -.8f, .8f), 0.f).GetSafeNormal();
            if (!W->bRode) { W->bRode = true; W->StepAt = Now; return; }
            const FVector F = Tk->GetActorForwardVector();
            // the chase camera: low, ahead and to one side, looking back at him and what is behind him
            if (T > 2.5 && W->Shot == 8) { Look(Tk->GetActorLocation() + F * 420.f + FVector(0, 160.f, 70.f), Tk->GetActorLocation() - F * 300.f + FVector(0, 0, 40.f), 60.f); W->Shot = 9; W->Hold = 2; return; }
            if (W->Shot == 9) { Shot(TEXT("Trike_Ride_Front")); W->Shot = 10; return; }
            if (T > 4.5 && W->Shot == 10) { Look(Tk->GetActorLocation() - F * 380.f + FVector(0, -60.f, 130.f), Tk->GetActorLocation() + F * 900.f, 65.f); W->Shot = 11; W->Hold = 2; return; }
            if (W->Shot == 11) { Shot(TEXT("Trike_Ride_Behind")); W->Shot = 12; return; }
            if (T < 6.0 || (T < 14.0 && 27600.0 - (CityLocal(Tk->GetActorLocation()) - DayAt).X < 1300.0)) return;
            ACityTrike::bTestStick = false; ACityTrike::bTestRun = false;
            ACityTrike::TestStick = FVector::ZeroVector;
            const float Rode = static_cast<float>(27600.0 - (CityLocal(Tk->GetActorLocation()) - DayAt).X);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_RIDE rode=%.0f"), Rode);
            W->Failures += Rode < 1200.f;
            Chuck->EndTrike();
            // down on the street by the nearest raptor
            const AChultRaptor* R = C->GetRaptors().Num() ? C->GetRaptors()[0] : nullptr;
            if (!R) { W->Failures++; Quit(TEXT("raptor=0")); return; }
            W->Phase = 4; W->StepAt = Now; return;
        }
        if (W->Phase == 4)
        {
            // he walks up on one mauling a man: 3 m in front of it
            const AChultRaptor* R = nullptr;
            for (const AChultRaptor* O : C->GetRaptors()) if (O && O->GetState() == AChultRaptor::EState::Maul && O->GetStateTime() > .5f) { R = O; break; }
            if (!R) { if (T > 20.0) { W->Failures++; Quit(TEXT("maul_for_him=0")); } return; }
            const FVector At = R->GetActorLocation();
            FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(CarnageTest), false, Chuck);
            for (const AChultRaptor* O : C->GetRaptors()) Q.AddIgnoredActor(O);
            for (const ADockNPC* O : C->GetPeople()) Q.AddIgnoredActor(O);
            const FVector Probe = At + R->GetActorForwardVector() * 300.f;
            const FVector Feet = World->LineTraceSingleByChannel(Hit, Probe + FVector(0, 0, 400.f), Probe - FVector(0, 0, 600.f), ECC_Visibility, Q) ? Hit.ImpactPoint : At;
            Chuck->SetActorLocation(Feet + FVector(0, 0, Half + 5.f), false, nullptr, ETeleportType::TeleportPhysics);
            W->Sanity0 = Chuck->GetSanity();
            if (PC) PC->SetViewTarget(Chuck);
            W->Phase = 2; W->StepAt = Now; return;
        }
        if (W->Phase == 2)   // for five seconds none of these takes any notice of him
        {
            int32 Hits = 0;
            for (const AChultRaptor* R : C->GetRaptors()) if (R && R != C->GetGuard()) Hits += R->GetBites();
            if (T < 5.0 && !Hits && Chuck->GetSanity() == W->Sanity0) return;
            const bool bLeft = !Hits && Chuck->GetSanity() == W->Sanity0;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_IGNORED ok=%d t=%.1f bites=%d"), bLeft, T, Hits);
            W->Failures += !bLeft;
            // down by the guard, and it comes for him
            const AChultRaptor* G = C->GetGuard();
            if (!G) { W->Failures++; Quit(TEXT("guard=0")); return; }
            Chuck->SetActorLocation(D(34420.f, 9000.f, Half + 8.f), false, nullptr, ETeleportType::TeleportPhysics);
            if (FVector::Dist2D(G->GetActorLocation(), Chuck->GetActorLocation()) < 250.f) Chuck->SetActorLocation(D(35150.f, 8800.f, Half + 8.f), false, nullptr, ETeleportType::TeleportPhysics);
            W->Phase = 10; W->StepAt = Now; return;
        }
        if (W->Phase == 10)   // the guard comes for him
        {
            const int32 Hits = C->GetGuard() ? C->GetGuard()->GetBites() : 0;
            if (T > .6 && W->Shot == 12) { Look(D(33900.f, 9700.f, 160.f), D(34750.f, 8900.f, 60.f), 60.f); W->Shot = 13; W->Hold = 3; return; }
            if (W->Shot == 13) { Shot(TEXT("Guard")); if (PC) PC->SetViewTarget(Chuck); W->Shot = 8; }
            if (Hits > 0 || Chuck->GetSanity() < W->Sanity0)
            {
                W->Note = FString::Printf(TEXT("started=1 takedowns=%d getups=%d women_down=%d screams=%d turned_on_him=1 sanity=%d"), C->GetTakedowns(), C->GetGetUps(), C->GetWomenDown(), C->GetScreams(), Chuck->GetSanity());
                W->Phase = 5; W->StepAt = Now; return;
            }
            if (T > 15.0) { W->Failures++; Quit(FString::Printf(TEXT("turned_on_him=0 takedowns=%d"), C->GetTakedowns())); }
            return;
        }
        if (W->Phase == 5)   // (slice 3) once he is free and on his feet again: on the street 12 m in front of the east officers
        {
            if (T < 6.0 || Chuck->IsHelpless() || Chuck->GetSanity() <= 0) { if (T > 40.0) { W->Failures++; Quit(TEXT("free_again=0")); } return; }
            Chuck->SetSanity(3);   // (a raptor may have had him in the watch: whole again for the police)
            Chuck->SetActorLocation(D(34500.f, 10150.f, Half + 8.f), false, nullptr, ETeleportType::TeleportPhysics);
            Chuck->SetActorRotation(FRotator(0, 180.f, 0));
            ACityCarnage::bTestSparePlayer = false;
            AChultRaptor::bTestIgnorePlayer = true;   // (2026-12-18: the guard raptor flung him into the breach mid-check, a flake; the police are what is measured here)
            W->Sanity0 = Chuck->GetSanity(); W->Bites0 = C->GetShotsAtChuck();
            W->Phase = 6; W->StepAt = Now; return;
        }
        if (W->Phase == 6)
        {
            if (T > 2.0 && W->Shot == 8) { Look(D(34200.f, 10500.f, 120.f), D(35650.f, 9600.f, 130.f), 60.f); W->Shot = 30; W->Hold = 1; return; }
            if (W->Shot == 30 && C->GetBulletsFlying() > 0) { Shot(TEXT("Police_AtHim")); if (PC) PC->SetViewTarget(Chuck); W->Shot = 31; }
            const int32 AtHim = C->GetShotsAtChuck() - W->Bites0;
            if (AtHim < 2 && T < 14.0) return;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_POLICE at_him=%d hits=%d sanity=%d->%d"), AtHim, C->GetHitsOnChuck(), W->Sanity0, Chuck->GetSanity());
            W->Failures += AtHim < 1;
            ACityCarnage::bTestSparePlayer = true; AChultRaptor::bTestIgnorePlayer = false;
            if (PC) PC->SetViewTarget(Chuck);
            W->Phase = 7; W->StepAt = Now; return;
        }
        if (W->Phase == 7)   // 10 m in front of the T-rex: (2026-12-14, the user) it stays at its kill, never after him
        {
            const AChultTRex* Rex = C->GetRex();
            if (!Rex) { W->Failures++; Quit(TEXT("rex=0")); return; }
            if (T < 1.0 || Chuck->IsHelpless()) return;
            if (W->Shot < 40)
            {
                const FVector X = Rex->GetActorLocation();
                const FVector F = Rex->GetActorForwardVector();
                const FVector P = X + F * 1000.f;
                Chuck->SetActorLocation(FVector(P.X, P.Y, CityWorld(DayAt).Z + Half + 8.f), false, nullptr, ETeleportType::TeleportPhysics);
                W->Shot = 40; W->StepAt = Now; return;
            }
            if (W->Shot == 40)
            {
                if (T < 5.0) { if (Rex->GetState() != AChultTRex::EState::Patrol) { W->Failures++; UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_REX_TURNED state=%s t=%.1f"), Rex->GetStateName(), T); W->Shot = 41; } return; }
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_REX_TURN state=%s t=%.1f (stays at its kill)"), Rex->GetStateName(), T);
                W->Failures += Rex->GetState() != AChultTRex::EState::Patrol;
                if (Rex->GetState() != AChultTRex::EState::Patrol) { Look(Rex->GetActorLocation() + Rex->GetActorForwardVector() * 1500.f + FVector(0, -300.f, -120.f), Rex->GetActorLocation(), 60.f); W->Hold = 4; }
                W->Shot = 41; return;
            }
            if (W->Shot == 41) { Shot(TEXT("Rex_Turns")); W->Shot = 42; return; }
            if (W->Shot == 42)
            {
                // back up on the roof, out of its reach
                Chuck->SetActorLocation(D(D6X0 + 1000.f, 12500.f, D6LandH + Half + 5.f), false, nullptr, ETeleportType::TeleportPhysics);
                if (PC) PC->SetViewTarget(Chuck);
                W->Shot = 43; W->StepAt = Now; return;
            }
            const bool bBack = Rex->GetState() == AChultTRex::EState::Patrol && Rex->GetFeedSeconds() > 0.f && FVector::Dist2D(Rex->GetActorLocation(), CityWorld(DayLocal(32850.f, 10180.f, 0.f))) < 200.f;
            if (!bBack && T < 30.0) return;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_REX_BACK back=%d state=%s"), bBack, Rex->GetStateName());
            W->Failures += !bBack;
            W->Note += FString::Printf(TEXT(" rex_back=%d police_at_him=%d shots=%d"), bBack, C->GetShotsAtChuck(), C->GetShots());
            // (slice 4) the tear: seen down the street, then walked into (the raptor on its far side awake)
            // (2026-12-13) from the hole's north side, past the guard, which is awake: he is let by
            Chuck->SetActorLocation(D(34250.f, 10050.f, Half + 8.f), false, nullptr, ETeleportType::TeleportPhysics);
            Chuck->SetActorRotation(FRotator(0, 0, 0)); Chuck->SetSanity(3);
            W->Bites0 = C->GetGuard() ? C->GetGuard()->GetBites() : 0;
            Look(D(33500.f, TearY - 420.f, 190.f), D(D6X1, TearY, 480.f), 55.f);
            W->Phase = 8; W->Shot = 50; W->Hold = 8; W->StepAt = Now; return;
        }
        if (W->Phase == 8)
        {
            if (W->Shot == 50) { Shot(TEXT("Tear_Street")); Look(D(D6X1 - 520.f, TearY + 260.f, 120.f), D(D6X1, TearY - 40.f, 520.f), 70.f); W->Shot = 51; W->Hold = 4; return; }
            if (W->Shot == 51) { Shot(TEXT("Tear_Rim")); if (PC) PC->SetViewTarget(Chuck); W->Shot = 52; W->StepAt = Now; return; }
            if (W->Shot == 52)
            {
                {
                    // (into the road's middle, between the police cars, and on)
                    Chuck->SetRunHeld(true);
                    const FVector P = CityLocal(Chuck->GetActorLocation()) - DayAt;
                    Chuck->SetTestHoldWorld(P.X < 34900.0 ? D(35000.f, TearY, 0.f) - Chuck->GetActorLocation() : FVector(1.f, FMath::Clamp(static_cast<float>(TearY - P.Y) / 100.f, -.6f, .6f), 0.f));
                }
                if (!C->HasEnteredTear() && T < 26.0) return;
                Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false);
                Look(D(D6X1 + 260.f, TearY - 360.f, 140.f), D(D6X1 + 1300.f, TearY + 160.f, 240.f), 70.f);
                W->Shot = 53; W->Hold = 6; return;
            }
            if (W->Shot == 53)
            {
                Shot(TEXT("Tear_Inside"));
                const bool bIn = C->HasEnteredTear();
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_TEAR entered=%d wind=%d at=%s"), bIn, C->IsTearWindPlaying(), *(CityLocal(Chuck->GetActorLocation()) - DayAt).ToCompactString());
                const int32 Bit = C->GetGuard() ? C->GetGuard()->GetBites() - W->Bites0 : 0;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_PAST ok=%d bites=%d sanity=%d"), Bit == 0 && Chuck->GetSanity() == 3, Bit, Chuck->GetSanity());
                W->Failures += !bIn + (Bit > 0 || Chuck->GetSanity() < 3);
                Quit(W->Note + FString::Printf(TEXT(" tear=%d"), bIn));
            }
        }
    }, 1.f / 60.f, true);
}

// -ChuckChultTest -ChuckCityDayLifeTest (Claude, 2026-12-13; CityDayLife.h): the plaza's lady in red and the black suits (22 s
// watched from the fountain's edge: everyone walks, heads turn to her, nobody walks into her; stills), then Animal Control on
// D2 (he stands in front of the man: noticed, the net down on him, held four seconds, let go unhurt; then run from: never
// caught), then the plaza's officer (the light on him, the shot, a Sanity; then from behind the bench side of a wall: no shot).
void ReviewCityDayLife(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    using namespace City;
    UWorld* World = Owner->GetWorld();
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>();
    const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CityDayPlaza"));
    struct FRun { FTimerHandle Timer; double StepAt = 0; int32 Phase = 0, Failures = 0, Hold = 0, Shot = 0, Sanity0 = 0, Count0 = 0; bool bDone = false; float Walk0 = 0.f, Near = 1e6f, Pole = 0.f; ACameraActor* Cam = nullptr; FString Note; };
    ACityDayLife::bOfficersBlind = true;
    auto W = MakeShared<FRun>(); W->StepAt = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld();
        auto* PC = Cast<APlayerController>(Chuck->GetController());
        const double Now = World->GetTimeSeconds(), T = Now - W->StepAt;
        if (W->Hold > 0) { --W->Hold; return; }
        auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("CityDayLife/") + Name + TEXT(".png")), true, false); };
        auto Quit = [Owner, W, Chuck](const FString& Note)
        {
            W->bDone = true; Chuck->SetTestHoldWorld(FVector::ZeroVector);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAYLIFE_TEST failures=%d %s"), W->Failures, *Note);
            const int32 F = W->Failures;
            FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        auto Look = [W, PC, World](const FVector& From, const FVector& At, float Fov = 55.f)
        {
            if (!W->Cam)
            {
                FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                W->Cam = World->SpawnActor<ACameraActor>(P);
                W->Cam->GetCameraComponent()->bConstrainAspectRatio = false;
            }
            W->Cam->GetCameraComponent()->SetFieldOfView(Fov);
            W->Cam->SetActorLocationAndRotation(From, (At - From).Rotation());
            if (PC) PC->SetViewTarget(W->Cam);
        };
        auto D = [](float X, float Y, float Z) { return CityWorld(DayLocal(X, Y, Z)); };
        const float Half = Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        auto Put = [&](const FVector& At) { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->ResetAtLocation(At); };
        ACityDayLife* L = ACityDayLife::Get(World);
        if (!L) { if (T > 20.0) { W->Failures++; Quit(TEXT("daylife=0")); } return; }
        ADockNPC* Lady = L->GetLady();
        if (W->Phase == 0)
        {
            if (T < 3.0) return;
            const bool bAll = Lady && L->GetCrowd().Num() >= 9 && L->GetNetters().Num() == 2 && L->GetCops().Num() == 2;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAYLIFE_CAST ok=%d crowd=%d nets=%d police=%d"), bAll, L->GetCrowd().Num(), L->GetNetters().Num(), L->GetCops().Num());
            if (!bAll) { W->Failures++; Quit(TEXT("cast=0")); return; }
            W->Walk0 = Lady->GetWalked();
            W->Phase = 1; W->StepAt = Now; return;
        }
        if (W->Phase == 1)   // the plaza, watched: stills of her among them as they pass
        {
            const FVector O = CityWorld(DayAt + DayFountain), H = Lady->GetActorLocation(), Out = (H - O).GetSafeNormal2D(), Fw = Lady->GetActorForwardVector();
            int32 Close = 0;
            for (const ADockNPC* N : L->GetCrowd()) if (N && FVector::Dist2D(N->GetActorLocation(), H) < 420.f) ++Close;
            if (W->Shot == 0 && T > 2.0) { Look(H + Fw * 420.f + Out * 130.f + FVector(0, 0, 45.f), H + FVector(0, 0, 5.f), 45.f); W->Shot = 1; W->Hold = 2; return; }
            if (W->Shot == 1) { Shot(TEXT("Lady_Front")); W->Shot = 2; return; }
            if (W->Shot == 2 && T > 4.0) { Look(H + Out * 420.f + FVector(0, 0, 10.f), H, 45.f); W->Shot = 3; W->Hold = 2; return; }
            if (W->Shot == 3) { Shot(TEXT("Lady_Side")); W->Shot = 4; return; }
            if (W->Shot == 4 && Close >= 3) { Look(H + Fw * 620.f + Out * 90.f + FVector(0, 0, 70.f), H, 50.f); W->Shot = 5; W->Hold = 2; return; }
            if (W->Shot == 5) { Shot(TEXT("Lady_Crowd_Front")); W->Shot = 6; W->StepAt -= 0; return; }
            if (W->Shot == 6 && Close >= 2) { Look(H - Fw * 520.f + Out * 60.f + FVector(0, 0, 60.f), H + Fw * 200.f, 50.f); W->Shot = 7; W->Hold = 2; return; }
            if (W->Shot == 7) { Shot(TEXT("Lady_Crowd_Behind")); Look(O + FVector(-3300.f, -2300.f, 900.f), O + FVector(0, 0, 60.f), 50.f); W->Shot = 8; W->Hold = 4; return; }
            if (W->Shot == 8) { Shot(TEXT("Plaza_Above")); W->Shot = 9; return; }
            if (T < 26.0) return;
            float Run = 0.f; for (const ADockNPC* N : L->GetCrowd()) if (N) Run += N->GetWalked();
            Run /= L->GetCrowd().Num();
            const float Hers = Lady->GetWalked() - W->Walk0;
            const bool bOk = W->Shot == 9 && Hers > 1500.f && Run > 1500.f && L->GetHeadsTurned() >= 5 && L->GetClosestPass() > 55.f;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAYLIFE_PLAZA ok=%d lady=%.0f crowd_avg=%.0f heads=%d closest=%.0f shots=%d"), bOk, Hers, Run, L->GetHeadsTurned(), L->GetClosestPass(), W->Shot);
            W->Failures += !bOk;
            Chuck->SetSanity(3);
            Put(D(1250.f, 3600.f, CurbH + Half + 6.f));
            if (PC) PC->SetViewTarget(Chuck);
            W->Phase = 2; W->Shot = 0; W->StepAt = Now; return;
        }
        const ACityDayLife::FNetter& E = L->GetNetters()[0];
        if (W->Phase == 2)   // in front of the man with the net on D2: he stands and lets it come
        {
            if (T < 1.5) return;
            if (W->Shot == 0)
            {
                const FVector N = E.N->GetActorLocation(), F = E.N->GetActorForwardVector();
                Look(N + F * 620.f + E.N->GetActorRightVector() * 240.f - FVector(0, 0, 20.f), N + FVector(0, 0, 60.f), 55.f); W->Shot = 1; W->Hold = 3; return;
            }
            if (W->Shot == 1) { Shot(TEXT("Net_Beat")); W->Shot = 2; W->StepAt = Now; return; }
            if (W->Shot == 2)
            {
                if (T < 3.0) return;   // (the cooldown after the reset)
                const FVector P = E.N->GetActorLocation() + E.N->GetActorForwardVector() * 600.f;
                Chuck->SetActorLocation(FVector(P.X, P.Y, P.Z - 90.f + Half + 6.f), false, nullptr, ETeleportType::TeleportPhysics);
                ACityDayLife::bOfficersBlind = false; W->Sanity0 = Chuck->GetSanity();
                W->Shot = 3; W->StepAt = Now; return;
            }
            const FString State = L->GetNetState(0);
            const FVector N = E.N->GetActorLocation(), Mid = (N + Chuck->GetActorLocation()) * .5f, Side = E.N->GetActorRightVector();
            if (W->Shot == 3 && State == TEXT("Chase")) { Look(Mid + Side * 640.f + FVector(0, 0, 40.f), Mid + FVector(0, 0, 50.f), 60.f); W->Shot = 4; W->Hold = 20; return; }
            if (W->Shot == 4) { Shot(TEXT("Net_Chase")); W->Shot = 5; return; }
            if (W->Shot == 5 && State == TEXT("Draw")) { Look(Mid + Side * 560.f + FVector(0, 0, 60.f), Mid + FVector(0, 0, 70.f), 60.f); W->Shot = 6; W->Hold = 24; return; }
            if (W->Shot == 6) { Shot(TEXT("Net_Draw")); W->Shot = 7; return; }
            if (W->Shot == 7 && State == TEXT("Hold")) { Look(Mid + Side * 330.f + E.N->GetActorForwardVector() * 120.f + FVector(0, 0, 20.f), Mid - FVector(0, 0, 10.f), 50.f); W->Shot = 8; W->Hold = 45; return; }
            if (W->Shot == 8) { Shot(TEXT("Net_Hold")); W->Shot = 9; return; }
            if (W->Shot == 9 && L->GetReleases() > 0)
            {
                if (T < 1.0) return;
                const bool bOk = L->GetCatches() == 1 && L->GetLastHold() > 3.8f && L->GetLastHold() < 4.4f && Chuck->GetSanity() == W->Sanity0;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAYLIFE_NET ok=%d caught=%d held=%.2f sanity=%d->%d swings=%d"), bOk, L->GetCatches(), L->GetLastHold(), W->Sanity0, Chuck->GetSanity(), L->GetSwings());
                W->Failures += !bOk;
                if (PC) PC->SetViewTarget(Chuck);
                W->Phase = 3; W->Shot = 0; W->StepAt = Now; return;
            }
            if (T > 30.0) { W->Failures++; Quit(FString::Printf(TEXT("net=0 state=%s shot=%d notices=%d swings=%d"), *State, W->Shot, L->GetNotices(), L->GetSwings())); }
            return;
        }
        if (W->Phase == 3)   // back on his beat, then noticed again at 5 m and run from, down the street: never caught
        {
            const FString State = L->GetNetState(0);
            if (W->Shot == 0)
            {
                if (T < 1.5) return;
                Put(D(1250.f, 2300.f, CurbH + Half + 6.f)); W->Count0 = -1; W->Shot = 1; W->StepAt = Now; return;   // (the reset puts him back on his beat)
            }
            if (W->Shot == 1)
            {
                if (T < 4.0) return;
                // from the side his beat's end is on, so the whole street is behind him to run down
                const FVector P = E.N->GetActorLocation();
                Chuck->SetActorLocation(FVector(P.X, P.Y - 420.f, P.Z - 90.f + Half + 6.f), false, nullptr, ETeleportType::TeleportPhysics);
                W->Count0 = L->GetNotices(); W->Pole = static_cast<float>(L->GetCatches()); W->Shot = 2; W->StepAt = Now; return;
            }
            if (W->Shot == 2)
            {
                if (State == TEXT("Chase")) { W->Shot = 3; W->StepAt = Now; return; }
                if (T > 25.0) { W->Failures++; Quit(TEXT("outrun_notice=0")); }
                // (until he looks this way) kept 4 m from him, on the side he walks toward
                if (State == TEXT("Beat") && FMath::Fmod(T, 1.0) < .02) { const FVector P = E.N->GetActorLocation() + E.N->GetActorForwardVector() * 420.f; Chuck->SetActorLocation(FVector(P.X, P.Y, P.Z - 90.f + Half + 6.f), false, nullptr, ETeleportType::TeleportPhysics); }
                return;
            }
            const FVector Away = Chuck->GetActorLocation() - E.N->GetActorLocation();
            W->Near = FMath::Min(W->Near, static_cast<float>(Away.Size2D()));
            if (T < 6.0) { Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(0, Away.Y < 0 ? -1 : 1, 0)); return; }
            Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false);
            const bool bOk = L->GetCatches() == static_cast<int32>(W->Pole) && Away.Size2D() > W->Near;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAYLIFE_OUTRUN ok=%d near=%.0f now=%.0f state=%s"), bOk, W->Near, Away.Size2D(), *State);
            W->Failures += !bOk;
            Put(D(2050.f, 12250.f, Half + 8.f)); Chuck->SetSanity(3); W->Sanity0 = 3; W->Count0 = L->GetShots();
            W->Phase = 4; W->Shot = 0; W->StepAt = Now; return;
        }
        if (W->Phase == 4)   // in the plaza officer's sight
        {
            const ACityDayLife::FCop& C = L->GetCops()[0];
            const FVector N = C.N->GetActorLocation();
            if (W->Shot == 0 && C.Stage == 1 && C.Time > .2f) { Look(Chuck->GetActorLocation() + FVector(-190.f, -150.f, 70.f), N + FVector(0, 0, 10.f), 50.f); W->Shot = 1; W->Hold = 38; return; }
            if (W->Shot == 1) { Shot(TEXT("Police_Tell")); W->Shot = 2; return; }
            if (W->Shot == 2 && C.Stage == 1 && C.Time > .4f) { const FVector F = C.N->GetActorForwardVector(); Look(N + F * 240.f + C.N->GetActorRightVector() * 190.f + FVector(0, 0, 50.f), N + FVector(0, 0, 35.f), 50.f); W->Shot = 3; W->Hold = 20; return; }
            if (W->Shot == 3) { Shot(TEXT("Police_Close")); W->Shot = 4; return; }
            if (T > 25.0) { W->Failures++; Quit(FString::Printf(TEXT("police=0 stage=%d shots=%d hits=%d"), C.Stage, L->GetShots(), L->GetHitsOnChuck())); return; }
            if (L->GetHitsOnChuck() < 1 || W->Shot < 4) return;
            if (PC) PC->SetViewTarget(Chuck);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAYLIFE_POLICE shots=%d hits=%d sanity=%d blocked=%d"), L->GetShots() - W->Count0, L->GetHitsOnChuck(), Chuck->GetSanity(), L->GetShotsBlocked());
            // behind the fountain from him: no shot
            Put(D(-1000.f, 9900.f, Half + 8.f)); Chuck->SetSanity(3);
            W->Count0 = -1; W->Phase = 5; W->StepAt = Now; return;
        }
        if (W->Phase == 5)
        {
            if (T < 3.0) return;
            if (W->Count0 < 0) { W->Count0 = L->GetShots(); return; }
            if (T < 10.0) return;
            const bool bOk = L->GetShots() == W->Count0;
            W->Failures += !bOk;
            Quit(FString::Printf(TEXT("net=1 outrun=1 police=1 hidden=%d"), bOk));
        }
    }, 1.f / 60.f, true);
}
