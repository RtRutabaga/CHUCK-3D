#pragma once
#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

// A short burst cut from any sound, a loop's too (2026-12-31; the user: "a deafening wind sound until i closed out"). The flap of the
// mushroom's, awnings' and griffons' cloth was the storm's canvas LOOP played as if it were a one-shot: it never ended, so each bounce
// left one more flag flogging in the wind. Never pass a looping wave to PlaySoundAtLocation or PlaySound2D; use this.
namespace ChuckSfx
{
    inline void Burst(const UObject* Context, USoundBase* Sound, const FVector& At, float Volume, float Pitch, USoundAttenuation* Falloff = nullptr, float Seconds = .9f)
    {
        if (!Sound) return;
        // (started anywhere in the loop, so that two bursts are not the same; it fades from its first moment and stops)
        const float Long = Sound->IsLooping() ? 20.f : 0.f;
        if (UAudioComponent* C = UGameplayStatics::SpawnSoundAtLocation(Context, Sound, At, FRotator::ZeroRotator, Volume, Pitch, FMath::FRandRange(0.f, Long), Falloff)) C->FadeOut(Seconds, 0.f, EAudioFaderCurve::Logarithmic);
    }
}
