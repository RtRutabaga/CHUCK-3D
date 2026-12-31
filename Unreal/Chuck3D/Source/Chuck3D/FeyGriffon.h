#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChuckBonePose.h"
#include "FeyGriffon.generated.h"

class UPoseableMeshComponent;
class UBoxComponent;
class USoundBase;
class USoundAttenuation;

/**
 * Zephyros' griffons (Claude, 2026-12-06; docs/regions/ZEPHYROS-TOWER.md slice 2, the user's specification: "griffons resting
 * in each nest ... pets, neutral but attentive"). The mesh is Tools/build_fey_griffon.py's (rest: standing, wings spread),
 * posed here in code (FChuckBonePose, as the hare is).
 *
 * In a nest it lies like a resting cat with its wings folded along its flanks; it turns its head about (and to Chuck when he
 * is near), grooms a wing, shifts its wings and cries now and then. Too close, or into its nest, and it rises with its wings
 * raised and screeches; if he stays or comes on it strikes with its beak (a bite: knocked back and one Sanity), then settles
 * once he has gone.
 *
 * Flying (two of them): circling the tower outside under the hat, beating and gliding, banking into the turn.
 */
UCLASS()
class CHUCK3D_API AFeyGriffon : public AActor
{
    GENERATED_BODY()
public:
    AFeyGriffon();
    /** Lying in a nest: its middle (world), its radius and the way it faces. */
    void InitNest(const FVector& Centre, float NestR, float Yaw, int32 Seed);
    /** Circling: about Axis (world, at the height it keeps), at Radius, going round at Speed (cm/s; negative: the other way). */
    void InitFlying(const FVector& Axis, float Radius, float Speed, float Start, int32 Seed);
    virtual void Tick(float Dt) override;

    enum class EState : uint8 { Rest, Warn, Strike, Fly };
    EState GetState() const { return State; }
    const TCHAR* GetStateName() const;
    int32 GetWarnings() const { return Warnings; }
    int32 GetStrikes() const { return Strikes; }
    int32 GetHits() const { return Hits; }
    int32 GetGrooms() const { return Grooms; }
    int32 GetCries() const { return Cries; }
    bool IsFlying() const { return bFlying; }
    int32 Heard = 0, Hushed = 0;   // (its sounds played, and those kept back while he is not in the Aerie)
    bool HasRig() const { return Pose.bReady; }
    /** The beak's tip and the nest's middle (world). */
    FVector GetBeak() const;
    FVector GetNest() const { return Nest; }
    float GetNestR() const { return NestRadius; }
    /** Its height over the nest at its back's highest (world), lying, for tests. */
    float GetBackHeight() const;
    /** How far Chuck may come before it warns (from the nest's middle), and strikes. */
    float WarnRadius() const { return NestRadius + 110.f; }
    float StrikeRadius() const { return NestRadius - 40.f; }

private:
    UPROPERTY() USceneComponent* Root = nullptr;
    UPROPERTY() UPoseableMeshComponent* Body = nullptr;
    UPROPERTY() UBoxComponent* Block = nullptr;
    UPROPERTY() TArray<USoundBase*> Cry;
    UPROPERTY() TArray<USoundBase*> Screech;
    UPROPERTY() USoundBase* Flap = nullptr;
    UPROPERTY() USoundBase* Lash = nullptr;
    UPROPERTY() USoundAttenuation* Attenuation = nullptr;

    void Setup(int32 Seed);
    void Think(float Dt);
    void Animate(float Dt);
    void Sound(USoundBase* S, float Volume, float Pitch);

    FChuckBonePose Pose;
    enum { BRoot, BSpine, BChest, BNeck, BHead, BHips, BTail1, BTail2, BTail3,
        BFUpL, BFLoL, BFFootL, BFUpR, BFLoR, BFFootR, BThighL, BShinL, BHFootL, BToeL, BThighR, BShinR, BHFootR, BToeR,
        BWing1L, BWing2L, BWing3L, BWing1R, BWing2R, BWing3R, BCount };
    int32 Bone[BCount];
    float SideY[2] = {1.f, -1.f};   // which way each side's bones lie (the import may mirror)

    FRandomStream Rand;
    EState State = EState::Rest;
    bool bFlying = false;
    FVector Nest = FVector::ZeroVector, Axis = FVector::ZeroVector;
    float NestRadius = 330.f, HomeYaw = 0.f, Yaw = 0.f;
    float OrbitR = 2500.f, OrbitSpeed = 900.f, OrbitA = 0.f;
    float Clock = 0.f, StateClock = 0.f, Near = 999999.f, AwayClock = 0.f;
    // pose weights (eased)
    float Lie = 1.f, Mantle = 0.f, Lunge = 0.f, GroomW = 0.f, ShiftW = 0.f, Track = 0.f, FlapPhase = 0.f, FlapW = 0.f, Bank = 0.f;
    float GroomSide = 1.f, NextGroom = 0.f, NextShift = 0.f, NextCry = 0.f, NextLook = 0.f, ShiftClock = 9.f, GroomClock = 9.f;
    FVector LookAt = FVector::ZeroVector, LookGoal = FVector::ZeroVector;   // component space
    bool bStruck = false;
    float ScreechCooldown = 0.f;
    int32 Warnings = 0, Strikes = 0, Hits = 0, Grooms = 0, Cries = 0;
};
