// The orc camp's scratchable sacks (Claude, 2026-12-16; DesertSack.h).
#include "DesertSack.h"
#include "FeyMesh.h"
#include "ProceduralMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

int32 ADesertSack::Split = 0;

namespace
{
    constexpr float SackH = 62.f;    // standing, to the tie
    constexpr float SackR = 23.f;
    UMaterialInterface* Paint() { return LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Desert/M_DesertPaint.M_DesertPaint")); }
}

ADesertSack::ADesertSack()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    HitRadius = 30.f; HitHeight = SackH; bCentred = false;
}

ADesertSack* ADesertSack::Spawn(UWorld* World, const FVector& At, float Yaw, int32 InSeed, int32 InCigarettes)
{
    if (!World) return nullptr;
    FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* S = World->SpawnActor<ADesertSack>(At, FRotator(0.f, Yaw, 0.f), P);
    if (!S) return nullptr;
    S->Seed = InSeed; S->Cigarettes = InCigarettes; S->BuildWhole();
    return S;
}

// The sack's surface: a lathe round its upright axis, bulged low, drawn in to the tie, the mouth frilled out over it; folds and a
// slump toward Lean. Pour (0 whole .. 1 emptied) lets it down: lower, wider, a split mouth in its side toward the cut.
static void SackShape(FMapSurf& S, int32 Seed, float Pour, const FVector2D& Cut)
{
    FRandomStream R(Seed * 7919 + 13);
    const float Rx = SackR * R.FRandRange(.92f, 1.1f), Ry = SackR * R.FRandRange(.85f, 1.f), Ht = SackH * R.FRandRange(.9f, 1.08f) * (1.f - .62f * Pour);
    const float Ph = R.FRandRange(0.f, 6.28f), Lean = R.FRandRange(-.12f, .12f);
    const uint8 Tone = uint8(R.FRandRange(150.f, 185.f));
    const FColor Jute(Tone, uint8(Tone * .82f), uint8(Tone * .58f), 255), Cord(96, 70, 44, 0);
    constexpr int32 NU = 18, NT = 22;
    auto P = [&](float U, float Th)
    {
        const float Base = U < .1f ? FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square(1.f - U / .1f))) : 1.f;
        const float Belly = 1.f + .14f * FMath::Sin(PI * FMath::Clamp(U / .7f, 0.f, 1.f)) + .5f * Pour * (1.f - U);
        const float Neck = FMath::Lerp(1.f, .26f, FMath::SmoothStep(.62f, .9f, U)) + (U > .9f ? (U - .9f) * 6.f : 0.f);   // the frill past the tie
        const float Fold = 1.f + .05f * FMath::Sin(7.f * Th + Ph + U * 4.f) * FMath::SmoothStep(.4f, .9f, U) + .03f * FMath::Sin(3.f * Th - Ph);
        float Rr = Base * Belly * Neck * Fold;
        // the split: a gash down its side toward the cut, opening as it pours
        const FVector2D Dir(FMath::Cos(Th), FMath::Sin(Th)); const float Toward = FVector2D::DotProduct(Dir, Cut);
        if (Pour > 0.f && Toward > .82f && U > .15f && U < .75f) Rr *= 1.f - .35f * Pour * FMath::SmoothStep(.82f, 1.f, Toward);
        const float Z = Ht * U * (1.f - .25f * Pour * U), Sl = Lean * Z + .35f * Pour * Z;
        return FVector(Dir.X * Rx * Rr + Sl * Cut.X, Dir.Y * Ry * Rr + Sl * Cut.Y, Z);
    };
    TArray<int32> Grid; Grid.SetNum((NU + 1) * (NT + 1));
    for (int32 I = 0; I <= NU; ++I) for (int32 J = 0; J <= NT; ++J)
    {
        const float U = float(I) / NU, Th = UE_TWO_PI * J / NT;
        const FVector A = P(U, Th), Du = P(FMath::Min(U + .02f, 1.f), Th) - P(FMath::Max(U - .02f, 0.f), Th), Dt = P(U, Th + .05f) - P(U, Th - .05f);
        FVector Nn = FVector::CrossProduct(Dt, Du).GetSafeNormal(); if (FVector::DotProduct(Nn, FVector(A.X, A.Y, 0.f)) < 0.f) Nn = -Nn;
        const bool bTie = U > .84f && U < .9f;
        Grid[I * (NT + 1) + J] = S.Vert(A, Nn, FVector2D(J / float(NT), U), bTie ? Cord : Jute);
    }
    for (int32 I = 0; I < NU; ++I) for (int32 J = 0; J < NT; ++J)
    {
        const int32 A = Grid[I * (NT + 1) + J], B = Grid[I * (NT + 1) + J + 1], C = Grid[(I + 1) * (NT + 1) + J + 1], D = Grid[(I + 1) * (NT + 1) + J];
        const FVector Out = S.V[A] - FVector(0.f, 0.f, S.V[A].Z);
        S.TriFacing(A, B, C, Out); S.TriFacing(A, C, D, Out);
    }
}

void ADesertSack::BuildWhole()
{
    Mesh = NewObject<UProceduralMeshComponent>(this, TEXT("Sack")); Mesh->SetupAttachment(RootComponent); Mesh->RegisterComponent();
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FMapSurf S; SackShape(S, Seed, 0.f, Cut);
    Mesh->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); Mesh->SetMaterial(0, Paint());
}

void ADesertSack::BuildSlumped(float Pour)
{
    if (!Mesh) return;
    FMapSurf S; SackShape(S, Seed, Pour, Cut);
    Mesh->UpdateMeshSection(0, S.V, S.N, S.UV, S.C, S.Tan);
    // the grain's heap before the split: a low mound, growing as it pours
    if (!Heap) { Heap = NewObject<UProceduralMeshComponent>(this, TEXT("Heap")); Heap->SetupAttachment(RootComponent); Heap->RegisterComponent(); Heap->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
    FMapSurf G; const FColor Grain(214, 186, 120, 0); constexpr int32 Ring = 14, Rows = 5;
    const FVector2D C = Cut * (SackR + 18.f * Pour); const float Rad = 8.f + 26.f * Pour, Ht = 2.f + 9.f * Pour;
    const int32 Top = G.Vert(FVector(C.X, C.Y, Ht), FVector::UpVector, FVector2D::ZeroVector, Grain);
    TArray<int32> Prev;
    for (int32 K = 1; K <= Rows; ++K)
    {
        TArray<int32> Cur; const float T = float(K) / Rows;
        for (int32 J = 0; J < Ring; ++J)
        {
            const float A = UE_TWO_PI * J / Ring, Rr = Rad * T * (1.f + .18f * FMath::Sin(A * 3.f + Seed)) * (1.f + .5f * FMath::Max(0.f, FMath::Cos(A - FMath::Atan2(Cut.Y, Cut.X))));
            const FVector Q(C.X + FMath::Cos(A) * Rr, C.Y + FMath::Sin(A) * Rr, Ht * (1.f - T * T) + .4f);
            Cur.Add(G.Vert(Q, FVector(FMath::Cos(A) * .5f, FMath::Sin(A) * .5f, 1.f).GetSafeNormal(), FVector2D::ZeroVector, Grain));
        }
        for (int32 J = 0; J < Ring; ++J)
        {
            if (K == 1) G.TriFacing(Top, Cur[J], Cur[(J + 1) % Ring], FVector::UpVector);
            else { G.TriFacing(Prev[J], Cur[J], Cur[(J + 1) % Ring], FVector::UpVector); G.TriFacing(Prev[J], Cur[(J + 1) % Ring], Prev[(J + 1) % Ring], FVector::UpVector); }
        }
        Prev = Cur;
    }
    if (Heap->GetNumSections()) Heap->UpdateMeshSection(0, G.V, G.N, G.UV, G.C, G.Tan); else { Heap->CreateMeshSection(0, G.V, G.T, G.N, G.UV, G.C, G.Tan, false); Heap->SetMaterial(0, Paint()); }
}

void ADesertSack::Break(const FVector& Swing)
{
    if (bBroken) return;
    bBroken = true; ++Split; Clock = 0.f;
    // the split faces the way the slash went across it (in its own frame), toward him if the swing is unclear
    const FVector L = GetActorTransform().InverseTransformVectorNoScale(Swing.GetSafeNormal2D());
    Cut = FVector2D(-L.Y, L.X).GetSafeNormal(); if (Cut.IsNearlyZero()) Cut = FVector2D(1, 0);
    if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_Shred_%02d.SFX_Shred_%02d"), Seed % 3, Seed % 3)))
        UGameplayStatics::PlaySoundAtLocation(this, S, GetActorLocation() + FVector(0, 0, 30.f), .8f, .75f);
    DropContents();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SACK_SPLIT n=%d"), Split);
}

void ADesertSack::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!bBroken || Spill >= 1.f) return;
    Clock += Dt; Spill = FMath::Clamp(Clock / 1.4f, 0.f, 1.f);
    BuildSlumped(1.f - FMath::Square(1.f - Spill));
}
