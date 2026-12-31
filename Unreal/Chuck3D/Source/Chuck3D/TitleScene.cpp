// The start screen's place for Chuck (Claude, 2026-12-30). See TitleScene.h.
#include "TitleScene.h"
#include "CabinSetting.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ChuckCharacter.h"
#include "ChuckFlames.h"
#include "CitySetting.h"
#include "Components/ActorComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "DesertSand.h"
#include "DockGameMode.h"
#include "DockNPC.h"
#include "DockShips.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FeySpores.h"
#include "FeywildSetting.h"
#include "GameFramework/MovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ShipSetting.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
    struct FTitleRow { const TCHAR* Point; float X, Y, Z, Yaw; bool bLean; float Angle, Dist, Height, Fill; };
    const FTitleRow TitleRows[] = {
#include "TitleSpots.inl"
        {nullptr, 0.f, 0.f, 0.f, 0.f, false, 0.f, 0.f, 0.f, 0.f}};
    const FTitleRow* TitleRowOf(const FString& Point) { for (const FTitleRow& R : TitleRows) if (R.Point && Point == R.Point) return &R; return nullptr; }

    float TitleHalf(const AChuckCharacter* C) { return C->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(); }

    /** The best camera on him there: nothing between it and him, nothing against the lens, and some depth in the picture. */
    bool TitleLens(const AChuckCharacter* C, TitleScene::FSpot& S, float& Score)
    {
        const UWorld* World = C->GetWorld(); FCollisionQueryParams Q(SCENE_QUERY_STAT(ChuckTitleLens), true, C);
        const FVector Feet = S.At - FVector(0, 0, TitleHalf(C)); Score = -1e6f; TitleScene::FSpot Best = S;
        for (const float Dist : {330.f, 265.f, 215.f}) for (const float Angle : {26.f, -26.f, 40.f, -40.f, 54.f, -54.f, 12.f}) for (const float Height : {48.f, 78.f})
        {
            TitleScene::FSpot Try = S; Try.Dist = Dist; Try.Angle = Angle; Try.Height = Height; bool bClear = true; float Depth = 0.f, Deep = 0.f, Near = 0.f; int32 N = 0;
            for (const float U : {0.f, 1.f})
            {
                FVector Eye; FRotator Aim; TitleScene::Lens(Try, U, Eye, Aim); FHitResult H;
                if (World->OverlapAnyTestByChannel(Eye, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(16.f), Q)) { bClear = false; break; }
                const FVector Side = Aim.RotateVector(FVector::RightVector);
                for (const FVector& P : {Feet + FVector(0, 0, 8), Feet + FVector(0, 0, 30), Feet + FVector(0, 0, 62), Feet + FVector(0, 0, 45) + Side * 15.f, Feet + FVector(0, 0, 45) - Side * 15.f})
                    if (World->SweepSingleByChannel(H, Eye, FMath::Lerp(Eye, P, .93f), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(3.f), Q)) { bClear = false; break; }
                if (!bClear) break;
                for (int32 X = -4; X <= 4; ++X) for (int32 Y = -2; Y <= 2; ++Y)
                {
                    const FVector Dir = Aim.RotateVector(FVector(1.f, X * .25f * FMath::Tan(FMath::DegreesToRadians(TitleScene::Fov * .5f)), Y * .5f * .5625f * FMath::Tan(FMath::DegreesToRadians(TitleScene::Fov * .5f))));
                    const float D = World->LineTraceSingleByChannel(H, Eye, Eye + Dir * 6000.f, ECC_Visibility, Q) ? H.Distance : 6000.f;
                    const float L = FMath::Loge(FMath::Max(D, 20.f)); Depth += L; Deep += L * L; Near += D < Dist * .55f; ++N;
                }
            }
            if (!bClear || !N) continue;
            Depth /= N; const float Vary = FMath::Sqrt(FMath::Max(0.f, Deep / N - Depth * Depth));
            const float K = Vary * 6.f - Near / N * 14.f + (Dist > 300.f ? 2.f : Dist > 250.f ? .8f : 0.f) - (Height > 60.f ? .6f : 0.f) - (FMath::Abs(Angle) > 50.f ? .5f : 0.f);
            if (K > Score) { Score = K; Best = Try; }
        }
        if (Score > -1e5f) S = Best;
        return Score > -1e5f;
    }

    /** Walls to lean on round where he is, the best first, no two close together. */
    TArray<TitleScene::FSpot> TitleWalls(const AChuckCharacter* C, int32 Most)
    {
        struct FTry { TitleScene::FSpot S; float Score; }; TArray<FTry> All; TArray<TitleScene::FSpot> Out; const UWorld* World = C->GetWorld();
        const float Half = TitleHalf(C), Radius = C->GetCapsuleComponent()->GetUnscaledCapsuleRadius(); const FVector Home = C->GetActorLocation(), Feet = Home - FVector(0, 0, Half);
        FCollisionQueryParams Q(SCENE_QUERY_STAT(ChuckTitleWalls), false, C); TSet<FIntVector> Done;
        const auto Floor = [&](const FVector& P, float Up, float Down, FVector& On) { FHitResult H; if (!World->LineTraceSingleByChannel(H, P + FVector(0, 0, Up), P - FVector(0, 0, Down), ECC_Pawn, Q) || H.ImpactNormal.Z < .96f) return false; On = H.ImpactPoint; return true; };
        for (float R = 0.f; R <= 2600.f; R += 120.f) for (int32 I = 0, N = FMath::Max(1, FMath::RoundToInt(2.f * PI * R / 150.f)); I < N; ++I)
        {
            FVector On; if (!Floor(Feet + FRotator(0, 360.f * I / N, 0).Vector() * R, 160.f, 320.f, On)) continue;
            if (World->OverlapAnyTestByChannel(On + FVector(0, 0, Half + 3.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius, Half), Q)) continue;
            for (int32 K = 0; K < 12; ++K)
            {
                FHitResult H; const FVector Eye = On + FVector(0, 0, 34.f);
                if (!World->LineTraceSingleByChannel(H, Eye, Eye + FRotator(0, K * 30.f, 0).Vector() * 170.f, ECC_Pawn, Q) || FMath::Abs(H.ImpactNormal.Z) > .1f) continue;
                FVector Under, Spot, Normal; if (!Floor(H.ImpactPoint + H.ImpactNormal.GetSafeNormal2D() * (Radius + 8.f), 20.f, 60.f, Under)) continue;
                const FIntVector Cell(FMath::RoundToInt(Under.X / 45.), FMath::RoundToInt(Under.Y / 45.), FMath::RoundToInt(Under.Z / 60.)); if (Done.Contains(Cell)) continue; Done.Add(Cell);
                if (!C->FindLeanWall(Under + FVector(0, 0, Half + 2.f), Spot, Normal)) continue;
                FTry T; T.S.At = Spot; T.S.Yaw = float(Normal.Rotation().Yaw); T.S.bLean = true; if (!TitleLens(C, T.S, T.Score)) continue;
                T.Score -= float(FVector::Dist(Spot, Home)) / 700.f; FHitResult Seen; if (World->LineTraceSingleByChannel(Seen, Home + FVector(0, 0, 25.f), Spot + Normal * 25.f + FVector(0, 0, 25.f), ECC_Visibility, Q)) T.Score -= 1.2f;
                All.Add(T);
            }
        }
        All.Sort([](const FTry& A, const FTry& B) { return A.Score > B.Score; });
        for (const FTry& T : All)
        {
            bool bNear = false; for (const TitleScene::FSpot& O : Out) bNear |= FVector::Dist(O.At, T.S.At) < 260.f; if (bNear) continue;
            Out.Add(T.S); if (Out.Num() >= Most) break;
        }
        return Out;
    }
}

void TitleScene::Lens(const FSpot& S, float U, FVector& Eye, FRotator& Aim)
{
    const float Way = S.Angle >= 0.f ? 1.f : -1.f, Turn = S.Angle + Way * FMath::Lerp(-3.f, 3.f, U);
    const FVector Feet = S.At - FVector(0, 0, 32.5f), Mid = Feet + FVector(0, 0, 36.f);
    Eye = Feet + FRotator(0, S.Yaw + Turn, 0).Vector() * (S.Dist * FMath::Lerp(1.f, .965f, U)) + FVector(0, 0, S.Height);
    // Right of the middle: the words stand on the left.
    const FVector Dir = (Mid - Eye).GetSafeNormal(), Side = FVector::CrossProduct(FVector::UpVector, Dir).GetSafeNormal();
    Aim = (Mid + FVector(0, 0, 7.f) - Side * (FVector::Dist(Mid, Eye) * FMath::Tan(FMath::DegreesToRadians(Fov * .5f)) * .36f) - Eye).Rotation();
}

void TitleScene::Light(ACameraActor* Camera, const FSpot& S)
{
    if (!Camera) return;
    auto* L = Camera->FindComponentByClass<UPointLightComponent>();
    if (S.Fill <= 0.f) { if (L) L->DestroyComponent(); return; }
    if (!L)
    {
        L = NewObject<UPointLightComponent>(Camera); L->SetMobility(EComponentMobility::Movable); L->SetIntensityUnits(ELightUnits::Candelas);
        L->SetLightColor(FLinearColor(1.f, .9f, .78f)); L->SetAttenuationRadius(420.f); L->SetSourceRadius(22.f); L->SetSpecularScale(.25f);
        L->SetAbsolute(true, true, true); L->RegisterComponent();
    }
    // (well round from the camera, so his far side stays dark)
    L->SetIntensity(S.Fill); L->SetWorldLocation(S.At + FRotator(0, S.Yaw + S.Angle * .2f + (S.Angle >= 0.f ? 58.f : -58.f), 0).Vector() * 135.f + FVector(0, 0, 105.f));
}

FString TitleScene::Stand(const FString& Point)
{
    if (TitleRowOf(Point)) return Point;
    // (nothing to lean on that shows him: hedges, leaves, the dark)
    if (Point == TEXT("SewerLongJump")) return TEXT("SewerJump");
    if (Point == TEXT("FeyMazeMiddle")) return TEXT("FeyMaze");
    if (Point == TEXT("FeyDeepwoodNorth")) return TEXT("FeyDeepwood");
    if (Point == TEXT("CitySewerDrainCatwalk")) return TEXT("CitySewerDrain");
    if (Point == TEXT("CabinFir")) return TEXT("CabinFront");
    if (Point.StartsWith(TEXT("Ship"))) return TEXT("ShipDeck");
    if (Point == TEXT("CityThrow")) return TEXT("FeyTowerStudy");
    if (Point == TEXT("FeyRiver") || Point == TEXT("FeyLook")) return TEXT("FeyArrival");
    if (Point == TEXT("DesertBlast")) return TEXT("DesertTrio");
    if (Point == TEXT("DocksReturn")) return TEXT("Waterdeep");
    return Point;
}

TitleScene::FSpot TitleScene::Find(const AChuckCharacter* Chuck, const FString& Point)
{
    FSpot S; const FVector Home = Chuck->GetActorLocation(); FVector Spot, Normal;
    if (const FTitleRow* R = TitleRowOf(Point))
    {
        S.At = Home + FVector(R->X, R->Y, R->Z); S.Yaw = R->Yaw; S.bLean = R->bLean; S.Angle = R->Angle; S.Dist = R->Dist; S.Height = R->Height; S.Fill = R->Fill;
        // (the start has just set him down, a little over the ground: to the ground there)
        FHitResult H; if (Chuck->GetWorld()->LineTraceSingleByChannel(H, S.At + FVector(0, 0, 45.f), S.At - FVector(0, 0, 140.f), ECC_Pawn, FCollisionQueryParams(SCENE_QUERY_STAT(ChuckTitleGround), false, Chuck))) S.At.Z = H.ImpactPoint.Z + TitleHalf(Chuck) + 2.f;
        if (!R->bLean) return S;
        // (rough stone and rough ground: from a few places round it, the one nearest to the place picked)
        float Near = 24.f; const FVector Place = S.At, Out = FRotator(0, S.Yaw, 0).Vector(), Along(-Out.Y, Out.X, 0); const float Way = S.Yaw; bool bWall = false;
        for (const float Up : {0.f, 5.f, -5.f}) for (const float Off : {3.f, 9.f, 16.f, 0.f}) for (const float Side : {0.f, 5.f, -5.f})
            if (Chuck->FindLeanWall(Place + Out * Off + Along * Side + FVector(0, 0, Up), Spot, Normal) && FVector::Dist(Spot, Place) < Near && FMath::Abs(FMath::FindDeltaAngleDegrees(float(Normal.Rotation().Yaw), Way)) < 25.f)
            { Near = FVector::Dist(Spot, Place); S.At = Spot; S.Yaw = float(Normal.Rotation().Yaw); bWall = true; }
        if (bWall) return S;
        UE_LOG(LogTemp, Warning, TEXT("CHUCK_TITLE_WALL_GONE point=%s at=%s"), *Point, *S.At.ToCompactString());
    }
    S = FSpot(); S.At = Home; S.Yaw = float(Chuck->GetActorRotation().Yaw); float Score, Best = -1e6f; const FSpot Plain = S; FSpot Pick = S;
    for (const float Turn : {0.f, 60.f, -60.f, 120.f, -120.f, 180.f}) { FSpot T = Plain; T.Yaw += Turn; if (TitleLens(Chuck, T, Score) && Score > Best) { Best = Score; Pick = T; } }
    return Pick;
}

void TitleScene::Liven(UWorld* World, bool bOn)
{
    // (the renderer keeps no history of a held world: jagged edges, thin smoke in dots; the title's camera and he do move)
    World->bIsCameraMoveableWhenPaused = bOn;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        AActor* A = *It;
        if (!(A->IsA<AChuckFlames>() || A->IsA<AFeySpores>() || A->IsA<ACitySetting>() || A->IsA<ADesertSandFx>() || A->IsA<AShipSetting>() || A->IsA<ACabinSetting>()
            || A->IsA<AFeywildSetting>() || A->IsA<ADockShips>() || A->IsA<ADockNPC>() || A->IsA<AChuckCharacter>())) continue;
        A->SetTickableWhenPaused(bOn);
        for (UActorComponent* C : A->GetComponents()) if (C && !C->IsA<UMovementComponent>()) C->PrimaryComponentTick.bTickEvenWhenPaused = bOn;
    }
}

bool TitleScene::Survey(ADockHUD* Hud, const TArray<FString>& Points)
{
    FString Asked; if (!FParse::Value(FCommandLine::Get(), TEXT("ChuckTitleSurvey="), Asked, false)) return false;
    struct FRun { TArray<FString> Points; TArray<FSpot> Spots; int32 I = -1, Shot = 0; double At = 0; FVector Home; TWeakObjectPtr<ACameraActor> Cam; FTimerHandle Timer; float Settle = 5.f; bool bTaken = false; };
    auto R = MakeShared<FRun>(); TArray<FString> Only; Asked.ParseIntoArray(Only, TEXT(",")); const bool bTable = Only.Contains(TEXT("table"));   // (table: the places picked, one still each)
    for (const FString& P : Points) if (Only.ContainsByPredicate([&](const FString& O) { return O == TEXT("all") || (O == TEXT("table") && Only.Num() == 1) || (O.EndsWith(TEXT("*")) ? P.StartsWith(O.LeftChop(1)) : P == O); })) R->Points.Add(P);
    UWorld* World = Hud->GetWorld(); FParse::Value(FCommandLine::Get(), TEXT("ChuckTitleSettle="), R->Settle);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_TITLE_SURVEY points=%d"), R->Points.Num());
    World->GetTimerManager().SetTimer(R->Timer, [R, World, bTable]()
    {
        const double Now = World->GetTimeSeconds(); auto* PC = World->GetFirstPlayerController(); auto* C = PC ? Cast<AChuckCharacter>(PC->GetPawn()) : nullptr; auto* Mode = World->GetAuthGameMode<ADockGameMode>(); if (!C || !Mode) return;
        const auto Show = [&]()
        {
            const FSpot& S = R->Spots[R->Shot]; C->BeginTitlePose(S.At, S.Yaw, S.bLean); FVector Eye; FRotator Aim; Lens(S, .5f, Eye, Aim);
            if (!R->Cam.IsValid()) { R->Cam = World->SpawnActor<ACameraActor>(Eye, Aim); R->Cam->GetCameraComponent()->SetFieldOfView(Fov); R->Cam->GetCameraComponent()->bConstrainAspectRatio = false; }
            R->Cam->SetActorLocationAndRotation(Eye, Aim); Light(R->Cam.Get(), S); PC->SetViewTarget(R->Cam.Get()); R->At = Now; R->bTaken = false;
        };
        if (R->Spots.Num() && R->Shot < R->Spots.Num())
        {
            if (Now - R->At > 1.1 && !R->bTaken)
            {
                R->bTaken = true; const FSpot& S = R->Spots[R->Shot]; const FVector D = S.At - R->Home;
                FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("Title/%s_%d.png"), *R->Points[R->I], R->Shot), false, false);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_TITLE_SPOT %s %d %.1f %.1f %.1f %.1f %d %.0f %.0f %.0f"), *R->Points[R->I], R->Shot, D.X, D.Y, D.Z, S.Yaw, S.bLean, S.Angle, S.Dist, S.Height);
            }
            if (Now - R->At > 1.35) { if (++R->Shot < R->Spots.Num()) Show(); else R->Spots.Reset(); }
            return;
        }
        if (R->I >= 0 && R->At > 0. && Now - R->At < R->Settle && R->Home.IsZero()) return;
        if (R->I >= 0 && R->Home.IsZero())   // settled at the checkpoint: look round it
        {
            C->EndTitlePose(); R->Home = C->GetActorLocation(); const double T0 = FPlatformTime::Seconds();
            if (bTable) R->Spots = {Find(C, R->Points[R->I])};
            else { R->Spots = TitleWalls(C, 4); if (R->Spots.Num() < 2) { FSpot S = Find(C, TEXT("-")); R->Spots.Add(S); } }
            UE_LOG(LogTemp, Display, TEXT("CHUCK_TITLE_LOOKED %s spots=%d ms=%.0f"), *R->Points[R->I], R->Spots.Num(), (FPlatformTime::Seconds() - T0) * 1000.); R->Shot = 0; Show(); return;
        }
        if (++R->I >= R->Points.Num()) { World->GetTimerManager().ClearTimer(R->Timer); UE_LOG(LogTemp, Display, TEXT("CHUCK_TITLE_SURVEY_DONE points=%d"), R->Points.Num()); FPlatformMisc::RequestExit(false); return; }
        C->EndTitlePose(); PC->SetViewTarget(C); R->Home = FVector::ZeroVector; R->At = Now; const bool bOk = Mode->StartFromMenu(R->Points[R->I]); if (!bOk) UE_LOG(LogTemp, Warning, TEXT("CHUCK_TITLE_NO_START %s"), *R->Points[R->I]);
        R->At = World->GetTimeSeconds();
    }, .05f, true);
    return true;
}
