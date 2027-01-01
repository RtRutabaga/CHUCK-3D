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
 * Two of the collided lands mending, the castle and the frost (Claude, 2026-12-27: nine of them, each with Chuck before it; the user,
 * 2027-01-01: "only have part of a couple of the current land masses reassembling", no bell, and no Chuck in front of each). A bar of the
 * song apiece in the middle of the way home (HomeVortex.h has its clock): the last pieces of the ground and of what stood on it fly in and
 * lock, the break shuts in a ring of light, and its life comes back (banners drop, ice grows).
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
    bool Lens(float T, FVector& At, FVector& To, float& Focal, float& Stop, float& Roll, float& Focus) const;
    static bool IsOn(float T);
    /** The times a shot begins, for the cuts. */
    static void Cuts(TArray<float>& Out);

    static constexpr int32 Worlds = 2;
    static float GetStart();
    static float GetEnd();
    int32 GetPieces() const { return Pieces; }
    int32 GetMended() const { return Mended; }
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
    TArray<FVector> Lv, Ln; TArray<FVector2D> Lu; TArray<FColor> Lc;
    int32 Sprites = 0, Pieces = 0, Mended = 0, Missing = 0; double Began = 0., Worst = 0.; float SoundAt = -1.f; bool bQueued = false;

    void Enqueue();
    bool Emit(double Budget);
    void Show(int32 W, bool bShown);
    void Pose(int32 I, float T, float All);
    void Sprite(const FVector& P, float R, const FLinearColor& C, float A, const FVector& X, const FVector& Y);
    void Sounds(float A, float B);
};
