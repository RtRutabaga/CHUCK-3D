#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FeyDeepCrossing.generated.h"

class UProceduralMeshComponent;
class UMaterialInterface;
struct FMapSurf;

// The dense woods' trials (Claude, 2026-11-28; docs/regions/FEYWILD-DEEPWOOD-ROUTE.md, step 3). Until then these were the
// Deepwood's two climbs (2026-11-26): arcs round its hidden way to Highmeadow. That way is now the road to Dense Wood 2, and
// the climbs moved out into the dense woods with the new pieces, each set across the one path at a straight stretch:
//  - Roots: the root crossing (a waist-high root to vault at a run, a strip of thorns for the sprint leap, a second root);
//  - Thorns: the thorn crossing (a bed of thorns under five ivy hoops to swing across);
//  - Overhead: roots arching over the path from the oaks either side, their crowns swing grips (the maze's hoops' height
//    and spacing), over a bed of thorns;
//  - RootWall: a great root lying along one side of the path, its face flat for the side wall run, over a bed of thorns;
//  - WallPair: two such roots facing each other over a longer bed, kicked across (the chained wall run);
//  - Loose: low roots across the path, for the speed vault in stride or a jump.
// Thorns prick and slow him on the ground as the maze's do, but never take his last Sanity point; above them nothing
// happens. Every bed can still be walked through on the ground at a Sanity cost. The path's own invisible walls (FeyMap.cpp) keep him from going round.
// The class keeps its old name (AFeyDeepCrossings); one stands for each dense wood while it is loaded.
namespace FeyDeep
{
    enum EKind { Roots = 0, Thorns = 1, Overhead = 2, RootWall = 3, WallPair = 4, Loose = 5 };
    struct FCrossing
    {
        int32 Kind = Roots, D = -1;
        FVector2D Mouth = FVector2D::ZeroVector;    // (the old arcs' centre: unused now)
        float Radius = 0.f;
        FVector2D Centre = FVector2D::ZeroVector;   // its middle, on the path's line
        FVector2D Along = FVector2D(1, 0);         // the path's way there, on toward the way out
        float HalfLen = 0.f, HalfWidth = 170.f;     // the piece along and across the path
        float Bed0 = 0.f, Bed1 = 0.f;               // its thorns along it (none when equal)
        float Side = 1.f;                           // a root wall's side (+1 to the left of Along)
        int32 Grips = 0;                            // overhead roots
        TArray<float> Rolls;                        // loose roots' places along it
        TArray<FVector2D> Line;                     // (the old arcs: empty now, so the jellyfish meet no barriers)
        FVector2D SideIn = FVector2D::ZeroVector, SideOut = FVector2D::ZeroVector;   // 10 m before and after it on the path
        FVector2D Perp() const { return FVector2D(-Along.Y, Along.X); }
        float S(const FVector2D& P) const { return FVector2D::DotProduct(P - Centre, Along); }
        float X(const FVector2D& P) const { return FVector2D::DotProduct(P - Centre, Perp()); }
        FVector2D At(float Sv, float Xv) const { return Centre + Along * Sv + Perp() * Xv; }
    };
    /** Every piece, in both dense woods, in order along each wood's path. */
    const TArray<FCrossing>& Crossings();
    /** (2026-11-28) Places kept free along the paths for what comes next: 0 a stretch for thorn mites, 1 a flytrap (step 4). */
    struct FSlot { int32 D = -1, Kind = 0; FVector2D Centre = FVector2D::ZeroVector, Along = FVector2D(1, 0); };
    const TArray<FSlot>& Slots();
    /** The first piece of a kind in a district (or any district with -1), or nullptr. */
    const FCrossing* FirstOf(int32 Kind, int32 D = -1);
    constexpr float VaultAt = 420.f, VaultR = 23.f, StripHalf = 80.f, BedHalf = 240.f, WallTall = 430.f, WallHalf = 60.f;
    constexpr float CorridorHalf = 230.f;          // the dense woods' path between its walls (their faces at 237)
    constexpr float WallFace = 120.f, PairFace = 65.f, LooseR = 20.f;   // (the pair 1.3 m apart: his kick across lands short of 1.8 m on flat ground)
    constexpr int32 Hoops = 5;
    /** Among thorns, on the ground (local feet). */
    bool InThorns(const FVector& FeetLocal);
    /** (FeyMapTest's route walk) Walking from At toward Toward across a piece: where he comes down on its far side. */
    bool WalkerHop(const FVector2D& At, const FVector2D& Toward, FVector2D& OutLand);
}

UCLASS()
class CHUCK3D_API AFeyDeepCrossings : public AActor
{
    GENERATED_BODY()
public:
    AFeyDeepCrossings();
    /** The pieces of dense wood D. */
    static AFeyDeepCrossings* Spawn(UWorld* World, int32 District);
    virtual void Tick(float DeltaSeconds) override;
    static int32 Pricks;
    static int32 Built;   // pieces built (all loads)
    int32 GetDistrict() const { return District; }
private:
    UPROPERTY() TArray<UProceduralMeshComponent*> Meshes;
    float NextPrick = 0.f, Clock = 0.f;
    int32 District = -1;
    void Build();
    void Emit(const FMapSurf& S, UMaterialInterface* M, bool bCollide, bool bVisible, bool bShadow);
};
