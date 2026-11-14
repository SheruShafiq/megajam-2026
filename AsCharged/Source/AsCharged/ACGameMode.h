#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ACGameMode.generated.h"

class AACDirector;

/**
 * Failure is a retake. When the accused falls, the scene is cut and shot again: TAKE 2, TAKE 3...
 */
UCLASS()
class ASCHARGED_API AACGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AACGameMode();
	virtual void Tick(float DeltaSeconds) override;
	virtual void StartPlay() override;
	/** First launch only: measures the machine and picks the picture quality. It holds the game still for seconds,
	 *  so the boot map calls it while a card stands still. */
	static void FitPictureToMachine();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	void PlayerDied();
	/** The practice room's new take (T): both fighters set again, with no take counted and no help earned. */
	void PracticeReset();
	void SetCheckpoint(const FTransform& Start) { Checkpoint = Start; bHasCheckpoint = true; }

	int32 GetTake() const { return Take; }
	/** After the third fall in a scene the slate offers to print it (his decision, Nov 14). */
	bool CanPrint() const;
	/** Extra seconds on the parry window, earned by falling. A player who needs it gets to the ending. */
	float WindowBonus() const { return 0.035f * FMath::Max(Assist, AssistFloor); }
	float TellBonus() const { return 0.03f * FMath::Max(Assist, AssistFloor); }
	/** The player's own choice of help (settings): this many steps from the first blow on. */
	void SetAssistFloor(int32 Steps) { AssistFloor = FMath::Clamp(Steps, 0, 6); }
	/** The same numbers for anyone who only has the world. */
	static float WindowBonusFor(const UObject* WorldContext);
	static float TellBonusFor(const UObject* WorldContext);
	AACDirector* GetDirector() const { return Director; }
	/** Real seconds since the current take began. */
	float TakeAge() const;
	/** Real seconds since the accused fell, or -1. */
	float DeadAge() const;
	/** After a fall, the player chooses (Nov 13, the human: "give me an option to retry, quit to menu or retry from which
	 *  phase"): 0 this take again from the checkpoint, 1 the whole fight from its first phase, 2 back to the title. */
	bool IsAwaitingChoice() const { return DiedStamp >= 0.0 && FPlatformTime::Seconds() - DiedStamp > 1.5; }
	void ChooseAfterFall(int32 Choice);

private:
	void Retake();

	FTransform Checkpoint;
	bool bHasCheckpoint = false;
	int32 Take = 1;
	int32 Assist = 0;
	int32 AssistFloor = 0;
	double TakeStamp = 0.0;
	double DiedStamp = -1.0;
	bool bStaging = false;
	UPROPERTY() TObjectPtr<AACDirector> Director;
	void StagePoses(int32 PoseA, int32 PoseB);
};
