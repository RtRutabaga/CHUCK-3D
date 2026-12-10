#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CityRaccoon.generated.h"

class UPoseableMeshComponent;
class USoundBase;
class USoundAttenuation;

/**
 * The night city's raccoons (docs/regions/CITY.md "Hazards and creatures": pursuit and contact damage, slightly stronger
 * than the rats, weaker than Chult's zombies; they reset after death; avoidable; they climb bins and walls).
 *
 * A real-size raccoon (Tools/build_city_raccoon.py: 52 cm nose to rump, nearly Chuck's size), posed in code every frame
 * as AEnemyRat poses the rat (the same bone names). It rummages about its home (bins, dumpsters, alley corners),
 * notices him nearby, comes at a lope faster than the rats but slower than his run, and before every bite gives the
 * rat's tell (a crouch and a hiss), longer, so a roll, a side jump or a step away beats it. A bite costs one Sanity and
 * shoves him back as a zombie's blow does. Three slashes kill it (the rat takes two).
 *
 * If he gets up on something (a bin, a dumpster, a crate stack, a low roof or a fire escape's first landing, up to
 * ClimbMax over its feet), it climbs the face after him and comes over the top. Higher than that, it waits below,
 * looking up, then gives up. When he dies (Chuck's ResetGeneration changes), every raccoon, dead or alive, is back at
 * its home.
 */
UCLASS()
class CHUCK3D_API ACityRaccoon : public ACharacter
{
    GENERATED_BODY()
public:
    ACityRaccoon();
    virtual void Tick(float DeltaSeconds) override;
    enum class EState : uint8 { Roam, Chase, Windup, Lunge, Recover, Hurt, Climb, Wait, Dead };
    EState GetState() const { return State; }
    const TCHAR* GetStateName() const;
    bool IsDead() const { return State == EState::Dead; }
    int32 GetHitsTaken() const { return HitsTaken; }
    int32 GetClimbs() const { return Climbs; }
    int32 GetBites() const { return Bites; }
    FVector GetHome() const { return Home; }
    /** Struck by Chuck's slash sweeping along Swing: knocked back, or killed on the third. */
    void TakeSlash(const FVector& Swing);
    static constexpr float HitRadius = 24.f;
    static constexpr float HalfHeight = 19.f;
    // Tuning (see the class comment).
    static constexpr float NoticeRange = 450.f;
    static constexpr float LoseRange = 900.f;
    static constexpr float ChaseSpeed = 250.f;
    static constexpr float RoamSpeed = 70.f;
    static constexpr float StrikeRange = 70.f;
    static constexpr float WindupTime = .55f;
    static constexpr float LungeTime = .28f;
    static constexpr float LungeSpeed = 360.f;
    static constexpr float BiteRange = 68.f;
    static constexpr float RecoverTime = .8f;
    static constexpr float ClimbMax = 300.f;       // the highest top over its feet it climbs to
    static constexpr float ClimbSpeed = 170.f;
    static constexpr int32 Health = 3;
    /** Every raccoon (Chuck's slash, the tests). */
    static const TArray<TWeakObjectPtr<ACityRaccoon>>& All();
    /** A raccoon on the ground under Above (traced down 600 cm), home there. */
    static ACityRaccoon* PlaceAt(UWorld* World, const FVector& Above, float Yaw);
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY() UPoseableMeshComponent* Body;
    UPROPERTY() USoundAttenuation* Attenuation;
    UPROPERTY() TArray<USoundBase*> ChitterSounds;
    UPROPERTY() TArray<USoundBase*> HissSounds;
    UPROPERTY() TArray<USoundBase*> BiteSounds;
    UPROPERTY() TArray<USoundBase*> HurtSounds;
    UPROPERTY() TArray<USoundBase*> DeathSounds;
    EState State = EState::Roam;
    float StateTime = 0;
    FVector Home = FVector::ZeroVector;
    float HomeYaw = 0;
    FVector RoamTarget = FVector::ZeroVector;
    float RoamPause = 0;
    float NextChitter = 0;
    bool bBit = false;
    int32 HitsTaken = 0, Climbs = 0, Bites = 0;
    uint32 SeenGeneration = MAX_uint32;
    FVector LungeDirection = FVector::ForwardVector;
    // The climb: the face's outward normal and the top it climbs to (world Z).
    FVector ClimbNormal = FVector::ForwardVector;
    float ClimbTop = 0;
    bool bOverTop = false;
    // Procedural pose.
    float GaitPhase = 0;
    float Crouch = 0, Stretch = 0, Flinch = 0, Sniff = 0, DeathRoll = 0, Rear = 0, Upright = 0;
    TArray<int32> BoneIndex;
    void SetState(EState NewState);
    void Play(const TArray<USoundBase*>& Set, float Volume, float Pitch = -1.f);
    void UpdatePose(float DeltaSeconds);
    void FaceToward(const FVector& Target, float DeltaSeconds, float Rate);
    void ResetHome();
    /** A face between it and Target (2D) it can climb: true with ClimbNormal/ClimbTop set. */
    bool FindClimb(const FVector& Target);
};
