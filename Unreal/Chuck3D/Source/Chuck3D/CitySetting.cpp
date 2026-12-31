#include "CitySetting.h"
#include "CityCarnage.h"
#include "CityDayLife.h"
#include "CityTraffic.h"
#include "CityAwnings.h"
#include "CigarettePickup.h"
#include "CityAlligator.h"
#include "CityTrike.h"
#include "FeyMesh.h"
#include "FallCutscene.h"
#include "ChuckCharacter.h"
#include "ChuckClimbable.h"
#include "EngineUtils.h"
#include "ProceduralMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Info.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"

// The rainy city's first street (Claude, 2026-12-08; CitySetting.h, docs/regions/CITY.md).
using namespace City;

namespace
{
    // M_CityStreet's surfaces (vertex alpha: kind = round((A*255-12)/25)).
    enum EKind : uint8 { KAsphalt, KSlab, KBrick, KStone, KMetal, KWindow, KGlow, KPaint, KCard, KRender };
    FColor K(EKind Kind, float R, float G, float B)
    {
        return FColor(uint8(FMath::Clamp(R, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(G, 0.f, 1.f) * 255.f + .5f), uint8(FMath::Clamp(B, 0.f, 1.f) * 255.f + .5f), uint8(12 + 25 * Kind));
    }
    const FColor Asphalt = K(KAsphalt, .5f, .5f, .5f), Slab = K(KSlab, 1.f, 1.f, 1.f), CurbStone = K(KStone, .82f, .82f, .8f);
    const FColor Iron = K(KMetal, .05f, .055f, .06f), Steel = K(KMetal, .38f, .39f, .4f), Green = K(KMetal, .06f, .16f, .09f);
    const FColor White = K(KPaint, .75f, .75f, .72f), Yellow = K(KPaint, .8f, .58f, .08f), BagBlack = K(KMetal, .015f, .015f, .02f);
    const FColor LampGlass = K(KGlow, 1.f, .7f, .38f), Card = K(KCard, .52f, .38f, .22f), Sand = K(KRender, .6f, .55f, .45f);
    const FColor Astralish = K(KGlow, .2f, .5f, .8f);
    // A cylinder (a lathe from a profile top to bottom).
    void Can(FMapSurf& S, const FVector& Foot, float R, float H, int32 Segs, const FColor& Col)
    {
        const FVector2D Prof[] = {{0.f, H}, {R, H}, {R, 0.f}};
        S.Lathe(Foot, Prof, Segs, Col);
    }
    // A box between two corners (axis aligned).
    void Block(FMapSurf& S, const FVector& A, const FVector& B, const FColor& Col)
    {
        S.Box((A + B) * .5f, (B - A).GetAbs() * .5f, 0.f, Col);
    }
    // A thin box from A to B (a rail, a stair stringer, a pole): W x W across.
    void Bar(FMapSurf& S, const FVector& A, const FVector& B, float W, const FColor& Col)
    {
        const FVector D = B - A; const float L = static_cast<float>(D.Size());
        if (L < 1.f) return;
        const FVector X = D / L;
        const FVector Y = (FMath::Abs(X.Z) > .95f ? FVector::RightVector : FVector::CrossProduct(FVector::UpVector, X)).GetSafeNormal();
        const FVector Z = FVector::CrossProduct(X, Y);
        const FVector C = (A + B) * .5f; const float H = W * .5f;
        auto P = [&](float U, float V, float Wd) { return C + X * (U * L * .5f) + Y * (V * H) + Z * (Wd * H); };
        S.Face(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z, Col);
        S.Face(P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), P(1, -1, -1), -Z, Col);
        S.Face(P(-1, 1, -1), P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), Y, Col);
        S.Face(P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1), -Y, Col);
        S.Face(P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), P(1, -1, 1), X, Col);
        S.Face(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1), -X, Col);
    }
    // A window band on a facade: a quad facing Out, its UVs in windows (columns across, floors up) for M_CityStreet's kind 5.
    void WindowGrid(FMapSurf& S, const FVector& A, const FVector& B, float Z0, float Z1, const FVector& Out, int32 Cols, int32 Rows, const FColor& Frame)
    {
        const int32 I0 = S.Vert(FVector(A.X, A.Y, Z0), Out, FVector2D(0, 0), Frame), I1 = S.Vert(FVector(B.X, B.Y, Z0), Out, FVector2D(Cols, 0), Frame);
        const int32 I2 = S.Vert(FVector(B.X, B.Y, Z1), Out, FVector2D(Cols, Rows), Frame), I3 = S.Vert(FVector(A.X, A.Y, Z1), Out, FVector2D(0, Rows), Frame);
        S.TriFacing(I0, I1, I2, Out); S.TriFacing(I0, I2, I3, Out);
    }
}

FVector CityOrigin() { return AFallCutscene::LandingSpot() + FVector(0, -4800000, 0); }
bool InCity(const FVector& World)
{
    const FVector L = CityLocal(World);
    // (2026-12-12) wide round both cities: a jump off either one's edge toward the far towers fell outside this, and the
    // respawn then put him at the (hidden, floorless) dock, dying again for ever
    return (FMath::Abs(L.Y) < 200000.f && L.X > -400000.f && L.X < 200000.f && L.Z > -60000.f && L.Z < 400000.f) || InCityDay(World);
}
// (2026-12-08) The night city (0); the sewer (1, since 2026-12-09: under ground in its bounds); the day city (2) when it is built.
bool InCityD6(const FVector& World)
{
    // (2026-12-13) D6, the collided street, east of the building site (from the crane's counter-jib's end on)
    const FVector L = CityLocal(World) - DayAt;
    return InCityDay(World) && L.X > D6X0 - 1300.f && L.Y > 7000.f && L.Y < 15500.f && L.Z > -500.f;
}
// (2026-12-13) 3: D6 plays the Beholder fight's music (the 2D game's City Day 6)
int32 CityMusicPart(const FVector& World) { return InCityDay(World) ? (InCityD6(World) ? 3 : 2) : InCitySewer(World) && CityLocal(World).Z < -150.f ? 1 : InCity(World) ? 0 : -1; }
FVector CitySpawn() { return CityWorld(SpotAt + FVector(0, 0, 34.65f + 2.f)); }
float CitySpawnYaw() { return SpotYaw; }

ACitySetting::ACitySetting()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Rand.Initialize(1208);
}

ACitySetting* ACitySetting::Get(const UWorld* World)
{
    if (!World) return nullptr;
    for (TActorIterator<ACitySetting> It(const_cast<UWorld*>(World)); It; ++It) return *It;
    return nullptr;
}

ACitySetting* ACitySetting::Enter(UWorld* World)
{
    if (!World) return nullptr;
    if (ACitySetting* Existing = Get(World)) return Existing;
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
    // Whatever stage stands goes dark, still and silent, as AFeywildSetting::Enter does (the throw's scene, its camera and
    // the summoning light stay).
    int32 Hidden = 0;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        AActor* A = *It;
        if (A == Chuck || A->GetAttachParentActor() == Chuck || A->IsA<AController>() || A->IsA<APlayerCameraManager>() || A->IsA<AHUD>()) continue;
        const FString Class = A->GetClass()->GetName();
        if (Class.Contains(TEXT("CityThrow")) || Class.Contains(TEXT("CameraActor")) || Class.Contains(TEXT("AstralSummon")) || Class.Contains(TEXT("ChuckFlames"))) continue;
        TInlineComponentArray<UActorComponent*> Parts(A);
        auto Dark = [](UActorComponent* Part) { if (Part->IsA<ULightComponentBase>() || Part->IsA<UExponentialHeightFogComponent>() || Part->IsA<USkyAtmosphereComponent>() || Part->IsA<UVolumetricCloudComponent>()) Cast<USceneComponent>(Part)->SetVisibility(false); };
        if (A->IsA<AInfo>()) { for (auto* Part : Parts) Dark(Part); continue; }
        if (auto* Volume = Cast<APostProcessVolume>(A)) Volume->bEnabled = false;
        A->SetActorHiddenInGame(true); A->SetActorEnableCollision(false); A->SetActorTickEnabled(false);
        for (auto* Part : Parts)
        {
            if (auto* Audio = Cast<UAudioComponent>(Part)) Audio->Stop();
            else if (auto* Post = Cast<UPostProcessComponent>(Part)) Post->bEnabled = false;
            else Dark(Part);
            if (Part != A->GetRootComponent()) Part->SetComponentTickEnabled(false);
        }
        ++Hidden;
    }
    FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Stage = World->SpawnActor<ACitySetting>(CityOrigin(), FRotator::ZeroRotator, P);
    Stage->Build();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_ENTER hidden=%d triangles=%d lamps=%d missing=%d"), Hidden, Stage->Triangles, Stage->Lamps.Num(), Stage->Missing);
    return Stage;
}

UProceduralMeshComponent* ACitySetting::Emit(const TCHAR* Name, FMapSurf& S, UMaterialInterface* Material, bool bSolid, bool bShadow)
{
    auto* Mesh = NewObject<UProceduralMeshComponent>(this, FName(Name)); Mesh->SetupAttachment(RootComponent);
    Mesh->SetRelativeLocation(FVector::ZeroVector); Mesh->bUseComplexAsSimpleCollision = true; Mesh->bUseAsyncCooking = false; Mesh->RegisterComponent();
    Mesh->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, bSolid);
    Missing += !Material; Mesh->SetMaterial(0, Material);
    Mesh->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    if (bSolid) Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    Mesh->SetCastShadow(bShadow);
    Mesh->bNeverDistanceCull = true;
    Triangles += S.T.Num() / 3;
    return Mesh;
}

void ACitySetting::Build()
{
    Street = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"));
    if (Street) StreetMid = UMaterialInstanceDynamic::Create(Street, this);
    if (StreetMid)   // (2026-12-10) the ground's and the sewer's heights for the worn look (grime low; the sewer's own brick and slime)
    {
        const float Gz = static_cast<float>(CityOrigin().Z);
        StreetMid->SetScalarParameterValue(TEXT("Ground"), Gz);
        StreetMid->SetScalarParameterValue(TEXT("SewerZ"), Gz - 250.f);
        StreetMid->SetScalarParameterValue(TEXT("SewerFloor"), Gz + CitySewerWalkZ() - 40.f);
    }
    UMaterialInterface* Mat = StreetMid ? static_cast<UMaterialInterface*>(StreetMid) : Street;
    FMapSurf Walls, Solid, Ground, Props;
    // (2026-12-09) The stretched cloth he bounces off: its own actor, its sheets moved as they sag (added as the lots are built).
    {
        FActorSpawnParameters P; P.Owner = this;
        Awnings = GetWorld()->SpawnActor<ACityAwnings>(CityOrigin(), FRotator::ZeroRotator, P);
        if (Awnings) Awnings->SetMaterial(Mat);
    }
    BuildBuildings(Walls, Solid);
    BuildSummits(Walls, Solid);
    BuildStreet(Ground, Walls);
    BuildProps(Props);
    BuildTunnels(Props);
    // (2026-12-10) the look pass: neon, trees, graffiti, steam, cafe furniture and the rest (CityDressing.cpp)
    FMapSurf Neon, Leaves, TagSurf;
    BuildDressing(Walls, Solid, Neon, Leaves, TagSurf);
    // (2026-12-09) The sewer under the yard and the highway (CitySewer.cpp, CITY.md S1-S2).
    FMapSurf Sewer, SewerLook, SewerWater, SewerFalls, SewerSludge, SewerDeep;
    BuildSewer(Sewer, SewerLook, SewerWater, SewerFalls);
    BuildToxicWorks(Sewer, SewerLook, SewerSludge, SewerDeep);   // (2026-12-10, S3)
    BuildReach(Sewer, SewerLook, SewerSludge);                   // (2026-12-10, S4: the alligator's reach)
    BuildSewerRun(Sewer, SewerLook, SewerSludge, SewerDeep);          // (2026-12-12, the storm drain up to the manhole)
    // (2026-12-10, the user: the works "too dark to complete") a soft warm fill over every third point of the way through the
    // works and the cistern's landings, so each next landing reads
    for (int32 I = 0; I < WorksRoute.Num(); I += 3) { AddColorLamp(WorksRoute[I].P + FVector(0, 0, 280.f), FLinearColor(1.f, .82f, .6f), 22.f, 950.f); Lamps.Last()->SetSourceRadius(0.f); Lamps.Last()->SetSpecularScale(0.f); }
    Emit(TEXT("CityBuildings"), Walls, Mat, false, true);
    Emit(TEXT("CityBuildingBlock"), Solid, Mat, true, false)->SetVisibility(false);
    Emit(TEXT("CityGround"), Ground, Mat, true, true);
    Emit(TEXT("CityProps"), Props, Mat, true, true);
    Emit(TEXT("CitySewer"), Sewer, Mat, true, true);
    AddSewerTags(TagSurf);   // (after the sewer's collision exists: each tag is fitted to its wall by traces)
    {
        auto Load = [](const TCHAR* Path) { return LoadObject<UMaterialInterface>(nullptr, Path); };   // (Emit counts a missing one)
        Emit(TEXT("CityNeon"), Neon, Load(TEXT("/Game/Art/City/M_CityNeon.M_CityNeon")), false, false);
        Emit(TEXT("CityLeaves"), Leaves, Load(TEXT("/Game/Art/City/M_CityLeaf.M_CityLeaf")), false, true);
        Emit(TEXT("CityTags"), TagSurf, Load(TEXT("/Game/Art/City/M_CityGraffiti.M_CityGraffiti")), false, false);
    }
    Emit(TEXT("CitySewerLook"), SewerLook, Mat, false, true);
    {
        UMaterialInterface* Dark = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_SewerWater.M_SewerWater"));
        UMaterialInterface* Spill = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_SewerStream.M_SewerStream"));
        Emit(TEXT("CitySewerWater"), SewerWater, Dark, false, false);
        Emit(TEXT("CitySewerFalls"), SewerFalls, Spill, false, false);
        Emit(TEXT("CitySewerSludge"), SewerSludge, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CitySludge.M_CitySludge")), false, false);
        Emit(TEXT("CitySewerDeep"), SewerDeep, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_AstralDepth.M_AstralDepth")), false, false);
    }
    // (2026-12-10, CityDay.cpp) The day city downtown: after the dressing, which is the night's alone
    {
        FMapSurf DWalls, DSolid, DGround, DProps, DLeaves, DAstral, DWater, DFalls, DOil;
        DayOil = &DOil;   // (2026-12-13) the Astral's upright oil veils (CityDay.cpp OilVeil)
        BuildDay(DWalls, DSolid, DGround, DProps, DLeaves, DAstral, DWater, DFalls);
        DayOil = nullptr;
        if (UProceduralMeshComponent* Oil = Emit(TEXT("CityDayOil"), DOil, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_AstralOilDay.M_AstralOilDay")), false, false)) Oil->SetTranslucentSortPriority(2);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_OIL_VEILS veils=%d tris=%d"), OilVeils, DOil.T.Num() / 3);
        Emit(TEXT("CityDayWater"), DWater, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_FountainBasinWater.M_FountainBasinWater")), false, false);
        Emit(TEXT("CityDayFalls"), DFalls, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_FountainJetWater.M_FountainJetWater")), false, false);
        Emit(TEXT("CityDayBuildings"), DWalls, Mat, false, true);
        Emit(TEXT("CityDayBlock"), DSolid, Mat, true, false)->SetVisibility(false);
        Emit(TEXT("CityDayGround"), DGround, Mat, true, true);
        Emit(TEXT("CityDayProps"), DProps, Mat, true, true);
        {   // (2026-12-11) by day the leaves read dark against the bright overcast: their own instance, brighter
            UMaterialInterface* Leaf = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityLeaf.M_CityLeaf"));
            UMaterialInstanceDynamic* DayLeaf = Leaf ? UMaterialInstanceDynamic::Create(Leaf, this) : nullptr;
            if (DayLeaf) DayLeaf->SetScalarParameterValue(TEXT("Dim"), 1.25f);
            Emit(TEXT("CityDayLeaves"), DLeaves, DayLeaf ? static_cast<UMaterialInterface*>(DayLeaf) : Leaf, false, true);
        }
        Emit(TEXT("CityDayAstral"), DAstral, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_AstralDepth.M_AstralDepth")), false, false);
    }
    BuildMetropolis();
    // The Astral breaks where a street runs out of the city (M_AstralDepth). No hidden walls: buildings or the Astral close it.
    {
        FMapSurf Astral;
        BuildAstral(Astral);
        UMaterialInterface* Depth = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_AstralDepth.M_AstralDepth"));
        Emit(TEXT("CityAstralBreak"), Astral, Depth, false, false);
    }
    // The sky: a dome of low overcast lit orange from beneath by the city.
    {
        FMapSurf Dome; constexpr int32 Segs = 48, Bands = 24; constexpr float Rad = 600000.f;
        TArray<TArray<int32>> Grid; Grid.SetNum(Bands + 1);
        for (int32 I = 0; I <= Bands; ++I)
            for (int32 J = 0; J <= Segs; ++J)
            {
                const float Th = PI * (-.5f + float(I) / Bands) * .999f, Ph = 2.f * PI * J / Segs;
                const FVector D(FMath::Cos(Ph) * FMath::Cos(Th), FMath::Sin(Ph) * FMath::Cos(Th), FMath::Sin(Th));
                Grid[I].Add(Dome.Vert(D * Rad, -D, FVector2D::ZeroVector, FColor::White));
            }
        for (int32 I = 0; I < Bands; ++I) for (int32 J = 0; J < Segs; ++J) Dome.Quad(Grid[I][J], Grid[I][J + 1], Grid[I + 1][J + 1], Grid[I + 1][J]);
        UMaterialInterface* SkyMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CitySky.M_CitySky"));
        if (SkyMat) SkyMid = UMaterialInstanceDynamic::Create(SkyMat, this);   // (2026-12-10: its Day for the day city)
        auto* Mesh = Emit(TEXT("CitySky"), Dome, SkyMid ? static_cast<UMaterialInterface*>(SkyMid) : SkyMat, false, false);
        Mesh->SetBoundsScale(4.f);
    }
    BuildLight();
    BuildPeople();
    BuildRaccoons();
    PlaceSewerRats();
    PlaceGator();
    // (2026-12-10, the user: "build a tricycle 'mount' for Chuck in city ally") a child's tricycle left in N3's east alley,
    // near its N1 end, facing up the alley
    Trike = ACityTrike::PlaceAt(GetWorld(), CityWorld(FVector(3000.f - 60.f, WalkOut + 420.f, CurbH + 200.f)), 90.f);
    // (2026-12-12, the user: "I want a tricycle in day city") another, by the plaza's south-west bench, facing the fountain
    DayTrike = ACityTrike::PlaceAt(GetWorld(), CityWorld(DayAt + FVector(-1500.f, 9700.f, CurbH + 200.f)), 48.f);
    // (2026-12-31, the user: "I thought there was a tricycle near the sewer exit in day city") one more, just along the
    // sidewalk from the manhole he climbs out of, pointed the way on
    ExitTrike = ACityTrike::PlaceAt(GetWorld(), CityWorld(DayAt + FVector(DayManhole.X + 205.f, DayManhole.Y - 25.f, CurbH + 120.f)), 12.f);
    // (2026-12-13, the user: "add a tricycle to the new day city part by the chult ground") on D6's road between the west
    // breach and Chult's patch, pointed east down the street (the raptor attack's ride)
    CollidedTrike = ACityTrike::PlaceAt(GetWorld(), CityWorld(DayAt + FVector(27850.f, 9250.f, 200.f)), 20.f);
    // (2026-12-13, the user: "add the tricycle close to where the player will arrive after the crane jump") one more at the foot
    // of the landing building's fire escape, pointed east down the street
    LandingTrike = ACityTrike::PlaceAt(GetWorld(), CityWorld(DayAt + LandingTrikeAt), -8.f);
    if (!ACityDayLife::Get(GetWorld())) GetWorld()->SpawnActor<ACityDayLife>(CityWorld(DayAt + DayFountain), FRotator::ZeroRotator);
    // (2026-12-13) D6's raptor attack (CityCarnage.cpp): asleep until he comes east of the building site
    if (!ACityCarnage::Get(GetWorld())) GetWorld()->SpawnActor<ACityCarnage>(CityWorld(DayAt + FVector(28000.f, 9600.f, 300.f)), FRotator::ZeroRotator);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRIKE placed=%d at=%s day=%d collided=%d landing=%d exit=%d"), Trike != nullptr, Trike ? *CityLocal(Trike->GetActorLocation()).ToCompactString() : TEXT("none"), DayTrike != nullptr, CollidedTrike != nullptr, LandingTrike != nullptr, ExitTrike != nullptr);
    // (2026-12-09) The night city's single cigarettes: fire-escape tops, each summit's top, the awning chain's roof, the tunnel.
    for (const FCitySummit& Sm : Summits) CigPockets.Add(Sm.Stand + FVector(0, 0, 0));
    // (2026-12-12, CITY.md building order 5) the day city's: one at the end of every day climb (scaffold tops, the far roof, the
    // building site past the party walls; the crane's is its summit's), one on the sewer's storm-drain landing past the chimney
    for (const TArray<FEscapeStep>& Way : DayRoutes)
        if (Way.Num() && !CigPockets.ContainsByPredicate([&](const FVector& C) { return FVector::Dist(C, Way.Last().P) < 150.f; }))
            CigPockets.Add(Way.Last().P + FVector(25.f, 15.f, 0.f));
    if (SewerRunRoute.Num()) CigPockets.Add(SewerRunRoute.Last().P + FVector(-40.f, -60.f, 0.f));
    for (const FVector& P : CigPockets)
        // (2026-12-10, the user: cigarettes "float off of the ground") spawned with no throw they count as landed where they
        // appear, so they appear on the spot itself (they were 30 cm over it), lying flat
        if (ACigarettePickup* Cg = ACigarettePickup::Spawn(GetWorld(), CityWorld(P + FVector(0, 0, .8f)), FVector::ZeroVector, static_cast<float>(CityWorld(P).Z)))
        {
            Cg->SetActorRotation(FRotator(0.f, FMath::Fmod(FMath::Abs(static_cast<float>(P.X) * .37f + static_cast<float>(P.Y) * .61f), 360.f), 0.f));
            Cigarettes.Add(Cg);
        }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CIGARETTES placed=%d of=%d"), Cigarettes.Num(), CigPockets.Num());
    // (2026-12-09, building order 6) The highway's traffic.
    {
        FActorSpawnParameters P; P.Owner = this;
        Traffic = GetWorld()->SpawnActor<ACityTraffic>(CityOrigin(), FRotator::ZeroRotator, P);
        Missing += !Traffic || Traffic->GetMissing();
    }
    // The rain: streaks round the view (M_CityRain), and its sound.
    {
        UStaticMesh* Quad = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
        Rain = NewObject<UInstancedStaticMeshComponent>(this, TEXT("CityRain"));
        Rain->SetupAttachment(RootComponent); Rain->SetStaticMesh(Quad); Rain->SetMobility(EComponentMobility::Movable);
        Rain->SetCollisionEnabled(ECollisionEnabled::NoCollision); Rain->SetCastShadow(false);
        Rain->SetUsingAbsoluteLocation(true); Rain->SetUsingAbsoluteRotation(true); Rain->SetUsingAbsoluteScale(true);
        Rain->bNeverDistanceCull = true;
        UMaterialInterface* RainMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityRain.M_CityRain"));
        Missing += !RainMat; Rain->SetMaterial(0, RainMat);
        Rain->RegisterComponent();
        constexpr int32 N = 2000;   // (2026-12-10: 3200, "a bit too heavy")
        Drops.SetNum(N);
        TArray<FTransform> Zero; Zero.Init(FTransform(FQuat::Identity, GetActorLocation(), FVector::ZeroVector), N);
        Rain->AddInstances(Zero, false, true);
        for (FDrop& D : Drops) { D.P = GetActorLocation() + FVector(Rand.FRandRange(-1600.f, 1600.f), Rand.FRandRange(-1600.f, 1600.f), Rand.FRandRange(-600.f, 1800.f)); D.Speed = Rand.FRandRange(850.f, 1150.f); D.Len = Rand.FRandRange(50.f, 90.f); }
        if (auto* Wave = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_StormRain_00.SFX_StormRain_00")))
        {
            RainSound = UGameplayStatics::CreateSound2D(this, Wave, .55f, 1.f, 0.f, nullptr, false, false);
            if (RainSound) RainSound->Play();
        }
    }
}

void ACitySetting::BuildLight()
{
    auto Attach = [&](USceneComponent* C, const FVector& At = FVector::ZeroVector, const FRotator& Rot = FRotator::ZeroRotator)
    {
        C->SetupAttachment(RootComponent); C->SetRelativeLocationAndRotation(At, Rot); C->RegisterComponent();
    };
    // The night: a faint cold light from the cloud, the street lit by its lamps and windows.
    Moon = NewObject<UDirectionalLightComponent>(this);
    Moon->SetMobility(EComponentMobility::Movable); Moon->SetAtmosphereSunLight(false); Moon->SetForwardShadingPriority(1);
    Moon->SetIntensity(.12f);   // (2026-12-10: .18, "a bit too bright")
    Moon->SetLightColor(FLinearColor(.55f, .66f, 1.f)); Moon->DynamicShadowDistanceMovableLight = 6000;
    Attach(Moon, FVector::ZeroVector, FRotator(-62.f, 35.f, 0.f));
    auto* SkyLight = NewObject<USkyLightComponent>(this);
    Sky = SkyLight;
    SkyLight->SetMobility(EComponentMobility::Movable); SkyLight->bRealTimeCapture = false; SkyLight->SourceType = ESkyLightSourceType::SLS_CapturedScene; SkyLight->SkyDistanceThreshold = 150000.f;
    SkyLight->SetIntensity(.7f); SkyLight->SetLightColor(FLinearColor(.75f, .82f, 1.f));
    SkyLight->SetLowerHemisphereColor(FLinearColor(.02f, .02f, .025f)); SkyLight->bLowerHemisphereIsBlack = true;
    Attach(SkyLight);
    FTimerHandle Capture; GetWorldTimerManager().SetTimer(Capture, [SkyLight]() { SkyLight->RecaptureSky(); UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SKY_CAPTURED")); }, .6f, false);
    Fog = NewObject<UExponentialHeightFogComponent>(this);
    Fog->SetFogDensity(.035f); Fog->SetFogHeightFalloff(.06f); Fog->SetFogMaxOpacity(.85f); Fog->SetStartDistance(600.f);
    Fog->SetFogInscatteringColor(FLinearColor(.035f, .04f, .055f));
    Fog->SetVolumetricFog(true); Fog->SetVolumetricFogScatteringDistribution(.6f); Fog->SetVolumetricFogExtinctionScale(.6f); Fog->SetVolumetricFogDistance(6000.f);
    Fog->SetVolumetricFogAlbedo(FColor(120, 124, 132));
    Attach(Fog, FVector(0, 0, -200));
    PostFx = NewObject<UPostProcessComponent>(this);
    UPostProcessComponent* Post = PostFx;
    Post->bUnbound = true; Post->Priority = 50.f;
    FPostProcessSettings& P = Post->Settings;
    P.bOverride_AutoExposureMethod = true; P.AutoExposureMethod = AEM_Histogram;
    P.bOverride_AutoExposureMinBrightness = true; P.AutoExposureMinBrightness = .45f;
    P.bOverride_AutoExposureMaxBrightness = true; P.AutoExposureMaxBrightness = 2.4f;
    P.bOverride_AutoExposureBias = true; P.AutoExposureBias = -.85f;
    P.bOverride_BloomIntensity = true; P.BloomIntensity = 1.4f;
    P.bOverride_BloomThreshold = true; P.BloomThreshold = .9f;
    P.bOverride_VignetteIntensity = true; P.VignetteIntensity = .45f;
    P.bOverride_ColorSaturation = true; P.ColorSaturation = FVector4(1, 1, 1, 1.08f);
    P.bOverride_ColorContrast = true; P.ColorContrast = FVector4(1, 1, 1, 1.1f);
    P.bOverride_ColorGainShadows = true; P.ColorGainShadows = FVector4(.88f, .95f, 1.15f, 1.f);
    P.bOverride_ColorGainHighlights = true; P.ColorGainHighlights = FVector4(1.08f, .98f, .88f, 1.f);
    Attach(Post);
}

void ACitySetting::AddColorLamp(const FVector& Local, const FLinearColor& Col, float Intensity, float Radius)
{
    auto* L = NewObject<UPointLightComponent>(this);
    L->SetupAttachment(RootComponent); L->SetRelativeLocation(Local);
    L->SetMobility(EComponentMobility::Movable);
    L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(Intensity);
    L->SetAttenuationRadius(Radius); L->SetLightColor(Col);
    L->SetSourceRadius(20.f); L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(1.2f);
    L->RegisterComponent();
    Lamps.Add(L);
}

void ACitySetting::AddLamp(const FVector& Local, float Intensity, float Radius, bool bShadow)
{
    auto* L = NewObject<UPointLightComponent>(this);
    L->SetupAttachment(RootComponent); L->SetRelativeLocation(Local);
    L->SetMobility(EComponentMobility::Movable);
    L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(Intensity);
    L->SetAttenuationRadius(Radius); L->SetLightColor(FLinearColor(1.f, .68f, .38f));
    L->SetSourceRadius(12.f); L->SetCastShadows(bShadow); L->SetVolumetricScatteringIntensity(.8f);
    L->RegisterComponent();
    Lamps.Add(L);
}

// A building on its lot (CITY.md "Night city layout"): the rectangle it stands on, the way its front looks (onto its street,
// alley or yard), its height and look. Inner lots (the blocks he climbs about) get fire escapes, roof ladders and a parapet
// he can mantle; the outer rows are taller, plain masses that close the city in.

namespace
{
    // The lot's frame: U along its front (left to right seen from the street), O out from its face toward the street, Z up.
    struct FLotFrame
    {
        FVector Face0 = FVector::ZeroVector;   // the front face's left end, on the ground
        FVector Along = FVector::ForwardVector, Out = FVector::RightVector;
        float W = 0.f, D = 0.f;
        FVector P(float U, float O, float Z) const { return Face0 + Along * U + Out * O + FVector(0, 0, Z); }
    };
    FLotFrame FrameOf(const FCityLot& L)
    {
        FLotFrame F;
        const FVector2D A = L.Min, B = L.Max;
        switch (L.Front)
        {
        case 0: F.Out = FVector(1, 0, 0); F.Along = FVector(0, 1, 0); F.Face0 = FVector(B.X, A.Y, 0); F.W = B.Y - A.Y; F.D = B.X - A.X; break;
        case 1: F.Out = FVector(-1, 0, 0); F.Along = FVector(0, -1, 0); F.Face0 = FVector(A.X, B.Y, 0); F.W = B.Y - A.Y; F.D = B.X - A.X; break;
        case 2: F.Out = FVector(0, 1, 0); F.Along = FVector(-1, 0, 0); F.Face0 = FVector(B.X, B.Y, 0); F.W = B.X - A.X; F.D = B.Y - A.Y; break;
        default: F.Out = FVector(0, -1, 0); F.Along = FVector(1, 0, 0); F.Face0 = FVector(A.X, A.Y, 0); F.W = B.X - A.X; F.D = B.Y - A.Y; break;
        }
        return F;
    }
    constexpr float Parapet = 30.f, ParapetT = 25.f;
    // A sloped walkable board from (U0 at Z0) to (U1 at Z1) across O0..O1 in a lot's frame: the visible treads and stringers
    // in S, a smooth ramp under them in Solid (he walks it; a stair's 4 cm step height would stop him on each tread).
    void Stair(FMapSurf& S, FMapSurf& Solid, const FLotFrame& F, float U0, float U1, float Z0, float Z1, float O0, float O1, const FColor& Col)
    {
        for (const float O : {O0, O1}) Bar(S, F.P(U0, O, Z0), F.P(U1, O, Z1), 6.f, Col);
        const int32 N = FMath::Max(4, FMath::RoundToInt(FMath::Abs(Z1 - Z0) / 30.f));
        for (int32 St = 1; St < N; ++St)
        {
            const float T = float(St) / N;
            Bar(S, F.P(FMath::Lerp(U0, U1, T), O0, FMath::Lerp(Z0, Z1, T)), F.P(FMath::Lerp(U0, U1, T), O1, FMath::Lerp(Z0, Z1, T)), 5.f, Col);
        }
        const FVector A0 = F.P(U0, O0, Z0), A1 = F.P(U0, O1, Z0), B0 = F.P(U1, O0, Z1), B1 = F.P(U1, O1, Z1);
        const FVector Up = FVector::CrossProduct(B0 - A0, A1 - A0).GetSafeNormal();
        const FVector N2 = Up.Z > 0 ? Up : -Up;
        Solid.Face(A0, A1, B1, B0, N2, Col); Solid.Face(A0, B0, B1, A1, -N2, Col);
    }
}

void ACitySetting::AddLadder(FMapSurf& S, const FVector& Foot, const FVector& Out, float Top, const FVector& Lip, bool bRegister, float RailOver)
{
    // Iron rails and rungs against what it climbs (its line 20 cm out from them), from the floor at Foot to RailOver (90 cm) over Top.
    const FVector Line = Foot - Out * 20.5f;
    const FVector Side = FVector::CrossProduct(FVector::UpVector, Out).GetSafeNormal();
    const float Z0 = static_cast<float>(Foot.Z), Z1 = Top + RailOver;
    for (const float Sd : {-22.f, 22.f}) Bar(S, FVector(Line.X, Line.Y, Z0) + Side * Sd, FVector(Line.X, Line.Y, Z1) + Side * Sd, 4.f, Iron);
    for (float Z = Z0 + 28.f; Z < Top + 10.f; Z += 28.f) Bar(S, FVector(Line.X, Line.Y, Z) - Side * 22.f, FVector(Line.X, Line.Y, Z) + Side * 22.f, 3.f, Iron);
    if (!bRegister) return;
    FChuckClimbable C;
    C.Foot = GetActorLocation() + Foot; C.TopZ = static_cast<float>(GetActorLocation().Z) + Top; C.Out = Out; C.HalfWidth = 22.f;
    C.Lip = GetActorLocation() + Lip;
    AddChuckClimbable(C);
    ++Ladders;
}

void ACitySetting::BuildLot(FMapSurf& S, FMapSurf& Solid, const FCityLot& L, FRandomStream& R)
{
    const FColor Bricks[] = {K(KBrick, .95f, .9f, .85f), K(KBrick, .8f, .72f, .7f), K(KBrick, .62f, .55f, .55f), K(KBrick, 1.f, .85f, .7f)};
    const FColor Stones[] = {K(KStone, .9f, .88f, .84f), K(KStone, .7f, .68f, .65f), K(KStone, .8f, .74f, .66f)};
    const FColor Renders[] = {K(KRender, .42f, .4f, .37f), K(KRender, .35f, .37f, .38f), K(KRender, .5f, .44f, .36f)};
    const FColor Frames[] = {K(KWindow, .08f, .09f, .1f), K(KWindow, .22f, .18f, .14f), K(KWindow, .5f, .48f, .42f), K(KWindow, .06f, .16f, .1f)};
    const FColor Doors[] = {K(KPaint, .05f, .14f, .08f), K(KPaint, .32f, .05f, .04f), K(KPaint, .04f, .05f, .07f), K(KPaint, .2f, .12f, .06f)};
    const FColor Shutter = K(KPaint, .3f, .31f, .32f), Awning[] = {K(KPaint, .35f, .05f, .06f), K(KPaint, .06f, .12f, .25f), K(KPaint, .1f, .2f, .12f)};
    // (2026-12-11) the day city's stone lots: roofs of dark concrete pavers (the render kind's grime read as rust by day)
    const FColor Roof = L.Style == 3 ? K(KSlab, .42f, .42f, .43f) : K(KRender, .2f, .2f, .21f);
    // (2026-12-10) 3: the day city's pale granite (References/City/day-*.png), warm to cool greys
    const FColor Granites[] = {K(KStone, 1.f, .97f, .92f), K(KStone, .9f, .89f, .87f), K(KStone, .96f, .92f, .86f), K(KStone, .8f, .8f, .8f)};
    const FColor Wall = L.Style == 0 ? Bricks[R.RandRange(0, 3)] : L.Style == 1 ? Stones[R.RandRange(0, 2)] : L.Style == 3 ? Granites[R.RandRange(0, 3)] : Renders[R.RandRange(0, 2)];
    const FColor Trim = L.Style == 0 ? CurbStone : Wall;
    const FLotFrame F = FrameOf(L);
    const float W = F.W, H = L.H, Um = W * .5f;
    ++Lots;
    // the mass, a hair inside its lot so neighbours never fight; its roof; the parapet round it
    Block(S, FVector(L.Min.X + 1.f, L.Min.Y + 1.f, 0.f), FVector(L.Max.X - 1.f, L.Max.Y - 1.f, H), Wall);
    Block(Solid, FVector(L.Min.X, L.Min.Y, 0.f), FVector(L.Max.X, L.Max.Y, H), Wall);
    Block(S, FVector(L.Min.X + 2.f, L.Min.Y + 2.f, H - 1.f), FVector(L.Max.X - 2.f, L.Max.Y - 2.f, H + .5f), Roof);
    {
        const FVector Lo(L.Min.X, L.Min.Y, H), Hi(L.Max.X, L.Max.Y, H + Parapet);
        const FVector Edges[4][2] = {
            {Lo, FVector(Hi.X, Lo.Y + ParapetT, Hi.Z)}, {FVector(Lo.X, Hi.Y - ParapetT, Lo.Z), Hi},
            {Lo, FVector(Lo.X + ParapetT, Hi.Y, Hi.Z)}, {FVector(Hi.X - ParapetT, Lo.Y, Lo.Z), Hi}};
        for (const auto& E : Edges) { Block(S, E[0], E[1], Trim); Block(Solid, E[0], E[1], Trim); }
    }
    // the foot: a plinth, and a shopfront, a shutter or a door with its lamp
    Block(S, F.P(0.f, -2.f, 0.f), F.P(W, 6.f, 60.f), CurbStone);
    FFacade Fa; Fa.Face0 = F.Face0; Fa.Along = F.Along; Fa.Out = F.Out; Fa.W = W; Fa.D = F.D; Fa.H = H; Fa.Rows = L.Rows; Fa.Floor = L.Floor;
    Fa.Base = L.Rows > 0 ? 480.f : H; Fa.Style = L.Style; Fa.bInner = L.bInner; Fa.bEscape = L.bFireEscape && L.Rows >= 2;
    Fa.E0 = FMath::Max(160.f, Um - 340.f) - 90.f; Fa.E1 = FMath::Min(W - 160.f, Um + 340.f) + 90.f;
    if (L.bShops)
    {
        const int32 Foot = R.RandRange(0, 9);
        if (Foot < 4 && W > 1100.f)
        {
            const float S0 = 140.f, S1 = W - 140.f;
            WindowGrid(S, F.P(S0, 2.f, 0.f), F.P(S1 - 160.f, 2.f, 0.f), 70.f, 330.f, F.Out, FMath::Max(2, FMath::RoundToInt((S1 - 160.f - S0) / 260.f)), 1, K(KWindow, .05f, .05f, .05f));
            // (2026-12-10: doors stand 9 cm proud: at 6 they shared the plinth's face and flickered against it at their foot)
            Block(S, F.P(S1 - 140.f, 0.f, 0.f), F.P(S1, 9.f, 300.f), Doors[R.RandRange(0, 3)]);
            // (none over the billboard building's bounce chain on N4: its stall, crates and wall awnings stand there)
            const bool bChainFace = F.Out.X > .5f && FMath::IsNearlyEqual(static_cast<float>(F.Face0.X), N4X - WalkOut, 2.f) && L.Min.Y < 3200.f && L.Max.Y > 1700.f;
            if (R.FRand() < .6f && !bChainFace)
            {
                const FColor Aw = Awning[R.RandRange(0, 2)];
                // (2026-12-10) split round the fire escape's drop ladder, which came down straight through it
                const bool bDrop = L.bFireEscape && L.Rows >= 2;
                const float Drop = FMath::Max(160.f, Um - 340.f) - 45.f;
                TArray<FVector2D, TInlineAllocator<2>> Spans;
                if (bDrop && Drop > S0 - 90.f && Drop < S1 + 90.f) { Spans.Add(FVector2D(S0 - 30.f, Drop - 45.f)); Spans.Add(FVector2D(Drop + 45.f, S1 + 30.f)); }
                else Spans.Add(FVector2D(S0 - 30.f, S1 + 30.f));
                for (const FVector2D& Sp : Spans)
                {
                    if (Sp.Y - Sp.X < 150.f) continue;
                    const FVector A0 = F.P(Sp.X, 4.f, 400.f), A1 = F.P(Sp.Y, 4.f, 400.f), B0 = F.P(Sp.X, 160.f, 330.f), B1 = F.P(Sp.Y, 160.f, 330.f);
                    // (the sheet itself springy: ACityAwnings; its front valance and the rail along the wall stay here)
                    if (Awnings) Awnings->Add(A0, A1, B0, B1, Aw, ACityAwnings::Shop);
                    Block(S, B0 - FVector(0, 0, 40.f), B1, Aw);
                    Bar(S, A0, A1, 3.f, Iron);
                    Fa.bAwning = true;
                }
            }
            AddLamp(F.P(Um, 120.f, 300.f), 90.f, 900.f, false);
            Fa.Foot = 0;
        }
        else if (Foot < 7)
        {
            Block(S, F.P(160.f, 0.f, 0.f), F.P(W - 160.f, 4.f, 320.f), Shutter);
            Block(S, F.P(140.f, 0.f, 320.f), F.P(W - 140.f, 14.f, 360.f), Iron);
            Fa.Foot = 1;
        }
        else
        {
            Block(S, F.P(Um - 70.f, 0.f, 0.f), F.P(Um + 70.f, 9.f, 260.f), Doors[R.RandRange(0, 3)]);
            Block(S, F.P(Um - 90.f, 0.f, 260.f), F.P(Um + 90.f, 10.f, 285.f), CurbStone);
            Can(S, F.P(Um, 40.f, 300.f), 14.f, 32.f, 8, LampGlass);
            Bar(S, F.P(Um, 0.f, 340.f), F.P(Um, 40.f, 334.f), 4.f, Iron);
            AddLamp(F.P(Um, 55.f, 310.f), 140.f, 1000.f, false);
            Fa.Foot = 2;
        }
    }
    else
        Block(S, F.P(Um - 60.f, 0.f, 0.f), F.P(Um + 60.f, 9.f, 240.f), Doors[R.RandRange(0, 3)]);
    Facades.Add(Fa);
    // the band over the foot, windows above it on the front and both sides, sills, the cornice
    const float Base = L.Rows > 0 ? 480.f : H;
    if (L.Rows > 0)
    {
        Block(S, F.P(0.f, 0.f, 400.f), F.P(W, 22.f, 440.f), Trim);
        const float Floor = L.Floor;
        const float Pitch = R.FRandRange(230.f, 300.f);
        const int32 Cols = FMath::Max(1, FMath::FloorToInt((W - 200.f) / Pitch));
        const float Span = Cols * Pitch, U0 = Um - Span * .5f;
        const FColor Fr = Frames[R.RandRange(0, 3)];
        WindowGrid(S, F.P(U0, 3.f, 0.f), F.P(U0 + Span, 3.f, 0.f), Base, Base + L.Rows * Floor, F.Out, Cols, L.Rows, Fr);
        for (int32 Ro = 0; Ro < L.Rows; ++Ro)
            Block(S, F.P(U0, 0.f, Base + Ro * Floor + Floor * .12f), F.P(U0 + Span, 12.f, Base + Ro * Floor + Floor * .12f + 8.f), Trim);
        // the sides and the back: plain windows (a neighbour's wall hides those it stands against)
        const FVector Side = F.Along;
        const int32 SideCols = FMath::Max(1, FMath::FloorToInt((F.D - 300.f) / 280.f));
        const float SideSpan = SideCols * 280.f, V0 = F.D * .5f - SideSpan * .5f;
        // left side (U=0, facing -Along), right side (U=W, facing +Along); depth runs -Out from the face
        WindowGrid(S, F.P(-3.f, -V0, 0.f), F.P(-3.f, -V0 - SideSpan, 0.f), Base, Base + L.Rows * Floor, -Side, SideCols, L.Rows, Fr);
        WindowGrid(S, F.P(W + 3.f, -V0 - SideSpan, 0.f), F.P(W + 3.f, -V0, 0.f), Base, Base + L.Rows * Floor, Side, SideCols, L.Rows, Fr);
        WindowGrid(S, F.P(U0 + Span, -F.D - 3.f, 0.f), F.P(U0, -F.D - 3.f, 0.f), Base, Base + L.Rows * Floor, -F.Out, Cols, L.Rows, Fr);
    }
    // the cornice, with a gap where a roof ladder comes up the front
    const bool bRoofLadder = L.bFireEscape && L.Rows >= 2;
    const float E0 = FMath::Max(160.f, Um - 340.f), E1 = FMath::Min(W - 160.f, Um + 340.f);   // the fire escape's stair ends
    // the drop ladder (the left end); the roof ladder at the end the top stair comes up at (2026-12-10: it was always the right
    // end, so when the top stair came up at the left the only way to it was a strip beside the stair's hole, and walking along
    // the wall dropped him through it: "no access from the top escape to the roof ladder")
    const int32 TopStair = L.Rows - 2;   // (the stair up to the top landing, from landing Rows-2; none when there is one landing)
    const float LadderU = (TopStair >= 1 && TopStair % 2 == 0) ? E0 - 45.f : E1 + 45.f, Ug = E0 - 45.f;
    for (const auto& Piece : {FVector2D(-10.f, bRoofLadder ? LadderU - 50.f : W + 10.f), FVector2D(bRoofLadder ? LadderU + 50.f : W + 10.f, W + 10.f)})
    {
        if (Piece.Y - Piece.X < 1.f) continue;
        Block(S, F.P(Piece.X, 0.f, H - 60.f), F.P(Piece.Y, L.bInner ? 30.f : 60.f, H), Trim);
        Block(S, F.P(Piece.X + 6.f, 0.f, H - 110.f), F.P(Piece.Y - 6.f, L.bInner ? 18.f : 36.f, H - 60.f), Trim);
    }
    // A fire escape (CITY.md): a landing every floor, out 130 cm, longer than its stairs; stairs switch back between two
    // bands (outer, then inner) so no stair runs under the next; a hole in each landing over the stair that reaches it; a
    // rail round its outer edges with a gap over the drop ladder; the drop ladder to the ground from the first landing; a
    // ladder from the top landing up the wall to the roof.
    if (bRoofLadder)
    {
        constexpr float Dep = 130.f, Band = 58.f;
        const float S0 = E0 + 90.f, S1 = E1 - 90.f;   // the stairs' span
        const int32 NL = L.Rows - 1;                    // landings at floors 1..NL
        auto Zl = [&](int32 K) { return Base + K * L.Floor - 20.f; };
        auto BandOf = [&](int32 K) { return (K % 2) ? FVector2D(Dep - Band - 4.f, Dep - 4.f) : FVector2D(4.f, 4.f + Band); };
        for (int32 K = 1; K <= NL; ++K)
        {
            const float Z = Zl(K);
            // the landing, less the hole over the stair from the one below (K-1 >= 1)
            auto Landing = [&](float Ua, float Ub, float Oa, float Ob)
            {
                if (Ub - Ua < 1.f || Ob - Oa < 1.f) return;
                Block(S, F.P(Ua, Oa, Z - 6.f), F.P(Ub, Ob, Z), Iron); Block(Solid, F.P(Ua, Oa, Z - 6.f), F.P(Ub, Ob, Z), Iron);
            };
            if (K >= 2)
            {
                const FVector2D Hb = BandOf(K - 1);
                Landing(E0 - 90.f, S0, 0.f, Dep); Landing(S1, E1 + 90.f, 0.f, Dep);
                Landing(S0, S1, 0.f, Hb.X); Landing(S0, S1, Hb.Y, Dep);
            }
            else Landing(E0 - 90.f, E1 + 90.f, 0.f, Dep);
            // rails: the outer edge (a gap over the drop ladder on the first) and the two ends
            auto Rail = [&](const FVector& A, const FVector& B)
            {
                Bar(S, A + FVector(0, 0, 95.f), B + FVector(0, 0, 95.f), 4.f, Iron); Bar(S, A + FVector(0, 0, 48.f), B + FVector(0, 0, 48.f), 3.f, Iron);
                Block(Solid, FVector(FMath::Min(A.X, B.X) - 2.f, FMath::Min(A.Y, B.Y) - 2.f, A.Z), FVector(FMath::Max(A.X, B.X) + 2.f, FMath::Max(A.Y, B.Y) + 2.f, A.Z + 97.f), Iron);
            };
            if (K == 1) { Rail(F.P(E0 - 90.f, Dep, Z), F.P(Ug - 32.f, Dep, Z)); Rail(F.P(Ug + 32.f, Dep, Z), F.P(E1 + 90.f, Dep, Z)); }
            else Rail(F.P(E0 - 90.f, Dep, Z), F.P(E1 + 90.f, Dep, Z));
            Rail(F.P(E0 - 90.f, 0.f, Z), F.P(E0 - 90.f, Dep, Z)); Rail(F.P(E1 + 90.f, 0.f, Z), F.P(E1 + 90.f, Dep, Z));
            for (const float U : {E0 - 90.f, E1 + 90.f}) Bar(S, F.P(U, Dep, Z), F.P(U, Dep, Z + 95.f), 4.f, Iron);
            // the stair up to the next landing, in this landing's band
            if (K < NL)
            {
                const FVector2D B = BandOf(K);
                const bool bRight = (K % 2) == 1;
                Stair(S, Solid, F, bRight ? S0 : S1, bRight ? S1 : S0, Z, Zl(K + 1), B.X, B.Y, Iron);
            }
            // brackets under it
            for (const float U : {E0 - 60.f, E1 + 60.f}) Bar(S, F.P(U, 0.f, Z - 70.f), F.P(U, Dep - 10.f, Z - 6.f), 5.f, Iron);
        }
        // the drop ladder: down from the first landing's outer edge to the ground
        AddLadder(S, F.P(Ug, Dep + 24.5f, CurbH), F.Out, Zl(1), F.P(Ug, Dep, Zl(1)));
        // (2026-12-10) its way up for the trial: to the drop ladder, each stair from below its foot to past its head, the roof
        // ladder
        {
            TArray<FEscapeStep>& Way = EscapeRoutes.AddDefaulted_GetRef();
            Way.Add({F.P(Ug, Dep + 100.f, CurbH)});
            Way.Add({F.P(Ug, Dep + 24.5f, CurbH), F.Out, Zl(1)});
            for (int32 K = 1; K < NL; ++K)
            {
                const FVector2D B = BandOf(K); const float Oc = (B.X + B.Y) * .5f;
                const bool bRight = (K % 2) == 1;
                const float From = bRight ? S0 : S1, To = bRight ? S1 : S0, Dir = bRight ? 1.f : -1.f;
                Way.Add({F.P(From - Dir * 45.f, Oc, Zl(K))});
                Way.Add({F.P(To + Dir * 40.f, Oc, Zl(K + 1))});
            }
            Way.Add({F.P(LadderU, 60.f, Zl(NL))});
            Way.Add({F.P(LadderU, 20.5f, Zl(NL)), F.Out, H + Parapet});
        }
        // the roof ladder: up the wall from the top landing to the parapet
        AddLadder(S, F.P(LadderU, 20.5f, Zl(NL)), F.Out, H + Parapet, F.P(LadderU, 0.f, H + Parapet));
        // (2026-12-09, CITY.md "optional pockets hold single cigarettes") one on about every third top landing, at its far end
        // (picked by the lot's place, not the build's random stream, so the city's layout is unchanged)
        if ((static_cast<int32>(L.Min.X / 10.f) * 7 + static_cast<int32>(L.Min.Y / 10.f) * 13) % 3 == 0) CigPockets.Add(F.P(E0 - 40.f, Dep * .5f, Zl(NL)));
    }
    else if (L.bLadder)
        AddLadder(S, F.P(W - 90.f, 20.5f, CurbH), F.Out, H + Parapet, F.P(W - 90.f, 0.f, H + Parapet));
    // on the roof: a stair hatch box, vents, an AC unit or two (solid: he climbs them); a water tower on some big ones
    if (!L.bBareRoof)
    {
        const FVector Rc = F.P(Um + R.FRandRange(-W * .2f, W * .2f), -F.D * R.FRandRange(.35f, .65f), H);
        if (W > 700.f && F.D > 700.f)
        {
            Block(S, Rc + FVector(-120.f, -90.f, 0.f), Rc + FVector(120.f, 90.f, 230.f), Wall); Block(Solid, Rc + FVector(-120.f, -90.f, 0.f), Rc + FVector(120.f, 90.f, 230.f), Wall);
            for (int32 I = 0; I < 2; ++I)
            {
                const FVector Ac = F.P(R.FRandRange(150.f, W - 150.f), -R.FRandRange(150.f, F.D - 150.f), H);
                if (FVector::Dist2D(Ac, Rc) < 260.f) continue;
                Block(S, Ac + FVector(-60.f, -45.f, 0.f), Ac + FVector(60.f, 45.f, 75.f), Steel); Block(Solid, Ac + FVector(-60.f, -45.f, 0.f), Ac + FVector(60.f, 45.f, 75.f), Steel);
                Can(S, Ac + FVector(0, 0, 75.f), 30.f, 4.f, 10, Iron);
            }
        }
        if (L.bInner && W > 1200.f && F.D > 1200.f && R.FRand() < .3f)
        {
            const FVector Tw = F.P(Um + (R.FRand() < .5f ? -1.f : 1.f) * W * .25f, -F.D * .7f, H);
            for (const FVector2D Lg : {FVector2D(-130, -130), FVector2D(130, -130), FVector2D(130, 130), FVector2D(-130, 130)})
                Bar(S, Tw + FVector(Lg.X, Lg.Y, 0), Tw + FVector(Lg.X * .8f, Lg.Y * .8f, 380.f), 10.f, Iron);
            Can(S, Tw + FVector(0, 0, 380.f), 190.f, 420.f, 16, K(KCard, .3f, .2f, .14f));
            const FVector2D Cone[] = {{0.f, 560.f}, {205.f, 420.f}, {205.f, 410.f}};
            S.Lathe(Tw + FVector(0, 0, 400.f), Cone, 16, Iron);
            Block(Solid, Tw + FVector(-190.f, -190.f, 380.f), Tw + FVector(190.f, 190.f, 800.f), Iron);
        }
    }
}

namespace { TArray<FCityLot> GBuiltLots; }   // (the summits stand on some of them)

void ACitySetting::BuildBuildings(FMapSurf& S, FMapSurf& Solid)
{
    GBuiltLots.Reset();
    // The blocks (CITY.md "Night city layout"): strips of lots along each frontage. Inner strips are the blocks he climbs
    // about (lower, fire escapes, roof ladders); outer strips close the city in (taller, plain).
    FRandomStream R(1208);
    struct FStrip { float X0, Y0, X1, Y1; int32 Front; int32 RowsMin, RowsMax; bool bInner; float WMin, WMax; bool bShops; bool bLadder; };
    const float Sw = WalkOut;   // a street's sidewalk edge from its centre line
    const FStrip Strips[] = {
        // N3, the block between N1 and N2 (west of N4): its rows on N1 and N2, the alleys between, the annexes and sheds
        {MinX, Sw, -4200.f, 3800.f, 3, 2, 5, true, 900.f, 2100.f, true, false},
        {-3800.f, Sw, 2800.f, 3800.f, 3, 2, 5, true, 900.f, 2100.f, true, false},
        {3200.f, Sw, 6000.f, 3800.f, 3, 2, 5, true, 900.f, 2100.f, true, false},
        {MinX, 5800.f, -4200.f, N2Y - Sw, 2, 2, 5, true, 900.f, 2100.f, true, false},
        {-3800.f, 5800.f, 2800.f, N2Y - Sw, 2, 2, 5, true, 900.f, 2100.f, true, false},
        {3200.f, 5800.f, 6000.f, N2Y - Sw, 2, 2, 5, true, 900.f, 2100.f, true, false},
        {6000.f, Sw, N4X - Sw, N2Y - Sw, 0, 3, 6, true, 1000.f, 2000.f, true, false},
        {MinX, 3800.f, -4200.f, 5800.f, 0, 1, 2, true, 1200.f, 2000.f, false, true},
        {3200.f, 3800.f, 6000.f, 5800.f, 1, 1, 2, true, 1200.f, 2000.f, false, true},
        {-3800.f, 3800.f, -800.f, 5800.f, 0, 0, 0, true, 1000.f, 1500.f, false, true},
        {1400.f, 3800.f, 2800.f, 5800.f, 1, 0, 0, true, 1000.f, 1400.f, false, true},
        // the east block (between N1 and N2, N4 to the highway), round its car lot
        {N4X + Sw, Sw, HwyX0, 3600.f, 3, 2, 4, true, 1000.f, 2200.f, true, false},
        {N4X + Sw, 5900.f, HwyX0, N2Y - Sw, 2, 2, 4, true, 1000.f, 2200.f, true, false},
        {N4X + Sw, 3600.f, 13500.f, 5900.f, 1, 1, 3, true, 1100.f, 2300.f, true, false},
        // the outer rows: south of N1, north of N2 (both sides of N4), west of everything; east of the highway round the yard
        {MinX, OuterS, N4X - Sw, -Sw, 2, 6, 14, false, 1100.f, 2600.f, true, false},
        {N4X + Sw, OuterS, HwyX0, -Sw, 2, 6, 12, false, 1100.f, 2600.f, true, false},
        {MinX, N2Y + Sw, N4X - Sw, OuterN, 3, 6, 14, false, 1100.f, 2600.f, true, false},
        {N4X + Sw, N2Y + Sw, HwyX0, OuterN, 3, 6, 12, false, 1100.f, 2600.f, true, false},
        {YardX0, OuterS, YardX1, YardY0, 1, 2, 4, false, 1500.f, 3000.f, false, false},
        {YardX0, YardY1, YardX1, OuterN, 1, 2, 4, false, 1500.f, 3000.f, false, false},
        {YardX1, OuterS, EastX, OuterN, 1, 3, 6, false, 1500.f, 3000.f, false, false},
    };
    for (const FStrip& St : Strips)
    {
        FCityLot Proto; Proto.Front = St.Front; Proto.bInner = St.bInner; Proto.bShops = St.bShops; Proto.bLadder = St.bLadder;
        const bool bAlongX = St.Front >= 2;
        const float From = bAlongX ? St.X0 : St.Y0, To = bAlongX ? St.X1 : St.Y1;
        float A = From;
        // (2026-12-08) The Art Deco tower's corner lot (BuildSummits), the alley behind it and the building behind that.
        const bool bDecoRow = St.X0 == DecoX0 && St.Y0 == DecoY0;
        if (bDecoRow)
        {
            A = DecoX0 + DecoSize;
            FCityLot Back = Proto; Back.Front = 3; Back.bShops = false;
            Back.Min = FVector2D(DecoX0, DecoY0 + DecoSize + DecoAlley); Back.Max = FVector2D(DecoX0 + DecoSize, St.Y1);
            Back.Style = 1; Back.Rows = 8; Back.Floor = 350.f; Back.H = 480.f + Back.Rows * Back.Floor + 110.f; Back.bFireEscape = false;
            BuildLot(S, Solid, Back, R); GBuiltLots.Add(Back);
        }
        while (To - A > 1.f)
        {
            float Wd = R.FRandRange(St.WMin, St.WMax);
            if (To - (A + Wd) < St.WMin) Wd = To - A;   // the last takes what is left
            FCityLot L = Proto;
            L.Min = bAlongX ? FVector2D(A, St.Y0) : FVector2D(St.X0, A);
            L.Max = bAlongX ? FVector2D(A + Wd, St.Y1) : FVector2D(St.X1, A + Wd);
            L.Style = R.RandRange(0, 9) < 5 ? 0 : R.RandRange(0, 9) < 6 ? 1 : 2;
            L.Rows = R.RandRange(St.RowsMin, St.RowsMax);
            L.Floor = R.FRandRange(330.f, 380.f);
            L.H = L.Rows > 0 ? 480.f + L.Rows * L.Floor + 110.f : R.FRandRange(380.f, 460.f);
            L.bFireEscape = St.bInner && L.Rows >= 2 && Wd > 1000.f && (L.Style == 0 || R.FRand() < .5f);
            BuildLot(S, Solid, L, R); GBuiltLots.Add(L);
            A += Wd;
        }
    }
    // The building across N1's west end, and a row of others along the city's west side. (2026-12-09: it was one 52 m wall
    // the whole way across, which hid the metropolis from every roof; now only N1's end stands that tall, the rest 22-34 m,
    // so the summits see over them to the river and downtown.)
    const FColor Across = K(KBrick, .8f, .72f, .7f);
    {
        FRandomStream WR(41);
        float Y0 = OuterS;
        while (Y0 < OuterN - 1.f)
        {
            const bool bN1 = Y0 < WalkOut && Y0 + 1.f >= -WalkOut - 1300.f;
            float Y1 = bN1 ? WalkOut + 1300.f : FMath::Min(OuterN, Y0 + WR.FRandRange(1600.f, 2600.f));
            if (!bN1 && Y0 < -WalkOut - 1300.f) Y1 = FMath::Min(Y1, -WalkOut - 1300.f);   // (N1's end is one building)
            const float H = bN1 ? 5200.f : WR.FRandRange(2200.f, 3400.f);
            const FColor Col = bN1 ? Across : K(WR.FRand() < .5f ? KBrick : KRender, WR.FRandRange(.5f, .85f), WR.FRandRange(.45f, .72f), WR.FRandRange(.4f, .7f));
            Block(S, FVector(MinX - 3000.f, Y0, 0.f), FVector(MinX, Y1, H), Col);
            Block(Solid, FVector(MinX - 3000.f, Y0, 0.f), FVector(MinX, Y1, H), Col);
            const int32 Rows = FMath::FloorToInt((H - 600.f) / 360.f), Cols = FMath::Max(2, FMath::FloorToInt((Y1 - Y0 - 200.f) / 300.f));
            WindowGrid(S, FVector(MinX + 3.f, Y0 + 100.f, 0), FVector(MinX + 3.f, Y1 - 100.f, 0), 480.f, 480.f + Rows * 360.f, FVector(1, 0, 0), Cols, Rows, K(KWindow, WR.FRandRange(.05f, .9f), .09f, WR.FRandRange(.05f, .9f)));
            Y0 = Y1;
        }
    }
    // Planks over the alleys, roof to roof where the roofs are near enough in height (CITY.md: rooftop runs).
    // (Found from the solid roofs along each alley's two sides.)
}

// The summits (2026-12-08; CITY.md "Summits"): high points reached by climbing, each a view over the city.
//  1. The water tower on N3's highest fire-escape roof: the fire escape, the roof, a ladder to the tank's catwalk, the tank.
//  2. The billboard gantry on the N1/N4 corner's roof: a ladder to its catwalk, then up its face to the walk along its top.
//  3. The viaduct's signal mast over N5: a service tower on the highway's east walk, its bridge over the lanes onto the deck,
//     then the mast's rungs to its lamp platform.
//  4. The Art Deco tower's lit crown on the N2/N4 corner (the hardest): a service ladder at its back, then each setback by a
//     chimney (wall jumps between the setback's face and a thin fin a metre out), then the crown's ladder.
void ACitySetting::BuildSummits(FMapSurf& S, FMapSurf& Solid)
{
    auto Both = [&](const FVector& A, const FVector& B, const FColor& Col) { Block(S, A, B, Col); Block(Solid, A, B, Col); };
    auto Rail = [&](const FVector& A, const FVector& B)   // 100 cm, solid
    {
        Bar(S, A + FVector(0, 0, 100.f), B + FVector(0, 0, 100.f), 4.f, Iron); Bar(S, A + FVector(0, 0, 50.f), B + FVector(0, 0, 50.f), 3.f, Iron);
        Block(Solid, FVector(FMath::Min(A.X, B.X) - 2.f, FMath::Min(A.Y, B.Y) - 2.f, A.Z), FVector(FMath::Max(A.X, B.X) + 2.f, FMath::Max(A.Y, B.Y) + 2.f, A.Z + 102.f), Iron);
    };
    auto Summit = [&](const TCHAR* Key, const FVector& Foot, const FVector& Out, float Top, const FVector& Lip, const FVector& Stand)
    {
        AddLadder(S, Foot, Out, Top, Lip);
        FCitySummit Sm; Sm.Key = Key; Sm.Foot = Foot; Sm.Out = Out; Sm.Top = Top; Sm.Stand = Stand; Summits.Add(Sm);
    };
    Summits.Reset();

    // 1. The water tower: the highest N3 roof with a fire escape (its roof ladder), at the back of the roof.
    {
        const FCityLot* Best = nullptr;
        for (const FCityLot& L : GBuiltLots)
            if (L.bFireEscape && L.Max.X <= N4X - WalkOut && L.Min.Y >= WalkOut - 1.f && L.Max.Y <= N2Y - WalkOut + 1.f && (!Best || L.H > Best->H)) Best = &L;
        if (Best)
        {
            const FLotFrame F = FrameOf(*Best);
            const float H = Best->H;
            const FVector Tw = F.P(F.W * .5f, -F.D + 420.f, H);   // the tower's axis on the roof, near the back wall
            constexpr float LegTop = 450.f, Tank = 200.f, TankTop = 900.f, Walk = 70.f;
            const FColor Wood = K(KCard, .3f, .2f, .14f);
            for (const FVector2D Lg : {FVector2D(-150, -150), FVector2D(150, -150), FVector2D(150, 150), FVector2D(-150, 150)})
            {
                Bar(S, Tw + FVector(Lg.X, Lg.Y, 0), Tw + FVector(Lg.X * .8f, Lg.Y * .8f, LegTop), 10.f, Iron);
                Block(Solid, Tw + FVector(Lg.X - 10.f, Lg.Y - 10.f, 0), Tw + FVector(Lg.X + 10.f, Lg.Y + 10.f, LegTop), Iron);
            }
            for (const float Z : {150.f, 300.f})   // cross bracing
            {
                Bar(S, Tw + FVector(-140, -140, Z), Tw + FVector(140, -140, Z + 120.f), 4.f, Iron); Bar(S, Tw + FVector(140, 140, Z), Tw + FVector(-140, 140, Z + 120.f), 4.f, Iron);
                Bar(S, Tw + FVector(-140, 140, Z), Tw + FVector(-140, -140, Z + 120.f), 4.f, Iron); Bar(S, Tw + FVector(140, -140, Z), Tw + FVector(140, 140, Z + 120.f), 4.f, Iron);
            }
            // the catwalk round the tank's foot (square, so its edges are straight for the ladder), its rail, the tank
            const float C0 = Tank + Walk;
            Both(Tw + FVector(-C0, -C0, LegTop - 8.f), Tw + FVector(C0, C0, LegTop), Iron);
            Rail(Tw + FVector(-C0, C0, LegTop), Tw + FVector(C0, C0, LegTop)); Rail(Tw + FVector(C0, -C0, LegTop), Tw + FVector(C0, C0, LegTop));
            Rail(Tw + FVector(-C0, -C0, LegTop), Tw + FVector(-C0, C0, LegTop));
            Rail(Tw + FVector(-C0, -C0, LegTop), Tw + FVector(-60.f, -C0, LegTop)); Rail(Tw + FVector(60.f, -C0, LegTop), Tw + FVector(C0, -C0, LegTop));   // (the gap over the ladder)
            Can(S, Tw + FVector(0, 0, LegTop), Tank, TankTop - LegTop, 20, Wood);
            for (const float Z : {LegTop + 90.f, LegTop + 230.f, LegTop + 370.f}) Can(S, Tw + FVector(0, 0, Z), Tank + 3.f, 8.f, 20, Iron);   // hoops
            Block(Solid, Tw + FVector(-Tank, -Tank, LegTop), Tw + FVector(Tank, Tank, TankTop), Wood);
            Can(S, Tw + FVector(0, 0, TankTop), Tank + 6.f, 6.f, 20, Iron);
            Bar(S, Tw + FVector(0, 0, TankTop), Tw + FVector(0, 0, TankTop + 120.f), 5.f, Iron);   // the finial
            // up to the catwalk (from the roof, on its -Y edge), then up the tank's -Y side to its flat top
            AddLadder(S, Tw + FVector(0, -C0 - 20.5f, 0.f), FVector(0, -1, 0), H + LegTop, Tw + FVector(0, -C0, LegTop));
            Summit(TEXT("WaterTower"), Tw + FVector(0, -Tank - 20.5f, LegTop), FVector(0, -1, 0), H + TankTop, Tw + FVector(0, -Tank, TankTop), Tw + FVector(0, 0, TankTop));
            AddLamp(Tw + FVector(0, -C0 - 60.f, LegTop + 60.f), 120.f, 900.f, false);
        }
    }

    // 2. The billboard gantry: on the roof of the lot on the N1/N4 corner (north side of N1, west of N4), facing the crossing.
    {
        const FCityLot* Corner = nullptr;
        for (const FCityLot& L : GBuiltLots)
            if (L.Min.X < N4X - WalkOut - 1.f && L.Max.X >= N4X - WalkOut - 1.f && FMath::Abs(L.Min.Y - WalkOut) < 2.f) Corner = &L;
        if (Corner)
        {
            const float H = Corner->H;
            // its own wall ladder up from N1's sidewalk (whatever else climbs it)
            const float Lx = Corner->Max.X - 110.f;   // (on the brick pier by the corner, clear of the door and its lantern)
            // (2026-12-10: it stood flush with the wall, and the front's window panel, 3 cm proud, and its sills hid it from the
            // first floor up, the user: "vanishes behind dressing on the wall": now 14 cm off the wall on brackets)
            constexpr float Stand = 14.f;
            AddLadder(S, FVector(Lx, Corner->Min.Y - 20.5f - Stand, CurbH), FVector(0, -1, 0), H + Parapet, FVector(Lx, Corner->Min.Y, H + Parapet));
            for (float Z = 150.f; Z < H + Parapet; Z += 300.f)
                for (const float Sd : {-22.f, 22.f})
                    Bar(S, FVector(Lx + Sd, Corner->Min.Y + 1.f, Z), FVector(Lx + Sd, Corner->Min.Y - Stand, Z), 2.5f, Iron);
            // (2026-12-09) The awning bounce chain up its N4 face (CITY.md: "an awning bounce chain"): a market stall on the
            // sidewalk, reached up a pile of produce crates, then awnings on the wall zigzagging up, each a bounce higher,
            // the last throwing him above the roof's parapet. Jump held on each bounce: without it the next is out of reach.
            if (Awnings)
            {
                const float Fx = Corner->Max.X;                       // the face (N4's west sidewalk east of it)
                constexpr float Sy0 = 2000.f, Sy1 = 2320.f;           // the stall, along the face
                constexpr float CrateStep = 36.f, CrateDeep = 45.f;   // (each step within his mantle)
                const FColor Canvas = K(KPaint, .55f, .42f, .12f), Crate = K(KCard, .5f, .36f, .2f), Produce[] = {K(KPaint, .45f, .06f, .04f), K(KPaint, .5f, .32f, .04f), K(KPaint, .12f, .25f, .06f)};
                // the stall: four posts, a table of produce under a canvas canopy sloping to the curb
                for (const float X : {Fx + 40.f, Fx + 230.f}) for (const float Y : {Sy0 + 10.f, Sy1 - 10.f})
                    Bar(S, FVector(X, Y, CurbH), FVector(X, Y, X < Fx + 100.f ? 150.f : 125.f), 3.f, Iron);
                Both(FVector(Fx + 50.f, Sy0 + 20.f, CurbH), FVector(Fx + 220.f, Sy1 - 20.f, 60.f), Crate);
                for (int32 i = 0; i < 6; ++i)
                {
                    const float Y = Sy0 + 40.f + i * 42.f;
                    Block(S, FVector(Fx + 60.f, Y, 60.f), FVector(Fx + 130.f, Y + 36.f, 72.f), Produce[i % 3]);
                    Block(S, FVector(Fx + 140.f, Y, 60.f), FVector(Fx + 210.f, Y + 36.f, 70.f), Produce[(i + 1) % 3]);
                }
                Awnings->Add(FVector(Fx + 40.f, Sy0, 150.f), FVector(Fx + 40.f, Sy1, 150.f), FVector(Fx + 240.f, Sy0, 125.f), FVector(Fx + 240.f, Sy1, 125.f), Canvas, ACityAwnings::Stall, 0);
                Block(S, FVector(Fx + 240.f, Sy0, 105.f), FVector(Fx + 241.f, Sy1, 125.f), Canvas);
                // the crates, a pile stepping up from the south to the canopy's edge (its top above the canopy)
                for (int32 i = 0; i < 5; ++i)
                {
                    const float Y1 = Sy0 - 8.f - (4 - i) * CrateDeep, Top = CurbH + CrateStep * (i + 1);
                    Both(FVector(Fx + 70.f, Y1 - CrateDeep, CurbH), FVector(Fx + 200.f, Y1, Top), Crate);
                    Bar(S, FVector(Fx + 70.f, Y1 - CrateDeep * .5f, Top - 10.f), FVector(Fx + 200.f, Y1 - CrateDeep * .5f, Top - 10.f), 1.5f, Iron);
                }
                // the wall awnings, alternately north of the stall and over it
                const FColor Wall[] = {K(KPaint, .35f, .05f, .06f), K(KPaint, .06f, .12f, .25f)};
                int32 Step = 1;
                for (float Z = 470.f; Z < H - 300.f; Z += 400.f, ++Step)
                {
                    const float Y0 = (Step % 2) ? Sy1 + 130.f : Sy0, Y1 = Y0 + 300.f;
                    const FVector A0(Fx, Y0, Z), A1(Fx, Y1, Z), B0(Fx + 170.f, Y0, Z - 70.f), B1(Fx + 170.f, Y1, Z - 70.f);
                    Awnings->Add(A0, A1, B0, B1, Wall[Step % 2], ACityAwnings::Chain, Step);
                    Block(S, B0 - FVector(0, 0, 35.f), B1, Wall[Step % 2]);
                    Bar(S, A0, A1, 3.f, Iron);
                    for (const FVector& E : {B0, B1}) Bar(S, E, FVector(Fx, E.Y, Z - 130.f), 2.f, Iron);   // (the arms holding it out)
                }
                CigPockets.Add(FVector(Fx - 220.f, Sy1 + 280.f, H));   // (the chain's reward, on the roof it reaches)
            }
            const FVector Nb = FVector(1, -1, 0).GetSafeNormal(), Tb = FVector(1, 1, 0).GetSafeNormal();
            const FVector B = FVector(Corner->Max.X - 650.f, Corner->Min.Y + 650.f, H);   // the board's foot, mid-width
            constexpr float Half = 650.f, Walk = 70.f, CatZ = 330.f, Z0 = 380.f, Z1 = 880.f, Board = 30.f;
            const FColor Frame = Steel;
            // two posts behind it, the catwalk in front, the board, the walk along its top
            for (const float U : {-Half + 120.f, Half - 120.f})
            {
                const FVector P = B + Tb * U - Nb * (Board + 20.f);
                Bar(S, P, P + FVector(0, 0, Z1), 18.f, Frame);
                Block(Solid, P - FVector(16, 16, 0), P + FVector(16, 16, Z1), Frame);
                Bar(S, P + FVector(0, 0, CatZ - 10.f), P + Nb * (Board + 20.f + Walk) + FVector(0, 0, CatZ - 10.f), 6.f, Frame);   // the catwalk's brackets
            }
            // (the oriented pieces as faces: a box helper along Tb/Nb)
            auto OBox = [&](float U0, float U1, float N0, float N1, float Za, float Zb, const FColor& Col, bool bSolid, bool bShow = true)
            {
                const FVector C[8] = {
                    B + Tb * U0 + Nb * N0 + FVector(0, 0, Za), B + Tb * U1 + Nb * N0 + FVector(0, 0, Za), B + Tb * U1 + Nb * N1 + FVector(0, 0, Za), B + Tb * U0 + Nb * N1 + FVector(0, 0, Za),
                    B + Tb * U0 + Nb * N0 + FVector(0, 0, Zb), B + Tb * U1 + Nb * N0 + FVector(0, 0, Zb), B + Tb * U1 + Nb * N1 + FVector(0, 0, Zb), B + Tb * U0 + Nb * N1 + FVector(0, 0, Zb)};
                for (FMapSurf* M : {&S, &Solid})
                {
                    if ((M == &Solid && !bSolid) || (M == &S && !bShow)) continue;
                    M->Face(C[4], C[5], C[6], C[7], FVector::UpVector, Col); M->Face(C[3], C[2], C[1], C[0], -FVector::UpVector, Col);
                    M->Face(C[0], C[1], C[5], C[4], -Nb, Col); M->Face(C[2], C[3], C[7], C[6], Nb, Col);
                    M->Face(C[1], C[2], C[6], C[5], Tb, Col); M->Face(C[3], C[0], C[4], C[7], -Tb, Col);
                }
            };
            OBox(-Half, Half, 0.f, Walk, CatZ - 8.f, CatZ, Iron, true);                       // the catwalk
            OBox(-Half, Half, -Board, 0.f, Z0, Z1, Frame, true);                             // the board's back and frame
            OBox(-Half + 20.f, Half - 20.f, 0.f, 2.f, Z0 + 20.f, Z1 - 20.f, K(KGlow, .85f, .2f, .16f), false);   // its lit face
            OBox(-Half + 20.f, Half - 20.f, 2.f, 3.f, Z0 + 170.f, Z0 + 250.f, K(KGlow, 1.f, .92f, .75f), false);  // a pale band across it
            OBox(-Half, Half, -Board - 70.f, 0.f, Z1, Z1 + 8.f, Iron, true);                 // the walk along its top
            // the catwalk's rail (a gap over the roof ladder), and the top walk's rail behind
            const float LadU = -Half + 260.f;
            // (its collision an oriented box: Rail's is axis-aligned, which across a diagonal would fill the corner)
            for (const FVector2D Seg : {FVector2D(-Half, LadU - 40.f), FVector2D(LadU + 40.f, Half)})
            {
                const FVector A = B + Tb * Seg.X + Nb * Walk + FVector(0, 0, CatZ), E = B + Tb * Seg.Y + Nb * Walk + FVector(0, 0, CatZ);
                Bar(S, A + FVector(0, 0, 100.f), E + FVector(0, 0, 100.f), 4.f, Iron); Bar(S, A + FVector(0, 0, 50.f), E + FVector(0, 0, 50.f), 3.f, Iron);
                OBox(Seg.X, Seg.Y, Walk - 3.f, Walk + 1.f, CatZ, CatZ + 102.f, Iron, true, false);
            }
            Bar(S, B + Tb * -Half + Nb * (-Board - 70.f) + FVector(0, 0, Z1 + 100.f), B + Tb * Half + Nb * (-Board - 70.f) + FVector(0, 0, Z1 + 100.f), 4.f, Iron);
            // the lamps on the catwalk lighting the face
            for (const float U : {-Half + 150.f, 0.f, Half - 150.f})
            {
                Bar(S, B + Tb * U + Nb * Walk + FVector(0, 0, CatZ), B + Tb * U + Nb * (Walk + 60.f) + FVector(0, 0, CatZ + 60.f), 3.f, Iron);
                Can(S, B + Tb * U + Nb * (Walk + 60.f) + FVector(0, 0, CatZ + 60.f), 10.f, 14.f, 8, LampGlass);
            }
            AddLamp(B + Nb * (Walk + 120.f) + FVector(0, 0, CatZ + 120.f), 260.f, 1300.f, false);
            // from the roof to the catwalk (at its front edge), then up the board's face to its top
            AddLadder(S, B + Tb * LadU + Nb * (Walk + 20.5f), Nb, H + CatZ, B + Tb * LadU + Nb * Walk + FVector(0, 0, CatZ));
            // (2026-12-10, the user: no ladder on the board's face, "off to the side like a real billboard": the catwalk runs on
            // 90 cm past the board's end, and the ladder climbs the end's frame to the walk along the top)
            constexpr float Ext = 90.f, LadN = -15.f;
            OBox(Half, Half + Ext, -Board - 10.f, Walk, CatZ - 8.f, CatZ, Iron, true);
            for (const float Hz : {50.f, 100.f})
            {
                Bar(S, B + Tb * (Half + Ext - 3.f) + Nb * (-Board - 10.f) + FVector(0, 0, CatZ + Hz), B + Tb * (Half + Ext - 3.f) + Nb * Walk + FVector(0, 0, CatZ + Hz), 3.f, Iron);
                Bar(S, B + Tb * Half + Nb * Walk + FVector(0, 0, CatZ + Hz), B + Tb * (Half + Ext) + Nb * Walk + FVector(0, 0, CatZ + Hz), 3.f, Iron);
            }
            Bar(S, B + Tb * (Half + Ext - 3.f) + Nb * Walk + FVector(0, 0, CatZ), B + Tb * (Half + Ext - 3.f) + Nb * Walk + FVector(0, 0, CatZ + 100.f), 3.f, Iron);
            Summit(TEXT("Billboard"), B + Tb * (Half + 20.5f) + Nb * LadN + FVector(0, 0, CatZ), Tb, H + Z1 + 8.f, B + Tb * Half + Nb * LadN + FVector(0, 0, Z1 + 8.f), B + Nb * -60.f + FVector(0, 0, Z1 + 8.f));
        }
    }

    // 3. The viaduct's signal mast: a service tower on the highway's east walk, a bridge from it over the lanes onto the
    // viaduct's east parapet, the mast on the deck and its rungs to the lamp platform.
    {
        constexpr float Vx = 19950.f, Hw = 380.f, DeckTop = 1710.f, ParTop = 1810.f, Ym = 4800.f;
        const FColor Conc = K(KStone, .55f, .55f, .53f);
        const FVector T0(20950.f, Ym - 100.f, 0.f), T1(21150.f, Ym + 100.f, ParTop);
        Both(T0, T1, Conc);
        AddLadder(S, FVector(T1.X + 20.5f, Ym, CurbH), FVector(1, 0, 0), ParTop, FVector(T1.X, Ym, ParTop));   // (its east face: the bridge leaves the west)
        Rail(FVector(T0.X, T0.Y, ParTop), FVector(T1.X, T0.Y, ParTop)); Rail(FVector(T0.X, T1.Y, ParTop), FVector(T1.X, T1.Y, ParTop));
        // the bridge (its deck flush with the parapet's top), rails both sides
        Both(FVector(Vx + Hw + 25.f, Ym - 60.f, ParTop - 25.f), FVector(T0.X, Ym + 60.f, ParTop), Steel);
        for (const float Sy : {-60.f, 60.f})
        {
            Rail(FVector(Vx + Hw + 25.f, Ym + Sy, ParTop), FVector(T0.X, Ym + Sy, ParTop));
            for (float X = Vx + Hw + 60.f; X < T0.X; X += 90.f) Bar(S, FVector(X, Ym + Sy, ParTop - 25.f), FVector(X + 45.f, Ym + Sy, ParTop - 90.f), 3.f, Steel);   // the truss under it
        }
        // the mast: a lattice of four posts round a solid core, braced, on the deck by the east parapet
        const FVector M(Vx + Hw - 120.f, Ym + 380.f, DeckTop);
        constexpr float MH = 1500.f, Mr = 35.f;
        Block(Solid, M + FVector(-Mr, -Mr, 0), M + FVector(Mr, Mr, MH), Steel);
        for (const FVector2D C : {FVector2D(-1, -1), FVector2D(1, -1), FVector2D(1, 1), FVector2D(-1, 1)}) Bar(S, M + FVector(C.X * Mr, C.Y * Mr, 0), M + FVector(C.X * Mr, C.Y * Mr, MH), 5.f, Steel);
        for (float Z = 60.f; Z < MH; Z += 120.f)
            for (const FVector2D C : {FVector2D(1, 1), FVector2D(-1, 1)}) Bar(S, M + FVector(-Mr * C.X, Mr * C.Y, Z), M + FVector(Mr * C.X, Mr * C.Y, Z + 110.f), 2.5f, Steel);
        Block(S, M + FVector(-Mr + 4.f, -Mr + 4.f, 0), M + FVector(Mr - 4.f, Mr - 4.f, MH), K(KMetal, .2f, .21f, .22f));
        // the lamp platform (its -Y edge flush with the mast's face, so the rungs come up past it), its rail and lamps
        const FVector P0 = M + FVector(-130.f, -Mr, MH - 8.f), P1 = M + FVector(130.f, Mr + 200.f, MH);
        Both(P0, P1, Iron);
        Rail(FVector(P1.X, P0.Y, MH + DeckTop), FVector(P1.X, P1.Y, MH + DeckTop)); Rail(FVector(P0.X, P0.Y, MH + DeckTop), FVector(P0.X, P1.Y, MH + DeckTop));
        Rail(FVector(P0.X, P1.Y, MH + DeckTop), FVector(P1.X, P1.Y, MH + DeckTop));
        Bar(S, M + FVector(0, 0, MH), M + FVector(0, 0, MH + 420.f), 6.f, Steel);
        const FColor Sig[] = {K(KGlow, 1.f, .12f, .08f), K(KGlow, 1.f, .7f, .1f), K(KGlow, .2f, 1.f, .4f)};
        for (int32 I = 0; I < 3; ++I) Can(S, M + FVector(0, 0, MH + 150.f + I * 80.f), 18.f, 36.f, 10, Sig[I]);
        AddLamp(M + FVector(0, 60.f, MH + 200.f), 200.f, 1200.f, false);
        Summit(TEXT("SignalMast"), M + FVector(0, -Mr - 20.5f, 0), FVector(0, -1, 0), DeckTop + MH, M + FVector(0, -Mr, MH), M + FVector(0, 120.f, MH));
    }

    // 4. The Art Deco tower: four setbacks of pale stone with lit bands under each, a lit crown; a service ladder at its back
    // (from the alley) to the first roof; the second and third setbacks each climbed by a chimney between their face and a
    // thin fin a metre out (fins on all four faces, 20 cm thick: no ledge to stand on; they rise past the roof so the
    // last kick catches the setback's lip: they rise 1.5 m over its roof, so their own top is never in reach from the chimney
    // (the first build ended them a metre under the roof, and he hung on the fin); the crown by its ladder.
    {
        const FVector D0(DecoX0, DecoY0, 0.f);
        const FColor Deco = K(KStone, .82f, .79f, .72f), Fin = K(KStone, .6f, .57f, .52f), Band = K(KGlow, 1.f, .8f, .5f), Frame = K(KWindow, .14f, .12f, .1f);
        struct FTier { float A, B, Z0, Z1; };
        const FTier Tiers[] = {{0.f, 3000.f, 0.f, 2400.f}, {400.f, 2600.f, 2400.f, 3800.f}, {750.f, 2250.f, 3800.f, 5000.f}, {1050.f, 1950.f, 5000.f, 5900.f}};
        for (int32 I = 0; I < 4; ++I)
        {
            const FTier& T = Tiers[I];
            Both(D0 + FVector(T.A, T.A, T.Z0), D0 + FVector(T.B, T.B, T.Z1), Deco);
            const float Wd = T.B - T.A;
            if (I < 3)
            {
                const int32 Cols = FMath::Max(1, FMath::FloorToInt((Wd - 300.f) / 260.f)), Rows = FMath::Max(1, FMath::FloorToInt((T.Z1 - T.Z0 - 400.f) / 360.f));
                const float Z0 = T.Z0 + (I == 0 ? 600.f : 150.f), Z1 = Z0 + Rows * 360.f - (I == 0 ? 360.f : 0.f);
                const float M0 = T.A + 150.f, M1 = T.B - 150.f;
                WindowGrid(S, D0 + FVector(M0, T.A - 3.f, 0), D0 + FVector(M1, T.A - 3.f, 0), Z0, Z1, FVector(0, -1, 0), Cols, Rows - (I == 0), Frame);
                WindowGrid(S, D0 + FVector(T.B + 3.f, M0, 0), D0 + FVector(T.B + 3.f, M1, 0), Z0, Z1, FVector(1, 0, 0), Cols, Rows - (I == 0), Frame);
                WindowGrid(S, D0 + FVector(T.A - 3.f, M1, 0), D0 + FVector(T.A - 3.f, M0, 0), Z0, Z1, FVector(-1, 0, 0), Cols, Rows - (I == 0), Frame);
                WindowGrid(S, D0 + FVector(M1, T.B + 3.f, 0), D0 + FVector(M0, T.B + 3.f, 0), Z0, Z1, FVector(0, 1, 0), Cols, Rows - (I == 0), Frame);
            }
            // the lit band under each roof, on every face (a hair out from it)
            const float Bz0 = T.Z1 - (I == 3 ? 700.f : 180.f), Bz1 = T.Z1 - 40.f;
            Block(S, D0 + FVector(T.A + 60.f, T.A - 4.f, Bz0), D0 + FVector(T.B - 60.f, T.A, Bz1), Band);
            Block(S, D0 + FVector(T.A + 60.f, T.B, Bz0), D0 + FVector(T.B - 60.f, T.B + 4.f, Bz1), Band);
            Block(S, D0 + FVector(T.A - 4.f, T.A + 60.f, Bz0), D0 + FVector(T.A, T.B - 60.f, Bz1), Band);
            Block(S, D0 + FVector(T.B, T.A + 60.f, Bz0), D0 + FVector(T.B + 4.f, T.B - 60.f, Bz1), Band);
            if (I == 3)   // the crown's ribs over its glow
                for (float U = T.A + 120.f; U < T.B - 60.f; U += 160.f)
                {
                    Block(S, D0 + FVector(U - 12.f, T.A - 14.f, Bz0 - 60.f), D0 + FVector(U + 12.f, T.A, T.Z1 + 80.f), Deco);
                    Block(S, D0 + FVector(T.A - 14.f, U - 12.f, Bz0 - 60.f), D0 + FVector(T.A, U + 12.f, T.Z1 + 80.f), Deco);
                    Block(S, D0 + FVector(U - 12.f, T.B, Bz0 - 60.f), D0 + FVector(U + 12.f, T.B + 14.f, T.Z1 + 80.f), Deco);
                    Block(S, D0 + FVector(T.B, U - 12.f, Bz0 - 60.f), D0 + FVector(T.B + 14.f, U + 12.f, T.Z1 + 80.f), Deco);
                }
            // the fins of the setbacks above the first (the chimneys)
            if (I == 1 || I == 2)
            {
                const float Mid = (T.A + T.B) * .5f, F0 = T.A - 120.f, F1 = T.B + 120.f, Ft = T.Z1 + 150.f;
                Both(D0 + FVector(Mid - 120.f, F0, T.Z0), D0 + FVector(Mid + 120.f, F0 + 20.f, Ft), Fin);
                Both(D0 + FVector(Mid - 120.f, F1 - 20.f, T.Z0), D0 + FVector(Mid + 120.f, F1, Ft), Fin);
                Both(D0 + FVector(F0, Mid - 120.f, T.Z0), D0 + FVector(F0 + 20.f, Mid + 120.f, Ft), Fin);
                Both(D0 + FVector(F1 - 20.f, Mid - 120.f, T.Z0), D0 + FVector(F1, Mid + 120.f, Ft), Fin);
                if (I == 1) { ChimneyFoot = D0 + FVector(Mid, F0 + 20.f + 26.f, T.Z0); ChimneyWall = FVector(0, -1, 0); ChimneyTop = T.Z1; }
            }
        }
        // the spire over the crown, and its light
        const FVector Ax = D0 + FVector(1500.f, 1500.f, 5900.f);
        const FVector2D Spire[] = {{0.f, 2600.f}, {60.f, 1200.f}, {160.f, 400.f}, {260.f, 0.f}};
        S.Lathe(Ax, Spire, 8, Deco);
        Can(S, Ax + FVector(0, 0, 900.f), 90.f, 250.f, 8, Band);
        AddLamp(Ax + FVector(0, 0, 300.f), 600.f, 3000.f, false);
        AddLamp(D0 + FVector(1500.f, 1500.f, 3000.f) + FVector(-1700.f, -1700.f, 0), 300.f, 3000.f, false);
        // the entrance on the corner: a canopy, doors, a lamp
        Both(D0 + FVector(-120.f, 900.f, 420.f), D0 + FVector(50.f, 2100.f, 450.f), Iron);
        Block(S, D0 + FVector(-6.f, 1200.f, 0.f), D0 + FVector(0.f, 1800.f, 400.f), K(KGlow, .9f, .7f, .4f));
        AddLamp(D0 + FVector(-80.f, 1500.f, 380.f), 160.f, 1000.f, false);
        // the service ladder at its back (from the alley) to the first roof
        AddLadder(S, D0 + FVector(2400.f, 3000.f + 20.5f, CurbH), FVector(0, 1, 0), 2400.f, D0 + FVector(2400.f, 3000.f, 2400.f));
        // the crown's ladder from the third roof (its -Y face)
        Summit(TEXT("DecoCrown"), D0 + FVector(1410.f, 1050.f - 20.5f, 5000.f), FVector(0, -1, 0), 5900.f, D0 + FVector(1410.f, 1050.f, 5900.f), D0 + FVector(1250.f, 1250.f, 5900.f));
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_SUMMITS count=%d chimney=%s"), Summits.Num(), *ChimneyFoot.ToCompactString());
}

namespace
{
    struct FCityRect { float X0, Y0, X1, Y1; bool Has(float X, float Y) const { return X > X0 && X < X1 && Y > Y0 && Y < Y1; } };
    // The night city's roads (asphalt, their top at 0) and the walkable ground round them (sidewalks, alleys, the courtyard,
    // the car lot, the highway's east walk, the yard: their top at the curb's height). CITY.md "Night city layout".
    TArray<FCityRect> CityRoads()
    {
        return {
            {MinX, -RoadHalf, HwyX0, RoadHalf},                       // N1
            {N2X0, N2Y - RoadHalf, HwyX0, N2Y + RoadHalf},             // N2
            {N4X - RoadHalf, EndS, N4X + RoadHalf, EndN},             // N4
            {HwyX0, EndS, HwyX1, EndN},                               // N5, the highway
        };
    }
    TArray<FCityRect> CityWalks()
    {
        return {
            {MinX, -WalkOut, HwyX0, WalkOut},                         // N1 and its sidewalks
            {N2X0, N2Y - WalkOut, HwyX0, N2Y + WalkOut},               // N2
            {N4X - WalkOut, EndS, N4X + WalkOut, EndN},               // N4
            {HwyX0, EndS, YardX0, EndN},                              // the highway and its east walk
            {-4200.f, WalkOut, -3800.f, N2Y - WalkOut},               // N3's alleys
            {2800.f, WalkOut, 3200.f, N2Y - WalkOut},
            {-800.f, 3800.f, 1400.f, 5800.f},                         // the courtyard
            {13500.f, 3600.f, HwyX0, 5900.f},                         // the east block's car lot
            {YardX0, YardY0, YardX1, YardY1},                         // N6, the sewer works yard
            {DecoX0, DecoY0 + DecoSize, DecoX0 + DecoSize, DecoY0 + DecoSize + DecoAlley},   // the alley behind the Art Deco tower
        };
    }
    // the yard's pit (its floor low enough to read as dug, high enough not to count as a fall)
    const FCityRect Pit = {22500.f, 3000.f, 24500.f, 6000.f};
    constexpr float PitFloor = -90.f;
    // (2026-12-09, CITY.md building order 8) The open service shaft in the pit's far corner, down to the sewer's first tunnel:
    // its opening, the tunnel's floor (8.1 m under the pit's) and ceiling, and the tunnel's west end at a barred culvert gate.
    const FCityRect Shaft = {24110.f, 5610.f, 24290.f, 5790.f};
    constexpr float ShaftBottom = -900.f, TunnelTop = -640.f, TunnelWest = 23300.f;
    const FCityRect Medians[] = {{18450.f, EndS, 18750.f, EndN}, {19800.f, EndS, 20100.f, EndN}};
}

void ACitySetting::BuildStreet(FMapSurf& S, FMapSurf& Look)
{
    // The ground, cut on the lines of every road and walk: each cell is road (asphalt at 0), curb (30 cm along a road's
    // edge), walk (slabs at the curb's height) or nothing (a building stands there, or the city has ended).
    const TArray<FCityRect> Roads = CityRoads(), Walks = CityWalks();
    TArray<float> Xs, Ys;
    auto Cut = [&](const FCityRect& R, float Pad) { Xs.Add(R.X0 - Pad); Xs.Add(R.X1 + Pad); Ys.Add(R.Y0 - Pad); Ys.Add(R.Y1 + Pad); };
    for (const FCityRect& R : Roads) { Cut(R, 0.f); Cut(R, CurbW); }
    for (const FCityRect& R : Walks) Cut(R, 0.f);
    for (const FCityRect& R : Medians) Cut(R, 0.f);
    Cut(Pit, 0.f);
    Cut(Shaft, 0.f);
    for (float X = MinX; X < YardX1; X += 1500.f) Xs.Add(X);     // (no cell longer than 15 m: the slabs' UVs are world-space,
    for (float Y = OuterS; Y < OuterN; Y += 1500.f) Ys.Add(Y);    //  but long thin cells light badly)
    Xs.Sort(); Ys.Sort();
    auto Uniq = [](TArray<float>& A) { TArray<float> O; for (float V : A) if (O.Num() == 0 || V - O.Last() > .5f) O.Add(V); A = O; };
    Uniq(Xs); Uniq(Ys);
    auto InAny = [](const TArray<FCityRect>& Rs, float X, float Y, float Pad)
    {
        for (const FCityRect& R : Rs) if (X > R.X0 - Pad && X < R.X1 + Pad && Y > R.Y0 - Pad && Y < R.Y1 + Pad) return true;
        return false;
    };
    int32 Cells = 0;
    for (int32 I = 0; I + 1 < Xs.Num(); ++I)
        for (int32 J = 0; J + 1 < Ys.Num(); ++J)
        {
            const float X0 = Xs[I], X1 = Xs[I + 1], Y0 = Ys[J], Y1 = Ys[J + 1], Xc = (X0 + X1) * .5f, Yc = (Y0 + Y1) * .5f;
            if (!InAny(Walks, Xc, Yc, 0.f)) continue;
            ++Cells;
            bool bMedian = false; for (const FCityRect& M : Medians) bMedian |= M.Has(Xc, Yc);
            if (Shaft.Has(Xc, Yc)) continue;   // (the shaft's opening)
            if (Pit.Has(Xc, Yc)) { Block(S, FVector(X0, Y0, -160.f), FVector(X1, Y1, PitFloor), K(KRender, .32f, .27f, .2f)); continue; }
            if (InAny(Roads, Xc, Yc, 0.f) && !bMedian) { Block(S, FVector(X0, Y0, -60.f), FVector(X1, Y1, 0.f), Asphalt); continue; }
            const bool bCurb = bMedian || InAny(Roads, Xc, Yc, CurbW);
            Block(S, FVector(X0, Y0, -60.f), FVector(X1, Y1, CurbH), bCurb ? CurbStone : Slab);
        }
    // the pit's sides (shored with boards), and a ramp down into it from the yard's west
    {
        const FColor Board = K(KCard, .4f, .3f, .2f);
        Block(S, FVector(Pit.X0, Pit.Y0, PitFloor), FVector(Pit.X1, Pit.Y0 + 8.f, CurbH), Board);
        Block(S, FVector(Pit.X0, Pit.Y1 - 8.f, PitFloor), FVector(Pit.X1, Pit.Y1, CurbH), Board);
        Block(S, FVector(Pit.X1 - 8.f, Pit.Y0, PitFloor), FVector(Pit.X1, Pit.Y1, CurbH), Board);
        Block(S, FVector(Pit.X0, Pit.Y0, PitFloor), FVector(Pit.X0 + 8.f, Pit.Y0 + 1200.f, CurbH), Board);
        Block(S, FVector(Pit.X0, Pit.Y0 + 1800.f, PitFloor), FVector(Pit.X0 + 8.f, Pit.Y1, CurbH), Board);
        const FVector A0(Pit.X0 - 2.f, Pit.Y0 + 1200.f, CurbH), A1(Pit.X0 - 2.f, Pit.Y0 + 1800.f, CurbH), B0(Pit.X0 + 500.f, Pit.Y0 + 1200.f, PitFloor + 1.f), B1(Pit.X0 + 500.f, Pit.Y0 + 1800.f, PitFloor + 1.f);
        S.Face(A0, A1, B1, B0, FVector(CurbH - PitFloor, 0.f, 500.f).GetSafeNormal(), K(KRender, .32f, .27f, .2f));
        // the open service shaft in its far corner (CITY.md N6; 2026-12-09, the user: an open grate he drops into, as in
        // Waterdeep, and its ladder; no prompt): a concrete collar flush with the pit's floor, the iron grate swung up on its +Y
        // hinge and propped open, the shaft straight down to the sewer's first tunnel
        const FVector Sh((Shaft.X0 + Shaft.X1) * .5f, (Shaft.Y0 + Shaft.Y1) * .5f, PitFloor);
        const FColor Concrete = K(KStone, .46f, .45f, .42f), Rust = K(KMetal, .26f, .15f, .09f);
        Block(S, FVector(Shaft.X0 - 30.f, Shaft.Y0 - 30.f, PitFloor - 20.f), FVector(Shaft.X1 + 30.f, Shaft.Y0, PitFloor + 4.f), Concrete);
        Block(S, FVector(Shaft.X0 - 30.f, Shaft.Y1, PitFloor - 20.f), FVector(Shaft.X1 + 30.f, Shaft.Y1 + 30.f, PitFloor + 4.f), Concrete);
        Block(S, FVector(Shaft.X0 - 30.f, Shaft.Y0, PitFloor - 20.f), FVector(Shaft.X0, Shaft.Y1, PitFloor + 4.f), Concrete);
        Block(S, FVector(Shaft.X1, Shaft.Y0, PitFloor - 20.f), FVector(Shaft.X1 + 30.f, Shaft.Y1, PitFloor + 4.f), Concrete);
        {
            // the grate: its frame and bars in the plane through the hinge line, tipped 76 degrees up and a little back
            const float Tip = FMath::DegreesToRadians(76.f);
            const FVector Hinge(Shaft.X0, Shaft.Y1 + 8.f, PitFloor + 8.f);
            const FVector Along = FVector(0.f, FMath::Cos(Tip), FMath::Sin(Tip));          // leaning back past the hinge, away from the hole
            const float Len = Shaft.Y1 - Shaft.Y0 + 10.f, Wd = Shaft.X1 - Shaft.X0 + 10.f;
            const FVector O = Hinge + FVector(-5.f, 0.f, 0.f);
            auto P = [&](float A, float B) { return O + FVector(A, 0.f, 0.f) + Along * B; };
            for (const float A : {0.f, Wd}) Bar(S, P(A, 0.f), P(A, Len), 4.f, Rust);
            for (const float B : {0.f, Len}) Bar(S, P(0.f, B), P(Wd, B), 4.f, Rust);
            // a close lattice of flat bars (a grate, not a ladder): 10 cm squares, the long bars deeper than the cross ones
            for (float B = 10.f; B < Len - 4.f; B += 10.f) Bar(S, P(3.f, B), P(Wd - 3.f, B), 1.4f, Rust);
            for (float A = 10.f; A < Wd - 4.f; A += 10.f) Bar(S, P(A, 0.f), P(A, Len), 1.8f, Rust);
            // its hinges, and the stays holding it open
            for (const float A : {25.f, Wd - 25.f}) Block(S, FVector(O.X + A - 12.f, Hinge.Y - 10.f, PitFloor), FVector(O.X + A + 12.f, Hinge.Y + 12.f, PitFloor + 14.f), Rust);
            for (const float A : {12.f, Wd - 12.f}) Bar(S, P(A, Len * .55f), FVector(O.X + A, Hinge.Y + 70.f, PitFloor + 4.f), 2.5f, Rust);
        }
        const FColor Wood = K(KCard, .3f, .2f, .14f);
        // a sawhorse barrier or two left by the works, a lantern on one (not round it: he walks or drops straight in)
        for (const FVector2D& Q : {FVector2D(Shaft.X1 + 150.f, Shaft.Y0 - 60.f), FVector2D(Shaft.X0 - 170.f, Shaft.Y1 + 40.f)})
        {
            Bar(S, FVector(Q.X - 60.f, Q.Y, PitFloor + 70.f), FVector(Q.X + 60.f, Q.Y, PitFloor + 70.f), 6.f, Yellow);
            for (const float A : {-50.f, 50.f}) for (const float B : {-18.f, 18.f}) Bar(S, FVector(Q.X + A, Q.Y + B, PitFloor), FVector(Q.X + A, Q.Y, PitFloor + 72.f), 2.5f, Wood);
        }
        const FColor Brick = K(KBrick, .42f, .26f, .19f), Damp = K(KStone, .3f, .3f, .28f), Murk = K(KPaint, .012f, .018f, .014f);
        const float Lo = ShaftBottom;
        // the shaft's walls and the tunnel's, one run each side (the tunnel as wide as the shaft), down from under the pit's floor
        Block(S, FVector(TunnelWest, Shaft.Y0 - 30.f, Lo - 100.f), FVector(Shaft.X1 + 30.f, Shaft.Y0, -160.f), Brick);
        Block(S, FVector(TunnelWest, Shaft.Y1, Lo - 100.f), FVector(Shaft.X1 + 30.f, Shaft.Y1 + 30.f, -160.f), Brick);
        Block(S, FVector(Shaft.X1, Shaft.Y0, Lo - 100.f), FVector(Shaft.X1 + 30.f, Shaft.Y1, -160.f), Brick);
        Block(S, FVector(Shaft.X0 - 30.f, Shaft.Y0, TunnelTop), FVector(Shaft.X0, Shaft.Y1, -160.f), Brick);
        // the floor (a ledge walk), the ceiling, a gutter of dark water down its middle
        Block(S, FVector(TunnelWest, Shaft.Y0, Lo - 60.f), FVector(Shaft.X1, Shaft.Y1, Lo), Damp);
        Block(S, FVector(TunnelWest, Shaft.Y0, TunnelTop), FVector(Shaft.X0 - 30.f, Shaft.Y1, TunnelTop + 30.f), Brick);
        Block(S, FVector(TunnelWest + 40.f, Sh.Y - 14.f, Lo - 1.f), FVector(Shaft.X0 - 40.f, Sh.Y + 14.f, Lo + .4f), Murk);
        // the west end opens onto the sewer's first canal (CitySewer.cpp)
        // a caged lamp on the tunnel's wall, pipes along it
        Can(S, FVector(23900.f, Shaft.Y1 - 12.f, TunnelTop - 70.f), 9.f, 16.f, 8, LampGlass);
        AddLamp(FVector(23900.f, Shaft.Y1 - 40.f, TunnelTop - 80.f), 60.f, 900.f, true);   // (shadowed: the canal is beyond its walls)
        for (const float Z : {Lo + 150.f, Lo + 175.f}) Bar(S, FVector(TunnelWest, Shaft.Y0 + 10.f, Z), FVector(Shaft.X0 - 4.f, Shaft.Y0 + 10.f, Z), 4.f, K(KMetal, .2f, .12f, .07f));
        // the ladder: on the shaft's -Y wall, from the tunnel floor up over the pit floor's edge (he comes off it onto the pit)
        // (its rails and rungs drawn only, not solid: he stood on a rung half a metre down the shaft)
        AddLadder(Look, FVector(Sh.X, Shaft.Y0 + 20.5f, Lo), FVector(0, 1, 0), PitFloor + 4.f, FVector(Sh.X, Shaft.Y0, PitFloor + 4.f));
        CigPockets.Add(FVector(TunnelWest + 60.f, Shaft.Y1 - 40.f, Lo));   // (at the tunnel's mouth onto the canal)
    }
    // the paint: centre lines and lane dashes on each street, crosswalks on its approaches to N4; the highway's lanes
    auto InOther = [&](float X, float Y, int32 Self) { for (int32 I = 0; I < Roads.Num(); ++I) if (I != Self && Roads[I].Has(X, Y)) return true; return false; };
    for (int32 I = 0; I < 3; ++I)
    {
        const FCityRect& R = Roads[I];
        const bool bX = (R.X1 - R.X0) > (R.Y1 - R.Y0);
        const float From = bX ? R.X0 : R.Y0, To = bX ? R.X1 : R.Y1, Mid = bX ? (R.Y0 + R.Y1) * .5f : (R.X0 + R.X1) * .5f;
        auto P = [&](float A, float B) { return bX ? FVector(A, Mid + B, 0.f) : FVector(Mid + B, A, 0.f); };
        auto Stripe = [&](float A0, float A1, float B, float Hw, const FColor& C)
        {
            const FVector Pa = P(A0, B - Hw), Pb = P(A1, B + Hw);
            Block(S, FVector(FMath::Min(Pa.X, Pb.X), FMath::Min(Pa.Y, Pb.Y), 0.f), FVector(FMath::Max(Pa.X, Pb.X), FMath::Max(Pa.Y, Pb.Y), .4f), C);
        };
        for (float A = From; A < To; A += 100.f)
        {
            const FVector Q = P(A + 50.f, 0.f);
            if (InOther(Q.X, Q.Y, I)) continue;
            for (const float B : {-9.f, 9.f}) Stripe(A, A + 100.f, B, 5.f, Yellow);
        }
        for (float A = From + 100.f; A < To - 300.f; A += 900.f)
        {
            const FVector Q = P(A + 150.f, 330.f), Q2 = P(A + 150.f, -330.f);
            if (InOther(Q.X, Q.Y, I) || InOther(Q2.X, Q2.Y, I)) continue;
            for (const float B : {-330.f, 330.f}) Stripe(A, A + 300.f, B, 6.f, White);
        }
    }
    // crosswalks where N1 and N2 meet N4, on all four approaches, and N1's by the arrival
    auto Zebra = [&](const FVector2D& C, bool bAcrossX)
    {
        for (float Q = -RoadHalf + 40.f; Q < RoadHalf - 40.f; Q += 110.f)
            Block(S, bAcrossX ? FVector(C.X - 200.f, C.Y + Q, 0.f) : FVector(C.X + Q, C.Y - 200.f, 0.f), bAcrossX ? FVector(C.X + 200.f, C.Y + Q + 55.f, .4f) : FVector(C.X + Q + 55.f, C.Y + 200.f, .4f), White);
    };
    for (const float Y : {0.f, N2Y})
        for (const float Sx : {-1.f, 1.f}) Zebra(FVector2D(N4X + Sx * (WalkOut + 300.f), Y), true);
    for (const float Y : {0.f, N2Y})
        for (const float Sy : {-1.f, 1.f}) Zebra(FVector2D(N4X, Y + Sy * (WalkOut + 300.f)), false);
    Zebra(FVector2D(5800.f, 0.f), true);
    // the highway: dashed lanes either side of the medians, solid edge lines
    for (const float X : {17400.f + 350.f, 17400.f + 700.f, 18750.f + 350.f, 18750.f + 700.f, 20100.f + 350.f})
        for (float Y = EndS; Y < EndN - 300.f; Y += 900.f)
        {
            if (FMath::Abs(Y + 150.f) < WalkOut + 200.f || FMath::Abs(Y + 150.f - N2Y) < WalkOut + 200.f) continue;   // (not across the junctions)
            Block(S, FVector(X - 6.f, Y, 0.f), FVector(X + 6.f, Y + 300.f, .4f), White);
        }
    for (const float X : {HwyX0 + 60.f, HwyX1 - 60.f})
        for (float Y = EndS; Y < EndN; Y += 100.f)
            if (FMath::Abs(Y + 50.f) > WalkOut && FMath::Abs(Y + 50.f - N2Y) > WalkOut) Block(S, FVector(X - 6.f, Y, 0.f), FVector(X + 6.f, Y + 100.f, .4f), White);
    // manholes, drains (a few on each street)
    for (const FVector& M : {FVector(-1700.f, 180.f, .3f), FVector(2400.f, -1000.f, CurbH + .3f), FVector(6200.f, N2Y - 200.f, .3f), FVector(N4X + 150.f, 6400.f, .3f), FVector(14800.f, -150.f, .3f)})
    {
        const FVector2D Lid[] = {{0.f, 1.2f}, {38.f, 1.2f}, {38.f, 0.f}};
        S.Lathe(M, Lid, 20, Iron);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_GROUND cells=%d"), Cells);
}

void ACitySetting::BuildAstral(FMapSurf& Astral)
{
    // Where a street would run on but the city has none: the Astral Sea, in blocks sinking away from the edge (the 2D game's
    // rule: never a hidden wall). N2's west end, N4's and the highway's two ends.
    FRandomStream R(77);
    struct FBreak { FCityRect Area; int32 Dir; };   // Dir: the way out of the city (0 -X, 1 -Y, 2 +Y)
    const FBreak Breaks[] = {
        {{MinX, N2Y - WalkOut, N2X0, N2Y + WalkOut}, 0},
        {{N4X - WalkOut, OuterS - 1500.f, N4X + WalkOut, EndS}, 1},
        {{N4X - WalkOut, EndN, N4X + WalkOut, OuterN + 1500.f}, 2},
        {{HwyX0, OuterS - 1500.f, YardX0, EndS}, 1},
        {{HwyX0, EndN, YardX0, OuterN + 1500.f}, 2},
    };
    for (const FBreak& B : Breaks)
        for (float X = B.Area.X0 + 150.f; X < B.Area.X1; X += 300.f)
            for (float Y = B.Area.Y0 + 150.f; Y < B.Area.Y1; Y += 300.f)
            {
                if (X > HwyX0 - 210.f && X < YardX0 + 150.f && (Y > EndS - TunnelBack - 210.f && Y < EndS || Y > EndN && Y < EndN + TunnelBack + 210.f)) continue;   // (the tunnels' bores)
                const float Dist = B.Dir == 0 ? N2X0 - X : B.Dir == 1 ? EndS - Y : Y - EndN;
                const int32 Row = FMath::Max(0, FMath::FloorToInt(Dist / 300.f));
                const float Top = R.FRandRange(-80.f, 60.f) - Row * 120.f;
                Astral.Box(FVector(X + R.FRandRange(-30.f, 30.f), Y + R.FRandRange(-30.f, 30.f), Top - 600.f), FVector(150.f, 150.f, 600.f), 0.f, Astralish);
            }
}

// The night city's spots (CITY.md: one a place). Z on the ground; CitySpotWorld lifts to his capsule's centre.
const TArray<FCitySpot>& CitySpots()
{
    static const TArray<FCitySpot> Spots = {
        {TEXT("CityArrival"), TEXT("City Night Arrival"), SpotAt, SpotYaw},
        {TEXT("CityAlleys"), TEXT("City Alleys"), FVector(300.f, 4800.f, CurbH), 0.f},
        {TEXT("CityJazz"), TEXT("City Jazz Street"), FVector(1500.f, N2Y - 900.f, CurbH), 90.f},
        {TEXT("CityShops"), TEXT("City Shop Street"), FVector(N4X + 900.f, 4700.f, CurbH), 180.f},
        {TEXT("CityHighway"), TEXT("City Highway"), FVector(16600.f, 4700.f, CurbH), 0.f},
        {TEXT("CitySewerWorks"), TEXT("City Sewer Works"), FVector(YardX0 + 500.f, 5000.f, CurbH), 0.f},
        // (2026-12-09) the sewer's (CitySewer.cpp): canal A's start, hall 1, hall 2
        {TEXT("CitySewerCanal"), TEXT("City Sewer Canal"), FVector(23000.f, 5700.f, -900.f), 180.f},
        {TEXT("CitySewerJunction"), TEXT("City Sewer Junction"), FVector(20100.f, 5000.f, -900.f), 90.f},
        {TEXT("CitySewerHall"), TEXT("City Sewer Hall"), FVector(15100.f, 10600.f, -900.f), 180.f},
        // (2026-12-10) S3's: the foot of the ramp into the toxic works, and by the cistern's door
        {TEXT("CitySewerToxic"), TEXT("City Sewer Toxic Works"), FVector(12150.f, 10100.f, -1250.f), 180.f},
        {TEXT("CitySewerJumps"), TEXT("City Sewer Cistern"), FVector(10000.f, 8700.f, -1250.f), -90.f},
        // (2026-12-10) S4's: inside the alligator's reach, on its landing by the cistern's passage
        {TEXT("CitySewerReach"), TEXT("City Sewer Reach"), FVector(12800.f, 5200.f, -1300.f), 0.f},
        {TEXT("CitySewerDrain"), TEXT("City Sewer Storm Drain"), FVector(15910.f, 7250.f, -1300.f), 90.f},   // (2026-12-12) at its door
        // (2026-12-12, the user: "add more spawn points to make it a bit more merciful") one past each stage of the drain:
        // after the first break, before the last, the steam main, the catwalk, the gates, the chimney's foot
        {TEXT("CitySewerDrainPits"), TEXT("City Sewer Drain Culvert"), FVector(15910.f, 8135.f, -1300.f), 90.f},
        {TEXT("CitySewerDrainLast"), TEXT("City Sewer Drain Last Break"), FVector(15910.f, 8910.f, -1300.f), 90.f},
        {TEXT("CitySewerDrainSteam"), TEXT("City Sewer Steam Main"), FVector(15950.f, 9450.f, -1300.f), 0.f},
        {TEXT("CitySewerDrainCatwalk"), TEXT("City Sewer Catwalk"), FVector(17965.f, 9450.f, -1300.f), -90.f},
        {TEXT("CitySewerDrainGates"), TEXT("City Sewer Sluice Gates"), FVector(17965.f, 8490.f, -1300.f), -90.f},
        {TEXT("CitySewerDrainChimney"), TEXT("City Sewer Chimney"), FVector(17690.f, 7925.f, -1300.f), 180.f},
        // (2026-12-10) the day city's (CityDay.cpp): D1, by the manhole he climbs out of
        {TEXT("CityDayAvenue"), TEXT("City Day Avenue"), DayAt + DaySpotAt, 0.f},
        {TEXT("CityDayPlaza"), TEXT("City Day Plaza"), DayAt + DayPlazaSpot, 90.f},   // (2026-12-11) D3, south of the fountain
        {TEXT("CityDayQuarter"), TEXT("City Day Scaffolds"), DayAt + DayQuarterSpot, 0.f},   // (2026-12-11) D4, in its lane
        {TEXT("CityDaySite"), TEXT("City Day Building Site"), DayAt + DaySiteSpot, 0.f},   // (2026-12-12) across the party walls
        {TEXT("CityDayCollided"), TEXT("City Collided Street"), DayAt + DayCollidedSpot, 0.f},   // (2026-12-12) D6, below the landing building
        {TEXT("CityDayOverpass"), TEXT("City Day Overpass"), DayAt + DayOverpassSpot, 180.f},   // (2026-12-13) D5, on the deck before the first gap
        {TEXT("CityDayOverpassFar"), TEXT("City Day Overpass West"), DayAt + DayOverpassFarSpot, 180.f},   // past the sound wall, before the adrift slabs
        // (2026-12-18) the way on to D6 (CityHeights.cpp BuildInterchange)
        {TEXT("CityDayOverpassEast"), TEXT("City Day Overpass East"), DayAt + DayOverpassEastSpot, 0.f},
        {TEXT("CityDayGantryFoot"), TEXT("City Day Fallen Gantry"), DayAt + DayGantryFootSpot, 0.f},   // (2026-12-19)
        {TEXT("CityDaySagged"), TEXT("City Day Sagged Span"), DayAt + DaySaggedSpot, 0.f},
        {TEXT("CityDayCorridor"), TEXT("City Day Trains"), DayAt + DayCorridorSpot, 90.f},
        {TEXT("CityDayRailway"), TEXT("City Day Railway"), DayAt + DayRailwaySpot, 90.f},
        {TEXT("CityDayCatenary"), TEXT("City Day Catenary"), DayAt + DayCatenarySpot, 90.f},
        {TEXT("CityDayFallenTower"), TEXT("City Day Fallen Tower"), DayAt + DayTowerSpot, 90.f},
        {TEXT("CityDayTowerFoot"), TEXT("City Day Fallen Tower Foot"), DayAt + DayTowerFootSpot, 60.f},
    };
    return Spots;
}
int32 CitySpotOf(const FString& Key)
{
    const TArray<FCitySpot>& All = CitySpots();
    for (int32 I = 0; I < All.Num(); ++I) if (Key == All[I].Key) return I;
    return -1;
}
FVector CitySpotWorld(int32 Index)
{
    const TArray<FCitySpot>& All = CitySpots();
    return CityWorld((All.IsValidIndex(Index) ? All[Index].At : SpotAt) + FVector(0, 0, 34.65f + 2.f));
}
FVector CityRespawn(const FVector& World)
{
    // The place he was in: past the highway, the yard; on it, its west side; otherwise the nearest spot this side of it.
    const FVector L = CityLocal(World);
    const TArray<FCitySpot>& Every = CitySpots();
    // (2026-12-10) in the day city: its nearest spot; (2026-12-12) or anywhere off its edges (nearer it than the night city)
    if (InCityDay(World) || L.X < DayAt.X * .5f)
    {
        // (2026-12-12) only from the spots on his side of the chasm before the building site (no crossing it by dying), and
        // never a summit's (high: no climb skipped)
        // (2026-12-12) three sides now: the avenue's, the building site's, and D6's past the Astral (the crane's leap): a fall
        // short of D6's landing building comes down west of it, so back at the site
        // (2026-12-13) off the overpass: its spot, or the one past its sound wall once he is well onto the deck beyond the
        // wall's gap (its lip is at -7580; not while still over the gap, and the spot itself is on its own side)
        // (2026-12-18) on the way from the stub on to D6: the last of its spots he has passed (the way runs east, then north)
        {
            const float Dx = static_cast<float>(L.X - DayAt.X), Dy = static_cast<float>(L.Y - DayAt.Y);
            if (Dx > 9400.f && Dx < D6X0 - 50.f && Dy > -14000.f && Dy < D6RoadY0 - D6Walk - 50.f && !(Dx < DRowX1 + 100.f && Dy > -DInnerY))
            {
                // (2026-12-19) and its new stages: past the catenary, the railway's (before it), the corridor's, the sagged span's
                // (its hole), past the crumbling lane
                const TCHAR* Key = Dy > 5300.f ? (Dx > DayTowerFootSpot.X - 600.f ? TEXT("CityDayTowerFoot") : TEXT("CityDayFallenTower"))
                    : (Dx > 15100.f && Dy > -300.f) ? TEXT("CityDayCatenary") : (Dx > 15100.f && Dy > -5800.f) ? TEXT("CityDayRailway")
                    : (Dx > 15100.f && Dy > -10800.f) ? TEXT("CityDayCorridor") : (Dx > 15060.f) ? TEXT("CityDaySagged")
                    : (Dx > 11500.f) ? TEXT("CityDayGantryFoot") : TEXT("CityDayOverpassEast");
                return CitySpotWorld(CitySpotOf(Key));
            }
        }
        if (L.Y - DayAt.Y < -DInnerY && L.X - DayAt.X < D1X1 && L.X - DayAt.X > DRowX0) return CitySpotWorld(CitySpotOf(L.X - DayAt.X > 6000.f ? TEXT("CityDayOverpassEast") : L.X - DayAt.X < DayOverpassFarSpot.X + 300.f ? TEXT("CityDayOverpassFar") : TEXT("CityDayOverpass")));
        auto Side = [](float X) { return X > D6X0 - 50.f ? 2 : X > SiteX0 - 100.f ? 1 : 0; };
        int32 Near = CitySpotOf(TEXT("CityDayAvenue")); double NearD = 1e30;
        const int32 Mine = Side(static_cast<float>(L.X - DayAt.X));
        for (int32 I = 0; I < Every.Num(); ++I)
            if (InCityDay(CityWorld(Every[I].At)) && Side(static_cast<float>(Every[I].At.X - DayAt.X)) == Mine && Every[I].At.Z < 1000.f)
            { const double D = FVector::DistSquared2D(Every[I].At, L); if (D < NearD) { NearD = D; Near = I; } }
        return CitySpotWorld(Near);
    }
    // (2026-12-12) in the storm drain (CitySewer.cpp BuildSewerRun), at its floor or under it: the spot of the stage he died
    // in, never one past a stage he has not crossed (the nearest could be over the next break)
    if (L.X > 15700.f && L.X < 18250.f && L.Y > 7450.f && L.Y < 9700.f && L.Z < -1050.f)
    {
        const TCHAR* Key = nullptr;
        if (L.X < 16040.f && L.Y < 9300.f) Key = L.Y < 8060.f ? TEXT("CitySewerDrain") : L.Y < 8730.f ? TEXT("CitySewerDrainPits") : TEXT("CitySewerDrainLast");
        else if (L.Y >= 9300.f) Key = L.X < 17780.f ? TEXT("CitySewerDrainSteam") : TEXT("CitySewerDrainCatwalk");
        else if (L.X >= 17780.f) Key = L.Y < 8550.f ? TEXT("CitySewerDrainGates") : TEXT("CitySewerDrainCatwalk");
        else if (L.X > 17620.f && L.Y > 7650.f && L.Y < 8050.f) Key = TEXT("CitySewerDrainChimney");
        if (Key) return CitySpotWorld(CitySpotOf(Key));
    }
    // (2026-12-09) in the sewer: its nearest spot (they lie along its one way through)
    if (InCitySewer(World) || UnderCitySewer(World))   // (2026-12-10: or fallen out of it into the Astral under the cistern)
    {
        int32 Near = CitySpotOf(TEXT("CitySewerCanal")); double NearD = 1e30;
        // (the reach's spot only for the reach: a fall at the cistern's exit ledge goes back to the cistern's door)
        const int32 ReachSpot = CitySpotOf(TEXT("CitySewerReach"));
        for (int32 I = 0; I < Every.Num(); ++I)
        {
            { const FString K(Every[I].Key); if (K.StartsWith(TEXT("CitySewerDrain")) && K.Len() > 14) continue; }   // (the drain's own, above)
            if (Every[I].At.Z < -200.f && (I != ReachSpot || L.X > 12400.f)) { const double D = FVector::DistSquared(Every[I].At, L); if (D < NearD) { NearD = D; Near = I; } }
        }
        return CitySpotWorld(Near);
    }
    if (L.X > HwyX1) return CitySpotWorld(CitySpotOf(TEXT("CitySewerWorks")));
    if (L.X > HwyX0) return CitySpotWorld(CitySpotOf(TEXT("CityHighway")));
    const TArray<FCitySpot>& All = CitySpots();
    int32 Best = 0; double BestD = 1e30;
    for (int32 I = 0; I < All.Num(); ++I)
    {
        if (All[I].At.X > HwyX0 || All[I].At.Z < -200.f) continue;
        const double D = FVector::DistSquared2D(All[I].At, L);
        if (D < BestD) { BestD = D; Best = I; }
    }
    return CitySpotWorld(Best);
}

void ACitySetting::BuildProps(FMapSurf& S)
{
    // Lamp posts down both curbs of N1, N2 and N4, staggered, none in a junction: a pole, an arm out over the road, the lamp.
    // The lamps nearest the arrival cast shadows (the rest would cost too much).
    const TArray<FCityRect> Roads = CityRoads();
    auto Post = [&](const FVector& Foot, const FVector& Arm, bool bShadow)
    {
        const FVector2D Base[] = {{0.f, 70.f}, {11.f, 70.f}, {16.f, 20.f}, {18.f, 0.f}};
        S.Lathe(Foot, Base, 10, Iron);
        Bar(S, Foot, Foot + FVector(0, 0, 560.f), 12.f, Iron);
        const FVector Head = Foot + Arm * 160.f + FVector(0, 0, 590.f);
        Bar(S, Foot + FVector(0, 0, 545.f), Head, 7.f, Iron);
        const FVector2D Shade[] = {{0.f, 26.f}, {34.f, 4.f}, {26.f, 0.f}};
        S.Lathe(Head - FVector(0, 0, 18.f), Shade, 12, Iron);
        Can(S, Head - FVector(0, 0, 34.f), 18.f, 18.f, 10, LampGlass);
        AddLamp(Head - FVector(0, 0, 60.f), 420.f, 1900.f, bShadow);
    };
    int32 Posts = 0;
    for (int32 I = 0; I < 3; ++I)
    {
        const FCityRect& Rd = Roads[I];
        const bool bX = (Rd.X1 - Rd.X0) > (Rd.Y1 - Rd.Y0);
        const float From = bX ? Rd.X0 : Rd.Y0, To = bX ? Rd.X1 : Rd.Y1, Mid = bX ? (Rd.Y0 + Rd.Y1) * .5f : (Rd.X0 + Rd.X1) * .5f;
        for (const float Sd : {-1.f, 1.f})
            for (float A = From + 900.f + (Sd > 0 ? 1150.f : 0.f); A < To - 400.f; A += 2300.f)
            {
                const float B = Mid + Sd * (RoadHalf + CurbW + 70.f);
                const FVector Foot = bX ? FVector(A, B, CurbH) : FVector(B, A, CurbH);
                bool bClear = true;
                for (int32 J = 0; J < Roads.Num(); ++J)
                    if (J != I && Foot.X > Roads[J].X0 - CurbW - 250.f && Foot.X < Roads[J].X1 + CurbW + 250.f && Foot.Y > Roads[J].Y0 - CurbW - 250.f && Foot.Y < Roads[J].Y1 + CurbW + 250.f) bClear = false;
                if (!bClear) continue;
                const FVector Arm = bX ? FVector(0, -Sd, 0) : FVector(-Sd, 0, 0);
                Post(Foot, Arm, FVector::Dist2D(Foot, ImpactAt) < 2600.f);
                ++Posts;
            }
    }
    // the highway: double-armed posts on the first median, single ones along the east walk
    for (float Y = EndS + 1200.f; Y < EndN - 600.f; Y += 3000.f)
    {
        if (FMath::Abs(Y) < WalkOut + 400.f || FMath::Abs(Y - N2Y) < WalkOut + 400.f || InHighwayTunnel(Y, 300.f)) continue;
        const FVector Foot(18600.f, Y, CurbH);
        Post(Foot, FVector(-1, 0, 0), false);
        Bar(S, Foot + FVector(0, 0, 545.f), Foot + FVector(160.f, 0, 590.f), 7.f, Iron);
        Can(S, Foot + FVector(160.f, 0, 556.f), 18.f, 18.f, 10, LampGlass);
        AddLamp(Foot + FVector(160.f, 0, 530.f), 420.f, 1900.f, false);
        if (!InHighwayTunnel(Y + 1500.f, 300.f)) { Post(FVector(HwyX1 + CurbW + 70.f, Y + 1500.f, CurbH), FVector(-1, 0, 0), false); ++Posts; }
        ++Posts;
    }
    // The courtyard, the alleys and the yard have their own light: two posts in the courtyard, caged wall lamps down each
    // alley (on alternate walls), posts round the yard.
    for (const FVector& Foot : {FVector(-300.f, 4300.f, CurbH), FVector(900.f, 5300.f, CurbH)}) { Post(Foot, FVector(1, 0, 0), false); ++Posts; }
    for (const float Ax : {-4000.f, 3000.f})
        for (float Y = WalkOut + 700.f, Side = -1.f; Y < N2Y - WalkOut - 300.f; Y += 1300.f, Side = -Side)
        {
            const FVector Wall(Ax + Side * 200.f, Y, 420.f), In(-Side, 0.f, 0.f);
            Bar(S, Wall, Wall + In * 30.f, 4.f, Iron);
            Can(S, Wall + In * 30.f - FVector(0, 0, 22.f), 9.f, 20.f, 8, LampGlass);
            AddLamp(Wall + In * 40.f - FVector(0, 0, 40.f), 160.f, 1100.f, false);
        }
    for (const FVector& Foot : {FVector(YardX0 + 300.f, 3000.f, CurbH), FVector(YardX0 + 300.f, 7500.f, CurbH), FVector(YardX1 - 300.f, 2500.f, CurbH)}) { Post(Foot, FVector(1, 0, 0), false); ++Posts; }
    // By the arrival: a dumpster, bin bags, a box, a cardboard flap; the curbside bin (the first spot).
    {
        const FVector D(-1500.f, -WalkOut + 110.f, CurbH);
        Block(S, D + FVector(-110.f, -70.f, 20.f), D + FVector(110.f, 70.f, 140.f), Green);
        Block(S, D + FVector(-116.f, -76.f, 136.f), D + FVector(116.f, 64.f, 146.f), Green);
        for (const float Wx : {-90.f, 90.f}) for (const float Wy : {-55.f, 55.f}) Can(S, D + FVector(Wx, Wy, 0.f), 10.f, 20.f, 8, Iron);
        FRandomStream R(9);
        for (int32 I = 0; I < 5; ++I)
        {
            const FVector B = D + FVector(150.f + I * 40.f + R.FRandRange(-10.f, 10.f), R.FRandRange(-30.f, 60.f), 0.f);
            const float Rb = R.FRandRange(26.f, 38.f);
            const FVector2D Bag[] = {{0.f, Rb * 1.7f}, {Rb * .25f, Rb * 1.65f}, {Rb * .35f, Rb * 1.5f}, {Rb * .9f, Rb * 1.2f}, {Rb, Rb * .7f}, {Rb * .85f, Rb * .2f}, {Rb * .5f, 0.f}};
            S.LatheSmooth(B, Bag, 12, BagBlack, 3);
        }
        Block(S, D + FVector(300.f, 30.f, 0.f), D + FVector(360.f, 85.f, 45.f), Card);
    }
    {
        // the curbside bin (the first spot; the user, 2026-12-08: a bin, no ashtray): a green steel litter can with an open
        // top and a dark liner, a rolled rim, a band, a paper cup and a crushed can in it
        const FVector A = BinAt;
        const FColor BinGreen = K(KMetal, .12f, .22f, .15f), Liner = K(KPaint, .03f, .03f, .035f);
        Can(S, A, 24.f, 84.f, 16, BinGreen);
        { const FVector2D Rim[] = {{21.5f, 88.f}, {25.5f, 88.f}, {25.5f, 83.f}}; S.Lathe(A, Rim, 16, BinGreen); }   // the rolled rim, open
        Can(S, A + FVector(0, 0, 30.f), 24.8f, 6.f, 16, BinGreen);   // a band
        Can(S, A + FVector(0, 0, 70.f), 21.5f, 17.5f, 16, Liner);       // the liner, its top just under the rim
        Can(S, A + FVector(6.f, -4.f, 86.f), 4.f, 9.f, 8, K(KPaint, .85f, .82f, .75f));   // a paper cup
        Can(S, A + FVector(-7.f, 5.f, 86.f), 3.2f, 5.f, 8, K(KMetal, .55f, .1f, .08f));   // a crushed can
    }
    // A hydrant at the curb, a pair of bollards, a newspaper box.
    {
        const FVector H(1400.f, -RoadHalf - CurbW - 60.f, CurbH);
        const FVector2D Hy[] = {{0.f, 82.f}, {9.f, 80.f}, {12.f, 70.f}, {12.f, 60.f}, {14.f, 58.f}, {14.f, 8.f}, {18.f, 6.f}, {18.f, 0.f}};
        S.LatheSmooth(H, Hy, 12, K(KMetal, .5f, .08f, .05f), 2);
        Bar(S, H + FVector(-20.f, 0, 50.f), H + FVector(20.f, 0, 50.f), 10.f, K(KMetal, .5f, .08f, .05f));
        Block(S, FVector(3400.f, -WalkOut + 40.f, CurbH), FVector(3460.f, -WalkOut + 100.f, CurbH + 110.f), K(KPaint, .1f, .22f, .45f));
        for (const float X : {4300.f, 4500.f}) { const FVector2D Bo[] = {{0.f, 95.f}, {8.f, 92.f}, {9.f, 0.f}}; S.Lathe(FVector(X, RoadHalf + CurbW + 40.f, CurbH), Bo, 10, Iron); }
    }
    // The viaduct along the highway (CITY.md N5): a rail viaduct on stone piers standing in the second median, arched between
    // them, its deck and parapets overhead, closing N1's and N2's views east as in the reference.
    {
        const FColor Vs = K(KStone, .75f, .72f, .68f);
        constexpr float Vx = 19950.f, Hw = 380.f, Span = 2400.f, Deck0 = 1300.f, Deck1 = 1650.f;
        int32 Piers = 0;
        for (float Y = EndS - 600.f; Y <= EndN + 600.f; Y += Span)
        {
            Block(S, FVector(Vx - 140.f, Y - 200.f, 0.f), FVector(Vx + 140.f, Y + 200.f, Deck0), Vs);
            Block(S, FVector(Vx - 170.f, Y - 230.f, 0.f), FVector(Vx + 170.f, Y + 230.f, 120.f), CurbStone);
            ++Piers;
            if (Y + Span > EndN + 600.f) break;
            // the arch between this pier and the next: a curved soffit and its two spandrel faces
            constexpr int32 N = 14;
            const float Yc = Y + Span * .5f, Rr = Span * .5f - 200.f;
            for (int32 I = 0; I < N; ++I)
            {
                const float A0 = PI * I / N, A1 = PI * (I + 1) / N;
                const float Y0 = Yc - Rr * FMath::Cos(A0), Y1 = Yc - Rr * FMath::Cos(A1), Z0 = 700.f + Rr * .45f * FMath::Sin(A0), Z1 = 700.f + Rr * .45f * FMath::Sin(A1);
                for (const float Sx : {-1.f, 1.f})
                    S.Face(FVector(Vx + Sx * Hw, Y0, Z0), FVector(Vx + Sx * Hw, Y1, Z1), FVector(Vx + Sx * Hw, Y1, Deck0), FVector(Vx + Sx * Hw, Y0, Deck0), FVector(Sx, 0, 0), Vs);
                S.Face(FVector(Vx - Hw, Y0, Z0), FVector(Vx + Hw, Y0, Z0), FVector(Vx + Hw, Y1, Z1), FVector(Vx - Hw, Y1, Z1), FVector(0, 0, -1), Vs);
            }
        }
        Block(S, FVector(Vx - Hw, EndS - 600.f, Deck0), FVector(Vx + Hw, EndN + 600.f, Deck1), Vs);
        Block(S, FVector(Vx - Hw - 10.f, EndS - 600.f, Deck1), FVector(Vx + Hw + 10.f, EndN + 600.f, Deck1 + 60.f), CurbStone);
        for (const float Sx : {-1.f, 1.f}) Block(S, FVector(Vx + Sx * Hw - 25.f, EndS - 600.f, Deck1 + 60.f), FVector(Vx + Sx * Hw + 25.f, EndN + 600.f, Deck1 + 160.f), Vs);
        for (float Y = EndS + 1800.f; Y < EndN; Y += 4800.f) if (!InHighwayTunnel(Y, 300.f)) AddLamp(FVector(Vx - Hw - 80.f, Y, Deck0 - 120.f), 500.f, 1500.f, false);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_VIADUCT piers=%d"), Piers);
    }
    // The sewer works yard (N6): a chain-link fence on posts round it, the gate open on the highway's walk; stacked pipes,
    // a site hut, a skip.
    {
        const FColor PostCol = Steel, Mesh = K(KMetal, .3f, .31f, .32f);
        auto Fence = [&](const FVector& A, const FVector& B)
        {
            const float L = static_cast<float>(FVector::Dist(A, B));
            const int32 N = FMath::Max(1, FMath::RoundToInt(L / 300.f));
            for (int32 I = 0; I <= N; ++I) Bar(S, FMath::Lerp(A, B, float(I) / N), FMath::Lerp(A, B, float(I) / N) + FVector(0, 0, 240.f), 7.f, PostCol);
            Bar(S, A + FVector(0, 0, 238.f), B + FVector(0, 0, 238.f), 5.f, PostCol);
            Bar(S, A + FVector(0, 0, 4.f), B + FVector(0, 0, 4.f), 4.f, PostCol);
            const FVector N2 = FVector::CrossProduct(B - A, FVector::UpVector).GetSafeNormal();
            S.Face(A, B, B + FVector(0, 0, 236.f), A + FVector(0, 0, 236.f), N2, Mesh);
            S.Face(B, A, A + FVector(0, 0, 236.f), B + FVector(0, 0, 236.f), -N2, Mesh);
        };
        const float Fx0 = YardX0 + 40.f, Fx1 = YardX1 - 40.f, Fy0 = YardY0 + 40.f, Fy1 = YardY1 - 40.f, Z = CurbH;
        Fence(FVector(Fx0, Fy0, Z), FVector(Fx0, 4500.f, Z));
        Fence(FVector(Fx0, 5500.f, Z), FVector(Fx0, Fy1, Z));
        Fence(FVector(Fx0, Fy1, Z), FVector(Fx1, Fy1, Z));
        Fence(FVector(Fx0, Fy0, Z), FVector(Fx1, Fy0, Z));
        // the gate, swung open against the fence
        Fence(FVector(Fx0, 4500.f, Z), FVector(Fx0 + 380.f, 4300.f, Z));
        const FColor Pipe = K(KStone, .55f, .54f, .5f);
        for (int32 I = 0; I < 5; ++I)
        {
            const float Py = 7600.f + (I % 3) * 130.f + (I >= 3 ? 65.f : 0.f), Pz = Z + 60.f + (I >= 3 ? 112.f : 0.f);
            const FVector A(22000.f, Py, Pz), B(23200.f, Py, Pz);
            const int32 Segs = 12;
            for (int32 J = 0; J < Segs; ++J)
            {
                const float T0 = 2.f * PI * J / Segs, T1 = 2.f * PI * (J + 1) / Segs;
                const FVector O0(0, FMath::Cos(T0) * 60.f, FMath::Sin(T0) * 60.f), O1(0, FMath::Cos(T1) * 60.f, FMath::Sin(T1) * 60.f);
                S.Face(A + O0, B + O0, B + O1, A + O1, ((O0 + O1) * .5f).GetSafeNormal(), Pipe);
            }
            S.Face(A + FVector(0, -60, -60), A + FVector(0, 60, -60), A + FVector(0, 60, 60), A + FVector(0, -60, 60), FVector(-1, 0, 0), K(KPaint, .03f, .03f, .03f));
        }
        Block(S, FVector(24400.f, 7300.f, Z), FVector(25200.f, 8600.f, Z + 280.f), K(KPaint, .55f, .45f, .12f));   // the site hut
        Block(S, FVector(24380.f, 7280.f, Z + 280.f), FVector(25220.f, 8620.f, Z + 300.f), Iron);
        Block(S, FVector(24396.f, 7800.f, Z), FVector(24400.f, 7900.f, Z + 210.f), K(KPaint, .1f, .1f, .1f));
        Block(S, FVector(22100.f, 2000.f, Z), FVector(22700.f, 2300.f, Z + 150.f), K(KMetal, .5f, .28f, .06f));   // the skip
        AddLamp(FVector(23600.f, 5800.f, 500.f), 300.f, 1800.f, false);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_PROPS posts=%d lamps=%d"), Posts, Lamps.Num());
}

void ACitySetting::SetRain(float Strength)
{
    RainK = Strength;
    if (RainSound) RainSound->SetVolumeMultiplier(.55f * FMath::Clamp(Strength, 0.f, 1.f));
}

void ACitySetting::SetStreetVisible(bool bShow)
{
    if (Fog) Fog->SetVisibility(bShow);
    if (Rain) Rain->SetVisibility(bShow);
    if (RainSound) { if (bShow && !RainSound->IsPlaying()) RainSound->Play(); else if (!bShow) RainSound->Stop(); }
}

void ACitySetting::TickRain(float Dt)
{
    if (!Rain || Drops.Num() == 0) return;
    FVector Eye = GetActorLocation();
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) if (PC->PlayerCameraManager) Eye = PC->PlayerCameraManager->GetCameraLocation();
    const FVector Wind(90.f, 40.f, 0.f);
    const float Ground = static_cast<float>(GetActorLocation().Z);
    TArray<FTransform> Xf; Xf.SetNum(Drops.Num());
    int32 Shown = 0;
    for (int32 I = 0; I < Drops.Num(); ++I)
    {
        FDrop& D = Drops[I];
        D.P += (FVector(0, 0, -D.Speed) + Wind) * Dt;
        FVector Rel = D.P - Eye;
        // kept in a box round the eye: wrapped across it, and back to the top when under the ground or the box
        for (int32 Ax = 0; Ax < 2; ++Ax) { if (Rel[Ax] > 1600.f) D.P[Ax] -= 3200.f; else if (Rel[Ax] < -1600.f) D.P[Ax] += 3200.f; }
        if (D.P.Z < FMath::Max(Ground, static_cast<float>(Eye.Z) - 900.f) || D.P.Z > Eye.Z + 2200.f) D.P = FVector(D.P.X, D.P.Y, Eye.Z + Rand.FRandRange(500.f, 1800.f));
        Rel = D.P - Eye;
        if (RainK <= 0.01f || Rel.SizeSquared() > 2300.f * 2300.f || Rel.SizeSquared() < 160.f * 160.f) { Xf[I] = FTransform(FQuat::Identity, D.P, FVector::ZeroVector); continue; }
        // a streak along its fall, facing the eye about that line
        const FVector Along = (FVector(0, 0, -D.Speed) + Wind).GetSafeNormal();
        FVector Side = FVector::CrossProduct(Along, Rel).GetSafeNormal(); if (Side.IsNearlyZero()) Side = FVector::RightVector;
        const FVector Nn = FVector::CrossProduct(Side, Along);
        // the Plane is 100 cm square in X/Y, its normal Z: X across the streak, Y along it
        const FMatrix M(Side, Along, Nn, FVector::ZeroVector);
        const float Wd = FMath::Lerp(.8f, 2.6f, FMath::Clamp(static_cast<float>(Rel.Size()) / 1600.f, 0.f, 1.f));
        Xf[I] = FTransform(M.ToQuat(), D.P, FVector(Wd / 100.f, D.Len / 100.f, 1.f));
        ++Shown;
    }
    Rain->BatchUpdateInstancesTransforms(0, Xf, true, true, true);
    RainDrops = Shown;
    // (2026-12-09) Down the sewer shaft the rain is heard from above, muffled.
    if (RainSound)
    {
        const float Under = FMath::Clamp((Ground - static_cast<float>(Eye.Z) - 150.f) / 400.f, 0.f, 1.f);
        // (2026-12-10, the user: no rain sound inside the sewer) gone by 4 m down
        RainSound->SetVolumeMultiplier(FMath::Max(.001f, .55f * FMath::Clamp(RainK, 0.f, 1.f) * (1.f - Under) * (InCityManhole(Eye, false) ? 0.f : 1.f)));   // (2026-12-13: nor in the manhole's chamber, under the day's street)
    }
}

void ACitySetting::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    TickRain(FMath::Min(DeltaSeconds, .1f));
    TickTrain(FMath::Min(DeltaSeconds, .1f));
    TickSludge(FMath::Min(DeltaSeconds, .1f));
    TickSteam(FMath::Min(DeltaSeconds, .1f));
    TickSewerRun(FMath::Min(DeltaSeconds, .1f));
    TickCraneLeap(FMath::Min(DeltaSeconds, .1f));
    TickDay(FMath::Min(DeltaSeconds, .1f));
    TickLifts(FMath::Min(DeltaSeconds, .1f));
    TickCrumbles(FMath::Min(DeltaSeconds, .1f));
}

// (2026-12-09, CITY.md traffic: "they enter and leave out of sight at the street's ends") The highway runs into a tunnel at
// each end, under a building across it: the mouth TunnelLen inside the street's end, the dark bore beyond it closed by a back
// wall TunnelBack past the end (over the Astral break). Sodium strips along its roof; the building's face over the mouth has
// windows, a concrete portal band and a cornice. The east walk ends against it.
void ACitySetting::BuildTunnels(FMapSurf& S)
{
    const FColor Conc = K(KStone, .46f, .46f, .44f), Soot = K(KRender, .16f, .155f, .15f), Sodium = K(KGlow, 1.f, .52f, .16f);
    const FColor Win = K(KWindow, .5f, .48f, .45f), Band = K(KPaint, .55f, .42f, .12f);
    constexpr float Roof = 600.f, Top = 2800.f, X0 = HwyX0 - 60.f, X1 = YardX0;
    for (const int32 End : {0, 1})
    {
        const float Sg = End == 0 ? 1.f : -1.f;                             // into the city
        const float Back = End == 0 ? EndS - TunnelBack : EndN + TunnelBack;
        const float Mouth = End == 0 ? EndS + TunnelLen : EndN - TunnelLen;
        const float Ya = FMath::Min(Back, Mouth), Yb = FMath::Max(Back, Mouth);
        // the bore's road and medians beyond the street's end (over the break), the back wall
        const float Ra = End == 0 ? Back : EndN, Rb = End == 0 ? EndS : Back;
        Block(S, FVector(HwyX0, Ra, -60.f), FVector(HwyX1, Rb, 0.f), Asphalt);
        for (const FCityRect& M : Medians) Block(S, FVector(M.X0, Ra, -60.f), FVector(M.X1, Rb, CurbH), CurbStone);
        Block(S, FVector(X0, End == 0 ? Back - 60.f : Back, -60.f), FVector(X1, End == 0 ? Back : Back + 60.f, Top), Soot);
        // its sides and roof (sooted inside), the mass of the building over it
        Block(S, FVector(X0, Ya, -60.f), FVector(HwyX0, Yb, Roof), Soot);
        Block(S, FVector(HwyX1, Ya, -60.f), FVector(X1, Yb, Roof), Soot);
        Block(S, FVector(X0, Ya, Roof - 40.f), FVector(X1, Yb, Roof), Soot);
        Block(S, FVector(X0, Ya, Roof), FVector(X1, Yb, Top), Conc);
        // the face over the mouth: the portal band, windows above it, a cornice; windows on its yard side too
        const float Fy = Mouth + Sg * 2.f;
        Block(S, FVector(X0, FMath::Min(Mouth, Mouth + Sg * 40.f), Roof - 90.f), FVector(X1, FMath::Max(Mouth, Mouth + Sg * 40.f), Roof + 160.f), Conc);
        Block(S, FVector(X0, FMath::Min(Mouth, Mouth + Sg * 42.f), Roof + 40.f), FVector(X1, FMath::Max(Mouth, Mouth + Sg * 42.f), Roof + 70.f), Band);
        S.Face(FVector(X0, Fy, Roof + 260.f), FVector(X1, Fy, Roof + 260.f), FVector(X1, Fy, Top - 120.f), FVector(X0, Fy, Top - 120.f), FVector(0, Sg, 0), Win, 350.f);
        S.Face(FVector(X1 + 2.f, Ya, Roof + 260.f), FVector(X1 + 2.f, Yb, Roof + 260.f), FVector(X1 + 2.f, Yb, Top - 120.f), FVector(X1 + 2.f, Ya, Top - 120.f), FVector(1, 0, 0), Win, 350.f);
        Block(S, FVector(X0 - 20.f, Ya - 20.f, Top), FVector(X1 + 20.f, Yb + 20.f, Top + 50.f), CurbStone);
        // the posts between the bores at the medians, and the sodium strips down each carriageway
        for (const FCityRect& M : Medians) Block(S, FVector(M.X0, FMath::Min(Mouth, Mouth - Sg * 60.f), CurbH), FVector(M.X1, FMath::Max(Mouth, Mouth - Sg * 60.f), Roof), Conc);
        for (const float Cx : {(HwyX0 + 18450.f) * .5f, (18750.f + 19800.f) * .5f, (20100.f + HwyX1) * .5f})
            for (float Y = Ya + 150.f; Y < Yb - 150.f; Y += 450.f)
                Block(S, FVector(Cx - 8.f, Y, Roof - 48.f), FVector(Cx + 8.f, Y + 160.f, Roof - 40.f), Sodium);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TUNNELS mouths=2"));
}

FVector ACitySetting::SewerShaftTop() { return FVector((Shaft.X0 + Shaft.X1) * .5f, (Shaft.Y0 + Shaft.Y1) * .5f, PitFloor); }
float ACitySetting::SewerShaftBottom() { return ShaftBottom; }
