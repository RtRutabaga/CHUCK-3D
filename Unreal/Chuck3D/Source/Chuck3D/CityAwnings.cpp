#include "CityAwnings.h"
#include "ChuckSfx.h"
#include "CitySetting.h"
#include "ChuckCharacter.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace
{
    constexpr float SagTime = .14f;      // down to the deepest sag
    constexpr float RingTime = 1.6f;     // the wobble after
    constexpr float SagWidth = 70.f;     // cm, the dent round where he landed
}

ACityAwnings::ACityAwnings()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;   // (after his move this frame: where he crossed is known)
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    static ConstructorHelpers::FObjectFinder<USoundBase> Flap(TEXT("/Game/Art/Audio/SFX/SFX_StormFlap_00.SFX_StormFlap_00"));
    if (Flap.Succeeded()) Thumps.Add(Flap.Object);
}

int32 ACityAwnings::Add(const FVector& A0, const FVector& A1, const FVector& B0, const FVector& B1, const FColor& Col, EKind Kind, int32 Step)
{
    FAwning A;
    A.A0 = A0; A.U = A1 - A0; A.V = ((B0 - A0) + (B1 - A1)) * .5f;
    A.Col = Col; A.Kind = Kind; A.Step = Step;
    A.Mesh = NewObject<UProceduralMeshComponent>(this);
    A.Mesh->SetupAttachment(RootComponent);
    A.Mesh->RegisterComponent();
    A.Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    A.Mesh->bUseAsyncCooking = false;
    A.Mesh->SetCastShadow(true);
    Meshes.Add(A.Mesh);
    Shape(A, 0.f);
    if (Material) A.Mesh->SetMaterial(0, Material);
    Triangles += NU * NV * 4;
    return Awnings.Add(A);
}

float ACityAwnings::Sag(const FAwning& A, float Uu, float Vv, float Now) const
{
    if (A.Amp <= 0.f) return 0.f;
    const float T = Now - A.HitAt;
    if (T < 0.f || T > SagTime + RingTime) return 0.f;
    // Down to the deepest sag, then back up past flat and ringing down (a damped spring).
    const float D = T < SagTime ? FMath::Sin(HALF_PI * T / SagTime)
                                : FMath::Cos(2.f * PI * 2.4f * (T - SagTime)) * FMath::Exp(-3.2f * (T - SagTime));
    const float Lu = A.U.Size(), Lv = A.V.Size();
    const float Du = (Uu - A.HitU) * Lu, Dv = (Vv - A.HitV) * Lv;
    const float Dent = FMath::Exp(-(Du * Du + Dv * Dv) / (2.f * SagWidth * SagWidth));
    const float Whole = .35f;   // (the whole sheet gives a little, the dent most)
    // Held at its edges (the wall rail and the front bar; the sides less): nothing moves there.
    // (sin(pi) comes out a hair below nothing, and a power of that is not a number: the whole sheet went with it; 2027-01-01)
    const float Edge = FMath::Max(0.f, FMath::Sin(PI * Vv)) * FMath::Pow(FMath::Max(0.f, FMath::Sin(PI * Uu)), .4f);
    return -A.Amp * D * Edge * (Whole + (1.f - Whole) * Dent);
}

void ACityAwnings::Shape(FAwning& A, float Now) const
{
    // The sheet as a grid, both sides (its top, and its underside seen from the sidewalk).
    TArray<FVector> V; TArray<int32> T; TArray<FVector> N; TArray<FVector2D> UV; TArray<FColor> C; TArray<FProcMeshTangent> Tan;
    const int32 Side = (NU + 1) * (NV + 1);
    V.SetNumUninitialized(Side * 2); N.SetNumUninitialized(Side * 2); UV.SetNumUninitialized(Side * 2);
    C.Init(A.Col, Side * 2); Tan.Init(FProcMeshTangent(A.U.GetSafeNormal(), false), Side * 2);
    FVector Up = FVector::CrossProduct(A.U, A.V).GetSafeNormal();
    if (Up.Z < 0) Up = -Up;
    TArray<float> Z; Z.SetNumUninitialized(Side);
    for (int32 j = 0; j <= NV; ++j)
        for (int32 i = 0; i <= NU; ++i)
            Z[j * (NU + 1) + i] = Sag(A, float(i) / NU, float(j) / NV, Now);
    const float Lu = A.U.Size(), Lv = A.V.Size();
    for (int32 j = 0; j <= NV; ++j)
        for (int32 i = 0; i <= NU; ++i)
        {
            const int32 k = j * (NU + 1) + i;
            const float Uu = float(i) / NU, Vv = float(j) / NV;
            const FVector P = A.At(Uu, Vv) + FVector(0, 0, Z[k]);
            // the normal from the sag's slope across the grid
            const float Zu = Z[j * (NU + 1) + FMath::Min(i + 1, NU)] - Z[j * (NU + 1) + FMath::Max(i - 1, 0)];
            const float Zv = Z[FMath::Min(j + 1, NV) * (NU + 1) + i] - Z[FMath::Max(j - 1, 0) * (NU + 1) + i];
            const FVector Du = A.U / NU * 2.f + FVector(0, 0, Zu), Dv = A.V / NV * 2.f + FVector(0, 0, Zv);
            FVector Nn = FVector::CrossProduct(Du, Dv).GetSafeNormal();
            if (FVector::DotProduct(Nn, Up) < 0) Nn = -Nn;
            V[k] = P; N[k] = Nn; UV[k] = FVector2D(Uu * Lu / 100.f, Vv * Lv / 100.f);
            V[Side + k] = P - Up * .6f; N[Side + k] = -Nn; UV[Side + k] = UV[k];
        }
    if (A.Mesh->GetNumSections() == 0)
    {
        for (int32 j = 0; j < NV; ++j)
            for (int32 i = 0; i < NU; ++i)
            {
                const int32 a = j * (NU + 1) + i, b = a + 1, c = a + NU + 1, d = c + 1;
                // (the top facing Up, the underside down: the engine's front faces wind clockwise seen from in front, so a
                // triangle (p, q, r) faces N when (q - p) x (r - p) points away from N; as FMapSurf::Face)
                const FVector Fn = FVector::CrossProduct(V[b] - V[a], V[c] - V[a]);
                if (FVector::DotProduct(Fn, Up) < 0) { T.Append({a, b, c, b, d, c}); T.Append({Side + a, Side + c, Side + b, Side + b, Side + c, Side + d}); }
                else { T.Append({a, c, b, b, c, d}); T.Append({Side + a, Side + b, Side + c, Side + b, Side + d, Side + c}); }
            }
        A.Mesh->CreateMeshSection(0, V, T, N, UV, C, Tan, false);
    }
    else
        A.Mesh->UpdateMeshSection(0, V, N, UV, C, Tan);
}

bool ACityAwnings::SurfaceAt(int32 Index, const FVector& L, float Margin, float& OutZ, float& OutU, float& OutV) const
{
    const FAwning& A = Awnings[Index];
    const double Det = A.U.X * A.V.Y - A.U.Y * A.V.X;
    if (FMath::Abs(Det) < 1.0) return false;
    const double Px = L.X - A.A0.X, Py = L.Y - A.A0.Y;
    const float Uu = static_cast<float>((Px * A.V.Y - Py * A.V.X) / Det);
    const float Vv = static_cast<float>((A.U.X * Py - A.U.Y * Px) / Det);
    const float Mu = Margin / FMath::Max(1.f, static_cast<float>(A.U.Size2D())), Mv = Margin / FMath::Max(1.f, static_cast<float>(A.V.Size2D()));
    if (Uu < -Mu || Uu > 1.f + Mu || Vv < -Mv || Vv > 1.f + Mv) return false;
    OutU = FMath::Clamp(Uu, 0.f, 1.f); OutV = FMath::Clamp(Vv, 0.f, 1.f);
    OutZ = static_cast<float>(A.At(OutU, OutV).Z);
    return true;
}

void ACityAwnings::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Now = GetWorld()->GetTimeSeconds();
    // The cloth that's moving: reshaped each frame until it's still again.
    for (FAwning& A : Awnings)
        if (A.bLive)
        {
            Shape(A, Now);
            if (!A.bSagLogged && Now - A.HitAt >= SagTime)
            {
                A.bSagLogged = true; MaxSag = FMath::Max(MaxSag, -Sag(A, A.HitU, A.HitV, A.HitAt + SagTime));
                UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_AWNING_SAG depth=%.1f amp=%.1f"), -Sag(A, A.HitU, A.HitV, A.HitAt + SagTime), A.Amp);
            }
            if (Now - A.HitAt > SagTime + RingTime) { A.bLive = false; A.Amp = 0.f; Shape(A, Now); }
        }
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Chuck) return;
    const FVector L = CityLocal(Chuck->GetActorLocation());
    const double Feet = L.Z - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const double Prev = PrevFeet;
    const bool bJumped = FVector::DistSquared(L, PrevLocal) > 400.0 * 400.0;   // (a teleport, a respawn: not a fall through)
    PrevFeet = Feet; PrevLocal = L;
    const float Vz = static_cast<float>(Chuck->GetVelocity().Z);
    if (bJumped || Vz > 0.f || !Chuck->GetCharacterMovement()->IsFalling()) return;
    for (int32 i = 0; i < Awnings.Num(); ++i)
    {
        float Z, Uu, Vv;
        if (!SurfaceAt(i, L, 6.f, Z, Uu, Vv)) continue;
        if (Prev < Z - 4.0 || Feet > Z + 1.0) continue;   // (above it last frame, on or through it now)
        const float Fall = FMath::Max(-Vz, 0.f);
        const FVector Was = Chuck->GetActorLocation();
        Chuck->SetActorLocation(FVector(Was.X, Was.Y, Was.Z + (Z + 1.0 - Feet)), false, nullptr, ETeleportType::TeleportPhysics);
        const float Up = Chuck->AwningBounce(Fall);
        if (Up <= 0.f) { Chuck->SetActorLocation(Was, false, nullptr, ETeleportType::TeleportPhysics); continue; }
        FAwning& A = Awnings[i];
        A.HitAt = Now; A.HitU = Uu; A.HitV = Vv; A.bLive = true; A.bSagLogged = false; ++A.Bounces; ++Bounces; LastBounced = i;
        A.Amp = FMath::Clamp(8.f + Fall * .022f, 10.f, 32.f);
        PrevFeet = Z + 1.0;
        if (Thumps.Num())
            ChuckSfx::Burst(this, Thumps[0], CityWorld(A.At(Uu, Vv)), FMath::Clamp(.35f + Fall / 1400.f, .35f, .9f), FMath::RandRange(1.5f, 1.8f));
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_AWNING_BOUNCE index=%d kind=%d step=%d fall=%.0f up=%.0f at=%s"), i, static_cast<int32>(A.Kind), A.Step, Fall, Up, *A.At(Uu, Vv).ToCompactString());
        break;
    }
}
