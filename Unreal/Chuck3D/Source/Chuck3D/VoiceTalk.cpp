#include "VoiceTalk.h"
#include "NPCVoiceData.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace
{
    const NPCVoiceData::FLine* At(int32 I) { return I >= 0 && I < NPCVoiceData::LineCount ? &NPCVoiceData::Lines[I] : nullptr; }
    const NPCVoiceData::FCue* Cue(int32 Line, float T, float Hold)
    {
        const NPCVoiceData::FLine* L = At(Line); if (!L) return nullptr;
        for (int32 I = 0; I < L->CueCount; ++I)
        {
            const float Next = I + 1 < L->CueCount ? L->Cues[I + 1].At : L->Seconds;
            if (T >= L->Cues[I].At - .05f && T < FMath::Min(L->Cues[I].End + Hold, Next - .05f)) return &L->Cues[I];
        }
        return nullptr;
    }
}

int32 VoiceTalk::Find(const TCHAR* Npc, const TCHAR* Id)
{
    for (int32 I = 0; I < NPCVoiceData::LineCount; ++I) if (!FCString::Strcmp(NPCVoiceData::Lines[I].Npc, Npc) && !FCString::Strcmp(NPCVoiceData::Lines[I].Id, Id)) return I;
    return INDEX_NONE;
}
USoundBase* VoiceTalk::Sound(int32 Line) { const auto* L = At(Line); return L && *L->Sound ? LoadObject<USoundBase>(nullptr, L->Sound) : nullptr; }
float VoiceTalk::Seconds(int32 Line) { const auto* L = At(Line); return L ? L->Seconds : 0.f; }
float VoiceTalk::Loudness(int32 Line, float T)
{
    const auto* L = At(Line); if (!L || T < 0.f || L->Frames < 2) return 0.f;
    const float F = T * NPCVoiceData::EnvelopeRate; const int32 A = FMath::FloorToInt(F); if (A >= L->Frames - 1) return 0.f;
    return FMath::Lerp(float(L->Envelope[A]), float(L->Envelope[A + 1]), F - A) / 255.f;
}
bool VoiceTalk::Words(int32 Line, float T, FString& Text, FString* Who)
{
    const auto* C = Cue(Line, T, .7f); if (!C || !*C->Text) return false;
    Text = C->Text; if (Who) *Who = C->Who; return true;
}
FString VoiceTalk::Turn(int32 Line, float T) { const auto* C = Cue(Line, T, .1f); return C ? C->Who : TEXT(""); }
USoundAttenuation* VoiceTalk::Falloff(UObject* Outer, float Full, float Fade)
{
    auto* A = NewObject<USoundAttenuation>(Outer); FSoundAttenuationSettings& S = A->Attenuation;
    S.bAttenuate = S.bSpatialize = true; S.AttenuationShape = EAttenuationShape::Sphere; S.AttenuationShapeExtents = FVector(Full, 0.f, 0.f); S.FalloffDistance = Fade;
    S.SpatializationAlgorithm = ESoundSpatializationAlgorithm::SPATIALIZATION_Default; S.NonSpatializedRadiusStart = 400.f; S.NonSpatializedRadiusEnd = 120.f;   // (right beside him, not hard in one ear)
    return A;
}
