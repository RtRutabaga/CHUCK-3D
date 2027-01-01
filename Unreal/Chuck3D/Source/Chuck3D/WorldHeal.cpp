// The real worlds mending, filmed (Claude, 2027-01-01; WorldHeal.h).
#include "WorldHeal.h"
#include "CabinSetting.h"
#include "ChuckCharacter.h"
#include "ChultCanyon.h"
#include "ChultLanding.h"
#include "ChultTemple.h"
#include "CitySetting.h"
#include "DesertSetting.h"
#include "DockGameMode.h"
#include "FeyMesh.h"
#include "FeywildSetting.h"
#include "PhlegethosSetting.h"
#include "SewerSlide.h"
#include "ShipSetting.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace WorldHealData
{
    float WhE(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    float WhSp(float T, float A, float B) { return FMath::Clamp((T - A) / (B - A), 0.f, 1.f); }
    FString WhPhoto(FString P, bool bNormal) { const bool b2k = P.RemoveFromEnd(TEXT("*")); P += bNormal ? TEXT("_nor_dx") : TEXT("_diff"); if (b2k) P += TEXT("_2k"); return FString::Printf(TEXT("/Game/Art/%s.%s"), *P, *FPaths::GetBaseFilename(P)); }
    const FLinearColor WhGold(1.f, .74f, .4f), WhViolet(.66f, .4f, 1.f);
}
using namespace WorldHealData;

AWorldHeal::AWorldHeal() { PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PostUpdateWork; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

bool AWorldHeal::Start(AHUD* Hud)
{
    FString File; if (!Hud || !FParse::Value(FCommandLine::Get(), TEXT("ChuckFilm="), File)) return false; UWorld* World = Hud->GetWorld(); if (FPaths::IsRelative(File)) File = FPaths::Combine(FPaths::ProjectDir(), TEXT("../.."), File);
    auto* W = World->SpawnActor<AWorldHeal>(); Hud->bShowHUD = false; W->Name = FPaths::GetBaseFilename(File); W->bStills = FParse::Param(FCommandLine::Get(), TEXT("ChuckFilmStills")); W->Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Film") / W->Name + (W->bStills ? TEXT("-stills") : TEXT("")));
    IFileManager::Get().DeleteDirectory(*W->Folder, false, true); IFileManager::Get().MakeDirectory(*W->Folder, true);
    TArray<FString> Lines; if (!FFileHelper::LoadFileToStringArray(Lines, *File)) ++W->Errors; FString At; bool bEvening = false; int32 Origin = 0; FString StoneA = TEXT("Desert/Tex/T_rock_face"), StoneB = StoneA; FLinearColor Earth(.3f, .22f, .16f); float Glow = 1.f, Lamp = 400.f;
    auto Place = [&](const FVector& P) { return Origin == 1 ? FeyWorld(P) : Origin == 2 ? CityWorld(P) : Origin == 3 ? CabinWorld(P) : Origin == 4 ? DesertWorld(P) : Origin == 5 ? AChultLanding::FloorOrigin() + ChultCanyonFrame(P.X, P.Y, P.Z) : Origin == 6 ? AChultLanding::FloorOrigin() + ChultCanyonFrame(P.X, P.Y, ChultTemplePlazaZ() + P.Z) : Origin == 7 ? ShipWorld(P) : Origin == 8 ? PhlegWorld(P) : P; };
    for (FString L : Lines)
    {
        int32 Hash; if (L.FindChar(TEXT('#'), Hash)) L.LeftInline(Hash); TArray<FString> Q; L.ParseIntoArrayWS(Q); if (!Q.Num()) continue; const FString Op = Q[0].ToLower(); const int32 N = Q.Num(); auto F = [&](int32 I, float D = 0.f) { return I < N ? FCString::Atof(*Q[I]) : D; }; auto V = [&](int32 I) { return FVector(F(I), F(I + 1), F(I + 2)); };
        if (Op == TEXT("at")) At = Q[1]; else if (Op == TEXT("args")) {}   // (Tools/Film-Worlds.ps1: more for the command line)
        else if (Op == TEXT("evening")) bEvening = true; else if (Op == TEXT("origin")) Origin = Q[1] == TEXT("feywild") ? 1 : Q[1] == TEXT("city") ? 2 : Q[1] == TEXT("cabin") ? 3 : Q[1] == TEXT("desert") ? 4 : Q[1] == TEXT("canyon") ? 5 : Q[1] == TEXT("temple") ? 6 : Q[1] == TEXT("ship") ? 7 : Q[1] == TEXT("phleg") ? 8 : 0; else if (Op == TEXT("above")) W->bAbove = true;
        else if (Op == TEXT("hide") && N > 2) W->Hides.Add({F(1), Q[2]});
        else if (Op == TEXT("settle")) W->Settle = F(1); else if (Op == TEXT("length")) W->Length = F(1); else if (Op == TEXT("rate")) W->Rate = F(1); else if (Op == TEXT("lens")) W->Focal = F(1); else if (Op == TEXT("roll")) { W->Roll0 = F(1); W->Roll1 = F(2); }
        else if (Op == TEXT("ease")) W->Ease = Q[1] == TEXT("in") ? 1 : Q[1] == TEXT("out") ? 2 : Q[1] == TEXT("none") ? 0 : 3;
        else if (Op == TEXT("eye") || Op == TEXT("aim")) { TArray<FVector>& P = Op == TEXT("eye") ? W->Eye : W->Aim; for (int32 I = 1; I + 2 < N; I += 3) P.Add(Place(V(I))); }
        else if (Op == TEXT("stone")) { StoneA = Q[1]; StoneB = N > 2 ? Q[2] : Q[1]; } else if (Op == TEXT("earth")) Earth = FLinearColor(F(1), F(2), F(3)); else if (Op == TEXT("glow")) Glow = F(1); else if (Op == TEXT("lamp")) Lamp = F(1);
        else if (Op == TEXT("rent") && N > 9) { FRent R; R.bAir = Q[1] == TEXT("air"); R.At = Place(V(2)); R.Yaw = F(5); const int32 I = R.bAir ? 7 : 6; if (R.bAir) R.Pitch = F(6); R.Len = F(I); R.Wide = F(I + 1); R.T0 = F(I + 2); R.T1 = F(I + 3); R.Seed = F(I + 4, 1.f + W->Rents.Num() * 3.7f); R.Glow = Glow; R.Candelas = Lamp; R.Earth = Earth; W->Rents.Add(R); }
        else if (Op == TEXT("slabs") && W->Rents.Num()) W->Asks.Add({W->Rents.Num() - 1, int32(F(1)), F(2), F(3), StoneA, StoneB});
        else if (Op == TEXT("seal")) { FSeal S; S.T = F(1); S.At = Place(V(2)); S.R = F(5); S.Tint = N > 8 ? FLinearColor(F(6), F(7), F(8)) : WhGold; W->Seals.Add(S); }
        else if (Op == TEXT("before") || Op == TEXT("after")) { FGrade& G = Op == TEXT("before") ? W->Before : W->After; G.Sat = F(1); G.Tint = FLinearColor(F(2), F(3), F(4)); G.Gain = F(5, 1.f); }
        else if (Op == TEXT("still")) for (int32 I = 1; I < N; ++I) W->Stills.Add(F(I)); else { ++W->Errors; UE_LOG(LogTemp, Warning, TEXT("CHUCK_FILM_BAD_LINE %s"), *L); }
    }
    W->Place0 = Place(FVector::ZeroVector).Z; W->Errors += W->Eye.Num() < 1 || W->Aim.Num() < 1; if (W->Eye.Num()) W->Base = W->Eye[0]; W->SetActorLocation(W->Base); W->Stills.Sort();
    World->GetTimerManager().SetTimerForNextTick([World, At, bEvening, Wk = TWeakObjectPtr<AWorldHeal>(W)]() { if (auto* Mode = World->GetAuthGameMode<ADockGameMode>()) if (!At.IsEmpty() && !Mode->StartFromMenu(At)) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_FILM_BAD_POINT %s"), *At); if (Wk.IsValid()) ++Wk->Errors; } if (bEvening) MarkDockSewerExited(); if (Wk.IsValid()) { Wk->SetActorHiddenInGame(false); Wk->SetActorTickEnabled(true); } });   // (entering a region hides and stops whatever stood before it)
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FILM name=%s at=%s rents=%d seconds=%.1f stills=%d errors=%d"), *W->Name, *At, W->Rents.Num(), W->Length, W->bStills, W->Errors); return true;
}

FVector AWorldHeal::Along(const TArray<FVector>& P, float U) { return P.Num() == 1 ? P[0] : P.Num() == 2 ? FMath::Lerp(P[0], P[1], double(U)) : FMath::Lerp(FMath::Lerp(P[0], P[1], double(U)), FMath::Lerp(P[1], P[2], double(U)), double(U)); }
float AWorldHeal::HealOf(const FRent& R, float T) const { const float U = WhSp(T, R.T0, R.T1); return U * U * (1.6f - .6f * U); }   // (slowly, then it goes)

void AWorldHeal::Build()
{
    bBuilt = true; UWorld* World = GetWorld(); auto* PC = World->GetFirstPlayerController(); auto* Chuck = PC ? Cast<AChuckCharacter>(PC->GetPawn()) : nullptr;
    auto Mat = [&](const TCHAR* N) { const FString Path = FString::Printf(TEXT("/Game/Art/Home/%s.%s"), N, N); auto* B = LoadObject<UMaterialInterface>(nullptr, *Path); if (!B) { ++Errors; UE_LOG(LogTemp, Warning, TEXT("CHUCK_FILM_MISSING %s"), N); return (UMaterialInstanceDynamic*)nullptr; } auto* M = UMaterialInstanceDynamic::Create(B, this); Kept.Add(M); return M; };
    if (bAbove) for (TArray<FVector>* P : {&Eye, &Aim}) for (FVector& V : *P) { FHitResult H; FCollisionQueryParams Q(TEXT("WorldHealEye"), true, Chuck); const FVector O(V.X, V.Y, Chuck ? Chuck->GetActorLocation().Z : V.Z); if (World->LineTraceSingleByChannel(H, O + FVector(0, 0, 6000), O - FVector(0, 0, 6000), ECC_Visibility, Q)) V.Z += H.ImpactPoint.Z - Place0; }
    if (Chuck) UE_LOG(LogTemp, Display, TEXT("CHUCK_FILM_EYE him=%s eye=%s aim=%s"), *Chuck->GetActorLocation().ToString(), *Eye[0].ToString(), *Aim[0].ToString());
    for (FRent& R : Rents) if (R.Yaw > 800.f) R.Yaw += float((Eye[0] - R.At).Rotation().Yaw) - 1000.f;   // (1000: to the lens)
    for (FRent& R : Rents)
    {
        R.Mid = Mat(R.bAir ? TEXT("M_WorldRentAir") : TEXT("M_WorldRentGround")); if (!R.Mid) continue; constexpr float As = .55f;
        if (R.bAir)
        {
            const FRotator Ro(R.Pitch, R.Yaw, 0.f); R.N = Ro.Vector(); const FVector S = FRotator(0, R.Yaw + 90.f, 0).Vector(); R.U = FVector::CrossProduct(R.N, S).GetSafeNormal(); if (R.U.Z > 0.) R.U = -R.U; R.V = S;   // (it stands on end)
            FMapSurf Sf; const FVector A = R.U * (R.Len * .5f), B = R.V * (R.Len * .5f * As); Sf.Vert(-A - B, R.N, {0, 0}, FColor::White); Sf.Vert(A - B, R.N, {1, 0}, FColor::White); Sf.Vert(A + B, R.N, {1, 1}, FColor::White); Sf.Vert(-A + B, R.N, {0, 1}, FColor::White); Sf.Quad(0, 1, 2, 3);
            auto* M = NewObject<UProceduralMeshComponent>(this); M->SetupAttachment(RootComponent); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->RegisterComponent(); M->SetWorldLocationAndRotation(R.At, FRotator::ZeroRotator); M->CreateMeshSection(0, Sf.V, Sf.T, Sf.N, Sf.UV, Sf.C, Sf.Tan, false); M->SetMaterial(0, R.Mid); M->SetTranslucentSortPriority(-2);
        }
        else
        {
            FHitResult H; FCollisionQueryParams Q(TEXT("WorldHeal"), true, Chuck); if (World->LineTraceSingleByChannel(H, R.At + FVector(0, 0, 400), R.At - FVector(0, 0, 3000), ECC_Visibility, Q)) { R.At = H.ImpactPoint; R.N = H.ImpactNormal; } else R.N = FVector::UpVector; if (R.N.Z < .6) R.N = FVector::UpVector;
            R.U = FVector::VectorPlaneProject(FRotator(0, R.Yaw, 0).Vector(), R.N).GetSafeNormal(); R.V = FVector::CrossProduct(R.N, R.U);
            auto* D = NewObject<UDecalComponent>(this); D->SetupAttachment(RootComponent); D->SetDecalMaterial(R.Mid); D->FadeScreenSize = 0.f; D->SetSortOrder(3);
            // (a decal looks down its X; its picture's u runs along its Z and v along its Y)
            D->DecalSize = FVector(260.f + R.Len * .05f, R.Len * .5f * As, R.Len * .5f); D->RegisterComponent(); const FMatrix Mx = FRotationMatrix::MakeFromXZ(-R.N, R.U); D->SetWorldLocationAndRotation(R.At, Mx.Rotator()); R.V = Mx.GetUnitAxis(EAxis::Y);
            auto Put = [&](const TCHAR* K, const FVector& A) { R.Mid->SetVectorParameterValue(K, FLinearColor(float(A.X), float(A.Y), float(A.Z), 0.f)); }; Put(TEXT("AxisU"), R.U); Put(TEXT("AxisV"), R.V); Put(TEXT("AxisN"), R.N); R.Mid->SetVectorParameterValue(TEXT("Earth"), R.Earth);
        }
        R.Mid->SetScalarParameterValue(TEXT("Seed"), R.Seed); R.Mid->SetScalarParameterValue(TEXT("Aspect"), As); R.Mid->SetScalarParameterValue(TEXT("Wide"), R.Wide); R.Mid->SetScalarParameterValue(TEXT("Glow"), R.Glow); R.Mid->SetScalarParameterValue(TEXT("Wave"), R.bAir ? .7f : 1.f);
        R.Lamp = NewObject<UPointLightComponent>(this); R.Lamp->SetupAttachment(RootComponent); R.Lamp->SetMobility(EComponentMobility::Movable); R.Lamp->SetIntensityUnits(ELightUnits::Candelas); R.Lamp->SetIntensity(0.f); R.Lamp->SetAttenuationRadius(R.Len * 1.3f); R.Lamp->SetSourceRadius(R.Len * .08f); R.Lamp->SetCastShadows(false); R.Lamp->SetSpecularScale(.06f); R.Lamp->RegisterComponent(); R.Lamp->SetWorldLocation(R.At + R.N * (R.Len * .16f));
    }
    int32 Salt = 0; for (const FSlabAsk& A : Asks) BuildSlabs(A, ++Salt);
    for (FSeal& S : Seals)
    {
        S.Mid = Mat(TEXT("M_WorldWave")); if (!S.Mid) continue; S.Mid->SetVectorParameterValue(TEXT("Tint"), S.Tint); S.Decal = NewObject<UDecalComponent>(this); S.Decal->SetupAttachment(RootComponent); S.Decal->SetDecalMaterial(S.Mid); S.Decal->DecalSize = FVector(FMath::Min(S.R * .6f, 190.f), S.R, S.R); S.Decal->FadeScreenSize = 0.f; S.Decal->SetSortOrder(4); S.Decal->RegisterComponent(); S.Decal->SetWorldLocationAndRotation(S.At, FRotator(-90, 0, 0)); S.Decal->SetVisibility(false);
    }
    Light.Init(this, RootComponent, FVector::ZeroVector, 1400);
    Camera = World->SpawnActor<ACameraActor>(); auto* L = Camera->GetCameraComponent(); L->bConstrainAspectRatio = false; L->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(36.f / (2.f * Focal)))); if (PC) PC->SetViewTarget(Camera);
    FPostProcessSettings& P = L->PostProcessSettings; L->PostProcessBlendWeight = 1.f; P.bOverride_MotionBlurAmount = P.bOverride_MotionBlurMax = P.bOverride_MotionBlurTargetFPS = true; P.MotionBlurAmount = .5f; P.MotionBlurMax = 4.f; P.MotionBlurTargetFPS = 0; P.bOverride_VignetteIntensity = true; P.VignetteIntensity = .5f; P.bOverride_BloomIntensity = true; P.BloomIntensity = .9f; P.bOverride_SceneFringeIntensity = true; P.SceneFringeIntensity = .6f;
    auto Set = [](const TCHAR* N, float X) { if (auto* K = IConsoleManager::Get().FindConsoleVariable(N)) K->Set(X, ECVF_SetByConsole); }; Set(TEXT("r.MotionBlurQuality"), 4.f); if (!bStills) { Set(TEXT("r.ScreenPercentage"), 140.f); Set(TEXT("r.Shadow.MaxCSMResolution"), 4096.f); Set(TEXT("r.ViewDistanceScale"), 3.f); Set(TEXT("foliage.LODDistanceScale"), 3.f); }
    if (Chuck) Chuck->SetActorHiddenInGame(true); UE_LOG(LogTemp, Display, TEXT("CHUCK_FILM_BUILT rents=%d slabs=%d errors=%d"), Rents.Num(), Slabs.Num(), Errors);
}

// Pieces of the land that came away: each a broken plate with its own rock under it, hung over the chasm, home somewhere along it.
void AWorldHeal::BuildSlabs(const FSlabAsk& Ask, int32 Salt)
{
    const FRent& R = Rents[Ask.Rent]; FRandomStream Rd(9100 + Salt * 77); auto* Base_ = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Desert/M_MendPiece.M_MendPiece")); if (!Base_) { ++Errors; return; }
    auto* Mid = UMaterialInstanceDynamic::Create(Base_, this); Kept.Add(Mid); auto Tex = [&](const TCHAR* P, const FString& N, bool bN) { if (auto* T = LoadObject<UTexture>(nullptr, *WhPhoto(N, bN))) Mid->SetTextureParameterValue(P, T); else { ++Errors; UE_LOG(LogTemp, Warning, TEXT("CHUCK_FILM_MISSING %s"), *N); } };
    Tex(TEXT("D"), Ask.A, false); Tex(TEXT("NM"), Ask.A, true); Tex(TEXT("D2"), Ask.B, false); Tex(TEXT("NM2"), Ask.B, true); Mid->SetScalarParameterValue(TEXT("TA"), 300.f); Mid->SetScalarParameterValue(TEXT("TB"), 260.f); Mid->SetScalarParameterValue(TEXT("Glow"), 1.6f);
    for (int32 K = 0; K < Ask.N; ++K)
    {
        const float Sz = Ask.Size * Rd.FRandRange(.35f, 1.25f); const int32 Ns = Rd.RandRange(5, 8); const float Dp = Sz * Rd.FRandRange(.35f, .8f); FMapSurf S; TArray<FVector> Top, Low; const float A0 = Rd.FRandRange(0.f, 6.28f);
        for (int32 I = 0; I < Ns; ++I) { const float A = A0 + UE_TWO_PI * (I + Rd.FRandRange(-.28f, .28f)) / Ns, D = Sz * Rd.FRandRange(.72f, 1.1f); Top.Add(FVector(D * FMath::Cos(A), D * FMath::Sin(A) * .8f, Rd.FRandRange(-.03f, .03f) * Sz)); Low.Add(FVector(D * .5f * FMath::Cos(A + .2f), D * .5f * FMath::Sin(A + .2f) * .8f, -Dp * Rd.FRandRange(.7f, 1.2f))); }
        const FColor Gr = FLinearColor(.5f, .5f, .5f, 0.f).QuantizeRound(), Rk = FLinearColor(.42f, .4f, .4f, 1.f).QuantizeRound(); auto Tri = [&](const FVector& A, const FVector& B, const FVector& C, const FVector& Out, const FColor& Col, float Broken) { FVector Nn = FVector::CrossProduct(B - A, C - A).GetSafeNormal(); if ((Nn | Out) < 0.) Nn = -Nn; const FVector2D U(Broken, 0.f); const int32 I = S.Vert(A, Nn, U, Col); S.Vert(B, Nn, U, Col); S.Vert(C, Nn, U, Col); S.TriFacing(I, I + 1, I + 2, Nn); };
        const FVector Bot(0, 0, -Dp * 1.25f); for (int32 I = 0; I < Ns; ++I) { const int32 J = (I + 1) % Ns; const FVector Out = (Top[I] + Top[J]) * .5; Tri(FVector::ZeroVector, Top[I], Top[J], FVector::UpVector, Gr, 0.f); const FVector M1 = FMath::Lerp(Top[I], Low[I], .45) * FVector(1.12, 1.12, 1.), M2 = FMath::Lerp(Top[J], Low[J], .45) * FVector(1.12, 1.12, 1.); Tri(Top[I], Top[J], M2, Out, Rk, .34f); Tri(Top[I], M2, M1, Out, Rk, .34f); Tri(M1, M2, Low[J], Out, Rk, .1f); Tri(M1, Low[J], Low[I], Out, Rk, .1f); Tri(Low[I], Low[J], Bot, -FVector::UpVector, Rk, .04f); }
        auto* M = NewObject<UProceduralMeshComponent>(this); M->SetupAttachment(RootComponent); M->SetMobility(EComponentMobility::Movable); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->bReceivesDecals = false; M->RegisterComponent(); M->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); M->SetMaterial(0, Mid);
        FSlab Q; Q.C = M; Q.Mid = Mid; Q.Rent = Ask.Rent; Q.Size = Sz; const float X = Rd.FRandRange(-.82f, .82f), Y = Rd.FRandRange(-1.f, 1.f) * R.Wide * .7f * FMath::Sqrt(1.f - X * X); Q.Home = R.At + R.U * (X * R.Len * .5f) + R.V * (Y * R.Len * .5f);
        const float Up = Ask.Rise * Rd.FRandRange(.25f, 1.3f); Q.Away = R.N * Up + (R.U * Rd.FRandRange(-1.f, 1.f) + R.V * Rd.FRandRange(-1.f, 1.f)) * Up * .7f; Q.Turn = FRotator(Rd.FRandRange(-1.f, 1.f), Rd.FRandRange(-1.f, 1.f), Rd.FRandRange(-1.f, 1.f)) * 130.f; const float Hl = 1.f - FMath::Abs(X) * .78f; Q.Lock = FMath::Lerp(R.T0, R.T1, FMath::Pow(Hl, .62f)) - .06f; Q.Dur = Rd.FRandRange(.9f, 1.5f); Slabs.Add(Q);
    }
}

void AWorldHeal::Stage(float T)
{
    const float U0 = FMath::Clamp(T / Length, 0.f, 1.f), U = Ease == 0 ? U0 : Ease == 1 ? U0 * U0 : Ease == 2 ? U0 * (2.f - U0) : FMath::Lerp(U0, WhE(U0), .7f); FVector At = Along(Eye, U); const FVector To = Along(Aim, U); float Shut = 0.f, Jolt = 0.f; int32 Done = 0;
    for (FRent& R : Rents)
    {
        const float H = HealOf(R, T), After_ = T - R.T1, Scar = T < R.T0 ? 0.f : After_ < 0.f ? 1.f : FMath::Exp(-After_ * 2.1f); Shut += H; Done += After_ >= 0.f; if (After_ >= 0.f) Jolt += FMath::Exp(-After_ * 5.f); else if (T > R.T0) Jolt += .25f * H;
        if (!R.Mid) continue; R.Mid->SetScalarParameterValue(TEXT("Heal"), H); R.Mid->SetScalarParameterValue(TEXT("Scar"), Scar * .8f); const float Fl = .85f + .15f * FMath::Sin(T * 17.f + R.Seed) * FMath::Sin(T * 9.f);
        R.Lamp->SetIntensity(R.Candelas * Fl * (1.f - H) + R.Candelas * 1.5f * (After_ < 0.f ? FMath::Square(H) * .5f : FMath::Exp(-After_ * 3.f))); R.Lamp->SetLightColor(FMath::Lerp(WhViolet, WhGold, WhE(H * 1.2f)));
    }
    for (int32 K = 0; K < Slabs.Num(); ++K)
    {
        FSlab& S = Slabs[K]; const FRent& R = Rents[S.Rent]; const float Ul = (T - S.Lock + S.Dur) / S.Dur; const float Rem = Ul <= 0.f ? 1.f + .05f * FMath::Sin(T * .9f + K) : Ul < 1.f ? 1.f - Ul * Ul : 0.f; const float Af = T - S.Lock; const float Sink = Af > 0.f ? S.Size * 2.2f * WhE(Af / .5f) : 0.f;
        const FQuat Lie = FRotationMatrix::MakeFromZX(R.N, FRotator(0, K * 47.f, 0).Vector()).ToQuat(); S.C->SetWorldLocationAndRotation(S.Home + S.Away * Rem + R.N * (4.f - Sink), (S.Turn * (Rem + .12f * T * Rem)).Quaternion() * Lie); S.C->SetVisibility(Af < .5f);
    }
    for (FSeal& S : Seals) if (S.Decal) { const float K = (T - S.T) / 1.5f; S.Decal->SetVisibility(K > 0.f && K < 1.f); S.Mid->SetScalarParameterValue(TEXT("Run"), 1.f - FMath::Square(1.f - FMath::Clamp(K, 0.f, 1.f))); }
    // the dust of it: drawn up out of the chasm, then into the seam, then let go over the land
    const FVector E = At - Base; Light.Begin(E); const int32 Nr = FMath::Max(1, Rents.Num()); auto Rn = [](float A, float B) { const float V = FMath::Sin(A * 91.7f + B * 247.3f) * 43758.5453f; return V - FMath::FloorToFloat(V); };
    for (int32 I = 0; I < Rents.Num(); ++I)
    {
        const FRent& R = Rents[I]; const float H = HealOf(R, T), Dot = FMath::Clamp(float(FVector::Dist(R.At, At)) * .00085f, 1.2f, 30.f); const int32 N = 1000 / Nr;
        for (int32 J = 0; J < N; ++J)
        {
            const float Pd = 1.3f + 1.6f * Rn(J, 1.f), F = FMath::Frac(T / Pd + Rn(J, 2.f)), X = (Rn(J, 3.f) * 2.f - 1.f) * .92f, Y = (Rn(J, 4.f) * 2.f - 1.f), W = R.Wide * R.Len * .5f * FMath::Sqrt(1.f - X * X), Hh = R.Len * (.05f + .2f * Rn(J, 5.f)); const FVector L = R.At - Base + R.U * (X * R.Len * .5f); const float Br = .55f + .45f * FMath::Sin(T * (3.f + 5.f * Rn(J, 7.f)) + J); FVector P; float A;
            if (T < R.T1) { const float Pull = WhE(WhSp(T, R.T0, R.T0 + .6f)), Tw = F * 5.f + J; const FVector Rise = L + R.V * (Y * W * (1.f - .3f * F) + 30.f * FMath::Sin(Tw)) + R.N * (Hh * F), Into = L * 1. + (R.V * (Y * W * 5.f + R.Len * .12f * FMath::Sin(Tw) * (1.f - F)) + R.N * (Hh * 1.5f)) * FMath::Square(1.f - F); P = FMath::Lerp(Rise, Into, double(Pull)); A = FMath::Sin(PI * F) * (1.f - .6f * H); }
            else { const float S = T - R.T1, Go = 1.f - FMath::Exp(-S * 1.5f); P = L + R.V * (Y * R.Len * .9f * Go) + R.N * (Hh * 2.2f * Go * (.3f + Rn(J, 8.f)) + 40.f * FMath::Sin(S * 2.f + J)); A = FMath::Exp(-S * .8f); }
            Light.Dot(P, Dot * (.6f + 1.5f * FMath::Pow(Rn(J, 6.f), 4.f)), FMath::Lerp(WhViolet, WhGold, FMath::Clamp(H * 1.3f + (J % 4 == 0 ? .5f : 0.f), 0.f, 1.f)), A * Br * .8f);
        }
        // threads that draw its two sides together, where it is shutting
        if (T > R.T0 - .15f && T < R.T1) for (int32 J = 0; J < 26; ++J) { const float X = (Rn(J, 11.f) * 2.f - 1.f) * .9f, Lk = FMath::Lerp(R.T0, R.T1, FMath::Pow(1.f - FMath::Abs(X) * .78f, .62f)), K = (T - Lk + .75f) / .75f; if (K < 0.f || K > 1.f) continue; const float W = R.Wide * R.Len * .62f * (1.f - K) + 6.f; const FVector C = R.At - Base + R.U * (X * R.Len * .5f) + R.N * (R.Len * .02f + R.Len * .05f * FMath::Sin(PI * K)); Light.Streak(C - R.V * W + R.U * (40.f * FMath::Sin(J * 3.f)), C + R.V * W, Dot * 1.6f, J % 3 ? WhGold : WhViolet, FMath::Sin(PI * K) * .9f); }
        if (T >= R.T1) { const float S = T - R.T1; Light.Dot(R.At - Base + R.N * (R.Len * .03f), R.Len * (.35f + .6f * S), WhGold, .15f * FMath::Exp(-S * 4.5f)); }
    }
    Light.End();
    for (FHide& Hd : Hides) if (!Hd.bDone && T >= Hd.T)
    {
        Hd.bDone = true; int32 N = 0; for (TActorIterator<AActor> It(GetWorld()); It; ++It) { TInlineComponentArray<UPrimitiveComponent*> Cs(*It); for (UPrimitiveComponent* C : Cs) { bool bHit = C->GetName().Contains(Hd.What) || It->GetClass()->GetName().Contains(Hd.What); for (int32 M = 0; !bHit && M < C->GetNumMaterials(); ++M) if (UMaterialInterface* Mi = C->GetMaterial(M)) bHit = Mi->GetName().Contains(Hd.What) || Mi->GetBaseMaterial()->GetName().Contains(Hd.What); if (bHit && It.operator->() != this) { C->SetVisibility(false); ++N; } } }
        UE_LOG(LogTemp, Display, TEXT("CHUCK_FILM_HIDE %s components=%d"), *Hd.What, N); Errors += !N;
    }
    const float Sh = 1.2f + 7.f * FMath::Min(Jolt, 1.5f); At += FVector(FMath::Sin(T * 47.f), FMath::Sin(T * 39.f + 1.f), FMath::Sin(T * 53.f + 2.f)) * Sh * FMath::Clamp(Focal / 24.f, .6f, 1.f) + FVector(FMath::Sin(T * 1.7f), FMath::Sin(T * 1.3f + 2.f), FMath::Sin(T * 2.1f)) * 3.f;
    FRotator Ro = (To - At).Rotation(); Ro.Roll = FMath::Lerp(Roll0, Roll1, U) + .3f * FMath::Sin(T * 1.9f); Camera->SetActorLocationAndRotation(At, Ro);
    const float G = Rents.Num() ? WhE(FMath::Pow(Shut / Rents.Num(), 1.5f)) : 1.f, Sat = FMath::Lerp(Before.Sat, After.Sat, G), Gn = FMath::Lerp(Before.Gain, After.Gain, G); const FLinearColor Ti = FMath::Lerp(Before.Tint, After.Tint, G); FPostProcessSettings& P = Camera->GetCameraComponent()->PostProcessSettings; P.bOverride_ColorSaturation = P.bOverride_ColorGain = true; P.ColorSaturation = FVector4(1, 1, 1, Sat); P.ColorGain = FVector4(Ti.R, Ti.G, Ti.B, Gn);
}

void AWorldHeal::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds); if (bDone) return; UWorld* World = GetWorld(); auto* PC = World->GetFirstPlayerController(); Waited += DeltaSeconds;
    if (!bBuilt) { if (Waited > FMath::Max(1.5f, Settle - 2.f)) Build(); return; }
    if (PC && PC->GetPawn()) { PC->GetPawn()->SetActorHiddenInGame(true); if (PC->GetHUD()) PC->GetHUD()->bShowHUD = false; if (PC->GetViewTarget() != Camera) PC->SetViewTarget(Camera); }
    if (Waited < Settle + 2.f) { Stage(0.f); return; }   // (the eye settles on the first frame)
    auto End = [&]() { bDone = true; UE_LOG(LogTemp, Display, TEXT("CHUCK_FILM_COMPLETE failures=%d name=%s frames=%d folder=%s"), Errors, *Name, Frame, *Folder); if (PC) PC->ConsoleCommand(TEXT("quit")); };
    if (bStills)
    {
        Clock += FMath::Min(DeltaSeconds, .1f); Stage(Clock); if (NextStill < Stills.Num() && Clock >= Stills[NextStill]) { FScreenshotRequest::RequestScreenshot(Folder / FString::Printf(TEXT("%s_%03d.png"), *Name, FMath::RoundToInt(Stills[NextStill] * 100.f)), false, false); ++NextStill; ++Frame; } if (Clock > Length + .3f) End(); return;
    }
    if (Frame >= FMath::RoundToInt(Length * Rate)) { if (++NextStill > 20) End(); return; }
    Clock = Frame / Rate; Stage(Clock); FScreenshotRequest::RequestScreenshot(Folder / FString::Printf(TEXT("f_%04d.png"), Frame), false, false); ++Frame;
}
