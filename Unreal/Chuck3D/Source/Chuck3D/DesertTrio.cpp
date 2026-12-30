// Collided Desert, the final trio encounter (Claude, 2026-12-25; DesertTrio.h). The floor and its clock are here; the fight on it is
// the temple's battle on a third site (the second half of this file: ATempleSanctumBattle's desert members).
#include "DesertTrio.h"
#include "DesertMend.h"
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "DesertSiege.h"
#include "FeyMesh.h"
#include "CityDayKit.h"
#include "ChuckCharacter.h"
#include "TempleBeholder.h"
#include "TempleHero.h"
#include "TempleSanctumBattle.h"
#include "TempleSeal.h"
#include "TempleSkeleton.h"
#include "ProceduralMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace DesertTrioData
{
    using namespace Desert;
    using namespace CityDayKit;
    enum EWorldT : int32 { TFrost, TFey, TSand, TCity, THell, TShip, TCastle, TChult, TTemple, TCount };
    constexpr float TrCell = 500.f, TrX0 = 176600.f, TrY0 = -400.f, TrTop = 976.f;   // (4 cm under the last shore, which lies over its first plates)
    // the west front: the first plates go this long after the early beat, a column every so many seconds, five columns
    constexpr float TrWestFrom = 24.f, TrWestEvery = 7.5f; constexpr int32 TrWestColumns = 5;
    const FVector TrRiftAt(187000.f, 2600.f, 900.f);        // (E8's card: DesertEast8.cpp)
    const FVector TrWebAt(182960.f, 2100.f, TrTop + 250.f); constexpr float TrWebR = 205.f;   // the wizard's hold on it, upright at the shelf's edge
    const FVector2D TrHeroAt[3] = {{181560.f, 2560.f}, {182120.f, 2100.f}, {181620.f, 1560.f}};   // fighter, wizard, ranger
    const FVector2D TrReturnAt(180350.f, 2350.f);
    const FVector2D TrSeeds[TCount] = {{179300, 300}, {181000, 4300}, {180100, 2300}, {177700, 3800}, {183500, 700}, {178900, 3700}, {181400, 300}, {177600, 900}, {182300, 2300}};
    FColor TrSkin(int32 W, float X, float Y)
    {
        switch (W) { case TFey: return FColor(0, uint8(110.f + 120.f * Noise(X / 500.f, Y / 500.f)), 0, 255); case TCity: return DayAsphalt; case TCastle: return FColor(255, 255, 255, 128); case TShip: return FColor(255, 255, 255, 232);
            case THell: return FColor(uint8(55 + 120 * Noise(X / 400.f, Y / 330.f)), 125, 70, 255); default: return FColor::White; }
    }
    float TrUv(int32 W) { return W == TFey || W == TChult ? 420.f : W == TCity || W == TCastle || W == TShip || W == TTemple ? 200.f : W == THell ? 400.f : 100.f; }
    FColor TrUnder(int32 W) { switch (W) { case TSand: return FColor(170, 120, 80, 255); case TFrost: return FColor(130, 168, 205, 255); case THell: return FColor(58, 66, 74, 255); case TCity: case TCastle: case TTemple: return FColor(84, 118, 142, 255); default: return FColor(66, 84, 82, 255); } }
    const TCHAR* const TrGround[TCount] = {TEXT("/Game/Art/Desert/M_DesertSnow.M_DesertSnow"), TEXT("/Game/Art/Feywild/M_FeyGround.M_FeyGround"), TEXT("/Game/Art/Desert/M_DesertWindSand.M_DesertWindSand"), TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"),
        TEXT("/Game/Art/Phlegethos/M_PhlegBasalt.M_PhlegBasalt"), TEXT("/Game/Art/Desert/M_DesertCourt.M_DesertCourt"), TEXT("/Game/Art/Desert/M_DesertCourt.M_DesertCourt"), TEXT("/Game/Art/Cutscenes/FallToChult/M_FallGround.M_FallGround"), TEXT("/Game/Art/ChultTemple/M_TempleDungeonStone.M_TempleDungeonStone")};
    const TCHAR* const TrBits[TCount] = {TEXT("/Game/Art/Desert/M_DesertFrost.M_DesertFrost"), nullptr, TEXT("/Game/Art/Desert/M_DesertWeatheredRock.M_DesertWeatheredRock"), TEXT("/Game/Art/Desert/M_DesertPaint.M_DesertPaint"),
        TEXT("/Game/Art/Phlegethos/M_PhlegBasalt.M_PhlegBasalt"), TEXT("/Game/Art/Desert/M_DesertCourt.M_DesertCourt"), TEXT("/Game/Art/Desert/M_DesertCourt.M_DesertCourt"), nullptr, TEXT("/Game/Art/ChultTemple/M_TempleDungeonStone.M_TempleDungeonStone")};
    const TCHAR* const TrRockPath = TEXT("/Game/Art/Desert/M_DesertWeatheredRock.M_DesertWeatheredRock");
    const TCHAR* const TrVeilPath = TEXT("/Game/Art/Materials/M_AstralOilDay.M_AstralOilDay");
    // a grid corner, loosened so the plates are broken slabs, not squares (the floor's own outline more than its inside)
    FVector2D TrNode(int32 I, int32 J)
    {
        const bool bRim = I == 0 || I == ADesertTrio::Nx || J == 0 || J == ADesertTrio::Ny; const float K = bRim ? 190.f : 150.f;
        return FVector2D(TrX0 + I * TrCell + K * (Noise(I * 1.7f + 3.1f, J * 1.3f + 7.7f) - .5f), TrY0 + J * TrCell + K * (Noise(I * 1.1f + 19.f, J * 1.9f + 2.3f) - .5f));
    }
    // the break between two plates, the same whichever of them asks
    FVector2D TrBreak(const FVector2D& A, const FVector2D& B, float T)
    {
        const bool bFlip = A.X + A.Y * .37 > B.X + B.Y * .37; const FVector2D P = bFlip ? B : A, Q = bFlip ? A : B; const float U = bFlip ? 1.f - T : T;
        const FVector2D D = Q - P, N = FVector2D(-D.Y, D.X).GetSafeNormal(), M = FMath::Lerp(P, Q, double(U));
        return M + N * (34.f * FMath::Sin(U * PI) * (Noise(float(M.X) / 130.f, float(M.Y) / 130.f) - .5f) * 2.f);
    }
    constexpr int32 TrEdgeN = 5, TrRimN = TrEdgeN * 4;
    /** A lump of ground hung under an outline: rings drawn in and down to a ragged root (about the origin, its top at Z 0). */
    void TrRoot(FMapSurf& S, TArrayView<const FVector2D> Rim, float Depth, float Seed, const FColor& C)
    {
        const float Share[] = {1.f, .985f, .9f, .62f, .3f, 0.f}, Down[] = {0.f, .07f, .24f, .55f, .82f, 1.f}; const int32 N = Rim.Num(), Nr = UE_ARRAY_COUNT(Share), B = S.V.Num();
        auto At = [&](int32 J, int32 K) { const FVector2D Q = Rim[(K % N + N) % N]; const float A = float(FMath::Atan2(Q.Y, Q.X)), Rag = J > 1 && J + 1 < Nr ? .62f + .7f * Noise(FMath::Cos(A) * 2.f + Seed + J, FMath::Sin(A) * 2.f + J * .7f) : 1.f, Dp = J > 0 && J + 1 < Nr ? .65f + .7f * Noise(FMath::Cos(A) * 2.6f + Seed * 2.f, FMath::Sin(A) * 2.6f + J) : 1.f; return FVector(Q * double(Share[J] * Rag), -Depth * Down[J] * Dp); };
        for (int32 J = 0; J < Nr; ++J) for (int32 K = 0; K <= N; ++K)
        {
            const FVector P = At(J, K); FVector Nn = FVector::CrossProduct(At(J, K + 1) - At(J, K - 1), At(FMath::Min(J + 1, Nr - 1), K) - At(FMath::Max(J - 1, 0), K)).GetSafeNormal(); const FVector Out = FVector(Rim[K % N].X, Rim[K % N].Y, -120.).GetSafeNormal();
            if (Nn.IsNearlyZero()) Nn = -FVector::UpVector; else if ((Nn | Out) < 0.f) Nn = -Nn; S.Vert(P, Nn, FVector2D(K * 1.f / N * FMath::Max(1., FMath::RoundToDouble(Rim[0].Size() * 6.3 / 400.)), P.Z / 400.), C);
        }
        for (int32 J = 0; J + 1 < Nr; ++J) for (int32 K = 0; K < N; ++K) { const int32 A = B + J * (N + 1) + K, D = A + N + 1; const FVector Nn = S.N[A] + S.N[D]; S.TriFacing(A, A + 1, D + 1, Nn); S.TriFacing(A, D + 1, D, Nn); }
    }
    /** A flat top over an outline, in a world's own colours; O is where its middle lies (the photo runs on from plate to plate). */
    void TrFlat(FMapSurf& S, TArrayView<const FVector2D> Rim, int32 W, const FVector2D& O)
    {
        const float Sc = TrUv(W); auto V = [&](const FVector2D& P) { return S.Vert(FVector(P, 0.), FVector::UpVector, (P + O) / Sc, TrSkin(W, float(P.X + O.X), float(P.Y + O.Y))); }; const int32 N = Rim.Num(), M = V(FVector2D::ZeroVector); constexpr int32 Rings = 3;
        for (int32 J = 1; J <= Rings; ++J) for (int32 K = 0; K < N; ++K) V(Rim[K] * (double(J) / Rings));
        for (int32 K = 0; K < N; ++K) { const int32 K1 = (K + 1) % N; S.TriFacing(M, M + 1 + K, M + 1 + K1, FVector::UpVector); for (int32 J = 0; J + 1 < Rings; ++J) { const int32 A = M + 1 + J * N + K, B = M + 1 + J * N + K1; S.TriFacing(A, B, B + N, FVector::UpVector); S.TriFacing(A, B + N, A + N, FVector::UpVector); } }
    }
    void TrSection(UProceduralMeshComponent* M, int32 I, FMapSurf& S, UMaterialInterface* Mat, bool bSolid) { M->CreateMeshSection(I, S.V, S.T, S.N, S.UV, S.C, S.Tan, bSolid); M->SetMaterial(I, Mat); }
}
using namespace DesertTrioData;

namespace { TWeakObjectPtr<ADesertTrio> TheTrio; }

float ADesertTrio::BeatAt(int32 K) { static const float At[BeatCount] = {0.f, 20.f, 42.f, 65.f, 82.f, 126.f, 165.f}; return At[FMath::Clamp(K, 0, BeatCount - 1)]; }   // (trio_encounter.py BEATS, summed)
ADesertTrio* ADesertTrio::Get(const UWorld* World) { ADesertTrio* T = TheTrio.Get(); return T && T->GetWorld() == World ? T : nullptr; }
template<class T> T* ADesertTrio::Asset(const FString& Path)
{
    if (auto* Known = Assets.Find(Path)) return Cast<T>(Known->Get());
    T* A = LoadObject<T>(nullptr, *Path); if (!A) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), *Path); } Assets.Add(Path, A); return A;
}

ADesertTrio::ADesertTrio() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

ADesertTrio* ADesertTrio::Spawn(ADesertSetting* Setting)
{
    FActorSpawnParameters P; P.Owner = Setting; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;   // (its owner's: Enter leaves it lit)
    auto* T = Setting->GetWorld()->SpawnActor<ADesertTrio>(DesertOrigin(), FRotator::ZeroRotator, P); if (T) { TheTrio = T; T->Build(); T->Siege = ADesertSiege::Spawn(Setting, T); if (!T->Siege || !T->Siege->IsBuilt()) ++T->Missing; } return T;
}
void ADesertTrio::EndPlay(const EEndPlayReason::Type Reason) { if (TheTrio.Get() == this) TheTrio = nullptr; Super::EndPlay(Reason); }

// ---------------------------------------------------------------------------- the floor
bool ADesertTrio::Shelf(int32 C, int32 R) { return C >= 9 && C <= 11 && R >= 3 && R <= 6; }
// never taken: the shelf, where a death puts him back, and the plates before the two tears that stay
bool ADesertTrio::Kept(int32 C, int32 R) { return Shelf(C, R) || (C >= 6 && C <= 8 && R >= 4 && R <= 6) || (C >= 5 && C <= 6 && (R >= 8 || R <= 1)); }

void ADesertTrio::Build()
{
    const double T0 = FPlatformTime::Seconds(); Random.Initialize(251225);
    for (int32 R = 0; R < Ny; ++R) for (int32 C = 0; C < Nx; ++C)
    {
        FCell& Q = Cells.AddDefaulted_GetRef(); Q.Column = C; Q.Row = R; Q.Corner[0] = TrNode(C, R); Q.Corner[1] = TrNode(C + 1, R); Q.Corner[2] = TrNode(C + 1, R + 1); Q.Corner[3] = TrNode(C, R + 1);
        const FVector2D Mid = (Q.Corner[0] + Q.Corner[1] + Q.Corner[2] + Q.Corner[3]) * .25; Q.Home = FVector(Mid, TrTop);
        for (int32 E = 0; E < 4; ++E) for (int32 K = 0; K < TrEdgeN; ++K) { FVector2D P = TrBreak(Q.Corner[E], Q.Corner[(E + 1) % 4], float(K) / TrEdgeN) - Mid; Q.Rim.Add(P * (1. - 2.2 / P.Size())); }
        float Best = 1e9f; for (int32 W = 0; W < TCount; ++W) { const float D = float(FVector2D::Distance(Mid, TrSeeds[W])) + 420.f * Noise(C * .9f + W * 5.f, R * .9f + W * 3.f); if (D < Best) { Best = D; Q.World = W; } }
        if (Shelf(C, R)) Q.World = TTemple; if (C >= 6 && C <= 8 && R >= 4 && R <= 6) Q.World = TSand;
        Q.First = Q.World;
    }
    // something tall of its world on some of the plates along the north and south rims (never before a tear, nor on the way in)
    for (FCell& Q : Cells) Q.bBig = (Q.Row == 0 || Q.Row == Ny - 1) && (Q.Column < 4 || Q.Column > 7) && (Q.Column * 3 + Q.Row) % 5 < 3;
    for (int32 I = 0; I < Cells.Num(); ++I)
    {
        auto* P = NewObject<UProceduralMeshComponent>(this, *FString::Printf(TEXT("TrioPlate%d"), I)); P->SetupAttachment(RootComponent); P->SetMobility(EComponentMobility::Movable); P->bUseComplexAsSimpleCollision = true; P->bUseAsyncCooking = false; P->SetCollisionProfileName(TEXT("BlockAll")); P->SetCanEverAffectNavigation(false); P->bNeverDistanceCull = true; P->SetRelativeLocation(Cells[I].Home); P->RegisterComponent(); Plates.Add(P);
        auto* D = NewObject<UProceduralMeshComponent>(this, *FString::Printf(TEXT("TrioBits%d"), I)); D->SetupAttachment(P); D->SetMobility(EComponentMobility::Movable); D->bUseComplexAsSimpleCollision = true; D->bUseAsyncCooking = false; D->SetCollisionProfileName(TEXT("BlockAll")); D->SetCanEverAffectNavigation(false); D->RegisterComponent(); Dressing.Add(D);
        BuildPlate(I, true); Dress(I, Cells[I].bBig);
    }
    auto Veil = [this](const TCHAR* Name) { auto* V = NewObject<UProceduralMeshComponent>(this, Name); V->SetupAttachment(RootComponent); V->SetCollisionEnabled(ECollisionEnabled::NoCollision); V->SetCastShadow(false); V->SetTranslucentSortPriority(2); V->RegisterComponent(); return V; };
    Seams = Veil(TEXT("TrioSeams")); FlashVeil = Veil(TEXT("TrioFlash")); BuildSeams(); BuildCrags(); BuildTears();
    RiftLight = NewObject<UPointLightComponent>(this, TEXT("TrioRiftLight")); RiftLight->SetupAttachment(RootComponent); RiftLight->SetRelativeLocation(TrRiftAt + FVector(-1900.f, -300.f, 1300.f)); RiftLight->SetIntensityUnits(ELightUnits::Candelas); RiftLight->SetIntensity(0.f); RiftLight->SetLightColor(FLinearColor(1.f, .83f, .6f)); RiftLight->SetAttenuationRadius(11000.f); RiftLight->SetSourceRadius(300.f); RiftLight->SetCastShadows(false); RiftLight->RegisterComponent();
    if (auto* S = Cast<ADesertSetting>(GetOwner())) if (UProceduralMeshComponent* Card = S->GetE8Rift()) { RiftMat = UMaterialInstanceDynamic::Create(Card->GetMaterial(0), this); Card->SetMaterial(0, RiftMat); }
    const FString Sfx = TEXT("/Game/Art/Audio/SFX/"); auto Sound = [&](const TCHAR* N) { return Asset<USoundBase>(Sfx + N + TEXT(".") + N); };
    for (const TCHAR* N : {TEXT("SFX_TempleSlabCrack_00"), TEXT("SFX_TempleSlabCrack_01")}) CrackSounds.Add(Sound(N)); for (const TCHAR* N : {TEXT("SFX_TempleSlabFall_00"), TEXT("SFX_TempleSlabFall_01")}) FallSounds.Add(Sound(N));
    for (const TCHAR* N : {TEXT("SFX_EarthRumble_00"), TEXT("SFX_EarthRumble_01"), TEXT("SFX_EarthRumble_02"), TEXT("SFX_EarthRumble_03")}) RumbleSounds.Add(Sound(N)); TearSound = Sound(TEXT("SFX_AstralSummon_00"));
    Far = NewObject<USoundAttenuation>(this); Far->Attenuation.bAttenuate = true; Far->Attenuation.bSpatialize = true; Far->Attenuation.AttenuationShape = EAttenuationShape::Sphere; Far->Attenuation.AttenuationShapeExtents = FVector(500.f, 0, 0); Far->Attenuation.FalloffDistance = 5200.f;
    TSet<int32> Worlds; for (const FCell& Q : Cells) Worlds.Add(Q.World);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRIO_BUILT cells=%d worlds=%d crags=%d tears=%d missing=%d seconds=%.2f"), Cells.Num(), Worlds.Num(), Crags, Tears.Num(), Missing, FPlatformTime::Seconds() - T0);
}

void ADesertTrio::BuildPlate(int32 I, bool bFirst)
{
    FCell& Q = Cells[I]; UProceduralMeshComponent* P = Plates[I]; FMapSurf T; TrFlat(T, Q.Rim, Q.World, FVector2D(Q.Home)); auto* Mat = Asset<UMaterialInterface>(TrGround[Q.World]);
    // (the ground changes under his feet: the same corners in the same order, so what holds him up is never taken away to do it)
    if (bFirst) { FMapSurf U; TrRoot(U, Q.Rim, 250.f + 190.f * Noise(Q.Column * 1.3f, Q.Row * 1.7f), I * 1.31f, TrUnder(Q.World)); TrSection(P, 0, U, Asset<UMaterialInterface>(TrRockPath), true); TrSection(P, 1, T, Mat, true); }
    else { P->UpdateMeshSection(1, T.V, T.N, T.UV, T.C, T.Tan); P->SetMaterial(1, Mat); }
    if (Q.World == TCity) { auto* Mid = UMaterialInstanceDynamic::Create(Mat, this); for (const TCHAR* N : {TEXT("RainK"), TEXT("Puddles")}) Mid->SetScalarParameterValue(N, 0.f); Mid->SetScalarParameterValue(TEXT("Wet"), .06f); Mid->SetScalarParameterValue(TEXT("Dim"), 1.9f); P->SetMaterial(1, Mid); }
}

// what lies on a plate, of its world: small and never in the way; or (along two rims) one tall broken thing that is solid
void ADesertTrio::Dress(int32 I, bool bBig)
{
    FCell& Q = Cells[I]; UProceduralMeshComponent* D = Dressing[I]; const int32 W = Q.World; FRandomStream R(I * 7919 + W * 104729 + int32(Q.Home.X) * 31 + (bBig ? 5 : 0)); FMapSurf S; const FVector Up = FVector::UpVector;
    D->ClearAllMeshSections(); TArray<USceneComponent*> Old; D->GetChildrenComponents(false, Old); for (USceneComponent* C : Old) C->DestroyComponent();
    const bool bShelf = Shelf(Q.Column, Q.Row); auto At = [&](float Z = 0.f) { const float A = R.FRandRange(0.f, UE_TWO_PI), K = R.FRandRange(60.f, 185.f); return FVector(K * FMath::Cos(A), K * FMath::Sin(A), Z); };
    auto Tilt = [&](int32 From, const FVector& O, const FRotator& Ro) { const FQuat Qt(Ro); for (int32 V = From; V < S.V.Num(); ++V) { S.V[V] = O + Qt.RotateVector(S.V[V] - O); S.N[V] = Qt.RotateVector(S.N[V]); S.Tan[V].TangentX = Qt.RotateVector(S.Tan[V].TangentX); } };
    auto Mesh = [&](const FString& Path, const FVector& P, float Height, bool bSolid = false, bool bHide = false) { if (auto* SM = Asset<UStaticMesh>(Path)) { auto* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(SM); C->SetupAttachment(D); C->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); C->SetHiddenInGame(bHide); C->SetRelativeLocationAndRotation(P, FRotator(0, R.FRandRange(0.f, 360.f), 0)); C->SetRelativeScale3D(FVector(Height / FMath::Max(1.f, float(SM->GetBoundingBox().GetSize().Z))));
        if (Path.Contains(TEXT("FeyOak"))) for (int32 M = 0; M < C->GetNumMaterials(); ++M) if (UMaterialInterface* Mt = C->GetMaterial(M)) { const FString N = Mt->GetName(); if (N.Contains(TEXT("Bark")) || N.Contains(TEXT("FeyPlant"))) C->SetMaterial(M, Asset<UMaterialInterface>(TEXT("/Game/Art/Desert/M_DesertBark.M_DesertBark"))); }   // (their own bark glares green in this sun)
        C->RegisterComponent(); return C; } return static_cast<UStaticMeshComponent*>(nullptr); };
    const FColor Ashlar(255, 255, 255, 0), Oak(150, 122, 96, 232), IceC(215, 230, 240, 255), Pale(226, 200, 164, 255);
    if (!bShelf || W != TTemple) switch (W)
    {
    case TFrost: for (int32 K = 0; K < (bBig ? 7 : 3); ++K) { const float H = bBig ? R.FRandRange(110.f, 330.f) : R.FRandRange(14.f, 34.f), Wd = R.FRandRange(.6f, 1.f); const FVector O = bBig ? FVector(R.FRandRange(-90.f, 90.f), R.FRandRange(-90.f, 90.f), 0.f) : At(); const int32 B = S.V.Num(); const FVector2D Pf[] = {{0.f, H}, {H * .24f * Wd, H * .87f}, {H * .36f * Wd, 0.f}, {H * .4f * Wd, -20.f}}; S.Lathe(O, Pf, 5 + K % 3, IceC, R.FRandRange(.5f, .85f)); Tilt(B, O, FRotator(R.FRandRange(-20.f, 20.f), R.FRandRange(0.f, 180.f), R.FRandRange(-16.f, 16.f))); } break;
    case TSand:
        if (bBig) { const float H = R.FRandRange(230.f, 460.f); const FVector2D Pf[] = {{0.f, H}, {39.f, H - 6.f}, {43.f, H * .5f}, {45.f, 50.f}, {56.f, 40.f}, {58.f, -4.f}}; S.Lathe({0, 0, 0}, Pf, 18, FColor(240, 214, 176, 255)); }
        for (int32 K = 0; K < 3; ++K) { const float A = R.FRandRange(12.f, 40.f); const FVector2D Pf[] = {{0.f, A * .4f}, {A * .7f, A * .3f}, {A, 0.f}, {A * .8f, -8.f}}; S.LatheSmooth(At(), Pf, 9, Pale, 2, R.FRandRange(.6f, .9f)); } break;
    case TCity:
        for (int32 K = -1; K < 2; ++K) S.Face({K * 160.f - 45.f, -6.f, .7f}, {K * 160.f + 45.f, -6.f, .7f}, {K * 160.f + 45.f, 6.f, .7f}, {K * 160.f - 45.f, 6.f, .7f}, Up, DayLine);
        if (bBig) { const FVector2D Pf[] = {{0, 520}, {5, 518}, {6, 260}, {8, 60}, {15, 50}, {15, 0}}; S.LatheSmooth({0, 60, 0}, Pf, 14, FColor(52, 56, 54, 255), 3); S.Box({0, 0, 512}, {5, 64, 5}, 0.f, FColor(52, 56, 54, 255)); S.Box({0, -76, 504}, {13, 34, 6}, 0.f, FColor(84, 86, 84, 255)); const int32 B = S.V.Num(); S.Box({100, 20, 42}, {5, 90, 42}, 0.f, FColor(150, 60, 34, 255)); Tilt(B, {100, 20, 0}, FRotator(0, 24, 0)); }
        else for (int32 K = 0; K < 3; ++K) S.Box(At(5.f), {R.FRandRange(9.f, 26.f), R.FRandRange(8.f, 14.f), 6.f}, R.FRandRange(0.f, 180.f), FColor(128, 126, 120, 255)); break;
    case THell: for (int32 K = 0; K < (bBig ? 14 : 5); ++K) { const float Hx = 34.f, H = bBig ? R.FRandRange(80.f, 340.f) * (1.f - .02f * K) : R.FRandRange(5.f, 20.f); const FVector O = bBig ? FVector((K % 4 - 1.5f) * Hx * 1.74f + (K / 4 % 2) * Hx * .87f, (K / 4 - 1.5f) * Hx * 1.5f, 0.f) : At(); const FVector2D Pf[] = {{0, H}, {Hx * .93f, H}, {Hx, H - 4.f}, {Hx * 1.02f, -14.f}}; S.Lathe(O, Pf, 6, FColor(154, 86, 20)); } break;
    case TShip:
        if (bBig) { const FVector2D Pf[] = {{0, 420}, {21, 412}, {25, 200}, {28, 0}}; const int32 B = S.V.Num(); S.LatheSmooth({0, 0, 0}, Pf, 18, Oak, 3); Tilt(B, {0, 0, 0}, FRotator(9, R.FRandRange(0.f, 360.f), 4)); S.Box({0, 0, 14}, {52, 52, 14}, 10.f, Oak); PlaceDockBarrel(this, D, {96, -40, 45}, Up, 53.f * I); }
        else for (int32 K = 0; K < 3; ++K) { const int32 B = S.V.Num(); const FVector O = At(4.f); S.Box(O, {R.FRandRange(40.f, 95.f), 11.f, 2.6f}, R.FRandRange(0.f, 180.f), Oak); Tilt(B, O, FRotator(R.FRandRange(-3.f, 3.f), 0, R.FRandRange(-4.f, 4.f))); } break;
    case TCastle:
        if (bBig) { for (int32 K = 0; K < 5; ++K) { const float H = 250.f - 34.f * FMath::Abs(K - 2) - 50.f * R.FRand(); S.Box({-130.f + 65.f * K, 0, H * .5f}, {32.5f, 34.f, H * .5f}, 0.f, Ashlar); } for (int32 K = 0; K < 5; ++K) S.Box({R.FRandRange(-150.f, 150.f), (K % 2 ? 1.f : -1.f) * R.FRandRange(60.f, 110.f), 13}, {26, 17, 13}, R.FRandRange(0.f, 90.f), Ashlar); }
        else for (int32 K = 0; K < 3; ++K) { const float A = R.FRandRange(7.f, 17.f); S.Box(At(A * .5f), {A * 1.5f, A, A * .6f}, R.FRandRange(0.f, 90.f), Ashlar); } break;
    case TTemple:
        if (bBig) { const float H = R.FRandRange(190.f, 430.f); const FVector2D Pf[] = {{0.f, H}, {42.f, H - 5.f}, {46.f, H * .5f}, {48.f, 46.f}, {62.f, 40.f}, {62.f, 0.f}}; S.Lathe({0, 0, 0}, Pf, 16, FColor::White); const int32 B = S.V.Num(); const FVector2D Drum[] = {{0.f, 62.f}, {43.f, 62.f}, {43.f, -62.f}, {0.f, -62.f}}; S.Lathe({118, 40, 40}, Drum, 16, FColor::White); Tilt(B, {118, 40, 40}, FRotator(90, 34, 0)); }
        else for (int32 K = 0; K < 3; ++K) { const float A = R.FRandRange(8.f, 18.f); S.Box(At(A * .4f), {A * 1.5f, A, A * .5f}, R.FRandRange(0.f, 90.f), FColor::White); } break;
    case TFey: case TChult:
    {
        static const TCHAR* Fey[] = {TEXT("SM_FeyGrass0"), TEXT("SM_FeyCapBlue"), TEXT("SM_FeyGrass1"), TEXT("SM_FeyCapViolet"), TEXT("SM_FeyGrass0")};
        for (int32 K = 0; K < 5; ++K) { const FString N = W == TFey ? FString(Fey[K]) : FString::Printf(TEXT("SM_ChultFern%d"), K % 4); if (auto* C = Mesh(FString::Printf(TEXT("/Game/Art/%s/%s.%s"), W == TFey ? TEXT("Feywild") : TEXT("ChultNature"), *N, *N), At(-2.f), R.FRandRange(22.f, 55.f))) C->SetCullDistance(9000.f); }
        if (bBig)
        {
            const TCHAR* T = W == TFey ? TEXT("SM_FeyOakDense0") : TEXT("SM_ChultIslandTree"); const TCHAR* Tc = W == TFey ? TEXT("SM_FeyOakDense0Collision") : TEXT("SM_ChultIslandTrunkCollision"); const TCHAR* Dir = W == TFey ? TEXT("Feywild") : TEXT("ChultNature");
            if (auto* C = Mesh(FString::Printf(TEXT("/Game/Art/%s/%s.%s"), Dir, T, T), {0, 0, -14}, W == TFey ? 640.f : 780.f)) if (auto* Tr = Mesh(FString::Printf(TEXT("/Game/Art/%s/%s.%s"), Dir, Tc, Tc), {0, 0, -14}, 100.f, true, true)) { Tr->SetRelativeScale3D(C->GetRelativeScale3D()); Tr->SetRelativeRotation(C->GetRelativeRotation()); }
        }
        break;
    }
    }
    if (S.V.Num()) TrSection(D, 0, S, Asset<UMaterialInterface>(TrBits[W]), bBig); D->SetCollisionEnabled(bBig ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

// ---- round the floor and over it: pieces of the nine worlds hung in the light, too far to reach
void ADesertTrio::BuildCrags()
{
    struct FCrag { int32 W; FVector At; float R; float Depth; FRotator Lean; };
    const FCrag All[] = {{TCastle, {179600, 7300, 1250}, 760, 1500, {4, 20, -5}}, {TShip, {182900, 7900, 1900}, 620, 900, {-8, 70, 10}}, {TChult, {186200, 7100, 1500}, 900, 1900, {3, 0, 4}}, {TFrost, {177300, 6500, 1750}, 480, 1100, {6, 0, 8}}, {TCity, {181200, 6100, 520}, 520, 1000, {5, 12, -7}},
        {THell, {178700, -3700, 1500}, 760, 1700, {-4, 0, 6}}, {TTemple, {182000, -3300, 1150}, 820, 1500, {5, 30, 5}}, {TFey, {185600, -3400, 1750}, 860, 1700, {-3, 0, -5}}, {TSand, {176900, -2700, 720}, 520, 900, {4, 0, -4}}, {TShip, {184200, -2100, 560}, 380, 700, {12, 130, -9}},
        {TCastle, {189300, 8200, 2300}, 900, 2000, {-5, 60, 6}}, {TCity, {188900, -4600, 2100}, 820, 1600, {7, 200, 8}}};
    const int32 N0 = Cells.Num();
    for (const FCrag& Q : All)
    {
        // (a plate like the floor's, larger, with the same tall things on it several times over)
        FCell& C = Cells.AddDefaulted_GetRef(); C.World = C.First = Q.W; C.Home = Q.At; C.Column = -9; C.Row = -9; const int32 I = Cells.Num() - 1; const float Seed = I * 2.7f; constexpr int32 N = 36;
        for (int32 K = 0; K < N; ++K) { const float A = UE_TWO_PI * K / N, Ca = FMath::Cos(A), Sa = FMath::Sin(A); C.Rim.Add(FVector2D(Ca, Sa) * double(Q.R * (.72f + .5f * Noise(Ca * 1.6f + Seed, Sa * 1.6f) + .16f * Noise(Ca * 6.f + Seed, Sa * 6.f)))); }
        auto* P = NewObject<UProceduralMeshComponent>(this, *FString::Printf(TEXT("TrioCrag%d"), I)); P->SetupAttachment(RootComponent); P->SetMobility(EComponentMobility::Movable); P->SetCollisionEnabled(ECollisionEnabled::NoCollision); P->bNeverDistanceCull = true; P->SetRelativeLocationAndRotation(Q.At, Q.Lean); P->RegisterComponent();
        FMapSurf T, U; TrFlat(T, C.Rim, Q.W, FVector2D(Q.At)); TrRoot(U, C.Rim, Q.Depth, Seed, TrUnder(Q.W)); TrSection(P, 0, U, Asset<UMaterialInterface>(TrRockPath), false); TrSection(P, 1, T, Asset<UMaterialInterface>(TrGround[Q.W]), false); Adrift.Add(P); AdriftHome.Add(Q.At); AdriftWorld.Add(Q.W); AdriftR.Add(Q.R);
        const int32 Parts = FMath::RoundToInt(Q.R / 170.f);
        for (int32 K = 0; K < Parts; ++K)
        {
            const float A = 2.4f * K + Seed, Rr = Q.R * .55f * FMath::Sqrt((K + .3f) / Parts); auto* D = NewObject<UProceduralMeshComponent>(this, *FString::Printf(TEXT("TrioCragBits%d_%d"), I, K)); D->SetupAttachment(P); D->SetMobility(EComponentMobility::Movable); D->SetCollisionEnabled(ECollisionEnabled::NoCollision); D->SetRelativeLocationAndRotation(FVector(Rr * FMath::Cos(A), Rr * FMath::Sin(A), 0.f), FRotator(0, FMath::RadiansToDegrees(A) * 3.f, 0)); D->SetRelativeScale3D(FVector(K ? 1.15f : 1.7f)); D->RegisterComponent();
            while (Dressing.Num() < Cells.Num()) Dressing.Add(nullptr); Dressing[I] = D; Cells[I].Home.X += 1.; Dress(I, true); D->SetCollisionEnabled(ECollisionEnabled::NoCollision); TArray<USceneComponent*> Kids; D->GetChildrenComponents(false, Kids); for (USceneComponent* Kd : Kids) if (auto* Pr = Cast<UPrimitiveComponent>(Kd)) Pr->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        ++Crags;
    }
    Cells.SetNum(N0); Dressing.SetNum(N0);   // (they are scenery: not the floor's)
}

// ---- the tears the orcs come through: two that go with the west, two that stay
void ADesertTrio::BuildTears()
{
    const FTear All[] = {{{177450, 3150, TrTop}, 0.f, -1, 0.f}, {{177900, 330, TrTop}, 60.f, -1, 0.f}, {{179480, 4270, TrTop}, -75.f, -1, 0.f}, {{179760, -110, TrTop}, 75.f, -1, 0.f}};
    for (const FTear& Q : All)
    {
        FTear T = Q; T.Cell = CellAt(FVector2D(T.At)); if (T.Cell == INDEX_NONE) { ++Missing; continue; } const FVector N = FRotator(0, T.Yaw, 0).Vector(), Rt(-N.Y, N.X, 0.); constexpr float Hw = 420.f, H = 430.f; FMapSurf S;
        // (the light's own seam takes a third of the card's width)
        const int32 V = S.Vert(-Rt * Hw, N, {0, 1}, FColor::White); S.Vert(Rt * Hw, N, {1, 1}, FColor::White); S.Vert(Rt * Hw + FVector(0, 0, H), N, {1, 0}, FColor::White); S.Vert(-Rt * Hw + FVector(0, 0, H), N, {0, 0}, FColor::White); S.TriFacing(V, V + 1, V + 2, N); S.TriFacing(V, V + 2, V + 3, N);
        auto* M = NewObject<UProceduralMeshComponent>(this, *FString::Printf(TEXT("TrioTear%d"), Tears.Num())); M->SetupAttachment(RootComponent); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->SetRelativeLocation(T.At - FVector(0, 0, 22.f)); M->RegisterComponent(); TrSection(M, 0, S, Asset<UMaterialInterface>(TEXT("/Game/Art/Desert/M_DesertRift.M_DesertRift")), false); TearCards.Add(M);
        auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(M); L->SetRelativeLocation(N * 90.f + FVector(0, 0, 170.f)); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(30.f); L->SetLightColor(FLinearColor(1.f, .8f, .6f)); L->SetAttenuationRadius(1100.f); L->SetCastShadows(false); L->RegisterComponent(); TearLights.Add(L);
        Tears.Add(T);
    }
}

// ---- the oil slick standing low along every break between two worlds, and round the floor's edge
void ADesertTrio::BuildSeams()
{
    bSeamsStale = false; FMapSurf S; auto World = [this](int32 C, int32 R) { if (C < 0 || R < 0 || C >= Nx || R >= Ny) return -1; const FCell& Q = Cells[R * Nx + C]; return Q.State == EPlate::Whole || Q.State == EPlate::Shaking ? Q.World : -1; };
    auto Line = [&](const FVector2D& A, const FVector2D& B, float H, float Seed)
    {
        constexpr int32 N = 8, Lv = 3; const int32 Base = S.V.Num(); const FVector2D D = (B - A).GetSafeNormal(); const FVector Side(-D.Y, D.X, 0.);
        for (int32 K = 0; K <= N; ++K) { const float U = float(K) / N, Tall = H * (.75f + .25f * FMath::Sin(U * 9.f + Seed)); const FVector Q(TrBreak(A, B, U), TrTop + 1.); for (int32 J = 0; J <= Lv; ++J) { const float V = float(J) / Lv; S.Vert(Q + Side * (V * V * 6.f * FMath::Sin(U * 14.f + Seed)) + FVector(0, 0, V * Tall), Side, FVector2D(.2f + .6f * U, V), FColor::White); } }
        for (int32 K = 0; K < N; ++K) for (int32 J = 0; J < Lv; ++J) { const int32 P = Base + K * (Lv + 1) + J, Q = P + Lv + 1; S.Quad(P, P + 1, Q + 1, Q); S.Quad(P, Q, Q + 1, P + 1); }
    };
    for (int32 R = 0; R <= Ny; ++R) for (int32 C = 0; C <= Nx; ++C)
    {
        const int32 Me = World(C, R), Left = World(C - 1, R), Below = World(C, R - 1);
        if (R < Ny && Me != Left && !(C == 0 && R > 0 && R < Ny - 1)) Line(TrNode(C, R), TrNode(C, R + 1), Me < 0 || Left < 0 ? 62.f : 34.f, C * 1.7f + R);
        if (C < Nx && Me != Below) Line(TrNode(C, R), TrNode(C + 1, R), Me < 0 || Below < 0 ? 62.f : 34.f, C + R * 2.3f);
    }
    if (S.V.Num()) TrSection(Seams, 0, S, Asset<UMaterialInterface>(TrVeilPath), false); else Seams->ClearAllMeshSections();
}

int32 ADesertTrio::CellAt(const FVector2D& P) const
{
    const int32 Ci = FMath::FloorToInt32((P.X - TrX0) / TrCell), Ri = FMath::FloorToInt32((P.Y - TrY0) / TrCell);
    auto In = [&](const FCell& Q) { for (int32 K = 0; K < 4; ++K) { const FVector2D A = Q.Corner[K], B = Q.Corner[(K + 1) % 4]; if (FVector2D::CrossProduct(B - A, P - A) < 0.) return false; } return true; };
    for (int32 R = Ri - 1; R <= Ri + 1; ++R) for (int32 C = Ci - 1; C <= Ci + 1; ++C) if (C >= 0 && R >= 0 && C < Nx && R < Ny && In(Cells[R * Nx + C])) return R * Nx + C;
    return INDEX_NONE;
}
bool ADesertTrio::OpenAt(const FVector& World, float Margin) const
{
    const FVector2D L(DesertLocal(World)); if (L.X < TrX0 + 60.) return false;   // (the last shore)
    for (const FVector2D& O : {FVector2D(0, 0), FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1)}) { const int32 I = CellAt(L + O * double(Margin)); if (I == INDEX_NONE || Cells[I].State != EPlate::Whole) return true; }
    return false;
}
int32 ADesertTrio::GetCells() const { int32 N = 0; for (const FCell& Q : Cells) N += Q.State == EPlate::Whole; return N; }
int32 ADesertTrio::GetWorldsUnderfoot() const { TSet<int32> W; for (const FCell& Q : Cells) if (Q.State == EPlate::Whole) W.Add(Q.World); return W.Num(); }
bool ADesertTrio::IsShelfWhole() const { for (const FCell& Q : Cells) if (Kept(Q.Column, Q.Row) && Q.State != EPlate::Whole) return false; return true; }
int32 ADesertTrio::GetTears() const { int32 N = 0; for (const FTear& T : Tears) N += Cells[T.Cell].State == EPlate::Whole; return N; }
bool ADesertTrio::TearAt(int32 I, FVector& Feet, float& Yaw) const { if (!Tears.IsValidIndex(I) || Cells[Tears[I].Cell].State != EPlate::Whole) return false; Feet = DesertWorld(Tears[I].At); Yaw = Tears[I].Yaw; return true; }
void ADesertTrio::TearFlash(int32 I) { if (Tears.IsValidIndex(I)) { Tears[I].Flash = 1.f; PlayAt(TearSound, Tears[I].At, .3f, 1.35f); } }
bool ADesertTrio::RespawnAt(FVector& Out) const { if (Clock < 0.f) return false; Out = DesertWorld(FVector(TrReturnAt, TrTop + 38.6)); return true; }
void ADesertTrio::PlayAt(USoundBase* S, const FVector& L, float Volume, float Pitch) { if (S) UGameplayStatics::PlaySoundAtLocation(this, S, DesertWorld(L), Volume, Pitch, 0.f, Far); }

void ADesertTrio::Restart()
{
    for (int32 I = 0; I < Cells.Num(); ++I)
    {
        FCell& Q = Cells[I]; const bool bChanged = Q.World != Q.First; Q.State = EPlate::Whole; Q.Time = 0.f; Q.Due = -1.f; Q.Vel = FVector::ZeroVector; Q.World = Q.First;
        Plates[I]->SetRelativeLocationAndRotation(Q.Home, FRotator::ZeroRotator); Plates[I]->SetRelativeScale3D(FVector(1.f)); Plates[I]->SetVisibility(true, true); Plates[I]->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); if (bChanged) BuildPlate(I, false); if (bChanged || Q.bBig) Dress(I, Q.bBig);
    }
    for (UProceduralMeshComponent* M : TearCards) M->SetVisibility(true, true);
    StopTalk(0); bApart = bTakenAway = false; Clock = -1.f; Beat = 0; NextChurn = 0.f; EatenWest = EatenEast = Churns = 0; Swell = 0.f; BuildSeams(); if (ATempleSanctumBattle* B = Battle.Get()) B->ClearHorde();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRIO_RESTART"));
}

// ---------------------------------------------------------------------------- the clock
void ADesertTrio::Tick(float Dt)
{
    Super::Tick(Dt); auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); if (!Chuck || !Plates.Num()) return;
    const FVector L = DesertLocal(Chuck->GetActorLocation()); const bool bDesert = InDesert(Chuck->GetActorLocation()), bNear = bDesert && L.X > 165000.f; Age += Dt;
    if (bApart) { TickApart(Dt); return; }
    if (!bNear) { if (Clock >= 0.f) Restart(); return; }
    if (!Battle.IsValid()) Battle = ATempleSanctumBattle::SpawnDesert(GetWorld());
    for (int32 K = 0; K < Adrift.Num(); ++K) Adrift[K]->SetRelativeLocation(AdriftHome[K] + FVector(0, 0, 55.f * FMath::Sin(Age * .16f + K * 1.9f)));
    for (int32 K = 0; K < Tears.Num(); ++K) { FTear& T = Tears[K]; T.Flash = FMath::Max(0.f, T.Flash - Dt * 1.6f); TearLights[K]->SetIntensity(30.f + 420.f * T.Flash * T.Flash); const float W = 1.f + .3f * T.Flash; TearCards[K]->SetRelativeScale3D(FVector(W, W, 1.f + .06f * T.Flash)); }
    // back at the last shore's landing with the floor broken behind him, and not by a death: it is all as it was
    if (Clock >= 0.f && L.X < 174000.f && !Chuck->IsAstral() && Chuck->GetSanity() > 0) { Restart(); return; }
    const bool bGround = Chuck->GetCharacterMovement()->IsMovingOnGround() && L.Z > TrTop - 60.f; const int32 TrUnder = L.Z > TrTop - 60.f && L.Z < TrTop + 400.f ? CellAt(FVector2D(L)) : INDEX_NONE;
    const ATempleSanctumBattle* B = Battle.Get();
    if (Clock < 0.f) { if (TrUnder != INDEX_NONE && bGround && L.X > TrX0 + 420.f && B && B->IsReady()) { Clock = 0.f; Beat = 0; OnBeat(0, TrUnder); SkipTo(StartFrom); StartFrom = 0.f; } return; }
    Clock += Dt; if (Clock >= HoldAt && !IsTalkDone()) Clock = HoldAt - .01f;   // (2026-12-30: the blast waits for "Where he belongs!")
    while (Beat + 1 < BeatCount && Clock >= BeatAt(Beat + 1)) OnBeat(++Beat, TrUnder);
    TickTalk(Dt);
    // the Sea takes the way he came by, a column at a time, its edge ragged; under him only when its front is two columns on
    const float Front = (Clock - TrWestFrom) / TrWestEvery;
    if (Front > 0.f) for (int32 I = 0; I < Cells.Num(); ++I)
    {
        FCell& Q = Cells[I]; if (Q.State != EPlate::Whole || Q.Column >= TrWestColumns || Kept(Q.Column, Q.Row)) continue;
        const float Due = Q.Column + .9f * Noise(Q.Row * 1.9f, Q.Column * 2.7f) + (I == TrUnder ? 2.f : 0.f); if (Front >= Due) Shake(I, false, 0.f);
    }
    // the worlds change places, faster and faster over 40 s
    if (Beat >= 4 && Clock < HoldAt && Clock >= NextChurn) { const float K = FMath::Clamp((Clock - BeatAt(4)) / 40.f, 0.f, 1.f); NextChurn = Clock + FMath::Lerp(2.2f, .55f, K); Churn(TrUnder); }
    if (FlashLeft > 0.f && (FlashLeft -= Dt) <= 0.f) FlashVeil->ClearAllMeshSections();
    if (Beat >= 2 && Clock >= NextRumble && RumbleSounds.Num()) { NextRumble = Clock + Random.FRandRange(7.f, 13.f) * (Beat >= 4 ? .6f : 1.f); PlayAt(RumbleSounds[Random.RandRange(0, RumbleSounds.Num() - 1)], TrRiftAt, 1.f, Random.FRandRange(.8f, 1.05f)); BeholderShake(GetWorld(), DesertWorld(L), .16f, 4000.f, 0); }
    TickPlates(Dt, TrUnder); if (bSeamsStale) BuildSeams();
    static const float Light[BeatCount] = {.0f, .08f, .22f, .34f, .5f, .7f, .9f};
    Swell = FMath::FInterpTo(Swell, IsHeld() ? 1.6f : Light[Beat], Dt, IsHeld() ? .5f : .9f); const float Beatn = Swell * (1.f + .07f * FMath::Sin(Age * 2.3f) + .05f * FMath::Sin(Age * 5.1f));
    if (RiftMat) RiftMat->SetScalarParameterValue(TEXT("Swell"), Beatn); RiftLight->SetIntensity(26000.f * Beatn);
    // the last line said: wherever he is on it, it takes him (a death first runs its course)
    if (IsHeld() && L.Z > TrTop - 200.f && Chuck->GetSanity() > 0 && !Chuck->IsAstral() && !Chuck->IsHelpless() && !Chuck->IsInFallCutscene()) Chuck->BeginDesertBlast(this);
}

// ---------------------------------------------------------------------------- the blast (DesertBlast.cpp)
FVector ADesertTrio::GetRiftAt() const { return TrRiftAt; }
void ADesertTrio::BreakApart(const FVector& Local)
{
    StopTalk(TalkLines()); bApart = true; ApartFrom = Local; ApartTime = 0.f; BlownAt = -1.f; FlashVeil->ClearAllMeshSections(); Seams->ClearAllMeshSections(); for (UProceduralMeshComponent* M : TearCards) M->SetVisibility(false, true); ATempleSanctumBattle* B = Battle.Get();
    for (int32 I = 0; I < Cells.Num(); ++I)
    {
        FCell& Q = Cells[I]; if (Q.State == EPlate::Gone || Shelf(Q.Column, Q.Row)) continue; Q.Time = 0.f; if (Q.State != EPlate::Taken && Q.State != EPlate::Falling) Q.Vel = FVector::ZeroVector; Q.State = EPlate::Falling; Q.Spin = FRotator(Random.FRandRange(-9.f, 9.f), Random.FRandRange(-6.f, 6.f), Random.FRandRange(-9.f, 9.f));
        Plates[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision); Dressing[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision); if (B && B->IsReady()) for (int32 K = 0; K < 4; ++K) B->Dust(DesertWorld(Q.Home + FVector(Q.Rim[K * TrEdgeN + 2], 4.)), FVector::UpVector, 1, 60.f);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRIO_APART from=%s"), *Local.ToCompactString());
}
void ADesertTrio::Blow()
{
    BlownAt = ApartTime; for (FCell& Q : Cells) if (Q.State == EPlate::Falling) { const FVector Out = (Q.Home - ApartFrom + FVector(0, 0, Random.FRandRange(-500.f, 1100.f))).GetSafeNormal(); Q.Vel += Out * Random.FRandRange(2600.f, 5200.f); Q.Spin *= 9.f; }
}
void ADesertTrio::TickApart(float Dt)
{
    if (bTakenAway) return; ApartTime += Dt; Swell = FMath::FInterpTo(Swell, BlownAt >= 0.f ? 7.f : 2.6f, Dt, BlownAt >= 0.f ? 5.f : .8f); if (RiftMat) RiftMat->SetScalarParameterValue(TEXT("Swell"), Swell); RiftLight->SetIntensity(26000.f * Swell);
    for (int32 I = 0; I < Cells.Num(); ++I)
    {
        FCell& Q = Cells[I]; if (Q.State != EPlate::Falling) continue; UProceduralMeshComponent* P = Plates[I]; FVector Out = Q.Home - ApartFrom; Out.Z = 0.; const float D = float(Out.Size()); Out = D > 1.f ? Out / D : FVector::ForwardVector;
        if (ApartTime < D / 5200.f) continue; Q.Time += Dt;   // (from him outward)
        if (BlownAt < 0.f) Q.Vel += (Out * (150.f + D * .09f) + FVector(0, 0, 210.f * (Noise(Q.Column * 2.3f + 5.f, Q.Row * 2.9f) - (D < 1500.f ? 1.1f : .42f)))) * Dt;
        P->SetRelativeLocation(P->GetRelativeLocation() + Q.Vel * Dt); P->AddLocalRotation(Q.Spin * Dt * FMath::Min(Q.Time, 1.6f));
    }
    for (int32 K = 0; K < Adrift.Num(); ++K) { const FVector Out = (AdriftHome[K] - TrRiftAt + FVector(3500, 0, 0)).GetSafeNormal(); AdriftHome[K] += Out * (BlownAt >= 0.f ? 3200.f : 190.f * ApartTime) * Dt; Adrift[K]->SetRelativeLocation(AdriftHome[K]); }
}
void ADesertTrio::TakeForFlight(TArray<FFlightPiece>& Out)
{
    bTakenAway = true; const int32 Said = Missing;
    for (int32 I = 0; I < Cells.Num(); ++I)
    {
        FCell& Q = Cells[I]; Q.World = I % TCount; const bool bTall = (I / TCount) % 3 != 2; BuildPlate(I, true); Dress(I, bTall); Plates[I]->SetVisibility(true, true); TArray<USceneComponent*> Kids; Plates[I]->GetChildrenComponents(true, Kids); Kids.Add(Plates[I]);
        for (USceneComponent* C : Kids) if (auto* Pr = Cast<UPrimitiveComponent>(C)) { Pr->SetCollisionEnabled(ECollisionEnabled::NoCollision); Pr->SetCullDistance(0.f); }
        Out.Add({Plates[I], Q.World, bTall ? 560.f : 310.f, false});
    }
    for (int32 K = 0; K < Adrift.Num(); ++K) Out.Add({Adrift[K], AdriftWorld[K], AdriftR[K] * 1.2f + 420.f, true});
    if (Missing > Said) UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING flight=%d"), Missing - Said);
}

void ADesertTrio::OnBeat(int32 K, int32 TrUnder)
{
    static const TCHAR* const Names[BeatCount] = {TEXT("opening"), TEXT("early"), TEXT("midpoint"), TEXT("climax"), TEXT("found_it"), TEXT("resolution"), TEXT("caught")};
    if (K && RumbleSounds.Num()) { PlayAt(RumbleSounds[K % RumbleSounds.Num()], TrRiftAt + FVector(-3500, 0, 0), 1.3f, .85f); BeholderShake(GetWorld(), DesertWorld(FVector(TrRiftAt.X - 5000., 2100., TrTop)), .3f + .08f * K, 9000.f, 1); }
    if (K == 2) ADesertMend::Ready(GetOwner());   // (the way home, made ready while they fight: a few pieces a frame)
    if (K >= 2 && K <= 4) Advance(K, TrUnder); if (K == 4) NextChurn = Clock + .8f;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRIO_BEAT %s clock=%.1f plates=%d west=%d east=%d churns=%d fallen=%d"), Names[K], Clock, GetCells(), EatenWest, EatenEast, Churns, Battle.IsValid() ? Battle->GetFallen() : 0);
}

// the rift takes the easternmost plate of every row, from his row outward; never his own, never the shelf
void ADesertTrio::Advance(int32 K, int32 TrUnder)
{
    const int32 Row = TrUnder == INDEX_NONE ? Ny / 2 : TrUnder / Nx;
    for (int32 R = 0; R < Ny; ++R) for (int32 N = 0, C = Nx - 1; C >= 0 && N < (K == 4 && (R < 2 || R > Ny - 3) ? 2 : 1); --C)
    {
        const int32 I = R * Nx + C; if (Cells[I].State != EPlate::Whole || Cells[I].Due >= 0.f) continue; if (I == TrUnder || Kept(C, R)) break;
        Cells[I].Due = Clock + .35f + .45f * FMath::Abs(R - Row) + .8f * N; Cells[I].bEast = true; ++N;
    }
}

void ADesertTrio::Shake(int32 I, bool bEast, float After)
{
    FCell& Q = Cells[I]; Q.State = EPlate::Shaking; Q.Time = -After; Q.bEast = bEast; Q.Due = -1.f; if (Age - SoundAt > .12f && CrackSounds.Num()) { SoundAt = Age; PlayAt(CrackSounds[I % CrackSounds.Num()], Q.Home, .8f, Random.FRandRange(.8f, 1.15f)); }
    if (ATempleSanctumBattle* B = Battle.Get(); B && B->IsReady()) for (int32 K = 0; K < 4; ++K) B->Dust(DesertWorld(Q.Home + FVector(Q.Rim[K * TrEdgeN + 2], 4.)), FVector::UpVector, 2, 46.f);
}

void ADesertTrio::TickPlates(float Dt, int32 TrUnder)
{
    for (int32 I = 0; I < Cells.Num(); ++I)
    {
        FCell& Q = Cells[I]; UProceduralMeshComponent* P = Plates[I];
        if (Q.State == EPlate::Whole) { if (Q.Due >= 0.f && Clock >= Q.Due) { if (I == TrUnder) Q.Due = -1.f; else Shake(I, true, 0.f); } continue; }
        if (Q.State == EPlate::Gone) continue; Q.Time += Dt;
        if (Q.State == EPlate::Shaking)
        {
            // it cracks loose and shivers a second and a half first: time to get off it (still under him, so his footing is not shaken)
            if (Q.bEast && I == TrUnder) { Q.State = EPlate::Whole; Q.Due = -1.f; P->SetRelativeLocation(Q.Home); continue; }   // (he stepped onto it: the rift leaves it)
            if (I != TrUnder) P->SetRelativeLocation(Q.Home + FVector(1.4f * FMath::Sin(Q.Time * 61.f), 1.4f * FMath::Sin(Q.Time * 53.f), -4.f * FMath::Clamp(Q.Time, 0.f, 1.f)));
            if (Q.Time < 1.5f) continue;
            Q.State = Q.bEast ? EPlate::Taken : EPlate::Falling; Q.Time = 0.f; Q.Vel = FVector::ZeroVector; Q.Spin = FRotator(Random.FRandRange(-14.f, 14.f), Random.FRandRange(-9.f, 9.f), Random.FRandRange(-14.f, 14.f)); ++(Q.bEast ? EatenEast : EatenWest); UnderHim += Q.bEast && I == TrUnder; bSeamsStale = true;
            for (int32 K = 0; K < Tears.Num(); ++K) if (Tears[K].Cell == I) TearCards[K]->SetVisibility(false, true);
            if (FallSounds.Num()) PlayAt(FallSounds[I % FallSounds.Num()], Q.Home, .8f, Random.FRandRange(.75f, 1.05f));
        }
        // down into the Sea, or drawn up and away into the light, coming apart from the floor as it goes
        if (Q.Time > .5f && P->GetCollisionEnabled() != ECollisionEnabled::NoCollision) { P->SetCollisionEnabled(ECollisionEnabled::NoCollision); Dressing[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
        if (Q.State == EPlate::Falling) Q.Vel.Z -= 760.f * Dt; else Q.Vel += ((TrRiftAt + FVector(0, 0, 2100.f) - P->GetRelativeLocation()).GetSafeNormal() * 620.f + FVector(0, 0, Q.Time < .8f ? 120.f : 0.f)) * Dt;
        P->SetRelativeLocation(P->GetRelativeLocation() + Q.Vel * Dt); P->AddLocalRotation(Q.Spin * Dt * FMath::Min(Q.Time, 2.f));
        const FVector At = P->GetRelativeLocation(); const float Left = Q.State == EPlate::Taken ? float(TrRiftAt.X - At.X) / 4200.f : 1.f; if (Left < 1.f) P->SetRelativeScale3D(FVector(FMath::Clamp(Left, .02f, 1.f)));
        if (At.Z < -3700.f || Left < .06f || Q.Time > 14.f) { Q.State = EPlate::Gone; P->SetVisibility(false, true); }
    }
}

// a stretch of the floor is another world's all at once: the ground only, never a wall, never a hole
void ADesertTrio::Churn(int32 TrUnder)
{
    const int32 W = Random.RandRange(2, 4), H = Random.RandRange(2, 3), C0 = Random.RandRange(4, Nx - 3 - W), R0 = Random.RandRange(0, Ny - H); int32 To = Random.RandRange(0, TCount - 1); if (Cells[R0 * Nx + C0].World == To) To = (To + 1 + Random.RandRange(0, TCount - 2)) % TCount; int32 N = 0;
    for (int32 R = R0; R < R0 + H; ++R) for (int32 C = C0; C < C0 + W; ++C) { const int32 I = R * Nx + C; FCell& Q = Cells[I]; if (Q.State != EPlate::Whole || Q.World == To) continue; Q.World = To; BuildPlate(I, false); Dress(I, false); ++N; }
    if (!N) return; ++Churns; bSeamsStale = true;
    // its outline flashes up in the oil slick for a third of a second
    FMapSurf S; auto Line = [&](const FVector2D& A, const FVector2D& B) { const int32 V = S.V.Num(); const FVector Sd(-(B - A).GetSafeNormal().Y, (B - A).GetSafeNormal().X, 0.); constexpr int32 K = 6; for (int32 J = 0; J <= K; ++J) { const FVector Q(TrBreak(A, B, float(J) / K), TrTop + 1.); S.Vert(Q, Sd, FVector2D(.2f + .6f * J / K, 0.f), FColor::White); S.Vert(Q + FVector(0, 0, 190.f), Sd, FVector2D(.2f + .6f * J / K, 1.f), FColor::White); } for (int32 J = 0; J < K; ++J) { const int32 P = V + J * 2; S.Quad(P, P + 1, P + 3, P + 2); S.Quad(P, P + 2, P + 3, P + 1); } };
    for (int32 C = C0; C < C0 + W; ++C) { Line(TrNode(C, R0), TrNode(C + 1, R0)); Line(TrNode(C, R0 + H), TrNode(C + 1, R0 + H)); } for (int32 R = R0; R < R0 + H; ++R) { Line(TrNode(C0, R), TrNode(C0, R + 1)); Line(TrNode(C0 + W, R), TrNode(C0 + W, R + 1)); }
    TrSection(FlashVeil, 0, S, Asset<UMaterialInterface>(TrVeilPath), false); FlashLeft = .35f; if (Age - SoundAt > .3f && CrackSounds.Num()) { SoundAt = Age; PlayAt(CrackSounds[Churns % CrackSounds.Num()], FVector(TrNode(C0 + W / 2, R0 + H / 2), TrTop), .45f, 1.5f); }
}

// ============================================================================ the fight on it: the temple's battle, its third site
namespace
{
    TWeakObjectPtr<ATempleSanctumBattle> TheDesertBattle;
    constexpr int32 HordePool = 14, HordeUp = 9;   // (2D: 18 at most; this many skinned men stand on this machine)
    constexpr float OrcTouch = 58.f;
    float YawTo(const FVector& A, const FVector& B) { return static_cast<float>((B - A).GetSafeNormal2D().Rotation().Yaw); }
}

ATempleSanctumBattle* ATempleSanctumBattle::GetDesert(const UWorld* World) { ATempleSanctumBattle* B = TheDesertBattle.Get(); return B && B->GetWorld() == World ? B : nullptr; }

void ATempleSanctumBattle::BeginDesert()
{
    TheDesertBattle = this; Random.Initialize(20261225); Floor = static_cast<float>(DesertWorld(FVector(0, 0, TrTop)).Z); Beholder = DesertWorld(TrWebAt);   // (what they look to between blows)
}

void ATempleSanctumBattle::SpawnDesertCast()
{
    UWorld* World = GetWorld(); FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    for (int32 R = 0; R < 3; ++R)
    {
        const FVector Feet = DesertWorld(FVector(TrHeroAt[R], TrTop)); const float Yaw = R == 1 ? YawTo(Feet, DesertWorld(TrWebAt)) : YawTo(Feet, DesertWorld(FVector(178500.f, TrHeroAt[R].Y + (R ? -250.f : 250.f), TrTop)));   // (the two of them to the west, between it and him)
        auto* H = World->SpawnActor<ATempleHero>(Feet + FVector(0, 0, ATempleHero::HalfHeight + 1), FRotator(0, Yaw, 0), P); if (!H) continue;
        H->Setup(static_cast<ATempleHero::ERole>(R), this, HeroMeshes[R], HeroClips[R]); H->SetHome(Feet, Yaw); Heroes.Add(H);
    }
    if (auto* Seal = World->SpawnActor<ATempleSeal>(FVector::ZeroVector, FRotator::ZeroRotator, P))
    {
        Seal->Setup(this, SealWebMat, BeholderFx.IsValidIndex(0) ? BeholderFx[0] : nullptr, BeholderFx.IsValidIndex(2) ? BeholderFx[2] : nullptr, Plane); Seal->PlaceUpright(DesertWorld(TrWebAt), TrWebR); TheSeal = Seal; if (ATempleHero* Wz = GetHero(1)) Wz->Rest();
    }
    for (int32 K = 0; K < HordePool; ++K)
    {
        FTempleSkeletonPost Post; Post.Kind = 4; Post.bAxe = K % 2 == 1; Post.Space = TEXT("desert_trio"); Post.bDormant = true; Post.Feet = DesertWorld(FVector(TrReturnAt.X + K * 3.f, TrReturnAt.Y, TrTop + 20.f)); Post.Leash = FBox2D(FVector2D(TrX0, TrY0), FVector2D(TrX0 + 7500., TrY0 + 5000.));
        if (ATempleSkeleton* S = ATempleSkeleton::SpawnAt(World, Post)) { S->SetSanctum(this); S->Park(); Pool.Add(S); }
    }
    TArray<AActor*> Lit = {this}; for (const auto& H : Heroes) if (H.IsValid()) Lit.Add(H.Get()); if (TheSeal.IsValid()) Lit.Add(TheSeal.Get());
    for (AActor* A : Lit) { TArray<UPrimitiveComponent*> Pr; A->GetComponents(Pr); for (auto* C : Pr) C->SetLightingChannels(true, false, false); TArray<ULightComponent*> Li; A->GetComponents(Li); for (auto* C : Li) C->SetLightingChannels(true, false, false); }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRIO_CAST heroes=%d orcs=%d seal=%d"), Heroes.Num(), Pool.Num(), TheSeal.IsValid());
}

void ATempleSanctumBattle::ClearHorde() { ClearFlying(); for (const auto& W : Pool) if (ATempleSkeleton* S = W.Get()) S->Park(); NextWake = 0.f; }

void ATempleSanctumBattle::TickDesert(float Dt, AChuckCharacter* Chuck, const FVector& Eye)
{
    ADesertTrio* Trio = ADesertTrio::Get(GetWorld()); const bool bWas = bActive; const FVector Cl = Chuck ? DesertLocal(Chuck->GetActorLocation()) : FVector::ZeroVector;
    bActive = Trio && Chuck && InDesert(Chuck->GetActorLocation()) && Cl.X > 174000.f;
    if (bActive != bWas || !bTickModeSet)
    {
        bTickModeSet = true; const EVisibilityBasedAnimTickOption Mode = bActive ? EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones : EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
        for (const auto& S : Pool) if (S.IsValid()) S->GetMesh()->VisibilityBasedAnimTickOption = Mode; for (const auto& H : Heroes) if (H.IsValid()) H->GetMesh()->VisibilityBasedAnimTickOption = Mode;
    }
    const float Now = static_cast<float>(GetWorld()->GetTimeSeconds()); int32 Up = 0, On[3] = {};
    for (const auto& Wk : Pool)
    {
        ATempleSkeleton* S = Wk.Get(); if (!S || S->IsParked()) continue; const FVector At = S->GetActorLocation();
        if (At.Z < Floor - 1500.f || S->TickSink(Dt)) { for (int32 K = Skulls.Num() - 1; K >= 0; --K) if (Skulls[K].Owner == Wk) Skulls.RemoveAt(K); if (At.Z < Floor - 1500.f) ++HordeLost; S->Park(); continue; }
        if (!S->IsUp()) continue; ++Up; for (int32 R = 0; R < 3; ++R) On[R] += S->GetFoe() == GetHero(R);
        // running into one of them costs him: they do not turn for him, he is only in the way
        if (Chuck && S->IsStanding() && FVector::Dist2D(At, Chuck->GetActorLocation()) < OrcTouch && FMath::Abs(Chuck->GetActorLocation().Z - Floor - 34.f) < 120.f && !Chuck->IsAstral() && Chuck->TakeBite(At, 1)) { ++HordeTouches; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRIO_TOUCH sanity=%d"), Chuck->GetSanity()); }
    }
    PeakUp = FMath::Max(PeakUp, Up);
    // out of the tears, one after another: at the fighter or the ranger (never the wizard: that is what the two of them are for)
    if (bActive && bWaves && Trio->IsHordeOn() && Up < HordeUp && Now >= NextWake && Trio->GetTears() > 0)
    {
        ATempleSkeleton* Free = nullptr; for (const auto& S : Pool) if (S.IsValid() && S->IsParked()) { Free = S.Get(); break; }
        int32 T = Random.RandRange(0, 3); FVector Feet; float Yaw = 0.f; for (int32 K = 0; K < 4 && !Trio->TearAt(T, Feet, Yaw); ++K) T = (T + 1) % 4;
        if (Free && Trio->TearAt(T, Feet, Yaw))
        {
            const int32 R = On[0] <= On[2] + (Random.FRand() < .5f ? 1 : 0) ? 0 : 2; const FVector N = FRotator(0, Yaw, 0).Vector(); FTempleSkeletonPost Post; Post.Kind = 4; Post.Space = TEXT("desert_trio"); Post.Feet = Feet + FVector(-N.Y, N.X, 0.) * Random.FRandRange(-45.f, 45.f); Post.Yaw = Yaw; Post.Leash = FBox2D(FVector2D(TrX0, TrY0), FVector2D(TrX0 + 7500., TrY0 + 5000.));
            Free->Charge(Post, GetHero(R)); Trio->TearFlash(T); ++WakeCount;
        }
        NextWake = Now + (Trio->GetClock() < 5.f ? .7f : Random.FRandRange(1.1f, 2.f));
    }
    if (Trio && !Trio->IsHordeOn() && Trio->IsRunning() && !bHordeStopped) { bHordeStopped = true; for (const auto& S : Pool) if (S.IsValid() && S->IsUp()) S->SetFoe(nullptr); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TRIO_HORDE_STOPS up=%d fallen=%d"), Up, Fallen); }
    if (Trio && Trio->IsHordeOn()) bHordeStopped = false;
    TickFlying(Dt, Eye); Draw(Eye);
}
