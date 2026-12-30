#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CigarettePickup.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class USoundBase;

/**
 * A loose cigarette, the Chuck game's currency (user 2026-09-30: shred grass
 * and break jars to collect the cigarettes inside, like Zelda's rupees). It
 * pops out of what broke, lands and lies on the ground - a fresh, unlit
 * cigarette, no glow or spin - and Chuck pockets it by walking over it.
 * The golden one (Premium Buhetian Halfling Leaf) is placed, looks the same,
 * and wears a soft gold aura.
 */
UCLASS()
class CHUCK3D_API ACigarettePickup : public AActor
{
    GENERATED_BODY()
public:
    ACigarettePickup();
    virtual void Tick(float DeltaSeconds) override;
    /** Spawn one flying out of a broken thing at From (Launch: initial velocity). */
    static ACigarettePickup* Spawn(UWorld* World, const FVector& From, const FVector& Launch, float GroundZ);
    static ACigarettePickup* SpawnGolden(UWorld* World, const FVector& At);
    /** The captain's golden carton (the ship's chest, 2026-11-03): 40 cigarettes and the golden leaf's stamina lock, taken
     *  once (it does not come back after a death). Thrown from From, landing on GroundZ. */
    static ACigarettePickup* SpawnCarton(UWorld* World, const FVector& From, const FVector& Launch, float GroundZ);
    static constexpr int32 CartonCigarettes = 40;
    bool IsCarton() const { return bCarton; }
    /** How long it lies there before he can have it (a carton tossed at his feet must be seen first). */
    void SetCollectDelay(float Seconds) { CollectDelay = Seconds; }
    bool IsGoldenAvailable() const { return bGolden && !bCollected; }
    /** A softer, quieter aura (the ship's main top, user 2026-11-09: a gentle glow, not dramatic). */
    // Its light is shadowed: unshadowed, it lit Chuck's fur strands right through him.
    void SetSoftAura();
    // Pocketed when Chuck's centre comes this close (horizontal, cm), once it can be.
    static constexpr float CollectRadius = 26.f;
    float CollectDelay = .35f;   // it visibly pops out first
    /** Count cigarettes hopping out of Base, spread round, landing on Ground. */
    static void Burst(UWorld* World, const FVector& Base, int32 Count, float Ground);
    /** Live pickups (tests). */
    static int32 CountInWorld(UWorld* World);
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY() UStaticMeshComponent* Mesh;
    UPROPERTY() TArray<USoundBase*> PickupSounds;
    FVector Velocity = FVector::ZeroVector;
    FRotator Spin = FRotator::ZeroRotator;
    float Ground = 0;
    float Age = 0;
    bool bLanded = false;
    bool bGolden = false, bCollected = false, bCarton = false;
    uint32 CollectedGeneration = 0;
    // Golden: an ordinary cigarette inside a soft gold aura (halo, rising motes, light).
    void AddGoldenAura();
    void TickGoldenAura();
    UPROPERTY() UStaticMeshComponent* Halo = nullptr;
    UPROPERTY() UStaticMeshComponent* OuterHalo = nullptr;
    UPROPERTY() UStaticMeshComponent* Wisp = nullptr;
    UPROPERTY() UInstancedStaticMeshComponent* Motes = nullptr;
    UPROPERTY() UPointLightComponent* Glow = nullptr;
    UPROPERTY() UMaterialInstanceDynamic* HaloMaterial = nullptr;
    UPROPERTY() UMaterialInstanceDynamic* OuterMaterial = nullptr;
    UPROPERTY() UMaterialInstanceDynamic* WispMaterial = nullptr;
    UPROPERTY() UMaterialInstanceDynamic* MoteMaterial = nullptr;
    UPROPERTY() UStaticMesh* AuraSphere = nullptr;
    UPROPERTY() UStaticMesh* AuraMote = nullptr;
    float AuraPhase = 0;
    bool bSoftAura = false;
};
