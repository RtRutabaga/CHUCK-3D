#include "CityGunfire.h"
#include "ChuckCharacter.h"
#include "ChultRaptor.h"
#include "ChultTRex.h"
#include "DockNPC.h"
#include "FeyMesh.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

void FCityGunfire::Tick(UWorld* World, AChuckCharacter* Chuck, bool bSpare, const FCollisionQueryParams& Q, float DeltaSeconds)
{
    const FVector ChuckAt = Chuck ? Chuck->GetActorLocation() : FVector(1e7);
    const float ChuckHalf = Chuck ? Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 30.f;
    for (int32 I = Bullets.Num() - 1; I >= 0; --I)
    {
        FBullet& B = Bullets[I];
        const FVector From = B.P, To = B.P + B.V * DeltaSeconds;
        B.Age += DeltaSeconds;
        FHitResult H;
        const bool bWall = World->LineTraceSingleByChannel(H, From, To, ECC_Visibility, Q);
        if (Chuck && !bSpare && !Chuck->IsAstral())
        {
            // (only as far as the wall, if it meets one first)
            FVector OnShot, OnRat;
            FMath::SegmentDistToSegmentSafe(From, bWall ? H.ImpactPoint : To, ChuckAt - FVector(0, 0, ChuckHalf * .7f), ChuckAt + FVector(0, 0, ChuckHalf * .7f), OnShot, OnRat);
            if (FVector::Dist(OnShot, OnRat) < 26.f)
            {
                if (Chuck->TakeBite(From - B.V.GetSafeNormal() * 300.f, 1)) { ++HitsOnChuck; UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_POLICE_HIT hits=%d sanity=%d"), HitsOnChuck, Chuck->GetSanity()); }
                Sparks.Add(FVector4(OnShot, 0.f));
                Bullets.RemoveAtSwap(I); continue;
            }
        }
        if (bWall)
        {
            Blocked += !Cast<AChultRaptor>(H.GetActor()) && !Cast<AChultTRex>(H.GetActor()) && H.GetActor() != Chuck;
            Sparks.Add(FVector4(H.ImpactPoint, 0.f));
            Bullets.RemoveAtSwap(I); continue;
        }
        B.P = To;
        if (B.Age > Life) Bullets.RemoveAtSwap(I);
    }
    for (int32 I = Sparks.Num() - 1; I >= 0; --I) if ((Sparks[I].W += DeltaSeconds) > .16f) Sparks.RemoveAtSwap(I);
}

void FCityGunfire::Streak(FMapSurf& S, const FVector& O, const FVector& A, const FVector& B, float W, const FColor& C)
{
    const FVector D = (B - A).GetSafeNormal();
    for (const FVector& Side : {FVector::CrossProduct(D, FVector::UpVector).GetSafeNormal(), FVector::UpVector})
    {
        const FVector X = FVector::VectorPlaneProject(Side, D).GetSafeNormal() * W;
        const FVector Nn = FVector::CrossProduct(D, X).GetSafeNormal();
        S.Face(A - X - O, B - X - O, B + X - O, A + X - O, Nn, C); S.Face(A - X - O, B - X - O, B + X - O, A + X - O, -Nn, C);
    }
}

void FCityGunfire::Draw(FMapSurf& S, const FVector& O) const
{
    const FColor Tracer(255, 196, 110, 255), Spark(255, 170, 80, 255);
    for (const FBullet& B : Bullets) Streak(S, O, B.P - B.V.GetSafeNormal() * 70.f, B.P, .7f, Tracer);
    for (const FVector4& P : Sparks)
    {
        const FVector C(P.X, P.Y, P.Z);
        const float R = 6.f + 40.f * static_cast<float>(P.W);
        for (int32 K = 0; K < 3; ++K) { const FVector D = FRotator(35.f + 20.f * K, K * 120.f + static_cast<float>(FMath::Fmod(P.X, 360.)), 0).Vector(); Streak(S, O, C, C + D * R, .6f, Spark); }
    }
}

void FCityGunfire::DrawPistol(FMapSurf& K, FMapSurf& S, const FVector& O, const ADockNPC* Officer, bool bFlash)
{
    FVector M, D;
    if (!Officer || !Officer->GetGunMuzzle(M, D)) return;
    const FColor Flash(255, 214, 140, 255);
    const auto Steel = [](float V) { return FColor(uint8(V * 255.f + .5f), uint8(V * 255.f + .5f), uint8((V + .003f) * 255.f + .5f), uint8(12 + 25 * 4)); };   // (M_CityStreet's metal)
    if (bFlash)
        for (int32 I = 0; I < 4; ++I)
        {
            const FVector Sd = FQuat(D, I * PI * .25f).RotateVector(FVector::CrossProduct(D, FVector::UpVector).GetSafeNormal());
            Streak(S, O, M, M + D * 34.f + Sd * 9.f, 3.5f, Flash); Streak(S, O, M - Sd * 9.f, M + Sd * 9.f, 2.f, Flash);
        }
    const float Yaw = static_cast<float>(D.Rotation().Yaw);
    const FVector G = M - D * 10.f;
    K.Box(G - O, FVector(10.f, 1.6f, 2.4f), Yaw, Steel(.025f));
    K.Box(G - D * 6.f - FVector(0, 0, 5.f) - O, FVector(2.2f, 1.5f, 4.f), Yaw, Steel(.03f));
}
