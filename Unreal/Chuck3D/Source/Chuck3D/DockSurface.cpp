#include "DockSurface.h"
#include "Materials/MaterialInterface.h"

UMaterialInterface* DockSurface(const TCHAR* Name)
{
    struct FName2 { const TCHAR* Name; const TCHAR* Asset; };
    static const FName2 New[] = {
        {TEXT("Stone"), TEXT("M_WdStone")}, {TEXT("StoneFine"), TEXT("M_WdStoneFine")}, {TEXT("Plaster"), TEXT("M_WdPlaster")}, {TEXT("WeatheredPlaster"), TEXT("M_WdPlaster")},
        {TEXT("Roof"), TEXT("M_WdRoof")}, {TEXT("RoofTile"), TEXT("M_WdRoofTile")}, {TEXT("Shingle"), TEXT("M_WdShingle")}, {TEXT("Glass"), TEXT("M_WdGlass")}, {TEXT("DawnSky"), TEXT("M_WdSky")},
        {TEXT("DockSand"), TEXT("MI_WdPlaster_DockSand")}, {TEXT("DockGrey"), TEXT("MI_WdPlaster_DockGrey")}, {TEXT("DockRust"), TEXT("MI_WdPlaster_DockRust")},
        {TEXT("Cream"), TEXT("MI_WdPlaster_Cream")}, {TEXT("Ochre"), TEXT("MI_WdPlaster_Ochre")}, {TEXT("Rose"), TEXT("MI_WdPlaster_Rose")}, {TEXT("Sage"), TEXT("MI_WdPlaster_Sage")},
        {TEXT("Blue"), TEXT("MI_WdPlaster_Blue")}, {TEXT("White"), TEXT("MI_WdPlaster_White")},
        {TEXT("PaintCream"), TEXT("MI_WdPaint_Cream")}, {TEXT("PaintOchre"), TEXT("MI_WdPaint_Ochre")}, {TEXT("PaintRose"), TEXT("MI_WdPaint_Rose")}, {TEXT("PaintSage"), TEXT("MI_WdPaint_Sage")}, {TEXT("PaintBlue"), TEXT("MI_WdPaint_Blue")}, {TEXT("PaintWhite"), TEXT("MI_WdPaint_White")}};
    for (const FName2& N : New) if (FCString::Strcmp(N.Name, Name) == 0)
        if (auto* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Art/Waterdeep/%s.%s"), N.Asset, N.Asset))) return M;
    if (auto* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Art/Materials/M_%s.M_%s"), Name, Name))) return M;
    return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Common/Materials/M_%s.M_%s"), Name, Name));
}

static uint32 HouseHash(const FVector& At) { return HashCombineFast(uint32(FMath::RoundToInt(At.X / 10.) * 73856093), uint32(FMath::RoundToInt(At.Y / 10.) * 19349663)); }
const TCHAR* DockHousePlaster(const FVector& At) { static const TCHAR* N[] = {TEXT("DockSand"), TEXT("DockGrey"), TEXT("WeatheredPlaster"), TEXT("DockRust"), TEXT("WeatheredPlaster")}; return N[HouseHash(At) % 5]; }
const TCHAR* DockHouseRoof(const FVector& At) { static const TCHAR* N[] = {TEXT("Roof"), TEXT("Shingle"), TEXT("Roof"), TEXT("RoofTile"), TEXT("Roof")}; return N[HouseHash(At + FVector(37, 91, 0)) % 5]; }
