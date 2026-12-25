// The blue dragon of the desert's E6, the frozen world (Claude, 2026-12-24; docs/regions/COLLIDED-DESERT.md; the 2D game's
// src/entities/blue_dragon.py). Weather with a temper: it sits on the rise at the pool's head, cannot be hurt, does not chase. Its
// lightning takes one straight lane down the pool: the lane shows in the ice for the whole wind-up, exactly the ground the bolt will
// run over, and stops at a ridge of upheaved ice, so behind one he is safe. Sculpted by Tools/build_blue_dragon.py.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DesertDragon.generated.h"

class AChuckCharacter;
class UPoseableMeshComponent;
class UPointLightComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class USoundBase;

UCLASS()
class ADesertDragon : public AActor
{
    GENERATED_BODY()
public:
    ADesertDragon();
    virtual void Tick(float Dt) override;
    enum class EState : uint8 { Watch, WindUp, Breath, Spent };
    static constexpr float WindUpSeconds = 1.5f, BreathSeconds = .75f, SpentSeconds = 2.3f;   // (2D: 1.15, .75, 2.3; the ice under him is slippery)
    static constexpr float LaneFrom = 1000.f, LaneTo = 5250.f, LaneHalf = 130.f;                // cm from the dragon along the lane, and to each side
    static bool bCalm;                                                                          // tests: it only watches
    bool IsReady() const { return Bones.Num() > 30 && Missing == 0; }
    EState GetState() const { return State; }
    float GetStateTime() const { return StateTime; }
    int32 GetBreaths() const { return Breaths; }
    int32 GetHits() const { return Hits; }
    int32 GetSheltered() const { return Sheltered; }
    float GetHeadDrop() const { return HeadDrop; }        // how far its mouth came down in a breath (cm)
    FVector2D GetLaneDir() const { return LaneDir; }      // desert-local, unit
    /** Whether the lane as it lies now takes a point (desert-local), and whether ice stands between. */
    bool InLane(const FVector& Local) const;
    bool IsSheltered(const FVector& Local) const;
    FVector GetMouth() const;                              // world
protected:   // (the red one, DesertRedDragon.h, is the same body)
    struct FBone { FName Name; int32 Parent = INDEX_NONE, Seg = 0; uint8 Kind = 0; float Side = 0.f; FVector RefPos, RefScale; FQuat RefRot; };
    void ReadRig();
    void Pose(float Dt, const AChuckCharacter* Chuck);
    void SetState(EState To);
    bool CanSee(const AChuckCharacter* Chuck) const;
    void Aim(const FVector& Local);
    void BuildLane();
    void BuildBolts(float Front);
    void Play(const TArray<TObjectPtr<USoundBase>>& Set, const FVector& At, float Volume, float Pitch = 1.f);
    UPROPERTY() TObjectPtr<UPoseableMeshComponent> Body;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Bolts;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Lane;
    UPROPERTY() TObjectPtr<UPointLightComponent> MouthLight;
    UPROPERTY() TObjectPtr<UPointLightComponent> LaneLight;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BoltMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HaloMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LaneMat;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> Growls;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> Roars;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> Charges;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> Strikes;
    UPROPERTY() TObjectPtr<class USoundAttenuation> Far;
    TArray<FBone> Bones; TArray<FQuat> Delta; TArray<FVector> Pos;
    int32 Head = INDEX_NONE, Missing = 0, Breaths = 0, Hits = 0, Sheltered = 0;
    EState State = EState::Watch;
    float StateTime = 0.f, Clock = 0.f, NextGrowl = 6.f, NextBolt = 0.f, NoticeLeft = 1.8f, HeadDrop = 0.f, HeadRest = 0.f;
    float NeckYaw = 0.f, HeadYaw = 0.f, HeadPitch = 0.f, Rear = 0.f, Lunge = 0.f, Jaw = 0.f, Flare = 0.f;
    bool bSeen = false, bHitThis = false, bShelterThis = false;
    FVector2D LaneDir = FVector2D(-1.f, 0.f);
    TArray<float> Stops;                                   // where each strand of the lane ends (cm along)
    FRandomStream Rand;
};
