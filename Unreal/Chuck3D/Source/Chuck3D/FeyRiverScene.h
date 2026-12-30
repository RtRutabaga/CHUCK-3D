#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FeyRiverScene.generated.h"

class AChuckCharacter;
class ACameraActor;
class UAudioComponent;
class USoundBase;
class UPointLightComponent;

// Scene time of the arrival music's bar K: the score enters at 3.5 s on its own first note (bar lines at 0.497 + 1.929 k s of song).
namespace FeyRiver { constexpr float Bar(int32 K) { return 3.997f + 1.929f * K; } }

/**
 * The river cutscene (Claude, 2026-11-19; docs/regions/FEYWILD.md#the-river-cutscene, build stage 2). The Feywild river
 * that swept Chuck into the tear at Phlegethos's fortress (PhlegethosBleed.cpp) carries him into the Feywild:
 *  1. near darkness round his head in a root tunnel, the water roaring, muffled each time he goes under, sharp and loud as he
 *     surfaces, at no steady rhythm; the score (the user's Feywild arrival, SW_FeywildArrival; 2026-12-30) begins under it;
 *  2. a glimpse of light ahead, and on the score's first swell (bar 4) out of the tunnel's mouth: the Feywild opens round the
 *     river, bare rock and root, then moss, fungi, flowers, old oaks, the low gold sun ahead;
 *  3. the slice's stream above the two-step falls (bar 12); he hangs over the big lip in the score's lull and goes into the
 *     pond as the bass drops (bar 15);
 *  4. across the still pond with the score's groove, from high up and then close beside him;
 *  5. (2026-12-30, the user: he landed "in a really unrealistic way": he had dived a metre and a half out of the water onto the
 *     bank) his paws find the bottom; on the big hit (bar 21) he drags himself out on all fours, his arms give way, he lies there
 *     through the quiet part, and stands as the score opens up (bar 25): the glade ahead of him.
 * The clock is scene time from the sweep's end; song time is Clock - Score and the bars fall at Bar(k). The song goes on past the
 * scene and is faded out under the region's own. No control: Esc skips to the end. The river's set is its own (BuildRiver).
 */
UCLASS()
class CHUCK3D_API AFeyRiverScene : public AActor
{
    GENERATED_BODY()
public:
    AFeyRiverScene();
    virtual void Tick(float DeltaSeconds) override;
    static AFeyRiverScene* Start(AChuckCharacter* Chuck);
    void Skip();
    float GetClock() const { return Clock; }
    bool IsMusicPlaying() const;
    static constexpr float Score = 3.5f;
    // The beats.
    static constexpr float Light = 1.2f;                  // out of the black into near darkness
    static constexpr float Glimpse = 6.5f;                // the light ahead in the tunnel
    static constexpr float Out = FeyRiver::Bar(4);        // 11.71: the first swell: outside the tunnel's mouth
    static constexpr float Face = FeyRiver::Bar(7);       // 17.50: close on him among the banks
    static constexpr float Ahead = FeyRiver::Bar(9);      // 21.36: behind him, the river ahead, the sun
    static constexpr float Banks = FeyRiver::Bar(11);     // 25.22: from the bank as he is swept past
    static constexpr float Falls = FeyRiver::Bar(12);     // 27.15: the stream above the falls
    static constexpr float UpperLip = 29.02f;
    static constexpr float Shelf = 29.95f;
    static constexpr float LowerLip = 31.91f;             // over the edge in the lull
    static constexpr float Plunge = FeyRiver::Bar(15);    // 32.93: the bass drops
    static constexpr float Surface = 34.f;
    static constexpr float Wide = FeyRiver::Bar(16);      // 34.86: high over the pond, small under the falls
    static constexpr float Drift = FeyRiver::Bar(18);     // 38.72: beside him
    static constexpr float Wade = FeyRiver::Bar(20);      // 42.58: his paws find the bottom
    static constexpr float Wash = FeyRiver::Bar(21);      // 44.51: the big hit: out of the water
    static constexpr float Drop = 46.75f;                 // his arms give way
    static constexpr float Rise = 50.3f;                  // the score opens again
    static constexpr float Stood = 52.05f;
    static constexpr float Last = FeyRiver::Bar(25);      // 52.22: behind him, the glade
    static constexpr float End = 56.2f;
private:
    TWeakObjectPtr<AChuckCharacter> Chuck;
    UPROPERTY() ACameraActor* Camera = nullptr;
    UPROPERTY() UAudioComponent* Music = nullptr;
    UPROPERTY() UAudioComponent* Rush = nullptr;    // the river's wash
    UPROPERTY() UAudioComponent* Roar = nullptr;    // its deeper roar, rising toward the falls
    UPROPERTY() UAudioComponent* Under = nullptr;   // (2026-12-01) the river heard from under it (a hydrophone), while his head is under
    UPROPERTY() TArray<USoundBase*> Splashes;       // (2026-12-01) recorded body-sized splashes (SFX_FeyBodySplash_*)
    UPROPERTY() TArray<USoundBase*> Paddles;        // ...and his paws on the water, one per stroke of RiverStruggle (SFX_FeyPaddle_*)
    UPROPERTY() USoundBase* LandSound = nullptr;
    UPROPERTY() UPointLightComponent* Glow = nullptr;   // the faint cold light round his head in the dark
    float Clock = 0, SkipAt = 0;
    bool bSkipping = false, bStage = false, bFinished = false, bUnder = false, bWashed = false, bRose = false;
    int32 Surfacings = 0, SplashCount = 0, PaddleCount = 0, Strokes = 0, CrawlSteps = 0;
    float StrokeFrom = -1.f, StrokeTo = -1.f;   // RiverStruggle's clip time over this frame (-1: not paddling)
    FVector ShoreAt = FVector::ZeroVector, DriftFrom = FVector::ZeroVector;
    float ShoreYawDeg = 0;
    int32 PartFrames[3] = {0, 0, 0};
    float PartTime[3] = {0, 0, 0}, PartWorst[3] = {0, 0, 0};
    void BuildStage();
    /** Distance along the river (cm) at scene time T, before the falls. */
    static float RiverS(float T);
    /** Head under the water (the first seconds' dunks, the plunge). */
    bool IsUnder(float T) const;
    FVector ChuckTarget() const;
    void UpdateChuck(float DeltaSeconds);
    void UpdateCamera();
    void UpdateSound(float DeltaSeconds);
    void Events(float From, float To);
    void PlaySplash(const FVector& World, float Volume, float Pitch);
    void Finish();
    void Aim(const FVector& From, const FVector& At, float FocalMM, float FStop, float Bias = 0.f);
};
