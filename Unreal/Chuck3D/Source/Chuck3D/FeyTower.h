#pragma once
#include "CoreMinimal.h"

struct FMapSurf;

/**
 * Zephyros' tower (Claude, 2026-11-30; docs/regions/ZEPHYROS-TOWER.md), after `maze-tower-overlook`: a tiered pale-stone
 * foot with buttresses, pinnacles and tall lit arched windows; a starred blue wizard's hat with a bent tip. A cloud giant's:
 * its great arch 14 m high.
 *
 * (2026-12-06, slice 2: the user's specification) Reshaped to hold three floors at the canonical heights: the hall (its
 * ceiling 30.5 m, 100 ft), the study above it (its ceiling 54.9 m up, 80 ft over its floor), and the Aerie under the hat, a
 * ring of eight piers and open arches. The great arch's doors stand open against a vestibule through a porch.
 *
 * Stone takes M_FeyTower (vertex colour R a shade, G a lit window, B the roof); Wood takes M_FeyBlock (the open doors, by
 * colour); Paving the platform's and the tower's floor (solid); Solid the hidden collision (the tower's walls, the porch,
 * the platform's edge). Hub is the tower's axis and Foot the floor's height (local, cm); Face the way to the platform.
 * Heights below are above Foot; radii from the axis.
 */
namespace FeyTower
{
    constexpr float FootR = 1700.f;      // the foot's wall (the hall's tier)
    constexpr float PlinthR = 1950.f;    // the floor round it
    constexpr float ArchW = 800.f, ArchH = 1400.f;
    constexpr float Height = 12800.f;    // to the hat's tip (about)

    // (2026-12-06) The floors.
    constexpr float HallTop = 3050.f;        // the hall's ceiling (100 ft)
    constexpr float StudyFloor = 3110.f;     // the study's floor
    constexpr float StudyTop = 5490.f;       // its ceiling (80 ft over the hall's ceiling; 180 ft over the hall's floor)
    constexpr float AerieFloor = 5550.f;     // the Aerie's floor
    constexpr float AerieSpring = 6450.f;    // where its arches spring
    constexpr float AerieBand = 7300.f;      // the stone band over its arches
    constexpr float HatBase = 7600.f;        // the hat's brim
    constexpr float HallApothem = 1386.f;    // the hexagonal hall: to the middle of a wall, and to a corner
    constexpr float HallCorner = 1600.f;
    constexpr float Tier2R = 1560.f;         // the study's tier, outside
    constexpr float StudyR = 1320.f;         // the study's wall, inside
    constexpr float AeriePierR = 1430.f;     // the Aerie's piers' middles
    constexpr float AerieR = 1300.f;         // the piers' inner faces
    constexpr float AerieEdge = 1560.f;      // the Aerie's floor's outer edge
    constexpr float HoleR = 305.f;           // the openings between floors (20 ft across)
    constexpr float PorchOut = 2150.f;       // the porch's front (the vestibule runs from here in to the hall's wall)
    constexpr int32 AerieBays = 8;

    void Build(FMapSurf& Stone, FMapSurf& Wood, FMapSurf& Paving, FMapSurf& Solid, const FVector2D& Hub, float Foot, const FVector2D& Face,
        const FVector2D& Platform, float PlatformR);
}
