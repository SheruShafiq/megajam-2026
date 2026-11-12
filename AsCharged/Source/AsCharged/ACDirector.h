#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACPoses.h"
#include "ACDirector.generated.h"

class AACEnemy;
class AACExtra;
class AACFighter;
class AACPlayer;

/** The film, beat by beat. The order here is the order of the game. */
UENUM()
enum class EACBeat : uint8
{
	Rehearsal,     // the practice room: free play, outside the film
	Title,
	// --- the cut the court is shown
	CourtOpen,
	Charge1,
	Fragment1,     // his wife, on her knees
	Charge2,
	Fragment2,     // his brother, at the roof's edge
	Charge3,
	Fragment3,     // the house, alight
	CourtTurn,
	// --- the director's cut
	DuelOne,       // she attacks; he will not strike
	ToBeShot,      // scenes not built yet
	End,
	Count,
};

/**
 * The director: runs the film as a line of beats, each a few numbered steps.
 * Everything that moves between scenes is a hard cut; the gavel is the cut you can hear.
 */
UCLASS()
class ASCHARGED_API AACDirector : public AActor
{
	GENERATED_BODY()

public:
	AACDirector();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void GoTo(EACBeat NewBeat);
	/** The accused fell: shoot the beat again. */
	void RestartBeat();
	/** The one button. True if the film used the press (the player has no body to give it to). */
	bool OnButton();

	EACBeat GetBeat() const { return Beat; }
	bool OwnsCamera() const { return bOwnsCamera; }

	// --- what the HUD draws
	FString CardSmall;      // "COUNT ONE"
	FString CardLarge;      // "The murder of his wife."
	FString Speaker;
	FString Line;
	FString Prompt;
	float Black = 0.0f;     // 0..1 over the picture
	bool bBars = false;     // film bars
	double FlashStamp = -100.0;   // real seconds of the last gavel

private:
	void EnterBeat();
	void TickBeat(float Step);
	void NextStep() { ++StepIndex; StepTime = 0.0f; bPressed = false; }
	bool After(float Seconds) const { return StepTime >= Seconds; }
	void Card(const TCHAR* Small, const TCHAR* Large) { CardSmall = Small; CardLarge = Large; }
	void Say(const TCHAR* Who, const TCHAR* What) { Speaker = Who; Line = What; }
	void ClearText() { CardSmall.Reset(); CardLarge.Reset(); Speaker.Reset(); Line.Reset(); Prompt.Reset(); }
	void Gavel();
	/** Hard cut to a camera placed in the set, looking at a mark; walls in the way are lifted out. */
	void Cut(FName ShotTag, FName FocusTag);
	void CutToPlayer();
	AActor* Find(FName Tag);
	void Place(AActor* Who, FName MarkTag);
	void Pose(AACFighter* Who, EACPose Key);
	AACPlayer* Accused() const;

	EACBeat Beat = EACBeat::Count;
	int32 StepIndex = 0;
	float StepTime = 0.0f;
	bool bPressed = false;
	bool bWaitingForButton = false;
	bool bOwnsCamera = false;
	double LastReal = 0.0;
	int32 LastBeatWish = -1;

	UPROPERTY() TMap<FName, TObjectPtr<AActor>> Tagged;
	UPROPERTY() TObjectPtr<AACEnemy> Wife;
	UPROPERTY() TObjectPtr<AACExtra> Judge;
	UPROPERTY() TObjectPtr<AACExtra> BrotherStandIn;
};
