#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DesertTrio.generated.h"

class ATempleSanctumBattle;
class UAudioComponent;
class UPointLightComponent;
class UProceduralMeshComponent;
class USoundBase;
struct FMapSurf;

/**
 * The Collided Desert's last fight (Claude, 2026-12-25; docs/regions/COLLIDED-DESERT.md#the-final-trio-encounter; the 2D game's
 * desert_trio.txt and trio_encounter.py). A floor of nine worlds' plates between E8's last shore and the rift the wizard opens in the
 * east. The heroes hold a shelf before it; orcs come out of tears at the rim and charge the fighter and the ranger. The siege runs on a
 * clock, not on triggers: after the first beat the Astral Sea takes the floor from the west, from the midpoint the rift takes it from
 * the east (never under Chuck or the shelf), and once the wizard has found it the worlds underfoot change places. A death keeps the
 * running encounter. On the beats the heroes say the user's lines (DesertTrioTalk.cpp, 2026-12-30). After the
 * last one the horde stops, the rift's light swells, and the blast takes him (DesertBlast.h): the plates part, and fly past him.
 */
UCLASS()
class CHUCK3D_API ADesertTrio : public AActor
{
    GENERATED_BODY()
public:
    ADesertTrio();
    virtual void Tick(float DeltaSeconds) override;
    static ADesertTrio* Spawn(class ADesertSetting* Setting);
    static ADesertTrio* Get(const UWorld* World);

    static constexpr int32 Nx = 15; static constexpr int32 Ny = 10; static constexpr int32 BeatCount = 7;
    /** The seconds (from his setting foot on the floor) of each beat: opening, early, midpoint, climax, found it, resolution, caught. */
    static float BeatAt(int32 Beat);
    static constexpr float HoldAt = 183.f;   // (the last recording ends at about 181 s)

    bool IsRunning() const { return Clock >= 0.f; }
    bool IsHeld() const { return Clock >= HoldAt; }
    /** The trio's lines (DesertTrioTalk.cpp): what is being said, and whether a recording is sounding (the music ducks for it). */
    bool GetSubtitle(FString& Speaker, FString& Text) const;
    bool IsVoiceHeard() const;
    static int32 TalkLines();
    int32 GetSaid() const { return TalkSaid; }
    int32 GetHeard() const { return TalkHeard; }
    bool IsTalkDone() const;
    float GetClock() const { return Clock; }
    int32 GetBeat() const { return Beat; }
    /** Orcs still come: from the opening until the last beat. */
    bool IsHordeOn() const { return Clock >= 0.f && Beat < BeatCount - 1; }
    /** No floor at a world point (within Margin of its edge): gone, going, or out over the Sea. */
    bool OpenAt(const FVector& World, float Margin) const;
    /** The tears the orcs come through that are still open: where (world, on the floor), and the way they face. */
    int32 GetTears() const;
    bool TearAt(int32 Index, FVector& OutFeet, float& OutYaw) const;
    void TearFlash(int32 Index);
    /** Where a death on the floor puts him back. False when the encounter is not running. */
    bool RespawnAt(FVector& OutWorld) const;
    void Restart();

    ATempleSanctumBattle* GetBattle() const { return Battle.Get(); }
    /** The archers, the catapult and the red dragon (DesertSiege.h). */
    class ADesertSiege* GetSiege() const { return Siege; }
    // Tests.
    bool IsBuilt() const { return Cells.Num() == Nx * Ny && Crags >= 10 && !Missing; }
    int32 GetMissing() const { return Missing; }
    int32 GetCells() const;                       // still standing
    int32 GetEatenWest() const { return EatenWest; }
    int32 GetEatenEast() const { return EatenEast; }
    int32 GetChurns() const { return Churns; }
    int32 GetWorldsUnderfoot() const;
    int32 GetUnderHim() const { return UnderHim; }       // plates the rift took while he stood on them: must stay 0
    bool IsShelfWhole() const;
    float GetSwell() const { return Swell; }
    /** The blast (DesertBlast.h): the plates part from around a point, then are thrown out; the heroes' shelf stands. */
    void BreakApart(const FVector& Local);
    void Blow();
    /** Dev: its clock runs from here once he stands on it. */
    void StartAt(float Seconds) { StartFrom = Seconds; }
    bool IsApart() const { return bApart; }
    FVector GetRiftAt() const;
    /** Its plates and crags, given up to the flight between worlds: rebuilt so that every world has as many. */
    struct FFlightPiece { USceneComponent* C = nullptr; int32 World = 0; float R = 0.f; bool bLarge = false; };
    void TakeForFlight(TArray<FFlightPiece>& Out);
    /** Tests: the clock moved on (what falls due in between falls as it is passed). */
    void SkipTo(float Seconds) { if (Clock >= 0.f) Clock = FMath::Max(Clock, Seconds); }
protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    enum class EPlate : uint8 { Whole, Shaking, Falling, Taken, Gone };
    struct FCell
    {
        int32 World = 0, First = 0, Column = 0, Row = 0; EPlate State = EPlate::Whole; float Time = 0.f, Due = -1.f; bool bEast = false, bBig = false;
        FVector Home = FVector::ZeroVector, Vel = FVector::ZeroVector; FRotator Spin = FRotator::ZeroRotator; FVector2D Corner[4]; TArray<FVector2D> Rim;
    };
    struct FTear { FVector At; float Yaw; int32 Cell; float Flash; };
    TArray<FCell> Cells;
    TArray<FTear> Tears;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Plates;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Dressing;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> TearCards;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> TearLights;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Adrift;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Seams;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> FlashVeil;
    UPROPERTY() TObjectPtr<UPointLightComponent> RiftLight;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> RiftMat;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> CrackSounds;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> FallSounds;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> RumbleSounds;
    UPROPERTY() TObjectPtr<class ADesertSiege> Siege;
    UPROPERTY() TObjectPtr<USoundBase> TearSound;
    UPROPERTY() TObjectPtr<class USoundAttenuation> Far;
    UPROPERTY() TMap<FString, TObjectPtr<UObject>> Assets;
    TWeakObjectPtr<ATempleSanctumBattle> Battle;
    TArray<FVector> AdriftHome; TArray<int32> AdriftWorld; TArray<float> AdriftR;
    FVector ApartFrom = FVector::ZeroVector; float ApartTime = 0.f, BlownAt = -1.f, StartFrom = 0.f; bool bApart = false, bTakenAway = false;
    FRandomStream Random;
    float Clock = -1.f, NextChurn = 0.f, FlashLeft = 0.f, Swell = 0.f, Age = 0.f, SoundAt = 0.f, NextRumble = 0.f;
    int32 Beat = 0, Crags = 0, Missing = 0, EatenWest = 0, EatenEast = 0, Churns = 0, UnderHim = 0;
    bool bSeamsStale = false;
    UPROPERTY() TObjectPtr<UAudioComponent> Voice; UPROPERTY() TObjectPtr<class USoundAttenuation> VoiceFar;
    int32 TalkNext = 0, TalkNow = -1, TalkVoice = INDEX_NONE, TalkSaid = 0, TalkHeard = 0; float TalkWait = 0.f, TalkTime = 0.f;
    void TickTalk(float Dt);
    void StopTalk(int32 From);

    template<class T> T* Asset(const FString& Path);
    void Build();
    void BuildPlate(int32 I, bool bFirst);
    void Dress(int32 I, bool bBig);
    void BuildCrags();
    void BuildTears();
    void BuildSeams();
    int32 CellAt(const FVector2D& P) const;
    static bool Kept(int32 C, int32 R);
    static bool Shelf(int32 C, int32 R);
    void OnBeat(int32 K, int32 Under);
    void Advance(int32 K, int32 Under);
    void Churn(int32 Under);
    void Shake(int32 I, bool bEast, float After);
    void TickPlates(float Dt, int32 Under);
    void TickApart(float Dt);
    void PlayAt(USoundBase* S, const FVector& Local, float Volume, float Pitch);
};
