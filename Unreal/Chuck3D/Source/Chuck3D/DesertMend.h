#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Async/Future.h"
#include "DesertMend.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UDirectionalLightComponent;
struct FStreamableHandle;
struct FMendPlan;

/**
 * The worlds mending (Claude, 2026-12-27; the user: the return to Waterdeep "should be longer taking up more of the song, and it should
 * show more of the worlds repairing themselves, make it look very cinematic and cool"). The long middle of the way home, between the
 * flight and the docks (DesertBlast.h owns the clock, the lens and him; this owns the worlds).
 *
 * Nine islands hang broken in the starry Astral. One after another, in the 2D scene's order, each is seen to come together: the pieces of
 * its ground and of one thing that stands for it fly in and lock, their broken faces glowing with the Astral's oil; the last break shuts
 * in a ring of light; and then its life comes back to it (windows light, leaves grow, water falls, lava rises, sails fill, banners drop).
 * At the end all nine hang whole before him and leave, each for where it came from.
 *
 * Built ahead of time while the last fight goes on: the shapes on another thread, then a few pieces a frame. Everything is a function of
 * the clock, so a slow frame changes nothing.
 */
UCLASS()
class CHUCK3D_API ADesertMend : public AActor
{
    GENERATED_BODY()
public:
    ADesertMend();
    virtual void Tick(float DeltaSeconds) override;
    /** The world's one; made, and begun on, at the first call. */
    static ADesertMend* Ready(AActor* Setting);
    /** Whatever is not made yet is made now. */
    void Finish();
    /** The worlds as they are T seconds into the blast scene. */
    void Stage(float T, float Before, const FVector& Eye);
    /** The lens at T; false when the shot is not one of its own. Focus: how far off it is sharp. */
    bool Lens(float T, const FVector& Him, FVector& At, FVector& To, float& Focal, float& Stop, float& Roll, float& Focus) const;
    /** Where he drifts at T (his actor's place). */
    void Him(float T, FVector& At, FRotator& Turn) const;
    /** The times a shot begins, for the cuts. */
    static void Cuts(TArray<float>& Out);

    static constexpr int32 Worlds = 9;
    static constexpr float Start = 14.2f;     // the nine of them, broken
    static constexpr float First = 19.f;      // the first comes together
    static constexpr float Whole = 67.4f;     // all nine, whole; then they leave
    static constexpr float Last = 75.f;       // him, and the light of home
    static constexpr float HomeCut = 2.1f;     // then over his shoulder, into it
    static float CutAt(int32 I);              // when the I-th in order has the picture (I = Worlds: Whole)
    int32 GetPieces() const { return Pieces; }
    int32 GetLocked() const { return Locked; }
    int32 GetMended() const { return Mended; }
    int32 GetGone() const { return Gone; }
    int32 GetMissing() const { return Missing; }
    int32 GetLeft() const { return Queue.Num() - Next; }
    FVector GetCentre() const;
protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    struct FWorldNow { USceneComponent* Root = nullptr; TArray<USceneComponent*> Chunks, Lives; TArray<UPointLightComponent*> Lamps; TArray<UMaterialInstanceDynamic*> Mats; UProceduralMeshComponent* Veil = nullptr; int32 Shown = -1; bool bSettled = false; };
    TSharedPtr<FMendPlan> Plan;
    TFuture<TSharedPtr<FMendPlan>> Making;
    TSharedPtr<FStreamableHandle> Loading;
    TArray<TFunction<void()>> Queue; int32 Next = 0;
    TArray<FWorldNow> Now;
    UPROPERTY() TArray<TObjectPtr<UObject>> Kept;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Light;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> Lock;
    UPROPERTY() TObjectPtr<USoundBase> Join;
    UPROPERTY() TObjectPtr<USoundBase> Chime;
    TArray<FVector> Lv, Ln; TArray<FVector2D> Lu; TArray<FColor> Lc;
    int32 Sprites = 0, Pieces = 0, Locked = 0, Mended = 0, Gone = 0, Missing = 0; double Began = 0., Worst = 0.; float SoundAt = -1.f; bool bQueued = false;

    void Enqueue();
    bool Emit(double Budget);
    void Show(int32 W, bool bShown);
    void Pose(int32 I, float T, float All);
    void Sprite(const FVector& P, float R, const FLinearColor& C, float A, const FVector& X, const FVector& Y);
    void Sounds(float A, float B);
};
