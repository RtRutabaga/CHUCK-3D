#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CitySetting.generated.h"

class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UAudioComponent;
struct FMapSurf;
/** (one building's lot, CitySetting.cpp's BuildLot; 2026-12-10: here, for the day city's CityDay.cpp too) */
struct FCityLot
{
    FVector2D Min = FVector2D::ZeroVector, Max = FVector2D::ZeroVector;
    int32 Front = 0;          // 0 +X, 1 -X, 2 +Y, 3 -Y
    float H = 2000.f;         // its roof (the parapet stands on it)
    int32 Rows = 3;           // floors of windows over the shop floor
    float Floor = 350.f;
    int32 Style = 0;          // 0 brick, 1 stone, 2 render
    bool bInner = true;
    bool bFireEscape = false;
    bool bLadder = false;     // a plain wall ladder from the ground to its roof (the low sheds and annexes)
    bool bBareRoof = false;   // (2026-12-11) no hatch, AC units or water tower on its roof (a rooftop route crosses it)
    bool bShops = true;       // a shopfront, a shutter or a door at its foot (not on the annexes)
};

/**
 * The rainy city's first street (Claude, 2026-12-08; docs/regions/CITY.md): the night street Zephyros' throw lands Chuck in,
 * the 2D game's "contained arrival" (PHASE-10.md section 11) and the start of the night city when its plan is approved.
 * After the user's References/City/night-street.png: a narrow street of brick and stone between tall lit buildings, wet
 * asphalt with puddles, curbs and slab sidewalks with fallen maple leaves, lamp posts, a dumpster and bin bags, fire
 * escapes, a viaduct across the far end, an Art Deco tower lit against a dark overcast sky; and it rains.
 *
 * The frame: X along the street (the throw comes down it toward +X), Y across (+Y the far side), Z up from the road's
 * surface, in cm. The street is closed at -X by a building across it; past the viaduct at +X the street is broken off into
 * Astral blocks (the 2D game's rule: no hidden wall where the street would run on).
 *
 * Everything is one material, M_CityStreet (Tools/create_city_assets.py: vertex alpha picks the surface, RGB tints it).
 */
namespace City
{
    constexpr float RoadHalf = 650.f;        // the road, curb to curb
    constexpr float CurbW = 30.f, CurbH = 15.f;
    constexpr float WalkOut = 1150.f;        // the sidewalk's back edge: the building faces
    constexpr float MinX = -9600.f;          // N1's west end: the building across it
    // The night city's plan (CITY.md "Night city layout"): N1 along X at Y 0; N2 along X at N2Y from N2X0; N4 along Y at N4X;
    // the highway (N5) along Y from HwyX0 to HwyX1 (its east sidewalk to YardX0); the sewer works (N6) east of it. Streets
    // end at EndS / EndN (and N2 at N2X0) in Astral breaks; the outer building rows reach OuterS / OuterN.
    constexpr float N2Y = 9500.f, N2X0 = -6000.f, N4X = 10000.f;
    constexpr float HwyX0 = 17300.f, HwyX1 = 20800.f, YardX0 = 21300.f, YardX1 = 25500.f, EastX = 28500.f;
    constexpr float YardY0 = 1500.f, YardY1 = 9000.f;
    constexpr float EndS = -6000.f, EndN = 15500.f, OuterS = -7600.f, OuterN = 17100.f;
    // (2026-12-09, traffic) The highway's two ends go into tunnels under a building (CityTraffic.cpp's vehicles come out of
    // one and go into the other): each mouth TunnelLen inside the street's end, each back wall TunnelBack beyond it.
    constexpr float TunnelLen = 1800.f, TunnelBack = 700.f;
    inline bool InHighwayTunnel(float Y, float Margin = 0.f) { return Y < EndS + TunnelLen + Margin || Y > EndN - TunnelLen - Margin; }
    // (2026-12-08, the summits) The Art Deco tower on the N2/N4 corner: its square lot (DecoSize each way from DecoX0/DecoY0),
    // the alley behind it (DecoAlley wide), then the building behind.
    constexpr float DecoX0 = N4X + 1150.f, DecoY0 = N2Y + 1150.f, DecoSize = 3000.f, DecoAlley = 400.f;
    /** Where the throw leaves him (the sidewalk on the near side, local, on the ground), and the first spot by the curbside bin. */
    const FVector ImpactAt(-380.f, -870.f, CurbH);
    const FVector BinAt(330.f, -1060.f, CurbH);
    const FVector SpotAt(150.f, -900.f, CurbH);
    constexpr float SpotYaw = 160.f;         // facing back up the street, toward where he fell from
    // (2026-12-09, CITY.md "One big city in the distance"; CityMetropolis.cpp) The metropolis round it, in the same frame: the
    // river west of the night city (its banks), the bay's shore south, the elevated rail line north, how far it all reaches,
    // and the downtown landmarks 2-3 km west where the day city will stand.
    constexpr float RiverX0 = -112000.f, RiverX1 = -80000.f, BayY = -272000.f, RailY = 56000.f, MetroRadius = 560000.f;
    const FVector2D DowntownAt(-260000.f, 0.f), SpireAt(-240000.f, 20000.f), ClockAt(-188000.f, -36000.f);
    // (2026-12-10: the middle glass tower moved 160 m south, out of the day city's footprint)
    const FVector2D GlassAt[3] = {FVector2D(-212000.f, 28000.f), FVector2D(-228000.f, -28000.f), FVector2D(-276000.f, -28000.f)};
    // (2026-12-10, CITY.md "Day city layout") The day city: downtown, its day-local frame at DayAt (X east along D1, Y north,
    // Z up from the road), its footprint DayX0..DayX1 by DayY0..DayY1 (the metropolis leaves it clear). D1, the avenue: four
    // lanes (DRoadHalf), 7 m sidewalks to DWalkOut, from D1X0 to D1X1, its stone skybridge at D1BridgeX; D2 north off it at X 0.
    const FVector DayAt(-240000.f, 0.f, 0.f);
    constexpr float DayX0 = -20000.f, DayX1 = 40000.f, DayY0 = -16000.f, DayY1 = 16000.f;   // (2026-12-12: east to D6)
    constexpr float DRoadHalf = 900.f, DWalkOut = 1600.f, D1X0 = -12000.f, D1X1 = 12000.f, D1BridgeX = 9000.f;
    constexpr float DRowX0 = -15000.f, DRowX1 = 15000.f, DInnerY = 7600.f;
    /** Where he climbs out of the sewer (day-local, the manhole on D1's south sidewalk) and the first day spot. */
    const FVector DayManhole(-6000.f, -1130.f, CurbH);   // (2026-12-12: 120 cm toward the road, its chamber under the sidewalk)
    const FVector DaySpotAt(-5700.f, -1250.f, CurbH);
    // (2026-12-11) D2 and D3: the civic building and its terrace on D2's east; the double arch across D2's north end; the plaza
    // north of it round its fountain; the lane east out of the plaza toward D4 (the Astral past DLaneEndX until D4 is built)
    constexpr float DCivicX0 = 3600.f, DCivicX1 = 8200.f, DTerraceY0 = 2300.f, DTerraceY1 = 7000.f, DTerraceZ = 165.f;
    constexpr float DArchY0 = 7900.f, DArchY1 = 8700.f, DPlazaHalf = 4000.f, DPlazaY1 = 14000.f;
    constexpr float DLaneY0 = 10600.f, DLaneY1 = 12400.f, DLaneEndX = 8000.f;
    const FVector DayFountain(0.f, 11400.f, CurbH);
    const FVector DayPlazaSpot(0.f, 9500.f, CurbH);
    // (2026-12-11) D4, the scaffold quarter: east of the plaza's lane; its own lane on, an alley across it; the Astral past
    // D4LaneEnd
    constexpr float D4X0 = 8000.f, D4LaneY0 = 10800.f, D4LaneY1 = 12200.f, D4LaneEnd = 14200.f, D4AlleyX0 = 11000.f, D4AlleyX1 = 11500.f;
    const FVector DayQuarterSpot(9000.f, 11500.f, CurbH);
    // (2026-12-12) the building site east of D4 across the Astral (building order 4: the crane summit), an island; the
    // party walls over the chasm between; the crane's mast
    constexpr float SiteX0 = 15500.f, SiteX1 = 19500.f, SiteY0 = 8800.f, SiteY1 = 14200.f, PartyY = 11500.f, PartyHalfGap = 90.f;
    const FVector DaySiteSpot(15900.f, 11000.f, CurbH);
    const FVector CraneMast(18900.f, 11500.f, CurbH);
    // (2026-12-12, the user's choice) D6, the collided street: east of the building site across the Astral, reached only by the
    // golden leaf's leap off the crane's counter-jib (its walk at the deck's level out to CraneJibEnd, east). The landing
    // building first (north of the street, the leap onto its roof), then the street east between two rows, broken by the
    // Astral and with Chult's ground come up through it.
    constexpr float CraneDeckZ = CurbH + 4235.f, CraneJibEnd = 20300.f, CraneLeapForward = 750.f, CraneLeapUp = 450.f;
    constexpr float D6X0 = 21300.f, D6X1 = 36000.f, D6RoadY0 = 8900.f, D6RoadY1 = 10300.f, D6Walk = 500.f;
    // (2026-12-13, D6 slice 4) the tear out: in the west face of an Astral mass across the street's east end, the Douglas fir
    // forest at night inside it (a placeholder until the forest region's plan is approved): its centre Y, its opening's
    // half width at the ground and height, the forest pocket's depth and height
    constexpr float TearY = 9600.f, TearHalfW = 300.f, TearH = 1050.f, TearDeep = 1900.f, TearRoof = 1650.f;
    constexpr float D6LandX1 = 24300.f, D6LandY1 = 13800.f, D6LandH = 2600.f, D6RowDepth = 3000.f;
    const FVector LandingTrikeAt(22750.f, 10420.f, 200.f);
    const FVector DayCollidedSpot(22300.f, 10500.f, CurbH);   // (on the north sidewalk by the landing building's fire escape)
    // (2026-12-13, CityHeights.cpp) the tallest tower, north of the plaza (day-local): its middle; the ground it stands on runs
    // north of DayY1 to DTowerY1 over DTowerHalf each way (the metropolis leaves that block clear too)
    const FVector2D TowerAt(0.f, 20000.f);
    constexpr float DTowerHalf = 8000.f, DTowerY1 = 24000.f;
    // D5, the broken overpass south of D1's south towers: where he stands before its first gap (on the deck, 9 m up)
    const FVector DayOverpassSpot(1500.f, -11400.f, 900.f), DayOverpassFarSpot(-8150.f, -11300.f, 900.f);   // (and past its sound wall)
    // (2026-12-18) the way on from its east stub to D6 (CityHeights.cpp BuildInterchange): the stub, the railway past the train, the
    // viaduct's end under the signal gantry, the fallen tower's foot
    const FVector DayOverpassEastSpot(9000.f, -11500.f, 900.f), DayRailwaySpot(15650.f, -5000.f, 300.f), DayTowerSpot(15650.f, 5600.f, 300.f), DayTowerFootSpot(20400.f, 6900.f, 600.f);
    // (2026-12-19, the overpass's parkour) past the crumbling lane, on the sagged span, in the trains' corridor, past the catenary
    const FVector DayGantryFootSpot(11900.f, -11150.f, 678.f), DaySaggedSpot(15140.f, -11150.f, 780.f), DayCorridorSpot(15875.f, -10150.f, 300.f), DayCatenarySpot(15650.f, 200.f, 300.f);
    /** (2026-12-13) The old fir in the tear, day-local: CabinFir()'s other side (CABIN.md). */
    inline FVector TearFir() { return FVector(D6X1 + 1150.f, TearY + 80.f, 2.f); }
    inline FVector DayLocal(float X, float Y, float Z) { return DayAt + FVector(X, Y, Z); }   // (day-local to the city's local)
}

FVector CityOrigin();
inline FVector CityWorld(const FVector& Local) { return CityOrigin() + Local; }
inline FVector CityLocal(const FVector& World) { return World - CityOrigin(); }
bool InCity(const FVector& World);
/** (2026-12-10) In the day city's footprint (CITY.md "Day city layout"). */
bool InCityDay(const FVector& World);
/** (2026-12-10) Up the short ladder from S4's landing to the manhole's lid: he pushes it up and climbs out into the day. */
bool CitySewerExitClimbed(const FVector& World);
/** (2026-12-09) Down the works pit's open shaft or in the tunnel under it: below the void's height, and not a fall to death. */
bool InCitySewer(const FVector& World);
/** (2026-12-12) The manhole's chamber frames (city local): the sewer's and the day city's; and whether he is in either. */
FVector CityManholeSewer();
FVector CityManholeDay();
bool InCityManhole(const FVector& World, bool bDayCity, FVector* Rel = nullptr);
/** (2026-12-09) In the sewer and under its walks' level: in its water (a fall, CITY.md). Feet in world space. */
bool CitySewerWaterSwallows(const FVector& FeetWorld);
/** (2026-12-14, the user: "make floating astral blocks in day city fall hazards") His body (world, his capsule's centre) in
 *  one of the day city's floating Astral blocks: an Astral death, as falling into the Astral is. CityAddFloatingAstral
 *  records each block as it is built (city-local centre, half size, yaw). */
bool CityFloatingAstralSwallows(const FVector& World, float HalfHeight);
void CityAddFloatingAstral(const FVector& LocalCentre, const FVector& Half, float Yaw);
int32 CityFloatingAstralCount();
FVector CityFloatingAstralWorld(int32 Index);   // a block's centre (world), for the tests
float CitySewerWalkZ();
/** (2026-12-10) The toxic works' floor (CITY.md S3), 3.5 m under the canals' walks (local Z). */
float CitySewerWorksZ();
/** (2026-12-10) Feet (world) in the toxic sludge: on its film or in its pool (it slows him and costs Sanity). */
bool CitySewerSludgeAt(const FVector& FeetWorld);
/** Ground speed scale where he stands (world, his capsule's centre): the sludge's .45, otherwise 1. */
float CityGroundSpeedScale(const FVector& World, float HalfHeight);
/** (2026-12-10) Under the sewer's footprint (fallen out of it into the Astral under the cistern, say): local XY only. */
bool UnderCitySewer(const FVector& World);
/** Which of the user's city tracks plays where he is: 0 the night city, 1 the sewer, 2 the day city (DockGameMode's music). */
int32 CityMusicPart(const FVector& World);
bool InCityD6(const FVector& World);
/** The first spot "CityArrival" (world, his capsule's centre) and its facing. */
FVector CitySpawn();
float CitySpawnYaw();
/** The night city's spots, one a place (N1-N6): the dev checkpoint key, its label, where he stands (local, on the
 *  ground) and his facing. */
struct FCitySpot { const TCHAR* Key; const TCHAR* Label; FVector At; float Yaw; };
const TArray<FCitySpot>& CitySpots();
int32 CitySpotOf(const FString& Key);                 // -1: none
FVector CitySpotWorld(int32 Index);                   // his capsule's centre (world)
/** Where a death or fall in the city brings him back (world): the spot of the place he was in. */
FVector CityRespawn(const FVector& World);

UCLASS()
class CHUCK3D_API ACitySetting : public AActor
{
    GENERATED_BODY()
public:
    ACitySetting();
    virtual void Tick(float DeltaSeconds) override;
    /** Hide whatever stage stands (still, dark and silent: there is no way back) and build the street with its light and rain. */
    static ACitySetting* Enter(UWorld* World);
    static ACitySetting* Get(const UWorld* World);
    int32 GetMissing() const { return Missing; }
    int32 GetTriangles() const { return Triangles; }
    int32 GetLamps() const { return Lamps.Num(); }
    int32 GetRainDrops() const { return RainDrops; }
    int32 GetLadders() const { return Ladders; }
    int32 GetLots() const { return Lots; }
    int32 GetFarBuildings() const { return FarBuildings; }
    int32 GetFarTriangles() const { return FarTriangles; }
    /** (2026-12-09) The night city's people (CityPeople.cpp). */
    const TArray<TWeakObjectPtr<class ADockNPC>>& GetPeople() const { return CityNPCs; }
    const TArray<TWeakObjectPtr<class ACityRaccoon>>& GetRaccoons() const { return Raccoons; }
    class ACityAwnings* GetAwnings() const { return Awnings; }
    const TArray<FVector>& GetCigPockets() const { return CigPockets; }
    /** The shaft's opening's centre on the pit's floor, and the tunnel floor's height (local). */
    static FVector SewerShaftTop();
    static float SewerShaftBottom();
    /** (2026-12-08; CITY.md "Summits") Each summit's last climb (local): a ladder's foot, its Out and its top, and where he
     *  stands on the summit. The Art Deco tower's first chimney: its foot (local, on the roof under it) and the way to its
     *  nearer wall. */
    struct FCitySummit { const TCHAR* Key = TEXT(""); FVector Foot = FVector::ZeroVector, Out = FVector::ForwardVector; float Top = 0.f; FVector Stand = FVector::ZeroVector; };
    const TArray<FCitySummit>& GetSummits() const { return Summits; }
    FVector GetChimneyFoot() const { return ChimneyFoot; }
    FVector GetChimneyWall() const { return ChimneyWall; }
    float GetChimneyTop() const { return ChimneyTop; }
    /** The rain's sound and the drops round the view (the throw's descent turns it on early). */
    void SetRain(float Strength);
    /** (the throw's flight high over it) The street's fog, rain and rain's sound off, or back on. */
    void SetStreetVisible(bool bShow);
    /** (2026-12-10) The day city's light (an overcast grey day) or the night's. */
    void SetDay(bool bOn);
    bool IsDay() const { return bDay; }
    int32 GetDayLots() const { return DayLots; }
    int32 GetClimbOuts() const { return ClimbOuts; }
    int32 GetClimbDowns() const { return ClimbDowns; }
private:
    UPROPERTY() TArray<UPointLightComponent*> TearLights;   // (D6 slice 4) the forest's light through the tear
    UPROPERTY() class UExponentialHeightFogComponent* Fog = nullptr;
    UPROPERTY() class UDirectionalLightComponent* Moon = nullptr;
    UPROPERTY() class USkyLightComponent* Sky = nullptr;
    UPROPERTY() class UPostProcessComponent* PostFx = nullptr;
    UPROPERTY() UMaterialInstanceDynamic* SkyMid = nullptr;
    bool bDay = false;
    int32 DayLots = 0, ClimbOuts = 0, ClimbDowns = 0;
    float ClimbOutAt = -1.f;
    /** (2026-12-10, CityDay.cpp) The day city: D1 and the first of D2, its towers, the skybridge, the Astral breaks. */
    void BuildDay(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Leaves, FMapSurf& Astral, FMapSurf& Water, FMapSurf& Falls);
    FVector FountainAt = FVector::ZeroVector;
    /** (2026-12-13, CityHeights.cpp) D5, the broken overpass; the clock tower, the statue's column, the glass tower's cradle
     *  and the spire; and the lifts (the cradle, the spire's hoist): platforms that go by themselves with him on them. */
    void BuildOverpass(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Astral);
    void BuildHeights(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Astral);
    /** (2026-12-18) on from the overpass' east stub to D6: the dropped span, the train, the fallen tower (CityHeights.cpp) */
    void BuildInterchange(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Astral);
    struct FLift
    {
        UProceduralMeshComponent* Mesh = nullptr; UProceduralMeshComponent* Gate = nullptr; UAudioComponent* Hum = nullptr;
        FBox2D Area; float Lo = 0.f, Hi = 0.f, Z = 0.f, V = 0.f, Speed = 300.f, Goal = -1e6f, On = 0.f, Off = 100.f; bool bRode = false;
    };
    TArray<FLift> Lifts;
    UPROPERTY() TArray<UProceduralMeshComponent*> LiftMeshes;
    UPROPERTY() TArray<UAudioComponent*> LiftHums;
    // (2026-12-19) A deck panel that cracks (violet light in its cracks, dust, the crack's sound) and drops into the Astral
    // with an earth rumble: alone, Delay s after he first stands on it; in a group (Group >= 0), all of the group cracks as
    // he stands on any of it and each drops Delay s after that. Back after a death, or once he is 15 m from all its group.
    struct FCrumble
    {
        UProceduralMeshComponent* Mesh = nullptr;
        FVector C = FVector::ZeroVector;   // local: the middle of its top
        FVector2D Half = FVector2D::ZeroVector;
        int32 Group = -1; float Delay = 1.2f;
        uint8 State = 0;   // 0 whole, 1 cracking, 2 falling, 3 gone
        float At = 0.f, Due = 0.f;
        FVector Drop = FVector::ZeroVector, Vel = FVector::ZeroVector; FRotator Rot = FRotator::ZeroRotator, Spin = FRotator::ZeroRotator;
    };
    TArray<FCrumble> Crumbles;
    UPROPERTY() TArray<UProceduralMeshComponent*> CrumbleMeshes;
    UPROPERTY() TArray<class USoundBase*> CrumbleSounds;   // cracks 0-1, rumbles 2-5
    int32 CrumbleDeaths = -1; float CrumbleClock = 0.f;
    /** One panel: Body its mesh (local), Glow its cracks' lines (shown as it cracks), Top its top's middle (local). */
    void AddCrumble(const TCHAR* Name, FMapSurf& Body, FMapSurf& Glow, const FVector& Top, const FVector2D& Half, int32 Group, float Delay);
    void TickCrumbles(float Dt);
    UPROPERTY() UAudioComponent* HighWind = nullptr;
    UPROPERTY() class USkeletalMeshComponent* Statue = nullptr;
    UPROPERTY() UProceduralMeshComponent* FarSpire = nullptr;   // (the metropolis' own, by night only)
    void AddLift(const TCHAR* Name, FMapSurf& S, FMapSurf* Gate, const FBox2D& Area, float Lo, float Hi, float Speed);
    void TickLifts(float Dt);
    void TickDay(float Dt);
    UPROPERTY() UMaterialInterface* Street = nullptr;
    UPROPERTY() UMaterialInstanceDynamic* StreetMid = nullptr;
    UPROPERTY() UInstancedStaticMeshComponent* Rain = nullptr;
    UPROPERTY() UAudioComponent* RainSound = nullptr;
    UPROPERTY() TArray<UPointLightComponent*> Lamps;
    struct FDrop { FVector P = FVector::ZeroVector; float Speed = 900.f, Len = 60.f; };
    TArray<FDrop> Drops;
    FRandomStream Rand;
    float RainK = 1.f;
    int32 Missing = 0, Triangles = 0, RainDrops = 0;
    void Build();
    void BuildLight();
    void BuildBuildings(FMapSurf& S, FMapSurf& Solid);

    void BuildLot(FMapSurf& S, FMapSurf& Solid, const FCityLot& L, FRandomStream& R);
    void AddLadder(FMapSurf& S, const FVector& Foot, const FVector& Out, float Top, const FVector& Lip, bool bRegister = true, float RailOver = 90.f);
    int32 Ladders = 0, Lots = 0;
    TArray<FCitySummit> Summits;
    FVector ChimneyFoot = FVector::ZeroVector, ChimneyWall = FVector::ForwardVector; float ChimneyTop = 0.f;
    void BuildSummits(FMapSurf& S, FMapSurf& Solid);
    void BuildStreet(FMapSurf& S, FMapSurf& Look);
    void BuildAstral(FMapSurf& Astral);
    void BuildProps(FMapSurf& S);
    /** (2026-12-09) The highway's tunnel mouths and the buildings over them. */
    void BuildTunnels(FMapSurf& S);
    /** (2026-12-09, CitySewer.cpp) The sewer's first part (CITY.md S1-S2) and its rats. */
    void BuildSewer(FMapSurf& S, FMapSurf& Look, FMapSurf& Water, FMapSurf& Falls);
    /** (2026-12-10) S3: the stair down from hall 2, the toxic works and the Astral cistern (CitySewer.cpp). */
    void BuildToxicWorks(FMapSurf& S, FMapSurf& Look, FMapSurf& Sludge, FMapSurf& Deep);
    void PlaceSewerRats();
    /** (2026-12-10, CITY.md S4) The alligator's reach east of the cistern (CitySewer.cpp BuildReach), and its alligator. */
    void BuildReach(FMapSurf& S, FMapSurf& Look, FMapSurf& Sludge);
    // (2026-12-12) The manhole's chamber, the same in the sewer and under the day city's open manhole (rel to O: the middle of
    // its north wall at the street's level); as he climbs he is moved from one to the other where they look alike.
    void BuildManhole(FMapSurf& S, FMapSurf& Look, const FVector& O, bool bDayCity);
    void PlaceGator();
    void TickSludge(float Dt);
public:
    /** The sewer's way through (local, on the walks), for the tests: bJump where he jumps a gap to reach it. */
    struct FSewerWay { FVector P; bool bJump = false; float JumpFrom = 150.f; };   // (JumpFrom: how far from P he takes off)
    const TArray<FSewerWay>& GetSewerRoute() const { return SewerRoute; }
    int32 GetSewerRats() const { return SewerRats.Num(); }
    /** (2026-12-10) The works' way through and the cistern's jumps (local; bJump: jump to reach it), for the tests. */
    const TArray<FSewerWay>& GetWorksRoute() const { return WorksRoute; }
    /** The reach's way through: the landing, the south walk, the broken bridge (its gap jumped), the north walk to the
     *  ladder's foot (local); and the stepping stones' way across (south walk to north walk). */
    const TArray<FSewerWay>& GetReachRoute() const { return ReachRoute; }
    const TArray<FSewerWay>& GetStonesRoute() const { return StonesRoute; }
    class ACityAlligator* GetGator() const { return Gator; }
    class ACityTrike* GetTrike() const { return Trike; }
    class ACityTrike* GetDayTrike() const { return DayTrike; }
    class ACityTrike* GetCollidedTrike() const { return CollidedTrike; }
    class ACityTrike* GetLandingTrike() const { return LandingTrike; }
    /** (2026-12-10) Each fire escape's way up (local): from the street to its drop ladder, up the stairs landing by landing, to
     *  its roof ladder and onto the roof. A step with LadderOut set is a ladder whose foot is P, climbed to Top. */
    // (2026-12-12) Move: 0 walk (or a ladder, by LadderOut); 1 a running leap from Edge to P; 2 a side wall run from Edge,
    // a kick across to the facing wall (a chained run), down at P; 3 a chimney (Edge: the way to its first wall); (2026-12-13)
    // 4 a leap from a sprint; 5 a lift ridden, standing at P, until its deck is at Top; 6 a running leap round a column (Edge:
    // its middle; Top: the angle he takes off at, radians)
    struct FEscapeStep { FVector P = FVector::ZeroVector; FVector LadderOut = FVector::ZeroVector; float Top = 0.f; uint8 Move = 0; FVector Edge = FVector::ZeroVector; };
    const TArray<TArray<FEscapeStep>>& GetEscapeRoutes() const { return EscapeRoutes; }
    const TArray<TArray<FEscapeStep>>& GetDayRoutes() const { return DayRoutes; }   // (2026-12-11, D4's scaffolds and rooftop links)
    const TArray<TArray<FEscapeStep>>& GetHighRoutes() const { return HighRoutes; }   // (2026-12-13, the overpass and the high points)
    /** (2026-12-19, CITY.md "The overpass's parkour") the crumbling deck panels: how many, how many have cracked and fallen
     *  since the start, how many times they came back; whole panels now. */
    int32 GetCrumbleCount() const { return Crumbles.Num(); }
    int32 CrumbleCracks = 0, CrumbleFalls = 0, CrumbleRearms = 0, CrumbleEarly = 0;
    int32 GetCrumblesWhole() const { int32 N = 0; for (const FCrumble& C : Crumbles) N += C.State == 0; return N; }
    int32 LiftRides = 0;
    /** The lift under this place (local) stands still with its deck at Z. */
    bool IsLiftAtRest(const FVector& Local, float Z) const;
    int32 GetSludgeBurns() const { return SludgeBurns; }
private:
    TArray<FSewerWay> SewerRoute;
    TArray<FSewerWay> WorksRoute;
    TArray<FSewerWay> ReachRoute, StonesRoute;
    TArray<TArray<FEscapeStep>> EscapeRoutes, DayRoutes, HighRoutes;
    TArray<FVector> SewerSounds;
    TArray<FVector> SludgeSounds;
    float SludgeClock = 0.f, NextBurn = 0.f;
    int32 SludgeBurns = 0;
    UPROPERTY() TArray<class UAudioComponent*> SewerSpills;
    UPROPERTY() TArray<class AEnemyRat*> SewerRats;
    UPROPERTY() class ACityAlligator* Gator = nullptr;
    UPROPERTY() class ACityTrike* Trike = nullptr;
    UPROPERTY() class ACityTrike* ExitTrike = nullptr;  // (2026-12-31) by the manhole he climbs out of
    UPROPERTY() class ACityTrike* DayTrike = nullptr;   // (2026-12-12) the day city's, in the plaza
    UPROPERTY() class ACityTrike* LandingTrike = nullptr;    // (2026-12-13) D6's other, below the landing building
    UPROPERTY() class ACityTrike* CollidedTrike = nullptr;   // (2026-12-13) D6's, on the road by Chult's ground
    UPROPERTY() class ACityTraffic* Traffic = nullptr;
    UPROPERTY() class ACityAwnings* Awnings = nullptr;
    TArray<FVector> CigPockets;   // (local, on the surface)
    UPROPERTY() TArray<class ACigarettePickup*> Cigarettes;   // (2026-12-09, building order 7: the awning bounce)
    // (2026-12-09) The distant metropolis and its train (CityMetropolis.cpp).
    UPROPERTY() UMaterialInstanceDynamic* FarMid = nullptr;
    UPROPERTY() UProceduralMeshComponent* Train = nullptr;
    float TrainX = 0.f;
    int32 FarBuildings = 0, FarTriangles = 0;
    void BuildMetropolis();
    TArray<TWeakObjectPtr<class ADockNPC>> CityNPCs;
    void BuildPeople();
    /** (2026-12-09, building order 5) The raccoons at their homes (CityRaccoon.cpp). */
    TArray<TWeakObjectPtr<class ACityRaccoon>> Raccoons;
    void BuildRaccoons();
    void TickTrain(float Dt);
    UProceduralMeshComponent* Emit(const TCHAR* Name, FMapSurf& S, UMaterialInterface* Material, bool bSolid, bool bShadow);
    void AddLamp(const FVector& Local, float Intensity, float Radius, bool bShadow);
    // (2026-12-10, the user's look pass: "much more jazzy", "more run down", neon, autumn trees, graffiti, steam vents, more
    // dressing; CityDressing.cpp) Each lot's street face as BuildLot made it, for the dressing that follows.
public:
    struct FFacade
    {
        FVector Face0 = FVector::ZeroVector, Along = FVector::ForwardVector, Out = FVector::RightVector;
        float W = 0.f, D = 0.f, H = 0.f, Base = 480.f, Floor = 350.f;
        int32 Rows = 0, Style = 0, Foot = 3;   // Foot: 0 a shopfront, 1 a shutter, 2 a door with its lamp, 3 a plain door (annexes)
        bool bAwning = false, bEscape = false, bInner = true;
        float E0 = 0.f, E1 = 0.f;              // the fire escape's ends along the face (with bEscape)
        FVector P(float U, float O, float Z) const { return Face0 + Along * U + Out * O + FVector(0, 0, Z); }
    };
    int32 GetNeonSigns() const { return NeonSigns; }
    int32 GetTrees() const { return Trees; }
    int32 GetGraffiti() const { return Graffiti; }
    int32 GetSteamVents() const { return SteamVents.Num(); }
private:
    TArray<FFacade> Facades;
    TArray<FVector> SteamVents;   // (local) where steam rises
    float SteamClock = 0.f;
    int32 NeonSigns = 0, Trees = 0, Graffiti = 0;
    void BuildDressing(FMapSurf& S, FMapSurf& Solid, FMapSurf& Neon, FMapSurf& Leaves, FMapSurf& TagSurf);
    void AddColorLamp(const FVector& Local, const FLinearColor& Col, float Intensity, float Radius);
    void TickSteam(float Dt);
    // (2026-12-12, CitySewer.cpp) the storm drain's run from the reach up to the manhole's landing, and its traps
    void BuildSewerRun(FMapSurf& S, FMapSurf& Look, FMapSurf& Sludge, FMapSurf& Deep);
    // (2026-12-30) The sluice gates' control terminal, ruined by the sludge dripping on it (CitySewer.cpp, at its end).
    void BuildGateTerminal(FMapSurf& S, FMapSurf& Look, FMapSurf& Sludge);
    void TickGateTerminal(float Dt, bool bSlam, bool bNear);
    void TickSewerRun(float Dt);
    // (2026-12-12) the crane's golden leaf and its leap (CityDay.cpp): the leaf on the slewing deck (another while he has
    // none lit), the boosted leap off the counter-jib's end, steered onto the landing building's roof
    void BuildCollided(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Astral);
    void BuildTear(FMapSurf& Walls, FMapSurf& Solid, FMapSurf& Ground, FMapSurf& Props, FMapSurf& Astral, FRandomStream& R);
    void TickCraneLeap(float Dt);
    // (2026-12-13, the user: "any time land from another world is collided into a world there's this oil slick around its
    // boundaries") the Astral's upright oil veil along a line (city-local; Height < 0 hangs down), into DayOil
    void OilVeil(TArrayView<const FVector> Line, float Height, bool bClosed, float Seed);
    FMapSurf* DayOil = nullptr;
    int32 OilVeils = 0;
    TWeakObjectPtr<class ACigarettePickup> CraneLeaf;
    float CraneLeafWait = 0.f; bool bCraneOnJib = false, bCraneLeaping = false;
public:
    int32 CraneLeaps = 0, CraneLandings = 0, CraneLeaves = 0;
    const TArray<FEscapeStep>& GetCraneLeapRoute() const { return CraneLeapRoute; }
private:
    TArray<FEscapeStep> CraneLeapRoute;
    struct FRunVent { FVector Nozzle = FVector::ZeroVector, Dir = FVector::ZeroVector; float Offset = 0.f; };
    struct FRunGate { UProceduralMeshComponent* Mesh = nullptr; float Y = 0.f, Offset = 0.f, LastBottom = 0.f; };
    TArray<FRunVent> RunVents; TArray<FRunGate> RunGates;
    struct FTermSpark { FVector P, V; float Age = 0.f, Life = 1.f; };
    struct FTermDrip { UProceduralMeshComponent* Mesh = nullptr; FVector From; float To = 0.f, Period = 2.f, Clock = 0.f; bool bLanded = false; };
    TArray<FTermSpark> TermSparks; TArray<FTermDrip> TermDrips;
    UPROPERTY() UProceduralMeshComponent* TermSparkMesh = nullptr;
    UPROPERTY() UProceduralMeshComponent* TermScreen = nullptr;
    UPROPERTY() TArray<UProceduralMeshComponent*> TermLamps;   // (gate 1 up, down; gate 2 up, down)
    UPROPERTY() UPointLightComponent* TermFlash = nullptr;
    UPROPERTY() class USoundAttenuation* TermAtt = nullptr;
    float TermClock = 0.f, TermNext = 1.f, TermBlink = 0.f, TermFlashK = 0.f;
    float RunClock = 0.f, RunPuffClock = 0.f, RunHitWait = 0.f;
public:
    bool bRunPaused = false;   // (the route trial: traps held still)
    int32 RunSteamHits = 0, RunGateHits = 0, TermBursts = 0, TermDripsFallen = 0;
    static FVector SewerRunChimneyFoot();
    bool IsRunGateDropping(int32 I) const;
    const TArray<FEscapeStep>& GetSewerRunRoute() const { return SewerRunRoute; }
private:
    TArray<FEscapeStep> SewerRunRoute;
    struct FSewerTag { FVector At, N; float W; };
    TArray<FSewerTag> SewerTags;   // (local) graffiti the sewer's builders asked for
    void AddSewerTags(FMapSurf& TagSurf);
    void TickRain(float Dt);
};

/** -ChuckChultTest -ChuckCityThrowTest (CityTest.cpp): from Zephyros' desk through the whole throw to the street, then a few
 *  steps there under his own control. */
void ReviewCityThrow(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewFeyVoices(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);   // (FeyVoiceTest.cpp)
void ReviewCityTour(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
/** -ChuckChultTest -ChuckCitySummitTest (CityTest.cpp): each summit's last climb to its top, a still from each, and the Art
 *  Deco tower's first chimney climbed by wall jumps. */
void ReviewCitySummits(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
/** -ChuckChultTest -ChuckCityRaccoonTest (CityTest.cpp): the raccoons' bite, tell, slash death, climb and reset. */
void ReviewCityRaccoons(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
/** -ChuckChultTest -ChuckCityTrafficTest (CityTest.cpp): the highway traffic: lanes, gaps, a hit, stills. */
void ReviewCityTraffic(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCityCars(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCityAwnings(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCitySewer(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCitySewerWalk(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCitySewerToxic(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCityGator(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCityTrike(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCityCarnage(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCityDayLife(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCityDay(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCityRoofs(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCityEscapes(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);   // (2026-12-10) whole fire escapes, street to roof   // (2026-12-10) every raised ladder up onto its roof
