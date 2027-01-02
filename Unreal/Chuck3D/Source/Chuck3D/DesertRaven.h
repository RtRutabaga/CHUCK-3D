#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DesertRaven.generated.h"

class AChuckCharacter;
class ADesertSetting;
class UProceduralMeshComponent;

/** (2027-01-01, the user: "for the normal big canyons in the desert have a lone raven sometimes flying high overhead") One raven,
 *  seldom: when he has gone into one of the rock canyons it may come over, high above the rims, glide in along the canyon, wheel
 *  once or twice over him, croak, and go on its way. Nothing touches it and it does nothing to him. */
UCLASS()
class CHUCK3D_API ADesertRaven : public AActor
{
    GENERATED_BODY()
public:
    ADesertRaven();
    static ADesertRaven* Spawn(ADesertSetting* Setting);
    static ADesertRaven* Get();
    virtual void Tick(float DeltaSeconds) override;
    /** Over he comes now, along canyon I (the test). */
    void Come(int32 Canyon, const FVector& Over);
    bool IsFlying() const { return bFlying; }
    bool IsWheeling() const { return Stage == 1; }
    /** Which canyon a point (the desert's own cm) is in, or -1. */
    static int32 CanyonAt(const FVector& Local);
    static int32 CanyonCount();
    static FVector CanyonMiddle(int32 I);
    int32 Calls = 0, Visits = 0;
private:
    void Build();
    void Leave();
    UPROPERTY() USceneComponent* Frame = nullptr;
    UPROPERTY() UProceduralMeshComponent* Body = nullptr;
    UPROPERTY() UProceduralMeshComponent* WingIn[2] = {nullptr, nullptr};
    UPROPERTY() UProceduralMeshComponent* WingOut[2] = {nullptr, nullptr};
    UPROPERTY() TArray<class USoundBase*> Croaks;
    UPROPERTY() class USoundAttenuation* Falloff = nullptr;
    FRandomStream Rand;
    bool bFlying = false, bQuiet = false;
    int32 Stage = 0, In = -1;         // coming, wheeling, going; the canyon he is in
    float Wait = -1.f, Since = 1e9f, Clock = 0.f, Turned = 0.f, TurnGoal = 0.f, TurnWay = 1.f, Bank = 0.f, Heading = 0.f, Gone = 0.f;
    float FlapAt = 0.f, FlapLeft = 0.f, Beat = 0.f, Strength = 0.f, CallAt = 0.f;
    FVector At = FVector::ZeroVector, Goal = FVector::ZeroVector; FVector2D Way = FVector2D(1, 0), Aside = FVector2D::ZeroVector;
};

/** -ChuckChultTest -ChuckRavenTest: each canyon is known, and it comes over one, wheels, calls and goes (stills in .../Raven). */
void ReviewDesertRaven(AActor* Owner, AChuckCharacter* Chuck, int32 Failures);
