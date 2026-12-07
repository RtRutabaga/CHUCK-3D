#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"
#include "FeyBog.generated.h"

class AChuckCharacter;
class ACameraActor;
class UAudioComponent;
class USoundBase;
class USoundAttenuation;

// The Deepwood bog's hands (Claude, 2026-12-05; docs/regions/FEYWILD-BOG.md). The user: "over the bog i want dark bog-water
// hands to reach out and grab at chuck, as a hazard he needs to jellyfish fly around to dodge, if they catch him the jelly
// fish flies off and he gets dragged under ... causing a death and respawn at the start of the bog".
//  - While he is over the black water (FeyMap::Bog) a hand comes up now and then where he is heading: first rings and
//    bubbles on the water where it will be (the tell, 1.25 s), then a long dark arm rises out of it in .45 s, reaching as
//    high as he hung when the ripples began, its fingers spread, leaning a little toward him; it stays 1.1 s, then sinks.
//    Never more than four at once. He dodges by steering the jellyfish away from the ripples (12-06).
//  - Wading in it (on foot in the water) brings one up under him at once.
//  - Caught (a hand's fingers reach his body): the jellyfish lets go and flies off (AFeyJelly::Flee), the hand closes round
//    him and pulls him down, he struggles at the surface (Tumble, then RiverStruggle) and goes under; dark; back at the
//    near bank (the Deepwood North spot, marked reached as he comes to the bog) as from any death.
//  - Calm while the route walker passes (AFeyLife spawns it only when !bCalm).
// Built procedurally each frame (M_FeyBogHand: vertex colour, wet; Tools/create_fey_bog_assets.py).
UCLASS()
class CHUCK3D_API AFeyBog : public AActor
{
    GENERATED_BODY()
public:
    AFeyBog();
    virtual void Tick(float DeltaSeconds) override;
    static AFeyBog* Spawn(UWorld* World, int32 District);
    static AFeyBog* Get();
    /** (tests) A hand at a place (local X, Y), its tell starting now. */
    void ForceHand(const FVector2D& LocalXY, float Tell = .85f);
    bool IsDragging() const { return Held.IsValid(); }
    int32 GetHandCount() const { return Hands.Num(); }
    static int32 Tells;
    static int32 Rises;
    static int32 Catches;
    static int32 Drowned;
    static int32 WadeCalls;
    static bool bTestHold;   // (tests: no hands of their own until cleared)
    // (2026-12-06, the user: "I found it impossible to pass, I want this slightly challenging but not too bad, maybe by
    //  having ripples appear before hands so as long as you swerve when you see a ripple you can dodge it") The ripples are
    //  the promise: a hand comes up exactly where they spread, 1.25 s later, timed for him arriving if he keeps on as he
    //  is; it reaches up to the height it saw him at and leans only a little toward him, so a swerve of a body's length
    //  clears it. (12-05 had .85 s tells, 115 cm leans, 74 cm catches and the arm following his height: no way past.)
    static constexpr float TellTime = 1.25f;
    static constexpr float RiseTime = .45f;
    static constexpr float StayTime = 1.1f;
    static constexpr float SinkTime = .7f;
    static constexpr float CatchR = 50.f;   // a fingertip or the palm this near his body's middle line
    static constexpr float LeanMax = 50.f;  // how far a hand leans off its column (its ripples) toward him
    static constexpr int32 MaxHands = 4;
    /** (tests) Each hand now: where its ripples are (world), how long since they began, and whether it is still to rise. */
    struct FThreat { FVector Base; float Age; bool bTell; };
    void GetThreats(TArray<FThreat>& Out) const { for (const FHand& H : Hands) Out.Add({H.Base, H.T, H.T < H.Tell}); }
    int32 GetDripCount() const { return Dripping.Num(); }
    static int32 DripsShed;
protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    struct FHand
    {
        FVector Base = FVector::ZeroVector;   // (world, on the water)
        FVector Wrist = FVector::ZeroVector, Aim = FVector(1, 0, 0);
        float T = 0.f, Tell = TellTime, Height = 190.f, Seed = 0.f, Grip = 0.f, NextRing = 0.f;
        float DripDue = 0.f, SinceRise = 0.f;
        mutable FVector Tips[5];      // (world, as last drawn: AddHand) the fingertips, where drops hang and swell
        mutable int32 NumTips = 0;
        float Pend[5] = {0.f, .3f, .55f, .15f, .75f};   // each tip's hanging drop, 0..1 to its fall
        bool bRisen = false, bHolding = false;
    };
    struct FDrip { FVector P = FVector::ZeroVector, V = FVector::ZeroVector; float R = 1.5f; };
    void NewHand(const FVector& World, float Tell);
    void TickDrips(float Dt);
    FVector ArmPoint(const FHand& H, float U) const;
    void TickHands(float Dt, AChuckCharacter* Chuck, bool bOver);
    void TickDrag(float Dt, AChuckCharacter* Chuck);
    void Catch(FHand& H, AChuckCharacter* Chuck);
    bool Touches(const FHand& H, const AChuckCharacter* Chuck) const;
    void BuildMesh();
    void AddHand(struct FMapSurf& S, const FHand& H) const;
    void PlayOn(AChuckCharacter* Chuck, uint8 Clip, float Rate, float Dt, float Blend);
    void Sound(USoundBase* S, const FVector& At, float Volume, float Pitch);
    float WaterZ() const;
    UPROPERTY() UProceduralMeshComponent* Mesh = nullptr;
    UPROPERTY() UAudioComponent* Murk = nullptr;
    UPROPERTY() ACameraActor* View = nullptr;
    UPROPERTY() TArray<USoundBase*> Splashes;
    UPROPERTY() TArray<USoundBase*> Drips;
    UPROPERTY() USoundBase* GrabSound = nullptr;
    UPROPERTY() USoundAttenuation* Attenuation = nullptr;
    TArray<FHand> Hands;
    TArray<FDrip> Dripping;   // (water and muck running off the arms and falling back: 2026-12-05)
    float NextDripSound = 0.f;
    TWeakObjectPtr<AChuckCharacter> Held;
    int32 HeldHand = -1, District = -1, Shown = 0;
    float Clock = 0.f, NextHand = 1.f, DragT = 0.f, DragYaw = 0.f, Wading = 0.f;
    FVector DragFrom = FVector::ZeroVector, DragTo = FVector::ZeroVector;
    FVector LastAt = FVector::ZeroVector, Vel = FVector::ZeroVector;
    bool bFaded = false;
    bool bDripMaterial = false;
};
