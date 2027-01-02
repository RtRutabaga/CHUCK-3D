#include "DockGameMode.h"
#include "DesertBlast.h"
#include "DesertTrio.h"
#include "DesertSetting.h"
#include "PhlegethosSetting.h"
#include "FeywildSetting.h"
#include "FeyMap.h"
#include "ShipSetting.h"
#include "ShipEscape.h"
#include "TempleSkeleton.h"
#include "TempleSanctumBattle.h"
#include "TempleSnake.h"
#include "ChultLanding.h"
#include "ChultBridge.h"
#include "ChultTemple.h"
#include "ChultTempleInterior.h"
#include "ChultCanopy.h"
#include "ChultRaptor.h"
#include "ChultTRex.h"
#include "ChultLife.h"
#include "ChultTiefling.h"
#include "DockSigns.h"
#include "ProceduralMeshComponent.h"
#include "DockSetting.h"
#include "DockSurface.h"
#include "DockPlaza.h"
#include "DockQuarter.h"
#include "DockMidday.h"
#include "DockEnding.h"
#include "DockSewer.h"
#include "SewerLife.h"
#include "SewerSlide.h"
#include "DockPantry.h"
#include "DockReturn.h"
#include "DockFire.h"
#include "DockTimber.h"
#include "GrassTuft.h"
#include "ClayJar.h"
#include "VaultCrates.h"
#include "CigarettePickup.h"
#include "ClayJarData.h"
#include "EngineUtils.h"
#include "EnemyRat.h"
#include "AstralSummon.h"
#include "DockNPC.h"
#include "GroomComponent.h"
#include "DockSubtitles.h"
#include "FeyZephyros.h"
#include "FeyTrio.h"
#include "CitySetting.h"
#include "CabinSetting.h"
#include "ChuckSettings.h"
#include "NPCVoiceData.h"
#include "Components/SkinnedMeshComponent.h"
#include "FeyDelights.h"

#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "TimerManager.h"
#include "ChuckCharacter.h"
#include "RenderCore.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ChuckAnimInstance.h"
#include "ChuckClipData.h"
#include "Misc/FileHelper.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "InfernalScriptData.h"
#include "Engine/Font.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"
#include "Styling/CoreStyle.h"
#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"
#include "HAL/FileManager.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "DynamicRHI.h"
#include "ShipCrew.h"
#include "ShipStorm.h"
#include "ShipEnding.h"
#include "CabinAwakening.h"

ADockGameMode::ADockGameMode()
{
    DefaultPawnClass = AChuckCharacter::StaticClass();
    HUDClass = ADockHUD::StaticClass();
    PrimaryActorTick.bCanEverTick = true;
}

namespace
{
    // The ship storm's music (user 2026-11-05: "have the music louder during storm and especially during intense storm"):
    // the other scores play at .45.
    constexpr float ShipStormMusicLevel = .75f, ShipIntenseMusicLevel = 1.f;
}

void NoteFirstDocks();
void ADockGameMode::StartPlay()
{
    UWorld* World = GetWorld();
    // Non-spatial background music, unaffected by Chuck's position or resets.
    auto* Music=LoadObject<USoundWave>(nullptr,IsWaterdeepReturn(World)?TEXT("/Game/Art/Audio/SW_WaterdeepNight.SW_WaterdeepNight"):TEXT("/Game/Art/Audio/SW_WaterdeepDocks.SW_WaterdeepDocks"));   // (2026-12-28, the user: the night track on the return)
    const bool TestMusic=FParse::Param(FCommandLine::Get(),TEXT("ChuckSmokeTest"));
    auto* MusicComponent=Music ? UGameplayStatics::CreateSound2D(World,Music,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    auto* SewerScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_Sewer.SW_Sewer"));
    auto* SewerScoreComponent=SewerScore ? UGameplayStatics::CreateSound2D(World,SewerScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    auto* NightScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_WaterdeepNight.SW_WaterdeepNight"));
    auto* NightComponent=NightScore ? UGameplayStatics::CreateSound2D(World,NightScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    // Chult's own score (the user's track), from the end of the fall on.
    auto* ChultScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_Chult.SW_Chult"));
    auto* ChultComponent=ChultScore ? UGameplayStatics::CreateSound2D(World,ChultScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    // Over the canyon bridge and beyond it, the user's second Chult track (2026-10-14).
    auto* BridgeScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_Chult2.SW_Chult2"));
    auto* BridgeComponent=BridgeScore ? UGameplayStatics::CreateSound2D(World,BridgeScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    // On the last stretch of road to the temple and round it, the user's third (2026-10-17).
    auto* TempleScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_Chult3.SW_Chult3"));
    auto* TempleComponent=TempleScore ? UGameplayStatics::CreateSound2D(World,TempleScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    // Inside the temple, from the sanctuary's cella down, the user's "temple" (2026-10-20).
    auto* InteriorScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_ChultTempleInterior.SW_ChultTempleInterior"));
    auto* InteriorComponent=InteriorScore ? UGameplayStatics::CreateSound2D(World,InteriorScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    // From the trap run's pits (Temple Pits) through the Astral wind, the user's "temple 2"; in the sanctum,
    // their boss battle (2026-10-23; ChultTempleInteriorMusicPart).
    auto* RunScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_ChultTemple2.SW_ChultTemple2"));
    auto* RunComponent=RunScore ? UGameplayStatics::CreateSound2D(World,RunScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    auto* BossScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_ChultTempleBoss.SW_ChultTempleBoss"));
    auto* BossComponent=BossScore ? UGameplayStatics::CreateSound2D(World,BossScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    // Aboard the pirate ship, the user's ship track (2026-11-02).
    auto* ShipScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_Ship.SW_Ship"));
    auto* ShipComponent=ShipScore ? UGameplayStatics::CreateSound2D(World,ShipScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    // On the weather deck, the user's concertina version of it (2026-11-02). It comes from the concertina player: a little
    // louder near him (UpdateMusicDuck), heard all over the deck, and only a little towards him, keeping the recording's
    // stereo: fully 2D within 2 m, blending towards 3D only out to 60 m (about a fifth of the way at the deck's far end).
    auto* ConcertinaScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_ShipConcertina.SW_ShipConcertina"));
    auto* ConcertinaComponent=ConcertinaScore ? UGameplayStatics::CreateSound2D(World,ConcertinaScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    if(ConcertinaComponent)
    {
        ConcertinaComponent->bAllowSpatialization=true;
        ConcertinaComponent->bOverrideAttenuation=true;
        FSoundAttenuationSettings& A=ConcertinaComponent->AttenuationOverrides;
        A.bAttenuate=false; A.bSpatialize=true; A.bAttenuateWithLPF=false; A.bEnableListenerFocus=false; A.bEnableOcclusion=false;
        A.NonSpatializedRadiusStart=6000.f; A.NonSpatializedRadiusEnd=200.f;
        A.NonSpatializedRadiusMode=ENonSpatializedRadiusSpeakerMapMode::Direct2D;
        A.StereoSpread=200.f;
        ConcertinaTrack=ConcertinaComponent;
    }
    // The ship's storm (2026-11-04): the user's storm track as it starts, then their intense storm track, looping, once it
    // has played through and the storm intensifies (ShipStorm.h). Heard everywhere aboard.
    auto* StormScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_ShipStorm.SW_ShipStorm"));
    auto* StormComponent=StormScore ? UGameplayStatics::CreateSound2D(World,StormScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    auto* IntenseScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_ShipStormIntense.SW_ShipStormIntense"));
    auto* IntenseComponent=IntenseScore ? UGameplayStatics::CreateSound2D(World,IntenseScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    StormTracks={StormComponent,IntenseComponent};
    // Phlegethos (2026-11-14; docs/regions/PHLEGETHOS.md): the user's Phlegethos track, looping, and their Phlegethos_2 "for
    // when things get more intense" from the ascent's foot on (PhlegethosIntense), crossfading, each keeping its place.
    auto* PhlegScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_Phlegethos.SW_Phlegethos"));
    auto* PhlegComponent=PhlegScore ? UGameplayStatics::CreateSound2D(World,PhlegScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    auto* Phleg2Score=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_Phlegethos2.SW_Phlegethos2"));
    auto* Phleg2Component=Phleg2Score ? UGameplayStatics::CreateSound2D(World,Phleg2Score,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    // The fortress encounter (2026-11-17): the user's "Ritual of the Broken Sun", looping, from the trio's entrance on.
    auto* Phleg3Score=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_PhlegFortressBattle.SW_PhlegFortressBattle"));
    auto* Phleg3Component=Phleg3Score ? UGameplayStatics::CreateSound2D(World,Phleg3Score,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    if(Phleg3Component)
    {
        // (2026-11-18) The river's surge and the sweep's end are timed to it: its place is followed from its playback
        // percent (bound before it first plays), and it pauses with the game (not a UI sound, as CreateSound2D makes it).
        Phleg3Component->bIsUISound=false;
        // (2026-12-05) Ducked under the rupture's voiced lines while the surge's many sounds play, it lost its voice to them
        // and came back 20 s on (CHUCK_PHLEG_BLEED_CLOCK_KEPT in the bleed trial): never the one given up.
        Phleg3Component->bOverridePriority=true; Phleg3Component->Priority=100.f;
        EncounterTrack=Phleg3Component; EncounterLength=Phleg3Score->Duration;
        Phleg3Component->OnAudioPlaybackPercentNative.AddWeakLambda(this,[this](const UAudioComponent*,const USoundWave* Wave,const float Percent){
            const float Length=Wave ? Wave->Duration : EncounterLength;
            if(Length<=0.f) return;
            const float At=Percent*Length;
            if(EncounterLast>=0.f && At+Length*.5f<EncounterLast) ++EncounterLoops;   // (round to its start again)
            EncounterLast=At; EncounterLength=Length;
            EncounterPos=EncounterLoops*static_cast<double>(Length)+At; EncounterHeardAt=FPlatformTime::Seconds();
        });
    }
    // The Feywild (2026-11-18; docs/regions/FEYWILD.md): the user's Feywild_main, looping.
    auto* FeyScore=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SW_FeywildMain.SW_FeywildMain"));
    auto* FeyComponent=FeyScore ? UGameplayStatics::CreateSound2D(World,FeyScore,1.f,1.f,0.f,nullptr,false,false) : nullptr;
    // (2026-11-19, stage 3) And by district: the user's dark (the Deepwood), open (Highmeadow, the Lily Mere) and maze tracks.
    auto FeyTrack=[World](const TCHAR* Path){auto* Score=LoadObject<USoundWave>(nullptr,Path);return Score ? UGameplayStatics::CreateSound2D(World,Score,1.f,1.f,0.f,nullptr,false,false) : nullptr;};
    auto* FeyDarkComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_FeywildDark.SW_FeywildDark"));
    auto* FeyOpenComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_FeywildOpen.SW_FeywildOpen"));
    auto* FeyMazeComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_FeywildMaze.SW_FeywildMaze"));
    // (2026-11-20, the user: "have main sound track areas alternate between the Main track and the Feywild_ track") Each
    // plays through, then crossfades into the other; where each has got to is followed from its playback percent.
    auto* FeyAltComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_FeywildAlt.SW_FeywildAlt"));
    // (2026-11-28, docs/regions/FEYWILD-DEEPWOOD-ROUTE.md; the user: Feywild_main with its alternate, and the user's
    // Feywild_densewood for the dense woods) The dense woods' two take turns the same way: the dense wood's own first, then
    // Feywild_main (its own copy, so each place keeps its own position in it).
    auto* FeyDenseComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_FeywildDense.SW_FeywildDense"));
    auto* FeyDenseMainComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_FeywildMain.SW_FeywildMain"));
    struct FFeyMain { float Percent[2]={0,0}; int32 Active=0; double SwitchedAt=-100; };
    auto FeyMainState=MakeShared<FFeyMain>(), FeyDenseState=MakeShared<FFeyMain>();
    for(int32 I=0;I<2;++I) if(UAudioComponent* Track=I?FeyAltComponent:FeyComponent)
        Track->OnAudioPlaybackPercentNative.AddWeakLambda(this,[FeyMainState,I](const UAudioComponent*,const USoundWave*,const float Percent){FeyMainState->Percent[I]=Percent;});
    for(int32 I=0;I<2;++I) if(UAudioComponent* Track=I?FeyDenseMainComponent:FeyDenseComponent)
        Track->OnAudioPlaybackPercentNative.AddWeakLambda(this,[FeyDenseState,I](const UAudioComponent*,const USoundWave*,const float Percent){FeyDenseState->Percent[I]=Percent;});
    // (2026-11-28) How loud each Feywild track is as heard, for the route walk's music audit (the user heard the Deepwood's
    // track go on through Dense Wood 2).
    {UAudioComponent* Loud[]={FeyComponent,FeyDarkComponent,FeyOpenComponent,FeyMazeComponent,FeyAltComponent,FeyDenseComponent,FeyDenseMainComponent};
    for(int32 I=0;I<7;++I) if(Loud[I]) Loud[I]->OnAudioSingleEnvelopeValueNative.AddWeakLambda(this,[I](const UAudioComponent*,const USoundWave*,const float V){ADockGameMode::FeyLoud[I]=V;ADockGameMode::FeyLoudAt[I]=FPlatformTime::Seconds();});}
    // The city (2026-12-08; docs/regions/CITY.md): the user's night, sewer and day tracks, looping, by part (CityMusicPart).
    auto* CityNightComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_CityNight.SW_CityNight"));
    auto* CitySewerComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_CitySewer.SW_CitySewer"));
    auto* CityDayComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_CityDay.SW_CityDay"));
    // (2026-12-14) The user's "Wizard's Tower in the Clouds", looping, up at Zephyros' tower (its platform and inside: Feywild
    // zone 5), and their cabin track, looping, at the cabin (70). (SW_CabinAwakened waits for the activation.)
    auto* FeyTowerComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_ZephyrosTowerClouds.SW_ZephyrosTowerClouds"));
    auto* CabinComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_Cabin.SW_Cabin"));
    if(CabinComponent) CabinComponent->OnAudioPlaybackPercentNative.AddWeakLambda(this,[](const UAudioComponent*,const USoundWave* Wave,const float Percent){ADockGameMode::CabinMusicAt=Wave?Percent*Wave->Duration:-1.f;ADockGameMode::CabinMusicStamp=FPlatformTime::Seconds();});
    // (2026-12-17) The desert: the user's arrival track, once, from the portal (DesertArrival.cpp) until it ends, then their desert
    // track, looping (80; 81 while the arrival's plays). And their trio encounter's track, looping, while it runs (82, 2026-12-25).
    auto* DesertArrivalComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_DesertArrival.SW_DesertArrival"));
    auto* DesertComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_Desert.SW_Desert"));
    auto* DesertTrioComponent=FeyTrack(TEXT("/Game/Art/Audio/SW_DesertTrio.SW_DesertTrio"));
    for(UAudioComponent* Track : {DesertArrivalComponent,DesertComponent,DesertTrioComponent}) if(Track) { Track->bOverridePriority=true; Track->Priority=100.f; }   // (as Phlegethos's fight: never dropped for a voice)
    DesertArrivalTrack=DesertArrivalComponent; DesertTrack=DesertComponent;
    MusicTracks={MusicComponent,SewerScoreComponent,NightComponent,ChultComponent,BridgeComponent,TempleComponent,InteriorComponent,RunComponent,BossComponent,ShipComponent,ConcertinaComponent,StormComponent,IntenseComponent,PhlegComponent,Phleg2Component,Phleg3Component,FeyComponent,FeyDarkComponent,FeyOpenComponent,FeyMazeComponent,FeyAltComponent,FeyDenseComponent,FeyDenseMainComponent,CityNightComponent,CitySewerComponent,CityDayComponent,FeyTowerComponent,CabinComponent,DesertArrivalComponent,DesertComponent,DesertTrioComponent};
    if(MusicComponent)
    {
        // Smoke runs start just before the end to exercise looping without a long wait.
        const float Start=TestMusic ? FMath::Max(0.f,Music->Duration-2.f) : 0.f;
        MusicComponent->FadeIn(1.5f,.45f,Start);
    }
    if(TestMusic)
    {
        FTimerHandle MusicCheck;
        TWeakObjectPtr<UAudioComponent> WeakMusic=MusicComponent;
        const bool LoopConfigured=Music && Music->bLooping;
        World->GetTimerManager().SetTimer(MusicCheck,[WeakMusic,LoopConfigured]()
        {
            const bool Playing=WeakMusic.IsValid() && WeakMusic->IsPlaying();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_CHECK failures=%d looping=%d playing_after_boundary=%d"),
                LoopConfigured && Playing ? 0 : 1,LoopConfigured,Playing);
        },6.f,false);
    }
    struct FMusicRegion { bool Underground=false; int32 Mode=0; double TempleLeft=-1e9; bool OnDeck=false, DeckPending=false; double PendingSince=0, StormStart=0; };
    auto Region=MakeShared<FMusicRegion>();
    FTimerHandle RegionTimer;
    World->GetTimerManager().SetTimer(RegionTimer,[World,Region,Docks=TWeakObjectPtr<UAudioComponent>(MusicComponent),Sewer=TWeakObjectPtr<UAudioComponent>(SewerScoreComponent),Night=TWeakObjectPtr<UAudioComponent>(NightComponent),Chult=TWeakObjectPtr<UAudioComponent>(ChultComponent),Bridge=TWeakObjectPtr<UAudioComponent>(BridgeComponent),Temple=TWeakObjectPtr<UAudioComponent>(TempleComponent),Interior=TWeakObjectPtr<UAudioComponent>(InteriorComponent),Run=TWeakObjectPtr<UAudioComponent>(RunComponent),Boss=TWeakObjectPtr<UAudioComponent>(BossComponent),Ship=TWeakObjectPtr<UAudioComponent>(ShipComponent),Concertina=TWeakObjectPtr<UAudioComponent>(ConcertinaComponent),StormMusic=TWeakObjectPtr<UAudioComponent>(StormComponent),IntenseMusic=TWeakObjectPtr<UAudioComponent>(IntenseComponent),Phleg=TWeakObjectPtr<UAudioComponent>(PhlegComponent),Phleg2=TWeakObjectPtr<UAudioComponent>(Phleg2Component),Phleg3=TWeakObjectPtr<UAudioComponent>(Phleg3Component),FeyMusic=TWeakObjectPtr<UAudioComponent>(FeyComponent),FeyDark=TWeakObjectPtr<UAudioComponent>(FeyDarkComponent),FeyOpen=TWeakObjectPtr<UAudioComponent>(FeyOpenComponent),FeyMaze=TWeakObjectPtr<UAudioComponent>(FeyMazeComponent),FeyAlt=TWeakObjectPtr<UAudioComponent>(FeyAltComponent),FeyDense=TWeakObjectPtr<UAudioComponent>(FeyDenseComponent),FeyDenseMain=TWeakObjectPtr<UAudioComponent>(FeyDenseMainComponent),CityNight=TWeakObjectPtr<UAudioComponent>(CityNightComponent),CitySewer=TWeakObjectPtr<UAudioComponent>(CitySewerComponent),CityDay=TWeakObjectPtr<UAudioComponent>(CityDayComponent),FeyTower=TWeakObjectPtr<UAudioComponent>(FeyTowerComponent),CabinMusic=TWeakObjectPtr<UAudioComponent>(CabinComponent),DesertArrival=TWeakObjectPtr<UAudioComponent>(DesertArrivalComponent),DesertMusic=TWeakObjectPtr<UAudioComponent>(DesertComponent),TrioMusic=TWeakObjectPtr<UAudioComponent>(DesertTrioComponent),FeyMainState,FeyDenseState,PhlegScore,Phleg2Score,Phleg3Score,IntenseScore,ConcertinaScore,SewerScore,NightScore,ChultScore,BridgeScore,TempleScore,InteriorScore,RunScore,BossScore,ShipScore,TestMusic,Self=TWeakObjectPtr<ADockGameMode>(this)](){
        auto* PC=World->GetFirstPlayerController();APawn* Pawn=PC?PC->GetPawn():nullptr;
        const auto* Chuck=Cast<AChuckCharacter>(Pawn);
        if(Chuck && (Chuck->IsInFallCutscene() || Chuck->HasDemoEnded() || Chuck->IsInCityThrow())) return;   // the scene's own score has taken over
        // Held silent (the Fireball, 2026-10-26): when it lifts, whatever plays where he is comes back in.
        // (2026-11-29) After every track was faded (a menu start, a cutscene), whatever plays where he is comes in again, even
        // in the zone it was last in (it went silent when the menu started him in the same Feywild district).
        if(Self.IsValid() && Self->bMusicFaded){Self->bMusicFaded=false;Region->Mode=-1;Self->MusicHoldUntil=FMath::Max(Self->MusicHoldUntil,double(World->GetTimeSeconds())+.25);}   // (once the fade is over: a track fading out cannot be brought up again)
        if(Self.IsValid() && World->GetTimeSeconds()<Self->MusicHoldUntil){Region->Mode=-1;return;}
        // In the Feywild: its main track (50); since stage 3 (2026-11-19) by district, the dark (51), open (52) and maze (53)
        // tracks, crossfading slowly, each keeping its place while another plays. In a threshold whatever plays goes on.
        if(Chuck && InFeywild(Chuck->GetActorLocation()))
        {
            const bool bFey=Region->Mode>=50 && Region->Mode<=55;
            int32 Zone=FeyMusicZone(Chuck->GetActorLocation());
            {   // (2026-12-14) up at Zephyros' tower: its platform, the tower and the cloud round them
                const FVector Lf=FeyLocal(Chuck->GetActorLocation());
                if(Lf.Z>FeyMap::TowerFoot()-700.f && FVector2D::Distance(FVector2D(Lf.X,Lf.Y),FeyMap::TowerHub())<6500.f) Zone=5;
            }
            if(Zone<0) { if(bFey) return; Zone=0; }
            // The main areas' two tracks take turns: near the end of the one playing, the other comes in from its start.
            const TWeakObjectPtr<UAudioComponent> MainTracks[]={FeyMusic,FeyAlt};
            if(Region->Mode==50 && MainTracks[1-FeyMainState->Active].IsValid() && FeyMainState->Percent[FeyMainState->Active]>.985f && FPlatformTime::Seconds()-FeyMainState->SwitchedAt>20.)
            {
                const int32 Next=1-FeyMainState->Active;
                if(MainTracks[FeyMainState->Active].IsValid()) MainTracks[FeyMainState->Active]->FadeOut(4.f,0.f);
                FeyMainState->Percent[Next]=0.f; MainTracks[Next]->FadeIn(4.f,.5f,0.f);
                FeyMainState->Active=Next; FeyMainState->SwitchedAt=FPlatformTime::Seconds();
                UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_FEY_MAIN track=%s"),Next?TEXT("alt"):TEXT("main"));
            }
            // (2026-12-02, the user: the dense wood's track did not loop; the main theme took over while he was still in the dense
            // wood) The dense woods no longer take turns with Feywild_main: their own track loops for as long as he is in one.
            if(Region->Mode==50+Zone) return;
            if(!bFey)
                for(const TWeakObjectPtr<UAudioComponent>& Track : {Docks,Sewer,Night,Chult,Bridge,Temple,Interior,Run,Boss,Ship,Concertina,StormMusic,IntenseMusic,Phleg,Phleg2,Phleg3})
                    if(Track.IsValid() && Track->IsPlaying()) Track->FadeOut(1.5f,0.f);
            const TWeakObjectPtr<UAudioComponent> FeyTracks[]={MainTracks[FeyMainState->Active].IsValid()?MainTracks[FeyMainState->Active]:FeyMusic,FeyDark,FeyOpen,FeyMaze,
                FeyDense,FeyTower};
            if(FeyDenseMain.IsValid() && FeyDenseMain->IsPlaying()) FeyDenseMain->FadeOut(4.f,0.f);   // (a save from before the change)
            if(CabinMusic.IsValid() && CabinMusic->IsPlaying()) CabinMusic->FadeOut(2.f,0.f);
            for(int32 I=0;I<6;++I)
            {
                const TWeakObjectPtr<UAudioComponent>& Track=FeyTracks[I];
                if(!Track.IsValid()) continue;
                if(I==Zone) { if(Track->IsPlaying()) Track->AdjustVolume(4.f,.5f); else Track->FadeIn(bFey?4.f:3.f,.5f); }
                else if(Track->IsPlaying()) Track->AdjustVolume(4.f,0.f);
            }
            Region->Mode=50+Zone; Region->Underground=false;
            if(Self.IsValid()) Self->MusicRegion=50+Zone;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_REGION feywild=1 zone=%d"),Zone);
            return;
        }
        // At the cabin (2026-12-13, 70): (2026-12-14) the user's cabin track, looping; everything else fades out.
        if(Chuck && InCabin(Chuck->GetActorLocation()))
        {
            // (2026-12-19, the user: two tracks over each other after the awakening) once it has begun, its own looping track
            // is the cabin's music (71): the cabin track stays out instead of coming back over it when the hold ends
            ACabinAwakening* Awake=ACabinAwakening::Get(World);
            const bool bAwake=Awake && (Awake->GetState()==ACabinAwakening::EState::Running || Awake->GetState()==ACabinAwakening::EState::Done);
            if(bAwake && Self.IsValid() && Self->IsDesertArrivalPlaying()) return;   // (through the portal: the arrival's scene has the music)
            if(Region->Mode==(bAwake?71:70)) { if(bAwake && !Awake->IsSongPlaying()) Awake->ResumeSong(); return; }
            if(Self.IsValid()) for(const TWeakObjectPtr<UAudioComponent>& Track : Self->MusicTracks) if(Track.IsValid() && (bAwake || Track!=CabinMusic) && Track->IsPlaying()) Track->FadeOut(2.5f,0.f);
            if(bAwake) Awake->ResumeSong();
            else if(CabinMusic.IsValid()) { if(CabinMusic->IsPlaying()) CabinMusic->AdjustVolume(3.f,.5f); else CabinMusic->FadeIn(3.f,.5f); }
            Region->Mode=bAwake?71:70; Region->Underground=false; if(Self.IsValid()) Self->MusicRegion=Region->Mode;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_REGION cabin=1 awake=%d"),bAwake?1:0);
            return;
        }
        // In the desert (2026-12-17): the arrival's track plays out (81), then the user's desert track, looping (80).
        if(Chuck && InDesert(Chuck->GetActorLocation()))
        {
            // (2026-12-18) only until he is out of the portal into the desert's sky: then the two cross (DesertArrived)
            const bool bArrived=!Self.IsValid() || Self->HasDesertArrived();
            if(!bArrived && DesertArrival.IsValid() && DesertArrival->IsPlaying()) { Region->Mode=81; if(Self.IsValid()) Self->MusicRegion=81; return; }
            // (2026-12-25) the last fight, from his setting foot on its floor until the blast: the user's trio track, looping (82)
            const ADesertTrio* Trio=ADesertTrio::Get(World);
            if(Trio && Trio->IsRunning() && TrioMusic.IsValid())
            {
                if(Region->Mode==82) return;
                if(Self.IsValid()) for(const TWeakObjectPtr<UAudioComponent>& Track : Self->MusicTracks) if(Track.IsValid() && Track!=TrioMusic && Track->IsPlaying()) Track->FadeOut(1.5f,0.f);
                TrioMusic->FadeIn(1.f,.5f,0.f);
                Region->Mode=82; Region->Underground=false; if(Self.IsValid()) Self->MusicRegion=82;
                UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_REGION desert_trio=1 score=1"));
                return;
            }
            if(Region->Mode==80) return;
            if(Self.IsValid()) for(const TWeakObjectPtr<UAudioComponent>& Track : Self->MusicTracks) if(Track.IsValid() && Track!=DesertMusic && Track->IsPlaying() && !(bArrived && Track==DesertArrival)) Track->FadeOut(2.f,0.f);
            if(DesertMusic.IsValid()) { if(DesertMusic->IsPlaying()) DesertMusic->AdjustVolume(3.f,.5f); else DesertMusic->FadeIn(Region->Mode==81?2.f:3.f,.5f); }
            Region->Mode=80; Region->Underground=false; if(Self.IsValid()) Self->MusicRegion=80;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_REGION desert=1 score=%d"),DesertMusic.IsValid());
            return;
        }
        // In the city (2026-12-08): the user's night (60), sewer (61) and day (62) tracks, each keeping its place while another
        // plays; every other track fades out on the way in.
        if(Chuck && InCity(Chuck->GetActorLocation()))
        {
            // (2026-12-13) and D6, the collided street (63): the Beholder fight's track, as the 2D game's City Day 6;
            // (2026-12-14, the user: "keep the normal day city soundtrack on during dinosaur encounter") the day city's own there
            const int32 Part=FMath::Clamp(CityMusicPart(Chuck->GetActorLocation()),0,2);
            if(Region->Mode==60+Part) return;
            const bool First=Region->Mode<60 || Region->Mode>63;
            const TWeakObjectPtr<UAudioComponent> CityTracks[]={CityNight,CitySewer,CityDay,Boss};
            if(First && Self.IsValid())
                for(const TWeakObjectPtr<UAudioComponent>& Track : Self->MusicTracks)
                    if(Track.IsValid() && Track->IsPlaying() && Track!=CityTracks[0] && Track!=CityTracks[1] && Track!=CityTracks[2] && Track!=CityTracks[3]) Track->FadeOut(1.5f,0.f);
            for(int32 I=0;I<4;++I)
            {
                const TWeakObjectPtr<UAudioComponent>& Track=CityTracks[I];
                if(!Track.IsValid()) continue;
                if(I==Part) { if(Track->IsPlaying()) Track->AdjustVolume(3.f,.5f); else Track->FadeIn(First?2.5f:3.f,.5f); }
                else if(Track->IsPlaying()) Track->AdjustVolume(3.f,0.f);
            }
            Region->Mode=60+Part; Region->Underground=false;
            if(Self.IsValid()) Self->MusicRegion=60+Part;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_REGION city=1 part=%d score=%d"),Part,CityTracks[Part].IsValid());
            return;
        }
        // In Phlegethos: its track (40), the intense one from the ascent on (41), the fortress encounter's from the trio's
        // entrance on (42, 2026-11-17).
        if(Chuck && InPhlegethos(Chuck->GetActorLocation()))
        {
            const int32 Want=PhlegethosBattleMusic(World,Chuck->GetActorLocation(),Region->Mode==42)&&Phleg3.IsValid()?42:PhlegethosIntense(Chuck->GetActorLocation(),Region->Mode==41)?41:40;
            if(Region->Mode==Want) return;
            const bool First=Region->Mode!=40 && Region->Mode!=41 && Region->Mode!=42;
            if(First)
                for(const TWeakObjectPtr<UAudioComponent>& Track : {Docks,Sewer,Night,Chult,Bridge,Temple,Interior,Run,Boss,Ship,Concertina,StormMusic,IntenseMusic})
                    if(Track.IsValid() && Track->IsPlaying()) Track->FadeOut(1.5f,0.f);
            const TWeakObjectPtr<UAudioComponent> In=Want==42?Phleg3:Want==41?Phleg2:Phleg;
            USoundWave* Score=Want==42?Phleg3Score:Want==41?Phleg2Score:PhlegScore;
            const float Level=Want==42?.6f:Want==41?.55f:.45f;
            // (Each keeps its place while another plays: the ones going out only fade down.)
            for(const TWeakObjectPtr<UAudioComponent>& Out : {Phleg,Phleg2,Phleg3}) if(Out!=In && Out.IsValid() && Out->IsPlaying()) Out->AdjustVolume(Want==42?1.5f:2.5f,0.f);
            if(In.IsValid())
            {
                if(In->IsPlaying()) In->AdjustVolume(Want==40?3.f:2.f,Level);
                else
                {
                    const bool Test=FParse::Param(FCommandLine::Get(),TEXT("ChuckPhlegethosMusicTest"));
                    In->FadeIn(First?3.f:Want==42?1.5f:2.f,Level,Test && Score?FMath::Max(0.f,Score->Duration-2.f):0.f);
                    FTimerHandle Check;
                    World->GetTimerManager().SetTimer(Check,[In,Score,Region,Want](){
                        if(Region->Mode!=Want) return;
                        const bool Loop=Score && Score->bLooping,Playing=In.IsValid() && In->IsPlaying();
                        UE_LOG(LogTemp,Display,TEXT("CHUCK_PHLEGETHOS_MUSIC_CHECK failures=%d looping=%d playing_after_boundary=%d"),!(Loop&&Playing),Loop,Playing);
                    },6.f,false);
                }
            }
            Region->Mode=Want; Region->Underground=false;
            if(Self.IsValid()) Self->MusicRegion=Want;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_REGION phlegethos=1 intense=%d battle=%d"),Want==41,Want==42);
            return;
        }
        // Aboard the ship (2026-11-01; docs/regions/SHIP.md): every other score fades out and the user's ship track
        // (2026-11-02) comes in, looping, under the sea and the timbers (ShipSetting.cpp). The escape's arrival brings it
        // in as he crawls through the masonry, as the 2D escape starts the ship's music. On the weather deck (and the
        // quarterdeck and the rig) their concertina version plays instead (user 2026-11-02: "match the current part of the
        // song as close as possible"): each takes over from the other at the moment of the tune that sounds most like
        // where the other had got to (ShipScore::Matching), crossing over in a second and a half.
        if(Chuck && InShip(Chuck->GetActorLocation()))
        {
            using ::ShipScore::ETrack;
            // The storm (2026-11-04, user: "add this Ship_storm soundtrack for the storm starting, after the song plays have the
            // storm intensify and switch soundtrack to Ship_storm_intense. no concertina transition during storm"): from the
            // storm's start, wherever he is aboard, the storm track (31) and, from the storm's second part, the intense one
            // looping (32). Each is kept at the storm's own clock (a checkpoint or a test that jumps it brings it along).
            const AShipStorm* Storm=AShipStorm::Get(World);
            if(Storm && Storm->HasStarted() && StormMusic.IsValid())
            {
                const bool Intense=Storm->GetClock()>=Storm->GetIntenseAt() && IntenseMusic.IsValid();
                const int32 Want=Intense?32:31;
                const float Length=Intense && IntenseScore ? FMath::Max(IntenseScore->Duration,1.f) : 1e9f;
                const float Expect=Intense ? FMath::Fmod(Storm->GetClock()-Storm->GetIntenseAt(),Length) : Storm->GetClock();
                const double Now=World->GetAudioTimeSeconds();
                const TWeakObjectPtr<UAudioComponent> In=Intense?IntenseMusic:StormMusic,Out=Intense?StormMusic:IntenseMusic;
                if(Region->Mode!=Want)
                {
                    for(const TWeakObjectPtr<UAudioComponent>& Track : {Docks,Sewer,Night,Chult,Bridge,Temple,Interior,Run,Boss,Ship,Concertina})
                        if(Track.IsValid() && Track->IsPlaying()) Track->FadeOut(2.5f,0.f);
                    // (A slow crossfade from the storm track into the intense one; both louder than the ship's music,
                    // the intense one louder still: user 2026-11-05.)
                    const float Cross=Region->Mode==31?3.5f:2.5f;
                    if(Out.IsValid() && Out->IsPlaying()) Out->FadeOut(Cross,0.f);
                    In->FadeIn(Cross,Intense?ShipIntenseMusicLevel:ShipStormMusicLevel,Expect);
                    Region->StormStart=Now-Expect; Region->Mode=Want;
                    if(Self.IsValid()) Self->MusicRegion=Want;
                    UE_LOG(LogTemp,Display,TEXT("CHUCK_SHIP_STORM_MUSIC track=%s at_s=%.1f storm_s=%.1f"),Intense?TEXT("Intense"):TEXT("Storm"),Expect,Storm->GetClock());
                    return;
                }
                if(FMath::Abs(Now-Region->StormStart-Expect)>6.0 && (!Intense || (Expect>1.f && Expect<Length-2.f)))
                {
                    In->Stop(); In->FadeIn(.5f,Intense?ShipIntenseMusicLevel:ShipStormMusicLevel,Expect); Region->StormStart=Now-Expect;
                    UE_LOG(LogTemp,Display,TEXT("CHUCK_SHIP_STORM_MUSIC resync=1 at_s=%.1f"),Expect);
                }
                return;
            }
            if(Region->Mode==31 || Region->Mode==32)
            {
                // A calm (the menu's fresh start aboard): the storm's music goes and the ship's comes back.
                for(const TWeakObjectPtr<UAudioComponent>& Track : {StormMusic,IntenseMusic}) if(Track.IsValid() && Track->IsPlaying()) Track->FadeOut(1.5f,0.f);
                Region->Mode=-1;
            }
            const bool OnDeck=ShipSpaceAt(Chuck->GetActorLocation())==int32(EShipSpawn::Deck);
            const double Now=World->GetAudioTimeSeconds();
            auto Player=[&](ETrack T){ return T==ETrack::Ship?Ship:Concertina; };
            if(Concertina.IsValid()) Concertina->SetWorldLocation(::ShipScore::ConcertinaSource());
            if(Region->Mode!=30)
            {
                Region->Mode=30; Region->Underground=false; Region->OnDeck=OnDeck; Region->DeckPending=OnDeck;
                if(Self.IsValid()) Self->MusicRegion=30;
                for(const TWeakObjectPtr<UAudioComponent>& Track : {Docks,Sewer,Night,Chult,Bridge,Temple,Interior,Run,Boss})
                    if(Track.IsValid() && Track->IsPlaying()) Track->FadeOut(2.f,0.f);
                const ETrack Want=OnDeck && Concertina.IsValid()?ETrack::Concertina:ETrack::Ship;
                const TWeakObjectPtr<UAudioComponent> In=Player(Want),Other=Player(Want==ETrack::Ship?ETrack::Concertina:ETrack::Ship);
                if(Other.IsValid() && Other->IsPlaying()) Other->FadeOut(2.f,0.f);
                if(In.IsValid())
                {
                    if(In->IsPlaying()) In->AdjustVolume(2.5f,.45f);
                    else
                    {
                        // (The ship test starts it just before its end, to hear it loop.)
                        const bool Test=FParse::Param(FCommandLine::Get(),TEXT("ChuckShipTest"));
                        const float From=Test?FMath::Max(0.f,::ShipScore::Duration(Want)-2.f):0.f;
                        In->FadeIn(3.f,.45f,From);
                        ::ShipScore::Started(World,Want,From);   // the crew keep its beat (ShipCrew.h)
                        FTimerHandle Check;
                        World->GetTimerManager().SetTimer(Check,[In,ShipScore,ConcertinaScore,Region](){
                            if(Region->Mode!=30) return;
                            const bool Loop=ShipScore && ShipScore->bLooping && ConcertinaScore && ConcertinaScore->bLooping,Playing=In.IsValid() && In->IsPlaying();
                            UE_LOG(LogTemp,Display,TEXT("CHUCK_SHIP_MUSIC_CHECK failures=%d looping=%d playing_after_boundary=%d"),!(Loop&&Playing),Loop,Playing);
                        },6.f,false);
                    }
                }
                UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_REGION ship=1 score=%d concertina=%d deck=%d"),Ship.IsValid(),Concertina.IsValid(),OnDeck);
                return;
            }
            // Up through a hatch or down a ladder: once he has been on the other side of the deck for a moment.
            if(OnDeck!=Region->DeckPending){Region->DeckPending=OnDeck; Region->PendingSince=Now;}
            if(OnDeck==Region->OnDeck || Now-Region->PendingSince<.4 || !Concertina.IsValid() || !Ship.IsValid()) return;
            Region->OnDeck=OnDeck;
            const ETrack From=::ShipScore::Current(),To=OnDeck?ETrack::Concertina:ETrack::Ship;
            if(From==To) return;
            const float Was=::ShipScore::Position(World),At=::ShipScore::Matching(From,Was);
            Player(From)->FadeOut(2.f,0.f);
            Player(To)->FadeIn(1.5f,.45f,At);
            ::ShipScore::Started(World,To,At);
            if(Self.IsValid()) ++Self->ShipMusicSwitches;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SHIP_MUSIC_SWITCH to=%s from_s=%.2f at_s=%.2f beat_step=%.2f"),To==ETrack::Concertina?TEXT("Concertina"):TEXT("Ship"),Was,At,::ShipScore::LastBeatStep());
            return;
        }
        // In Chult (after the fall, or from its checkpoint): Waterdeep's scores
        // go and Chult's comes in, looping. There is no way back yet. Over the
        // canyon bridge and on its far side the second Chult score takes over;
        // the two cross-fade, each keeping its place while the other plays.
        if(Chuck && AChultLanding::Contains(Chuck->GetActorLocation()))
        {
            // Beyond the bridge, the temple's score from the road's last stretch on (ChultTemple.h).
            const FVector At=Chuck->GetActorLocation();
            // Inside: the interior's own score, "temple 2" from the pits on (7), the boss battle in the sanctum (8).
            const int32 Want=InChultTempleInterior(At,Region->Mode>=6?150.f:0.f)?6+ChultTempleInteriorMusicPart(At,Region->Mode>=6?Region->Mode-6:0):
                InChultBridgeMusicZone(At,Region->Mode>=4)?(InChultTempleMusicZone(At,Region->Mode==5)?5:4):3;
            if(Region->Mode==Want) return;
            if(Region->Mode<3)
                for(const TWeakObjectPtr<UAudioComponent>& Track : {Docks,Sewer,Night})
                    if(Track.IsValid() && Track->IsPlaying()) Track->FadeOut(1.5f,0.f);
            const bool First=Region->Mode<3;
            const double Now=World->GetTimeSeconds();
            if(Region->Mode==5) Region->TempleLeft=Now;
            Region->Mode=Want; Region->Underground=false;
            if(Self.IsValid()) Self->MusicRegion=Want;
            auto Bring=[World,Region,Want,First](const TWeakObjectPtr<UAudioComponent>& Track,USoundWave* Score,const TCHAR* Param,const TCHAR* Name,float From=0.f,float Fade=0.f)
            {
                if(!Track.IsValid()) return;
                if(Track->IsPlaying()) {Track->AdjustVolume(Fade>0?Fade:2.5f,.45f);return;}
                const bool Test=FParse::Param(FCommandLine::Get(),Param);
                Track->FadeIn(Fade>0?Fade:First?3.f:2.5f,.45f,Test && Score?FMath::Max(0.f,Score->Duration-2.f):From);
                FTimerHandle Check;
                World->GetTimerManager().SetTimer(Check,[Track,Score,Region,Want,Name](){
                    if(Region->Mode!=Want) return;   // left again before the check: faded on purpose
                    const bool Loop=Score && Score->bLooping,Playing=Track.IsValid() && Track->IsPlaying();
                    UE_LOG(LogTemp,Display,TEXT("%s failures=%d looping=%d playing_after_boundary=%d"),Name,!(Loop&&Playing),Loop,Playing);
                },6.f,false);
            };
            if(Want==5)
            {
                // Timed for the run up the road: from the top, its swell comes as
                // the temple comes into view. Back within a minute, it carries on
                // where it was; arriving any other way (a checkpoint, a long
                // absence), it starts again, from just before the swell if he is
                // already in sight of the temple.
                if(Temple.IsValid() && Temple->IsPlaying() && Now-Region->TempleLeft>60) Temple->Stop();
                const bool OnRoad=ChultTempleMusicRunIn(At);
                Bring(Temple,TempleScore,TEXT("ChuckTempleMusicTest"),TEXT("CHUCK_CHULT_TEMPLE_MUSIC_CHECK"),OnRoad?0.f:ChultTempleMusicSwell-1.5f,OnRoad?.25f:1.5f);
                UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_TEMPLE_START time=%.2f on_road=%d"),Now,OnRoad);
            }
            else if(Want==6) Bring(Interior,InteriorScore,TEXT("ChuckTempleInteriorMusicTest"),TEXT("CHUCK_CHULT_TEMPLE_INTERIOR_MUSIC_CHECK"));
            else if(Want==7) Bring(Run,RunScore,TEXT("ChuckTempleRunMusicTest"),TEXT("CHUCK_CHULT_TEMPLE_RUN_MUSIC_CHECK"));
            else if(Want==8) Bring(Boss,BossScore,TEXT("ChuckSanctumMusicTest"),TEXT("CHUCK_CHULT_TEMPLE_BOSS_MUSIC_CHECK"));
            else if(Want==4) Bring(Bridge,BridgeScore,TEXT("ChuckBridgeTest"),TEXT("CHUCK_CHULT_BRIDGE_MUSIC_CHECK"));
            else Bring(Chult,ChultScore,TEXT("ChuckChultTest"),TEXT("CHUCK_CHULT_MUSIC_CHECK"));
            const TWeakObjectPtr<UAudioComponent> Scores[]={Chult,Bridge,Temple,Interior,Run,Boss};
            for(int32 I=0;I<6;++I) if(I+3!=Want && Scores[I].IsValid() && Scores[I]->IsPlaying()) Scores[I]->AdjustVolume(2.5f,0.f);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_REGION chult=1 bridge=%d temple=%d interior=%d run=%d boss=%d score=%d"),Want==4,Want==5,Want==6,Want==7,Want==8,Scores[Want-3].IsValid());
            return;
        }
        const bool Below=Chuck && Chuck->GetAreaStartLocation().Z<-150;
        const int32 Mode=Below?1:HasExitedDockSewer()?2:0;
        if(Mode==Region->Mode) return;
        if(Self.IsValid()) Self->MusicRegion=Mode;
        const bool ChangedArea=Below!=Region->Underground;Region->Mode=Mode;
        Region->Underground=Below;
        if(Docks.IsValid()) Docks->AdjustVolume(1.25f,Mode==0?.45f:0.f);
        if(Night.IsValid())
        {
            if(Mode==2 && !Night->IsPlaying())
            {
                Night->FadeIn(1.25f,.45f,TestMusic&&NightScore?FMath::Max(0.f,NightScore->Duration-2.f):0.f);
                FTimerHandle Check;World->GetTimerManager().SetTimer(Check,[Night,NightScore,Region](){
                    // The smoke suite can leave the surface before this timer;
                    // an intentionally muted/stopped score is not a loop failure.
                    if(Region->Mode!=2) return;
                    const bool Loop=NightScore&&NightScore->bLooping,Playing=Night.IsValid()&&Night->IsPlaying();
                    UE_LOG(LogTemp,Display,TEXT("CHUCK_NIGHT_MUSIC_CHECK failures=%d looping=%d playing_after_boundary=%d"),!(Loop&&Playing),Loop,Playing);
                },6.f,false);
            }
            else Night->AdjustVolume(1.25f,Mode==2?.45f:0.f);
        }
        if(Sewer.IsValid() && ChangedArea)
        {
            if(Below)
            {
                const bool Test=FParse::Param(FCommandLine::Get(),TEXT("ChuckSewerTest"));
                Sewer->FadeIn(1.25f,.45f,Test && SewerScore?FMath::Max(0.f,SewerScore->Duration-2.f):0.f);
                FTimerHandle Check;
                World->GetTimerManager().SetTimer(Check,[Sewer,SewerScore,Region](){
                    // As for the night score: back up top before the check, the
                    // score was faded out on purpose, which is not a loop failure.
                    if(!Region->Underground) return;
                    const bool Loop=SewerScore && SewerScore->bLooping;
                    const bool Playing=Sewer.IsValid() && Sewer->IsPlaying();
                    UE_LOG(LogTemp,Display,TEXT("CHUCK_SEWER_MUSIC_CHECK failures=%d looping=%d playing_after_boundary=%d"),!(Loop&&Playing),Loop,Playing);
                },6.f,false);
            }
            else Sewer->FadeOut(1.25f,0.f);
        }
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_REGION sewer=%d night=%d"),Below,Mode==2);
    },.1f,true);
    auto* Cube = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Sphere = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Cylinder = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* BarrelMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Props/SM_DockBarrel.SM_DockBarrel"));
    auto* CrateMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Props/SM_DockCrate.SM_DockCrate"));
    auto* PlankMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Props/SM_DockPlank.SM_DockPlank"));
    auto* BoatMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Props/SM_HarborBoat.SM_HarborBoat"));
    auto* RopeMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Props/SM_RopeCoil.SM_RopeCoil"));
    auto* WorkerMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Props/SM_DockWorker.SM_DockWorker"));
    auto* BenchMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Props/SM_TavernBench.SM_TavernBench"));
    auto* WindowMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Props/SM_TavernWindow.SM_TavernWindow"));
    auto Prop = [&](const TCHAR* Name,FVector Position,UStaticMesh* Asset)
    {
        auto* Actor=World->SpawnActor<AStaticMeshActor>(Position,FRotator::ZeroRotator);
        Actor->Tags.Add(FName(Name));
        Actor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
        Actor->GetStaticMeshComponent()->SetStaticMesh(Asset);
        // Art only (its collision is a separate hidden shape). The profile too, and not the mesh's default
        // collision: uncooked editor runs re-applied the mesh's own collision (the smoke test's 7 old failures).
        Actor->GetStaticMeshComponent()->bUseDefaultCollision=false;
        Actor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("NoCollision"));
        Actor->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Actor;
    };
    auto Material = [](const TCHAR* Name) {
        return DockSurface(Name);
    };
    auto Shape = [&](const TCHAR* Name,FVector Position,FVector Size,const TCHAR* Color,UStaticMesh* Mesh=nullptr,bool Collision=true) {
        auto* Actor = World->SpawnActor<AStaticMeshActor>(Position,FRotator::ZeroRotator);
        Actor->Tags.Add(FName(Name));
        auto* Comp = Actor->GetStaticMeshComponent();
        Comp->SetMobility(EComponentMobility::Movable);
        Comp->SetStaticMesh(Mesh ? Mesh : Cube);
        Comp->SetWorldScale3D(Size/100.f);
        Comp->SetMaterial(0,Material(Color));
        Comp->SetCollisionProfileName(Collision ? TEXT("BlockAll") : TEXT("NoCollision"));
        if(WorkerMesh && (FString(Name).StartsWith(TEXT("Human")) || FString(Name).StartsWith(TEXT("Worker"))))
            Actor->SetActorHiddenInGame(true);
        if((BenchMesh && FString(Name).StartsWith(TEXT("Bench"))) || (WindowMesh && FString(Name).StartsWith(TEXT("Window"))))
            Actor->SetActorHiddenInGame(true);
        return Actor;
    };
    // Units are centimetres. Ground top = 0; geometry is intentionally simple.
    Shape(TEXT("Quay"),FVector(-150,0,-20),FVector(700,800,40),TEXT("Stone"));
    // Single surfaces avoid layered refraction; bounded-size triangles keep
    // the rendered wave detail consistent across the enormous harbor footprint.
    auto Sea=[&](FVector P,FVector Size)
    {
        auto* Actor=World->SpawnActor<AActor>(P,FRotator::ZeroRotator);
        Actor->Tags.Add(TEXT("Sea"));
        auto* Surface=NewObject<UProceduralMeshComponent>(Actor);
        Actor->SetRootComponent(Surface); Surface->RegisterComponent(); Surface->SetWorldLocation(P);
        TArray<FVector> V,N; TArray<int32> Tri; TArray<FVector2D> UV;
        TArray<FLinearColor> Colors; TArray<FProcMeshTangent> Tangents;
        // (2026-12-28) The waves move the surface: vertices 90 cm apart round the docks, wider and wider out to sea, on lines
        // that every sheet shares, so neighbouring sheets meet at the same points and no crack opens between them.
        auto Lines=[](double Lo,double Hi,double Near0,double Near1)
        {
            TArray<double> L; L.Add(Lo);
            auto Put=[&](double At){ if(At>Lo+1 && At<Hi-1) L.Add(At); };
            TArray<double> Out; double Step=90; for(double D=Step;D<250000;Step=FMath::Min(Step*1.22,4000.),D+=Step) Out.Add(D);
            for(int32 I=Out.Num()-1;I>=0;--I) Put(Near0-Out[I]);
            for(double At=Near0;At<=Near1;At+=90) Put(At);
            const double Last=Near0+90*FMath::FloorToDouble((Near1-Near0)/90);
            for(double D : Out) Put(Last+D);
            L.Add(Hi); return L;
        };
        const TArray<double> LX=Lines(P.X-Size.X*.5,P.X+Size.X*.5,-2600,5000),LY=Lines(P.Y-Size.Y*.5,P.Y+Size.Y*.5,-6000,6200);
        const int32 NX=LX.Num()-1, NY=LY.Num()-1;
        for(int32 Y=0;Y<=NY;++Y) for(int32 X=0;X<=NX;++X)
        {
            const FVector Point(LX[X]-P.X,LY[Y]-P.Y,0);
            V.Add(Point); N.Add(FVector::UpVector);
            UV.Add(FVector2D(P.X+Point.X,P.Y+Point.Y)/100.f); Tangents.Add(FProcMeshTangent(1,0,0));
        }
        for(int32 Y=0;Y<NY;++Y) for(int32 X=0;X<NX;++X)
        {
            const int32 A=Y*(NX+1)+X, B=A+1, C=A+NX+1, D=C+1;
            Tri.Append({A,D,B,A,C,D});   // (2026-12-28: facing up; the new water has one side)
        }
        Surface->CreateMeshSection_LinearColor(0,V,Tri,N,UV,Colors,Tangents,false);
        Surface->SetMaterial(0,Material(TEXT("HarborWater")));
        Surface->SetCollisionProfileName(TEXT("NoCollision")); Surface->SetCastShadow(false);
    };
    // Preserve the exact pantry and sewer shaft exclusions.
    Sea(FVector(900,-62062.5f,-60),FVector(250000,125875,1));
    Sea(FVector(900,2375,-60),FVector(250000,2840,1));
    Sea(FVector(-62040,915,-60),FVector(124120,80,1));
    Sea(FVector(63015,915,-60),FVector(125770,80,1));
    Sea(FVector(900,64502.5f,-60),FVector(250000,120995,1));
    Sea(FVector(-62897.5f,3900,-60),FVector(122405,210,1));
    Sea(FVector(62217.5f,3900,-60),FVector(127365,210,1));
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckSmokeTest")))
    {
        int32 Count=0, Failures=0;
        auto* Water=Material(TEXT("HarborWater"));
        if(!Water) ++Failures;
        for(TActorIterator<AActor> It(World);It;++It)
            if(It->ActorHasTag(TEXT("Sea")))
            {
                ++Count;
                auto* C=It->FindComponentByClass<UProceduralMeshComponent>();
                if(!C || C->GetMaterial(0)!=Water || C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision) ++Failures;
            }
        // Visual coverage matters despite NoCollision: shafts must be dry gaps,
        // and adjoining harbor sheets must meet without stacked translucency.
        const FVector2D Probes[]={FVector2D(75,915),FVector2D(-1580,3900),FVector2D(0,915),FVector2D(140,915),FVector2D(0,2375),FVector2D(-1700,3900),FVector2D(-1460,3900),FVector2D(-1600,4020)};
        for(int32 I=0;I<UE_ARRAY_COUNT(Probes);++I)
        {
            int32 Covers=0;
            for(TActorIterator<AActor> It(World);It;++It)
                if(It->ActorHasTag(TEXT("Sea")))
                {
                    auto* C=It->FindComponentByClass<UProceduralMeshComponent>();
                    if(!C) {++Failures;continue;}
                    const FBox B=C->CalcBounds(C->GetComponentTransform()).GetBox();
                    if(Probes[I].X>B.Min.X && Probes[I].X<B.Max.X && Probes[I].Y>B.Min.Y && Probes[I].Y<B.Max.Y) ++Covers;
                }
            if(Covers!=(I<2?0:1)) ++Failures;
        }
        if(Count!=7) ++Failures;
        UE_LOG(LogTemp,Display,TEXT("CHUCK_HARBOR_WATER_CHECK failures=%d sheets=%d collision=0 open_shafts=2 single_surface_samples=6"),Failures,Count);
    }
    // Short pier, continuous boards (the old 24 cm missing-board test gap was
    // filled at the user's request, 2026-10-11).
    for(int32 Row=0;Row<26;++Row)
    {
        auto* Collision=Shape(TEXT("DockPlank"),FVector(212+Row*24,0,-6),FVector(23,180,12),Row%2 ? TEXT("Wood") : TEXT("WoodLight"));
        if(PlankMesh) { Collision->SetActorHiddenInGame(true); Prop(TEXT("DockPlankArt"),Collision->GetActorLocation(),PlankMesh); }
    }
    for(float X : {210.f,450.f,790.f}) for(float Y : {-100.f,100.f})
        Shape(TEXT("MooringPost"),FVector(X,Y,-25),FVector(22,22,110),TEXT("Wood"),Cylinder);
    // Human-sized open doorway into the connected tavern room.
    Shape(TEXT("Tavern"),FVector(-180,365,155),FVector(320,60,310),TEXT("Plaster"));
    Shape(TEXT("Tavern"),FVector(210,365,155),FVector(220,60,310),TEXT("Plaster"));
    Shape(TEXT("TavernLintel"),FVector(40,365,260),FVector(120,60,100),TEXT("Plaster"));
    Shape(TEXT("TavernRoof"),FVector(-10,357,314),FVector(700,100,16),TEXT("Roof"));
    for(float X : {-330.f,-140.f,-25.f,105.f,270.f,310.f})
        Shape(TEXT("Timber"),FVector(X,328,153),FVector(14,14,306),TEXT("Wood"));
    Shape(TEXT("Door"),FVector(40,338,105),FVector(120,10,210),TEXT("Wood"));
    Shape(TEXT("DoorLatch"),FVector(88,330,100),FVector(8,6,3),TEXT("Dark"));
    for(float X : {-230.f,190.f}) {
        Shape(TEXT("WindowFrame"),FVector(X,322,160),FVector(80,12,95),TEXT("Wood"));
        Shape(TEXT("Window"),FVector(X,314,160),FVector(64,4,79),TEXT("Amber"));
        if(WindowMesh) Prop(TEXT("TavernWindowArt"),FVector(X,322,160),WindowMesh)->SetActorRotation(FRotator(0,180,0));
    }
    AddDockTradeSign(World,FVector(40,305,248),TEXT("TAVERN"),-90.f,150.f);
    // Warehouse closes the back of the study; front/side edges remain readable.
    // Surviving stone frontage of the roofless store; broken courses are built
    // in DockSetting rather than a plaster face on a stone block.
    Shape(TEXT("Warehouse"),FVector(-470,50,100),FVector(60,600,200),TEXT("Stone"));
    auto* BarrelCollision=Shape(TEXT("Barrel"),FVector(-330,-80,45),FVector(62,62,90),TEXT("Wood"),Cylinder);
    if(BarrelMesh) { BarrelCollision->SetActorHiddenInGame(true); Prop(TEXT("DockBarrelArt"),BarrelCollision->GetActorLocation(),BarrelMesh); }
    else for(float Z : {14.f,72.f}) Shape(TEXT("BarrelBand"),FVector(-330,-80,Z),FVector(65,65,7),TEXT("Dark"),Cylinder);
    auto* CrateCollision=Shape(TEXT("Crate"),FVector(-80,60,30),FVector(60,65,60),TEXT("WoodLight"));
    if(CrateMesh) { CrateCollision->SetActorHiddenInGame(true); Prop(TEXT("DockCrateArt"),CrateCollision->GetActorLocation(),CrateMesh); }
    Shape(TEXT("LowStep"),FVector(-40,-155,5),FVector(60,65,10),TEXT("Wood"));
    // Parkour practice yard (user request 2026-09-28), on the quay's empty south
    // strip, dock-built so it can be dressed later and kept: a cargo chimney of
    // two 240 cm crate stacks 100 cm apart (wall runs, wall jumps back and
    // forth) and a 115 cm stone harbour wall with a walkable top (ledge grabs).
    // Historical isolated stacks remain only as controller regression fixtures.
    // They are absent from the playable starting court.
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckSmokeTest")))
    for(const float X : {-390.f,-230.f})
    {
        auto* Stack=Shape(TEXT("CargoStack"),FVector(X,-337.5f,120),FVector(60,65,240),TEXT("WoodLight"));
        if(CrateMesh)
        {
            Stack->SetActorHiddenInGame(true);
            for(int32 Level=0;Level<4;++Level)
                Prop(TEXT("CargoCrateArt"),FVector(X,-337.5f,30.f+60.f*Level),CrateMesh)->SetActorRotation(FRotator(0,Level%2 ? 2.f : -1.5f,0));
        }
    }
    Shape(TEXT("HarbourWall"),FVector(-40,-360,57.5f),FVector(180,50,115),TEXT("Stone"));
    // Its east end returns north (an L): an inside corner to shimmy round.
    Shape(TEXT("HarbourWallReturn"),FVector(75,-295,57.5f),FVector(50,80,115),TEXT("Stone"));
    if(RopeMesh) Prop(TEXT("HarbourRopeArt"),FVector(20,-368,116),RopeMesh);
    // A knee-high stone mooring plinth (30 cm): walk into it and Chuck mantles up.
    Shape(TEXT("MooringPlinth"),FVector(150,-330,15),FVector(60,60,30),TEXT("Stone"));
    Shape(TEXT("MooringRing"),FVector(150,-299,18),FVector(8,3,8),TEXT("Dark"),Cylinder,false);
    // Cargo wharf (user request 2026-09-29: "a bigger obstacle area"): a stone
    // quay extension south of the yard, laid out as one connected parkour
    // course in dock materials (collision-true primitives, to be dressed later):
    //  - a crate staircase up the west edge (30/60/120/180/230 cm: mantles and
    //    jump-and-grab steps) with a plank bridge to the warehouse roof;
    //  - a timber-and-plaster warehouse (230 cm, flat roof) on a stone plinth
    //    that juts 40 cm at 115 cm: a long ledge to grab, shimmy and stand on;
    //  - a 100 cm alley between it and a 260 cm sail loft: a second chimney;
    //  - a knee-high field of harbour walls, bollards, barrels and crates;
    //  - boats moored off the wharf edge.
    Shape(TEXT("Wharf"),FVector(-100,-700,-20),FVector(800,600,40),TEXT("Stone"));
    for(const float X : {-500.f,300.f}) Shape(TEXT("WharfEdgeBeam"),FVector(X,-700,1),FVector(12,600,4),TEXT("Wood"),nullptr,false);
    Shape(TEXT("WharfEdgeBeam"),FVector(-100,-1000,1),FVector(812,12,4),TEXT("Wood"),nullptr,false);
    auto CrateColumn = [&](const TCHAR* Name,float X,float Y,float Height)
    {
        auto* Column=Shape(Name,FVector(X,Y,Height*.5f),FVector(60,65,Height),TEXT("WoodLight"));
        if(!CrateMesh) return;
        Column->SetActorHiddenInGame(true);
        for(float Z=0; Z<Height-1.f; Z+=60.f)
        {
            const float Part=FMath::Min(60.f,Height-Z);
            auto* Art=Prop(TEXT("WharfCrateArt"),FVector(X,Y,Z+Part*.5f),CrateMesh);
            Art->SetActorScale3D(FVector(1,1,Part/60.f));
            Art->SetActorRotation(FRotator(0,FMath::RoundToInt(Z/60.f)%2 ? 1.5f : -1.f,0));
        }
    };
    // Crate staircase, north to south along the west edge.
    {
        const float Heights[]={30.f,60.f,120.f,180.f,230.f};
        for(int32 Step=0; Step<5; ++Step) CrateColumn(TEXT("CrateStair"),-440,-462.5f-65.f*Step,Heights[Step]);
        Shape(TEXT("PlankBridge"),FVector(-370,-722.5f,227),FVector(80,40,6),TEXT("Wood"));
        if(RopeMesh) Prop(TEXT("WharfRopeArt"),FVector(-440,-722,230),RopeMesh);
    }
    // Warehouse on its stone plinth.
    Shape(TEXT("WharfWarehouse"),FVector(-180,-790,115),FVector(300,220,230),TEXT("AgedDockTimber"));
    Shape(TEXT("WarehousePlinth"),FVector(-180,-660,57.5f),FVector(300,40,115),TEXT("Stone"));
    Shape(TEXT("WarehouseRoofTrim"),FVector(-180,-790,231),FVector(306,226,4),TEXT("Dark"),nullptr,false);
    for(const float X : {-328.f,-32.f}) for(const float Y : {-682.f,-898.f})
        Shape(TEXT("WarehouseTimber"),FVector(X,Y,115),FVector(8,8,230),TEXT("Wood"),nullptr,false);
    Shape(TEXT("WarehouseBeam"),FVector(-180,-679,170),FVector(300,3,8),TEXT("Wood"),nullptr,false);
    for(const float X : {-280.f,-180.f,-80.f})
    {
        Shape(TEXT("WarehouseWindowFrame"),FVector(X,-679.5f,195),FVector(42,2,40),TEXT("Wood"),nullptr,false);
    }
    Shape(TEXT("WarehouseDoor"),FVector(-180,-900.5f,70),FVector(90,2,140),TEXT("Wood"),nullptr,false);
    if(RopeMesh) Prop(TEXT("WharfRopeArt"),FVector(-100,-660,115),RopeMesh);
    // Sail loft across the alley.
    Shape(TEXT("SailLoft"),FVector(170,-770,130),FVector(200,260,260),TEXT("AgedDockTimber"));
    Shape(TEXT("SailLoftRoofTrim"),FVector(170,-770,261),FVector(206,266,4),TEXT("Dark"),nullptr,false);
    for(const float X : {72.f,268.f}) for(const float Y : {-642.f,-898.f})
        Shape(TEXT("SailLoftTimber"),FVector(X,Y,130),FVector(8,8,260),TEXT("Wood"),nullptr,false);
    Shape(TEXT("SailLoftHoistBeam"),FVector(170,-630,250),FVector(10,30,10),TEXT("Wood"),nullptr,false);
    Shape(TEXT("SailLoftDoor"),FVector(170,-639.5f,150),FVector(70,2,110),TEXT("Wood"),nullptr,false);
    // Working cargo remains; isolated practice-wall stubs were removed when
    // the wharf became part of a connected street district.
    for(const float X : {-460.f,-260.f,-20.f,230.f})
        Shape(TEXT("WharfBollard"),FVector(X,-985,17.5f),FVector(22,22,35),TEXT("Dark"),Cylinder);
    for(const FVector& Spot : {FVector(-270,-935,45),FVector(-20,-935,45)})
    {
        auto* Barrel=Shape(TEXT("WharfBarrel"),Spot,FVector(62,62,90),TEXT("Wood"),Cylinder);
        if(BarrelMesh) { Barrel->SetActorHiddenInGame(true); Prop(TEXT("WharfBarrelArt"),Spot,BarrelMesh); }
    }
    CrateColumn(TEXT("WharfCrate"),240,-930,60);
    if(BoatMesh)
    {
        // The old southern berth became enclosed by the plaza extension.
        Prop(TEXT("WharfBoatArt"),FVector(1550,-1860,-60),BoatMesh)->SetActorRotation(FRotator(0,90,0));
        Prop(TEXT("WharfBoatArt"),FVector(1030,-800,-60),BoatMesh);
    }
    // Second expansion (user 2026-09-29: "expand the area more"): two more
    // districts on new quay slabs, same dock materials and collision-true
    // primitives.
    // Chandlers' Row, south of the wharf (X -500..300, Y -1800..-1000).
    Shape(TEXT("RowQuay"),FVector(-100,-1400,-20),FVector(800,800,40),TEXT("Stone"));
    Shape(TEXT("WharfEdgeBeam"),FVector(-100,-1800,1),FVector(812,12,4),TEXT("Wood"),nullptr,false);
    auto House = [&](const TCHAR* Name,FVector Center,FVector Size,const TCHAR* Wall)
    {
        Shape(Name,Center+FVector(0,0,Size.Z*.5f),Size,Wall);
        Shape(TEXT("HouseRoofTrim"),Center+FVector(0,0,Size.Z+1),Size+FVector(6,6,-Size.Z+4),TEXT("Dark"),nullptr,false);
        for(const float SX : {-1.f,1.f}) for(const float SY : {-1.f,1.f})
            Shape(TEXT("HouseTimber"),Center+FVector(SX*(Size.X*.5f-2),SY*(Size.Y*.5f-2),Size.Z*.5f),FVector(8,8,Size.Z),TEXT("Wood"),nullptr,false);
        Shape(TEXT("HouseDoor"),Center+FVector(Size.X*.5f+.5f,0,55),FVector(2,60,110),TEXT("Wood"),nullptr,false);
    };
    // A rooftop row stepping up south: leap the 70 cm gaps, catch the next roof.
    House(TEXT("RowHouse"),FVector(-370,-1150,0),FVector(220,180,180),TEXT("AgedDockTimber"));
    House(TEXT("RowHouse"),FVector(-370,-1400,0),FVector(220,180,230),TEXT("AgedDockTimber"));
    House(TEXT("RowHouse"),FVector(-370,-1650,0),FVector(220,180,280),TEXT("AgedDockTimber"));
    Shape(TEXT("LeanToShed"),FVector(-420,-1040,50),FVector(120,40,100),TEXT("Wood"));
    Shape(TEXT("LeanToRoof"),FVector(-420,-1040,101),FVector(126,46,3),TEXT("Roof"),nullptr,false);
    // Market stalls: tables to hop onto, canopies overhead (no collision).
    for(const FVector& Stall : {FVector(-100,-1150,0),FVector(50,-1150,0),FVector(-100,-1330,0),FVector(50,-1330,0)})
    {
        Shape(TEXT("MarketStall"),Stall+FVector(0,0,40),FVector(120,60,80),TEXT("WoodLight"));
        for(const float SX : {-1.f,1.f}) Shape(TEXT("MarketPost"),Stall+FVector(SX*56,-26,95),FVector(5,5,190),TEXT("Wood"),nullptr,false);
        Shape(TEXT("MarketCanopy"),Stall+FVector(0,-10,190),FVector(130,80,3),TEXT("Roof"),nullptr,false);
    }
    // The old garden divider no longer separates different ground levels or
    // properties: remove it to join the market and service quay naturally.
    CrateColumn(TEXT("GardenCrate"),200,-1060,60);
    // Customs terrace with a ramp up from the market (30 degrees).
    Shape(TEXT("CustomsTerrace"),FVector(-25,-1690,45),FVector(350,180,90),TEXT("Stone"));
    for(float X=-190; X<=140; X+=55) Shape(TEXT("TerracePost"),FVector(X,-1776,105),FVector(6,6,30),TEXT("Wood"),nullptr,false);
    {
        const float Rise=90.f, Run=Rise/FMath::Tan(FMath::DegreesToRadians(30.f)), Length=FMath::Sqrt(Rise*Rise+Run*Run);
        const FVector Up=FVector(0,-Run,Rise).GetSafeNormal();       // along the ramp, rising south
        const FVector Normal=FVector(0,Rise,Run).GetSafeNormal();    // its top surface normal
        const FVector TopMid(-25,-1600+Run*.5f,Rise*.5f);
        auto* Ramp=Shape(TEXT("TerraceRamp"),TopMid-Normal*5.f,FVector(120,Length,10),TEXT("Stone"));
        Ramp->SetActorRotation(FRotationMatrix::MakeFromYZ(-Up,Normal).Rotator());
    }
    // Timber Yard, east of the wharf (X 300..900, Y -1000..-400).
    Shape(TEXT("TimberQuay"),FVector(600,-700,-20),FVector(600,600,40),TEXT("Stone"));
    Shape(TEXT("WharfEdgeBeam"),FVector(900,-700,1),FVector(12,600,4),TEXT("Wood"),nullptr,false);
    auto Lumber = [&](float Y,float Height)
    {
        Shape(TEXT("LumberStack"),FVector(510,Y,Height*.5f),FVector(300,60,Height),TEXT("Wood"));
        for(float Z=12; Z<Height; Z+=24) Shape(TEXT("LumberBand"),FVector(510,Y,Z),FVector(302,62,3),TEXT("WoodLight"),nullptr,false);
    };
    Lumber(-490,160); Lumber(-650,200); Lumber(-830,90);   // the first two leave a 100 cm chimney
    Shape(TEXT("CraneTower"),FVector(800,-620,125),FVector(120,120,250),TEXT("Wood"));
    for(const float SX : {-1.f,1.f}) for(const float SY : {-1.f,1.f})
        Shape(TEXT("CraneLeg"),FVector(800+SX*58,-620+SY*58,125),FVector(10,10,250),TEXT("Dark"),nullptr,false);
    Shape(TEXT("CraneArm"),FVector(1000,-620,262),FVector(320,14,14),TEXT("Wood"),nullptr,false);
    Shape(TEXT("CraneRope"),FVector(1140,-620,195),FVector(2,2,120),TEXT("Dark"),nullptr,false);
    if(CrateMesh) Prop(TEXT("CraneCrateArt"),FVector(1140,-620,105),CrateMesh);
    for(const FVector& Spot : {FVector(720,-890,45),FVector(800,-900,45)})
    {
        auto* Barrel=Shape(TEXT("YardBarrel"),Spot,FVector(62,62,90),TEXT("Wood"),Cylinder);
        if(BarrelMesh) { Barrel->SetActorHiddenInGame(true); Prop(TEXT("YardBarrelArt"),Spot,BarrelMesh); }
    }
    Shape(TEXT("HandCart"),FVector(450,-945,40),FVector(120,70,40),TEXT("WoodLight"));
    for(const float SX : {-1.f,1.f}) Shape(TEXT("CartWheel"),FVector(450+SX*40,-908,20),FVector(40,6,40),TEXT("Dark"),Cylinder,false);
    Shape(TEXT("BenchTop"),FVector(-210,225,45),FVector(160,42,8),TEXT("WoodLight"));
    for(float X : {-275.f,-145.f}) Shape(TEXT("BenchLeg"),FVector(X,225,21),FVector(12,32,42),TEXT("Wood"));
    if(BenchMesh) Prop(TEXT("TavernBenchArt"),FVector(-210,225,0),BenchMesh);
    // The dock worker by the spawn (user 2026-09-30): a rigged, procedurally
    // posed NPC (ADockNPC) replacing the old static 180 cm scale figure, on the
    // same spot and facing the same way, outside the tavern. He speaks one line (user 2026-10-06).
    const FVector Human(90,200,0);
    ADockNPC::SpawnDockWorker(World,Human,-90.f);
    // Bobert asleep in his barrel beside the spawn, as in the 2D game (user 2026-10-05).
    ADockNPC::SpawnBobert(World,ADockNPC::BobertBarrelAt,ADockNPC::BobertBarrelYaw);
    // The 2D game's guard (at the closed city gate) and market woman (by the red stalls).
    ADockNPC::SpawnTownsfolk(World);
    // Surface detail is nonblocking; the original simple collision remains predictable.
    FRandomStream DetailRandom(73);
    // Scanned paving supplies irregular joints without a second rectangular overlay.
    for(int32 Row=0;!PlankMesh && Row<26;++Row)
    {
        if(Row==13) continue;
        for(float Y : {-73.f,73.f})
            Shape(TEXT("PlankNail"),FVector(212+Row*24,Y,.3f),FVector(1.6f,1.6f,.6f),TEXT("Dark"),Cylinder,false);
        // Long fine seams make grain visible at Chuck's scale.
        for(int32 Grain=0;Grain<3;++Grain)
            Shape(TEXT("WoodGrain"),FVector(205+Row*24+Grain*5,DetailRandom.FRandRange(-10,10),.05f),FVector(.3f,130, .1f),TEXT("Wood"),nullptr,false);
    }
    for(float X : {210.f,450.f,790.f}) for(float Y : {-100.f,100.f})
    {
        for(float Z : {12.f,19.f})
            Shape(TEXT("PostBand"),FVector(X,Y,Z),FVector(23,23,3),TEXT("Dark"),Cylinder,false);
        Shape(TEXT("PostCap"),FVector(X,Y,31),FVector(24,24,3),TEXT("WoodLight"),Cylinder,false);
    }
    for(float X : {-230.f,190.f})
    {
        Shape(TEXT("WindowMullion"),FVector(X,309,160),FVector(4,5,80),TEXT("Wood"),nullptr,false);
        Shape(TEXT("WindowCrossbar"),FVector(X,309,160),FVector(64,5,4),TEXT("Wood"),nullptr,false);
        Shape(TEXT("WindowSill"),FVector(X,305,112),FVector(90,24,7),TEXT("Stone"),nullptr,false);
    }
    for(float Z : {28.f,218.f,298.f})
    {
        if(Z<210)
        {
            Shape(TEXT("HorizontalTimber"),FVector(-180,326,Z),FVector(310,14,10),TEXT("Wood"),nullptr,false);
            Shape(TEXT("HorizontalTimber"),FVector(210,326,Z),FVector(210,14,10),TEXT("Wood"),nullptr,false);
        }
        else Shape(TEXT("HorizontalTimber"),FVector(-10,326,Z),FVector(650,14,10),TEXT("Wood"),nullptr,false);
    }
    for(int32 Slat=0;Slat<8;++Slat)
        Shape(TEXT("DoorBoard"),FVector(-29,340+Slat*12,105),FVector(3,10.5f,205),Slat%3 ? TEXT("Wood") : TEXT("WoodLight"),nullptr,false);
    for(float Z : {42.f,177.f})
        Shape(TEXT("DoorIron"),FVector(-32,382.5f,Z),FVector(3,91,5),TEXT("Dark"),nullptr,false);
    // Overlapping slate strips and projecting rafters give the frontage a roof silhouette.
    for(int32 Row=0;Row<5;++Row) for(int32 Col=0;Col<24;++Col)
    {
        const float Y=340+Row*22.f;
        auto* Tile=Shape(TEXT("RoofSlate"),FVector(-345+Col*29,Y,310+(Y-335)*.4663f+9),FVector(28,26,3),Row%2 ? TEXT("Roof") : TEXT("Dark"),nullptr,false);
        Tile->SetActorRotation(FRotator(0,0,-25));
    }
    for(float X : {-320.f,-200.f,-80.f,40.f,160.f,280.f})
        Shape(TEXT("Rafter"),FVector(X,323,308),FVector(10,90,12),TEXT("Wood"),nullptr,false);
    for(int32 Band=0;!BarrelMesh && Band<12;++Band)
    {
        const float Angle=Band*PI/6;
        Shape(TEXT("BarrelStave"),FVector(-330+30*FMath::Cos(Angle),-80+30*FMath::Sin(Angle),44),FVector(3,3,84),TEXT("WoodLight"),Cylinder,false);
    }
    if(!CrateMesh)
    {
    for(float Z : {7.f,53.f})
        Shape(TEXT("CrateFrame"),FVector(-80,26,Z),FVector(64,5,6),TEXT("Wood"),nullptr,false);
    for(float X : {-107.f,-53.f})
        Shape(TEXT("CrateFrame"),FVector(X,26,30),FVector(6,5,60),TEXT("Wood"),nullptr,false);
    auto* Brace=Shape(TEXT("CrateBrace"),FVector(-80,23,30),FVector(73,4,5),TEXT("Wood"),nullptr,false);
    Brace->SetActorRotation(FRotator(40,0,0));
    }
    // A quiet harbor silhouette beyond the playable dock; no additional map.
    for(int32 Building=0;Building<11;++Building)
    {
        const float Height=DetailRandom.FRandRange(280,580);
        Shape(TEXT("FarWarehouse"),FVector(3500,-2200+Building*420,Height*.5f-55),FVector(250,245,Height),Building%2 ? TEXT("Roof") : TEXT("Stone"),nullptr,false);
        Shape(TEXT("FarRoof"),FVector(3500,-2200+Building*420,Height-40),FVector(275,270,25),TEXT("Dark"),nullptr,false);
        const float CenterY=-2200+Building*420;
        for(float Side : {-1.f,1.f})
        {
            auto* Slope=Shape(TEXT("FarPitchedRoof"),FVector(3500,CenterY+Side*65,Height-8),FVector(280,164,12),TEXT("Roof"),nullptr,false);
            Slope->SetActorRotation(FRotator(0,0,Side*32));
        }
        // (2026-12-31, the user: "don't have walls between the arches of their roofs") The gables: rows up under both slopes,
        // each as wide at its foot as the slopes stand apart there; its top corners end inside their thickness.
        const TCHAR* Wall=Building%2 ? TEXT("Roof") : TEXT("Stone"); const float Ridge=Height+32.6f-7.f;
        for(float Z=Height-52; Z<Ridge-2; Z+=12)
            Shape(TEXT("FarGable"),FVector(3500,CenterY,Z+6),FVector(250,FMath::Min(245.f,2*(Ridge-Z)/.62487f),12),Wall,nullptr,false);
        Shape(TEXT("FarChimney"),FVector(3540,CenterY+70,Height+38),FVector(32,34,115),TEXT("Stone"),nullptr,false);
        for(float Z=90; Z<Height-80; Z+=85) for(float Offset : {-65.f,0.f,65.f})
            Shape(TEXT("FarWindow"),FVector(3373,CenterY+Offset,Z),FVector(3,27,43),TEXT("Glass"),nullptr,false);
    }
    Shape(TEXT("FarHarborWall"),FVector(3440,0,-8),FVector(170,4850,94),TEXT("Stone"),nullptr,false);
    if(BoatMesh) Prop(TEXT("HarborBoatArt"),FVector(980,600,-60),BoatMesh);
    if(RopeMesh) Prop(TEXT("RopeCoilArt"),FVector(425,56,0),RopeMesh);
    BuildDockSetting(World);
    BuildDockPlaza(World);
    BuildDockQuarter(World);   // (2026-12-28) Merchants' Ward, behind the plaza's gate
    // Shreddable grass tufts (after all collision exists: planted by ground traces).
    AGrassTuft::SpawnDockGrass(World);
    AClayJar::SpawnDockJars(World);
    SpawnVaultCrates(World);   // low crates to speed-vault (Claude)
    // Rats roam in play; the smoke test places its own so none wander into other checks.
    if(!FParse::Param(FCommandLine::Get(),TEXT("ChuckSmokeTest"))) AEnemyRat::SpawnDockRats(World);
    // Animated opaque wave normals now replace the old geometric ripple strips.
    auto* HarborFog=World->SpawnActor<AExponentialHeightFog>();
    HarborFog->GetComponent()->SetFogDensity(.018f);
    HarborFog->GetComponent()->SetStartDistance(1000);
    HarborFog->GetComponent()->SetFogInscatteringColor(FLinearColor(.28f,.31f,.42f));
    auto* Sun = World->SpawnActor<ADirectionalLight>(FVector(0,0,500),FRotator(-6,-40,0));
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->GetLightComponent()->SetIntensity(1.35f);
    Sun->GetLightComponent()->SetLightColor(FLinearColor(1,.59f,.36f));
    Sun->GetLightComponent()->ContactShadowLength=8.f;
    Sun->GetLightComponent()->ContactShadowLengthInWS=true;
    auto* Post=World->SpawnActor<APostProcessVolume>();
    Post->bUnbound=true;
    Post->Settings.bOverride_AmbientOcclusionIntensity=true;
    Post->Settings.AmbientOcclusionIntensity=.65f;
    Post->Settings.bOverride_AmbientOcclusionRadius=true;
    Post->Settings.AmbientOcclusionRadius=35.f;
    Post->Settings.bOverride_AmbientOcclusionRadiusInWS=true;
    Post->Settings.AmbientOcclusionRadiusInWS=true;
    Post->Settings.bOverride_ScreenSpaceReflectionIntensity=true;
    Post->Settings.ScreenSpaceReflectionIntensity=75.f;
    Post->Settings.bOverride_ScreenSpaceReflectionQuality=true;
    Post->Settings.ScreenSpaceReflectionQuality=50.f;
    auto* Sky = World->SpawnActor<ASkyLight>();
    Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sky->GetLightComponent()->SetIntensity(1.05f);
    // Keep the expanded coastal scenery inside the sky and out of its capture.
    Sky->GetLightComponent()->SkyDistanceThreshold = 90000;
    Sky->GetLightComponent()->bLowerHemisphereIsBlack = false;
    // A pale enclosing sphere gives skylight capture a quiet flat horizon.
    auto* Horizon = Shape(TEXT("Horizon"),FVector(0,0,0),FVector(300000,300000,300000),TEXT("DawnSky"),Sphere,false);
    Horizon->GetStaticMeshComponent()->SetCastShadow(false);
    Sky->GetLightComponent()->RecaptureSky();
    BuildDockSewer(World);
    BuildDockReturn(World);
    SpawnSewerLife(World);   // its rats and moss (Claude)
    StartDockTutorialReview(World);
    FinishDockFire(World);
    FinishDockTimber(World);
    if(IsWaterdeepReturn(World)) BuildDockMidday(World);   // (2026-12-28) home from the desert
    ReviewDockTradeSigns(World);
    auto* Start = World->SpawnActor<APlayerStart>(AChuckCharacter::StartLocation(),FRotator::ZeroRotator);
    (void)Start;
    Super::StartPlay();
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckSmokeTest"))) Check(CheckDockReturn(World,false),TEXT("morning return state: open sewer hatch, closed tavern and daylight"));
    if(auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this,0)))
    { Chuck->ResetToDock(); AddTickPrerequisiteActor(Chuck); }
    UE_LOG(LogTemp,Display,TEXT("CHUCK: docks ready; Chuck 65 cm, human 180 cm; two cameras available."));
    const FString MenuStart=UGameplayStatics::ParseOption(OptionsString,TEXT("ChuckStart"));
    NoteFirstDocks();   // (DesertBlast.cpp)
    if(!MenuStart.IsEmpty()) StartFromMenu(MenuStart);
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckWardTest"))) StartWardTest(World);
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckEndingTest"))) StartDockEndingTest(World);
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckMouthAudit"))) StartMouthAudit(World);   // (MouthAudit.cpp)
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckEntityPoses"))) StartEntityPoses(World);   // (EntityPoses.cpp)
    if(ADesertBlast::IsReturn(World)) return;   // (2026-12-25: his return from the desert, in its own fresh level; what follows is the tests' and captures', begun in the first)
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckChultTest")))
    {
        StartFromMenu(TEXT("Chult"));
        FTimerHandle ChultCheck;
        World->GetTimerManager().SetTimer(ChultCheck,[World](){
            for(TActorIterator<AChultLanding> It(World);It;++It) It->VerifyAndCapture();
        },4.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckRaptorTest")))
    {
        // Claude's raptor trials (ChultRaptor.h).
        StartFromMenu(TEXT("Chult"));
        FTimerHandle RaptorCheck;
        World->GetTimerManager().SetTimer(RaptorCheck,[World](){StartChultRaptorReview(World);},4.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckSkeletonTest"))||FParse::Param(FCommandLine::Get(),TEXT("ChuckSkeletonCapture")))
    {
        // Claude's temple skeletons (TempleSkeleton.h): Chult, then the interior's skeletons once spawned.
        StartFromMenu(TEXT("Chult"));
        FTimerHandle SkeletonCheck;
        World->GetTimerManager().SetTimer(SkeletonCheck,[World](){StartTempleSkeletonReview(World);},5.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckSanctumTest"))||FParse::Param(FCommandLine::Get(),TEXT("ChuckSanctumCapture")))
    {
        // Claude's temple heroes (TempleSanctumBattle.h): Chult, then the sanctum's battle once spawned.
        StartFromMenu(TEXT("Chult"));
        FTimerHandle SanctumCheck;
        World->GetTimerManager().SetTimer(SanctumCheck,[World](){StartTempleSanctumReview(World);},7.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckSnakeTest"))||FParse::Param(FCommandLine::Get(),TEXT("ChuckSnakeCapture")))
    {
        // Claude's temple snakes (TempleSnake.h): Chult, then the chamber's snakes once spawned.
        StartFromMenu(TEXT("Chult"));
        FTimerHandle SnakeCheck;
        World->GetTimerManager().SetTimer(SnakeCheck,[World](){StartTempleSnakeReview(World);},5.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckRiverZombieTest")))
    {
        StartFromMenu(TEXT("Chult"));
        FTimerHandle RiverLifeCheck;
        World->GetTimerManager().SetTimer(RiverLifeCheck,[World](){StartChultRiverZombieReview(World);},4.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckJungleLifeTest")))
    {
        // Claude's jungle zombies and raptors (ChultLife.h).
        StartFromMenu(TEXT("Chult"));
        FTimerHandle LifeCheck;
        World->GetTimerManager().SetTimer(LifeCheck,[World](){StartChultLifeReview(World);},4.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckTieflingTest")))
    {
        // The lost tiefling at the road's dead end (ChultTiefling.h).
        StartFromMenu(TEXT("Chult"));
        FTimerHandle TieflingCheck;
        World->GetTimerManager().SetTimer(TieflingCheck,[World](){StartChultTieflingReview(World);},6.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckZombieGrabTest")))
    {
        // Claude's zombie grab (ChultLife.h), in the jungle.
        StartFromMenu(TEXT("Chult"));
        FTimerHandle GrabCheck;
        World->GetTimerManager().SetTimer(GrabCheck,[World](){StartZombieGrabReview(World);},4.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckInterruptTest")))
    {
        // Claude's interrupted holds and throws (ChuckInterruptTest.cpp, 2026-12-06), on the quiet Chult landing.
        extern void StartChuckInterruptReview(UWorld*);
        StartFromMenu(TEXT("Chult"));
        FTimerHandle InterruptCheck;
        World->GetTimerManager().SetTimer(InterruptCheck,[World](){StartChuckInterruptReview(World);},4.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckIdleTest")))
    {
        // Left standing: his smoke, and leaning on a wall (ChuckIdleTest.cpp, 2026-12-27), at the docks.
        extern void StartChuckIdleReview(UWorld*);
        FTimerHandle IdleCheck;
        World->GetTimerManager().SetTimer(IdleCheck,[World](){StartChuckIdleReview(World);},5.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckBodyCapture")))
    {
        extern void StartChuckBodyCapture(UWorld*);
        FTimerHandle BodyCheck;
        World->GetTimerManager().SetTimer(BodyCheck,[World](){StartChuckBodyCapture(World);},5.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckTailCapture")))
    {
        extern void StartChuckTailCapture(UWorld*);
        FTimerHandle TailCheck;
        World->GetTimerManager().SetTimer(TailCheck,[World](){StartChuckTailCapture(World);},5.f,false);
    }
    {
        // -ChuckWorldAudit[=<checkpoint>] (WorldAudit.cpp): collision gaps and floating props of a region; -ChuckCollisionAudit is Waterdeep's.
        // -ChuckMotionAudit[=<checkpoint>] (MotionAudit.cpp): pops and jitter. -ChuckSoundAudit[=<checkpoint>] (SoundAudit.cpp): sounds through walls.
        // -ChuckPlaytest[=<checkpoint>] (PlaytestAudit.cpp): a robot player looking for places he gets inside, stuck or out of the world.
        FString AuditPoint;
        int32 AuditKind=-1;
        const TCHAR* const AuditNames[]={TEXT("ChuckWorldAudit"),TEXT("ChuckMotionAudit"),TEXT("ChuckSoundAudit"),TEXT("ChuckPlaytest")};
        for(int32 K=0;K<4&&AuditKind<0;++K)
            if(FParse::Value(FCommandLine::Get(),*(FString(AuditNames[K])+TEXT("=")),AuditPoint)||FParse::Param(FCommandLine::Get(),AuditNames[K]))AuditKind=K;
        if(AuditKind<0&&FParse::Param(FCommandLine::Get(),TEXT("ChuckCollisionAudit")))AuditKind=0;
        if(AuditKind>=0)
        {
            if(AuditPoint.IsEmpty()) AuditPoint=TEXT("Waterdeep");
            if(AuditPoint!=TEXT("Waterdeep") && !StartFromMenu(AuditPoint)) UE_LOG(LogTemp,Error,TEXT("CHUCK_WORLD_AUDIT unknown checkpoint %s"),*AuditPoint);
            extern void StartWorldAudit(UWorld*,const FString&);
            extern void StartMotionAudit(UWorld*,const FString&);
            extern void StartSoundAudit(UWorld*,const FString&);
            extern void StartPlaytest(UWorld*,const FString&);
            FTimerHandle AuditCheck;
            World->GetTimerManager().SetTimer(AuditCheck,[World,AuditPoint,AuditKind](){
                if(AuditKind==0)StartWorldAudit(World,AuditPoint);else if(AuditKind==1)StartMotionAudit(World,AuditPoint);else if(AuditKind==2)StartSoundAudit(World,AuditPoint);else StartPlaytest(World,AuditPoint);},1.f,false);
        }
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckZombieImpactTest")))
    {
        extern void StartZombieImpactReview(UWorld*);
        FTimerHandle ImpactCheck;
        World->GetTimerManager().SetTimer(ImpactCheck,[World](){StartZombieImpactReview(World);},2.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckBridgeTest")))
    {
        // Claude's canyon bridge trials (ChultBridge.h): across and back hanging from the planks.
        StartFromMenu(TEXT("Chult"));
        FTimerHandle BridgeCheck;
        World->GetTimerManager().SetTimer(BridgeCheck,[World](){
            auto* Chuck=Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World,0));
            for(TActorIterator<AChultLanding> It(World);It && Chuck;++It) {StartChultBridgeReview(*It,Chuck);break;}
        },4.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckCanopyTest")))
    {
        // Claude's canopy traversal trials (ChultCanopy.h): the real character, the whole loop.
        StartFromMenu(TEXT("Chult"));
        FTimerHandle CanopyCheck;
        World->GetTimerManager().SetTimer(CanopyCheck,[World](){
            auto* Chuck=Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World,0));
            for(TActorIterator<AChultLanding> It(World);It && Chuck;++It) {StartChultCanopyReview(*It,Chuck);break;}
        },4.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckTRexTest")))
    {
        // Claude's T-rex under the giant trees (ChultTRex.h, 2026-10-15).
        StartFromMenu(TEXT("Chult"));
        FTimerHandle TRexCheck;
        World->GetTimerManager().SetTimer(TRexCheck,[World](){StartChultTRexReview(World);},4.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckGiantCanopyTest")))
    {
        // Claude's giant trees upriver (ChultCanopy.h, 2026-10-15): the same trials on the taller grove.
        StartFromMenu(TEXT("Chult"));
        FTimerHandle GiantCheck;
        World->GetTimerManager().SetTimer(GiantCheck,[World](){
            auto* Chuck=Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World,0));
            for(TActorIterator<AChultLanding> It(World);It && Chuck;++It) {StartChultGiantCanopyReview(*It,Chuck);break;}
        },4.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckGoldenLeafTest")))
    {
        StartFromMenu(TEXT("Chult"));
        FTimerHandle GoldenCheck;
        World->GetTimerManager().SetTimer(GoldenCheck,[World](){
            auto* C=Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World,0));
            for(TActorIterator<AChultLanding> It(World);It && C;++It) {StartChultGoldenLeafReview(*It,C);break;}
        },4.f,false);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckGoldenAuraReview")))
    {
        StartFromMenu(TEXT("Chult"));
        FTimerHandle AuraReview;
        World->GetTimerManager().SetTimer(AuraReview,[World](){
            auto* C=Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World,0));
            for(TActorIterator<AChultLanding> It(World);It && C;++It) {StartChultGoldenAuraReview(*It,C);break;}
        },4.f,false);
    }
    bSmokeTest = FParse::Param(FCommandLine::Get(),TEXT("ChuckSmokeTest"));
    if(bSmokeTest)
    {
        bool Readable=true, Alchemist=false, Elder=false;
        int32 CueCount=0;
        for(const NPCVoiceData::FLine& Voice : NPCVoiceData::Lines)
        {
            const float Pause=FCString::Strcmp(Voice.Npc,TEXT("Blacksmith"))==0 ? 1.8f : 0.f;
            const auto Parts=DockSubtitles::Split(Voice.Text);
            const auto Cues=DockSubtitles::Group(Parts,Voice.Seconds-Pause);
            int32 Total=0, Grouped=0;
            for(const FString& Part : Parts) Total+=Part.Len();
            TArray<FString> Joined;
            for(const auto& Cue : Cues) { Grouped+=Cue.Weight; Joined.Add(Cue.Text.Replace(TEXT("\n"),TEXT(" "))); }
            Readable &= Total==Grouped && FString::Join(Parts,TEXT(" "))==FString::Join(Joined,TEXT(" "));
            for(const auto& Cue : Cues)
                Readable &= Cues.Num()==1 || (Voice.Seconds-Pause)*Cue.Weight/FMath::Max(1,Total)>=2.249f;
            CueCount+=Cues.Num();
            if(FCString::Strcmp(Voice.Npc,TEXT("GnomeAlchemist"))==0)
                Alchemist=!Cues.IsEmpty() && Cues[0].Text.StartsWith(TEXT("Summon.\nTell your master"));
            if(FCString::Strcmp(Voice.Npc,TEXT("ElfElder"))==0)
                Elder=!Cues.IsEmpty() && Cues[0].Text.StartsWith(TEXT("Well, look at you!\nWhat a big"));
        }
        Readable &= DockSubtitles::At(TEXT("One. Two."),5.f,1.f,1.8f)==TEXT("... ");
        UE_LOG(LogTemp,Display,TEXT("CHUCK_SUBTITLE_READABILITY cues=%d readable=%d alchemist=%d elder=%d"),CueCount,Readable,Alchemist,Elder);
        Check(Readable && Alchemist && Elder,TEXT("subtitles preserve words and timing weights, group quick phrases with adjacent sentences, and retain the smith opening pause"));
    }
    bNPCCapture = FParse::Param(FCommandLine::Get(),TEXT("ChuckNPCCapture"));
    bTownPerf = FParse::Param(FCommandLine::Get(),TEXT("ChuckTownPerf"));
    bTownWalk = FParse::Param(FCommandLine::Get(),TEXT("ChuckTownWalk"));
    bChuckPortrait = FParse::Param(FCommandLine::Get(),TEXT("ChuckPortrait"));
    bSmithCapture = FParse::Param(FCommandLine::Get(),TEXT("ChuckSmithCapture"));
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckKeeperCapture"))) { bSmithCapture=true; FilmTag=TEXT("TavernKeeper"); }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckSailorCapture"))) { bSmithCapture=true; FilmTag=TEXT("Sailor"); }   // his pipe: head and shoulders
    bDwarfCapture = FParse::Param(FCommandLine::Get(),TEXT("ChuckDwarfCapture"));
    // -ChuckTalkCapture=<tag>: only the talking close-up, of any voiced NPC (e.g. DockGuardB).
    if(FParse::Value(FCommandLine::Get(),TEXT("ChuckTalkCapture="),TalkCaptureTag)) bDwarfCapture=true;
    // -ChuckSlideTest: only the sewer's water-slide exit (stage 111), then quit.
    bSlideOnly = FParse::Param(FCommandLine::Get(),TEXT("ChuckSlideTest"));
    if(bSlideOnly) { bSmokeTest=true; TestStage=111; }
    // Legacy -ChuckZombieTest now tests its replacement rupture (stages 113-114).
    bZombieOnly = FParse::Param(FCommandLine::Get(),TEXT("ChuckZombieTest")) || FParse::Param(FCommandLine::Get(),TEXT("ChuckWallRiftTest"));
    if(bZombieOnly) { bSmokeTest=true; TestStage=113; }
    // -ChuckWallSideTest: only the side wall run (stages 116-117), then quit.
    bWallSideOnly = FParse::Param(FCommandLine::Get(),TEXT("ChuckWallSideTest"));
    if(bWallSideOnly) { bSmokeTest=true; TestStage=116; }
    // -ChuckPantryLadderTest: only the pantry's ladder, rupture and cheese jump (stages 118-124), then quit.
    bPantryOnly = FParse::Param(FCommandLine::Get(),TEXT("ChuckPantryLadderTest"));
    if(bPantryOnly) { bSmokeTest=true; TestStage=118; }
    // -ChuckVaultTest: only the speed vault (stages 125-126), then quit.
    bVaultOnly = FParse::Param(FCommandLine::Get(),TEXT("ChuckVaultTest"));
    if(bVaultOnly) { bSmokeTest=true; TestStage=125; }
    // -ChuckSprintTest: only the four-legged sprint (stages 129-130), then quit.
    bSprintOnly = FParse::Param(FCommandLine::Get(),TEXT("ChuckSprintTest"));
    if(bSprintOnly) { bSmokeTest=true; TestStage=129; }
    // -ChuckRoofTest: only the roof leaps, gable and eave (stages 131-132), then quit.
    bRoofOnly = FParse::Param(FCommandLine::Get(),TEXT("ChuckRoofTest"));
    if(bRoofOnly) { bSmokeTest=true; TestStage=131; RoofSub=0; }
    // -ChuckCheeseTest: only the cheese island's one-way trip (stages 133-134), then quit.
    bCheeseOnly = FParse::Param(FCommandLine::Get(),TEXT("ChuckCheeseTest"));
    if(bCheeseOnly) { bSmokeTest=true; TestStage=133; CheeseSub=0; }
    // -ChuckRoofSurvey: a top-down height map of what Chuck can stand on (20 cm
    // grid, Pawn channel) to Saved/RoofSurvey.csv, for planning roof routes; then quit.
    // -ChuckFlowTest (user 2026-10-12: pauses between moves): A) a side jump,
    // then the stick forward: seconds from touchdown until he moves forward at
    // 90% of walking pace; B) a roll pressed 0.12 s before he lands from a
    // drop: whether it goes off, and seconds from touchdown until it does.
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckFlowTest")))
    {
        struct FFlow { int32 Stage=0; float T=0, Touch=-1, Result=-1, Pressed=-1; FVector From; bool bAir=false; };
        TSharedPtr<FFlow> F=MakeShared<FFlow>();
        FTimerHandle Flow;
        GetWorldTimerManager().SetTimer(Flow,[this,F]()
        {
            auto* Chuck=Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
            if(!Chuck) return;
            const float Dt=GetWorld()->GetDeltaSeconds(); F->T+=Dt;
            auto* PC=Cast<APlayerController>(Chuck->GetController());
            const FString Gait=Chuck->GetGaitName();
            const bool bGround=Chuck->GetCharacterMovement()->IsMovingOnGround();
            if(F->Stage==0 && F->T>2.f)
            {
                if(PC) Chuck->DisableInput(PC);
                Chuck->ResetToDock(); Chuck->SetRunHeld(false); Chuck->SetTestStick(FVector2D::ZeroVector);
                F->Stage=1; F->T=0;
            }
            else if(F->Stage==1 && F->T>.5f)
            {
                Chuck->DodgeToward(FVector2D(1,0)); F->Stage=2; F->T=0; F->bAir=false; F->Touch=-1;
            }
            else if(F->Stage==2)
            {
                // The stick goes forward as soon as he is off the ground, and stays.
                if(!bGround) { F->bAir=true; Chuck->SetTestStickWorld(Chuck->GetActorForwardVector()); }
                if(F->bAir && bGround && F->Touch<0) { F->Touch=F->T; F->From=Chuck->GetActorLocation(); }
                const float Ahead=F->Touch<0 ? 0.f : static_cast<float>(FVector::DotProduct(Chuck->GetVelocity(),Chuck->GetActorForwardVector()));
                if(F->Touch>=0 && Ahead>.9f*ChuckClipData::WalkSpeed && F->Result<0) F->Result=F->T-F->Touch;
                if(F->T>3.f)
                {
                    UE_LOG(LogTemp,Display,TEXT("CHUCK_FLOW_SIDEJUMP_RUNON seconds=%.3f touch=%.3f gait=%s"),F->Result,F->Touch,*Gait);
                    Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock();
                    Chuck->SetActorLocation(Chuck->GetActorLocation()+FVector(0,0,70)); Chuck->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
                    F->Stage=3; F->T=0; F->Touch=-1; F->Result=-1; F->Pressed=-1;
                }
            }
            else if(F->Stage==3)
            {
                // Falling; press the roll when the floor is about 0.12 s away.
                FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(ChuckFlow),false,Chuck);
                const float Half=Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
                const FVector At=Chuck->GetActorLocation();
                const float Fall=-static_cast<float>(Chuck->GetVelocity().Z);
                if(F->Pressed<0 && !bGround && Fall>0 && GetWorld()->LineTraceSingleByChannel(Hit,At,At-FVector(0,0,300),ECC_Visibility,Q)
                    && (static_cast<float>(At.Z-Hit.ImpactPoint.Z)-Half)/Fall<.12f)
                { F->Pressed=F->T; Chuck->DodgeToward(FVector2D(0,1)); }
                if(F->Pressed>=0 && bGround && F->Touch<0) F->Touch=F->T;
                if(F->Touch>=0 && F->Result<0 && Gait==TEXT("Roll")) F->Result=F->T-F->Touch;
                if(F->T>3.f)
                {
                    UE_LOG(LogTemp,Display,TEXT("CHUCK_FLOW_AIR_ROLL pressed=%.3f touch=%.3f rolled_after=%.3f buffered=%d"),F->Pressed,F->Touch,F->Result,Chuck->GetBufferedDodges());
                    FPlatformMisc::RequestExitWithStatus(false,0);
                    F->Stage=4;
                }
            }
        },1.f/120.f,true);
    }
    // -ChuckRoofSurvey=x0,x1,y0,y1,step narrows it (and names what each trace hits).
    FString SurveyArea;
    const bool bSurveyArea=FParse::Value(FCommandLine::Get(),TEXT("ChuckRoofSurvey="),SurveyArea,false);
    if(bSurveyArea || FParse::Param(FCommandLine::Get(),TEXT("ChuckRoofSurvey")))
    {
        TArray<FString> Parts; SurveyArea.ParseIntoArray(Parts,TEXT(","));
        const bool bFine=Parts.Num()==5;
        const float X0=bFine?FCString::Atof(*Parts[0]):-3000.f, X1=bFine?FCString::Atof(*Parts[1]):3000.f;
        const float Y0=bFine?FCString::Atof(*Parts[2]):-3000.f, Y1=bFine?FCString::Atof(*Parts[3]):3000.f, Step=bFine?FCString::Atof(*Parts[4]):20.f;
        FTimerHandle Survey;
        GetWorldTimerManager().SetTimer(Survey,[this,X0,X1,Y0,Y1,Step,bFine]()
        {
            FString Csv=bFine?TEXT("x,y,z,nz,what\n"):TEXT("x,y,z,nz\n");
            FCollisionQueryParams Query(SCENE_QUERY_STAT(ChuckRoofSurvey),false);
            if(APawn* Pawn=UGameplayStatics::GetPlayerPawn(this,0)) Query.AddIgnoredActor(Pawn);
            int32 Hits=0;
            for(float X=X0;X<=X1;X+=Step) for(float Y=Y0;Y<=Y1;Y+=Step)
            {
                FHitResult Hit;
                if(GetWorld()->LineTraceSingleByChannel(Hit,FVector(X,Y,2500),FVector(X,Y,-300),ECC_Pawn,Query))
                {
                    Csv+=FString::Printf(TEXT("%.0f,%.0f,%.1f,%.3f"),X,Y,Hit.ImpactPoint.Z,Hit.ImpactNormal.Z);
                    if(bFine) Csv+=FString::Printf(TEXT(",%s/%s#%d"),*GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()),Hit.Item);
                    Csv+=TEXT("\n"); ++Hits;
                }
            }
            const FString Path=FPaths::ProjectSavedDir()/TEXT("RoofSurvey.csv");
            FFileHelper::SaveStringToFile(Csv,*Path);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_ROOF_SURVEY hits=%d file=%s"),Hits,*Path);
            FPlatformMisc::RequestExitWithStatus(false,0);
        },3.f,false);
    }
}

namespace
{
    // A lamp on a review camera, for looking at someone in the dark sewer (its own lighting channel too).
    void SetReviewLamp(AActor* Camera, bool bOn)
    {
        if(!Camera) return;
        auto* Lamp=Camera->FindComponentByClass<UPointLightComponent>();
        if(!Lamp && bOn)
        {
            Lamp=NewObject<UPointLightComponent>(Camera); Lamp->SetupAttachment(Camera->GetRootComponent());
            Lamp->SetIntensity(5000.f); Lamp->SetAttenuationRadius(1000.f); Lamp->SetLightColor(FLinearColor(.9f,.88f,.82f));
            Lamp->SetLightingChannels(true,true,false); Lamp->SetCastShadows(true); Lamp->RegisterComponent();
        }
        if(Lamp) Lamp->SetVisibility(bOn);
    }
}

void ADockGameMode::TickNPCCapture(float DeltaSeconds)
{
    struct FShot { const TCHAR* Name; float Distance, Yaw, Height, Aim, Fov; };
    static const FShot Shots[] = {
        {TEXT("Front"),320.f,0.f,100.f,92.f,62.f}, {TEXT("ThreeQuarter"),320.f,40.f,100.f,92.f,62.f},
        {TEXT("Back"),190.f,180.f,100.f,92.f,80.f}, {TEXT("Face"),80.f,25.f,166.f,162.f,40.f},
        {TEXT("Scratched"),260.f,60.f,100.f,92.f,62.f},     // a scratch is triggered as this shot starts
        {TEXT("Wide"),420.f,-25.f,230.f,90.f,85.f},       // the place he stands in
        {TEXT("Hands"),130.f,15.f,0.f,0.f,40.f},          // close on the hands (heights from his eyes: the gnome's sleeves)
        {TEXT("Head"),55.f,15.f,0.f,0.f,40.f},            // close on the head itself, wherever it is (2026-10-28 faces and beards)
        {TEXT("RatEye"),95.f,10.f,0.f,0.f,40.f},          // the face as Chuck sees it: from 55 cm up, a metre off
        {TEXT("HeadBack"),60.f,150.f,0.f,0.f,40.f},       // hair: the back of the head (ponytails, braids, hats) (2026-10-29)
        {TEXT("HeadSide"),60.f,90.f,0.f,0.f,40.f},
        {TEXT("Far"),900.f,30.f,0.f,0.f,62.f} };          // the head as play sees it from across the square
    // -ChuckNPCShots=Head,HeadBack films only those shots.
    static TArray<int32> Pick;
    if(!Pick.Num())
    {
        FString Only; TArray<FString> Names;
        if(FParse::Value(FCommandLine::Get(),TEXT("ChuckNPCShots="),Only,false)) Only.ParseIntoArray(Names,TEXT(","));
        for(int32 I=0;I<UE_ARRAY_COUNT(Shots);++I) if(!Names.Num() || Names.Contains(Shots[I].Name)) Pick.Add(I);
    }
    const int32 ShotCount=Pick.Num();
    constexpr float Settle=3.f, Each=1.2f;
    NPCCaptureTime+=DeltaSeconds;
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    if(APawn* Chuck=UGameplayStatics::GetPlayerPawn(this,0)) Chuck->SetActorHiddenInGame(true);
    // -ChuckNPCTag=<tag> films just that one (e.g. ElfElder).
    TArray<TWeakObjectPtr<ADockNPC>> NPCs=ADockNPC::All();
    FString OnlyTag;
    if(FParse::Value(FCommandLine::Get(),TEXT("ChuckNPCTag="),OnlyTag)) NPCs.RemoveAll([&](const TWeakObjectPtr<ADockNPC>& N){ return !N.IsValid() || !N->ActorHasTag(*OnlyTag); });
    if(NPCCaptureTime<Settle || !PC) return;
    const int32 Step=FMath::FloorToInt((NPCCaptureTime-Settle)/Each);
    if(Step>=NPCs.Num()*ShotCount) { FPlatformMisc::RequestExit(false); return; }
    ADockNPC* NPC=NPCs[Step/ShotCount].Get();
    const FShot& Shot=Shots[Pick[Step%ShotCount]];
    if(!NPC) return;
    if(Step!=NPCShot)
    {
        if(!NPCCamera.IsValid()) NPCCamera=GetWorld()->SpawnActor<ACameraActor>();
        const FVector Feet=NPC->GetActorLocation()-FVector(0,0,NPC->GetSimpleCollisionHalfHeight());
        const FVector Dir=NPC->GetActorForwardVector().RotateAngleAxis(Shot.Yaw,FVector::UpVector);
        // The face shot is aimed from each body's own eye height (a 166 cm woman, a 183 cm guard).
        const float Lift=Shot.Distance<100.f ? NPC->GetEyeHeight()-167.f : 0.f;
        const bool bHands=FCString::Strcmp(Shot.Name,TEXT("Hands"))==0;
        const FVector At=Feet+Dir*Shot.Distance+FVector(0,0,bHands ? NPC->GetEyeHeight()*.75f : Shot.Height+Lift);
        NPCCamera->SetActorLocationAndRotation(At,(Feet+FVector(0,0,bHands ? NPC->GetEyeHeight()*.6f : Shot.Aim+Lift)-At).Rotation());
        const bool bHead=FString(Shot.Name).StartsWith(TEXT("Head")) || FCString::Strcmp(Shot.Name,TEXT("Far"))==0, bRat=FCString::Strcmp(Shot.Name,TEXT("RatEye"))==0;
        if(bHead || bRat)
        {
            // Aimed at the head bone's own place (a turned head, a seated elf, a short dwarf), a little below the eyes.
            const FVector HeadAt=NPC->GetHeadLocation()-FVector(0,0,4.f);
            FVector From=HeadAt+Dir*Shot.Distance;
            if(bRat) From.Z=Feet.Z+55.f;
            NPCCamera->SetActorLocationAndRotation(From,(HeadAt-From).Rotation());
        }
        if(NPC->IsBobert() && FCString::Strcmp(Shot.Name,TEXT("Wide"))!=0)
        {
            // He lies in his barrel (its mouth his forward): every shot but the wide one looks in at his face from
            // outside the mouth, at a third of the distance and a little above him, as the rat or the camera would.
            const FVector HeadAt=NPC->GetHeadLocation();
            const FVector In=HeadAt+Dir*FMath::Max(60.f,Shot.Distance*.35f)+FVector(0,0,Shot.Distance<100.f ? 4.f : 22.f);
            NPCCamera->SetActorLocationAndRotation(In,(HeadAt-In).Rotation());
        }
        NPCCamera->GetCameraComponent()->SetFieldOfView(Shot.Fov);
        PC->SetViewTarget(NPCCamera.Get());
        SetReviewLamp(NPCCamera.Get(),NPC->IsHostile());   // the zombie stands in the dark
        NPCShot=Step; bNPCShotTaken=false;
        if(FCString::Strcmp(Shot.Name,TEXT("Scratched"))==0) NPC->TakeScratch(NPC->GetActorLocation()+NPC->GetActorForwardVector()*50.f);
        if(FCString::Strcmp(Shot.Name,TEXT("Face"))==0 || FCString::Strcmp(Shot.Name,TEXT("RatEye"))==0) NPC->StartVoiceLine(0);   // voiced NPCs are caught mid-line
    }
    else if(!bNPCShotTaken && NPCCaptureTime-Settle-Step*Each>.8f)
    {
        // Named by its tag (two NPCs can share a display name: the gate guards).
        const FString Name=NPC->Tags.Num() ? NPC->Tags[0].ToString() : (NPC->DisplayName.IsEmpty() ? NPC->GetName() : NPC->DisplayName).Replace(TEXT(" "),TEXT(""));
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/NPC_%s_%s.png"),*Name,Shot.Name),false,false);
        bNPCShotTaken=true;
        UE_LOG(LogTemp,Display,TEXT("CHUCK_NPC_SHOT %s %s look=(%.1f,%.1f) watching=%d turn=%.1f mocap=%d hand_out=%.1f straight_out_deg=%.1f ahead=%.1f curl=%.1f"),*Name,Shot.Name,
            NPC->GetLookAngles().X,NPC->GetLookAngles().Y,NPC->IsWatchingChuck()?1:0,NPC->GetBodyTurn(),NPC->HasMocap()?1:0,
            NPC->GetWiderHandReach(),NPC->GetStraightArmOut(),NPC->GetHandsForward(),NPC->GetFingerCurl());
    }
}

void ADockGameMode::TickDwarfCapture(float DeltaSeconds)
{
    // Saved/Screenshots/Windows/Dwarf/<angle>_<view>.png: the rat 60 cm from him at each angle off his facing.
    const float Angles[]={0.f,55.f,110.f,-55.f,-110.f};
    constexpr float Settle=3.f, Hold=3.5f;
    DwarfCaptureTime+=DeltaSeconds;
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    auto* Chuck=Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    TArray<AActor*> Found;
    UGameplayStatics::GetAllActorsWithTag(this,TalkCaptureTag.IsEmpty() ? FName(TEXT("Dwarf")) : FName(*TalkCaptureTag),Found);
    auto* Dwarf=Found.Num() ? Cast<ADockNPC>(Found[0]) : nullptr;
    if(!PC || !Chuck || !Dwarf || DwarfCaptureTime<Settle) return;
    const int32 Step=TalkCaptureTag.IsEmpty() ? FMath::FloorToInt((DwarfCaptureTime-Settle)/Hold) : UE_ARRAY_COUNT(Angles);   // talk only
    const FVector Feet=Dwarf->GetActorLocation()-FVector(0,0,Dwarf->GetSimpleCollisionHalfHeight());
    if(Step>=UE_ARRAY_COUNT(Angles))
    {
        const bool Subtitles=FParse::Param(FCommandLine::Get(),TEXT("ChuckSubtitleCapture"));
        // Then he speaks his line to the rat in front of him: a face close-up every 0.25 s (Dwarf/talk_##.png).
        const float Talk=DwarfCaptureTime-Settle-(TalkCaptureTag.IsEmpty() ? UE_ARRAY_COUNT(Angles)*Hold : 0.f);
        if(Talk>(Subtitles ? 20.f : 8.f)) { FPlatformMisc::RequestExit(false); return; }
        if(DwarfShot!=100)
        {
            DwarfShot=100; DwarfFrame=0;
            Chuck->ResetToDock();
            const FVector Ahead=Dwarf->GetActorForwardVector();
            Chuck->SetActorLocation(Feet+Ahead*80.f+FVector(0,0,36.f));
            Chuck->SetActorRotation((-Ahead).Rotation());
        }
        if(!NPCCamera.IsValid()) NPCCamera=GetWorld()->SpawnActor<ACameraActor>();   // talk-only runs skip the angle shots that make it
        PC->SetViewTarget(NPCCamera.Get());
        if(Talk>=1.f && DwarfFrame==0)
        {
            if(Subtitles) Chuck->Interact(); else Dwarf->StartVoiceLine(0);
        }
        const FVector Eye=Feet+FVector(0,0,Dwarf->GetEyeHeight()-12.f);
        // From the side away from the pole in his or her hand (+ is to their right).
        const float Side=Dwarf->HasSpear() && Dwarf->GetPoleSide()==0 ? 30.f : -30.f;
        const FVector From=Eye+Dwarf->GetActorForwardVector().RotateAngleAxis(Side,FVector::UpVector)*85.f-FVector(0,0,22.f);
        NPCCamera->SetActorLocationAndRotation(From,(Eye-From).Rotation());
        NPCCamera->GetCameraComponent()->SetFieldOfView(38.f);
        if(Talk>=1.f+DwarfFrame*(Subtitles ? 1.f : .25f) && Talk<(Subtitles ? 19.f : 7.2f))
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/%s/talk_%02d.png"),TalkCaptureTag.IsEmpty() ? TEXT("Dwarf") : *TalkCaptureTag,DwarfFrame),Subtitles,false);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_DWARF_TALK_FRAME %02d t=%.2f speaking=%d jaw_deg=%.1f blinks=%d look=(%.1f,%.1f)"),DwarfFrame,Talk-1.f,
                Dwarf->IsSpeaking() ? 1 : 0,Dwarf->GetJawOpen(),Dwarf->GetBlinks(),Dwarf->GetLookAngles().X,Dwarf->GetLookAngles().Y);
            ++DwarfFrame;
        }
        return;
    }
    const FVector Home=FRotator(0.f,ADockNPC::DwarfYaw,0.f).Vector();   // where he was placed facing (SpawnTownsfolk)
    if(Step!=DwarfShot)
    {
        DwarfShot=Step;
        Chuck->ResetToDock();
        const FVector Dir=Home.RotateAngleAxis(Angles[Step],FVector::UpVector);
        Chuck->SetActorLocation(Feet+Dir*60.f+FVector(0,0,36.f));
        Chuck->SetActorRotation((-Dir).Rotation());
        if(!NPCCamera.IsValid()) NPCCamera=GetWorld()->SpawnActor<ACameraActor>();
        PC->SetViewTarget(NPCCamera.Get());
    }
    const float In=DwarfCaptureTime-Settle-Step*Hold;
    for(int32 View=0;View<2;++View)
    {
        const float At=2.4f+View*.6f;
        if(In<At-.3f || In-DeltaSeconds>=At) continue;
        // Views from in front of where he now faces, either side.
        const FVector Face=Dwarf->GetActorForwardVector().RotateAngleAxis(View ? -40.f : 40.f,FVector::UpVector);
        const FVector Eye=Feet+Face*240.f+FVector(0,0,120.f);
        NPCCamera->SetActorLocationAndRotation(Eye,(Feet+FVector(0,0,85.f)-Eye).Rotation());
        NPCCamera->GetCameraComponent()->SetFieldOfView(50.f);
        if(In>=At)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Dwarf/%+04.0f_%s.png"),Angles[Step],View ? TEXT("left") : TEXT("right")),false,false);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_DWARF_FRAME angle=%.0f view=%d look=(%.1f,%.1f) turn=%.1f axe_shoulder_gap_cm=%.1f grip_error_cm=%.1f"),
                Angles[Step],View,Dwarf->GetLookAngles().X,Dwarf->GetLookAngles().Y,Dwarf->GetBodyTurn(),Dwarf->GetAxeShoulderGap(),Dwarf->GetSpearGripError());
        }
    }
}

void ADockGameMode::TickSmithCapture(float DeltaSeconds)
{
    // Frames of the smith's work for motion review: Saved/Screenshots/Windows/Smith/frame###.png.
    const bool bSlow=FilmTag==TEXT("TavernKeeper") || FilmTag==TEXT("Sailor");   // the keeper's round and the sailor's pipe are slower and longer
    const float Settle=4.f, Step=bSlow ? .25f : .06f, Length=FilmTag==TEXT("Sailor") ? 14.f : bSlow ? 30.f : 4.8f;
    SmithCaptureTime+=DeltaSeconds;
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    if(APawn* Chuck=UGameplayStatics::GetPlayerPawn(this,0)) Chuck->SetActorHiddenInGame(true);
    TArray<AActor*> Found;
    UGameplayStatics::GetAllActorsWithTag(this,FilmTag,Found);
    auto* Smith=Found.Num() ? Cast<ADockNPC>(Found[0]) : nullptr;
    if(!PC || !Smith) return;
    const bool bKeeper=Smith->IsKeeper() || Smith->IsSailor();
    // The sailor speaks his line 3 s into the film: the pipe comes out to his chest while he talks.
    if(Smith->IsSailor() && SmithCaptureTime-DeltaSeconds<Settle+3.f && SmithCaptureTime>=Settle+3.f) Smith->StartVoiceLine(0);   // behind his counter: a closer, higher view over it; the sailor's pipe, close
    if(!NPCCamera.IsValid())
    {
        NPCCamera=GetWorld()->SpawnActor<ACameraActor>();
        const FVector Feet=Smith->GetActorLocation()-FVector(0,0,Smith->GetSimpleCollisionHalfHeight());
        const bool bSailor=Smith->IsSailor();
        const FVector At=Feet+Smith->GetActorForwardVector().RotateAngleAxis(bKeeper ? 25.f : 35.f,FVector::UpVector)*(bSailor ? 150.f : bKeeper ? 190.f : 330.f)+FVector(0,0,bSailor ? 160.f : bKeeper ? 175.f : 140.f);
        NPCCamera->SetActorLocationAndRotation(At,(Feet+FVector(0,0,bSailor ? 140.f : bKeeper ? 125.f : 105.f)-At).Rotation());
        NPCCamera->GetCameraComponent()->SetFieldOfView(bKeeper ? 45.f : 55.f);
        PC->SetViewTarget(NPCCamera.Get());
    }
    if(SmithCaptureTime<Settle) return;
    if(SmithCaptureTime>Settle+Length) { FPlatformMisc::RequestExit(false); return; }
    if(SmithCaptureTime>=SmithNextFrame)
    {
        SmithNextFrame=FMath::Max(SmithNextFrame+Step,SmithCaptureTime);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/%s/frame%03d.png"),FilmTag==TEXT("TavernKeeper") ? TEXT("Keeper") : FilmTag==TEXT("Sailor") ? TEXT("Sailor") : TEXT("Smith"),SmithFrame),false,false);
        UE_LOG(LogTemp,Display,TEXT("CHUCK_SMITH_FRAME %03d t=%.2f strikes=%d taps=%d"),SmithFrame,SmithCaptureTime-Settle,Smith->GetStrikes(),Smith->GetTaps());
        ++SmithFrame;
    }
}

void ADockGameMode::Check(bool Passed,const TCHAR* Description)
{
    if(!Passed) ++TestFailures;
    UE_LOG(LogTemp,Display,TEXT("CHUCK_TEST %s: %s"),Passed ? TEXT("PASS") : TEXT("FAIL"),Description);
}

void ADockGameMode::ProbeLockedPaws(AChuckCharacter* Chuck,float DeltaSeconds)
{
    // World speed of paws the pose holds locked in stance (settle steps excluded).
    const FChuckAnimResult Pose=Chuck->GetChuckAnim() ? Chuck->GetChuckAnim()->GetResult() : FChuckAnimResult();
    if(Pose.Evaluations==LocoEvaluations) return;
    for(int32 I=0; I<2; ++I)
    {
        const bool bLocked=Pose.LockAlpha[I]>=1.f && !Pose.bSettling[I];
        if(LocoEvaluations>=0 && bLocoLocked[I] && bLocked)
        {
            LocoMaxSlip=FMath::Max(LocoMaxSlip,static_cast<float>(FVector::Dist(Pose.BallWorld[I],LocoFoot[I]))/FMath::Max(DeltaSeconds,.001f));
            ++LocoSamples;
        }
        LocoFoot[I]=Pose.BallWorld[I]; bLocoLocked[I]=bLocked;
    }
    LocoEvaluations=Pose.Evaluations;
}

float ADockGameMode::FeyLoud[7]={0,0,0,0,0,0,0};
float ADockGameMode::CabinMusicAt=-1.f;
double ADockGameMode::CabinMusicStamp=-100.0;
double ADockGameMode::FeyLoudAt[7]={0,0,0,0,0,0,0};

void ADockGameMode::FadeOutMusic(float Seconds)
{
    for(const TWeakObjectPtr<UAudioComponent>& Track : MusicTracks)
        if(Track.IsValid() && Track->IsPlaying()) Track->FadeOut(Seconds,0.f);
}
int32 ADockGameMode::CountMusicPlaying() const
{
    int32 N = 0; for (const TWeakObjectPtr<UAudioComponent>& Track : MusicTracks) N += Track.IsValid() && Track->IsPlaying(); return N;
}
void ADockGameMode::PlayDesertArrival()
{
    // (2026-12-17) through the portal: every other score goes, any hold is lifted, the arrival's track from its start
    FadeOutMusic(1.5f); MusicHoldUntil=-1;
    if(DesertArrivalTrack.IsValid()) DesertArrivalTrack->FadeIn(.4f,.55f,0.f);
    bDesertArrived=false;
    UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_DESERT_ARRIVAL score=%d"),DesertArrivalTrack.IsValid());
}
void ADockGameMode::PlayDocks()
{
    // (2026-12-25) home again: the docks' own track from its start (it was put out for his return's scene)
    if(MusicTracks.Num() && MusicTracks[0].IsValid()) MusicTracks[0]->FadeIn(4.f,.45f,0.f);
}
void ADockGameMode::DesertArrived()
{
    if(bDesertArrived) return;
    bDesertArrived=true;
    // the arrival's track out over a few seconds while the desert's comes in under it from its start
    if(DesertArrivalTrack.IsValid() && DesertArrivalTrack->IsPlaying()) DesertArrivalTrack->FadeOut(3.5f,0.f);
    if(DesertTrack.IsValid()) { if(DesertTrack->IsPlaying()) DesertTrack->AdjustVolume(2.5f,.5f); else DesertTrack->FadeIn(2.5f,.5f,0.f); }
    UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_DESERT_ARRIVED score=%d"),DesertTrack.IsValid());
}
bool ADockGameMode::IsDesertArrivalPlaying() const { return DesertArrivalTrack.IsValid() && DesertArrivalTrack->IsPlaying(); }
void ADockGameMode::HoldMusic(float Seconds)
{
    MusicHoldUntil = GetWorld()->GetTimeSeconds() + Seconds;
    UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_HOLD seconds=%.1f"),Seconds);
}
bool ADockGameMode::GetEncounterMusicTime(const UWorld* World, double& OutSeconds, float* OutLength)
{
    const ADockGameMode* GM=World ? Cast<ADockGameMode>(World->GetAuthGameMode()) : nullptr;
    if(!GM || !GM->EncounterTrack.IsValid() || !GM->EncounterTrack->IsPlaying() || GM->EncounterHeardAt<0) return false;
    const double Since=FPlatformTime::Seconds()-GM->EncounterHeardAt;
    if(Since>1.0) return false;
    OutSeconds=GM->EncounterPos+FMath::Min(Since,.25);
    if(OutLength) *OutLength=GM->EncounterLength;
    return true;
}
void ADockGameMode::SeekEncounterMusic(const UWorld* World, float LoopPos, float Dip)
{
    ADockGameMode* GM=World ? Cast<ADockGameMode>(World->GetAuthGameMode()) : nullptr;
    if(!GM || !GM->EncounterTrack.IsValid()) return;
    UAudioComponent* Track=GM->EncounterTrack.Get();
    if(Track->IsPlaying()) Track->AdjustVolume(Dip,0.f);
    FTimerHandle Seek;
    GM->GetWorldTimerManager().SetTimer(Seek,[Wk=TWeakObjectPtr<UAudioComponent>(Track),Self=TWeakObjectPtr<ADockGameMode>(GM),LoopPos](){
        if(!Wk.IsValid()) return;
        if(Self.IsValid()) Self->EncounterLast=-1.f;   // (a jump, not a loop)
        Wk->FadeIn(.8f,.6f,LoopPos);
    },FMath::Max(Dip,.01f),false);
    UE_LOG(LogTemp,Display,TEXT("CHUCK_ENCOUNTER_MUSIC_SEEK to=%.2f dip=%.2f"),LoopPos,Dip);
}
void ADockGameMode::UpdateMusicDuck(float DeltaSeconds)
{
    constexpr float MusicDuckLevel = .35f;            // about -9 dB under a speaking NPC
    constexpr float DuckDown = 4.f, DuckUp = .9f;      // per second: under in a quarter second, back over about a second
    constexpr float DuckHold = .4f;                    // s after the line before the music returns
    bool bSpeech = false;
    // The tavern's night talk runs all night: it ducks the music only for a rat in the room.
    const APawn* Listener = UGameplayStatics::GetPlayerPawn(this,0);
    const bool bInTavern = Listener && ADockNPC::InTavern(Listener->GetActorLocation());
    for(const TWeakObjectPtr<ADockNPC>& Entry : ADockNPC::All()) bSpeech |= Entry.IsValid() && Entry->IsSpeaking() && (!Entry->IsAmbientSpeaking() || bInTavern);
    // (2026-12-29) The Crossroads trio, and Zephyros at his desk and in his scene.
    if(Listener) bSpeech |= AFeyTrio::IsHeard(Listener->GetActorLocation()) || AFeyZephyros::IsHeard();
    // The sanctum heroes' lines (TempleHeroTalk.cpp) duck the boss music the same way.
    if(const ATempleSanctumBattle* Battle=ATempleSanctumBattle::Get(GetWorld())) bSpeech |= Battle->IsHeroSpeaking();
    if(const ADesertTrio* Last=ADesertTrio::Get(GetWorld())) bSpeech |= Last->IsVoiceHeard();   // (2026-12-30)
    // (and the trio's at the fortress; the fiend's Infernal lines duck it much less, 2026-11-18, the user: "dont decrease music
    // volume as much when Fiend is talking")
    constexpr float FiendDuckLevel = .72f;            // about -3 dB
    bool bFiend = false;
    if(const ATempleSanctumBattle* Fort=ATempleSanctumBattle::GetFortress(GetWorld())) { bFiend = Fort->IsFiendSpeaking(); bSpeech |= Fort->IsHeroSpeaking() && !bFiend; }
    if(bSpeech) DuckLevelNow = MusicDuckLevel; else if(bFiend) DuckLevelNow = FiendDuckLevel;
    DuckQuiet = bSpeech || bFiend ? 0.f : DuckQuiet + DeltaSeconds;
    // At night, from the crate staircase to the tavern, the music stays down under the tavern's talk.
    const bool bByTavern = Listener && ADockNPC::NearTavernAtNight(Listener->GetActorLocation());
    const float Target = bByTavern ? MusicDuckLevel : DuckQuiet < DuckHold ? DuckLevelNow : 1.f;
    MusicDuck = FMath::FInterpConstantTo(MusicDuck, Target, DeltaSeconds, Target < MusicDuck ? DuckDown : DuckUp);
    DuckLowest = FMath::Min(DuckLowest, MusicDuck);
    if(DuckLowest < .5f && MusicDuck > .99f) bDuckRecovered = true;
    // The ship's concertina version: up to about 2.3 dB louder close by the concertina player, down to about 2.5 dB
    // quieter from 14 m on (user 2026-11-02: "not dramatically, i want to hear it from all points of the weather deck").
    if(ConcertinaTrack.IsValid())
    {
        const float Dist=Listener ? FVector::Dist(Listener->GetActorLocation(),::ShipScore::ConcertinaSource()) : 1e6f;
        ConcertinaNear=FMath::Lerp(1.3f,.75f,FMath::SmoothStep(150.f,1400.f,Dist));
    }
    // The ship's storm (2026-11-03, ShipStorm.h): the music sinks under the gale, to about half; the storm's own tracks
    // (2026-11-04) only a little, being written for it.
    const AShipStorm* Storm=AShipStorm::Get(GetWorld());
    const float StormDuck=Storm ? 1.f-.45f*Storm->GetWind() : 1.f, StormTrackDuck=1.f;   // (the storm's own tracks are not ducked under it: 2026-11-05)
    for(const TWeakObjectPtr<UAudioComponent>& Track : MusicTracks)
        if(Track.IsValid()) Track->SetVolumeMultiplier(MusicDuck*AFeyDelights::MusicDip*(StormTracks.Contains(Track) ? StormTrackDuck : StormDuck)*(Track==ConcertinaTrack ? ConcertinaNear : 1.f));   // (MusicDip: in a Feywild fairy ring, 2026-11-24)
}

void ADockGameMode::TickChuckPortrait(float DeltaSeconds)
{
    // Chuck's head, eyes and neck (2026-10-31, user: "his head-to-body join ... more naturally like a rat ...
    // less like a felt doll", and his eyes). Fixed views about him as he stands idle: yaw from his front,
    // distance, aim height above his feet, field of view. Saved/Screenshots/Windows/ChuckPortrait_<Name>.png.
    struct FShot { const TCHAR* Name; float Yaw, Distance, CamHeight, AimHeight, Fov; };
    static const FShot Shots[] = {
        {TEXT("Body"),0.f,190.f,40.f,34.f,40.f}, {TEXT("BodyQuarter"),35.f,190.f,40.f,34.f,40.f},
        {TEXT("BodySide"),90.f,190.f,40.f,34.f,40.f}, {TEXT("BodyBack"),180.f,190.f,45.f,36.f,40.f},
        {TEXT("Head"),0.f,85.f,56.f,52.f,30.f}, {TEXT("HeadQuarter"),35.f,85.f,56.f,52.f,30.f},
        {TEXT("HeadSide"),90.f,85.f,55.f,51.f,30.f}, {TEXT("HeadBack"),150.f,85.f,60.f,50.f,30.f},
        {TEXT("Eye"),30.f,45.f,58.f,57.f,22.f}, {TEXT("RatHeight"),20.f,150.f,35.f,45.f,50.f} };
    constexpr float Settle=4.f, Each=1.2f;
    PortraitTime+=DeltaSeconds;
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    auto* Chuck=Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if(!PC || !Chuck) return;
    if(PortraitShot<0) { Chuck->DisableInput(PC); for(const TWeakObjectPtr<ADockNPC>& N : ADockNPC::All()) if(N.IsValid()) N->SetActorHiddenInGame(true); PortraitShot=-2; }
    if(PortraitTime<Settle) return;
    const int32 Step=FMath::FloorToInt((PortraitTime-Settle)/Each);
    if(Step>=UE_ARRAY_COUNT(Shots)) { FPlatformMisc::RequestExit(false); return; }
    const FShot& Shot=Shots[Step];
    if(Step!=PortraitShot)
    {
        if(!NPCCamera.IsValid()) NPCCamera=GetWorld()->SpawnActor<ACameraActor>();
        const FVector Feet=Chuck->GetActorLocation()-FVector(0,0,Chuck->GetSimpleCollisionHalfHeight());
        const FVector Dir=Chuck->GetActorForwardVector().RotateAngleAxis(Shot.Yaw,FVector::UpVector);
        const FVector From=Feet+Dir*Shot.Distance+FVector(0,0,Shot.CamHeight), At=Feet+FVector(0,0,Shot.AimHeight);
        NPCCamera->SetActorLocationAndRotation(From,(At-From).Rotation());
        NPCCamera->GetCameraComponent()->SetFieldOfView(Shot.Fov);
        PC->SetViewTarget(NPCCamera.Get());
        PortraitShot=Step; bPortraitTaken=false;
    }
    else if(!bPortraitTaken && PortraitTime-Settle-Step*Each>.8f)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/ChuckPortrait_%s.png"),Shot.Name),false,false);
        bPortraitTaken=true;
    }
}

void ADockGameMode::TickTownPerf(float DeltaSeconds)
{
    // Waterdeep's cost with the townsfolk's strand hair (2026-10-30, user: "waterdeep is a bit laggy now").
    // For each haired NPC two views, as play sees them: close (3 m, Chuck's camera on a conversation) and
    // across the square (12 m); each held 3 s, timed after a second to settle. Then every view again with
    // all the grooms hidden. No vsync or frame cap, so the times are what the frame costs.
    constexpr float Settle=4.f, Each=3.f, Skip=1.f;
    static const float Dists[]={300.f,1200.f};
    TownPerfTime+=DeltaSeconds;
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    // -ChuckTownPerfPlay: as play is: Chuck in front of each NPC, seen through his own camera, his fur on.
    static const bool bPlay=FParse::Param(FCommandLine::Get(),TEXT("ChuckTownPerfPlay"));
    APawn* Chuck=UGameplayStatics::GetPlayerPawn(this,0);
    if(Chuck && !bPlay) Chuck->SetActorHiddenInGame(true);
    TArray<TWeakObjectPtr<ADockNPC>> NPCs=ADockNPC::All();
    NPCs.RemoveAll([](const TWeakObjectPtr<ADockNPC>& N){ TArray<UGroomComponent*> G; if(N.IsValid()) N->GetComponents(G); return !N.IsValid() || !G.Num(); });
    if(TownPerfStep<0)
    {
        GEngine->Exec(GetWorld(),TEXT("r.VSync 0")); GEngine->Exec(GetWorld(),TEXT("t.MaxFPS 0"));
        TownPerfStep=-2;
    }
    if(TownPerfTime<Settle || !PC || !NPCs.Num()) return;
    const int32 Views=NPCs.Num()*UE_ARRAY_COUNT(Dists);
    const int32 Step=FMath::FloorToInt((TownPerfTime-Settle)/Each);
    auto Report=[&]()
    {
        if(TownPerfStep<0 || !TownPerfFrames) return;
        const int32 View=TownPerfStep%Views; const bool bHair=TownPerfStep<Views;
        const ADockNPC* N=NPCs[View/UE_ARRAY_COUNT(Dists)].Get();
        const FString Name=N && N->Tags.Num() ? N->Tags[0].ToString() : TEXT("?");
        const double Ms=TownPerfMs/TownPerfFrames, Gpu=TownPerfGpu/TownPerfFrames;
        UE_LOG(LogTemp,Display,TEXT("CHUCK_TOWN_PERF_VIEW hair=%d npc=%s dist_m=%.0f frame_ms=%.2f gpu_ms=%.2f worst_ms=%.1f frames=%d"),
            bHair?1:0,*Name,Dists[View%UE_ARRAY_COUNT(Dists)]/100.f,Ms,Gpu,TownPerfWorst,TownPerfFrames);
        if(TownPerfSums.Num()<4) TownPerfSums.SetNumZeroed(4);
        TownPerfSums[bHair?0:2]+=Gpu; TownPerfSums[bHair?1:3]+=Ms;
    };
    if(Step>=2*Views)
    {
        Report();
        UE_LOG(LogTemp,Display,TEXT("CHUCK_TOWN_PERF views=%d hair_gpu_ms=%.2f hair_frame_ms=%.2f nohair_gpu_ms=%.2f nohair_frame_ms=%.2f"),Views,
            TownPerfSums[0]/Views,TownPerfSums[1]/Views,TownPerfSums[2]/Views,TownPerfSums[3]/Views);
        FPlatformMisc::RequestExit(false); return;
    }
    if(Step!=TownPerfStep)
    {
        Report();
        TownPerfStep=Step; TownPerfFrames=0; TownPerfMs=TownPerfGpu=TownPerfWorst=0;
        const bool bHair=Step<Views;
        for(const TWeakObjectPtr<ADockNPC>& N : ADockNPC::All())
        {
            TArray<UGroomComponent*> G; if(N.IsValid()) N->GetComponents(G);
            for(UGroomComponent* C : G) C->SetVisibility(bHair);
        }
        const int32 View=Step%Views;
        ADockNPC* NPC=NPCs[View/UE_ARRAY_COUNT(Dists)].Get();
        if(!NPCCamera.IsValid()) NPCCamera=GetWorld()->SpawnActor<ACameraActor>();
        const FVector Head=NPC->GetHeadLocation();
        const FVector Dir=NPC->GetActorForwardVector().RotateAngleAxis(25.f,FVector::UpVector);
        const float D=Dists[View%UE_ARRAY_COUNT(Dists)];
        const FVector From=Head+Dir*D+FVector(0,0,D*.12f);
        if(bPlay && Chuck)
        {
            // Chuck on the ground D out, facing the NPC; his camera behind him.
            FVector Feet=NPC->GetActorLocation()-FVector(0,0,NPC->GetSimpleCollisionHalfHeight())+Dir*D;
            Feet.Z+=Chuck->GetSimpleCollisionHalfHeight()+2.f;
            Chuck->TeleportTo(Feet,FRotator(0,(-Dir).Rotation().Yaw,0));
            if(AController* C=Chuck->GetController()) C->SetControlRotation(FRotator(-10,(-Dir).Rotation().Yaw,0));
            PC->SetViewTarget(Chuck);
            return;
        }
        NPCCamera->SetActorLocationAndRotation(From,(Head-From).Rotation());
        NPCCamera->GetCameraComponent()->SetFieldOfView(90.f);
        PC->SetViewTarget(NPCCamera.Get());
        return;
    }
    if(TownPerfTime-Settle-Step*Each<Skip) return;
    static const bool bShots=FParse::Param(FCommandLine::Get(),TEXT("ChuckTownPerfShots"));
    if(bShots && Step<Views && TownPerfFrames==30)   // one still of each hair-on view (a settings comparison)
    {
        const ADockNPC* N=NPCs[(Step%Views)/UE_ARRAY_COUNT(Dists)].Get();
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/TownPerf_%s_%.0f.png"),
            N && N->Tags.Num() ? *N->Tags[0].ToString() : TEXT("NPC"),Dists[Step%UE_ARRAY_COUNT(Dists)]/100.f),false,false);
    }
    const double Gpu=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
    TownPerfMs+=DeltaSeconds*1000.; TownPerfGpu+=Gpu; ++TownPerfFrames; TownPerfWorst=FMath::Max(TownPerfWorst,(double)DeltaSeconds*1000.);
}

void ADockGameMode::TickTownWalk(float DeltaSeconds)
{
    // Waterdeep in motion (2026-10-31, user: "waterdeep is still laggy"). The fixed views of -ChuckTownPerf
    // stood still; this walks Chuck from townsperson to townsperson (nearest first) at play settings (vsync
    // and frame cap off, so the times are the cost). A leg that takes over 12 s (blocked) teleports on.
    constexpr float Settle=5.f, MaxTime=150.f, LegLimit=12.f;
    TownWalkTime+=DeltaSeconds;
    ACharacter* Chuck=Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    if(TownWalkTarget<0)
    {
        GEngine->Exec(GetWorld(),TEXT("r.VSync 0")); GEngine->Exec(GetWorld(),TEXT("t.MaxFPS 0"));
        TownWalkTarget=0;
    }
    if(!Chuck || !PC || TownWalkTime<Settle) return;
    if(!TownWalkRoute.Num())
    {
        TArray<FVector> Left;
        for(const TWeakObjectPtr<ADockNPC>& N : ADockNPC::All())
            if(N.IsValid()) Left.Add(N->GetActorLocation()+N->GetActorForwardVector()*160.f);
        FVector From=Chuck->GetActorLocation();
        while(Left.Num())
        {
            int32 Best=0;
            for(int32 i=1;i<Left.Num();++i) if(FVector::DistSquared2D(From,Left[i])<FVector::DistSquared2D(From,Left[Best])) Best=i;
            From=Left[Best]; TownWalkRoute.Add(From); Left.RemoveAt(Best);
        }
        // -ChuckTownWalkHide=chuck|npc|all hides that hair, to compare its cost.
        FString Hide; FParse::Value(FCommandLine::Get(),TEXT("ChuckTownWalkHide="),Hide);
        if(Hide==TEXT("chuck") || Hide==TEXT("all"))
        { TArray<UGroomComponent*> G; Chuck->GetComponents(G); for(UGroomComponent* C : G) C->SetVisibility(false); }
        if(Hide==TEXT("npc") || Hide==TEXT("all"))
            for(const TWeakObjectPtr<ADockNPC>& N : ADockNPC::All())
            { TArray<UGroomComponent*> G; if(N.IsValid()) N->GetComponents(G); for(UGroomComponent* C : G) C->SetVisibility(false); }
        UE_LOG(LogTemp,Display,TEXT("CHUCK_TOWN_WALK_START stops=%d hide=%s"),TownWalkRoute.Num(),*Hide);
        return;
    }
    // Frame costs: the frame, the game and render threads, the GPU.
    const double Frame=DeltaSeconds*1000., Game=FPlatformTime::ToMilliseconds(GGameThreadTime),
        Render=FPlatformTime::ToMilliseconds(GRenderThreadTime), Gpu=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
    TownWalkFrame.Add(Frame); TownWalkGame.Add(Game); TownWalkRender.Add(Render); TownWalkGpu.Add(Gpu);
    TownWalkSec[0]+=Frame; TownWalkSec[1]+=Game; TownWalkSec[2]+=Render; TownWalkSec[3]+=Gpu; TownWalkSec[4]=FMath::Max(TownWalkSec[4],Frame);
    if(PC->PlayerCameraManager)   // the camera's nearest approach to Chuck this second
    {
        const double Cam=FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(),Chuck->GetActorLocation());
        TownWalkSec[5]=TownWalkSecFrames ? FMath::Min(TownWalkSec[5],Cam) : Cam;
    }
    ++TownWalkSecFrames; if(Frame>50.) ++TownWalkHitches;
    // A pass-by-pass GPU breakdown of up to three slow frames (-ChuckTownWalkProfile), 8 s apart.
    static const bool bProfile=FParse::Param(FCommandLine::Get(),TEXT("ChuckTownWalkProfile"));
    static int32 Profiles=0; static float LastProfile=-100.f;
    if(bProfile && Gpu>28. && Profiles<3 && TownWalkTime-LastProfile>8.f)
    {
        GEngine->Exec(GetWorld(),TEXT("profilegpu")); ++Profiles; LastProfile=TownWalkTime;
        GEngine->Exec(GetWorld(),TEXT("rhi.DumpResourceMemory 25"));   // what fills video memory then
        UE_LOG(LogTemp,Display,TEXT("CHUCK_TOWN_WALK_PROFILE n=%d gpu_ms=%.1f t=%.1f"),Profiles,Gpu,TownWalkTime-Settle);
    }
    TownWalkSecond+=DeltaSeconds;
    if(TownWalkSecond>=1.f)
    {
        const double N=FMath::Max(1,TownWalkSecFrames);
        const FVector P=Chuck->GetActorLocation();
        FString Near=TEXT("-"); double NearCm=1e9;   // the nearest haired townsperson
        for(const TWeakObjectPtr<ADockNPC>& NPC : ADockNPC::All())
        {
            TArray<UGroomComponent*> G; if(NPC.IsValid()) NPC->GetComponents(G);
            if(!G.Num()) continue;
            const double D=FVector::Dist(NPC->GetActorLocation(),PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : P);
            if(D<NearCm) { NearCm=D; Near=NPC->Tags.Num() ? NPC->Tags[0].ToString() : NPC->GetName(); }
        }
        UE_LOG(LogTemp,Display,TEXT("CHUCK_TOWN_WALK_SECOND t=%.0f fps=%.1f frame_ms=%.1f game_ms=%.1f render_ms=%.1f gpu_ms=%.1f worst_ms=%.1f cam_cm=%.0f near=%s near_m=%.1f stop=%d at=%.0f,%.0f"),
            TownWalkTime-Settle,TownWalkSecFrames/TownWalkSecond,TownWalkSec[0]/N,TownWalkSec[1]/N,TownWalkSec[2]/N,TownWalkSec[3]/N,TownWalkSec[4],TownWalkSec[5],*Near,NearCm/100.,TownWalkTarget,P.X,P.Y);
        TownWalkSecond=0; TownWalkSecFrames=0; for(double& V : TownWalkSec) V=0;
    }
    auto Mean=[](const TArray<double>& A){ double S=0; for(double V : A) S+=V; return A.Num()? S/A.Num() : 0.; };
    auto Pct=[](TArray<double> A, double Q){ if(!A.Num()) return 0.; A.Sort(); return A[FMath::Clamp((int32)(Q*A.Num()),0,A.Num()-1)]; };
    if(TownWalkTarget>=TownWalkRoute.Num() || TownWalkTime-Settle>MaxTime)
    {
        UE_LOG(LogTemp,Display,TEXT("CHUCK_TOWN_WALK stops=%d/%d frames=%d fps=%.1f frame_ms=%.2f p95_ms=%.1f p99_ms=%.1f game_ms=%.2f render_ms=%.2f gpu_ms=%.2f hitches_over_50ms=%d"),
            TownWalkTarget,TownWalkRoute.Num(),TownWalkFrame.Num(),1000./FMath::Max(.001,Mean(TownWalkFrame)),Mean(TownWalkFrame),Pct(TownWalkFrame,.95),Pct(TownWalkFrame,.99),
            Mean(TownWalkGame),Mean(TownWalkRender),Mean(TownWalkGpu),TownWalkHitches);
        bTownWalk=false;
        FTimerHandle T; GetWorldTimerManager().SetTimer(T,[](){ FPlatformMisc::RequestExit(false); },1.f,false);
        return;
    }
    const FVector Goal=TownWalkRoute[TownWalkTarget];
    FVector To=Goal-Chuck->GetActorLocation(); To.Z=0;
    TownWalkLeg+=DeltaSeconds;
    if(To.Size()<90.f || TownWalkLeg>LegLimit)
    {
        if(TownWalkLeg>LegLimit) Chuck->TeleportTo(Goal+FVector(0,0,60.f),Chuck->GetActorRotation());
        ++TownWalkTarget; TownWalkLeg=0; return;
    }
    Chuck->AddMovementInput(To.GetSafeNormal(),1.f);
    // His camera follows behind him, as when the player steers.
    const FRotator Want(-12.f,To.Rotation().Yaw,0);
    PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(),Want,DeltaSeconds,3.f));
}

void ADockGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateMusicDuck(DeltaSeconds);
    if(bSmithCapture) { TickSmithCapture(DeltaSeconds); return; }
    if(bDwarfCapture) { TickDwarfCapture(DeltaSeconds); return; }
    if(bNPCCapture) { TickNPCCapture(DeltaSeconds); return; }
    if(bTownPerf) { TickTownPerf(DeltaSeconds); return; }
    if(bTownWalk) { TickTownWalk(DeltaSeconds); return; }
    if(bChuckPortrait) { TickChuckPortrait(DeltaSeconds); return; }
    if(!bSmokeTest) return;
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if(!Chuck) { Check(false,TEXT("player spawned")); FPlatformMisc::RequestExitWithStatus(false,1); return; }
    StageTime += DeltaSeconds;
    if(TestStage==0 && StageTime>1)
    {
        Check(Chuck->GetCharacterMovement()->IsMovingOnGround(),TEXT("spawn settles on quay"));
        for(const TCHAR* Tag : {TEXT("DockBarrelArt"),TEXT("DockCrateArt"),TEXT("DockPlankArt"),TEXT("HarborBoatArt"),TEXT("RopeCoilArt"),TEXT("DockWorkerArt"),TEXT("TavernBenchArt"),TEXT("TavernWindowArt")})
        {
            TArray<AActor*> Props;
            UGameplayStatics::GetAllActorsWithTag(this,FName(Tag),Props);
            const int32 Expected=FString(Tag)==TEXT("DockPlankArt") ? 26 : (FString(Tag)==TEXT("TavernWindowArt") ? 2 : 1);
            bool bValid=Props.Num()==Expected;
            for(AActor* Actor:Props)
            {
                if(FString(Tag)==TEXT("DockWorkerArt"))
                {
                    // The worker is a rigged NPC now: a skinned body, its own blocker.
                    const auto* Skin=Actor->FindComponentByClass<USkinnedMeshComponent>();
                    bValid &= Skin && Skin->GetSkinnedAsset() && Skin->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
                    continue;
                }
                const auto* Component=Actor->FindComponentByClass<UStaticMeshComponent>();
                bValid &= Component && Component->GetStaticMesh() && Component->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
            }
            if(!bValid)
                for(AActor* Actor:Props)
                {
                    const auto* Component=Actor->FindComponentByClass<UStaticMeshComponent>();
                    UE_LOG(LogTemp,Warning,TEXT("CHUCK_PROP_ART_DETAIL %s found=%d expected=%d mesh=%s collision=%d"),Tag,Props.Num(),Expected,
                        Component && Component->GetStaticMesh() ? *Component->GetStaticMesh()->GetName() : TEXT("none"),Component ? int32(Component->GetCollisionEnabled()) : -1);
                }
            Check(bValid,*FString::Printf(TEXT("%s imports render separately from collision"),Tag));
        }
        FHitResult PropHit;
        bool bHit=GetWorld()->LineTraceSingleByChannel(PropHit,FVector(-400,-80,45),FVector(-270,-80,45),ECC_Visibility);
        Check(bHit && PropHit.GetActor() && PropHit.GetActor()->ActorHasTag(TEXT("Barrel")),TEXT("hidden barrel proxy still blocks collision"));
        bHit=GetWorld()->LineTraceSingleByChannel(PropHit,FVector(-150,60,30),FVector(-10,60,30),ECC_Visibility);
        Check(bHit && PropHit.GetActor() && PropHit.GetActor()->ActorHasTag(TEXT("Crate")),TEXT("hidden crate proxy still blocks collision"));
        Check(FMath::IsNearlyEqual(Chuck->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()*2,65.f,.01f),TEXT("Chuck collision height is 65 cm"));
        auto* Body=Chuck->GetMesh();
        auto* Rig=Body ? Body->GetSkeletalMeshAsset() : nullptr;
        const bool bNoGroom=FParse::Param(FCommandLine::Get(),TEXT("ChuckNoGroom"));
        Check(Rig && Rig->GetName()==(bNoGroom ? TEXT("SK_Chuck") : TEXT("SK_Chuck_Groomed")) && Chuck->GetChuckAnim(),TEXT("v1 skeletal body loads with its animation instance"));
        if(Rig)
        {
            const auto Bounds=Rig->GetImportedBounds();
            Check(FMath::IsNearlyEqual(static_cast<float>(Bounds.Origin.Z+Bounds.BoxExtent.Z),65.f,1.f),TEXT("imported model ear height is 65 cm"));
            Check(Body->GetBoneIndex(TEXT("toes_L"))!=INDEX_NONE && Body->GetBoneIndex(TEXT("upperarm_R"))!=INDEX_NONE && Body->GetBoneIndex(TEXT("tail_5"))!=INDEX_NONE && Body->GetBoneIndex(TEXT("socket_cigarette"))!=INDEX_NONE,TEXT("v1 leg arm tail and cigarette bones survive packaged import"));
            const int32 Hip=Rig->GetRefSkeleton().FindBoneIndex(TEXT("thigh_L"));
            Check(Hip!=INDEX_NONE && FVector::Dist(FAnimationRuntime::GetComponentSpaceTransformRefPose(Rig->GetRefSkeleton(),Hip).GetLocation(),FVector(-2,-6.6,22.5))<.1f,TEXT("rig hip uses centimetre scale and expected axes"));
            bool bCorrectMaterials=Body->GetNumMaterials()>0;
            for(int32 I=0; I<Body->GetNumMaterials(); ++I)
            {
                const auto* Mat=Body->GetMaterial(I);
                bCorrectMaterials &= Mat && Mat->GetPathName().StartsWith(TEXT("/Game/Characters/Chuck/V1/"));
            }
            Check(bCorrectMaterials && Chuck->GetGroomCount()==(bNoGroom ? 0 : 3),TEXT("v1 material and groom assignments persist"));
            // Rest direction filter -> lit end of socket_cigarette (v1.2 table,
            // Unreal component space): forward and to Chuck's left, slightly down.
            // The aplomb idle turns and lifts the head a little (about 12 deg), hence 0.95.
            const auto* Cig=Chuck->GetCigarette();
            const auto* Wisp=Chuck->GetCigaretteSmoke();
            const FTransform& MeshToWorld=Body->GetComponentTransform();
            const FVector Along=Cig ? MeshToWorld.InverseTransformVectorNoScale(Cig->GetForwardVector()) : FVector::ZeroVector;
            const float Aim=FVector::DotProduct(Along,FVector(3.256,-2.1,-.5).GetSafeNormal());
            const float AtMouth=Cig ? FVector::Dist(Cig->GetComponentLocation(),Body->GetSocketLocation(TEXT("socket_cigarette"))) : 99.f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_CIGARETTE_MEASURE aim_dot=%.4f at_mouth_cm=%.4f smoke_up=%.4f"),Aim,AtMouth,Wisp ? Wisp->GetUpVector().Z : -1.);
            Check(Cig && Wisp && Cig->GetStaticMesh() && Wisp->GetStaticMesh() && AtMouth<.05f && Aim>.95f && Wisp->GetUpVector().Z>.999f,TEXT("cigarette held in the left mouth corner with upright smoke"));
        }
        Check(Chuck->IsElevated(),TEXT("starts in elevated camera"));
        Chuck->ToggleCamera(); Check(!Chuck->IsElevated(),TEXT("switches to rat-height camera"));
        Chuck->ToggleCamera(); Check(Chuck->IsElevated(),TEXT("switches back to elevated camera"));
        TestStage=1; StageTime=0;
    }
    else if(TestStage==1)
    {
        Chuck->AddMovementInput(FVector(1,0,0),1);
        PerfFrameMs+=DeltaSeconds*1000.; PerfGpuMs+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); ++PerfFrames;
        // Measured on the evaluated pose: a paw locked in stance on flat
        // ground during steady straight walking should not move in world space.
        const FChuckAnimResult Pose=Chuck->GetChuckAnim() ? Chuck->GetChuckAnim()->GetResult() : FChuckAnimResult();
        const bool bNewPose=Pose.Evaluations!=ProbeEvaluations;
        for(int32 I=0; I<2 && bNewPose; ++I)
        {
            const FVector Position=Pose.BallWorld[I];
            ProbeReachExcess=FMath::Max(ProbeReachExcess,Pose.Shortfall[I]);
            const bool bLocked=Pose.LockAlpha[I]>=1.f && !Pose.bSettling[I];
            if(bProbeReady && bProbeLocked[I] && bLocked && StageTime>.25f && Chuck->GetVelocity().Size2D()>.9f*ChuckClipData::WalkSpeed)
            {
                const float SlipSpeed=FVector::Dist(Position,ProbeFoot[I])/FMath::Max(DeltaSeconds,.001f);
                ProbeSlip+=SlipSpeed; ProbeMaxSpeed=FMath::Max(ProbeMaxSpeed,SlipSpeed); ++ProbeSamples;
            }
            ProbeFoot[I]=Position; bProbeLocked[I]=bLocked;
        }
        ProbeEvaluations=Pose.Evaluations;
        if(bNewPose) bProbeReady=true;
        if(StageTime>1)
        {
            UE_LOG(LogTemp,Display,TEXT("CHUCK_PERF_MEASURE grooms=%d frames=%d mean_frame_ms=%.3f mean_gpu_ms=%.3f"),Chuck->GetGroomCount(),PerfFrames,PerfFrames ? PerfFrameMs/PerfFrames : -1.,PerfFrames ? PerfGpuMs/PerfFrames : -1.);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_CONTACT_MEASURE samples=%d mean_cm_s=%.4f max_cm_s=%.4f"),ProbeSamples,ProbeSamples ? ProbeSlip/ProbeSamples : -1.,ProbeMaxSpeed);
            Check(Chuck->GetActorLocation().X > -200,TEXT("walking advances across quay"));
            auto* MovingBody=Chuck->GetMesh();
            Check(ProbeSamples>=10 && ProbeMaxSpeed<1.f,TEXT("steady walk stance feet stay planted within 1 cm/s"));
            UE_LOG(LogTemp,Display,TEXT("CHUCK_REACH_MEASURE max_shortfall_cm=%.4f"),ProbeReachExcess);
            Check(ProbeReachExcess<.5f,TEXT("walking paw targets remain within leg reach"));
            if(MovingBody)
            {
                const auto* Rig=MovingBody->GetSkeletalMeshAsset();
                const int32 Arm=MovingBody->GetBoneIndex(TEXT("upperarm_L"));
                const TArray<FTransform> Local=MovingBody->GetBoneSpaceTransforms();
                Check(Rig && Local.IsValidIndex(Arm) && Local[Arm].GetRotation().AngularDistance(Rig->GetRefSkeleton().GetRefBonePose()[Arm].GetRotation())>.01f,TEXT("walking articulates jacket sleeve"));
            }
            Chuck->Jump(); MaxJumpZ=Chuck->GetActorLocation().Z; TestStage=2; StageTime=0;
        }
    }
    else if(TestStage==2)
    {
        MaxJumpZ=FMath::Max(MaxJumpZ,static_cast<float>(Chuck->GetActorLocation().Z));
        {
            // The orbit pivot, not the lens: look pitch moves the lens freely.
            const float CameraZ=Chuck->FindComponentByClass<USpringArmComponent>()->GetComponentLocation().Z;
            if(StageTime<=DeltaSeconds*1.5f) { CameraMinZ=CameraMaxZ=CameraZ; }
            CameraMinZ=FMath::Min(CameraMinZ,CameraZ); CameraMaxZ=FMath::Max(CameraMaxZ,CameraZ);
        }
        const FChuckAnimResult Pose=Chuck->GetChuckAnim() ? Chuck->GetChuckAnim()->GetResult() : FChuckAnimResult();
        if(Chuck->GetCharacterMovement()->IsFalling())
            MaxAirFootLift=FMath::Max(MaxAirFootLift,static_cast<float>(Pose.BallWorld[0].Z-Chuck->GetMesh()->GetComponentLocation().Z));
        if(StageTime>1)
        {
            UE_LOG(LogTemp,Display,TEXT("CHUCK_AIR_MEASURE max_ball_lift_cm=%.4f"),MaxAirFootLift);
            Check(MaxAirFootLift>4.f,TEXT("airborne feet tuck above resting pose"));
            FHitResult FootGround;
            FCollisionQueryParams FootQuery(SCENE_QUERY_STAT(ChuckLandingCheck),false,Chuck);
            const FVector FootPosition=Pose.BallWorld[0];
            const bool bGround=GetWorld()->LineTraceSingleByChannel(FootGround,FootPosition+FVector(0,0,8),FootPosition-FVector(0,0,15),ECC_Visibility,FootQuery);
            const auto* Rig=Chuck->GetMesh()->GetSkeletalMeshAsset();
            const int32 Toes=Rig ? Rig->GetRefSkeleton().FindBoneIndex(TEXT("toes_L")) : INDEX_NONE;
            const float RestBall=Toes!=INDEX_NONE ? FAnimationRuntime::GetComponentSpaceTransformRefPose(Rig->GetRefSkeleton(),Toes).GetLocation().Z : -1.f;
            const float Clearance=bGround ? static_cast<float>(FootPosition.Z-FootGround.ImpactPoint.Z) : -99.f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_LAND_MEASURE ball_above_ground_cm=%.4f rest_cm=%.4f"),Clearance,RestBall);
            Check(Pose.Evaluations>0 && bGround && FMath::IsNearlyEqual(Clearance,RestBall,.3f),TEXT("feet settle on traced ground after landing"));
            Check(MaxJumpZ>48,TEXT("jump lifts Chuck above floor"));
            UE_LOG(LogTemp,Display,TEXT("CHUCK_CAMERA_MEASURE jump_camera_travel_cm=%.3f"),CameraMaxZ-CameraMinZ);
            Check(CameraMaxZ-CameraMinZ<8.f,TEXT("camera holds its height through a jump"));
            Check(Chuck->GetCharacterMovement()->IsMovingOnGround(),TEXT("jump lands back on quay"));
            Chuck->GetCharacterMovement()->StopMovementImmediately();
            Chuck->SetActorLocation(FVector(-395,0,36)); TestStage=3; StageTime=0;
        }
    }
    else if(TestStage==3)
    {
        Chuck->AddMovementInput(FVector(-1,0,0),1);
        if(StageTime>1)
        {
            Check(Chuck->GetActorLocation().X > -440,TEXT("warehouse wall blocks walking"));
            Check(Chuck->FindComponentByClass<UCameraComponent>()->GetComponentLocation().X > -441, TEXT("camera retracts before warehouse wall"));
            Chuck->SetActorLocation(FVector(1000,0,-130)); TestStage=4; StageTime=0;
        }
    }
    else if(TestStage==4 && StageTime>.3f && (!Chuck->IsAstral() || StageTime>8.f))
    {
        // Off the map is an Astral death (user 2026-10-03): dark, then summoned back on the dock.
        Check(FVector::Dist2D(Chuck->GetActorLocation(),AChuckCharacter::StartLocation())<5 && Chuck->GetFallDeaths()>=1 && !Chuck->IsAstral(),TEXT("fall resets to dock"));
        FHitResult Hit;
        const bool HitGap=GetWorld()->LineTraceSingleByChannel(Hit,FVector(524,0,50),FVector(524,0,-30),ECC_Visibility);
        Check(HitGap,TEXT("the pier is continuous: no missing board"));
        const bool HitBoard=GetWorld()->LineTraceSingleByChannel(Hit,FVector(500,0,50),FVector(500,0,-30),ECC_Visibility);
        Check(HitBoard,TEXT("adjacent pier board has collision"));
        Chuck->ResetToDock();
        auto* PC=Cast<APlayerController>(Chuck->GetController());
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Pressed,1));
        TestStage=5; StageTime=0;
    }
    else if(TestStage==5 && (StageTime<=1.2f || (StageTime<4 && StageTime-LookReached<.6f)))
    {
        // Right stick up orbits the camera down to rat height; no switch
        // button. Held until it gets there at any frame rate, then the blend
        // settles. (Simulated mouse axes are not sampled in the capped run.)
        auto* PC=Cast<APlayerController>(Chuck->GetController());
        if(StageTime>1 && StageTime-DeltaSeconds<=1) PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Released,0));
        const bool bLow=Chuck->GetLookPitch()>=-5.f;
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_RightY,IE_Axis,bLow ? 0.f : 1.f));
        if(!bLow) LookReached=StageTime;
    }
    else if(TestStage==5)
    {
        auto* PC=Cast<APlayerController>(Chuck->GetController());
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Released,0));
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_RightY,IE_Axis,0));
        Check(Chuck->GetActorLocation().X > -200,TEXT("keyboard W mapping walks"));
        Check(!Chuck->IsElevated(),TEXT("right stick up orbits down to rat height"));
        Check(FMath::IsNearlyEqual(Chuck->FindComponentByClass<USpringArmComponent>()->TargetArmLength,220.f,1.f),TEXT("rat-height camera blend settles"));
        {
            FHitResult Floor;
            const FVector Lens=Chuck->FindComponentByClass<UCameraComponent>()->GetComponentLocation();
            FCollisionQueryParams LensQuery(SCENE_QUERY_STAT(ChuckLensHeight),false,Chuck);
            const bool bFloor=GetWorld()->LineTraceSingleByChannel(Floor,Lens,Lens-FVector(0,0,200),ECC_Visibility,LensQuery);
            const float Height=bFloor ? static_cast<float>(Lens.Z-Floor.ImpactPoint.Z) : -1.f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_CAMERA_MEASURE rat_lens_height_cm=%.3f"),Height);
            Check(Height>68.f && Height<85.f,TEXT("rat-height lens sits just over Chuck's ears"));
        }
        Chuck->ResetToDock();
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_RightY,IE_Axis,-1));
        TestStage=6; StageTime=0;
    }
    else if(TestStage==6)
    {
        auto* PC=Cast<APlayerController>(Chuck->GetController());
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_LeftY,IE_Axis,1));
        if(StageTime>1)
        {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_LeftY,IE_Axis,0));
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_RightY,IE_Axis,0));
            Check(Chuck->GetActorLocation().X > -200,TEXT("Xbox left-stick mapping walks"));
            Check(Chuck->IsElevated(),TEXT("Xbox right stick orbits up to elevated"));
            Check(FMath::IsNearlyEqual(Chuck->FindComponentByClass<USpringArmComponent>()->TargetArmLength,400.f,1.f),TEXT("elevated camera blend settles"));
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_FaceButton_Bottom,IE_Pressed,1));
            MaxJumpZ=Chuck->GetActorLocation().Z;
            TestStage=7; StageTime=0;
        }
    }
    else if(TestStage==7)
    {
        MaxJumpZ=FMath::Max(MaxJumpZ,static_cast<float>(Chuck->GetActorLocation().Z));
        if(StageTime>1)
        {
            Check(MaxJumpZ>48,TEXT("Xbox A mapping jumps"));
            Cast<APlayerController>(Chuck->GetController())->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_FaceButton_Bottom,IE_Released,0));
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(465,0,36));
            TestStage=8; StageTime=0;
        }
    }
    else if(TestStage==8)
    {
        Chuck->AddMovementInput(FVector(1,0,0),1);
        if(Chuck->GetActorLocation().X>=500 && Chuck->GetCharacterMovement()->IsMovingOnGround())
        { Chuck->Jump(); TestStage=9; StageTime=0; }
        else if(StageTime>2) { Check(false,TEXT("pier jump approach")); TestStage=9; StageTime=0; }
    }
    else if(TestStage==9)
    {
        Chuck->AddMovementInput(FVector(1,0,0),1);
        if(StageTime>1)
        {
            Check(Chuck->GetActorLocation().X>550 && Chuck->GetCharacterMovement()->IsMovingOnGround(),GapRuns==0 ? TEXT("pier jump lands in elevated camera") : TEXT("pier jump lands in rat-height camera"));
            ++GapRuns;
            if(GapRuns==1)
            { Chuck->ResetToDock(); Chuck->ToggleCamera(); Chuck->SetActorLocation(FVector(465,0,36)); TestStage=8; StageTime=0; }
            else
            {
                // The simulated gamepad stick from stage 6 stays deflected; the
                // stop/turn stages drive Chuck directly, as the captures do.
                auto* ProbePC=Cast<APlayerController>(Chuck->GetController());
                ProbePC->FlushPressedKeys(); Chuck->DisableInput(ProbePC);
                Chuck->ResetToDock(); TestStage=50; StageTime=0;
            }
        }
    }
    else if(TestStage==50)
    {
        // Walk, release input: the distance-matched WalkStop brakes over its
        // authored travel with planted paws held, then Chuck stands.
        if(StageTime<1.2f) Chuck->AddMovementInput(FVector(1,0,0),1);
        else
        {
            const bool bStopping=FCString::Strcmp(Chuck->GetGaitName(),TEXT("Stop"))==0;
            // The stop is triggered by the frame whose travel crossed the half
            // stride, so its braking distance is measured from before that frame.
            if(!bLocoFlag && bStopping) { bLocoFlag=true; LocoStart=LocoPrevious; LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0; LocoReleases=Chuck->GetChuckAnim()->GetResult().Releases; }
            if(bStopping) ProbeLockedPaws(Chuck,DeltaSeconds);
            else if(!bLocoFlag) LocoPrevious=Chuck->GetActorLocation();
            if(Chuck->GetVelocity().Size2D()>1.f) LocoValue=StageTime-1.2f;
        }
        if(StageTime>2.4f)
        {
            const FChuckAnimResult Pose=Chuck->GetChuckAnim()->GetResult();
            const float Distance=FVector::Dist2D(Chuck->GetActorLocation(),LocoStart);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_STOP_MEASURE distance_cm=%.3f time_s=%.3f samples=%d max_cm_s=%.4f releases=%d gait=%s"),Distance,LocoValue,LocoSamples,LocoMaxSlip,Pose.Releases-LocoReleases,Chuck->GetGaitName());
            Check(bLocoFlag && LocoSamples>=5 && LocoMaxSlip<1.f && Pose.Releases==LocoReleases && FMath::IsNearlyEqual(Distance,ChuckClipData::StopTravel,2.f),TEXT("walk stop brakes over its clip with planted paws still"));
            Check(FCString::Strcmp(Chuck->GetGaitName(),TEXT("Idle"))==0 && Pose.LockAlpha[0]>=1.f && Pose.LockAlpha[1]>=1.f,TEXT("walk stop settles into planted idle stance"));
            Chuck->ResetToDock(); bLocoFlag=false; TestStage=51; StageTime=0;
        }
    }
    else if(TestStage==51)
    {
        // Ask to walk 90 degrees left from standing: Chuck pivots in place on
        // planted paws first, then walks off facing the input.
        if(StageTime>.3f) Chuck->AddMovementInput(FVector(0,-1,0),1);
        if(StageTime<.3f) { LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0; LocoReleases=Chuck->GetChuckAnim()->GetResult().Releases; bLocoFlag=false; LocoValue=999; }
        if(FCString::Strcmp(Chuck->GetGaitName(),TEXT("Turn"))==0) { bLocoFlag=true; ProbeLockedPaws(Chuck,DeltaSeconds); }
        if(bLocoFlag && LocoValue>900 && Chuck->GetVelocity().Size2D()>10.f) LocoValue=Chuck->GetActorRotation().Yaw;
        if(StageTime>2)
        {
            const int32 Releases=Chuck->GetChuckAnim()->GetResult().Releases-LocoReleases;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_TURN_MEASURE turned=%d samples=%d max_cm_s=%.4f releases=%d yaw_at_walk=%.3f"),bLocoFlag ? 1:0,LocoSamples,LocoMaxSlip,Releases,LocoValue);
            Check(bLocoFlag && LocoSamples>=5 && LocoMaxSlip<1.f && Releases==0,TEXT("turn in place pivots on planted paws"));
            Check(bLocoFlag && FMath::Abs(FMath::FindDeltaAngleDegrees(LocoValue,-90.f))<5.f,TEXT("turn in place faces input before walking"));
            Chuck->ResetToDock(); TestStage=53; StageTime=0;
        }
    }
    else if(TestStage==53)
    {
        // GTA-style auto-follow: with the orbit left 35 degrees off Chuck's
        // heading and no look input, walking away eases it back behind him.
        if(StageTime<=DeltaSeconds*1.5f) { Chuck->SetActorRotation(FRotator(0,35,0)); Chuck->Recenter(); Chuck->SetActorRotation(FRotator::ZeroRotator); }
        Chuck->AddMovementInput(FVector(1,0,0),1);
        if(StageTime>3)
        {
            const float Off=FMath::FindDeltaAngleDegrees(Chuck->FindComponentByClass<UCameraComponent>()->GetComponentRotation().Yaw,Chuck->GetActorRotation().Yaw);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_CAMERA_MEASURE follow_offset_deg=%.3f"),Off);
            Check(FMath::Abs(Off)<8.f,TEXT("orbit drifts behind Chuck while walking"));
            // Next: a roll straight ahead from standing.
            Chuck->ResetToDock(); Chuck->DodgeToward(FVector2D::ZeroVector);
            LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0; bLocoFlag=false;
            TestStage=54; StageTime=0;
        }
    }
    else if(TestStage==54)
    {
        if(FCString::Strcmp(Chuck->GetGaitName(),TEXT("Roll"))==0) { bLocoFlag=true; ProbeLockedPaws(Chuck,DeltaSeconds); }
        if(StageTime>1.3f)
        {
            const FVector Moved=Chuck->GetActorLocation()-AChuckCharacter::StartLocation();
            const float Authored=ChuckClipData::RollTravel[ChuckClipData::RollFrames];
            UE_LOG(LogTemp,Display,TEXT("CHUCK_ROLL_MEASURE travel_cm=%.3f authored_cm=%.3f side_cm=%.3f samples=%d max_cm_s=%.4f gait=%s"),Moved.X,Authored,Moved.Y,LocoSamples,LocoMaxSlip,Chuck->GetGaitName());
            Check(bLocoFlag && FMath::Abs(Moved.X-Authored)<8.f && FMath::Abs(Moved.Y)<2.f,TEXT("roll carries Chuck its authored distance"));
            Check(LocoSamples>=3 && LocoMaxSlip<1.f,TEXT("roll paws hold in stance"));
            Check(FCString::Strcmp(Chuck->GetGaitName(),TEXT("Idle"))==0 && Chuck->GetCharacterMovement()->IsMovingOnGround(),TEXT("roll recovers to the aplomb stance"));
            // Next: a side jump to the right (camera-relative stick right).
            Chuck->ResetToDock(); Chuck->DodgeToward(FVector2D(1,0));
            LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0; bLocoFlag=false; MaxJumpZ=Chuck->GetActorLocation().Z;
            TestStage=55; StageTime=0;
        }
    }
    else if(TestStage==55)
    {
        MaxJumpZ=FMath::Max(MaxJumpZ,static_cast<float>(Chuck->GetActorLocation().Z));
        if(FCString::Strcmp(Chuck->GetGaitName(),TEXT("SideJump"))==0) { bLocoFlag=true; ProbeLockedPaws(Chuck,DeltaSeconds); }
        if(StageTime>1.3f)
        {
            const FVector Moved=Chuck->GetActorLocation()-AChuckCharacter::StartLocation();
            const float Flight=2.f*ChuckClipData::SideShortVerticalSpeed/(980.f*Chuck->GetCharacterMovement()->GravityScale);
            const float Authored=ChuckClipData::SideShortLateralSpeed*Flight;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SIDEJUMP_MEASURE side_cm=%.3f authored_cm=%.3f forward_cm=%.3f apex_cm=%.3f yaw=%.3f samples=%d max_cm_s=%.4f gait=%s"),Moved.Y,Authored,Moved.X,MaxJumpZ-AChuckCharacter::StartLocation().Z,Chuck->GetActorRotation().Yaw,LocoSamples,LocoMaxSlip,Chuck->GetGaitName());
            Check(bLocoFlag && FMath::Abs(Moved.Y-Authored)<12.f && FMath::Abs(Moved.X)<3.f,TEXT("side jump springs Chuck sideways its authored distance"));
            Check(FMath::Abs(Chuck->GetActorRotation().Yaw)<1.f && LocoSamples>=3 && LocoMaxSlip<1.f,TEXT("side jump keeps facing with paws held in stance"));
            Check(FCString::Strcmp(Chuck->GetGaitName(),TEXT("Idle"))==0 && Chuck->GetCharacterMovement()->IsMovingOnGround(),TEXT("side jump recovers to the aplomb stance"));
            // Next: run straight down the quay, then let go.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,0,36)); Chuck->SetRunHeld(true);
            LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0; LocoValue=0;
            TestStage=58; StageTime=0;
        }
    }
    else if(TestStage==58)
    {
        // Hold run: the capsule reaches the run speed, the blend goes fully
        // to RunLoop and the planted paws hold at speed.
        Chuck->AddMovementInput(FVector(1,0,0),1);
        LocoValue=FMath::Max(LocoValue,static_cast<float>(Chuck->GetVelocity().Size2D()));
        if(StageTime>1.f) ProbeLockedPaws(Chuck,DeltaSeconds);
        if(StageTime>2.f)
        {
            UE_LOG(LogTemp,Display,TEXT("CHUCK_RUN_MEASURE speed_cm_s=%.3f authored_cm_s=%.3f blend=%.3f samples=%d max_cm_s=%.4f"),LocoValue,ChuckClipData::RunSpeed,Chuck->GetRunWeight(),LocoSamples,LocoMaxSlip);
            Check(FMath::Abs(LocoValue-ChuckClipData::RunSpeed)<3.f && Chuck->GetRunWeight()>.95f,TEXT("run reaches the authored run speed and blend"));
            Check(LocoSamples>=10 && LocoMaxSlip<1.f,TEXT("running paws hold in stance"));
            Chuck->SetRunHeld(false); LocoPrevious=Chuck->GetActorLocation();
            TestStage=59; StageTime=0;
        }
    }
    else if(TestStage==59 && StageTime>1.8f)
    {
        const float Coast=FVector::Dist2D(Chuck->GetActorLocation(),LocoPrevious);
        UE_LOG(LogTemp,Display,TEXT("CHUCK_RUN_STOP_MEASURE distance_cm=%.3f gait=%s"),Coast,Chuck->GetGaitName());
        Check(FCString::Strcmp(Chuck->GetGaitName(),TEXT("Idle"))==0 && Coast<60.f,TEXT("a stop from a run settles into the aplomb stance"));
        // Next: roll out of a run with the stick held.
        Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,0,36));
        Chuck->SetRunHeld(true); Chuck->SetTestStick(FVector2D(0,1));
        LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0; LocoValue=-2;
        TestStage=61; StageTime=0;
    }
    else if(TestStage==61)
    {
        const bool bRolling=FCString::Strcmp(Chuck->GetGaitName(),TEXT("Roll"))==0;
        if(!bRolling) Chuck->AddMovementInput(FVector(1,0,0),1);
        if(StageTime>=1.2f && StageTime-DeltaSeconds<1.2f) { Chuck->DodgeToward(FVector2D(0,1)); LocoValue=-1; }
        if(LocoValue==-1 && !bRolling && FCString::Strcmp(Chuck->GetGaitName(),TEXT("Loop"))==0 && Chuck->GetVelocity().Size2D()>=.95f*ChuckClipData::RunSpeed)
            LocoValue=StageTime-1.2f;
        if(LocoValue>=0 && StageTime-1.2f>LocoValue+.05f) ProbeLockedPaws(Chuck,DeltaSeconds);
        if(StageTime>2.3f)
        {
            UE_LOG(LogTemp,Display,TEXT("CHUCK_ROLL_RUN_MEASURE back_to_run_s=%.3f samples=%d max_cm_s=%.4f"),LocoValue,LocoSamples,LocoMaxSlip);
            Check(LocoValue>=0 && LocoValue<.75f,TEXT("a roll out of a run springs straight back into the run"));
            Check(LocoSamples>=5 && LocoMaxSlip<1.f,TEXT("running paws hold after the roll"));
            Chuck->SetRunHeld(false); Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock();
            // Next: the real keyboard path, D held from standing then C.
            auto* KeyPC=Cast<APlayerController>(Chuck->GetController());
            Chuck->EnableInput(KeyPC); Chuck->SetLookLocked(true);
            KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::D,IE_Pressed,1));
            bKeyMeasured=false; bLocoFlag=false;
            TestStage=62; StageTime=0;
        }
    }
    else if(TestStage==62 || TestStage==63)
    {
        auto* KeyPC=Cast<APlayerController>(Chuck->GetController());
        const bool bRight=TestStage==62;
        if(StageTime>=.15f && StageTime-DeltaSeconds<.15f) { KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::C,IE_Pressed,1)); LocoPrevious=Chuck->GetActorLocation(); }
        if(StageTime>=.22f && StageTime-DeltaSeconds<.22f) KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::C,IE_Released,0));
        const bool bJumping=FCString::Strcmp(Chuck->GetGaitName(),TEXT("SideJump"))==0;
        if(bJumping) bLocoFlag=true;
        else if(bLocoFlag && !bKeyMeasured)
        {
            // Sideways travel over the jump, along Chuck's right (he squares up down the camera).
            KeySide=FVector::DotProduct(Chuck->GetActorLocation()-LocoPrevious,FRotationMatrix(Chuck->GetActorRotation()).GetUnitAxis(EAxis::Y));
            bKeyMeasured=true;
        }
        if(StageTime>1.5f)
        {
            KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(bRight ? EKeys::D : EKeys::A,IE_Released,0));
            UE_LOG(LogTemp,Display,TEXT("CHUCK_KEY_SIDEJUMP_MEASURE key=%s side_cm=%.3f jumped=%d"),bRight ? TEXT("D") : TEXT("A"),KeySide,bLocoFlag ? 1 : 0);
            Check(bKeyMeasured && (bRight ? KeySide>40.f : KeySide<-40.f),bRight ? TEXT("keyboard D + C side-jumps right") : TEXT("keyboard A + C side-jumps left"));
            Chuck->ResetToDock(); StageTime=0; bKeyMeasured=false; bLocoFlag=false;
            if(bRight) { KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::A,IE_Pressed,1)); TestStage=63; }
            else
            {
                KeyPC->FlushPressedKeys(); Chuck->DisableInput(KeyPC); Chuck->SetLookLocked(false);
                // Next: a running jump with the stick held.
                Chuck->SetActorLocation(FVector(-240,0,36)); Chuck->SetRunHeld(true); Chuck->SetTestStick(FVector2D(0,1));
                LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0; LocoValue=-3; bLocoFlag=false; bKeyMeasured=false; KeySide=0;
                TestStage=64;
            }
        }
    }
    else if(TestStage==64)
    {
        // LocoValue: -3 running up, -1 jump pressed, -2 airborne, >= 0 landing time.
        const bool bAir=Chuck->GetCharacterMovement()->IsFalling();
        Chuck->AddMovementInput(FVector(1,0,0),1);  // stick held throughout, as a player would
        if(StageTime>=1.2f && StageTime-DeltaSeconds<1.2f) { Chuck->Jump(); LocoValue=-1; }
        if(LocoValue==-1 && bAir) { LocoPrevious=Chuck->GetActorLocation(); MaxJumpZ=LocoPrevious.Z; bLocoFlag=Chuck->IsRunJumping(); LocoValue=-2; }
        if(LocoValue==-2)
        {
            MaxJumpZ=FMath::Max(MaxJumpZ,static_cast<float>(Chuck->GetActorLocation().Z));
            if(!bAir)
            {
                KeySide=FVector::Dist2D(Chuck->GetActorLocation(),LocoPrevious);
                bKeyMeasured=FCString::Strcmp(Chuck->GetGaitName(),TEXT("Loop"))==0 && Chuck->GetVelocity().Size2D()>=.9f*ChuckClipData::RunSpeed;
                LocoValue=StageTime;
            }
        }
        if(LocoValue>=0 && StageTime>LocoValue+.1f && StageTime<LocoValue+.6f) ProbeLockedPaws(Chuck,DeltaSeconds);
        if(StageTime>2.4f)
        {
            const float Flight=2.f*ChuckClipData::RunJumpVerticalSpeed/(980.f*Chuck->GetCharacterMovement()->GravityScale);
            const float Ballistic=ChuckClipData::RunSpeed*Flight;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_RUN_JUMP_MEASURE leap=%d distance_cm=%.3f ballistic_cm=%.3f apex_cm=%.3f into_run=%d samples=%d max_cm_s=%.4f"),bLocoFlag ? 1 : 0,KeySide,Ballistic,MaxJumpZ-LocoPrevious.Z,bKeyMeasured ? 1 : 0,LocoSamples,LocoMaxSlip);
            Check(bLocoFlag && FMath::Abs(KeySide-Ballistic)<12.f,TEXT("running jump leaps its ballistic distance"));
            Check(bKeyMeasured,TEXT("running jump lands straight into the run"));
            Check(LocoSamples>=5 && LocoMaxSlip<1.f,TEXT("paws hold after a running landing"));
            Chuck->SetRunHeld(false); Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); StageTime=0;
            // Next: the same through the real keys, Shift + W held, then Space.
            Chuck->SetActorLocation(FVector(-380,0,36));
            auto* KeyPC=Cast<APlayerController>(Chuck->GetController());
            Chuck->EnableInput(KeyPC); Chuck->SetLookLocked(true);
            KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::LeftShift,IE_Pressed,1));
            KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Pressed,1));
            bLocoFlag=false; LocoValue=0;
            TestStage=65;
        }
    }
    else if(TestStage==65)
    {
        auto* KeyPC=Cast<APlayerController>(Chuck->GetController());
        // Shift is a tap: released at 0.2 s, the run carries on; Space at 1.2 s
        // leaps; a second tap at 1.8 s drops back to the saunter.
        auto Tap=[KeyPC](const FKey& Key,bool bDown){ KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f)); };
        if(StageTime>=.2f && StageTime-DeltaSeconds<.2f) Tap(EKeys::LeftShift,false);
        if(StageTime>=1.2f && StageTime-DeltaSeconds<1.2f) { LocoValue=Chuck->GetVelocity().Size2D(); Tap(EKeys::SpaceBar,true); }
        if(StageTime>=1.3f && StageTime-DeltaSeconds<1.3f) Tap(EKeys::SpaceBar,false);
        if(StageTime>=1.8f && StageTime-DeltaSeconds<1.8f) Tap(EKeys::LeftShift,true);
        if(StageTime>=1.85f && StageTime-DeltaSeconds<1.85f) Tap(EKeys::LeftShift,false);
        if(Chuck->IsRunJumping()) bLocoFlag=true;
        if(StageTime>3.f)
        {
            const float Saunter=Chuck->GetVelocity().Size2D();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_KEY_RUN_JUMP_MEASURE speed_at_press_cm_s=%.3f leap=%d speed_after_second_tap_cm_s=%.3f gait=%s"),LocoValue,bLocoFlag ? 1 : 0,Saunter,Chuck->GetGaitName());
            Check(bLocoFlag && LocoValue>.95f*ChuckClipData::RunSpeed,TEXT("tapped Shift keeps running; Space leaps without holding Shift"));
            Check(FMath::Abs(Saunter-ChuckClipData::WalkSpeed)<3.f,TEXT("a second Shift tap drops back to the saunter"));
            Tap(EKeys::W,false);
            KeyPC->FlushPressedKeys(); Chuck->DisableInput(KeyPC); Chuck->SetLookLocked(false);
            // Next: a standing slash, with a second press buffered to chain the other paw.
            Chuck->ResetToDock(); Chuck->Slash(); Chuck->SlashReleased(); SlashStrikeBase=Chuck->GetSlashStrikes();
            LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0; bLocoFlag=false; bKeyMeasured=false;
            SlashMin=1e3f; SlashMax=-1e3f; SlashSpeed=0; SlashLeftMin=1e3f; SlashLeftMax=-1e3f; bSlashHave=false;
            TestStage=66; StageTime=0;
        }
    }
    else if(TestStage==66 || TestStage==67)
    {
        // Paw sweep across the body in actor space (+Y right), and its speed.
        const bool bRunning=TestStage==67;
        if(bRunning) Chuck->AddMovementInput(FVector(1,0,0),1);
        if(!bRunning && StageTime>=.1f && StageTime-DeltaSeconds<.1f) { Chuck->Slash(); Chuck->SlashReleased(); }  // a tap, buffered: chains
        if(bRunning && StageTime>=1.f && StageTime-DeltaSeconds<1.f) { Chuck->Slash(); Chuck->SlashReleased(); SlashStrikeBase=Chuck->GetSlashStrikes(); LocoValue=1e3f; }
        // The paw order is random: follow whichever paw the first strike uses,
        // with its outward side as +. The second strike's paw: SlashLeft* fields.
        const FString Name=Chuck->GetSlashName();
        const FTransform Actor=Chuck->GetActorTransform();
        const bool bRightPaw=Name==TEXT("SlashRight");
        const FVector Paw=Actor.InverseTransformPosition(Chuck->GetMesh()->GetSocketLocation(bRightPaw ? TEXT("hand_R") : TEXT("hand_L")));
        const float Outward=bRightPaw ? Paw.Y : -Paw.Y;
        const int32 Strike=Chuck->GetSlashStrikes()-SlashStrikeBase;
        if(!Name.IsEmpty() && Strike==0 && (!bRunning || StageTime>=1.f))
        {
            SlashMin=FMath::Min(SlashMin,Outward); SlashMax=FMath::Max(SlashMax,Outward);
            // Skip the first frames: the pose still reflects the pre-reset position.
            if(bSlashHave && StageTime>.05f) SlashSpeed=FMath::Max(SlashSpeed,static_cast<float>(FVector::Dist(Paw,SlashPrevious))/FMath::Max(DeltaSeconds,.001f));
            SlashPrevious=Paw; bSlashHave=true;
        }
        else bSlashHave=false;
        if(!Name.IsEmpty() && Strike==1) { bKeyMeasured=true; SlashLeftMin=FMath::Min(SlashLeftMin,Outward); SlashLeftMax=FMath::Max(SlashLeftMax,Outward); }
        if(!bRunning && FCString::Strcmp(Chuck->GetGaitName(),TEXT("Slash"))==0) ProbeLockedPaws(Chuck,DeltaSeconds);
        if(bRunning && !Name.IsEmpty()) { LocoValue=FMath::Min(LocoValue,static_cast<float>(Chuck->GetVelocity().Size2D())); ProbeLockedPaws(Chuck,DeltaSeconds); }
        if(StageTime>(bRunning ? 2.f : 1.5f))
        {
            const FVector Moved=Chuck->GetActorLocation()-AChuckCharacter::StartLocation();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SLASH_MEASURE mode=%s first_paw_outward=[%.2f,%.2f] peak_cm_s=%.1f second_paw_outward=[%.2f,%.2f] chained=%d travel_cm=%.3f min_speed_cm_s=%.3f samples=%d max_cm_s=%.4f gait=%s"),bRunning ? TEXT("running") : TEXT("standing"),SlashMin,SlashMax,SlashSpeed,SlashLeftMin,SlashLeftMax,bKeyMeasured ? 1 : 0,Moved.X,bRunning ? LocoValue : 0.f,LocoSamples,LocoMaxSlip,Chuck->GetGaitName());
            // The striking paw starts on its own side and rakes across the midline.
            const bool bRake=SlashMax>8.f && SlashMin<0.f && SlashSpeed>250.f;
            if(!bRunning)
            {
                Check(bRake,TEXT("standing slash rakes its paw fast across the body"));
                Check(bKeyMeasured && SlashLeftMin<0.f && SlashLeftMax>8.f,TEXT("a second press chains another raking strike"));
                // The chain cuts the first step-in short at the chain point.
                auto TravelAt=[](float Time){ const float Frame=FMath::Clamp(Time*30.f,0.f,static_cast<float>(ChuckClipData::SlashFrames)); const int32 Index=FMath::Min(FMath::FloorToInt(Frame),ChuckClipData::SlashFrames-1); return FMath::Lerp(ChuckClipData::SlashTravel[Index],ChuckClipData::SlashTravel[Index+1],Frame-Index); };
                const float Full=ChuckClipData::SlashTravel[ChuckClipData::SlashFrames];
                const float Shortest=TravelAt(ChuckClipData::SlashChainAt)+Full, Longest=TravelAt(ChuckClipData::SlashChainAt+.04f)+Full;
                UE_LOG(LogTemp,Display,TEXT("CHUCK_SLASH_STEP_MEASURE travel_cm=%.3f expected_cm=[%.3f,%.3f]"),Moved.X,Shortest,Longest);
                Check(Moved.X>Shortest-1.f && Moved.X<Longest+1.f && FCString::Strcmp(Chuck->GetGaitName(),TEXT("Idle"))==0,TEXT("two chained slashes step in and settle"));
                Check(LocoSamples>=5 && LocoMaxSlip<1.f,TEXT("slash paws hold in stance"));
                Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-380,0,36)); Chuck->SetRunHeld(true);
                LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0; bKeyMeasured=false;
                SlashMin=1e3f; SlashMax=-1e3f; SlashSpeed=0; bSlashHave=false;
                TestStage=67; StageTime=0;
            }
            else
            {
                Check(bRake,TEXT("running slash rakes its paw across over the stride"));
                Check(LocoValue>.95f*ChuckClipData::RunSpeed && LocoSamples>=5 && LocoMaxSlip<1.f,TEXT("running slash keeps the stride at speed with paws holding"));
                Chuck->SetRunHeld(false); Chuck->ResetToDock();
                auto* KeyPC=Cast<APlayerController>(Chuck->GetController());
                Chuck->EnableInput(KeyPC); Chuck->SetLookLocked(true);
                KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::LeftMouseButton,IE_Pressed,1));
                bLocoFlag=false; TestStage=68; StageTime=0;
            }
        }
    }
    else if(TestStage==68)
    {
        auto* KeyPC=Cast<APlayerController>(Chuck->GetController());
        if(StageTime>=.05f && StageTime-DeltaSeconds<.05f) KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::LeftMouseButton,IE_Released,0));
        if(FCString::Strlen(Chuck->GetSlashName())>0) bLocoFlag=true;
        if(StageTime>.8f)
        {
            Check(bLocoFlag,TEXT("left mouse button slashes"));
            KeyPC->FlushPressedKeys(); Chuck->DisableInput(KeyPC); Chuck->SetLookLocked(false);
            // Next: hold slash for a flurry.
            Chuck->ResetToDock(); Chuck->SetSlashSeed(20260928); Chuck->Slash();
            FlurryStarts.Reset(); FlurryNames.Reset(); FlurryStarts.Add(0); FlurryNames.Add(Chuck->GetSlashName()); SlashStrikeBase=Chuck->GetSlashStrikes();
            LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0;
            TestStage=70; StageTime=0;
        }
    }
    else if(TestStage==70)
    {
        // Held: a strike on each chain beat, the paw random (never three of one
        // in a row). Released at 1.6 s: the flurry ends after that paw.
        if(Chuck->GetSlashStrikes()!=SlashStrikeBase) { SlashStrikeBase=Chuck->GetSlashStrikes(); FlurryStarts.Add(StageTime); FlurryNames.Add(Chuck->GetSlashName()); }
        if(FCString::Strcmp(Chuck->GetGaitName(),TEXT("Slash"))==0) ProbeLockedPaws(Chuck,DeltaSeconds);
        if(StageTime>=1.6f && StageTime-DeltaSeconds<1.6f) Chuck->SlashReleased();
        if(StageTime>2.4f)
        {
            int32 Rights=0, Repeats=0, LongestRun=1, Run=1;
            for(int32 I=0; I<FlurryNames.Num(); ++I)
            {
                Rights+=FlurryNames[I].Contains(TEXT("Right"));
                if(I>0) { const bool bSame=FlurryNames[I]==FlurryNames[I-1]; Repeats+=bSame; Run=bSame ? Run+1 : 1; LongestRun=FMath::Max(LongestRun,Run); }
            }
            float Shortest=1e3f, Longest=0;
            for(int32 I=1; I<FlurryStarts.Num(); ++I) { const float Gap=FlurryStarts[I]-FlurryStarts[I-1]; Shortest=FMath::Min(Shortest,Gap); Longest=FMath::Max(Longest,Gap); }
            FString Order; for(const FString& Name : FlurryNames) Order+=Name.Contains(TEXT("Right")) ? TEXT("R") : TEXT("L");
            UE_LOG(LogTemp,Display,TEXT("CHUCK_FLURRY_MEASURE strikes=%d order=%s gaps_s=[%.3f,%.3f] chain_s=%.3f samples=%d max_cm_s=%.4f gait=%s"),FlurryNames.Num(),*Order,Shortest,Longest,ChuckClipData::SlashChainAt,LocoSamples,LocoMaxSlip,Chuck->GetGaitName());
            Check(FlurryNames.Num()>=5 && Rights>0 && Rights<FlurryNames.Num() && Repeats>0 && LongestRun<=2 && Shortest>ChuckClipData::SlashChainAt-.02f && Longest<ChuckClipData::SlashChainAt+.05f,TEXT("held slash flurries on a steady beat with a random paw order"));
            Check(LocoSamples>=5 && LocoMaxSlip<1.f && FCString::Strcmp(Chuck->GetGaitName(),TEXT("Idle"))==0,TEXT("flurry paws hold and it settles on release"));
            // Next: parkour. Jump into a tall wall (crate stack A), pushing toward it.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-390,-275,36));  // crate stack A's north face: too tall to top out
            Chuck->SetActorRotation(FRotator(0,-90,0)); Chuck->Recenter(); Chuck->SetTestStick(FVector2D(0,1));
            WallStart=Chuck->GetActorLocation(); WallRunsBase=Chuck->GetWallRuns(); WallJumpsBase=Chuck->GetWallJumps();
            WallEnterZ=WallPeakZ=0; WallEnterAt=WallLeaveAt=-1; bWallLanded=false;
            TestStage=71; StageTime=0;
        }
    }
    else if(TestStage==71 || TestStage==73)
    {
        // 71: run up the wall and drop off it; the same wall gives no second
        // run before landing. 73: a jump just after leaving the wall kicks off.
        const bool bRunning=Chuck->IsWallRunning();
        if(!bRunning && WallEnterAt<0) Chuck->AddMovementInput(FVector(0,-1,0),1);
        if(StageTime>=.3f && StageTime-DeltaSeconds<.3f) Chuck->JumpPressed();
        if(bRunning && WallEnterAt<0) { WallEnterAt=StageTime; WallEnterZ=Chuck->GetActorLocation().Z; }
        if(bRunning) WallPeakZ=FMath::Max(WallPeakZ,static_cast<float>(Chuck->GetActorLocation().Z));
        if(!bRunning && WallEnterAt>=0 && WallLeaveAt<0) WallLeaveAt=StageTime;
        if(TestStage==73 && WallLeaveAt>=0 && StageTime>=WallLeaveAt+.08f && StageTime-DeltaSeconds<WallLeaveAt+.08f) Chuck->JumpPressed();
        if(WallLeaveAt>=0 && Chuck->GetCharacterMovement()->IsMovingOnGround()) bWallLanded=true;
        if(StageTime>2.5f)
        {
            const int32 Runs=Chuck->GetWallRuns()-WallRunsBase, Jumps=Chuck->GetWallJumps()-WallJumpsBase;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_WALL_MEASURE stage=%d runs=%d jumps=%d rise_cm=%.3f time_on_wall_s=%.3f landed=%d gait=%s"),TestStage,Runs,Jumps,WallPeakZ-WallEnterZ,WallLeaveAt-WallEnterAt,bWallLanded ? 1 : 0,Chuck->GetGaitName());
            if(TestStage==71)
            {
                Check(Runs>=1 && WallPeakZ-WallEnterZ>=.8f*AChuckCharacter::WallRunRise,TEXT("jumping into a wall runs up it"));
                Check(Runs==1 && FMath::Abs(WallLeaveAt-WallEnterAt-AChuckCharacter::WallRunTime)<.08f && bWallLanded,TEXT("three steps up, then he drops off; the same wall gives one run"));
                Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-390,-275,36));
                Chuck->SetActorRotation(FRotator(0,-90,0)); Chuck->Recenter(); Chuck->SetTestStick(FVector2D(0,1));
                WallRunsBase=Chuck->GetWallRuns(); WallJumpsBase=Chuck->GetWallJumps();
                WallEnterZ=WallPeakZ=0; WallEnterAt=WallLeaveAt=-1; bWallLanded=false;
                TestStage=73; StageTime=0;
            }
            else
            {
                Check(Jumps==1,TEXT("a wall jump just after leaving the wall still counts"));
                // Next: the cargo chimney. Jump at stack A (face X -360); kick
                // off each wall once a run is under way.
                Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-335,-337,36));
                Chuck->SetActorRotation(FRotator(0,180,0)); Chuck->Recenter(); Chuck->SetTestStick(FVector2D(0,1));
                WallRunsBase=Chuck->GetWallRuns(); WallJumpsBase=Chuck->GetWallJumps(); WallStart=Chuck->GetActorLocation();
                WallPeakZ=WallStart.Z; WallEnterAt=-1; WallSides.Reset(); HangAt=-1; HangsBase=Chuck->GetHangs(); PullUpsBase=Chuck->GetPullUps();
                TestStage=72; StageTime=0;
            }
        }
    }
    else if(TestStage==72)
    {
        if(StageTime>=.1f && StageTime-DeltaSeconds<.1f) Chuck->JumpPressed();
        const bool bRunning=Chuck->IsWallRunning();
        if(bRunning && WallEnterAt<0) { WallEnterAt=StageTime; WallSides.Add(Chuck->GetActorForwardVector().X<0 ? -1 : 1); Chuck->SetTestStick(FVector2D::ZeroVector); }
        if(!bRunning) WallEnterAt=-1;
        // Kick off 0.25 s into each run, for five runs.
        if(bRunning && WallEnterAt>=0 && StageTime>=WallEnterAt+.25f && StageTime-DeltaSeconds<WallEnterAt+.25f && WallSides.Num()<=5) Chuck->JumpPressed();
        WallPeakZ=FMath::Max(WallPeakZ,static_cast<float>(Chuck->GetActorLocation().Z));
        // At the top of the stacks he catches an edge; a jump then pulls him up.
        if(Chuck->IsHanging() && HangAt<0) HangAt=StageTime;
        if(HangAt>=0 && StageTime>=HangAt+.3f && StageTime-DeltaSeconds<HangAt+.3f) Chuck->JumpPressed();
        if(StageTime>4.f)
        {
            // Each bounce gains ~70 cm: three runs reach the 240 cm stack tops (and catch one).
            bool bAlternate=WallSides.Num()>=3;
            for(int32 I=1; I<WallSides.Num(); ++I) bAlternate&=WallSides[I]!=WallSides[I-1];
            const int32 Jumps=Chuck->GetWallJumps()-WallJumpsBase;
            FString Sides; for(const int32 Side : WallSides) Sides+=Side<0 ? TEXT("A") : TEXT("B");
            UE_LOG(LogTemp,Display,TEXT("CHUCK_CHIMNEY_MEASURE runs=%d walls=%s jumps=%d climb_cm=%.3f alternate=%d end=%s z=%.1f"),WallSides.Num(),*Sides,Jumps,WallPeakZ-WallStart.Z,bAlternate ? 1 : 0,Chuck->GetGaitName(),Chuck->GetActorLocation().Z);
            Check(bAlternate && Jumps>=2 && WallPeakZ-WallStart.Z>=150.f,TEXT("wall jumps chain back and forth up the cargo chimney"));
            const float OnTop=Chuck->GetActorLocation().Z-(240.f+32.5f);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_CHIMNEY_TOP_MEASURE hangs=%d pullups=%d above_stack_top_cm=%.3f ground=%d"),Chuck->GetHangs()-HangsBase,Chuck->GetPullUps()-PullUpsBase,OnTop,Chuck->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0);
            Check(Chuck->GetHangs()>HangsBase && Chuck->GetPullUps()>PullUpsBase && FMath::Abs(OnTop)<3.f && Chuck->GetCharacterMovement()->IsMovingOnGround(),TEXT("the chimney bounce catches a stack top; jump pulls him up onto it"));
            // Next: the harbour wall - run up, catch the top, keep pushing: pull up.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-40,-305,36));
            Chuck->SetActorRotation(FRotator(0,-90,0)); Chuck->Recenter(); Chuck->SetTestStick(FVector2D(0,1));
            HangsBase=Chuck->GetHangs(); PullUpsBase=Chuck->GetPullUps(); HangAt=-1; bStillHanging=false; HangZ=HangZ2=0;
            TestStage=75; StageTime=0;
        }
    }
    else if(TestStage==75 || TestStage==76)
    {
        // 75: keep the stick toward the wall: run up, catch the top, pull up.
        // 76: let go of the stick once hanging: he hangs; then pull away: he drops.
        const FString G=Chuck->GetGaitName();
        if(StageTime<.3f) Chuck->AddMovementInput(FVector(0,-1,0),1);
        if(StageTime>=.3f && StageTime-DeltaSeconds<.3f) Chuck->JumpPressed();
        if(G==TEXT("Hang") && HangAt<0) { HangAt=StageTime; if(TestStage==76) Chuck->SetTestStick(FVector2D::ZeroVector); }
        if(HangAt>=0 && StageTime>=HangAt+.3f && StageTime-DeltaSeconds<HangAt+.3f) HangZ=Chuck->GetActorLocation().Z;  // after the snap-in
        if(TestStage==75 && G==TEXT("Climb")) Chuck->SetTestStick(FVector2D::ZeroVector);  // don't walk off the far side
        if(TestStage==76 && HangAt>=0 && StageTime>=HangAt+1.f && StageTime-DeltaSeconds<HangAt+1.f)
        { HangZ2=Chuck->GetActorLocation().Z; bStillHanging=G==TEXT("Hang"); Chuck->SetTestStick(FVector2D(0,-1)); }
        if(StageTime>3.f)
        {
            const FVector At=Chuck->GetActorLocation();
            const bool bGround=Chuck->GetCharacterMovement()->IsMovingOnGround();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_LEDGE_MEASURE stage=%d hangs=%d pullups=%d hang_z=%.2f later_z=%.2f still=%d end_z=%.2f ground=%d gait=%s"),TestStage,Chuck->GetHangs()-HangsBase,Chuck->GetPullUps()-PullUpsBase,HangZ,HangZ2,bStillHanging ? 1 : 0,At.Z,bGround ? 1 : 0,*G);
            if(TestStage==75)
            {
                Check(Chuck->GetHangs()>HangsBase,TEXT("running up the harbour wall catches its top edge"));
                Check(Chuck->GetPullUps()>PullUpsBase && FMath::Abs(At.Z-(115.f+32.5f))<3.f && bGround,TEXT("keeping the stick toward the wall pulls him up onto it"));
                Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-40,-305,36));
                Chuck->SetActorRotation(FRotator(0,-90,0)); Chuck->Recenter(); Chuck->SetTestStick(FVector2D(0,1));
                HangsBase=Chuck->GetHangs(); PullUpsBase=Chuck->GetPullUps(); HangAt=-1; bStillHanging=false; HangZ=HangZ2=0;
                TestStage=76; StageTime=0;
            }
            else
            {
                Check(bStillHanging && FMath::Abs(HangZ2-HangZ)<.5f && Chuck->GetPullUps()==PullUpsBase && bGround && At.Z<40.f,TEXT("he hangs until told; pulling away lets go"));
                // Next: walk into the knee-high mooring plinth.
                Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(150,-250,36));
                Chuck->SetActorRotation(FRotator(0,-90,0)); Chuck->Recenter();
                MantlesBase=Chuck->GetMantles(); WallPeakZ=0;
                TestStage=78; StageTime=0;
            }
        }
    }
    else if(TestStage==78)
    {
        if(Chuck->GetMantles()==MantlesBase) Chuck->AddMovementInput(FVector(0,-1,0),1);  // let go once he's mantling
        WallPeakZ=FMath::Max(WallPeakZ,static_cast<float>(Chuck->GetActorLocation().Z));
        if(StageTime>2.2f)
        {
            UE_LOG(LogTemp,Display,TEXT("CHUCK_MANTLE_MEASURE mantles=%d peak_z=%.2f end_z=%.2f gait=%s"),Chuck->GetMantles()-MantlesBase,WallPeakZ,Chuck->GetActorLocation().Z,Chuck->GetGaitName());
            Check(Chuck->GetMantles()>MantlesBase && FMath::Abs(Chuck->GetActorLocation().Z-(30.f+32.5f))<3.f && Chuck->GetCharacterMovement()->IsMovingOnGround(),TEXT("walking into a knee-high ledge mantles onto it"));
            // Next: hang on the harbour wall with the camera 30 degrees off,
            // then shimmy right along it to its end.
            Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-40,-305,36));
            Chuck->SetActorRotation(FRotator(0,-60,0)); Chuck->Recenter(); Chuck->SetActorRotation(FRotator(0,-90,0));
            Chuck->SetTestStick(FVector2D(0,1)); HangAt=-1; ShimmyX0=ShimmyX1=ShimmyZ0=ShimmyZ1=0; CameraYawAtHang=0; InnerBase=Chuck->GetInnerCorners();
            TestStage=80; StageTime=0;
        }
    }
    else if(TestStage==80)
    {
        if(StageTime<.3f) Chuck->AddMovementInput(FVector(0,-1,0),1);
        if(StageTime>=.3f && StageTime-DeltaSeconds<.3f) Chuck->JumpPressed();
        if(Chuck->IsHanging() && HangAt<0) { HangAt=StageTime; Chuck->SetTestStick(FVector2D::ZeroVector); }
        const FVector At=Chuck->GetActorLocation();
        if(HangAt>=0 && StageTime>=HangAt+1.f && StageTime-DeltaSeconds<HangAt+1.f)
        {
            CameraYawAtHang=Chuck->FindComponentByClass<UCameraComponent>()->GetComponentRotation().Yaw;
            ShimmyX0=At.X; ShimmyZ0=At.Z; Chuck->SetTestStick(FVector2D(1,0));  // camera-relative right
        }
        if(HangAt>=0 && StageTime>=HangAt+2.2f && StageTime-DeltaSeconds<HangAt+2.2f) { ShimmyX1=At.X; ShimmyZ1=At.Z; }
        if(HangAt>=0 && StageTime>HangAt+6.f)
        {
            const bool bHanging=Chuck->IsHanging();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SHIMMY_MEASURE camera_yaw=%.2f moved_cm=%.2f dz=%.3f end=(%.1f,%.1f,%.2f) yaw=%.1f inner=%d outer=%d hanging=%d"),CameraYawAtHang,ShimmyX1-ShimmyX0,ShimmyZ1-ShimmyZ0,At.X,At.Y,At.Z,Chuck->GetActorRotation().Yaw,Chuck->GetInnerCorners()-InnerBase,Chuck->GetOuterCorners()-OuterBase,bHanging ? 1 : 0);
            Check(FMath::Abs(FMath::FindDeltaAngleDegrees(CameraYawAtHang,-90.f))<5.f,TEXT("hanging turns the camera to face the wall with him"));
            Check(FMath::Abs(ShimmyX1-ShimmyX0-1.2f*AChuckCharacter::ShimmySpeed)<12.f && FMath::Abs(ShimmyZ1-ShimmyZ0)<1.f,TEXT("stick sideways shimmies along the edge"));
            Check(bHanging && Chuck->GetInnerCorners()>InnerBase && FMath::Abs(At.Z-ShimmyZ0)<1.f,TEXT("shimmying into an inside corner turns onto the next wall, still hanging"));
            // Next: shimmy left to the harbour wall's west end and round the outside corner.
            Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-40,-305,36));
            Chuck->SetActorRotation(FRotator(0,-90,0)); Chuck->Recenter(); Chuck->SetTestStick(FVector2D(0,1));
            HangAt=-1; OuterBase=Chuck->GetOuterCorners(); ShimmyZ0=0; CornerYaw=999;
            TestStage=89; StageTime=0;
        }
    }
    else if(TestStage==89)
    {
        if(StageTime<.3f) Chuck->AddMovementInput(FVector(0,-1,0),1);
        if(StageTime>=.3f && StageTime-DeltaSeconds<.3f) Chuck->JumpPressed();
        if(Chuck->IsHanging() && HangAt<0) { HangAt=StageTime; Chuck->SetTestStick(FVector2D::ZeroVector); }
        if(HangAt>=0 && StageTime>=HangAt+.5f && StageTime-DeltaSeconds<HangAt+.5f) { ShimmyZ0=Chuck->GetActorLocation().Z; Chuck->SetTestStick(FVector2D(-1,0)); }
        // Just after the first outside corner (0.3 s turn): he faces the west end's side face (+X).
        if(CornerYaw>900 && Chuck->GetOuterCorners()>OuterBase) CornerAt=StageTime, CornerYaw=-999;
        if(CornerYaw<-900 && StageTime>=CornerAt+.35f) CornerYaw=Chuck->GetActorRotation().Yaw;
        if(HangAt>=0 && StageTime>HangAt+4.f)
        {
            const FVector At=Chuck->GetActorLocation();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_CORNER_MEASURE outer=%d yaw_after_turn=%.1f dz=%.3f hanging=%d end=(%.1f,%.1f)"),Chuck->GetOuterCorners()-OuterBase,CornerYaw,At.Z-ShimmyZ0,Chuck->IsHanging() ? 1 : 0,At.X,At.Y);
            Check(Chuck->GetOuterCorners()>OuterBase && FMath::Abs(FMath::FindDeltaAngleDegrees(CornerYaw,0.f))<10.f && Chuck->IsHanging() && FMath::Abs(At.Z-ShimmyZ0)<1.f,TEXT("shimmying off the end of a ledge goes round the outside corner"));
            // Next: into the cargo chimney side-on. Camera 20 degrees off the gap,
            // side jump (stick left) at stack A, then bounce with jump alone.
            Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-310,-337,36));
            Chuck->SetActorRotation(FRotator(0,-70,0)); Chuck->Recenter(); Chuck->SetActorRotation(FRotator(0,-90,0));
            Chuck->DodgeToward(FVector2D(-1,0));
            WallRunsBase=Chuck->GetWallRuns(); WallEnterAt=-1; WallSides.Reset(); ChimneyCamYaws.Reset(); HangAt=-1;
            bSideEntry=false; PrevGait.Reset(); PullUpsBase=Chuck->GetPullUps();
            TestStage=90; StageTime=0;
        }
    }
    else if(TestStage==90)
    {
        const FString G=Chuck->GetGaitName();
        const bool bRunning=Chuck->IsWallRunning();
        if(bRunning && WallEnterAt<0)
        {
            if(WallSides.Num()==0) bSideEntry=PrevGait==TEXT("SideJump");
            WallEnterAt=StageTime; WallSides.Add(Chuck->GetActorForwardVector().X<0 ? -1 : 1);
            ChimneyCamYaws.Add(Chuck->FindComponentByClass<UCameraComponent>()->GetComponentRotation().Yaw);
        }
        if(!bRunning) WallEnterAt=-1;
        if(bRunning && WallEnterAt>=0 && StageTime>=WallEnterAt+.25f && StageTime-DeltaSeconds<WallEnterAt+.25f && WallSides.Num()<=5) Chuck->JumpPressed();
        if(Chuck->IsHanging() && HangAt<0) HangAt=StageTime;
        if(HangAt>=0 && StageTime>=HangAt+.3f && StageTime-DeltaSeconds<HangAt+.3f) Chuck->JumpPressed();
        PrevGait=G;
        if(StageTime>5.f)
        {
            bool bSideOn=ChimneyCamYaws.Num()>=2;
            FString Yaws;
            for(int32 I=0; I<ChimneyCamYaws.Num(); ++I)
            {
                Yaws+=FString::Printf(TEXT("%.0f "),ChimneyCamYaws[I]);
                if(I>=1) bSideOn&=FMath::Abs(FMath::FindDeltaAngleDegrees(ChimneyCamYaws[I],-90.f))<10.f;
            }
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SIDE_CHIMNEY_MEASURE side_entry=%d runs=%d camera_yaws=[%s] pullups=%d z=%.2f"),bSideEntry ? 1 : 0,WallSides.Num(),*Yaws,Chuck->GetPullUps()-PullUpsBase,Chuck->GetActorLocation().Z);
            Check(bSideEntry,TEXT("a side jump into a wall runs up it"));
            Check(bSideOn && WallSides.Num()>=3,TEXT("the chimney camera turns side-on and frames the bounce"));
            // Next: a fall from more than a short height lands in a roll.
            Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock();
            Chuck->SetActorLocation(FVector(-100,-560,36+220),false,nullptr,ETeleportType::TeleportPhysics);
            RollsBase=Chuck->GetLandingRolls(); bLocoFlag=false;
            TestStage=87; StageTime=0;
        }
    }
    else if(TestStage==87 || TestStage==88)
    {
        // 87: dropped from 220 cm: lands in a roll. 88: from 120 cm (under the 160 cm threshold): just lands.
        if(FCString::Strcmp(Chuck->GetGaitName(),TEXT("Roll"))==0) bLocoFlag=true;
        const int32 Rolls=Chuck->GetLandingRolls()-RollsBase;
        if(StageTime>1.8f) UE_LOG(LogTemp,Display,TEXT("CHUCK_FALL_MEASURE stage=%d rolls=%d rolled=%d gait=%s ground=%d"),TestStage,Rolls,bLocoFlag ? 1 : 0,Chuck->GetGaitName(),Chuck->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0);
        if(StageTime>1.8f && TestStage==87)
        {
            Check(Rolls==1 && bLocoFlag && Chuck->GetCharacterMovement()->IsMovingOnGround(),TEXT("a fall of more than a short height lands in a roll"));
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-100,-560,36+120),false,nullptr,ETeleportType::TeleportPhysics);
            RollsBase=Chuck->GetLandingRolls(); bLocoFlag=false;
            TestStage=88; StageTime=0;
        }
        else if(StageTime>1.8f)
        {
            Check(Rolls==0 && !bLocoFlag && Chuck->GetCharacterMovement()->IsMovingOnGround(),TEXT("a drop under the roll height just lands, no roll"));
            // Next: strafe on the real keys. Hold Q (left), then Space. Clear quay:
            // left of the dock start is the practice yard's crate stack.
            Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,0,36));
            auto* KeyPC=Cast<APlayerController>(Chuck->GetController());
            Chuck->EnableInput(KeyPC); Chuck->SetLookLocked(true);
            KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Q,IE_Pressed,1));
            LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0; LocoValue=0; bLocoFlag=false; bKeyMeasured=false; KeySide=0;
            StrafeJumpsBase=Chuck->GetStrafeJumps();
            TestStage=91; StageTime=0;
        }
    }
    else if(TestStage==91 || TestStage==92)
    {
        // 91: Q held (strafe walk left), Space: the short side jump.
        // 92: run latched, E held (strafe run right), Space: the long one.
        auto* KeyPC=Cast<APlayerController>(Chuck->GetController());
        const bool bRun=TestStage==92;
        const float Sign=bRun ? 1.f : -1.f;
        const bool bStrafing=Chuck->IsStrafing();
        if(StageTime>.6f && StageTime<1.2f && bStrafing)
        {
            ProbeLockedPaws(Chuck,DeltaSeconds);
            LocoValue=FMath::Max(LocoValue,static_cast<float>(FMath::Abs(Chuck->GetVelocity().Y)));
            bLocoFlag=bLocoFlag || FMath::Abs(Chuck->GetActorRotation().Yaw)>2.f;  // facing must hold
        }
        if(StageTime>=1.2f && StageTime-DeltaSeconds<1.2f)
        {
            KeySide=bStrafing ? 1.f : 0.f;  // still strafing when jump is pressed
            LocoPrevious=Chuck->GetActorLocation();
            KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::SpaceBar,IE_Pressed,1));
        }
        if(StageTime>=1.25f && StageTime-DeltaSeconds<1.25f) KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::SpaceBar,IE_Released,0));
        const bool bJumping=FCString::Strcmp(Chuck->GetGaitName(),TEXT("SideJump"))==0;
        if(StageTime>1.2f && bJumping && !bKeyMeasured && Chuck->GetCharacterMovement()->IsMovingOnGround() && Chuck->GetActorLocation().Z<LocoPrevious.Z+1.f && FVector::Dist2D(Chuck->GetActorLocation(),LocoPrevious)>20.f)
        {
            KeyJumpSide=static_cast<float>(Chuck->GetActorLocation().Y-LocoPrevious.Y)*Sign;
            bKeyMeasured=true;
        }
        if(StageTime>2.4f)
        {
            const float Speed=bRun ? ChuckClipData::StrafeRunSpeed : ChuckClipData::StrafeSpeed;
            const float Vz=bRun ? ChuckClipData::SideLongVerticalSpeed : ChuckClipData::SideShortVerticalSpeed;
            const float Authored=(bRun ? ChuckClipData::SideLongLateralSpeed : ChuckClipData::SideShortLateralSpeed)*2.f*Vz/(980.f*Chuck->GetCharacterMovement()->GravityScale);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_STRAFE_MEASURE key=%s run=%d speed_cm_s=%.2f authored_cm_s=%.2f yaw_moved=%d samples=%d max_cm_s=%.4f strafing_at_jump=%d jump_cm=%.2f authored_jump_cm=%.2f long=%d back_to_strafe=%d"),
                bRun ? TEXT("E") : TEXT("Q"),bRun ? 1 : 0,LocoValue,Speed,bLocoFlag ? 1 : 0,LocoSamples,LocoMaxSlip,KeySide>0 ? 1 : 0,KeyJumpSide,Authored,Chuck->WasLongSideJump() ? 1 : 0,bStrafing ? 1 : 0);
            Check(KeySide>0 && !bLocoFlag && FMath::Abs(LocoValue-Speed)<4.f && LocoSamples>=5 && LocoMaxSlip<1.f,
                bRun ? TEXT("E with run latched: strafe run facing the camera, paws holding") : TEXT("Q held: strafe walk facing the camera, paws holding"));
            Check(bKeyMeasured && FMath::Abs(KeyJumpSide-Authored)<15.f && Chuck->WasLongSideJump()==bRun,
                bRun ? TEXT("jump while strafe-running is the long side jump") : TEXT("jump while strafe-walking is the short side jump"));
            if(!bRun)
            {
                Check(bStrafing && Chuck->GetStrafeJumps()==StrafeJumpsBase+1,TEXT("after the side jump he strafes on while Q is held"));
                KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Q,IE_Released,0));
                Chuck->ResetToDock(); Chuck->SetRunHeld(true);  // rightward from the dock start (it passed there)
                KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E,IE_Pressed,1));
                LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0; LocoValue=0; bLocoFlag=false; bKeyMeasured=false; KeySide=0; KeyJumpSide=0;
                TestStage=92; StageTime=0;
            }
            else
            {
                KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::E,IE_Released,0));
                // Next: running forward on W, press Q and Space on the same frame.
                Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,0,36)); Chuck->SetRunHeld(true);
                KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Pressed,1));
                bKeyMeasured=false; bLocoFlag=false; KeyJumpSide=0; KeySide=0; LocoValue=0; StrafeJumpsBase=Chuck->GetStrafeJumps();
                TestStage=94; StageTime=0;
            }
        }
    }
    else if(TestStage==94)
    {
        auto* KeyPC=Cast<APlayerController>(Chuck->GetController());
        const bool bJumping=FCString::Strcmp(Chuck->GetGaitName(),TEXT("SideJump"))==0;
        if(StageTime>=1.f && StageTime-DeltaSeconds<1.f)
        {
            LocoValue=Chuck->GetVelocity().Size2D();   // speed when the keys go down
            LocoPrevious=Chuck->GetActorLocation();
            KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Q,IE_Pressed,1));
            KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::SpaceBar,IE_Pressed,1));
        }
        if(StageTime>=1.05f && StageTime-DeltaSeconds<1.05f) KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::SpaceBar,IE_Released,0));
        if(StageTime>1.f && StageTime<1.2f && bJumping) bLocoFlag=true;     // side jump straight away
        if(StageTime>1.f && bJumping && !bKeyMeasured && Chuck->GetCharacterMovement()->IsMovingOnGround() && FVector::Dist2D(Chuck->GetActorLocation(),LocoPrevious)>20.f)
        {
            KeyJumpSide=static_cast<float>(LocoPrevious.Y-Chuck->GetActorLocation().Y);   // leftward = -Y (camera yaw 0)
            KeySide=static_cast<float>(Chuck->GetActorLocation().X-LocoPrevious.X);       // forward drift
            bKeyMeasured=true;
        }
        if(StageTime>2.4f)
        {
            const float Authored=ChuckClipData::SideLongLateralSpeed*2.f*ChuckClipData::SideLongVerticalSpeed/(980.f*Chuck->GetCharacterMovement()->GravityScale);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_FORWARD_STRAFE_JUMP_MEASURE speed_at_press_cm_s=%.1f side_jump_at_once=%d side_cm=%.2f authored_cm=%.2f forward_cm=%.2f long=%d strafe_jumps=%d"),
                LocoValue,bLocoFlag ? 1 : 0,KeyJumpSide,Authored,KeySide,Chuck->WasLongSideJump() ? 1 : 0,Chuck->GetStrafeJumps()-StrafeJumpsBase);
            Check(LocoValue>.9f*ChuckClipData::RunSpeed && bLocoFlag && bKeyMeasured && FMath::Abs(KeyJumpSide-Authored)<15.f && FMath::Abs(KeySide)<10.f && Chuck->WasLongSideJump(),
                TEXT("running forward, strafe + jump pressed together is a side jump (sideways, not diagonal)"));
            KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Q,IE_Released,0));
            KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Released,0));
            KeyPC->FlushPressedKeys(); Chuck->DisableInput(KeyPC); Chuck->SetLookLocked(false);
            {
                // Next: walk gently off the harbour wall's north face: he grabs it.
                Chuck->SetRunHeld(false); Chuck->ResetToDock();
                Chuck->SetActorLocation(FVector(-40,-350,115+32.5f),false,nullptr,ETeleportType::TeleportPhysics);
                Chuck->SetActorRotation(FRotator(0,90,0)); Chuck->Recenter(); Chuck->SetTestStick(FVector2D(0,1));
                HangAt=-1; DropHangsBase=Chuck->GetDropHangs(); PullUpsBase=Chuck->GetPullUps(); CornerYaw=999;
                TestStage=93; StageTime=0;
            }
        }
    }
    else if(TestStage==93)
    {
        // Stick held forward (away from the wall) the whole way: it must not
        // let go or climb until released; then jump climbs back up.
        if(HangAt<0) Chuck->AddMovementInput(FVector(0,1,0),1);
        if(Chuck->IsHanging() && HangAt<0) HangAt=StageTime;
        if(HangAt>=0 && StageTime>=HangAt+.6f && StageTime-DeltaSeconds<HangAt+.6f) CornerYaw=Chuck->GetActorRotation().Yaw, ShimmyZ0=Chuck->GetActorLocation().Z;
        if(HangAt>=0 && StageTime>=HangAt+1.2f && StageTime-DeltaSeconds<HangAt+1.2f)
        {
            bLocoFlag=Chuck->IsHanging();   // still hanging with the stick held
            Chuck->SetTestStick(FVector2D::ZeroVector);
        }
        if(HangAt>=0 && StageTime>=HangAt+1.4f && StageTime-DeltaSeconds<HangAt+1.4f) Chuck->JumpPressed();
        if(StageTime>4.f)
        {
            const FVector At=Chuck->GetActorLocation();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_DROP_HANG_MEASURE drop_hangs=%d hang_yaw=%.1f hang_z=%.2f held=%d pullups=%d end_z=%.2f"),Chuck->GetDropHangs()-DropHangsBase,CornerYaw,ShimmyZ0,bLocoFlag ? 1 : 0,Chuck->GetPullUps()-PullUpsBase,At.Z);
            Check(Chuck->GetDropHangs()==DropHangsBase+1 && FMath::Abs(FMath::FindDeltaAngleDegrees(CornerYaw,-90.f))<5.f && FMath::Abs(ShimmyZ0-(115.f-ChuckClipData::HangDrop))<2.f,TEXT("walking gently off an edge turns round and hangs from it"));
            Check(bLocoFlag && Chuck->GetPullUps()>PullUpsBase && FMath::Abs(At.Z-(115.f+32.5f))<3.f,TEXT("the stick that walked him off is ignored until released; then he climbs back"));
            // Next: grass. A tuft 30 cm ahead (slashed), one 60 cm behind (left
            // alone) and one 110 cm ahead (walked through), on clear quay.
            Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,-20,36));
            TestTufts.Reset();
            for(const float Dx : {30.f,-60.f,110.f}) TestTufts.Add(AGrassTuft::Plant(GetWorld(),FVector2D(-240+Dx,-20),0,0.f,1.f));
            if(TestTufts[0].IsValid()) TestTufts[0]->Cigarettes=1;
            BreaksBase=Chuck->GetSlashBreaks(); LocoValue=0; bLocoFlag=false; KeySide=0; PickupsBase=ACigarettePickup::CountInWorld(GetWorld()); CigsBase=Chuck->GetPickupsCollected();
            TestStage=95; StageTime=0;
        }
    }
    else if(TestStage==95)
    {
        const bool bPlanted=TestTufts.Num()==3 && TestTufts[0].IsValid() && TestTufts[1].IsValid() && TestTufts[2].IsValid();
        if(StageTime>=.2f && StageTime-DeltaSeconds<.2f) Chuck->Slash();
        if(StageTime>=.25f && StageTime-DeltaSeconds<.25f) Chuck->SlashReleased();
        if(StageTime>=.3f && StageTime-DeltaSeconds<.3f) bLocoFlag=FString(Chuck->GetSlashName()).Contains(TEXT("Low"));
        if(StageTime>=1.f && StageTime-DeltaSeconds<1.f) KeySide=ACigarettePickup::CountInWorld(GetWorld())-PickupsBase+Chuck->GetPickupsCollected()-CigsBase;   // out, or already pocketed
        if(bPlanted) LocoValue=FMath::Max(LocoValue,static_cast<float>(TestTufts[0]->GetClippingsFlying()));
        if(StageTime>=1.2f && StageTime<3.2f) Chuck->AddMovementInput(FVector(1,0,0),1);   // walk on through the far tuft
        if(StageTime>3.4f)
        {
            const bool bCut=bPlanted && TestTufts[0]->IsBroken();
            const bool bBehind=bPlanted && !TestTufts[1]->IsBroken();
            const bool bThrough=bPlanted && !TestTufts[2]->IsBroken() && Chuck->GetActorLocation().X>TestTufts[2]->GetActorLocation().X+20.f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_GRASS_MEASURE planted=%d tufts_in_play=%d low_rake=%d cut=%d clippings=%.0f sound=%d cigarettes_out=%.0f behind_intact=%d walked_through=%d breaks=%d x=%.1f"),
                bPlanted ? 1 : 0,AChuckBreakable::All().Num(),bLocoFlag ? 1 : 0,bCut ? 1 : 0,LocoValue,bPlanted && TestTufts[0]->PlayedShredSound() ? 1 : 0,KeySide,bBehind ? 1 : 0,bThrough ? 1 : 0,Chuck->GetSlashBreaks()-BreaksBase,Chuck->GetActorLocation().X);
            Check(bLocoFlag && bCut && LocoValue>=10 && TestTufts[0]->PlayedShredSound() && Chuck->GetSlashBreaks()==BreaksBase+1 && KeySide==1,
                TEXT("a low rake shreds the grass tuft in front: stubble, a spray of clippings, a rustle, and its cigarette pops out"));
            Check(bBehind && bThrough && AChuckBreakable::All().Num()>40,TEXT("tufts outside the swing are untouched, Chuck walks through grass, and the docks are planted"));
            for(auto& Tuft : TestTufts) if(Tuft.IsValid()) Tuft->Destroy();
            TestTufts.Reset();
            for(TActorIterator<ACigarettePickup> It(GetWorld()); It; ++It) It->Destroy();
            // Next: a cigarette lying 60 cm ahead: walk over it to pocket it.
            Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,-20,36));
            ACigarettePickup::Spawn(GetWorld(),FVector(-180,-20,1),FVector::ZeroVector,0.f);
            PickupsBase=Chuck->GetCigarettes(); LocoValue=0;
            TestStage=97; StageTime=0;
        }
    }
    else if(TestStage==97)
    {
        if(StageTime>=.5f && StageTime<2.f) Chuck->AddMovementInput(FVector(1,0,0),1);
        if(StageTime>2.2f)
        {
            const int32 Left=ACigarettePickup::CountInWorld(GetWorld());
            UE_LOG(LogTemp,Display,TEXT("CHUCK_PICKUP_MEASURE collected=%d left_in_world=%d count=%d x=%.1f"),Chuck->GetCigarettes()-PickupsBase,Left,Chuck->GetCigarettes(),Chuck->GetActorLocation().X);
            Check(Chuck->GetCigarettes()==PickupsBase+1 && Left==0,TEXT("walking over a cigarette pockets it and the counter goes up"));
            // Next: a clay jar 40 cm ahead. Walk into it (blocked, no hop onto
            // it), then slash it: shards, a crack, two cigarettes.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,-20,36));
            TestJar=AClayJar::Place(GetWorld(),FVector2D(-240+40,-20),0.f,2);
            BreaksBase=Chuck->GetSlashBreaks(); MantlesBase=Chuck->GetMantles(); LocoValue=0; bLocoFlag=false; KeySide=0;
            PickupsBase=ACigarettePickup::CountInWorld(GetWorld()); CigsBase=Chuck->GetPickupsCollected();
            TestStage=98; StageTime=0;
        }
    }
    else if(TestStage==98)
    {
        const bool bJar=TestJar.IsValid();
        if(StageTime<1.f) Chuck->AddMovementInput(FVector(1,0,0),1);
        if(StageTime>=1.f && StageTime-DeltaSeconds<1.f) LocoValue=Chuck->GetActorLocation().X;   // stopped at the jar
        if(StageTime>=1.2f && StageTime-DeltaSeconds<1.2f) { Chuck->Slash(); Chuck->SlashReleased(); }
        if(StageTime>=1.3f && StageTime-DeltaSeconds<1.3f) bLocoFlag=FString(Chuck->GetSlashName()).Contains(TEXT("Low"));
        if(bJar && StageTime>1.2f) KeySide=FMath::Max(KeySide,static_cast<float>(TestJar->GetShardsFlying()));
        if(StageTime>=2.f && StageTime-DeltaSeconds<2.f) KeyJumpSide=ACigarettePickup::CountInWorld(GetWorld())-PickupsBase+Chuck->GetPickupsCollected()-CigsBase;
        if(StageTime>=2.2f && StageTime<3.4f) Chuck->AddMovementInput(FVector(1,0,0),1);   // on through where it stood
        if(StageTime>3.6f)
        {
            const float JarX=-200.f;
            const bool bBlocked=LocoValue<JarX-ClayJarData::Radius-10.f && Chuck->GetMantles()==MantlesBase;
            const bool bBroken=bJar && TestJar->IsBroken();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_JAR_MEASURE blocked_at_x=%.1f mantles=%d low_rake=%d broken=%d shards=%.0f sound=%d cigarettes_out=%.0f passed=%d x=%.1f"),
                LocoValue,Chuck->GetMantles()-MantlesBase,bLocoFlag ? 1 : 0,bBroken ? 1 : 0,KeySide,bJar && TestJar->PlayedBreakSound() ? 1 : 0,KeyJumpSide,Chuck->GetActorLocation().X>JarX+20.f ? 1 : 0,Chuck->GetActorLocation().X);
            Check(bBlocked,TEXT("a clay jar is solid: Chuck stops at it and doesn't hop onto it"));
            Check(bLocoFlag && bBroken && KeySide==ClayJarData::ShardCount && TestJar->PlayedBreakSound() && KeyJumpSide==2 && Chuck->GetActorLocation().X>JarX+20.f,
                TEXT("a low rake breaks the jar into shards with a crack, its cigarettes pop out, and the way is clear"));
            if(bJar) TestJar->Destroy();
            for(TActorIterator<ACigarettePickup> It(GetWorld()); It; ++It) It->Destroy();
            // Next: a rat 150 cm ahead. Chuck stands still: it should notice
            // him, come in, give its tell (crouch and hiss), lunge and bite.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,-20,36));
            TestRat=AEnemyRat::Place(GetWorld(),FVector2D(-90,-20),180.f);
            BitesBase=Chuck->GetBitesTaken(); LocoPrevious=Chuck->GetActorLocation(); LocoValue=0; KeySide=-1; KeyJumpSide=0; bLocoFlag=false;
            TestStage=101; StageTime=0;
        }
    }
    else if(TestStage==101)
    {
        const bool bRat=TestRat.IsValid();
        if(bRat)
        {
            const FString RatState=bRat ? TestRat->GetStateName() : TEXT("");
            if(RatState==TEXT("Chase")) bLocoFlag=true;
            if(KeySide<0 && Chuck->GetBitesTaken()>BitesBase) { KeySide=StageTime; KeyJumpSide=TestRat->GetLastWindupSeconds(); LocoPrevious=Chuck->GetActorLocation(); }
            if(KeySide>=0 && StageTime<KeySide+.6f) LocoValue=FMath::Max(LocoValue,static_cast<float>(FVector::Dist2D(Chuck->GetActorLocation(),LocoPrevious)));
        }
        if(StageTime>(KeySide>=0 ? KeySide+.8f : 5.f))
        {
            UE_LOG(LogTemp,Display,TEXT("CHUCK_RAT_ATTACK_MEASURE chased=%d bitten_at_s=%.2f windup_s=%.2f bites=%d knockback_cm=%.1f"),bLocoFlag ? 1 : 0,KeySide,KeyJumpSide,Chuck->GetBitesTaken()-BitesBase,LocoValue);
            Check(bLocoFlag && KeySide>0 && KeyJumpSide>=AEnemyRat::WindupTime-.02f && Chuck->GetBitesTaken()==BitesBase+1 && LocoValue>25.f,
                TEXT("a rat notices Chuck, comes in, gives its tell and lunges; the bite knocks him back"));
            if(bRat) TestRat->Destroy();
            // Next: a fresh rat 45 cm ahead: slash it whenever it's in reach.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,-20,36));
            TestRat=AEnemyRat::Place(GetWorld(),FVector2D(-195,-20),180.f);
            if(TestRat.IsValid()) TestRat->Cigarettes=1;
            PickupsBase=ACigarettePickup::CountInWorld(GetWorld()); CigsBase=Chuck->GetPickupsCollected();
            RatHitsBase=Chuck->GetSlashRatHits(); LocoValue=-1; bLocoFlag=false; KeySide=0; KeyJumpSide=0; bKeyMeasured=false;
            TestStage=102; StageTime=0;
        }
    }
    else if(TestStage==102)
    {
        const bool bRat=TestRat.IsValid();
        // Slash when it's within reach in front (the test aims for him: Chuck faces it).
        if(bRat && !TestRat->IsDead())
        {
            const FVector To=TestRat->GetActorLocation()-Chuck->GetActorLocation();
            Chuck->SetActorRotation(FRotator(0,To.Rotation().Yaw,0));
            if(To.Size2D()<AChuckCharacter::SlashReach+AEnemyRat::HitRadius+4.f && StageTime-LocoValue>.5f && LocoValue<StageTime)
            {
                Chuck->Slash(); Chuck->SlashReleased(); LocoValue=StageTime;
                bKeyMeasured=true;
            }
        }
        if(bKeyMeasured && StageTime-LocoValue>=.05f && StageTime-LocoValue<.05f+DeltaSeconds*1.5f) bLocoFlag=bLocoFlag || FString(Chuck->GetSlashName()).Contains(TEXT("Low"));
        if(bRat && TestRat->IsDead() && KeySide==0) { KeySide=StageTime; KeyJumpSide=TestRat->GetHitsTaken(); }
        if(StageTime>(KeySide>0 ? KeySide+2.6f : 8.f))
        {
            const int32 Out=ACigarettePickup::CountInWorld(GetWorld())-PickupsBase+Chuck->GetPickupsCollected()-CigsBase;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_RAT_KILL_MEASURE killed_at_s=%.2f hits=%.0f rat_hits=%d low_rake=%d cigarettes_out=%d rat_removed=%d"),KeySide,KeyJumpSide,Chuck->GetSlashRatHits()-RatHitsBase,bLocoFlag ? 1 : 0,Out,TestRat.IsValid() ? 0 : 1);
            Check(KeySide>0 && KeyJumpSide==AEnemyRat::Health && bLocoFlag && Out==1 && !TestRat.IsValid(),
                TEXT("two slashes (low rakes) kill a rat; it drops a cigarette and is cleared away"));
            if(TestRat.IsValid()) TestRat->Destroy();
            for(TActorIterator<ACigarettePickup> It(GetWorld()); It; ++It) It->Destroy();
            // Next: Sanity. A bite costs one; a cigarette refills it; the next counts.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,-20,36));
            CigsBase=Chuck->GetCigarettes(); LocoValue=0; KeySide=0; KeyJumpSide=0;
            TestStage=104; StageTime=0;
        }
    }
    else if(TestStage==104)
    {
        if(StageTime>=.1f && StageTime-DeltaSeconds<.1f) { Chuck->TakeBite(Chuck->GetActorLocation()+FVector(30,0,0)); LocoValue=Chuck->GetSanity(); }
        if(StageTime>=1.2f && StageTime-DeltaSeconds<1.2f) ACigarettePickup::Spawn(GetWorld(),Chuck->GetActorLocation()-FVector(0,0,34.f),FVector::ZeroVector,static_cast<float>(Chuck->GetActorLocation().Z)-35.f);
        if(StageTime>=1.8f && StageTime-DeltaSeconds<1.8f) { KeySide=Chuck->GetSanity(); KeyJumpSide=Chuck->GetCigarettes()-CigsBase; ACigarettePickup::Spawn(GetWorld(),Chuck->GetActorLocation()-FVector(0,0,34.f),FVector::ZeroVector,static_cast<float>(Chuck->GetActorLocation().Z)-35.f); }
        if(StageTime>2.5f)
        {
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SANITY_MEASURE after_bite=%.0f after_first=%.0f counted_after_first=%.0f after_second=%d counted_after_second=%d max=%d"),LocoValue,KeySide,KeyJumpSide,Chuck->GetSanity(),Chuck->GetCigarettes()-CigsBase,AChuckCharacter::MaxSanity);
            Check(LocoValue==AChuckCharacter::MaxSanity-1 && KeySide==AChuckCharacter::MaxSanity && KeyJumpSide==0 && Chuck->GetSanity()==AChuckCharacter::MaxSanity && Chuck->GetCigarettes()==CigsBase+1,
                TEXT("a bite costs a cigarette of Sanity; a cigarette refills the bar, and once it's full they count up"));
            // Next: the last point of Sanity lost on the wharf: he vanishes and is summoned back at the start.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-100,-560,36)); Chuck->SetSanity(1);
            AstralBase=AAstralSummon::GetStarted(); RespawnsBase=Chuck->GetRespawns(); AstralSeen=0; LocoValue=-1; LocoPrevious=FVector::ZeroVector;
            TestStage=105; StageTime=0;
        }
    }
    else if(TestStage==105)
    {
        if(StageTime>=.1f && StageTime-DeltaSeconds<.1f) Chuck->TakeBite(Chuck->GetActorLocation()+FVector(0,30,0));
        const FString Phase=Chuck->GetAstralName();
        if(Phase==TEXT("Vanishing")) AstralSeen|=1;
        if(Phase==TEXT("Away")) AstralSeen|=2;
        if(Phase==TEXT("Summoning")) AstralSeen|=4;
        // Back: then he must walk off under his own power.
        if(LocoValue<0 && AstralSeen==7 && Phase==TEXT("None") && Chuck->GetRespawns()>RespawnsBase)
        {
            LocoValue=StageTime; LocoPrevious=Chuck->GetActorLocation();
            KeySide=static_cast<float>(FVector::Dist2D(Chuck->GetActorLocation(),AChuckCharacter::StartLocation()));
        }
        if(LocoValue>=0 && StageTime<LocoValue+.8f) Chuck->AddMovementInput(FVector(1,0,0),1);
        if(StageTime>(LocoValue>=0 ? LocoValue+1.f : 9.f))
        {
            const float Walked=LocoValue>=0 ? static_cast<float>(FVector::Dist2D(Chuck->GetActorLocation(),LocoPrevious)) : 0.f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_ASTRAL_MEASURE phases=%d fx=%d respawned_at_s=%.2f from_start_cm=%.2f sanity=%d visible=%d walked_cm=%.1f"),
                AstralSeen,AAstralSummon::GetStarted()-AstralBase,LocoValue,KeySide,Chuck->GetSanity(),Chuck->GetMesh()->IsVisible() ? 1 : 0,Walked);
            Check(AstralSeen==7 && AAstralSummon::GetStarted()-AstralBase==2 && LocoValue>0 && KeySide<5.f && Chuck->GetSanity()==AChuckCharacter::MaxSanity && Walked>20.f,
                TEXT("at zero Sanity Chuck vanishes into astral light and is summoned back at the start, whole, and walks on"));
            // Next: the dock worker. Chuck 1.3 m in front of him: he looks down
            // at the rat; then far off: he looks away. He's solid, not climbable.
            Worker=nullptr;
            for(const TWeakObjectPtr<ADockNPC>& Entry : ADockNPC::All()) if(Entry.IsValid() && Entry->ActorHasTag(TEXT("DockWorkerArt"))) Worker=Entry;
            Chuck->ResetToDock();
            if(Worker.IsValid()) Chuck->SetActorLocation(Worker->GetActorLocation()+Worker->GetActorForwardVector()*130.f-FVector(0,0,Worker->GetActorLocation().Z-36.f));
            Chuck->SetActorRotation((-(Worker.IsValid() ? Worker->GetActorForwardVector() : FVector::ForwardVector)).Rotation());
            LocoValue=0; KeySide=0; KeyJumpSide=0; bLocoFlag=false; WallRunsBase=Chuck->GetWallRuns(); MantlesBase=Chuck->GetMantles();
            TestStage=108; StageTime=0;
        }
    }
    else if(TestStage==108)
    {
        const bool bWorker=Worker.IsValid();
        if(bWorker && StageTime>=1.5f && StageTime-DeltaSeconds<1.5f) { LocoValue=Worker->GetLookAngles().Y; bLocoFlag=Worker->IsWatchingChuck(); }
        // Then walk into him and jump at him: blocked, no wall run, no mantle.
        if(bWorker && StageTime>=1.6f && StageTime<3.2f) Chuck->AddMovementInput((Worker->GetActorLocation()-Chuck->GetActorLocation()).GetSafeNormal2D(),1);
        if(StageTime>=2.6f && StageTime-DeltaSeconds<2.6f) Chuck->JumpPressed();
        if(bWorker && StageTime>=3.3f && StageTime-DeltaSeconds<3.3f) NearLookDown=Worker->GetLookAngles().Y;   // pressed up against him
        if(bWorker && StageTime>=3.4f && StageTime-DeltaSeconds<3.4f)
        {
            KeySide=FVector::Dist2D(Chuck->GetActorLocation(),Worker->GetActorLocation());
            Chuck->ResetToDock(); Chuck->SetActorLocation(Worker->GetActorLocation()+Worker->GetActorForwardVector()*800.f-FVector(0,0,Worker->GetActorLocation().Z-36.f));
        }
        if(bWorker && StageTime>=5.2f && StageTime-DeltaSeconds<5.2f) KeyJumpSide=Worker->IsWatchingChuck() ? 1.f : 0.f;
        // Then the rat waits off to his left (his right is the harbour): he
        // turns his body to it.
        if(bWorker && StageTime>=5.4f && StageTime-DeltaSeconds<5.4f)
        {
            Chuck->ResetToDock();
            Chuck->SetActorLocation(Worker->GetActorLocation()-Worker->GetActorRightVector()*170.f-FVector(0,0,Worker->GetActorLocation().Z-36.f));
        }
        // Their standing pose, measured before the scratch (mid-reaction his hands are at his chest).
        if(StageTime>=8.52f && StageTime-DeltaSeconds<8.52f)
        {
            TArray<AActor*> Talker;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("Dwarf"),Talker);
            if(auto* Speaker=Talker.Num() ? Cast<ADockNPC>(Talker[0]) : nullptr) Speaker->StartVoiceLine(0);
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("DockGuardB"),Talker);
            if(auto* Speaker=Talker.Num() ? Cast<ADockNPC>(Talker[0]) : nullptr) Speaker->StartVoiceLine(0);
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("DockGuard"),Talker);
            if(auto* Speaker=Talker.Num() ? Cast<ADockNPC>(Talker[0]) : nullptr) Speaker->StartVoiceLine(0);
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("DockGuardC"),Talker);
            if(auto* Speaker=Talker.Num() ? Cast<ADockNPC>(Talker[0]) : nullptr) Speaker->StartVoiceLine(0);
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("Sailor"),Talker);
            if(auto* Speaker=Talker.Num() ? Cast<ADockNPC>(Talker[0]) : nullptr) Speaker->StartVoiceLine(0);
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("DockWorkerArt"),Talker);
            if(auto* Speaker=Talker.Num() ? Cast<ADockNPC>(Talker[0]) : nullptr) Speaker->StartVoiceLine(0);
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("ElfElder"),Talker);
            if(auto* Speaker=Talker.Num() ? Cast<ADockNPC>(Talker[0]) : nullptr) Speaker->StartVoiceLine(0);
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("MarketWoman"),Talker);
            if(auto* Speaker=Talker.Num() ? Cast<ADockNPC>(Talker[0]) : nullptr) Speaker->StartVoiceLine(0);
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("Alchemist"),Talker);
            if(auto* Speaker=Talker.Num() ? Cast<ADockNPC>(Talker[0]) : nullptr) Speaker->StartVoiceLine(0);
            // The smith is asked as in conversation: hammer down, a pause, then his line.
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("Blacksmith"),Talker);
            if(auto* Speaker=Talker.Num() ? Cast<ADockNPC>(Talker[0]) : nullptr) Speaker->RequestVoiceLine(0);
        }
        if(StageTime>=8.5f && StageTime-DeltaSeconds<8.5f)
        {
            PoseHumans=0; bPoseOK=true;
            for(const TWeakObjectPtr<ADockNPC>& Entry : ADockNPC::All())
            {
                if(!Entry.IsValid() || Entry==TalkNPC || Entry->IsHostile() || Entry->IsSmith() || Entry->IsKeeper() || Entry->IsSailor() || Entry->IsSeated() || Entry->IsAlchemist() || Entry->IsBobert()) continue;   // the smith's and the keeper's arms are at work; the elf's hands are in her lap, the gnome's in his sleeves; Bobert sits asleep
                const float Out=Entry->GetWiderHandReach(), Straight=Entry->GetStraightArmOut(), Ahead=Entry->GetHandsForward(), Curl=Entry->GetFingerCurl();
                UE_LOG(LogTemp,Display,TEXT("CHUCK_HUMAN_POSE_MEASURE who=%s hand_out_cm=%.1f straight_arm_out_deg=%.1f hand_ahead_cm=%.1f finger_curl_deg=%.1f"),*Entry->DisplayName,Out,Straight,Ahead,Curl);
                bPoseOK &= Out>10.f && Straight<30.f && Ahead<25.f && Curl>10.f; ++PoseHumans;
            }
        }
        // Then the rat scratches his shins: he starts back.
        if(bWorker && StageTime>=8.6f && StageTime-DeltaSeconds<8.6f)
        {
            Chuck->ResetToDock();
            Chuck->SetActorLocation(Worker->GetActorLocation()+Worker->GetActorForwardVector()*55.f-FVector(0,0,Worker->GetActorLocation().Z-36.f));
            Chuck->SetActorRotation((Worker->GetActorLocation()-Chuck->GetActorLocation()).GetSafeNormal2D().Rotation());
            ScratchBase=Worker->GetScratches();
        }
        if(bWorker && StageTime>=8.7f && StageTime-DeltaSeconds<8.7f) { Chuck->Slash(); Chuck->SlashReleased(); }
        if(bWorker && StageTime>=9.3f && StageTime-DeltaSeconds<9.3f) bLocoFlag=Worker->IsReacting();
        if(StageTime>9.4f)
        {
            int32 Moving=0;
            for(const TWeakObjectPtr<ADockNPC>& Entry : ADockNPC::All()) if(Entry.IsValid() && Entry->HasMocap()) ++Moving;
            const float Turned=bWorker ? Worker->GetBodyTurn() : 0.f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_HUMAN_LIFE_MEASURE mocap=%d worker_turn_deg=%.1f"),Moving,Turned);
            Check(Moving>=3 && FMath::Abs(Turned)>60.f,TEXT("the townsfolk move with motion capture, and the worker turns his body to a rat at his side"));
            UE_LOG(LogTemp,Display,TEXT("CHUCK_WORKER_SCRATCH_MEASURE scratches=%d reacting=%d"),bWorker ? Worker->GetScratches()-ScratchBase : 0,bLocoFlag ? 1 : 0);
            Check(bWorker && Worker->GetScratches()>ScratchBase && bLocoFlag,TEXT("a scratch at the worker's shins makes him start back"));
            UE_LOG(LogTemp,Display,TEXT("CHUCK_WORKER_MEASURE present=%d watching_near=%d look_down_deg=%.1f blocked_at_cm=%.1f wall_runs=%d mantles=%d watching_far=%.0f talkable=%d"),
                bWorker ? 1 : 0,bLocoFlag ? 1 : 0,LocoValue,KeySide,Chuck->GetWallRuns()-WallRunsBase,Chuck->GetMantles()-MantlesBase,KeyJumpSide,bWorker && Worker->CanTalk() ? 1 : 0);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_WORKER_LOOK_MEASURE at_130cm_down_deg=%.1f pressed_close_down_deg=%.1f"),LocoValue,NearLookDown);
            Check(bWorker && bLocoFlag && LocoValue<9.f && NearLookDown>15.f && KeyJumpSide==0.f,
                TEXT("the dock worker watches the rat when he's near (head level at 1.3 m, looking down only once it's at his feet) and looks away when he's gone"));
            Check(bWorker && KeySide>24.f+14.f && KeySide<24.f+15.f+12.f && Chuck->GetWallRuns()==WallRunsBase && Chuck->GetMantles()==MantlesBase,
                TEXT("the worker is solid to Chuck but can't be run up or climbed"));
            // Every human stands with arms down: not the model's A-pose (hands
            // ~45 cm out), not held out in front like a sleepwalker (40+ cm
            // ahead). Motion-capture hands clasped or on a hip sit ~17 cm ahead.
            Check(PoseHumans==6 && bPoseOK,TEXT("the worker, the three guards, the market woman and the dwarf stand with their arms down by their sides (not the A-pose, not held out in front), fingers gently curled"));
            // The 2D game's townsfolk, where it put them, with its lines.
            TArray<AActor*> GuardFound, WomanFound;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("DockGuard"),GuardFound);
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("MarketWoman"),WomanFound);
            const auto* GuardNPC=GuardFound.Num()==1 ? Cast<ADockNPC>(GuardFound[0]) : nullptr;
            const auto* WomanNPC=WomanFound.Num()==1 ? Cast<ADockNPC>(WomanFound[0]) : nullptr;
            Check(GuardNPC && WomanNPC && GuardNPC->Lines.Num()==1 && GuardNPC->Lines[0]==TEXT("Move along, rat!")
                && WomanNPC->Lines.Num()==1 && WomanNPC->Lines[0].Contains(TEXT("check the sewer for scraps"))
                && GuardNPC->GetActorLocation().Y<-3900.f && FVector::Dist2D(WomanNPC->GetActorLocation(),FVector(-25,-1240,0))<250.f,
                TEXT("the guard stands at the city gate and the market woman by the red market stalls, each with their line (his now his own voiced \"Move along, rat!\")"));
            // Both gate guards, either side of the gate, each with a spear held upright.
            TArray<AActor*> GuardBFound;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("DockGuardB"),GuardBFound);
            const auto* GuardB=GuardBFound.Num()==1 ? Cast<ADockNPC>(GuardBFound[0]) : nullptr;
            bool bSpears=GuardNPC && GuardB;
            for(const ADockNPC* G : {GuardNPC,GuardB})
            {
                if(!G) continue;
                UE_LOG(LogTemp,Display,TEXT("CHUCK_GUARD_SPEAR_MEASURE at=%s has=%d grip_error_cm=%.1f lean_deg=%.1f"),
                    *G->GetActorLocation().ToString(),G->HasSpear() ? 1 : 0,G->GetSpearGripError(),G->GetSpearLean());
                bSpears&=G->HasSpear() && G->GetSpearGripError()<5.f && G->GetSpearLean()<10.f && G->GetActorLocation().Y<-3900.f;
            }
            bSpears&=GuardNPC && GuardB && (GuardNPC->GetActorLocation().X-260.f)*(GuardB->GetActorLocation().X-260.f)<0.f;   // either side of the gate
            Check(bSpears,TEXT("two guards stand either side of the city gate, each holding a spear upright, fist round its grip"));
            // The woman guard says her line aloud (her ElevenLabs voice), her jaw opening with it.
            UE_LOG(LogTemp,Display,TEXT("CHUCK_GUARDB_VOICE_MEASURE sounds=%d face_bones=%d speaking=%d max_jaw_deg=%.1f blinks=%d line=%s"),
                GuardB ? GuardB->GetVoiceSoundCount() : 0,GuardB ? GuardB->GetFaceBoneCount() : 0,GuardB && GuardB->IsSpeaking() ? 1 : 0,
                GuardB ? GuardB->GetMaxJawOpen() : 0.f,GuardB ? GuardB->GetBlinks() : 0,GuardB && GuardB->Lines.Num() ? *GuardB->Lines[0] : TEXT(""));
            Check(GuardB && GuardB->GetVoiceSoundCount()==1 && GuardB->GetFaceBoneCount()==5 && GuardB->GetMaxJawOpen()>3.f && GuardB->GetBlinks()>=1
                && GuardB->Lines.Num()==1 && GuardB->Lines[0]==TEXT("Stick to the docks, rat."),
                TEXT("the woman guard speaks her line aloud, her jaw opening with it, and blinks"));
            // And the fountain-plaza guard, his own line in his own voice.
            UE_LOG(LogTemp,Display,TEXT("CHUCK_GUARD_VOICE_MEASURE sounds=%d face_bones=%d speaking=%d max_jaw_deg=%.1f blinks=%d line=%s"),
                GuardNPC ? GuardNPC->GetVoiceSoundCount() : 0,GuardNPC ? GuardNPC->GetFaceBoneCount() : 0,GuardNPC && GuardNPC->IsSpeaking() ? 1 : 0,
                GuardNPC ? GuardNPC->GetMaxJawOpen() : 0.f,GuardNPC ? GuardNPC->GetBlinks() : 0,GuardNPC && GuardNPC->Lines.Num() ? *GuardNPC->Lines[0] : TEXT(""));
            Check(GuardNPC && GuardNPC->GetVoiceSoundCount()==1 && GuardNPC->GetFaceBoneCount()==5 && GuardNPC->GetMaxJawOpen()>3.f && GuardNPC->GetBlinks()>=1,
                TEXT("the fountain-plaza guard says \"Move along, rat!\" aloud, his jaw opening with it, and blinks"));
            // The blacksmith at his anvil by the smithy's forge, hammering: the face meets the bar, the tongs in his other fist.
            TArray<AActor*> SmithFound;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("Blacksmith"),SmithFound);
            const auto* Smith=SmithFound.Num()==1 ? Cast<ADockNPC>(SmithFound[0]) : nullptr;
            const AActor* SmithAnvil=Smith ? Smith->GetAnvil() : nullptr;
            const float ToForge=Smith ? static_cast<float>(FVector::Dist2D(Smith->GetActorLocation(),FVector(-780,-3725,0))) : 1e4f;
            const float ToAnvil=Smith && SmithAnvil ? static_cast<float>(FVector::Dist2D(Smith->GetActorLocation(),SmithAnvil->GetActorLocation())) : 1e4f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SMITH_MEASURE present=%d strikes=%d strike_gap_cm=%.1f worst_gap_cm=%.1f tongs_grip_cm=%.1f to_anvil_cm=%.0f to_forge_cm=%.0f forging=%d lines=%d taps=%d worst_tap_cm=%.1f forge_sound=%d"),
                Smith ? 1 : 0,Smith ? Smith->GetStrikes() : 0,Smith ? Smith->GetStrikeGap() : 1e3f,Smith ? Smith->GetWorstStrikeGap() : 1e3f,Smith ? Smith->GetTongsGripError() : 1e3f,ToAnvil,ToForge,
                Smith && Smith->IsForging() ? 1 : 0,Smith ? Smith->Lines.Num() : 0,
                Smith ? Smith->GetTaps() : 0,Smith ? Smith->GetWorstTapGap() : 1e3f,Smith && Smith->IsForgeSounding() ? 1 : 0);
            Check(Smith && SmithAnvil && Smith->GetStrikes()>=3 && Smith->GetWorstStrikeGap()<4.f && Smith->GetTaps()>=3 && Smith->GetWorstTapGap()<4.f && Smith->IsForgeSounding() && Smith->GetTongsGripError()<4.f && ToAnvil<80.f && ToForge<300.f && Smith->CanTalk(),
                TEXT("the blacksmith works at his anvil beside the forge: the hammer's face meets the hot bar on each blow and the bare face on each tap, tongs in his other fist, the forge roaring"));
            // Asked for his line a moment ago: he has stopped work (past his brief pause, often already speaking;
            // the pause itself is measured after the line).
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SMITH_TALK_START pending=%d speaking=%d forging=%d"),Smith && Smith->IsVoicePending() ? 1 : 0,Smith && Smith->IsSpeaking() ? 1 : 0,Smith && Smith->IsForging() ? 1 : 0);
            Check(Smith && (Smith->IsVoicePending() || Smith->IsSpeaking()) && !Smith->IsForging(),
                TEXT("talked to, the smith stops work to answer"));
            // The tavern keeper behind his counter, between the barrels and the cellar hatch, polishing a tankard.
            TArray<AActor*> KeeperFound;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("TavernKeeper"),KeeperFound);
            const auto* Keeper=KeeperFound.Num()==1 ? Cast<ADockNPC>(KeeperFound[0]) : nullptr;
            const FVector KeeperAt=Keeper ? Keeper->GetActorLocation() : FVector(1e4f);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_KEEPER_MEASURE present=%d at=(%.0f,%.0f) tankard_grip_cm=%.1f rag_reach_cm=%.1f rag_through=%d passes=%d lines=%d"),
                Keeper ? 1 : 0,KeeperAt.X,KeeperAt.Y,Keeper ? Keeper->GetTankardGripError() : 1e3f,Keeper ? Keeper->GetRagReachError() : 1e3f,
                Keeper ? Keeper->GetRagThroughTankard() : -1,Keeper ? Keeper->GetPolishPasses() : 0,Keeper ? Keeper->Lines.Num() : 0);
            Check(Keeper && KeeperAt.X>-119.f+24.f && KeeperAt.X<14.f-24.f && KeeperAt.Y>878.f && KeeperAt.Y<941.f
                && Keeper->GetTankardGripError()<3.f && Keeper->GetRagReachError()<4.f && Keeper->GetPolishPasses()>=2 && Keeper->CanTalk(),
                TEXT("the tavern keeper stands behind the counter between the barrels and the cellar hatch, polishing a tankard in his hands"));
            Check(Keeper && Keeper->GetRagThroughTankard()==0,TEXT("the keeper's rag never passes through the tankard's wall"));
            // The old sailor on the court pier, pipe in his mouth, drawing on it and breathing smoke.
            TArray<AActor*> SailorFound;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("Sailor"),SailorFound);
            const auto* Sailor=SailorFound.Num()==1 ? Cast<ADockNPC>(SailorFound[0]) : nullptr;
            const FVector SailorAt=Sailor ? Sailor->GetActorLocation() : FVector(1e4f);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SAILOR_MEASURE present=%d at=(%.0f,%.0f) pipe_mouth_cm=%.1f draws=%d hold_cm=%.1f puffs=%d lines=%d"),
                Sailor ? 1 : 0,SailorAt.X,SailorAt.Y,Sailor ? Sailor->GetPipeMouthError() : 1e3f,Sailor ? Sailor->GetPipeDraws() : 0,
                Sailor ? Sailor->GetPipeHoldError() : 1e3f,Sailor ? Sailor->GetPipePuffs() : 0,Sailor ? Sailor->Lines.Num() : 0);
            Check(Sailor && SailorAt.X>1500.f && SailorAt.X<2330.f && FMath::Abs(SailorAt.Y-3080.f)<150.f && FMath::Abs(SailorAt.Y-3080.f)>15.f+24.f
                && Sailor->GetPipeMouthError()<1.f && Sailor->GetPipeDraws()>=2 && Sailor->GetPipeHoldError()<4.f && Sailor->GetPipePuffs()>0 && Sailor->CanTalk(),
                TEXT("an old sailor stands on the court pier, off its walking line, his pipe in his mouth, drawing on it and breathing out smoke"));
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SAILOR_VOICE_MEASURE sounds=%d face_bones=%d max_jaw_deg=%.1f blinks=%d pipe_out=%.2f line=%s"),
                Sailor ? Sailor->GetVoiceSoundCount() : 0,Sailor ? Sailor->GetFaceBoneCount() : 0,Sailor ? Sailor->GetMaxJawOpen() : 0.f,
                Sailor ? Sailor->GetBlinks() : 0,Sailor ? Sailor->GetPipeOut() : 0.f,Sailor && Sailor->Lines.Num() ? *Sailor->Lines[0] : TEXT(""));
            Check(Sailor && Sailor->GetVoiceSoundCount()==1 && Sailor->GetFaceBoneCount()==5 && Sailor->GetMaxJawOpen()>3.f && Sailor->GetBlinks()>=1
                && Sailor->Lines.Num()==1 && Sailor->Lines[0].StartsWith(TEXT("Another ship came back with no crew")),
                TEXT("the old sailor speaks his line aloud, his pipe out of his mouth, his jaw moving with it, and blinks"));
            // The dock worker by the tavern speaks his line (user 2026-10-06).
            {
                TArray<AActor*> WorkerFound;
                UGameplayStatics::GetAllActorsWithTag(this,TEXT("DockWorkerArt"),WorkerFound);
                const auto* Speaker=WorkerFound.Num()==1 ? Cast<ADockNPC>(WorkerFound[0]) : nullptr;
                UE_LOG(LogTemp,Display,TEXT("CHUCK_WORKER_VOICE_MEASURE sounds=%d face_bones=%d speaking=%d max_jaw_deg=%.1f blinks=%d line=%s"),
                    Speaker ? Speaker->GetVoiceSoundCount() : 0,Speaker ? Speaker->GetFaceBoneCount() : 0,Speaker && Speaker->IsSpeaking() ? 1 : 0,
                    Speaker ? Speaker->GetMaxJawOpen() : 0.f,Speaker ? Speaker->GetBlinks() : 0,Speaker && Speaker->Lines.Num() ? *Speaker->Lines[0] : TEXT(""));
                Check(Speaker && Speaker->GetVoiceSoundCount()==1 && Speaker->GetFaceBoneCount()==5 && Speaker->IsSpeaking() && Speaker->GetMaxJawOpen()>3.f && Speaker->GetBlinks()>=1
                    && Speaker->Lines.Num()==1 && Speaker->Lines[0].StartsWith(TEXT("Don\u2019t you worry, Chuck!")),
                    TEXT("the dock worker by the tavern speaks his line aloud, his jaw moving with it, and blinks"));
            }
            // The old elf on the bench by the fountain: hips on the bench, feet on the paving, hands in her lap.
            TArray<AActor*> ElfFound;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("ElfElder"),ElfFound);
            const auto* Elf=ElfFound.Num()==1 ? Cast<ADockNPC>(ElfFound[0]) : nullptr;
            const FVector ElfAt=Elf ? Elf->GetActorLocation() : FVector(1e4f);
            const FVector ToBench=FRotator(0,ADockNPC::ElfYaw,0).UnrotateVector(ElfAt-ADockNPC::ElfBench);   // X forward off the bench's middle, Y along it
            const float ElfToFountain=static_cast<float>(FVector::Dist2D(ElfAt,FVector(260,-3320,0)));
            UE_LOG(LogTemp,Display,TEXT("CHUCK_ELF_MEASURE present=%d at=(%.0f,%.0f) seat_cm=%.1f bench_top_cm=%.0f foot_lift_cm=%.1f lap_hand_cm=%.1f to_fountain_cm=%.0f body_turn_deg=%.1f mocap=%d lines=%d"),
                Elf ? 1 : 0,ElfAt.X,ElfAt.Y,Elf ? Elf->GetSeatHeight() : 0.f,ADockNPC::ElfBench.Z,Elf ? Elf->GetFootLiftError() : 1e3f,Elf ? Elf->GetLapHandError() : 1e3f,
                ElfToFountain,Elf ? Elf->GetBodyTurn() : 0.f,Elf && Elf->HasMocap() ? 1 : 0,Elf ? Elf->Lines.Num() : 0);
            // Her hip joints a sit-bone above the bench top (not standing at ~85 cm), over the bench's 50 cm depth near its front edge;
            // on the bay side of the fountain (north of it, toward the harbour) and well away from the alchemist's shop.
            const float ElfToAlchemist=static_cast<float>(FVector::Dist2D(ElfAt,ADockNPC::AlchemistFeet));
            Check(Elf && Elf->HasMocap() && FMath::Abs(Elf->GetSeatHeight()-ADockNPC::ElfBench.Z-9.f)<4.f && FMath::Abs(ToBench.Y)<80.f && ToBench.X>0.f && ToBench.X<25.f
                && Elf->GetFootLiftError()<2.f && Elf->GetLapHandError()<3.f && ElfToFountain<1100.f && ElfAt.Y>-3320.f+400.f && ElfToAlchemist>800.f
                && FMath::Abs(Elf->GetBodyTurn())<1.f && Elf->CanTalk(),
                TEXT("an old elf sits on her bench on the bay side of the fountain, away from the alchemist: hips on the bench, feet flat on the paving, hands in her lap, never turning from it"));
            // The market woman's recorded line (user 2026-10-06), started with the others.
            {
                TArray<AActor*> MarketFound;
                UGameplayStatics::GetAllActorsWithTag(this,TEXT("MarketWoman"),MarketFound);
                const auto* Market=MarketFound.Num()==1 ? Cast<ADockNPC>(MarketFound[0]) : nullptr;
                UE_LOG(LogTemp,Display,TEXT("CHUCK_MARKET_VOICE_MEASURE sounds=%d face_bones=%d speaking=%d max_jaw_deg=%.1f blinks=%d line=%s"),
                    Market ? Market->GetVoiceSoundCount() : 0,Market ? Market->GetFaceBoneCount() : 0,Market && Market->IsSpeaking() ? 1 : 0,
                    Market ? Market->GetMaxJawOpen() : 0.f,Market ? Market->GetBlinks() : 0,Market && Market->Lines.Num() ? *Market->Lines[0] : TEXT(""));
                Check(Market && Market->GetVoiceSoundCount()==1 && Market->GetFaceBoneCount()==5 && Market->GetMaxJawOpen()>3.f && Market->GetBlinks()>=1
                    && Market->Lines.Num()==1 && Market->Lines[0].StartsWith(TEXT("No handouts.")),
                    TEXT("the market woman speaks her line aloud, her jaw moving with it, and blinks"));
            }
            // Her recorded line (user 2026-10-06), started with the others: her jaw moves with it as she sits.
            UE_LOG(LogTemp,Display,TEXT("CHUCK_ELF_VOICE_MEASURE sounds=%d face_bones=%d speaking=%d max_jaw_deg=%.1f blinks=%d line=%s"),
                Elf ? Elf->GetVoiceSoundCount() : 0,Elf ? Elf->GetFaceBoneCount() : 0,Elf && Elf->IsSpeaking() ? 1 : 0,
                Elf ? Elf->GetMaxJawOpen() : 0.f,Elf ? Elf->GetBlinks() : 0,Elf && Elf->Lines.Num() ? *Elf->Lines[0] : TEXT(""));
            Check(Elf && Elf->GetVoiceSoundCount()==1 && Elf->GetFaceBoneCount()==5 && Elf->IsSpeaking() && Elf->GetMaxJawOpen()>3.f && Elf->GetBlinks()>=1
                && Elf->Lines.Num()==1 && Elf->Lines[0].StartsWith(TEXT("Well, look at you!")),
                TEXT("the old elf speaks her line aloud from her bench, her jaw moving with it, and blinks"));
            // The gnome alchemist before his shop, forearms across so his sleeves hide his hands.
            TArray<AActor*> GnomeFound;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("Alchemist"),GnomeFound);
            const auto* Gnome=GnomeFound.Num()==1 ? Cast<ADockNPC>(GnomeFound[0]) : nullptr;
            const FVector GnomeAt=Gnome ? Gnome->GetActorLocation() : FVector(1e4f);
            const float ToShop=static_cast<float>(FVector::Dist2D(GnomeAt,FVector(1280,-3760,0)));
            UE_LOG(LogTemp,Display,TEXT("CHUCK_ALCHEMIST_MEASURE present=%d at=(%.0f,%.0f) to_shop_front_cm=%.0f eye_cm=%.0f sleeve_reach_cm=%.1f wrist_gap_cm=%.1f hands_ahead_cm=%.1f mocap=%d lines=%d"),
                Gnome ? 1 : 0,GnomeAt.X,GnomeAt.Y,ToShop,Gnome ? Gnome->GetEyeHeight() : 0.f,Gnome ? Gnome->GetSleeveReachError() : 1e3f,Gnome ? Gnome->GetWristGap() : 1e3f,
                Gnome ? Gnome->GetHandsForward() : 0.f,Gnome && Gnome->HasMocap() ? 1 : 0,Gnome ? Gnome->Lines.Num() : 0);
            // Gnome height (5e: 3-4 ft; eyes well under a man's waist-high counter), in front of the shop, wrists together ahead of him.
            Check(Gnome && Gnome->HasMocap() && GnomeAt.Y>-3760.f && ToShop<250.f && Gnome->GetEyeHeight()>70.f && Gnome->GetEyeHeight()<100.f
                && Gnome->GetSleeveReachError()<2.f && Gnome->GetWristGap()<8.f && Gnome->GetHandsForward()>8.f && Gnome->CanTalk(),
                TEXT("a gnome alchemist stands before the alchemist's shop, forearms across so his sleeves meet over his hands"));
            // His recorded line (user 2026-10-06), started with the others.
            UE_LOG(LogTemp,Display,TEXT("CHUCK_ALCHEMIST_VOICE_MEASURE sounds=%d face_bones=%d speaking=%d max_jaw_deg=%.1f blinks=%d line=%s"),
                Gnome ? Gnome->GetVoiceSoundCount() : 0,Gnome ? Gnome->GetFaceBoneCount() : 0,Gnome && Gnome->IsSpeaking() ? 1 : 0,
                Gnome ? Gnome->GetMaxJawOpen() : 0.f,Gnome ? Gnome->GetBlinks() : 0,Gnome && Gnome->Lines.Num() ? *Gnome->Lines[0] : TEXT(""));
            Check(Gnome && Gnome->GetVoiceSoundCount()==1 && Gnome->GetFaceBoneCount()==5 && Gnome->IsSpeaking() && Gnome->GetMaxJawOpen()>3.f && Gnome->GetBlinks()>=1
                && Gnome->Lines.Num()==1 && Gnome->Lines[0].StartsWith(TEXT("Summon.")),
                TEXT("the gnome alchemist speaks his line aloud, his jaw moving with it, and blinks"));
            // The sewer's life: rats just past the first gap (the scratch lesson) and further on, moss tufts along it.
            // Counted where they were placed: by now they have wandered.
            const int32 FirstGroup=GetSewerFirstGroupPlaced();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SEWER_LIFE_MEASURE rats=%d first_group=%d moss_tufts=%d"),GetSewerRatsPlaced(),FirstGroup,GetSewerTuftsPlaced());
            Check(GetSewerRatsPlaced()>=8 && FirstGroup>=3 && GetSewerTuftsPlaced()>=40,TEXT("the sewer has rats (a group just past the first gap) and moss tufts holding cigarettes"));
            // And one at the Dock Street side gate by the sewer hatch.
            TArray<AActor*> GuardCFound;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("DockGuardC"),GuardCFound);
            const auto* GuardC=GuardCFound.Num()==1 ? Cast<ADockNPC>(GuardCFound[0]) : nullptr;
            const float ToGate=GuardC ? static_cast<float>(FVector::Dist2D(GuardC->GetActorLocation(),FVector(-1748,3650,0))) : 1e3f;
            const float ToHatch=GuardC ? static_cast<float>(FVector::Dist2D(GuardC->GetActorLocation(),FVector(-1580,3900,0))) : 0.f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SIDE_GUARD_MEASURE to_gate_cm=%.0f to_hatch_cm=%.0f grip_error_cm=%.1f lean_deg=%.1f"),
                ToGate,ToHatch,GuardC ? GuardC->GetSpearGripError() : 1e3f,GuardC ? GuardC->GetSpearLean() : 90.f);
            Check(GuardC && GuardC->HasSpear() && GuardC->GetSpearGripError()<5.f && GuardC->GetSpearLean()<10.f && ToGate<250.f && ToHatch>300.f,
                TEXT("a third guard stands by the Dock Street side gate near the sewer hatch, spear upright and gripped, clear of the hatch"));
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SIDE_GUARD_VOICE_MEASURE sounds=%d face_bones=%d max_jaw_deg=%.1f blinks=%d line=%s"),
                GuardC ? GuardC->GetVoiceSoundCount() : 0,GuardC ? GuardC->GetFaceBoneCount() : 0,GuardC ? GuardC->GetMaxJawOpen() : 0.f,
                GuardC ? GuardC->GetBlinks() : 0,GuardC && GuardC->Lines.Num() ? *GuardC->Lines[0] : TEXT(""));
            Check(GuardC && GuardC->GetVoiceSoundCount()==1 && GuardC->GetFaceBoneCount()==5 && GuardC->GetMaxJawOpen()>3.f && GuardC->GetBlinks()>=1
                && GuardC->Lines.Num()==1 && GuardC->Lines[0]==TEXT("Stick to the docks, rat!"),
                TEXT("the guard by the sewer hatch says \"Stick to the docks, rat!\" aloud, his jaw opening with it, and blinks"));
            // The dwarf by the smithy: short, his battle axe grounded at his side, fist round its wrap.
            TArray<AActor*> DwarfFound;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("Dwarf"),DwarfFound);
            const auto* Dwarf=DwarfFound.Num()==1 ? Cast<ADockNPC>(DwarfFound[0]) : nullptr;
            const float ToSmithy=Dwarf ? static_cast<float>(FVector::Dist2D(Dwarf->GetActorLocation(),FVector(-865,-3760,0))) : 1e4f;
            const float ToBarrel=Dwarf ? static_cast<float>(FVector::Dist2D(Dwarf->GetActorLocation(),FVector(-1110,-3520,0))) : 1e4f;   // the quench tub
            UE_LOG(LogTemp,Display,TEXT("CHUCK_DWARF_MEASURE present=%d axe=%d grip_error_cm=%.1f lean_deg=%.1f eye_cm=%.0f to_smithy_cm=%.0f to_barrel_cm=%.0f lines=%d mocap=%d look_pitch_deg=%.1f"),
                Dwarf ? 1 : 0,Dwarf && Dwarf->HasAxe() ? 1 : 0,Dwarf ? Dwarf->GetSpearGripError() : 1e3f,Dwarf ? Dwarf->GetSpearLean() : 90.f,
                Dwarf ? Dwarf->GetEyeHeight() : 0.f,ToSmithy,ToBarrel,Dwarf ? Dwarf->Lines.Num() : 0,Dwarf && Dwarf->HasMocap() ? 1 : 0,Dwarf ? Dwarf->GetLookAngles().Y : 99.f);
            Check(Dwarf && Dwarf->HasAxe() && Dwarf->GetSpearGripError()<5.f && Dwarf->GetSpearLean()<10.f && Dwarf->GetEyeHeight()<135.f && ToSmithy<450.f && ToBarrel<140.f && Dwarf->CanTalk() && Dwarf->HasMocap() && Dwarf->GetLookAngles().Y<=.5f,
                TEXT("a dwarf stands by the smithy beside the smith's quenching barrel, shorter than the townsfolk, his battle axe grounded at his side and gripped"));
            // His voice (docs/NPC-VOICE-PLAN.md): the line's sound and face bones loaded, and while he speaks his jaw opens with it.
            UE_LOG(LogTemp,Display,TEXT("CHUCK_DWARF_VOICE_MEASURE sounds=%d face_bones=%d speaking=%d max_jaw_deg=%.1f jaw_deg=%.1f blinks=%d line=%s"),
                Dwarf ? Dwarf->GetVoiceSoundCount() : 0,Dwarf ? Dwarf->GetFaceBoneCount() : 0,Dwarf && Dwarf->IsSpeaking() ? 1 : 0,
                Dwarf ? Dwarf->GetMaxJawOpen() : 0.f,Dwarf ? Dwarf->GetJawOpen() : 0.f,Dwarf ? Dwarf->GetBlinks() : 0,Dwarf && Dwarf->Lines.Num() ? *Dwarf->Lines[0] : TEXT(""));
            // The score sinks under them while they speak.
            UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_DUCK_MEASURE speaking=%d duck=%.2f tracks=%d"),Dwarf && Dwarf->IsSpeaking() ? 1 : 0,MusicDuck,MusicTracks.Num());
            Check(Dwarf && Dwarf->IsSpeaking() && MusicDuck<.4f && MusicTracks.Num()==31 && MusicTracks[0].IsValid(),   // docks, sewer, night, Chult, Chult bridge, Chult temple, temple interior, temple run, sanctum, ship, ship concertina, ship storm, ship storm intense, Phlegethos, Phlegethos 2, the fortress encounter, the Feywild's main, dark, open, maze and its second main (2026-11-20), the dense woods' own and its copy of the main (2026-11-28), the city night, sewer and day (2026-12-08), the tower and the cabin (2026-12-14), the desert arrival and the desert (2026-12-17), the desert trio (2026-12-25)
                TEXT("the music ducks under NPC speech"));
            Check(Dwarf && Dwarf->GetVoiceSoundCount()==1 && Dwarf->GetFaceBoneCount()==5 && Dwarf->IsSpeaking() && Dwarf->GetMaxJawOpen()>4.f && Dwarf->GetBlinks()>=1
                && Dwarf->Lines.Num()==1 && Dwarf->Lines[0].StartsWith(TEXT("Ach, away")),
                TEXT("the dwarf speaks his line aloud: his voice plays and his jaw opens with it, and he blinks"));
            // Bobert asleep in his barrel beside the spawn: all of him inside it, head bowed, breathing, hands on his knees, silent.
            TArray<AActor*> BobertFound;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("Bobert"),BobertFound);
            const auto* Bobert=BobertFound.Num()==1 ? Cast<ADockNPC>(BobertFound[0]) : nullptr;
            const AActor* Cask=Bobert ? Bobert->GetBarrel() : nullptr;
            const float ToStart=Cask ? static_cast<float>(FVector::Dist2D(Cask->GetActorLocation(),AChuckCharacter::StartLocation())) : 1e4f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_BOBERT_MEASURE present=%d barrel=%d fit_error_cm=%.1f head_bow_deg=%.1f breaths=%d hand_rest_cm=%.1f lines=%d to_start_cm=%.0f"),
                Bobert ? 1 : 0,Cask ? 1 : 0,Bobert ? Bobert->GetSleepFitError() : 1e3f,Bobert ? Bobert->GetHeadBow() : 0.f,Bobert ? Bobert->GetBreaths() : 0,
                Bobert ? Bobert->GetRestingHandError() : 1e3f,Bobert ? Bobert->Lines.Num() : 0,ToStart);
            Check(Bobert && Cask && Bobert->GetSleepFitError()<2.f && Bobert->GetHeadBow()>25.f && Bobert->GetBreaths()>=1 && Bobert->GetRestingHandError()<6.f
                && !Bobert->CanTalk() && ToStart<250.f,
                TEXT("Bobert sits asleep in his barrel beside the spawn: all of him inside it, head bowed, breathing, his forearms folded on his knees, silent"));
            // Next: talk, on the real keys, with a stand-in NPC who has lines.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,-20,36));
            TalkNPC=GetWorld()->SpawnActor<ADockNPC>(FVector(-240+100,-20,90),FRotator(0,180,0));
            if(TalkNPC.IsValid()) { TalkNPC->DisplayName=TEXT("Stand-in"); TalkNPC->Lines={TEXT("First line."),TEXT("Second line.")}; }
            auto* KeyPC=Cast<APlayerController>(Chuck->GetController());
            Chuck->EnableInput(KeyPC); Chuck->SetLookLocked(true);
            TalkSeen=0; LocoPrevious=Chuck->GetActorLocation();
            TestStage=109; StageTime=0;
        }
    }
    else if(TestStage==109)
    {
        auto* KeyPC=Cast<APlayerController>(Chuck->GetController());
        auto Press=[&](const FKey& Key,float At){ if(StageTime>=At && StageTime-DeltaSeconds<At) KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Pressed,1)); if(StageTime>=At+.05f && StageTime-DeltaSeconds<At+.05f) KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Released,0)); };
        FString Speaker, Line;
        if(StageTime>=.4f && StageTime-DeltaSeconds<.4f && Chuck->GetTalkPrompt()==TalkNPC.Get()) TalkSeen|=1;   // prompt in reach
        Press(EKeys::F,.5f);
        if(StageTime>=.7f && StageTime-DeltaSeconds<.7f && Chuck->GetDialogue(Speaker,Line) && Line==TEXT("First line.")) TalkSeen|=2;
        // Trying to walk off mid-line does nothing.
        if(StageTime>=.8f && StageTime<1.2f) KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::S,StageTime-DeltaSeconds<.8f ? IE_Pressed : IE_Repeat,1));
        if(StageTime>=1.2f && StageTime-DeltaSeconds<1.2f) { KeyPC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::S,IE_Released,0)); if(FVector::Dist2D(Chuck->GetActorLocation(),LocoPrevious)<2.f) TalkSeen|=4; }
        Press(EKeys::F,1.4f);
        if(StageTime>=1.6f && StageTime-DeltaSeconds<1.6f && Chuck->GetDialogue(Speaker,Line) && Line==TEXT("Second line.") && Speaker==TEXT("Stand-in")) TalkSeen|=8;
        Press(EKeys::F,1.8f);
        if(StageTime>=2.f && StageTime-DeltaSeconds<2.f && !Chuck->IsTalking()) TalkSeen|=16;
        if(StageTime>2.2f)
        {
            // The worker has a line of his own now (user 2026-10-06): he can be talked to.
            bool bWorkerTalks=false;
            for(const TWeakObjectPtr<ADockNPC>& Entry : ADockNPC::All()) if(Entry.IsValid() && Entry->ActorHasTag(TEXT("DockWorkerArt")) && Entry->CanTalk()) bWorkerTalks=true;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_TALK_MEASURE steps=%d worker_talks=%d"),TalkSeen,bWorkerTalks ? 1 : 0);
            Check(TalkSeen==31 && bWorkerTalks,TEXT("F / Y talks to an NPC with lines: a prompt in reach, lines advance, Chuck stays put, then it closes; the worker has his line"));
            if(TalkNPC.IsValid()) TalkNPC->Destroy();
            KeyPC->FlushPressedKeys(); Chuck->DisableInput(KeyPC); Chuck->SetLookLocked(false);
            // Next: the cargo wharf.
            // Next: the cargo wharf. Run up the warehouse's stone plinth and climb onto it.
            Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-180,-610,36));
            Chuck->SetActorRotation(FRotator(0,-90,0)); Chuck->Recenter(); Chuck->SetTestStick(FVector2D(0,1));
            PullUpsBase=Chuck->GetPullUps(); HangAt=-1; WallEnterAt=-1;
            TestStage=82; StageTime=0;
        }
    }
    else if(TestStage==82)
    {
        if(StageTime<.3f) Chuck->AddMovementInput(FVector(0,-1,0),1);
        if(StageTime>=.3f && StageTime-DeltaSeconds<.3f) Chuck->JumpPressed();
        if(FCString::Strcmp(Chuck->GetGaitName(),TEXT("Climb"))==0) Chuck->SetTestStick(FVector2D::ZeroVector);
        if(StageTime>3.f)
        {
            const FVector At=Chuck->GetActorLocation();
            const bool bGround=Chuck->GetCharacterMovement()->IsMovingOnGround();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_WHARF_MEASURE route=plinth pullups=%d z=%.2f ground=%d"),Chuck->GetPullUps()-PullUpsBase,At.Z,bGround ? 1 : 0);
            Check(Chuck->GetPullUps()>PullUpsBase && FMath::Abs(At.Z-(115.f+32.5f))<3.f && bGround,TEXT("the warehouse's stone plinth is a ledge he climbs onto"));
            // Next: bounce up the alley between the warehouse and the sail loft.
            Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-5,-760,36));
            Chuck->SetActorRotation(FRotator(0,180,0)); Chuck->Recenter(); Chuck->SetTestStick(FVector2D(0,1));
            PullUpsBase=Chuck->GetPullUps(); HangAt=-1; WallEnterAt=-1;
            TestStage=83; StageTime=0;
        }
    }
    else if(TestStage==83)
    {
        if(StageTime>=.1f && StageTime-DeltaSeconds<.1f) Chuck->JumpPressed();
        const bool bRunning=Chuck->IsWallRunning();
        if(bRunning && WallEnterAt<0) { WallEnterAt=StageTime; Chuck->SetTestStick(FVector2D::ZeroVector); }
        if(!bRunning) WallEnterAt=-1;
        if(bRunning && WallEnterAt>=0 && StageTime>=WallEnterAt+.25f && StageTime-DeltaSeconds<WallEnterAt+.25f) Chuck->JumpPressed();
        if(Chuck->IsHanging() && HangAt<0) HangAt=StageTime;
        if(HangAt>=0 && StageTime>=HangAt+.3f && StageTime-DeltaSeconds<HangAt+.3f) Chuck->JumpPressed();
        if(StageTime>5.f)
        {
            const FVector At=Chuck->GetActorLocation();
            const bool bGround=Chuck->GetCharacterMovement()->IsMovingOnGround();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_WHARF_MEASURE route=alley pullups=%d z=%.2f ground=%d"),Chuck->GetPullUps()-PullUpsBase,At.Z,bGround ? 1 : 0);
            Check(Chuck->GetPullUps()>PullUpsBase && At.Z>255.f && bGround,TEXT("bouncing up the alley between the warehouse and the sail loft reaches the roofs"));
            // Next: Chandlers' Row. Run across the first roof and leap the gap to the higher one.
            Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-370,-1100,214),false,nullptr,ETeleportType::TeleportPhysics);
            Chuck->SetActorRotation(FRotator(0,-90,0)); Chuck->Recenter(); Chuck->SetTestStick(FVector2D(0,1)); Chuck->SetRunHeld(true);
            PullUpsBase=Chuck->GetPullUps(); bKeyMeasured=false;
            TestStage=85; StageTime=0;
        }
    }
    else if(TestStage==85)
    {
        const FVector At=Chuck->GetActorLocation();
        const bool bGround=Chuck->GetCharacterMovement()->IsMovingOnGround();
        if(bGround && !bKeyMeasured) Chuck->AddMovementInput(FVector(0,-1,0),1);
        if(bGround && !bKeyMeasured && At.Y<-1212.f) { Chuck->JumpPressed(); bKeyMeasured=true; }  // leap from the roof edge
        if(FCString::Strcmp(Chuck->GetGaitName(),TEXT("Climb"))==0) Chuck->SetTestStick(FVector2D::ZeroVector);
        if(StageTime>5.f)
        {
            UE_LOG(LogTemp,Display,TEXT("CHUCK_DISTRICT_MEASURE route=roof_leap leaped=%d pullups=%d z=%.2f y=%.2f ground=%d"),bKeyMeasured ? 1 : 0,Chuck->GetPullUps()-PullUpsBase,At.Z,At.Y,bGround ? 1 : 0);
            Check(bKeyMeasured && Chuck->GetPullUps()>PullUpsBase && FMath::Abs(At.Z-(235.f+34.65f))<3.f && bGround,TEXT("a leap across the roof gap catches the higher roof and climbs up"));
            // Next: walk up the ramp onto the customs terrace.
            Chuck->SetRunHeld(false); Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock();
            Chuck->SetActorLocation(FVector(-25,-1380,36),false,nullptr,ETeleportType::TeleportPhysics); Chuck->SetActorRotation(FRotator(0,-90,0)); Chuck->Recenter();
            TestStage=86; StageTime=0;
        }
    }
    else if(TestStage==86)
    {
        if(StageTime<4.5f) Chuck->AddMovementInput(FVector(0,-1,0),1);
        if(StageTime>5.2f)
        {
            const FVector At=Chuck->GetActorLocation();
            const bool bGround=Chuck->GetCharacterMovement()->IsMovingOnGround();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_DISTRICT_MEASURE route=ramp z=%.2f y=%.2f ground=%d"),At.Z,At.Y,bGround ? 1 : 0);
            Check(FMath::Abs(At.Z-(90.f+34.65f))<3.f && bGround,TEXT("the ramp walks him up onto the customs terrace"));
            Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); StageTime=0;
            // Screenshots stall frames, so they come from an unmeasured replay:
            // the roll seen from the side, then the side jump from behind.
            if(FParse::Param(FCommandLine::Get(),TEXT("ChuckCapture")))
            {
                Chuck->SetActorRotation(FRotator(0,90,0)); Chuck->Recenter(); Chuck->SetActorRotation(FRotator::ZeroRotator);
                Chuck->DodgeToward(FVector2D::ZeroVector); TestStage=56;
            }
            else TestStage=52;
        }
    }
    else if(TestStage==56 || TestStage==57)
    {
        const bool bRoll=TestStage==56;
        for(const float Shot : {.1f,.18f,.3f,.5f})
            if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/%s_%03d.png"),bRoll ? TEXT("Roll") : TEXT("SideJump"),FMath::RoundToInt(Shot*100)),true,false);
        if(StageTime>1.5f)
        {
            Chuck->ResetToDock(); StageTime=0;
            if(bRoll) { Chuck->DodgeToward(FVector2D(1,0)); TestStage=57; }
            else
            {
                // Then the run from the side.
                Chuck->SetActorLocation(FVector(-240,0,36)); Chuck->SetActorRotation(FRotator(0,90,0)); Chuck->Recenter();
                Chuck->SetActorRotation(FRotator::ZeroRotator); Chuck->SetRunHeld(true); TestStage=60;
            }
        }
    }
    else if(TestStage==60)
    {
        Chuck->AddMovementInput(FVector(1,0,0),1);
        // The run, then a running jump (the stick held so it lands into the stride).
        if(StageTime>=1.4f && StageTime-DeltaSeconds<1.4f) { Chuck->SetTestStick(FVector2D(0,1)); Chuck->Jump(); }
        for(const float Shot : {1.2f,1.27f,1.34f,1.5f,1.6f,1.7f,1.85f})
            if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/%s_%03d.png"),Shot<1.4f ? TEXT("Run") : TEXT("RunJump"),FMath::RoundToInt(Shot*100)),true,false);
        if(StageTime>2.2f)
        {
            // Then a slash pair, seen from the front three-quarter.
            Chuck->SetRunHeld(false); Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock();
            Chuck->SetActorRotation(FRotator(0,150,0)); Chuck->Recenter(); Chuck->SetActorRotation(FRotator::ZeroRotator);
            Chuck->Slash(); Chuck->SlashReleased(); TestStage=69; StageTime=0;
        }
    }
    else if(TestStage==69)
    {
        if(StageTime>=.1f && StageTime-DeltaSeconds<.1f) { Chuck->Slash(); Chuck->SlashReleased(); }
        for(const float Shot : {.1f,.16f,.22f,.3f,.38f,.44f,.52f})
            if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Slash_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        if(StageTime>1.5f)
        {
            // Then a grass shred among a few tufts, from the front three-quarter.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,-20,36));
            Chuck->SetActorRotation(FRotator(0,150,0)); Chuck->Recenter(); Chuck->SetActorRotation(FRotator::ZeroRotator);
            TestTufts.Reset();
            for(const FVector& Spot : {FVector(30,0,0),FVector(20,45,1),FVector(55,-40,2),FVector(-15,-50,1),FVector(80,25,0)})
                TestTufts.Add(AGrassTuft::Plant(GetWorld(),FVector2D(-240+Spot.X,-20+Spot.Y),static_cast<int32>(Spot.Z),Spot.X*7.f,1.f));
            TestJar=AClayJar::Place(GetWorld(),FVector2D(-240+34,-20-26),30.f,2);
            TestStage=96; StageTime=0;
        }
    }
    else if(TestStage==96)
    {
        if(StageTime>=.3f && StageTime-DeltaSeconds<.3f) { Chuck->Slash(); Chuck->SlashReleased(); }
        for(const float Shot : {.25f,.46f,.52f,.6f,.72f,.9f,1.3f})
            if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Grass_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        if(StageTime>2.f)
        {
            for(auto& Tuft : TestTufts) if(Tuft.IsValid()) Tuft->Destroy();
            TestTufts.Reset();
            if(TestJar.IsValid()) TestJar->Destroy();
            for(TActorIterator<ACigarettePickup> It(GetWorld()); It; ++It) It->Destroy();
            // Then a rat encounter from the side at rat height, on open quay:
            // it comes in, gives its tell, lunges; Chuck rakes it twice.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-150,-20,36));
            Chuck->SetActorRotation(FRotator(0,90,0)); Chuck->Recenter(); Chuck->SetActorRotation(FRotator::ZeroRotator);
            TestRat=AEnemyRat::Place(GetWorld(),FVector2D(-30,-20),180.f);
            LocoValue=-1;
            TestStage=103; StageTime=0;
        }
    }
    else if(TestStage==103)
    {
        // Chuck holds still until the bite lands, then rakes whenever it's in reach.
        if(TestRat.IsValid() && !TestRat->IsDead() && StageTime>1.4f)
        {
            const FVector To=TestRat->GetActorLocation()-Chuck->GetActorLocation();
            Chuck->SetActorRotation(FRotator(0,To.Rotation().Yaw,0));
            if(To.Size2D()<AChuckCharacter::SlashReach+AEnemyRat::HitRadius+4.f && StageTime-LocoValue>.5f) { Chuck->Slash(); Chuck->SlashReleased(); LocoValue=StageTime; }
        }
        for(const float Shot : {.3f,.8f,1.05f,1.2f,1.35f,1.6f,2.f,2.4f,2.8f,3.4f})
            if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Rat_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        if(StageTime>4.f)
        {
            if(TestRat.IsValid()) TestRat->Destroy();
            for(TActorIterator<ACigarettePickup> It(GetWorld()); It; ++It) It->Destroy();
            // Then the last point of Sanity: he vanishes, and is summoned back
            // at the start, seen from the front three-quarter.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-150,-20,36)); Chuck->SetSanity(1);
            Chuck->TakeBite(Chuck->GetActorLocation()+FVector(0,30,0));
            LocoValue=-1;
            TestStage=106; StageTime=0;
        }
    }
    else if(TestStage==106)
    {
        const FString Phase=Chuck->GetAstralName();
        if(Phase==TEXT("Vanishing") && StageTime<3.f)
            for(const float Shot : {.75f,1.05f,1.3f})
                if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Vanish_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        if(Phase==TEXT("Summoning") && LocoValue<0)
        {
            // Turn the view to his front for the capture (play keeps it behind him).
            LocoValue=StageTime;
            Chuck->SetActorRotation(FRotator(0,150,0)); Chuck->Recenter(); Chuck->SetActorRotation(FRotator::ZeroRotator);
        }
        if(LocoValue>=0)
            for(const float Shot : {.35f,.7f,.95f,1.15f,1.45f,1.9f,2.4f,2.9f})
                if(StageTime-LocoValue>=Shot && StageTime-LocoValue-DeltaSeconds<Shot)
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Summon_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        if(StageTime>12.f || (LocoValue>=0 && StageTime-LocoValue>3.2f))
        {
            // Then a breath of smoke, close in from the front three-quarter.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-150,-20,36));
            Chuck->SetActorRotation(FRotator(0,150,0)); Chuck->Recenter(); Chuck->SetActorRotation(FRotator::ZeroRotator);
            Chuck->SetOrbitPitch(-5.f);
            TestStage=107; StageTime=0;
        }
    }
    else if(TestStage==107)
    {
        if(StageTime>=.4f && StageTime-DeltaSeconds<.4f) Chuck->Exhale();
        for(const float Shot : {.7f,1.f,1.4f,1.9f,2.6f})
            if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Exhale_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        if(StageTime>3.f)
        {
            // Then the dock worker watching the rat: Chuck walks up to him
            // (camera behind Chuck at rat height), stops, looks up.
            Worker=nullptr;
            for(const TWeakObjectPtr<ADockNPC>& Entry : ADockNPC::All()) if(Entry.IsValid() && Entry->ActorHasTag(TEXT("DockWorkerArt"))) Worker=Entry;
            Chuck->ResetToDock();
            if(Worker.IsValid())
            {
                const FVector Front=Worker->GetActorForwardVector();
                Chuck->SetActorLocation(Worker->GetActorLocation()+Front*320.f+FVector(-60.f,0,0)-FVector(0,0,Worker->GetActorLocation().Z-36.f));
                Chuck->SetActorRotation((Worker->GetActorLocation()-Chuck->GetActorLocation()).GetSafeNormal2D().Rotation());
                Chuck->Recenter(); Chuck->SetOrbitPitch(-5.f);
            }
            TestStage=110; StageTime=0;
        }
    }
    else if(TestStage==110)
    {
        if(Worker.IsValid() && StageTime<1.6f) Chuck->AddMovementInput((Worker->GetActorLocation()-Chuck->GetActorLocation()).GetSafeNormal2D(),1);
        for(const float Shot : {.3f,1.8f,2.6f})
            if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Worker_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        if(StageTime>3.f) { TestStage=111; StageTime=0; }
    }
    else if(TestStage==111 && StageTime>.5f)
    {
        // The sewer's end: walk into the water slide's mouth.
        Chuck->ResetToDock();
        Chuck->SetActorLocation(DockSewerSlideApproach(),false,nullptr,ETeleportType::TeleportPhysics);
        Chuck->SetActorRotation(DockSewerSlideInward().Rotation()); Chuck->Recenter();
        SlidesBefore=Chuck->GetSlides(); PullUpsBefore=Chuck->GetPullUps();
        UE_LOG(LogTemp,Display,TEXT("CHUCK_SLIDE_APPROACH at=%s mouth=%s actor=%s"),*DockSewerSlideApproach().ToString(),*DockSewerSlidePoint(0).ToString(),*Chuck->GetActorLocation().ToString());
        TestStage=112; StageTime=0;
    }
    else if(TestStage==112)
    {
        if(!Chuck->IsAstral() && Chuck->GetSlides()==SlidesBefore) Chuck->AddMovementInput(DockSewerSlideInward(),1);
        if(FMath::Fmod(StageTime,.5f)<DeltaSeconds) UE_LOG(LogTemp,Display,TEXT("CHUCK_SLIDE_TRACK t=%.2f p=%s astral=%s"),StageTime,*Chuck->GetActorLocation().ToString(),Chuck->GetAstralName());
        for(const float Shot : {.6f,1.6f,2.f,2.7f,2.9f,3.1f,3.3f,4.4f,5.4f})
            if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Slide_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        if(StageTime>7.f)
        {
            const FVector P=Chuck->GetActorLocation();
            const bool bOnPier=Chuck->GetCharacterMovement()->IsMovingOnGround() && P.X>1500 && P.X<2330 && FMath::Abs(P.Y-3080)<150 && FMath::Abs(P.Z-34.65f)<6;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SLIDE_MEASURE slides=%d pullups=%d exited=%d on_pier=%d astral=%d p=%s"),Chuck->GetSlides()-SlidesBefore,
                Chuck->GetPullUps()-PullUpsBefore,HasExitedDockSewer(),bOnPier,Chuck->IsAstral(),*P.ToString());
            Check(Chuck->GetSlides()==SlidesBefore+1 && Chuck->GetPullUps()>PullUpsBefore && HasExitedDockSewer() && bOnPier && !Chuck->IsAstral(),
                TEXT("the sewer's end: the stream drops into a water slide that brings Chuck out at the end of the pier, where he climbs out"));
            Check(CheckDockReturn(GetWorld(),true),TEXT("after the sewer slide, evening persists with a closed hatch and open tavern"));
            if(bSlideOnly)
            {
                UE_LOG(LogTemp,Display,TEXT("CHUCK_TEST_COMPLETE failures=%d"),TestFailures);
                bSmokeTest=false; FPlatformMisc::RequestExitWithStatus(false,TestFailures ? 1 : 0); return;
            }
            TestStage=113; StageTime=0;
        }
    }
    else if(TestStage==113 && StageTime>.3f)
    {
        {
            // Five zombies: one in the tunnel before the chamber, three in it, one by the end chute; none at the break.
            const int32 Count=DockSewerSamples(),Zombies=GetSewerZombieCount();
            int32 Before=0,InChamber=0,AtEnd=0,AtBreak=0,Standing=0;
            for(int32 I=0;I<Zombies;++I)
            {
                const int32 S=GetSewerZombieSample(I);
                Before+=S<Count/2-24;InChamber+=DockSewerIsChamber(S);AtEnd+=S>=Count-15;
                AtBreak+=FMath::Abs(S-DockSewerWallRiftStart())<12;
                if(const ADockNPC* Z=GetSewerZombie(I)) Standing+=Z->GetActorLocation().Z>-900.f && Z->GetActorLocation().Z<-700.f;
            }
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SEWER_ZOMBIES count=%d before=%d chamber=%d end=%d at_break=%d standing=%d"),Zombies,Before,InChamber,AtEnd,AtBreak,Standing);
            Check(Zombies==5 && Before==1 && InChamber==3 && AtEnd==1 && AtBreak==0 && Standing==5 && DockSewerWallRiftStart()>Count/2+24,
                TEXT("five sewer zombies: one before the wide chamber, three in it, one by the end chute, none at the post-chamber break"));
            // The Astral openings take only Chuck: an NPC-only floor spans them,
            // seen by pawn movement and the zombie's WorldStatic step queries,
            // ignored by Chuck's capsule and every Visibility probe.
            UPrimitiveComponent* Floor=DockSewerAstralFloor();
            const int32 M=DockSewerWallRiftStart()+1;const FVector P=DockSewerPoint(M);
            FHitResult Hit;FCollisionQueryParams Query;Query.AddIgnoredActor(Chuck);
            const bool bPawnFloor=Floor && GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,30),P-FVector(0,0,60),ECC_Pawn,Query) && Hit.GetComponent()==Floor;
            const bool bZombieFloor=Floor && GetWorld()->LineTraceSingleByObjectType(Hit,P+FVector(0,0,30),P-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic),Query) && Hit.GetComponent()==Floor;
            const bool bSeeThrough=!GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,30),P-FVector(0,0,160),ECC_Visibility,Query);
            const bool bChuckIgnores=Floor && Chuck->GetCapsuleComponent()->GetMoveIgnoreComponents().Contains(Floor);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_ASTRAL_NPC_FLOOR pawn=%d zombie=%d visibility_open=%d chuck_ignores=%d"),bPawnFloor,bZombieFloor,bSeeThrough,bChuckIgnores);
            Check(bPawnFloor && bZombieFloor && bSeeThrough && bChuckIgnores,
                TEXT("Astral openings hold NPCs (pawn and zombie floor) while Chuck's capsule and probes pass through"));
        }
        if(APlayerController* PC=GetWorld()->GetFirstPlayerController()) { Chuck->DisableInput(PC);PC->SetViewTarget(Chuck); }
        Chuck->ResetToDock();
        const int32 S=DockSewerWallRiftStart()-2;
        Chuck->SetActorLocation(DockSewerPoint(S)+FVector(0,0,34.65f),false,nullptr,ETeleportType::TeleportPhysics);
        SideFacing=(DockSewerPoint(S+2)-DockSewerPoint(S)).GetSafeNormal2D().Rotation();
        Chuck->SetActorRotation(SideFacing);Chuck->Recenter();Chuck->SetRunHeld(true);
        FallsBefore=Chuck->GetFallDeaths();RespawnsBefore=Chuck->GetRespawns();
        SideRunsBefore=Chuck->GetWallSideRuns();SideJumpAt=-1;
        TestStage=114;StageTime=0;
    }
    else if(TestStage==114)
    {
        // A normal running jump down the middle cannot clear the break.
        if(Chuck->GetFallDeaths()==FallsBefore)
        {
            Chuck->SetTestStick(FVector2D(0,1));Chuck->AddMovementInput(SideFacing.Vector(),1);
            if(SideJumpAt<0 && FVector::Dist2D(Chuck->GetActorLocation(),DockSewerPoint(DockSewerWallRiftStart()))<38)
            {Chuck->JumpPressed();SideJumpAt=StageTime;}
        }
        if((Chuck->GetRespawns()>RespawnsBefore && Chuck->GetCharacterMovement()->IsMovingOnGround()) || StageTime>12)
        {
            Check(Chuck->GetFallDeaths()>FallsBefore && Chuck->GetRespawns()>RespawnsBefore
                && Chuck->GetWallSideRuns()==SideRunsBefore && FVector::Dist2D(Chuck->GetActorLocation(),DockSewerCheckpointLocation())<100
                && DockSewerCheckpointSample()>DockSewerSamples()/2+12 && DockSewerCheckpointSample()<DockSewerWallRiftStart()-5,
                TEXT("a plain running jump cannot clear the full-width rupture and the fall respawns at the checkpoint just before it"));
            Chuck->SetTestStick(FVector2D::ZeroVector);Chuck->GetCharacterMovement()->StopMovementImmediately();
            SideSub=0;TestStage=bZombieOnly ? 115 : 116;StageTime=0;
        }
    }
    else if(TestStage==116 && StageTime>.3f)
    {
        // The side wall run: in a narrow stretch of sewer tunnel, between two
        // gaps, 30 cm off its right-hand wall, facing along it.
        // Sub 3 (user 2026-10-04): from the far side of the tunnel, angled onto the wall.
        const int32 S=DockSewerWallRiftStart()-(SideSub==3?7:3);
        const FVector Centre=DockSewerPoint(S)+FVector(0,0,34.65f), Side=DockSewerSide(S)*(SideSub==1?-1.f:1.f);
        FHitResult Wall; FCollisionQueryParams Query(SCENE_QUERY_STAT(SideTest),false,Chuck);
        const float D=GetWorld()->LineTraceSingleByChannel(Wall,Centre+FVector(0,0,5),Centre+FVector(0,0,5)+Side*400.f,ECC_Visibility,Query) ? static_cast<float>(Wall.Distance) : 150.f;
        SideStart=SideSub==3 ? Centre-Side*30.f : Centre+Side*(D-30.f);
        SideAngle=0;
        SideFacing=(DockSewerPoint(S+2)-DockSewerPoint(S)).GetSafeNormal2D().Rotation();
        if(APlayerController* SidePC=GetWorld()->GetFirstPlayerController()) Chuck->DisableInput(SidePC);   // the test stick, not live axes (run on its own)
        Chuck->ResetToDock();
        Chuck->SetActorLocation(SideStart,false,nullptr,ETeleportType::TeleportPhysics); Chuck->SetActorRotation(SideFacing); Chuck->Recenter();
        Chuck->SetRunHeld(SideSub!=2);
        FallsBefore=Chuck->GetFallDeaths();RespawnsBefore=Chuck->GetRespawns();
        SideRunsBefore=Chuck->GetWallSideRuns(); SideClimbsBefore=Chuck->GetWallRuns(); SideJumpAt=-1;
        UE_LOG(LogTemp,Display,TEXT("CHUCK_WALLSIDE_SETUP sub=%d wall_cm=%.0f start=%s"),SideSub,D,*SideStart.ToString());
        // Watched from across the tunnel for the record (the follow camera is pressed to the wall).
        if(APlayerController* SidePC=GetWorld()->GetFirstPlayerController())
        {
            if(SideSub!=2)
            {
                auto* Watch=GetWorld()->SpawnActor<ACameraActor>();
                const FVector Mid=SideStart+SideFacing.Vector()*150.f;
                const FVector Eye=Centre-Side*(D*.6f)+SideFacing.Vector()*30.f+FVector(0,0,60.f);
                Watch->SetActorLocationAndRotation(Eye,(Mid+FVector(0,0,10.f)-Eye).Rotation());
                Watch->GetCameraComponent()->SetFieldOfView(80.f);
                SidePC->SetViewTarget(Watch);
            }
            else SidePC->SetViewTarget(Chuck);
        }
        TestStage=117; StageTime=0;
    }
    else if(TestStage==117)
    {
        Chuck->SetTestStick(FVector2D(0,1));
        const float Speed=static_cast<float>(Chuck->GetVelocity().Size2D());
        const float ToBreak=SideSub==3 ? 65.f*(DockSewerWallRiftStart()-DockSewerNearestSample(Chuck->GetActorLocation()))
            : static_cast<float>(FVector::DotProduct(DockSewerPoint(DockSewerWallRiftStart())-Chuck->GetActorLocation(),SideFacing.Vector()));
        FVector Heading=SideFacing.Vector();
        float WallGap=1e3f;
        if(SideSub==3)
        {
            // Run along the far side, then veer 40 degrees onto the right-hand wall and jump as he nears it.
            // The tunnel bends here: use the route's local direction and side.
            const int32 Here=FMath::Clamp(DockSewerNearestSample(Chuck->GetActorLocation()),1,DockSewerSamples()-3);
            const FVector Side=DockSewerSide(Here),Local=(DockSewerPoint(Here+1)-DockSewerPoint(Here-1)).GetSafeNormal2D();
            Heading=Local;
            if(ToBreak<190.f) Heading=(Local*FMath::Cos(FMath::DegreesToRadians(40.f))+Side*FMath::Sin(FMath::DegreesToRadians(40.f))).GetSafeNormal2D();
            FHitResult Wall; FCollisionQueryParams Query(SCENE_QUERY_STAT(SideAngleTest),false,Chuck);
            if(GetWorld()->LineTraceSingleByChannel(Wall,Chuck->GetActorLocation(),Chuck->GetActorLocation()+Side*300.f,ECC_Visibility,Query))
            {
                WallGap=static_cast<float>(Wall.Distance);
                if(SideJumpAt<0 && FMath::Fmod(StageTime,.25f)<DeltaSeconds) UE_LOG(LogTemp,Display,TEXT("CHUCK_WALLSIDE_APPROACH t=%.2f to_break=%.0f wall_gap=%.0f speed=%.0f angle=%.0f"),StageTime,ToBreak,WallGap,Speed,SideAngle);
                if(SideJumpAt<0) SideAngle=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(static_cast<float>(FVector::DotProduct(Chuck->GetVelocity().GetSafeNormal2D(),-FVector(Wall.ImpactNormal.X,Wall.ImpactNormal.Y,0).GetSafeNormal())),-1.f,1.f)));
            }
        }
        if(!Chuck->IsWallSideRunning()) Chuck->AddMovementInput(Heading,1);   // as Forward() does: not while he's on the wall
        if(SideJumpAt<0 && ((SideSub<2 && Speed>200.f && ToBreak<30.f) || (SideSub==2 && StageTime>.6f) || (SideSub==3 && ToBreak<190.f && WallGap<62.f) || StageTime>4.f)) { Chuck->JumpPressed(); SideJumpAt=StageTime; }
        if(SideSub!=2 && SideJumpAt>=0)
            for(const float Shot : {.1f,.3f,.5f,.7f,.9f})
                if(StageTime>=SideJumpAt+Shot && StageTime-DeltaSeconds<SideJumpAt+Shot)
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/WallSide_%d_%03d.png"),SideSub,FMath::RoundToInt(Shot*100)),true,false);
        if(SideJumpAt>=0 && FMath::Fmod(StageTime,.25f)<DeltaSeconds) UE_LOG(LogTemp,Display,TEXT("CHUCK_WALLSIDE_TRACK sub=%d t=%.2f gait=%s speed=%.0f vz=%.0f p=%s"),SideSub,StageTime-SideJumpAt,Chuck->GetGaitName(),Chuck->GetVelocity().Size2D(),Chuck->GetVelocity().Z,*Chuck->GetActorLocation().ToString());
        if(SideJumpAt>=0 && StageTime>SideJumpAt+2.f)
        {
            if(SideSub==3)
            {
                const bool bRan=Chuck->GetWallSideRuns()==SideRunsBefore+1 && Chuck->GetWallRuns()==SideClimbsBefore;
                const FVector Beyond=DockSewerPoint(DockSewerWallRiftEnd()+1);
                const FVector Along=(Beyond-DockSewerPoint(DockSewerWallRiftEnd())).GetSafeNormal2D();
                const bool bBeyond=IsWithinDockSewer(Chuck->GetActorLocation()) && Chuck->GetCharacterMovement()->IsMovingOnGround()
                    && Chuck->GetActorLocation().Z<-800.f && FVector::DotProduct(Chuck->GetActorLocation()-Beyond,Along)>-20.f;
                UE_LOG(LogTemp,Display,TEXT("CHUCK_WALLRIFT_ANGLED ran=%d angle_deg=%.0f air_catches=%d travel_cm=%.0f landed_beyond=%d deaths=%d"),
                    bRan,SideAngle,Chuck->GetWallSideAirCatches(),Chuck->GetWallSideTravel(),bBeyond,Chuck->GetFallDeaths()-FallsBefore);
                Check(bRan && SideAngle>=25.f && bBeyond && Chuck->GetFallDeaths()==FallsBefore,
                    TEXT("a running jump angled onto the wall (not parallel) is still a side wall run and clears the Astral break"));
                SideSub=0;TestStage=bWallSideOnly ? 115 : 118;StageTime=0;
            }
            else if(SideSub<2)
            {
                bSideRan=Chuck->GetWallSideRuns()==SideRunsBefore+1 && Chuck->GetWallRuns()==SideClimbsBefore;
                SideTravel=Chuck->GetWallSideTravel();SideRise=Chuck->GetWallSideRise();
                const FVector Beyond=DockSewerPoint(DockSewerWallRiftEnd()+1);
                const FVector Along=(Beyond-DockSewerPoint(DockSewerWallRiftEnd())).GetSafeNormal2D();
                bSideInSewer=IsWithinDockSewer(Chuck->GetActorLocation()) && Chuck->GetCharacterMovement()->IsMovingOnGround()
                    && Chuck->GetActorLocation().Z<-800.f && FVector::DotProduct(Chuck->GetActorLocation()-Beyond,Along)>-20.f;
                UE_LOG(LogTemp,Display,TEXT("CHUCK_WALLRIFT_CROSS side=%d ran=%d travel_cm=%.0f rise_cm=%.0f landed_beyond=%d deaths=%d"),
                    SideSub,bSideRan,SideTravel,SideRise,bSideInSewer,Chuck->GetFallDeaths()-FallsBefore);
                Check(bSideRan && SideTravel>150.f && SideRise>30.f && bSideInSewer && Chuck->GetFallDeaths()==FallsBefore,
                    SideSub==0 ? TEXT("the right-side wall run clears the full-width Astral break and lands beyond it")
                               : TEXT("the left-side wall run clears the full-width Astral break and lands beyond it"));
                ++SideSub;TestStage=116;StageTime=0;
            }
            else
            {
                SideRunsAtWalk=Chuck->GetWallSideRuns()-SideRunsBefore;
                Check(SideRunsAtWalk==0,TEXT("a walking jump beside the cave wall remains an ordinary jump"));
                SideSub=3;TestStage=116;StageTime=0;
            }
        }
    }
    else if(TestStage==118 && StageTime>.3f)
    {
        // The pantry ladder: from the cellar floor in front of it, push toward it.
        if(APlayerController* LPC=GetWorld()->GetFirstPlayerController()) { Chuck->DisableInput(LPC); LPC->SetViewTarget(Chuck); }
        Chuck->ResetToDock();
        Chuck->SetActorLocation(FVector(73.5f,915,-320+34.65f),false,nullptr,ETeleportType::TeleportPhysics);
        Chuck->SetActorRotation(FRotator::ZeroRotator); Chuck->Recenter();
        LadderMountsBefore=Chuck->GetLadderMounts(); LadderPullUpsBefore=Chuck->GetPullUps();
        bLadderSeen=bLadderUp=bLadderDown=false; LadderTopZ=-1e6f;
        TestStage=119; StageTime=0;
    }
    else if(TestStage==119)
    {
        // Up the whole ladder and out over the top onto the tavern floor.
        Chuck->SetTestStickWorld(FVector(1,0,0));
        bLadderSeen|=Chuck->IsOnLadder();
        LadderTopZ=FMath::Max(LadderTopZ,static_cast<float>(Chuck->GetActorLocation().Z));
        for(const float Shot : {1.5f,3.f})
            if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Ladder_up_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        const FVector P=Chuck->GetActorLocation();
        if((bLadderSeen && Chuck->GetCharacterMovement()->IsMovingOnGround() && P.Z>20.f) || StageTime>12.f)
        {
            bLadderUp=bLadderSeen && Chuck->GetPullUps()==LadderPullUpsBefore+1 && FMath::Abs(P.Z-34.65f)<4.f && P.X>130.f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_LADDER_UP ok=%d seen=%d pullups=%d p=%s t=%.2f"),bLadderUp,bLadderSeen,Chuck->GetPullUps()-LadderPullUpsBefore,*P.ToString(),StageTime);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Ladder_top.png"),true,false);
            bLadderSeen=false; TestStage=120; StageTime=0;
        }
    }
    else if(TestStage==120 && StageTime>.7f)
    {
        // Then back: walk toward the drop, lower onto the ladder, down it, off at the foot.
        Chuck->SetTestStickWorld(FVector(-1,0,0));
        if(!Chuck->IsOnLadder() && !bLadderSeen && Chuck->GetCharacterMovement()->IsMovingOnGround()) Chuck->AddMovementInput(FVector(-1,0,0),1);
        bLadderSeen|=Chuck->IsOnLadder();
        if(StageTime>=2.2f && StageTime-DeltaSeconds<2.2f)
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Ladder_down.png"),true,false);
        const FVector P=Chuck->GetActorLocation();
        if((bLadderSeen && !Chuck->IsOnLadder() && Chuck->GetCharacterMovement()->IsMovingOnGround() && P.Z<-250.f) || StageTime>14.f)
        {
            bLadderDown=bLadderSeen && Chuck->GetLadderMounts()==LadderMountsBefore+2 && FMath::Abs(P.Z-(-320+34.65f))<4.f && IsWithinDockPantry(P);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_LADDER_DOWN ok=%d mounts=%d p=%s t=%.2f"),bLadderDown,Chuck->GetLadderMounts()-LadderMountsBefore,*P.ToString(),StageTime);
            Check(bLadderUp && bLadderDown,TEXT("Chuck climbs the pantry ladder its whole height without jumping on: up, out over the top onto the tavern floor, and back down from there"));
            TestStage=121; StageTime=0;
        }
    }
    else if(TestStage==121 && StageTime>.3f)
    {
        // A fall into one of its Astral ruptures: an Astral death, back by the ladder.
        Chuck->SetTestStick(FVector2D::ZeroVector);
        Chuck->SetActorLocation(FVector(240,520,-320+40.f),false,nullptr,ETeleportType::TeleportPhysics);
        Chuck->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        FallsBefore=Chuck->GetFallDeaths(); RespawnsBefore=Chuck->GetRespawns();
        TestStage=122; StageTime=0;
    }
    else if(TestStage==122)
    {
        if(StageTime>=.5f && StageTime-DeltaSeconds<.5f) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Pantry_rift_fall.png"),true,false);
        if(FMath::Fmod(StageTime,.25f)<DeltaSeconds && StageTime<3.f)
        {
            FHitResult Under; FCollisionQueryParams Q(SCENE_QUERY_STAT(RiftUnder),false,Chuck);
            const bool bUnder=GetWorld()->LineTraceSingleByChannel(Under,Chuck->GetActorLocation(),Chuck->GetActorLocation()-FVector(0,0,80),ECC_Visibility,Q);
            UE_LOG(LogTemp,Display,TEXT("CHUCK_PANTRY_RIFT_TRACK t=%.2f p=%s mode=%d under=%s/%s at=%s"),StageTime,*Chuck->GetActorLocation().ToString(),int32(Chuck->GetCharacterMovement()->MovementMode),
                bUnder?*GetNameSafe(Under.GetActor()):TEXT("-"),bUnder?*GetNameSafe(Under.GetComponent()):TEXT("-"),*Under.ImpactPoint.ToString());
        }
        if((Chuck->GetRespawns()>RespawnsBefore && !Chuck->IsAstral()) || StageTime>10.f)
        {
            const FVector P=Chuck->GetActorLocation();
            bRiftDeath=Chuck->GetFallDeaths()==FallsBefore+1 && Chuck->GetRespawns()==RespawnsBefore+1 && FVector::Dist(P,DockPantryStartLocation())<20.f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_PANTRY_RIFT_MEASURE ok=%d falls=%d respawns=%d p=%s t=%.2f"),bRiftDeath,Chuck->GetFallDeaths()-FallsBefore,Chuck->GetRespawns()-RespawnsBefore,*P.ToString(),StageTime);
            TestStage=123; StageTime=0;
        }
    }
    else if(TestStage==123 && StageTime>.5f)
    {
        // The cheese: from the edge of the sky, a full running jump straight at it.
        const FVector2D C=DockPantrySkyCentre();
        const FVector Edge(C.X+DockPantrySkyRadius()+130.f,C.Y,-320+34.65f);   // from the open east side
        Chuck->SetActorLocation(Edge,false,nullptr,ETeleportType::TeleportPhysics);
        Chuck->SetActorRotation(FRotator(0,180,0)); Chuck->Recenter();
        Chuck->SetRunHeld(true);
        FallsBefore=Chuck->GetFallDeaths(); RespawnsBefore=Chuck->GetRespawns(); PantryJumpAt=-1; IslandClosest=1e6f; bReachedIsland=false;
        TestStage=124; StageTime=0;
    }
    else if(TestStage==124)
    {
        const FVector2D C=DockPantrySkyCentre();
        const FVector P=Chuck->GetActorLocation();
        if(PantryJumpAt<0) { Chuck->SetTestStick(FVector2D(0,1)); Chuck->AddMovementInput(FVector(-1,0,0),1); }
        // Jump at the last of the floor.
        if(PantryJumpAt<0 && (P.X-C.X<DockPantrySkyRadius()+22.f || StageTime>3.f)) { Chuck->JumpPressed(); PantryJumpAt=StageTime; }
        if(FMath::Fmod(StageTime,.25f)<DeltaSeconds) UE_LOG(LogTemp,Display,TEXT("CHUCK_PANTRY_JUMP_TRACK t=%.2f p=%s gait=%s"),StageTime,*P.ToString(),Chuck->GetGaitName());
        IslandClosest=FMath::Min(IslandClosest,static_cast<float>(FVector2D::Distance(FVector2D(P.X,P.Y),C)));
        bReachedIsland|=Chuck->GetCharacterMovement()->IsMovingOnGround() && FVector2D::Distance(FVector2D(P.X,P.Y),C)<DockPantryIslandRadius()+20.f && P.Z>-320;
        if(PantryJumpAt>=0 && StageTime>=PantryJumpAt+.3f && StageTime-DeltaSeconds<PantryJumpAt+.3f)
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Pantry_cheese_jump.png"),true,false);
        if((PantryJumpAt>=0 && Chuck->GetRespawns()>RespawnsBefore && !Chuck->IsAstral()) || StageTime>12.f)
        {
            Chuck->SetRunHeld(false); Chuck->SetTestStick(FVector2D::ZeroVector);
            const bool bFell=Chuck->GetFallDeaths()==FallsBefore+1 && FVector::Dist(Chuck->GetActorLocation(),DockPantryStartLocation())<20.f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_PANTRY_CHEESE_MEASURE fell=%d reached_island=%d closest_cm=%.0f gap_cm=%.0f"),bFell,bReachedIsland,IslandClosest,DockPantrySkyRadius()-DockPantryIslandRadius());
            Check(bRiftDeath && bFell && !bReachedIsland,TEXT("in the pantry a fall into a rupture or the sky is an Astral death that brings Chuck back by the ladder, and the cheese's island is out of a running jump's reach"));
            Chuck->ResetToDock();
            TestStage=bPantryOnly ? 115 : 125; StageTime=0;
        }
    }
    else if(TestStage==125 && StageTime>.3f)
    {
        // The speed vault, on the open court pier deck (top z 0) with test obstacles:
        // 0 a bench (40 cm, 35 deep) at a run; 1 "crate stairs" (a 40 cm step with a
        // taller one right behind it) at a run; 2 the bench again at a walk.
        for(const TWeakObjectPtr<AActor>& Block : VaultBlocks) if(Block.IsValid()) Block->Destroy();
        VaultBlocks.Reset();
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        const auto Block=[&](FVector At,FVector Size)
        {
            auto* B=GetWorld()->SpawnActor<AStaticMeshActor>(At,FRotator::ZeroRotator);
            B->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
            B->GetStaticMeshComponent()->SetStaticMesh(Cube); B->SetActorScale3D(Size/100.f);
            B->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
            VaultBlocks.Add(B);
        };
        Block(FVector(1817.5f,3080,20),FVector(35,120,40));
        if(VaultSub==1) Block(FVector(1860,3080,45),FVector(50,120,90));
        if(APlayerController* VPC=GetWorld()->GetFirstPlayerController()) { Chuck->DisableInput(VPC); VPC->SetViewTarget(Chuck); }
        Chuck->ResetToDock();
        Chuck->SetActorLocation(FVector(1540,3080,34.65f),false,nullptr,ETeleportType::TeleportPhysics);
        Chuck->SetActorRotation(FRotator::ZeroRotator); Chuck->Recenter();
        Chuck->SetRunHeld(VaultSub!=2);
        VaultsBefore=Chuck->GetVaults(); VaultJumpAt=-1; VaultMaxZ=0;
        TestStage=126; StageTime=0;
    }
    else if(TestStage==126)
    {
        const FVector P=Chuck->GetActorLocation();
        Chuck->SetTestStickWorld(FVector(1,0,0));
        if(!Chuck->IsVaulting() && Chuck->GetCharacterMovement()->IsMovingOnGround()) Chuck->AddMovementInput(FVector(1,0,0),1);
        if(VaultJumpAt<0 && (P.X>1800.f-15.f-60.f || StageTime>4.f)) { Chuck->JumpPressed(); VaultJumpAt=StageTime; }
        VaultMaxZ=FMath::Max(VaultMaxZ,static_cast<float>(P.Z));
        if(VaultSub==0 && VaultJumpAt>=0)
            for(const float Shot : {.1f,.28f,.46f})
                if(StageTime>=VaultJumpAt+Shot && StageTime-DeltaSeconds<VaultJumpAt+Shot)
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Vault_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        if(VaultJumpAt>=0 && StageTime>VaultJumpAt+1.4f)
        {
            const int32 Done=Chuck->GetVaults()-VaultsBefore;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_VAULT_MEASURE sub=%d vaults=%d p=%s gait=%s max_z=%.1f grounded=%d"),VaultSub,Done,*P.ToString(),Chuck->GetGaitName(),VaultMaxZ,Chuck->GetCharacterMovement()->IsMovingOnGround());
            if(VaultSub==0) bVaultBench=Done==1 && P.X>1850.f && Chuck->GetCharacterMovement()->IsMovingOnGround() && FMath::Abs(P.Z-34.65f)<3.f
                && (FCString::Strcmp(Chuck->GetGaitName(),TEXT("Loop"))==0 || FCString::Strcmp(Chuck->GetGaitName(),TEXT("Land"))==0);
            if(VaultSub==1) bVaultStairs=Done==0;
            if(VaultSub==2) bVaultWalk=Done==0;
            if(++VaultSub<3) { TestStage=125; StageTime=0; }
            else
            {
                Check(bVaultBench && bVaultStairs && bVaultWalk,TEXT("a running jump at a bench speed-vaults it and runs on; a low step with a taller one behind it (crate stairs) and a walking jump don't vault"));
                for(const TWeakObjectPtr<AActor>& Block : VaultBlocks) if(Block.IsValid()) Block->Destroy();
                VaultBlocks.Reset(); VaultSub=0;
                Chuck->SetRunHeld(false); Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock();
                CrateIndex=0; CratesVaulted=0; TestStage=127; StageTime=0;
            }
        }
    }
    else if(TestStage==127 && StageTime>.3f)
    {
        // Each of the docks' low crates: a run at it and a jump vaults it.
        const TArray<FVaultCrate>& Crates=GetVaultCrates();
        if(!Crates.IsValidIndex(CrateIndex))
        {
            UE_LOG(LogTemp,Display,TEXT("CHUCK_VAULT_CRATES_MEASURE crates=%d vaulted=%d"),Crates.Num(),CratesVaulted);
            Check(Crates.Num()>=4 && CratesVaulted==Crates.Num(),TEXT("the docks' low crates are the right size to speed-vault, each with room to run at it and land"));
            Chuck->SetRunHeld(false); Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock();
            SprintSub=0; TestStage=129; StageTime=0;
            return;
        }
        const FVaultCrate& C=Crates[CrateIndex];
        Chuck->ResetToDock();
        Chuck->SetActorLocation(C.Centre-C.Run*260.f+FVector(0,0,36.f),false,nullptr,ETeleportType::TeleportPhysics);
        Chuck->SetActorRotation(C.Run.Rotation()); Chuck->Recenter();
        Chuck->SetRunHeld(true);
        VaultsBefore=Chuck->GetVaults(); VaultJumpAt=-1;
        TestStage=128; StageTime=0;
    }
    else if(TestStage==128)
    {
        const FVaultCrate& C=GetVaultCrates()[CrateIndex];
        const FVector P=Chuck->GetActorLocation();
        const float Along=static_cast<float>(FVector::DotProduct(P-C.Centre,C.Run));
        Chuck->SetTestStickWorld(C.Run);
        if(!Chuck->IsVaulting() && Chuck->GetCharacterMovement()->IsMovingOnGround()) Chuck->AddMovementInput(C.Run,1);
        if(VaultJumpAt<0 && (Along>-20.f-15.f-60.f || StageTime>4.f)) { Chuck->JumpPressed(); VaultJumpAt=StageTime; }
        if(CrateIndex==0 && VaultJumpAt>=0 && StageTime>=VaultJumpAt+.25f && StageTime-DeltaSeconds<VaultJumpAt+.25f)
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/VaultCrate.png"),true,false);
        if(VaultJumpAt>=0 && StageTime>VaultJumpAt+1.3f)
        {
            const bool bOver=Chuck->GetVaults()==VaultsBefore+1 && Along>40.f && Chuck->GetCharacterMovement()->IsMovingOnGround();
            UE_LOG(LogTemp,Display,TEXT("CHUCK_VAULT_CRATE index=%d over=%d along=%.0f refusal=%d p=%s"),CrateIndex,bOver,Along,Chuck->GetVaultRefusal(),*P.ToString());
            if(bOver) ++CratesVaulted;
            ++CrateIndex; TestStage=127; StageTime=0;
        }
    }
    else if(TestStage==129 && StageTime>.3f)
    {
        // The sprint, down the quay where the run is measured (stage 58); the
        // whole burst (about 10 m) has to fit before the quay ends.
        Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,0,36));
        Chuck->SetActorRotation(FRotator::ZeroRotator); Chuck->Recenter();
        Chuck->SetRunHeld(true); Chuck->SetTestStick(FVector2D(0,1));
        LocoEvaluations=-1; LocoSamples=0; LocoMaxSlip=0;
        bSprintStarted=bSprintRefused=false; SprintStartAt=SprintEndAt=SprintJumpAt=-1; SprintMaxSpeed=SprintMaxWeight=SprintCooldownSeen=0;
        TestStage=130; StageTime=0;
    }
    else if(TestStage==130)
    {
        // Sub 2 lets go of the stick halfway through its sprint (SprintEndAt marks the release).
        const bool bPush=SprintSub!=2 || SprintEndAt<0 || SprintRefillS>=0;
        Chuck->SetTestStick(bPush ? FVector2D(0,1) : FVector2D::ZeroVector);
        if(bPush) Chuck->AddMovementInput(FVector(1,0,0),1);   // held throughout, through the leap too
        if(SprintStartAt<0 && StageTime>=.3f) { bSprintStarted=Chuck->TrySprint(); SprintStartAt=StageTime; }
        const float Speed=Chuck->GetVelocity().Size2D();
        if(Chuck->IsSprinting())
        {
            SprintMaxSpeed=FMath::Max(SprintMaxSpeed,Speed); SprintMaxWeight=FMath::Max(SprintMaxWeight,Chuck->GetSprintWeight());
            if(Chuck->GetSprintWeight()>.98f && StageTime>SprintStartAt+.6f) ProbeLockedPaws(Chuck,DeltaSeconds);
            if(SprintSub==0)
                for(const float Shot : {.7f,.75f,.8f,.85f,.9f})
                    if(StageTime-SprintStartAt>=Shot && StageTime-DeltaSeconds-SprintStartAt<Shot)
                        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Sprint_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        }
        if(SprintSub==0)
        {
            if(SprintStartAt>=0 && SprintEndAt<0 && !Chuck->IsSprinting()) { SprintEndAt=StageTime; bSprintRefused=!Chuck->TrySprint(); SprintCooldownSeen=Chuck->GetSprintCooldownLeft(); }
            if((SprintEndAt>=0 && StageTime>SprintEndAt+.55f) || StageTime>6.f)
            {
                const float Lasted=SprintEndAt-SprintStartAt;
                UE_LOG(LogTemp,Display,TEXT("CHUCK_SPRINT_MEASURE started=%d max_cm_s=%.2f authored_cm_s=%.2f max_weight=%.3f lasted_s=%.3f after_weight=%.3f after_cm_s=%.2f refused=%d cooldown_s=%.2f samples=%d slip_cm_s=%.4f p=%s"),
                    bSprintStarted,SprintMaxSpeed,ChuckClipData::SprintSpeed,SprintMaxWeight,Lasted,Chuck->GetSprintWeight(),Speed,bSprintRefused,SprintCooldownSeen,LocoSamples,LocoMaxSlip,*Chuck->GetActorLocation().ToString());
                Check(bSprintStarted && FMath::Abs(SprintMaxSpeed-ChuckClipData::SprintSpeed)<5.f && SprintMaxWeight>.98f,TEXT("the sprint drops him onto all fours at the authored sprint speed"));
                Check(FMath::Abs(Lasted-AChuckCharacter::SprintDuration)<.1f && Chuck->GetSprintWeight()<.05f && FMath::Abs(Speed-ChuckClipData::RunSpeed)<10.f,TEXT("the sprint is brief, then he is back up running"));
                Check(LocoSamples>=5 && LocoMaxSlip<1.f,TEXT("sprinting hind paws hold in stance"));
                Check(bSprintRefused && FMath::Abs(SprintCooldownSeen-AChuckCharacter::SprintCooldown)<.1f,TEXT("a full sprint empties the stamina: ten seconds to refill, and a press meanwhile does nothing"));
                // Next: a jump out of a fresh sprint (the reset is a rested start).
                SprintSub=1; TestStage=129; StageTime=0;
            }
        }
        else if(SprintSub==1)
        {
            // A jump at the sprint: the long leap on all fours, landing back into the gallop.
            if(SprintJumpAt<0 && SprintStartAt>=0 && StageTime>=SprintStartAt+.7f)
            {
                SprintLeapFrom=Chuck->GetActorLocation(); SprintLeapRise=0; SprintLandAt=-1; bSprintLeapSeen=false; SprintStaminaAtJump=Chuck->GetStamina();
                Chuck->JumpPressed(); SprintJumpAt=StageTime;
            }
            if(SprintJumpAt>=0 && SprintLandAt<0)
            {
                bSprintLeapSeen|=Chuck->IsSprintLeaping();
                SprintLeapRise=FMath::Max(SprintLeapRise,static_cast<float>(Chuck->GetActorLocation().Z-SprintLeapFrom.Z));
                if(StageTime>=SprintJumpAt+.3f && StageTime-DeltaSeconds<SprintJumpAt+.3f)
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/SprintLeap.png"),true,false);
                if(bSprintLeapSeen && !Chuck->IsSprintLeaping() && Chuck->GetCharacterMovement()->IsMovingOnGround())
                { SprintLandAt=StageTime; SprintLeapDistance=FVector::Dist2D(Chuck->GetActorLocation(),SprintLeapFrom); }
            }
            if(SprintLandAt>=0 && StageTime>=SprintLandAt+.15f && StageTime-DeltaSeconds<SprintLandAt+.15f)
            {
                // The running jump for comparison: 190 cm/s up at 225 cm/s (gravity 0.8 g).
                const float RunLeap=ChuckClipData::RunSpeed*2.f*ChuckClipData::RunJumpVerticalSpeed/(980.f*.8f);
                UE_LOG(LogTemp,Display,TEXT("CHUCK_SPRINT_LEAP_MEASURE leaps=%d distance_cm=%.1f run_jump_cm=%.1f ratio=%.2f rise_cm=%.1f air_s=%.3f gait=%s sprinting=%d weight=%.3f cm_s=%.1f"),
                    Chuck->GetSprintLeaps(),SprintLeapDistance,RunLeap,SprintLeapDistance/RunLeap,SprintLeapRise,SprintLandAt-SprintJumpAt,Chuck->GetGaitName(),Chuck->IsSprinting(),Chuck->GetSprintWeight(),Chuck->GetVelocity().Size2D());
                Check(Chuck->GetSprintLeaps()==1 && SprintLeapDistance>2.2f*RunLeap && SprintLeapDistance<330.f && SprintLeapRise>30.f && SprintLeapRise<50.f,
                    TEXT("a jump at a sprint is a long leap, about two and a half times the running jump"));
                Check(FCString::Strcmp(Chuck->GetGaitName(),TEXT("Loop"))==0 && Chuck->IsSprinting() && Chuck->GetSprintWeight()>.9f,TEXT("the sprint leap lands back into the gallop"));
                // Stamina on landing, less the 0.15 s of gallop since: the leap itself is free.
                const float LeapCost=SprintStaminaAtJump-(Chuck->GetStamina()+.15f/AChuckCharacter::SprintDuration);
                UE_LOG(LogTemp,Display,TEXT("CHUCK_SPRINT_LEAP_STAMINA at_jump=%.3f now=%.3f leap_cost=%.3f"),SprintStaminaAtJump,Chuck->GetStamina(),LeapCost);
                Check(FMath::Abs(LeapCost)<.03f,TEXT("the sprint leap costs no stamina"));
            }
            if(((SprintLandAt>=0 && StageTime>SprintLandAt+.3f) || (SprintJumpAt>=0 && StageTime>SprintJumpAt+2.f)) && SprintJumpAt>=0)
            {
                if(SprintLandAt<0) { UE_LOG(LogTemp,Display,TEXT("CHUCK_SPRINT_LEAP_MEASURE no landing seen=%d"),bSprintLeapSeen); Check(false,TEXT("a jump at a sprint is a long leap, about two and a half times the running jump")); Check(false,TEXT("the sprint leap lands back into the gallop")); }
                // Next: a sprint cut short (the reset is a rested start).
                SprintSub=2; SprintStaminaLeft=SprintRefillS=SprintRefillFrom=-1; bSprintRestart=false; TestStage=129; StageTime=0;
            }
        }
        else if(SprintSub==2)
        {
            // Half the sprint, then let go: half the stamina is left, it refills
            // in half the time, and only once it's full can he sprint again.
            if(SprintEndAt<0 && SprintStartAt>=0 && StageTime>=SprintStartAt+AChuckCharacter::SprintDuration*.5f) SprintEndAt=StageTime;
            if(SprintEndAt>=0 && SprintStaminaLeft<0 && !Chuck->IsSprinting())
            {
                SprintStaminaLeft=Chuck->GetStamina(); SprintRefillFrom=StageTime;
                Chuck->SetTestStick(FVector2D(0,1)); bSprintRefused=!Chuck->TrySprint(); Chuck->SetTestStick(FVector2D::ZeroVector);
            }
            if(SprintStaminaLeft>=0 && SprintRefillS<0 && Chuck->GetStamina()>=1.f) { SprintRefillS=StageTime-SprintRefillFrom; SprintJumpAt=StageTime; }
            // The HUD ring: part full while refilling, then its shine on coming back to full.
            if(SprintRefillFrom>=0 && StageTime>=SprintRefillFrom+1.f && StageTime-DeltaSeconds<SprintRefillFrom+1.f)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Stamina_Refilling.png"),true,false);
            if(SprintRefillS>=0 && StageTime>=SprintJumpAt+.4f && StageTime-DeltaSeconds<SprintJumpAt+.4f)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Stamina_FullShine.png"),true,false);
            if(SprintRefillS>=0 && !bSprintRestart && StageTime>=SprintJumpAt+.45f) bSprintRestart=Chuck->TrySprint();
            if((SprintRefillS>=0 && StageTime>=SprintJumpAt+.7f) || StageTime>12.f)
            {
                UE_LOG(LogTemp,Display,TEXT("CHUCK_STAMINA_MEASURE left=%.3f expected=%.3f refused=%d refill_s=%.2f expected_s=%.2f restart=%d"),SprintStaminaLeft,.5f,bSprintRefused,SprintRefillS,AChuckCharacter::SprintCooldown*.5f,bSprintRestart);
                Check(FMath::Abs(SprintStaminaLeft-.5f)<.04f && bSprintRefused,TEXT("a sprint cut short keeps its stamina: half used leaves half, and no sprint until it's full"));
                Check(FMath::Abs(SprintRefillS-AChuckCharacter::SprintCooldown*(1.f-SprintStaminaLeft))<.15f && bSprintRestart,TEXT("half the stamina refills in half the time, then he can sprint again"));
                // Next: a jump straight out of a fresh sprint, before any run-up.
                SprintSub=3; SprintJumpAt=-1; TestStage=129; StageTime=0;
            }
        }
        else
        {
            // Sprinting, then a jump at once (well under a metre of run-up):
            // the ordinary running jump, and the sprint ends keeping its stamina.
            if(SprintJumpAt<0 && SprintStartAt>=0 && Chuck->IsSprinting() && StageTime>=SprintStartAt+.15f)
            {
                SprintLeapsBefore=Chuck->GetSprintLeaps(); const float Runup=Chuck->GetSprintRunup();
                Chuck->JumpPressed(); SprintJumpAt=StageTime; SprintStaminaAtJump=Chuck->GetStamina();
                UE_LOG(LogTemp,Display,TEXT("CHUCK_SPRINT_SHORT_JUMP runup_cm=%.0f needed_cm=%.0f"),Runup,AChuckCharacter::SprintLeapRunup);
            }
            if(SprintJumpAt>=0 && StageTime>=SprintJumpAt+.1f && StageTime-DeltaSeconds<SprintJumpAt+.1f)
            {
                const bool bOrdinary=Chuck->GetSprintLeaps()==SprintLeapsBefore && Chuck->IsRunJumping() && !Chuck->IsSprinting() && Chuck->GetVelocity().Size2D()<=ChuckClipData::RunSpeed*1.05f;   // (air control adds a little)
                UE_LOG(LogTemp,Display,TEXT("CHUCK_SPRINT_SHORT_JUMP_MEASURE ordinary=%d leaps=%d run_jump=%d sprinting=%d cm_s=%.1f stamina=%.3f at_jump=%.3f"),bOrdinary,Chuck->GetSprintLeaps()-static_cast<int32>(SprintLeapsBefore),Chuck->IsRunJumping(),Chuck->IsSprinting(),Chuck->GetVelocity().Size2D(),Chuck->GetStamina(),SprintStaminaAtJump);
                Check(bOrdinary && Chuck->GetStamina()>=SprintStaminaAtJump-.01f && Chuck->GetStamina()<1.f,TEXT("a sprint jump without a run-up is the ordinary running jump; the sprint ends keeping its stamina"));
            }
            if(SprintJumpAt>=0 && StageTime>=SprintJumpAt+1.2f)
            {
                Chuck->SetRunHeld(false); Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock();
                SprintSub=0; RoofSub=0; TestStage=bSprintOnly ? 115 : 131; StageTime=0;
            }
        }
    }
    else if(TestStage==131 && StageTime>.3f)
    {
        // The workshop roofs: Bonded Stores (top 235, south edge y -900) and
        // the Chandler's (top 185, north edge y -1060), 1.4 m apart past the eaves.
        // 0: sprint leap down onto the Chandler's; 1: back up, too high to land on,
        // so over the edge; 2: falling past a house's open gable end (never into
        // its roof space); 3: catching a pitched house eave and pulling up onto the slope.
        if(APlayerController* RPC=GetWorld()->GetFirstPlayerController()) { Chuck->DisableInput(RPC); RPC->SetViewTarget(Chuck); }   // the test stick, not the keyboard
        // The rats roaming the workshop roofs would get in the way of measuring the leaps.
        for(TActorIterator<AEnemyRat> Rat(GetWorld()); Rat; ++Rat) Rat->SetActorEnableCollision(false);
        Chuck->ResetToDock();
        Chuck->SetRunHeld(RoofSub<2);
        RoofJumpAt=-1; RoofMaxZ=-1e6f; bRoofFlag=bRoofAttic=false;
        RoofPullUpsBefore=Chuck->GetPullUps(); RoofScramblesBefore=Chuck->GetLedgeScrambles(); RoofHangsBefore=Chuck->GetHangs();
        const FVector Starts[]={FVector(-300,-690,235+34),FVector(-300,-1225,185+34),FVector(-780,515,480),FVector(-575,720,480)};
        const float Yaws[]={-90.f,90.f,90.f,180.f};
        Chuck->SetActorLocation(Starts[RoofSub],false,nullptr,ETeleportType::TeleportPhysics);
        Chuck->SetActorRotation(FRotator(0,Yaws[RoofSub],0)); Chuck->Recenter();
        TestStage=132; StageTime=0;
    }
    else if(TestStage==132)
    {
        const FVector P=Chuck->GetActorLocation();
        const FVector Dirs[]={FVector(0,-1,0),FVector(0,1,0),FVector(0,1,0),FVector(-1,0,0)};
        const FVector Dir=Dirs[RoofSub];
        Chuck->SetTestStickWorld(Dir);
        Chuck->AddMovementInput(Dir,1);
        RoofMaxZ=FMath::Max(RoofMaxZ,static_cast<float>(P.Z));
        // The house at (-780,720): footprint x -950..-610, y 550..890, top 500 with the pitched roof above.
        if(P.X>-950 && P.X<-610 && P.Y>550 && P.Y<890 && P.Z>500 && P.Z<620)
        {
            const float Roof=500+(170-FMath::Abs(P.X+780))*.57735f;   // the slope's top surface (less its thickness)
            if(P.Z<Roof) bRoofAttic=true;
        }
        const bool bGround=Chuck->GetCharacterMovement()->IsMovingOnGround() && FCString::Strcmp(Chuck->GetGaitName(),TEXT("Climb"))!=0;
        if(RoofSub<2)
        {
            if(StageTime>=.25f && StageTime-DeltaSeconds<.25f) Chuck->TrySprint();
            const float EdgeY=RoofSub==0 ? -885.f : -1075.f;
            if(RoofJumpAt<0 && StageTime>.3f && (RoofSub==0 ? P.Y<=EdgeY : P.Y>=EdgeY)) { UE_LOG(LogTemp,Display,TEXT("CHUCK_ROOF_JUMP sub=%d p=%s gait=%s sprinting=%d"),RoofSub,*P.ToString(),Chuck->GetGaitName(),Chuck->IsSprinting()); Chuck->JumpPressed(); RoofJumpAt=StageTime; }
            if(RoofJumpAt>=0 && StageTime>RoofJumpAt+.4f && bGround && !bRoofFlag)
            {
                bRoofFlag=true;
                const bool bOn=RoofSub==0 ? (P.Y<-1060 && P.Y>-1400 && FMath::Abs(P.Z-(185+32.5f))<4.f) : (P.Y>-900 && P.Y<-680 && FMath::Abs(P.Z-(235+32.5f))<4.f);   // (2026-12-09: -1400, the roof runs on; he can run past -1240 before he is measured on it)
                UE_LOG(LogTemp,Display,TEXT("CHUCK_ROOF_MEASURE sub=%d on=%d p=%s leaps=%d scrambles=%d pullups=%d hangs=%d after_s=%.2f"),RoofSub,bOn,*P.ToString(),Chuck->GetSprintLeaps(),Chuck->GetLedgeScrambles()-RoofScramblesBefore,Chuck->GetPullUps()-RoofPullUpsBefore,Chuck->GetHangs()-RoofHangsBefore,StageTime-RoofJumpAt);
                if(RoofSub==0) bRoofDown=bOn; else bRoofUp=bOn;   // (lane x -300: where the two roofs overlap)
                if(RoofSub==0 && bOn) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/RoofLeap.png"),true,false);
            }
        }
        const bool bDone=RoofSub<2 ? (bRoofFlag && StageTime>RoofJumpAt+1.2f) || StageTime>5.f : StageTime>3.f;
        if(bDone)
        {
            if(RoofSub==2)
            {
                bRoofGable=!bRoofAttic;
                UE_LOG(LogTemp,Display,TEXT("CHUCK_ROOF_MEASURE sub=2 attic=%d hangs=%d pullups=%d max_z=%.1f p=%s"),bRoofAttic,Chuck->GetHangs()-RoofHangsBefore,Chuck->GetPullUps()-RoofPullUpsBefore,RoofMaxZ,*P.ToString());
            }
            if(RoofSub==3)
            {
                const bool bOnSlope=bGround && P.X>-780 && P.X<-610 && P.Y>550 && P.Y<890 && P.Z>500+32.f;
                bRoofEave=bOnSlope && !bRoofAttic && Chuck->GetPullUps()>RoofPullUpsBefore;
                UE_LOG(LogTemp,Display,TEXT("CHUCK_ROOF_MEASURE sub=3 on_slope=%d attic=%d hangs=%d pullups=%d p=%s gait=%s"),bOnSlope,bRoofAttic,Chuck->GetHangs()-RoofHangsBefore,Chuck->GetPullUps()-RoofPullUpsBefore,*P.ToString(),Chuck->GetGaitName());
            }
            if(++RoofSub<4) { TestStage=131; StageTime=0; }
            else
            {
                Check(bRoofDown,TEXT("a sprint leap clears the gap between workshop roofs, down onto the next"));
                Check(bRoofUp,TEXT("leaping back up a roof's height, he gets over its edge onto it"));
                Check(bRoofGable,TEXT("a house's gable end never lets him into the roof space"));
                Check(bRoofEave,TEXT("a pitched roof's eave can be caught and pulled up onto"));
                for(TActorIterator<AEnemyRat> Rat(GetWorld()); Rat; ++Rat) Rat->SetActorEnableCollision(true);
                Chuck->SetRunHeld(false); Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock();
                RoofSub=0; TestStage=bRoofOnly ? 115 : 133; CheeseSub=0; StageTime=0;
            }
        }
    }
    else if(TestStage==133 && StageTime>.3f)
    {
        // The cheese (user 2026-10-08): "if the player somehow makes it to the
        // cheese in the pantry there should be no way to make it back without
        // falling into the sky opening". Sub 0: a sprint leap from the cellar
        // floor reaches it. 1-8: sprint and jump across the crate top (axes and
        // diagonals, from its far side); 9-16: sprint and jump along the island
        // floor beside the crate; 17-20: a long side jump off the crate's edge.
        // Every one of 1-20 must end in the sky.
        if(CheeseSub==0)
        {
            if(APlayerController* CPC=GetWorld()->GetFirstPlayerController()) { Chuck->DisableInput(CPC); CPC->SetViewTarget(Chuck); }
            CheeseBack=CheeseSky=CheeseLeapsFromIsland=0; CheeseMaxRunup=0; bCheeseArrived=false; CheeseBackWhere.Empty();
        }
        const FVector2D C2=DockPantrySkyCentre();
        const FVector C(C2.X,C2.Y,-320.f);
        const int32 K=CheeseSub-1;
        const float Angle=(K%8)*45.f;
        const FVector Dir=FRotator(0,Angle,0).Vector();
        const FVector Side=FVector::CrossProduct(FVector::UpVector,Dir);
        const bool bDiag=(K%2)==1;
        FVector At; float Yaw=Angle;
        if(CheeseSub==0) { At=FVector(300,950,-320+34.65f); Yaw=(C-At).GetSafeNormal2D().Rotation().Yaw; }   // from the north-east corner, clear of the racks, rift and ladder
        else if(CheeseSub<=8) At=C-Dir*(bDiag?46.f:32.f)+FVector(0,0,56+34.f);       // crate top, perched right out on its far edge or corner
        else if(CheeseSub<=16) At=C+Side*46.f-Dir*30.f+FVector(0,0,34.65f);          // island floor beside the crate
        else { const FVector Out=FRotator(0,(CheeseSub-17)*90.f,0).Vector(); At=C+Out*18.f+FVector(0,0,56+34.f); Yaw=(CheeseSub-17)*90.f-90.f; }   // crate edge, outward to his right
        Chuck->ResetAtLocation(At); Chuck->SetActorRotation(FRotator(0,Yaw,0)); Chuck->Recenter();
        Chuck->SetStamina(1.f); Chuck->SetRunHeld(true);
        CheeseLeapsBefore=Chuck->GetSprintLeaps(); CheeseJumpAt=-1;
        TestStage=134; StageTime=0;
    }
    else if(TestStage==134)
    {
        const FVector2D C2=DockPantrySkyCentre();
        const FVector P=Chuck->GetActorLocation();
        const float R=static_cast<float>(FVector2D::Distance(FVector2D(P.X,P.Y),C2));
        const int32 K=CheeseSub-1;
        const FVector Dir=CheeseSub==0 ? (FVector(C2.X,C2.Y,0)-FVector(300,950,0)).GetSafeNormal() : FRotator(0,(K%8)*45.f,0).Vector();
        const float Along=static_cast<float>(FVector::DotProduct(FVector(P.X-C2.X,P.Y-C2.Y,0),Dir));
        if(CheeseSub<=16)
        {
            if(CheeseJumpAt<0) { Chuck->SetTestStickWorld(Dir); Chuck->AddMovementInput(Dir,1); }
            if(StageTime>=.12f && StageTime-DeltaSeconds<.12f) Chuck->TrySprint();
            if(CheeseSub>0 && Chuck->IsSprinting()) CheeseMaxRunup=FMath::Max(CheeseMaxRunup,Chuck->GetSprintRunup());
            const float JumpAt=CheeseSub<=8 ? ((K%2)==1 ? 34.f : 23.f) : 24.f;   // just short of the crate's or the island's far edge
            const bool bReady=CheeseSub==0 ? R<DockPantrySkyRadius()+12.f : Along>=JumpAt;
            if(CheeseJumpAt<0 && (bReady || StageTime>3.f)) { Chuck->JumpPressed(); CheeseJumpAt=StageTime; }
        }
        else if(CheeseJumpAt<0 && StageTime>=.2f) { Chuck->DodgeToward(FVector2D(1,0)); CheeseJumpAt=StageTime; }
        const bool bGround=Chuck->GetCharacterMovement()->IsMovingOnGround() && FCString::Strcmp(Chuck->GetGaitName(),TEXT("Climb"))!=0;
        const bool bSky=P.Z<-420.f;
        const bool bFloor=bGround && R>DockPantrySkyRadius()-20.f && FMath::Abs(P.Z-(-320.f+34.65f))<10.f && CheeseJumpAt>=0 && StageTime>CheeseJumpAt+.3f;
        const bool bIsland=bGround && R<DockPantryIslandRadius()+25.f && P.Z>-320.f && CheeseJumpAt>=0 && StageTime>CheeseJumpAt+.5f;
        if(bSky || bFloor || bIsland || StageTime>4.f)
        {
            const int32 Leaps=Chuck->GetSprintLeaps()-CheeseLeapsBefore;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_CHEESE_ATTEMPT sub=%d result=%s leaps=%d runup_cm=%.0f p=%s gait=%s"),CheeseSub,bSky?TEXT("sky"):bFloor?TEXT("floor"):bIsland?TEXT("island"):TEXT("other"),Leaps,Chuck->GetSprintRunup(),*P.ToString(),Chuck->GetGaitName());
            if(CheeseSub==0) bCheeseArrived=bIsland;
            else
            {
                if(bSky) ++CheeseSky;
                if(bFloor) { ++CheeseBack; CheeseBackWhere+=FString::Printf(TEXT(" %d"),CheeseSub); }
                CheeseLeapsFromIsland+=Leaps;
            }
            if(++CheeseSub<=20) { TestStage=133; StageTime=0; }
            else
            {
                UE_LOG(LogTemp,Display,TEXT("CHUCK_CHEESE_MEASURE arrived=%d back=%d (%s) sky=%d of 20 leaps_from_island=%d max_island_runup_cm=%.0f needed_cm=%.0f"),bCheeseArrived,CheeseBack,*CheeseBackWhere,CheeseSky,CheeseLeapsFromIsland,CheeseMaxRunup,AChuckCharacter::SprintLeapRunup);
                Check(bCheeseArrived,TEXT("a sprint leap from the cellar floor reaches the cheese's island"));
                Check(CheeseBack==0 && CheeseLeapsFromIsland==0 && CheeseMaxRunup<AChuckCharacter::SprintLeapRunup,TEXT("off the cheese's island there is no way back: no run-up for a leap, every jump ends in the sky"));
                Chuck->SetRunHeld(false); Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock();
                CheeseSub=0; TestStage=115; StageTime=0;
            }
        }
    }
    else if(TestStage==115)
    {
        if(bZombieOnly || bWallSideOnly || bPantryOnly || bVaultOnly || bSprintOnly || bRoofOnly || bCheeseOnly)
        {
            UE_LOG(LogTemp,Display,TEXT("CHUCK_TEST_COMPLETE failures=%d"),TestFailures);
            bSmokeTest=false; FPlatformMisc::RequestExitWithStatus(false,TestFailures ? 1 : 0); return;
        }
        {
            // Then the cargo chimney, seen from the quay (north).
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-335,-337,36));
            Chuck->SetActorRotation(FRotator(0,-90,0)); Chuck->Recenter(); Chuck->SetActorRotation(FRotator(0,180,0));
            Chuck->SetTestStick(FVector2D(-1,0)); WallEnterAt=-1; WallSides.Reset();
            TestStage=74; StageTime=0;
        }
    }
    else if(TestStage==74)
    {
        if(StageTime>=.1f && StageTime-DeltaSeconds<.1f) Chuck->JumpPressed();
        const bool bRunning=Chuck->IsWallRunning();
        if(bRunning && WallEnterAt<0) { WallEnterAt=StageTime; WallSides.Add(1); Chuck->SetTestStick(FVector2D::ZeroVector); }
        if(!bRunning) WallEnterAt=-1;
        if(bRunning && WallEnterAt>=0 && StageTime>=WallEnterAt+.25f && StageTime-DeltaSeconds<WallEnterAt+.25f && WallSides.Num()<=4) Chuck->JumpPressed();
        for(const float Shot : {.25f,.4f,.55f,.7f,.85f,1.f,1.2f,1.4f})
            if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Chimney_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        if(StageTime>3.f)
        {
            // Then the harbour wall climb, from the side: run up, hang, pull up.
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-40,-305,36));
            Chuck->SetActorRotation(FRotator(0,0,0)); Chuck->Recenter(); Chuck->SetActorRotation(FRotator(0,-90,0));
            Chuck->SetTestStick(FVector2D(-1,0)); HangAt=-1;
            TestStage=79; StageTime=0;
        }
    }
    else if(TestStage==79)
    {
        if(StageTime<.3f) Chuck->AddMovementInput(FVector(0,-1,0),1);
        if(StageTime>=.3f && StageTime-DeltaSeconds<.3f) Chuck->JumpPressed();
        // Hang a moment, shimmy right along the edge, then pull up.
        if(Chuck->IsHanging() && HangAt<0) { HangAt=StageTime; Chuck->SetTestStick(FVector2D::ZeroVector); }
        if(HangAt>=0 && StageTime>=HangAt+.5f && StageTime-DeltaSeconds<HangAt+.5f) Chuck->SetTestStick(FVector2D(1,0));
        if(HangAt>=0 && StageTime>=HangAt+1.5f && StageTime-DeltaSeconds<HangAt+1.5f) { Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->JumpPressed(); }
        for(const float Shot : {.35f,.45f,.55f,.8f,1.2f,1.4f,1.6f,2.1f,2.4f})
            if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Ledge_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        if(StageTime>3.f)
        {
            // Then the cargo wharf: from its south edge looking north over the
            // whole course (only water behind the camera), then from the warehouse roof.
            Chuck->SetTestStick(FVector2D::ZeroVector); Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-100,-975,36));
            Chuck->SetActorRotation(FRotator(0,90,0)); Chuck->Recenter(); Chuck->SetOrbitPitch(-38.f);
            TestStage=84; StageTime=0;
        }
    }
    else if(TestStage==84)
    {
        if(StageTime>=1.f && StageTime-DeltaSeconds<1.f)
        {
            Chuck->SetActorLocation(FVector(-120,-780,230+35),false,nullptr,ETeleportType::TeleportPhysics);
            Chuck->SetActorRotation(FRotator(0,150,0)); Chuck->Recenter(); Chuck->SetOrbitPitch(-22.f);
        }
        if(StageTime>=2.2f && StageTime-DeltaSeconds<2.2f)
        {
            // Chandlers' Row from the tallest roof, looking north over the row and market.
            Chuck->SetActorLocation(FVector(-370,-1650,280+35),false,nullptr,ETeleportType::TeleportPhysics);
            Chuck->SetActorRotation(FRotator(0,60,0)); Chuck->Recenter(); Chuck->SetOrbitPitch(-26.f);
        }
        if(StageTime>=3.4f && StageTime-DeltaSeconds<3.4f)
        {
            // The Timber Yard from the crane tower, looking west over the lumber stacks.
            Chuck->SetActorLocation(FVector(800,-620,250+35),false,nullptr,ETeleportType::TeleportPhysics);
            Chuck->SetActorRotation(FRotator(0,160,0)); Chuck->Recenter(); Chuck->SetOrbitPitch(-24.f);
        }
        for(const float Shot : {1.9f,3.1f,4.3f})  // (the south-edge view is now blocked by the market canopies)
            if(StageTime>=Shot && StageTime-DeltaSeconds<Shot)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Wharf_%03d.png"),FMath::RoundToInt(Shot*100)),true,false);
        if(StageTime>4.7f) { Chuck->ResetToDock(); TestStage=52; StageTime=0; }
    }
    else if(TestStage==52)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("ChuckCapture")))
        {
            Chuck->ResetToDock(); Chuck->ToggleCamera(); Chuck->SetActorLocation(FVector(20,130,36));
            Chuck->SetActorRotation(FRotator(0,60,0));
            Chuck->Recenter();
            auto* CapturePC=Cast<APlayerController>(Chuck->GetController());
            CapturePC->FlushPressedKeys();
            Chuck->DisableInput(CapturePC);
            TestStage=20; StageTime=0;
        }
        else TestStage=99;
    }
    else if(TestStage==20 && StageTime>2)
    {
        Check(FMath::Abs(FMath::FindDeltaAngleDegrees(Chuck->FindComponentByClass<UCameraComponent>()->GetComponentRotation().Yaw,60.f))<1.f,TEXT("camera recenters behind Chuck"));
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Scale_Elevated.png"),true,false);
        TestStage=21; StageTime=0;
    }
    else if(TestStage==21 && StageTime>1)
    { Chuck->ToggleCamera(); TestStage=22; StageTime=0; }
    else if(TestStage==22 && StageTime>2)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Scale_RatHeight.png"),true,false);
        TestStage=23; StageTime=0;
    }
    else if(TestStage==23 && StageTime>1)
    {
        Chuck->SetActorRotation(FRotator(0,240,0));
        TestStage=24; StageTime=0;
    }
    else if(TestStage==24 && StageTime>1)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Chuck_Front.png"),true,false);
        TestStage=25; StageTime=0;
    }
    else if(TestStage==25 && StageTime>1)
    {
        Chuck->ResetToDock();
        Chuck->SetActorRotation(FRotator(0,-55,0)); Chuck->Recenter();
        Chuck->SetActorRotation(FRotator::ZeroRotator);
        TestStage=26; StageTime=0;
    }
    else if(TestStage==26 || TestStage==28)
    {
        Chuck->AddMovementInput(FVector(1,0,0),1);
        if(StageTime>.65f)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(TestStage==26 ? TEXT("Screenshots/Windows/Rig_Walk_RatHeight.png") : TEXT("Screenshots/Windows/Rig_Walk_Elevated.png")),true,false);
            ++TestStage; StageTime=0;
        }
    }
    else if(TestStage==27 && StageTime>1)
    {
        Chuck->ResetToDock(); Chuck->ToggleCamera();
        Chuck->SetActorRotation(FRotator(0,-55,0)); Chuck->Recenter();
        Chuck->SetActorRotation(FRotator::ZeroRotator);
        TestStage=28; StageTime=0;
    }
    else if(TestStage==29 && StageTime>1)
    {
        Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-220,-90,36));
        Chuck->SetActorRotation(FRotator(0,180,0)); Chuck->Recenter();
        if(Chuck->IsElevated()) Chuck->ToggleCamera();
        TestStage=30; StageTime=0;
    }
    else if(TestStage==30 && StageTime>2)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Props_Barrel.png"),true,false);
        TestStage=31; StageTime=0;
    }
    else if(TestStage==31 && StageTime>1)
    {
        Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(690,0,36));
        Chuck->SetActorRotation(FRotator(0,64,0)); Chuck->Recenter();
        if(Chuck->IsElevated()) Chuck->ToggleCamera();
        TestStage=32; StageTime=0;
    }
    else if(TestStage==32 && StageTime>2)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Harbor_RatHeight.png"),true,false);
        TestStage=33; StageTime=0;
    }
    else if(TestStage==33 && StageTime>1)
    { Chuck->ToggleCamera(); TestStage=34; StageTime=0; }
    else if(TestStage==34 && StageTime>2)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Harbor_Elevated.png"),true,false);
        TestStage=35; StageTime=0;
    }
    else if(TestStage==35 && StageTime>1)
    {
        Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-230,30,36));
        Chuck->SetActorRotation(FRotator(0,90,0)); Chuck->Recenter();
        if(Chuck->IsElevated()) Chuck->ToggleCamera();
        TestStage=36; StageTime=0;
    }
    else if(TestStage==36 && StageTime>2)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Windows/Tavern_RatHeight.png"),true,false);
        TestStage=37; StageTime=0;
    }
    else if(TestStage==37 && StageTime>1)
    {
        TestStage=FParse::Param(FCommandLine::Get(),TEXT("ChuckMotionCapture")) ? 40:99;
        StageTime=0;
    }
    else if(TestStage>=40 && TestStage<=47)
    {
        const int32 View=(TestStage-40)/2;
        if(TestStage%2==0)
        {
            Chuck->ResetToDock(); Chuck->SetActorLocation(FVector(-240,-180,36));
            const float Yaws[]={0.f,180.f,90.f,0.f};
            Chuck->SetActorRotation(FRotator(0,Yaws[View],0)); Chuck->Recenter();
            Chuck->SetActorRotation(FRotator::ZeroRotator);
            if(Chuck->IsElevated()!=(View==3)) Chuck->ToggleCamera();
            ++TestStage; StageTime=0; MotionFrame=0; bMotionJump=false;
        }
        else
        {
            if(StageTime>2 && StageTime<3.1f) Chuck->AddMovementInput(FVector::ForwardVector,1);
            if(StageTime>=3.1f && StageTime<3.5f) Chuck->AddMovementInput(FVector::RightVector,1);
            if(StageTime>3.9f && !bMotionJump) { Chuck->Jump(); bMotionJump=true; }
            if(StageTime>4.05f) Chuck->StopJumping();
            if(StageTime>=1.5f+MotionFrame*.1f && StageTime<5.3f)
            {
                const FString Directory=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Windows/Motion/View%d"),View);
                IFileManager::Get().MakeDirectory(*Directory,true);
                FScreenshotRequest::RequestScreenshot(Directory/FString::Printf(TEXT("frame%03d.png"),MotionFrame++),false,false);
            }
            if(StageTime>5.4f) { ++TestStage; StageTime=0; if(TestStage==48) TestStage=99; }
        }
    }
    else if(TestStage==99)
    {
        {
            using ESfx=AChuckCharacter::ESfx;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SFX_MEASURE loaded=%d steps=%d jumps=%d lands=%d slashes=%d rolls=%d"),Chuck->GetSfxLoaded(),
                Chuck->GetSfxCount(ESfx::Step),Chuck->GetSfxCount(ESfx::Jump),Chuck->GetSfxCount(ESfx::Land),Chuck->GetSfxCount(ESfx::Slash),Chuck->GetSfxCount(ESfx::Roll));
            UE_LOG(LogTemp,Display,TEXT("CHUCK_EXHALE_MEASURE exhales=%d puffs=%d"),Chuck->GetExhales(),Chuck->GetSmokePuffsSpawned());
            Check(Chuck->GetExhales()>=5 && Chuck->GetSmokePuffsSpawned()>=Chuck->GetExhales()*8,TEXT("Chuck exhales smoke every so often on his own"));
            Check(Chuck->GetSfxLoaded()==36 && Chuck->GetSfxCount(ESfx::Step)>20 && Chuck->GetSfxCount(ESfx::Jump)>0 && Chuck->GetSfxCount(ESfx::Land)>0
                && Chuck->GetSfxCount(ESfx::Slash)>0 && Chuck->GetSfxCount(ESfx::Roll)>0,TEXT("movement sound effects load and play (steps, jump, land, slash, roll)"));
        }
        // No shaking: the standing townsfolk's bones (motion capture, low-passed) rarely reverse
        // direction frame to frame (the CMU jitter had their feet doing so on 10-26% of frames).
        // The smith, keeper and sailor are left out: their hands' work reverses on purpose.
        {
            int32 Steady=0, Measured=0; float Worst=0.f;
            for(const TWeakObjectPtr<ADockNPC>& Entry : ADockNPC::All())
            {
                if(!Entry.IsValid()) continue;
                UE_LOG(LogTemp,Display,TEXT("CHUCK_NPC_JITTER who=%s %s"),Entry->Tags.Num() ? *Entry->Tags[0].ToString() : *Entry->DisplayName,*Entry->GetJitterReport());
                if(!Entry->HasMocap() || Entry->IsSmith() || Entry->IsKeeper() || Entry->IsSailor() || Entry->IsHostile()) continue;
                ++Measured; Steady+=Entry->GetShakeShare()<.03f; Worst=FMath::Max(Worst,Entry->GetShakeShare());
            }
            UE_LOG(LogTemp,Display,TEXT("CHUCK_NPC_SHAKE_MEASURE measured=%d steady=%d worst_share=%.3f"),Measured,Steady,Worst);
            Check(Measured>=8 && Steady==Measured,TEXT("the standing NPCs (the dwarf among them) hold still without shaking"));
        }
        {
            // The old elf on her bench doesn't twitch: her head turns far more gently than the guards',
            // who play the same stood idle with its quick head flick.
            float Elf=-1.f, Guards=0.f;
            for(const TWeakObjectPtr<ADockNPC>& Entry : ADockNPC::All())
            {
                if(!Entry.IsValid()) continue;
                if(Entry->ActorHasTag(TEXT("ElfElder"))) Elf=Entry->GetPeakHeadAccel();
                if(Entry->ActorHasTag(TEXT("DockGuard")) || Entry->ActorHasTag(TEXT("DockGuardB")) || Entry->ActorHasTag(TEXT("DockGuardC"))) Guards=FMath::Max(Guards,Entry->GetPeakHeadAccel());
            }
            UE_LOG(LogTemp,Display,TEXT("CHUCK_ELF_TWITCH_MEASURE elf_head_accel_deg=%.0f guards_head_accel_deg=%.0f"),Elf,Guards);
            Check(Elf>=0.f && Guards>0.f && Elf<Guards*.5f,TEXT("the old elf sits still on her bench, her head turning gently, without twitching"));
        }
        {
            // The smith's line: spoken after the pause, his hammer down throughout, and he went back to work after.
            TArray<AActor*> SmithFound;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("Blacksmith"),SmithFound);
            const auto* Smith=SmithFound.Num()==1 ? Cast<ADockNPC>(SmithFound[0]) : nullptr;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SMITH_VOICE_MEASURE sounds=%d face_bones=%d max_jaw_deg=%.1f blinks=%d pause_s=%.2f rest_while_speaking=%.2f strikes_after=%d line=%s"),
                Smith ? Smith->GetVoiceSoundCount() : 0,Smith ? Smith->GetFaceBoneCount() : 0,Smith ? Smith->GetMaxJawOpen() : 0.f,Smith ? Smith->GetBlinks() : 0,
                Smith ? Smith->GetPauseBeforeSpeech() : -1.f,Smith ? Smith->GetSpeechRestLowest() : 0.f,Smith ? Smith->GetStrikesSinceSpeech() : 0,
                Smith && Smith->Lines.Num() ? *Smith->Lines[0] : TEXT(""));
            Check(Smith && Smith->GetVoiceSoundCount()==1 && Smith->GetFaceBoneCount()==5 && Smith->GetMaxJawOpen()>3.f && Smith->GetBlinks()>=1
                && Smith->GetPauseBeforeSpeech()>=0.f && Smith->GetPauseBeforeSpeech()<.1f && Smith->GetSpeechRestLowest()>.95f && Smith->GetStrikesSinceSpeech()>=3
                && Smith->Lines.Num()==1 && Smith->Lines[0].StartsWith(TEXT("It pains me")),
                TEXT("the smith speaks his line as soon as his hammer is down, resting it the whole time, then goes back to his anvil"));
        }
        UE_LOG(LogTemp,Display,TEXT("CHUCK_MUSIC_DUCK_RETURN lowest=%.2f now=%.2f recovered=%d"),DuckLowest,MusicDuck,bDuckRecovered ? 1 : 0);
        Check(DuckLowest<.4f && bDuckRecovered,TEXT("the music comes back up once the NPCs have finished speaking"));
        UE_LOG(LogTemp,Display,TEXT("CHUCK_TEST_COMPLETE failures=%d"),TestFailures);
        bSmokeTest=false;
        FPlatformMisc::RequestExitWithStatus(false,TestFailures ? 1 : 0);
    }
}

bool ADockHUD::DrawInfernalLine(const FString& Line,float UiScale,float Bottom)
{
    using namespace InfernalScriptData;
    if(!InfernalScript) InfernalScript=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Art/UI/T_InfernalScript.T_InfernalScript"));
    if(!InfernalScript || !InfernalScript->GetResource() || GlyphCount==0 || !Canvas) return false;
    // Each letter of the made-up Infernal to one of the strip's glyphs (the same letter, the same glyph); its punctuation
    // and hyphens a little space. The glyphs keep their places on the strip's line, its body about 46 px at 1080p.
    const float Body=static_cast<float>(FMath::Max(1,BodyBottom-BodyTop));
    const float S=82.f*UiScale/Body;   // (its glyphs about 90 px tall at 1080p)
    const float Gap=.12f*Body*S, Space=.62f*Body*S, Mark=.3f*Body*S, MaxWidth=Canvas->SizeX*.8f;
    struct FWord { TArray<int32> Glyphs; TArray<float> Offsets; float Len=0; };
    TArray<FWord> Words;
    TArray<FString> Parts; Line.ParseIntoArrayWS(Parts);
    for(const FString& Part : Parts)
    {
        FWord Wd; float X=0;
        for(const TCHAR Ch : Part)
        {
            if(FChar::IsAlpha(Ch))
            {
                const int32 Letter=FMath::Clamp(static_cast<int32>(FChar::ToLower(Ch))-'a',0,25);
                int32 Mul=11; while(FMath::GreatestCommonDivisor(Mul,GlyphCount)!=1) ++Mul;   // (every glyph in use)
                const int32 G=(Letter*Mul+3)%GlyphCount;
                if(Wd.Glyphs.Num()) X+=Gap;
                Wd.Glyphs.Add(G); Wd.Offsets.Add(X); X+=Glyphs[G].W*S;
            }
            else X+=Mark;
        }
        Wd.Len=X;
        if(Wd.Glyphs.Num()) Words.Add(Wd);
    }
    if(!Words.Num()) return false;
    // Rows, wrapped as the text is.
    TArray<TArray<int32>> Rows; TArray<float> RowW;
    for(int32 I=0;I<Words.Num();++I)
    {
        if(!Rows.Num() || RowW.Last()+Space+Words[I].Len>MaxWidth) { Rows.AddDefaulted(); RowW.Add(-Space); }
        Rows.Last().Add(I); RowW.Last()+=Space+Words[I].Len;
    }
    const float RowH=Height*S*.92f;
    const float Top=Bottom-Rows.Num()*RowH;
    auto Tile=[&](const FGlyph& G,float X,float Y,const FLinearColor& Colour)
    {
        FCanvasTileItem Item(FVector2D(X,Y),InfernalScript->GetResource(),FVector2D(G.W*S,G.H*S),
            FVector2D(float(G.X)/Width,float(G.Y)/Height),FVector2D(float(G.X+G.W)/Width,float(G.Y+G.H)/Height),Colour);
        Item.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(Item);
    };
    // Dark round it first, then the ink: as the text is drawn (its colour, its outline at .8, its drop shadow at .65 by
    // (1, 2); the user, 2026-11-18: "the same exact shade/color as the normal subtitles").
    const float O=1.f*UiScale;
    const FVector2D Around[]={{-O,0},{O,0},{0,-O},{0,O},{-O,-O},{O,-O},{-O,O},{O,O}};
    const FVector2D Shadow=FVector2D(1.f,2.f)*UiScale;
    for(int32 Pass=0;Pass<2;++Pass)
        for(int32 R=0;R<Rows.Num();++R)
        {
            float X=(Canvas->SizeX-RowW[R])*.5f;
            const float Y=Top+R*RowH;
            for(const int32 Wi : Rows[R])
            {
                const FWord& Wd=Words[Wi];
                for(int32 K=0;K<Wd.Glyphs.Num();++K)
                {
                    const FGlyph& G=Glyphs[Wd.Glyphs[K]];
                    const float Gx=X+Wd.Offsets[K], Gy=Y+G.Y*S;
                    if(Pass==0)
                    {
                        Tile(G,Gx+Shadow.X,Gy+Shadow.Y,FLinearColor(0.f,0.f,0.f,.65f));
                        for(const FVector2D& D : Around) Tile(G,Gx+D.X,Gy+D.Y,FLinearColor(0.f,0.f,0.f,.8f));
                    }
                    else Tile(G,Gx,Gy,FLinearColor(.97f,.95f,.90f));
                }
                X+=Wd.Len+Space;
            }
        }
    return true;
}

void ADockHUD::DrawStamina(const AChuckCharacter* Chuck,float Px,float Top)
{
    // The stamina ring (References/ArtDirection/Chuck-Stamina-Icon.png): the
    // white paw emblem inside a purple ring that starts thick and rounded just
    // right of twelve o'clock and tapers clockwise to a hairline at about
    // eleven (measured from the icon: 76 -> 2 px over 2..341 degrees of a
    // 400 px outer radius, magenta to violet). The ring is drawn here so it can
    // show the stamina left: it retracts toward its head as he sprints and grows
    // back clockwise as it refills. Full: the emblem is bright and the ring
    // shines purple for a moment; charging: the emblem is dimmed.
    if(!StaminaEmblem) StaminaEmblem=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Art/UI/T_StaminaEmblem.T_StaminaEmblem"));
    const float Stamina=Chuck->GetStamina();
    const bool Golden=Chuck->IsStaminaLocked();
    const float Outer=6.f*Px;
    const FVector2D Centre(Canvas->SizeX-4*Px-Outer,Top+Outer);
    constexpr float Start=2.f, End=341.f;
    const auto Width=[&](float T){ return FMath::Max(.8f,Outer*(.19f*FMath::Pow(1.f-T,1.1f)+.005f)); };
    const auto At=[&](float T,float R)
    {
        const float A=FMath::DegreesToRadians(Start+(End-Start)*T);
        return FVector2D(Centre.X+R*FMath::Sin(A),Centre.Y-R*FMath::Cos(A));
    };
    const auto Colour=[Golden](float T)
    {
        if(Golden) return FMath::Lerp(FLinearColor(1.f,.72f,.08f),FLinearColor(1.f,.38f,.015f),T);
        const FLinearColor Head(FColor(217,61,254)), Mid(FColor(150,32,252)), Tail(FColor(172,36,254));
        return T<.5f ? FMath::Lerp(Head,Mid,T*2.f) : FMath::Lerp(Mid,Tail,(T-.5f)*2.f);
    };
    // The band from the head (T 0) to T1, Grow px wider each side, as triangles.
    const auto Band=[&](float T1,float Grow,TFunctionRef<FLinearColor(float)> Tint,ESimpleElementBlendMode Blend)
    {
        if(T1<=0.f) return;
        TArray<FCanvasUVTri> Tris;
        const int32 Segments=FMath::Max(2,FMath::CeilToInt(96*T1));
        for(int32 I=0;I<Segments;++I)
        {
            const float T0=T1*I/Segments, TN=T1*(I+1)/Segments;
            const FVector2D O0=At(T0,Outer+Grow), I0=At(T0,Outer-Width(T0)-Grow), O1=At(TN,Outer+Grow), I1=At(TN,Outer-Width(TN)-Grow);
            FCanvasUVTri A,B;
            A.V0_Pos=O0; A.V1_Pos=I0; A.V2_Pos=O1; B.V0_Pos=I0; B.V1_Pos=I1; B.V2_Pos=O1;
            A.V0_Color=A.V1_Color=B.V0_Color=Tint(T0); A.V2_Color=B.V1_Color=B.V2_Color=Tint(TN);
            Tris.Add(A); Tris.Add(B);
        }
        // The rounded head: a fan round the band's middle at its start.
        const float HeadR=Width(0.f)*.5f+Grow;
        const FVector2D HeadC=At(0.f,Outer-Width(0.f)*.5f);
        for(int32 I=0;I<16;++I)
        {
            const float A0=2*PI*I/16, A1=2*PI*(I+1)/16;
            FCanvasUVTri F;
            F.V0_Pos=HeadC; F.V1_Pos=HeadC+HeadR*FVector2D(FMath::Cos(A0),FMath::Sin(A0)); F.V2_Pos=HeadC+HeadR*FVector2D(FMath::Cos(A1),FMath::Sin(A1));
            F.V0_Color=F.V1_Color=F.V2_Color=Tint(0.f);
            Tris.Add(F);
        }
        FCanvasTriangleItem Item(Tris,GWhiteTexture);
        Item.BlendMode=Blend;
        Canvas->DrawItem(Item);
    };
    // A faint track for the part that's spent, then what's left.
    Band(1.f,0.f,[](float){ return FLinearColor(.24f,.08f,.36f,.22f); },SE_BLEND_Translucent);
    Band(Stamina,0.f,[&](float T){ return Colour(T); },SE_BLEND_Translucent);
    if(Golden)
    {
        const float Pulse=.65f+.15f*FMath::Sin(GetWorld()->GetTimeSeconds()*3.f);
        Band(1.f,.7f*Px,[&](float T){FLinearColor C=Colour(T)*Pulse;C.A=1;return C;},SE_BLEND_Additive);
    }
    if(Golden)
    {
        const FString Label=FString::Printf(TEXT("Premium Buhetian Halfling Leaf  %.0fs"),FMath::CeilToFloat(Chuck->GetStaminaLockRemaining()));
        float W=0,H=0;Canvas->StrLen(GEngine->GetSmallFont(),Label,W,H);
        DrawText(Label,FLinearColor(1.f,.8f,.3f),Canvas->SizeX-W*.85f-4*Px,Top+2*Outer+2*Px,GEngine->GetSmallFont(),.85f);
    }
    // Just full again: a brief purple shine over the ring and the emblem.
    const float Since=GetWorld()->GetTimeSeconds()-Chuck->GetStaminaFullAt();
    const float Shine=Stamina>=1.f && Since>=0.f && Since<.9f ? FMath::Sin(PI*Since/.9f) : 0.f;
    if(Shine>0.f) Band(1.f,.6f*Px*Shine,[&](float T){ FLinearColor C=Colour(T)*(.32f*Shine); C.A=1.f; return C; },SE_BLEND_Additive);
    if(StaminaEmblem)
    {
        const float Size=Outer*1.6f;   // the emblem fills the ring's inner disc (320 of 400 in the icon)
        const FLinearColor Ready=Golden ? FLinearColor(1.f,.8f,.3f) : FMath::Lerp(FLinearColor::White,FLinearColor(FColor(226,150,255)),.4f*Shine);
        const FLinearColor Tint=Stamina>=1.f ? Ready : FLinearColor(.85f,.85f,.88f,.55f);
        DrawTexture(StaminaEmblem,Centre.X-Size*.5f,Centre.Y-Size*.5f,Size,Size,0,0,1,1,Tint,BLEND_Translucent);
    }
}

void ADockHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Chuck = Cast<AChuckCharacter>(GetOwningPawn());
    if(!Chuck || !Canvas) return;
    if(ADockEnding::Draw(this,Canvas)) return;   // (2026-12-28: the fade, the credits)
    if(bTitleScene) return;   // (2026-12-03: the title shows the docks alone, no play HUD)
    if(Chuck->IsInFallCutscene() || AShipEscape::IsLetterboxed(GetWorld()))
    {
        // Letterboxed, as the 2D cutscene: no HUD, bars to about 2.2:1.
        const float Bar=FMath::Max(0.f,(Canvas->SizeY-Canvas->SizeX/2.2f)*.5f);
        DrawRect(FLinearColor::Black,0,0,Canvas->SizeX,Bar);
        DrawRect(FLinearColor::Black,0,Canvas->SizeY-Bar,Canvas->SizeX,Bar+1);
        return;
    }
    if(Chuck->HasDemoEnded())
    {
        DrawRect(FLinearColor::Black,0,0,Canvas->SizeX,Canvas->SizeY);
        const float Scale=FMath::Clamp(Canvas->SizeY/1080.f,.5f,2.f);
        if(!SubtitleFont) {SubtitleFont=NewObject<UFont>(this);SubtitleFont->FontCacheType=EFontCacheType::Runtime;}
        const FSlateFontInfo Font=FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(30.f*Scale));
        const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        int32 Row=0;
        for(const FString Line : {FString(TEXT("End of demo")),FString(TEXT("Press Esc to exit"))})
        {
            const float W=Measure->Measure(Line,Font).X;
            FCanvasTextItem Item(FVector2D((Canvas->SizeX-W)*.5f,Canvas->SizeY*.45f+Row++*48.f*Scale),FText::FromString(Line),Font,FLinearColor(.94f,.94f,.9f));
            Item.Font=SubtitleFont;Canvas->DrawItem(Item);
        }
        return;
    }
    // The sanctum's cutscenes (2026-10-26): letterboxed, no HUD, the heroes' subtitles still shown.
    const ATempleSanctumBattle* SceneBattle=ATempleSanctumBattle::Get(GetWorld());
    const ATempleSanctumBattle* FortBattle=ATempleSanctumBattle::GetFortress(GetWorld());
    const bool bScene=(SceneBattle && SceneBattle->IsScenePlaying()) || ShipEndingSceneLetterboxed(GetWorld()) || (FortBattle && FortBattle->IsFortressScenePlaying());   // (and the ship's fore topsail cutscene, 2026-11-08)
    if(bScene)
    {
        const float Bar=FMath::Max(0.f,(Canvas->SizeY-Canvas->SizeX/2.2f)*.5f);
        DrawRect(FLinearColor::Black,0,0,Canvas->SizeX,Bar);
        DrawRect(FLinearColor::Black,0,Canvas->SizeY-Bar,Canvas->SizeX,Bar+1);
    }
    else
    {
    DrawTutorial();
    // Sanity is one cigarette, as in the 2D game (CHUCK-game src/ui/hud.py):
    // the paper left is the Sanity left, burning down toward the filter with
    // the ember at the burn line; a faint ash line marks what's gone. No
    // frame, no numbers. Drawn in the 2D game's 320x180 pixels, scaled whole.
    const float Px=FMath::Max(1.f,FMath::RoundToFloat(Canvas->SizeY/180.f));
    const float CigX=4*Px, CigY=4*Px, FilterW=5*Px, CigH=4*Px, PaperMaxW=32*Px, EmberW=2*Px;
    const float PaperW=FMath::RoundToFloat(32.f*Chuck->GetSanity()/AChuckCharacter::MaxSanity)*Px;
    DrawRect(FLinearColor(FColor(104,102,110)),CigX+FilterW,CigY+2*Px,PaperMaxW+EmberW,Px);      // ash line
    DrawRect(FLinearColor(FColor(214,168,110)),CigX,CigY,FilterW,CigH);                         // filter
    if(PaperW>0)
    {
        DrawRect(FLinearColor(FColor(236,236,228)),CigX+FilterW,CigY,PaperW,CigH);              // paper
        DrawRect(FLinearColor(FColor(242,146,66)),CigX+FilterW+PaperW,CigY,EmberW,CigH);        // ember
    }
    // Cigarettes collected beyond a full bar: top right and quiet, a small
    // unlit cigarette beside the count, as in the 2D game.
    const FString Count=FString::Printf(TEXT("x%d"),Chuck->GetCigarettes());
    float CountW=0, CountH=0; GetTextSize(Count,CountW,CountH,GEngine->GetSmallFont(),Px*.4f);
    const float CountX=Canvas->SizeX-4*Px-CountW;
    DrawText(Count,FLinearColor(.94f,.94f,.9f,.8f),CountX,CigY-Px*.5f,GEngine->GetSmallFont(),Px*.4f);
    DrawRect(FLinearColor(FColor(236,236,228)),CountX-12*Px,CigY+Px,7*Px,3*Px);
    DrawRect(FLinearColor(FColor(214,168,110)),CountX-12*Px,CigY+Px,2*Px,3*Px);
    DrawStamina(Chuck,Px,CigY+FMath::Max(CountH,5*Px)+2*Px);
    }
    // Sentence cues, centred like the reference, with no panel behind them.
    FString Speaker, Line;
    const bool bTalk=Chuck->GetDialogue(Speaker,Line);
    const ATempleSanctumBattle* SanctumBattle=ATempleSanctumBattle::Get(GetWorld());
    const AShipEnding* ShipEnd=AShipEnding::Get(GetWorld());
    const ADesertTrio* LastTrio=ADesertTrio::Get(GetWorld());
    if(bTalk || (LastTrio && LastTrio->GetSubtitle(Speaker,Line)) || ADockNPC::GetAmbientSubtitle(Chuck->GetActorLocation(),Speaker,Line) || (SanctumBattle && SanctumBattle->GetHeroSubtitle(Speaker,Line)) || (FortBattle && FortBattle->GetHeroSubtitle(Speaker,Line)) || (ShipEnd && ShipEnd->GetSubtitle(Speaker,Line)) || AFeyZephyros::GetSubtitle(Speaker,Line) || AFeyTrio::GetSubtitle(Chuck->GetActorLocation(),Speaker,Line))
    {
        const float UiScale=FMath::Clamp(Canvas->SizeY/1080.f,.5f,2.f);
        // Canvas requires a UFont even when the glyph face comes from Slate.
        if(!SubtitleFont) { SubtitleFont=NewObject<UFont>(this); SubtitleFont->FontCacheType=EFontCacheType::Runtime; }
        FSlateFontInfo Font=FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(30.f*UiScale));
        const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        const float MaxWidth=Canvas->SizeX*.8f;
        const auto Width=[&](const FString& Text){return static_cast<float>(Measure->Measure(Text,Font).X);};
        TArray<FString> Rows, Paragraphs;
        Line.ParseIntoArray(Paragraphs,TEXT("\n"));
        for(const FString& Paragraph : Paragraphs)
        {
            FString Row;
            TArray<FString> Words; Paragraph.ParseIntoArrayWS(Words);
            for(const FString& Word : Words)
            {
                const FString Try=Row.IsEmpty() ? Word : Row+TEXT(" ")+Word;
                if(Width(Try)>MaxWidth && !Row.IsEmpty()) { Rows.Add(Row); Row.Reset(); }
                // Also handle an unusually long unbroken word, rather than clipping it.
                for(int32 I=0;I<Word.Len();++I)
                {
                    const FString Next=Row+(I==0 && !Row.IsEmpty() ? TEXT(" ") : TEXT(""))+FString::Chr(Word[I]);
                    if(Width(Next)>MaxWidth && !Row.IsEmpty()) { Rows.Add(Row); Row=FString::Chr(Word[I]); }
                    else Row=Next;
                }
            }
            if(!Row.IsEmpty()) Rows.Add(Row);
        }
        float RowH=Measure->GetMaxCharacterHeight(Font)*1.12f;
        // A fallback for future text-only paragraphs and unusually narrow windows:
        // fit the measured block inside the bottom third of the screen.
        if(Rows.Num()*RowH>Canvas->SizeY*.3f)
        {
            Font.Size=FMath::Max(1.f,Font.Size*(Canvas->SizeY*.3f)/(Rows.Num()*RowH));
            RowH=Measure->GetMaxCharacterHeight(Font)*1.12f;
        }
        const float Bottom=Canvas->SizeY-Canvas->SizeY*.105f;
        const auto Centre=[&](const FString& Text,float Y,const FSlateFontInfo& Face,FLinearColor Colour)
        {
            const float W=Measure->Measure(Text,Face).X;
            FCanvasTextItem Item(FVector2D((Canvas->SizeX-W)*.5f,Y),FText::FromString(Text),Face,Colour);
            Item.Font=SubtitleFont;
            Item.bOutlined=true; Item.OutlineColor=FLinearColor(0.f,0.f,0.f,.8f);
            Item.EnableShadow(FLinearColor(0.f,0.f,0.f,.65f),FVector2D(1.f,2.f)*UiScale);
            Canvas->DrawItem(Item);
        };
        const float Top=Bottom-Rows.Num()*RowH;
        if(FParse::Param(FCommandLine::Get(),TEXT("ChuckSubtitleCapture")) && SubtitleReviewLine!=Line)
        {
            SubtitleReviewLine=Line;
            bool Fits=Top>=0.f && Bottom+40.f*UiScale<Canvas->SizeY;
            for(const FString& R : Rows) Fits &= Width(R)<=MaxWidth+.5f;
            UE_LOG(LogTemp,Display,TEXT("CHUCK_SUBTITLE_CUE t=%.2f speaker=%s rows=%d fits=%d text=%s"),GetWorld()->GetTimeSeconds(),*Speaker,Rows.Num(),Fits,*Line);
        }
        // (the Pit Fiend speaks Infernal: its lines in the user's Infernal script, 2026-11-18)
        // (the Options page can turn the subtitles off, 2026-12-03: the voices go on, the F to close a talk stays)
        // (the cabin's Entities, 2026-12-15: their lines' glyphs drawn beforehand, Tools/make_cabin_entity_lines.py)
        UTexture2D* const Drawn=bTalk && Chuck->GetTalkingTo() ? Chuck->GetTalkingTo()->EntityLineImage : nullptr;
        if(ChuckSettings::Subtitles() && Drawn)
        {
            const float S=40.f*UiScale/60.f, W=Drawn->GetSizeX()*S, H=Drawn->GetSizeY()*S;
            DrawTexture(Drawn,(Canvas->SizeX-W)*.5f,Bottom-H+8.f*UiScale,W,H,0,0,1,1,FLinearColor::White,BLEND_Translucent);
        }
        else if(ChuckSettings::Subtitles() && (Speaker!=TEXT("Pit Fiend") || !DrawInfernalLine(Line,UiScale,Bottom)))
            for(int32 I=0;I<Rows.Num();++I) Centre(Rows[I],Top+I*RowH,Font,FLinearColor(.97f,.95f,.90f));
        // Only the spoken sentence and the small close control are displayed.
        const FSlateFontInfo Small=FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(16.f*UiScale));
        if(bTalk) Centre(TEXT("F"),Bottom+12.f*UiScale,Small,FLinearColor(.8f,.8f,.8f,.8f));
    }
    else if(Chuck->GetTalkPrompt() || Chuck->GetTrioPrompt())
    {
        const FString Prompt=TEXT("F   Talk");
        float W=0,H=0;GetTextSize(Prompt,W,H,GEngine->GetSmallFont(),1.2f);
        DrawText(Prompt,FLinearColor(.95f,.95f,.95f),(Canvas->SizeX-W)*.5f,Canvas->SizeY*.8f,GEngine->GetSmallFont(),1.2f);
    }
    else if(Chuck->GetMountPrompt())   // (a calm great hare in reach, the Feywild, 2026-11-25)
    {
        const FString Prompt=TEXT("F   Ride");
        float W=0,H=0;GetTextSize(Prompt,W,H,GEngine->GetSmallFont(),1.2f);
        DrawText(Prompt,FLinearColor(.95f,.95f,.95f),(Canvas->SizeX-W)*.5f,Canvas->SizeY*.8f,GEngine->GetSmallFont(),1.2f);
    }
    else if(Chuck->GetTrikePrompt() || Chuck->GetSkatePrompt())   // (the city's tricycle, 2026-12-10; the desert's sand skate, 2026-12-29)
    {
        const FString Prompt=TEXT("F   Ride");
        float W=0,H=0;GetTextSize(Prompt,W,H,GEngine->GetSmallFont(),1.2f);
        DrawText(Prompt,FLinearColor(.95f,.95f,.95f),(Canvas->SizeX-W)*.5f,Canvas->SizeY*.8f,GEngine->GetSmallFont(),1.2f);
    }
    else if(Chuck->GetJellyPrompt())   // (a Deepwood jellyfish over him, 2026-11-26)
    {
        const FString Prompt=TEXT("F   Hold on");
        float W=0,H=0;GetTextSize(Prompt,W,H,GEngine->GetSmallFont(),1.2f);
        DrawText(Prompt,FLinearColor(.95f,.95f,.95f),(Canvas->SizeX-W)*.5f,Canvas->SizeY*.8f,GEngine->GetSmallFont(),1.2f);
    }
}
