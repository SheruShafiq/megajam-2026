#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ACLaunch.generated.h"

/**
 * What one launch did, in seconds since the process began.
 *
 * The human's first launch on his own laptop was "a good 6 seconds" of black, and then the game "popped into
 * existence" (Nov 12). Nothing about a launch is believed again until it has been timed: every stage says when it
 * happened, and the slowest frame the player was shown in each stage is kept. One block per launch is added to
 * Saved/PlayNotes/launch.txt.
 */
class FACLaunch
{
public:
	static FACLaunch& Get();

	/** Seconds since the process began, kept under a name the first time it is said. */
	void Mark(const TCHAR* What);
	/** A number worth keeping with the launch: how many shaders were still being prepared, how many came late. */
	void Note(const TCHAR* What, double Value);
	/** A frame was drawn during this stage of the launch: the slowest is the stall a person would see. */
	void Frame(const TCHAR* Stage, double Seconds);
	/** Writes the block (again, if called again: the film adds its own numbers when it ends). */
	void Save();

	/** True once the boot map has run in this process: the film's map then prepares itself before its title takes a key. */
	bool bBooted = false;
	/** How much of the film's level has come in, 0..1, for the rule under the title on the boot map. */
	float LevelLoaded = 0.0f;

private:
	TArray<TPair<FString, double>> Marks;
	TArray<TPair<FString, double>> Notes;
	TArray<TPair<FString, double>> Slowest;
	FString Stamp;
};

/** One card of the boot: a small line over a large one. Either may be empty. */
struct FACBootCard
{
	const TCHAR* Small;
	const TCHAR* Large;
};

/**
 * The first map of the game is nearly empty and this is its game mode. It shows the cards while the film's map
 * loads behind them, then the title, then travels. The engine's own loading screen is not used: in a packaged
 * build of this engine it crashed at launch (see AsCharged.cpp).
 */
UCLASS()
class ASCHARGED_API AACBootMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AACBootMode();
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// --- what the HUD draws
	int32 Card = -1;           // which card is up; -1: none
	float CardAlpha = 0.0f;    // 0..1
	bool bTitle = false;       // the cards are over: the title, with the rule filling
	float TitleAlpha = 0.0f;
	static int32 NumCards();
	static const FACBootCard& GetCard(int32 Index);

private:
	void MainLoaded(const FName& PackageName, UPackage* Package, EAsyncLoadingResult::Type Result);
	void Travel();
	bool AnyKey() const;

	double CardBegan = -1.0;   // real seconds; -1: no card has begun
	double TitleBegan = -1.0;
	int32 FramesShown = 0;
	bool bMainLoaded = false;
	bool bMainFailed = false;
	bool bTravelling = false;
	bool bAuto = false;        // a test run: the cards are short
	UPROPERTY() TObjectPtr<UPackage> MainPackage;
};
