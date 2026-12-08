#pragma once
#include "CoreMinimal.h"

struct FMapSurf;

/**
 * Inside Zephyros' tower (Claude, 2026-12-06; docs/regions/ZEPHYROS-TOWER.md, slice 2, the user's specification): the hall,
 * the study and the Aerie, built to a cloud giant's size (a human's furniture times 4.1), with the vestibule's curtain.
 * FeyTower.h holds the floors' heights and radii.
 *
 * Build fills In (M_FeyTowerIn: vertex alpha the surface kind, RGB its tint; see Tools/create_fey_tower_assets.py), Solid
 * (hidden collision: floors, walls, furniture) and Curtain (M_FeyCurtain). All local (the map's frame), as FeyTower::Build.
 * Layout() then gives where things are, for AFeyTowerLife (lights, the vortex, Zephyros, the griffons) and the tests.
 */
namespace FeyTowerInside
{
    struct FNest { FVector C = FVector::ZeroVector; float R = 0, Yaw = 0; };
    /** A giant's ladder or a draping blanket Chuck can climb (FChuckClimbable, local): foot (floor), top lip, its line's ends,
     *  and the way out toward the climber. */
    struct FClimb { FVector Foot = FVector::ZeroVector, Top = FVector::ZeroVector, Lip = FVector::ZeroVector, Out = FVector::ForwardVector; float HalfWidth = 30.f, Side = 0.f; };
    struct FLayout
    {
        FVector Hub = FVector::ZeroVector;      // the axis at the hall's floor (local)
        FVector Face = FVector::ForwardVector;  // out to the platform (unit)
        float Yaw0 = 0;                          // its yaw (deg)
        TArray<FVector> Crystals;                // the hall's six spheres' middles
        float CrystalR = 0;
        FVector Orb = FVector::ZeroVector;       // the navigation orb's middle
        float OrbR = 0;
        FVector Zephyros = FVector::ZeroVector;  // where he stands at his desk (his feet), and the way he faces there (deg)
        float ZephyrosYaw = 0;
        FVector DeskTop = FVector::ZeroVector;   // the open spellbook on the desk's top
        FVector DeskC = FVector::ZeroVector;     // the middle of the desk's top (at the top), its yaw and half size
        float DeskYaw = 0;
        FVector2D DeskHalf = FVector2D::ZeroVector;
        TArray<FNest> Nests;
        TArray<FVector> HallLamps, StudyLamps, AerieLamps;   // warm lights (lanterns, candles)
        TArray<FVector> StudyWindows;            // the stained glass' middles (their light falls in)
        TArray<FVector> Cigarettes;              // packs on the tops he can reach
        TArray<FClimb> Climbs;
        FVector HallSpot = FVector::ZeroVector, StudySpot = FVector::ZeroVector, AerieSpot = FVector::ZeroVector;   // floors to stand on
        float HallSpotYaw = 0, StudySpotYaw = 0, AerieSpotYaw = 0;
        FVector CurtainAt = FVector::ZeroVector; // the curtain's hem's middle
    };
    const FLayout& Layout();

    void Build(FMapSurf& In, FMapSurf& Solid, FMapSurf& Curtain, const FVector2D& Hub, float Foot, const FVector2D& Face);

    /** Which floor a local height is on: 0 the hall, 1 the study, 2 the Aerie, -1 below the tower. */
    int32 FloorOf(float LocalZ);
    /** Whether a local point is inside the tower's walls (any floor). */
    bool Inside(const FVector& Local);
    /** Whether a local point (feet or middle) is on Zephyros' desk's top: within it by Margin, up to Above over it. */
    bool OnDesk(const FVector& Local, float Margin = 0.f, float Above = 160.f);
}
