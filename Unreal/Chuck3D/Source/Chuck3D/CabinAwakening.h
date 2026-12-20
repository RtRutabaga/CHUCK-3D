#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"
#include "CabinAwakening.generated.h"

class ACabinSetting;
struct FMapSurf;
/** The user's two star projectors (the white sphere, the black dome), into the room's surfaces (CabinRoom.cpp). */
void CabinProjectors(FMapSurf& S);
class ADockNPC;
class UBoxComponent;
class UAudioComponent;
class UPointLightComponent;
class UPostProcessComponent;
class UMaterialInstanceDynamic;
class UMaterialParameterCollection;

/**
 * The cabin's activation (Claude, 2026-12-15; docs/regions/CABIN.md "The activation"). The user: "for the activation first the music
 * for activation starts, the doors become astral sea fall hazards, the lights dim and the light show comes on, this is from these
 * two light projectors, then do whatever you can to make this a very cool trippy reality bending things with the environment shifting
 * and moving and requiring player to jump and parkour around bits of surface through a lot of astral sea and overall give it a dr
 * strange live action feel ... after this plays out following the song, reality restores itself in the cabin but the light show stays
 * on and the portal is open over the table map, the player can then climb up the counter and walk through the portal when they're
 * ready or they can spend more time around the cabin".
 *
 * Armed once he has heard all four Entities; it begins the next time he comes in through the front door (the 2D game's rule).
 * The room is cut into pieces a cell at a time on a worker thread while it is armed. Song time (Cabin_Awakened, 187.6 s) drives it.
 * (2026-12-16, the user: "a slower build, immediately the doors become astral then the entities start head nodding to the song then
 * slowly one by one each wall starts doing the dr strange effect then the full blown sequence"; the Entities seen until then, talking
 * and seeing things after some nodding; the most intense part only a show, he cannot die in it; nodding again once it is whole.)
 *  0      the track starts, both doorways open onto the Astral (a fall); the lamps go down, the two projectors light the room;
 *  7-14   the Entities start nodding to it (CabinEntities.cpp);
 *  22-49  one by one the walls slide, rise, twist and fold in pieces (left, right, front, rear), then the ceiling turns;
 *         the Entities talk among themselves, see visions, hold their heads;
 *  56     the full drop: the cabin comes apart. Its floor becomes a turning ring of tiles over the Astral sea; walls, roof and
 *         furniture peel away and orbit; the Entities gone; the picture folds at its edges (M_CabinMirror);
 *  70-117 a gap runs round the ring, tiles dropping into the Astral and rising behind it: he keeps ahead of it, jumping;
 *  118-130 the track stutters: everything stops and shudders on its hits, he is light (low gravity) over wider gaps;
 *  131-174 the build, only a show: his tile is held out of the gap and a fall puts him back on it; faster orbits drawing in;
 *  175-186 every piece flies home, carrying him and the Entities; the real room again, the lamps low, the show on, the portal
 *         open over the map, the Entities nodding to the cabin's track.
 */
UCLASS()
class CHUCK3D_API ACabinAwakening : public AActor
{
    GENERATED_BODY()
public:
    ACabinAwakening();
    static ACabinAwakening* Get(const UWorld* World);
    static ACabinAwakening* Active();   // the one running, if any (CabinRespawn has no world)
    static ACabinAwakening* Spawn(ACabinSetting* Cabin);
    void FadeSong(float Seconds);   // (2026-12-17) through the portal: the desert's arrival track takes over
    /** (2026-12-19) After the awakening its own track (looping) is the cabin's music: back in if it had stopped. */
    void ResumeSong();
    bool IsSongPlaying() const;
    virtual void Tick(float DeltaSeconds) override;

    enum class EState : uint8 { Idle, Armed, Running, Done };
    EState GetState() const { return State; }
    float GetSongTime() const { return Song; }
    /** After the cabin is whole: where the looping awakened track is (seconds), or -1. */
    float GetAfterSongTime() const { return AfterSong; }
    static constexpr float SongLength = 187.6f;
    bool IsDreaming() const { return State == EState::Running && Song >= DropAt && !bHome; }
    int32 GetShards() const { return Shards.Num(); }
    int32 GetTiles() const { return Course.Num(); }
    int32 GetFalls() const { return Falls; }
    int32 GetSaves() const { return Saves; }            // falls caught in the build (no death)
    int32 GetWallsMoving() const;                        // walls (and the ceiling) in motion now
    bool IsShowOnly() const { return State == EState::Running && Song >= ImmortalFrom && Song < WholeAt; }   // (through the flight home too: his tile may be in the stopped gap)
    bool IsPortalOpen() const { return PortalOpen > .99f; }
    int32 GetPortalCrossings() const { return Crossings; }
    /** Where he comes back after a fall while it runs (CabinRespawn): a tile ahead of the gap, or the middle of the room. */
    bool SafeSpot(FVector& World) const;
    /** Starts it now, the song from At s (the test, -ChuckCabinAwakenAt=). */
    void Begin(float At = 0.f);
    /** Tests: the song moved on to T s (the music with it); the ring's tile under a point (-1 none); a tile's top in the world. */
    void SkipTo(float T);
    int32 TileAt(const FVector& World) const { return TileUnder(World); }
    FVector TileWorld(int32 K) const;
    bool IsCutReady() const { return Course.Num() > 0; }
    /** The portal's middle and its facing (the cabin's local cm; the test). */
    static FVector PortalLocal();

    static constexpr float DropAt = 56.f;
    static constexpr float GapAt = 70.f;
    static constexpr float ImmortalFrom = 131.f;
    static constexpr float HomeAt = 175.f;
    static constexpr float WholeAt = 186.2f;

private:
    struct FShard
    {
        UProceduralMeshComponent* Mesh = nullptr; UBoxComponent* Step = nullptr;
        FVector Home = FVector::ZeroVector; int32 Layer = 0, Tile = -1;
        float Radius = 0, Height = 0, Phase = 0, Dir = 1, Spin = 0, Delay = 0, Back = 0; FVector Axis = FVector::UpVector;
        int32 Wall = -1; float Along = 0; uint64 ShellSecs = 0;   // (2026-12-16) which wall it is part of (4 the ceiling), how far along it; its sections of the house's shell
    };
    struct FBucket { TArray<FVector> V, N; TArray<FVector2D> UV; TArray<FColor> C; TArray<FProcMeshTangent> Tan; TArray<int32> T; };
    struct FCut { TMap<int32, TMap<int32, FBucket>> Cells; TMap<int32, float> Floor; };
    void Arm();
    void CutRoom();
    void MakeShards();
    void Break();
    void Whole();
    void Doors(bool bAstral);
    void BuildExtras();
    void TickDream(float Dt);
    FTransform TilePose(int32 K) const;
    FTransform ShardPose(const FShard& S) const;
    FTransform WallPose(const FShard& S) const;   // where it is while its wall moves (its home when it does not)
    void Swap();     // the house's shell hidden, its pieces shown in its place (the walls move)
    void Unswap();
    int32 CellKey(int32 X, int32 Y, int32 Z) const { return (Z * 64 + Y) * 64 + X; }
    int32 TileUnder(const FVector& World) const;

    TWeakObjectPtr<ACabinSetting> Cabin;
    EState State = EState::Idle;
    float Song = 0.f, RingSpin = 0.f, Orbit = 0.f, Wave = 0.f, PortalOpen = 0.f, WaveStart = -1.f, AfterSong = -1.f;
    bool bBroken = false, bHome = false, bCutting = false, bCutReady = false, bGravity = false;
    int32 Falls = 0, Crossings = 0, NextMake = 0, LockTile = -1, Saves = 0;
    bool bSwapped = false, bFrontClear = false;
    UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Swapped;
    float PrevPortalSide = 0.f;
    TSharedPtr<FCut, ESPMode::ThreadSafe> Cut;
    TArray<UMaterialInterface*> CutMaterials;
    TArray<int32> MakeOrder;
    TArray<FShard> Shards;
    TArray<int32> Course;          // shard indices round the ring, in order
    TArray<float> CourseAngle;
    struct FRider { TWeakObjectPtr<ADockNPC> Npc; int32 Shard = -1; FTransform Local, Original; };
    TArray<FRider> Riders;          // an Entity, its seat's piece, where on it, where it sat
    TArray<TEnumAsByte<ECollisionEnabled::Type>> HiddenCollision;
    TArray<bool> HiddenShown;   // which of them were drawn (the invisible blockers stay invisible when the house comes back)
    TArray<float> LampBase;
    FVector2D GrowMin, GrowMax; int32 NX = 0, NY = 0;
    bool bOutFrontDoor = false;   // on the porch before the front doorway (the arming crossing)
    UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Hidden;
    UPROPERTY() TObjectPtr<UAudioComponent> Music;
    UPROPERTY() TObjectPtr<UPostProcessComponent> Fold;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FoldMat;
    UPROPERTY() TObjectPtr<UMaterialParameterCollection> ShowMpc;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sea;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> DoorVeils;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Portal;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PortalMat;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> ShowLights;
    UPROPERTY() TObjectPtr<UPointLightComponent> PortalLight;
};
