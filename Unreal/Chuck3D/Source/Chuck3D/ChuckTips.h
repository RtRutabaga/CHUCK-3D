#pragma once
#include "CoreMinimal.h"

class UWorld;
class AChuckCharacter;

// The help text at the top of the screen past the docks' first lessons (Claude, 2027-01-01; docs/TUTORIAL-TEXT.md). The user: "I want
// this to be 3 different pause menu options for tutorial text (Off, Minimal, and High ...)". In the menu: Off, Essential, Full.
//  - Essential: the docks' and sewer's first lessons (DockTutorial.h) and, later on, only what would otherwise stop a player: the
//    wind column, swinging to cross a wide gap, the skate's half pipe and the like.
//  - Full: these and a hint at every place on the way, saying what to do there.
// No hint names a place, a person or a creature the player may not know the name of. Each is shown once; again after three deaths
// since, and, with Full, again if he is still at that place two minutes on.
struct FChuckTips
{
    /** The line to show now (empty: none). Level 0-2 (ChuckSettings::TutorialLevel). */
    FString Update(UWorld* World, AChuckCharacter* Chuck, int32 Level, float Time);
    void Reset() { *this = FChuckTips(); }
    int32 Active = -1;

    static int32 Num();
    static const TCHAR* Text(int32 I);
    static int32 LevelOf(int32 I);
    /** -ChuckChultTest -ChuckTipsReview: every place found, every line short enough and free of names, each given where it belongs. */
    static void Review(AActor* Owner, AChuckCharacter* Chuck, int32 Failures);
private:
    struct FShown { float At = -1e9f; int32 Deaths = 0; bool bEver = false; };
    TArray<FShown> Shown;
    float Until = 0.f, Next = 0.f, Ended = -1e9f;
    int32 Deaths = 0;
    bool bWasLost = false;
};
