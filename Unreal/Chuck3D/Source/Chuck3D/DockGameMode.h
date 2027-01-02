#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "DockTutorial.h"
#include "ChuckTips.h"
#include "DockGameMode.generated.h"

UCLASS()
class CHUCK3D_API ADockGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADockGameMode();
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    /** Start the chosen location in the fresh world already waiting behind the title menu. */
    bool StartFromMenu(const FString& Point);
    /** The checkpoint Chuck last reached (his death-recovery point's nearest named checkpoint), for the save. */
    bool CurrentSavePoint(FString& Point, FString& Label) const;
    /** Writes the save from where he is now; false if there is nowhere to resume. */
    bool SaveGame(FString* SavedLabel = nullptr);
    /** Starts from the save, as its checkpoint does, with its cigarette count. */
    bool ContinueFromSave();
    /** The score's current duck (1 full, MusicDuckLevel under speech or by the tavern at night). */
    float GetMusicDuck() const { return MusicDuck; }
    /** Which score the region timer has on: 0 docks, 1 sewer, 2 night, 3 Chult, 4 Chult's bridge and far side. */
    int32 GetMusicRegion() const { return MusicRegion; }
    /** The concertina version's loudness for where he stands on the ship (1 at a middling distance; louder near the player). */
    float GetConcertinaNear() const { return ConcertinaNear; }
    /** How many times the ship's music has changed between the ship track and the concertina version. */
    int32 GetShipMusicSwitches() const { return ShipMusicSwitches; }
    bool IsRunningVerification() const { return bSmokeTest; }
    /** Every Waterdeep score fades out (the fall to Chult brings its own). */
    void FadeOutMusic(float Seconds);
    /** No score for Seconds (the Fireball's silence, 2026-10-26); then the place's own comes back in. */
    void HoldMusic(float Seconds);
    /** (2026-12-17) The desert's arrival track from its start (DesertArrival.cpp); the region music lets it play out. */
    void PlayDocks();
    void PlayDesertArrival();
    /** (2026-12-18, the user: "fades into desert soundtrack the moment you get there") out of the portal into the desert's sky: the
     *  arrival's track fades out and the desert's fades in. */
    void DesertArrived();
    bool HasDesertArrived() const { return bDesertArrived; }
    bool IsDesertArrivalPlaying() const;
    /** (Tests, 2026-11-30) How many of the region music tracks are playing. */
    int32 CountMusicPlaying() const;
    /** (2026-11-18) The fortress encounter's track ("Ritual of the Broken Sun"): seconds since it started, counted over its
     *  loops, while it plays (false if it is not playing or not heard from); its length. The river's surge and the sweep's
     *  end are timed to it (PhlegethosBleed.cpp). It pauses with the game. */
    static bool GetEncounterMusicTime(const UWorld* World, double& OutSeconds, float* OutLength = nullptr);
    /** Dips the encounter's track for Dip seconds, then plays it on from LoopPos (s into the track): the river taken
     *  early, its end brought to the sweep's. */
    static void SeekEncounterMusic(const UWorld* World, float LoopPos, float Dip);
    double MusicHoldUntil = -1;
    bool bMusicFaded = false;   // (2026-11-29) set by FadeOutMusic: the region music starts over wherever he is
    /** (2026-11-28) Each Feywild track's loudness as heard (its envelope): main, dark, open, maze, alt, dense, the dense woods' main. For the route walk's music audit. */
    static float FeyLoud[7];
    static double FeyLoudAt[7];   // (when each last reported; a track that has stopped reports nothing)
    /** (2026-12-16) Where the cabin's own track is (s), while it plays: the Entities nod to it (CabinEntities.cpp). -1 when silent. */
    static float CabinMusicAt;
    static double CabinMusicStamp;
    static float CabinMusicNow() { const double Ago = FPlatformTime::Seconds() - CabinMusicStamp; return CabinMusicAt >= 0.f && Ago < .5 ? CabinMusicAt + float(Ago) : -1.f; }
    static float FeyLoudNow(int32 I) { return FPlatformTime::Seconds() - FeyLoudAt[I] < .5 ? FeyLoud[I] : 0.f; }
private:
    bool bSmokeTest = false;
    // -ChuckNPCCapture: portraits of each NPC (front, three-quarter, back,
    // face) to Saved/Screenshots/Windows/NPC_*.png, then quit. For art review.
    bool bNPCCapture = false;
    float NPCCaptureTime = 0;
    int32 NPCShot = -1;
    bool bNPCShotTaken = false;
    TWeakObjectPtr<class ACameraActor> NPCCamera;
    void TickNPCCapture(float DeltaSeconds);
    // -ChuckTownPerf: frame and GPU time from fixed views of the haired townsfolk, with and without their hair.
    bool bTownPerf = false;
    float TownPerfTime = 0; int32 TownPerfStep = -1; int32 TownPerfFrames = 0; double TownPerfMs = 0, TownPerfGpu = 0, TownPerfWorst = 0;
    TArray<double> TownPerfSums;
    void TickTownPerf(float DeltaSeconds);
    // -ChuckTownWalk: Chuck walks a tour past every townsperson through his own camera; per-second frame,
    // game-thread, render-thread and GPU times show what limits the frame rate in motion.
    bool bTownWalk = false;
    float TownWalkTime = 0, TownWalkLeg = 0, TownWalkSecond = 0; int32 TownWalkTarget = -1;
    TArray<FVector> TownWalkRoute; TArray<double> TownWalkFrame, TownWalkGame, TownWalkRender, TownWalkGpu;
    double TownWalkSec[6] = {0,0,0,0,0,0}; int32 TownWalkSecFrames = 0, TownWalkHitches = 0;
    void TickTownWalk(float DeltaSeconds);
    // -ChuckPortrait: Chuck standing on the quay in daylight, filmed from fixed angles (face, eyes, neck).
    bool bChuckPortrait = false;
    float PortraitTime = 0; int32 PortraitShot = -1; bool bPortraitTaken = false;
    void TickChuckPortrait(float DeltaSeconds);
    // NPC speech over the music (user 2026-10-06: "make all npc dialogue louder in relation to
    // the music"): while anyone speaks, every score track's volume multiplier eases down to
    // MusicDuckLevel (quickly), and back up once they've finished (slowly). Separate from the
    // tracks' own region fades, which use AdjustVolume/FadeIn.
    TArray<TWeakObjectPtr<class UAudioComponent>> MusicTracks;
    float MusicDuck = 1.f, DuckLowest = 1.f, DuckQuiet = 0.f, DuckLevelNow = .35f;
    // The encounter's track: its place over its loops (from its playback percent).
    TWeakObjectPtr<class UAudioComponent> EncounterTrack;
    TWeakObjectPtr<class UAudioComponent> DesertArrivalTrack, DesertTrack;
    bool bDesertArrived = true;
    float EncounterLast = -1.f, EncounterLength = 0.f;
    int32 EncounterLoops = 0;
    double EncounterPos = 0, EncounterHeardAt = -1;
    int32 MusicRegion = 0;
    bool bDuckRecovered = false;
    // The ship's concertina version (2026-11-02): its loudness by the player, kept apart so the duck can multiply it in.
    TWeakObjectPtr<class UAudioComponent> ConcertinaTrack;
    // The ship storm's two tracks (2026-11-04): ducked less under the gale than the others.
    TArray<TWeakObjectPtr<class UAudioComponent>> StormTracks;
    float ConcertinaNear = 1.f;
    int32 ShipMusicSwitches = 0;
    void UpdateMusicDuck(float DeltaSeconds);
    // -ChuckSmithCapture: the blacksmith at work, a frame every 60 ms from a fixed three-quarter view.
    bool bSmithCapture = false;
    FName FilmTag = TEXT("Blacksmith");   // -ChuckKeeperCapture films the tavern keeper instead
    float SmithCaptureTime = 0, SmithNextFrame = 0;
    int32 SmithFrame = 0;
    void TickSmithCapture(float DeltaSeconds);
    // -ChuckDwarfCapture: Chuck at the dwarf's feet from five directions; the dwarf turns to him (never looking
    // down), two views of each; logs his look and the axe head's clearance from his shoulders.
    bool bDwarfCapture = false;
    float DwarfCaptureTime = 0;
    int32 DwarfShot = -1, DwarfFrame = 0;
    FString TalkCaptureTag;
    void TickDwarfCapture(float DeltaSeconds);
    int32 TestStage = 0;
    float StageTime = 0;
    float MaxJumpZ = 0;
    float MaxAirFootLift = 0;
    void Check(bool Passed, const TCHAR* Description);
    int32 TestFailures = 0;
    int32 GapRuns = 0;
    FVector ProbeFoot[2] = {FVector::ZeroVector,FVector::ZeroVector};
    bool bProbeReady = false;
    bool bProbeLocked[2] = {false,false};
    int32 ProbeEvaluations = -1;
    // Stop/turn locomotion probes (stages 50-53) and frame timing.
    FVector LocoFoot[2] = {FVector::ZeroVector,FVector::ZeroVector};
    bool bLocoLocked[2] = {false,false};
    int32 LocoEvaluations = -1;
    int32 LocoSamples = 0;
    float LocoMaxSlip = 0;
    int32 LocoReleases = 0;
    FVector LocoStart = FVector::ZeroVector;
    FVector LocoPrevious = FVector::ZeroVector;
    float LocoValue = 0;
    bool bLocoFlag = false;
    double PerfFrameMs = 0;
    double PerfGpuMs = 0;
    int32 PerfFrames = 0;
    float CameraMinZ = 0;
    float CameraMaxZ = 0;
    float LookReached = 0;
    float KeySide = 0;
    float KeyJumpSide = 0;
    TArray<TWeakObjectPtr<class AGrassTuft>> TestTufts;
    int32 BreaksBase = 0;
    TWeakObjectPtr<class AClayJar> TestJar;
    int32 PickupsBase = 0;
    int32 CigsBase = 0;
    TWeakObjectPtr<class AEnemyRat> TestRat;
    int32 BitesBase = 0;
    int32 RatHitsBase = 0;
    int32 AstralBase = 0;
    int32 RespawnsBase = 0;
    int32 AstralSeen = 0;
    TWeakObjectPtr<class ADockNPC> Worker;
    TWeakObjectPtr<class ADockNPC> TalkNPC;
    float NearLookDown = 0;
    int32 ScratchBase = 0;
    int32 PoseHumans = 0;
    bool bPoseOK = false;
    int32 TalkSeen = 0;
    int32 StrafeJumpsBase = 0;
    int32 DropHangsBase = 0;
    bool bKeyMeasured = false;
    float SlashMin = 0, SlashMax = 0, SlashSpeed = 0, SlashLeftMin = 0, SlashLeftMax = 0;
    FVector SlashPrevious = FVector::ZeroVector;
    bool bSlashHave = false;
    TArray<float> FlurryStarts;
    TArray<FString> FlurryNames;
    int32 SlashStrikeBase = 0;
    FVector WallStart = FVector::ZeroVector;
    int32 WallRunsBase = 0, WallJumpsBase = 0;
    float WallEnterZ = 0, WallPeakZ = 0, WallEnterAt = -1, WallLeaveAt = -1;
    int32 SlidesBefore = 0, PullUpsBefore = 0;
    // The sewer zombie test.
    float ZombieStartDistance = 0, ZombieClosest = 1e6f, ZombieKillAt = -1;
    bool bZombieWindup = false, bZombieAliveAtEight = false;
    int32 ZombieSanityBefore = 0, ZombieCigarettesBefore = 0, ZombieHitsGiven = 0;
    bool bSlideOnly = false, bZombieOnly = false, bWallSideOnly = false, bPantryOnly = false, bVaultOnly = false;
    // The speed vault tests (on the court pier, with test obstacles).
    TArray<TWeakObjectPtr<AActor>> VaultBlocks;
    int32 VaultSub = 0, VaultsBefore = 0;
    float VaultJumpAt = -1, VaultMaxZ = 0;
    bool bVaultBench = false, bVaultStairs = false, bVaultWalk = false;
    int32 CrateIndex = 0, CratesVaulted = 0;
    // The sprint tests: a full burst on the quay, then a jump out of one.
    bool bSprintOnly = false, bSprintStarted = false, bSprintRefused = false;
    int32 SprintSub = 0;
    float SprintStartAt = -1, SprintEndAt = -1, SprintJumpAt = -1, SprintMaxSpeed = 0, SprintMaxWeight = 0, SprintCooldownSeen = 0;
    FVector SprintLeapFrom = FVector::ZeroVector;
    float SprintLeapRise = 0, SprintLandAt = -1, SprintLeapDistance = 0;
    bool bSprintLeapSeen = false;
    // Stamina carried over a sprint cut short: what's left, how long the refill took, a sprint once full.
    float SprintStaminaLeft = -1, SprintRefillS = -1, SprintRefillFrom = -1;
    bool bSprintRestart = false;
    float SprintStaminaAtJump = -1, SprintLeapsBefore = 0;
    // The roof tests: sprint leaps between the workshop roofs, a house's gable end and eave.
    bool bRoofOnly = false, bRoofFlag = false, bRoofAttic = false;
    int32 RoofSub = 0, RoofPullUpsBefore = 0, RoofScramblesBefore = 0, RoofHangsBefore = 0;
    float RoofJumpAt = -1, RoofMaxZ = 0;
    bool bRoofDown = false, bRoofUp = false, bRoofGable = false, bRoofEave = false;
    // The cheese test: every way back off the pantry's cheese island ends in the sky.
    bool bCheeseOnly = false, bCheeseArrived = false;
    int32 CheeseSub = 0, CheeseBack = 0, CheeseSky = 0, CheeseLeapsBefore = 0, CheeseLeapsFromIsland = 0;
    float CheeseJumpAt = -1, CheeseMaxRunup = 0;
    FString CheeseBackWhere;
    // The pantry tests: the ladder up and down, a fall into a rupture, the jump at the cheese.
    int32 LadderMountsBefore = 0, LadderPullUpsBefore = 0, FallsBefore = 0, RespawnsBefore = 0;
    float LadderTopZ = -1e6f, PantryJumpAt = -1, IslandClosest = 1e6f;
    bool bLadderSeen = false, bLadderUp = false, bLadderDown = false, bRiftDeath = false, bReachedIsland = false;
    // The side wall run test (in a narrow stretch of the sewer).
    FVector SideStart = FVector::ZeroVector; FRotator SideFacing = FRotator::ZeroRotator;
    int32 SideSub = 0, SideRunsBefore = 0, SideClimbsBefore = 0, SideRunsAtWalk = 0;
    float SideJumpAt = -1, SideTravel = 0, SideRise = 0, SideAngle = 0;
    bool bSideRan = false, bSideInSewer = false;
    bool bWallLanded = false;
    TArray<int32> WallSides;
    int32 HangsBase = 0, PullUpsBase = 0, MantlesBase = 0;
    float HangAt = -1, HangZ = 0, HangZ2 = 0;
    bool bStillHanging = false;
    float ShimmyX0 = 0, ShimmyX1 = 0, ShimmyZ0 = 0, ShimmyZ1 = 0, CameraYawAtHang = 0;
    int32 InnerBase = 0, OuterBase = 0, RollsBase = 0;
    float CornerYaw = 999, CornerAt = 0;
    TArray<float> ChimneyCamYaws;
    bool bSideEntry = false;
    FString PrevGait;
    void ProbeLockedPaws(class AChuckCharacter* Chuck,float DeltaSeconds);
    int32 ProbeSamples = 0;
    double ProbeSlip = 0;
    float ProbeMaxSpeed = 0;
    float ProbeReachExcess = 0;
    int32 MotionFrame = 0;
    bool bMotionJump = false;
};

UCLASS()
class CHUCK3D_API ADockHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void DrawHUD() override;
    /** (Tests) this line now, and how the lines drawn so far fitted. */
    void ShowTutorialLine(const FString& Line) {bTutorialForced=true;TutorialLine=Line;}
    int32 TutorialMisfits=0,TutorialDrawn=0;
    void ReviewTutorial(uint32 Suppressed) {Tutorial=FDockTutorial();Tutorial.Seen=Suppressed;TutorialLine.Reset();TutorialReviewLine.Reset();}
private:
    FDockTutorial Tutorial;
    FString TutorialLine,TutorialReviewLine;
    void UpdateTutorial();
    FChuckTips Tips;   // (2027-01-01) the help past the first lessons
    bool bTutorialForced=false;
    void DrawTutorial();
    TSharedPtr<class SWidget> MenuWidget;
    TMap<FString,TWeakPtr<class SButton>> MenuButtons;
    FString MenuTestPoint;
    int32 MenuTestStage = 0, MenuTestFailures = 0;
    int32 MenuTestFalls = 0, MenuTestRespawns = 0;
    double MenuTestNext = 0;
    bool bMenuShot = false;
    int32 MenuShotPage = 0;
    TWeakObjectPtr<UWorld> MenuTestWorld;
    void ShowTitleMenu();
    /** The title (Checkpoints false), or the dev checkpoints' first page. */
    void ShowMenu(bool Checkpoints);
    /** (2026-12-03, the user: "make dev checkpoints able to show full titles of load points, have multiple screens") The dev
     *  checkpoints by region, a page at a time, in columns wide enough for their whole names; the pages' names across the top. */
    void ShowCheckpoints(int32 Page);
    /** (2026-12-03, the user) The Options page, from the title or the pause menu: the tutorial text, the subtitles and the
     *  gold guide lights on or off, the music's and the game's volume (ChuckSettings). */
    void ShowOptions(bool bFromPause);
    /** The menu's frame: Rows filled by the caller; Shade dark behind it (the title: a fall-off from the left only). */
    TSharedRef<class SVerticalBox> BeginMenu(bool bTitleLayout, float Width, float Shade);
    void EndMenu(bool bUIOnly);
    /** A menu entry (its key in MenuButtons; Label may change, e.g. a setting's On/Off). */
    TSharedRef<class SButton> MenuEntry(const FString& Key, TAttribute<FText> Label, TFunction<FReply()> Action, int32 Size, bool bLeft);
    /** (2026-12-03) The title screen's scene: a slow camera over the docks at the start, the world held still behind it,
     *  and the title music (SW_Title, when the user's track is in). Left by any start. */
    void BeginTitleScene();
    void LeaveTitle();
    void TickTitleScene(float DeltaSeconds);
    /** Any start from the title: where the world is still the one just opened, or already stands at Point, in place; else in fresh
     *  docks (the level loaded again), since a region entered for the title has changed them. */
    bool StartFromTitle(const FString& Point);
    /** -TitleTest=<checkpoint>: a save there, the title as it comes up, then -TitleThen=<Continue|NewGame> (TickTitleTest). */
    void TickTitleTest();
    void Hush(bool bOn);
    FString TitlePoint;                        // the checkpoint the title's world stands at ("Waterdeep": as opened)
    enum class ETitle : uint8 { Dark, Settle, Held } TitleStage = ETitle::Dark;
    int32 TitleFrames = 0; float TitleCover = 1.f, TitleSettle = 0.f; bool bTitleHushed = false;
    FVector TitleAt = FVector::ZeroVector, TitleWay = FVector::ZeroVector; float TitleSpot[5] = {0.f, 0.f, 0.f, 0.f, 0.f}; bool bTitleLean = false;
    TSharedPtr<class SWidget> TitleCoverWidget;
    TWeakObjectPtr<class ACameraActor> TitleCamera;
    float TitleClock = 0.f;
    bool bTitleScene = false;
    UPROPERTY() class UAudioComponent* TitleMusic = nullptr;
    UPROPERTY() class UTexture2D* TitleShade = nullptr;
    TSharedPtr<struct FSlateBrush> TitleShadeBrush;
    TSharedPtr<class SVerticalBox> MenuRows;
    TWeakPtr<class SButton> MenuFirst;
    int32 CheckpointPage = 0;
    /** The pause menu (user 2026-11-13): Esc or the gamepad's Start, outside cutscenes. Resume, Save Game,
     *  Options (2026-12-03), Quit Game. */
    void ShowPause();
    void ClosePause();
    bool CanPause() const;
    bool bPauseOpen = false;
    TSharedPtr<class STextBlock> PauseStatus;
    FString PauseTestPoint;
    int32 PauseTestStage = 0, PauseTestFailures = 0;
    double PauseTestNext = 0;
    void TickPauseTest();
    /** The stamina ring under the cigarette count (user 2026-10-08). */
    void DrawStamina(const class AChuckCharacter* Chuck, float Px, float Top);
    UPROPERTY() class UTexture2D* StaminaEmblem = nullptr;
    FString SubtitleReviewLine;
    UPROPERTY() class UFont* SubtitleFont = nullptr;
    /** (2026-11-18) The Pit Fiend's lines in the user's Infernal script (Tools/build_infernal_script.py): its glyphs centred
     *  above Bottom, wrapped; false if the script is not there (the text is drawn instead). */
    bool DrawInfernalLine(const FString& Line, float UiScale, float Bottom);
    UPROPERTY() class UTexture2D* InfernalScript = nullptr;
};
