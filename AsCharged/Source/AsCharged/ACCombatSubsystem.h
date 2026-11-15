#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ACCombatSubsystem.generated.h"

class ACameraActor;
class APointLight;
class ACharacter;
class UNiagaraSystem;

/**
 * Owns game time and the cut.
 *
 * Time: world dilation is always ac.TimeScale x the current effect (hitstop, the held beat).
 * The cut: when blades meet, the picture cuts hard to a flat side-on frame of the two fighters and
 * stays there for the exchange; then it cuts back over the shoulder. No blends, ever: cuts are the game.
 */
UCLASS()
class ASCHARGED_API UACCombatSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	/** Freeze the game for a moment (seconds measured at base speed). */
	void Hitstop(float Seconds);
	/** The frame holds: the game runs at Speed for Seconds (of the watcher's time), then eases back. The player's
	 *  hands and camera are not slowed with it. */
	void SlowBeat(float Seconds, float Speed);
	bool IsFrameHeld() const { return SlowLeft > 0.0f; }

	/** An attack on the player begins. The game notes who attacks; the picture stays over the player's shoulder
	 *  and his feet stay his own (the human's ruling, Nov 12: no cutting away from play). With ac.Cut 1 it also
	 *  cuts to the side view, as the first version of the game did on every attack. */
	void BeginExchange(AActor* Defender, AActor* Attacker);
	/** The last blow has landed: hold the beat, then cut back. */
	void EndExchange(float TailSeconds);
	/** A fresh frame of two bodies, whoever they are; each call is a new cut. Side: +1 or -1, 0 keeps the last. Tight: 1 is the usual distance. */
	void CutToPair(AActor* A, AActor* B, float Side, float Tight);
	/** Cut back now (the defender was hit, or the fight moved on). */
	void CancelExchange();

	/** Sets are built like stage sets: a wall between a camera and its subject is lifted out (it keeps its shadow). */
	void LiftWallsBetween(const FVector& From, const FVector& To);
	void RestoreWalls();
	/** The film holds a shot of its own: the walls it lifted stay as they are until it lets go. */
	void SetFilmHoldsCamera(bool bHolds) { bFilmHoldsCamera = bHolds; }

	/** One fighter attacks at a time. True if it is (now) this one's turn. */
	bool RequestAttack(AActor* Who);
	void ReleaseAttack(AActor* Who);

	/** A spray of sparks (a particle system). They freeze with the game during hitstop, then fly. */
	void Sparks(const FVector& At, const FVector& Toward, int32 Count, float Speed);

	/** L1 (Nov 15): a bullet cut out of the air with the knife. Toward: back down the bullet's line. Bent air, sparks that
	 *  strike the floor and skitter, embers that light the floor and his face as they die (NS_BulletCut). ac.BulletCut 0:
	 *  the old spray of sparks. */
	void BulletCut(const FVector& At, const FVector& Toward);

	/** A shot (a particle system): the bullet's line, the flash at the muzzle, burning powder, smoke; and its light. */
	void Tracer(const FVector& From, const FVector& To);

	/** Blood where a blow or a shot lands (a particle system). Brief: no pools, nothing stays on a body or the floor. */
	void Blood(const FVector& At, const FVector& Toward, int32 Count = 12, float Speed = 320.0f);

	/** Blades meet here: the sound, sparks and a flash of light. Toward: the way the sparks are thrown (zero: up). */
	void Clash(const FVector& Where, bool bHeavy, const FVector& Toward = FVector::ZeroVector);

	/** The way sparks leave a parry: from the one whose blow it was toward the one who met it, tilted up 30 degrees. */
	static FVector ThrownOff(const FVector& Attacker, const FVector& Defender);

	/** Where a blow travelling this way finds a body: the chest, on the side it came from. */
	static FVector StruckAt(const ACharacter* Who, const FVector& Travel);

	/** The picture has cut to a composed frame (a story beat). Never true merely because someone attacks. */
	bool IsInCut() const { return bInCut; }
	/** Who is attacking the player now. A fight goes on whether or not the picture has cut to it. */
	AActor* GetAttacker() const { return bInCut ? CutAttacker.Get() : FightAttacker.Get(); }
	/** 0 at the cut, rises while the side view is up. For the HUD's bars. */
	float CutAge() const { return CutClock; }

private:
	void PlaceCutCamera();
	void SetView(AActor* Target);

	UPROPERTY() TObjectPtr<ACameraActor> CutCamera;
	UPROPERTY() TObjectPtr<APointLight> ClashLight;
	float ClashGlow = 0.0f;
	/** L1 (Nov 15): the embers of a bullet cut, each a small light thrown with them that falls, lands and dies (the engine's
	 *  particle light drew nothing in three tests). Four, reused. */
	struct FEmber { FVector At = FVector::ZeroVector; FVector Velocity = FVector::ZeroVector; float Age = -1.0f; float Life = 1.0f; float FloorZ = 0.0f; };
	FEmber Embers[4];
	UPROPERTY() TArray<TObjectPtr<APointLight>> EmberLights;
	TWeakObjectPtr<AActor> TurnHolder;
	/** Particle systems, built by Scripts/make_fx.py and loaded at play start. */
	UPROPERTY() TObjectPtr<UNiagaraSystem> SparksFx;
	UPROPERTY() TObjectPtr<UNiagaraSystem> ShotFx;
	UPROPERTY() TObjectPtr<UNiagaraSystem> BloodFx;
	UPROPERTY() TObjectPtr<UNiagaraSystem> BulletCutFx;
	UPROPERTY() TObjectPtr<class UMaterialInterface> StainMaterial;   // M_FXBloodStain, made by Scripts/make_fx_materials.py
	TArray<TWeakObjectPtr<AActor>> LiftedWalls;
	TArray<TWeakObjectPtr<AActor>> StageWalls;
	/** What hangs on each stage wall or stands against it (a window, a door, a wardrobe): it goes out with the wall. */
	TArray<TArray<TWeakObjectPtr<AActor>>> StageDressing;
	bool bFilmHoldsCamera = false;
	TWeakObjectPtr<AActor> CutDefender;
	TWeakObjectPtr<AActor> CutAttacker;

	double LastRealSeconds = 0.0;
	float HitstopLeft = 0.0f;
	float SlowLeft = 0.0f;
	float SlowSpeed = 1.0f;
	float TailLeft = -1.0f;   // < 0: no tail running
	/** The exchange as the game knows it, with the camera left alone: who attacks, and how long after the last blow that stands. */
	TWeakObjectPtr<AActor> FightAttacker;
	float FightTail = -1.0f;
	float CutClock = 0.0f;
	float CutTight = 1.0f;
	float CutSide = 1.0f;     // which side of the fighters the camera sits on; kept between cuts
	bool bInCut = false;
};
