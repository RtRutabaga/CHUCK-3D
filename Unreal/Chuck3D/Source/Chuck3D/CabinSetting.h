#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CabinSetting.generated.h"

class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UAudioComponent;
struct FMapSurf;

/**
 * The cabin in the fir forest (Claude, 2026-12-13; docs/regions/CABIN.md), the 2D game's Phase 12: the user's own cabin, built to
 * its measured size (CabinKit.h's Cabin:: constants), on a clear starlit night. Chuck walks out of the burnt passage through an old
 * Douglas fir (the same tree stands in the city's torn end), up the drive to the front porch, through the common room and kitchen, out to
 * the rear porch and the fire in the clearing. The bedroom and the bathroom stay shut. What the room wakes (the Astral taking
 * the place) waits for the user's plan.
 */
UCLASS()
class CHUCK3D_API ACabinSetting : public AActor
{
    GENERATED_BODY()
public:
    ACabinSetting();
    static ACabinSetting* Get(const UWorld* World);
    /** The region, built on first entry; whatever stage stood goes dark and still. */
    static ACabinSetting* Enter(UWorld* World);
    /** The region built ahead, its own sky and night still off (he is in the city's torn end, about to walk through the fir). */
    static ACabinSetting* Ready(UWorld* World);
    virtual void Tick(float DeltaSeconds) override;

    int32 GetTriangles() const { return Triangles; }
    int32 GetMissing() const { return Missing; }
    int32 GetTrees() const { return Trees; }
    int32 GetMushrooms() const { return Caps.Num(); }
    bool IsBuilt() const { return !Steps.Num(); }
    int32 GetLamps() const { return Lamps.Num(); }
    int32 GetWinks() const { return Winks; }
    /** The four Entities in the room (CabinEntities.cpp), and which he has listened to (a bit each, in the 2D game's order). */
    int32 GetEntities() const { return Entities.Num(); }
    int32 GetEntitiesSpoken() const { return Spoken; }
    const TArray<TObjectPtr<class ADockNPC>>& GetEntityList() const { return Entities; }
    bool bHoldActs = false;   // (EntityPoses.cpp holds them in each of their poses)
    /** The terrain's height at a point in the cabin's frame. */
    static float GroundZ(float X, float Y);
    /** How far (X, Y) is inside the open ground (the drive, the yard, the clearing), in cm: above 0 no trunk stands. */
    static float Open(float X, float Y);
    /** How far (X, Y) is from the forest's broken edge; below 0 the Astral. */
    static float Land(float X, float Y);

private:
    friend class ACabinAwakening;   // (the activation dims the lamps and takes the house apart)
    void Build();
    void Wake();
    void RunStep();
    UProceduralMeshComponent* Emit(const TCHAR* Name, FMapSurf& S, const TCHAR* Material, bool bSolid, bool bShadow);
    void BuildShell(FMapSurf& S, FMapSurf& Look, FMapSurf& Clear, FMapSurf& Curtain, FMapSurf& Block);   // CabinBuild.cpp
    void BuildPorches(FMapSurf& S, FMapSurf& Look, FMapSurf& Block);
    void BuildUnder(FMapSurf& S, FMapSurf& Look, FMapSurf& Block);                     // (2026-12-14) the boat and the junk under the cabin
    void BuildRoom(FMapSurf& S, FMapSurf& Look, FMapSurf& Clear, FMapSurf& Curtain);    // CabinRoom.cpp
    void BuildKitchen(FMapSurf& S, FMapSurf& Look, FMapSurf& Clear, FMapSurf& Curtain);
    void BuildYard(FMapSurf& S, FMapSurf& Look);                                        // CabinWoods.cpp
    void BuildGround();
    void BuildWoods();
    void BuildMushrooms(FMapSurf& S);
    void BuildStrings(FMapSurf& Look);
    void BuildLight();
    void SpawnEntities();                                                               // CabinEntities.cpp
    void TickEntities(float T);
    void DressEntities();
public:
    /** (2026-12-16) The Entities and their lights shown or hidden (the activation hides them while the house is in pieces). */
    void ShowEntities(bool bShow);
private:
    UPointLightComponent* Lamp(const FVector& At, const FLinearColor& Col, float Candelas, float Radius, bool bShadow, float Source = 8.f);
    UStaticMeshComponent* Place(const TCHAR* Mesh, const FVector& At, float Yaw, float Scale, bool bSolid, const FRotator& Tilt = FRotator::ZeroRotator);
    void LogAt(const FVector& At, float Deg, float Scale);
    void Plant(const TCHAR* Mesh, const FVector& At, float Yaw, float Scale, float Roll = 0.f);
    void Fire(const FVector& At, float Width, float Height);
    void Loop(const TCHAR* Wave, const FVector& At, float Volume, float Reach);

    UPROPERTY() TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> Plants;
    TMap<FName, TArray<FTransform>> Planted;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Flickers;
    TArray<float> FlickerBase;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Caps;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> CapLights;
    TArray<float> CapPhase;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Loops;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> GooseLid;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Night;   // the sky's light, the fog: off until he is here
    UPROPERTY() TObjectPtr<class UPostProcessComponent> NightLook;
    UPROPERTY() TObjectPtr<class USkyLightComponent> SkyFill;
    UPROPERTY() TArray<TObjectPtr<class ADockNPC>> Entities;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> EntityLights;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> EntityGlow;
    int32 Spoken = 0; float EntityDressed = 0.f; bool bEntityKit = false, bEntitiesShown = true;
    TArray<TFunction<void()>> Steps;   // what is still to build, a piece a frame (Ready)
    bool bAwake = false;
    float WinkAt = -1.f, NextWink = 0.f;
    int32 Triangles = 0, Missing = 0, Trees = 0, Winks = 0;
};

struct FCabinSpot { const TCHAR* Key; const TCHAR* Label; FVector At; float Yaw; };   // At in the cabin's frame, on the floor; Yaw the engine's
const TArray<FCabinSpot>& CabinSpots();
int32 CabinSpotOf(const FString& Key);
FVector CabinSpotWorld(int32 Index);
FVector CabinOrigin();
/** The cabin's frame (CabinKit.h) to the world and back. */
FVector CabinWorld(const FVector& Local);
FVector CabinLocal(const FVector& World);
bool InCabin(const FVector& World);
FVector CabinRespawn(const FVector& World);
/** -ChuckChultTest -ChuckCabinTest (CabinTest.cpp). */
void ReviewCabin(AActor* Owner, class AChuckCharacter* Chuck, int32 Failures);
/** Where he comes out: the old fir's middle at the ground, in the cabin's frame (its passage runs along Y, toward the cabin). */
FVector CabinFir();
