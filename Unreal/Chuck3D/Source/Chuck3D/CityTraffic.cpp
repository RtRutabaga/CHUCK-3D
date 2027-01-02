#include "CityTraffic.h"
#include "CitySetting.h"
#include "CityTrike.h"
#include "ChuckCharacter.h"
#include "FeyMesh.h"
#include "ProceduralMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

// The night city's highway traffic (Claude, 2026-12-09). See CityTraffic.h.
using namespace City;

namespace
{
    // M_CityCar's surfaces (Tools/create_city_assets.py): vertex alpha the kind, RGB the tint.
    enum ECarKind : uint8 { CPaint, CGlass, CGlow, CRubber, CChrome, CTrim, CWheelRubber, CWheelChrome };
    FColor KC(ECarKind Kind, float R, float G, float B)
    {
        return FColor(uint8(R * 255.f + .5f), uint8(G * 255.f + .5f), uint8(B * 255.f + .5f), uint8(12 + 25 * Kind));
    }
    // The lanes, west to east (CitySetting.cpp's lane lines): three southbound, three northbound between the medians, two
    // northbound past the viaduct. Each its speed (cm/s) and its pattern: S sedan, T taxi, V van, B bus, in order along it.
    struct FLaneSpec { float X, Dir, Speed; const TCHAR* Pattern; };
    const FLaneSpec LaneSpecs[] = {
        {17575.f, -1.f, 900.f, TEXT("SVSBST")},
        {17925.f, -1.f, 1150.f, TEXT("STSSVS")},
        {18275.f, -1.f, 1450.f, TEXT("SSTSS")},
        {18925.f, 1.f, 1400.f, TEXT("STSSS")},
        {19275.f, 1.f, 1150.f, TEXT("SVSTSS")},
        {19625.f, 1.f, 880.f, TEXT("SBSVTS")},
        {20275.f, 1.f, 760.f, TEXT("TSVS")},
        {20625.f, 1.f, 1000.f, TEXT("SSBST")},
    };
    // (2026-12-12) The day avenue D1's lanes (day-local Y), driving on the right: eastbound south of the centre line, the
    // slower lane by the curb; townish speeds, more taxis, no buses' worth of gaps.
    const FLaneSpec DayLaneSpecs[] = {
        {-675.f, 1.f, 720.f, TEXT("STVSTS")},
        {-225.f, 1.f, 950.f, TEXT("TSSBTS")},
        {225.f, -1.f, 1000.f, TEXT("STTSS")},
        {675.f, -1.f, 780.f, TEXT("SVTSTS")},
    };
    // Past D1's broken ends: how far on the cars go (down into the Astral, hidden past it) and how they go down.
    constexpr float DaySink = 1500.f;
    float SinkZ(float D) { return D <= 0.f ? 0.f : -(.43f * D + 600.f * FMath::Square(D / DaySink)); }
    float SinkSlope(float D) { return D <= 0.f ? 0.f : .43f + 1200.f * D / FMath::Square(DaySink); }
    // Where the loop starts and ends (the bores' back walls, a bus' half length behind them).
    constexpr float WallS = EndS - TunnelBack, WallN = EndN + TunnelBack, Behind = 650.f;
    const FLinearColor Paints[] = {{.012f, .012f, .014f}, {.05f, .052f, .056f}, {.32f, .33f, .34f}, {.015f, .025f, .07f}, {.12f, .015f, .018f},
                                   {.02f, .05f, .03f}, {.6f, .6f, .58f}, {.3f, .25f, .17f}, {.07f, .08f, .1f}};

    // (2027-01-01, the user: "make cars look better in all places they appear") A vehicle as it is built: a lower body (bumpers, flanks
    // with a crease, a hood and a trunk) lofted round its plan, its wheel arches cut out of it and lined; a cabin of panes and pillars
    // on that; tyres and spoked rims (turned by the material at the car's speed), lamps, grille, plates, seams, handles, mirrors.
    // Local: X forward, Y right, Z up, the origin on the road under its middle.
    struct FBody
    {
        float Len = 464.f, HalfW = 90.f, Clear = 24.f, Mid = 64.f, Belt = 96.f, WheelR = 33.f, WheelW = 22.f, Corner = 30.f, Bow = 11.f, Crown = 5.f;
        TArray<FVector2D> Deck;              // (x, z): the lower body's top, rear to front (trunk, waist, hood)
        float Rb = -128.f, Rt = -72.f, Fb = 100.f, Ft = 32.f, Top = 142.f, Wb = 78.f, Wt = 60.f;   // the cabin: rear and front at its foot and its roof, half widths
        TArray<FVector2D> Panes;             // the side panes, as fractions of the cabin's length from its rear
        TArray<float> Wheels, Seams, Handles;
        FVector2D Door = FVector2D(-14.f, 66.f), Head = FVector2D(66.f, 79.f), Tail = FVector2D(68.f, 84.f), Grille = FVector2D(46.f, 63.f);
        int32 Spokes = 5;
        bool bBox = false, bBus = false, bLitInside = false, bDark = false;
        int32 Open = 0;                      // a front door standing open: +1 the right, -1 the left
        FColor Paint = FColor::Black, Glass = KC(CGlass, .25f, .3f, .33f);
    };
    FColor CarTrim(float G = .025f) { return KC(CTrim, G, G, G * 1.05f); }
    float DeckAt(const FBody& B, float X)
    {
        if (X <= B.Deck[0].X) return B.Deck[0].Y;
        for (int32 I = 0; I + 1 < B.Deck.Num(); ++I)
            if (X <= B.Deck[I + 1].X)
            {
                auto Slope = [&](int32 K) { const FVector2D D = B.Deck[FMath::Min(K + 1, B.Deck.Num() - 1)] - B.Deck[FMath::Max(K - 1, 0)]; return static_cast<float>(D.Y / FMath::Max(1., D.X)); };
                const float W = B.Deck[I + 1].X - B.Deck[I].X; return FMath::CubicInterp<float, float>(B.Deck[I].Y, Slope(I) * W, B.Deck[I + 1].Y, Slope(I + 1) * W, (X - B.Deck[I].X) / FMath::Max(1.f, W));
            }
        return B.Deck.Last().Y;
    }
    // The hood, the trunk and the waist arch over toward the middle, one surface from the flanks to the nose.
    float TopAt(const FBody& B, float X, float Y) { return DeckAt(B, X) + B.Crown * (1.f - FMath::Square(FMath::Min(1.f, FMath::Abs(Y) / (B.HalfW - 11.f)))); }
    // A right half, its columns from the middle of the tail round the flank to the middle of the nose, its rows going up and in to the
    // middle line; the left half is its mirror.
    struct FHalf
    {
        int32 Nc = 0, Nl = 0; TArray<FVector> P, N;
        void Init(int32 C, int32 L) { Nc = C; Nl = L; P.SetNumZeroed(C * L); N.SetNumZeroed(C * L); }
        FVector& At(int32 C, int32 L) { return P[C * Nl + L]; }
        const FVector& At(int32 C, int32 L) const { return P[C * Nl + L]; }
        void Smooth()
        {
            for (int32 C = 0; C + 1 < Nc; ++C) for (int32 L = 0; L + 1 < Nl; ++L)
            {
                const FVector F = FVector::CrossProduct(At(C, L + 1) + At(C + 1, L + 1) - At(C, L) - At(C + 1, L), At(C + 1, L) + At(C + 1, L + 1) - At(C, L) - At(C, L + 1));
                for (const int32 K : {C * Nl + L, C * Nl + L + 1, (C + 1) * Nl + L, (C + 1) * Nl + L + 1}) N[K] += F;
            }
            for (int32 K = 0; K < P.Num(); ++K) { if (FMath::Abs(P[K].Y) < .01f) N[K].Y = 0.f; if (!N[K].Normalize()) N[K] = FVector(0, P[K].Y > .01f ? 1 : 0, P[K].Y > .01f ? 0 : 1); }
        }
        FVector Mix(const TArray<FVector>& A, float C, float L) const
        {
            const int32 C0 = FMath::Clamp(FMath::FloorToInt(C), 0, Nc - 2), L0 = FMath::Clamp(FMath::FloorToInt(L), 0, Nl - 2); const float U = FMath::Clamp(C - C0, 0.f, 1.f), W = FMath::Clamp(L - L0, 0.f, 1.f);
            return FMath::Lerp(FMath::Lerp(A[C0 * Nl + L0], A[(C0 + 1) * Nl + L0], U), FMath::Lerp(A[C0 * Nl + L0 + 1], A[(C0 + 1) * Nl + L0 + 1], U), W);
        }
        float Row(float C, float Z, int32 Rows) const { for (int32 L = 0; L + 1 < Rows; ++L) { const float A = Mix(P, C, L).Z, B = Mix(P, C, L + 1).Z; if (Z <= B) return L + FMath::Clamp((Z - A) / FMath::Max(.01f, B - A), 0.f, 1.f); } return Rows - 1.f; }
    };
    FVector CarFlip(const FVector& V) { return FVector(V.X, -V.Y, V.Z); }
    void CarQuad(FMapSurf& S, const FVector (&P)[4], const FVector (&N)[4], const FVector2D (&Uv)[4], const FColor& Col, bool bFlip)
    {
        int32 I[4]; FVector M(0); for (int32 K = 0; K < 4; ++K) { const FVector Nn = bFlip ? CarFlip(N[K]) : N[K]; I[K] = S.Vert(bFlip ? CarFlip(P[K]) : P[K], Nn, Uv[K], Col); M += Nn; }
        if (FVector::CrossProduct(P[1] - P[0], P[2] - P[0]).SizeSquared() > .0004f) S.TriFacing(I[0], I[1], I[2], M);
        if (FVector::CrossProduct(P[2] - P[0], P[3] - P[0]).SizeSquared() > .0004f) S.TriFacing(I[0], I[2], I[3], M);
    }
    FVector2D CarUv(float X, float V) { return FVector2D(20.f + X / 100.f, V); }   // (the material's: where on the vehicle; wheels and plain boxes are under 5)
    // A rounded lump: mirror shells, handles.
    void Pod(FMapSurf& S, const FVector& C, const FVector& H, const FColor& Col, float Ex = 3.5f, int32 Na = 12, int32 Nb = 6)
    {
        auto Sp = [&](float V) { return FMath::Sign(V) * FMath::Pow(FMath::Abs(V), 2.f / Ex); };
        const int32 Base = S.V.Num();
        for (int32 J = 0; J <= Nb; ++J) for (int32 I = 0; I <= Na; ++I)
        {
            const float A = 2.f * PI * I / Na, E = PI * (float(J) / Nb - .5f);
            const FVector D(Sp(FMath::Cos(E)) * Sp(FMath::Cos(A)), Sp(FMath::Cos(E)) * Sp(FMath::Sin(A)), Sp(FMath::Sin(E)));
            const FVector Nn = FVector(FMath::Sign(D.X) * FMath::Pow(FMath::Abs(D.X), Ex - 1.f) / H.X, FMath::Sign(D.Y) * FMath::Pow(FMath::Abs(D.Y), Ex - 1.f) / H.Y, FMath::Sign(D.Z) * FMath::Pow(FMath::Abs(D.Z), Ex - 1.f) / H.Z).GetSafeNormal();
            S.Vert(C + D * H, Nn, CarUv(C.X, 1.f), Col);
        }
        for (int32 J = 0; J < Nb; ++J) for (int32 I = 0; I < Na; ++I)
        {
            const int32 A = Base + J * (Na + 1) + I, B = A + 1, D = A + Na + 1, E = D + 1; const FVector M = S.N[A] + S.N[B] + S.N[D] + S.N[E];
            if (J > 0) S.TriFacing(A, B, E, M); if (J < Nb - 1) S.TriFacing(A, E, D, M);
        }
    }
    void Lamp(FMapSurf& S, const FVector& C, const FVector& H, const FColor& Col) { S.Box(C, H, 0.f, Col); }
    // A tyre with its shoulders and its side wall, a rim with a lip, a barrel, a brake disc and spokes. Its UVs are where on the wheel
    // (from its axle, m), by which M_CityCar turns it.
    void Wheel(FMapSurf& S, const FVector& C, float R, float W, float Side, int32 Spokes, bool bBus)
    {
        constexpr int32 N = 30; const float Rr = bBus ? .6f : .7f, H = W * .5f;
        const FColor Tyre = KC(CWheelRubber, .022f, .022f, .023f), Wall = KC(CWheelRubber, .032f, .032f, .033f), Rim = KC(CWheelChrome, .5f, .51f, .53f), Dark = KC(CWheelRubber, .012f, .012f, .012f), Disc = KC(CWheelChrome, .2f, .2f, .21f);
        auto V = [&](float A, float Rad, float Y, const FVector& Nn, const FColor& Col) { const FVector D(FMath::Cos(A), 0, FMath::Sin(A)); return S.Vert(C + D * Rad + FVector(0, Side * Y, 0), (D * Nn.X + FVector(0, Side * Nn.Y, 0)).GetSafeNormal(), FVector2D(D.X * Rad, D.Z * Rad) / 100.f, Col); };
        struct FRing { float R0, Y0, R1, Y1, Nr0, Ny0, Nr1, Ny1; FColor Col; };
        const FRing Rings[] = {{.72f, -H, .95f, -H, 0, -1, .3f, -1, Wall}, {.95f, -H, 1.f, -H + 3.f, .3f, -1, 1, -.2f, Tyre}, {1.f, -H + 3.f, 1.f, H - 3.f, 1, 0, 1, 0, Tyre}, {1.f, H - 3.f, .95f, H, 1, .2f, .4f, 1, Tyre}, {.95f, H, Rr + .03f, H - .3f, .35f, 1, -.1f, 1, Wall},
                               {Rr + .03f, H - .3f, Rr + .01f, H + .6f, .5f, 1, 0, 1, Rim}, {Rr + .01f, H + .6f, Rr - .035f, H - .6f, 0, 1, -.7f, 1, Rim}, {Rr - .035f, H - .6f, Rr - .06f, H - 11.f, -1, .2f, -1, 0, Rim}, {Rr - .06f, H - 11.f, .02f, H - 11.f, 0, 1, 0, 1, Dark}, {.46f, H - 8.5f, .2f, H - 8.5f, 0, 1, 0, 1, Disc}};
        for (const FRing& G : Rings) for (int32 I = 0; I < N; ++I)
        {
            const float A0 = 2.f * PI * I / N, A1 = 2.f * PI * (I + 1) / N, Am = (A0 + A1) * .5f; const FVector N0(G.Nr0, G.Ny0, 0), N1(G.Nr1, G.Ny1, 0);
            const int32 P0 = V(A0, R * G.R0, G.Y0, N0, G.Col), P1 = V(A1, R * G.R0, G.Y0, N0, G.Col), P2 = V(A1, R * G.R1, G.Y1, N1, G.Col), P3 = V(A0, R * G.R1, G.Y1, N1, G.Col);
            const FVector F = FVector(FMath::Cos(Am), 0, FMath::Sin(Am)) * (G.Nr0 + G.Nr1) + FVector(0, Side * (G.Ny0 + G.Ny1), 0); S.TriFacing(P0, P1, P2, F); S.TriFacing(P0, P2, P3, F);
        }
        auto Bar = [&](float A, float Ra, float Rb_, float Wa, float Wb_, float Ya, float Yb, float Deep)   // a spoke, its face and its two sides
        {
            const FVector D(FMath::Cos(A), 0, FMath::Sin(A)), T(-D.Z, 0, D.X), O(0, Side, 0);
            const FVector Q[4] = {D * Ra - T * Wa + O * Ya, D * Ra + T * Wa + O * Ya, D * Rb_ + T * Wb_ + O * Yb, D * Rb_ - T * Wb_ + O * Yb};
            auto Put = [&](const FVector& P, const FVector& Nn) { return S.Vert(C + P, Nn, FVector2D(P.X, P.Z) / 100.f, Rim); };
            { const int32 I0 = Put(Q[0], (O - T * .35f).GetSafeNormal()), I1 = Put(Q[1], (O + T * .35f).GetSafeNormal()), I2 = Put(Q[2], (O + T * .35f).GetSafeNormal()), I3 = Put(Q[3], (O - T * .35f).GetSafeNormal()); S.TriFacing(I0, I1, I2, O); S.TriFacing(I0, I2, I3, O); }
            for (const float Sg : {-1.f, 1.f}) { const FVector& E0 = Sg < 0 ? Q[0] : Q[1]; const FVector& E1 = Sg < 0 ? Q[3] : Q[2]; const int32 I0 = Put(E0, T * Sg), I1 = Put(E1, T * Sg), I2 = Put(E1 - O * Deep, T * Sg), I3 = Put(E0 - O * Deep, T * Sg); S.TriFacing(I0, I1, I2, T * Sg); S.TriFacing(I0, I2, I3, T * Sg); }
        };
        for (int32 K = 0; K < Spokes; ++K)
        {
            const float A = 2.f * PI * (K + .25f) / Spokes;
            if (bBus) Bar(A, R * .2f, R * (Rr - .02f), 4.2f, 5.4f, H - 5.f, H - 1.f, 3.f);
            else for (const float Sg : {-1.f, 1.f}) Bar(A + Sg * .15f, R * .12f, R * (Rr - .02f), 1.7f, 1.45f, H - 2.6f, H - .8f, 3.2f);
        }
        const float Hr = R * (bBus ? .24f : .17f);   // the hub
        for (int32 I = 0; I < 14; ++I) { const float A0 = 2.f * PI * I / 14, A1 = 2.f * PI * (I + 1) / 14; const int32 P0 = V(A0, Hr, H - 1.8f, FVector(.5f, 1, 0), Rim), P1 = V(A1, Hr, H - 1.8f, FVector(.5f, 1, 0), Rim), Pc = V(A0, 0.f, H - .6f, FVector(0, 1, 0), Rim); S.TriFacing(P0, P1, Pc, FVector(0, Side, 0)); }
    }
    void BuildBody(FMapSurf& S, const FBody& B)
    {
        const float X1 = B.Len * .5f, X0 = -X1, SideR = X0 + B.Corner + 8.f, SideF = X1 - B.Corner - 8.f, Ra = B.WheelR * 1.17f;
        constexpr int32 Mf = 5, Mc = 6, Nb = 11, Nr = Nb + 3;   // columns over half an end, round a corner; rows up the flank, and with the deck's
        // where the flank's columns stand: every 24 cm, at the arches' curves, at the doors' edges
        TArray<float> Xs; for (float X = SideR; X < SideF; X += B.bBus ? 48.f : 24.f) Xs.Add(X); Xs.Add(SideF);
        for (const float Wx : B.Wheels) for (int32 K = 0; K <= 16; ++K) { const float X = Wx - Ra * FMath::Cos(PI * K / 16.f); if (X > SideR && X < SideF) Xs.Add(X); if (K == 0) Xs.Add(X - .3f); if (K == 16) Xs.Add(X + .3f); }
        Xs.Add(B.Door.X); Xs.Add(B.Door.Y); Xs.Sort(); for (int32 K = Xs.Num() - 1; K > 0; --K) if (Xs[K] - Xs[K - 1] < .12f) Xs.RemoveAt(K);
        auto Arch = [&](float X) { float Z = -1.f; for (const float Wx : B.Wheels) { const float D = FMath::Abs(X - Wx); if (D < Ra + .05f) Z = FMath::Max(Z, B.WheelR + FMath::Sqrt(FMath::Max(0.f, Ra * Ra - D * D))); } return Z; };
        static const float DyCar[Nb] = {7.f, 3.f, 1.f, 0.f, .2f, .6f, 2.2f, 2.9f, 4.3f, 7.f, 11.5f}, DyBox[Nb] = {5.f, 2.f, .8f, 0.f, 0.f, 0.f, .5f, .7f, 1.f, 1.5f, 2.5f};
        static const float DfCar[Nb] = {11.f, 3.5f, .5f, 0.f, 1.5f, 3.f, 4.f, 6.5f, 10.f, 14.f, 21.f}, DrCar[Nb] = {12.f, 4.f, .5f, 0.f, 1.f, 1.6f, 2.f, 2.6f, 3.6f, 6.f, 12.f};
        static const float DfBox[Nb] = {9.f, 3.f, .5f, 0.f, .5f, 1.f, 1.5f, 2.f, 2.6f, 3.4f, 5.f}, DrBox[Nb] = {6.f, 2.f, .5f, 0.f, 0.f, 0.f, .3f, .5f, .8f, 1.2f, 2.f};
        const float* Dy = B.bBox ? DyBox : DyCar; const float* Df = B.bBox && B.bBus ? DfBox : DfCar; const float* Dr = B.bBox ? DrBox : DrCar;
        auto RowZ = [&](int32 L, float Zs) { static const float F[5] = {.08f, .4f, .75f, .93f, 1.f}; const float C = B.Clear; switch (L) { case 0: return C; case 1: return C + 7.f; case 2: return C + 16.f; case 3: return (C + 16.f + B.Mid) * .5f; case 4: return B.Mid - 2.f; case 5: return B.Mid; default: return FMath::Lerp(B.Mid, Zs, F[L - 6]); } };
        const int32 Ns = Xs.Num(), Cs = Mf + Mc, Ce = Cs + Ns - 1, Nc = Ce + Mc + Mf + 1;   // (the flank: columns Cs..Ce)
        FHalf G; G.Init(Nc, Nr);
        for (int32 C = 0; C < Nc; ++C)
        {
            const bool bSide = C >= Cs && C <= Ce, bRear = C < Cs; const int32 E = bRear ? Cs - C : C - Ce;   // (how far round from the flank)
            float Edge = 0.f, EdgeX = 0.f, Zs = 0.f;
            for (int32 L = 0; L < Nr; ++L)
            {
                const int32 Lb = FMath::Min(L, Nb - 1); FVector P;
                auto Plan = [&](float Ins, float Back) { FVector2D Q; const float W = B.HalfW - Ins;
                    auto Flank = [&](float X) { const float U = FMath::Abs(X) / X1; return W - (B.bBox ? 2.f : 7.f) * U * U * U * U; };
                    if (bSide) Q = {Xs[C - Cs], Flank(Xs[C - Cs])};
                    else
                    {
                        const float Xs0 = bRear ? SideR : SideF, Xe = bRear ? X0 + Back : X1 - Back, Ws = Flank(Xs0), Wi = Ws - B.Corner, Dip = B.Bow * FMath::Square(Wi / B.HalfW), Sg = bRear ? -1.f : 1.f;
                        if (E <= Mc) { const float A = .5f * PI * E / Mc; Q = {Xs0 + (Xe - Sg * Dip - Xs0) * FMath::Sin(A), Wi + B.Corner * FMath::Cos(A)}; }
                        else { const float Y = Wi * (1.f - float(E - Mc) / Mf); Q = {Xe - Sg * B.Bow * FMath::Square(Y / B.HalfW), Y}; }
                    } return Q; };
                if (L < Nb)
                {
                    if (L == 0) { const FVector2D Qt = Plan(Dy[Nb - 1], bRear ? Dr[Nb - 1] : Df[Nb - 1]); Zs = TopAt(B, Qt.X, Qt.Y); }
                    FVector2D Q = Plan(Dy[L], bRear ? Dr[L] : Df[L]); float Z = RowZ(L, Zs);
                    if (bSide) if (const float Za = Arch(Q.X); Z < Za) { Z = Za; for (int32 K = 0; K + 1 < Nb; ++K) { const float A = RowZ(K, Zs), D = RowZ(K + 1, Zs); if (Z >= A && Z <= D) Q.Y = Plan(FMath::Lerp(Dy[K], Dy[K + 1], (Z - A) / FMath::Max(.01f, D - A)), 0.f).Y; } }
                    P = FVector(Q.X, Q.Y, Z); Edge = Q.Y; EdgeX = Q.X;
                }
                else { const float F = L == Nb ? .8f : L == Nb + 1 ? .45f : 0.f; P = FVector(EdgeX, Edge * F, TopAt(B, EdgeX, Edge * F)); }
                G.At(C, L) = P;
            }
        }
        G.Smooth();
        // an open door's pieces, swung out about its front edge
        const float DoorY = B.HalfW - 2.f, DoorA = FMath::DegreesToRadians(60.f);
        auto Swing = [&](const FVector& P, bool bPoint) { const FVector D = bPoint ? P - FVector(B.Door.Y, DoorY, 0) : P; const float Ca = FMath::Cos(DoorA), Sa = FMath::Sin(DoorA); return FVector(D.X * Ca + D.Y * Sa, -D.X * Sa + D.Y * Ca, D.Z) + (bPoint ? FVector(B.Door.Y, DoorY, 0) : FVector::ZeroVector); };
        auto Put = [&](const FVector (&P)[4], const FVector (&N)[4], const FVector2D (&Uv)[4], const FColor& Col, bool bInDoor, bool bPane)
        {
            for (const int32 Sd : {1, -1})
            {
                if (!bInDoor || Sd != B.Open) { CarQuad(S, P, N, Uv, Col, Sd < 0); continue; }
                if (bPane) continue;   // (its window down, no frame)
                FVector Q[4], M[4], Qi[4], Mi[4]; for (int32 K = 0; K < 4; ++K) { Q[K] = Swing(P[K], true); M[K] = Swing(N[K], false); Qi[K] = Swing(P[K] - FVector(0, 5.f, 0), true); Mi[K] = -M[K]; }
                CarQuad(S, Q, M, Uv, Col, Sd < 0); CarQuad(S, Qi, Mi, Uv, CarTrim(.05f), Sd < 0);
            }
        };
        auto Snap = [&](float X) { float Best = Xs[0]; for (const float V : Xs) if (FMath::Abs(V - X) < FMath::Abs(Best - X)) Best = V; return Best; };
        const float InX0 = Snap(B.Door.X - 30.f), InX1 = Snap(B.Door.Y + 14.f);
        for (int32 C = 0; C + 1 < Nc; ++C) for (int32 L = 0; L + 1 < Nr; ++L)
        {
            const FVector P[4] = {G.At(C, L), G.At(C + 1, L), G.At(C + 1, L + 1), G.At(C, L + 1)}, N[4] = {G.N[C * Nr + L], G.N[(C + 1) * Nr + L], G.N[(C + 1) * Nr + L + 1], G.N[C * Nr + L + 1]};
            const FVector2D Uv[4] = {CarUv(P[0].X, P[0].Z / 100.f), CarUv(P[1].X, P[1].Z / 100.f), CarUv(P[2].X, P[2].Z / 100.f), CarUv(P[3].X, P[3].Z / 100.f)};
            const float Xm = (P[0].X + P[1].X) * .5f; const bool bFlank = C >= Cs && C < Ce;
            if (B.Open && bFlank && L >= Nb - 1 && Xm > InX0 && Xm < InX1) continue;   // (no deck through an open car's inside)
            Put(P, N, Uv, L < (bFlank ? 1 : 2) || (B.bBox && !B.bBus && L < 4 && !bFlank) ? CarTrim() : B.Paint, bFlank && Xm > B.Door.X && Xm < B.Door.Y && L >= 2 && L < Nb - 1, false);
        }
        // ---- pieces laid on that skin: between columns C0 and C1 and heights Z0 and Z1, standing Off off it, rounder by Bulge
        auto Patch = [&](float C0, float C1, float Z0, float Z1, int32 Nu, int32 Nv, float Off, float Bulge, const FColor& Col)
        {
            Nu = FMath::Max(Nu, FMath::CeilToInt((C1 - C0) * 3.f)); Nv = FMath::Max(Nv, FMath::CeilToInt((Z1 - Z0) / 3.f));   // (fine enough that the skin never shows through)
            FHalf Q; Q.Init(Nu + 1, Nv + 1);
            for (int32 I = 0; I <= Nu; ++I) for (int32 J = 0; J <= Nv; ++J)
            {
                const float C = FMath::Lerp(C0, C1, float(I) / Nu), L = G.Row(C, FMath::Lerp(Z0, Z1, float(J) / Nv), Nb), U = 2.f * I / Nu - 1.f, W = 2.f * J / Nv - 1.f;
                const FVector P = G.Mix(G.P, C, L), N = G.Mix(G.N, C, L).GetSafeNormal(); Q.At(I, J) = P + N * (Off + Bulge * (1.f - U * U) * (1.f - W * W));
            }
            Q.Smooth();
            for (int32 I = 0; I < Nu; ++I) for (int32 J = 0; J < Nv; ++J)
            {
                const FVector P[4] = {Q.At(I, J), Q.At(I + 1, J), Q.At(I + 1, J + 1), Q.At(I, J + 1)}, N[4] = {Q.N[I * Q.Nl + J], Q.N[(I + 1) * Q.Nl + J], Q.N[(I + 1) * Q.Nl + J + 1], Q.N[I * Q.Nl + J + 1]};
                const FVector2D Uv[4] = {CarUv(P[0].X, 1.f), CarUv(P[1].X, 1.f), CarUv(P[2].X, 1.f), CarUv(P[3].X, 1.f)}; for (const bool bF : {false, true}) CarQuad(S, P, N, Uv, Col, bF);
            }
        };
        auto ColOf = [&](float X) { int32 K = 0; while (K + 2 < Ns && Xs[K + 1] < X) ++K; return Cs + K + FMath::Clamp((X - Xs[K]) / FMath::Max(.01f, Xs[K + 1] - Xs[K]), 0.f, 1.f); };
        const float F0 = Ce + Mc, FMid = Nc - 1.f, R0 = Cs - Mc;   // (the nose's flat from F0 to its middle; the tail's from 0 to R0)
        const FColor Black = CarTrim(.012f), Chrome = KC(CChrome, .62f, .63f, .65f), Lens = B.bDark ? KC(CChrome, .55f, .56f, .56f) : KC(CGlow, 1.f, .9f, .72f), Red = B.bDark ? KC(CGlass, .3f, .012f, .01f) : KC(CGlow, .5f, .008f, .004f), Amber = KC(CGlass, .38f, .17f, .03f);
        // headlamps: a dark housing round the corner, two lenses in it, a running strip under, an amber corner
        const float Hz0 = B.Head.X, Hz1 = B.Head.Y, Hh = Hz1 - Hz0;
        Patch(F0 - 3.6f, F0 + 1.5f, Hz0, Hz1, 9, 4, .6f, .5f, KC(CGlass, .1f, .11f, .12f));
        Patch(F0 + .25f, F0 + 1.3f, Hz0 + Hh * .28f, Hz1 - Hh * .14f, 4, 4, 1.3f, 1.5f, Lens); Patch(F0 - 1.3f, F0 - .05f, Hz0 + Hh * .28f, Hz1 - Hh * .14f, 4, 4, 1.3f, 1.5f, Lens);
        Patch(F0 - 2.4f, F0 + 1.4f, Hz0 + Hh * .06f, Hz0 + Hh * .17f, 7, 1, 1.5f, 0.f, B.bDark ? Chrome : KC(CGlow, .8f, .78f, .72f)); Patch(F0 - 3.4f, F0 - 1.6f, Hz0 + Hh * .3f, Hz1 - Hh * .2f, 4, 3, 1.5f, .4f, Amber);
        // tail lamps round the other corner, a reversing lamp in each
        const float Tz0 = B.Tail.X, Tz1 = B.Tail.Y, Th = Tz1 - Tz0;
        Patch(B.bBox ? R0 - .7f : R0 - 1.9f, R0 + 3.5f, Tz0, Tz1, 8, 4, .35f, .4f, KC(CGlass, .1f, .012f, .01f));
        Patch(B.bBox ? R0 - .5f : R0 - 1.7f, R0 + 3.1f, Tz0 + Th * .5f, Tz1 - Th * .1f, 8, 3, .8f, .7f, Red); Patch(R0 + .6f, R0 + 3.1f, Tz0 + Th * .1f, Tz0 + Th * .42f, 5, 3, .8f, .6f, B.bDark ? Red : KC(CGlow, .24f, .004f, .002f)); Patch(R0 - .6f, R0 + .4f, Tz0 + Th * .1f, Tz0 + Th * .42f, 3, 2, .8f, .4f, KC(CChrome, .6f, .6f, .6f));
        // the grille and its bars, the intake below it, fog lamps; plates
        const float Gz0 = B.Grille.X, Gz1 = B.Grille.Y;
        Patch(F0 + 1.6f, FMid, Gz0, Gz1, 6, 2, .7f, 0.f, Black); const int32 Bars = B.bBus ? 2 : 4;
        for (int32 K = 0; K <= Bars; ++K) { const float Z = FMath::Lerp(Gz0, Gz1 - 1.1f, float(K) / Bars); Patch(F0 + 1.6f, FMid, Z, Z + (K == 0 || K == Bars ? 1.1f : .7f), 6, 1, 1.6f, 0.f, K == 0 || K == Bars ? Chrome : KC(CChrome, .22f, .22f, .23f)); }
        Patch(F0 - .6f, FMid, B.Clear + 8.f, B.Clear + 17.f, 7, 2, .35f, 0.f, Black); Patch(F0 - .45f, F0 + .45f, B.Clear + 9.3f, B.Clear + 15.7f, 3, 3, .9f, .9f, KC(CGlass, .42f, .43f, .42f));
        Patch(0.f, R0 - .2f, B.Clear + 6.f, B.Clear + 14.f, 5, 1, .35f, 0.f, Black); Patch(R0 - 1.2f, R0 + 1.6f, B.Clear + 17.f, B.Clear + 20.f, 5, 1, .5f, .2f, KC(CGlass, .3f, .012f, .01f));
        if (B.bBus) { Patch(0.f, R0 - .6f, 62.f, 112.f, 5, 2, .4f, 0.f, Black); for (int32 K = 0; K < 9; ++K) Patch(0.f, R0 - .7f, 65.f + 5.f * K, 66.6f + 5.f * K, 5, 1, 1.4f, 0.f, CarTrim(.07f)); }
        else if (!B.bBox) Patch(0.f, R0 - 1.8f, Tz0 + Th * .42f, Tz0 + Th * .56f, 4, 1, .8f, .2f, Chrome);
        auto Plate = [&](float C, float Z, float Dir)
        {
            const FVector P = G.Mix(G.P, C, G.Row(C, Z, Nb)); const FVector At(P.X + Dir * 1.2f, 0, Z); S.Box(At, FVector(1.f, 16.5f, 8.f), 0.f, KC(CTrim, .06f, .06f, .06f)); S.Box(At + FVector(Dir * .5f, 0, 0), FVector(.8f, 15.5f, 7.f), 0.f, KC(CTrim, .62f, .62f, .56f));
            // three letters and three figures, each on a grid of 3 by 5
            static const uint16 Letters[] = {0x5F7A, 0x6BAE, 0x4924 | 0x7, 0x5BED, 0x72C9 | 0x6, 0x5AAD, 0x5B6F, 0x7927}, Figures[] = {0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7292, 0x7BEF, 0x7BCF};
            const int32 Id = B.Paint.R * 7 + B.Paint.G * 3 + B.Paint.B * 5 + static_cast<int32>(B.Len); const FColor Ink = KC(CTrim, .03f, .04f, .12f);
            for (int32 K = 0; K < 6; ++K)
            {
                const uint16 M = K < 3 ? Letters[(Id + K * 3) % 8] : Figures[(Id / 3 + K * 7) % 10]; const float Y0 = -12.6f + 4.2f * K + (K > 2 ? 1.6f : 0.f);
                for (int32 J = 0; J < 5; ++J) for (int32 I = 0; I < 3; ++I) if (M >> (14 - J * 3 - I) & 1)
                {
                    const float Ya = Y0 + .98f * I, Zc = 3.4f - 1.75f * J; const FVector O = At + FVector(Dir * 1.38f, 0, 0);   // (read from in front: rightward is -Y at the nose, +Y at the tail)
                    S.Face(O + FVector(0, -Dir * Ya, Zc), O + FVector(0, -Dir * (Ya + .98f), Zc), O + FVector(0, -Dir * (Ya + .98f), Zc - 1.75f), O + FVector(0, -Dir * Ya, Zc - 1.75f), FVector(Dir, 0, 0), Ink);
                }
            }
        };
        Plate(FMid, B.bBox ? B.Clear + 24.f : B.Clear + 16.f, 1.f); Plate(0.f, B.bBus ? 52.f : B.bBox ? 60.f : B.Clear + 32.f, -1.f);
        // the seams of the doors, the hood and the trunk; the handles
        auto Seam = [&](float X, float Z0, float Z1)
        {
            const float C = ColOf(X); for (int32 K = 0; K < 8; ++K)
            {
                FVector P[4], N[4]; FVector2D Uv[4]; const float Za = FMath::Lerp(Z0, Z1, K / 8.f), Zb = FMath::Lerp(Z0, Z1, (K + 1) / 8.f); int32 I = 0;
                for (const FVector2D& Q : {FVector2D(-.45f, Za), FVector2D(.45f, Za), FVector2D(.45f, Zb), FVector2D(-.45f, Zb)}) { const FVector V = G.Mix(G.P, C, G.Row(C, Q.Y, Nb)); P[I] = FVector(X + Q.X, V.Y + .3f, V.Z); N[I] = FVector(0, 1, 0); Uv[I++] = FVector2D::ZeroVector; }
                for (const int32 Sd : {1, -1}) if (!(Sd == B.Open && X > B.Door.X - 1.f && X < B.Door.Y + 1.f)) CarQuad(S, P, N, Uv, Black, Sd < 0);
            }
        };
        for (const float X : B.Seams) Seam(X, FMath::Max(B.Clear + 16.f, Arch(X) + 3.f), DeckAt(B, X) - .6f);
        for (const float X : B.Handles) { const float Z = FMath::Lerp(B.Mid, DeckAt(B, X), .5f), C = ColOf(X); const FVector P = G.Mix(G.P, C, G.Row(C, Z, Nb)); for (const float Sd : {1.f, -1.f}) if (!(Sd == B.Open && X > B.Door.X && X < B.Door.Y)) Pod(S, FVector(X, Sd * (P.Y + 1.3f), Z), FVector(8.f, 1.5f, 1.5f), B.bBox ? CarTrim(.03f) : Chrome, 3.f, 8, 4); }
        auto Across = [&](float X) { const float C = ColOf(X), W = G.Mix(G.P, C, Nb - 1.f).Y; for (int32 K = 0; K < 8; ++K) { auto At = [&](float U, float Dx) { const float F = FMath::Abs(U); return FVector(X + Dx - 5.f * F * F * FMath::Sign(X), U * W, TopAt(B, X + Dx - 5.f * F * F * FMath::Sign(X), U * W) + .6f); }; const float U0 = -.96f + .24f * K, U1 = U0 + .24f; S.Face(At(U0, -.5f), At(U1, -.5f), At(U1, .5f), At(U0, .5f), FVector(0, 0, 1), Black); } };
        if (!B.bBus) { Across(B.Fb + 9.f); if (!B.bBox) Across(B.Rb - 6.f); }
        // the arches: a lip round each, a dark liner, its back wall; the belly
        for (const float Wx : B.Wheels)
        {
            const float In = B.HalfW - B.WheelW - 16.f;
            for (int32 K = 0; K < 16; ++K)
            {
                const float A0 = PI * K / 16.f, A1 = PI * (K + 1) / 16.f; const FVector D0(-FMath::Cos(A0), 0, FMath::Sin(A0)), D1(-FMath::Cos(A1), 0, FMath::Sin(A1)), Ctr(Wx, 0, B.WheelR);
                auto Skin = [&](const FVector& D, float R) { const FVector P = Ctr + D * R; const float X = FMath::Clamp(static_cast<float>(P.X), SideR, SideF), C = ColOf(X); return FVector(P.X, G.Mix(G.P, C, G.Row(C, P.Z, Nb)).Y, P.Z); };
                const FVector E0 = Skin(D0, Ra + .2f), E1 = Skin(D1, Ra + .2f), L0 = Skin(D0, Ra + 4.f), L1 = Skin(D1, Ra + 4.f), O(0, 1.5f, 0);
                const FColor Lip = B.bBox ? CarTrim(.03f) : B.Paint; const FVector2D Uv[4] = {CarUv(E0.X, .6f), CarUv(E1.X, .6f), CarUv(L1.X, .6f), CarUv(L0.X, .6f)};
                const FVector Pl[4] = {E0 + O, E1 + O, L1 + FVector(0, .1f, 0), L0 + FVector(0, .1f, 0)}, Nl[4] = {(FVector(0, 1, 0) + D0 * .15f).GetSafeNormal(), (FVector(0, 1, 0) + D1 * .15f).GetSafeNormal(), (FVector(0, 1, 0) + D1 * .6f).GetSafeNormal(), (FVector(0, 1, 0) + D0 * .6f).GetSafeNormal()};
                const FVector Pw[4] = {E0 + O, E1 + O, FVector(E1.X, In, E1.Z), FVector(E0.X, In, E0.Z)}, Nw[4] = {-D0, -D1, -D1, -D0}; const FVector Pb[4] = {FVector(E0.X, In, E0.Z), FVector(E1.X, In, E1.Z), FVector(E1.X, In, B.Clear), FVector(E0.X, In, B.Clear)}, Nb_[4] = {FVector(0, 1, 0), FVector(0, 1, 0), FVector(0, 1, 0), FVector(0, 1, 0)};
                for (const bool bF : {false, true}) { CarQuad(S, Pl, Nl, Uv, Lip, bF); CarQuad(S, Pw, Nw, Uv, Black, bF); CarQuad(S, Pb, Nb_, Uv, Black, bF); }
            }
            for (const float Sd : {-1.f, 1.f}) Wheel(S, FVector(Wx, Sd * (B.HalfW - B.WheelW * .5f - 2.5f), B.WheelR), B.WheelR, B.WheelW, Sd, B.Spokes, B.bBus);
        }
        S.Box(FVector(0, 0, B.Clear + 3.f), FVector(X1 - 26.f, B.HalfW - B.WheelW - 16.f, 2.5f), 0.f, Black); S.Face(FVector(X0 + 30.f, -B.HalfW + 9.f, B.Clear + .6f), FVector(X0 + 30.f, B.HalfW - 9.f, B.Clear + .6f), FVector(X1 - 30.f, B.HalfW - 9.f, B.Clear + .6f), FVector(X1 - 30.f, -B.HalfW + 9.f, B.Clear + .6f), FVector(0, 0, -1), Black);
        { const FVector Pipe[] = {FVector(X0 + 40.f, -B.HalfW * .55f, B.Clear + 2.f), FVector(X0 + 3.f, -B.HalfW * .55f, B.Clear + 1.f)}; S.Pipe(Pipe, 2.6f, 2.6f, 8, 1, KC(CChrome, .13f, .125f, .12f), 0.f, nullptr, nullptr, 0.f); }
        // ---- the cabin: rows up it (its foot, a seal, the panes, a seal, the roof's rail), then the roof in to the middle
        static const float Vr[] = {0.f, .045f, .075f, .3f, .6f, .86f, .895f, 1.f}; constexpr int32 Nv = UE_ARRAY_COUNT(Vr), Nq = Nv + 3;
        TArray<float> Ss = {0.f, 1.f}; for (const FVector2D& Pn : B.Panes) { const float M = (Pn.X + Pn.Y) * .5f, E = 1.3f / (B.Fb - B.Rb); for (const double V : {Pn.X, Pn.X + E, (double)M, Pn.Y - E, Pn.Y}) Ss.AddUnique(static_cast<float>(V)); } Ss.Sort();
        const int32 Ms = Ss.Num(), Ks = Mf + Mc, Ke = Ks + Ms - 1, Kc = Ke + Mc + Mf + 1; FHalf K_; K_.Init(Kc, Nq); const float Foot = B.Belt - 3.f, Rail = B.Top - (B.bBox ? 9.f : 6.f), Cr = B.bBox ? 11.f : 15.f;
        for (int32 C = 0; C < Kc; ++C)
        {
            const bool bSide = C >= Ks && C <= Ke, bRear = C < Ks; const int32 E = bRear ? Ks - C : C - Ke; FVector Last(0);
            auto At = [&](float V)   // (where round the cabin this column stands, V of the way up it)
            {
                const float Sn = FMath::Sin(PI * V); const float Xr = FMath::Lerp(B.Rb, B.Rt, V) - (B.bBox ? 0.f : 4.f) * Sn, Xf = FMath::Lerp(B.Fb, B.Ft, V) + (B.bBus ? 0.f : 4.f) * Sn, W = FMath::Lerp(B.Wb, B.Wt, V) + (B.bBox ? .5f : 1.8f) * Sn;
                const float Xa = Xr + Cr + 3.f, Xb = Xf - Cr - 3.f, Bw = B.bBus ? 5.f : B.bBox && bRear ? 2.f : 9.f; FVector P;
                if (bSide) P = FVector(FMath::Lerp(Xa, Xb, Ss[C - Ks]), W, 0);
                else { const float Xs0 = bRear ? Xa : Xb, Xe = bRear ? Xr : Xf, Wi = W - Cr, Sg = bRear ? -1.f : 1.f, Dip = Bw * FMath::Square(Wi / B.Wb); if (E <= Mc) { const float A = .5f * PI * E / Mc; P = FVector(Xs0 + (Xe - Sg * Dip - Xs0) * FMath::Sin(A), Wi + Cr * FMath::Cos(A), 0); } else { const float Y = Wi * (1.f - float(E - Mc) / Mf); P = FVector(Xe - Sg * Bw * FMath::Square(Y / B.Wb), Y, 0); } }
                return P;
            };
            // the roof is one surface, arched across and falling a little fore and aft; the screens' and side panes' tops meet it
            auto Roof = [&](const FVector& P) { const float Fall = B.bBox ? 0.f : 6.f * FMath::Min(1.2f, FMath::Square((2.f * static_cast<float>(P.X) - B.Rt - B.Ft) / (B.Ft - B.Rt))), Y = FMath::Min(1.f, FMath::Abs(static_cast<float>(P.Y)) / B.Wt); return FMath::Lerp(B.Top - Fall, Rail - Fall, FMath::Pow(Y, B.bBox ? 6.f : 3.f)); };
            const FVector Head = At(1.f); const float HeadZ = Roof(Head);
            for (int32 L = 0; L < Nq; ++L)
            {
                FVector P;
                if (L < Nv) { P = At(Vr[L]); P.Z = FMath::Lerp(Foot, HeadZ, Vr[L]); }
                else
                {
                    const float Ends = bSide ? 0.f : FMath::Clamp(float(E) / Mc, 0.f, 1.f), F = L == Nv ? 1.f - 6.f / B.Wt : L == Nv + 1 ? .5f : 0.f, In = L == Nv ? 5.f : L == Nv + 1 ? 11.f : 14.f;
                    P = FVector(Head.X + (bRear ? 1.f : -1.f) * In * Ends, Head.Y * F, 0); P.Z = Roof(P);
                }
                K_.At(C, L) = P;
            }
        }
        K_.Smooth();
        for (int32 C = 0; C + 1 < Kc; ++C) for (int32 L = 0; L + 1 < Nq; ++L)
        {
            const FVector P[4] = {K_.At(C, L), K_.At(C + 1, L), K_.At(C + 1, L + 1), K_.At(C, L + 1)}, N[4] = {K_.N[C * Nq + L], K_.N[(C + 1) * Nq + L], K_.N[(C + 1) * Nq + L + 1], K_.N[C * Nq + L + 1]};
            const bool bSide = C >= Ks && C < Ke, bRear = C < Ks; const int32 E = bRear ? Ks - C - 1 : C - Ke; bool bOver = false, bPane = false, bEdge = false, bFront = false, bBetween = false;
            if (bSide) { const float Sm = (Ss[C - Ks] + Ss[C - Ks + 1]) * .5f, Ed = 1.35f / (B.Fb - B.Rb); for (int32 K = 0; K < B.Panes.Num(); ++K) { const FVector2D& Pn = B.Panes[K]; if (Sm > Pn.X && Sm < Pn.Y) { bPane = true; bEdge = Sm < Pn.X + Ed || Sm > Pn.Y - Ed; bFront = K == B.Panes.Num() - 1; } if (K && Sm > B.Panes[K - 1].Y && Sm < Pn.X) bBetween = true; } }
            else { bPane = E >= 4; bEdge = E == 4; if (B.bBox && !B.bBus && bRear && C == 0) bEdge = true; }   // (the screens, and round a little onto the corners; a van's two doors behind)
            bOver = L >= 1 && L < Nv - 2; const bool bGlass = bPane && !bEdge && L >= 2 && L < Nv - 3; if (B.bBus && !bSide && !bRear && L < 2 && E >= 4) bEdge = true;
            FColor Col = B.Paint; if (bOver && (bPane || bBetween)) Col = bGlass ? (B.bLitInside && bSide ? KC(CGlow, .3f, .24f, .14f) : B.Glass) : Black; if (bGlass && B.bBus && bRear) Col = B.Glass;
            FVector2D Uv[4]; for (int32 K = 0; K < 4; ++K) Uv[K] = CarUv(P[K].X, bGlass ? (P[K].Z - Foot) / (Rail - Foot) : P[K].Z / 100.f);
            Put(P, N, Uv, Col, bSide && bFront && L < Nv - 2, bSide && bFront && L < Nv - 2);
            if (B.Open) for (const int32 Sd : {1, -1})   // (its lining, seen through the open door)
            {
                if (Sd == B.Open && bSide && bFront && L < Nv - 2) continue;
                FVector Pi[4], Ni[4]; for (int32 K = 0; K < 4; ++K) { Pi[K] = P[K] - N[K] * 2.f; Ni[K] = -N[K]; } CarQuad(S, Pi, Ni, Uv, bGlass ? KC(CTrim, .17f, .185f, .2f) : CarTrim(L >= Nv - 1 ? .12f : .04f), Sd < 0);
            }
        }
        // mirrors on their arms, wipers
        for (const float Sd : {1.f, -1.f})
        {
            const FVector M = B.bBus ? FVector(X1 + 4.f, Sd * (B.HalfW + 9.f), 205.f) : FVector(FMath::Lerp(B.Fb, B.Ft, .22f) - 22.f, Sd * (B.HalfW + 7.f), B.Belt + (B.bBox ? 24.f : 9.f)); const FVector H = B.bBus ? FVector(5.f, 9.f, 21.f) : B.bBox ? FVector(6.f, 8.f, 13.f) : FVector(6.5f, 10.f, 6.5f);
            Pod(S, M, H, B.bBox ? CarTrim(.03f) : B.Paint); S.Box(M - FVector(H.X + .2f, 0, 0), FVector(.5f, H.Y * .8f, H.Z * .78f), 0.f, KC(CChrome, .7f, .72f, .75f));
            if (B.bBus) { const FVector Arm[] = {M + FVector(0, 0, 18.f), FVector(X1 - 8.f, Sd * (B.HalfW - 8.f), 270.f)}; S.Pipe(Arm, 1.8f, 1.8f, 6, 1, CarTrim(.03f), 0.f, nullptr, nullptr, 0.f); } else S.Box(M - FVector(0, Sd * 11.f, 3.f), FVector(3.5f, 8.f, 2.f), 0.f, CarTrim(.03f));
        }
        for (const float Y : {-.52f, .04f}) { auto W = [&](float V, float Yw) { return FVector(FMath::Lerp(B.Fb, B.Ft, V) + (B.bBus ? 0.f : 4.f) * FMath::Sin(PI * V) - 9.f * FMath::Square(Yw / B.Wb) + 1.2f, Yw, FMath::Lerp(Foot, Rail, V) + 1.f); }; const float Y0 = Y * B.Wb, Y1 = Y0 + B.Wb * .5f; const FVector Blade[] = {W(.08f, Y0), W(.15f, (Y0 + Y1) * .5f), W(.16f, Y1)}; S.Pipe(Blade, .7f, .5f, 4, 1, Black, 0.f, nullptr, nullptr, 0.f); }
        // the door that stands open: what is behind it
        if (B.Open)
        {
            const float Sd = B.Open, Xa = InX0, Xb = InX1, Yo = Sd * (B.HalfW - 9.f), Yi = -Yo, Z0 = B.Clear + 15.f, Z1 = B.Belt + 1.f, Ym = Sd * 31.f; const FColor In = CarTrim(.035f), Seat = KC(CTrim, .075f, .07f, .065f);
            S.Face(FVector(Xa, Yo, Z0), FVector(Xb, Yo, Z0), FVector(Xb, Yi, Z0), FVector(Xa, Yi, Z0), FVector(0, 0, 1), In); S.Face(FVector(Xa, Yi, Z0), FVector(Xb, Yi, Z0), FVector(Xb, Yi, Z1), FVector(Xa, Yi, Z1), FVector(0, Sd, 0), In);
            S.Face(FVector(Xa, Yo, Z0), FVector(Xa, Yi, Z0), FVector(Xa, Yi, Z1), FVector(Xa, Yo, Z1), FVector(1, 0, 0), In); S.Face(FVector(Xb, Yo, Z0), FVector(Xb, Yi, Z0), FVector(Xb, Yi, Z1), FVector(Xb, Yo, Z1), FVector(-1, 0, 0), In);
            for (const float Y : {Ym, -Ym})
            {
                Pod(S, FVector(B.Door.X + 26.f, Y, Z0 + 18.f), FVector(27.f, 24.f, 9.f), Seat); Pod(S, FVector(B.Door.X + 1.f, Y, Z0 + 44.f), FVector(8.f, 23.f, 30.f), Seat); Pod(S, FVector(B.Door.X - 2.f, Y, Z0 + 81.f), FVector(5.f, 12.f, 7.f), Seat);
            }
            Pod(S, FVector(Xb - 12.f, 0, B.Belt - 12.f), FVector(16.f, B.HalfW - 14.f, 13.f), CarTrim(.03f));   // (the dashboard)
            if (B.Open < 0) { TArray<FVector> Rg; for (int32 K = 0; K <= 16; ++K) { const float A = 2.f * PI * K / 16; Rg.Add(FVector(Xb - 30.f - 7.f * FMath::Sin(A), Ym + 17.f * FMath::Cos(A), B.Belt - 8.f + 16.f * FMath::Sin(A))); } S.Pipe(Rg, 1.5f, 1.5f, 6, 1, Black, 0.f, nullptr, nullptr, 0.f); }
        }
    }
    FBody Spec(ACityTraffic::EType Type, const FColor& Paint)
    {
        FBody B; B.Paint = Paint;
        switch (Type)
        {
        case ACityTraffic::Van:
            B.Len = 520.f; B.HalfW = 100.f; B.Crown = 1.5f; B.Clear = 28.f; B.Mid = 78.f; B.Belt = 118.f; B.WheelR = 35.f; B.Corner = 24.f; B.Bow = 12.f; B.bBox = true;
            B.Deck = {{-260.f, 120.f}, {150.f, 120.f}, {206.f, 128.f}, {238.f, 116.f}, {260.f, 102.f}};
            B.Rb = -256.f; B.Rt = -252.f; B.Fb = 214.f; B.Ft = 140.f; B.Top = 210.f; B.Wb = 97.f; B.Wt = 89.f; B.Panes = {{.79f, .985f}};
            B.Wheels = {-165.f, 178.f}; B.Seams = {128.f, 38.f, -72.f}; B.Handles = {50.f, 24.f}; B.Door = {38.f, 128.f}; B.Head = {84.f, 103.f}; B.Tail = {84.f, 117.f}; B.Grille = {62.f, 80.f};
            break;
        case ACityTraffic::Bus:
            B.Len = 1200.f; B.HalfW = 127.f; B.Clear = 32.f; B.Mid = 92.f; B.Belt = 128.f; B.WheelR = 49.f; B.WheelW = 28.f; B.Corner = 20.f; B.Bow = 7.f; B.Crown = 0.f; B.bBox = true; B.bBus = true; B.bLitInside = true; B.Spokes = 8;
            B.Deck = {{-600.f, 130.f}, {600.f, 130.f}};
            B.Rb = -597.f; B.Rt = -592.f; B.Fb = 597.f; B.Ft = 588.f; B.Top = 305.f; B.Wb = 124.f; B.Wt = 120.f;
            for (int32 K = 0; K < 8; ++K) B.Panes.Add({.02f + .1215f * K, .02f + .1215f * K + .112f});
            B.Wheels = {-330.f, 410.f}; B.Seams = {478.f, 552.f, 60.f, -60.f, -480.f, -170.f, 220.f}; B.Door = {478.f, 552.f}; B.Head = {64.f, 84.f}; B.Tail = {72.f, 112.f}; B.Grille = {88.f, 98.f};
            break;
        default:   // a saloon (and the taxi on the same body)
            B.Deck = {{-232.f, 88.f}, {-214.f, 97.f}, {-150.f, 99.f}, {-60.f, 97.f}, {60.f, 95.f}, {104.f, 96.f}, {150.f, 93.f}, {200.f, 86.f}, {232.f, 79.f}};
            B.Rb = -154.f; B.Rt = -78.f; B.Fb = 114.f; B.Ft = 26.f; B.Top = 145.f; B.Wt = 61.f;
            B.Panes = {{.17f, .495f}, {.53f, .975f}}; B.Wheels = {-140.f, 137.f}; B.Seams = {66.f, -14.f, -88.f}; B.Handles = {-4.f, -78.f};
            break;
        }
        return B;
    }
}

namespace
{
    // What makes a taxi a taxi (its lit sign, a chequered band) and a bus a bus (its route board, roof hatches, a cream band).
    void Extras(FMapSurf& S, ACityTraffic::EType Type, bool bDark)
    {
        if (Type == ACityTraffic::Taxi)
        {
            Pod(S, FVector(-24.f, 0.f, 153.f), FVector(11.f, 27.f, 7.5f), bDark ? KC(CTrim, .5f, .42f, .2f) : KC(CGlow, 1.f, .78f, .3f)); S.Box(FVector(-24.f, 0.f, 145.6f), FVector(10.f, 21.f, 1.6f), 0.f, CarTrim());
            for (int32 K = 0; K < 30; ++K) for (const float Sd : {1.f, -1.f}) { const float X = -94.f + 6.f * K; S.Box(FVector(X + 1.5f, Sd * 88.9f, 69.f + 3.f * (K & 1)), FVector(3.f, .35f, 1.5f), 0.f, CarTrim(.012f)); }
        }
        if (Type == ACityTraffic::Bus)
        {
            S.Box(FVector(594.f, 0.f, 276.f), FVector(4.f, 86.f, 15.f), 0.f, CarTrim(.012f));
            for (int32 K = 0; K < 11; ++K) S.Box(FVector(598.2f, -66.f + 13.f * K, 276.f), FVector(.5f, K % 4 == 3 ? 1.5f : 4.6f, 7.5f), 0.f, bDark ? CarTrim(.05f) : KC(CGlow, 1.f, .55f, .1f));   // (the route board's lit cells)
            for (const float X : {-330.f, 60.f, 400.f}) Pod(S, FVector(X, 0, 304.f), FVector(38.f, 34.f, 4.f), KC(CTrim, .42f, .41f, .38f));
            for (const float Sd : {1.f, -1.f}) S.Box(FVector(0, Sd * 126.6f, 119.f), FVector(562.f, .5f, 4.f), 0.f, KC(CPaint, .68f, .62f, .5f));
        }
    }
}

ACityTraffic::ACityTraffic()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ACityTraffic* ACityTraffic::Get(UWorld* World)
{
    for (TActorIterator<ACityTraffic> It(World); It; ++It) return *It;
    return nullptr;
}

void ACityTraffic::BeginPlay()
{
    Super::BeginPlay();
    Build();
}

FColor ACityTraffic::BodyPaint(EType Type, int32 Paint)
{
    const FLinearColor& Pc = Paints[FMath::Clamp(Paint, 0, static_cast<int32>(UE_ARRAY_COUNT(Paints)) - 1)];
    return Type == Taxi ? KC(CPaint, .75f, .52f, .04f) : Type == Bus ? KC(CPaint, .55f, .1f, .07f) : KC(CPaint, Pc.R, Pc.G, Pc.B);
}

void ACityTraffic::Shape(FMapSurf& S, EType Type, int32 Paint, bool bDark, bool bCrazed, int32 OpenDoor)
{
    FBody B = Spec(Type, BodyPaint(Type, Paint));
    B.bLitInside = false; B.bDark = bDark; B.Open = Type == Bus ? 0 : OpenDoor;
    if (bCrazed) B.Glass = KC(CGlass, .5f, .53f, .55f);   // (a crash: the glass crazed white)
    BuildBody(S, B);
    Extras(S, Type, bDark);
}

void ACityTraffic::Build()
{
    UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityCar.M_CityCar"));
    Missing += !Mat;
    Loop = (WallN + Behind) - (WallS - Behind);
    FRandomStream R(1209);
    const float DayLo = static_cast<float>(DayAt.X) + D1X0 - DaySink - Behind, DayLoop = (D1X1 - D1X0) + 2.f * (DaySink + Behind);
    for (int32 Li = 0; Li < UE_ARRAY_COUNT(LaneSpecs) + UE_ARRAY_COUNT(DayLaneSpecs); ++Li)
    {
        const bool bDay = Li >= UE_ARRAY_COUNT(LaneSpecs);
        const FLaneSpec& L = bDay ? DayLaneSpecs[Li - UE_ARRAY_COUNT(LaneSpecs)] : LaneSpecs[Li];
        const float LaneLoop = bDay ? DayLoop : Loop;
        const int32 LaneIndex = Lanes.Add(FLane{bDay ? static_cast<float>(DayAt.Y) + L.X : L.X, L.Dir, L.Speed, bDay, bDay ? DayLo : WallS - Behind, LaneLoop});
        // The pattern's vehicles in order, the gaps between them sharing out what is left of the loop unevenly (seeded).
        TArray<EType> Types;
        for (const TCHAR* C = L.Pattern; *C; ++C) Types.Add(*C == 'T' ? Taxi : *C == 'V' ? Van : *C == 'B' ? Bus : Sedan);
        float Used = 0; TArray<float> Weights;
        for (const EType Ty : Types) { Used += Ty == Bus ? 1200.f : Ty == Van ? 520.f : 460.f; Weights.Add(R.FRandRange(.55f, 1.6f)); }
        float WSum = 0; for (const float W : Weights) WSum += W;
        float S = R.FRandRange(0.f, LaneLoop);
        for (int32 I = 0; I < Types.Num(); ++I)
        {
            FCar Car; Car.Lane = LaneIndex; Car.Type = Types[I]; Car.Start = FMath::Fmod(S, LaneLoop);
            const FColor Paint = Car.Type == Taxi ? KC(CPaint, .75f, .52f, .04f) : Car.Type == Bus ? KC(CPaint, .55f, .1f, .07f)
                : [&]() { const FLinearColor& Pc = Paints[R.RandRange(0, static_cast<int32>(UE_ARRAY_COUNT(Paints)) - 1)]; return KC(CPaint, Pc.R, Pc.G, Pc.B); }();
            const FBody B = Spec(Car.Type, Paint);
            Car.Len = B.Len; Car.HalfW = B.HalfW; Car.H = B.Top;
            FMapSurf Surf;
            BuildBody(Surf, B);
            Extras(Surf, Car.Type, false);
            auto* Mesh = NewObject<UProceduralMeshComponent>(this);
            Mesh->SetupAttachment(RootComponent); Mesh->bUseAsyncCooking = false;
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->RegisterComponent();
            Mesh->CreateMeshSection(0, Surf.V, Surf.T, Surf.N, Surf.UV, Surf.C, Surf.Tan, false);
            // (2027-01-01) its wheels turn at its lane's speed (rad/s), in the material
            if (Mat) { auto* Turn = UMaterialInstanceDynamic::Create(Mat, Mesh); Turn->SetScalarParameterValue(TEXT("Spin"), L.Speed / B.WheelR); Mesh->SetMaterial(0, Turn); }
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCastShadow(true);
            Mesh->SetRelativeRotation(FRotator(0, bDay ? (L.Dir > 0 ? 0.f : 180.f) : (L.Dir > 0 ? 90.f : -90.f), 0));
            Triangles += Surf.T.Num() / 3;
            Car.Mesh = Mesh; Meshes.Add(Mesh);
            Cars.Add(Car);
            S += Car.Len + (LaneLoop - Used) * Weights[I] / WSum;
        }
    }
    // The headlight beams on the nearest vehicles coming, and the voices of the nearest.
    for (int32 I = 0; I < 6; ++I)
    {
        auto* Beam = NewObject<USpotLightComponent>(this);
        Beam->SetupAttachment(RootComponent); Beam->SetMobility(EComponentMobility::Movable);
        Beam->SetIntensityUnits(ELightUnits::Candelas); Beam->SetIntensity(1400.f);
        Beam->SetAttenuationRadius(2600.f); Beam->SetInnerConeAngle(16.f); Beam->SetOuterConeAngle(32.f);
        Beam->SetLightColor(FLinearColor(1.f, .9f, .75f)); Beam->SetCastShadows(false); Beam->SetVolumetricScatteringIntensity(1.5f);
        Beam->SetSourceRadius(20.f); Beam->SetVisibility(false);
        Beam->RegisterComponent();
        Beams.Add(Beam); BeamCar.Add(INDEX_NONE);
    }
    auto LoadSfx = [this](const TCHAR* Name) { USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s.%s"), Name, Name)); Missing += !S; return S; };
    Loops = {LoadSfx(TEXT("SFX_CarWet_00")), LoadSfx(TEXT("SFX_CarWet_01")), LoadSfx(TEXT("SFX_BusWet_00"))};
    DryLoops = {LoadSfx(TEXT("SFX_CarDry_00")), LoadSfx(TEXT("SFX_CarDry_01")), LoadSfx(TEXT("SFX_BusDry_00"))};
    HornSounds = {LoadSfx(TEXT("SFX_CarHorn_00")), LoadSfx(TEXT("SFX_CarHorn_01")), LoadSfx(TEXT("SFX_CarHorn_02"))};
    HitSound = LoadSfx(TEXT("SFX_CarHit_00"));
    SkidSound = LoadSfx(TEXT("SFX_CarSkid_00"));
    PassSounds = {LoadSfx(TEXT("SFX_CarPass_00")), LoadSfx(TEXT("SFX_CarPass_01"))};
    // the highway's own roar (a recording 50 m from a road), louder the nearer he is to it (no spatialising: it's all round)
    Highway = NewObject<UAudioComponent>(this);
    Highway->SetupAttachment(RootComponent); Highway->bAutoActivate = false; Highway->bAllowSpatialization = false;
    Highway->RegisterComponent();
    Highway->SetSound(LoadSfx(TEXT("SFX_HighwayWet_00")));
    auto* Att = NewObject<USoundAttenuation>(this);
    Att->Attenuation.bAttenuate = true; Att->Attenuation.bSpatialize = true;
    Att->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Att->Attenuation.AttenuationShapeExtents = FVector(300.f, 0.f, 0.f);
    Att->Attenuation.FalloffDistance = 4500.f;
    for (int32 I = 0; I < 6; ++I)
    {
        auto* V = NewObject<UAudioComponent>(this);
        V->SetupAttachment(RootComponent); V->bAutoActivate = false; V->AttenuationSettings = Att;
        V->RegisterComponent();
        Voices.Add(V); VoiceCar.Add(INDEX_NONE);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC lanes=%d vehicles=%d triangles=%d loop=%.0f missing=%d"), Lanes.Num(), Cars.Num(), Triangles, Loop, Missing);
}

FVector ACityTraffic::CarAt(int32 I, double Seconds) const
{
    const FCar& C = Cars[I];
    const FLane& L = Lanes[C.Lane];
    const float S = static_cast<float>(FMath::Fmod(C.Start + L.Speed * Seconds, static_cast<double>(L.Loop)));
    const float A = L.Dir > 0 ? L.Lo + S : L.Lo + L.Loop - S;
    if (!L.bDay) return FVector(L.X, A, 0.f);
    // the day's: along X; past D1's ends, down into the Astral
    const float Past = FMath::Max(static_cast<float>(DayAt.X) + D1X0 - A, A - (static_cast<float>(DayAt.X) + D1X1));
    return FVector(A, L.X, SinkZ(Past));
}

void ACityTraffic::Assign(const FVector& Listener)
{
    // The nearest vehicles get the beams (those coming toward him, or near) and the voices.
    TArray<TPair<float, int32>> Near;
    for (int32 I = 0; I < Cars.Num(); ++I)
    {
        if (!Cars[I].Mesh->IsVisible()) continue;
        Near.Add({static_cast<float>(FVector::Dist2D(Cars[I].Pos, Listener)), I});
    }
    Near.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
    // (the beams only on the night's cars: the day's drive in daylight)
    TArray<TPair<float, int32>> NearNight = Near.FilterByPredicate([this](const TPair<float, int32>& P) { return !Lanes[Cars[P.Value].Lane].bDay; });
    for (int32 I = 0; I < Beams.Num(); ++I) BeamCar[I] = I < NearNight.Num() && NearNight[I].Key < 6000.f ? NearNight[I].Value : INDEX_NONE;
    for (int32 I = 0; I < Voices.Num(); ++I)
    {
        const int32 Want = I < Near.Num() && Near[I].Key < 5000.f ? Near[I].Value : INDEX_NONE;
        if (Want == VoiceCar[I]) continue;
        VoiceCar[I] = Want;
        if (Want == INDEX_NONE) { Voices[I]->Stop(); continue; }
        const TArray<USoundBase*>& Set = Lanes[Cars[Want].Lane].bDay ? DryLoops : Loops;
        Voices[I]->SetSound(Cars[Want].Type == Bus ? Set[2] : Set[Want % 2]);
        Voices[I]->Play(FMath::FRandRange(0.f, 2.5f));
    }
}

void ACityTraffic::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Cars.Num()) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (bFrozen) { if (FrozenAt <= 0) FrozenAt = Now; return; }
    if (FrozenAt > 0) { Shift += Now - FrozenAt; FrozenAt = 0; }
    const double T = Now - Shift;
    const FVector Origin = CityOrigin();
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    FVector ChuckL = FVector(1e9f);
    float Radius = 20.f, Feet = 0.f;
    if (Chuck)
    {
        ChuckL = CityLocal(Chuck->GetActorLocation());
        Radius = Chuck->GetCapsuleComponent()->GetScaledCapsuleRadius();
        Feet = static_cast<float>(ChuckL.Z) - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    }
    for (int32 I = 0; I < Cars.Num(); ++I)
    {
        FCar& C = Cars[I];
        const FLane& L = Lanes[C.Lane];
        C.Pos = CarAt(I, T);
        // out of sight entirely behind a bore's back wall (the day's: down in the Astral past D1's ends): not drawn
        bool bShown = C.Pos.Y > WallS - C.Len * .5f && C.Pos.Y < WallN + C.Len * .5f;
        if (L.bDay)
        {
            const float A = static_cast<float>(C.Pos.X), E0 = static_cast<float>(DayAt.X) + D1X0, E1 = static_cast<float>(DayAt.X) + D1X1;
            const float Past = FMath::Max(E0 - A, A - E1);
            bShown = Past < DaySink;
            // nose down going in, nose up coming out
            const float Pitch = FMath::RadiansToDegrees(FMath::Atan(SinkSlope(Past))) * ((A > E1) == (L.Dir > 0) ? -1.f : 1.f);
            C.Mesh->SetRelativeRotation(FRotator(Pitch, L.Dir > 0 ? 0.f : 180.f, 0.f));
        }
        if (C.Mesh->IsVisible() != bShown) C.Mesh->SetVisibility(bShown);
        C.Mesh->SetRelativeLocation(C.Pos);
        if (!Chuck || !bShown || Chuck->IsAstral()) continue;
        // across the lane and along it (the highway's lanes run along Y, the day avenue's along X)
        const float ChA = static_cast<float>(L.bDay ? ChuckL.X : ChuckL.Y), CarA = static_cast<float>(L.bDay ? C.Pos.X : C.Pos.Y);
        const float Dx = static_cast<float>(FMath::Abs((L.bDay ? ChuckL.Y : ChuckL.X) - L.X)), Dy = (ChA - CarA) * L.Dir;   // Dy > 0: ahead of it
        const float CarFeet = Feet - static_cast<float>(C.Pos.Z);
        const bool bInLane = Dx < C.HalfW + Radius && CarFeet < C.H - 5.f && CarFeet > -60.f;   // (2026-12-09: on the road, not in the sewer under it)
        // Going by him close (within a lane or two, at his level): its recorded pass, pitched with its speed.
        if (!L.bDay && C.PrevDy > 0.f && Dy <= 0.f && Dx < 900.f && Feet < 400.f && Feet > -60.f && Now - C.PassAt > 4.0 && PassSounds.Num() && PassSounds[I % 2])
        {
            C.PassAt = Now; ++Passes;
            UGameplayStatics::PlaySoundAtLocation(this, PassSounds[I % 2], Origin + C.Pos + FVector(0, 0, 50.f), FMath::Lerp(.75f, .35f, Dx / 900.f) * (C.Type == Bus ? 1.f : .85f),
                FMath::Clamp(L.Speed / 1390.f, .85f, 1.2f) * (C.Type == Bus ? .8f : 1.f), 2.f);   // (from 2 s in: the recording's approach is cut)
        }
        C.PrevDy = Dy;
        // Bearing down on him in its lane: the horn, once.
        if (bInLane && Dy > C.Len * .5f && Dy < C.Len * .5f + L.Speed * 1.3f && Now - C.HornAt > 6.0 && CarFeet < 40.f)
        {
            C.HornAt = Now; ++Horns;
            if (USoundBase* Horn = HornSounds[C.Type == Bus ? 1 : (I % 2 ? 2 : 0)]) UGameplayStatics::PlaySoundAtLocation(this, Horn, Origin + C.Pos + FVector(0, 0, 80.f), .8f, C.Type == Bus ? 1.f : FMath::RandRange(.94f, 1.06f));
        }
        // The hit: thrown clear of the lane, tumbling, two Sanity.
        if (bInLane && FMath::Abs(Dy) < C.Len * .5f + Radius && !Chuck->IsThrown())
        {
            // Thrown onto the nearest place out of the lanes (a median, the east walk, the building side), drifting on the
            // way it was going: the flight is about .78 s at 380 cm/s up. Thrown first (its tumble is out of his hands: the
            // hurt then only costs Sanity); in the air, the hurt alone shoves him.
            // (2026-12-12) on the day avenue: onto the nearer sidewalk; off the tricycle first if he was riding it
            const float Across = static_cast<float>(L.bDay ? ChuckL.Y : ChuckL.X);
            float Safe = 17340.f;
            if (L.bDay) Safe = static_cast<float>(DayAt.Y) + (Across > DayAt.Y ? 1.f : -1.f) * (DRoadHalf + CurbW + 160.f);
            else for (const float Sx : {18600.f, 19950.f, 20950.f}) if (FMath::Abs(Sx - Across) < FMath::Abs(Safe - Across)) Safe = Sx;
            const float Side0 = FMath::Clamp((Safe - Across) / .78f, -760.f, 760.f);
            const float Side = FMath::Abs(Side0) < 150.f ? (Side0 < 0 ? -150.f : 150.f) : Side0;
            const FVector Fling = L.bDay ? FVector(L.Dir * 250.f, Side, 0.f) : FVector(Side, L.Dir * 250.f, 0.f);
            if (ACityTrike* Trike = Chuck->GetTrikeMount()) Trike->Dismount();
            const FVector From = Chuck->GetActorLocation() - Fling.GetSafeNormal() * 100.f;
            const bool bThrown = Chuck->Blasted(From, static_cast<float>(Fling.Size()), 380.f);
            Chuck->TakeBite(From, static_cast<int32>(HitSanity), !bThrown, true, true);
            ++Hits;
            if (HitSound) UGameplayStatics::PlaySoundAtLocation(this, HitSound, Chuck->GetActorLocation(), 1.f);
            if (SkidSound) UGameplayStatics::PlaySoundAtLocation(this, SkidSound, Origin + C.Pos, .7f, C.Type == Bus ? .85f : 1.f);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC_HIT lane=%d type=%d thrown=%d sanity=%d at=%s"), C.Lane, static_cast<int32>(C.Type), bThrown ? 1 : 0, Chuck->GetSanity(), *ChuckL.ToCompactString());
        }
    }
    // (2026-12-13, the user: "make it so you don't hear super loud day traffic prior to exiting the manhole ... it gets real
    // loud right before the last ladder out of the sewer then it quiets to a good volume") The sewer's copy of the manhole
    // stands under the NIGHT's highway, whose wet cars and roar came in at full volume on its landing and were gone when he
    // was moved into the day's copy. None of the night's is heard in that chamber; the day's comes in faint at the shift and
    // rises to its full at the street. Elsewhere below the street the night's fades with depth, no step at 3 m.
    FVector Mh;
    const FVector ChuckW = Chuck ? Chuck->GetActorLocation() : FVector(1e7);
    const bool bShaftNight = InCityManhole(ChuckW, false, &Mh), bShaftDay = InCityManhole(ChuckW, true, &Mh);
    const float NightK = bShaftNight || InCityDay(ChuckW) ? 0.f : FMath::Lerp(.12f, 1.f, FMath::SmoothStep(-320.f, -60.f, static_cast<float>(ChuckL.Z)));
    const float DayK = bShaftDay ? FMath::Lerp(.06f, 1.f, FMath::SmoothStep(-170.f, 30.f, static_cast<float>(Mh.Z))) : 1.f;
    // The highway's roar: by his distance from the carriageways (inside them, full).
    if (Highway && Highway->Sound)
    {
        const float Off = Chuck ? FMath::Max(0.f, FMath::Max(static_cast<float>(HwyX0 - ChuckL.X), static_cast<float>(ChuckL.X - HwyX1))) : 1e9f;
        // (2026-12-10) none below the street: under the highway, in the sewer's canal B, it was full and deafening
        const float Above = FMath::Clamp(1.f + static_cast<float>(ChuckL.Z) / 300.f, 0.f, 1.f);
        const float Vol = Chuck && !Chuck->IsAstral() && !bShaftNight ? .34f * Above * FMath::Square(FMath::Clamp(1.f - Off / 5000.f, 0.f, 1.f)) : 0.f;
        RoarNow = Vol;
        if (Vol > .01f && !Highway->IsPlaying()) Highway->Play();
        Highway->SetVolumeMultiplier(FMath::Max(Vol, .001f));
    }
    // Every quarter second: who is lit and heard.
    const FVector Listener = Chuck ? ChuckL : FVector::ZeroVector;
    if ((AssignIn -= DeltaSeconds) <= 0.f) { AssignIn = .25f; Assign(Listener); }
    for (int32 I = 0; I < Beams.Num(); ++I)
    {
        const int32 Ci = BeamCar[I];
        Beams[I]->SetVisibility(Ci != INDEX_NONE);
        if (Ci == INDEX_NONE) continue;
        const FCar& C = Cars[Ci]; const float Dir = Lanes[C.Lane].Dir;
        Beams[I]->SetRelativeLocationAndRotation(C.Pos + FVector(0, Dir * (C.Len * .5f + 10.f), C.Type == Bus ? 90.f : 72.f), FRotator(-7.f, Dir > 0 ? 90.f : -90.f, 0));
    }
    VoiceNow = 0.f;
    for (int32 I = 0; I < Voices.Num(); ++I)
    {
        const int32 Ci = VoiceCar[I];
        if (Ci == INDEX_NONE) continue;
        const FCar& C = Cars[Ci]; const FLane& L = Lanes[C.Lane];
        Voices[I]->SetRelativeLocation(C.Pos + FVector(0, 0, 60.f));
        // Doppler: its speed toward him over sound's
        const FVector To = (Listener - C.Pos).GetSafeNormal();
        const float Closing = L.Speed * L.Dir * static_cast<float>(L.bDay ? To.X : To.Y);
        Voices[I]->SetPitchMultiplier(FMath::Clamp(34300.f / (34300.f - Closing), .85f, 1.15f) * (C.Type == Bus ? .95f : 1.f + .03f * (Ci % 5)));
        Voices[I]->SetVolumeMultiplier((C.Type == Bus ? 1.f : FMath::Lerp(.55f, .85f, L.Speed / 1450.f)) * (L.bDay ? .8f * DayK : NightK));
        VoiceNow = FMath::Max(VoiceNow, Voices[I]->VolumeMultiplier);
    }
}
