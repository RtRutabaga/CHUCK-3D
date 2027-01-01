#include "CitySetting.h"
#include "FeyMesh.h"
#include "DockNPC.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "Materials/MaterialInstanceDynamic.h"

// The night city's people (Claude, 2026-12-09; docs/regions/CITY.md "People", building order 4; the 2D game's PHASE-11.md
// "Night-City NPCs" and data/dialogue/city.json).
//
// Businessmen (the Phlegethos commuter's kit in other suits and ties) and businesswomen (their own kit) stand on the
// sidewalks, every one with the 2D game's line "Ah! A rat!". No umbrellas. The one homeless man sits on cardboard against a
// building on the jazz street with bottles round him; he does not walk. His first line is "Hey there buddy!"; after that,
// "The street runs out a few blocks on. Only way on from there is down, buddy." (the 2D game's repeat, pointing at the sewer).
// Walking businesspeople wait for a walk clip (none of the motion-capture takes on disk is an ordinary walk).
using namespace City;

namespace
{
    struct FPerson { EDockHuman Kind; FVector2D At; float Yaw; int32 Look; };
    // (local, on the sidewalks; Yaw the way they face)
    const FPerson People[] = {
        {EDockHuman::Businessman, FVector2D(3200.f, 950.f), -90.f, 0},            // N1, the far side, across from where he lands
        {EDockHuman::BusinesswomanCaucasian, FVector2D(-4200.f, -950.f), 90.f, 1},         // N1 toward its west end
        {EDockHuman::BusinessmanAsian, FVector2D(2600.f, N2Y - 950.f), 90.f, 2},       // the jazz street
        {EDockHuman::Businesswoman, FVector2D(5600.f, N2Y + 950.f), -90.f, 3},
        {EDockHuman::Businessman, FVector2D(N4X + 950.f, 2300.f), 180.f, 1},      // the shop street
        {EDockHuman::BusinesswomanCaucasian, FVector2D(N4X - 950.f, 7300.f), 0.f, 0},
        {EDockHuman::BusinessmanAsian, FVector2D(N4X + 950.f, 12600.f), 180.f, 3},
        {EDockHuman::Businesswoman, FVector2D(16450.f, 3400.f), 0.f, 2},          // at the highway, waiting to cross
    };
    const FVector2D HomelessAt(3800.f, N2Y + WalkOut - 42.f);   // his back to the building on the jazz street's north side
    // (2026-12-12, CITY.md building order 5) the day city's: on D1's sidewalks, round the plaza, in D4's lane (day-local)
    const FPerson DayPeople[] = {
        {EDockHuman::BusinessmanAsian, FVector2D(-3200.f, -1250.f), 90.f, 0},
        {EDockHuman::Businesswoman, FVector2D(2600.f, 1250.f), -90.f, 1},
        {EDockHuman::BusinesswomanCaucasian, FVector2D(-8800.f, 1300.f), -90.f, 2},
        {EDockHuman::Businessman, FVector2D(5200.f, -1300.f), 90.f, 3},
        {EDockHuman::BusinessmanAsian, FVector2D(-1500.f, 10000.f), 60.f, 4},
        {EDockHuman::BusinesswomanCaucasian, FVector2D(1700.f, 12600.f), -120.f, 5},
        {EDockHuman::Businesswoman, FVector2D(-2200.f, 12300.f), -30.f, 0},
        {EDockHuman::Businessman, FVector2D(10500.f, 11300.f), 0.f, 2},
    };
    // Suits (coat and trousers), ties and blouses.
    const FLinearColor Suits[] = {{.03f, .031f, .034f}, {.02f, .028f, .052f}, {.058f, .044f, .03f}, {.11f, .11f, .115f}, {.015f, .015f, .017f}, {.075f, .02f, .03f}};
    const FLinearColor Ties[] = {{.045f, .012f, .016f}, {.012f, .02f, .06f}, {.02f, .045f, .025f}, {.09f, .06f, .015f}};
    const FLinearColor Blouses[] = {{.66f, .62f, .54f}, {.72f, .72f, .7f}, {.45f, .52f, .62f}};
    FColor KS(int32 Kind, float R, float G, float B)   // M_CityStreet's surfaces (CitySetting.cpp's K)
    {
        return FColor(uint8(R * 255.f + .5f), uint8(G * 255.f + .5f), uint8(B * 255.f + .5f), uint8(12 + 25 * Kind));
    }
}

void ACitySetting::BuildPeople()
{
    UWorld* World = GetWorld();
    FCollisionQueryParams Q(TEXT("CityPeople"), false);   // (not ignoring the city: it is the ground)
    // Where someone can stand near At: the sidewalk under him, and room for him (lamps, bins and ladders are in the way).
    auto Place = [&](const FVector2D& At, const FVector2D& Along, FVector& Feet) -> bool
    {
        for (const float Off : {0.f, 120.f, -120.f, 240.f, -240.f, 360.f, -360.f})
        {
            const FVector2D P = At + Along * Off;
            FHitResult Hit;
            if (!World->LineTraceSingleByChannel(Hit, CityWorld(FVector(P, 400.f)), CityWorld(FVector(P, -200.f)), ECC_Visibility, Q)) continue;
            const FVector Ground = Hit.ImpactPoint;
            if (World->OverlapAnyTestByChannel(Ground + FVector(0, 0, 125.f), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeCapsule(40.f, 80.f), Q)) continue;
            Feet = Ground; return true;
        }
        return false;
    };
    FRandomStream R(1209);
    int32 Men = 0, Women = 0, DayFolk = 0;
    TArray<FPerson> Everyone(People, UE_ARRAY_COUNT(People));
    for (FPerson P : DayPeople) { P.At += FVector2D(DayAt.X, DayAt.Y); Everyone.Add(P); }
    for (const FPerson& P : Everyone)
    {
        const FVector2D Along = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(P.Yaw))) > .5f ? FVector2D(1, 0) : FVector2D(0, 1);
        FVector Feet;
        if (!Place(P.At, Along, Feet)) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_CITY_PERSON_NO_ROOM at=%s"), *P.At.ToString()); continue; }
        ADockNPC* N = ADockNPC::SpawnHuman(World, P.Kind, Feet, P.Yaw + R.FRandRange(-12.f, 12.f));
        if (!N) continue;
        const bool bMan = P.Kind == EDockHuman::Businessman || P.Kind == EDockHuman::BusinessmanAsian;
        N->DisplayName = bMan ? TEXT("Businessman") : TEXT("Businesswoman");
        N->Lines = {TEXT("Ah! A rat!")}; { static const TCHAR* const Voices[2][3] = {{TEXT("CityWoman1"), TEXT("CityWoman2"), TEXT("CityWoman3")}, {TEXT("CityMan1"), TEXT("CityMan2"), TEXT("CityMan3")}}; N->SetupVoice(Voices[bMan][(bMan ? Men : Women) % 3]); }   // (2026-12-31: the user's recordings)
        N->Tags.Add(TEXT("CityPerson"));
        // a suit of their own
        const FLinearColor& Suit = Suits[(Men + Women * 2 + P.Look) % UE_ARRAY_COUNT(Suits)];
        N->TintSlot(TEXT("Coat"), Suit); N->TintSlot(TEXT("Trousers"), Suit);
        if (bMan) N->TintSlot(TEXT("Tie"), Ties[(Men + P.Look) % UE_ARRAY_COUNT(Ties)]);
        else N->TintSlot(TEXT("Shirt"), Blouses[(Women + P.Look) % UE_ARRAY_COUNT(Blouses)]);
        (bMan ? Men : Women)++;
        DayFolk += P.At.X < DayAt.X * .5f;
        CityNPCs.Add(N);
    }
    // The homeless man, his cardboard and his bottles.
    int32 Homeless = 0, Bottles = 0;
    {
        FHitResult Hit;
        const bool bGround = World->LineTraceSingleByChannel(Hit, CityWorld(FVector(HomelessAt, 400.f)), CityWorld(FVector(HomelessAt, -200.f)), ECC_Visibility, Q);
        const FVector Feet = bGround ? Hit.ImpactPoint : CityWorld(FVector(HomelessAt, CurbH));
        const float Z = static_cast<float>(CityLocal(Feet).Z);
        FMapSurf S;
        // the cardboard under him, a little crumpled at its edge
        const FColor Card = KS(8, .52f, .38f, .22f);
        S.Box(FVector(HomelessAt.X + 10.f, HomelessAt.Y - 35.f, Z + 1.f), FVector(55.f, 48.f, 1.f), 6.f, Card);
        S.Box(FVector(HomelessAt.X + 70.f, HomelessAt.Y - 60.f, Z + 1.5f), FVector(30.f, 22.f, 1.5f), 21.f, Card);
        // bottles: green and brown glass, some standing, some on their sides
        const FColor Glass[] = {KS(4, .05f, .16f, .07f), KS(4, .16f, .08f, .03f), KS(4, .1f, .12f, .1f)};
        const FVector2D BottleAt[] = {{-55.f, -20.f}, {-62.f, -45.f}, {-40.f, -70.f}, {70.f, -15.f}, {84.f, -38.f}, {58.f, -95.f}, {-75.f, -95.f}};
        for (int32 I = 0; I < UE_ARRAY_COUNT(BottleAt); ++I)
        {
            const FVector Base(HomelessAt.X + BottleAt[I].X, HomelessAt.Y + BottleAt[I].Y, Z);
            const FColor& G = Glass[I % 3];
            if (I == 2 || I == 5)   // lying down
            {
                const float Yaw = R.FRandRange(0.f, 360.f);
                S.Box(Base + FVector(0, 0, 3.8f), FVector(11.f, 3.6f, 3.6f), Yaw, G);
                const FVector Dir = FQuat(FRotator(0, Yaw, 0)).RotateVector(FVector::ForwardVector);
                S.Box(Base + Dir * 14.f + FVector(0, 0, 3.8f), FVector(4.f, 1.4f, 1.4f), Yaw, G);
            }
            else
            {
                const FVector2D Prof[] = {{0.f, 30.f}, {1.4f, 30.f}, {1.4f, 23.f}, {3.7f, 18.f}, {3.7f, 0.f}, {0.f, 0.f}};
                S.Lathe(Base, Prof, 10, G);
            }
            ++Bottles;
        }
        if (UProceduralMeshComponent* Mesh = Emit(TEXT("CityHomelessProps"), S, StreetMid ? static_cast<UMaterialInterface*>(StreetMid) : Street, false, true)) Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if (ADockNPC* N = ADockNPC::SpawnHuman(World, EDockHuman::HomelessMan, Feet, -90.f))
        {
            N->DisplayName = TEXT("Homeless man");
            N->Lines = {TEXT("Hey there buddy!")};
            N->LaterLines = {TEXT("The street runs out a few blocks on. Only way on from there is down, buddy.")};
            N->Tags.Add(TEXT("CityHomeless"));
            N->SitOnGround(3.f, CityWorld(FVector(HomelessAt.X, N2Y, 100.f)));
            CityNPCs.Add(N); ++Homeless;
        }
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_PEOPLE businessmen=%d businesswomen=%d homeless=%d bottles=%d day=%d"), Men, Women, Homeless, Bottles, DayFolk);
}
