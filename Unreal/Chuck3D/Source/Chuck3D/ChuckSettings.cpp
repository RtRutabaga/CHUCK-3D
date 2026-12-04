#include "ChuckSettings.h"
#include "AudioDevice.h"
#include "AudioDeviceManager.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "UObject/UObjectIterator.h"
#include "UObject/Package.h"

namespace
{
    const TCHAR* Section = TEXT("ChuckSettings");
    struct FState
    {
        bool bLoaded = false, bTutorial = true, bSubtitles = true, bGuide = true;
        float Music = 1.f, Game = 1.f;
        int32 MusicSounds = 0, GameSounds = 0;
    };
    FState& S()
    {
        // (a function-local static: nothing at namespace scope reads the command line before main; see packaged-static-init)
        static FState State;
        if (!State.bLoaded)
        {
            State.bLoaded = true;
            const FString Cmd = FCommandLine::Get();
            const bool bScripted = Cmd.Contains(TEXT("-Chuck")) && !Cmd.Contains(TEXT("-ChuckSettingsTest"));
            if (!bScripted && GConfig)
            {
                GConfig->GetBool(Section, TEXT("Tutorial"), State.bTutorial, GGameUserSettingsIni);
                GConfig->GetBool(Section, TEXT("Subtitles"), State.bSubtitles, GGameUserSettingsIni);
                GConfig->GetBool(Section, TEXT("GuideLights"), State.bGuide, GGameUserSettingsIni);
                GConfig->GetFloat(Section, TEXT("MusicVolume"), State.Music, GGameUserSettingsIni);
                GConfig->GetFloat(Section, TEXT("GameVolume"), State.Game, GGameUserSettingsIni);
                State.Music = FMath::Clamp(State.Music, 0.f, 1.f); State.Game = FMath::Clamp(State.Game, 0.f, 1.f);
            }
        }
        return State;
    }
    void Store()
    {
        // (never from a scripted run, -ChuckSettingsTest included: tests never touch a player's choices)
        if (!GConfig || FString(FCommandLine::Get()).Contains(TEXT("-Chuck"))) return;
        const FState& St = S();
        GConfig->SetBool(Section, TEXT("Tutorial"), St.bTutorial, GGameUserSettingsIni);
        GConfig->SetBool(Section, TEXT("Subtitles"), St.bSubtitles, GGameUserSettingsIni);
        GConfig->SetBool(Section, TEXT("GuideLights"), St.bGuide, GGameUserSettingsIni);
        GConfig->SetFloat(Section, TEXT("MusicVolume"), St.Music, GGameUserSettingsIni);
        GConfig->SetFloat(Section, TEXT("GameVolume"), St.Game, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    // The two classes, made once and kept (rooted), and known to every audio device.
    USoundClass* MakeClass(const TCHAR* Name)
    {
        USoundClass* C = NewObject<USoundClass>(GetTransientPackage(), Name);
        C->AddToRoot();
        if (GEngine && GEngine->GetAudioDeviceManager()) GEngine->GetAudioDeviceManager()->RegisterSoundClass(C);
        return C;
    }
    USoundClass* MusicClass() { static USoundClass* C = MakeClass(TEXT("ChuckMusic")); return C; }
    USoundClass* GameClass() { static USoundClass* C = MakeClass(TEXT("ChuckGame")); return C; }
    bool IsMusic(const USoundBase* Sound)
    {
        // the region and scene tracks: the waves at the top of /Game/Art/Audio (not its SFX or Voice folders)
        const FString Path = Sound->GetPathName();
        return Path.StartsWith(TEXT("/Game/Art/Audio/SW_"));
    }
}

bool ChuckSettings::Tutorial() { return S().bTutorial; }
bool ChuckSettings::Subtitles() { return S().bSubtitles; }
bool ChuckSettings::GuideLights() { return S().bGuide; }
float ChuckSettings::MusicVolume() { return S().Music; }
float ChuckSettings::GameVolume() { return S().Game; }
void ChuckSettings::SetTutorial(bool bOn) { S().bTutorial = bOn; Store(); }
void ChuckSettings::SetSubtitles(bool bOn) { S().bSubtitles = bOn; Store(); }
void ChuckSettings::SetGuideLights(bool bOn) { S().bGuide = bOn; Store(); }
void ChuckSettings::SetMusicVolume(float V, bool bStore) { S().Music = FMath::Clamp(V, 0.f, 1.f); if (bStore) Store(); Apply(false); }
void ChuckSettings::SetGameVolume(float V, bool bStore) { S().Game = FMath::Clamp(V, 0.f, 1.f); if (bStore) Store(); Apply(false); }
void ChuckSettings::Save() { Store(); }

void ChuckSettings::Apply(bool bScan)
{
    if (!GEngine || !GEngine->GetAudioDeviceManager()) return;
    USoundClass* Music = MusicClass(); USoundClass* Game = GameClass();
    // (the audio thread reads a class's properties afresh every update)
    Music->Properties.Volume = S().Music;
    Game->Properties.Volume = S().Game;
    if (!bScan) return;
    int32 Nm = 0, Ng = 0;
    for (TObjectIterator<USoundBase> It; It; ++It)
    {
        USoundBase* Sound = *It;
        if (!Sound || Sound->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject)) continue;
        USoundClass* Want = IsMusic(Sound) ? Music : Game;
        if (Sound->SoundClassObject != Want) Sound->SoundClassObject = Want;
        ++(Want == Music ? Nm : Ng);
    }
    S().MusicSounds = Nm; S().GameSounds = Ng;
}

float ChuckSettings::MusicClassVolume() { return MusicClass()->Properties.Volume; }
float ChuckSettings::GameClassVolume() { return GameClass()->Properties.Volume; }
int32 ChuckSettings::MusicSounds() { return S().MusicSounds; }
int32 ChuckSettings::GameSounds() { return S().GameSounds; }
