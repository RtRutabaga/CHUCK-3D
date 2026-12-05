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
//  - Overhead: (2026-11-29, the user: a real root look, many grips, come at from any angle) a field of great roots over a
//    bed of thorns: ribs crossing the path at varied angles and runners slanting along it, each rising out of the ground
//    either side to a long crest at the maze's hoops' height; grips every 85 cm along every crest, so the net can be taken
//    from either end, a corner or the side, and swung through any way;
//  - RootWall: a great root lying along one side of the path, its face flat for the side wall run, over a bed of thorns;
//  - WallPair: two such roots facing each other over a longer bed, kicked across (the chained wall run);
//    (2026-12-02: fallen logs; 2026-12-03: run along on their own round flanks, no flat hidden face)
//  - (2026-12-03, the user) Overhead: two trees facing across the path, their high roots reaching out between each other's and
//    ending in the air past the middle, swung from one to the next.
//  - Loose: low roots across the path, for the speed vault in stride or a jump.
// Thorns prick and slow him on the ground as the maze's do, but never take his last Sanity point; above them nothing
// happens. Every bed can still be walked through on the ground at a Sanity cost. (2026-11-29, the user) No invisible walls:
// the path is shown by the woods only, and he may go round a piece through the trees.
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
        // (2026-11-29) An overhead field's roots (each: its crest's middle, its way, the crest's half length, how far beyond it
        // it reaches the ground, 1 a rib across the path / 0 a runner along it) and its grips (local, with each one's swing line).
        struct FRootLine { FVector2D C = FVector2D::ZeroVector, Dir = FVector2D(1, 0); float Hs = 0.f, Rg = 0.f; bool bRib = true; };
        TArray<FRootLine> RootLines;
        // (2026-12-02, the user: natural trees crowding the path, their roots sticking up at a height to swing along, not long
        // straight roots bent down at two corners) Each great root, out of a trial tree's trunk and across the path: its middle
        // line (local, its height in Z) and its radius at each point. An overhead field's are its rows; loose roots' and the
        // root crossing's vaults are low ones.
        // (2026-12-03, the user: opposing trees close by, their high roots staggered and nearly meeting, not one tree's roots
        // reaching the other) An overhead field's roots end in the air past the path's middle (bTip).
        // (2026-12-03, third pass, the user: several close pairs, each root arching up out of its trunk and curving down to its tip
        // near the middle, the tips apart in height too) A high root's last grip: its length along the root (LGrip) and its height
        // over the ground (GripZ); the root's other grips go back from it toward its tree, rising.
        struct FArc { TArray<FVector> Pts; TArray<float> R; bool bLow = false, bTip = false; float LGrip = -1.f, GripZ = 0.f; };
        TArray<FArc> Arcs;
        TArray<FVector> GripPts;
        TArray<FVector2D> GripAlong;
        TArray<float> RowS;                         // its ribs' places along the path, first to last
        TArray<FVector2D> Line;                     // (the old arcs: empty now, so the jellyfish meet no barriers)
        FVector2D SideIn = FVector2D::ZeroVector, SideOut = FVector2D::ZeroVector;   // 10 m before and after it on the path
        FVector2D Perp() const { return FVector2D(-Along.Y, Along.X); }
        float S(const FVector2D& P) const { return FVector2D::DotProduct(P - Centre, Along); }
        float X(const FVector2D& P) const { return FVector2D::DotProduct(P - Centre, Perp()); }
        FVector2D At(float Sv, float Xv) const { return Centre + Along * Sv + Perp() * Xv; }
    };
    /** (2026-12-02) The trees beside the path whose roots make the pieces (a dense oak of the kit, Kind 0 or 1, at scale S),
     *  planted by the district (FeyMap) before its other oaks. */
    struct FTree { FVector2D At = FVector2D::ZeroVector; float S = 1.f, Yaw = 0.f; int32 Kind = 0; };
    const TArray<FTree>& Trees(int32 District);
    /** A kit dense oak's trunk radius at height Z over its foot (scale 1). */
    float TrunkRadius(float Z);
    /** Every piece, in both dense woods, in order along each wood's path. */
    const TArray<FCrossing>& Crossings();
    /** (2026-11-28) Places along the paths for the creatures: 0 a stretch for thorn mites, 1 a flytrap hanging over the path,
     *  (2026-11-29) 2 a flytrap striking sideways out of the undergrowth (from Side), 3 a pair of spitting orchids. Beat: it
     *  strikes on its own beat (Offset s into it) rather than when he comes near. */
    enum ESlot { SlotMites = 0, SlotHang = 1, SlotSide = 2, SlotOrchids = 3, SlotMound = 4 };   // (4: the shambling mound's stretch, 2026-11-29)
    struct FSlot { int32 D = -1, Kind = 0; FVector2D Centre = FVector2D::ZeroVector, Along = FVector2D(1, 0); float Side = 1.f, Offset = 0.f; bool bBeat = false; };
    const TArray<FSlot>& Slots();
    /** The first piece of a kind in a district (or any district with -1), or nullptr. */
    const FCrossing* FirstOf(int32 Kind, int32 D = -1);
    constexpr float VaultAt = 420.f, VaultR = 23.f, StripHalf = 80.f, BedHalf = 240.f, WallTall = 290.f,   /* (2026-11-29: no higher than the roots it stands in, 4.3 m before) */ WallHalf = 60.f;
    constexpr float CorridorHalf = 230.f;          // the dense woods' path's half width (its beds span it)
    constexpr float GripGap = 85.f, RowGap = 110.f;   /* (every neighbour within an easy swing, 1.65 m) */ // (an overhead field: grips along a crest, ribs along the path)
    // (2026-12-03, the user: the swing roots too low, his head went into them) An overhead field's grips: his paws this high over
    // the ground, round the root's underside (FeyMap::GripUp, 98 cm, is the maze's and the hoops' bars). No higher: his standing
    // jump lifts his paws about 18 cm, from 66 to 84 cm, and he catches a grip up to 30 cm above them.
    // (Third pass: the lowest grips, at a field's two ends and every other root's tip; the others' tips are higher, RootGripHigh.)
    constexpr float RootGrip = 106.f, RootGripHigh = 128.f;   // (12-05, the user: "avoid him going as high": was 145)
    // (2026-12-03) The fallen logs: a side run's (a root wall, a facing pair) radius and middle line's height, the run's middle
    // (his chest goes from 38 to about 110 cm), and the corridor's cheeks' (bigger; not run along).
    constexpr float RunLogR = 105.f, RunLogZ = 80.f, CheekLogR = 120.f, CheekLogZ = 95.f;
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
    void Emit(const FMapSurf& S, UMaterialInterface* M, bool bCollide, bool bVisible, bool bShadow, bool bCamera = false);
};
