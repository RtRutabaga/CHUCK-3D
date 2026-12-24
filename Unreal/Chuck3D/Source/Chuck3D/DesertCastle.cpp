// The woodland the courtyard came with (Claude, 2026-12-23; the user: "for the knights area this is meant to be another world and
// now it looks too much like a desert fortress ... make it look more like this was a woodland castle area fused here with castle
// stone with some moss"). A piece of a northern wood torn out with its castle and set down in the desert: conifers and a few oaks
// close round the walls and over them, sword ferns, salal and grass under them, fallen logs and mossy rock, ivy up the walls, moss
// and grass come up through the yard's cobbles, roots hanging out of its torn edge over the Astral. The sand lies only along its
// west side, where the two worlds' ground runs ragged into each other under the oil slick. Clods of the same wood drift round it.
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "FeyMesh.h"
#include "ProceduralMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace Desert
{
    float WoodEdge(float X, float Y) { return 140.f * (Noise(X / 700.f + 3.f, Y / 700.f) - .5f); }
    float Wood(float X, float Y)
    {
        if (X < 100000.f || X > E5TearX0 || Y < E5WoodY0 || Y > E5WoodY1) return 0.f;
        // the sand reaches furthest in along the way to the gate
        const float D = (Y - E4Lane) / 360.f, From = 100620.f + 520.f * (Noise(Y / 620.f + 1.7f, 3.1f) - .5f) + 420.f * FMath::Exp(-D * D);
        return FMath::Clamp((X - From) / 420.f + .5f + .25f * (Noise(X / 170.f, Y / 170.f + 8.f) - .5f), 0.f, 1.f);
    }
}

void ADesertSetting::BuildCastleWoods()
{
    using namespace Desert;
    FRandomStream R(231223); constexpr float G = E5G, T = CourtWall, Tw = CourtTower; const FVector Up = FVector::UpVector;
    TMap<FString, UInstancedStaticMeshComponent*> Kinds;
    auto* Bark = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Desert/M_DesertBark.M_DesertBark")); Missing += !Bark;
    auto* Moss_ = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyHangMoss.M_FeyHangMoss")); Missing += !Moss_;
    auto Ism = [&](const FString& Path, float Cull, bool bUnseen) -> UInstancedStaticMeshComponent*
    {
        if (UInstancedStaticMeshComponent** Had = Kinds.Find(Path)) return *Had;
        UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *Path); if (!SM) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), *Path); return Kinds.Add(Path, nullptr); }
        auto* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetStaticMesh(SM); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(bUnseen ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); if (bUnseen) C->SetHiddenInGame(true);
        if (Cull > 0.f) { C->SetCullDistances(int32(Cull * .8f), int32(Cull)); C->SetCastShadow(Cull > 7000.f); }
        // the bark here is this wood's own (12-23: the Feywild's and the cabin's were made for darker places, and glared green in this sun)
        if (!bUnseen) { const TArray<FName> Slots = C->GetMaterialSlotNames(); for (int32 I = 0; I < Slots.Num(); ++I) { const FString N = Slots[I].ToString();
            if ((N.Contains(TEXT("Bark")) || N.Contains(TEXT("FeyPlant"))) && !Path.Contains(TEXT("Grass"))) C->SetMaterial(I, Bark); else if (N.Contains(TEXT("HangMoss"))) C->SetMaterial(I, Moss_); } }
        C->RegisterComponent(); return Kinds.Add(Path, C);
    };
    auto Named = [](const TCHAR* Dir, const TCHAR* Name) { return FString::Printf(TEXT("/Game/Art/%s/%s.%s"), Dir, Name, Name); };
    auto Place = [&](const TCHAR* Dir, const TCHAR* Name, const FVector& At, float Scale, float Cull, float Lean = 0.f)
    {
        UInstancedStaticMeshComponent* C = Ism(Named(Dir, Name), Cull, false); if (!C) return;
        C->AddInstance(FTransform(FRotator(R.FRandRange(-Lean, Lean), R.FRandRange(0.f, 360.f), R.FRandRange(-Lean, Lean)), At, FVector(Scale)), false);
    };
    FMapSurf Stems;   // the trunks, hidden and solid
    // a conifer grown to a height, whatever its mesh's own
    auto Conifer = [&](const FVector& At, float Height, bool bSolid)
    {
        static const TCHAR* Names[] = {TEXT("SM_CabinFir0"), TEXT("SM_CabinFir1"), TEXT("SM_CabinHemlock0"), TEXT("SM_CabinHemlock1"), TEXT("SM_CabinPine0"), TEXT("SM_CabinPine1"), TEXT("SM_CabinFir2")};
        const TCHAR* N = Names[R.RandRange(0, UE_ARRAY_COUNT(Names) - 1)]; UInstancedStaticMeshComponent* C = Ism(Named(TEXT("Cabin"), N), 0.f, false); if (!C) return;
        const float Sc = Height / FMath::Max(1.f, float(C->GetStaticMesh()->GetBoundingBox().GetSize().Z));
        C->AddInstance(FTransform(FRotator(R.FRandRange(-1.6f, 1.6f), R.FRandRange(0.f, 360.f), R.FRandRange(-1.6f, 1.6f)), At - Up * 8.f, FVector(Sc * 1.25f, Sc * 1.25f, Sc)), false);
        if (bSolid) Stems.Box(At + Up * 130.f, FVector(27.f * Sc, 27.f * Sc, 150.f), 0.f, FColor::White);
        ++E5Trees;
    };
    auto Oak = [&](const FVector& At, float Scale)
    {
        const int32 K = R.RandRange(0, 1); const FTransform X(FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), At - Up * 22.f, FVector(Scale));
        if (auto* C = Ism(Named(TEXT("Feywild"), K ? TEXT("SM_FeyOakDense1") : TEXT("SM_FeyOakDense0")), 0.f, false)) C->AddInstance(X, false);
        if (auto* C = Ism(Named(TEXT("Feywild"), K ? TEXT("SM_FeyOakDense1Collision") : TEXT("SM_FeyOakDense0Collision")), 0.f, true)) C->AddInstance(X, false);
        ++E5Trees;
    };
    auto Under = [&](const FVector& At, float Big)
    {
        const float V = R.FRand();
        if (V < .3f) Place(TEXT("Cabin"), TEXT("SM_CabinSwordFern0"), At, R.FRandRange(.8f, 1.35f) * Big, 9000.f);
        else if (V < .5f) Place(TEXT("Cabin"), TEXT("SM_CabinSwordFern1"), At, R.FRandRange(.8f, 1.35f) * Big, 9000.f);
        else if (V < .72f) Place(TEXT("Cabin"), TEXT("SM_CabinSalal"), At, R.FRandRange(.6f, 1.f) * Big, 9000.f);
        else if (V < .86f) Place(TEXT("Cabin"), TEXT("SM_CabinHuckle0"), At, R.FRandRange(.6f, 1.f) * Big, 9000.f);
        else Place(TEXT("Cabin"), V < .93f ? TEXT("SM_CabinHemYoung0") : TEXT("SM_CabinFirYoung0"), At, R.FRandRange(.3f, .6f) * Big, 12000.f);
        ++E5Plants;
    };
    auto Grass = [&](const FVector& At, float Big) { Place(TEXT("Feywild"), R.FRand() < .5f ? TEXT("SM_FeyGrass0") : TEXT("SM_FeyGrass1"), At - Up * 2.f, R.FRandRange(1.5f, 2.8f) * Big, 6000.f); ++E5Tufts; };
    auto Moss = [&](const FVector& At, float Big) { Place(TEXT("Feywild"), TEXT("SM_FeyMoss"), At - Up * 1.f, R.FRandRange(.9f, 1.8f) * Big, 6000.f); ++E5Tufts; };

    // the open wood: off the walls and towers, off the way to the gate, back from the torn edge
    auto Open = [&](float X, float Y, float Pad)
    {
        if (X > E5TearX0 - 90.f - Pad || Y < E5WoodY0 + 90.f + Pad || Y > E5WoodY1 - 90.f - Pad) return false;
        if (X > CourtX0 - Tw - 30.f - Pad && X < CourtX1 + Tw + 30.f + Pad && Y > CourtY0 - Tw - 30.f - Pad && Y < CourtY1 + Tw + 30.f + Pad
            && !(X < CourtX0 - 30.f - Pad && Y > CourtY0 + Tw + 30.f + Pad && Y < CourtY1 - Tw - 30.f - Pad)) return false;
        return FMath::Abs(Y - E4Lane) > 300.f + Pad || X > CourtX0;
    };
    // ---- the trees
    TArray<FVector2D> Put;
    for (int32 I = 0; I < 2600 && Put.Num() < 96; ++I)
    {
        const float X = R.FRandRange(101050.f, E5TearX0), Y = R.FRandRange(E5WoodY0, E5WoodY1);
        const bool bFront = X < CourtX0 && FMath::Abs(Y - E4Lane) < 2100.f;   // (before the west wall: sparser, so the gate and its towers show)
        if (Wood(X, Y) < .95f || !Open(X, Y, bFront ? 60.f : 35.f) || (bFront && FMath::Abs(Y - E4Lane) < 760.f)) continue;
        bool bNear = false; for (const FVector2D& Q : Put) bNear |= FVector2D::Distance(Q, FVector2D(X, Y)) < (bFront ? 420.f : 250.f); if (bNear) continue;
        Put.Add(FVector2D(X, Y)); const FVector At(X, Y, G);
        if (I % 9 == 4 && !bFront) Oak(At, R.FRandRange(.34f, .44f)); else Conifer(At, R.FRandRange(bFront ? 620.f : 860.f, bFront ? 1050.f : 1440.f), true);
        for (int32 K = 0; K < 3; ++K) { const float A = R.FRandRange(0.f, UE_TWO_PI), D = R.FRandRange(50.f, 130.f); const FVector P = At + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, -3.f); if (Open(P.X, P.Y, -30.f)) Under(P, 1.f); }
    }
    // the great oak in the yard's east half, inside a knight's round
    Oak(FVector(105830.f, 2760.f, G), .4f);
    // ---- under them: ferns, salal, grass, moss; mossy rocks, logs and stumps
    for (int32 I = 0; I < 900; ++I)
    {
        const float X = R.FRandRange(100400.f, E5TearX0), Y = R.FRandRange(E5WoodY0, E5WoodY1); if (Wood(X, Y) < .6f || !Open(X, Y, -20.f)) continue;
        Under(FVector(X, Y, G - 3.f), R.FRandRange(.6f, 1.f));
    }
    for (int32 I = 0; I < 5200; ++I)
    {
        const float X = R.FRandRange(100200.f, E5TearX0), Y = R.FRandRange(E5WoodY0, E5WoodY1); if (Wood(X, Y) < .45f || !Open(X, Y, -60.f)) continue;
        if (I % 5) Grass(FVector(X, Y, G), 1.f); else Moss(FVector(X, Y, G), 1.f);
    }
    // (along the way in the grass stands low either side, thin on the way itself)
    for (int32 I = 0; I < 260; ++I) { const float X = R.FRandRange(100700.f, CourtX0 - 20.f), Y = E4Lane + (I % 2 ? 1.f : -1.f) * R.FRandRange(110.f, 330.f); if (Wood(X, Y) > .5f) Grass(FVector(X, Y, G), .8f); }
    {
        const FVector Rocks[] = {{101420.f, 860.f, 1.f}, {101260.f, 2900.f, .8f}, {101650.f, 3700.f, 1.1f}, {101500.f, -500.f, .9f}, {103300.f, 4860.f, 1.f}, {105200.f, 5300.f, 1.2f}, {104300.f, -1300.f, 1.f}, {106200.f, -1750.f, .9f}, {102500.f, -1500.f, .8f}};
        int32 K = 0;
        for (const FVector& Q : Rocks) { const FString N = FString::Printf(TEXT("SM_ChultRock%d"), K++ % 6); Place(TEXT("ChultNature"), *N, FVector(Q.X, Q.Y, G - 18.f), Q.Z * .75f, 0.f); for (int32 M = 0; M < 5; ++M) Under(FVector(Q.X + R.FRandRange(-120.f, 120.f), Q.Y + R.FRandRange(-120.f, 120.f), G - 3.f), .8f); }
        for (const FVector2D& Q : {FVector2D(101300.f, 1130.f), FVector2D(101380.f, 2640.f), FVector2D(104900.f, 4900.f), FVector2D(103200.f, -1650.f)}) Place(TEXT("Cabin"), TEXT("SM_CabinLog"), FVector(Q.X, Q.Y, G - 4.f), .75f, 0.f);
        for (const FVector2D& Q : {FVector2D(101000.f, 700.f), FVector2D(101120.f, 3250.f), FVector2D(106100.f, 5100.f)}) { Place(TEXT("Cabin"), TEXT("SM_CabinOldStump"), FVector(Q.X, Q.Y, G - 5.f), .7f, 0.f); Under(FVector(Q.X, Q.Y, G + 55.f), .6f); }
    }
    // ---- in the yard: grass, ferns and moss along the feet of its walls and up through the cobbles, thin where the knights tread
    {
        const float Xa = CourtX0 + T, Xb = CourtX1 - T, Ya = CourtY0 + T, Yb = CourtY1 - T;
        auto Trodden = [&](float X, float Y) { return FMath::Abs(Y - E4Lane) < 190.f || (FMath::Abs(X - 105400.f) < 130.f && Y > 2300.f) || (Y < Ya + 190.f && X > 104150.f); };
        for (int32 I = 0; I < 1500; ++I)
        {
            float X, Y; const float In = 14.f + 110.f * FMath::Square(R.FRand());
            switch (I % 4) { case 0: X = Xa + In; Y = R.FRandRange(Ya, Yb); break; case 1: X = Xb - In; Y = R.FRandRange(Ya, Yb); break; case 2: X = R.FRandRange(Xa, Xb); Y = Ya + In; break; default: X = R.FRandRange(Xa, Xb); Y = Yb - In; }
            if (Trodden(X, Y)) continue;
            if (I % 14 == 3) Under(FVector(X, Y, G - 2.f), .55f); else if (I % 4 == 1 || I % 7 == 0) Moss(FVector(X, Y, G), .8f); else Grass(FVector(X, Y, G), .7f);
        }
        for (int32 I = 0; I < 1500; ++I)   // and in drifts over the open yard, where the material's own turf lies (M_DesertCourt's Turf)
        {
            const float X = R.FRandRange(Xa, Xb), Y = R.FRandRange(Ya, Yb); if (Trodden(X, Y) || Noise(X / 420.f + 5.f, Y / 420.f) < .56f) continue;
            if (I % 6) Grass(FVector(X, Y, G), .6f); else Moss(FVector(X, Y, G), .7f);
        }
        for (int32 I = 0; I < 46; ++I) { const float A = UE_TWO_PI * I / 46.f; const FVector W(103600.f + FMath::Cos(A) * 136.f, 1500.f + FMath::Sin(A) * 136.f, G); if (I % 3) Grass(W, .55f); else Moss(W, .7f); }   // round the well
        for (int32 I = 0; I < 40; ++I) { const float A = R.FRandRange(0.f, UE_TWO_PI), D = R.FRandRange(60.f, 260.f); const FVector P(105830.f + FMath::Cos(A) * D, 2760.f + FMath::Sin(A) * D, G - 2.f); if (I % 5 == 0) Under(P, .6f); else if (I % 2) Grass(P, .8f); else Moss(P, 1.f); }   // under the oak
    }
    // ---- ivy: up from the feet of the walls and hanging over their tops (its leaves lie on the stone: no collision)
    {
        FMapSurf Leaves, Vines;
        auto Ivy = [&](const FVector& Base, const FVector& N, float Width, float Height, bool bHang)
        {
            const FVector Along = FVector::CrossProduct(Up, N); const int32 Branches = FMath::CeilToInt(Width / 24.f); const int32 St = FMath::CeilToInt(Height / 42.f);
            for (int32 B = 0; B < Branches; ++B)
            {
                const float S0 = (float(B) / FMath::Max(1, Branches - 1) - .5f) * Width * (bHang ? 1.f : .75f), Reach = Height * R.FRandRange(.35f, 1.f) * (1.f - .55f * FMath::Square(2.f * S0 / Width)), Drift = R.FRandRange(-.18f, .18f) * Width, Ph = R.FRandRange(0.f, 6.f);
                FVector Prev = Base + Along * S0 + N * 2.f; TArray<FVector> Path = {Prev};
                for (int32 K = 1; K <= St; ++K)
                {
                    const float U = float(K) / St; const FVector Next = Base + Along * (S0 + Drift * U + FMath::Sin(U * 9.f + Ph) * 14.f) + Up * (Reach * U * (bHang ? -1.f : 1.f)) + N * 2.f; Path.Add(Next);
                    for (int32 L = 0; L < 4; ++L)
                    {
                        const FVector P = FMath::Lerp(Prev, Next, R.FRand()) + Along * R.FRandRange(-20.f, 20.f) + N * R.FRandRange(1.f, 8.f); const float Ang = R.FRandRange(-60.f, 60.f), Size = R.FRandRange(12.f, 25.f) * (1.f - .35f * U);
                        const FVector Nl = (N + Along * R.FRandRange(-.4f, .4f) + Up * R.FRandRange(0.f, .5f)).GetSafeNormal(), Ax = FVector::CrossProduct(Up, Nl).GetSafeNormal().RotateAngleAxis(Ang, Nl), Ay = FVector::CrossProduct(Nl, Ax);
                        const float Li = R.FRand(); const FColor C(uint8(8 + 17 * Li), uint8(19 + 27 * Li), uint8(5 + 6 * Li), 255);   // (linear: M_DockIvy takes the colour as it is)
                        static const FVector2D Out[] = {{0.f, .65f}, {.3f, .14f}, {.6f, .16f}, {.36f, -.34f}, {0.f, -.28f}, {-.36f, -.34f}, {-.6f, .16f}, {-.3f, .14f}};
                        const int32 I0 = Leaves.Vert(P + Nl * 1.2f, Nl, FVector2D(.5f, .5f), C);
                        for (const FVector2D& O : Out) Leaves.Vert(P + (Ax * O.X + Ay * O.Y) * Size, Nl, FVector2D(O.X * .7f + .5f, O.Y * .8f + .4f), C);
                        for (int32 J = 0; J < 8; ++J) Leaves.TriFacing(I0, I0 + 1 + J, I0 + 1 + (J + 1) % 8, Nl);
                        ++E5Ivy;
                    }
                    Prev = Next;
                }
                if (B % 2 == 0) Vines.Pipe(Path, 2.1f, .6f, 4, 1, FColor(70, 54, 38, 0), Ph);
            }
        };
        const FVector E(1, 0, 0), W(-1, 0, 0), N(0, 1, 0), S(0, -1, 0); const float Wz = CourtWalk;
        // outside, facing the way in: the gatehouse's flanks, the two west towers
        Ivy({CourtX0, 880.f, G + 40.f}, W, 520.f, 640.f, false); Ivy({CourtX0, 2820.f, G + 40.f}, W, 600.f, 700.f, false); Ivy({CourtX0, 1420.f, Wz + 60.f}, W, 130.f, 220.f, true);
        Ivy({CourtX0, 3300.f, Wz}, W, 420.f, 380.f, true); Ivy({CourtX0, 300.f, Wz}, W, 420.f, 420.f, true);
        Ivy({CourtX0 - Tw, CourtY0 + 60.f, G + 70.f}, W, 520.f, 1150.f, false); Ivy({CourtX0 - Tw, CourtY1 - 80.f, G + 70.f}, W, 460.f, 900.f, false); Ivy({CourtX0 - Tw, CourtY1 + 160.f, CourtTowerTop - 10.f}, W, 330.f, 520.f, true);
        // inside: the north wall between its banners, the south wall, the east wall's corners, the stubs, the towers over the walk
        Ivy({103640.f, CourtY1 - T, G + 50.f}, S, 420.f, 660.f, false); Ivy({104930.f, CourtY1 - T, Wz}, S, 340.f, 420.f, true); Ivy({106560.f, CourtY1 - T, G + 50.f}, S, 200.f, 620.f, false);
        Ivy({103900.f, CourtY0 + T, G + 50.f}, N, 420.f, 600.f, false); Ivy({104620.f, CourtY0 + T, Wz}, N, 340.f, 340.f, true);
        Ivy({CourtX1 - T, 2720.f, G + 50.f}, W, 420.f, 680.f, false); Ivy({CourtX1 - T, 900.f, Wz}, W, 400.f, 460.f, true); Ivy({CourtX0 + T, 3420.f, G + 50.f}, E, 420.f, 640.f, false); Ivy({CourtX0 + T, 700.f, Wz}, E, 420.f, 480.f, true);
        Ivy({104520.f, 3150.f, G}, W, 420.f, 290.f, false); Ivy({104700.f, 3330.f, G}, E, 420.f, 290.f, false); Ivy({104050.f, 440.f, G}, N, 620.f, 280.f, false);
        Ivy({CourtX1 - Tw, CourtY1 + 170.f, CourtTowerTop - 10.f}, W, 300.f, 420.f, true); Ivy({CourtX1 - 150.f, CourtY1 - Tw, CourtTowerTop - 10.f}, S, 260.f, 330.f, true); Ivy({CourtX1 - Tw, CourtY0 - 190.f, CourtTowerTop - 10.f}, W, 280.f, 420.f, true);
        Emit(TEXT("E5Ivy"), Leaves, TEXT("/Game/Art/Materials/M_DockIvy.M_DockIvy"), false, true); Emit(TEXT("E5Vines"), Vines, TEXT("M_DesertPaint"), false, false);
    }
    // ---- its torn edge: roots hanging out of the earth over the Astral
    FMapSurf Roots;
    auto Hang = [&](const FVector& From, const FVector& Out)
    {
        FVector P = From - Out * 30.f - Up * R.FRandRange(15.f, 90.f); TArray<FVector> Pts = {P}; const float Len = R.FRandRange(260.f, 1100.f);
        P += Out * R.FRandRange(40.f, 80.f) - Up * 15.f; Pts.Add(P);
        for (int32 K = 0; K < 5; ++K) { P += Out * R.FRandRange(-22.f, 30.f) + FVector(R.FRandRange(-34.f, 34.f), R.FRandRange(-34.f, 34.f), -Len / 5.f); Pts.Add(P); }
        Roots.Pipe(Pts, R.FRandRange(5.f, 13.f), 1.f, 6, 2, FColor(160, 255, 0, 255), R.FRandRange(0.f, 9.f));
    };
    for (float X = 100750.f; X < E5TearX0 - 60.f; X += R.FRandRange(110.f, 260.f)) { Hang({X, E5WoodY0 + FMath::Abs(WoodEdge(X, E5WoodY0)), G}, -FVector::RightVector); Hang({X + 60.f, E5WoodY1 - FMath::Abs(WoodEdge(X, E5WoodY1)), G}, FVector::RightVector); }
    for (float Y = E5WoodY0 + 80.f; Y < E5WoodY1 - 60.f; Y += R.FRandRange(110.f, 260.f)) Hang({E5TearX0 - FMath::Abs(WoodEdge(E5TearX0, Y)), Y, G}, FVector::ForwardVector);

    // ---- pieces of the same wood adrift round it, and the castle's own island grown over: turf, trees, the slick at their rims
    {
        FMapSurf Turf, Rock;
        struct FClod { FVector At; float Rad; int32 Trees; float Clear; };
        const FClod Clods[] = {{{104300.f, 8300.f, 760.f}, 620.f, 7, 0.f}, {{101100.f, -4700.f, 520.f}, 520.f, 5, 0.f}, {{105700.f, -5200.f, 860.f}, 760.f, 9, 0.f}, {{106900.f, 9900.f, 300.f}, 820.f, 10, 0.f}, {{114600.f, -4600.f, 500.f}, 560.f, 6, 0.f}, {E5CastleAt, 2600.f, 64, 1450.f}};
        int32 Ci = 0;
        for (const FClod& C : Clods)
        {
            const float Seed = 3.7f * ++Ci; const int32 N = C.Clear > 0.f ? 48 : 26;
            auto Rr = [&](float A, float K) { return C.Rad * K * (1.f + .26f * (Noise(FMath::Cos(A) * 1.8f + Seed, FMath::Sin(A) * 1.8f + Seed) - .5f) * 2.f); };
            const int32 Mid = Turf.Vert(C.At + Up * 14.f, Up, FVector2D::ZeroVector, FColor::White); TArray<int32> Rim; TArray<FVector> Line;
            for (int32 K = 0; K <= N; ++K) { const float A = UE_TWO_PI * (K % N) / N; const FVector P = C.At + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * Rr(A, 1.f); Rim.Add(Turf.Vert(P, (Up * 2.f + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * .3f).GetSafeNormal(), FVector2D::ZeroVector, FColor::White)); if (K < N) Line.Add(P - Up * 8.f); }
            for (int32 K = 0; K < N; ++K) Turf.TriFacing(Mid, Rim[K], Rim[K + 1], Up);
            // the earth and rock under it, ring by ring to a broken point
            const float Ds[] = {0.f, .12f, .4f, .8f, 1.25f, 1.6f}, Ks[] = {1.f, 1.03f, .84f, .56f, .28f, .02f}; TArray<int32> Ring;
            for (int32 Q = 0; Q < UE_ARRAY_COUNT(Ds); ++Q) for (int32 K = 0; K <= N; ++K)
            {
                const float A = UE_TWO_PI * (K % N) / N, J = 1.f + .3f * (Noise(FMath::Cos(A) * 3.f + Seed + Q, FMath::Sin(A) * 3.f + Q * 2.f) - .5f) * (Q > 1);
                Ring.Add(Rock.Vert(C.At + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * Rr(A, Ks[Q]) * J - Up * (Ds[Q] * C.Rad), (FVector(FMath::Cos(A), FMath::Sin(A), -.35f)).GetSafeNormal(), FVector2D(A * 3.f, Ds[Q] * 4.f), FColor(112, 92, 70, 255)));
            }
            for (int32 Q = 0; Q + 1 < UE_ARRAY_COUNT(Ds); ++Q) for (int32 K = 0; K < N; ++K) { const int32 A = Ring[Q * (N + 1) + K]; const FVector Out = Rock.N[A]; Rock.TriFacing(A, A + 1, A + N + 2, Out); Rock.TriFacing(A, A + N + 2, A + N + 1, Out); }
            VeilLine(5, Line, C.Clear > 0.f ? 300.f : 170.f, true);
            for (int32 K = 0; K < C.Trees; ++K)
            {
                const float A = R.FRandRange(0.f, UE_TWO_PI), D = C.Clear > 0.f ? R.FRandRange(C.Clear, C.Rad * .8f) : C.Rad * .74f * FMath::Sqrt(R.FRand());
                Conifer(C.At + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 4.f), R.FRandRange(620.f, C.Clear > 0.f ? 1300.f : 1050.f), false);
            }
            for (int32 K = 0; K < N; K += 2) { const float A = UE_TWO_PI * K / N; const FVector Out(FMath::Cos(A), FMath::Sin(A), 0.f); Hang(C.At + Out * Rr(A, 1.f), Out); }
        }
        Emit(TEXT("E5ClodTurf"), Turf, TEXT("M_DesertWood"), false, true); Emit(TEXT("E5ClodRock"), Rock, TEXT("M_DesertWeatheredRock"), false, true);
    }
    Emit(TEXT("E5Roots"), Roots, TEXT("/Game/Art/Feywild/M_FeyRoot.M_FeyRoot"), false, true);
    Emit(TEXT("E5Trunks"), Stems, TEXT("M_DesertCourt"), true, false)->SetVisibility(false);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_E5_WOODS trees=%d plants=%d tufts=%d ivy=%d"), E5Trees, E5Plants, E5Tufts, E5Ivy);
}
