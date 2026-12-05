#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"
#include "FeyMound.generated.h"

class UCapsuleComponent;
class USoundBase;
class USoundAttenuation;
class AChuckCharacter;

// The shambling mound of Dense Wood 2 (Claude, 2026-11-29; docs/regions/FEYWILD-SHAMBLING-MOUND.md, asked for by the user
// with a reference figure; D&D's shambling mound as the guide).
//  - A hunched heap about 2.6 m tall: ropy green vine and moss over a dark core, leaves stuck all over it, long arms of
//    twisted vine ending in brown hooked root-claws, a lumpy head sunk in its shoulders under a woody brow with a wide maw
//    of jagged teeth and a cluster of red white-spotted toadstools on top, a crooked woody spur on its back, stumpy feet.
//  - It lies slumped beside the path as a heap of moss and vine (a twitch, a wet breath now and then). When he comes within
//    5 m it heaves itself up, then shambles after him at 1.4 m/s (slower than his run); 14 m away, or out of the wood, it
//    gives up, goes back and lies down again.
//  - Within 3.2 m it draws an arm back (the tell) and lashes it low across the ground at him with a crackle (D&D's charged
//    tendril). Caught (not rolling, not jumping over it), he is dragged in by the leg; too close to it, he is grabbed.
//  - Engulfed: pulled into its mass and hidden there while it heaves and squeezes (2 Sanity, never his last: the dense
//    woods' rule), then spat out back the way he came (his tumble and CrashLand), and it stands a moment.
//  - He cannot fight it or kill it. Calm while the route walker passes (AFeyLife::bCalm).
// Built procedurally (M_FeyPlant, M_FeyRoot): body, head and legs once; the arms rebuilt each frame along their curves.
UCLASS()
class CHUCK3D_API AFeyMound : public AActor
{
    GENERATED_BODY()
public:
    AFeyMound();
    virtual void Tick(float DeltaSeconds) override;
    enum class EState : uint8 { Lying, Rise, Chase, Tell, Lash, Drag, Engulf, Spit, Recover, Return, Settle };
    /** Lying at Home (local, on the ground) beside the path, facing Face (2D). */
    static AFeyMound* Spawn(UWorld* World, int32 District, const FVector2D& Home, const FVector2D& Face);
    EState GetState() const { return State; }
    const TCHAR* GetStateName() const;
    FVector GetHome() const { return Home; }
    int32 GetDistrict() const { return District; }
    FVector2D GetHomeFace() const { return FVector2D(FRotator(0.f, HomeYaw, 0.f).Vector()); }   // (toward the path)
    FVector GetLocal() const { return Pos; }      // where it stands (local, on the ground)
    static const TArray<TWeakObjectPtr<AFeyMound>>& All();
    static int32 Rises;
    static int32 Lashes;
    static int32 LashHits;
    static int32 Engulfs;
    static int32 Spits;
    static int32 GaveUp;
    static bool bTestHold;   // (tests: it lies still until cleared)
    static constexpr float Wake = 500.f;
    static constexpr float Reach = 320.f;
    static constexpr float Grab = 100.f;
    static constexpr float Speed = 140.f;
    static constexpr float Leash = 1400.f;
protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void Build();
    void Pose(float Dt);
    void ShapeArms();
    bool TendrilHits(const AChuckCharacter* Chuck) const;
    void Sound(USoundBase* S, float Volume = 1.f);
    void Go(EState S) { State = S; StateT = 0.f; }
    FVector ShoulderAt(float Side) const;   // (local to the actor)
    UPROPERTY() USceneComponent* Torso = nullptr;
    UPROPERTY() USceneComponent* Head = nullptr;
    UPROPERTY() USceneComponent* LegL = nullptr;
    UPROPERTY() USceneComponent* LegR = nullptr;
    UPROPERTY() USceneComponent* HandL = nullptr;
    UPROPERTY() USceneComponent* HandR = nullptr;
    UPROPERTY() UProceduralMeshComponent* Arms = nullptr;
    UPROPERTY() UCapsuleComponent* Body = nullptr;
    UPROPERTY() TArray<USoundBase*> Steps;
    UPROPERTY() USoundBase* RiseSound = nullptr;
    UPROPERTY() USoundBase* LashSound = nullptr;
    UPROPERTY() USoundBase* EngulfSound = nullptr;
    UPROPERTY() USoundBase* SpitSound = nullptr;
    UPROPERTY() USoundBase* BreathSound = nullptr;
    UPROPERTY() USoundAttenuation* Attenuation = nullptr;
    TWeakObjectPtr<AChuckCharacter> Held;
    int32 District = -1;
    FVector Home = FVector::ZeroVector, Pos = FVector::ZeroVector, SpitDir = FVector(1, 0, 0);
    FVector Hand[2] = {FVector::ZeroVector, FVector::ZeroVector}, LashTo = FVector::ZeroVector, LashFrom = FVector::ZeroVector;
    float Yaw = 0.f, HomeYaw = 0.f, Up = 0.f, Clock = 0.f, StateT = 0.f, Gait = 0.f, Moved = 0.f, NextBreath = 3.f, Phase = 0.f, Squeeze = 0.f;
    int32 LashArm = 0, StepCount = 0;
    TArray<FVector> Scent;   // (the maze: where he went while out of its sight, followed round the hedges' corners)
    TArray<FVector> Trail;   // (the maze: where it went chasing him, retraced back home so it never walks into a hedge)
    EState State = EState::Lying;
    TArray<FVector> AV, AN; TArray<FVector2D> AUV; TArray<FColor> AC; TArray<FProcMeshTangent> AT;
};
