// The orcs' siege on the heroes in the desert's last fight, and what the red dragon does to it (Claude, 2026-12-25; docs/regions/
// COLLIDED-DESERT.md#the-final-trio-encounter; the 2D game's src/systems/orc_siege.py and red_dragon.py). On the encounter's clock:
// archers file in along the two rims and shoot at the three; after the midpoint a catapult is pushed in and lobs rocks that come down
// short of them and roll the rest of the way; then the dragon's first line of fire burns it, and after that the lines are his to get out of.
// Nothing here is aimed at Chuck but the dragon, and nothing here can be stopped by him.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SkeletonAnim.h"
#include "DesertSiege.generated.h"

class ADesertRedDragon;
class ADesertTrio;
class ATempleSanctumBattle;
class AChuckCharacter;
class UAnimSequence;
class UPointLightComponent;
class UProceduralMeshComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class USoundBase;
struct FMapSurf;

UCLASS()
class ADesertSiege : public AActor
{
    GENERATED_BODY()
public:
    ADesertSiege();
    virtual void Tick(float Dt) override;
    static ADesertSiege* Spawn(class ADesertSetting* Setting, ADesertTrio* Trio);
    static constexpr float ArchersAt = 5.f, CatapultAt = 45.f, DragonAt = 83.f;   // (2D: 5 s in; 3 s after the midpoint; on "found it")
    static constexpr float GlowSeconds = 1.f, BurnSeconds = 1.9f, EmberSeconds = .8f, LaneHalf = 130.f;
    bool IsBuilt() const { return bBuilt && Missing == 0; }
    int32 GetMissing() const { return Missing; }
    ADesertRedDragon* GetDragon() const { return Dragon; }
    /** Ground alight (or about to be, bGlow) at a point, desert-local. */
    bool IsAlight(const FVector2D& P, float Margin, bool bGlow = false) const;
    // Tests.
    int32 GetPosted() const { return Posted; }
    int32 GetShots() const { return Shots; }
    int32 GetRocks() const { return RocksThrown; }
    int32 GetRolled() const { return RocksRolled; }
    int32 GetBalls() const { return BallsSpat; }
    int32 GetBurned() const { return Burned; }        // orcs its fire has taken
    int32 GetFireHits() const { return FireHits; }    // him in a burning line
    int32 GetBallHits() const { return BallHits; }
    int32 GetRockHits() const { return RockHits; }
    int32 GetArrowHits() const { return ArrowHits; }
    bool IsWreck() const { return bWreck; }
    bool GetNearestBall(const FVector2D& P, FVector2D& At, FVector2D& Vel) const;
private:
    enum class EMan : uint8 { Out, March, Post, Down, Gone };
    struct FMan
    {
        FVector2D From, To; float Delay = 0.f, Next = 0.f, Offset = 0.f, Yaw = 0.f, DownTime = 0.f, Fall = 0.f; FVector At = FVector::ZeroVector; EMan State = EMan::Out; int32 Mark = 0; bool bArcher = true; FSkeletonAnimator Anim; float Drawn = 0.f, Flash = 0.f;
    };
    struct FShot { FVector At, Vel; float Age = 0.f, Life = 0.f; bool bStuck = false; };
    struct FRock { FVector At, Vel, From, Land; FVector2D Dir; float Age = 0.f, Left = 0.f, Puff = 0.f; int32 State = 0; FQuat Turn = FQuat::Identity; bool bHit = false; };   // (0 none, 1 in the air, 2 rolling, 3 falling)
    struct FPatch { FVector2D At; float Laid = -1.f; int32 Slot[2] = {-1, -1}; bool bBurnt = false; };
    struct FBall { FVector2D At, Vel; float Age = 0.f; int32 Slot = -1; bool bOn = false, bHit = false; };
    template<class T> T* Load(const TCHAR* Path);
    void Build();
    void Reset();
    void BuildCatapult(bool bBurnt);
    void Pose(FMan& M, USkeletalMeshComponent* Mesh, float Dt, float Moved);
    void DrawBow(int32 I, const FVector& Grip, const FVector& Aim, const FVector& Nock, bool bArrow);
    void TickMen(float Dt, float Clock, AChuckCharacter* Chuck);
    void TickCatapult(float Dt, float Clock, AChuckCharacter* Chuck);
    void TickShots(float Dt, AChuckCharacter* Chuck);
    void TickRocks(float Dt, AChuckCharacter* Chuck);
    void TickDragon(float Dt, float Clock, AChuckCharacter* Chuck);
    void TickLane(float Dt, AChuckCharacter* Chuck);
    void TickBalls(float Dt, AChuckCharacter* Chuck);
    void Loose(FMan& M, const FVector& From);
    void ThrowRock(int32 K);
    void SpitFan(int32 N, const FVector2D& Him);
    void DrawLane();
    void Down(FMan& M);
    void Play(USoundBase* S, const FVector& Local, float Volume, float Pitch);
    int32 TakeFlame(); void FreeFlame(int32& Slot); void SetFlame(int32 Slot, const FVector& Local);
    FVector CatToLocal(const FVector& P) const;

    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Bodies;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Bows;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Nocked;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ShotMeshes;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> RockMeshes;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> RockShades;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> BallMeshes;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> FireLights;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Wheels;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Frame;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Arm;
    UPROPERTY() TArray<TObjectPtr<class UBoxComponent>> CatSolid;   // (2026-12-27) what of it can be walked into and climbed: its bed, posts, braces, wheels, bars; the last the arm's
    void SolidCatapult(AChuckCharacter* Chuck); bool bCatSolid = false;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> LaneMesh;
    UPROPERTY() TMap<FName, TObjectPtr<UObject>> Assets;
    UPROPERTY() TObjectPtr<ADesertRedDragon> Dragon;
    UPROPERTY() TObjectPtr<class USoundAttenuation> Far;
    TWeakObjectPtr<ADesertTrio> Trio;
    TArray<FMan> Men; TArray<FShot> Flying; TArray<FRock> Rocks; TArray<FPatch> Patches; TArray<FBall> Balls;
    TArray<int32> FlameIds, FreeFlames; int32 WreckFlames[3] = {-1, -1, -1};
    FVector CatAt = FVector::ZeroVector; float CatYaw = 0.f, ArmAngle = 0.f, NextRock = 0.f, CatRoll = 0.f, WreckTime = 0.f, NextCreak = 0.f; bool bCatOut = false, bWreck = false, bRockLoaded = true;
    float LaneFrom = 0.f, NextVolley = 0.f, JetSound = 0.f, Age = 0.f, BodyBearing = 0.f; int32 LaneOf = 0, Volleys = 0, VolleyOf = 0; FVector2D LaneO = FVector2D::ZeroVector, LaneD = FVector2D(1.f, 0.f);
    int32 Missing = 0, Posted = 0, Shots = 0, RocksThrown = 0, RocksRolled = 0, BallsSpat = 0, Burned = 0, FireHits = 0, BallHits = 0, RockHits = 0, ArrowHits = 0;
    bool bBuilt = false, bUsed = false; FRandomStream Rand;
};
