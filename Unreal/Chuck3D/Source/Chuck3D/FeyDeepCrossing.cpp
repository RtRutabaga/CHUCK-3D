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
    // root out of tree T's trunk, through Q at the path's middle. A high one (an overhead row) leaves the trunk well up its flare
    // and falls in a long sweep to swinging height over the path, ending in the air past its middle (2026-12-03; until then it
    // went on into the ground beyond, a bar from tree to tree). A low one comes down to the
    // ground before the path and lies across it at LowR, half sunk, for the vault. Its line wanders a little as it goes.
    FeyDeep::FCrossing::FArc MakeArc(const FeyDeep::FCrossing& C, const FeyDeep::FTree& T, const FVector2D& Q, bool bLow, float LowR, FRandomStream& Rs, float TipGrip = 0.f)
    {
        using namespace FeyDeep;
        FCrossing::FArc A; A.bLow = bLow;
        const FVector2D Dir = (Q - T.At).GetSafeNormal(), Sd(-Dir.Y, Dir.X);
        const float Xt = C.X(T.At), Sg = Xt > 0.f ? 1.f : -1.f, Dx = static_cast<float>(FVector2D::DotProduct(Dir, C.Perp()));
        auto UAtX = [&](float X) { return (X - Xt) / Dx; };
        const float Zs = bLow ? Rs.FRandRange(115.f, 150.f) : Rs.FRandRange(140.f, 175.f), U0 = TrunkRadius(Zs) * T.S * .7f;
        const float UEnd = UAtX(-Sg * (CorridorHalf + Rs.FRandRange(160.f, 240.f)));
        const float NearB = UAtX(Sg * (CorridorHalf + 70.f)), FarB = UAtX(-Sg * (CorridorHalf + 70.f));
        const float Ph = Rs.FRandRange(0.f, 6.28f), Wa = Rs.FRandRange(10.f, 20.f);
        // (2026-12-02, first stills: they read as straight poles) A bend in plan across its whole length, a hump between the
        // trunk and the path, an undulation over it, knots along it.
        const float Uq = static_cast<float>(FVector2D::Distance(Q, T.At));
        const float Bend = Rs.FRandRange(30.f, 65.f) * (Rs.FRand() < .5f ? 1.f : -1.f), Hump = Rs.FRandRange(18.f, 42.f), Ph2 = Rs.FRandRange(0.f, 6.28f);
        // (2026-12-03, the user: opposing trees close by, their high roots staggered and nearly meeting, not bars from one tree
        // to another; and too low: his head went into them) A high root ends in the air past the path's middle, TipX beyond it,
        // in a thin tip turned up a little, short of the roots from across the path. Over the path its underside is at RootGrip,
        // where his paws close round it (the grips are there, under its middle line), so his head hangs clear below it.
        // (2026-12-03, third pass, the user: "each root rises out of its trunk in a real arch, then curves down toward the path, with
        // its tip and grips near the middle") Its last grip (UGrip) is just past the middle, TipGrip over the ground; its thin tip
        // goes on 55 cm beyond, turned up a little. Back from it toward its tree it rises in a long curve to the arch's crown
        // (Crown, about over the path's edge) and drops to the trunk out of the arch's near side.
        constexpr float Taper = 55.f;
        const float UGrip = bLow ? UEnd : UAtX(-Sg * Rs.FRandRange(0.f, 40.f));
        const float UTip = bLow ? UEnd : UGrip + Taper, ULast = bLow ? UEnd : UTip;
        const float Crown = Rs.FRandRange(225.f, 285.f), Tp = Rs.FRandRange(.26f, .34f), Rg = 11.5f;
        A.bTip = !bLow; A.GripZ = TipGrip;
        float Len = 0.f; FVector Prev = FVector::ZeroVector;
        for (float U = U0; U <= ULast + .5f; U = U < UGrip - 1.f && U + 20.f > UGrip ? UGrip : U < ULast - 1.f && U + 20.f > ULast ? ULast : U + 20.f)
        {
            const float Wt = FMath::SmoothStep(0.f, 1.f, FMath::Clamp((U - U0) / 330.f, 0.f, 1.f));
            // (all of it less its value at Q, so the root still crosses the path's middle at Q: the rows keep their spacing)
            auto Off = [&](float Uu) { return Bend * FMath::Sin(PI * (Uu - U0) / FMath::Max(ULast - U0, 1.f)) * (bLow ? 1.f : .6f) + Wa * FMath::Sin(Uu / 150.f + Ph) + 5.f * FMath::Sin(Uu / 47.f + Ph * 2.f); };
            FVector2D P = T.At + Dir * U + Sd * (Wt * (Off(U) - Off(Uq)));
            if (!bLow)
            {
                // (2026-12-03) Fanned out of its trunk, it bends to cross the path square, along its row: every root over the path
                // parallel, RowGap from the next (which comes from across the path), so the grips make an even lattice and no
                // swing is longer than one across a corner of it.
                // (third pass: it leaves its trunk toward Q, and turns over the first 2 m or so, so it grows out of the bark)
                const float Xs = C.X(T.At + Dir * U), Bl = FMath::SmoothStep(U0 + 20.f, U0 + 230.f, U);
                P = FMath::Lerp(P, C.At(C.S(Q) + 6.f * FMath::Sin(Xs / 70.f + Ph), Xs), Bl);
            }
            const float Knot = 1.f + .12f * FMath::Sin(U / 45.f + Ph2) + .07f * FMath::Sin(U / 17.f + Ph);
            float H, R;
            if (!bLow)
            {
                // its underside (G): up out of the trunk to the crown, a long fall to the last grip, the tip turned up
                float G;
                if (U <= UGrip)
                {
                    const float Tt = FMath::Clamp((U - U0) / FMath::Max(UGrip - U0, 1.f), 0.f, 1.f);
                    R = FMath::Lerp(46.f * T.S, Rg, FMath::Pow(Tt, .55f)) * FMath::Lerp(Knot, 1.f, Tt);
                    G = Tt < Tp ? Zs + (Crown - Zs) * FMath::Sin(HALF_PI * Tt / Tp)
                                : TipGrip + (Crown - TipGrip) * (.5f + .5f * FMath::Cos(PI * (Tt - Tp) / (1.f - Tp)));
                    G += Hump * .25f * FMath::Sin(PI * Tt) * (1.f - Tt);   // (a little wander in the arch, none at the grips)
                }
                else
                {
                    const float Tk = FMath::Clamp((U - UGrip) / Taper, 0.f, 1.f);
                    R = FMath::Lerp(Rg, 2.5f, FMath::Pow(Tk, .8f));
                    G = TipGrip + 14.f * Tk * Tk;
                }
                H = G + .75f * R;
            }
            else
            {
                if (U < NearB) { const float Tt = (U - U0) / (NearB - U0); H = LowR - 2.f + (Zs - LowR + 2.f) * FMath::Pow(1.f - Tt, 1.5f) + Hump * .6f * FMath::Sin(PI * Tt); R = FMath::Lerp(42.f * T.S, LowR, FMath::Pow(Tt, .5f)) * Knot; }
                else if (U < FarB) { H = LowR - 2.f + 2.f * FMath::Sin(U / 80.f + Ph); R = LowR; }
                else { const float Tt = FMath::Clamp((U - FarB) / (UEnd - FarB), 0.f, 1.f); H = (LowR - 2.f) * (1.f - Tt) - LowR * 1.4f * Tt * Tt; R = LowR * (1.f + .2f * Tt) * Knot; }
            }
            const FVector Pt(P.X, P.Y, Ground(P) + H);
            if (A.Pts.Num()) Len += static_cast<float>(FVector::Dist(Pt, Prev));
            if (!bLow && A.LGrip < 0.f && U >= UGrip - .5f) A.LGrip = Len;
            A.Pts.Add(Pt); A.R.Add(R); Prev = Pt;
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
            // (bKeepSide: only along that side, for an overhead field's facing trees, 2026-12-03)
            auto PlaceTree = [&](const FCrossing& Cc, float Sw, float Side, float Dt, FTree& Out, bool bKeepSide = false, float S0 = 1.f, float S1 = 1.12f, float MinGap = 520.f)
            {
                for (int32 Try = 0; Try < 12; ++Try)
                {
                    const int32 Step = bKeepSide ? Try : Try / 2;
                    const float Sd2 = (!bKeepSide && Try % 2 ? -Side : Side), Sx = Sw + Step * (Step % 2 ? 90.f : -90.f);
                    const FVector2D At = Cc.At(Sx, Sd2 * Dt);
                    bool bOk = true;
                    for (int32 I = 0; I + 1 < Route.Num() && bOk; ++I) bOk = SegDist(At, Route[I], Route[I + 1]) > Dt - 60.f;
                    for (const FTree& O : Trees) bOk &= FVector2D::Distance(O.At, At) > MinGap;
                    if (!bOk) continue;
                    Out.At = At; Out.S = Rs.FRandRange(S0, S1); Out.Yaw = Rs.FRandRange(0.f, 360.f); Out.Kind = Rs.RandRange(0, 1);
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
                case Overhead: { C.HalfWidth = CorridorHalf - 45.f; /* (2026-12-03: clear ground along its edges, under the outermost grips, between the trunks) */ C.Grips = W.Size + 2;   /* (third pass: two or three pairs of trees, three roots a pair) */ const float H = (C.Grips - 1) * .5f * RowGap; C.Bed0 = -H + 30.f; C.Bed1 = H - 30.f; C.HalfLen = H + 260.f; break; }   // (the bed starts inside the first rib, so it is caught from dry ground)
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
                        // (2026-12-03) the shambling mound's place clear of the trial trees, whose trunks and great roots it would
                        // spit him into (and his roll from its lash ran into)
                        if (W.Kind < 0 && W.Slot == SlotMound)
                            for (const FTree& O : Trees) bNear |= FVector2D::Distance(O.At, Ce + FVector2D(-Al.Y, Al.X) * (W.Side * 420.f)) < 1500.f * O.S;
                        if (!bNear) break;
                        C0 += 200.f;
                    }
                    if (C0 > C1 || C0 + C.HalfLen > Total - 1500.f) continue;
                    C.Along = (Route[I + 1] - Route[I]).GetSafeNormal(); C.Centre = Route[I] + C.Along * (C0 - At[I]);
                    C.SideIn = C.At(-C.HalfLen - 1000.f, 0.f); C.SideOut = C.At(C.HalfLen + 1000.f, 0.f);
                    Cursor = C0 + C.HalfLen + Rs.FRandRange(380.f, 620.f); bPlaced = true;   // (2026-12-03: 4.5-7 m before the fields grew, third pass)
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
                        // (2026-12-03, not rungs: uneven gaps, 0.85-1.35 m, over the same length as before)
                        {
                            TArray<float> Gaps; float Sum = 0.f; for (int32 K = 0; K + 1 < N; ++K) { Gaps.Add(Rs.FRandRange(.78f, 1.22f)); Sum += Gaps.Last(); }
                            float At0 = -(N - 1) * .5f * RowGap; C.RowS.Add(At0);
                            for (const float G : Gaps) { At0 += G / Sum * (N - 1) * RowGap; C.RowS.Add(At0); }
                        }
                        // (2026-12-03, the user: "an identical tree with identical roots opposing this one but close enough for the
                        // roots to almost but not quite overlap, and these roots ... staggered") One tree each side, facing across
                        // the path; the rows go from either side in turn, so each tree's roots reach out between the other's and
                        // end in the air past the middle, a swing apart.
                        // (2026-12-03, the user: "add new trees that are closer together than this so that the roots are shorter") Smaller
                        // dense oaks (a little over half size, trunks about 2.3 m across at the foot) right at the path's edge, 3.8-4.1 m
                        // from its middle, so their roots reach only a little way before they are over the path.
                        // (Third pass, the user: "two or three pairs of close trees per field, staggered") The rows go in threes, each
                        // three a pair of trees facing across the path: one sends two roots, fanning to the three's first and last rows,
                        // the other one to the middle row between them; the next three's pair the other way round. Every other root's tip
                        // is higher (RootGripHigh), so neighbouring tips stand apart in height as well as along the path; the field's
                        // first and last rows are low, caught with a standing jump.
                        const float Side0 = Rs.FRand() < .5f ? 1.f : -1.f;
                        for (int32 G0 = 0; G0 < N; G0 += 3)
                        {
                            const int32 G1 = FMath::Min(G0 + 3, N);
                            float Sc = 0.f; for (int32 K = G0; K < G1; ++K) Sc += C.RowS[K]; Sc /= (G1 - G0);
                            for (const float Sd : {Side0, -Side0})
                            {
                                TArray<int32> Mine; for (int32 K = G0; K < G1; ++K) if ((K % 2 == 0) == (Sd == Side0)) Mine.Add(K);
                                if (!Mine.Num()) continue;
                                FTree T; PlaceTree(C, Sc + Rs.FRandRange(-35.f, 35.f), Sd, Rs.FRandRange(335.f, 370.f) /* (the trees closing in on the path, their flares at its edge) */, T, true, .55f, .62f, 300.f);
                                for (const int32 K : Mine)
                                {
                                    const bool bLowTip = K % 2 == 0 || K == 0 || K == N - 1;
                                    const float Tg = bLowTip ? RootGrip + Rs.FRandRange(-5.f, 2.f) : RootGripHigh + Rs.FRandRange(-6.f, 6.f);
                                    C.Arcs.Add(MakeArc(C, T, C.At(C.RowS[K], 0.f), false, 0.f, Rs, Tg));
                                }
                            }
                        }
                        // Grips under each root over the path (his paws round its underside, RootGrip up), GripGap apart, none in
                        // its thin tip. (2026-12-03) Counted from where it crosses the path's middle, so every root has one there:
                        // a line of them straight along the path's middle, each a root from the other side.
                        for (const FCrossing::FArc& A : C.Arcs)
                        {
                            const int32 Np = A.Pts.Num(); if (Np < 2) continue;
                            TArray<float> Ln; Ln.Add(0.f); for (int32 I = 1; I < Np; ++I) Ln.Add(Ln.Last() + static_cast<float>(FVector::Dist(A.Pts[I], A.Pts[I - 1])));
                            // (third pass) from its last grip, by its tip just past the middle, back toward its tree while the root
                            // is still within a swing's rise of it
                            const float Lc = A.LGrip >= 0.f ? A.LGrip : Ln.Last() - 55.f;
                            for (int32 K = 0; K >= -4; --K)
                            {
                                const float L = Lc + K * GripGap; if (L < 0.f || L > Ln.Last()) continue;
                                int32 I = 0; while (I + 2 < Np && Ln[I + 1] < L) ++I;
                                const float T = FMath::Clamp((L - Ln[I]) / FMath::Max(Ln[I + 1] - Ln[I], 1.f), 0.f, 1.f);
                                const FVector Pa = FMath::Lerp(A.Pts[I], A.Pts[I + 1], T); const float Ra = FMath::Lerp(A.R[I], A.R[I + 1], T);
                                const FVector2D Q(Pa); const FVector Gp = Pa - FVector(0, 0, .75f * Ra);
                                const float H = static_cast<float>(Gp.Z) - Ground(Q);
                                if (FMath::Abs(C.X(Q)) > CorridorHalf + 10.f || H < RootGrip - 8.f || H > A.GripZ + 30.f || Ra < 7.f) continue;   // (none against the trunks at its edge)
                                bool bNear = false; for (const FVector& P : C.GripPts) bNear |= FVector2D::Distance(FVector2D(P), Q) < 55.f;
                                if (bNear) continue;
                                const FVector2D Tn = FVector2D(A.Pts[I + 1] - A.Pts[I]).GetSafeNormal();
                                FVector2D Sw(-Tn.Y, Tn.X); if (FVector2D::DotProduct(Sw, C.Along) < 0.f) Sw = -Sw;
                                C.GripPts.Add(Gp); C.GripAlong.Add(Sw);
                            }
                        }
                        // the chain: from a grip over dry ground before the bed to one over dry ground after it, hops 40-200 cm
                        TArray<int32> Open; TArray<bool> Seen; Seen.Init(false, C.GripPts.Num()); bool bChain = false;
                        for (int32 I = 0; I < C.GripPts.Num(); ++I) if (C.S(FVector2D(C.GripPts[I])) < C.Bed0 + 40.f && C.GripPts[I].Z - Ground(FVector2D(C.GripPts[I])) < RootGrip + 8.f) { Open.Add(I); Seen[I] = true; }   // (caught from the ground)
                        while (Open.Num() && !bChain)
                        {
                            const int32 I = Open.Pop(); bChain |= C.S(FVector2D(C.GripPts[I])) > C.Bed1 - 40.f;
                            for (int32 J = 0; J < C.GripPts.Num(); ++J)
                            {
                                const float Dd = static_cast<float>(FVector::Dist2D(C.GripPts[I], C.GripPts[J]));
                                const float Dz = static_cast<float>(C.GripPts[J].Z - C.GripPts[I].Z);   // (a swing's leap rises 70 cm at most)
                                if (!Seen[J] && Dd > 40.f && Dd < 200.f && Dz < 60.f && Dz > -110.f) { Seen[J] = true; Open.Add(J); }
                            }
                        }
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIAL_FIELD_LAID district=%s attempt=%d trees=%d roots=%d grips=%d chain=%d"), FeyMap::District(D).Name, Attempt, Trees.Num() - Tree0,C.Arcs.Num(), C.GripPts.Num(), bChain ? 1 : 0);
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
    // A bed of thorns across the corridor between S0 and S1 (the maze's density), between X0 and X1 across it if given.
    // (2026-12-03, the user: not "a contrived obstacle course") Not a neat rectangle: it grows in clumps and thins out raggedly at
    // its ends, and at its sides where they are the path's (not a log's), a few canes straggling out past where it pricks.
    auto Bed = [&](const FeyDeep::FCrossing& C, float S0, float S1, float X0 = 0.f, float X1 = 0.f)
    {
        const bool bOpenSides = X1 <= X0;
        if (bOpenSides) { X0 = -C.HalfWidth; X1 = C.HalfWidth; }
        constexpr float Out = 55.f, In = 35.f;
        const float Ea = S0 - Out, Eb = S1 + Out, Xa = bOpenSides ? X0 - Out : X0, Xb = bOpenSides ? X1 + Out : X1;
        const float Seed = Rp.FRandRange(0.f, 100.f);
        const int32 Nc = FMath::RoundToInt((Eb - Ea) * (Xb - Xa) / 650.f * 1.5f);   // (as dense as before inside, on average)
        for (int32 K = 0; K < Nc; ++K)
        {
            const float S = Rp.FRandRange(Ea + 8.f, Eb - 8.f), X = Rp.FRandRange(Xa + 6.f, Xb - 6.f);
            // how far inside its edge (negative: outside it), against a wavering edge line
            const float Wv = 22.f * FMath::PerlinNoise1D((S + X) / 90.f + Seed);
            float Dn = FMath::Min(S - S0, S1 - S) + Wv;
            if (bOpenSides) Dn = FMath::Min(Dn, FMath::Min(X - X0, X1 - X) + 22.f * FMath::PerlinNoise1D((S - X) / 80.f + Seed * 1.7f));
            const float Edge = FMath::Clamp((Dn + Out) / (Out + In), 0.f, 1.f);
            const float Clump = FMath::Clamp(.62f + .55f * FMath::PerlinNoise2D(FVector2D(S, X) / 140.f + FVector2D(Seed, -Seed)), .38f, 1.f);
            if (Rp.FRand() > Edge * Edge * Clump) continue;
            const float Ang = Rp.FRandRange(0.f, 2 * PI);
            Cane(G3(C.At(S, X), -3.f), FVector(FMath::Cos(Ang), FMath::Sin(Ang), 0.f), Rp.FRandRange(28.f, 62.f), Rp.FRandRange(16.f, 40.f), 2.4f);
        }
    };
    int32 Grips = 0, Pieces = 0;
    // (the grips are the world's: added once per world for each wood, however often it is loaded again)
    static TWeakObjectPtr<UWorld> GripsFor[2];
    const int32 Wi = District == FeyMap::DenseWood1 ? 0 : 1; const bool bGrips = GripsFor[Wi].Get() != GetWorld(); GripsFor[Wi] = GetWorld();
    auto AddGrip = [&](const FVector& Local, const FVector& Along) { ++Grips; if (!bGrips) return; FChuckSwingGrip Gr; Gr.Grip = FeyWorld(Local); Gr.Along = Along; AddChuckSwingGrip(Gr); };
    // (2026-12-02, the user: no unnatural root walls; large logs and big trees' roots that are really there) A fallen tree lying
    // along the path from S0 to S1, its side toward the path's middle at Face, a broken bough or two on its far side.
    // (2026-12-03, the user: "i can walk into the logs from some sides and stand in the half-invisible log", "the weird root
    // spike bits around the ends look weird", "invisible gaps between parts of the log ends and the logs", and the side run
    // "against a flat vertical collision object superimposed on a rounded log") Its collision is now its own round shape: a
    // smooth hidden tube just inside the bark, closed at both ends, and its boughs and butt roots, so he can neither walk into
    // it nor stand in it, and a side run presses him to its round flank. Its middle line stands at AxisZ, a side run's middle,
    // so he runs on its widest part. Both ends are closed by discs made from the bark's own end rings (FMapSurf::CapRing): the
    // snapped end shows its rings, torn a little, with no slivers; the butt is an earthy root plate, a few thick roots out of
    // it bending down into the ground (the thin roots sticking out of it are gone).
    const FColor WoodPale = FLinearColor(0.f, 1.f, 0.f, 1.f).ToFColor(false);
    auto Log = [&](const FeyDeep::FCrossing& C, float S0, float S1, float Face, float Side, bool bPlateStart, float LogR, float AxisZ)
    {
        // (Face is its flank at a run's chest height, about 40 cm over the ground, where the round log stands back from its widest)
        const float Xc = Side * (Face + LogR * .9f), A0 = S0 - 90.f, A1 = S1 + 90.f, Ph = Rp.FRandRange(0.f, 6.f);
        const float G0 = Ground(C.At(A0, Xc)), G1 = Ground(C.At(A1, Xc));
        // straight from end to end; lowered as a whole where the ground under it dips, so it never floats
        float Dip = 0.f;
        for (float S = A0; S <= A1 + .5f; S += 40.f) Dip = FMath::Max(Dip, FMath::Lerp(G0, G1, (S - A0) / (A1 - A0)) - Ground(C.At(S, Xc)));
        Dip = FMath::Max(0.f, Dip - (LogR - AxisZ) * .6f);
        TArray<FVector> Ax; TArray<float> Rr, Rc;
        for (float S = A0; S <= A1 + .5f; S += 25.f)
        {
            const float U = (S - A0) / (A1 - A0), FromButt = (bPlateStart ? S - A0 : A1 - S);
            Ax.Add(FVector(C.At(S, Xc + Side * 3.f * FMath::Sin(U * PI + Ph)),FMath::Lerp(G0, G1, U) + AxisZ - Dip));
            // tapering toward the top, flaring at the butt
            const float R = LogR * FMath::Lerp(bPlateStart ? 1.03f : .96f, bPlateStart ? .96f : 1.03f, U) * (1.f + .2f * (1.f - FMath::SmoothStep(0.f, 130.f, FromButt)));
            Rr.Add(R); Rc.Add(R * .96f);
        }
        TArray<FVector> V0, V1, W0, W1;
        Logs.PipeR(Ax, Rr, 28, MossWood, Rp.FRand() * 9.f, .04f, &V0, &V1);
        Walls.PipeR(Ax, Rc, 16, FColor::White, 0.f, 0.f, &W0, &W1);
        const FVector Along3(C.Along.X, C.Along.Y, 0.f), Outw = FVector(C.Perp() * Side, 0.f), Up(0, 0, 1);
        for (const bool bStart : {true, false})
        {
            const FVector End = bStart ? Ax[0] : Ax.Last(), E = bStart ? -Along3 : Along3; const float Re = bStart ? Rr[0] : Rr.Last();
            const bool bPlate = bStart == bPlateStart;
            Walls.CapRing(bStart ? W0 : W1, End, E, bPlate ? 14.f : 2.f, 0.f, FColor::White, 0.f);
            if (!bPlate) { Ends.CapRing(bStart ? V0 : V1, End, E, 5.f, 7.f, WoodPale, Rp.FRand() * 9.f); continue; }   // the break, its rings
            // The root plate: domed out of the butt, mossed over; a few thick roots out of its rim, out and
            // bending down into the ground (none over the path).
            Logs.CapRing(bStart ? V0 : V1, End, E, 22.f, 12.f, MossWood, Rp.FRand() * 9.f);   // (2026-12-03: the earth colour read pitch black in this material)
            for (const float Deg : {28.f, -8.f, -44.f, -80.f})
            {
                const float Ang = FMath::DegreesToRadians(Deg + Rp.FRandRange(-9.f, 9.f));
                const FVector Rad = Outw * FMath::Cos(Ang) + Up * FMath::Sin(Ang);
                const FVector B0 = End + Rad * Re * .62f - E * 20.f; const float L = Rp.FRandRange(110.f, 170.f);
                const FVector Mid = B0 + Rad * L * .45f + E * L * .35f, Far = B0 + Rad * L * .8f + E * L * .55f;
                const FVector Pts[] = {B0, Mid + Up * 10.f, FVector(Far.X, Far.Y, FMath::Max(static_cast<float>(Far.Z), Ground(FVector2D(Far)) + 8.f)), G3(FVector2D(Far + (Far - Mid) * .5f), -22.f)};
                Logs.Pipe(Pts, Re * Rp.FRandRange(.24f, .3f), 9.f, 12, 4, MossWood, Rp.FRand() * 9.f, nullptr, nullptr, .12f);
                Walls.Pipe(Pts, Re * .22f, 7.f, 6, 2, FColor::White, 0.f, nullptr, nullptr, 0.f);
            }
        }
        // a broken bough or two out of its far side (away from the path), up and out, its end closed by its own ring
        for (int32 K = 0; K < 2; ++K)
        {
            const int32 I = FMath::Clamp(int32(Ax.Num() * (K ? .68f : .3f)) + Rp.RandRange(-2, 2), 1, Ax.Num() - 2);
            const FVector Dd = (Up * Rp.FRandRange(.5f, .9f) + Outw * Rp.FRandRange(.5f, .9f) + Along3 * Rp.FRandRange(-.4f, .4f)).GetSafeNormal();
            const FVector B0 = Ax[I] + (Up * .55f + Outw * .75f).GetSafeNormal() * Rr[I] * .8f; const float L = Rp.FRandRange(110.f, 190.f);
            const FVector Pts[] = {B0 - Dd * 30.f, B0 + Dd * L * .5f, B0 + Dd * L};
            TArray<FVector> Bv, Bw;
            Logs.Pipe(Pts, 24.f, 14.f, 12, 3, MossWood, Rp.FRand() * 9.f, nullptr, &Bv, .1f);
            Ends.CapRing(Bv, Pts[2], Dd, 2.f, 1.5f, WoodPale, Rp.FRand() * 9.f);
            Walls.Pipe(Pts, 22.f, 12.f, 6, 2, FColor::White, 0.f, nullptr, &Bw, 0.f);
            Walls.CapRing(Bw, Pts[2], Dd, 0.f, 0.f, FColor::White, 0.f);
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
        TArray<FVector> TipRing;
        Roots.PipeR(A.Pts, A.R, A.bLow ? 11 : 12, MossWood, Rp.FRand() * 9.f, .14f, nullptr, &TipRing);
        const int32 N = A.Pts.Num();
        if (A.bTip && N >= 2) Roots.CapRing(TipRing, A.Pts.Last(), (A.Pts.Last() - A.Pts[N - 2]).GetSafeNormal(), 1.5f, 0.f, MossWood, 0.f);   // (2026-12-03: its tip, ending in the air)
        for (int32 I = 0; I < N; ++I)
        {
            const FVector2D Q(A.Pts[I]); if (FMath::Abs(C.X(Q)) > FeyDeep::CorridorHalf + 60.f) continue;
            const FVector Tn = (A.Pts[FMath::Min(I + 1, N - 1)] - A.Pts[FMath::Max(I - 1, 0)]).GetSafeNormal(), Sd = FVector::CrossProduct(Tn, FVector::UpVector).GetSafeNormal();
            const FVector Top = A.Pts[I] + FVector(0, 0, A.R[I] * .85f);
            LeafCard(Ivy, Top + Sd * Rp.FRandRange(-5.f, 5.f), FVector(Rp.FRandRange(-1.f, 1.f), Rp.FRandRange(-1.f, 1.f), Rp.FRandRange(.2f, .9f)).GetSafeNormal(), FVector::UpVector, Rp.FRandRange(6.f, 10.f), Rp.FRandRange(3.f, 5.f), Rp.FRand() < .5f ? IvyDark : IvyCol);
            if (A.bLow || A.bTip) continue;   // (2026-12-03: nothing hanging where he swings under them)
            if (Rp.FRand() < .3f) LeafCard(Ivy, A.Pts[I] + Sd * A.R[I] * (Rp.FRand() < .5f ? -.6f : .6f) - FVector(0, 0, A.R[I] * .4f), FVector(0, 0, -1), Tn, Rp.FRandRange(14.f, 30.f), Rp.FRandRange(2.5f, 4.f), IvyDark);
            if (Rp.FRand() < .22f)
            {
                const FVector R0 = A.Pts[I] - FVector(0, 0, A.R[I] * .7f); const float Ln = Rp.FRandRange(16.f, 42.f);
                const FVector Rt[] = {R0, R0 + Sd * Rp.FRandRange(-6.f, 6.f) - FVector(0, 0, Ln * .5f), R0 + Tn * Rp.FRandRange(-8.f, 8.f) + Sd * Rp.FRandRange(-8.f, 8.f) - FVector(0, 0, Ln)};
                Lath.Pipe(Rt, 1.4f, .45f, 4, 2, MossWood, Rp.FRand() * 9.f);
            }
        }
        // a smaller root off it, low on its way into the ground, out and down (not off a root ending in the air)
        if (A.bTip) return;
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
            // Its cheeks: the corridor narrower than the path, a fallen tree either side. (2026-12-03: the hidden slabs that stood
            // in the logs are gone; the logs' own round collision walls the corridor.)
            TArray<TArray<FVector2D>> Pieces2;
            for (const float Side : {-1.f, 1.f})
            {
                TArray<FVector2D> Ck;
                for (int32 K = 0; K <= 8; ++K) Ck.Add(C.At(FMath::Lerp(-C.HalfLen, C.HalfLen, K / 8.f), Side * (C.HalfWidth + FeyDeep::WallHalf)));
                Pieces2.Add(Ck);
            }
            if (C.Kind == FeyDeep::Roots)
            {
                // (2026-12-02) Between two fallen trees.
                for (const float Side : {-1.f, 1.f}) Log(C, -C.HalfLen, C.HalfLen, C.HalfWidth, Side, Side > 0.f, FeyDeep::CheekLogR, FeyDeep::CheekLogZ);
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
                for (const float Side : {-1.f, 1.f}) Log(C, -C.HalfLen, C.HalfLen, C.HalfWidth, Side, Side < 0.f, FeyDeep::CheekLogR, FeyDeep::CheekLogZ);   // (2026-12-02: fallen trees, the brambles at their feet)
                for (const TArray<FVector2D>& Pc : Pieces2)
                    for (int32 I = 0; I + 1 < Pc.Num(); ++I)
                    {
                        const FVector2D A = Pc[I], B = Pc[I + 1], Tn = (B - A).GetSafeNormal(), Lt(-Tn.Y, Tn.X);
                        const float Len = static_cast<float>(FVector2D::Distance(A, B));
                        for (float U = 0.f; U < Len; U += 18.f)
                            for (const float Sd : {-1.f, 1.f})
                            {
                                // (2026-12-02) at the fallen trees' feet, arching out over the path's edge (2026-12-03: in front of
                                // their round flanks, no longer under their bellies, where they went up through the logs)
                                const float Sg = C.X(A) > 0.f ? 1.f : -1.f; const FVector2D In = C.Perp() * -Sg;
                                const FVector2D Bp = A + Tn * (U + Rp.FRandRange(0.f, 16.f)) + In * (FeyDeep::WallHalf + 2.f + Rp.FRandRange(0.f, 18.f));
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
            Log(C, -C.HalfLen, C.HalfLen - 80.f, FeyDeep::WallFace, C.Side, Rp.FRand() < .5f, FeyDeep::RunLogR, FeyDeep::RunLogZ);   // (2026-12-02: a fallen tree)
            Bed(C, C.Bed0, C.Bed1, C.Side > 0.f ? -C.HalfWidth : -FeyDeep::WallFace + 4.f, C.Side > 0.f ? FeyDeep::WallFace - 4.f : C.HalfWidth);   // (2026-12-03: none in the log)
        }
        else if (C.Kind == FeyDeep::WallPair)
        {
            for (const float Side : {-1.f, 1.f}) Log(C, -C.HalfLen, C.HalfLen, FeyDeep::PairFace + FeyDeep::RunLogR * .1f /* (their spacing as before: the kick across lands short) */, Side, Side > 0.f, FeyDeep::RunLogR, FeyDeep::RunLogZ);   // (2026-12-02: two fallen trees, their root plates at opposite ends)
            Bed(C, C.Bed0, C.Bed1, -FeyDeep::PairFace + 4.f, FeyDeep::PairFace - 4.f);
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
    // (2026-12-05, the user: "no need for the wall run logs to turn transparent") The logs block the camera, so they stay solid.
    Emit(Logs, MRoot, false, true, true, true);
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
