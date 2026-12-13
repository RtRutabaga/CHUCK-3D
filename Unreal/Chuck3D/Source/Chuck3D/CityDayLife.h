#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CityGunfire.h"
#include "CityDayLife.generated.h"

class ADockNPC;
class AChuckCharacter;
class UProceduralMeshComponent;
class UPointLightComponent;
class USoundAttenuation;
class USoundBase;

/**
 * The day city's walking people and its two kinds of officer (Claude, 2026-12-13; docs/regions/CITY.md "People" and "Hazards
 * and creatures"; the user: "please also proceed with animal control, police, and the lady in red, lady in red is a matrix
 * reference so design accordingly").
 *
 * - The lady in red strolls round the plaza's fountain against a stream of people all in black suits: the one figure in
 *   colour. They step aside for her and their heads turn after her. Everyone's line is the 2D game's "Ah! A rat!".
 * - Animal Control: men with a net on a pole, each walking a beat (D2, D4). One who sees the rat fixes on him, jogs after
 *   him (slower than his run), and within reach draws the pole back (the tell) and swings the net down where he was: clear of
 *   it, the swing misses. Caught, he is held under the net four seconds, then let go and left alone a while. Lost from sight,
 *   up out of reach, or scratched off four times, the man goes back to his beat the way he came.
 * - Police (D3 on): stationary; one who sees him draws, holds a red aiming light on him over a second (the tell; it stops
 *   following him just before the shot), then fires once. The bullet travels: a roll or a wall beats it. A hit is one Sanity.
 *
 * Everyone sleeps while he is far away. A death puts the officers back (Chuck's ResetGeneration).
 */
UCLASS()
class CHUCK3D_API ACityDayLife : public AActor
{
    GENERATED_BODY()
public:
    ACityDayLife();
    virtual void Tick(float DeltaSeconds) override;
    static ACityDayLife* Get(UWorld* World);
    enum class ENet : uint8 { Beat, Notice, Chase, Draw, Swing, Recover, Hold, Back };
    struct FNetter
    {
        ADockNPC* N = nullptr;
        FVector A = FVector::ZeroVector, B = FVector::ZeroVector;   // his beat (world, feet)
        TArray<FVector> Trail;              // the way he came since leaving it
        ENet State = ENet::Beat;
        float Time = 0.f, Pause = 0.f, Unseen = 0.f, Cooldown = 0.f, Stuck = 0.f, Raise = 0.f, Side = 1.f;
        int32 Scratches0 = 0;
        bool bToB = true;
        FVector Aim = FVector::ZeroVector;  // where the net comes down (feet)
        FVector PoleDir = FVector::UpVector, Hoop = FVector::ZeroVector, Tail = FVector::ZeroVector;
    };
    struct FCop
    {
        ADockNPC* N = nullptr;
        float HomeYaw = 0.f, Yaw = 0.f, Time = 0.f, Pause = 1.f, Aim = 0.f, Flash = -1.f;
        int32 Stage = 0, Fired = 0;
        FVector Target = FVector::ZeroVector;
    };
    const TArray<FNetter>& GetNetters() const { return Netters; }
    const TArray<FCop>& GetCops() const { return Cops; }
    const TArray<ADockNPC*>& GetCrowd() const { return Crowd; }
    ADockNPC* GetLady() const { return Lady; }
    const TCHAR* GetNetState(int32 I) const;
    int32 GetNotices() const { return Notices; }
    int32 GetSwings() const { return Swings; }
    int32 GetCatches() const { return Catches; }
    int32 GetReleases() const { return Releases; }
    float GetLastHold() const { return LastHold; }
    int32 GetShots() const { return Shots; }
    int32 GetHitsOnChuck() const { return Gunfire.HitsOnChuck; }
    int32 GetShotsBlocked() const { return Gunfire.Blocked; }
    int32 GetBulletsFlying() const { return Gunfire.Bullets.Num(); }
    int32 GetHeadsTurned() const { return HeadsTurned; }
    float GetClosestPass() const { return ClosestPass; }
    // Tuning (Chuck: run 225, sprint 380 cm/s).
    static constexpr float NetSight = 1000.f;
    static constexpr float NetLose = 1700.f;
    static constexpr float NetChase = 195.f;
    static constexpr float NetReach = 165.f;
    static constexpr float NetHold = 4.f;
    static constexpr float CopSight = 2100.f;
    static constexpr float CopTell = 1.25f;
    /** The officers take no notice of him (trials about other things in the day city; a trial of this one clears it). */
    static bool bOfficersBlind;
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY() ADockNPC* Lady = nullptr;
    UPROPERTY() TArray<ADockNPC*> Crowd;
    UPROPERTY() TArray<ADockNPC*> Officers;      // (kept for the collector: the netters, then the police)
    UPROPERTY() UProceduralMeshComponent* Fx = nullptr;
    UPROPERTY() UProceduralMeshComponent* Kit = nullptr;
    UPROPERTY() UPointLightComponent* FlashLight = nullptr;
    UPROPERTY() USoundAttenuation* Near = nullptr;
    UPROPERTY() TArray<USoundBase*> ShotSounds;
    UPROPERTY() TArray<USoundBase*> SwingSounds;
    struct FStroll { float Ring = 1500.f, Dir = 1.f, Speed = 105.f, Off = 0.f; bool bTurned = false; };
    TArray<FStroll> Strolls;                     // the crowd's, then the lady's last
    TArray<FNetter> Netters;
    TArray<FCop> Cops;
    FCityGunfire Gunfire;
    uint32 SeenReset = 0;
    int32 Notices = 0, Swings = 0, Catches = 0, Releases = 0, Shots = 0, HeadsTurned = 0;
    float LastHold = 0.f, ClosestPass = 1e6f;
    bool bKitDrawn = false;
    void TickStrollers(AChuckCharacter* Chuck, float Dt);
    void TickNetter(FNetter& E, AChuckCharacter* Chuck, float Dt);
    void TickCop(FCop& C, AChuckCharacter* Chuck, float Dt);
    void SetNet(FNetter& E, ENet State);
    void ResetOfficers();
    FVector Steer(const FNetter& E, const FVector& To) const;
    bool Sees(const ADockNPC* N, const AChuckCharacter* Chuck, float Range, float MinDot) const;
    void DrawKit(const AChuckCharacter* Chuck);
};
