#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"
#include "FeyFlytrap.generated.h"

class UProceduralMeshComponent;
class USoundBase;
class USoundAttenuation;
class AChuckCharacter;

// The dense woods' giant Venus flytraps (Claude, 2026-11-28; docs/regions/FEYWILD-DEEPWOOD-ROUTE.md, step 4, approved with
// the user's answer: a catch costs 2 Sanity and spits him back the way he came).
//  - A flytrap as the Feywild exaggerates it: jaws about 2.5 m across when they gape, green outside blushing red at the
//    rim, red and veined within, long curved teeth round their rims, trigger hairs inside, a collar of leaves.
//  - Two kinds (2026-11-29, the user): hanging from a great bough over the path, or striking sideways out of the
//    undergrowth at the path's side. Either way it is on a living vine that bends naturally as it goes (no straight
//    stretch, no neat coil): the hanging one sways in a lazy S and drops with the bend running down it; the sideways one
//    lies in a loose pile in the ferns, its head raised toward the path, and lunges like a snake's strike, the head first
//    and the vine following, straightening only part way.
//  - The tell: when he comes near (or on its own beat, to time), it creaks and its jaws gape wide.
//  - The strike: the hanging one drops to the path and snaps shut over its spot; the sideways one lunges across the path
//    at where he is across it, at his height, and snaps; each then draws back.
//  - Caught (in its jaws as they shut, not rolling; over the sideways one's strike, a jump clears it): the jaws close round
//    him and lift him; it holds him a beat, then spits him back the way he came: 2 Sanity points (never his last: the
//    dense woods' rule), a tumble and his CrashLand.
//  - It cannot be scratched or killed. Its sounds: Tools/build_fey_flytrap_sfx.py.
// Drawn here (procedural meshes on M_FeyPlant and M_FeyRoot; the vine rebuilt each frame); spawned with the dense wood
// (AFeyLife) at the places FeyDeep::Slots keeps for it.
UCLASS()
class CHUCK3D_API AFeyFlytrap : public AActor
{
    GENERATED_BODY()
public:
    AFeyFlytrap();
    virtual void Tick(float DeltaSeconds) override;
    enum class EState : uint8 { Idle, Gape, Drop, Shut, Hold, Spit, Rise };
    /** Over Spot (local, on the path's line), the path running along Along; bBeat: strikes on its own beat (Period s,
     *  offset Offset s) rather than when he comes near; Side: 0 hanging over the path, +1/-1 striking out of the
     *  undergrowth on that side (+1 to the left of Along). */
    static AFeyFlytrap* Spawn(UWorld* World, int32 District, const FVector2D& Spot, const FVector2D& Along, bool bBeat, float Offset, float Side = 0.f);
    EState GetState() const { return State; }
    const TCHAR* GetStateName() const;
    FVector GetSpot() const { return Spot; }        // local, on the ground
    FVector2D GetAlong() const { return Along; }
    float GetHeadDrop() const { return HeadZ; }     // the hinge's height over the ground (cm)
    FVector GetHeadLocal() const { return HeadAt; } // the hinge (local)
    bool IsBeat() const { return bBeat; }
    bool IsSide() const { return Side != 0.f; }
    float GetSide() const { return Side; }
    /** (Tests) seconds until its next strike on the beat; holds it idle when bTestHold. */
    float GetBeatIn() const;
    static int32 Strikes;
    static int32 Catches;
    static int32 Spits;
    static int32 Misses;
    static int32 SideStrikes;
    static bool bTestHold;
    static const TArray<TWeakObjectPtr<AFeyFlytrap>>& All();
    static constexpr float Period = 3.9f;   // (a beat, s)
    static constexpr float Tell = 300.f;    // (how near he comes before a hanging one gapes)
    static constexpr float SideTell = 280.f;   // (along the path, for the sideways ones)
    static constexpr float RestZ = 430.f;
    static constexpr float JawL = 110.f;
    static constexpr float JawW = 92.f;
    static constexpr float Bulge = 52.f;
    static constexpr float BoughZ = 760.f;
    static constexpr float SideOut = 440.f;    // (a sideways one's root, out from the path's line)
    static constexpr float StrikeZ = 58.f;     // (its hinge over the ground when it strikes: at his body)
protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void Build();
    void Pose(float Angle);
    void ShapeVine();
    bool InJaws(const AChuckCharacter* Chuck) const;
    void Sound(USoundBase* S, float Volume = 1.f);
    UPROPERTY() USceneComponent* Head = nullptr;
    UPROPERTY() UProceduralMeshComponent* LobeL = nullptr;
    UPROPERTY() UProceduralMeshComponent* LobeR = nullptr;
    UPROPERTY() UProceduralMeshComponent* Vine = nullptr;
    UPROPERTY() UProceduralMeshComponent* Bough = nullptr;
    UPROPERTY() TArray<USoundBase*> Creaks;
    UPROPERTY() TArray<USoundBase*> Snaps;
    UPROPERTY() USoundBase* HoldSound = nullptr;
    UPROPERTY() USoundBase* SpitSound = nullptr;
    UPROPERTY() USoundAttenuation* Attenuation = nullptr;
    TWeakObjectPtr<AChuckCharacter> Held;
    int32 District = -1;
    FVector Spot = FVector::ZeroVector, HeadAt = FVector::ZeroVector, Mouth = FVector(0, 0, -1), Anchor = FVector::ZeroVector, FromHead = FVector::ZeroVector, FromMouth = FVector(0, 0, -1);
    FVector2D Along = FVector2D(1, 0);
    bool bBeat = false;
    float Side = 0.f, Aim = 0.f, Ext = 0.f, Wave = 0.f;   // (Aim: across the path where a sideways one strikes; Ext: 0 drawn back, 1 struck)
    float Offset = 0.f, Clock = 0.f, StateT = 0.f, HeadZ = RestZ, Angle = 28.f, Phase = 0.f, Cool = 0.f, SpitSign = 1.f, PrevBeat = 0.f, From = RestZ, FromAngle = 28.f, FromExt = 0.f;
    EState State = EState::Idle;
    // the vine's tube (topology fixed; positions rebuilt each frame)
    TArray<FVector> VV, VN; TArray<FVector2D> VUV; TArray<FColor> VC; TArray<FProcMeshTangent> VT;
};
