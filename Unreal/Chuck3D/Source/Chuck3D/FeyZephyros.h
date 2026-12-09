#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChuckBonePose.h"
#include "FeyZephyros.generated.h"

class UPoseableMeshComponent;
class UCapsuleComponent;
class UInstancedStaticMeshComponent;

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
    /** (2026-12-08, the throw: docs/regions/CITY.md) The city scene (ACityThrow) takes him over: he scoops Chuck onto his palm,
     *  straightens, turns to the window (world) and flings him out through it underarm, on ACityThrow's beats. */
    void BeginThrow(const FVector& WindowWorld);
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
    struct FPuff { FVector L = FVector::ZeroVector, V = FVector::ZeroVector; float Age = 0, Life = 4, Size0 = .5f, Size1 = 1.f, Frame = 0, Rate = 3, Spin = 0, SpinRate = 0, Peak = .3f; bool bBeard = false; };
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
    float BeardTilt = 0.f;           // degrees the hang turned it from the head's frame (for the test)

    void Think(float Dt);
    void Animate(float Dt);

    FChuckBonePose Pose;
    enum { BPelvis, BSpine1, BSpine2, BSpine3, BNeck, BHead, BUpL, BUpR, BLoL, BLoR, BHandL, BHandR, BThighL, BThighR, BCalfL, BCalfR, BFootL, BFootR,
        BIndexL, BIndexR, BMiddleL, BMiddleR, BPinkyL, BPinkyR, BCount };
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
    int32 LinesSpoken = 0, Notices = 0, LastLine = -1;
};
