#pragma once
#include "CoreMinimal.h"

class AChuckCharacter;
class ADockHUD;
class ACameraActor;

/**
 * Where the start screen finds Chuck (2026-12-30, the user: "have Chuck doing his lean while smoking idle animation for the
 * start screen but against a wall for the area the player is currently in ... if some areas don't have suitable lean surfaces it
 * can be his normal standing smoking idle animation instead"). One place for each checkpoint a save can hold (TitleSpots.inl),
 * written from it, so it goes with the region it is in. Each was found by -ChuckTitleSurvey, which tries the walls round a
 * checkpoint, films the best and logs them, and picked from those stills. Nothing here is the editor's: the packaged game does
 * the same. A place whose wall is no longer there (the region has been rebuilt) is not used: he stands at the checkpoint.
 */
namespace TitleScene
{
    struct FSpot
    {
        FVector At = FVector::ZeroVector;       // his capsule's middle (world)
        float Yaw = 0.f;                        // the way he faces: away from the wall
        bool bLean = false;
        float Angle = 30.f, Dist = 330.f, Height = 55.f;   // the camera: degrees round from ahead of him, cm off, cm over his feet
        float Fill = 0.f;                       // a soft light on him where the place is too dark to see him by (candelas)
    };
    constexpr float Fov = 40.f;
    /** The camera of a spot, a little further round at U = 1 than at 0 (a slow drift), with him right of the middle. */
    void Lens(const FSpot& S, float U, FVector& Eye, FRotator& Aim);
    /** The spot's soft light, from beside the camera; it goes with the camera's actor. */
    void Light(ACameraActor* Camera, const FSpot& S);
    /** The checkpoint whose place stands for this one: itself, or where it has none the nearest of its kind (the storm's: the deck). */
    FString Stand(const FString& Point);
    /** Chuck just placed at Point's checkpoint: where he leans near it, or else where he stands. */
    FSpot Find(const AChuckCharacter* Chuck, const FString& Point);
    /** What goes on moving round him while the world is held: weather, fires, water, the docks' people. */
    void Liven(UWorld* World, bool bOn);
    /** -ChuckTitleSurvey=<all|point,point>: see above. True if it is on (and begun). */
    bool Survey(ADockHUD* Hud, const TArray<FString>& Points);
}
