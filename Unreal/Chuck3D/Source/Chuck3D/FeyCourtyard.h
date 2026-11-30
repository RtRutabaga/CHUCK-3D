#pragma once
#include "CoreMinimal.h"

struct FMapSurf;

/**
 * The maze's heart as a ruined fey courtyard (Claude, 2026-11-30; the user: "a ruined fey temple/courtyard, not a big
 * structure by any means, but visually detailed and beautiful ... this maze previously led to some feywild magical place
 * which is now ruined but Zephyros has set up his cloud staircase from his tower here ... ruined arches with ivy like we
 * have elsewhere in fey wild and some minimal ruined structures that visually fit with it, maybe a small fountain, ruined
 * opulent courtyard feel"). docs/regions/FEYWILD.md, "The heart's ruined courtyard".
 *
 * Round the hub, within the innermost hedge (18 m): a tiered marble fountain still running in a rune-carved basin with one
 * side broken; a rosette of marble paving inlaid with lapis rays and ochre rings round it; flagstones beyond, fewer the
 * farther out, a marble processional way from the heart's arch round to the stair's foot; a broken colonnade against the
 * hedge (fluted columns, a few whole with capitals and a lintel, the rest broken, drums fallen), balustrades between some,
 * two of the Feywild's archway ruins among them and one over the way to the stair; urns, benches, ivy, moss and flowers.
 * Nothing tall stands under the stair's low treads (Clear decides), and nothing solid on the way in.
 *
 * All in the district's local frame (cm). Visual surfaces only; collision is boxes through Wall.
 */
namespace FeyCourtyard
{
    // Kit meshes the courtyard places (FeyMap maps them to its own).
    enum EKit { KitArch0, KitArch1, KitMoss, KitFern, KitPetals, KitGrass, KitCel, KitFox, KitBroad, KitBlue, KitCount };

    struct FSink
    {
        FMapSurf* Marble = nullptr;   // M_FeyMarble: the fountain, columns, rosette, benches, urns
        FMapSurf* Stone = nullptr;    // M_FeyArchStone (VC R a shade): flagstones, plinths, lintels, curbs
        FMapSurf* Runes = nullptr;    // M_FeyStone (VC B 1 for runes): the basin's wall, the lintels' friezes
        FMapSurf* Inlay = nullptr;    // M_FeyBlock (by colour): the rosette's lapis rays and ochre rings
        FMapSurf* Water = nullptr;    // M_FeyWater (VC R depth, G churn)
        FMapSurf* Jet = nullptr;      // M_FountainJetWater: the falling water
        FMapSurf* Ivy = nullptr;      // M_FeyPlant: ivy leaves
        FMapSurf* Stems = nullptr;    // M_FeyRoot: ivy stems
        TFunction<float(float, float)> Land;
        /** False where something Rad across and Top high (above the ground) would meet the stair, a statue or the hedge, or
         *  (unless bOnWay) stand on the way in. */
        TFunction<bool(const FVector2D&, float, float, bool)> Clear;
        TFunction<void(int32, const FTransform&)> Kit;
        TFunction<void(const FVector&, const FVector&, float)> Wall;      // centre, half extents, yaw (deg)
        TFunction<void(const FVector&, float, const FLinearColor&)> Light; // where, candelas, colour (A its radius)
    };

    constexpr float FountainR = 330.f;     // the basin's coping
    constexpr float RoseR = 760.f;         // the inlaid rosette's edge
    constexpr float ColonnadeR = 1600.f;   // the columns' ring (the hedge's face is at 1740; the stair passes 6 m over it)

    /** The way he walks: in from the heart's arch (InA), round the fountain, out along the stair's circle to its first tread
     *  (StairA, at 11 m). Local points. */
    void Way(const FVector2D& Hub, float InA, float StairA, TArray<FVector2D>& Out);
    /** Builds it; returns counts for the log. */
    FString Build(const FSink& S, const FVector2D& Hub, float InA, float StairA);
}
