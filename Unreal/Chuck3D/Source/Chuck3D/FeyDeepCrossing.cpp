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
    TArray<FeyDeep::FTree> GTrees[2];   // (Dense Wood 1, 2)
    float SegDist(const FVector2D& P, const FVector2D& A, const FVector2D& B) { return static_cast<float>(FVector2D::Distance(P, FMath::ClosestPointOnSegment2D(P, A, B))); }

    // (2026-12-02, the user: natural trees crowding the path, their roots sticking up at a height he can swing along) A great
    // root out of tree T's trunk, through Q at the path's middle and on across the path into the ground beyond it. A high one
    // (an overhead row) leaves the trunk well up its flare and falls in a long sweep: over the path from GripUp + 8 at the near
    // edge to GripUp - 8 at the far, then down into the ground past it, thickening as it goes in. A low one comes down to the
    // ground before the path and lies across it at LowR, half sunk, for the vault. Its line wanders a little as it goes.
    FeyDeep::FCrossing::FArc MakeArc(const FeyDeep::FCrossing& C, const FeyDeep::FTree& T, const FVector2D& Q, bool bLow, float LowR, FRandomStream& Rs)
    {
        using namespace FeyDeep;
        FCrossing::FArc A; A.bLow = bLow;
        const FVector2D Dir = (Q - T.At).GetSafeNormal(), Sd(-Dir.Y, Dir.X);
        const float Xt = C.X(T.At), Sg = Xt > 0.f ? 1.f : -1.f, Dx = static_cast<float>(FVector2D::DotProduct(Dir, C.Perp()));
        auto UAtX = [&](float X) { return (X - Xt) / Dx; };
        const float Zs = bLow ? Rs.FRandRange(115.f, 150.f) : Rs.FRandRange(165.f, 195.f), U0 = TrunkRadius(Zs) * T.S * .7f;
        const float UNear = UAtX(Sg * CorridorHalf), UFar = UAtX(-Sg * CorridorHalf), UEnd = UAtX(-Sg * (CorridorHalf + Rs.FRandRange(160.f, 240.f)));
        const float NearB = UAtX(Sg * (CorridorHalf + 70.f)), FarB = UAtX(-Sg * (CorridorHalf + 70.f));
        const float Ph = Rs.FRandRange(0.f, 6.28f), Wa = Rs.FRandRange(10.f, 20.f), Gu = FeyMap::GripUp;
        // (2026-12-02, first stills: they read as straight poles) A bend in plan across its whole length, a hump between the
        // trunk and the path, an undulation over it, knots along it.
        const float Uq = static_cast<float>(FVector2D::Distance(Q, T.At));
        const float Bend = Rs.FRandRange(30.f, 65.f) * (Rs.FRand() < .5f ? 1.f : -1.f), Hump = Rs.FRandRange(18.f, 42.f), Ph2 = Rs.FRandRange(0.f, 6.28f);
        for (float U = U0; U <= UEnd + .5f; U += 20.f)
        {
            const float Wt = FMath::SmoothStep(0.f, 1.f, FMath::Clamp((U - U0) / 330.f, 0.f, 1.f));
            // (all of it less its value at Q, so the root still crosses the path's middle at Q: the rows keep their spacing)
            auto Off = [&](float Uu) { return Bend * FMath::Sin(PI * (Uu - U0) / FMath::Max(UEnd - U0, 1.f)) + Wa * FMath::Sin(Uu / 150.f + Ph) + 5.f * FMath::Sin(Uu / 47.f + Ph * 2.f); };
            const FVector2D P = T.At + Dir * U + Sd * (Wt * (Off(U) - Off(Uq)));
            const float Knot = 1.f + .12f * FMath::Sin(U / 45.f + Ph2) + .07f * FMath::Sin(U / 17.f + Ph);
            float H, R;
            if (!bLow)
            {
                if (U < UNear) { const float Tt = (U - U0) / (UNear - U0); H = Gu + 8.f + (Zs - Gu - 8.f) * FMath::Pow(1.f - Tt, 1.7f) + Hump * FMath::Sin(PI * Tt) * (1.f - Tt * .3f); R = FMath::Lerp(50.f * T.S, 19.f, FMath::Pow(Tt, .45f)); }
                else if (U < UFar) { const float Tt = (U - UNear) / (UFar - UNear); H = Gu + 8.f - 16.f * Tt + 4.f * FMath::Sin(Tt * 2.f * PI + Ph2); R = FMath::Lerp(19.f, 15.f, Tt); }
                else { const float Tt = FMath::Clamp((U - UFar) / (UEnd - UFar), 0.f, 1.f); H = (Gu - 8.f) * FMath::Pow(FMath::Cos(Tt * PI * .5f), 1.25f) - 40.f * Tt * Tt; R = FMath::Lerp(15.f, 22.f, Tt); }
                R *= Knot;
            }
            else
            {
                if (U < NearB) { const float Tt = (U - U0) / (NearB - U0); H = LowR - 2.f + (Zs - LowR + 2.f) * FMath::Pow(1.f - Tt, 1.5f) + Hump * .6f * FMath::Sin(PI * Tt); R = FMath::Lerp(42.f * T.S, LowR, FMath::Pow(Tt, .5f)) * Knot; }
                else if (U < FarB) { H = LowR - 2.f + 2.f * FMath::Sin(U / 80.f + Ph); R = LowR; }
                else { const float Tt = FMath::Clamp((U - FarB) / (UEnd - FarB), 0.f, 1.f); H = (LowR - 2.f) * (1.f - Tt) - LowR * 1.4f * Tt * Tt; R = LowR * (1.f + .2f * Tt) * Knot; }
            }
            A.Pts.Add(FVector(P.X, P.Y, Ground(P) + H)); A.R.Add(R);
        }
        return A;
    }
}

float FeyDeep::TrunkRadius(float Z)
{
    // (build_feywild_kit.py oak(): radii lerp(165, 78, smooth(0, 1, t)) * (1 + .22 * smooth(.3, 0, t)) over t = (z + 40) / 800)
    const float T = FMath::Clamp((Z + 40.f) / 800.f, 0.f, 1.f);
    return FMath::Lerp(165.f, 78.f, FMath::SmoothStep(0.f, 1.f, T)) * (1.f + .22f * (1.f - FMath::SmoothStep(0.f, .3f, T)));
}

const TArray<FeyDeep::FTree>& FeyDeep::Trees(int32 District)
{
    Crossings();
    static const TArray<FTree> None;
    return District == FeyMap::DenseWood1 ? GTrees[0] : District == FeyMap::DenseWood2 ? GTrees[1] : None;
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
            TArray<FTree>& Trees = GTrees[D == FeyMap::DenseWood1 ? 0 : 1];
            // (2026-12-02) A trial tree beside the path: on side Side (+1 left of Along) of piece C, near S along it, its trunk Dt
            // out; the other side or a little along if that is too near the path elsewhere (a bend) or another trial tree.
            auto PlaceTree = [&](const FCrossing& Cc, float Sw, float Side, float Dt, FTree& Out)
            {
                for (int32 Try = 0; Try < 12; ++Try)
                {
                    const float Sd2 = (Try % 2 ? -Side : Side), Sx = Sw + (Try / 2) * (Try / 2 % 2 ? 90.f : -90.f);
                    const FVector2D At = Cc.At(Sx, Sd2 * Dt);
                    bool bOk = true;
                    for (int32 I = 0; I + 1 < Route.Num() && bOk; ++I) bOk = SegDist(At, Route[I], Route[I + 1]) > Dt - 60.f;
                    for (const FTree& O : Trees) bOk &= FVector2D::Distance(O.At, At) > 520.f;
                    if (!bOk) continue;
                    Out.At = At; Out.S = Rs.FRandRange(1.f, 1.12f); Out.Yaw = Rs.FRandRange(0.f, 360.f); Out.Kind = Rs.RandRange(0, 1);
                    Trees.Add(Out); UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_TREE district=%s at=%.0f,%.0f s=%.2f"), FeyMap::District(D).Name, At.X, At.Y, Out.S); return true;
                }
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_TREE_SQUEEZED district=%s at=%.0f,%.0f"), FeyMap::District(D).Name, Cc.Centre.X, Cc.Centre.Y);
                Out.At = Cc.At(Sw, Side * Dt); Out.S = 1.f; Out.Yaw = 0.f; Out.Kind = 0; Trees.Add(Out); return false;
            };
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
                    // (2026-12-02, the user: natural trees crowding the path, their roots up at a height to swing along) The field:
                    // trees beside the path on alternate sides, each sending two or three great roots out across it in a fan, so
                    // they cross the path's middle RowGap apart (RowS) and go down into the ground beyond. Grips every GripGap along
                    // each root where it is over the path and at his reach (FeyMap::GripUp +- 9 cm); where two meet, one grip.
                    // Laid again (another draw) until a chain of grips runs from dry ground before the thorns to dry ground after.
                    const int32 N = C.Grips; const int32 Tree0 = Trees.Num();
                    for (int32 Attempt = 0; Attempt < 6; ++Attempt)
                    {
                        Trees.SetNum(Tree0); C.RowS.Reset(); C.Arcs.Reset(); C.GripPts.Reset(); C.GripAlong.Reset();
                        for (int32 K = 0; K < N; ++K) C.RowS.Add((K - (N - 1) * .5f) * RowGap + (K == 0 || K == N - 1 ? 0.f : Rs.FRandRange(-12.f, 12.f)));
                        TArray<int32> Groups; for (int32 Left = N; Left > 0;) { const int32 G = Left == 3 || (Left % 2 == 1 && Groups.Num() == 0) ? 3 : FMath::Min(2, Left); Groups.Add(G); Left -= G; }
                        float Side = Rs.FRand() < .5f ? 1.f : -1.f; int32 Row = 0;
                        for (const int32 G : Groups)
                        {
                            float Sm = 0.f; for (int32 K = 0; K < G; ++K) Sm += C.RowS[Row + K]; Sm /= G;
                            FTree T; PlaceTree(C, Sm + Rs.FRandRange(-120.f, 120.f), Side, Rs.FRandRange(700.f, 760.f), T);
                            for (int32 K = 0; K < G; ++K) C.Arcs.Add(MakeArc(C, T, C.At(C.RowS[Row + K], 0.f), false, 0.f, Rs));
                            Row += G; Side = -Side;
                        }
                        for (const FCrossing::FArc& A : C.Arcs)
                        {
                            float Since = 1e9f;
                            for (int32 I = 0; I < A.Pts.Num(); ++I)
                            {
                                const FVector2D Q(A.Pts[I]); const float H = static_cast<float>(A.Pts[I].Z) - Ground(Q);
                                if (I > 0) Since += static_cast<float>(FVector::Dist(A.Pts[I], A.Pts[I - 1]));
                                if (FMath::Abs(C.X(Q)) > CorridorHalf + 20.f || FMath::Abs(H - FeyMap::GripUp) > 9.f || Since < GripGap) continue;
                                Since = 0.f;
                                bool bNear = false; for (const FVector& P : C.GripPts) bNear |= FVector2D::Distance(FVector2D(P), Q) < 55.f;
                                if (bNear) continue;
                                const FVector2D Tn = FVector2D(A.Pts[FMath::Min(I + 1, A.Pts.Num() - 1)] - A.Pts[FMath::Max(I - 1, 0)]).GetSafeNormal();
                                FVector2D Sw(-Tn.Y, Tn.X); if (FVector2D::DotProduct(Sw, C.Along) < 0.f) Sw = -Sw;
                                C.GripPts.Add(A.Pts[I]); C.GripAlong.Add(Sw);
                            }
                        }
                        // the chain: from a grip over dry ground before the bed to one over dry ground after it, hops 40-200 cm
                        TArray<int32> Open; TArray<bool> Seen; Seen.Init(false, C.GripPts.Num()); bool bChain = false;
                        for (int32 I = 0; I < C.GripPts.Num(); ++I) if (C.S(FVector2D(C.GripPts[I])) < C.Bed0 + 40.f) { Open.Add(I); Seen[I] = true; }
                        while (Open.Num() && !bChain)
                        {
                            const int32 I = Open.Pop(); bChain |= C.S(FVector2D(C.GripPts[I])) > C.Bed1 - 40.f;
                            for (int32 J = 0; J < C.GripPts.Num(); ++J)
                            {
                                const float Dd = static_cast<float>(FVector::Dist2D(C.GripPts[I], C.GripPts[J]));
                                if (!Seen[J] && Dd > 40.f && Dd < 200.f) { Seen[J] = true; Open.Add(J); }
                            }
                        }
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_FIELD_LAID district=%s attempt=%d trees=%d roots=%d grips=%d chain=%d"), FeyMap::District(D).Name, Attempt, Groups.Num(), C.Arcs.Num(), C.GripPts.Num(), bChain ? 1 : 0);
                        if (bChain) break;
                    }
                }
                else if (C.Kind == Loose)
                {
                    // (2026-12-02) Each a great root of a tree beside the path, down to the ground before it and lying across it.
                    float Side = Rs.FRand() < .5f ? 1.f : -1.f;
                    for (const float Sv : C.Rolls)
                    {
                        FTree T; PlaceTree(C, Sv + Rs.FRandRange(-150.f, 150.f), Side, Rs.FRandRange(700.f, 760.f), T);
                        C.Arcs.Add(MakeArc(C, T, C.At(Sv, 0.f), true, LooseR * Rs.FRandRange(.9f, 1.1f), Rs)); Side = -Side;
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
    FMapSurf Walls, Roots, Logs, Wood, Ends, Canes, Bits, Hedge, Lath, Ivy;   // (Ends: the logs' and boughs' cut ends, their rings, 2026-12-02)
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
    // (2026-12-02, the user: no unnatural root walls; large logs and big trees' roots that are really there) A fallen tree lying
    // along the path from S0 to S1, its side toward the path's middle at Face: a great mossy log (radius LogR, sunk a little into
    // the ground), its root plate torn up at one end (earth, and roots sticking out and hanging), the trunk snapped off at the
    // other in pale splintered wood, a broken bough or two on its far side. Its collision a flat face for the wall run, up to
    // WallTall (the log's flank is upright at his height).
    const FColor Dirt = FLinearColor(.06f, .16f, 0.f, 1.f).ToFColor(false), WoodPale = FLinearColor(0.f, 1.f, 0.f, 1.f).ToFColor(false);
    auto Disc = [&](FMapSurf& Sf, const FVector& Ce, const FVector& Nn, const FVector& Ua, const FVector& Va, float Rad, float Bulge, float Jag, const FColor& Col, float Seed, bool bRings = false)
    {
        // a closed lumpy disc: its face toward Nn bulging out by Bulge, its back flat, the rim jagged by Jag
        // (bRings: UVs laid on its face as the tree-end photo's disc, the bark at the rim; M_FeyTreeEnd)
        TArray<FVector> P, Out; TArray<FColor> Cs; TArray<int32> Tri; TArray<FVector2D> Uv; constexpr int32 Rings = 5, Segs = 22;
        for (int32 Fb = 0; Fb < 2; ++Fb)
            for (int32 I = 0; I <= Rings; ++I)
                for (int32 J = 0; J < Segs; ++J)
                {
                    const float A = 2 * PI * J / Segs, U = float(I) / Rings;
                    const float Rj = Rad * U * (1.f + Jag * FMath::PerlinNoise1D(A * 2.3f + Seed) * U);
                    const float Up = Fb == 0 ? Bulge * (1.f - U * U) + Bulge * .25f * FMath::PerlinNoise2D(FVector2D(FMath::Cos(A) * U * 2.f + Seed, FMath::Sin(A) * U * 2.f)) : -6.f;
                    P.Add(Ce + (Ua * FMath::Cos(A) + Va * FMath::Sin(A)) * Rj + Nn * Up); Out.Add(Fb == 0 ? Nn : -Nn); Cs.Add(Col);
                    const float Ru = FMath::Min(.45f * Rj / FMath::Max(Rad, 1.f), .46f); Uv.Add(FVector2D(.483f + Ru * FMath::Cos(A), .522f - Ru * FMath::Sin(A)));   // (the photo's disc: centre .483,.522, radius about .47)
                }
        auto Ix = [&](int32 Fb, int32 I, int32 J) { return (Fb * (Rings + 1) + I) * Segs + (J % Segs); };
        for (int32 Fb = 0; Fb < 2; ++Fb)
            for (int32 I = 0; I < Rings; ++I)
                for (int32 J = 0; J < Segs; ++J) Tri.Append({Ix(Fb, I, J), Ix(Fb, I + 1, J), Ix(Fb, I + 1, J + 1), Ix(Fb, I, J), Ix(Fb, I + 1, J + 1), Ix(Fb, I, J + 1)});
        for (int32 J = 0; J < Segs; ++J)   // the rim between face and back
        {
            const int32 A0 = Ix(0, Rings, J), A1 = Ix(0, Rings, J + 1), B0 = Ix(1, Rings, J), B1 = Ix(1, Rings, J + 1);
            Tri.Append({A0, B0, B1, A0, B1, A1}); Out[A0] = (Out[A0] + (P[A0] - Ce).GetSafeNormal()).GetSafeNormal();
        }
        Sf.Closed(P, Out, Tri, Cs, bRings ? &Uv : nullptr);
    };
    auto Log = [&](const FeyDeep::FCrossing& C, float S0, float S1, float Face, float Side, bool bPlateStart)
    {
        const float Out = FeyDeep::CorridorHalf + 30.f;
        const FVector2D M = C.At((S0 + S1) * .5f, Side * (Face + Out) * .5f);
        Walls.Box(FVector(M.X, M.Y, Ground(M) + FeyDeep::WallTall * .5f - 40.f), FVector((S1 - S0) * .5f, (Out - Face) * .5f, FeyDeep::WallTall * .5f + 40.f), FMath::RadiansToDegrees(FMath::Atan2(C.Along.Y, C.Along.X)), FColor::White);
        constexpr float LogR = 145.f, Sink = 25.f;
        const float Xc = Side * (Face + LogR), A0 = S0 - 90.f, A1 = S1 + 90.f, Ph = Rp.FRandRange(0.f, 6.f);
        const float G0 = Ground(C.At(A0, Xc)), G1 = Ground(C.At(A1, Xc));
        TArray<FVector> Ax; TArray<float> Rr;
        for (float S = A0; S <= A1 + .5f; S += 25.f)
        {
            const float U = (S - A0) / (A1 - A0);
            Ax.Add(FVector(C.At(S, Xc + Side * 6.f * FMath::Sin(U * PI + Ph)), FMath::Lerp(G0, G1, U) + LogR - Sink));
            Rr.Add(LogR * FMath::Lerp(bPlateStart ? 1.04f : .94f, bPlateStart ? .94f : 1.04f, U));
        }
        Logs.PipeR(Ax, Rr, 28, MossWood, Rp.FRand() * 9.f, .1f);
        const FVector Along3(C.Along.X, C.Along.Y, 0.f), Outw = FVector(C.Perp() * Side, 0.f), Up(0, 0, 1);
        // the root plate, stood up on end, and the snapped end
        for (const bool bPlate : {true, false})
        {
            const bool bStart = bPlate == bPlateStart;
            const FVector End = bStart ? Ax[0] : Ax.Last(), E = bStart ? -Along3 : Along3; const float Re = bStart ? Rr[0] : Rr.Last();
            if (bPlate)
            {
                // (the root ball: a dark core of earth and a mass of roots spreading out from it in its plane, torn and drooping)
                const FVector Pc = End + E * 16.f + Outw * LogR * .3f + Up * 10.f; const float Rc = LogR * 1.05f;
                Disc(Logs, Pc, E, Outw, Up, Rc, 30.f, .3f, Dirt, Rp.FRand() * 9.f);
                for (int32 K = 0; K < 26; ++K)
                {
                    const float A = 2 * PI * K / 26 + Rp.FRandRange(-.12f, .12f); const FVector Rad = Outw * FMath::Cos(A) + Up * FMath::Sin(A);
                    if (FVector::DotProduct(Rad, Outw) < -.55f) continue;   // (nothing out over the path)
                    const FVector B0 = Pc + Rad * Rc * Rp.FRandRange(.35f, .7f) + E * Rp.FRandRange(10.f, 26.f);
                    const float L = Rc * Rp.FRandRange(.55f, 1.15f), Droop = Rp.FRandRange(0.f, .5f);
                    const FVector Pts[] = {B0, B0 + Rad * L * .45f + E * L * .08f, B0 + Rad * L * .8f + E * L * .14f - Up * L * Droop * .3f, B0 + Rad * L + E * L * .1f - Up * L * Droop};
                    Lath.Pipe(Pts, Rp.FRandRange(12.f, 24.f), Rp.FRandRange(2.f, 5.f), 8, 3, K % 3 ? MossWood : Dirt, Rp.FRand() * 9.f);
                }
                for (int32 K = 0; K < 14; ++K)   // fine roots hanging from its face
                {
                    const float A = Rp.FRandRange(0.f, 2 * PI), Rr2 = Rc * FMath::Sqrt(Rp.FRand()) * .9f; const FVector B0 = Pc + (Outw * FMath::Cos(A) + Up * FMath::Sin(A)) * Rr2 + E * 30.f;
                    const float L = Rp.FRandRange(30.f, 80.f); const FVector Pts[] = {B0, B0 + E * 8.f + FVector(0, 0, -L * .5f), B0 + E * 4.f + Rp.VRand() * 8.f + FVector(0, 0, -L)};
                    Lath.Pipe(Pts, 2.2f, .6f, 4, 2, Dirt, Rp.FRand() * 9.f);
                }
            }
            else
            {
                // the break: torn pale wood, rough and jagged, long slivers standing out of it
                Disc(Ends, End - E * 6.f, E, Outw, Up, Re * .99f, 9.f, .22f, WoodPale, Rp.FRand() * 9.f, true);   // (2026-12-02, the user: proper tree rings)
                // (2026-12-02: 7 thick slivers read as a cut end with cones; now many thin ones round the rim, longest where
                // the top tore last, so the outline is ragged)
                const float Tear = Rp.FRandRange(0.f, 2 * PI);
                for (int32 K = 0; K < 22; ++K)
                {
                    const float A = 2 * PI * K / 22 + Rp.FRandRange(-.12f, .12f), Rk = Re * Rp.FRandRange(.6f, 1.f);
                    const FVector B0 = End + (Outw * FMath::Cos(A) + Up * FMath::Sin(A)) * Rk - E * 8.f;
                    const float Near = .5f + .5f * FMath::Cos(A - Tear);   // 1 at the last-torn side
                    const FVector Dd = (E + (Outw * FMath::Cos(A) + Up * FMath::Sin(A)) * .12f + Rp.VRand() * .12f).GetSafeNormal();
                    const float L = Rp.FRandRange(20.f, 45.f) + Near * Near * Rp.FRandRange(30.f, 90.f);
                    const FVector Pts[] = {B0, B0 + Dd * L * .5f + Rp.VRand() * 3.f, B0 + Dd * L};
                    Wood.Pipe(Pts, Rp.FRandRange(4.f, 9.f), .5f, 5, 2, WoodPale, Rp.FRand() * 9.f);
                }
            }
        }
        // a broken bough or two out of its far side (away from the path), up and out
        for (int32 K = 0; K < 2; ++K)
        {
            const int32 I = FMath::Clamp(int32(Ax.Num() * (K ? .68f : .3f)) + Rp.RandRange(-2, 2), 1, Ax.Num() - 2);
            const FVector Dd = (Up * Rp.FRandRange(.5f, .9f) + Outw * Rp.FRandRange(.5f, .9f) + Along3 * Rp.FRandRange(-.4f, .4f)).GetSafeNormal();
            const FVector B0 = Ax[I] + (Up * .55f + Outw * .75f).GetSafeNormal() * Rr[I] * .8f; const float L = Rp.FRandRange(110.f, 190.f);
            const FVector Pts[] = {B0 - Dd * 30.f, B0 + Dd * L * .5f, B0 + Dd * L};
            Logs.Pipe(Pts, 26.f, 15.f, 12, 3, MossWood, Rp.FRand() * 9.f);
            Disc(Ends, B0 + Dd * (L + 1.f), Dd, FVector::CrossProduct(Dd, Along3).GetSafeNormal(), Along3, 15.5f, 2.f, .1f, WoodPale, Rp.FRand() * 9.f, true);
        }
        // moss and a few ferny leaves along its top
        for (int32 I = 0; I < Ax.Num(); ++I)
            for (int32 M2 = 0; M2 < 2; ++M2)
            {
                const float B = Rp.FRandRange(-.75f, .75f); const FVector Nn = (Up * FMath::Cos(B) + Outw * FMath::Sin(B));
                LeafCard(Ivy, Ax[I] + Nn * Rr[I] * .98f + Along3 * Rp.FRandRange(-12.f, 12.f), (Nn * .6f + Rp.VRand() * .5f).GetSafeNormal(), Nn, Rp.FRandRange(7.f, 12.f), Rp.FRandRange(3.f, 5.f), Rp.FRand() < .5f ? IvyDark : IvyCol);
            }
    };
    // (2026-12-02) A great root (FeyDeep::FArc) drawn: its pipe, mossed on top over the path, beards of moss and thin rootlets
    // hanging from it there, and a smaller root splitting off it as it goes into the ground.
    auto DrawArc = [&](const FeyDeep::FCrossing& C, const FeyDeep::FCrossing::FArc& A)
    {
        Roots.PipeR(A.Pts, A.R, A.bLow ? 11 : 12, MossWood, Rp.FRand() * 9.f, .14f);
        const int32 N = A.Pts.Num();
        for (int32 I = 0; I < N; ++I)
        {
            const FVector2D Q(A.Pts[I]); if (FMath::Abs(C.X(Q)) > FeyDeep::CorridorHalf + 60.f) continue;
            const FVector Tn = (A.Pts[FMath::Min(I + 1, N - 1)] - A.Pts[FMath::Max(I - 1, 0)]).GetSafeNormal(), Sd = FVector::CrossProduct(Tn, FVector::UpVector).GetSafeNormal();
            const FVector Top = A.Pts[I] + FVector(0, 0, A.R[I] * .85f);
            LeafCard(Ivy, Top + Sd * Rp.FRandRange(-5.f, 5.f), FVector(Rp.FRandRange(-1.f, 1.f), Rp.FRandRange(-1.f, 1.f), Rp.FRandRange(.2f, .9f)).GetSafeNormal(), FVector::UpVector, Rp.FRandRange(6.f, 10.f), Rp.FRandRange(3.f, 5.f), Rp.FRand() < .5f ? IvyDark : IvyCol);
            if (A.bLow) continue;
            if (Rp.FRand() < .3f) LeafCard(Ivy, A.Pts[I] + Sd * A.R[I] * (Rp.FRand() < .5f ? -.6f : .6f) - FVector(0, 0, A.R[I] * .4f), FVector(0, 0, -1), Tn, Rp.FRandRange(14.f, 30.f), Rp.FRandRange(2.5f, 4.f), IvyDark);
            if (Rp.FRand() < .22f)
            {
                const FVector R0 = A.Pts[I] - FVector(0, 0, A.R[I] * .7f); const float Ln = Rp.FRandRange(16.f, 42.f);
                const FVector Rt[] = {R0, R0 + Sd * Rp.FRandRange(-6.f, 6.f) - FVector(0, 0, Ln * .5f), R0 + Tn * Rp.FRandRange(-8.f, 8.f) + Sd * Rp.FRandRange(-8.f, 8.f) - FVector(0, 0, Ln)};
                Lath.Pipe(Rt, 1.4f, .45f, 4, 2, MossWood, Rp.FRand() * 9.f);
            }
        }
        // a smaller root off it, low on its way into the ground, out and down
        const int32 Ib = FMath::Clamp(N - 1 - FMath::Max(2, N / 9), 1, N - 1); const FVector P0 = A.Pts[Ib];
        const FVector Tn = (A.Pts[N - 1] - A.Pts[Ib - 1]).GetSafeNormal2D(); const float Ang = Rp.FRandRange(30.f, 55.f) * (Rp.FRand() < .5f ? 1.f : -1.f);
        const FVector2D Dd = FVector2D(Tn.RotateAngleAxis(Ang, FVector::UpVector));
        const FVector2D Q1 = FVector2D(P0) + Dd * Rp.FRandRange(50.f, 80.f), Q2 = FVector2D(P0) + Dd * Rp.FRandRange(110.f, 160.f);
        const FVector Br[] = {P0, G3(Q1, (P0.Z - Ground(FVector2D(P0))) * .45f), G3(Q2, -18.f)};
        Roots.Pipe(Br, A.R[Ib] * .7f, A.R[Ib] * .4f, 8, 3, MossWood, Rp.FRand() * 9.f);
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
                // (2026-12-02) Between two fallen trees.
                for (const float Side : {-1.f, 1.f}) Log(C, -C.HalfLen, C.HalfLen, C.HalfWidth, Side, Side > 0.f);
                // The corridor: a root to vault at each end (waist high to him), the strip of thorns to leap between them. (2026-12-02)
                // Each a great root coming out from under one log, across and in under the other.
                for (const float Sv : {-FeyDeep::VaultAt, FeyDeep::VaultAt})
                {
                    FeyDeep::FCrossing::FArc A; A.bLow = true; const float Ph = Rp.FRandRange(0.f, 6.f);
                    for (float X = -C.HalfWidth - 80.f; X <= C.HalfWidth + 80.5f; X += 20.f)
                    {
                        const float Out = FMath::Clamp((FMath::Abs(X) - C.HalfWidth + 15.f) / 95.f, 0.f, 1.f);
                        A.Pts.Add(G3(C.At(Sv + 9.f * FMath::Sin(X / 90.f + Ph), X), (FeyDeep::VaultR + 2.f) * (1.f - Out) - FeyDeep::VaultR * 1.3f * Out * Out));
                        A.R.Add((FeyDeep::VaultR + 1.f) * (1.f + .25f * Out));
                    }
                    DrawArc(C, A);
                    const FVector2D M = C.At(Sv, 0.f);
                    Walls.Box(FVector(M.X, M.Y, Ground(M) + FeyDeep::VaultR), FVector(FeyDeep::VaultR, C.HalfWidth + 10.f, FeyDeep::VaultR + 1.f), FMath::RadiansToDegrees(FMath::Atan2(C.Along.Y, C.Along.X)), FColor::White);
                }
                Bed(C, C.Bed0, C.Bed1);
            }
            else
            {
                // A thicket of brambles along each cheek: canes arching out of a mossy bank of roots and over it (the Deepwood's dark
                // hedge cores read as black blocks in the dense woods' light).
                for (const float Side : {-1.f, 1.f}) Log(C, -C.HalfLen, C.HalfLen, C.HalfWidth, Side, Side < 0.f);   // (2026-12-02: fallen trees, the brambles at their feet)
                for (const TArray<FVector2D>& Pc : Pieces2)
                    for (int32 I = 0; I + 1 < Pc.Num(); ++I)
                    {
                        const FVector2D A = Pc[I], B = Pc[I + 1], Tn = (B - A).GetSafeNormal(), Lt(-Tn.Y, Tn.X);
                        const float Len = static_cast<float>(FVector2D::Distance(A, B));
                        for (float U = 0.f; U < Len; U += 18.f)
                            for (const float Sd : {-1.f, 1.f})
                            {
                                // (2026-12-02) at the fallen trees' feet, under their bellies, arching out over the path's edge
                                const float Sg = C.X(A) > 0.f ? 1.f : -1.f; const FVector2D In = C.Perp() * -Sg;
                                const FVector2D Bp = A + Tn * (U + Rp.FRandRange(0.f, 16.f)) + In * (FeyDeep::WallHalf - 5.f - Rp.FRandRange(0.f, 24.f));
                                const FVector Dh = (FVector(In.X, In.Y, 0.f) * Rp.FRandRange(.3f, 1.f) + FVector(Tn.X, Tn.Y, 0.f) * Rp.FRandRange(-.8f, .8f)).GetSafeNormal();
                                const float Tall = FMath::Pow(Rp.FRand(), .7f) * 170.f + 30.f;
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
            // (2026-12-02, the user: natural trees, their roots at a height to swing along) The trees beside the path are the
            // district's (FeyMap plants them); their great roots across it are drawn here. Grips along them (FeyDeep::Crossings).
            Bed(C, C.Bed0, C.Bed1);
            for (const FeyDeep::FCrossing::FArc& A : C.Arcs) DrawArc(C, A);
            for (int32 G = 0; G < C.GripPts.Num(); ++G) AddGrip(C.GripPts[G], FVector(C.GripAlong[G], 0.f));
        }
        else if (C.Kind == FeyDeep::RootWall)
        {
            Log(C, -C.HalfLen, C.HalfLen - 80.f, FeyDeep::WallFace, C.Side, Rp.FRand() < .5f);   // (2026-12-02: a fallen tree)
            Bed(C, C.Bed0, C.Bed1);
        }
        else if (C.Kind == FeyDeep::WallPair)
        {
            for (const float Side : {-1.f, 1.f}) Log(C, -C.HalfLen, C.HalfLen, FeyDeep::PairFace, Side, Side > 0.f);   // (2026-12-02: two fallen trees, their root plates at opposite ends)
            Bed(C, C.Bed0, C.Bed1);
        }
        else   // loose roots across the path, low enough for his speed vault: (2026-12-02) great roots of trees beside it
            for (const FeyDeep::FCrossing::FArc& A : C.Arcs)
            {
                DrawArc(C, A);
                for (int32 I = 0; I + 1 < A.Pts.Num(); ++I)   // their collision along them over the path
                {
                    const FVector2D P0(A.Pts[I]), P1(A.Pts[I + 1]), M = (P0 + P1) * .5f;
                    if (FMath::Abs(C.X(M)) > C.HalfWidth + 60.f) continue;
                    const float R0 = A.R[I], Len = static_cast<float>(FVector2D::Distance(P0, P1));
                    Walls.Box(FVector(M.X, M.Y, Ground(M) + R0 - 2.f), FVector(Len * .5f + 4.f, R0, R0), FMath::RadiansToDegrees(FMath::Atan2(P1.Y - P0.Y, P1.X - P0.X)), FColor::White);
                }
            }
        ++Built;
    }
    // (the surfaces are made in local coordinates; this actor stands at the Feywild's origin)
    Emit(Walls, nullptr, true, false, false);
    // (2026-12-02, the user: the brachiation roots still vanish and come back) The roots no longer block the camera: its probe
    // meeting the net of roots overhead pulled the lens in past them and let it out again as he swung, so they popped out of
    // view and back. Instead their material (M_FeyRootFade) thins out where it lies between the camera and him or right at the
    // lens, so a root passing the camera goes see-through rather than vanishing. The fallen logs still block it (the lens
    // must not go inside one).
    UMaterialInterface* MFade = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyRootFade.M_FeyRootFade"));
    if (!MFade) MFade = MRoot;
    UMaterialInterface* MPlank = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyPlank.M_FeyPlank"));
    Emit(Roots, MFade, false, true, true, false);
    Emit(Logs, MFade, false, true, true, true);
    Emit(Wood, MPlank ? MPlank : MRoot, false, true, true, true);
    UMaterialInterface* MEnd = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyTreeEnd.M_FeyTreeEnd"));
    Emit(Ends, MEnd ? MEnd : MPlank ? MPlank : MRoot, false, true, true, true);
    Emit(Hedge, MHedge, false, true, true, true);
    Emit(Canes, MRoot, false, true, false);
    Emit(Lath, MFade, false, true, true, false);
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
