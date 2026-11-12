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

	void PlayerDied();
	void SetCheckpoint(const FTransform& Start) { Checkpoint = Start; bHasCheckpoint = true; }

	int32 GetTake() const { return Take; }
	AACDirector* GetDirector() const { return Director; }
	/** Real seconds since the current take began. */
	float TakeAge() const;
	/** Real seconds since the accused fell, or -1. */
	float DeadAge() const;

private:
	void Retake();

	FTransform Checkpoint;
	bool bHasCheckpoint = false;
	int32 Take = 1;
	double TakeStamp = 0.0;
	double DiedStamp = -1.0;
	bool bStaging = false;
	UPROPERTY() TObjectPtr<AACDirector> Director;
	void StagePoses(int32 PoseA, int32 PoseB);
};
