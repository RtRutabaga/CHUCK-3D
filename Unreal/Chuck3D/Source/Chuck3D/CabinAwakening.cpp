// The cabin's activation (Claude, 2026-12-15): CabinAwakening.h has the user's words and the plan of it.
#include "CabinAwakening.h"
#include "CabinAwakenedBeat.h"
#include "CabinKit.h"
#include "CabinSetting.h"
#include "DesertSetting.h"
#include "ChuckCharacter.h"
#include "DockGameMode.h"
#include "DockNPC.h"
#include "FeyMesh.h"
#include "Async/Async.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundWave.h"

namespace
{
    using namespace Cabin;
    constexpr float CellSize = 200.f, LayerLow = 50.f, LayerHigh = 235.f, Gap = 3.f;
    TWeakObjectPtr<ACabinAwakening>& Current() { static TWeakObjectPtr<ACabinAwakening> A; return A; }
    // the two projectors (the user's photographs of them): the white sphere on the little table by the couch, the black dome on the
    // TV's shelf; their lenses, in the plan
    const FVector ProjSphere(30.f, 279.f, 59.f), ProjDome(578.f, 282.f, 151.f);
    float Smooth(float A, float B, float X) { return FMath::SmoothStep(A, B, X); }
    // the ring's spacing, centre to centre, as the song goes: closer at first, wide while he is light, then quick and tight
    // (2026-12-16) the walls start one at a time, then the ceiling: left, right, front, rear, the ceiling
    constexpr float WallStarts[] = {22.f, 29.f, 36.f, 43.f, 49.f};
    float Spacing(float T) { return FMath::Lerp(FMath::Lerp(FMath::Lerp(250.f, 272.f, Smooth(ACabinAwakening::GapAt - 2.f, ACabinAwakening::GapAt + 2.f, T)), 330.f, Smooth(117.f, 120.f, T) * (1.f - Smooth(129.f, 132.f, T))), 286.f, Smooth(130.f, 134.f, T)); }
    FVector A2L(const FVector& G) { return FVector(G.Y, G.X, G.Z); }   // the grown cabin frame to the actors' own axes (CabinWorld)
    struct FV { FVector P, N, Tx; FVector2D UV; FLinearColor C; };
    FV Mix(const FV& A, const FV& B, float T) { return {FMath::Lerp(A.P, B.P, T), FMath::Lerp(A.N, B.N, T), FMath::Lerp(A.Tx, B.Tx, T), FMath::Lerp(A.UV, B.UV, T), FMath::Lerp(A.C, B.C, T)}; }
    // what of In lies on one side of the plane P[Axis] = V
    void Clip(const TArray<FV>& In, int32 Axis, float V, bool bAbove, TArray<FV>& Out)
    {
        Out.Reset(); const int32 N = In.Num();
        for (int32 I = 0; I < N; ++I)
        {
            const FV& A = In[I]; const FV& B = In[(I + 1) % N]; const float Da = (A.P[Axis] - V) * (bAbove ? 1.f : -1.f), Db = (B.P[Axis] - V) * (bAbove ? 1.f : -1.f);
            if (Da >= 0.f) Out.Add(A);
            if ((Da >= 0.f) != (Db >= 0.f)) Out.Add(Mix(A, B, Da / (Da - Db)));
        }
    }
}

void CabinProjectors(FMapSurf& S)
{
    using namespace CabinKit;
    const FColor White = CK(KPaint, .78f, .78f, .8f), Black = CK(KPaint, .018f, .018f, .02f), Lens = CK(KGlow, .2f, .14f, .9f), Lens2 = CK(KGlow, .25f, .7f, .4f);
    // the white sphere on its round foot, its lens tipped up toward the ceiling
    Rod(S, ProjSphere, ProjSphere + FVector(0, 0, 3.5f), 6.5f, 5.8f, White, 24);
    Puff(S, ProjSphere + FVector(0, 0, 11.f), FVector(7.6f, 7.6f, 7.6f), White, 2.f, FQuat::Identity, 28, 16);
    Puff(S, ProjSphere + FVector(2.5f, 0, 17.4f), FVector(2.8f, 2.8f, .9f), Lens, 2.f, FQuat(FVector(0, 1, 0), .35f), 18, 8);
    // the black dome
    Puff(S, ProjDome + FVector(0, 0, 2.f), FVector(10.f, 10.f, 6.5f), Black, 2.4f, FQuat::Identity, 28, 14);
    Puff(S, ProjDome + FVector(0, 0, 8.2f), FVector(3.2f, 3.2f, 1.f), Lens2, 2.f, FQuat::Identity, 18, 8);
}

ACabinAwakening::ACabinAwakening()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ACabinAwakening* ACabinAwakening::Get(const UWorld* World)
{
    if (Current().IsValid() && Current()->GetWorld() == World) return Current().Get();
    for (TActorIterator<ACabinAwakening> It(const_cast<UWorld*>(World)); It; ++It) { Current() = *It; return *It; }
    return nullptr;
}

ACabinAwakening* ACabinAwakening::Spawn(ACabinSetting* Cabin)
{
    if (ACabinAwakening* A = Get(Cabin->GetWorld())) return A;
    FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ACabinAwakening* A = Cabin->GetWorld()->SpawnActor<ACabinAwakening>(Cabin->GetActorLocation(), Cabin->GetActorRotation(), P);
    if (A) { A->Cabin = Cabin; Current() = A; }
    return A;
}

ACabinAwakening* ACabinAwakening::Active() { return Current().Get(); }

FVector ACabinAwakening::PortalLocal() { return FVector(484.f, 478.f, 91.f + 62.f); }

void ACabinAwakening::Arm()
{
    State = EState::Armed; UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_ARMED"));
    CutRoom();
}

// The room into pieces: every triangle of the house's meshes inside its grown footprint, cut along a 2 m grid and three heights
// (the floor, the furniture and walls, the roof), a piece per cell and material. On a worker; the meshes are made from it later.
void ACabinAwakening::CutRoom()
{
    if (bCutting || bCutReady || !Cabin.IsValid()) return;
    bCutting = true;
    const FVector G0 = CabinGrow::Grow(FVector(-80.f, -120.f, 0.f)), G1 = CabinGrow::Grow(FVector(690.f, 1180.f, 0.f));
    GrowMin = FVector2D(G0.X - 40.f, G0.Y - 40.f); GrowMax = FVector2D(G1.X + 40.f, G1.Y + 40.f);
    NX = FMath::CeilToInt((GrowMax.X - GrowMin.X) / CellSize); NY = FMath::CeilToInt((GrowMax.Y - GrowMin.Y) / CellSize);
    struct FSrc { TArray<FProcMeshVertex> V; TArray<uint32> I; int32 Mat; FTransform X; };   // (Mat: the material's index, | 1 << 20 for the house's shell)
    TArray<FSrc> Src; CutMaterials.Reset();
    TArray<UProceduralMeshComponent*> Meshes; Cabin->GetComponents(Meshes);
    for (UProceduralMeshComponent* M : Meshes)
    {
        const FString Name = M->GetName(); if (Name.Contains(TEXT("Ground")) || Name.Contains(TEXT("Astral")) || Name.Contains(TEXT("Sky")) || !M->IsVisible()) continue;
        for (int32 S = 0; S < M->GetNumSections(); ++S)
        {
            const FProcMeshSection* Sec = M->GetProcMeshSection(S); if (!Sec || !Sec->bSectionVisible || !Sec->ProcIndexBuffer.Num()) continue;
            FSrc& F = Src.AddDefaulted_GetRef(); F.V = Sec->ProcVertexBuffer; F.I = Sec->ProcIndexBuffer; F.X = M->GetRelativeTransform();
            F.Mat = CutMaterials.AddUnique(M->GetMaterial(S)) | (Name.StartsWith(TEXT("CabinShell")) ? 1 << 20 : 0);
        }
    }
    const FVector2D Mn = GrowMin; const int32 Nx = NX, Ny = NY;
    TSharedPtr<FCut, ESPMode::ThreadSafe> Out = MakeShared<FCut, ESPMode::ThreadSafe>(); Cut = Out;
    TWeakObjectPtr<ACabinAwakening> Self(this);
    Async(EAsyncExecution::ThreadPool, [Src = MoveTemp(Src), Out, Mn, Nx, Ny, Self]()
    {
        auto Key = [](int32 X, int32 Y, int32 Z) { return (Z * 64 + Y) * 64 + X; };
        auto Layer = [](float Z) { return Z < LayerLow ? 0 : Z < LayerHigh ? 1 : 2; };
        auto CellX = [&](float Gx) { return FMath::Clamp(FMath::FloorToInt((Gx - Mn.X) / CellSize), 0, Nx - 1); };   // along the grown X (the actors' Y)
        auto CellY = [&](float Gy) { return FMath::Clamp(FMath::FloorToInt((Gy - Mn.Y) / CellSize), 0, Ny - 1); };
        auto Pivot = [&](int32 X, int32 Y) { return FVector(Mn.Y + (Y + .5f) * CellSize, Mn.X + (X + .5f) * CellSize, 0.f); };   // in the actors' axes
        auto Add = [&](int32 K, int32 Mat, const FV& V, const FVector& Pv) -> int32
        {
            FBucket& B = Out->Cells.FindOrAdd(K).FindOrAdd(Mat);
            B.V.Add(V.P - Pv); B.N.Add(V.N.GetSafeNormal()); B.UV.Add(V.UV); B.C.Add(V.C.ToFColor(false)); B.Tan.Add(FProcMeshTangent(V.Tx.GetSafeNormal(), false));
            return B.V.Num() - 1;
        };
        TArray<FV> Poly, A, Bp, Cc;
        for (const FSrc& F : Src)
        {
            TMap<int64, int32> Remap;
            auto Vx = [&](uint32 I) { const FProcMeshVertex& P = F.V[I]; return FV{F.X.TransformPosition(P.Position), F.X.TransformVectorNoScale(P.Normal), F.X.TransformVectorNoScale(P.Tangent.TangentX), P.UV0, FLinearColor(P.Color.R / 255.f, P.Color.G / 255.f, P.Color.B / 255.f, P.Color.A / 255.f)}; };
            for (int32 T = 0; T + 2 < F.I.Num(); T += 3)
            {
                const FV P0 = Vx(F.I[T]), P1 = Vx(F.I[T + 1]), P2 = Vx(F.I[T + 2]);
                const FVector Ce = (P0.P + P1.P + P2.P) / 3.f;
                if (Ce.Y < Mn.X || Ce.Y > Mn.X + Nx * CellSize || Ce.X < Mn.Y || Ce.X > Mn.Y + Ny * CellSize || Ce.Z < -260.f) continue;
                const FVector Nf = FVector::CrossProduct(P1.P - P0.P, P2.P - P0.P); const float Area = Nf.Size() * .5f;
                if (FMath::Abs(Nf.Z) > .85f * Nf.Size() && FMath::Abs(Ce.Z) < 25.f) { Out->Floor.FindOrAdd(Key(CellX(Ce.Y), CellY(Ce.X), 0)) += Area; }
                const float MinGx = FMath::Min3(P0.P.Y, P1.P.Y, P2.P.Y), MaxGx = FMath::Max3(P0.P.Y, P1.P.Y, P2.P.Y), MinGy = FMath::Min3(P0.P.X, P1.P.X, P2.P.X), MaxGy = FMath::Max3(P0.P.X, P1.P.X, P2.P.X);
                const float MinZ = FMath::Min3(P0.P.Z, P1.P.Z, P2.P.Z), MaxZ = FMath::Max3(P0.P.Z, P1.P.Z, P2.P.Z);
                const int32 X0 = CellX(MinGx), X1 = CellX(MaxGx), Y0 = CellY(MinGy), Y1 = CellY(MaxGy), Z0 = Layer(MinZ), Z1 = Layer(MaxZ);
                if (X0 == X1 && Y0 == Y1 && Z0 == Z1)
                {
                    const int32 K = Key(X0, Y0, Z0); const FVector Pv = Pivot(X0, Y0); int32 Ix[3];
                    for (int32 J = 0; J < 3; ++J)
                    {
                        const int64 Rk = (int64(K) << 32) | (int64(F.Mat) << 26) | int64(F.I[T + J]);
                        if (const int32* Found = Remap.Find(Rk)) Ix[J] = *Found; else Ix[J] = Remap.Add(Rk, Add(K, F.Mat, J == 0 ? P0 : J == 1 ? P1 : P2, Pv));
                    }
                    Out->Cells[K][F.Mat].T.Append({Ix[0], Ix[1], Ix[2]});
                    continue;
                }
                const float Zb[] = {-1e7f, LayerLow, LayerHigh, 1e7f};
                Poly = {P0, P1, P2};
                for (int32 X = X0; X <= X1; ++X)
                {
                    A = Poly; if (X > X0) { Clip(A, 1, Mn.X + X * CellSize, true, Bp); A = Bp; } if (X < X1) { Clip(A, 1, Mn.X + (X + 1) * CellSize, false, Bp); A = Bp; } if (A.Num() < 3) continue;
                    for (int32 Y = Y0; Y <= Y1; ++Y)
                    {
                        Bp = A; if (Y > Y0) { Clip(Bp, 0, Mn.Y + Y * CellSize, true, Cc); Bp = Cc; } if (Y < Y1) { Clip(Bp, 0, Mn.Y + (Y + 1) * CellSize, false, Cc); Bp = Cc; } if (Bp.Num() < 3) continue;
                        for (int32 Z = Z0; Z <= Z1; ++Z)
                        {
                            TArray<FV> Q = Bp, R; if (Z > Z0) { Clip(Q, 2, Zb[Z], true, R); Q = R; } if (Z < Z1) { Clip(Q, 2, Zb[Z + 1], false, R); Q = R; } if (Q.Num() < 3) continue;
                            const int32 K = Key(X, Y, Z); const FVector Pv = Pivot(X, Y); const int32 First = Add(K, F.Mat, Q[0], Pv);
                            int32 Prev = Add(K, F.Mat, Q[1], Pv);
                            for (int32 I = 2; I < Q.Num(); ++I) { const int32 Cur = Add(K, F.Mat, Q[I], Pv); Out->Cells[K][F.Mat].T.Append({First, Prev, Cur}); Prev = Cur; }
                        }
                    }
                }
            }
        }
        AsyncTask(ENamedThreads::GameThread, [Self]() { if (Self.IsValid()) { Self->bCutReady = true; Self->bCutting = false; UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_CUT cells=%d"), Self->Cut.IsValid() ? Self->Cut->Cells.Num() : -1); } });
    });
}

// The pieces made from the cut, a few a frame, hidden until the drop. Floor cells inside the house become the ring's tiles,
// each with a slab to stand on at the floor's height; the rest only look.
void ACabinAwakening::MakeShards()
{
    if (!bCutReady || !Cut.IsValid()) return;
    if (!MakeOrder.Num() && !Shards.Num()) { for (const auto& C : Cut->Cells) MakeOrder.Add(C.Key); MakeOrder.Sort(); }
    FRandomStream R(1215 + NextMake);
    const FVector H0 = CabinGrow::Grow(FVector(0.f, 0.f, 0.f)), H1 = CabinGrow::Grow(FVector(Cabin::W, Cabin::End, 0.f));
    for (int32 Made = 0; Made < 6 && NextMake < MakeOrder.Num(); ++Made, ++NextMake)
    {
        const int32 K = MakeOrder[NextMake]; const int32 X = K % 64, Y = (K / 64) % 64, Z = K / 4096;
        const FVector Pv(GrowMin.Y + (Y + .5f) * CellSize, GrowMin.X + (X + .5f) * CellSize, 0.f);
        auto* M = NewObject<UProceduralMeshComponent>(this); M->SetupAttachment(RootComponent); M->SetMobility(EComponentMobility::Movable); M->bUseAsyncCooking = true; M->RegisterComponent();
        int32 Sec = 0; uint64 ShellSecs = 0;
        for (auto& B : Cut->Cells[K])
        {
            const int32 Mi = B.Key & 0xFFFFF; M->CreateMeshSection(Sec, B.Value.V, B.Value.T, B.Value.N, B.Value.UV, B.Value.C, B.Value.Tan, false); M->SetMaterial(Sec, CutMaterials.IsValidIndex(Mi) ? CutMaterials[Mi] : nullptr);
            if ((B.Key >> 20) && Sec < 64) ShellSecs |= uint64(1) << Sec; ++Sec;
        }
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->bNeverDistanceCull = true; M->SetRelativeLocation(Pv); M->SetVisibility(false);
        FShard S; S.Mesh = M; S.Home = Pv; S.Layer = Z; S.ShellSecs = ShellSecs;
        const float* Fl = Cut->Floor.Find(K); const float Gx = Pv.Y, Gy = Pv.X;
        const bool bHouse = Gx > H0.X - 30.f && Gx < H1.X + 30.f && Gy > H0.Y - 30.f && Gy < H1.Y + 30.f;
        // (2026-12-16) its wall, if it is a piece of one (the column of cells each wall runs through), or of the ceiling
        if (ShellSecs && Z == 2 && bHouse) S.Wall = 4;
        else if (ShellSecs && Z == 1)
        {
            const float Fg = CabinGrow::Grow(FVector(0.f, Cabin::Front, 0.f)).Y, Rg = CabinGrow::Grow(FVector(0.f, Cabin::Rear, 0.f)).Y, Eg = H1.Y;
            const float D[] = {FMath::Abs(Gx - static_cast<float>(H0.X)), FMath::Abs(Gx - static_cast<float>(H1.X)), FMath::Abs(Gy - Fg), FMath::Min(FMath::Abs(Gy - Rg), FMath::Abs(Gy - Eg))};
            int32 Best = 0; for (int32 I = 1; I < 4; ++I) if (D[I] < D[Best]) Best = I;
            const bool bAlong = Best < 2 ? (Gy > Fg - 60.f && Gy < Eg + 60.f) : (Gx > H0.X - 60.f && Gx < H1.X + 60.f);
            if (D[Best] <= CellSize * .5f + 1.f && bAlong) { S.Wall = Best; S.Along = Best < 2 ? Gy : Gx; }
        }
        if (Z == 0 && Fl && *Fl > 9000.f && bHouse)
        {
            S.Tile = 0;   // (ordered round the ring when the drop comes)
            auto* B = NewObject<UBoxComponent>(this); B->SetupAttachment(M); B->SetBoxExtent(FVector(CellSize * .495f, CellSize * .495f, 12.f)); B->SetRelativeLocation(FVector(0, 0, -12.f));
            B->SetCollisionProfileName(TEXT("BlockAll")); B->SetCollisionEnabled(ECollisionEnabled::NoCollision); B->SetCanEverAffectNavigation(false); B->RegisterComponent(); S.Step = B;
        }
        // where it goes while it orbits: out beyond the ring, the higher pieces further and higher; its own tumble
        const float Base = Z == 0 ? 1750.f : Z == 1 ? 2100.f : 3000.f;
        S.Radius = Base + R.FRandRange(0.f, Z == 2 ? 1300.f : 900.f); S.Height = Z == 0 ? R.FRandRange(-600.f, 150.f) : Z == 1 ? R.FRandRange(-250.f, 750.f) : R.FRandRange(450.f, 1800.f);
        S.Phase = FMath::Atan2(Pv.X - (H0.Y + H1.Y) * .5f, Pv.Y - (H0.X + H1.X) * .5f) + R.FRandRange(-.4f, .4f); S.Dir = R.FRand() < .55f ? 1.f : -1.f;
        S.Spin = R.FRandRange(.3f, 1.4f) * (R.FRand() < .5f ? -1.f : 1.f); S.Axis = R.GetUnitVector(); S.Delay = Z == 2 ? R.FRandRange(0.f, 1.5f) : Z == 1 ? R.FRandRange(1.f, 5.f) : R.FRandRange(3.f, 7.f); S.Back = R.FRandRange(0.f, 4.f);
        Shards.Add(S);
    }
    if (NextMake >= MakeOrder.Num() && MakeOrder.Num() && Course.Num() == 0)
    {
        // the ring's order: round the house's middle
        const FVector2D Mid((H0.Y + H1.Y) * .5f, (H0.X + H1.X) * .5f);
        TArray<TPair<float, int32>> Round; for (int32 I = 0; I < Shards.Num(); ++I) if (Shards[I].Tile >= 0) Round.Add({FMath::Atan2(Shards[I].Home.Y - Mid.Y, Shards[I].Home.X - Mid.X), I});
        Round.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
        for (int32 K = 0; K < Round.Num(); ++K) { Course.Add(Round[K].Value); Shards[Round[K].Value].Tile = K; CourseAngle.Add(Round[0].Key + UE_TWO_PI * K / Round.Num()); }
        Cut.Reset();   // (the meshes hold it now)
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_SHARDS shards=%d tiles=%d"), Shards.Num(), Course.Num());
    }
}

void ACabinAwakening::BuildExtras()
{
    if (Sea) return;
    ACabinSetting* C = Cabin.Get();
    UMaterialInterface* Depth = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_AstralDepth.M_AstralDepth"));
    auto Mesh = [&](const TCHAR* Name, FMapSurf& S, UMaterialInterface* Mat)
    {
        auto* M = NewObject<UProceduralMeshComponent>(this, FName(Name)); M->SetupAttachment(RootComponent); M->RegisterComponent();
        M->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); M->SetMaterial(0, Mat); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->bNeverDistanceCull = true; M->SetVisibility(false);
        return M;
    };
    // the Astral sea under it all (the pieces drift over it)
    {
        FMapSurf S; const FVector Mid = A2L(CabinGrow::Grow(FVector(305.f, 488.f, 0.f))); constexpr int32 Ring = 64; const int32 Hub = S.Vert(Mid + FVector(0, 0, -900.f), FVector::UpVector, FVector2D(0, 0), FColor::White);
        for (int32 I = 0; I <= Ring; ++I) { const float A = UE_TWO_PI * I / Ring; S.Vert(Mid + FVector(FMath::Cos(A) * 12000.f, FMath::Sin(A) * 12000.f, -900.f), FVector::UpVector, FVector2D(FMath::Cos(A) * 60.f, FMath::Sin(A) * 60.f), FColor::White); }
        for (int32 I = 0; I < Ring; ++I) S.TriFacing(Hub, Hub + 1 + I, Hub + 2 + I, FVector::UpVector);
        Sea = Mesh(TEXT("AwakenSea"), S, Depth);
    }
    // the doorways onto the Astral: a veil in each, facing the room
    for (int32 D = 0; D < 2; ++D)
    {
        FMapSurf S; const float X0 = D ? 315.f : 257.f, X1 = D ? 397.f : 343.f, Y = D ? Rear + 3.f : Front - 3.f; const FVector In(0, D ? -1.f : 1.f, 0);
        auto P = [&](float X, float Z) { return A2L(CabinGrow::Grow(FVector(X, Y, Z))); };
        const int32 A = S.Vert(P(X0, 0.f), A2L(In), FVector2D(0, 0), FColor::White), B = S.Vert(P(X1, 0.f), A2L(In), FVector2D(1, 0), FColor::White), Cc = S.Vert(P(X1, 204.f), A2L(In), FVector2D(1, 1), FColor::White), Dd = S.Vert(P(X0, 204.f), A2L(In), FVector2D(0, 1), FColor::White);
        S.TriFacing(A, B, Cc, A2L(In)); S.TriFacing(A, Cc, Dd, A2L(In));
        DoorVeils.Add(Mesh(D ? TEXT("AwakenRearVeil") : TEXT("AwakenFrontVeil"), S, Depth));
    }
    // the portal over the map: a disc standing across the counter, facing along it
    {
        FMapSurf S; const FVector Cn = A2L(CabinGrow::Grow(PortalLocal())); const FVector U = A2L(FVector(0, 1, 0)), Up(0, 0, 1), Nn = A2L(FVector(1, 0, 0)); constexpr int32 Ring = 48; constexpr float Rd = 68.f;
        const int32 Hub = S.Vert(FVector::ZeroVector, Nn, FVector2D(.5f, .5f), FColor::White);
        for (int32 I = 0; I <= Ring; ++I) { const float A = UE_TWO_PI * I / Ring; S.Vert((U * FMath::Cos(A) + Up * FMath::Sin(A)) * Rd * 1.25f, Nn, FVector2D(.5f + .5f * FMath::Cos(A), .5f + .5f * FMath::Sin(A)), FColor::White); }
        for (int32 I = 0; I < Ring; ++I) S.TriFacing(Hub, Hub + 1 + I, Hub + 2 + I, Nn);
        if (UMaterialInterface* Pm = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Cabin/M_CabinPortal.M_CabinPortal"))) PortalMat = UMaterialInstanceDynamic::Create(Pm, this);
        if (PortalMat) PortalMat->SetScalarParameterValue(TEXT("Open"), 0.f);
        Portal = Mesh(TEXT("AwakenPortal"), S, PortalMat); if (Portal) Portal->SetRelativeLocation(Cn);   // built round its middle: it turns to face the eye (a sling ring's disc never seen edge-on)
        PortalLight = NewObject<UPointLightComponent>(this); PortalLight->SetupAttachment(RootComponent); PortalLight->SetRelativeLocation(Cn); PortalLight->SetMobility(EComponentMobility::Movable);
        PortalLight->SetIntensityUnits(ELightUnits::Candelas); PortalLight->SetIntensity(0.f); PortalLight->SetAttenuationRadius(420.f); PortalLight->SetCastShadows(false); PortalLight->RegisterComponent();
    }
    // the projectors' own coloured spill
    for (int32 I = 0; I < 2; ++I)
    {
        auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetRelativeLocation(A2L(CabinGrow::Grow((I ? ProjDome : ProjSphere) + FVector(0, 0, 25.f)))); L->SetMobility(EComponentMobility::Movable);
        L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f); L->SetAttenuationRadius(650.f); L->SetSourceRadius(20.f); L->SetCastShadows(false); L->SetLightColor(I ? FLinearColor(.25f, 1.f, .45f) : FLinearColor(.35f, .2f, 1.f)); L->RegisterComponent();
        ShowLights.Add(L);
    }
    // the mirror fold over the picture
    Fold = NewObject<UPostProcessComponent>(this); Fold->SetupAttachment(RootComponent); Fold->bUnbound = true; Fold->Priority = 20.f; Fold->RegisterComponent();
    if (UMaterialInterface* Mm = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Cabin/M_CabinMirror.M_CabinMirror"))) Fold->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Mm));
    ShowMpc = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Art/Cabin/MPC_CabinShow.MPC_CabinShow"));
    if (C && (!Depth || !PortalMat || !ShowMpc)) UE_LOG(LogTemp, Warning, TEXT("CHUCK_CABIN_AWAKEN_MISSING depth=%d portal=%d mpc=%d"), Depth != nullptr, PortalMat != nullptr, ShowMpc != nullptr);
}

void ACabinAwakening::Begin(float At)
{
    ACabinSetting* C = Cabin.Get(); if (!C || State == EState::Running) return;
    if (!bCutReady && !bCutting) CutRoom();
    State = EState::Running; Song = At; bBroken = bHome = false; bFrontClear = false; WaveStart = -1.f; Wave = 0.f; RingSpin = Orbit = 0.f; LockTile = -1;
    BuildExtras();
    if (!LampBase.Num()) for (UPointLightComponent* L : C->Lamps) LampBase.Add(L ? L->Intensity : 0.f);
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADockGameMode>()) { Mode->FadeOutMusic(1.f); Mode->HoldMusic(CabinAwakenedBeat::Length - At + 4.f); }
    if (auto* Wave2 = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SW_CabinAwakened.SW_CabinAwakened")))
    {
        Music = UGameplayStatics::CreateSound2D(GetWorld(), Wave2, .75f, 1.f, 0.f, nullptr, false, true); if (Music) { Music->Play(At); }
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_BEGIN at=%.1f cut=%d shards=%d"), At, bCutReady, Shards.Num());
}

void ACabinAwakening::SkipTo(float T)
{
    if (State != EState::Running) return;
    Song = T; if (Music) Music->Play(T);
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADockGameMode>()) Mode->HoldMusic(CabinAwakenedBeat::Length - T + 4.f);   // (the cabin's own track back when this one ends)
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_SKIP to=%.1f"), T);
}

FVector ACabinAwakening::TileWorld(int32 K) const
{
    if (!Course.Num()) return GetActorLocation();
    return GetActorTransform().TransformPosition(TilePose(((K % Course.Num()) + Course.Num()) % Course.Num()).GetLocation());
}

void ACabinAwakening::Doors(bool bAstral)
{
    for (UProceduralMeshComponent* V : DoorVeils) if (V) V->SetVisibility(bAstral);
}

FTransform ACabinAwakening::TilePose(int32 K) const
{
    const FShard& S = Shards[Course[K]]; const int32 N = Course.Num();
    const FVector H0 = CabinGrow::Grow(FVector(0.f, 0.f, 0.f)), H1 = CabinGrow::Grow(FVector(Cabin::W, Cabin::End, 0.f)); const FVector Mid((H0.Y + H1.Y) * .5f, (H0.X + H1.X) * .5f, 0.f);
    const float T = Song, Theta = CourseAngle[K] + RingSpin, R = Spacing(T) * N / UE_TWO_PI;
    float Z = 70.f * FMath::Sin(T * .21f) + 28.f * FMath::Sin(UE_TWO_PI * 2.f * K / N - T * .55f);
    FVector Shake = FVector::ZeroVector;
    if (WaveStart >= 0.f && !(K == LockTile && IsShowOnly()))   // (his own tile held out of it while it is only a show)
    {
        const float D = FMath::Fmod(K - Wave + 4.f * N, float(N));
        if (D < Gap) { const float P = 1.f - D / Gap; Z -= 1700.f * (Smooth(0.f, .28f, P) - Smooth(.72f, 1.f, P)); }
        else if (D < Gap + 1.3f) { const float A = (Gap + 1.3f - D) / 1.3f; Shake = FVector(FMath::Sin(T * 61.f + K) , FMath::Cos(T * 53.f + K), FMath::Sin(T * 47.f)) * 7.f * A; }
    }
    const float B = Song >= 118.f && Song < 130.f ? FMath::Exp(-CabinAwakenedBeat::SinceHit(Song) * 9.f) : 0.f;   // (a shudder on each of the stutter's hits)
    const FVector Ring = Mid + FVector(FMath::Cos(Theta) * R, FMath::Sin(Theta) * R, Z) + Shake + FVector(0, 0, B * 10.f);
    const float U = Smooth(DropAt, DropAt + 6.5f, T) * (1.f - Smooth(HomeAt, WholeAt - .7f, T));
    const FQuat Q = FQuat::Slerp(FQuat::Identity, FQuat(FVector::UpVector, Theta - CourseAngle[K]), U);
    return FTransform(Q, FMath::Lerp(S.Home, Ring, U));
}

// (2026-12-16) A wall's pieces in the mirror-dimension manner: neighbours sliding past each other along it, rising and falling,
// turning in the wall's own plane, folding out from it and back, pushed out on the track's hits; the ceiling turning over the
// room with a ripple running out through it. Strength from its start (WallStarts), back to nothing as the pieces fly home.
FTransform ACabinAwakening::WallPose(const FShard& S) const
{
    if (S.Wall < 0) return FTransform(S.Home);
    const float T = Song, Start = WallStarts[S.Wall], Age = T - Start;
    const float A = Smooth(Start, Start + 6.f, T) * (1.f - Smooth(HomeAt, WholeAt - 1.f, T)); if (A <= 0.f) return FTransform(S.Home);
    const float Hit = FMath::Exp(-CabinAwakenedBeat::SinceHit(T) * 8.f);
    const FVector H0 = CabinGrow::Grow(FVector(0.f, 0.f, 0.f)), H1 = CabinGrow::Grow(FVector(Cabin::W, Cabin::End, 0.f)); const FVector Mid((H0.Y + H1.Y) * .5f, (H0.X + H1.X) * .5f, 0.f);
    if (S.Wall == 4)
    {
        const float R = static_cast<float>(FVector::Dist2D(S.Home, Mid)), Ang = A * FMath::DegreesToRadians(14.f) * FMath::Sin(.21f * Age) + A * .05f * Age * .1f;
        const FQuat Q(FVector::UpVector, Ang);
        return FTransform(Q, Mid + Q.RotateVector(S.Home - Mid) + FVector(0.f, 0.f, A * (32.f * FMath::Sin(.9f * Age - R / 150.f) + 14.f * Hit)));
    }
    // the wall's own axes, in the actors' frame (A2L: the grown X is the actors' Y): along it, and out of the house
    const FVector Along = S.Wall < 2 ? FVector(1.f, 0.f, 0.f) : FVector(0.f, 1.f, 0.f);
    const FVector Out = S.Wall == 0 ? FVector(0.f, -1.f, 0.f) : S.Wall == 1 ? FVector(0.f, 1.f, 0.f) : S.Wall == 2 ? FVector(-1.f, 0.f, 0.f) : FVector(1.f, 0.f, 0.f);
    const float U = S.Along / 100.f, Par = (FMath::FloorToInt(S.Along / CellSize) % 2) ? 1.f : -1.f;
    const FVector Offset = Along * (A * 55.f * Par * FMath::Sin(.55f * Age + U * .3f)) + FVector(0.f, 0.f, A * 35.f * FMath::Sin(.42f * Age + U * .9f + Par))
        + Out * (A * (26.f + 20.f * FMath::Sin(.37f * Age + U * .6f) + 12.f * Hit));
    const FQuat Q = FQuat(Out, A * FMath::DegreesToRadians(22.f) * FMath::Sin(.33f * Age + U * .7f)) * FQuat(Along, A * FMath::DegreesToRadians(18.f) * FMath::Sin(.29f * Age + U * .5f + 1.f));
    const FVector C(0.f, 0.f, 142.f);   // (turned about its own middle, not the floor under it)
    return FTransform(Q, S.Home + C - Q.RotateVector(C) + Offset);
}

int32 ACabinAwakening::GetWallsMoving() const
{
    if (State != EState::Running || !bSwapped) return 0;
    int32 N = 0; for (const float At : WallStarts) N += Song >= At; return N;
}

void ACabinAwakening::Swap()
{
    ACabinSetting* C = Cabin.Get(); if (bSwapped || !C) return;
    bSwapped = true;
    TArray<UProceduralMeshComponent*> Meshes; C->GetComponents(Meshes);
    for (UProceduralMeshComponent* M : Meshes) if (M->IsVisible() && M->GetName().StartsWith(TEXT("CabinShell"))) { M->SetVisibility(false); Swapped.Add(M); }   // (their collision stays: the walls still stop him)
    int32 Shown = 0;
    for (FShard& S : Shards)
    {
        if (!S.ShellSecs) continue; ++Shown; S.Mesh->SetVisibility(true);
        for (int32 I = 0; I < S.Mesh->GetNumSections(); ++I) S.Mesh->SetMeshSectionVisible(I, I < 64 && (S.ShellSecs >> I) & 1);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_WALLS hidden=%d pieces=%d"), Swapped.Num(), Shown);
}

void ACabinAwakening::Unswap()
{
    if (!bSwapped) return;
    bSwapped = false;
    for (UPrimitiveComponent* P : Swapped) if (P) P->SetVisibility(true);
    Swapped.Reset();
    for (FShard& S : Shards) { for (int32 I = 0; I < S.Mesh->GetNumSections(); ++I) S.Mesh->SetMeshSectionVisible(I, true); S.Mesh->SetRelativeTransform(FTransform(S.Home)); S.Mesh->SetVisibility(false); }
}

FTransform ACabinAwakening::ShardPose(const FShard& S) const
{
    const FVector H0 = CabinGrow::Grow(FVector(0.f, 0.f, 0.f)), H1 = CabinGrow::Grow(FVector(Cabin::W, Cabin::End, 0.f)); const FVector Mid((H0.Y + H1.Y) * .5f, (H0.X + H1.X) * .5f, 0.f);
    const float T = Song, Build = Smooth(131.f, 170.f, T) * (1.f - Smooth(174.f, 178.f, T));
    const float A = S.Phase + Orbit * S.Dir * (S.Layer == 2 ? .7f : 1.f), R = S.Radius * (1.f - .38f * Build);
    const float Z = S.Height + 140.f * FMath::Sin(T * .3f + S.Phase * 3.f) + Build * 420.f * FMath::Sin(A * 2.f + T * .4f);
    FVector Glitch = FVector::ZeroVector;
    if (T >= 118.f && T < 130.f) { const float Hit = FMath::Exp(-CabinAwakenedBeat::SinceHit(T) * 10.f); const int32 Seed = int32(T * 10.f) * 131 + int32(S.Phase * 1000.f); FRandomStream G(Seed); Glitch = G.GetUnitVector() * 40.f * Hit; }
    const FVector Dream = Mid + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, Z) + Glitch;
    const float U = Smooth(DropAt + S.Delay, DropAt + S.Delay + 7.f, T) * (1.f - Smooth(HomeAt + S.Back, WholeAt - .7f, T));
    const FTransform Base = WallPose(S);   // (a wall's piece leaves from where its wall had taken it)
    const FQuat Q = FQuat::Slerp(Base.GetRotation(), FQuat(S.Axis, Orbit * S.Spin * 2.2f), U);
    return FTransform(Q, FMath::Lerp(Base.GetLocation(), Dream, U));
}

int32 ACabinAwakening::TileUnder(const FVector& World) const
{
    const FVector L = GetActorTransform().InverseTransformPosition(World); int32 Best = -1; float Bd = 1e9f;
    for (int32 K = 0; K < Course.Num(); ++K) { const FVector P = Shards[Course[K]].Mesh->GetRelativeLocation(); const float D = FVector::Dist2D(P, L); if (D < Bd && FMath::Abs(L.Z - P.Z) < 200.f) { Bd = D; Best = K; } }
    return Bd < CellSize ? Best : -1;
}

bool ACabinAwakening::SafeSpot(FVector& World) const
{
    if (State != EState::Running) return false;
    if (IsDreaming() && Course.Num())
    {
        const int32 N = Course.Num(); const int32 K = IsShowOnly() && LockTile >= 0 ? LockTile : WaveStart >= 0.f ? (FMath::FloorToInt(Wave + Gap) + 3) % N : 0;
        World = GetActorTransform().TransformPosition(TilePose(K).GetLocation() + FVector(0, 0, 60.f)); return true;
    }
    World = CabinWorld(FVector(305.f, 400.f, 40.f)); return true;
}

void ACabinAwakening::Break()
{
    ACabinSetting* C = Cabin.Get(); if (!C || bBroken) return;
    bBroken = true;
    Unswap();   // (the shell shown again for a moment, so that it is hidden and given back with everything else)
    TArray<UPrimitiveComponent*> Prims; C->GetComponents(Prims);
    // everything goes, the invisible blockers too (the porch's, the yard's, the trunks'): nothing of the house left to stand on in the Astral
    for (UPrimitiveComponent* P : Prims) if ((P->IsVisible() || P->GetCollisionEnabled() != ECollisionEnabled::NoCollision) && !P->GetName().Contains(TEXT("Sky")))
    { Hidden.Add(P); HiddenCollision.Add(P->GetCollisionEnabled()); HiddenShown.Add(P->IsVisible()); P->SetVisibility(false); P->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
    for (FShard& S : Shards) { S.Mesh->SetVisibility(true); S.Mesh->SetRelativeTransform(ShardPose(S)); if (S.Step) S.Step->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); }
    C->ShowEntities(false);   // (2026-12-16, the user: the Entities seen until the full drop)
    Doors(false); if (Sea) Sea->SetVisibility(true);
    // the Entities ride their seats' pieces
    for (ADockNPC* N : C->GetEntityList())
    {
        if (!N) continue; const FVector L = GetActorTransform().InverseTransformPosition(N->GetActorLocation()); int32 Best = -1; float Bd = 1e9f;
        for (int32 I = 0; I < Shards.Num(); ++I) if (Shards[I].Layer == 1 && Shards[I].Tile < 0) { const float D = FVector::Dist2D(Shards[I].Home, L); if (D < Bd) { Bd = D; Best = I; } }
        if (Best >= 0) { FRider R; R.Npc = N; R.Shard = Best; R.Original = N->GetActorTransform(); R.Local = R.Original.GetRelativeTransform(FTransform(Shards[Best].Home) * GetActorTransform()); Riders.Add(R); }
    }
    if (auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        Chuck->MoveIgnoreActorRemove(C);
        // standing on the floor as it breaks: onto the middle part of his own tile (within the flash), never left on a seam between two
        const int32 K = TileUnder(Chuck->GetActorLocation());
        if (K >= 0 && Chuck->GetCharacterMovement()->IsMovingOnGround())
        {
            const FVector Pv = Shards[Course[K]].Mesh->GetRelativeLocation(), L = GetActorTransform().InverseTransformPosition(Chuck->GetActorLocation());
            const float Lim = CellSize * .3f; const FVector To(Pv.X + FMath::Clamp(L.X - Pv.X, -Lim, Lim), Pv.Y + FMath::Clamp(L.Y - Pv.Y, -Lim, Lim), L.Z + 3.f);
            if (FVector::Dist2D(To, L) > 1.f) Chuck->SetActorLocation(GetActorTransform().TransformPosition(To), false, nullptr, ETeleportType::TeleportPhysics);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_ON_TILE k=%d moved=%.0f"), K, FVector::Dist2D(To, L));
        }
        else UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_ON_TILE k=%d ground=%d"), K, Chuck->GetCharacterMovement()->IsMovingOnGround());
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_BREAK shards=%d tiles=%d hidden=%d riders=%d"), Shards.Num(), Course.Num(), Hidden.Num(), Riders.Num());
}

void ACabinAwakening::Whole()
{
    ACabinSetting* C = Cabin.Get(); bHome = true;
    Unswap(); if (C) C->ShowEntities(true); LockTile = -1;
    for (FShard& S : Shards) { if (S.Step) S.Step->DestroyComponent(); if (S.Mesh) S.Mesh->DestroyComponent(); }
    Shards.Reset(); Course.Reset(); CourseAngle.Reset(); MakeOrder.Reset(); NextMake = 0; bCutReady = false;
    for (int32 I = 0; I < Hidden.Num(); ++I) if (UPrimitiveComponent* P = Hidden[I]) { P->SetVisibility(!HiddenShown.IsValidIndex(I) || HiddenShown[I]); P->SetCollisionEnabled(HiddenCollision.IsValidIndex(I) ? HiddenCollision[I].GetValue() : ECollisionEnabled::QueryAndPhysics); }
    Hidden.Reset(); HiddenCollision.Reset(); HiddenShown.Reset();
    for (FRider& R : Riders) if (ADockNPC* N = R.Npc.Get()) N->SetActorTransform(R.Original);
    Riders.Reset();
    if (Sea) Sea->SetVisibility(false); Doors(false);
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (Chuck)
    {
        if (C) Chuck->MoveIgnoreActorRemove(C);
        if (bGravity) { Chuck->GetCharacterMovement()->GravityScale = .8f; bGravity = false; }
        // (2026-12-19, the user: he could end the show standing where the shut rooms come back, walled in) put back in the
        // open room when he is out of the house, inside the closed rooms' plan, or the restored house overlaps his capsule
        const FVector L = CabinLocal(Chuck->GetActorLocation());   // (the plan, ungrown)
        const bool bAway = L.Z < -120.f || L.X < -300.f || L.X > 900.f || L.Y < -300.f || L.Y > 1300.f;
        const bool bAlcove = L.X > Cabin::AlcX && L.Y > Cabin::AlcY && L.Y < Cabin::Rear;
        const bool bShut = L.Z < Cabin::PartTop && L.X > -Cabin::Thick && L.X < Cabin::PartX + 25.f && L.Y > Cabin::PartY - 25.f && L.Y < Cabin::End + Cabin::Thick && !bAlcove;
        bool bStuck = false;
        if (UCapsuleComponent* Cap = Chuck->GetCapsuleComponent())
        {
            FCollisionQueryParams Q(SCENE_QUERY_STAT(CabinWhole), false, Chuck);
            bStuck = GetWorld()->OverlapBlockingTestByChannel(Chuck->GetActorLocation(), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius() - 2.f, Cap->GetScaledCapsuleHalfHeight() - 2.f), Q);
        }
        if (bAway || bShut || bStuck) Chuck->ResetAtLocation(CabinWorld(FVector(305.f, 420.f, 45.f)));
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_SAFE away=%d shut=%d stuck=%d plan=(%.0f,%.0f,%.0f)"), bAway, bShut, bStuck, L.X, L.Y, L.Z);
    }
    State = EState::Done; AfterSong = Song;   // (2026-12-19) the looping track's own time from here, for the Entities' nod
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_WHOLE falls=%d"), Falls);
}

void ACabinAwakening::Tick(float Dt)
{
    Super::Tick(Dt);
    ACabinSetting* C = Cabin.Get(); if (!C) return;
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    static float CmdAt = -2.f; if (CmdAt == -2.f) { float V = -1.f; CmdAt = FParse::Value(FCommandLine::Get(), TEXT("ChuckCabinAwakenAt="), V) ? V : -1.f; }
    if (State == EState::Idle && C->GetEntitiesSpoken() == 15) Arm();
    if (State == EState::Idle && CmdAt >= 0.f && GetWorld()->GetTimeSeconds() > 3.f) { Arm(); }
    if (State == EState::Armed || State == EState::Running) for (int32 I = 0; I < (State == EState::Running ? 8 : 1); ++I) MakeShards();
    const FVector L = Chuck ? CabinLocal(Chuck->GetActorLocation()) : FVector::ZeroVector;
    if (State == EState::Armed)
    {
        // in through the front door: out on the porch before its doorway (latched, he crosses its sill over several frames), then inside
        const bool bLevel = L.Z > -30.f && L.Z < 120.f;
        if (CmdAt >= 0.f && bCutReady && NextMake >= MakeOrder.Num()) Begin(CmdAt);
        else if (Chuck && bLevel && L.Y < Cabin::Front - 4.f && L.Y > Cabin::Front - 160.f && L.X > 220.f && L.X < 380.f) bOutFrontDoor = true;
        else if (Chuck && L.Y >= Cabin::Front + Cabin::Thick + 4.f) { if (bOutFrontDoor && bLevel && L.X > 250.f && L.X < 350.f) Begin(0.f); bOutFrontDoor = false; }
        else if (L.Y < Cabin::Front - 160.f || L.X < 200.f || L.X > 400.f) bOutFrontDoor = false;
    }
    if (State == EState::Running) TickDream(Dt);
    if (State == EState::Done && AfterSong >= 0.f) { AfterSong += Dt; if (AfterSong >= SongLength) AfterSong -= SongLength; }
    if (State == EState::Done)
    {
        PortalOpen = FMath::Min(1.f, PortalOpen + Dt / 3.f); const float Pulse = FMath::Exp(-FMath::Max(0.f, GetWorld()->GetTimeSeconds() - PrevPortalSide) * 3.f);
        if (Portal) Portal->SetVisibility(true); if (PortalMat) { PortalMat->SetScalarParameterValue(TEXT("Open"), Smooth(0.f, 1.f, PortalOpen)); PortalMat->SetScalarParameterValue(TEXT("Bright"), 1.6f + 2.5f * Pulse); }
        if (PortalLight) PortalLight->SetIntensity(2.5f * PortalOpen + 6.f * Pulse);
        // walking through it (the desert beyond waits for its plan: for now it lets him through, and says so in the log)
        if (Portal) if (const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
        {
            const FVector To = GetActorTransform().InverseTransformVector(Cam->GetCameraLocation() - GetActorTransform().TransformPosition(Portal->GetRelativeLocation()));
            Portal->SetRelativeRotation(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)) - 90.f, 0.f));   // its face (+Y as built) toward the camera, upright
        }
        // walking into it (the desert beyond waits for its plan: for now it lets him through, and says so in the log)
        static bool bInPortal = false; const FVector Pc = PortalLocal(); const float Dp = FVector::Dist2D(L, Pc);
        const bool bIn = Chuck && PortalOpen > .5f && Dp < 38.f && L.Z > 91.f && L.Z < 91.f + 150.f;
        if (PortalOpen > .2f) ADesertSetting::Ready(GetWorld());   // (2026-12-16) the desert beyond it built a piece a frame while he looks
        if (bIn && !bInPortal) { ++Crossings; PrevPortalSide = GetWorld()->GetTimeSeconds(); UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_PORTAL_ENTER n=%d at=%s"), Crossings, *L.ToCompactString()); bInPortal = true; Chuck->BeginDesertArrival(); return; }   // (2026-12-17: the portal-travel scene, DesertArrival.cpp)
        if (bIn) bInPortal = true; else if (Dp > 75.f) bInPortal = false;
        if (ShowMpc) { UKismetMaterialLibrary::SetScalarParameterValue(this, ShowMpc, TEXT("Show"), 1.f); UKismetMaterialLibrary::SetScalarParameterValue(this, ShowMpc, TEXT("Fold"), 0.f); }
    }
}

void ACabinAwakening::FadeSong(float Seconds) { if (IsValid(Music) && Music->IsPlaying()) Music->FadeOut(Seconds, 0.f); }
bool ACabinAwakening::IsSongPlaying() const { return IsValid(Music) && Music->IsPlaying(); }
void ACabinAwakening::ResumeSong()
{
    if (State == EState::Idle || State == EState::Armed || IsSongPlaying()) return;
    if (!IsValid(Music)) if (auto* Wave2 = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SW_CabinAwakened.SW_CabinAwakened"))) Music = UGameplayStatics::CreateSound2D(GetWorld(), Wave2, .75f, 1.f, 0.f, nullptr, false, false);
    if (IsValid(Music)) { Music->FadeIn(3.f, .75f); AfterSong = 0.f; }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_SONG_BACK"));
}

void ACabinAwakening::TickDream(float Dt)
{
    ACabinSetting* C = Cabin.Get(); auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (Music && Music->IsPlaying()) Song += Dt; else Song += Dt;
    const float T = Song, Loud = CabinAwakenedBeat::LoudAt(T), Hit = FMath::Exp(-CabinAwakenedBeat::SinceHit(T) * 7.f);
    // the lamps down, the projectors on
    const float Lamp = T < WholeAt ? FMath::Lerp(1.f, .06f, Smooth(.5f, 5.f, T)) : .3f;
    for (int32 I = 0; I < C->Lamps.Num() && I < LampBase.Num(); ++I) if (C->Lamps[I]) C->Lamps[I]->SetIntensity(LampBase[I] * Lamp);
    const float Show = Smooth(1.f, 6.f, T), Pulse = FMath::Clamp(Loud * .8f + Hit * .5f, 0.f, 1.5f);
    float FoldV = T < DropAt - .4f ? .22f * Smooth(WallStarts[0], WallStarts[4] + 4.f, T) : T < DropAt + 1.2f ? 1.f - .6f * Smooth(DropAt + .2f, DropAt + 1.2f, T) : .38f;
    if (T >= 117.f && T < 131.f) FoldV = .5f + .35f * Hit; if (T >= 131.f) FoldV = FMath::Lerp(.4f, .95f, Smooth(131.f, 170.f, T)); FoldV *= 1.f - Smooth(174.f, 185.f, T);
    if (ShowMpc)
    {
        UKismetMaterialLibrary::SetScalarParameterValue(this, ShowMpc, TEXT("Show"), Show * (.8f + .35f * Pulse)); UKismetMaterialLibrary::SetScalarParameterValue(this, ShowMpc, TEXT("Fold"), FoldV); UKismetMaterialLibrary::SetScalarParameterValue(this, ShowMpc, TEXT("Pulse"), Pulse);
        UKismetMaterialLibrary::SetVectorParameterValue(this, ShowMpc, TEXT("ProjA"), FLinearColor(A2L(CabinGrow::Grow(ProjSphere + FVector(0, 0, 18.f)))));
        UKismetMaterialLibrary::SetVectorParameterValue(this, ShowMpc, TEXT("ProjB"), FLinearColor(A2L(CabinGrow::Grow(ProjDome + FVector(0, 0, 9.f)))));
    }
    for (int32 I = 0; I < ShowLights.Num(); ++I) if (ShowLights[I]) { ShowLights[I]->SetIntensity(Show * (I ? 4.f : 6.f) * (.75f + .4f * Pulse)); if (I) ShowLights[I]->SetLightColor(FLinearColor(360.f * FMath::Frac(T * .02f), .7f, 1.f).HSVToLinearRGB()); }
    if (Fold) Fold->BlendWeight = FoldV > .001f ? 1.f : 0.f;
    // the doorways: open onto the Astral from the start until the drop; walking into one, he falls
    const bool bVeil = T < DropAt; Doors(bVeil && !bBroken);
    if (Chuck && bVeil)
    {
        const FVector L = CabinLocal(Chuck->GetActorLocation());
        const bool bFront = L.X > 257.f && L.X < 343.f && L.Y > Front - 30.f && L.Y < Front + Thick + 6.f, bRear = L.X > 315.f && L.X < 397.f && L.Y > Rear - Thick - 6.f && L.Y < Rear + 30.f;
        // (2026-12-16) the front door's fall only once he has stepped clear of its sill: he has just come in through it
        if (!bFront) bFrontClear = true;
        if ((bRear || (bFront && bFrontClear)) && L.Z > -30.f && L.Z < 120.f) { Chuck->MoveIgnoreActorAdd(C); UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_DOOR_FALL door=%s"), bFront ? TEXT("front") : TEXT("rear")); }
    }
    static int32 Deaths = -1; if (Chuck) { if (Deaths < 0 || Deaths > Chuck->GetFallDeaths()) Deaths = Chuck->GetFallDeaths(); if (Chuck->GetFallDeaths() > Deaths) { ++Falls; Deaths = Chuck->GetFallDeaths(); Chuck->MoveIgnoreActorRemove(C); UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_FALL n=%d t=%.1f"), Falls, T); } }
    if (T >= DropAt && !bBroken) { if (Course.Num()) Break(); else if (FMath::Fmod(T, 2.f) < Dt) UE_LOG(LogTemp, Warning, TEXT("CHUCK_CABIN_AWAKEN_WAITING cut=%d made=%d/%d"), bCutReady, NextMake, MakeOrder.Num()); }
    // (2026-12-16) before it: the walls one by one, then the ceiling
    if (!bBroken)
    {
        if (T >= WallStarts[0] && !bSwapped && Course.Num()) Swap();
        if (bSwapped) for (const FShard& S : Shards) if (S.Wall >= 0 && T >= WallStarts[S.Wall]) S.Mesh->SetRelativeTransform(WallPose(S));
        return;
    }
    if (T >= HomeAt) C->ShowEntities(true);   // (riding their seats home)
    // the clocks the pieces move by: the ring turning, the orbits, the gap going round
    const float Build = Smooth(131.f, 170.f, T), Still = T >= 118.f && T < 130.f ? 0.f : 1.f;
    RingSpin += Dt * FMath::DegreesToRadians(FMath::Lerp(3.f, 5.5f, Build)) * Still * (T < HomeAt ? 1.f : 0.f);
    Orbit += Dt * FMath::Lerp(T < GapAt ? .05f : .08f, .26f, Build) * Still;
    if (T >= GapAt && WaveStart < 0.f && Course.Num())
    {
        const int32 K = Chuck ? TileUnder(Chuck->GetActorLocation()) : 0; WaveStart = T; Wave = (K >= 0 ? K : 0) + Course.Num() * .5f - Gap;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_GAP from=%.1f his_tile=%d"), Wave, K);
    }
    if (WaveStart >= 0.f) Wave += Dt * (T < 117.f ? .22f : T < 131.f ? 0.f : T < 174.f ? .38f : 0.f);
    // (2026-12-16, the user: the build "impossible to live through", so "just a show") his tile held out of the gap; fallen
    // from it, he is put back on it (no death); the rest of the ring goes on
    if (IsShowOnly() && Chuck && Course.Num())
    {
        const FVector Lc = GetActorTransform().InverseTransformPosition(Chuck->GetActorLocation());
        if (LockTile < 0)
        {
            LockTile = TileUnder(Chuck->GetActorLocation());
            if (LockTile < 0) { float Bd = 1e12f; for (int32 K = 0; K < Course.Num(); ++K) { const float D = static_cast<float>(FVector::DistSquared2D(TilePose(K).GetLocation(), Lc)); if (D < Bd) { Bd = D; LockTile = K; } } }
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_SHOW tile=%d"), LockTile);
        }
        const FVector Tl = TilePose(LockTile).GetLocation();
        if (Lc.Z < Tl.Z - 220.f)
        {
            Chuck->SetActorLocation(GetActorTransform().TransformPosition(Tl + FVector(0.f, 0.f, 70.f)), false, nullptr, ETeleportType::TeleportPhysics); Chuck->GetCharacterMovement()->Velocity = FVector::ZeroVector;
            ++Saves; UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_AWAKEN_CAUGHT n=%d t=%.1f"), Saves, T);
        }
    }
    else if (!IsShowOnly()) LockTile = -1;
    if (T >= 118.f && T < 130.f && Chuck) { Chuck->GetCharacterMovement()->GravityScale = .32f; bGravity = true; }
    else if (bGravity && Chuck) { Chuck->GetCharacterMovement()->GravityScale = .8f; bGravity = false; }
    for (int32 K = 0; K < Course.Num(); ++K) Shards[Course[K]].Mesh->SetRelativeTransform(TilePose(K));
    for (const FShard& S : Shards) if (S.Tile < 0) S.Mesh->SetRelativeTransform(ShardPose(S));
    for (FRider& R : Riders) if (ADockNPC* N = R.Npc.Get()) if (Shards.IsValidIndex(R.Shard)) N->SetActorTransform(R.Local * Shards[R.Shard].Mesh->GetComponentTransform());
    if (T >= WholeAt) Whole();
}
