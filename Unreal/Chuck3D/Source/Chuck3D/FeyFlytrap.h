#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FeyFlytrap.generated.h"

class UProceduralMeshComponent;
class USoundBase;
class USoundAttenuation;
class AChuckCharacter;

// The dense woods' giant Venus flytraps (Claude, 2026-11-28; docs/regions/FEYWILD-DEEPWOOD-ROUTE.md, step 4, approved with
// the user's answer: a catch costs 2 Sanity and spits him back the way he came).
//  - A flytrap as the Feywild exaggerates it: jaws about 2.5 m across when they gape, green outside and red within, long
//    teeth round their rims, trigger hairs inside. It hangs from a great bough over the path on a thick curving stalk.
//  - Idle it bobs slowly, its jaws half open, its mouth well above his head.
//  - The tell: when he comes within 3 m of the spot under it (Dense Wood 1), or on its own beat (Dense Wood 2's three, on
//    offset beats, to time), it creaks and its jaws gape wide (0.6 s).
//  - The strike: it drops to the path and snaps shut over its spot, then rises back over 1.5 s.
//  - Caught (under it as it shuts, not rolling): the jaws close round him and lift him; it holds him a beat, then spits
//    him back the way he came: 2 Sanity points (never his last: the dense woods' rule), a tumble and his CrashLand.
//  - Getting past: roll through under it as it gapes, wait for it to rise and run, or let it strike first. It cannot be
//    scratched or killed. Its sounds: Tools/build_fey_flytrap_sfx.py.
// Drawn here (procedural meshes on M_FeyPlant and M_FeyRoot); spawned with the dense wood (AFeyLife) at the places
// FeyDeep::Slots keeps for it.
UCLASS()
class CHUCK3D_API AFeyFlytrap : public AActor
{
    GENERATED_BODY()
public:
    AFeyFlytrap();
    virtual void Tick(float DeltaSeconds) override;
    enum class EState : uint8 { Idle, Gape, Drop, Shut, Hold, Spit, Rise };
    /** Over Spot (local, on the path's line), the path running along Along; bBeat: strikes on its own beat (Period s,
     *  offset Offset s) rather than when he comes near. */
    static AFeyFlytrap* Spawn(UWorld* World, int32 District, const FVector2D& Spot, const FVector2D& Along, bool bBeat, float Offset);
    EState GetState() const { return State; }
    const TCHAR* GetStateName() const;
    FVector GetSpot() const { return Spot; }        // local, on the ground
    FVector2D GetAlong() const { return Along; }
    float GetHeadDrop() const { return HeadZ; }     // the hinge's height over the ground (cm)
    bool IsBeat() const { return bBeat; }
    /** (Tests) seconds until its next strike on the beat; holds it idle when bTestHold. */
    float GetBeatIn() const;
    static int32 Strikes;
    static int32 Catches;
    static int32 Spits;
    static int32 Misses;
    static bool bTestHold;
    static const TArray<TWeakObjectPtr<AFeyFlytrap>>& All();
    static constexpr float Period = 3.9f;   // (Dense Wood 2's beat, s)
    static constexpr float Tell = 300.f;    // (how near he comes before Dense Wood 1's gapes)
    static constexpr float RestZ = 430.f;
    static constexpr float JawL = 110.f;
    static constexpr float JawW = 92.f;
    static constexpr float Bulge = 52.f;
    static constexpr float BoughZ = 760.f;
protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void Build();
    void Pose(float Angle);
    bool InJaws(const AChuckCharacter* Chuck) const;
    void Sound(USoundBase* S, float Volume = 1.f);
    UPROPERTY() USceneComponent* Head = nullptr;
    UPROPERTY() UProceduralMeshComponent* LobeL = nullptr;
    UPROPERTY() UProceduralMeshComponent* LobeR = nullptr;
    UPROPERTY() UProceduralMeshComponent* Stalk = nullptr;
    UPROPERTY() UProceduralMeshComponent* Bough = nullptr;
    UPROPERTY() TArray<USoundBase*> Creaks;
    UPROPERTY() TArray<USoundBase*> Snaps;
    UPROPERTY() USoundBase* HoldSound = nullptr;
    UPROPERTY() USoundBase* SpitSound = nullptr;
    UPROPERTY() USoundAttenuation* Attenuation = nullptr;
    TWeakObjectPtr<AChuckCharacter> Held;
    int32 District = -1;
    FVector Spot = FVector::ZeroVector;
    FVector2D Along = FVector2D(1, 0);
    bool bBeat = false;
    float Offset = 0.f, Clock = 0.f, StateT = 0.f, HeadZ = RestZ, Angle = 28.f, Phase = 0.f, Cool = 0.f, SpitSign = 1.f, PrevBeat = 0.f, From = RestZ, FromAngle = 28.f;
    EState State = EState::Idle;
};
