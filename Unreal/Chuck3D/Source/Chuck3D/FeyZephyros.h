#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChuckBonePose.h"
#include "FeyZephyros.generated.h"

class UPoseableMeshComponent;
class UCapsuleComponent;
class UInstancedStaticMeshComponent;
class UAudioComponent;

/**
 * Zephyros, the cloud giant, in his study (Claude, 2026-12-06; docs/regions/ZEPHYROS-TOWER.md slice 2, the user's
 * specification): 24 ft tall (measured in world space), a kit human (SourceAssets/NPCs/Fey/trio.json FeyZephyros: bald,
 * a long white beard, purple robes with gold), posed here in code (FChuckBonePose).
 *
 * He stands bent over his desk, hands on it, studying, now and then straightening to think. (2026-12-07, the user) He pays
 * Chuck no heed on the floor; only when Chuck is up on his desk (from the vortex) does he notice: turns to him, bends down over
 * the desk with his right hand held open, palm up, beside him, and speaks the 2D game's first panels (CHUCK-game data/dialogue/zephyros.json; subtitles: no recording yet): "Hello little friend!", "...",
 * "Yes... YES!". When Chuck goes he straightens and turns back to his work. He speaks once a visit; after that he still
 * bends and offers his hand.
 *
 * (2026-12-29, the user's recordings) Until he notices Chuck he mutters over his work, one recording, a pause, the other, a
 * pause, round again, heard in the study and faintly up and down the vortex. Chuck landing on the desk starts the scene
 * (ACityThrow): he scoops him up, straightens, turns into the room and speaks to him on his palm (SceneBeats in
 * FeyZephyros.cpp: what his free hand, head and back do to each sentence; his jaw goes by the voice's loudness), then rises
 * off the floor level with the great window, closes his fingers round him and throws him overarm. Under the life trials
 * (ThrowsChuck false) he only notices, as before.
 */
UCLASS()
class CHUCK3D_API AFeyZephyros : public AActor
{
    GENERATED_BODY()
public:
    AFeyZephyros();
    /** At his desk: his feet (world), the way he faces it, and the middle of the desk's top (world). */
    void Init(const FVector& Feet, float Yaw, const FVector& DeskTop);
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    /** What he is saying now, for the HUD's subtitles. */
    static bool GetSubtitle(FString& Speaker, FString& Text);
    /** Whether he is speaking where Chuck can hear him (the music goes down under it). */
    static bool IsHeard();
    /** Tests: the mutters begun, the one playing (0, 1; -1 none), his jaw's widest. */
    int32 GetMutters() const { return Mutters; }
    int32 GetMutter() const { return MutterAt >= 0.f ? Mutter : -1; }
    float GetWidestJaw() const { return JawWidest; }
    float GetHover() const { return Hover; }

    enum class EState : uint8 { Work, Notice, Return, Throw };
    EState GetState() const { return State; }
    const TCHAR* GetStateName() const;
    bool HasRig() const { return Pose.bReady; }
    /** His height, the top of his head over his feet (world cm), at rest. */
    float GetHeight() const { return Height; }
    float GetKneel() const { return Kneel; }
    int32 GetLinesSpoken() const { return LinesSpoken; }
    int32 GetNotices() const { return Notices; }
    /** The cloud on his head and in his beard: puffs drawn now (hair, beard). */
    int32 GetHairPuffs() const { return HairPuffs; }
    int32 GetBeardPuffs() const { return BeardPuffs; }
    /** His right hand (world), and how far it is from Chuck. */
    FVector GetHand() const;
    /** His head (world). */
    FVector GetHead() const;
    // How far the beard's lower end hangs in front of his upper back bone, along his front (cm, world; > 0 is clear of his body).
    float GetBeardClear() const;
    float GetBeardTilt() const { return BeardTilt; }
    /** (2026-12-08; 2026-12-29) The scene (ACityThrow) takes him over, toward the window (world), and from then on moves him
     *  itself: Drive, once a frame before it places Chuck in his hand, T its clock. */
    void BeginThrow(const FVector& WindowWorld);
    void Drive(float T, float Dt);
    /** His voice in the scene, from Seconds in; and an end to it. */
    void SpeakScene(float Seconds);
    void Hush(float Fade = .2f);
    /** Where Chuck is in his hand: standing on the palm (Grip 0) to closed in the fingers (1). */
    FTransform Hold(float HalfHeight) const;
    float GetGrip() const { return Grip; }
    /** The middle of his face (world); his feet, and the way he faces now. */
    FVector GetFace() const;
    FVector GetFeet() const { return GetActorLocation(); }
    float GetYaw() const { return Yaw; }
    /** The middle of his right palm's face (world) and the way it faces. False before his rig is ready. */
    bool GetPalm(FVector& At, FVector& Up) const;
    /** Whether he flings Chuck onward once his lines are said (off in the Feywild's life trials, which go on to the shelf). */
    static bool ThrowsChuck();
    /** How far off the desk's top (cm) Chuck may be and still be his (a hop, the edge). */
    static constexpr float DeskMargin = 30.f;
    static constexpr float TargetHeight = 914.4f;   // 30 ft (2026-12-07, the user: "a bit too small"; was 24 ft)

private:
    UPROPERTY() USceneComponent* Root = nullptr;
    UPROPERTY() UPoseableMeshComponent* Body = nullptr;
    UPROPERTY() UCapsuleComponent* Block = nullptr;
    UPROPERTY() TArray<class UGroomComponent*> Grooms;
    // (2026-12-07, the user's reference: "fog/cloud making head hair (in a receding hairline position)", and fog with the beard)
    // Soft billows of the CC0 WispySmoke flipbook (M_FeySporeCloud, as AFeySpores), on camera-facing quads, rising off the back and
    // sides of his head and drifting down his beard, kept in his head's frame so they follow it.
    UPROPERTY() UInstancedStaticMeshComponent* Mist = nullptr;
    struct FPuff { FVector L = FVector::ZeroVector, V = FVector::ZeroVector; float Age = 0, Life = 4, Size0 = .5f, Size1 = 1.f, Frame = 0, Rate = 3, Spin = 0, SpinRate = 0, Peak = .3f; bool bBeard = false; bool bUnder = false; };   // (bUnder: the cloud gathering under his feet; L, V and sizes in world cm)
    TArray<FPuff> Puffs;
    float HairCarry = 0.f, BeardCarry = 0.f;
    int32 HairPuffs = 0, BeardPuffs = 0;
    FRandomStream MistRand;
    void UpdateMist(float Dt);
    // (2026-12-08, the user: the beard stuck through his back when he bent) The beard hangs from his chin, not rigid on the head.
    void HangBeard();
    TArray<FTransform> BeardRest;   // each beard groom's rest transform relative to its bone
    TArray<FName> BeardBone;
    TArray<FVector> BeardPivot;     // its chin root, in its own (mesh rest) space
    FQuat BeardHang = FQuat::Identity; FVector BeardAt = FVector::ZeroVector;   // this frame's hanging turn and its pivot (world)
    FVector BeardDir = FVector::ZeroVector;   // the way it hangs (world)
    // (2026-12-31, the user: "zephyros's hands and beard and body sometimes intersect in wrong ways") His trunk as rows of ovals,
    // each carried by its bone; the beard lies out over them, and the hands keep off them, his head and the beard.
    float BeardAside = 0.f;                    // and to one side, pushed by his right hand passing
    float BeardOut = 7.f;                      // degrees the beard hangs out from straight down
    FVector HandWay[2] = {FVector::ZeroVector, FVector::ZeroVector};   // each hand, wrist to fingers, last frame (component space)
    FVector KeepOff(int32 S, const FVector& Wrist) const;
    int32 TrunkBone(float Z) const;
    void AuditClip(float Dt);                  // -ChuckZephyrosClip (ZephyrosClip.cpp)
    float BeardTilt = 0.f;           // degrees the hang turned it from the head's frame (for the test)

    void Think(float Dt);
    void Animate(float Dt);

    FChuckBonePose Pose;
    enum { BPelvis, BSpine1, BSpine2, BSpine3, BNeck, BHead, BUpL, BUpR, BLoL, BLoR, BHandL, BHandR, BThighL, BThighR, BCalfL, BCalfR, BFootL, BFootR,
        BIndexL, BIndexR, BMiddleL, BMiddleR, BPinkyL, BPinkyR, BJaw, BLidL, BLidR, BBrowL, BBrowR, BCount };
    int32 Bone[BCount];
    FVector Fw = FVector::ForwardVector;      // component space: his front
    FVector Out[2];                            // each arm's outward side (left, right)
    FVector Palm[2];                           // each palm's rest normal (component space); zero if no fingers
    float Scale = 4.1f, Height = 0.f;

    EState State = EState::Work;
    FVector Feet = FVector::ZeroVector, DeskEdge = FVector::ZeroVector;   // world
    float HomeYaw = 0.f, Yaw = 0.f;
    float Clock = 0.f, StateClock = 0.f, AwayClock = 0.f, TalkClock = -1.f;
    float Low = 1.f;                           // how low he bends for Chuck (1: to the floor; less: to the desk)
    float Kneel = 0.f, Reach = 0.f, Think_ = 0.f, NextThink = 12.f, ThinkClock = 99.f, Excite = 0.f;
    FVector LookAt = FVector::ZeroVector, LookGoal = FVector::ZeroVector, ReachGoal = FVector::ZeroVector;   // component space
    bool bSpoken = false;
    // the throw (EState::Throw): its clock, the window, Chuck's feet on the desk when it began; how upright he stands
    float ThrowClock = 0.f, Upright = 0.f;
    FVector ThrowWindow = FVector::ZeroVector, ThrowFrom = FVector::ZeroVector;
    void ThinkThrow(float Dt);
    // (2026-12-29) Muttering, and speaking.
    UPROPERTY() UAudioComponent* Voice = nullptr;
    int32 Mutter = -1, Mutters = 0;
    float MutterAt = -1.f, MutterWait = 2.5f;
    bool bHeard = false;                       // Chuck near enough to read what he mutters
    void ThinkMutter(float Dt);
    float SceneSpeech = -1.f;                  // how far into the scene's recording (s)
    float Jaw = 0.f, JawWidest = 0.f, Brow = 0.f, Blink = 0.f, NextBlink = 3.f;
    void ThinkFace(float Dt);
    // The scene's pose, on top of the work's: every channel eased to its goal (Ch, ChV its rate), then the throw's own curves.
    enum { CLean, CTwist, CHips, CTilt, CNod, CTurn, CBrow, CLx, CLy, CLz, CLPalm, CLFist, CLPoint, CRx, CRy, CRz, CChannels };
    float Ch[CChannels] = {}, ChV[CChannels] = {};
    float Hover = 0.f, HoverLegs = 0.f, Grip = 0.f, Overarm = 0.f, Cock = 0.f;
    FVector LegOff[2] = {FVector::ZeroVector, FVector::ZeroVector};   // each foot off its place (his forward, right, up; cm)
    FVector Stand = FVector::ZeroVector;       // how far he has stepped from his desk (world)
    bool bDriven = false;
    struct FFinger { int32 Bone; int32 Side; int32 Digit; int32 Joint; };
    TArray<FFinger> Fingers;                   // digit 0 the thumb, 1 the forefinger .. 4
    TArray<int32> FingerOf;                    // bone -> Fingers
    FVector Thumb[2];                          // each hand's thumb side (rest, component space)
    float CloudCarry = 0.f;
    int32 LinesSpoken = 0, Notices = 0, LastLine = -1;
};
