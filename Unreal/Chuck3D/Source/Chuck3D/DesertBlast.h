#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HomeVortex.h"
#include "DesertBlast.generated.h"

class AChuckCharacter;
class ACameraActor;
class ADesertTrio;
class UAudioComponent;
class UProceduralMeshComponent;
class ADesertMend;
class AHomeFilm;

/**
 * The blast and the flight home (Claude, 2026-12-25; docs/regions/COLLIDED-DESERT.md "Ending"; the 2D game's PHASE-13.md sections 13-14
 * and return_to_waterdeep_cutscene_scene.py). No control; Esc skips to the docks. Nobody speaks.
 *
 *  1. Wherever he stands when the last line has been said, he is lifted off the floor toward the rift while the plates part around him;
 *     his face, the light behind it; from far off, the whole of the collided ground coming apart; the blast, white.
 *  2. The way home (2027-01-01, the user's second pass; HomeVortex.h has the clock, cut to the song's bars): the reality-warping vortex
 *     round him, close; between, the real worlds he has been through mending, filmed (HomeFilm.h, WorldHeal.h), he is not in them; a bar
 *     each of two of the collided lands (DesertMend.h); as each world mends, its pieces stop coming by. Then it lets go of him, gold and
 *     slow, and the harbour opens ahead. White again.
 *  3. Under the white the docks are loaded afresh (a clean morning, nothing hidden or left over), and it opens on him at the pier's end, where the title found him: he
 *     looks round, takes a drag, and is playable. What comes after is phase 14.
 *
 * The pieces are the last fight's own plates and crags (DesertTrio.h). Music: the user's arrival track, as in the 2D scene, across the load.
 */
UCLASS()
class CHUCK3D_API ADesertBlast : public AActor
{
    GENERATED_BODY()
public:
    ADesertBlast();
    virtual void Tick(float DeltaSeconds) override;
    static ADesertBlast* StartBlast(AChuckCharacter* Chuck, ADesertTrio* Trio);
    /** In the docks loaded for it (level option ChuckStart=DocksReturn). */
    static ADesertBlast* StartReturn(AChuckCharacter* Chuck);
    /** White, and the docks from fresh. */
    static void GoHome(UWorld* World, AChuckCharacter* Chuck, UAudioComponent* Song, bool bSkipped);
    /** The level option this world was started with is his return. */
    static bool IsReturn(const UWorld* World);
    void Skip();
    float GetClock() const { return Clock; }

    // (the blast's and the way home's beats: HomeTime, HomeVortex.h)
    // The return's.
    static constexpr float Open = 1.0f;
    static constexpr float OpenBy = 3.0f;
    static constexpr float Near = 5.8f;
    static constexpr float Drag = 10.6f;
    static constexpr float End = 14.6f;
protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    struct FPiece { USceneComponent* C = nullptr; int32 World = 0; float R = 300.f, X = 0.f, Y = 0.f, Z = 0.f, Pace = 1.f, Size = 1.f; FRotator Spin = FRotator::ZeroRotator; bool bLarge = false, bGone = false, bShown = true; };
    TWeakObjectPtr<AChuckCharacter> Chuck;
    TWeakObjectPtr<ADesertTrio> Trio;
    TWeakObjectPtr<ADesertMend> Mend;
    TWeakObjectPtr<AHomeVortex> Vortex;
    TWeakObjectPtr<AHomeFilm> Films;
    UPROPERTY() TObjectPtr<ACameraActor> Camera;
    UPROPERTY() TObjectPtr<UAudioComponent> Song;
    UPROPERTY() TObjectPtr<UAudioComponent> Air;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sky;
    TArray<FPiece> Pieces;
    FRandomStream Rand;
    bool bFading = false;
    bool bReturn = false, bSkipping = false, bDone = false, bHome = false, bOwnsSong = true;
    float Clock = 0.f, SkipAt = 0.f, SkipWhite = 0.f, Yaw0 = 0.f, AirAt = -1.f;
    int32 Exhaled = 0, Streamed = 0, Frames = 0, NextShot = 0, Slow = 0; float WorstFrame = 0.f;
    FVector From = FVector::ZeroVector, East = FVector::ForwardVector, LowLens = FVector::ZeroVector, Feet = FVector::ZeroVector;
    double Began = 0.; TArray<float> CutAt;

    void Events(float A, float B);
    void BuildFlight();
    void Lane(FPiece& P);
    void TickPieces(float Dt, float T, bool bShown);
    void Warp(const AHomeVortex::FLens* L);
    void PoseBlast(float Dt);
    void PoseReturn(float Dt);
    void Lens(float Dt);
    void Aim(const FVector& At, const FVector& To, float FocalMM, float FStop, float Roll = 0.f, float Focus = 0.f);
    float WhiteNow() const;
    FVector Him() const;
    FVector Bone(const TCHAR* Name) const;
    bool IsCut(float T) const;
    void FinishReturn();
    static void ShowWhite(float Opacity);
};
