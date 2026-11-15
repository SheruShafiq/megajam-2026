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
 * Only one fighter attacks at a time (the combat subsystem hands out the turn).
 *
 * Since the accused can strike back (Nov 12), she also answers him. Standing ready she stops his cuts on her
 * guard, and each one wears it; hammered on twice, she cuts back between his blows. Caught early in a wind-up,
 * thrown off by a parry, or with her guard broken, she is open and his blade lands. Committed to a blow she
 * takes his and still delivers hers.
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
	/** A bullet sent back off the accused's drawn blade. */
	void TakeRiposte(float PostureDamage);
	/** The accused's own blade arrives. Answers what became of it: it landed, or she stopped it. */
	EACAttackResult TakeBlow(AACPlayer* From, float Damage, float PostureDamage, bool bCrush);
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
	/** Her strength is gone and the scene takes over. Not the same as a guard broken for a moment. */
	bool IsSpent() const { return bSpent; }
	/** His blade would land on her now: thrown off, struck, broken, or caught while still drawing back. */
	bool IsOpen() const;
	bool HasFled() const { return bFled; }
	EACEnemyMode GetMode() const { return Mode; }
	float GetPosture01() const { return MaxPosture > 0.0f ? Posture / MaxPosture : 0.0f; }
	float GetHealth01() const { return MaxHealth > 0.0f ? Health / MaxHealth : 0.0f; }
	/** What is left before he gives up or falls: 0 when the fight ends (a gunman yields at his flee health, not at 0;
	 *  his play, Nov 15 evening: "before his health depletes the cutscene cuts forward"). */
	float GetFightLeft01() const { const float Floor = FMath::Max(FleeHealth, 0.0f); return MaxHealth > Floor ? FMath::Clamp((Health - Floor) / (MaxHealth - Floor), 0.0f, 1.0f) : 0.0f; }
	int32 GetParriedCount() const { return ParriedCount; }
	const FString& GetCurrentLine() const { return CurrentLine; }
	double GetLineStamp() const { return LineStamp; }
	/** The blow being wound up or just delivered. */
	EACAttackKind GetAttackKind() const { return CurrentAttack() ? CurrentAttack()->Kind : EACAttackKind::Cut; }
	/** A shot being aimed: 0 when none, rising to 1 as it fires (the HUD draws the line of fire from it). */
	float ShotAim() const;
	float GetLineSeconds() const { return LineSeconds; }
	int32 GetStringIndex() const { return StringIndex; }
	/** Her line has been spoken and its time is over (a reply may follow it). */
	bool HasFinishedLine(const TCHAR* Words) const { return LinesSaid.Contains(Words) && CurrentLine == Words && FPlatformTime::Seconds() - LineStamp > LineSeconds - 0.4; }
	TSet<FString> LinesSaid;

	UPROPERTY(EditAnywhere, Category = "AC") TArray<FACAttackString> Strings;
	UPROPERTY(EditAnywhere, Category = "AC") float WalkSpeed = 170.0f;
	UPROPERTY(EditAnywhere, Category = "AC") float EngageRange = 185.0f;
	UPROPERTY(EditAnywhere, Category = "AC") float MaxHealth = 6.0f;
	/** Parried blows it takes to break the guard. 0: never breaks. */
	UPROPERTY(EditAnywhere, Category = "AC") float MaxPosture = 6.0f;
	UPROPERTY(EditAnywhere, Category = "AC") float BrokenTime = 2.6f;
	/** Strings run in order when true (a taught sequence); picked at random otherwise. */
	UPROPERTY(EditAnywhere, Category = "AC") bool bStringsInOrder = true;
	/** At no health this fighter sinks to her knees and stays (the scene goes on from there) instead of going down. */
	UPROPERTY(EditAnywhere, Category = "AC") bool bSpentBreaks = false;
	/** Stands and waits until the player comes this close. 0: always awake. */
	UPROPERTY(EditAnywhere, Category = "AC") float WakeRange = 900.0f;
	/** Shots do nothing (a scene rule: he will not fire on her). */
	UPROPERTY(EditAnywhere, Category = "AC") bool bImmuneToShots = false;
	/** Axon in the bedroom (his note 24, Nov 13 night): he turns every shot away but one to the legs, which drops him,
	 *  and he drags himself out by the door (CrawlTo). */
	bool bLegsOnly = false;
	FVector CrawlTo = FVector::ZeroVector;
	FVector CrawlLastWay = FVector::ZeroVector;
	/** Where he goes once through the door (the stair head), so a watched exit does not walk him into the landing's wall. */
	FVector CrawlThen = FVector::ZeroVector;
	/** His way out, point by point (his play, Nov 15 evening: from deep in the room he walked straight at the landing's
	 *  mark, through the wall beside the door): inside the door on its line, through it, the stair head. CrawlDoorLeg is
	 *  the point past the door; once beyond it and out of sight he is gone. Empty: the old straight line to CrawlTo. */
	TArray<FVector> CrawlPath;
	int32 CrawlDoorLeg = 0;
	bool IsCrawling() const { return bCrawling; }
	/** A shot he turned away (the bedroom's rule): the HUD marks his legs and the tip comes back. Real time. */
	double TurnedAwayReal = -100.0;
	/** What the last bullet that found him did, for the bar's word: 0 a graze, 1 a hit, 2 a steady shot, 3 his own sent back. Real time. */
	double HurtReal = -100.0;
	int32 HurtKind = 0;
	/** The roof (his play, Nov 15 evening: "he dies way too quick, the fight is too easy"): a plain shot that finds him
	 *  braced in his stance counts this much of itself; a steady shot, his bullet sent back, or one that catches him
	 *  reloading counts whole. 1: every shot whole (the bedroom, and ac.FightV1 1). */
	float PlainShotScale = 1.0f;
	/** The roof's duel: he reloads between strings and quickens past half (ac.FightV1 1: never). */
	bool bRoofRules = false;
	/** Reloading between strings: open, plain shots count whole and stagger him. */
	bool IsReloading() const;
	/** Past half of what he can take, the roof's Axon fires quicker and longer strings (set once). */
	bool IsQuickened() const { return bQuickened; }
	double QuickenedReal = -100.0;
	/** Fights with a pistol from a distance instead of closing in. */
	UPROPERTY(EditAnywhere, Category = "AC") bool bRanged = false;
	UPROPERTY(EditAnywhere, Category = "AC") float KeepDistance = 330.0f;

protected:
	virtual void OnStrideKey(int32 Step, int32 Count) override;

private:
	friend class FACIntegrationStateTest;
	void SetMode(EACEnemyMode NewMode);
	void BeginString();
	void BeginAttack();
	void Strike();
	void EndTurn();
	void Say(const FString& Words);
	const FACAttack* CurrentAttack() const;
	/** The run of blows being delivered: one of Strings, or the quick answer to a hammered guard. */
	const FACAttackString* CurrentString() const;
	void BeginCounter();
	/** Nothing left: down for good, or (the wife) to her knees while the scene takes over. */
	void Fall();
	/** She spends some of herself (on his guard, on a parry, on thin air). When it is all gone her guard breaks. */
	void Spend(float Amount, EACPose Clash);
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
	bool bLastBlocked = false;
	bool bSpent = false;
	bool bCountering = false;
	int32 BlocksInARow = 0;
	double RushUntil = -100.0;   // shot at from a distance: until then she closes the ground at a run
	double LastBlockStamp = -100.0;
	FACAttackString Counter;
	bool bSwingHeard = false;
	bool bIsDormant = false;
	bool bFled = false;
	bool bCrawling = false;
	double CrawlStamp = 0.0;
	int32 CrawlLeg = 0;
	FVector CrawlStart = FVector::ZeroVector;
	float CrawlStuckFor = 0.0f;
	bool bCrawlDoorOpened = false;
	double ReloadUntil = -100.0;
	bool bQuickened = false;
	/** The roof's quicker strings, past half (BeginGunman's, at a faster pace). */
	void Quicken();
	FTimerHandle FallSoundTimer;
	/** A blow that lands sends her back to the start of the same string: the lesson repeats. */
	bool bRepeatStringOnHit = false;
	EACPose BrokenClash = EACPose::E_Clash;
	FTransform StartTransform;
	FString CurrentLine;
	FString PendingLine;   // a line waiting for whoever is speaking to finish (one line at a time, his note 24)
	double LineStamp = -100.0;
	float LineSeconds = 3.4f;
};
