// The cabin's shell and porches (Claude, 2026-12-13; docs/regions/CABIN.md), in the cabin's frame (CabinKit.h), after the user's
// photographs: painted siding, the open rafters, the lattice band across the front, the rear porch cut out of one corner, the
// mossy roof, the barred windows, the two flights of steps. The street number on the front post is left off.
#include "CabinSetting.h"
#include "CabinKit.h"

using namespace CabinKit;
using namespace Cabin;

namespace
{
    const FColor Blue = CK(KSiding, .155f, .225f, .285f), BlueWood = CK(KWood, .2f, .275f, .335f), BlueDark = CK(KPaint, .13f, .18f, .23f), Deck = CK(KWood, .185f, .145f, .115f), Tread = CK(KWood, .21f, .12f, .085f);
    const FColor White = CK(KPaint, .55f, .55f, .5f), Grey = CK(KWood, .27f, .24f, .19f), Alu = CK(KMetal, .5f, .5f, .5f), Rusty = CK(KMetal, .2f, .1f, .055f), Shingle = CK(KShingle, .05f, .048f, .045f);
    const FColor Post = CK(KWood, .3f, .13f, .07f), Pier = CK(KPaint, .3f, .29f, .26f), Skirt = CK(KPaint, .25f, .28f, .22f), Black = CK(KMetal, .012f, .012f, .013f), Glass(10, 14, 18, 60), Screen(40, 42, 44, 120);
    const FColor Panel = CK(KPanel, .165f, .07f, .033f), PanelPale = CK(KPanel, .25f, .155f, .075f), Ply = CK(KPly, .25f, .135f, .07f), Beam = CK(KWood, .34f, .17f, .075f), Orange = CK(KWood, .34f, .135f, .05f), Trim = CK(KWood, .17f, .075f, .032f);
    const FColor Carpet = CK(KCarpet, .25f, .25f, .13f), Strips = CK(KFloor, .235f, .1f, .05f), Joist = CK(KWood, .13f, .085f, .055f);

    // A 4 x 4 ft aluminium slider in a wall along X at its outer face At (Out its way out), with rusty security bars.
    void Window(FMapSurf& Block, FMapSurf& Look, FMapSurf& Clear, float At, float Out, const FHole& H, const FColor& Frame)
    {
        auto P = [&](float U, float O, float Z) { return FVector(U, At + Out * O, Z); };
        for (const float Z : {H.Z0 - 4.f, H.Z1 + 4.f}) Box(Look, P(H.A - 9.f, 0.f, Z - 4.5f), P(H.B + 9.f, 2.6f, Z + 4.5f), Frame, 0);
        for (const float U : {H.A - 4.5f, H.B + 4.5f}) Box(Look, P(U - 4.5f, 0.f, H.Z0), P(U + 4.5f, 2.2f, H.Z1), Frame, 2);
        // the sashes: one fixed, one sliding, the meeting rail between
        const float M = (H.A + H.B) * .5f;
        for (const float U : {H.A + 1.6f, M, H.B - 1.6f}) Box(Look, P(U - 1.6f, -4.f, H.Z0), P(U + 1.6f, -1.f, H.Z1), Alu, 2);
        for (const float Z : {H.Z0 + 1.4f, H.Z1 - 1.4f}) Box(Look, P(H.A, -4.f, Z - 1.4f), P(H.B, -1.f, Z + 1.4f), Alu, 0);
        CabinKit::Face(Clear, P(H.A, -2.6f, H.Z0), P(H.B, -2.6f, H.Z0), P(H.B, -2.6f, H.Z1), P(H.A, -2.6f, H.Z1), FVector(0, Out, 0), Glass, FVector::ForwardVector, FVector::UpVector);
        Box(Block, P(H.A, -3.4f, H.Z0), P(H.B, -2.4f, H.Z1), Black);
        // the bars and their two curled hooks back to back in the middle
        for (int32 I = 0; I <= 6; ++I) { const float U = FMath::Lerp(H.A + 2.f, H.B - 2.f, I / 6.f); Rod(Look, P(U, 7.f, H.Z0 - 1.f), P(U, 7.f, H.Z1 + 1.f), .65f, .65f, Rusty, 6); }
        for (const float Z : {H.Z0 + 3.f, H.Z0 + 42.f, H.Z1 - 34.f, H.Z1 - 2.f}) Box(Look, P(H.A - 2.f, 6.2f, Z - 1.1f), P(H.B + 2.f, 7.f, Z + 1.1f), Rusty, 0);
        for (const float U : {H.A - 2.f, H.B + 2.f}) for (const float Z : {H.Z0 + 10.f, H.Z1 - 12.f}) Box(Look, P(U - 1.5f, 0.f, Z - 2.f), P(U + 1.5f, 7.f, Z + 2.f), Rusty, 1);
        for (const float Sd : {-1.f, 1.f})
        {
            TArray<FVector> C; C.Add(P(M + Sd * 2.f, 7.4f, H.Z0 + 40.f));
            for (int32 I = 0; I <= 10; ++I) { const float A = PI * 1.15f * I / 10.f; C.Add(P(M + Sd * (2.f + 5.f * (1.f - FMath::Cos(A))), 7.4f, H.Z0 + 68.f + 7.f * FMath::Sin(A))); }
            Pipe(Look, C, .5f, Rusty, 5);
        }
    }
}

void ACabinSetting::BuildShell(FMapSurf& S, FMapSurf& Look, FMapSurf& Clear, FMapSurf& Curtain, FMapSurf& Block)
{
    const FVector X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
    constexpr float Zb = -12.f;
    auto Slope = [](float U) { return RoofZ(U); };
    auto Flat = [](float) { return Plate; };
    const float Mid[] = {W * .5f};
    const FHole FDoor{257.f, 343.f, 0.f, 203.f}, FWinL{64.f, 186.f, 84.f, 201.f}, FWinR{404.f, 526.f, 84.f, 201.f}, RDoor{315.f, 397.f, 0.f, 203.f}, RWin{438.f, 560.f, 98.f, 205.f}, BWin{91.f, 213.f, 84.f, 201.f};
    const FHole FH[] = {FDoor, FWinL, FWinR}, RH[] = {RDoor, RWin}, BH[] = {BWin}, SH[] = {{612.f, 672.f, 150.f, 198.f}, {792.f, 852.f, 150.f, 198.f}};

    // ---- outside: the front wall under the porch, the rear wall in its recess, the bay, the two long sides
    WallFace(S, true, Front, 0.f, W, Zb, Slope, FH, -Y, Blue, Mid);
    WallFace(S, true, Rear, Bay, W, Zb, Slope, RH, Y, Blue);
    WallFace(S, true, End, 0.f, Bay, Zb, Slope, BH, Y, Blue);
    WallFace(S, false, 0.f, Front, End, Zb, Flat, SH, -X, Blue);
    WallFace(S, false, W, Front, Rear, Zb, Flat, {}, X, Blue);
    WallFace(S, false, Bay, Rear, End, Zb, [](float) { return RoofZ(Bay); }, {}, X, Blue);
    // the band between the lower and the upper sheets, and the corner boards
    Box(Look, FVector(0, End, Plate - 4.f), FVector(Bay, End + 1.8f, Plate + 5.f), BlueWood, 0);
    Box(Look, FVector(Bay, Rear, Plate - 4.f), FVector(Bay + 1.8f, End, Plate + 5.f), BlueWood, 1);
    Box(Look, FVector(Bay, Rear, Plate - 4.f), FVector(W, Rear + 1.8f, Plate + 5.f), BlueWood, 0);
    Box(Look, FVector(0, Front - 1.8f, Plate - 4.f), FVector(W, Front, Plate + 5.f), BlueWood, 0);
    for (const FVector2D& C : {FVector2D(0, Front), FVector2D(W, Front), FVector2D(0, End), FVector2D(Bay, End), FVector2D(W, Rear)})
        Box(Look, FVector(C.X - 4.f, C.Y - 4.f, Zb), FVector(C.X + 4.f, C.Y + 4.f, C.X == Bay ? RoofZ(Bay) - 8.f : Plate - 2.f), BlueWood, 2);
    // the long plain side's unpainted skirt, the meter on its box near the rear corner
    const FColor Meter = CK(KPaint, .25f, .28f, .3f);
    Box(S, FVector(W, Front, -40.f), FVector(W + 2.2f, Rear, 22.f), Skirt, 1);
    Box(Look, FVector(W, 694.f, 148.f), FVector(W + 9.f, 720.f, 186.f), Meter);
    Rod(Look, FVector(W + 9.f, 707.f, 172.f), FVector(W + 17.f, 707.f, 172.f), 8.f, 7.4f, CK(KPaint, .5f, .5f, .48f), 18);
    Rod(Look, FVector(W + 4.f, 707.f, 186.f), FVector(W + 4.f, 707.f, 214.f), 2.f, 2.f, Meter, 8);

    // ---- inside: panelling to the plate, paler above it on the gables; the walls' thickness at the openings
    auto Low = [](float) { return 226.f; };
    auto Side = [](float) { return Plate + Thick * Pitch; };
    WallFace(S, true, Front + Thick, Thick, W - Thick, 0.f, Low, FH, Y, Panel, Mid);
    WallFace(S, true, Front + Thick, Thick, W - Thick, 226.f, Slope, {}, Y, PanelPale, Mid);
    WallFace(S, true, Rear - Thick, PartX - 6.f, W - Thick, 0.f, Low, RH, -Y, Panel);
    WallFace(S, true, Rear - Thick, PartX - 6.f, W - Thick, 226.f, Slope, {}, -Y, PanelPale, Mid);
    WallFace(S, false, Thick, Front + Thick, End - Thick, 0.f, Side, {}, X, Panel);
    WallFace(S, false, W - Thick, Front + Thick, 372.f, 0.f, Side, {}, -X, Panel); WallFace(S, false, W - Thick, 372.f, Rear - Thick, 0.f, Side, {}, -X, PanelPale);   // (the darker sheets stop at the floor lamp)
    Box(Look, FVector(Thick, Front + Thick, 223.6f), FVector(W - Thick, Front + Thick + 1.4f, 228.4f), Trim, 0);
    // over the closed rooms, the open loft: the bay's end gable and its side
    WallFace(S, true, End - Thick, Thick, Bay - Thick, PartTop, Slope, {}, -Y, PanelPale);
    WallFace(S, false, Bay - Thick, Rear - Thick, End - Thick, PartTop, [](float) { return RoofZ(Bay - Thick); }, {}, -X, PanelPale);
    const FColor Through = CK(KWood, .24f, .11f, .05f);
    for (const FHole& H : FH) Reveal(S, true, Front, Front + Thick, H, Through);
    for (const FHole& H : RH) Reveal(S, true, Rear - Thick, Rear, H, Through);
    Reveal(S, true, End - Thick, End, BWin, Through);
    Window(Block, Look, Clear, Front, -1.f, FWinL, BlueWood);
    Window(Block, Look, Clear, Front, -1.f, FWinR, BlueWood);
    Window(Block, Look, Clear, Rear, 1.f, RWin, Grey);
    Window(Block, Look, Clear, End, 1.f, BWin, BlueWood);
    for (const FHole& H : SH)   // the closed rooms' two small high windows, dark behind
    {
        CabinKit::Face(S, FVector(6.f, H.A, H.Z0), FVector(6.f, H.B, H.Z0), FVector(6.f, H.B, H.Z1), FVector(6.f, H.A, H.Z1), -X, CK(KPaint, .006f, .008f, .01f), Y, Z);
        Reveal(Look, false, 0.f, 6.f, H, BlueWood);
        for (const float V : {H.A - 3.f, H.B + 3.f}) Box(Look, FVector(-2.f, V - 3.f, H.Z0 - 6.f), FVector(0.f, V + 3.f, H.Z1 + 6.f), BlueWood, 2);
        for (const float V : {H.Z0 - 3.f, H.Z1 + 3.f}) Box(Look, FVector(-2.f, H.A, V - 3.f), FVector(0.f, H.B, V + 3.f), BlueWood, 1);
        Box(Look, FVector(2.f, (H.A + H.B) * .5f - 1.5f, H.Z0), FVector(5.f, (H.A + H.B) * .5f + 1.5f, H.Z1), Alu, 2);
    }
    // the closed bay's window: white curtains drawn, black behind them
    Cloth(Curtain, FVector(BWin.A - 2.f, End - 14.f, BWin.Z1 + 2.f), FVector(BWin.B + 2.f, End - 14.f, BWin.Z1 + 2.f), 124.f, 2.6f, 13.f, FColor(150, 150, 146, 90), 1.2f, 3.f);
    CabinKit::Face(S, FVector(BWin.A - 20.f, End - 26.f, 60.f), FVector(BWin.B + 20.f, End - 26.f, 60.f), FVector(BWin.B + 20.f, End - 26.f, 221.f), FVector(BWin.A - 20.f, End - 26.f, 221.f), Y, CK(KPaint, .004f, .004f, .005f), X, Z);

    // ---- the doors' frames and leaves, all standing open on a still night
    auto Casing = [&](float At, float Out, const FHole& H, const FColor& C, float Wd)
    {
        for (const float U : {H.A - Wd * .5f, H.B + Wd * .5f}) Box(Look, FVector(U - Wd * .5f, At, H.Z0 + .2f), FVector(U + Wd * .5f, At + Out * 1.8f, H.Z1 + Wd), C, 2);
        Box(Look, FVector(H.A - Wd, At, H.Z1), FVector(H.B + Wd, At + Out * 2.f, H.Z1 + Wd), C, 0);
    };
    Casing(Front, -1.f, FDoor, Alu, 4.f);
    Casing(Rear, 1.f, RDoor, Alu, 4.f);
    Casing(Front + Thick, 1.f, FDoor, Trim, 7.f);
    Casing(Rear - Thick, -1.f, RDoor, Trim, 7.f);
    Box(S, FVector(FDoor.A, Front - 2.f, -1.f), FVector(FDoor.B, Front + Thick, 1.2f), Alu, 0);
    Box(S, FVector(RDoor.A, Rear - Thick, -1.f), FVector(RDoor.B, Rear + 2.f, 1.2f), Alu, 0);
    // A leaf hinged at H, standing at Deg (0 along +X, 90 along +Y), Wd wide. Its face on the left of that way is the painted
    // outside, the other raw orange wood; one tall pane over a plain foot (the user's walkthrough, both doors).
    // Down: how far its white roller blind is drawn, on the inside.
    auto Leaf = [&](const FVector2D& H, float Deg, float Wd, float Down)
    {
        const FVector D(FMath::Cos(FMath::DegreesToRadians(Deg)), FMath::Sin(FMath::DegreesToRadians(Deg)), 0), N(-D.Y, D.X, 0), O(H.X, H.Y, 0);
        auto P = [&](float U, float V, float Zz) { return O + D * U + N * V + FVector(0, 0, Zz); };
        constexpr float T = 2.1f, Za = 2.f, Zc = 201.f, Ga = 103.f, Gb = 190.f;
        const float Ua = 12.f, Ub = Wd - 12.f;
        for (const float Sd : {-1.f, 1.f})
        {
            const FColor C = Sd > 0 ? CK(KPaint, .075f, .125f, .18f) : Orange;
            auto Q = [&](float U0, float U1, float Z0, float Z1) { CabinKit::Face(S, P(U0, Sd * T, Z0), P(U1, Sd * T, Z0), P(U1, Sd * T, Z1), P(U0, Sd * T, Z1), N * Sd, C, D, Z); };
            Q(0, Wd, Za, Ga); Q(0, Ua, Ga, Gb); Q(Ub, Wd, Ga, Gb); Q(0, Wd, Gb, Zc);
            for (const float U : {Ua, Ub}) Bar(Look, P(U, Sd * (T * .5f + .2f), Ga), P(U, Sd * (T * .5f + .2f), Gb), 1.4f, T + .4f, C, N);   // the pane's edge, painted with its face
            for (const float Zz : {Ga, Gb}) Bar(Look, P(Ua, Sd * (T * .5f + .2f), Zz), P(Ub, Sd * (T * .5f + .2f), Zz), T + .4f, 1.4f, C);
            Rod(Look, P(Wd - 7.f, Sd * T, 96.f), P(Wd - 7.f, Sd * (T + 4.f), 96.f), 1.1f, 1.1f, Alu, 10);
            Puff(Look, P(Wd - 7.f, Sd * (T + 6.f), 96.f), FVector(3.1f, 3.1f, 3.1f), Alu, 2.2f, FQuat::Identity, 14, 9);
            Rod(Look, P(Wd - 7.f, Sd * T, 112.f), P(Wd - 7.f, Sd * (T + 1.5f), 112.f), 2.4f, 2.2f, Alu, 12);
        }
        for (const float U : {0.f, Wd}) CabinKit::Face(S, P(U, -T, Za), P(U, T, Za), P(U, T, Zc), P(U, -T, Zc), D * (U > 0 ? 1.f : -1.f), Orange, N, Z);
        CabinKit::Face(S, P(0, -T, Zc), P(Wd, -T, Zc), P(Wd, T, Zc), P(0, T, Zc), Z, Orange, N, D);
        CabinKit::Face(S, P(0, -T, Za), P(Wd, -T, Za), P(Wd, T, Za), P(0, T, Za), -Z, Orange, N, D);
        Bar(Block, P(Ua, 0, (Ga + Gb) * .5f), P(Ub, 0, (Ga + Gb) * .5f), 1.2f, Gb - Ga, Black);   // (the pane is solid)
        CabinKit::Face(Clear, P(Ua, 0, Ga), P(Ub, 0, Ga), P(Ub, 0, Gb), P(Ua, 0, Gb), N, Glass, D, Z);
        const float Rr = Down > 50.f ? 1.6f : 2.5f, Rz = Gb + 4.f, Rv = -T - 3.2f; const FColor Vinyl(168, 172, 170, 70);
        Rod(Look, P(10.f, Rv, Rz), P(Wd - 10.f, Rv, Rz), Rr, Rr, CK(KPaint, .62f, .64f, .63f), 16);
        for (const float U : {9.f, Wd - 9.f}) Bar(Look, P(U, -T, Rz), P(U, Rv - 1.2f, Rz), .5f, 4.4f, Alu);
        CabinKit::Face(Curtain, P(11.f, Rv + Rr, Rz - Down), P(Wd - 11.f, Rv + Rr, Rz - Down), P(Wd - 11.f, Rv + Rr, Rz), P(11.f, Rv + Rr, Rz), -N, Vinyl, D * .02, Z * .02);   // (smooth: hardly any of the cloth's weave)
        Bar(Look, P(11.f, Rv + Rr - .3f, Rz - Down), P(Wd - 11.f, Rv + Rr - .3f, Rz - Down), .7f, 2.2f, Down > 50.f ? CK(KPaint, .6f, .62f, .61f) : CK(KWood, .5f, .36f, .18f));
    };
    // The aluminium screen door, the same way: screens above, a plain panel at its foot.
    auto ScreenDoor = [&](const FVector2D& H, float Deg, float Wd)
    {
        const FVector D(FMath::Cos(FMath::DegreesToRadians(Deg)), FMath::Sin(FMath::DegreesToRadians(Deg)), 0), N(-D.Y, D.X, 0), O(H.X, H.Y, 0);
        auto P = [&](float U, float Zz) { return O + D * U + FVector(0, 0, Zz); };
        for (const float U : {2.5f, Wd - 2.5f}) Bar(S, P(U, 1.5f), P(U, 201.f), 3.f, 5.f, Alu, D);
        for (const float Zz : {4.f, 56.f, 92.f, 126.f, 162.f, 198.5f}) Bar(S, P(0.f, Zz), P(Wd, Zz), 2.6f, Zz == 92.f || Zz == 162.f ? 2.f : 5.f, Alu);
        Bar(S, P(5.f, 30.f), P(Wd - 5.f, 30.f), 1.2f, 50.f, CK(KPaint, .42f, .42f, .4f));
        CabinKit::Face(Clear, P(5.f, 58.f), P(Wd - 5.f, 58.f), P(Wd - 5.f, 196.f), P(5.f, 196.f), N, Screen, D, Z);
        Bar(Look, P(Wd - 6.f, 104.f) + N * 3.f, P(Wd - 6.f, 116.f) + N * 3.f, 1.2f, 1.2f, Black);
        Bar(Block, P(0.f, 100.f), P(Wd, 100.f), 1.2f, 198.f, Black);
    };
    Leaf(FVector2D(FDoor.B, Front + Thick - 2.f), 97.f, 85.f, 15.f);     // the front, in, its blind run up
    ScreenDoor(FVector2D(FDoor.B + 1.f, Front - 3.f), -82.f, 85.f);     // out over the porch
    Leaf(FVector2D(RDoor.A, Rear - Thick + 2.f), -62.f, 81.f, 15.f);     // the rear, in, its blind up too, standing off the corner with the two shut doors
    ScreenDoor(FVector2D(RDoor.A - 1.f, Rear + 3.f), 86.f, 81.f);       // out, along the bay's wall

    // ---- the floors: olive carpet in the living half, laminate strips in the kitchen; (2026-12-15, the user: "it goes to the
    // couch-side of the counter, but not all the way down the fire tiles, along the fire tiles in line with the couch-side edge of
    // the counter should be the green carpet start") one straight line across, from the tiles' side to the far wall, in line
    // with the breakfast counter's front edge, a metal bar along it; the stools stand on the carpet in front of it
    const float Ky0 = 448.f, Hy = 418.f;
    auto Floor = [&](float Xa, float Ya, float Xb, float Yb, const FColor& C) { CabinKit::Face(S, FVector(Xa, Ya, 0), FVector(Xb, Ya, 0), FVector(Xb, Yb, 0), FVector(Xa, Yb, 0), Z, C, X, Y); };
    Floor(Thick, Front + Thick, W - Thick, Hy, Carpet); Floor(PartX - 2.f, Hy, W - Thick, Ky0, Carpet); Floor(Thick, Hy, PartX - 2.f, PartY + 12.f, Carpet);
    Floor(PartX - 2.f, Ky0, W - Thick, Rear, Strips); Floor(AlcX - 2.f, AlcY - 2.f, PartX - 2.f, Rear, Strips);
    Bar(Look, FVector(PartX + 2.f, Ky0, .3f), FVector(W - Thick, Ky0, .3f), 3.4f, .9f, CK(KMetal, .45f, .34f, .16f));
    // under them: boards, joists, the red posts on their piers
    for (const FVector4f& B : {FVector4f(0, Front, W, Rear), FVector4f(0, Rear, Bay, End)})
    {
        CabinKit::Face(S, FVector(B.X, B.Y, -13.f), FVector(B.Z, B.Y, -13.f), FVector(B.Z, B.W, -13.f), FVector(B.X, B.W, -13.f), -Z, Joist, X, Y);
        for (float V = B.Y + 20.f; V < B.W; V += 41.f) Box(Look, FVector(B.X + 3.f, V - 2.f, -32.f), FVector(B.Z - 3.f, V + 2.f, -13.f), Joist, 0);
    }
    for (float U = 5.f; U <= W; U += 120.f)
        for (float V = Front + 5.f; V <= End; V += 120.f)
        {
            if (U > Bay + 10.f && V > Rear + 10.f) continue;
            const float G = GroundZ(U, V);
            Box(S, FVector(U - 4.5f, V - 4.5f, G + 8.f), FVector(U + 4.5f, V + 4.5f, -32.f), Post, 2);
            Box(S, FVector(U - 13.f, V - 13.f, G - 20.f), FVector(U + 13.f, V + 13.f, G + 12.f), Pier);
        }
    for (const float V : {Front + 5.f, 485.f, Rear - 5.f}) Box(Look, FVector(2.f, V - 4.5f, -48.f), FVector(W - 2.f, V + 4.5f, -32.f), Post, 0);
    Box(Look, FVector(2.f, End - 9.f, -48.f), FVector(Bay - 2.f, End, -32.f), Post, 0);

    // ---- the roof: one shallow gable over everything, mossy shingle above, boards below
    const float E0 = -Gable, E1 = End + Gable, Xm = W * .5f, Rz = RoofZ(Xm), Ez = RoofZ(-Eave);
    for (const float Sd : {-1.f, 1.f})
    {
        const float Xe = Sd < 0 ? -Eave : W + Eave, Xo = Sd < 0 ? 0.f : W, Xi = Sd < 0 ? Thick : W - Thick;
        const FVector Nn = FVector(Sd * Pitch, 0, 1).GetSafeNormal(), Dn = FVector(Sd, 0, -Pitch).GetSafeNormal();
        auto Sheet = [&](float Xa, float Xb, float Ya, float Yb, float Up, const FVector& N, const FColor& C)
        { CabinKit::Face(S, FVector(Xa, Ya, RoofZ(Xa) + Up), FVector(Xb, Ya, RoofZ(Xb) + Up), FVector(Xb, Yb, RoofZ(Xb) + Up), FVector(Xa, Yb, RoofZ(Xa) + Up), N, C, Y, Dn); };
        Sheet(Xm, Xe, E0, E1, 5.f, Nn, Shingle);
        Sheet(Xm, Xe, E0, Front, 0.f, -Nn, BlueDark);
        Sheet(Xo, Xe, Front, End, 0.f, -Nn, BlueDark);
        Sheet(Xm, Xe, End, E1, 0.f, -Nn, BlueDark);
        if (Sd > 0) Sheet(Xm, Xo, Rear, End, 0.f, -Nn, BlueDark);
        Sheet(Xm, Xi, Front + Thick, Rear - Thick, 0.f, -Nn, Ply);
        if (Sd < 0) Sheet(Bay - Thick, Xi, Rear - Thick, End - Thick, 0.f, -Nn, Ply);
        // the edge all round: fascia along the eave, the barge boards up the gables, the white drip edge on them
        Bar(Look, FVector(Xe, E0, Ez - 4.f), FVector(Xe, E1, Ez - 4.f), 3.8f, 15.f, BlueWood);
        Bar(Look, FVector(Xe + Sd, E0, Ez + 4.4f), FVector(Xe + Sd, E1, Ez + 4.4f), 3.f, 2.6f, White);
        for (const float V : {E0, E1})
        {
            const float Vo = V + (V > 0 ? 1.5f : -1.5f);
            Bar(Look, FVector(Xm, V, Rz - 4.5f), FVector(Xe, V, Ez - 4.5f), 3.8f, 16.f, BlueWood);
            Bar(Look, FVector(Xm, Vo, Rz + 3.4f), FVector(Xe, Vo, Ez + 3.4f), 3.2f, 4.6f, White);
        }
        // the rafters: every 2 ft over the porches, tails out past the side walls; the room's ceiling is bare ply, its ties below
        const float Dp = 12.f, Hl = Dp * .5f;
        for (float V = 14.f; V < Front; V += 61.f) Bar(Look, FVector(Xm, V, Rz - Hl), FVector(Xe, V, Ez - Hl), 4.f, Dp, BlueWood);
        for (float V = Front + 61.f; V < (Sd > 0 ? Rear : End); V += 61.f) Bar(Look, FVector(Xo, V, RoofZ(Xo) - Hl), FVector(Xe, V, Ez - Hl), 4.f, Dp, BlueWood);
        if (Sd > 0) for (float V = Rear + 28.f; V < End + 10.f; V += 54.f) Bar(Look, FVector(Xm + 6.f, V, RoofZ(Xm + 6.f) - Hl), FVector(Xe, V, Ez - Hl), 4.f, Dp, BlueWood);
        CabinKit::Face(Look, FVector(Xm, E0, Rz + 7.f), FVector(Xm, E1, Rz + 7.f), FVector(Xm + Sd * 14.f, E1, Rz + 1.6f), FVector(Xm + Sd * 14.f, E0, Rz + 1.6f), FVector(Sd * .4f, 0, 1), Shingle, Y, FVector(Sd, 0, 0));   // the ridge's cap
    }
    Bar(Look, FVector(Xm, E0 - 4.f, Rz - 2.f), FVector(Xm, Front, Rz - 2.f), 4.f, 24.f, BlueWood);
    Bar(Look, FVector(Xm, Rear, Rz - 8.f), FVector(Xm, E1 + 1.f, Rz - 8.f), 4.f, 20.f, BlueWood);
    // ---- inside, read off the user's photographs of the ceiling (2026-12-14): level ties at the plate, two red and the rear one golden;
    // on them the long beam, a red board and a golden one side by side from the front wall to the rear, out past the hook wall with the
    // loft's floor run over to it; two black slots the lamps hang from, the framing's edge bridging them every 2 ft; plywood in 8 ft sheets
    const FColor Edge = CK(KWood, .44f, .28f, .14f), Gap = CK(KCloth, .006f, .005f, .004f), RedTie = CK(KWood, .3f, .125f, .07f), Gold = CK(KWood, .42f, .25f, .1f);
    for (const float V : {338.f, 466.f, 594.f}) Bar(S, FVector(V > PartY ? PartX : Thick, V, PartTop - 6.5f), FVector(W - Thick, V, PartTop - 6.5f), 8.6f, 13.f, V > PartY ? Gold : RedTie);
    Bar(S, FVector(328.f, Front + Thick, PartTop + 7.5f), FVector(328.f, Rear - Thick, PartTop + 7.5f), 4.f, 15.f, CK(KWood, .2f, .075f, .045f)); Bar(S, FVector(332.f, Front + Thick, PartTop + 6.2f), FVector(332.f, Rear - Thick, PartTop + 6.2f), 3.8f, 13.4f, Gold);
    Bar(Look, FVector(336.f, 288.f, PartTop + 1.6f), FVector(336.f, 545.f, PartTop + 1.6f), 4.f, 2.2f, CK(KPaint, .3f, .28f, .24f));   // the wiring's channel under it
    Box(S, FVector(PartX - 2.f, PartY - 2.f, PartTop), FVector(326.f, Rear - Thick, PartTop + 2.6f), CK(KPly, .24f, .15f, .085f), 1);
    auto On = [&](float U, float V, float Dn) { const float Sl = U > Xm ? -Pitch : Pitch; return FVector(U, V, RoofZ(U)) + FVector(Sl, 0, -1).GetSafeNormal() * Dn; };
    auto Strip = [&](float Ua, float Ub, float Va, float Vb, float Dn, const FColor& C)   // a flat piece of the ceiling
    { const float Sl = (Ua + Ub) * .5f > Xm ? -Pitch : Pitch; CabinKit::Face(Look, On(Ua, Va, Dn), On(Ub, Va, Dn), On(Ub, Vb, Dn), On(Ua, Vb, Dn), FVector(Sl, 0, -1), C, FVector(1, 0, Sl).GetSafeNormal(), Y); };
    // a sheet of plywood, its own colour; K picks how wild its grain is (0 plain, 1 some, 2 flames), M which piece of it; bTurned: the grain across the slope
    auto PlySheet = [&](float Ua, float Ub, float Va, float Vb, const FColor& C, int32 K, int32 M, bool bTurned = false)
    {
        const float Sl = (Ua + Ub) * .5f > Xm ? -Pitch : Pitch; const FVector Dn = FVector(1, 0, Sl).GetSafeNormal(), A = On(Ua, Va, .2f), Gu = bTurned ? Y : Dn, Gv = bTurned ? Dn : Y;
        CabinKit::Face(Look, A, On(Ub, Va, .2f), On(Ub, Vb, .2f), On(Ua, Vb, .2f), FVector(Sl, 0, -1), C, Gu, Gv, FVector2D(K * 1.2192 + .0015 - FVector::DotProduct(A, Gu) / 100., M * 2.4384 + .0015 - FVector::DotProduct(A, Gv) / 100.));
    };
    const float F0 = Front + Thick, R0 = Rear - Thick; constexpr float Hs = 4.4f, Wl = 545.f;
    const FColor Plum = CK(KPly, .13f, .052f, .04f), Pink = CK(KPly, .29f, .145f, .08f), Honey = CK(KPly, .33f, .185f, .088f);
    // the kitchen's slope: front, then rear of the joint by the middle lamp
    PlySheet(Xm + 1.f, 395.f, F0, JointY, CK(KPly, .29f, .165f, .08f), 0, 3); PlySheet(395.f, SlotX - Hs, F0, JointY, CK(KPly, .31f, .165f, .08f), 0, 5); PlySheet(SlotX + Hs, Wl, F0, JointY, CK(KPly, .3f, .145f, .068f), 1, 7);
    PlySheet(Xm + 1.f, SlotX - Hs, JointY, R0, CK(KPly, .4f, .235f, .115f), 2, 2); PlySheet(SlotX + Hs, SlotX + 17.f, JointY, R0, CK(KPly, .36f, .2f, .1f), 2, 8); PlySheet(SlotX + 17.f, Wl, JointY, R0, Pink, 1, 4);
    PlySheet(Wl, W - Thick, F0, 338.f, Plum, 0, 1); for (int32 I = 0; I < 3; ++I) Strip(Wl + I * 18.f, Wl + (I + 1) * 18.f, 338.f, 466.f, .2f, I == 1 ? CK(KWood, .2f, .16f, .11f) : CK(KWood, .24f, .15f, .085f)); PlySheet(Wl, W - Thick, 466.f, 594.f, CK(KPly, .29f, .155f, .07f), 0, 6); PlySheet(Wl, W - Thick, 594.f, R0, Plum, 0, 9);
    // the fireplace's
    PlySheet(244.f, Xm - 1.f, F0, JointY, CK(KPly, .27f, .145f, .085f), 0, 11); PlySheet(SlotL + Hs, 244.f, F0, JointY, CK(KPly, .28f, .155f, .09f), 0, 12); PlySheet(88.f, SlotL - Hs, F0, JointY, CK(KPly, .37f, .205f, .095f), 2, 13);
    PlySheet(46.f, 88.f, F0, 338.f, CK(KPly, .26f, .165f, .09f), 1, 14); PlySheet(Thick, 46.f, F0, 338.f, CK(KPly, .35f, .165f, .07f), 1, 15); PlySheet(Thick, 88.f, 338.f, JointY - 12.f, CK(KPly, .36f, .22f, .1f), 1, 16, true); PlySheet(Thick, 88.f, JointY - 12.f, R0, CK(KPly, .28f, .165f, .08f), 0, 17, true);
    PlySheet(SlotL, Xm - 1.f, JointY, 619.f, CK(KPly, .31f, .18f, .095f), 1, 18); PlySheet(SlotL, Xm - 1.f, 619.f, R0, Honey, 1, 19); PlySheet(88.f, SlotL, JointY, 619.f, CK(KPly, .28f, .19f, .1f), 1, 20, true); PlySheet(88.f, SlotL, 619.f, R0, CK(KPly, .26f, .17f, .09f), 0, 21, true);
    // the pale lines where the sheets are nailed to the framing
    const FColor Nailed = CK(KPly, .39f, .235f, .125f);
    for (int32 I = 1; I < 8; ++I)
    {
        const float V = F0 - 2.f + I * 61.f; if (I == 4) continue;
        Strip(Xm + 1.f, SlotX - Hs, V - 1.2f, V + 1.2f, .3f, Nailed); if (I > 4) Strip(SlotX + 17.f, 530.f, V - 1.f, V + 1.f, .3f, CK(KPly, .37f, .2f, .11f)); Strip(SlotL + (I > 4 ? 1.f : Hs), Xm - 1.f, V - 1.2f, V + 1.2f, .3f, CK(KPly, .35f, .2f, .115f));
        for (const float U : {318.f, 350.f, 384.f, 452.f, 486.f, 520.f, 226.f, 262.f, 290.f, 110.f, 142.f, 176.f}) Puff(Look, On(U, V + 1.6f * FMath::Sin(U), .4f), FVector(.6f, .6f, .25f), CK(KMetal, .3f, .29f, .27f), 2.f, FQuat::Identity, 8, 4);   // the nails' heads
    }
    // the gaps: both slots, the ridge's ragged seam, the joints
    Strip(SlotX - Hs, SlotX + Hs, F0, R0, .42f, Gap); Strip(SlotL - Hs, SlotL + Hs, F0, JointY, .42f, Gap); Strip(SlotL - .35f, SlotL + .35f, JointY, R0, .42f, Gap);
    for (int32 I = 1; I < 8; ++I) { const float V = F0 - 2.f + I * 61.f; Bar(Look, On(SlotX - Hs - .4f, V, .5f), On(SlotX + Hs + .4f, V, .5f), 3.6f, 1.2f, Edge); if (I < 4) Bar(Look, On(SlotL - Hs - .4f, V, .5f), On(SlotL + Hs + .4f, V, .5f), 3.6f, 1.2f, Edge); }
    for (int32 I = 0; I < 120; ++I)
    {
        const float L = (End - Front - 2.f * Thick) / 120.f, Ya = F0 + I * L, Wd = (I % 10 == 9 ? 2.6f : 1.1f) + .5f * FMath::Abs(FMath::Sin(I * 2.3f)); Strip(Xm - 1.2f - Wd, Xm - 1.2f, Ya, Ya + L, .42f, Gap);
    }
    Strip(Xm, Wl, JointY - .4f, JointY + .4f, .42f, Gap); Strip(Thick, Xm, JointY - .35f, JointY + .35f, .42f, Gap);
    Strip(394.7f, 395.3f, F0, JointY, .42f, Gap); Strip(SlotX + 16.8f, SlotX + 17.2f, JointY, R0, .42f, Gap); Strip(Wl - .4f, Wl + .4f, F0, R0, .42f, Gap); Strip(243.8f, 244.2f, 400.f, 640.f, .42f, Gap); Strip(87.4f, 88.4f, F0, R0, .42f, Gap); Strip(45.5f, 46.4f, F0, 338.f, .42f, Gap);
    Strip(588.f, 596.f, 470.f, 590.f, .42f, Gap);   // (behind the bundle, by the wall)
    // the front sheet's sapwood: one broad pale sweep, two red tongues running out into it from the joint
    auto Sweep = [&](float Ya, float Yb, TFunctionRef<float(float)> Lo, TFunctionRef<float(float)> Hi, float Dn, const FColor& C)
    {
        constexpr int32 N = 36; const FVector Nn(-Pitch, 0, -1), Du = FVector(1, 0, -Pitch).GetSafeNormal(); const FVector2D Off(1.2192 * 4 - FVector::DotProduct(On(SlotX + Hs, 0.f, 0.f), Du) / 100. + .0015, 2.4384 * 7 + .0015 - F0 / 100.);
        for (int32 I = 0; I < N; ++I) { const float Va = FMath::Lerp(Ya, Yb, float(I) / N), Vb = FMath::Lerp(Ya, Yb, float(I + 1) / N); CabinKit::Face(Look, On(Lo(Va), Va, Dn), On(Hi(Va), Va, Dn), On(Hi(Vb), Vb, Dn), On(Lo(Vb), Vb, Dn), Nn, C, Du, Y, Off); }
    };
    const FColor Sap = CK(KPly, .5f, .31f, .135f), Red = CK(KPly, .33f, .155f, .07f);
    Sweep(F0 + 6.f, JointY - .6f, [](float V) { return 458.f + 2.5f * FMath::Sin(V * .03f) + 1.2f * FMath::Sin(V * .11f); }, [](float V) { return 512.f + 5.f * FMath::Sin(V * .022f + 1.f) + 2.f * FMath::Sin(V * .09f); }, .27f, Sap);
    Sweep(372.f, JointY - .6f, [](float V) { return 478.f + 1.5f * FMath::Sin(V * .06f); }, [](float V) { return 478.5f + 1.5f * FMath::Sin(V * .06f) + 6.f * FMath::Pow((V - 372.f) / 125.f, .6f); }, .32f, Red);
    Sweep(410.f, JointY - .6f, [](float V) { return 493.f + 1.2f * FMath::Sin(V * .07f); }, [](float V) { return 493.4f + 1.2f * FMath::Sin(V * .07f) + 4.f * FMath::Pow((V - 410.f) / 87.f, .6f); }, .32f, Red);
    // laid up on the ties: a bundle of thin strips sagging between them, the red fishing rod on it; two laths on the other side
    for (int32 I = 0; I < 15; ++I)
    {
        const int32 Ly = I / 6; const float U = 525.f + (I % 6) * 5.3f + Ly * 2.2f, Zl = PartTop + .7f + Ly * 1.3f, Ya = 316.f + (I * 37) % 23, Yb = 590.f + (I * 29) % 31, Sg = 2.2f + (I * 13) % 5 * .5f; const FColor C = I % 4 == 0 ? CK(KWood, .5f, .33f, .17f) : I % 4 == 1 ? CK(KWood, .4f, .24f, .12f) : I % 4 == 2 ? CK(KWood, .46f, .29f, .14f) : CK(KWood, .3f, .16f, .085f);
        auto At = [&](float V) { const float Sp = V < 338.f ? 0.f : V < 466.f ? FMath::Sin((V - 338.f) / 128.f * PI) : V < 594.f ? FMath::Sin((V - 466.f) / 128.f * PI) : 0.f; return FVector(U + .8f * FMath::Sin(V * .02f + I), V, Zl - Sg * Sp); };
        constexpr int32 N = 18; for (int32 K = 0; K < N; ++K) Bar(Look, At(FMath::Lerp(Ya, Yb, float(K) / N)), At(FMath::Lerp(Ya, Yb, float(K + 1) / N)), 4.4f, 1.1f, C);
    }
    Rod(Look, FVector(526.f, 596.f, PartTop + 5.f), FVector(523.f, 384.f, PartTop + 5.4f), .35f, .75f, CK(KPaint, .4f, .035f, .02f), 8); Rod(Look, FVector(523.f, 384.f, PartTop + 5.4f), FVector(522.6f, 346.f, PartTop + 5.4f), 1.3f, 1.4f, CK(KPaint, .015f, .014f, .014f), 10); Puff(Look, FVector(518.f, 364.f, PartTop + 2.6f), FVector(2.4f, 3.f, 3.f), CK(KMetal, .2f, .03f, .03f), 2.2f, FQuat::Identity, 14, 9);
    for (int32 I = 0; I < 4; ++I) Bar(Look, FVector(60.f + I * 2.6f, I < 2 ? 282.f + I * 40.f : 326.f, PartTop + .8f + (I % 2)), FVector(57.f + I * 2.4f, I < 2 ? 463.f : 366.f + I * 14.f, PartTop + .8f + (I % 2)), 2.5f, 1.2f, I % 2 ? CK(KWood, .42f, .27f, .13f) : CK(KWood, .52f, .35f, .18f));
    // the flue's rough hole, and the stopped end of an older one over the stool
    Strip(212.f, 240.f, 496.f, 519.f, .5f, Gap); Rod(Look, FVector(104.f, 532.f, RoofZ(104.f) - 9.f), FVector(104.f, 532.f, RoofZ(104.f)), 7.f, 7.f, CK(KPaint, .012f, .011f, .011f), 16);
}

void ACabinSetting::BuildPorches(FMapSurf& S, FMapSurf& Look, FMapSurf& Block)
{
    const FVector Up(0, 0, 1);
    // ---- the decks: boards front to rear, a gap between them, a painted rim, blue legs on piers
    auto Boards = [&](float Xa, float Xb, float Ya, float Yb)
    {
        for (float U = Xa; U < Xb - 1.f; U += 14.4f) Box(Look, FVector(U + .4f, Ya, -3.8f), FVector(FMath::Min(U + 14.f, Xb), Yb, 0.f), Deck, 1);
        Box(Block, FVector(Xa, Ya, -5.f), FVector(Xb, Yb, 0.f), Deck);   // (one flat floor for his feet)
        CabinKit::Face(Look, FVector(Xa, Ya, -5.f), FVector(Xb, Ya, -5.f), FVector(Xb, Yb, -5.f), FVector(Xa, Yb, -5.f), Up, CK(KPaint, .006f, .005f, .004f), FVector::ForwardVector, FVector::RightVector);
        for (float V = Ya + 6.f; V < Yb; V += 60.f) Box(Look, FVector(Xa + 4.f, V - 2.f, -22.f), FVector(Xb - 4.f, V + 2.f, -5.f), Joist, 0);
    };
    Boards(0.f, W, 0.f, Front - 2.f);
    Boards(Bay + 2.f, W, Rear + 2.f, End);
    for (const FVector4f& B : {FVector4f(0, -1.6f, W, -1.6f), FVector4f(-1.6f, 0, -1.6f, Front), FVector4f(W + 1.6f, 0, W + 1.6f, Front), FVector4f(Bay, End + 1.6f, W, End + 1.6f), FVector4f(W + 1.6f, Rear, W + 1.6f, End)})
        Bar(S, FVector(B.X, B.Y, -14.f), FVector(B.Z, B.W, -14.f), 3.6f, 20.f, BlueWood);
    auto Leg = [&](float U, float V)
    {
        const float G = GroundZ(U, V);
        Box(S, FVector(U - 4.5f, V - 4.5f, G + 6.f), FVector(U + 4.5f, V + 4.5f, -5.f), BlueWood, 2);
        Box(S, FVector(U - 13.f, V - 13.f, G - 20.f), FVector(U + 13.f, V + 13.f, G + 10.f), Pier);
    };
    for (const float U : {6.f, 122.f, 242.f, 368.f, 488.f, 604.f}) Leg(U, 6.f);
    for (const float U : {6.f, 305.f, 604.f}) Leg(U, 124.f);
    for (const FVector2D& L : {FVector2D(602, 968), FVector2D(602, 850), FVector2D(480, 968), FVector2D(320, 968)}) Leg(L.X, L.Y);

    // ---- the front: posts, the beam, the lattice band and the studs over it, the lattice rails
    constexpr float Pw = 4.5f, BeamZ = 208.f, BandTop = 256.f;
    for (const float U : {5.f, 195.f, 236.f, 374.f, 415.f, 605.f}) Box(S, FVector(U - Pw, 1.f, 0.f), FVector(U + Pw, 10.f, BeamZ), BlueWood, 2);
    for (const float U : {5.f, 605.f})
    {
        Box(S, FVector(U - Pw, 118.f, 0.f), FVector(U + Pw, 127.f, Plate - 6.f), BlueWood, 2);
        Bar(Look, FVector(U, -38.f, BeamZ + 7.f), FVector(U, Front, BeamZ + 7.f), 8.8f, 14.f, BlueWood);
    }
    Box(Look, FVector(-8.f, 0.f, BeamZ), FVector(W + 8.f, 11.f, BeamZ + 9.f), BlueWood, 0);
    for (float U = 61.f; U < W; U += 61.f) Box(Look, FVector(U - 4.f, 3.f, BeamZ + 9.f), FVector(U + 4.f, 10.f, RoofZ(U) - 4.f), BlueWood, 2);
    // A lattice in the plane Y = V (X = V when bSide) from A to B, Z0 up to Top(along): two layers of slats crossing, cut to it.
    auto Lattice = [&](bool bSide, float V, float A, float B, float Z0, TFunctionRef<float(float)> Top, float Step)
    {
        for (const float Sg : {-1.f, 1.f})
            for (float C = -(B - A) - 200.f; C < (B - A) + 200.f; C += Step)
            {
                auto Zat = [&](float U) { return Z0 + Sg * (U - A) + C; };
                float U0 = 1e9f, U1 = -1e9f;
                for (float U = A; U <= B + .01f; U += 1.5f) if (Zat(U) >= Z0 && Zat(U) <= Top(U)) { U0 = FMath::Min(U0, U); U1 = FMath::Max(U1, U); }
                if (U1 - U0 < 3.f) continue;
                const float O = V + Sg * .5f;
                auto P = [&](float U) { return bSide ? FVector(O, U, Zat(U)) : FVector(U, O, Zat(U)); };
                const FVector Across = bSide ? FVector::ForwardVector : FVector::RightVector;   // (the slat's thin way)
                Bar(Look, P(U0), P(U1), 3.7f, .9f, BlueWood, Across);
            }
    };
    Lattice(false, 1.2f, 8.f, W - 8.f, BeamZ + 9.f, [](float U) { return FMath::Min(BandTop, RoofZ(U) - 12.f); }, 15.5f);
    auto Rail = [&](bool bSide, float V, float A, float B)
    {
        auto P = [&](float U, float Z) { return bSide ? FVector(V, U, Z) : FVector(U, V, Z); };
        Lattice(bSide, V, A, B, 10.f, [](float) { return 72.f; }, 15.5f);
        Bar(Look, P(A, 9.f), P(B, 9.f), 4.f, 5.f, BlueWood);
        Bar(S, P(A, 74.f), P(B, 74.f), 6.f, 5.f, BlueWood);
        Bar(S, P(A - 3.f, 99.f), P(B + 3.f, 99.f), 14.f, 3.8f, CK(KWood, .24f, .27f, .28f));
        for (const float U : {A + 2.f, B - 2.f}) Bar(Look, P(U, 8.f), P(U, 74.f), 4.f, 4.f, BlueWood);
        Bar(Block, P(A, 40.f), P(B, 40.f), 2.f, 64.f, BlueWood);
    };
    Rail(false, 5.f, 9.5f, 190.5f);
    Rail(false, 5.f, 199.5f, 231.5f);
    Rail(false, 5.f, 378.5f, 410.5f);
    Rail(false, 5.f, 419.5f, 600.5f);
    for (const float U : {5.f, 605.f}) { Rail(true, U, 10.f, 118.f); Rail(true, U, 127.f, Front - 3.f); }

    // ---- the steps: open plank treads on cut stringers
    auto Treads = [&](float Xa, float Xb, float Y0, float Dir, int32 N, float Rise, float Run)
    {
        for (int32 I = 1; I <= N; ++I)
        {
            const float V = Y0 + Dir * (Run * I - Run * .45f), Zt = -Rise * I;
            Box(S, FVector(Xa, V - 13.f, Zt - 4.2f), FVector(Xb, V - .5f, Zt), Tread, 0);
            Box(S, FVector(Xa, V + .5f, Zt - 4.2f), FVector(Xb, V + 13.f, Zt), Tread, 0);
            for (const float T : {.06f, .5f, .94f}) Box(Look, FVector(FMath::Lerp(Xa, Xb, T) - 2.f, V - 12.f, Zt - Rise - 6.f), FVector(FMath::Lerp(Xa, Xb, T) + 2.f, V + 12.f, Zt - 4.2f), Tread, 2);
        }
    };
    Treads(242.f, 368.f, 0.f, -1.f, 7, -FrontGround / 8.f, 27.f);
    Bar(S, FVector(372.f, 4.f, 92.f), FVector(372.f, -192.f, -43.f), 14.f, 4.f, Tread);   // the front's one sloping rail
    Box(S, FVector(367.f, -196.f, GroundZ(372.f, -190.f) - 5.f), FVector(377.f, -187.f, -42.f), Tread, 2);

    // ---- the rear porch: its post and eave beam, the baluster rail, four wide open treads
    Box(S, FVector(597.f, 963.f, 0.f), FVector(606.f, 972.f, RoofZ(601.f) - 14.f), BlueWood, 2);
    Bar(Look, FVector(601.f, Rear, RoofZ(601.f) - 13.f), FVector(601.f, End + Gable - 3.f, RoofZ(601.f) - 13.f), 8.8f, 18.f, BlueWood);
    auto Balusters = [&](const FVector& A, const FVector& B)
    {
        const int32 N = FMath::RoundToInt(static_cast<float>((B - A).Size()) / 15.f);
        Bar(S, A + Up * 90.f, B + Up * 90.f, 9.f, 4.f, BlueWood);
        Bar(Look, A + Up * 84.f, B + Up * 84.f, 4.f, 8.f, BlueWood);
        Bar(Block, A + Up * 40.f, B + Up * 40.f, 2.f, 80.f, BlueWood);
        for (int32 I = 0; I <= N; ++I) { const FVector P = FMath::Lerp(A, B, double(I) / N); Bar(Look, P - Up * 14.f, P + Up * 86.f, 4.f, 4.f, BlueWood); }
    };
    Balusters(FVector(605.f, Rear + 6.f, 0), FVector(605.f, 960.f, 0));
    Balusters(FVector(596.f, 971.f, 0), FVector(486.f, 971.f, 0));
    Treads(308.f, 478.f, End, 1.f, 3, -RearGround / 4.f, 28.f);
    Box(S, FVector(478.f, 966.f, -60.f), FVector(487.f, 975.f, 92.f), BlueWood, 2);
    Box(S, FVector(478.f, 1050.f, GroundZ(482.f, 1054.f) - 5.f), FVector(487.f, 1059.f, 36.f), BlueWood, 2);
    Bar(S, FVector(482.5f, 964.f, 93.f), FVector(482.5f, 1066.f, 34.f), 14.f, 4.f, CK(KWood, .27f, .2f, .15f));
}

// (2026-12-14, the user: "add a lot of stuff underneath the cabin, an upturned rowboat under the front porch to the side of the
// stairs but tucked in fully under the cabin, planks and boards and various things making it largely not possible to walk under
// the cabin") Under the front porch, left of the steps, the rowboat keel up; round every open edge boards and sheets leaning in,
// lumber stacked, block, cans, a tarp; a hidden wall just inside the edge so he cannot get in among it.
void ACabinSetting::BuildUnder(FMapSurf& S, FMapSurf& Look, FMapSurf& Block)
{
    FRandomStream R(1214);
    const FColor Hull = CK(KPaint, .3f, .36f, .31f), HullLow = CK(KPaint, .16f, .2f, .17f), Keel = CK(KWood, .12f, .09f, .06f), Gunwale = CK(KWood, .2f, .14f, .09f);
    const FColor Lumber = CK(KWood, .3f, .22f, .14f), LumberOld = CK(KWood, .17f, .14f, .11f), Weathered = CK(KWood, .2f, .19f, .17f), PlyOld = CK(KWood, .23f, .17f, .1f);
    const FColor Cinder = CK(KPaint, .26f, .25f, .23f), Tarp = CK(KCloth, .05f, .1f, .2f), Rust = CK(KMetal, .2f, .1f, .055f), Bucket = CK(KPaint, .35f, .33f, .3f), Red = CK(KPaint, .3f, .05f, .03f);
    auto G = [](float X, float Y) { return GroundZ(X, Y); };

    // ---- the rowboat, keel up, along the porch from the closed side to the steps
    {
        constexpr float Cx = 124.f, Cy = 158.f, L = 206.f, B = 52.f, Dp = 44.f; constexpr int32 Nu = 28, Nv = 16;
        auto Half = [&](float U) { return U > 0.f ? B * FMath::Sqrt(FMath::Max(0.f, 1.f - U * U * .985f)) : B * (1.f - .3f * U * U); };
        auto Deep = [&](float U) { return Dp * (U > 0.f ? 1.f - .3f * U * U : 1.f - .12f * U * U); };
        auto Lift = [&](float U) { return 3.f + (U > 0.f ? 14.f : 6.f) * U * U; };
        auto P = [&](float U, float V)
        {
            const float X = Cx - U * L * .5f, Y = Cy + V * Half(U);   // (the bow toward the closed side, the transom by the steps)
            return FVector(X, Y, G(X, Cy) + Lift(U) + Deep(U) * (1.f - FMath::Pow(FMath::Abs(V), 2.2f)));
        };
        TArray<int32> Id; Id.SetNum((Nu + 1) * (Nv + 1));
        for (int32 I = 0; I <= Nu; ++I) for (int32 J = 0; J <= Nv; ++J)
        {
            const float U = -1.f + 2.f * I / Nu, V = -1.f + 2.f * J / Nv, E = .01f;
            const FVector A = P(U, V), Du = P(FMath::Min(U + E, 1.f), V) - P(FMath::Max(U - E, -1.f), V), Dv = P(U, FMath::Min(V + E, 1.f)) - P(U, FMath::Max(V - E, -1.f));
            FVector N = FVector::CrossProduct(Du, Dv).GetSafeNormal(); const FVector Out = A - FVector(A.X, Cy, G(A.X, Cy)); if (FVector::DotProduct(N, Out) < 0.f) N = -N;
            if (N.IsNearlyZero()) N = FVector(-1, 0, 0);
            const float Waterline = FMath::Abs(V) > .82f ? 1.f : 0.f;
            Id[I * (Nv + 1) + J] = S.Vert(A, N, FVector2D(A.X, A.Y + A.Z) / 100.f, Waterline > .5f ? HullLow : Hull);
        }
        for (int32 I = 0; I < Nu; ++I) for (int32 J = 0; J < Nv; ++J)
        {
            const int32 A = Id[I * (Nv + 1) + J], Bq = Id[(I + 1) * (Nv + 1) + J], C = Id[(I + 1) * (Nv + 1) + J + 1], D = Id[I * (Nv + 1) + J + 1];
            const FVector Mid = (S.V[A] + S.V[C]) * .5f, Out = Mid - FVector(Mid.X, Cy, G(Mid.X, Cy));
            S.TriFacing(A, Bq, C, Out); S.TriFacing(A, C, D, Out);
        }
        // the transom, flat, by the steps
        for (int32 J = 0; J < Nv; ++J)
        {
            const float V0 = -1.f + 2.f * J / Nv, V1 = -1.f + 2.f * (J + 1) / Nv; const FVector A = P(-1.f, V0), Bq = P(-1.f, V1);
            CabinKit::Face(S, A, Bq, FVector(Bq.X, Bq.Y, G(Bq.X, Cy) + Lift(-1.f) - 2.f), FVector(A.X, A.Y, G(A.X, Cy) + Lift(-1.f) - 2.f), FVector(1, 0, 0), Hull, FVector::RightVector, FVector::UpVector);
        }
        // the keel, the rubbing strakes along both gunwales, the painted name board left blank
        TArray<FVector> KeelLine, Left, Right;
        for (int32 I = 0; I <= 20; ++I) { const float U = -1.f + 2.f * I / 20.f; KeelLine.Add(P(U, 0.f) + FVector(0, 0, 1.6f)); Left.Add(P(U, -1.f) + FVector(0, -1.2f, 1.f)); Right.Add(P(U, 1.f) + FVector(0, 1.2f, 1.f)); }
        for (int32 I = 0; I + 1 < KeelLine.Num(); ++I) { Bar(S, KeelLine[I], KeelLine[I + 1], 4.f, 3.f, Keel); Bar(Look, Left[I], Left[I + 1], 2.6f, 3.2f, Gunwale); Bar(Look, Right[I], Right[I + 1], 2.6f, 3.2f, Gunwale); }
        // its two oars lying beside it, a coil of rope on the ground at the bow
        for (const float Oy : {222.f, 230.f})
        {
            const float Zo = G(130.f, Oy) + 2.5f; Rod(Look, FVector(40.f, Oy, Zo), FVector(196.f, Oy + 2.f, Zo + 1.f), 2.f, 2.f, Gunwale, 8);
            Bar(Look, FVector(196.f, Oy + 2.f, Zo + .6f), FVector(236.f, Oy + 3.f, Zo + .6f), 13.f, 1.6f, Gunwale);
        }
        for (int32 K = 0; K < 4; ++K) Rod(Look, FVector(14.f, 120.f + K * 3.f, G(14.f, 120.f) + 1.5f + K * 1.8f), FVector(15.f, 121.f + K * 3.f, G(14.f, 120.f) + 2.2f + K * 1.8f), 9.f - K, 9.f - K, CK(KCloth, .3f, .26f, .18f), 14, false);
    }

    // ---- under the porch right of the steps: a door lying on block, a stack of decking, cans, a red gas can
    {
        for (const FVector2D& C : {FVector2D(410.f, 60.f), FVector2D(570.f, 60.f), FVector2D(410.f, 200.f), FVector2D(570.f, 200.f)})
            Box(S, FVector(C.X - 20.f, C.Y - 10.f, G(C.X, C.Y) - 2.f), FVector(C.X + 20.f, C.Y + 10.f, G(C.X, C.Y) + 19.f), Cinder, 0);
        const float Zd = FMath::Max(G(410.f, 60.f), G(570.f, 200.f)) + 19.f;
        Box(S, FVector(388.f, 40.f, Zd), FVector(592.f, 122.f, Zd + 4.f), CK(KPaint, .4f, .38f, .33f), 0);   // an old door
        for (int32 L = 0; L < 5; ++L) for (int32 I = 0; I < 6; ++I)
        {
            const float Y0 = 136.f + I * 15.f + R.FRandRange(-1.f, 1.f), Z0 = Zd + 4.f + L * 4.2f;
            if (L < 4 || I % 2) Bar(S, FVector(392.f + R.FRandRange(-4.f, 4.f), Y0, Z0 + 2.f), FVector(598.f + R.FRandRange(-6.f, 0.f), Y0 + R.FRandRange(-2.f, 2.f), Z0 + 2.f), 14.f, 3.8f, L % 2 ? Lumber : LumberOld);
        }
        for (const FVector& C : {FVector(380.f, 24.f, 0.f), FVector(396.f, 30.f, 1.f), FVector(600.f, 30.f, 2.f)})
        {
            const float Z0 = G(C.X, C.Y); if (C.Z < 1.5f) Rod(S, FVector(C.X, C.Y, Z0), FVector(C.X, C.Y, Z0 + 19.f), 8.5f, 8.5f, C.Z > .5f ? Rust : Bucket, 14);
            else Box(S, FVector(C.X - 14.f, C.Y - 8.f, Z0), FVector(C.X + 1.f, C.Y + 8.f, Z0 + 26.f), Red, 2);
        }
    }

    // ---- under the house: lumber on stickers, sheets of ply leaned on the piers, a tarp over something, block, firewood
    for (int32 L = 0; L < 4; ++L) for (int32 I = 0; I < 7; ++I)
    {
        const float X0 = 330.f + I * 16.f, Z0 = G(400.f, 420.f) + 6.f + L * 5.f;
        Bar(S, FVector(X0 + R.FRandRange(-2.f, 2.f), 262.f + R.FRandRange(0.f, 12.f), Z0 + 2.f), FVector(X0 + R.FRandRange(-2.f, 2.f), 600.f - R.FRandRange(0.f, 30.f), Z0 + 2.f + R.FRandRange(-1.f, 1.f)), 14.f, 3.8f, (I + L) % 3 ? Lumber : LumberOld);
        if (I == 0) for (const float Ys : {300.f, 440.f, 560.f}) Bar(S, FVector(324.f, Ys, Z0 - 1.f), FVector(446.f, Ys, Z0 - 1.f), 4.f, 2.f, Weathered);
    }
    Puff(S, FVector(160.f, 420.f, G(160.f, 420.f) + 22.f), FVector(85.f, 70.f, 34.f), Tarp, 3.f);   // a blue tarp over a mower, say
    for (int32 I = 0; I < 16; ++I)
    {
        const float X = R.FRandRange(60.f, 260.f), Y = R.FRandRange(620.f, 900.f), Rr = R.FRandRange(10.f, 17.f), Zg = G(X, Y);
        const float Hh = R.FRandRange(28.f, 40.f); if (Zg + Hh > -26.f) continue;
        Rod(S, FVector(X, Y, Zg), FVector(X, Y, Zg + Hh), Rr, Rr, CK(KWood, .3f, .22f, .13f), 12);   // firewood rounds stood on end
    }
    for (int32 I = 0; I < 10; ++I)
    {
        const float X = R.FRandRange(420.f, 590.f), Y = R.FRandRange(620.f, 940.f), Zg = G(X, Y);
        if (I % 3 == 0) Rod(S, FVector(X, Y, Zg), FVector(X, Y, Zg + 24.f), 10.f, 12.f, I % 2 ? Bucket : Rust, 14);
        else Box(S, FVector(X - 20.f, Y - 10.f, Zg - 2.f), FVector(X + 20.f, Y + 10.f, Zg + 19.f), Cinder, 0);
    }

    // a stack of old plywood sheets, three tires, a wooden ladder lying along the middle, boards leaned on the middle piers
    {
        const float Zp = G(160.f, 640.f);
        for (int32 K = 0; K < 6; ++K) { const float Dx = R.FRandRange(-6.f, 6.f), Dy = R.FRandRange(-8.f, 8.f); Box(S, FVector(100.f + Dx, 520.f + Dy, Zp + K * 1.9f), FVector(222.f + Dx, 764.f + Dy, Zp + K * 1.9f + 1.8f), K % 2 ? PlyOld : LumberOld, 1); }
        for (int32 K = 0; K < 3; ++K) { const FVector Tc(520.f + K * 4.f, 330.f - K * 3.f, G(520.f, 330.f) + K * 19.f); Rod(S, Tc, Tc + FVector(0, 0, 18.f), 32.f, 32.f, CK(KPaint, .025f, .025f, .028f), 20); }
        const float Zl = G(300.f, 700.f) + 4.f;
        for (const float Xr : {282.f, 318.f}) Bar(S, FVector(Xr, 420.f, Zl), FVector(Xr, 900.f, Zl + 3.f), 4.f, 6.f, LumberOld);
        for (float Yr = 440.f; Yr < 890.f; Yr += 30.f) Rod(S, FVector(282.f, Yr, Zl + 1.5f), FVector(318.f, Yr, Zl + 1.5f), 1.8f, 1.8f, LumberOld, 6);
        for (int32 I = 0; I < 14; ++I)
        {
            const float Y = 280.f + I * 48.f + R.FRandRange(-8.f, 8.f), Gz = G(250.f, Y);
            Bar(S, FVector(240.f + R.FRandRange(-10.f, 10.f), Y, Gz - 1.f), FVector(262.f, Y + R.FRandRange(-5.f, 5.f), -28.f), R.FRandRange(2.f, 4.f), R.FRandRange(14.f, 28.f), I % 3 ? Weathered : PlyOld, FVector(1, 0, 0));
        }
    }

    // ---- round every open edge: planks, boards and sheets leaned in against the underside, close, few gaps
    auto Leaners = [&](bool bAlongY, float Edge, float In, float A, float Bd)
    {
        float U = A;
        while (U < Bd)
        {
            const float Wd = R.FRandRange(14.f, 30.f), Th = R.FRandRange(1.8f, 4.f), Gap = R.FRandRange(-4.f, 6.f);
            const float Mid = U + Wd * .5f, Gz = bAlongY ? G(Edge, Mid) : G(Mid, Edge), Top = -24.f - R.FRandRange(0.f, 8.f), Out = R.FRandRange(4.f, 12.f), Lean = R.FRandRange(18.f, 40.f);
            const FVector Foot = bAlongY ? FVector(Edge + In * Out, Mid, Gz - 2.f) : FVector(Mid, Edge + In * Out, Gz - 2.f);
            const FVector Head = bAlongY ? FVector(Edge + In * (Out + Lean), Mid + R.FRandRange(-6.f, 6.f), Top) : FVector(Mid + R.FRandRange(-6.f, 6.f), Edge + In * (Out + Lean), Top);
            const FColor Col = R.FRand() < .25f ? PlyOld : R.FRand() < .5f ? Weathered : LumberOld;
            if (Top > Gz + 25.f) Bar(Look, Foot, Head, Th, Wd, Col, bAlongY ? FVector(1, 0, 0) : FVector(0, 1, 0));
            U += Wd + FMath::Max(Gap, 0.f);
        }
    };
    Leaners(true, 0.f, 1.f, 250.f, 975.f);            // the closed side
    Leaners(true, W, -1.f, 250.f, Rear);              // the long plain side, under its skirt
    Leaners(true, W, -1.f, Rear + 10.f, 960.f);       // the rear porch's side
    Leaners(false, End, -1.f, 10.f, Bay - 10.f);      // the bay's end
    Leaners(true, 0.f, 1.f, 8.f, 244.f);              // (the porch's closed side)
    Leaners(false, 0.f, 1.f, 380.f, 600.f);           // the porch front right of the steps, in front of the door and decking
    Leaners(true, W, -1.f, 10.f, 236.f);              // the porch's open side
    // the porch front left of the steps: only a few, the boat behind them
    for (const float X : {18.f, 64.f, 214.f}) { const float Gz = G(X, 4.f); Bar(Look, FVector(X, 6.f, Gz - 2.f), FVector(X + 4.f, 34.f, -26.f), 2.5f, 22.f, X > 100.f ? PlyOld : Weathered, FVector(0, 1, 0)); }

    // ---- the hidden wall just inside the edge: he cannot get in under it (the steps' and the decks' undersides above it)
    const float Lo = -200.f, Hi = -6.f;
    Box(Block, FVector(2.f, 2.f, Lo), FVector(W - 2.f, 4.f, Hi), Weathered, 0);
    Box(Block, FVector(2.f, End - 4.f, Lo), FVector(W - 2.f, End - 2.f, Hi), Weathered, 0);
    Box(Block, FVector(2.f, 2.f, Lo), FVector(4.f, End - 2.f, Hi), Weathered, 1);
    Box(Block, FVector(W - 4.f, 2.f, Lo), FVector(W - 2.f, End - 2.f, Hi), Weathered, 1);
}
