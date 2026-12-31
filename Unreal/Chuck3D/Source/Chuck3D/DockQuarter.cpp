// Merchants' Ward (DockQuarter.h). Everything he climbs is part of a building. The numbers it keeps to: a window's sill and the
// hood over it are a wall run apart (110 cm); lanes between houses are 110 to 120 cm, so he can kick up between them; ring
// lamps hang 125 to 135 cm apart; the shops' awnings throw him up to the balconies over them.
#include "DockQuarter.h"
#include "DockSurface.h"
#include "DockSigns.h"
#include "ChuckClimbable.h"
#include "CityAwnings.h"
#include "WardAmbience.h"
#include "CitySetting.h"
#include "DesertBlast.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool IsWaterdeepReturn(const UWorld* World) { return ADesertBlast::IsReturn(World) || FParse::Param(FCommandLine::Get(), TEXT("ChuckReturned")); }
static TWeakObjectPtr<ACityAwnings> WardAwnings;
ACityAwnings* GetWardAwnings() { return WardAwnings.Get(); }

namespace
{
enum EFace : uint8 { West = 1, East = 2, North = 4, South = 8 };   // North is -Y, away from the docks

struct FHouse
{
    float X0, X1, Y0, Y1, H; const TCHAR* Colour; const TCHAR* Tiles; bool bRidgeX; uint8 Faces, Door; const TCHAR* Sign = nullptr; const TCHAR* Paint = TEXT("Blue"); float Z = 0.f; bool bDormers = false;
};

struct FWard
{
    UWorld* World; AActor* Owner; USceneComponent* Root; bool bOpen;
    UStaticMesh *Cube, *Cylinder, *Cone, *Sphere;
    TMap<FString, UInstancedStaticMeshComponent*> Batches;
    FRandomStream Rng{4417};
    int32 Flowers = 0;

    void Shape(const FVector& P, const FVector& Size, const TCHAR* Mat, bool bSolid = false, const FRotator& Rot = FRotator::ZeroRotator, UStaticMesh* Mesh = nullptr, bool bHidden = false)
    {
        if (!Mesh) Mesh = Cube;
        // in quarters of the ward, so that what is out of sight can be left undrawn
        const FString Key = FString::Printf(TEXT("%s%s%d%d_%d%d"), Mat, *Mesh->GetName(), bSolid, bHidden, P.X > -400.f, FMath::FloorToInt(P.Y / 1500.f));
        auto*& B = Batches.FindOrAdd(Key);
        if (!B)
        {
            B = NewObject<UInstancedStaticMeshComponent>(Owner); B->SetupAttachment(Root); B->SetStaticMesh(Mesh); B->SetMaterial(0, DockSurface(Mat));
            B->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision")); B->SetVisibility(!bHidden); B->RegisterComponent();
        }
        B->AddInstance(FTransform(Rot, P, Size / 100.f));
    }
    void Beam(const FVector& A, const FVector& B, float Width, const TCHAR* Mat, bool bSolid = false) { const FVector D = B - A; Shape((A + B) * .5f, FVector(D.Size(), Width, Width), Mat, bSolid, D.Rotation()); }
    void Prop(const TCHAR* Name, const FVector& P, float Yaw = 0.f, float Scale = 1.f, bool bSolid = true, float CullAt = 0.f, bool bShadow = true, const TCHAR* Folder = TEXT("/Game/Art/Waterdeep/Kit"))
    {
        const FString Key = FString::Printf(TEXT("P_%s%d_%d"), Name, bSolid, FMath::FloorToInt(P.Y / 1500.f));
        auto*& B = Batches.FindOrAdd(Key);
        if (!B)
        {
            auto* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), Folder, Name, Name));
            if (!M) { UE_LOG(LogTemp, Error, TEXT("CHUCK_WARD_MISSING %s"), Name); Batches.Remove(Key); return; }
            B = NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner); B->SetupAttachment(Root); B->SetStaticMesh(M);
            B->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision")); B->SetCastShadow(bShadow);
            if (CullAt > 0.f) B->SetCullDistances(int32(CullAt * .85f), int32(CullAt));
            B->RegisterComponent();
        }
        B->AddInstance(FTransform(FRotator(0, Yaw, 0), P, FVector(Scale)));
    }
    /** Flowers along a box whose soil is at P; Out: the way they spill. */
    void Bloom(const FVector& P, const FVector& Out, float Scale = 1.f)
    {
        const float Yaw = Out.Rotation().Yaw - 90.f;   // (the beds spill toward +Y)
        static const TCHAR* Beds[] = {TEXT("SM_WdFlowersA"), TEXT("SM_WdFlowersB"), TEXT("SM_WdFlowersC")}; Prop(Beds[Flowers++ % 3], P, Yaw, Scale, false, 6500.f, false);
    }
    void Cloth(const FVector& A0, const FVector& A1, const FVector& B0, const FVector& B1, const FColor& C) { if (auto* A = WardAwnings.Get()) A->Add(CityLocal(A0), CityLocal(A1), CityLocal(B0), CityLocal(B1), C, ACityAwnings::Stall); }
    void Unseen(const FVector& P, const FVector& Size)
    {
        auto* B = NewObject<UBoxComponent>(Owner); B->SetupAttachment(Root); B->SetRelativeLocation(P); B->SetBoxExtent(Size * .5f); B->ComponentTags.Add(TEXT("WardUnseenWall"));
        B->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); B->SetCollisionObjectType(ECC_WorldStatic); B->SetCollisionResponseToAllChannels(ECR_Ignore); B->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); B->RegisterComponent();
    }

    // ---- a roof over a rectangle: two pitched slopes, the space under them solid, boards and timber on its gable ends
    void Roof(const FVector& C, float Len, float Span, float H, bool bRidgeX, const TCHAR* Tiles, const TCHAR* GableMat, float Deg = 33.f, bool bGables = true)
    {
        const FRotator Turn(0, bRidgeX ? 0.f : 90.f, 0);   // built with its ridge along X, then turned
        auto At = [&](float X, float Y, float Z) { return C + Turn.RotateVector(FVector(X, Y, Z)); };
        const float Tan = FMath::Tan(FMath::DegreesToRadians(Deg)), Cos = FMath::Cos(FMath::DegreesToRadians(Deg)), Sin = Tan * Cos, S = Span * .5f, Over = 20.f, Rise = S * Tan;
        for (const float Side : {-1.f, 1.f})
        {
            const FRotator Roll = (FQuat(Turn) * FQuat(FRotator(0, 0, Side * Deg))).Rotator(); const FVector Up = Roll.RotateVector(FVector::UpVector);
            Shape(At(0, Side * (S + Over) * .5f, H + Rise - (S + Over) * .5f * Tan) + Up * 5.f, FVector(Len + 36.f, (S + Over) / Cos, 12.f), Tiles, true, Roll);
            Shape(At(0, Side * S * .5f, H + Rise * .5f) - Up * (S * Sin * .5f), FVector(Len, S / Cos, S * Sin + 2.f), TEXT("Dark"), true, Roll, nullptr, true);
            Shape(At(0, Side * (S + Over + 3.f), H - Over * Tan - 1.f), FVector(Len + 36.f, 6.f, 9.f), TEXT("Dark"), true, Turn);   // (the gutter: what he takes hold of, the slope's own edge being too steep)
            if (bGables) for (const float End : {-1.f, 1.f}) Beam(At(End * (Len * .5f + 16.f), Side * (S + Over), H - Over * Tan - 3.f), At(End * (Len * .5f + 16.f), 0, H + Rise - 3.f), 9.f, TEXT("Wood"));
        }
        Shape(At(0, 0, H + Rise + 9.f), FVector(Len + 40.f, 15.f, 10.f), TEXT("RoofTile"), false, Turn);
        if (!bGables) return;
        for (const float End : {-1.f, 1.f})
        {
            for (int32 I = 0; I < 16; ++I)
            {
                const float Y = -S + (I + .5f) * Span / 16, Gh = FMath::Max(2.f, Rise - (FMath::Abs(Y) - Span / 32) * Tan);
                Shape(At(End * Len * .5f, Y, H + Gh * .5f), FVector(6, Span / 16, Gh), GableMat, false, Turn);
            }
            Shape(At(End * (Len * .5f + 4.f), 0, H + Rise * .45f), FVector(5, 8, Rise * .9f), TEXT("Wood"), false, Turn);
            if (Span < 200.f) continue;
            // a moulded beam along its foot and a collar beam over that: from the top window's hood up to the slope's own edge
            Shape(At(End * (Len * .5f + 11.f), 0, H - 4.5f), FVector(22, Span - 2, 13), TEXT("Wood"), true, Turn);
            if (Rise > 90.f) Shape(At(End * (Len * .5f + 11.f), 0, H + 52.f), FVector(22, 2.f * (S - 57.f / Tan) - 6.f, 10), TEXT("Wood"), true, Turn);
        }
    }

    // ---- a window on a face: P the wall's face at the window's middle; Out its outward normal
    static const TCHAR* Coat(const TCHAR* Colour)   // the same colour as paint on boards
    {
        static const TCHAR* N[] = {TEXT("PaintCream"), TEXT("PaintOchre"), TEXT("PaintRose"), TEXT("PaintSage"), TEXT("PaintBlue"), TEXT("PaintWhite")}; for (const TCHAR* C : N) if (!FCString::Strcmp(C + 5, Colour)) return C; return Colour;
    }
    void Window(const FVector& P, const FVector& Out, const TCHAR* Paint, bool bBox, bool bShop, bool bHigh)
    {
        const FRotator R = Out.Rotation(); auto At = [&](float O, float S, float Z) { return P + R.RotateVector(FVector(O, S, Z)); };
        const float W = bShop ? 112.f : 66.f, H = bShop ? 104.f : 84.f;
        Shape(At(2, 0, 0), FVector(6, W + 14, H + 12), TEXT("Wood"), false, R);
        Shape(At(5.5f, 0, 0), FVector(3, W, H), TEXT("Glass"), false, R);
        for (float S = -W * .5f + W / (bShop ? 4 : 2); S < W * .5f - 3; S += W / (bShop ? 4 : 2)) Shape(At(7.5f, S, 0), FVector(4, 4, H), TEXT("Wood"), false, R);
        Shape(At(7.5f, 0, H * .18f), FVector(4, W, 4), TEXT("Wood"), false, R);
        // the hood over it and the sill or flower box under it: both solid, his way up the house
        Shape(At(11, 0, H * .5f + 11), FVector(22, W + 34, 12), TEXT("StoneFine"), true, R); Shape(At(8, 0, H * .5f + 20), FVector(16, W + 20, 6), TEXT("StoneFine"), true, R);
        if (bBox)
        {
            Shape(At(12, 0, -H * .5f - 11), FVector(24, W + 20, 18), Coat(Paint), true, R);
            for (const float E : {-1.f, 1.f}) Shape(At(24.5f, E * (W * .5f + 2), -H * .5f - 11), FVector(2, 5, 19), TEXT("WoodLight"), false, R);
            Bloom(At(12, 0, -H * .5f - 3), Out, (W + 14) / 84.f);
            for (const float E : {-1.f, 1.f}) Beam(At(1, E * W * .36f, -H * .5f - 36), At(18, E * W * .36f, -H * .5f - 20), 5, TEXT("Wood"));
            // an iron guard across it, and above the ground floor a carved beam under the box: with the hood, the box and
            // these there is a hold every half metre or so (AChuckCharacter::TryHangHop reaches 60 cm), all the way to the eaves
            const float Bar = -H * .5f + 50.f; Shape(At(20.5f, 0, Bar), FVector(6, W + 22, 5), TEXT("Dark"), true, R);
            for (const float E : {-1.f, 1.f}) Shape(At(11, E * (W * .5f + 9), Bar), FVector(20, 3, 3), TEXT("Dark"), false, R);
            for (float S = -W * .5f + 6; S < W * .5f; S += 13.5f) Shape(At(20.5f, S, Bar - 25), FVector(1.6f, 1.6f, 48), TEXT("Dark"), false, R);
            // on the ground floor a stone apron under it, or he runs in beneath the box and knocks his head on it
            if (!bHigh) Shape(At(11, 0, -H * .5f - 60), FVector(22, W + 12, 80), TEXT("StoneFine"), true, R);
            if (bHigh)
            {
                Shape(At(11, 0, -H * .5f - 67), FVector(22, W + 20, 13), TEXT("Wood"), true, R);
                for (const float E : {-1.f, 0.f, 1.f}) Shape(At(9, E * W * .42f, -H * .5f - 41), FVector(16, 9, 40), TEXT("Wood"), false, R);
            }
        }
        else Shape(At(11, 0, -H * .5f - 8), FVector(22, W + 26, 10), TEXT("StoneFine"), true, R);
        if (!bShop) for (const float E : {-1.f, 1.f})
        {
            Shape(At(5, E * (W * .5f + 21), 0), FVector(5, 30, H + 4), Coat(Paint), false, R);
            for (const float Z : {-.3f, .3f}) Shape(At(8, E * (W * .5f + 21), Z * H), FVector(2, 30, 5), TEXT("Dark"), false, R);
            for (float Z = -H * .5f + 9; Z < H * .5f; Z += 9) Shape(At(7.6f, E * (W * .5f + 21), Z), FVector(1.2f, 23, 2), TEXT("Dark"), false, R);
        }
    }
    void Door(const FVector& P, const FVector& Out, const TCHAR* Paint)   // P: the wall's face at the ground
    {
        const FRotator R = Out.Rotation(); auto At = [&](float O, float S, float Z) { return P + R.RotateVector(FVector(O, S, Z)); };
        Shape(At(3, 0, 98), FVector(8, 92, 196), Coat(Paint), false, R);
        for (float S = -34; S <= 34; S += 17) Shape(At(7.4f, S, 98), FVector(1.6f, 1.5f, 190), TEXT("Dark"), false, R);
        for (const float Z : {38.f, 158.f}) Shape(At(8, 0, Z), FVector(3, 84, 7), TEXT("Metal"), false, R);
        Shape(At(10, 32, 98), FVector(6, 5, 14), TEXT("Metal"), false, R);
        for (const float S : {-1.f, 1.f}) for (int32 I = 0; I < 7; ++I) Shape(At(5, S * (57 - (I % 2) * 3), 15 + I * 29.f), FVector(13, 22 + (I % 2) * 7, 27), TEXT("StoneFine"), false, R);
        Shape(At(13, 0, 211), FVector(26, 152, 16), TEXT("StoneFine"), true, R); Shape(At(9, 0, 224), FVector(18, 118, 10), TEXT("StoneFine"), true, R);
        Shape(At(17, 0, 4), FVector(34, 130, 8), TEXT("StoneFine"), true, R);
        // a basket of flowers on an iron arm by the door
        const FVector Arm = At(3, 82, 196); Beam(Arm, At(38, 82, 196), 3, TEXT("Dark")); Beam(At(3, 82, 170), At(30, 82, 194), 2.4f, TEXT("Dark"));
        for (const float D : {-9.f, 9.f}) Beam(At(34, 82, 195), At(34 + D, 82 + D, 168), .8f, TEXT("Dark"));
        Prop(TEXT("SM_WdBasketRound"), At(34, 82, 152), R.Yaw, .9f, false, 6500.f); Bloom(At(34, 82, 168), Out, .5f); Bloom(At(34, 82, 167), -Out, .46f);
    }

    void House(const FHouse& B)
    {
        const float W = B.X1 - B.X0, D = B.Y1 - B.Y0; const FVector C((B.X0 + B.X1) * .5f, (B.Y0 + B.Y1) * .5f, B.Z);
        const float Base = 206.f;
        Shape(C + FVector(0, 0, Base * .5f), FVector(W, D, Base), TEXT("StoneFine"), true);
        Shape(C + FVector(0, 0, (Base + B.H) * .5f), FVector(W, D, B.H - Base), B.Colour, true);
        Shape(C + FVector(0, 0, 14), FVector(W + 10, D + 10, 28), TEXT("StoneFine"));
        const int32 Storeys = FMath::Max(1, FMath::RoundToInt((B.H - 40.f) / 220.f));
        struct FSide { uint8 Bit; FVector Out; float Len, Off; };
        const FSide Sides[] = {{West, FVector(-1, 0, 0), D, W * .5f}, {East, FVector(1, 0, 0), D, W * .5f}, {North, FVector(0, -1, 0), W, D * .5f}, {South, FVector(0, 1, 0), W, D * .5f}};
        for (const FSide& S : Sides)
        {
            const FRotator R = S.Out.Rotation(); auto At = [&](float U, float Z, float O = 0.f) { return C + S.Out * (S.Off + O) + R.RotateVector(FVector(0, U, 0)) + FVector(0, 0, Z); };
            const bool bFront = (B.Faces & S.Bit) != 0;
            // timber: a rail at every floor, posts and studs between them, braces at the corners
            for (int32 K = 1; K <= Storeys; ++K)
            {
                const float Z = K == Storeys ? B.H - 6.f : K * 220.f - 9.f, Z0 = (K - 1) * 220.f + (K == 1 ? 212.f : 0.f);
                if (K < Storeys) Shape(At(0, Z, 2), FVector(8, S.Len + 14, 13), TEXT("Wood"), false, R); else Shape(At(0, Z, 1.5f), FVector(5, S.Len + 6, 11), TEXT("Wood"), false, R);
                if (K == 1) continue;
                const int32 N = FMath::Max(2, FMath::RoundToInt(S.Len / 95.f));
                for (int32 I = 0; I <= N; ++I) Shape(At((float(I) / N - .5f) * (S.Len - 8), (Z0 + Z) * .5f, 1), FVector(4, I % N ? 8 : 14, Z - Z0), TEXT("Wood"), false, R);
                for (const float E : {-1.f, 1.f}) Beam(At(E * (S.Len * .5f - 9), Z0 + 12, 1), At(E * (S.Len * .5f - S.Len / N + 6), Z - 12, 1), 7, TEXT("Wood"));
            }
            for (const float E : {-1.f, 1.f}) for (int32 I = 0; I < 7; ++I) Shape(At(E * (S.Len * .5f - (I % 2 ? 11 : 17)), 14 + I * 29.f, 1), FVector(6, I % 2 ? 24 : 36, 27), TEXT("StoneFine"), false, R);
            if (!bFront) continue;
            const int32 N = FMath::Max(1, FMath::FloorToInt(S.Len / 178.f)), DoorAt = (B.Door & S.Bit) ? N / 2 : -1;
            for (int32 K = 0; K < Storeys; ++K) for (int32 I = 0; I < N; ++I)
            {
                const float U = (I + .5f - N * .5f) * S.Len / N;
                if (K == 0 && I == DoorAt) { Door(At(U, 0), S.Out, B.Paint); continue; }
                const bool bShop = K == 0 && B.Sign && (B.Door & S.Bit);
                Window(At(U, K * 220.f + (bShop ? 148.f : 146.f)), S.Out, B.Paint, K > 0 || !bShop, bShop, K > 0);
            }
            if (B.Sign && DoorAt >= 0)
            {
                const float U = (DoorAt + .5f - N * .5f) * S.Len / N;
                AddDockTradeSign(World, At(U, 258, 6), B.Sign, R.Yaw, 150.f);
                for (int32 I = 0; I < N; ++I) if (I != DoorAt)   // the shop's awning
                {
                    const float V = (I + .5f - N * .5f) * S.Len / N; static const FColor Cols[] = {FColor(150, 40, 34), FColor(36, 74, 110), FColor(60, 96, 52), FColor(168, 122, 48)};
                    const FColor Col = Cols[(FMath::Abs(int32(C.X)) / 97 + I) % 4];
                    Cloth(At(V - 72, 252, 4), At(V + 72, 252, 4), At(V - 72, 218, 88), At(V + 72, 218, 88), Col);
                    for (const float E : {-70.f, 70.f}) { Beam(At(V + E, 190, 2), At(V + E, 217, 86), 3, TEXT("Dark")); Beam(At(V + E, 250, 3), At(V + E, 217, 86), 2.4f, TEXT("Dark")); }
                    Beam(At(V - 72, 217, 87), At(V + 72, 217, 87), 3, TEXT("Dark"));
                    for (int32 J = 0; J < 9; ++J) Shape(At(V - 64 + J * 16, 208, 88), FVector(1, 15, 16), J % 2 ? TEXT("White") : I % 2 ? TEXT("Blue") : TEXT("Rose"), false, R);
                }
            }
        }
        const float Span = B.bRidgeX ? D : W, Len = B.bRidgeX ? W : D, Rise = Span * .5f * FMath::Tan(FMath::DegreesToRadians(33.f));
        Roof(C, Len, Span, B.H, B.bRidgeX, B.Tiles, B.Colour);
        const FVector Along = B.bRidgeX ? FVector(1, 0, 0) : FVector(0, 1, 0), Across(-Along.Y, Along.X, 0);
        // the chimney, its pots, and dormers looking out of the slopes that face a street
        const FVector Stack = C + Along * (Len * .5f - 58) + Across * 34.f + FVector(0, 0, B.H + Rise * .72f);
        Shape(Stack, FVector(52, 46, 170), TEXT("StoneFine"), true); Shape(Stack + FVector(0, 0, 78), FVector(62, 56, 12), TEXT("StoneFine"), true);
        for (const float E : {-12.f, 12.f}) Shape(Stack + FVector(E, 0, 98), FVector(15, 15, 28), TEXT("RoofTile"), false, FRotator::ZeroRotator, Cylinder);
        if (B.bDormers) for (const float Side : {-1.f, 1.f})
        {
            const FVector Out = Across * Side; const uint8 Bit = Out.X < -.5f ? West : Out.X > .5f ? East : Out.Y < -.5f ? North : South;
            if (!(B.Faces & Bit)) continue;
            const int32 N = Len > 420 ? 2 : 1;
            for (int32 I = 0; I < N; ++I)
            {
                const FVector P = C + Along * ((I + .5f - N * .5f) * Len / N - (N == 1 ? 40 : 0)) + Out * (Span * .5f - 62) + FVector(0, 0, B.H + 12);
                const FRotator R = Out.Rotation();
                Shape(P + FVector(0, 0, 45), R.RotateVector(FVector(110, 0, 0)).GetAbs() + R.RotateVector(FVector(0, 88, 0)).GetAbs() + FVector(0, 0, 96), B.Colour, true);
                Shape(P + Out * 56.f + FVector(0, 0, 50), FVector(4, 54, 60), TEXT("Wood"), false, R); Shape(P + Out * 58.f + FVector(0, 0, 50), FVector(4, 44, 50), TEXT("Glass"), false, R); Shape(P + Out * 60.f + FVector(0, 0, 50), FVector(3, 4, 50), TEXT("Wood"), false, R);
                Roof(P + Out * 4.f, 118, 88, 92, !B.bRidgeX, B.Tiles, B.Colour, 38.f);
            }
        }
    }

    // ---- town wall: along X or Y, its walk and merlons
    void Wall(const FVector& A, const FVector& B, float H, float Thick, bool bMerlons = true)
    {
        const FVector D = B - A; const float L = D.Size2D(); const FRotator R = D.Rotation(); const FVector M = (A + B) * .5f;
        Shape(M + FVector(0, 0, H * .5f), FVector(L, Thick, H), TEXT("StoneFine"), true, R);
        Shape(M + FVector(0, 0, H - 12), FVector(L, Thick + 18, 14), TEXT("StoneFine"), false, R); Shape(M + FVector(0, 0, 30), FVector(L, Thick + 14, 60), TEXT("StoneFine"), false, R);
        if (bMerlons) for (float S = 45; S < L; S += 130) Shape(A + D.GetSafeNormal2D() * S + FVector(0, 0, H + 30), FVector(74, Thick + 12, 62), TEXT("StoneFine"), true, R);
    }
    void Turret(const FVector& P, float W, float H)
    {
        Shape(P + FVector(0, 0, H * .5f), FVector(W, W, H), TEXT("StoneFine"), true); Shape(P + FVector(0, 0, H + 8), FVector(W + 34, W + 34, 30), TEXT("StoneFine"), true);
        for (float Z = H - 20; Z > H - 60; Z -= 20) Shape(P + FVector(0, 0, Z), FVector(W + 30 - (H - Z), W + 30 - (H - Z), 20), TEXT("StoneFine"));
        for (const float X : {-1.f, 1.f}) for (const float Y : {-1.f, 1.f}) Shape(P + FVector(X * (W * .5f - 8), Y * (W * .5f - 8), H + 55), FVector(54, 54, 66), TEXT("StoneFine"), true);
        Shape(P + FVector(0, 0, H + 70), FVector(W * .55f, W * .55f, 110), TEXT("StoneFine"), true, FRotator::ZeroRotator, Cylinder);
        Shape(P + FVector(0, 0, H + 215), FVector(W * .95f, W * .95f, 190), TEXT("Roof"), true, FRotator::ZeroRotator, Cone);
        Flag(P + FVector(0, 0, H + 300), 120);
        for (float Z = 190; Z < H - 80; Z += 210) for (const FVector& O : {FVector(1, 0, 0), FVector(-1, 0, 0), FVector(0, 1, 0), FVector(0, -1, 0)})
            Shape(P + O * (W * .5f + 1) + FVector(0, 0, Z), O.GetAbs() * 3.f + FVector(O.Y ? 14 : 0, O.X ? 14 : 0, 74), TEXT("Dark"));
    }
    void Flag(const FVector& P, float H)
    {
        Beam(P, P + FVector(0, 0, H), 4, TEXT("Wood")); Shape(P + FVector(0, 0, H + 3), FVector(8), TEXT("Amber"), false, FRotator::ZeroRotator, Sphere);
        for (int32 I = 0; I < 7; ++I) Shape(P + FVector(8 + I * 11, 5 * FMath::Sin(I * .9f), H - 22 - I * 1.6f), FVector(12, 1.5f, 38 - I * 3), I % 2 ? TEXT("Blue") : TEXT("White"), false, FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(4.5f * FMath::Cos(I * .9f), 11.f)), 0));
    }
    // ---- a shut gate in an outer wall: P at the ground on its inner face, Out looking into the ward
    void ShutGate(const FVector& P, const FVector& Out, float W, float H)
    {
        const FRotator R = Out.Rotation(); auto At = [&](float O, float S, float Z) { return P + R.RotateVector(FVector(O, S, Z)); };
        Shape(At(4, 0, H * .5f), FVector(14, W, H), TEXT("Dark"), true, R);
        for (float S = -W * .5f + 14; S < W * .5f; S += 26) Shape(At(13, S, H * .5f), FVector(8, 24, H), int32(S) % 3 ? TEXT("Wood") : TEXT("WoodLight"), false, R);
        for (const float Z : {.16f, .5f, .84f}) { Shape(At(18, 0, H * Z), FVector(4, W, 12), TEXT("Metal"), false, R); for (float S = -W * .5f + 20; S < W * .5f; S += 40) Shape(At(21, S, H * Z), FVector(6, 7, 7), TEXT("Dark"), false, R, Sphere); }
        Beam(At(24, -W * .32f, H * .4f), At(24, W * .32f, H * .4f), 16, TEXT("WoodLight"));
        for (const float S : {-1.f, 1.f}) for (int32 I = 0; I < 9; ++I) Shape(At(8, S * (W * .5f + 20 - (I % 2) * 5), 20 + I * H / 9), FVector(34, 46 + (I % 2) * 10, H / 9 - 2), TEXT("StoneFine"), true, R);
        for (int32 I = 0; I <= 12; ++I) { const float A = PI * I / 12; Shape(At(8, FMath::Cos(A) * (W * .5f + 20), H + FMath::Sin(A) * 46), FVector(36, W / 9, 44), TEXT("StoneFine"), true, FRotator(0, R.Yaw, 0) + FRotator(0, 0, 0)); }
        Shape(At(10, 0, H + 70), FVector(20, 70, 84), TEXT("Blue"), false, R); Shape(At(21, 0, H + 74), FVector(3, 34, 34), TEXT("Amber"), false, FRotator(0, R.Yaw, 45));
    }

    // ---- the docks' ring lamp (DockSetting.cpp WallLamp), out by day
    void RingLamp(const FVector& Mount, const FVector& Out)
    {
        const FVector Along(-Out.Y, Out.X, 0); const FRotator Yaw = Out.Rotation(); auto P = [&](float O, float S, float Z) { return Mount + Out * O + Along * S + FVector(0, 0, Z); };
        Shape(P(2.5f, 0, -17), FVector(5, 12, 43), TEXT("Dark"), false, Yaw); Beam(P(5, 0, 0), P(38, 0, 0), 3.5f, TEXT("Dark")); Beam(P(6, 0, -33), P(32, 0, -3), 2.7f, TEXT("Dark"));
        for (int32 I = 0; I < 14; ++I) { const float A = I * PI * 1.65f / 14, B = (I + 1) * PI * 1.65f / 14, R0 = 7.f - I * .28f, R1 = 6.72f - I * .28f; Beam(P(16 + FMath::Cos(A) * R0, 0, -12 + FMath::Sin(A) * R0), P(16 + FMath::Cos(B) * R1, 0, -12 + FMath::Sin(B) * R1), 1.8f, TEXT("Dark")); }
        for (const float Z : {-48.f, -18.f}) Shape(P(32, 0, Z), FVector(19, 19, 3), TEXT("Dark"), false, Yaw);
        for (const float X : {-8.f, 8.f}) for (const float Y : {-8.f, 8.f}) Beam(P(32 + X, Y, -46), P(32 + X, Y, -20), 1.5f, TEXT("Dark"));
        Shape(P(32, 0, -33), FVector(13, 13, 26), TEXT("Glass"), false, Yaw); Shape(P(32, 0, -14), FVector(12, 12, 5), TEXT("Dark"), false, Yaw);
        for (const float S : {-1.f, 1.f}) Shape(P(32 + S * 5.5f, 0, -17), FVector(13, 22, 2), TEXT("Dark"), false, FRotator(-S * 24, Yaw.Yaw, 0));
        Beam(P(32, 0, -8), P(32, 0, 0), 2, TEXT("Dark")); Beam(P(32, 0, -50), P(32, 0, -56), 1.6f, TEXT("Dark"));
        for (int32 I = 0; I < 24; ++I) { const float A = I * PI / 12, B = (I + 1) * PI / 12; Beam(P(32 + FMath::Cos(A) * 7, 0, -62 + FMath::Sin(A) * 7), P(32 + FMath::Cos(B) * 7, 0, -62 + FMath::Sin(B) * 7), 1.6f, FMath::Sin(A) < -.8f ? TEXT("Metal") : TEXT("Dark")); }
        FChuckSwingGrip G; G.Grip = P(32, 0, -69); G.Along = Along; AddChuckSwingGrip(G);
    }
    void StreetLamp(const FVector& P)
    {
        Shape(P + FVector(0, 0, 12), FVector(34, 34, 24), TEXT("StoneFine"), true, FRotator::ZeroRotator, Cylinder); Shape(P + FVector(0, 0, 150), FVector(10, 10, 290), TEXT("Dark"), true, FRotator::ZeroRotator, Cylinder);
        Shape(P + FVector(0, 0, 296), FVector(40, 40, 6), TEXT("Dark"), true); Shape(P + FVector(0, 0, 318), FVector(26, 26, 38), TEXT("Glass"), true); Shape(P + FVector(0, 0, 350), FVector(48, 48, 26), TEXT("Dark"), true, FRotator::ZeroRotator, Cone);
        for (const float X : {-15.f, 15.f}) for (const float Y : {-15.f, 15.f}) Shape(P + FVector(X, Y, 318), FVector(3, 3, 40), TEXT("Dark"));
        for (const float S : {-1.f, 1.f}) { Beam(P + FVector(0, 0, 236), P + FVector(S * 44, 0, 236), 3, TEXT("Dark")); Prop(TEXT("SM_WdBasketRound"), P + FVector(S * 40, 0, 194), 0, 1.f, false, 6500.f); Bloom(P + FVector(S * 40, 0, 211), FVector(0, 1, 0), .52f); Bloom(P + FVector(S * 40, 0, 211), FVector(0, -1, 0), .5f); Beam(P + FVector(S * 40, 0, 236), P + FVector(S * 40, 0, 206), 1, TEXT("Dark")); }
    }
    void Stall(const FVector& P, float Yaw, const FColor& Col, int32 Goods)
    {
        const FRotator R(0, Yaw, 0); auto At = [&](float X, float Y, float Z) { return P + R.RotateVector(FVector(X, Y, Z)); };
        Shape(At(0, 0, 40), FVector(224, 78, 76), TEXT("Wood"), true, R); Shape(At(0, 0, 82), FVector(240, 96, 8), TEXT("WoodLight"), true, R);
        for (float X = -100; X <= 100; X += 25) Shape(At(X, 40, 40), FVector(23, 3, 72), int32(X) % 2 ? TEXT("Wood") : TEXT("WoodLight"), false, R);
        for (const float X : {-112.f, 112.f}) { Shape(At(X, -58, 125), FVector(8, 8, 250), TEXT("Wood"), true, R); Shape(At(X, 62, 105), FVector(8, 8, 210), TEXT("Wood"), true, R); Beam(At(X, -58, 248), At(X, 62, 206), 6, TEXT("Wood")); }
        Cloth(At(-126, -70, 256), At(126, -70, 256), At(-126, 84, 206), At(126, 84, 206), Col);
        for (int32 J = 0; J < 14; ++J) Shape(At(-117 + J * 18, 85, 197), FVector(17, 1.2f, 18), J % 2 ? TEXT("White") : Goods % 2 ? TEXT("Rose") : TEXT("Blue"), false, R);
        static const TCHAR* Fruit[] = {TEXT("Amber"), TEXT("Rose"), TEXT("Sage"), TEXT("Ochre")};
        for (int32 I = 0; I < 3; ++I)
        {
            const FVector B = At(-74 + I * 74, 4, 86);
            Prop(I % 2 ? TEXT("SM_WdBasketRound") : TEXT("SM_WdBasket"), B, Yaw + I * 21, I % 2 ? 1.4f : 1.6f, false, 5000.f);
            if (Goods == 3) { Bloom(B + FVector(0, 0, 14), R.RotateVector(FVector(0, 1, 0)), .6f); continue; }
            for (int32 K = 0; K < 13; ++K) Shape(B + FVector(FMath::Cos(K * 2.4f) * K * 1.6f, FMath::Sin(K * 2.4f) * K * 1.3f, (I % 2 ? 24 : 15) + (K < 5 ? 8 : 2)), FVector(9 + K % 3), Fruit[(I + Goods) % 4], false, FRotator::ZeroRotator, Sphere);
        }
    }
    void Tree(const FVector& P, float Scale, float Yaw)
    {
        Prop(TEXT("SM_WdTree"), P + FVector(0, 0, 20), Yaw, Scale / .42f, false);   // (its trunk he can lean on; its leaves let him by)
        Shape(P + FVector(0, 0, 130), FVector(34, 34, 230), TEXT("Dark"), true, FRotator::ZeroRotator, Cylinder, true);
        for (int32 I = 0; I < 14; ++I) { const float A = I * 2 * PI / 14; Shape(P + FVector(FMath::Cos(A) * 92, FMath::Sin(A) * 92, 19), FVector(24, 44, 38), TEXT("StoneFine"), true, FRotator(0, FMath::RadiansToDegrees(A), 0)); }
        Shape(P + FVector(0, 0, 13), FVector(180, 180, 26), TEXT("VistaFoliage"), true, FRotator::ZeroRotator, Cylinder);
        for (int32 I = 0; I < 6; ++I) { const float A = I * PI / 3 + .3f; Bloom(P + FVector(FMath::Cos(A) * 66, FMath::Sin(A) * 66, 27), FVector(FMath::Cos(A), FMath::Sin(A), 0), .72f); }
    }

    void Build();
    void BellHall();
    void MageTower();
    void Terrace();
    void Edges();
};

// ---- the guildhall's tower on the square: ledges to its first stage, a chimney between two buttresses to the gallery, iron
// rungs to the bells
void FWard::BellHall()
{
    const FVector T = WardData::BellTower; const float W = 400.f;
    House({-300.f, 425.f, -8470.f, -7720.f, 640.f, TEXT("Cream"), TEXT("Roof"), false, West | South, South, nullptr, TEXT("Blue"), 0.f, true});
    Shape(T + FVector(0, 0, 620), FVector(W, W, 1240), TEXT("StoneFine"), true);
    for (const float X : {-1.f, 1.f}) for (const float Y : {-1.f, 1.f}) for (int32 I = 0; I < 31; ++I) Shape(T + FVector(X * (W * .5f - 14), Y * (W * .5f - 14), 20 + I * 40.f), FVector(I % 2 ? 60 : 44, I % 2 ? 44 : 60, 37), TEXT("StoneFine"));
    // string courses, a wall run apart, and tall windows between them
    for (int32 I = 0; I < 21; ++I)   // (each in reach of the last, 55 cm: a course right round at every storey, quoins at the corners between)
    {
        const float Top = 96 + I * 55.4f; if (I % 6 == 2) { Shape(T + FVector(0, 0, Top - 9), FVector(W + (I == 20 ? 72 : 44), W + (I == 20 ? 72 : 44), 18), TEXT("StoneFine"), true); continue; }
        const float Q = I % 2 ? 84.f : 104.f, C = W * .5f + 22 - Q * .5f; for (const float X : {-1.f, 1.f}) for (const float Y : {-1.f, 1.f}) Shape(T + FVector(X * C, Y * C, Top - 15), FVector(Q, Q, 30), TEXT("StoneFine"), true);
    }
    for (const FVector& O : {FVector(1, 0, 0), FVector(-1, 0, 0), FVector(0, 1, 0), FVector(0, -1, 0)})
    {
        const FRotator R = O.Rotation(); auto At = [&](float Out, float S, float Z) { return T + R.RotateVector(FVector(W * .5f + Out, S, Z)); };
        for (const float Z : {330.f, 654.f, 978.f}) for (const float S : {-76.f, 76.f})
        { Shape(At(1, S, Z), FVector(4, 62, 92), TEXT("Wood"), false, R); Shape(At(2.5f, S, Z), FVector(3, 50, 84), TEXT("Glass"), false, R); Shape(At(4, S, Z), FVector(3, 4, 84), TEXT("StoneFine"), false, R); }
        // the clock, on its own stage above
        const float Up = O.Y > .5f ? 1500.f : 1560.f;
        Shape(T + O * 152.f + FVector(0, 0, Up), FVector(134, 134, 8), TEXT("Dark"), false, FRotator(O.X ? 90 : 0, 0, O.Y ? 90 : 0), Cylinder);
    }
    if (true)   // the great door in its foot
    {
        Prop(TEXT("SM_WdGreatDoor"), T + FVector(0, W * .5f + 8, 0), 0, .95f, false);
        Shape(T + FVector(0, W * .5f + 22, 300), FVector(260, 44, 14), TEXT("StoneFine"), true); Shape(T + FVector(0, W * .5f + 30, 5), FVector(270, 60, 10), TEXT("StoneFine"), true);
    }
    // the first stage's terrace and its low parapet
    Shape(T + FVector(0, 0, 1247), FVector(W + 100, W + 100, 26), TEXT("StoneFine"), true);
    // the clock stage, set back; two buttresses 110 cm apart on the side toward the square
    const float In = 290.f;
    Shape(T + FVector(0, 0, 1510), FVector(In, In, 500), TEXT("StoneFine"), true);
    for (const float S : {-1.f, 1.f}) Shape(T + FVector(S * 76, In * .5f + 32, 1510), FVector(42, 64, 500), TEXT("StoneFine"), true);
    // the clock's face stands between the buttresses' heads on that side
    for (int32 I = 0; I < 12; ++I) { const float A = I * PI / 6; for (const float S : {-1.f, 1.f}) Shape(T + FVector(S * 157, FMath::Cos(A) * 55, 1560 + FMath::Sin(A) * 55), FVector(4, 5, 12), TEXT("Amber"), false, FRotator(FMath::RadiansToDegrees(A) * 0, 0, 90 - FMath::RadiansToDegrees(A))); }
    for (const float S : {-1.f, 1.f}) { Beam(T + FVector(S * 158, 0, 1560), T + FVector(S * 158, 0, 1602), 5, TEXT("Amber")); Beam(T + FVector(S * 158, 0, 1560), T + FVector(S * 158, S * 30, 1560), 6, TEXT("Amber")); }
    // the gallery, open over the chimney between the buttresses
    const float G = 1760.f;
    Shape(T + FVector(0, -53, G - 11), FVector(440, 334, 22), TEXT("StoneFine"), true);                                   // behind the slot
    for (const float S : {-1.f, 1.f}) Shape(T + FVector(S * 137.5f, 167, G - 11), FVector(165, 106, 22), TEXT("StoneFine"), true);   // either side of it
    for (const float S : {-1.f, 1.f})
    {
        for (float Y = -200; Y <= 210; Y += 41) Shape(T + FVector(S * 212, Y, G + 14), FVector(9, 9, 28), TEXT("StoneFine")); Shape(T + FVector(S * 212, 5, G + 32), FVector(16, 440, 8), TEXT("StoneFine"), true); Shape(T + FVector(S * 212, 5, G + 14), FVector(8, 440, 28), TEXT("Dark"), true, FRotator::ZeroRotator, nullptr, true);
        Shape(T + FVector(S * 159.5f, 212, G + 16), FVector(106, 14, 34), TEXT("StoneFine"), true);
    }
    Shape(T + FVector(0, -212, G + 16), FVector(424, 14, 34), TEXT("StoneFine"), true);
    // the bell stage: a core with rungs up its west side, and the open bell floor
    const float F = WardData::BellFloor;
    Shape(T + FVector(0, 0, (G + F) * .5f - 12), FVector(230, 230, F - G - 24), TEXT("StoneFine"), true);
    Shape(T + FVector(0, 0, F - 12), FVector(262, 262, 24), TEXT("StoneFine"), true);
    for (float Z = G + 18; Z < F + 4; Z += 19) Shape(T + FVector(-141, 0, Z), FVector(3, 40, 3), TEXT("Metal"));
    for (const float S : {-20.f, 20.f}) Shape(T + FVector(-141, S, (G + F) * .5f + 14), FVector(4, 4, F - G + 28), TEXT("Dark"));
    { FChuckClimbable L; L.Foot = T + FVector(-131 - 26, 0, G); L.TopZ = F; L.Out = FVector(-1, 0, 0); L.HalfWidth = 26; L.Lip = T + FVector(-131, 0, F); AddChuckClimbable(L); }
    for (const float X : {-1.f, 1.f}) for (const float Y : {-1.f, 1.f}) Shape(T + FVector(X * 108, Y * 108, F + 150), FVector(34, 34, 300), TEXT("StoneFine"), true);
    for (const FVector& O : {FVector(1, 0, 0), FVector(0, 1, 0), FVector(0, -1, 0)}) Shape(T + O * 118.f + FVector(0, 0, F + 13), O.GetAbs() * 12.f + FVector(O.Y ? 190 : 0, O.X ? 190 : 0, 26), TEXT("StoneFine"), true);
    Shape(T + FVector(0, 0, F + 308), FVector(290, 290, 20), TEXT("StoneFine"), true);
    Beam(T + FVector(-122, 0, F + 289), T + FVector(122, 0, F + 289), 18, TEXT("Wood")); Shape(T + FVector(0, 0, F + 266), FVector(12, 12, 34), TEXT("Dark"));
    Shape(T + FVector(0, 0, F + 212), FVector(74, 74, 86), TEXT("Amber"), true, FRotator::ZeroRotator, Cone); Shape(T + FVector(0, 0, F + 176), FVector(84, 84, 16), TEXT("Amber"), true, FRotator::ZeroRotator, Cylinder); Shape(T + FVector(0, 0, F + 160), FVector(14), TEXT("Dark"), false, FRotator::ZeroRotator, Sphere);
    // the spire: eight narrowing courses under a point
    for (int32 I = 0; I < 9; ++I) Shape(T + FVector(0, 0, F + 336 + I * 46), FVector(286 - I * 29, 286 - I * 29, 48), TEXT("Roof"), true);
    Shape(T + FVector(0, 0, F + 336 + 9 * 46 + 30), FVector(30, 30, 110), TEXT("Roof"), true, FRotator::ZeroRotator, Cone); Flag(T + FVector(0, 0, F + 830), 130);
}

// ---- the mage's tower on the terrace: round, a stone ledge winding up it with two breaks to leap, a ring under its hat
void FWard::MageTower()
{
    const FVector T = WardData::MageTower; const float R0 = 190.f, H = 1900.f, Slope = 19.f; const float Ring = WardData::MageRing - T.Z;
    Shape(T + FVector(0, 0, H * .5f), FVector(R0 * 2, R0 * 2, H), TEXT("StoneFine"), true, FRotator::ZeroRotator, Cylinder);
    Shape(T + FVector(0, 0, 30), FVector(R0 * 2 + 40, R0 * 2 + 40, 60), TEXT("StoneFine"), false, FRotator::ZeroRotator, Cylinder);
    const float Rm = R0 + 38.f, Wide = 84.f, StepDeg = 10.f, Along = Rm * FMath::DegreesToRadians(StepDeg), Up = Along * FMath::Tan(FMath::DegreesToRadians(Slope));
    const int32 N = FMath::CeilToInt(Ring / Up);
    int32 Gap1 = N * 2 / 5, Gap2 = N * 3 / 4;
    for (int32 I = 0; I < N; ++I)
    {
        const float Deg = 60.f + (I + .5f) * StepDeg, A = FMath::DegreesToRadians(Deg), Z = (I + .5f) * Up;
        const FVector P = T + FVector(FMath::Cos(A) * Rm, FMath::Sin(A) * Rm, Z);
        if (I == Gap1 || I == Gap1 + 1 || I == Gap2 || I == Gap2 + 1) { if (I == Gap1 || I == Gap2) Shape(T + FVector(FMath::Cos(A - .1f) * (R0 + 8), FMath::Sin(A - .1f) * (R0 + 8), Z - 26), FVector(20, 26, 22), TEXT("StoneFine"), false, FRotator(0, Deg - 5, 8)); continue; }   // broken away: 80 cm to leap
        const FRotator Tilt = (FQuat(FRotator(0, Deg + 90.f, 0)) * FQuat(FRotator(Slope, 0, 0))).Rotator();
        Shape(P - Tilt.RotateVector(FVector::UpVector) * 8.f, FVector(Along / FMath::Cos(FMath::DegreesToRadians(Slope)) * 1.2f, Wide, 16), TEXT("StoneFine"), true, Tilt);
        if (I % 2 == 0 && I >= 12) Beam(T + FVector(FMath::Cos(A) * (R0 - 3), FMath::Sin(A) * (R0 - 3), Z - 62), P + FVector(FMath::Cos(A) * 26, FMath::Sin(A) * 26, -18), 14, TEXT("StoneFine"));
        if (I % 7 == 4)
        {
            const FRotator R(0, Deg, 0); const FVector W = T + FVector(FMath::Cos(A), FMath::Sin(A), 0) * (R0 + 1.f) + FVector(0, 0, Z + 120);
            Shape(W, FVector(8, 52, 92), TEXT("StoneFine"), false, R); Shape(W + R.RotateVector(FVector(3, 0, 0)), FVector(5, 38, 78), TEXT("Glass"), false, R); Shape(W + R.RotateVector(FVector(5, 0, 0)), FVector(4, 3, 78), TEXT("Dark"), false, R);
        }
    }
    // the ring he comes out on, open where the ledge arrives
    const float EndDeg = 60.f + N * StepDeg;
    for (int32 I = 0; I < 36; ++I)
    {
        const float Deg = EndDeg + I * 10.f + 5.f, A = FMath::DegreesToRadians(Deg); const FRotator R(0, Deg, 0); const FVector D(FMath::Cos(A), FMath::Sin(A), 0);
        if (I < 27) { Shape(T + D * (R0 + 46) + FVector(0, 0, Ring - 9), FVector(112, 60, 18), TEXT("StoneFine"), true, R); Shape(T + D * (R0 + 96) + FVector(0, 0, Ring + 14), FVector(10, 56, 28), TEXT("StoneFine"), true, R); if (I % 3 == 1) Bloom(T + D * (R0 + 88) + FVector(0, 0, Ring + 4), D, .6f); }
        if (I % 6 == 0) { Shape(T + D * (R0 + 1) + FVector(0, 0, Ring + 92), FVector(8, 70, 120), TEXT("StoneFine"), false, R); Shape(T + D * (R0 + 4) + FVector(0, 0, Ring + 92), FVector(6, 54, 104), TEXT("Glass"), false, R); }
    }
    // the hat: a tall slate cone with a kink, and a star
    Shape(T + FVector(0, 0, H + 6), FVector(R0 * 2 + 90, R0 * 2 + 90, 22), TEXT("Wood"), true, FRotator::ZeroRotator, Cylinder);
    Shape(T + FVector(0, 0, H + 190), FVector(R0 * 2 + 110, R0 * 2 + 110, 360), TEXT("Roof"), true, FRotator::ZeroRotator, Cone);
    Shape(T + FVector(22, 0, H + 400), FVector(120, 120, 330), TEXT("Roof"), true, FRotator(-9, 0, 0), Cone);
    for (int32 I = 0; I < 4; ++I) Shape(T + FVector(49, 0, H + 590), FVector(6, 62, 9), TEXT("Amber"), false, FRotator(0, 0, I * 45));
}

// ---- the upper terrace, a man's height up: a garden, the guild house and an arcade
void FWard::Terrace()
{
    const float Z = WardData::TerraceZ;
    Shape(FVector(-1655, -6620, Z * .5f), FVector(1290, 1980, Z), TEXT("StoneFine"), true);   // X -2300..-1010, Y -7610..-5630
    Shape(FVector(-1004, -6620, Z - 6), FVector(26, 1990, 18), TEXT("StoneFine"), true);
    // steps down to the square (what he walks on is a smooth slope under them)
    for (const float Y : {-6900.f})
    {
        for (int32 I = 0; I < 10; ++I) Shape(FVector(-1010 + 11 + I * 22, Y, (Z - I * 15) * .5f), FVector(24, 420, Z - I * 15), TEXT("StoneFine"));
        const float L = FMath::Sqrt(220.f * 220.f + Z * Z), Deg = FMath::RadiansToDegrees(FMath::Atan2(Z, 220.f)); const FRotator R(-Deg, 0, 0);
        Shape(FVector(-900, Y, Z * .5f) - R.RotateVector(FVector(0, 0, 9)) + FVector(0, 0, 3), FVector(L + 8, 420, 18), TEXT("Dark"), true, R, nullptr, true);
        for (const float S : {-1.f, 1.f}) { Shape(FVector(-900, Y + S * 226, 84), FVector(240, 32, 168), TEXT("StoneFine"), true); Prop(TEXT("SM_WdPotLeaf"), FVector(-800, Y + S * 226, 168), 40 * S, .8f, true); }
    }
    // balustrade along its edge, broken at the steps
    for (float Y = -7590; Y < -5640; Y += 33) { if (Y > -7130 && Y < -6670) continue; Shape(FVector(-1014, Y, Z + 17), FVector(10, 10, 34), TEXT("StoneFine"), false, FRotator::ZeroRotator, Cylinder); }
    for (const FVector2D& S : {FVector2D(-7600, -7130), FVector2D(-6670, -5640)}) { Shape(FVector(-1014, (S.X + S.Y) * .5f, Z + 38), FVector(20, S.Y - S.X, 9), TEXT("StoneFine"), true); Shape(FVector(-1014, (S.X + S.Y) * .5f, Z + 17), FVector(8, S.Y - S.X, 34), TEXT("Dark"), true, FRotator::ZeroRotator, nullptr, true); }
    House({-2280.f, -1760.f, -7560.f, -6780.f, 920.f, TEXT("White"), TEXT("Roof"), false, East | South, East, nullptr, TEXT("Rose"), Z, true});
    House({-2280.f, -1790.f, -6420.f, -5660.f, 700.f, TEXT("Sage"), TEXT("RoofTile"), false, East | North, East, nullptr, TEXT("Blue"), Z, true});
    // the arcade on the north side: columns under a flat roof he can run along
    for (float X = -1710; X <= -1030; X += 112) { Shape(FVector(X, -7470, Z + 120), FVector(26, 26, 240), TEXT("StoneFine"), true, FRotator::ZeroRotator, Cylinder); Shape(FVector(X, -7470, Z + 10), FVector(40, 40, 20), TEXT("StoneFine"), true); Shape(FVector(X, -7470, Z + 236), FVector(42, 42, 16), TEXT("StoneFine"), true); }
    Shape(FVector(-1365, -7535, Z + 255), FVector(780, 186, 26), TEXT("StoneFine"), true); Shape(FVector(-1365, -7600, Z + 120), FVector(780, 26, 240), TEXT("Rose"), true);
    for (float X = -1700; X < -1040; X += 130) Bloom(FVector(X, -7452, Z + 268), FVector(0, 1, 0), 1.2f);
    // the garden: hedged beds round a tree, benches, pots
    for (const FVector& P : {FVector(-1510, -7080, Z), FVector(-1480, -6540, Z)}) Tree(P, P.Y < -6800 ? .42f : .36f, P.Y * .37f);
    for (const FVector& P : {FVector(-1200, -7270, 0), FVector(-1200, -6480, 0)})
    {
        for (const float S : {-1.f, 1.f}) { Shape(P + FVector(0, S * 74, Z + 26), FVector(230, 26, 52), TEXT("VistaFoliage"), true); Shape(P + FVector(S * 115, 0, Z + 26), FVector(26, 174, 52), TEXT("VistaFoliage"), true); }
        Shape(P + FVector(0, 0, Z + 8), FVector(204, 122, 16), TEXT("VistaFoliage")); for (int32 I = 0; I < 6; ++I) Bloom(P + FVector(-64 + (I % 3) * 64, I < 3 ? -30 : 30, Z + 16), FVector(0, I < 3 ? -1 : 1, 0), .9f);
    }
    Prop(TEXT("SM_WdBench"), FVector(-1660, -6700, Z), 0); Prop(TEXT("SM_WdBench"), FVector(-1330, -6720, Z), 180);
    for (const FVector& P : {FVector(-1735, -7000, Z), FVector(-1735, -7300, Z), FVector(-1765, -5900, Z), FVector(-1765, -6170, Z)}) Prop(TEXT("SM_WdPotTree"), P, P.Y, 1.25f);
}

// ---- the walls round it, their shut gates, and what can't be seen
void FWard::Edges()
{
    using namespace WardData;
    Wall(FVector(X0 - 35, Y1, 0), FVector(X0 - 35, Y0, 0), 620, 70); Wall(FVector(X0, Y0 - 35, 0), FVector(X1, Y0 - 35, 0), 620, 70);
    Wall(FVector(X0, Y1 + 35, 0), FVector(-1415, Y1 + 35, 0), 460, 70);                                   // west of the plaza's own wall
    Shape(FVector(X1 + 25, (Y0 + Y1) * .5f, -140), FVector(50, Y1 - Y0 + 70, 380), TEXT("StoneFine"), true);     // over the sea: a parapet to look over
    Shape(FVector(X1 + 25, (Y0 + Y1) * .5f, 54), FVector(66, Y1 - Y0 + 70, 12), TEXT("StoneFine"), true);
    for (float Y = Y0 + 60; Y < Y1; Y += 420) Shape(FVector(X1 + 58, Y, -150), FVector(60, 90, 360), TEXT("StoneFine"));
    Turret(FVector(X0 - 30, Y0 - 30, 0), 300, 860); Turret(FVector(X1 + 10, Y0 - 30, -200), 300, 960); Turret(FVector(X0 - 30, -5576, 0), 0.f + 220, 760);
    for (const float X : {785.f, 1175.f}) Turret(FVector(X, Y0 - 20, 0), 190, 820);
    ShutGate(FVector(980, Y0, 0), FVector(0, 1, 0), 200, 330);        // the north gate, at the end of the street past the bell tower
    ShutGate(FVector(X0, -5576, 0), FVector(1, 0, 0), 92, 230);       // a postern at the end of the bakers' lane
    const float Top = 6000;
    Unseen(FVector(X0 - 40, (Y0 + Y1) * .5f, Top * .5f), FVector(80, Y1 - Y0 + 200, Top)); Unseen(FVector((X0 + X1) * .5f, Y0 - 40, Top * .5f), FVector(X1 - X0 + 200, 80, Top)); Unseen(FVector(X1 + 45, (Y0 + Y1) * .5f, Top * .5f - 300), FVector(40, Y1 - Y0 + 100, Top + 600));
    Unseen(FVector(-1850, Y1 + 35, Top * .5f), FVector(980, 70, Top));      // the docks' own roofs west of the plaza never led here
    if (!bOpen) Unseen(FVector(200, -4380, Top * .5f), FVector(3320, 74, Top));
}

void FWard::Build()
{
    using namespace WardData;
    // the ground: paving over everything, a paler carriageway and gutters down the middle of the street
    Shape(FVector((X0 + X1) * .5f, (Y0 + Y1) * .5f + 10, -150), FVector(X1 - X0 + 60, Y1 - Y0 + 40, 300), TEXT("StoneFine"), true);
    for (const float S : {-1.f, 1.f}) Shape(FVector(260 + S * 128, -5320, .6f), FVector(16, 1800, 2), TEXT("Stone"));
    Shape(FVector(150, -6950, .8f), FVector(760, 760, 2), TEXT("Stone"), false, FRotator::ZeroRotator, Cylinder); Shape(FVector(150, -6950, 1.4f), FVector(700, 700, 2), TEXT("StoneFine"), false, FRotator::ZeroRotator, Cylinder);

    // ---- Gate Street, east side, and the Sea Terrace behind it
    House({510, 900, -4900, -4425, 700, TEXT("Cream"), TEXT("RoofTile"), false, West | East, West, TEXT("INN"), TEXT("Rose"), 0, true});
    House({510, 900, -5430, -5010, 480, TEXT("Rose"), TEXT("Roof"), true, West | East, West, TEXT("CANDLES"), TEXT("Sage")});
    House({510, 900, -6080, -5545, 700, TEXT("Blue"), TEXT("Roof"), false, West | East | North, West, TEXT("BOOKS"), TEXT("White"), 0, true});
    House({1015, 1385, -4900, -4425, 480, TEXT("White"), TEXT("Roof"), true, West | East, East, nullptr, TEXT("Blue")});
    House({1015, 1385, -5430, -5010, 480, TEXT("Ochre"), TEXT("Shingle"), true, West | East, East, nullptr, TEXT("Rose")});
    House({1015, 1385, -6080, -5545, 480, TEXT("Sage"), TEXT("RoofTile"), true, West | East | North, East, nullptr, TEXT("White")});
    // ---- the square's east side
    House({1015, 1385, -6760, -6190, 700, TEXT("Rose"), TEXT("RoofTile"), false, West | East, West, TEXT("TAILOR"), TEXT("Blue"), 0, true});
    House({1015, 1385, -7340, -6875, 480, TEXT("Cream"), TEXT("Roof"), true, West | East, West, TEXT("POTTER"), TEXT("Sage")});
    House({1115, 1395, -8020, -7450, 700, TEXT("Blue"), TEXT("Shingle"), false, West | East, West, nullptr, TEXT("Ochre"), 0, true});
    House({1115, 1395, -8700, -8130, 480, TEXT("White"), TEXT("RoofTile"), false, West | East, West, nullptr, TEXT("Rose")});
    // ---- Gate Street's west side; Lantern Row behind it, two unbroken walls 120 cm apart
    House({-370, 10, -4950, -4425, 700, TEXT("White"), TEXT("Roof"), false, East, East, TEXT("APOTHECARY"), TEXT("Sage"), 0, true});
    House({-370, 10, -5510, -4950, 700, TEXT("Ochre"), TEXT("RoofTile"), false, East | North, East, TEXT("TOYS"), TEXT("Blue"), 0, true});
    House({-370, 10, -6100, -5630, 480, TEXT("Cream"), TEXT("RoofTile"), true, East | North, East, TEXT("BAKERY"), TEXT("Rose")});
    House({-870, -490, -4960, -4425, 700, TEXT("Sage"), TEXT("Shingle"), false, 0, 0});
    House({-870, -490, -5510, -4960, 700, TEXT("Rose"), TEXT("Roof"), false, North, North, nullptr, TEXT("White"), 0, true});
    House({-880, -570, -6100, -5630, 480, TEXT("Blue"), TEXT("Roof"), true, North, North, nullptr, TEXT("Cream")});
    for (int32 I = 0; I < 8; ++I) { const bool bEast = I % 2 == 0 || I == 7; RingLamp(FVector(bEast ? -370 : -490, -4590 - I * 130.f, I == 7 ? 622 : I % 3 == 1 ? 656 : 650), FVector(bEast ? -1 : 1, 0, 0)); }
    // the walkway they end over, high between the houses by the wall: from it the alley's own two walls lead on up
    Shape(FVector(-430, -4535, 454), FVector(119, 210, 12), TEXT("WoodLight"), true); for (const float Y : {-4630.f, -4535.f, -4440.f}) Beam(FVector(-490, Y, 443), FVector(-370, Y, 443), 11, TEXT("Wood"));
    // ---- the western rows
    House({-1580, -990, -4950, -4425, 700, TEXT("Cream"), TEXT("Roof"), true, North, North, nullptr, TEXT("Blue")});
    House({-1580, -990, -5510, -5060, 920, TEXT("Rose"), TEXT("RoofTile"), true, North | South, North, TEXT("WEAVERS"), TEXT("Sage"), 0, true});
    House({-2280, -1700, -4980, -4425, 480, TEXT("Ochre"), TEXT("Shingle"), true, East, East, nullptr, TEXT("Sage")});
    House({-2280, -1700, -5480, -5090, 700, TEXT("Blue"), TEXT("Roof"), true, North, North, nullptr, TEXT("White")});
    // ---- the square's north side, west of the hall
    House({-1000, -420, -8300, -7720, 700, TEXT("Ochre"), TEXT("Roof"), true, East | South, South, TEXT("HATTER"), TEXT("Blue"), 0, true});
    House({-2280, -1120, -8850, -7730, 700, TEXT("Cream"), TEXT("Roof"), false, East | South, 0, nullptr, TEXT("Rose"), 0, true});
    House({-1000, 340, -8880, -8580, 480, TEXT("Sage"), TEXT("RoofTile"), true, South, South, nullptr, TEXT("White")});

    // ---- an arch over Gate Street, house to house
    for (const float Y : {-5262.f, -5138.f}) { Shape(FVector(260, Y, 466), FVector(500, 14, 34), TEXT("StoneFine"), true); for (float X = 90; X < 500; X += 115) Bloom(FVector(X, Y + (Y < -5200 ? -9 : 9), 486), FVector(0, Y < -5200 ? -1 : 1, 0), 1.1f); }
    Shape(FVector(260, -5200, 430), FVector(500, 138, 40), TEXT("StoneFine"), true);
    for (int32 I = 0; I < 21; ++I) { const float A = PI * (I + .5f) / 21; const float X = 260 - FMath::Cos(A) * 246, Under = 262 + 142 * FMath::Sin(A); Shape(FVector(X, -5200, (Under + 418) * .5f + 6), FVector(40, 118, 418 - Under), TEXT("StoneFine"), true); }
    for (int32 I = 0; I < 17; ++I)
    {   // (the wedges turned to the curve, the keystone proud)
        const auto On = [](float T) { const float A = PI * T; return FVector(260 - FMath::Cos(A) * 250, -5200, 256 + 142 * FMath::Sin(A)); }; const FVector P0 = On(I / 17.f), P1 = On((I + 1) / 17.f), D = P1 - P0;
        Shape((P0 + P1) * .5f + FVector(0, 0, 5), FVector(D.Size() + 2, I == 8 ? 144 : I % 2 ? 132 : 128, I == 8 ? 46 : 30), TEXT("StoneFine"), true, D.Rotation());
    }
    Shape(FVector(260, -5130, 440), FVector(54, 6, 62), TEXT("Blue")); Shape(FVector(260, -5126, 440), FVector(26, 4, 26), TEXT("Amber"), false, FRotator(45, 0, 0));

    // ---- the square: a statue, trees, stalls, lamps, benches
    const FVector Q(150, -6950, 0);
    Shape(Q + FVector(0, 0, 14), FVector(330, 330, 28), TEXT("StoneFine"), true, FRotator::ZeroRotator, Cylinder); Shape(Q + FVector(0, 0, 40), FVector(250, 250, 26), TEXT("StoneFine"), true, FRotator::ZeroRotator, Cylinder);
    Shape(Q + FVector(0, 0, 110), FVector(150, 150, 124), TEXT("StoneFine"), true); Shape(Q + FVector(0, 0, 178), FVector(176, 176, 16), TEXT("StoneFine"), true); Prop(TEXT("SM_WdStatue"), Q + FVector(0, 0, 186), 90, 1.15f);
    for (int32 I = 0; I < 8; ++I) { const float A = I * PI / 4 + .39f; Bloom(Q + FVector(FMath::Cos(A) * 108, FMath::Sin(A) * 108, 52), FVector(FMath::Cos(A), FMath::Sin(A), 0), .95f); }
    Tree(FVector(-560, -6480, 0), .46f, 20); Tree(FVector(800, -6480, 0), .4f, 140); Tree(FVector(-560, -7420, 0), .4f, 250);
    Stall(FVector(-250, -6430, 0), 180, FColor(150, 40, 34), 0); Stall(FVector(80, -6420, 0), 176, FColor(196, 172, 120), 1); Stall(FVector(420, -6440, 0), 186, FColor(36, 74, 110), 2);
    Stall(FVector(-300, -7500, 0), 8, FColor(60, 96, 52), 3); Stall(FVector(80, -7510, 0), -4, FColor(168, 122, 48), 1);
    for (const FVector& P : {FVector(-420, -6700, 0), FVector(720, -6700, 0), FVector(-420, -7200, 0), FVector(720, -7200, 0), FVector(-30, -4700, 0) + FVector(65, 0, 0), FVector(485, -5480, 0), FVector(35, -5745, 0), FVector(485, -6150, 0), FVector(860, -7720, 0), FVector(1080, -8420, 0)}) StreetLamp(P);
    Prop(TEXT("SM_WdBench"), FVector(-330, -6950, 0), -90); Prop(TEXT("SM_WdBench"), FVector(630, -6950, 0), 90); Prop(TEXT("SM_WdBench"), FVector(150, -7420, 0), 0);
    Prop(TEXT("SM_WdBench"), FVector(1412, -5487, 0), -90); Prop(TEXT("SM_WdBench"), FVector(1430, -7100, 0), -90);
    for (const FVector& P : {FVector(480, -4990, 0), FVector(480, -5480, 0) + FVector(0, 0, 0), FVector(40, -4990, 0), FVector(988, -6830, 0), FVector(988, -7390, 0), FVector(-1050, -7680, 0), FVector(-360, -7690, 0)}) Prop(TEXT("SM_WdPotTree"), P, P.X * 1.7f, 1.1f);
    for (const FVector& P : {FVector(1430, -4660, 0), FVector(1430, -5810, 0), FVector(1430, -6480, 0), FVector(1430, -7740, 0)}) { Prop(TEXT("SM_WdPlanter"), P, 90); Bloom(P + FVector(0, 0, 38), FVector(1, 0, 0), 1.2f); Bloom(P + FVector(0, 0, 38), FVector(-1, 0, 0), 1.1f); }
    // barrels, crates and buckets where goods come in: his first steps up
    const TCHAR* Props = TEXT("/Game/Art/Props");
    for (const FVector& P : {FVector(950, -4960, 0), FVector(958, -4960, 87) + FVector(0, 0, 500), FVector(470, -4940, 0), FVector(45, -5470, 0), FVector(1080, -7395, 0), FVector(-380, -7800, 0)}) if (P.Z < 200) Prop(TEXT("SM_WdWineBarrel"), P, P.X);
    // ---- Bobert's alley, behind the bakery: a dead end, its crates and the washing over it
    Shape(FVector(-470, -6085, 150), FVector(200, 30, 300), TEXT("StoneFine"), true); Shape(FVector(-470, -6085, 306), FVector(212, 44, 14), TEXT("StoneFine"), true);
    for (const FVector& P : {FVector(-540, -6035, 0), FVector(-538, -6030, 46), FVector(-405, -6040, 0)}) Prop(TEXT("SM_DockCrate"), P, P.X * 3, 1.f, true, 0, true, Props);
    Prop(TEXT("SM_WdBucket"), FVector(-543, -5790, 0), 0); Prop(TEXT("SM_WdBasket"), FVector(-545, -5735, 0), 20, 1.2f);
    for (const float Y : {-5690.f})
    {
        const FVector A(-570, Y, 462), B(-370, Y - 14, 456); FVector Prev = A;
        for (int32 I = 1; I <= 12; ++I) { const FVector Next = FMath::Lerp(A, B, I / 12.f) - FVector(0, 0, 16 * FMath::Sin(PI * I / 12.f)); Beam(Prev, Next, 1, TEXT("Wood")); Prev = Next; }
        for (int32 I = 0; I < 3; ++I) for (int32 K = 0; K < 5; ++K) Shape(FMath::Lerp(A, B, .25f + I * .25f) - FVector(0, 0, 15 + 30 + I * 5) + FVector((K - 2) * 9, (K % 2) * 3, 0), FVector(10, 2, 60 + I * 10), I == 1 ? TEXT("Blue") : I ? TEXT("Cream") : TEXT("White"));
    }
    BellHall(); MageTower(); Terrace(); Edges();
}
}

void BuildDockQuarter(UWorld* World)
{
    FWard W; W.World = World; W.bOpen = IsWaterdeepReturn(World);
    { FActorSpawnParameters Named; Named.Name = TEXT("CastleWard"); Named.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested; W.Owner = World->SpawnActor<AActor>(Named); } W.Owner->Tags.Add(TEXT("CastleWard")); W.Root = NewObject<USceneComponent>(W.Owner); W.Owner->SetRootComponent(W.Root); W.Root->RegisterComponent();
    W.Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); W.Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    W.Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone")); W.Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    WardAwnings = World->SpawnActor<ACityAwnings>(CityOrigin(), FRotator::ZeroRotator);
    if (auto* A = WardAwnings.Get()) { A->Tags.Add(TEXT("CastleWard")); A->SetMaterial(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"))); }
    W.Build();
    if (W.bOpen) World->SpawnActor<AWardAmbience>();   // (2026-12-30) its voices, its bell
    int32 Boxes = 0; for (const auto& B : W.Batches) if (B.Value) Boxes += B.Value->GetInstanceCount();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_WARD_BUILT open=%d batches=%d instances=%d flowers=%d awnings=%d"), W.bOpen, W.Batches.Num(), Boxes, W.Flowers, WardAwnings.IsValid() ? WardAwnings->GetAwnings().Num() : 0);
}
