#pragma once
#include "CoreMinimal.h"
class UWorld;

/**
 * Waterdeep at midday, when he is back from the desert (Claude, 2026-12-28; docs/regions/WATERDEEP-RETURN.md): the sun high,
 * the sewer's grate shut (the evening's own shut grate), the lamps out, Bobert's barrel empty, and ships coming and going off the mouth (DockShips.h).
 * Built once, in the level he comes home to (IsWaterdeepReturn, DockQuarter.h).
 */
void BuildDockMidday(UWorld* World);
/** Everything as it should be at midday (logs CHUCK_MIDDAY_CHECK); the return's own check, as CheckDockReturn is the morning's. */
bool CheckDockMidday(UWorld* World);
/** Whether an outdoor flame of the docks is out in daylight (AddDockFlame asks): all but the smithy's. */
bool IsDockFlameOut(const AActor* Owner, const FVector& At);
/** The shut grate over the sewer: shared by the evening and midday. */
void ShutSewerHatch(UWorld* World);
