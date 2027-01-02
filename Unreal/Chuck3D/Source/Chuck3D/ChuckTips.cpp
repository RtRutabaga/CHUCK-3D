#include "ChuckTips.h"
#include "ChuckCharacter.h"
#include "ChuckClimbable.h"
#include "ChuckSettings.h"
#include "CabinAwakening.h"
#include "CabinSetting.h"
#include "ChultBridge.h"
#include "ChultCanopy.h"
#include "ChultLanding.h"
#include "ChultTempleInterior.h"
#include "ChultUpriver.h"
#include "CitySetting.h"
#include "DesertBlast.h"
#include "DesertSetting.h"
#include "DockGameMode.h"
#include "DockPantry.h"
#include "DockQuarter.h"
#include "DockSewer.h"
#include "FeyLife.h"
#include "FeyMap.h"
#include "FeyTowerInside.h"
#include "FeywildSetting.h"
#include "PhlegethosSetting.h"
#include "SewerLife.h"
#include "SewerSlide.h"
#include "ShipEnding.h"
#include "ShipEscape.h"
#include "ShipSetting.h"
#include "ShipStorm.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
    struct FTipCtx { UWorld* World = nullptr; const AChuckCharacter* C = nullptr; FVector P = FVector::ZeroVector; FString Gait; };
    using FTipWhen = bool (*)(const FTipCtx&);
    struct FTip
    {
        int32 Level;            // 1 Essential (and Full), 2 Full only
        const TCHAR* At;        // a checkpoint's key, or null: anywhere, by When alone
        float R;                // how far round it
        const TCHAR* Text;
        FTipWhen When = nullptr;
        float Quiet = 1.5f;     // at least this long since the last hint
    };

    // ------------------------------------------------------------------ where a checkpoint is, if he is in its region
    bool TipRegion(const TCHAR* Key, const FVector& P)
    {
        const FString K(Key);
        if (K.StartsWith(TEXT("Fey"))) return InFeywild(P) || InFeyMap(P);
        if (K.StartsWith(TEXT("Desert"))) return InDesert(P);
        if (K.StartsWith(TEXT("City"))) return InCity(P) || InCityDay(P) || InCitySewer(P);
        if (K.StartsWith(TEXT("Phleg"))) return InPhlegethos(P);
        if (K.StartsWith(TEXT("Ship"))) return InShip(P);
        if (K.StartsWith(TEXT("Temple"))) return InChultTempleInterior(P, 300.f);
        return true;
    }
    bool TipPlace(const TCHAR* Key, FVector& Out)
    {
        static TMap<FString, FVector> Found;
        const FString K(Key); if (const FVector* F = Found.Find(K)) { Out = *F; return true; }
        bool bOk = false;
        if (K.StartsWith(TEXT("Fey"))) { const int32 I = FeyMap::SpotOf(K); if (I >= 0) { Out = FeySpotWorld(I); bOk = true; } }
        else if (K.StartsWith(TEXT("Desert"))) { const int32 I = DesertSpotOf(K); if (I >= 0) { Out = DesertSpotWorld(I); bOk = true; } }
        else if (K.StartsWith(TEXT("City"))) { const int32 I = CitySpotOf(K); if (I >= 0) { Out = CitySpotWorld(I); bOk = true; } }
        else if (K.StartsWith(TEXT("Phleg"))) { for (int32 I = 0; I < PhlegSpawns; ++I) if (K == FString(TEXT("Phleg")) + PhlegethosStretchName(I)) { Out = PhlegethosSpawn(EPhlegSpawn(I)); bOk = true; } }
        else if (K.StartsWith(TEXT("Ship"))) { static const TCHAR* const N[ShipSpawns] = {TEXT("ShipArrival"), TEXT("ShipHold"), TEXT("ShipQuarters"), TEXT("ShipGalley"), TEXT("ShipCabin"), TEXT("ShipDeck")}; for (int32 I = 0; I < ShipSpawns; ++I) if (K == N[I]) { Out = ShipSpawn(EShipSpawn(I)); bOk = true; } }
        else if (K.StartsWith(TEXT("Temple")))
        {
            static const TCHAR* const N[TempleInteriorSpawnCount] = {TEXT("Well"), TEXT("Hall"), TEXT("Spikes"), TEXT("Piers"), TEXT("Darts"), TEXT("Snakes"), TEXT("Climb"), TEXT("Pits"), TEXT("Axes"), TEXT("Fire"), TEXT("Saws"), TEXT("Gauntlet"),
                TEXT("Wind1"), TEXT("Wind2"), TEXT("Wind3"), TEXT("Wind4"), TEXT("Wind5"), TEXT("Wind6"), TEXT("Wind7"), TEXT("Sanctum"), TEXT("Rubble")};
            for (int32 I = 0; I < TempleInteriorSpawnCount; ++I) if (K == FString(TEXT("Temple")) + N[I]) { Out = ChultTempleInteriorSpawn(ETempleInteriorSpawn(I)); bOk = true; }
        }
        else if (K == TEXT("Landing")) { Out = AChultLanding::Entrance(); bOk = true; }
        else if (K == TEXT("Canopy")) { Out = ChultCanopyRespawn(); bOk = true; }
        else if (K == TEXT("Bridge")) { Out = ChultBridgeSpawn(false); bOk = true; }
        else if (K == TEXT("FarBank")) { Out = ChultUpriverSpawn(EChultUpriverSpawn::FarBank); bOk = true; }
        else if (K == TEXT("Giants")) { Out = ChultUpriverSpawn(EChultUpriverSpawn::Giants); bOk = true; }
        else if (K == TEXT("DeepJungle")) { Out = ChultUpriverSpawn(EChultUpriverSpawn::DeepJungle); bOk = true; }
        else if (K == TEXT("GreatStair")) { Out = ChultUpriverSpawn(EChultUpriverSpawn::Temple); bOk = true; }
        if (bOk) Found.Add(K, Out);
        return bOk;
    }
    bool TipHere(const FTip& T, const FVector& P)
    {
        FVector At; if (!T.At) return true;
        return TipRegion(T.At, P) && TipPlace(T.At, At) && FVector::Dist2D(P, At) < T.R && FMath::Abs(P.Z - At.Z) < FMath::Clamp(T.R, 300.f, 900.f);
    }

    // ------------------------------------------------------------------ what else may call for one
    bool OnDocks(const FTipCtx& X) { return X.P.Z > -150.f && FMath::Abs(X.P.X) < 2600.f && X.P.Y > -2500.f && X.P.Y < 5200.f && FMath::Abs(X.P.Z) < 1500.f && !IsWithinDockSewer(X.P); }
    bool Morning(const FTipCtx& X) { return OnDocks(X) && !HasExitedDockSewer() && !ADesertBlast::IsReturn(X.World); }
    bool Evening(const FTipCtx& X) { return OnDocks(X) && HasExitedDockSewer() && !ADesertBlast::IsReturn(X.World); }
    bool InWind(const FTipCtx& X)
    {
        const FChuckWindColumn* W = GetChuckWindColumn();
        return W && FVector::Dist2D(X.P, W->Base) < W->Radius + 450.f && X.P.Z > W->BottomZ - 150.f && X.P.Z < W->TopZ;
    }
    bool BudNear(const FTipCtx& X)
    {
        if (!InFeyMap(X.P)) return false;
        for (TActorIterator<AFeyLife> It(X.World); It; ++It) for (const FFeyFlower& F : It->GetFlowers())
            if (!F.bHidden && F.Want < .5f && F.Open < .5f && FVector::Dist(FeyLocal(X.P), F.Pos) < 480.f) return true;
        return false;
    }
    AShipEnding::EStep OrdersAboard(const FTipCtx& X) { const AShipEnding* E = InShip(X.P) ? AShipEnding::Get(X.World) : nullptr; return E ? E->GetStep() : AShipEnding::EStep::Waiting; }
    bool GateAboard(const FTipCtx& X, ShipGate::EStep S) { return InShip(X.P) && !ShipGate::IsOpen() && !ShipGate::Done(S); }
    const ACabinAwakening* Woken(const FTipCtx& X) { return InCabin(X.P) ? ACabinAwakening::Get(X.World) : nullptr; }

    // (in order: the first that fits is shown; the needful before the helpful, a move before a place)
    const TArray<FTip>& Tips()
    {
        static const TArray<FTip> All = {
            // ======== Essential: what would otherwise stop him
            {1, nullptr, 0, TEXT("In the wind, hold Space to rise and hold C to sink.\nTo fly out, keep rising and steer out of its side with W, A, S, D."), &InWind},
            {1, TEXT("Bridge"), 900, TEXT("Jump up to grab a plank. Press Space to swing to the next one.\nFor a wide gap, build up your swing first: S as Chuck swings back, W as he swings forward, then Space."), nullptr},
            {1, nullptr, 0, TEXT("Press Space to swing to the next hold; W, A, S, D choose which.\nTo cross a wide gap, swing back (S) and forward (W) first. C lets go."), [](const FTipCtx& X) { return X.Gait == TEXT("Swing") && !OnDocks(X); }},
            {1, TEXT("Giants"), 2600, TEXT("Pick up the golden cigarettes at the foot of the giant tree, then climb its trunk.\nWhile he glows gold, Chuck can climb on and on without tiring."), nullptr},
            {1, nullptr, 0, TEXT("While the gold lasts, Chuck never tires: he can climb any height, and a sprinting jump carries much farther."), [](const FTipCtx& X) { return X.C->IsStaminaLocked(); }},
            {1, TEXT("TemplePits"), 700, TEXT("The gap is too wide for one wall run. Run along the wall, then press Space to kick across to the other wall, and run on along that one."), nullptr},
            {1, TEXT("TempleSaws"), 900, TEXT("Press C to roll under the blades while they are down."), nullptr},
            {1, TEXT("PhlegLakeSlabs"), 700, TEXT("Run along one wall, then press Space to kick across to the other and keep running."), nullptr},
            {1, TEXT("FeyDeepwoodNorth"), 1500, TEXT("Hands in the water drag down anyone who wades. Find a floating jellyfish, jump up to hold on to it, and steer it across. Keep clear of the hands."), nullptr},
            {1, nullptr, 0, TEXT("W, A, S, D steer the jellyfish. C lets go."), [](const FTipCtx& X) { return X.C->IsJellyHanging(); }},
            {1, nullptr, 0, TEXT("Scratch the big closed bud: it opens, and so does the way it guards."), &BudNear},
            {1, TEXT("DesertE3Rift"), 2600, TEXT("Ride a sand creature up and down the two steep dunes to gain speed.\nHold Space going down, let go at the top. Then jump off the ramp at the end."), nullptr},
            {1, nullptr, 0, TEXT("W, A, S, D steer, Left Shift goes faster. Hold Space to crouch; let go to jump.\nF steps off."), [](const FTipCtx& X) { return X.Gait == TEXT("Skate"); }},

            // ======== Full: his moves, as he first needs them
            {2, nullptr, 0, TEXT("Press Space to pull up, C to let go.\nA and D move along the edge."), [](const FTipCtx& X) { return X.C->IsHanging(); }},
            {2, nullptr, 0, TEXT("W climbs up, S climbs down."), [](const FTipCtx& X) { return X.C->IsOnLadder(); }},
            {2, nullptr, 0, TEXT("Chuck crawls by himself where the way is low. Keep going."), [](const FTipCtx& X) { return X.C->IsCrawling(); }},
            {2, nullptr, 0, TEXT("Left Shift makes your mount bound along. Space leaps.\nF or C slides off."), [](const FTipCtx& X) { return X.Gait == TEXT("Ride"); }},
            {2, nullptr, 0, TEXT("W, A, S, D ride the tricycle, Left Shift pedals faster.\nF or C gets off."), [](const FTipCtx& X) { return X.Gait == TEXT("Trike"); }},
            {2, nullptr, 0, TEXT("You can ride this. Press F, or jump onto it."), [](const FTipCtx& X) { return X.C->GetMountPrompt() || X.C->GetTrikePrompt() || X.C->GetSkatePrompt(); }},
            {2, nullptr, 0, TEXT("The ring at the top right is Chuck's stamina.\nIt must be full again before he can sprint."), [](const FTipCtx& X) { return X.C->IsSprinting(); }},
            {2, nullptr, 0, TEXT("The burning cigarette at the top left is how much more Chuck can take.\nPick up cigarettes to restore it. Jars, sacks and tufts of grass hide them: scratch them open."), [](const FTipCtx& X) { return X.C->GetSanity() <= 3 && X.C->GetSanity() > 0; }},

            // ---- the docks
            {2, nullptr, 0, TEXT("Press F to talk to people who have something to say."), [](const FTipCtx& X) { return X.C->GetTalkPrompt() != nullptr; }},
            {2, nullptr, 0, TEXT("The way on is underground. Go to the far end of the street, away from the long pier:\nan open grate in the ground beside the closed gate drops into the sewer."), &Morning, 25.f},
            {2, nullptr, 0, TEXT("The tavern is open now. Go in, and down to its cellar."), &Evening, 6.f},
            {2, nullptr, 0, TEXT("There is a sky in the cellar floor. Jump in."), [](const FTipCtx& X) { return IsWithinDockPantry(X.P) && HasExitedDockSewer(); }, 6.f},
            {2, nullptr, 0, TEXT("You are home, and the gate to the rest of the town stands open.\nGo through it. Someone is waiting in an alley off the street beyond."), [](const FTipCtx& X) { return X.P.Z > -150.f && ADesertBlast::IsReturn(X.World); }, 6.f},

            // ---- the jungle
            {2, TEXT("Landing"), 1500, TEXT("Follow the trodden ground through the trees.\nThe mossy ruins lead up into the branches, the safest way through."), nullptr},
            {2, TEXT("Canopy"), 1200, TEXT("Climb the ruins: jump from wall to wall up the narrow stairwell, then cross to the first tree and swing from branch to branch."), nullptr},
            {2, TEXT("FarBank"), 2000, TEXT("Big hunting lizards live here. They cannot climb: get up high if they chase you.\nFollow the river upstream."), nullptr},
            {2, TEXT("DeepJungle"), 2000, TEXT("Keep to the old road through the thick of the jungle."), nullptr},
            {2, TEXT("GreatStair"), 3000, TEXT("Climb the long stair to the dark doorway at the top."), nullptr},
            // ---- under it
            {2, TEXT("TempleWell"), 1200, TEXT("Follow the stairs down round the walls. Keep away from the open side: there is no rail."), nullptr},
            {2, TEXT("TempleHall"), 2600, TEXT("It is safe here. The way on is at the far end of the hall."), nullptr},
            {2, TEXT("TempleSpikes"), 900, TEXT("Watch the spikes. Run across each row as it draws back, and wait in the gaps between."), nullptr},
            {2, TEXT("TemplePiers"), 1700, TEXT("Jump to the first hanging ring and swing across the gap, ring to ring."), nullptr},
            {2, TEXT("TempleDarts"), 800, TEXT("The cracked floor falls away: run across it without stopping.\nFarther on, listen for the click before each dart, and roll (C) through."), nullptr},
            {2, TEXT("TempleSnakes"), 900, TEXT("One scratch is enough for a snake. Take them one at a time."), nullptr},
            {2, TEXT("TempleClimb"), 700, TEXT("Climb the heap of fallen blocks, then jump from wall to wall up the narrow shaft."), nullptr},
            {2, TEXT("TempleAxes"), 900, TEXT("Go just after an axe has swung past. Keep up a steady run and the next ones will let you by."), nullptr},
            {2, TEXT("TempleFire"), 900, TEXT("A stone mouth glows and hisses before it breathes fire.\nRun past when it goes dark, on the side away from it."), nullptr},
            {2, TEXT("TempleGauntlet"), 900, TEXT("Everything you have met, one after another: wall run, axes, blades, fire, and a last wide gap to kick across."), nullptr},
            {2, TEXT("TempleWind1"), 900, TEXT("Cross the pits with wall runs, kicking from one wall to the other.\nWatch the wind: it pushes."), nullptr},
            {2, TEXT("TempleSanctum"), 2600, TEXT("This is not a fight for a rat. Keep behind the pillars, out of the beams, and stay near the people who are fighting."), nullptr},
            {2, TEXT("TempleRubble"), 2600, TEXT("There is a way out: a low gap in the fallen stone under the broken stair on the other side of the hall.\nChuck is small enough to crawl in."), nullptr},

            // ---- the ship
            {2, nullptr, 0, TEXT("Follow the gold light: climb the rope net to the platform on the mast, then swing out along the long beam to the flapping sail. Press F there to tie it. Then do the other side."), [](const FTipCtx& X) { return OrdersAboard(X) == AShipEnding::EStep::Reef; }},
            {2, nullptr, 0, TEXT("Take the golden cigarette on this mast's platform, then sprint off its front edge and jump to the other mast."), [](const FTipCtx& X) { return OrdersAboard(X) == AShipEnding::EStep::Leap; }},
            {2, nullptr, 0, TEXT("Climb the ropes above this platform, up to the gold light."), [](const FTipCtx& X) { return OrdersAboard(X) == AShipEnding::EStep::ForeClimb; }},
            {2, TEXT("ShipHold"), 1200, TEXT("The rats down here bite. Outrun them, or scratch back.\nThe way up is by the steps."), nullptr},
            {2, nullptr, 0, TEXT("Meet everyone aboard. Each of them has something to say: look for F by them."), [](const FTipCtx& X) { return InShip(X.P) && !ShipGate::IsOpen(); }, 12.f},
            {2, nullptr, 0, TEXT("There is a chest in the big cabin at the back of the ship. Scratch it open."), [](const FTipCtx& X) { return GateAboard(X, ShipGate::EStep::Chest); }, 45.f},
            {2, nullptr, 0, TEXT("A man is tied to the mast up on deck. Hear what he has to say."), [](const FTipCtx& X) { return GateAboard(X, ShipGate::EStep::Jeffries); }, 45.f},
            {2, nullptr, 0, TEXT("Someone aboard is playing a squeezebox. Talk to him."), [](const FTipCtx& X) { return GateAboard(X, ShipGate::EStep::Concertina); }, 45.f},
            {2, nullptr, 0, TEXT("One of the pirates is dancing. Talk to him."), [](const FTipCtx& X) { return GateAboard(X, ShipGate::EStep::Dancer); }, 45.f},
            {2, nullptr, 0, TEXT("One of the pirates is cheering the others on. Talk to him."), [](const FTipCtx& X) { return GateAboard(X, ShipGate::EStep::Cheering); }, 45.f},
            {2, nullptr, 0, TEXT("One of the pirates is sitting down. Talk to him too."), [](const FTipCtx& X) { return GateAboard(X, ShipGate::EStep::Seated); }, 45.f},
            {2, nullptr, 0, TEXT("The cook below deck has not seen you yet. Show yourself in the kitchen, and be ready to run."), [](const FTipCtx& X) { return GateAboard(X, ShipGate::EStep::Chef); }, 45.f},

            // ---- the fire country
            {2, TEXT("PhlegPlain"), 2500, TEXT("Follow the worn path toward the dark fortress on the hill.\nThe glowing ground is deadly."), nullptr},
            {2, TEXT("PhlegRoad"), 900, TEXT("Jump the breaks in the ridge at a run. Keep to its middle."), nullptr},
            {2, TEXT("PhlegRoadLong"), 600, TEXT("This break is wide. Sprint (Left Ctrl) straight at it and press Space at the edge."), nullptr},
            {2, TEXT("PhlegLake"), 900, TEXT("Hop from stone to stone. The cracked ones sink soon after Chuck lands: do not stop on them."), nullptr},
            {2, TEXT("PhlegGorge"), 700, TEXT("The ledge is broken. Run beside the wall and press Space to wall run past the gap."), nullptr},
            {2, TEXT("PhlegGorgeChains"), 700, TEXT("Jump to the first hanging ring and swing from ring to ring across the fire."), nullptr},
            {2, TEXT("PhlegAscent"), 900, TEXT("Dodge the flying skulls on the way up the slope: roll (C) as they come."), nullptr},
            {2, TEXT("PhlegAscentSteps"), 700, TEXT("These steps crumble a moment after Chuck lands. Keep running."), nullptr},
            {2, TEXT("PhlegAscentChimney"), 700, TEXT("Jump from wall to wall up the narrow gap. At the top, sprint and jump the last break."), nullptr},
            {2, TEXT("PhlegFortress"), 1200, TEXT("Walk on between the statues, up to the gate."), nullptr},
            {2, TEXT("PhlegForecourt"), 1800, TEXT("Chuck cannot hurt the giant. Keep away from it, dodge its blows with C, and hold out while the others fight."), nullptr},

            // ---- the enchanted country
            {2, TEXT("FeyArrival"), 1800, TEXT("Follow the road away from the river. Scratch the plants: some of them answer."), nullptr},
            {2, TEXT("FeyOrchard"), 2200, TEXT("Keep to the road. The signposts show the way on."), nullptr},
            {2, TEXT("FeyCrossroads"), 2600, TEXT("The way on is the tunnel of roots into the dark trees.\nYou can ride the giant hares on the open roads: jump onto one."), nullptr},
            {2, TEXT("FeyMere"), 2600, TEXT("The lake is a side trip, for whoever likes to look around. Cross on the lily pads."), nullptr},
            {2, TEXT("FeyDenseWood1"), 1800, TEXT("Follow the one path. Jump up to the roots that arch over it and swing across the broken ground."), nullptr},
            {2, TEXT("FeyDeepwood"), 2600, TEXT("Floating jellyfish drift among the trees. Stand under one and jump to hang on: they fly over anything that would trip you. Follow the road to the black water."), nullptr},
            {2, TEXT("FeyRedcap"), 1500, TEXT("The little fighters in red caps hunt in a pack. Run rather than fight."), nullptr},
            {2, TEXT("FeyDenseWood2"), 1800, TEXT("Something big and mossy sleeps along this path. Do not fight it: run past."), nullptr},
            {2, TEXT("FeyHighmeadow"), 2600, TEXT("A great black cat hunts this meadow. A giant hare can outrun it.\nThe way on is uphill, toward the tower in the sky."), nullptr},
            {2, TEXT("FeyFord"), 1200, TEXT("Cross the river at the stones, where it is shallow."), nullptr},
            {2, TEXT("FeyOverlook"), 1500, TEXT("That tower is where you are going. A stair of cloud climbs to it from the middle of the maze below."), nullptr},
            {2, TEXT("FeyMaze"), 1500, TEXT("Look at the white statues: the smiling ones stand on the right way, the frowning ones at dead ends.\nIf you stay lost, big closed buds appear. Scratch one to open a way through."), nullptr},
            {2, TEXT("FeyMazeMiddle"), 1200, TEXT("Halfway. Keep following the smiling statues."), nullptr},
            {2, TEXT("FeyMazeHeart"), 1600, TEXT("Walk onto the first steps of the stair of cloud."), nullptr},
            {2, TEXT("FeyTowerPlatform"), 2200, TEXT("Go in through the great doorway of the tower."), nullptr},
            {2, TEXT("FeyTowerHall"), 2200, TEXT("Step into the whirling wind in the middle of the hall and hold Space to ride it up."), nullptr},
            {2, TEXT("FeyTowerStudy"), 2200, TEXT("The giant takes no notice of a rat on his floor. Ride the wind up past his table, steer out of it toward the table while still rising, and land on top: then he will see you."),
                [](const FTipCtx& X) { return !X.C->IsInCityThrow(); }},
            {2, TEXT("FeyTowerAerie"), 2200, TEXT("The winged beasts up here only want to be left alone. Go back down the wind to the giant's table: that is the way on."), nullptr},

            // ---- the rainy city
            {2, TEXT("CityArrival"), 2500, TEXT("The way on is at the other end of the city: along the street, past the shops, across the wide road, and down an open hatch in the builders' yard."), nullptr},
            {2, TEXT("CityAlleys"), 1500, TEXT("The fire escapes lead up to the roofs, and the roofs lead across."), nullptr},
            {2, TEXT("CityShops"), 2000, TEXT("Cloth awnings bounce Chuck up. Hold Space as he lands on one to go higher."), nullptr},
            {2, TEXT("CityHighway"), 2000, TEXT("Cross a few lanes at a time. Wait on the strips between them for a gap in the traffic."), nullptr},
            {2, TEXT("CitySewerWorks"), 1800, TEXT("Drop through the open hatch in the pit."), nullptr},
            {2, TEXT("CitySewerCanal"), 1500, TEXT("Keep to the walkways and bridges. The water sweeps Chuck away."), nullptr},
            {2, TEXT("CitySewerToxic"), 1400, TEXT("Keep out of the green sludge: it slows Chuck and harms him."), nullptr},
            {2, TEXT("CitySewerJumps"), 1400, TEXT("Jump from pillar to pillar at a run, round to the exit on the far side."), nullptr},
            {2, TEXT("CitySewerReach"), 1800, TEXT("The alligator is fast in the sludge and slow on the walkways. Run along the walkway and across the broken bridge, to the door on the other side."), nullptr},
            {2, TEXT("CitySewerDrainPits"), 700, TEXT("Wall run over the missing floor. Where the gap is long, kick across to the other wall halfway."), nullptr},
            {2, TEXT("CitySewerDrainSteam"), 900, TEXT("Each pipe hisses before it blows. Run past just after."), nullptr},
            {2, TEXT("CitySewerDrainCatwalk"), 900, TEXT("Wait for the swinging bucket to pass, then run."), nullptr},
            {2, TEXT("CitySewerDrainGates"), 800, TEXT("Roll (C) under the gate as it comes down, or run through while it is up."), nullptr},
            {2, TEXT("CitySewerDrainChimney"), 700, TEXT("Jump from wall to wall up to the light."), nullptr},
            {2, TEXT("CityDayAvenue"), 2500, TEXT("There are two ways on. On one side of this avenue a ramp goes up to the broken raised road.\nOn the other, the street under the stone arch leads to the plaza and the building site."), nullptr},
            {2, TEXT("CityDayPlaza"), 2000, TEXT("The way on is through the lane of scaffolds beside the plaza.\nMen with nets and police will chase Chuck: run, and roll (C) away from them."), nullptr},
            {2, TEXT("CityDayQuarter"), 1500, TEXT("Climb the scaffolds to the roofs, and follow the planks across."), nullptr},
            {2, TEXT("CityDaySite"), 1600, TEXT("Climb the crane. At the end of its arm, pick up the golden cigarette, sprint and jump across to the other side."), nullptr},
            {2, TEXT("CityDayOverpass"), 1200, TEXT("This way leads to a fine view and no farther. The way on is the other end of the broken road."), nullptr},
            {2, TEXT("CityDayOverpassEast"), 900, TEXT("Cracked slabs fall when Chuck steps on them. Keep running, and jump the gaps."), nullptr},
            {2, TEXT("CityDaySagged"), 900, TEXT("Wall run along the tall fence beside the hole."), nullptr},
            {2, TEXT("CityDayCorridor"), 700, TEXT("Wall run along one train, kick across to the other (Space), then kick back again."), nullptr},
            {2, TEXT("CityDayCatenary"), 800, TEXT("Jump up to the first arm hanging from the wire and swing across, arm to arm."), nullptr},
            {2, TEXT("CityDayFallenTower"), 900, TEXT("Climb over the fallen tower and down the rubble to the street."), nullptr},
            {2, TEXT("CityDayCollided"), 2600, TEXT("Keep clear of the hunting lizards, or ride the tricycle through them.\nThe way on is at the torn end of the street: walk into the hollow at the foot of the big tree."), nullptr},

            // ---- the cabin
            {2, nullptr, 0, TEXT("Walk up the trail to the cabin and go inside.\nFour strange guests are sitting there. Hear each of them out (F)."), [](const FTipCtx& X) { const ACabinAwakening* A = Woken(X); return InCabin(X.P) && (!A || A->GetState() == ACabinAwakening::EState::Idle); }, 5.f},
            {2, nullptr, 0, TEXT("You have heard all four. Go outside, and come back in by the front door."), [](const FTipCtx& X) { const ACabinAwakening* A = Woken(X); return A && A->GetState() == ACabinAwakening::EState::Armed; }, 5.f},
            {2, nullptr, 0, TEXT("The floor is falling away in a wave. Keep ahead of it: jump from piece to piece round the ring."), [](const FTipCtx& X) { const ACabinAwakening* A = Woken(X); return A && A->IsDreaming() && A->GetSongTime() > ACabinAwakening::GapAt - 8.f && !A->IsShowOnly(); }},
            {2, nullptr, 0, TEXT("A way out has opened over the map on the counter.\nClimb up by a stool and walk into it when you are ready."), [](const FTipCtx& X) { const ACabinAwakening* A = Woken(X); return A && A->IsPortalOpen(); }, 5.f},

            // ---- the desert
            {2, TEXT("DesertArrival"), 2200, TEXT("The flat creatures lying in the sand can be ridden. Jump onto one.\nThe way on is a narrow canyon on the far side of this open desert, away from the sun."), nullptr},
            {2, TEXT("DesertHub"), 1800, TEXT("The way on is the narrow canyon in the rocks, away from the sun."), nullptr},
            {2, TEXT("DesertNorth"), 2500, TEXT("These tents belong to fighters who are quicker than they look. There are sacks to scratch if you dare. The way on is elsewhere."), nullptr},
            {2, TEXT("DesertWest"), 2500, TEXT("A safe place to rest. The tufts by the water hide cigarettes: scratch them."), nullptr},
            {2, TEXT("DesertSouth"), 2500, TEXT("Skeletons guard these ruins, and a chest. Scratch the chest open."), nullptr},
            {2, TEXT("DesertE1"), 1500, TEXT("Cross on the piece of rainy street. Jump the crack in it."), nullptr},
            {2, TEXT("DesertE2"), 2000, TEXT("Cross the gaps on the fallen trunks and hanging vines. Watch for snakes."), nullptr},
            {2, TEXT("DesertE3"), 2000, TEXT("The little fighters in red caps hunt in a pack: outrun them.\nFollow the sand beside the green land to the great canyon."), nullptr},
            {2, TEXT("DesertE4"), 1600, TEXT("Hop across the fire on the stone columns, then wall run along the cliff.\nAfter that, hang from the pale ledge and move along it past the falling fire."), nullptr},
            {2, TEXT("DesertE5"), 1800, TEXT("The armoured guards cannot be hurt: run. Climb the long banner on the wall, or the stone stair across the yard, up to the walkway."), nullptr},
            {2, TEXT("DesertE5Wall"), 1200, TEXT("Walk across on the ship's fallen mast."), nullptr},
            {2, TEXT("DesertE5Deck"), 1000, TEXT("Climb down the torn sail at the far end of the wreck."), nullptr},
            {2, TEXT("DesertE6"), 1800, TEXT("Climb the frozen waterfall for the quick way, past a dragon.\nOr ride round by the right, where the sand runs beside the snow: longer, but safe."), nullptr},
            {2, TEXT("DesertE6Ice"), 1400, TEXT("The dragon cannot be hurt. When a line lights up in the ice, get out of it, or hide behind a ridge of ice. Then run to the next ridge."), nullptr},
            {2, TEXT("DesertE7"), 1800, TEXT("Hop across on the floating hedges, then wall run along the brick wall over the next gap."), nullptr},
            {2, TEXT("DesertE7Ship"), 1400, TEXT("Climb the rope net to the top of the mast and swing across on the vines.\nThen drop onto the cloth awning holding Space, to bounce onto the roof."), nullptr},
            {2, TEXT("DesertE8"), 1600, TEXT("Follow the narrow path out to the islands. The light ahead is where you are going."), nullptr},
            {2, TEXT("DesertE8Jungle"), 1300, TEXT("The floating pieces drift to and fro. Wait for the next one to come close, then jump."), nullptr},
            {2, TEXT("DesertE8Temple"), 1000, TEXT("Ride the wind to its top, then steer out toward the broken tower while still rising."), nullptr},
            {2, TEXT("DesertE8Castle"), 1400, TEXT("Follow the wall to the golden cigarette. Pick it up, then sprint and jump to the island of ice.\nWithout it, the jump is too far."), nullptr},
            {2, TEXT("DesertE8Ice"), 1400, TEXT("Three more floating pieces, then the last shore. Time your jumps."), nullptr},
            {2, TEXT("DesertTrio"), 3200, TEXT("Keep out of the charging fighters' way. Where the ground glows, fire is coming: move.\nHold out until the three have done their work."), nullptr},
        };
        return All;
    }
    bool TipFits(const FTip& T, const FTipCtx& X) { return TipHere(T, X.P) && (!T.When || T.When(X)); }
    float TipSeconds(const TCHAR* Text) { return FMath::Clamp(4.5f + .055f * FCString::Strlen(Text), 7.f, 15.f); }
}

int32 FChuckTips::Num() { return Tips().Num(); }
const TCHAR* FChuckTips::Text(int32 I) { return Tips()[I].Text; }
int32 FChuckTips::LevelOf(int32 I) { return Tips()[I].Level; }

FString FChuckTips::Update(UWorld* World, AChuckCharacter* Chuck, int32 Level, float Time)
{
    if (!World || !Chuck) return FString();
    const TArray<FTip>& All = Tips(); if (Shown.Num() != All.Num()) Shown.SetNum(All.Num());
    const bool bLost = Chuck->IsAstral(); if (bLost && !bWasLost) ++Deaths; bWasLost = bLost;
    // (no help in a scene, while he is held or thrown, nor while he re-forms)
    const bool bScene = Chuck->IsInFallCutscene() || Chuck->IsInFeyRiver() || Chuck->IsInFeyAscension() || Chuck->IsInCityThrow() || Chuck->IsInDesertArrival() || Chuck->IsInDesertBlast() || Chuck->IsSceneHeld() || Chuck->IsTitlePosed() || AShipEscape::IsLetterboxed(World);
    if (bScene || bLost || Chuck->IsHelpless()) { if (Active >= 0) { Active = -1; Ended = Time; } return FString(); }
    if (Active >= 0 && (Time >= Until || All[Active].Level > Level)) { Active = -1; Ended = Time; }
    if (Active >= 0) return All[Active].Text;
    if (Level < 1 || Time < Next) return FString();
    Next = Time + .25f;
    FTipCtx X; X.World = World; X.C = Chuck; X.P = Chuck->GetActorLocation(); X.Gait = Chuck->GetGaitName();
    for (int32 I = 0; I < All.Num(); ++I)
    {
        const FTip& T = All[I]; FShown& S = Shown[I];
        if (T.Level > Level || Time - Ended < T.Quiet) continue;
        if (S.bEver && !(Deaths - S.Deaths >= 3) && !(Level >= 2 && T.At && Time - S.At > 120.f)) continue;
        if (!TipFits(T, X)) continue;
        S.bEver = true; S.At = Time; S.Deaths = Deaths; Active = I; Until = Time + TipSeconds(T.Text);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_TIP id=%d level=%d at=%s deaths=%d"), I, T.Level, T.At ? T.At : TEXT("-"), Deaths);
        return T.Text;
    }
    return FString();
}

void FChuckTips::Review(AActor* Owner, AChuckCharacter* Chuck, int32 Failures)
{
    // No names he could not know, every place known, two rows at most, and each given at its own place once those before it are seen.
    static const TCHAR* const Names[] = {TEXT("Waterdeep"), TEXT("Chult"), TEXT("Phleg"), TEXT("Feywild"), TEXT("Zephyros"), TEXT("Astral"), TEXT("Jeffries"), TEXT("Bobert"), TEXT("Deepwood"), TEXT("Redcap"), TEXT("Lily Mere"), TEXT("Highmeadow"), TEXT("Infernal"), TEXT("Pit Fiend"),
        TEXT("Beholder"), TEXT("Halfling"), TEXT("Buhetian"), TEXT("raptor"), TEXT("griffon"), TEXT("lemure"), TEXT("Entit"), TEXT("sand skate"), TEXT("displacer"), TEXT("satyr")};
    const TArray<FTip>& All = Tips(); int32 Essential = 0, Places = 0, Bad = 0;
    for (int32 I = 0; I < All.Num(); ++I)
    {
        const FTip& T = All[I]; const FString S(T.Text); TArray<FString> Rows; S.ParseIntoArray(Rows, TEXT("\n")); Essential += T.Level == 1; FString Why;
        for (const TCHAR* N : Names) if (S.Contains(N)) Why += FString(TEXT(" name:")) + N;
        if (Rows.Num() > 2) Why += TEXT(" rows");
        FVector At;
        if (T.At && !TipPlace(T.At, At)) Why += TEXT(" no_place");
        else if (T.At)
        {
            ++Places; if (!TipHere(T, At)) Why += TEXT(" not_here");
            if (!T.When) for (int32 J = 0; J < All.Num(); ++J) if (J != I && All[J].At && !FCString::Strcmp(All[J].At, T.At)) Why += TEXT(" twice");
        }
        if (!Why.IsEmpty()) { ++Bad; UE_LOG(LogTemp, Display, TEXT("CHUCK_TIPS_BAD id=%d at=%s%s text=%s"), I, T.At ? T.At : TEXT("-"), *Why, T.Text); }
    }
    Failures += Bad;
    // and every one drawn, to see that it fits (DrawTutorial logs CHUCK_TUTORIAL_DRAW), two of them kept as stills
    UWorld* World = Owner->GetWorld(); auto* PC = World->GetFirstPlayerController(); auto* Hud = PC ? Cast<ADockHUD>(PC->GetHUD()) : nullptr;
    struct FRun { int32 I = -1; double Next = 0; }; auto R = MakeShared<FRun>(); auto Handle = MakeShared<FTimerHandle>();
    World->GetTimerManager().SetTimer(*Handle, [=]()
    {
        const double Now = FPlatformTime::Seconds(); if (Now < R->Next) return;
        ++R->I; R->Next = Now + .12;
        if (R->I < FChuckTips::Num())
        {
            if (Hud) Hud->ShowTutorialLine(FChuckTips::Text(R->I));
            if (R->I == 1 || R->I == 75) { const FString Dir = FPaths::ScreenShotDir() / TEXT("Tutorials"); IFileManager::Get().MakeDirectory(*Dir, true); FScreenshotRequest::RequestScreenshot(Dir / FString::Printf(TEXT("Tip%d.png"), R->I), true, false); R->Next = Now + .7; }
            return;
        }
        const int32 Misfits = Hud ? Hud->TutorialMisfits : 1, Drawn = Hud ? Hud->TutorialDrawn : 0; const int32 F = Failures + Misfits + (Drawn < FChuckTips::Num());
        UE_LOG(LogTemp, Display, TEXT("CHUCK_TIPS_REVIEW_COMPLETE failures=%d tips=%d essential=%d places=%d drawn=%d misfits=%d bad=%d"), F, FChuckTips::Num(), Essential, Places, Drawn, Misfits, Bad);
        FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0);
        const auto Keep = Handle; World->GetTimerManager().ClearTimer(*Keep);   // (last: clearing it destroys this lambda and all it holds)
    }, .03f, true);
}
