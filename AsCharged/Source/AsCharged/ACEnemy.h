#pragma once

#include "CoreMinimal.h"
#include "ACFighter.h"
#include "ACTypes.h"
#include "ACEnemy.generated.h"

class AACPlayer;

UENUM()
enum class EACEnemyMode : uint8
{
	Idle,
	Approach,
	Windup,
	Recover,
	Flinch,
	Broken,   // posture gone: open, reeling
	Down,
};

/**
 * A fighter who attacks in strings the player learns to read.
 * Stepped poses: wind-up snaps up and holds, the blow snaps through. The hold is the tell.
 */
UCLASS()
class ASCHARGED_API AACEnemy : public AACFighter
{
	GENERATED_BODY()

public:
	AACEnemy();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void TakeShot(float Damage, const FVector& Where, const FVector& Direction);
	void ResetForTake();
	/** Off the stage: unseen, untouchable, asleep. */
	void SetDormant(bool bDormant);
	bool IsDormant() const { return bIsDormant; }
	/** The first phase of the duel: she teaches the four blows, he will not answer. Starts where she stands. */
	void BeginPhaseOne();

	bool IsDown() const { return Mode == EACEnemyMode::Down; }
	bool IsBroken() const { return Mode == EACEnemyMode::Broken; }
	EACEnemyMode GetMode() const { return Mode; }
	float GetPosture01() const { return MaxPosture > 0.0f ? Posture / MaxPosture : 0.0f; }
	float GetHealth01() const { return MaxHealth > 0.0f ? Health / MaxHealth : 0.0f; }
	int32 GetParriedCount() const { return ParriedCount; }
	const FString& GetCurrentLine() const { return CurrentLine; }
	/** The blow being wound up or just delivered. */
	EACAttackKind GetAttackKind() const { return CurrentAttack() ? CurrentAttack()->Kind : EACAttackKind::Cut; }
	double GetLineStamp() const { return LineStamp; }

	UPROPERTY(EditAnywhere, Category = "AC") TArray<FACAttackString> Strings;
	UPROPERTY(EditAnywhere, Category = "AC") float WalkSpeed = 170.0f;
	UPROPERTY(EditAnywhere, Category = "AC") float EngageRange = 185.0f;
	UPROPERTY(EditAnywhere, Category = "AC") float MaxHealth = 6.0f;
	/** Parried blows it takes to break the guard. 0: never breaks. */
	UPROPERTY(EditAnywhere, Category = "AC") float MaxPosture = 6.0f;
	UPROPERTY(EditAnywhere, Category = "AC") float BrokenTime = 2.6f;
	/** Strings run in order when true (a taught sequence); picked at random otherwise. */
	UPROPERTY(EditAnywhere, Category = "AC") bool bStringsInOrder = true;
	/** Stands and waits until the player comes this close. 0: always awake. */
	UPROPERTY(EditAnywhere, Category = "AC") float WakeRange = 900.0f;
	UPROPERTY(EditAnywhere, Category = "AC") FLinearColor BodyColor = FLinearColor(0.45f, 0.07f, 0.06f);
	/** Shots do nothing (a scene rule: he will not fire on her). */
	UPROPERTY(EditAnywhere, Category = "AC") bool bImmuneToShots = false;

protected:
	virtual void OnStrideKey(int32 Step, int32 Count) override;

private:
	void SetMode(EACEnemyMode NewMode);
	void BeginString();
	void BeginAttack();
	void Strike();
	const FACAttack* CurrentAttack() const;
	AACPlayer* FindPlayer() const;
	double Now() const;

	EACEnemyMode Mode = EACEnemyMode::Idle;
	double ModeStamp = 0.0;
	float ModeTime = 0.0f;     // how long this mode lasts (when timed)
	int32 StringIndex = -1;
	int32 AttackIndex = 0;
	float Health = 6.0f;
	float Posture = 0.0f;
	int32 ParriedCount = 0;
	bool bAwake = false;
	bool bTellShown = false;
	bool bLastParried = false;
	bool bSwingHeard = false;
	bool bIsDormant = false;
	/** A blow that lands sends her back to the start of the same string: the lesson repeats. */
	bool bRepeatStringOnHit = false;
	EACPose BrokenClash = EACPose::E_Clash;
	FTransform StartTransform;
	FString CurrentLine;
	double LineStamp = -100.0;
};
