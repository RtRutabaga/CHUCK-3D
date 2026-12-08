#include "FeyTowerInside.h"
#include "FeyTower.h"
#include "FeyMesh.h"

// Inside Zephyros' tower (Claude, 2026-12-06; FeyTowerInside.h). A giant's things are a human's times about 4.1: a table's top
// 3.1 m up, a chair's seat 1.9 m, a bed 8.2 m long, a book a metre long and 36 cm thick. Chuck is 65 cm; he mantles 40 cm,
// catches an edge about 90 cm over his feet, and climbs ladders and blankets (FChuckClimbable).
using namespace FeyTower;

namespace
{
    FeyTowerInside::FLayout GLayout;

    enum EKind : int32 { KStone, KPlank, KTimber, KCloth, KStars, KMetal, KGlow, KGlass, KStraw, KFeather };
    FColor K(int32 Kind, float R, float G, float B) { return FColor(uint8(FMath::Clamp(R, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(G, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(B, 0.f, 1.f) * 255.f + .5f), uint8(Kind * 25 + 12)); }
    // (linear tints)
    const FColor WallStone = K(KStone, .82f, .82f, .8f), FloorStone = K(KStone, .72f, .7f, .66f), Plank = K(KPlank, .95f, .85f, .72f), DarkPlank = K(KPlank, .55f, .45f, .36f);
    const FColor Timber = K(KTimber, .55f, .42f, .3f), DarkTimber = K(KTimber, .32f, .24f, .17f), Gold = K(KMetal, 1.f, .7f, .26f), Brass = K(KMetal, .8f, .55f, .26f), Iron = K(KMetal, .1f, .1f, .11f);
    const FColor Parchment = K(KCloth, .72f, .6f, .4f), BlueStars = K(KStars, .025f, .045f, .3f), PurpleStars = K(KStars, .13f, .03f, .26f), Teal = K(KCloth, .02f, .13f, .15f);
    const FColor Straw = K(KStraw, .78f, .6f, .28f), Twig = K(KTimber, .3f, .21f, .13f), Feather = K(KFeather, .86f, .84f, .8f), BrownFeather = K(KFeather, .32f, .2f, .1f), Bone = K(KCloth, .8f, .76f, .66f);
    const FColor Crystal = K(KGlow, .22f, .62f, 1.f), OrbGlow = K(KGlow, .45f, .3f, 1.f), WarmGlow = K(KGlow, 1.f, .62f, .25f), Glass = K(KGlass, 1.f, 1.f, 1.f);

    // The tower's frame: X out along Face, Y to its left, Z up from the hall's floor; Th an angle from Face toward Y (deg).
    struct FFrame
    {
        FVector2D Hub, Fx, Fy; float Foot = 0, Yaw0 = 0;
        FVector At(float X, float Y, float Z) const { const FVector2D P = Hub + Fx * X + Fy * Y; return FVector(P.X, P.Y, Foot + Z); }
        FVector Polar(float R, float Th, float Z) const { const float A = FMath::DegreesToRadians(Th); return At(R * FMath::Cos(A), R * FMath::Sin(A), Z); }
        FVector Dir(float Th) const { const float A = FMath::DegreesToRadians(Th); const FVector2D D = Fx * FMath::Cos(A) + Fy * FMath::Sin(A); return FVector(D.X, D.Y, 0.f); }
        float Yaw(float Th) const { return Yaw0 + Th; }
    };
    FFrame F;
    FRandomStream Rs(6123);

    // A box both seen and solid.
    void SolidBox(FMapSurf& S, FMapSurf& Solid, const FVector& C, const FVector& H, float Yaw, const FColor& Col) { S.Box(C, H, Yaw, Col); Solid.Box(C, H, Yaw, Col); }
    // A box with its underside too (a board seen from below).
    void Slab(FMapSurf& S, const FVector& C, const FVector& H, float Yaw, const FColor& Col)
    {
        S.Box(C, H, Yaw, Col);
        const FQuat Q(FRotator(0.f, Yaw, 0.f));
        auto P = [&](float X, float Y) { return C + Q.RotateVector(FVector(X * H.X, Y * H.Y, -H.Z)); };
        S.Face(P(-1, -1), P(1, -1), P(1, 1), P(-1, 1), -FVector::UpVector, Col);
    }
    // A straight tube from A to B (no lumps), Sides round.
    void Tube(FMapSurf& S, const FVector& A, const FVector& B, float R, int32 Sides, const FColor& Col) { const FVector Pts[] = {A, B}; S.Pipe(Pts, R, R, Sides, 1, Col, 0.f, nullptr, nullptr, 0.f); }
    // (2026-12-07, the user: everything he can reach from the vortex needs its collision) A tube's collision: short yawed boxes
    // along it, each as wide as the tube and as tall as its rise over the piece.
    void SolidTube(FMapSurf& Solid, const FVector& A, const FVector& B, float R)
    {
        const FVector D = B - A; const int32 N = FMath::Max(1, FMath::CeilToInt(static_cast<float>(D.Size()) / FMath::Max(3.f * R, 25.f)));
        const float Yaw = D.SizeSquared2D() > 1.f ? FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)) : 0.f;
        const float Hx = static_cast<float>(D.Size2D()) / N * .5f, Hz = FMath::Abs(static_cast<float>(D.Z)) / N * .5f;
        for (int32 I = 0; I < N; ++I) Solid.Box(A + D * ((I + .5f) / N), FVector(Hx + R * .6f, R * .85f, Hz + R * .85f), Yaw, FColor::White);
    }
    // A round thing's collision (a lathe about a vertical axis): two boxes, square and turned 45, R across, from Z0 to Z1 over C.
    void SolidRound(FMapSurf& Solid, const FVector& C, float R, float Z0, float Z1)
    {
        for (const float Yw : {0.f, 45.f}) Solid.Box(C + FVector(0, 0, (Z0 + Z1) * .5f), FVector(R * .88f, R * .88f, (Z1 - Z0) * .5f), Yw, FColor::White);
    }
    // A flat ring (annulus) at height Z facing Up (or down), R0 to R1, Segs round, about local C.
    void Annulus(FMapSurf& S, const FVector& C, float R0, float R1, int32 Segs, bool bUp, const FColor& Col)
    {
        const FVector Nn = bUp ? FVector::UpVector : -FVector::UpVector;
        for (int32 J = 0; J < Segs; ++J)
        {
            const float A = 2 * PI * J / Segs, B = 2 * PI * (J + 1) / Segs;
            const FVector Da(FMath::Cos(A), FMath::Sin(A), 0.f), Db(FMath::Cos(B), FMath::Sin(B), 0.f);
            S.Face(C + Da * R0, C + Db * R0, C + Db * R1, C + Da * R1, Nn, Col);
        }
    }
    // A cylinder's side between Z0 and Z1 (local, about C), facing in or out.
    void Wall(FMapSurf& S, const FVector& C, float R, float Z0, float Z1, int32 Segs, bool bIn, const FColor& Col)
    {
        for (int32 J = 0; J < Segs; ++J)
        {
            const float A = 2 * PI * J / Segs, B = 2 * PI * (J + 1) / Segs, M = (A + B) * .5f;
            const FVector Da(FMath::Cos(A), FMath::Sin(A), 0.f), Db(FMath::Cos(B), FMath::Sin(B), 0.f), Dm(FMath::Cos(M), FMath::Sin(M), 0.f);
            S.Face(C + Da * R + FVector(0, 0, Z0), C + Db * R + FVector(0, 0, Z0), C + Db * R + FVector(0, 0, Z1), C + Da * R + FVector(0, 0, Z1), bIn ? -Dm : Dm, Col);
        }
    }
    // A ring of boxes as collision: from R0 to R1 between Z0 and Z1 (local, about C), N round.
    void SolidRing(FMapSurf& Solid, const FVector& C, float R0, float R1, float Z0, float Z1, int32 N)
    {
        for (int32 I = 0; I < N; ++I)
        {
            const float A = 2 * PI * (I + .5f) / N; const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f);
            Solid.Box(C + D * ((R0 + R1) * .5f) + FVector(0, 0, (Z0 + Z1) * .5f), FVector((R1 - R0) * .5f, R1 * FMath::Tan(PI / N) + 8.f, (Z1 - Z0) * .5f), FMath::RadiansToDegrees(A), WallStone);
        }
    }
    // A giant's book lying flat: its middle on the floor at C (bottom), Len along Yaw, Wid across (spine on its -Y side), Th thick.
    void BookFlat(FMapSurf& S, FMapSurf* Solid, const FVector& C, float Len, float Wid, float Th, float Yaw, const FColor& Cover)
    {
        const FQuat Q(FRotator(0.f, Yaw, 0.f)); const float B = FMath::Max(2.f, Th * .07f);
        auto At = [&](float X, float Y, float Z) { return C + Q.RotateVector(FVector(X, Y, Z)); };
        S.Box(At(0, 0, B * .5f), FVector(Len * .5f + 2.f, Wid * .5f + 2.f, B * .5f), Yaw, Cover);
        S.Box(At(0, 0, Th - B * .5f), FVector(Len * .5f + 2.f, Wid * .5f + 2.f, B * .5f), Yaw, Cover);
        S.Box(At(0, -Wid * .5f + B * .5f, Th * .5f), FVector(Len * .5f + 2.f, B * .5f + 1.f, Th * .5f), Yaw, Cover);
        S.Box(At(0, B * .3f, Th * .5f), FVector(Len * .5f - .5f, Wid * .5f - B * .3f, Th * .5f - B), Yaw, Parchment);
        if (Solid) Solid->Box(At(0, 0, Th * .5f), FVector(Len * .5f + 2.f, Wid * .5f + 2.f, Th * .5f), Yaw, Cover);
    }
    // A book standing on a shelf: its foot's middle at C, its spine facing Out (horizontal), Thick along the shelf, Deep back, Tall.
    void BookStand(FMapSurf& S, const FVector& C, const FVector& Out, float Thick, float Deep, float Tall, float Lean, const FColor& Cover)
    {
        const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Out.Y, Out.X));
        const FVector Ce = C + FVector(0, 0, Tall * .5f) + FVector(-Out.Y, Out.X, 0.f) * Lean;
        S.Box(Ce, FVector(Deep * .5f, Thick * .5f, Tall * .5f), Yaw, Cover);
        S.Box(Ce + FVector(0, 0, Tall * .5f + .3f) - Out * 2.f, FVector(Deep * .5f - 3.f, Thick * .5f - 2.f, .5f), Yaw, Parchment);
    }
    // A pile of books, lying, each turned a little; returns its top.
    float BookPile(FMapSurf& S, FMapSurf* Solid, const FVector& C, int32 N, float Yaw, float Size = 1.f)
    {
        float Z = 0;
        for (int32 I = 0; I < N; ++I)
        {
            const float L = Rs.FRandRange(125.f, 165.f) * Size, Wd = Rs.FRandRange(90.f, 115.f) * Size, Th = Rs.FRandRange(30.f, 38.f) * Size;
            const FColor Cov = K(KCloth, Rs.FRandRange(.05f, .45f), Rs.FRandRange(.02f, .14f), Rs.FRandRange(.02f, .2f));
            BookFlat(S, Solid, C + FVector(Rs.FRandRange(-6.f, 6.f), Rs.FRandRange(-6.f, 6.f), Z), L, Wd, Th, Yaw + Rs.FRandRange(-12.f, 12.f), Cov);
            Z += Th;
        }
        return Z;
    }
    // A scroll lying at C (its middle, on the floor) along Yaw, Len long; tied with a ribbon.
    void Scroll(FMapSurf& S, const FVector& C, float Len, float Yaw, float R = 16.f, FMapSurf* Solid = nullptr)
    {
        const FVector D = FRotator(0.f, Yaw, 0.f).Vector();
        if (Solid) Solid->Box(C + FVector(0, 0, R), FVector(Len * .5f + 10.f, R, R), Yaw, Parchment);
        Tube(S, C + FVector(0, 0, R) - D * Len * .5f, C + FVector(0, 0, R) + D * Len * .5f, R, 10, Parchment);
        Tube(S, C + FVector(0, 0, R) - D * 6.f, C + FVector(0, 0, R) + D * 6.f, R + 1.5f, 10, K(KCloth, .45f, .03f, .03f));
        for (const float E : {-1.f, 1.f}) Tube(S, C + FVector(0, 0, R) + D * (Len * .5f * E), C + FVector(0, 0, R) + D * (Len * .5f + 10.f) * E, R * .35f, 8, DarkTimber);
    }
    // A sheet of parchment on the floor, curling at one end.
    void Sheet(FMapSurf& S, const FVector& C, float W, float L, float Yaw)
    {
        const FQuat Q(FRotator(0.f, Yaw, 0.f)); auto At = [&](float X, float Y, float Z) { return C + Q.RotateVector(FVector(X, Y, Z)); };
        S.Face(At(-L * .5f, -W * .5f, .6f), At(L * .3f, -W * .5f, .6f), At(L * .3f, W * .5f, .6f), At(-L * .5f, W * .5f, .6f), FVector::UpVector, Parchment);
        S.Face(At(L * .3f, -W * .5f, .6f), At(L * .5f, -W * .5f, 14.f), At(L * .5f, W * .5f, 14.f), At(L * .3f, W * .5f, .6f), Q.RotateVector(FVector(-.5f, 0, 1)).GetSafeNormal(), Parchment);
    }
    // A pointed lancet of stained glass on a wall facing In (horizontal, into the room), its foot's middle at C: width W, height H to
    // where its head starts; a stone frame round it.
    void Lancet(FMapSurf& S, const FVector& C, const FVector& In, float W, float H, const FColor& Frame)
    {
        const FVector Side(-In.Y, In.X, 0.f); constexpr int32 N = 10;
        auto Top = [&](float X) { const float U = FMath::Abs(X) / (W * .5f); return H + W * .75f * FMath::Sqrt(FMath::Max(0.f, 1.f - U * U)) * (1.f - .35f * U); };
        for (int32 J = 0; J < N; ++J)
        {
            const float Xa = -W * .5f + W * J / N, Xb = Xa + W / N;
            S.Face(C + Side * Xa + In * 3.f, C + Side * Xb + In * 3.f, C + Side * Xb + In * 3.f + FVector(0, 0, Top(Xb)), C + Side * Xa + In * 3.f + FVector(0, 0, Top(Xa)), In, Glass);
        }
        const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(In.Y, In.X));
        for (const float Sd : {-1.f, 1.f}) S.Box(C + Side * (Sd * (W * .5f + 14.f)) + In * 8.f + FVector(0, 0, H * .5f), FVector(10.f, 16.f, H * .5f + 10.f), Yaw, Frame);
        S.Box(C + In * 8.f + FVector(0, 0, -10.f), FVector(14.f, W * .5f + 32.f, 12.f), Yaw, Frame);
        // the leading's middle mullion and a transom
        S.Box(C + In * 5.f + FVector(0, 0, (H + W * .7f) * .5f), FVector(2.f, 4.f, (H + W * .7f) * .5f), Yaw, Iron);
        S.Box(C + In * 5.f + FVector(0, 0, H * .55f), FVector(2.f, W * .5f, 4.f), Yaw, Iron);
    }
    // A hanging banner on a wall facing In: its rod's middle at C, W wide, L long, a swallowtail hem.
    void Banner(FMapSurf& S, const FVector& C, const FVector& In, float W, float L, const FColor& Cloth)
    {
        const FVector Side(-In.Y, In.X, 0.f); constexpr int32 N = 8;
        for (int32 J = 0; J < N; ++J)
        {
            const float Xa = -W * .5f + W * J / N, Xb = Xa + W / N;
            auto Hem = [&](float X) { return L - W * .45f * (1.f - FMath::Abs(X) / (W * .5f)); };
            const float Fa = 6.f * FMath::Sin(J * 1.3f), Fb = 6.f * FMath::Sin((J + 1) * 1.3f);
            S.Face(C + Side * Xa + In * (8.f + Fa), C + Side * Xb + In * (8.f + Fb), C + Side * Xb + In * (8.f + Fb) - FVector(0, 0, Hem(Xb)), C + Side * Xa + In * (8.f + Fa) - FVector(0, 0, Hem(Xa)), In, Cloth);
        }
        Tube(S, C + In * 10.f - Side * (W * .5f + 25.f), C + In * 10.f + Side * (W * .5f + 25.f), 7.f, 8, Gold);
        for (const float Sd : {-1.f, 1.f}) S.Box(C + In * 10.f + Side * (Sd * (W * .5f + 30.f)), FVector(9.f, 9.f, 9.f), 0.f, Gold);
    }
    // A chain of links hanging from Top down to Bottom.
    void Chain(FMapSurf& S, const FVector& Top, const FVector& Bottom)
    {
        const float L = FVector::Dist(Top, Bottom); const int32 N = FMath::Max(1, FMath::RoundToInt(L / 34.f));
        for (int32 I = 0; I < N; ++I)
        {
            const FVector P = FMath::Lerp(Top, Bottom, (I + .5f) / N);
            S.Box(P, I % 2 ? FVector(3.f, 9.f, 20.f) : FVector(9.f, 3.f, 20.f), 0.f, Iron);
        }
    }
    // A barrel standing at C: R its belly, H tall, with iron hoops.
    void Barrel(FMapSurf& S, FMapSurf& Solid, const FVector& C, float R, float H)
    {
        const FVector2D Pr[] = {{R * .82f, H}, {R * .95f, H * .78f}, {R, H * .5f}, {R * .95f, H * .22f}, {R * .82f, 0.f}};
        S.LatheSmooth(C, Pr, 20, K(KTimber, .5f, .36f, .22f), 3);
        Annulus(S, C + FVector(0, 0, H - 3.f), 0.f, R * .8f, 20, true, K(KTimber, .45f, .32f, .2f));
        for (const float U : {.1f, .3f, .7f, .9f})
        {
            const float Rr = R * (U < .5f ? FMath::Lerp(.84f, .98f, U / .5f) : FMath::Lerp(.98f, .84f, (U - .5f) / .5f)) + 2.f;
            Wall(S, C, Rr, H * U - 6.f, H * U + 6.f, 20, false, Iron);
        }
        Solid.Box(C + FVector(0, 0, H * .5f), FVector(R * .9f, R * .9f, H * .5f), 0.f, Iron);
        Solid.Box(C + FVector(0, 0, H * .5f), FVector(R * .9f, R * .9f, H * .5f), 45.f, Iron);
    }
    // A crate at C (its foot's middle): a box with plank faces and battens on its edges.
    void Crate(FMapSurf& S, FMapSurf& Solid, const FVector& C, float Hs, float Yaw)
    {
        SolidBox(S, Solid, C + FVector(0, 0, Hs), FVector(Hs, Hs, Hs), Yaw, K(KTimber, .62f, .48f, .32f));
        const FQuat Q(FRotator(0.f, Yaw, 0.f));
        for (const float X : {-1.f, 1.f}) for (const float Y : {-1.f, 1.f})
            S.Box(C + Q.RotateVector(FVector(X * Hs, Y * Hs, Hs)), FVector(9.f, 9.f, Hs + 1.f), Yaw, DarkTimber);
        for (const float Z : {0.f, 2.f}) for (const float X : {-1.f, 1.f})
        {
            S.Box(C + Q.RotateVector(FVector(X * Hs, 0, Z * Hs)), FVector(9.f, Hs, 9.f), Yaw, DarkTimber);
            S.Box(C + Q.RotateVector(FVector(0, X * Hs, Z * Hs)), FVector(Hs, 9.f, 9.f), Yaw, DarkTimber);
        }
    }
    // A feather lying at C along Yaw: a shaft and a vane, L long.
    void FeatherAt(FMapSurf& S, const FVector& C, float L, float Yaw, const FColor& Col)
    {
        const FQuat Q(FRotator(0.f, Yaw, 0.f)); auto At = [&](float X, float Y, float Z) { return C + Q.RotateVector(FVector(X, Y, Z)); };
        constexpr int32 N = 6;
        for (int32 I = 0; I < N; ++I)
        {
            const float U0 = float(I) / N, U1 = float(I + 1) / N;
            auto Wd = [&](float U) { return L * .16f * FMath::Sin(PI * FMath::Min(1.f, U * 1.1f)) + 1.f; };
            const float X0 = -L * .5f + L * U0, X1 = -L * .5f + L * U1, Z0 = 1.f + 5.f * U0 * U0, Z1 = 1.f + 5.f * U1 * U1;
            S.Face(At(X0, -Wd(U0), Z0), At(X1, -Wd(U1), Z1), At(X1, Wd(U1) * .7f, Z1 + 1.f), At(X0, Wd(U0) * .7f, Z0 + 1.f), FVector::UpVector, Col);
        }
        Tube(S, At(-L * .62f, 0, 1.f), At(L * .5f, 0, 7.f), 1.2f, 4, Bone);
    }
    // A lying bone (a prey's leftovers): a shaft with knobbed ends.
    void BoneAt(FMapSurf& S, const FVector& C, float L, float Yaw)
    {
        const FVector D = FRotator(0.f, Yaw, 0.f).Vector(); const float R = L * .06f;
        Tube(S, C + FVector(0, 0, R) - D * L * .5f, C + FVector(0, 0, R) + D * L * .5f, R, 8, Bone);
        for (const float E : {-1.f, 1.f})
        {
            const FVector2D Pr[] = {{0.f, R * 2.4f}, {R * 1.4f, R * 1.6f}, {R * 1.5f, R}, {R * 1.2f, R * .2f}, {0.f, 0.f}};
            S.LatheSmooth(C + D * (L * .5f * E), Pr, 10, Bone, 2);
        }
    }
    // A wall of the hexagonal hall, facing in: from corner A to corner B (local, at the floor), up to Top; an arched opening in its
    // middle when OpenW > 0 (half width, its spring), as seen; strips so the arch's curve is followed.
    void HexWall(FMapSurf& S, const FVector& A, const FVector& B, const FVector& In, float Top, float OpenHalf, float Spring)
    {
        constexpr int32 N = 24; const FVector Mid = (A + B) * .5f, Along = (B - A).GetSafeNormal(); const float Half = FVector::Dist(A, B) * .5f;
        auto Bottom = [&](float X) { if (OpenHalf <= 0.f || FMath::Abs(X) >= OpenHalf) return 0.f; return Spring + FMath::Sqrt(FMath::Max(0.f, OpenHalf * OpenHalf - X * X)); };
        for (int32 J = 0; J < N; ++J)
        {
            float Xa = -Half + 2 * Half * J / N, Xb = Xa + 2 * Half / N;
            if (OpenHalf > 0.f) { if (Xa < -OpenHalf && Xb > -OpenHalf) Xb = -OpenHalf; if (Xa < OpenHalf && Xb > OpenHalf) Xa = OpenHalf; }
            const float Ba = Bottom(Xa + .01f * (Xb - Xa)), Bb = Bottom(Xb - .01f * (Xb - Xa));
            S.Face(Mid + Along * Xa + FVector(0, 0, Ba), Mid + Along * Xb + FVector(0, 0, Bb), Mid + Along * Xb + FVector(0, 0, Top), Mid + Along * Xa + FVector(0, 0, Top), In, WallStone);
        }
        if (OpenHalf > 0.f)   // (the strips either side of the opening that the loop's clipped ends leave)
            for (const float Sd : {-1.f, 1.f})
            {
                const float X0 = Sd * OpenHalf, X1 = Sd * (OpenHalf + 2 * Half / N);
                if (FMath::Abs(X1) > Half) continue;
                S.Face(Mid + Along * X0, Mid + Along * X1, Mid + Along * X1 + FVector(0, 0, Top), Mid + Along * X0 + FVector(0, 0, Top), In, WallStone);
            }
    }
}

const FeyTowerInside::FLayout& FeyTowerInside::Layout() { return GLayout; }

int32 FeyTowerInside::FloorOf(float LocalZ)
{
    const float Z = LocalZ - GLayout.Hub.Z;
    if (Z < -200.f) return -1;
    return Z < HallTop ? 0 : Z < StudyTop ? 1 : 2;
}

bool FeyTowerInside::Inside(const FVector& L)
{
    const float R = FVector::Dist2D(L, GLayout.Hub), Z = L.Z - GLayout.Hub.Z;
    return Z > -100.f && Z < HatBase && R < (Z < HallTop ? HallCorner : Z < StudyTop ? StudyR + 50.f : AerieEdge);
}

bool FeyTowerInside::OnDesk(const FVector& L, float Margin, float Above)
{
    const FVector D = FQuat(FRotator(0.f, -GLayout.DeskYaw, 0.f)).RotateVector(L - GLayout.DeskC);
    return FMath::Abs(D.X) < GLayout.DeskHalf.X + Margin && FMath::Abs(D.Y) < GLayout.DeskHalf.Y + Margin && D.Z > -40.f && D.Z < Above;
}

void FeyTowerInside::Build(FMapSurf& S, FMapSurf& Solid, FMapSurf& Curtain, const FVector2D& Hub, float Foot, const FVector2D& Face)
{
    Rs.Initialize(6123);
    F.Hub = Hub; F.Fx = Face.GetSafeNormal(); F.Fy = FVector2D(-F.Fx.Y, F.Fx.X); F.Foot = Foot; F.Yaw0 = FMath::RadiansToDegrees(FMath::Atan2(F.Fx.Y, F.Fx.X));
    FLayout& L = GLayout; L = FLayout();
    L.Hub = FVector(Hub.X, Hub.Y, Foot); L.Face = FVector(F.Fx.X, F.Fx.Y, 0.f); L.Yaw0 = F.Yaw0;
    const FVector Axis(Hub.X, Hub.Y, Foot);

    // ================================================================== the hall (level 1): hexagonal, 30.5 m high
    {
        // Corners at 30 + 60k degrees, so a wall's middle faces the entrance (Th 0).
        FVector Corner[6]; for (int32 Kc = 0; Kc < 6; ++Kc) Corner[Kc] = F.Polar(HallCorner, 30.f + 60.f * Kc, 0.f);
        // The floor: flagstones (the stone's own courses), and its collision.
        for (int32 Kc = 0; Kc < 6; ++Kc)
        {
            const FVector& A = Corner[(Kc + 5) % 6]; const FVector& B = Corner[Kc];
            S.Face(Axis, A, B, Axis, FVector::UpVector, FloorStone);
            Solid.Face(Axis, A, B, Axis, FVector::UpVector, FloorStone);
            Solid.Face(Axis + FVector(0, 0, -40.f), A + FVector(0, 0, -40.f), B + FVector(0, 0, -40.f), Axis + FVector(0, 0, -40.f), -FVector::UpVector, FloorStone);
        }
        // The walls: the entrance (Th 0) with the vestibule's arch; their collision as thick slabs behind them.
        const float Spring = ArchH - ArchW * .5f + 60.f;
        for (int32 Kw = 0; Kw < 6; ++Kw)
        {
            const float Th = 60.f * Kw; const FVector In = -F.Dir(Th);
            HexWall(S, Corner[(Kw + 5) % 6], Corner[Kw], In, HallTop, Kw == 0 ? ArchW * .5f : 0.f, Spring);
            const float Half = HallCorner * .5f + 30.f;
            if (Kw == 0)
                for (const float Sd : {-1.f, 1.f})
                {
                    const float Mid = Sd * (ArchW * .5f + (Half - ArchW * .5f) * .5f);
                    Solid.Box(F.At(HallApothem + 60.f, Mid, HallTop * .5f), FVector(60.f, (Half - ArchW * .5f) * .5f, HallTop * .5f), F.Yaw(0), WallStone);
                }
            else Solid.Box(F.Polar(HallApothem + 60.f, Th, HallTop * .5f), FVector(60.f, Half, HallTop * .5f), F.Yaw(Th), WallStone);
            // stone pilasters at the corners, a cornice and a skirting
            S.Box(F.Polar(HallCorner - 60.f, 30.f + Th, HallTop * .5f), FVector(80.f, 80.f, HallTop * .5f), F.Yaw(30.f + Th), K(KStone, .7f, .7f, .68f));
            Solid.Box(F.Polar(HallCorner - 60.f, 30.f + Th, HallTop * .5f), FVector(80.f, 80.f, HallTop * .5f), F.Yaw(30.f + Th), WallStone);
            const FVector Mw = (Corner[(Kw + 5) % 6] + Corner[Kw]) * .5f;
            S.Box(Mw + FVector(0, 0, HallTop - 90.f) + In * 30.f, FVector(30.f, HallCorner * .5f, 50.f), F.Yaw(Th), K(KStone, .66f, .66f, .64f));
            if (Kw != 0) S.Box(Mw + FVector(0, 0, 18.f) + In * 10.f, FVector(10.f, HallCorner * .5f - 80.f, 18.f), F.Yaw(Th), K(KStone, .6f, .6f, .58f));
            // two tall lancets of stained glass in each wall but the entrance's, a starred banner between them
            if (Kw != 0)
            {
                const FVector Side(-In.Y, In.X, 0.f);
                for (const float Sd : {-1.f, 1.f}) Lancet(S, Mw + Side * (Sd * 430.f) + FVector(0, 0, 700.f), In, 230.f, 1250.f, K(KStone, .6f, .6f, .58f));
                Banner(S, Mw + FVector(0, 0, 2350.f), In, 280.f, Kw == 3 ? 1300.f : 950.f, Kw % 2 ? BlueStars : PurpleStars);
            }
        }
        // The ceiling (30.5 m): dark planks round the opening, twelve beams out from a ring round the opening and a ring further
        // out; the slab's edge round the opening, a brass rim under it; the slab as collision (the study's floor on it).
        {
            constexpr int32 Segs = 48;
            for (int32 J = 0; J < Segs; ++J)
            {
                const float A = 2 * PI * J / Segs, B = 2 * PI * (J + 1) / Segs;
                auto Edge = [&](float An) { const float Rel = FMath::Fmod(An - FMath::DegreesToRadians(F.Yaw0) + PI / 6 + 20 * PI, PI / 3) - PI / 6; return HallApothem / FMath::Cos(Rel); };
                const FVector Da(FMath::Cos(A), FMath::Sin(A), 0.f), Db(FMath::Cos(B), FMath::Sin(B), 0.f), Z(0, 0, HallTop);
                S.Face(Axis + Da * HoleR + Z, Axis + Db * HoleR + Z, Axis + Db * Edge(B) + Z, Axis + Da * Edge(A) + Z, -FVector::UpVector, DarkPlank);
            }
            Wall(S, Axis, HoleR, HallTop, StudyFloor, 32, true, WallStone);
            Wall(S, Axis, HoleR + 4.f, HallTop - 40.f, HallTop + 2.f, 32, true, Gold);
            Annulus(S, Axis + FVector(0, 0, HallTop - 40.f), HoleR, HoleR + 34.f, 32, false, Gold);
            for (int32 I = 0; I < 12; ++I)
            {
                const float Th = 15.f + 30.f * I; const float R0 = HoleR + 40.f, R1 = HallApothem - 10.f;
                Slab(S, F.Polar((R0 + R1) * .5f, Th, HallTop - 45.f), FVector((R1 - R0) * .5f, 32.f, 45.f), F.Yaw(Th), Timber);
            }
            for (const float Rr : {HoleR + 60.f, 950.f}) for (int32 I = 0; I < 24; ++I)
            {
                const float Th = 15.f * I;
                Slab(S, F.Polar(Rr, Th, HallTop - 60.f), FVector(28.f, Rr * FMath::Tan(PI / 24) + 6.f, 30.f), F.Yaw(Th), DarkTimber);
            }
            SolidRing(Solid, Axis, HoleR, HallCorner, HallTop, StudyFloor, 32);
        }
        // The rune ring round the vortex's foot, flush with the floor.
        Annulus(S, Axis + FVector(0, 0, .6f), HoleR - 40.f, HoleR, 48, true, Crystal);
        Annulus(S, Axis + FVector(0, 0, .5f), HoleR, HoleR + 60.f, 48, true, K(KStone, .5f, .52f, .56f));
        // The rug from the curtain toward the vortex: deep teal with a gold border.
        {
            const float X0 = 520.f, X1 = HallApothem - 60.f, Hw = 330.f;
            S.Face(F.At(X0, -Hw, .8f), F.At(X1, -Hw, .8f), F.At(X1, Hw, .8f), F.At(X0, Hw, .8f), FVector::UpVector, Teal);
            for (const float Sd : {-1.f, 1.f}) S.Face(F.At(X0, Sd * (Hw - 40.f), 1.f), F.At(X1, Sd * (Hw - 40.f), 1.f), F.At(X1, Sd * (Hw - 20.f), 1.f), F.At(X0, Sd * (Hw - 20.f), 1.f), FVector::UpVector, K(KCloth, .55f, .38f, .08f));
            S.Face(F.At(X0 + 20.f, -Hw + 20.f, 1.f), F.At(X0 + 40.f, -Hw + 20.f, 1.f), F.At(X0 + 40.f, Hw - 20.f, 1.f), F.At(X0 + 20.f, Hw - 20.f, 1.f), FVector::UpVector, K(KCloth, .55f, .38f, .08f));
        }
        // The great round table (diameter 8.4 m, its top 3.1 m up) on six turned legs, and the stone chair before it.
        const FVector Tc = F.At(-520.f, 560.f, 0.f); const float TableR = 420.f, TableTop = 310.f;
        {
            const FVector2D Top[] = {{TableR, TableTop}, {TableR + 6.f, TableTop - 12.f}, {TableR, TableTop - 32.f}, {TableR - 40.f, TableTop - 36.f}};
            S.LatheSmooth(Tc, Top, 48, K(KTimber, .62f, .44f, .28f), 2);
            Annulus(S, Tc + FVector(0, 0, TableTop), 0.f, TableR, 48, true, K(KPlank, .9f, .72f, .55f));
            Annulus(S, Tc + FVector(0, 0, TableTop - 36.f), 0.f, TableR - 40.f, 32, false, DarkPlank);
            Wall(S, Tc, TableR - 60.f, TableTop - 110.f, TableTop - 36.f, 32, false, Timber);   // the apron
            for (int32 I = 0; I < 6; ++I)
            {
                const float A = 2 * PI * I / 6 + .3f; const FVector P = Tc + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * (TableR - 90.f);
                const FVector2D Leg[] = {{30.f, TableTop - 36.f}, {34.f, TableTop - 70.f}, {24.f, TableTop - 120.f}, {38.f, 150.f}, {24.f, 90.f}, {30.f, 30.f}, {40.f, 0.f}};
                S.LatheSmooth(P, Leg, 14, Timber, 3);
                Solid.Box(P + FVector(0, 0, TableTop * .5f), FVector(30.f, 30.f, TableTop * .5f), 0.f, Timber);
            }
            for (const float Yw : {0.f, 22.5f, 45.f, 67.5f}) Solid.Box(Tc + FVector(0, 0, TableTop - 18.f), FVector(TableR * .92f, TableR * .38f, 18.f), F.Yaw0 + Yw, Timber);
            for (const float Yw : {90.f, 112.5f, 135.f, 157.5f}) Solid.Box(Tc + FVector(0, 0, TableTop - 18.f), FVector(TableR * .92f, TableR * .38f, 18.f), F.Yaw0 + Yw, Timber);
            // On the table: books, an open book, a scroll, the inkpot and quill, parchment, a little brass armillary, a lantern.
            const FVector Tt = Tc + FVector(0, 0, TableTop);
            BookPile(S, &Solid, Tt + FVector(F.Fx.X, F.Fx.Y, 0) * 120.f + FVector(F.Fy.X, F.Fy.Y, 0) * -150.f, 3, F.Yaw0 + 20.f);
            BookFlat(S, &Solid, Tt + FVector(F.Fx.X, F.Fx.Y, 0) * -180.f + FVector(F.Fy.X, F.Fy.Y, 0) * 90.f, 150.f, 230.f, 10.f, F.Yaw0 - 30.f, Parchment);   // open
            Scroll(S, Tt + FVector(F.Fx.X, F.Fx.Y, 0) * -60.f + FVector(F.Fy.X, F.Fy.Y, 0) * -260.f, 190.f, F.Yaw0 + 70.f, 16.f, &Solid);
            Sheet(S, Tt + FVector(F.Fx.X, F.Fx.Y, 0) * 160.f + FVector(F.Fy.X, F.Fy.Y, 0) * 150.f, 110.f, 150.f, F.Yaw0 + 10.f);
            const FVector Ink = Tt + FVector(F.Fx.X, F.Fx.Y, 0) * 40.f + FVector(F.Fy.X, F.Fy.Y, 0) * 230.f;
            const FVector2D Pot[] = {{0.f, 52.f}, {14.f, 52.f}, {16.f, 44.f}, {34.f, 30.f}, {36.f, 8.f}, {30.f, 0.f}};
            S.LatheSmooth(Ink, Pot, 16, K(KMetal, .05f, .05f, .08f), 3);
            SolidRound(Solid, Ink, 36.f, 0.f, 52.f);
            Tube(S, Ink + FVector(0, 0, 40.f), Ink + FVector(0, 0, 330.f) + FVector(F.Fx.X, F.Fx.Y, 0) * 90.f, 3.f, 6, Bone);   // the quill's shaft
            SolidTube(Solid, Ink + FVector(0, 0, 60.f), Ink + FVector(0, 0, 330.f) + FVector(F.Fx.X, F.Fx.Y, 0) * 90.f, 14.f);   // (with its vane)
            for (int32 I = 0; I < 6; ++I)
            {
                const float U = .35f + I * .1f; const FVector Pq = FMath::Lerp(Ink + FVector(0, 0, 40.f), Ink + FVector(0, 0, 330.f) + FVector(F.Fx.X, F.Fx.Y, 0) * 90.f, U);
                const float Wq = 30.f * FMath::Sin(PI * (U - .3f) / .7f) + 8.f; const FVector Sd = FVector(F.Fy.X, F.Fy.Y, 0) * Wq;
                const FVector Pn = FMath::Lerp(Ink + FVector(0, 0, 40.f), Ink + FVector(0, 0, 330.f) + FVector(F.Fx.X, F.Fx.Y, 0) * 90.f, U + .1f);
                S.Face(Pq - Sd, Pn - Sd, Pn + Sd * .6f, Pq + Sd * .6f, FVector(F.Fx.X, F.Fx.Y, 0), Feather);
            }
            const FVector Ar = Tt + FVector(F.Fx.X, F.Fx.Y, 0) * -150.f + FVector(F.Fy.X, F.Fy.Y, 0) * -100.f;
            const FVector2D Stand[] = {{0.f, 70.f}, {6.f, 66.f}, {6.f, 20.f}, {30.f, 6.f}, {32.f, 0.f}};
            S.LatheSmooth(Ar, Stand, 12, Brass, 2);
            SolidRound(Solid, Ar, 32.f, 0.f, 70.f); SolidRound(Solid, Ar, 52.f, 70.f, 170.f);
            for (int32 I = 0; I < 3; ++I)
            {
                const float Tilt = 25.f + 55.f * I; constexpr int32 N = 24; const FVector Cc = Ar + FVector(0, 0, 120.f);
                const FQuat Q = FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(40.f * I)) * FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(Tilt));
                for (int32 J = 0; J < N; ++J)
                {
                    const float A = 2 * PI * J / N, B = 2 * PI * (J + 1) / N;
                    Tube(S, Cc + Q.RotateVector(FVector(FMath::Cos(A), FMath::Sin(A), 0) * 48.f), Cc + Q.RotateVector(FVector(FMath::Cos(B), FMath::Sin(B), 0) * 48.f), 2.5f, 5, Gold);
                }
            }
            L.Cigarettes.Add(Tt + FVector(F.Fx.X, F.Fx.Y, 0) * 60.f + FVector(F.Fy.X, F.Fy.Y, 0) * -40.f + FVector(0, 0, 12.f));
            L.HallLamps.Add(Tt + FVector(F.Fx.X, F.Fx.Y, 0) * -40.f + FVector(F.Fy.X, F.Fy.Y, 0) * 120.f + FVector(0, 0, 110.f));
            // the lantern itself on the table
            const FVector Ln = L.HallLamps.Last() - FVector(0, 0, 110.f);
            for (const float Ox : {-1.f, 1.f}) for (const float Oy : {-1.f, 1.f}) S.Box(Ln + FVector(Ox * 40.f, Oy * 40.f, 80.f), FVector(4.f, 4.f, 80.f), 0.f, Brass);
            S.Box(Ln + FVector(0, 0, 4.f), FVector(48.f, 48.f, 4.f), 0.f, Brass);
            S.Box(Ln + FVector(0, 0, 162.f), FVector(50.f, 50.f, 6.f), 0.f, Brass);
            S.Box(Ln + FVector(0, 0, 80.f), FVector(28.f, 28.f, 60.f), 0.f, WarmGlow);
            Solid.Box(Ln + FVector(0, 0, 84.f), FVector(50.f, 50.f, 84.f), 0.f, Brass);
        }
        // The stone chair, its back to the wall, facing the table: legs Chuck walks between, a seat 1.9 m up, arms, a tall back.
        {
            const FVector Cc = F.At(-520.f, 1110.f, 0.f); const float Yc = F.Yaw0 - 90.f;   // (facing -Y, toward the table)
            const FQuat Q(FRotator(0.f, Yc, 0.f)); auto At = [&](float X, float Y, float Z) { return Cc + Q.RotateVector(FVector(X, Y, Z)); };
            const FColor Cs = K(KStone, .74f, .72f, .7f);
            for (const float X : {-1.f, 1.f}) for (const float Y : {-1.f, 1.f}) SolidBox(S, Solid, At(X * 90.f, Y * 95.f, 80.f), FVector(22.f, 22.f, 80.f), Yc, Cs);
            SolidBox(S, Solid, At(0, 0, 175.f), FVector(115.f, 120.f, 16.f), Yc, Cs);
            Slab(S, At(0, 0, 175.f), FVector(115.f, 120.f, 16.f), Yc, Cs);
            for (const float Y : {-1.f, 1.f}) SolidBox(S, Solid, At(-10.f, Y * 118.f, 235.f), FVector(100.f, 16.f, 45.f), Yc, Cs);
            SolidBox(S, Solid, At(-105.f, 0, 370.f), FVector(16.f, 125.f, 180.f), Yc, Cs);
            SolidBox(S, Solid, At(-118.f, 0, 560.f), FVector(10.f, 70.f, 20.f), Yc, Cs);
            S.Box(At(-88.f, 0, 400.f), FVector(1.f, 34.f, 34.f), Yc + 45.f, Gold);   // a gold star on its back
            S.Box(At(-88.f, 0, 400.f), FVector(1.f, 50.f, 8.f), Yc, Gold);
            S.Box(At(-88.f, 0, 400.f), FVector(1.f, 8.f, 50.f), Yc, Gold);
            // a cushion on the seat (purple, gold tassels)
            SolidBox(S, Solid, At(0, 0, 199.f), FVector(100.f, 105.f, 8.f), Yc, K(KCloth, .16f, .04f, .28f));
            // Books stepped up to the seat: one, two and three high, then a book on the seat and two, up to the table's edge.
            const float Yaw = F.Yaw0 + 8.f;
            BookPile(S, &Solid, F.At(-250.f, 980.f, 0.f), 1, Yaw);
            BookPile(S, &Solid, F.At(-330.f, 900.f, 0.f), 2, Yaw + 30.f);
            BookPile(S, &Solid, F.At(-420.f, 960.f, 0.f), 3, Yaw - 15.f);
            BookPile(S, &Solid, At(30.f, 40.f, 207.f), 2, Yaw);
        }
        // The six crystal spheres on long iron chains from the ceiling, each in a gold cage: the hall's light.
        L.CrystalR = 130.f;
        for (int32 I = 0; I < 6; ++I)
        {
            const float Th = 30.f + 60.f * I, Z = 1700.f + 260.f * ((I * 7) % 3);
            const FVector C = F.Polar(950.f, Th, Z); L.Crystals.Add(C);
            S.LatheSmooth(C - FVector(0, 0, L.CrystalR), TArray<FVector2D>({{0.f, 2 * L.CrystalR}, {L.CrystalR * .72f, L.CrystalR * 1.7f}, {L.CrystalR, L.CrystalR}, {L.CrystalR * .72f, L.CrystalR * .3f}, {0.f, 0.f}}), 24, Crystal, 3);
            for (int32 Rg = 0; Rg < 3; ++Rg)
            {
                constexpr int32 N = 28; const FQuat Q = FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(60.f * Rg + Th)) * FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(Rg == 2 ? 90.f : 70.f));
                for (int32 J = 0; J < N; ++J)
                {
                    const float A = 2 * PI * J / N, B = 2 * PI * (J + 1) / N; const float Rr = L.CrystalR + 18.f;
                    const FVector Pa = Rg == 2 ? FVector(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, 0) : Q.RotateVector(FVector(FMath::Cos(A), FMath::Sin(A), 0) * Rr);
                    const FVector Pb = Rg == 2 ? FVector(FMath::Cos(B) * Rr, FMath::Sin(B) * Rr, 0) : Q.RotateVector(FVector(FMath::Cos(B), FMath::Sin(B), 0) * Rr);
                    Tube(S, C + Pa, C + Pb, 4.f, 5, Gold);
                }
            }
            const FVector2D Cap[] = {{0.f, 60.f}, {22.f, 50.f}, {46.f, 18.f}, {40.f, 0.f}};
            S.LatheSmooth(C + FVector(0, 0, L.CrystalR + 6.f), Cap, 14, Gold, 2);
            S.LatheSmooth(C - FVector(0, 0, L.CrystalR + 50.f), TArray<FVector2D>({{14.f, 44.f}, {10.f, 20.f}, {0.f, 0.f}}), 10, Gold, 2);   // a finial below
            Chain(S, C + FVector(0, 0, L.CrystalR + 66.f), FVector(C.X, C.Y, Foot + HallTop - 60.f));
            SolidRound(Solid, C, L.CrystalR + 20.f, -L.CrystalR - 50.f, L.CrystalR + 66.f);   // the sphere in its cage, cap and finial
            Solid.Box((C + FVector(0, 0, L.CrystalR + 66.f) + FVector(C.X, C.Y, Foot + HallTop - 60.f)) * .5f, FVector(10.f, 10.f, static_cast<float>(Foot + HallTop - 60.f - C.Z - L.CrystalR - 66.f) * .5f), 0.f, Iron);
            S.Box(FVector(C.X, C.Y, Foot + HallTop - 52.f), FVector(26.f, 26.f, 8.f), 0.f, Iron);
        }
        // Scattered about: a tall leaning stack of books, an open book left lying like a tent (he walks under it), scrolls,
        // parchment, a brass globe on its stand, big potion jars, a pair of crates, cushions.
        {
            BookPile(S, &Solid, F.Polar(1080.f, 200.f, 0.f), 6, F.Yaw(200.f));
            BookPile(S, &Solid, F.Polar(1150.f, 230.f, 0.f), 4, F.Yaw(250.f));
            BookPile(S, &Solid, F.Polar(800.f, 285.f, 0.f), 2, F.Yaw(300.f));
            // the tent: two covers leaning together over a spine 80 cm up, pages below
            {
                const FVector C = F.Polar(820.f, 135.f, 0.f); const float Yt = F.Yaw(135.f) + 20.f; const FQuat Q(FRotator(0.f, Yt, 0.f));
                auto At = [&](float X, float Y, float Z) { return C + Q.RotateVector(FVector(X, Y, Z)); };
                const FColor Cov = K(KCloth, .35f, .05f, .05f);
                for (const float Sd : {-1.f, 1.f})
                {
                    S.Face(At(-85.f, 0, 82.f), At(85.f, 0, 82.f), At(85.f, Sd * 118.f, 0.f), At(-85.f, Sd * 118.f, 0.f), Q.RotateVector(FVector(0, Sd * .57f, .82f)), Cov);
                    Solid.Face(At(-85.f, 0, 84.f), At(85.f, 0, 84.f), At(85.f, Sd * 120.f, 0.f), At(-85.f, Sd * 120.f, 0.f), Q.RotateVector(FVector(0, Sd * .57f, .82f)), Cov);
                    S.Face(At(-80.f, 0, 76.f), At(80.f, 0, 76.f), At(80.f, Sd * 104.f, 6.f), At(-80.f, Sd * 104.f, 6.f), Q.RotateVector(FVector(0, -Sd * .57f, -.82f)), Parchment);
                    Solid.Box(At(0, Sd * 112.f, 12.f), FVector(85.f, 6.f, 12.f), Yt, Cov);
                }
            }
            Scroll(S, F.Polar(700.f, 160.f, 0.f), 200.f, F.Yaw(160.f) + 60.f, 16.f, &Solid);
            Scroll(S, F.Polar(1000.f, 320.f, 0.f), 170.f, F.Yaw(320.f) - 20.f, 13.f, &Solid);
            Scroll(S, F.Polar(1040.f, 325.f, 0.f), 150.f, F.Yaw(325.f) + 70.f, 12.f, &Solid);
            Sheet(S, F.Polar(600.f, 100.f, 0.f), 110.f, 150.f, F.Yaw(100.f) + 30.f);
            Sheet(S, F.Polar(680.f, 70.f, 0.f), 110.f, 150.f, F.Yaw(70.f) - 50.f);
            Sheet(S, F.Polar(560.f, 245.f, 0.f), 110.f, 150.f, F.Yaw(245.f) + 15.f);
            // the globe
            {
                const FVector G = F.Polar(1050.f, 290.f, 0.f);
                for (int32 I = 0; I < 3; ++I) { const float A = 2 * PI * I / 3; Tube(S, G + FVector(FMath::Cos(A), FMath::Sin(A), 0) * 120.f, G + FVector(0, 0, 230.f), 10.f, 6, Brass); SolidTube(Solid, G + FVector(FMath::Cos(A), FMath::Sin(A), 0) * 120.f, G + FVector(0, 0, 230.f), 12.f); }
                const FVector Gc = G + FVector(0, 0, 400.f);
                SolidRound(Solid, Gc, 150.f, -150.f, 150.f); SolidRound(Solid, Gc, 110.f, -172.f, 172.f);   // the globe and its meridian
                S.LatheSmooth(Gc - FVector(0, 0, 150.f), TArray<FVector2D>({{0.f, 300.f}, {106.f, 256.f}, {150.f, 150.f}, {106.f, 44.f}, {0.f, 0.f}}), 28, K(KCloth, .08f, .22f, .26f), 3);
                for (int32 J = 0; J < 32; ++J)
                {
                    const float A = PI * J / 32, B = PI * (J + 1) / 32; const FVector Sd = F.Dir(200.f);
                    Tube(S, Gc + (Sd * FMath::Cos(A) + FVector(0, 0, FMath::Sin(A))) * 166.f * 1.f, Gc + (Sd * FMath::Cos(B) + FVector(0, 0, FMath::Sin(B))) * 166.f, 6.f, 5, Brass);
                    Tube(S, Gc + (Sd * FMath::Cos(A + PI) + FVector(0, 0, FMath::Sin(A + PI))) * 166.f, Gc + (Sd * FMath::Cos(B + PI) + FVector(0, 0, FMath::Sin(B + PI))) * 166.f, 6.f, 5, Brass);
                }
            }
            // potion jars by the wall: glass that glows, corked
            for (int32 I = 0; I < 4; ++I)
            {
                const FVector P = F.Polar(1180.f, 70.f + I * 9.f, 0.f); const float Sz = Rs.FRandRange(.8f, 1.3f);
                const FColor Gl = I % 2 ? K(KGlow, .55f, .2f, 1.f) : K(KGlow, .1f, .85f, .6f);
                const FVector2D Jar[] = {{0.f, 150.f * Sz}, {20.f * Sz, 150.f * Sz}, {18.f * Sz, 120.f * Sz}, {55.f * Sz, 80.f * Sz}, {60.f * Sz, 30.f * Sz}, {50.f * Sz, 0.f}};
                S.LatheSmooth(P, Jar, 18, Gl, 3);
                S.LatheSmooth(P + FVector(0, 0, 145.f * Sz), TArray<FVector2D>({{0.f, 26.f * Sz}, {22.f * Sz, 22.f * Sz}, {20.f * Sz, 0.f}}), 10, DarkTimber, 2);
                Solid.Box(P + FVector(0, 0, 75.f * Sz), FVector(50.f * Sz, 50.f * Sz, 75.f * Sz), 0.f, Gl);
                if (I == 1) L.HallLamps.Add(P + FVector(0, 0, 120.f));
            }
            Crate(S, Solid, F.Polar(1120.f, 255.f, 0.f), 120.f, F.Yaw(255.f) + 10.f);
            Crate(S, Solid, F.Polar(1120.f, 255.f, 240.f) - FVector(0, 0, 0), 80.f, F.Yaw(255.f) - 20.f);
            for (int32 I = 0; I < 2; ++I) S.LatheSmooth(F.Polar(900.f + I * 180.f, 45.f + I * 6.f, 0.f), TArray<FVector2D>({{0.f, 60.f}, {80.f, 52.f}, {115.f, 30.f}, {110.f, 8.f}, {0.f, 0.f}}), 20, I ? K(KCloth, .4f, .05f, .05f) : K(KCloth, .15f, .05f, .3f), 3, .75f);
            for (int32 I = 0; I < 2; ++I) SolidRound(Solid, F.Polar(900.f + I * 180.f, 45.f + I * 6.f, 0.f), 105.f, 0.f, 45.f);
        }
        L.HallSpot = F.At(HallApothem - 260.f, 0.f, 0.f); L.HallSpotYaw = F.Yaw0 + 180.f;
    }

    // ================================================================== the study (level 2): round, warm, cluttered
    const float S0 = StudyFloor;
    {
        const FVector Base = Axis + FVector(0, 0, S0);
        // The floor: planks round the opening, a rune ring flush round it, and a wide rim of stone; its collision is the slab under it.
        Annulus(S, Base, HoleR + 40.f, StudyR, 64, true, Plank);
        Annulus(S, Base + FVector(0, 0, .5f), HoleR, HoleR + 40.f, 48, true, Crystal);
        // The wall: stone, grey-blue; eight timber posts with braces; the ceiling's planks and beams; collision ring.
        Wall(S, Axis, StudyR, S0, StudyTop, 64, true, K(KStone, .66f, .68f, .76f));
        SolidRing(Solid, Axis, StudyR, StudyR + 120.f, S0, StudyTop, 40);
        for (int32 I = 0; I < 8; ++I)
        {
            const float Th = 22.5f + 45.f * I;
            S.Box(F.Polar(StudyR - 35.f, Th, (S0 + StudyTop) * .5f), FVector(35.f, 45.f, (StudyTop - S0) * .5f), F.Yaw(Th), Timber);
            Solid.Box(F.Polar(StudyR - 35.f, Th, (S0 + StudyTop) * .5f), FVector(35.f, 45.f, (StudyTop - S0) * .5f), F.Yaw(Th), Timber);
            const FVector Pa = F.Polar(StudyR - 60.f, Th, StudyTop - 500.f), Pb = F.Polar(StudyR - 420.f, Th, StudyTop - 60.f);
            Tube(S, Pa, Pb, 26.f, 6, Timber); SolidTube(Solid, Pa, Pb, 26.f);
        }
        {
            constexpr int32 Segs = 48;
            Annulus(S, Axis + FVector(0, 0, StudyTop), HoleR, StudyR, Segs, false, DarkPlank);
            Wall(S, Axis, HoleR, StudyTop, AerieFloor, 32, true, WallStone);
            for (int32 I = 0; I < 16; ++I) { const float Th = 22.5f * I; Slab(S, F.Polar((HoleR + StudyR) * .5f + 20.f, Th, StudyTop - 40.f), FVector((StudyR - HoleR) * .5f - 20.f, 30.f, 40.f), F.Yaw(Th), DarkTimber); }
            Wall(S, Axis, HoleR + 4.f, StudyTop - 40.f, StudyTop + 2.f, 32, true, Gold);
            SolidRing(Solid, Axis, HoleR, AerieEdge, StudyTop, AerieFloor, 32);
        }
        // The shelves at 20, 40 and 60 ft (6.1, 12.2, 18.3 m) round the back of the room, packed with books standing; each a ledge
        // he can walk along in front of them. Ladders lean up to them.
        constexpr float ShelfFrom = 128.f, ShelfTo = 232.f, ShelfDeep = 160.f;
        for (const float Zs : {610.f, 1220.f, 1830.f})
        {
            const int32 N = 26;
            for (int32 I = 0; I < N; ++I)
            {
                const float Th0 = FMath::Lerp(ShelfFrom, ShelfTo, float(I) / N), Th1 = FMath::Lerp(ShelfFrom, ShelfTo, float(I + 1) / N), Tm = (Th0 + Th1) * .5f;
                const float Half = (StudyR - ShelfDeep * .5f) * FMath::DegreesToRadians(Th1 - Th0) * .5f + 4.f;
                Slab(S, F.Polar(StudyR - ShelfDeep * .5f, Tm, S0 + Zs - 14.f), FVector(ShelfDeep * .5f, Half, 14.f), F.Yaw(Tm), Timber);
                Solid.Box(F.Polar(StudyR - ShelfDeep * .5f, Tm, S0 + Zs - 14.f), FVector(ShelfDeep * .5f, Half, 14.f), F.Yaw(Tm), Timber);
                Solid.Box(F.Polar(StudyR - 56.f, Tm, S0 + Zs + 84.f), FVector(56.f, Half, 84.f), F.Yaw(Tm), Timber);   // the books' rows (to their fronts and tallest)
            }
            for (int32 I = 0; I <= 6; ++I)   // uprights
            {
                const float Th = FMath::Lerp(ShelfFrom, ShelfTo, I / 6.f);
                SolidBox(S, Solid, F.Polar(StudyR - ShelfDeep * .5f, Th, S0 + Zs + 270.f), FVector(ShelfDeep * .5f, 12.f, 284.f), F.Yaw(Th), Timber);
            }
            // the books, along the shelf, spines out
            float Th = ShelfFrom + .6f;
            while (Th < ShelfTo - .6f)
            {
                const float Thick = Rs.FRandRange(14.f, 34.f), Tall = Rs.FRandRange(90.f, 165.f), Deep = Rs.FRandRange(70.f, 98.f);
                const float Rb = StudyR - 8.f - Deep * .5f; const float Step = FMath::RadiansToDegrees((Thick + .8f) / Rb);
                if (Rs.FRand() < .04f) { Th += Step * 2.f; continue; }   // a gap
                const FVector Out = -F.Dir(Th + Step * .5f);
                const FColor Cov = K(KCloth, Rs.FRandRange(.04f, .5f), Rs.FRandRange(.02f, .2f), Rs.FRandRange(.02f, .25f));
                BookStand(S, F.Polar(Rb, Th + Step * .5f, S0 + Zs), Out, Thick, Deep, Tall, 0.f, Rs.FRand() < .12f ? K(KCloth, .55f, .4f, .1f) : Cov);
                Th += Step;
            }
            L.Cigarettes.Add(F.Polar(StudyR - ShelfDeep + 24.f, Zs < 700.f ? 140.f : Zs < 1300.f ? 205.f : 175.f, S0 + Zs + 10.f));
        }
        // the ladders: floor to the first shelf, floor to the second, floor to the third (a giant's: rails and widely set rungs).
        // (2026-12-07, the user: too big for him to climb) Solid, but not climbable; the shelves are reached from the vortex.
        auto Ladder = [&](float Th, float Zs, float LadderR)
        {
            const FVector2D Rail0 = FVector2D(LadderR, 0), Rail1 = FVector2D(StudyR - ShelfDeep - 6.f, Zs + 120.f);
            const FVector Side = F.Dir(Th + 90.f);
            for (const float Sd : {-1.f, 1.f}) { Tube(S, F.Polar(Rail0.X, Th, S0) + Side * (Sd * 60.f), F.Polar(Rail1.X, Th, S0 + Rail1.Y) + Side * (Sd * 60.f), 9.f, 8, Timber); SolidTube(Solid, F.Polar(Rail0.X, Th, S0) + Side * (Sd * 60.f), F.Polar(Rail1.X, Th, S0 + Rail1.Y) + Side * (Sd * 60.f), 9.f); }
            for (float Z = 120.f; Z < Zs + 80.f; Z += 120.f)
            {
                const float U = Z / (Zs + 120.f); const float Rr = FMath::Lerp(Rail0.X, Rail1.X, U);
                Tube(S, F.Polar(Rr, Th, S0 + Z) - Side * 60.f, F.Polar(Rr, Th, S0 + Z) + Side * 60.f, 6.f, 6, Timber);
                SolidTube(Solid, F.Polar(Rr, Th, S0 + Z) - Side * 60.f, F.Polar(Rr, Th, S0 + Z) + Side * 60.f, 6.f);
            }
        };
        Ladder(150.f, 610.f, StudyR - ShelfDeep - 180.f);
        Ladder(214.f, 1220.f, StudyR - ShelfDeep - 300.f);
        Ladder(182.f, 1830.f, StudyR - ShelfDeep - 420.f);
        // The stained-glass windows, tall and narrow, round the front of the room (over the bed, the desk and the chest).
        for (const float Th : {-95.f, -20.f, 30.f, 95.f})
        {
            Lancet(S, F.Polar(StudyR - 6.f, Th, S0 + 760.f), -F.Dir(Th), 200.f, 1300.f, Timber);
            L.StudyWindows.Add(F.Polar(StudyR - 200.f, Th, S0 + 1450.f));
        }
        // The bed (8.2 m long, its mattress 2.3 m up) along the wall at Th 60, blankets falling to the floor on the room's side; he
        // climbs the fall onto it. The headboard, posts, pillows; a starred coverlet.
        {
            const float Th = 62.f; const FVector In = -F.Dir(Th), Along = F.Dir(Th + 90.f);
            const FVector Bc = F.Polar(StudyR - 330.f, Th, S0); const float Yb = F.Yaw(Th);
            const FQuat Q(FRotator(0.f, Yb, 0.f)); auto At = [&](float X, float Y, float Z) { return Bc + Q.RotateVector(FVector(X, Y, Z)); };   // X out to the wall, Y along
            const float Hx = 300.f, Hy = 410.f, Top = 230.f;
            for (const float X : {-1.f, 1.f}) for (const float Y : {-1.f, 1.f}) SolidBox(S, Solid, At(X * (Hx - 25.f), Y * (Hy - 25.f), Y > 0 ? 260.f : 190.f), FVector(25.f, 25.f, Y > 0 ? 260.f : 190.f), Yb, Timber);
            Slab(S, At(0, 0, 130.f), FVector(Hx - 10.f, Hy - 10.f, 25.f), Yb, Timber);   // the frame
            Solid.Box(At(0, 0, Top * .5f + 40.f), FVector(Hx - 10.f, Hy - 10.f, Top * .5f - 40.f + 10.f), Yb, Timber);   // (all under the mattress solid: he climbs onto it)
            S.Box(At(0, 0, 190.f), FVector(Hx - 20.f, Hy - 20.f, 40.f), Yb, K(KCloth, .7f, .68f, .62f));   // the mattress
            SolidBox(S, Solid, At(10.f, Hy - 40.f, 470.f), FVector(Hx - 10.f, 18.f, 250.f), Yb, Timber);   // the headboard
            SolidBox(S, Solid, At(10.f, Hy - 40.f, 720.f), FVector(Hx + 20.f, 26.f, 18.f), Yb, DarkTimber);
            for (const float X : {-1.f, 1.f}) { S.LatheSmooth(At(X * (Hx - 25.f), Hy - 25.f, 520.f), TArray<FVector2D>({{0.f, 110.f}, {36.f, 78.f}, {42.f, 40.f}, {26.f, 0.f}}), 14, Brass, 2); SolidRound(Solid, At(X * (Hx - 25.f), Hy - 25.f, 0.f), 42.f, 520.f, 630.f); }
            for (const float X : {-.45f, .45f}) { S.LatheSmooth(At(X * Hx, Hy - 120.f, 228.f), TArray<FVector2D>({{0.f, 70.f}, {100.f, 55.f}, {120.f, 30.f}, {100.f, 6.f}, {0.f, 0.f}}), 20, K(KCloth, .82f, .8f, .76f), 3, .55f); SolidRound(Solid, At(X * Hx, Hy - 120.f, 0.f), 100.f, 228.f, 262.f); }
            // the coverlet over the mattress and falling on the room's side (-X) to the floor in folds; a fold back at the top
            const FColor Cover = K(KStars, .03f, .04f, .26f);
            constexpr int32 Ny = 16;
            for (int32 J = 0; J < Ny; ++J)
            {
                const float Ya = -Hy + 2 * Hy * J / Ny - 10.f, Yb2 = Ya + 2 * Hy / Ny;
                auto Fold = [&](float Y) { return 14.f * FMath::Sin(Y * .035f); };
                if (Yb2 < Hy - 160.f) S.Face(At(-Hx - 6.f, Ya, Top + 4.f), At(-Hx - 6.f, Yb2, Top + 4.f), At(Hx - 10.f, Yb2, Top + 4.f), At(Hx - 10.f, Ya, Top + 4.f), FVector::UpVector, Cover);
                const float Bot = 4.f;
                S.Face(At(-Hx - 6.f, Ya, Top + 4.f), At(-Hx - 6.f, Yb2, Top + 4.f), At(-Hx - 36.f - Fold(Yb2), Yb2, Bot), At(-Hx - 36.f - Fold(Ya), Ya, Bot), Q.RotateVector(FVector(-1, 0, .12f)).GetSafeNormal(), Cover);
                S.Face(At(-Hx - 36.f - Fold(Ya), Ya, Bot), At(-Hx - 36.f - Fold(Yb2), Yb2, Bot), At(-Hx - 110.f - Fold(Yb2) * 2.f, Yb2, 1.f), At(-Hx - 110.f - Fold(Ya) * 2.f, Ya, 1.f), FVector::UpVector, Cover);
            }
            S.Box(At(0, Hy - 220.f, Top + 14.f), FVector(Hx - 4.f, 60.f, 10.f), Yb, K(KCloth, .78f, .76f, .7f));   // the sheet's turned-back edge
            // he climbs the blanket's fall at its foot end
            FClimb C; C.Foot = At(-Hx - 70.f, -Hy + 120.f, 0.f); C.Top = At(-Hx + 30.f, -Hy + 120.f, Top + 4.f); C.Lip = At(-Hx - 4.f, -Hy + 120.f, Top + 4.f); C.Out = Q.RotateVector(FVector(-1, 0, 0)); C.HalfWidth = 120.f; C.Side = 100.f;
            L.Climbs.Add(C);
            L.Cigarettes.Add(At(40.f, -60.f, Top + 18.f));
            // a bedside table with a candle lantern and a book
            const FVector Bt = At(-80.f, -Hy - 170.f, 0.f);
            for (const float X : {-1.f, 1.f}) for (const float Y : {-1.f, 1.f}) SolidBox(S, Solid, Bt + Q.RotateVector(FVector(X * 70.f, Y * 70.f, 115.f)), FVector(12.f, 12.f, 115.f), Yb, Timber);
            SolidBox(S, Solid, Bt + FVector(0, 0, 240.f), FVector(95.f, 95.f, 12.f), Yb, Timber);
            Slab(S, Bt + FVector(0, 0, 240.f), FVector(95.f, 95.f, 12.f), Yb, Timber);
            BookFlat(S, &Solid, Bt + FVector(0, 0, 252.f) + In * 30.f, 110.f, 80.f, 22.f, Yb + 15.f, K(KCloth, .3f, .1f, .05f));
            L.StudyLamps.Add(Bt + FVector(0, 0, 340.f) - In * 40.f);
            S.LatheSmooth(Bt + FVector(0, 0, 252.f) - In * 40.f, TArray<FVector2D>({{0.f, 110.f}, {18.f, 104.f}, {30.f, 70.f}, {30.f, 20.f}, {38.f, 0.f}}), 12, Brass, 2);
            SolidRound(Solid, Bt - In * 40.f, 38.f, 252.f, 346.f);
            S.LatheSmooth(Bt + FVector(0, 0, 282.f) - In * 40.f, TArray<FVector2D>({{0.f, 64.f}, {22.f, 50.f}, {24.f, 10.f}, {0.f, 0.f}}), 12, WarmGlow, 2);
        }
        // The writing desk (5.8 m wide, its top 3.1 m up) under the window at Th -40, an open spellbook with circles drawn on its
        // pages, a candle, quills, jars; his stool pushed aside. Zephyros stands at it.
        {
            const float Th = -45.f; const FVector In = -F.Dir(Th); const float Yd = F.Yaw(Th);
            const FVector Dc = F.Polar(StudyR - 190.f, Th, S0); const FQuat Q(FRotator(0.f, Yd, 0.f)); auto At = [&](float X, float Y, float Z) { return Dc + Q.RotateVector(FVector(X, Y, Z)); };
            const float Hx = 145.f, Hy = 290.f, Top = 310.f;
            for (const float X : {-1.f, 1.f}) for (const float Y : {-1.f, 1.f}) SolidBox(S, Solid, At(X * (Hx - 22.f), Y * (Hy - 22.f), (Top - 30.f) * .5f), FVector(22.f, 22.f, (Top - 30.f) * .5f), Yd, Timber);
            SolidBox(S, Solid, At(0, 0, Top - 15.f), FVector(Hx, Hy, 15.f), Yd, K(KPlank, .8f, .6f, .45f));
            Slab(S, At(0, 0, Top - 15.f), FVector(Hx, Hy, 15.f), Yd, K(KPlank, .8f, .6f, .45f));
            SolidBox(S, Solid, At(Hx - 20.f, 0, Top + 140.f), FVector(20.f, Hy, 140.f), Yd, Timber);   // its back with pigeonholes
            Solid.Box(At(Hx - 50.f, 0, Top + 140.f), FVector(30.f, Hy, 140.f), Yd, Timber);   // (and the scrolls in them)
            for (int32 I = 0; I < 6; ++I) S.Box(At(Hx - 45.f, -Hy + 50.f + I * 96.f, Top + 140.f), FVector(6.f, 4.f, 130.f), Yd, DarkTimber);
            for (int32 I = 0; I < 6; ++I) Scroll(S, At(Hx - 60.f, -Hy + 98.f + I * 96.f, Top + 160.f), 70.f, Yd, 10.f);
            for (const float Y : {-1.f, 1.f}) SolidBox(S, Solid, At(0, Y * (Hy - 30.f), 140.f), FVector(Hx - 30.f, 30.f, 110.f), Yd, Timber);   // drawers each side
            // the open spellbook: two pages tilted up from the spine, diagrams on them
            const FVector Sb = At(-40.f, 40.f, Top);
            const FQuat Qs(FRotator(0.f, Yd + 90.f, 0.f)); auto Bs = [&](float X, float Y, float Z) { return Sb + Qs.RotateVector(FVector(X, Y, Z)); };
            for (const float Sd : {-1.f, 1.f})
            {
                S.Face(Bs(-70.f, 0, 6.f), Bs(70.f, 0, 6.f), Bs(70.f, Sd * 110.f, 14.f), Bs(-70.f, Sd * 110.f, 14.f), FVector::UpVector, Parchment);
                S.Face(Bs(-74.f, 0, 2.f), Bs(74.f, 0, 2.f), Bs(74.f, Sd * 116.f, 10.f), Bs(-74.f, Sd * 116.f, 10.f), -FVector::UpVector, K(KCloth, .2f, .04f, .25f));
                for (int32 Rg = 0; Rg < 3; ++Rg)   // circles and a star, inked
                {
                    const FVector Cc = Bs(0, Sd * 55.f, 11.f); const float Rr = 18.f + Rg * 14.f; constexpr int32 N = 20;
                    for (int32 J = 0; J < N; ++J)
                    {
                        const float A = 2 * PI * J / N, B = 2 * PI * (J + 1) / N; const FVector Ax = Qs.RotateVector(FVector(1, 0, 0)), Ay = Qs.RotateVector(FVector(0, 1, 0));
                        const FVector Pa = Cc + (Ax * FMath::Cos(A) + Ay * FMath::Sin(A)) * Rr, Pb = Cc + (Ax * FMath::Cos(B) + Ay * FMath::Sin(B)) * Rr;
                        S.Face(Pa, Pb, Pb + FVector(0, 0, .4f) + (Pb - Cc).GetSafeNormal() * 1.5f, Pa + FVector(0, 0, .4f) + (Pa - Cc).GetSafeNormal() * 1.5f, FVector::UpVector, Rg == 1 ? K(KGlow, .3f, .5f, 1.f) : K(KCloth, .05f, .03f, .02f));
                    }
                }
            }
            BookPile(S, &Solid, At(-30.f, -200.f, Top), 3, Yd + 5.f, .8f);
            const FVector Cd = At(-60.f, 200.f, Top);
            S.LatheSmooth(Cd, TArray<FVector2D>({{0.f, 26.f}, {40.f, 20.f}, {44.f, 6.f}, {30.f, 0.f}}), 14, Brass, 2);
            S.LatheSmooth(Cd + FVector(0, 0, 20.f), TArray<FVector2D>({{0.f, 70.f}, {9.f, 64.f}, {10.f, 0.f}}), 10, K(KCloth, .9f, .85f, .7f), 2);
            S.LatheSmooth(Cd + FVector(0, 0, 86.f), TArray<FVector2D>({{0.f, 22.f}, {5.f, 10.f}, {0.f, 0.f}}), 8, WarmGlow, 2);
            SolidRound(Solid, Cd, 44.f, 0.f, 26.f); SolidRound(Solid, Cd, 12.f, 26.f, 90.f);
            L.StudyLamps.Add(Cd + FVector(0, 0, 120.f));
            L.DeskTop = At(-40.f, 40.f, Top);
            L.DeskC = At(0, 0, Top); L.DeskYaw = Yd; L.DeskHalf = FVector2D(Hx, Hy);
            L.Zephyros = F.Polar(StudyR - 190.f - Hx - 215.f, Th, S0); L.ZephyrosYaw = Yd;   // (before the desk, facing it)
            // his stool, pushed aside: a stout three-legged stool to his size
            const FVector St = F.Polar(StudyR - 560.f, Th - 30.f, S0);
            for (int32 I = 0; I < 3; ++I) { const float A = 2 * PI * I / 3 + .4f; SolidBox(S, Solid, St + FVector(FMath::Cos(A), FMath::Sin(A), 0) * 80.f + FVector(0, 0, 90.f), FVector(16.f, 16.f, 90.f), FMath::RadiansToDegrees(A), Timber); }
            S.LatheSmooth(St + FVector(0, 0, 180.f), TArray<FVector2D>({{0.f, 26.f}, {120.f, 22.f}, {125.f, 6.f}, {110.f, 0.f}}), 24, Timber, 2);
            Solid.Box(St + FVector(0, 0, 193.f), FVector(110.f, 110.f, 13.f), 0.f, Timber);
            BookPile(S, &Solid, St + F.Dir(Th + 60.f) * 230.f, 2, F.Yaw(Th) + 40.f);   // a way up onto it
        }
        // The treasure chest (3.3 m long) at Th 10, its lid a little open with gold showing; coins spilled before it.
        {
            const float Th = 8.f; const FVector Cc = F.Polar(StudyR - 160.f, Th, S0); const float Yc = F.Yaw(Th);
            const FQuat Q(FRotator(0.f, Yc, 0.f)); auto At = [&](float X, float Y, float Z) { return Cc + Q.RotateVector(FVector(X, Y, Z)); };
            SolidBox(S, Solid, At(0, 0, 100.f), FVector(100.f, 165.f, 100.f), Yc, K(KTimber, .45f, .22f, .12f));
            for (const float Y : {-120.f, 0.f, 120.f}) S.Box(At(0, Y, 100.f), FVector(103.f, 10.f, 103.f), Yc, Iron);
            const FQuat Lid = Q * FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(-12.f));
            const FVector Hinge = At(100.f, 0, 200.f);
            for (int32 I = 0; I < 8; ++I)   // its rounded lid as staves
            {
                const float A0 = PI * I / 8, A1 = PI * (I + 1) / 8; auto P = [&](float A, float Y) { return Hinge + Lid.RotateVector(FVector(-100.f + 100.f * FMath::Cos(A) - 0.f, Y, 70.f * FMath::Sin(A))); };
                S.Face(P(A0, -165.f), P(A1, -165.f), P(A1, 165.f), P(A0, 165.f), Lid.RotateVector(FVector(FMath::Cos((A0 + A1) * .5f), 0, FMath::Sin((A0 + A1) * .5f))), K(KTimber, .45f, .22f, .12f));
            }
            S.Box(At(0, 0, 198.f), FVector(96.f, 160.f, 6.f), Yc, Gold);   // the gold inside, glinting at the gap
            Solid.Box(At(0, 0, 230.f), FVector(100.f, 165.f, 30.f), Yc, Iron);
            S.Box(At(-103.f, 0, 170.f), FVector(4.f, 26.f, 34.f), Yc, Gold);   // the lock plate
            for (int32 I = 0; I < 40; ++I)
            {
                const FVector P = At(-130.f - Rs.FRandRange(0.f, 160.f), Rs.FRandRange(-150.f, 150.f), 0.f);
                S.LatheSmooth(P, TArray<FVector2D>({{0.f, 3.5f}, {18.f, 3.f}, {18.f, 0.f}}), 10, Gold, 1);
            }
            S.LatheSmooth(At(-130.f, 40.f, 0.f), TArray<FVector2D>({{0.f, 34.f}, {50.f, 18.f}, {80.f, 0.f}}), 16, Gold, 2);   // a little heap
            SolidRound(Solid, At(-130.f, 40.f, 0.f), 55.f, 0.f, 26.f);
        }
        // The navigation orb's dais at Th 118, the orb itself hovering 3 m up over it (AFeyTowerLife turns its rings).
        {
            const FVector Dc = F.Polar(620.f, 118.f, S0);   // (between the bed and the shelves: clear of the ladders)
            const FVector2D Dais[] = {{0.f, 36.f}, {230.f, 36.f}, {240.f, 28.f}, {250.f, 0.f}};
            S.LatheSmooth(Dc, Dais, 40, K(KStone, .5f, .5f, .55f), 2);
            Annulus(S, Dc + FVector(0, 0, 36.6f), 170.f, 190.f, 40, true, OrbGlow);
            for (int32 I = 0; I < 6; ++I) Solid.Box(Dc + FVector(0, 0, 18.f), FVector(240.f, 100.f, 18.f), 30.f * I, WallStone);
            L.OrbR = 125.f; L.Orb = Dc + FVector(0, 0, 36.f + 300.f + L.OrbR);
            SolidRound(Solid, L.Orb, L.OrbR, -L.OrbR, L.OrbR);   // (it bobs 14 cm; its rings turn inside this)
        }
        // An alchemist's bench at Th -120: potions that glow, a brass telescope on its tripod by the window at Th -95.
        {
            const float Th = -125.f; const FVector Bc = F.Polar(StudyR - 140.f, Th, S0); const float Yb = F.Yaw(Th);
            const FQuat Q(FRotator(0.f, Yb, 0.f)); auto At = [&](float X, float Y, float Z) { return Bc + Q.RotateVector(FVector(X, Y, Z)); };
            for (const float X : {-1.f, 1.f}) for (const float Y : {-1.f, 1.f}) SolidBox(S, Solid, At(X * 90.f, Y * 230.f, 140.f), FVector(16.f, 16.f, 140.f), Yb, Timber);
            SolidBox(S, Solid, At(0, 0, 290.f), FVector(110.f, 260.f, 12.f), Yb, Timber);
            Slab(S, At(0, 0, 290.f), FVector(110.f, 260.f, 12.f), Yb, Timber);
            for (int32 I = 0; I < 7; ++I)
            {
                const FVector P = At(Rs.FRandRange(-50.f, 50.f), -200.f + I * 66.f, 302.f); const float Sz = Rs.FRandRange(.5f, .9f);
                const FColor Gl = I % 3 == 0 ? K(KGlow, .6f, .2f, 1.f) : I % 3 == 1 ? K(KGlow, .15f, .85f, .55f) : K(KGlow, 1.f, .35f, .15f);
                S.LatheSmooth(P, TArray<FVector2D>({{0.f, 150.f * Sz}, {14.f * Sz, 150.f * Sz}, {12.f * Sz, 110.f * Sz}, {50.f * Sz, 60.f * Sz}, {52.f * Sz, 20.f * Sz}, {40.f * Sz, 0.f}}), 14, Gl, 2);
                SolidRound(Solid, P, 52.f * Sz, 0.f, 150.f * Sz);
            }
            L.StudyLamps.Add(At(0, 0, 420.f));
            const FVector Tp = F.Polar(StudyR - 330.f, -98.f, S0);
            for (int32 I = 0; I < 3; ++I) { const float A = 2 * PI * I / 3; Tube(S, Tp + FVector(FMath::Cos(A), FMath::Sin(A), 0) * 140.f, Tp + FVector(0, 0, 420.f), 7.f, 6, DarkTimber); SolidTube(Solid, Tp + FVector(FMath::Cos(A), FMath::Sin(A), 0) * 140.f, Tp + FVector(0, 0, 420.f), 9.f); }
            Tube(S, Tp + FVector(0, 0, 420.f) - F.Dir(-98.f) * 140.f - FVector(0, 0, 70.f), Tp + FVector(0, 0, 420.f) + F.Dir(-98.f) * 200.f + FVector(0, 0, 100.f), 26.f, 14, Brass);
            Tube(S, Tp + FVector(0, 0, 420.f) - F.Dir(-98.f) * 200.f - FVector(0, 0, 100.f), Tp + FVector(0, 0, 420.f) - F.Dir(-98.f) * 140.f - FVector(0, 0, 70.f), 14.f, 10, Brass);
            SolidTube(Solid, Tp + FVector(0, 0, 420.f) - F.Dir(-98.f) * 200.f - FVector(0, 0, 100.f), Tp + FVector(0, 0, 420.f) + F.Dir(-98.f) * 200.f + FVector(0, 0, 100.f), 26.f);
        }
        // The rug: purple with gold stars, between the opening and the bed; books in piles and scrolls about the floor; a lantern
        // on the floor by the shelves; a hanging banner by the bed.
        {
            const float Th = 40.f; const FVector Rc = F.Polar(820.f, Th, S0 + .8f); const FQuat Q(FRotator(0.f, F.Yaw(Th), 0.f));
            auto At = [&](float X, float Y) { return Rc + Q.RotateVector(FVector(X, Y, 0.f)); };
            S.Face(At(-260.f, -380.f), At(260.f, -380.f), At(260.f, 380.f), At(-260.f, 380.f), FVector::UpVector, PurpleStars);
            BookPile(S, &Solid, F.Polar(900.f, 120.f, S0), 4, F.Yaw(120.f));
            BookPile(S, &Solid, F.Polar(1000.f, 104.f, S0), 2, F.Yaw(104.f) + 40.f);
            BookPile(S, &Solid, F.Polar(800.f, 250.f, S0), 5, F.Yaw(250.f) + 15.f);
            BookPile(S, &Solid, F.Polar(560.f, 300.f, S0), 1, F.Yaw(300.f));
            Scroll(S, F.Polar(650.f, 140.f, S0), 180.f, F.Yaw(140.f) + 80.f, 16.f, &Solid);
            Scroll(S, F.Polar(600.f, 330.f, S0), 160.f, F.Yaw(330.f) - 30.f, 13.f, &Solid);
            Sheet(S, F.Polar(520.f, 200.f, S0), 110.f, 150.f, F.Yaw(200.f));
            Sheet(S, F.Polar(700.f, 345.f, S0), 110.f, 150.f, F.Yaw(345.f) + 50.f);
            const FVector Lf = F.Polar(1000.f, 160.f, S0);
            for (const float Ox : {-1.f, 1.f}) for (const float Oy : {-1.f, 1.f}) S.Box(Lf + FVector(Ox * 40.f, Oy * 40.f, 80.f), FVector(4.f, 4.f, 80.f), 0.f, Brass);
            S.Box(Lf + FVector(0, 0, 4.f), FVector(48.f, 48.f, 4.f), 0.f, Brass); S.Box(Lf + FVector(0, 0, 162.f), FVector(50.f, 50.f, 6.f), 0.f, Brass);
            S.Box(Lf + FVector(0, 0, 80.f), FVector(28.f, 28.f, 60.f), 0.f, WarmGlow);
            Solid.Box(Lf + FVector(0, 0, 84.f), FVector(50.f, 50.f, 84.f), 0.f, Brass);
            L.StudyLamps.Add(Lf + FVector(0, 0, 110.f));
            Banner(S, F.Polar(StudyR - 4.f, 112.f, S0 + 1700.f), -F.Dir(112.f), 260.f, 1000.f, BlueStars);
        }
        L.StudySpot = F.Polar(560.f, 150.f, S0); L.StudySpotYaw = F.Yaw(150.f) + 180.f;
    }

    // ================================================================== the Aerie (level 3): under the hat, open to the sky
    {
        const float A0z = AerieFloor; const FVector Base = Axis + FVector(0, 0, A0z);
        Annulus(S, Base, HoleR + 40.f, AerieEdge - 60.f, 64, true, K(KPlank, .8f, .72f, .62f));
        Annulus(S, Base + FVector(0, 0, .5f), HoleR, HoleR + 40.f, 48, true, Crystal);
        // the hat's inside: a cone of dark boards over rafters, a ring beam at its foot
        {
            constexpr int32 Segs = 32; const float Z0 = AerieBand, Z1 = AerieBand + 4200.f, R0 = AerieR + 10.f, R1 = 120.f;
            for (int32 J = 0; J < Segs; ++J)
            {
                const float A = 2 * PI * J / Segs, B = 2 * PI * (J + 1) / Segs, M = (A + B) * .5f;
                const FVector Da(FMath::Cos(A), FMath::Sin(A), 0.f), Db(FMath::Cos(B), FMath::Sin(B), 0.f), Dm(FMath::Cos(M), FMath::Sin(M), 0.f);
                const FVector Nn = (-Dm * (Z1 - Z0) - FVector::UpVector * (R0 - R1)).GetSafeNormal();
                S.Face(Axis + Da * R0 + FVector(0, 0, Z0), Axis + Db * R0 + FVector(0, 0, Z0), Axis + Db * R1 + FVector(0, 0, Z1), Axis + Da * R1 + FVector(0, 0, Z1), Nn, K(KPlank, .42f, .34f, .27f));
            }
            for (int32 I = 0; I < 16; ++I)
            {
                const float A = 2 * PI * I / 16; const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f);
                Tube(S, Axis + D * (R0 - 40.f) + FVector(0, 0, Z0 - 20.f), Axis + D * (R1 + 30.f) + FVector(0, 0, Z1 - 60.f), 30.f, 6, DarkTimber);
            }
            for (const float U : {.0f, .3f, .6f}) Wall(S, Axis, FMath::Lerp(R0, R1, U) - 45.f, FMath::Lerp(Z0, Z1, U) - 70.f, FMath::Lerp(Z0, Z1, U), 32, true, DarkTimber);
        }
        // the four nests, at the diagonals; branches heaped in a broad ring, straw lining a hollow, down and feathers
        L.Nests.Reset();
        for (int32 I = 0; I < 4; ++I)
        {
            const float Th = 45.f + 90.f * I; FNest Ns; Ns.C = F.Polar(870.f, Th, A0z); Ns.R = 330.f; Ns.Yaw = F.Yaw(Th) + 180.f; L.Nests.Add(Ns);
            const FVector C = Ns.C;
            // the straw bed: a low dish
            const FVector2D Bed[] = {{0.f, 30.f}, {180.f, 34.f}, {250.f, 52.f}, {300.f, 30.f}, {310.f, 0.f}};
            S.LatheSmooth(C, Bed, 36, Straw, 3);
            // branches: a ring of long sticks laid crosswise round it, piled three deep, a few sticking out (gaps under them)
            for (int32 Layer = 0; Layer < 3; ++Layer)
                for (int32 J = 0; J < 14; ++J)
                {
                    const float A = 2 * PI * (J + Layer * .37f + Rs.FRandRange(-.15f, .15f)) / 14; const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f), T(-D.Y, D.X, 0.f);
                    const float Rr = Rs.FRandRange(255.f, 320.f), Len = Rs.FRandRange(220.f, 330.f), Z = 22.f + Layer * 26.f + Rs.FRandRange(-6.f, 8.f);
                    const FVector Mid = C + D * Rr + FVector(0, 0, Z);
                    const FVector Pts[] = {Mid - T * Len * .5f + D * Rs.FRandRange(-40.f, 40.f) - FVector(0, 0, 14.f), Mid + D * Rs.FRandRange(-20.f, 20.f), Mid + T * Len * .5f + D * Rs.FRandRange(-40.f, 40.f) - FVector(0, 0, 10.f)};
                    S.Pipe(Pts, Rs.FRandRange(9.f, 14.f), Rs.FRandRange(4.f, 7.f), 6, 3, Twig, I * 10.f + J + Layer * 3.f);
                }
            for (int32 J = 0; J < 5; ++J)   // big sticks leaning out of the heap: low arches he can get under
            {
                const float A = 2 * PI * (J + .5f) / 5 + Th * .01f; const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f);
                const FVector Pts[] = {C + D * 230.f + FVector(0, 0, 70.f), C + D * 400.f + FVector(0, 0, 88.f), C + D * 530.f + FVector(0, 0, 0.f)};
                S.Pipe(Pts, 15.f, 8.f, 7, 4, Twig, 70.f + J);
                SolidTube(Solid, Pts[0], Pts[1], 15.f); SolidTube(Solid, Pts[1], Pts[2], 11.f);
            }
            for (int32 J = 0; J < 12; ++J)   // straw wisps over the rim
            {
                const float A = Rs.FRandRange(0.f, 2 * PI); const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f);
                const FVector Pts[] = {C + D * 200.f + FVector(0, 0, 50.f), C + D * 330.f + FVector(0, 0, 70.f), C + D * 390.f + FVector(0, 0, 8.f)};
                S.Pipe(Pts, 2.f, 1.f, 4, 3, Straw, J * 1.7f, nullptr, nullptr, .05f);
            }
            for (int32 J = 0; J < 8; ++J) FeatherAt(S, C + FVector(Rs.FRandRange(-160.f, 160.f), Rs.FRandRange(-160.f, 160.f), 36.f), Rs.FRandRange(50.f, 110.f), Rs.FRandRange(0.f, 360.f), J % 3 ? Feather : BrownFeather);
            // collision: a low ring wall of heaped sticks (he mantles or catches it) and the dish
            for (int32 J = 0; J < 16; ++J)
            {
                const float A = 2 * PI * (J + .5f) / 16; const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f);
                Solid.Box(C + D * 290.f + FVector(0, 0, 42.f), FVector(55.f, 290.f * FMath::Tan(PI / 16) + 10.f, 42.f), FMath::RadiansToDegrees(A), Twig);
            }
            Solid.Box(C + FVector(0, 0, 16.f), FVector(220.f, 220.f, 16.f), 0.f, Straw);
            Solid.Box(C + FVector(0, 0, 16.f), FVector(220.f, 220.f, 16.f), 45.f, Straw);
        }
        // barrels and crates by the piers, feathers and bones about the floor, a banner on a pier
        Barrel(S, Solid, F.Polar(1120.f, 0.f, A0z) + F.Dir(90.f) * 360.f, 120.f, 360.f);
        Barrel(S, Solid, F.Polar(1080.f, 180.f, A0z) + F.Dir(270.f) * 330.f, 110.f, 330.f);
        Barrel(S, Solid, F.Polar(1150.f, 270.f, A0z) + F.Dir(0.f) * 380.f, 115.f, 350.f);
        Crate(S, Solid, F.Polar(1100.f, 90.f, A0z) + F.Dir(180.f) * 360.f, 125.f, F.Yaw(90.f) + 12.f);
        Crate(S, Solid, F.Polar(1100.f, 90.f, A0z) + F.Dir(180.f) * 360.f + FVector(0, 0, 250.f), 80.f, F.Yaw(90.f) - 20.f);
        Crate(S, Solid, F.Polar(1060.f, 270.f, A0z) + F.Dir(180.f) * 360.f, 110.f, F.Yaw(270.f) + 30.f);
        for (int32 J = 0; J < 30; ++J)
        {
            const float Th = Rs.FRandRange(0.f, 360.f), R = Rs.FRandRange(420.f, 1250.f);
            FeatherAt(S, F.Polar(R, Th, A0z), Rs.FRandRange(45.f, 130.f), Rs.FRandRange(0.f, 360.f), J % 4 ? Feather : BrownFeather);
        }
        for (int32 J = 0; J < 6; ++J) BoneAt(S, F.Polar(Rs.FRandRange(500.f, 1150.f), 45.f + 90.f * (J % 4) + Rs.FRandRange(-30.f, 30.f), A0z), Rs.FRandRange(60.f, 120.f), Rs.FRandRange(0.f, 360.f));
        Banner(S, F.Polar(AerieR - 10.f, 180.f + 22.5f, A0z + 1300.f), -F.Dir(180.f + 22.5f), 230.f, 700.f, BlueStars);
        L.AerieLamps.Add(F.Polar(600.f, 0.f, A0z + 400.f));
        L.AerieSpot = F.Polar(560.f, 0.f, A0z); L.AerieSpotYaw = F.Yaw(0.f) + 180.f;
        L.Cigarettes.Add(F.Polar(1080.f, 90.f, A0z) + F.Dir(180.f) * 360.f + FVector(0, 0, 420.f));
    }

    // ================================================================== the vestibule's curtain, hanging in the hall's arch
    {
        const float Spring = ArchH - ArchW * .5f + 60.f, X = HallApothem + 40.f, Hem = 150.f;
        auto Top = [&](float Y) { const float R = ArchW * .5f; return Spring + FMath::Sqrt(FMath::Max(0.f, R * R - Y * Y)) - 12.f; };
        constexpr int32 Nx = 28, Nz = 12;
        for (const float Sd : {-1.f, 1.f})   // two panels, parted a little at the middle
        {
            const float Y0 = Sd > 0 ? 22.f : -ArchW * .5f, Y1 = Sd > 0 ? ArchW * .5f : -22.f;
            const int32 B = Curtain.V.Num();
            for (int32 Iz = 0; Iz <= Nz; ++Iz)
                for (int32 Ix = 0; Ix <= Nx; ++Ix)
                {
                    const float U = float(Ix) / Nx, Y = FMath::Lerp(Y0, Y1, U), T = Top(Y), V = float(Iz) / Nz, Z = FMath::Lerp(T, Hem, V);
                    const float Fold = 9.f * FMath::Sin(U * 22.f + Sd) * (.4f + .6f * V);
                    const float Part = Sd * 30.f * V * V * (Sd > 0 ? 1.f - U : U);   // (drawn apart a little toward the hem at the middle)
                    Curtain.Vert(F.At(X + Fold, Y + Part, Z), -L.Face, FVector2D(U, V), FColor(255, 255, 255, 255));
                }
            for (int32 Iz = 0; Iz < Nz; ++Iz)
                for (int32 Ix = 0; Ix < Nx; ++Ix)
                {
                    const int32 Q = B + Iz * (Nx + 1) + Ix, R = Q + Nx + 1;
                    Curtain.TriFacing(Q, Q + 1, R + 1, -L.Face); Curtain.TriFacing(Q, R + 1, R, -L.Face);
                }
        }
        Tube(S, F.At(X - 6.f, -ArchW * .5f - 20.f, Spring - 20.f), F.At(X - 6.f, ArchW * .5f + 20.f, Spring - 20.f), 8.f, 8, Gold);   // (a rod across at the spring, the curtain's top above it)
        L.CurtainAt = F.At(X, 0.f, Hem);
    }
}
