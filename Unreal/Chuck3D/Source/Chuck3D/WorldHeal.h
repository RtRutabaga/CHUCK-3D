#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GlowQuads.h"
#include "WorldHeal.generated.h"

class ACameraActor;
class AHUD;
class UDecalComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;

/**
 * The worlds he has been through, mending, filmed where they really stand (Claude, 2027-01-01; the user: "worlds that were previously
 * played through with astral gaps being repaired, Chuck won't be in these scenes"). Only one region can stand at a time, so the way
 * home cannot visit them live: this films each in the real game, and HomeFilm.h plays the films in the cutscene.
 *
 * -ChuckFilm=<file> (Tools/films/<name>.txt), run by Tools/Film-Worlds.ps1 with a fixed step. One instruction a line, # comments:
 *   at ChultBridge                          the checkpoint it starts from;  evening   the docks after the sewer
 *   origin feywild | city | cabin | desert | canyon | temple | ship | phleg   the frame of the coordinates below (default the world's);
 *                                           canyon and temple: along Chult's canyon path, across it, up (temple: over its plaza)
 *   above                                   the eye's and aim's heights are over the ground there
 *   hide t text                             from t, what has this in its name or its material's is not shown (a region's own tears)
 *   settle 8                                seconds before it starts
 *   length 5                                seconds filmed;  rate 60
 *   lens 24                                 focal length, mm (36 mm wide)
 *   eye x y z   x y z [x y z]               from, to, [through]: the camera's way;  aim ... the same for what it looks at
 *   roll a b ; ease in|out|both|none
 *   rent ground x y z yaw length wide t0 t1 [seed]          a chasm in the ground there, shut from t0 to t1 (the land is found under it)
 *   rent air x y z yaw pitch length wide t0 t1 [seed]       one in the air or on a wall, facing yaw/pitch (yaw 1000: to the lens)
 *   slabs n size rise                       pieces of the last ground rent, hanging over it, that go back into it
 *   stone <photo> <photo>                   what those are made of (DesertMend.cpp's photo names), before the slabs
 *   earth r g b ; glow g ; lamp candelas    the chasm's sides; its light; the light it throws
 *   seal t x y z radius [r g b]             the ring of light that runs out over the land
 *   before sat r g b gain ; after sat r g b gain            the picture's grade, from one to the other as the rents shut
 *   still t                                 (with -ChuckFilmStills) a frame to look at
 * Frames go to Saved/Film/<name>/; -ChuckFilmStills takes only the stills, in real time.
 */
UCLASS()
class CHUCK3D_API AWorldHeal : public AActor
{
    GENERATED_BODY()
public:
    AWorldHeal();
    /** True (and the run started) when -ChuckFilm= is on the command line. */
    static bool Start(AHUD* Hud);
    virtual void Tick(float DeltaSeconds) override;
private:
    struct FRent { bool bAir = false; FVector At; float Yaw = 0.f, Pitch = 0.f, Len = 1000.f, Wide = .2f, T0 = 1.f, T1 = 3.f, Seed = 1.f; UMaterialInstanceDynamic* Mid = nullptr; UPointLightComponent* Lamp = nullptr; FVector U, V, N; float Glow = 1.f, Candelas = 400.f; FLinearColor Earth; };
    struct FSlab { USceneComponent* C = nullptr; UMaterialInstanceDynamic* Mid = nullptr; int32 Rent = 0; FVector Home, Away; FRotator Turn; float Lock = 2.f, Dur = 1.4f, Size = 100.f; };
    struct FSeal { float T = 3.f; FVector At; float R = 3000.f; FLinearColor Tint; UMaterialInstanceDynamic* Mid = nullptr; UDecalComponent* Decal = nullptr; };
    struct FGrade { float Sat = 1.f; FLinearColor Tint = FLinearColor::White; float Gain = 1.f; };
    TArray<FRent> Rents; TArray<FSlab> Slabs; TArray<FSeal> Seals; TArray<float> Stills; FGrade Before, After;
    TArray<FVector> Eye, Aim; float Settle = 6.f, Length = 5.f, Rate = 60.f, Focal = 24.f, Roll0 = 0.f, Roll1 = 0.f, Clock = 0.f, Waited = 0.f; int32 Ease = 3, Frame = 0, NextStill = 0, Errors = 0;
    FString Name, Folder; bool bStills = false, bBuilt = false, bDone = false, bAbove = false; double Place0 = 0.; FGlowQuads Light; struct FHide { float T = 0.f; FString What; bool bDone = false; }; TArray<FHide> Hides; FVector Base = FVector::ZeroVector;
    UPROPERTY() TObjectPtr<ACameraActor> Camera;
    UPROPERTY() TArray<TObjectPtr<UObject>> Kept;
    struct FSlabAsk { int32 Rent = 0, N = 0; float Size = 100.f, Rise = 400.f; FString A, B; }; TArray<FSlabAsk> Asks;

    void Build();
    void BuildSlabs(const FSlabAsk& Ask, int32 Salt);
    void Stage(float T);
    float HealOf(const FRent& R, float T) const;
    static FVector Along(const TArray<FVector>& P, float U);
};
