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
struct FCityLot;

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
    /** Where the throw leaves him (the sidewalk on the near side, local, on the ground), and the first spot by the curbside bin. */
    const FVector ImpactAt(-380.f, -870.f, CurbH);
    const FVector BinAt(330.f, -1060.f, CurbH);
    const FVector SpotAt(150.f, -900.f, CurbH);
    constexpr float SpotYaw = 160.f;         // facing back up the street, toward where he fell from
}

FVector CityOrigin();
inline FVector CityWorld(const FVector& Local) { return CityOrigin() + Local; }
inline FVector CityLocal(const FVector& World) { return World - CityOrigin(); }
bool InCity(const FVector& World);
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
    /** The rain's sound and the drops round the view (the throw's descent turns it on early). */
    void SetRain(float Strength);
    /** (the throw's flight high over it) The street's fog, rain and rain's sound off, or back on. */
    void SetStreetVisible(bool bShow);
private:
    UPROPERTY() class UExponentialHeightFogComponent* Fog = nullptr;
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
    void AddLadder(FMapSurf& S, const FVector& Foot, const FVector& Out, float Top, const FVector& Lip, bool bRegister = true);
    int32 Ladders = 0, Lots = 0;
    void BuildStreet(FMapSurf& S);
    void BuildAstral(FMapSurf& Astral);
    void BuildProps(FMapSurf& S);
    void BuildDistance(FMapSurf& S);
    UProceduralMeshComponent* Emit(const TCHAR* Name, FMapSurf& S, UMaterialInterface* Material, bool bSolid, bool bShadow);
    void AddLamp(const FVector& Local, float Intensity, float Radius, bool bShadow);
    void TickRain(float Dt);
};

/** -ChuckChultTest -ChuckCityThrowTest (CityTest.cpp): from Zephyros' desk through the whole throw to the street, then a few
 *  steps there under his own control. */
void ReviewCityThrow(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
void ReviewCityTour(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
