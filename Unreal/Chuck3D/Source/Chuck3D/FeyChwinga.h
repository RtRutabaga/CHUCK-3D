#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FeyChwinga.generated.h"

class UProceduralMeshComponent;
class USoundBase;
class USoundAttenuation;
class AChuckCharacter;

// The dense woods' chwingas (Claude, 2026-11-29; docs/regions/FEYWILD-CHWINGAS.md, asked for by the user with two reference
// images; D&D's chwinga as the guide). Tiny elemental spirits 15 cm tall: black, slender, white-dotted, a white mask of a face
// with dark eyes, a cloud of black curling hair. Painfully shy: within 1.6 m of him they stop and watch him, within 0.8 m
// they scurry to their shelter (a mushroom, a plant, the spring) and vanish into it (D&D's Natural Shelter), coming out once
// he has been 4 m away a few seconds. They cannot be caught or hurt and never hurt him.
// What they do: peekers behind mushrooms at the path's edge lean out to look at him and duck back; a procession carries a
// big leaf across the path and back; a ceremony bows before a pinecone; wanderers potter about. In Dense Wood 1's glade
// (FeyMap::Glade) four push an acorn up the knoll until it gets away from them and rolls back down, two sit at the spring
// and one holds a glowing white bulb.
// One actor per dense wood while it is loaded; each chwinga is a few procedural meshes posed every frame.
UCLASS()
class CHUCK3D_API AFeyChwingas : public AActor
{
    GENERATED_BODY()
public:
    AFeyChwingas();
    static AFeyChwingas* Spawn(UWorld* World, int32 District);
    virtual void Tick(float DeltaSeconds) override;
    enum ERole : uint8 { Peek, Wander, Procession, Ceremony, Relocation, Sit, Bulb, Roles };
    enum EMode : uint8 { Busy, Watch, Flee, Hidden, Emerge };
    int32 GetDistrict() const { return District; }
    int32 Count(int32 InRole = -1) const;
    /** A chwinga's place (local feet), its role and its mode (for the tests). */
    int32 Num() const { return Imps.Num(); }
    FVector ImpAt(int32 I) const { return Imps[I].Pos; }
    int32 ImpRole(int32 I) const { return Imps[I].Role; }
    int32 ImpMode(int32 I) const { return Imps[I].Mode; }
    float ImpLean(int32 I) const { return Imps[I].Lean; }
    FVector ImpHome(int32 I) const { return Imps[I].Home; }
    float ImpShow(int32 I) const { return Imps[I].Show; }
    /** (2026-11-29, the user: they must read as about 6 inches beside a human) A chwinga's height above its feet: the top of
     *  everything drawn (hair and all, from the meshes' bounds) and the top of its head (the mask). World cm. */
    float ImpHeight(int32 I, float* OutHead = nullptr) const;
    float ImpYaw(int32 I) const { return Imps[I].Yaw; }
    int32 AcornPhase() const { return Acorn.Phase; }
    /** The procession's leaf (local), the acorn (local) and how far up the knoll it is (0 bottom, 1 the top). */
    FVector LeafAt() const;
    FVector AcornAt() const { return Acorn.Pos; }
    float AcornUp() const { return Acorn.U; }
    bool HasGlade() const { return bGlade; }
    static int32 Built;
    static int32 Shelters;
    static int32 Emerges;
    static int32 Peeks;
    static int32 Bows;
    static int32 AcornSlips;
    static int32 LeafTurns;
    static int32 Watches;
    static const TArray<TWeakObjectPtr<AFeyChwingas>>& All();
    static constexpr float WatchR = 160.f;
    static constexpr float FleeR = 80.f;
    static constexpr float ComeBackR = 400.f;
protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    struct FImp
    {
        USceneComponent* Root = nullptr; USceneComponent* Hips = nullptr; USceneComponent* Head = nullptr;
        USceneComponent* Arm[2] = {nullptr, nullptr}; USceneComponent* Leg[2] = {nullptr, nullptr};
        USceneComponent* Held = nullptr;    // (a bulb on its stalk, for the one at the spring)
        int32 Role = Wander, Group = -1, Slot = 0;
        uint8 Mode = Busy;
        FVector Pos = FVector::ZeroVector, Home = FVector::ZeroVector, Shelter = FVector::ZeroVector;
        FVector2D Goal = FVector2D::ZeroVector, PeekOut = FVector2D(0, 1), PeekNow = FVector2D(0, 1);
        float Yaw = 0.f, Gait = 0.f, Seed = 0.f, T = 0.f, ModeT = 0.f, Show = 1.f, Bend = 0.f, Lean = 0.f, Sink = 0.f, Fall = 0.f, Out = 0.f;
        float HeadYaw = 0.f, HeadPitch = 0.f, ArmPitch[2] = {0.f, 0.f}, LegPitch[2] = {0.f, 0.f}, Speed = 0.f, Wait = 0.f;
        bool bSit = false, bVisible = true;
    };
    struct FGroup { int32 Role = Wander; TArray<int32> Members; FVector2D A = FVector2D::ZeroVector, B = FVector2D::ZeroVector; float U = 0.f, T = 0.f, Dir = 1.f; int32 Phase = 0; bool bAlarm = false; float AlarmT = 0.f; USceneComponent* Prop = nullptr; };
    struct FAcorn { USceneComponent* Comp = nullptr; FVector Pos = FVector::ZeroVector; FVector2D Bottom = FVector2D::ZeroVector, Top = FVector2D::ZeroVector; float U = 0.f, V = 0.f, Roll = 0.f; int32 Phase = 0; float T = 0.f; };
    TArray<FImp> Imps;
    TArray<FGroup> Groups;
    FAcorn Acorn;
    UPROPERTY() TArray<UProceduralMeshComponent*> Meshes;
    UPROPERTY() USoundBase* Chime = nullptr;
    UPROPERTY() USoundAttenuation* Falloff = nullptr;
    int32 District = -1;
    float Clock = 0.f;
    bool bGlade = false;
    void Build();
    int32 AddImp(int32 InRole, const FVector2D& At, float Yaw, int32 Group, int32 Slot, const FVector& Shelter);
    UProceduralMeshComponent* Mesh(USceneComponent* Parent, int32 Which, const FName& Name);
    USceneComponent* Scene(USceneComponent* Parent, const FName& Name);
    void TickImp(FImp& C, float Dt, const FVector& Him, bool bHim);
    void TickGroup(FGroup& G, float Dt, const FVector& Him, bool bHim);
    void Pose(FImp& C, const FVector& Him);
    float Ground(const FVector2D& P) const;
    void Play(const FVector& Local, float Volume, float Pitch);
};
