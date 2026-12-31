#pragma once
#include "CoreMinimal.h"
class UWorld;
class ACityAwnings;

/**
 * Merchants' Ward (the user's name for it, 2026-12-31): the better quarter behind the plaza's gate (Claude, 2026-12-28; docs/regions/WATERDEEP-RETURN.md).
 * Built in every state of the docks. At the start the gate is shut and an invisible wall stands on the real one, all the way
 * round; on the return at midday (IsWaterdeepReturn) the gate is open and he may go over the wall between the two as well.
 */
namespace WardData
{
    constexpr float X0 = -2300.f, X1 = 1500.f, Y0 = -8900.f, Y1 = -4415.f;   // inside its walls
    constexpr float TerraceZ = 150.f;
    const FVector Bobert(-470.f, -5985.f, 0.f);        // in the bakery's alley, looking out of it (+Y)
    const FVector BellTower(630.f, -7940.f, 0.f);      // its middle
    const FVector MageTower(-1330.f, -6010.f, TerraceZ);
    constexpr float BellFloor = 2100.f, MageRing = 1730.f;
}
/** The docks at midday, after the desert (ADesertBlast::IsReturn; -ChuckReturned for tests and stills). */
bool IsWaterdeepReturn(const UWorld* World);
void BuildDockQuarter(UWorld* World);
/** -ChuckWardTest: its ways up, at the controls, and a sweep of its edges (DockQuarterTest.cpp). */
void StartWardTest(UWorld* World);
ACityAwnings* GetWardAwnings();
