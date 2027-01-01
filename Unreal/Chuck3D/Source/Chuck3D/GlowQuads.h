#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

/** Motes, flashes and streaks of light: one mesh of N soft quads (M_MendGlow), set again each frame (Claude, 2027-01-01; from DesertMend.cpp).
 *  Begin(eye), any number of Dot / Streak, End. Places are the mesh's own. */
struct FGlowQuads
{
    UProceduralMeshComponent* Mesh = nullptr; int32 Used = 0, Most = 0;
    void Init(AActor* Owner, USceneComponent* Root, const FVector& At, int32 N)
    {
        Most = N; V.Init(FVector::ZeroVector, N * 4); Nn.Init(FVector::UpVector, N * 4); C.Init(FColor(0, 0, 0, 0), N * 4); TArray<int32> T;
        for (int32 K = 0; K < N; ++K) { U.Append({FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1)}); T.Append({K * 4, K * 4 + 1, K * 4 + 2, K * 4, K * 4 + 2, K * 4 + 3}); }
        Mesh = NewObject<UProceduralMeshComponent>(Owner); Mesh->SetupAttachment(Root); Mesh->SetMobility(EComponentMobility::Movable); Mesh->SetRelativeLocation(At); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false);
        Mesh->bNeverDistanceCull = true; Mesh->SetBoundsScale(100.f); Mesh->RegisterComponent(); Mesh->CreateMeshSection(0, V, T, Nn, U, C, TArray<FProcMeshTangent>(), false); Mesh->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Desert/M_MendGlow.M_MendGlow"))); Mesh->SetTranslucentSortPriority(4);
    }
    void Begin(const FVector& InEye) { Used = 0; Eye = InEye; }
    void Quad(const FVector& P, const FVector& X, const FVector& Y, const FLinearColor& K, float A)
    {
        if (Used >= Most || A <= .003f) return; const int32 I = Used++ * 4; V[I] = P - X - Y; V[I + 1] = P + X - Y; V[I + 2] = P + X + Y; V[I + 3] = P - X + Y; const FColor Q = FLinearColor(K.R, K.G, K.B, FMath::Min(A, 1.f)).QuantizeRound(); for (int32 J = 0; J < 4; ++J) C[I + J] = Q;
    }
    void Dot(const FVector& P, float R, const FLinearColor& K, float A) { const FVector D = (P - Eye).GetSafeNormal(), X = FVector::CrossProduct(FMath::Abs(D.Z) > .98 ? FVector::ForwardVector : FVector::UpVector, D).GetSafeNormal(); Quad(P, X * R, FVector::CrossProduct(D, X) * R, K, A); }
    void Streak(const FVector& A, const FVector& B, float R, const FLinearColor& K, float Al) { const FVector P = (A + B) * .5, H = (B - A) * .5, S = FVector::CrossProduct(H, P - Eye).GetSafeNormal(); Quad(P, H + H.GetSafeNormal() * R, S * R, K, Al); }
    void End() { for (int32 K = Used * 4; K < V.Num(); ++K) { V[K] = FVector::ZeroVector; C[K] = FColor(0, 0, 0, 0); } if (Mesh) Mesh->UpdateMeshSection(0, V, Nn, U, C, TArray<FProcMeshTangent>()); }
private:
    FVector Eye = FVector::ZeroVector; TArray<FVector> V, Nn; TArray<FVector2D> U; TArray<FColor> C;
};
