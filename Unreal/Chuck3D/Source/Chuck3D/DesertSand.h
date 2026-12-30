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
//  - (2026-12-23, the first of docs/regions/DESERT-SAND-IDEAS.md) a trail that lasts: his paws and his body's furrow pressed into a
//    render target under him that the sand's material reads (a groove with a lighter rim, a darker disturbed floor), filling in
//    slowly with the gusts; steps along a slipface's brink send a sheet of sand running down the face below, leaving a darker scar.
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
    /** (2026-12-29, the sand skate; SandSkate.cpp) A burst of it from At; the groove it presses (cm wide, 0..1 deep); what its
     *  edge throws up as it goes: Way it goes, Side (unit, or none) it throws, Amount and Hard 0..1. */
    void Burst(const FVector& At, int32 NGrains, float Speed, int32 NDust, float Size, const FVector& Push) { Puff(At, NGrains, Speed, NDust, Size, Push); }
    void Groove(const FVector& From, const FVector& To, float Width, float Deep);
    void Carve(const FVector& At, const FVector& Way, const FVector& Side, float Speed, float Amount, float Hard, float Dt);
    int32 GetCarved() const { return Carved; }
    /** (2026-12-23) What a paw comes down on: loose sand, wind-packed sand, the pan's crust, grit at the rock's foot, another world's turf. */
    enum EGround { Soft, Packed, Crust, Gravel, Turf, GroundKinds };
    int32 GetGroundSteps(int32 Kind) const { return GroundSteps[Kind]; }
    float GetWindOn() const { return WindOn; }
    float GetBoomPeak() const { return BoomPeak; }
    bool IsJacketBlown() const { return JacketWas.Num() > 0; }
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
    /** (2026-12-23, the sand set) the trail painted under him (stamps drawn, render target and collection found) and the sloughs
     *  his steps sent down slipfaces. */
    int32 GetTrailStamps() const { return TrailStamps; }
    bool HasTrail() const { return TrailRT != nullptr && SandMPC != nullptr && Brush != nullptr; }
    FLinearColor TrailAt(const FVector2D& Local) const;   // (tests: the trail target read back at a desert-local spot; slow, a GPU read)
    int32 GetSloughs() const { return Sloughs; }
    int32 GetTrailRecentres() const { return TrailRecentres; }
    /** The brink nearest a world point (desert-local), false if none found yet. */
    bool NearestCrest(const FVector& WorldFrom, FVector& OutWorld) const;
private:
    // the trail: a render target over a window of the desert (desert-local, wrapped), R pressed in (prints, his furrow), G the scars
    // of sloughed sand; the sand material reads it through MPC_DesertSand's Trail (centre x, y, window size, on)
    struct FStamp { FVector2D P; FVector2D Size; float Yaw; FLinearColor Col; };
    TArray<FStamp> Stamps;
    UPROPERTY() TObjectPtr<class UTextureRenderTarget2D> TrailRT;
    UPROPERTY() TObjectPtr<class UMaterialParameterCollection> SandMPC;
    UPROPERTY() TObjectPtr<class UTexture2D> Brush;
    FVector2D TrailC = FVector2D::ZeroVector, LastFurrow = FVector2D::ZeroVector;
    bool bTrailLive = false, bFurrow = false;
    float FadeCarry = 0.f, LastPour = -10.f;
    int32 TrailStamps = 0, Sloughs = 0, TrailRecentres = 0, Carved = 0;
    float CarveCarry = 0.f, CarveDust = 0.f, CarveSun = 1.75f, CarveSunTo = 1.75f, CarveSunAt = -10.f;
    void TickTrail(float Dt, class AChuckCharacter* Chuck);
    void Stamp(const FVector& World, FVector2D Size, float Yaw, const FLinearColor& Col);
    // sand set running down a slipface from its brink by a step along it
    struct FSlough { FVector P, Down; float Age = 0, Life = 2, Speed = 150, Carry = 0, Width = 20; FVector2D Painted; };
    TArray<FSlough> Slides;
    void TrySlough(const FVector& Paw);
    void TickSloughs(float Dt);
    struct FGrain { FVector P, V; float Age = 0, Life = 1, Size = 1.5f, Shade = 1; bool bHug = false, bAir = false; };
    struct FCrest { FVector P; float Drop = 0.f; int8 Sand = -1; };   // a dune's brink (world), how sharply its lee falls away (0..1), on sand (-1 not yet traced)
    TArray<int32> NearCrests;
    TArray<FCrest> Crests;
    bool bCrestsBuilt = false;
    void BuildCrests();
    struct FDust { FVector P, V; float Age = 0, Life = 2, Size0 = 30, Size1 = 80, Frame = 0, Rate = 10, Spin = 0, SpinRate = 0, Peak = .4f, Stretch = 1, Glow = 1; };   // (Glow: brighter than the still air's dust, the sun through what is thrown up)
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
    // (2026-12-23, idea 6) the other grounds' footfalls, each heard from the paw; the low note a big slipface sings as it runs
    UPROPERTY() TArray<TObjectPtr<USoundBase>> PackedSounds;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> CrustSounds;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> GravelSounds;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> TurfSounds;
    UPROPERTY() TObjectPtr<class USoundAttenuation> PawSound;
    UPROPERTY() TObjectPtr<UAudioComponent> BoomSound;
    void Footfall(int32 Kind, const FVector& Paw, float Run);
    int32 GroundSteps[GroundKinds] = {};
    float BoomVol = 0.f, BoomPeak = 0.f, SlideClock = 0.f;
    // (idea 8) the wind on him: the gust less what stands upwind of him; his jacket's hem and his fur read it (MPC_ChuckWind)
    void TickWindOn(float Dt, class AChuckCharacter* Chuck, bool bHere);
    UPROPERTY() TObjectPtr<class UMaterialParameterCollection> ChuckWind;
    UPROPERTY() TObjectPtr<UMaterialInterface> JacketMat;
    UPROPERTY() TMap<int32, TObjectPtr<UMaterialInterface>> JacketWas;
    float WindOn = 0.f, Exposed = 1.f, ShelterCarry = 0.f;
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
/** (2026-12-23) How hard the desert's wind blows on him (0..1; 0 outside the desert) and which way (world). */
float DesertWindOn(UWorld* World, FVector& OutDir);
bool DesertSandStep(AActor* Who, const FVector& Paw, const FVector& Facing, float Speed, const class UPrimitiveComponent* Floor);
/** From his landing: dust if it was on the desert's sand. */
void DesertSandLand(AActor* Who, const FVector& Feet, float Fall);
/** (2026-12-23) How deep his paws sink into the sand he stands on (cm): 0 off the desert's sand; shallow on the wind-packed
 *  windward backs, deepest on the loose lee and slipfaces. */
float DesertSandSink(const struct FHitResult& Floor);
