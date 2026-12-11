// The night city's dressing (Claude, 2026-12-10; the user's look pass after the sewer's S3: "I'd like the city to look much more
// jazzy (especially jazz street) and I'd like night city to look more run down, more worn bricks, graffiti here and there, maybe
// some steaming vents like there are in NYC, and overall I want more city dressing ... we still need the autumnal city trees
// too. The shop district and jazz street need their neon signs too."). After the user's reference stills of a wet neon jazz
// street and a run-down rooftop: neon signs (words in a stroke alphabet, a saxophone, a coffee cup, a cocktail glass, notes)
// on N2 and N4 with their coloured light; autumn maples in iron tree pits down the sidewalks; graffiti tags (ambientCG's CC0
// GraffitiSet001) on shutters, alley walls and the viaduct's piers; steam out of manholes and two striped steam stacks; cafe
// tables, benches, planters, wall lanterns, window air conditioners, drainpipes and bin bags.
//
// Neon tubes go on their own mesh (M_CityNeon, unlit), the maple leaves on theirs (M_CityLeaf: CC0 LeafSet028 leaves on
// cluster cards), the tags on theirs (M_CityGraffiti); the rest is M_CityStreet. Nothing here changes the lots, the routes or
// the climbs: tables, benches, planters, bins and the tree trunks are solid; leaves, neon and tags are not.
#include "CitySetting.h"
#include "FeyMesh.h"
#include "FeySpores.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

using namespace City;

namespace
{
    enum EDrKind : uint8 { DrAsphalt, DrSlab, DrBrick, DrStone, DrMetal, DrWindow, DrGlow, DrPaint, DrCard, DrRender };
    FColor DrK(EDrKind Kind, float R, float G, float B)
    {
        return FColor(uint8(FMath::Clamp(R, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(G, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(B, 0.f, 1.f) * 255.f + .5f), uint8(12 + 25 * Kind));
    }
    const FColor DrIron = DrK(DrMetal, .05f, .055f, .06f), DrBoard = DrK(DrPaint, .03f, .03f, .035f), DrWood = DrK(DrCard, .32f, .2f, .12f);
    const FColor DrBark = DrK(DrCard, .07f, .055f, .045f), DrBag = DrK(DrMetal, .015f, .015f, .02f), DrConcrete = DrK(DrRender, .45f, .43f, .4f);
    const FColor DrLantern = DrK(DrGlow, 1.f, .7f, .38f), DrBeige = DrK(DrMetal, .55f, .52f, .45f);

    void DrBlock(FMapSurf& S, const FVector& A, const FVector& B, const FColor& Col) { S.Box((A + B) * .5f, (B - A).GetAbs() * .5f, 0.f, Col); }
    void DrCan(FMapSurf& S, const FVector& Foot, float R, float H, int32 Segs, const FColor& Col)
    {
        const FVector2D Prof[] = {{0.f, H}, {R, H}, {R, 0.f}};
        S.Lathe(Foot, Prof, Segs, Col);
    }
    void DrBar(FMapSurf& S, const FVector& A, const FVector& B, float W, const FColor& Col)
    {
        const FVector D = B - A; const float L = static_cast<float>(D.Size());
        if (L < .5f) return;
        const FVector X = D / L;
        const FVector Y = (FMath::Abs(X.Z) > .95f ? FVector::RightVector : FVector::CrossProduct(FVector::UpVector, X)).GetSafeNormal();
        const FVector Z = FVector::CrossProduct(X, Y);
        const FVector C = (A + B) * .5f; const float H = W * .5f;
        auto P = [&](float U, float V, float Wd) { return C + X * (U * (L * .5f + H)) + Y * (V * H) + Z * (Wd * H); };   // (overlapping at the joints)
        S.Face(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z, Col);
        S.Face(P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), P(1, -1, -1), -Z, Col);
        S.Face(P(-1, 1, -1), P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), Y, Col);
        S.Face(P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1), -Y, Col);
        S.Face(P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), P(1, -1, 1), X, Col);
        S.Face(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1), -X, Col);
    }

    // The neon alphabet: each letter strokes on a 4 x 6 grid (x right, y up), "|" between strokes.
    const TCHAR* DrGlyph(TCHAR C)
    {
        switch (FChar::ToUpper(C))
        {
        case 'A': return TEXT("0,0 0,4 2,6 4,4 4,0|0,3 4,3");
        case 'B': return TEXT("0,0 0,6 3,6 4,5 4,4 3,3 0,3|3,3 4,2 4,1 3,0 0,0");
        case 'C': return TEXT("4,5 3,6 1,6 0,5 0,1 1,0 3,0 4,1");
        case 'D': return TEXT("0,0 0,6 2,6 4,4 4,2 2,0 0,0");
        case 'E': return TEXT("4,6 0,6 0,0 4,0|0,3 3,3");
        case 'F': return TEXT("4,6 0,6 0,0|0,3 3,3");
        case 'G': return TEXT("4,5 3,6 1,6 0,5 0,1 1,0 3,0 4,1 4,3 2,3");
        case 'H': return TEXT("0,0 0,6|4,0 4,6|0,3 4,3");
        case 'I': return TEXT("1,6 3,6|2,6 2,0|1,0 3,0");
        case 'J': return TEXT("1,6 4,6|3,6 3,1 2,0 1,0 0,1");
        case 'K': return TEXT("0,0 0,6|4,6 0,2|1,3 4,0");
        case 'L': return TEXT("0,6 0,0 4,0");
        case 'M': return TEXT("0,0 0,6 2,3 4,6 4,0");
        case 'N': return TEXT("0,0 0,6 4,0 4,6");
        case 'O': return TEXT("1,0 0,1 0,5 1,6 3,6 4,5 4,1 3,0 1,0");
        case 'P': return TEXT("0,0 0,6 3,6 4,5 4,4 3,3 0,3");
        case 'Q': return TEXT("1,0 0,1 0,5 1,6 3,6 4,5 4,1 3,0 1,0|2,2 4,0");
        case 'R': return TEXT("0,0 0,6 3,6 4,5 4,4 3,3 0,3|2,3 4,0");
        case 'S': return TEXT("4,5 3,6 1,6 0,5 0,4 1,3 3,3 4,2 4,1 3,0 1,0 0,1");
        case 'T': return TEXT("0,6 4,6|2,6 2,0");
        case 'U': return TEXT("0,6 0,1 1,0 3,0 4,1 4,6");
        case 'V': return TEXT("0,6 2,0 4,6");
        case 'W': return TEXT("0,6 1,0 2,3 3,0 4,6");
        case 'X': return TEXT("0,0 4,6|0,6 4,0");
        case 'Y': return TEXT("0,6 2,3 4,6|2,3 2,0");
        case 'Z': return TEXT("0,6 4,6 0,0 4,0");
        case '\'': return TEXT("2,6 1.6,4.8");
        default: return TEXT("");
        }
    }
    // Pictures in neon, on a 10 x 10 grid.
    const TCHAR* DrPicture(int32 Which)
    {
        switch (Which)
        {
        case 0:   // a saxophone: the mouthpiece and crook, the body down and round into the flared bell; its keys
            return TEXT("2.2,9.6 3.2,9.9 4.3,9.2 5,8.2 5,3.2 4.6,1.8 3.6,1 2.4,1.1 1.6,2 1.2,3.4|5.8,8.2 5.8,3.1 5.3,1.3 4,.3 2.3,.4 1.2,1.3 .6,2.6 .4,3.8|.4,3.8 1.2,3.4|"
                        "5.9,7.3 6.6,7.3|5.9,6.2 6.6,6.2|5.9,5.1 6.6,5.1|5.9,4 6.6,4|8,8.6 8,6.3|8,8.6 9.2,9|7.4,6.4 8,6.3|9,7.4 9.6,7.2");
        case 1:   // a cup of coffee on its saucer, steam rising
            return TEXT("1,6.5 1.6,1.6 5.6,1.6 6.2,6.5 1,6.5|6.1,5.6 7.6,5.4 7.8,4.2 7,3.2 5.8,3.1|0,1 7.4,1|2.6,7.4 3.1,8.3 2.6,9.2 3.1,10|4.2,7.4 4.7,8.3 4.2,9.2 4.7,10");
        case 2:   // a cocktail glass with its olive on a pick
            return TEXT("0,8.6 7,8.6 3.5,4.6 0,8.6|3.5,4.6 3.5,.8|1.6,.8 5.4,.8|4.4,6.6 6.2,9.8|4.2,6.9 4.9,7.4 4.6,6.4 4.2,6.9");
        default:  // two notes beamed
            return TEXT(".4,1.6 1.2,2.4 2.2,1.8 1.4,1 .4,1.6|2.2,1.8 2.2,8.2|5.4,2.6 6.2,3.4 7.2,2.8 6.4,2 5.4,2.6|7.2,2.8 7.2,9.2|2.2,8.2 7.2,9.2|2.2,7.2 7.2,8.2");
        }
    }
    // Strokes "x,y x,y|x,y ..." as tubes: Origin the drawing's bottom left, Right and Up its axes in cm a grid unit.
    int32 DrStrokes(FMapSurf& Neon, const TCHAR* Code, const FVector& Origin, const FVector& Right, const FVector& Up, float Tube, const FColor& Col)
    {
        int32 Segs = 0;
        TArray<FString> Lines; FString(Code).ParseIntoArray(Lines, TEXT("|"));
        for (const FString& Line : Lines)
        {
            TArray<FString> Pts; Line.ParseIntoArrayWS(Pts);
            FVector Prev; bool bHave = false;
            for (const FString& Pt : Pts)
            {
                FString Xs, Ys; if (!Pt.Split(TEXT(","), &Xs, &Ys)) continue;
                const FVector P = Origin + Right * FCString::Atof(*Xs) + Up * FCString::Atof(*Ys);
                if (bHave) { DrBar(Neon, Prev, P, Tube, Col); ++Segs; }
                Prev = P; bHave = true;
            }
        }
        return Segs;
    }
    // A word: letters LH tall from Origin (its bottom left), along Right (unit), Up (unit).
    float DrWordWidth(const FString& Word, float LH) { return Word.Len() * LH * (4.f / 6.f) + (Word.Len() - 1) * LH * .3f; }
    void DrWord(FMapSurf& Neon, const FString& Text, const FVector& Origin, const FVector& Right, const FVector& Up, float LH, const FColor& Col)
    {
        const float U = LH / 6.f;
        float X = 0.f;
        for (const TCHAR C : Text)
        {
            if (C != ' ') DrStrokes(Neon, DrGlyph(C), Origin + Right * X, Right * U, Up * U, FMath::Max(2.6f, LH * .06f), Col);
            X += LH * (4.f / 6.f) + LH * .3f;
        }
    }
    FLinearColor DrNeonLight(const FColor& C) { return FLinearColor(C.R / 255.f, C.G / 255.f, C.B / 255.f); }
    // A tag on a wall (M_CityGraffiti): its centre, the wall's normal, its width; UV picks a cell of the 4 x 4 atlas; vertex R
    // how far it has been scrubbed away.
    void DrTag(FMapSurf& TagSurf, FRandomStream& R, const FVector& C, const FVector& Nn, float Wd)
    {
        const int32 Cell = R.RandRange(0, 15), Cx = Cell % 4, Cy = Cell / 4;
        const FVector U = -FVector::CrossProduct(FVector::UpVector, Nn).GetSafeNormal(), V = FVector::UpVector;   // (the viewer's right)
        const float Hw = Wd * .5f, Hh = Wd * .5f;
        auto Uv = [&](float A, float B) { return FVector2D((Cx + A) / 4.f, (Cy + 1.f - B) / 4.f); };
        const FColor Col(uint8(R.RandRange(0, 255)), 0, 0, 255);
        const int32 I0 = TagSurf.Vert(C - U * Hw - V * Hh, Nn, Uv(0, 0), Col), I1 = TagSurf.Vert(C + U * Hw - V * Hh, Nn, Uv(1, 0), Col);
        const int32 I2 = TagSurf.Vert(C + U * Hw + V * Hh, Nn, Uv(1, 1), Col), I3 = TagSurf.Vert(C - U * Hw + V * Hh, Nn, Uv(0, 1), Col);
        TagSurf.TriFacing(I0, I1, I2, Nn); TagSurf.TriFacing(I0, I2, I3, Nn);
    }
}

void ACitySetting::BuildDressing(FMapSurf& S, FMapSurf& Solid, FMapSurf& Neon, FMapSurf& Leaves, FMapSurf& TagSurf)
{
    FRandomStream R(1210);
    // the neon's colours (raw: M_CityNeon takes them as they are, times its brightness)
    const FColor Pink(255, 40, 140), Violet(170, 60, 255), Cyan(40, 220, 255), Red(255, 30, 20), Amber(255, 140, 25), Green(70, 255, 110), Blue(60, 100, 255), Warm(255, 200, 150);
    const FColor NeonCols[] = {Pink, Violet, Cyan, Red, Amber, Green, Blue, Warm};
    // Which street a face looks onto: 1 N1, 2 N2 (the jazz street), 4 N4 (the shops), 0 anything else.
    auto StreetOf = [](const FFacade& Fa) -> int32
    {
        const float Fx = static_cast<float>(Fa.Face0.X), Fy = static_cast<float>(Fa.Face0.Y);
        if (FMath::Abs(Fa.Out.Y) > .5f && FMath::IsNearlyEqual(FMath::Abs(Fy), WalkOut, 3.f)) return 1;
        if (FMath::Abs(Fa.Out.Y) > .5f && FMath::IsNearlyEqual(FMath::Abs(Fy - N2Y), WalkOut, 3.f)) return 2;
        if (FMath::Abs(Fa.Out.X) > .5f && FMath::IsNearlyEqual(FMath::Abs(Fx - N4X), WalkOut, 3.f)) return 4;
        return 0;
    };
    // Places to keep clear on the sidewalks: the people, the homeless man, the first spot, the bin, the hydrant, the bollards, the
    // newspaper box, the dumpster, the N4 stall's bounce chain.
    const FVector2D Keep[] = {{3200.f, 950.f}, {-4200.f, -950.f}, {2600.f, N2Y - 950.f}, {5600.f, N2Y + 950.f}, {N4X + 950.f, 2300.f}, {N4X - 950.f, 7300.f},
                              {N4X + 950.f, 12600.f}, {16450.f, 3400.f}, {3800.f, N2Y + WalkOut - 42.f}, {static_cast<float>(SpotAt.X), static_cast<float>(SpotAt.Y)},
                              {static_cast<float>(BinAt.X), static_cast<float>(BinAt.Y)}, {static_cast<float>(ImpactAt.X), static_cast<float>(ImpactAt.Y)}, {1400.f, -740.f},
                              {4300.f, 720.f}, {4500.f, 720.f}, {3430.f, -1080.f}, {-1500.f, -1040.f}, {-1200.f, -1040.f}};
    auto Clear = [&](const FVector2D& P, float R0)
    {
        for (const FVector2D& K : Keep) if (FVector2D::Distance(K, P) < R0) return false;
        if (P.X > N4X - WalkOut - 50.f && P.X < N4X - RoadHalf && P.Y > 1600.f && P.Y < 3400.f) return false;   // (the stall and its chain)
        return true;
    };

    // ---- Neon signs on the jazz street (N2) and the shop street (N4) ----
    const TCHAR* JazzWords[] = {TEXT("JAZZ"), TEXT("CLUB"), TEXT("BAR"), TEXT("LOUNGE"), TEXT("BLUES"), TEXT("HOTEL"), TEXT("CAFE"), TEXT("LIQUOR"), TEXT("SUPPER CLUB"), TEXT("COCKTAILS"), TEXT("LIVE MUSIC"), TEXT("DINER")};
    const TCHAR* ShopWords[] = {TEXT("DELI"), TEXT("PAWN"), TEXT("SHOES"), TEXT("LAUNDRY"), TEXT("PHARMACY"), TEXT("PIZZA"), TEXT("BOOKS"), TEXT("TAILOR"), TEXT("RECORDS"), TEXT("BAKERY"), TEXT("HARDWARE"), TEXT("CAFE")};
    const TCHAR* BladeWords[] = {TEXT("JAZZ"), TEXT("BAR"), TEXT("HOTEL"), TEXT("CLUB"), TEXT("BLUES"), TEXT("EAT"), TEXT("BOOKS"), TEXT("PAWN"), TEXT("DELI")};
    int32 Pictures = 0;
    auto Sign = [&](const FVector& At, const FColor& Col, float Cd)
    {
        AddColorLamp(At, DrNeonLight(Col), Cd * 1.7f, 1100.f); ++NeonSigns;
    };
    for (int32 I = 0; I < Facades.Num(); ++I)
    {
        const FFacade& Fa = Facades[I];
        const int32 St = StreetOf(Fa);
        if (St != 2 && St != 4) continue;
        const bool bJazz = St == 2;
        // a sign over the shopfront (on the jazz street over every front, a shutter or a door too): a black board on the band
        // over the awning, a word in neon on it
        if (Fa.Foot == 0 || (bJazz && Fa.Foot <= 2) || (!bJazz && Fa.Foot == 1 && R.FRand() < .5f))
        {
            const FString W = bJazz ? JazzWords[R.RandRange(0, static_cast<int32>(UE_ARRAY_COUNT(JazzWords)) - 1)] : ShopWords[R.RandRange(0, static_cast<int32>(UE_ARRAY_COUNT(ShopWords)) - 1)];
            const float LH = 46.f, Ww = DrWordWidth(W, LH);
            const float Mid = Fa.Foot == 0 ? Fa.W * .5f - 80.f : Fa.W * .5f;
            if (Ww < Fa.W - 400.f)
            {
                const FColor Col = bJazz ? NeonCols[R.RandRange(0, 3)] : NeonCols[R.RandRange(2, 7)];
                DrBlock(S, Fa.P(Mid - Ww * .5f - 30.f, 22.f, 436.f), Fa.P(Mid + Ww * .5f + 30.f, 30.f, 520.f), DrBoard);
                // (a face's Along runs right to left seen from the street: words are drawn along -Along from their right end)
                DrWord(Neon, W, Fa.P(Mid + Ww * .5f, 34.f, 452.f), -Fa.Along, FVector::UpVector, LH, Col);
                // a tube round the board's edge on half of them
                if (R.FRand() < .5f)
                {
                    const FColor Edge = NeonCols[R.RandRange(0, 7)];
                    const float A0 = Mid - Ww * .5f - 24.f, A1 = Mid + Ww * .5f + 24.f;
                    DrBar(Neon, Fa.P(A0, 33.f, 442.f), Fa.P(A1, 33.f, 442.f), 2.6f, Edge); DrBar(Neon, Fa.P(A0, 33.f, 514.f), Fa.P(A1, 33.f, 514.f), 2.6f, Edge);
                    DrBar(Neon, Fa.P(A0, 33.f, 442.f), Fa.P(A0, 33.f, 514.f), 2.6f, Edge); DrBar(Neon, Fa.P(A1, 33.f, 442.f), Fa.P(A1, 33.f, 514.f), 2.6f, Edge);
                }
                Sign(Fa.P(Mid, 110.f, 480.f), Col, 70.f);
            }
            // OPEN, or a picture, in the shop's window (the glass is 2 cm out; the sign just in front of it)
            if (Fa.Foot == 0 && R.FRand() < .7f)
            {
                const float U0 = 220.f + R.FRandRange(0.f, FMath::Max(0.f, Fa.W * .5f - 500.f));
                if (R.FRand() < .6f) DrWord(Neon, TEXT("OPEN"), Fa.P(U0 + DrWordWidth(TEXT("OPEN"), 26.f), 4.f, 190.f), -Fa.Along, FVector::UpVector, 26.f, R.FRand() < .5f ? Red : Cyan);
                else DrStrokes(Neon, DrPicture(bJazz ? (R.FRand() < .5f ? 2 : 3) : 1), Fa.P(U0 + 70.f, 4.f, 150.f), -Fa.Along * 7.f, FVector(0, 0, 7.f), 2.4f, NeonCols[R.RandRange(0, 7)]);
            }
        }
        // a blade sign standing out from the face up its first floors (not over the fire escape)
        if (Fa.Rows >= 2 && R.FRand() < (bJazz ? .75f : .45f))
        {
            const FString W = BladeWords[bJazz ? R.RandRange(0, 5) : R.RandRange(5, 8)];
            const float LH = 54.f, Step = LH * 1.2f;
            const float Tall = W.Len() * Step + 60.f;
            float U = R.FRand() < .5f ? 90.f : Fa.W - 90.f;
            if (Fa.bEscape && U > Fa.E0 - 60.f && U < Fa.E1 + 60.f) U = (U < Fa.W * .5f) ? Fa.E0 - 80.f : Fa.E1 + 80.f;
            if (U < 60.f || U > Fa.W - 60.f) continue;
            const float Z0 = 470.f, Z1 = Z0 + Tall;
            if (Z1 > Fa.H - 40.f) continue;
            const FColor Col = bJazz ? NeonCols[R.RandRange(0, 2)] : NeonCols[R.RandRange(2, 6)];
            DrBlock(S, Fa.P(U - 6.f, 0.f, Z0), Fa.P(U + 6.f, 95.f, Z1), DrBoard);
            for (const float Z : {Z0 + 30.f, Z1 - 30.f}) DrBar(S, Fa.P(U, 0.f, Z), Fa.P(U, 30.f, Z), 5.f, DrIron);
            for (const float Sd : {-1.f, 1.f})
            {
                const FVector Face = Fa.Along * Sd;   // the board's two faces look along the street
                for (int32 L = 0; L < W.Len(); ++L)
                {
                    const float Zl = Z1 - 30.f - (L + 1) * Step + (Step - LH) * .5f;
                    const FString Ch = W.Mid(L, 1);
                    // drawn on the face: its "right" is out from the wall on one side, back toward it on the other
                    const FVector Right = Fa.Out * (Sd > 0 ? 1.f : -1.f);   // (seen from +Along the wall is on the left)
                    const float Wl = LH * (4.f / 6.f);
                    const FVector Org = Fa.P(U + Sd * 8.f, 47.f, Zl) - Right * (Wl * .5f);
                    DrWord(Neon, Ch, Org, Right, FVector::UpVector, LH, Col);
                }
                const FColor Edge = NeonCols[(R.RandRange(0, 7))];
                for (const float O : {6.f, 89.f}) DrBar(Neon, Fa.P(U + Sd * 8.f, O, Z0 + 6.f), Fa.P(U + Sd * 8.f, O, Z1 - 6.f), 2.6f, Edge);
            }
            Sign(Fa.P(U, 160.f, (Z0 + Z1) * .5f), Col, 90.f);
        }
        // a big picture high on a few jazz faces: the saxophone, the cocktail glass, the notes; a cup over a cafe on N4
        if (Fa.Rows >= 2 && Fa.W > 900.f && R.FRand() < (bJazz ? .5f : .2f))
        {
            const int32 Which = bJazz ? (Pictures++ % 3 == 0 ? 0 : Pictures % 3 == 1 ? 2 : 3) : 1;
            const float Sz = 32.f;   // cm a grid unit: 3.2 m high
            const float U0 = Fa.W * .5f - 5.f * Sz + R.FRandRange(-150.f, 150.f);
            const float Z0 = Fa.Base + Fa.Floor * .2f;
            if (Z0 + 10.f * Sz > Fa.H - 60.f) continue;
            if (Fa.bEscape && U0 + 10.f * Sz > Fa.E0 - 40.f && U0 < Fa.E1 + 40.f) continue;
            const FColor Col = Which == 0 ? Amber : Which == 1 ? Warm : NeonCols[R.RandRange(0, 2)];
            // the raceway it is fixed to (a dark rail behind the tubes)
            DrBlock(S, Fa.P(U0 + Sz, 0.f, Z0 + 4.5f * Sz), Fa.P(U0 + 9.f * Sz, 8.f, Z0 + 5.f * Sz), DrBoard);
            DrStrokes(Neon, DrPicture(Which), Fa.P(U0 + 10.f * Sz, 12.f, Z0), -Fa.Along * Sz, FVector(0, 0, Sz), 4.f, Col);
            Sign(Fa.P(U0 + 5.f * Sz, 140.f, Z0 + 5.f * Sz), Col, 130.f);
        }
    }

    // ---- Jazz street: cafe tables under the awnings, wall lanterns, planters, benches ----
    const FColor Cloth[] = {DrK(DrPaint, .45f, .06f, .08f), DrK(DrPaint, .85f, .82f, .75f), DrK(DrPaint, .08f, .1f, .25f)};
    int32 Tables = 0;
    for (const FFacade& Fa : Facades)
    {
        const int32 St = StreetOf(Fa);
        if (St == 2 && Fa.Foot == 0 && Fa.bAwning && R.FRand() < .7f)
        {
            // two or three bistro tables in front of the window, a chair either side (solid: he climbs onto them)
            const int32 N = Fa.W > 1500.f ? 3 : 2;
            for (int32 K = 0; K < N; ++K)
            {
                const FVector C = Fa.P(260.f + K * FMath::Min(330.f, (Fa.W - 700.f) / N), 115.f, 0.f);
                if (!Clear(FVector2D(C), 220.f)) continue;
                const FVector2D Top[] = {{0.f, 76.f}, {36.f, 76.f}, {36.f, 72.f}, {3.f, 70.f}, {3.f, 4.f}, {22.f, 2.f}, {22.f, 0.f}};
                S.Lathe(C + FVector(0, 0, CurbH), Top, 14, DrIron);
                DrCan(S, C + FVector(0, 0, CurbH + 76.f), 37.f, 1.f, 14, Cloth[K % 3]);
                Solid.Box(C + FVector(0, 0, CurbH + 38.f), FVector(32.f, 32.f, 38.f), 0.f, DrIron);
                for (const float Sd : {-1.f, 1.f})
                {
                    const FVector Ch = C + Fa.Along * Sd * 62.f + FVector(0, 0, CurbH);
                    for (const float A : {-17.f, 17.f}) for (const float B : {-17.f, 17.f}) DrBar(S, Ch + Fa.Along * A + Fa.Out * B, Ch + Fa.Along * A + Fa.Out * B + FVector(0, 0, 46.f), 2.5f, DrIron);
                    DrBlock(S, Ch + FVector(-19.f, -19.f, 44.f), Ch + FVector(19.f, 19.f, 48.f), DrWood);
                    DrBar(S, Ch + Fa.Along * Sd * 18.f + FVector(0, 0, 47.f), Ch + Fa.Along * Sd * 20.f + FVector(0, 0, 92.f), 3.f, DrIron);
                    DrBar(S, Ch + Fa.Along * Sd * 20.f - Fa.Out * 17.f + FVector(0, 0, 90.f), Ch + Fa.Along * Sd * 20.f + Fa.Out * 17.f + FVector(0, 0, 90.f), 6.f, DrWood);
                    Solid.Box(Ch + FVector(0, 0, 24.f), FVector(19.f, 19.f, 24.f), 0.f, DrIron);
                }
                // a candle in a red glass
                DrCan(S, C + FVector(6.f, 4.f, CurbH + 77.f), 3.f, 7.f, 8, DrK(DrGlow, .9f, .25f, .12f));
                ++Tables;
            }
        }
        // carriage lanterns either side of the jazz street's doors and the shop street's shopfronts
        if ((St == 2 && (Fa.Foot == 0 || Fa.Foot == 2)) || (St == 4 && Fa.Foot == 0 && R.FRand() < .4f))
        {
            const float Dc = Fa.Foot == 2 ? Fa.W * .5f : Fa.W - 210.f;
            for (const float Sd : {-1.f, 1.f})
            {
                const FVector B = Fa.P(Dc + Sd * 105.f, 0.f, 260.f);
                DrBar(S, B, B + Fa.Out * 22.f + FVector(0, 0, 8.f), 2.5f, DrIron);
                const FVector L = B + Fa.Out * 22.f;
                const FVector2D Cage[] = {{0.f, 44.f}, {5.f, 42.f}, {11.f, 34.f}, {9.f, 30.f}};
                S.Lathe(L, Cage, 6, DrIron);
                DrCan(S, L + FVector(0, 0, 6.f), 7.5f, 24.f, 6, DrLantern);
                S.Lathe(L, TArray<FVector2D>{{9.f, 6.f}, {5.f, 0.f}}, 6, DrIron);
            }
            if (St == 2) AddColorLamp(Fa.P(Dc, 50.f, 270.f), FLinearColor(1.f, .62f, .32f), 35.f, 600.f);
        }
    }
    // planters and benches along the jazz street's curbs, in the long gaps between the lamp posts and the trees (below): the
    // posts stand at N2X0 + 900 (south) / 2050 (north) every 2300, the trees at 2350 / 1200, so the gaps' middles are at
    // 1625 (south) and 2775 (north). (2026-12-10, the user: "benches and such in the middle of the street" - they had been
    // 450 cm off the centre line, in the road.)
    int32 Benches = 0, Planters = 0;
    auto LeafCard = [&](const FVector& C, const FVector& Nn, float Hs, const FColor& Seed)
    {
        const FVector U = FVector::CrossProduct(Nn, FMath::Abs(Nn.Z) > .9f ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal(), V = FVector::CrossProduct(Nn, U);
        const int32 I0 = Leaves.Vert(C - U * Hs - V * Hs, Nn, FVector2D(0, 0), Seed), I1 = Leaves.Vert(C + U * Hs - V * Hs, Nn, FVector2D(1, 0), Seed);
        const int32 I2 = Leaves.Vert(C + U * Hs + V * Hs, Nn, FVector2D(1, 1), Seed), I3 = Leaves.Vert(C - U * Hs + V * Hs, Nn, FVector2D(0, 1), Seed);
        Leaves.Quad(I0, I1, I2, I3);
    };
    int32 Slot = 0;
    for (const float Sd : {-1.f, 1.f})
        for (float X = N2X0 + (Sd > 0 ? 2775.f : 1625.f); X < HwyX0 - 600.f; X += 2300.f, ++Slot)
        {
            if (FMath::Abs(X - N4X) < WalkOut + 450.f) continue;
            const float Yc = N2Y + Sd * (RoadHalf + CurbW + 95.f);
            if (!Clear(FVector2D(X, Yc), 250.f)) continue;
            if (Slot % 2 == 0)   // a bench with its back to the road: slats on iron ends
            {
                const FVector C(X, Yc, CurbH);
                for (const float A : {-80.f, 80.f}) { DrBlock(S, C + FVector(A - 3.f, -22.f, 0.f), C + FVector(A + 3.f, 22.f, 44.f), DrIron); }
                for (int32 K = 0; K < 4; ++K) DrBlock(S, C + FVector(-95.f, -22.f + K * 11.f, 42.f), C + FVector(95.f, -14.f + K * 11.f, 46.f), DrWood);
                for (int32 K = 0; K < 3; ++K) DrBlock(S, C + FVector(-95.f, -Sd * 24.f - 2.f, 56.f + K * 12.f), C + FVector(95.f, -Sd * 24.f + 2.f, 64.f + K * 12.f), DrWood);
                Solid.Box(C + FVector(0, 0, 23.f), FVector(95.f, 22.f, 23.f), 0.f, DrIron);
                ++Benches;
            }
            else   // a painted iron planter: a rim, dark earth, a mound of evergreen leaves, autumn mums over it, ivy over the edge
            {
                const FVector C(X, Yc, CurbH);
                FRandomStream Pr(static_cast<int32>(X * 3.f + Yc));
                const FColor Paint = DrIron;
                DrBlock(S, C + FVector(-66.f, -32.f, 0.f), C + FVector(66.f, 32.f, 6.f), DrIron);                   // the plinth
                DrBlock(S, C + FVector(-62.f, -28.f, 6.f), C + FVector(62.f, 28.f, 52.f), Paint);                   // the box
                for (const float Z : {14.f, 44.f}) DrBlock(S, C + FVector(-63.f, -29.f, Z), C + FVector(63.f, 29.f, Z + 3.f), DrIron);   // bands
                DrBlock(S, C + FVector(-66.f, -32.f, 52.f), C + FVector(66.f, 32.f, 57.f), Paint);                  // the rim
                DrBlock(S, C + FVector(-60.f, -26.f, 50.f), C + FVector(60.f, 26.f, 55.f), DrK(DrCard, .05f, .04f, .03f));   // the earth
                // evergreen leaves (M_CityLeaf mode by vertex alpha: 60 green, 150 flowers)
                for (int32 K = 0; K < 90; ++K)   // a dome over the rim, spilling a little past it
                {
                    const float Ax = Pr.FRandRange(-1.f, 1.f), Ay = Pr.FRandRange(-1.f, 1.f);
                    const float Dome = 1.f - .55f * (Ax * Ax + Ay * Ay * .5f);
                    const FVector Lc = C + FVector(Ax * 62.f, Ay * 30.f, 56.f + Dome * Pr.FRandRange(14.f, 34.f));
                    LeafCard(Lc, FVector(Ax * .6f + Pr.FRandRange(-.5f, .5f), Ay * .6f + Pr.FRandRange(-.5f, .5f), Pr.FRandRange(.3f, 1.f)).GetSafeNormal(), Pr.FRandRange(20.f, 27.f),
                             FColor(uint8(Pr.RandRange(0, 255)), uint8(Pr.RandRange(0, 255)), 200, 60));
                }
                for (int32 K = 0; K < 34; ++K)   // the mums: one colour per planter, on the dome's top
                {
                    const float Ax = Pr.FRandRange(-.85f, .85f), Ay = Pr.FRandRange(-.7f, .7f);
                    const FVector Lc = C + FVector(Ax * 60.f, Ay * 28.f, 56.f + (1.f - .55f * (Ax * Ax + Ay * Ay * .5f)) * 34.f + Pr.FRandRange(0.f, 5.f));
                    LeafCard(Lc, FVector(Pr.FRandRange(-.4f, .4f), Pr.FRandRange(-.4f, .4f), 1.f).GetSafeNormal(), Pr.FRandRange(14.f, 18.f),
                             FColor(uint8(Pr.RandRange(0, 255)), uint8(Slot * 37 % 256), 200, 150));
                }
                for (const float Sy : {-1.f, 1.f})   // ivy trailing over the long sides
                    for (int32 K = 0; K < 7; ++K)
                        LeafCard(C + FVector(-54.f + K * 18.f + Pr.FRandRange(-5.f, 5.f), Sy * 34.f, Pr.FRandRange(34.f, 48.f)), FVector(0, Sy, .15f).GetSafeNormal(), Pr.FRandRange(16.f, 22.f),
                                 FColor(uint8(Pr.RandRange(0, 255)), uint8(Pr.RandRange(0, 255)), 120, 60));
                Solid.Box(C + FVector(0, 0, 28.f), FVector(66.f, 32.f, 28.f), 0.f, DrWood);
                ++Planters;
            }
        }

    // ---- Autumn maples in iron tree pits down N1, N2 and N4 ----
    {
        const TArray<FVector> Posts = [&]
        {
            TArray<FVector> P;
            struct FRd { float A0, A1, Mid; bool bX; };
            const FRd Rds[] = {{MinX + 800.f, HwyX0 - 300.f, 0.f, true}, {N2X0 + 300.f, HwyX0 - 300.f, N2Y, true}, {EndS + 300.f, EndN - 300.f, N4X, false}};
            for (const FRd& Rd : Rds)
                for (const float Sd : {-1.f, 1.f})
                    for (float A = Rd.A0 + 900.f + (Sd > 0 ? 0.f : 1150.f); A < Rd.A1 - 400.f; A += 2300.f)
                    {
                        const float B = Rd.Mid + Sd * (RoadHalf + CurbW + 95.f);
                        const FVector Foot = Rd.bX ? FVector(A, B, CurbH) : FVector(B, A, CurbH);
                        // not in a junction (any other street's sidewalk band), not by anything kept clear
                        const bool bJunction = (Rd.bX && FMath::Abs(A - N4X) < WalkOut + 300.f) || (!Rd.bX && (FMath::Abs(A) < WalkOut + 300.f || FMath::Abs(A - N2Y) < WalkOut + 300.f));
                        if (bJunction || !Clear(FVector2D(Foot), 260.f)) continue;
                        P.Add(Foot);
                    }
            return P;
        }();
        for (const FVector& Foot : Posts)
        {
            FRandomStream T(static_cast<int32>(Foot.X * 3.f + Foot.Y * 7.f));
            // the pit: an iron grate flush with the slabs, a low curb round it, dark earth showing through its ring
            DrBlock(S, Foot + FVector(-65.f, -65.f, -1.f), Foot + FVector(65.f, 65.f, .6f), DrIron);
            for (int32 K = -4; K <= 4; ++K) DrBlock(S, Foot + FVector(K * 14.f - 1.5f, -60.f, .6f), Foot + FVector(K * 14.f + 1.5f, 60.f, 1.4f), DrK(DrMetal, .08f, .07f, .06f));
            DrCan(S, Foot + FVector(0, 0, .2f), 22.f, 1.6f, 12, DrK(DrCard, .05f, .04f, .03f));
            // the trunk, leaning a little, and its leaders forking into the crown
            const FVector Lean(T.FRandRange(-.06f, .06f), T.FRandRange(-.06f, .06f), 1.f);
            const float TrunkH = T.FRandRange(230.f, 280.f);
            const FVector Fork = Foot + Lean.GetSafeNormal() * TrunkH;
            const FVector2D Trunk[] = {{9.f, TrunkH}, {11.f, TrunkH * .6f}, {13.f, 30.f}, {18.f, 0.f}};
            S.Lathe(Foot, Trunk, 10, DrBark);
            Solid.Box(Foot + FVector(0, 0, 120.f), FVector(12.f, 12.f, 120.f), 0.f, DrBark);
            TArray<FVector> Tips;
            const int32 NLead = T.RandRange(3, 4);
            for (int32 K = 0; K < NLead; ++K)
            {
                const float A = 2.f * PI * (K + T.FRand() * .5f) / NLead;
                const FVector Mid = Fork + FVector(FMath::Cos(A) * 70.f, FMath::Sin(A) * 70.f, T.FRandRange(110.f, 150.f));
                const FVector Tip = Mid + FVector(FMath::Cos(A) * 80.f, FMath::Sin(A) * 80.f, T.FRandRange(120.f, 190.f));
                DrBar(S, Fork, Mid, 9.f, DrBark); DrBar(S, Mid, Tip, 5.5f, DrBark);
                for (int32 J = 0; J < 2; ++J)
                {
                    const float B = A + T.FRandRange(-1.f, 1.f);
                    const FVector Tw = Mid + FVector(FMath::Cos(B) * 110.f, FMath::Sin(B) * 110.f, T.FRandRange(40.f, 110.f));
                    DrBar(S, Mid + (Tip - Mid) * .3f, Tw, 3.f, DrBark); Tips.Add(Tw);
                }
                Tips.Add(Tip); Tips.Add(Mid);
            }
            // the crown: cluster cards of maple leaves round each twig's end, thinner high up and out; a few fallen round its foot
            const FVector Crown = Fork + FVector(0, 0, 250.f);
            int32 Cards = 0;
            for (const FVector& Tp : Tips)
                for (int32 K = 0; K < 44; ++K)
                {
                    FVector C = Tp + FVector(T.FRandRange(-1.f, 1.f), T.FRandRange(-1.f, 1.f), T.FRandRange(-.7f, .9f)) * 95.f;
                    // keep the crown off the street lamps' arms and the awnings: inside an egg over the trunk
                    FVector Rel = C - Crown; Rel.Z *= 1.35f;
                    if (Rel.Size() > 250.f) C = Crown + (C - Crown).GetSafeNormal() * 230.f;
                    if (C.Z < Foot.Z + 330.f) C.Z = Foot.Z + 330.f + T.FRand() * 40.f;
                    const FVector Nn = FVector(T.FRandRange(-1.f, 1.f), T.FRandRange(-1.f, 1.f), T.FRandRange(-.2f, 1.f)).GetSafeNormal();
                    const FVector U = FVector::CrossProduct(Nn, FMath::Abs(Nn.Z) > .9f ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal(), V = FVector::CrossProduct(Nn, U);
                    const float Hs = T.FRandRange(38.f, 54.f);
                    // UV.x: 0..1 across; UV.y: 0..1 up; the card's own seed in its colour (M_CityLeaf picks leaves and turns them by it)
                    const FColor Seed(uint8(T.RandRange(0, 255)), uint8(T.RandRange(0, 255)), uint8(FMath::Clamp((C.Z - Foot.Z - 330.f) / 2.5f, 0.f, 255.f)), 255);
                    const int32 I0 = Leaves.Vert(C - U * Hs - V * Hs, Nn, FVector2D(0, 0), Seed), I1 = Leaves.Vert(C + U * Hs - V * Hs, Nn, FVector2D(1, 0), Seed);
                    const int32 I2 = Leaves.Vert(C + U * Hs + V * Hs, Nn, FVector2D(1, 1), Seed), I3 = Leaves.Vert(C - U * Hs + V * Hs, Nn, FVector2D(0, 1), Seed);
                    Leaves.Quad(I0, I1, I2, I3);
                    ++Cards;
                }
            // fallen leaves in the grate and just round it (flat cards)
            for (int32 K = 0; K < 10; ++K)
            {
                const FVector C = Foot + FVector(T.FRandRange(-120.f, 120.f), T.FRandRange(-120.f, 120.f), 1.6f + K * .05f);
                const float Hs = T.FRandRange(16.f, 24.f), A = T.FRand() * 2.f * PI;
                const FVector U(FMath::Cos(A), FMath::Sin(A), 0), V(-FMath::Sin(A), FMath::Cos(A), 0);
                const FColor Seed(uint8(T.RandRange(0, 255)), uint8(T.RandRange(0, 255)), 0, 255);
                const int32 I0 = Leaves.Vert(C - U * Hs - V * Hs, FVector::UpVector, FVector2D(0, 0), Seed), I1 = Leaves.Vert(C + U * Hs - V * Hs, FVector::UpVector, FVector2D(1, 0), Seed);
                const int32 I2 = Leaves.Vert(C + U * Hs + V * Hs, FVector::UpVector, FVector2D(1, 1), Seed), I3 = Leaves.Vert(C - U * Hs + V * Hs, FVector::UpVector, FVector2D(0, 1), Seed);
                Leaves.Quad(I0, I1, I2, I3);
            }
            ++Trees;
        }
    }

    // ---- Graffiti (GraffitiSet001: a 4 x 4 atlas of tags) ----
    // A tag quad on a wall: its centre, the wall's normal, its width; UV picks the atlas cell (and M_CityGraffiti wears it by place).
    auto Tag = [&](const FVector& C, const FVector& Nn, float Wd) { DrTag(TagSurf, R, C, Nn, Wd); ++Graffiti; };
    for (const FFacade& Fa : Facades)
    {
        const int32 St = StreetOf(Fa);
        if (Fa.Foot == 1 && R.FRand() < .8f)   // the shutters (their face is 4 cm out)
        {
            const int32 N = Fa.W > 1400.f ? 2 : 1;
            for (int32 K = 0; K < N; ++K) Tag(Fa.P(Fa.W * (K + .5f) / N + R.FRandRange(-80.f, 80.f), 5.f, R.FRandRange(150.f, 200.f)), Fa.Out, R.FRandRange(170.f, 240.f));
        }
        else if ((Fa.Foot == 3 || (Fa.Foot == 2 && Fa.W > 900.f) || St == 0) && R.FRand() < (St == 1 || St == 0 ? .55f : .25f))
        {
            // low on the wall clear of its door (doors stand at the middle), above the plinth
            const float U = R.FRand() < .5f ? R.FRandRange(150.f, Fa.W * .5f - 200.f) : R.FRandRange(Fa.W * .5f + 200.f, Fa.W - 150.f);
            if (U > 100.f && U < Fa.W - 100.f) Tag(Fa.P(U, 7.f, R.FRandRange(150.f, 190.f)), Fa.Out, R.FRandRange(150.f, 230.f));
        }
    }
    // the alleys' walls (N3's two alleys), the viaduct's piers
    for (const float Ax : {-4000.f, 3000.f})
        for (float Y = WalkOut + 500.f; Y < N2Y - WalkOut - 400.f; Y += R.FRandRange(500.f, 900.f))
        {
            const float Side = R.FRand() < .5f ? -1.f : 1.f;
            Tag(FVector(Ax + Side * 199.f - Side * 1.f, Y, R.FRandRange(140.f, 230.f)), FVector(-Side, 0, 0), R.FRandRange(160.f, 260.f));
        }
    for (float Y = EndS - 600.f; Y <= EndN + 600.f; Y += 2400.f)
        if (!InHighwayTunnel(Y, 600.f))
            for (const float Sx : {-1.f, 1.f})
                if (R.FRand() < .6f) Tag(FVector(19950.f + Sx * 141.f, Y + R.FRandRange(-60.f, 60.f), R.FRandRange(200.f, 300.f)), FVector(Sx, 0, 0), R.FRandRange(220.f, 300.f));

    // ---- Run-down: window air conditioners, drainpipes, bin bags by the doors ----
    int32 Units = 0, Pipes = 0, Bags = 0;
    for (const FFacade& Fa : Facades)
    {
        if (Fa.Rows < 1) continue;
        FRandomStream T(static_cast<int32>(Fa.Face0.X * 5.f + Fa.Face0.Y * 3.f));
        if (T.FRand() < .55f)
        {
            const float U = T.FRand() < .5f ? 14.f : Fa.W - 14.f;
            DrBar(S, Fa.P(U, 9.f, 0.f), Fa.P(U, 9.f, Fa.H - 30.f), 10.f, DrK(DrMetal, .14f, .13f, .12f));
            DrBar(S, Fa.P(U, 9.f, 18.f), Fa.P(U, 30.f, 6.f), 10.f, DrK(DrMetal, .14f, .13f, .12f));
            ++Pipes;
        }
        // air conditioners hung under a few windows (above the first floor, never over the fire escape)
        const float Pitch = 260.f;
        for (int32 Ro = 1; Ro < Fa.Rows; ++Ro)
            for (float U = 200.f; U < Fa.W - 200.f; U += Pitch)
            {
                if (T.FRand() > .09f) continue;
                if (Fa.bEscape && U > Fa.E0 - 80.f && U < Fa.E1 + 80.f) continue;
                const float Z = Fa.Base + Ro * Fa.Floor + Fa.Floor * .12f;
                DrBlock(S, Fa.P(U - 32.f, 0.f, Z - 2.f), Fa.P(U + 32.f, 46.f, Z + 40.f), DrBeige);
                DrBlock(S, Fa.P(U - 26.f, 46.f, Z + 6.f), Fa.P(U + 26.f, 47.f, Z + 34.f), DrK(DrMetal, .2f, .2f, .19f));
                DrBar(S, Fa.P(U - 28.f, 0.f, Z - 30.f), Fa.P(U - 28.f, 40.f, Z - 2.f), 3.f, DrIron);
                ++Units;
            }
        // bags of rubbish by the door of a door-and-lamp front, or along an annex
        if ((Fa.Foot == 2 || Fa.Foot == 3) && T.FRand() < .45f)
        {
            const float U0 = Fa.Foot == 2 ? Fa.W * .5f + 150.f : T.FRandRange(150.f, Fa.W - 300.f);
            for (int32 K = 0; K < T.RandRange(2, 4); ++K)
            {
                const FVector B = Fa.P(U0 + K * 42.f + T.FRandRange(-8.f, 8.f), 42.f + T.FRandRange(-6.f, 10.f), CurbH);
                if (!Clear(FVector2D(B), 150.f)) continue;
                const float Rb = T.FRandRange(22.f, 32.f);
                const FVector2D Bag[] = {{0.f, Rb * 1.7f}, {Rb * .25f, Rb * 1.65f}, {Rb * .35f, Rb * 1.5f}, {Rb * .9f, Rb * 1.2f}, {Rb, Rb * .7f}, {Rb * .85f, Rb * .2f}, {Rb * .5f, 0.f}};
                S.LatheSmooth(B, Bag, 10, DrBag, 3);
                Solid.Box(B + FVector(0, 0, Rb * .7f), FVector(Rb * .8f, Rb * .8f, Rb * .7f), 0.f, DrBag);
                ++Bags;
            }
        }
    }

    // ---- Steam: out of manholes on the streets, and two striped steam stacks (an orange and white funnel over a hole) ----
    for (const FVector& M : {FVector(-1700.f, 180.f, .3f), FVector(6200.f, N2Y - 200.f, .3f), FVector(N4X + 150.f, 6400.f, .3f), FVector(14800.f, -150.f, .3f)})
        SteamVents.Add(M + FVector(0, 0, 4.f));
    for (const FVector& Stack : {FVector(-2600.f, N2Y + 260.f, 0.f), FVector(8200.f, -300.f, 0.f), FVector(N4X - 250.f, 11300.f, 0.f)})
    {
        const FColor Orange = DrK(DrPaint, .75f, .28f, .04f), WhiteP = DrK(DrPaint, .8f, .78f, .72f);
        for (int32 K = 0; K < 5; ++K) DrCan(S, Stack + FVector(0, 0, K * 44.f), 26.f - K * .6f, 44.f, 16, K % 2 ? WhiteP : Orange);
        Solid.Box(Stack + FVector(0, 0, 110.f), FVector(24.f, 24.f, 110.f), 0.f, Orange);
        DrCan(S, Stack + FVector(0, 0, 219.f), 21.f, 2.f, 16, DrK(DrPaint, .02f, .02f, .02f));
        // a ring of plastic barriers round its foot
        for (int32 K = 0; K < 4; ++K)
        {
            const float A = PI * .5f * K + PI * .25f; const FVector C = Stack + FVector(FMath::Cos(A) * 90.f, FMath::Sin(A) * 90.f, 0.f);
            const FVector Al(-FMath::Sin(A), FMath::Cos(A), 0);
            for (const float Z : {18.f, 72.f}) DrBar(S, C - Al * 55.f + FVector(0, 0, Z), C + Al * 55.f + FVector(0, 0, Z), Z > 50.f ? 14.f : 9.f, K % 2 ? Orange : WhiteP);
            for (const float A2 : {-50.f, 50.f}) { DrBar(S, C + Al * A2, C + Al * A2 + FVector(0, 0, 80.f), 5.f, WhiteP); DrBlock(S, C + Al * A2 + FVector(-12.f, -12.f, 0.f), C + Al * A2 + FVector(12.f, 12.f, 5.f), Orange); }
        }
        SteamVents.Add(Stack + FVector(0, 0, 225.f));
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DRESSING neon=%d pictures=%d trees=%d tags=%d steam=%d tables=%d benches=%d planters=%d ac=%d pipes=%d bags=%d leafverts=%d"),
           NeonSigns, Pictures, Trees, Graffiti, SteamVents.Num(), Tables, Benches, Planters, Units, Pipes, Bags, Leaves.V.Num());
}

void ACitySetting::TickSteam(float Dt)
{
    if (SteamVents.Num() == 0) return;
    SteamClock += Dt;
    if (SteamClock < .22f) return;
    SteamClock = 0.f;
    FVector Eye = GetActorLocation();
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) if (PC->PlayerCameraManager) Eye = PC->PlayerCameraManager->GetCameraLocation();
    AFeySpores* Fx = nullptr;
    for (const FVector& V : SteamVents)
    {
        const FVector W = CityWorld(V);
        if (FVector::DistSquared(W, Eye) > 9000.f * 9000.f) continue;
        if (!Fx) Fx = AFeySpores::Get(GetWorld());
        if (!Fx) return;
        // grey-white, lit faintly warm by the street (the cloud material lights it from within by this colour)
        Fx->Puff(W + FVector(FMath::FRandRange(-15.f, 15.f), FMath::FRandRange(-15.f, 15.f), 0.f), 0, 40.f, FLinearColor(.5f, .47f, .43f), 90.f, 1, V.Z > 100.f ? 110.f : 150.f);
    }
}

void ACitySetting::AddSewerTags(FMapSurf& TagSurf)
{
    // (2026-12-10, the user: the sewer "much dimmer and rougher looking, with more graffiti") tags near the sewer's lamps, where
    // they can be seen, low on the walls over the walks (BuildSewer and BuildToxicWorks recorded the places)
    FRandomStream R(613);
    // (2026-12-10, the user: graffiti "hangs halfway off a wall or is suspended in the air") each fitted to its wall: the centre
    // and four corners must all find the same flat wall face within a few cm, or it is dropped; it is laid 1.2 cm off the face.
    UWorld* World = GetWorld();
    const FVector Base = GetActorLocation();
    int32 Kept = 0, Dropped = 0;
    for (const FSewerTag& T : SewerTags)
    {
        if (!World) break;
        const FVector U = -FVector::CrossProduct(FVector::UpVector, T.N).GetSafeNormal();
        const float Hw = T.W * .5f;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(CitySewerTag), true);
        FHitResult Hit;
        const FVector C = Base + T.At;
        if (!World->LineTraceSingleByChannel(Hit, C + T.N * 40.f, C - T.N * 60.f, ECC_Visibility, Q) || FVector::DotProduct(Hit.ImpactNormal, T.N) < .95f) { ++Dropped; continue; }
        const FVector Face = Hit.ImpactPoint;
        bool bFlat = true;
        for (const FVector2D Cn : {FVector2D(-1, -1), FVector2D(1, -1), FVector2D(1, 1), FVector2D(-1, 1)})
        {
            const FVector P = Face + U * Cn.X * Hw * .95f + FVector::UpVector * Cn.Y * Hw * .95f;
            FHitResult H2;
            if (!World->LineTraceSingleByChannel(H2, P + T.N * 15.f, P - T.N * 15.f, ECC_Visibility, Q) || FVector::DotProduct(H2.ImpactNormal, T.N) < .95f ||
                FMath::Abs(FVector::DotProduct(H2.ImpactPoint - Face, T.N)) > 3.f) { bFlat = false; break; }
        }
        if (!bFlat) { ++Dropped; continue; }
        DrTag(TagSurf, R, Face - Base + T.N * 1.2f, T.N, T.W); ++Graffiti; ++Kept;
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SEWER_TAGS kept=%d dropped=%d"), Kept, Dropped);
}
