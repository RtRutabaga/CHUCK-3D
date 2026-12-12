#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CityTrike.generated.h"

class UProceduralMeshComponent;
class USceneComponent;
class USoundBase;
class USoundAttenuation;
class UAudioComponent;
class AChuckCharacter;

/**
 * A child's tricycle in a city alley that Chuck rides (Claude, 2026-12-10; the user: "build a tricycle 'mount' for Chuck in
 * city ally, it should be slightly slower than running hare, make animation for Chuck pedaling it, and download squeaky
 * tricycle wheel audio for it (not too loud)").
 *
 * A toddler's trike at his size, built in code on M_CityCar: red frame, chrome bars, white-walled wheels, a black saddle, a
 * step between the back wheels, streamers on the grips. He gets on as onto the great hare (F, or a jump at it) and off with
 * F, a roll or a jump. The stick steers it round a turning circle (it cannot turn on the spot or go sideways); pushed, he
 * pedals at 240 cm/s, with Run toggled at 470 (the hare bounds at 550). The front wheel and its pedals turn with his
 * TrikePedal clip (Tools/build_chuck_v1.py), played at the pedals' angle; it squeaks at each half turn and rolls faintly
 * (BigSoundBank CC0, Tools/build_city_trike_sfx.py). It will not roll off a drop. When he dies it is back where it stood.
 * Its origin is the capsule's centre; its frame's (and his mesh's) origin is the ground under the seat.
 */
UCLASS()
class CHUCK3D_API ACityTrike : public ACharacter
{
    GENERATED_BODY()
public:
    ACityTrike();
    virtual void Tick(float DeltaSeconds) override;
    /** The riderless trike he could get on now (within MountReach, on its level), or none. */
    static ACityTrike* MountPrompt(const AChuckCharacter* Chuck);
    static const TArray<TWeakObjectPtr<ACityTrike>>& All();
    bool Mount(AChuckCharacter* Chuck);
    void Dismount();
    AChuckCharacter* GetRider() const { return Rider.Get(); }
    /** Where his mesh goes: the ground under the seat, turned (and leaned) with the trike. */
    FTransform GetSeatTransform() const;
    // (2026-12-12) the grips' centres (world) and the bar's forward and up, as it steers
    void GetGrips(FVector& Left, FVector& Right, FVector& Fwd, FVector& Up) const;
    /** The pedals' turn, 0..1 (0: his left pedal at the top). */
    float GetCrankPhase() const { return CrankPhase; }
    FVector GetHome() const { return Home; }
    static ACityTrike* PlaceAt(UWorld* World, const FVector& Above, float Yaw);
    static constexpr float HalfHeight = 32.f;
    static constexpr float Radius = 24.f;
    static constexpr float PedalSpeed = 240.f;
    static constexpr float RunSpeed = 470.f;     // (the hare bounds at 550: "slightly slower than running hare")
    static constexpr float MountReach = 110.f;
    static constexpr float WheelR = 10.f;
    static constexpr float RearR = 7.f;
    static constexpr float MaxCadence = 2.6f;    // pedal turns a second shown at most (the wheel's true turn is faster)
    // Tests: pretend he pushes the stick along Dir (world, 2D) with Run.
    static FVector TestStick;
    static bool bTestStick;
    static bool bTestRun;
    // Counters (the tests).
    static int32 Mounts;
    static int32 Dismounts;
    static int32 Squeaks;
    static int32 Brinks;
    static float TopSpeed;
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY() USceneComponent* Root = nullptr;           // the ground under the seat
    UPROPERTY() UProceduralMeshComponent* Frame = nullptr;
    UPROPERTY() USceneComponent* Fork = nullptr;           // turns with the steering
    UPROPERTY() UProceduralMeshComponent* ForkMesh = nullptr;
    UPROPERTY() UProceduralMeshComponent* FrontWheel = nullptr;
    UPROPERTY() UProceduralMeshComponent* RearWheels = nullptr;
    UPROPERTY() TArray<USoundBase*> SqueakSounds;
    UPROPERTY() USoundAttenuation* Attenuation = nullptr;
    UPROPERTY() UAudioComponent* RollSound = nullptr;
    TWeakObjectPtr<AChuckCharacter> Rider;
    FVector Home = FVector::ZeroVector;
    float HomeYaw = 0.f, CrankPhase = 0.f, RearAngle = 0.f, Steer = 0.f, Lean = 0.f, LastYaw = 0.f, SqueakHalf = 0.f;
    uint32 SeenGeneration = MAX_uint32;
    void Build();
    void Ride(float DeltaSeconds);
    bool BrinkAhead() const;
};
