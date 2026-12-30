// The trio's lines in the desert's last fight (Claude, 2026-12-30). The words and their places are the user's script (the 2D game's
// desert_trio.txt); the recordings are the user's. Each group waits for its beat on the encounter's clock and is then said through, one
// after another, whatever Chuck does. A line whose recording is not in yet runs on its subtitles (Tools/build_npc_voice.py).
#include "DesertTrio.h"
#include "DockSubtitles.h"
#include "NPCVoiceData.h"
#include "TempleHero.h"
#include "TempleSanctumBattle.h"
#include "VoiceTalk.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace
{
    struct FTrioLine { int32 Beat, Hero; const TCHAR* Npc; const TCHAR* Id; float Gap; };   // (Gap: s after the line before, or after the beat)
    const FTrioLine TrioLines[] = {
        {0, 0, TEXT("HeroFighter"), TEXT("trio_opening_00"), 1.4f},   // "There! It's opening!"
        {0, 1, TEXT("HeroWizard"), TEXT("trio_opening_01"), .4f},   // "I see it. Hold them back!"
        {0, 2, TEXT("HeroRanger"), TEXT("trio_opening_02"), .4f},   // "We've come too far to lose it now."
        {1, 1, TEXT("HeroWizard"), TEXT("trio_early_00"), 1.4f},   // "The boundaries are collapsing faster."
        {1, 0, TEXT("HeroFighter"), TEXT("trio_early_01"), .4f},   // "Can you still do it?"
        {1, 1, TEXT("HeroWizard"), TEXT("trio_early_02"), .4f},   // "I think so."
        {1, 2, TEXT("HeroRanger"), TEXT("trio_early_03"), .4f},   // "You think?"
        {1, 1, TEXT("HeroWizard"), TEXT("trio_early_04"), .6f},   // "Would you prefer I lie?"
        {2, 2, TEXT("HeroRanger"), TEXT("trio_midpoint_00"), 1.4f},   // "It's getting worse!"
        {2, 1, TEXT("HeroWizard"), TEXT("trio_midpoint_01"), .4f},   // "No. That's good."
        {2, 0, TEXT("HeroFighter"), TEXT("trio_midpoint_02"), .4f},   // "That doesn't look good."
        {2, 1, TEXT("HeroWizard"), TEXT("trio_midpoint_03"), .4f},   // "It's all in one place."
        {3, 1, TEXT("HeroWizard"), TEXT("trio_climax_00"), 1.4f},   // "I need another minute!"
        {3, 0, TEXT("HeroFighter"), TEXT("trio_climax_01"), .25f},   // "You said that a minute ago!"
        {3, 2, TEXT("HeroRanger"), TEXT("trio_climax_02"), .4f},   // "Just keep them off him!"
        {4, 1, TEXT("HeroWizard"), TEXT("trio_found_00"), 1.4f},   // "Wait."
        {4, 1, TEXT("HeroWizard"), TEXT("trio_found_01"), 1.3f},   // "I found it."
        {4, 2, TEXT("HeroRanger"), TEXT("trio_found_02"), .4f},   // "You're certain?"
        {4, 1, TEXT("HeroWizard"), TEXT("trio_found_03"), .7f},   // "No."
        {4, 0, TEXT("HeroFighter"), TEXT("trio_found_04"), .4f},   // "Good enough."
        {5, 2, TEXT("HeroRanger"), TEXT("trio_resolution_00"), 1.4f},   // "It's working!"
        {5, 1, TEXT("HeroWizard"), TEXT("trio_resolution_01"), .4f},   // "Don't move!"
        {5, 0, TEXT("HeroFighter"), TEXT("trio_resolution_02"), .4f},   // "Wasn't planning on it!"
        {6, 1, TEXT("HeroWizard"), TEXT("trio_caught_00"), 1.4f},   // "Something's caught in it."
        {6, 2, TEXT("HeroRanger"), TEXT("trio_caught_01"), .4f},   // "What?"
        {6, 1, TEXT("HeroWizard"), TEXT("trio_caught_02"), .9f},   // "...the rat."
        {6, 0, TEXT("HeroFighter"), TEXT("trio_caught_03"), .4f},   // "Can you get him out?"
        {6, 1, TEXT("HeroWizard"), TEXT("trio_caught_04"), .25f},   // "No!"
        {6, 2, TEXT("HeroRanger"), TEXT("trio_caught_05"), .4f},   // "Then where's he going?"
        {6, 1, TEXT("HeroWizard"), TEXT("trio_caught_06"), .4f},   // "Where he belongs!"
    };
    constexpr int32 TrioLineCount = UE_ARRAY_COUNT(TrioLines);
    const TCHAR* const TrioNames[] = {TEXT("Fighter"), TEXT("Wizard"), TEXT("Ranger")};
    constexpr float TrioJaw = 9.f;   // (degrees at the loudest, as in the sanctum)
}

int32 ADesertTrio::TalkLines() { return TrioLineCount; }
bool ADesertTrio::IsTalkDone() const { return TalkNext >= TrioLineCount && TalkNow < 0; }

void ADesertTrio::StopTalk(int32 From)
{
    if (Voice) { Voice->Stop(); Voice = nullptr; }
    if (TalkNow >= 0 && Battle.IsValid()) if (ATempleHero* H = Battle->GetHero(TrioLines[TalkNow].Hero)) H->SetSpeech(0.f);
    TalkNow = -1; TalkNext = From; TalkWait = TalkTime = 0.f; if (!From) TalkSaid = TalkHeard = 0;
}

void ADesertTrio::TickTalk(float Dt)
{
    if (TalkNow >= 0)
    {
        const FTrioLine& L = TrioLines[TalkNow]; TalkTime += Dt; ATempleHero* H = Battle.IsValid() ? Battle->GetHero(L.Hero) : nullptr;
        if (H) H->SetSpeech(VoiceTalk::Loudness(TalkVoice, TalkTime) * TrioJaw);
        if (TalkTime < VoiceTalk::Seconds(TalkVoice) + .1f) return;
        if (H) H->SetSpeech(0.f); TalkNow = -1; TalkWait = 0.f; if (IsTalkDone()) UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRIO_TALK_DONE said=%d of=%d heard=%d clock=%.1f"), TalkSaid, TrioLineCount, TalkHeard, Clock);
        return;
    }
    // (a clock moved on past a beat takes that beat's lines with it)
    while (TalkNext < TrioLineCount && TrioLines[TalkNext].Beat < Beat && Clock - BeatAt(TrioLines[TalkNext].Beat + 1) > 4.f) { ++TalkNext; TalkWait = 0.f; }
    if (TalkNext >= TrioLineCount || TrioLines[TalkNext].Beat > Beat || (TalkWait += Dt) < TrioLines[TalkNext].Gap) return;
    const FTrioLine& L = TrioLines[TalkNext]; TalkVoice = VoiceTalk::Find(L.Npc, L.Id); TalkNow = TalkNext++; TalkTime = 0.f; ++TalkSaid; ATempleHero* H = Battle.IsValid() ? Battle->GetHero(L.Hero) : nullptr;
    if (USoundBase* S = TalkVoice != INDEX_NONE && *NPCVoiceData::Lines[TalkVoice].Sound ? VoiceTalk::Sound(TalkVoice) : nullptr; S && H)
    {
        if (!VoiceFar) VoiceFar = VoiceTalk::Falloff(this, 2500.f, 9000.f);
        Voice = UGameplayStatics::SpawnSoundAttached(S, H->GetMesh(), TEXT("head"), FVector(0.f, 0.f, 5.f), EAttachLocation::KeepRelativeOffset, true, 1.f, 1.f, 0.f, VoiceFar); TalkHeard += Voice && Voice->IsPlaying();
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRIO_LINE %s %s clock=%.1f seconds=%.2f sound=%d"), L.Npc, L.Id, Clock, VoiceTalk::Seconds(TalkVoice), Voice && Voice->IsPlaying() ? 1 : 0);
}

bool ADesertTrio::IsVoiceHeard() const { return TalkNow >= 0 && Voice && Voice->IsPlaying(); }

bool ADesertTrio::GetSubtitle(FString& Speaker, FString& Text) const
{
    if (TalkNow < 0 || TalkVoice == INDEX_NONE || bApart) return false;
    const NPCVoiceData::FLine& L = NPCVoiceData::Lines[TalkVoice]; Speaker = TrioNames[TrioLines[TalkNow].Hero]; Text = DockSubtitles::At(L.Text, L.Seconds, TalkTime); return true;
}
