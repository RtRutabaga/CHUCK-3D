#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FeyAscension.generated.h"

class AChuckCharacter;
class ACameraActor;
class UAudioComponent;

/**
 * The Ascension (Claude, 2026-11-30; docs/regions/ZEPHYROS-TOWER.md, slice 1). Rebuilt twice the same day to the user's
 * direction: first walking, a jolt, the stair retracting until his step is the last, then pulling him up; then (third round)
 * "I don't want to see clouds falling away ... skip to him up close with the cloud platform he's on as the end of the
 * staircase ... the very top-most clouds disappearing out of sight ... more cinematic too with some swans flying by". So the
 * stair, once his step is its last, lifts and turns as one spiral about the tower's axis, its top going up into the tower's
 * cloud step by step; nothing is seen to vanish (the steps behind him go at a cut, those above inside the cloud). Cut to the
 * user's own track (SW_ZephyrosAscension), its first 91 s:
 *  Foot      0    low behind him as he walks onto the first treads, the stair winding up ahead;
 *  Climb     8    beside him a little way up, still walking;
 *  Lurch    15.5  toward him: at 19 s (the music's swell) the treads jolt, he braces and looks back;
 *  Last     22    (cut) close: his step is now the stair's end, the courtyard open below it;
 *  Catch    28    (the music's hit) from the heart's side: the stair lifts and turns, him on its end;
 *  Lift     33    beside him rising, the hedges sinking;
 *  Reel     41    far and wide: the spiral rising, its top in the tower's cloud; swans cross near the camera;
 *  Look     50    close on him high up, looking back and forth; swans fly past behind him;
 *  Over     58    high behind him, the Feywild far below, swans beneath;
 *  Ahead    66    from inside the spiral: he rides on, its turns rising above him into the cloud;
 *  Loom     72    from far out under the tower's cloud, swans crossing;
 *  Draw     77.5  (the music's new section) the 2D game's side view: the stair drawn up into the tower's cloud, him with it;
 *  Arrive   83    from beyond the platform's mouth: his step rises out of the cloud there and swells into a cloud platform;
 *                 he turns to the tower and steps onto the stone toward the doors.
 * The Feywild's music is faded out at the start and comes back after. No control; Esc skips to the end.
 */
UCLASS()
class CHUCK3D_API AFeyAscension : public AActor
{
    GENERATED_BODY()
public:
    AFeyAscension();
    virtual void Tick(float DeltaSeconds) override;
    static AFeyAscension* Start(AChuckCharacter* Chuck);
    void Skip();
    float GetClock() const { return Clock; }
    const TCHAR* GetShot() const;
    float GetStep() const { return StepNow; }
    float GetLift() const { return LiftNow; }
    bool IsMusicPlaying() const;
    // The shots' starts (s) and the end.
    static constexpr float Climb = 8.f;
    static constexpr float Lurch = 15.5f;
    static constexpr float JoltAt = 19.f;
    static constexpr float Last = 22.f;
    static constexpr float Catch = 28.f;
    static constexpr float Lift = 33.f;
    static constexpr float Reel = 41.f;
    static constexpr float Look = 50.f;
    static constexpr float Over = 58.f;
    static constexpr float Ahead = 66.f;
    static constexpr float Loom = 72.f;
    static constexpr float Draw = 77.5f;
    static constexpr float Arrive = 83.f;
    static constexpr float Docked = 86.f;
    static constexpr float StepOff = 88.f;
    static constexpr float End = 91.f;
    static int32 Started;
    static int32 Finished;
    static int32 Skipped;
    /** The step he stands on at scene time T. */
    static float StepAt(float T);
    /** How far the stair has been lifted (cm) at scene time T; it turns with it (rad). */
    static float LiftAt(float T);
    static float TurnOf(float Lifted) { return Lifted / 2500.f; }
    static int32 HisStep();
private:
    TWeakObjectPtr<AChuckCharacter> Chuck;
    UPROPERTY() ACameraActor* Camera = nullptr;
    UPROPERTY() UAudioComponent* Music = nullptr;
    UPROPERTY() TArray<USceneComponent*> Swans;
    UPROPERTY() TArray<USceneComponent*> SwanWings;   // (right, left, per swan: the arms)
    UPROPERTY() TArray<USceneComponent*> SwanHands;   // (right, left, per swan)
    float Clock = 0, SkipAt = 0, StepNow = 0, LiftNow = 0, Yaw = 0, Jolt = 0;
    const TCHAR* LastShot = nullptr;
    bool bSkipping = false, bFinished = false, bBraced = false, bCaught = false, bFaded = false;
    FVector WalkFrom = FVector::ZeroVector, WalkTo = FVector::ZeroVector;   // (local) off his cloud onto the platform
    FVector Feet = FVector::ZeroVector;                                     // (local) where his feet are now
    void UpdateStair(bool bCut);
    void UpdateSwans();
    void UpdateChuck(float DeltaSeconds);
    void UpdateCamera();
    void Aim(const FVector& FromLocal, const FVector& AtLocal, float FocalMM);
    void Finish();
};
