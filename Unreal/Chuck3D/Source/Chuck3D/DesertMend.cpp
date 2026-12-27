// The nine worlds coming back together on the way home (Claude, 2026-12-27; DesertMend.h).
#include "DesertMend.h"
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "CityDayKit.h"
#include "FeyMesh.h"
#include "ShipSetting.h"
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
    void MendShip(float S, TArray<FMapSurf>& Wood, TArray<FMapSurf>& Sails, TArray<FVector>& SailAt);   // DesertWreck.cpp
    void MendPalm(FMapSurf& Trunk, FMapSurf& Leaves, int32 Seed, float Height, float LeanYaw, float Lean);   // DesertOasis.cpp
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
    enum EMendWorld : int32 { MCity, MTemple, MChult, MFey, MHell, MShip, MCastle, MFrost, MSand };
    enum EMendMat : int32 { PCityG, PCityB, PTempleG, PTempleB, PChultG, PFeyG, PHellG, PShipG, PCastleG, PCastleB, PFrostG, PSandG, PSandB, PhotoCount, XIce = PhotoCount, XWater, XFall, XLava, XWreck, XSail, XBanner, XPaint, MatCount };
    struct FPhoto { const TCHAR *A, *B; float Ta, Tb; };
    const FPhoto Photos[PhotoCount] = {{TEXT("City/Textures/T_asphalt_03"), TEXT("Desert/Tex/T_rock_face"), 300, 500}, {TEXT("City/Textures/T_red_brick_03"), TEXT("City/Textures/T_concrete_tiles_02"), 230, 300}, {TEXT("ChultRuins/T_mossy_stone_wall*"), TEXT("ChultRuins/T_rock_wall_08*"), 420, 520}, {TEXT("ChultRuins/T_rock_wall_08*"), TEXT("ChultRuins/T_mossy_stone_wall*"), 330, 330},
        {TEXT("ChultNature/T_forest_ground_04*"), TEXT("ChultGorge/T_cliff_side*"), 380, 620}, {TEXT("ChultGorge/T_aerial_grass_rock*"), TEXT("ChultGorge/T_aerial_rocks_02*"), 620, 600}, {TEXT("Phlegethos/T_volcanic_rock_tiles*"), TEXT("Phlegethos/T_dark_rock_02*"), 420, 300}, {TEXT("ChultGorge/T_aerial_rocks_02*"), TEXT("Desert/Tex/T_rock_face"), 520, 500},
        {TEXT("Desert/Tex/T_forrest_ground_01"), TEXT("Desert/Tex/T_rock_face"), 380, 500}, {TEXT("Desert/Tex/T_medieval_blocks_03"), TEXT("Desert/Tex/T_mossy_cobblestone"), 300, 260}, {TEXT("Desert/Tex/T_aerial_beach_01"), TEXT("Desert/Tex/T_rock_face"), 700, 520}, {TEXT("Desert/Tex/T_aerial_beach_01"), TEXT("Desert/Tex/T_worn_rock_natural_01"), 420, 520}, {TEXT("Desert/Tex/T_worn_rock_natural_01"), TEXT("Desert/Tex/T_rock_face"), 420, 420}};
    const TCHAR* const Others[MatCount - PhotoCount] = {TEXT("/Game/Art/Desert/M_DesertFrost.M_DesertFrost"), TEXT("/Game/Art/Desert/M_DesertWater.M_DesertWater"), TEXT("/Game/Art/Feywild/M_FeyFall.M_FeyFall"), TEXT("/Game/Art/Phlegethos/M_PhlegLava.M_PhlegLava"), TEXT("/Game/Art/Desert/M_DesertWreck.M_DesertWreck"), TEXT("/Game/Art/Ship/M_ShipSail.M_ShipSail"), TEXT("/Game/Art/Desert/M_DesertBanner.M_DesertBanner"), TEXT("/Game/Art/Desert/M_DesertPaint.M_DesertPaint")};
    const TCHAR* const MdPiece = TEXT("/Game/Art/Desert/M_MendPiece.M_MendPiece"); const TCHAR* const MdGlow = TEXT("/Game/Art/Desert/M_MendGlow.M_MendGlow"); const TCHAR* const MdVeil = TEXT("/Game/Art/Materials/M_AstralOilDay.M_AstralOilDay"); const TCHAR* const MdBark = TEXT("/Game/Art/Desert/M_DesertBark.M_DesertBark");
    // "Folder/T_name" -> the photo's asset, its colour or its relief (a star: its files end in _2k)
    FString Photo(const TCHAR* N, bool bNormal) { FString P(N); const bool b2k = P.RemoveFromEnd(TEXT("*")); P += bNormal ? TEXT("_nor_dx") : TEXT("_diff"); if (b2k) P += TEXT("_2k"); return FString::Printf(TEXT("/Game/Art/%s.%s"), *P, *FPaths::GetBaseFilename(P)); }
    FString Named(const TCHAR* Dir, const FString& N) { return FString::Printf(TEXT("/Game/Art/%s/%s.%s"), Dir, *N, *N); }

    // where the nine hang, before him (from where he drifts): three terraces going up and away
    const FVector MdAt[ADesertMend::Worlds] = {{8600, -6100, -3900}, {10200, 300, -4300}, {8800, 5900, -3100}, {15200, -4200, -900}, {15800, 1500, -2300}, {15000, 8600, -1300}, {21500, -9800, 1300}, {23000, -300, 900}, {21000, 10200, 1500}};
    const FVector MdHere(185000.f, 2100.f, 150000.f);   // (DesertBlast.cpp's BlAt)
    const float MdCut[ADesertMend::Worlds + 1] = {19.f, 24.8f, 30.7f, 36.7f, 41.9f, 47.2f, 52.4f, 57.4f, 62.f, 67.4f};
    float LenOf(int32 I) { return MdCut[I + 1] - MdCut[I]; }
    float MendAt(int32 I) { return LenOf(I) * .6f; }      // the last piece locks
    float TurnAt(int32 I) { return LenOf(I) * .55f; }     // the lens goes closer
    // from -Y the front; azimuths from +X, degrees
    const FMendShot MdWide[ADesertMend::Worlds] = {{-128, -100, 9, 12, 5000, 4300, {0, 0, 850}, {0, 0, 950}, 24}, {-62, -88, 16, 13, 4500, 3700, {0, 0, 380}, {0, 0, 520}, 26}, {-120, -92, 17, 13, 4100, 3300, {0, 0, 300}, {0, 0, 380}, 26}, {-60, -84, 12, 15, 3900, 3200, {0, 0, 330}, {0, 0, 420}, 25}, {-118, -96, 22, 17, 4200, 3400, {0, 0, 300}, {0, 0, 420}, 26},
        {-52, -78, 10, 8, 4800, 4200, {0, 0, 500}, {0, 0, 760}, 24}, {-124, -98, 20, 14, 4300, 3500, {0, 0, 300}, {0, 0, 380}, 26}, {-66, -84, 11, 14, 4000, 3300, {0, 0, 350}, {0, 0, 420}, 26}, {-122, -97, 13, 10, 4100, 3300, {0, 0, 300}, {0, 0, 370}, 26}};
    const FMendShot MdNear[ADesertMend::Worlds] = {{-106, -96, 4, 8, 3100, 2700, {0, 100, 700}, {0, 200, 1000}, 24}, {-99, -92, 7, 10, 2800, 2350, {0, 0, 600}, {0, 0, 790}, 27}, {-106, -96, 7, 10, 2250, 1850, {0, 250, 330}, {0, 280, 400}, 26}, {-74, -84, 5, 9, 2500, 2050, {0, 0, 420}, {0, 0, 580}, 26}, {-100, -93, 14, 20, 2450, 2050, {0, 0, 390}, {0, 0, 480}, 28},
        {-42, -54, 6, 9, 3900, 3500, {50, 0, 800}, {0, 0, 950}, 25}, {-100, -91, 8, 11, 2800, 2350, {0, -300, 420}, {0, -200, 560}, 27}, {-78, -86, 6, 9, 2350, 1950, {0, 100, 380}, {0, 100, 440}, 26}, {-104, -95, 6, 9, 2650, 2150, {0, 0, 360}, {0, 0, 440}, 26}};
    struct FMendKey { float Pitch, Yaw, I; FLinearColor C; };
    const FMendKey MdKey[ADesertMend::Worlds] = {{-26, 52, 4.2f, {.66f, .74f, 1.f}}, {-34, 124, 6.8f, {1.f, .88f, .72f}}, {-42, 48, 7.6f, {1.f, .92f, .74f}}, {-34, 132, 6.2f, {1.f, .84f, .95f}}, {-30, 60, 5.2f, {1.f, .56f, .4f}}, {-28, 140, 7.6f, {1.f, .86f, .66f}}, {-30, 40, 7.6f, {1.f, .82f, .58f}}, {-24, 135, 6.f, {.74f, .86f, 1.f}}, {-19, 40, 8.6f, {1.f, .68f, .4f}}};
    const FLinearColor MdTint[ADesertMend::Worlds] = {{1.f, .72f, .36f}, {1.f, .8f, .4f}, {.55f, 1.f, .45f}, {.75f, .6f, 1.f}, {1.f, .34f, .08f}, {.5f, .85f, 1.f}, {1.f, .82f, .45f}, {.7f, .9f, 1.f}, {1.f, .75f, .38f}};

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
        // a flat of water or lava, risen into its hollow
        void Pool(int32 Mat, const FVector& At, float Rx, float Ry, float Rise, float Delay, const FColor& C, float Uv, float Wob = .22f)
        {
            FMendLife& L = Life(2, At, Delay, 1.1f); L.Rise = Rise; L.bShadow = false; FMapSurf& S = LifeSurf(L, Mat); constexpr int32 N = 48, Rg = 5; const int32 M = S.Vert(FVector::ZeroVector, FVector::UpVector, FVector2D::ZeroVector, C);
            for (int32 J = 1; J <= Rg; ++J) for (int32 K = 0; K < N; ++K) { const float A = UE_TWO_PI * K / N, F = float(J) / Rg * (1.f - Wob * .5f + Wob * Noise(FMath::Cos(A) * 1.6f + Seed, FMath::Sin(A) * 1.6f + 3.f)); const FVector P(FMath::Cos(A) * Rx * F, FMath::Sin(A) * Ry * F, 0); S.Vert(P, FVector::UpVector, FVector2D(P.X, P.Y) / Uv, FColor(C.R, C.G, C.B, Mat == XWater ? uint8(C.A * (J < Rg ? 1.f - .1f * float(J) : .22f)) : C.A)); }
            for (int32 K = 0; K < N; ++K) { const int32 K1 = (K + 1) % N; S.TriFacing(M, M + 1 + K, M + 1 + K1, FVector::UpVector); for (int32 J = 0; J + 1 < Rg; ++J) { const int32 A = M + 1 + J * N + K, B = M + 1 + J * N + K1; S.TriFacing(A, B, B + N, FVector::UpVector); S.TriFacing(A, B + N, A + N, FVector::UpVector); } }
        }
        // falling water, let down from a lip facing -Y
        void Curtain(const FVector& Lip, float Half, float Drop, float Out, float Delay)
        {
            FMendLife& L = Life(1, Lip, Delay, .9f); L.bShadow = false; FMapSurf& S = LifeSurf(L, XFall); constexpr int32 Ac = 18, Dn = 14;
            for (int32 Q = 0; Q < 2; ++Q) { const int32 B = S.V.Num(); for (int32 I = 0; I <= Dn; ++I) for (int32 J = 0; J <= Ac; ++J) { const float V = float(I) / Dn, U = float(J) / Ac, Sd = FMath::Abs(U - .5f) * 2.f; S.Vert(FVector((U - .5f) * 2.f * Half * (1.f - .14f * Q) + 12.f * Q, -Out * FMath::Sqrt(V) * (1.f - .18f * Q) - 14.f * FMath::Sin(U * 19.f + Q) * V, -V * Drop), FVector(0, -1, 0), FVector2D(U * Half / 230.f + Q * .4f, V * Drop / 520.f), FLinearColor(1.f - .4f * V, 0, 0, (1.f - .25f * Q) * FMath::SmoothStep(0.f, .28f, 1.f - Sd)).ToFColor(false)); }
                for (int32 I = 0; I < Dn; ++I) for (int32 J = 0; J < Ac; ++J) { const int32 A = B + I * (Ac + 1) + J; S.TriFacing(A, A + 1, A + Ac + 2, FVector(0, -1, 0)); S.TriFacing(A, A + Ac + 2, A + Ac + 1, FVector(0, -1, 0)); } }
        }
        void Lamp(const FVector& At, const FLinearColor& C, float I, float Rad, float Delay, bool bFlicker = false) { W.Lamps.Add({At, C, I, Rad, Delay, bFlicker}); }
    };

    // ---------------------------------------------------------------------------- the nine
    void MakeCity(FMendMaker& M)
    {
        FMendWorld& W = M.W; W.R = 1650.f; W.H = [](float X, float Y) { return 0.f; };
        W.Skin = [](float X, float Y, float Nz, float Z) { if (Z < -100.f) return Tn(.42f, .42f, .46f, 1.f); return Tn(.5f, .5f, .52f); }; M.Ground(PCityG, 900.f);
        for (int32 Sd = 0; Sd < 2; ++Sd) for (int32 K = 0; K < 4; ++K) { M.New(.45f + .06f * K + .03f * Sd); const float X = -750.f + 500.f * K; Bx(M.In(PCityB), {X, Sd ? -800.f : 560.f, 4}, {249, Sd ? 230.f : 370.f, 12}, Tn(.62f, .6f, .57f, 1.f), 1.f); Bx(M.In(PCityB), {X, Sd ? -563.f : 183.f, 4}, {249, 9, 14}, Tn(.78f, .76f, .7f, 1.f)); }   // (the pavements and their kerbs)
        auto Tower = [&](float X, float Y, float Hx, float Hy, int32 Floors, const FColor& Brick, bool bHalves, float D0)
        {
            constexpr float Fh = 300.f; const FColor Trim = Tn(.62f, .6f, .56f, 1.f), Glass = FColor(255, 178, 92, 0), Cool = FColor(150, 190, 255, 0);
            for (int32 F = 0; F < Floors; ++F) for (int32 Hf = 0; Hf < (bHalves ? 2 : 1); ++Hf)
            {
                M.New(D0 + (.96f - D0) * (F + .5f * Hf + .5f) / (Floors + .5f)); FMapSurf& S = M.In(PCityB); const float Z = 14.f + F * Fh, X0 = bHalves && Hf ? X : X - Hx, X1 = bHalves && !Hf ? X : X + Hx; const FVector C((X0 + X1) * .5f, Y, Z + Fh * .5f), H((X1 - X0) * .5f, Hy, Fh * .5f);
                Bx(S, C, H, F ? Brick : Tn(.5f, .49f, .47f, 1.f), 1.f); Bx(S, C + FVector(0, -6, Fh * .5f - 12.f), H + FVector(4, 8, 12.f - Fh * .5f), Trim);   // (a string course at each floor)
                auto Win = [&](const FVector& P, const FVector& Al, const FVector& N) { const float Hw = F ? 38.f : 60.f, Hh = F ? 78.f : 96.f; const FVector U(0, 0, Hh), A = Al * Hw, Q = P + N * 2.f; const float Sd = .06f + .86f * Rn(float(P.X + P.Y), Z); const bool bDark = Rn(float(P.X), Z + 3.f) > .74f;
                    MQuad(S, Q - A - U, Q + A - U, Q + A + U, Q - A + U, N, Rn(Z, float(P.Y + P.X)) > .82f ? Cool : Glass, 0.f, bDark ? 5.f : Sd); auto Bar = [&](const FVector& O, float Ha, float Hz) { const FVector B0 = P + O; const FVector E(FMath::Abs(Al.X) * Ha + FMath::Abs(N.X) * 5.f, FMath::Abs(Al.Y) * Ha + FMath::Abs(N.Y) * 5.f, Hz); Bx(S, B0, E, Trim); };
                    Bar(FVector(0, 0, -Hh - 6.f), Hw + 12.f, 7.f); Bar(FVector(0, 0, Hh + 7.f), Hw + 9.f, 9.f); Bar(FVector::ZeroVector, Hw, 3.f); Bar(-A, 3.5f, Hh); Bar(A, 3.5f, Hh); };
                const int32 Nw = FMath::Max(1, FMath::RoundToInt((X1 - X0) / 135.f)); for (int32 K = 0; K < Nw; ++K) Win(FVector(X0 + (K + .5f) * (X1 - X0) / Nw, Y - Hy, Z + Fh * .5f), FVector::ForwardVector, -FVector::RightVector);
                const int32 Ns = FMath::Max(1, FMath::RoundToInt(Hy * 2.f / 170.f)); for (int32 K = 0; K < Ns; ++K) for (const float Sd : {-1.f, 1.f}) if (!bHalves || (Sd < 0.f) == (Hf == 0)) Win(FVector(X + Sd * Hx, Y - Hy + (K + .5f) * Hy * 2.f / Ns, Z + Fh * .5f), FVector::RightVector, FVector(Sd, 0, 0));
                if (F == Floors - 1) { Bx(S, C + FVector(0, -10, Fh * .5f + 10.f), FVector(H.X + 12.f, H.Y + 22.f, 14.f), Trim); Bx(S, C + FVector(0, -H.Y + 8.f, Fh * .5f + 44.f), FVector(H.X, 9.f, 32.f), Brick); }
            }
        };
        Tower(-720, 640, 330, 300, 6, Tn(.5f, .42f, .38f), true, .42f); Tower(-20, 560, 290, 260, 4, Tn(.62f, .56f, .5f), true, .5f); Tower(640, 640, 300, 280, 7, Tn(.4f, .36f, .37f), true, .4f);
        // the water tank on the middle roof, the avenue's line, the lamps
        M.New(.97f); { FMapSurf& S = M.In(PCityB); const FVector F(60, 600, 1230); for (const FVector2D& L : {FVector2D(-60, -60), FVector2D(60, -60), FVector2D(60, 60), FVector2D(-60, 60)}) Bx(S, F + FVector(L.X, L.Y, 90), FVector(6, 6, 90), Tn(.2f, .19f, .18f, 1.f)); Drum(S, F + FVector(0, 0, 180), 96, 92, 170, 18, Tn(.42f, .3f, .22f, 1.f)); Drum(S, F + FVector(0, 0, 350), 104, 4, 80, 18, Tn(.2f, .19f, .19f, 1.f), 0.f); }
        { FMendLife& L = M.Life(0, FVector(0, -190, 1.5f), 0.f, .5f); L.bShadow = false; FMapSurf& S = M.LifeSurf(L, PCityB); for (int32 K = -5; K < 6; ++K) MQuad(S, {K * 230.f - 70.f, -7, 0}, {K * 230.f + 70.f, -7, 0}, {K * 230.f + 70.f, 7, 0}, {K * 230.f - 70.f, 7, 0}, FVector::UpVector, Tn(1.f, .78f, .2f, 1.f)); for (int32 K = 0; K < 9; ++K) MQuad(S, {330, -330.f + K * 62.f, 0}, {560, -330.f + K * 62.f, 0}, {560, -298.f + K * 62.f, 0}, {330, -298.f + K * 62.f, 0}, FVector::UpVector, Tn(1.f, 1.f, .95f, 1.f)); }
        for (int32 K = 0; K < 4; ++K)
        {
            const float X = -1050.f + 700.f * K; M.New(.7f + .07f * K); FMapSurf& S = M.In(PCityB); const FColor Iron = Tn(.12f, .13f, .13f, 1.f); Drum(S, {X, 215, 14}, 15, 12, 60, 12, Iron); Drum(S, {X, 215, 74}, 8, 6, 420, 10, Iron, 0.f); Bx(S, {X, 150, 490}, {5, 70, 5}, Iron); Bx(S, {X, 80, 484}, {15, 38, 8}, Iron); MQuad(S, {X - 13, 46, 475.5f}, {X + 13, 46, 475.5f}, {X + 13, 112, 475.5f}, {X - 13, 112, 475.5f}, -FVector::UpVector, FColor(255, 190, 110, 0), 0.f, .05f + .1f * K);
            M.Lamp({X, 60, 440}, {1.f, .72f, .4f}, 150.f, 1100.f, .15f + .16f * K);
        }
        M.Scatter(MakeArrayView({Named(TEXT("ChultNature"), TEXT("SM_ChultIslandTree"))}), 4, 900.f, 1250.f, 420.f, 560.f, .5f, .9f, true, [](float X, float Y) { return Y < -640.f && FMath::Abs(X) > 350.f; });
    }

    void MakeTemple(FMendMaker& M)
    {
        FMendWorld& W = M.W; W.R = 1650.f; W.H = [](float X, float Y) { return FMath::Max(0.f, FMath::Max(FMath::Abs(X), FMath::Abs(Y)) - 1050.f) * -.12f + 26.f * (Fbm(X / 300.f, Y / 300.f) - .5f) * Sp(FMath::Max(FMath::Abs(X), FMath::Abs(Y)), 900.f, 1100.f); };
        W.Skin = [](float X, float Y, float Nz, float Z) { if (Z < -190.f || Nz < .7f) return Tn(.44f, .46f, .4f, 1.f); const float G = Sp(Fbm(X / 260.f + 3.f, Y / 260.f), .42f, .62f); return FMath::Abs(X) < 260.f && Y < 0.f ? Tn(.56f, .54f, .48f) : Tn(FMath::Lerp(.5f, .36f, G), FMath::Lerp(.5f, .5f, G), FMath::Lerp(.44f, .26f, G)); }; M.Ground(PTempleG, 1000.f);
        const FColor St = Tn(.6f, .57f, .5f), Ms = Tn(.5f, .56f, .42f, .7f); constexpr int32 Tiers = 6; constexpr float Th = 150.f;
        for (int32 T = 0; T < Tiers; ++T)
        {
            const float H = 1000.f - 135.f * T, Z = T * Th; // each tier in eight blocks, with a proud cornice; the stair in the middle of the front
            for (int32 K = 0; K < 9; ++K) { if (K == 4) continue; const int32 Ix = K % 3 - 1, Iy = K / 3 - 1; const float L = H / 3.f; const FVector C(Ix * L * 2.f, Iy * L * 2.f, Z + Th * .5f); M.New(.4f + .42f * (T + M.R.FRand() * .9f) / Tiers); FMapSurf& S = M.In(PTempleB); Bx(S, C, {L, L, Th * .5f}, (K + T) % 3 ? St : Ms, 1.f); Bx(S, C + FVector(Ix * 9.f, Iy * 9.f, Th * .5f - 13.f), {L, L, 14.f}, Ms); }
            M.New(.46f + .42f * (T + .6f) / Tiers); FMapSurf& S = M.In(PTempleB); constexpr int32 Sn = 5; for (int32 K = 0; K < Sn; ++K) { const float Zt = Z + Th * (K + 1) / Sn, Y0 = -H - 9.f - 135.f * (1.f - (K + .5f) / Sn); Bx(S, {0, (Y0 - H + 135.f) * .5f, (Z + Zt) * .5f}, {190, FMath::Abs(Y0 + H - 135.f) * .5f, (Zt - Z) * .5f}, St); } for (const float Sd : {-1.f, 1.f}) Bx(S, {Sd * 214.f, -H - 35.f, Z + 92.f}, {24, 106, 92}, Ms, 1.f);
        }
        const float Tz = Tiers * Th; for (int32 K = 0; K < 6; ++K) { const FVector F((K % 3 - 1) * 170.f, K < 3 ? -170.f : 130.f, Tz); M.New(.86f + .014f * K); FMapSurf& S = M.In(PTempleB); Bx(S, F + FVector(0, 0, 14), {42, 42, 14}, St, 1.f); Drum(S, F + FVector(0, 0, 28), 30, 26, 250, 16, St); Bx(S, F + FVector(0, 0, 290), {40, 40, 12}, Ms); }
        for (int32 K = 0; K < 3; ++K) { M.New(.95f + .02f * K); Bx(M.In(PTempleB), {0, -20, Tz + 325.f + 46.f * K}, {270.f - 62.f * K, 240.f - 62.f * K, 23}, K % 2 ? St : Ms, 1.f); }
        { M.New(.9f); FMapSurf& S = M.In(PTempleB); Bx(S, {0, 60, Tz + 150}, {120, 60, 150}, St, 1.f); MQuad(S, {-62, -2, Tz + 10}, {62, -2, Tz + 10}, {62, -2, Tz + 215}, {-62, -2, Tz + 215}, -FVector::RightVector, FColor(255, 150, 46, 0), 0.f, .1f); }
        M.Lamp({0, -120, Tz + 130}, {1.f, .55f, .2f}, 170.f, 1300.f, .1f, true);
        for (const float Sd : {-1.f, 1.f}) { M.New(.8f + .06f * Sd); M.W.Chunks[M.Cur].Mesh = Named(TEXT("ChultTemple"), TEXT("SM_TempleSerpentHead")); M.W.Chunks[M.Cur].MeshAt = {Sd * 330.f, -1230.f, 40.f}; M.W.Chunks[M.Cur].MeshH = 230.f; M.W.Chunks[M.Cur].MeshYaw = -90.f; Bx(M.In(PTempleB), {Sd * 330.f, -1190.f, 22.f}, {110, 150, 22}, Ms, 1.f);
            M.New(.88f); FMapSurf& S = M.In(PTempleB); const FVector F(Sd * 560.f, -1190.f, 0.f); Drum(S, F, 44, 26, 130, 14, St); Drum(S, F + FVector(0, 0, 130), 34, 66, 46, 14, Ms); Drum(S, F + FVector(0, 0, 168), 54, 54, 9, 14, FColor(255, 120, 24, 0), 0.f); for (int32 V = S.UV.Num() - 14 * 12; V < S.UV.Num(); ++V) S.UV[V] = FVector2D(0, .08); M.Lamp(F + FVector(0, -30, 260), {1.f, .5f, .16f}, 200.f, 1000.f, .25f, true); }
        auto Off = [](float X, float Y) { return FMath::Max(FMath::Abs(X), FMath::Abs(Y)) > 1120.f && !(FMath::Abs(X) < 500.f && Y < 0.f); }; M.Scatter(MakeArrayView({Named(TEXT("ChultNature"), TEXT("SM_ChultIslandTree"))}), 6, 1150.f, 1450.f, 640.f, 900.f, .2f, .7f, true, Off);
        const FString Fern[] = {Named(TEXT("ChultNature"), TEXT("SM_ChultFern0")), Named(TEXT("ChultNature"), TEXT("SM_ChultFern2"))}; M.Scatter(Fern, 26, 1120.f, 1480.f, 50.f, 110.f, 0.f, .8f, false, Off);
    }

    void MakeChult(FMendMaker& M)
    {
        FMendWorld& W = M.W; W.R = 1600.f; const float Sd = M.Seed; auto LipAt = [Sd](float X) { return 400.f - 240.f * FMath::Pow(FMath::Min(1.4f, FMath::Abs(X - 20.f) / 950.f), 1.8f) + 130.f * (Noise(X / 260.f + Sd, 2.f) - .5f); };
        W.H = [LipAt, Sd](float X, float Y) { const float Lip = LipAt(X), Up = E3(Sp(Y, Lip - 60.f, Lip + 90.f)); const float Notch = FMath::Exp(-FMath::Square((X - 20.f) / 190.f)); const float P = FMath::Sqrt(FMath::Square((X - 20.f) / 520.f) + FMath::Square((Y - 20.f) / 330.f));
            return 90.f * (Fbm(X / 420.f + Sd, Y / 420.f) - .45f) + Up * (560.f - 60.f * Notch + 130.f * (Fbm(X / 360.f, Y / 360.f + Sd) - .4f)) + 60.f * (1.f - Up) - 150.f * E3(1.35f - P) * (1.f - Up); };
        W.Skin = [](float X, float Y, float Nz, float Z) { if (Z < -190.f) return Tn(.3f, .37f, .4f, 1.f); const float G = Fbm(X / 210.f, Y / 210.f); return Nz < .72f ? Tn(.27f, .38f, .4f, 1.f) : Tn(FMath::Lerp(.3f, .46f, G), FMath::Lerp(.62f, .56f, G), .27f); }; M.Ground(PChultG, 1000.f);
        for (int32 K = 0; K < 11; ++K) { const float A = K * .62f - 2.6f, X = 20.f + 620.f * FMath::Cos(A), Y = 20.f + 400.f * FMath::Sin(A); if (Y > 230.f) continue; M.New(.55f + .04f * K); FMendChunk& C = W.Chunks[M.Cur]; C.Mesh = Named(TEXT("ChultNature"), FString::Printf(TEXT("SM_ChultRock%d"), K % 6)); C.MeshAt = M.On(X, Y, -30.f); C.MeshH = M.R.FRandRange(90.f, 210.f); C.MeshYaw = M.R.FRandRange(0.f, 360.f); }
        M.Pool(XWater, {20, 20, 36}, 520, 330, 170, 0.f, FColor(255, 255, 255, 235), 400.f); const float Ly = LipAt(20.f) + 55.f, Lz = W.H(20.f, Ly) + 6.f; M.Curtain({20, Ly - 28.f, Lz}, 150, Lz - 34.f, 130, .05f); M.Curtain({-20, Ly - 22.f, Lz - 4.f}, 70, Lz - 38.f, 110, .2f);
        auto Dry = [LipAt](float X, float Y) { const float P = FMath::Sqrt(FMath::Square((X - 20.f) / 520.f) + FMath::Square((Y - 20.f) / 330.f)); return P > 1.3f && FMath::Abs(Y - LipAt(X)) > 95.f && !(FMath::Abs(X) < 230.f && Y > 200.f); };
        const FString Tree[] = {Named(TEXT("ChultNature"), TEXT("SM_ChultIslandTree"))}; M.Scatter(Tree, 9, 700.f, 1330.f, 620.f, 1050.f, 0.f, .7f, true, [&](float X, float Y) { return Dry(X, Y) && !(Y < -350.f && FMath::Abs(X) < 800.f); });
        const FString Fern[] = {Named(TEXT("ChultNature"), TEXT("SM_ChultFern0")), Named(TEXT("ChultNature"), TEXT("SM_ChultFern1")), Named(TEXT("ChultNature"), TEXT("SM_ChultFern2")), Named(TEXT("ChultNature"), TEXT("SM_ChultFern3"))}; M.Scatter(Fern, 60, 350.f, 1400.f, 60.f, 150.f, 0.f, 1.1f, false, Dry);
    }

    void MakeFey(FMendMaker& M)
    {
        FMendWorld& W = M.W; W.R = 1550.f; W.H = [](float X, float Y) { const float D = FMath::Sqrt(X * X + Y * Y), P = FMath::Sqrt(FMath::Square((X - 620.f) / 300.f) + FMath::Square((Y + 520.f) / 210.f)); return 150.f * FMath::Exp(-FMath::Square(D / 620.f)) + 110.f * (Fbm(X / 480.f + 4.f, Y / 480.f) - .5f) - 70.f * E3(1.3f - P); };
        W.Skin = [](float X, float Y, float Nz, float Z) { if (Z < -190.f || Nz < .66f) return Tn(.5f, .46f, .54f, 1.f); const float G = Fbm(X / 240.f, Y / 240.f); return Tn(FMath::Lerp(.44f, .62f, G), FMath::Lerp(.86f, .92f, G), FMath::Lerp(.42f, .36f, G)); }; M.Ground(PFeyG, 1000.f);
        // a ring of old stones, flown back upright, capped two by two
        for (int32 K = 0; K < 9; ++K) { const float A = UE_TWO_PI * K / 9.f + .35f; const FVector F = M.On(900.f * FMath::Cos(A), 780.f * FMath::Sin(A), -20.f); const float H = M.R.FRandRange(230.f, 330.f); M.New(.5f + .045f * K); FMapSurf& S = M.In(PFeyG); const FRotator Ro(M.R.FRandRange(-4.f, 4.f), FMath::RadiansToDegrees(A), M.R.FRandRange(-4.f, 4.f)); Bx(S, F + FVector(0, 0, H * .5f), {34, 62, H * .5f}, Tn(.62f, .62f, .6f, 1.f), 1.f, Ro); Bx(S, F + FVector(0, 0, H + 14.f), {26, 50, 16}, Tn(.5f, .62f, .4f, .4f), 0.f, Ro); }
        M.Grow(Named(TEXT("Feywild"), TEXT("SM_FeyOakDense0")), 0, 60, 1350, 0.f, true, -30.f);
        const FString Big[] = {Named(TEXT("Feywild"), TEXT("SM_FeyGiantToadstool")), Named(TEXT("Feywild"), TEXT("SM_FeyGiantBell"))}; M.Scatter(Big, 9, 480.f, 1250.f, 210.f, 430.f, .15f, .7f, true, [](float X, float Y) { return Y < 300.f; });
        const FString Cap[] = {Named(TEXT("Feywild"), TEXT("SM_FeyCapBlue")), Named(TEXT("Feywild"), TEXT("SM_FeyCapViolet")), Named(TEXT("Feywild"), TEXT("SM_FeyCapAmber")), Named(TEXT("Feywild"), TEXT("SM_FeyFoxglove"))}; M.Scatter(Cap, 44, 240.f, 1300.f, 45.f, 120.f, .3f, 1.1f, false, [](float X, float Y) { return true; });
        const FString Grass[] = {Named(TEXT("Feywild"), TEXT("SM_FeyGrass0")), Named(TEXT("Feywild"), TEXT("SM_FeyGrass1"))}; M.Scatter(Grass, 70, 200.f, 1380.f, 35.f, 70.f, 0.f, .8f, false, [](float X, float Y) { return true; });
        M.Pool(XWater, {620, -520, -20}, 300, 210, 90, 0.f, FColor(255, 255, 255, 220), 400.f);
        M.Lamp({-420, -420, 260}, {.45f, .6f, 1.f}, 110.f, 900.f, .5f); M.Lamp({360, -300, 260}, {.8f, .45f, 1.f}, 110.f, 900.f, .7f); M.Lamp({0, -420, 620}, {1.f, .8f, .5f}, 70.f, 1300.f, .4f);
    }

    void MakeHell(FMendMaker& M)
    {
        FMendWorld& W = M.W; W.R = 1650.f;
        // a cone with its crater, breached to the front: the lava's way down
        auto Way = [](float Y) { return 60.f * FMath::Sin(Y / 210.f); };
        W.H = [Way](float X, float Y) { const float D = FMath::Sqrt(X * X + (Y - 150.f) * (Y - 150.f)), Cone = 820.f * FMath::Exp(-FMath::Pow(D / 640.f, 1.35f)); float Z = FMath::Min(Cone, 560.f + 60.f * (Noise(X / 90.f, Y / 90.f) - .5f)); Z -= 200.f * E3(1.15f - D / 260.f); Z += 90.f * FMath::Abs(Noise(X / 150.f + 3.f, Y / 150.f) - .5f) * Sp(D, 200.f, 420.f);
            const float G = Y < 40.f ? FMath::Exp(-FMath::Square((X - Way(Y)) / (95.f + .05f * -Y))) : 0.f; Z -= G * 62.f; if (Y < 40.f && D < 330.f) Z = FMath::Lerp(Z, 395.f, G); return Z; };
        W.Skin = [Way](float X, float Y, float Nz, float Z) { if (Z < -190.f) return Tn(.4f, .38f, .4f, 1.f); return Nz < .7f ? Tn(.38f, .36f, .38f, 1.f) : Tn(.5f, .42f, .4f); }; M.Ground(PHellG, 1050.f);
        for (int32 C = 0; C < 9; ++C)   // clusters of basalt columns
        {
            const float A = .2f + C * .7f, Rr = M.R.FRandRange(860.f, 1180.f); const FVector2D O(Rr * FMath::Cos(A), Rr * FMath::Sin(A)); if (FMath::Abs(O.X) < 260.f && O.Y < 0.f) continue; const float Tall = M.R.FRandRange(260.f, 620.f) * (O.Y > 0.f ? 1.2f : .6f);
            for (int32 Hf = 0; Hf < 2; ++Hf) { M.New(.52f + .045f * C + .02f * Hf); FMapSurf& S = M.In(PHellG); for (int32 K = 0; K < 9; ++K) { const FVector2D P = O + FVector2D((K % 3 - 1) * 74.f + (K / 3 % 2) * 37.f + (Hf ? 111.f : -111.f), (K / 3 - 1) * 64.f); const float H = Tall * (1.f - .22f * (FMath::Abs(K % 3 - 1) + FMath::Abs(K / 3 - 1)) + .24f * M.R.FRand()) * (Hf ? .74f : 1.f); Drum(S, FVector(P.X, P.Y, W.H(float(P.X), float(P.Y)) - 30.f), 42, 40, H, 6, Tn(.36f, .39f, .46f, 1.f)); } }
        }
        const FColor Lv(0, 65, 0, 255); M.Pool(XLava, {0, 150, 416}, 235, 235, 120, 0.f, Lv, 420.f, .1f);
        // the stream: let run from the breach to the island's edge and over it
        for (int32 G = 0; G < 4; ++G) { const float Y0 = 40.f - 330.f * G, Y1 = Y0 - 342.f; FMendLife& L = M.Life(3, FVector(Way(Y0), Y0, W.H(Way(Y0), Y0) + 20.f), .25f + .22f * G, .3f); L.bShadow = false; FMapSurf& S = M.LifeSurf(L, XLava); constexpr int32 Nv = 12, Nu = 6; for (int32 J = 0; J <= Nv; ++J) for (int32 I = 0; I <= Nu; ++I) { const float Y = FMath::Lerp(Y0, Y1, float(J) / Nv), X = Way(Y) + (float(I) / Nu - .5f) * 2.f * (70.f + .05f * -Y); const float Z = W.H(Way(Y), Y) + 22.f; S.Vert(FVector(X, Y, Z) - L.At, FVector::UpVector, FVector2D(X / 420.f, Y / 420.f), Lv); } for (int32 J = 0; J < Nv; ++J) for (int32 I = 0; I < Nu; ++I) { const int32 A = J * (Nu + 1) + I; S.TriFacing(A, A + 1, A + Nu + 2, FVector::UpVector); S.TriFacing(A, A + Nu + 2, A + Nu + 1, FVector::UpVector); } M.Lamp({Way(Y0 - 160.f), Y0 - 160.f, W.H(Way(Y0 - 160.f), Y0 - 160.f) + 130.f}, {1.f, .3f, .06f}, 420.f, 1000.f, .3f + .22f * G, true); }
        M.Lamp({0, 120, 700}, {1.f, .34f, .08f}, 700.f, 2300.f, .1f, true);
        for (int32 K = 0; K < 3; ++K) { const float A = 2.5f + K * 1.9f, X = 760.f * FMath::Cos(A), Y = 760.f * FMath::Sin(A); M.Pool(XLava, {X, Y, W.H(X, Y) + 26.f}, 120, 90, 60, .3f + .1f * K, Lv, 420.f); }
    }

    void MakeShip(FMendMaker& M)
    {
        FMendWorld& W = M.W; W.R = 2050.f; const float Sd = M.Seed; // a bowl of reef that holds its piece of the sea
        W.H = [Sd](float X, float Y) { const float D = FMath::Sqrt(X * X + Y * Y), A = FMath::Atan2(Y, X), Rr = 1560.f + 230.f * Noise(FMath::Cos(A) * 1.5f + Sd, FMath::Sin(A) * 1.5f + Sd); return FMath::Lerp(-300.f, 46.f + 150.f * (Noise(X / 150.f, Y / 150.f) - .4f), E3(Sp(D, Rr - 120.f, Rr + 60.f))) - E3(Sp(D, Rr + 90.f, Rr + 330.f)) * 90.f; };
        W.Skin = [](float X, float Y, float Nz, float Z) { return Z < -340.f ? Tn(.36f, .4f, .42f, 1.f) : Z < 0.f ? Tn(.42f, .5f, .48f) : Tn(.52f, .5f, .46f); }; M.Ground(PShipG, 800.f);
        TArray<FMapSurf> Wood, Sails; TArray<FVector> At; MendShip(.88f, Wood, Sails, At);
        for (int32 K = 0; K < Wood.Num(); ++K) { if (!Wood[K].V.Num()) continue; const int32 Kind = K % 5, G = K / 5; const bool bSpar = K >= 40; M.New(bSpar ? .9f + .035f * (K - 40) : .32f + .1f * (Kind == 4 ? 2.6f : Kind / 2 * 2.f) + .032f * G + .02f * (Kind % 2)); W.Chunks[M.Cur].S.Emplace(XWreck, MoveTemp(Wood[K])); }
        for (int32 K = 0; K < Sails.Num(); ++K) { FMendLife& L = M.Life(1, At[K], .1f + .16f * K, .75f); L.S.Emplace(XSail, MoveTemp(Sails[K])); }
        M.Pool(XWater, {0, 0, 0}, 1640, 1640, 210, -.7f, FColor(255, 255, 255, 255), 400.f, .1f);
        { M.New(.86f); FMapSurf& S = M.In(PCityB); const float X = (Ship::SternX - 75.f) * .88f - 12.f; for (int32 K = 0; K < 5; ++K) { const float Y = (K - 2) * 88.f; MQuad(S, {X, Y - 30, 190}, {X, Y + 30, 190}, {X, Y + 30, 280}, {X, Y - 30, 280}, -FVector::ForwardVector, FColor(255, 170, 70, 0), 0.f, .2f + .1f * K); Bx(S, {X + 3, Y, 184}, {5, 38, 6}, Tn(.3f, .2f, .12f, 1.f)); Bx(S, {X + 3, Y, 286}, {5, 38, 6}, Tn(.3f, .2f, .12f, 1.f)); } }
        M.Lamp({-1330, 0, 560}, {1.f, .66f, .32f}, 380.f, 1100.f, .5f, true); M.Lamp({250, -80, 420}, {1.f, .66f, .32f}, 200.f, 800.f, .6f, true);
    }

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

    void MakeSand(FMendMaker& M)
    {
        FMendWorld& W = M.W; W.R = 1700.f; auto Pool = [](float X, float Y) { return FMath::Sqrt(FMath::Square((X - 60.f) / 430.f) + FMath::Square((Y + 380.f) / 250.f)); };
        W.H = [Pool](float X, float Y) { auto Dune = [](float S, float L) { const float U = FMath::Frac(S / L); return U < .72f ? E3(U / .72f) : 1.f - Sp(U, .72f, 1.f); }; const float Wv = X + .35f * Y + 130.f * FMath::Sin(Y / 330.f); return 125.f * Dune(Wv + 6200.f, 900.f) * (.6f + .8f * Noise(X / 700.f, Y / 700.f)) * FMath::Lerp(.25f, 1.f, E3(Sp(Pool(X, Y), .9f, 2.2f))) - 60.f * E3(1.3f - Pool(X, Y)); };
        W.Skin = [Pool](float X, float Y, float Nz, float Z) { if (Z < -190.f) return Tn(.44f, .38f, .36f, 1.f); const float G = E3(1.75f - Pool(X, Y)); return Tn(FMath::Lerp(.98f, .4f, G * .8f), FMath::Lerp(.68f, .5f, G * .8f), FMath::Lerp(.42f, .22f, G * .8f)); }; M.Ground(PSandG, 1050.f);
        // the arch of red rock, stone by stone; its two feet in tapering beds
        const FColor Ra = Tn(.5f, .42f, .4f), Rb = Tn(.57f, .5f, .48f); constexpr int32 Na = 15; const float Fy = 420.f;
        for (int32 K = 0; K < Na; ++K) { const float A0 = PI * K / Na, A1 = PI * (K + 1) / Na, Am = (A0 + A1) * .5f; const float U = FMath::Abs(K - (Na - 1) * .5f) / (Na * .5f); M.New(.94f - .4f * U); FMapSurf& S = M.In(PSandB); auto P = [&](float A, float O, float Y) { const float N0 = 70.f * (Noise(A * 3.f + O * 4.f, Y / 200.f + 2.f) - .5f), Rr = (O > 0.f ? 690.f : 470.f) + N0; return FVector(-60.f - Rr * 1.12f * FMath::Cos(A), Fy + Y * (O > 0.f ? 1.1f : .9f), 40.f + Rr * 1.12f * FMath::Sin(A)); }; const FColor C = K % 2 ? Ra : Rb; constexpr float D = 150.f; constexpr int32 Sb = 3;
            for (int32 I = 0; I < Sb; ++I) { const float B0 = FMath::Lerp(A0, A1, float(I) / Sb), B1 = FMath::Lerp(A0, A1, float(I + 1) / Sb), Bm = (B0 + B1) * .5f; const FVector Ra_(-FMath::Cos(Bm), 0, FMath::Sin(Bm)); MQuad(S, P(B0, 1, -D), P(B1, 1, -D), P(B1, 1, D), P(B0, 1, D), Ra_, C); MQuad(S, P(B0, 0, -D), P(B1, 0, -D), P(B1, 0, D), P(B0, 0, D), -Ra_, C); for (const float Sd : {-1.f, 1.f}) MQuad(S, P(B0, 0, Sd * D), P(B1, 0, Sd * D), P(B1, 1, Sd * D), P(B0, 1, Sd * D), FVector(0, Sd, 0), C); }
            const FVector T(FMath::Sin(Am), 0, FMath::Cos(Am)); MQuad(S, P(A0, 0, -D), P(A0, 1, -D), P(A0, 1, D), P(A0, 0, D), -T, C, 1.f); MQuad(S, P(A1, 0, -D), P(A1, 1, -D), P(A1, 1, D), P(A1, 0, D), T, C, 1.f); }
        for (const float Sd : {-1.f, 1.f}) for (int32 K = 0; K < 3; ++K) { M.New(.4f + .05f * K); Drum(M.In(PSandB), {-60.f + Sd * 660.f, Fy, -40.f + 70.f * K}, 310.f - 52.f * K, 280.f - 52.f * K, 72, 14, K % 2 ? Ra : Rb); }
        for (int32 K = 0; K < 4; ++K) { M.New(.5f + .1f * K); Drum(M.In(PSandB), {980, 500, -30.f + 150.f * K}, 260.f - 34.f * K, 236.f - 34.f * K, 152, 13, K % 2 ? Rb : Ra); }
        M.Pool(XWater, {60, -380, -4}, 430, 250, 80, 0.f, FColor(255, 255, 255, 235), 400.f);
        for (int32 K = 0; K < 9; ++K) { const float A = .3f + K * .74f, X = 60.f + 590.f * FMath::Cos(A), Y = -380.f + 370.f * FMath::Sin(A); if (Y < -480.f && FMath::Abs(X - 60.f) < 520.f) continue; FMendLife& L = M.Life(0, M.On(X, Y, -10.f), .15f + .07f * K, 1.f); FMapSurf T, Lf; MendPalm(T, Lf, 500 + K, 430.f + 240.f * M.R.FRand(), FMath::RadiansToDegrees(A) + 180.f, 6.f + 12.f * M.R.FRand()); L.S.Emplace(XPaint, MoveTemp(T)); L.S.Emplace(XPaint, MoveTemp(Lf)); }
        const FString Low[] = {Named(TEXT("ChultNature"), TEXT("SM_ChultFern1")), Named(TEXT("Feywild"), TEXT("SM_FeyGrass0"))}; M.Scatter(Low, 34, 350.f, 900.f, 35.f, 80.f, 0.f, .9f, false, [Pool](float X, float Y) { const float P = Pool(X, Y); return P > 1.02f && P < 1.6f; });
    }

    TSharedPtr<FMendPlan> MakePlan()
    {
        auto Plan = MakeShared<FMendPlan>(); void (*const Make[])(FMendMaker&) = {MakeCity, MakeTemple, MakeChult, MakeFey, MakeHell, MakeShip, MakeCastle, MakeFrost, MakeSand};
        for (int32 I = 0; I < ADesertMend::Worlds; ++I)
        {
            FMendWorld& W = Plan->W[I]; FMendMaker M(W, I); Make[I](M); FRandomStream R(4400 + I);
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
    constexpr float HomeEnd = 4.f;
}
using namespace DesertMendData;

// ---------------------------------------------------------------------------- making it, a little at a time
ADesertMend::ADesertMend() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
float ADesertMend::CutAt(int32 I) { return MdCut[FMath::Clamp(I, 0, Worlds)]; }
FVector ADesertMend::GetCentre() const { return GetActorLocation() + MdHere; }
void ADesertMend::Cuts(TArray<float>& Out) { Out.Add(Start); for (int32 I = 0; I < Worlds; ++I) { Out.Add(MdCut[I]); Out.Add(MdCut[I] + TurnAt(I)); } Out.Add(Whole); Out.Add(Last); Out.Add(Last + HomeCut); }
void ADesertMend::EndPlay(const EEndPlayReason::Type Reason) { if (Making.IsValid()) Making.Wait(); if (Loading) Loading->ReleaseHandle(); if (TheMend.Get() == this) TheMend = nullptr; Super::EndPlay(Reason); }

ADesertMend* ADesertMend::Ready(AActor* Setting)
{
    UWorld* World = Setting ? Setting->GetWorld() : nullptr; if (!World) return nullptr; if (ADesertMend* M = TheMend.Get()) if (M->GetWorld() == World) return M;
    FActorSpawnParameters P; P.Owner = Setting; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; auto* M = World->SpawnActor<ADesertMend>(DesertOrigin(), FRotator::ZeroRotator, P); if (!M) return nullptr; TheMend = M; M->Began = FPlatformTime::Seconds();
    M->Making = Async(EAsyncExecution::ThreadPool, []() { return MakePlan(); });
    // everything it will need, read from the disk in the background
    TArray<FSoftObjectPath> Need; auto Add = [&](const FString& S) { Need.AddUnique(FSoftObjectPath(S)); };
    for (const FPhoto& Q : Photos) for (const TCHAR* N : {Q.A, Q.B}) { Add(Photo(N, false)); Add(Photo(N, true)); } for (const TCHAR* O : Others) Add(O); for (const TCHAR* O : {MdPiece, MdGlow, MdVeil, MdBark}) Add(O);
    for (const TCHAR* N : {TEXT("SM_ChultIslandTree"), TEXT("SM_ChultFern0"), TEXT("SM_ChultFern1"), TEXT("SM_ChultFern2"), TEXT("SM_ChultFern3"), TEXT("SM_ChultRock0"), TEXT("SM_ChultRock1"), TEXT("SM_ChultRock2"), TEXT("SM_ChultRock3"), TEXT("SM_ChultRock4"), TEXT("SM_ChultRock5")}) Add(Named(TEXT("ChultNature"), N));
    for (const TCHAR* N : {TEXT("SM_FeyOakDense0"), TEXT("SM_FeyOakDense1"), TEXT("SM_FeyGiantToadstool"), TEXT("SM_FeyGiantBell"), TEXT("SM_FeyCapBlue"), TEXT("SM_FeyCapViolet"), TEXT("SM_FeyCapAmber"), TEXT("SM_FeyFoxglove"), TEXT("SM_FeyGrass0"), TEXT("SM_FeyGrass1")}) Add(Named(TEXT("Feywild"), N)); Add(Named(TEXT("ChultTemple"), TEXT("SM_TempleSerpentHead")));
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
        auto Sound = [this](const TCHAR* N) { auto* S = LoadObject<USoundBase>(nullptr, *Named(TEXT("Audio/SFX"), N)); Missing += !S; return S; }; for (const TCHAR* N : {TEXT("SFX_TempleSlabFall_00"), TEXT("SFX_TempleSlabFall_01"), TEXT("SFX_TempleSlabCrack_00")}) Lock.Add(Sound(N)); Join = Sound(TEXT("SFX_SealSurge_01")); Chime = Sound(TEXT("SFX_FeyFairyBell_00"));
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
    FWorldNow& N = Now[I]; if (!N.Root || !Plan) return; const FMendWorld& W = Plan->W[I]; const float M = MendAt(I); const float Near = All < First ? .3f : 1.f; const bool bWhole = T > M + 2.6f; if (bWhole && N.bSettled) return; N.bSettled = bWhole;
    for (int32 K = 0; K < N.Chunks.Num(); ++K)
    {
        const FMendChunk& C = W.Chunks[K]; const float At = .55f + C.Due * (M - .55f), U = (T - At + C.Dur) / C.Dur; float Rem = 0.f, Jolt = 0.f;
        if (U < 0.f) Rem = 1.f + FMath::Min(.22f, -U * .05f) + .02f * FMath::Sin(All * .6f + K); else if (U < 1.f) Rem = FMath::Lerp(1.f + .02f * FMath::Sin(All * .6f + K) * (1.f - U), 0.f, U * U); else if (!bWhole) { const float S = T - At; Jolt = S < .6f ? FMath::Exp(-S * 9.f) * FMath::Sin(S * 46.f) * 7.f : 0.f; }
        Rem *= Near; const FQuat Q = (C.Turn * Rem).Quaternion(); const FVector Off = FRotator(0, C.Swirl * Rem, 0).RotateVector(C.Away) * Rem + C.Away.GetSafeNormal() * Jolt; N.Chunks[K]->SetRelativeLocationAndRotation(C.C + Off - Q.RotateVector(C.C), Q);
    }
    for (int32 K = 0; K < N.Lives.Num(); ++K)
    {
        const FMendLife& L = W.Lives[K]; const float U = FMath::Clamp((T - M - L.Delay) / L.Dur, 0.f, 1.f), E = U >= 1.f ? 1.f : L.Kind == 0 ? 1.f + 2.4f * FMath::Pow(U - 1.f, 3.f) + 1.4f * FMath::Square(U - 1.f) : E3(U); USceneComponent* C = N.Lives[K];
        if (L.Kind == 0) C->SetRelativeScale3D(FVector(FMath::Max(.001f, E))); else if (L.Kind == 1) C->SetRelativeScale3D(U <= 0.f ? FVector(.001f) : FVector(1.f, 1.f, FMath::Max(.002f, E))); else if (L.Kind == 3) C->SetRelativeScale3D(U <= 0.f ? FVector(.001f) : FVector(1.f, FMath::Max(.01f, E), FMath::Max(.01f, E))); else { C->SetRelativeScale3D(U <= 0.f ? FVector(.001f) : FVector(FMath::Lerp(.8f, 1.f, E), FMath::Lerp(.8f, 1.f, E), 1.f)); C->SetRelativeLocation(L.At - FVector(0, 0, L.Rise * (1.f - E))); }
    }
    const float Glow = T < M ? .9f + .25f * FMath::Sin(All * 2.3f + I) + 1.1f * E3(Sp(T, M - 1.6f, M)) : 3.4f * FMath::Exp(-(T - M) * 2.2f), Lit = Sp(T, M + .1f, M + 1.5f); for (UMaterialInstanceDynamic* Mt : N.Mats) if (Mt) { Mt->SetScalarParameterValue(TEXT("Glow"), bWhole ? 0.f : Glow); Mt->SetScalarParameterValue(TEXT("Lit"), Lit); }
    for (int32 K = 0; K < N.Lamps.Num(); ++K) { const FMendLamp& Q = W.Lamps[K]; const float On = E3((T - M - Q.Delay) / .35f); N.Lamps[K]->SetIntensity(Q.I * On * (Q.bFlicker ? .84f + .16f * FMath::Sin(All * 13.f + K * 2.f) * FMath::Sin(All * 7.3f + K) : 1.f)); }
    if (N.Veil) { const float Z = 1.f - E3(Sp(T, M - .2f, M + .7f)); N.Veil->SetRelativeScale3D(Z <= .004f ? FVector(.001f) : FVector(1.f, 1.f, Z)); }
}

void ADesertMend::Sprite(const FVector& P, float R, const FLinearColor& C, float A, const FVector& X, const FVector& Y)
{
    if (Sprites >= MdSprites || A <= .003f) return; const int32 I = Sprites++ * 4; Lv[I] = P - X * R - Y * R; Lv[I + 1] = P + X * R - Y * R; Lv[I + 2] = P + X * R + Y * R; Lv[I + 3] = P - X * R + Y * R; const FColor K = FLinearColor(C.R, C.G, C.B, FMath::Min(A, 1.f)).QuantizeRound(); for (int32 J = 0; J < 4; ++J) Lc[I + J] = K;
}

void ADesertMend::Stage(float T, float Before, const FVector& Eye)
{
    if (!bQueued || Next < Queue.Num()) { if (T < Start - .2f) return; Finish(); } if (!Plan || Now.Num() < Worlds || !Light) return;
    const bool bOn = T >= Start; if (Light->IsVisible() != bOn) Light->SetVisibility(bOn); if (!bOn) return; Sounds(Before, T); int32 Act = -1; for (int32 I = 0; I < Worlds; ++I) if (T >= MdCut[I] && T < MdCut[I + 1]) Act = I;
    Mended = 0; Gone = 0; Locked = 0; for (int32 I = 0; I < Worlds; ++I)
    {
        const float L = T - MdCut[I]; const float Leave = Whole + 1.9f + .62f * I, U = (T - Leave) / 1.15f; const bool bHere = U < 1.f && (Act < 0 || L >= 0.f); Mended += L >= MendAt(I); Gone += U >= 1.f; Show(I, bHere);
        for (const FMendChunk& C : Plan->W[I].Chunks) Locked += L >= .55f + C.Due * (MendAt(I) - .55f); if (!bHere) continue; Pose(I, L, T);
        // home: each goes the way it came, faster and faster, until it is one more star
        const FVector Out = (FVector(MdAt[I].X, MdAt[I].Y * 1.4, 0.).GetSafeNormal() + FVector(0, 0, .3 + .16 * (I % 3))).GetSafeNormal(); const float K = FMath::Clamp(U, 0.f, 1.f); Now[I].Root->SetRelativeTransform(FTransform(FRotator(0, 70.f * K * K, 0), MdHere + MdAt[I] + Out * (13000.f * K * K * K) + FVector(0, 0, 40.f * FMath::Sin(T * .5f + I * 1.7f)), FVector(FMath::Max(.004f, 1.f - K * K * K))));
    }
    // the key light, each world's own
    if (Sun && T >= Last) { const float K = E3(Sp(T, Last, Last + 3.f)); Sun->SetWorldRotation(FRotator(-14.f, 176.f, 0.f)); Sun->SetIntensity(2.f + 8.f * K); Sun->SetLightColor(FLinearColor(1.f, .74f, .46f)); }   // (the light of home, on his face)
    else if (Sun) { FMendKey Q = Act >= 0 ? MdKey[Act] : FMendKey{-32.f, 34.f, 7.f, FLinearColor(1.f, .84f, .66f)}; Sun->SetWorldRotation(FRotator(Q.Pitch, Q.Yaw, 0)); Sun->SetIntensity(Q.I); Sun->SetLightColor(Q.C); }

    Sprites = 0; const FVector E = Eye - GetCentre(); auto Facing = [&](const FVector& P, FVector& X, FVector& Y) { const FVector D = (P - E).GetSafeNormal(); X = FVector::CrossProduct(FVector::UpVector, D).GetSafeNormal(); Y = FVector::CrossProduct(D, X); }; auto Dot = [&](const FVector& P, float R, const FLinearColor& C, float A) { FVector X, Y; Facing(P, X, Y); Sprite(P, R, C, A, X, Y); };
    const FLinearColor Gold(1.f, .74f, .4f), Violet(.7f, .42f, 1.f);
    if (Act >= 0)
    {
        const FMendWorld& W = Plan->W[Act]; const float L = T - MdCut[Act], M = MendAt(Act); const FVector O = MdAt[Act]; const FLinearColor Tint = MdTint[Act];
        for (const FMendChunk& C : W.Chunks) { const float S = L - (.55f + C.Due * (M - .55f)); if (S >= 0.f && S < .45f) { const float K = S / .45f; Dot(O + C.C, FMath::Min(C.Size, 520.f) * (.7f + 1.1f * K), FMath::Lerp(Gold, Violet, K), .5f * FMath::Square(1.f - K)); } }
        if (L > M && L < M + 1.3f)   // the last break shuts: a ring of light runs out over the ground
        {
            const float K = (L - M) / 1.3f, Rr = W.R * (.1f + 1.35f * E3(K * .5f + .5f * K)); for (int32 J = 0; J < 72; ++J) { const float A = UE_TWO_PI * J / 72; const FVector P(Rr * FMath::Cos(A), Rr * FMath::Sin(A), FMath::Max(0.f, Rr < W.R ? W.H(Rr * FMath::Cos(A), Rr * FMath::Sin(A)) : 0.f) + 30.f); Dot(O + P, 130.f + 60.f * K, FMath::Lerp(Gold, Tint, K), .7f * (1.f - K) * (1.f - K)); } Dot(O + FVector(0, 0, 250), W.R * (1.f + .8f * K), Tint, .35f * FMath::Square(FMath::Square(1.f - K)));
        }
        for (int32 J = 0; J < 300; ++J)   // the dust of it, drawn in; then let go, upward
        {
            const float Pd = 1.1f + 1.3f * Rn(float(J), 1.f), Ph = Rn(float(J), 2.f), U = FMath::Frac(L / Pd + Ph); const FMendChunk& C = W.Chunks[(J * 7) % W.Chunks.Num()]; const float A = UE_TWO_PI * Rn(float(J), 3.f), B = 2.f * Rn(float(J), 4.f) - 1.f; const FVector D(FMath::Cos(A), FMath::Sin(A), B * .7f);
            const float In = 1.f - E3(Sp(L, M - .3f, M + .1f)), Up = E3(Sp(L, M, M + .5f)); if (In > 0.f) { const float K = 1.f - U * U; Dot(O + C.C + FRotator(0, 90.f * K, 0).RotateVector(D) * (1500.f * K), 5.f + 8.f * Rn(float(J), 5.f), J % 3 ? Gold : Violet, In * FMath::Sin(PI * U)); }
            if (Up > 0.f) { const float Rr = W.R * .9f * FMath::Sqrt(Rn(float(J), 6.f)); const FVector G(Rr * FMath::Cos(A), Rr * FMath::Sin(A), 0); const bool bSnow = Act == MFrost; const float Zz = bSnow ? 900.f * (1.f - U) : 40.f + 620.f * U; Dot(O + G + FVector(40.f * FMath::Sin(U * 5.f + J), 40.f * FMath::Cos(U * 4.f + J), Zz + W.H(float(G.X), float(G.Y))), bSnow ? 5.f : 4.f + 7.f * Rn(float(J), 5.f), Tint, Up * .85f * FMath::Sin(PI * U)); }
        }
    }
    if (T >= Whole) for (int32 I = 0; I < Worlds; ++I)
    {
        const float U = (T - (Whole + 1.9f + .62f * I)) / 1.15f; const FVector Out = (FVector(MdAt[I].X, MdAt[I].Y * 1.4, 0.).GetSafeNormal() + FVector(0, 0, .3 + .16 * (I % 3))).GetSafeNormal(); const FLinearColor C = MdTint[I];
        if (U > -.45f && U < .5f) Dot(MdAt[I], 2300.f, C, .28f * FMath::Sin(PI * (U + .45f) / .95f)); if (U > .15f && U < 1.35f) { const float V1 = FMath::Min(U, 1.f), V0 = FMath::Max(0.f, U - .3f); const FVector A = MdAt[I] + Out * (13000.f * V0 * V0 * V0), B = MdAt[I] + Out * (13000.f * V1 * V1 * V1), P = (A + B) * .5; const float Half = float(FVector::Dist(A, B)) * .5f + 60.f, F = 1.f - Sp(U, 1.f, 1.35f); const FVector Side = FVector::CrossProduct(Out, (P - E).GetSafeNormal()).GetSafeNormal(); Sprite(P, 1.f, C, .55f * F, Out * Half, Side * 260.f); Sprite(P, 1.f, FLinearColor::White, .7f * F, Out * Half * .9f, Side * 80.f); }
        if (U > .85f && U < 2.2f) Dot(MdAt[I] + Out * 13000.f, 950.f * FMath::Sin(PI * Sp(U, .85f, 2.2f)), FLinearColor::White, .9f * (1.f - Sp(U, 1.f, 2.2f)));
    }
    if (T > Whole + 5.5f) { const float K = E3(Sp(T, Whole + 5.5f, Last + HomeEnd)); const FVector P(26000.f - 9000.f * K, -600.f, -900.f + 700.f * K); Dot(P, 900.f + 12500.f * K * K, FLinearColor(1.f, .78f, .5f), .3f + .7f * K); Dot(P, 500.f + 3600.f * K, FLinearColor(1.f, .95f, .86f), .4f + .6f * K); }   // morning over the harbour
    for (int32 K = Sprites * 4; K < Lv.Num(); ++K) { Lv[K] = FVector::ZeroVector; Lc[K] = FColor(0, 0, 0, 0); } Light->UpdateMeshSection(0, Lv, Ln, Lu, Lc, TArray<FProcMeshTangent>());
}

void ADesertMend::Sounds(float A, float B)
{
    for (int32 I = 0; I < Worlds; ++I)
    {
        const float M = MendAt(I), C = MdCut[I]; if (B < C || A > C + LenOf(I)) continue; int32 Hits = 0; for (const FMendChunk& K : Plan->W[I].Chunks) { const float At = C + .55f + K.Due * (M - .55f); Hits += A < At && At <= B; }
        if (Hits && B - SoundAt > .13f && Lock.Num()) { SoundAt = B; const int32 K = FMath::RoundToInt(B * 37.f); if (USoundBase* S = Lock[K % Lock.Num()]) UGameplayStatics::PlaySound2D(this, S, .2f + .03f * FMath::Min(Hits, 4), 1.05f + .5f * Rn(B, 2.f)); }
        if (A < C + M && C + M <= B) { if (Join) UGameplayStatics::PlaySound2D(this, Join, .5f, 1.12f); if (Chime) UGameplayStatics::PlaySound2D(this, Chime, .3f, .7f); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_MEND_WHOLE world=%d t=%.2f pieces=%d lives=%d"), I, B, Plan->W[I].Chunks.Num(), Plan->W[I].Lives.Num()); }
    }
    for (int32 I = 0; I < Worlds; ++I) { const float At = Whole + 1.9f + .62f * I + .35f; if (A < At && At <= B && Join) UGameplayStatics::PlaySound2D(this, Join, .26f, 1.5f + .05f * I); }
}

// ---------------------------------------------------------------------------- the lens, and him
namespace DesertMendData
{
    void MdView(int32 I, float L, FVector& At, FVector& To, float& Focal)   // (from the centre he drifts at)
    {
        const bool bNear = L >= TurnAt(I); const FMendShot& S = bNear ? MdNear[I] : MdWide[I]; const float U = bNear ? Sp(L, TurnAt(I), LenOf(I)) : Sp(L, 0.f, TurnAt(I)), K = bNear ? U * (2.f - U) * .5f + U * .5f : U;
        const float Az = FMath::DegreesToRadians(FMath::Lerp(S.Az0, S.Az1, K)), El = FMath::DegreesToRadians(FMath::Lerp(S.El0, S.El1, K)); To = MdAt[I] + FMath::Lerp(S.To0, S.To1, double(K)); At = To + FVector(FMath::Cos(Az) * FMath::Cos(El), FMath::Sin(Az) * FMath::Cos(El), FMath::Sin(El)) * double(FMath::Lerp(S.D0, S.D1, K)); Focal = S.Focal;
    }
}

bool ADesertMend::Lens(float T, const FVector& Him, FVector& At, FVector& To, float& Focal, float& Stop, float& Roll, float& Focus) const
{
    if (T < Start) return false; const FVector C = GetCentre(); Roll = 0.f;
    if (T < First) { const float U = E3(Sp(T, Start - .6f, First + .4f)); At = C + FMath::Lerp(FVector(-240, -110, 60), FVector(-1250, -260, 520), double(U)); To = C + FMath::Lerp(FVector(9000, 0, -1500), FVector(9000, 200, -1150), double(U)); Focal = 21.f; Stop = 16.f; Roll = 3.f * (1.f - U); Focus = 1400.f; return true; }
    if (T < Whole)
    {
        int32 I = 0; while (I + 1 < Worlds && T >= MdCut[I + 1]) ++I; const float L = T - MdCut[I], M = MendAt(I); MdView(I, L, At, To, Focal); At += C; To += C; Stop = 5.6f; Focus = float(FVector::Dist(At, To)); Roll = (I % 2 ? 1.f : -1.f) * FMath::Lerp(2.4f, 0.f, E3(Sp(L, 0.f, TurnAt(I))));
        const float Sh = L < M ? 2.f + 7.f * FMath::Square(Sp(L, M - 1.4f, M)) : 13.f * FMath::Exp(-(L - M) * 4.f); At += FVector(FMath::Sin(T * 61.f), FMath::Sin(T * 53.f + 1.f), FMath::Sin(T * 71.f + 2.f)) * Sh; return true;
    }
    if (T < Last) { const float U = Sp(T, Whole, Last); At = C + FMath::Lerp(FVector(-1050, -300, 560), FVector(-560, -170, 330), double(E3(U))); To = C + FVector(9000, 200, FMath::Lerp(-1300.f, 300.f, E3(U))); Focal = 21.f; Stop = 16.f; Focus = 1400.f; return true; }
    if (T >= Last + HomeCut) { const float U = Sp(T, Last + HomeCut, Last + 5.4f); At = Him + FVector(FMath::Lerp(-330.f, -250.f, U), 70.f, FMath::Lerp(46.f, 30.f, U)); To = Him + FVector(9000.f, -330.f, FMath::Lerp(250.f, 60.f, U)); Focal = 26.f; Stop = 9.f; Roll = 2.f; Focus = float(FVector::Dist(At, Him)); return true; }
    { const float U = Sp(T, Last, Last + 5.f); At = Him + FVector(FMath::Lerp(230.f, 175.f, E3(U)), -95.f, FMath::Lerp(20.f, 34.f, U)); To = Him + FVector(0, 0, 4); Focal = 32.f; Stop = 2.8f; Roll = -3.f; Focus = float(FVector::Dist(At, Him)); return true; }
}

void ADesertMend::Him(float T, FVector& At, FRotator& Turn) const
{
    const FVector C = GetCentre(), Sway(26.f * FMath::Sin(T * .8f), 34.f * FMath::Sin(T * .55f), 22.f * FMath::Sin(T * 1.1f));
    if (T >= First && T < Whole)
    {
        // small in the picture, his back to it, watching; drifting a little across it
        int32 I = 0; while (I + 1 < Worlds && T >= MdCut[I + 1]) ++I; const float L = T - MdCut[I]; const bool bNear = L >= TurnAt(I); FVector E, To; float F; MdView(I, bNear ? FMath::Lerp(TurnAt(I), LenOf(I), .5f) : TurnAt(I) * .5f, E, To, F); const FVector D = (To - E).GetSafeNormal(), X = FVector::CrossProduct(FVector::UpVector, D).GetSafeNormal(), Y = FVector::CrossProduct(D, X); const float S = I % 2 ? 1.f : -1.f, Far = bNear ? 760.f : 560.f;
        At = C + E + D * Far + X * (S * (bNear ? .4f : .33f) * Far * (1.f - .06f * L)) - Y * (Far * (bNear ? .12f : .13f)) + Sway * .4f; Turn = FRotator(-34.f + 9.f * FMath::Sin(T * .9f), D.Rotation().Yaw + S * -14.f, 13.f * FMath::Sin(T * .6f)); return;
    }
    At = C + Sway; const float Up = E3(Sp(T, Whole - .1f, Last)); Turn = FRotator(FMath::Lerp(-76.f, -30.f, T < First ? E3(Sp(T, Start, First)) : 1.f) + 14.f * Up + 6.f * FMath::Sin(T * .9f), 0.f, 12.f * FMath::Sin(T * .6f));
}
