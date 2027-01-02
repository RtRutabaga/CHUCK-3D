#include "DockGameMode.h"
#include "ChuckCharacter.h"
#include "ChultLanding.h"
#include "ChultCanopy.h"
#include "ChultBridge.h"
#include "ChultUpriver.h"
#include "ChultTempleInterior.h"
#include "DockSewer.h"
#include "DockPantry.h"
#include "DockReturn.h"
#include "SewerSlide.h"
#include "ShipSetting.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformTime.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "ShipStorm.h"
#include "ShipEnding.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "ChuckSave.h"
#include "TitleScene.h"
#include "UObject/UObjectIterator.h"
#include "AudioDevice.h"
#include "ChuckShots.h"
#include "WorldHeal.h"
#include "ShipEscape.h"
#include "PhlegethosSetting.h"
#include "FeywildSetting.h"
#include "FeyMap.h"
#include "FeyTowerInside.h"
#include "CitySetting.h"
#include "CabinSetting.h"
#include "DesertBlast.h"
#include "DockEnding.h"
#include "DesertTrio.h"
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "EngineUtils.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ChuckSettings.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/Texture2D.h"
#include "Sound/SoundBase.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SSlider.h"

namespace
{
    // Every Chult spawn point has a dev checkpoint (user 2026-10-15). Recovery
    // is where a death there returns him; Yaw<-900 keeps the default facing.
    struct FChultPoint {const TCHAR* Point;const TCHAR* Label;};
    const FChultPoint ChultPoints[]={{TEXT("Chult"),TEXT("Chult Landing")},{TEXT("ChultCanopy"),TEXT("Chult Canopy Ruins")},
        {TEXT("ChultBridge"),TEXT("Chult Bridge")},{TEXT("ChultFarBank"),TEXT("Chult Far Bank")},{TEXT("ChultGiants"),TEXT("Chult Giant Trees")},
        {TEXT("ChultGiantCanopy"),TEXT("Chult Giant Canopy (dev)")},{TEXT("ChultDeepJungle"),TEXT("Chult Deep Jungle")},{TEXT("ChultTemple"),TEXT("Chult Temple")}};
    // The temple interior's spaces (2026-10-20), in a third column.
    const FChultPoint TemplePoints[]={{TEXT("ChultTempleWell"),TEXT("Temple Well")},{TEXT("ChultTempleHall"),TEXT("Temple Hall")},
        {TEXT("ChultTempleSpikes"),TEXT("Temple Spikes")},{TEXT("ChultTemplePiers"),TEXT("Temple Piers")},{TEXT("ChultTempleDarts"),TEXT("Temple Darts")},{TEXT("ChultTempleSnakes"),TEXT("Temple Snakes")},
        // The trap run (2026-10-22), in a fourth column: in ETempleInteriorSpawn's order after Snakes.
        {TEXT("ChultTempleClimb"),TEXT("Temple Climb")},{TEXT("ChultTemplePits"),TEXT("Temple Pits")},{TEXT("ChultTempleAxes"),TEXT("Temple Axes")},
        {TEXT("ChultTempleFire"),TEXT("Temple Fire")},{TEXT("ChultTempleSaws"),TEXT("Temple Saws")},{TEXT("ChultTempleGauntlet"),TEXT("Temple Gauntlet")},
        // The Astral wind and the sanctum (2026-10-22), in a fifth column.
        {TEXT("ChultTempleWind1"),TEXT("Astral Wind 1")},{TEXT("ChultTempleWind2"),TEXT("Astral Wind 2")},{TEXT("ChultTempleWind3"),TEXT("Astral Wind 3")},
        {TEXT("ChultTempleWind4"),TEXT("Astral Wind 4")},{TEXT("ChultTempleWind5"),TEXT("Astral Wind 5")},{TEXT("ChultTempleWind6"),TEXT("Astral Wind 6")},
        {TEXT("ChultTempleWind7"),TEXT("Astral Wind 7")},{TEXT("ChultTempleSanctum"),TEXT("Temple Sanctum")},{TEXT("ChultTempleRubble"),TEXT("Temple Rubble")}};
    constexpr int32 TempleColumn=6,WindColumn=12;
    // The pirate ship (2026-11-01; ShipSetting.h), in a sixth column, in EShipSpawn's order.
    const FChultPoint ShipPoints[]={{TEXT("ShipArrival"),TEXT("Ship Arrival")},{TEXT("ShipHold"),TEXT("Ship Hold")},{TEXT("ShipQuarters"),TEXT("Ship Quarters")},
        {TEXT("ShipGalley"),TEXT("Ship Galley")},{TEXT("ShipCabin"),TEXT("Ship Cabin")},{TEXT("ShipDeck"),TEXT("Ship Deck")},
        // The storm (2026-11-03, ShipStorm.h): on deck with the ending's seven conditions met, as it rolls in.
        {TEXT("ShipStorm"),TEXT("Ship Storm (dev)")},
        // (2026-11-04) the same, some seconds before the storm's second part (the user's intense track).
        {TEXT("ShipStormIntense"),TEXT("Ship Storm Intense (dev)")},
        // The ending (2026-11-08, ShipEnding.h): the orders begun, the leap from the main top, the fore top.
        {TEXT("ShipReef"),TEXT("Ship Reef (dev)")},{TEXT("ShipLeap"),TEXT("Ship Foremast Leap (dev)")},{TEXT("ShipForeTop"),TEXT("Ship Fore Topmast (dev)")}};
    // Phlegethos (2026-11-14; PhlegethosSetting.h), in a seventh column, in EPhlegSpawn's order: each stretch's start.
    // (2026-11-16: the hills' landing first, and the points within the longer stretches; over two columns.)
    const FChultPoint PhlegPoints[]={{TEXT("PhlegLanding"),TEXT("Phlegethos Landing")},{TEXT("PhlegArrival"),TEXT("Phlegethos Plain")},{TEXT("PhlegRoad"),TEXT("Phlegethos Road")},
        {TEXT("PhlegRoadLong"),TEXT("Phlegethos Road Leap")},{TEXT("PhlegLake"),TEXT("Phlegethos Lake")},{TEXT("PhlegLakeSlabs"),TEXT("Phlegethos Slabs")},
        {TEXT("PhlegGorge"),TEXT("Phlegethos Gorge")},{TEXT("PhlegGorgeShelf"),TEXT("Phlegethos Shelf")},{TEXT("PhlegGorgeChains"),TEXT("Phlegethos Chains")},
        {TEXT("PhlegAscent"),TEXT("Phlegethos Ascent")},{TEXT("PhlegAscentSteps"),TEXT("Phlegethos Steps")},{TEXT("PhlegAscentChimney"),TEXT("Phlegethos Chimney")},
        {TEXT("PhlegFortress"),TEXT("Phlegethos Fortress")},{TEXT("PhlegForecourt"),TEXT("Phlegethos Forecourt")}};
    static_assert(UE_ARRAY_COUNT(PhlegPoints)==PhlegSpawns,"a checkpoint for every Phlegethos spawn");
    constexpr int32 PhlegColumn=7;
    // The Feywild (2026-11-18; FeywildSetting.h), under Phlegethos's last column: the shore the river leaves him on
    // (2026-11-19, its save point), the river cutscene itself, and the look slice's own start.
    // (2026-11-19, stage 3: in a ninth column, with a checkpoint for each district of the rough map, FeyMap.h)
    const FChultPoint FeyPoints[]={{TEXT("FeyArrival"),TEXT("Feywild Riverbank")},{TEXT("FeyOrchard"),TEXT("Feywild Orchard")},{TEXT("FeyCrossroads"),TEXT("Feywild Crossroads")},
        {TEXT("FeyMere"),TEXT("Feywild Lily Mere")},{TEXT("FeyDenseWood1"),TEXT("Feywild Dense Wood 1")},{TEXT("FeyDeepwood"),TEXT("Feywild Deepwood")},   // (2026-11-28: the dense woods, in the way's order)
        {TEXT("FeyDenseWood2"),TEXT("Feywild Dense Wood 2")},{TEXT("FeyHighmeadow"),TEXT("Feywild Highmeadow")},{TEXT("FeyMaze"),TEXT("Feywild Maze")},
        {TEXT("FeyRiver"),TEXT("Feywild River (dev)")},{TEXT("FeyLook"),TEXT("Feywild Look (dev)")}};
    // (2026-11-21) The spots within the districts, in a tenth column (FeyMap::Spot from Districts on).
    constexpr int32 FeyExtraFirst=FeyMap::Districts;
    // (2026-12-03, the user: "make dev checkpoints able to show full titles of load points, have multiple screens if you need to
    // fit it all") The checkpoints by region, a page each, in columns of at most CheckColumn; until then all ten columns stood
    // on one screen and the longer names were cut.
    struct FCheckEntry {FString Label;FString Point;};
    struct FCheckPage {FString Name;TArray<TArray<FCheckEntry>> Columns;};
    constexpr int32 CheckColumn=12;
    TArray<FCheckPage> CheckpointPages()
    {
        TArray<FCheckPage> Pages;
        auto Page=[&](const TCHAR* Name)->FCheckPage&{FCheckPage& P=Pages.AddDefaulted_GetRef();P.Name=Name;return P;};
        auto Column=[](FCheckPage& P)->TArray<FCheckEntry>&{return P.Columns.AddDefaulted_GetRef();};
        auto Fill=[&](FCheckPage& P,const FChultPoint* Points,int32 From,int32 To){TArray<FCheckEntry>& C=Column(P);for(int32 I=From;I<To;++I)C.Add({Points[I].Label,Points[I].Point});};
        {
            FCheckPage& P=Page(TEXT("Waterdeep and Chult"));
            Column(P)={{TEXT("Waterdeep"),TEXT("Waterdeep")},{TEXT("Sewer"),TEXT("Sewer")},{TEXT("Sewer Jump"),TEXT("SewerJump")},
                {TEXT("Sewer Long Jump"),TEXT("SewerLongJump")},{TEXT("Waterdeep Night"),TEXT("Night")},{TEXT("Tavern Pantry"),TEXT("Pantry")}};
            Fill(P,ChultPoints,0,UE_ARRAY_COUNT(ChultPoints));
        }
        {
            FCheckPage& P=Page(TEXT("Temple"));
            Fill(P,TemplePoints,0,TempleColumn); Fill(P,TemplePoints,TempleColumn,WindColumn); Fill(P,TemplePoints,WindColumn,UE_ARRAY_COUNT(TemplePoints));
        }
        {
            FCheckPage& P=Page(TEXT("Ship and Phlegethos"));
            Fill(P,ShipPoints,0,UE_ARRAY_COUNT(ShipPoints)); Fill(P,PhlegPoints,0,PhlegColumn); Fill(P,PhlegPoints,PhlegColumn,UE_ARRAY_COUNT(PhlegPoints));
        }
        {
            FCheckPage* P=&Page(TEXT("Feywild"));
            Fill(*P,FeyPoints,0,UE_ARRAY_COUNT(FeyPoints));
            // the spots within its districts, in columns of CheckColumn, four columns to a page
            TArray<FCheckEntry>* C=nullptr; int32 Pg=1;
            for(int32 I=FeyExtraFirst;I<FeyMap::SpotCount();++I)
            {
                if(!C || C->Num()>=CheckColumn)
                {
                    if(P->Columns.Num()>=4) { ++Pg; P=&Page(*FString::Printf(TEXT("Feywild %d"),Pg)); }
                    C=&Column(*P);
                }
                C->Add({FeyMap::Spot(I).Label,FeyMap::Spot(I).Point});
            }
        }
        {
            // (2026-12-08, docs/regions/CITY.md) The rainy city: its spots (CitySpots), and Zephyros' throw from his desk.
            FCheckPage& P=Page(TEXT("City"));
            // (2026-12-10) in filled columns: a column each squeezed twelve columns into the screen and cut every name
            TArray<FCheckEntry> All;
            for(const FCitySpot& Sp : CitySpots()) All.Add({Sp.Label,Sp.Key});
            All.Add({TEXT("Zephyros Throw (dev)"),TEXT("CityThrow")});
            const int32 PerCol=FMath::Max(6,FMath::DivideAndRoundUp(All.Num(),3));
            for(int32 I=0;I<All.Num();++I) { if(I%PerCol==0) Column(P); P.Columns.Last().Add(All[I]); }
        }
        {
            // (2026-12-13, docs/regions/CABIN.md) the cabin in the fir forest
            FCheckPage& P=Page(TEXT("Cabin")); TArray<FCheckEntry>& Cabin=Column(P);
            for(const FCabinSpot& Sp : CabinSpots()) Cabin.Add({Sp.Label,Sp.Key});
        }
        {
            // (2026-12-16, docs/regions/COLLIDED-DESERT.md) the Collided Desert
            FCheckPage& P=Page(TEXT("Desert")); TArray<FCheckEntry>& Col=Column(P);
            for(const Desert::FSpot& Sp : Desert::Spots()) Col.Add({Sp.Label,Sp.Key});
            TArray<FCheckEntry>& Home=Column(P); Home.Add({TEXT("Desert Blast (dev)"),TEXT("DesertBlast")}); Home.Add({TEXT("Waterdeep, Returned (dev)"),TEXT("DocksReturn")});   // (2026-12-25)
        }
        return Pages;
    }
    int32 CheckpointCount(){int32 N=0;for(const FCheckPage& P:CheckpointPages())for(const auto& C:P.Columns)N+=C.Num();return N;}
    constexpr float TitleDrift=80.f;   // (the title's camera, there and back)
    /** Every checkpoint a save can hold, in the order of the regions: the dev ones left out. */
    TArray<FString> TitlePoints()
    {
        TArray<FString> Out;
        for(const FCheckPage& P:CheckpointPages()) for(const auto& C:P.Columns) for(const FCheckEntry& E:C) if(!E.Label.Contains(TEXT("(dev)"))) Out.Add(E.Point);
        return Out;
    }
    bool PhlegPoint(const FString& Point,FVector& Location,float& Yaw)
    {
        for(int32 I=0;I<UE_ARRAY_COUNT(PhlegPoints);++I)
            if(Point==PhlegPoints[I].Point) {Location=PhlegethosSpawn(EPhlegSpawn(I));Yaw=PhlegethosSpawnYaw(EPhlegSpawn(I));return true;}
        return false;
    }
    bool ShipPoint(const FString& Point,FVector& Location,float& Yaw)
    {
        for(int32 I=0;I<UE_ARRAY_COUNT(ShipPoints);++I)
            if(Point==ShipPoints[I].Point)
            {
                const EShipSpawn S=I<ShipSpawns?EShipSpawn(I):EShipSpawn::Deck;Location=ShipSpawn(S);Yaw=ShipSpawnYaw(S);
                // The ending's checkpoints aloft (2026-11-08): the main top's port run-up lane, the fore top.
                if(Point==TEXT("ShipLeap")) {Location=ShipWorld(FVector(Ship::MainMastX-40,70,Ship::MainTopZ+34.65f));Yaw=0;}
                if(Point==TEXT("ShipForeTop")) {Location=AShipEnding::ForeTopSpot(70.f)+FVector(0,0,1.15f);Yaw=90;}
                return true;
            }
        return false;
    }   // the interior's first six in the third column, the trap run's in the fourth, the wind's in the fifth
    bool ChultPoint(const FString& Point,FVector& Location,float& Yaw,FVector& Recovery)
    {
        Yaw=-1000;
        if(Point==TEXT("Chult")){Location=Recovery=AChultLanding::Entrance();return true;}
        if(Point==TEXT("ChultCanopy")){Location=Recovery=ChultCanopyRespawn();Yaw=ChultCanopyRespawnYaw();return true;}
        for(int32 I=0;I<UE_ARRAY_COUNT(TemplePoints);++I)
            if(Point==TemplePoints[I].Point){const auto S=ETempleInteriorSpawn(I);Location=Recovery=ChultTempleInteriorSpawn(S);Yaw=ChultTempleInteriorSpawnYaw(S);return true;}
        // By the bridge on the near bank: a death there (not in the gorge) is the landing's.
        if(Point==TEXT("ChultBridge")){Location=ChultBridgeSpawn(false);Recovery=AChultLanding::Entrance();Yaw=ChultBridgeRespawnYaw();return true;}
        const EChultUpriverSpawn Spawn=Point==TEXT("ChultFarBank")?EChultUpriverSpawn::FarBank:Point==TEXT("ChultGiants")?EChultUpriverSpawn::Giants:
            Point==TEXT("ChultGiantCanopy")?EChultUpriverSpawn::GiantCanopy:Point==TEXT("ChultTemple")?EChultUpriverSpawn::Temple:EChultUpriverSpawn::DeepJungle;
        if(Point!=TEXT("ChultFarBank")&&Point!=TEXT("ChultGiants")&&Point!=TEXT("ChultGiantCanopy")&&Point!=TEXT("ChultDeepJungle")&&Point!=TEXT("ChultTemple"))return false;
        Location=ChultUpriverSpawn(Spawn);Yaw=ChultUpriverSpawnYaw(Spawn);
        // Up in the first giant (no way up there yet but the dev checkpoint): a death returns him below.
        Recovery=Spawn==EChultUpriverSpawn::GiantCanopy?ChultUpriverSpawn(EChultUpriverSpawn::Giants):Location;
        return true;
    }
}

bool ADockGameMode::StartFromMenu(const FString& Point)
{
    auto* C=Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    FVector ChultAt=FVector::ZeroVector,ChultRecovery=FVector::ZeroVector;float ChultYaw=-1000;
    const bool bChult=Point.StartsWith(TEXT("Chult"));
    FVector ShipAt;float ShipYaw=0;
    if(C && (Point==TEXT("FeyLook") || FeyMap::SpotOf(Point)>=0))
    {
        FadeOutMusic(.1f); bMusicFaded=true;   // (2026-11-29: and the district's track comes in again)
        AFeywildSetting::Enter(GetWorld());
        // (stage 3) Only that district stands, built at once under the menu's cut.
        const bool bLook=Point==TEXT("FeyLook");const int32 Sp=bLook?0:FeyMap::SpotOf(Point);const int32 D=FeyMap::Spot(Sp).D;
        if(AFeyMap* Map=AFeyMap::Ensure(GetWorld())) Map->LoadNow(D);
        C->ResetAtLocation(bLook?FeywildSpawn():FeySpotWorld(Sp));C->SetActorRotation(FRotator(0,bLook?FeywildSpawnYaw():FeyMap::SpotYaw(Sp),0));C->Recenter();
        if(!bLook) FeyReachSpots(FeySpotWorld(Sp));
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_START point=%s"),*Point);
        return true;
    }
    if(C && Point==TEXT("DocksReturn"))
    {
        // (2026-12-25) home from the desert: always in docks loaded for it (DesertBlast.h)
        if(!ADesertBlast::IsReturn(GetWorld())) { ADesertBlast::GoHome(GetWorld(),C,nullptr,false); return true; }
        FadeOutMusic(.1f); bMusicFaded=true; C->BeginDocksReturn();
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_START point=%s"),*Point);
        return true;
    }
    if(C && Point==TEXT("DesertBlast"))
    {
        // on the last fight's floor with its clock at the last beat: the blast comes a quarter of a minute on
        FadeOutMusic(.1f); bMusicFaded=true;
        ADesertSetting::Enter(GetWorld()); if(ADesertTrio* Trio=ADesertTrio::Get(GetWorld())) Trio->StartAt(ADesertTrio::BeatAt(6)-1.f);
        const int32 Sp=DesertSpotOf(TEXT("DesertTrio")); C->ResetAtLocation(DesertSpotWorld(Sp));C->SetActorRotation(FRotator(0,DesertSpotYaw(Sp),0));C->Recenter();
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_START point=%s"),*Point);
        return true;
    }
    if(C && DesertSpotOf(Point)>=0)
    {
        FadeOutMusic(.1f); bMusicFaded=true;
        const int32 Sp=DesertSpotOf(Point);
        if(Sp==0) ADesertSetting::Arrive(GetWorld());   // (the arrival: out of the sky onto the slipface, as through the portal)
        else { ADesertSetting::Enter(GetWorld()); C->ResetAtLocation(DesertSpotWorld(Sp));C->SetActorRotation(FRotator(0,DesertSpotYaw(Sp),0));C->Recenter(); }
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_START point=%s"),*Point);
        return true;
    }
    if(C && CabinSpotOf(Point)>=0)
    {
        FadeOutMusic(.1f); bMusicFaded=true;
        ACabinSetting::Enter(GetWorld());
        const int32 Sp=CabinSpotOf(Point);
        C->ResetAtLocation(CabinSpotWorld(Sp));C->SetActorRotation(FRotator(0,CabinSpots()[Sp].Yaw,0));C->Recenter();
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_START point=%s"),*Point);
        return true;
    }
    if(C && CitySpotOf(Point)>=0)
    {
        FadeOutMusic(.1f); bMusicFaded=true;
        ACitySetting::Enter(GetWorld());
        const int32 Sp=CitySpotOf(Point);
        C->ResetAtLocation(CitySpotWorld(Sp));C->SetActorRotation(FRotator(0,CitySpots()[Sp].Yaw,0));C->Recenter();
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_START point=%s"),*Point);
        return true;
    }
    if(C && Point==TEXT("CityThrow"))
    {
        // On Zephyros' desk in the study: he notices, speaks, and flings him onward.
        FadeOutMusic(.1f); bMusicFaded=true;
        AFeywildSetting::Enter(GetWorld());
        const int32 Sp=FeyMap::SpotOf(TEXT("FeyTowerStudy"));
        if(AFeyMap* Map=AFeyMap::Ensure(GetWorld())) Map->LoadNow(FeyMap::Spot(Sp).D);
        const FeyTowerInside::FLayout& L=FeyTowerInside::Layout();
        C->ResetAtLocation(FeyWorld(L.DeskC+FVector(0,0,34.65f+6.f)));C->SetActorRotation(FRotator(0,L.DeskYaw+180.f,0));C->Recenter();
        FeyReachSpots(FeySpotWorld(Sp));
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_START point=%s"),*Point);
        return true;
    }
    if(C && Point==TEXT("FeyRiver"))
    {
        // The river cutscene from the tear (it builds the Feywild under its dark opening; the riverbank only, if the map stands).
        if(AFeyMap* Map=AFeyMap::Get(GetWorld())) Map->LoadNow(0);
        C->BeginFeyRiver();
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_START point=%s"),*Point);
        return true;
    }
    if(C && PhlegPoint(Point,ShipAt,ShipYaw))
    {
        FadeOutMusic(.1f); bMusicFaded=true;   // (2026-12-31: here, aboard and in Chult too, or a start where he already is goes silent)
        if(APhlegethosSetting* Stage=APhlegethosSetting::Enter(GetWorld(),true)) Stage->ResetHazards();
        C->ResetAtLocation(ShipAt);C->SetActorRotation(FRotator(0,ShipYaw,0));C->Recenter();
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_START point=%s"),*Point);
        return true;
    }
    if(C && ShipPoint(Point,ShipAt,ShipYaw))
    {
        FadeOutMusic(.1f); bMusicFaded=true;
        AShipSetting::Enter(GetWorld());
        // A fresh start aboard: the ending's conditions forgotten (the chest shut, no storm); the storm checkpoint meets them all.
        ShipGate::Reset(GetWorld());
        if(Point==TEXT("ShipStorm") || Point==TEXT("ShipStormIntense")) ShipGate::OpenAll();
        if(Point==TEXT("ShipStormIntense")) if(AShipStorm* Storm=AShipStorm::Get(GetWorld())) Storm->SetClock(FMath::Max(1.f,Storm->GetIntenseAt()-8.f));
        const bool bEnding=Point==TEXT("ShipReef") || Point==TEXT("ShipLeap") || Point==TEXT("ShipForeTop");
        if(bEnding)
        {
            ShipGate::OpenAll();
            if(AShipStorm* Storm=AShipStorm::Get(GetWorld())) Storm->SetClock(Storm->GetIntenseAt()+(Point==TEXT("ShipReef") ? 6.f : 30.f));
            if(AShipEnding* End=AShipEnding::Get(GetWorld()))
                End->SkipTo(Point==TEXT("ShipReef") ? AShipEnding::EStep::Waiting : Point==TEXT("ShipLeap") ? AShipEnding::EStep::Leap : AShipEnding::EStep::ForeClimb);
        }
        C->ResetAtLocation(ShipAt);C->SetActorRotation(FRotator(0,ShipYaw,0));C->Recenter();
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_START point=%s"),*Point);
        return true;
    }
    if(!C || (Point!=TEXT("Waterdeep") && Point!=TEXT("Sewer") && Point!=TEXT("SewerJump") && Point!=TEXT("SewerLongJump") &&
              Point!=TEXT("Night") && Point!=TEXT("Pantry") && !(bChult && ChultPoint(Point,ChultAt,ChultYaw,ChultRecovery)))) return false;
    if(bChult)
    {
        FadeOutMusic(.1f); bMusicFaded=true;
        AChultLanding::EnterPreview(GetWorld());
        // Upriver spawns depend on the built grove; read them once it stands.
        ChultPoint(Point,ChultAt,ChultYaw,ChultRecovery);
    }
    const FVector Location=Point==TEXT("Sewer")?DockSewerStartLocation():
        Point==TEXT("SewerJump")?DockSewerCheckpointLocation():
        Point==TEXT("SewerLongJump")?DockSewerLeapCheckpointLocation():
        Point==TEXT("Pantry")?DockPantryStartLocation():bChult?ChultAt:AChuckCharacter::StartLocation();
    C->ResetAtLocation(Location);
    if(bChult && ChultYaw>-900) {C->SetActorRotation(FRotator(0,ChultYaw,0));C->Recenter();}
    if(Point==TEXT("Night") || Point==TEXT("Pantry")) MarkDockSewerExited();
    UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_START point=%s"),*Point);
    return true;
}

bool ADockGameMode::CurrentSavePoint(FString& Point,FString& Label) const
{
    const auto* C=Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if(!C) return false;
    // Where a death would return him: the checkpoint he last reached. Match it to the nearest named
    // checkpoint (by the place each one recovers to) among the regions built so far.
    const FVector Back=C->GetAreaStartLocation();
    float Best=TNumericLimits<float>::Max();
    auto Consider=[&](const TCHAR* Name,const TCHAR* Text,const FVector& Recovery)
    {
        const float D=FVector::Dist(Back,Recovery);
        if(D<Best){Best=D;Point=Name;Label=Text;}
    };
    Consider(TEXT("Waterdeep"),TEXT("Waterdeep"),AChuckCharacter::StartLocation());
    Consider(TEXT("Sewer"),TEXT("Sewer"),DockSewerStartLocation());
    Consider(TEXT("SewerJump"),TEXT("Sewer Jump"),DockSewerCheckpointLocation());
    Consider(TEXT("SewerLongJump"),TEXT("Sewer Long Jump"),DockSewerLeapCheckpointLocation());
    Consider(TEXT("Pantry"),TEXT("Tavern Pantry"),DockPantryStartLocation());
    UWorld* World=GetWorld();
    bool bChult=false; for(TActorIterator<AChultLanding> It(World);It;++It) bChult=true;
    if(bChult)
    {
        auto Each=[&](const FChultPoint* Points,int32 Count)
        {
            for(int32 I=0;I<Count;++I)
            {
                FVector At,Recovery;float Yaw;
                if(ChultPoint(Points[I].Point,At,Yaw,Recovery)) Consider(Points[I].Point,Points[I].Label,Recovery);
            }
        };
        Each(ChultPoints,UE_ARRAY_COUNT(ChultPoints));
        Each(TemplePoints,UE_ARRAY_COUNT(TemplePoints));
    }
    if(AShipSetting::Get(World))
        for(const FChultPoint& P : ShipPoints)
        {
            FVector At;float Yaw;
            if(!ShipPoint(P.Point,At,Yaw)) continue;
            FVector Recovery=At,Deck; if(ShipRespawn(At,Deck)) Recovery=Deck;
            Consider(P.Point,P.Label,Recovery);
        }
    if(APhlegethosSetting::Get(World))
        for(const FChultPoint& P : PhlegPoints)
        {
            FVector At;float Yaw;
            if(PhlegPoint(P.Point,At,Yaw)) Consider(P.Point,P.Label,At);
        }
    if(AFeywildSetting::Get(World)) for(int32 I=0;I<FeyMap::SpotCount();++I) Consider(FeyMap::Spot(I).Point,FeyMap::Spot(I).Label,FeySpotWorld(I));
    if(ACitySetting::Get(World)) for(int32 I=0;I<CitySpots().Num();++I) Consider(CitySpots()[I].Key,CitySpots()[I].Label,CitySpotWorld(I));
    if(ACabinSetting::Get(World)) for(int32 I=0;I<CabinSpots().Num();++I) Consider(CabinSpots()[I].Key,CabinSpots()[I].Label,CabinSpotWorld(I));
    if(ADesertSetting::Get(World)) for(int32 I=1;I<Desert::Spots().Num();++I) Consider(Desert::Spots()[I].Key,Desert::Spots()[I].Label,DesertSpotWorld(I));
    // The docks after the sewer are the evening's.
    if(HasExitedDockSewer() && Point==TEXT("Waterdeep")) {Point=TEXT("Night");Label=TEXT("Waterdeep Night");}
    // The dev markers are dropped from the label the player sees.
    Label.ReplaceInline(TEXT(" (dev)"),TEXT(""));
    UE_LOG(LogTemp,Display,TEXT("CHUCK_SAVE_POINT point=%s distance=%.1f recovery=%s"),*Point,Best,*Back.ToString());
    return !Point.IsEmpty();
}

bool ADockGameMode::SaveGame(FString* SavedLabel)
{
    FString Point,Label;
    const auto* C=Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if(!C || !CurrentSavePoint(Point,Label)) return false;
    if(SavedLabel) *SavedLabel=Label;
    return ChuckSave::Write(Point,Label,HasExitedDockSewer(),C->GetCigarettes(),C->GetSanity());
}

bool ADockGameMode::ContinueFromSave()
{
    const UChuckSaveGame* Save=ChuckSave::Load();
    auto* C=Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if(!Save || !C || !StartFromMenu(Save->Point)) return false;
    if(Save->bEvening) MarkDockSewerExited();
    C->SetCigarettes(Save->Cigarettes); C->SetSanity(Save->Sanity); ADockEnding::Deaths=Save->Deaths; ADockEnding::Chests=Save->Chests;
    UE_LOG(LogTemp,Display,TEXT("CHUCK_SAVE_CONTINUE point=%s evening=%d cigarettes=%d"),*Save->Point,Save->bEvening?1:0,C->GetCigarettes());
    return true;
}

namespace
{
    // The title's own test (TickTitleTest) goes on across a level load.
    struct FTitleTest { bool bOn = false, bRead = false; FString Point, Then; int32 Stage = 0, Failures = 0; double Next = 0, Began = 0, Clicked = 0; float Clip = 0.f, Seen = 0.f; int32 Breaths = 0; FVector Home = FVector::ZeroVector; };
    FTitleTest& TitleTest()
    {
        static FTitleTest T;
        if(!T.bRead) { T.bRead=true; FString Slot;
            // (it writes a save: only ever in a slot of its own, never the player's)
            T.bOn=FParse::Value(FCommandLine::Get(),TEXT("-ChuckSaveSlot="),Slot) && Slot!=TEXT("Chuck") && FParse::Value(FCommandLine::Get(),TEXT("-TitleTest="),T.Point); if(!FParse::Value(FCommandLine::Get(),TEXT("-TitleThen="),T.Then)) T.Then=TEXT("Continue"); }
        return T;
    }
}

// Source-only menus (Slate): the title, the dev checkpoints and the pause menu.
void ADockHUD::BeginPlay()
{
    Super::BeginPlay();
#if !UE_BUILD_SHIPPING
    // -ChuckPauseTest[=<checkpoint>]: the pause menu, saving there and continuing from the title (TickPauseTest).
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckPauseTest")) || FParse::Value(FCommandLine::Get(),TEXT("ChuckPauseTest="),PauseTestPoint))
    {
        if(PauseTestPoint.IsEmpty()) PauseTestPoint=TEXT("Waterdeep");
        IFileManager::Get().Delete(*ChuckSave::SlotPath());
        SetTickableWhenPaused(true);
        PauseTestNext=FPlatformTime::Seconds()+3.;
    }
#endif
    if(AWorldHeal::Start(this)) return;   // -ChuckFilm=<file>: a world mending, filmed for the way home (WorldHeal.h)
    if(ChuckShots::Start(this)) return;   // -ChuckShots=<file>: stills from a shot list (ChuckShots.h)
    if(TitleScene::Survey(this,TitlePoints())) return;   // -ChuckTitleSurvey=<points>: walls for the start screen (TitleScene.h)
    if(TitleTest().bOn) { SetTickableWhenPaused(true); if(TitleTest().Stage==0) { TitleTest().Stage=1; ChuckSave::Write(TitleTest().Point,TitleTest().Point,TitleTest().Point==TEXT("Night") || TitleTest().Point==TEXT("Pantry"),4,3); } }
    const auto* Mode=GetWorld()->GetAuthGameMode();
    // Scripted verification/capture entry points retain their direct startup.
    if((FString(FCommandLine::Get()).Contains(TEXT("-Chuck")) && !TitleTest().bOn) ||
       (Mode && UGameplayStatics::HasOption(Mode->OptionsString,TEXT("ChuckStart")))) return;
#if !UE_BUILD_SHIPPING
    if(FParse::Value(FCommandLine::Get(),TEXT("MenuTest="),MenuTestPoint))
    {
        PrimaryActorTick.bTickEvenWhenPaused=true;
        SetActorTickEnabled(true);
        MenuTestWorld=GetWorld();
        MenuTestNext=FPlatformTime::Seconds()+.75;
    }
#endif
    GetWorldTimerManager().SetTimerForNextTick(this,&ADockHUD::ShowTitleMenu);
}

void ADockHUD::ShowTitleMenu() { ShowMenu(FParse::Param(FCommandLine::Get(),TEXT("MenuCheckpoints"))); }

void ADockHUD::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    TickTitleScene(DeltaSeconds);
    // (2026-12-03) the sounds loaded since given their class (music or game), twice a second
    static double NextSoundClasses=0.;
    if(FPlatformTime::Seconds()>=NextSoundClasses) { NextSoundClasses=FPlatformTime::Seconds()+.5; ChuckSettings::Apply(); }
    if(auto* PC=GetOwningPlayerController())
    {
        const bool bPausePressed=PC->WasInputKeyJustPressed(EKeys::Escape) || PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Right);
        if(bPauseOpen) { if(bPausePressed) ClosePause(); }
        else if(bPausePressed && CanPause()) ShowPause();
    }
    if(!bPauseOpen && !bTitleScene) UpdateTutorial();
    if(TitleTest().bOn) TickTitleTest();
#if !UE_BUILD_SHIPPING
    if(!PauseTestPoint.IsEmpty()) TickPauseTest();
    // Exercise real Slate button delegates, including page changes and the
    // paused-world -> gameplay transition that direct map-option tests missed.
    if(MenuTestPoint.IsEmpty() || FPlatformTime::Seconds()<MenuTestNext) return;
    MenuTestNext=FPlatformTime::Seconds()+.25;
    auto Check=[this](bool Passed,const TCHAR* What)
    {
        MenuTestFailures+=!Passed;
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_TEST %s: %s"),Passed?TEXT("PASS"):TEXT("FAIL"),What);
    };
    auto Click=[this,&Check](const TCHAR* Label)
    {
        auto Button=MenuButtons.FindRef(Label).Pin();
        Check(Button.IsValid(),Label);
        if(Button.IsValid()) Button->SimulateClick();
    };
    auto* PC=GetOwningPlayerController();
    if(MenuTestStage==0)
    {
        // (2026-12-03: Continue, New Game, Options, Dev Checkpoints, Quit Game; the docks behind, the title's own camera)
        Check(MenuWidget.IsValid() && PC && PC->IsPaused() && MenuButtons.Num()==(ChuckSave::Load()?5:4),TEXT("title pauses the fresh world"));
        Check(bTitleScene && TitleCamera.IsValid() && PC && PC->GetViewTarget()==TitleCamera.Get(),TEXT("title shows the docks through its own camera"));
        if(FParse::Param(FCommandLine::Get(),TEXT("MenuTestShot")) && !bMenuShot)
        {
            bMenuShot=true;FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir()/TEXT("Menu_Title.png"),true,false);MenuTestNext=FPlatformTime::Seconds()+1.5;return;
        }
        bMenuShot=false;
        Click(TEXT("Dev Checkpoints"));
    }
    else if(MenuTestStage==1)
    {
        // (2026-12-03) a page at a time: the first page's places, every page's tab and Back; every place on some page
        const TArray<FCheckPage> Pages=CheckpointPages();
        int32 Here=0; for(const auto& C:Pages[CheckpointPage].Columns) Here+=C.Num();
        Check(MenuWidget.IsValid() && MenuButtons.Num()==Here+Pages.Num()+1 && PC && PC->IsPaused(),TEXT("checkpoint page keeps the world paused"));
        { const auto* C=Cast<AChuckCharacter>(GetOwningPawn()); Check(C && C->IsTitlePosed() && C->IsLeaning(),TEXT("he leans on a wall of theirs, smoking")); }
        Check(CheckpointCount()==6+UE_ARRAY_COUNT(ChultPoints)+UE_ARRAY_COUNT(TemplePoints)+UE_ARRAY_COUNT(ShipPoints)+UE_ARRAY_COUNT(PhlegPoints)+UE_ARRAY_COUNT(FeyPoints)+(FeyMap::SpotCount()-FeyExtraFirst)+CitySpots().Num()+1+CabinSpots().Num()+Desert::Spots().Num()+2,TEXT("every checkpoint is on a page"));
        // -MenuTestShot: a picture of each page, held a moment each, before Back.
        if(FParse::Param(FCommandLine::Get(),TEXT("MenuTestShot")) && MenuShotPage<Pages.Num())
        {
            if(MenuShotPage!=CheckpointPage) ShowCheckpoints(MenuShotPage);
            FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir()/FString::Printf(TEXT("Menu_Checkpoints%d.png"),MenuShotPage),true,false);
            ++MenuShotPage; MenuTestNext=FPlatformTime::Seconds()+1.5; return;
        }
        Click(TEXT("Back"));
    }
    else if(MenuTestStage==2)
    {
        Check(MenuButtons.Num()==(ChuckSave::Load()?5:4),TEXT("Back returns to title"));
        if(MenuTestPoint==TEXT("NewGame")) { Click(TEXT("New Game")); ++MenuTestStage; }
        else Click(TEXT("Dev Checkpoints"));
    }
    else if(MenuTestStage==3)
    {
        const TCHAR* Label=MenuTestPoint==TEXT("SewerLongJump")?TEXT("Sewer Long Jump"):
            MenuTestPoint==TEXT("SewerJump")?TEXT("Sewer Jump"):
            MenuTestPoint==TEXT("Night")?TEXT("Waterdeep Night"):
            MenuTestPoint==TEXT("Pantry")?TEXT("Tavern Pantry"):
            *MenuTestPoint;
        for(const FChultPoint& Point:ChultPoints) if(MenuTestPoint==Point.Point) Label=Point.Label;
        for(const FChultPoint& Point:TemplePoints) if(MenuTestPoint==Point.Point) Label=Point.Label;
        for(const FChultPoint& Point:ShipPoints) if(MenuTestPoint==Point.Point) Label=Point.Label;
        for(const FChultPoint& Point:PhlegPoints) if(MenuTestPoint==Point.Point) Label=Point.Label;
        for(const FChultPoint& Point:FeyPoints) if(MenuTestPoint==Point.Point) Label=Point.Label;
        for(int32 I=0;I<FeyMap::SpotCount();++I) if(MenuTestPoint==FeyMap::Spot(I).Point) Label=FeyMap::Spot(I).Label;
        // (2026-12-03) its page first
        const TArray<FCheckPage> Pages=CheckpointPages();
        for(int32 P=0;P<Pages.Num();++P) for(const auto& C:Pages[P].Columns) for(const FCheckEntry& E:C) if(E.Label==Label && P!=CheckpointPage) ShowCheckpoints(P);
        Click(Label);
    }
    else if(MenuTestStage==4)
    {
        Check(MenuTestWorld.Get()==GetWorld(),TEXT("selection retains the loaded world"));
        Check(!MenuWidget.IsValid() && PC && !PC->IsPaused() && !PC->bShowMouseCursor && !PC->IsMoveInputIgnored(),TEXT("selection closes menu and resumes gameplay input"));
        Check(!bTitleScene && !TitleCamera.IsValid() && PC && PC->GetViewTarget()==GetOwningPawn(),TEXT("the title's camera gives way to Chuck's"));
        MenuTestNext=FPlatformTime::Seconds()+7.;
    }
    else if(MenuTestStage==5)
    {
        auto* C=Cast<AChuckCharacter>(GetOwningPawn());
        FVector ChultAt=FVector::ZeroVector,ChultRecovery=FVector::ZeroVector;float ChultYaw=0;
        bool bChult=ChultPoint(MenuTestPoint,ChultAt,ChultYaw,ChultRecovery);
        FVector ShipAt;float ShipYaw=0;
        if(ShipPoint(MenuTestPoint,ShipAt,ShipYaw))
        {
            bChult=true;ChultAt=ChultRecovery=ShipAt;ChultYaw=ShipYaw;   // (aboard, checked as Chult's points are)
            FVector Back; if(ShipRespawn(ShipAt,Back)) ChultRecovery=Back;   // (aloft, the ending's checkpoints: a death returns him to the deck)
        }
        if(PhlegPoint(MenuTestPoint,ShipAt,ShipYaw)) {bChult=true;ChultAt=ChultRecovery=ShipAt;ChultYaw=ShipYaw;}
        const FVector Expected=MenuTestPoint==TEXT("Sewer")?DockSewerStartLocation():
            MenuTestPoint==TEXT("SewerJump")?DockSewerCheckpointLocation():
            MenuTestPoint==TEXT("SewerLongJump")?DockSewerLeapCheckpointLocation():
            MenuTestPoint==TEXT("Pantry")?DockPantryStartLocation():bChult?ChultAt:AChuckCharacter::StartLocation();
        const FVector Recovery=bChult?ChultRecovery:Expected;
        if(C) UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_SPAWN point=%s actual=%s expected=%s distance=%.2f movement=%d possessed=%d"),
            *MenuTestPoint,*C->GetActorLocation().ToString(),*Expected.ToString(),FVector::Dist(C->GetActorLocation(),Expected),
            int32(C->GetCharacterMovement()->MovementMode),PC && PC->GetPawn()==C);
        Check(C && PC && PC->GetPawn()==C && C->GetCharacterMovement()->IsMovingOnGround() &&
            FVector::Dist(C->GetActorLocation(),Expected)<45.f,TEXT("chosen spawn settles on its floor and stays possessed"));
        Check(C && C->GetLandingRolls()==0,TEXT("checkpoint placement does not trigger a long-fall landing roll"));
        Check(C && FVector::Dist(C->GetAreaStartLocation(),Recovery)<1.f,TEXT("chosen location has the correct death recovery point"));
        if(bChult && ChultYaw>-900) Check(C && FMath::Abs(FMath::FindDeltaAngleDegrees(C->GetActorRotation().Yaw,ChultYaw))<25.f,TEXT("chosen Chult spawn faces its way on"));
        Check(GetWorld()->GetTimeSeconds()>5.f && MenuTestWorld.Get()==GetWorld(),TEXT("gameplay and region timers run after selection without reloading"));
        Check(HasExitedDockSewer()==(MenuTestPoint==TEXT("Night") || MenuTestPoint==TEXT("Pantry")),TEXT("destination has the expected morning or evening progression state"));
        // Outdoor sun/sky are intentionally disabled while the camera is in the
        // sewer, so the surface-lighting assertion is only valid above ground.
        if(!bChult && MenuTestPoint!=TEXT("Sewer") && MenuTestPoint!=TEXT("SewerJump") && MenuTestPoint!=TEXT("SewerLongJump"))
            Check(CheckDockReturn(GetWorld(),MenuTestPoint==TEXT("Night") || MenuTestPoint==TEXT("Pantry")),TEXT("surface doors, hatch and lighting match the destination"));
        const FString Folder=FPaths::ScreenShotDir()/TEXT("MenuStarts");
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/MenuTestPoint+TEXT(".png"),true,false);
        MenuTestNext=FPlatformTime::Seconds()+.5;
    }
    else if(MenuTestStage==6 && MenuTestPoint==TEXT("SewerLongJump"))
    {
        auto* C=Cast<AChuckCharacter>(GetOwningPawn());
        if(C)
        {
            MenuTestFalls=C->GetFallDeaths();MenuTestRespawns=C->GetRespawns();
            C->ResetAtLocation(DockSewerPoint(DockSewerLeapRiftStart()+2)+FVector(0,0,35));
            C->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        }
        MenuTestNext=FPlatformTime::Seconds()+12.;
    }
    else if(MenuTestStage==7 && MenuTestPoint==TEXT("SewerLongJump"))
    {
        auto* C=Cast<AChuckCharacter>(GetOwningPawn());
        Check(C && C->GetFallDeaths()>MenuTestFalls && C->GetRespawns()>MenuTestRespawns &&
            C->GetCharacterMovement()->IsMovingOnGround() && !C->IsAstral() &&
            FVector::Dist(C->GetActorLocation(),DockSewerLeapCheckpointLocation())<45.f,
            TEXT("falling into the long jump returns to its local checkpoint"));
    }
    else
    {
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU_TEST_COMPLETE failures=%d point=%s"),MenuTestFailures,*MenuTestPoint);
        MenuTestPoint.Empty();
        FPlatformMisc::RequestExit(false);
        return;
    }
    ++MenuTestStage;
#endif
}

TSharedRef<SVerticalBox> ADockHUD::BeginMenu(bool bTitleLayout,float Width,float Shade)
{
    if(MenuWidget.IsValid() && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(MenuWidget.ToSharedRef());
    MenuButtons.Reset(); MenuFirst.Reset();
    TSharedRef<SVerticalBox> Rows=SNew(SVerticalBox);
    MenuRows=Rows;
    if(bTitleLayout)
    {
        // (2026-12-03) The title: the docks behind, held still, darkened from the left where the words stand (a shade
        // falling off to clear by the middle of the screen), the words left of centre and low, nothing in a box.
        if(!TitleShade)
        {
            constexpr int32 W=256;
            TitleShade=UTexture2D::CreateTransient(W,1,PF_B8G8R8A8);
            TitleShade->SRGB=false;
            FColor* Px=static_cast<FColor*>(TitleShade->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
            for(int32 X=0;X<W;++X) { const float T=X/float(W-1); Px[X]=FColor(4,3,7,uint8(255.f*FMath::Clamp(Shade*FMath::Pow(1.f-FMath::SmoothStep(.08f,.62f,T),1.3f),0.f,1.f))); }
            TitleShade->GetPlatformData()->Mips[0].BulkData.Unlock();
            TitleShade->UpdateResource();
            TitleShadeBrush=MakeShared<FSlateBrush>();
            TitleShadeBrush->SetResourceObject(TitleShade); TitleShadeBrush->ImageSize=FVector2D(W,1); TitleShadeBrush->DrawAs=ESlateBrushDrawType::Image;
        }
        MenuWidget=SNew(SOverlay)
            +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)[SNew(SImage).Image(TitleShadeBrush.Get())]
            +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(150.f,40.f,0.f,0.f))[SNew(SBox).WidthOverride(Width)[Rows]];
    }
    else
        MenuWidget=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.018f,.014f,.027f,Shade))
            .HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(SBox).WidthOverride(Width)[Rows]];
    return Rows;
}

void ADockHUD::EndMenu(bool bUIOnly)
{
    auto* PC=GetOwningPlayerController();
    if(!PC || !GEngine || !GEngine->GameViewport || !MenuWidget.IsValid()) return;
    GEngine->GameViewport->AddViewportWidgetContent(MenuWidget.ToSharedRef(),100);
    PC->SetPause(true); PC->bShowMouseCursor=true;
    const TSharedPtr<SButton> First=MenuFirst.Pin();
    if(bUIOnly) { FInputModeUIOnly Input; if(First.IsValid()) Input.SetWidgetToFocus(First); PC->SetInputMode(Input); }
    // (the pause menu: game and UI, so Esc / Start still reach this HUD to close it)
    else { FInputModeGameAndUI Input; if(First.IsValid()) Input.SetWidgetToFocus(First); Input.SetHideCursorDuringCapture(false); PC->SetInputMode(Input); }
    if(First.IsValid()) { FSlateApplication::Get().SetKeyboardFocus(First); FSlateApplication::Get().SetUserFocus(0,First); }
}

TSharedRef<SButton> ADockHUD::MenuEntry(const FString& Key,TAttribute<FText> Label,TFunction<FReply()> Action,int32 Size,bool bLeft)
{
    // Words only, no button frames: dim, and warm when pointed at or chosen by keys or a pad.
    TSharedRef<TWeakPtr<SButton>> Self=MakeShared<TWeakPtr<SButton>>();
    TSharedRef<SButton> Button=SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
        .HAlign(bLeft?HAlign_Left:HAlign_Center).ContentPadding(FMargin(bLeft?2.f:16.f,7.f))
        .OnClicked_Lambda(MoveTemp(Action))
        [SNew(STextBlock).Text(MoveTemp(Label)).Font(FCoreStyle::GetDefaultFontStyle("Regular",Size))
            .ShadowOffset(FVector2D(1.f,1.f)).ShadowColorAndOpacity(FLinearColor(0.f,0.f,0.f,.6f))
            .ColorAndOpacity_Lambda([Self]()
            {
                const TSharedPtr<SButton> B=Self->Pin();
                const bool bLit=B.IsValid() && (B->IsHovered() || B->HasKeyboardFocus() || B->HasUserFocus(0).IsSet());
                return FSlateColor(bLit?FLinearColor(1.f,.83f,.52f):FLinearColor(.82f,.8f,.76f,.86f));
            })];
    *Self=Button;
    MenuButtons.Add(Key,Button);
    if(!MenuFirst.IsValid()) MenuFirst=Button;
    return Button;
}

void ADockHUD::ShowMenu(bool Checkpoints)
{
    if(Checkpoints) { ShowCheckpoints(0); return; }
    auto* PC=GetOwningPlayerController();
    if(!PC || !GEngine || !GEngine->GameViewport) return;
    if(!bTitleScene) BeginTitleScene();
    TSharedRef<SVerticalBox> Rows=BeginMenu(true,760.f,.86f);
    // The name, large and thin, spaced wide; a hairline under it; the choices under that, smaller, in a column.
    Rows->AddSlot().AutoHeight().Padding(0,0,0,6)
        [SNew(STextBlock).Text(FText::FromString(TEXT("CHUCK"))).Font([](){FSlateFontInfo F=FCoreStyle::GetDefaultFontStyle("Light",112);F.LetterSpacing=300;return F;}())
        .ColorAndOpacity(FLinearColor(.94f,.91f,.85f)).ShadowOffset(FVector2D(2.f,3.f)).ShadowColorAndOpacity(FLinearColor(0.f,0.f,0.f,.55f))];
    Rows->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(6,0,0,46)
        [SNew(SBox).WidthOverride(340.f).HeightOverride(1.f)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.94f,.82f,.6f,.45f))]];
    auto Add=[&](const TCHAR* Label,TFunction<FReply()> Action){Rows->AddSlot().AutoHeight().Padding(0,1)[MenuEntry(Label,FText::FromString(Label),MoveTemp(Action),22,true)];};
    auto Start=[this](const TCHAR* Point)
    {
        // This world is fresh and paused. Reloading it destroys actors while the
        // prototype's shared timer manager still has callbacks for the old world.
        // (2026-12-30: but a region entered for the title's sake has changed the docks: then it is loaded again, StartFromTitle)
        StartFromTitle(Point);
        return FReply::Handled();
    };
    if(ChuckSave::Load())
        Add(TEXT("Continue"),[this]()
        {
            auto* Mode=GetWorld()->GetAuthGameMode<ADockGameMode>();
            if(!Mode || !Mode->ContinueFromSave()) return FReply::Handled();
            LeaveTitle();
            return FReply::Handled();
        });
    Add(TEXT("New Game"),[Start](){ADockEnding::Deaths=ADockEnding::Chests=0;return Start(TEXT("Waterdeep"));});
    Add(TEXT("Options"),[this](){ShowOptions(false);return FReply::Handled();});
    Add(TEXT("Dev Checkpoints"),[this](){ShowCheckpoints(CheckpointPage);return FReply::Handled();});
    Add(TEXT("Quit Game"),[this](){UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);return FReply::Handled();});
    EndMenu(true);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU page=title"));
}

void ADockHUD::ShowCheckpoints(int32 Page)
{
    auto* PC=GetOwningPlayerController();
    if(!PC || !GEngine || !GEngine->GameViewport) return;
    const TArray<FCheckPage> Pages=CheckpointPages();
    CheckpointPage=FMath::Clamp(Page,0,Pages.Num()-1);
    const FCheckPage& P=Pages[CheckpointPage];
    // As wide as its columns need (each 430 px: the longest names whole at this size), within the screen.
    TSharedRef<SVerticalBox> Rows=BeginMenu(false,FMath::Max(1100.f,430.f*P.Columns.Num()),.9f);
    Rows->AddSlot().AutoHeight().Padding(0,0,0,8)
        [SNew(STextBlock).Text(FText::FromString(TEXT("Dev Checkpoints"))).Font(FCoreStyle::GetDefaultFontStyle("Light",34)).Justification(ETextJustify::Center)
        .ColorAndOpacity(FLinearColor(.94f,.91f,.85f))];
    // the pages, across the top: this one lit
    TSharedRef<SHorizontalBox> Tabs=SNew(SHorizontalBox);
    Rows->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,18)[Tabs];
    TSharedPtr<SButton> Here;
    for(int32 I=0;I<Pages.Num();++I)
    {
        const FString Name=Pages[I].Name; const bool bHere=I==CheckpointPage;
        TSharedRef<SButton> Tab=MenuEntry(Name,FText::FromString(bHere?FString::Printf(TEXT("[ %s ]"),*Name):Name),[this,I](){ShowCheckpoints(I);return FReply::Handled();},17,false);
        Tabs->AddSlot().AutoWidth().Padding(6,0)[Tab];
        if(bHere) Here=Tab;
    }
    TSharedRef<SHorizontalBox> Columns=SNew(SHorizontalBox);
    Rows->AddSlot().AutoHeight()[Columns];
    TSharedPtr<SButton> FirstEntry;
    for(const TArray<FCheckEntry>& Col : P.Columns)
    {
        TSharedRef<SVerticalBox> Box=SNew(SVerticalBox);
        Columns->AddSlot().FillWidth(1.f).Padding(14,0)[Box];
        for(const FCheckEntry& E : Col)
        {
            const FString Point=E.Point;
            TSharedRef<SButton> B=MenuEntry(E.Label,FText::FromString(E.Label),[this,Point]()
            {
                StartFromTitle(Point);
                return FReply::Handled();
            },16,true);
            Box->AddSlot().AutoHeight().Padding(0,0)[B];
            if(!FirstEntry.IsValid()) FirstEntry=B;
        }
    }
    Rows->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,22,0,0)[MenuEntry(TEXT("Back"),FText::FromString(TEXT("Back")),[this](){ShowMenu(false);return FReply::Handled();},20,false)];
    // (keys and a pad start on this page's first place, the page's own tab just above it)
    MenuFirst=FirstEntry.IsValid()?FirstEntry:Here;
    EndMenu(true);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU page=checkpoints index=%d name=%s"),CheckpointPage,*P.Name);
}

void ADockHUD::ShowOptions(bool bFromPause)
{
    auto* PC=GetOwningPlayerController();
    if(!PC || !GEngine || !GEngine->GameViewport) return;
    TSharedRef<SVerticalBox> Rows=bFromPause?BeginMenu(false,560.f,.82f):BeginMenu(true,620.f,.86f);
    Rows->AddSlot().AutoHeight().Padding(0,0,0,26)
        [SNew(STextBlock).Text(FText::FromString(TEXT("Options"))).Font(FCoreStyle::GetDefaultFontStyle("Light",bFromPause?34:48))
        .Justification(bFromPause?ETextJustify::Center:ETextJustify::Left).ColorAndOpacity(FLinearColor(.94f,.91f,.85f))];
    const bool bLeft=!bFromPause;
    auto Toggle=[&](const TCHAR* Key,bool(*Get)(),void(*Set)(bool))
    {
        const FString Name=Key;
        Rows->AddSlot().AutoHeight().Padding(0,1)[MenuEntry(Name,TAttribute<FText>::CreateLambda([Name,Get](){return FText::FromString(FString::Printf(TEXT("%s:  %s"),*Name,Get()?TEXT("On"):TEXT("Off")));}),
            [Get,Set,Name]()
            {
                Set(!Get());
                UE_LOG(LogTemp,Display,TEXT("CHUCK_OPTIONS %s=%d"),*Name,Get()?1:0);
                return FReply::Handled();
            },20,bLeft)];
    };
    // (2027-01-01, the user: three amounts of it) Off, Essential, Full, each press the next
    Rows->AddSlot().AutoHeight().Padding(0,1)[MenuEntry(TEXT("Tutorial Text"),TAttribute<FText>::CreateLambda([](){return FText::FromString(FString::Printf(TEXT("Tutorial Text:  %s"),ChuckSettings::TutorialName()));}),
        []()
        {
            ChuckSettings::SetTutorialLevel((ChuckSettings::TutorialLevel()+1)%3);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_OPTIONS Tutorial Text=%s"),ChuckSettings::TutorialName());
            return FReply::Handled();
        },20,bLeft)];
    Toggle(TEXT("Subtitles"),&ChuckSettings::Subtitles,&ChuckSettings::SetSubtitles);
    Toggle(TEXT("Guide Lights"),&ChuckSettings::GuideLights,&ChuckSettings::SetGuideLights);
    auto Volume=[&](const TCHAR* Key,float(*Get)(),void(*Set)(float,bool))
    {
        const FString Name=Key;
        Rows->AddSlot().AutoHeight().Padding(bLeft?2.f:16.f,12,0,0)
            [SNew(STextBlock).Text_Lambda([Name,Get](){return FText::FromString(FString::Printf(TEXT("%s:  %d%%"),*Name,FMath::RoundToInt(Get()*100.f)));})
            .Font(FCoreStyle::GetDefaultFontStyle("Regular",20)).ColorAndOpacity(FLinearColor(.82f,.8f,.76f,.86f))
            .Justification(bLeft?ETextJustify::Left:ETextJustify::Center)];
        Rows->AddSlot().AutoHeight().Padding(bLeft?0.f:40.f,4,bLeft?180.f:40.f,6)
            [SNew(SSlider).Value_Lambda([Get](){return Get();}).StepSize(.05f).RequiresControllerLock(false).IsFocusable(true)
            .SliderBarColor(FLinearColor(.5f,.47f,.42f,.8f)).SliderHandleColor(FLinearColor(1.f,.83f,.52f))
            .OnValueChanged_Lambda([Set](float V){Set(V,false);})
            .OnMouseCaptureEnd_Lambda([](){ChuckSettings::Save();})
            .OnControllerCaptureEnd_Lambda([](){ChuckSettings::Save();})];
    };
    Volume(TEXT("Music Volume"),&ChuckSettings::MusicVolume,&ChuckSettings::SetMusicVolume);
    Volume(TEXT("Game Volume"),&ChuckSettings::GameVolume,&ChuckSettings::SetGameVolume);
    Rows->AddSlot().AutoHeight().Padding(0,24,0,0)[MenuEntry(TEXT("Back"),FText::FromString(TEXT("Back")),[this,bFromPause]()
    {
        ChuckSettings::Save();   // (a volume changed with the keys or a pad: kept on leaving)
        if(bFromPause) ShowPause(); else ShowMenu(false);
        return FReply::Handled();
    },20,bLeft)];
    EndMenu(!bFromPause);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU page=options from=%s"),bFromPause?TEXT("pause"):TEXT("title"));
}

void ADockHUD::Hush(bool bOn)
{
    // The region is let run a moment under the dark, to come to rest: not heard doing it. (Not nothing at all: a sound at nothing is
    // stopped for good, and the region's music would not be there when he goes on.)
    if(bOn==bTitleHushed) return;
    bTitleHushed=bOn;
    if(FAudioDeviceHandle Device=GetWorld()->GetAudioDevice()) Device->SetTransientPrimaryVolume(bOn?.003f:1.f);
}

void ADockHUD::BeginTitleScene()
{
    // (2026-12-30, the user: "have Chuck doing his lean while smoking idle animation for the start screen but against a wall for
    // the area the player is currently in") The world is taken to the save's checkpoint (none: the docks as a new game finds
    // them), Chuck set against a wall near it (TitleScene.h), smoking, and then held still but for him, the weather, fires and
    // water. It comes up out of the dark once that is done; the choices are there from the first. (Until then, 2026-12-03, it
    // was always the docks, with him small at the pier's end.) The title track is the user's to give (/Game/Art/Audio/SW_Title).
    bTitleScene=true; TitleClock=0.f; TitleStage=ETitle::Dark; TitleFrames=0; TitleCover=1.f; TitlePoint=TEXT("Waterdeep");
    const UChuckSaveGame* Save=ChuckSave::Load(); FString Asked;
    if(Save && MenuTestPoint.IsEmpty()) TitlePoint=TitleScene::Stand(Save->Point);
    if(FParse::Value(FCommandLine::Get(),TEXT("-TitlePoint="),Asked)) TitlePoint=Asked;
    if(!PauseTestPoint.IsEmpty()) TitlePoint=TEXT("Waterdeep");
    SetTickableWhenPaused(true);
    if(GEngine && GEngine->GameViewport && !TitleCoverWidget.IsValid())
    {
        TWeakObjectPtr<ADockHUD> Me(this);
        TitleCoverWidget=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).Visibility(EVisibility::HitTestInvisible)
            .BorderBackgroundColor_Lambda([Me](){return FSlateColor(FLinearColor(.006f,.005f,.01f,Me.IsValid()?FMath::SmoothStep(0.f,1.f,Me->TitleCover):0.f));});
        GEngine->GameViewport->AddViewportWidgetContent(TitleCoverWidget.ToSharedRef(),90);   // (under the menu's words)
    }
    if(auto* PC=GetOwningPlayerController())
    {
        FActorSpawnParameters Params; Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const APawn* P=PC->GetPawn(); const FVector Near=P?P->GetActorLocation():FVector::ZeroVector;
        if(ACameraActor* Cam=GetWorld()->SpawnActor<ACameraActor>(Near+FVector(200.f,0.f,60.f),FRotator(-5.f,180.f,0.f),Params))
        {
            Cam->GetCameraComponent()->SetFieldOfView(TitleScene::Fov);
            Cam->GetCameraComponent()->bConstrainAspectRatio=false;
            TitleCamera=Cam;
            PC->SetViewTarget(Cam);
        }
    }
    ChuckSettings::Apply();
    UE_LOG(LogTemp,Display,TEXT("CHUCK_TITLE_SCENE camera=%d point=%s save=%s"),TitleCamera.IsValid()?1:0,*TitlePoint,Save?*Save->Point:TEXT("-"));
}

void ADockHUD::TickTitleScene(float DeltaSeconds)
{
    if(!bTitleScene) return;
    const float Dt=FMath::Min(DeltaSeconds,.1f);
    auto* PC=GetOwningPlayerController(); auto* C=PC?Cast<AChuckCharacter>(PC->GetPawn()):nullptr; ACameraActor* Cam=TitleCamera.Get();
    const auto Spot=[this](){TitleScene::FSpot S;S.At=TitleAt;S.Yaw=TitleSpot[0];S.Angle=TitleSpot[1];S.Dist=TitleSpot[2];S.Height=TitleSpot[3];S.Fill=TitleSpot[4];S.bLean=bTitleLean;return S;};
    if(TitleStage==ETitle::Dark)
    {
        if(++TitleFrames<4 || !C) return;   // (the words are on the screen before the region is built)
        const bool bAsOpened=TitlePoint==TEXT("Waterdeep");
        auto* Mode=GetWorld()->GetAuthGameMode<ADockGameMode>();
        if(!bAsOpened)
        {
            Hush(true);
            if(!Mode || !Mode->StartFromMenu(TitlePoint)) { UE_LOG(LogTemp,Warning,TEXT("CHUCK_TITLE_NO_START %s"),*TitlePoint); TitlePoint=TEXT("Waterdeep"); }
            else if(const UChuckSaveGame* Save=ChuckSave::Load()) if(Save->bEvening) MarkDockSewerExited();
        }
        if(auto* Ground=C->GetCharacterMovement()) Ground->StopMovementImmediately();
        const TitleScene::FSpot S=TitleScene::Find(C,TitlePoint);
        TitleAt=S.At; TitleSpot[0]=S.Yaw; TitleSpot[1]=S.Angle; TitleSpot[2]=S.Dist; TitleSpot[3]=S.Height; TitleSpot[4]=S.Fill; TitleScene::Light(Cam,S); bTitleLean=S.bLean;
        C->BeginTitlePose(S.At,S.Yaw,S.bLean);
        TitleSettle=MenuTestPoint.IsEmpty()?(bAsOpened?.6f:4.f):0.f; TitleStage=ETitle::Settle;
        UE_LOG(LogTemp,Display,TEXT("CHUCK_TITLE_PLACED point=%s lean=%d at=%s"),*TitlePoint,bTitleLean,*S.At.ToCompactString());
    }
    if(TitleStage==ETitle::Settle)
    {
        TitleSettle-=Dt;
        if(C && !C->IsTitlePosed()) C->BeginTitlePose(TitleAt,TitleSpot[0],bTitleLean);   // (something at the checkpoint took him up)
        if(PC && Cam && PC->GetViewTarget()!=Cam) PC->SetViewTarget(Cam);
        if(TitleSettle>0.f) { if(PC && PC->IsPaused()) PC->SetPause(false); }
        else
        {
            if(PC) PC->SetPause(true);
            Hush(false); TitleScene::Liven(GetWorld(),true); TitleStage=ETitle::Held; TitleClock=0.f;
            if(USoundBase* Track=Cast<USoundBase>(StaticLoadObject(USoundBase::StaticClass(),nullptr,TEXT("/Game/Art/Audio/SW_Title.SW_Title"),nullptr,LOAD_NoWarn|LOAD_Quiet)))
            {
                TitleMusic=UGameplayStatics::CreateSound2D(this,Track,1.f,1.f,0.f,nullptr,false,false);
                if(TitleMusic) { TitleMusic->bIsUISound=true; TitleMusic->FadeIn(2.5f); }   // (a UI sound: it plays on while the world is held)
            }
            UE_LOG(LogTemp,Display,TEXT("CHUCK_TITLE_HELD point=%s lean=%d music=%d"),*TitlePoint,bTitleLean,TitleMusic?1:0);
        }
    }
    if(TitleStage==ETitle::Held)
    {
        TitleClock+=Dt; TitleCover=FMath::Max(0.f,TitleCover-Dt/1.4f);
        // The world is held, not its clock: the water, the leaves and his smoke go by it.
        if(PC && PC->IsPaused()) GetWorld()->TimeSeconds+=Dt;
    }
    if(Cam)
    {
        // there and back over TitleDrift seconds, easing at each end
        FVector Eye; FRotator Aim; TitleScene::Lens(Spot(),.5f-.5f*FMath::Cos(2.f*PI*TitleClock/TitleDrift),Eye,Aim);
        Cam->SetActorLocationAndRotation(Eye,Aim);
    }
}

bool ADockHUD::StartFromTitle(const FString& Point)
{
    auto* Mode=GetWorld()->GetAuthGameMode<ADockGameMode>();
    if(!Mode) return false;
    const bool bAsOpened=!bTitleScene || TitlePoint==TEXT("Waterdeep") || (TitleStage==ETitle::Dark && TitleFrames<4);
    if(bAsOpened || Point==TitlePoint)
    {
        if(!Mode->StartFromMenu(Point)) return false;
        LeaveTitle(); return true;
    }
    UE_LOG(LogTemp,Display,TEXT("CHUCK_TITLE_RELOAD from=%s to=%s"),*TitlePoint,*Point);
    LeaveTitle();
    if(auto* PC=GetOwningPlayerController()) if(PC->PlayerCameraManager) PC->PlayerCameraManager->SetManualCameraFade(1.f,FLinearColor::Black,false);
    if(GEngine && GEngine->GameViewport) GEngine->GameViewport->SetSuppressTransitionMessage(true);
    UGameplayStatics::OpenLevel(GetWorld(),FName(*UGameplayStatics::GetCurrentLevelName(this,true)),true,FString::Printf(TEXT("ChuckStart=%s"),*Point));
    return true;
}

void ADockHUD::LeaveTitle()
{
    if(MenuWidget.IsValid() && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(MenuWidget.ToSharedRef());
    MenuWidget.Reset(); MenuButtons.Reset(); MenuRows.Reset(); MenuFirst.Reset();
    auto* PC=GetOwningPlayerController();
    if(bTitleScene)
    {
        bTitleScene=false; Hush(false);
        if(TitleCoverWidget.IsValid() && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(TitleCoverWidget.ToSharedRef());
        TitleCoverWidget.Reset();
        TitleScene::Liven(GetWorld(),false);
        if(TitleMusic) { TitleMusic->FadeOut(1.2f,0.f); TitleMusic=nullptr; }
        if(auto* C=PC?Cast<AChuckCharacter>(PC->GetPawn()):nullptr) { C->EndTitlePose(); if(!C->IsInFallCutscene()) PC->SetViewTarget(C); }
        if(ACameraActor* Cam=TitleCamera.Get()) Cam->Destroy();
        TitleCamera.Reset();
        if(PauseTestPoint.IsEmpty() && MenuTestPoint.IsEmpty() && !TitleTest().bOn) SetTickableWhenPaused(false);
    }
    if(PC) { PC->SetPause(false); PC->bShowMouseCursor=false; PC->SetInputMode(FInputModeGameOnly()); }
    UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU page=closed from=title"));
}

bool ADockHUD::CanPause() const
{
    const auto* PC=GetOwningPlayerController();
    const auto* C=Cast<AChuckCharacter>(GetOwningPawn());
    if(!PC || !C || MenuWidget.IsValid() || PC->IsPaused()) return false;
    // Esc skips cutscenes and ends the demo: only in play, his own camera on him.
    if(C->HasDemoEnded() || C->IsInFallCutscene() || AShipEscape::IsLetterboxed(GetWorld())) return false;
    if(PC->GetViewTarget()!=C) return false;
    // Scripted verification runs keep Esc for their own cutscene checks.
    if(PauseTestPoint.IsEmpty() && FString(FCommandLine::Get()).Contains(TEXT("-Chuck"))) return false;
    return true;
}

void ADockHUD::ShowPause()
{
    auto* PC=GetOwningPlayerController();
    if(!PC || !GEngine || !GEngine->GameViewport) return;
    TSharedRef<SVerticalBox> Rows=BeginMenu(false,420.f,.82f);
    Rows->AddSlot().AutoHeight().Padding(0,0,0,26)
        [SNew(STextBlock).Text(FText::FromString(TEXT("Paused"))).Font(FCoreStyle::GetDefaultFontStyle("Light",40)).Justification(ETextJustify::Center)
        .ColorAndOpacity(FLinearColor(.94f,.91f,.85f))];
    auto Add=[&](const TCHAR* Label,TFunction<FReply()> Action){Rows->AddSlot().AutoHeight().Padding(0,1)[MenuEntry(Label,FText::FromString(Label),MoveTemp(Action),22,false)];};
    Add(TEXT("Resume"),[this](){ClosePause();return FReply::Handled();});
    Add(TEXT("Save Game"),[this]()
    {
        auto* Mode=GetWorld()->GetAuthGameMode<ADockGameMode>();
        FString Label;
        const bool bSaved=Mode && Mode->SaveGame(&Label);
        if(PauseStatus.IsValid()) PauseStatus->SetText(FText::FromString(bSaved ? FString::Printf(TEXT("Saved: %s"),*Label) : FString(TEXT("Could not save"))));
        return FReply::Handled();
    });
    Add(TEXT("Options"),[this](){ShowOptions(true);return FReply::Handled();});
    Add(TEXT("Quit Game"),[this](){UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);return FReply::Handled();});
    FString Last;
    if(const UChuckSaveGame* Save=ChuckSave::Load()) Last=FString::Printf(TEXT("Last save: %s"),*Save->Label);
    Rows->AddSlot().AutoHeight().Padding(0,18,0,0)
        [SAssignNew(PauseStatus,STextBlock).Text(FText::FromString(Last)).Justification(ETextJustify::Center)
        .Font(FCoreStyle::GetDefaultFontStyle("Regular",15)).ColorAndOpacity(FLinearColor(.8f,.78f,.84f))];
    bPauseOpen=true;
    SetTickableWhenPaused(true);
    EndMenu(false);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU page=pause"));
}

void ADockHUD::ClosePause()
{
    auto* PC=GetOwningPlayerController();
    if(MenuWidget.IsValid() && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(MenuWidget.ToSharedRef());
    MenuWidget.Reset(); MenuButtons.Reset(); PauseStatus.Reset(); MenuRows.Reset(); MenuFirst.Reset();
    bPauseOpen=false;
    ChuckSettings::Save();
    if(PauseTestPoint.IsEmpty()) SetTickableWhenPaused(false);
    if(PC) { PC->SetPause(false); PC->bShowMouseCursor=false; PC->SetInputMode(FInputModeGameOnly()); }
    UE_LOG(LogTemp,Display,TEXT("CHUCK_MENU page=closed"));
}

/** The long track playing now, whichever region's. */
static FString TitleTune(const UWorld* World)
{
    for(TObjectIterator<UAudioComponent> It; It; ++It) if(It->GetWorld()==World && It->IsPlaying() && It->Sound && It->Sound->GetName().StartsWith(TEXT("SW_")) && It->Sound->GetDuration()>25.f) return It->Sound->GetName();
    return FString();
}

void ADockHUD::TickTitleTest()
{
    FTitleTest& T=TitleTest(); const double Now=FPlatformTime::Seconds();
    if(T.Began==0) T.Began=Now;
    { static FString Was=TEXT("?"); const FString Is=TitleTune(GetWorld()); if(Is!=Was) { Was=Is; UE_LOG(LogTemp,Display,TEXT("CHUCK_TITLE_TUNE %s stage=%d title=%d paused=%d"),*Is,T.Stage,int32(TitleStage),GetWorld()->IsPaused()); } }
    if(Now<T.Next || T.Stage<1 || T.Stage>4) return;
    T.Next=Now+.1;
    auto* PC=GetOwningPlayerController(); auto* C=Cast<AChuckCharacter>(GetOwningPawn()); if(!PC || !C) return;
    const auto Check=[&T](bool bOk,const FString& What){ T.Failures+=!bOk; UE_LOG(LogTemp,Display,TEXT("CHUCK_TITLE_CHECK %s ok=%d"),*What,bOk?1:0); };
    if(T.Stage==1)
    {
        if(TitleStage!=ETitle::Held || TitleCover>0.f) { if(Now-T.Began>90.) { Check(false,TEXT("the title comes up")); T.Stage=4; } return; }
        Check(MenuWidget.IsValid() && PC->IsPaused() && MenuButtons.Contains(TEXT("Continue")),TEXT("the title is up, the world held, Continue offered"));
        Check(TitlePoint==TitleScene::Stand(T.Point),FString::Printf(TEXT("it stands at %s"),*TitlePoint));
        T.Clip=C->GetClipTime(); T.Seen=GetWorld()->GetTimeSeconds(); T.Breaths=C->GetIdleSmokes(); T.Home=C->GetActorLocation(); T.Stage=2; T.Next=Now+3.; return;
    }
    if(T.Stage==2)
    {
        Check(C->IsTitlePosed() && C->IsIdleSmoking() && C->GetClipTime()-T.Clip>1.5f && GetWorld()->GetTimeSeconds()-T.Seen>1.5,FString::Printf(TEXT("he smokes on (%.1f s of it), lean=%d"),C->GetClipTime()-T.Clip,C->IsLeaning()));
        Check(C->IsLeaning()==bTitleLean && FVector::Dist(C->GetActorLocation(),T.Home)<.5f && FVector::Dist(C->GetActorLocation(),TitleAt)<2.f,TEXT("where he was set"));
        { FHitResult H; FCollisionQueryParams Q(TEXT("TitleSeen"),true,C); const FVector Eye=TitleCamera.IsValid()?TitleCamera->GetActorLocation():FVector::ZeroVector; Check(!GetWorld()->LineTraceSingleByChannel(H,Eye,C->GetActorLocation()+FVector(0,0,10),ECC_Visibility,Q),TEXT("nothing between him and the camera")); }
        FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir()/FString::Printf(TEXT("Title/Test_%s.png"),*T.Point),true,false);
        T.Stage=3; T.Next=Now+1.; return;
    }
    if(T.Stage==3)
    {
        const TCHAR* Key=T.Then==TEXT("NewGame")?TEXT("New Game"):TEXT("Continue"); T.Stage=4; T.Clicked=Now; T.Next=Now+(T.Then==TEXT("NewGame")?6.:4.);
        if(auto B=MenuButtons.FindRef(Key).Pin()) B->SimulateClick(); else Check(false,Key);
        return;
    }
    if(T.Then!=TEXT("NewGame") && !C->GetCharacterMovement()->IsMovingOnGround() && Now-T.Clicked<9.) return;   // (a rat at him, a start in the air)
    Check(!MenuWidget.IsValid() && !bTitleScene && !PC->IsPaused() && !C->IsTitlePosed() && !C->IsIdleSmoking() && PC->GetViewTarget()==C && !PC->IsMoveInputIgnored(),TEXT("play begins"));
    if(T.Then==TEXT("NewGame"))
    {
        Check(FVector::Dist(C->GetActorLocation(),AChuckCharacter::StartLocation())<60.f && !HasExitedDockSewer() && CheckDockReturn(GetWorld(),false),TEXT("a new game: the docks, in the morning"));
        Check(ADockEnding::Deaths==0 && ADockEnding::Chests==0,TEXT("nothing kept of the old one"));
    }
    else
    {
        FString Point,Label; if(auto* Mode=GetWorld()->GetAuthGameMode<ADockGameMode>()) Mode->CurrentSavePoint(Point,Label);
        Check(Point==T.Point && C->GetCigarettes()==4,FString::Printf(TEXT("continued at %s with its cigarettes"),*Point));
        Check(C->GetCharacterMovement()->IsMovingOnGround(),FString::Printf(TEXT("on his feet (mode=%d helpless=%d speed=%s at=%s)"),int32(C->GetCharacterMovement()->MovementMode),C->IsHelpless(),*C->GetVelocity().ToCompactString(),*C->GetActorLocation().ToCompactString()));
    }
    const FString Tune=TitleTune(GetWorld());
    Check(!Tune.IsEmpty(),FString::Printf(TEXT("the region's music plays (%s)"),*Tune));
    UE_LOG(LogTemp,Display,TEXT("CHUCK_TITLE_TEST failures=%d point=%s then=%s"),T.Failures,*T.Point,*T.Then);
    T.Stage=5; FPlatformMisc::RequestExitWithStatus(false,T.Failures?1:0);
}

void ADockHUD::TickPauseTest()
{
#if !UE_BUILD_SHIPPING
    if(FPlatformTime::Seconds()<PauseTestNext) return;
    PauseTestNext=FPlatformTime::Seconds()+.5;
    auto* PC=GetOwningPlayerController();
    auto* C=Cast<AChuckCharacter>(GetOwningPawn());
    auto* Mode=GetWorld()->GetAuthGameMode<ADockGameMode>();
    auto Check=[this](bool Passed,const TCHAR* What)
    {
        PauseTestFailures+=!Passed;
        UE_LOG(LogTemp,Display,TEXT("CHUCK_PAUSE_TEST %s: %s"),Passed?TEXT("PASS"):TEXT("FAIL"),What);
    };
    auto Press=[PC](){ if(PC) PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape,IE_Pressed,1)); };
    auto Click=[this,&Check](const TCHAR* Label)
    {
        auto Button=MenuButtons.FindRef(Label).Pin();
        Check(Button.IsValid(),Label);
        if(Button.IsValid()) Button->SimulateClick();
    };
    switch(PauseTestStage++)
    {
    case 0:
        if(PauseTestPoint!=TEXT("Waterdeep")) Check(Mode && Mode->StartFromMenu(PauseTestPoint),TEXT("the test checkpoint starts"));
        if(C) C->SetCigarettes(3);
        PauseTestNext=FPlatformTime::Seconds()+5.;
        break;
    case 1: Press(); break;
    case 2:
        Check(bPauseOpen && PC && PC->IsPaused() && MenuButtons.Num()==4,TEXT("Esc opens the pause menu and pauses the world"));
        Click(TEXT("Save Game"));
        break;
    case 3:
    {
        const UChuckSaveGame* Save=ChuckSave::Load();
        Check(Save!=nullptr,TEXT("Save Game writes the save"));
        UE_LOG(LogTemp,Display,TEXT("CHUCK_PAUSE_TEST saved=%s expected=%s"),Save?*Save->Point:TEXT("-"),*PauseTestPoint);
        Check(Save && Save->Point==PauseTestPoint && Save->Cigarettes==(C?C->GetCigarettes():-1),TEXT("the save holds this checkpoint and the cigarette count"));
        Check(bPauseOpen && PC && PC->IsPaused(),TEXT("saving keeps the menu open"));
        const FString Folder=FPaths::ScreenShotDir()/TEXT("Pause");
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/PauseTestPoint+TEXT("_menu.png"),true,false);
        break;
    }
    // (2026-12-03) the Options page: a setting turned off and on, the music's volume set and back, Back to the pause menu
    case 4: Click(TEXT("Options")); break;
    case 5:
        Check(bPauseOpen && PC && PC->IsPaused() && MenuButtons.Num()==4 && MenuButtons.Contains(TEXT("Tutorial Text")) && MenuButtons.Contains(TEXT("Subtitles")) && MenuButtons.Contains(TEXT("Guide Lights")),TEXT("Options shows the settings, the world still paused"));
        Click(TEXT("Subtitles"));
        break;
    case 6:
        Check(!ChuckSettings::Subtitles() && ChuckSettings::Tutorial() && ChuckSettings::GuideLights(),TEXT("Subtitles turns the subtitles off, and only them"));
        Click(TEXT("Subtitles"));
        ChuckSettings::SetMusicVolume(.4f,false); ChuckSettings::SetGameVolume(.7f,false); ChuckSettings::Apply();
        break;
    case 7:
    {
        Check(ChuckSettings::Subtitles(),TEXT("and on again"));
        // (the help text's three amounts, one press each: Essential, Full, Off and round again)
        bool bRound=ChuckSettings::TutorialLevel()==1;
        for(const int32 Want : {2,0,1}) { if(auto Button=MenuButtons.FindRef(TEXT("Tutorial Text")).Pin()) Button->SimulateClick(); bRound&=ChuckSettings::TutorialLevel()==Want && ChuckSettings::Tutorial()==(Want>0); }
        Check(bRound,TEXT("Tutorial Text goes round Off, Essential and Full"));
        UE_LOG(LogTemp,Display,TEXT("CHUCK_PAUSE_TEST volumes music=%.2f game=%.2f music_sounds=%d game_sounds=%d"),ChuckSettings::MusicClassVolume(),ChuckSettings::GameClassVolume(),ChuckSettings::MusicSounds(),ChuckSettings::GameSounds());
        Check(FMath::IsNearlyEqual(ChuckSettings::MusicClassVolume(),.4f) && FMath::IsNearlyEqual(ChuckSettings::GameClassVolume(),.7f) && ChuckSettings::MusicSounds()>0 && ChuckSettings::GameSounds()>0,TEXT("the music and game volumes reach their own sound classes"));
        ChuckSettings::SetMusicVolume(1.f,false); ChuckSettings::SetGameVolume(1.f,false);
        const FString Folder=FPaths::ScreenShotDir()/TEXT("Pause");
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/PauseTestPoint+TEXT("_options.png"),true,false);
        break;
    }
    case 8: Click(TEXT("Back")); break;
    case 9: Check(bPauseOpen && MenuButtons.Contains(TEXT("Resume")),TEXT("Back returns to the pause menu")); Click(TEXT("Resume")); break;
    case 10:
        Check(!bPauseOpen && PC && !PC->IsPaused() && !PC->bShowMouseCursor,TEXT("Resume closes the menu and resumes play"));
        Press();
        break;
    case 11: Check(bPauseOpen,TEXT("Esc opens it again")); Press(); break;
    case 12:
        Check(!bPauseOpen && PC && !PC->IsPaused(),TEXT("Esc closes it"));
        ShowMenu(false);   // the title, as on a fresh start
        break;
    case 13:
        Check(MenuButtons.Contains(TEXT("Continue")),TEXT("the title offers Continue"));
        if(C) C->SetCigarettes(0);   // a fresh start's count, which Continue restores
        Click(TEXT("Continue"));
        PauseTestNext=FPlatformTime::Seconds()+5.;
        break;
    case 14:
    {
        FString Point,Label;
        const bool bHere=Mode && Mode->CurrentSavePoint(Point,Label);
        Check(!MenuWidget.IsValid() && PC && !PC->IsPaused(),TEXT("Continue closes the title and plays"));
        Check(bHere && Point==PauseTestPoint && C && C->GetCharacterMovement()->IsMovingOnGround(),TEXT("Continue starts at the saved checkpoint, on its floor"));
        Check(C && C->GetCigarettes()==3,TEXT("Continue restores the cigarette count"));
        const FString Folder=FPaths::ScreenShotDir()/TEXT("Pause");
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/PauseTestPoint+TEXT("_continue.png"),true,false);
        PauseTestNext=FPlatformTime::Seconds()+1.;
        break;
    }
    default:
        IFileManager::Get().Delete(*ChuckSave::SlotPath());
        UE_LOG(LogTemp,Display,TEXT("CHUCK_PAUSE_TEST_COMPLETE failures=%d point=%s"),PauseTestFailures,*PauseTestPoint);
        PauseTestPoint.Empty();
        FPlatformMisc::RequestExit(false);
    }
#endif
}
