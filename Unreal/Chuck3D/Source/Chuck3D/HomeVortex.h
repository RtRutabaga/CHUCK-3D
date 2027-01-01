#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GlowQuads.h"
#include "HomeVortex.generated.h"

class AChuckCharacter;
class AHomeFilm;
class UDirectionalLightComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;

/**
 * The way home's clock (seconds into the blast scene), cut to the user's arrival track: it starts under the blast, its bars are 1.955 s and
 * its great hits fall on Bar(0), 8, 12, 16, 20, 24 and, as the docks open, 31.
 */
namespace HomeTime
{
    constexpr float Face = 1.9f;      // the blast: low behind him, then his face,
    constexpr float Wide = 3.5f;      // then the whole of it from far off
    constexpr float Blast = 5.4f;     // (the song's start)
    constexpr float White = 6.1f;
    constexpr float Flight = 6.5f;    // it opens in the vortex
    constexpr float Hit = Blast + 17.84f;
    constexpr float BarLen = 1.955f;
    constexpr float Bar(int32 N) { return Hit + BarLen * N; }
    constexpr float Home = Bar(27);   // the last rent, and the harbour in it
    constexpr float Out = Bar(29) + .6f;    // white
    constexpr float Leave = Out + 1.3f;
}

/**
 * The vortex he is carried home in (Claude, 2027-01-01; the user: "close ups of astral effects swirling around Chuck/Chuck flying through
 * this reality warping vortex as the astral issue is being resolved and he's being returned to where he came from, this part should look
 * really visually stunning"). He hangs at the centre and it all runs past him along -X: a wall of torn light, two veils inside it, ribbons
 * that wind round him, splinters of glass with the worlds in them, sparks drawn off him, lightning; and the picture itself is drawn round
 * (M_HomeWarp). Violent at first, each of the song's hits changing it; then gold, slow and still. Owns its shots and how he hangs in them.
 * Materials: Tools/create_home_assets.py.
 */
UCLASS()
class CHUCK3D_API AHomeVortex : public AActor
{
    GENERATED_BODY()
public:
    AHomeVortex();
    static AHomeVortex* Make(UWorld* World, const FVector& At, AActor* Setting);
    struct FLens { FVector At, To; float Focal = 24.f, Stop = 8.f, Roll = 0.f, Focus = 0.f, Twist = 0.f, Zoom = 0.f, Chroma = 0.f, Ripple = 0.f, Gain = 1.f; };
    /** Everything round him at T; Eye: the lens. */
    void Stage(float T, float Dt, const FVector& Eye, AHomeFilm* Films);
    /** Him at T: his actor's place and turn, and whether he flails (else he floats), and how fast. */
    void Him(float T, FVector& At, FRotator& Turn, bool& bFlail, float& Pace) const;
    /** The shot at T. Body, Head, Hand: where they are. */
    FLens Lens(float T, const FVector& Body, const FVector& Head, const FVector& Hand) const;
    /** The picture's own warp: set on the lens' post process, centred on him. */
    UMaterialInstanceDynamic* GetWarp() const { return Warp; }
    void SetWarp(const FLens& L, const FVector2D& Centre, float Aspect);
    static void Cuts(TArray<float>& Out);
    void Show(bool bShown);
    int32 GetMissing() const { return Missing; }
private:
    struct FShard { USceneComponent* C = nullptr; FVector P; float R = 100.f, Pace = 1.f; FRotator Spin; };
    struct FRibbon { float R = 90.f, Turns = 2.f, Rate = 1.f, Ph = 0.f, Half = 500.f, Width = 20.f, Lean = 0.f; };
    TArray<FShard> Shards; TArray<FRibbon> Ribbons; FRandomStream Rand; float Phase = 0.f; int32 Missing = 0; bool bShown = true; FGlowQuads Light;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Throat;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Veils;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Silk;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Window;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ThroatMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> VeilMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SilkMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WindowMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Warp;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TArray<TObjectPtr<UObject>> Kept;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    TArray<FVector> Sv, Sn; TArray<FVector2D> Su; TArray<FColor> Sc;

    UMaterialInstanceDynamic* Mat(const TCHAR* Name);
    void Lane(FShard& S);
    void Silks(float T, const FVector& Body, const FVector& Eye, float Close);
    void Sparks(float T, const FVector& Body, const FVector& Eye, float Speed, float Calm, float Bolt);
};
