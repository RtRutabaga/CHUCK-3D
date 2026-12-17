#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DesertArrival.generated.h"

class AChuckCharacter;
class ACameraActor;
class UAudioComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UProceduralMeshComponent;

/**
 * Through the cabin's portal into the Collided Desert (Claude, 2026-12-17; docs/regions/COLLIDED-DESERT.md "Arrival", the user:
 * "implement desert arrival soundtrack short portal travel cutscene"). Short, in engine, to the user's arrival track
 * (SW_DesertArrival, which plays on to its end in the desert before their desert track takes over). No control; Esc skips.
 *
 *  1. Inside the portal: he drops away from its mouth (seen from below him, the cabin's spiral above shrinking) down a vortex of
 *     the Entities' light, rings of it going past, the between-worlds void beyond.
 *  2. From over him: down past him at the far mouth, growing until it fills the picture.
 *  3. The desert's own sky (no portal on this side): he falls out of it onto the arrival dune's slipface, tumbling, and lands
 *     in the sand (his own fall and crash: UpdateThrown), the camera low on the dune watching; he gets up, and the play camera
 *     eases in behind him.
 *
 * The vortex is the scene's own set, high over the desert (TunnelTop).
 */
UCLASS()
class CHUCK3D_API ADesertArrival : public AActor
{
    GENERATED_BODY()
public:
    ADesertArrival();
    virtual void Tick(float DeltaSeconds) override;
    static ADesertArrival* Start(AChuckCharacter* Chuck);
    void Skip();
    float GetClock() const { return Clock; }
    bool HasReachedSky() const { return bSky; }
    bool HasLanded() const { return bLanded; }
    int32 GetRings() const { return Rings; }
    static constexpr float Turn = 2.4f;      // the camera goes over him, looking down the vortex
    static constexpr float Sky = 5.4f;       // out of the desert's sky
    static constexpr float SkyDrop = 1900.f; // how high over the slipface he comes out
    static constexpr float Hold = .9f;       // s after he is up before the play camera takes him
    static constexpr float Longest = 16.f;   // whatever happens, the scene ends by then
private:
    TWeakObjectPtr<AChuckCharacter> Chuck;
    UPROPERTY() ACameraActor* Camera = nullptr;
    UPROPERTY() UAudioComponent* Air = nullptr;
    UPROPERTY() USceneComponent* Set = nullptr;
    UPROPERTY() UMaterialInstanceDynamic* TopMouth = nullptr;
    UPROPERTY() UMaterialInstanceDynamic* FarMouth = nullptr;
    UPROPERTY() UProceduralMeshComponent* FarDisc = nullptr;
    UPROPERTY() UPointLightComponent* Glow = nullptr;
    FVector Top = FVector::ZeroVector;      // the vortex's top, where he comes in (world)
    FVector Landing = FVector::ZeroVector, Down = FVector(1, 0, 0);   // the slipface (desert local) and the way down it
    FVector Lens = FVector::ZeroVector;     // the desert shot's camera (world)
    float Clock = 0.f, SkyAt = 0.f, UpAt = -1.f;
    bool bSky = false, bLanded = false, bDone = false, bSkipped = false;
    int32 Rings = 0;
    void Build();
    FVector FallAt(float T) const;
    void Aim(const FVector& From, const FVector& At, float FocalMM);
    void GoToSky(bool bTumble);
    void Finish();
};
