#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CityThrow.generated.h"

class AChuckCharacter;
class AFeyZephyros;
class ACameraActor;
class UAudioComponent;
class USoundBase;
class UStaticMeshComponent;
class UProceduralMeshComponent;
class UDirectionalLightComponent;

/**
 * Zephyros flings Chuck onward into the rainy city (Claude, 2026-12-08; docs/regions/CITY.md "The throw", after the 2D
 * game's PHASE-10.md sections 9-11, the user: "similar to 2d cut scene"). No control; Esc skips to the end.
 *
 *  1. In the study (2026-12-29, the user's recording and notes): Zephyros turns to him on the desk, takes him up on his palm and
 *     speaks to him there, a minute, the camera going between them (Talk's shots, UpdateTalkCamera); then he rises off the
 *     floor level with the stained-glass window over the desk, closes his fingers round him and throws him overarm out of it.
 *  2. Outside, the whole tower from far off: a speck flung out in a long, flat, effortless line.
 *  3. Between worlds (after a short fade): level at first, slowly dropping, through a sky of hanging Astral blocks; pieces of
 *     a modern city drift among them, more and more (walls with office windows, slabs of road and sidewalk, a lamp post, a
 *     sign, a hydrant), until he hits a wall fragment.
 *  4. Down through the rain: diagonally down a night street canyon between lit buildings, losing his speed.
 *  5. He hits the sidewalk; his Sanity is gone; he vanishes as in any death and re-forms by the curbside bin (the first spot), the
 *     camera fixed; he looks round and takes a drag; a fade, and he is playable there.
 *
 * The flight's set is the scene's own (a sky sphere of M_CityVoid 3 km over the street, its blocks and fragments); the
 * street is ACitySetting, entered under the fade. Music: the fall theme (SW_FallToChult) until the user's city track.
 */
UCLASS()
class CHUCK3D_API ACityThrow : public AActor
{
    GENERATED_BODY()
public:
    ACityThrow();
    virtual void Tick(float DeltaSeconds) override;
    static ACityThrow* Start(AChuckCharacter* Chuck, AFeyZephyros* Zephyros);
    void Skip();
    float GetClock() const { return Clock; }
    bool IsMusicPlaying() const;
    // Beats (s; 0 is where the throw's music begins, as he straightens to rise: the talk before it is negative).
    static constexpr float Speech = -54.45f;     // his recording begins; it lets go of Chuck 59.3 s in, on "ONWARD!"
    static constexpr float Begin = Speech - 1.1f;
    static constexpr float Release = 4.85f;      // his hand lets go
    static constexpr float Outside = 5.6f;       // the whole tower from far off
    static constexpr float FadeOut = 10.4f;      // a short fade to the flight between worlds
    static constexpr float Flight = 11.0f;
    static constexpr float Fragments = 18.0f;    // city pieces begin to outnumber the blocks
    static constexpr float Hit = 32.0f;          // he hits a wall fragment
    static constexpr float Descent = 33.4f;      // down the street canyon in the rain
    static constexpr float Impact = 41.6f;       // the sidewalk
    static constexpr float Vanish = 43.4f;
    static constexpr float Summon = 45.6f;
    static constexpr float Look = 49.0f;
    static constexpr float Drag = 52.6f;
    static constexpr float MusicFade = 54.5f;
    static constexpr float Black = 57.0f;
    static constexpr float End = 58.6f;
    // the flight: how far up over the street, its start along the street's axis
    static constexpr float FlightZ = 300000.f;
    int32 GetBlocks() const { return Blocks; }
    int32 GetFragments() const { return Fragments_; }
private:
    TWeakObjectPtr<AChuckCharacter> Chuck;
    TWeakObjectPtr<AFeyZephyros> Zephyros;
    UPROPERTY() ACameraActor* Camera = nullptr;
    UPROPERTY() UAudioComponent* Music = nullptr;
    UPROPERTY() UAudioComponent* Air = nullptr;
    UPROPERTY() USoundBase* ThudSound = nullptr;
    UPROPERTY() USoundBase* LandSound = nullptr;
    UPROPERTY() UStaticMeshComponent* Speck = nullptr;
    UPROPERTY() USceneComponent* FlightSet = nullptr;
    UPROPERTY() UDirectionalLightComponent* FlightLight = nullptr;
    struct FDrift { USceneComponent* C = nullptr; FRotator Spin = FRotator::ZeroRotator; FVector Home = FVector::ZeroVector; FVector Bob = FVector::ZeroVector; };
    TArray<FDrift> Drifts;
    float Clock = Begin, SkipAt = 0.f, ShakeUntil = -1e9f;
    bool bSkipping = false, bFinished = false, bCity = false, bLanded = false, bVanished = false, bSummoned = false, bHit = false;
    int32 Exhales = 0, Blocks = 0, Fragments_ = 0;
    FVector Window = FVector::ZeroVector, Out = FVector::ForwardVector;   // the window (world) and the way out through it
    FVector ReleaseAt = FVector::ZeroVector, ReleaseV = FVector::ZeroVector;
    FVector TowerFoot = FVector::ZeroVector;
    void BuildFlight();
    void UpdateChuck(float Dt);
    void UpdateCamera();
    void UpdateTalkCamera(float V);
    FVector CamFace = FVector::ZeroVector;   // his face, steadied
    float LastStep = 0.f;
    TArray<TWeakObjectPtr<UDirectionalLightComponent>> Suns;   // put out while the scene is in the study
    void Sunlight();
    void Events(float From, float To);
    void Finish();
    FVector FlightAt(float T) const;     // his middle in the flight (world)
    FVector DescentAt(float T) const;    // his middle coming down the street (world)
    FVector Target() const;
    void Aim(const FVector& From, const FVector& At, float FocalMM, float FStop);
};
