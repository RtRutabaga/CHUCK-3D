#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "ChuckAnimInstance.generated.h"

class UAnimSequence;

/**
 * Per-frame request written by AChuckCharacter on the game thread and copied
 * to the proxy in PreUpdate. Clip B is cross-faded over clip A by WeightB. A
 * positive period marks a looping clip; the proxy interpolates the gap between
 * its last key and the first so loops have no held frame.
 * Foot index 0 = _L, 1 = _R.
 */
struct FChuckAnimParams
{
    UAnimSequence* ClipA = nullptr;
    float TimeA = 0.f;
    float PeriodA = 0.f;
    /** Sample left/right mirrored (e.g. WalkStop from the right-planted half stride). */
    bool bMirrorA = false;
    UAnimSequence* ClipB = nullptr;
    float TimeB = 0.f;
    float PeriodB = 0.f;
    bool bMirrorB = false;
    float WeightB = 0.f;
    /** B is the pose shown when this fade began (a fade started while another was under way: 2026-11-12, the squiggle).
     *  A new SnapshotSerial captures it. */
    bool bSnapshotB = false;
    int32 SnapshotSerial = 0;
    /** Speed layer on the WalkLoop sample (A or B): RunLoop blended in by WeightRun (saunter -> run). */
    UAnimSequence* ClipRun = nullptr;
    float TimeRun = 0.f;
    float PeriodRun = 0.f;
    float WeightRun = 0.f;
    /** Over the run layer: the four-legged SprintLoop by WeightSprint (same phase). */
    UAnimSequence* ClipSprint = nullptr;
    float TimeSprint = 0.f;
    float PeriodSprint = 0.f;
    float WeightSprint = 0.f;
    bool bRunOnA = false;
    bool bRunOnB = false;
    /** Upper-body layers (the spine_01 subtree) over everything above, in
     *  order: a fading previous slash, then the current one. */
    UAnimSequence* ClipUpper[2] = {nullptr, nullptr};
    float TimeUpper[2] = {0.f, 0.f};
    float WeightUpper[2] = {0.f, 0.f};

    /** Paw is in stance: its ball is locked in world space from the moment stance begins. */
    bool bStance[2] = {false, false};
    /** Standing: a locked paw that drifts from its animated place takes a short settle step. */
    bool bAllowSettle = false;
    /** Traced ground under each paw relative to the mesh origin (cm). */
    float GroundOffset[2] = {0.f, 0.f};
    /** Pelvis correction (cm, <= 0) so a paw on lower ground stays reachable. */
    float PelvisOffset = 0.f;
    bool bFootIK = false;
    /** (2026-12-25) How far moving ground has carried him in all (world, cm): planted paws go with it. */
    FVector Carried = FVector::ZeroVector;
    /** In a zombie's grip (ChuckAnimInstance.cpp): the struggle over the clip by HeldWeight,
     *  HeldTime into it; HeldBite s since the bite (<0 before); HeldLimp 0..1 after it. */
    float HeldWeight = 0.f;
    float HeldTime = 0.f;
    float HeldBite = -1.f;
    float HeldLimp = 0.f;
    /** (2026-12-13) In a big animal's jaws, lying across them: the slack body's shake by ShakeWeight. ShakeWhip: how far
     *  (degrees, about the world vertical, which lies along the component's Y here) the ends trail the head's turn;
     *  ShakeTime s into the hold. HeldLimp as above. */
    float ShakeWeight = 0.f;
    float ShakeWhip = 0.f;
    float ShakeTime = 0.f;
    /** (2026-12-23) The desert's wind on him: how strong (0..1), the way it blows (component space), its clock: his ears stream with it. */
    float WindWeight = 0.f;
    FVector WindDir = FVector::ForwardVector;
    float WindTime = 0.f;
    /** Hanging under a board (the bridge's planks): ears laid flat back and the chin lifted, by this weight. */
    float DuckWeight = 0.f;
    /** And the head held near level against the swing's body pitch (degrees, + nose down), already weighted. */
    float DuckLevel = 0.f;
    /** (2026-12-12) On the tricycle: each forepaw closed over a grip (component space: the two grips' centres, the bar's
     *  forward and up as it steers), by GripWeight. */
    float GripWeight = 0.f;
    FVector GripCS[2] = {FVector::ZeroVector, FVector::ZeroVector};
    FVector GripFwdCS = FVector::XAxisVector, GripUpCS = FVector::ZAxisVector;
};

/** Measured output of the last evaluation, for tests and captures. */
struct FChuckAnimResult
{
    FVector BallWorld[2] = {FVector::ZeroVector, FVector::ZeroVector};
    float LockAlpha[2] = {0.f, 0.f};
    /** Distance the solved hock misses its IK effector by (0 when reachable). */
    float Shortfall[2] = {0.f, 0.f};
    float GripMiss[2] = {0.f, 0.f};   // (2026-12-12) on the tricycle: each paw's knuckles from where they should be (cm)
    bool bSettling[2] = {false, false};
    /** Stance locks dropped because a paw was pulled out of reach (cumulative). */
    int32 Releases = 0;
    int32 Evaluations = 0;
    float TailTwist = 0.f;   // the most twist taken off a tail bone so far (degrees; 2026-11-12)
    int32 TailClamps = 0;    // tail bone turns held back to the tail's rate this run (2026-11-12, the squiggle)
};

struct FChuckAnimProxy : public FAnimInstanceProxy
{
    FChuckAnimProxy() = default;
    explicit FChuckAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
    virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
    virtual bool Evaluate(FPoseContext& Output) override;

    FChuckAnimParams Params;
    FChuckAnimResult Result;
private:
    struct FFootLock
    {
        bool bLocked = false;
        bool bReleased = false;   // lock dropped mid-stance; wait for the next stance
        float Alpha = 0.f;
        FVector World = FVector::ZeroVector;
        float Settle = -1.f;      // settle step progress 0..1, negative when idle
        FVector SettleStart = FVector::ZeroVector;
    };
    FFootLock Locks[2];
    FVector CarriedSeen = FVector::ZeroVector;
    float DeltaTime = 0.f;
    TArray<FQuat> TailPrev; bool bTailPrevValid = false;   // the tail's last pose (its turn rate)
    TArray<FTransform> LastLocal, SnapshotLocal; int32 SnapshotTaken = 0;   // the cross-faded pose last shown, and the fade's snapshot
    bool bHasResult = false;
    // _L/_R mirror map for the current required bones.
    TArray<FCompactPoseBoneIndex> MirrorBones;
    TCustomBoneIndexArray<FQuat, FCompactPoseBoneIndex> MirrorRefRotations;
    uint16 MirrorSerial = 0;
    // spine_01 subtree for upper-body layers.
    TArray<bool> UpperMask;
    uint16 UpperSerial = 0;
    void BlendUpper(FPoseContext& Output, UAnimSequence* Clip, float Time, float Weight);
    void Sample(UAnimSequence* Clip, float Time, float Period, bool bMirror, FPoseContext& Out);
    void Mirror(FCompactPose& Pose);
};

/**
 * Native (graph-free) animation instance for the v1 rig. Pose generation is
 * reviewable C++ instead of a binary Animation Blueprint: clip sampling and
 * cross-fades, then per-leg two-bone IK for ground height, stance locking and
 * settle steps. See docs/RIG-CONTRACT-V1.md.
 */
UCLASS(Transient, NotBlueprintable)
class CHUCK3D_API UChuckAnimInstance : public UAnimInstance
{
    GENERATED_BODY()
public:
    FChuckAnimParams Params;
    /** Blocks until any running evaluation finishes. */
    FChuckAnimResult GetResult() { return GetProxyOnGameThread<FChuckAnimProxy>().Result; }
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FChuckAnimProxy(this); }
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override { delete static_cast<FChuckAnimProxy*>(InProxy); }
};
