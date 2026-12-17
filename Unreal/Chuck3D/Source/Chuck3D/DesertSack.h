#pragma once
#include "CoreMinimal.h"
#include "ChuckBreakable.h"
#include "DesertSack.generated.h"

class UProceduralMeshComponent;

// The orc camp's sacks (Claude, 2026-12-16; docs/regions/COLLIDED-DESERT.md; the 2D game's PHASE-13.md 4: "several scratchable sacks
// around the camp ... the same scratchable sack ... used in the Waterdeep pantry"). A burlap sack standing on the sand, tied at its
// neck. A slash splits it along the swing: it slumps, its grain pours out into a little heap before it, with the shred's rustle, and
// whatever cigarettes it held hop out. No collision of its own (as every breakable): he walks round it, the slash finds it.
UCLASS()
class CHUCK3D_API ADesertSack : public AChuckBreakable
{
    GENERATED_BODY()
public:
    ADesertSack();
    virtual void Tick(float DeltaSeconds) override;
    virtual void Break(const FVector& Swing) override;
    /** On the ground at World (its foot), turned Yaw; Seed varies its shape and colour. */
    static ADesertSack* Spawn(UWorld* World, const FVector& At, float Yaw, int32 Seed, int32 InCigarettes);
    float GetSpill() const { return Spill; }
    static int32 Split;   // (the session's split sacks, for the tests)
private:
    void BuildWhole();
    void BuildSlumped(float Pour);
    UPROPERTY() UProceduralMeshComponent* Mesh = nullptr;
    UPROPERTY() UProceduralMeshComponent* Heap = nullptr;
    int32 Seed = 0;
    float Spill = 0.f, Clock = 0.f;
    FVector2D Cut = FVector2D(1, 0);   // the split's way, in its own frame
};
