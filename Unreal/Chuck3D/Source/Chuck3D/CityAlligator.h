#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CityAlligator.generated.h"

class UPoseableMeshComponent;
class USoundBase;
class USoundAttenuation;

/**
 * The sewer's radioactive alligator (docs/regions/CITY.md "Hazards and creatures" and S4; the 2D game's crocodile, PHASE-11:
 * "much larger than Chuck ... durability and contact danger similar to a Chult zombie ... faster than a Chult zombie ...
 * straightforward pursuit ... escapable or avoidable rather than a mandatory combat gate").
 *
 * A 3.3 m alligator (Tools/build_city_alligator.py), posed in code every frame. It lies in the reach's sludge channel,
 * only its back and glowing eyes over the surface, drifting about its home. When Chuck comes near (on a walk, a bridge or
 * the stepping stones) it comes for him: through the sludge it is fast, and it hauls itself out up the channel's side to
 * follow him along the walks at a lumbering high walk, slower than his run. Close enough, it opens its jaws wide with a
 * hiss (the tell) and snaps: a bite costs two Sanity and throws him back, as a zombie's blow does. From the water it can
 * snap at him on a bridge or a stone over it. Fourteen slashes kill it (a zombie's). If he outruns it, gets up out of its
 * reach (a crate stack, a ladder) or leaves its stretch of the hall, it gives up and slides back into the channel. When
 * he dies, it is back at home, whole.
 */
UCLASS()
class CHUCK3D_API ACityAlligator : public ACharacter
{
    GENERATED_BODY()
public:
    ACityAlligator();
    virtual void Tick(float DeltaSeconds) override;
    enum class EState : uint8 { Lurk, Chase, Windup, Lunge, Recover, Hurt, Climb, Return, Dead, Shake };
    EState GetState() const { return State; }
    const TCHAR* GetStateName() const;
    bool IsDead() const { return State == EState::Dead; }
    bool IsInWater() const;
    int32 GetHitsTaken() const { return HitsTaken; }
    int32 GetBites() const { return Bites; }
    int32 GetSnaps() const { return Snaps; }
    int32 GetHaulOuts() const { return HaulOuts; }
    int32 GetGrabs() const { return Grabs; }
    int32 GetFlings() const { return Flings; }
    /** (tests) Every snap that lands seizes him (else every other one does, the first among them). */
    void SetAlwaysGrab(bool bOn) { bAlwaysGrab = bOn; }
    // (2026-12-13, the user) The grab: every other snap that lands (the first of them) takes him in its jaws instead,
    // lifts him, shakes him hard side to side and flings him (Chuck's mouth hold). ShakeLift s up, ShakeTime of shaking,
    // then the throw's wind-back and whip; a bite's two Sanity.
    static constexpr float ShakeLiftTime = .25f;
    static constexpr float ShakeTime = 1.1f;
    static constexpr float ShakeHz = 3.f;
    static constexpr float ShakeYawMax = 38.f;
    static constexpr float FlingWind = .2f;
    static constexpr float FlingWhip = .16f;
    static constexpr float FlingSpeed = 640.f;
    static constexpr float FlingUp = 330.f;
    FVector GetHome() const { return Home; }
    /** How far From is from its body (its spine, snout to tail, in 2D), less its half width: Chuck's slash reach. */
    float BodyGap(const FVector& From) const;
    /** Struck by Chuck's slash sweeping along Swing: a flinch, or killed on the fourteenth. */
    void TakeSlash(const FVector& Swing);
    /** The surface of the sludge it lies in (world Z), and the rectangle of its stretch of the hall (world XY): it gives up
     *  the chase when he leaves it. */
    void SetWater(float SurfaceZ, const FBox2D& Area) { WaterZ = SurfaceZ; Range = Area; }
    static constexpr float HalfHeight = 24.f;
    static constexpr float Radius = 40.f;
    // Tuning (see the class comment). Chuck runs at about 222 cm/s and walks at 72; a Chult zombie shambles at about 50.
    static constexpr float NoticeRange = 950.f;
    static constexpr float LoseRange = 1500.f;
    static constexpr float LandSpeed = 165.f;
    static constexpr float WaterSpeed = 240.f;
    static constexpr float LurkSpeed = 35.f;
    static constexpr float StrikeRange = 215.f;   // from its centre: its snout reaches 150 cm ahead of it
    static constexpr float WindupTime = .5f;
    static constexpr float LungeTime = .26f;
    static constexpr float LungeSpeed = 430.f;
    static constexpr float BiteRange = 240.f;
    static constexpr float RecoverTime = .95f;
    static constexpr float ClimbMax = 140.f;      // the channel's side; never the crates or a ladder
    static constexpr float ClimbSpeed = 150.f;
    static constexpr int32 Health = 14;
    static constexpr int32 Bite = 2;
    /** Every alligator (Chuck's slash, the tests). */
    static const TArray<TWeakObjectPtr<ACityAlligator>>& All();
    /** An alligator on the floor under Above (traced down 600 cm), home there. */
    static ACityAlligator* PlaceAt(UWorld* World, const FVector& Above, float Yaw);
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY() UPoseableMeshComponent* Body;
    UPROPERTY() USoundAttenuation* Attenuation;
    UPROPERTY() TArray<USoundBase*> HissSounds;
    UPROPERTY() TArray<USoundBase*> SnapSounds;
    UPROPERTY() TArray<USoundBase*> SplashSounds;
    UPROPERTY() TArray<USoundBase*> GrowlSounds;
    EState State = EState::Lurk;
    float StateTime = 0;
    FVector Home = FVector::ZeroVector;
    float HomeYaw = 0;
    FVector LurkTarget = FVector::ZeroVector;
    float LurkPause = 0;
    float WaterZ = -1e9f;
    FBox2D Range = FBox2D(ForceInit);
    bool bBit = false, bWasInWater = true;
    int32 HitsTaken = 0, Bites = 0, Snaps = 0, HaulOuts = 0;
    uint32 SeenGeneration = MAX_uint32;
    float AwayTime = 0;          // how long he has been out of its reach (up high, out of its stretch)
    float NextDrip = 0, NextGrowl = 0;
    FVector LungeDirection = FVector::ForwardVector;
    FVector ClimbNormal = FVector::ForwardVector;
    float ClimbTop = 0;
    bool bOverTop = false;
    // Procedural pose.
    float GaitPhase = 0, SidePhase = 0;
    float Jaw = 0, Crouch = 0, Stretch = 0, Flinch = 0, DeathRoll = 0, Swim = 1, Upright = 0, Float = 1;
    float ShakeYaw = 0, ShakeLift = 0;   // (the head and neck's turn and lift in the grab)
    FVector MouthLast = FVector::ZeroVector;
    bool bAlwaysGrab = false, bFlung = false;
    int32 Grabs = 0, Flings = 0, Landed = 0;
    void TickShake(class AChuckCharacter* Chuck, float DeltaSeconds);
    TArray<int32> BoneIndex;
    TArray<float> SideSign;   // per limb bone: +1 or -1, the side it stands out to (component Y)
    void SetState(EState NewState);
    void Play(const TArray<USoundBase*>& Set, float Volume, float Pitch);
    void UpdatePose(float DeltaSeconds);
    void FaceToward(const FVector& Target, float DeltaSeconds, float Rate);
    void ResetHome();
    bool FindClimb(const FVector& Target);
    void Drip();
};
