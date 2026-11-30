#pragma once
#include "CoreMinimal.h"

struct FMapSurf;

/**
 * Zephyros' tower (Claude, 2026-11-30; docs/regions/ZEPHYROS-TOWER.md), after `maze-tower-overlook`: a tiered pale-stone
 * foot with buttresses, pinnacles and tall lit arched windows; a second tier; the tall tapering shaft with string courses
 * and small lit windows; a balcony ring under the open top chamber (the Aerie, its walls a ring of columns); a flared brim
 * under a blue wizard's hat with gold stars and a bent tip. A cloud giant's: its great arch 14 m high.
 *
 * Stone takes M_FeyTower (vertex colour R a shade, G a lit window, B the roof); Wood takes M_FeyBlock (the doors, by
 * colour); Paving the platform's and the tower's floor (solid); Solid the hidden collision (the tower's foot and doors,
 * the platform's edge). Hub is the tower's axis and Foot the floor's height (local, cm); Face the way to the platform.
 */
namespace FeyTower
{
    constexpr float FootR = 1700.f;      // the foot's wall
    constexpr float PlinthR = 1950.f;    // the floor round it
    constexpr float ArchW = 800.f, ArchH = 1400.f;
    constexpr float Height = 13700.f;    // to the hat's tip

    void Build(FMapSurf& Stone, FMapSurf& Wood, FMapSurf& Paving, FMapSurf& Solid, const FVector2D& Hub, float Foot, const FVector2D& Face,
        const FVector2D& Platform, float PlatformR);
}
