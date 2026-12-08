#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChuckBonePose.h"
#include "FeyZephyros.generated.h"

class UPoseableMeshComponent;
class UCapsuleComponent;

/**
 * Zephyros, the cloud giant, in his study (Claude, 2026-12-06; docs/regions/ZEPHYROS-TOWER.md slice 2, the user's
 * specification): 24 ft tall (measured in world space), a kit human (SourceAssets/NPCs/Fey/trio.json FeyZephyros: bald,
 * a long white beard, purple robes with gold), posed here in code (FChuckBonePose).
 *
 * He stands bent over his desk, hands on it, studying, now and then straightening to think. When Chuck comes near on the
 * study's floor he notices: turns to him, bends down low with his right hand held open, palm up, and speaks the 2D game's
 * first panels (CHUCK-game data/dialogue/zephyros.json; subtitles: no recording yet): "Hello little friend!", "...",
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

    enum class EState : uint8 { Work, Notice, Return };
    EState GetState() const { return State; }
    const TCHAR* GetStateName() const;
    bool HasRig() const { return Pose.bReady; }
    /** His height, the top of his head over his feet (world cm), at rest. */
    float GetHeight() const { return Height; }
    float GetKneel() const { return Kneel; }
    int32 GetLinesSpoken() const { return LinesSpoken; }
    int32 GetNotices() const { return Notices; }
    /** His right hand (world), and how far it is from Chuck. */
    FVector GetHand() const;
    /** His head (world). */
    FVector GetHead() const;
    /** How near Chuck must come on the study's floor (from his feet) to be noticed, and how far to be let go. */
    static constexpr float NoticeR = 650.f;
    static constexpr float ReleaseR = 1100.f;
    static constexpr float TargetHeight = 731.5f;   // 24 ft

private:
    UPROPERTY() USceneComponent* Root = nullptr;
    UPROPERTY() UPoseableMeshComponent* Body = nullptr;
    UPROPERTY() UCapsuleComponent* Block = nullptr;
    UPROPERTY() TArray<class UGroomComponent*> Grooms;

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
    float Kneel = 0.f, Reach = 0.f, Think_ = 0.f, NextThink = 12.f, ThinkClock = 99.f, Excite = 0.f;
    FVector LookAt = FVector::ZeroVector, LookGoal = FVector::ZeroVector, ReachGoal = FVector::ZeroVector;   // component space
    bool bSpoken = false;
    int32 LinesSpoken = 0, Notices = 0, LastLine = -1;
};
