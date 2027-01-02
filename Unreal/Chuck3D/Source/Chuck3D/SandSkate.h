#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"
#include "SandSkate.generated.h"

class UPoseableMeshComponent;
class UMaterialInstanceDynamic;
class UAudioComponent;
class USoundBase;
class USoundAttenuation;
class AChuckCharacter;
class ADesertSetting;

/**
 * The desert's sand skate (Claude, 2026-12-29; docs/regions/SAND-SKATE.md; the user: "wakeboard sized sand skate which Chuck rides like
 * a skateboard (standing skateboard stance but it self-propelled), I want it to work on snow and ice too, for suitable dunes Chuck
 * should be able to do Tony hawk proskater n64 esque jumps as if it were a half pipe ... fun and realistic physics").
 *
 * A ray that swims through loose sand. Unridden it lies half buried, now and then gliding a few metres. F, or a jump at it, puts him on.
 *  - It is its own rider's physics, not a walking capsule: a point on the ground with a velocity, pulled down the slope by gravity,
 *    driven along its nose by its wings, slowed by the ground's drag, and gripped sideways by its edge, so a turn is a carve and a turn
 *    past its grip a skid. Sand grips and drags most, snow less, ice hardly at all. It leaves the ground wherever the ground falls away
 *    faster than it would fall.
 *  - Jump held crouches him (faster, and the spring winds up), let go it pops. Popped while climbing a steep face, it goes up like a
 *    skater out of a half pipe: straight up over the lip, turning round, and back down the same face with its speed. Not popped, it
 *    flies on over the crest.
 *  - (2026-12-31) Crouched through the curve at a face's foot he pumps it, pressing into the sand as it bends up under him, and each
 *    crossing of a half pipe is faster than the last, well past what its wings alone can do.
 *  - In the air left and right spin it, Roll flips it (forward pushed: a front flip), Slash held grabs its edge. A landing backward
 *    swings round; sideways, it skids; upside down, or into a wall at speed, he comes off (at no cost).
 *  - It keeps to loose ground: over rock, stone and other worlds' turf it only crawls, and it will not go over a torn edge.
 */
UCLASS()
class CHUCK3D_API ASandSkate : public AActor
{
    GENERATED_BODY()
public:
    ASandSkate();
    virtual void Tick(float DeltaSeconds) override;
    enum class EState : uint8 { Rest, Glide, Ridden, Coast };   // half buried; off somewhere near; ridden; just left, slowing
    enum class EGround : uint8 { None, Sand, Snow, Ice, Hard };
    static void SpawnAll(ADesertSetting* Setting);
    static int32 HomeCount();
    /** The lowest any of its fins' edges is over the ground under it (cm; below 0, in it). */
    float FinClear() const;
    /** How high the sand stands round its fins now (cm, the highest). */
    FString PoseNote() const { return FString::Printf(TEXT("lean=%.1f wing=%.1f bury=%.1f wave=%.1f kind=%d"), Lean, WingUp, Bury, WaveAmp, SkirtKind); }
    float GetSkirt() const { return SkirtTop; }
    static const TArray<TWeakObjectPtr<ASandSkate>>& All();
    /** The riderless one he could get on now, or none. */
    static ASandSkate* MountPrompt(const AChuckCharacter* Chuck);
    bool Mount(AChuckCharacter* Chuck);
    /** Off it: stepping off, or (bBail) thrown, tumbling. */
    void Dismount(bool bBail = false);
    void Crouch(bool bDown);   // (Jump held, let go)
    void Flip();               // (Roll, in the air; on the ground he gets off)
    void Grab(bool bDown);     // (Slash held, in the air)
    AChuckCharacter* GetRider() const { return Rider.Get(); }
    /** Where his mesh goes: the top of its back between his feet, turned and leaned with it. */
    FTransform GetStand() const;
    /** The way it travels (yaw), for him and the camera. */
    float GetTravelYaw() const { return TravelYaw; }
    FVector GetVel() const { return Vel; }
    float GetSpeed() const { return static_cast<float>(Vel.Size()); }
    float GetCrouch() const { return CrouchW; }
    /** How far his knees are bent (0..1): the crouch, and what his weight does to them. */
    float GetKnees() const { return FMath::Clamp(CrouchW - Squash * .1f, 0.f, 1.f); }
    /** The camera's yaw a moment on: behind the way it goes; after coming back down a face, right round. */
    float FollowView(float ViewYaw, float Dt) const;
    bool IsAirborne() const { return bAir; }
    bool IsGrabbing() const { return bAir && bGrab && FlipLeft <= 0.f; }
    float GetAirClock() const { return AirClock; }
    bool IsVert() const { return bAir && bVert; }
    EGround GetGround() const { return Ground; }
    EState GetState() const { return State; }
    FVector GetHome() const { return Home; }
    void ResetHome();
    bool AtHomeFree() const { return Open(Home); }
    /** Tests: put here (world, on the ground), still, facing Yaw. */
    void Place(const FVector& At, float Yaw);
    static constexpr float MountReach = 120.f;
    static constexpr float StandZ = 13.7f;       // its back between his feet over its belly (Tools/build_sand_skate.py prints it)
    static constexpr float CruiseSpeed = 560.f;
    static constexpr float RunSpeed = 900.f;
    static constexpr float MaxSpeed = 1700.f;   // (only pumped up in a half pipe)
    // Tests: the stick (world, 2D), Run, and what he holds.
    static FVector TestStick;
    static bool bTestStick;
    static bool bTestRun;
    struct FTally { int32 Mounts = 0, Dismounts = 0, Pops = 0, Launches = 0, Verts = 0, Landings = 0, Flips = 0, Bails = 0, Reverts = 0, Shies = 0, Walls = 0, Leaps = 0, Flow = 0; float Top = 0, Height = 0, Air = 0, Spin = 0, LastAir = 0, LastHeight = 0, LastSpin = 0, LastDrift = 0, LastIn = 0, LastOut = 0, Pumped = 0; int32 GroundKinds = 0; };
    static FTally Tally;
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    struct FFloor { bool bHit = false; FVector P = FVector::ZeroVector, N = FVector::UpVector; EGround Kind = EGround::None; };
    UPROPERTY() USceneComponent* Root = nullptr;
    UPROPERTY() UPoseableMeshComponent* Body = nullptr;
    UPROPERTY() UMaterialInstanceDynamic* Skin = nullptr;
    UPROPERTY() UAudioComponent* SandLoop = nullptr;
    UPROPERTY() UAudioComponent* IceLoop = nullptr;
    UPROPERTY() UAudioComponent* AirLoop = nullptr;
    UPROPERTY() TArray<USoundBase*> PourSounds;
    UPROPERTY() USoundAttenuation* Attenuation = nullptr;
    TWeakObjectPtr<AChuckCharacter> Rider;
    EState State = EState::Rest;
    EGround Ground = EGround::Sand;
    FVector Pos = FVector::ZeroVector, Vel = FVector::ZeroVector, Up = FVector::UpVector, Nose = FVector::ForwardVector, Home = FVector::ZeroVector, Goal = FVector::ZeroVector, Anchor = FVector::ZeroVector;
    float HomeYaw = 0, TravelYaw = 0, StateTime = 0, StateLen = 6, Bury = 7, Clock = 0, AwayTime = 0;
    // riding
    bool bCrouch = false, bGrab = false, bAir = false, bVert = false, bBrake = false;
    float Charge = 0, CrouchW = 0, Lean = 0, TurnRate = 0, Squash = 0, SquashV = 0, PopAt = -10, LandAt = -10, RevertLeft = 0, RevertDir = 1, SkidW = 0, ShyClock = 0, FlickW = 0, ShoveAt = -10;
    // in the air
    FQuat AirFrom = FQuat::Identity;
    FVector AirUp = FVector::UpVector, AirOut = FVector::ForwardVector, AirStart = FVector::ZeroVector, LandN = FVector::UpVector;
    float AirClock = 0, AirLen = 1, AirLeft = 1, Spin = 0, SpinRate = 0, SpinAuto = 0, SpinDir = 1, FlipLeft = 0, FlipDir = 1, FlipAt = 0, AirTop = 0, LaunchSpeed = 0;
    FVector LastGroove = FVector::ZeroVector; bool bGroove = false;
    // after a face has sent him back the way he came, the stick is read as if the camera were already behind him (it is on its way)
    mutable bool bFrame = false; float FrameYaw = 0;
    uint32 SeenGeneration = MAX_uint32;
    FRandomStream Rand;
    // the skeleton, posed in component space (FeyHare.cpp's way)
    enum EBone { BBody, BHead, BW1L, BW2L, BW3L, BW1R, BW2R, BW3R, BT1, BT2, BT3, BT4, BT5, BT6, BCount };
    int32 Bone[BCount];
    TArray<FTransform> RestT;
    TArray<int32> Parent;
    TArray<FName> Names;
    bool bRig = false;
    // the sand (or snow) heaped and parted round its fins, in the ground's own material
    UPROPERTY() class UProceduralMeshComponent* Skirt = nullptr;
    UPROPERTY() UMaterialInterface* SkirtMat[2] = {};
    int32 SkirtKind = -1; float SkirtW = 0, SkirtTop = 0; TArray<FVector2D> Rim; TArray<FTransform> Finned;
    TArray<FVector> SkV, SkN; TArray<FVector2D> SkUV; TArray<FColor> SkC; TArray<FProcMeshTangent> SkT;
    FVector RimAt(const FVector2D& P) const;
    void Heap(float Dt);
    float Curl = 0, FlowAt = -100; int32 Flow = 0; bool bLeap = false, bPopped = false;
    float WavePhase = 0, WaveAmp = 1, TailYaw[6] = {}, TailPitch[6] = {}, WingUp = 0, LastNoseYaw = 0;
    FVector Stick() const;
    FFloor Under(const FVector& At, float Above = 70.f, float Below = 260.f) const;
    FVector SmoothNormal(const FFloor& F) const;
    bool Allowed(const FVector& World) const;
    bool Open(const FVector& World) const;   // allowed, with ground under it
    void Ride(float Dt);
    void StepGround(float Dt, const FVector& S, bool bRun);
    void StepAir(float Dt, const FVector& S);
    void Launch(bool bPop, float Pop);
    void Land(const FFloor& F);
    void Shy(float Dt);
    void Predict();
    bool Bump(FVector& To, float Dt);   // walls: slid along, or (at speed) he is thrown; true if he came off
    void Idle(float Dt);
    void Effects(float Dt);
    void Pose(float Dt);
    void Show(float Dt);
    FQuat BoardQuat() const;
    void SetState(EState S, float Len = 0) { State = S; StateTime = 0; StateLen = Len; }
};

/** (2026-12-31; tests, SandSkateTest.cpp) Rides E3's half pipe as a player would: wall to wall, crouched through the curves and popping at
 *  the lips, till he is fast enough; then out up the ramp and over the rift. */
struct FSkateBowlRun
{
    int32 Airs = 0, Passed = -1, MinAirs = 4, MaxAirs = 14; float Way = -1.f, Need = 1290.f, Floor = 0.f, First = 0.f, Lip = 0.f; bool bHeld = false, bOut = false, bRamp = false, bUp = false; double Began = 0., UpAt = 0.; FString Log;
    /** 0 still at it, 1 landed on the far bank, -1 not. bNoPump: never crouches but to pop (it should not get over). */
    int32 Tick(class AChuckCharacter* Chuck, class ASandSkate* S, double Now, bool bNoPump = false);
};
/** -ChuckChultTest -ChuckSkateTest (SandSkateTest.cpp). */
void ReviewSandSkate(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
