#pragma once
#include "CoreMinimal.h"

class UWorld;

// The player's options (the user, 2026-12-03): from the pause menu's and the title's Options page. Kept in the game's user
// settings file (GameUserSettings.ini, section [ChuckSettings]) so they hold from one run to the next.
//  - Tutorial: the tutorial text at the top of the screen: 0 Off, 1 Essential (the first lessons, and later only what would
//    otherwise stop a player), 2 Full (a hint at every place on the way; 2027-01-01, the user; ChuckTips.h);
//  - Subtitles: the spoken lines' subtitles (the Pit Fiend's Infernal script too); the small F to close a talk still shows;
//  - GuideLights: the gold guide lights of the ship's storm ending (AShipEnding);
//  - MusicVolume, GameVolume: 0-1. Music is the region and scene tracks (the SW_ waves in /Game/Art/Audio); the game is every
//    other sound (effects, voices, ambience). Each has its own sound class, made here at run time; the sounds already loaded
//    are given theirs by Apply, twice a second, and as each new one loads.
// Scripted runs (a -Chuck switch on the command line, but -ChuckSettingsTest) always use the defaults, so a player's choices
// never change what the verification sees.
namespace ChuckSettings
{
    int32 TutorialLevel();
    const TCHAR* TutorialName();
    inline bool Tutorial() { return TutorialLevel() > 0; }
    bool Subtitles();
    bool GuideLights();
    float MusicVolume();
    float GameVolume();
    void SetTutorialLevel(int32 Level);
    void SetSubtitles(bool bOn);
    void SetGuideLights(bool bOn);
    void SetMusicVolume(float V, bool bStore = true);   // (bStore false while a slider is dragged; Save after)
    void SetGameVolume(float V, bool bStore = true);
    void Save();
    /** Gives every loaded sound its class and sets the classes' volumes (cheap: call it often). */
    void Apply(bool bScan = true);
    /** (Tests) the music and game classes' volumes as set. */
    float MusicClassVolume();
    float GameClassVolume();
    /** (Tests) the classes the loaded sounds have been given. */
    int32 MusicSounds();
    int32 GameSounds();
}
