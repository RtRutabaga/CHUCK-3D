#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DesertSetting.generated.h"

class UProceduralMeshComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UAudioComponent;
class USoundBase;
struct FMapSurf;

/** (2026-12-27, DesertProps.cpp) the dock's barrel, centre and long axis in Parent's space (90 cm long at scale 1). */
class UStaticMeshComponent* PlaceDockBarrel(class AActor* Owner, class USceneComponent* Parent, const FVector& Centre, const FVector& Axis, float Turn = 0.f, float Scale = 1.f, bool bSolid = true);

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
    virtual void EndPlay(const EEndPlayReason::Type Why) override;

    int32 GetTriangles() const { return Triangles; }
    int32 GetSkirts() const { return Skirts; }   // (2026-12-30) the open edges of its grounds hung with a skirt
private: int32 Skirts = 0; public:
    int32 GetMissing() const { return Missing; }
    int32 GetE4Devils() const { return E4Devils; }
    // (2026-12-22, E5) the courtyard
    int32 GetVeils() const { return Veils; }
    int32 GetVeilRegions() const { return VeilRegions; }   // E1-E6, those with any
    int32 GetE5Knights() const { return E5Knights; }
    int32 GetE5Banners() const { return E5Banners; }
    int32 GetE5Merlons() const { return E5Merlons; }
    int32 GetE5Swords() const { return E5Swords; }
    int32 GetE5Trees() const { return E5Trees; }
    int32 GetE5Ivy() const { return E5Ivy; }
    int32 GetE5Props() const { return E5Props; }
    int32 GetE5Climbs() const { return E5Climbs; }
    int32 GetMesas() const { return MesaCount; }
    // (2026-12-23, E6)
    int32 GetE6Ridges() const { return E6Ridges; }
    int32 GetE6Seracs() const { return E6Seracs; }
    int32 GetE6Climbs() const { return E6Climbs; }
    bool IsE7Built() const { return E7Hops == 5 && E7Climbs == 2 && E7Grips == 11 && E7Trees >= 4 && E7Plants > 20 && E7Props > 20 && E7Awning; }
    int32 GetE7Life() const { return E7Life; }
    int32 GetE7Bounces() const { return E7Bounces; }
    bool IsE8Built() const { return E8Isles == 10 && E8Causeways == 4 && E8Boxes.Num() == 7 && E8Climbs == 1 && E8Wind.Num() == 2 && E8Clouds.Num() == 3 && E8WindSound && E8Trees > 20 && E8Plants > 200 && E8Props > 60; }
    float GetE8Clock() const { return E8Clock; }
    UProceduralMeshComponent* GetE8Rift() const { return E8Rift; }
    int32 GetE8Leaps() const { return E8Leaps; }
    int32 GetE8Landings() const { return E8Landings; }
    int32 GetFlakesShown() const { return FlakesShown; }
    class ADesertDragon* GetDragon() const { return Dragon; }
    int32 GetIceGroans() const { return Groans; }
    bool IsIceSliding() const { return bIceSliding; }
    float GetIceSeconds() const { return IceSeconds; }
    float GetIceTop() const { return IceTop; }
    int32 GetBoulders() const { return Boulders; }
    int32 GetTails() const { return Tails; }
    const TArray<FVector>& GetTailsBuilt() const { return TailsBuilt; }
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
    int32 GetOasisPapyrus() const { return OasisPapyrus; }
    int32 GetOasisLilies() const { return OasisLilies; }
    int32 GetOasisShrubs() const { return OasisShrubs; }
    int32 GetOasisTufts() const { return OasisTufts; }
    int32 GetOasisFlies() const { return Flies.Num(); }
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
    int32 GetCapsSolid() const { return CapsSolid; }
    int32 GetCapsHollow() const { return CapsHollow; }
    // (2026-12-17, E2) the jungle wedge
    int32 GetE2Torn() const { return E2Torn; }
    int32 GetE2Trees() const { return E2Trees; }
    int32 GetE2Ferns() const { return E2Ferns; }
    int32 GetE2Snakes() const { return E2Snakes; }
    int32 GetE2Debris() const { return E2Debris; }
    int32 GetE2Walls() const { return E2Walls; }
    int32 GetE2Stream() const { return E2StreamCells; }
    // (2026-12-19, E3) the Feywild mass and its rift
    int32 GetE3Torn() const { return E3Torn; }
    int32 GetE3Trees() const { return E3Trees; }
    int32 GetE3Plants() const { return E3Plants; }
    int32 GetE3Caps() const { return E3Caps; }
    int32 GetE3Pools() const { return E3Pools; }
    int32 GetE3Islands() const { return E3Islands; }
    int32 GetE3Redcaps() const { return E3Redcaps; }
    int32 GetE3Walls() const { return E3Walls; }
    int32 GetE3Pollen() const { return E3PollenBeds; }
    int32 GetE3Bounces() const { return E3Bounces; }
    /** (E3) the crossing's pieces (desert frame): each sod island's middle and top, its radius; the bounce cap's middle and top; the
     * butte's middle and top. */
    struct FE3Hop { FVector At; float R = 0.f; };
    const TArray<FE3Hop>& GetE3Hops() const { return E3Hops; }
    FVector GetE3Cap() const { return E3Cap; }
    float GetE3CapR() const { return E3CapR; }
    FVector GetE3Butte() const { return E3Butte; }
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
    void BuildTails();   // (2026-12-24) the wind's tails of sand behind boulders and scrub
    void AddTail(float X, float Y, float Size) { TailsAt.Add(FVector(X, Y, Size)); }
    TArray<FVector> TailsAt, TailsBuilt; int32 Tails = 0;
    void BuildMesa(int32 Index, FMapSurf& S);
    void BuildFar();
    void BuildRuins();
    void BuildLight();
    void TickSlide(float Dt);
    void BuildScrub();
    void BuildArch();
    void BuildCamp();
    void BuildOasis();
    void BuildOasisGrove();   // (2026-12-19, DesertOasis.cpp) date palms, papyrus, lilies, oleander, grass
    void TickOasis(float Dt);
    struct FFly { FVector Home, At, To, V; float Wait = 0.f, Phase = 0.f; };
    TArray<FFly> Flies;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> FlyMeshes;
    int32 OasisPapyrus = 0, OasisLilies = 0, OasisShrubs = 0, OasisTufts = 0;
    void BuildRuinHouse();
    void SolidCaps();   // (2026-12-27, DesertProps.cpp) the large mushrooms' collision
    int32 CapsSolid = 0, CapsHollow = 0;
    void BuildEast1();
    void BuildEast2();
    void BuildEast3();
    void BuildEast4();
    void WakeEast4();
    void TickEast4();
    // (2026-12-23, DesertVeil.cpp) the oil slick round every piece of another world: lines gathered as the east is built, hung at its end
    struct FVeilLine { TArray<FVector> P; float H = 140.f; bool bClosed = false; int32 Region = 1; };
    TArray<FVeilLine> VeilLines; int32 Veils = 0, VeilRegions = 0;
    void VeilLine(int32 Region, const TArray<FVector>& P, float Height, bool bClosed);   // Height < 0: hanging
    void VeilField(int32 Region, TFunctionRef<float(float, float)> Field, float Level, float X0, float X1, float Y0, float Y1, float Height, TFunctionRef<float(float, float)> Ground, TFunctionRef<bool(float, float)> Keep);
    void BuildVeils();
    void BuildEast5();   // (2026-12-22, DesertEast5.cpp) the courtyard, its knights, the tear, the yard and the deck
    void BuildWreck();   // (2026-12-23, DesertWreck.cpp)
    void BuildCastleWoods();   // (2026-12-23, DesertCastle.cpp)
    // (2026-12-23, DesertEast6.cpp) E6, the frozen world: snow, ice underfoot, the channel that slides him, the snowfall
    void BuildEast6();
    void BuildEast7();   // (2026-12-24, DesertEast7.cpp) E7, nine worlds: the line of moves through them, their creatures, the awning's throw
    void WakeEast7();
    void TickEast7(float Dt);
    // (2026-12-25, DesertEast8.cpp) E8, the archipelago: islands, causeways, the pieces adrift that carry him, the wind, the leaf's leap
    void BuildEast8();
    void WakeEast8();
    void TickEast8(float Dt);
    UProceduralMeshComponent* E8Skin(const TCHAR* Name, FMapSurf& S, int32 World, bool bSolid);
    UPROPERTY() TArray<TObjectPtr<class UBoxComponent>> E8Boxes;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> E8Rift;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> E8Wind;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> E8Clouds;
    UPROPERTY() TObjectPtr<class UAudioComponent> E8WindSound;
    TWeakObjectPtr<class ACigarettePickup> E8Leaf;
    int32 E8Isles = 0, E8Causeways = 0, E8Climbs = 0, E8Trees = 0, E8Plants = 0, E8Props = 0, E8Crumbs = 0, E8Leaves = 0, E8Leaps = 0, E8Landings = 0;
    float E8Clock = 0.f, E8LeafWait = 0.f, E8WindLevel = 0.f; bool bE8Column = false, bE8OnWall = false, bE8Leaping = false;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> E7Awning;
    UPROPERTY() TObjectPtr<class USoundBase> E7FlapSound;
    int32 E7Hops = 0, E7Climbs = 0, E7Grips = 0, E7Trees = 0, E7Plants = 0, E7Props = 0, E7Life = 0, E7Bounces = 0; float E7Squash = 0.f, E7PrevFeet = 0.f; FVector E7PrevAt = FVector::ZeroVector;
    void TickEast6(float Dt);
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Snowfall;
    UPROPERTY() TObjectPtr<class ADesertDragon> Dragon;                 // (2026-12-24)
    UPROPERTY() TObjectPtr<class UAudioComponent> IceSound;
    UPROPERTY() TArray<TObjectPtr<class USoundBase>> IceGroans;
    float IceVol = 0.f, NextGroan = 3.f; int32 Groans = 0;
    TArray<FVector> Flakes; int32 FlakesShown = 0, E6Ridges = 0, E6Seracs = 0, E6Climbs = 0;
    bool bIceSaved = false, bIceSliding = false; float IceFriction = 8.f, IceSeconds = 0.f, IceTop = 0.f;
    int32 E5Trees = 0, E5Plants = 0, E5Tufts = 0, E5Ivy = 0;
    void WakeEast5();
    void TickEast5();
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> E5Embers;
    int32 E5Knights = 0, E5Banners = 0, E5Merlons = 0, E5Props = 0, E5Climbs = 0, E5Swords = 0;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> E4Embers;
    int32 E4Devils = 0;
    void TickEast3(float Dt);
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
    UPROPERTY() TArray<TObjectPtr<AActor>> E3RedcapActors;
    UPROPERTY() TObjectPtr<USoundBase> E3BounceSound;
    int32 E3Torn = 0, E3Trees = 0, E3Plants = 0, E3Caps = 0, E3Pools = 0, E3Islands = 0, E3Redcaps = 0, E3Walls = 0, E3PollenBeds = 0, E3Bounces = 0;
    TArray<FE3Hop> E3Hops; FVector E3Cap = FVector::ZeroVector, E3Butte = FVector::ZeroVector; float E3CapR = 0.f, E3PrevFeet = 0.f, E3CapSquash = 0.f;
    FVector E3PrevAt = FVector::ZeroVector;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> E3CapMesh;
    int32 Tents = 0, Racks = 0, Drums = 0, Fires = 0, Palms = 0, Reeds = 0, PoolTris = 0, WallPiers = 0, Flags = 0, Pillars = 0, Scrubs = 0, Acacias = 0;
    int32 Orcs = 0, Skeletons = 0, Sacks = 0, CigGrass = 0, Chests = 0;

    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Day;   // the sun, the sky's light, the fog, the look: off until he is here
    UPROPERTY() TObjectPtr<class UPostProcessComponent> Look;
    UPROPERTY() TObjectPtr<USkyLightComponent> SkyFill;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Loops;
    UPROPERTY() TObjectPtr<UAudioComponent> WindLoop;
    UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> SandHaze;   // (2026-12-19) thicker with the gusts
    TArray<TFunction<void()>> Steps;
    bool bAwake = false, bSliding = false, bSaved = false;
    float SlideSeconds = 0.f, SavedFriction = 8.f, SavedBraking = 2048.f;
    int32 Triangles = 0, Missing = 0, MesaCount = 0, Boulders = 0;
};

FVector DesertOrigin();
bool DesertLavaSwallows(const FVector& Feet);
FVector DesertWorld(const FVector& Local);
FVector DesertLocal(const FVector& World);
FRotator DesertSunRot();   // the way the late sun's light travels
bool InDesert(const FVector& World);
int32 DesertSpotOf(const FString& Key);
FVector DesertSpotWorld(int32 Index);
float DesertSpotYaw(int32 Index);
FVector DesertRespawn(const FVector& World);
/** -ChuckChultTest -ChuckDesertTest (DesertTest.cpp). */
void ReviewDesert(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
