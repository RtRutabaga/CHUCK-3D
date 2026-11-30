#include "FeyTower.h"
#include "FeyMesh.h"

// Zephyros' tower (Claude, 2026-11-30; FeyTower.h). Heights below are above the floor (Foot); A0 is the platform's way.
namespace
{
    const FColor Stone(150, 0, 0), Shade(70, 0, 0), Lit(170, 255, 0), Roof(128, 0, 255);

    // A band between two rings (centres C0 and C1, radii R0 and R1), Segs round, smooth round it.
    void Band(FMapSurf& S, const FVector& C0, float R0, const FVector& C1, float R1, int32 Segs, const FColor& Col)
    {
        const float Dr = R1 - R0, Dz = C1.Z - C0.Z;
        const int32 B = S.V.Num();
        for (int32 J = 0; J <= Segs; ++J)
        {
            const float A = 2 * PI * J / Segs; const FVector Rad(FMath::Cos(A), FMath::Sin(A), 0.f);
            FVector N = Rad * Dz - FVector::UpVector * Dr; if (!N.Normalize()) N = Rad;
            const float U = A * FMath::Max(R0, R1) / 200.f;
            S.Vert(C0 + Rad * R0, N, FVector2D(U, C0.Z / 200.f), Col);
            S.Vert(C1 + Rad * R1, N, FVector2D(U, C1.Z / 200.f), Col);
        }
        for (int32 J = 0; J < Segs; ++J)
        {
            const int32 Q = B + J * 2; const FVector N = S.N[Q] + S.N[Q + 2];
            S.TriFacing(Q, Q + 2, Q + 3, N); S.TriFacing(Q, Q + 3, Q + 1, N);
        }
    }
    // A turned profile (radius, height) from the bottom up, each pair of points its own band.
    void Turn(FMapSurf& S, const FVector& C, TArrayView<const FVector2D> P, int32 Segs, const FColor& Col)
    {
        for (int32 I = 0; I + 1 < P.Num(); ++I) Band(S, C + FVector(0, 0, P[I].Y), P[I].X, C + FVector(0, 0, P[I + 1].Y), P[I + 1].X, Segs, Col);
    }
    // A pinnacle: a little shaft, a ledge and a spike.
    void Pinnacle(FMapSurf& S, const FVector& C, float R, float H)
    {
        const FVector2D P[] = {{R, 0.f}, {R, H * .45f}, {R * 1.3f, H * .45f}, {R * 1.3f, H * .5f}, {R, H * .5f}, {0.f, H}};
        Turn(S, C, P, 8, Stone);
    }
    // A lit window in a wall of radius R facing Ang: a stone surround, the lit pane and a pointed head.
    void Window(FMapSurf& S, const FVector2D& Hub, float Foot, float Ang, float R, float Z0, float H, float W)
    {
        const FVector2D D(FMath::Cos(Ang), FMath::Sin(Ang)); const float Yaw = FMath::RadiansToDegrees(Ang);
        auto At = [&](float Out, float Z) { const FVector2D P = Hub + D * (R + Out); return FVector(P.X, P.Y, Foot + Z); };
        S.Box(At(6.f, Z0 + H * .5f + W * .2f), FVector(10.f, W * .5f + 24.f, H * .5f + W * .2f + 24.f), Yaw, FColor(120, 0, 0));
        S.Box(At(14.f, Z0 + H * .5f), FVector(6.f, W * .5f, H * .5f), Yaw, Lit);
        S.Box(At(14.f, Z0 + H + W * .17f), FVector(6.f, W * .34f, W * .17f), Yaw, Lit);
        S.Box(At(14.f, Z0 + H + W * .38f), FVector(6.f, W * .16f, W * .06f), Yaw, Lit);
    }
    // A half ring standing in a wall facing Ang: inner and outer radii, from Out0 to Out1 out from the wall's axis.
    void ArchRing(FMapSurf& S, const FVector2D& Hub, float Foot, float Ang, float Out0, float Out1, float Spring, float Ri, float Ro)
    {
        const FVector2D D(FMath::Cos(Ang), FMath::Sin(Ang)), L(-D.Y, D.X);
        constexpr int32 N = 16;
        auto P = [&](float Out, float Th, float Rr) { const FVector2D Q = Hub + D * Out + L * (FMath::Cos(Th) * Rr); return FVector(Q.X, Q.Y, Foot + Spring + FMath::Sin(Th) * Rr); };
        const FVector Fw(D.X, D.Y, 0.f);
        for (int32 I = 0; I < N; ++I)
        {
            const float T0 = PI * I / N, T1 = PI * (I + 1) / N, Tm = (T0 + T1) * .5f;
            const FVector Rad = FVector(L.X, L.Y, 0.f) * FMath::Cos(Tm) + FVector::UpVector * FMath::Sin(Tm);
            const FColor C = I % 2 ? FColor(140, 0, 0) : FColor(165, 0, 0);
            S.Face(P(Out1, T0, Ri), P(Out1, T1, Ri), P(Out1, T1, Ro), P(Out1, T0, Ro), Fw, C);        // its face
            S.Face(P(Out0, T0, Ri), P(Out0, T1, Ri), P(Out1, T1, Ri), P(Out1, T0, Ri), -Rad, C);      // its soffit
            S.Face(P(Out0, T0, Ro), P(Out1, T0, Ro), P(Out1, T1, Ro), P(Out0, T1, Ro), Rad, C);       // its back
        }
    }
}

void FeyTower::Build(FMapSurf& S, FMapSurf& Wood, FMapSurf& Paving, FMapSurf& Solid, const FVector2D& Hub, float Foot, const FVector2D& Face,
    const FVector2D& Platform, float PlatformR)
{
    const float A0 = FMath::Atan2(Face.Y, Face.X);
    const FVector C(Hub.X, Hub.Y, Foot);
    FRandomStream Rs(1030);
    // The body, from the plinth under the floor to the brim.
    {
        const FVector2D Plinth[] = {{PlinthR + 40.f, -900.f}, {PlinthR, -20.f}, {PlinthR, 0.f}};
        Turn(S, C, Plinth, 72, Stone);
        const FVector2D Body[] = {{FootR, -10.f}, {FootR, 2300.f}, {1860.f, 2300.f}, {1860.f, 2440.f}, {1400.f, 2440.f}, {1400.f, 4200.f}, {1520.f, 4200.f},
                                  {1520.f, 4320.f}, {1060.f, 4320.f}, {1000.f, 6600.f}, {1090.f, 6600.f}, {1090.f, 6680.f}, {980.f, 6680.f}, {940.f, 8900.f},
                                  {1260.f, 8900.f}, {1260.f, 8990.f}, {820.f, 8990.f}};
        Turn(S, C, Body, 64, Stone);
        const FVector2D Core[] = {{820.f, 8990.f}, {820.f, 9950.f}, {1080.f, 9950.f}};   // the Aerie's inner wall and ceiling, in shadow
        Turn(S, C, Core, 48, Shade);
        const FVector2D Brim[] = {{1080.f, 9950.f}, {1720.f, 10030.f}, {1720.f, 10090.f}, {1180.f, 10140.f}};
        Turn(S, C, Brim, 64, Roof);
    }
    // The hat: rings rising to the tip, bent over to one side near the top.
    {
        const FVector2D Bend(FMath::Cos(A0 + 1.75f), FMath::Sin(A0 + 1.75f));
        constexpr int32 K = 40; FVector Prev; float PrevR = 0;
        for (int32 I = 0; I <= K; ++I)
        {
            const float T = float(I) / K, U = FMath::Max(0.f, (T - .55f) / .45f);
            const float R = 1180.f * FMath::Pow(1.f - T, 1.1f) * (1.f + .025f * FMath::Sin(T * 23.f)) + (I == K ? 0.f : 6.f);
            const FVector2D Off = Bend * (1150.f * FMath::Pow(U, 2.2f));
            const FVector Ce(Hub.X + Off.X, Hub.Y + Off.Y, Foot + 10140.f + 3560.f * T - 520.f * FMath::Pow(U, 2.6f));
            if (I > 0) Band(S, Prev, PrevR, Ce, R, 40, Roof);
            Prev = Ce; PrevR = R;
        }
    }
    // The Aerie's columns, and the foot's buttresses, pinnacles and windows; the second tier's.
    for (int32 I = 0; I < 16; ++I)
    {
        const float A = A0 + 2 * PI * (I + .5f) / 16; const FVector P = C + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * 1080.f;
        const FVector2D Col[] = {{75.f, 8990.f}, {75.f, 9080.f}, {55.f, 9080.f}, {55.f, 9860.f}, {80.f, 9860.f}, {80.f, 9950.f}};
        Turn(S, P, Col, 10, Stone);
    }
    for (int32 I = 0; I < 12; ++I)
    {
        const float A = A0 + 2 * PI * (I + .5f) / 12; const FVector2D D(FMath::Cos(A), FMath::Sin(A)); const float Yaw = FMath::RadiansToDegrees(A);
        auto At = [&](float R, float Z) { return FVector(Hub.X + D.X * R, Hub.Y + D.Y * R, Foot + Z); };
        S.Box(At(FootR + 90.f, 1150.f), FVector(110.f, 75.f, 1150.f), Yaw, Stone);
        S.Box(At(FootR + 170.f, 450.f), FVector(90.f, 80.f, 450.f), Yaw, Stone);
        S.Box(At(FootR + 150.f, 930.f), FVector(70.f, 70.f, 30.f), Yaw, Stone);
        Pinnacle(S, At(1790.f, 2440.f), 85.f, 900.f);
        if (I > 0) Window(S, Hub, Foot, A0 + 2 * PI * I / 12, FootR, 780.f, 900.f, 210.f);
        if (I % 3 == 1) Window(S, Hub, Foot, A0 + 2 * PI * I / 12, FootR, 1880.f, 260.f, 120.f);
    }
    for (int32 I = 0; I < 8; ++I)
    {
        const float A = A0 + 2 * PI * (I + .5f) / 8; const FVector2D D(FMath::Cos(A), FMath::Sin(A)); const float Yaw = FMath::RadiansToDegrees(A);
        S.Box(FVector(Hub.X + D.X * 1470.f, Hub.Y + D.Y * 1470.f, Foot + 3320.f), FVector(80.f, 60.f, 880.f), Yaw, Stone);
        Pinnacle(S, FVector(Hub.X + D.X * 1450.f, Hub.Y + D.Y * 1450.f, Foot + 4320.f), 70.f, 700.f);
        Window(S, Hub, Foot, A0 + 2 * PI * I / 8, 1400.f, 2900.f, 700.f, 160.f);
    }
    for (int32 K = 0; K < 16; ++K)   // the shaft's small windows, up round it
    {
        const float Z = 4700.f + K * 265.f, R = Z < 6600.f ? FMath::Lerp(1060.f, 1000.f, (Z - 4320.f) / 2280.f) : FMath::Lerp(980.f, 940.f, (Z - 6680.f) / 2220.f);
        Window(S, Hub, Foot, A0 + .35f + K * .83f, R - 4.f, Z, 190.f, 90.f);
    }
    // The great arch facing the platform: its piers and ring, and the giant's doors (shut: the way on is not built yet).
    {
        const FVector2D L(-Face.Y, Face.X); const float Yaw = FMath::RadiansToDegrees(A0), Spring = ArchH - ArchW * .5f;
        for (const float Sd : {-1.f, 1.f})
        {
            const FVector2D P = Hub + Face * (FootR + 60.f) + L * (Sd * (ArchW * .5f + 90.f));
            S.Box(FVector(P.X, P.Y, Foot + Spring * .5f), FVector(130.f, 90.f, Spring * .5f), Yaw, FColor(160, 0, 0));
            S.Box(FVector(P.X, P.Y, Foot + Spring + 30.f), FVector(150.f, 110.f, 30.f), Yaw, FColor(160, 0, 0));
            Solid.Box(FVector(P.X, P.Y, Foot + Spring * .5f), FVector(130.f, 90.f, Spring * .5f), Yaw, Stone);
        }
        ArchRing(S, Hub, Foot, A0, FootR - 70.f, FootR + 190.f, Spring + 60.f, ArchW * .5f, ArchW * .5f + 180.f);
        S.Box(FVector(Hub.X + Face.X * (FootR + 40.f), Hub.Y + Face.Y * (FootR + 40.f), Foot + ArchH + 260.f), FVector(150.f, 140.f, 90.f), Yaw, FColor(170, 0, 0));   // keystone
        // The doors: upright planks under the arch's curve, two leaves, iron bands across.
        constexpr int32 Planks = 12; const float Out = FootR + 30.f;
        auto Top = [&](float X) { const float Rr = ArchW * .5f; return Spring + 60.f + FMath::Sqrt(FMath::Max(0.f, Rr * Rr - X * X)); };
        for (int32 I = 0; I < Planks; ++I)
        {
            const float X0 = -ArchW * .5f + ArchW * I / Planks, X1 = X0 + ArchW / Planks;
            const uint8 Tone = uint8(Rs.RandRange(70, 96));
            const FColor Plank(Tone, uint8(Tone * .62f), uint8(Tone * .4f));
            auto Q = [&](float X, float Z) { const FVector2D P = Hub + Face * Out + L * X; return FVector(P.X, P.Y, Foot + Z); };
            const int32 Seg = 6;
            for (int32 J = 0; J < Seg; ++J)
            {
                const float Xa = FMath::Lerp(X0, X1, float(J) / Seg), Xb = FMath::Lerp(X0, X1, float(J + 1) / Seg);
                Wood.Face(Q(Xa, 0.f), Q(Xb, 0.f), Q(Xb, Top(Xb)), Q(Xa, Top(Xa)), FVector(Face.X, Face.Y, 0.f), Plank);
            }
        }
        for (const float Z : {220.f, 620.f, 1000.f})
        {
            const FVector2D P = Hub + Face * (Out + 8.f);
            Wood.Box(FVector(P.X, P.Y, Foot + Z), FVector(6.f, ArchW * .5f - 8.f, 22.f), Yaw, FColor(34, 34, 38));
        }
        const FVector2D Mid = Hub + Face * (Out + 6.f);
        Wood.Box(FVector(Mid.X, Mid.Y, Foot + Spring * .5f + 250.f), FVector(5.f, 8.f, Spring * .5f + 250.f), Yaw, FColor(40, 26, 16));   // the leaves' meeting
        Solid.Box(FVector(Mid.X, Mid.Y, Foot + ArchH * .5f), FVector(30.f, ArchW * .5f + 20.f, ArchH * .5f), Yaw, Stone);
    }
    // The tower's foot as collision: a ring of slabs round it.
    for (int32 I = 0; I < 32; ++I)
    {
        const float A = 2 * PI * I / 32; const FVector2D P = Hub + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (FootR - 150.f);
        Solid.Box(FVector(P.X, P.Y, Foot + 1300.f), FVector(150.f, FootR * FMath::Sin(PI / 32) + 25.f, 1300.f), FMath::RadiansToDegrees(A), Stone);
    }
    // The floor: the platform's paving and the ring round the tower, joined; their edges' faces; the edges as collision.
    {
        auto Disc = [&](const FVector2D& Ce, float R0, float R1, int32 Segs, int32 Rings)
        {
            const int32 B = Paving.V.Num();
            for (int32 K = 0; K <= Rings; ++K)
                for (int32 J = 0; J <= Segs; ++J)
                {
                    const float R = FMath::Lerp(R0, R1, float(K) / Rings), A = 2 * PI * J / Segs; const FVector2D P = Ce + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R;
                    Paving.Vert(FVector(P.X, P.Y, Foot), FVector::UpVector, P / 300.f, FColor(uint8(Rs.RandRange(110, 190)), 0, 0));
                }
            for (int32 K = 0; K < Rings; ++K)
                for (int32 J = 0; J < Segs; ++J)
                {
                    const int32 Q = B + K * (Segs + 1) + J, R = Q + Segs + 1;
                    Paving.TriFacing(Q, Q + 1, R + 1, FVector::UpVector); Paving.TriFacing(Q, R + 1, R, FVector::UpVector);
                }
        };
        Disc(Platform, 0.f, PlatformR, 72, 8);
        Disc(Hub, FootR - 40.f, PlinthR, 96, 2);
        const FVector2D Pr[] = {{PlatformR, -260.f}, {PlatformR, 0.f}};
        Turn(S, FVector(Platform.X, Platform.Y, Foot), Pr, 72, FColor(135, 0, 0));
        // A low balustrade round the platform's open side (none where the stair comes in), broken here and there.
        const float Ain = A0;   // (the stair arrives on the platform's far side, along Face)
        constexpr int32 Posts = 60; FVector Last = FVector::ZeroVector; bool bLast = false;
        for (int32 I = 0; I <= Posts; ++I)
        {
            const float A = 2 * PI * I / Posts; const FVector2D D(FMath::Cos(A), FMath::Sin(A)), P = Platform + D * (PlatformR - 30.f);
            const bool bOpen = FVector2D::Distance(P, Hub) > PlinthR + 60.f && FMath::Abs(FMath::FindDeltaAngleRadians(A, Ain)) > FMath::DegreesToRadians(13.f);
            const bool bBroken = Rs.FRand() < .12f;
            const FVector Here(P.X, P.Y, Foot);
            if (bOpen && !bBroken)
            {
                S.Box(Here + FVector(0, 0, 45.f), FVector(13.f, 13.f, 45.f), FMath::RadiansToDegrees(A), Stone);
                if (bLast) { const FVector M = (Here + Last) * .5f; S.Box(M + FVector(0, 0, 96.f), FVector(FVector::Dist2D(Here, Last) * .5f + 10.f, 14.f, 8.f), FMath::RadiansToDegrees(FMath::Atan2(Here.Y - Last.Y, Here.X - Last.X)), Stone); }
            }
            bLast = bOpen && !bBroken; Last = Here;
        }
        // The edges: a hidden wall all round the platform's open side (the stair's mouth too: it draws up), and the tower's ring.
        for (int32 I = 0; I < 48; ++I)
        {
            const float A = 2 * PI * (I + .5f) / 48; const FVector2D P = Platform + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (PlatformR + 20.f);
            if (FVector2D::Distance(P, Hub) < PlinthR - 60.f) continue;
            Solid.Box(FVector(P.X, P.Y, Foot + 200.f), FVector(20.f, PlatformR * FMath::Sin(PI / 48) + 25.f, 200.f), FMath::RadiansToDegrees(A), Stone);
        }
        for (int32 I = 0; I < 64; ++I)
        {
            const float A = 2 * PI * (I + .5f) / 64; const FVector2D P = Hub + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (PlinthR + 20.f);
            if (FVector2D::Distance(P, Platform) < PlatformR - 60.f) continue;
            Solid.Box(FVector(P.X, P.Y, Foot + 200.f), FVector(20.f, PlinthR * FMath::Sin(PI / 64) + 25.f, 200.f), FMath::RadiansToDegrees(A), Stone);
        }
    }
}
