// -ChuckChultTest -ChuckCabinTest (Claude, 2026-12-13; docs/regions/CABIN.md): walks in from the city's torn end through the old
// fir, then on his own feet up the trail from the fir's foot past the craft (2026-12-15), through the front door, round the room and the kitchen, out at the back and down to
// the fire; each menu spot stands him on the ground and is its own respawn; a fall off the Astral's side brings him back.
#include "CabinSetting.h"
#include "CabinKit.h"
#include "CabinEntityLines.h"
#include "CabinAwakening.h"
#include "DockNPC.h"
#include "ChuckCharacter.h"
#include "CitySetting.h"
#include "DockGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "DesertSetting.h"

void ReviewCabin(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    UWorld* World = Owner->GetWorld(); auto* PC = Cast<APlayerController>(Chuck->GetController()); if (PC) PC->ConsoleCommand(TEXT("t.MaxFPS 60"));
    ADockGameMode* Mode = World->GetAuthGameMode<ADockGameMode>(); const bool bStarted = Mode && Mode->StartFromMenu(TEXT("CityDayCollided"));
    struct FRun { FTimerHandle Timer; double At = 0, Began = 0, Stuck = 0; int32 Phase = 0, Step = 0, Failures = 0, Deaths = 0, Frames = 0, Spots = 0, Reached = 0, Kept = 0; FVector Last = FVector::ZeroVector; float Longest = 0, Walked = 0, Fps = 0; bool bDone = false; FString Note; };
    auto W = MakeShared<FRun>(); W->At = W->Began = World->GetTimeSeconds(); W->Failures = Failures + !bStarted;
    Owner->GetWorldTimerManager().SetTimer(W->Timer, [Owner, Chuck, Mode, W]()
    {
        if (W->bDone) return;
        UWorld* World = Owner->GetWorld(); const double Now = World->GetTimeSeconds(), T = Now - W->At; W->Longest = FMath::Max(W->Longest, World->GetDeltaSeconds()); ++W->Frames;
        auto Shot = [](const FString& N) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (TEXT("Cabin/") + N + TEXT(".png")), true, false); };
        auto Next = [&](int32 P) { W->Phase = P; W->At = Now; W->Step = 0; W->Stuck = Now; };
        auto Quit = [&](const FString& Note)
        {
            W->bDone = true; Chuck->SetTestHoldWorld(FVector::ZeroVector); const ACabinSetting* C = ACabinSetting::Get(World); const int32 Winks = C ? C->GetWinks() : 0;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_TEST failures=%d reached=%d spots=%d winks=%d fps=%.1f longest_frame=%.2f seconds=%.0f %s"), W->Failures, W->Reached, W->Spots, Winks, W->Fps, W->Longest, Now - W->Began, *Note);
            const int32 F = W->Failures; FTimerHandle Q; Owner->GetWorldTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 2.f, false);
        };
        const ACabinSetting* C = ACabinSetting::Get(World); const FVector L = CabinLocal(Chuck->GetActorLocation());
        if (W->Phase == 0)   // in the city, before the torn end
        {
            if (T < 3.) return; Chuck->ResetAtLocation(CityWorld(City::DayLocal(City::D6X1 + 420.f, City::TearY + 80.f, 40.f))); Chuck->SetActorRotation(FRotator::ZeroRotator); Chuck->Recenter(); Next(1); return;
        }
        if (W->Phase == 1)   // on through the fir
        {
            if (T < 1.5) return; if (W->Step == 0) { W->Step = 1; Shot(TEXT("InTear")); return; }
            Chuck->SetTestHoldWorld(FVector(1, 0, 0));
            if (InCabin(Chuck->GetActorLocation())) { W->Failures += !C || C->GetMissing(); UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_TEST through=1 t=%.1f at=%s gait=%s"), T, *L.ToCompactString(), Chuck->GetGaitName()); Next(2); return; }
            if (T > 25.) { ++W->Failures; UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_TEST through=0 at=%s"), *CityLocal(Chuck->GetActorLocation()).ToCompactString()); Mode->StartFromMenu(TEXT("CabinFir")); Next(2); }
            return;
        }
        if (W->Phase == 2)   // the way through the place, point to point
        {
            struct FWay { float X, Y, Z; const TCHAR* Name; };
            static const FWay Way[] = {{1648.f, -1150.f, 0, TEXT("OutOfFir")}, {1688.f, -1010.f, 0, TEXT("TrailFoot")}, {1630.f, -800.f, 0, TEXT("TrailClimb")}, {1530.f, -560.f, 0, TEXT("TrailUp")}, {1430.f, -300.f, 0, TEXT("TrailTop")},
                {1300.f, -60.f, 0, TEXT("CraftSide")}, {760.f, -120.f, 0, TEXT("PastCraft")}, {320.f, -420.f, 0, TEXT("Yard")}, {305.f, -215.f, 0, TEXT("FrontSteps")}, {305.f, 90.f, 0, TEXT("FrontPorch")}, {300.f, 330.f, 0, TEXT("Room")},
                {285.f, 418.f, 0, TEXT("PastBench")}, {200.f, 428.f, 0, TEXT("Stove")}, {320.f, 440.f, 0, TEXT("ByPartition")}, {340.f, 600.f, 0, TEXT("KitchenWay")}, {470.f, 600.f, 0, TEXT("Kitchen")}, {345.f, 600.f, 0, TEXT("ByCorner")}, {322.f, 636.f, 0, TEXT("CornerMouth")}, {290.f, 668.f, 0, TEXT("CornerIn")}, {262.f, 676.f, 0, TEXT("ShutDoors")}, {290.f, 668.f, 0, TEXT("CornerTurn")}, {322.f, 636.f, 0, TEXT("CornerOut")}, {345.f, 598.f, 0, TEXT("PastLeaf")}, {381.f, 655.f, 0, TEXT("RearDoor")}, {356.f, 850.f, 0, TEXT("RearPorch")}, {393.f, 1120.f, 0, TEXT("RearSteps")}, {330.f, 1600.f, 0, TEXT("Fire")}, {120.f, 1520.f, 0, TEXT("Shed")}, {735.f, 1180.f, 0, TEXT("Side")}, {755.f, 760.f, 0, TEXT("SideMid")}, {765.f, 300.f, 0, TEXT("SidePath")}, {760.f, -330.f, 0, TEXT("Craft")}};
            if (W->Step >= UE_ARRAY_COUNT(Way)) { Chuck->SetTestHoldWorld(FVector::ZeroVector); W->Fps = W->Frames / FMath::Max(.1f, static_cast<float>(Now - W->Began)); Next(3); return; }
            const FWay& P = Way[W->Step]; const FVector2D D(P.X - L.X, P.Y - L.Y); const bool bIndoors = P.Y > 240.f && P.Y < 740.f && P.X < 600.f;
            if (D.Size() < (bIndoors ? 26.f : 45.f)) { ++W->Reached; Shot(FString::Printf(TEXT("%02d_%s"), W->Step, P.Name)); UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_WAY %s z=%.0f ground=%d t=%.1f"), P.Name, L.Z - 34.65f, Chuck->GetCharacterMovement()->IsMovingOnGround(), T); ++W->Step; W->Stuck = Now; return; }
            const FVector2D N = D.GetSafeNormal(); Chuck->SetTestHoldWorld(FVector(N.Y, N.X, 0));
            if (Now - W->Stuck > 14.) { ++W->Failures; UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_WAY_STUCK to=%s at=%s gait=%s"), P.Name, *L.ToCompactString(), Chuck->GetGaitName());
                {   // what is in his way (the component ahead at knee, chest and head height)
                    FCollisionQueryParams Qp; Qp.AddIgnoredActor(Chuck); const FVector C0 = Chuck->GetActorLocation(), Ah(N.Y, N.X, 0);
                    for (const float Hz : {-20.f, 10.f, 40.f}) { FHitResult Hr; if (World->SweepSingleByChannel(Hr, C0 + FVector(0, 0, Hz), C0 + FVector(0, 0, Hz) + Ah * 80.f, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(12.f), Qp))
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_WAY_BLOCK h=%.0f by=%s.%s at=%s"), Hz, Hr.GetActor() ? *Hr.GetActor()->GetName() : TEXT("-"), Hr.GetComponent() ? *Hr.GetComponent()->GetName() : TEXT("-"), *CabinLocal(Hr.ImpactPoint).ToCompactString()); }
                    for (const float Fd : {0.f, 20.f, 40.f, 70.f}) { FHitResult Hr; const FVector Pd = C0 + Ah * Fd; if (World->LineTraceSingleByChannel(Hr, Pd + FVector(0, 0, 60.f), Pd - FVector(0, 0, 200.f), ECC_Visibility, Qp))
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_WAY_FLOOR ahead=%.0f z=%.1f nz=%.2f by=%s"), Fd, Hr.ImpactPoint.Z - C0.Z, Hr.ImpactNormal.Z, Hr.GetComponent() ? *Hr.GetComponent()->GetName() : TEXT("-")); }
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_WAY_MOVE vel=%s mode=%d"), *Chuck->GetVelocity().ToCompactString(), int32(Chuck->GetCharacterMovement()->MovementMode));
                } Shot(FString::Printf(TEXT("Stuck_%s"), P.Name)); Chuck->ResetAtLocation(CabinWorld(FVector(P.X, P.Y, (bIndoors || (P.Y > 0 && P.Y < 975 && P.X < 610) ? 0.f : ACabinSetting::GroundZ(P.X, P.Y)) + 40.f))); W->Stuck = Now; }
            return;
        }
        if (W->Phase == 3)   // the menu's spots
        {
            const TArray<FCabinSpot>& A = CabinSpots(); const int32 I = W->Step / 2; if (I >= A.Num()) { W->Deaths = Chuck->GetFallDeaths(); Chuck->ResetAtLocation(CabinWorld(FVector(-330.f, 500.f, 60.f))); Next(4); return; }
            if (W->Step % 2 == 0) { W->Failures += !Mode->StartFromMenu(A[I].Key); ++W->Step; W->At = Now; return; }
            if (T < 1.6) return; const FVector At = Chuck->GetActorLocation(), Back = Chuck->GetAreaStartLocation(); const bool bOk = Chuck->GetCharacterMovement()->IsMovingOnGround() && FVector::Dist2D(At, CabinSpotWorld(I)) < 30.f && FVector::Dist(Back, CabinSpotWorld(I)) < 5.f;
            W->Spots += bOk; W->Failures += !bOk; UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_SPOT %s ok=%d at=%s"), A[I].Key, bOk, *L.ToCompactString()); Shot(FString(TEXT("Spot_")) + A[I].Key); ++W->Step; W->At = Now; return;
        }
        if (W->Phase == 4)   // off the closed side, into the Astral
        {
            if (W->Step == 0) { Chuck->SetTestHoldWorld(FVector(0, -1, 0)); if (Chuck->GetFallDeaths() > W->Deaths) { W->Step = 1; W->At = Now; Chuck->SetTestHoldWorld(FVector::ZeroVector); return; } if (T > 20.) { ++W->Failures; Quit(FString::Printf(TEXT("fell=0 at=%s"), *L.ToCompactString())); } return; }
            if (T < 6.) return; const bool bBack = InCabin(Chuck->GetActorLocation()) && Chuck->GetCharacterMovement()->IsMovingOnGround() && ACabinSetting::Land(L.X, L.Y) > 0.f; W->Failures += !bBack; const int32 Region = Mode->GetMusicRegion(); W->Failures += Region != 70;
            W->Note = FString::Printf(TEXT("fell=1 back=%d music_region=%d triangles=%d trees=%d lamps=%d missing=%d"), bBack, Region, C ? C->GetTriangles() : 0, C ? C->GetTrees() : 0, C ? C->GetLamps() : 0, C ? C->GetMissing() : -1);
            Next(5); return;
        }
        if (W->Phase == 5)   // (2026-12-14) walked at the space under the cabin from each side: the junk and its hidden wall keep him out
        {
            struct FProbe { float X, Y, Dx, Dy; const TCHAR* Name; };
            static const FProbe Probe[] = {{480.f, -70.f, 0.f, 1.f, TEXT("PorchRight")}, {130.f, -70.f, 0.f, 1.f, TEXT("PorchBoat")}, {-70.f, 560.f, 1.f, 0.f, TEXT("ClosedSide")}, {690.f, 480.f, -1.f, 0.f, TEXT("PlainSide")}, {150.f, 1050.f, 0.f, -1.f, TEXT("BayEnd")}};
            if (W->Step >= 2 * int32(UE_ARRAY_COUNT(Probe))) { W->Note += FString::Printf(TEXT(" under_kept_out=%d"), W->Kept); Next(6); return; }
            const FProbe& P = Probe[W->Step / 2];
            if (W->Step % 2 == 0) { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->ResetAtLocation(CabinWorld(FVector(P.X, P.Y, ACabinSetting::GroundZ(P.X, P.Y) + 40.f))); ++W->Step; W->At = Now; return; }
            if (T < .8) return;
            Chuck->SetTestHoldWorld(FVector(P.Dy, P.Dx, 0));
            if (T < 5.) return;
            const bool bUnder = L.X > 10.f && L.X < 600.f && L.Y > 10.f && L.Y < 965.f && L.Z - 34.65f < -20.f;
            W->Kept += !bUnder; W->Failures += bUnder; Shot(FString::Printf(TEXT("Under_%s"), P.Name));
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_UNDER %s under=%d at=%s"), P.Name, bUnder, *L.ToCompactString());
            Chuck->SetTestHoldWorld(FVector::ZeroVector); ++W->Step; W->At = Now; return;
        }
        if (W->Phase == 6)   // (2026-12-15) the four Entities: before each, talk; its line the 2D game's, byte for byte; then all heard
        {
            const TArray<TObjectPtr<ADockNPC>> Ents = C ? C->GetEntityList() : TArray<TObjectPtr<ADockNPC>>();
            const int32 I = W->Step / 7;   // (2026-12-17) and from his side, his legs on the seat   // (2026-12-16) first a portrait of each from across the room, then the talk
            if (I >= Ents.Num() || I >= int32(UE_ARRAY_COUNT(CabinEntityLines::Lines)))
            {
                const int32 Heard = C ? C->GetEntitiesSpoken() : 0; W->Failures += Ents.Num() != 4 || Heard != 15;
                W->Note += FString::Printf(TEXT(" entities=%d heard=%d"), Ents.Num(), Heard); Next(7); return;
            }
            ADockNPC* N = Ents[I]; if (!N) { ++W->Failures; W->Step += 7; return; }
            const FVector Nl = CabinLocal(N->GetActorLocation()), Ahead = CabinLocal(N->GetActorLocation() + N->GetActorForwardVector() * 70.f);
            if (W->Step % 7 == 0) { const FVector From = I < 2 ? CabinWorld(FVector(I == 0 ? 250.f : 330.f, 440.f, 40.f)) : N->GetActorLocation() + N->GetActorForwardVector() * 210.f + N->GetActorRightVector() * 80.f; /* (the couches from the room's middle) */ Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->ResetAtLocation(FVector(From.X, From.Y, CabinWorld(FVector(0, 0, 40.f)).Z)); Chuck->SetActorRotation(FRotator(0, (N->GetActorLocation() - From).Rotation().Yaw + 12.f, 0)); Chuck->Recenter(); ++W->Step; W->At = Now; return; }
            if (W->Step % 7 == 1) { if (T < 1.5) return; Shot(FString::Printf(TEXT("EntityLook%d"), I)); ++W->Step; W->At = Now; return; }
            if (W->Step % 7 == 2) { const FVector From = N->GetActorLocation() + N->GetActorForwardVector() * 60.f + N->GetActorRightVector() * (I == 1 ? -200.f : 200.f);   /* (the futon's man from the room's side) */ Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->ResetAtLocation(FVector(From.X, From.Y, CabinWorld(FVector(0, 0, 40.f)).Z)); Chuck->SetActorRotation(FRotator(0, (N->GetActorLocation() - From).Rotation().Yaw - 20.f, 0)); Chuck->Recenter(); ++W->Step; W->At = Now; return; }
            if (W->Step % 7 == 3) { if (T < 1.5) return; Shot(FString::Printf(TEXT("EntitySide%d"), I)); ++W->Step; W->At = Now; return; }
            if (W->Step % 7 == 4) { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->ResetAtLocation(CabinWorld(FVector(Ahead.X, Ahead.Y, 40.f))); Chuck->SetActorRotation(FRotator(0, (N->GetActorLocation() - Chuck->GetActorLocation()).Rotation().Yaw, 0)); ++W->Step; W->At = Now; return; }
            if (T < 1.2) return;
            if (W->Step % 7 == 5)
            {
                Chuck->Interact(); FString Who, Said; const bool bTalk = Chuck->GetDialogue(Who, Said) && Chuck->GetTalkingTo() == N; const bool bExact = bTalk && Said == CabinEntityLines::Lines[I];
                W->Failures += !bExact || !N->EntityLineImage || !N->IsSeated(); Shot(FString::Printf(TEXT("Entity%d"), I));
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_ENTITY %d talk=%d exact=%d image=%d seated=%d at=%s"), I, bTalk, bExact, N->EntityLineImage != nullptr, N->IsSeated(), *Nl.ToCompactString());
                ++W->Step; W->At = Now; return;
            }
            {   // (2026-12-31) he is heard, and his mouth goes with it
                const bool bHeard = N->IsSpeaking() && N->GetVoiceSoundCount() == 1 && N->GetMaxJawOpen() > 1.5f; W->Failures += !bHeard;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_ENTITY_VOICE %d heard=%d voice=%s jaw=%.1f"), I, bHeard, *N->GetVoiceName(), N->GetMaxJawOpen());
            }
            Chuck->Interact(); ++W->Step; W->At = Now; return;
        }
        if (W->Phase == 7)   // (2026-12-15) the activation: in through the front door, the drop, the ring ahead of the gap, the stutter, home, the portal
        {
            ACabinAwakening* A = ACabinAwakening::Get(World);
            auto Done = [&](const FString& What) { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); Quit(FString::Printf(TEXT("%s %s"), *W->Note, *What)); };
            if (!A) { ++W->Failures; Done(TEXT("awaken=none")); return; }
            if (W->Step == 0) { Chuck->ResetAtLocation(CabinWorld(FVector(300.f, 150.f, 40.f))); Chuck->SetActorRotation(FRotator(0, 0, 0)); W->Step = 1; W->At = Now; return; }
            if (W->Step == 1)   // the cut, then in through the door
            {
                if (!A->IsCutReady() || A->GetShards() < 1) { if (T > 90.) { ++W->Failures; Done(TEXT("awaken_cut=0")); } W->Stuck = Now; return; }
                if (W->Kept != 5) { W->Kept = 5; W->At = Now; UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_TEST ready=%.1f"), T); return; }
                Chuck->SetTestHoldWorld(CabinWorld(FVector(300.f, 400.f, 40.f)) - Chuck->GetActorLocation());
                if (A->GetState() == ACabinAwakening::EState::Running) { Chuck->SetTestHoldWorld(FVector::ZeroVector); UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_TEST began=1 shards=%d tiles=%d"), A->GetShards(), A->GetTiles()); Shot(TEXT("Awaken_00_Begin")); W->Step = 2; W->At = Now; }
                else if (T > 20.) { ++W->Failures; Done(FString::Printf(TEXT("awaken_door=0 at=%s"), *L.ToCompactString())); }
                return;
            }
            const float S = A->GetSongTime();
            // (2026-12-16) the Entities: how deep they nod, the most any of them is talking, seeing or holding his head, whether shown
            TArray<AActor*> Ents; UGameplayStatics::GetAllActorsWithTag(World, TEXT("CabinEntity"), Ents);
            float Nod = 0.f, Act = 0.f; int32 Shown = 0;
            for (AActor* E : Ents) if (const ADockNPC* N = Cast<ADockNPC>(E)) { Nod = FMath::Max(Nod, FMath::Abs(N->EntityAct.Nod)); Act = FMath::Max3(Act, N->EntityAct.Talk, FMath::Max(N->EntityAct.Vision, N->EntityAct.Despair)); Shown += !N->IsHidden(); }
            static float MaxNod = 0.f; MaxNod = FMath::Max(MaxNod, Nod);
            if (W->Step == 2)   // the doors and the nodding; the walls one by one and the Entities acting; the ceiling; the drop
            {
                auto Stand = [&](const FVector& At, const FVector& Look) { Chuck->ResetAtLocation(CabinWorld(At)); Chuck->SetActorRotation(FRotator(0.f, (CabinWorld(Look) - CabinWorld(At)).Rotation().Yaw, 0.f)); Chuck->Recenter(); };
                if (S > 4.f && W->Kept == 5) { Stand(FVector(340.f, 430.f, 40.f), FVector(60.f, 330.f, 40.f)); W->Kept = 55; return; }   // (the chairs, the couch and two walls before him)
                if (S > 12.f && W->Kept == 55) { Shot(TEXT("Awaken_01_Show")); W->Kept = 6; A->SkipTo(31.f); return; }
                if (S > 34.f && W->Kept == 6)
                {
                    const int32 Moving = A->GetWallsMoving(); W->Failures += Moving < 2 || MaxNod < 3.f || Shown < 4;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_TEST walls=%d nod=%.1f shown=%d"), Moving, MaxNod, Shown); Shot(TEXT("Awaken_01b_Walls")); W->Kept = 7; return;
                }
                static float MaxAct = 0.f; MaxAct = FMath::Max(MaxAct, Act);
                if (S > 40.f && W->Kept == 7) { Stand(FVector(250.f, 430.f, 40.f), FVector(500.f, 320.f, 40.f)); W->Kept = 77; return; }   // (round to the futon and the television's side)
                if (S > 46.f && W->Kept == 77) { Shot(TEXT("Awaken_01c_Acting")); W->Kept = 8; W->Failures += MaxAct < .9f; UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_TEST acting=%.2f"), MaxAct); W->Note += FString::Printf(TEXT(" acting=%d"), MaxAct >= .9f); A->SkipTo(51.f); return; }
                if (S > 53.f && W->Kept == 8) { Shot(TEXT("Awaken_01d_Ceiling")); W->Kept = 9; W->Note += FString::Printf(TEXT(" walls=%d"), A->GetWallsMoving()); return; }
                if (S < A->DropAt + 3.f) return;
                W->Failures += Shown > 0; W->Note += FString::Printf(TEXT(" hidden=%d"), Shown == 0);
                Shot(TEXT("Awaken_02_Drop")); W->Step = 3; W->At = Now; return;
            }
            if (W->Step == 3)   // standing on his tile through the first turn
            {
                if (S < A->DropAt + 10.f) return; const bool bOn = A->IsDreaming() && A->TileAt(Chuck->GetActorLocation()) >= 0;
                W->Failures += !bOn || A->GetFalls() > 0; UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_TEST ride=%d falls=%d at=%s"), bOn, A->GetFalls(), *L.ToCompactString()); Shot(TEXT("Awaken_03_Ring"));
                A->SkipTo(A->GapAt); W->Step = 4; W->At = Now; W->Stuck = Now; return;
            }
            if (W->Step == 4)   // ahead of the gap: to the next tile, jumping when its edge is near
            {
                const int32 K = A->TileAt(Chuck->GetActorLocation());
                if (K >= 0)
                {
                    const FVector To = A->TileWorld(K + 1) - Chuck->GetActorLocation(); Chuck->SetTestHoldWorld(To); Chuck->SetRunHeld(true);
                    if (Chuck->GetCharacterMovement()->IsMovingOnGround() && To.Size2D() < 245.f && Now - W->Stuck > .5) { Chuck->JumpPressed(); W->Stuck = Now; }
                }
                if (FMath::IsNearlyEqual(float(T), 8.f, .03f)) Shot(TEXT("Awaken_04_Gap"));
                if (T < 30.) return;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_TEST gap_falls=%d song=%.1f"), A->GetFalls(), S); W->Deaths = A->GetFalls();
                Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); A->SkipTo(119.f); W->Step = 5; W->At = Now; return;
            }
            if (W->Step == 5)
            {
                if (T < 3.) return; const float G = Chuck->GetCharacterMovement()->GravityScale; W->Failures += G > .5f;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_TEST light=%.2f"), G); Shot(TEXT("Awaken_05_Stutter")); A->SkipTo(150.f); W->Step = 6; W->At = Now; W->Kept = A->GetFalls(); return;
            }
            if (W->Step == 6)   // (2026-12-16) the build is only a show: run him off his tile; he is put back on it, no death
            {
                Chuck->SetTestHoldWorld(T < 6. ? Chuck->GetActorForwardVector() * 100.f : FVector::ZeroVector); Chuck->SetRunHeld(T < 6.);
                if (T < 10.) return;
                const bool bOn = A->TileAt(Chuck->GetActorLocation()) >= 0; const int32 Saves = A->GetSaves(), Died = A->GetFalls() - W->Kept;
                W->Failures += Saves < 1 || Died > 0 || !bOn; W->Note += FString::Printf(TEXT(" show_saves=%d show_deaths=%d"), Saves, Died);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_TEST show_saves=%d deaths=%d on_tile=%d"), Saves, Died, bOn);
                Chuck->SetRunHeld(false); Shot(TEXT("Awaken_06_Build")); A->SkipTo(174.f); W->Step = 7; W->At = Now; return;
            }
            if (W->Step == 7)   // home
            {
                // (2026-12-19) the user ended the show where the shut bedroom comes back: put him there just before it is whole
                if (A->GetState() == ACabinAwakening::EState::Running && A->GetSongTime() > ACabinAwakening::WholeAt - .3f && W->Kept != 91)
                { W->Kept = 91; Chuck->ResetAtLocation(CabinWorld(FVector(150.f, 820.f, 60.f))); UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_TEST put_in_shut=1")); }
                if (A->GetState() != ACabinAwakening::EState::Done) { if (T > 25.) { ++W->Failures; Done(TEXT("awaken_whole=0")); } return; }
                if (T < 24.) return;   // (the song's end at ~13.6 s, the hold 4 s more, then the region's next look)
                const bool bIn = L.X > 0.f && L.X < 610.f && L.Y > 0.f && L.Y < 975.f && L.Z > -40.f && L.Z < 140.f && Chuck->GetCharacterMovement()->IsMovingOnGround();
                const bool bOpen = !(L.X < Cabin::PartX && L.Y > Cabin::PartY && !(L.X > Cabin::AlcX && L.Y > Cabin::AlcY && L.Y < Cabin::Rear));
                const int32 Region = Mode ? Mode->GetMusicRegion() : -1, Others = Mode ? Mode->CountMusicPlaying() : -1; const bool bSong = A->IsSongPlaying();
                const bool bOneTrack = Region == 71 && bSong && Others == 0;
                W->Failures += !bIn || !bOpen || !bOneTrack || !A->IsPortalOpen() || Chuck->GetCharacterMovement()->GravityScale < .7f || Shown < 4;
                W->Note += FString::Printf(TEXT(" whole_open=%d one_track=%d"), bIn && bOpen, bOneTrack);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_TEST whole=1 in_room=%d open=%d portal=%d region=%d song=%d others=%d at=%s"), bIn, bOpen, A->IsPortalOpen(), Region, bSong, Others, *L.ToCompactString()); Shot(TEXT("Awaken_07_Whole"));
                Chuck->SetRunHeld(false); Chuck->ResetAtLocation(CabinWorld(FVector(480.f, 395.f, 40.f))); Chuck->SetActorRotation(FRotator(0, 0, 0)); W->Step = 8; W->At = Now; W->Stuck = Now; return;
            }
            if (W->Step == 8)   // up the counter by a stool, as a player would
            {
                Chuck->SetTestHoldWorld(CabinWorld(FVector(480.f, 480.f, 0.f)) - CabinWorld(FVector(480.f, 395.f, 0.f)));
                if (Now - W->Stuck > .7) { Chuck->JumpPressed(); W->Stuck = Now; }
                const bool bUp = Chuck->GetActorLocation().Z - CabinWorld(FVector(480.f, 478.f, 0.f)).Z - 34.65f > 92.f;   // (feet over 92 cm: on the counter, 102 cm grown)
                if (bUp || T > 14.) { W->Failures += !bUp; UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_TEST counter=%d z=%.0f t=%.1f"), bUp, L.Z - 34.65f, T); Shot(TEXT("Awaken_08_Counter"));
                    Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->ResetAtLocation(CabinWorld(FVector(425.f, 478.f, 91.f + 40.f))); W->Step = 9; W->At = Now; }
                return;
            }
            if (W->Step == 9)   // through the portal along the counter
            {
                if (T < 1.) return; Chuck->SetTestHoldWorld(CabinWorld(FVector(560.f, 478.f, 0.f)) - CabinWorld(FVector(425.f, 478.f, 0.f)));
                static float NodAfter = 0.f; NodAfter = FMath::Max(NodAfter, Nod);
                if (A->GetPortalCrossings() > 0 || T > 8.) { const int32 X = A->GetPortalCrossings(); W->Failures += X < 1; Shot(TEXT("Awaken_09_Portal"));
                    W->Note += FString::Printf(TEXT(" nod_after=%d"), NodAfter > 2.f); UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_TEST nod_after=%.1f"), NodAfter);
                    W->Note += FString::Printf(TEXT(" awaken=1 gap_falls=%d portal_through=%d"), W->Deaths, X); Chuck->SetTestHoldWorld(FVector::ZeroVector);
                    if (X < 1) Done(TEXT("")); else { W->Step = 10; W->At = Now; } }
                return;
            }
            if (W->Step == 10)   // (2026-12-17) the portal-travel scene: down the vortex, out of the desert's sky onto the dune, playable
            {
                static const struct { float At; const TCHAR* Name; } Stills[] = {{.9f, TEXT("Arrive_1_Vortex")}, {3.4f, TEXT("Arrive_2_Down")}, {5.15f, TEXT("Arrive_3_Mouth")}, {6.1f, TEXT("Arrive_4_Sky")}, {7.4f, TEXT("Arrive_5_Land")}};
                for (const auto& St : Stills) if (T >= St.At && T - St.At < .021f + World->GetDeltaSeconds()) Shot(St.Name);
                if (T < 2.f || (Chuck->IsInDesertArrival() && T < 22.f)) return;
                static double FreeAt = -1.0; if (FreeAt < 0.0) FreeAt = T;
                if (T - FreeAt < 1.5) return;   // (the play camera's blend, the region music's next look)
                const bool bDesert = InDesert(Chuck->GetActorLocation()), bGround = Chuck->GetCharacterMovement()->IsMovingOnGround(), bMusic = Mode && Mode->HasDesertArrived() && Mode->GetMusicRegion() == 80;   // (2026-12-18: the desert's track from the sky cut)
                const int32 Region = Mode ? Mode->GetMusicRegion() : -1; const bool bFree = !Chuck->IsInDesertArrival() && !Chuck->IsThrown();
                W->Failures += !bDesert || !bGround || !bMusic || !bFree; Shot(TEXT("Arrive_6_Playable"));
                Done(FString::Printf(TEXT("arrival=%d arrival_ground=%d arrival_music=%d arrival_region=%d arrival_t=%.1f"), bDesert && bFree, bGround, bMusic, Region, T));
                return;
            }
        }
    }, .02f, true);
}
