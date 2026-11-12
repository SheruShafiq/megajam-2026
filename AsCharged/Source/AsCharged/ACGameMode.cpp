#include "ACGameMode.h"

#include "ACCombatSubsystem.h"
#include "ACEnemy.h"
#include "ACHUD.h"
#include "ACPlayer.h"
#include "ACPlayerController.h"
#include "ACSoundBank.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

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

void AACGameMode::StartPlay()
{
	// Pose dummies are for the editor's pose photographs; they have no place in the game.
	TArray<AActor*> Dummies;
	UGameplayStatics::GetAllActorsWithTag(this, TEXT("PoseDummy"), Dummies);
	for (AActor* Dummy : Dummies)
	{
		Dummy->Destroy();
	}
	Super::StartPlay();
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
	if (DiedStamp >= 0.0 && FPlatformTime::Seconds() - DiedStamp > CutToRetake)
	{
		Retake();
	}
}

void AACGameMode::Retake()
{
	DiedStamp = -1.0;
	++Take;
	TakeStamp = FPlatformTime::Seconds();
	UACSoundBank::Play(this, TEXT("slate"), 0.9f);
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
		Player->ResetForTake(Checkpoint);
	}
}
