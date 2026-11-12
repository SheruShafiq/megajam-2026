#include "ACDirector.h"

#include "ACCombatSubsystem.h"
#include "ACEnemy.h"
#include "ACExtra.h"
#include "ACGameMode.h"
#include "ACPlayer.h"
#include "ACSoundBank.h"
#include "ACTuning.h"
#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AACDirector::AACDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

void AACDirector::BeginPlay()
{
	Super::BeginPlay();
	LastReal = FPlatformTime::Seconds();
	for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("Wife")))
		{
			Wife = *It;
		}
	}
	for (TActorIterator<AACExtra> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("Judge")))
		{
			Judge = *It;
		}
		if (It->ActorHasTag(TEXT("BrotherStandIn")))
		{
			BrotherStandIn = *It;
		}
	}
	// A map without a court is a rehearsal room.
	const int32 Wish = CVarACBeat.GetValueOnGameThread();
	LastBeatWish = Wish;
	if (Wish >= 0 && Wish < static_cast<int32>(EACBeat::Count))
	{
		GoTo(static_cast<EACBeat>(Wish));
	}
	else
	{
		GoTo(Find(TEXT("Shot_CourtWide")) ? EACBeat::Title : EACBeat::Rehearsal);
	}
}

AACPlayer* AACDirector::Accused() const
{
	return Cast<AACPlayer>(UGameplayStatics::GetPlayerPawn(this, 0));
}

AActor* AACDirector::Find(FName Tag)
{
	if (TObjectPtr<AActor>* Known = Tagged.Find(Tag))
	{
		return Known->Get();
	}
	AActor* Found = nullptr;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Tag))
		{
			Found = *It;
			break;
		}
	}
	Tagged.Add(Tag, Found);
	return Found;
}

void AACDirector::Place(AActor* Who, FName MarkTag)
{
	const AActor* Mark = Find(MarkTag);
	if (!Who || !Mark)
	{
		return;
	}
	// Marks sit on the floor; bodies stand with their centre a half height above it.
	FVector Where = Mark->GetActorLocation();
	if (const ACharacter* Body = Cast<ACharacter>(Who))
	{
		Where.Z += Body->GetSimpleCollisionHalfHeight() + 2.0f;
	}
	Who->SetActorLocationAndRotation(Where, FRotator(0, Mark->GetActorRotation().Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
	if (APawn* Pawn = Cast<APawn>(Who))
	{
		if (AController* Controller = Pawn->GetController())
		{
			Controller->SetControlRotation(FRotator(-6.0f, Mark->GetActorRotation().Yaw, 0));
		}
	}
}

void AACDirector::Pose(AACFighter* Who, EACPose Key)
{
	if (Who)
	{
		Who->LockPose(Key);
	}
}

void AACDirector::Cut(FName ShotTag, FName FocusTag)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	AActor* Shot = Find(ShotTag);
	if (!PC || !Shot)
	{
		return;
	}
	bOwnsCamera = true;
	bBars = true;
	PC->SetViewTarget(Shot);
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->SetGameCameraCutThisFrame();
	}
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		const AActor* Focus = Find(FocusTag);
		Combat->LiftWallsBetween(Shot->GetActorLocation(), Focus ? Focus->GetActorLocation() + FVector(0, 0, 100) : Shot->GetActorLocation());
	}
}

void AACDirector::CutToPlayer()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->GetPawn())
	{
		return;
	}
	bOwnsCamera = false;
	bBars = false;
	PC->SetViewTarget(PC->GetPawn());
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->SetGameCameraCutThisFrame();
	}
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->RestoreWalls();
	}
}

void AACDirector::Gavel()
{
	UACSoundBank::Play(this, TEXT("gavel"), 1.0f);
	FlashStamp = FPlatformTime::Seconds();
}

bool AACDirector::OnButton()
{
	if (bWaitingForButton)
	{
		bPressed = true;
		return true;
	}
	// While the film holds the camera the accused has no hands: swallow the press.
	return bOwnsCamera;
}

void AACDirector::GoTo(EACBeat NewBeat)
{
	Beat = NewBeat;
	EnterBeat();
}

void AACDirector::RestartBeat()
{
	EnterBeat();
}

void AACDirector::EnterBeat()
{
	StepIndex = 0;
	StepTime = 0.0f;
	bPressed = false;
	bWaitingForButton = false;
	Black = 0.0f;
	ClearText();

	AACPlayer* Player = Accused();
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->CancelExchange();
	}
	// Everyone off the stage; each beat calls up who it needs.
	if (Player)
	{
		Player->UnlockPose();
		Player->SetAgency(EACAgency::None);
		Player->Hold(EACHeld::Pistol, EACHeld::SheathedSword);
	}
	if (Wife)
	{
		Wife->UnlockPose();
		Wife->SetDormant(true);
	}
	if (BrotherStandIn)
	{
		BrotherStandIn->SetActorHiddenInGame(true);
	}
	Pose(Judge, EACPose::Preside);

	AACGameMode* GameMode = GetWorld()->GetAuthGameMode<AACGameMode>();
	switch (Beat)
	{
	case EACBeat::Rehearsal:
		CutToPlayer();
		if (Player)
		{
			Player->SetAgency(EACAgency::Fight);
			Player->bGunAllowed = true;
			Player->bMeterEnabled = true;
		}
		break;

	case EACBeat::DuelOne:
		if (Player && Wife)
		{
			Place(Player, TEXT("Mark_BedroomEnter"));
			Place(Wife, TEXT("Mark_WifeStart"));
			Player->ResetForTake(Player->GetActorTransform());
			Player->SetAgency(EACAgency::Fight);
			Player->bGunAllowed = false;      // he will not raise it at her
			Player->bMeterEnabled = false;
			Wife->SetDormant(false);
			Wife->BeginPhaseOne();
			if (GameMode)
			{
				GameMode->SetCheckpoint(Player->GetActorTransform());
			}
		}
		CutToPlayer();
		break;

	default:
		break;
	}
}

void AACDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// The film's clock runs at the base game speed, never at hitstop speed.
	const double Now = FPlatformTime::Seconds();
	const float Base = FMath::Clamp(CVarACTimeScale.GetValueOnGameThread(), 0.01f, 4.0f);
	const float Step = FMath::Min(static_cast<float>(Now - LastReal), 0.35f) * Base;
	LastReal = Now;

	const int32 Wish = CVarACBeat.GetValueOnGameThread();
	if (Wish != LastBeatWish)
	{
		LastBeatWish = Wish;
		if (Wish >= 0 && Wish < static_cast<int32>(EACBeat::Count))
		{
			GoTo(static_cast<EACBeat>(Wish));
		}
	}

	StepTime += Step;
	TickBeat(Step);
}

void AACDirector::TickBeat(float Step)
{
	AACPlayer* Player = Accused();
	bWaitingForButton = false;

	switch (Beat)
	{
	case EACBeat::Title:
		Black = 1.0f;
		Card(TEXT(""), TEXT("AS CHARGED"));
		if (After(1.2f))
		{
			Prompt = TEXT("SPACE");
			bWaitingForButton = true;
			if (bPressed)
			{
				Gavel();
				GoTo(EACBeat::CourtOpen);
			}
		}
		break;

	case EACBeat::CourtOpen:
		if (StepIndex == 0)
		{
			Place(Player, TEXT("Mark_Dock"));
			Pose(Player, EACPose::Idle);
			Cut(TEXT("Shot_CourtWide"), TEXT("Mark_Dock"));
			NextStep();
		}
		else if (StepIndex == 1 && After(1.4f))
		{
			Say(TEXT("THE COURT"), TEXT("The accused will stand and hear the charges."));
			NextStep();
		}
		else if (StepIndex == 2 && After(3.4f))
		{
			GoTo(EACBeat::Charge1);
		}
		break;

	case EACBeat::Charge1:
	case EACBeat::Charge2:
	case EACBeat::Charge3:
		if (StepIndex == 0)
		{
			Place(Player, TEXT("Mark_Dock"));
			Pose(Player, EACPose::Idle);
			Cut(TEXT("Shot_CourtBench"), TEXT("Mark_Judge"));
			Say(TEXT(""), TEXT(""));
			if (Beat == EACBeat::Charge1) { Card(TEXT("COUNT ONE"), TEXT("The murder of his wife.")); }
			if (Beat == EACBeat::Charge2) { Card(TEXT("COUNT TWO"), TEXT("The murder of his brother.")); }
			if (Beat == EACBeat::Charge3) { Card(TEXT("COUNT THREE"), TEXT("The burning of the house they shared.")); }
			NextStep();
		}
		else if (StepIndex == 1 && After(1.9f))
		{
			Pose(Judge, EACPose::GavelUp);   // the wind-up: the cut is coming
			NextStep();
		}
		else if (StepIndex == 2 && After(0.9f))
		{
			Gavel();
			GoTo(Beat == EACBeat::Charge1 ? EACBeat::Fragment1 : (Beat == EACBeat::Charge2 ? EACBeat::Fragment2 : EACBeat::Fragment3));
		}
		break;

	case EACBeat::Fragment1:
		// She is on her knees, one hand up. He stands over her with the blade drawn. That is all the court sees.
		if (StepIndex == 0)
		{
			if (Wife)
			{
				Wife->SetDormant(false);
				Place(Wife, TEXT("Mark_Frag1_Wife"));
				Wife->Hold(EACHeld::None, EACHeld::None);
				Pose(Wife, EACPose::Plead);
			}
			if (Player)
			{
				Place(Player, TEXT("Mark_Frag1_Accused"));
				Player->Hold(EACHeld::Sword, EACHeld::None);
				Pose(Player, EACPose::E_HeavyWindup);
			}
			Cut(TEXT("Shot_Frag1"), TEXT("Mark_Frag1_Wife"));
			NextStep();
		}
		else if (StepIndex == 1)
		{
			if (After(0.9f))
			{
				Prompt = TEXT("SPACE");
				bWaitingForButton = true;
				if (bPressed)
				{
					Prompt.Reset();
					Pose(Player, EACPose::E_HeavyTell);
					UACSoundBank::Play(this, TEXT("swing"), 0.8f, 0.8f);
					NextStep();
				}
			}
		}
		else if (StepIndex == 2 && After(0.16f))
		{
			Gavel();   // the cut lands before the blow
			GoTo(EACBeat::Charge2);
		}
		break;

	case EACBeat::Fragment2:
		// His brother, backed to the roof's edge. He has the pistol up.
		if (StepIndex == 0)
		{
			if (BrotherStandIn)
			{
				BrotherStandIn->SetActorHiddenInGame(false);
				Place(BrotherStandIn, TEXT("Mark_Frag2_Brother"));
				Pose(BrotherStandIn, EACPose::Edge);
			}
			if (Player)
			{
				Place(Player, TEXT("Mark_Frag2_Accused"));
				Pose(Player, EACPose::Aim);
			}
			Cut(TEXT("Shot_Frag2"), TEXT("Mark_Frag2_Brother"));
			NextStep();
		}
		else if (StepIndex == 1)
		{
			if (After(0.9f))
			{
				Prompt = TEXT("SPACE");
				bWaitingForButton = true;
				if (bPressed)
				{
					Prompt.Reset();
					UACSoundBank::Play(this, TEXT("pistol"), 1.0f);
					Gavel();   // the shot and the gavel are one sound
					GoTo(EACBeat::Charge3);
				}
			}
		}
		break;

	case EACBeat::Fragment3:
		// The house behind him. One step, and it burns.
		if (StepIndex == 0)
		{
			if (Player)
			{
				Place(Player, TEXT("Mark_Frag3_Accused"));
				Player->Hold(EACHeld::None, EACHeld::None);
				Pose(Player, EACPose::Idle);
			}
			Cut(TEXT("Shot_Frag3"), TEXT("Mark_Frag3_Accused"));
			NextStep();
		}
		else if (StepIndex == 1)
		{
			if (After(0.9f))
			{
				Prompt = TEXT("SPACE");
				bWaitingForButton = true;
				if (bPressed)
				{
					Prompt.Reset();
					Pose(Player, EACPose::Walk0);
					NextStep();
				}
			}
		}
		else if (StepIndex == 2 && After(0.3f))
		{
			Gavel();
			GoTo(EACBeat::CourtTurn);
		}
		break;

	case EACBeat::CourtTurn:
		if (StepIndex == 0)
		{
			Place(Player, TEXT("Mark_Dock"));
			if (Player)
			{
				Player->Hold(EACHeld::None, EACHeld::None);
			}
			Pose(Player, EACPose::Idle);
			Cut(TEXT("Shot_CourtDock"), TEXT("Mark_Dock"));
			Say(TEXT("THE COURT"), TEXT("The court has seen what it needs to see."));
			NextStep();
		}
		else if (StepIndex == 1 && After(3.2f))
		{
			Gavel();
			ClearText();
			Black = 1.0f;
			Card(TEXT("That is the cut the court was shown."), TEXT(""));
			NextStep();
		}
		else if (StepIndex == 2)
		{
			Black = 1.0f;
			if (After(2.6f))
			{
				Card(TEXT("This is the night, uncut."), TEXT("THE DIRECTOR'S CUT"));
			}
			if (After(5.6f))
			{
				Gavel();
				GoTo(EACBeat::DuelOne);
			}
		}
		break;

	case EACBeat::DuelOne:
		if (Wife && Wife->IsBroken() && StepIndex == 0)
		{
			NextStep();
		}
		else if (StepIndex == 1 && After(2.2f))
		{
			GoTo(EACBeat::ToBeShot);
		}
		break;

	case EACBeat::ToBeShot:
		if (StepIndex == 0)
		{
			if (Player)
			{
				Player->SetAgency(EACAgency::None);
			}
			bOwnsCamera = true;
			Black = 1.0f;
			Card(TEXT("SCENES STILL TO SHOOT"), TEXT("The brother. The roof. The fire. The last charge. The verdict."));
			NextStep();
		}
		else
		{
			Black = 1.0f;
			if (After(4.0f))
			{
				GoTo(EACBeat::End);
			}
		}
		break;

	case EACBeat::End:
		Black = 1.0f;
		bOwnsCamera = true;
		Card(TEXT(""), TEXT("AS CHARGED"));
		break;

	default:
		break;
	}
}
