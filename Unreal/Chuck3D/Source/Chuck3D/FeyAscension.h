#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FeyAscension.generated.h"

class AChuckCharacter;
class ACameraActor;
class UAudioComponent;

/**
 * The Ascension (Claude, 2026-11-30; docs/regions/ZEPHYROS-TOWER.md, slice 1; rebuilt the same day to the user's direction:
 * "first the cut scene shows chuck walking ... then movement of the cloud steps and his reaction to the sudden movement, then
 * the cloud stair spiral begins retracting and when it catches up to him ... the cloud step hes on is the last step, and the
 * spiral retracts upward in a way that also pulls him upward ... when he arrives at the tower he's standing on a cloud platform
 * at the top"). Cut to the user's own track (SW_ZephyrosAscension), its first 91 s:
 *  Foot      0    low behind him as he walks onto the first treads, the stair winding up ahead;
 *  Climb     8    beside him a little way up, still walking, the courtyard below;
 *  Lurch    15.5  toward him: at 19 s (the music's swell) the treads jolt, he braces and looks back;
 *  Unravel  22    wide from the courtyard: the stair drawn up from its foot, part by part, toward him;
 *  Brink    26    over his shoulder: it reaches the step behind him; his step is the last;
 *  Catch    28    (the music's hit) low, outside: his step lifts away up the spiral, him on it;
 *  Lift     33    beside him, riding up, the hedges sinking;
 *  Reel     41    far and wide: the white band reeling up into the sky, a speck at its end;
 *  Look     50    close on him high up, looking back and forth;
 *  Over     58    high behind him, the Feywild far below;
 *  Ahead    66    from out to the side, the stair winding up beyond him into the tower's cloud;
 *  Loom     72    from under the tower's cloud, the tower above;
 *  Draw     77.5  (the music's new section) the 2D game's side view, the tower on its cloud, the stair drawing in;
 *  Arrive   83    from beyond the platform's mouth: his step rises past its wall and swells into a cloud platform; he turns
 *                 to the tower and steps onto the stone toward the doors.
 * No control; Esc skips to the end.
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
    float GetFront() const { return Front; }
    bool IsMusicPlaying() const;
    // The shots' starts (s) and the end.
    static constexpr float Climb = 8.f;
    static constexpr float Lurch = 15.5f;
    static constexpr float JoltAt = 19.f;
    static constexpr float Unravel = 22.f;
    static constexpr float Brink = 26.f;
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
    /** How far the stair is drawn up from its foot at scene time T, given his step S (< 0: not at all). */
    static float FrontAt(float T, float S);
private:
    TWeakObjectPtr<AChuckCharacter> Chuck;
    UPROPERTY() ACameraActor* Camera = nullptr;
    UPROPERTY() UAudioComponent* Music = nullptr;
    float Clock = 0, SkipAt = 0, StepNow = 0, Front = -1, Yaw = 0, Jolt = 0;
    bool bSkipping = false, bFinished = false, bBraced = false, bCaught = false, bFaded = false;
    FVector WalkFrom = FVector::ZeroVector, WalkTo = FVector::ZeroVector;   // (local) off his cloud onto the platform
    FVector Feet = FVector::ZeroVector;                                     // (local) where his feet are now
    void UpdateStair();
    void UpdateChuck(float DeltaSeconds);
    void UpdateCamera();
    void Aim(const FVector& FromLocal, const FVector& AtLocal, float FocalMM);
    void Finish();
};
