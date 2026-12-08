#pragma once
#include "CoreMinimal.h"

class USceneComponent;
class UMaterialInterface;

// A flying mute swan (Claude, 2026-12-08, the user: "make swans look better"), for Highmeadow's line (FeyDelights) and the
// Ascension's passes (FeyAscension). About 1.45 m from tail to beak and 2.3 m across the wings, its body along +X.
//  - The body is one smooth loft (a deep breast, a long back, the tail tapering into a short fan of feathers); the neck
//    stretched out ahead and a little up, as swans fly; a sloping head, the orange-red bill with its black knob and nail.
//  - Each wing is two parts, the arm (shoulder to wrist) and the hand (wrist to tip), each a covert skin over separate,
//    overlapping flight feathers: secondaries along the arm, primaries fanned from the hand, the outer ones slotted apart.
//    The hand follows the arm's beat a little late and sweeps back as the wing comes up, so the stroke reads as a bird's.
// All on M_FeyPlant (vertex colours), no collision, never distance-culled.
namespace FeySwan
{
    struct FRig
    {
        USceneComponent* Body = nullptr;
        USceneComponent* Arm[2] = {nullptr, nullptr};    // right (+Y), left
        USceneComponent* Hand[2] = {nullptr, nullptr};
    };
    // Builds a swan's components under Parent (owned by Outer); returns its rig.
    FRig Make(UObject* Outer, USceneComponent* Parent, UMaterialInterface* Mat, const FName& Name);
    // Poses its wings: Phase in radians through the beat (2 pi a stroke), Amp 0 (gliding) to 1 (full stroke).
    void Flap(const FRig& Rig, float Phase, float Amp = 1.f);
    // (for the log) the triangles in one swan
    int32 Triangles();
}
