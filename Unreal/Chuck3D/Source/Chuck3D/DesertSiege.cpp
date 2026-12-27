// The siege (see DesertSiege.h).
#include "DesertSiege.h"
#include "DesertRedDragon.h"
#include "DesertSetting.h"
#include "DesertTrio.h"
#include "FeyMesh.h"
#include "ChuckCharacter.h"
#include "ChuckFlames.h"
#include "SkeletonClipData.h"
#include "TempleBeholder.h"
#include "TempleHero.h"
#include "TempleSanctumBattle.h"
#include "TempleSkeleton.h"
#include "ProceduralMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace SiegeData
{
    constexpr float FloorTop = 976.f, ManScale = 1.04f, MarchSpeed = 100.f, PushSpeed = 74.f;   // (2D: 30 and 26 px/s to his walk of 80)
    constexpr int32 ArcherCount = 5, CrewCount = 2, ShotPool = 18, RockPool = 5, BallPool = 24, FlamePool = 72;
    const FVector Nowhere(0., 0., -90000.);
    // where the archers come out (a tear that stays) and stand: over floor that is never taken, a long bowshot back from the three
    const FVector2D ArcherWay[ArcherCount][2] = {{{179480, 4180}, {180350, 4330}}, {{179480, 4180}, {181080, 4180}}, {{179480, 4180}, {181800, 4360}}, {{179760, -20}, {180760, 0}}, {{179760, -20}, {181680, -40}}};
    const FVector2D CatFrom(179760, -60), CatPost(179930, 450); constexpr float CatYaw0 = 74.f, CatYaw1 = 51.f;
    const FVector2D Holder[3] = {{181560, 2560}, {182120, 2100}, {181620, 1560}};
    constexpr float RockR = 31.f, RockFlight = 1.25f, RockRoll = 185.f, RockEvery = 3.4f, ArrowSpeed = 1500.f;
    const float RockLand[] = {.42f, .58f, .34f, .5f, .64f}, RockWide[] = {0.f, 150.f, -150.f, 75.f, -75.f};
    const FColor Oak(142, 112, 84, 232), OakDark(104, 80, 60, 232), Iron(52, 50, 50, 255), Char(30, 25, 22, 232);
    const FVector PivotAt(-18.f, 0.f, 118.f); constexpr float ArmLong = 196.f;
    float Soft(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); }
    // a straight bar from A to B, W by H across
    void Bar(FMapSurf& S, const FVector& A, const FVector& B, float W, float H, const FColor& C)
    {
        const FVector D = (B - A).GetSafeNormal(), Sd = FVector::CrossProduct(FMath::Abs(D.Z) > .95 ? FVector::ForwardVector : FVector::UpVector, D).GetSafeNormal(), Up = FVector::CrossProduct(D, Sd);
        auto P = [&](const FVector& E, float X, float Y) { return E + Sd * (X * W) + Up * (Y * H); };
        S.Face(P(A, -1, 1), P(B, -1, 1), P(B, 1, 1), P(A, 1, 1), Up, C); S.Face(P(A, -1, -1), P(B, -1, -1), P(B, 1, -1), P(A, 1, -1), -Up, C); S.Face(P(A, 1, -1), P(B, 1, -1), P(B, 1, 1), P(A, 1, 1), Sd, C); S.Face(P(A, -1, -1), P(B, -1, -1), P(B, -1, 1), P(A, -1, 1), -Sd, C);
        S.Face(P(B, -1, -1), P(B, 1, -1), P(B, 1, 1), P(B, -1, 1), D, C); S.Face(P(A, -1, -1), P(A, 1, -1), P(A, 1, 1), P(A, -1, 1), -D, C);
    }
    void Put(UProceduralMeshComponent* M, FMapSurf& S, UMaterialInterface* Mat) { M->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); if (Mat) M->SetMaterial(0, Mat); }
    // a lump of stone: a ball with its surface worn in broad flats
    void Lump(FMapSurf& S, float R, float Seed, const FColor& C, float Rough)
    {
        constexpr int32 Nu = 20, Nv = 12; auto At = [&](int32 U, int32 V) { const float A = UE_TWO_PI * (U % Nu) / Nu, B = UE_PI * V / Nv; const FVector D(FMath::Sin(B) * FMath::Cos(A), FMath::Sin(B) * FMath::Sin(A), FMath::Cos(B)); const float W = FMath::PerlinNoise3D(D * 1.7 + FVector(Seed)) + .45f * FMath::PerlinNoise3D(D * 4.1 + FVector(Seed * 2.f)); return D * (R * (1.f + Rough * W)); };
        const int32 B0 = S.V.Num(); for (int32 V = 0; V <= Nv; ++V) for (int32 U = 0; U <= Nu; ++U) { const FVector P = At(U, V); FVector N = FVector::CrossProduct(At(U + 1, V) - At(U + Nu - 1, V), At(U, FMath::Min(V + 1, Nv)) - At(U, FMath::Max(V - 1, 0))).GetSafeNormal(); if (N.IsNearlyZero()) N = P.GetSafeNormal(); if ((N | P) < 0.) N = -N; S.Vert(P, N, FVector2D(U * .25, V * .2), C); }
        for (int32 V = 0; V < Nv; ++V) for (int32 U = 0; U < Nu; ++U) { const int32 A = B0 + V * (Nu + 1) + U, D = A + Nu + 1; const FVector N = S.V[A] + S.V[D + 1]; S.TriFacing(A, A + 1, D + 1, N); S.TriFacing(A, D + 1, D, N); }
    }
}

template<class T> T* ADesertSiege::Load(const TCHAR* Path)
{
    if (auto* Known = Assets.Find(FName(Path))) return Cast<T>(Known->Get());
    T* A = LoadObject<T>(nullptr, Path); if (!A) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), Path); } Assets.Add(FName(Path), A); return A;
}

ADesertSiege::ADesertSiege() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

ADesertSiege* ADesertSiege::Spawn(ADesertSetting* Setting, ADesertTrio* InTrio)
{
    FActorSpawnParameters P; P.Owner = Setting; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* S = Setting->GetWorld()->SpawnActor<ADesertSiege>(DesertOrigin(), FRotator::ZeroRotator, P); if (S) { S->Trio = InTrio; S->Build(); } return S;
}

void ADesertSiege::Build()
{
    using namespace SiegeData; Rand.Initialize(20261225); auto* Wood = Load<UMaterialInterface>(TEXT("/Game/Art/Desert/M_DesertCourt.M_DesertCourt")); auto* Stone = Load<UMaterialInterface>(TEXT("/Game/Art/Desert/M_DesertWeatheredRock.M_DesertWeatheredRock")); auto* Scorch = Load<UMaterialInterface>(TEXT("/Game/Art/Desert/M_DesertScorch.M_DesertScorch"));
    auto Proc = [this](const TCHAR* Name, int32 K, USceneComponent* On, bool bShadow = true) { auto* P = NewObject<UProceduralMeshComponent>(this, *FString::Printf(TEXT("%s%d"), Name, K)); P->SetupAttachment(On); P->SetMobility(EComponentMobility::Movable); P->SetCollisionEnabled(ECollisionEnabled::NoCollision); P->SetCastShadow(bShadow); P->bUseAsyncCooking = false; P->RegisterComponent(); return P; };
    // ---- the men: orcs' bodies on the skeletons' rig, the townspeople's walk and stand
    auto* Body = Load<USkeletalMesh>(TEXT("/Game/Art/Desert/Creatures/SK_OrcBow.SK_OrcBow")); TMap<FName, UAnimSequence*> Clips; const FString Dir = TEXT("/Game/Characters/Skeleton/Animations/AS_Skeleton_");
    for (const auto& C : {TPair<const TCHAR*, const TCHAR*>(TEXT("Walk"), TEXT("WalkKnight")), TPair<const TCHAR*, const TCHAR*>(TEXT("Idle"), TEXT("IdleKnight")), TPair<const TCHAR*, const TCHAR*>(TEXT("Collapse"), TEXT("Collapse"))}) Clips.Add(C.Key, Load<UAnimSequence>(*(Dir + C.Value + TEXT(".AS_Skeleton_") + C.Value)));
    FVector Forward = FVector::ForwardVector;
    if (Body)
    {
        const FReferenceSkeleton& Ref = Body->GetRefSkeleton(); auto Cs = [&](const TCHAR* N) { FTransform T = FTransform::Identity; for (int32 I = Ref.FindBoneIndex(N); I != INDEX_NONE; I = Ref.GetParentIndex(I)) T = T * Ref.GetRefBonePose()[I]; return T.GetLocation(); };
        Forward = Cs(TEXT("ball_l")) + Cs(TEXT("ball_r")) - Cs(TEXT("foot_l")) - Cs(TEXT("foot_r")); Forward.Z = 0.; Forward = Forward.GetSafeNormal(); BodyBearing = float(Forward.Rotation().Yaw);
    }
    for (int32 I = 0; I < ArcherCount + CrewCount; ++I)
    {
        auto* M = NewObject<USkeletalMeshComponent>(this, *FString::Printf(TEXT("SiegeOrc%d"), I)); M->SetupAttachment(RootComponent); M->SetSkinnedAssetAndUpdate(Body); M->SetAnimInstanceClass(USkeletonAnimInstance::StaticClass()); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetRelativeScale3D(FVector(ManScale)); M->SetBoundsScale(1.6f); M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; M->RegisterComponent(); Bodies.Add(M);
        FMan& Q = Men.AddDefaulted_GetRef(); Q.bArcher = I < ArcherCount; Q.Anim.Init(M, Clips, SkeletonClipData::WalkKnightSpeed * SkeletonClipData::WalkKnightLength, Forward);
        if (Q.bArcher) { Bows.Add(Proc(TEXT("SiegeBow"), I, RootComponent)); auto* A = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("SiegeNocked%d"), I)); A->SetupAttachment(RootComponent); A->SetStaticMesh(Load<UStaticMesh>(TEXT("/Game/Characters/Heroes/Props/SM_HeroArrow.SM_HeroArrow"))); A->SetCollisionEnabled(ECollisionEnabled::NoCollision); A->RegisterComponent(); Nocked.Add(A); }
    }
    for (int32 I = 0; I < ShotPool; ++I) { auto* A = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("SiegeArrow%d"), I)); A->SetupAttachment(RootComponent); A->SetStaticMesh(Load<UStaticMesh>(TEXT("/Game/Characters/Heroes/Props/SM_HeroArrow.SM_HeroArrow"))); A->SetCollisionEnabled(ECollisionEnabled::NoCollision); A->SetRelativeScale3D(FVector(1.15f)); A->RegisterComponent(); ShotMeshes.Add(A); Flying.AddDefaulted(); }
    // ---- the catapult, its rocks and their shadows on the floor
    Frame = Proc(TEXT("SiegeCatapult"), 0, RootComponent); Arm = Proc(TEXT("SiegeArm"), 0, Frame); Arm->SetRelativeLocation(PivotAt);
    for (int32 K = 0; K < 4; ++K) { auto* W = Proc(TEXT("SiegeWheel"), K, Frame); W->SetRelativeLocation(FVector(K < 2 ? 82.f : -92.f, K % 2 ? 78.f : -78.f, 36.f)); Wheels.Add(W); }
    BuildCatapult(false);
    // (2026-12-27, the user: "give the catapult collision object") the same timbers as boxes, riding with it
    auto Solid = [this](USceneComponent* On, const FVector& A, const FVector& B, float W, float H) { auto* X = NewObject<UBoxComponent>(this, *FString::Printf(TEXT("SiegeSolid%d"), CatSolid.Num())); X->SetupAttachment(On); X->SetMobility(EComponentMobility::Movable); X->SetBoxExtent(FVector(FMath::Max(1.f, float(FVector::Dist(A, B)) * .5f), W, H)); X->SetCollisionProfileName(TEXT("BlockAll")); X->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); X->SetCollisionEnabled(ECollisionEnabled::NoCollision); X->SetCanEverAffectNavigation(false); X->SetRelativeLocationAndRotation((A + B) * .5, FRotationMatrix::MakeFromX((B - A).GetSafeNormal()).Rotator()); X->SetHiddenInGame(true); X->RegisterComponent(); CatSolid.Add(X); };
    Solid(Frame, {-141, 0, 29}, {133, 0, 29}, 67.f, 29.f);                                                                       // (its bed, down to the floor: he does not fit under it)
    for (const float Sd : {-1.f, 1.f}) { Solid(Frame, {26, 58 * Sd, 56}, {26, 58 * Sd, 214}, 9.f, 10.f); Solid(Frame, {-112, 58 * Sd, 58}, {20, 58 * Sd, 192}, 7.f, 8.f); Solid(Frame, {118, 58 * Sd, 56}, {32, 58 * Sd, 168}, 7.f, 7.f); for (const float X : {82.f, -92.f}) Solid(Frame, {X - 30.f, 78 * Sd, 34}, {X + 30.f, 78 * Sd, 34}, 9.f, 34.f); }
    Solid(Frame, {-18, -56, 118}, {-18, 56, 118}, 13.f, 13.f); Solid(Frame, {-155, -46, 66}, {-155, 46, 66}, 18.f, 21.f); Solid(Frame, {26, -66, 196}, {26, 66, 196}, 9.f, 10.f); Solid(Arm, {-ArmLong, 0, 0}, {28, 0, 0}, 9.f, 10.f);
    for (int32 K = 0; K < RockPool; ++K)
    {
        Rocks.AddDefaulted(); auto* M = Proc(TEXT("SiegeRock"), K, RootComponent); FMapSurf S; Lump(S, RockR, 3.7f * K + 1.3f, FColor(208, 190, 170, 255), .34f); Put(M, S, Stone); RockMeshes.Add(M);
        auto* D = Proc(TEXT("SiegeShade"), K, RootComponent, false); FMapSurf Q; const int32 Mid = Q.Vert(FVector::ZeroVector, FVector::UpVector, FVector2D::ZeroVector, FColor(0, 0, 0, 235)); for (int32 J = 0; J <= 28; ++J) for (int32 R = 1; R <= 2; ++R) { const float A = UE_TWO_PI * J / 28; Q.Vert(FVector(FMath::Cos(A), FMath::Sin(A), 0.) * (R == 1 ? 26. : 46.), FVector::UpVector, FVector2D(FMath::Cos(A), FMath::Sin(A)) * R * .3, FColor(0, 0, 0, R == 1 ? 215 : 0)); }
        for (int32 J = 0; J < 28; ++J) { const int32 A = Mid + 1 + J * 2; Q.TriFacing(Mid, A, A + 2, FVector::UpVector); Q.TriFacing(A, A + 1, A + 3, FVector::UpVector); Q.TriFacing(A, A + 3, A + 2, FVector::UpVector); } Put(D, Q, Scorch); D->SetTranslucentSortPriority(3); RockShades.Add(D);
    }
    // ---- the dragon's fire: the line on the floor, the balls, the flames of both (the flipbook fire every brazier uses)
    LaneMesh = Proc(TEXT("SiegeLane"), 0, RootComponent, false); LaneMesh->SetTranslucentSortPriority(1);
    for (int32 K = 0; K < BallPool; ++K) { Balls.AddDefaulted(); auto* M = Proc(TEXT("SiegeBall"), K, RootComponent, false); FMapSurf S; Lump(S, 19.f, K * 1.9f, FColor(255, 0, 0, 255), .3f); Put(M, S, Scorch); BallMeshes.Add(M); }
    for (int32 K = 0; K < 4; ++K) { auto* L = NewObject<UPointLightComponent>(this, *FString::Printf(TEXT("SiegeLight%d"), K)); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f); L->SetLightColor(FLinearColor(1.f, .46f, .14f)); L->SetAttenuationRadius(1300.f); L->SetSourceRadius(60.f); L->SetCastShadows(false); L->RegisterComponent(); FireLights.Add(L); }
    if (AChuckFlames* Fire = AChuckFlames::Get(GetWorld())) for (int32 K = 0; K < FlamePool; ++K) { FlameIds.Add(Fire->AddMoving(this, Nowhere, K % 3 == 2 ? 90.f : 115.f, K % 3 == 2 ? 120.f : 165.f)); FreeFlames.Add(K); } else ++Missing;
    for (const TCHAR* N : {TEXT("SFX_ShipCreak_00"), TEXT("SFX_ShipCreak_01"), TEXT("SFX_ShipCreak_02"), TEXT("SFX_ShipCreak_03"), TEXT("SFX_TempleSlabFall_00"), TEXT("SFX_TempleSlabFall_01"), TEXT("SFX_TempleRunFireRoar_00"), TEXT("SFX_TempleRunFireRoar_01"), TEXT("SFX_HeroSwordWhoosh_00"), TEXT("SFX_DragonBreath_00")}) Load<USoundBase>(*FString::Printf(TEXT("/Game/Art/Audio/SFX/%s.%s"), N, N));
    Far = NewObject<USoundAttenuation>(this); Far->Attenuation.bSpatialize = true; Far->Attenuation.bAttenuate = true; Far->Attenuation.AttenuationShapeExtents = FVector(700.f); Far->Attenuation.FalloffDistance = 5200.f;
    FActorSpawnParameters P; P.Owner = GetOwner(); P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Dragon = GetWorld()->SpawnActor<ADesertRedDragon>(DesertWorld(FVector(170000, 2000, 6000)), FRotator::ZeroRotator, P); if (!Dragon || !Dragon->Prepare()) ++Missing;
    bBuilt = true; bUsed = true; Reset(); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SIEGE_BUILT men=%d flames=%d missing=%d"), Men.Num(), FlameIds.Num(), Missing);
}

// a mangonel on four wheels: two long sills, cross-beams, an upright frame with its stop bar, the twisted-rope axle, braces, iron at the joints
void ADesertSiege::BuildCatapult(bool bBurnt)
{
    using namespace SiegeData; FMapSurf S, A; auto C = [&](const FColor& Q) { return bBurnt ? Char : Q; }; auto* Wood = Load<UMaterialInterface>(TEXT("/Game/Art/Desert/M_DesertCourt.M_DesertCourt"));
    for (float Sd : {-1.f, 1.f})
    {
        Bar(S, {-140, 58 * Sd, 46}, {132, 58 * Sd, 46}, 9.f, 12.f, C(Oak)); Bar(S, {26, 58 * Sd, 50}, {26, 58 * Sd, 214}, 8.f, 9.f, C(Oak)); Bar(S, {-112, 58 * Sd, 58}, {20, 58 * Sd, 192}, 6.f, 7.f, C(OakDark)); Bar(S, {118, 58 * Sd, 56}, {32, 58 * Sd, 168}, 6.f, 6.f, C(OakDark));
        S.Box({26, 58.f * Sd, 206}, {11, 10.5f, 5}, 0.f, C(Iron)); S.Box({-18, 58.f * Sd, 118}, {15, 13, 15}, 0.f, C(Iron)); Bar(S, {-18, 58 * Sd, 60}, {-18, 58 * Sd, 106}, 7.f, 8.f, C(Oak)); S.Box({-136, 58.f * Sd, 46}, {5, 11, 13.5f}, 0.f, C(Iron)); S.Box({128, 58.f * Sd, 46}, {5, 11, 13.5f}, 0.f, C(Iron));
    }
    for (float X : {-126.f, -50.f, 60.f, 120.f}) Bar(S, {X, -58, 46}, {X, 58, 46}, 7.f, 9.f, C(OakDark));
    if (!bBurnt) { Bar(S, {26, -66, 196}, {26, 66, 196}, 9.f, 10.f, C(Oak)); Bar(S, {36, -40, 196}, {36, 40, 196}, 4.f, 9.f, FColor(150, 128, 98, 255)); }
    for (int32 K = 0; K < 9; ++K) { const float Y0 = -56.f + 112.f * K / 9; Bar(S, {-18 + (K % 2 ? 5.f : -5.f), Y0, 118 + (K % 3 - 1) * 4.f}, {-18 + (K % 2 ? -5.f : 5.f), Y0 + 14, 118 - (K % 3 - 1) * 4.f}, 6.5f, 6.5f, C(FColor(168, 142, 104, 255))); }
    for (float X : {82.f, -92.f}) Bar(S, {X, -84, 36}, {X, 84, 36}, 4.5f, 4.5f, C(Iron)); Bar(S, {-168, -46, 84}, {-168, 46, 84}, 4.f, 4.f, C(Oak)); for (float Sd : {-1.f, 1.f}) Bar(S, {-138, 40 * Sd, 48}, {-168, 40 * Sd, 86}, 4.f, 4.f, C(OakDark));
    S.LatheSmooth({-120, 0, 58}, TArray<FVector2D>{{0, 13}, {9, 12}, {12, 0}, {9, -12}, {0, -13}}, 12, C(OakDark), 2);
    Put(Frame, S, Wood);
    // (its long end back along -X at rest, a cup on it; hub at the axle)
    Bar(A, {30, 0, 0}, {-ArmLong + 26, 0, 0}, 8.f, 9.f, C(Oak)); for (float X : {-40.f, -84.f, -128.f}) A.Box({X, 0, 0}, {5, 9.6f, 10.6f}, 0.f, C(Iron)); const FVector2D Cup[] = {{27, 22}, {33, 22}, {30, 4}, {18, -9}, {0, -11}}; A.LatheSmooth({-ArmLong + 4, 0, 6}, Cup, 16, C(OakDark), 3); const FVector2D In[] = {{0, -2}, {16, 1}, {26, 11}, {28, 22}}; { const int32 B0 = A.V.Num(); A.LatheSmooth({-ArmLong + 4, 0, 6}, In, 16, C(OakDark), 3); for (int32 K = B0; K < A.V.Num(); ++K) A.N[K] = (A.N[K].Z < 0. ? -A.N[K] : A.N[K]); }
    Put(Arm, A, Wood);
    for (UProceduralMeshComponent* W : Wheels)
    {
        FMapSurf Q; const FVector2D Tyre[] = {{36, 6}, {37, 0}, {36, -6}}, Disc[] = {{0, 5}, {35.5f, 5}, {36, -5}, {0, -5}}, Hub[] = {{0, 13}, {8, 12}, {9, -12}, {0, -13}}; Q.Lathe(FVector::ZeroVector, Disc, 22, C(Oak)); Q.Lathe(FVector::ZeroVector, Tyre, 22, C(Iron)); Q.Lathe(FVector::ZeroVector, Hub, 12, C(Iron)); for (float X : {-13.f, 13.f}) Q.Box({X, 0, 0}, {1.f, 33, 5.6f}, 0.f, C(OakDark));
        for (int32 K = 0; K < Q.V.Num(); ++K) { auto R = [](FVector& P) { P = FVector(P.X, P.Z, -P.Y); }; R(Q.V[K]); R(Q.N[K]); R(Q.Tan[K].TangentX); } Put(W, Q, Wood);
    }
}

// solid from the moment it stands clear of him; the arm only while it lies still, the cross-bar and one wheel only until it burns
void ADesertSiege::SolidCatapult(AChuckCharacter* Chuck)
{
    if (!bCatOut || !Chuck || CatSolid.Num() < 15) return;
    if (!bCatSolid) { const FVector L = FRotator(0, CatYaw, 0).UnrotateVector(DesertLocal(Chuck->GetActorLocation()) - CatAt); if (FMath::Abs(L.X) < 205.f && FMath::Abs(L.Y) < 120.f && L.Z < 270.f) return; bCatSolid = true; }
    for (int32 K = 0; K < CatSolid.Num(); ++K) { const bool bOn = K == CatSolid.Num() - 1 ? !bWreck && ArmAngle < 2.f : K == CatSolid.Num() - 2 ? !bWreck : !(K == 9 && bWreck); const auto Want = bOn ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision; if (CatSolid[K]->GetCollisionEnabled() != Want) CatSolid[K]->SetCollisionEnabled(Want); }
}

FVector ADesertSiege::CatToLocal(const FVector& P) const { return CatAt + FRotator(0, CatYaw, 0).RotateVector(P); }
void ADesertSiege::Play(USoundBase* S, const FVector& L, float Volume, float Pitch) { if (S) UGameplayStatics::PlaySoundAtLocation(this, S, DesertWorld(L), FRotator::ZeroRotator, Volume, Pitch, 0.f, Far); }
int32 ADesertSiege::TakeFlame() { return FreeFlames.Num() ? FreeFlames.Pop() : -1; }
void ADesertSiege::FreeFlame(int32& Slot) { if (Slot >= 0) { SetFlame(Slot, FVector(0, 0, -90000.)); FreeFlames.Add(Slot); } Slot = -1; }
void ADesertSiege::SetFlame(int32 Slot, const FVector& L) { if (FlameIds.IsValidIndex(Slot)) if (AChuckFlames* F = AChuckFlames::Get(GetWorld())) F->SetBase(FlameIds[Slot], DesertWorld(L)); }

void ADesertSiege::Reset()
{
    using namespace SiegeData; if (!bUsed) return; bUsed = false;
    for (int32 I = 0; I < Men.Num(); ++I)
    {
        FMan& M = Men[I]; M.State = EMan::Out; M.DownTime = M.Fall = M.Drawn = 0.f; if (M.bArcher) { M.From = ArcherWay[I][0]; M.To = ArcherWay[I][1]; M.Delay = ArchersAt + (I < 3 ? I : I - 3) * 1.5f + (I < 3 ? 0.f : .7f); M.Offset = .6f + .55f * I; Bows[I]->SetVisibility(false); Nocked[I]->SetVisibility(false); }
        M.At = FVector(M.From, FloorTop); M.Anim.Play(TEXT("Idle"), true, 1.f, true, 0.f); Bodies[I]->SetVisibility(false); Bodies[I]->SetComponentTickEnabled(false);
    }
    for (int32 I = 0; I < Flying.Num(); ++I) { Flying[I] = FShot(); ShotMeshes[I]->SetVisibility(false); } for (int32 I = 0; I < Rocks.Num(); ++I) { Rocks[I] = FRock(); RockMeshes[I]->SetVisibility(false); RockShades[I]->SetVisibility(false); }
    for (FPatch& Q : Patches) for (int32& S : Q.Slot) FreeFlame(S); Patches.Reset(); LaneMesh->ClearAllMeshSections(); for (int32 I = 0; I < Balls.Num(); ++I) { FreeFlame(Balls[I].Slot); Balls[I] = FBall(); BallMeshes[I]->SetVisibility(false); }
    for (int32& S : WreckFlames) FreeFlame(S); if (bWreck) BuildCatapult(false); bWreck = bCatOut = bCatSolid = false; for (UBoxComponent* B : CatSolid) B->SetCollisionEnabled(ECollisionEnabled::NoCollision); bRockLoaded = true; CatAt = FVector(CatFrom, FloorTop); CatYaw = CatYaw0; ArmAngle = 0.f; NextRock = 0.f; WreckTime = 0.f; Frame->SetVisibility(false, true);
    if (Dragon) Dragon->Vanish(); LaneOf = 0; VolleyOf = 0; Volleys = 0; Posted = Shots = RocksThrown = RocksRolled = BallsSpat = Burned = FireHits = BallHits = RockHits = ArrowHits = 0; for (UPointLightComponent* L : FireLights) L->SetIntensity(0.f);
}

void ADesertSiege::Tick(float Dt)
{
    Super::Tick(Dt); ADesertTrio* T = Trio.Get(); auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); if (!T || !Chuck || !bBuilt) return;
    if (!T->IsRunning()) { Reset(); return; }
    bUsed = true; Age += Dt; const float Clock = T->GetClock();
    TickMen(Dt, Clock, Chuck); TickCatapult(Dt, Clock, Chuck); TickShots(Dt, Chuck); TickRocks(Dt, Chuck); TickDragon(Dt, Clock, Chuck); TickLane(Dt, Chuck); TickBalls(Dt, Chuck);
    // the light of what burns: at the four burning places nearest him
    TArray<FVector> Hot; for (const FPatch& Q : Patches) if (Q.Laid >= GlowSeconds * .5f && Q.Laid < GlowSeconds + BurnSeconds) Hot.Add(FVector(Q.At, SiegeData::FloorTop + 110.)); for (const FBall& B : Balls) if (B.bOn) Hot.Add(FVector(B.At, SiegeData::FloorTop + 60.)); const FVector Him = DesertLocal(Chuck->GetActorLocation());
    for (UPointLightComponent* L : FireLights) { int32 Best = -1; double Bd = 1e9; for (int32 I = 0; I < Hot.Num(); ++I) if (const double D = FVector::Dist(Hot[I], Him); D < Bd) { Bd = D; Best = I; } if (Best < 0) { L->SetIntensity(FMath::Max(0.f, L->Intensity - 600.f * Dt)); continue; } const FVector At = Hot[Best]; Hot.RemoveAll([&](const FVector& H) { return FVector::Dist2D(H, At) < 420.; }); L->SetRelativeLocation(At); L->SetIntensity(95.f * (.8f + .2f * FMath::Sin(Age * 31.f + At.X))); }
}

// ---------------------------------------------------------------------------- the men
void ADesertSiege::Down(FMan& M) { if (M.State == EMan::Down || M.State == EMan::Gone) return; M.State = EMan::Down; M.DownTime = 0.f; M.Anim.Arms = FArmsPose(); M.Anim.Play(TEXT("Collapse"), false, 1.7f, true, .15f); ++Burned; }

void ADesertSiege::TickMen(float Dt, float Clock, AChuckCharacter* Chuck)
{
    using namespace SiegeData; ADesertTrio* T = Trio.Get(); const FVector Him = DesertLocal(Chuck->GetActorLocation());
    for (int32 I = 0; I < Men.Num(); ++I)
    {
        FMan& M = Men[I]; USkeletalMeshComponent* Mesh = Bodies[I]; if (M.State == EMan::Gone) continue; const FVector Was = M.At; const bool bStop = !T->IsHordeOn(); float Moved = 0.f;
        if (M.State == EMan::Out)
        {
            if (!M.bArcher ? !bCatOut : Clock < M.Delay || bStop) continue;
            M.State = EMan::March; Mesh->SetVisibility(true); Mesh->SetComponentTickEnabled(true); if (M.bArcher) { M.Yaw = float((FVector(M.To, 0.) - FVector(M.From, 0.)).Rotation().Yaw); T->TearFlash(I < 3 ? 2 : 3); Bows[I]->SetVisibility(true); }
        }
        if (M.State == EMan::Down)
        {
            M.DownTime += Dt; M.At.Z = FloorTop - 45.f * FMath::Max(0.f, M.DownTime - 7.f); if (M.DownTime > 9.f) { M.State = EMan::Gone; Mesh->SetVisibility(false); Mesh->SetComponentTickEnabled(false); if (M.bArcher) { Bows[I]->SetVisibility(false); Nocked[I]->SetVisibility(false); } continue; }
            if (M.DownTime < 1.6f) if (ATempleSanctumBattle* B = T->GetBattle()) if (Rand.FRand() < Dt * 22.f) B->FirePuffs(DesertWorld(M.At + FVector(Rand.FRandRange(-25.f, 25.f), Rand.FRandRange(-25.f, 25.f), 130.f * (1.f - M.DownTime * .5f))), FVector(0, 0, 90), 1, 34.f, true);
        }
        else if (T->OpenAt(DesertWorld(M.At), 0.f) && FVector2D::Distance(FVector2D(M.At), M.From) > 60.) { M.Fall += 900.f * Dt; M.At.Z -= M.Fall * Dt; if (M.At.Z < FloorTop - 1500.f) { M.State = EMan::Gone; Mesh->SetVisibility(false); if (M.bArcher) { Bows[I]->SetVisibility(false); Nocked[I]->SetVisibility(false); } continue; } }
        else if (!M.bArcher)
        {
            // behind the catapult, hands to its bar, then standing by it (one of them hauls the arm down)
            const FVector P = CatToLocal(FVector(-196.f, I % 2 ? 27.f : -27.f, 0.f)); Moved = float(FVector::Dist2D(P, Was)); M.At = FVector(P.X, P.Y, FloorTop); M.Yaw = CatYaw; if (IsAlight(FVector2D(M.At), 40.f)) Down(M);
        }
        else
        {
            const FVector2D D = M.To - FVector2D(M.At); const float Left = float(D.Size());
            if (M.State == EMan::March) { const float St = FMath::Min(Left, MarchSpeed * Dt); M.At += FVector(D.GetSafeNormal() * St, 0.); Moved = St; M.Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(M.Yaw, float(FVector(D, 0.).Rotation().Yaw)), -200.f * Dt, 200.f * Dt); if (Left < 3.f) { M.State = EMan::Post; ++Posted; M.Next = M.Offset + 1.9f; M.Mark = I % 3; } }
            if (IsAlight(FVector2D(M.At), 40.f)) Down(M);
        }
        // he runs into one: it costs him, as the horde does
        if ((M.State == EMan::March || M.State == EMan::Post) && FVector::Dist2D(M.At, Him) < 52. && FMath::Abs(Him.Z - FloorTop - 34.) < 110. && !Chuck->IsAstral()) Chuck->TakeBite(DesertWorld(M.At), 1);
        // ---- the bow: a shaft from his hip, drawn to the cheek, held, loosed
        if (M.bArcher && M.State != EMan::Down)
        {
            const ATempleSanctumBattle* B = T->GetBattle(); const FVector Aim2 = FVector(Holder[M.Mark], FloorTop + 118.) - (M.At + FVector(0, 0, 150)); const bool bShoot = M.State == EMan::Post && !bStop; const float AimYaw = float(Aim2.Rotation().Yaw);
            if (M.State == EMan::Post) M.Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(M.Yaw, AimYaw + 62.f), -140.f * Dt, 140.f * Dt);
            if (bShoot) M.Next -= Dt; const float Q = M.Next;   // seconds to the loose: 1.7 the string taken, 1.35-.45 drawn, held
            const float Raise = bShoot ? Soft((2.3f - Q) / .55f) : 0.f; M.Drawn = bShoot ? Soft((1.35f - Q) / .9f) : 0.f;
            const FTransform X = Mesh->GetComponentTransform(); const FVector Sh = DesertLocal(Mesh->GetBoneLocation(TEXT("upperarm_l"))), Hd = DesertLocal(Mesh->GetBoneLocation(TEXT("head"))), Go = Aim2.GetSafeNormal(), Fw = FRotator(0, M.Yaw, 0).Vector(), Lt = FVector::CrossProduct(Fw, FVector::UpVector).GetSafeNormal();
            const FVector Held = Sh + Go * 56.f + FVector(0, 0, 3), Carry = Sh + Lt * 14.f + Fw * 16.f - FVector(0, 0, 50), Grip = FMath::Lerp(Carry, Held, Raise); const FVector Cheek = Hd + Go * 9.f + FVector(0, 0, -5), Rest = Grip - Go * 17.f, Nock = FMath::Lerp(Rest, Cheek, M.Drawn), Hip = DesertLocal(Mesh->GetBoneLocation(TEXT("upperarm_r"))) + Fw * 12.f - FVector(0, 0, 48); const float Take = bShoot ? Soft((1.95f - Q) / .4f) : 0.f;
            FArmsPose& A = M.Anim.Arms; A.Weight[0] = M.State == EMan::Post ? 1.f : .85f; A.Weight[1] = M.State == EMan::Post ? 1.f : 0.f; A.Goal[0] = X.InverseTransformPosition(DesertWorld(Grip)); A.Goal[1] = X.InverseTransformPosition(DesertWorld(FMath::Lerp(Hip, Nock, Take))); A.Pole[0] = X.InverseTransformVector(FVector(0, 0, -30) + Lt * 20.f); A.Pole[1] = X.InverseTransformVector(-Go * 40.f + FVector(0, 0, 24.f * M.Drawn - 14.f)); M.Anim.SetLook(bShoot ? FMath::Clamp(-FMath::FindDeltaAngleDegrees(M.Yaw, AimYaw), -62.f, 62.f) : 0.f, 0.f);
            const FVector GripNow = DesertLocal(Mesh->GetBoneLocation(TEXT("middle_01_l"))), NockNow = Take > .9f ? DesertLocal(Mesh->GetBoneLocation(TEXT("middle_01_r"))) : GripNow - Go * 17.f; DrawBow(I, GripNow, FMath::Lerp(FVector(Fw * .5f - FVector(0, 0, .8f)).GetSafeNormal(), Go, Raise).GetSafeNormal(), NockNow, Take > .9f && Q > 0.f);
            if (bShoot && M.Next <= 0.f) { Loose(M, FVector(GripNow)); M.Next += 2.8f; M.Mark = (M.Mark + 1 + (Shots % 2)) % 3; if (B) const_cast<ATempleSanctumBattle*>(B)->Sound(ATempleSanctumBattle::ESound::BowRelease, DesertWorld(GripNow), .7f, .85f); }
        }
        if (!M.bArcher && M.State == EMan::March)
        {
            const FTransform X = Mesh->GetComponentTransform(); FArmsPose& A = M.Anim.Arms; const float Pull = NextRock > 0.f ? 0.f : 1.f;
            for (int32 H = 0; H < 2; ++H) { A.Weight[H] = FMath::FInterpTo(A.Weight[H], bCatOut ? 1.f : 0.f, Dt, 4.f); const FVector Bar = CatToLocal(FVector(-166.f, (I % 2 ? 27.f : -27.f) + (H ? -1.f : 1.f) * 15.f * -1.f, 87.f)); A.Goal[H] = X.InverseTransformPosition(DesertWorld(Bar)); A.Pole[H] = X.InverseTransformVector(FVector(0, 0, -40)); } A.Lean = 14.f * Pull;
        }
        Pose(M, Mesh, Dt, Moved);
    }
}

void ADesertSiege::Pose(FMan& M, USkeletalMeshComponent* Mesh, float Dt, float Moved)
{
    Mesh->SetRelativeLocationAndRotation(M.At, FRotator(0, M.Yaw - BodyBearing, 0)); if (M.State == EMan::March) M.Anim.Locomote(Dt > 0.f ? Moved / Dt : 0.f); else if (M.State == EMan::Post) M.Anim.Locomote(0.f); M.Anim.Tick(Dt, Moved / SiegeData::ManScale);
}

// an orc's short thick bow, its limbs bending as the string comes back
void ADesertSiege::DrawBow(int32 I, const FVector& Grip, const FVector& Aim, const FVector& Nock, bool bArrow)
{
    using namespace SiegeData; FVector Up = FVector::UpVector - Aim * (FVector::UpVector | Aim); if (!Up.Normalize()) Up = FVector::ForwardVector; const FVector Sd = FVector::CrossProduct(Up, Aim); const float Pull = FMath::Clamp(float((Grip - Nock) | Aim) - 17.f, 0.f, 60.f) / 50.f; FMapSurf S; constexpr int32 N = 9, R = 6; FVector Tip[2];
    for (int32 E = 0; E < 2; ++E)
    {
        const float G = E ? -1.f : 1.f; const int32 B0 = S.V.Num();
        for (int32 K = 0; K <= N; ++K)
        {
            const float U = float(K) / N, Back = 5.f * FMath::Sin(U * 2.6f) - (19.f + 21.f * Pull) * U * U + 7.f * FMath::Max(0.f, U - .8f) * 5.f * .4f, H = (62.f - 8.f * Pull) * U; const FVector P = Grip + Aim * Back + Up * (G * H); if (K == N) Tip[E] = P; const float W = FMath::Lerp(2.5f, 1.f, U);
            for (int32 J = 0; J <= R; ++J) { const float A = UE_TWO_PI * J / R; const FVector Nn = Aim * FMath::Cos(A) + Sd * FMath::Sin(A); S.Vert(P + Aim * (W * .75f * FMath::Cos(A)) + Sd * (W * 1.15f * FMath::Sin(A)), Nn, FVector2D(J * .1, U), U < .1f ? FColor(70, 46, 34, 255) : FColor(96, 66, 44, 255)); }
        }
        for (int32 K = 0; K < N; ++K) for (int32 J = 0; J < R; ++J) { const int32 A = B0 + K * (R + 1) + J, D = A + R + 1; const FVector Nn = S.N[A] + S.N[A + 1]; S.TriFacing(A, A + 1, D + 1, Nn); S.TriFacing(A, D + 1, D, Nn); }
    }
    for (const FVector& E : Tip) Bar(S, E, Nock, .35f, .35f, FColor(214, 204, 180, 255));
    if (Bows[I]->GetNumSections()) Bows[I]->UpdateMeshSection(0, S.V, S.N, S.UV, S.C, S.Tan); else Put(Bows[I], S, Load<UMaterialInterface>(TEXT("/Game/Art/Desert/M_DesertPaint.M_DesertPaint")));
    Nocked[I]->SetVisibility(bArrow); if (bArrow) { const FVector D = (Grip - Nock).GetSafeNormal(); Nocked[I]->SetRelativeLocationAndRotation(Nock + D * 38.f, D.ToOrientationQuat()); }
}

void ADesertSiege::Loose(FMan& M, const FVector& From)
{
    int32 K = 0; float Oldest = -1.f; for (int32 I = 0; I < Flying.Num(); ++I) if (Flying[I].Life <= 0.f) { K = I; break; } else if (Flying[I].Age > Oldest) { Oldest = Flying[I].Age; K = I; }
    // just short of the one it is meant for, or wide of him, into the floor: they are none of them hit
    const FVector2D Side = FVector2D(-(SiegeData::Holder[M.Mark] - FVector2D(From)).Y, (SiegeData::Holder[M.Mark] - FVector2D(From)).X).GetSafeNormal(); const FVector To(SiegeData::Holder[M.Mark] + Side * ((Rand.FRand() < .5f ? -1. : 1.) * Rand.FRandRange(70.f, 150.f)) - (SiegeData::Holder[M.Mark] - FVector2D(From)).GetSafeNormal() * Rand.FRandRange(-60.f, 130.f), SiegeData::FloorTop + 2.); const float T = float(FVector::Dist(From, To)) / SiegeData::ArrowSpeed;
    FShot& S = Flying[K]; S = FShot(); S.At = From; S.Vel = (To - From) / T + FVector(0, 0, 490.f * T); S.Life = 12.f; ShotMeshes[K]->SetVisibility(true); ++Shots;
}

void ADesertSiege::TickShots(float Dt, AChuckCharacter* Chuck)
{
    const FVector Him = DesertLocal(Chuck->GetActorLocation()); ADesertTrio* T = Trio.Get(); ATempleSanctumBattle* B = T->GetBattle();
    for (int32 I = 0; I < Flying.Num(); ++I)
    {
        FShot& S = Flying[I]; if (S.Life <= 0.f) continue; S.Age += Dt; if ((S.Life -= Dt) <= 0.f || (S.bStuck && T->OpenAt(DesertWorld(S.At), 0.f))) { S.Life = 0.f; ShotMeshes[I]->SetVisibility(false); continue; } if (S.bStuck) continue;
        const FVector From = S.At; S.Vel.Z -= 980.f * Dt; S.At += S.Vel * Dt; const FVector D = S.Vel.GetSafeNormal();
        if (!Chuck->IsAstral() && FMath::PointDistToSegment(Him, From, S.At) < 30. && Chuck->TakeBite(DesertWorld(From), 1)) { ++ArrowHits; S.Life = 0.f; ShotMeshes[I]->SetVisibility(false); continue; }
        if (S.At.Z <= SiegeData::FloorTop + 1.f) { S.bStuck = true; S.At = FMath::Lerp(From, S.At, (From.Z - SiegeData::FloorTop) / FMath::Max(1., From.Z - S.At.Z)) - D * 22.f; if (B && FVector::Dist2D(S.At, Him) < 2500.) B->Sound(ATempleSanctumBattle::ESound::ArrowHit, DesertWorld(S.At), .4f, .8f); }
        ShotMeshes[I]->SetRelativeLocationAndRotation(S.At, D.ToOrientationQuat());
    }
}

// ---------------------------------------------------------------------------- the catapult
void ADesertSiege::TickCatapult(float Dt, float Clock, AChuckCharacter* Chuck)
{
    using namespace SiegeData; ADesertTrio* T = Trio.Get(); if (Clock < CatapultAt) return;
    if (!bCatOut) { bCatOut = true; Frame->SetVisibility(true, true); T->TearFlash(3); NextRock = 0.f; NextCreak = 0.f; }
    SolidCatapult(Chuck);
    if (bWreck)
    {
        WreckTime += Dt; for (int32 K = 0; K < 3; ++K) if (WreckFlames[K] >= 0) { if (WreckTime > 9.f + K * 4.f) FreeFlame(WreckFlames[K]); else SetFlame(WreckFlames[K], CatToLocal(FVector(-90.f + 80.f * K, K == 1 ? 40.f : -34.f, 44.f - 6.f * FMath::Max(0.f, WreckTime - 5.f)))); } return;
    }
    const FVector2D D = CatPost - FVector2D(CatAt); const float Left = float(D.Size());
    if (Left > 1.f)
    {
        const float St = FMath::Min(Left, PushSpeed * Dt * (.75f + .25f * FMath::Sin(Age * 5.f))); CatAt += FVector(D.GetSafeNormal() * St, 0.); CatRoll += St / 36.f; CatYaw = FMath::Lerp(CatYaw0, CatYaw1, Soft(1.f - Left / float(FVector2D::Distance(CatFrom, CatPost)))); if (Age > NextCreak) { NextCreak = Age + 1.3f; const int32 C = Rand.RandRange(0, 3); Play(Load<USoundBase>(*FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_ShipCreak_0%d.SFX_ShipCreak_0%d"), C, C)), CatAt, .7f, Rand.FRandRange(1.1f, 1.35f)); }
        if (Left - St <= 1.f) NextRock = Clock + 1.5f;
    }
    else if (NextRock > 0.f)
    {
        // loosed in .12 s, the arm up against its bar, then hauled down again
        const float Q = NextRock - Clock; if (Q <= 0.f && T->IsHordeOn()) { ThrowRock(RocksThrown++); NextRock = Clock + RockEvery; bRockLoaded = false; Play(Load<USoundBase>(TEXT("/Game/Art/Audio/SFX/SFX_ShipCreak_02.SFX_ShipCreak_02")), CatAt + FVector(0, 0, 150), 1.f, 1.7f); Play(Load<USoundBase>(TEXT("/Game/Art/Audio/SFX/SFX_HeroSwordWhoosh_00.SFX_HeroSwordWhoosh_00")), CatAt + FVector(0, 0, 250), 1.f, .55f); }
        const float Since = RockEvery - (NextRock - Clock); if (RocksThrown) { ArmAngle = Since < .12f ? 96.f * Since / .12f : Since < .9f ? 96.f + 5.f * FMath::Exp(-(Since - .12f) * 6.f) * FMath::Sin((Since - .12f) * 30.f) : 96.f * (1.f - Soft((Since - .9f) / 1.5f)); bRockLoaded = Since > 2.5f; }
    }
    // the kick of it, the wheels as it goes
    const float Kick = RocksThrown && NextRock > 0.f ? 3.f * FMath::Exp(-FMath::Max(0.f, RockEvery - (NextRock - Clock) - .12f) * 5.f) * FMath::Sin((RockEvery - (NextRock - Clock)) * 24.f) : 0.f; Frame->SetRelativeLocationAndRotation(CatAt, FRotator(Kick, CatYaw, 0)); Arm->SetRelativeRotation(FRotator(-ArmAngle - 4.f, 0, 0)); for (UProceduralMeshComponent* W : Wheels) W->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(CatRoll), 0, 0));
    if (IsAlight(FVector2D(CatAt), 60.f))
    {
        bWreck = true; WreckTime = 0.f; BuildCatapult(true); Frame->SetRelativeLocationAndRotation(CatAt - FVector(0, 0, 9), FRotator(-3.f, CatYaw + 4.f, 7.f)); Arm->SetRelativeRotation(FRotator(-22.f, 9.f, 0)); Wheels[1]->SetRelativeLocationAndRotation(FVector(118.f, 128.f, 7.f), FRotator(0, 20, 84)); for (int32& S : WreckFlames) S = TakeFlame(); for (int32 I = ArcherCount; I < Men.Num(); ++I) Down(Men[I]);
        Play(Load<USoundBase>(TEXT("/Game/Art/Audio/SFX/SFX_TempleSlabFall_00.SFX_TempleSlabFall_00")), CatAt, 1.2f, 1.2f); if (auto* B = T->GetBattle()) B->Splinters(DesertWorld(CatAt + FVector(0, 0, 110)), FVector::UpVector, 26, 520.f); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SIEGE_WRECK clock=%.1f rocks=%d"), Clock, RocksThrown);
    }
}

void ADesertSiege::ThrowRock(int32 K)
{
    using namespace SiegeData; int32 I = 0; for (int32 J = 0; J < Rocks.Num(); ++J) if (!Rocks[J].State) { I = J; break; } FRock& R = Rocks[I]; R = FRock(); R.State = 1; R.From = CatToLocal(PivotAt + FVector(40, 0, ArmLong - 20)); R.At = R.From;
    const FVector2D Goal = Holder[K % 2 ? 2 : 0], O(CatAt), Dir = (Goal - O).GetSafeNormal(), Side(-Dir.Y, Dir.X); const FVector2D Land = FMath::Lerp(O, Goal, double(RockLand[K % 5])) + Side * RockWide[K % 5]; R.Land = FVector(Land, FloorTop + RockR * .8f); R.Dir = (Goal - Land).GetSafeNormal(); R.Left = FMath::Max(0.f, float(FVector2D::Distance(Goal, Land)) - 130.f); R.Turn = FQuat(FVector(Rand.GetUnitVector()), Rand.FRand() * 6.f); RockMeshes[I]->SetVisibility(true); RockShades[I]->SetVisibility(true); RockShades[I]->SetRelativeLocation(FVector(Land, FloorTop + 2.));
}

void ADesertSiege::TickRocks(float Dt, AChuckCharacter* Chuck)
{
    using namespace SiegeData; ADesertTrio* T = Trio.Get(); ATempleSanctumBattle* B = T->GetBattle(); const FVector Him = DesertLocal(Chuck->GetActorLocation());
    if (bCatOut && !bWreck && bRockLoaded && !Rocks[RockPool - 1].State) { RockMeshes[RockPool - 1]->SetVisibility(true); RockMeshes[RockPool - 1]->SetRelativeLocation(CatToLocal(PivotAt + FRotator(-ArmAngle - 4.f, 0, 0).RotateVector(FVector(-ArmLong + 4.f, 0, 26.f)))); } else if (!Rocks[RockPool - 1].State) RockMeshes[RockPool - 1]->SetVisibility(false);
    for (int32 I = 0; I < Rocks.Num(); ++I)
    {
        FRock& R = Rocks[I]; if (!R.State) continue; R.Age += Dt; const FVector Was = R.At;
        if (R.State == 1)
        {
            const float U = FMath::Min(1.f, R.Age / RockFlight); R.At = FMath::Lerp(R.From, R.Land, double(U)) + FVector(0, 0, 470.f * FMath::Sin(UE_PI * U)); R.Turn = FQuat(FVector(-R.Dir.Y, R.Dir.X, .3).GetSafeNormal(), Dt * 5.f) * R.Turn; RockShades[I]->SetRelativeScale3D(FVector(.45f + .75f * U));
            if (U >= 1.f) { R.State = 2; R.Vel = FVector(R.Dir * RockRoll * 1.5, 170.); RockShades[I]->SetVisibility(false); Play(Load<USoundBase>(TEXT("/Game/Art/Audio/SFX/SFX_TempleSlabFall_01.SFX_TempleSlabFall_01")), R.At, .9f, 1.35f); if (B) B->Dust(DesertWorld(R.At - FVector(0, 0, 20)), FVector(0, 0, 1), 9, 60.f); BeholderShake(GetWorld(), DesertWorld(R.At), .22f, 1500.f, 1); ++RocksRolled; }
        }
        else if (R.State == 2)
        {
            const bool bOpen = T->OpenAt(DesertWorld(R.At), 0.f); R.Vel.Z -= 980.f * Dt; const FVector2D Flat = FVector2D(R.Vel).GetSafeNormal() * FMath::FInterpTo(float(FVector2D(R.Vel).Size()), RockRoll, Dt, 1.4f); R.Vel.X = Flat.X; R.Vel.Y = Flat.Y; R.At += R.Vel * Dt; if (!bOpen && R.At.Z < R.Land.Z) { R.At.Z = R.Land.Z + 1.2f * FMath::Sin(R.Age * 9.f); R.Vel.Z = R.Vel.Z < -160.f ? -R.Vel.Z * .3f : 0.f; } if (bOpen && R.At.Z < FloorTop - 40.f) R.State = 3;
            const float Go = float(FVector::Dist2D(R.At, Was)); R.Left -= Go; R.Turn = FQuat(FVector::CrossProduct(FVector::UpVector, FVector(Flat, 0.).GetSafeNormal()), Go / RockR) * R.Turn; if ((R.Puff -= Dt) <= 0.f && B) { R.Puff = .3f; B->Dust(DesertWorld(R.At - FVector(0, 0, 24)), FVector(0, 0, 1), 1, 34.f); }
            if (R.Left <= 0.f || R.Age > 11.f) { R.State = 0; RockMeshes[I]->SetVisibility(false); if (B) { B->Dust(DesertWorld(R.At), FVector::UpVector, 7, 60.f); B->Splinters(DesertWorld(R.At), FVector::UpVector, 7, 260.f); } Play(Load<USoundBase>(TEXT("/Game/Art/Audio/SFX/SFX_TempleSlabFall_00.SFX_TempleSlabFall_00")), R.At, .5f, 1.7f); continue; }
        }
        else { R.Vel.Z -= 980.f * Dt; R.At += R.Vel * Dt; if (R.At.Z < FloorTop - 2500.f) { R.State = 0; RockMeshes[I]->SetVisibility(false); continue; } }
        if (!R.bHit && !Chuck->IsAstral() && FMath::PointDistToSegment(Him, Was, R.At) < RockR + 26.f && Chuck->TakeBite(DesertWorld(R.At), 1)) { R.bHit = true; ++RockHits; Chuck->Blasted(DesertWorld(R.At - FVector(R.Dir * 60., 0.)), 300.f, 210.f); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SIEGE_ROCK_HIT sanity=%d"), Chuck->GetSanity()); }
        RockMeshes[I]->SetRelativeLocationAndRotation(R.At, R.Turn);
    }
}

// ---------------------------------------------------------------------------- the dragon
void ADesertSiege::TickDragon(float Dt, float Clock, AChuckCharacter* Chuck)
{
    using namespace SiegeData; if (!Dragon) return; ADesertTrio* T = Trio.Get(); using EF = ADesertRedDragon::EFlight; const FVector2D Him(DesertLocal(Chuck->GetActorLocation()));
    if (Clock >= DragonAt && Dragon->GetPasses() == 0 && T->IsHordeOn()) { Dragon->Begin(FVector2D(CatPost.X, CatPost.Y), FVector2D(1.f, 0.f)); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SIEGE_DRAGON clock=%.1f"), Clock); }
    if (!T->IsHordeOn()) Dragon->GoAway();
    // a line's fire laid where its breath meets the floor: never on open Sea, nor among the three
    FVector2D Foot; if (Dragon->GetFoot(Foot))
    {
        if (LaneOf != Dragon->GetPasses() && Dragon->IsLocked()) { LaneOf = Dragon->GetPasses(); for (FPatch& Q : Patches) for (int32& S : Q.Slot) FreeFlame(S); Patches.Reset(); LaneO = Foot; LaneD = Dragon->GetPassDir(); LaneFrom = -1.f; }
        bool bOn = Dragon->IsLocked() && !T->OpenAt(DesertWorld(FVector(Foot, FloorTop)), 0.f) && Foot.X > 176700.; for (const FVector2D& H : Holder) bOn &= FVector2D::Distance(H, Foot) > 300.;
        if (bOn && !Dragon->IsBreathing()) { JetSound = 0.f; } Dragon->SetBreathing(bOn);
        const float Along = float(FVector2D::DotProduct(Foot - LaneO, LaneD)); constexpr float Step = 118.f; if (bOn && (LaneFrom < 0.f || Along - LaneFrom >= Step)) { LaneFrom = LaneFrom < 0.f || Along - LaneFrom > 2.f * Step ? Along : LaneFrom + Step; FPatch& Q = Patches.AddDefaulted_GetRef(); Q.At = LaneO + LaneD * LaneFrom; Q.Laid = 0.f; }
        if (bOn)
        {
            if ((JetSound -= Dt) <= 0.f) { JetSound = 1.1f; Play(Load<USoundBase>(TEXT("/Game/Art/Audio/SFX/SFX_TempleRunFireRoar_00.SFX_TempleRunFireRoar_00")), FVector(Foot, FloorTop + 200.), 1.3f, Rand.FRandRange(.7f, .85f)); }
            // the jet itself: from its mouth to the floor, and splashing there
            if (ATempleSanctumBattle* B = T->GetBattle()) { const FVector M = Dragon->GetMouth(), F = DesertWorld(FVector(Foot, FloorTop + 15.)), D = F - M, Go(FVector(LaneD, 0.) * ADesertRedDragon::PassSpeed); const int32 N = FMath::Clamp(FMath::RoundToInt(Dt * 330.f), 2, 9); for (int32 K = 0; K < N; ++K) { const float U = FMath::Sqrt(Rand.FRand()); B->FirePuffs(M + D * U, Go * .85f + D.GetSafeNormal() * 700.f, 1, FMath::Lerp(34.f, 125.f, U), true); } }
        }
    }
    // down on the floor: a fan of balls, a volley sooner and a ball wider each time it has come down
    if (Dragon->GetFlight() == EF::Ground)
    {
        const int32 L = Dragon->GetLandings(); if (VolleyOf != L) { VolleyOf = L; Volleys = 0; NextVolley = 1.5f; }
        if (Dragon->GetFlightTime() > NextVolley - .22f && Dragon->GetFlightTime() - Dt <= NextVolley - .22f) Dragon->Spit();
        if (Dragon->GetFlightTime() >= NextVolley && NextVolley < ADesertRedDragon::GroundSeconds - .6f) { NextVolley += FMath::Max(1.1f, 1.9f - .38f * (L - 1)); ++Volleys; SpitFan(FMath::Min(6, 2 + L), Him); }
    }
}

void ADesertSiege::SpitFan(int32 N, const FVector2D& Him)
{
    using namespace SiegeData; const FVector M = DesertLocal(Dragon->GetMouth()); const FVector2D O(M), To = (Him - O).GetSafeNormal(); const float Speed = 165.f + 45.f * Dragon->GetLandings();
    for (int32 K = 0; K < N; ++K)
    {
        FBall* B = Balls.FindByPredicate([](const FBall& Q) { return !Q.bOn; }); if (!B) break; const float A = .40f * (K - .5f * (N - 1)); const FVector2D D(To.X * FMath::Cos(A) - To.Y * FMath::Sin(A), To.X * FMath::Sin(A) + To.Y * FMath::Cos(A)); *B = FBall(); B->bOn = true; B->At = O + D * 60.; B->Vel = D * Speed; B->Slot = TakeFlame(); ++BallsSpat;
    }
    Play(Load<USoundBase>(TEXT("/Game/Art/Audio/SFX/SFX_TempleRunFireRoar_01.SFX_TempleRunFireRoar_01")), M, 1.1f, 1.15f); if (ATempleSanctumBattle* B = Trio->GetBattle()) for (int32 K = 0; K < 14; ++K) B->FirePuffs(DesertWorld(M), FVector(To, -.25) * Rand.FRandRange(150.f, 520.f), 1, 46.f, true);
}

bool ADesertSiege::IsAlight(const FVector2D& P, float Margin, bool bGlow) const
{
    for (const FPatch& Q : Patches) { if (Q.Laid < (bGlow ? 0.f : GlowSeconds) || Q.Laid >= GlowSeconds + BurnSeconds) continue; const FVector2D D = P - Q.At; if (FMath::Abs(FVector2D::DotProduct(D, LaneD)) < 60.f + Margin && FMath::Abs(FVector2D::CrossProduct(LaneD, D)) < LaneHalf + Margin) return true; }
    return false;
}

void ADesertSiege::TickLane(float Dt, AChuckCharacter* Chuck)
{
    using namespace SiegeData; if (!Patches.Num()) return; ADesertTrio* T = Trio.Get(); const FVector2D Side(-LaneD.Y, LaneD.X);
    for (int32 I = 0; I < Patches.Num(); ++I)
    {
        FPatch& Q = Patches[I]; Q.Laid += Dt; const bool bGone = T->OpenAt(DesertWorld(FVector(Q.At, FloorTop)), 0.f); const bool bBurn = Q.Laid >= GlowSeconds && Q.Laid < GlowSeconds + BurnSeconds + .45f && !bGone;
        if (bBurn && !Q.bBurnt) { Q.bBurnt = true; for (int32& S : Q.Slot) S = TakeFlame(); }
        if (Q.bBurnt) for (int32 K = 0; K < 2; ++K) if (Q.Slot[K] >= 0) { if (!bBurn) { FreeFlame(Q.Slot[K]); continue; } const float Up = Soft((Q.Laid - GlowSeconds) / .22f), Dn = Soft((Q.Laid - GlowSeconds - BurnSeconds + .1f) / .5f); SetFlame(Q.Slot[K], FVector(Q.At + Side * ((K ? 1. : -1.) * (62. + 14. * FMath::Sin(I * 2.3))) + LaneD * (24. * FMath::Sin(I * 1.7 + K * 2.)), FloorTop - 4. - 150. * (1.f - Up) - 160. * Dn)); }
    }
    DrawLane();
    // ---- what stands in it: him, and the orcs too (it does not care whose side anybody is on)
    const FVector Him = DesertLocal(Chuck->GetActorLocation()); if (!Chuck->IsAstral() && Him.Z < FloorTop + 130. && Him.Z > FloorTop - 10. && IsAlight(FVector2D(Him), 10.f) && Chuck->TakeBite(DesertWorld(Him + FVector(LaneD * 40., 0.)), 1)) { ++FireHits; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SIEGE_FIRE_HIT sanity=%d clock=%.1f"), Chuck->GetSanity(), T->GetClock()); }
    if (ATempleSanctumBattle* B = T->GetBattle()) for (const auto& W : B->Foes()) if (ATempleSkeleton* S = W.Get()) if (S->IsStanding() && IsAlight(FVector2D(DesertLocal(S->GetActorLocation())), 0.f)) { if (S->TakeHeroBlow(ATempleSkeleton::EBlow::Bolt, S->GetActorLocation() - FVector(LaneD * 100., 0.), S->GetActorLocation())) { ++Burned; B->FirePuffs(S->GetActorLocation(), FVector(0, 0, 120), 6, 50.f, true); } }
}

// the line on the floor: it warms, burns, and is left black for a while (heat in the vertices' red, the soot's cover in their alpha)
void ADesertSiege::DrawLane()
{
    using namespace SiegeData; const FVector2D Side(-LaneD.Y, LaneD.X); constexpr int32 Across = 10, AlongN = 3; FMapSurf S; ADesertTrio* T = Trio.Get();
    for (int32 I = 0; I < Patches.Num(); ++I)
    {
        const FPatch& Q = Patches[I]; if (T->OpenAt(DesertWorld(FVector(Q.At, FloorTop)), 0.f)) continue; const float Warm = Soft(Q.Laid / GlowSeconds), Hot = Q.Laid < GlowSeconds ? .75f * Warm : Q.Laid < GlowSeconds + BurnSeconds ? 1.f : FMath::Max(0.f, 1.f - (Q.Laid - GlowSeconds - BurnSeconds) / (EmberSeconds * 2.2f)), Soot = Q.Laid < GlowSeconds ? .55f * Warm : FMath::Lerp(.55f, .85f, Soft((Q.Laid - GlowSeconds) / BurnSeconds)) * (1.f - Soft((Q.Laid - 11.f) / 6.f));
        if (Hot <= .01f && Soot <= .01f) continue; const int32 B = S.V.Num(); const bool bFirst = I == 0 || FVector2D::Distance(Patches[I - 1].At, Q.At) > 130., bLast = I + 1 == Patches.Num() || FVector2D::Distance(Patches[I + 1].At, Q.At) > 130.;
        for (int32 A = 0; A <= AlongN; ++A) for (int32 C = 0; C <= Across; ++C) { const float U = float(A) / AlongN - .5f, V = 2.f * C / Across - 1.f; const FVector2D P = Q.At + LaneD * (U * 118.) + Side * (V * (LaneHalf + 34.)); const float E = (1.f - FMath::Pow(FMath::Abs(V), 2.5f)) * ((bFirst && A == 0) || (bLast && A == AlongN) ? 0.f : 1.f); S.Vert(FVector(P, FloorTop + 2.6), FVector::UpVector, (P - LaneO) / 100. + FVector2D(20., 20.) * LaneOf, FColor(uint8(255 * Hot), 0, 0, uint8(255 * FMath::Max(Soot, Hot * .8f) * E))); }
        for (int32 A = 0; A < AlongN; ++A) for (int32 C = 0; C < Across; ++C) { const int32 K = B + A * (Across + 1) + C, D = K + Across + 1; S.TriFacing(K, K + 1, D + 1, FVector::UpVector); S.TriFacing(K, D + 1, D, FVector::UpVector); }
    }
    if (S.V.Num()) Put(LaneMesh, S, Load<UMaterialInterface>(TEXT("/Game/Art/Desert/M_DesertScorch.M_DesertScorch"))); else LaneMesh->ClearAllMeshSections();
}

bool ADesertSiege::GetNearestBall(const FVector2D& P, FVector2D& At, FVector2D& V) const { double Best = 1e9; for (const FBall& B : Balls) if (B.bOn) if (const double D = FVector2D::Distance(P, B.At); D < Best) { Best = D; At = B.At; V = B.Vel; } return Best < 1e8; }

void ADesertSiege::TickBalls(float Dt, AChuckCharacter* Chuck)
{
    using namespace SiegeData; ADesertTrio* T = Trio.Get(); ATempleSanctumBattle* Bt = T->GetBattle(); const FVector Him = DesertLocal(Chuck->GetActorLocation()); constexpr float R = 24.f;
    for (int32 I = 0; I < Balls.Num(); ++I)
    {
        FBall& B = Balls[I]; if (!B.bOn) continue; B.Age += Dt; B.At += B.Vel * double(Dt * (B.Age < .4f ? 1.7f : 1.f)); const float Drop = FMath::Max(0.f, 1.f - B.Age / .38f), Z = FloorTop + R * .8f + 210.f * Drop * Drop; bool bEnd = B.Age > 6.f || T->OpenAt(DesertWorld(FVector(B.At, FloorTop)), 0.f); for (const FVector2D& H : Holder) bEnd |= FVector2D::Distance(H, B.At) < 70.;
        if (!Chuck->IsAstral() && FVector2D::Distance(FVector2D(Him), B.At) < R + 24. && Him.Z < FloorTop + 95. && Drop <= 0.f && Chuck->TakeBite(DesertWorld(FVector(B.At, FloorTop)), 1)) { ++BallHits; bEnd = true; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SIEGE_BALL_HIT sanity=%d"), Chuck->GetSanity()); }
        if (bEnd) { B.bOn = false; FreeFlame(B.Slot); BallMeshes[I]->SetVisibility(false); if (Bt) Bt->FirePuffs(DesertWorld(FVector(B.At, Z)), FVector(0, 0, 130), 7, 52.f, true); continue; }
        SetFlame(B.Slot, FVector(B.At - B.Vel * .06, Z - 26.)); BallMeshes[I]->SetVisibility(true); BallMeshes[I]->SetRelativeLocationAndRotation(FVector(B.At, Z), FQuat(FVector::CrossProduct(FVector::UpVector, FVector(B.Vel, 0.).GetSafeNormal()), B.Age * float(B.Vel.Size()) / R)); if (Bt && Rand.FRand() < Dt * 16.f) Bt->FirePuffs(DesertWorld(FVector(B.At - B.Vel * .1, Z)), FVector(0, 0, 60), 1, 30.f, true);
    }
}
