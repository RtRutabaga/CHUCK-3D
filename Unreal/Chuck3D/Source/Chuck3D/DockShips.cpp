// The ships that come and go off the harbour's mouth at midday (DockShips.h).
#include "DockShips.h"
#include "DockVista.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace
{
    constexpr float SeaZ = -62.f;
    // in from the open sea, up the bay past the fortress's rock (7600, -17500), round off the mouth, and out on its other side
    const FVector2D Marks[] = {{24000, -128000}, {21500, -95000}, {18500, -62000}, {15800, -38000}, {13900, -24000}, {12300, -16000}, {10900, -11200}, {9700, -8600}, {7900, -7000},
        {5900, -7300}, {4800, -9100}, {4100, -12200}, {2500, -17000}, {300, -25000}, {-700, -40000}, {-300, -62000}, {1500, -95000}, {4000, -128000}};
    const FVector2D Mouth(7000.f, -8000.f);
    constexpr float FadeFrom = 88000.f, FadeTo = 116000.f;   // from the mouth: where the haze begins to take her, and where she is gone
    constexpr float Between = 9.f;                            // s of empty water between two ships
    TWeakObjectPtr<ADockShips> GShips;
    float Smooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }
}

ADockShips::ADockShips()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); RootComponent->SetMobility(EComponentMobility::Movable);
    Hull = CreateDefaultSubobject<USceneComponent>(TEXT("Hull")); Hull->SetupAttachment(RootComponent);
}

ADockShips* ADockShips::Get(const UWorld* World) { return GShips.IsValid() && GShips->GetWorld() == World ? GShips.Get() : nullptr; }
int32 ADockShips::Shown() const { int32 N = 0; for (const FCraft& C : Craft) for (const auto* P : C.Parts) if (P->IsVisible()) { ++N; break; } return N; }

ADockShips* ADockShips::Open(UWorld* World)
{
    FActorSpawnParameters P; P.Name = TEXT("DockShips"); P.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested;
    auto* A = World->SpawnActor<ADockShips>(FVector::ZeroVector, FRotator::ZeroRotator, P); GShips = A;
    // the course, a point every 3 m or so
    const int32 N = UE_ARRAY_COUNT(Marks);
    for (int32 I = 0; I + 1 < N; ++I)
    {
        const FVector2D P0 = Marks[FMath::Max(I - 1, 0)], P1 = Marks[I], P2 = Marks[I + 1], P3 = Marks[FMath::Min(I + 2, N - 1)]; const int32 Steps = FMath::Max(2, FMath::CeilToInt(FVector2D::Distance(P1, P2) / 300.));
        // (centripetal: no overshoot where long legs meet short ones)
        const double T1 = FMath::Pow(FMath::Max(1., FVector2D::Distance(P0, P1)), .5), T2 = T1 + FMath::Sqrt(FVector2D::Distance(P1, P2)), T3 = T2 + FMath::Pow(FMath::Max(1., FVector2D::Distance(P2, P3)), .5);
        for (int32 K = I ? 1 : 0; K <= Steps; ++K)
        {
            const double T = FMath::Lerp(T1, T2, double(K) / Steps);
            const FVector2D A1 = P0 * ((T1 - T) / T1) + P1 * (T / T1), A2 = P1 * ((T2 - T) / (T2 - T1)) + P2 * ((T - T1) / (T2 - T1)), A3 = P2 * ((T3 - T) / (T3 - T2)) + P3 * ((T - T2) / (T3 - T2));
            const FVector2D B1 = A1 * ((T2 - T) / T2) + A2 * (T / T2), B2 = A2 * ((T3 - T) / (T3 - T1)) + A3 * ((T - T1) / (T3 - T1)), C = B1 * ((T2 - T) / (T2 - T1)) + B2 * ((T - T1) / (T2 - T1));
            A->Along.Add(A->Way.Num() ? A->Along.Last() + float(FVector2D::Distance(A->Way.Last(), C)) : 0.f); A->Way.Add(C);
        }
    }
    for (const TCHAR* Name : {TEXT("Pinnace"), TEXT("Large"), TEXT("Medium")})
    {
        FCraft C; C.Name = Name; auto* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/Waterdeep/Kit/SM_WdSail%s.SM_WdSail%s"), Name, Name));
        if (!M) { UE_LOG(LogTemp, Error, TEXT("CHUCK_SHIPS_MISSING %s"), Name); continue; }
        const FBox B = M->GetBoundingBox(); C.Length = B.GetSize().X; C.Draft = C.Length * .095f;
        auto* S = NewObject<UStaticMeshComponent>(A, C.Name); S->SetupAttachment(A->Hull); S->SetStaticMesh(M); S->SetRelativeLocation(FVector(0, 0, -B.Min.Z - C.Draft));
        S->SetCollisionEnabled(ECollisionEnabled::NoCollision); S->SetVisibility(false); S->bNeverDistanceCull = true; S->RegisterComponent(); C.Parts.Add(S); A->Craft.Add(C);
    }
    // what she leaves on the water: foam at her sides, two long arms of it spreading behind and the smoothed water between
    A->Wake = NewObject<UProceduralMeshComponent>(A, TEXT("Wake")); A->Wake->SetupAttachment(A->RootComponent); A->Wake->SetCollisionEnabled(ECollisionEnabled::NoCollision); A->Wake->SetCastShadow(false); A->Wake->RegisterComponent();
    {
        TArray<FVector> V, Nn; TArray<int32> T; TArray<FVector2D> UV; constexpr int32 Rows = 40, Cols = 12;
        for (int32 R = 0; R <= Rows; ++R) for (int32 K = 0; K <= Cols; ++K)
        {   // X from her stem at the water (the bowsprit reaches on to .5) back three of her lengths; half as wide as it is far behind
            const float U = float(R) / Rows, X = .27f - U * 2.8f, W = .13f + .32f * FMath::Pow(U, .85f), S = float(K) / Cols * 2.f - 1.f;
            V.Add(FVector(X, S * W, 0)); Nn.Add(FVector::UpVector); UV.Add(FVector2D(U, S * .5f + .5f));
        }
        for (int32 R = 0; R < Rows; ++R) for (int32 K = 0; K < Cols; ++K) { const int32 I = R * (Cols + 1) + K, J = I + Cols + 1; T.Append({I, I + 1, J, I + 1, J + 1, J, I, J, I + 1, I + 1, J, J + 1}); }
        A->Wake->CreateMeshSection(0, V, T, Nn, UV, TArray<FColor>(), TArray<FProcMeshTangent>(), false);
        A->Wake->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Waterdeep/M_WdWake.M_WdWake")));
    }
    if (!A->Craft.Num()) return A;
    // the first is already on her way in, in sight past the fortress
    float Start = .42f; int32 First = 0; FParse::Value(FCommandLine::Get(), TEXT("ChuckShipAt="), Start); FParse::Value(FCommandLine::Get(), TEXT("ChuckShip="), First);
    A->PutAt(First, Start);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SHIPS_OPEN craft=%d course_m=%.0f"), A->Craft.Num(), A->Along.Last() / 100.f);
    return A;
}

FVector2D ADockShips::Point(float S) const
{
    S = FMath::Clamp(S, 0.f, Along.Last()); const int32 I = FMath::Clamp(Algo::UpperBound(Along, S), 1, Along.Num() - 1);
    return FMath::Lerp(Way[I - 1], Way[I], double((S - Along[I - 1]) / FMath::Max(1.f, Along[I] - Along[I - 1])));
}

float ADockShips::Pace(const FVector2D& P) const { return FMath::Lerp(190.f, 2300.f, FMath::Pow(Smooth(9000.f, 110000.f, float(FVector2D::Distance(P, Mouth))), .9f)); }

void ADockShips::Show(int32 Which) { for (int32 I = 0; I < Craft.Num(); ++I) for (auto* P : Craft[I].Parts) P->SetVisibility(I == Which); if (Wake) Wake->SetVisibility(Which >= 0); }

void ADockShips::PutAt(int32 Which, float Share)
{
    Now = FMath::Clamp(Which, 0, Craft.Num() - 1); At = FMath::Clamp(Share, 0.f, 1.f) * Along.Last(); Gap = 0.f; Show(Now);
    Yaw = FRotator(0, FMath::RadiansToDegrees(FMath::Atan2((Point(At + 400) - Point(At - 400)).Y, (Point(At + 400) - Point(At - 400)).X)), 0).Yaw; Place(0.f);
}

void ADockShips::Place(float Dt)
{
    // her keel follows the course fore and aft: her heading is the line between where her bow and her stern are on it
    const FCraft& C = Craft[Now]; const float H = C.Length * .33f; const FVector2D P = Point(At), D = (Point(At + H) - Point(At - H)).GetSafeNormal();
    const float Want = float(FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X))), Turn = Dt > 0.f ? FMath::FindDeltaAngleDegrees(Yaw, Want) / Dt : 0.f; Yaw = Want;
    // a breeze on her side, more as she turns; the swell under her
    Heel = Dt > 0.f ? FMath::FInterpTo(Heel, 1.6f + FMath::Clamp(Turn * .9f, -2.6f, 2.6f), Dt, .35f) : 1.6f;
    const float Bob = 9.f * FMath::Sin(Clock * .62f) + 5.f * FMath::Sin(Clock * .97f + 1.3f), Pitch = .75f * FMath::Sin(Clock * .55f + .7f), Roll = Heel + 1.1f * FMath::Sin(Clock * .43f);
    SetActorLocationAndRotation(FVector(P, SeaZ), FRotator(0, Yaw, 0)); Hull->SetRelativeLocationAndRotation(FVector(0, 0, Bob), FRotator(Pitch, 0, Roll));
    const float Seen = 1.f - Smooth(FadeFrom, FadeTo, float(FVector2D::Distance(P, Mouth)));
    for (auto* S : C.Parts) S->SetCustomPrimitiveDataFloat(0, Seen);
    if (Wake) { Wake->SetRelativeLocation(FVector(0, 0, 16.f)); Wake->SetRelativeScale3D(FVector(C.Length, C.Length, 1.f)); Wake->SetCustomPrimitiveDataFloat(0, Seen * FMath::Clamp(.55f + (Pace(P) - 190.f) / 1500.f, 0.f, 1.f)); }
}

void ADockShips::Tick(float Dt)
{
    Super::Tick(Dt); if (!Craft.Num()) return; Dt = FMath::Min(Dt, .1f); Clock += Dt;
    if (Gap > 0.f) { if ((Gap -= Dt) > 0.f) return; PutAt((Now + 1) % Craft.Num(), 0.f); UE_LOG(LogTemp, Display, TEXT("CHUCK_SHIPS_NEXT %s"), *Craft[Now].Name.ToString()); }
    At += Pace(Point(At)) * Dt;
    if (At >= Along.Last()) { Show(-1); Gap = Between; return; }
    Place(Dt);
}

bool ADockShips::Check() const
{
    float Shallow = -1e9f, North = -1e9f, Lights = 1e9f, Seconds = 0.f, Sharpest = 0.f;
    for (int32 I = 1; I < Way.Num(); ++I)
    {
        const FVector2D& P = Way[I]; Seconds += (Along[I] - Along[I - 1]) / Pace(P); North = FMath::Max(North, float(P.Y));
        if (P.Y > -40000.) for (const FVector2D& O : {FVector2D(0, 0), FVector2D(900, 0), FVector2D(-900, 0), FVector2D(0, 900), FVector2D(0, -900)}) Shallow = FMath::Max(Shallow, DockVistaGround(P.X + O.X, P.Y + O.Y));
        for (const FVector2D& L : {FVector2D(4700, -4300), FVector2D(2350, -10300)}) Lights = FMath::Min(Lights, float(FVector2D::Distance(P, L)));
        if (I + 1 < Way.Num()) Sharpest = FMath::Max(Sharpest, float(FMath::Abs(FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector2D::DotProduct((P - Way[I - 1]).GetSafeNormal(), (Way[I + 1] - P).GetSafeNormal()), -1., 1.))))) / FMath::Max(1.f, Along[I] - Along[I - 1]) * 100.f);
    }
    const bool bOk = Craft.Num() == 3 && Shown() <= 1 && Shallow < SeaZ - 40.f && North < -6200.f && Lights > 1200.f && Sharpest < 4.5f && Wake && Wake->GetMaterial(0);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_SHIPS_CHECK ok=%d craft=%d shown=%d now=%s at=%s shallowest=%.0f north=%.0f lights=%.0f sharpest_deg_per_m=%.1f round_s=%.0f"), bOk, Craft.Num(), Shown(), Craft.Num() ? *Craft[Now].Name.ToString() : TEXT("-"),
        *GetActorLocation().ToCompactString(), Shallow, North, Lights, Sharpest, Seconds);
    return bOk;
}
