#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DockShips.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UProceduralMeshComponent;

/**
 * The midday harbour's traffic (Claude, 2026-12-29; the user: one of the new ships at a time, in the open water off the
 * harbour's mouth, always under way: in from the sea, slowly about, slowly out until she is lost to sight, then the next).
 * Three ships take turns on one course: up the bay east of the fortress's rock, round off the mouth, out west of the rock.
 * Slow close in, quicker the farther off she is (where the eye can't tell), and she thins into the haze at both ends.
 * Only on his return (BuildDockMidday); the ships of the first morning are the docks' own small craft, untouched.
 */
UCLASS()
class CHUCK3D_API ADockShips : public AActor
{
    GENERATED_BODY()
public:
    ADockShips();
    static ADockShips* Open(UWorld* World);
    static ADockShips* Get(const UWorld* World);
    virtual void Tick(float Dt) override;
    /** How many are to be seen now (one, or none in the gap between two). */
    int32 Shown() const;
    /** The three loaded, the course over deep water all the way, clear of the rocks and the harbour lights, its turn off the
     *  mouth and not in the harbour, and the turns taken in order (logs CHUCK_SHIPS_CHECK). */
    bool Check() const;
    /** Tests and stills: at this share of her course (0 to 1), as this ship. */
    void PutAt(int32 Which, float Share);
private:
    struct FCraft { FName Name; TArray<UStaticMeshComponent*> Parts; float Draft = 0.f, Length = 0.f; };
    TArray<FCraft> Craft;
    UPROPERTY() USceneComponent* Hull = nullptr;
    UPROPERTY() UProceduralMeshComponent* Wake = nullptr;
    TArray<FVector2D> Way; TArray<float> Along;   // the course every few metres, and how far along each point is
    int32 Now = 0; float At = 0.f, Clock = 0.f, Gap = 0.f, Heel = 0.f, Yaw = 0.f;
    FVector2D Point(float S) const;
    float Pace(const FVector2D& P) const;
    void Place(float Dt);
    void Show(int32 Which);
};
