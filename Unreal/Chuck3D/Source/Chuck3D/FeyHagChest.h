#pragma once
#include "CoreMinimal.h"
#include "ChuckBreakable.h"
#include "FeyHagChest.generated.h"

class UProceduralMeshComponent;
class UPointLightComponent;
class ACigarettePickup;

// The hag's chest (Claude, 2026-12-06; docs/regions/FEYWILD.md, the hag's cottage). The user: "make the hag's cottage open
// and explorable with a gold leaf containing chest inside". In the cottage's back corner, iron-bound, its barrel lid on a
// hinge along the back. Opened by Interact (close, facing it) or a slash; the lid swings back, a warm light comes up from
// inside, and a golden carton (ACigarettePickup::SpawnCarton, as the captain's; 2026-12-30, before it a single golden leaf)
// is thrown out onto the floor before it. Once taken it stays taken for the session: the chest is built open and empty after a reload.
UCLASS()
class CHUCK3D_API AFeyHagChest : public AChuckBreakable
{
    GENERATED_BODY()
public:
    AFeyHagChest();
    virtual void Tick(float DeltaSeconds) override;
    /** At World (on the floor), its front (local +X) facing Yaw. */
    static AFeyHagChest* Spawn(UWorld* World, const FVector& At, float Yaw);
    static AFeyHagChest* Get(const UWorld* World);   // (the hag's: not the desert's)
    /** (2026-12-16) The Collided Desert's ruins chest (2D PHASE-13.md 6: the captain's chest's language): the same chest, a carton of
     *  cigarettes inside, as the captain's. Opened by Interact or a slash; it drops the carton once. */
    static AFeyHagChest* SpawnDesert(UWorld* World, const FVector& At, float Yaw);
    /** The chest he can open from where he stands, if any (Interact). */
    static AFeyHagChest* Reachable(const UWorld* World, const AActor* Chuck);
    bool IsDesert() const { return bCarton; }
    bool HasDroppedCarton() const { return bCarton && bDropped; }
    virtual void Break(const FVector& Swing) override;
    bool CanInteract(const AActor* Chuck) const;
    void Open();
    bool IsOpen() const { return bOpen; }
    float GetLidAngle() const { return LidAngle; }
    bool HasDroppedLeaf() const { return bDropped; }
    ACigarettePickup* GetLeaf() const { return Leaf.Get(); }
    static bool bTaken;   // (this session: the leaf has come out of it)
    static constexpr float W = 76.f;
    static constexpr float D = 48.f;
    static constexpr float Body = 34.f;
    static constexpr float Dome = 13.f;
    static constexpr float LidOpen = 104.f;
    static constexpr float LidTime = 1.1f;
protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void Build();
    UPROPERTY() UProceduralMeshComponent* BodyMesh = nullptr;
    UPROPERTY() USceneComponent* Hinge = nullptr;
    UPROPERTY() UProceduralMeshComponent* Lid = nullptr;
    UPROPERTY() UPointLightComponent* Glow = nullptr;
    TWeakObjectPtr<ACigarettePickup> Leaf;
    bool bOpen = false, bDropped = false, bCarton = false;
    float OpenClock = 0.f, LidAngle = 0.f;
};
