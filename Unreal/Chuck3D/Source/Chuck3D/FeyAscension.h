#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FeyAscension.generated.h"

class AChuckCharacter;
class ACameraActor;
class UAudioComponent;

/**
 * The Ascension (Claude, 2026-11-30; docs/regions/ZEPHYROS-TOWER.md, slice 1). On the Cloud Staircase's first tread in the
 * maze's heart, the stair carries him up, an escalator of cloud, to Zephyros' tower; the 2D game's tower-arrival beat (the
 * tower seen from the side while the stair draws up into its cloud) is its sixth shot:
 *  1. Foot: behind him at the stair's foot; the cloud stirs and the treads begin to carry him;
 *  2. Rise: beside him, the hedge tops sinking away;
 *  3. Band: wide, from over the maze, a tiny figure on the winding white band;
 *  4. Over: high behind him, the Feywild below toward the low sun;
 *  5. Loom: from under the tower's cloud, the tower above;
 *  6. Draw: the side view, the stair drawing up behind him a part at a time;
 *  7. Platform: he steps off onto the platform and walks toward the doors, looks up; control returns.
 * The 2D game's tower piece (SW_ZephyrosTower) plays from its start and fades at the end. No control; Esc skips to the end.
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
    bool IsMusicPlaying() const;
    // The shots' starts (s) and the end.
    static constexpr float Rise = 6.f;
    static constexpr float Band = 12.f;
    static constexpr float Over = 18.f;
    static constexpr float Loom = 25.f;
    static constexpr float Draw = 31.f;
    static constexpr float Platform = 39.5f;
    static constexpr float End = 45.f;
    static int32 Started;
    static int32 Finished;
    static int32 Skipped;
private:
    TWeakObjectPtr<AChuckCharacter> Chuck;
    UPROPERTY() ACameraActor* Camera = nullptr;
    UPROPERTY() UAudioComponent* Music = nullptr;
    UPROPERTY() UAudioComponent* Wind = nullptr;
    float Clock = 0, SkipAt = 0, StepNow = 0;
    bool bSkipping = false, bFinished = false;
    FVector WalkFrom = FVector::ZeroVector, WalkTo = FVector::ZeroVector;   // (local) off the stair onto the platform
    /** The step he stands on at scene time T. */
    static float StepAt(float T);
    void UpdateChuck(float DeltaSeconds);
    void UpdateCamera();
    void Aim(const FVector& FromLocal, const FVector& AtLocal, float FocalMM);
    void Finish();
};
