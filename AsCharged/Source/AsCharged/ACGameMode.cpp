#include "ACGameMode.h"

#include "ACCombatSubsystem.h"
#include "ACDirector.h"
#include "ACEnemy.h"
#include "ACHUD.h"
#include "ACLaunch.h"
#include "PipelineStateCache.h"
#include "ACPlayer.h"
#include "ACPlayerController.h"
#include "ACSoundBank.h"
#include "ACTuning.h"
#include "ACSettings.h"
#include "ACUpscale.h"
#include "EngineUtils.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	const float CutToRetake = 1.5f;   // real seconds on black before the next take
}

AACGameMode::AACGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = AACPlayer::StaticClass();
	PlayerControllerClass = AACPlayerController::StaticClass();
	HUDClass = AACHUD::StaticClass();
	TakeStamp = FPlatformTime::Seconds();
}

/**
 * The judges' machines are not this one. On the first launch the game measures the machine once
 * (about a second, under the title card) and picks the picture quality for it; the choice is saved.
 * The player can still change it while the game is held (1 2 3). -ACQuality=N forces a level for a test run.
 */
void AACGameMode::FitPictureToMachine()
{
	UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
	if (!Settings || GIsEditor)
	{
		return;
	}
	int32 Forced = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("ACQuality="), Forced))
	{
		Settings->SetOverallScalabilityLevel(FMath::Clamp(Forced, 0, 3));
		Settings->ApplyNonResolutionSettings();   // not saved: a test run leaves no trace
		return;
	}
	if (Settings->GetLastGPUBenchmarkResult() < 0.0f)
	{
		Settings->RunHardwareBenchmark(10, 1.0f, 1.0f);
		Settings->ApplyHardwareBenchmarkResults();   // sets each quality group from the measurement, and saves
		Settings->SetVSyncEnabled(true);             // a film with hard cuts should not tear
		Settings->ApplySettings(false);
	}
}

void AACGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	// What the launch's preparation missed shows here: pipelines the renderer had to make while the film ran.
	const FPSORuntimeCreationStats Stats = PipelineStateCache::GetPSORuntimeCreationStats();
	FACLaunch& Launch = FACLaunch::Get();
	Launch.Note(TEXT("pipelines made on demand by the end"), Stats.TotalPSOCreations);
	Launch.Note(TEXT("pipeline stalls by the end"), Stats.GraphicsPSOHitches + Stats.ComputePSOHitches);
	Launch.Save();
	Super::EndPlay(Reason);
}

void AACGameMode::StartPlay()
{
	FACLaunch::Get().Mark(TEXT("film map begins"));
	FitPictureToMachine();
	FACLaunch::Get().Mark(TEXT("picture fitted to the machine"));
	if (!GIsEditor)
	{
		ACUpscale::Start();   // DLSS where the machine has it, the engine's upscaler elsewhere
	}
	// Tuning switches do not carry over from the last session: every play starts as the game.
	CVarACStagePoseA->Set(-1, ECVF_SetByConsole);   // console priority, or a value typed last session would win
	CVarACStagePoseB->Set(-1, ECVF_SetByConsole);   // console priority, or a value typed last session would win
	CVarACAutoParry->Set(-1.0f, ECVF_SetByConsole);   // console priority, or a value typed last session would win
	CVarACGod->Set(0, ECVF_SetByConsole);   // console priority, or a value typed last session would win
	CVarACTimeScale->Set(1.0f, ECVF_SetByConsole);   // console priority, or a value typed last session would win
	CVarACBeat->Set(-1, ECVF_SetByConsole);   // console priority, or a value typed last session would win
	CVarACAutoPlay->Set(0, ECVF_SetByConsole);   // a test run must never leave the next play session playing itself
	CVarACAutoHuman->Set(0, ECVF_SetByConsole);

	// Pose dummies are for the editor's pose photographs; they have no place in the game.
	TArray<AActor*> Dummies;
	UGameplayStatics::GetAllActorsWithTag(this, TEXT("PoseDummy"), Dummies);
	for (AActor* Dummy : Dummies)
	{
		Dummy->Destroy();
	}
	Super::StartPlay();
	Director = GetWorld()->SpawnActor<AACDirector>();
	// Everything the player has chosen (or, on a first launch, what was measured for this machine) goes on now.
	static const TAutoConsoleVariable<int32> CVarNoSettings(TEXT("ac.NoSettings"), 0, TEXT("Testing: 1 leaves the player's settings unapplied at play start."));
	if (CVarNoSettings.GetValueOnGameThread() == 0)
	{
		FACSettings::Get().Start(GetWorld());
	}
}

float AACGameMode::WindowBonusFor(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AACGameMode* GameMode = World ? World->GetAuthGameMode<AACGameMode>() : nullptr;
	return GameMode ? GameMode->WindowBonus() : 0.0f;
}

float AACGameMode::TellBonusFor(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AACGameMode* GameMode = World ? World->GetAuthGameMode<AACGameMode>() : nullptr;
	return GameMode ? GameMode->TellBonus() : 0.0f;
}

float AACGameMode::TakeAge() const
{
	return static_cast<float>(FPlatformTime::Seconds() - TakeStamp);
}

float AACGameMode::DeadAge() const
{
	return DiedStamp < 0.0 ? -1.0f : static_cast<float>(FPlatformTime::Seconds() - DiedStamp);
}

void AACGameMode::PlayerDied()
{
	if (DiedStamp < 0.0)
	{
		DiedStamp = FPlatformTime::Seconds();
	}
}

void AACGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AACPlayer* Player = Cast<AACPlayer>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Player && !bHasCheckpoint)
	{
		SetCheckpoint(Player->GetActorTransform());
		TakeStamp = FPlatformTime::Seconds();
	}
	const int32 StageA = CVarACStagePoseA.GetValueOnGameThread();
	const int32 StageB = CVarACStagePoseB.GetValueOnGameThread();
	if (StageA >= 0 || StageB >= 0)
	{
		StagePoses(StageA, StageB);
	}
	else if (bStaging)
	{
		bStaging = false;
		if (Player)
		{
			Player->UnlockPose();
		}
		for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
		{
			It->UnlockPose();
			It->ResetForTake();
		}
		if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Combat->CancelExchange();
		}
	}
	// (A fall no longer retakes by itself: the player chooses, ChooseAfterFall. The practice room still does.)
	if (DiedStamp >= 0.0 && FPlatformTime::Seconds() - DiedStamp > CutToRetake && Director && Director->GetBeat() == EACBeat::Rehearsal)
	{
		Retake();
	}
}

void AACGameMode::StagePoses(int32 PoseA, int32 PoseB)
{
	// A tool for writing poses: both bodies held on chosen keys, facing each other, in the duel frame.
	AACPlayer* Player = Cast<AACPlayer>(UGameplayStatics::GetPlayerPawn(this, 0));
	const bool bWantBrother = CVarACStageWho.GetValueOnGameThread() == 1;
	AACEnemy* Other = nullptr;
	for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
	{
		const bool bIsBrother = It->ActorHasTag(TEXT("Brother"));
		const bool bIsCast = bIsBrother || It->ActorHasTag(TEXT("Wife"));
		if (bWantBrother ? bIsBrother : !bIsCast)
		{
			Other = *It;   // the brother, or the practice partner
		}
		else if (bIsCast)
		{
			It->SetDormant(true);
		}
	}
	if (Other && Other->IsDormant())
	{
		Other->SetDormant(false);
		Other->Hold(EACHeld::Pistol, EACHeld::None);
	}
	if (!Player || !Other)
	{
		return;
	}
	bStaging = true;
	const int32 Last = static_cast<int32>(EACPose::Count) - 1;
	const FVector Base = Checkpoint.GetLocation();
	const FVector Along = Checkpoint.GetRotation().GetForwardVector().GetSafeNormal2D();
	Player->SetActorLocationAndRotation(Base, Along.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
	Other->SetActorLocationAndRotation(Base + Along * CVarACStageGap.GetValueOnGameThread(), (-Along).Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
	Player->LockPose(static_cast<EACPose>(FMath::Clamp(PoseA, 0, Last)));
	Other->LockPose(static_cast<EACPose>(FMath::Clamp(PoseB, 0, Last)));
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->CutToPair(Player, Other, 0.0f, 1.0f);   // the pose stage is a tool: it always shows the side view
	}
}

bool AACGameMode::CanPrint() const
{
	// the third fall in this scene or later, in a fight that has a scene's end to go to
	if (!Director)
	{
		return false;
	}
	const EACBeat B = Director->GetBeat();
	const bool bFight = B == EACBeat::DuelOne || B == EACBeat::BrotherEnters || B == EACBeat::DuelTwo || B == EACBeat::Draws || B == EACBeat::DuelThree || B == EACBeat::RoofDuel;
	return bFight && Director->SlateTake >= 3;
}

void AACGameMode::ChooseAfterFall(int32 Choice)
{
	// Only a fallen take has a choice. The slate's keys wait for IsAwaitingChoice (its lines are up); the held
	// screen's "main menu" may come sooner, in the 1.5 s of CUT, and must still clear the take.
	if (DiedStamp < 0.0)
	{
		return;
	}
	const EACBeat Was = Director ? Director->GetBeat() : EACBeat::Title;
	UACSoundBank::StopVoice(this);
	Retake();
	if (!Director)
	{
		return;
	}
	if (Choice == 1)
	{
		// The fight from its first phase: the bedroom from her first blow, the roof from the top.
		const bool bBedroom = Was == EACBeat::DuelOne || Was == EACBeat::BrotherEnters || Was == EACBeat::DuelTwo || Was == EACBeat::Draws || Was == EACBeat::DuelThree;
		Director->GoTo(bBedroom ? EACBeat::DuelOne : Was);
	}
	else if (Choice == 2)
	{
		Director->GoTo(EACBeat::Title);
	}
	else if (Choice == 3)
	{
		// Print it: the scene as it ends (the bedroom: her fall; the roof: his)
		Director->MarkPrinted();   // the camera report marks it "P"
		const bool bBedroom = Was == EACBeat::DuelOne || Was == EACBeat::BrotherEnters || Was == EACBeat::DuelTwo || Was == EACBeat::Draws || Was == EACBeat::DuelThree;
		Director->GoTo(bBedroom ? EACBeat::WifeFalls : EACBeat::BrotherFalls);
	}
}

void AACGameMode::PracticeReset()
{
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->CancelExchange();
	}
	for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
	{
		It->ResetForTake();
	}
	if (AACPlayer* Player = Cast<AACPlayer>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Player->ResetForTake(Player->GetActorTransform());
		Player->SetAgency(EACAgency::Fight);
	}
	DiedStamp = -1.0;
	UACSoundBank::Play(this, TEXT("slate"), 0.9f);
}

static TAutoConsoleVariable<int32> CVarACRetakeEase(TEXT("ac.RetakeEase"), 0,
	TEXT("1: each retake quietly widened the parry window (+35 ms) and the warning (+30 ms), up to six, for the rest of the film (until Nov 15). 0: his ruling (Nov 14, 14:45): no silent easing; the skip is offered after the third fall, and help is the settings' own, chosen."));

void AACGameMode::Retake()
{
	DiedStamp = -1.0;
	++Take;
	if (CVarACRetakeEase.GetValueOnGameThread() != 0)
	{
		Assist = FMath::Min(Assist + 1, 6);   // six falls is the most the film asks of anyone before it gives all the help it has
	}
	TakeStamp = FPlatformTime::Seconds();
	if (!Director || Director->GetBeat() == EACBeat::Rehearsal)
	{
		UACSoundBank::Play(this, TEXT("slate"), 0.9f);   // in the film the slate's own clap is the sound
	}
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->CancelExchange();
		Combat->RestoreWalls();   // a take starts in a whole room, whatever the fall's last shot had lifted (Nov 15)
	}
	for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
	{
		It->ResetForTake();
	}
	if (AACPlayer* Player = Cast<AACPlayer>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Player->ResetForTake(Checkpoint);
	}
	if (Director && Director->GetBeat() != EACBeat::Rehearsal)
	{
		Director->RestartBeat();   // the scene is set again from its marks
		Director->ShowSlate(true);  // and the next take of it is slated (his note 14, Nov 14)
	}
}
