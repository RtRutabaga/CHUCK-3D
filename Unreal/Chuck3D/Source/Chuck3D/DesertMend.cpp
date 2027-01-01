// Two of the collided lands coming back together on the way home (Claude, 2026-12-27; cut to two, 2027-01-01; DesertMend.h).
#include "DesertMend.h"
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "CityDayKit.h"
#include "FeyMesh.h"
#include "HomeVortex.h"
#include "ProceduralMeshComponent.h"
#include "Async/Async.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"

namespace Desert
{
    void HangSword(FMapSurf& S, const FVector& Top, const FVector& Side, const FVector& Out, float Width, float Drop, float Seed, float Scale);   // DesertEast5.cpp
}

// ---------------------------------------------------------------------------- what a world is made of
struct FMendChunk   // a piece: drawn in its island's frame, about C
{
    FVector C = FVector::ZeroVector, Away = FVector::ZeroVector; FRotator Turn = FRotator::ZeroRotator; float Due = 0.f, Swirl = 0.f, Dur = 1.8f, Size = 200.f;
    TArray<TPair<int32, FMapSurf>> S; FString Mesh; FVector MeshAt = FVector::ZeroVector; float MeshH = 100.f, MeshYaw = 0.f;
};
struct FMendLife   // what comes back once the ground is whole: 0 grown from its foot, 1 let down from its top, 2 risen from under
{
    int32 Kind = 0; FVector At = FVector::ZeroVector; float Delay = 0.f, Dur = .9f, Rise = 0.f, MeshH = 100.f, Yaw = 0.f; TArray<TPair<int32, FMapSurf>> S; FString Mesh; bool bShadow = true;
};
struct FMendLamp { FVector At; FLinearColor C; float I = 100.f, R = 1500.f, Delay = 0.f; bool bFlicker = false; };
struct FMendShot { float Az0, Az1, El0, El1, D0, D1; FVector To0, To1; float Focal; };
struct FMendWorld
{
    TArray<FMendChunk> Chunks; TArray<FMendLife> Lives; TArray<FMendLamp> Lamps; FMapSurf Veil; float R = 1500.f;
    TFunction<float(float, float)> H; TFunction<FColor(float, float, float, float)> Skin;
};
struct FMendPlan { FMendWorld W[ADesertMend::Worlds]; int32 Pieces = 0; };

namespace DesertMendData
{
    using namespace Desert; using namespace CityDayKit;
    enum EMendWorld : int32 { MCastle, MFrost };
    enum EMendMat : int32 { PCastleG, PCastleB, PFrostG, PhotoCount, XIce = PhotoCount, XBanner, MatCount };
    struct FPhoto { const TCHAR *A, *B; float Ta, Tb; };
    const FPhoto Photos[PhotoCount] = {{TEXT("Desert/Tex/T_forrest_ground_01"), TEXT("Desert/Tex/T_rock_face"), 380, 500}, {TEXT("Desert/Tex/T_medieval_blocks_03"), TEXT("Desert/Tex/T_mossy_cobblestone"), 300, 260}, {TEXT("Desert/Tex/T_aerial_beach_01"), TEXT("Desert/Tex/T_rock_face"), 700, 520}};
    const TCHAR* const Others[MatCount - PhotoCount] = {TEXT("/Game/Art/Desert/M_DesertFrost.M_DesertFrost"), TEXT("/Game/Art/Desert/M_DesertBanner.M_DesertBanner")};
    const TCHAR* const MdPiece = TEXT("/Game/Art/Desert/M_MendPiece.M_MendPiece"); const TCHAR* const MdGlow = TEXT("/Game/Art/Desert/M_MendGlow.M_MendGlow"); const TCHAR* const MdVeil = TEXT("/Game/Art/Materials/M_AstralOilDay.M_AstralOilDay"); const TCHAR* const MdBark = TEXT("/Game/Art/Desert/M_DesertBark.M_DesertBark");
    // "Folder/T_name" -> the photo's asset, its colour or its relief (a star: its files end in _2k)
    FString Photo(const TCHAR* N, bool bNormal) { FString P(N); const bool b2k = P.RemoveFromEnd(TEXT("*")); P += bNormal ? TEXT("_nor_dx") : TEXT("_diff"); if (b2k) P += TEXT("_2k"); return FString::Printf(TEXT("/Game/Art/%s.%s"), *P, *FPaths::GetBaseFilename(P)); }
    FString Named(const TCHAR* Dir, const FString& N) { return FString::Printf(TEXT("/Game/Art/%s/%s.%s"), Dir, *N, *N); }

    const FVector MdHere(185000.f, 2100.f, 150000.f);   // (DesertBlast.cpp's BlAt)
    // where the two hang, and when each has the picture: a bar of the song, its last pieces flying home and its life coming back
    const FVector MdAt[ADesertMend::Worlds] = {{15000, -6000, 400}, {15000, 6000, 400}};
    constexpr float MdShut = 1.3f, MdLock = 3.f;      // the last piece locks: after the cut; in the world's own time
    float CutOf(int32 I) { return HomeTime::Bar(6 + I); }
    float MendAt(int32) { return MdLock; }
    float LocalT(int32 I, float T) { return T - CutOf(I) + MdLock - MdShut; }
    // from -Y the front; azimuths from +X, degrees. Low and close, rising as it comes together.
    const FMendShot MdShots[ADesertMend::Worlds] = {{-136, -104, 2, 5, 2250, 1700, {-60, -520, 330}, {0, -420, 520}, 19}, {-46, -80, 3, 7, 2050, 1450, {0, -60, 330}, {0, 60, 520}, 20}};
    struct FMendKey { float Pitch, Yaw, I; FLinearColor C; };
    const FMendKey MdKey[ADesertMend::Worlds] = {{-16, 8, 6.2f, {1.f, .72f, .44f}}, {-13, 172, 5.f, {.7f, .84f, 1.f}}};
    const FLinearColor MdTint[ADesertMend::Worlds] = {{1.f, .82f, .45f}, {.7f, .9f, 1.f}};

    float E3(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    float Sp(float T, float A, float B) { return FMath::Clamp((T - A) / (B - A), 0.f, 1.f); }
    float Rn(float A, float B) { const float V = FMath::Sin(A * 91.7f + B * 247.3f) * 43758.5453f; return V - FMath::FloorToFloat(V); }
    FColor Tn(float R, float G, float B, float Second = 0.f) { return FLinearColor(R, G, B, Second).QuantizeRound(); }   // (.5 is as photographed)

    // ---- shapes: UV.x a broken face, UV.y a lamp's number
    void MQuad(FMapSurf& S, const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& N, const FColor& Col, float Broken = 0.f, float Lamp = 0.f)
    {
        const FVector2D U(Broken, Lamp); const int32 I = S.Vert(A, N, U, Col); S.Vert(B, N, U, Col); S.Vert(C, N, U, Col); S.Vert(D, N, U, Col); S.TriFacing(I, I + 1, I + 2, N); S.TriFacing(I, I + 2, I + 3, N);
    }
    void Bx(FMapSurf& S, const FVector& C, const FVector& H, const FColor& Col, float Broken = 0.f, const FRotator& Ro = FRotator::ZeroRotator)   // (Broken: its underside and its ends, where it was one with the next)
    {
        const FQuat Q(Ro); auto P = [&](float X, float Y, float Z) { return C + Q.RotateVector(FVector(X * H.X, Y * H.Y, Z * H.Z)); }; const FVector X = Q.GetAxisX(), Y = Q.GetAxisY(), Z = Q.GetAxisZ();
        MQuad(S, P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z, Col); MQuad(S, P(-1, -1, -1), P(1, -1, -1), P(1, 1, -1), P(-1, 1, -1), -Z, Col, Broken);
        MQuad(S, P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), P(1, -1, 1), X, Col, Broken * .5f); MQuad(S, P(-1, -1, -1), P(-1, 1, -1), P(-1, 1, 1), P(-1, -1, 1), -X, Col, Broken * .5f);
        MQuad(S, P(-1, 1, -1), P(1, 1, -1), P(1, 1, 1), P(-1, 1, 1), Y, Col); MQuad(S, P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1), -Y, Col);
    }
    void Plain(FMapSurf& S, int32 From) { for (int32 I = From; I < S.UV.Num(); ++I) S.UV[I] = FVector2D::ZeroVector; }
    void Drum(FMapSurf& S, const FVector& Foot, float R0, float R1, float H, int32 N, const FColor& Col, float Broken = 1.f)   // a drum, its two ends closed
    {
        for (int32 J = 0; J < N; ++J)
        {
            const float A = UE_TWO_PI * J / N, B = UE_TWO_PI * (J + 1) / N; const FVector Da(FMath::Cos(A), FMath::Sin(A), 0), Db(FMath::Cos(B), FMath::Sin(B), 0), T = Foot + FVector(0, 0, H), Fm = (Da + Db).GetSafeNormal(), Na = N < 9 ? Fm : Da, Nb = N < 9 ? Fm : Db;
            const int32 I = S.Vert(Foot + Da * R0, Na, FVector2D::ZeroVector, Col); S.Vert(Foot + Db * R0, Nb, FVector2D::ZeroVector, Col); S.Vert(T + Db * R1, Nb, FVector2D::ZeroVector, Col); S.Vert(T + Da * R1, Na, FVector2D::ZeroVector, Col); S.TriFacing(I, I + 1, I + 2, Da); S.TriFacing(I, I + 2, I + 3, Da);
            MQuad(S, T, T + Da * R1, T + Db * R1, T, FVector::UpVector, Col); MQuad(S, Foot, Foot + Da * R0, Foot + Db * R0, Foot, -FVector::UpVector, Col, Broken);
        }
    }

    struct FMendMaker
    {
        FMendWorld& W; FRandomStream R; int32 Cur = -1; float Seed;
        FMendMaker(FMendWorld& In, int32 I) : W(In), R(77000 + I * 131), Seed(I * 5.3f + 1.7f) {}
        void New(float Due) { Cur = W.Chunks.AddDefaulted(); W.Chunks[Cur].Due = Due; }
        FMapSurf& In(int32 Mat) { auto& S = W.Chunks[Cur].S; for (auto& P : S) if (P.Key == Mat) return P.Value; return S.Emplace_GetRef(Mat, FMapSurf()).Value; }
        FMendLife& Life(int32 Kind, const FVector& At, float Delay, float Dur) { FMendLife& L = W.Lives.AddDefaulted_GetRef(); L.Kind = Kind; L.At = At; L.Delay = Delay; L.Dur = Dur; return L; }
        FMapSurf& LifeSurf(FMendLife& L, int32 Mat) { return L.S.Emplace_GetRef(Mat, FMapSurf()).Value; }
        FVector On(float X, float Y, float Dz = 0.f) const { return FVector(X, Y, W.H(X, Y) + Dz); }
        void Grow(const FString& Mesh, float X, float Y, float H, float Delay, bool bShadow = true, float Dz = -8.f) { FMendLife& L = Life(0, On(X, Y, Dz), Delay, .8f + H * .0004f); L.Mesh = Mesh; L.MeshH = H; L.Yaw = R.FRandRange(0.f, 360.f); L.bShadow = bShadow; }
        void Scatter(TArrayView<const FString> Names, int32 N, float R0, float R1, float H0, float H1, float D0, float D1, bool bShadow, TFunctionRef<bool(float, float)> Ok) { for (int32 K = 0, Try = 0; K < N && Try < N * 12; ++Try) { const float A = R.FRandRange(0.f, UE_TWO_PI), D = FMath::Lerp(R0, R1, FMath::Sqrt(R.FRand())), X = D * FMath::Cos(A), Y = D * FMath::Sin(A); if (!Ok(X, Y)) continue; Grow(Names[K % Names.Num()], X, Y, R.FRandRange(H0, H1), R.FRandRange(D0, D1), bShadow); ++K; } }

        // the ground: a floating island broken in 37. Neighbours share every point of their breaks, so whole it is one lump.
        float Rim(float A) const { return W.R * (.86f + .32f * Noise(FMath::Cos(A) * 1.5f + Seed, FMath::Sin(A) * 1.5f + Seed) + .05f * Noise(FMath::Cos(A) * 7.f + Seed, FMath::Sin(A) * 7.f)); }
        void Ground(int32 Mat, float Depth)
        {
            constexpr int32 Na = 72, Lv = 5; const float Frac[4] = {.24f, .5f, .76f, 1.f}; const int32 Of[4] = {1, 6, 12, 18};
            auto Ring = [&](int32 B, int32 J) { const float A = UE_TWO_PI * ((J % Na + Na) % Na) / Na, Cx = FMath::Cos(A), Sx = FMath::Sin(A), Rr = Rim(A) * Frac[B] * (B == 3 ? 1.f : 1.f + .22f * (Noise(Cx * 3.f + B * 7.f + Seed, Sx * 3.f) - .5f)); return FVector2D(Cx * Rr, Sx * Rr); };
            auto Spoke = [&](int32 B, int32 J, float T) { const FVector2D P = Ring(B - 1, J), Q = Ring(B, J), D = Q - P, N = FVector2D(-D.Y, D.X); return FMath::Lerp(P, Q, double(T)) + N * double(.32f * FMath::Sin(T * PI) * (Noise(J * 1.37f + Seed, B * 3.1f + T * 3.f) - .5f)); };
            auto Bot = [&](const FVector2D& P) { const float U = FMath::Min(1.f, float(P.Size()) / Rim(float(FMath::Atan2(P.Y, P.X)))); return W.H(float(P.X), float(P.Y)) - 150.f - Depth * FMath::Pow(1.f - U * U, .8f) * (.62f + .8f * Noise(float(P.X) / 420.f + Seed, float(P.Y) / 420.f)); };
            auto Warp = [&](const FVector& P, float Top) { const float K = FMath::Clamp(float(Top - P.Z) / 130.f, 0.f, 1.f) * 95.f; return P + FVector(Noise(P.Y / 190.f + Seed, P.Z / 150.f) - .5f, Noise(P.X / 190.f + 9.f, P.Z / 150.f + Seed) - .5f, 0.f) * K; };
            auto Nrm = [&](const FVector2D& P) { const float E = 25.f, X = float(P.X), Y = float(P.Y); return FVector(W.H(X - E, Y) - W.H(X + E, Y), W.H(X, Y - E) - W.H(X, Y + E), 2.f * E).GetSafeNormal(); };
            for (int32 B = 0; B < 4; ++B) for (int32 K = 0; K < Of[B]; ++K)
            {
                TArray<FVector2D> P; TArray<bool> Outer; const int32 St = Na / Of[B], J0 = K * St, J1 = J0 + St;
                for (int32 J = J0; J < J1; ++J) { P.Add(Ring(B, J)); Outer.Add(B == 3); }
                if (B) { for (const float T : {1.f, .75f, .5f, .25f}) { P.Add(T == 1.f ? Ring(B, J1) : Spoke(B, J1, T)); Outer.Add(false); } for (int32 J = J1; J > J0; --J) { P.Add(Ring(B - 1, J)); Outer.Add(false); } for (const float T : {0.f, .25f, .5f, .75f}) { P.Add(T == 0.f ? Ring(B - 1, J0) : Spoke(B, J0, T)); Outer.Add(false); } }
                New(.5f * (B + R.FRand() * 1.2f) / 4.2f); FMapSurf& S = In(Mat); const int32 N = P.Num(); FVector2D M(0, 0); for (const FVector2D& Q : P) M += Q / N;
                constexpr int32 Rings = 5; const FColor Rock = W.Skin(float(M.X), float(M.Y), 0.f, -200.f);
                auto Top = [&](const FVector2D& Q) { const FVector Nn = Nrm(Q); const float Z = W.H(float(Q.X), float(Q.Y)); return S.Vert(FVector(Q, Z), Nn, FVector2D::ZeroVector, W.Skin(float(Q.X), float(Q.Y), float(Nn.Z), Z)); };
                const int32 Mid = Top(M); for (int32 J = 1; J <= Rings; ++J) for (int32 I = 0; I < N; ++I) Top(FMath::Lerp(M, P[I], double(J) / Rings));
                for (int32 I = 0; I < N; ++I) { const int32 I1 = (I + 1) % N; S.TriFacing(Mid, Mid + 1 + I, Mid + 1 + I1, FVector::UpVector); for (int32 J = 0; J + 1 < Rings; ++J) { const int32 A = Mid + 1 + J * N + I, C = Mid + 1 + J * N + I1; S.TriFacing(A, C, C + N, FVector::UpVector); S.TriFacing(A, C + N, A + N, FVector::UpVector); } }
                auto Side = [&](const FVector2D& Q, float T) { const float Zt = W.H(float(Q.X), float(Q.Y)); return Warp(FVector(Q, FMath::Lerp(Zt, Bot(Q), T)), Zt); };
                auto Hung = [&](const FVector2D& Q) { return Warp(FVector(Q, Bot(Q)), W.H(float(Q.X), float(Q.Y))); };
                for (int32 I = 0; I < N; ++I)
                {
                    const FVector2D &A = P[I], &C = P[(I + 1) % N]; const FVector Out = FVector((A + C) * .5 - M, 0.).GetSafeNormal();
                    for (int32 L = 0; L < Lv; ++L) { const FVector Q0 = Side(A, float(L) / Lv), Q1 = Side(C, float(L) / Lv), Q2 = Side(C, float(L + 1) / Lv), Q3 = Side(A, float(L + 1) / Lv); FVector Nn = FVector::CrossProduct(Q2 - Q0, Q3 - Q1).GetSafeNormal(); if ((Nn | Out) < 0.) Nn = -Nn; MQuad(S, Q0, Q1, Q2, Q3, Nn, Rock, Outer[I] ? 0.f : 1.f); }
                    for (int32 J = 0; J < 3; ++J) { const FVector2D A0 = FMath::Lerp(M, A, J / 3.), C0 = FMath::Lerp(M, C, J / 3.), A1 = FMath::Lerp(M, A, (J + 1) / 3.), C1 = FMath::Lerp(M, C, (J + 1) / 3.); const FVector Q0 = Hung(A0), Q1 = Hung(C0), Q2 = Hung(C1), Q3 = Hung(A1); FVector Nn = FVector::CrossProduct(Q2 - Q0, Q3 - Q1).GetSafeNormal(); if (Nn.IsNearlyZero()) Nn = FVector::CrossProduct(Q2 - Q0, Q3 - Q0).GetSafeNormal(); if (Nn.Z > 0.) Nn = -Nn; MQuad(S, Q0, Q1, Q2, Q3, Nn, Rock); }
                }
            }
        }
        void Lamp(const FVector& At, const FLinearColor& C, float I, float Rad, float Delay, bool bFlicker = false) { W.Lamps.Add({At, C, I, Rad, Delay, bFlicker}); }
    };

    // ---------------------------------------------------------------------------- the two
    void MakeCastle(FMendMaker& M)
    {
        FMendWorld& W = M.W; W.R = 1650.f; W.H = [](float X, float Y) { const float D = FMath::Max(FMath::Abs(X), FMath::Abs(Y)); return -120.f * E3(Sp(D, 960.f, 1400.f)) * (FMath::Abs(X) < 200.f && Y < 0.f ? .4f : 1.f) + 40.f * (Fbm(X / 260.f, Y / 260.f) - .5f) * Sp(D, 930.f, 1100.f); };
        W.Skin = [](float X, float Y, float Nz, float Z) { if (Z < -270.f || Nz < .7f) return Tn(.46f, .46f, .44f, 1.f); return FMath::Abs(X) < 130.f && Y < -200.f ? Tn(.7f, .64f, .54f) : Tn(.44f, .56f, .34f); }; M.Ground(PCastleG, 1000.f);
        const FColor A = Tn(.6f, .58f, .53f), B = Tn(.54f, .55f, .49f), Moss = Tn(.48f, .54f, .4f, .8f); constexpr float Hw = 800.f, Hh = 430.f, Th = 55.f;
        auto Wall = [&](const FVector& C, const FVector& Al, float Half, float Due) { M.New(Due); FMapSurf& S = M.In(PCastleB); const bool bX = FMath::Abs(Al.X) > .5f; const FVector H(bX ? Half : Th, bX ? Th : Half, Hh * .5f); Bx(S, C + FVector(0, 0, Hh * .5f), H, M.R.FRand() < .5f ? A : B, 1.f); Bx(S, C + FVector(0, 0, 24), H + FVector(bX ? 0 : 12, bX ? 12 : 0, 24 - Hh * .5f), Moss); Bx(S, C + FVector(0, 0, Hh - 6), H + FVector(bX ? 0 : 9, bX ? 9 : 0, 12 - Hh * .5f), A); const int32 N = FMath::RoundToInt(Half * 2.f / 105.f); for (int32 K = 0; K < N; ++K) Bx(S, C + Al * (-Half + (K + .5f) * Half * 2.f / N) + FVector(0, 0, Hh + 40), {bX ? 30.f : 26.f, bX ? 26.f : 30.f, 38.f}, B); };
        for (const float Sd : {-1.f, 1.f}) { for (int32 K = 0; K < 3; ++K) { Wall({Sd * Hw, -480.f + 480.f * K, -10}, FVector::RightVector, 240, .46f + .05f * K + .03f * Sd); Wall({-480.f + 480.f * K, Hw, -10}, FVector::ForwardVector, 240, .44f + .05f * K); } Wall({Sd * 510.f, -Hw, -10}, FVector::ForwardVector, 260, .6f + .04f * Sd); }
        // the gatehouse
        { M.New(.72f); FMapSurf& S = M.In(PCastleB); const FVector2D Op[] = {{250.f, 105.f}}; const int32 V = S.V.Num(); DArchWall(S, nullptr, {-250, -Hw - 80, -10}, FVector::ForwardVector, FVector::RightVector, 500, 160, 560, Op, 190, Tn(.6f, .58f, .53f), 14); Plain(S, V); for (int32 K = 0; K < 5; ++K) Bx(S, {-200.f + 100.f * K, -Hw - 62.f, 590}, {28, 22, 40}, B); }
        for (int32 K = 0; K < 4; ++K)   // the corner towers, in drums
        {
            const FVector F((K % 2 ? 1.f : -1.f) * Hw, (K / 2 ? 1.f : -1.f) * Hw, -20); for (int32 D = 0; D < 4; ++D) { M.New(.5f + .11f * D + .02f * K); FMapSurf& S = M.In(PCastleB); Drum(S, F + FVector(0, 0, 190.f * D), D ? 172.f : 190.f, 172, 190, 26, D % 2 ? B : A); if (D == 0) Drum(S, F, 200, 192, 50, 26, Moss, 0.f); }
            M.New(.92f + .015f * K); FMapSurf& S = M.In(PCastleB); Drum(S, F + FVector(0, 0, 760), 172, 206, 40, 26, A); for (int32 J = 0; J < 10; ++J) { const float An = UE_TWO_PI * J / 10.f; Bx(S, F + FVector(180 * FMath::Cos(An), 180 * FMath::Sin(An), 838), {24, 32, 38}, B, 0.f, FRotator(0, FMath::RadiansToDegrees(An), 0)); } for (const float An : {-1.9f, -1.2f}) { const FVector N(FMath::Cos(An), FMath::Sin(An), 0), T(-N.Y, N.X, 0), P = F + N * 174.f + FVector(0, 0, 470); MQuad(M.In(PCastleB), P - T * 9 - FVector(0, 0, 50), P + T * 9 - FVector(0, 0, 50), P + T * 9 + FVector(0, 0, 50), P - T * 9 + FVector(0, 0, 50), N, FColor(255, 160, 60, 0), 0.f, .3f + .1f * K); }
        }
        for (int32 F = 0; F < 4; ++F) for (int32 Sd = 0; Sd < 2; ++Sd)   // the keep
        {
            M.New(.55f + .1f * F + .03f * Sd); FMapSurf& S = M.In(PCastleB); const FVector C((Sd ? 1.f : -1.f) * 150.f, 220, F * 250.f + 115.f); Bx(S, C, {150, 260, 125}, (F + Sd) % 2 ? A : B, 1.f); for (int32 K = 0; K < 2; ++K) { const FVector P = C + FVector((K ? 1.f : -1.f) * 68.f, -262, 14); MQuad(S, P + FVector(-20, 0, -58), P + FVector(20, 0, -58), P + FVector(20, 0, 58), P + FVector(-20, 0, 58), -FVector::RightVector, FColor(255, 164, 66, 0), 0.f, F ? .1f + .7f * Rn(F * 3.f + K, float(Sd)) : 5.f); Bx(S, P + FVector(0, 0, -66), {30, 9, 8}, A); Bx(S, P + FVector(0, 0, 66), {30, 9, 9}, A); }
            if (F == 3) { Bx(S, C + FVector(0, 0, 130), {164, 276, 12}, A); for (int32 K = 0; K < 3; ++K) for (const float Y : {-262.f, 262.f}) Bx(S, C + FVector((K - 1) * 100.f, Y, 178), {30, 16, 36}, B); }
        }
        auto Flag = [&](const FVector& At, float Wd, float Drop, float D) { FMendLife& L = M.Life(1, At, D, .8f); HangSword(M.LifeSurf(L, XBanner), FVector::ZeroVector, FVector::ForwardVector, -FVector::RightVector, Wd, Drop, D * 7.f, Drop > 500.f ? 1.2f : .9f); };
        for (const float Sd : {-1.f, 1.f}) { Flag({Sd * 175.f, -Hw - 100.f, 520}, 105, 380, .1f + .1f * Sd); Flag({Sd * 510.f, -Hw - 74.f, 395}, 120, 340, .35f + .1f * Sd); } Flag({0, -66, 890}, 170, 640, .5f);
        M.Lamp({0, -Hw + 160.f, 190}, {1.f, .62f, .28f}, 70.f, 800.f, .3f, true); M.Lamp({0, -300, 200}, {1.f, .62f, .28f}, 300.f, 900.f, .5f, true);
        const FString Tree[] = {Named(TEXT("Feywild"), TEXT("SM_FeyOakDense0")), Named(TEXT("Feywild"), TEXT("SM_FeyOakDense1"))}; M.Scatter(Tree, 8, 1080.f, 1400.f, 520.f, 800.f, .1f, .8f, true, [](float X, float Y) { return FMath::Max(FMath::Abs(X), FMath::Abs(Y)) > 1060.f && !(Y < -500.f && FMath::Abs(X) < 700.f); });
    }

    void MakeFrost(FMendMaker& M)
    {
        FMendWorld& W = M.W; W.R = 1550.f;
        W.H = [](float X, float Y) { float Sum = 0.f, Amp = 1.f, F = 1.f / 900.f, Wt = 1.f; for (int32 O = 0; O < 5; ++O) { float N = 1.f - FMath::Abs(2.f * Noise(X * F + O * 3.7f + 2.f, Y * F + O * 1.9f + 6.f) - 1.f); N *= N; Sum += N * Amp * Wt; Wt = FMath::Clamp(N * 1.7f, 0.f, 1.f); Amp *= .5f; F *= 2.1f; } const float Back = E3(Sp(Y, -80.f, 620.f)) * (1.f - E3(Sp(FMath::Sqrt(X * X + Y * Y), 1050.f, 1600.f)) * .6f); return Back * (120.f + 640.f * Sum) + 26.f * (Fbm(X / 300.f, Y / 300.f) - .5f) * (1.f - Back); };
        W.Skin = [](float X, float Y, float Nz, float Z) { if (Z < -190.f) return Tn(.3f, .42f, .58f, 1.f); const float K = Sp(Nz, .66f, .44f); return Tn(FMath::Lerp(1.f, .21f, K), FMath::Lerp(1.f, .37f, K), FMath::Lerp(1.f, .66f, K), K); }; M.Ground(PFrostG, 1050.f);
        const FColor Ice(215, 230, 240, 255);
        auto Spire = [&](float X, float Y, float H, float Rr, float D) { FMendLife& L = M.Life(0, M.On(X, Y, -20.f), D, .7f); FMapSurf& S = M.LifeSurf(L, XIce); const FVector2D Pf[] = {{0.f, H}, {Rr * .62f, H * .86f}, {Rr, 0.f}, {Rr * 1.05f, -20.f}}; S.Lathe(FVector::ZeroVector, Pf, 6, Ice, M.R.FRandRange(.6f, .9f)); const FQuat Q(FRotator(M.R.FRandRange(-15.f, 15.f), M.R.FRandRange(0.f, 180.f), M.R.FRandRange(-15.f, 15.f))); for (int32 V = 0; V < S.V.Num(); ++V) { S.V[V] = Q.RotateVector(S.V[V]); S.N[V] = Q.RotateVector(S.N[V]); S.Tan[V].TangentX = Q.RotateVector(S.Tan[V].TangentX); } };
        for (int32 C = 0; C < 7; ++C) { const float A = -2.9f + C * .95f, Rr = 620.f + 420.f * M.R.FRand(), X = Rr * FMath::Cos(A), Y = Rr * FMath::Sin(A) * .8f + 40.f; for (int32 K = 0; K < 6; ++K) Spire(X + M.R.FRandRange(-110.f, 110.f), Y + M.R.FRandRange(-110.f, 110.f), M.R.FRandRange(120.f, 470.f), M.R.FRandRange(26.f, 66.f), .08f * C + .06f * K); }
        for (int32 K = 0; K < 8; ++K) { const float A = -2.6f + K * .27f * PI * .8f; M.New(.55f + .05f * K); const float X = 380.f * FMath::Cos(A) - 60.f, Y = -420.f + 240.f * FMath::Sin(A); Bx(M.In(PFrostG), M.On(X, Y, 16.f), {M.R.FRandRange(60.f, 130.f), M.R.FRandRange(50.f, 90.f), 22}, Tn(.62f, .84f, 1.f), 1.f, FRotator(M.R.FRandRange(-9.f, 9.f), M.R.FRandRange(0.f, 180.f), M.R.FRandRange(-9.f, 9.f))); }
        M.Lamp({-60, -260, 180}, {.45f, .75f, 1.f}, 300.f, 1100.f, .3f); M.Lamp({520, -200, 260}, {.5f, .8f, 1.f}, 240.f, 900.f, .6f);
    }

    TSharedPtr<FMendPlan> MakePlan()
    {
        auto Plan = MakeShared<FMendPlan>(); void (*const Make[])(FMendMaker&) = {MakeCastle, MakeFrost};
        for (int32 I = 0; I < ADesertMend::Worlds; ++I)
        {
            FMendWorld& W = Plan->W[I]; FMendMaker M(W, I + 6); Make[I](M); FRandomStream R(4406 + I);   // (the seeds they had among the nine)
            for (FMendChunk& C : W.Chunks)
            {
                FBox B(ForceInit); for (const auto& S : C.S) for (const FVector& V : S.Value.V) B += V; if (!C.Mesh.IsEmpty()) B += FBox::BuildAABB(C.MeshAt + FVector(0, 0, C.MeshH * .5f), FVector(C.MeshH * .5f)); C.C = B.GetCenter(); C.Size = float(B.GetExtent().Size());
                const FVector Side = (FVector(C.C.X, C.C.Y, 0.).GetSafeNormal() + FVector(R.GetUnitVector()) * .75).GetSafeNormal(); C.Away = FVector(Side.X, Side.Y, Side.Z * .55 + (C.C.Z > 100. ? .35 : -.12)).GetSafeNormal() * R.FRandRange(1500.f, 4700.f); C.Swirl = R.FRandRange(25.f, 85.f); C.Dur = R.FRandRange(1.5f, 2.2f);
                C.Turn = FRotator(R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f)) * (C.Size > 700.f ? 110.f : 230.f); C.Due = FMath::Clamp(C.Due, 0.f, 1.f);
            }
            float Late = 0.f; for (const FMendChunk& C : W.Chunks) Late = FMath::Max(Late, C.Due); for (FMendChunk& C : W.Chunks) C.Due /= FMath::Max(.01f, Late);
            // the oil at the island's edge: the tear it hangs in, closing after it
            constexpr int32 Np = 14, St = 10, Lv = 5; for (int32 P = 0; P < Np; ++P) { const int32 Base = W.Veil.V.Num(); for (int32 K = 0; K <= St; ++K) { const float U = float(K) / St, A = UE_TWO_PI * (P + U * 1.3f - .15f) / Np, Rr = M.Rim(A) + 40.f; const FVector D(FMath::Cos(A), FMath::Sin(A), 0); for (int32 J = 0; J <= Lv; ++J) { const float H = float(J) / Lv; W.Veil.Vert(D * Rr + FVector(0, 0, H * 330.f * (.8f + .2f * FMath::Sin(U * 12.f + P)) - 60.f), D, FVector2D(U, H), FColor::White); } } for (int32 K = 0; K < St; ++K) for (int32 J = 0; J < Lv; ++J) { const int32 A = Base + K * (Lv + 1) + J, B = A + Lv + 1; W.Veil.Quad(A, A + 1, B + 1, B); W.Veil.Quad(A, B, B + 1, A + 1); } }
            Plan->Pieces += W.Chunks.Num();
        }
        return Plan;
    }
    TWeakObjectPtr<ADesertMend> TheMend;
    constexpr int32 MdSprites = 620;
}
using namespace DesertMendData;

// ---------------------------------------------------------------------------- making it, a little at a time
ADesertMend::ADesertMend() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
float ADesertMend::GetStart() { return CutOf(0); }
float ADesertMend::GetEnd() { return CutOf(Worlds); }
FVector ADesertMend::GetCentre() const { return GetActorLocation() + MdHere; }
void ADesertMend::Cuts(TArray<float>& Out) { for (int32 I = 0; I <= Worlds; ++I) Out.Add(CutOf(I)); }
void ADesertMend::EndPlay(const EEndPlayReason::Type Reason) { if (Making.IsValid()) Making.Wait(); if (Loading) Loading->ReleaseHandle(); if (TheMend.Get() == this) TheMend = nullptr; Super::EndPlay(Reason); }

ADesertMend* ADesertMend::Ready(AActor* Setting)
{
    UWorld* World = Setting ? Setting->GetWorld() : nullptr; if (!World) return nullptr; if (ADesertMend* M = TheMend.Get()) if (M->GetWorld() == World) return M;
    FActorSpawnParameters P; P.Owner = Setting; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; auto* M = World->SpawnActor<ADesertMend>(DesertOrigin(), FRotator::ZeroRotator, P); if (!M) return nullptr; TheMend = M; M->Began = FPlatformTime::Seconds();
    M->Making = Async(EAsyncExecution::ThreadPool, []() { return MakePlan(); });
    // everything it will need, read from the disk in the background
    TArray<FSoftObjectPath> Need; auto Add = [&](const FString& S) { Need.AddUnique(FSoftObjectPath(S)); };
    for (const FPhoto& Q : Photos) for (const TCHAR* N : {Q.A, Q.B}) { Add(Photo(N, false)); Add(Photo(N, true)); } for (const TCHAR* O : Others) Add(O); for (const TCHAR* O : {MdPiece, MdGlow, MdVeil, MdBark}) Add(O);
    for (const TCHAR* N : {TEXT("SM_FeyOakDense0"), TEXT("SM_FeyOakDense1")}) Add(Named(TEXT("Feywild"), N));
    M->Loading = UAssetManager::GetStreamableManager().RequestAsyncLoad(Need, FStreamableDelegate(), FStreamableManager::DefaultAsyncLoadPriority); return M;
}

void ADesertMend::Enqueue()
{
    bQueued = true; Plan = Making.Get(); Making = {}; Now.SetNum(Worlds); if (!Plan) { ++Missing; return; } Pieces = Plan->Pieces;
    for (int32 I = 0; I < Worlds; ++I)
    {
        Queue.Add([this, I]()
        {
            FWorldNow& N = Now[I]; N.Root = NewObject<USceneComponent>(this); N.Root->SetupAttachment(RootComponent); N.Root->SetMobility(EComponentMobility::Movable); N.Root->SetRelativeLocation(MdHere + MdAt[I]); N.Root->SetVisibility(false); N.Root->RegisterComponent(); Kept.Add(N.Root); N.Mats.Init(nullptr, PhotoCount);
        });
        auto Skin = [this, I](UProceduralMeshComponent* M, TArray<TPair<int32, FMapSurf>>& S)
        {
            for (int32 K = 0; K < S.Num(); ++K)
            {
                const int32 Id = S[K].Key; FMapSurf& F = S[K].Value; M->CreateMeshSection(K, F.V, F.T, F.N, F.UV, F.C, F.Tan, false); UMaterialInterface* Mat = nullptr;
                if (Id < PhotoCount)
                {
                    UMaterialInstanceDynamic*& Mid = Now[I].Mats[Id];
                    if (!Mid) if (auto* Base = LoadObject<UMaterialInterface>(nullptr, MdPiece)) { Mid = UMaterialInstanceDynamic::Create(Base, this); Kept.Add(Mid); const FPhoto& Q = Photos[Id]; auto Tex = [&](const TCHAR* P, const TCHAR* N, bool bN) { if (auto* T = LoadObject<UTexture>(nullptr, *Photo(N, bN))) Mid->SetTextureParameterValue(P, T); else { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), N); } }; Tex(TEXT("D"), Q.A, false); Tex(TEXT("NM"), Q.A, true); Tex(TEXT("D2"), Q.B, false); Tex(TEXT("NM2"), Q.B, true); Mid->SetScalarParameterValue(TEXT("TA"), Q.Ta); Mid->SetScalarParameterValue(TEXT("TB"), Q.Tb); }
                    Mat = Mid;
                }
                else Mat = LoadObject<UMaterialInterface>(nullptr, Others[Id - PhotoCount]);
                if (!Mat) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING mend material %d"), Id); } M->SetMaterial(K, Mat);
            }
            S.Empty();
        };
        auto Mesh = [this](USceneComponent* On, const FString& Path, const FVector& At, float Yaw, float H, bool bShadow)
        {
            auto* SM = LoadObject<UStaticMesh>(nullptr, *Path); if (!SM) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), *Path); return; }
            auto* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(SM); C->SetupAttachment(On); C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->SetCastShadow(bShadow); C->SetCullDistance(0.f); C->bNeverDistanceCull = true; C->SetRelativeLocationAndRotation(At, FRotator(0, Yaw, 0)); C->SetRelativeScale3D(FVector(H / FMath::Max(1.f, float(SM->GetBoundingBox().GetSize().Z)))); C->SetVisibility(false);
            if (Path.Contains(TEXT("FeyOak"))) for (int32 K = 0; K < C->GetNumMaterials(); ++K) if (UMaterialInterface* Mt = C->GetMaterial(K)) { const FString N = Mt->GetName(); if (N.Contains(TEXT("Bark")) || N.Contains(TEXT("FeyPlant"))) C->SetMaterial(K, LoadObject<UMaterialInterface>(nullptr, MdBark)); }
            C->RegisterComponent();
        };
        auto Proc = [this, I](bool bShadow) { auto* M = NewObject<UProceduralMeshComponent>(this); M->SetupAttachment(Now[I].Root); M->SetMobility(EComponentMobility::Movable); M->bUseAsyncCooking = false; M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCanEverAffectNavigation(false); M->SetCastShadow(bShadow); M->bCastShadowAsTwoSided = true; M->bNeverDistanceCull = true; M->SetVisibility(false); M->RegisterComponent(); return M; };
        for (int32 K = 0; K < Plan->W[I].Chunks.Num(); ++K) Queue.Add([this, I, K, Skin, Mesh, Proc]() { FMendChunk& C = Plan->W[I].Chunks[K]; auto* M = Proc(true); Skin(M, C.S); if (!C.Mesh.IsEmpty()) Mesh(M, C.Mesh, C.MeshAt, C.MeshYaw, C.MeshH, true); Now[I].Chunks.Add(M); });
        for (int32 K = 0; K < Plan->W[I].Lives.Num(); ++K) Queue.Add([this, I, K, Skin, Mesh, Proc]() { FMendLife& L = Plan->W[I].Lives[K]; auto* M = Proc(L.bShadow); M->SetRelativeLocation(L.At); Skin(M, L.S); if (!L.Mesh.IsEmpty()) Mesh(M, L.Mesh, FVector::ZeroVector, L.Yaw, L.MeshH, L.bShadow); M->SetRelativeScale3D(FVector(.001f)); Now[I].Lives.Add(M); });
        Queue.Add([this, I, Proc]()
        {
            for (const FMendLamp& Q : Plan->W[I].Lamps) { auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(Now[I].Root); L->SetMobility(EComponentMobility::Movable); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f); L->SetLightColor(Q.C); L->SetAttenuationRadius(Q.R); L->SetCastShadows(false); L->SetRelativeLocation(Q.At); L->SetVisibility(false); L->RegisterComponent(); Now[I].Lamps.Add(L); }
            auto* V = Proc(false); FMapSurf& S = Plan->W[I].Veil; V->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); V->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, MdVeil)); V->SetTranslucentSortPriority(2); Now[I].Veil = V;
        });
    }
    Queue.Add([this]()
    {
        // the motes, flashes and rings: one mesh of quads, set again each frame
        Lv.Init(FVector::ZeroVector, MdSprites * 4); Ln.Init(FVector::UpVector, MdSprites * 4); Lc.Init(FColor(0, 0, 0, 0), MdSprites * 4); TArray<int32> T; TArray<FProcMeshTangent> Tg; for (int32 K = 0; K < MdSprites; ++K) { Lu.Append({FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1)}); T.Append({K * 4, K * 4 + 1, K * 4 + 2, K * 4, K * 4 + 2, K * 4 + 3}); }
        Light = NewObject<UProceduralMeshComponent>(this, TEXT("MendLight")); Light->SetupAttachment(RootComponent); Light->SetMobility(EComponentMobility::Movable); Light->SetRelativeLocation(MdHere); Light->SetCollisionEnabled(ECollisionEnabled::NoCollision); Light->SetCastShadow(false); Light->bNeverDistanceCull = true; Light->SetBoundsScale(100.f); Light->SetVisibility(false); Light->RegisterComponent(); Light->CreateMeshSection(0, Lv, T, Ln, Lu, Lc, Tg, false); Light->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, MdGlow)); Light->SetTranslucentSortPriority(4);
        auto Sound = [this](const TCHAR* N) { auto* S = LoadObject<USoundBase>(nullptr, *Named(TEXT("Audio/SFX"), N)); Missing += !S; return S; }; for (const TCHAR* N : {TEXT("SFX_TempleSlabFall_00"), TEXT("SFX_TempleSlabFall_01"), TEXT("SFX_TempleSlabCrack_00")}) Lock.Add(Sound(N));
        if (AActor* S = GetOwner()) Sun = S->FindComponentByClass<UDirectionalLightComponent>(); Missing += !Sun;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_MEND_BUILT worlds=%d pieces=%d steps=%d missing=%d worst_ms=%.1f seconds=%.1f"), Worlds, Pieces, Queue.Num(), Missing, Worst * 1000., FPlatformTime::Seconds() - Began);
    });
}

bool ADesertMend::Emit(double Budget)
{
    if (!bQueued) { if (!Making.IsReady() || (Loading && !Loading->HasLoadCompleted())) return false; Enqueue(); return false; }
    const double T0 = FPlatformTime::Seconds(); while (Next < Queue.Num()) { const double A = FPlatformTime::Seconds(); const TFunction<void()> F = MoveTemp(Queue[Next++]); F(); Worst = FMath::Max(Worst, FPlatformTime::Seconds() - A); if (FPlatformTime::Seconds() - T0 > Budget) break; }
    return Next >= Queue.Num();
}
void ADesertMend::Tick(float DeltaSeconds) { Super::Tick(DeltaSeconds); if (Emit(.0015)) SetActorTickEnabled(false); }
void ADesertMend::Finish()
{
    if (bQueued && Next >= Queue.Num()) return; const double T0 = FPlatformTime::Seconds(); const int32 Left = bQueued ? GetLeft() : -1;
    if (!bQueued) { if (Making.IsValid()) Making.Wait(); if (Loading) Loading->WaitUntilComplete(); Emit(0.); if (!bQueued) Enqueue(); } Emit(1e9); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_MEND_FINISHED left=%d seconds=%.2f"), Left, FPlatformTime::Seconds() - T0);
}

// ---------------------------------------------------------------------------- the clock
void ADesertMend::Show(int32 W, bool bShown) { FWorldNow& N = Now[W]; if (N.Shown == int32(bShown) || !N.Root) return; N.Shown = bShown; N.Root->SetVisibility(bShown, true); }

// a world T seconds into its own time (its pieces lie broken before 0)
void ADesertMend::Pose(int32 I, float T, float All)
{
    FWorldNow& N = Now[I]; if (!N.Root || !Plan) return; const FMendWorld& W = Plan->W[I]; const float M = MendAt(I); const bool bWhole = T > M + 2.6f; if (bWhole && N.bSettled) return; N.bSettled = bWhole;
    for (int32 K = 0; K < N.Chunks.Num(); ++K)
    {
        const FMendChunk& C = W.Chunks[K]; const float At = .55f + C.Due * (M - .55f), U = (T - At + C.Dur) / C.Dur; float Rem = 0.f, Jolt = 0.f;
        if (U < 0.f) Rem = 1.f + FMath::Min(.22f, -U * .05f) + .02f * FMath::Sin(All * .6f + K); else if (U < 1.f) Rem = FMath::Lerp(1.f + .02f * FMath::Sin(All * .6f + K) * (1.f - U), 0.f, U * U); else if (!bWhole) { const float S = T - At; Jolt = S < .6f ? FMath::Exp(-S * 9.f) * FMath::Sin(S * 46.f) * 7.f : 0.f; }
        const FQuat Q = (C.Turn * Rem).Quaternion(); const FVector Off = FRotator(0, C.Swirl * Rem, 0).RotateVector(C.Away) * Rem + C.Away.GetSafeNormal() * Jolt; N.Chunks[K]->SetRelativeLocationAndRotation(C.C + Off - Q.RotateVector(C.C), Q);
    }
    for (int32 K = 0; K < N.Lives.Num(); ++K)
    {
        const FMendLife& L = W.Lives[K]; const float U = FMath::Clamp((T - M - L.Delay) / L.Dur, 0.f, 1.f), E = U >= 1.f ? 1.f : L.Kind == 0 ? 1.f + 2.4f * FMath::Pow(U - 1.f, 3.f) + 1.4f * FMath::Square(U - 1.f) : E3(U); USceneComponent* C = N.Lives[K];
        if (L.Kind == 0) C->SetRelativeScale3D(FVector(FMath::Max(.001f, E))); else if (L.Kind == 1) C->SetRelativeScale3D(U <= 0.f ? FVector(.001f) : FVector(1.f, 1.f, FMath::Max(.002f, E))); else if (L.Kind == 3) C->SetRelativeScale3D(U <= 0.f ? FVector(.001f) : FVector(1.f, FMath::Max(.01f, E), FMath::Max(.01f, E))); else { C->SetRelativeScale3D(U <= 0.f ? FVector(.001f) : FVector(FMath::Lerp(.8f, 1.f, E), FMath::Lerp(.8f, 1.f, E), 1.f)); C->SetRelativeLocation(L.At - FVector(0, 0, L.Rise * (1.f - E))); }
    }
    const float Glow = T < M ? .9f + .25f * FMath::Sin(All * 2.3f + I) + 1.1f * E3(Sp(T, M - 1.6f, M)) : 3.4f * FMath::Exp(-(T - M) * 2.2f), Lit = Sp(T, M + .1f, M + 1.5f); for (UMaterialInstanceDynamic* Mt : N.Mats) if (Mt) { Mt->SetScalarParameterValue(TEXT("Glow"), bWhole ? 0.f : Glow * .1f); Mt->SetScalarParameterValue(TEXT("Lit"), Lit); }
    for (int32 K = 0; K < N.Lamps.Num(); ++K) { const FMendLamp& Q = W.Lamps[K]; const float On = E3((T - M - Q.Delay) / .35f); N.Lamps[K]->SetIntensity(Q.I * On * (Q.bFlicker ? .84f + .16f * FMath::Sin(All * 13.f + K * 2.f) * FMath::Sin(All * 7.3f + K) : 1.f)); }
    if (N.Veil) { const float Z = 1.f - E3(Sp(T, M - .2f, M + .7f)); N.Veil->SetRelativeScale3D(Z <= .004f ? FVector(.001f) : FVector(1.f, 1.f, Z)); }
}

void ADesertMend::Sprite(const FVector& P, float R, const FLinearColor& C, float A, const FVector& X, const FVector& Y)
{
    if (Sprites >= MdSprites || A <= .003f) return; const int32 I = Sprites++ * 4; Lv[I] = P - X * R - Y * R; Lv[I + 1] = P + X * R - Y * R; Lv[I + 2] = P + X * R + Y * R; Lv[I + 3] = P - X * R + Y * R; const FColor K = FLinearColor(C.R, C.G, C.B, FMath::Min(A, 1.f)).QuantizeRound(); for (int32 J = 0; J < 4; ++J) Lc[I + J] = K;
}

void ADesertMend::Stage(float T, float Before, const FVector& Eye)
{
    if (!bQueued || Next < Queue.Num()) { if (T < GetStart() - 1.f) return; Finish(); } if (!Plan || Now.Num() < Worlds || !Light) return;
    const bool bOn = IsOn(T); if (Light->IsVisible() != bOn) Light->SetVisibility(bOn); int32 Act = -1; for (int32 I = 0; I < Worlds; ++I) { const bool bHere = bOn && T >= CutOf(I) && T < CutOf(I + 1); if (bHere) Act = I; Show(I, bHere); }
    if (!bOn) return; Sounds(Before, T); Pose(Act, LocalT(Act, T), T); if (T >= CutOf(Act) + MdShut) Mended = FMath::Max(Mended, Act + 1);
    Now[Act].Root->SetRelativeTransform(FTransform(FRotator::ZeroRotator, MdHere + MdAt[Act]));
    // the key light, each world's own
    if (Sun) { const FMendKey& Q = MdKey[Act]; Sun->SetWorldRotation(FRotator(Q.Pitch, Q.Yaw, 0)); Sun->SetIntensity(Q.I); Sun->SetLightColor(Q.C); }

    Sprites = 0; const FVector E = Eye - GetCentre(); auto Facing = [&](const FVector& P, FVector& X, FVector& Y) { const FVector D = (P - E).GetSafeNormal(); X = FVector::CrossProduct(FVector::UpVector, D).GetSafeNormal(); Y = FVector::CrossProduct(D, X); }; auto Dot = [&](const FVector& P, float R, const FLinearColor& C, float A) { FVector X, Y; Facing(P, X, Y); Sprite(P, R, C, A, X, Y); };
    const FLinearColor Gold(1.f, .74f, .4f), Violet(.7f, .42f, 1.f);
    if (Act >= 0)
    {
        const FMendWorld& W = Plan->W[Act]; const float L = LocalT(Act, T), M = MendAt(Act); const FVector O = MdAt[Act]; const FLinearColor Tint = MdTint[Act];
        for (const FMendChunk& C : W.Chunks) { const float S = L - (.55f + C.Due * (M - .55f)); if (S >= 0.f && S < .45f) { const float K = S / .45f; Dot(O + C.C, FMath::Min(C.Size, 520.f) * (.7f + 1.1f * K), FMath::Lerp(Gold, Violet, K), .5f * FMath::Square(1.f - K)); } }
        if (L > M && L < M + 1.3f)   // the last break shuts: its light goes up off the ground
        {
            const float K = (L - M) / 1.3f; Dot(O + FVector(0, 0, 250), W.R * (1.f + .8f * K), Tint, .35f * FMath::Square(FMath::Square(1.f - K)));
        }
        for (int32 J = 0; J < 300; ++J)   // the dust of it, drawn in; then let go, upward
        {
            const float Pd = 1.1f + 1.3f * Rn(float(J), 1.f), Ph = Rn(float(J), 2.f), U = FMath::Frac(L / Pd + Ph); const FMendChunk& C = W.Chunks[(J * 7) % W.Chunks.Num()]; const float A = UE_TWO_PI * Rn(float(J), 3.f), B = 2.f * Rn(float(J), 4.f) - 1.f; const FVector D(FMath::Cos(A), FMath::Sin(A), B * .7f);
            const float In = 1.f - E3(Sp(L, M - .3f, M + .1f)), Up = E3(Sp(L, M, M + .5f)); if (In > 0.f) { const float K = 1.f - U * U; Dot(O + C.C + FRotator(0, 90.f * K, 0).RotateVector(D) * (1500.f * K), 5.f + 8.f * Rn(float(J), 5.f), J % 3 ? Gold : Violet, In * FMath::Sin(PI * U)); }
            if (Up > 0.f) { const float Rr = W.R * .9f * FMath::Sqrt(Rn(float(J), 6.f)); const FVector G(Rr * FMath::Cos(A), Rr * FMath::Sin(A), 0); const bool bSnow = Act == MFrost; const float Zz = bSnow ? 900.f * (1.f - U) : 40.f + 620.f * U; Dot(O + G + FVector(40.f * FMath::Sin(U * 5.f + J), 40.f * FMath::Cos(U * 4.f + J), Zz + W.H(float(G.X), float(G.Y))), bSnow ? 5.f : 4.f + 7.f * Rn(float(J), 5.f), Tint, Up * .85f * FMath::Sin(PI * U)); }
        }
    }
    for (int32 K = Sprites * 4; K < Lv.Num(); ++K) { Lv[K] = FVector::ZeroVector; Lc[K] = FColor(0, 0, 0, 0); } Light->UpdateMeshSection(0, Lv, Ln, Lu, Lc, TArray<FProcMeshTangent>());
}

void ADesertMend::Sounds(float A, float B)   // (stone going home; no bell: the user, 2027-01-01. The seal itself is the scene's: DesertBlast.cpp)
{
    for (int32 I = 0; I < Worlds; ++I)
    {
        const float M = MendAt(I); if (B < CutOf(I) || B >= CutOf(I + 1)) continue; const float La = LocalT(I, A), Lb = LocalT(I, B); int32 Hits = 0; for (const FMendChunk& K : Plan->W[I].Chunks) { const float At = .55f + K.Due * (M - .55f); Hits += La < At && At <= Lb; }
        if (Hits && B - SoundAt > .11f && Lock.Num()) { SoundAt = B; const int32 K = FMath::RoundToInt(B * 37.f); if (USoundBase* S = Lock[K % Lock.Num()]) UGameplayStatics::PlaySound2D(this, S, .3f + .04f * FMath::Min(Hits, 4), .8f + .4f * Rn(B, 2.f)); }
        if (La < M && M <= Lb) UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_MEND_WHOLE world=%d t=%.2f pieces=%d lives=%d"), I, B, Plan->W[I].Chunks.Num(), Plan->W[I].Lives.Num());
    }
}

// ---------------------------------------------------------------------------- the lens
bool ADesertMend::IsOn(float T) { return T >= GetStart() && T < GetEnd(); }
bool ADesertMend::Lens(float T, FVector& At, FVector& To, float& Focal, float& Stop, float& Roll, float& Focus) const
{
    if (!IsOn(T)) return false; int32 I = 0; while (I + 1 < Worlds && T >= CutOf(I + 1)) ++I; const FMendShot& S = MdShots[I]; const float L = T - CutOf(I), U = L / HomeTime::BarLen, K = 1.f - FMath::Pow(1.f - U, 1.8f), Az = FMath::DegreesToRadians(FMath::Lerp(S.Az0, S.Az1, K)), El = FMath::DegreesToRadians(FMath::Lerp(S.El0, S.El1, K));
    To = GetCentre() + MdAt[I] + FMath::Lerp(S.To0, S.To1, double(K)); At = To + FVector(FMath::Cos(Az) * FMath::Cos(El), FMath::Sin(Az) * FMath::Cos(El), FMath::Sin(El)) * double(FMath::Lerp(S.D0, S.D1, K)); Focal = S.Focal; Stop = 5.6f; Focus = float(FVector::Dist(At, To)); Roll = (I ? 1.f : -1.f) * 9.f * (1.f - K);
    const float Sh = L < MdShut ? 3.f + 10.f * FMath::Square(L / MdShut) : 30.f * FMath::Exp(-(L - MdShut) * 5.f); At += FVector(FMath::Sin(T * 61.f), FMath::Sin(T * 53.f + 1.f), FMath::Sin(T * 71.f + 2.f)) * Sh; return true;
}
