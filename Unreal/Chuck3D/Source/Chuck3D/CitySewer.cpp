#include "CitySetting.h"
#include "ChuckCharacter.h"
#include "ChuckClimbable.h"
#include "EnemyRat.h"
#include "CityAlligator.h"
#include "FeyMesh.h"
#include "FeySpores.h"
#include "ProceduralMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

// The city's sewer, first part (Claude, 2026-12-09; docs/regions/CITY.md "Sewer" S1-S2, References/City/sewer-canal.png).
//
// Under the works yard and the highway, about nine metres down: from the entry tunnel at the foot of the open shaft, the
// brick canal runs west (S1) to the first junction hall, north up a narrower canal whose walk changes sides, round a turn
// chamber, and west along the longest canal (S2: its walk broken by gaps he jumps) to the second hall, where the way on to
// the toxic works (S3, not built yet) is still shut by a gate. Brick vaults over dark water with a walk each side or one,
// grated catwalks across, barred culverts spilling into the canal, caged lamps, rusted pipes, crates and barrels; in each
// hall a ladder up to a catwalk under a round grate with the street's light falling through it. The water is a fall hazard
// (the user, 2026-12-08): falling in is an Astral death, and he re-forms at the sewer's nearest spot. Rats roam the walks.
using namespace City;

namespace
{
    enum EKind : uint8 { KAsphalt, KSlab, KBrick, KStone, KMetal, KWindow, KGlow, KPaint, KCard, KRender };
    FColor K(EKind Kind, float R, float G, float B)
    {
        return FColor(uint8(FMath::Clamp(R, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(G, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(B, 0.f, 1.f) * 255.f + .5f), uint8(12 + 25 * Kind));
    }
    const FColor Brick = K(KBrick, .42f, .25f, .17f), OldBrick = K(KBrick, .3f, .2f, .15f), Damp = K(KStone, .33f, .31f, .28f);
    const FColor Kerb = K(KStone, .45f, .42f, .37f), Rust = K(KMetal, .27f, .14f, .07f), Iron = K(KMetal, .06f, .06f, .065f);
    const FColor Murk = K(KPaint, .012f, .018f, .014f), Glass = K(KGlow, 1.f, .7f, .38f), Wood = K(KCard, .36f, .25f, .15f);
    const FColor Barrel = K(KMetal, .3f, .17f, .09f);
    // (2026-12-10) with its underside: FMapSurf::Box has none, so the halls' ceilings and the catwalks were open from below
    void Block(FMapSurf& S, const FVector& A, const FVector& B, const FColor& Col)
    {
        S.Box((A + B) * .5f, (B - A).GetAbs() * .5f, 0.f, Col);
        const FVector Lo3 = A.ComponentMin(B), Hi3 = A.ComponentMax(B);
        S.Face(FVector(Lo3.X, Lo3.Y, Lo3.Z), FVector(Hi3.X, Lo3.Y, Lo3.Z), FVector(Hi3.X, Hi3.Y, Lo3.Z), FVector(Lo3.X, Hi3.Y, Lo3.Z), FVector::DownVector, Col);
    }
    void Can(FMapSurf& S, const FVector& Foot, float R, float H, int32 Segs, const FColor& Col)
    {
        const FVector2D Prof[] = {{0.f, H}, {R, H}, {R, 0.f}};
        S.Lathe(Foot, Prof, Segs, Col);
    }
    void Bar(FMapSurf& S, const FVector& A, const FVector& B, float W, const FColor& Col)
    {
        const FVector D = B - A; const float L = static_cast<float>(D.Size());
        if (L < 1.f) return;
        const FVector X = D / L;
        const FVector Y = (FMath::Abs(X.Z) > .95f ? FVector::RightVector : FVector::CrossProduct(FVector::UpVector, X)).GetSafeNormal();
        const FVector Z = FVector::CrossProduct(X, Y);
        const FVector C = (A + B) * .5f; const float H = W * .5f;
        auto P = [&](float U, float V, float Wd) { return C + X * (U * L * .5f) + Y * (V * H) + Z * (Wd * H); };
        S.Face(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z, Col);
        S.Face(P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), P(1, -1, -1), -Z, Col);
        S.Face(P(-1, 1, -1), P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), Y, Col);
        S.Face(P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1), -Y, Col);
        S.Face(P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), P(1, -1, 1), X, Col);
        S.Face(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1), -X, Col);
    }
    // A quad seen from both sides (water sheets, the arch infills at the halls' openings).
    void TwoSided(FMapSurf& S, const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FColor& Col)
    {
        const FVector N = FVector::CrossProduct(B - A, D - A).GetSafeNormal();
        S.Face(A, B, C, D, N, Col); S.Face(A, D, C, B, -N, Col);
    }

    // The levels (local, cm). The walks are at the entry tunnel's floor; the water 70 cm under them, its bed 90 cm deeper.
    constexpr float Lo = -900.f, WaterZ = Lo - 70.f, Bed = Lo - 160.f, WallH = 250.f;
    constexpr float CanalHalf = 360.f, WaterHalf = 150.f;   // a canal's inner half width; its water's
    constexpr float HallH = 820.f;                           // a hall's ceiling over the walk
    // The bounds (local): everything the sewer has, its entry tunnel and shaft included (for InCitySewer). (2026-12-10) West
    // to the toxic works and its cistern (S3), and down to the depth under the cistern where a fall is an Astral death.
    constexpr float SewerX0 = 8800.f, SewerX1 = 24400.f, SewerY0 = 4500.f, SewerY1 = 11400.f;
    constexpr float CanalsX0 = 13700.f;               // the canals' part (S1-S2) east of this: its water swallows him
    // S3 (2026-12-10): the works' floor 3.5 m under the walks, reached by a stair-ramp from hall 2's west gate
    constexpr float Lo2 = Lo - 350.f, WorksH = 1000.f, FallZ = Lo2 - 450.f;

    struct FRect2 { float X0, Y0, X1, Y1; bool Has(float X, float Y) const { return X > X0 && X < X1 && Y > Y0 && Y < Y1; } };
    // The places (CITY.md S1-S2). Canal A (S1) from the entry tunnel west to hall 1; canal B north to the turn; canal C
    // (S2) west to hall 2.
    constexpr float AY = 5440.f;                      // canal A's centre line (its north walk takes the tunnel)
    constexpr float BX = 19600.f, CY = 10100.f;       // canal B's, canal C's
    const FRect2 Hall1 = {18800.f, 4640.f, 20400.f, 6240.f};
    const FRect2 Turn = {19100.f, 9600.f, 20100.f, 10600.f};
    const FRect2 Hall2 = {13800.f, 9300.f, 15400.f, 10900.f};
    constexpr float TunnelEnd = 23300.f;              // where the entry tunnel meets canal A's end wall
    // S3's places: the ramp tunnel west from the gate, the works chamber, the cistern south of it
    constexpr float GateX = 13680.f, RampTop = 13300.f, RampFoot = 12400.f;
    const FRect2 Works = {9000.f, 8400.f, 12000.f, 11200.f};
    const FRect2 Cistern = {9000.f, 5600.f, 11600.f, 8400.f};
    constexpr float ExitY = 6190.f, ExitX1 = 12400.f;  // the cistern's way out east (to S4: its gate open since 2026-12-10)
    // S4 (2026-12-10): the alligator's reach, a long flooded hall east of the cistern's passage: a channel of deep sludge
    // down its length (the alligator's), a walk each side, a landing at its west end; a shaft up from its north-east corner
    const FRect2 ReachRect = {12440.f, 4900.f, 17640.f, 7500.f};
    constexpr float RLow = Lo2 - 50.f, RWater = RLow - 55.f, RBed = RLow - 110.f, RH = 900.f;
    constexpr float ChanY0 = 5500.f, ChanY1 = 6700.f, NWalkX0 = 13800.f, LandX1 = 13200.f;
    constexpr float BridgeX = 14800.f, GapY0 = 6000.f, GapY1 = 6110.f, StonesX = 16500.f;
    constexpr float ShaftX0 = 17300.f, ShaftX1 = 17600.f, ShaftY1 = 7700.f, LandingY1 = 8000.f, LandingZ = -330.f, LidZ = -160.f;
    bool InReachWater(float X, float Y)
    {
        return (X > LandX1 && X < ReachRect.X1 && Y > ChanY0 && Y < ChanY1) || (X > ReachRect.X0 && X < NWalkX0 && Y >= ChanY1 && Y < ReachRect.Y1);
    }

    // The sludge (CITY.md "Toxic sludge"): lines of film on the floor (half widths), pools (rects), each at its surface's
    // height; plates laid over it are safe. Function-local statics (a namespace-scope static is a packaging risk).
    struct FSludgeLine { TArray<FVector2D> Pts; float Half; float Z; };
    struct FSludgePool { FRect2 R; float Z; };
    TArray<FSludgeLine>& SludgeLines() { static TArray<FSludgeLine> L; return L; }
    TArray<FSludgePool>& SludgePools() { static TArray<FSludgePool> L; return L; }
    TArray<FRect2>& SludgeSafe() { static TArray<FRect2> L; return L; }
}

namespace City
{
    bool InSewerBounds(const FVector& L)
    {
        if (L.X <= SewerX0 || L.X >= SewerX1 || L.Y <= SewerY0 || L.Y >= SewerY1 || L.Z <= FallZ) return false;
        // under the streets; and the whole of the shaft's column, from over the pit's floor down (he drops through it)
        return L.Z < -150.f || (L.X > 24070.f && L.Y > 5570.f && L.Y < 5830.f && L.Z < 200.f);
    }
}

bool InCitySewer(const FVector& World) { return City::InSewerBounds(CityLocal(World)); }
bool CitySewerExitClimbed(const FVector& World)
{
    const FVector L = CityLocal(World);
    return L.X > ShaftX0 && L.X < ShaftX1 && L.Y > ShaftY1 && L.Y < LandingY1 + 10.f && L.Z > LandingZ + 34.65f + 40.f && L.Z < LidZ + 40.f;
}
namespace
{
    struct FFloatAstral { FVector C, H; float Yaw; };
    TArray<FFloatAstral>& FloatingAstral() { static TArray<FFloatAstral> Blocks; return Blocks; }
}
void CityAddFloatingAstral(const FVector& LocalCentre, const FVector& Half, float Yaw)
{
    // (built once per world; a rebuild in the same process replaces the same blocks)
    for (const FFloatAstral& B : FloatingAstral()) if (B.C.Equals(LocalCentre, 1.f)) return;
    FloatingAstral().Add({LocalCentre, Half, Yaw});
}
int32 CityFloatingAstralCount() { return FloatingAstral().Num(); }
FVector CityFloatingAstralWorld(int32 Index) { return FloatingAstral().IsValidIndex(Index) ? CityWorld(FloatingAstral()[Index].C) : FVector::ZeroVector; }
bool CityFloatingAstralSwallows(const FVector& World, float HalfHeight)
{
    if (FloatingAstral().Num() == 0 || !InCityDay(World)) return false;
    const FVector L = CityLocal(World);
    for (const FFloatAstral& B : FloatingAstral())
    {
        const FVector D = FQuat(FRotator(0.f, -B.Yaw, 0.f)).RotateVector(L - B.C);
        // into it: his middle within its sides (a hand's grace) and his feet below its top / his head above its bottom
        if (FMath::Abs(D.X) < B.H.X + 8.f && FMath::Abs(D.Y) < B.H.Y + 8.f && FMath::Abs(D.Z) < B.H.Z + HalfHeight * .8f) return true;
    }
    return false;
}

bool CitySewerWaterSwallows(const FVector& FeetWorld)
{
    const FVector L = CityLocal(FeetWorld);
    // (2026-12-10) the reach's channel of deep sludge takes him as the canals' water does; the rest of the reach (it lies
    // under the canals' part, deeper) is floor
    if (ReachRect.Has(L.X, L.Y) || (L.X > ShaftX0 - 40.f && L.X < ShaftX1 + 40.f && L.Y >= ReachRect.Y1 && L.Y < LandingY1 + 40.f))
        return InReachWater(L.X, L.Y) && L.Z < RLow - 35.f;
    // (2026-12-12) the storm drain lies deeper still, under canal B and the turn: floor and Astral, no water
    if (L.X > 15700.f && L.X < 18250.f && L.Y > 7450.f && L.Y < 9700.f && L.Z < RLow + 600.f) return false;   // (2026-12-13, the user died on the wall: a wall run lifted his feet past RLow+250, into the canals' water test below; the culvert is 4.2 m tall)
    if (L.X > 17600.f && L.X < 17780.f && L.Y > 7660.f && L.Y < 8040.f) return false;   // (and its chimney, all the way up)
    return L.X > CanalsX0 && City::InSewerBounds(L + FVector(0, 0, 60.f)) && L.Z < Lo - 100.f;   // (the canals' water: S3 lies deeper)
}
float CitySewerWalkZ() { return Lo; }
float CitySewerWorksZ() { return Lo2; }
bool UnderCitySewer(const FVector& World)
{
    const FVector L = CityLocal(World);
    return L.X > SewerX0 && L.X < SewerX1 && L.Y > SewerY0 && L.Y < SewerY1 && L.Z < -150.f;
}
bool CitySewerSludgeAt(const FVector& FeetWorld)
{
    const FVector L = CityLocal(FeetWorld);
    if (L.X > CanalsX0 || !City::InSewerBounds(L + FVector(0, 0, 40.f))) return false;
    for (const FRect2& R : SludgeSafe()) if (R.Has(L.X, L.Y)) return false;
    for (const FSludgePool& P : SludgePools()) if (P.R.Has(L.X, L.Y) && FMath::Abs(L.Z - P.Z) < 25.f) return true;
    const FVector2D Q(L.X, L.Y);
    for (const FSludgeLine& S : SludgeLines())
    {
        if (FMath::Abs(L.Z - S.Z) > 25.f) continue;
        for (int32 I = 0; I + 1 < S.Pts.Num(); ++I)
        {
            const FVector2D A = S.Pts[I], B = S.Pts[I + 1], D = B - A;
            const float T = FMath::Clamp(static_cast<float>(FVector2D::DotProduct(Q - A, D) / FMath::Max(1., D.SizeSquared())), 0.f, 1.f);
            if (FVector2D::Distance(Q, A + D * T) < S.Half) return true;
        }
    }
    return false;
}
float CityGroundSpeedScale(const FVector& World, float HalfHeight)
{
    return CitySewerSludgeAt(World - FVector(0, 0, HalfHeight)) ? .45f : 1.f;
}

// A walk floor over a rectangle less its water (the same cell cut as the street's): blocks to the walk's height, the
// water's cells left open over the bed.
static void SewerFloor(FMapSurf& S, FMapSurf& Water, const FRect2& R, const TArray<FRect2>& Wet)
{
    TArray<float> Xs = {R.X0, R.X1}, Ys = {R.Y0, R.Y1};
    for (const FRect2& W : Wet) { Xs.Add(FMath::Clamp(W.X0, R.X0, R.X1)); Xs.Add(FMath::Clamp(W.X1, R.X0, R.X1)); Ys.Add(FMath::Clamp(W.Y0, R.Y0, R.Y1)); Ys.Add(FMath::Clamp(W.Y1, R.Y0, R.Y1)); }
    Xs.Sort(); Ys.Sort();
    auto Uniq = [](TArray<float>& A) { TArray<float> O; for (float V : A) if (O.Num() == 0 || V - O.Last() > .5f) O.Add(V); A = O; };
    Uniq(Xs); Uniq(Ys);
    for (int32 I = 0; I + 1 < Xs.Num(); ++I)
        for (int32 J = 0; J + 1 < Ys.Num(); ++J)
        {
            const float X0 = Xs[I], X1 = Xs[I + 1], Y0 = Ys[J], Y1 = Ys[J + 1], Xc = (X0 + X1) * .5f, Yc = (Y0 + Y1) * .5f;
            bool bWet = false; for (const FRect2& W : Wet) bWet |= W.Has(Xc, Yc);
            if (bWet)
            {
                Block(S, FVector(X0, Y0, Bed - 40.f), FVector(X1, Y1, Bed), Murk);
                TwoSided(Water, FVector(X0, Y0, WaterZ), FVector(X1, Y0, WaterZ), FVector(X1, Y1, WaterZ), FVector(X0, Y1, WaterZ), FColor::White);
            }
            else
            {
                Block(S, FVector(X0, Y0, Bed - 40.f), FVector(X1, Y1, Lo), Damp);
                // a kerb of dressed stone along an edge that drops to the water
                for (const FRect2& W : Wet)
                {
                    if (FMath::Abs(X1 - W.X0) < 1.f && Yc > W.Y0 && Yc < W.Y1) Block(S, FVector(X1 - 18.f, Y0, Lo), FVector(X1, Y1, Lo + 3.f), Kerb);
                    if (FMath::Abs(X0 - W.X1) < 1.f && Yc > W.Y0 && Yc < W.Y1) Block(S, FVector(X0, Y0, Lo), FVector(X0 + 18.f, Y1, Lo + 3.f), Kerb);
                    if (FMath::Abs(Y1 - W.Y0) < 1.f && Xc > W.X0 && Xc < W.X1) Block(S, FVector(X0, Y1 - 18.f, Lo), FVector(X1, Y1, Lo + 3.f), Kerb);
                    if (FMath::Abs(Y0 - W.Y1) < 1.f && Xc > W.X0 && Xc < W.X1) Block(S, FVector(X0, Y0, Lo), FVector(X1, Y0 + 18.f, Lo + 3.f), Kerb);
                }
            }
        }
}

// A barrel vault from A to B (axis aligned, on the walk's level): its two walls and the half-round brick over them, seen
// from inside, with a brick rib every 6 m. Half: the inner half width.
static void SewerVault(FMapSurf& S, const FVector2D& A, const FVector2D& B, float Half)
{
    const FVector2D D = (B - A).GetSafeNormal(), N(-D.Y, D.X);
    const float Len = static_cast<float>(FVector2D::Distance(A, B));
    auto At = [&](float U, float Side, float Z) { const FVector2D P = A + D * U + N * Side; return FVector(P.X, P.Y, Z); };
    // the walls (solid, 40 thick), from the bed up to the springing
    for (const float Sd : {-1.f, 1.f})
    {
        const FVector P0 = At(0.f, Sd * Half, Bed - 40.f), P1 = At(Len, Sd * (Half + 40.f), Lo + WallH);
        Block(S, FVector(FMath::Min(P0.X, P1.X), FMath::Min(P0.Y, P1.Y), P0.Z), FVector(FMath::Max(P0.X, P1.X), FMath::Max(P0.Y, P1.Y), P1.Z), Brick);
    }
    // the arch: 14 faces across, facing in; and a shell over it so no light comes through its seams
    constexpr int32 Segs = 14;
    for (int32 I = 0; I < Segs; ++I)
    {
        const float A0 = PI * I / Segs, A1 = PI * (I + 1) / Segs;
        const float S0 = -FMath::Cos(A0) * Half, Z0 = Lo + WallH + FMath::Sin(A0) * Half, S1 = -FMath::Cos(A1) * Half, Z1 = Lo + WallH + FMath::Sin(A1) * Half;
        const float Am = (A0 + A1) * .5f;
        const FVector2D Nin2 = N * FMath::Cos(Am);
        const FVector Nin(Nin2.X, Nin2.Y, -FMath::Sin(Am));
        S.Face(At(0.f, S0, Z0), At(Len, S0, Z0), At(Len, S1, Z1), At(0.f, S1, Z1), Nin, Brick);
        const float Sr0 = -FMath::Cos(A0) * (Half + 40.f), Zr0 = Lo + WallH + FMath::Sin(A0) * (Half + 40.f), Sr1 = -FMath::Cos(A1) * (Half + 40.f), Zr1 = Lo + WallH + FMath::Sin(A1) * (Half + 40.f);
        S.Face(At(0.f, Sr0, Zr0), At(0.f, Sr1, Zr1), At(Len, Sr1, Zr1), At(Len, Sr0, Zr0), -Nin, OldBrick);
        // ribs
        for (float U = 300.f; U < Len - 100.f; U += 600.f)
            Bar(S, At(U, S0 * .985f, Z0 - (Z0 - Lo - WallH) * .015f), At(U, S1 * .985f, Z1 - (Z1 - Lo - WallH) * .015f), 22.f, OldBrick);
    }
}

// A hall's box: four walls with openings (an opening: the wall's side 0 S,1 N,2 W,3 E; its centre along the wall; its
// half width), a flat brick ceiling, and over each opening the infill between the canal's arch and the hall's wall.
struct FOpening { int32 Side; float Mid; float Half; };
static void SewerHall(FMapSurf& S, const FRect2& R, const TArray<FOpening>& Open)
{
    const float Top = Lo + HallH;
    for (int32 Side = 0; Side < 4; ++Side)
    {
        const bool bX = Side < 2;   // the S and N walls run along X
        const float Fixed = Side == 0 ? R.Y0 : Side == 1 ? R.Y1 : Side == 2 ? R.X0 : R.X1;
        const float Out = (Side == 0 || Side == 2) ? -40.f : 40.f;
        const float A0 = bX ? R.X0 - 40.f : R.Y0 - 40.f, A1 = bX ? R.X1 + 40.f : R.Y1 + 40.f;
        TArray<FVector2D> Cuts;
        for (const FOpening& O : Open) if (O.Side == Side) Cuts.Add(FVector2D(O.Mid - O.Half, O.Mid + O.Half));
        Cuts.Sort([](const FVector2D& P, const FVector2D& Q) { return P.X < Q.X; });
        auto Wall = [&](float U0, float U1, float Z0, float Z1)
        {
            if (U1 - U0 < 1.f) return;
            const float F0 = FMath::Min(Fixed, Fixed + Out), F1 = FMath::Max(Fixed, Fixed + Out);
            if (bX) Block(S, FVector(U0, F0, Z0), FVector(U1, F1, Z1), Brick); else Block(S, FVector(F0, U0, Z0), FVector(F1, U1, Z1), Brick);
        };
        float U = A0;
        for (const FVector2D& C : Cuts)
        {
            Wall(U, C.X, Bed - 40.f, Top);
            Wall(C.X, C.Y, Lo + WallH + (C.Y - C.X) * .5f, Top);   // over the opening, above the arch's crown
            Wall(C.X, C.Y, Bed - 40.f, Bed);                        // under the bed's level
            // the infill between the arch and the opening's square top, both faces
            const float Mid = (C.X + C.Y) * .5f, H = (C.Y - C.X) * .5f;
            constexpr int32 Segs = 14;
            for (int32 I = 0; I < Segs; ++I)
            {
                const float Ang0 = PI * I / Segs, Ang1 = PI * (I + 1) / Segs;
                const float U0 = Mid - FMath::Cos(Ang0) * H, U1 = Mid - FMath::Cos(Ang1) * H;
                const float Z0 = Lo + WallH + FMath::Sin(Ang0) * H, Z1 = Lo + WallH + FMath::Sin(Ang1) * H, ZT = Lo + WallH + H + 1.f;
                auto P = [&](float Uu, float Zz) { return bX ? FVector(Uu, Fixed, Zz) : FVector(Fixed, Uu, Zz); };
                TwoSided(S, P(U0, Z0), P(U1, Z1), P(U1, ZT), P(U0, ZT), Brick);
            }
            U = C.Y;
        }
        Wall(U, A1, Bed - 40.f, Top);
    }
    // the ceiling, and brick beams across it
    Block(S, FVector(R.X0 - 40.f, R.Y0 - 40.f, Top), FVector(R.X1 + 40.f, R.Y1 + 40.f, Top + 40.f), OldBrick);
    for (float X = R.X0 + 400.f; X < R.X1 - 100.f; X += 400.f) Block(S, FVector(X - 15.f, R.Y0, Top - 35.f), FVector(X + 15.f, R.Y1, Top), OldBrick);
}

void ACitySetting::BuildSewer(FMapSurf& S, FMapSurf& Look, FMapSurf& Water, FMapSurf& Falls)
{
    SewerRoute.Reset(); SewerSounds.Reset(); SewerTags.Reset();
    int32 Lights = 0;
    auto Lamp = [&](const FVector& Wall, const FVector& Out, float Bright = 1.f)
    {
        // a caged lamp on a bracket: its glass, the cage's bars, and its light (shadowed: walls stand between the lamps)
        const FVector G = Wall + Out * 22.f;
        Bar(Look, Wall, G + FVector(0, 0, 10.f), 4.f, Iron);
        Can(Look, G - FVector(0, 0, 14.f), 9.f, 26.f, 8, Glass);
        for (int32 I = 0; I < 4; ++I) { const float A = I * HALF_PI; Bar(Look, G + FVector(FMath::Cos(A) * 11.f, FMath::Sin(A) * 11.f, -16.f), G + FVector(FMath::Cos(A) * 11.f, FMath::Sin(A) * 11.f, 14.f), 2.f, Iron); }
        // (2026-12-10, the user: "much dimmer and rougher looking ... a real vibe of a TNMT sewer") dimmer (was 90 cd), a low green
        // glow off the water under every other lamp, a tag or two on the wall beside it
        AddLamp(G + Out * 30.f, 38.f * Bright, 900.f * FMath::Sqrt(Bright), true); ++Lights;
        const FVector Side = FVector::CrossProduct(FVector::UpVector, Out).GetSafeNormal();
        FRandomStream Tr(static_cast<int32>(Wall.X * 3.f + Wall.Y * 11.f));
        if (Lights % 2 == 0) AddColorLamp(Wall + Out * 160.f - FVector(0, 0, 230.f), FLinearColor(.35f, 1.f, .4f), 9.f, 650.f);
        for (const float Sd : {-1.f, 1.f})
            if (Tr.FRand() < .55f) { FSewerTag Tg; Tg.At = Wall + Out * 1.2f + Side * Sd * Tr.FRandRange(150.f, 260.f) - FVector(0, 0, Tr.FRandRange(70.f, 120.f)); Tg.N = Out; Tg.W = Tr.FRandRange(110.f, 170.f); SewerTags.Add(Tg); }
    };
    auto Pipe = [&](const FVector& A, const FVector& B, float R)
    {
        Bar(Look, A, B, R * 2.f, Rust);
        const FVector D = (B - A).GetSafeNormal();
        for (float U = 150.f; U < (B - A).Size(); U += 300.f) Bar(Look, A + D * (U - 6.f), A + D * (U + 6.f), R * 2.f + 6.f, Rust);   // its collars
    };
    auto Crate = [&](const FVector& Foot, float Size)
    {
        Block(S, Foot + FVector(-Size, -Size, 0.f) * .5f, Foot + FVector(Size * .5f, Size * .5f, Size), Wood);
        for (const float Z : {Size * .3f, Size * .7f}) Block(Look, Foot + FVector(-Size * .5f - 1.f, -Size * .5f - 1.f, Z - 3.f), Foot + FVector(Size * .5f + 1.f, Size * .5f + 1.f, Z + 3.f), K(KCard, .25f, .17f, .1f));
    };
    auto Drum = [&](const FVector& Foot) { Can(S, Foot, 26.f, 86.f, 12, Barrel); for (const float Z : {20.f, 66.f}) Can(Look, Foot + FVector(0, 0, Z), 27.5f, 4.f, 12, Rust); };
    // A barred culvert in a wall (its centre on the wall face, Out into the canal) spilling into the water below.
    auto Culvert = [&](const FVector& C, const FVector& Out)
    {
        const FVector Side = FVector::CrossProduct(FVector::UpVector, Out).GetSafeNormal();
        constexpr float R = 70.f; constexpr int32 Segs = 16;
        for (int32 I = 0; I < Segs; ++I)
        {
            const float A0 = 2.f * PI * I / Segs, A1 = 2.f * PI * (I + 1) / Segs;
            Bar(S, C + Out * 10.f + Side * FMath::Cos(A0) * R + FVector(0, 0, FMath::Sin(A0) * R), C + Out * 10.f + Side * FMath::Cos(A1) * R + FVector(0, 0, FMath::Sin(A1) * R), 20.f, OldBrick);
        }
        { const FVector P0 = C - Out * 30.f - Side * R - FVector(0, 0, R), P1 = C - Out * 2.f + Side * R + FVector(0, 0, R);
          Block(Look, P0.ComponentMin(P1), P0.ComponentMax(P1), Murk); }   // the dark inside (in the wall's thickness)
        for (float Q = -R + 14.f; Q < R - 4.f; Q += 14.f) Bar(Look, C + Out * 4.f + Side * Q - FVector(0, 0, FMath::Sqrt(FMath::Max(0.f, R * R - Q * Q))), C + Out * 4.f + Side * Q + FVector(0, 0, FMath::Sqrt(FMath::Max(0.f, R * R - Q * Q))), 3.f, Rust);
        // the spill: a sheet from the culvert's lip curving down into the water, and the sound of it
        const FVector Lip = C + Out * 10.f - FVector(0, 0, R - 8.f);
        FVector Prev = Lip;
        for (int32 I = 1; I <= 6; ++I)
        {
            const float T = I / 6.f;
            const FVector P = Lip + Out * (60.f * T) - FVector(0, 0, (Lip.Z - WaterZ) * T * T);
            TwoSided(Falls, Prev - Side * 40.f, P - Side * 40.f, P + Side * 40.f, Prev + Side * 40.f, FColor::White);
            Prev = P;
        }
        SewerSounds.Add(FVector(Lip.X, Lip.Y, WaterZ + 40.f) + Out * 60.f);
    };

    // ---- the entry tunnel's mouth: canal A's east end wall, open where the tunnel comes in onto its north walk
    const float AN = AY + CanalHalf, AS = AY - CanalHalf;   // canal A's walls
    Block(S, FVector(TunnelEnd, AS - 40.f, Bed - 40.f), FVector(TunnelEnd + 40.f, 5610.f, Lo + WallH + CanalHalf + 40.f), Brick);
    Block(S, FVector(TunnelEnd, 5790.f, Bed - 40.f), FVector(TunnelEnd + 40.f, AN + 40.f, Lo + WallH + CanalHalf + 40.f), Brick);
    Block(S, FVector(TunnelEnd, 5610.f, -640.f), FVector(TunnelEnd + 40.f, 5790.f, Lo + WallH + CanalHalf + 40.f), Brick);
    SewerRoute.Add({FVector(23150.f, 5700.f, Lo), false});

    // ---- canal A (S1): west from the tunnel to hall 1, a walk each side
    SewerVault(S, FVector2D(TunnelEnd, AY), FVector2D(Hall1.X1, AY), CanalHalf);
    SewerFloor(S, Water, {Hall1.X1, AS, TunnelEnd, AN}, {{Hall1.X1 - 1.f, AY - WaterHalf, TunnelEnd + 1.f, AY + WaterHalf}});
    for (float X = TunnelEnd - 350.f; X > Hall1.X1 + 200.f; X -= 800.f)
    {
        const bool bN = static_cast<int32>((TunnelEnd - X) / 800.f) % 2 == 0;
        Lamp(FVector(X, bN ? AN : AS, Lo + 210.f), FVector(0, bN ? -1.f : 1.f, 0));
    }
    for (const float Z : {Lo + 175.f, Lo + 205.f}) Pipe(FVector(TunnelEnd, AS + 14.f, Z), FVector(Hall1.X1, AS + 14.f, Z), Z > Lo + 190.f ? 11.f : 7.f);
    Pipe(FVector(TunnelEnd, AN - 28.f, Lo + WallH + 60.f), FVector(Hall1.X1, AN - 28.f, Lo + WallH + 60.f), 24.f);
    Culvert(FVector(21900.f, AS, Lo + 90.f), FVector(0, 1, 0));
    // (2026-12-12, the user: "After the first sewer bridge the rest are missing full railings") every catwalk bridge's rail
    // whole: posts every ~1.2 m, the top rail (solid), a middle rail and a kick plate
    auto FullRail = [&](const FVector& A, const FVector& B)
    {
        Bar(S, A + FVector(0, 0, 95.f), B + FVector(0, 0, 95.f), 5.f, Rust);
        Bar(Look, A + FVector(0, 0, 50.f), B + FVector(0, 0, 50.f), 3.f, Rust);
        Bar(Look, A + FVector(0, 0, 6.f), B + FVector(0, 0, 6.f), 4.f, Rust);
        const FVector D = B - A; const int32 N = FMath::Max(1, FMath::RoundToInt(static_cast<float>(D.Size()) / 120.f));
        for (int32 I = 0; I <= N; ++I) Bar(Look, A + D * (float(I) / N), A + D * (float(I) / N) + FVector(0, 0, 95.f), 4.f, Rust);
    };
    // a grated catwalk across halfway, and the walks' clutter
    {
        const float X = 21300.f;
        Block(S, FVector(X - 60.f, AY - WaterHalf, Lo - 8.f), FVector(X + 60.f, AY + WaterHalf, Lo), Iron);
        for (float Y = AY - WaterHalf; Y <= AY + WaterHalf; Y += 20.f) Bar(Look, FVector(X - 60.f, Y, Lo + .5f), FVector(X + 60.f, Y, Lo + .5f), 2.f, Rust);
        for (const float Xs : {X - 58.f, X + 58.f}) FullRail(FVector(Xs, AY - WaterHalf, Lo), FVector(Xs, AY + WaterHalf, Lo));
    }
    Crate(FVector(22700.f, AS + 70.f, Lo), 60.f); Crate(FVector(22630.f, AS + 60.f, Lo), 46.f); Drum(FVector(22500.f, AS + 50.f, Lo));
    Drum(FVector(20900.f, AN - 34.f, Lo)); Crate(FVector(20800.f, AN - 36.f, Lo), 56.f);
    SewerRoute.Add({FVector(Hall1.X1 + 150.f, AY + 260.f, Lo), false});

    // ---- hall 1: a pool fed by canal A, draining north into canal B; a ladder up to a catwalk under the round grate
    {
        const FRect2& H = Hall1;
        SewerHall(S, H, {{3, AY, CanalHalf}, {1, BX, CanalHalf}});
        const FRect2 Pool = {19300.f, 5290.f, 19900.f, 5890.f};
        SewerFloor(S, Water, H, {Pool, {Pool.X1 - 1.f, AY - WaterHalf, H.X1 + 1.f, AY + WaterHalf}, {BX - WaterHalf, Pool.Y1 - 1.f, BX + WaterHalf, H.Y1 + 1.f}});
        // the round grate in the ceiling over the north-west corner, the street's light through it, a ladder up the west
        // wall to a catwalk under it (along the north wall)
        const float CatZ = Lo + 470.f;
        const FVector Grate(H.X0 + 260.f, H.Y1 - 170.f, Lo + HallH);
        Block(S, FVector(H.X0, H.Y1 - 260.f, CatZ - 10.f), FVector(BX - CanalHalf - 20.f, H.Y1, CatZ), Iron);
        for (float X = H.X0 + 20.f; X < BX - CanalHalf - 20.f; X += 22.f) Bar(Look, FVector(X, H.Y1 - 260.f, CatZ + .5f), FVector(X, H.Y1, CatZ + .5f), 2.f, Rust);
        Bar(S, FVector(H.X0 + 200.f, H.Y1 - 260.f, CatZ + 100.f), FVector(BX - CanalHalf - 20.f, H.Y1 - 260.f, CatZ + 100.f), 5.f, Rust);   // (open over the ladder)
        Bar(S, FVector(BX - CanalHalf - 20.f, H.Y1 - 260.f, CatZ + 100.f), FVector(BX - CanalHalf - 20.f, H.Y1, CatZ + 100.f), 5.f, Rust);
        for (float X = H.X0 + 300.f; X < BX - CanalHalf - 20.f; X += 160.f) Bar(Look, FVector(X, H.Y1 - 260.f, CatZ), FVector(X, H.Y1 - 260.f, CatZ + 100.f), 4.f, Rust);
        for (float X = H.X0 + 200.f; X < BX - CanalHalf - 20.f; X += 300.f) Bar(Look, FVector(X, H.Y1 - 250.f, CatZ - 10.f), FVector(X, H.Y1, CatZ - 110.f), 6.f, Rust);   // brackets
        // the ladder: free-standing from the floor to the catwalk's front edge, where the rail is open
        AddLadder(Look, FVector(H.X0 + 110.f, H.Y1 - 260.f - 20.5f, Lo), FVector(0, -1, 0), CatZ, FVector(H.X0 + 110.f, H.Y1 - 260.f, CatZ));
        // the grate: a ring and bars, and the light falling through
        for (int32 I = 0; I < 20; ++I)
        {
            const float A0 = 2.f * PI * I / 20.f, A1 = 2.f * PI * (I + 1) / 20.f;
            Bar(Look, Grate + FVector(FMath::Cos(A0) * 95.f, FMath::Sin(A0) * 95.f, -6.f), Grate + FVector(FMath::Cos(A1) * 95.f, FMath::Sin(A1) * 95.f, -6.f), 12.f, Rust);
        }
        for (float Q = -80.f; Q <= 80.f; Q += 20.f) { const float W = FMath::Sqrt(95.f * 95.f - Q * Q); Bar(Look, Grate + FVector(Q, -W, -4.f), Grate + FVector(Q, W, -4.f), 3.f, Rust); Bar(Look, Grate + FVector(-W, Q, -4.f), Grate + FVector(W, Q, -4.f), 3.f, Rust); }
        Can(Look, Grate + FVector(0, 0, 40.f), 90.f, 4.f, 20, K(KGlow, .9f, .62f, .32f));   // the lit street seen through it
        if (auto* Shaft = NewObject<USpotLightComponent>(this))
        {
            Shaft->SetupAttachment(RootComponent); Shaft->SetRelativeLocation(Grate + FVector(0, 0, 30.f)); Shaft->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
            Shaft->SetMobility(EComponentMobility::Movable); Shaft->SetIntensityUnits(ELightUnits::Candelas); Shaft->SetIntensity(400.f);
            Shaft->SetAttenuationRadius(1500.f); Shaft->SetInnerConeAngle(8.f); Shaft->SetOuterConeAngle(16.f);
            Shaft->SetLightColor(FLinearColor(1.f, .74f, .45f)); Shaft->SetVolumetricScatteringIntensity(4.f); Shaft->SetCastShadows(true);
            Shaft->RegisterComponent(); ++Lights;
        }
        Lamp(FVector(H.X1, H.Y0 + 300.f, Lo + 240.f), FVector(-1, 0, 0), 2.2f);
        Lamp(FVector(H.X0, H.Y0 + 500.f, Lo + 240.f), FVector(1, 0, 0), 2.2f);
        Lamp(FVector(BX + CanalHalf + 200.f, H.Y1, Lo + 240.f), FVector(0, -1, 0), 2.2f);
        // a catwalk bridge over the pool, east to west, low
        Block(S, FVector(19280.f, 5560.f, Lo - 8.f), FVector(19920.f, 5680.f, Lo), Iron);
        for (float X = 19290.f; X < 19920.f; X += 20.f) Bar(Look, FVector(X, 5560.f, Lo + .5f), FVector(X, 5680.f, Lo + .5f), 2.f, Rust);
        for (const float Y : {5562.f, 5678.f}) FullRail(FVector(19300.f, Y, Lo), FVector(19900.f, Y, Lo));
        Culvert(FVector(H.X0, 5590.f, Lo + 90.f), FVector(1, 0, 0));
        Drum(FVector(H.X1 - 70.f, H.Y0 + 80.f, Lo)); Drum(FVector(H.X1 - 140.f, H.Y0 + 70.f, Lo)); Crate(FVector(H.X0 + 90.f, H.Y0 + 90.f, Lo), 70.f);
        // two pallets against the south wall
        for (const float X : {19200.f, 19340.f})
            for (float Z = 10.f; Z < 120.f; Z += 22.f) Block(S, FVector(X, H.Y0 + 6.f, Lo + Z), FVector(X + 110.f, H.Y0 + 24.f, Lo + Z + 9.f), Wood);
        SewerRoute.Add({FVector(20100.f, 5900.f, Lo), false});
        SewerRoute.Add({FVector(BX + 260.f, H.Y1 - 120.f, Lo), false});
    }

    // ---- canal B: north to the turn; its walk east first, then over a catwalk to the west
    {
        const float Y0 = Hall1.Y1, Y1 = Turn.Y0, Mid = (Y0 + Y1) * .5f;
        SewerVault(S, FVector2D(BX, Y0), FVector2D(BX, Y1), CanalHalf);
        // the walks: east from the hall to past the middle, west from before the middle to the turn (the water widens
        // where there is no walk)
        const float E = BX + CanalHalf, Wst = BX - CanalHalf;
        SewerFloor(S, Water, {Wst, Y0, E, Mid}, {{Wst - 1.f, Y0 - 1.f, BX + WaterHalf, Mid + 1.f}});
        SewerFloor(S, Water, {Wst, Mid, E, Mid + 600.f}, {{BX - WaterHalf, Mid - 1.f, BX + WaterHalf, Mid + 601.f}});
        SewerFloor(S, Water, {Wst, Mid + 600.f, E, Y1}, {{BX - WaterHalf, Mid + 599.f, E + 1.f, Y1 + 1.f}});
        // the crossing catwalk where both walks stand
        Block(S, FVector(BX - WaterHalf, Mid + 240.f, Lo - 8.f), FVector(BX + WaterHalf, Mid + 360.f, Lo), Iron);
        for (float Y = Mid + 242.f; Y < Mid + 360.f; Y += 20.f) Bar(Look, FVector(BX - WaterHalf, Y, Lo + .5f), FVector(BX + WaterHalf, Y, Lo + .5f), 2.f, Rust);
        for (const float Y : {Mid + 242.f, Mid + 358.f}) FullRail(FVector(BX - WaterHalf, Y, Lo), FVector(BX + WaterHalf, Y, Lo));
        Lamp(FVector(E, Y0 + 500.f, Lo + 210.f), FVector(-1, 0, 0));
        Lamp(FVector(Wst, Mid + 600.f, Lo + 210.f), FVector(1, 0, 0));
        Lamp(FVector(E, Y1 - 300.f, Lo + 210.f), FVector(-1, 0, 0));
        Culvert(FVector(Wst, Y0 + 700.f, Lo + 90.f), FVector(1, 0, 0));
        Culvert(FVector(E, Mid + 900.f, Lo + 90.f), FVector(-1, 0, 0));
        Pipe(FVector(Wst + 16.f, Y0, Lo + 190.f), FVector(Wst + 16.f, Y1, Lo + 190.f), 9.f);
        Pipe(FVector(E - 30.f, Y0, Lo + WallH + 70.f), FVector(E - 30.f, Y1, Lo + WallH + 70.f), 20.f);
        Crate(FVector(E - 70.f, Y0 + 1200.f, Lo), 64.f); Drum(FVector(Wst + 50.f, Y1 - 600.f, Lo));
        SewerRoute.Add({FVector(BX + 250.f, Mid + 300.f, Lo), false});
        SewerRoute.Add({FVector(BX - 250.f, Mid + 300.f, Lo), false});
        SewerRoute.Add({FVector(BX - 250.f, Y1 - 100.f, Lo), false});
    }

    // ---- the turn: the water bends west round a corner walk
    {
        const FRect2& T = Turn;
        // its walls: openings south (canal B) and west (canal C), and a vault like a canal's over it, both ways
        SewerHall(S, T, {{0, BX, CanalHalf}, {2, CY, CanalHalf}});
        SewerFloor(S, Water, T, {{BX - WaterHalf, T.Y0 - 1.f, BX + WaterHalf, CY + WaterHalf}, {T.X0 - 1.f, CY - WaterHalf, BX + WaterHalf, CY + WaterHalf}});
        Lamp(FVector(T.X1, CY, Lo + 240.f), FVector(-1, 0, 0), 2.2f);
        // the walk crosses canal C's water at the corner on a catwalk to its north side
        Block(S, FVector(T.X0 + 60.f, CY - WaterHalf, Lo - 8.f), FVector(T.X0 + 180.f, CY + WaterHalf, Lo), Iron);
        for (float Y = CY - WaterHalf + 2.f; Y < CY + WaterHalf; Y += 20.f) Bar(Look, FVector(T.X0 + 60.f, Y, Lo + .5f), FVector(T.X0 + 180.f, Y, Lo + .5f), 2.f, Rust);
        for (const float X : {T.X0 + 62.f, T.X0 + 178.f}) FullRail(FVector(X, CY - WaterHalf, Lo), FVector(X, CY + WaterHalf, Lo));
        SewerRoute.Add({FVector(T.X0 + 120.f, CY - 260.f, Lo), false});
        SewerRoute.Add({FVector(T.X0 + 120.f, CY + 260.f, Lo), false});
    }

    // ---- canal C (S2): the longest, west to hall 2; its north walk broken by gaps over the water he jumps
    {
        const float X0 = Hall2.X1, X1 = Turn.X0, N = CY + CanalHalf, Sth = CY - CanalHalf;
        SewerVault(S, FVector2D(X1, CY), FVector2D(X0, CY), CanalHalf);
        TArray<FRect2> Wet = {{X0 - 1.f, CY - WaterHalf, X1 + 1.f, CY + WaterHalf}};
        // the gaps: where the walk has fallen in (110 cm), and the south walk only in short pieces
        TArray<float> Gaps = {18300.f, 17300.f, 16500.f, 16000.f};
        for (const float G : Gaps) Wet.Add({G - 55.f, CY + WaterHalf - 1.f, G + 55.f, N + 1.f});
        Wet.Add({X0 - 1.f, Sth - 1.f, 17800.f, CY - WaterHalf + 1.f});
        SewerFloor(S, Water, {X0, Sth, X1, N}, Wet);
        float Prev = X1;
        for (const float G : Gaps)
        {
            SewerRoute.Add({FVector(G + 90.f, CY + 220.f, Lo), false});
            SewerRoute.Add({FVector(G - 90.f, CY + 220.f, Lo), true});   // (jump to here)
            // fallen bricks in the water at the gap
            for (int32 I = 0; I < 3; ++I) Block(Look, FVector(G - 40.f + I * 30.f, CY + WaterHalf + 20.f + I * 25.f, Bed), FVector(G - 15.f + I * 30.f, CY + WaterHalf + 45.f + I * 25.f, WaterZ - 10.f + I * 4.f), OldBrick);
            Prev = G;
        }
        for (float X = X1 - 400.f; X > X0 + 200.f; X -= 900.f)
        {
            const bool bN = static_cast<int32>((X1 - X) / 900.f) % 2 == 0;
            Lamp(FVector(X, bN ? N : Sth, Lo + 210.f), FVector(0, bN ? -1.f : 1.f, 0));
        }
        Culvert(FVector(18800.f, Sth, Lo + 90.f), FVector(0, 1, 0));
        Culvert(FVector(16800.f, N, Lo + 90.f), FVector(0, -1, 0));
        Culvert(FVector(15900.f, Sth, Lo + 90.f), FVector(0, 1, 0));
        for (const float Z : {Lo + 170.f, Lo + 200.f}) Pipe(FVector(X1, N - 14.f, Z), FVector(X0, N - 14.f, Z), 8.f);
        Pipe(FVector(X1, Sth + 30.f, Lo + WallH + 80.f), FVector(X0, Sth + 30.f, Lo + WallH + 80.f), 26.f);
        Crate(FVector(18700.f, N - 40.f, Lo), 58.f); Drum(FVector(17650.f, N - 35.f, Lo)); Crate(FVector(15700.f, N - 40.f, Lo), 60.f);
        Crate(FVector(18950.f, Sth + 60.f, Lo), 50.f);
        SewerRoute.Add({FVector(X0 + 150.f, CY + 220.f, Lo), false});
    }

    // ---- hall 2 (S2's junction): the water ends in a drain; a ladder up to a catwalk round two walls under its grate;
    //      the way on (S3, the toxic works) behind a shut iron gate in the west wall
    {
        const FRect2& H = Hall2;
        SewerHall(S, H, {{3, CY, CanalHalf}, {2, CY, 200.f}});
        const FRect2 Drain = {14700.f, CY - WaterHalf, H.X1 + 1.f, CY + WaterHalf};
        SewerFloor(S, Water, H, {Drain});
        for (float Y = CY - WaterHalf + 10.f; Y < CY + WaterHalf; Y += 16.f) Bar(Look, FVector(14700.f, Y, WaterZ + 6.f), FVector(14780.f, Y, WaterZ + 6.f), 3.f, Iron);   // the drain's grille
        // the gate: a deep doorway in the west wall. (2026-12-10, S3) Its iron gate stands open, swung back against the ramp
        // tunnel's north wall; the toxic works lie beyond (BuildToxicWorks).
        Block(S, FVector(H.X0 - 120.f, CY - 200.f, Lo + 330.f), FVector(H.X0, CY + 200.f, Lo + 470.f), OldBrick);
        for (const float Sd : {-1.f, 1.f}) Block(S, FVector(H.X0 - 120.f, CY + Sd * 200.f - (Sd > 0 ? 0.f : 30.f), Bed), FVector(H.X0, CY + Sd * 200.f + (Sd > 0 ? 30.f : 0.f), Lo + 470.f), OldBrick);
        Block(S, FVector(H.X0 - 120.f, CY - 200.f, Bed - 40.f), FVector(H.X0, CY + 200.f, Lo), Damp);
        {
            const float Y = CY + 184.f, Xh = GateX + 4.f;   // the leaf, hinged at the doorway's north-west corner
            for (float X = Xh - 18.f; X > Xh - 390.f; X -= 18.f) Bar(Look, FVector(X, Y, Lo + 4.f), FVector(X, Y, Lo + 326.f), 4.f, Iron);
            for (const float Z : {Lo + 40.f, Lo + 170.f, Lo + 300.f}) Bar(S, FVector(Xh, Y, Z), FVector(Xh - 395.f, Y, Z), 7.f, Iron);
            Bar(Look, FVector(Xh - 60.f, Y - 6.f, Lo + 150.f), FVector(Xh - 60.f, Y - 6.f, Lo + 200.f), 10.f, Rust);   // the broken lock
        }
        // the catwalk: along the north wall and the west wall's north half, under the grate in the north-west corner
        const float CatZ = Lo + 520.f;
        Block(S, FVector(H.X0, H.Y1 - 220.f, CatZ - 10.f), FVector(H.X1 - 300.f, H.Y1, CatZ), Iron);
        Block(S, FVector(H.X0, CY + 260.f, CatZ - 10.f), FVector(H.X0 + 220.f, H.Y1 - 220.f, CatZ), Iron);
        for (float X = H.X0 + 20.f; X < H.X1 - 300.f; X += 22.f) Bar(Look, FVector(X, H.Y1 - 220.f, CatZ + .5f), FVector(X, H.Y1, CatZ + .5f), 2.f, Rust);
        Bar(S, FVector(H.X0 + 220.f, H.Y1 - 220.f, CatZ + 100.f), FVector(H.X1 - 440.f, H.Y1 - 220.f, CatZ + 100.f), 5.f, Rust);   // (open over the ladder)
        Bar(S, FVector(H.X0 + 220.f, CY + 260.f, CatZ + 100.f), FVector(H.X0 + 220.f, H.Y1 - 220.f, CatZ + 100.f), 5.f, Rust);
        Bar(S, FVector(H.X1 - 300.f, H.Y1 - 220.f, CatZ + 100.f), FVector(H.X1 - 300.f, H.Y1, CatZ + 100.f), 5.f, Rust);
        Bar(S, FVector(H.X0, CY + 260.f, CatZ + 100.f), FVector(H.X0 + 220.f, CY + 260.f, CatZ + 100.f), 5.f, Rust);
        for (float X = H.X0 + 300.f; X < H.X1 - 300.f; X += 160.f) Bar(Look, FVector(X, H.Y1 - 220.f, CatZ), FVector(X, H.Y1 - 220.f, CatZ + 100.f), 4.f, Rust);
        AddLadder(Look, FVector(H.X1 - 380.f, H.Y1 - 220.f - 20.5f, Lo), FVector(0, -1, 0), CatZ, FVector(H.X1 - 380.f, H.Y1 - 220.f, CatZ));
        const FVector Grate(H.X0 + 160.f, H.Y1 - 160.f, Lo + HallH);
        for (int32 I = 0; I < 20; ++I)
        {
            const float A0 = 2.f * PI * I / 20.f, A1 = 2.f * PI * (I + 1) / 20.f;
            Bar(Look, Grate + FVector(FMath::Cos(A0) * 95.f, FMath::Sin(A0) * 95.f, -6.f), Grate + FVector(FMath::Cos(A1) * 95.f, FMath::Sin(A1) * 95.f, -6.f), 12.f, Rust);
        }
        for (float Q = -80.f; Q <= 80.f; Q += 20.f) { const float W = FMath::Sqrt(95.f * 95.f - Q * Q); Bar(Look, Grate + FVector(Q, -W, -4.f), Grate + FVector(Q, W, -4.f), 3.f, Rust); Bar(Look, Grate + FVector(-W, Q, -4.f), Grate + FVector(W, Q, -4.f), 3.f, Rust); }
        Can(Look, Grate + FVector(0, 0, 40.f), 90.f, 4.f, 20, K(KGlow, .9f, .62f, .32f));
        if (auto* Shaft = NewObject<USpotLightComponent>(this))
        {
            Shaft->SetupAttachment(RootComponent); Shaft->SetRelativeLocation(Grate + FVector(0, 0, 30.f)); Shaft->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
            Shaft->SetMobility(EComponentMobility::Movable); Shaft->SetIntensityUnits(ELightUnits::Candelas); Shaft->SetIntensity(400.f);
            Shaft->SetAttenuationRadius(1500.f); Shaft->SetInnerConeAngle(8.f); Shaft->SetOuterConeAngle(16.f);
            Shaft->SetLightColor(FLinearColor(1.f, .74f, .45f)); Shaft->SetVolumetricScatteringIntensity(4.f); Shaft->SetCastShadows(true);
            Shaft->RegisterComponent(); ++Lights;
        }
        Lamp(FVector(H.X1, H.Y0 + 300.f, Lo + 240.f), FVector(-1, 0, 0), 2.2f);
        Lamp(FVector(H.X0, H.Y0 + 300.f, Lo + 240.f), FVector(1, 0, 0), 2.2f);
        Lamp(FVector(H.X0 + 700.f, H.Y0, Lo + 240.f), FVector(0, 1, 0), 2.2f);
        Lamp(FVector(H.X1 - 700.f, H.Y1, Lo + 240.f), FVector(0, -1, 0), 2.2f);
        Culvert(FVector(H.X0 + 900.f, H.Y0, Lo + 90.f), FVector(0, 1, 0));
        Drum(FVector(H.X0 + 120.f, H.Y0 + 120.f, Lo)); Crate(FVector(H.X0 + 240.f, H.Y0 + 90.f, Lo), 70.f); Crate(FVector(H.X0 + 250.f, H.Y0 + 90.f, Lo + 70.f), 44.f);
        SewerRoute.Add({FVector(14600.f, CY + 300.f, Lo), false});
    }

    // ---- sounds: the culverts' spill (looping, heard close), and the rats
    if (USoundWave* Spill = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FeyFalls_00.SFX_FeyFalls_00")))
    {
        Spill->bLooping = true;
        auto* Att = NewObject<USoundAttenuation>(this);
        Att->Attenuation.bAttenuate = true; Att->Attenuation.bSpatialize = true;
        Att->Attenuation.AttenuationShape = EAttenuationShape::Sphere; Att->Attenuation.AttenuationShapeExtents = FVector(150.f, 0, 0);
        Att->Attenuation.FalloffDistance = 1400.f;
        for (const FVector& P : SewerSounds)
            if (UAudioComponent* A = UGameplayStatics::SpawnSoundAttached(Spill, RootComponent, NAME_None, P, EAttachLocation::KeepRelativeOffset, false, .35f, FMath::FRandRange(.85f, 1.1f), 0.f, Att))
                SewerSpills.Add(A);
    }
    else ++Missing;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_BUILT route=%d lights=%d spills=%d"), SewerRoute.Num(), Lights, SewerSounds.Num());
}

void ACitySetting::PlaceSewerRats()
{
    // The rats (CITY.md "Sewer rats"): on the walks, by the clutter, two to a place.
    const FVector At[] = {{22600.f, AY - 260.f, Lo}, {21000.f, AY + 260.f, Lo}, {19100.f, 4900.f, Lo}, {20200.f, 6000.f, Lo},
                          {BX + 250.f, 7400.f, Lo}, {BX - 250.f, 8800.f, Lo}, {18000.f, CY + 260.f, Lo}, {16700.f, CY + 260.f, Lo},
                          {14400.f, 9700.f, Lo}, {14300.f, 10750.f, Lo},   // (2026-12-10: off the hall spot, 15100/10600)
                          // S3: the works' far corners, away from its two spots
                          {9400.f, 10750.f, Lo2}, {11500.f, 8800.f, Lo2}};
    for (const FVector& P : At)
        if (AEnemyRat* R = AEnemyRat::PlaceAt(GetWorld(), CityWorld(P + FVector(0, 0, 40.f)), FMath::FRandRange(0.f, 360.f)))
        {
            R->GetCharacterMovement()->bCanWalkOffLedges = false;   // (they keep to the walks: never off into the water)
            SewerRats.Add(R);
        }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_RATS placed=%d of=%d"), SewerRats.Num(), static_cast<int32>(UE_ARRAY_COUNT(At)));
}

// ======================================================================================================================
// S3, the toxic works (Claude, 2026-12-10; CITY.md "Sewer" S3, References/City/sewer-toxic.png; the 2D game's PHASE-11.md
// sections 7 and 8). Through hall 2's open gate a riveted iron tunnel runs west and ramps down 3.5 m to the works: a tall
// chamber where a broken outfall pours glowing green sludge into a basin, and the sludge runs in channels across the floor
// (it slows him and costs Sanity: he jumps the narrow one and crosses the wide one on a steel plate, or wades). Catwalks with
// rails, a ladder, valve wheels, a radiation sign, floor grates, barrels and pallets; a round grate in the roof with the
// street's light through it. South of it the cistern, whose floor has fallen into the Astral: the way on is a run of
// committed jumps between the tops of broken pillars and pipe stubs, three rests and three turns, to a ledge in its east
// wall and a passage on (to S4, the alligator's reach: its gate open since 2026-12-10). A fall is an Astral death; he re-forms at
// the works' spot by the cistern's door.
// ======================================================================================================================

namespace
{
    const FColor WConc = K(KRender, .36f, .35f, .32f), WDark = K(KRender, .2f, .2f, .19f), WRivet = K(KRender, .2f, .15f, .11f);
    const FColor WYellow = K(KPaint, .85f, .66f, .07f), WBlack = K(KPaint, .02f, .02f, .02f), WHazard = K(KPaint, .8f, .6f, .05f);
    const FColor WAstral = K(KGlow, .2f, .5f, .8f), WDrumYellow = K(KMetal, .5f, .38f, .05f);

    // A walled room on floor FZ: four walls from Bottom to FZ+H with square openings (side 0 S, 1 N, 2 W, 3 E; centre;
    // half width; height over FZ), and a ceiling.
    struct FWorksDoor { int32 Side; float Mid; float Half; float H; };
    void WorksRoom(FMapSurf& S, const FRect2& R, float FZ, float H, float Bottom, const TArray<FWorksDoor>& Doors, const FColor& Col)
    {
        const float Top = FZ + H;
        for (int32 Side = 0; Side < 4; ++Side)
        {
            const bool bX = Side < 2;
            const float Fixed = Side == 0 ? R.Y0 : Side == 1 ? R.Y1 : Side == 2 ? R.X0 : R.X1;
            const float Out = (Side == 0 || Side == 2) ? -40.f : 40.f;
            const float F0 = FMath::Min(Fixed, Fixed + Out), F1 = FMath::Max(Fixed, Fixed + Out);
            auto Wall = [&](float U0, float U1, float Z0, float Z1)
            {
                if (U1 - U0 < 1.f || Z1 - Z0 < 1.f) return;
                if (bX) Block(S, FVector(U0, F0, Z0), FVector(U1, F1, Z1), Col); else Block(S, FVector(F0, U0, Z0), FVector(F1, U1, Z1), Col);
            };
            TArray<FWorksDoor> Cuts; for (const FWorksDoor& D : Doors) if (D.Side == Side) Cuts.Add(D);
            Cuts.Sort([](const FWorksDoor& P, const FWorksDoor& Q) { return P.Mid < Q.Mid; });
            float U = (bX ? R.X0 : R.Y0) - 40.f;
            for (const FWorksDoor& D : Cuts)
            {
                Wall(U, D.Mid - D.Half, Bottom, Top);
                Wall(D.Mid - D.Half, D.Mid + D.Half, FZ + D.H, Top);
                Wall(D.Mid - D.Half, D.Mid + D.Half, Bottom, FZ - 200.f);
                U = D.Mid + D.Half;
            }
            Wall(U, (bX ? R.X1 : R.Y1) + 40.f, Bottom, Top);
        }
        Block(S, FVector(R.X0 - 40.f, R.Y0 - 40.f, Top), FVector(R.X1 + 40.f, R.Y1 + 40.f, Top + 40.f), WDark);
    }
    // A cylinder's side from A to B (outward faces).
    void WorksTube(FMapSurf& S, const FVector& A, const FVector& B, float R, int32 Segs, const FColor& Col)
    {
        const FVector X = (B - A).GetSafeNormal();
        const FVector Y = (FMath::Abs(X.Z) > .95f ? FVector::RightVector : FVector::CrossProduct(FVector::UpVector, X)).GetSafeNormal(), Z = FVector::CrossProduct(X, Y);
        for (int32 I = 0; I < Segs; ++I)
        {
            const float A0 = 2.f * PI * I / Segs, A1 = 2.f * PI * (I + 1) / Segs, Am = (A0 + A1) * .5f;
            const FVector D0 = Y * FMath::Cos(A0) + Z * FMath::Sin(A0), D1 = Y * FMath::Cos(A1) + Z * FMath::Sin(A1);
            S.Face(A + D0 * R, B + D0 * R, B + D1 * R, A + D1 * R, Y * FMath::Cos(Am) + Z * FMath::Sin(Am), Col);
        }
    }
    // A flat ring sector facing Nrm (R0 = 0: a disc sector), as quads.
    void WorksDisc(FMapSurf& S, const FVector& C, const FVector& Nrm, float R0, float R1, float A0, float A1, int32 Segs, const FColor& Col)
    {
        const FVector U = (FMath::Abs(Nrm.Z) > .9f ? FVector::ForwardVector : FVector::CrossProduct(FVector::UpVector, Nrm)).GetSafeNormal(), V = FVector::CrossProduct(Nrm, U);
        for (int32 I = 0; I < Segs; ++I)
        {
            const float B0 = FMath::Lerp(A0, A1, float(I) / Segs), B1 = FMath::Lerp(A0, A1, float(I + 1) / Segs);
            const FVector D0 = U * FMath::Cos(B0) + V * FMath::Sin(B0), D1 = U * FMath::Cos(B1) + V * FMath::Sin(B1);
            S.Face(C + D0 * R0, C + D0 * R1, C + D1 * R1, C + D1 * R0, Nrm, Col);
        }
    }
    // A ribbon of sludge along a polyline on a floor at Z: its film (wavering edges), and its hazard line.
    void SludgeRibbon(FMapSurf& Sludge, const TArray<FVector2D>& Pts, float Half, float Z)
    {
        SludgeLines().Add({Pts, Half, Z});
        float Run = 0.f;
        for (int32 I = 0; I + 1 < Pts.Num(); ++I)
        {
            const FVector2D A = Pts[I], B = Pts[I + 1], D = (B - A).GetSafeNormal(), Nn(-D.Y, D.X);
            const float Len = static_cast<float>(FVector2D::Distance(A, B));
            const int32 Steps = FMath::Max(1, FMath::CeilToInt(Len / 35.f));
            auto W = [Half](float Rr, float Sd) { return Half * (.9f + .12f * FMath::Sin(Rr * .031f + Sd * 2.1f) + .06f * FMath::Sin(Rr * .087f + Sd)); };
            for (int32 J = 0; J < Steps; ++J)
            {
                const float U0 = Len * J / Steps, U1 = Len * (J + 1) / Steps;
                const float R0 = Run + U0, R1 = Run + U1;
                // (the ends of each run reach a little past the joint so the corners close)
                const FVector2D E0 = A + D * U0 - (J == 0 && I > 0 ? D * Half * .5f : FVector2D::ZeroVector);
                const FVector2D E1 = A + D * U1 + (J == Steps - 1 && I + 2 < Pts.Num() ? D * Half * .5f : FVector2D::ZeroVector);
                const FVector2D L0 = E0 + Nn * W(R0, 1.f), L1 = E1 + Nn * W(R1, 1.f), Q0 = E0 - Nn * W(R0, -1.f), Q1 = E1 - Nn * W(R1, -1.f);
                Sludge.Face(FVector(L0, Z), FVector(L1, Z), FVector(Q1, Z), FVector(Q0, Z), FVector::UpVector, FColor::White, 120.f);
            }
            Run += Len;
        }
    }
}

void ACitySetting::BuildToxicWorks(FMapSurf& S, FMapSurf& Look, FMapSurf& Sludge, FMapSurf& Deep)
{
    WorksRoute.Reset(); SludgeSounds.Reset();
    SludgeLines().Reset(); SludgePools().Reset(); SludgeSafe().Reset();
    int32 Lights = 0, Jumps = 0;
    auto Glow = [&](const FVector& At, const FLinearColor& Col, float Cd, float Radius)
    {
        if (auto* L = NewObject<UPointLightComponent>(this))
        {
            L->SetupAttachment(RootComponent); L->SetRelativeLocation(At); L->SetMobility(EComponentMobility::Movable);
            L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(Cd); L->SetAttenuationRadius(Radius); L->SetLightColor(Col);
            L->SetCastShadows(false); L->RegisterComponent(); Lamps.Add(L); ++Lights;
        }
    };
    auto Lamp = [&](const FVector& Wall, const FVector& Out, float Bright)
    {
        const FVector G = Wall + Out * 22.f;
        Bar(Look, Wall, G + FVector(0, 0, 10.f), 4.f, Iron);
        Can(Look, G - FVector(0, 0, 14.f), 9.f, 26.f, 8, Glass);
        for (int32 I = 0; I < 4; ++I) { const float A = I * HALF_PI; Bar(Look, G + FVector(FMath::Cos(A) * 11.f, FMath::Sin(A) * 11.f, -16.f), G + FVector(FMath::Cos(A) * 11.f, FMath::Sin(A) * 11.f, 14.f), 2.f, Iron); }
        // (2026-12-10, the user: "much dimmer and rougher looking ... a real vibe of a TNMT sewer") dimmer (was 90 cd), a low green
        // glow off the water under every other lamp, a tag or two on the wall beside it
        // (2026-12-10, the user: the works "too dark to complete") the works' lamps brighter than the canals' (were 90 cd, then 38)
        AddLamp(G + Out * 30.f, 140.f * Bright, 1400.f * FMath::Sqrt(Bright), true); ++Lights;
        const FVector Side = FVector::CrossProduct(FVector::UpVector, Out).GetSafeNormal();
        FRandomStream Tr(static_cast<int32>(Wall.X * 3.f + Wall.Y * 11.f));
        if (Lights % 2 == 0) AddColorLamp(Wall + Out * 160.f - FVector(0, 0, 230.f), FLinearColor(.35f, 1.f, .4f), 9.f, 650.f);
        for (const float Sd : {-1.f, 1.f})
            if (Tr.FRand() < .55f) { FSewerTag Tg; Tg.At = Wall + Out * 1.2f + Side * Sd * Tr.FRandRange(150.f, 260.f) - FVector(0, 0, Tr.FRandRange(70.f, 120.f)); Tg.N = Out; Tg.W = Tr.FRandRange(110.f, 170.f); SewerTags.Add(Tg); }
    };
    auto Drum = [&](const FVector& Foot, const FColor& Col) { Can(S, Foot, 26.f, 86.f, 12, Col); for (const float Z : {20.f, 66.f}) Can(Look, Foot + FVector(0, 0, Z), 27.5f, 4.f, 12, Rust); };
    auto Rail = [&](const FVector& A, const FVector& B)
    {
        Bar(S, A + FVector(0, 0, 95.f), B + FVector(0, 0, 95.f), 5.f, Rust);
        Bar(Look, A + FVector(0, 0, 50.f), B + FVector(0, 0, 50.f), 3.f, Rust);
        const FVector D = B - A; const int32 N = FMath::Max(1, FMath::RoundToInt(static_cast<float>(D.Size()) / 150.f));
        for (int32 I = 0; I <= N; ++I) Bar(Look, A + D * (float(I) / N), A + D * (float(I) / N) + FVector(0, 0, 95.f), 4.f, Rust);
    };
    auto Valve = [&](const FVector& C, const FVector& Nrm, float R)
    {
        const FVector U = FVector::CrossProduct(FVector::UpVector, Nrm).GetSafeNormal(), V = FVector::CrossProduct(Nrm, U);
        for (int32 I = 0; I < 14; ++I)
        {
            const float A0 = 2.f * PI * I / 14.f, A1 = 2.f * PI * (I + 1) / 14.f;
            Bar(Look, C + (U * FMath::Cos(A0) + V * FMath::Sin(A0)) * R, C + (U * FMath::Cos(A1) + V * FMath::Sin(A1)) * R, 5.f, K(KMetal, .32f, .08f, .05f));
        }
        for (int32 I = 0; I < 3; ++I) { const float A = I * PI / 3.f; Bar(Look, C - (U * FMath::Cos(A) + V * FMath::Sin(A)) * R, C + (U * FMath::Cos(A) + V * FMath::Sin(A)) * R, 3.f, Iron); }
        Bar(Look, C - Nrm * 30.f, C + Nrm * 4.f, 8.f, Iron);
    };
    // a pour of sludge from a lip curving down to Bottom (two sheets, the second a little inside, for body)
    auto Fall = [&](const FVector& Lip, const FVector& Out, float Half, float Bottom, float Reach)
    {
        const FVector Side = FVector::CrossProduct(FVector::UpVector, Out).GetSafeNormal();
        for (const float Off : {0.f, 9.f})
        {
            FVector Prev = Lip + Out * Off * .3f;
            float PrevH = Half - Off;
            for (int32 I = 1; I <= 10; ++I)
            {
                const float T = I / 10.f;
                const FVector P = Lip + Out * (Reach * FMath::Sqrt(T) + Off * .3f) - FVector(0, 0, (Lip.Z - Bottom) * T);
                const float Hh = Half * (1.f - .15f * T) - Off;
                TwoSided(Sludge, Prev - Side * PrevH, P - Side * Hh, P + Side * Hh, Prev + Side * PrevH, FColor::White);
                Prev = P; PrevH = Hh;
            }
        }
    };
    auto Grille = [&](const FRect2& R, float Z, bool bAlongX)
    {
        Block(Look, FVector(R.X0, R.Y0, Z - 30.f), FVector(R.X1, R.Y1, Z + .3f), Murk);
        if (bAlongX) for (float Y = R.Y0 + 6.f; Y < R.Y1; Y += 12.f) Bar(Look, FVector(R.X0, Y, Z + 1.f), FVector(R.X1, Y, Z + 1.f), 3.f, Iron);
        else for (float X = R.X0 + 6.f; X < R.X1; X += 12.f) Bar(Look, FVector(X, R.Y0, Z + 1.f), FVector(X, R.Y1, Z + 1.f), 3.f, Iron);
        Bar(Look, FVector(R.X0, R.Y0, Z + 1.f), FVector(R.X1, R.Y0, Z + 1.f), 6.f, Iron); Bar(Look, FVector(R.X0, R.Y1, Z + 1.f), FVector(R.X1, R.Y1, Z + 1.f), 6.f, Iron);
    };

    // ---- the ramp tunnel: riveted iron rings, flat at the walks' level from the gate, down a ramp, flat again into the works
    {
        const float Y0 = CY - 200.f, Y1 = CY + 200.f;
        auto FloorAt = [](float X) { return X >= RampTop ? Lo : X <= RampFoot ? Lo2 : FMath::Lerp(Lo2, Lo, (X - RampFoot) / (RampTop - RampFoot)); };
        // the floor: two flats and the ramp between (a sloped face)
        Block(S, FVector(RampTop, Y0, Lo - 40.f), FVector(GateX, Y1, Lo), WConc);
        Block(S, FVector(Works.X1, Y0, Lo2 - 40.f), FVector(RampFoot, Y1, Lo2), WConc);
        S.Face(FVector(RampFoot, Y0, Lo2), FVector(RampTop, Y0, Lo), FVector(RampTop, Y1, Lo), FVector(RampFoot, Y1, Lo2), FVector(-(Lo - Lo2), 0.f, RampTop - RampFoot).GetSafeNormal(), WConc);
        Block(S, FVector(RampFoot, Y0, Lo2 - 40.f), FVector(RampTop, Y1, Lo2 - 39.f), WConc);
        // hazard stripes at the ramp's head
        for (float Y = Y0 + 10.f; Y < Y1 - 20.f; Y += 60.f) Block(Look, FVector(RampTop - 4.f, Y, Lo + .2f), FVector(RampTop + 30.f, Y + 30.f, Lo + .6f), WHazard);
        // the walls (iron), and the roof following the floor 4.3 m over it
        for (const float Sd : {-1.f, 1.f})
        {
            const float Ya = Sd < 0 ? Y0 - 40.f : Y1, Yb = Sd < 0 ? Y0 : Y1 + 40.f;
            Block(S, FVector(Works.X1, Ya, Lo2 - 40.f), FVector(GateX, Yb, Lo + 470.f), WRivet);
        }
        constexpr float Roof = 430.f;
        Block(S, FVector(RampTop, Y0 - 40.f, Lo + Roof), FVector(GateX, Y1 + 40.f, Lo + Roof + 40.f), WRivet);
        Block(S, FVector(Works.X1, Y0 - 40.f, Lo2 + Roof), FVector(RampFoot, Y1 + 40.f, Lo2 + Roof + 40.f), WRivet);
        S.Face(FVector(RampFoot, Y0, Lo2 + Roof), FVector(RampTop, Y0, Lo + Roof), FVector(RampTop, Y1, Lo + Roof), FVector(RampFoot, Y1, Lo2 + Roof), FVector(Lo - Lo2, 0.f, -(RampTop - RampFoot)).GetSafeNormal(), WRivet);
        Block(S, FVector(RampFoot, Y0 - 40.f, Lo + Roof + 40.f), FVector(RampTop, Y1 + 40.f, Lo + Roof + 80.f), WRivet);   // (over the slope: no light through)
        // the rings: a horseshoe every 2.5 m, standing on the floor, its crown under the roof
        for (float X = GateX - 120.f; X > Works.X1 + 60.f; X -= 250.f)
        {
            const float F = FloorAt(X);
            for (const float Y : {Y0 + 9.f, Y1 - 9.f}) Bar(Look, FVector(X, Y, F), FVector(X, Y, F + 220.f), 18.f, Rust);
            for (int32 I = 0; I < 10; ++I)
            {
                const float A0 = PI * I / 10.f, A1 = PI * (I + 1) / 10.f;
                Bar(Look, FVector(X, CY - FMath::Cos(A0) * 191.f, F + 220.f + FMath::Sin(A0) * 191.f), FVector(X, CY - FMath::Cos(A1) * 191.f, F + 220.f + FMath::Sin(A1) * 191.f), 18.f, Rust);
            }
        }
        Lamp(FVector(12900.f, Y1, FloorAt(12900.f) + 230.f), FVector(0, -1, 0), 1.6f);
        Lamp(FVector(12150.f, Y0, Lo2 + 230.f), FVector(0, 1, 0), 1.6f);
        for (const float Z : {170.f, 196.f}) Bar(Look, FVector(GateX, Y0 + 16.f, Lo + Z), FVector(RampTop, Y0 + 16.f, Lo + Z), 9.f, Rust);
        WorksRoute.Add({FVector(13500.f, CY, Lo), false});
        WorksRoute.Add({FVector(12250.f, CY, Lo2), false});
    }

    // ---- the works chamber
    {
        const FRect2& W = Works; const float FZ = Lo2;
        WorksRoom(S, W, FZ, WorksH, FZ - 40.f, {{3, CY, 200.f, 430.f}, {0, 10000.f, 200.f, 450.f}}, OldBrick);
        Block(S, FVector(W.X0, W.Y0, FZ - 40.f), FVector(W.X1, W.Y1, FZ), WConc);
        // iron ribs in the walls and across the roof (the reference's riveted rings), every 4 m
        for (float X = W.X0 + 400.f; X < W.X1 - 100.f; X += 400.f)
        {
            for (const float Y : {W.Y0 + 9.f, W.Y1 - 9.f}) Bar(Look, FVector(X, Y, FZ), FVector(X, Y, FZ + WorksH), 24.f, WRivet);
            Bar(Look, FVector(X, W.Y0, FZ + WorksH - 12.f), FVector(X, W.Y1, FZ + WorksH - 12.f), 24.f, WRivet);
        }
        for (float Y = W.Y0 + 400.f; Y < W.Y1 - 100.f; Y += 400.f) Bar(Look, FVector(W.X0 + 9.f, Y, FZ), FVector(W.X0 + 9.f, Y, FZ + WorksH), 24.f, WRivet);

        // the outfall: a big broken pipe out of the north wall, pouring into a walled basin
        const float PX = 10450.f, PZ = FZ + 380.f, PR = 110.f;
        WorksTube(Look, FVector(PX, W.Y1 + 30.f, PZ), FVector(PX, W.Y1 - 120.f, PZ), PR, 18, Rust);
        WorksDisc(Look, FVector(PX, W.Y1 - 119.f, PZ), FVector(0, -1, 0), 0.f, PR - 4.f, 0.f, 2.f * PI, 18, Murk);
        for (const float Y : {W.Y1 - 20.f, W.Y1 - 110.f}) WorksTube(Look, FVector(PX, Y + 6.f, PZ), FVector(PX, Y - 6.f, PZ), PR + 9.f, 18, Iron);   // flanges
        Bar(Look, FVector(PX - 80.f, W.Y1 - 60.f, PZ - PR), FVector(PX - 80.f, W.Y1 - 60.f, FZ), 12.f, Iron);   // a strut under it
        const FRect2 Basin = {10150.f, 10740.f, 10750.f, W.Y1};
        constexpr float BasinH = 45.f;
        Block(S, FVector(Basin.X0, Basin.Y0, FZ), FVector(Basin.X0 + 25.f, Basin.Y1, FZ + BasinH + 6.f), WConc);
        Block(S, FVector(Basin.X1 - 25.f, Basin.Y0, FZ), FVector(Basin.X1, Basin.Y1, FZ + BasinH + 6.f), WConc);
        // its south kerb, broken where the sludge spills out into the first channel
        Block(S, FVector(Basin.X0, Basin.Y0, FZ), FVector(10500.f, Basin.Y0 + 25.f, FZ + BasinH + 6.f), WConc);
        Block(S, FVector(10600.f, Basin.Y0, FZ), FVector(Basin.X1, Basin.Y0 + 25.f, FZ + BasinH + 6.f), WConc);
        Block(S, FVector(Basin.X0 + 25.f, Basin.Y0 + 25.f, FZ), FVector(Basin.X1 - 25.f, Basin.Y1, FZ + BasinH - 10.f), WDark);
        Block(S, FVector(10500.f, Basin.Y0, FZ), FVector(10600.f, Basin.Y0 + 25.f, FZ + BasinH - 10.f), WDark);
        const FRect2 PoolIn = {Basin.X0 + 25.f, Basin.Y0 + 25.f, Basin.X1 - 25.f, Basin.Y1};
        Sludge.Face(FVector(PoolIn.X0, PoolIn.Y0, FZ + BasinH - 8.f), FVector(PoolIn.X1, PoolIn.Y0, FZ + BasinH - 8.f), FVector(PoolIn.X1, PoolIn.Y1, FZ + BasinH - 8.f), FVector(PoolIn.X0, PoolIn.Y1, FZ + BasinH - 8.f), FVector::UpVector, FColor::White, 120.f);
        SludgePools().Add({PoolIn, FZ + BasinH - 10.f});
        // the spill over the broken kerb, down to the floor
        Sludge.Face(FVector(10495.f, Basin.Y0 + 26.f, FZ + BasinH - 8.f), FVector(10605.f, Basin.Y0 + 26.f, FZ + BasinH - 8.f), FVector(10600.f, Basin.Y0 - 30.f, FZ + 1.5f), FVector(10500.f, Basin.Y0 - 30.f, FZ + 1.5f), FVector(0, -1, 1).GetSafeNormal(), FColor::White, 120.f);
        Fall(FVector(PX, W.Y1 - 118.f, PZ - PR + 12.f), FVector(0, -1, 0), 62.f, FZ + BasinH - 8.f, 120.f);
        SludgeSounds.Add(FVector(PX, W.Y1 - 220.f, FZ + 80.f));
        Glow(FVector(PX, W.Y1 - 300.f, FZ + 160.f), FLinearColor(.45f, 1.f, .12f), 16.f, 900.f);

        // the channels: A runs south from the basin (90 cm: a jump at a run); B west across the floor (160 cm) to a drain in
        // the west wall, a steel plate laid over it (the dry way); puddles by the basin
        SludgeRibbon(Sludge, {{10550.f, 10740.f}, {10525.f, 10500.f}, {10575.f, 10260.f}, {10540.f, 10000.f}, {10565.f, 9700.f}, {10535.f, 9420.f}, {10550.f, 9280.f}}, 40.f, FZ + 1.5f);
        SludgeRibbon(Sludge, {{10560.f, 9280.f}, {10300.f, 9305.f}, {10000.f, 9260.f}, {9700.f, 9290.f}, {9400.f, 9270.f}, {9100.f, 9290.f}, {9000.f, 9280.f}}, 80.f, FZ + 1.5f);
        SludgeRibbon(Sludge, {{10300.f, 10600.f}, {10180.f, 10560.f}, {10120.f, 10450.f}}, 32.f, FZ + 1.5f);
        SludgeRibbon(Sludge, {{10760.f, 10660.f}, {10880.f, 10560.f}}, 28.f, FZ + 1.5f);
        const FRect2 Plate = {9640.f, 9150.f, 9760.f, 9420.f};
        Block(S, FVector(Plate.X0, Plate.Y0, FZ), FVector(Plate.X1, Plate.Y1, FZ + 3.f), K(KMetal, .2f, .19f, .17f));
        SludgeSafe().Add(Plate);
        Grille({W.X0 + 10.f, 9180.f, W.X0 + 70.f, 9380.f}, FZ, false);
        for (const float X : {10200.f, 9300.f}) Glow(FVector(X, 9280.f, FZ + 140.f), FLinearColor(.45f, 1.f, .12f), 8.f, 650.f);
        Glow(FVector(10560.f, 9900.f, FZ + 140.f), FLinearColor(.45f, 1.f, .12f), 8.f, 600.f);
        SludgeSounds.Add(FVector(9050.f, 9280.f, FZ + 30.f));

        // a big floor grate, and the round grate in the roof over it with the street's light
        Grille({10900.f, 9500.f, 11300.f, 9900.f}, FZ, true);
        const FVector Grate(11100.f, 9700.f, FZ + WorksH);
        for (int32 I = 0; I < 20; ++I)
        {
            const float A0 = 2.f * PI * I / 20.f, A1 = 2.f * PI * (I + 1) / 20.f;
            Bar(Look, Grate + FVector(FMath::Cos(A0) * 110.f, FMath::Sin(A0) * 110.f, -6.f), Grate + FVector(FMath::Cos(A1) * 110.f, FMath::Sin(A1) * 110.f, -6.f), 14.f, Rust);
        }
        for (float Q = -90.f; Q <= 90.f; Q += 22.f) { const float Wd = FMath::Sqrt(110.f * 110.f - Q * Q); Bar(Look, Grate + FVector(Q, -Wd, -4.f), Grate + FVector(Q, Wd, -4.f), 3.f, Rust); }
        Can(Look, Grate + FVector(0, 0, 41.f), 105.f, 4.f, 20, K(KGlow, .9f, .7f, .4f));
        if (auto* Shaft = NewObject<USpotLightComponent>(this))
        {
            Shaft->SetupAttachment(RootComponent); Shaft->SetRelativeLocation(Grate + FVector(0, 0, 30.f)); Shaft->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
            Shaft->SetMobility(EComponentMobility::Movable); Shaft->SetIntensityUnits(ELightUnits::Candelas); Shaft->SetIntensity(500.f);
            Shaft->SetAttenuationRadius(1700.f); Shaft->SetInnerConeAngle(8.f); Shaft->SetOuterConeAngle(17.f);
            Shaft->SetLightColor(FLinearColor(.85f, .9f, .6f)); Shaft->SetVolumetricScatteringIntensity(5.f); Shaft->SetCastShadows(true);
            Shaft->RegisterComponent(); ++Lights;
        }

        // the catwalk along the north wall's west half and down the west wall, a ladder up to it, and what is on it
        const float CatZ = FZ + 520.f;
        Block(S, FVector(W.X0, W.Y1 - 240.f, CatZ - 10.f), FVector(10000.f, W.Y1, CatZ), Iron);
        Block(S, FVector(W.X0, 9800.f, CatZ - 10.f), FVector(W.X0 + 240.f, W.Y1 - 240.f, CatZ), Iron);
        for (float X = W.X0 + 15.f; X < 10000.f; X += 22.f) Bar(Look, FVector(X, W.Y1 - 240.f, CatZ + .5f), FVector(X, W.Y1, CatZ + .5f), 2.f, Rust);
        for (float Y = 9815.f; Y < W.Y1 - 240.f; Y += 22.f) Bar(Look, FVector(W.X0, Y, CatZ + .5f), FVector(W.X0 + 240.f, Y, CatZ + .5f), 2.f, Rust);
        Rail(FVector(W.X0 + 400.f, W.Y1 - 240.f, CatZ), FVector(10000.f, W.Y1 - 240.f, CatZ));   // (open over the ladder)
        Rail(FVector(10000.f, W.Y1 - 240.f, CatZ), FVector(10000.f, W.Y1, CatZ));
        Rail(FVector(W.X0 + 240.f, 9800.f, CatZ), FVector(W.X0 + 240.f, W.Y1 - 240.f, CatZ));
        Rail(FVector(W.X0, 9800.f, CatZ), FVector(W.X0 + 240.f, 9800.f, CatZ));
        for (float X = W.X0 + 300.f; X < 10000.f; X += 300.f) Bar(Look, FVector(X, W.Y1 - 230.f, CatZ - 10.f), FVector(X, W.Y1, CatZ - 120.f), 6.f, Rust);
        AddLadder(Look, FVector(W.X0 + 320.f, W.Y1 - 240.f - 20.5f, FZ), FVector(0, -1, 0), CatZ, FVector(W.X0 + 320.f, W.Y1 - 240.f, CatZ));
        CigPockets.Add(FVector(W.X0 + 120.f, 9900.f, CatZ));
        // pipes along the north wall over the catwalk, with a valve wheel; a vertical pipe and valve by the east door
        for (const float Z : {CatZ + 160.f, CatZ + 230.f}) Bar(Look, FVector(W.X0, W.Y1 - 22.f, Z), FVector(W.X1, W.Y1 - 22.f, Z), Z > CatZ + 200.f ? 26.f : 16.f, Rust);
        Valve(FVector(9500.f, W.Y1 - 60.f, CatZ + 150.f), FVector(0, -1, 0), 26.f);
        Bar(Look, FVector(W.X1 - 30.f, 10500.f, FZ), FVector(W.X1 - 30.f, 10500.f, FZ + WorksH), 34.f, Rust);
        Valve(FVector(W.X1 - 70.f, 10500.f, FZ + 140.f), FVector(-1, 0, 0), 30.f);
        Bar(Look, FVector(W.X1 - 30.f, 10500.f, FZ + 140.f), FVector(W.X1 - 66.f, 10500.f, FZ + 140.f), 14.f, Iron);
        // the radiation sign on the north wall, over the catwalk
        {
            const FVector C(9600.f, W.Y1 - 1.f, CatZ + 300.f), Nrm(0, -1, 0);
            WorksDisc(Look, C, Nrm, 0.f, 95.f, 0.f, 2.f * PI, 24, WYellow);
            WorksDisc(Look, C + Nrm * .6f, Nrm, 0.f, 15.f, 0.f, 2.f * PI, 12, WBlack);
            for (int32 I = 0; I < 3; ++I) { const float A = HALF_PI + I * 2.f * PI / 3.f; WorksDisc(Look, C + Nrm * .6f, Nrm, 22.f, 80.f, A - PI / 6.f, A + PI / 6.f, 6, WBlack); }
            WorksDisc(Look, C + Nrm * .3f, Nrm, 95.f, 103.f, 0.f, 2.f * PI, 24, WBlack);
        }
        // lamps, barrels, pallets, crates
        Lamp(FVector(W.X1, 9000.f, FZ + 260.f), FVector(-1, 0, 0), 2.4f);
        Lamp(FVector(W.X0, 9000.f, FZ + 260.f), FVector(1, 0, 0), 2.4f);
        Lamp(FVector(11300.f, W.Y1, FZ + 300.f), FVector(0, -1, 0), 2.4f);
        Lamp(FVector(9400.f, W.Y0, FZ + 260.f), FVector(0, 1, 0), 2.f);
        Lamp(FVector(10600.f, W.Y0, FZ + 260.f), FVector(0, 1, 0), 2.f);
        Lamp(FVector(9300.f, W.Y1, CatZ + 180.f), FVector(0, -1, 0), 1.6f);
        Drum(FVector(W.X1 - 80.f, W.Y1 - 90.f, FZ), Barrel); Drum(FVector(W.X1 - 150.f, W.Y1 - 80.f, FZ), WDrumYellow); Drum(FVector(W.X1 - 90.f, W.Y1 - 160.f, FZ), Barrel);
        Drum(FVector(9200.f, 8600.f, FZ), WDrumYellow); Drum(FVector(9270.f, 8540.f, FZ), Barrel);
        for (const float X : {W.X0 + 40.f, W.X0 + 180.f})
            for (float Z = 10.f; Z < 120.f; Z += 22.f) Block(S, FVector(X, W.Y0 + 6.f, FZ + Z), FVector(X + 110.f, W.Y0 + 24.f, FZ + Z + 9.f), Wood);
        Block(S, FVector(11600.f, 10820.f, FZ), FVector(11720.f, 10940.f, FZ + 70.f), Wood); Block(S, FVector(11610.f, 10830.f, FZ + 70.f), FVector(11690.f, 10910.f, FZ + 120.f), Wood);
        // hazard stripes either side of the cistern's door
        for (const float X : {9760.f, 10200.f}) for (float Z = FZ + 20.f; Z < FZ + 440.f; Z += 70.f) Block(Look, FVector(X, W.Y0 + 1.f, Z), FVector(X + 40.f, W.Y0 + 2.f, Z + 35.f), WHazard);

        WorksRoute.Add({FVector(10760.f, CY, FZ), false});
        WorksRoute.Add({FVector(10340.f, CY, FZ), true, 265.f});   // (over channel A)
        WorksRoute.Add({FVector(9700.f, 9560.f, FZ), false});
        WorksRoute.Add({FVector(9700.f, 9000.f, FZ), false});      // (over the plate)
        WorksRoute.Add({FVector(10000.f, 8650.f, FZ), false});
    }

    // ---- the cistern: its floor fallen into the Astral; pillars, pipe stubs and broken slabs to jump between
    {
        const FRect2& C = Cistern; const float FZ = Lo2, Low = Lo2 - 50.f, Deepest = FZ - 1600.f;
        WorksRoom(S, C, FZ, WorksH, Deepest, {{1, 10000.f, 200.f, 450.f}, {3, ExitY, 200.f, 400.f}}, OldBrick);
        // the ledge inside the door, and the exit's ledge and passage (lower)
        Block(S, FVector(9800.f, 8000.f, FZ - 160.f), FVector(10200.f, C.Y1, FZ), WConc);
        for (float X = 9810.f; X < 10200.f; X += 60.f) Block(Look, FVector(X, 8000.f - 1.f, FZ - 4.f), FVector(X + 30.f, 8000.f + 2.f, FZ + .4f), WHazard);
        Block(S, FVector(11065.f, ExitY - 200.f, Low - 160.f), FVector(C.X1, ExitY + 200.f, Low), WConc);
        Block(S, FVector(C.X1, ExitY - 200.f, Low - 40.f), FVector(ExitX1, ExitY + 200.f, Low), WConc);
        for (const float Sd : {-1.f, 1.f}) Block(S, FVector(C.X1 + 40.f, ExitY + Sd * 200.f + (Sd > 0 ? 0.f : -40.f), Low - 40.f), FVector(ExitX1 + 40.f, ExitY + Sd * 200.f + (Sd > 0 ? 40.f : 0.f), Low + 420.f), OldBrick);
        Block(S, FVector(C.X1 + 40.f, ExitY - 240.f, Low + 400.f), FVector(ExitX1 + 40.f, ExitY + 240.f, Low + 440.f), OldBrick);
        // the gate at the passage's end (2026-12-10, S4 built): standing open, its leaf swung back against the passage's
        // south wall into the reach, its bolt torn out of the frame
        {
            const float Hx = ExitX1 + 20.f, Hy = ExitY - 182.f;
            for (float X = Hx; X < Hx + 395.f; X += 18.f) Bar(Look, FVector(X, Hy, Low), FVector(X, Hy, Low + 330.f), 4.f, Iron);
            for (const float Z : {Low + 40.f, Low + 170.f, Low + 300.f}) Bar(Look, FVector(Hx, Hy, Z), FVector(Hx + 400.f, Hy, Z), 7.f, Iron);
            Bar(Look, FVector(ExitX1 - 20.f, ExitY + 196.f, Low + 160.f), FVector(ExitX1 - 20.f, ExitY + 196.f, Low + 200.f), 8.f, Rust);   // the bent strike plate
        }
        Lamp(FVector(11950.f, ExitY + 200.f, Low + 230.f), FVector(0, -1, 0), 1.6f);

        // the landings: a pillar (square, 120 cm) or a pipe stub (round), rests 220 cm square; tops at the floor's level for
        // the first two legs and 50 cm lower after the second rest; 95 cm gaps. From: how far from it he jumps (the test).
        struct FLand { FVector2D P; float Half; bool bPipe; float Z; float From; };
        const FLand Lands[] = {
            {{10000.f, 7845.f}, 60.f, false, FZ, 160.f},
            {{10000.f, 7630.f}, 60.f, false, FZ, 160.f},
            {{10000.f, 7365.f}, 110.f, false, FZ, 210.f},       // rest A
            {{9735.f, 7365.f}, 60.f, false, FZ, 160.f},
            {{9520.f, 7365.f}, 62.f, true, FZ, 160.f},
            {{9305.f, 7365.f}, 60.f, false, FZ, 160.f},
            {{9305.f, 7150.f}, 60.f, false, FZ, 160.f},
            {{9305.f, 6935.f}, 60.f, false, FZ, 160.f},
            {{9305.f, 6670.f}, 110.f, false, Low, 210.f},       // rest B
            {{9570.f, 6670.f}, 60.f, false, Low, 160.f},
            {{9785.f, 6670.f}, 62.f, true, Low, 160.f},
            {{10000.f, 6670.f}, 60.f, false, Low, 160.f},
            {{10215.f, 6670.f}, 60.f, false, Low, 160.f},
            {{10215.f, 6455.f}, 60.f, false, Low, 160.f},
            {{10215.f, 6190.f}, 110.f, false, Low, 210.f},      // rest C
            {{10480.f, 6190.f}, 60.f, false, Low, 160.f},
            {{10695.f, 6190.f}, 62.f, true, Low, 160.f},
            {{10910.f, 6190.f}, 60.f, false, Low, 160.f},
        };
        WorksRoute.Add({FVector(10000.f, 8060.f, FZ), false});
        FRandomStream R(31);
        for (const FLand& L : Lands)
        {
            const FVector Top(L.P, L.Z);
            if (L.bPipe)
            {
                Can(S, FVector(L.P, Deepest + 300.f), L.Half, L.Z - Deepest - 300.f, 16, Rust);
                Can(Look, Top - FVector(0, 0, 14.f), L.Half + 6.f, 12.f, 16, Iron);   // its flange
            }
            else
            {
                // (2026-12-13, the user: "after a couple feet down each pillar it's earth the same style and look as the cheese
                // floor bit in the pantry") 60 cm of its brick or slab, and under it a lump of earth (the pantry fragment's
                // dark brown), jagged, narrowing as it goes down to a ragged end over the Astral
                constexpr float Cap = 60.f, Drop = 520.f;
                Block(S, FVector(L.P.X - L.Half, L.P.Y - L.Half, L.Z - Cap), FVector(L.P.X + L.Half, L.P.Y + L.Half, L.Z), L.Half > 100.f ? WConc : Brick);
                {
                    FMapSurf& E = S;   // (the sewer's own material, render tinted earth-brown: M_VistaTerrain's plain colour read black here)
                    constexpr int32 Ring = 16, Rows = 6;
                    const int32 Base = E.V.Num();
                    for (int32 J = 0; J <= Rows; ++J)
                    {
                        const float H = float(J) / Rows, Z = L.Z - Cap + 2.f - Drop * H * (.85f + .15f * FMath::Sin(L.P.X * .01f + J));
                        const float Shrink = J == 0 ? 1.f : FMath::Lerp(.97f, .18f, FMath::Pow(H, .8f));
                        for (int32 I = 0; I <= Ring; ++I)
                        {
                            const float A = 2.f * PI * (I % Ring) / Ring;
                            // (a rounded square, the pillar's section, roughened)
                            const float Cs = FMath::Cos(A), Sn = FMath::Sin(A), Sq = 1.f / FMath::Max(FMath::Abs(Cs), FMath::Abs(Sn));
                            const float Rr = L.Half * FMath::Lerp(Sq, 1.08f, .35f) * Shrink * (J == 0 ? 1.f : 1.f + .1f * FMath::Sin(A * 5.f + L.P.Y * .02f + J * 1.9f) + .06f * FMath::Cos(A * 9.f + J));
                            const FVector Pv(L.P.X + Cs * Rr, L.P.Y + Sn * Rr, Z);
                            const uint8 Tone = uint8(78 + 14 * FMath::Sin(A * 11.f + J));   // (the pantry fragment's brown, lighter for the dim cistern)
                            E.Vert(Pv, FVector(Cs, Sn, -.25f).GetSafeNormal(), FVector2D(I / float(Ring) * 3.f, H * 2.5f), K(KRender, (Tone + 12) / 255.f, Tone * .56f / 255.f, Tone * .26f / 255.f));
                        }
                    }
                    for (int32 J = 0; J < Rows; ++J) for (int32 I = 0; I < Ring; ++I)
                    {
                        const int32 A0 = Base + J * (Ring + 1) + I, B0 = A0 + Ring + 1;
                        E.TriFacing(A0, A0 + 1, B0, E.N[A0]); E.TriFacing(A0 + 1, B0 + 1, B0, E.N[A0]);
                    }
                    // a soft warm fill off every third one so the earth reads (the room's lamps are high on its walls)
                    if (Jumps % 3 == 0) { AddColorLamp(FVector(L.P + FVector2D(L.Half + 160.f, -90.f), L.Z - Cap - 200.f), FLinearColor(1.f, .72f, .45f), 10.f, 650.f); Lamps.Last()->SetSourceRadius(0.f); Lamps.Last()->SetSpecularScale(0.f); }
                    const int32 Tip = E.Vert(FVector(L.P, L.Z - Cap - Drop - 40.f), -FVector::UpVector, FVector2D(.5f, 3.f), K(KRender, .27f, .15f, .06f));
                    for (int32 I = 0; I < Ring; ++I) { const int32 A0 = Base + Rows * (Ring + 1) + I; E.TriFacing(A0, A0 + 1, Tip, FVector(0, 0, -1)); }
                }
                // broken edges: chunks fallen against its sides below the top, a rebar sticking out
                for (int32 I = 0; I < 3; ++I)
                {
                    const int32 Side = R.RandRange(0, 3);
                    const float Along = R.FRandRange(-L.Half * .7f, L.Half * .7f);
                    const FVector2D E = L.P + (Side == 0 ? FVector2D(L.Half + 8.f, Along) : Side == 1 ? FVector2D(-L.Half - 8.f, Along) : Side == 2 ? FVector2D(Along, L.Half + 8.f) : FVector2D(Along, -L.Half - 8.f));
                    Look.Box(FVector(E, L.Z - R.FRandRange(25.f, 120.f)), FVector(R.FRandRange(10.f, 20.f), R.FRandRange(10.f, 20.f), R.FRandRange(8.f, 20.f)), R.FRandRange(0.f, 90.f), Damp);
                }
                const FVector2D Rb = L.P + FVector2D(L.Half + 2.f, -L.Half + 14.f);
                Bar(Look, FVector(Rb, L.Z - 70.f), FVector(Rb + FVector2D(14.f, -8.f), L.Z - 8.f), 2.f, Rust);
            }
            WorksRoute.Add({Top, true, L.From});
            ++Jumps;
        }
        // a pour from a broken pipe in the west wall by rest B, into the depth. (2026-12-12, the user: "don't have green sludge
        // on the isolated jump pillar it doesnt make sense to be there": rest C's sludge and its spill are gone.)
        {
            const FVector Pp(C.X0 - 30.f, 6670.f, Low + 320.f);
            WorksTube(Look, Pp, Pp + FVector(140.f, 0, 0), 55.f, 14, Rust);
            WorksDisc(Look, Pp + FVector(139.f, 0, 0), FVector(1, 0, 0), 0.f, 51.f, 0.f, 2.f * PI, 14, Murk);
            Fall(Pp + FVector(140.f, 0, -40.f), FVector(1, 0, 0), 34.f, Deepest + 500.f, 70.f);
            SludgeSounds.Add(Pp + FVector(200.f, 0, -100.f));
            Glow(Pp + FVector(300.f, 0, -350.f), FLinearColor(.45f, 1.f, .12f), 10.f, 800.f);
        }
        WorksRoute.Add({FVector(11250.f, ExitY, Low), true, 285.f});   // (to the exit's ledge)
        WorksRoute.Add({FVector(12100.f, ExitY, Low), false});

        // the Astral under it all: drifting blocks at depth, and the deep (no collision: a fall through it is the death)
        for (float X = C.X0 + 150.f; X < C.X1; X += 300.f)
            for (float Y = C.Y0 + 150.f; Y < C.Y1; Y += 300.f)
            {
                if (R.FRand() < .35f) continue;
                const float Top = FallZ - 250.f - R.FRandRange(0.f, 700.f), H = R.FRandRange(60.f, 160.f);
                Deep.Box(FVector(X + R.FRandRange(-60.f, 60.f), Y + R.FRandRange(-60.f, 60.f), Top - H), FVector(R.FRandRange(70.f, 150.f), R.FRandRange(70.f, 150.f), H), R.FRandRange(0.f, 90.f), WAstral);
            }
        Deep.Face(FVector(C.X0, C.Y0, Deepest), FVector(C.X1, C.Y0, Deepest), FVector(C.X1, C.Y1, Deepest), FVector(C.X0, C.Y1, Deepest), FVector::UpVector, WAstral);
        // collided-world damage: Astral blocks broken through the cistern's walls up near the roof
        for (const FVector& P : {FVector(C.X0 + 30.f, 7900.f, FZ + 640.f), FVector(10900.f, C.Y0 + 30.f, FZ + 520.f), FVector(C.X1 - 30.f, 7300.f, FZ + 760.f)})
            Deep.Box(P, FVector(R.FRandRange(90.f, 140.f), R.FRandRange(90.f, 140.f), R.FRandRange(80.f, 120.f)), R.FRandRange(10.f, 50.f), WAstral);
        for (const FVector& P : {FVector(9600.f, 7500.f, FallZ - 300.f), FVector(10600.f, 6500.f, FallZ - 300.f), FVector(9800.f, 6000.f, FallZ - 400.f)})
            Glow(P, FLinearColor(.35f, .55f, 1.f), 120.f, 1600.f);
        Lamp(FVector(C.X1, 7600.f, FZ + 300.f), FVector(-1, 0, 0), 2.6f);
        Lamp(FVector(C.X0, 7600.f, FZ + 300.f), FVector(1, 0, 0), 2.6f);
        Lamp(FVector(10600.f, C.Y0, FZ + 260.f), FVector(0, 1, 0), 2.6f);
        Lamp(FVector(9500.f, C.Y1, FZ + 300.f), FVector(0, -1, 0), 2.f);
    }

    // ---- the sludge's sounds: the outfall's pour and the drains, bubbling (the falls' loop, low and slow)
    if (USoundWave* Pour = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FeyFalls_00.SFX_FeyFalls_00")))
    {
        Pour->bLooping = true;
        auto* Att = NewObject<USoundAttenuation>(this);
        Att->Attenuation.bAttenuate = true; Att->Attenuation.bSpatialize = true;
        Att->Attenuation.AttenuationShape = EAttenuationShape::Sphere; Att->Attenuation.AttenuationShapeExtents = FVector(200.f, 0, 0);
        Att->Attenuation.FalloffDistance = 1600.f;
        for (const FVector& P : SludgeSounds)
            if (UAudioComponent* A = UGameplayStatics::SpawnSoundAttached(Pour, RootComponent, NAME_None, P, EAttachLocation::KeepRelativeOffset, false, .45f, .55f, 0.f, Att))
                SewerSpills.Add(A);
    }
    else ++Missing;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TOXIC_BUILT route=%d jumps=%d lights=%d sludge_lines=%d pools=%d"), WorksRoute.Num(), Jumps, Lights, SludgeLines().Num(), SludgePools().Num());
}

// The sludge's bite (CITY.md, the 2D game's thorns plus pollen): on the ground in it, a Sanity point every 1.2 s, with a
// hiss; the slowing is CityGroundSpeedScale's.
void ACitySetting::TickSludge(float Dt)
{
    SludgeClock += Dt;
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Chuck || SludgeClock < NextBurn || !Chuck->GetCharacterMovement()->IsMovingOnGround()) return;
    const FVector Feet = Chuck->GetActorLocation() - FVector(0, 0, Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    if (!CitySewerSludgeAt(Feet)) return;
    // (from behind him: the flinch carries him on through, never back into it)
    const FVector V = Chuck->GetVelocity().GetSafeNormal2D();
    if (Chuck->TakeBite(Chuck->GetActorLocation() - (V.IsNearlyZero() ? Chuck->GetActorForwardVector() : V) * 60.f, 1, true, false))
    {
        ++SludgeBurns; NextBurn = SludgeClock + 1.2f;
        if (USoundBase* Hiss = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_TempleRunFireHiss_00.SFX_TempleRunFireHiss_00")))
            UGameplayStatics::PlaySoundAtLocation(this, Hiss, Feet, .5f, 1.3f);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SLUDGE_BURN sanity=%d at=%s"), Chuck->GetSanity(), *CityLocal(Feet).ToCompactString());
    }
}

// ======================================================================================================================
// S4 (2026-12-10; CITY.md S4, the 2D game's City Sewer 3-4: "an 84x40 flooded hall running east to west, with the region's
// single crocodile in its sludge channel and two ways across it", and the maintenance ladder). East of the cistern's
// passage, through its gate (open now), the alligator's reach: a long hall whose floor is a channel of deep glowing sludge
// between two walks. He comes in on a landing at its west end and along the south walk; the way on is on the north side,
// across the channel: a catwalk bridge whose middle has fallen (a gap to jump), or further on a line of fallen slabs
// through the sludge to hop. The channel takes him as the canals' water does. The alligator lies in it. In the north-east
// corner a maintenance shaft: an iron ladder up 9.7 m to a landing under a manhole, shut (the day city is not built).
// ======================================================================================================================

void ACitySetting::BuildReach(FMapSurf& S, FMapSurf& Look, FMapSurf& Sludge)
{
    ReachRoute.Reset(); StonesRoute.Reset();
    const FRect2& R = ReachRect;
    const float FZ = RLow, Bottom = RLow - 200.f;
    int32 Lights = 0;
    FRandomStream Rs(404);
    // the room: brick, the cistern's passage in its west wall, the shaft's notch in its north wall
    WorksRoom(S, R, FZ, RH, Bottom, {{2, ExitY, 200.f, 400.f}, {1, (ShaftX0 + ShaftX1) * .5f, (ShaftX1 - ShaftX0) * .5f, RH + 10.f}, {1, 15910.f, 90.f, 300.f}}, OldBrick);   // (2026-12-12: and the storm drain's door)
    // the floor: the landing and the two walks to the walks' level, the channel's bed 110 cm under them
    Block(S, FVector(R.X0, R.Y0, Bottom), FVector(LandX1, ChanY1, FZ), WConc);                       // the landing
    Block(S, FVector(LandX1, R.Y0, Bottom), FVector(R.X1, ChanY0, FZ), WConc);                       // the south walk
    Block(S, FVector(NWalkX0, ChanY1, Bottom), FVector(R.X1, R.Y1, FZ), WConc);                      // the north walk
    Block(S, FVector(LandX1, ChanY0, Bottom), FVector(R.X1, ChanY1, RBed), Murk);                    // the channel's bed
    Block(S, FVector(ExitX1 - 5.f, ExitY - 200.f, Bottom), FVector(R.X0 + 5.f, ExitY + 200.f, FZ), WConc);       // the door's sill
    Block(S, FVector(R.X0, ChanY1, Bottom), FVector(NWalkX0, R.Y1, RBed), Murk);                     // (its west arm)
    // kerbs of dressed stone along the channel's edges, a hazard stripe on the landing's
    Block(S, FVector(LandX1, ChanY0 - 18.f, FZ), FVector(R.X1, ChanY0, FZ + 3.f), Kerb);
    Block(S, FVector(NWalkX0, ChanY1, FZ), FVector(R.X1, ChanY1 + 18.f, FZ + 3.f), Kerb);
    Block(S, FVector(LandX1 - 18.f, ChanY0, FZ), FVector(LandX1, ChanY1, FZ + 3.f), Kerb);
    Block(S, FVector(R.X0, ChanY1 - 18.f, FZ), FVector(LandX1, ChanY1, FZ + 3.f), Kerb);
    Block(S, FVector(NWalkX0, ChanY1, FZ), FVector(NWalkX0 + 18.f, R.Y1, FZ + 3.f), Kerb);
    for (float Y = ChanY0 + 10.f; Y < ChanY1; Y += 60.f) Block(Look, FVector(LandX1 - 60.f, Y, FZ), FVector(LandX1 - 30.f, Y + 30.f, FZ + .4f), WHazard);
    // the sludge: the channel's surface (no hazard lines: the channel is a fall)
    auto Sheet = [&](float X0, float Y0, float X1, float Y1)
    {
        for (float X = X0; X < X1 - 1.f; X += 400.f)
        {
            const float Xe = FMath::Min(X1, X + 400.f);
            Sludge.Face(FVector(X, Y0, RWater), FVector(Xe, Y0, RWater), FVector(Xe, Y1, RWater), FVector(X, Y1, RWater), FVector::UpVector, FColor::White, 120.f);
        }
    };
    Sheet(LandX1, ChanY0, R.X1, ChanY1);
    Sheet(R.X0, ChanY1, NWalkX0, R.Y1);

    // ---- crossing 1: the catwalk bridge, its middle fallen (a gap to jump), its rails broken there; the alligator can snap
    // at him on it from the water
    {
        const float X0 = BridgeX - 70.f, X1 = BridgeX + 70.f;
        for (const FVector2D Span : {FVector2D(ChanY0 - 30.f, GapY0), FVector2D(GapY1, ChanY1 + 30.f)})
        {
            Block(S, FVector(X0, Span.X, FZ - 10.f), FVector(X1, Span.Y, FZ), Iron);
            for (float Y = Span.X + 6.f; Y < Span.Y - 4.f; Y += 16.f) Block(Look, FVector(X0 + 4.f, Y, FZ + .2f), FVector(X1 - 4.f, Y + 3.f, FZ + .8f), Rust);
            for (const float Sx : {X0 + 3.f, X1 - 3.f})
            {
                Bar(S, FVector(Sx, Span.X, FZ + 100.f), FVector(Sx, Span.Y - (Span.Y < GapY1 ? 30.f : 0.f), FZ + 100.f), 4.f, Rust);
                for (float Y = Span.X + 20.f; Y < Span.Y - 20.f; Y += 120.f) Bar(Look, FVector(Sx, Y, FZ), FVector(Sx, Y, FZ + 100.f), 3.f, Rust);
                Bar(Look, FVector(Sx, Span.X, FZ + 52.f), FVector(Sx, Span.Y - (Span.Y < GapY1 ? 30.f : 0.f), FZ + 52.f), 3.f, Rust);
                Bar(Look, FVector(Sx, Span.X, FZ + 6.f), FVector(Sx, Span.Y, FZ + 6.f), 4.f, Rust);
            }
            // its legs, down into the sludge
            for (const float Y : {Span.X + 120.f, Span.Y - 120.f})
                if (Y > ChanY0 && Y < ChanY1) for (const float Sx : {X0 + 8.f, X1 - 8.f}) Bar(S, FVector(Sx, Y, RBed), FVector(Sx, Y, FZ - 10.f), 8.f, Rust);
        }
        // the fallen piece, tipped into the sludge under the gap; a twisted rail hanging from the north half's end
        Look.Box(FVector(BridgeX + 20.f, (GapY0 + GapY1) * .5f, RWater - 8.f), FVector(70.f, 60.f, 5.f), 18.f, Iron);
        Bar(Look, FVector(X0 + 3.f, GapY1, FZ + 100.f), FVector(X0 + 15.f, GapY1 - 50.f, FZ + 30.f), 4.f, Rust);
        ReachRoute.Add({FVector(BridgeX, ChanY0 - 60.f, FZ), false});
        ReachRoute.Add({FVector(BridgeX, GapY0 - 40.f, FZ), false});
        ReachRoute.Add({FVector(BridgeX, GapY1 + 90.f, FZ), true, 230.f});   // (taken off before the gap's edge)
        ReachRoute.Add({FVector(BridgeX, ChanY1 + 80.f, FZ), false});
    }
    // ---- crossing 2: fallen slabs through the sludge, 120 cm across with 100 cm between, a little under the walks
    {
        int32 K = 0;
        StonesRoute.Add({FVector(StonesX, ChanY0 - 60.f, FZ), false});
        for (float Y = ChanY0 + 160.f; Y < ChanY1 - 50.f; Y += 220.f, ++K)
        {
            const float Z = FZ - 12.f + (K % 2 ? 6.f : 0.f), Off = Rs.FRandRange(-25.f, 25.f);
            Block(S, FVector(StonesX + Off - 60.f, Y - 60.f, RBed), FVector(StonesX + Off + 60.f, Y + 60.f, Z), K == 2 ? Brick : WConc);
            Look.Box(FVector(StonesX + Off + Rs.FRandRange(-40.f, 40.f), Y + Rs.FRandRange(-40.f, 40.f), Z + 4.f), FVector(Rs.FRandRange(8.f, 16.f), Rs.FRandRange(8.f, 16.f), 5.f), Rs.FRandRange(0.f, 90.f), Damp);
            const FVector2D Rb(StonesX + Off + 55.f, Y - 40.f);
            Bar(Look, FVector(Rb, Z - 2.f), FVector(Rb + FVector2D(20.f, -6.f), Z + 26.f), 2.f, Rust);   // a rebar
            StonesRoute.Add({FVector(StonesX + Off, Y, Z), true, 170.f});
        }
        StonesRoute.Add({FVector(StonesX, ChanY1 + 40.f, FZ), true, 160.f});   // (off the last slab at its edge, as the others)
    }
    // the route: the gate, the landing, the south walk to the bridge (above), over, and the north walk to the ladder's foot
    ReachRoute.Insert(FSewerWay{FVector(ExitX1 + 120.f, ExitY, FZ), false}, 0);
    ReachRoute.Insert(FSewerWay{FVector(12900.f, 5200.f, FZ), false}, 1);
    ReachRoute.Insert(FSewerWay{FVector(14400.f, 5200.f, FZ), false}, 2);
    ReachRoute.Add({FVector(16000.f, 7100.f, FZ), false});
    ReachRoute.Add({FVector((ShaftX0 + ShaftX1) * .5f, 7350.f, FZ), false});

    // ---- the shaft: a notch in the north wall up to a landing under the manhole; the ladder on the landing block's face
    // (2026-12-12) the chamber over the landing, its open manhole and the ladder up through it: BuildManhole, the same as the
    // day city's under its manhole
    {
        const float Mx = (ShaftX0 + ShaftX1) * .5f;
        BuildManhole(S, Look, CityManholeSewer(), false);
        // (2026-12-12) rusted away below 6.5 m: climbed down (the last of it a drop), never up; the way up is the storm drain.
        // (It was 3.8 m: the user got up the wall onto it and skipped the drain.)
        AddLadder(S, FVector(Mx, ShaftY1 - 20.5f, FZ + 650.f), FVector(0, -1, 0), LandingZ, FVector(Mx, ShaftY1, LandingZ));
        for (int32 I = 0; I < 5; ++I) Bar(Look, FVector(Mx - 40.f + I * 22.f, ShaftY1 - 60.f - I * 13.f, FZ + 2.f), FVector(Mx - 10.f + I * 19.f, ShaftY1 - 35.f - I * 17.f, FZ + 3.f), 2.5f, Rust);
        for (const float Sx : {-20.f, 20.f}) Bar(Look, FVector(Mx + Sx, ShaftY1 - 20.f, FZ), FVector(Mx + Sx * 1.4f, ShaftY1 - 26.f, FZ + 70.f), 3.f, Rust);
    }

    // ---- the walls' pipes, the clutter on the walks, a crate stack he can get up on out of its reach
    WorksTube(Look, FVector(LandX1, R.Y0 + 22.f, FZ + 420.f), FVector(R.X1, R.Y0 + 22.f, FZ + 420.f), 18.f, 12, Rust);
    WorksTube(Look, FVector(LandX1, R.Y0 + 60.f, FZ + 520.f), FVector(R.X1, R.Y0 + 60.f, FZ + 520.f), 11.f, 10, Iron);
    WorksTube(Look, FVector(NWalkX0, R.Y1 - 24.f, FZ + 380.f), FVector(ShaftX0 - 40.f, R.Y1 - 24.f, FZ + 380.f), 20.f, 12, Rust);
    const int32 Sounds0 = SludgeSounds.Num();
    for (float X = LandX1 + 400.f; X < R.X1; X += 900.f)   // brackets down to the walk
        Bar(Look, FVector(X, R.Y0 + 22.f, FZ + 400.f), FVector(X, R.Y0 + 2.f, FZ + 380.f), 5.f, Iron);
    // outfalls in the east wall pouring sludge into the channel's end
    for (const float Y : {5800.f, 6400.f})
    {
        const FVector Pp(R.X1 + 20.f, Y, RWater + 160.f);
        WorksTube(Look, Pp, Pp - FVector(120.f, 0, 0), 40.f, 14, Rust);
        WorksDisc(Look, Pp - FVector(119.f, 0, 0), FVector(-1, 0, 0), 0.f, 36.f, 0.f, 2.f * PI, 14, Murk);
        for (int32 I = 0; I < 6; ++I)
        {
            const float Z0 = RWater + 140.f - I * 24.f, Z1 = Z0 - 24.f;
            const float X0 = R.X1 - 120.f - 30.f * FMath::Sqrt(I / 6.f), X1 = R.X1 - 120.f - 30.f * FMath::Sqrt((I + 1) / 6.f);
            Sludge.Face(FVector(X0, Y - 26.f, Z0), FVector(X0, Y + 26.f, Z0), FVector(X1, Y + 26.f, Z1), FVector(X1, Y - 26.f, Z1), FVector(-1, 0, .4f).GetSafeNormal(), FColor::White, 80.f);
        }
        SludgeSounds.Add(FVector(R.X1 - 160.f, Y, RWater + 40.f));
    }
    // the clutter: drums and crates on the walks, the crate stack (150 cm: he gets up it from the low crate beside it; the
    // alligator climbs nothing out of the water), pallets, a rusted shopping cart, a lifebuoy on the wall
    auto Crate = [&](const FVector& Foot, float Sz) { Block(S, Foot + FVector(-Sz, -Sz, 0.f), Foot + FVector(Sz, Sz, Sz * 2.f), Wood); for (const float Z : {Sz * .5f, Sz * 1.5f}) Block(Look, Foot + FVector(-Sz - 1.f, -Sz - 1.f, Z - 3.f), Foot + FVector(Sz + 1.f, Sz + 1.f, Z + 3.f), K(KCard, .22f, .15f, .09f)); };
    Crate(FVector(15300.f, 5110.f, FZ), 40.f); Crate(FVector(15380.f, 5180.f, FZ + 80.f), 36.f); Crate(FVector(15200.f, 5320.f, FZ), 22.f);
    Crate(FVector(13600.f, 7300.f, FZ), 38.f);
    for (const FVector& D : {FVector(13500.f, 5050.f, FZ), FVector(13580.f, 5110.f, FZ), FVector(16900.f, 5080.f, FZ), FVector(17300.f, 7000.f, FZ), FVector(15700.f, 7380.f, FZ)})
    {
        Can(S, D, 28.f, 88.f, 12, Rs.FRand() < .5f ? WDrumYellow : Barrel);
        for (const float Z : {22.f, 66.f}) Can(Look, D + FVector(0, 0, Z), 29.5f, 4.f, 12, Rust);
    }
    for (const FVector& P : {FVector(13900.f, 5300.f, FZ), FVector(16200.f, 7350.f, FZ)})
        for (int32 I = 0; I < 3; ++I) Block(S, P + FVector(-60.f, -50.f + I * 40.f, 0.f), P + FVector(60.f, -30.f + I * 40.f, 12.f), Wood);
    // the radiation sign over the channel's east end, a warning stencil on the south wall
    Block(Look, FVector(R.X1 - 2.f, 5950.f, FZ + 320.f), FVector(R.X1, 6250.f, FZ + 560.f), WYellow);
    for (int32 I = 0; I < 3; ++I)
    {
        const float A = I * 2.f * PI / 3.f + PI / 2.f;
        WorksDisc(Look, FVector(R.X1 - 2.5f, 6100.f, FZ + 440.f), FVector(-1, 0, 0), 18.f, 95.f, A - .5f, A + .5f, 6, WBlack);
    }
    WorksDisc(Look, FVector(R.X1 - 2.5f, 6100.f, FZ + 440.f), FVector(-1, 0, 0), 0.f, 13.f, 0.f, 2.f * PI, 12, WBlack);

    // ---- light: caged lamps down both walls (the user: the works were "too dark to complete"; this hall reads all along),
    // a sickly green off the sludge
    for (float X = 13000.f; X < R.X1; X += 900.f)
    {
        for (const float Sd : {-1.f, 1.f})
        {
            if (Sd > 0.f && X < NWalkX0) continue;
            const float Wy = Sd < 0.f ? R.Y0 : R.Y1;
            const FVector G(X, Wy - Sd * 22.f, FZ + 300.f);
            Bar(Look, FVector(X, Wy, FZ + 310.f), G + FVector(0, 0, 10.f), 4.f, Iron);
            Can(Look, G - FVector(0, 0, 14.f), 9.f, 26.f, 8, Glass);
            AddLamp(G - FVector(0, Sd * 30.f, 0), 95.f, 1200.f, (Lights % 3) == 0); ++Lights;
            FRandomStream Tr(static_cast<int32>(X + Wy));
            if (Tr.FRand() < .6f) { FSewerTag Tg; Tg.At = FVector(X + Tr.FRandRange(-320.f, 320.f), Wy - Sd * 1.2f, FZ + Tr.FRandRange(110.f, 170.f)); Tg.N = FVector(0, -Sd, 0); Tg.W = Tr.FRandRange(110.f, 170.f); SewerTags.Add(Tg); }
        }
        // (no source sphere or specular: the glossy sludge mirrored each as a glowing ball)
        AddColorLamp(FVector(X + 450.f, (ChanY0 + ChanY1) * .5f, RWater + 90.f), FLinearColor(.4f, 1.f, .15f), 14.f, 900.f); ++Lights;
        Lamps.Last()->SetSourceRadius(0.f); Lamps.Last()->SetSpecularScale(0.f);
    }
    // the outfalls' pour (the works' loop)
    if (USoundWave* Pour = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FeyFalls_00.SFX_FeyFalls_00")))
    {
        Pour->bLooping = true;
        auto* Att = NewObject<USoundAttenuation>(this);
        Att->Attenuation.bAttenuate = true; Att->Attenuation.bSpatialize = true;
        Att->Attenuation.AttenuationShape = EAttenuationShape::Sphere; Att->Attenuation.AttenuationShapeExtents = FVector(200.f, 0, 0);
        Att->Attenuation.FalloffDistance = 1600.f;
        for (int32 I = Sounds0; I < SludgeSounds.Num(); ++I)
            if (UAudioComponent* A = UGameplayStatics::SpawnSoundAttached(Pour, RootComponent, NAME_None, SludgeSounds[I], EAttachLocation::KeepRelativeOffset, false, .45f, .55f, 0.f, Att))
                SewerSpills.Add(A);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_REACH_BUILT route=%d stones=%d lights=%d"), ReachRoute.Num(), StonesRoute.Num(), Lights);
}

void ACitySetting::PlaceGator()
{
    // home in the channel's middle, between the two crossings
    Gator = ACityAlligator::PlaceAt(GetWorld(), CityWorld(FVector(15700.f, (ChanY0 + ChanY1) * .5f, RLow)), 180.f);
    if (Gator)
    {
        const FVector A = CityWorld(FVector(ReachRect.X0, ReachRect.Y0, 0.f)), B = CityWorld(FVector(ReachRect.X1, ReachRect.Y1, 0.f));
        Gator->SetWater(static_cast<float>(CityWorld(FVector(0, 0, RWater)).Z), FBox2D(FVector2D(FMath::Min(A.X, B.X) + 100.f, FMath::Min(A.Y, B.Y)), FVector2D(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y))));
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATOR placed=%d at=%s"), Gator != nullptr, Gator ? *CityLocal(Gator->GetActorLocation()).ToCompactString() : TEXT("none"));
}

// ------------------------------------------------------------------ the manhole's chamber (2026-12-12)
FVector CityManholeSewer() { using namespace City; return FVector((ShaftX0 + ShaftX1) * .5f, LandingY1, LidZ + 40.f); }
FVector CityManholeDay() { using namespace City; return DayAt + FVector(DayManhole.X, DayManhole.Y + 40.f, CurbH); }
bool InCityManhole(const FVector& World, bool bDayCity, FVector* Rel)
{
    using namespace City;
    const FVector R = CityLocal(World) - (bDayCity ? CityManholeDay() : CityManholeSewer());
    if (Rel) *Rel = R;
    const float Half = (ShaftX1 - ShaftX0) * .5f;
    return R.X > -Half && R.X < Half && R.Y > ReachRect.Y1 + 40.f - LandingY1 && R.Y < 0.f && R.Z > RLow - (LidZ + 40.f) - 300.f && R.Z < 150.f;
}
void ACitySetting::BuildManhole(FMapSurf& S, FMapSurf& Look, const FVector& O, bool bDayCity)
{
    // All relative to O, the middle of the chamber's north wall at the street's level (in the sewer, the roof's top): the
    // chamber 3 m across, from the hall's notch (its south wall) to the north wall; the landing 2.1 m down along the north
    // wall; the notch's floor 11.8 m down; the roof 40 cm thick with the manhole in it over the ladder, 40 cm out from the
    // wall; the ladder on the north wall from the landing to the street, out over the hole's north rim. In the sewer the
    // hall opens under the notch's south wall (below 2.8 m down) and the daylight is a glow above the hole; under the day
    // city the south wall goes down whole and the sky is the sky.
    using namespace City;
    // (under the day's sky light, 3.4 times the night's, the same surfaces darker so the two chambers look alike)
    auto Dk = [bDayCity](FColor C) { if (bDayCity) { C.R = uint8(C.R * .42f); C.G = uint8(C.G * .42f); C.B = uint8(C.B * .42f); } return C; };
    const FColor MBrick = Dk(OldBrick), MConc = Dk(WConc), MDark = Dk(WDark), MIron = Dk(Iron), MRust = Dk(Rust);
    auto P = [&](float X, float Y, float Z) { return O + FVector(X, Y, Z); };
    const float Hx = (ShaftX1 - ShaftX0) * .5f, Floor = RLow - (LidZ + 40.f), Land = LandingZ - (LidZ + 40.f);
    const float S0 = ReachRect.Y1 - LandingY1, Sh = ShaftY1 - LandingY1, Base = Floor - 200.f, Open = RLow + RH - (LidZ + 40.f);
    Block(S, P(-Hx - 40.f, S0, Base), P(-Hx, 40.f, -2.f), MBrick);                 // the west wall
    // east, with an opening onto the landing (2026-12-12: the storm drain's chimney comes up behind it in the sewer; under the
    // day city a dark recess)
    Block(S, P(Hx, S0, Base), P(Hx + 40.f, 40.f, Land), MBrick);
    Block(S, P(Hx, S0, Land + 190.f), P(Hx + 40.f, 40.f, -2.f), MBrick);
    Block(S, P(Hx, S0, Land), P(Hx + 40.f, Sh + 10.f, Land + 190.f), MBrick);
    Block(S, P(Hx, -10.f, Land), P(Hx + 40.f, 40.f, Land + 190.f), MBrick);
    if (bDayCity) Block(S, P(Hx + 40.f, Sh, Land - 40.f), P(Hx + 140.f, 0.f, Land + 230.f), MDark);
    Block(S, P(-Hx, 0.f, Base), P(Hx, 40.f, -2.f), MBrick);                        // north
    Block(S, P(-Hx, S0, bDayCity ? Base : Open), P(Hx, S0 + 40.f, -2.f), MBrick);   // south: over the hall's ceiling (whole by day)
    Block(S, P(-Hx, S0, Base), P(Hx, Sh, Floor), MConc);                            // the notch's floor
    Block(S, P(-Hx, Sh, Base), P(Hx, 0.f, Land), MConc);                            // the landing
    // the roof, round the manhole (a square cut, a round iron collar over its corners above and below)
    const float HoleY = -40.f, HoleR = 36.f;
    const FColor Top = bDayCity ? K(KSlab, .95f, .94f, .92f) : MDark;   // (2026-12-12: the day sidewalk's own slab, CityDay.cpp DaySlab: it read as a darker square)
    for (const FVector2D& Y : {FVector2D(S0, HoleY - HoleR), FVector2D(HoleY + HoleR, 40.f)})
    {
        Block(S, P(-Hx - 40.f, Y.X, -40.f), P(Hx + 40.f, Y.Y, -2.f), MDark);
        Block(S, P(-Hx - 40.f, Y.X, -2.f), P(Hx + 40.f, Y.Y, 0.f), Top);
    }
    for (const FVector2D& X : {FVector2D(-Hx - 40.f, -HoleR), FVector2D(HoleR, Hx + 40.f)})
    {
        Block(S, P(X.X, HoleY - HoleR, -40.f), P(X.Y, HoleY + HoleR, -2.f), MDark);
        Block(S, P(X.X, HoleY - HoleR, -2.f), P(X.Y, HoleY + HoleR, 0.f), Top);
    }
    WorksDisc(Look, P(0.f, HoleY, .3f), FVector::UpVector, HoleR, HoleR + 16.f, 0.f, 2.f * PI, 24, MIron);
    WorksDisc(Look, P(0.f, HoleY, -40.3f), FVector::DownVector, HoleR, HoleR + 16.f, 0.f, 2.f * PI, 24, MIron);
    // a tube seen from inside (the hole's iron lining, the sewer's neck)
    auto InTube = [&](const FVector& A, float H, float R, const FColor& Col)
    {
        for (int32 I = 0; I < 24; ++I)
        {
            const float A0 = 2.f * PI * I / 24, A1 = 2.f * PI * (I + 1) / 24, Am = (A0 + A1) * .5f;
            const FVector D0(FMath::Cos(A0), FMath::Sin(A0), 0.f), D1(FMath::Cos(A1), FMath::Sin(A1), 0.f);
            Look.Face(A + D0 * R, A + D0 * R + FVector(0, 0, H), A + D1 * R + FVector(0, 0, H), A + D1 * R, -FVector(FMath::Cos(Am), FMath::Sin(Am), 0.f), Col);
        }
    };
    InTube(P(0.f, HoleY, -40.f), 40.f, HoleR, MRust);
    if (!bDayCity)
    {
        // over the sewer's hole: a short neck up to the day's light (the day is under another sky)
        InTube(P(0.f, HoleY, 0.f), 160.f, HoleR, MBrick);
        WorksDisc(Look, P(0.f, HoleY, 159.f), FVector::DownVector, 0.f, HoleR + 2.f, 0.f, 2.f * PI, 24, K(KGlow, .8f, .84f, .9f));
    }
    // the ladder up the north wall, through the hole, out over its north rim
    // (2026-12-12, the user: "The ladder sides should not stick up above the manhole in day city arrival") under the street
    // the rails stop at the collar, as a real manhole's do; in the sewer they run on up the neck
    AddLadder(S, P(0.f, -20.5f, Land), FVector(0, -1, 0), O.Z, P(0.f, 60.f, 0.f), true, bDayCity ? -3.f : 90.f);
    // the light: the day's down the hole, a caged lamp in the notch; a pipe up the corner
    AddColorLamp(P(0.f, HoleY - 40.f, -110.f), FLinearColor(.75f, .82f, 1.f), 14.f, 600.f);
    AddLamp(P(-Hx + 40.f, Sh - 120.f, Floor + 600.f), 60.f, 900.f, false);
    WorksTube(Look, P(Hx - 22.f, S0 + 40.f + 22.f, Floor), P(Hx - 22.f, S0 + 40.f + 22.f, -40.f), 9.f, 10, MRust);
}

// ======================================================================================================================
// (2026-12-12, the user: "I'd also like the sewer to incorporate more parkour similar to the temple run although with
// things appropriate to our sewer setting") The storm drain: the way from the alligator's reach up to the landing under
// the manhole (the shaft's maintenance ladder has rusted away below 3.8 m: it can be climbed down, not up). Through a door
// in the reach's north wall: an overflow culvert 1.8 m wide whose floor has fallen into the Astral in three places (chained
// wall runs, as the temple's pit gallery); a steam main along a low corridor whose split pipes vent scalding steam across
// it on a beat (the temple's fire jets); a catwalk over the Astral (2026-12-12: its swinging dredge buckets removed, the user
// found them out of place); sluice gates that slam down to 38 cm and hang there (roll under, or pass while they are up:
// its saws); a 1 m chimney up 9.7 m (wall jumps) to the landing's new east opening.
// ======================================================================================================================

namespace
{
    constexpr float RunZ = RLow, RunH = 420.f;
    constexpr float L1X0 = 15820.f, L1X1 = 16000.f, L1Y0 = 7540.f, L1Y1 = 9300.f;            // the culvert
    constexpr float L2Y0 = 9300.f, L2Y1 = 9600.f, L2X1 = 18150.f;                              // the steam main
    constexpr float L3X0 = 17780.f, L3X1 = 18150.f, L3Y0 = 7700.f;                             // the gantry and the gates
    constexpr float CatX0 = 17925.f, CatX1 = 18005.f, CatY0 = 8550.f;                          // the catwalk (to L2Y0)
    constexpr float ChX0 = 17640.f, ChX1 = 17740.f, ChY0 = 7700.f, ChY1 = 8000.f;              // the chimney's slot
    constexpr float DoorY0 = 7710.f, DoorY1 = 7830.f, DoorH = 140.f, ClimbY = 7925.f;   // (the door at the slot's south end: a kick never carries him out of it)
    struct FRunPit { float Y0, Y1; };
    constexpr FRunPit RunPits[] = {{7800.f, 8020.f}, {8250.f, 8710.f}, {9110.f, 9280.f}};
    constexpr float VentX[] = {16350.f, 16750.f, 17100.f, 17450.f, 17750.f};
    constexpr float VentPeriod = 2.6f, VentWarn = .6f, VentBurn = 1.1f;
    constexpr float GateY[] = {8380.f, 8130.f};
    constexpr float GatePeriod = 3.1f, GateUp = 1.4f, GateDrop = .2f, GateHold = 1.f, GateLow = 38.f, GateHigh = 240.f;
}

FVector ACitySetting::SewerRunChimneyFoot() { return FVector((ChX0 + ChX1) * .5f, ClimbY, RunZ); }

void ACitySetting::BuildSewerRun(FMapSurf& S, FMapSurf& Look, FMapSurf& Sludge, FMapSurf& Deep)
{
    using namespace City;
    const float Bot = RunZ - 800.f, Top = RunZ + RunH;
    int32 Lights = 0;
    // (2026-12-12, the user: "slightly increase lighting in this area") every lamp here half as bright again, reaching further
    auto RunLamp = [this](const FVector& P, const FLinearColor& C, float I, float R) { AddColorLamp(P, C, I * 1.5f, R * 1.2f); };
    // ---- leg 1, the culvert (north from the reach's door): its walls down into the Astral, its floor in pieces
    Block(S, FVector(L1X0 - 40.f, L1Y0, Bot), FVector(L1X0, L2Y1 + 40.f, Top), OldBrick);                    // west (on round the corner)
    Block(S, FVector(L1X1, L1Y0, Bot), FVector(L1X1 + 40.f, L2Y0, Top), OldBrick);                           // east
    {
        float Y = L1Y0 - 40.f;
        for (const FRunPit& Pt : RunPits)
        {
            Block(S, FVector(L1X0, Y, Bot), FVector(L1X1, Pt.Y0, RunZ), WConc);
            // the break's broken lips, the Astral far below
            for (const float Ye : {Pt.Y0, Pt.Y1}) for (float X = L1X0 + 10.f; X < L1X1 - 10.f; X += 45.f) Look.Box(FVector(X + 20.f, Ye + (Ye == Pt.Y0 ? 6.f : -6.f), RunZ - 14.f), FVector(18.f, 8.f, 10.f), X * 7.f, WConc);
            Deep.Face(FVector(L1X0, Pt.Y0, RunZ - 650.f), FVector(L1X0, Pt.Y1, RunZ - 650.f), FVector(L1X1, Pt.Y1, RunZ - 650.f), FVector(L1X1, Pt.Y0, RunZ - 650.f), FVector::UpVector, WAstral);
            Y = Pt.Y1;
        }
        Block(S, FVector(L1X0, Y, Bot), FVector(L2X1, L2Y1, RunZ), WConc);   // the last of it and the steam main's floor
    }
    Block(S, FVector(L1X0 - 40.f, L1Y0 - 40.f, Top), FVector(L1X1 + 40.f, L2Y0, Top + 40.f), WDark);
    // the culvert's bands of brick and its drip-stains; two caged lamps
    for (float Y = L1Y0 + 200.f; Y < L1Y1; Y += 400.f) Block(Look, FVector(L1X0, Y, Top - 30.f), FVector(L1X1, Y + 30.f, Top), OldBrick);
    RunLamp(FVector((L1X0 + L1X1) * .5f, 7700.f, Top - 40.f), FLinearColor(1.f, .78f, .5f), 26.f, 900.f); ++Lights;
    RunLamp(FVector((L1X0 + L1X1) * .5f, 8850.f, Top - 40.f), FLinearColor(1.f, .78f, .5f), 26.f, 900.f); ++Lights;
    for (const FRunPit& Pt : RunPits) { RunLamp(FVector((L1X0 + L1X1) * .5f, (Pt.Y0 + Pt.Y1) * .5f, RunZ - 300.f), FLinearColor(.35f, .55f, 1.f), 30.f, 700.f); ++Lights; }

    // ---- leg 2, the steam main (east): its walls, the big pipes along the south wall, the vents' split stubs
    Block(S, FVector(L1X1, L2Y0 - 40.f, Bot), FVector(L3X0, L2Y0, Top), OldBrick);                           // south
    Block(S, FVector(L1X0 - 40.f, L2Y1, Bot), FVector(L2X1 + 40.f, L2Y1 + 40.f, Top), OldBrick);             // north
    Block(S, FVector(L1X0 - 40.f, L2Y0 - 40.f, Top), FVector(L2X1 + 40.f, L2Y1 + 40.f, Top + 40.f), WDark);
    WorksTube(Look, FVector(L1X0, L2Y1 - 30.f, Top - 70.f), FVector(L2X1, L2Y1 - 30.f, Top - 70.f), 24.f, 12, Rust);
    WorksTube(Look, FVector(L1X1 + 40.f, L2Y0 + 26.f, Top - 110.f), FVector(L3X0, L2Y0 + 26.f, Top - 110.f), 18.f, 12, Iron);
    for (int32 I = 0; I < UE_ARRAY_COUNT(VentX); ++I)
    {
        const bool bNorth = I % 2 == 0;
        const float Wy = bNorth ? L2Y1 : L2Y0, Out = bNorth ? -1.f : 1.f;
        const FVector Nz(VentX[I], Wy + Out * 30.f, RunZ + 55.f);
        // a riser down the wall from the main, an elbow out, a split collar (the nozzle), a valve wheel stuck open
        WorksTube(Look, FVector(VentX[I], Wy + Out * 14.f, Top - 70.f), FVector(VentX[I], Wy + Out * 14.f, RunZ + 70.f), 9.f, 10, Rust);
        WorksTube(Look, FVector(VentX[I], Wy, RunZ + 55.f), Nz, 10.f, 10, Rust);
        WorksDisc(Look, Nz, FVector(0, Out, 0), 6.f, 13.f, 0.f, 2.f * PI, 12, WBlack);
        WorksDisc(Look, FVector(VentX[I], Wy + Out * 22.f, RunZ + 130.f), FVector(0, Out, 0), 0.f, 14.f, 0.f, 2.f * PI, 10, K(KPaint, .55f, .08f, .05f));
        FRunVent V; V.Nozzle = Nz; V.Dir = FVector(0, Out, 0); V.Offset = I * .55f; RunVents.Add(V);
        // scalded, the walls stained round it
        Look.Face(FVector(VentX[I] - 70.f, Wy + Out * 1.f, RunZ + 5.f), FVector(VentX[I] - 70.f, Wy + Out * 1.f, RunZ + 160.f), FVector(VentX[I] + 70.f, Wy + Out * 1.f, RunZ + 160.f), FVector(VentX[I] + 70.f, Wy + Out * 1.f, RunZ + 5.f), FVector(0, Out, 0), K(KRender, .5f, .47f, .4f));
    }
    for (const float X : {16550.f, 17300.f}) { RunLamp(FVector(X, (L2Y0 + L2Y1) * .5f, Top - 40.f), FLinearColor(1.f, .7f, .45f), 24.f, 900.f); ++Lights; }

    // ---- leg 3 (south): the gantry hall over the Astral with its catwalk, then the gate passage
    Block(S, FVector(ChX1, ChY1 + 40.f, Bot), FVector(L3X0, L2Y0 - 40.f, Top), OldBrick);                    // west (north of the chimney; its own walls and door below)
    Block(S, FVector(L3X1, L3Y0 - 40.f, Bot), FVector(L3X1 + 40.f, L2Y1, Top), OldBrick);                    // east
    Block(S, FVector(ChX1, L3Y0 - 40.f, Bot), FVector(L3X1, L3Y0, Top), OldBrick);                           // south
    Block(S, FVector(L3X0, L3Y0, Top), FVector(L3X1 + 40.f, L2Y0, Top + 40.f), WDark);
    // the hall's floor gone into the Astral from the steam main to the gates; the catwalk across it, railed one side only
    Deep.Face(FVector(L3X0, CatY0, RunZ - 650.f), FVector(L3X0, L2Y0, RunZ - 650.f), FVector(L3X1, L2Y0, RunZ - 650.f), FVector(L3X1, CatY0, RunZ - 650.f), FVector::UpVector, WAstral);
    Block(S, FVector(CatX0, CatY0, RunZ - 10.f), FVector(CatX1, L2Y0, RunZ), Iron);
    for (float Y = CatY0 + 6.f; Y < L2Y0; Y += 18.f) Bar(Look, FVector(CatX0, Y, RunZ + .5f), FVector(CatX1, Y, RunZ + .5f), 2.f, Rust);
    for (float Y = CatY0 + 120.f; Y < L2Y0; Y += 300.f) Bar(S, FVector((CatX0 + CatX1) * .5f, Y, RunZ - 600.f), FVector((CatX0 + CatX1) * .5f, Y, RunZ - 10.f), 12.f, Rust);   // its legs
    Block(S, FVector(L3X0, L3Y0, Bot), FVector(L3X1, CatY0, RunZ), WConc);                                   // the gate passage's floor
    // (2026-12-12, the user: "remove the swinging thing it feels too thematically out of place") no gantry, no buckets
    RunLamp(FVector(L3X1 - 30.f, 8900.f, Top - 60.f), FLinearColor(1.f, .75f, .5f), 30.f, 1100.f); ++Lights;
    RunLamp(FVector((CatX0 + CatX1) * .5f, 8900.f, RunZ - 350.f), FLinearColor(.35f, .55f, 1.f), 40.f, 900.f); ++Lights;
    // the sluice gates: guide channels in both walls, the gate (riveted plate, ribs, a toothed bottom edge, hazard paint)
    for (int32 I = 0; I < UE_ARRAY_COUNT(GateY); ++I)
    {
        for (const float X : {L3X0 + 6.f, L3X1 - 6.f}) Block(Look, FVector(X - 6.f, GateY[I] - 14.f, RunZ), FVector(X + 6.f, GateY[I] + 14.f, Top), Iron);
        FMapSurf G; const float W0 = L3X0 + 4.f - (L3X0 + L3X1) * .5f, W1 = L3X1 - 4.f - (L3X0 + L3X1) * .5f;
        Block(G, FVector(W0, -5.f, 0.f), FVector(W1, 5.f, 380.f), Iron);
        for (float Z = 60.f; Z < 380.f; Z += 80.f) Block(G, FVector(W0, -9.f, Z), FVector(W1, 9.f, Z + 12.f), Rust);
        for (float X = W0 + 10.f; X < W1 - 10.f; X += 40.f) { Block(G, FVector(X, -7.f, 0.f), FVector(X + 20.f, 7.f, 14.f), WHazard); Block(G, FVector(X + 20.f, -7.f, 0.f), FVector(X + 40.f, 7.f, 14.f), WBlack); }
        FRunGate Gt; Gt.Y = GateY[I]; Gt.Offset = I * 1.15f;
        Gt.Mesh = Emit(*FString::Printf(TEXT("CitySewerRunGate%d"), I), G, StreetMid ? static_cast<UMaterialInterface*>(StreetMid) : Street, false, true);
        if (Gt.Mesh) Gt.Mesh->SetRelativeLocation(FVector((L3X0 + L3X1) * .5f, Gt.Y, RunZ + GateHigh));
        RunGates.Add(Gt);
    }
    RunLamp(FVector((L3X0 + L3X1) * .5f, 8250.f, Top - 40.f), FLinearColor(1.f, .55f, .3f), 22.f, 800.f); ++Lights;

    BuildGateTerminal(S, Look, Sludge);

    // ---- the chimney: from the gate passage's end through a low door west into a 1 m slot between the landing's east wall
    // and this wall, 9.7 m up to the landing's east opening (its sill the lip)
    Block(S, FVector(ChX1, ChY0 - 40.f, Bot), FVector(L3X0, DoorY0, Top + 40.f), OldBrick);
    Block(S, FVector(ChX1, DoorY1, Bot), FVector(L3X0, ChY1 + 40.f, Top + 40.f), OldBrick);
    Block(S, FVector(ChX1, DoorY0, RunZ + DoorH), FVector(L3X0, DoorY1, LidZ + 20.f), OldBrick);
    Block(S, FVector(ChX1, DoorY0, Bot), FVector(L3X0, DoorY1, RunZ), WConc);
    Block(S, FVector(ChX1, ChY0 - 40.f, Top + 40.f), FVector(L3X1, ChY1 + 40.f, LidZ + 20.f), OldBrick);     // over the gate passage's end: to the chimney's top
    Block(S, FVector(ChX0, ChY0 - 40.f, Bot), FVector(ChX1, ChY0, LidZ + 20.f), OldBrick);                   // its ends
    Block(S, FVector(ChX0, ChY1, Bot), FVector(ChX1, ChY1 + 40.f, LidZ + 20.f), OldBrick);
    Block(S, FVector(ChX0, ChY0, Bot), FVector(ChX1, ChY1, RunZ), WConc);                                    // its floor
    Block(S, FVector(ChX0 - 40.f, ChY0 - 40.f, LidZ + 20.f), FVector(ChX1 + 40.f, ChY1 + 40.f, LidZ + 60.f), WDark);   // its roof
    RunLamp(FVector(ChX1 - 20.f, (ChY0 + ChY1) * .5f, RunZ + 500.f), FLinearColor(1.f, .75f, .5f), 18.f, 700.f); ++Lights;
    // rungs long gone: their stubs in the wall
    for (float Z = RunZ + 120.f; Z < LandingZ; Z += 90.f) Bar(Look, FVector(ChX1 - 1.f, ChY0 + 40.f, Z), FVector(ChX1 - 8.f, ChY0 + 40.f, Z - 4.f), 3.f, Rust);

    // the route for the trial (the culvert by its east wall, each break a chained wall run; the steam main; the catwalk; the
    // gates; the door; the chimney)
    SewerRunRoute.Reset();
    const float Wx = L1X1 - 32.f, Cx = (CatX0 + CatX1) * .5f;
    auto Add = [&](const FVector& P, uint8 Move = 0, const FVector& Edge = FVector::ZeroVector, float Kick = 0.f) { FEscapeStep St; St.P = P; St.Move = Move; St.Edge = Edge; St.Top = Kick; SewerRunRoute.Add(St); };
    // (the trial's kicks: the short pits take one run along the wall, no kick; the long one a run, a kick across and a run
    // along the far wall)
    Add(FVector((L1X0 + L1X1) * .5f, 7250.f, RunZ));
    Add(FVector(Wx, 7600.f, RunZ));
    Add(FVector(Wx, 8100.f, RunZ), 2, FVector(Wx, RunPits[0].Y0 - 14.f, RunZ), 1e6f);
    Add(FVector(Wx, 8090.f, RunZ));
    Add(FVector(Wx, 8790.f, RunZ), 2, FVector(Wx, RunPits[1].Y0 - 14.f, RunZ), 190.f);
    Add(FVector(Wx, 8780.f, RunZ));
    Add(FVector(Wx, 9330.f, RunZ), 2, FVector(Wx, RunPits[2].Y0 - 14.f, RunZ), 1e6f);
    Add(FVector(Wx, 9450.f, RunZ));
    Add(FVector(Cx, 9450.f, RunZ));
    Add(FVector(Cx, CatY0 - 60.f, RunZ));
    Add(FVector(Cx, (DoorY0 + DoorY1) * .5f, RunZ));
    Add(FVector((ChX0 + ChX1) * .5f, (DoorY0 + DoorY1) * .5f, RunZ));
    Add(SewerRunChimneyFoot());
    Add(FVector(17560.f, ClimbY, LandingZ), 3, FVector(-1, 0, 0));
    Add(FVector(17450.f, 7860.f, LandingZ));
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_RUN pits=%d vents=%d gates=%d lights=%d route=%d"), int32(UE_ARRAY_COUNT(RunPits)), RunVents.Num(), RunGates.Num(), Lights, SewerRunRoute.Num());
}

void ACitySetting::TickSewerRun(float Dt)
{
    if (!RunVents.Num() && !RunGates.Num()) return;
    if (!bRunPaused) RunClock += Dt;
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0));
    const FVector L = Chuck ? CityLocal(Chuck->GetActorLocation()) : FVector(0, 0, 1e9f);
    const float Feet = static_cast<float>(L.Z) - 36.65f;
    const bool bNear = L.X > L1X0 - 600.f && L.X < L3X1 + 600.f && L.Y > L1Y0 - 600.f && L.Y < L2Y1 + 600.f && L.Z < RunZ + 900.f;
    RunHitWait = FMath::Max(0.f, RunHitWait - Dt);
    // the vents: a hiss and a dribble of steam (the warning), then the jet across the corridor
    RunPuffClock += Dt;
    const bool bPuff = RunPuffClock > .09f;
    if (bPuff) RunPuffClock = 0.f;
    AFeySpores* Fx = bPuff && bNear ? AFeySpores::Get(GetWorld()) : nullptr;
    for (FRunVent& V : RunVents)
    {
        const float Ph = FMath::Fmod(RunClock + V.Offset, VentPeriod);
        const bool bWarn = Ph < VentWarn, bBurn = !bWarn && Ph < VentWarn + VentBurn;
        if (Fx && bWarn && FMath::FRand() < .4f) Fx->Puff(CityWorld(V.Nozzle + V.Dir * 6.f), 0, 25.f, FLinearColor(.62f, .62f, .6f), 30.f, 1, 40.f);
        if (Fx && bBurn) for (float D = 20.f; D < 300.f; D += 70.f) Fx->Puff(CityWorld(V.Nozzle + V.Dir * D + FVector(0, 0, FMath::FRandRange(-10.f, 10.f))), 0, 60.f, FLinearColor(.75f, .75f, .73f), 40.f, 1, 55.f + D * .35f);
        if (Chuck && bBurn && RunHitWait <= 0.f && FMath::Abs(L.X - V.Nozzle.X) < 55.f && L.Y > L2Y0 && L.Y < L2Y1 && Feet < RunZ + 150.f && Feet > RunZ - 40.f)
            if (Chuck->TakeBite(Chuck->GetActorLocation() - V.Dir * 60.f, 1))
            { ++RunSteamHits; RunHitWait = .8f; UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_RUN_STEAM sanity=%d at=%s"), Chuck->GetSanity(), *L.ToCompactString()); }
    }
    // the gates: up, slam down to 38 cm, hang, rise
    bool bAnySlam = false;
    for (FRunGate& G : RunGates)
    {
        const float Ph = FMath::Fmod(RunClock + G.Offset, GatePeriod);
        float Bottom;
        if (Ph < GateUp) Bottom = GateHigh;
        else if (Ph < GateUp + GateDrop) Bottom = FMath::Lerp(GateHigh, GateLow, FMath::Square((Ph - GateUp) / GateDrop));
        else if (Ph < GateUp + GateDrop + GateHold) Bottom = GateLow;
        else Bottom = FMath::Lerp(GateLow, GateHigh, FMath::SmoothStep(0.f, 1.f, (Ph - GateUp - GateDrop - GateHold) / (GatePeriod - GateUp - GateDrop - GateHold)));
        const bool bSlam = G.LastBottom > GateLow + 1.f && Bottom <= GateLow + 1.f;
        G.LastBottom = Bottom; bAnySlam |= bSlam;
        if (G.Mesh) G.Mesh->SetRelativeLocation(FVector((L3X0 + L3X1) * .5f, G.Y, RunZ + Bottom));
        if (bSlam && bNear) for (float X = L3X0 + 40.f; X < L3X1; X += 90.f) if (Fx || (Fx = AFeySpores::Get(GetWorld()))) Fx->Puff(CityWorld(FVector(X, G.Y, RunZ + 5.f)), 6, 80.f, FLinearColor(.3f, .28f, .25f), 10.f, 1, 35.f);
        const float Clear = Chuck && Chuck->IsRolling() ? 32.f : 60.f;
        if (Chuck && RunHitWait <= 0.f && FMath::Abs(L.Y - G.Y) < 26.f && L.X > L3X0 && L.X < L3X1 && Feet > RunZ - 30.f && RunZ + Bottom < Feet + Clear)
        {
            const float Side = L.Y > G.Y ? 1.f : -1.f;
            const FVector From = CityWorld(FVector(L.X, G.Y - Side * 80.f, L.Z));
            Chuck->TakeBite(From, 1, false, true);
            Chuck->Blasted(From, 380.f, 160.f);
            ++RunGateHits; RunHitWait = .8f;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_RUN_GATE sanity=%d rolling=%d bottom=%.0f at=%s"), Chuck->GetSanity(), Chuck->IsRolling(), Bottom, *L.ToCompactString());
        }
    }
    TickGateTerminal(Dt, bAnySlam, bNear);
}

bool ACitySetting::IsRunGateDropping(int32 I) const
{
    if (!RunGates.IsValidIndex(I)) return false;
    const float Ph = FMath::Fmod(RunClock + RunGates[I].Offset, GatePeriod);
    return Ph > GateUp - .12f && Ph < GateUp + GateDrop;
}

// ======================================================================================================================
// The gates' control terminal (2026-12-30, the user: "In front of the first gate for the sluice gate challenge in the sewer add a
// control terminal with the radioactive sludge dripping on the terminal and some sparks coming from it creating narrative setting
// for why the gates are opening and closing like they are"). To the right of the way, its back to the first gate, facing him as he
// comes off the catwalk: a steel cabinet with a sloped desk and two screens, its cables running up the wall to a motor on each
// gate's channel. A sludge pipe over it has split at the elbow: the sludge has run over its hood, down its face and its desk and
// lies at its foot (it burns, as all of it does). One screen still shows the gates; the other is burst, and sparks spit from it, a
// shower of them each time a gate slams. A pair of lamps for each gate, green while it is up, red as it falls.
// ======================================================================================================================

namespace
{
    const FVector TermAt(18084.f, 8405.f, RunZ);   // the middle of its back's foot; it faces +Y
    FVector Tm(float X, float Y, float Z) { return TermAt + FVector(X, Y, Z); }
    // A run of sludge over a surface: along Pts (out of it by N), its edges wavering, thick in the middle, its end round.
    void SludgeRun(FMapSurf& S, const TArray<FVector>& Pts, const TArray<FVector>& Ns, float Half, float Seed)
    {
        TArray<FVector> P, N; TArray<float> U; float Len = 0.f; for (int32 I = 0; I + 1 < Pts.Num(); ++I) Len += FVector::Dist(Pts[I], Pts[I + 1]);
        float Run = 0.f;
        for (int32 I = 0; I + 1 < Pts.Num(); ++I)
        {
            const float L = FVector::Dist(Pts[I], Pts[I + 1]); const int32 K = FMath::Max(1, FMath::CeilToInt(L / 2.5f));
            for (int32 J = I ? 1 : 0; J <= K; ++J) { const float T = float(J) / K; P.Add(FMath::Lerp(Pts[I], Pts[I + 1], T)); N.Add(FMath::Lerp(Ns[I], Ns[I + 1], FMath::SmoothStep(0.f, 1.f, T)).GetSafeNormal()); U.Add(Run + L * T); }
            Run += L;
        }
        constexpr int32 W = 8; const int32 Base = S.V.Num();
        for (int32 I = 0; I < P.Num(); ++I)
        {
            const FVector D = (P[FMath::Min(I + 1, P.Num() - 1)] - P[FMath::Max(I - 1, 0)]).GetSafeNormal(), Side = FVector::CrossProduct(N[I], D).GetSafeNormal();
            const float End = FMath::Sqrt(FMath::Clamp((Len - U[I]) / (Half * 1.1f), 0.f, 1.f)), Bead = 1.f + .45f * FMath::Exp(-FMath::Square((Len - U[I] - Half) / (Half * .9f)));
            const float Hw = Half * End * Bead * (.82f + .16f * FMath::Sin(U[I] * .19f + Seed) + .1f * FMath::Sin(U[I] * .47f + Seed * 2.3f)), Th = (.7f + .16f * Half) * End * Bead;
            for (int32 J = 0; J <= W; ++J)
            {
                const float A = PI * J / W, C = -FMath::Cos(A), Sn = FMath::Sin(A);
                S.Vert(P[I] + Side * (Hw * C) + N[I] * (Th * Sn - .1f), (Side * (C * .7f) + N[I] * (Sn + .15f)).GetSafeNormal(), FVector2D(J * .1f, U[I] / 60.f), FColor::White);
            }
        }
        for (int32 I = 0; I + 1 < P.Num(); ++I) for (int32 J = 0; J < W; ++J) { const int32 A = Base + I * (W + 1) + J, B = A + 1, C = A + W + 1, D = C + 1; const FVector Nn = S.N[A] + S.N[D]; S.TriFacing(A, B, D, Nn); S.TriFacing(A, D, C, Nn); }
    }
    // A pat of it lying on a flat top or the floor: its rim wavering, rounded down to it.
    void SludgePat(FMapSurf& S, const FVector& C, float Rx, float Ry, float Th, float Seed)
    {
        constexpr int32 Ns = 36; const FVector2D Pf[] = {{0.f, 1.f}, {.6f, 1.f}, {.86f, .8f}, {.97f, .45f}, {1.f, 0.f}}; const int32 Base = S.V.Num();
        for (const FVector2D& Q : Pf) for (int32 J = 0; J <= Ns; ++J)
        {
            const float A = 2.f * PI * J / Ns, R = Q.X * (1.f + .13f * FMath::Sin(3.f * A + Seed) + .08f * FMath::Sin(5.f * A + Seed * 2.f) + .04f * FMath::Sin(9.f * A + Seed * 3.f));
            S.Vert(C + FVector(Rx * R * FMath::Cos(A), Ry * R * FMath::Sin(A), Th * Q.Y), FVector(FMath::Cos(A) * Q.X * Q.X, FMath::Sin(A) * Q.X * Q.X, .35f + Q.Y).GetSafeNormal(), FVector2D(R * FMath::Cos(A), R * FMath::Sin(A)), FColor::White);
        }
        for (int32 I = 0; I + 1 < UE_ARRAY_COUNT(Pf); ++I) for (int32 J = 0; J < Ns; ++J) { const int32 A = Base + I * (Ns + 1) + J, B = A + 1, Cc = A + Ns + 1, D = Cc + 1; if (I) S.TriFacing(A, B, D, FVector::UpVector); S.TriFacing(A, D, Cc, FVector::UpVector); }
    }
}

void ACitySetting::BuildGateTerminal(FMapSurf& S, FMapSurf& Look, FMapSurf& Sludge)
{
    TermSparks.Reset(); TermDrips.Reset(); TermLamps.Reset();
    // (the neon's material, far dimmer: at its own strength the picture and the lamps burn out to white)
    UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityNeon.M_CityNeon"));
    if (Lit) { auto* Mid = UMaterialInstanceDynamic::Create(Lit, this); Mid->SetScalarParameterValue(TEXT("Bright"), 1.3f); Lit = Mid; }
    const FVector Fy(0, 1, 0); const FVector Sl = FVector(0, 24, 30).GetSafeNormal();   // (the desk's slope: out 30, down 24)
    const FColor Case = K(KMetal, .17f, .24f, .2f), CaseDk = K(KMetal, .09f, .125f, .11f), Dead = K(KPaint, .02f, .026f, .024f), Dial = K(KPaint, .62f, .6f, .5f), Red = K(KPaint, .5f, .05f, .035f), Bone = K(KPaint, .55f, .52f, .44f);
    // ---- the cabinet: plinth, body, the desk's wedge, the back panel, the hood
    Block(S, Tm(-56, 0, 0), Tm(56, 44, 9), WConc);
    Block(S, Tm(-52, 0, 9), Tm(52, 38, 78), Case);
    {
        const FVector A0 = Tm(-52, 16, 104), A1 = Tm(52, 16, 104), B0 = Tm(-52, 46, 80), B1 = Tm(52, 46, 80), C0 = Tm(-52, 46, 74), C1 = Tm(52, 46, 74), D0 = Tm(-52, 38, 74), D1 = Tm(52, 38, 74), E0 = Tm(-52, 16, 74), E1 = Tm(52, 16, 74);
        S.Face(A0, A1, B1, B0, Sl, CaseDk); S.Face(B0, B1, C1, C0, Fy, Case); S.Face(C0, C1, D1, D0, FVector::DownVector, Case);
        for (const float Sd : {-1.f, 1.f}) { const bool R = Sd > 0.f; S.Face(R ? A1 : A0, R ? B1 : B0, R ? C1 : C0, R ? E1 : E0, FVector(Sd, 0, 0), Case); }
    }
    Block(S, Tm(-52, 0, 78), Tm(52, 16, 168), Case);
    Block(S, Tm(-56, -2, 168), Tm(56, 26, 173), Rust);
    for (const float X : {-50.f, 50.f}) for (float Z = 16.f; Z < 74.f; Z += 14.f) WorksDisc(Look, Tm(X, 38.4f, Z), Fy, 0.f, 1.1f, 0.f, 2.f * PI, 6, Iron);   // rivets
    for (const float X : {-50.f, 50.f}) for (float Z = 110.f; Z < 166.f; Z += 13.f) WorksDisc(Look, Tm(X, 16.4f, Z), Fy, 0.f, 1.1f, 0.f, 2.f * PI, 6, Iron);
    for (float X = -52.f; X < 51.f; X += 13.f) Look.Face(Tm(X, 46.3f, 80), Tm(X + 6.5f, 46.3f, 80), Tm(X + 6.5f, 46.3f, 74), Tm(X, 46.3f, 74), Fy, WHazard);   // hazard paint along its lip
    // ---- the cabinet's front: a plate with the trefoil, two dials, its door hanging open on dark works and torn wires
    {
        const FVector C = Tm(-30, 38.3f, 50); WorksDisc(Look, C, Fy, 0.f, 15.f, 0.f, 2.f * PI, 24, WYellow); WorksDisc(Look, C + Fy * .3f, Fy, 0.f, 2.6f, 0.f, 2.f * PI, 12, WBlack);
        for (int32 I = 0; I < 3; ++I) { const float A = HALF_PI + I * 2.f * PI / 3.f; WorksDisc(Look, C + Fy * .3f, Fy, 4.f, 12.6f, A - PI / 6.f, A + PI / 6.f, 6, WBlack); }
        Look.Face(Tm(2, 38.3f, 70), Tm(42, 38.3f, 70), Tm(42, 38.3f, 16), Tm(2, 38.3f, 16), Fy, Dead);
        for (const float X : {2.f, 42.f}) Bar(Look, Tm(X, 38.6f, 15), Tm(X, 38.6f, 71), 2.f, CaseDk);
        for (const float Z : {15.f, 71.f}) Bar(Look, Tm(1, 38.6f, Z), Tm(43, 38.6f, Z), 2.f, CaseDk);
        TwoSided(Look, Tm(43, 39, 70), Tm(54, 62, 67), Tm(54, 62, 13), Tm(43, 39, 16), Case);   // the door
        for (int32 I = 0; I < 3; ++I) Block(Look, Tm(6.f, 38.4f, 24.f + 14.f * I), Tm(38.f, 39.6f, 30.f + 14.f * I), I % 2 ? CaseDk : Rust);   // breakers in it
        const FColor Wire[] = {Red, WYellow, K(KPaint, .06f, .12f, .4f), Bone};
        for (int32 I = 0; I < 5; ++I) { FVector P = Tm(8.f + 6.5f * I, 39.f, 66.f - 3.f * (I % 2)); for (int32 J = 1; J <= 5; ++J) { const float T = J / 5.f; const FVector Q = Tm(8.f + 6.5f * I + 5.f * FMath::Sin(T * 2.4f + I * 1.7f), 39.f + 7.f * FMath::Sin(T * PI * .8f), 66.f - 3.f * (I % 2) - (18.f + 7.f * (I * 3 % 5)) * T); Bar(Look, P, Q, .9f, Wire[I % 4]); P = Q; } }
    }
    // ---- the desk: rows of buttons, a row of switches, the gates' two big levers thrown opposite ways
    auto Desk = [&](float X, float U, float Up) { return Tm(X, FMath::Lerp(17.f, 45.f, U), FMath::Lerp(103.2f, 80.8f, U)) + Sl * Up; };
    const FColor Keys[] = {Bone, Bone, Red, Bone, WYellow, K(KPaint, .06f, .22f, .09f), Bone, Dead};
    for (int32 R = 0; R < 3; ++R) for (int32 I = 0; I < 8; ++I) Bar(Look, Desk(-46.f + 6.2f * I, .28f + .2f * R, 0.f), Desk(-46.f + 6.2f * I, .28f + .2f * R, (I * 5 + R * 3) % 7 == 0 ? .5f : 1.7f), 3.8f, Keys[(I + R * 3) % 8]);
    for (int32 I = 0; I < 2; ++I)
    {
        const float X = 18.f + 20.f * I; const FVector A = Desk(X, .55f, 0.f), B = A + (Sl * .8f + FVector(0, I ? .9f : -.75f, I ? -.1f : .7f)).GetSafeNormal() * 19.f;
        Look.Face(Desk(X - 2.f, .2f, .3f), Desk(X + 2.f, .2f, .3f), Desk(X + 2.f, .9f, .3f), Desk(X - 2.f, .9f, .3f), Sl, WBlack); Bar(Look, A, B, 1.8f, Iron); Bar(Look, B - (B - A).GetSafeNormal() * 5.f, B + (B - A).GetSafeNormal() * 2.f, 4.f, Red);
    }
    // ---- the panel: a screen that still shows the gates, a burst one, a dial by each lamp pair
    auto Screen = [&](float X0, float X1)
    {
        for (const float Z : {120.f, 156.f}) Bar(Look, Tm(X0 - 2.f, 18, Z), Tm(X1 + 2.f, 18, Z), 5.f, WBlack);
        for (const float X : {X0, X1}) Bar(Look, Tm(X, 18, 118), Tm(X, 18, 158), 5.f, WBlack);
        Look.Face(Tm(X0, 16.6f, 156), Tm(X1, 16.6f, 156), Tm(X1, 16.6f, 120), Tm(X0, 16.6f, 120), Fy, Dead);
    };
    Screen(-46.f, -3.f); Screen(6.f, 46.f);
    for (int32 I = 0; I < 9; ++I)   // the burst one: shards still in its frame, black within
    {
        const float A = 2.f * PI * I / 9.f + .3f, X = 26.f + 19.f * FMath::Cos(A), Z = 138.f + 17.f * FMath::Sin(A); const FVector In = Tm(26.f, 16.f, 138.f) - Tm(X, 16.f, Z), Sd = FVector::CrossProduct(In, Fy).GetSafeNormal() * (4.f + I % 3);
        TwoSided(Look, Tm(X, 18.6f, Z) - Sd, Tm(X, 18.6f, Z) + Sd, Tm(X, 17.6f, Z) + In * (.24f + .07f * (I * 2 % 4)), Tm(X, 17.6f, Z) + In * (.22f + .07f * (I * 2 % 4)), K(KPaint, .1f, .15f, .13f));
    }
    for (int32 I = 0; I < 4; ++I) { FVector P = Tm(17.f + 6.f * I, 17.f, 150.f - 4.f * I); for (int32 J = 1; J <= 4; ++J) { const FVector Q = P + FVector(2.f * FMath::Sin(J * 1.9f + I), J < 3 ? 2.4f : -.8f, -(4.f + 2.f * (I % 2))); Bar(Look, P, Q, .8f, I % 2 ? Red : WYellow); P = Q; } }
    for (const float X : {-46.f, 46.f}) { WorksDisc(Look, Tm(X * .87f, 17.f, 111.f), Fy, 0.f, 4.6f, 0.f, 2.f * PI, 16, Dial); WorksDisc(Look, Tm(X * .87f, 17.1f, 111.f), Fy, 4.2f, 5.2f, 0.f, 2.f * PI, 16, WBlack); Bar(Look, Tm(X * .87f, 17.6f, 111.f), Tm(X * .87f + (X < 0 ? 2.6f : -3.2f), 17.6f, X < 0 ? 113.6f : 111.4f), .6f, Red); }
    {
        // the lit picture: the frame of each gate, its bar, the water's line
        FMapSurf G; const FColor Phos(20, 150, 52, 255), Dim(4, 34, 12, 255);
        G.Face(Tm(-43.5f, 16.9f, 153.5f), Tm(-5.5f, 16.9f, 153.5f), Tm(-5.5f, 16.9f, 122.5f), Tm(-43.5f, 16.9f, 122.5f), Fy, FColor(0, 7, 3, 255));
        auto Ln = [&](float X0, float Z0, float X1, float Z1, float W, const FColor& C) { const FVector A = Tm(X0, 17.2f, Z0), B = Tm(X1, 17.2f, Z1), N = FVector::CrossProduct((B - A).GetSafeNormal(), Fy) * W; G.Face(A - N, B - N, B + N, A + N, Fy, C); };
        for (int32 I = 0; I < 2; ++I) { const float X = -39.f + 18.f * I; Ln(X, 126, X, 149, .4f, Phos); Ln(X + 11.f, 126, X + 11.f, 149, .4f, Phos); Ln(X, 149, X + 11.f, 149, .4f, Phos); for (int32 J = 0; J < 4; ++J) Ln(X + 1.5f, (I ? 131.f : 139.f) + 2.6f * J, X + 9.5f, (I ? 131.f : 139.f) + 2.6f * J, .7f, Phos); }
        for (float Z = 123.5f; Z < 153.f; Z += 1.6f) Ln(-43.f, Z, -6.f, Z, .16f, Dim);
        for (int32 J = 0; J < 9; ++J) Ln(-43.f + 4.f * J, 124.5f + (J % 2), -39.f + 4.f * J, 124.5f + ((J + 1) % 2), .3f, Phos);
        TermScreen = Emit(TEXT("CitySewerTermScreen"), G, Lit, false, false);
    }
    for (int32 I = 0; I < 4; ++I)
    {
        // each gate's pair, on the panel and again on its motor
        const bool bUp = I % 2 == 0; const float X = (I / 2 ? 10.f : -22.f) + (bUp ? 0.f : 11.f), Gy = GateY[I / 2] + 26.f; FMapSurf G; const FColor C = bUp ? FColor(14, 150, 40, 255) : FColor(190, 14, 6, 255);
        WorksDisc(G, Tm(X, 18.2f, 111.f), Fy, 0.f, 2.7f, 0.f, 2.f * PI, 14, C); WorksDisc(G, FVector(L3X1 - 36.f, Gy + 13.2f, RunZ + (bUp ? 268.f : 256.f)), Fy, 0.f, 3.4f, 0.f, 2.f * PI, 14, C);
        TermLamps.Add(Emit(*FString::Printf(TEXT("CitySewerTermLamp%d"), I), G, Lit, false, false));
        WorksDisc(Look, Tm(X, 17.f, 111.f), Fy, 0.f, 3.8f, 0.f, 2.f * PI, 14, WBlack); WorksDisc(Look, FVector(L3X1 - 36.f, Gy + 13.1f, RunZ + (bUp ? 268.f : 256.f)), Fy, 0.f, 4.4f, 0.f, 2.f * PI, 14, WBlack);
    }
    // ---- its cables: out of its top, across to the wall, up it and along to a motor by each gate's channel
    for (int32 I = 0; I < 2; ++I)
    {
        const float Zr = RunZ + 306.f + 13.f * I, Xw = L3X1 - 5.f, Gy = GateY[I] + 26.f; const FColor C = I ? Rust : Iron;
        const FVector A = Tm(40.f + 8.f * I, 8.f, 173.f), B(A.X, A.Y, Zr - 26.f), Cc(Xw, A.Y, Zr - 10.f), D(Xw, A.Y, Zr), E(Xw, Gy, Zr), F(Xw - 14.f, Gy, RunZ + 284.f);
        for (const TPair<FVector, FVector>& Q : {TPair<FVector, FVector>(A, B), {B, Cc}, {Cc, D}, {D, E}, {E, F}}) WorksTube(Look, Q.Key, Q.Value, 3.2f, 10, C);
        Block(Look, FVector(L3X1 - 52.f, Gy - 12.f, RunZ + 244.f), FVector(L3X1, Gy + 12.f, RunZ + 284.f), Case); WorksTube(Look, FVector(L3X1 - 74.f, Gy, RunZ + 264.f), FVector(L3X1 - 52.f, Gy, RunZ + 264.f), 11.f, 14, Iron); WorksDisc(Look, FVector(L3X1 - 74.f, Gy, RunZ + 264.f), FVector(-1, 0, 0), 0.f, 11.f, 0.f, 2.f * PI, 14, Rust);
    }
    // ---- the split pipe over it, and what has run out of it
    const float Pz = 232.f; const FVector Mouth = Tm(-6.f, 14.f, Pz - 22.f);
    WorksTube(Look, FVector(L3X1, TermAt.Y + 14.f, RunZ + Pz), Tm(-6.f, 14.f, Pz), 11.f, 16, Rust); WorksTube(Look, Tm(-6.f, 14.f, Pz + 11.f), Mouth, 11.4f, 16, Rust); WorksDisc(Look, Tm(-6.f, 14.f, Pz + 11.f), FVector::UpVector, 0.f, 11.4f, 0.f, 2.f * PI, 16, Rust);
    for (const float X : {18.f, 52.f}) WorksTube(Look, Tm(X, 14.f, Pz), Tm(X + 4.f, 14.f, Pz), 14.f, 16, Iron);
    WorksDisc(Sludge, Mouth + FVector(0, 0, .6f), FVector::DownVector, 0.f, 10.8f, 0.f, 2.f * PI, 16, FColor::White);
    { const FVector2D Pf[] = {{0.f, 14.f}, {8.f, 13.f}, {7.f, 6.f}, {3.6f, 0.f}, {2.f, -9.f}, {2.4f, -13.f}, {0.f, -16.f}}; Sludge.LatheSmooth(Mouth - FVector(0, 0, 10.f), Pf, 14, FColor::White, 3); }
    SludgeRun(Sludge, {Tm(16, 25, Pz + 2), Tm(16, 25, Pz - 9), Tm(16, 22, Pz - 18)}, {Fy, Fy, FVector(0, .6f, -.8f)}, 4.f, .4f);
    SludgePat(Sludge, Tm(-6, 12, 172.8f), 40.f, 12.f, 3.f, 1.1f);
    const FVector Ho = Fy, Uz = FVector::UpVector;
    auto Hang = [&](float X, float L, float H, float Sd) { SludgeRun(Sludge, {Tm(X, 16, 175), Tm(X, 26, 173.4f), Tm(X, 26.6f, 167), Tm(X, 26.2f, 167 - L)}, {Uz, (Uz + Ho).GetSafeNormal(), Ho, Ho}, H, Sd); };
    Hang(-34, 9, 2.6f, 2.f); Hang(-24, 21, 3.6f, 3.f); Hang(9, 14, 3.f, 5.f); Hang(24, 6, 2.2f, 6.f);
    // the great run: off the hood, down the panel between the screens, over the desk and its lip, down its front to the floor
    SludgeRun(Sludge, {Tm(-7, 14, 175), Tm(-7, 26, 173.4f), Tm(-5, 25, 162), Tm(-1, 21.4f, 150), Tm(1, 21, 122), Tm(1, 18, 112), Tm(1, 17, 105), Tm(0, 45.4f, 81.2f), Tm(0, 47, 79), Tm(-1, 46.6f, 72), Tm(-2, 39.4f, 62), Tm(-2, 39, 14), Tm(-2, 44, 9), Tm(-2, 45, 1)},
        {Uz, (Uz + Ho).GetSafeNormal(), Ho, Ho, Ho, Ho, (Ho + Sl).GetSafeNormal(), Sl, (Ho + Sl).GetSafeNormal(), Ho, Ho, Ho, (Uz + Ho).GetSafeNormal(), Ho}, 7.5f, .7f);
    SludgeRun(Sludge, {Tm(-28, 16.6f, 119), Tm(-28, 17, 105), Tm(-27, 45.4f, 81.2f), Tm(-27, 47, 79), Tm(-27, 46.6f, 60)}, {Ho, (Ho + Sl).GetSafeNormal(), Sl, (Ho + Sl).GetSafeNormal(), Ho}, 4.2f, 1.9f);
    SludgeRun(Sludge, {Tm(-13, 24, 97.6f), Tm(-12, 45.4f, 81.2f), Tm(-12, 47, 79), Tm(-12, 46.6f, 67)}, {Sl, Sl, (Ho + Sl).GetSafeNormal(), Ho}, 5.f, 4.1f);
    SludgeRun(Sludge, {Tm(12, 30, 92.8f), Tm(13, 45.4f, 81.2f), Tm(13, 47, 79), Tm(13, 46.6f, 70)}, {Sl, Sl, (Ho + Sl).GetSafeNormal(), Ho}, 3.4f, 2.7f);
    const FVector Pool = Tm(-6.f, 64.f, .4f); SludgePat(Sludge, Pool, 44.f, 25.f, 1.2f, 2.4f); SludgePat(Sludge, Tm(-52.f, 55.f, .4f), 8.f, 6.f, .9f, .3f);
    SludgePools().Add({FRect2{static_cast<float>(Pool.X) - 36.f, static_cast<float>(Pool.Y) - 19.f, static_cast<float>(Pool.X) + 36.f, static_cast<float>(Pool.Y) + 19.f}, RunZ + 1.5f});
    // ---- what moves: the drips, the sparks
    UMaterialInterface* Ooze = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CitySludge.M_CitySludge"));
    struct FFrom { FVector P; float To, Period; };
    const FFrom Falls[] = {{Mouth - FVector(0, 0, 25.f), 177.f, 1.15f}, {Mouth + FVector(6.f, 2.f, -10.f), 176.f, 1.9f}, {Tm(-24, 26.2f, 147), 98.f, 2.3f}, {Tm(9, 26.2f, 154), 98.f, 2.9f}, {Tm(-27, 47, 60), 1.f, 2.1f}, {Tm(-12, 47, 67), 1.f, 1.7f}, {Tm(13, 47, 70), 1.f, 2.6f}};
    for (int32 I = 0; I < UE_ARRAY_COUNT(Falls); ++I)
    {
        FMapSurf G; const float R = I == 0 ? 2.f : 1.35f; const FVector2D Pf[] = {{0.f, R * 3.4f}, {R * .3f, R * 2.f}, {R, 0.f}, {R * .75f, -R * .75f}, {0.f, -R * 1.05f}}; G.LatheSmooth(FVector::ZeroVector, Pf, 10, FColor::White, 3);
        FTermDrip D; D.From = Falls[I].P; D.To = static_cast<float>(TermAt.Z) + Falls[I].To; D.Period = Falls[I].Period; D.Clock = .37f * I; D.Mesh = Emit(*FString::Printf(TEXT("CitySewerTermDrip%d"), I), G, Ooze, false, false); if (D.Mesh) D.Mesh->SetRelativeLocation(D.From); TermDrips.Add(D);
    }
    TermSparkMesh = NewObject<UProceduralMeshComponent>(this, TEXT("CitySewerTermSparks")); TermSparkMesh->SetupAttachment(RootComponent); TermSparkMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); TermSparkMesh->SetCastShadow(false); TermSparkMesh->RegisterComponent();
    AddColorLamp(Tm(-6.f, 70.f, 120.f), FLinearColor(.3f, 1.f, .3f), 3.5f, 260.f); Lamps.Last()->SetSourceRadius(0.f); Lamps.Last()->SetSpecularScale(.3f);
    AddColorLamp(Tm(26.f, 34.f, 138.f), FLinearColor(1.f, .72f, .42f), 0.f, 420.f); TermFlash = Lamps.Last(); TermFlash->SetSourceRadius(0.f);
    TermAtt = NewObject<USoundAttenuation>(this); TermAtt->Attenuation.bAttenuate = true; TermAtt->Attenuation.bSpatialize = true; TermAtt->Attenuation.AttenuationShape = EAttenuationShape::Sphere; TermAtt->Attenuation.AttenuationShapeExtents = FVector(120.f, 0, 0); TermAtt->Attenuation.FalloffDistance = 900.f;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GATE_TERMINAL at=%s drips=%d lamps=%d"), *TermAt.ToCompactString(), TermDrips.Num(), TermLamps.Num());
}

void ACitySetting::TickGateTerminal(float Dt, bool bSlam, bool bNear)
{
    if (!TermSparkMesh) return;
    if (!bNear) { if (TermSparks.Num()) { TermSparks.Reset(); TermSparkMesh->ClearAllMeshSections(); } if (TermFlash) TermFlash->SetIntensity(0.f); return; }
    TermClock += Dt;
    // the drips: each swells at its lip, lets go, and lands with a few green flecks
    for (FTermDrip& D : TermDrips)
    {
        D.Clock += Dt; if (D.Clock > D.Period) { D.Clock -= D.Period; D.bLanded = false; }
        const float Hangs = D.Period * .55f, T = D.Clock - Hangs, Z = static_cast<float>(D.From.Z) - (T > 0.f ? 490.f * T * T : 0.f); const bool bDown = Z <= D.To;
        if (D.Mesh) { D.Mesh->SetRelativeLocation(FVector(D.From.X, D.From.Y, FMath::Max(Z, D.To))); D.Mesh->SetRelativeScale3D(FVector(bDown ? .001f : T > 0.f ? 1.f : FMath::Max(.05f, FMath::SmoothStep(0.f, 1.f, D.Clock / Hangs)))); }
        if (bDown && !D.bLanded) { D.bLanded = true; ++TermDripsFallen; if (AFeySpores* Fx = AFeySpores::Get(GetWorld())) for (int32 I = 0; I < 3; ++I) Fx->Grain(CityWorld(FVector(D.From.X, D.From.Y, D.To + 1.f)), FVector(FMath::FRandRange(-28.f, 28.f), FMath::FRandRange(0.f, 34.f), FMath::FRandRange(18.f, 46.f)), FLinearColor(.2f, .9f, .15f), .45f, 1.1f); }
    }
    // the sparks: a spit now and then, a shower when a gate slams; the screen and the lamps stutter with it
    int32 Throw = 0; if ((TermNext -= Dt) <= 0.f) { TermNext = FMath::FRandRange(.45f, 1.7f); Throw = FMath::RandRange(4, 9); } if (bSlam) Throw = 26;
    if (Throw)
    {
        const FVector From = Throw < 7 && FMath::FRand() < .4f ? Tm(22.f, 42.f, 56.f) : Tm(26.f, 19.f, 138.f); ++TermBursts;
        for (int32 I = 0; I < Throw && TermSparks.Num() < 90; ++I) { FTermSpark P; P.P = From + FMath::VRand() * 4.f; const float A = FMath::FRandRange(-1.25f, 1.25f), Sp = FMath::FRandRange(70.f, bSlam ? 330.f : 220.f); P.V = FVector(FMath::Sin(A) * Sp, FMath::Cos(A) * Sp * .75f, FMath::FRandRange(-20.f, 210.f)); P.Life = FMath::FRandRange(.35f, 1.1f); TermSparks.Add(P); }
        TermBlink = bSlam ? .38f : .14f; TermFlashK = bSlam ? 1.f : .5f;
        if (TermFlash) TermFlash->SetRelativeLocation(From + FVector(0, 14, 0));
        if (USoundBase* Fizz = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_DragonCharge_00.SFX_DragonCharge_00"))) UGameplayStatics::PlaySoundAtLocation(this, Fizz, CityWorld(From), bSlam ? .3f : .13f, FMath::FRandRange(1.7f, 2.3f), bSlam ? .55f : .8f, TermAtt);
        if (bSlam) if (AFeySpores* Fx = AFeySpores::Get(GetWorld())) Fx->Puff(CityWorld(From + FVector(0, 6, 4)), 0, 14.f, FLinearColor(.24f, .24f, .23f), 26.f, 1, 20.f);
    }
    TermBlink = FMath::Max(0.f, TermBlink - Dt); TermFlashK = FMath::Max(0.f, TermFlashK - Dt * 3.2f);
    const bool bOn = TermBlink <= 0.f || FMath::Fmod(TermClock * 17.f, 1.f) > .55f;
    if (TermScreen) TermScreen->SetVisibility(bOn);
    for (int32 I = 0; I < TermLamps.Num(); ++I) if (TermLamps[I] && RunGates.IsValidIndex(I / 2)) { const float Ph = FMath::Fmod(RunClock + RunGates[I / 2].Offset, GatePeriod); TermLamps[I]->SetVisibility(bOn && (I % 2 == 0) == (Ph < GateUp - .25f)); }
    if (TermFlash) TermFlash->SetIntensity(26.f * TermFlashK * FMath::FRandRange(.35f, 1.f));
    FMapSurf G; const APlayerController* PC = GetWorld()->GetFirstPlayerController(); const FVector Eye = PC && PC->PlayerCameraManager ? CityLocal(PC->PlayerCameraManager->GetCameraLocation()) : Tm(0, 200, 100);
    for (int32 I = TermSparks.Num() - 1; I >= 0; --I)
    {
        FTermSpark& P = TermSparks[I]; if ((P.Age += Dt) > P.Life) { TermSparks.RemoveAtSwap(I); continue; }
        P.V.Z -= 980.f * Dt; P.P += P.V * Dt; if (P.P.Z < RunZ + .6f) { P.P.Z = RunZ + .6f; P.V = FVector(P.V.X * .55f, P.V.Y * .55f, FMath::Abs(P.V.Z) * .3f); }
        const float K0 = 1.f - P.Age / P.Life; const FVector D = P.V.GetSafeNormal(), A = P.P - D * FMath::Clamp(static_cast<float>(P.V.Size()) * .03f, 1.f, 9.f), X = FVector::CrossProduct(D, Eye - P.P).GetSafeNormal() * (.22f + .32f * K0);
        G.Face(A - X, P.P - X, P.P + X, A + X, (Eye - P.P).GetSafeNormal(), FColor(255, uint8(70.f + 130.f * K0), uint8(10.f + 90.f * K0 * K0), 255));
    }
    if (!G.V.Num()) { TermSparkMesh->ClearAllMeshSections(); return; }
    TermSparkMesh->CreateMeshSection(0, G.V, G.T, G.N, G.UV, G.C, G.Tan, false);
    if (!TermSparkMesh->GetMaterial(0)) if (auto* Hot = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityNeon.M_CityNeon"))) { auto* Mid = UMaterialInstanceDynamic::Create(Hot, this); Mid->SetScalarParameterValue(TEXT("Bright"), 6.f); TermSparkMesh->SetMaterial(0, Mid); }
}
