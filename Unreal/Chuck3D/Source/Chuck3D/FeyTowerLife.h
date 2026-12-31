#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FeyTowerLife.generated.h"

class UProceduralMeshComponent;
class UPointLightComponent;
class UAudioComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class ACigarettePickup;
class AFeyZephyros;
class AFeyGriffon;

/**
 * What lives inside Zephyros' tower (Claude, 2026-12-06; docs/regions/ZEPHYROS-TOWER.md slice 2, the user's specification),
 * made by AFeyMap while Chuck is up at the tower and gone when he leaves it:
 *  - the vortex: the column of wind through the three floors' openings (FChuckWindColumn, ChuckClimbable.h; his Vortex gait
 *    rides it), drawn as turning ribbons of wind, cloud wisps, motes and feathers, with its sound;
 *  - the lights: the hall's six crystal spheres, the study's navigation orb (its rings turning), lanterns and candles, the
 *    stained glass, and the Aerie's wind;
 *  - the giant ladders and the bed's blanket (FChuckClimbable), and the cigarette packs on the tops he can reach.
 * Everything is placed from FeyTowerInside::Layout() (local); the actor stands at the tower's axis on the hall's floor.
 */
UCLASS()
class CHUCK3D_API AFeyTowerLife : public AActor
{
    GENERATED_BODY()
public:
    AFeyTowerLife();
    void Build();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    /** The vortex column (world): its axis at the hall's floor, its radius and the heights his centre is held between. */
    static constexpr float ColumnR = 290.f;
    /** How strongly the wind sounds where he is (0..1), for tests. */
    float GetWindLevel() const { return WindLevel; }
    float GetWindShare() const { return WindShare; }   // (0 through Zephyros's scene)
    AFeyZephyros* GetZephyros() const { return Zephyros; }
    const TArray<AFeyGriffon*>& GetGriffons() const { return Griffons; }

private:
    UPROPERTY() UProceduralMeshComponent* Ribbons = nullptr;      // the turning wind
    UPROPERTY() UProceduralMeshComponent* RibbonsSlow = nullptr;  // a second, wider, slower layer
    UPROPERTY() UProceduralMeshComponent* Orb = nullptr;
    UPROPERTY() TArray<UProceduralMeshComponent*> OrbRings;
    UPROPERTY() TArray<UProceduralMeshComponent*> Feathers;
    UPROPERTY() UInstancedStaticMeshComponent* Motes = nullptr;
    UPROPERTY() TArray<UPointLightComponent*> Lights;
    UPROPERTY() TArray<UPointLightComponent*> Flicker;            // candles and lanterns
    UPROPERTY() UAudioComponent* Wind = nullptr;
    UPROPERTY() UAudioComponent* AerieWind = nullptr;
    UPROPERTY() UMaterialInstanceDynamic* RibbonMid = nullptr;
    UPROPERTY() TArray<ACigarettePickup*> Spawned;
    UPROPERTY() AFeyZephyros* Zephyros = nullptr;
    UPROPERTY() TArray<AFeyGriffon*> Griffons;

    struct FMote { FVector P; float A = 0, R = 0, Vz = 0, Age = 0, Life = 1, Size = 2; };
    TArray<FMote> MoteState;
    struct FFeather { float A = 0, R = 0, Z = 0, Vz = 0, Spin = 0, Phase = 0; };
    TArray<FFeather> FeatherState;
    float Clock = 0.f, WindLevel = 0.f, WindShare = 1.f, Top = 0.f;
    TArray<float> FlickerBase;
};
