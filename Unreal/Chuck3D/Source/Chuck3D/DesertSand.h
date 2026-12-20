#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
class UMaterialInterface; class UDecalComponent;
#include "DesertSand.generated.h"

class UInstancedStaticMeshComponent;
class UAudioComponent;
class UDecalComponent;
class USoundBase;

// The desert's sand in motion (Claude, 2026-12-18; the user: "better send effects such as when walking and natural subtle wind
// on the sand and better realistic sand effects when going down the dunes"). One actor, as AFeySpores, draws it on instanced
// camera-facing quads (Unity Labs' CC0 WispySmoke01 flipbook for the dust, a soft dot for the grains; Tools/create_desert_assets.py):
//  - his steps on sand: a little dust and a few kicked grains at each planted paw, a print pressed into the sand that fades
//    after a while (decals), and a recorded footfall in dry sand (Tools/build_desert_sfx.py, Freesound CC0);
//  - his landings on sand: a bigger puff, a ring of grains, a short pour;
//  - the slide down a slipface: a spray of grains thrown down and out, dust rolling off his feet, rills of sand running on
//    down the face ahead of him, and the recorded sound of sand giving way, louder the faster he goes;
//  - the wind: low sheets of blown sand skimming the dunes round him along the wind, thicker on the crests, and spindrift
//    torn off the crests' lips, all rising and falling with the gusts (as does the wind's own recorded loop).
//  - (2026-12-19, the user: "sand coming off the top of dunes in the wind ... consistent with real deserts") plumes streaming off
//    the dunes' brinks downwind out to ~140 m (the crests found once from Desert::SandZ: high ground with the lee face falling
//    away downwind), long sheets out to 60 m, and fine grains streaming past low over the sand in the gusts.
// Only near the camera, and only while he is in the desert.
UCLASS()
class CHUCK3D_API ADesertSandFx : public AActor
{
    GENERATED_BODY()
public:
    ADesertSandFx();
    static ADesertSandFx* Get(UWorld* World, bool bCreate = true);
    virtual void Tick(float DeltaSeconds) override;
    /** A paw planted on sand (world): dust, grains, a print, a footfall. Facing: his heading. */
    void Step(const FVector& Paw, const FVector& Facing, float Speed);
    /** He came down on sand from Fall cm up. */
    void Land(const FVector& At, float Fall);
    int32 GetSteps() const { return Steps; }
    int32 GetPrints() const { return PrintsMade; }
    int32 GetLandings() const { return Landings; }
    int32 GetDustDrawn() const { return DustDrawn; }
    int32 GetGrainsDrawn() const { return GrainsDrawn; }
    int32 GetDriftDrawn() const { return DriftDrawn; }
    int32 GetPlumeDrawn() const { return PlumeDrawn; }
    int32 GetCrests() const { return Crests.Num(); }
    int32 GetMotesDrawn() const { return MotesDrawn; }
    int32 GetPlumesMade() const { return PlumesMade; }
    int32 GetMotesMade() const { return MotesMade; }
    int32 GetMissing() const { return Missing; }
    float GetSlideVolume() const { return SlideVol; }
    float GetGust() const { return Gust; }
    int32 GetSlideSprays() const { return SlideSprays; }
private:
    struct FGrain { FVector P, V; float Age = 0, Life = 1, Size = 1.5f, Shade = 1; bool bHug = false, bAir = false; };
    struct FCrest { FVector P; float Drop = 0.f; int8 Sand = -1; };   // a dune's brink (world), how sharply its lee falls away (0..1), on sand (-1 not yet traced)
    TArray<int32> NearCrests;
    TArray<FCrest> Crests;
    bool bCrestsBuilt = false;
    void BuildCrests();
    struct FDust { FVector P, V; float Age = 0, Life = 2, Size0 = 30, Size1 = 80, Frame = 0, Rate = 10, Spin = 0, SpinRate = 0, Peak = .4f, Stretch = 1; };
    TArray<FGrain> Grains;
    TArray<FDust> Dust, Drift, Plume;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> GrainFx;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> DustFx;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> DriftFx;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> PlumeFx;
    UPROPERTY() TArray<TObjectPtr<UDecalComponent>> Prints;
    UPROPERTY() TObjectPtr<UMaterialInterface> PrintMat;
    UDecalComponent* NewPrint();
    UPROPERTY() TObjectPtr<UAudioComponent> SlideSound;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> StepSounds;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> PourSounds;
    int32 TurfSteps = 0, NextPrint = 0, Steps = 0, PrintsMade = 0, Landings = 0, DustDrawn = 0, GrainsDrawn = 0, DriftDrawn = 0, PlumeDrawn = 0, MotesDrawn = 0, PlumesMade = 0, MotesMade = 0, Missing = 0, SlideSprays = 0;
    float Gust = .5f, SlideVol = 0.f, DriftCarry = 0.f, PlumeCarry = 0.f, MoteCarry = 0.f, SprayCarry = 0.f, RillCarry = 0.f, Clock = 0.f;
    bool bWasSliding = false;
    FRandomStream Rand;
    UInstancedStaticMeshComponent* Pool(const TCHAR* Name, const TCHAR* Material, int32 Count);
    void Puff(const FVector& At, int32 NGrains, float Speed, int32 NDust, float Size, const FVector& Push);
    void TickSlide(float Dt, class AChuckCharacter* Chuck);
    void TickWind(float Dt, const FVector& Eye);
};

/** From AChuckCharacter::PlayStep: true if the paw is on the desert's sand (the sand's own step played). */
bool DesertSandStep(AActor* Who, const FVector& Paw, const FVector& Facing, float Speed, const class UPrimitiveComponent* Floor);
/** From his landing: dust if it was on the desert's sand. */
void DesertSandLand(AActor* Who, const FVector& Feet, float Fall);
