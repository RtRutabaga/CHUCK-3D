#include "CitySetting.h"
#include "ChuckCharacter.h"
#include "ChuckClimbable.h"
#include "EnemyRat.h"
#include "FeyMesh.h"
#include "ProceduralMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SpotLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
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
    void Block(FMapSurf& S, const FVector& A, const FVector& B, const FColor& Col) { S.Box((A + B) * .5f, (B - A).GetAbs() * .5f, 0.f, Col); }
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
    // The bounds (local): everything the sewer has, its entry tunnel and shaft included (for InCitySewer).
    constexpr float SewerX0 = 13600.f, SewerX1 = 24400.f, SewerY0 = 4500.f, SewerY1 = 11100.f;

    struct FRect2 { float X0, Y0, X1, Y1; bool Has(float X, float Y) const { return X > X0 && X < X1 && Y > Y0 && Y < Y1; } };
    // The places (CITY.md S1-S2). Canal A (S1) from the entry tunnel west to hall 1; canal B north to the turn; canal C
    // (S2) west to hall 2.
    constexpr float AY = 5440.f;                      // canal A's centre line (its north walk takes the tunnel)
    constexpr float BX = 19600.f, CY = 10100.f;       // canal B's, canal C's
    const FRect2 Hall1 = {18800.f, 4640.f, 20400.f, 6240.f};
    const FRect2 Turn = {19100.f, 9600.f, 20100.f, 10600.f};
    const FRect2 Hall2 = {13800.f, 9300.f, 15400.f, 10900.f};
    constexpr float TunnelEnd = 23300.f;              // where the entry tunnel meets canal A's end wall
}

namespace City
{
    bool InSewerBounds(const FVector& L)
    {
        if (L.X <= SewerX0 || L.X >= SewerX1 || L.Y <= SewerY0 || L.Y >= SewerY1 || L.Z <= Bed - 400.f) return false;
        // under the streets; and the whole of the shaft's column, from over the pit's floor down (he drops through it)
        return L.Z < -150.f || (L.X > 24070.f && L.Y > 5570.f && L.Y < 5830.f && L.Z < 200.f);
    }
}

bool InCitySewer(const FVector& World) { return City::InSewerBounds(CityLocal(World)); }
bool CitySewerWaterSwallows(const FVector& FeetWorld)
{
    const FVector L = CityLocal(FeetWorld);
    return City::InSewerBounds(L + FVector(0, 0, 60.f)) && L.Z < Lo - 100.f;
}
float CitySewerWalkZ() { return Lo; }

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
    SewerRoute.Reset(); SewerSounds.Reset();
    int32 Lights = 0;
    auto Lamp = [&](const FVector& Wall, const FVector& Out, float Bright = 1.f)
    {
        // a caged lamp on a bracket: its glass, the cage's bars, and its light (shadowed: walls stand between the lamps)
        const FVector G = Wall + Out * 22.f;
        Bar(Look, Wall, G + FVector(0, 0, 10.f), 4.f, Iron);
        Can(Look, G - FVector(0, 0, 14.f), 9.f, 26.f, 8, Glass);
        for (int32 I = 0; I < 4; ++I) { const float A = I * HALF_PI; Bar(Look, G + FVector(FMath::Cos(A) * 11.f, FMath::Sin(A) * 11.f, -16.f), G + FVector(FMath::Cos(A) * 11.f, FMath::Sin(A) * 11.f, 14.f), 2.f, Iron); }
        AddLamp(G + Out * 30.f, 90.f * Bright, 1100.f * FMath::Sqrt(Bright), true); ++Lights;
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
    // a grated catwalk across halfway, and the walks' clutter
    {
        const float X = 21300.f;
        Block(S, FVector(X - 60.f, AY - WaterHalf, Lo - 8.f), FVector(X + 60.f, AY + WaterHalf, Lo), Iron);
        for (float Y = AY - WaterHalf; Y <= AY + WaterHalf; Y += 20.f) Bar(Look, FVector(X - 60.f, Y, Lo + .5f), FVector(X + 60.f, Y, Lo + .5f), 2.f, Rust);
        for (const float Xs : {X - 58.f, X + 58.f})
        {
            Bar(S, FVector(Xs, AY - WaterHalf, Lo + 95.f), FVector(Xs, AY + WaterHalf, Lo + 95.f), 5.f, Rust);
            for (const float Y : {AY - WaterHalf, AY, AY + WaterHalf}) Bar(Look, FVector(Xs, Y, Lo), FVector(Xs, Y, Lo + 95.f), 4.f, Rust);
        }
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
        for (const float Y : {5562.f, 5678.f}) Bar(S, FVector(19300.f, Y, Lo + 95.f), FVector(19900.f, Y, Lo + 95.f), 5.f, Rust);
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
        for (const float Y : {Mid + 242.f, Mid + 358.f}) Bar(S, FVector(BX - WaterHalf, Y, Lo + 95.f), FVector(BX + WaterHalf, Y, Lo + 95.f), 5.f, Rust);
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
        for (const float X : {T.X0 + 62.f, T.X0 + 178.f}) Bar(S, FVector(X, CY - WaterHalf, Lo + 95.f), FVector(X, CY + WaterHalf, Lo + 95.f), 5.f, Rust);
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
        // the gate: a deep doorway in the west wall, iron bars and a plate, shut
        Block(S, FVector(H.X0 - 120.f, CY - 200.f, Lo + 330.f), FVector(H.X0, CY + 200.f, Lo + 470.f), OldBrick);
        for (const float Sd : {-1.f, 1.f}) Block(S, FVector(H.X0 - 120.f, CY + Sd * 200.f - (Sd > 0 ? 0.f : 30.f), Bed), FVector(H.X0, CY + Sd * 200.f + (Sd > 0 ? 30.f : 0.f), Lo + 470.f), OldBrick);
        Block(S, FVector(H.X0 - 120.f, CY - 200.f, Bed - 40.f), FVector(H.X0, CY + 200.f, Lo), Damp);
        for (float Y = CY - 190.f; Y < CY + 195.f; Y += 18.f) Bar(S, FVector(H.X0 - 60.f, Y, Lo), FVector(H.X0 - 60.f, Y, Lo + 330.f), 4.f, Iron);
        for (const float Z : {Lo + 40.f, Lo + 170.f, Lo + 300.f}) Bar(S, FVector(H.X0 - 60.f, CY - 200.f, Z), FVector(H.X0 - 60.f, CY + 200.f, Z), 7.f, Iron);
        Block(S, FVector(H.X0 - 130.f, CY - 200.f, Bed - 40.f), FVector(H.X0 - 100.f, CY + 200.f, Lo + 400.f), Murk);   // dark beyond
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
                          {14400.f, 9700.f, Lo}, {15000.f, 10600.f, Lo}};
    for (const FVector& P : At)
        if (AEnemyRat* R = AEnemyRat::PlaceAt(GetWorld(), CityWorld(P + FVector(0, 0, 40.f)), FMath::FRandRange(0.f, 360.f)))
        {
            R->GetCharacterMovement()->bCanWalkOffLedges = false;   // (they keep to the walks: never off into the water)
            SewerRats.Add(R);
        }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_RATS placed=%d of=%d"), SewerRats.Num(), static_cast<int32>(UE_ARRAY_COUNT(At)));
}
