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
 * A fighter who attacks in strings the player learns to read: blades up close, or a pistol from across the room.
 * Stepped poses: the wind-up snaps up and holds, the blow snaps through. The hold is the tell.
 * Only one fighter attacks at a time (the combat subsystem hands out the turn).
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
	/** The accused answered a parried blow with the drawn sword (or sent a bullet back). */
	void TakeRiposte(float PostureDamage);
	void ResetForTake();
	/** Off the stage: unseen, untouchable, asleep. */
	void SetDormant(bool bDormant);
	bool IsDormant() const { return bIsDormant; }

	// The duel's phases. Each starts where the fighter stands.
	/** She teaches the four blows; he will not answer. */
	void BeginPhaseOne();
	/** She presses harder while the brother fires; she cannot be broken yet. */
	void BeginPhaseTwo();
	/** The sword is out: every answered string costs her. */
	void BeginPhaseThree();
	/** The brother: a pistol from across the room. He runs when he is hurt enough (a negative number: he never runs). */
	void BeginGunman(float InFleeHealth, float InMaxHealth = 8.0f);

	bool IsDown() const { return Mode == EACEnemyMode::Down; }
	/** The glint is showing: the blow is about to land. */
	bool IsTelling() const { return Mode == EACEnemyMode::Windup && bTellShown; }
	bool IsBroken() const { return Mode == EACEnemyMode::Broken; }
	bool HasFled() const { return bFled; }
	EACEnemyMode GetMode() const { return Mode; }
	float GetPosture01() const { return MaxPosture > 0.0f ? Posture / MaxPosture : 0.0f; }
	float GetHealth01() const { return MaxHealth > 0.0f ? Health / MaxHealth : 0.0f; }
	int32 GetParriedCount() const { return ParriedCount; }
	const FString& GetCurrentLine() const { return CurrentLine; }
	double GetLineStamp() const { return LineStamp; }
	/** The blow being wound up or just delivered. */
	EACAttackKind GetAttackKind() const { return CurrentAttack() ? CurrentAttack()->Kind : EACAttackKind::Cut; }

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
	/** Shots do nothing (a scene rule: he will not fire on her). */
	UPROPERTY(EditAnywhere, Category = "AC") bool bImmuneToShots = false;
	/** Fights with a pistol from a distance instead of closing in. */
	UPROPERTY(EditAnywhere, Category = "AC") bool bRanged = false;
	UPROPERTY(EditAnywhere, Category = "AC") float KeepDistance = 330.0f;

protected:
	virtual void OnStrideKey(int32 Step, int32 Count) override;

private:
	void SetMode(EACEnemyMode NewMode);
	void BeginString();
	void BeginAttack();
	void Strike();
	void EndTurn();
	void Say(const FString& Words);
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
	float FleeHealth = -1.0f;
	int32 ParriedCount = 0;
	bool bAwake = false;
	bool bTellShown = false;
	bool bLastParried = false;
	bool bSwingHeard = false;
	bool bIsDormant = false;
	bool bFled = false;
	/** A blow that lands sends her back to the start of the same string: the lesson repeats. */
	bool bRepeatStringOnHit = false;
	EACPose BrokenClash = EACPose::E_Clash;
	FTransform StartTransform;
	FString CurrentLine;
	double LineStamp = -100.0;
};
