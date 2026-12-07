#include "FeyTower.h"
#include "FeyMesh.h"

// Zephyros' tower (Claude, 2026-11-30; FeyTower.h). Heights below are above the floor (Foot); A0 is the platform's way.
namespace
{
    const FColor Stone(150, 0, 0), Shade(70, 0, 0), Lit(170, 255, 0), Roof(128, 0, 255);

    // (2026-12-06) An opening left out of the bands below a height (world z), centred on an angle: the great arch's way in.
    float GCutA = 0.f, GCutHalf = -1.f, GCutTopZ = 0.f;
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
            if (GCutHalf > 0.f && C0.Z < GCutTopZ - 1.f && C1.Z <= GCutTopZ + 1.f && FMath::Abs(FMath::FindDeltaAngleRadians(GCutA, 2 * PI * (J + .5f) / Segs)) < GCutHalf) continue;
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
    const FVector2D Lf(-Face.Y, Face.X);
    FRandomStream Rs(1030);
    // (2026-12-06) The tower's own frame: X out along Face (to the platform), Y to its left, Z up from the floor.
    auto W = [&](float X, float Y, float Z) { const FVector2D P = Hub + Face * X + Lf * Y; return FVector(P.X, P.Y, Foot + Z); };
    const float Yaw0 = FMath::RadiansToDegrees(A0);
    // The body, from the plinth under the floor to the Aerie's floor: the hall's tier, a cornice, the study's tier (tapering a
    // little), a cornice and the Aerie's rim. Then the stone band over the Aerie's arches and the hat's brim.
    {
        const FVector2D Plinth[] = {{PlinthR + 40.f, -900.f}, {PlinthR, -20.f}, {PlinthR, 0.f}};
        Turn(S, C, Plinth, 72, Stone);
        // (the hall's tier open in front of the arch up to the vault's crown: the porch's vault and walls line the opening)
        const float CutTop = ArchH - ArchW * .5f + 60.f + ArchW * .5f;
        GCutA = A0; GCutHalf = (ArchW * .5f + 20.f) / FootR; GCutTopZ = Foot + CutTop;
        const FVector2D Body[] = {{FootR, -10.f}, {FootR, CutTop}, {FootR, 2950.f}, {1860.f, 2950.f}, {1860.f, 3080.f}, {Tier2R, 3080.f}, {1500.f, 5380.f}, {1640.f, 5380.f},
                                  {1640.f, 5500.f}, {AerieEdge, AerieFloor}, {AerieEdge - 60.f, AerieFloor}};
        Turn(S, C, Body, 64, Stone);
        GCutHalf = -1.f;
        const FVector2D Band[] = {{AerieR, AerieBand}, {AerieEdge, AerieBand}, {AerieEdge, 7500.f}};
        Turn(S, C, Band, 64, Stone);
        const FVector2D Brim[] = {{AerieEdge, 7500.f}, {2150.f, 7560.f}, {2150.f, 7620.f}, {1650.f, HatBase + 60.f}};
        Turn(S, C, Brim, 64, Roof);
    }
    // The hat: rings rising to the tip, bent over to one side near the top.
    {
        const FVector2D Bend(FMath::Cos(A0 + 1.75f), FMath::Sin(A0 + 1.75f));
        constexpr int32 K = 40; FVector Prev; float PrevR = 0;
        for (int32 I = 0; I <= K; ++I)
        {
            const float T = float(I) / K, U = FMath::Max(0.f, (T - .55f) / .45f);
            const float R = 1650.f * FMath::Pow(1.f - T, 1.1f) * (1.f + .025f * FMath::Sin(T * 23.f)) + (I == K ? 0.f : 6.f);
            const FVector2D Off = Bend * (1500.f * FMath::Pow(U, 2.2f));
            const FVector Ce(Hub.X + Off.X, Hub.Y + Off.Y, Foot + HatBase + 60.f + 5200.f * T - 700.f * FMath::Pow(U, 2.6f));
            if (I > 0) Band(S, Prev, PrevR, Ce, R, 40, Roof);
            Prev = Ce; PrevR = R;
        }
    }
    // (2026-12-06) The Aerie: eight piers on its rim with a broad open arch between each two, the stone over the arches filled
    // up to the band; a low curb along each bay's edge, and a hidden wall just beyond it (he cannot fall off the tower).
    const float BayHalf = AeriePierR * FMath::Sin(PI / AerieBays) - 150.f, ArchR = BayHalf;
    for (int32 I = 0; I < AerieBays; ++I)
    {
        const float Ap = A0 + 2 * PI * (I + .5f) / AerieBays; const FVector2D Dp(FMath::Cos(Ap), FMath::Sin(Ap)); const float Yp = FMath::RadiansToDegrees(Ap);
        auto Pz = [&](float R, float Z) { const FVector2D P = Hub + Dp * R; return FVector(P.X, P.Y, Foot + Z); };
        S.Box(Pz(AeriePierR, (AerieFloor + AerieBand) * .5f), FVector(130.f, 150.f, (AerieBand - AerieFloor) * .5f), Yp, Stone);
        S.Box(Pz(AeriePierR, AerieFloor + 60.f), FVector(150.f, 175.f, 60.f), Yp, FColor(130, 0, 0));
        S.Box(Pz(AeriePierR, AerieSpring - 40.f), FVector(150.f, 172.f, 40.f), Yp, FColor(170, 0, 0));
        Solid.Box(Pz(AeriePierR, AerieFloor + 900.f), FVector(130.f, 150.f, 900.f), Yp, Stone);
        const float Ab = A0 + 2 * PI * I / AerieBays; const FVector2D Db(FMath::Cos(Ab), FMath::Sin(Ab)), Lb(-Db.Y, Db.X); const float Yb = FMath::RadiansToDegrees(Ab);
        const float Out0 = AerieR, Out1 = AerieEdge;
        ArchRing(S, Hub, Foot, Ab, Out0, Out1 + 4.f, AerieSpring, ArchR, ArchR + 110.f);
        // the spandrels: over the arch's curve up to the band, outside and in
        auto Top = [&](float X) { return AerieSpring + FMath::Sqrt(FMath::Max(0.f, ArchR * ArchR - X * X)); };
        constexpr int32 Seg = 16;
        for (int32 J = 0; J < Seg; ++J)
        {
            const float Xa = FMath::Lerp(-ArchR - 40.f, ArchR + 40.f, float(J) / Seg), Xb = FMath::Lerp(-ArchR - 40.f, ArchR + 40.f, float(J + 1) / Seg);
            for (const float Out : {Out1 - 2.f, Out0 + 2.f})
            {
                auto Q = [&](float X, float Z) { const FVector2D P = Hub + Db * Out + Lb * X; return FVector(P.X, P.Y, Foot + Z); };
                const FVector Nn = FVector(Db.X, Db.Y, 0.f) * (Out > 1400.f ? 1.f : -1.f);
                S.Face(Q(Xa, Top(Xa)), Q(Xb, Top(Xb)), Q(Xb, AerieBand), Q(Xa, AerieBand), Nn, Out > 1400.f ? Stone : Shade);
            }
        }
        // the curb, and the hidden wall beyond it
        S.Box(FVector(Hub.X + Db.X * (Out1 - 40.f), Hub.Y + Db.Y * (Out1 - 40.f), Foot + AerieFloor + 20.f), FVector(40.f, BayHalf + 10.f, 20.f), Yb, FColor(140, 0, 0));
        Solid.Box(FVector(Hub.X + Db.X * (Out1 - 40.f), Hub.Y + Db.Y * (Out1 - 40.f), Foot + AerieFloor + 20.f), FVector(40.f, BayHalf + 10.f, 20.f), Yb, Stone);
        Solid.Box(FVector(Hub.X + Db.X * (Out1 + 25.f), Hub.Y + Db.Y * (Out1 + 25.f), Foot + AerieFloor + 450.f), FVector(20.f, BayHalf + 40.f, 450.f), Yb, Stone);
    }
    // The foot's buttresses, pinnacles and windows (none in the porch's way); the study tier's.
    for (int32 I = 0; I < 12; ++I)
    {
        const float A = A0 + 2 * PI * (I + .5f) / 12; const FVector2D D(FMath::Cos(A), FMath::Sin(A)); const float Yaw = FMath::RadiansToDegrees(A);
        auto At = [&](float R, float Z) { return FVector(Hub.X + D.X * R, Hub.Y + D.Y * R, Foot + Z); };
        if (I != 0 && I != 11)
        {
            S.Box(At(FootR + 90.f, 1475.f), FVector(110.f, 75.f, 1475.f), Yaw, Stone);
            S.Box(At(FootR + 170.f, 560.f), FVector(90.f, 80.f, 560.f), Yaw, Stone);
            S.Box(At(FootR + 150.f, 1150.f), FVector(70.f, 70.f, 30.f), Yaw, Stone);
        }
        Pinnacle(S, At(1790.f, 3080.f), 85.f, 900.f);
        if (I > 0) Window(S, Hub, Foot, A0 + 2 * PI * I / 12, FootR, 900.f, 1250.f, 230.f);
        if (I % 3 == 1) Window(S, Hub, Foot, A0 + 2 * PI * I / 12, FootR, 2300.f, 380.f, 130.f);
    }
    for (int32 I = 0; I < 8; ++I)
    {
        const float A = A0 + 2 * PI * (I + .5f) / 8; const FVector2D D(FMath::Cos(A), FMath::Sin(A)); const float Yaw = FMath::RadiansToDegrees(A);
        S.Box(FVector(Hub.X + D.X * 1600.f, Hub.Y + D.Y * 1600.f, Foot + 4230.f), FVector(80.f, 60.f, 1150.f), Yaw, Stone);
        Pinnacle(S, FVector(Hub.X + D.X * 1590.f, Hub.Y + D.Y * 1590.f, Foot + 5500.f), 70.f, 750.f);
        Window(S, Hub, Foot, A0 + 2 * PI * I / 8, 1530.f, 3700.f, 1150.f, 170.f);
    }
    // (2026-12-06) The great arch facing the platform, now open: a porch out from the wall with the arch at its front, a
    // vaulted vestibule through to the hall, and the giant's doors standing open against its sides.
    {
        const float Spring = ArchH - ArchW * .5f, VIn = HallApothem - 10.f, VMid = (VIn + PorchOut) * .5f, VHalf = (PorchOut - VIn) * .5f;
        for (const float Sd : {-1.f, 1.f})
        {
            S.Box(W(VMid, Sd * (ArchW * .5f + 150.f), (Spring + 60.f) * .5f), FVector(VHalf, 150.f, (Spring + 60.f) * .5f), Yaw0, FColor(160, 0, 0));
            S.Box(W(PorchOut - 120.f, Sd * (ArchW * .5f + 170.f), 900.f), FVector(130.f, 170.f, 900.f), Yaw0, FColor(150, 0, 0));
            S.Box(W(PorchOut - 120.f, Sd * (ArchW * .5f + 180.f), Spring + 30.f), FVector(150.f, 190.f, 30.f), Yaw0, FColor(170, 0, 0));
            Solid.Box(W(VMid, Sd * (ArchW * .5f + 150.f), 900.f), FVector(VHalf, 150.f, 900.f), Yaw0, Stone);
        }
        ArchRing(S, Hub, Foot, A0, VIn, PorchOut, Spring + 60.f, ArchW * .5f, ArchW * .5f + 220.f);
        S.Box(W(VMid + 40.f, 0.f, Spring + 60.f + ArchW * .5f + 260.f), FVector(VHalf + 40.f, ArchW * .5f + 340.f, 60.f), Yaw0, FColor(165, 0, 0));    // the porch's roof
        S.Box(W(VMid + 40.f, 0.f, Spring + 60.f + ArchW * .5f + 120.f), FVector(VHalf + 20.f, ArchW * .5f + 330.f, 90.f), Yaw0, FColor(150, 0, 0));
        S.Box(W(PorchOut + 10.f, 0.f, ArchH + 260.f), FVector(60.f, 140.f, 90.f), Yaw0, FColor(170, 0, 0));   // keystone
        Solid.Box(W(VMid, 0.f, Spring + 60.f + ArchW * .5f + 150.f), FVector(VHalf, ArchW * .5f + 300.f, 150.f), Yaw0, Stone);
        // The doors: two leaves of upright planks, swung in flat against the vestibule's sides, iron bands across.
        for (const float Sd : {-1.f, 1.f})
        {
            const float Y = Sd * (ArchW * .5f - 14.f), X0 = PorchOut - 60.f, X1 = X0 - ArchW * .5f;
            constexpr int32 Planks = 6;
            for (int32 I = 0; I < Planks; ++I)
            {
                const float Xa = FMath::Lerp(X0, X1, float(I) / Planks), Xb = FMath::Lerp(X0, X1, float(I + 1) / Planks);
                const uint8 Tone = uint8(Rs.RandRange(70, 96));
                Wood.Box(W((Xa + Xb) * .5f, Y, 520.f), FVector(FMath::Abs(Xb - Xa) * .5f - 1.f, 10.f, 520.f), Yaw0, FColor(Tone, uint8(Tone * .62f), uint8(Tone * .4f)));
            }
            for (const float Z : {180.f, 520.f, 860.f})
                Wood.Box(W((X0 + X1) * .5f, Y - Sd * 12.f, Z), FVector(ArchW * .25f - 6.f, 3.f, 20.f), Yaw0, FColor(34, 34, 38));
            Wood.Box(W(X0 - 30.f, Y - Sd * 14.f, 520.f), FVector(20.f, 4.f, 60.f), Yaw0, FColor(40, 40, 44));   // a ring pull, out of reach
        }
        // The vestibule's floor, flagged on through the wall to the hall.
        const int32 B = Paving.V.Num(); constexpr int32 Nx = 6;
        for (int32 I = 0; I <= Nx; ++I)
            for (const float Y : {-ArchW * .5f, ArchW * .5f})
            {
                const FVector P = W(FMath::Lerp(VIn - 30.f, FootR + 10.f, float(I) / Nx), Y, 0.f);
                Paving.Vert(P, FVector::UpVector, FVector2D(P.X, P.Y) / 300.f, FColor(uint8(Rs.RandRange(110, 190)), 0, 0));
            }
        for (int32 I = 0; I < Nx; ++I) { const int32 Q = B + I * 2; Paving.TriFacing(Q, Q + 1, Q + 3, FVector::UpVector); Paving.TriFacing(Q, Q + 3, Q + 2, FVector::UpVector); }
    }
    // The tower's foot as collision: a ring of slabs round it, open at the porch.
    for (int32 I = 0; I < 32; ++I)
    {
        const float A = 2 * PI * I / 32; const FVector2D P = Hub + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (FootR - 150.f);
        if (FMath::Abs(FMath::FindDeltaAngleRadians(A, A0)) < .36f) continue;
        Solid.Box(FVector(P.X, P.Y, Foot + 1600.f), FVector(150.f, FootR * FMath::Sin(PI / 32) + 25.f, 1600.f), FMath::RadiansToDegrees(A), Stone);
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
