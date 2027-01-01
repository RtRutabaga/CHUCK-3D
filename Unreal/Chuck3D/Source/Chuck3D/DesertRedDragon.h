// The red dragon of the desert's last fight (Claude, 2026-12-25; docs/regions/COLLIDED-DESERT.md#the-final-trio-encounter; the 2D game's
// src/entities/red_dragon.py). The blue dragon's body in red, on the wing: it flies a line over the arena and the ground under its breath
// glows for a second, then burns (ADesertSiege lays and draws the fire); then it comes down on the floor, spits fans of fire that roll at
// him, a ball more and faster each time, and climbs away for the next line. Nothing brings it down.
#pragma once
#include "CoreMinimal.h"
#include "DesertDragon.h"
#include "DesertRedDragon.generated.h"

UCLASS()
class ADesertRedDragon : public ADesertDragon
{
    GENERATED_BODY()
public:
    virtual void Tick(float Dt) override;
    enum class EFlight : uint8 { Away, Pass, Descent, Ground, Climb, Leave };
    static constexpr float Size = 1.2f, PassSpeed = 1250.f, Low = 430.f, FootAhead = 680.f, PassHalf = 5200.f;   // cm, cm/s (its height over the floor on a pass; how far ahead of it its fire meets the ground)
    static constexpr float GroundSeconds = 6.7f;                    // (2D: 6.2 s down, .5 s settling)
    /** Assets in; hidden until the first pass. */
    bool Prepare();
    /** The first pass, along a line through Through; the siege says where he is for the ones after. */
    void Begin(const FVector2D& Through, const FVector2D& Dir);
    void GoAway();       // (the last beat: it climbs off and is gone)
    void Vanish();       // at once: the encounter begins again
    void Speak();
    EFlight GetFlight() const { return Flight; }
    /** On a pass and its fire falling: where it meets the floor (desert-local). */
    bool GetFoot(FVector2D& Out) const;
    /** Where it will meet the floor in so many seconds, if its line will be set by then. */
    bool GetFootIn(float Seconds, FVector2D& Out) const;
    void SetBreathing(bool b) { bBreathing = b; }
    /** The breath it draws before its fire (once a pass): heard, its jaws parting on the glow. */
    static constexpr float IntakeSeconds = 1.35f;
    void DrawBreath();
    bool IsBreathing() const { return bBreathing; }
    /** Its line is set: until then it turns after him. */
    bool IsLocked() const { return bLocked; }
    FVector2D GetPassDir() const { return PassDir; }
    FVector2D GetPassThrough() const { return Through; }
    int32 GetPasses() const { return Passes; }
    int32 GetLandings() const { return Landings; }
    float GetFlightTime() const { return FlightTime; }
    /** Its jaws open for a fan of balls: the siege looses them (counts down from Spit). */
    void Spit() { SpitLeft = .5f; }
    /** (2026-12-31) The balls leaving it. */
    void SpitSound() { Sound(ESnd::Spit, .9f); }
    bool IsShown() const { return Flight != EFlight::Away; }
private:
    // (2026-12-31, the user: "more impressive cinematic sounds for the dragon in the final encounter"; Tools/build_red_dragon_sfx.py) Its own
    // sounds, going with it, and heard from the far end of its lines: the blue dragon's reached 108 m, and its passes start 95 m off
    enum class ESnd : uint8 { Arrive, Roar, Leave, Growl, Intake, Burst, Tail, Wing, FlyBy, Land, Spit, Num };
    void Sound(ESnd What, float Volume, float Pitch = 1.f);
    void HearFire();
    void LogHeard() const;
    TArray<TObjectPtr<USoundBase>> Set[int32(ESnd::Num)];   // (kept loaded by Kept)
    UPROPERTY() TArray<TObjectPtr<USoundBase>> Kept;
    UPROPERTY() TObjectPtr<class UAudioComponent> FireLoop;
    int32 Heard[int32(ESnd::Num)] = {}, LastPick[int32(ESnd::Num)] = {}, DrewOn = 0, BurstOn = 0, FlewOn = 0, GrowledOn = 0; float FireFor = 0.f, IntakeLeft = 0.f; bool bFireHeard = false;
    void SetFlight(EFlight To);
    void SetSolid(bool b);
    void Course(const FVector& To, const FVector& Vel, float Seconds);
    void ChooseClimb(const FVector2D& Him);
    void FlyPose(float Dt, const AChuckCharacter* Chuck);
    static FVector2D Clear(const FVector2D& From, const FVector2D& Him, float& Cost);
    EFlight Flight = EFlight::Away;
    FVector P0 = FVector::ZeroVector, V0 = FVector::ZeroVector, P1 = FVector::ZeroVector, V1 = FVector::ZeroVector, At = FVector::ZeroVector, Vel = FVector::ZeroVector;
    float Span = 1.f, FlightTime = 0.f, Along = 0.f, Height0 = 0.f, Along0 = 0.f, SpitLeft = 0.f, BankNow = 0.f, FlapPhase = 0.f, FlapAmp = 1.f, WingOut = 1.f, NeckOut = 1.f, PitchNow = 0.f, YawNow = 0.f, JawNow = 0.f;
    FVector2D Through = FVector2D::ZeroVector, PassDir = FVector2D(1.f, 0.f);
    int32 Passes = 0, Landings = 0;
    bool bBreathing = false, bPrepared = false, bTouched = false, bLocked = false;
};
