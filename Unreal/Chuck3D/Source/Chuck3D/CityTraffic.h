#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CityTraffic.generated.h"

class UProceduralMeshComponent;
class USpotLightComponent;
class UAudioComponent;
class USoundBase;

/**
 * The night city's highway traffic (Claude, 2026-12-09; docs/regions/CITY.md "Hazards and creatures": the 2D game's car
 * dodge, building order 6).
 *
 * Cars, taxis, vans and buses (modelled here in code, M_CityCar) in the highway's eight lanes: three southbound west of the
 * first median, three northbound between the medians, two northbound east of the viaduct. Each lane has its own speed and a
 * fixed pattern of vehicles and gaps that repeats every loop, so the crossing can be learned: across a carriageway in a
 * gap, wait on a median, then the next. They come out of the tunnel mouths at the highway's two ends and go into the other.
 *
 * A vehicle never blocks him (no collision: he can never be pinned or pushed through the map). Touching one in its lane
 * throws him off it, tumbling, clear of the lane (Blasted), and costs two Sanity. The nearest vehicles light the wet road
 * with their headlights and are heard (tyres in the wet, engines, Doppler); one bearing down on him in its lane sounds its
 * horn.
 *
 * (2026-12-12, the user: "proceed with day traffic") The day city's avenue D1 has its own four lanes, two each way, driving
 * on the right; dry-road sounds, no beams. Where D1 breaks off into the Astral at its two ends the cars drive on down into it
 * (the road goes on under the Astral's surface) and come up out of it: they are hidden once under.
 */
UCLASS()
class CHUCK3D_API ACityTraffic : public AActor
{
    GENERATED_BODY()
public:
    ACityTraffic();
    virtual void Tick(float DeltaSeconds) override;
    enum EType : uint8 { Sedan, Taxi, Van, Bus, TypeCount };
    /** X: the lane's line across the road (the highway's: local X; the day avenue's: local Y). Lo, Loop: where the loop starts
     *  along it (local Y; the day's: local X) and its length. */
    struct FLane { float X = 0; float Dir = 1; float Speed = 1000; bool bDay = false; float Lo = 0; float Loop = 0; };
    struct FCar
    {
        int32 Lane = 0; EType Type = Sedan; float Start = 0;   // its distance along the loop at time 0
        float Len = 460, HalfW = 90, H = 145;
        FVector Pos = FVector::ZeroVector;                        // local (the city's frame), on the road
        UProceduralMeshComponent* Mesh = nullptr;
        float HornAt = -100.f;
        float PassAt = -100.f, PrevDy = 0.f;
    };
    static constexpr float HitSanity = 2;
    static ACityTraffic* Get(UWorld* World);
    /** (2026-12-13) A vehicle's shape (X forward, its middle on the road at the origin) in one of the paints: the overpass's
     *  stopped cars. */
    static void Shape(struct FMapSurf& S, EType Type, int32 Paint, bool bDark = false, bool bCrazed = false, int32 OpenDoor = 0);
    /** Half its width without its mirrors. */
    static float HalfWidth(EType Type) { return Type == Van ? 100.f : Type == Bus ? 127.f : 90.f; }
    static FColor BodyPaint(EType Type, int32 Paint);
    int32 GetPasses() const { return Passes; }
    /** The loudest of the cars' voices now, and the highway's roar (tests). */
    float GetVoiceNow() const { return VoiceNow; }
    float GetRoarNow() const { return RoarNow; }
    const TArray<FCar>& GetCars() const { return Cars; }
    const TArray<FLane>& GetLanes() const { return Lanes; }
    int32 GetHits() const { return Hits; }
    int32 GetDayLanes() const { int32 N = 0; for (const FLane& L : Lanes) N += L.bDay; return N; }
    int32 GetHorns() const { return Horns; }
    int32 GetTriangles() const { return Triangles; }
    int32 GetMissing() const { return Missing; }
    /** The loop each lane's pattern repeats over (cm): the highway between the tunnels' back walls, plus a bus' length. */
    float GetLoop() const { return Loop; }
    /** Where car I is (local) at the world time Seconds. */
    FVector CarAt(int32 I, double Seconds) const;
    /** Tests: freeze or release the traffic (frozen, nothing moves and nothing hits). */
    void SetFrozen(bool bFreeze) { bFrozen = bFreeze; }
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY() TArray<UProceduralMeshComponent*> Meshes;
    UPROPERTY() TArray<USpotLightComponent*> Beams;
    UPROPERTY() TArray<UAudioComponent*> Voices;
    UPROPERTY() TArray<USoundBase*> Loops;   // car, car, bus
    UPROPERTY() TArray<USoundBase*> DryLoops;   // (2026-12-12) the same, on the day's dry road
    UPROPERTY() TArray<USoundBase*> HornSounds;
    UPROPERTY() USoundBase* HitSound = nullptr;
    // (2026-12-09: recorded CC0, BigSoundBank) a tyre skid under the hit, cars going by him close, the highway heard near it
    UPROPERTY() USoundBase* SkidSound = nullptr;
    UPROPERTY() TArray<USoundBase*> PassSounds;
    UPROPERTY() UAudioComponent* Highway = nullptr;
    int32 Passes = 0;
    float VoiceNow = 0.f, RoarNow = 0.f;
    TArray<FLane> Lanes;
    TArray<FCar> Cars;
    TArray<int32> BeamCar, VoiceCar;
    float Loop = 0, AssignIn = 0;
    int32 Hits = 0, Horns = 0, Triangles = 0, Missing = 0;
    bool bFrozen = false;
    double FrozenAt = 0, Shift = 0;   // time taken out while frozen
    void Build();
    void Assign(const FVector& Listener);
};
