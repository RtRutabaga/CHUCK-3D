#pragma once
#include "CoreMinimal.h"
class UMaterialInterface;

/**
 * Waterdeep's surfaces by name (Claude, 2026-12-28; the user: "make waterdeep look better, in particular make the sea,
 * buildings, and stone look better"). The builders go on naming "Stone", "Plaster" and "Roof"; here those names mean the
 * photographed, world-aligned materials of Tools/create_waterdeep_assets.py. Any other name is /Game/Art/Materials/M_<Name>,
 * else /Game/Common/Materials/M_<Name>.
 */
UMaterialInterface* DockSurface(const TCHAR* Name);
/** A house's own plaster and roof: the same for the same place every time. */
const TCHAR* DockHousePlaster(const FVector& At);
const TCHAR* DockHouseRoof(const FVector& At);
