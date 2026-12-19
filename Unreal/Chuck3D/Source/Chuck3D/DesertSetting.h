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
    static ADesertSetting* Arrive(UWorld* World, float Drop = 420.f, FVector* OutLanding = nullptr, FVector* OutDown = nullptr);   // (12-17: how high over the slipface; where)
    virtual void Tick(float DeltaSeconds) override;

    int32 GetTriangles() const { return Triangles; }
    int32 GetMissing() const { return Missing; }
    int32 GetMesas() const { return MesaCount; }
    int32 GetBoulders() const { return Boulders; }
    bool IsBuilt() const { return !Steps.Num(); }
    /** Seconds he has spent sliding on a slipface since the region woke. */
    float GetSlideSeconds() const { return SlideSeconds; }
    bool IsSliding() const { return bSliding; }
    /** (2026-12-18, DesertSand.cpp) the gusts, 0..1: the wind's recorded loop rises and falls with them. */
    void SetWindGust(float Gust);
    // (2026-12-16, slice 2: DesertAreas.cpp) the four opening areas' things
    int32 GetTents() const { return Tents; }
    int32 GetFires() const { return Fires; }
    int32 GetPalms() const { return Palms; }
    int32 GetReeds() const { return Reeds; }
    int32 GetPoolTris() const { return PoolTris; }
    int32 GetWallPiers() const { return WallPiers; }
    int32 GetPillars() const { return Pillars; }
    int32 GetScrubs() const { return Scrubs; }
    int32 GetOrcs() const { return Orcs; }
    int32 GetSkeletons() const { return Skeletons; }
    int32 GetSacks() const { return Sacks; }
    int32 GetCigGrass() const { return CigGrass; }
    int32 GetChests() const { return Chests; }
    // (2026-12-17, slice 3: DesertEast.cpp) the road east
    int32 GetTornEdges() const { return TornEdges; }
    int32 GetSlabPieces() const { return SlabPieces; }
    int32 GetSlabLamps() const { return SlabLamps; }
    int32 GetE1Cars() const { return E1Cars; }
    int32 GetE1Walls() const { return E1Walls; }
    int32 GetE1Columns() const { return E1Columns; }
    int32 GetE1Bushes() const { return E1Bushes; }
    int32 GetGoneMesas() const;
    // (2026-12-17, E2) the jungle wedge
    int32 GetE2Torn() const { return E2Torn; }
    int32 GetE2Trees() const { return E2Trees; }
    int32 GetE2Ferns() const { return E2Ferns; }
    int32 GetE2Snakes() const { return E2Snakes; }
    int32 GetE2Debris() const { return E2Debris; }
    int32 GetE2Walls() const { return E2Walls; }
    int32 GetE2Stream() const { return E2StreamCells; }
    /** Rain streaks drawn last frame, and how many drops were outside the slab's box (should be none). */
    int32 GetRainShown() const { return RainShown; }
    int32 GetRainOutside() const { return RainOutside; }
    bool IsRainHeard() const;
    const TArray<TObjectPtr<AActor>>& GetLife() const { return Life; }
    /** The orcs, skeletons, sacks, grass and chest afresh (a respawn from the menu, the tests). */
    void SpawnLife();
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
    void BuildScrub();
    void BuildArch();
    void BuildCamp();
    void BuildOasis();
    void BuildRuinHouse();
    void BuildEast1();
    void BuildEast2();
    void BuildTorn(float X0, float X1, float Y0, float Y1, const TCHAR* Name, float Reach = 1e9f);   // (12-17) torn edges and the Astral under a stretch of the road east
    void TickEastRain(float Dt);
    FVector RainBoxPoint(FRandomStream& R, bool bAnywhere) const;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Rain;
    UPROPERTY() TObjectPtr<UAudioComponent> RainSound;
    TArray<FVector> Drops;
    int32 E2Torn = 0, E2Trees = 0, E2Ferns = 0, E2Snakes = 0, E2Debris = 0, E2Walls = 0, E2StreamCells = 0;
    int32 TornEdges = 0, SlabPieces = 0, SlabLamps = 0, E1Cars = 0, E1Walls = 0, E1Columns = 0, E1Bushes = 0, RainShown = 0, RainOutside = 0;
    UPROPERTY() TArray<TObjectPtr<AActor>> Life;
    UPROPERTY() TArray<TObjectPtr<AActor>> E2SnakeActors;   // (E2: kept apart from Life, which the menu respawns)
    int32 Tents = 0, Racks = 0, Drums = 0, Fires = 0, Palms = 0, Reeds = 0, PoolTris = 0, WallPiers = 0, Flags = 0, Pillars = 0, Scrubs = 0, Acacias = 0;
    int32 Orcs = 0, Skeletons = 0, Sacks = 0, CigGrass = 0, Chests = 0;

    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Day;   // the sun, the sky's light, the fog, the look: off until he is here
    UPROPERTY() TObjectPtr<class UPostProcessComponent> Look;
    UPROPERTY() TObjectPtr<USkyLightComponent> SkyFill;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Loops;
    UPROPERTY() TObjectPtr<UAudioComponent> WindLoop;
    TArray<TFunction<void()>> Steps;
    bool bAwake = false, bSliding = false, bSaved = false;
    float SlideSeconds = 0.f, SavedFriction = 8.f, SavedBraking = 2048.f;
    int32 Triangles = 0, Missing = 0, MesaCount = 0, Boulders = 0;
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
