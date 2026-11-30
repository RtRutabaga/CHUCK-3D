// The dense woods' trials (Claude, 2026-11-28; until then the Deepwood's climbs, 2026-11-26). See FeyDeepCrossing.h.
#include "FeyDeepCrossing.h"
#include "FeyMap.h"
#include "FeyMesh.h"
#include "FeyLife.h"
#include "FeywildSetting.h"
#include "ChuckCharacter.h"
#include "ChuckClimbable.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"

namespace
{
    const FColor WoodCol = FLinearColor(.22f, 1.f, 0.f, 1.f).ToFColor(false), CaneCol = FLinearColor(0.f, 1.f, 0.f, 1.f).ToFColor(false);
    const FColor IvyCol = FLinearColor(.16f, .34f, .1f, 0.f).ToFColor(false), IvyDark = FLinearColor(.1f, .24f, .07f, 0.f).ToFColor(false);
    const FColor ThornCol = FLinearColor(.78f, .66f, .5f, 0.f).ToFColor(false), BerryCol = FLinearColor(.2f, .03f, .1f, 0.f).ToFColor(false), BLeaf = FLinearColor(.17f, .27f, .08f, 0.f).ToFColor(false);
    const FColor MossWood = FLinearColor(.7f, 1.f, 0.f, 1.f).ToFColor(false);   // (2026-11-28: the dense woods' roots mossed)
    int32 GroundD = FeyMap::DenseWood1;   // (whose land Ground reads: set per piece while building and testing)
    float Ground(const FVector2D& P) { const int32 D = FeyMap::DistrictAt(P.X, P.Y); return FeyMap::LandZ(D >= 0 ? D : GroundD, P.X, P.Y); }
    FVector G3(const FVector2D& P, float Up = 0.f) { return FVector(P.X, P.Y, Ground(P) + Up); }
    TArray<FeyDeep::FSlot> GSlots;
}

int32 AFeyDeepCrossings::Pricks = 0;
int32 AFeyDeepCrossings::Built = 0;

const TArray<FeyDeep::FCrossing>& FeyDeep::Crossings()
{
    // Each dense wood's path from its way in to its way out (FeyMap::Walk). (2026-11-29, the user: denser, less walking) The
    // pieces and the creatures' places follow one another the whole way along it, 4.5-7 m apart, each on a straight stretch
    // with 1.5 m clear of a bend, none within 7 m of the wood's two checkpoints; the list goes round again until the path
    // runs out. Dense Wood 1 brings in each piece and creature; Dense Wood 2 runs them closer and on their beats.
    static const TArray<FCrossing> All = []()
    {
        TArray<FCrossing> Out;
        // (Kind: a piece, or -1 a creatures' place of Slot kind; Size: an overhead field's ribs, or a slot's count)
        struct FWant { int32 Kind; float Side; int32 Size; int32 Slot; bool bBeat; };
        const FWant Plan1[] = {{Loose, 1, 0, 0, false}, {Overhead, 1, 4, 0, false}, {-1, 1, 3, SlotMites, false}, {Roots, 1, 0, 0, false},
                               {-1, 1, 1, SlotHang, false}, {RootWall, 1, 0, 0, false}, {-1, 1, 2, SlotOrchids, false}, {Overhead, 1, 5, 0, false},
                               {-1, 1, 1, SlotSide, false}, {Loose, 1, 0, 0, false}, {RootWall, -1, 0, 0, false}, {-1, -1, 1, SlotSide, false},
                               {Thorns, 1, 0, 0, false}, {-1, 1, 3, SlotMites, false}, {Overhead, 1, 6, 0, false}, {-1, 1, 2, SlotOrchids, false}, {Roots, 1, 0, 0, false}};
        const FWant Plan2[] = {{Thorns, 1, 0, 0, false}, {Overhead, 1, 7, 0, false}, {WallPair, 1, 0, 0, false}, {-1, 1, 3, SlotHang, true},
                               {Loose, 1, 0, 0, false}, {-1, 1, 1, SlotMound, false}, {-1, 1, 2, SlotSide, true}, {RootWall, -1, 0, 0, false}, {Overhead, 1, 5, 0, false},
                               {-1, 1, 2, SlotOrchids, false}, {Roots, 1, 0, 0, false}, {-1, 1, 3, SlotMites, false}, {WallPair, 1, 0, 0, false},
                               {-1, -1, 1, SlotSide, false}, {Overhead, 1, 6, 0, false}, {-1, 1, 1, SlotHang, false}, {Loose, 1, 0, 0, false},
                               {RootWall, 1, 0, 0, false}, {-1, 1, 2, SlotOrchids, false}, {Overhead, 1, 4, 0, false}, {-1, 1, 2, SlotSide, true}};
        for (const int32 D : {int32(FeyMap::DenseWood1), int32(FeyMap::DenseWood2)})
        {
            int32 Tin = -1, Tout = -1;
            for (int32 Th = 0; Th < FeyMap::Thresholds; ++Th) { if (FeyMap::Threshold(Th).B == D) Tin = Th; if (FeyMap::Threshold(Th).A == D) Tout = Th; }
            if (Tin < 0 || Tout < 0) continue;
            TArray<FVector2D> Route; for (const FVector& P : FeyMap::Walk(D, Tin, Tout)) if (!Route.Num() || FVector2D::Distance(Route.Last(), FVector2D(P)) > 10.f) Route.Add(FVector2D(P));
            TArray<float> At; At.Add(0.f); for (int32 I = 1; I < Route.Num(); ++I) At.Add(At.Last() + static_cast<float>(FVector2D::Distance(Route[I - 1], Route[I])));
            const float Total = At.Last();
            const FVector2D Keep[] = {FVector2D(FeyMap::Checkpoint(D)), FeyMap::District(D).Hub};
            FRandomStream Rs(D * 977 + 29);
            float Cursor = 1500.f;   // (past the way in)
            const TArrayView<const FWant> Plan = D == FeyMap::DenseWood1 ? TArrayView<const FWant>(Plan1) : TArrayView<const FWant>(Plan2);
            int32 Placed = 0, Pieces = 0, Places = 0;
            for (int32 Wi = 0; Wi < 200 && Cursor < Total - 1500.f; ++Wi)
            {
                const FWant& W = Plan[Wi % Plan.Num()];
                FCrossing C; C.Kind = W.Kind; C.D = D; C.Side = W.Side; C.HalfWidth = CorridorHalf;
                switch (W.Kind)
                {
                case -1: C.HalfLen = W.Slot == SlotMound ? 750.f : W.Slot == SlotHang && W.Size > 1 ? (W.Size - 1) * 275.f + 250.f : W.Slot == SlotSide && W.Size > 1 ? (W.Size - 1) * 240.f + 250.f : 300.f; break;
                case Roots: C.HalfLen = 560.f; C.HalfWidth = 170.f; C.Bed0 = -StripHalf; C.Bed1 = StripHalf; break;
                case Thorns: C.HalfLen = 380.f; C.HalfWidth = 170.f; C.Bed0 = -BedHalf; C.Bed1 = BedHalf; break;
                case Overhead: { C.Grips = W.Size; const float H = (W.Size - 1) * .5f * RowGap; C.Bed0 = -H + 30.f; C.Bed1 = H - 30.f; C.HalfLen = H + 260.f; break; }   // (the bed starts inside the first rib, so it is caught from dry ground)
                case RootWall: C.HalfLen = 420.f; C.Bed0 = -100.f; C.Bed1 = 100.f; break;   // (a side run carries him about 2.6 m)
                case WallPair: C.HalfLen = 480.f; C.Bed0 = -230.f; C.Bed1 = 230.f; break;
                default: C.HalfLen = 320.f; C.Rolls = {-170.f, 170.f}; break;
                }
                constexpr float Clear = 150.f;
                bool bPlaced = false;
                for (int32 I = 0; I + 1 < Route.Num() && !bPlaced; ++I)
                {
                    float C0 = FMath::Max(Cursor + C.HalfLen, At[I] + C.HalfLen + Clear); const float C1 = At[I + 1] - C.HalfLen - Clear;
                    // (not over either checkpoint: slide on past it)
                    for (int32 Guard = 0; Guard < 40 && C0 <= C1; ++Guard)
                    {
                        const FVector2D Al = (Route[I + 1] - Route[I]).GetSafeNormal(), Ce = Route[I] + Al * (C0 - At[I]);
                        bool bNear = false; for (const FVector2D& K : Keep) bNear |= FVector2D::Distance(K, Ce) < C.HalfLen + 700.f;
                        if (!bNear) break;
                        C0 += 200.f;
                    }
                    if (C0 > C1 || C0 + C.HalfLen > Total - 1500.f) continue;
                    C.Along = (Route[I + 1] - Route[I]).GetSafeNormal(); C.Centre = Route[I] + C.Along * (C0 - At[I]);
                    C.SideIn = C.At(-C.HalfLen - 1000.f, 0.f); C.SideOut = C.At(C.HalfLen + 1000.f, 0.f);
                    Cursor = C0 + C.HalfLen + Rs.FRandRange(450.f, 700.f); bPlaced = true;
                }
                if (!bPlaced) { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_END district=%s kind=%d cursor=%.0f total=%.0f"), FeyMap::District(D).Name, W.Kind, Cursor, Total); break; }
                ++Placed;
                if (W.Kind < 0)   // a creatures' place: one, or a row of them along the path
                {
                    for (int32 K = 0; K < W.Size; ++K)
                    {
                        FSlot Sl; Sl.D = D; Sl.Kind = W.Slot; Sl.Along = C.Along; Sl.bBeat = W.bBeat;
                        const float Step = W.Slot == SlotHang ? 550.f : W.Slot == SlotSide ? 480.f : 0.f;
                        Sl.Centre = W.Slot == SlotMites || W.Slot == SlotOrchids ? C.Centre : C.At((K - (W.Size - 1) * .5f) * Step, 0.f);
                        Sl.Side = W.Slot == SlotSide ? (K % 2 ? -W.Side : W.Side) : W.Side;
                        Sl.Offset = W.bBeat ? K * (W.Slot == SlotHang ? 1.3f : 1.95f) : 0.f;   // (AFeyFlytrap::Period 3.9 s: a row in turn)
                        GSlots.Add(Sl);
                        if (W.Slot == SlotMites || W.Slot == SlotOrchids) break;   // (FeyLife spreads these round the one place)
                    }
                    ++Places;
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_PLACE district=%s slot=%d count=%d beat=%d at=%.0f,%.0f"), FeyMap::District(D).Name, W.Slot, W.Size, W.bBeat ? 1 : 0, C.Centre.X, C.Centre.Y);
                    continue;
                }
                if (C.Kind == Overhead)
                {
                    // The field: ribs across the path RowGap apart (the first and last square to it, those between leaning up to
                    // 22 degrees either way), two runners slanting the field's length corner to corner, every crest at GripUp.
                    const int32 N = C.Grips;
                    for (int32 K = 0; K < N; ++K)
                    {
                        const float Sk = (K - (N - 1) * .5f) * RowGap + (K == 0 || K == N - 1 ? 0.f : Rs.FRandRange(-12.f, 12.f)); C.RowS.Add(Sk);
                        // (2026-11-29: leaning ribs left gaps of 3 m between their ends at the path's edges; now no more than 5 degrees,
                        // the look of roots crossing at odd angles coming from the runners and the ribs' own wandering)
                        const float Lean = K == 0 || K == N - 1 ? 0.f : FMath::DegreesToRadians(Rs.FRandRange(2.f, 5.f) * (K % 2 ? 1.f : -1.f));
                        FCrossing::FRootLine Rl; Rl.C = C.At(Sk, 0.f); Rl.Dir = (C.Perp() * FMath::Cos(Lean) + C.Along * FMath::Sin(Lean)).GetSafeNormal();
                        Rl.Hs = (CorridorHalf + 20.f) / FMath::Cos(Lean); Rl.Rg = Rs.FRandRange(150.f, 210.f); Rl.bRib = true; C.RootLines.Add(Rl);   // (its ends overhang dry ground either side: taken from the side)
                    }
                    for (const float Sg : {-1.f, 1.f})
                    {
                        const FVector2D A = C.At(C.RowS[0] + 40.f, Sg * (CorridorHalf - 25.f)), B = C.At(C.RowS.Last() - 40.f, -Sg * (CorridorHalf - 25.f));
                        FCrossing::FRootLine Rl; Rl.C = (A + B) * .5f; Rl.Dir = (B - A).GetSafeNormal(); Rl.Hs = static_cast<float>(FVector2D::Distance(A, B)) * .5f; Rl.Rg = 190.f; Rl.bRib = false;
                        if (N >= 4) C.RootLines.Add(Rl);
                    }
                    // Grips along every crest, GripGap apart, its swing line square to the root; where two meet, one grip.
                    for (const FCrossing::FRootLine& Rl : C.RootLines)
                    {
                        const int32 Ng = FMath::Max(2, FMath::RoundToInt(2.f * Rl.Hs / GripGap) + 1);
                        for (int32 G = 0; G < Ng; ++G)
                        {
                            const FVector2D Q = Rl.C + Rl.Dir * FMath::Lerp(-Rl.Hs, Rl.Hs, float(G) / (Ng - 1));
                            bool bNear = false; for (const FVector& P : C.GripPts) bNear |= FVector2D::Distance(FVector2D(P), Q) < 55.f;
                            if (bNear) continue;
                            FVector2D Sw(-Rl.Dir.Y, Rl.Dir.X); if (FVector2D::DotProduct(Sw, C.Along) < 0.f) Sw = -Sw;
                            C.GripPts.Add(FVector(Q.X, Q.Y, Ground(Q) + FeyMap::GripUp)); C.GripAlong.Add(Sw);
                        }
                    }
                }
                ++Pieces;
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL district=%s kind=%d at=%.0f,%.0f along=%.2f,%.2f half=%.0f grips=%d"), FeyMap::District(D).Name, C.Kind, C.Centre.X, C.Centre.Y, C.Along.X, C.Along.Y, C.HalfLen, C.GripPts.Num());
                Out.Add(C);
            }
            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIALS district=%s path_m=%.0f used_to_m=%.0f pieces=%d places=%d"), FeyMap::District(D).Name, Total / 100.f, Cursor / 100.f, Pieces, Places);
        }
        return Out;
    }();
    return All;
}

const TArray<FeyDeep::FSlot>& FeyDeep::Slots() { Crossings(); return GSlots; }

const FeyDeep::FCrossing* FeyDeep::FirstOf(int32 Kind, int32 D)
{
    for (const FCrossing& C : Crossings()) if (C.Kind == Kind && (D < 0 || C.D == D)) return &C;
    return nullptr;
}

bool FeyDeep::InThorns(const FVector& Feet)
{
    for (const FCrossing& C : Crossings())
    {
        const FVector2D P(Feet);
        if (C.Bed1 <= C.Bed0) continue;
        const float S = C.S(P), X = C.X(P);
        if (FMath::Abs(X) < C.HalfWidth && S > C.Bed0 && S < C.Bed1) { GroundD = C.D; return Feet.Z < Ground(P) + 35.f; }
    }
    return false;
}

bool FeyDeep::WalkerHop(const FVector2D& At, const FVector2D& Toward, FVector2D& OutLand)
{
    for (const FCrossing& C : Crossings())
    {
        const float Sa = C.S(At), St = C.S(Toward);
        if (FMath::Abs(C.X(At)) > 500.f || FMath::Abs(C.X(Toward)) > 300.f) continue;   // (2026-11-28: only toward a point on the piece's own line, not round a bend)
        // At its near end, the way on beyond its far end: over to the far side.
        if (St > Sa && Sa > -C.HalfLen - 300.f && Sa < -C.HalfLen + 80.f && St > C.HalfLen) { OutLand = C.At(C.HalfLen + 120.f, 0.f); return true; }
        if (St < Sa && Sa < C.HalfLen + 300.f && Sa > C.HalfLen - 80.f && St < -C.HalfLen) { OutLand = C.At(-C.HalfLen - 120.f, 0.f); return true; }
    }
    return false;
}

AFeyDeepCrossings::AFeyDeepCrossings()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = .05f;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

AFeyDeepCrossings* AFeyDeepCrossings::Spawn(UWorld* World, int32 InDistrict)
{
    if (!World || !FeyMap::IsDenseWood(InDistrict)) return nullptr;
    FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AFeyDeepCrossings* A = World->SpawnActor<AFeyDeepCrossings>(FeyWorld(FVector::ZeroVector), FRotator::ZeroRotator, Sp);
    if (A) { A->District = InDistrict; A->Build(); }
    return A;
}

void AFeyDeepCrossings::Emit(const FMapSurf& S, UMaterialInterface* M, bool bCollide, bool bVisible, bool bShadow, bool bCamera)
{
    if (S.V.Num() == 0) return;
    // (2026-11-30, the user: logs, branches and a log wall still vanish and come back) The visible roots had no collision, so the
    // camera's probe passed into them and the lens ended up inside a log, which then showed nothing of it. The visible
    // surfaces now block the camera only (cooked off the game thread); his own collision is still the hidden Walls.
    const bool bCameraOnly = bCamera && !bCollide && bVisible;   // (the roots, the hedge and the trellis lath, not the thorn canes or the leaves)
    auto* Pm = NewObject<UProceduralMeshComponent>(this); Pm->SetupAttachment(GetRootComponent()); Pm->bUseAsyncCooking = bCameraOnly; Pm->RegisterComponent();
    Pm->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, bCollide || bCameraOnly);
    if (M) Pm->SetMaterial(0, M);
    Pm->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : bCameraOnly ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
    if (bCollide) Pm->SetCollisionProfileName(TEXT("BlockAll"));
    else if (bCameraOnly) { Pm->SetCollisionResponseToAllChannels(ECR_Ignore); Pm->SetCollisionResponseToChannel(ECC_Camera, ECR_Block); }
    Pm->SetVisibility(bVisible); Pm->SetHiddenInGame(!bVisible);
    Pm->SetCastShadow(bShadow);
    Meshes.Add(Pm);
}

void AFeyDeepCrossings::Build()
{
    UMaterialInterface* MRoot = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyRoot.M_FeyRoot"));
    UMaterialInterface* MPlant = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyPlant.M_FeyPlant"));
    UMaterialInterface* MHedge = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyHedge.M_FeyHedge"));
    FMapSurf Walls, Roots, Canes, Bits, Hedge, Lath, Ivy;
    FRandomStream Rp(1126);
    // (the maze's little makers: a leaf card, a thorn, an ivy stem)
    auto LeafCard = [&](FMapSurf& Sf, const FVector& P0, const FVector& Dir, const FVector& Hint, float Len, float Wd, const FColor& Col)
    {
        FVector Sd = FVector::CrossProduct(Hint, Dir).GetSafeNormal(); if (Sd.IsNearlyZero()) Sd = FVector::CrossProduct(FVector::UpVector, Dir).GetSafeNormal();
        const FVector Nn = FVector::CrossProduct(Sd, Dir).GetSafeNormal();
        for (const float F : {1.f, -1.f})
        {
            const int32 B = Sf.V.Num();
            for (int32 U = 0; U <= 2; ++U) for (int32 J = 0; J <= 2; ++J)
            { const float Uf = U / 2.f, W = Wd * FMath::Sin(PI * FMath::Max(Uf, .1f)) * (J - 1.f); Sf.Vert(P0 + Dir * (Uf * Len) + Sd * W + Nn * (F * .15f + .8f * Uf * Uf), Nn * F, FVector2D(Uf, J * .5f), Col); }
            for (int32 U = 0; U < 2; ++U) for (int32 J = 0; J < 2; ++J) { const int32 Q = B + U * 3 + J; if (F > 0.f) Sf.Quad(Q, Q + 1, Q + 4, Q + 3); else Sf.Quad(Q, Q + 3, Q + 4, Q + 1); }
        }
    };
    auto Thorn = [&](FMapSurf& Sf, const FVector& Bs, const FVector& Out, float Len, const FColor& Col)
    {
        FVector Ax = FVector::CrossProduct(Out, FVector::UpVector).GetSafeNormal(); if (Ax.IsNearlyZero()) Ax = FVector::ForwardVector;
        const FVector Ay = FVector::CrossProduct(Out, Ax).GetSafeNormal(), Tip = Bs + Out * Len; FVector Q[3];
        for (int32 K = 0; K < 3; ++K) Q[K] = Bs + (Ax * FMath::Cos(2 * PI * K / 3) + Ay * FMath::Sin(2 * PI * K / 3)) * Len * .26f;
        for (int32 K = 0; K < 3; ++K)
        {
            const FVector& A = Q[K]; const FVector& B = Q[(K + 1) % 3]; FVector Nn = FVector::CrossProduct(B - A, Tip - A).GetSafeNormal();
            if (FVector::DotProduct(Nn, (A + B + Tip) / 3.f - Bs) < 0.f) Nn = -Nn;
            Sf.TriFacing(Sf.Vert(A, Nn, FVector2D(0, 0), Col), Sf.Vert(B, Nn, FVector2D(1, 0), Col), Sf.Vert(Tip, Nn, FVector2D(.5f, 1), Col), Nn);
        }
    };
    auto IvyStem = [&](TArrayView<const FVector> Pts, const FVector& Hint, int32 Leaves)
    {
        Lath.Pipe(Pts, .9f, .6f, 4, 2, WoodCol, Rp.FRand() * 9.f);
        for (int32 K = 0; K < Leaves; ++K)
        {
            const float U = Rp.FRand() * (Pts.Num() - 1); const int32 I0 = FMath::Min(int32(U), Pts.Num() - 2);
            const FVector P = FMath::Lerp(Pts[I0], Pts[I0 + 1], U - I0);
            const FVector Dir = (Rp.VRand() * .7f + FVector(0, 0, -.6f) + (Pts[I0 + 1] - Pts[I0]).GetSafeNormal() * .3f).GetSafeNormal();
            LeafCard(Ivy, P, Dir, Hint, Rp.FRandRange(6.f, 10.f), Rp.FRandRange(3.f, 4.5f), Rp.FRand() < .4f ? IvyDark : IvyCol);
        }
    };
    // A bramble cane from B0 arching out along Dh, thorned, now and then a leaf or berries.
    auto Cane = [&](const FVector& B0, const FVector& Dh, float Reach, float Hgt, float R0)
    {
        const FVector Pts[] = {B0, B0 + Dh * Reach * .25f + FVector(0, 0, Hgt * .85f), B0 + Dh * Reach * .65f + FVector(0, 0, Hgt), B0 + Dh * Reach + FVector(0, 0, Hgt * .35f), B0 + Dh * Reach * 1.12f + FVector(0, 0, -4.f)};
        Canes.Pipe(Pts, R0, R0 * .4f, 5, 2, CaneCol, Rp.FRand() * 9.f);
        for (int32 T = 0; T < 5; ++T)
        {
            const float U = Rp.FRandRange(.2f, 3.6f); const int32 I0 = int32(U); const FVector Pp = FMath::Lerp(Pts[I0], Pts[I0 + 1], U - I0);
            FVector O = Rp.VRand(); O.Z = FMath::Abs(O.Z) * .6f; Thorn(Bits, Pp, O.GetSafeNormal(), Rp.FRandRange(4.f, 7.f), ThornCol);
        }
        if (Rp.FRand() < .5f) LeafCard(Bits, Pts[1 + Rp.RandRange(0, 2)], (Dh + FVector(0, 0, .5f) + Rp.VRand() * .4f).GetSafeNormal(), FVector::UpVector, Rp.FRandRange(7.f, 11.f), 3.5f, BLeaf);
        if (Rp.FRand() < .14f) { const FVector Bp = Pts[3] + FVector(0, 0, 3.f); for (const FVector& O : {FVector(1.2f, 0, 0), FVector(-.6f, 1.f, 0), FVector(-.6f, -1.f, 0), FVector(0, 0, 1.2f)}) Thorn(Bits, Bp, O.GetSafeNormal(), 2.2f, BerryCol); }
    };
    // A bed of thorns across the corridor between S0 and S1 (the maze's density).
    auto Bed = [&](const FeyDeep::FCrossing& C, float S0, float S1)
    {
        const int32 Nc = FMath::RoundToInt((S1 - S0) * (2.f * C.HalfWidth) / 650.f);
        for (int32 K = 0; K < Nc; ++K)
        {
            const float S = Rp.FRandRange(S0 + 8.f, S1 - 8.f), X = Rp.FRandRange(-C.HalfWidth + 6.f, C.HalfWidth - 6.f);
            const float Ang = Rp.FRandRange(0.f, 2 * PI);
            Cane(G3(C.At(S, X), -3.f), FVector(FMath::Cos(Ang), FMath::Sin(Ang), 0.f), Rp.FRandRange(28.f, 62.f), Rp.FRandRange(16.f, 40.f), 2.4f);
        }
    };
    // A collision slab along a path piece (hidden), WallTall high.
    auto Slab = [&](const FVector2D& A, const FVector2D& B, float Half)
    {
        const FVector2D M = (A + B) * .5f; const float Len = static_cast<float>(FVector2D::Distance(A, B));
        const float Z = FMath::Min(Ground(A), Ground(B)) - 60.f;
        Walls.Box(FVector(M.X, M.Y, Z + (FeyDeep::WallTall + 60.f) * .5f), FVector(Len * .5f + 15.f, Half, (FeyDeep::WallTall + 60.f) * .5f), FMath::RadiansToDegrees(FMath::Atan2(B.Y - A.Y, B.X - A.X)), FColor::White);
    };
    int32 Grips = 0, Pieces = 0;
    // (the grips are the world's: added once per world for each wood, however often it is loaded again)
    static TWeakObjectPtr<UWorld> GripsFor[2];
    const int32 Wi = District == FeyMap::DenseWood1 ? 0 : 1; const bool bGrips = GripsFor[Wi].Get() != GetWorld(); GripsFor[Wi] = GetWorld();
    auto AddGrip = [&](const FVector& Local, const FVector& Along) { ++Grips; if (!bGrips) return; FChuckSwingGrip Gr; Gr.Grip = FeyWorld(Local); Gr.Along = Along; AddChuckSwingGrip(Gr); };
    // A great root lying along the path from S0 to S1, its face at X (toward the path's middle) and filling out to the path's
    // wall: strands stacked and winding, mossed; its collision a flat face for the wall run, up to WallTall.
    auto RootMass = [&](const FeyDeep::FCrossing& C, float S0, float S1, float Face, float Side)
    {
        const float Out = FeyDeep::CorridorHalf + 30.f;
        const FVector2D M = C.At((S0 + S1) * .5f, Side * (Face + Out) * .5f);
        Walls.Box(FVector(M.X, M.Y, Ground(M) + FeyDeep::WallTall * .5f - 40.f), FVector((S1 - S0) * .5f, (Out - Face) * .5f, FeyDeep::WallTall * .5f + 40.f), FMath::RadiansToDegrees(FMath::Atan2(C.Along.Y, C.Along.X)), FColor::White);
        const float Hs[] = {35.f, 95.f, 150.f, 205.f, 255.f}, Rs[] = {52.f, 48.f, 42.f, 36.f, 28.f};
        for (int32 K = 0; K < 5; ++K)
        {
            TArray<FVector> Pts; const float Ph = Rp.FRandRange(0.f, 6.f), Lift = K == 4 ? 0.f : 1.f;
            for (float S = S0 - 60.f; S <= S1 + 61.f; S += 60.f)
            {
                const float End = FMath::Min(S - (S0 - 60.f), (S1 + 60.f) - S) / 160.f;   // (diving into the ground at its ends)
                const float H = FMath::Lerp(-30.f, Hs[K] + 14.f * FMath::Sin(S / 110.f + Ph), FMath::Clamp(End, 0.f, 1.f) * Lift + (1.f - Lift) * FMath::Clamp(End * .6f, 0.f, 1.f));
                Pts.Add(G3(C.At(S, Side * (Face + Rs[K] - 6.f + 10.f * FMath::Sin(S / 170.f + Ph * 2.f) + K * 6.f)), H));
            }
            Roots.Pipe(Pts, Rs[K], Rs[K] * .85f, 10, 2, MossWood, Rp.FRand() * 9.f);
        }
    };
    for (const FeyDeep::FCrossing& C : FeyDeep::Crossings())
    {
        if (C.D != District) continue;
        GroundD = C.D; ++Pieces;
        const FVector Along3(C.Along.X, C.Along.Y, 0.f);
        if (C.Kind == FeyDeep::Roots || C.Kind == FeyDeep::Thorns)
        {
            // Its cheeks: the corridor narrower than the path, walled either side out to the path's own walls.
            TArray<TArray<FVector2D>> Pieces2;
            for (const float Side : {-1.f, 1.f})
            {
                TArray<FVector2D> Ck;
                for (int32 K = 0; K <= 8; ++K) Ck.Add(C.At(FMath::Lerp(-C.HalfLen, C.HalfLen, K / 8.f), Side * (C.HalfWidth + FeyDeep::WallHalf)));
                Pieces2.Add(Ck);
            }
            for (const TArray<FVector2D>& Pc : Pieces2) for (int32 I = 0; I + 1 < Pc.Num(); ++I) Slab(Pc[I], Pc[I + 1], FeyDeep::WallHalf);
            if (C.Kind == FeyDeep::Roots)
            {
                for (const float Side : {-1.f, 1.f}) RootMass(C, -C.HalfLen, C.HalfLen, C.HalfWidth, Side);
                // The corridor: a root to vault at each end (waist high to him), the strip of thorns to leap between them.
                for (const float Sv : {-FeyDeep::VaultAt, FeyDeep::VaultAt})
                {
                    TArray<FVector> Pts;
                    for (int32 K = -1; K <= 7; ++K) { const float X = FMath::Lerp(-C.HalfWidth - 60.f, C.HalfWidth + 60.f, K / 6.f); Pts.Add(G3(C.At(Sv + 6.f * FMath::Sin(K * 1.1f), X), FeyDeep::VaultR + 2.f)); }
                    Roots.Pipe(Pts, FeyDeep::VaultR + 1.f, FeyDeep::VaultR, 10, 2, MossWood, Rp.FRand() * 9.f);
                    const FVector2D M = C.At(Sv, 0.f);
                    Walls.Box(FVector(M.X, M.Y, Ground(M) + FeyDeep::VaultR), FVector(FeyDeep::VaultR, C.HalfWidth + 10.f, FeyDeep::VaultR + 1.f), FMath::RadiansToDegrees(FMath::Atan2(C.Along.Y, C.Along.X)), FColor::White);
                }
                Bed(C, C.Bed0, C.Bed1);
            }
            else
            {
                // A thicket of brambles along each cheek: canes arching out of a mossy bank of roots and over it (the Deepwood's dark
                // hedge cores read as black blocks in the dense woods' light).
                for (const float Side : {-1.f, 1.f}) RootMass(C, -C.HalfLen, C.HalfLen, C.HalfWidth, Side);
                for (const TArray<FVector2D>& Pc : Pieces2)
                    for (int32 I = 0; I + 1 < Pc.Num(); ++I)
                    {
                        const FVector2D A = Pc[I], B = Pc[I + 1], Tn = (B - A).GetSafeNormal(), Lt(-Tn.Y, Tn.X);
                        const float Len = static_cast<float>(FVector2D::Distance(A, B));
                        for (float U = 0.f; U < Len; U += 18.f)
                            for (const float Sd : {-1.f, 1.f})
                            {
                                const FVector2D Bp = A + Tn * (U + Rp.FRandRange(0.f, 16.f)) + Lt * Sd * Rp.FRandRange(0.f, 45.f);
                                const FVector Dh = (FVector(Lt.X, Lt.Y, 0.f) * Sd * Rp.FRandRange(.3f, 1.f) + FVector(Tn.X, Tn.Y, 0.f) * Rp.FRandRange(-.8f, .8f)).GetSafeNormal();
                                const float Tall = FMath::Pow(Rp.FRand(), .7f) * 270.f + 30.f;
                                Cane(G3(Bp, -4.f), Dh, Rp.FRandRange(50.f, 70.f) + Tall * .35f, Tall, Rp.FRandRange(2.f, 3.6f));
                            }
                    }
                Bed(C, C.Bed0, C.Bed1);
                TArray<FVector> Crowns;
                for (int32 K = 0; K < FeyDeep::Hoops; ++K)
                {
                    const float S = (K - (FeyDeep::Hoops - 1) * .5f) * FeyMap::HoopStep; TArray<FVector> Pts;
                    const float Span = C.HalfWidth - 10.f;
                    for (int32 J = 0; J <= 10; ++J) { const float U = J / 10.f * 2.f - 1.f; Pts.Add(G3(C.At(S, U * Span), -6.f + (FeyMap::GripUp + 6.f) * FMath::Sqrt(FMath::Max(0.f, 1.f - U * U)))); }
                    Lath.Pipe(Pts, 3.4f, 3.4f, 7, 3, WoodCol, K * 3.1f);
                    Crowns.Add(G3(C.At(S, 0.f), FeyMap::GripUp));
                    IvyStem(Pts, Along3, 36);
                    for (const float Xs : {-.68f, -.42f, .45f, .72f})
                    {
                        const FVector Top = G3(C.At(S, Xs * Span), (FeyMap::GripUp + 6.f) * FMath::Sqrt(1.f - Xs * Xs) - 6.f);
                        const FVector Hs[] = {Top, Top + FVector(0, 0, -12.f) + Along3 * 3.f, Top + FVector(0, 0, -26.f) - Along3 * 2.f, Top + FVector(0, 0, -38.f)};
                        IvyStem(Hs, Along3, 8);
                    }
                    AddGrip(Crowns.Last(), Along3);
                }
                for (int32 K = 0; K + 1 < Crowns.Num(); ++K)
                    for (const float Xs : {-34.f, 30.f})
                    {
                        const float Sa = (K - (FeyDeep::Hoops - 1) * .5f) * FeyMap::HoopStep; const float Span = C.HalfWidth - 10.f; const float U = Xs / Span, Zc = (FeyMap::GripUp + 6.f) * FMath::Sqrt(1.f - U * U) - 6.f;
                        const FVector Gs[] = {G3(C.At(Sa, Xs), Zc), G3(C.At(Sa + FeyMap::HoopStep * .5f, Xs * 1.1f), Zc - 16.f), G3(C.At(Sa + FeyMap::HoopStep, Xs), Zc)};
                        IvyStem(Gs, FVector::UpVector, 14);
                    }
            }
        }
        else if (C.Kind == FeyDeep::Overhead)
        {
            // (2026-11-29) The field of great roots: each rises out of the ground beyond the path, thick and flared, splits a
            // smaller root or two off into the ground, runs level along its crest at GripUp (gnarled, a little winding, mossed on
            // top, thin rootlets and moss hanging from it) and goes down into the ground on the far side. Grips every GripGap
            // along every crest (FeyDeep::Crossings).
            Bed(C, C.Bed0, C.Bed1);
            for (const FeyDeep::FCrossing::FRootLine& Rl : C.RootLines)
            {
                const FVector2D Sd(-Rl.Dir.Y, Rl.Dir.X); const float Ph = Rp.FRandRange(0.f, 6.f), Reach = Rl.Hs + Rl.Rg;
                const float Rc = Rl.bRib ? Rp.FRandRange(10.f, 12.f) : Rp.FRandRange(9.f, 10.5f), Rb = Rc * Rp.FRandRange(2.f, 2.4f);
                auto Wander = [&](float U) { const float Out = FMath::Clamp((FMath::Abs(U) - Rl.Hs) / Rl.Rg, 0.f, 1.f); return (Rl.bRib ? 9.f : 4.f) * FMath::Sin(U / 130.f + Ph) + (3.f + 14.f * Out) * FMath::Sin(U / 70.f + Ph * 1.7f) + 5.f * Out * FMath::Sin(U / 37.f + Ph * 2.f); };
                auto Height = [&](float U)
                {
                    const float Au = FMath::Abs(U);
                    if (Au <= Rl.Hs) return FeyMap::GripUp + 2.5f * FMath::Sin(U / 60.f + Ph);   // (level enough that every grip on it holds)
                    const float T = FMath::Clamp((Au - Rl.Hs) / Rl.Rg, 0.f, 1.f);
                    return FeyMap::GripUp * FMath::Pow(FMath::Cos(T * PI * .5f), 1.25f) - 28.f * T * T;
                };
                auto Pt = [&](float U) { const FVector2D Q = Rl.C + Rl.Dir * U + Sd * Wander(U); return G3(Q, Height(U)); };
                // the crest, and the two ends down into the ground (thickening as they go)
                TArray<FVector> Crest; for (float U = -Rl.Hs - 30.f; U <= Rl.Hs + 30.5f; U += 30.f) Crest.Add(Pt(U));
                Roots.Pipe(Crest, Rc, Rc * Rp.FRandRange(.9f, 1.05f), 10, 2, MossWood, Rp.FRand() * 9.f);
                for (const float E : {-1.f, 1.f})
                {
                    TArray<FVector> Leg; for (float U = Rl.Hs - 30.f; U <= Reach + 30.5f; U += 26.f) Leg.Add(Pt(E * U));
                    Roots.Pipe(Leg, Rc * 1.02f, Rb, 11, 2, MossWood, Rp.FRand() * 9.f);
                    // one or two smaller roots splitting off it low down, out and into the ground
                    for (int32 B = Rp.RandRange(1, 2); B > 0; --B)
                    {
                        const float Ub = E * (Rl.Hs + Rl.Rg * Rp.FRandRange(.45f, .7f)); const FVector P0 = Pt(Ub);
                        const float Ang = Rp.FRandRange(25.f, 55.f) * (B % 2 ? 1.f : -1.f);
                        const FVector2D Dd = FVector2D(FVector(Rl.Dir * E, 0.f).RotateAngleAxis(Ang, FVector::UpVector));
                        const FVector2D Q1 = FVector2D(P0) + Dd * Rp.FRandRange(60.f, 90.f), Q2 = FVector2D(P0) + Dd * Rp.FRandRange(120.f, 170.f);
                        const FVector Br[] = {P0, G3(Q1, (P0.Z - Ground(FVector2D(P0))) * .45f), G3(Q2, -18.f)};
                        Roots.Pipe(Br, Rc * .75f, Rc * .45f, 8, 3, MossWood, Rp.FRand() * 9.f);
                    }
                }
                // moss along the crest's top and hanging from it; thin rootlets hanging down
                for (float U = -Rl.Hs; U <= Rl.Hs; U += Rp.FRandRange(14.f, 26.f))
                {
                    const FVector Top = Pt(U) + FVector(0, 0, Rc * .8f);
                    for (int32 M = 0; M < 2; ++M)
                        LeafCard(Ivy, Top + FVector(Sd * Rp.FRandRange(-5.f, 5.f), 0.f), (FVector(Rp.FRandRange(-1.f, 1.f), Rp.FRandRange(-1.f, 1.f), Rp.FRandRange(.2f, .9f))).GetSafeNormal(), FVector::UpVector, Rp.FRandRange(6.f, 10.f), Rp.FRandRange(3.f, 5.f), Rp.FRand() < .5f ? IvyDark : IvyCol);
                    if (Rp.FRand() < .3f)   // a beard of moss
                    {
                        const FVector Hang = Pt(U) + FVector(Sd * Rc * (Rp.FRand() < .5f ? -.6f : .6f), -Rc * .4f);
                        LeafCard(Ivy, Hang, FVector(0, 0, -1), FVector(Rl.Dir, 0.f), Rp.FRandRange(14.f, 30.f), Rp.FRandRange(2.5f, 4.f), IvyDark);
                    }
                    if (Rp.FRand() < .22f)   // a rootlet
                    {
                        const FVector R0 = Pt(U) - FVector(0, 0, Rc * .7f); const float Ln = Rp.FRandRange(16.f, 42.f);
                        const FVector Rt[] = {R0, R0 + FVector(Sd * Rp.FRandRange(-6.f, 6.f), -Ln * .5f), R0 + FVector(Rl.Dir * Rp.FRandRange(-8.f, 8.f) + Sd * Rp.FRandRange(-8.f, 8.f), -Ln)};
                        Lath.Pipe(Rt, 1.4f, .45f, 4, 2, MossWood, Rp.FRand() * 9.f);
                    }
                }
            }
            for (int32 G = 0; G < C.GripPts.Num(); ++G) AddGrip(C.GripPts[G], FVector(C.GripAlong[G], 0.f));
        }
        else if (C.Kind == FeyDeep::RootWall)
        {
            RootMass(C, -C.HalfLen, C.HalfLen - 80.f, FeyDeep::WallFace, C.Side);
            Bed(C, C.Bed0, C.Bed1);
        }
        else if (C.Kind == FeyDeep::WallPair)
        {
            for (const float Side : {-1.f, 1.f}) RootMass(C, -C.HalfLen, C.HalfLen, FeyDeep::PairFace, Side);
            Bed(C, C.Bed0, C.Bed1);
        }
        else   // loose roots across the path, low enough for his speed vault
            for (const float Sv : C.Rolls)
            {
                const float R0 = FeyDeep::LooseR * Rp.FRandRange(.85f, 1.1f); TArray<FVector> Pts;
                for (int32 K = -1; K <= 7; ++K) { const float X = FMath::Lerp(-C.HalfWidth - 120.f, C.HalfWidth + 120.f, K / 6.f); Pts.Add(G3(C.At(Sv + 14.f * FMath::Sin(K * 1.3f + Sv), X), R0 - 2.f)); }
                Roots.Pipe(Pts, R0, R0 * .9f, 10, 2, MossWood, Rp.FRand() * 9.f);
                const FVector2D M = C.At(Sv, 0.f);
                Walls.Box(FVector(M.X, M.Y, Ground(M) + R0 - 2.f), FVector(R0, C.HalfWidth + 10.f, R0), FMath::RadiansToDegrees(FMath::Atan2(C.Along.Y, C.Along.X)), FColor::White);
            }
        ++Built;
    }
    // (the surfaces are made in local coordinates; this actor stands at the Feywild's origin)
    Emit(Walls, nullptr, true, false, false);
    Emit(Roots, MRoot, false, true, true, true);
    Emit(Hedge, MHedge, false, true, true, true);
    Emit(Canes, MRoot, false, true, false);
    Emit(Lath, MRoot, false, true, true, true);
    Emit(Bits, MPlant, false, true, false);
    Emit(Ivy, MPlant, false, true, false);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIALS_BUILT district=%s pieces=%d grips=%d new_grips=%d wall_tris=%d root_verts=%d hedge_verts=%d cane_verts=%d"), FeyMap::District(District).Name, Pieces, Grips, bGrips ? 1 : 0, Walls.T.Num() / 3, Roots.V.Num(), Hedge.V.Num(), Canes.V.Num());
}

void AFeyDeepCrossings::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Clock += DeltaSeconds;
    // Thorns, as in the maze: on the ground among them each 1.6 s costs a Sanity point and a stumble back (the slowing is
    // FeyGroundSpeedScale's). (2026-11-28, the plan: no player may be stuck in the dense woods) Here they never take his last
    // point: walked straight through, a bed costs Sanity but always lets him out on the far side.
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Chuck || Clock < NextPrick || !Chuck->GetCharacterMovement()->IsMovingOnGround()) return;
    const FVector Feet = FeyLocal(Chuck->GetActorLocation()) - FVector(0, 0, Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    if (FeyMap::DistrictAt(Feet.X, Feet.Y) != District || !FeyDeep::InThorns(Feet) || Chuck->GetSanity() <= 1) return;   // (only the wood he is in pricks)
    const FVector V = Chuck->GetVelocity().GetSafeNormal2D();
    if (Chuck->TakeBite(Chuck->GetActorLocation() + (V.IsNearlyZero() ? Chuck->GetActorForwardVector() : V) * 60.f, 1, true, false))
    { ++Pricks; NextPrick = Clock + 1.6f; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_PRICK sanity=%d"), Chuck->GetSanity()); }
}
