#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WardAmbience.generated.h"
class UAudioComponent; class USoundBase; class USoundAttenuation;

/**
 * The merchants' ward heard (Claude, 2026-12-30; the user: "suitable environmental noises for the merchants ward, background
 * conversations and things like that making it more immersive"): on the return, by day, with the gate open. A murmur of the square
 * and one of the streets round him, rising as he comes in at the gate; knots of talk where people stand; an inn through its door;
 * children; and now and then a laugh, coins on a stall, a broom, a hammer, pigeons going up, a dog, hooves past the north gate, and
 * the bell. CC0 recordings (Tools/build_ward_sfx.py). It drops under anyone who speaks a line, and out for the ending.
 */
UCLASS()
class CHUCK3D_API AWardAmbience : public AActor
{
    GENERATED_BODY()
public:
    AWardAmbience();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    static AWardAmbience* Get();
    float GetBed() const { return Bed; }
    int32 GetMissing() const { return Missing; }
    int32 GetPlaces() const { return Places.Num(); }
    int32 GetHeard() const { return Heard; }
    int32 GetPlaying() const;
    /** Tests: the next of the now-and-then sounds at once. */
    void Hurry() { NextAt = 0.; }
private:
    USoundBase* Load(const FString& Name);
    USoundAttenuation* Reach(float Inner, float Falloff);
    struct FNow { FString Stem; int32 Count = 1; float Volume = 1.f, Weight = 1.f; USoundAttenuation* Reach = nullptr; TArray<FVector> At; };
    TArray<FNow> Nows; TArray<float> PlaceVolume;
    UPROPERTY() TObjectPtr<UAudioComponent> Crowd; UPROPERTY() TObjectPtr<UAudioComponent> Street;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Places;
    UPROPERTY() TMap<FString, TObjectPtr<USoundBase>> Sounds;
    UPROPERTY() TArray<TObjectPtr<USoundAttenuation>> Reaches;
    float Bed = 0.f, Duck = 1.f; double NextAt = 0., BellAt = -1.; int32 Missing = 0, Heard = 0, Last = -1, Strokes = 0; FRandomStream Random;
};
