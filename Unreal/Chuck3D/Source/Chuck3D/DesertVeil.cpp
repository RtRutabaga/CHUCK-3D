// The oil slick round every piece of another world in the desert (Claude, 2026-12-23; the user: "wherever there is otherworld in
// desert add our oilslick effect at it's boundaries"). The city's upright veil (CityDay.cpp OilVeil, itself the pantry's) along
// lines gathered while the desert's east is built: the rims of the tears into the Astral, the ragged borders of the jungle, the
// Feywild and the castle's woodland where they lie on the sand (traced from their fields), and the edges of the city's road slabs,
// the sod islands, Hell's basalt, the ship's deck and the castle's island. No collision; it never stands in his way.
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "DesertEastData.h"
#include "FeyMesh.h"
#include "ProceduralMeshComponent.h"

void ADesertSetting::VeilLine(int32 Region, const TArray<FVector>& P, float Height, bool bClosed)
{
    if (P.Num() < 2) return;
    FVeilLine L; L.P = P; L.H = Height; L.bClosed = bClosed; L.Region = Region; VeilLines.Add(MoveTemp(L));
}

// Where a field crosses Level (marching squares, its segments chained into lines, lightly smoothed), Keep choosing the parts wanted.
void ADesertSetting::VeilField(int32 Region, TFunctionRef<float(float, float)> Field, float Level, float X0, float X1, float Y0, float Y1, float Height,
    TFunctionRef<float(float, float)> Ground, TFunctionRef<bool(float, float)> Keep)
{
    constexpr float G = 75.f; const int32 Nx = FMath::CeilToInt((X1 - X0) / G), Ny = FMath::CeilToInt((Y1 - Y0) / G);
    TArray<float> F; F.SetNum((Nx + 1) * (Ny + 1));
    for (int32 J = 0; J <= Ny; ++J) for (int32 I = 0; I <= Nx; ++I) F[J * (Nx + 1) + I] = Field(X0 + I * G, Y0 + J * G);
    auto At = [&](int32 I, int32 J) { return F[J * (Nx + 1) + I]; };
    // a crossing is known by the grid edge it lies on: bit 0 which way the edge runs
    TMap<int32, FVector2D> Point; TMap<int32, TArray<int32, TInlineAllocator<2>>> Next;
    auto Cross = [&](int32 I, int32 J, bool bUp)
    {
        const int32 Key = (J * (Nx + 1) + I) * 2 + bUp;
        if (!Point.Contains(Key)) { const float A = At(I, J), B = bUp ? At(I, J + 1) : At(I + 1, J), T = FMath::Clamp((Level - A) / (B - A), 0.f, 1.f); Point.Add(Key, FVector2D(X0 + (I + (bUp ? 0.f : T)) * G, Y0 + (J + (bUp ? T : 0.f)) * G)); }
        return Key;
    };
    for (int32 J = 0; J < Ny; ++J) for (int32 I = 0; I < Nx; ++I)
    {
        const bool A = At(I, J) > Level, B = At(I + 1, J) > Level, C = At(I + 1, J + 1) > Level, D = At(I, J + 1) > Level;
        TArray<int32, TInlineAllocator<4>> K;
        if (A != B) K.Add(Cross(I, J, false));
        if (B != C) K.Add(Cross(I + 1, J, true));
        if (C != D) K.Add(Cross(I, J + 1, false));
        if (D != A) K.Add(Cross(I, J, true));
        for (int32 N = 0; N + 1 < K.Num(); N += 2)
        {
            const FVector2D M = (Point[K[N]] + Point[K[N + 1]]) * .5f; if (!Keep(M.X, M.Y)) continue;
            Next.FindOrAdd(K[N]).Add(K[N + 1]); Next.FindOrAdd(K[N + 1]).Add(K[N]);
        }
    }
    TSet<int32> Seen;
    auto Trace = [&](int32 From)
    {
        TArray<FVector2D> L; int32 At0 = From; bool bClosed = false;
        while (true)
        {
            Seen.Add(At0); L.Add(Point[At0]); int32 To = INDEX_NONE;
            for (const int32 N : Next[At0]) if (!Seen.Contains(N)) { To = N; break; }
            if (To == INDEX_NONE) { bClosed = L.Num() > 3 && Next[At0].Contains(From); break; }
            At0 = To;
        }
        for (int32 Pass = 0; Pass < 3 && L.Num() > 4; ++Pass)
        {
            const TArray<FVector2D> O = L; const int32 N = L.Num();
            for (int32 I = 0; I < N; ++I) if (bClosed || (I && I + 1 < N)) L[I] = (O[(I + N - 1) % N] + O[I] * 2.f + O[(I + 1) % N]) * .25f;
        }
        double Len = 0; for (int32 I = 1; I < L.Num(); ++I) Len += FVector2D::Distance(L[I], L[I - 1]);
        if (Len < 260.) return;   // (specks)
        TArray<FVector> P; for (const FVector2D& Q : L) P.Add(FVector(Q.X, Q.Y, Ground(Q.X, Q.Y) - 6.f));
        VeilLine(Region, P, Height, bClosed);
    };
    TArray<int32> Keys; Next.GetKeys(Keys); Keys.Sort();
    for (const int32 K : Keys) if (Next[K].Num() == 1 && !Seen.Contains(K)) Trace(K);   // the open runs from their ends, then the rings
    for (const int32 K : Keys) if (!Seen.Contains(K)) Trace(K);
}

void ADesertSetting::BuildVeils()
{
    using namespace DesertEastData;
    auto Sand = [](float X, float Y) { return Desert::SandZ(X, Y); };
    auto All = [](float, float) { return true; };
    auto Tear = [](float X, float Y) { return Desert::Tear(X, Y); };
    auto OffTear = [](float X, float Y) { return Desert::Tear(X, Y) < .6f; };
    // ---- the tears into the Astral, along the brink the crust hangs from (BuildTorn's own level)
    VeilField(1, Tear, .6f, 28400.f, 33000.f, E1Y0 - (E1H + 13.f) * Tile, E1Y0 + 13.f * Tile, 270.f, Sand, All);   // (tall: at half this nothing showed over the brink on the sunlit sand)
    VeilField(2, Tear, .6f, E2X0 - Tile, E2X0 + E2W * Tile, E2Y0 - E2H * Tile, E2Y0 + Tile, 260.f, Sand, All);
    VeilField(3, Tear, .6f, E3X0 - Tile, E3X0 + E3W * Tile, E3Y0 - E3H * Tile - 3200.f, E3Y0 + Tile + 3200.f, 130.f, Sand, All);
    // ---- the jungle's and the Feywild's borders on the sand: the line their floors sink under it (BuildEast2, BuildEast3)
    VeilField(2, [](float X, float Y) { const float J = Desert::Jungle(X, Y); return J < .02f ? 0.f : J + .25f * (Desert::Noise(X / 260.f + 2.f, Y / 260.f) - .5f); }, .2f,
        E2X0 - Tile, E2X0 + E2W * Tile, E2Y0 - E2H * Tile, E2Y0 + Tile, 230.f, Sand, OffTear);
    VeilField(3, [](float X, float Y) { const float J = Desert::Fey(X, Y); return J < .02f ? 0.f : J + .25f * (Desert::Noise(X / 260.f + 6.f, Y / 260.f) - .5f); }, .2f,
        E3X0 - Tile, E3X0 + E3W * Tile, E3Y0 - E3H * Tile, E3Y0 + Tile, 140.f, Sand, OffTear);

    FString Per;
    for (int32 Region = 1; Region <= 8; ++Region)
    {
        FMapSurf S; int32 Lines = 0; double Metres = 0;
        for (int32 Li = 0; Li < VeilLines.Num(); ++Li)
        {
            const FVeilLine& V = VeilLines[Li]; if (V.Region != Region) continue;
            const float Seed = Li * 1.37f; TArray<FVector> P = V.P; const bool bClosed = V.bClosed; if (bClosed) P.Add(FVector(V.P[0]));
            TArray<float> Acc = {0.f}; for (int32 I = 1; I < P.Num(); ++I) Acc.Add(Acc.Last() + static_cast<float>(FVector::Dist2D(P[I], P[I - 1])));
            const float Total = Acc.Last(); if (Total < 10.f) continue;
            int32 Hint = 0;
            auto On = [&](float D, FVector& Dir)
            {
                D = bClosed ? FMath::Fmod(D + Total * 4.f, Total) : FMath::Clamp(D, 0.f, Total);
                if (Acc[Hint] > D) Hint = 0;
                while (Hint + 2 < Acc.Num() && Acc[Hint + 1] < D) ++Hint;
                Dir = (P[Hint + 1] - P[Hint]).GetSafeNormal2D();
                return FMath::Lerp(P[Hint], P[Hint + 1], FMath::Clamp((D - Acc[Hint]) / FMath::Max(Acc[Hint + 1] - Acc[Hint], 1.f), 0.f, 1.f));
            };
            // pieces about 6.5 m long, as the film is drawn to; their faded ends overlapped so no seam shows (CityDay.cpp OilVeil)
            const int32 Pieces = FMath::Max(1, FMath::RoundToInt(Total / 650.f)); constexpr int32 Levels = 5;
            const float Len = Total / Pieces, Over = FMath::Min(140.f, Len * .22f), Hh = FMath::Abs(V.H), Sg = V.H < 0.f ? -1.f : 1.f;
            for (int32 K = 0; K < Pieces; ++K)
            {
                float D0 = K * Len - Over, D1 = (K + 1) * Len + Over; if (!bClosed) { D0 = FMath::Max(D0, 0.f); D1 = FMath::Min(D1, Total); }
                const int32 St = FMath::Max(4, FMath::CeilToInt((D1 - D0) / 65.f)), Base = S.V.Num();
                for (int32 I = 0; I <= St; ++I)
                {
                    const float U = float(I) / St; FVector Dir; const FVector Q = On(FMath::Lerp(D0, D1, U), Dir), Side = FVector::CrossProduct(Dir, FVector::UpVector);
                    const float Tall = Hh * (.8f + .2f * FMath::Sin(U * 4.f * PI + Seed + K * 1.3f));
                    for (int32 J = 0; J <= Levels; ++J)
                    {
                        const float H = float(J) / Levels;
                        S.Vert(Q + Side * (H * H * 9.f * FMath::Sin(U * 6.f * PI + Seed * 1.7f + K)) + FVector(0, 0, Sg * (2.f + H * Tall)), Side, FVector2D(U, H), FColor::White);
                    }
                }
                for (int32 I = 0; I < St; ++I) for (int32 J = 0; J < Levels; ++J)
                {
                    const int32 A = Base + I * (Levels + 1) + J, B = A + Levels + 1; S.Quad(A, A + 1, B + 1, B); S.Quad(A, B, B + 1, A + 1);
                }
            }
            ++Lines; ++Veils; Metres += Total / 100.;
        }
        if (S.V.Num()) Emit(*FString::Printf(TEXT("DesertVeilE%d"), Region), S, TEXT("/Game/Art/Materials/M_AstralOilDay.M_AstralOilDay"), false, false)->SetTranslucentSortPriority(2);
        Per += FString::Printf(TEXT(" e%d=%d/%.0fm"), Region, Lines, Metres); VeilRegions += Lines > 0;
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_VEILS lines=%d regions=%d%s"), Veils, VeilRegions, *Per);
    VeilLines.Empty();
}
