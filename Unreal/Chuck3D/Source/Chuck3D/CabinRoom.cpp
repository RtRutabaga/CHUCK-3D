// Inside the cabin (Claude, 2026-12-13; docs/regions/CABIN.md), in the cabin's frame (CabinKit.h), after the user's photographs:
// the common room with its stove on terracotta, couch, futon, mustard chairs, macrame and goose; the kitchen with its sink under
// the window, its range and the cream breakfast counter. The bedroom and bathroom doors are shut for good.
#include "CabinSetting.h"
#include "CabinKit.h"
#include "CabinAwakening.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace CabinKit;
using namespace Cabin;

namespace CabinProps
{
    static const FColor Walnut = CK(KWood, .13f, .062f, .03f);
    static FQuat Turned(float Deg) { return FQuat(FVector::UpVector, FMath::DegreesToRadians(Deg)); }
    static FQuat Leaned(const FVector& Axis, float Deg) { return FQuat(Axis, FMath::DegreesToRadians(Deg)); }
    // A four-legged bench: a plank top on two splayed board ends.
    void Bench(FMapSurf& S, const FVector& C, float Yaw, float Ln, float Wd, float H, const FColor& Col)
    {
        const FQuat Q = Turned(Yaw); auto P = [&](float U, float V, float Z) { return C + Q.RotateVector(FVector(U, V, Z)); };
        Bar(S, P(-Ln * .5f, 0, H - 1.6f), P(Ln * .5f, 0, H - 1.6f), Wd, 3.2f, Col);
        for (const float Sd : {-1.f, 1.f})
        {
            for (const float T : {-1.f, 1.f}) Bar(S, P(Sd * (Ln * .5f - 5.f), T * Wd * .42f, 0.f), P(Sd * (Ln * .5f - 9.f), T * Wd * .2f, H - 3.f), 8.f, 2.4f, Col, Q.RotateVector(FVector(1, 0, 0)));
            Bar(S, P(Sd * (Ln * .5f - 8.f), -Wd * .42f, H - 9.f), P(Sd * (Ln * .5f - 8.f), Wd * .42f, H - 9.f), 2.4f, 10.f, Col);
        }
        for (const float T : {-1.f, 1.f}) Bar(S, P(-Ln * .5f + 4.f, T * (Wd * .5f - 2.f), H - 6.f), P(Ln * .5f - 4.f, T * (Wd * .5f - 2.f), H - 6.f), 2.f, 7.f, Col);
    }
    // A low wooden armchair with loose cushions, facing Yaw (0 toward +X).
    void Armchair(FMapSurf& S, FMapSurf& Look, const FVector& C, float Yaw, const FColor& Cloth)
    {
        const FQuat Q = Turned(Yaw); auto P = [&](float U, float V, float Z) { return C + Q.RotateVector(FVector(U, V, Z)); };
        for (const float Sd : {-1.f, 1.f})
        {
            Bar(S, P(30.f, Sd * 31.f, 0.f), P(28.f, Sd * 31.f, 52.f), 4.4f, 4.4f, Walnut, Q.RotateVector(FVector(1, 0, 0))); Bar(S, P(-34.f, Sd * 31.f, 0.f), P(-26.f, Sd * 31.f, 52.f), 4.4f, 4.4f, Walnut, Q.RotateVector(FVector(1, 0, 0)));
            Bar(S, P(-32.f, Sd * 31.f, 52.f), P(35.f, Sd * 31.f, 54.f), 7.f, 3.f, Walnut); Bar(Look, P(-30.f, Sd * 31.f, 27.f), P(30.f, Sd * 31.f, 31.f), 2.6f, 6.f, Walnut);
        }
        Bar(Look, P(29.f, -31.f, 30.f), P(29.f, 31.f, 30.f), 3.f, 6.f, Walnut); Bar(Look, P(-29.f, -31.f, 27.f), P(-29.f, 31.f, 27.f), 3.f, 6.f, Walnut);
        for (int32 I = -2; I <= 2; ++I) Bar(Look, P(-24.f, I * 11.f, 30.f), P(-43.f, I * 11.f, 82.f), 4.f, 1.6f, Walnut, Q.RotateVector(FVector(1, 0, 0)));
        Bar(Look, P(-43.f, -29.f, 82.f), P(-43.f, 29.f, 82.f), 2.6f, 6.f, Walnut);
        Puff(S, P(2.f, 0, 37.f), FVector(29.f, 28.f, 6.5f), Cloth, 6.f, Q * Leaned(FVector(0, 1, 0), -4.f)); Puff(S, P(-28.f, 0, 62.f), FVector(6.f, 27.f, 23.f), Cloth, 6.f, Q * Leaned(FVector(0, 1, 0), -19.f));
    }
}
using CabinProps::Bench;
using CabinProps::Armchair;

namespace
{
    const FColor Panel = CK(KPanel, .165f, .07f, .033f), Trim = CK(KWood, .17f, .075f, .032f), Orange = CK(KWood, .34f, .135f, .05f), Cabinet = CK(KWood, .16f, .072f, .036f), Walnut = CK(KWood, .13f, .062f, .03f), Oak = CK(KWood, .36f, .2f, .09f);
    const FColor Tile = CK(KTile, .42f, .215f, .14f), Hearth = CK(KTile, .21f, .075f, .048f), Iron = CK(KMetal, .014f, .014f, .015f), Chrome = CK(KMetal, .62f, .62f, .62f), Brass = CK(KMetal, .5f, .36f, .14f);
    const FColor White = CK(KPaint, .62f, .62f, .58f), BlackP = CK(KPaint, .012f, .012f, .013f), Cream = CK(KCounter, .62f, .55f, .36f), Globe = CK(KGlow, 1.f, .8f, .52f), Taupe = CK(KCloth, .27f, .21f, .16f), Mustard = CK(KCloth, .42f, .27f, .07f);
    const FQuat None = FQuat::Identity;
    FQuat Turned(float Deg) { return FQuat(FVector::UpVector, FMath::DegreesToRadians(Deg)); }
    FQuat Leaned(const FVector& Axis, float Deg) { return FQuat(Axis, FMath::DegreesToRadians(Deg)); }

    // A small framed picture on a wall: its middle, its way out, the size.
    void Frame(FMapSurf& S, const FVector& C, const FVector& Out, float Wd, float H, const FColor& Edge, const FColor& In)
    {
        const FVector Al = FVector::CrossProduct(FVector::UpVector, Out);
        for (const float Sd : {-1.f, 1.f}) { Bar(S, C + Al * (Sd * Wd * .5f) - FVector(0, 0, H * .5f) + Out, C + Al * (Sd * Wd * .5f) + FVector(0, 0, H * .5f) + Out, 1.4f, 1.8f, Edge, Out); Bar(S, C + FVector(0, 0, Sd * H * .5f) - Al * (Wd * .5f) + Out, C + FVector(0, 0, Sd * H * .5f) + Al * (Wd * .5f) + Out, 1.8f, 1.4f, Edge); }
        CabinKit::Face(S, C - Al * (Wd * .5f) - FVector(0, 0, H * .5f) + Out * .6f, C + Al * (Wd * .5f) - FVector(0, 0, H * .5f) + Out * .6f, C + Al * (Wd * .5f) + FVector(0, 0, H * .5f) + Out * .6f, C - Al * (Wd * .5f) + FVector(0, 0, H * .5f) + Out * .6f, Out, In, Al, FVector::UpVector);
    }
    void Bottle(FMapSurf& S, const FVector& At, float R, float H, const FColor& Col, bool bNeck = true)
    {
        if (bNeck) { const FVector2D P[] = {{0.f, H}, {R * .34f, H}, {R * .34f, H * .78f}, {R, H * .6f}, {R, 0.f}}; S.LatheSmooth(At, P, 14, Col, 3); }
        else { Rod(S, At, At + FVector(0, 0, H), R, R, Col, 14); Rod(S, At + FVector(0, 0, H), At + FVector(0, 0, H + 1.2f), R * .94f, R * .94f, CK(KPaint, .1f, .1f, .1f), 14); }
    }
    // A shut interior door in a wall face: casing, slab, knob. O its foot's middle, Al along the wall, Out its way out.
    void ShutDoor(FMapSurf& S, FMapSurf& Look, const FVector& O, const FVector& Al, const FVector& Out, float Wd, const FColor& Slab)
    {
        auto P = [&](float U, float V, float Z) { return O + Al * U + Out * V + FVector(0, 0, Z); };
        Bar(S, P(0, 1.f, 1.f), P(0, 1.f, 203.f), Wd, 2.f, Slab, Out);
        for (const float Sd : {-1.f, 1.f}) Bar(Look, P(Sd * (Wd * .5f + 3.f), 1.2f, 0.f), P(Sd * (Wd * .5f + 3.f), 1.2f, 209.f), 6.f, 3.2f, Trim, Out);
        Bar(Look, P(-Wd * .5f - 6.f, 1.2f, 206.f), P(Wd * .5f + 6.f, 1.2f, 206.f), 3.2f, 6.f, Trim);
        Rod(Look, P(Wd * .5f - 7.f, 2.f, 96.f), P(Wd * .5f - 7.f, 6.f, 96.f), 1.2f, 1.2f, Brass, 10); Puff(Look, P(Wd * .5f - 7.f, 8.f, 96.f), FVector(3.f, 3.f, 3.f), Brass, 2.2f, None, 14, 9);
    }
}

void ACabinSetting::BuildRoom(FMapSurf& S, FMapSurf& Look, FMapSurf& Clear, FMapSurf& Curtain)
{
    const FVector X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
    auto Low = [](float) { return PartTop; };
    // ---- the closed rooms: low walls under an open loft, the tiled stretch behind the stove, two shut doors
    WallFace(S, true, PartY, Thick, PartX, 0.f, Low, {}, -Y, Panel);
    WallFace(S, false, PartX, PartY, AlcY, 0.f, Low, {}, X, Panel);
    // the corner by the rear door (the user: "the corners of either wall are the doors"; their video shows it): a step in from the
    // kitchen, the bathroom's door ahead and the bedroom's to its right, pale ply slabs under the loft's joists
    const FColor Pale = CK(KWood, .4f, .26f, .13f);
    WallFace(S, true, AlcY, AlcX, PartX, 0.f, Low, {}, Y, Panel); WallFace(S, false, AlcX, AlcY, Rear - Thick, 0.f, Low, {}, X, Panel); WallFace(S, true, Rear - Thick, AlcX, PartX - 6.f, 0.f, Low, {}, -Y, Panel);
    CabinKit::Face(S, FVector(AlcX, AlcY, PartTop - .5f), FVector(PartX, AlcY, PartTop - .5f), FVector(PartX, Rear - Thick, PartTop - .5f), FVector(AlcX, Rear - Thick, PartTop - .5f), -Z, CK(KPly, .12f, .065f, .035f), X, Y);
    for (const float U : {236.f, 262.f, 290.f}) Box(Look, FVector(U - 2.f, AlcY, PartTop - 12.f), FVector(U + 2.f, Rear - Thick, PartTop - .5f), CK(KWood, .34f, .17f, .075f), 1);
    Box(Look, FVector(PartX - 2.f, AlcY - 1.6f, 0.f), FVector(PartX + 1.2f, AlcY + 1.2f, PartTop), Trim, 2);
    CabinKit::Face(S, FVector(Thick, PartY, PartTop), FVector(PartX, PartY, PartTop), FVector(PartX, End - Thick, PartTop), FVector(Thick, End - Thick, PartTop), Z, CK(KPly, .25f, .13f, .065f), X, Y);
    Box(Look, FVector(Thick, PartY - 1.6f, PartTop - 3.f), FVector(PartX + 1.6f, PartY + 4.f, PartTop + 1.6f), Trim, 0);
    Box(Look, FVector(PartX - 4.f, PartY, PartTop - 3.f), FVector(PartX + 1.6f, Rear - Thick, PartTop + 1.6f), Trim, 1);
    CabinKit::Face(S, FVector(148.f, PartY - 2.4f, 0), FVector(PartX + 2.f, PartY - 2.4f, 0), FVector(PartX + 2.f, PartY - 2.4f, PartTop), FVector(148.f, PartY - 2.4f, PartTop), -Y, Tile, X, Z);
    for (const float U : {148.f, PartX + 2.f}) CabinKit::Face(Look, FVector(U, PartY - 2.4f, 0), FVector(U, PartY + .2f, 0), FVector(U, PartY + .2f, PartTop), FVector(U, PartY - 2.4f, PartTop), U < 200.f ? -X : X, CK(KPaint, .3f, .28f, .25f), Y, Z);
    ShutDoor(S, Look, FVector(AlcX, 680.f, 0), Y, X, 66.f, Pale);                          // the bathroom's
    ShutDoor(S, Look, FVector(256.f, Rear - Thick, 0), X, -Y, 68.f, Pale);                 // the bedroom's
    // on the side wall: the bottle opener, the hook rail with two small pictures and the utensils
    Puff(Look, FVector(PartX + 2.f, 556.f, 161.f), FVector(2.f, 3.2f, 2.6f), Iron, 2.6f, None, 12, 8); Bar(Look, FVector(PartX + 1.4f, 578.f, 160.f), FVector(PartX + 1.4f, 618.f, 160.f), 1.8f, 2.6f, Iron); for (const float V : {577.f, 619.f}) Puff(Look, FVector(PartX + 1.6f, V, 160.f), FVector(1.4f, 2.6f, 1.8f), Iron, 2.f, None, 10, 7);
    for (const float V : {585.f, 611.f})   // two tiles with their painted peppers
    {
        for (const float T : {-2.5f, 2.5f}) Rod(Look, FVector(PartX + 1.8f, V + T, 159.f), FVector(PartX + 1.6f, V + T, 154.f), .3f, .3f, Iron, 5); Frame(Look, FVector(PartX + .6f, V, 148.f), X, 9.f, 10.f, Iron, CK(KPaint, .6f, .57f, .5f));
        Puff(Look, FVector(PartX + 1.5f, V - 1.2f, 147.f), FVector(.25f, 2.1f, 2.f), CK(KPaint, .45f, .07f, .03f), 2.f, None, 12, 8); Puff(Look, FVector(PartX + 1.5f, V + 1.8f, 145.6f), FVector(.25f, 1.8f, 1.f), CK(KPaint, .5f, .24f, .04f), 2.f, None, 12, 8); Puff(Look, FVector(PartX + 1.5f, V + .4f, 149.8f), FVector(.25f, .7f, 1.8f), CK(KPaint, .12f, .2f, .05f), 2.f, None, 10, 7);
    }
    for (const float V : {595.f, 601.5f})   // the iron spoon and fork between them
    {
        Rod(Look, FVector(PartX + 2.f, V, 158.f), FVector(PartX + 1.8f, V, 136.f), .5f, .4f, Iron, 6); Puff(Look, FVector(PartX + 1.8f, V, 132.5f), FVector(.7f, 2.f, 3.4f), Iron, 2.4f, None, 12, 8); if (V > 600.f) for (const float T : {-1.4f, 0.f, 1.4f}) Rod(Look, FVector(PartX + 1.8f, V + T, 131.f), FVector(PartX + 1.8f, V + T, 126.f), .35f, .25f, Iron, 5);
    }
    Frame(Look, FVector(130.f, PartY, 158.f), -Y, 9.f, 11.f, Walnut, CK(KPaint, .16f, .15f, .13f));
    // ---- the loft over them: round dark dowels under a rough pale rail, along the front over the tiles and back along the kitchen's side
    // (the user's photographs), what gets put up there and forgotten
    const FColor Dowel = CK(KPaint, .16f, .066f, .042f), Rail = CK(KWood, .46f, .33f, .19f); constexpr float Rz = 279.f;
    Bar(S, FVector(134.f, PartY + 5.f, Rz), FVector(PartX + 5.f, PartY + 5.f, Rz), 8.6f, 3.8f, Rail); Bar(S, FVector(PartX - 3.f, PartY - 5.f, Rz + 3.8f), FVector(PartX - 3.f, Rear - Thick, Rz + 3.8f), 8.6f, 3.8f, Rail);   // (the side one lies on the front one, its end out past it)
    for (int32 I = 0; I < 8; ++I) Rod(S, FVector(PartX - 2.f - I * 20.5f, PartY + 5.f, PartTop + 2.f), FVector(PartX - 2.f - I * 20.5f, PartY + 5.f, Rz - 1.8f), 1.9f, 1.9f, Dowel, 14); for (int32 I = 1; I < 10; ++I) Rod(S, FVector(PartX - 3.f, PartY + 5.f + I * 17.5f, PartTop + 2.f), FVector(PartX - 3.f, PartY + 5.f + I * 17.5f, Rz + 2.f), 1.9f, 1.9f, Dowel, 14);
    // two dowels together at the corner, string round their tops and an end of it hanging
    Rod(S, FVector(PartX + 1.9f, PartY + 5.6f, PartTop + 2.f), FVector(PartX + 1.9f, PartY + 5.6f, Rz - 1.8f), 1.9f, 1.9f, Dowel, 14);
    const FColor Cord = CK(KCloth, .5f, .46f, .38f); const FVector Tie(PartX, PartY + 5.3f, 0.f);
    for (int32 I = 0; I < 4; ++I) for (int32 K = 0; K < 16; ++K)
    {
        auto At = [&](int32 J) { const float A = J * PI / 8.f; return Tie + FVector(4.2f * FMath::Cos(A), 2.3f * FMath::Sin(A), Rz - 3.2f - I * .75f + .4f * FMath::Sin(A + I)); };
        Rod(Look, At(K), At(K + 1), .32f, .32f, Cord, 5);
    }
    for (int32 K = 0; K < 10; ++K) { auto At = [&](int32 J) { return Tie + FVector(-.6f + 1.1f * FMath::Sin(J * .55f), -2.7f - .4f * FMath::Sin(J * .8f), Rz - 4.f - J * 2.5f); }; Rod(Look, At(K), At(K + 1), .3f, .3f, Cord, 5); }
    const FColor Card = CK(KPaint, .34f, .22f, .12f);
    Box(S, FVector(228.f, 570.f, PartTop), FVector(276.f, 606.f, PartTop + 30.f), Card); Box(S, FVector(236.f, 576.f, PartTop + 30.f), FVector(270.f, 602.f, PartTop + 52.f), CK(KPaint, .28f, .18f, .1f)); Box(S, FVector(160.f, 566.f, PartTop), FVector(212.f, 596.f, PartTop + 17.f), CK(KCloth, .08f, .11f, .09f));
    Puff(S, FVector(192.f, 640.f, PartTop + 14.f), FVector(52.f, 15.f, 14.f), CK(KCloth, .2f, .07f, .06f), 2.6f, Turned(12.f)); Puff(S, FVector(150.f, 690.f, PartTop + 12.f), FVector(15.f, 50.f, 12.f), CK(KCloth, .1f, .13f, .08f), 2.6f); Box(S, FVector(246.f, 660.f, PartTop), FVector(286.f, 712.f, PartTop + 26.f), Card);

    // ---- the stove on its hearth
    CabinKit::Face(S, FVector(148.f, 418.f, 2.f), FVector(PartX + 2.f, 418.f, 2.f), FVector(PartX + 2.f, PartY, 2.f), FVector(148.f, PartY, 2.f), Z, Hearth, X, Y);
    for (const FVector4f& B : {FVector4f(148, 418, PartX + 2, 418), FVector4f(148, 418, 148, PartY), FVector4f(PartX + 2, 418, PartX + 2, PartY)}) Bar(S, FVector(B.X, B.Y, .6f), FVector(B.Z, B.W, .6f), 2.f, 3.f, CK(KPaint, .25f, .13f, .08f));
    {
        constexpr float Cx = 222.f, Y0 = 472.f, Y1 = 520.f, Hw = 31.f, Z0 = 25.f, Z1 = 76.f; const float H0 = 2.f;
        const FHole Mouth[] = {{Cx - 21.f, Cx + 21.f, 36.f, 64.f}};
        WallFace(S, true, Y0, Cx - Hw, Cx + Hw, Z0, [](float) { return 76.f; }, Mouth, -Y, Iron); WallFace(S, true, Y1, Cx - Hw, Cx + Hw, Z0, [](float) { return 76.f; }, {}, Y, Iron);
        for (const float Sd : {-1.f, 1.f}) WallFace(S, false, Cx + Sd * Hw, Y0, Y1, Z0, [](float) { return 76.f; }, {}, X * Sd, Iron);
        CabinKit::Face(S, FVector(Cx - Hw, Y0, Z0), FVector(Cx + Hw, Y0, Z0), FVector(Cx + Hw, Y1, Z0), FVector(Cx - Hw, Y1, Z0), -Z, Iron, X, Y);
        // the firebox: brick behind the glass, a bed of embers, two burning splits
        const FColor Brick = CK(KPaint, .1f, .055f, .035f); Reveal(Look, true, Y0, Y1 - 6.f, Mouth[0], Brick); CabinKit::Face(Look, FVector(Cx - 21.f, Y1 - 6.f, 36.f), FVector(Cx + 21.f, Y1 - 6.f, 36.f), FVector(Cx + 21.f, Y1 - 6.f, 64.f), FVector(Cx - 21.f, Y1 - 6.f, 64.f), -Y, Brick, X, Z);
        Puff(Look, FVector(Cx, 496.f, 36.5f), FVector(19.f, 14.f, 2.6f), CK(KGlow, .5f, .09f, .012f), 2.6f, None, 24, 10); Rod(Look, FVector(Cx - 16.f, 500.f, 41.f), FVector(Cx + 14.f, 491.f, 42.f), 3.4f, 3.f, CK(KWood, .05f, .03f, .02f), 9); Rod(Look, FVector(Cx - 12.f, 488.f, 40.f), FVector(Cx + 17.f, 500.f, 46.f), 3.f, 2.6f, CK(KWood, .06f, .035f, .02f), 9);
        // the door: a heavy frame, its top an arch, the glass, the coil handle, the ash ledge
        for (const float Sd : {-1.f, 1.f}) Bar(S, FVector(Cx + Sd * 24.f, Y0 - 2.f, 31.f), FVector(Cx + Sd * 24.f, Y0 - 2.f, 66.f), 7.f, 4.f, Iron, Y); Bar(S, FVector(Cx - 27.f, Y0 - 2.f, 33.f), FVector(Cx + 27.f, Y0 - 2.f, 33.f), 4.f, 7.f, Iron);
        for (int32 I = 0; I < 10; ++I) { auto A = [&](int32 K) { const float U = K / 10.f * 2.f - 1.f; return FVector(Cx + U * 27.f, Y0 - 2.f, 66.5f + 3.6f * (1.f - U * U)); }; Bar(Look, A(I), A(I + 1), 4.2f, 7.f, Iron); }
        CabinKit::Face(Clear, FVector(Cx - 21.f, Y0 - 1.f, 36.f), FVector(Cx + 21.f, Y0 - 1.f, 36.f), FVector(Cx + 21.f, Y0 - 1.f, 64.f), FVector(Cx - 21.f, Y0 - 1.f, 64.f), -Y, FColor(30, 14, 6, 46), X, Z);
        for (int32 I = 0; I < 12; ++I) Rod(Look, FVector(Cx - 25.5f + 1.3f * FMath::Cos(I * 1.3f), Y0 - 7.f + 1.3f * FMath::Sin(I * 1.3f), 42.f + I), FVector(Cx - 25.5f + 1.3f * FMath::Cos(I * 1.3f + 1.3f), Y0 - 7.f + 1.3f * FMath::Sin(I * 1.3f + 1.3f), 43.f + I), .5f, .5f, Chrome, 5); Rod(Look, FVector(Cx - 25.5f, Y0 - 3.f, 55.f), FVector(Cx - 25.5f, Y0 - 7.f, 55.f), 1.f, 1.f, Iron, 8);
        Box(S, FVector(Cx - 27.f, Y0 - 13.f, 26.5f), FVector(Cx + 27.f, Y0, 28.2f), Iron, 0); Box(S, FVector(Cx - Hw - 3.f, Y0 - 3.f, Z1), FVector(Cx + Hw + 3.f, Y1 + 3.f, Z1 + 2.f), Iron, 0); Box(Look, FVector(Cx - 9.f, Y0 - 1.2f, 26.f), FVector(Cx + 9.f, Y0, 31.f), Brass);
        for (const float Sx : {-1.f, 1.f}) for (const float Sy : {0.f, 1.f})   // cabriole legs
        {
            const float Yl = Sy > 0 ? Y1 - 4.f : Y0 + 4.f, Ou = Sy > 0 ? 1.f : -1.f; const FVector A[] = {FVector(Cx + Sx * 27.f, Yl, 28.f), FVector(Cx + Sx * 31.f, Yl + Ou * 3.f, 19.f), FVector(Cx + Sx * 29.5f, Yl + Ou * 2.f, 9.f), FVector(Cx + Sx * 33.f, Yl + Ou * 4.5f, H0)};
            const float R[] = {5.f, 4.2f, 2.8f, 3.4f}; for (int32 I = 0; I < 3; ++I) Rod(S, A[I], A[I + 1], R[I], R[I + 1], Iron, 8);
        }
        // the flue, up through the roof; the two little heat-driven fans
        Rod(S, FVector(Cx + 4.f, 506.f, Z1 + 1.f), FVector(Cx + 4.f, 506.f, RoofZ(Cx + 4.f) + 2.f), 8.f, 8.f, Iron, 20, false); Rod(S, FVector(Cx + 4.f, 506.f, RoofZ(Cx + 4.f)), FVector(Cx + 4.f, 506.f, RoofZ(Cx + 4.f) + 78.f), 8.6f, 8.6f, Iron, 18); Rod(Look, FVector(Cx + 4.f, 506.f, RoofZ(Cx + 4.f) + 84.f), FVector(Cx + 4.f, 506.f, RoofZ(Cx + 4.f) + 93.f), 15.f, 2.f, Iron, 18); Rod(Look, FVector(Cx + 4.f, 506.f, Z1 + 2.f), FVector(Cx + 4.f, 506.f, Z1 + 5.f), 9.4f, 9.4f, Iron, 20);
        for (int32 F = 0; F < 2; ++F)
        {
            const FVector B(Cx + (F ? 25.f : -15.f), 488.f, Z1 + 2.f); Box(Look, B + FVector(-4.f, -3.f, 0), B + FVector(4.f, 3.f, 2.f), Iron); Bar(Look, B, B + FVector(0, 0, 15.f), 3.f, 2.f, Iron, Y); const FVector Hub = B + FVector(0, -3.f, 16.f);
            Rod(Look, Hub, Hub + FVector(0, 4.f, 0), 1.6f, 1.6f, Iron, 8); for (int32 K = 0; K < 5; ++K) { const float A = K * UE_TWO_PI / 5.f + F; const FVector D(FMath::Cos(A), 0, FMath::Sin(A)); Puff(Look, Hub + D * 6.2f, FVector(4.6f, .35f, 2.2f), Iron, 2.4f, Leaned(Y, -FMath::RadiansToDegrees(A)) * Leaned(X, 24.f), 12, 7); }
        }
        // the poker laid on the hearth, the tools leaning on the tile, a carton of kindling
        Rod(Look, FVector(176.f, 432.f, 3.2f), FVector(196.f, 462.f, 3.2f), .7f, .7f, Iron, 6); Puff(Look, FVector(174.5f, 430.f, 3.6f), FVector(3.f, 1.5f, 1.5f), Iron, 2.2f, Turned(56.f), 12, 8); for (int32 I = 0; I < 3; ++I) { Rod(Look, FVector(284.f + I * 5.f, 532.f, 2.f), FVector(285.f + I * 4.4f, 541.f, 66.f), .6f, .6f, Iron, 6); Puff(Look, FVector(285.f + I * 4.4f, 541.f, 68.f), FVector(1.3f, 1.3f, 3.f), Iron, 2.2f, None, 10, 8); }
        Box(S, FVector(152.f, 508.f, 2.f), FVector(178.f, 540.f, 30.f), Card); FRandomStream R(4); for (int32 I = 0; I < 9; ++I) Rod(Look, FVector(R.FRandRange(157.f, 173.f), R.FRandRange(513.f, 535.f), 8.f), FVector(R.FRandRange(148.f, 182.f), R.FRandRange(505.f, 540.f), R.FRandRange(38.f, 52.f)), R.FRandRange(.8f, 1.8f), R.FRandRange(.5f, 1.f), CK(KWood, .3f, .19f, .1f), 6);
        for (int32 I = 0; I < 4; ++I) Place(*FString::Printf(TEXT("SM_CabinSplit%d"), I % 3), FVector(158.f + I * 3.f, 426.f + I * 17.f, 3.f + (I == 3 ? 12.f : 0.f)), I * 23.f + 8.f, .9f, true);
    }

    // ---- the long couch under the left window, the corner table, the two mustard chairs on the far wall
    {
        const float A = 72.f, B = 246.f, C = (A + B) * .5f, Hf = (B - A) * .5f, Yb = 262.f;
        Box(S, FVector(A + 4.f, Yb, 6.f), FVector(B - 4.f, Yb + 84.f, 26.f), Taupe); for (const float Sd : {-1.f, 1.f}) Puff(S, FVector(C + Sd * (Hf - 9.f), Yb + 44.f, 33.f), FVector(10.f, 44.f, 27.f), Taupe, 6.f);
        Puff(S, FVector(C, Yb + 11.f, 50.f), FVector(Hf - 8.f, 12.f, 34.f), Taupe, 6.f, Leaned(X, 7.f)); for (int32 I = 0; I < 2; ++I) { const float U = C + (I ? 1.f : -1.f) * (Hf - 18.f) * .5f; Puff(S, FVector(U, Yb + 54.f, 34.f), FVector((Hf - 18.f) * .5f, 32.f, 9.5f), Taupe, 7.f); Puff(S, FVector(U, Yb + 25.f, 59.f), FVector((Hf - 18.f) * .5f, 10.f, 21.f), Taupe, 6.f, Leaned(X, 11.f)); }
        Puff(Look, FVector(A + 34.f, Yb + 44.f, 56.f), FVector(19.f, 6.f, 17.f), CK(KCloth, .05f, .12f, .2f), 3.2f, Turned(24.f) * Leaned(X, 32.f)); for (const float U : {A + 12.f, B - 12.f}) for (const float V : {Yb + 8.f, Yb + 76.f}) Box(Look, FVector(U - 3.f, V - 3.f, 0.f), FVector(U + 3.f, V + 3.f, 7.f), Walnut);
        // the corner table and its clutter
        Box(S, FVector(13.f, 260.f, 56.f), FVector(67.f, 322.f, 59.f), Walnut, 1); for (const float U : {16.f, 64.f}) for (const float V : {263.f, 319.f}) Box(S, FVector(U - 2.f, V - 2.f, 0.f), FVector(U + 2.f, V + 2.f, 56.f), Walnut, 2); Box(S, FVector(15.f, 262.f, 22.f), FVector(65.f, 320.f, 24.f), Walnut, 1);
        for (int32 I = 0; I < 7; ++I) Box(Look, FVector(18.f + (I % 3), 264.f + (I % 2), 24.f + I * 2.6f), FVector(44.f + (I % 2) * 2.f, 300.f - (I % 3), 26.5f + I * 2.6f), CK(KPaint, .1f + .06f * (I % 4), .08f + .05f * (I % 3), .07f + .08f * ((I + 1) % 3)));
        Box(Look, FVector(48.f, 296.f, 59.f), FVector(60.f, 318.f, 67.f), CK(KPaint, .5f, .46f, .42f)); Puff(Look, FVector(54.f, 307.f, 69.f), FVector(3.f, 5.f, 4.f), CK(KCloth, .7f, .7f, .68f), 2.2f, None, 12, 8);   // tissues
        Box(Look, FVector(40.f, 262.f, 59.f), FVector(49.f, 293.f, 60.6f), Oak, 1); for (int32 I = 0; I < 18; ++I) for (const float U : {42.f, 44.f, 47.f}) Rod(Look, FVector(U, 265.f + I * 1.5f, 60.5f), FVector(U, 265.f + I * 1.5f, 60.75f), .3f, .3f, BlackP, 5);   // the cribbage board
        Rod(Look, FVector(56.f, 268.f, 59.f), FVector(56.f, 268.f, 67.f), 3.4f, 3.7f, CK(KPaint, .42f, .04f, .03f), 14); Bottle(Look, FVector(62.f, 282.f, 59.f), 3.f, 17.f, CK(KPaint, .03f, .07f, .16f)); Puff(Look, FVector(23.f, 305.f, 62.f), FVector(4.f, 4.f, 3.f), CK(KPaint, .5f, .3f, .1f), 2.f, None, 14, 8);
        // the lava lamp on the little blue stool against the wall left of the fire (the user): its base and cap; the glass is its own mesh
        Bench(S, FVector(106.f, 529.f, 0), 0.f, 50.f, 26.f, 44.f, CK(KWood, .05f, .22f, .22f));
        const FVector Lv(106.f, 529.f, 44.f - 59.f);   // (the heights below are from a 59 cm table)
        Rod(Look, Lv + Z * 59.f, Lv + Z * 66.f, 5.f, 3.6f, Iron, 20); Rod(Look, Lv + Z * 66.f, Lv + Z * 70.f, 3.6f, 5.4f, Iron, 20); Rod(Look, Lv + Z * 93.f, Lv + Z * 103.f, 3.5f, 2.6f, Iron, 20);
        {
            FMapSurf G; const FVector2D Pf[] = {{3.5f, 93.f}, {4.6f, 86.f}, {5.6f, 79.f}, {6.2f, 74.f}, {5.5f, 70.f}}; const int32 N = UE_ARRAY_COUNT(Pf), Sg = 24;
            for (int32 I = 0; I < N; ++I) for (int32 J = 0; J <= Sg; ++J) { const float An = UE_TWO_PI * J / Sg; const FVector D(FMath::Cos(An), FMath::Sin(An), 0); G.Vert(Lv + Z * Pf[I].Y + D * Pf[I].X, D, FVector2D(float(J) / Sg, (Pf[I].Y - 70.f) / 23.f), FColor::White); }
            for (int32 I = 0; I + 1 < N; ++I) for (int32 J = 0; J < Sg; ++J) { const int32 P = I * (Sg + 1) + J; G.TriFacing(P, P + 1, P + Sg + 2, G.N[P]); G.TriFacing(P, P + Sg + 2, P + Sg + 1, G.N[P]); }
            Turn(G); Emit(TEXT("CabinLava"), G, TEXT("M_CabinLava"), false, false);
        }
        CabinProjectors(Look);   // (2026-12-15, the user's two star projectors: the activation's light show)
        Armchair(S, Look, FVector(56.f, 372.f, 0), 8.f, Mustard); Armchair(S, Look, FVector(56.f, 455.f, 0), -5.f, Mustard);
    }
    // ---- on the far wall: the woven hanging, the wood sign, a photo, the brown swing-arm lamp; the oars in the corner
    {
        CabinProps::Tapestry(Look, FVector(Thick, 320.f, 197.f)); CabinProps::Owl(Look, FVector(371.f, Front + Thick, 188.f), -X, Y);   // (the owl by the front door, as in their video and the 2D map)
        Box(Look, FVector(Thick, 362.f, 172.f), FVector(Thick + 1.6f, 384.f, 180.f), CK(KWood, .22f, .19f, .15f), 1); Frame(Look, FVector(Thick + .2f, 424.f, 168.f), X, 11.f, 9.f, Walnut, CK(KPaint, .2f, .19f, .17f));
        const FColor Brown = CK(KPaint, .06f, .028f, .015f); const FVector Arm[] = {FVector(Thick + 2.f, 482.f, 140.f), FVector(Thick + 2.f, 482.f, 196.f), FVector(Thick + 14.f, 474.f, 202.f), FVector(Thick + 26.f, 464.f, 198.f), FVector(Thick + 28.f, 462.f, 188.f)}; Pipe(Look, Arm, .9f, Brass, 8);
        const FVector2D Sh[] = {{2.f, 189.f}, {5.f, 187.f}, {9.f, 181.f}, {15.f, 177.f}, {16.f, 175.f}}; Look.LatheSmooth(FVector(Thick + 28.f, 462.f, 0), Sh, 24, Brown, 3); Puff(Look, FVector(Thick + 28.f, 462.f, 177.f), FVector(4.f, 4.f, 4.6f), Globe, 2.f, None, 14, 9);
        for (int32 I = 0; I < 3; ++I) { const FVector A(26.f + I * 8.f, 534.f - I * 2.f, 1.f), B(15.f + I * 7.f, 541.f, 196.f - I * 14.f); Rod(S, A, B, 2.f, 1.8f, CK(KWood, .36f, .24f, .13f), 8); Puff(Look, FMath::Lerp(A, B, .14), FVector(1.2f, 7.f, 24.f), CK(KWood, .34f, .22f, .12f), 4.f, None, 14, 10); Rod(Look, FMath::Lerp(A, B, .62), FMath::Lerp(A, B, .66), 2.6f, 2.6f, Iron, 8); }
    }
    // ---- the other side of the door: the futon under its quilt, the television on its corner shelf, the lamp, the pale bench
    {
        const float A = 378.f, B = 574.f, C = (A + B) * .5f, Hf = (B - A) * .5f, Yb = 264.f; const FColor Quilt = CK(KQuilt, 1.f, 1.f, 1.f), Pine = CK(KWood, .4f, .24f, .11f);
        for (const float U : {A + 4.f, B - 4.f}) { for (const float V : {Yb + 4.f, Yb + 82.f}) Box(S, FVector(U - 3.f, V - 3.f, 0), FVector(U + 3.f, V + 3.f, 30.f), Pine, 2); Bar(S, FVector(U, Yb, 24.f), FVector(U, Yb + 90.f, 24.f), 4.f, 9.f, Pine); } for (int32 I = 0; I < 6; ++I) Bar(Look, FVector(A, Yb + 10.f + I * 14.f, 28.f), FVector(B, Yb + 10.f + I * 14.f, 28.f), 7.f, 2.f, Pine);
        Puff(S, FVector(C, Yb + 55.f, 38.f), FVector(Hf, 40.f, 10.f), Quilt, 6.f, Leaned(X, -3.f), 40, 16); Puff(S, FVector(C, Yb + 17.f, 64.f), FVector(Hf, 10.f, 33.f), Quilt, 6.f, Leaned(X, 16.f), 40, 18);
        Cloth(Look, FVector(A - 1.f, Yb + 95.f, 37.f), FVector(B + 1.f, Yb + 95.f, 37.f), 26.f, 1.5f, 30.f, Quilt, 1.5f, 2.f); Cloth(Look, FVector(B + 1.f, Yb + 95.f, 37.f), FVector(A - 1.f, Yb + 95.f, 37.f), 26.f, 1.5f, 30.f, Quilt, 1.5f, 2.f);   // (both its sides)
        Box(S, FVector(556.f, 256.f, 148.f), FVector(598.f, 300.f, 151.f), Trim, 0); Box(Look, FVector(566.f, 256.f, 120.f), FVector(598.f, 292.f, 122.f), Trim, 0); Bar(Look, FVector(560.f, 262.f, 148.f), FVector(592.f, 262.f, 106.f), 4.f, 4.f, Trim); Bar(Look, FVector(592.f, 296.f, 148.f), FVector(592.f, 264.f, 106.f), 4.f, 4.f, Trim); Box(Look, FVector(570.f, 258.f, 122.f), FVector(596.f, 288.f, 130.f), BlackP);
        const FQuat Tv = Turned(135.f); Puff(S, FVector(580.f, 275.f, 168.f), FVector(16.f, 20.f, 17.f), CK(KPaint, .02f, .02f, .022f), 9.f, Tv, 32, 20); Puff(Look, FVector(580.f, 275.f, 169.f) + Tv.RotateVector(FVector(14.6f, 0, 0)), FVector(2.f, 15.f, 12.f), CK(KCounter, .022f, .026f, .026f), 6.f, Tv, 24, 14);
        Rod(S, FVector(584.f, 380.f, 0), FVector(584.f, 380.f, 2.4f), 13.f, 12.f, Walnut, 20); Rod(S, FVector(584.f, 380.f, 2.f), FVector(584.f, 380.f, 138.f), 1.6f, 1.2f, Walnut, 10); for (const float Zz : {26.f, 62.f, 100.f}) Puff(Look, FVector(584.f, 380.f, Zz), FVector(2.8f, 2.8f, 4.f), Walnut, 2.f, None, 14, 8); for (int32 I = 0; I < 3; ++I) { const float An = I * 2.094f; Rod(Look, FVector(584.f, 380.f, 138.f), FVector(584.f + 6.f * FMath::Cos(An), 380.f + 6.f * FMath::Sin(An), 143.f), .5f, .5f, Brass, 6); Puff(Look, FVector(584.f + 6.f * FMath::Cos(An), 380.f + 6.f * FMath::Sin(An), 147.f), FVector(1.8f, 1.8f, 3.2f), Globe, 2.f, None, 10, 8); }
        { const FVector2D Sh[] = {{7.f, 170.f}, {12.f, 163.f}, {18.f, 151.f}, {22.f, 138.f}}; Curtain.LatheSmooth(FVector(584.f, 380.f, 0), Sh, 24, FColor(150, 134, 98, 160), 3); }   // the cone shade
        Bench(S, FVector(566.f, 418.f, 0), 90.f, 52.f, 24.f, 42.f, CK(KWood, .36f, .42f, .3f)); Frame(Look, FVector(W - Thick, 402.f, 168.f), -X, 14.f, 10.f, Walnut, CK(KPaint, .22f, .22f, .2f)); Puff(Look, FVector(W - Thick - 1.f, 512.f, 182.f), FVector(1.f, 3.4f, 3.4f), CK(KPaint, .12f, .2f, .1f), 2.f, None, 12, 8);
    }
    // the curtains: nubby cream over the two front windows, lit through by the room
    for (const FVector2D& U : {FVector2D(50.f, 200.f), FVector2D(399.f, 541.f)})
    {
        const float M = (U.X + U.Y) * .5f; const FColor Nub(176, 160, 128, 170); for (const float Sd : {0.f, 1.f}) Cloth(Curtain, FVector(Sd ? M : U.X, 261.f, 208.f), FVector(Sd ? U.Y : M + 2.f, 261.f, 208.f), 132.f, 1.9f, 9.f, Nub, 1.4f, Sd * 4.f + static_cast<float>(U.X)); Rod(Look, FVector(U.X - 4.f, 261.f, 208.5f), FVector(U.Y + 4.f, 261.f, 208.5f), .7f, .7f, Brass, 8);
    }
    // the globe lamps on their cords
    FMapSurf Globes;   // (no shadow: the lamp burns inside them)
    for (const FVector& G : {FVector(SlotL, 368.f, 186.f), FVector(SlotX, 368.f, 186.f), FVector(SlotX, 505.f, 186.f), FVector(SlotX, 611.f, 186.f)}) { Puff(Globes, G, FVector(13.f, 13.f, 13.f), Globe, 2.f, None, 28, 18); Rod(Globes, G + FVector(0, 0, 12.5f), G + FVector(0, 0, 16.f), 4.f, 3.f, Brass, 14); Rod(Look, G + FVector(0, 0, 15.f), FVector(G.X, G.Y, RoofZ(static_cast<float>(G.X))), .35f, .35f, CK(KPaint, .42f, .38f, .3f), 5); Puff(Look, FVector(G.X, G.Y, RoofZ(static_cast<float>(G.X)) - 1.5f), FVector(5.5f, 5.5f, 3.f), Brass, 2.4f, None, 18, 10); }
    Turn(Globes); Emit(TEXT("CabinGlobes"), Globes, TEXT("M_CabinSurface"), false, false);
    BuildKitchen(S, Look, Clear, Curtain);
    // the goose: on the +X wall between the counter and the picture, looking down the room at him
    Place(TEXT("SM_CabinGoose"), FVector(W - Thick, 432.f, 166.f), -90.f, 1.35f, false); GooseLid = Place(TEXT("SM_CabinGooseLid"), FVector(W - Thick, 432.f, 166.f), -90.f, 1.35f, false);
    if (GooseLid) GooseLid->SetVisibility(false);
}

void ACabinSetting::BuildKitchen(FMapSurf& S, FMapSurf& Look, FMapSurf& Clear, FMapSurf& Curtain)
{
    const FVector X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1); constexpr float Wx = W - Thick, Wy = Rear - Thick, Top = 91.f;
    const FColor Worktop = CK(KCounter, .38f, .3f, .2f);
    auto Front4 = [&](const FVector& A, const FVector& B, float Z0, float Z1, const FVector& Out, bool bKnobLeft)   // a cabinet door or drawer front, its knob
    {
        Bar(Look, FMath::Lerp(A, B, .03) + Out + Z * ((Z0 + Z1) * .5f), FMath::Lerp(A, B, .97) + Out + Z * ((Z0 + Z1) * .5f), 2.f, Z1 - Z0 - 1.6f, Cabinet); const FVector K = FMath::Lerp(A, B, Z1 - Z0 < 22.f ? .5 : bKnobLeft ? .12 : .88) + Out * 3.6f + Z * (Z1 - Z0 < 22.f ? (Z0 + Z1) * .5f : Z0 > 120.f ? Z0 + 8.f : Z1 - 8.f); Puff(Look, K, FVector(1.5f, 1.5f, 1.5f), Brass, 2.f, None, 10, 7);
    };
    // ---- the run under the window: the dishwasher at its end, the double sink, the angled corner, then round to the range
    constexpr float Fy = Wy - 60.f, Fx = Wx - 60.f, Sx = 408.f, Cy = 574.f;   // the fronts; the run's start; where the range begins
    Box(S, FVector(Sx, Fy + 6.f, 0), FVector(Fx - 24.f, Wy, 10.f), BlackP); Box(S, FVector(Sx, Fy, 10.f), FVector(Fx - 24.f, Wy, Top - 20.f), Cabinet, 2); Box(S, FVector(Sx, Fy, Top - 21.f), FVector(445.f, Wy, Top - 4.f), Cabinet, 2); Box(S, FVector(445.f, Fy, Top - 21.f), FVector(Fx - 24.f, Fy + 5.f, Top - 4.f), Cabinet, 2);   // (room left for the bowls)
    Box(S, FVector(Fx, Cy, 10.f), FVector(Wx, Fy - 24.f, Top - 4.f), Cabinet, 2); Box(S, FVector(Fx + 6.f, Cy, 0), FVector(Wx, Fy - 24.f, 10.f), BlackP);
    const FVector Da(Fx - 24.f, Fy, 0), Db(Fx, Fy - 24.f, 0), Dn = FVector(-1, -1, 0).GetSafeNormal(); CabinKit::Face(S, Da + Z * 10.f, Db + Z * 10.f, Db + Z * (Top - 4.f), Da + Z * (Top - 4.f), Dn, Cabinet, (Db - Da).GetSafeNormal(), Z);
    Box(Look, FVector(Sx - .8f, Fy - 2.f, 10.f), FVector(Sx + 59.f, Fy, Top - 4.f), BlackP); Bar(Look, FVector(Sx + 10.f, Fy - 5.f, Top - 13.f), FVector(Sx + 50.f, Fy - 5.f, Top - 13.f), 1.6f, 1.6f, Chrome); Box(S, FVector(Sx - 1.4f, Fy, 0), FVector(Sx, Wy, Top - 4.f), BlackP);
    Front4(FVector(Sx + 60.f, Fy, 0), FVector(Fx - 24.f, Fy, 0), 70.f, Top - 4.f, -Y, true); Front4(FVector(Sx + 60.f, Fy, 0), FVector(Fx - 24.f, Fy, 0), 12.f, 69.f, -Y, true); Front4(Da, Db, 70.f, Top - 4.f, Dn, true); Front4(Da, Db, 12.f, 69.f, Dn, true);
    { const float M = (Cy + Fy - 24.f) * .5f; Front4(FVector(Fx, Fy - 24.f, 0), FVector(Fx, M, 0), 70.f, Top - 4.f, -X, false); Front4(FVector(Fx, M, 0), FVector(Fx, Cy, 0), 70.f, Top - 4.f, -X, false); Front4(FVector(Fx, Fy - 24.f, 0), FVector(Fx, M, 0), 12.f, 69.f, -X, false); Front4(FVector(Fx, M, 0), FVector(Fx, Cy, 0), 12.f, 69.f, -X, true); }
    // the worktop, its hole for the sink, the corner's cut
    constexpr float S0 = 446.f, S1 = 546.f, Sa = Fy + 8.f, Sb = Wy - 12.f; auto Slab = [&](float Xa, float Ya, float Xb, float Yb) { Box(S, FVector(Xa, Ya, Top - 4.f), FVector(Xb, Yb, Top), Worktop, 0); };
    Slab(Sx - 2.f, Fy - 3.f, S0, Wy); Slab(S0, Fy - 3.f, S1, Sa); Slab(S0, Sb, S1, Wy); Slab(S1, Fy - 3.f, Wx, Wy); Slab(Fx - 3.f, Cy, Wx, Fy - 3.f);
    CabinKit::Face(S, FVector(Fx - 29.f, Fy - 3.f, Top), FVector(Fx - 3.f, Fy - 29.f, Top), FVector(Fx - 3.f, Fy - 3.f, Top), FVector(Fx - 3.f, Fy - 3.f, Top), Z, Worktop, X, Y); CabinKit::Face(S, FVector(Fx - 29.f, Fy - 3.f, Top - 4.f), FVector(Fx - 3.f, Fy - 29.f, Top - 4.f), FVector(Fx - 3.f, Fy - 29.f, Top), FVector(Fx - 29.f, Fy - 3.f, Top), Dn, Worktop, X, Z);
    Box(Look, FVector(Sx, Wy - 1.6f, Top), FVector(Wx, Wy, Top + 9.f), Worktop, 0); Box(Look, FVector(Wx - 1.6f, Cy, Top), FVector(Wx, Wy, Top + 9.f), Worktop, 1);
    for (int32 I = 0; I < 2; ++I)   // the two white bowls
    {
        const float A = S0 + I * 50.f, B = A + 50.f; const FVector L[] = {FVector(A, Sa, Top + .8f), FVector(B, Sa, Top + .8f), FVector(B, Sb, Top + .8f), FVector(A, Sb, Top + .8f)}; const FVector M((A + B) * .5f, (Sa + Sb) * .5f, 0); FVector R[4], D[4];
        for (int32 K = 0; K < 4; ++K) { const FVector O = L[K] - FVector(M.X, M.Y, L[K].Z); R[K] = FVector(M.X, M.Y, Top + .8f) + FVector(O.X * .86f, O.Y * .82f, 0); D[K] = FVector(M.X, M.Y, Top - 17.f) + FVector(O.X * .78f, O.Y * .72f, 0); }
        for (int32 K = 0; K < 4; ++K) { const int32 N = (K + 1) % 4; CabinKit::Face(S, L[K], L[N], R[N], R[K], Z, White, X, Y); CabinKit::Face(S, R[K], R[N], D[N], D[K], (M - (R[K] + R[N]) * .5f) * FVector(1, 1, 0), White, X, Z); } CabinKit::Face(S, D[0], D[1], D[2], D[3], Z, White, X, Y); Rod(Look, FVector(M.X, M.Y, Top - 17.f), FVector(M.X, M.Y, Top - 16.5f), 4.f, 4.f, Chrome, 14);
    }
    { const FVector Sp[] = {FVector(496.f, Sb + 5.f, Top), FVector(496.f, Sb + 5.f, Top + 9.f), FVector(496.f, Sb - 4.f, Top + 15.f), FVector(496.f, Sb - 18.f, Top + 15.f), FVector(496.f, Sb - 21.f, Top + 11.f)}; Pipe(Look, Sp, 1.4f, Chrome, 10); Box(Look, FVector(484.f, Sb + 1.f, Top), FVector(508.f, Sb + 9.f, Top + 2.f), Chrome, 0); Bar(Look, FVector(496.f, Sb + 5.f, Top + 11.f), FVector(507.f, Sb + 7.f, Top + 16.f), 2.f, 1.4f, Chrome); }
    Bottle(Look, FVector(432.f, Wy - 16.f, Top), 3.2f, 19.f, CK(KPaint, .02f, .05f, .2f)); Bottle(Look, FVector(441.f, Wy - 12.f, Top), 2.8f, 15.f, CK(KPaint, .5f, .3f, .08f));
    { const FColor G = CK(KPaint, .15f, .17f, .04f); const float A = 550.f, B = 586.f, C0 = Wy - 34.f, C1 = Wy - 8.f; for (const float V : {C0, C1}) for (int32 I = 0; I <= 9; ++I) Bar(Look, FVector(FMath::Lerp(A, B, I / 9.f), V, Top), FVector(FMath::Lerp(A, B, I / 9.f), V + (V == C0 ? -2.f : 2.f), Top + 13.f), 1.2f, .8f, G, Y); for (const float Zz : {Top + 1.f, Top + 13.f}) { for (const float V : {C0 - (Zz > Top + 5.f ? 2.f : 0.f), C1 + (Zz > Top + 5.f ? 2.f : 0.f)}) Bar(Look, FVector(A - 1.f, V, Zz), FVector(B + 1.f, V, Zz), 1.4f, 1.8f, G); for (const float U : {A, B}) Bar(Look, FVector(U, C0, Zz), FVector(U, C1, Zz), 1.4f, 1.8f, G); } for (int32 I = 0; I < 8; ++I) Bar(Look, FVector(A + 3.f + I * 4.2f, C0, Top + 1.6f), FVector(A + 3.f + I * 4.2f, C1, Top + 1.6f), .7f, .8f, G); }   // the green dish rack
    // the window's curtains: the ruffled valance, the sheers with their yellow bands
    const FColor Gauze(148, 130, 96, 190), Yolk(158, 92, 14, 170), Line(22, 16, 12, 60); struct FBand { float Z, H; FColor C; };
    for (const FBand& B : {FBand{222.f, 9.4f, Gauze}, FBand{212.6f, .8f, Line}, FBand{211.8f, 8.2f, Gauze}, FBand{203.6f, .8f, Line}, FBand{202.8f, 3.f, Gauze}, FBand{199.8f, 4.6f, Yolk}}) Cloth(Curtain, FVector(422.f, Wy - 7.f, B.Z), FVector(576.f, Wy - 7.f, B.Z), B.H, 3.2f, 9.f, B.C, .65f, 1.f);
    for (const FVector2D& U : {FVector2D(424.f, 496.f), FVector2D(502.f, 574.f)}) for (const FBand& B : {FBand{134.f, 7.f, Gauze}, FBand{127.f, .8f, Line}, FBand{126.2f, 8.2f, Gauze}, FBand{118.f, .8f, Line}, FBand{117.2f, 5.f, Gauze}, FBand{112.2f, 4.4f, Yolk}}) Cloth(Curtain, FVector(U.X, Wy - 5.f, B.Z), FVector(U.Y, Wy - 5.f, B.Z), B.H, 2.f, 8.f, B.C, .65f, 2.f);   // (the short tier over the sink)
    for (const FVector2D& U : {FVector2D(424.f, 440.f), FVector2D(558.f, 574.f)}) Cloth(Curtain, FVector(U.X, Wy - 4.f, 206.f), FVector(U.Y, Wy - 4.f, 206.f), 104.f, 2.2f, 8.f, FColor(165, 165, 158, 220), 1.3f, static_cast<float>(U.X)); Rod(Look, FVector(420.f, Wy - 5.f, 221.f), FVector(578.f, Wy - 5.f, 221.f), .7f, .7f, White, 8);
    // its white roller blind, run up as far as the doors' (the user), the slat just under the valance
    Rod(Look, FVector(441.f, Wy - 2.4f, 204.f), FVector(557.f, Wy - 2.4f, 204.f), 2.2f, 2.2f, CK(KPaint, .62f, .64f, .63f), 16); CabinKit::Face(Curtain, FVector(442.f, Wy - 1.2f, 189.f), FVector(556.f, Wy - 1.2f, 189.f), FVector(556.f, Wy - 1.2f, 204.f), FVector(442.f, Wy - 1.2f, 204.f), -Y, FColor(168, 172, 170, 70), X * .02, Z * .02); Bar(Look, FVector(442.f, Wy - 1.6f, 189.f), FVector(556.f, Wy - 1.6f, 189.f), .8f, 2.2f, CK(KWood, .5f, .36f, .18f));
    Rod(Look, FVector(408.f, Wy - 8.f, 130.f), FVector(408.f, Wy - 8.f, 158.f), 5.8f, 5.8f, CK(KCloth, .66f, .66f, .62f), 18); Box(Look, FVector(404.f, Wy - 10.f, 158.f), FVector(412.f, Wy, 160.f), White); Box(Look, FVector(402.f, Wy - 1.f, 113.f), FVector(414.f, Wy, 125.f), CK(KPaint, .5f, .42f, .26f));
    // the breaker panel, between the uppers and the corner, its door swung wide across the corner, facing the room, with the list of circuits on it
    {
        const FColor Gray = CK(KPaint, .15f, .182f, .198f), Dark = CK(KPaint, .03f, .032f, .035f); constexpr float A = 666.f, B = 694.f, Za = 116.f, Zb = 182.f, Xf = Wx - 8.f;
        Box(S, FVector(Xf, A, Za), FVector(Wx, B, Zb), Gray); Box(Look, FVector(Xf - .9f, A - .6f, Za - 1.f), FVector(Xf, B + .6f, Za + 9.f), Gray); Box(Look, FVector(Xf - .9f, A - .6f, Zb - 9.f), FVector(Xf, B + .6f, Zb + 1.f), Gray);
        for (const float V : {A + 1.6f, B - 1.6f}) Box(Look, FVector(Xf - .9f, V - 2.2f, Za + 9.f), FVector(Xf, V + 2.2f, Zb - 9.f), Gray);
        Box(Look, FVector(Xf - .3f, A + 3.f, Za + 9.f), FVector(Xf + .2f, B - 3.f, Zb - 9.f), CK(KPaint, .115f, .14f, .152f));
        for (int32 I = 0; I < 10; ++I) for (const float Sd : {-1.f, 1.f}) { const float V = (A + B) * .5f + Sd * 3.6f, Zz = Za + 18.f + I * 2.9f; Box(Look, FVector(Xf - 1.3f, V - 3.2f, Zz - 1.2f), FVector(Xf, V + 3.2f, Zz + 1.2f), Dark); Box(Look, FVector(Xf - 2.2f, V + Sd * .2f - .8f, Zz - .6f), FVector(Xf - 1.3f, V + Sd * .2f + .8f, Zz + .6f), I % 4 == 1 ? White : CK(KPaint, .09f, .09f, .095f)); }
        Box(Look, FVector(Xf - .6f, A + 5.f, Zb - 15.f), FVector(Xf, B - 5.f, Zb - 12.f), White); Box(Look, FVector(Xf - 1.4f, (A + B) * .5f - 3.5f, Za + 11.f), FVector(Xf, (A + B) * .5f + 3.5f, Za + 15.f), Dark);
        const FVector Hg(Xf - 1.f, B - .4f, 0), Dd = FVector(-.6f, .8f, 0).GetSafeNormal(), Dq(-Dd.Y, Dd.X, 0); auto P = [&](float U, float O, float Zz) { return Hg + Dd * U + Dq * O + Z * Zz; };   // (the door's inside looks at the room)
        Bar(S, P(0, 0, (Za + Zb) * .5f), P(26.f, 0, (Za + Zb) * .5f), .8f, 54.f, Gray); for (const float Zz : {Za + 6.6f, Zb - 6.6f}) Bar(Look, P(0, 0, Zz), P(26.f, 0, Zz), 2.f, .8f, Gray); Bar(Look, P(25.6f, 0, Za + 6.f), P(25.6f, 0, Zb - 6.f), .8f, 2.f, Gray, Dq);
        const float In = FVector::DotProduct(Dq, X) < 0.f ? 1.f : -1.f; const FColor Paper = CK(KPaint, .6f, .59f, .52f), Pencil = CK(KPaint, .24f, .24f, .26f);
        Bar(Look, P(8.f, In * .5f, Za + 34.f), P(18.5f, In * .5f, Za + 34.f), .16f, 15.f, Paper); for (int32 I = 0; I < 9; ++I) Bar(Look, P(9.f, In * .6f, Za + 28.f + I * 1.5f), P(13.f + (I * 7) % 4, In * .6f, Za + 28.f + I * 1.5f), .1f, .22f, Pencil);
    }
    // ---- the uppers over the side run and part of the range, and what lives on them
    constexpr float Uy = 536.f;
    Box(S, FVector(Wx - 33.f, Uy, 138.f), FVector(Wx, Uy + 128.f, 213.f), Cabinet, 2); for (int32 I = 0; I < 4; ++I) Front4(FVector(Wx - 33.f, Uy + I * 32.f, 0), FVector(Wx - 33.f, Uy + (I + 1) * 32.f, 0), 139.f, 212.f, -X, I % 2 == 1); Box(Look, FVector(Wx - 34.f, Uy - 1.f, 212.f), FVector(Wx, Uy + 129.f, 215.f), Trim, 1);
    Box(Look, FVector(Wx - 26.f, 568.f, 215.f), FVector(Wx - 6.f, 628.f, 223.f), CK(KPaint, .03f, .03f, .034f)); Box(Look, FVector(Wx - 24.f, 632.f, 215.f), FVector(Wx - 8.f, 658.f, 221.f), White);
    Puff(Look, FVector(Wx - 18.f, 616.f, 229.f), FVector(6.f, 6.f, 6.f), CK(KPaint, .5f, .05f, .12f), 2.f, None, 16, 10); Box(Look, FVector(Wx - 27.f, 634.f, 221.f), FVector(Wx - 4.f, 659.f, 233.f), CK(KPaint, .34f, .2f, .11f), 1);
    for (int32 L = 0; L < 2; ++L) for (int32 I = 0; I <= 10; ++I)   // the wire racks put up there
    {
        const float Zr = 218.f + L * 7.f, V = 546.f + I * 4.6f; Rod(Look, FVector(Wx - 30.f, V, Zr), FVector(Wx - 5.f, V, Zr), .25f, .25f, Iron, 4, false); if (I < 6) Rod(Look, FVector(Wx - 30.f + I * 5.f, 546.f, Zr), FVector(Wx - 30.f + I * 5.f, 592.f, Zr), .25f, .25f, Iron, 4, false);
        if (!L && I % 5 == 0) for (const float U : {30.f, 5.f}) Rod(Look, FVector(Wx - U, V, 216.f), FVector(Wx - U, V, 226.f), .3f, .3f, Iron, 4, false);
    }
    // the coffee maker, jars, the crock of utensils, a radio
    { const FVector C(Wx - 22.f, 634.f, Top); Box(S, C + FVector(-9.f, -9.f, 0), C + FVector(12.f, 9.f, 3.f), BlackP); Box(S, C + FVector(4.f, -9.f, 3.f), C + FVector(12.f, 9.f, 30.f), BlackP); Box(S, C + FVector(-9.f, -9.f, 24.f), C + FVector(12.f, 9.f, 32.f), BlackP); const FVector2D J[] = {{4.f, 16.f}, {6.6f, 11.f}, {6.8f, 5.f}, {5.5f, 0.f}}; Look.LatheSmooth(C + FVector(-2.f, 0, 3.2f), J, 18, CK(KCounter, .035f, .018f, .01f), 3); }
    for (int32 I = 0; I < 4; ++I) Bottle(Look, FVector(Wx - 14.f - (I % 2) * 9.f, 610.f - I * 8.f, Top), 4.f, 11.f + I * 2.f, I % 2 ? CK(KCounter, .2f, .1f, .04f) : CK(KPaint, .42f, .4f, .34f), false);
    { const FVector C(Wx - 30.f, 590.f, Top); Rod(Look, C, C + Z * 14.f, 5.f, 5.6f, CK(KPaint, .3f, .2f, .14f), 16); FRandomStream R(9); for (int32 I = 0; I < 8; ++I) { const FVector E = C + FVector(R.FRandRange(-9.f, 9.f), R.FRandRange(-9.f, 9.f), R.FRandRange(26.f, 36.f)); Rod(Look, C + Z * 6.f, E, .6f, .6f, I % 2 ? Oak : Iron, 6); Puff(Look, E, FVector(2.2f, .8f, 3.6f), I % 2 ? Oak : Iron, 2.2f, Turned(R.FRandRange(0.f, 180.f)), 10, 7); } } Box(Look, FVector(Wx - 24.f, 668.f, Top), FVector(Wx - 6.f, 702.f, Top + 17.f), CK(KPaint, .02f, .022f, .024f));
    // ---- the white range: its back panel, dials, coils, the oven's dark window, the skillet
    {
        constexpr float A = 523.f, B = 573.f; Box(S, FVector(Fx - 2.f, A, 4.f), FVector(Wx, B, Top - 1.f), White); Box(S, FVector(Wx - 7.f, A, Top - 1.f), FVector(Wx, B, Top + 17.f), White); Box(Look, FVector(Wx - 7.6f, A + 3.f, Top + 4.f), FVector(Wx - 7.f, B - 3.f, Top + 14.f), CK(KMetal, .35f, .35f, .34f));
        for (int32 I = 0; I < 5; ++I) Rod(Look, FVector(Wx - 7.f, A + 8.f + I * 8.5f, Top + 9.f), FVector(Wx - 10.f, A + 8.f + I * 8.5f, Top + 9.f), 2.3f, 2.f, BlackP, 12);
        for (int32 I = 0; I < 4; ++I) { const FVector C(Fx + 14.f + (I % 2) * 26.f, A + 13.f + (I / 2) * 24.f, Top - .8f); const float R = I % 3 ? 7.f : 9.f; Rod(Look, C, C + Z * .5f, R + 1.6f, R + 1.6f, Chrome, 20); for (const float K : {.35f, .65f, .95f}) for (int32 J = 0; J < 16; ++J) { const float P = UE_TWO_PI * J / 16, Q = UE_TWO_PI * (J + 1) / 16; Rod(Look, C + FVector(FMath::Cos(P) * R * K, FMath::Sin(P) * R * K, 1.2f), C + FVector(FMath::Cos(Q) * R * K, FMath::Sin(Q) * R * K, 1.2f), .5f, .5f, BlackP, 4, false); } }
        Box(Look, FVector(Fx - 3.4f, A + 2.f, 30.f), FVector(Fx - 2.f, B - 2.f, 78.f), White); Box(Look, FVector(Fx - 3.9f, A + 9.f, 44.f), FVector(Fx - 3.2f, B - 9.f, 64.f), CK(KCounter, .012f, .012f, .014f)); Bar(Look, FVector(Fx - 7.f, A + 6.f, 74.f), FVector(Fx - 7.f, B - 6.f, 74.f), 1.8f, 1.8f, Chrome); Box(Look, FVector(Fx - 3.4f, A + 2.f, 6.f), FVector(Fx - 2.f, B - 2.f, 28.f), White); Bar(Look, FVector(Fx - 6.f, A + 14.f, 22.f), FVector(Fx - 6.f, B - 14.f, 22.f), 1.6f, 1.6f, Chrome);
        const FVector Pn(Fx + 14.f, A + 37.f, Top + 1.4f); const FVector2D Sk[] = {{12.f, 4.4f}, {11.6f, 4.4f}, {10.4f, .6f}, {0.f, .5f}}; Look.LatheSmooth(Pn, Sk, 24, Iron, 2); const FVector2D So[] = {{12.f, 4.4f}, {10.6f, 0.f}, {0.f, 0.f}}; Look.LatheSmooth(Pn, So, 24, Iron, 2); Bar(Look, Pn + FVector(-11.f, 0, 3.8f), Pn + FVector(-29.f, -4.f, 5.5f), 2.6f, 1.2f, Iron);
    }
    // ---- the breakfast counter: cream laminate on open shelves, the black fridge under its end, the stools on the room's side
    {
        constexpr float Xa = 372.f, Ya = 448.f, Yb = 521.f, Yp = 474.f; Puff(S, FVector((Xa + Wx) * .5f, (Ya + Yb) * .5f, Top - 1.6f), FVector((Wx - Xa) * .5f + .5f, (Yb - Ya) * .5f, 2.4f), Cream, 26.f, None, 80, 12);
        WallFace(S, true, Yp, Xa + 8.f, Wx, 0.f, [](float) { return 88.f; }, {}, -Y, Panel); WallFace(S, true, Yp + 2.f, Xa + 8.f, Wx, 0.f, [](float) { return 88.f; }, {}, Y, Cabinet); Box(S, FVector(Xa + 6.f, Yp, 0), FVector(Xa + 8.f, Yb - 3.f, 88.f), Cabinet, 2); Box(S, FVector(436.f, Yp + 2.f, 0), FVector(438.f, Yb - 3.f, 88.f), Cabinet, 2); for (const float Zz : {12.f, 38.f, 62.f}) Box(S, FVector(438.f, Yp + 2.f, Zz), FVector(Fx - 2.f, Yb - 4.f, Zz + 2.f), Cabinet, 0);
        FRandomStream R(31); const FColor Tins[] = {CK(KPaint, .4f, .05f, .04f), CK(KPaint, .07f, .14f, .3f), CK(KPaint, .5f, .44f, .3f), CK(KPaint, .06f, .2f, .18f), CK(KPaint, .45f, .27f, .05f), White};
        for (const float Zz : {14.f, 40.f, 64.f}) for (float U = 444.f; U < Fx - 10.f;) { const float Rr = R.FRandRange(3.2f, 5.6f), H = R.FRandRange(9.f, Zz > 60.f ? 17.f : 21.f); const FVector C(U + Rr, R.FRandRange(Yb - 18.f, Yb - 10.f), Zz); const FColor& T = Tins[R.RandRange(0, 5)]; if (R.FRand() < .6f) Rod(Look, C, C + Z * H, Rr, Rr, T, 14); else Box(Look, C - FVector(Rr, Rr * .6f, 0), C + FVector(Rr, Rr * .6f, H), T); U += Rr * 2.f + R.FRandRange(.6f, 3.f); }
        Box(S, FVector(Xa + 9.f, Yp + 3.f, 1.f), FVector(435.f, Yb + 4.f, 84.f), BlackP); Box(Look, FVector(Xa + 10.f, Yb + 4.f, 3.f), FVector(434.f, Yb + 6.4f, 60.f), BlackP); Box(Look, FVector(Xa + 10.f, Yb + 4.f, 62.f), FVector(434.f, Yb + 6.4f, 82.f), BlackP); Bar(Look, FVector(427.f, Yb + 9.f, 34.f), FVector(427.f, Yb + 9.f, 56.f), 1.8f, 1.8f, Chrome); Box(Look, FVector(395.f, Yb + 6.4f, 72.f), FVector(407.f, Yb + 6.8f, 75.f), Chrome);
        { const FColor Bin = CK(KPaint, .06f, .085f, .04f); const FVector C(462.f, Yb + 17.f, 0); for (int32 K = 0; K < 4; ++K) { const FVector2D Cn[] = {{-13, -10}, {13, -10}, {13, 10}, {-13, 10}}; const FVector2D A = Cn[K], B = Cn[(K + 1) % 4]; const FVector N(A.Y - B.Y == 0 ? 0 : (A.X + B.X), A.X - B.X == 0 ? 0 : (A.Y + B.Y), 0); for (const float In : {1.f, -1.f}) CabinKit::Face(S, C + FVector(A.X * .8f, A.Y * .8f, 0), C + FVector(B.X * .8f, B.Y * .8f, 0), C + FVector(B.X, B.Y, 54.f), C + FVector(A.X, A.Y, 54.f), N * In, Bin, X, Z); } Puff(Look, C + Z * 47.f, FVector(11.f, 8.f, 8.f), CK(KCloth, .6f, .6f, .6f), 3.f, None, 18, 10); }
        // the stools: chrome hoops and legs, white round seats (the user); the old shop chair at the end
        for (const FVector2D& P : {FVector2D(438.f, 430.f), FVector2D(480.f, 426.f), FVector2D(522.f, 431.f)})
        {
            const FVector C(P.X, P.Y, 0); const FVector2D Seat[] = {{0.f, 68.8f}, {11.f, 68.4f}, {16.2f, 67.2f}, {17.8f, 65.f}, {18.f, 62.5f}, {17.2f, 60.5f}}; S.LatheSmooth(C, Seat, 32, CK(KPaint, .62f, .6f, .55f), 4); Rod(S, C + Z * 58.5f, C + Z * 61.f, 17.f, 17.f, Chrome, 32); for (int32 K = 0; K < 4; ++K) { const float A = K * UE_HALF_PI + .785f; Rod(S, C + FVector(FMath::Cos(A) * 20.f, FMath::Sin(A) * 20.f, 0), C + FVector(FMath::Cos(A) * 13.f, FMath::Sin(A) * 13.f, 60.f), 1.2f, 1.2f, Chrome, 8); }
            for (int32 J = 0; J < 20; ++J) { const float A = UE_TWO_PI * J / 20, B = UE_TWO_PI * (J + 1) / 20; Rod(Look, C + FVector(FMath::Cos(A) * 17.f, FMath::Sin(A) * 17.f, 22.f), C + FVector(FMath::Cos(B) * 17.f, FMath::Sin(B) * 17.f, 22.f), 1.f, 1.f, Chrome, 6, false); }
        }
        {
            const FVector C(384.f, 424.f, 0); const FQuat Q = Turned(70.f); auto P = [&](float U, float V, float Zz) { return C + Q.RotateVector(FVector(U, V, Zz)); }; Puff(S, P(0, 0, 63.f), FVector(19.f, 20.f, 4.f), CK(KPaint, .025f, .028f, .03f), 4.f, Q, 28, 12); Rod(S, P(0, 0, 20.f), P(0, 0, 60.f), 2.4f, 2.4f, Iron, 12);
            for (int32 K = 0; K < 4; ++K) { const float A = K * UE_HALF_PI + .785f, Ca = FMath::Cos(A), Sn = FMath::Sin(A); const FVector L[] = {P(Ca * 4.f, Sn * 4.f, 46.f), P(Ca * 15.f, Sn * 15.f, 32.f), P(Ca * 23.f, Sn * 23.f, 0.f)}; for (int32 I = 0; I < 2; ++I) Rod(S, L[I], L[I + 1], 1.4f, 1.4f, Iron, 8); } for (int32 J = 0; J < 22; ++J) { const float A = UE_TWO_PI * J / 22, B = UE_TWO_PI * (J + 1) / 22; Rod(Look, P(FMath::Cos(A) * 18.5f, FMath::Sin(A) * 18.5f, 20.f), P(FMath::Cos(B) * 18.5f, FMath::Sin(B) * 18.5f, 20.f), 1.1f, 1.1f, Iron, 6, false); }
            const FVector Bk[] = {P(-10.f, 0, 59.f), P(-24.f, 0, 58.f), P(-27.f, 0, 72.f), P(-23.f, 0, 92.f)}; Pipe(S, Bk, 1.3f, Iron, 8); Puff(S, P(-22.f, 0, 92.f), FVector(1.6f, 17.f, 9.f), CK(KWood, .1f, .04f, .025f), 5.f, Q, 24, 12);
        }
        // on it: the tree-round board, a bottle, cans; the desert map the strangers left, two odd dice on it
        Rod(S, FVector(556.f, 484.f, Top + .8f), FVector(556.f, 484.f, Top + 6.f), 15.f, 14.6f, CK(KWood, .24f, .14f, .07f), 22); Bottle(Look, FVector(414.f, 506.f, Top + .8f), 3.4f, 24.f, CK(KCounter, .01f, .03f, .16f)); for (const FVector2D& P : {FVector2D(400.f, 500.f), FVector2D(394.f, 508.f)}) Rod(Look, FVector(P.X, P.Y, Top + .8f), FVector(P.X, P.Y, Top + 15.f), 3.1f, 3.1f, CK(KPaint, .012f, .014f, .012f), 14); for (int32 I = 0; I < 5; ++I) Bottle(Look, FVector(578.f + (I % 2) * 9.f, 458.f + I * 7.f, Top + .8f), 2.6f + (I % 3) * .5f, 9.f + I * 2.f, Tins[I], false);
        {   // the steel bowl
            const FVector Bw(534.f, 500.f, Top + .8f); const FVector2D Ou[] = {{16.f, 13.f}, {14.5f, 8.f}, {10.f, 2.5f}, {5.5f, 0.f}}, Inn[] = {{0.f, 1.f}, {9.5f, 3.2f}, {14.f, 8.3f}, {15.7f, 13.f}};
            Look.LatheSmooth(Bw, Ou, 28, Chrome, 4); Look.LatheSmooth(Bw, Inn, 28, Chrome, 4); Puff(Look, Bw + Z * 7.f, FVector(11.f, 8.f, 5.f), CK(KCounter, .3f, .26f, .42f), 2.6f, Turned(30.f), 18, 10);
        }
        // (2026-12-16, the user: the map "more like the size and general look of this map on the cabin table irl but keep it desert
        // looking") a battle mat as big as theirs, nearly the counter's depth: an inch grid, paper terrain tiles laid over it (here
        // sand, dunes, sandstone roads and walls, a rock shelf, an oasis), painted figures, two stones, the dice
        const FVector M(472.f, 484.f, Top + .9f); const FQuat Mq = Turned(-3.f); auto P = [&](float U, float V, float Zz = 0.f) { return M + Mq.RotateVector(FVector(U, V, Zz)); };
        constexpr float Mu = 42.f, Mv = 29.f, Inch = 2.54f;
        auto MatTile = [&](float U0, float V0, float U1, float V1, float Zz, const FColor& Col) { CabinKit::Face(Look, P(U0, V0, Zz), P(U1, V0, Zz), P(U1, V1, Zz), P(U0, V1, Zz), Z, Col, X, Y); };
        MatTile(-Mu, -Mv, Mu, Mv, .2f, CK(KCloth, .6f, .46f, .27f));   // the mat
        { const FColor Grid = CK(KPaint, .3f, .2f, .1f); for (float U = -Mu + Inch; U < Mu; U += Inch) Bar(Look, P(U, -Mv, .26f), P(U, Mv, .26f), .1f, .02f, Grid); for (float V = -Mv + Inch; V < Mv; V += Inch) Bar(Look, P(-Mu, V, .26f), P(Mu, V, .26f), .1f, .02f, Grid); }
        {
            const FColor Sand = CK(KPaint, .7f, .54f, .32f), Dune = CK(KPaint, .78f, .62f, .38f), Road = CK(KPaint, .55f, .3f, .17f), Wall = CK(KPaint, .48f, .26f, .15f), Shelf = CK(KPaint, .36f, .24f, .15f), Palm = CK(KPaint, .2f, .32f, .12f), Pool = CK(KPaint, .1f, .3f, .42f), Seam = CK(KPaint, .3f, .14f, .07f);
            // the sandstone roads: two crossing runs of paving, their joints drawn on
            auto Paving = [&](float U0, float V0, float U1, float V1) { MatTile(U0, V0, U1, V1, .32f, Road); for (float U = U0 + Inch * .5f; U < U1; U += Inch * .5f) Bar(Look, P(U, V0, .36f), P(U, V1, .36f), .07f, .02f, Seam); for (float V = V0 + Inch * .5f; V < V1; V += Inch * .5f) Bar(Look, P(U0, V, .36f), P(U1, V, .36f), .07f, .02f, Seam); };
            Paving(-30.f * .5f - 7.f, -Mv + 2.f, -7.f, Mv - 2.f); Paving(-Mu + 2.f, -3.f * Inch, Mu - 4.f, -1.f * Inch);
            // sand and dune tiles, the dunes with their ripples
            MatTile(2.f, 2.f, 22.f, 24.f, .3f, Sand); MatTile(-38.f, 6.f, -24.f, 26.f, .3f, Dune); MatTile(24.f, -26.f, 40.f, -8.f, .3f, Dune);
            for (int32 I = 0; I < 8; ++I) Bar(Look, P(-37.f, 8.f + I * 2.3f, .36f), P(-25.f, 9.f + I * 2.3f, .36f), .25f, .03f, CK(KPaint, .66f, .5f, .3f));
            for (int32 I = 0; I < 7; ++I) Bar(Look, P(25.f, -25.f + I * 2.4f, .36f), P(39.f, -24.f + I * 2.4f, .36f), .25f, .03f, CK(KPaint, .66f, .5f, .3f));
            // a walled ruin: sandstone walls a few squares long (raised card), a doorway in one
            Box(Look, P(6.f, 6.f, .3f), P(20.f, 6.8f, 1.6f), Wall, 0); Box(Look, P(6.f, 6.f, .3f), P(6.8f, 22.f, 1.6f), Wall, 0); Box(Look, P(6.f, 21.2f, .3f), P(12.f, 22.f, 1.6f), Wall, 0); Box(Look, P(15.f, 21.2f, .3f), P(20.f, 22.f, 1.6f), Wall, 0); Box(Look, P(19.2f, 6.f, .3f), P(20.f, 22.f, 1.6f), Wall, 0);
            // the rock shelf: a darker tile with a broken edge, stepped up
            MatTile(22.f, 6.f, 40.f, 27.f, .3f, Shelf); Box(Look, P(26.f, 12.f, .3f), P(37.f, 24.f, 1.1f), Shelf, 0); Box(Look, P(29.f, 15.f, 1.1f), P(35.f, 21.f, 2.f), CK(KPaint, .42f, .28f, .17f), 0);
            // the oasis: its pool and three palms
            MatTile(-38.f, -27.f, -18.f, -10.f, .3f, Sand); Puff(Look, P(-28.f, -18.5f, .38f), FVector(6.f, 4.6f, .12f), Pool, 3.f, Mq, 22, 4);
            for (int32 I = 0; I < 3; ++I) { const FVector Tr = P(-35.f + I * 7.f, -13.f - (I % 2) * 10.f, .3f); Rod(Look, Tr, Tr + Z * 4.5f, .3f, .22f, CK(KWood, .3f, .2f, .1f), 6); for (int32 J = 0; J < 5; ++J) { const float A = J * 1.2566f + I; Bar(Look, Tr + Z * 4.5f, Tr + Z * 3.8f + FVector(FMath::Cos(A) * 2.2f, FMath::Sin(A) * 2.2f, 0.f), .6f, .05f, Palm); } }
        }
        // the painted figures on their bases: the party on the road, others about the ruin and the rocks
        {
            const FVector2D Fig[] = {{-12.f, -4.f}, {-9.5f, -6.f}, {-12.f, -8.5f}, {-14.5f, -5.f}, {12.f, 14.f}, {16.f, 10.f}, {30.f, 18.f}, {-30.f, 16.f}, {3.f, -18.f}, {8.f, -22.f}, {33.f, -15.f}};
            const FColor Paint[] = {CK(KPaint, .5f, .5f, .52f), CK(KPaint, .2f, .2f, .45f), CK(KPaint, .45f, .12f, .1f), CK(KPaint, .12f, .3f, .14f), CK(KPaint, .3f, .25f, .2f), CK(KPaint, .55f, .5f, .4f)};
            for (int32 I = 0; I < UE_ARRAY_COUNT(Fig); ++I) { const FVector B = P(Fig[I].X, Fig[I].Y, .3f); const FColor& Col = Paint[I % UE_ARRAY_COUNT(Paint)]; Rod(Look, B, B + Z * .35f, 1.2f, 1.2f, CK(KPaint, .05f, .05f, .05f), 12); Rod(Look, B + Z * .35f, B + Z * 2.3f, .55f, .42f, Col, 8); Puff(Look, B + Z * 2.8f, FVector(.5f, .5f, .55f), Col, 2.f, None, 10, 6); }
        }
        for (const FVector2D& R0 : {FVector2D(-20.f, 22.f), FVector2D(37.f, -4.f)}) Puff(Look, P(R0.X, R0.Y, 1.7f), FVector(3.2f, 2.6f, 1.9f), CK(KPaint, .35f, .3f, .22f), 2.4f, Turned(R0.X * 3.f), 16, 10);   // the two stones
        for (int32 K = 0; K < 2; ++K)   // twenty-sided
        {
            const FVector C = P(K ? 31.f : -8.f, K ? -8.f : 8.f, 2.1f); const float Ph = 1.618034f, Sc = 1.15f; const FColor Dc = K ? CK(KCounter, .02f, .07f, .12f) : CK(KCounter, .16f, .015f, .03f); const FVector Vs[] = {{-1, Ph, 0}, {1, Ph, 0}, {-1, -Ph, 0}, {1, -Ph, 0}, {0, -1, Ph}, {0, 1, Ph}, {0, -1, -Ph}, {0, 1, -Ph}, {Ph, 0, -1}, {Ph, 0, 1}, {-Ph, 0, -1}, {-Ph, 0, 1}};
            const int32 F[] = {0, 11, 5, 0, 5, 1, 0, 1, 7, 0, 7, 10, 0, 10, 11, 1, 5, 9, 5, 11, 4, 11, 10, 2, 10, 7, 6, 7, 1, 8, 3, 9, 4, 3, 4, 2, 3, 2, 6, 3, 6, 8, 3, 8, 9, 4, 9, 5, 2, 4, 11, 6, 2, 10, 8, 6, 7, 9, 8, 1}; const FQuat Dq = Turned(K * 40.f + 10.f) * Leaned(X, 20.9f);
            for (int32 I = 0; I < 60; I += 3) { const FVector A = Dq.RotateVector(Vs[F[I]]) * Sc, B = Dq.RotateVector(Vs[F[I + 1]]) * Sc, Cc = Dq.RotateVector(Vs[F[I + 2]]) * Sc; CabinKit::Face(Look, C + A, C + B, C + Cc, C + Cc, A + B + Cc, Dc, X, Y); }
        }
    }
}
