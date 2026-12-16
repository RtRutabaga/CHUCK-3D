#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DesertSetting.generated.h"

class UProceduralMeshComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UAudioComponent;
struct FMapSurf;

/**
 * The Collided Desert (Claude, 2026-12-16; docs/regions/COLLIDED-DESERT.md), the 2D game's Phase 13, slice 1: the opening desert in the
 * late afternoon. A basin of dunes (their slipfaces east, away from the wind) ringed by buttes and mesas of layered sandstone, with
 * gaps north to the orc camp's canyon, west to the oasis cove, south to the ruins' pan and east into a winding slot canyon, the way
 * on toward the collision. The dunes and the rock hide every piece of the collision from the opening area (DesertTest.cpp audits it).
 * He arrives out of the sky through the cabin's portal, onto a slipface, and comes down it in the sand: nothing of the cabin here.
 */
UCLASS()
class CHUCK3D_API ADesertSetting : public AActor
{
    GENERATED_BODY()
public:
    ADesertSetting();
    static ADesertSetting* Get(const UWorld* World);
    /** The region, built a piece a frame (the cabin's portal readies it once it opens). */
    static ADesertSetting* Ready(UWorld* World);
    /** The region, whatever is left of it built now; whatever stage stood goes dark and still. */
    static ADesertSetting* Enter(UWorld* World);
    /** Through the cabin's portal: the region entered, and he drops out of the sky onto a slipface near the arrival spot. */
    static ADesertSetting* Arrive(UWorld* World);
    virtual void Tick(float DeltaSeconds) override;

    int32 GetTriangles() const { return Triangles; }
    int32 GetMissing() const { return Missing; }
    int32 GetMesas() const { return MesaCount; }
    bool IsBuilt() const { return !Steps.Num(); }
    /** Seconds he has spent sliding on a slipface since the region woke. */
    float GetSlideSeconds() const { return SlideSeconds; }
    bool IsSliding() const { return bSliding; }
    /** A slipface near a point (desert frame): the spot on it, and the way down it. */
    static bool FindSlipface(const FVector2D& Near, float Reach, FVector& OutAt, FVector& OutDown);

private:
    void Build();
    void RunStep();
    void Wake();
    UProceduralMeshComponent* Emit(const TCHAR* Name, FMapSurf& S, const TCHAR* Material, bool bSolid, bool bShadow);
    void BuildSandChunk(int32 Cx, int32 Cy);
    void BuildMesa(int32 Index, FMapSurf& S);
    void BuildFar();
    void BuildRuins();
    void BuildLight();
    void TickSlide(float Dt);

    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Day;   // the sun, the sky's light, the fog, the look: off until he is here
    UPROPERTY() TObjectPtr<class UPostProcessComponent> Look;
    UPROPERTY() TObjectPtr<USkyLightComponent> SkyFill;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Loops;
    TArray<TFunction<void()>> Steps;
    bool bAwake = false, bSliding = false, bSaved = false;
    float SlideSeconds = 0.f, SavedFriction = 8.f, SavedBraking = 2048.f;
    int32 Triangles = 0, Missing = 0, MesaCount = 0;
};

FVector DesertOrigin();
FVector DesertWorld(const FVector& Local);
FVector DesertLocal(const FVector& World);
bool InDesert(const FVector& World);
int32 DesertSpotOf(const FString& Key);
FVector DesertSpotWorld(int32 Index);
float DesertSpotYaw(int32 Index);
FVector DesertRespawn(const FVector& World);
/** -ChuckChultTest -ChuckDesertTest (DesertTest.cpp). */
void ReviewDesert(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
