#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DockTownsfolk.generated.h"
class ADockNPC;

/**
 * The people of Waterdeep at midday (Claude, 2026-12-28; docs/regions/WATERDEEP-RETURN.md): walkers with places to go in the
 * docks and in Merchants' Ward, shopkeepers, neighbours talking, the ward's guards at its shut gates, the fisherman on the big pier
 * and Bobert in his alley. Their lines are the user's recordings (2026-12-31); those with none say nothing.
 */
UCLASS()
class CHUCK3D_API ADockTownsfolk : public AActor
{
    GENERATED_BODY()
public:
    ADockTownsfolk();
    static ADockTownsfolk* Open(UWorld* World);
    static ADockTownsfolk* Get(const UWorld* World);
    virtual void Tick(float DeltaSeconds) override;
    int32 Count() const { return People.Num(); }
    ADockNPC* GetBobert() const { return Bobert; }
    ADockNPC* GetFisherman() const { return Fisher; }
private:
    struct FWalker { TWeakObjectPtr<ADockNPC> N; TArray<FVector2D> Way; bool bRing = false; int32 To = 1, Step = 1, Turned = 0; float Speed = 90.f, Rest = 0.f, Stuck = 0.f; };
    ADockNPC* Stand(uint8 Kind, const FVector& Near, float Yaw, const TCHAR* Name);
    void Walk(uint8 Kind, const TCHAR* Name, float Speed, bool bRing, std::initializer_list<FVector2D> Way, const FLinearColor* Coat = nullptr, const TCHAR* Voice = nullptr);
    void TickWalker(FWalker& W, const FVector& Rat, float Dt);
    void TickFishing(float Dt);
    UPROPERTY() TArray<TObjectPtr<ADockNPC>> People;
    UPROPERTY() TObjectPtr<ADockNPC> Bobert;
    UPROPERTY() TObjectPtr<ADockNPC> Fisher;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Rod;   // its butt, its thin end, the line, the float
    TArray<FWalker> Walkers;
    struct FPair { TWeakObjectPtr<ADockNPC> A, B; }; TArray<FPair> Pairs;
    float Clock = 0.f, NextReport = 25.f;
};
