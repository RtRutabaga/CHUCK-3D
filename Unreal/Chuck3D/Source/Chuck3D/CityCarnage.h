#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CityGunfire.h"
#include "CityCarnage.generated.h"

class ADockNPC;
class AChultRaptor;
class UAudioComponent;
class USoundBase;
class USoundAttenuation;
class UProceduralMeshComponent;
class AChultTRex;

/**
 * D6, the collided street's raptor attack (Claude, 2026-12-13; docs/regions/CITY.md "D6", slice 2; the user: "it must really
 * feel chaotic", PG-13, "the raptors attack the businessmen (no female NPCs are attacked)", "a good chaotic carnage feel ...
 * that will later work in that video trailer", "screaming in the background").
 *
 * Asleep until Chuck comes east of the building site (the crane's leap, or a respawn in D6); then three raptors break out of
 * Chult's ground into a street full of businesspeople, who run in a panic up and down it, round its holes. Each raptor is
 * given the nearest man still on his feet: it runs him down, pounces, and stands over him tearing at him (head down and
 * worrying, a snap at each bite) while he struggles; then it leaves him for the next. A man left alone a while scrambles up
 * and runs again, so it never runs out. Women run and scream but are never taken. They ignore
 * Chuck; one more keeps to the street's far side short of the tear and goes for him if he comes near it there (its jaw grab
 * and fling as in Chult; 2026-12-13, the user). The street is a chase line for the tricycle.
 * Sound: CC0 screams (Tools/Fetch-CityScreams.ps1): a man's at each takedown and while mauled, panicked ones from the
 * crowd, and two crowd-in-panic loops along the street.
 */
UCLASS()
class CHUCK3D_API ACityCarnage : public AActor
{
    GENERATED_BODY()
public:
    ACityCarnage();
    virtual void Tick(float DeltaSeconds) override;
    static ACityCarnage* Get(UWorld* World);
    void Start();
    bool IsStarted() const { return bStarted; }
    const TArray<ADockNPC*>& GetPeople() const { return People; }
    const TArray<AChultRaptor*>& GetRaptors() const { return Raptors; }
    AChultRaptor* GetGuard() const { return Guard; }
    int32 GetTakedowns() const { return Takedowns; }
    int32 GetGetUps() const { return GetUps; }
    int32 GetScreams() const { return Screams; }
    int32 GetWomenDown() const { return WomenDown; }
    int32 GetStains() const { return Stains.Num(); }
    int32 GetLitter() const { return LitterPieces; }
    bool IsCrowdPlaying() const;
    AChultTRex* GetRex() const { return Rex; }
    ADockNPC* GetMeal() const { return Meal; }
    const TArray<ADockNPC*>& GetOfficers() const { return Officers; }
    int32 GetShots() const { return Shots; }
    int32 GetShotsAtChuck() const { return ShotsAtChuck; }
    int32 GetHitsOnChuck() const { return Gunfire.HitsOnChuck; }
    int32 GetShotsBlocked() const { return Gunfire.Blocked; }
    int32 GetSpinShots() const { return SpinShots; }
    bool IsSpinnerFiring() const { for (const FOfficer& O : Cops) if (O.bSpinner && O.Stage == 1 && O.Aim > .8f) return true; return false; }
    int32 GetBulletsFlying() const { return Gunfire.Bullets.Num(); }
    bool HasEnteredTear() const { return bTearEntered; }
    bool IsTearWindPlaying() const;
    /** Tests: no officer aims at him (they still fire at the dinosaurs). */
    static bool bTestSparePlayer;
private:
    UPROPERTY() TArray<ADockNPC*> People;
    UPROPERTY() TArray<AChultRaptor*> Raptors;
    UPROPERTY() TArray<USoundBase*> ManScreams;
    UPROPERTY() TArray<USoundBase*> WomanScreams;
    UPROPERTY() TArray<UAudioComponent*> Crowd;
    UPROPERTY() USoundAttenuation* Near = nullptr;
    UPROPERTY() USoundAttenuation* Far = nullptr;
    UPROPERTY() USoundAttenuation* Cry = nullptr;   // the single screams
    UPROPERTY() AChultRaptor* Guard = nullptr;       // the one raptor that goes for Chuck
    UPROPERTY() UProceduralMeshComponent* Litter = nullptr;   // dropped briefcases and papers (section 0), stains where men were mauled (1)
    TArray<FVector4> Stains;   // (world centre, radius)
    int32 LitterPieces = 0;
    void BuildLitter();
    void BuildStains();
    TArray<float> FreeFor;     // per person: s down with no raptor on him
    TArray<float> NextCry;     // per person: when a mauled man next cries out
    TArray<uint8> WasDown;
    bool bStarted = false;
    float NextScream = 1.f, Clock = 0.f;
    int32 Takedowns = 0, GetUps = 0, Screams = 0, WomenDown = 0;
    void Scream(ADockNPC* Who, float Volume);
    // ---- slice 3 (2026-12-13): the T-rex over a prone man (the 2D game's "massive dinosaur appearing to eat the prone
    // businessperson"), and the police: stationary officers firing at the dinosaurs, hazards to him; one spins firing.
    UPROPERTY() AChultTRex* Rex = nullptr;
    UPROPERTY() ADockNPC* Meal = nullptr;
    UPROPERTY() TArray<ADockNPC*> Officers;
    UPROPERTY() UProceduralMeshComponent* Fx = nullptr;     // tracers, flashes, sparks (unlit)
    UPROPERTY() UProceduralMeshComponent* Kit = nullptr;    // the officers' pistols (lit)
    UPROPERTY() TArray<class UPointLightComponent*> Flashes;
    UPROPERTY() TArray<USoundBase*> ShotSounds;
    UPROPERTY() TArray<USoundBase*> CaseSounds;
    UPROPERTY() UAudioComponent* Siren = nullptr;
    struct FOfficer { int32 Stage = 0; float Time = 0.f, Pause = 1.f, Yaw = 0.f, Flash = -1.f, Aim = 0.f; int32 Left = 0; bool bSpinner = false, bAtChuck = false; FVector Target = FVector::ZeroVector; TWeakObjectPtr<AActor> Mark; };
    TArray<FOfficer> Cops;
    FCityGunfire Gunfire;
    int32 Shots = 0, ShotsAtChuck = 0, SpinShots = 0;
    void StartSlice3();
    void TickPolice(class AChuckCharacter* Chuck, float DeltaSeconds);
    void Fire(int32 I, const FVector& Muzzle, const FVector& Dir);
    void BuildFx();
    // ---- slice 4 (2026-12-13): the tear's chunks of asphalt and earth turning in it, needles blowing out, its wind
    UPROPERTY() UProceduralMeshComponent* TearBits = nullptr;
    UPROPERTY() UAudioComponent* TearWind = nullptr;
    bool bTearEntered = false;
    void TickTear(class AChuckCharacter* Chuck);
};
