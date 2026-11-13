// Focused state checks in a transient world. Never opens play mode or advances a real game.
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "ACDirector.h"
#include "ACEnemy.h"
#include "ACPlayer.h"
#include "ACSoundBank.h"
#include "ACTuning.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACIntegrationStateTest, "AsCharged.Integration.RetryAndAudio",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FACIntegrationStateTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AACPlayer* Player = World->SpawnActor<AACPlayer>(Spawn);
	APlayerController* Controller = World->SpawnActor<APlayerController>(Spawn);
	AACEnemy* Wife = World->SpawnActor<AACEnemy>(Spawn);
	AACEnemy* Brother = World->SpawnActor<AACEnemy>(Spawn);
	AACDirector* Director = World->SpawnActor<AACDirector>(Spawn);
	if (!Player || !Controller || !Wife || !Brother || !Director)
	{
		AddError(TEXT("Could not create the isolated test cast"));
		return false;
	}
	Controller->Possess(Player);
	Director->Wife = Wife;
	Director->Brother = Brother;
	Director->LastBeatWish = CVarACBeat.GetValueOnGameThread();
	if (!TestTrue(TEXT("Test director finds its own player"), Director->Accused() == Player))
	{
		return false;
	}

	Director->GoTo(EACBeat::DuelTwo);
	Brother->bFled = true;
	Brother->SetDormant(true);
	Director->TickBeat(0.0f);
	TestTrue(TEXT("Phase two records the brother fleeing"), Director->bBrotherGone);
	Director->RestartBeat();
	TestFalse(TEXT("Phase two retry clears the old flee flag"), Director->bBrotherGone);
	TestFalse(TEXT("Phase two retry brings the brother back"), Brother->IsDormant());

	Director->GoTo(EACBeat::DuelThree, true);
	Brother->bFled = true;
	Brother->SetDormant(true);
	Director->TickBeat(0.0f);
	Brother->ResetForTake(); // GameMode resets the actors before asking the director to restore the scene.
	Director->RestartBeat();
	TestFalse(TEXT("Fleeing in a failed third phase is undone"), Director->bBrotherGone);
	TestFalse(TEXT("Brother present at checkpoint returns on retry"), Brother->IsDormant());

	Director->GoTo(EACBeat::DuelTwo);
	Director->GoTo(EACBeat::Draws, true);
	Brother->bFled = true; // Already fleeing when the held draw finishes, before the director observed it.
	Brother->SetDormant(true);
	Director->GoTo(EACBeat::DuelThree, true);
	TestTrue(TEXT("The draw captures a departure before phase three"), Director->bBrotherGone);
	Brother->ResetForTake();
	Director->RestartBeat();
	TestTrue(TEXT("Brother absent at checkpoint stays absent on retry"), Brother->IsDormant());
	Director->GoTo(EACBeat::DuelThree);
	TestFalse(TEXT("A fresh direct phase-three entry has no stale departure"), Brother->IsDormant());
	TestFalse(TEXT("The wife is active after phase-three entry"), Wife->IsDormant());

	Director->GoTo(EACBeat::DuelOne);
	Director->StepIndex = 1;
	Director->StepTime = 10.0f;
	Wife->Mode = EACEnemyMode::Broken;
	Player->Mode = EACPlayerMode::Dead;
	Director->Tick(0.0f);
	TestTrue(TEXT("Death holds the failed fight instead of advancing into the story"), Director->GetBeat() == EACBeat::DuelOne);
	TestEqual(TEXT("The failed scene clock stays put until retake"), Director->StepTime, 10.0f);

	Wife->bSpentBreaks = false;
	Wife->Fall();
	TestTrue(TEXT("A fall schedules its contact sound"), World->GetTimerManager().TimerExists(Wife->FallSoundTimer));
	Wife->ResetForTake();
	TestFalse(TEXT("Retry cancels the previous body's contact sound"), World->GetTimerManager().TimerExists(Wife->FallSoundTimer));
	Wife->Fall();
	Wife->SetDormant(true);
	TestFalse(TEXT("Leaving the stage cancels the contact sound"), World->GetTimerManager().TimerExists(Wife->FallSoundTimer));

	const uint32 OldGeneration = Player->CasingGeneration;
	Player->ResetForTake(FTransform::Identity);
	TestTrue(TEXT("Retry invalidates outstanding shell cues"), Player->CasingGeneration != OldGeneration);
	const uint32 RetryGeneration = Player->CasingGeneration;
	Player->SetAgency(EACAgency::None);
	TestTrue(TEXT("A story cut invalidates outstanding shell cues"), Player->CasingGeneration != RetryGeneration);

	UACSoundBank* Bank = NewObject<UACSoundBank>();
	Bank->Duck(Player, 10.0f);
	Bank->Duck(Player, 1.0f);
	TestTrue(TEXT("A short overlapping line keeps music down for the long line"), World->GetTimerManager().GetTimerRemaining(Bank->DuckTimer) > 9.0f);
	World->GetTimerManager().ClearTimer(Bank->DuckTimer);
	return true;
}
#endif
