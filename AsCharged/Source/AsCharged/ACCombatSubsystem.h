#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ACCombatSubsystem.generated.h"

class ACameraActor;
class APointLight;
class UInstancedStaticMeshComponent;
class AStaticMeshActor;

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

	/** Cut to the side view of these two, or keep it if it is already up. */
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

	/** A spray of sparks. They freeze with the game during hitstop, then fly. */
	void Sparks(const FVector& At, const FVector& Toward, int32 Count, float Speed);
	/** Embers: slow, long-lived, rising. */
	void Embers(const FVector& At, float Spread, int32 Count);

	/** A bullet: a line of light for two frames. */
	void Tracer(const FVector& From, const FVector& To);

	/** Blades meet here: the sound, and a flash of light. */
	void Clash(const FVector& Where, bool bHeavy);

	bool IsInCut() const { return bInCut; }
	AActor* GetAttacker() const { return bInCut ? CutAttacker.Get() : nullptr; }
	/** 0 at the cut, rises while the side view is up. For the HUD's bars. */
	float CutAge() const { return CutClock; }

private:
	void PlaceCutCamera();
	void SetView(AActor* Target);

	UPROPERTY() TObjectPtr<ACameraActor> CutCamera;
	UPROPERTY() TObjectPtr<APointLight> ClashLight;
	float ClashGlow = 0.0f;
	UPROPERTY() TObjectPtr<AStaticMeshActor> TracerActor;
	float TracerLeft = 0.0f;
	TWeakObjectPtr<AActor> TurnHolder;

	struct FSpark
	{
		FVector Position;
		FVector Velocity;
		float Life;
		float Fall;   // cm/s2 downward (negative: it rises)
		float Drag;
	};
	TArray<FSpark> SparkList;
	UPROPERTY() TObjectPtr<AActor> SparkActor;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> SparkMesh;
	TArray<TWeakObjectPtr<AActor>> LiftedWalls;
	TArray<TWeakObjectPtr<AActor>> StageWalls;
	/** What hangs on each stage wall or stands against it (a window, a door, a wardrobe): it goes out with the wall. */
	TArray<TArray<TWeakObjectPtr<AActor>>> StageDressing;
	bool bFilmHoldsCamera = false;
	TWeakObjectPtr<AActor> CutDefender;
	TWeakObjectPtr<AActor> CutAttacker;

	double LastRealSeconds = 0.0;
	float HitstopLeft = 0.0f;
	float TailLeft = -1.0f;   // < 0: no tail running
	float CutClock = 0.0f;
	float CutTight = 1.0f;
	float CutSide = 1.0f;     // which side of the fighters the camera sits on; kept between cuts
	bool bInCut = false;
};
