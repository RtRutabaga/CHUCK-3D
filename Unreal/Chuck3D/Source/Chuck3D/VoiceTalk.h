#pragma once
#include "CoreMinimal.h"

class USoundAttenuation;
class USoundBase;

/** The recorded lines that hold a whole speech or exchange (Claude, 2026-12-29; NPCVoiceData.h's cues): found by who and id. */
namespace VoiceTalk
{
    int32 Find(const TCHAR* Npc, const TCHAR* Id);                 // INDEX_NONE if there is none
    USoundBase* Sound(int32 Line);
    float Seconds(int32 Line);
    float Loudness(int32 Line, float T);                           // 0..1 at T
    /** The words said at T, held to the next ones over a short pause. False where nothing is written. */
    bool Words(int32 Line, float T, FString& Text, FString* Who = nullptr);
    /** Whose turn it is at T (as Words, but also where his words are not written). Empty between turns. */
    FString Turn(int32 Line, float T);
    USoundAttenuation* Falloff(UObject* Outer, float Full, float Fade);   // heard whole within Full, gone Fade beyond it
}
