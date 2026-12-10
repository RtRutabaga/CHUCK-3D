#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CityAwnings.generated.h"

class UProceduralMeshComponent;
class UMaterialInterface;
class USoundBase;

/**
 * The night city's stretched cloth: shop awnings, market canopies and the awnings of the bounce chains (Claude, 2026-12-09;
 * docs/regions/CITY.md "One new move: the awning bounce", building order 7).
 *
 * Each is a stretched sloped sheet (a parallelogram: A0 + U*u + V*v, u along the wall, v out from it). It has no collision:
 * falling onto it from above (crossing its plane downward inside it) throws him back up (AChuckCharacter::AwningBounce,
 * higher than he fell from, more with jump held, up to a cap). From below or from the side he passes under or beside it.
 * The cloth sags where he lands and springs back, wobbling (its grid is moved each frame while it lives).
 */
UCLASS()
class CHUCK3D_API ACityAwnings : public AActor
{
    GENERATED_BODY()
public:
    ACityAwnings();
    virtual void Tick(float DeltaSeconds) override;
    enum EKind : uint8 { Shop, Stall, Chain };
    struct FAwning
    {
        FVector A0 = FVector::ZeroVector, U = FVector::ZeroVector, V = FVector::ZeroVector;   // local (the city's frame)
        FColor Col = FColor::White;
        EKind Kind = Shop; int32 Step = -1;   // (a chain's awnings in order up, from 0)
        UProceduralMeshComponent* Mesh = nullptr;
        float HitAt = -100.f, HitU = .5f, HitV = .5f, Amp = 0.f;
        int32 Bounces = 0;
        bool bLive = false, bSagLogged = false;
        FVector At(float Uu, float Vv) const { return A0 + U * Uu + V * Vv; }
    };
    /** A sheet from its wall edge (A0..A1, the high edge) out to its front edge (B0..B1). */
    int32 Add(const FVector& A0, const FVector& A1, const FVector& B0, const FVector& B1, const FColor& Col, EKind Kind, int32 Step = -1);
    void SetMaterial(UMaterialInterface* M) { Material = M; }
    const TArray<FAwning>& GetAwnings() const { return Awnings; }
    int32 GetBounces() const { return Bounces; }
    int32 GetLastBounced() const { return LastBounced; }
    float GetMaxSag() const { return MaxSag; }
    int32 GetTriangles() const { return Triangles; }
    /** The surface height (local) under a local point inside the sheet, or false when it isn't over it. */
    bool SurfaceAt(int32 Index, const FVector& Local, float Margin, float& OutZ, float& OutU, float& OutV) const;

private:
    void Shape(FAwning& A, float Now) const;
    float Sag(const FAwning& A, float Uu, float Vv, float Now) const;
    TArray<FAwning> Awnings;
    UPROPERTY() TArray<UProceduralMeshComponent*> Meshes;
    UPROPERTY() UMaterialInterface* Material = nullptr;
    UPROPERTY() TArray<USoundBase*> Thumps;
    double PrevFeet = 1e9;
    FVector PrevLocal = FVector(1e9f);
    int32 Bounces = 0, Triangles = 0, LastBounced = -1;
    float MaxSag = 0.f;
    static constexpr int32 NU = 16;
    static constexpr int32 NV = 6;
};
