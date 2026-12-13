#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DinoAnim.h"
#include "ChultRaptor.generated.h"

class UAnimSequence;
class USoundBase;
class USoundAttenuation;
class AChuckCharacter;
class ADockNPC;

/**
 * Chult's fast raptor (user 2026-10-14: patrolling round the brachiation trees,
 * pushing the player to climb and get through by brachiation). One of the 2D
 * game's two large, scratchable raptors (src/entities/raptor.py): about 4 m
 * nose to tail, head 1.6 m up - Chuck reaches its knee. Model and clips:
 * Quaternius's CC0 Velociraptor, rebuilt by Tools/build_raptor.py.
 *
 * On the ground it is deadly: it notices him, runs faster than his run (not
 * his sprint), and after a clear tell (a crouch into the strike) lunges and
 * bites - a roll or side jump through the tell beats it. Up in the trees -
 * on a limb, swinging from branches, on the ruin top - it cannot reach him:
 * it prowls underneath, snapping up at him, then gives up and goes back to
 * its round. It keeps to its territory (the trees, plus 15 m). Ten scratches
 * kill it, as in the 2D game; it never has to be fought.
 */
UCLASS()
class CHUCK3D_API AChultRaptor : public ACharacter
{
    GENERATED_BODY()
public:
    AChultRaptor();
    virtual void Tick(float DeltaSeconds) override;
    enum class EState : uint8 { Patrol, Alert, Chase, Windup, Lunge, Recover, Prowl, Return, Hurt, Dead, Shake, Hunt, Pounce, Maul };
    EState GetState() const { return State; }
    float GetStateTime() const { return StateTime; }
    const TCHAR* GetStateName() const;
    bool IsDead() const { return State == EState::Dead; }
    int32 GetHitsTaken() const { return HitsTaken; }
    int32 GetBites() const { return Bites; }
    int32 GetLunges() const { return Lunges; }
    int32 GetSnaps() const { return Snaps; }
    int32 GetGrabs() const { return Grabs; }
    int32 GetFlings() const { return Flings; }
    /** (tests) Every bite that lands seizes him (else every other one does, the first among them). */
    void SetAlwaysGrab(bool bOn) { bAlwaysGrab = bOn; }
    /** (tests) No grabs at all (the ten scratches: the stand-up fight). */
    void SetNeverGrab(bool bOn) { bNeverGrab = bOn; }
    float GetLastWindupSeconds() const { return LastWindup; }
    float GetTopSpeed() const { return TopSpeed; }
    int32 GetSoundsPlayed() const { return SoundsPlayed; }
    /** The planted foot's sole above the ground under it (cm), and the most since the last reset. */
    float GetFootGap() const { return Animator.FootGap(); }
    float GetMaxFootGap() const { return Animator.MaxFootGap(); }
    int32 GetFootGapSamples() const { return Animator.FootGapSamples(); }
    void ResetFootGap() { Animator.ResetFootGap(); }
    /** Struck by Chuck's slash sweeping along Swing: it flinches, or dies on the tenth. */
    void TakeSlash(const FVector& Swing);
    /** Tests: stand here facing Yaw, on its round, unhurt. */
    void ResetTo(const FVector& At, float Yaw);
    /** Its round's direction from here (+1 out along the points, -1 back). */
    void SetRoundStep(int32 Step) { WaypointStep = Step < 0 ? -1 : 1; }
    /** Can it reach him where he is (on the ground or low on a liana, not up a tree)? */
    bool CanReach(const AChuckCharacter* Chuck) const;

    // The slash's reach footprint (cm).
    static constexpr float HitRadius = 75.f;     // its legs and body reach well past its narrow capsule
    static constexpr float HitHeight = 150.f;
    // Tuning (Chuck: walk 72, run 225, sprint 380 cm/s).
    static constexpr float PatrolSpeed = 115.f;
    static constexpr float ProwlSpeed = 160.f;
    static constexpr float ReturnSpeed = 150.f;
    static constexpr float ChaseSpeed = 330.f;
    static constexpr float NoticeRange = 1600.f;     // in view
    static constexpr float CloseNotice = 550.f;      // all round
    static constexpr float LoseRange = 3200.f;
    static constexpr float LoseSightTime = 3.f;
    static bool bTestIgnorePlayer;   // (test only: D6 slice 4 walks him into the tear through the raptors)
    static constexpr float StrikeRange = 230.f;      // centre to centre, where it starts the tell
    static constexpr float WindupTime = .32f;        // the tell
    static constexpr float LungeTime = .3f;
    static constexpr float LungeSpeed = 560.f;
    static constexpr float BiteReach = 150.f;        // snout to Chuck
    static constexpr float RecoverTime = .7f;
    static constexpr float ReachHeight = 110.f;      // his feet above its own that it can still bite
    static constexpr float Patience = 9.f;           // out of reach before it gives up
    static constexpr float SnapEvery = 2.4f;
    static constexpr float Territory = 1500.f;       // beyond the canopy reserve
    static constexpr int32 BiteDamage = 2;           // of his 5 sanity
    static constexpr int32 Health = 10;              // scratches (2D: RAPTOR_SCRATCHES)
    // (2026-12-13, the user: "add this mouth shake and fling to the raptors") The grab, as the sewer alligator's: the first
    // bite that lands and every other one after take him up in its jaws, shake him hard and fling him (BiteDamage).
    static constexpr float ShakeLiftTime = .3f;
    static constexpr float ShakeTime = 1.f;
    static constexpr float ShakeHz = 3.4f;
    static constexpr float ShakeYawMax = 42.f;
    static constexpr float FlingWind = .18f;
    static constexpr float FlingWhip = .15f;
    static constexpr float FlingSpeed = 700.f;
    static constexpr float FlingUp = 300.f;

    // (2026-12-13) D6, the collided street (CityCarnage.cpp): it hunts the businessmen it is given inside Area (world XY),
    // pounces, mauls one for a few seconds and goes on to the next; Chuck only when he comes close.
    void SetCityHunt(const FBox2D& Area);
    bool IsCityHunter() const { return bCity; }
    void SetPrey(ADockNPC* Man);
    ADockNPC* GetPrey() const { return Prey.Get(); }
    // (2026-12-13, the user: "only one raptor here will actually go after chuck, and have that raptor stick to the far side of
    // the portal") Only a guard notices him, and only inside its own Area; it takes no prey. The others never look at him.
    void SetCityGuard(const FBox2D& Area) { SetCityHunt(Area); bGuard = true; }
    bool IsCityGuard() const { return bGuard; }
    bool WantsPrey() const { return bCity && !bGuard && State == EState::Hunt && !Prey.IsValid(); }
    int32 GetTakedowns() const { return Takedowns; }
    float GetMaulSeconds() const { return MaulSeconds; }
    static constexpr float HuntSpeed = 470.f;     // faster than a panicked man's 400
    static constexpr float PounceRange = 260.f;
    static constexpr float PounceTime = .42f;
    static constexpr float PounceSpeed = 640.f;
    static constexpr float CityNotice = 650.f;    // it turns from its prey to him only this near
    static constexpr float CityLose = 1700.f;
    static const TArray<TWeakObjectPtr<AChultRaptor>>& All();
    /** The canopy's raptor, on its round (once; not in the traversal tests). */
    static AChultRaptor* SpawnCanopyRaptor(UWorld* World);
    /** Its round round the trees (local to the Chult floor origin). */
    static const TArray<FVector>& PatrolPoints();
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY() TMap<FName, UAnimSequence*> Clips;   // hard references (set in the constructor), so the cooker packages them
    UPROPERTY() USoundAttenuation* Attenuation = nullptr;
    UPROPERTY() TArray<USoundBase*> StepSounds;
    UPROPERTY() TArray<USoundBase*> HissSounds;
    UPROPERTY() TArray<USoundBase*> SnapSounds;
    UPROPERTY() TArray<USoundBase*> CallSounds;
    UPROPERTY() TArray<USoundBase*> DeathSounds;
    float StepDistance = 0;
    int32 SoundsPlayed = 0;
    void Sound(const TArray<USoundBase*>& Set, float Volume);
    EState State = EState::Patrol;
    float StateTime = 0, SightLost = 0, OutOfReach = 0, NoticeCooldown = 0, NextSnap = 0, StuckTime = 0, ProwlAngle = 0;
    float LastWindup = 0, TopSpeed = 0;
    int32 Waypoint = 1, WaypointStep = 1, HitsTaken = 0, Bites = 0, Lunges = 0, Snaps = 0;
    bool bBit = false, bSnapping = false, bAlwaysGrab = false, bNeverGrab = false, bFlung = false;
    int32 Grabs = 0, Flings = 0, Landed = 0;
    float ShakeYaw = 0, ShakeLift = 0;
    FVector MouthLast = FVector::ZeroVector;
    void TickShake(AChuckCharacter* Chuck, float DeltaSeconds);
    FVector LungeDir = FVector::ForwardVector, Knock = FVector::ZeroVector;
    bool bCity = false, bGuard = false;
    FBox2D CityArea = FBox2D(ForceInit);
    TWeakObjectPtr<ADockNPC> Prey;
    int32 Takedowns = 0;
    float MaulFor = 4.f, MaulSeconds = 0.f, NextTear = 0.f, HuntWander = 0.f;
    bool bDowned = false;
    void TickCity(AChuckCharacter* Chuck, float DeltaSeconds);
    FDinoAnimator Animator;
    void SetState(EState To);
    void Play(FName Clip, bool bLoop, float Rate, bool bRestart = false);
    void Locomotion();
    void Face(const FVector& Dir, float DegPerSecond, float DeltaSeconds);
    FVector Steer(const FVector& Want, const AActor* Ignore) const;
    bool Sees(const AChuckCharacter* Chuck) const;
    bool InTerritory(const FVector& World) const;
    float FeetZ() const;
};

/** -ChuckRaptorTest: the raptor's round, chase, tell and bite, a dodge, escaping up a tree and
 *  across a chain, its territory, a death and the ruin-top return, and the ten scratches; then quit.
 *  -ChuckRaptorCapture also saves frames (Saved/Screenshots/.../Raptor). */
void StartChultRaptorReview(UWorld* World);
