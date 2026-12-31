// -ChuckChultTest -ChuckFeyMapTest (Claude, 2026-11-19; FeyMap.h, docs/regions/FEYWILD.md stage 3): the real character
// walked along every route of the rough Feywild map, from the river's shore through all ten thresholds to the maze's heart,
// steering along the paths. It measures frame time and memory in each district against Chult's landing, how long each
// district takes to load, how many stand at once, and whether he is ever stuck or late at a threshold; then it starts at
// each district's checkpoint and takes a still there. -ChuckFeyMapTest=short walks only the shore to the orchard.
#include "FeyMap.h"
#include "FeyLife.h"
#include "FeyDelights.h"
#include "FeyCreatures.h"
#include "FeyHare.h"
#include "FeyJelly.h"
#include "FeyBog.h"
#include "FeyHagChest.h"
#include "FeyDeepCrossing.h"
#include "FeyFlytrap.h"
#include "FeyMound.h"
#include "FeyChwinga.h"
#include "FeyAscension.h"
#include "FeyTower.h"
#include "FeyTowerInside.h"
#include "FeyTowerLife.h"
#include "FeyZephyros.h"
#include "FeyGriffon.h"
#include "DockGameMode.h"
#include "Components/BoxComponent.h"
#include "CigarettePickup.h"
#include "GrassTuft.h"
#include "FeySpores.h"
#include "ChultFoliageFade.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "UObject/UObjectIterator.h"
#include "TempleSkeleton.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "FeywildSetting.h"
#include "ChuckCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Misc/App.h"
#include "RHI.h"
#include "EngineUtils.h"

using namespace FeyMap;

namespace
{
    int32 BogDrips0 = 0;   // (the bog test 162: drops shed before the ride)
    TWeakObjectPtr<ASkeletalMeshActor> ScaleGuard;   // (2026-11-29: the chwingas' human scale stand-in, FeyMapTestChwinga.inl)
    constexpr float Stand = 34.65f;
    struct FStat { double Ms = 0, Gpu = 0, Worst = 0; int32 Frames = 0; float MemMb = 0; };
    struct FRun
    {
        FTimerHandle Timer;
        TArray<FVector> Points; TArray<int32> PointLeg; TArray<FString> LegNames;
        int32 CheckSub = 0, TrialLoad = -1;   // (2026-11-28) the dense woods' trial steps: which part, which wood they loaded
        int32 Next = 0, Stuck = 0, Void = 0, Phase = 0, Check = 0, CheckFails = 0;
        double Last = 0, PhaseStart = 0, LastGain = 0, Start = 0;
        float Best = 1e9f, Walked = 0; FVector Prev = FVector::ZeroVector;
        bool bJumped = false, bShort = false, bPlaced = false, bFinished = false, bStillsOnly = false, bCracks = false, bLife = false; uint64 Frame = 0;
        FVector PadAt = FVector::ZeroVector;   // (2026-11-24, the koi's pad)
        int32 LifeFails = 0, TrunkTries = 0, TrunkBlocks = 0, TrunkAvoid = 0, Cigs0 = 0, Hits0 = 0, Hits1 = 0, Hits2 = 0, OrchidSub = 0, Aimed0 = 0; float MinDist = 1e9f; float SpeedOut = 0, SpeedIn = 0; int32 SpeedOutN = 0, SpeedInN = 0;
        int32 CrackStep = 0, CrackLeaks = 0, CrackShots = 0; TArray<FLeak> Shown;
        float PkS0 = 0, PkRate = -1; double PkT0 = -1, PkLastJump = 0; int32 PkGrip = -1;   // (2026-11-23) the parkour checks
        FVector PkAim = FVector::ZeroVector;   // (2026-11-29: the grip an overhead field is taken at)
        FStat Chult, Fey[Districts + 1], Cross;
        // (2026-11-28, the music audit) in each district, after 9 s in it: frames whose loudest Feywild track is not its own
        int32 MusicD = -1; double MusicSince = 0; int32 MusicWrong[Districts + 1] = {}, MusicFrames[Districts + 1] = {}; float MusicLoud[Districts + 1][7] = {};
        float ChultMem = 0, BeforeMem = 0;
    };
    float MemMb() { return FPlatformMemory::GetStats().UsedPhysical / 1048576.f; }

    void AddLeg(FRun& R, const FString& Name, const TArray<FVector>& P)
    {
        const int32 Leg = R.LegNames.Add(Name);
        for (const FVector& Q : P) { if (R.Points.Num() && FVector::Dist2D(R.Points.Last(), Q) < 60.f) continue; R.Points.Add(Q); R.PointLeg.Add(Leg); }
    }
    void Way(FRun& R, int32 Th, bool bForward)
    {
        TArray<FVector> P;
        for (int32 I = 0; I <= 16; ++I) { const float T = bForward ? I / 16.f : 1.f - I / 16.f; P.Add(ThresholdAtT(Th, FMath::Lerp(-.1f, 1.1f, T))); }
        AddLeg(R, FString::Printf(TEXT("threshold%d%s"), Th, bForward ? TEXT("") : TEXT("_back")), P);
    }
    struct FShot { const TCHAR* Name; int32 D; FVector2D At, Look; };
    const FShot Shots[] = {
        // (2026-11-29, the user: gaps in the hag's chimney) the cottage from either side (At.X -3e5: round the cottage, Look.X the
        // bearing in degrees, Look.Y how far out)
        {TEXT("HagChimneyNear"), Deepwood, {-3.e5f, 0.f}, {60.f, 1100.f}},
        {TEXT("HagChimneyFar"), Deepwood, {-3.e5f, 0.f}, {150.f, 2600.f}},
        {TEXT("CanyonOrchardEnd"), Orchard, {-30200.f, 900.f}, {-28000.f, 0.f}},           // the first threshold's end, from the orchard
        {TEXT("CanyonInside"), Riverbank, {-23300.f, 100.f}, {-25500.f, 0.f}},            // looking into it from the riverbank
        {TEXT("RootTunnelMouth"), Crossroads, {-74000.f, -8600.f}, {-74500.f, -11000.f}}, // a root tunnel's mouth in its bank (2026-11-28: the one to Dense Wood 1)
        {TEXT("CrossroadsArch"), Crossroads, {-62200.f, -3400.f}, {-67750.f, 0.f}},
        {TEXT("Pads"), LilyMere, {-73480.f, 16300.f}, {-72600.f, 19500.f}},
        {TEXT("PadsAcross"), LilyMere, {-72300.f, 19600.f}, {-73500.f, 15500.f}},
        {TEXT("DeepwoodPath"), Deepwood, {-68500.f, -25000.f + DeepShift}, {-75000.f, -30000.f + DeepShift}},   // (2026-11-28: moved south with it)
        {TEXT("DeepwoodHollow"), Deepwood, {-80300.f, -37300.f + DeepShift}, {-82000.f, -40000.f + DeepShift}},
        {TEXT("Overlook"), Highmeadow, {-111650.f, 12600.f}, {-134000.f, 5000.f}},
        {TEXT("MazeGate"), Maze, {-119700.f, 4300.f}, {-134000.f, 5000.f}},
        {TEXT("MazeCorridor"), Maze, {-134000.f + 11700.f, 5000.f + 2100.f}, {-134000.f, 5000.f}},
        // (2026-11-21) The hedges' leaves along the outer ring, and the Cloud Staircase's foot from the heart's plaza.
        {TEXT("MazeHedge"), Maze, {-121421.f, 6512.f}, {-121690.f, 7788.f}},
        {TEXT("StairFoot"), Maze, {-133389.f, 5222.f}, {-134077.f, 3903.f}},
        {TEXT("StairAlong"), Maze, {-135500.f, 5600.f}, {-134900.f, 3700.f}},
        // (2026-11-30, the user) The heart's ruined courtyard (FeyCourtyard.cpp). At.X -4e5: round the maze's hub, Look.X the
        // bearing in degrees from the heart's arch, Look.Y how far out, looking at the hub.
        {TEXT("CourtIn"), Maze, {-4.e5f, 0.f}, {0.f, 1350.f}}, {TEXT("CourtFountain"), Maze, {-4.e5f, 0.f}, {25.f, 560.f}},
        {TEXT("CourtLeft"), Maze, {-4.e5f, 0.f}, {35.f, 1450.f}}, {TEXT("CourtFar"), Maze, {-4.e5f, 0.f}, {280.f, 1450.f}},
        {TEXT("CourtRight"), Maze, {-4.e5f, 0.f}, {330.f, 1500.f}}, {TEXT("CourtBack"), Maze, {-4.e5f, 0.f}, {310.f, 900.f}},
        // (2026-11-21, the user's stills of slits in the first canyon's walls) Along it both ways, T from its riverbank mouth;
        // At.X < -1.9e5 marks one of these: At.Y is T, Look.X the direction (1 on towards the orchard, -1 back).
        {TEXT("Canyon_05w"), Riverbank, {-2e5f, .05f}, {1.f, 0.f}}, {TEXT("Canyon_18w"), Riverbank, {-2e5f, .18f}, {1.f, 0.f}}, {TEXT("Canyon_32w"), Riverbank, {-2e5f, .32f}, {1.f, 0.f}},
        {TEXT("Canyon_50w"), Riverbank, {-2e5f, .5f}, {1.f, 0.f}}, {TEXT("Canyon_68w"), Orchard, {-2e5f, .68f}, {1.f, 0.f}}, {TEXT("Canyon_85w"), Orchard, {-2e5f, .85f}, {1.f, 0.f}},
        {TEXT("Canyon_95e"), Orchard, {-2e5f, .95f}, {-1.f, 0.f}}, {TEXT("Canyon_80e"), Orchard, {-2e5f, .8f}, {-1.f, 0.f}}, {TEXT("Canyon_62e"), Orchard, {-2e5f, .62f}, {-1.f, 0.f}},
        {TEXT("Canyon_45e"), Riverbank, {-2e5f, .45f}, {-1.f, 0.f}}, {TEXT("Canyon_28e"), Riverbank, {-2e5f, .28f}, {-1.f, 0.f}}, {TEXT("Canyon_12e"), Riverbank, {-2e5f, .12f}, {-1.f, 0.f}},
        // (2026-11-21, stage 5) The first flower and its vines, a pollen bed, the orchids over the road, the moths.
        {TEXT("LifeFlower"), Riverbank, {-13650.f, -2350.f}, {-14300.f, -3300.f}}, {TEXT("LifePollen"), Orchard, {-30600.f, 400.f}, {-33500.f, 1300.f}},
        {TEXT("LifeOrchids"), Orchard, {-48700.f, -4300.f}, {-48259.f, -5603.f}}, {TEXT("LifeMoths"), LilyMere, {-67300.f, 30200.f}, {-66779.f, 31555.f}},
        {TEXT("TunnelMouthB"), Crossroads, {-2e5f, -2.f}, {5.f, 0.f}}, {TEXT("TunnelMouthA"), Deepwood, {-2e5f, -2.f}, {6.f, 1.f}},
        // (2026-11-28, docs/regions/FEYWILD-DEEPWOOD-ROUTE.md) The removed roads' places, from the Crossroads' ring and its
        // great tree, and from Highmeadow: nothing should show a road was there.
        {TEXT("FilledWest"), Crossroads, {-70800.f, 300.f}, {-79000.f, 2000.f}}, {TEXT("FilledSouth"), Crossroads, {-66400.f, -2800.f}, {-62500.f, -11000.f}},
        {TEXT("FilledWestFromTree"), Crossroads, {-69800.f, 900.f}, {-79000.f, 2000.f}}, {TEXT("FilledHighmeadow"), Highmeadow, {-89000.f, 3500.f}, {-83000.f, 2000.f}},
        // The dense woods in rough form: in at each one's mouth, its middle; the Deepwood's way on to Dense Wood 2.
        {TEXT("DenseWood1In"), DenseWood1, {-74500.f, -16000.f}, {-73000.f, -19500.f}}, {TEXT("DenseWood1Middle"), DenseWood1, {-68500.f, -21000.f}, {-67000.f, -19000.f}},
        {TEXT("DenseWood2In"), DenseWood2, {-86500.f, -24000.f}, {-90000.f, -21000.f}}, {TEXT("DenseWood2Middle"), DenseWood2, {-101500.f, -20000.f}, {-98500.f, -17800.f}},
        {TEXT("DenseWood1Bend"), DenseWood1, {-73300.f, -19000.f}, {-75000.f, -22500.f}}, {TEXT("DenseWood1Out"), DenseWood1, {-60800.f, -18200.f}, {-59500.f, -21500.f}},
        {TEXT("DenseWood2Long"), DenseWood2, {-94500.f, -22980.f}, {-99500.f, -22800.f}}, {TEXT("DenseWood2Out"), DenseWood2, {-89800.f, -18300.f}, {-86500.f, -16500.f}},
        {TEXT("DeepwoodWayOn"), Deepwood, {-82000.f, -27000.f + DeepShift}, {-87000.f, -21000.f + DeepShift}},
    };
    void In(FRun& R, int32 D, int32 Ta, int32 Tb) { AddLeg(R, FString::Printf(TEXT("%s_%d_%d"), District(D).Name, Ta, Tb), Walk(D, Ta, Tb)); }

    // (2026-12-06, docs/regions/ZEPHYROS-TOWER.md slice 2) Step 166 of the life trial, inside Zephyros' tower: the vortex. Phases
    // (R->OrchidSub): 0 on the hall's floor (its spot); 1 walked into the column, caught; 2 lifted to the study; 3 hovering there;
    // 4 out onto the study's floor; 5 walked back into the opening, the fall caught; 6 lowered to the hall; 7 out onto its floor;
    // 8 up the whole way; 9 out onto the Aerie; 10 stills; then on (109). Its own function: the trial's lambda is at MSVC's limit.
    void TowerVortexStep(FRun* R, AChuckCharacter* Chuck, AFeyMap* Map, double Now, TFunctionRef<void(bool, const TCHAR*)> Check, TFunctionRef<void(const TCHAR*)> Shot,
        TFunctionRef<void(const FVector&, const FVector&)> Cam, TFunctionRef<void()> Uncam)
    {
        const FeyTowerInside::FLayout& Ly = FeyTowerInside::Layout();
        const FVector Hub = Ly.Hub, C = FeyLocal(Chuck->GetActorLocation());
        const float Feet = static_cast<float>(C.Z - Stand - Hub.Z), Ra = static_cast<float>(FVector::Dist2D(C, Hub));
        AFeyTowerLife* Tl = nullptr; for (TActorIterator<AFeyTowerLife> It(Chuck->GetWorld()); It; ++It) Tl = *It;
        const double T = Now - R->PkT0;
        auto Next = [&](int32 Ph) { R->OrchidSub = Ph; R->PkT0 = Now; };
        auto Leave = [&]() { Chuck->SetTestHoldWorld(FVector::ZeroVector); Chuck->SetTestVortexLift(0.f, false); Chuck->SetTestStickWorld(FVector::ZeroVector); Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->PhaseStart = Now;
            // (a developer's switch, not used by Verify-Package) CHUCK_FEY_LIFE_ONLY=1: end the trial here.
            R->CrackStep = FPlatformMisc::GetEnvironmentVariable(TEXT("CHUCK_FEY_LIFE_ONLY")).IsEmpty() ? 109 : 999; };
        auto Hold = [&](const FVector& Dir) { Chuck->SetTestHoldWorld(Dir); if (Dir.IsNearlyZero()) Chuck->SetTestStickWorld(FVector::ZeroVector); };   // (no stale stick left to drift him)
        auto Report = [&](const TCHAR* What) { UE_LOG(LogTemp, Display, TEXT("CHUCK_VORTEX_TEST %s t=%.1f feet=%.0f r=%.0f vz=%.0f gait=%s ground=%d entries=%d"), What, T, Feet, Ra, Chuck->GetVelocity().Z, Chuck->GetGaitName(), Chuck->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0, Chuck->GetVortexEntries()); };
        if (!R->bPlaced)
        {
            if (Map->GetLoadedCount() == 0 || !Map->IsReady(Maze)) Map->LoadNow(Maze);
            Chuck->ResetAtLocation(FeySpotWorld(SpotOf(TEXT("FeyTowerHall")))); Chuck->SetActorRotation(FRotator(0, SpotYaw(SpotOf(TEXT("FeyTowerHall"))), 0)); Chuck->Recenter();
            R->bPlaced = true; R->Hits0 = R->Hits1 = 0; Next(0); return;
        }
        const int32 Ph = R->OrchidSub;
        if (Ph == 0)
        {
            if (T < 3.0) return;
            Report(TEXT("hall_spot"));
            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TOWER_TEST life=%d hub=%s orb=%s crystals=%d climbs=%d"), Tl ? 1 : 0, *Hub.ToCompactString(), *Ly.Orb.ToCompactString(), Ly.Crystals.Num(), Ly.Climbs.Num());
            Check(Tl != nullptr, TEXT("tower_life_built"));
            Check(Chuck->GetCharacterMovement()->IsMovingOnGround() && FMath::Abs(Feet) < 30.f, TEXT("tower_hall_floor"));
            {   // (2026-12-14) the user's "Wizard's Tower in the Clouds" in the tower (the Feywild's music zone 5)
                const ADockGameMode* M = Chuck->GetWorld()->GetAuthGameMode<ADockGameMode>(); const int32 Region = M ? M->GetMusicRegion() : -1;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TOWER_MUSIC region=%d"), Region); Check(Region == 55, TEXT("tower_music"));
            }
            Shot(TEXT("Tower_HallSpot"));
            Next(1); return;
        }
        if (Ph == 1)   // in at the floor: caught and held off it
        {
            if (!Chuck->IsInVortex()) { if (T < 30.0) { Hold((Hub - C).GetSafeNormal2D()); if (FMath::Fmod(T, 1.0) < .021) UE_LOG(LogTemp, Display, TEXT("CHUCK_VORTEX_TEST walk r=%.0f at=%s yaw=%.0f v=%s"), Ra, *C.ToCompactString(), Chuck->GetActorRotation().Yaw, *Chuck->GetVelocity().ToCompactString()); return; } Report(TEXT("not_caught"));
                    {   // (what stops him)
                        FHitResult Hb; FCollisionQueryParams Qb(TEXT("VortexBlock"), false, Chuck);
                        const FVector A = Chuck->GetActorLocation(), B = FeyWorld(FVector(Hub.X, Hub.Y, C.Z));
                        if (Chuck->GetWorld()->SweepSingleByChannel(Hb, A, B, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(15.f, 32.f), Qb))
                            UE_LOG(LogTemp, Display, TEXT("CHUCK_VORTEX_TEST blocked_by=%s/%s at=%s r=%.0f"), Hb.GetActor() ? *Hb.GetActor()->GetName() : TEXT("-"), Hb.GetComponent() ? *Hb.GetComponent()->GetName() : TEXT("-"), *FeyLocal(Hb.ImpactPoint).ToCompactString(), FVector::Dist2D(FeyLocal(Hb.ImpactPoint), Hub));
                    }
                    Check(false, TEXT("vortex_caught_on_floor")); Leave(); return; }
            Hold(FVector::ZeroVector);
            if (R->Hits1 == 0) { R->Hits1 = 2; R->PkT0 = Now; return; }   // (timed from the catch)
            if (T < 2.0) return;   // (in the column a moment)
            Report(TEXT("caught")); Check(Chuck->IsInVortex() && Feet > 15.f && Feet < 120.f, TEXT("vortex_caught_on_floor"));
            R->Hits1 = 0; Next(2); return;
        }
        if (Ph == 2)   // Jump held: up to the study
        {
            Chuck->SetTestVortexLift(1.f);
            if (Feet < FeyTower::StudyFloor + 60.f) { if (T > 15.0 || !Chuck->IsInVortex()) { Report(TEXT("rise_failed")); Check(false, TEXT("vortex_rises")); Leave(); } return; }
            Report(TEXT("at_study")); Check(T < 9.0, TEXT("vortex_rises"));   // (31 m in under 9 s)
            if (R->Hits0 == 0) { Cam(Hub + FVector(-900.f, 500.f, FeyTower::StudyFloor - 600.f), Hub + FVector(0, 0, FeyTower::StudyFloor)); R->Hits0 = 1; }
            Chuck->SetTestVortexLift(0.f); Next(3); return;
        }
        if (Ph == 3)   // let go: he settles and hangs there
        {
            if (T < 0.6) return;
            if (T < 0.7 && R->Hits0 == 1) { Shot(TEXT("Tower_VortexRise")); R->Hits0 = 2; return; }
            if (T < 2.5) return;
            Uncam(); R->Hits0 = 0;
            Report(TEXT("hover")); Check(Chuck->IsInVortex() && FMath::Abs(Chuck->GetVelocity().Z) < 90.f && Feet > FeyTower::StudyFloor - 50.f, TEXT("vortex_hovers"));
            Next(4); return;
        }
        if (Ph == 4)   // the stick out to the study's floor: out of the wind, down onto it
        {
            const FVector Out = (Ly.StudySpot - Hub).GetSafeNormal2D();
            if (T < 1.6) { Hold(Out); return; }
            Hold(FVector::ZeroVector);
            if (!Chuck->GetCharacterMovement()->IsMovingOnGround()) { if (T > 8.0) { Report(TEXT("study_exit_failed")); Check(false, TEXT("vortex_exit_study")); Leave(); } return; }
            if (T < 3.0) return;
            Report(TEXT("on_study")); Check(!Chuck->IsInVortex() && FMath::Abs(Feet - FeyTower::StudyFloor) < 40.f && Ra > FeyTower::HoleR, TEXT("vortex_exit_study"));
            Shot(TEXT("Tower_StudyFromHole"));
            Next(20); return;
        }
        if (Ph == 5)   // back into the opening on foot: he drops in and the wind catches the fall
        {
            if (!Chuck->IsInVortex()) { if (T < 30.0) { Hold((Hub - C).GetSafeNormal2D()); return; } Report(TEXT("fall_not_caught")); Check(false, TEXT("vortex_catches_fall")); Leave(); return; }
            Hold(FVector::ZeroVector);
            if (R->Hits1 == 0) { R->Hits1 = 1; R->PkS0 = Feet; R->PkT0 = Now; return; }
            if (T < 2.0) return;
            Report(TEXT("fall_caught")); Check(Feet > R->PkS0 - 600.f && Chuck->GetVelocity().Z > -200.f, TEXT("vortex_catches_fall"));
            R->Hits1 = 0; Next(6); return;
        }
        if (Ph == 6)   // Roll held: down to the hall
        {
            Chuck->SetTestVortexLift(-1.f);
            if (Feet > 160.f) { if (T > 15.0 || !Chuck->IsInVortex()) { Report(TEXT("sink_failed")); Check(false, TEXT("vortex_sinks")); Leave(); } return; }
            Report(TEXT("at_hall")); Check(T < 9.0, TEXT("vortex_sinks"));
            if (const AFeyZephyros* Z = Tl ? Tl->GetZephyros() : nullptr)   // (he let Chuck go once he was in the wind)
            { UE_LOG(LogTemp, Display, TEXT("CHUCK_ZEPHYROS_TEST lets_go state=%s kneel=%.2f"), Z->GetStateName(), Z->GetKneel()); Check(Z->GetState() != AFeyZephyros::EState::Notice, TEXT("zephyros_lets_go")); }
            Chuck->SetTestVortexLift(0.f); Next(7); return;
        }
        if (Ph == 7)
        {
            if (T < 1.5) return;   // (settles at the column's foot)
            const FVector Out = (Ly.HallSpot - Hub).GetSafeNormal2D();
            if (T < 3.5) { Hold(Out); return; }
            Hold(FVector::ZeroVector);
            if (!Chuck->GetCharacterMovement()->IsMovingOnGround()) { if (T > 9.0) { Report(TEXT("hall_exit_failed")); Check(false, TEXT("vortex_exit_hall")); Leave(); } return; }
            if (T < 4.5) return;
            Report(TEXT("on_hall")); Check(!Chuck->IsInVortex() && FMath::Abs(Feet) < 30.f, TEXT("vortex_exit_hall"));
            Next(8); return;
        }
        if (Ph == 8)   // back in, and up the whole way to the Aerie
        {
            if (!Chuck->IsInVortex()) { if (T < 30.0) { Hold((Hub - C).GetSafeNormal2D()); return; } Report(TEXT("not_caught_again")); Check(false, TEXT("vortex_to_aerie")); Leave(); return; }
            Hold(FVector::ZeroVector); Chuck->SetTestVortexLift(1.f);
            if (Feet < FeyTower::AerieFloor + 60.f) { if (T > 25.0) { Report(TEXT("aerie_rise_failed")); Check(false, TEXT("vortex_to_aerie")); Leave(); } return; }
            Report(TEXT("at_aerie")); Check(T < 16.0, TEXT("vortex_to_aerie"));   // (55 m: not tedious)
            Chuck->SetTestVortexLift(0.f); Next(9); return;
        }
        if (Ph == 9)
        {
            if (T < 1.0) return;
            if (T < 1.1 && Feet > FeyTower::AerieFloor + 400.f) { Report(TEXT("above_top")); Check(false, TEXT("vortex_top_held")); }
            const FVector Out = (Ly.AerieSpot - Hub).GetSafeNormal2D();
            if (T < 2.8) { Hold(Out); return; }
            Hold(FVector::ZeroVector);
            if (!Chuck->GetCharacterMovement()->IsMovingOnGround()) { if (T > 9.0) { Report(TEXT("aerie_exit_failed")); Check(false, TEXT("vortex_exit_aerie")); Leave(); } return; }
            if (T < 4.0) return;
            Report(TEXT("on_aerie")); Check(!Chuck->IsInVortex() && FMath::Abs(Feet - FeyTower::AerieFloor) < 40.f, TEXT("vortex_exit_aerie"));
            Shot(TEXT("Tower_AerieFromHole"));
            Next(30); return;
        }
        // (2026-12-06) Zephyros: he notices Chuck coming near on the study's floor, turns, bends down with his hand open and
        // speaks the 2D game's first panels; he lets him go once he has gone (checked after the sink, Ph 6).
        if (Ph == 20)
        {
            AFeyZephyros* Z = Tl ? Tl->GetZephyros() : nullptr;
            if (!Z || !Z->HasRig()) { Check(false, TEXT("zephyros_built")); Next(5); return; }
            const FVector Zf = FeyLocal(Z->GetActorLocation());
            if (R->Hits0 == 0)
            {
                UE_LOG(LogTemp, Display, TEXT("CHUCK_ZEPHYROS_TEST built height=%.0f state=%s at=%s"), Z->GetHeight(), Z->GetStateName(), *Zf.ToCompactString());
                Check(true, TEXT("zephyros_built"));
                Check(FMath::Abs(Z->GetHeight() - AFeyZephyros::TargetHeight) < 20.f, TEXT("zephyros_30ft"));
                Check(Z->GetState() == AFeyZephyros::EState::Work, TEXT("zephyros_at_work"));
                // Set down beside him (out of his reach), on clear floor: of two places either side, the first whose floor is the study's.
                const FVector U = (Hub - Zf).GetSafeNormal2D(), Tg(-U.Y, U.X, 0.f);
                for (const float Sg : {-1.f, 1.f})
                {
                    const FVector P = Zf + U * 420.f + Tg * (Sg * 600.f);
                    FHitResult Hf; FCollisionQueryParams Qf(TEXT("ZephSpot"), false, Chuck);
                    if (Chuck->GetWorld()->LineTraceSingleByChannel(Hf, FeyWorld(P + FVector(0, 0, 300.f)), FeyWorld(P - FVector(0, 0, 100.f)), ECC_Visibility, Qf)
                        && FMath::Abs(FeyLocal(Hf.ImpactPoint).Z - Zf.Z) < 15.f)
                    { Chuck->ResetAtLocation(FeyWorld(FVector(P.X, P.Y, Zf.Z + Stand + 4.f))); R->Hits0 = 1; break; }
                }
                if (R->Hits0 == 0) { Check(false, TEXT("zephyros_approach_spot")); Next(5); return; }
                R->PkT0 = Now; return;
            }
            if (T < 1.5) return;
            Check(Chuck->GetCharacterMovement()->IsMovingOnGround(), TEXT("zephyros_approach_spot"));
            R->Hits0 = 0; R->Hits1 = 0; Next(21); return;
        }
        if (Ph == 21)   // (2026-12-07, the user) walking right up to him on the floor: he pays no heed
        {
            AFeyZephyros* Z = Tl ? Tl->GetZephyros() : nullptr;
            if (!Z) { Next(5); return; }
            const FVector Zf = FeyLocal(Z->GetActorLocation());
            const float D = static_cast<float>(FVector::Dist2D(C, Zf));
            if (R->Hits1 == 0)
            {
                if (D > 330.f && T < 20.0) { Hold((Zf - C).GetSafeNormal2D()); return; }
                Hold(FVector::ZeroVector); R->Hits1 = 1; R->PkT0 = Now; return;
            }
            if (T < 4.0) return;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_ZEPHYROS_TEST floor d=%.0f state=%s notices=%d"), D, Z->GetStateName(), Z->GetNotices());
            Check(D < 450.f && Z->GetState() == AFeyZephyros::EState::Work && Z->GetNotices() == 0, TEXT("zephyros_ignores_floor"));
            R->Hits1 = 0; Next(24); return;
        }
        // (2026-12-07, the user: landing on his table from the vortex is how he is met) Into the wind at the study, hovering a little
        // over the desk's height; Jump held and out toward the desk's corner (clear of him): flung onto it, and he notices.
        if (Ph == 24 || Ph == 25)
        {
            const bool bDesk = Ph == 24;
            const float S0 = FeyTower::StudyFloor;
            const FVector Fc = Ly.Face;
            const FVector DeskY = FQuat(FRotator(0.f, Ly.DeskYaw, 0.f)).RotateVector(FVector(0, 1, 0));
            // the desk's end clear of him; the first shelf (6.1 m) between two ladders (Th 198)
            const FVector ShelfDir = FQuat(FVector::UpVector, FMath::DegreesToRadians(198.f)).RotateVector(Fc);
            const FVector Target = bDesk ? Ly.DeskC + DeskY * (Ly.DeskHalf.Y - 70.f) : Hub + ShelfDir * (FeyTower::StudyR - 140.f) + FVector(0, 0, S0 + 610.f);
            const float Lev = static_cast<float>(Target.Z - Hub.Z);
            const TCHAR* Name = bDesk ? TEXT("vortex_fling_to_desk") : TEXT("vortex_fling_to_shelf");
            if (R->Hits1 == 0)
            {
                Chuck->SetTestVortexLift(0.f);
                Chuck->ResetAtLocation(FeyWorld(FVector(Hub.X, Hub.Y, Hub.Z + Lev + 120.f + Stand)));
                R->Hits1 = 1; R->PkT0 = Now; return;
            }
            if (R->Hits1 == 1)   // caught, hovering
            {
                Hold(FVector::ZeroVector);
                if (T < 1.5) return;
                if (!Chuck->IsInVortex()) { Report(TEXT("fling_not_caught")); Check(false, Name); R->Hits1 = 9; R->PkT0 = Now; return; }
                R->PkS0 = static_cast<float>(Chuck->GetVortexFlings()); R->Hits1 = 2; R->PkT0 = Now; return;
            }
            if (R->Hits1 == 2)   // out toward it, Jump held at the edge
            {
                const FVector Dir = (Target - C).GetSafeNormal2D();
                if (Chuck->IsInVortex())
                {
                    Hold(Dir); Chuck->SetTestVortexLift(Ra > AFeyTowerLife::ColumnR - 40.f ? 1.f : 0.f);
                    if (T > 6.0) { Report(TEXT("fling_stuck")); Check(false, Name); R->Hits1 = 9; R->PkT0 = Now; }
                    return;
                }
                Hold(FVector::ZeroVector); Chuck->SetTestVortexLift(0.f, false);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_VORTEX_TEST fling_out flings=%d at=%s feet=%.0f lev=%.0f"), Chuck->GetVortexFlings(), *C.ToCompactString(), Feet, Lev);
                R->Hits1 = 3; R->PkT0 = Now; return;
            }
            if (R->Hits1 == 3)   // landed (or caught the shelf's edge and climbed)
            {
                const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround();
                if (!bGround && T < 7.0) return;
                if (T < 1.0) return;
                const bool bOn = bDesk ? FeyTowerInside::OnDesk(C - FVector(0, 0, Stand), 10.f) : FMath::Abs(Feet - (S0 + 610.f)) < 40.f && Ra > FeyTower::StudyR - 200.f;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_VORTEX_TEST %s on=%d ground=%d feet=%.0f r=%.0f flings=%d gait=%s at=%s"), Name, bOn ? 1 : 0, bGround ? 1 : 0, Feet, Ra,
                    Chuck->GetVortexFlings() - FMath::RoundToInt(R->PkS0), Chuck->GetGaitName(), *C.ToCompactString());
                Check(bOn && bGround && Chuck->GetVortexFlings() > FMath::RoundToInt(R->PkS0), Name);
                if (!bDesk) Shot(TEXT("Tower_ShelfFromVortex"));
                R->Hits1 = 9; R->PkT0 = Now; return;
            }
            // the desk: set on it if the fling missed, and he notices; the shelf: back to the study's spot, on to the walk-in
            if (!bDesk) { R->Hits1 = 0; Chuck->ResetAtLocation(FeySpotWorld(SpotOf(TEXT("FeyTowerStudy")))); Next(5); return; }
            AFeyZephyros* Z = Tl ? Tl->GetZephyros() : nullptr;
            if (!Z) { R->Hits1 = 0; Next(5); return; }
            if (R->Hits1 == 9 && !FeyTowerInside::OnDesk(C - FVector(0, 0, Stand), 10.f)) { Chuck->ResetAtLocation(FeyWorld(Target + FVector(0, 0, Stand + 6.f))); R->Hits1 = 10; return; }
            if (Z->GetState() != AFeyZephyros::EState::Notice)
            {
                if (T < 6.0) return;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_ZEPHYROS_TEST not_noticed_on_desk state=%s"), Z->GetStateName());
                Check(false, TEXT("zephyros_notices_on_desk")); R->Hits1 = 0; Next(25); return;
            }
            const FVector Zf = FeyLocal(Z->GetActorLocation());
            UE_LOG(LogTemp, Display, TEXT("CHUCK_ZEPHYROS_TEST noticed_on_desk t=%.1f"), T);
            Check(T < 2.5, TEXT("zephyros_notices_on_desk"));
            {   // from the room's side, both of them in it
                const FVector In = (Hub - Zf).GetSafeNormal2D(), Sd(-In.Y, In.X, 0.f);
                Cam(Zf + In * 900.f + Sd * (FVector::DotProduct(C - Zf, Sd) > 0.f ? 650.f : -650.f) + FVector(0, 0, 520.f), (C + FeyLocal(Z->GetHead())) * .5f);
            }
            R->Hits1 = 0; Next(22); return;
        }
        if (Ph == 22)   // his lines, bent down to him with his hand open
        {
            AFeyZephyros* Z = Tl ? Tl->GetZephyros() : nullptr;
            if (!Z) { Uncam(); Next(5); return; }
            Hold(FVector::ZeroVector);
            FString Who, Tx;
            if (AFeyZephyros::GetSubtitle(Who, Tx))
                R->Hits1 |= Tx == TEXT("Hello little friend!") ? 1 : Tx == TEXT("...") ? 2 : Tx == TEXT("Yes... YES!") ? 4 : 0;
            if (T > 2.4 && T < 2.43) Shot(TEXT("Tower_ZephyrosHello"));
            if (T > 8.0 && T < 8.03) Shot(TEXT("Tower_ZephyrosYes"));
            if (T > 5.6 && T < 6.4)   // (2026-12-08, the user: the beard stuck through his back) bent down, from behind him
            {
                const FVector Hd = FeyLocal(Z->GetHead()), To = (C - Hd).GetSafeNormal2D(), Sd(-To.Y, To.X, 0.f);
                Cam(Hd - To * 650.f + Sd * 250.f + FVector(0, 0, 120.f), Hd - FVector(0, 0, 150.f));
                if (T > 6.2 && T < 6.23) Shot(TEXT("Tower_ZephyrosBack"));
                R->Hits2 = FMath::Min<int32>(R->Hits2 == 0 ? 100000 : R->Hits2, FMath::RoundToInt(Z->GetBeardClear()));
            }
            if (T > 8.6 && T < 9.4)   // (2026-12-07) his face close, against the user's reference (References/Feywild/zephyros-face.jpg)
            {
                const FVector Hd = FeyLocal(Z->GetHead()), To = (C - Hd).GetSafeNormal2D();
                const FVector Sd(-To.Y, To.X, 0.f);
                Cam(Hd + To * 330.f + Sd * 110.f + FVector(0, 0, -150.f), Hd + FVector(0, 0, -30.f));   // (below his bowed face, clear of the candle)
                if (T > 9.2 && T < 9.23) Shot(TEXT("Tower_ZephyrosFace"));
            }
            if (T > 9.5 && T < 10.4)   // (2026-12-07) his cloud hair from the side: the receding line (References/Feywild/zephyros-cloud-hair.png)
            {
                const FVector Hd = FeyLocal(Z->GetHead()), To = (C - Hd).GetSafeNormal2D(), Sd(-To.Y, To.X, 0.f);
                Cam(Hd + Sd * 420.f + To * 160.f + FVector(0, 0, 40.f), Hd + FVector(0, 0, 30.f));
                if (T > 10.2 && T < 10.23) Shot(TEXT("Tower_ZephyrosCloud"));
            }
            if (T < 10.5) return;
            const float FloorZ = static_cast<float>(Z->GetActorLocation().Z);
            const FVector Hd = Z->GetHead(), Hn = Z->GetHand();
            UE_LOG(LogTemp, Display, TEXT("CHUCK_ZEPHYROS_TEST lines=%d subs=%d kneel=%.2f head=%.0f hand=%.0f hand_to_chuck=%.0f"), Z->GetLinesSpoken(), R->Hits1, Z->GetKneel(),
                Hd.Z - FloorZ, Hn.Z - FloorZ, FVector::Dist2D(Hn, Chuck->GetActorLocation()));
            Check(Z->GetLinesSpoken() == 3 && R->Hits1 == 7, TEXT("zephyros_speaks"));
            Check(Z->GetKneel() > .7f && Hd.Z - FloorZ < Z->GetHeight() - 120.f, TEXT("zephyros_bends_down"));
            UE_LOG(LogTemp, Display, TEXT("CHUCK_ZEPHYROS_BEARD clear_bent=%d clear_now=%.0f tilt=%.0f"), R->Hits2, Z->GetBeardClear(), Z->GetBeardTilt());
            Check(R->Hits2 > 0 && R->Hits2 < 100000 && Z->GetBeardClear() > 0.f, TEXT("zephyros_beard_in_front"));
            Check(Hn.Z - FloorZ < 480.f && FVector::Dist2D(Hn, Chuck->GetActorLocation()) < 320.f, TEXT("zephyros_hand_out"));
            Uncam();
            R->Hits1 = 0; R->Hits2 = 0; Next(25); return;   // (then the shelf fling, and back to the study's spot for the walk into the wind)
        }
        // (2026-12-06) The griffons: four lying in their nests, two flying round outside; one warns, strikes and settles.
        if (Ph == 30)
        {
            if (!Tl) { Next(10); return; }
            int32 Nested = 0, Flying = 0, Rigged = 0, Lying = 0;
            AFeyGriffon* G0 = nullptr;
            for (AFeyGriffon* G : Tl->GetGriffons())
            {
                if (!IsValid(G)) continue;
                Rigged += G->HasRig(); if (G->IsFlying()) ++Flying; else { ++Nested; Lying += G->GetBackHeight() < 115.f; if (!G0) G0 = G; }
                UE_LOG(LogTemp, Display, TEXT("CHUCK_GRIFFON_TEST griffon fly=%d state=%s back=%.0f at=%s"), G->IsFlying() ? 1 : 0, G->GetStateName(), G->GetBackHeight(), *FeyLocal(G->GetActorLocation()).ToCompactString());
            }
            Check(Nested == 4 && Flying == 2 && Rigged == 6, TEXT("griffons_built"));
            Check(Lying == 4, TEXT("griffons_lie_in_nests"));
            if (!G0) { Next(10); return; }
            // beside the first nest, outside its warning
            const FVector Nc = FeyLocal(G0->GetNest()), U = (Nc - Hub).GetSafeNormal2D(), Tg(-U.Y, U.X, 0.f);
            Chuck->ResetAtLocation(FeyWorld(FVector(Nc.X, Nc.Y, Nc.Z) + Tg * (G0->WarnRadius() + 260.f) + FVector(0, 0, Stand + 4.f)));
            Chuck->SetSanity(AChuckCharacter::MaxSanity);
            R->Hits0 = 0; R->Hits1 = 0; Next(31); return;
        }
        if (Ph == 31)   // up to the nest: the warning, then the strike
        {
            AFeyGriffon* G0 = nullptr; if (Tl) for (AFeyGriffon* G : Tl->GetGriffons()) if (IsValid(G) && !G->IsFlying()) { G0 = G; break; }
            if (!G0) { Next(10); return; }
            if (T < 2.0) { Hold(FVector::ZeroVector); return; }
            if (T < 2.03) { Check(G0->GetState() == AFeyGriffon::EState::Rest, TEXT("griffon_calm_at_distance")); Cam(FeyLocal(G0->GetNest()) + (C - FeyLocal(G0->GetNest())).GetSafeNormal2D() * 700.f + FVector(0, 0, 320.f), FeyLocal(G0->GetNest()) + FVector(0, 0, 120.f)); }
            const float D = static_cast<float>(FVector::Dist2D(Chuck->GetActorLocation(), G0->GetNest()));
            if (G0->GetWarnings() > 0 && R->Hits0 == 0) { R->Hits0 = 1; R->PkS0 = D; UE_LOG(LogTemp, Display, TEXT("CHUCK_GRIFFON_TEST warned d=%.0f"), D); Shot(TEXT("Tower_GriffonWarn")); }
            if (G0->GetHits() == 0)
            {
                if (T < 24.0) { Hold(D > 120.f ? FVector((G0->GetNest() - Chuck->GetActorLocation()).GetSafeNormal2D()) : FVector::ZeroVector); return; }
                UE_LOG(LogTemp, Display, TEXT("CHUCK_GRIFFON_TEST no_hit d=%.0f state=%s strikes=%d"), D, G0->GetStateName(), G0->GetStrikes());
            }
            Hold(FVector::ZeroVector);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_GRIFFON_TEST struck d=%.0f strikes=%d hits=%d sanity=%d warned_at=%.0f"), D, G0->GetStrikes(), G0->GetHits(), Chuck->GetSanity(), R->PkS0);
            Check(R->Hits0 == 1 && R->PkS0 <= G0->WarnRadius() + 20.f && R->PkS0 > G0->StrikeRadius(), TEXT("griffon_warns_first"));
            Check(G0->GetHits() >= 1 && Chuck->GetSanity() <= AChuckCharacter::MaxSanity - 1, TEXT("griffon_strikes"));
            Next(32); return;
        }
        if (Ph == 32)   // away again: it settles back down
        {
            AFeyGriffon* G0 = nullptr; if (Tl) for (AFeyGriffon* G : Tl->GetGriffons()) if (IsValid(G) && !G->IsFlying()) { G0 = G; break; }
            if (!G0) { Uncam(); Next(10); return; }
            if (T < 0.8) return;   // (the knock back)
            const float D = static_cast<float>(FVector::Dist2D(Chuck->GetActorLocation(), G0->GetNest()));
            if (G0->GetState() != AFeyGriffon::EState::Rest || T < 6.0)
            {
                if (T < 20.0) { Hold(D < G0->WarnRadius() + 300.f ? FVector((Chuck->GetActorLocation() - G0->GetNest()).GetSafeNormal2D()) : FVector::ZeroVector); return; }
            }
            Hold(FVector::ZeroVector);
            // (2026-12-07) The still a frame after the camera is placed, and the view given back a frame after the still:
            // taken in the frame the view went back, it showed his own view.
            const FVector Nl = FeyLocal(G0->GetNest());
            if (R->Hits0 < 5)
            {
                UE_LOG(LogTemp, Display, TEXT("CHUCK_GRIFFON_TEST settles state=%s d=%.0f back=%.0f"), G0->GetStateName(), D, G0->GetBackHeight());
                Check(G0->GetState() == AFeyGriffon::EState::Rest, TEXT("griffon_settles")); Check(G0->Heard > 0, TEXT("griffon_heard_in_the_aerie"));
                Cam(Nl + (C - Nl).GetSafeNormal2D() * 480.f + FVector(0, 0, 230.f), Nl + FVector(0, 0, 60.f));
                R->Hits0 = 5; R->PkS0 = static_cast<float>(T); return;
            }
            if (R->Hits0 == 5) { if (T < R->PkS0 + .25f) return; Shot(TEXT("Tower_GriffonRest")); R->Hits0 = 6; R->PkS0 = static_cast<float>(T); return; }
            if (T < R->PkS0 + .3f) return;
            Uncam(); Chuck->SetSanity(AChuckCharacter::MaxSanity);
            R->Hits0 = 0; Next(33); return;
        }
        if (Ph == 33)   // the flyers: going round outside, under the hat
        {
            AFeyGriffon* F = nullptr; if (Tl) for (AFeyGriffon* G : Tl->GetGriffons()) if (IsValid(G) && G->IsFlying()) { F = G; break; }
            if (!F) { Next(10); return; }
            const FVector P = FeyLocal(F->GetActorLocation());
            if (R->Hits0 == 0) { R->Hits0 = 1; R->PkS0 = static_cast<float>(FMath::Atan2(P.Y - Hub.Y, P.X - Hub.X)); return; }
            if (R->Hits0 == 2) { if (T < 2.9) return; Uncam(); R->Hits0 = 0; Next(10); return; }   // (the view back a frame after the still)
            if (T < 1.5) return;
            const float A1 = static_cast<float>(FMath::Atan2(P.Y - Hub.Y, P.X - Hub.X));
            const float Moved = FMath::Abs(FMath::FindDeltaAngleRadians(R->PkS0, A1)), Rf = static_cast<float>(FVector::Dist2D(P, Hub)), Up = static_cast<float>(P.Z - Hub.Z);
            const FVector Out = (P - Hub).GetSafeNormal2D();
            Cam(Hub + Out * (FeyTower::AerieR - 150.f) + FVector(0, 0, FMath::Min(Up - 120.f, FeyTower::HatBase - 150.f)), P);   // (near its height: from the floor it was seen from under)
            if (T < 2.6) return;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_GRIFFON_TEST flyer r=%.0f up=%.0f moved=%.2frad"), Rf, Up, Moved);
            Check(Moved > .2f && Rf > FeyTower::AerieEdge + 600.f && Up > FeyTower::AerieFloor && Up < FeyTower::HatBase, TEXT("griffons_fly_round"));
            Shot(TEXT("Tower_GriffonFly")); R->Hits0 = 2; return;
        }
        if (Ph == 10)   // stills: the hall, the curtain, the study, the Aerie, the vortex from the hall's floor
        {
            static const TCHAR* Names[] = {TEXT("Tower_Hall"), TEXT("Tower_HallUp"), TEXT("Tower_Curtain"), TEXT("Tower_Study"), TEXT("Tower_StudyShelves"), TEXT("Tower_Aerie"), TEXT("Tower_VortexUp"), TEXT("Tower_ZephyrosDesk")};
            const int32 I = R->Hits0;
            if (I >= int32(UE_ARRAY_COUNT(Names))) { Leave(); return; }
            const FVector Fc = Ly.Face, Sd(-Fc.Y, Fc.X, 0.f);
            const float S0 = FeyTower::StudyFloor, A0 = FeyTower::AerieFloor;
            switch (I)
            {
            case 0: Cam(Hub + Fc * 1250.f + Sd * 300.f + FVector(0, 0, 160.f), Hub - Fc * 400.f + FVector(0, 0, 700.f)); break;
            case 1: Cam(Hub + Fc * 1100.f - Sd * 400.f + FVector(0, 0, 90.f), Hub + FVector(0, 0, 2400.f)); break;
            case 2: Cam(Hub + Fc * (FeyTower::PorchOut + 1100.f) + FVector(0, 0, 260.f), Hub + Fc * FeyTower::HallApothem + FVector(0, 0, 300.f)); break;
            case 3: Cam(Hub + Fc * 950.f - Sd * 150.f + FVector(0, 0, S0 + 450.f), Hub - Fc * 700.f + Sd * 400.f + FVector(0, 0, S0 + 250.f)); break;
            case 4: Cam(Hub + Fc * 700.f + FVector(0, 0, S0 + 120.f), Hub - Fc * 1300.f + FVector(0, 0, S0 + 1200.f)); break;
            case 5: Cam(Hub + Fc * 800.f + Sd * 500.f + FVector(0, 0, A0 + 250.f), Hub - Fc * 800.f + FVector(0, 0, A0 + 500.f)); break;
            case 6: Cam(Hub + Fc * 700.f + FVector(0, 0, 60.f), Hub + FVector(0, 0, 4000.f)); break;
            default: { const FVector Zf = Ly.Zephyros, U = (Hub - Zf).GetSafeNormal2D(); Cam(Zf + U * 1150.f + FVector(-U.Y, U.X, 0.f) * 450.f + FVector(0, 0, 520.f), Zf + FVector(0, 0, 450.f)); break; }
            }
            if (T < 1.2) return;
            Shot(Names[I]); ++R->Hits0; R->PkT0 = Now; return;
        }
        Leave(); return;
    }
}

void ReviewFeyMap(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    UWorld* World = Owner->GetWorld();
    auto R = MakeShared<FRun>();
    FString Mode; FParse::Value(FCommandLine::Get(), TEXT("ChuckFeyMapTest="), Mode);
    R->bShort = Mode == TEXT("short"); R->bStillsOnly = Mode == TEXT("stills") || Mode == TEXT("cracks") || Mode == TEXT("life"); R->bCracks = Mode == TEXT("cracks"); R->bLife = Mode == TEXT("life");
    AFeyLife::bCalm = !R->bLife;   // (the walker crosses orchids and moths: they do not hurt him then)
    auto* PC = Cast<APlayerController>(Chuck->GetController());
    if (PC) { PC->ConsoleCommand(TEXT("t.MaxFPS 60")); Chuck->DisableInput(PC); }

    // The route: the shore, the slice's path west, then every threshold, ending in the maze's heart.
    {
        TArray<FVector> Shore; const FVector S = Fey::ShoreSpot(); Shore.Add(S);
        for (float X = 4200.f; X >= -2200.f; X -= 700.f) Shore.Add(FVector(X, Fey::PathY(X), Fey::Ground(X, Fey::PathY(X))));
        AddLeg(*R, TEXT("slice"), Shore);
        In(*R, Riverbank, -3, 0);
    }
    Way(*R, 0, true); In(*R, Orchard, 0, R->bShort ? -1 : 1);
    if (R->bStillsOnly) { R->Points.Reset(); R->PointLeg.Reset(); }
    if (!R->bShort && !R->bStillsOnly)
    {
        Way(*R, 1, true); In(*R, Crossroads, 1, 2); Way(*R, 2, false); In(*R, Orchard, 2, 1); Way(*R, 1, true);
        In(*R, Crossroads, 1, 3); Way(*R, 3, true); In(*R, LilyMere, 3, 4); Way(*R, 4, false);
        // (2026-11-28, docs/regions/FEYWILD-DEEPWOOD-ROUTE.md) The one way on: the Crossroads, Dense Wood 1, the Deepwood,
        // Dense Wood 2, Highmeadow, the maze; each dense wood walked back to its start and on again, so each threshold is
        // crossed both ways.
        In(*R, Crossroads, 4, 5); Way(*R, 5, true); In(*R, DenseWood1, 5, 6); Way(*R, 6, true);
        In(*R, Deepwood, 6, -2); In(*R, Deepwood, -2, 6); Way(*R, 6, false); In(*R, DenseWood1, 6, -1); In(*R, DenseWood1, -1, 6); Way(*R, 6, true);
        In(*R, Deepwood, 6, -1); In(*R, Deepwood, -1, 7); Way(*R, 7, true); In(*R, DenseWood2, 7, 8); Way(*R, 8, true);
        In(*R, Highmeadow, 8, -1); In(*R, Highmeadow, -1, 8); Way(*R, 8, false); Way(*R, 8, true);
        In(*R, Highmeadow, 8, -2); In(*R, Highmeadow, -2, 9); Way(*R, 9, true); In(*R, Maze, 9, -1);
    }
    float Length = 0; for (int32 I = 1; I < R->Points.Num(); ++I) Length += FVector::Dist2D(R->Points[I], R->Points[I - 1]);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MAP_ROUTE points=%d legs=%d length_m=%.0f short=%d"), R->Points.Num(), R->LegNames.Num(), Length / 100.f, R->bShort);

    R->Start = R->Last = FPlatformTime::Seconds();
    Owner->GetWorldTimerManager().SetTimer(R->Timer, [Owner, Chuck, R, PC, Failures]()
    {
        UWorld* W = Owner->GetWorld();
        const double Now = FPlatformTime::Seconds(); R->Last = Now;
        // Once a frame (the timer can run more than once in one): the frame's real time and the GPU's.
        if (R->bFinished || GFrameCounter == R->Frame) return; R->Frame = GFrameCounter;
        const double FrameMs = FApp::GetDeltaTime() * 1000., GpuMs = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
        const double Since = Now - R->PhaseStart;
        auto Done = [&](int32 Fails)
        {
            R->bFinished = true;   // (the timer runs on, doing nothing: it is not cleared from inside itself)
            FTimerHandle Quit; Owner->GetWorldTimerManager().SetTimer(Quit, [Fails]() { FPlatformMisc::RequestExitWithStatus(false, Fails ? 1 : 0); }, 2.f, false);
        };
        // ---- 0: Chult's landing, for the baseline
        if (R->Phase == 0)
        {
            if (R->PhaseStart == 0) { R->PhaseStart = Now; return; }
            if (Since > 2.f) { R->Chult.Ms += FrameMs; R->Chult.Gpu += GpuMs; R->Chult.Worst = FMath::Max(R->Chult.Worst, FrameMs); ++R->Chult.Frames; }
            if (Since < 8.f) return;
            R->ChultMem = MemMb();
            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MAP_BASELINE chult_ms=%.2f gpu_ms=%.2f worst_ms=%.1f mem_mb=%.0f"), R->Chult.Ms / FMath::Max(1, R->Chult.Frames), R->Chult.Gpu / FMath::Max(1, R->Chult.Frames), R->Chult.Worst, R->ChultMem);
            R->BeforeMem = R->ChultMem;
            AFeywildSetting::Enter(W);
            AFeyMap* Map = AFeyMap::Ensure(W); Map->LoadNow(Riverbank);
            Chuck->ResetAtLocation(FeywildArrival()); Chuck->SetActorRotation(FRotator(0, FeywildArrivalYaw(), 0)); Chuck->Recenter();
            if (PC) PC->ConsoleCommand(R->bShort ? TEXT("slomo 2") : TEXT("slomo 2.5"));
            R->Phase = 1; R->PhaseStart = Now; R->LastGain = W->GetTimeSeconds(); R->Prev = Chuck->GetActorLocation();
            return;
        }
        AFeyMap* Map = AFeyMap::Get(W);
        // ---- 1: the walk
        if (R->Phase == 1)
        {
            if (Since < 2.f) return;
            const FVector P = Chuck->GetActorLocation(), L = FeyLocal(P);
            R->Walked += FVector::Dist2D(P, R->Prev); R->Prev = P;
            int32 D = DistrictAt(L.X, L.Y); float T; const bool bWay = D < 0 && ThresholdAt(L, T) >= 0;
            FStat& S = bWay ? R->Cross : R->Fey[D < 0 ? Districts : D];
            S.Ms += FrameMs; S.Gpu += GpuMs; S.Worst = FMath::Max(S.Worst, FrameMs); ++S.Frames;
            if (D != R->MusicD) { R->MusicD = D; R->MusicSince = Now; }
            if (D >= 0 && !bWay && Now - R->MusicSince > 9.)
            {
                // the tracks by zone (0 main and its alternate, 1 dark, 2 open, 3 maze, 4 the dense woods' two)
                static const int32 ZoneOf[7] = {0, 1, 2, 3, 0, 4, 4};
                const int32 Want = FeyMusicZone(P); int32 Loudest = -1; float Lv = .004f;
                for (int32 I = 0; I < 7; ++I) { const float V = ADockGameMode::FeyLoudNow(I); R->MusicLoud[D][I] += V; if (V > Lv) { Lv = V; Loudest = I; } }
                ++R->MusicFrames[D]; R->MusicWrong[D] += Loudest >= 0 && ZoneOf[Loudest] != Want;
            }
            if (D >= 0 && Map && Map->IsReady(D)) S.MemMb = FMath::Max(S.MemMb, MemMb());
            if (R->Next >= R->Points.Num())
            {
                Chuck->SetRunHeld(false);
                if (PC) PC->ConsoleCommand(TEXT("slomo 1"));
                const double Secs = Now - R->Start;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MAP_WALKED legs=%d walked_m=%.0f seconds=%.0f stuck=%d void=%d late=%d max_loaded=%d worst_ready_s=%.2f missing=%d"),
                    R->LegNames.Num(), R->Walked / 100.f, Secs, R->Stuck, R->Void, Map ? Map->GetLateCount() : -1, Map ? Map->GetMaxLoaded() : -1, Map ? Map->GetWorstReadySeconds() : -1.f, Map ? Map->GetMissing() : -1);
                R->Phase = 2; R->PhaseStart = Now; return;
            }
            FVector Target = R->Points[R->Next]; Target.Z = L.Z;
            const float Dist = FVector::Dist2D(L, Target);
            // The lily pads over the deep water: arrive near each one's middle, and jump for the next from a metre out.
            const bool bPad = IsPad(Target.X, Target.Y);
            if (bPad && Dist < 32.f) { ++R->Next; R->Best = 1e9f; R->LastGain = W->GetTimeSeconds(); R->bJumped = false; return; }
            if (bPad && Dist > 45.f && Dist < 90.f && Chuck->GetCharacterMovement()->IsMovingOnGround() && (IsPad(L.X, L.Y) || !InDeepWater(L.X, L.Y))) Chuck->Jump();
            // (2026-11-23) By a root gap on the maze's way, each point is met closely, so he lines up with the hole and crawls
            // straight through (counted a metre and more short, he cut across at it and stuck on the hedge beside it).
            bool bByGap = false; for (const FMazeGap& G : MazeGaps()) bByGap |= FVector2D::Distance(FVector2D(Target), G.C) < 400.f;
            if (!bPad && Dist < (bByGap ? 35.f : bWay ? 130.f : 210.f)) { ++R->Next; R->Best = 1e9f; R->LastGain = W->GetTimeSeconds(); R->bJumped = false; return; }
            if (Dist < R->Best - 30.f) { R->Best = Dist; R->LastGain = W->GetTimeSeconds(); }
            // (2026-11-26) At one of the Deepwood's crossings, the way on beyond it: over to its far side, as he would climb it
            // (its own steps test the climb).
            { FVector2D Land; if (FeyDeep::WalkerHop(FVector2D(L), FVector2D(Target), Land)) { float Gz = L.Z; GroundAt(Land.X, Land.Y, Gz); UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MAP_CROSSING_HOP at=%s to=%.0f,%.0f"), *L.ToCompactString(), Land.X, Land.Y); Chuck->ResetAtLocation(FeyWorld(FVector(Land.X, Land.Y, Gz + Stand + 8.f))); R->Best = 1e9f; R->LastGain = W->GetTimeSeconds(); return; } }
            const float Stall = W->GetTimeSeconds() - R->LastGain;
            if (Stall > 2.5f && !R->bJumped) { Chuck->Jump(); R->bJumped = true; }
            if (Stall > 6.f)
            {
                ++R->Stuck;
                UE_LOG(LogTemp, Warning, TEXT("CHUCK_FEY_MAP_STUCK leg=%s at=%s toward=%s"), *R->LegNames[R->PointLeg[R->Next]], *L.ToCompactString(), *R->Points[R->Next].ToCompactString());
                Chuck->ResetAtLocation(FeyWorld(R->Points[R->Next] + FVector(0, 0, Stand + 8.f)));
                ++R->Next; R->Best = 1e9f; R->LastGain = W->GetTimeSeconds(); R->bJumped = false; return;
            }
            float Gz; if (GroundAt(L.X, L.Y, Gz) && L.Z < Gz - 250.f)
            {
                ++R->Void; UE_LOG(LogTemp, Warning, TEXT("CHUCK_FEY_MAP_VOID at=%s ground=%.0f"), *L.ToCompactString(), Gz);
                Chuck->ResetAtLocation(FeyWorld(R->Points[R->Next] + FVector(0, 0, Stand + 8.f))); return;
            }
            const FVector Dir = (FeyWorld(Target) - P).GetSafeNormal2D();
            Chuck->SetRunHeld(true); Chuck->SetTestStickWorld(Dir); Chuck->AddMovementInput(Dir, 1.f, true);
            return;
        }
        // ---- 2 (=cracks, 2026-11-21): each threshold looked through, with both its districts standing and with only the one
        // on either side (as when the one behind has been dropped past the bend); stills of the first canyon's leaks.
        // ---- 2 (=life, 2026-11-21): stage 5's first mechanics and hazards, each tried.
        if (R->Phase == 2 && R->bLife)
        {
            auto LifeOf = [&](int32 D) -> AFeyLife* { for (const TWeakObjectPtr<AFeyLife>& P : AFeyLife::All()) if (P.IsValid() && P->GetDistrict() == D) return P.Get(); return nullptr; };
            auto DelightsOf = [&](int32 D) -> AFeyDelights* { for (const TWeakObjectPtr<AFeyDelights>& P : AFeyDelights::All()) if (P.IsValid() && P->GetDistrict() == D) return P.Get(); return nullptr; };
            auto Put = [&](const FVector& L, const FVector& Face) { float Z = L.Z; GroundAt(L.X, L.Y, Z); Chuck->ResetAtLocation(FeyWorld(FVector(L.X, L.Y, Z + Stand + 4.f))); Chuck->SetActorRotation(FRotator(0, Face.Rotation().Yaw, 0)); Chuck->Recenter(); Chuck->SetSanity(AChuckCharacter::MaxSanity); };
            auto Drive = [&](const FVector& Dir) { const FVector Dw = Dir.GetSafeNormal2D(); Chuck->SetRunHeld(true); Chuck->SetTestStickWorld(Dw); Chuck->AddMovementInput(Dw, 1.f, true); };
            auto Check = [&](bool bOk, const TCHAR* What) { R->LifeFails += !bOk; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_CHECK %s ok=%d"), What, bOk); };
            const int32 Step = R->CrackStep;
            {   // (2026-12-08, a developer's shortcut, not used by Verify-Package) CHUCK_FEY_LIFE_TO=75 ends the trial after that step.
                static const int32 To = FCString::Atoi(*FPlatformMisc::GetEnvironmentVariable(TEXT("CHUCK_FEY_LIFE_TO")));
                if (To > 0 && Step > To && Step < 999) { R->CrackStep = 999; R->PhaseStart = Now; return; }
            }
            if (Step == 0)
            {
                // (2026-11-23, a developer's shortcut, not used by Verify-Package) CHUCK_FEY_LIFE_FROM=50 starts at that step.
                const int32 From = FCString::Atoi(*FPlatformMisc::GetEnvironmentVariable(TEXT("CHUCK_FEY_LIFE_FROM")));
                if (From > 0) { R->CrackStep = From; R->PhaseStart = Now; return; }
                Map->LoadNow(Riverbank); R->CrackStep = 1; R->PhaseStart = Now; return;
            }
            AFeyLife* Life = nullptr;
            if (Step < 10) Life = LifeOf(Riverbank); else if (Step < 20) Life = LifeOf(Orchard); else if (Step < 30) Life = LifeOf(LilyMere); else if (Step < 40) Life = LifeOf(Deepwood); else if (Step < 50) Life = LifeOf(Highmeadow); else Life = LifeOf(Maze);
            if (!Life && Step % 10 != 0 && Step < 60) { if (Since > 5.f) { Check(false, TEXT("life_built")); R->CrackStep = (Step / 10 + 1) * 10; } return; }
            auto Shot = [&](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("FeyMap/Life_%s.png"), Name), false, false); };
            // (part two) A free camera on a creature for its still (local eye and aim); Uncam gives the view back to him.
            static TWeakObjectPtr<ACameraActor> GCam;
            auto Cam = [&](const FVector& Eye, const FVector& Aim)
            {
                if (!GCam.IsValid()) GCam = Chuck->GetWorld()->SpawnActor<ACameraActor>();
                if (!GCam.IsValid()) return;
                GCam->GetCameraComponent()->SetFieldOfView(55.f);
                GCam->SetActorLocationAndRotation(FeyWorld(Eye), (Aim - Eye).Rotation());
                if (APlayerController* PC = Chuck->GetWorld()->GetFirstPlayerController()) if (PC->GetViewTarget() != GCam.Get()) PC->SetViewTarget(GCam.Get());
            };
            auto Uncam = [&]() { if (APlayerController* PC = Chuck->GetWorld()->GetFirstPlayerController()) PC->SetViewTarget(Chuck); };
            auto FaceAt = [&](const FVector& L) { const FVector D = (L - FeyLocal(Chuck->GetActorLocation())).GetSafeNormal2D(); if (!D.IsNearlyZero()) { Chuck->SetActorRotation(FRotator(0, D.Rotation().Yaw, 0)); Chuck->Recenter(); } };
            switch (Step)
            {
            case 1:   // the vines shut the nook; the flower opens them
            {
                const FFeyVines& V = Life->GetVines()[0]; const FFeyFlower& F = Life->GetFlowers()[0];
                if (!R->bPlaced) { Put(V.C + FVector(0, 160.f, 0), FVector(0, -1, 0)); R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since < 1.5f) { Drive(FVector(0, -1, 0)); return; }
                Check(FeyLocal(Chuck->GetActorLocation()).Y > V.C.Y + 20.f, TEXT("vines_block"));
                Put(F.Pos + (V.C - F.Pos).GetSafeNormal2D() * 45.f, F.Pos - (F.Pos + (V.C - F.Pos).GetSafeNormal2D() * 45.f));
                FeyScratch(Chuck, Chuck->GetActorLocation(), (FeyWorld(F.Pos) - Chuck->GetActorLocation()).GetSafeNormal2D(), 120.f);
                R->bPlaced = false; R->CrackStep = 2; R->PhaseStart = Now; return;
            }
            case 2:
            {
                if (Since < 4.f) return;
                const FFeyVines& V = Life->GetVines()[0];
                Check(Life->GetFlowers()[0].Open > .95f && V.Up < .05f, TEXT("flower_opens_vines"));
                R->Cigs0 = Chuck->GetCigarettes();
                Put(V.C + FVector(0, 160.f, 0), FVector(0, -1, 0)); R->CrackStep = 3; R->PhaseStart = Now; return;
            }
            case 3:
            {
                const FVector Nook = Life->GetVines()[0].C - FVector(0, 440.f, 0);
                if (Since < 4.f) { Drive(Nook - FeyLocal(Chuck->GetActorLocation())); return; }
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_NOOK at=%s nook=%s"), *FeyLocal(Chuck->GetActorLocation()).ToCompactString(), *Nook.ToCompactString());
                FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("FeyMap/Life_Nook.png"), false, false);
                Check(FVector::Dist2D(FeyLocal(Chuck->GetActorLocation()), Nook) < 260.f, TEXT("walks_into_nook"));
                Check(Chuck->GetCigarettes() > R->Cigs0, TEXT("cigarettes_inside"));
                Map->LoadNow(Orchard); Chuck->ResetAtLocation(FeyCheckpointWorld(Orchard)); R->CrackStep = 10; R->PhaseStart = Now; return;
            }
            case 10: { if (Since < 1.f) return; R->CrackStep = 11; R->bPlaced = false; return; }
            case 11:   // pollen: half speed on the ground in a bed
            {
                const FFeyPollen& Pb = Life->GetPollen()[1]; const FVector Ax = FQuat(FRotator(0, Pb.Yaw, 0)).GetForwardVector(), C0(Pb.C.X, Pb.C.Y, 0.f);
                if (!R->bPlaced) { Put(C0 - Ax * (Pb.R.X + 700.f), Ax); R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since < 6.f)
                {
                    Drive(Ax); const float Sp = Chuck->GetVelocity().Size2D(); const FVector L = FeyLocal(Chuck->GetActorLocation()) - FVector(0, 0, Stand);
                    if (Since > 1.5f && Chuck->GetCharacterMovement()->IsMovingOnGround()) { if (Life->InPollen(L)) { R->SpeedIn += Sp; ++R->SpeedInN; } else if (FVector::Dist2D(L, C0) > Pb.R.X + 150.f) { R->SpeedOut += Sp; ++R->SpeedOutN; } }
                    return;
                }
                const float In = R->SpeedIn / FMath::Max(1, R->SpeedInN), Out = R->SpeedOut / FMath::Max(1, R->SpeedOutN);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_POLLEN out=%.0f in=%.0f samples=%d/%d"), Out, In, R->SpeedOutN, R->SpeedInN);
                Check(R->SpeedInN > 10 && R->SpeedOutN > 10 && In < Out * .65f, TEXT("pollen_slows"));
                R->bPlaced = false; R->CrackStep = 12; R->PhaseStart = Now; return;
            }
            case 12:   // (2026-11-23) an orchid wakes, turns to him off its lane and aims; then a seed, standing in its lane
            {
                const FFeyOrchid& O = Life->GetOrchids()[0];
                const FVector Road(-O.Dir.Y, O.Dir.X, 0.f);
                if (R->OrchidSub == 0)
                {
                    const FVector At = O.Pos + O.Dir * 450.f + Road * 380.f;
                    if (!R->bPlaced) { AFeyLife::bOrchidSure = false; Put(At, O.Pos - At); R->Aimed0 = AFeyLife::OrchidAimed; R->bPlaced = true; R->PhaseStart = Now; return; }
                    if (Since < 4.5f) return;
                    const FVector To = (At - O.Pos).GetSafeNormal2D();
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ORCHID_AIM aimed=%d look_dot=%.2f lane_dot=%.2f"), AFeyLife::OrchidAimed - R->Aimed0, FVector::DotProduct(O.Look.GetSafeNormal2D(), To), FVector::DotProduct(O.Dir, To));
                    Check(AFeyLife::OrchidAimed > R->Aimed0, TEXT("orchid_aims_off_lane"));
                    Check(FVector::DotProduct(O.Look.GetSafeNormal2D(), To) > .9f, TEXT("orchid_turns_to_him"));
                    Shot(TEXT("OrchidAim")); R->OrchidSub = 1; R->bPlaced = false; R->PhaseStart = Now;
                    return;
                }
                if (!R->bPlaced) { AFeyLife::bOrchidSure = true; Put(O.Pos + O.Dir * 450.f, -O.Dir); R->Hits0 = AFeyLife::OrchidHits; R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since < 6.f && AFeyLife::OrchidHits == R->Hits0) return;
                AFeyLife::bOrchidSure = false;
                Check(AFeyLife::OrchidShots > 0 && AFeyLife::OrchidHits > R->Hits0, TEXT("orchid_hits"));
                R->bPlaced = false; R->CrackStep = 13; R->PhaseStart = Now; return;
            }
            case 13:   // (part two) a thorn mite runs at him and bites
            {
                if (Life->GetMites().IsEmpty()) { Check(false, TEXT("mites_built")); R->CrackStep = 14; return; }
                AFeyMite* M = Life->GetMites()[0];
                if (!R->bPlaced) { M->ResetMite(); Put(M->GetLocal() + FVector(220.f, 0, 0), FVector(-1, 0, 0)); R->Hits0 = AFeyMite::Bites; R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since > 1.f && Since < 1.05f) Shot(TEXT("Mite"));
                if (AFeyMite::Bites == R->Hits0 && Since < 6.f) return;
                Check(AFeyMite::Bites > R->Hits0, TEXT("mite_bites"));
                R->bPlaced = false; R->CrackStep = 14; R->PhaseStart = Now; return;
            }
            case 14:   // one scratch kills it
            {
                if (Since < .5f || Life->GetMites().IsEmpty()) { if (Life->GetMites().IsEmpty()) R->CrackStep = 15; return; }
                AFeyMite* M = Life->GetMites()[0]; M->ResetMite();
                const FVector At = M->GetLocal() + FVector(32.f, 0, 0); Put(At, FVector(-1, 0, 0));
                FeyScratch(Chuck, Chuck->GetActorLocation(), FVector(-1, 0, 0), AChuckCharacter::SlashReach);
                Check(M->IsDead(), TEXT("mite_dies"));
                R->bPlaced = false; R->CrackStep = 15; R->PhaseStart = Now; return;
            }
            case 15:   // a still of a living mite, close
            {
                if (Life->GetMites().Num() > 1)
                {
                    const FVector M = Life->GetMites()[1]->GetLocal();
                    Cam(M + FVector(55.f, 40.f, 30.f), M + FVector(0, 0, 6.f));
                    if (Since < 1.5f) return;
                    if (!R->bPlaced) { Shot(TEXT("MiteClose")); R->bPlaced = true; }
                    if (Since < 2.1f) return;
                    R->bPlaced = false;
                }
                Uncam(); R->CrackStep = 16; R->PhaseStart = Now; return;
            }
            case 16: { Map->LoadNow(LilyMere); Chuck->ResetAtLocation(FeyCheckpointWorld(LilyMere)); R->bPlaced = false; R->CrackStep = 20; R->PhaseStart = Now; return; }
            case 20: { if (Since < 1.f) return; R->CrackStep = 21; return; }
            case 21:   // a moth's touch, standing under its haunt
            {
                const FFeyMoth& M = Life->GetMoths()[0];
                if (!R->bPlaced) { Put(M.Home - FVector(0, 0, 72.f), M.Axis); R->Hits0 = AFeyLife::MothTouches; R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since < 9.f) return;
                Check(AFeyLife::MothTouches > R->Hits0, TEXT("moth_touches"));
                R->CrackStep = 22; R->bPlaced = false; R->PhaseStart = Now;
                FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("FeyMap/Life_Moth.png"), false, false);
                return;
            }
            case 22:   // (part two) a flower raises pads out of the deep water
            {
                if (Life->GetFlowers().IsEmpty() || Life->GetPadRises().IsEmpty()) { Check(false, TEXT("pad_flower_built")); R->CrackStep = 24; return; }
                const FFeyFlower& F = Life->GetFlowers()[0]; const FVector To = (Life->GetIslet() - F.Pos).GetSafeNormal2D();
                if (!R->bPlaced) { Put(F.Pos + To * 45.f, -To); FeyScratch(Chuck, Chuck->GetActorLocation(), -To, 120.f); R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since < 1.f) return;
                if (Since < 5.f) { if (Since > 2.f) FaceAt(Life->GetIslet()); if (Since > 3.f) { const FVector Is = Life->GetIslet(); Cam(F.Pos - To * 250.f + FVector(0, 0, 240.f), FVector(Is.X, Is.Y, 0.f) - To * 150.f); } if (Since > 4.3f && Since < 4.36f) Shot(TEXT("Pads")); return; }
                Uncam();
                Check(Life->GetPadRises()[0].Up > .95f, TEXT("pads_rise"));
                R->Cigs0 = Chuck->GetCigarettes(); R->bPlaced = false; R->CrackStep = 23; R->PhaseStart = Now; return;
            }
            case 23:   // from the last pad onto the islet
            {
                const FVector Is = Life->GetIslet(); const FVector& Pd = Life->GetPadRises()[0].Pads.Last();
                if (!R->bPlaced) { Chuck->ResetAtLocation(FeyWorld(FVector(Pd.X, Pd.Y, 2.f + Stand + 6.f))); FaceAt(Is); R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since < 3.f) { Drive(FVector(Is.X, Is.Y, 0.f) - FeyLocal(Chuck->GetActorLocation())); return; }
                const FVector L = FeyLocal(Chuck->GetActorLocation());
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_ISLET at=%s islet=%s drowned=%d"), *L.ToCompactString(), *Is.ToCompactString(), Map->GetDrowned());
                Check(FVector::Dist2D(L, Is) < Is.Z && L.Z > -10.f, TEXT("reaches_islet"));
                Check(Chuck->GetCigarettes() > R->Cigs0, TEXT("islet_cigarettes"));
                R->CrackStep = 24; R->PhaseStart = Now; return;
            }
            case 24: { Map->LoadNow(Deepwood); Chuck->ResetAtLocation(FeyCheckpointWorld(Deepwood)); R->bPlaced = false; R->CrackStep = 30; R->PhaseStart = Now; return; }
            case 30: { if (Since < 1.f) return; R->CrackStep = 31; R->bPlaced = false; return; }
            case 31:   // a redcap at the camp sees him and comes
            {
                if (Life->GetRedcaps().IsEmpty()) { Check(false, TEXT("redcaps_built")); R->CrackStep = 34; return; }
                ATempleSkeleton* Rc = Life->GetRedcaps()[0];
                const FVector Rl = FeyLocal(Rc->GetActorLocation()), Fw = Rc->GetActorForwardVector().GetSafeNormal2D();
                if (!R->bPlaced) { Put(Rl + Fw * 620.f, -Fw); R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since > 2.f && Since < 2.05f) Shot(TEXT("Redcap"));
                const FString St = Rc->GetStateName();
                if (Since < 5.f && St != TEXT("Chase") && St != TEXT("Attack")) return;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_REDCAP state=%s"), *St);
                Check(St == TEXT("Chase") || St == TEXT("Attack") || St == TEXT("Recover"), TEXT("redcap_chases"));
                R->bPlaced = false; R->CrackStep = 32; R->PhaseStart = Now; return;
            }
            case 32:   // under the low root into the hollow: they cannot follow
            {
                const FVector H = Life->GetCache();
                if (!R->bPlaced) { R->Cigs0 = Chuck->GetCigarettes(); Put(FVector(H.X, H.Y, 0.f), (Life->GetCamp() - H).GetSafeNormal2D()); R->MinDist = 1e9f; R->bPlaced = true; R->PhaseStart = Now; return; }
                Chuck->SetSanity(AChuckCharacter::MaxSanity);
                for (ATempleSkeleton* Rc : Life->GetRedcaps()) if (IsValid(Rc)) R->MinDist = FMath::Min(R->MinDist, (float)FVector::Dist2D(FeyLocal(Rc->GetActorLocation()), H));
                if (Since > 3.f && Since < 3.05f) Shot(TEXT("Hollow"));
                if (Since < 8.f) return;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_HOLLOW closest_redcap=%.0f"), R->MinDist);
                Check(R->MinDist > 240.f, TEXT("redcaps_kept_out"));
                Check(Chuck->GetCigarettes() > R->Cigs0, TEXT("hollow_cigarettes"));
                R->CrackStep = 33; R->PhaseStart = Now; return;
            }
            case 33:   // five scratches put one down
            {
                ATempleSkeleton* Rc = nullptr; for (ATempleSkeleton* Q : Life->GetRedcaps()) if (IsValid(Q) && !Q->IsDead()) { Rc = Q; break; }
                if (!Rc) { Check(false, TEXT("redcap_dies")); R->CrackStep = 34; return; }
                const FVector Sw = (Rc->GetActorLocation() - Chuck->GetActorLocation()).GetSafeNormal2D();
                for (int32 K = 0; K < ATempleSkeleton::RedcapHealth; ++K) Rc->TakeSlash(Sw);
                Check(Rc->IsDead(), TEXT("redcap_dies"));
                R->bPlaced = false; R->CrackStep = 35; R->PhaseStart = Now; return;
            }
            case 35:   // stills: a living redcap close, then the camp
            {
                ATempleSkeleton* Rc = nullptr; for (ATempleSkeleton* Q : Life->GetRedcaps()) if (IsValid(Q) && !Q->IsDead()) { Rc = Q; break; }
                const FVector Cp = Life->GetCamp();
                if (Rc && Since < 2.1f)
                {
                    const FVector Rl = FeyLocal(Rc->GetActorLocation()) - FVector(0, 0, 50.f), Fw = Rc->GetActorForwardVector().GetSafeNormal2D(), Rt(-Fw.Y, Fw.X, 0.f);
                    Cam(Rl + Fw * 210.f + Rt * 90.f + FVector(0, 0, 75.f), Rl + FVector(0, 0, 62.f));
                    if (Since > 1.5f && !R->bPlaced) { Shot(TEXT("RedcapClose")); R->bPlaced = true; }
                    return;
                }
                const FVector Out(FVector2D(Life->GetCache() - Cp).GetSafeNormal(), 0.f);
                Cam(Cp - Out * 900.f + FVector(0, 0, 260.f), Cp + FVector(0, 0, 60.f));
                if (Since < 3.6f) { R->bPlaced = false; return; }
                if (!R->bPlaced) { Shot(TEXT("Camp")); R->bPlaced = true; }
                if (Since < 4.2f) return;
                R->bPlaced = false; Uncam(); R->CrackStep = 34; R->PhaseStart = Now; return;
            }
            case 34: { Map->LoadNow(Highmeadow); Chuck->ResetAtLocation(FeyCheckpointWorld(Highmeadow)); R->bPlaced = false; R->CrackStep = 40; R->PhaseStart = Now; return; }
            case 40: { if (Since < 1.f) return; R->CrackStep = 41; R->bPlaced = false; return; }
            case 41:   // the beast sees him from far off, roars, and comes
            {
                AFeyDisplacer* B = Life->GetBeast(); if (!B) { Check(false, TEXT("beast_built")); R->CrackStep = 50; return; }
                if (!R->bPlaced) { B->ResetBeast(); Put(B->GetLocal() + FVector(1200.f, -300.f, 0.f), FVector(-1, .25f, 0)); R->Hits0 = AFeyDisplacer::Notices; R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since > 2.2f && Since < 2.25f) Shot(TEXT("Beast"));
                if (AFeyDisplacer::Notices == R->Hits0 && Since < 6.f) return;
                Check(AFeyDisplacer::Notices > R->Hits0, TEXT("beast_notices"));
                R->Hits0 = AFeyDisplacer::LashHits; R->CrackStep = 42; R->PhaseStart = Now; return;
            }
            case 42:   // standing in the open, he is lashed
            {
                AFeyDisplacer* B = Life->GetBeast(); FaceAt(B->GetImageLocal());
                if (Since > 1.5f && Since < 1.55f) Shot(TEXT("BeastNear"));
                if (AFeyDisplacer::LashHits == R->Hits0 && Since < 12.f) return;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_BEAST state=%s lashes=%d hits=%d"), B->GetStateName(), AFeyDisplacer::Lashes, AFeyDisplacer::LashHits);
                Check(AFeyDisplacer::LashHits > R->Hits0, TEXT("beast_lashes"));
                Chuck->SetSanity(AChuckCharacter::MaxSanity); R->bPlaced = false; R->CrackStep = 43; R->PhaseStart = Now; return;
            }
            case 43:   // in a hollow log he is safe; it paces outside and gives up
            {
                AFeyDisplacer* B = Life->GetBeast(); const FFeyRefuge Rf = Life->GetRefuges()[2];
                if (!R->bPlaced) { Put(FVector(Rf.C.X, Rf.C.Y, 0.f), (B->GetLocal() - FVector(Rf.C, 0.f)).GetSafeNormal2D()); R->Hits0 = AFeyDisplacer::LashHits; R->Hits1 = AFeyDisplacer::Paces; R->MinDist = 1e9f; R->bPlaced = true; R->PhaseStart = Now; return; }
                Chuck->SetSanity(AChuckCharacter::MaxSanity);
                R->MinDist = FMath::Min(R->MinDist, (float)FVector::Dist2D(B->GetLocal(), FVector(Rf.C, 0.f)));
                if (Since > 4.f && Since < 4.05f) Shot(TEXT("Log"));
                if (Since < 10.f) return;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_REFUGE closest=%.0f state=%s paces=%d"), R->MinDist, B->GetStateName(), AFeyDisplacer::Paces);
                Check(R->MinDist > Rf.R, TEXT("beast_kept_out"));
                Check(AFeyDisplacer::LashHits == R->Hits0, TEXT("safe_in_log"));
                Check(AFeyDisplacer::Paces > R->Hits1, TEXT("beast_paces"));
                R->bPlaced = false; R->CrackStep = 44; R->PhaseStart = Now; return;
            }
            case 44:   // stills of the beast walking: from its side, then ahead of it
            {
                AFeyDisplacer* B = Life->GetBeast(); const FVector I = B->GetImageLocal();
                const FVector Fw = FRotator(0, B->GetActorRotation().Yaw, 0).Vector(), Rt(-Fw.Y, Fw.X, 0.f);
                if (Since < 2.5f) { Cam(I + Rt * 720.f + Fw * 120.f + FVector(0, 0, 170.f), I + FVector(0, 0, 105.f)); if (Since > 1.8f && !R->bPlaced) { Shot(TEXT("BeastSide")); R->bPlaced = true; } return; }
                if (Since < 2.6f) { R->bPlaced = false; return; }
                if (Since < 5.f) { Cam(I + Fw * 650.f + Rt * 260.f + FVector(0, 0, 150.f), I + FVector(0, 0, 110.f)); if (Since > 4.3f && !R->bPlaced) { Shot(TEXT("BeastFront")); R->bPlaced = true; } return; }
                R->bPlaced = false;
                Uncam(); R->CrackStep = 50; R->PhaseStart = Now; return;
            }
            // ---- (stage 6 and 7, 2026-11-22) the maze and the stair
            case 50: { AFeyLife::RevealAfter = 4.f; AFeyLife::RevealEvery = 6.f; Map->LoadNow(Maze); Chuck->ResetAtLocation(FeySpotWorld(SpotOf(TEXT("FeyMazeMiddle")))); R->bPlaced = false; R->CrackStep = 51; R->PhaseStart = Now; return; }
            case 51:   // lost a while, hit plants appear
            {
                if (Since < 1.f) { R->Hits0 = AFeyLife::Reveals; return; }
                if (AFeyLife::Reveals == R->Hits0 && Since < 12.f) return;
                Check(AFeyLife::Reveals > R->Hits0, TEXT("lost_reveals"));
                AFeyLife::RevealAfter = 240.f; AFeyLife::RevealEvery = 150.f; R->bPlaced = false; R->CrackStep = 52; R->PhaseStart = Now; return;
            }
            case 52:   // a revealed plant opens its shortcut, and he walks through
            {
                // (the plant is chosen once: another may be revealed while this one is tried)
                static int32 Fi = -1; if (!R->bPlaced && Since < .1f) { Fi = -1; for (int32 I = 0; I < Life->GetFlowers().Num(); ++I) if (Life->GetFlowers()[I].Sc >= 0 && !Life->GetFlowers()[I].bHidden) { Fi = I; break; } }
                if (Fi < 0) { Check(false, TEXT("shortcut_opens")); R->CrackStep = 53; return; }
                const FFeyFlower& F = Life->GetFlowers()[Fi]; const FMazeShortcut& Sc = MazeShortcuts()[F.Sc]; const FVector Mid(Sc.Mid, 0.f);
                const FVector To = (Mid - F.Pos).GetSafeNormal2D();
                if (!R->bPlaced) { if (Since < 2.5f) return; Put(F.Pos - To * 45.f, To); FeyScratch(Chuck, Chuck->GetActorLocation(), To, 120.f); R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since > 1.5f && Since < 1.55f) Shot(TEXT("MazeShortcut"));
                if (Since < 4.5f) return;
                if (Since < 4.6f) { Check(Life->GetShortcutUp()[F.Sc] < .05f, TEXT("shortcut_opens")); Put(F.Pos - To * 30.f, To); return; }
                if (Since < 7.5f) { Drive(To); return; }
                const float Past = FVector::DotProduct(FeyLocal(Chuck->GetActorLocation()) - Mid, To);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_SHORTCUT past=%.0f"), Past);
                Check(Past > 60.f, TEXT("walks_through_shortcut"));
                R->bPlaced = false; R->CrackStep = 53; R->PhaseStart = Now; return;
            }
            case 53:   // the heart behind its vines: blocked, then opened by its plant
            {
                const FFeyVines& V = Life->GetVines()[0]; const FFeyFlower& F = Life->GetFlowers()[0];
                FVector2D Hub; float R0, Pitch, Rmax, Tall; MazeRings(Hub, R0, Pitch, Rmax, Tall);
                const FVector In = (FVector(Hub, 0.f) - V.C).GetSafeNormal2D();
                if (!R->bPlaced) { Put(V.C - In * 150.f, In); R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since < 2.f) { Drive(In); return; }
                if (Since < 2.1f) { Check(FVector2D::Distance(FVector2D(FeyLocal(Chuck->GetActorLocation())), Hub) > R0 - 20.f, TEXT("heart_vines_block")); Shot(TEXT("MazeHeartGate")); return; }
                if (Since < 2.6f) return;
                if (Since < 2.7f) { const FVector Fd = (F.Pos - V.C).GetSafeNormal2D(); Put(F.Pos - Fd * 45.f, Fd); FeyScratch(Chuck, Chuck->GetActorLocation(), Fd, 120.f); return; }
                if (Since < 7.f) return;
                if (Since < 7.1f) { Check(V.Up < .05f, TEXT("heart_opens")); Put(V.C - In * 150.f, In); return; }
                if (Since < 10.f) { Drive(In); return; }
                Check(FVector2D::Distance(FVector2D(FeyLocal(Chuck->GetActorLocation())), Hub) < R0 - 120.f, TEXT("walks_into_heart"));
                R->bPlaced = false; R->CrackStep = 54; R->PhaseStart = Now; return;
            }
            case 54:   // on a hedge top, the bees put him back down
            {
                FVector2D Hub; float R0, Pitch, Rmax, Tall; MazeRings(Hub, R0, Pitch, Rmax, Tall);
                const FVector2D Q = Hub + FVector2D(FMath::Cos(1.1f), FMath::Sin(1.1f)) * (R0 + 8.f * Pitch); const float Gz = LandZ(Maze, Q.X, Q.Y);
                if (!R->bPlaced) { R->Hits0 = AFeyLife::BeeKnocks; Chuck->ResetAtLocation(FeyWorld(FVector(Q.X, Q.Y, Gz + Tall + Stand + 8.f))); R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since > 1.f && Since < 1.05f) Shot(TEXT("MazeBees"));
                if (Since < 5.f) return;
                const float Fz = FeyLocal(Chuck->GetActorLocation()).Z - Stand;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_BEES knocks=%d feet=%.0f ground=%.0f"), AFeyLife::BeeKnocks, Fz, Gz);
                Check(AFeyLife::BeeKnocks > R->Hits0, TEXT("bees_knock"));
                Check(Fz < Gz + 200.f, TEXT("bees_put_him_down"));
                R->bPlaced = false; R->CrackStep = 55; R->PhaseStart = Now; return;
            }
            case 55:   // a statue turns while he looks away (2026-11-26: the hooded turning statues were removed at the user's word; none to check)
            {
                if (MazeMarks().Num() >= 0) { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_STATUES removed")); R->bPlaced = false; R->CrackStep = 56; R->PhaseStart = Now; return; }
                // (2026-11-23) the first turning statue on the way through: him in the corridor's middle 2.6 m along, facing away
                FMazeMark Mk; for (const FMazeMark& M : MazeMarks()) if (M.Kind == 1) { Mk = M; break; }
                const FVector2D Tn(-Mk.In.Y, Mk.In.X), Sq = Mk.P + Mk.In * 82.f + Tn * 260.f;
                if (!R->bPlaced) { R->Hits0 = AFeyLife::StatueTurns; Put(FVector(Sq, 0.f), FVector(Tn, 0.f)); R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since < 2.f) return;
                Check(AFeyLife::StatueTurns > R->Hits0, TEXT("statue_turns"));
                R->bPlaced = false; R->CrackStep = 56; R->PhaseStart = Now; return;
            }
            case 56:   // the stair: up from the heart, onto the landing, and no further
            {
                const int32 Ls = SpotOf(TEXT("FeyCloudLanding")); const FVector Land = SpotAt(Ls);
                if (!R->bPlaced) { Chuck->ResetAtLocation(FeyWorld(Land + FVector(0, 0, Stand + 6.f))); Chuck->SetActorRotation(FRotator(0, SpotYaw(Ls), 0)); Chuck->Recenter(); R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since > 1.5f && Since < 1.55f) Shot(TEXT("CloudLanding"));
                if (Since < 2.5f) return;
                if (Since < 2.6f) { const float Fz = FeyLocal(Chuck->GetActorLocation()).Z - Stand; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_LANDING feet=%.0f landing=%.0f"), Fz, Land.Z); Check(FMath::Abs(Fz - Land.Z) < 40.f, TEXT("landing_holds")); return; }
                // Walk on along the stair's way: the boundary stops him.
                FVector2D Hub; float R0, Pitch, Rmax, Tall; MazeRings(Hub, R0, Pitch, Rmax, Tall);
                const FVector2D Rd = (FVector2D(FeyLocal(Chuck->GetActorLocation())) - Hub).GetSafeNormal(); const FVector Tan(-Rd.Y, Rd.X, 0.f);
                if (Since < 9.f) { Drive(Tan); if (R->Frame % 20 == 0) { const FVector L = FeyLocal(Chuck->GetActorLocation()); UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_LANDWALK r=%.0f a=%.1f z=%.0f"), FVector2D::Distance(FVector2D(L), Hub), FMath::RadiansToDegrees(FMath::Atan2(L.Y - Hub.Y, L.X - Hub.X)), L.Z - Stand); } return; }
                const float Fz = FeyLocal(Chuck->GetActorLocation()).Z - Stand;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_BOUNDARY feet=%.0f at=%s"), Fz, *FeyLocal(Chuck->GetActorLocation()).ToCompactString());
                Check(Fz > Land.Z - 60.f, TEXT("boundary_holds"));
                R->bPlaced = false; R->CrackStep = 57; R->PhaseStart = Now; return;
            }
            case 57:   // (2026-11-30, docs/regions/ZEPHYROS-TOWER.md) the Ascension: on the stair's first tread it carries him up
            {
                // Phases (R->OrchidSub): 0 walk onto the foot; 1 the cutscene, stills at each shot; 2 on the platform (the doors and
                // edges hold him; stills); 3 again from the foot; 5 skipped a few seconds in; 4 done.
                const int32 Hs = SpotOf(TEXT("FeyMazeHeart"));
                FVector2D Hub; float R0, Pitch, Rmax, Tall; MazeRings(Hub, R0, Pitch, Rmax, Tall);
                const float A0 = FMath::DegreesToRadians(200.f) - 600.f / 1100.f; const FVector Foot(Hub + FVector2D(FMath::Cos(A0), FMath::Sin(A0)) * 1100.f, SpotAt(Hs).Z);
                const FVector L = FeyLocal(Chuck->GetActorLocation());
                if (!R->bPlaced) { if (R->OrchidSub != 3) R->OrchidSub = 0; Put(Foot, FVector(-FMath::Sin(A0), FMath::Cos(A0), 0.f)); R->bPlaced = true; R->PhaseStart = Now; return; }
                const int32 Ph = R->OrchidSub;
                auto Leave57 = [&]() { Uncam(); Chuck->SetRunHeld(false); Chuck->SetTestStickWorld(FVector::ZeroVector); R->OrchidSub = 0; R->bPlaced = false; R->CrackStep = 58; R->PhaseStart = Now; };
                if (!FPlatformMisc::GetEnvironmentVariable(TEXT("CHUCK_FEY_NO_ASCEND")).IsEmpty()) { Leave57(); return; }   // (a developer's switch: the steps after it without the Ascension)
                if (Ph == 0 || Ph == 3)
                {
                    // (2026-12-07, the user: on the platform after it he could not move) Play's input on as he steps up, to check it
                    // comes back with control (the trial otherwise runs with input off).
                    if (Ph == 0 && !Chuck->IsInFeyAscension()) if (auto* Pcon = Cast<APlayerController>(Chuck->GetController())) Chuck->EnableInput(Pcon);
                    if (!Chuck->IsInFeyAscension())
                    {
                        if (Since < 9.f) { const FVector2D Rd = (FVector2D(L) - Hub).GetSafeNormal(); Drive(FVector(-Rd.Y, Rd.X, 0.f)); return; }
                        Check(false, Ph == 0 ? TEXT("ascension_starts") : TEXT("ascension_skips")); Leave57(); return;
                    }
                    Drive(FVector::ZeroVector);
                    if (Ph == 0) { Check(true, TEXT("ascension_starts")); R->OrchidSub = 1; R->Hits1 = 0; }
                    else R->OrchidSub = 5;
                    R->PkT0 = Now; return;
                }
                if (Ph == 1)
                {
                    // stills at each shot, by the scene's own clock
                    // (2026-11-30, the Ascension's third round: a still in each shot, two in the lurch and the arrival)
                    static const float ShotAt[] = {4.f, 11.5f, 18.5f, 20.2f, 21.6f, 25.f, 30.f, 37.f, 45.f, 54.f, 62.f, 69.f, 75.f, 80.f, 86.f, 90.5f};
                    static const TCHAR* ShotName[] = {TEXT("AscendFoot"), TEXT("AscendClimb"), TEXT("AscendLurch1"), TEXT("AscendLurch2"), TEXT("AscendLurch3"), TEXT("AscendLast"), TEXT("AscendCatch"), TEXT("AscendLift"), TEXT("AscendReel"), TEXT("AscendLook"), TEXT("AscendOver"), TEXT("AscendAhead"), TEXT("AscendLoom"), TEXT("AscendDraw"), TEXT("AscendArrive1"), TEXT("AscendArrive2")};
                    constexpr int32 NShots = UE_ARRAY_COUNT(ShotAt);
                    for (TActorIterator<AFeyAscension> It(Chuck->GetWorld()); It; ++It)
                    {
                        if (R->Hits1 < NShots && It->GetClock() >= ShotAt[R->Hits1])
                        {
                            Shot(ShotName[R->Hits1]);
                            const AFeyMap* Fm = AFeyMap::Get(Chuck->GetWorld()); const ADockGameMode* Mode = Chuck->GetWorld()->GetAuthGameMode<ADockGameMode>();
                            const int32 Mine = AFeyAscension::HisStep();
                            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ASCENSION_SHOT name=%s clock=%.2f shot=%s step=%.2f lift=%.0f behind_shown=%d mine=%d gone=%d region_music=%d chuck=%s music=%d"), ShotName[R->Hits1], It->GetClock(), It->GetShot(), It->GetStep(), It->GetLift(),
                                Fm ? Fm->StairShown(0, Mine) : -1, Fm ? Fm->StairShown(Mine, Mine + 1) : -1, Fm ? Fm->StairGoneCount() : -1, Mode ? Mode->CountMusicPlaying() : -1, *L.ToCompactString(), It->IsMusicPlaying());
                            if (R->Hits1 == 1) Check(It->IsMusicPlaying(), TEXT("ascension_music"));
                            // (2026-11-30, the user: the Feywild's music stayed on under it) only the scene's track plays
                            if (R->Hits1 == 1) Check(Mode && Mode->CountMusicPlaying() == 0, TEXT("ascension_region_music_out"));
                            if (R->Hits1 == 1) Check(Fm && Fm->IsAerial(), TEXT("ascension_aerial_distance"));   // (2026-12-01)
                            // (he walks the first shots on the stair as built; at the cut to his close-up his step is its end, nothing
                            // behind it; high up it has lifted him, its upper steps gone up into the tower's cloud)
                            if (R->Hits1 == 1) Check(It->GetStep() > 3.5f && It->GetStep() < 5.5f && It->GetLift() == 0.f && Fm && Fm->StairShown(0, Mine) == Mine, TEXT("ascension_walks"));
                            if (R->Hits1 == 5) Check(Fm && Fm->StairShown(0, Mine) == 0 && Fm->StairShown(Mine, Mine + 1) == 1 && It->GetLift() == 0.f, TEXT("ascension_his_step_is_the_end"));
                            if (R->Hits1 == 9) Check(It->GetLift() > 7000.f && Fm && Fm->StairGoneCount() > Mine + 5 && Fm->StairShown(Mine, Mine + 1) == 1, TEXT("ascension_pulls_him_up"));
                            ++R->Hits1;
                        }
                    }
                    if (Chuck->IsInFeyAscension()) { if (Now - R->PkT0 > AFeyAscension::End + 25.f) { Check(false, TEXT("ascension_ends")); Leave57(); } return; }
                    Check(Now - R->PkT0 > AFeyAscension::End - 2.f && R->Hits1 == NShots, TEXT("ascension_ran_whole"));
                    R->OrchidSub = 2; R->PkT0 = Now; return;
                }
                const FVector2D Pc = PlatformCentre(), Face = TowerFace(), Th = TowerHub(), Sd(-Face.Y, Face.X);
                if (Ph == 2)
                {
                    const float T = Now - R->PkT0;
                    if (T < 1.5f) return;
                    if (T < 1.6f && R->Hits0 != 1)
                    {
                        R->Hits0 = 1; const float Fz = L.Z - Stand;
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TOWER_ARRIVED at=%s from_platform=%.0f feet=%.0f foot=%.0f ground=%d drawn=%d"), *L.ToCompactString(), FVector2D::Distance(FVector2D(L), Pc), Fz, TowerFoot(), Chuck->GetCharacterMovement()->IsMovingOnGround(), AFeyMap::bAscended);
                        Check(FVector2D::Distance(FVector2D(L), Pc) < PlatformRadius() && FMath::Abs(Fz - TowerFoot()) < 30.f && Chuck->GetCharacterMovement()->IsMovingOnGround(), TEXT("ascension_on_platform"));
                        Check(AFeyMap::bAscended, TEXT("stair_drawn_up"));
                        Check(Chuck->InputEnabled() && !Chuck->IsInFallCutscene(), TEXT("ascension_gives_control"));
                        if (auto* Pcon = Cast<APlayerController>(Chuck->GetController())) Chuck->DisableInput(Pcon);
                        return;
                    }
                    // (2026-12-06, slice 2) in at the open doors, through the vestibule and under the curtain into the hall (short of the
                    // vortex); then back out on the platform for its edges
                    if (T < 26.f) { const float Da = FVector2D::Distance(FVector2D(L), Th); Drive(Da > 1000.f ? FVector((Th - FVector2D(L)).GetSafeNormal(), 0.f) : FVector::ZeroVector); return; }
                    if (T < 26.1f && R->Hits0 != 2)
                    {
                        R->Hits0 = 2; const float Dt = FVector2D::Distance(FVector2D(L), Th);
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TOWER_DOORS from_axis=%.0f feet=%.0f"), Dt, L.Z - Stand - TowerFoot());
                        Check(Dt < 1100.f && FMath::Abs(L.Z - Stand - TowerFoot()) < 40.f && !Chuck->IsInVortex(), TEXT("tower_walks_in"));
                        Chuck->ResetAtLocation(FeyWorld(FVector(Pc + Face * 300.f, TowerFoot() + Stand + 4.f))); Chuck->SetActorRotation(FRotator(0, FVector(Face, 0.f).Rotation().Yaw, 0)); Chuck->Recenter(); return;
                    }
                    if (T < 48.f) { Drive(FVector(Face, 0.f)); return; }                                     // off the far edge (the stair's mouth)
                    if (T < 48.1f && R->Hits0 != 3) { R->Hits0 = 3; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TOWER_EDGE from_platform=%.0f feet=%.0f"), FVector2D::Distance(FVector2D(L), Pc), L.Z - Stand); Check(FVector2D::Distance(FVector2D(L), Pc) > PlatformRadius() - 150.f && FVector2D::Distance(FVector2D(L), Pc) < PlatformRadius() + 40.f && L.Z - Stand > TowerFoot() - 30.f, TEXT("tower_edge_holds")); return; }
                    if (T < 56.f) { Drive(FVector(Sd, 0.f)); return; }                                       // and off its side
                    if (T < 56.1f && R->Hits0 != 4) { R->Hits0 = 4; Drive(FVector::ZeroVector); UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TOWER_SIDE from_platform=%.0f feet=%.0f"), FVector2D::Distance(FVector2D(L), Pc), L.Z - Stand); Check(FVector2D::Distance(FVector2D(L), Pc) > PlatformRadius() - 150.f && FVector2D::Distance(FVector2D(L), Pc) < PlatformRadius() + 40.f && L.Z - Stand > TowerFoot() - 30.f, TEXT("tower_side_holds")); return; }
                    if (T < 58.f) { Cam(FVector(Pc + Face * 900.f + Sd * 250.f, TowerFoot() + 220.f), FVector(Th + Face * 1700.f, TowerFoot() + 900.f)); return; }
                    if (T < 58.1f && R->Hits0 != 5) { R->Hits0 = 5; Shot(TEXT("TowerDoors")); return; }
                    if (T < 60.f) { Cam(FVector(Pc + Face * 600.f - Sd * 300.f, TowerFoot() + 120.f), FVector(Th, TowerFoot() + 7000.f)); return; }
                    if (T < 60.1f && R->Hits0 != 6) { R->Hits0 = 6; Shot(TEXT("TowerUp")); return; }
                    if (T < 62.f) { Cam(FVector(Th + Sd * 21000.f + Face * 3000.f, TowerFoot() + 2500.f), FVector(Th, TowerFoot() + 6000.f)); return; }
                    if (T < 62.1f && R->Hits0 != 7) { R->Hits0 = 7; Shot(TEXT("TowerSide")); return; }
                    if (T < 64.f) { Cam(FVector(Hub + FVector2D(1.f, .3f).GetSafeNormal() * 40000.f, 2200.f), FVector(Th, TowerFoot() + 6000.f)); return; }
                    if (T < 64.1f && R->Hits0 != 8) { R->Hits0 = 8; Shot(TEXT("TowerFromMaze")); return; }
                    if (T < 64.2f) return;
                    Uncam(); R->Hits0 = 0; R->OrchidSub = 3; R->bPlaced = false; R->PhaseStart = Now; return;   // (again, to skip it)
                }
                if (Ph == 5)   // skipped four seconds in: on the platform shortly after
                {
                    for (TActorIterator<AFeyAscension> It(Chuck->GetWorld()); It; ++It) if (It->GetClock() > 4.f) It->Skip();
                    if (Chuck->IsInFeyAscension()) { if (Now - R->PkT0 > 12.f) { Check(false, TEXT("ascension_skips")); Leave57(); } return; }
                    if (Now - R->PkT0 < 7.f) return;   // (settle)
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_ASCENSION_SKIPPED_TO at=%s skipped=%d"), *L.ToCompactString(), AFeyAscension::Skipped);
                    Check(FVector2D::Distance(FVector2D(L), Pc) < PlatformRadius() && AFeyAscension::Skipped > 0, TEXT("ascension_skips"));
                    Leave57(); return;
                }
                Leave57(); return;
            }
            // ---- (2026-11-23) the maze's parkour and thorns: 58 a short bed (slow, pricks), 59 the trellis run over a bed, 60 the
            // ivy hoops, 61 the walkway (the ladder up, along, the steps down), 62 a root gap crawled through.
            case 58: case 59: case 60: case 61: case 63:   // (63: the hoops on the way through itself, three of them)
            {
                const int32 Want = Step == 58 ? 3 : Step == 59 ? 0 : Step == 60 || Step == 63 ? 1 : 2;
                static const TCHAR* Names[] = {TEXT("trellis"), TEXT("hoops"), TEXT("walkway"), TEXT("thorns")};
                const TArray<FMazeParkour>& Pks = MazeParkour(); int32 Pi = -1; for (int32 I = 0; I < Pks.Num() && Pi < 0; ++I) if (Pks[I].Kind == Want && (Want != 1 || (Step == 63) == (Pks[I].NHoop == 3))) Pi = I;
                if (Pi < 0) { Check(false, *FString::Printf(TEXT("%s_built"), Names[Want])); R->bPlaced = false; R->CrackStep = Step + 1; R->PhaseStart = Now; return; }
                const FMazeParkour& P = Pks[Pi];
                FVector2D Hub; float R0, Pitch, Rmax, Tall; MazeRings(Hub, R0, Pitch, Rmax, Tall);
                auto Pt = [&](float S, float X) { const FVector2D Q = MazeParkourAt(P, S, X); return FVector(Q.X, Q.Y, LandZ(Maze, Q.X, Q.Y)); };
                auto Tan = [&](float S) { return (Pt(S + 5.f, 0.f) - Pt(S - 5.f, 0.f)).GetSafeNormal2D(); };
                const FVector L = FeyLocal(Chuck->GetActorLocation()), Feet = L - FVector(0, 0, Stand);
                const float S = FMath::FindDeltaAngleRadians(P.Ac, FMath::Atan2(L.Y - Hub.Y, L.X - Hub.X)) * P.R * P.Dir, Across = FVector2D::Distance(FVector2D(L), Hub) - P.R;
                const float Up = Feet.Z - LandZ(Maze, Feet.X, Feet.Y);
                auto Keep = [&](float X) { const FVector Out = (Pt(S, 10.f) - Pt(S, 0.f)).GetSafeNormal2D(); Drive(Tan(S) + Out * FMath::Clamp((X - Across) / 60.f, -.5f, .5f)); };   // along the way, held X across
                const float Lane = Want == 0 ? P.Side * (TrellisFace - 38.f) : Want == 2 ? WalkAcross : 0.f;
                const float From = Want == 0 ? P.Bed0 - 300.f : Want == 1 ? -(P.NHoop - 1) * .5f * HoopStep : Want == 2 ? LadderFoot - 60.f : P.Bed0 - 100.f;
                if (!R->bPlaced)
                {
                    Put(Pt(From, Lane), Tan(From)); R->Hits0 = AFeyLife::ThornPricks; R->Hits1 = Want == 0 ? Chuck->GetWallSideRuns() : Want == 1 ? Chuck->GetSwingCatches() : Chuck->GetLadderMounts();
                    R->MinDist = -1e9f; R->PkT0 = -1.; R->PkRate = -1.f; R->PkGrip = -1; R->PkLastJump = 0.; R->bJumped = false; R->bShort = false; R->bPlaced = true; R->PhaseStart = Now; return;
                }
                R->MinDist = FMath::Max(R->MinDist, Up);   // the highest his feet went
                if (R->Frame % 15 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_PARKOUR %s s=%.0f across=%.0f up=%.0f gait=%s pricks=%d"), Names[Want], S, Across, Up, Chuck->GetGaitName(), AFeyLife::ThornPricks - R->Hits0);
                auto ShotOnce = [&](bool bNow, const TCHAR* Name) { if (bNow && !R->bShort) { Shot(Name); R->bShort = true; } };
                bool bGoing = false;
                if (Want == 3)   // into the thorns and on through: how fast he gets across
                {
                    bGoing = Since < 5.f && S < P.Bed1 + 60.f;
                    if (bGoing) Keep(0.f);
                    const bool bIn = InMazeThorns(Feet);
                    if (bIn && R->PkT0 < 0.) { R->PkT0 = Now; R->PkS0 = S; }
                    if (R->PkT0 >= 0. && R->PkRate < 0.f && (S > P.Bed1 || !bGoing)) R->PkRate = (S - R->PkS0) / FMath::Max(.1f, float(Now - R->PkT0));
                    ShotOnce(bIn && Now - R->PkT0 > .4f, TEXT("MazeThorns"));
                }
                else if (Want == 0)   // run beside the trellis, jump onto it just before the thorns
                {
                    bGoing = Since < 6.f && S < P.Bed1 + 120.f;
                    if (bGoing) Keep(Lane);
                    if (!R->bJumped && S > P.Bed0 - 50.f) { Chuck->JumpPressed(); R->bJumped = true; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_TRELLIS_JUMP s=%.0f across=%.0f gait=%s"), S, Across, Chuck->GetGaitName()); }
                    ShotOnce(Chuck->GetWallSideRuns() > R->Hits1 && FCString::Strcmp(Chuck->GetGaitName(), TEXT("WallSide")) == 0, TEXT("MazeTrellisRun"));
                }
                else if (Want == 1)   // a hop up to the first hoop, then hoop to hoop, and off the end
                {
                    bGoing = Since < 14.f && S < P.Bed1 + 120.f;
                    if (bGoing && R->bJumped) Drive(Tan(S));
                    if (!R->bJumped && Since > .8f && Chuck->GetCharacterMovement()->IsMovingOnGround()) { Chuck->JumpPressed(); R->bJumped = true; R->PkLastJump = Now; }
                    else if (Chuck->IsSwinging() && Chuck->GetSwingGrip() != R->PkGrip && Now - R->PkLastJump > .55f) { R->PkGrip = Chuck->GetSwingGrip(); Chuck->JumpPressed(); R->PkLastJump = Now; }
                    ShotOnce(Chuck->IsSwinging() && Chuck->GetSwingCatches() - R->Hits1 >= 2, Step == 63 ? TEXT("MazeWayHoops") : TEXT("MazeHoops"));
                }
                else   // into the ladder's foot, up, along the walkway and down its steps
                {
                    bGoing = Since < 16.f && S < WalkTo + 320.f;
                    if (bGoing) Keep(Lane);
                    ShotOnce(Up > WalkUp - 20.f && S > WalkFrom + 120.f, TEXT("MazeWalkway"));
                }
                if (bGoing || (Since < 18.f && !Chuck->GetCharacterMovement()->IsMovingOnGround())) return;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_PARKOUR_END %s s=%.0f bed=%.0f..%.0f pricks=%d moves=%d top=%.0f rate=%.0f"), Names[Want], S, P.Bed0, P.Bed1, AFeyLife::ThornPricks - R->Hits0,
                    (Want == 0 ? Chuck->GetWallSideRuns() : Want == 1 ? Chuck->GetSwingCatches() : Chuck->GetLadderMounts()) - R->Hits1, R->MinDist, R->PkRate);
                if (Want == 3)
                {
                    Check(AFeyLife::ThornPricks > R->Hits0, TEXT("thorns_prick"));
                    Check(R->PkRate > 0.f && R->PkRate < 160.f, TEXT("thorns_slow"));
                }
                else
                {
                    const int32 Moves = (Want == 0 ? Chuck->GetWallSideRuns() : Want == 1 ? Chuck->GetSwingCatches() : Chuck->GetLadderMounts()) - R->Hits1;
                    Check(Want == 1 ? Moves >= P.NHoop - 1 : Moves > 0, *FString::Printf(TEXT("%s%s_move"), Step == 63 ? TEXT("way_") : TEXT(""), Names[Want]));
                    if (Want == 2) Check(R->MinDist > WalkUp - 20.f, TEXT("walkway_up"));
                    Check(AFeyLife::ThornPricks == R->Hits0, *FString::Printf(TEXT("%s%s_clears_thorns"), Step == 63 ? TEXT("way_") : TEXT(""), Names[Want]));
                    Check(S > P.Bed1, *FString::Printf(TEXT("%s%s_past_thorns"), Step == 63 ? TEXT("way_") : TEXT(""), Names[Want]));
                }
                R->bPlaced = false; R->CrackStep = Step + 1; R->PhaseStart = Now; return;
            }
            case 62:   // a root gap: crawled through, low under the hedge
            {
                if (!MazeGaps().Num()) { Check(false, TEXT("gap_built")); R->CrackStep = 63; return; }
                const FMazeGap& G = MazeGaps()[0]; const float Yr = FMath::DegreesToRadians(G.Yaw + 90.f); const FVector Th(FMath::Cos(Yr), FMath::Sin(Yr), 0.f), C(G.C, LandZ(Maze, G.C.X, G.C.Y));
                if (!R->bPlaced) { Put(C - Th * 105.f, Th); R->Hits1 = Chuck->GetCrawls(); R->bShort = false; R->bPlaced = true; R->PhaseStart = Now; return; }
                const FVector L = FeyLocal(Chuck->GetActorLocation()); const float Through = FVector::DotProduct(L - C, Th);
                if (R->Frame % 15 == 0)
                {
                    FHitResult Hb; FCollisionQueryParams Qb(SCENE_QUERY_STAT(FeyGapProbe), false, Chuck);
                    const FVector Fw = Chuck->GetActorLocation();
                    const bool bHb = Chuck->GetWorld()->LineTraceSingleByChannel(Hb, Fw, Fw + FVector(Th.X, Th.Y, 0.f) * 60.f, ECC_Pawn, Qb);
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_GAP through=%.0f gait=%s ahead=%s at=%.0f z=%.0f"), Through, Chuck->GetGaitName(), bHb && Hb.GetComponent() ? *Hb.GetComponent()->GetName() : TEXT("-"), bHb ? Hb.Distance : -1.f, L.Z - C.Z);
                }
                if (Chuck->IsCrawling() && !R->bShort) { Shot(TEXT("MazeRootGap")); R->bShort = true; }
                const FVector Side(-Th.Y, Th.X, 0.f);
                if (Since < 6.f && Through < 110.f) { Drive(Th + Side * FMath::Clamp(FVector::DotProduct(C - L, Side) / 30.f, -.5f, .5f)); return; }
                Check(Chuck->GetCrawls() > R->Hits1, TEXT("gap_crawls"));
                Check(Through > 80.f, TEXT("gap_through"));
                R->bPlaced = false; R->CrackStep = 63; R->PhaseStart = Now; return;
            }
            case 64:   // (2026-11-23) a squeeze: wall jumps from bulge to bulge up to the hedge tops, and the bees knock him back down
            {
                if (!MazeSqueezes().Num()) { Check(false, TEXT("squeeze_built")); R->CrackStep = 65; return; }
                const FMazeMark& Sq = MazeSqueezes()[0]; const FVector C(Sq.P, LandZ(Maze, Sq.P.X, Sq.P.Y)), In(Sq.In, 0.f);
                const FVector L = FeyLocal(Chuck->GetActorLocation()); const float Up = L.Z - Stand - C.Z;
                if (!R->bPlaced) { Put(C - In * (SqueezeGap * .5f - 28.f), In); R->PkLastJump = 0.f; R->Hits0 = AFeyLife::BeeKnocks; R->Hits1 = Chuck->GetWallJumps(); R->MinDist = 0.f; R->PkT0 = -1.f; R->bShort = false; R->bPlaced = true; R->PhaseStart = Now; return; }
                R->MinDist = FMath::Max(R->MinDist, Up);
                if (R->Frame % (Up > 150.f ? 2 : 15) == 0)
                {
                    const FVector V = Chuck->GetVelocity(); const FVector2D Tn(-Sq.In.Y, Sq.In.X);
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_SQUEEZE up=%.0f gait=%s wall_jumps=%d knocks=%d across=%.0f along=%.0f v=%.0f,%.0f,%.0f"), Up, Chuck->GetGaitName(), Chuck->GetWallJumps() - R->Hits1, AFeyLife::BeeKnocks - R->Hits0,
                        FVector2D::DotProduct(FVector2D(L) - Sq.P, Sq.In), FVector2D::DotProduct(FVector2D(L) - Sq.P, Tn), FVector2D::DotProduct(FVector2D(V), Sq.In), FVector2D::DotProduct(FVector2D(V), Tn), V.Z);
                }
                if (Since > .4f && !Chuck->IsWallRunning() && Chuck->GetCharacterMovement()->IsMovingOnGround() && Now - R->PkLastJump > 1.2f) { Chuck->SetTestStickWorld(In); Chuck->AddMovementInput(In, 1.f, true); Chuck->JumpPressed(); R->PkLastJump = Now; }
                // Kick off each wall soon into its run; at the top, on and up. Each kick carries him a little along the slot,
                // so the stick leans back toward its middle, as a player steers.
                { const FVector2D Tn(-Sq.In.Y, Sq.In.X); const float Al = FVector2D::DotProduct(FVector2D(L) - Sq.P, Tn); if (Since > .5f) Chuck->SetTestStickWorld((In - FVector(Tn, 0.f) * FMath::Clamp(Al / 50.f, -1.f, 1.f)).GetSafeNormal()); }
                const bool bWall = Chuck->IsWallRunning();
                if (bWall && R->PkT0 < 0.f) R->PkT0 = Now;
                if (!bWall) R->PkT0 = -1.f;
                if (bWall && R->PkT0 > 0.f && Now - R->PkT0 > .12f) { Chuck->JumpPressed(); R->PkT0 = -1.f; }
                // (in a kick's flight, jump held ready: the next wall is kicked off as soon as it is caught, as a quick player does)

                if (Chuck->IsHanging()) Chuck->JumpPressed();
                if (Up > 600.f && !R->bShort) { Shot(TEXT("MazeSqueeze")); R->bShort = true; }
                if (Since < 25.f && AFeyLife::BeeKnocks == R->Hits0) return;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_SQUEEZE_END top=%.0f wall_jumps=%d knocks=%d"), R->MinDist, Chuck->GetWallJumps() - R->Hits1, AFeyLife::BeeKnocks - R->Hits0);
                Check(R->MinDist > 650.f, TEXT("squeeze_climbs"));
                Check(AFeyLife::BeeKnocks > R->Hits0, TEXT("squeeze_bees_knock"));
                R->bPlaced = false; R->CrackStep = 65; R->PhaseStart = Now; return;
            }
            case 65:   // (2026-11-23) stills of the second round's things: a smiling head, a satyr, a frowning head, a lantern, low fog
            {
                // Each seen from along its corridor (they are 2.6 m wide): In toward the corridor's middle, Over cm out that way.
                struct FView { const TCHAR* Name; FVector2D P, In; float Over, Along, Up, AimUp; };
                TArray<FView> Views; int32 Smiles = 0;
                for (const FMazeMark& Mk : MazeMarks()) if (Mk.Kind == 0)
                {
                    const int32 K = Smiles++;
                    if (K == 0) Views.Add({TEXT("MazeSmile"), Mk.P, Mk.In, 160.f, 90.f, 150.f, 155.f});
                    if (K == 1) Views.Add({TEXT("MazeSatyr"), Mk.P, Mk.In, 150.f, 260.f, 130.f, 120.f});
                }
                if (MazeFrowns().Num())
                {
                    const FVector4& F = MazeFrowns()[0]; Views.Add({TEXT("MazeFrown"), FVector2D(F.X, F.Y), FVector2D(F.Z, F.W), 120.f, 0.f, 135.f, 155.f});
                    Views.Add({TEXT("MazeFrownWide"), FVector2D(F.X, F.Y), FVector2D(F.Z, F.W), 330.f, 0.f, 260.f, 100.f});
                    if (Since < .05f) UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_FROWN at=%.0f,%.0f face=%.2f,%.2f"), F.X, F.Y, F.Z, F.W);
                    // (2026-12-01) a wrong turn's frown (they follow the dead ends'), seen from the way through at its junction
                    const FVector4& Fw = MazeFrowns().Last(); Views.Add({TEXT("MazeWrongTurn"), FVector2D(Fw.X, Fw.Y), FVector2D(Fw.Z, Fw.W), 560.f, 0.f, 140.f, 120.f});
                    if (Since < .05f) { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_FROWNS total=%d"), MazeFrowns().Num()); Check(MazeFrowns().Num() >= 40, TEXT("maze_wrong_turn_frowns")); }
                }
                for (const FVector4& Dc : MazeDecor()) if (int32(Dc.W) == 0) { Views.Add({TEXT("MazeLantern"), FVector2D(Dc.X, Dc.Y), FVector2D(FMath::Cos(Dc.Z), FMath::Sin(Dc.Z)), 160.f, 380.f, 110.f, 180.f}); break; }
                for (const FVector4& Dc : MazeDecor()) if (int32(Dc.W) == 4) { Views.Add({TEXT("MazeFog"), FVector2D(Dc.X, Dc.Y), FVector2D::ZeroVector, 0.f, 700.f, 70.f, 20.f}); break; }
                // (2026-12-01) an urn of foxgloves (its outside was culled), and a flytrap over the way, from along the corridor
                for (const FVector4& Dc : MazeDecor()) if (int32(Dc.W) == 2) { Views.Add({TEXT("MazeUrn"), FVector2D(Dc.X, Dc.Y), FVector2D(FMath::Cos(Dc.Z), FMath::Sin(Dc.Z)), 230.f, 70.f, 210.f, 45.f}); break; }
                if (MazeFlytraps().Num()) { const FVector4& Tp = MazeFlytraps()[0]; Views.Add({TEXT("MazeFlytrap"), FVector2D(Tp.X, Tp.Y), FVector2D::ZeroVector, 0.f, 700.f, 160.f, 380.f}); }
                // (2026-12-05) the maze's shambling mound, lying in its side branch, seen from the way through at the branch's mouth
                const FVector4 Mm = MazeMound();
                if (Mm.Z != 0.f || Mm.W != 0.f) Views.Add({TEXT("MazeMound"), FVector2D(Mm.X, Mm.Y), FVector2D(Mm.Z, Mm.W), 520.f, 0.f, 190.f, 70.f});
                if (Since < .05f)
                {
                    const AFeyMound* Mz = nullptr; for (const TWeakObjectPtr<AFeyMound>& P : AFeyMound::All()) if (P.IsValid() && P->GetDistrict() == Maze) Mz = P.Get();
                    bool bClear = false;
                    if (Mz)
                    {
                        FCollisionQueryParams Q(SCENE_QUERY_STAT(MazeMoundClear), false, Mz);
                        bClear = !Chuck->GetWorld()->OverlapAnyTestByChannel(FeyWorld(Mz->GetHome()) + FVector(0, 0, 110.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(75.f), Q);
                    }
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_MAZE_MOUND spot=%.0f,%.0f spawned=%d clear=%d"), Mm.X, Mm.Y, Mz ? 1 : 0, bClear ? 1 : 0);
                    Check(Mz && bClear, TEXT("maze_mound"));
                }
                if (Since < .05f)
                {
                    FVector2D Hb; float Ra, Pa, Rx, Ta; MazeRings(Hb, Ra, Pa, Rx, Ta);
                    int32 Traps = 0; for (const TWeakObjectPtr<AFeyFlytrap>& P : AFeyFlytrap::All()) Traps += P.IsValid() && FVector2D::Distance(FVector2D(P->GetSpot()), Hb) < Rx + 500.f;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_MAZE_FLYTRAPS planned=%d spawned=%d"), MazeFlytraps().Num(), Traps);
                    Check(MazeFlytraps().Num() >= 3 && Traps == MazeFlytraps().Num(), TEXT("maze_flytraps"));
                }
                const int32 Vi = int32(Since / 1.6f);
                if (Vi >= Views.Num())
                {
                    // (2026-12-05) The maze's mound: it rises as he comes to its branch's mouth, follows him round toward the way
                    // through without going into a hedge, and when he is far, goes back the way it came and lies down at its place.
                    AFeyMound* Mz = nullptr; for (const TWeakObjectPtr<AFeyMound>& P : AFeyMound::All()) if (P.IsValid() && P->GetDistrict() == Maze) Mz = P.Get();
                    auto MzDone = [&]() { Uncam(); R->bPlaced = false; R->CrackStep = 66; R->PhaseStart = Now; };
                    if (!Mz) { MzDone(); return; }
                    const FVector Hm = Mz->GetHome(); const FVector2D Fc = Mz->GetHomeFace();
                                        if (!R->bPlaced) { Uncam(); R->bPlaced = true; R->OrchidSub = 0; R->PkT0 = Now; R->Hits1 = 0; R->MinDist = 0.f; Put(FVector(FVector2D(Hm) + Fc * 470.f, Hm.Z), FVector(Fc, 0.f)); return; }
                    const double T = Now - R->PkT0;
                    if (R->OrchidSub >= 2)
                    {
                        FCollisionQueryParams Q(SCENE_QUERY_STAT(MazeMoundHedge), false, Mz); Q.AddIgnoredActor(Chuck);
                        R->Hits1 += Chuck->GetWorld()->OverlapAnyTestByChannel(FeyWorld(Mz->GetLocal()) + FVector(0, 0, 110.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(65.f), Q) ? 1 : 0;
                        R->MinDist = FMath::Max(R->MinDist, static_cast<float>(FVector::Dist2D(Mz->GetLocal(), Hm)));
                    }
                    if (R->OrchidSub == 0)   // at the branch's mouth: it rises
                    {
                        if (Mz->GetState() != AFeyMound::EState::Lying) { R->OrchidSub = 1; R->PkT0 = Now; return; }
                        if (T > 8.) { Check(false, TEXT("maze_mound_rises")); MzDone(); }
                        return;
                    }
                    const TArray<FVector2D>& MzWay = MazeRoute();
                    if (R->OrchidSub == 1)   // risen: he walks on along the way through, round its corners
                    {
                        if (T < .1) return;
                        const FVector2D Mouth = FVector2D(Hm) + Fc * 300.f; float Bd = 1e9f;
                        for (int32 K = 0; K < MzWay.Num(); ++K) { const float D = FVector2D::Distance(MzWay[K], Mouth); if (D < Bd) { Bd = D; R->Aimed0 = K + 1; } }
                        R->OrchidSub = 2; R->PkT0 = Now; return;
                    }
                    const float Gap = static_cast<float>(FVector::Dist2D(Mz->GetLocal(), FeyLocal(Chuck->GetActorLocation())));
                    if (R->OrchidSub == 2)   // it follows him (he waits when it falls behind); then he is far away
                    {
                        const AFeyMound::EState Sm = Mz->GetState();
                        if (T < 25. && R->MinDist < 1000.f && (Sm == AFeyMound::EState::Chase || Sm == AFeyMound::EState::Rise || Sm == AFeyMound::EState::Tell || Sm == AFeyMound::EState::Lash || Sm == AFeyMound::EState::Recover) && MzWay.IsValidIndex(R->Aimed0))
                        {
                            const FVector L = FeyLocal(Chuck->GetActorLocation());
                            if (FVector::Dist2D(L, FVector(MzWay[R->Aimed0], 0.f)) < 90.f) ++R->Aimed0;
                            if (Gap > 650.f || !MzWay.IsValidIndex(R->Aimed0)) { Chuck->SetRunHeld(false); Chuck->SetTestStickWorld(FVector::ZeroVector); return; }
                            Drive(FVector(MzWay[R->Aimed0], 0.f) - L); Chuck->SetRunHeld(Gap < 520.f); return;
                        }
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_MAZE_MOUND_FOLLOW out=%.0f state=%s seconds=%.1f route_index=%d"), R->MinDist, Mz->GetStateName(), T, R->Aimed0);
                        Chuck->SetTestStickWorld(FVector::ZeroVector);
                        FVector2D Far = FVector2D(Hm); float Fd = 0.f;
                        for (const FVector2D& Q : MzWay) { const float D = FVector2D::Distance(Q, FVector2D(Mz->GetLocal())); if (D > Fd && D < 4000.f) { Fd = D; Far = Q; } }
                        Put(FVector(Far, Hm.Z), FVector(Fc, 0.f)); R->OrchidSub = 3; R->PkT0 = Now; return;
                    }
                    if (Mz->GetState() != AFeyMound::EState::Lying && T < 60.) return;
                    const float Back = static_cast<float>(FVector::Dist2D(Mz->GetLocal(), Hm));
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_MAZE_MOUND_CHASE out=%.0f hedge_frames=%d state=%s back=%.0f seconds=%.1f"), R->MinDist, R->Hits1, Mz->GetStateName(), Back, T);
                    Check(R->MinDist > 600.f, TEXT("maze_mound_follows"));
                    Check(R->Hits1 == 0, TEXT("maze_mound_no_hedge"));
                    Check(Mz->GetState() == AFeyMound::EState::Lying && Back < 80.f, TEXT("maze_mound_returns"));
                    MzDone(); return;
                }
                FVector2D Hub; float R0, Pitch, Rmax, Tall; MazeRings(Hub, R0, Pitch, Rmax, Tall);
                const FView& V = Views[Vi]; const float Z = LandZ(Maze, V.P.X, V.P.Y);
                const FVector2D Rad = (V.P - Hub).GetSafeNormal(), Tn(-Rad.Y, Rad.X);
                const FVector2D E2 = V.P + V.In * V.Over + Tn * V.Along;
                Cam(FVector(E2, Z + V.Up), FVector(V.P, Z + V.AimUp));
                const float Ph = Since - Vi * 1.6f;
                if (Ph > .8f && Ph < .8f + FApp::GetDeltaTime() * 1.5f) Shot(V.Name);
                return;
            }
            // ---- (2026-11-24) the small delights (FeyDelights.h): each found and tried, with stills.
            case 66: case 70: case 73: case 76:   // load the district for the next tries; wait for its delights
            {
                const int32 Dd = Step == 66 ? Riverbank : Step == 70 ? LilyMere : Step == 73 ? Highmeadow : Deepwood;
                if (!R->bPlaced) { Uncam(); Map->LoadNow(Dd); Chuck->ResetAtLocation(FeyCheckpointWorld(Dd)); R->bPlaced = true; R->PhaseStart = Now; return; }
                AFeyDelights* Dl = DelightsOf(Dd);
                if ((!Dl || !Dl->IsBuilt()) && Since < 10.f) return;
                Check(Dl && Dl->IsBuilt(), TEXT("delights_built"));
                R->bPlaced = false; R->CrackStep = Dl ? Step + 1 : (Step == 66 ? 70 : Step == 70 ? 73 : Step == 73 ? 76 : 80); R->PhaseStart = Now; R->OrchidSub = 0; return;
            }
            case 67:   // a fairy ring: walked into, the music dips, a bell, motes
            {
                AFeyDelights* Dl = DelightsOf(Riverbank);
                if (!Dl->GetRings().Num()) { Check(false, TEXT("ring_built")); R->CrackStep = 68; return; }
                const AFeyDelights::FRing& Rg = Dl->GetRings()[0];
                if (!R->bPlaced) { Put(Rg.C + FVector(Rg.R + 260.f, 0, 0), FVector(-1, 0, 0)); R->Hits0 = AFeyDelights::RingVisits; R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since < 2.4f && FVector::Dist2D(FeyLocal(Chuck->GetActorLocation()), Rg.C) > 30.f) { Drive(Rg.C - FeyLocal(Chuck->GetActorLocation())); return; }
                if (Since < 4.5f) { if (Since > 3.4f && !R->bShort) { Cam(Rg.C + FVector(420.f, 260.f, 230.f), Rg.C + FVector(0, 0, 30.f)); } if (Since > 4.2f && !R->bShort) { Shot(TEXT("FairyRing")); R->bShort = true; } return; }
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DELIGHT_RING visits=%d dip=%.2f"), AFeyDelights::RingVisits - R->Hits0, AFeyDelights::MusicDip);
                Check(AFeyDelights::RingVisits > R->Hits0, TEXT("ring_entered"));
                Check(AFeyDelights::MusicDip < .8f, TEXT("ring_music_dips"));
                Uncam(); R->bShort = false; R->bPlaced = false; R->CrackStep = 68; R->PhaseStart = Now; return;
            }
            case 68:   // a puffball scratched, and one walked through: gold spores
            {
                AFeyDelights* Dl = DelightsOf(Riverbank);
                if (Dl->GetPuffs().Num() < 2) { Check(false, TEXT("puffs_built")); R->CrackStep = 69; return; }
                const FVector P0 = Dl->GetPuffs()[0].P;
                if (!R->bPlaced) { Put(P0 + FVector(70.f, 0, 0), FVector(-1, 0, 0)); R->Hits0 = AFeyDelights::Bursts; R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since > .6f && R->OrchidSub == 0) { FeyScratch(Chuck, Chuck->GetActorLocation(), (FeyWorld(P0) - Chuck->GetActorLocation()).GetSafeNormal2D(), 120.f); R->OrchidSub = 1; }
                if (Since > .7f && Since < 1.6f) Cam(P0 + FVector(260.f, 180.f, 120.f), P0 + FVector(0, 0, 40.f));
                if (Since > 1.4f && !R->bShort) { Shot(TEXT("Spores")); R->bShort = true; }
                if (Since < 2.f) return;
                Check(AFeyDelights::Bursts > R->Hits0, TEXT("puff_scratched_bursts"));
                Uncam(); R->bShort = false; R->bPlaced = false; R->CrackStep = 69; R->PhaseStart = Now; return;
            }
            case 69:
            {
                // (one standing, away from the first, which the scratch may have taken with its neighbours)
                AFeyDelights* Dl = DelightsOf(Riverbank); int32 Pi = -1;
                for (int32 I = 1; I < Dl->GetPuffs().Num() && Pi < 0; ++I) if (Dl->GetPuffs()[I].Gone < 0.f && FVector::Dist2D(Dl->GetPuffs()[I].P, Dl->GetPuffs()[0].P) > 400.f) Pi = I;
                if (Pi < 0) { Check(false, TEXT("puff_to_walk")); R->bPlaced = false; R->CrackStep = 70; R->PhaseStart = Now; return; }
                const FVector P1 = Dl->GetPuffs()[Pi].P;
                if (!R->bPlaced) { Put(P1 + FVector(260.f, 0, 0), FVector(-1, 0, 0)); R->Hits0 = AFeyDelights::Bursts; R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since < 3.f && AFeyDelights::Bursts == R->Hits0) { Drive(P1 - FeyLocal(Chuck->GetActorLocation())); return; }
                Check(AFeyDelights::Bursts > R->Hits0, TEXT("puff_walked_bursts"));
                R->bPlaced = false; R->CrackStep = 70; R->PhaseStart = Now; return;
            }
            case 71:   // the wisps: each time he nears the first, they drift on; at the end, cigarettes by the hidden pool
            {
                AFeyDelights* Dl = DelightsOf(LilyMere);
                if (Dl->GetWisps().Num() != 3 || Dl->GetWispWay().Num() < 3) { Check(false, TEXT("wisps_built")); R->CrackStep = 72; return; }
                if (!R->bPlaced) { const FVector W0 = Dl->GetWispWay()[0]; Put(W0 + FVector(900.f, -900.f, 0), FVector(-1, 1, 0)); R->Hits0 = AFeyDelights::WispMoves; R->Hits1 = 0; R->MinDist = 2.f; R->Cigs0 = Chuck->GetCigarettes(); R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since > 1.f && Since < 1.9f) { const FVector A = Dl->GetWisps()[0].At; Cam(A + FVector(500.f, -380.f, 140.f), A); }
                if (Since > 1.5f && !R->bShort) { Shot(TEXT("Wisps")); R->bShort = true; }
                if (Since < 2.f) return;
                if (Since < 2.05f) Uncam();
                // He follows the first light wherever it has got to.
                const int32 Last = Dl->GetWispWay().Num() - 1;
                if (Since < 50.f && (Dl->GetWispLead() < Last || Chuck->GetCigarettes() == R->Cigs0))
                {
                    const FVector Want = Dl->GetWispLead() < Last ? Dl->GetWisps()[0].At : Dl->GetWispWay().Last();
                    const FVector L = FeyLocal(Chuck->GetActorLocation());
                    if (FVector::Dist2D(L, Want) > 40.f) Drive(Want - L);
                    // (stuck on a root or a pool's edge for 8 s: logged, and put a little nearer, as a player would go round)
                    if (Dl->GetWispLead() != R->Hits1) { R->Hits1 = Dl->GetWispLead(); R->MinDist = Since; }
                    else if (Since - R->MinDist > 8.f)
                    {
                        FHitResult Hit; FCollisionQueryParams Q; Q.AddIgnoredActor(Chuck);
                        const FVector From = Chuck->GetActorLocation(), Dir = FeyWorld(Want) - FeyWorld(L); 
                        const bool bHit = Chuck->GetWorld()->SweepSingleByChannel(Hit, From, From + Dir.GetSafeNormal2D() * 150.f, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(25.f), Q);
                        const FVector HL = bHit ? FeyLocal(Hit.ImpactPoint) : FVector::ZeroVector;
                        const auto* WIsm = bHit ? Cast<UInstancedStaticMeshComponent>(Hit.GetComponent()) : nullptr;
                        if (WIsm && Hit.Item >= 0) { FTransform T; WIsm->GetInstanceTransform(Hit.Item, T, true); const FVector C = FeyLocal(T.GetLocation());
                            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DELIGHT_WISPS_BLOCKER centre=%.0f,%.0f scale=%.2f"), C.X, C.Y, T.GetScale3D().X); }
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DELIGHT_WISPS_BLOCK mesh=%s hit=%d actor=%s comp=%s at=%.0f,%.0f,%.0f nz=%.2f feet_z=%.0f"), WIsm && WIsm->GetStaticMesh() ? *WIsm->GetStaticMesh()->GetName() : TEXT("-"), bHit, bHit && Hit.GetActor() ? *Hit.GetActor()->GetName() : TEXT("-"), bHit && Hit.GetComponent() ? *Hit.GetComponent()->GetName() : TEXT("-"), HL.X, HL.Y, HL.Z, Hit.ImpactNormal.Z, L.Z);
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DELIGHT_WISPS_ASSIST lead=%d at=%.0f,%.0f"), R->Hits1, L.X, L.Y); Put(Want + (L - Want).GetSafeNormal2D() * 450.f, Want - L); R->MinDist = Since;
                    }
                    return;
                }
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DELIGHT_WISPS moves=%d lead=%d cigarettes=%d"), AFeyDelights::WispMoves - R->Hits0, Dl->GetWispLead(), Chuck->GetCigarettes() - R->Cigs0);
                Check(Dl->GetWispLead() == Last, TEXT("wisps_lead_on"));
                Check(Chuck->GetCigarettes() > R->Cigs0, TEXT("wisps_cigarettes"));
                { const FVector E = Dl->GetWispWay().Last(); Cam(E + FVector(380.f, 300.f, 190.f), E + FVector(0, 0, 60.f)); }
                R->bShort = false; R->bPlaced = false; R->CrackStep = 72; R->PhaseStart = Now; return;
            }
            case 72:   // the koi: he lands on a pad near them and they scatter
            {
                AFeyDelights* Dl = DelightsOf(LilyMere);
                if (Since > .5f && !R->bShort) { Shot(TEXT("WispsEnd")); R->bShort = true; }
                if (Since < 1.f) return;
                if (!Dl->GetKoi().Num()) { Check(false, TEXT("koi_built")); Uncam(); R->bShort = false; R->CrackStep = 73; return; }
                const AFeyDelights::FKoi& K = Dl->GetKoi()[0];
                if (!R->bPlaced)
                {
                    Uncam(); FVector Pad(K.Home, 0.f); float Bd = 1e9f;
                    for (const FVector& Pd : FeyMap::LilyPads()) { const float Dp = FVector2D::Distance(FVector2D(Pd), K.At); if (Dp < Bd) { Bd = Dp; Pad = FVector(Pd.X, Pd.Y, 0.f); } }
                    R->PadAt = Pad; Chuck->ResetAtLocation(FeyWorld(Pad + FVector(0, 0, 220.f))); R->Hits0 = AFeyDelights::KoiScatters; R->bPlaced = true; R->PhaseStart = Now; return;
                }
                if (Since > .9f && Since < 1.6f) Cam(R->PadAt + FVector(-450.f, 320.f, 420.f), R->PadAt);
                if (Since > 1.4f && R->OrchidSub == 0) { Shot(TEXT("Koi")); R->OrchidSub = 1; }
                if (Since < 2.5f) return;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DELIGHT_KOI koi=%d scattered=%d"), Dl->GetKoi().Num(), AFeyDelights::KoiScatters - R->Hits0);
                Check(AFeyDelights::KoiScatters > R->Hits0, TEXT("koi_scatter"));
                Uncam(); R->bShort = false; R->bPlaced = false; R->CrackStep = 73; R->PhaseStart = Now; return;
            }
            case 74:   // the swans below the overlook; the rainbow in the rapids' spray, with the sun behind and against it
            {
                AFeyDelights* Dl = DelightsOf(Highmeadow);
                Check(Dl->GetSwanCount() == 7, TEXT("swans_built")); Check(!Dl->GetRainbow().IsZero(), TEXT("rainbow_built"));
                // The middle swan straight out from the overlook: its time into the crossing.
                const FVector2D O = FeyMap::OverlookAt(); const float Oz = LandZ(Highmeadow, O.X, O.Y);
                float Best = 1e9f, Tb = 0.f; for (float T = 0.f; T < 130.f; T += .5f) { const float D = FMath::Abs(AFeyDelights::SwanAt(3, T).Y - O.Y + 1500.f); if (D < Best) { Best = D; Tb = T; } }
                AFeyDelights::SwanHold = Tb;
                const FVector Mid = AFeyDelights::SwanAt(3, Tb);
                {   // (2026-11-25) nothing under the crossing within 2.5 m of a swan: traced down along the whole line
                    float Clear = 1e9f; FVector Worst = FVector::ZeroVector;
                    FCollisionQueryParams Q; Q.AddIgnoredActor(Dl);
                    for (float T = 0.f; T < 160.f; T += 1.f) for (int32 I = 0; I < 7; ++I)
                    {
                        const FVector Sw = AFeyDelights::SwanAt(I, T); if (FMath::Abs(Sw.Y - O.Y) > 16000.f) continue;
                        FHitResult Hit; const FVector Sww = FeyWorld(Sw);
                        if (Chuck->GetWorld()->LineTraceSingleByChannel(Hit, Sww + FVector(0, 0, 300.f), Sww - FVector(0, 0, 6000.f), ECC_Visibility, Q))
                        {
                            const float C = Sw.Z - FeyLocal(Hit.ImpactPoint).Z; if (C < Clear) { Clear = C; Worst = Sw; }
                            if (C < 250.f && I == 0) { const auto* Ism = Cast<UInstancedStaticMeshComponent>(Hit.GetComponent());
                                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DELIGHT_SWANS_LOW t=%.0f at=%.0f,%.0f,%.0f clear=%.0f land=%.0f hit=%s"), T, Sw.X, Sw.Y, Sw.Z, C, LandZ(FeyMap::DistrictAt(Sw.X, Sw.Y), Sw.X, Sw.Y),
                                    Ism && Ism->GetStaticMesh() ? *Ism->GetStaticMesh()->GetName() : Hit.GetComponent() ? *Hit.GetComponent()->GetName() : TEXT("-")); }
                        }
                    }
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DELIGHT_SWANS_CLEAR min_cm=%.0f at=%.0f,%.0f,%.0f out_m=%.0f"), Clear, Worst.X, Worst.Y, Worst.Z, (O.X - Mid.X) / 100.f);
                    Check(Clear > 250.f, TEXT("swans_clear"));
                }
                Cam(FVector(O.X - 150.f, O.Y - 200.f, Oz + 120.f), Mid);
                R->CrackStep = 75; R->bShort = false; R->PhaseStart = Now; return;
            }
            case 75:
            {
                AFeyDelights* Dl = DelightsOf(Highmeadow);
                if (Since > 1.2f && R->OrchidSub == 0) { Shot(TEXT("Swans")); R->OrchidSub = 1; }
                // (2026-12-08, the user: "make swans look better") the middle swan close, from ahead-side and from below-behind
                if (R->OrchidSub == 1 || R->OrchidSub == 10)
                {
                    const FVector Sw = AFeyDelights::SwanAt(3, AFeyDelights::SwanHold), Hd = (AFeyDelights::SwanAt(3, AFeyDelights::SwanHold + .5f) - Sw).GetSafeNormal2D(), Sd(-Hd.Y, Hd.X, 0.f);
                    if (R->OrchidSub == 1 && Since > 1.5f) { Cam(Sw + Hd * 260.f + Sd * 300.f + FVector(0, 0, 90.f), Sw + Hd * 30.f); R->OrchidSub = 10; }
                    if (R->OrchidSub == 10 && Since > 2.4f) { Shot(TEXT("SwanClose")); Cam(Sw - Hd * 240.f - Sd * 260.f - FVector(0, 0, 140.f), Sw); R->OrchidSub = 11; }
                }
                if (R->OrchidSub == 11 && Since > 3.3f) { Shot(TEXT("SwanUnder")); R->OrchidSub = 12; }
                if (Since > 3.6f && R->OrchidSub == 12)
                {
                    AFeyDelights::SwanHold = -1.f;
                    // The sun behind the eye: the spray 41 degrees round from the point opposite the sun, 18 m off.
                    const FVector A = FRotator(-10.f, 168.f, 0.f).Vector(), Ring = FRotator(0.f, 41.f, 0.f).RotateVector(FVector(A.X, A.Y, 0.f).GetSafeNormal());
                    const FVector Sp = Dl->GetRainbow(); Cam(Sp - Ring * 1800.f + FVector(0, 0, 80.f), Sp); R->OrchidSub = 2;
                }
                if (Since > 4.7f && R->OrchidSub == 2) { Shot(TEXT("Rainbow")); R->OrchidSub = 3; }
                if (Since > 5.f && R->OrchidSub == 3) { const FVector A = FRotator(-10.f, 168.f, 0.f).Vector(), Sp = Dl->GetRainbow(); Cam(Sp + FVector(A.X, A.Y, 0.f).GetSafeNormal() * 1800.f + FVector(0, 0, 80.f), Sp); R->OrchidSub = 4; }
                if (Since > 6.1f && R->OrchidSub == 4) { Shot(TEXT("RainbowAgainstSun")); R->OrchidSub = 5; }
                if (Since < 6.4f) return;
                Uncam();
                // A signpost turns while he looks away from it.
                if (!Dl->GetSigns().Num()) { Check(false, TEXT("signs_turn_built")); R->CrackStep = 76; R->bPlaced = false; R->PhaseStart = Now; return; }
                const FVector S0 = Dl->GetSigns()[0].At; Put(S0 + FVector(600.f, 0, 0), FVector(1, 0, 0)); R->Hits0 = AFeyDelights::SignTurns; R->CrackStep = 79; R->PhaseStart = Now; return;
            }
            case 79:
            {
                if (Since < 20.f && AFeyDelights::SignTurns == R->Hits0) return;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DELIGHT_SIGNS turns=%d after=%.1f"), AFeyDelights::SignTurns - R->Hits0, Since);
                Check(AFeyDelights::SignTurns > R->Hits0, TEXT("sign_turns_unseen"));
                R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 76; R->PhaseStart = Now; return;
            }
            case 77:   // the Deepwood's crows: perched and watching; one taking off when he comes close
            {
                AFeyDelights* Dl = DelightsOf(Deepwood);
                if (!R->bPlaced) { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DELIGHT_CROWS crows=%d"), Dl->GetCrows().Num()); Check(Dl->GetCrows().Num() >= 6, TEXT("crows_built")); }
                if (!Dl->GetCrows().Num()) { R->CrackStep = 80; return; }
                const FVector Cw = Dl->GetCrows()[0].At;
                if (!R->bPlaced) { Put(Cw + FVector(900.f, 0, 0), FVector(-1, 0, 0)); R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since > 1.2f && Since < 2.1f) Cam(Cw + FVector(240.f, 160.f, 90.f), Cw + FVector(0, 0, 20.f));
                if (Since > 1.8f && R->OrchidSub == 0) { Shot(TEXT("Crow")); R->OrchidSub = 1; }
                if (Since < 2.2f) return;
                Uncam();
                R->Hits0 = AFeyDelights::CrowFlights; R->CrackStep = 78; R->bPlaced = false; R->PhaseStart = Now; return;
            }
            case 78:
            {
                // (a crow still on its perch: one may have flown off on a whim meanwhile)
                AFeyDelights* Dl = DelightsOf(Deepwood);
                if (!R->bPlaced) { R->Hits1 = 0; for (int32 I = 0; I < Dl->GetCrows().Num(); ++I) if (Dl->GetCrows()[I].Fly < 0.f) { R->Hits1 = I; break; } }
                const FVector Cw = Dl->GetCrows()[R->Hits1].Perch;
                if (!R->bPlaced) { Put(Cw + FVector(700.f, 0, 0), FVector(-1, 0, 0)); R->Hits0 = AFeyDelights::CrowFlights; R->bPlaced = true; R->PhaseStart = Now; return; }
                if (Since < 6.f && AFeyDelights::CrowFlights == R->Hits0) { Drive(Cw - FeyLocal(Chuck->GetActorLocation())); return; }
                // Its flight (or the give-up) began: a still of it in the air 0.8 s on.
                if (R->OrchidSub == 1) { R->OrchidSub = 2; R->MinDist = Since; return; }
                if (R->OrchidSub >= 2 && Since - R->MinDist < 1.2f) { const FVector A = Dl->GetCrows()[R->Hits1].At; Cam(A + FVector(500.f, 300.f, 150.f), A); if (Since - R->MinDist > .8f && R->OrchidSub == 2) { Shot(TEXT("CrowFlight")); R->OrchidSub = 3; } return; }
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DELIGHT_CROW_FLIGHT flights=%d"), AFeyDelights::CrowFlights - R->Hits0);
                Check(AFeyDelights::CrowFlights > R->Hits0, TEXT("crow_takes_off"));
                Uncam(); R->bPlaced = false; R->CrackStep = 81; R->PhaseStart = Now; return;
            }
            case 81:   // (2026-11-25) the plants react to him: a Deepwood fern from a fixed camera, him 20 m off, then in it
            {
                if (!R->bPlaced)
                {
                    // The fern nearest the crows' first perch, of the Feywild's own (M_FeyFern), on the Deepwood's ground.
                    const FVector Near = DelightsOf(Deepwood)->GetCrows().Num() ? DelightsOf(Deepwood)->GetCrows()[0].Perch : FVector(-70000.f, -33000.f + DeepShift, 0.f);
                    float Best = 1e18f; R->PadAt = FVector::ZeroVector;
                    for (TObjectIterator<UHierarchicalInstancedStaticMeshComponent> It; It; ++It)
                    {
                        if (It->GetWorld() != Chuck->GetWorld() || !It->GetMaterial(0) || !It->GetMaterial(0)->GetName().Contains(TEXT("FeyFern"))) continue;
                        for (int32 I = 0; I < It->GetInstanceCount(); I += 3)
                        {
                            FTransform T; It->GetInstanceTransform(I, T, true); const FVector Lc = FeyLocal(T.GetLocation());
                            if (FeyMap::DistrictAt(Lc.X, Lc.Y) != Deepwood) continue;
                            const float D2 = FVector::DistSquared2D(Lc, Near); if (D2 < Best) { Best = D2; R->PadAt = Lc; }
                        }
                    }
                    if (R->PadAt.IsZero()) { Check(false, TEXT("fern_found")); R->CrackStep = 80; return; }
                    AChultFoliageFade::bTestKeepOn = true;
                    Put(R->PadAt + FVector(2000.f, 0, 0), FVector(-1, 0, 0)); R->bPlaced = true; R->OrchidSub = 20; R->PhaseStart = Now; return;
                }
                const FVector F = R->PadAt, Eye = F + FVector(170.f, 230.f, 120.f);
                Cam(Eye, F + FVector(0, 0, 25.f));
                if (R->OrchidSub == 20 && Since > 1.2f) { Shot(TEXT("FernFar")); R->OrchidSub = 21; }
                if (R->OrchidSub == 21 && Since > 1.5f) { Put(F, FVector(1, 1, 0)); R->OrchidSub = 22; R->MinDist = Since; }
                if (R->OrchidSub == 22 && Since - R->MinDist > 1.2f) { Shot(TEXT("FernNear")); R->OrchidSub = 23; }
                if (Since < 3.2f) return;
                AChultFoliageFade::bTestKeepOn = false; R->OrchidSub = 0;
                Uncam(); R->bPlaced = false; R->CrackStep = 80; R->PhaseStart = Now; return;
            }
            case 80:   // (2026-11-24, the user: the redcaps too dark, the maze's most) A maze redcap, lit by its own fill
            {
                if (!R->bPlaced) { Map->LoadNow(Maze); Chuck->ResetAtLocation(FeyCheckpointWorld(Maze)); R->bPlaced = true; R->PhaseStart = Now; return; }
                AFeyLife* Ml = LifeOf(Maze);
                if ((!Ml || !Ml->GetRedcaps().Num()) && Since < 10.f) return;
                if (!Ml || !Ml->GetRedcaps().Num()) { Check(false, TEXT("maze_redcaps")); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 92; return; }
                const FVector Rc = FeyLocal(Ml->GetRedcaps()[0]->GetActorLocation());
                if (R->OrchidSub < 10) { Ml->GetRedcaps()[0]->ResetToPost(); Cam(Rc + FVector(260.f, 120.f, 60.f), Rc + FVector(0, 0, 10.f)); R->OrchidSub = 10; R->PhaseStart = Now; return; }
                if (Since > 1.f && R->OrchidSub == 10) { Shot(TEXT("MazeRedcap")); R->OrchidSub = 11; }
                if (Since < 1.3f) return;
                Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 92; R->PhaseStart = Now; return;
            }
            // ---- (2026-11-25, docs/regions/FEYWILD-HARE.md) The great hares, in Highmeadow: 82 the herds stand (a still of one
            // grazing), 83 a run at one makes it shy, 84 a walk up to one and the talk key puts him on it, 85 the bound and the
            // leap, 86 pollen halves it, 87 it refuses a threshold's mouth, 88 on the way to the maze it throws him (no Sanity
            // lost) and bolts, 89 Roll slides him off and the talk key puts him back on, 90 a death puts every hare home.
            case 92:   // (the hares) the Crossroads' herd stands on its open ground
            {
                if (!R->bPlaced) { Map->LoadNow(FeyMap::Crossroads); Chuck->ResetAtLocation(FeyCheckpointWorld(FeyMap::Crossroads)); R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return; }
                AFeyLife* Cl = LifeOf(FeyMap::Crossroads);
                const int32 N = Cl ? Cl->GetHares().Num() : 0;
                if (N < 2 && Since < 12.f) return;
                if (R->OrchidSub == 0) { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_CROSSROADS hares=%d"), N); Check(N >= 4, TEXT("hares_crossroads")); R->OrchidSub = 1; R->MinDist = Since; }
                if (N >= 1) { const FVector L = FeyLocal(Cl->GetHares()[0]->GetActorLocation()); Cam(L + FVector(260.f, 200.f, 90.f), L + FVector(0, 0, 30.f)); }
                if (R->OrchidSub == 1 && Since - R->MinDist > 1.5f) { Shot(TEXT("HareCrossroads")); R->OrchidSub = 2; }
                if (Since - R->MinDist < 1.8f) return;
                Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 82; R->PhaseStart = Now; return;
            }
            case 82: case 83: case 84: case 85: case 86: case 87: case 88: case 89: case 90: case 91: case 93:
            {
                if (Step == 82 && !R->bPlaced) { Map->LoadNow(Highmeadow); Chuck->ResetAtLocation(FeyCheckpointWorld(Highmeadow)); AFeyHare::bTestStick = false; R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return; }
                AFeyLife* Hl = LifeOf(Highmeadow);
                const TArray<AFeyHare*> Hares = Hl ? Hl->GetHares() : TArray<AFeyHare*>();
                if (Hares.Num() < 4 && Step == 82 && Since < 12.f) return;
                if (Hares.Num() < 2) { Check(false, TEXT("hares_spawned")); R->CrackStep = 99; return; }
                auto HL = [&](int32 I) { return FeyLocal(Hares[I]->GetActorLocation()); };
                const FVector C = FeyLocal(Chuck->GetActorLocation());
                auto Behind = [&](AFeyHare* H, float Back, float Up) { const FVector L = FeyLocal(H->GetActorLocation()), F = H->GetActorForwardVector(), Rt = H->GetActorRightVector(); Cam(L - F * Back + Rt * Back * .7f + FVector(0, 0, Up), L + FVector(0, 0, 20.f)); };
                switch (Step)
                {
                case 82:
                    if (R->OrchidSub == 0)
                    {
                        Check(Hares.Num() >= 4, TEXT("hares_spawned"));
                        // (2026-11-26) a herd just inside each way in (2026-11-28: its one way in, from Dense Wood 2)
                        for (int32 Th = 0; Th < Thresholds; ++Th)
                        {
                            const FThreshold& Wy = Threshold(Th);
                            if (Wy.B != Highmeadow || Wy.A != FeyMap::DenseWood2) continue;
                            float Near = 1e9f; for (int32 I = 0; I < Hares.Num(); ++I) Near = FMath::Min(Near, static_cast<float>(FVector2D::Distance(FVector2D(FeyLocal(Hares[I]->GetHome())), Wy.PB)));
                            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_ENTRANCE from=%s nearest=%.0f hares=%d"), FeyMap::District(Wy.A).Name, Near, Hares.Num());
                            Check(Near < 4500.f, TEXT("hare_near_entrance"));
                        }
                        R->OrchidSub = 1; R->MinDist = Since;
                    }
                    Behind(Hares[0], 260.f, 40.f);
                    if (Since - R->MinDist > 2.5f && R->OrchidSub == 1) { Shot(TEXT("HareGraze")); R->OrchidSub = 2; }
                    if (Since - R->MinDist < 3.f) return;
                    Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = FPlatformMisc::GetEnvironmentVariable(TEXT("CHUCK_FEY_HARE_POSES")).IsEmpty() ? 83 : 91; R->PhaseStart = Now; return;
                case 91:   // (developer use: CHUCK_FEY_HARE_POSES=1) hare 0 held in each pose, seen from its side
                {
                    struct FP { AFeyHare::EState S; float V, Ph; bool bAir; const TCHAR* N; };
                    static const FP Poses[] = {{AFeyHare::EState::Graze, 0, 0, false, TEXT("Graze")}, {AFeyHare::EState::Alert, 0, 0, false, TEXT("Alert")}, {AFeyHare::EState::Hop, 150, 0, false, TEXT("Hop0")}, {AFeyHare::EState::Hop, 150, .5f, false, TEXT("Hop50")},
                                               {AFeyHare::EState::Ridden, 550, 0, false, TEXT("Bound00")}, {AFeyHare::EState::Ridden, 550, .2f, false, TEXT("Bound20")}, {AFeyHare::EState::Ridden, 550, .4f, false, TEXT("Bound40")}, {AFeyHare::EState::Ridden, 550, .55f, false, TEXT("Bound55")},
                                               {AFeyHare::EState::Ridden, 550, .7f, false, TEXT("Bound70")}, {AFeyHare::EState::Ridden, 550, .85f, false, TEXT("Bound85")}, {AFeyHare::EState::Ridden, 550, .5f, true, TEXT("Air")}, {AFeyHare::EState::Rear, 0, 0, false, TEXT("Rear")}};
                    const int32 K = R->OrchidSub;
                    if (K >= UE_ARRAY_COUNT(Poses)) { AFeyHare::bPoseHold = false; Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 83; R->PhaseStart = Now; return; }
                    AFeyHare::bPoseHold = true; AFeyHare::PoseState = Poses[K].S; AFeyHare::PoseSpeed = Poses[K].V; AFeyHare::PosePhase = Poses[K].Ph; AFeyHare::bPoseAir = Poses[K].bAir;
                    AFeyHare* H = Hares[0]; const FVector L = HL(0);
                    Cam(L + H->GetActorRightVector() * 330.f + FVector(0, 0, 25.f), L + FVector(0, 0, 15.f));
                    if (Since > 1.6f) { Shot(*FString::Printf(TEXT("HarePose_%s"), Poses[K].N)); ++R->OrchidSub; R->PhaseStart = Now; }
                    return;
                }
                case 83:   // (2026-11-26, the user: no running away) run straight at hare 0 from 5.5 m: it stays, and lets him ride
                {
                    static int32 HareWay = 0;
                    if (!R->bPlaced) { if (Since < 1.f || (Since < 8.f && Hares[0]->GetState() != AFeyHare::EState::Graze && Hares[0]->GetState() != AFeyHare::EState::Alert)) return; const FVector H = HL(0); FVector From = FVector(550.f, 0, 0);
                        // (a clear run in: the first of eight ways with nothing between him and it)
                        // (2026-11-30: if he stalls on a way the sweep thought clear, the next way is tried; HareWay remembers where it got to)
                        for (int32 K = HareWay; K < 8; ++K)
                        {
                            const FVector D = FRotator(0, 45.f * K, 0).Vector() * 550.f; FHitResult Hb; FCollisionQueryParams Qb(SCENE_QUERY_STAT(HareRunIn), false, Hares[0]); Qb.AddIgnoredActor(Chuck);
                            if (!Chuck->GetWorld()->SweepSingleByChannel(Hb, FeyWorld(H + D + FVector(0, 0, 60.f)), FeyWorld(H + D * .2f + FVector(0, 0, 60.f)), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.f, 50.f), Qb)) { From = D; HareWay = K; break; }
                        }
                        Put(H + From, -From); R->PadAt = H; R->Aimed0 = 0; R->Hits0 = AFeyHare::Shies; R->MinDist = 1e9f; R->bPlaced = true; R->PhaseStart = Now; return; }
                    R->MinDist = FMath::Min(R->MinDist, static_cast<float>(FVector::Dist2D(C, HL(0)))); if (Hares[0]->GetState() == AFeyHare::EState::Shy || Hares[0]->GetState() == AFeyHare::EState::Bolt) R->Aimed0 = 1;
                    if (Since < 4.5f && FVector::Dist2D(C, HL(0)) > 110.f && R->OrchidSub == 0) { Drive(HL(0) - C); return; }
                    if (R->OrchidSub == 0 && R->MinDist >= 200.f && R->Aimed0 == 0 && AFeyHare::Shies == R->Hits0 && HareWay < 7)
                    { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_RUNIN_STALLED way=%d closest=%.0f (next way)"), HareWay, R->MinDist); ++HareWay; R->bPlaced = false; R->PhaseStart = Now; return; }
                    if (R->OrchidSub == 0) { R->OrchidSub = 1; R->MinDist = FMath::Min(R->MinDist, static_cast<float>(FVector::Dist2D(C, HL(0)))); R->PhaseStart = Now; return; }   // (he has arrived: a still, then the checks)
                    if (Since < .5f) { Chuck->SetRunHeld(false); Chuck->SetTestStickWorld(FVector::ZeroVector); Behind(Hares[0], 300.f, 60.f); if (R->OrchidSub == 1 && Since > .3f) { Shot(TEXT("HareStays")); R->OrchidSub = 2; } return; }
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_STAYS shies=%d ran=%d closest=%.0f state=%s moved=%.0f"), AFeyHare::Shies - R->Hits0, R->Aimed0, R->MinDist, Hares[0]->GetStateName(), FVector::Dist2D(HL(0), R->PadAt));
                    Check(AFeyHare::Shies == R->Hits0 && R->MinDist < 200.f && R->Aimed0 == 0, TEXT("hare_stays_when_run_at")); HareWay = 0;   // (it may hop about as it grazes; it must not run)
                    Uncam(); Chuck->SetRunHeld(false); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 84; R->PhaseStart = Now; return;
                }
                case 84:   // a calm hare: walk up beside it, the prompt, the talk key, up its side and seated
                {
                    AFeyHare* H = Hares[1];
                    if (!R->bPlaced) { if (Since < 1.f || (Since < 8.f && H->GetState() != AFeyHare::EState::Graze && H->GetState() != AFeyHare::EState::Alert)) return; const FVector L = HL(1); Put(L - H->GetActorRightVector() * 95.f, H->GetActorForwardVector()); R->Hits0 = AFeyHare::Mounts; R->bPlaced = true; R->PhaseStart = Now; return; }
                    if (R->OrchidSub == 0 && Since > .6f)
                    {
                        // (2026-12-09) up to 3 s for him to settle beside it (a herd-mate's hop can jostle him as he is put down)
                        // (2026-12-10) the nearest calm hare is offered: a herd-mate that hopped up beside him counts (it had,
                        // in two packages: the prompt was for it, which is right)
                        AFeyHare* Offered = Chuck->GetMountPrompt();
                        const bool bPrompt = Offered != nullptr;
                        if (Offered && Offered != H) UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_PROMPT_OTHER dist=%.0f"), FVector::Dist2D(C, FeyLocal(Offered->GetActorLocation())));
                        if (!bPrompt && Since < 3.f) return;
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_PROMPT prompt=%d hare_state=%s dist=%.0f dz=%.0f hare_speed=%.0f can_ride=%d on_ground=%d gait=%s wait=%.1f"), bPrompt ? 1 : 0, H->GetStateName(), FVector::Dist2D(C, HL(1)),
                            Chuck->GetActorLocation().Z - H->GetActorLocation().Z, H->GetVelocity().Size2D(), Chuck->CanBeginRide() ? 1 : 0, Chuck->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0, Chuck->GetGaitName(), Since);
                        Check(bPrompt, TEXT("hare_prompt"));
                        Chuck->Interact(); R->OrchidSub = 1; R->MinDist = Since;
                    }
                    if (R->OrchidSub >= 1) { const FVector L = HL(1); Cam(L + H->GetActorRightVector() * -230.f + H->GetActorForwardVector() * 60.f + FVector(0, 0, 60.f), L + FVector(0, 0, 50.f)); }
                    if (R->OrchidSub == 1 && Since - R->MinDist > .45f) { Shot(TEXT("HareMounting")); R->OrchidSub = 2; }
                    if (R->OrchidSub == 2 && Since - R->MinDist > 1.6f) { Shot(TEXT("HareMounted")); R->OrchidSub = 3; }
                    if (Since - R->MinDist < 2.f || R->OrchidSub < 3) return;
                    Check(AFeyHare::Mounts > R->Hits0 && Chuck->IsRiding() && !Chuck->IsRideMounting() && Chuck->GetRideMount() != nullptr, TEXT("hare_mount"));
                    Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = Chuck->IsRiding() ? 85 : 89; R->PhaseStart = Now; return;
                }
                case 85:   // the bound toward the other herd (open meadow), then the leap
                {
                    AFeyHare* H = Chuck->GetRideMount(); if (!H) { Check(false, TEXT("hare_bound")); R->CrackStep = 89; return; }
                    const FVector Way = (HL(2) - HL(1)).GetSafeNormal2D();
                    if (!R->bPlaced) { AFeyHare::TopSpeed = 0.f; R->Hits0 = AFeyHare::Leaps; R->SpeedOut = 0.f; R->SpeedOutN = 0; R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return; }
                    if (Since > .5f) { R->SpeedOut += FApp::GetDeltaTime() * 1000.f; ++R->SpeedOutN; }   // (the frame time while he rides, for the record)
                    if (Since < 5.f && R->Frame % 20 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_RIDE t=%.1f speed=%.0f state=%s run=%d at=%s visible=%d cam=%.0f"), Since, H->GetVelocity().Size2D(), H->GetStateName(), Chuck->IsRunToggled() ? 1 : 0, *FeyLocal(H->GetActorLocation()).ToCompactString(), Chuck->GetMesh()->IsVisible() ? 1 : 0, FVector::Dist(Chuck->GetActorLocation(), Chuck->GetWorld()->GetFirstPlayerController()->PlayerCameraManager->GetCameraLocation()));
                    if (Since < 5.f) { Drive(Way); const FVector L = FeyLocal(H->GetActorLocation()); Cam(L - Way * 380.f + FVector(Way.Y, -Way.X, 0) * 120.f + FVector(0, 0, 260.f), L + FVector(0, 0, 50.f)); }
                    if (R->OrchidSub == 0 && Since > 2.6f) { Shot(TEXT("HareBound")); R->OrchidSub = 1; }
                    if (R->OrchidSub == 1 && Since > 3.4f) { Chuck->JumpPressed(); R->OrchidSub = 2; R->MinDist = Since; }
                    if (R->OrchidSub == 2 && Since - R->MinDist > .3f) { Shot(TEXT("HareLeap")); R->OrchidSub = 3; }
                    if (Since < 5.f) return;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_BOUND top=%.0f leaps=%d frame_ms=%.2f"), AFeyHare::TopSpeed, AFeyHare::Leaps - R->Hits0, R->SpeedOutN ? R->SpeedOut / R->SpeedOutN : 0.f);
                    Check(AFeyHare::TopSpeed > 480.f, TEXT("hare_bound"));
                    Check(AFeyHare::Leaps > R->Hits0, TEXT("hare_leap"));
                    Uncam(); Chuck->SetTestStickWorld(FVector::ZeroVector); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 86; R->PhaseStart = Now; return;
                }
                case 86:   // across a pollen bed: slowed to half
                {
                    AFeyHare* H = Chuck->GetRideMount(); if (!H || !Hl->GetPollen().Num()) { Check(false, TEXT("hare_pollen")); R->CrackStep = 87; return; }
                    const FFeyPollen& Pb = Hl->GetPollen()[0];
                    const FVector Along = FRotator(0, Pb.Yaw, 0).Vector();
                    const FVector Start = FVector(Pb.C, 0.f) - Along * (Pb.R.X + 700.f);
                    if (!R->bPlaced) { if (Since < .6f) { Chuck->SetTestStickWorld(FVector::ZeroVector); return; } float Z = 0; GroundAt(Start.X, Start.Y, Z); H->SetActorLocationAndRotation(FeyWorld(FVector(Start.X, Start.Y, Z + AFeyHare::HalfHeight + 4.f)), Along.Rotation(), false, nullptr, ETeleportType::TeleportPhysics); R->SpeedIn = R->SpeedOut = 0; R->SpeedInN = R->SpeedOutN = 0; R->bPlaced = true; R->PhaseStart = Now; return; }
                    Drive(FVector(Pb.C, 0.f) + Along * 2000.f - FeyLocal(H->GetActorLocation()));
                    const FVector Feet = H->GetActorLocation() - FVector(0, 0, AFeyHare::HalfHeight - 5.f);
                    const float V = static_cast<float>(H->GetVelocity().Size2D());
                    if (Since > 1.2f) { if (FeyGroundSpeedScale(Feet) < 1.f) { R->SpeedIn += V; ++R->SpeedInN; } else if (R->SpeedInN == 0) { R->SpeedOut += V; ++R->SpeedOutN; } }
                    if (Since < 4.5f) return;
                    const float In = R->SpeedInN ? R->SpeedIn / R->SpeedInN : 0.f, Out = R->SpeedOutN ? R->SpeedOut / R->SpeedOutN : 0.f;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_POLLEN out=%.0f in=%.0f frames_in=%d"), Out, In, R->SpeedInN);
                    Check(R->SpeedInN > 5 && In < Out * .7f, TEXT("hare_pollen"));
                    Chuck->SetTestStickWorld(FVector::ZeroVector); R->bPlaced = false; R->CrackStep = 87; R->PhaseStart = Now; return;
                }
                case 87:   // toward the mouth of the threshold from Dense Wood 2 (2026-11-28; was the Crossroads'): it will not go
                {
                    AFeyHare* H = Chuck->GetRideMount(); if (!H) { Check(false, TEXT("hare_refuses")); R->CrackStep = 89; return; }
                    FVector2D Mouth = FVector2D::ZeroVector, InTo(-1.f, 0.f); for (int32 Th = 0; Th < Thresholds; ++Th) if (Threshold(Th).A == FeyMap::DenseWood2 && Threshold(Th).B == Highmeadow) { Mouth = Threshold(Th).PB; InTo = (Threshold(Th).PB - Threshold(Th).PA).GetSafeNormal(); }
                    const FVector Start = FVector(Mouth + InTo * 1500.f + FVector2D(-InTo.Y, InTo.X) * 300.f, 0.f);
                    if (!R->bPlaced) { if (Since < .6f) { Chuck->SetTestStickWorld(FVector::ZeroVector); return; } float Z = 0; GroundAt(Start.X, Start.Y, Z); H->SetActorLocationAndRotation(FeyWorld(FVector(Start.X, Start.Y, Z + AFeyHare::HalfHeight + 4.f)), (FVector(Mouth, 0.f) - Start).Rotation(), false, nullptr, ETeleportType::TeleportPhysics); R->Hits0 = AFeyHare::Refusals; R->Hits1 = AFeyHare::Throws; R->MinDist = 1e9f; R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return; }
                    const FVector L = FeyLocal(H->GetActorLocation());
                    R->MinDist = FMath::Min(R->MinDist, FVector2D::Distance(FVector2D(L), Mouth));
                    if (Since < 5.f) { Drive(FVector(Mouth, 0.f) - L); Cam(L + FVector(-300.f, -380.f, 160.f), L + FVector(0, 0, 40.f)); if (R->OrchidSub == 0 && H->GetState() == AFeyHare::EState::Refuse) { Shot(TEXT("HareRefuse")); R->OrchidSub = 1; } return; }
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_REFUSE refusals=%d closest=%.0f riding=%d"), AFeyHare::Refusals - R->Hits0, R->MinDist, Chuck->IsRiding() ? 1 : 0);
                    Check(AFeyHare::Refusals > R->Hits0 && R->MinDist > 450.f && Chuck->IsRiding() && AFeyHare::Throws == R->Hits1, TEXT("hare_refuses"));
                    Uncam(); Chuck->SetTestStickWorld(FVector::ZeroVector); R->bPlaced = false; R->CrackStep = 93; R->PhaseStart = Now; return;
                }
                case 93:   // (2026-11-26) at a run toward the overlook's brink: it refuses (thump, turn away), never over, never a throw
                {
                    AFeyHare* H = Chuck->GetRideMount(); if (!H) { Check(false, TEXT("hare_refuses_brink")); R->CrackStep = 89; return; }
                    const FVector2D Ov = OverlookAt();
                    if (!R->bPlaced)
                    {
                        if (Since < .6f) { Chuck->SetTestStickWorld(FVector::ZeroVector); return; }
                        const FVector2D Start = Ov + FVector2D(3200.f, -600.f);
                        float Z = 0; GroundAt(Start.X, Start.Y, Z);
                        H->SetActorLocationAndRotation(FeyWorld(FVector(Start.X, Start.Y, Z + AFeyHare::HalfHeight + 4.f)), FRotator(0, 180.f, 0), false, nullptr, ETeleportType::TeleportPhysics);
                        R->Hits0 = AFeyHare::Refusals; R->Hits1 = AFeyHare::Throws; R->MinDist = 1e9f; R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return;
                    }
                    const FVector L = FeyLocal(H->GetActorLocation());
                    R->MinDist = FMath::Min(R->MinDist, static_cast<float>(L.X - FeyMap::District(Highmeadow).X0));
                    if (Since < 6.f) { Chuck->SetRunHeld(true); Drive(FVector(-1.f, 0.f, 0.f)); Cam(L + FVector(250.f, -420.f, 170.f), L + FVector(0, 0, 50.f)); if (R->OrchidSub == 0 && H->GetState() == AFeyHare::EState::Refuse) { Shot(TEXT("HareBrink")); R->OrchidSub = 1; } return; }
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_BRINK refusals=%d throws=%d from_edge=%.0f riding=%d"), AFeyHare::Refusals - R->Hits0, AFeyHare::Throws - R->Hits1, R->MinDist, Chuck->IsRiding() ? 1 : 0);
                    Check(AFeyHare::Refusals > R->Hits0 && AFeyHare::Throws == R->Hits1 && Chuck->IsRiding() && R->MinDist > 600.f, TEXT("hare_refuses_brink"));
                    Uncam(); Chuck->SetTestStickWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); R->bPlaced = false; R->CrackStep = 88; R->PhaseStart = Now; return;
                }
                case 88:   // put on the way down to the maze itself (its refusals keep it from there in play): it rears and throws him; no Sanity lost; it bolts home
                {
                    AFeyHare* H = Chuck->GetRideMount();
                    int32 Way = -1; for (int32 Th = 0; Th < Thresholds; ++Th) if (Threshold(Th).A == Highmeadow && Threshold(Th).B == FeyMap::Maze) Way = Th;
                    if (!R->bPlaced)
                    {
                        if (!H || Way < 0) { Check(false, TEXT("hare_throws_leaving")); R->CrackStep = 89; return; }
                        if (Since < .6f) { Chuck->SetTestStickWorld(FVector::ZeroVector); return; }
                        const FVector Start = ThresholdAtT(Way, .12f), Next = ThresholdAtT(Way, .2f);
                        H->SetActorLocationAndRotation(FeyWorld(Start + FVector(0, 0, AFeyHare::HalfHeight + 4.f)), (Next - Start).GetSafeNormal2D().Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
                        R->Hits0 = AFeyHare::Throws; R->Hits1 = Chuck->GetCrashLands(); R->Aimed0 = Chuck->GetSanity(); R->PadAt = Start; R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return;
                    }
                    const FVector Ov = Way >= 0 ? ThresholdAtT(Way, .5f) : FVector::ZeroVector;
                    AFeyHare* Thrower = nullptr; for (AFeyHare* Q : Hares) if (Q->GetState() == AFeyHare::EState::Rear || Q->GetState() == AFeyHare::EState::Bolt) Thrower = Q;
                    if (H) { const FVector L = FeyLocal(H->GetActorLocation()); Drive(Ov - L); Cam(L + FVector(250.f, -420.f, 170.f), L + FVector(0, 0, 50.f)); if (R->OrchidSub == 0 && H->GetState() == AFeyHare::EState::Rear) { Shot(TEXT("HareRear")); R->OrchidSub = 1; } }
                    else if (R->OrchidSub < 2) { const FVector L = FeyLocal(Chuck->GetActorLocation()); Cam(L + FVector(250.f, -420.f, 170.f), L); if (Chuck->GetCrashLands() > R->Hits1) { Shot(TEXT("HareThrown")); R->OrchidSub = 2; } }
                    if (Since < 9.f && (Chuck->IsRiding() || Chuck->IsThrown())) return;
                    if (Since < 9.f && R->OrchidSub < 2) return;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_THROW throws=%d why=%s crash=%d sanity=%d->%d thrower=%s"), AFeyHare::Throws - R->Hits0, *AFeyHare::LastThrow, Chuck->GetCrashLands() - R->Hits1, R->Aimed0, Chuck->GetSanity(), Thrower ? Thrower->GetStateName() : TEXT("none"));
                    Check(AFeyHare::Throws > R->Hits0 && AFeyHare::LastThrow == TEXT("leaving"), TEXT("hare_throws_leaving"));
                    Check(Chuck->GetCrashLands() > R->Hits1, TEXT("hare_throw_crashland"));
                    Check(Chuck->GetSanity() == R->Aimed0, TEXT("hare_throw_no_sanity"));
                    Check(Thrower && Thrower->GetState() == AFeyHare::EState::Bolt, TEXT("hare_bolts"));
                    Uncam(); Chuck->SetTestStickWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 89; R->PhaseStart = Now; return;
                }
                case 89:   // Roll slides him off; the hare stays calm; the talk key puts him back on
                {
                    AFeyHare* H = Hares[Hares.Num() - 1];
                    if (!R->bPlaced) { if (Since < 2.5f) return; const FVector L = HL(Hares.Num() - 1); Put(L - H->GetActorRightVector() * 95.f, H->GetActorForwardVector()); R->Hits0 = AFeyHare::Dismounts; R->Hits1 = AFeyHare::Mounts; R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return; }
                    if (R->OrchidSub == 0 && Since > .6f) { Chuck->Interact(); R->OrchidSub = 1; R->MinDist = Since; }
                    if (R->OrchidSub == 1 && Since - R->MinDist > 1.6f) { Chuck->DodgeToward(FVector2D::ZeroVector); R->OrchidSub = 2; R->MinDist = Since; }
                    if (R->OrchidSub == 2 && Since - R->MinDist > 1.2f)
                    {
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_OFF dismounts=%d riding=%d gait=%s hare=%s"), AFeyHare::Dismounts - R->Hits0, Chuck->IsRiding() ? 1 : 0, Chuck->GetGaitName(), H->GetStateName());
                        Check(AFeyHare::Dismounts > R->Hits0 && !Chuck->IsRiding() && Chuck->GetCharacterMovement()->IsMovingOnGround(), TEXT("hare_slide_off"));
                        Check(H->GetState() == AFeyHare::EState::Alert || H->GetState() == AFeyHare::EState::Graze, TEXT("hare_stays_calm"));
                        FaceAt(HL(Hares.Num() - 1));
                        // (2026-12-06, the user: "jumping at them also lets you mount them") back on by jumping at it
                        R->Aimed0 = Chuck->GetJumpMounts(); Chuck->JumpPressed(); R->OrchidSub = 3; R->MinDist = Since;
                    }
                    if (R->OrchidSub == 3 && Since - R->MinDist > 1.4f)
                    {
                        Check(AFeyHare::Mounts >= R->Hits1 + 2 && Chuck->IsRiding(), TEXT("hare_remount"));
                        Check(Chuck->GetJumpMounts() > R->Aimed0, TEXT("hare_jump_mount"));
                        R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 90; R->PhaseStart = Now;
                    }
                    return;
                }
                case 90:   // a death (his respawn): every hare home, unridden
                {
                    if (!R->bPlaced) { Chuck->SetSanity(1); Chuck->TakeBite(Chuck->GetActorLocation() + FVector(50.f, 0, 0), 1, false, true); R->bPlaced = true; R->PhaseStart = Now; return; }
                    if (Since < 6.f) return;
                    int32 Home = 0; for (AFeyHare* Q : Hares) Home += FVector::Dist2D(Q->GetActorLocation(), Q->GetHome()) < 120.f && !Q->GetRider();
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARE_TEST_RESET home=%d of %d riding=%d respawns=%d"), Home, Hares.Num(), Chuck->IsRiding() ? 1 : 0, Chuck->GetRespawns());
                    Check(!Chuck->IsRiding() && Home == Hares.Num(), TEXT("hare_reset"));
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HARES_TEST mounts=%d dismounts=%d throws=%d refusals=%d thumps=%d shies=%d leaps=%d top=%.0f"), AFeyHare::Mounts, AFeyHare::Dismounts, AFeyHare::Throws, AFeyHare::Refusals, AFeyHare::Thumps, AFeyHare::Shies, AFeyHare::Leaps, AFeyHare::TopSpeed);
                    R->bPlaced = false; R->CrackStep = 101; R->PhaseStart = Now; return;
                }
                }
                return;
            }
            // ---- (2026-11-26) the Deepwood's jellyfish (FeyJelly.h): 101 they drift at their homes, 102 he runs under one and
            // takes hold, 103 full push (5 m/s, his feet clear of the ground over roots), the swing at a stop, 104 straight at
            // a trunk it goes round, 105 at a way out it drifts back, 106 put on the way out it shakes him off, 107 a bite
            // and he holds on, Roll lets go, the talk key takes hold again, 108 a death sends every one home.
            case 101: case 102: case 103: case 104: case 105: case 106: case 107: case 108:
            {
                if (Step == 101 && !R->bPlaced) { Map->LoadNow(Deepwood); Chuck->ResetAtLocation(FeyCheckpointWorld(Deepwood)); AFeyJelly::bTestStick = false; R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return; }
                AFeyLife* Dl = LifeOf(Deepwood);
                const TArray<AFeyJelly*> Js = Dl ? Dl->GetJellies() : TArray<AFeyJelly*>();
                if (Js.Num() < 3 && Step == 101 && Since < 14.f) return;   // (2026-11-28: three now, at its two ways in and its middle)
                if (Js.Num() < 2) { Check(false, TEXT("jellies_spawned")); R->CrackStep = 99; return; }
                auto JL = [&](int32 I) { return FeyLocal(Js[I]->GetActorLocation()); };
                const FVector C = FeyLocal(Chuck->GetActorLocation());
                auto Side = [&](AFeyJelly* J, float Back, float Up) { const FVector L = FeyLocal(J->GetActorLocation()); const FVector F = FRotator(0, J->GetFacingYaw(), 0).Vector(), Rt(-F.Y, F.X, 0); Cam(L + Rt * Back - F * Back * .35f + FVector(0, 0, Up), L - FVector(0, 0, 90.f)); };
                AFeyJelly* Held = Chuck->GetJellyMount();
                switch (Step)
                {
                case 101:
                {
                    if (R->OrchidSub == 0)
                    {
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_SPAWN jellies=%d"), Js.Num());
                        Check(Js.Num() >= 3, TEXT("jellies_spawned"));
                        // (one near each way in)
                        for (int32 Th = 0; Th < Thresholds; ++Th)
                        {
                            const FThreshold& Wy = Threshold(Th);
                            if (Wy.A != Deepwood && Wy.B != Deepwood) continue;
                            FVector2D Mouth = Wy.A == Deepwood ? Wy.PA : Wy.PB;
                            // (2026-12-05: the way to Dense Wood 2 is across the bog; its jellyfish waits on the near bank)
                            const bool bBog = Wy.B == FeyMap::DenseWood2 || Wy.A == FeyMap::DenseWood2;
                            if (bBog) Mouth = FVector2D(FeyMap::Bog().NearBank.X, FeyMap::Bog().NearBank.Y);
                            float Near = 1e9f; for (AFeyJelly* J : Js) Near = FMath::Min(Near, static_cast<float>(FVector2D::Distance(FVector2D(FeyLocal(J->GetHome())), Mouth)));
                            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_ENTRANCE mouth=%.0f,%.0f nearest=%.0f bog=%d"), Mouth.X, Mouth.Y, Near, bBog ? 1 : 0);
                            Check(Near < (bBog ? 1200.f : 4000.f), TEXT("jelly_near_entrance"));
                        }
                        R->OrchidSub = 1; R->MinDist = Since;
                    }
                    if (R->OrchidSub < 2) Side(Js[0], 420.f, 60.f);
                    else { const FVector L = JL(0); Cam(L + FVector(170.f, 120.f, 10.f), L - FVector(0, 0, 25.f)); }   // (close, level with the bell)
                    if (R->OrchidSub == 1 && Since - R->MinDist > 2.5f) { Shot(TEXT("JellyDrift")); R->OrchidSub = 2; }
                    if (R->OrchidSub == 2 && Since - R->MinDist > 3.4f) { Shot(TEXT("JellyClose")); R->OrchidSub = 3; }
                    if (Since - R->MinDist < 3.8f) return;
                    Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 102; R->PhaseStart = Now; return;
                }
                case 102:   // he runs in under jelly 0 from 4 m and takes hold
                {
                    AFeyJelly* J = Js[0];
                    if (!R->bPlaced)
                    {
                        if (Since < .5f) return;
                        const FVector G = FeyLocal(J->GetGrip()); FVector From = FVector(400.f, 0, 0);
                        for (int32 K = 0; K < 8; ++K)
                        {
                            const FVector D = FRotator(0, 45.f * K, 0).Vector() * 400.f; FHitResult Hb; FCollisionQueryParams Qb(SCENE_QUERY_STAT(JellyRunIn), false, J); Qb.AddIgnoredActor(Chuck);
                            if (!Chuck->GetWorld()->SweepSingleByChannel(Hb, FeyWorld(FVector(G.X, G.Y, C.Z) + D + FVector(0, 0, 30.f)), FeyWorld(FVector(G.X, G.Y, C.Z) + D * .15f + FVector(0, 0, 30.f)), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.f, 50.f), Qb)) { From = D; break; }
                        }
                        Put(FVector(G.X, G.Y, 0.f) + From, -From); R->Hits0 = AFeyJelly::Holds; R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return;
                    }
                    if (R->OrchidSub == 0)
                    {
                        if (Chuck->GetJellyPrompt() == J || Since > 6.f)
                        {
                            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_PROMPT prompt=%d dist=%.0f"), Chuck->GetJellyPrompt() == J ? 1 : 0, FVector::Dist2D(FeyLocal(J->GetGrip()), C));
                            Check(Chuck->GetJellyPrompt() == J, TEXT("jelly_prompt"));
                            Chuck->SetRunHeld(false); Chuck->SetTestStickWorld(FVector::ZeroVector);
                            Chuck->Interact(); R->OrchidSub = 1; R->MinDist = Since;
                        }
                        else Drive(FeyLocal(J->GetGrip()) - C);
                        return;
                    }
                    Side(J, 300.f, 20.f);
                    if (R->OrchidSub == 1 && Since - R->MinDist > .3f) { Shot(TEXT("JellyTakeHold")); R->OrchidSub = 2; }
                    if (R->OrchidSub == 2 && Since - R->MinDist > 2.2f) { Shot(TEXT("JellyHeld")); R->OrchidSub = 3; }
                    if (Since - R->MinDist < 2.5f) return;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_HOLD holds=%d hanging=%d state=%s feet=%.0f"), AFeyJelly::Holds - R->Hits0, Chuck->IsJellyHanging() ? 1 : 0, J->GetStateName(), J->GetFeetClearance());
                    Check(AFeyJelly::Holds > R->Hits0 && Chuck->GetJellyMount() == J && J->GetState() == AFeyJelly::EState::Held, TEXT("jelly_hold"));
                    Check(J->GetFeetClearance() > 80.f && J->GetFeetClearance() < 170.f, TEXT("jelly_lifts_him"));
                    Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = Chuck->IsJellyHanging() ? 103 : 107; R->PhaseStart = Now; return;
                }
                case 103:   // full push toward the middle of the Deepwood: 5 m/s at most, his feet clear of the ground; then let go of the stick
                {
                    if (!Held) { Check(false, TEXT("jelly_speed")); R->CrackStep = 107; return; }
                    if (!R->bPlaced) { R->Aimed0 = 0; AFeyJelly::TopSpeed = 0.f; R->SpeedIn = 1e9f; R->SpeedOut = 0.f; R->SpeedOutN = 0; R->MinDist = 0.f; R->Hits0 = 0; R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return; }
                    const FVector L = FeyLocal(Held->GetActorLocation());
                    if (Since < 6.f)
                    {
                        const FVector Way = (FVector(FeyMap::District(Deepwood).Hub, 0.f) - L).GetSafeNormal2D();
                        AFeyJelly::bTestStick = true; AFeyJelly::TestStick = Way;
                        if (Since > .5f) { R->SpeedOut += FApp::GetDeltaTime() * 1000.f; ++R->SpeedOutN; R->SpeedIn = FMath::Min(R->SpeedIn, Held->GetFeetClearance()); R->MinDist = FMath::Max(R->MinDist, Held->GetFeetClearance()); }
                        if (Since > 2.f && Since < 3.2f) { Uncam(); if (R->Aimed0 == 0 && Since > 2.9f) { Shot(TEXT("JellyPlayerView")); R->Aimed0 = 1; } }
                        else Side(Held, 380.f, 40.f);
                        if (R->OrchidSub == 0 && Since > 4.f) { Shot(TEXT("JellySpeed")); R->OrchidSub = 1; }
                        if (R->Frame % 30 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_RIDE t=%.1f speed=%.0f feet=%.0f swing=%.0f at=%s"), Since, Held->GetDriftVelocity().Size2D(), Held->GetFeetClearance(), Held->GetSwingForwardDeg(), *L.ToCompactString());
                        return;
                    }
                    AFeyJelly::TestStick = FVector::ZeroVector;
                    Side(Held, 380.f, 40.f);
                    if (R->OrchidSub == 1 && Since > 6.45f) { Shot(TEXT("JellyStopSwing")); UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_STOP swing=%.0f speed=%.0f"), Held->GetSwingForwardDeg(), Held->GetDriftVelocity().Size2D()); R->Hits0 = FMath::RoundToInt(Held->GetSwingForwardDeg()); R->OrchidSub = 2; }
                    if (Since < 8.f) return;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_SPEED top=%.0f feet_min=%.0f feet_max=%.0f stop_swing=%d frame_ms=%.2f blocks=%d dips=%d"), AFeyJelly::TopSpeed, R->SpeedIn, R->MinDist, R->Hits0, R->SpeedOutN ? R->SpeedOut / R->SpeedOutN : 0.f, AFeyJelly::Blocks, AFeyJelly::Dips);
                    Check(AFeyJelly::TopSpeed > 470.f && AFeyJelly::TopSpeed < 506.f, TEXT("jelly_speed"));
                    Check(R->SpeedIn >= 25.f && R->MinDist < 200.f, TEXT("jelly_feet_clear"));
                    Check(R->Hits0 > 4, TEXT("jelly_swing_on_stop"));
                    Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 104; R->PhaseStart = Now; return;
                }
                case 104:   // straight at a trunk: it goes round
                {
                    if (!Held) { Check(false, TEXT("jelly_round_trunk")); R->CrackStep = 107; return; }
                    if (!R->bPlaced)
                    {
                        AFeyJelly::TestStick = FVector::ZeroVector;
                        if (Since < .5f) return;
                        // (the nearest solid thing at his height, within 15 m round)
                        const FVector At = Held->GetActorLocation() - FVector(0, 0, 60.f);
                        float Best = 1e9f; FVector Hit = FVector::ZeroVector, Dir = FVector::ZeroVector;
                        FCollisionQueryParams Qb(SCENE_QUERY_STAT(JellyTrunk), false, Held); Qb.AddIgnoredActor(Chuck);
                        for (int32 K = 0; K < 24; ++K)
                        {
                            if (R->TrunkTries > 0 && FMath::Abs(FMath::FindDeltaAngleDegrees(15.f * K, static_cast<float>(R->TrunkAvoid))) < 50.f) continue;
                            const FVector D = FRotator(0, 15.f * K, 0).Vector(); FHitResult Hb;
                            if (Chuck->GetWorld()->LineTraceSingleByChannel(Hb, At, At + D * 1500.f, ECC_Pawn, Qb) && FMath::Abs(Hb.ImpactNormal.Z) < .5f && Hb.Distance < Best && Hb.Distance > 350.f) { Best = Hb.Distance; Hit = Hb.ImpactPoint; Dir = D; }
                        }
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_TRUNK found=%d dist=%.0f"), Best < 1e8f ? 1 : 0, Best);
                        if (Best > 1e8f) { R->CrackStep = 105; R->PhaseStart = Now; return; }
                        R->PadAt = FeyLocal(Hit); R->Aimed0 = 0; R->SpeedIn = 0; R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now;
                        R->TrunkBlocks = AFeyJelly::Blocks; R->Hits1 = FMath::RoundToInt(Dir.Rotation().Yaw); return;
                    }
                    const FVector Dir = FRotator(0, static_cast<float>(R->Hits1), 0).Vector();
                    const FVector L = FeyLocal(Held->GetActorLocation());
                    // (the way past it: how far beyond the trunk's face it has got, along the push)
                    R->SpeedIn = FMath::Max(R->SpeedIn, static_cast<float>(FVector::DotProduct(L - R->PadAt, Dir)));
                    if (Since < 7.f) { AFeyJelly::bTestStick = true; AFeyJelly::TestStick = Dir; Cam(L - Dir * 380.f + FVector(-Dir.Y, Dir.X, 0) * 300.f + FVector(0, 0, 140.f), L - FVector(0, 0, 60.f)); if (R->OrchidSub == 0 && Since > 2.f) { Shot(TEXT("JellyTrunk")); R->OrchidSub = 1; } return; }
                    // (2026-12-30: the nearest thing may be a low root's arch, which it rightly will not go under; that is not this check's subject, so another trunk is tried from where it is)
                    if (R->SpeedIn <= 100.f && AFeyJelly::Blocks > R->TrunkBlocks && ++R->TrunkTries < 4)
                    { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_LOW_ARCH try=%d beyond=%.0f"), R->TrunkTries, R->SpeedIn); R->TrunkAvoid = R->Hits1; R->bPlaced = false; R->PhaseStart = Now; return; }
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_ROUND beyond=%.0f"), R->SpeedIn);
                    Check(R->SpeedIn > 100.f, TEXT("jelly_round_trunk"));
                    AFeyJelly::TestStick = FVector::ZeroVector; Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 105; R->PhaseStart = Now; return;
                }
                case 105:   // at a way out (toward Dense Wood 1; 2026-11-28, was the Crossroads): it drifts back, he stays on
                {
                    if (!Held) { Check(false, TEXT("jelly_refuses")); R->CrackStep = 107; return; }
                    FVector2D Mouth = FVector2D::ZeroVector; for (int32 Th = 0; Th < Thresholds; ++Th) if (Threshold(Th).A == FeyMap::DenseWood1 && Threshold(Th).B == Deepwood) Mouth = Threshold(Th).PB;
                    if (!R->bPlaced)
                    {
                        AFeyJelly::TestStick = FVector::ZeroVector;
                        if (Since < .5f) return;
                        const FVector2D Start = Mouth + FVector2D(300.f, -1600.f);
                        float Z = 0; GroundAt(Start.X, Start.Y, Z);
                        Held->SetActorLocation(FeyWorld(FVector(Start.X, Start.Y, Z + AFeyJelly::RideGripUp + AFeyJelly::ArmDrop)), false, nullptr, ETeleportType::TeleportPhysics);
                        R->Hits0 = AFeyJelly::Refusals; R->Hits1 = AFeyJelly::Shakes; R->MinDist = 1e9f; R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return;
                    }
                    const FVector L = FeyLocal(Held->GetActorLocation());
                    R->MinDist = FMath::Min(R->MinDist, static_cast<float>(FVector2D::Distance(FVector2D(L), Mouth)));
                    if (Since < 6.f) { AFeyJelly::bTestStick = true; AFeyJelly::TestStick = (FVector(Mouth, 0.f) - L).GetSafeNormal2D(); Cam(L + FVector(-450.f, -300.f, 160.f), L - FVector(0, 0, 60.f)); return; }
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_REFUSE refusals=%d shakes=%d closest=%.0f hanging=%d"), AFeyJelly::Refusals - R->Hits0, AFeyJelly::Shakes - R->Hits1, R->MinDist, Chuck->IsJellyHanging() ? 1 : 0);
                    Check(AFeyJelly::Refusals > R->Hits0 && AFeyJelly::Shakes == R->Hits1 && Chuck->IsJellyHanging() && R->MinDist > 450.f, TEXT("jelly_refuses"));
                    AFeyJelly::TestStick = FVector::ZeroVector; Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 106; R->PhaseStart = Now; return;
                }
                case 106:   // put on the way out itself: it shakes him off; no Sanity lost; he lands on his feet
                {
                    int32 Way = -1; for (int32 Th = 0; Th < Thresholds; ++Th) if (Threshold(Th).A == FeyMap::DenseWood1 && Threshold(Th).B == Deepwood) Way = Th;
                    if (!R->bPlaced)
                    {
                        if (!Held || Way < 0) { Check(false, TEXT("jelly_shakes_leaving")); R->CrackStep = 107; return; }
                        AFeyJelly::TestStick = FVector::ZeroVector;
                        if (Since < .5f) return;
                        const FVector P = ThresholdAtT(Way, .85f);
                        Held->SetActorLocation(FeyWorld(P + FVector(0, 0, AFeyJelly::RideGripUp + AFeyJelly::ArmDrop)), false, nullptr, ETeleportType::TeleportPhysics);
                        R->Hits0 = AFeyJelly::Shakes; R->Aimed0 = Chuck->GetSanity(); R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return;
                    }
                    Cam(C + FVector(-350.f, -300.f, 150.f), C);
                    if (R->OrchidSub == 0 && Since > .35f) { Shot(TEXT("JellyShaken")); R->OrchidSub = 1; }
                    if (Since < 3.f) return;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_SHAKE shakes=%d hanging=%d ground=%d sanity=%d->%d"), AFeyJelly::Shakes - R->Hits0, Chuck->IsJellyHanging() ? 1 : 0, Chuck->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0, R->Aimed0, Chuck->GetSanity());
                    Check(AFeyJelly::Shakes > R->Hits0 && !Chuck->IsJellyHanging() && Chuck->GetCharacterMovement()->IsMovingOnGround() && Chuck->GetSanity() == R->Aimed0, TEXT("jelly_shakes_leaving"));
                    Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 107; R->PhaseStart = Now; return;
                }
                case 107:   // under another: hold on; a bite, he holds on; Roll lets go; the talk key takes hold again
                {
                    AFeyJelly* J = Js[Js.Num() > 2 ? 2 : Js.Num() - 1];   // (2026-12-11: the third: the second waits by the bog, whose hands could take him before he held on)
                    if (!R->bPlaced)
                    {
                        AFeyJelly::bTestStick = false;
                        if (Since < 1.f || J->GetRider()) return;
                        const FVector G = FeyLocal(J->GetGrip());
                        Put(FVector(G.X + 20.f, G.Y, 0.f), FVector(-1, 0, 0)); R->Hits0 = AFeyJelly::Releases; R->Hits1 = AFeyJelly::Holds; R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return;
                    }
                    if (R->OrchidSub == 0 && Since > .6f) { Chuck->Interact(); R->OrchidSub = 1; R->MinDist = Since; R->Aimed0 = Chuck->GetSanity(); }
                    if (R->OrchidSub == 1 && Since - R->MinDist > 2.f)
                    {
                        Chuck->TakeBite(Chuck->GetActorLocation() + FVector(60.f, 0, 0), 1);
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_BITE hanging=%d sanity=%d->%d"), Chuck->IsJellyHanging() ? 1 : 0, R->Aimed0, Chuck->GetSanity());
                        Check(Chuck->IsJellyHanging() && Chuck->GetSanity() == R->Aimed0 - 1, TEXT("jelly_holds_through_bite"));
                        R->OrchidSub = 2; R->MinDist = Since;
                    }
                    if (R->OrchidSub == 2 && Since - R->MinDist > .8f) { Chuck->DodgeToward(FVector2D::ZeroVector); R->OrchidSub = 3; R->MinDist = Since; }
                    if (R->OrchidSub == 3 && Since - R->MinDist > 1.6f)
                    {
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_OFF releases=%d hanging=%d ground=%d"), AFeyJelly::Releases - R->Hits0, Chuck->IsJellyHanging() ? 1 : 0, Chuck->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0);
                        Check(AFeyJelly::Releases > R->Hits0 && !Chuck->IsJellyHanging() && Chuck->GetCharacterMovement()->IsMovingOnGround(), TEXT("jelly_let_go"));
                        R->OrchidSub = 4; R->MinDist = Since;
                    }
                    if (R->OrchidSub == 4 && Since - R->MinDist > 1.2f)
                    {
                        if (Chuck->GetJellyPrompt() != J) { if (Since - R->MinDist < 5.f) { Drive(FeyLocal(J->GetGrip()) - FeyLocal(Chuck->GetActorLocation())); return; } }
                        Chuck->SetRunHeld(false); Chuck->SetTestStickWorld(FVector::ZeroVector);
                        FaceAt(FeyLocal(J->GetGrip()));
                        R->Aimed0 = Chuck->GetJumpMounts(); Chuck->JumpPressed(); R->OrchidSub = 5; R->MinDist = Since;   // (12-06: by jumping at it)
                    }
                    if (R->OrchidSub == 5 && Since - R->MinDist > 1.f)
                    {
                        Check(AFeyJelly::Holds >= R->Hits1 + 2 && Chuck->IsJellyHanging(), TEXT("jelly_hold_again"));
                        Check(Chuck->GetJumpMounts() > R->Aimed0, TEXT("jelly_jump_hold"));
                        R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 108; R->PhaseStart = Now;
                    }
                    return;
                }
                case 108:   // a death: every jellyfish home, him on his feet
                {
                    if (!R->bPlaced) { Chuck->SetSanity(1); Chuck->TakeBite(Chuck->GetActorLocation() + FVector(50.f, 0, 0), 1, false, true); R->bPlaced = true; R->PhaseStart = Now; return; }
                    if (Since < 6.f) return;
                    int32 Home = 0; for (AFeyJelly* J : Js) Home += FVector::Dist2D(J->GetActorLocation(), J->GetHome()) < 150.f && !J->GetRider();
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLY_TEST_RESET home=%d of %d hanging=%d"), Home, Js.Num(), Chuck->IsJellyHanging() ? 1 : 0);
                    Check(!Chuck->IsJellyHanging() && Home == Js.Num(), TEXT("jelly_reset"));
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_JELLIES_TEST holds=%d releases=%d shakes=%d refusals=%d blocks=%d dips=%d top=%.0f"), AFeyJelly::Holds, AFeyJelly::Releases, AFeyJelly::Shakes, AFeyJelly::Refusals, AFeyJelly::Blocks, AFeyJelly::Dips, AFeyJelly::TopSpeed);
                    AFeyJelly::bTestStick = false; R->bPlaced = false; R->CrackStep = 160; R->PhaseStart = Now; return;
                }
                }
                return;
            }
            // ---- (2026-12-05, the user; docs/regions/FEYWILD-BOG.md) the bog on the way to Dense Wood 2 (FeyBog.h): 160 its water
            // a barrier all round the mouth's bank, a still from the near bank; 161 wading in brings a hand up under him, he is
            // pulled under and back on the near bank; 162 on a jellyfish over it the hands rise ahead of him; 163 caught on one,
            // the jellyfish flies off and he is pulled under, back on the near bank; 164 with the hands held, a jellyfish takes
            // him across to the mouth's bank and he drops onto ground.
            case 160: case 161: case 162: case 163: case 164:
            {
                const FeyMap::FBog& Bg = FeyMap::Bog();
                const FVector Nb(Bg.NearBank.X, Bg.NearBank.Y, 0.f);
                const FVector ToBog = (FVector(Bg.C, 0.f) - Nb).GetSafeNormal2D();
                AFeyBog* Hands = AFeyBog::Get();
                AFeyLife* Dl = LifeOf(Deepwood);
                AFeyJelly* J = nullptr;
                if (Dl) { float Best = 1e18f; for (AFeyJelly* X : Dl->GetJellies()) { const float D = static_cast<float>(FVector::Dist2D(FeyLocal(X->GetHome()), Nb)); if (D < Best) { Best = D; J = X; } } }
                const FVector C = FeyLocal(Chuck->GetActorLocation());
                const FVector SpotW = FeySpotWorld(FeyMap::SpotOf(TEXT("FeyDeepwoodNorth")));
                auto Mount = [&]() -> bool   // (under the bank's jellyfish, the talk key; true once he hangs from it)
                {
                    if (Chuck->IsJellyHanging()) return true;
                    if (!J || J->GetRider() || J->IsFleeing() || FVector::Dist2D(J->GetActorLocation(), J->GetHome()) > 300.f) return false;
                    if (R->OrchidSub == 0) { const FVector G = FeyLocal(J->GetGrip()); Put(FVector(G.X + 20.f, G.Y, 0.f), FVector(-1, 0, 0)); R->OrchidSub = 1; R->MinDist = Since; return false; }
                    if (R->OrchidSub == 1 && Since - R->MinDist > .6f) { Chuck->Interact(); R->OrchidSub = 2; R->MinDist = Since; }
                    if (R->OrchidSub == 2 && Since - R->MinDist > 1.5f && !Chuck->IsJellyHanging()) R->OrchidSub = 0;   // (missed: again)
                    return false;
                };
                if (!Hands || !J) { if (R->OrchidSub != -1) { Map->LoadNow(Deepwood); Chuck->ResetAtLocation(FeyCheckpointWorld(Deepwood)); R->OrchidSub = -1; } if (Since > 15.f) { Check(false, TEXT("bog_spawned")); AFeyBog::bTestHold = false; R->bPlaced = false; R->CrackStep = 109; R->PhaseStart = Now; } return; }
                switch (Step)
                {
                case 160:
                {
                    if (!R->bPlaced) { AFeyBog::bTestHold = true; Put(Nb, ToBog); R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; return; }
                    const FVector Mid = FVector(Bg.C, 0.f) - ToBog * ((Bg.RIn + Bg.ROut) * .5f) + FVector(0, 0, Bg.WaterZ);
                    if (Since > .5f && Since < 3.f) Cam(Nb - ToBog * 350.f + FVector(0, 0, 420.f), Mid);
                    if (Since > 2.5f && R->OrchidSub == 0) { Shot(TEXT("Bog_Bank")); R->OrchidSub = 1; }
                    // (2026-12-05) A hand close to, dripping: up out of the water 13 m out from the bank, seen from 3 m.
                    const FVector HandAt = Nb + ToBog * 1300.f, SideV(-ToBog.Y, ToBog.X, 0.f);
                    if (Since > 3.f && R->OrchidSub == 1) { Hands->ForceHand(FVector2D(HandAt.X, HandAt.Y)); R->OrchidSub = 2; }
                    if (Since > 3.f) Cam(HandAt - ToBog * 280.f + SideV * 90.f + FVector(0, 0, Bg.WaterZ + 120.f), HandAt + FVector(0, 0, Bg.WaterZ + 70.f));
                    if (Since > 5.f && R->OrchidSub == 2) { Shot(TEXT("Bog_HandDrip")); R->OrchidSub = 3; }
                    if (Since < 5.3f) return;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_BOG_TEST_DRIP drops=%d shed=%d"), Hands->GetDripCount(), AFeyBog::DripsShed);
                    // Black water all the way round the mouth's bank (south of it, from wall to edge).
                    int32 Dry = 0;
                    for (int32 A = 4; A <= 176; A += 4)
                    {
                        const float Ang = FMath::DegreesToRadians(-static_cast<float>(A));
                        const FVector2D P = Bg.C + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * ((Bg.RIn + Bg.ROut) * .5f);
                        if (FeyMap::DistrictAt(P.X, P.Y) == Deepwood && FeyMap::BogK(P.X, P.Y) < .6f) ++Dry;
                    }
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_BOG_TEST_RING dry=%d near_bank=%.0f,%.0f"), Dry, Nb.X, Nb.Y);
                    Check(Dry == 0, TEXT("bog_ring_closed"));
                    Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 161; R->PhaseStart = Now; return;
                }
                case 161:
                {
                    if (!R->bPlaced) { AFeyBog::bTestHold = false; Put(Nb, ToBog); R->Hits0 = AFeyBog::Drowned; R->Hits1 = AFeyBog::WadeCalls; R->Aimed0 = AFeyBog::Catches; R->MinDist = -1.f; R->bPlaced = true; R->PhaseStart = Now; return; }
                    if (AFeyBog::Catches == R->Aimed0 && !Chuck->IsCarried()) Drive(ToBog);
                    else if (R->MinDist < 0.f) R->MinDist = Since;
                    if (R->MinDist >= 0.f && R->OrchidSub == 0 && Since - R->MinDist > .5f) { Shot(TEXT("Bog_WadeGrab")); R->OrchidSub = 1; }
                    if (R->MinDist >= 0.f && R->OrchidSub == 1 && Since - R->MinDist > 1.6f) { Shot(TEXT("Bog_WadeUnder")); R->OrchidSub = 2; }
                    const bool bBack = AFeyBog::Drowned > R->Hits0 && !Chuck->IsCarried() && !Chuck->IsAstral() && Chuck->GetCharacterMovement()->IsMovingOnGround();
                    if (!bBack && Since < 25.f) return;
                    Chuck->SetRunHeld(false);
                    const float Back = static_cast<float>(FVector::Dist2D(Chuck->GetActorLocation(), SpotW));
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_BOG_TEST_WADE wade_calls=%d catches=%d drowned=%d back_from_spot=%.0f t=%.1f"), AFeyBog::WadeCalls - R->Hits1, AFeyBog::Catches - R->Aimed0, AFeyBog::Drowned - R->Hits0, Back, Since);
                    Check(bBack && AFeyBog::WadeCalls > R->Hits1 && Back < 300.f, TEXT("bog_wade_drowns"));
                    R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 162; R->PhaseStart = Now; return;
                }
                case 162:
                {
                    if (!R->bPlaced) { if (Since < 1.f) return; AFeyBog::bTestHold = true; J->ResetJelly(); R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; R->Hits0 = AFeyBog::Tells; R->Hits1 = AFeyBog::Rises; R->Aimed0 = AFeyBog::Catches; R->SpeedIn = -1.f; return; }
                    if (R->SpeedIn < 0.f)
                    {
                        if (!Mount()) { if (Since > 20.f) { Check(false, TEXT("bog_mount")); R->bPlaced = false; R->CrackStep = 164; R->PhaseStart = Now; } return; }
                        AFeyBog::bTestHold = false; R->SpeedIn = Since; R->OrchidSub = 10; BogDrips0 = AFeyBog::DripsShed;
                    }
                    const float T = Since - R->SpeedIn;
                    if (Chuck->IsJellyHanging())
                    {
                        // (2026-12-06, the user: "as long as you swerve when you see a ripple you can dodge it") A player's
                        // crossing: for the far bank, turning away from any ripples ahead once he has seen them for .35 s.
                        const FVector Goal = (FVector(Bg.C, 0.f) - C).GetSafeNormal2D();
                        FVector Steer = Goal;
                        TArray<AFeyBog::FThreat> Threats; Hands->GetThreats(Threats);
                        for (const AFeyBog::FThreat& Th : Threats)
                        {
                            if (Th.Age < .35f) continue;
                            const FVector D = (FeyLocal(Th.Base) - C) * FVector(1, 1, 0);
                            const float Along = static_cast<float>(FVector::DotProduct(D, Goal));
                            if (D.Size() > 700.f || Along < -60.f) continue;
                            const FVector Lat = D - Goal * Along;
                            const float Ld = static_cast<float>(Lat.Size());
                            if (Ld > 220.f) continue;
                            const FVector Away = Ld > 1.f ? -Lat / Ld : FVector(-Goal.Y, Goal.X, 0.f);
                            Steer += Away * 2.5f * (1.f - Ld / 220.f);
                        }
                        AFeyJelly::bTestStick = true; AFeyJelly::TestStick = Steer.GetSafeNormal2D();
                    }
                    if (R->OrchidSub == 10 && AFeyBog::Rises > R->Hits1) { R->OrchidSub = 11; R->MinDist = T; }
                    if (R->OrchidSub == 11 && T - R->MinDist > .35f) { Shot(TEXT("Bog_HandRise")); R->OrchidSub = 12; }
                    const bool bCaught = AFeyBog::Catches > R->Aimed0;
                    const bool bAcross = FVector2D::Distance(FVector2D(C), Bg.C) < Bg.RIn;
                    if (!bCaught && !bAcross && T < 16.f) return;
                    AFeyJelly::TestStick = FVector::ZeroVector; AFeyJelly::bTestStick = false;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_BOG_TEST_RIDE tells=%d rises=%d caught=%d across=%d drips=%d t=%.1f"), AFeyBog::Tells - R->Hits0, AFeyBog::Rises - R->Hits1, bCaught ? 1 : 0, bAcross ? 1 : 0, AFeyBog::DripsShed - BogDrips0, T);
                    Check(AFeyBog::Tells > R->Hits0 && AFeyBog::Rises > R->Hits1, TEXT("bog_hands_rise"));
                    Check(AFeyBog::DripsShed - BogDrips0 > 10, TEXT("bog_hands_drip"));   // (2026-12-05: the user's dripping)
                    Check(bAcross && !bCaught, TEXT("bog_ripples_dodged"));   // (12-06: swerving from the ripples gets him across)
                    R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 163; R->PhaseStart = Now; return;
                }
                case 163:
                {
                    if (!R->bPlaced)
                    {
                        AFeyBog::bTestHold = true;
                        if (Hands->IsDragging() || Chuck->IsCarried() || Chuck->IsAstral()) { R->PhaseStart = Now; return; }
                        if (Chuck->IsJellyHanging()) { Chuck->DodgeToward(FVector2D::ZeroVector); return; }   // (still on it, across: off, and start again from the bank)
                        if (Since < 1.f) return;
                        J->ResetJelly(); R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; R->SpeedIn = -1.f; R->Hits0 = AFeyBog::Drowned; R->Aimed0 = AFeyBog::Catches; R->Hits1 = AFeyJelly::Flees; return;
                    }
                    if (R->SpeedIn < 0.f)
                    {
                        if (!Mount()) { if (Since > 25.f) { Check(false, TEXT("bog_mount")); R->bPlaced = false; R->CrackStep = 164; R->PhaseStart = Now; } return; }
                        R->SpeedIn = Since; R->OrchidSub = 20;
                    }
                    const float T = Since - R->SpeedIn;
                    if (R->OrchidSub == 20)
                    {
                        AFeyJelly::bTestStick = true; AFeyJelly::TestStick = (FVector(Bg.C, 0.f) - C).GetSafeNormal2D();
                        if (FeyMap::BogK(C.X, C.Y) > .8f || T > 8.f) { AFeyJelly::TestStick = FVector::ZeroVector; Hands->ForceHand(FVector2D(C) + FVector2D(Chuck->GetVelocity()) * .15f, .3f); R->OrchidSub = 21; R->MinDist = T; R->Cigs0 = 0; }   // (12-06: the forced hand close under him; the gentler lean and catch no longer reach half a second ahead)
                        return;
                    }
                    // (12-06) one missed at the packaged frame rate: another straight under him, at most twice more
                    if (R->OrchidSub == 21 && AFeyBog::Catches <= R->Aimed0 && R->Cigs0 < 2 && T - R->MinDist > 1.5f * (R->Cigs0 + 1)) { ++R->Cigs0; Hands->ForceHand(FVector2D(C), .3f); UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_BOG_TEST_CATCH_RETRY n=%d"), R->Cigs0); }
                    if (R->OrchidSub == 21 && AFeyBog::Catches > R->Aimed0) { R->OrchidSub = 22; R->MinDist = T; R->Cigs0 = J->IsFleeing() && !Chuck->IsJellyHanging() ? 1 : 0; }
                    if (R->OrchidSub == 21 && T - R->MinDist > 5.f) { Check(false, TEXT("bog_catch")); R->OrchidSub = 25; }
                    if (R->OrchidSub == 22 && T - R->MinDist > .3f) { Shot(TEXT("Bog_Caught")); R->OrchidSub = 23; }
                    if (R->OrchidSub == 23 && T - R->MinDist > 1.3f) { Shot(TEXT("Bog_DraggedUnder")); R->OrchidSub = 24; }
                    const bool bBack = AFeyBog::Drowned > R->Hits0 && !Chuck->IsCarried() && !Chuck->IsAstral() && Chuck->GetCharacterMovement()->IsMovingOnGround();
                    if (!bBack && R->OrchidSub != 25 && T < 20.f) return;
                    AFeyJelly::bTestStick = false; AFeyJelly::TestStick = FVector::ZeroVector;
                    const float Back = static_cast<float>(FVector::Dist2D(Chuck->GetActorLocation(), SpotW));
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_BOG_TEST_CATCH catches=%d jelly_fled=%d flees=%d drowned=%d back_from_spot=%.0f hanging=%d"), AFeyBog::Catches - R->Aimed0, R->Cigs0, AFeyJelly::Flees - R->Hits1, AFeyBog::Drowned - R->Hits0, Back, Chuck->IsJellyHanging() ? 1 : 0);
                    Check(bBack && R->Cigs0 == 1 && Back < 300.f && !Chuck->IsJellyHanging(), TEXT("bog_catch_drowns"));
                    R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 164; R->PhaseStart = Now; return;
                }
                case 164:
                {
                    if (!R->bPlaced) { AFeyBog::bTestHold = true; if (Since < 1.f || Chuck->IsCarried() || Chuck->IsAstral()) return; if (Chuck->IsJellyHanging()) { Chuck->DodgeToward(FVector2D::ZeroVector); return; } J->ResetJelly(); R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; R->SpeedIn = -1.f; return; }
                    if (R->SpeedIn < 0.f)
                    {
                        if (!Mount()) { if (Since > 25.f) { Check(false, TEXT("bog_mount")); AFeyBog::bTestHold = false; R->bPlaced = false; R->CrackStep = 109; R->PhaseStart = Now; } return; }
                        R->SpeedIn = Since; R->OrchidSub = 30;
                    }
                    const float T = Since - R->SpeedIn;
                    const float Rb = static_cast<float>(FVector2D::Distance(FVector2D(C), Bg.C));
                    if (R->OrchidSub == 30)
                    {
                        AFeyJelly::bTestStick = true; AFeyJelly::TestStick = (FVector(Bg.C, 0.f) - C).GetSafeNormal2D();
                        if (T > 3.f && T < 3.1f) Shot(TEXT("Bog_Crossing"));
                        if (Rb < Bg.RIn - 250.f || T > 16.f) { AFeyJelly::TestStick = FVector::ZeroVector; R->Aimed0 = FMath::RoundToInt(Rb); R->OrchidSub = 31; R->MinDist = T; }
                        return;
                    }
                    if (R->OrchidSub == 31 && T - R->MinDist > .8f) { Chuck->DodgeToward(FVector2D::ZeroVector); R->OrchidSub = 32; R->MinDist = T; }
                    if (R->OrchidSub == 31) return;
                    if (R->OrchidSub == 32 && T - R->MinDist < 2.f) return;
                    AFeyJelly::bTestStick = false; AFeyBog::bTestHold = false;
                    const float Feet = static_cast<float>(C.Z) - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_BOG_TEST_CROSS reached_from_mouth=%d now=%.0f ground=%d feet_over_water=%.0f hanging=%d"), R->Aimed0, Rb, Chuck->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0, Feet - Bg.WaterZ, Chuck->IsJellyHanging() ? 1 : 0);
                    Check(R->Aimed0 < Bg.RIn - 200.f && Chuck->GetCharacterMovement()->IsMovingOnGround() && Feet > Bg.WaterZ + 20.f && !Chuck->IsJellyHanging(), TEXT("bog_jelly_crosses"));
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_BOG_TEST tells=%d rises=%d catches=%d drowned=%d wade_calls=%d"), AFeyBog::Tells, AFeyBog::Rises, AFeyBog::Catches, AFeyBog::Drowned, AFeyBog::WadeCalls);
                    Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 165; R->PhaseStart = Now; return;
                }
                }
                return;
            }
            // ---- (2026-12-06, the user: "make the hag's cottage open and explorable with a gold leaf containing chest inside")
            // 165: from the garden in at the open door, across the room past the table to her chest; open it; the golden leaf.
            case 165:
            {
                AFeyHagChest* Chest = AFeyHagChest::Get(Chuck->GetWorld());
                const FVector Hs = FeyHagCottage(); const float Ya = FMath::DegreesToRadians(Hs.Z);
                const FVector Fx(FMath::Cos(Ya), FMath::Sin(Ya), 0.f), Fy(Fx.Y, -Fx.X, 0.f);   // (the kit's +Y, as FeyHagPoint)
                auto HagLocal = [&](const FVector& L) { const FVector D = L - FVector(Hs.X, Hs.Y, 0.f); return FVector(FVector::DotProduct(D, Fx), FVector::DotProduct(D, Fy), 0.f); };
                auto HagAt = [&](float X, float Y) { const FVector P = FeyHagPoint(FVector(X, Y, 0.f)); return FVector(P.X, P.Y, 0.f); };
                const FVector C = FeyLocal(Chuck->GetActorLocation()), Hl = HagLocal(C);
                if (!Chest) { if (R->OrchidSub != -1) { Map->LoadNow(Deepwood); Chuck->ResetAtLocation(FeyCheckpointWorld(Deepwood)); R->OrchidSub = -1; } if (Since > 15.f) { Check(false, TEXT("hag_chest_spawned")); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 109; R->PhaseStart = Now; } return; }
                if (!R->bPlaced)
                {
                    if (Since < 1.f) return;
                    if (Chest->IsOpen()) { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HAG_TEST note=chest_already_open taken=%d"), AFeyHagChest::bTaken ? 1 : 0); }
                    Put(HagAt(330.f, -72.f), -Fx); R->bPlaced = true; R->OrchidSub = 0; R->PhaseStart = Now; R->MinDist = 1e9f; R->Aimed0 = 0; R->Hits0 = 0;
                    return;
                }
                // The way in: the doorway, inside clear of the open door, past the table's corner, before the chest.
                static const FVector2D Way[] = {FVector2D(150.f, -72.f), FVector2D(40.f, -100.f), FVector2D(-70.f, -170.f), FVector2D(-82.f, -196.f)};
                if (R->OrchidSub < 4)
                {
                    const FVector To = HagAt(Way[R->OrchidSub].X, Way[R->OrchidSub].Y) - C;
                    if (To.Size2D() < (R->OrchidSub == 3 ? 14.f : 30.f)) { ++R->OrchidSub; if (R->OrchidSub == 4) { Chuck->SetTestStickWorld(FVector::ZeroVector); Chuck->SetRunHeld(false); FaceAt(FeyHagPoint(FVector(-160.f, -196.f, 0.f))); R->MinDist = Since; } }
                    else { Drive(To); Chuck->SetRunHeld(false); }
                    if (R->OrchidSub == 1 && R->Hits0 == 0) { Cam(FeyHagPoint(FVector(560.f, 60.f, 150.f)), FeyHagPoint(FVector(150.f, -72.f, 90.f))); Shot(TEXT("Hag_Door")); R->Hits0 = 1; }
                    if (R->OrchidSub >= 2 && R->Hits0 == 1) { Uncam(); R->Hits0 = 2; }
                    // the camera never ends up behind the walls or over the ceiling once he is in (the walls and the ceiling keep it there)
                    if (R->OrchidSub >= 2 && R->Hits0 == 2 && Hl.X < 150.f)
                        if (APlayerController* Pcl = Chuck->GetWorld()->GetFirstPlayerController()) if (Pcl->PlayerCameraManager)
                        {
                            const FVector E = FeyLocal(Pcl->PlayerCameraManager->GetCameraLocation()), El = HagLocal(E);
                            const float Gz = FeyHagPoint(FVector::ZeroVector).Z;
                            FHitResult Bl; FCollisionQueryParams Qp(TEXT("HagCam"), false, Chuck);
                            // outside the room (above the ceiling, or out of the walls) with something between it and him; trailing
                            // him in through the open doorway, it is outside but sees him
                            const bool bOut = FMath::Abs(El.X) > 215.f || FMath::Abs(El.Y) > 265.f || E.Z - Gz > 250.f;
                            if (bOut && Chuck->GetWorld()->LineTraceSingleByChannel(Bl, Pcl->PlayerCameraManager->GetCameraLocation(), Chuck->GetActorLocation(), ECC_Camera, Qp)) { if (R->Aimed0 % 10 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HAG_TEST cam_blocked chuck=%.0f,%.0f cam=%.0f,%.0f,%.0f leg=%d"), Hl.X, Hl.Y, El.X, El.Y, E.Z - Gz, R->OrchidSub); ++R->Aimed0; }
                        }
                    if (Since > 30.f) { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HAG_TEST stuck_at=%.0f,%.0f leg=%d"), Hl.X, Hl.Y, R->OrchidSub); Check(false, TEXT("hag_walk_in")); R->OrchidSub = 4; R->MinDist = Since; }
                    return;
                }
                if (R->OrchidSub == 4 && Since - R->MinDist > .5f)
                {
                    Check(Hl.X < 0.f && FMath::Abs(Hl.Y) < 250.f, TEXT("hag_walked_in"));
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HAG_TEST camera_blocked_frames=%d"), R->Aimed0); Check(R->Aimed0 < 5, TEXT("hag_camera_inside"));
                    Shot(TEXT("Hag_Interior"));
                    Chuck->Interact(); R->OrchidSub = 5; R->MinDist = Since;
                }
                if (R->OrchidSub == 5 && Since - R->MinDist > 1.7f)   // (.6 s to the toss, 1.3 s more before he can have it)
                {
                    Shot(TEXT("Hag_ChestOpen"));
                    Check(Chest->IsOpen() && Chest->GetLidAngle() > 90.f, TEXT("hag_chest_opens"));
                    Check(Chest->HasDroppedLeaf() && Chest->GetLeaf() && Chest->GetLeaf()->IsCarton(), TEXT("hag_chest_leaf"));
                    R->OrchidSub = 6; R->MinDist = Since;
                    Drive(FeyHagPoint(FVector(-106.f, -196.f, 0.f)) - C); Chuck->SetRunHeld(false);
                }
                if (R->OrchidSub == 6)
                {
                    if (Since - R->MinDist < 2.5f && !AFeyHagChest::bTaken) { Drive((Chest->GetLeaf() ? FeyLocal(Chest->GetLeaf()->GetActorLocation()) : FeyHagPoint(FVector(-106.f, -196.f, 0.f))) - C); Chuck->SetRunHeld(false); return; }
                    Chuck->SetTestStickWorld(FVector::ZeroVector);
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_HAG_TEST at=%.0f,%.0f open=%d lid=%.0f leaf=%d taken=%d cam_outside=%d"), Hl.X, Hl.Y, Chest->IsOpen() ? 1 : 0, Chest->GetLidAngle(), Chest->HasDroppedLeaf() ? 1 : 0, AFeyHagChest::bTaken ? 1 : 0, R->Aimed0);
                    Check(AFeyHagChest::bTaken, TEXT("hag_leaf_taken"));
                    Uncam(); R->bPlaced = false; R->OrchidSub = 0; R->CrackStep = 166; R->PhaseStart = Now;
                }
                return;
            }
            // ---- (2026-12-06, docs/regions/ZEPHYROS-TOWER.md slice 2) inside Zephyros' tower: the vortex. Phases (R->OrchidSub):
            // 0 on the hall's floor (its spot); 1 walked into the column, caught; 2 lifted to the study; 3 hovering there; 4 out onto
            // the study's floor; 5 walked back into the opening, the fall caught; 6 lowered to the hall; 7 out onto its floor; 8 up the
            // whole way; 9 out onto the Aerie; 10 stills; then on.
            case 166: TowerVortexStep(&R.Get(), Chuck, Map, Now, Check, Shot, Cam, Uncam); return;
            // ---- (2026-11-28, docs/regions/FEYWILD-DEEPWOOD-ROUTE.md) the dense woods' trials (FeyDeepCrossing.h), the Deepwood's two
            // climbs among them: 109 the thorn crossing swung hoop to hoop, 110 the root crossing vaulted and leapt, 111 no mount in
            // a dense wood and no barriers left in the Deepwood, 112 the path's walls hold beside every piece, 113 the overhead
            // roots brachiated (both runs), 114 the root wall run along, 115 the facing pair kicked across, 116 the loose roots
            // vaulted, 117 every bed walked straight through on the ground (he gets through, at a Sanity cost).
            case 109: case 110: case 111: case 112: case 113: case 114: case 115: case 116: case 117: case 118: case 119: case 120: case 121: case 122: case 123: case 124: case 125: case 126: case 127: case 128: case 129: case 130:
            {
                // Which piece this step (or this part of it) is about, and so which wood must stand.
                const TArray<FeyDeep::FCrossing>& Xs = FeyDeep::Crossings();
                // (2026-11-29: one bed of each kind in each wood; there are some twenty now)
                TArray<const FeyDeep::FCrossing*> Beds; for (const FeyDeep::FCrossing& C : Xs) if (C.Bed1 > C.Bed0) { bool bHave = false; for (const FeyDeep::FCrossing* B : Beds) bHave |= B->Kind == C.Kind && B->D == C.D; if (!bHave) Beds.Add(&C); }
                TArray<const FeyDeep::FCrossing*> Fields; for (const FeyDeep::FCrossing& C : Xs) if (C.Kind == FeyDeep::Overhead && C.GripPts.Num()) Fields.Add(&C);
                const FeyDeep::FCrossing* Pc = nullptr;
                switch (Step)
                {
                case 109: Pc = FeyDeep::FirstOf(FeyDeep::Thorns); break;
                case 110: Pc = FeyDeep::FirstOf(FeyDeep::Roots); break;
                case 113: Pc = Fields.IsValidIndex(R->CheckSub) ? Fields[R->CheckSub] : nullptr; break;
                case 114: Pc = FeyDeep::FirstOf(FeyDeep::RootWall); break;
                case 115: Pc = FeyDeep::FirstOf(FeyDeep::WallPair); break;
                case 116: Pc = FeyDeep::FirstOf(FeyDeep::Loose); break;
                case 117: Pc = Beds.IsValidIndex(R->CheckSub) ? Beds[R->CheckSub] : nullptr; break;
                default: break;
                }
                const int32 Want = Step >= 128 ? (Step == 128 && R->CheckSub == 1 ? int32(DenseWood2) : int32(DenseWood1)) : Step == 118 || Step == 119 || Step == 123 || Step == 124 ? int32(DenseWood1) : Step == 120 || Step == 122 || Step >= 125 ? int32(DenseWood2) : Step == 121 ? (R->CheckSub == 0 ? int32(DenseWood1) : int32(DenseWood2)) : Step == 111 ? (R->CheckSub == 0 ? int32(Deepwood) : R->CheckSub == 1 ? int32(DenseWood1) : int32(DenseWood2)) : Step == 112 ? (R->CheckSub == 0 ? int32(DenseWood1) : int32(DenseWood2)) : Pc ? Pc->D : -1;
                auto Next = [&](int32 To) { Uncam(); Chuck->SetRunHeld(false); Chuck->SetTestStickWorld(FVector::ZeroVector); Chuck->SetTestHoldWorld(FVector::ZeroVector); R->bPlaced = false; R->bShort = false; R->CrackStep = To; R->PhaseStart = Now; };
                auto NextSub = [&]() { ++R->CheckSub; Uncam(); Chuck->SetRunHeld(false); Chuck->SetTestStickWorld(FVector::ZeroVector); R->bPlaced = false; R->bShort = false; R->PhaseStart = Now; };
                if (Want < 0) { Check(false, *FString::Printf(TEXT("trial_%d_built"), Step)); R->CheckSub = 0; Next(Step == 130 ? 99 : Step + 1); return; }
                // The wood loaded, its life and its pieces standing (put him at its checkpoint first).
                bool bUp = Map->IsReady(Want) && LifeOf(Want) && Map->GetLoadedCount() == 1;
                if (bUp && IsDenseWood(Want)) { bUp = false; for (TActorIterator<AFeyDeepCrossings> It(Chuck->GetWorld()); It; ++It) bUp |= It->GetDistrict() == Want; }
                if (!bUp)
                {
                    if (R->TrialLoad != Want) { Map->LoadNow(Want); Chuck->ResetAtLocation(FeyCheckpointWorld(Want)); R->TrialLoad = Want; R->bPlaced = false; R->PhaseStart = Now; return; }
                    if (Since < 20.f) return;
                    Check(false, *FString::Printf(TEXT("trial_%d_loaded"), Step)); R->CheckSub = 0; R->TrialLoad = -1; Next(Step == 130 ? 99 : Step + 1); return;
                }
                R->TrialLoad = Want;
                const FVector L = FeyLocal(Chuck->GetActorLocation()), Feet = L - FVector(0, 0, Stand);
                auto G3 = [&](const FVector2D& P) { float Z = 0; GroundAt(P.X, P.Y, Z); return FVector(P.X, P.Y, Z); };
                switch (Step)
                {
                case 113:   // (2026-11-29) every field of overhead roots, taken in turn from its end, from its other end (2026-12-03, third pass: no longer from the side, where the roots arch high over the edge) and from a corner
                {
                    const FeyDeep::FCrossing& C = *Pc;
                    const int32 Mode = R->CheckSub % 3;
                    const float S = C.S(FVector2D(L)), X = C.X(FVector2D(L));
                    // (a corner: in from behind and out to the side of the grip he aims for, toward it)
                    const float AimOut = R->bPlaced && C.X(FVector2D(R->PkAim)) >= 0.f ? 1.f : -1.f;
                    const FVector2D Way = Mode == 0 ? -C.Along : Mode == 1 ? C.Along : (C.Along - C.Perp() * (AimOut * .55f)).GetSafeNormal();
                    if (!R->bPlaced)
                    {
                        if (Chuck->IsJellyHanging() || Since < .5f) return;
                        // (a corner: the grip furthest back and out that is caught from the ground)
                        float Bs = -1e9f; R->PkAim = FVector::ZeroVector;
                        for (const FVector& Gp : C.GripPts)
                        {
                            const float Gs = C.S(FVector2D(Gp)), Gx = C.X(FVector2D(Gp));
                            // (2026-12-03: its trees stand at the path's edge; come in from the side between their trunks)
                            if (Gp.Z - G3(FVector2D(Gp)).Z > FeyDeep::RootGrip + 8.f) continue;
                            const float Score = -Gs - Gx;
                            if (Score > Bs) { Bs = Score; R->PkAim = Gp; }
                        }
                        const FVector2D Gp2(R->PkAim);
                        // (2026-12-03: the trees stand at the path's edge now; he starts on the clear strip by the bed, 45 cm out from the grip
                        // at the side, behind and out from it at a corner)
                        const float Out = C.X(Gp2) >= 0.f ? 1.f : -1.f;
                        const FVector2D From = Mode == 0 ? C.At(C.RowS.Last() + 20.f, 0.f) : Mode == 1 ? C.At(C.RowS[0] - 20.f, 0.f) : Gp2 - C.Along * 90.f + C.Perp() * (Out * 55.f);
                        const FVector2D Face = Way;
                        Put(G3(From), FVector(Face, 0.f)); R->Hits0 = AFeyDeepCrossings::Pricks; R->Hits1 = Chuck->GetSwingCatches();
                        R->PkGrip = -1; R->PkLastJump = 0.; R->bJumped = false; R->bShort = false; R->OrchidSub = 0; R->bPlaced = true; R->PhaseStart = Now; return;
                    }
                    const bool bOut = Mode == 2 ? (S > C.Bed1 || C.X(FVector2D(L)) > FeyDeep::CorridorHalf) : Mode == 0 ? S < C.Bed0 : S > C.Bed1;
                    const bool bGoing = Since < 10.f + 1.5f * C.Grips && !(bOut && Chuck->GetSwingCatches() - R->Hits1 >= 1);
                    // Mode 1 runs in from the side first, jumps as he reaches the field's edge, then swings along it.
                    if (bGoing)
                    {
                        if (Mode == 2 && !R->bJumped && Since > .5f) Drive(FVector(Way, 0.f));
                        // (2026-12-03: the roots from each side end past the middle, so at the path's edge there is no lane along it:
                        // from the side or a corner he swings in toward the path's middle, where the roots alternate RowGap apart,
                        // and on along it)
                        else if (R->bJumped) Drive(FVector(Mode < 2 ? Way : (C.Along - C.Perp() * FMath::Clamp(X / 60.f, -1.4f, 1.4f)).GetSafeNormal(), 0.f));
                    }
                    const bool bAtEdge = Mode < 2 ? Since > .8f : FVector2D::Distance(FVector2D(L), FVector2D(R->PkAim)) < 30.f;
                    if (!R->bJumped && bAtEdge && Chuck->GetCharacterMovement()->IsMovingOnGround()) { Chuck->JumpPressed(); R->bJumped = true; R->PkLastJump = Now; }
                    else if (Chuck->IsSwinging() && Chuck->GetSwingGrip() != R->PkGrip && Now - R->PkLastJump > .55f) { R->PkGrip = Chuck->GetSwingGrip(); Chuck->JumpPressed(); R->PkLastJump = Now; }
                    if (Chuck->IsSwinging() && Chuck->GetSwingCatches() - R->Hits1 >= 2 && !R->bShort) { Cam(G3(C.At(C.Bed1 + 260.f, -C.HalfWidth - 60.f)) + FVector(0, 0, 160.f), L); Shot(*FString::Printf(TEXT("DenseRootField%d"), R->CheckSub)); R->bShort = true; }
                    if (R->Frame % 20 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_FIELD mode=%d s=%.0f x=%.0f gait=%s catches=%d"), Mode, S, X, Chuck->GetGaitName(), Chuck->GetSwingCatches() - R->Hits1);
                    if (bGoing || (Since < 12.f + 1.5f * C.Grips && !Chuck->GetCharacterMovement()->IsMovingOnGround())) return;
                    const int32 Catches = Chuck->GetSwingCatches() - R->Hits1;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_FIELD_END field=%d mode=%d district=%s rows=%d grips=%d s=%.0f x=%.0f catches=%d pricks=%d"), R->CheckSub, Mode, District(C.D).Name, C.Grips, C.GripPts.Num(), S, X, Catches, AFeyDeepCrossings::Pricks - R->Hits0);
                    const TCHAR* Nm = Mode == 0 ? TEXT("dense_field_end") : Mode == 1 ? TEXT("dense_field_start") : TEXT("dense_field_corner");
                    Check(Catches >= (Mode < 2 ? C.Grips - 1 : 2), *FString::Printf(TEXT("%s_move"), Nm));
                    Check(AFeyDeepCrossings::Pricks == R->Hits0, *FString::Printf(TEXT("%s_clear_thorns"), Nm));
                    Check(bOut, *FString::Printf(TEXT("%s_past_thorns"), Nm));
                    if (Fields.IsValidIndex(R->CheckSub + 1)) { NextSub(); return; }
                    R->CheckSub = 0; Next(114); return;
                }
                case 109:   // from outside, under the first hoop: up, hoop to hoop, off past the thorns
                {
                    const FeyDeep::FCrossing& C = *Pc;
                    const int32 N = FeyDeep::Hoops;
                    const float S = C.S(FVector2D(L)), From = (N - 1) * .5f * HoopStep;
                    if (!R->bPlaced)
                    {
                        if (Chuck->IsJellyHanging() || Since < .5f) return;
                        Put(G3(C.At(From, 0.f)), FVector(-C.Along, 0.f)); R->Hits0 = AFeyDeepCrossings::Pricks; R->Hits1 = Chuck->GetSwingCatches();
                        R->PkGrip = -1; R->PkLastJump = 0.; R->bJumped = false; R->bShort = false; R->bPlaced = true; R->PhaseStart = Now; return;
                    }
                    const bool bGoing = Since < 6.f + 2.f * N && S > C.Bed0 - 120.f;
                    if (bGoing && R->bJumped) Drive(FVector(-C.Along, 0.f));
                    if (!R->bJumped && Since > .8f && Chuck->GetCharacterMovement()->IsMovingOnGround()) { Chuck->JumpPressed(); R->bJumped = true; R->PkLastJump = Now; }
                    else if (Chuck->IsSwinging() && Chuck->GetSwingGrip() != R->PkGrip && Now - R->PkLastJump > .55f) { R->PkGrip = Chuck->GetSwingGrip(); Chuck->JumpPressed(); R->PkLastJump = Now; }
                    if (Chuck->IsSwinging() && Chuck->GetSwingCatches() - R->Hits1 >= 2 && !R->bShort) { const FVector2D E = C.At(C.Bed0 - 250.f, C.HalfWidth - 50.f); Cam(G3(E) + FVector(0, 0, 150.f), L); Shot(Step == 109 ? TEXT("DenseThornHoops") : R->CheckSub == 0 ? TEXT("DenseRoots3") : TEXT("DenseRoots6")); R->bShort = true; }
                    if (R->Frame % 20 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_SWING kind=%d s=%.0f gait=%s catches=%d"), C.Kind, S, Chuck->GetGaitName(), Chuck->GetSwingCatches() - R->Hits1);
                    if (bGoing || (Since < 8.f + 2.f * N && !Chuck->GetCharacterMovement()->IsMovingOnGround())) return;
                    const TCHAR* Nm = Step == 109 ? TEXT("deep_hoops") : TEXT("dense_overhead");
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_SWING_END kind=%d grips=%d s=%.0f catches=%d pricks=%d"), C.Kind, N, S, Chuck->GetSwingCatches() - R->Hits1, AFeyDeepCrossings::Pricks - R->Hits0);
                    Check(Chuck->GetSwingCatches() - R->Hits1 >= N - 1, *FString::Printf(TEXT("%s_move"), Nm));
                    Check(AFeyDeepCrossings::Pricks == R->Hits0, *FString::Printf(TEXT("%s_clear_thorns"), Nm));
                    Check(S < C.Bed0, *FString::Printf(TEXT("%s_past_thorns"), Nm));
                    R->CheckSub = 0; Next(Step + 1); return;
                }
                case 110:   // from outside at a run: vault the root, sprint, leap the thorns, vault the second root
                {
                    const FeyDeep::FCrossing& C = *Pc;
                    const float S = C.S(FVector2D(L));
                    if (!R->bPlaced)
                    {
                        if (Since < .5f) return;
                        Put(G3(C.At(C.HalfLen + 250.f, 0.f)), FVector(-C.Along, 0.f)); Chuck->SetStamina(1.f);
                        R->Hits0 = AFeyDeepCrossings::Pricks; R->Hits1 = Chuck->GetVaults(); R->Aimed0 = Chuck->GetSprintLeaps(); R->OrchidSub = 0; R->bJumped = false; R->MinDist = 1e9f; R->bShort = false; R->bPlaced = true; R->PhaseStart = Now; return;
                    }
                    const bool bGoing = Since < 12.f && S > -C.HalfLen - 100.f;
                    if (bGoing)
                    {
                        Chuck->SetRunHeld(true); Chuck->SetTestHoldWorld(FVector(-C.Along, 0.f) + FVector(C.Perp(), 0.f) * FMath::Clamp(-C.X(FVector2D(L)) / 80.f, -.4f, .4f));
                        if (R->OrchidSub == 0 && S < FeyDeep::VaultAt + 95.f) { Chuck->JumpPressed(); R->OrchidSub = 1; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DEEP_VAULT1 s=%.0f gait=%s"), S, Chuck->GetGaitName()); }
                        if (R->OrchidSub == 1 && !R->bJumped && S < FeyDeep::VaultAt - 60.f && Chuck->GetCharacterMovement()->IsMovingOnGround() && FCString::Strcmp(Chuck->GetGaitName(), TEXT("Loop")) == 0) { Chuck->SetStamina(1.f); R->bJumped = Chuck->TrySprint(); UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DEEP_SPRINT s=%.0f started=%d"), S, R->bJumped ? 1 : 0); }
                        if (R->OrchidSub == 1 && S < FeyDeep::StripHalf + 60.f) { Chuck->JumpPressed(); R->OrchidSub = 2; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DEEP_LEAP s=%.0f gait=%s sprint=%d runup=%.0f"), S, Chuck->GetGaitName(), Chuck->IsSprinting() ? 1 : 0, Chuck->GetSprintRunup()); }
                        if (R->OrchidSub == 2 && S < -FeyDeep::VaultAt + 95.f) { Chuck->JumpPressed(); R->OrchidSub = 3; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DEEP_VAULT2 s=%.0f gait=%s"), S, Chuck->GetGaitName()); }
                        if (!R->bShort && Chuck->IsSprintLeaping()) { Cam(G3(C.At(-C.HalfLen + 40.f, -C.HalfWidth + 40.f)) + FVector(0, 0, 120.f), L); Shot(TEXT("DenseRootLeap")); R->bShort = true; }
                        if (R->Frame % 15 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DEEP_ROOTS s=%.0f x=%.0f gait=%s sprint=%d"), S, C.X(FVector2D(L)), Chuck->GetGaitName(), Chuck->IsSprinting() ? 1 : 0);
                        return;
                    }
                    Chuck->SetTestHoldWorld(FVector::ZeroVector);
                    if (Since < 14.f && !Chuck->GetCharacterMovement()->IsMovingOnGround()) return;
                    const int32 Vaults = Chuck->GetVaults() - R->Hits1, Leaps = Chuck->GetSprintLeaps() - R->Aimed0;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DEEP_ROOTS_END s=%.0f vaults=%d leaps=%d pricks=%d"), S, Vaults, Leaps, AFeyDeepCrossings::Pricks - R->Hits0);
                    Check(S < -C.HalfLen, TEXT("deep_roots_through"));
                    Check(AFeyDeepCrossings::Pricks == R->Hits0, TEXT("deep_roots_clear_thorns"));
                    Check(Leaps >= 1 && Vaults + Leaps >= 2, TEXT("deep_roots_moves"));
                    Next(111); return;
                }
                case 111:   // the mounts: none in either dense wood; the Deepwood's jellyfish at its ways in and middle, no barriers
                {
                    if (Since < 1.f) return;
                    AFeyLife* Lf = LifeOf(Want);
                    if (Want == Deepwood)
                    {
                        const TArray<AFeyJelly*> Js = Lf ? Lf->GetJellies() : TArray<AFeyJelly*>();
                        int32 Out = 0; for (AFeyJelly* J : Js) { const FVector H = FeyLocal(J->GetHome()); Out += DistrictAt(H.X, H.Y) != Deepwood; }
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_MOUNTS district=Deepwood jellies=%d outside=%d barriers=%d"), Js.Num(), Out, AFeyJelly::Barriers().Num());
                        Check(Js.Num() == 3 && Out == 0, TEXT("deep_jellies_at_homes"));
                        Check(AFeyJelly::Barriers().Num() == 0, TEXT("deep_no_barriers"));
                    }
                    else
                    {
                        const int32 Hares = Lf ? Lf->GetHares().Num() : -1, Jellies = Lf ? Lf->GetJellies().Num() : -1;
                        int32 Strays = 0; for (TActorIterator<AFeyHare> It(Chuck->GetWorld()); It; ++It) { const FVector H = FeyLocal(It->GetActorLocation()); Strays += IsDenseWood(DistrictAt(H.X, H.Y)); }
                        for (TActorIterator<AFeyJelly> It(Chuck->GetWorld()); It; ++It) { const FVector H = FeyLocal(It->GetActorLocation()); Strays += IsDenseWood(DistrictAt(H.X, H.Y)); }
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_MOUNTS district=%s hares=%d jellies=%d strays=%d"), District(Want).Name, Hares, Jellies, Strays);
                        Check(Hares == 0 && Jellies == 0 && Strays == 0, TEXT("dense_no_mounts"));
                    }
                    if (R->CheckSub < 2) { NextSub(); return; }
                    R->CheckSub = 0; Next(112); return;
                }
                case 112:   // (2026-11-29, the user: no invisible walls) away from the pieces, nothing hidden stops him leaving the path (3.6 m out:
                    // short of the oaks, whose trunks' collision is hidden behind their bark)
                {
                    int32 Hidden = 0, Tries = 0;
                    FCollisionQueryParams Q(SCENE_QUERY_STAT(DenseOpen), false, Chuck);
                    TArray<FVector2D> Pts;   // (the path's line from each of the wood's ways in to its middle)
                    for (int32 Th = 0; Th < FeyMap::Thresholds; ++Th)
                        if (FeyMap::Threshold(Th).A == Want || FeyMap::Threshold(Th).B == Want)
                            for (const FVector& P : FeyMap::Walk(Want, Th, -1)) Pts.Add(FVector2D(P));
                    { TArray<FVector2D> Fine; for (int32 I = 0; I + 1 < Pts.Num(); ++I) { const float Ln = FVector2D::Distance(Pts[I], Pts[I + 1]); for (float U = 0.f; U < Ln; U += 250.f) Fine.Add(FMath::Lerp(Pts[I], Pts[I + 1], U / FMath::Max(Ln, 1.f))); } Pts = Fine; }
                    for (int32 I = 0; I < Pts.Num(); ++I)
                    {
                        bool bPiece = false; for (const FeyDeep::FCrossing& C : Xs) bPiece |= C.D == Want && FMath::Abs(C.S(Pts[I])) < C.HalfLen + 150.f && FMath::Abs(C.X(Pts[I])) < 600.f;
                        if (bPiece) continue;
                        const FVector2D Tn = (Pts[FMath::Min(I + 1, Pts.Num() - 1)] - Pts[FMath::Max(I - 1, 0)]).GetSafeNormal(), Sd(-Tn.Y, Tn.X);
                        for (const float Side : {-1.f, 1.f})
                        {
                            const FVector A = G3(Pts[I]) + FVector(0, 0, 50.f), B = G3(Pts[I] + Sd * Side * 360.f) + FVector(0, 0, 50.f);
                            TArray<FHitResult> Hs; ++Tries;
                            Chuck->GetWorld()->SweepMultiByChannel(Hs, FeyWorld(A), FeyWorld(B), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(20.f, 30.f), Q);
                            for (const FHitResult& H : Hs)
                            {
                                const UPrimitiveComponent* Pc2 = H.GetComponent();
                                if (Cast<AFeyDeepCrossings>(H.GetActor())) continue;   // (the pieces' faces, inside their roots)
                                // (only the hidden boxes the districts stand as walls: the oaks' collision kits are their visible roots)
                                if (Pc2 && Pc2->IsA<UBoxComponent>() && (!Pc2->IsVisible() || Pc2->bHiddenInGame) && H.bBlockingHit) { ++Hidden; if (Hidden < 6) UE_LOG(LogTemp, Warning, TEXT("CHUCK_FEY_HIDDEN_WALL at=%.0f,%.0f side=%.0f by=%s comp=%s out=%.0f"), Pts[I].X, Pts[I].Y, Side, *GetNameSafe(H.GetActor()), *GetNameSafe(Pc2), FVector2D::Distance(FVector2D(FeyLocal(H.ImpactPoint)), Pts[I])); break; }
                            }
                        }
                    }
                    if (R->CheckSub == 0 && !R->bShort)   // (and stills of the root crossing and the thorn crossing from the path)
                        if (const FeyDeep::FCrossing* Ro = FeyDeep::FirstOf(FeyDeep::Roots, Want)) { Cam(G3(Ro->At(Ro->HalfLen + 900.f, 120.f)) + FVector(0, 0, 200.f), G3(Ro->Centre) + FVector(0, 0, 80.f)); if (Since < 1.4f) return; Shot(TEXT("DenseRootCrossing")); R->bShort = true; return; }
                    if (R->CheckSub == 1 && !R->bShort)
                        if (const FeyDeep::FCrossing* Th = FeyDeep::FirstOf(FeyDeep::Thorns, Want)) { Cam(G3(Th->At(-Th->HalfLen - 700.f, -100.f)) + FVector(0, 0, 190.f), G3(Th->Centre) + FVector(0, 0, 80.f)); if (Since < 1.4f) return; Shot(TEXT("DenseThornCrossing")); R->bShort = true; return; }
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_OPEN district=%s tries=%d hidden=%d"), District(Want).Name, Tries, Hidden);
                    Check(Tries > 40 && Hidden == 0, TEXT("dense_no_hidden_walls"));
                    if (R->CheckSub == 0) { NextSub(); return; }
                    R->CheckSub = 0; Next(113); return;
                }
                case 114:   // the root wall: run in beside it, jump onto it just before the thorns, run along it, down past them
                case 115:   // the facing pair: onto the first, kick across to the second, down past the thorns
                {
                    const FeyDeep::FCrossing& C = *Pc;
                    const float S = C.S(FVector2D(L)), X = C.X(FVector2D(L));
                    const float Lane = Step == 114 ? C.Side * (FeyDeep::WallFace - 38.f) : (FeyDeep::PairFace - 38.f);
                    if (!R->bPlaced)
                    {
                        if (Since < .5f) return;
                        Put(G3(C.At(C.Bed0 - 320.f, Lane)), FVector(C.Along, 0.f));
                        R->Hits0 = AFeyDeepCrossings::Pricks; R->Hits1 = Chuck->GetWallSideRuns(); R->Aimed0 = Chuck->GetWallChains(); R->bJumped = false; R->OrchidSub = 0; R->bShort = false; R->PkT0 = -1.; R->bPlaced = true; R->PhaseStart = Now; return;
                    }
                    const bool bGoing = Since < 6.f && S < C.Bed1 + 140.f;
                    if (bGoing) Drive(FVector(C.Along, 0.f) + FVector(C.Perp(), 0.f) * FMath::Clamp((Lane - X) / 60.f, -.5f, .5f));
                    if (!R->bJumped && S > C.Bed0 - 50.f)
                    {
                        // (2026-12-03) what is beside him at his chest, toward the log, and ahead
                        FHitResult Hs, Ha; FCollisionQueryParams Qw(SCENE_QUERY_STAT(DenseWallProbe), false, Chuck);
                        const FVector Ch = Chuck->GetActorLocation() + FVector(0, 0, 5), Sd3 = FVector(C.Perp() * (Step == 114 ? C.Side : 1.f), 0.f);
                        const bool bS = Chuck->GetWorld()->SweepSingleByChannel(Hs, Ch, Ch + Sd3 * 80.f, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(4.f), Qw);
                        const bool bA = Chuck->GetWorld()->SweepSingleByChannel(Ha, Ch, Ch + FVector(C.Along, 0.f) * 75.f, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(6.f), Qw);
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_WALL_PROBE side=%d dist=%.0f nz=%.2f by=%s ahead=%d adist=%.0f an=%s by=%s"), bS ? 1 : 0, bS ? Hs.Distance : -1.f, bS ? Hs.ImpactNormal.Z : 0.f, *GetNameSafe(Hs.GetComponent()), bA ? 1 : 0, bA ? Ha.Distance : -1.f, *Ha.ImpactNormal.ToCompactString(), *GetNameSafe(Ha.GetComponent()));
                        Chuck->JumpPressed(); R->bJumped = true; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_WALL_JUMP s=%.0f x=%.0f gait=%s"), S, X, Chuck->GetGaitName());
                    }
                    // (2026-12-05, the user: "i always fall when jumping to the other log for the 2nd run") Kicked across late in
                    // the first run (CHUCK_PAIR_KICK seconds into it), the stick held over toward the far log (CHUCK_PAIR_STEER),
                    // as a player does; by default early, the stick along the path.
                    const float PairKick = FCString::Atof(*FPlatformMisc::GetEnvironmentVariable(TEXT("CHUCK_PAIR_KICK")));
                    const float PairSteer = FCString::Atof(*FPlatformMisc::GetEnvironmentVariable(TEXT("CHUCK_PAIR_STEER")));
                    if (Step == 115 && R->OrchidSub == 0 && Chuck->IsWallSideRunning() && R->PkT0 < 0.) R->PkT0 = Now;
                    if (Step == 115 && R->OrchidSub == 0 && Chuck->IsWallSideRunning() && (PairKick > 0.f ? Now - R->PkT0 >= PairKick : S > C.Bed0 + 60.f)) { Chuck->JumpPressed(); R->OrchidSub = 1; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_KICK s=%.0f x=%.0f z=%.0f"), S, X, Chuck->GetActorLocation().Z); }
                    if (Step == 115 && R->OrchidSub == 1 && PairSteer > 0.f && !Chuck->IsWallSideRunning() && bGoing) Drive(FVector(C.Along, 0.f) - FVector(C.Perp(), 0.f) * FMath::Sign(X) * PairSteer);
                    if (!R->bShort && Chuck->IsWallSideRunning() && (Step == 114 || R->OrchidSub == 1)) { Cam(G3(C.At(C.Bed1 + 300.f, -Lane * .3f)) + FVector(0, 0, 120.f), L); Shot(Step == 114 ? TEXT("DenseRootWall") : TEXT("DenseWallPair")); R->bShort = true; }
                    if (R->Frame % 10 == 0) UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_WALL s=%.0f x=%.0f gait=%s"), S, X, Chuck->GetGaitName());
                    if (bGoing || (Since < 8.f && !Chuck->GetCharacterMovement()->IsMovingOnGround())) return;
                    const int32 Runs = Chuck->GetWallSideRuns() - R->Hits1, Chains = Chuck->GetWallChains() - R->Aimed0;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_WALL_END kind=%d s=%.0f runs=%d chains=%d pricks=%d"), C.Kind, S, Runs, Chains, AFeyDeepCrossings::Pricks - R->Hits0);
                    const TCHAR* Nm = Step == 114 ? TEXT("dense_wall") : TEXT("dense_pair");
                    Check(Step == 114 ? Runs >= 1 : Chains >= 1, *FString::Printf(TEXT("%s_move"), Nm));
                    Check(AFeyDeepCrossings::Pricks == R->Hits0, *FString::Printf(TEXT("%s_clear_thorns"), Nm));
                    Check(S > C.Bed1, *FString::Printf(TEXT("%s_past_thorns"), Nm));
                    Next(Step + 1); return;
                }
                case 116:   // the loose roots: at a run, a jump just before each (his speed vault), on past them
                {
                    const FeyDeep::FCrossing& C = *Pc;
                    const float S = C.S(FVector2D(L));
                    if (!R->bPlaced) { if (Since < .5f) return; Put(G3(C.At(-C.HalfLen - 200.f, 0.f)), FVector(C.Along, 0.f)); R->Hits1 = Chuck->GetVaults(); R->OrchidSub = 0; R->bShort = false; R->bPlaced = true; R->PhaseStart = Now; return; }
                    const bool bGoing = Since < 7.f && S < C.HalfLen + 100.f;
                    if (bGoing)
                    {
                        Drive(FVector(C.Along, 0.f) + FVector(C.Perp(), 0.f) * FMath::Clamp(-C.X(FVector2D(L)) / 60.f, -.4f, .4f));
                        if (C.Rolls.IsValidIndex(R->OrchidSub) && S > C.Rolls[R->OrchidSub] - 95.f) { Chuck->JumpPressed(); ++R->OrchidSub; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_LOOSE_JUMP s=%.0f gait=%s"), S, Chuck->GetGaitName()); }
                        if (!R->bShort && Chuck->GetVaults() > R->Hits1) { Shot(TEXT("DenseLooseVault")); R->bShort = true; }
                        return;
                    }
                    if (Since < 9.f && !Chuck->GetCharacterMovement()->IsMovingOnGround()) return;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_LOOSE_END s=%.0f vaults=%d"), S, Chuck->GetVaults() - R->Hits1);
                    Check(S > C.HalfLen, TEXT("dense_loose_past"));
                    Check(Chuck->GetVaults() - R->Hits1 >= 1, TEXT("dense_loose_vault"));
                    Next(117); return;
                }
                case 117:   // each bed in turn, walked straight through on the ground with no moves: through, pricked, never stuck
                {
                    const FeyDeep::FCrossing& C = *Pc;
                    const float S = C.S(FVector2D(L));
                    const float From = C.Kind == FeyDeep::Roots ? -FeyDeep::VaultAt + 120.f : C.Bed0 - 150.f, To = C.Kind == FeyDeep::Roots ? FeyDeep::VaultAt - 120.f : C.Bed1 + 120.f;
                    if (!R->bPlaced) { if (Since < .5f) return; Put(G3(C.At(From, 0.f)), FVector(C.Along, 0.f)); R->Hits0 = AFeyDeepCrossings::Pricks; R->MinDist = Chuck->GetSanity(); R->bPlaced = true; R->PhaseStart = Now; return; }
                    const bool bThrough = S > To;
                    if (!bThrough && Since < 30.f) { Chuck->SetRunHeld(true); Chuck->SetTestStickWorld(FVector(C.Along, 0.f)); Chuck->AddMovementInput(FVector(C.Along, 0.f), 1.f, true); return; }
                    const int32 Lost = int32(R->MinDist) - Chuck->GetSanity();
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_WALKED kind=%d district=%s bed_m=%.1f seconds=%.1f through=%d pricks=%d sanity_lost=%d"), C.Kind, District(C.D).Name, (C.Bed1 - C.Bed0) / 100.f, Since, bThrough ? 1 : 0, AFeyDeepCrossings::Pricks - R->Hits0, Lost);
                    Check(bThrough, TEXT("dense_thorns_walk_through"));
                    Check(AFeyDeepCrossings::Pricks > R->Hits0 && Chuck->GetSanity() > 0, TEXT("dense_thorns_cost"));
                    if (Beds.IsValidIndex(R->CheckSub + 1)) { NextSub(); return; }
                    R->CheckSub = 0; Next(118); return;
                }
                case 118:   // (2026-11-28, step 4) standing under Dense Wood 1's flytrap: caught, 2 Sanity, held, spat back, his CrashLand
                case 119:   // running at it, a roll under it as it gapes: past untouched
                {
                    AFeyFlytrap* T = nullptr; for (const TWeakObjectPtr<AFeyFlytrap>& P : AFeyFlytrap::All()) if (P.IsValid() && !P->IsBeat() && !P->IsSide() && !T) T = P.Get();
                    if (!T) { if (Since < 6.f) return; Check(false, TEXT("flytrap_built")); Next(Step + 1); return; }
                    const FVector Sp = T->GetSpot(); const FVector2D Al = T->GetAlong();
                    const float S = FVector2D::DotProduct(FVector2D(L) - FVector2D(Sp), Al);
                    if (!R->bPlaced)
                    {
                        if (Since < .5f || T->GetState() != AFeyFlytrap::EState::Idle) return;
                        AFeyFlytrap::bTestHold = true;
                        Put(Step == 118 ? Sp + FVector(Al * 20.f, 0.f) : G3(FVector2D(Sp) - Al * 200.f), FVector(Al, 0.f));   // (119: inside its 3 m, so it gapes as he sets off; a plain run would end in its jaws)
                        R->Hits0 = AFeyFlytrap::Catches; R->Hits1 = AFeyFlytrap::Spits; R->Aimed0 = Chuck->GetCrashLands(); R->MinDist = Chuck->GetSanity(); R->OrchidSub = 0; R->bShort = false; R->bPlaced = true; R->PhaseStart = Now; return;
                    }
                    if (Since > .6f) AFeyFlytrap::bTestHold = false;
                    const FVector Hd = Sp + FVector(0, 0, T->GetHeadDrop());
                    if (Step == 118)
                    {
                        if (R->OrchidSub == 0 && T->GetState() == AFeyFlytrap::EState::Gape)
                        {
                            Cam(Sp - FVector(Al * 520.f, 0.f) + FVector(-Al.Y, Al.X, 0.f) * 280.f + FVector(0, 0, 170.f), Hd - FVector(0, 0, 120.f));
                            if (Since > 1.f) { Shot(TEXT("FlytrapGape")); R->OrchidSub = 1; }
                        }
                        if (R->OrchidSub == 1 && Chuck->IsLegHeld() && T->GetState() == AFeyFlytrap::EState::Hold && T->GetHeadDrop() > 220.f) { Shot(TEXT("FlytrapHold")); R->OrchidSub = 2; }
                        if (Since < 10.f && !(AFeyFlytrap::Spits > R->Hits1 && Chuck->GetCrashLands() > R->Aimed0 && Chuck->GetCharacterMovement()->IsMovingOnGround() && !Chuck->IsThrown())) return;
                        const int32 Lost = int32(R->MinDist) - Chuck->GetSanity();
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_FLYTRAP_TEST_CAUGHT catches=%d spits=%d crash=%d sanity_lost=%d landed_s=%.0f"), AFeyFlytrap::Catches - R->Hits0, AFeyFlytrap::Spits - R->Hits1, Chuck->GetCrashLands() - R->Aimed0, Lost, S);
                        Check(AFeyFlytrap::Catches > R->Hits0, TEXT("flytrap_catches"));
                        Check(Lost == 2, TEXT("flytrap_costs_two"));
                        Check(AFeyFlytrap::Spits > R->Hits1 && Chuck->GetCrashLands() > R->Aimed0, TEXT("flytrap_spits_crashland"));
                        Check(FMath::Abs(S) > 150.f, TEXT("flytrap_spits_clear"));
                        Next(119); return;
                    }
                    // 119: run at it as it gapes; roll as it drops (he is rolling as it shuts), run on
                    const bool bGoing = Since < 6.f && S < 450.f;
                    if (Since < .6f) return;
                    if (bGoing)
                    {
                        const FVector2D Pp(-Al.Y, Al.X);
                        Drive(FVector(Al, 0.f) + FVector(Pp, 0.f) * FMath::Clamp(-FVector2D::DotProduct(FVector2D(L) - FVector2D(Sp), Pp) / 60.f, -.4f, .4f));
                        if (R->OrchidSub == 0 && T->GetState() == AFeyFlytrap::EState::Drop && Chuck->GetCharacterMovement()->IsMovingOnGround()) { Chuck->DodgeToward(FVector2D::ZeroVector); R->OrchidSub = 1; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_FLYTRAP_TEST_ROLL s=%.0f"), S); }
                        if (R->OrchidSub == 1 && Chuck->IsRolling() && !R->bShort) { Cam(Sp + FVector(Al * 520.f, 0.f) + FVector(Pp, 0.f) * 250.f + FVector(0, 0, 160.f), L); Shot(TEXT("FlytrapRoll")); R->bShort = true; }
                        return;
                    }
                    if (Since < 8.f && T->GetState() != AFeyFlytrap::EState::Rise && T->GetState() != AFeyFlytrap::EState::Idle) return;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_FLYTRAP_TEST_ROLLED s=%.0f catches=%d rolled=%d state=%s"), S, AFeyFlytrap::Catches - R->Hits0, R->OrchidSub, T->GetStateName());
                    Check(R->OrchidSub == 1 && AFeyFlytrap::Catches == R->Hits0 && S > 150.f, TEXT("flytrap_roll_past"));
                    Next(120); return;
                }
                case 120:   // Dense Wood 2's three: each strikes on its own beat, in turn along the path, him well away
                {
                    TArray<AFeyFlytrap*> Ts; for (const TWeakObjectPtr<AFeyFlytrap>& P : AFeyFlytrap::All()) if (P.IsValid() && P->IsBeat() && !P->IsSide() && Ts.Num() < 3) Ts.Add(P.Get());
                    int32 SideBeats = 0; for (const TWeakObjectPtr<AFeyFlytrap>& P : AFeyFlytrap::All()) SideBeats += P.IsValid() && P->IsBeat() && P->IsSide();
                    if (!R->bPlaced)
                    {
                        if (Since < 1.f) return;
                        if (Ts.Num() < 3) { Check(false, TEXT("flytraps_row_built")); Next(99); return; }
                        const FVector2D Mid = (FVector2D(Ts[0]->GetSpot()) + FVector2D(Ts[2]->GetSpot())) * .5f, Al = Ts[1]->GetAlong();
                        Put(G3(FVector2D(Ts[0]->GetSpot()) - Al * 700.f), FVector(Al, 0.f));
                        Cam(G3(FVector2D(Ts[0]->GetSpot()) - Al * 900.f) + FVector(0, 0, 260.f), G3(Mid) + FVector(0, 0, 200.f));
                        R->Hits0 = AFeyFlytrap::Strikes; R->Hits1 = AFeyFlytrap::Catches; R->Aimed0 = AFeyFlytrap::SideStrikes; R->OrchidSub = 0; R->bShort = false; R->bPlaced = true; R->PhaseStart = Now; return;
                    }
                    if (!R->bShort && Since > 2.f) for (AFeyFlytrap* T : Ts) if (T->GetState() == AFeyFlytrap::EState::Drop) { Shot(TEXT("FlytrapRow")); R->bShort = true; break; }
                    if (Since < 2.f * AFeyFlytrap::Period) return;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_FLYTRAP_TEST_ROW traps=%d strikes=%d catches=%d side_beat_traps=%d side_strikes=%d"), Ts.Num(), AFeyFlytrap::Strikes - R->Hits0, AFeyFlytrap::Catches - R->Hits1, SideBeats, AFeyFlytrap::SideStrikes - int32(R->Aimed0));
                    Check(AFeyFlytrap::Strikes - R->Hits0 >= 5 && AFeyFlytrap::Catches == R->Hits1, TEXT("flytraps_row_beats"));
                    Check(SideBeats >= 2 && AFeyFlytrap::SideStrikes - int32(R->Aimed0) >= 2, TEXT("flytraps_side_beats"));
                    Next(121); return;
                }
                case 121:   // (step 5) each dense wood's creatures and rewards are there; a mite at its nest comes at him and bites
                {
                    AFeyLife* Lf = LifeOf(Want);
                    if (!R->bPlaced)
                    {
                        if (Since < 1.f) return;
                        int32 Cigs = 0; for (TActorIterator<ACigarettePickup> It(Chuck->GetWorld()); It; ++It) { const FVector Q = FeyLocal(It->GetActorLocation()); Cigs += DistrictAt(Q.X, Q.Y) == Want; }
                        // (2026-11-29, the user) its rewards are cigarette tufts, no loose cigarettes
                        int32 Tufts = 0; for (TActorIterator<AGrassTuft> It(Chuck->GetWorld()); It; ++It) { const FVector Q = FeyLocal(It->GetActorLocation()); Tufts += DistrictAt(Q.X, Q.Y) == Want && It->Cigarettes > 0; }
                        const int32 Mites = Lf ? Lf->GetMites().Num() : 0, Moths = Lf ? Lf->GetMoths().Num() : 0;
                        const int32 Orchids = Lf ? Lf->GetOrchids().Num() : 0;
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DENSE_LIFE district=%s mites=%d moths=%d cigarettes=%d tufts=%d orchids=%d"), District(Want).Name, Mites, Moths, Cigs, Tufts, Orchids);
                        Check(Mites >= 3 && Moths >= 1 && Tufts >= 4 && Cigs == 0, TEXT("dense_creatures_rewards"));
                        Check(Orchids >= 2, TEXT("dense_orchids"));
                        if (R->CheckSub == 1 || Mites == 0) { if (R->CheckSub == 0) { NextSub(); return; } R->CheckSub = 0; Next(122); return; }
                        const FVector Mt = FeyLocal(Lf->GetMites()[0]->GetActorLocation());
                        const FVector2D Into = (FVector2D(Mt) - FVector2D(Mt + FVector(120.f, 0, 0))).GetSafeNormal();
                        Put(G3(FVector2D(Mt) + FVector2D(120.f, 0.f)), FVector(Into, 0.f)); R->Hits0 = AFeyMite::Bites; R->MinDist = Chuck->GetSanity(); R->bPlaced = true; R->PhaseStart = Now; return;
                    }
                    if (Since < 10.f && AFeyMite::Bites == R->Hits0) return;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DENSE_MITES bites=%d sanity_lost=%d"), AFeyMite::Bites - R->Hits0, int32(R->MinDist) - Chuck->GetSanity());
                    Check(AFeyMite::Bites > R->Hits0, TEXT("dense_mites_bite"));
                    NextSub(); return;
                }
                case 122:   // hanging from the long run's root under its moth: it touches him, a Sanity point, and he holds on
                {
                    AFeyLife* Lf = LifeOf(Want);
                    const FeyDeep::FCrossing* C = nullptr; for (const FeyDeep::FCrossing& X : Xs) if (X.D == Want && X.Kind == FeyDeep::Overhead && X.Grips >= 6 && !C) C = &X;
                    int32 Mi = -1; if (Lf) for (int32 I = 0; I < Lf->GetMoths().Num(); ++I) if (C && FVector2D::Distance(FVector2D(Lf->GetMoths()[I].Home), C->Centre) < 600.f) Mi = I;
                    if (!C || Mi < 0) { Check(false, TEXT("dense_moth_over_roots")); Next(123); return; }
                    const FVector Home = Lf->GetMoths()[Mi].Home;
                    if (!R->bPlaced)
                    {
                        if (Since < 1.f) return;
                        // under the grip nearest the moth, a hop up to it
                        float Bs = 1e9f; FVector2D Best = C->Centre;
                        for (const FVector& Gp : C->GripPts) { const float D = FVector2D::Distance(FVector2D(Gp), FVector2D(Home) - C->Along * 60.f); if (D < Bs) { Bs = D; Best = FVector2D(Gp); } }
                        Put(G3(Best), FVector(C->Along, 0.f)); R->Hits0 = AFeyLife::MothSwingTouches; R->Hits1 = AFeyLife::MothTouches; R->OrchidSub = 0; R->bJumped = false; R->bShort = false; R->bPlaced = true; R->PhaseStart = Now; return;
                    }
                    if (!R->bJumped && Since > .6f) { Chuck->JumpPressed(); R->bJumped = true; }
                    if (R->OrchidSub == 0 && Chuck->IsSwinging()) { R->OrchidSub = 1; R->MinDist = Chuck->GetSanity(); }
                    if (R->OrchidSub == 1 && AFeyLife::MothSwingTouches > R->Hits0) { R->OrchidSub = 2; R->PkT0 = Now; Cam(G3(C->At(C->Bed1 + 250.f, 140.f)) + FVector(0, 0, 120.f), L); Shot(TEXT("DenseMothSwing")); }
                    if (R->OrchidSub == 2 && Now - R->PkT0 > .6f)
                    {
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DENSE_MOTH_SWING touches=%d sanity_lost=%d swinging=%d"), AFeyLife::MothSwingTouches - R->Hits0, int32(R->MinDist) - Chuck->GetSanity(), Chuck->IsSwinging() ? 1 : 0);
                        Check(int32(R->MinDist) - Chuck->GetSanity() == 1 && Chuck->IsSwinging(), TEXT("dense_moth_swing_holds"));
                        Next(123); return;
                    }
                    if (Since < 14.f) return;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DENSE_MOTH_SWING touches=0 swinging=%d gait=%s"), Chuck->IsSwinging() ? 1 : 0, Chuck->GetGaitName());
                    Check(false, TEXT("dense_moth_swing_holds")); Next(123); return;
                }
                case 123:   // (2026-11-29) standing on the path by Dense Wood 1's sideways flytrap: it lunges across at him, catches him, 2 Sanity, spits him
                case 124:   // rolling as it lunges: it misses
                {
                    AFeyFlytrap* T = nullptr; for (const TWeakObjectPtr<AFeyFlytrap>& P : AFeyFlytrap::All()) if (P.IsValid() && P->IsSide() && !P->IsBeat() && !T) T = P.Get();
                    if (!T) { if (Since < 6.f) return; Check(false, TEXT("side_flytrap_built")); Next(Step + 1); return; }
                    const FVector Sp = T->GetSpot(); const FVector2D Al = T->GetAlong(), Pp(-Al.Y, Al.X);
                    if (!R->bPlaced)
                    {
                        if (Since < .5f || T->GetState() != AFeyFlytrap::EState::Idle) return;
                        AFeyFlytrap::bTestHold = true;
                        Put(G3(FVector2D(Sp) + Pp * (-T->GetSide() * 40.f)), FVector(Al, 0.f));
                        R->Hits0 = AFeyFlytrap::Catches; R->Hits1 = AFeyFlytrap::Spits; R->Aimed0 = Chuck->GetCrashLands(); R->MinDist = Chuck->GetSanity(); R->OrchidSub = 0; R->bShort = false; R->bPlaced = true; R->PhaseStart = Now; return;
                    }
                    if (Since > .6f) AFeyFlytrap::bTestHold = false;
                    if (!R->bShort && T->GetState() == AFeyFlytrap::EState::Gape)
                    { Cam(G3(FVector2D(Sp) - Al * 420.f - Pp * T->GetSide() * 160.f) + FVector(0, 0, 150.f), Sp + FVector(0, 0, 60.f) + FVector(Pp * T->GetSide() * 150.f, 0.f)); }
                    if (T->GetState() == AFeyFlytrap::EState::Drop && R->OrchidSub == 0)
                    {
                        R->OrchidSub = 1;
                        if (Step == 124 && Chuck->GetCharacterMovement()->IsMovingOnGround()) { Chuck->DodgeToward(FVector2D::ZeroVector); UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_SIDETRAP_TEST_ROLL")); }
                    }
                    if (T->GetState() == AFeyFlytrap::EState::Shut && !R->bShort) { Shot(Step == 123 ? TEXT("FlytrapSideStrike") : TEXT("FlytrapSideRoll")); R->bShort = true; }
                    if (Step == 123)
                    {
                        if (Since < 10.f && !(AFeyFlytrap::Spits > R->Hits1 && Chuck->GetCrashLands() > R->Aimed0 && Chuck->GetCharacterMovement()->IsMovingOnGround() && !Chuck->IsThrown())) return;
                        const int32 Lost = int32(R->MinDist) - Chuck->GetSanity();
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_SIDETRAP_TEST_CAUGHT catches=%d spits=%d crash=%d sanity_lost=%d"), AFeyFlytrap::Catches - R->Hits0, AFeyFlytrap::Spits - R->Hits1, Chuck->GetCrashLands() - R->Aimed0, Lost);
                        Check(AFeyFlytrap::Catches > R->Hits0, TEXT("side_flytrap_catches"));
                        Check(Lost == 2, TEXT("side_flytrap_costs_two"));
                        Check(AFeyFlytrap::Spits > R->Hits1 && Chuck->GetCrashLands() > R->Aimed0, TEXT("side_flytrap_spits"));
                        Next(124); return;
                    }
                    if (Since < 8.f && !(R->OrchidSub == 1 && (T->GetState() == AFeyFlytrap::EState::Rise || T->GetState() == AFeyFlytrap::EState::Idle))) return;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_SIDETRAP_TEST_ROLLED catches=%d struck=%d state=%s"), AFeyFlytrap::Catches - R->Hits0, R->OrchidSub, T->GetStateName());
                    Check(R->OrchidSub == 1 && AFeyFlytrap::Catches == R->Hits0, TEXT("side_flytrap_roll_past"));
                    Next(125); return;
                }
                case 125:   // (2026-11-29) the shambling mound: standing by it on the path, it rises, catches him, engulfs him (2 Sanity), spits him out
                case 126:   // rolling as it lashes: past its tendril
                case 127:   // running away: it gives up and goes back to its place
                {
                    AFeyMound* M = nullptr; for (const TWeakObjectPtr<AFeyMound>& P : AFeyMound::All()) if (P.IsValid() && !M && P->GetDistrict() == Want) M = P.Get();
                    if (!M) { if (Since < 6.f) return; Check(false, TEXT("mound_built")); Next(Step == 130 ? 99 : Step + 1); return; }
                    const FVector Mp = M->GetLocal(); const FVector2D ToPath = (FVector2D(M->GetHome()) - FVector2D(Mp)).IsNearlyZero() ? FVector2D(FRotator(0.f, M->GetActorRotation().Yaw, 0.f).Vector()) : FVector2D(FRotator(0.f, M->GetActorRotation().Yaw, 0.f).Vector());
                    if (!R->bPlaced)
                    {
                        if (Since < .5f) return;
                        if (Step == 125)
                        {
                            if (M->GetState() != AFeyMound::EState::Lying) return;
                            AFeyMound::bTestHold = true;
                            Put(G3(FVector2D(Mp) + ToPath * 430.f), FVector(-ToPath, 0.f));
                        }
                        else if (Step == 126)
                        {
                            // (it may have given up and gone back meanwhile: standing near it brings it on again from any state but rising or lying down)
                            if (M->GetState() == AFeyMound::EState::Rise || M->GetState() == AFeyMound::EState::Settle || M->GetState() == AFeyMound::EState::Spit || M->GetState() == AFeyMound::EState::Engulf)
                            { if (Since > 20.f) { Check(false, TEXT("mound_standing")); Next(127); } return; }
                            AFeyMound::bTestHold = false;
                            Put(G3(FVector2D(Mp) + ToPath * 270.f), FVector(ToPath, 0.f));
                        }
                        else
                        {   // (beyond its lash, inside its waking distance)
                            // (from it lying at its place again: on the path in front of it, then away along the path)
                            if (M->GetState() != AFeyMound::EState::Lying) { if (Since > 40.f) { Check(false, TEXT("mound_comes")); Next(128); } return; }
                            const FVector2D F = M->GetHomeFace(), Along(-F.Y, F.X);
                            AFeyMound::bTestHold = false; Put(G3(FVector2D(M->GetHome()) + F * 440.f), FVector(Along, 0.f));
                        }
                        R->Hits0 = AFeyMound::Engulfs; R->Hits1 = AFeyMound::LashHits; R->Aimed0 = Chuck->GetCrashLands(); R->MinDist = Chuck->GetSanity();
                        R->PkAim = FVector(AFeyMound::Lashes, AFeyMound::GaveUp, AFeyMound::Rises); R->OrchidSub = 0; R->PkT0 = -1.; R->bShort = false; R->bPlaced = true; R->PhaseStart = Now; return;
                    }
                    if (Since > .5f) AFeyMound::bTestHold = false;
                    if (Step == 125)
                    {
                        if (!R->bShort && (M->GetState() == AFeyMound::EState::Tell || M->GetState() == AFeyMound::EState::Engulf))
                        { Cam(G3(FVector2D(Mp) + ToPath * 650.f + FVector2D(-ToPath.Y, ToPath.X) * 300.f) + FVector(0, 0, 160.f), Mp + FVector(0, 0, 130.f)); Shot(M->GetState() == AFeyMound::EState::Tell ? TEXT("MoundTell") : TEXT("MoundEngulf")); R->bShort = M->GetState() == AFeyMound::EState::Engulf; }
                        if (Since < 16.f && !(AFeyMound::Spits > 0 && AFeyMound::Engulfs > R->Hits0 && Chuck->GetCrashLands() > R->Aimed0 && Chuck->GetCharacterMovement()->IsMovingOnGround() && !Chuck->IsThrown())) return;
                        const int32 Lost = int32(R->MinDist) - Chuck->GetSanity();
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MOUND_TEST_CAUGHT rises=%d lashes=%d lash_hits=%d engulfs=%d spits=%d sanity_lost=%d crash=%d visible=%d"), AFeyMound::Rises - int32(R->PkAim.Z), AFeyMound::Lashes - int32(R->PkAim.X),
                            AFeyMound::LashHits - R->Hits1, AFeyMound::Engulfs - R->Hits0, AFeyMound::Spits, Lost, Chuck->GetCrashLands() - R->Aimed0, Chuck->GetMesh()->IsVisible() ? 1 : 0);
                        Check(AFeyMound::Rises > int32(R->PkAim.Z), TEXT("mound_rises"));
                        Check(AFeyMound::Engulfs > R->Hits0 && Lost == 2, TEXT("mound_engulfs_two"));
                        Check(Chuck->GetCrashLands() > R->Aimed0 && Chuck->GetMesh()->IsVisible(), TEXT("mound_spits_him_out"));
                        Next(126); return;
                    }
                    if (Step == 126)
                    {
                        if (M->GetState() == AFeyMound::EState::Tell && R->PkT0 < 0.) R->PkT0 = Now;
                        if (R->PkT0 > 0. && Now - R->PkT0 > .34f && R->OrchidSub == 0 && Chuck->GetCharacterMovement()->IsMovingOnGround()) { Chuck->DodgeToward(FVector2D::ZeroVector); R->OrchidSub = 1; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MOUND_TEST_ROLL")); }
                        if (R->OrchidSub == 1 && M->GetState() == AFeyMound::EState::Lash && !R->bShort) { Cam(G3(FVector2D(Mp) + ToPath * 520.f + FVector2D(-ToPath.Y, ToPath.X) * 420.f) + FVector(0, 0, 170.f), (Mp + L) * .5f + FVector(0, 0, 60.f)); Shot(TEXT("MoundLash")); R->bShort = true; }
                        const bool bDone = R->OrchidSub == 1 && AFeyMound::Lashes > int32(R->PkAim.X) && M->GetState() != AFeyMound::EState::Lash && M->GetState() != AFeyMound::EState::Tell;
                        if (Since < 10.f && !bDone) return;
                        AFeyMound::bTestHold = true;   // (it goes back: the next part starts from it standing at its place)
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MOUND_TEST_ROLLED lashes=%d lash_hits=%d engulfs=%d rolled=%d state=%s"), AFeyMound::Lashes - int32(R->PkAim.X), AFeyMound::LashHits - R->Hits1, AFeyMound::Engulfs - R->Hits0, R->OrchidSub, M->GetStateName());
                        Check(R->OrchidSub == 1 && AFeyMound::Lashes > int32(R->PkAim.X) && AFeyMound::LashHits == R->Hits1 && AFeyMound::Engulfs == R->Hits0, TEXT("mound_roll_past_lash"));
                        Next(127); return;
                    }
                    // 127: waiting at his distance for it to come (it rises again if it lay down), then running away along the path
                    if (R->OrchidSub == 0)
                    {
                        if (M->GetState() == AFeyMound::EState::Rise || M->GetState() == AFeyMound::EState::Chase) { R->OrchidSub = 1; R->PkT0 = Now; }
                        if (Since > 14.f) { Check(false, TEXT("mound_comes")); Next(128); return; }
                        return;
                    }
                    AFeyFlytrap::bTestHold = true;   // (2026-12-02: the next stretch's sideways flytraps strike on a beat; one catch spat him back into the mound's reach. This is the mound's test)
                    const FVector2D Away(-M->GetHomeFace().Y, M->GetHomeFace().X);   // (along the path)
                    if (Now - R->PkT0 < 30.f && M->GetState() != AFeyMound::EState::Return && M->GetState() != AFeyMound::EState::Settle && M->GetState() != AFeyMound::EState::Lying) { Chuck->SetRunHeld(true); Drive(FVector(Away, 0.f)); return; }
                    Chuck->SetRunHeld(false);
                    if (Now - R->PkT0 < 75.f && M->GetState() == AFeyMound::EState::Return) return;   // (walking back from up to 14 m at 1 m/s)
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MOUND_TEST_OUTRUN gave_up=%d engulfs=%d dist=%.0f state=%s"), AFeyMound::GaveUp - int32(R->PkAim.Y), AFeyMound::Engulfs - R->Hits0, FVector::Dist2D(L, M->GetLocal()), M->GetStateName());
                    Check(AFeyMound::GaveUp > int32(R->PkAim.Y) && AFeyMound::Engulfs == R->Hits0, TEXT("mound_outrun_gives_up"));
                    Check(M->GetState() == AFeyMound::EState::Settle || M->GetState() == AFeyMound::EState::Lying || FVector::Dist2D(M->GetLocal(), M->GetHome()) < 200.f, TEXT("mound_goes_back"));
                    AFeyFlytrap::bTestHold = false; Next(128); return;
                }
#include "FeyMapTestChwinga.inl"

                default: Next(Step + 1); return;
                }
            }
            default:
                if (Since < 1.f) return;
                Check(AFeyLife::GroundSamples > 0 && AFeyLife::GroundBad == 0, TEXT("creature_ground"));
                if (FPlatformMisc::GetEnvironmentVariable(TEXT("CHUCK_FEY_LIFE_FROM")).IsEmpty()) { Check(AFeyLife::CigGrass >= 6, TEXT("cig_grass_planted")); Check(AFeyDelights::RingVisits == 0 || AFeyDelights::RingCigarettes > 0, TEXT("ring_gives_cigarette")); }   // (2026-11-26)
                if (AFeySpores* Sp = AFeySpores::Get(Chuck->GetWorld())) { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_SPORES_TEST puffs=%d missing=%d cig_grass=%d ring_cigs=%d"), AFeySpores::Puffs, Sp->GetMissingMaterials(), AFeyLife::CigGrass, AFeyDelights::RingCigarettes); Check(Sp->GetMissingMaterials() == 0, TEXT("spore_materials")); }   // (2026-11-25: the 11-24 beasts' rounds, the roaming redcaps' leashes)
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_LIFE_TEST failures=%d toggles=%d orchid_shots=%d orchid_hits=%d moth_touches=%d mite_bites=%d mite_kills=%d beast_notices=%d lashes=%d lash_hits=%d paces=%d"), R->LifeFails, AFeyLife::FlowerToggles, AFeyLife::OrchidShots, AFeyLife::OrchidHits, AFeyLife::MothTouches,
                    AFeyMite::Bites, AFeyMite::Kills, AFeyDisplacer::Notices, AFeyDisplacer::Lashes, AFeyDisplacer::LashHits, AFeyDisplacer::Paces);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_DELIGHTS_TEST rings=%d wisp_moves=%d koi_scatters=%d bursts=%d sign_turns=%d crow_flights=%d"), AFeyDelights::RingVisits, AFeyDelights::WispMoves, AFeyDelights::KoiScatters, AFeyDelights::Bursts, AFeyDelights::SignTurns, AFeyDelights::CrowFlights);
                Done(R->LifeFails); return;
            }
        }
        if (R->Phase == 2 && R->bCracks)
        {
            constexpr int32 States = 3;
            if (R->CrackStep < Thresholds * States)
            {
                const int32 Th = R->CrackStep / States, St = R->CrackStep % States; const FThreshold& Wy = Threshold(Th);
                if (!R->bPlaced)
                {
                    if (St == 0) Map->LoadPair(Wy.A, Wy.B); else Map->LoadNow(St == 1 ? Wy.A : Wy.B);
                    Chuck->ResetAtLocation(FeyWorld(ThresholdAtT(Th, St == 0 ? .5f : St == 2 ? .9f : .1f) + FVector(0, 0, Stand + 4.f)));
                    R->bPlaced = true; R->PhaseStart = Now; return;
                }
                if (Since < 1.5f) return;
                TArray<FLeak> Leaks;
                const int32 N = SeeThrough(W, Chuck, Th, St == 2 ? .6f : -.44f, St == 1 ? .4f : 1.44f, Leaks);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_CRACKS threshold=%d state=%s leaks=%d"), Th, St == 0 ? TEXT("both") : St == 1 ? TEXT("a_only") : TEXT("b_only"), N);
                for (int32 I = 0; I < FMath::Min(6, Leaks.Num()); ++I)
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_CRACK at=%s dir=%s dist=%.0f"), *Leaks[I * Leaks.Num() / FMath::Min(6, Leaks.Num())].At.ToCompactString(), *Leaks[I * Leaks.Num() / FMath::Min(6, Leaks.Num())].Dir.ToCompactString(), Leaks[I * Leaks.Num() / FMath::Min(6, Leaks.Num())].Dist);
                R->CrackLeaks += N;
                if (Th == 0 && R->Shown.Num() < 4) for (int32 I = 0; I < Leaks.Num() && R->Shown.Num() < 4; I += FMath::Max(1, Leaks.Num() / 2)) R->Shown.Add(Leaks[I]);
                R->bPlaced = false; ++R->CrackStep;
                if (R->CrackStep == States) R->CrackStep = Thresholds * States + 100;   // (after the first canyon: its stills, then on)
                return;
            }
            if (R->CrackStep >= Thresholds * States + 100)
            {
                // Stills along the leaks found in the first canyon (him at the ray's start, turned along it), then the rest.
                if (R->CrackShots < R->Shown.Num())
                {
                    const FLeak& Lk = R->Shown[R->CrackShots];
                    if (!R->bPlaced)
                    {
                        Map->LoadNow(Threshold(0).B);
                        Chuck->ResetAtLocation(FeyWorld(FVector(Lk.At.X, Lk.At.Y, Lk.At.Z - (Lk.At.Z > 100.f ? 120.f : 0.f) + Stand - 36.f)));
                        Chuck->SetActorRotation(FRotator(0, Lk.Dir.Rotation().Yaw, 0)); Chuck->Recenter();
                        R->bPlaced = true; R->PhaseStart = Now; return;
                    }
                    if (Since < 2.5f) return;
                    FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("FeyMap/Crack_%d.png"), R->CrackShots), false, false);
                    R->bPlaced = false; ++R->CrackShots; R->PhaseStart = Now; return;
                }
                if (Since < 1.f) return;
                R->CrackStep = States;   // the other thresholds
                R->CrackShots = 1 << 20; return;
            }
            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_CRACKS_DONE leaks=%d"), R->CrackLeaks);
            Done(R->CrackLeaks > 0 ? 1 : 0); return;
        }
        // ---- 2: each district's checkpoint, alone, with a still
        if (R->Phase == 2)
        {
            if (R->bShort && R->Check == 0) R->Check = SpotCount() + UE_ARRAY_COUNT(Shots);   // (the short walk skips them)
            if (R->Check >= SpotCount() && R->Check < SpotCount() + int32(UE_ARRAY_COUNT(Shots)))
            {
                // (2026-11-20) Stills of the art pass's places: him standing there, looking toward something.
                const FShot& Sh = Shots[R->Check - SpotCount()];
                // (2026-11-30, a developer's filter) CHUCK_FEY_SHOTS=<text>: only the stills whose names contain it.
                { static const FString Only = FPlatformMisc::GetEnvironmentVariable(TEXT("CHUCK_FEY_SHOTS")); if (!Only.IsEmpty() && !FString(Sh.Name).Contains(Only)) { ++R->Check; return; } }
                if (!R->bPlaced)
                {
                    if (!Map->IsReady(Sh.D) || Map->GetLoadedCount() != 1) Map->LoadNow(Sh.D);
                    FVector2D At = Sh.At, Look = Sh.Look;
                    if (At.X < -3.9e5f)   // (round the maze's hub, from the heart's arch)
                    {
                        FVector2D Hb; float R0m, Pm, Rm, Tm; MazeRings(Hb, R0m, Pm, Rm, Tm); const float A = MazeHeartAngle() + FMath::DegreesToRadians(Look.X);
                        At = Hb + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Look.Y; Look = Hb;
                    }
                    else if (At.X < -2.9e5f)   // (round the hag's cottage)
                    {
                        const FVector Hc = FeyHagCottage(); const float A = FMath::DegreesToRadians(Look.X);
                        At = FVector2D(Hc) + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Look.Y; Look = FVector2D(Hc);
                    }
                    else if (At.X < -1.9e5f && At.Y > -1.f)   // along the first canyon
                    {
                        const FVector P = ThresholdAtT(0, At.Y), Q = ThresholdAtT(0, At.Y + .03f * Look.X);
                        At = FVector2D(P); Look = FVector2D(P) + (FVector2D(Q) - FVector2D(P)).GetSafeNormal() * 1000.f;
                    }
                    else if (At.X < -1.9e5f)   // 4 m out from a root tunnel's mouth (Look.X its number, Look.Y 0 at its A end, 1 at B), facing it
                    {
                        const int32 Tt = int32(Look.X); const float Te = Look.Y < .5f ? -.12f : 1.12f;
                        const FVector P = ThresholdAtT(Tt, Te), M = ThresholdAtT(Tt, Look.Y < .5f ? 0.f : 1.f);
                        At = FVector2D(P + (P - M).GetSafeNormal2D() * 200.f); Look = FVector2D(M);
                    }
                    float Z = 0; GroundAt(At.X, At.Y, Z); if (IsPad(At.X, At.Y)) Z = 2.f;
                    Chuck->ResetAtLocation(FeyWorld(FVector(At.X, At.Y, Z + Stand + 4.f)));
                    const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Look.Y - At.Y, Look.X - At.X));
                    Chuck->SetActorRotation(FRotator(0, Yaw, 0)); Chuck->Recenter();
                    R->bPlaced = true; R->PhaseStart = FPlatformTime::Seconds(); return;
                }
                if (Since < 3.5f) return;
                // (2026-11-29, a developer's tool for the dense woods' popping, not used by Verify-Package) CHUCK_FEY_PAN=1: at each
                // dense-wood still he turns 3 degrees at a time and a frame is taken at each, to see what vanishes between frames.
                if (IsDenseWood(Sh.D) && !FPlatformMisc::GetEnvironmentVariable(TEXT("CHUCK_FEY_PAN")).IsEmpty() && R->CrackShots < 40)
                {
                    if (R->CrackShots > 0 && Since < 3.5f + .25f * R->CrackShots) return;
                    FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("FeyMap/Pan_%s_%02d.png"), Sh.Name, R->CrackShots), false, false);
                    Chuck->SetActorRotation(Chuck->GetActorRotation() + FRotator(0, 3.f, 0)); Chuck->Recenter();
                    ++R->CrackShots; return;
                }
                R->CrackShots = 0;
                R->bPlaced = false;
                FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("FeyMap/Art_%s.png"), Sh.Name), false, false);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MAP_SHOT name=%s"), Sh.Name);
                ++R->Check; R->PhaseStart = Now; return;
            }
            if (R->bStillsOnly && R->Check < SpotCount()) { R->Check = SpotCount(); return; }
            if (R->Check >= SpotCount())
            {
                int32 Fails = R->Stuck + R->Void + R->CheckFails + (Map ? (Map->GetMaxLoaded() > 2) + (Map->GetMissing() > 0) + Map->GetLateCount() : 1);
                FString Line;
                for (int32 D = 0; D < Districts; ++D)
                {
                    const FStat& S = R->Fey[D]; if (!S.Frames) continue;
                    Line += FString::Printf(TEXT(" %s=%.2fms/gpu%.2fms/%.0fmb"), District(D).Name, S.Ms / S.Frames, S.Gpu / S.Frames, S.MemMb);
                }
                int32 MusicBad = 0;
                for (int32 D = 0; D < Districts; ++D)
                {
                    if (!R->MusicFrames[D]) continue;
                    const float N = R->MusicFrames[D], Wrong = R->MusicWrong[D] / N;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MUSIC_AUDIT district=%s zone=%d frames=%d wrong=%.2f main=%.3f dark=%.3f open=%.3f maze=%.3f alt=%.3f dense=%.3f dense_main=%.3f"), District(D).Name, District(D).Music, R->MusicFrames[D], Wrong,
                        R->MusicLoud[D][0] / N, R->MusicLoud[D][1] / N, R->MusicLoud[D][2] / N, R->MusicLoud[D][3] / N, R->MusicLoud[D][4] / N, R->MusicLoud[D][5] / N, R->MusicLoud[D][6] / N);
                    MusicBad += Wrong > .1f;
                }
                Fails += MusicBad;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MUSIC_AUDIT_DONE wrong_districts=%d"), MusicBad);
                const float ChultMs = R->Chult.Ms / FMath::Max(1, R->Chult.Frames), ChultGpu = R->Chult.Gpu / FMath::Max(1, R->Chult.Frames);
                int32 Slower = 0; for (int32 D = 0; D < Districts; ++D) if (R->Fey[D].Frames && (R->Fey[D].Ms / R->Fey[D].Frames > ChultMs + .5 || R->Fey[D].Gpu / R->Fey[D].Frames > ChultGpu + .5)) ++Slower;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MAP_DISTRICTS chult=%.2fms/gpu%.2fms/%.0fmb%s thresholds=%.2fms worst_threshold_ms=%.1f slower_than_chult=%d"),
                    ChultMs, ChultGpu, R->ChultMem, *Line, R->Cross.Ms / FMath::Max(1, R->Cross.Frames), R->Cross.Worst, Slower);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MAP_TEST failures=%d stuck=%d void=%d late=%d max_loaded=%d checkpoints_failed=%d missing=%d short=%d drowned=%d maze_way_m=%.0f"),
                    Failures + Fails, R->Stuck, R->Void, Map ? Map->GetLateCount() : -1, Map ? Map->GetMaxLoaded() : -1, R->CheckFails, Map ? Map->GetMissing() : -1, R->bShort, Map ? Map->GetDrowned() : -1, MazeWay() / 100.f);
                Done(Failures + Fails); return;
            }
            const int32 Sp = R->Check, D = Spot(Sp).D;   // (2026-11-21: every spot, the districts' own first)
            if (!R->bPlaced)
            {
                Map->LoadNow(D);
                Chuck->ResetAtLocation(FeySpotWorld(Sp)); Chuck->SetActorRotation(FRotator(0, SpotYaw(Sp), 0)); Chuck->Recenter();
                R->bPlaced = true; R->PhaseStart = FPlatformTime::Seconds();
                return;
            }
            if (Since < 4.f) return;
            R->bPlaced = false;
            const bool bOk = Chuck->GetCharacterMovement()->IsMovingOnGround() && FVector::Dist(Chuck->GetActorLocation(), FeySpotWorld(Sp)) < 80.f && Map->IsReady(D) && Map->GetLoadedCount() == 1;
            R->CheckFails += !bOk;
            FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("FeyMap/%d_%s.png"), Sp, Spot(Sp).Point), false, false);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MAP_CHECKPOINT name=%s ok=%d loaded=%d mem_mb=%.0f"), Spot(Sp).Point, bOk, Map->GetLoadedCount(), MemMb());
            ++R->Check; R->PhaseStart = Now;
        }
    }, .02f, true);
}
