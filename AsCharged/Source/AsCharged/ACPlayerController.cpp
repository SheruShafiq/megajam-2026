#include "ACPlayerController.h"
#include "ACCharge.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "UnrealClient.h"
#include "ACMenuSurface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ACUpscale.h"

#include "ACDirector.h"
#include "ACEnemy.h"
#include "ACGameMode.h"
#include "ACPlayer.h"
#include "ACHUD.h"
#include "ACSettings.h"
#include "ACSoundBank.h"
#include "Containers/Ticker.h"
#include "ACTuning.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "ACMenuSurface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/App.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"

AACPlayerController::AACPlayerController()
{
	static ConstructorHelpers::FObjectFinder<UInputAction> Move(TEXT("/Game/Input/IA_Move.IA_Move"));
	static ConstructorHelpers::FObjectFinder<UInputAction> Look(TEXT("/Game/Input/IA_Look.IA_Look"));
	static ConstructorHelpers::FObjectFinder<UInputAction> LookStick(TEXT("/Game/Input/IA_LookStick.IA_LookStick"));
	static ConstructorHelpers::FObjectFinder<UInputAction> Aim(TEXT("/Game/Input/IA_Aim.IA_Aim"));
	static ConstructorHelpers::FObjectFinder<UInputAction> Sprint(TEXT("/Game/Input/IA_Sprint.IA_Sprint"));
	static ConstructorHelpers::FObjectFinder<UInputAction> Fire(TEXT("/Game/Input/IA_Fire.IA_Fire"));
	static ConstructorHelpers::FObjectFinder<UInputAction> Parry(TEXT("/Game/Input/IA_Parry.IA_Parry"));
	MoveAction = Move.Object;
	LookAction = Look.Object;
	LookStickAction = LookStick.Object;
	AimAction = Aim.Object;
	SprintAction = Sprint.Object;
	FireAction = Fire.Object;
	ParryAction = Parry.Object;
}

void AACPlayerController::BuildMappings()
{
	Mapping = NewObject<UInputMappingContext>(this, TEXT("ACKeys"));

	// A key gives (1,0,0). Negate flips it; swizzle moves it from X to Y. Negate first, then swizzle.
	auto MapKeyAxis = [this](const UInputAction* Action, const FKey& Key, bool bToY, bool bNegate)
	{
		FEnhancedActionKeyMapping& Entry = Mapping->MapKey(Action, Key);
		if (bNegate)
		{
			Entry.Modifiers.Add(NewObject<UInputModifierNegate>(Mapping));
		}
		if (bToY)
		{
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Mapping);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			Entry.Modifiers.Add(Swizzle);
		}
	};

	MapKeyAxis(MoveAction, EKeys::W, true, false);
	MapKeyAxis(MoveAction, EKeys::S, true, true);
	MapKeyAxis(MoveAction, EKeys::D, false, false);
	MapKeyAxis(MoveAction, EKeys::A, false, true);
	Mapping->MapKey(MoveAction, EKeys::Gamepad_Left2D);

	Mapping->MapKey(LookAction, EKeys::Mouse2D);
	Mapping->MapKey(LookStickAction, EKeys::Gamepad_Right2D);

	Mapping->MapKey(AimAction, EKeys::RightMouseButton);
	Mapping->MapKey(AimAction, EKeys::Gamepad_LeftTrigger);
	Mapping->MapKey(FireAction, EKeys::LeftMouseButton);
	Mapping->MapKey(FireAction, EKeys::Gamepad_RightTrigger);
	Mapping->MapKey(ParryAction, EKeys::SpaceBar);
	Mapping->MapKey(ParryAction, EKeys::Gamepad_RightShoulder);
	Mapping->MapKey(ParryAction, EKeys::Gamepad_FaceButton_Bottom);
	Mapping->MapKey(SprintAction, EKeys::LeftShift);
	Mapping->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);
}

void AACPlayerController::BeginPlay()
{
	Super::BeginPlay();

	BuildMappings();
	if (const ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Input = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Input->AddMappingContext(Mapping, 0);
		}
	}
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
	// His note 27 (Nov 13 night): the mouse sometimes stopped at the screen's edge (he plays over a streamed display):
	// it is captured and held inside the game's window, always.
	if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
	{
		Viewport->SetMouseLockMode(EMouseLockMode::LockAlways);
		Viewport->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown);
		Viewport->SetHideCursorDuringCapture(true);
	}

	// A self-play test (-ACAutoPlay) takes no keys or mouse from the machine it runs on. The test window comes
	// up in front of whatever a person at that machine is doing, and their typing went into it: P and Escape
	// hold the film, and a held film never reaches the end card. Two test runs were lost that way on Nov 12,
	// both while the human was at the keyboard. The test's own hand calls the game directly and is not affected.
	if (FParse::Param(FCommandLine::Get(), TEXT("ACAutoPlay")))
	{
		DisableInput(this);
	}
	// -ACMarkTest: the test presses the mark once, so a packaged build proves that the note and its picture
	// reach the disk before a person relies on them for a whole play session.
	if (FParse::Param(FCommandLine::Get(), TEXT("ACMarkTest")))
	{
		FTimerHandle Once;
		GetWorldTimerManager().SetTimer(Once, this, &AACPlayerController::OnMarkKey, 27.3f, false);
	}
}

void AACPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input)
	{
		return;
	}
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AACPlayerController::OnMove);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AACPlayerController::OnLook);
	Input->BindAction(LookStickAction, ETriggerEvent::Triggered, this, &AACPlayerController::OnLookStick);
	Input->BindAction(AimAction, ETriggerEvent::Started, this, &AACPlayerController::OnAimStart);
	Input->BindAction(AimAction, ETriggerEvent::Completed, this, &AACPlayerController::OnAimEnd);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &AACPlayerController::OnSprintStart);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &AACPlayerController::OnSprintEnd);
	Input->BindAction(FireAction, ETriggerEvent::Started, this, &AACPlayerController::OnFire);
	Input->BindAction(ParryAction, ETriggerEvent::Started, this, &AACPlayerController::OnParry);
	Input->BindAction(ParryAction, ETriggerEvent::Completed, this, &AACPlayerController::OnParryEnd);

	// Pause and quit are plain keys that also work while paused. P is bound in BindMenuKeys: on a fall's slate it
	// prints the take, and two bindings of one key both fire (Codex, Nov 15: the print went on under a held film).
	for (const FKey& Key : { EKeys::Escape, EKeys::Gamepad_Special_Right })
	{
		InputComponent->BindKey(Key, IE_Pressed, this, &AACPlayerController::OnPauseKey).bExecuteWhenPaused = true;
	}
	BindMenuKeys();
	InputComponent->BindKey(EKeys::M, IE_Pressed, this, &AACPlayerController::OnMarkKey).bExecuteWhenPaused = true;
	// F: the film's button, interaction (his note 5, Nov 14); Space stays the knife's parry
	InputComponent->BindKey(EKeys::F, IE_Pressed, this, &AACPlayerController::OnInteractKey);
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Top, IE_Pressed, this, &AACPlayerController::OnInteractKey);
	for (const FKey& Key : { EKeys::Q, EKeys::Gamepad_Special_Left })
	{
		InputComponent->BindKey(Key, IE_Pressed, this, &AACPlayerController::OnQuitKey).bExecuteWhenPaused = true;
	}
}

void AACPlayerController::OnMove(const FInputActionValue& Value)
{
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		Body->InputMove(Value.Get<FVector2D>());
	}
}

void AACPlayerController::OnLook(const FInputActionValue& Value)
{
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		FVector2D Turn = Value.Get<FVector2D>() * MouseDegreesPerUnit * CVarACMouseSens.GetValueOnGameThread();
		Turn.Y *= FACSettings::Get().Choice(TEXT("invert")) > 0 ? -1.0f : 1.0f;
		Body->InputLook(Turn);
	}
}

void AACPlayerController::OnLookStick(const FInputActionValue& Value)
{
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		// Real time, so the camera still turns at full speed in slow motion.
		const float Seconds = GetWorld() ? GetWorld()->GetDeltaSeconds() / FMath::Max(GetWorld()->GetWorldSettings()->GetEffectiveTimeDilation(), 0.01f) : 0.0f;
		FVector2D Turn = Value.Get<FVector2D>() * StickDegreesPerSecond * FACSettings::Get().Value(TEXT("stick"), 1.0f) * FMath::Min(Seconds, 0.05f);
		Turn.Y *= FACSettings::Get().Choice(TEXT("invert")) > 0 ? -1.0f : 1.0f;
		Body->InputLook(Turn);
	}
}

void AACPlayerController::OnAimStart(const FInputActionValue& Value)
{
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		// His note 26 (Nov 13 night): the right mouse aims, always; the knife's parry is Space. Hold, or (settings) press
		// once to raise the pistol and again to lower it.
		const bool bLatch = FACSettings::Get().Choice(TEXT("aimmode")) > 0;
		bAimLatched = bLatch ? !bAimLatched : false;
		Body->InputAimHold(bLatch ? bAimLatched : true);
	}
}

void AACPlayerController::OnAimEnd(const FInputActionValue& Value)
{
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		if (FACSettings::Get().Choice(TEXT("aimmode")) == 0)
		{
			Body->InputAimHold(false);
		}
	}
}

void AACPlayerController::OnSprintStart(const FInputActionValue& Value)
{
	AACCharge::Dash(this);   // the last charge: a press of Shift is a dash; held, he runs as anywhere (lane/charge)
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		Body->InputSprint(true);
	}
}

void AACPlayerController::OnSprintEnd(const FInputActionValue& Value)
{
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		Body->InputSprint(false);
	}
}

// His play, Nov 15 evening: "I paused on the Vee shoot scene in court, resumed it, and I assume my resume click shot her"
// (and Axon). The click that resumes is the menu's; for a moment after the film comes back it fires nothing.
static double GResumedAt = -10.0;
static bool GQuitting = false;
bool AACPlayerController::IsQuitting() { return GQuitting; }

void AACPlayerController::OnFire(const FInputActionValue& Value)
{
	if (IsPaused() || FPlatformTime::Seconds() - GResumedAt < 0.4)
	{
		return;
	}
	// A click on a fall's slate is always "another take", before the film can claim the press: a fall inside a story
	// shot left the film owning the button, and the click was swallowed (Nov 15).
	if (AACGameMode* Mode = GetWorld()->GetAuthGameMode<AACGameMode>(); Mode && Mode->IsAwaitingChoice())
	{
		Mode->ChooseAfterFall(0);   // a click after a fall: this take again
		return;
	}
	if (FilmTakesButton(TEXT("LMB")))
	{
		return;
	}
	if (AACCharge::Primary(this))
	{
		return;   // the last charge has its own hands (lane/charge)
	}
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		Body->InputPrimary();
	}
}

void AACPlayerController::SetQuality(int32 Level)
{
	// Only while the game is held, so the keys mean nothing during play.
	if (!IsPaused())
	{
		return;
	}
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		Settings->SetOverallScalabilityLevel(Level);   // 1 medium, 2 high, 3 epic
		Settings->ApplyNonResolutionSettings();
		Settings->SaveSettings();
	}
	ACUpscale::Reapply();   // the quality level sets the render resolution; DLSS keeps its own share
}

void AACPlayerController::OnToggleUpscale()
{
	if (IsPaused())
	{
		ACUpscale::Toggle();
	}
}

void AACPlayerController::OnQualityLow() { SetQuality(1); }
void AACPlayerController::OnQualityMid() { SetQuality(2); }
void AACPlayerController::OnQualityHigh() { SetQuality(3); }

void AACPlayerController::BindMenuKeys()
{
	// These keys do nothing unless the film is held. None of them is consumed, so W A S D still walk.
	const auto Bind = [this](const FKey& Key, EInputEvent Event, TFunction<void()> Do)
	{
		FInputKeyBinding Binding(FInputChord(Key), Event);
		Binding.bExecuteWhenPaused = true;
		Binding.bConsumeInput = false;
		Binding.KeyDelegate.GetDelegateForManualSet().BindLambda([Do]() { Do(); });
		InputComponent->KeyBindings.Add(Binding);
	};
	const auto Menu = [this, Bind](std::initializer_list<FKey> Keys, EACMenuKey What, EInputEvent Event = IE_Pressed)
	{
		for (const FKey& Key : Keys)
		{
			Bind(Key, Event, [What]() { FACMenu::Get().Key(What); });
		}
	};
	Menu({ EKeys::W, EKeys::Up, EKeys::Gamepad_DPad_Up }, EACMenuKey::Up);
	Menu({ EKeys::Down, EKeys::Gamepad_DPad_Down }, EACMenuKey::Down);
	Menu({ EKeys::A, EKeys::Left, EKeys::Gamepad_DPad_Left }, EACMenuKey::Left);
	Menu({ EKeys::D, EKeys::Right, EKeys::Gamepad_DPad_Right }, EACMenuKey::Right);
	Menu({ EKeys::E, EKeys::Gamepad_RightShoulder }, EACMenuKey::PageNext);
	Menu({ EKeys::Gamepad_LeftShoulder }, EACMenuKey::PagePrev);
	Menu({ EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom }, EACMenuKey::Accept);
	Menu({ EKeys::Tab, EKeys::Gamepad_FaceButton_Top }, EACMenuKey::Preview);
	Menu({ EKeys::F, EKeys::Gamepad_FaceButton_Left }, EACMenuKey::Mode);
	Menu({ EKeys::R }, EACMenuKey::Reset);
	Menu({ EKeys::C, EKeys::Gamepad_RightTrigger }, EACMenuKey::CompareDown);
	Menu({ EKeys::C, EKeys::Gamepad_RightTrigger }, EACMenuKey::CompareUp, IE_Released);
	Bind(EKeys::Gamepad_FaceButton_Right, IE_Pressed, []() { FACMenu::Get().Key(EACMenuKey::Back); });
	// R reloads the pistol in play (in the settings it puts a value back).
	for (const FKey& Key : { EKeys::R, EKeys::Gamepad_FaceButton_Left })
	{
		Bind(Key, IE_Pressed, [this]()
		{
			AACPlayer* Body = Cast<AACPlayer>(GetPawn());
			if (Body && !IsPaused() && !FACMenu::Get().IsOpen())
			{
				Body->InputReload();
			}
		});
	}
	// The practice room is the combat sandbox (Nov 13, the human): 1 knife, 2 pistol, 3 sword, T a new take (both
	// fighters set again, full health). Only there: in the film the scene decides what he holds.
	const auto InPractice = [this]()
	{
		for (TActorIterator<AACDirector> It(GetWorld()); It; ++It)
		{
			return It->GetBeat() == EACBeat::Rehearsal && !IsPaused() && !FACMenu::Get().IsOpen();
		}
		return false;
	};
	const TPair<FKey, EACTool> Tools[] = { { EKeys::One, EACTool::Knife }, { EKeys::Two, EACTool::Pistol }, { EKeys::Three, EACTool::Sword } };
	for (const TPair<FKey, EACTool>& Each : Tools)
	{
		const EACTool Tool = Each.Value;
		Bind(Each.Key, IE_Pressed, [this, InPractice, Tool]()
		{
			if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()); Body && InPractice())
			{
				Body->UseTool(Tool);
			}
		});
	}
	Bind(EKeys::T, IE_Pressed, [this, InPractice]()
	{
		if (InPractice())
		{
			if (AACGameMode* Mode = GetWorld()->GetAuthGameMode<AACGameMode>())
			{
				Mode->PracticeReset();
			}
			for (TActorIterator<AACDirector> It(GetWorld()); It; ++It)
			{
				It->PlacePartner();
			}
		}
	});
	// P after the third fall in a scene: print it (his decision, Nov 14 14:45: "if u die thrice the game offers to skip
	// forward"): an offer, never automatic, and the fight is never made easier behind his back.
	// Everywhere else P holds the film, as Esc does; one binding decides which, so one press does one thing.
	Bind(EKeys::P, IE_Pressed, [this]()
	{
		AACGameMode* Mode = GetWorld()->GetAuthGameMode<AACGameMode>();
		if (Mode && !IsPaused() && !FACMenu::Get().IsOpen() && Mode->IsAwaitingChoice() && Mode->CanPrint())
		{
			Mode->ChooseAfterFall(3);
			return;
		}
		OnPauseKey();
	});
	// B after a fall: the whole fight again from its first phase (not while the film is held: the held screen's own
	// lines answer then).
	Bind(EKeys::B, IE_Pressed, [this]()
	{
		if (AACGameMode* Mode = GetWorld()->GetAuthGameMode<AACGameMode>(); Mode && !IsPaused() && Mode->IsAwaitingChoice())
		{
			Mode->ChooseAfterFall(1);
		}
	});
	// N skips to the next part of the film (Nov 13, the human: "I need a skip button to get to the desired portion
	// faster"). Kept in the game: a judge replaying it may want it too.
	Bind(EKeys::N, IE_Pressed, [this]()
	{
		if (IsPaused() || FACMenu::Get().IsOpen())
		{
			return;
		}
		UACSoundBank::StopVoice(this);
		for (TActorIterator<AACDirector> It(GetWorld()); It; ++It)
		{
			It->ForgetVoice();
			const int32 Next = static_cast<int32>(It->GetBeat()) + 1;
			if (Next < static_cast<int32>(EACBeat::Count))
			{
				It->GoTo(static_cast<EACBeat>(Next));
			}
		}
	});
	// S opens the settings from the held screen, and is "down" inside them.
	Bind(EKeys::S, IE_Pressed, [this]()
	{
		if (FACMenu::Get().IsOpen())
		{
			FACMenu::Get().Key(EACMenuKey::Down);
		}
		else if (false)
		{
			FACMenu::Get().Open(GetWorld());
		}
	});
	Bind(EKeys::LeftMouseButton, IE_Pressed, [this]()
	{
		float X = 0.0f, Y = 0.0f;
		if (FACMenu::Get().IsOpen() && GetMousePosition(X, Y))
		{
			FACMenu::Get().Mouse(FVector2D(X, Y), true);
		}
	});
}

static FAutoConsoleCommandWithWorld GACMarkCommand(
	TEXT("ac.Mark"), TEXT("Mark this moment, as the M key does: a screenshot and a line of state in Saved/PlayNotes."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (AACPlayerController* Hands = World ? Cast<AACPlayerController>(UGameplayStatics::GetPlayerController(World, 0)) : nullptr)
		{
			Hands->OnMarkKey();
		}
	}));

void AACPlayerController::OnMarkKey()
{
	++MarkCount;
	MarkStamp = FPlatformTime::Seconds();
	const FString Folder = FPaths::ProjectSavedDir() / TEXT("PlayNotes");
	IFileManager::Get().MakeDirectory(*Folder, true);
	const FString Id = FDateTime::Now().ToString(TEXT("%H%M%S"));
	FScreenshotRequest::RequestScreenshot(Folder / FString::Printf(TEXT("mark_%s.png"), *Id), true, false);

	FString Line = FString::Printf(TEXT("%s"), *Id);
	if (const AACGameMode* GameMode = GetWorld()->GetAuthGameMode<AACGameMode>())
	{
		if (const AACDirector* Director = GameMode->GetDirector())
		{
			Line += FString::Printf(TEXT(" | beat %d | take %d"), static_cast<int32>(Director->GetBeat()), GameMode->GetTake());
		}
	}
	if (const AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		const FVector At = Body->GetActorLocation();
		Line += FString::Printf(TEXT(" | player mode %d health %d sword %d aiming %d speed %.0f at %.0f %.0f %.0f"),
			static_cast<int32>(Body->GetMode()), Body->GetHealth(), Body->IsSwordOut() ? 1 : 0, Body->IsAiming() ? 1 : 0,
			Body->GetVelocity().Size2D(), At.X, At.Y, At.Z);
		const AACEnemy* Nearest = nullptr;
		float Best = TNumericLimits<float>::Max();
		for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
		{
			const float Gap = FVector::Dist2D(It->GetActorLocation(), At);
			if (!It->IsDormant() && Gap < Best)
			{
				Best = Gap;
				Nearest = *It;
			}
		}
		if (Nearest)
		{
			Line += FString::Printf(TEXT(" | enemy %s mode %d at %.0f cm"), *Nearest->GetName(), static_cast<int32>(Nearest->GetMode()), Best);
		}
	}
	const FRotator View = GetControlRotation();
	Line += FString::Printf(TEXT(" | view pitch %.0f yaw %.0f | frame %.1f ms"), View.Pitch, View.Yaw, FApp::GetDeltaTime() * 1000.0);
	FFileHelper::SaveStringToFile(Line + LINE_TERMINATOR, *(Folder / TEXT("marks.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&IFileManager::Get(), FILEWRITE_Append);
}

void AACPlayerController::OnPauseKey()
{
	if (FACMenu::Get().IsOpen())
	{
		FACMenu::Get().Key(EACMenuKey::Back);   // out of the settings, back to the held screen
		return;
	}
	SetPause(!IsPaused());
	GResumedAt = FPlatformTime::Seconds();
}

void AACPlayerController::OnQuitKey()
{
	if (FACMenu::Get().IsOpen())
	{
		FACMenu::Get().Key(EACMenuKey::PagePrev);   // Q and E turn the pages
		return;
	}
	if (AACGameMode* Mode = GetWorld()->GetAuthGameMode<AACGameMode>(); Mode && !IsPaused() && Mode->IsAwaitingChoice())
	{
		Mode->ChooseAfterFall(2);   // after a fall: back to the title
		return;
	}
	if (AACCharge::Fury(this))
	{
		return;   // the last charge: Q is his fury (lane/charge)
	}
	if (false)   // leaving is a line of the menu now, not a letter
	{
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	}
}

void AACPlayerController::MenuAct(bool bTitle, int32 Choice)
{
	// The title: play, settings, quit. A held film: resume, settings, main menu, quit. Leaving a hearing for the
	// menu and leaving the game for the desktop are two things (the human, Nov 13).
	const int32 Settings = 1;
	const int32 Quit = bTitle ? 2 : 3;
	if (Choice == Settings)
	{
		FACMenu::Get().Open(GetWorld());
	}
	else if (Choice == Quit)
	{
		// his play, Nov 15 evening: "the judge says 'This court is adjourned' but by the time he reaches 'This court' the
		// game exits": the stamp's answer is said first (a quarter second after the stamp), then the game closes, in real
		// time (a held film's timers do not run)
		static bool bLeaving = false;
		if (!bLeaving)
		{
			bLeaving = true;
			// the picture goes to black at once, so the click is seen to have been taken (his play, Nov 15 evening: "I
			// clicked quit to desktop, nothing happened, and then I clicked play ... the game exited then")
			GQuitting = true;
			SetIgnoreMoveInput(true);
			SetIgnoreLookInput(true);
			const float Words = FMath::Clamp(UACSoundBank::Duration(this, TEXT("vo_m_adjourned")), 0.0f, 4.0f);
			TWeakObjectPtr<AACPlayerController> Self(this);
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self](float) {
				if (Self.IsValid())
				{
					UKismetSystemLibrary::QuitGame(Self.Get(), Self.Get(), EQuitPreference::Quit, false);
				}
				return false;
			}), Words + 0.6f);
		}
	}
	else if (bTitle)
	{
		FilmTakesButton();   // play
	}
	else if (Choice == 2)
	{
		SetPause(false);
		AACGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AACGameMode>() : nullptr;
		if (GameMode && GameMode->DeadAge() >= 0.0f)
		{
			// a fallen take is cleared first: the director waits while he is dead, so a bare GoTo left the title
			// frozen behind it (Codex, Nov 15)
			GameMode->ChooseAfterFall(2);
		}
		else if (AACDirector* Director = GameMode ? GameMode->GetDirector() : nullptr)
		{
			Director->GoTo(EACBeat::Title);   // back to the bench
		}
	}
	else
	{
		SetPause(false);
		GResumedAt = FPlatformTime::Seconds();
	}
}

bool AACPlayerController::OnTitleMenu() const
{
	const AACGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AACGameMode>() : nullptr;
	const AACDirector* Director = GameMode ? GameMode->GetDirector() : nullptr;
	return Director && Director->bMenu && !IsPaused() && !FACMenu::Get().IsOpen();
}

bool AACPlayerController::FilmTakesButton(const TCHAR* Key) const
{
	const AACGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AACGameMode>() : nullptr;
	AACDirector* Director = GameMode ? GameMode->GetDirector() : nullptr;
	return Director && Director->OnButton(Key);
}

void AACPlayerController::OnParry(const FInputActionValue& Value)
{
	if (FilmTakesButton(TEXT("SPACE")))
	{
		return;
	}
	if (AACCharge::Guard(this))
	{
		return;   // the last charge: the knife's guard and his sidestep (lane/charge)
	}
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		Body->InputGuard(true);   // Space: the knife's parry, a tap holds it for its window (his note 26)
	}
}

void AACPlayerController::OnParryEnd(const FInputActionValue& Value)
{
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		Body->InputGuard(false);
	}
}

void AACPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	// A judge who turns to his score sheet mid-fight comes back to a held film, not a dead man (idea 67): when the
	// window loses the front the film holds, once, on the edge. Not in the editor (its own windows take the front all
	// the time) and not on an unattended run (its window is never in front).
	{
		static const bool bHoldOnBlur = !GIsEditor && !FParse::Param(FCommandLine::Get(), TEXT("ACAutoPlay"));
		static bool bWasActive = false;   // armed only once the window has been in front (a launch can start behind)
		const bool bActive = !FSlateApplication::IsInitialized() || FSlateApplication::Get().IsActive();
		// a fallen take is already waiting on its slate: holding it as well only hid the slate's keys (Nov 15)
		const AACGameMode* Fallen = GetWorld() ? GetWorld()->GetAuthGameMode<AACGameMode>() : nullptr;
		// (nor while the settings are open: applying a window mode takes the front away for a moment, and the hold
		// stopped the title's music: his play, Nov 15 evening, "the main menu music stops when I hit apply")
		if (bHoldOnBlur && bWasActive && !bActive && !IsPaused() && !(Fallen && Fallen->DeadAge() >= 0.0f) && !FACMenu::Get().IsOpen())
		{
			SetPause(true);
			UE_LOG(LogTemp, Log, TEXT("AC: the window lost the front; the film is held"));
		}
		bWasActive = bActive;
	}
	// His notes 12 and 16 (Nov 14, over Moonlight): the turn sometimes stopped at the screen's edge. The engine reads raw
	// mouse movement (no edge) only while its viewport holds the mouse with the cursor hidden; when that hold drops (a
	// focus change, a menu closing), it reads the cursor's position, which stops at the edge. While he plays (no menu,
	// window in front) the hold is put back at once, and each time it had to be is written to the log.
	static double LastCheck = 0.0;
	const double Now = FPlatformTime::Seconds();
	if (Now - LastCheck < 0.25 || FACMenuInput::Get().IsShown() || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsActive())
	{
		return;
	}
	LastCheck = Now;
	UGameViewportClient* Client = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	FViewport* View = Client ? Client->Viewport : nullptr;
	if (!View || FParse::Param(FCommandLine::Get(), TEXT("ACAutoPlay")))
	{
		return;
	}
	const bool bHeld = View->HasMouseCapture() && !View->IsCursorVisible() && FSlateApplication::Get().IsUsingHighPrecisionMouseMovment();
	if (!bHeld)
	{
		UE_LOG(LogTemp, Display, TEXT("ACMouse: the hold had dropped (capture %d, cursor %d, raw %d): taken again"),
			View->HasMouseCapture() ? 1 : 0, View->IsCursorVisible() ? 1 : 0, FSlateApplication::Get().IsUsingHighPrecisionMouseMovment() ? 1 : 0);
		bShowMouseCursor = false;
		SetInputMode(FInputModeGameOnly());
		Client->SetMouseLockMode(EMouseLockMode::LockAlways);
		Client->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown);
		Client->SetHideCursorDuringCapture(true);
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		View->CaptureMouse(true);
		View->LockMouseToViewport(true);
		View->ShowCursor(false);
	}
}

void AACPlayerController::OnInteractKey()
{
	if (AACGameMode* Mode = GetWorld()->GetAuthGameMode<AACGameMode>(); Mode && Mode->IsAwaitingChoice())
	{
		Mode->ChooseAfterFall(0);   // after a fall: this take again (before the film can claim the press, as a click)
		return;
	}
	if (FilmTakesButton(TEXT("F")))
	{
		return;
	}
	if (AACCharge::Throw(this))
	{
		return;   // the last charge: F throws what he took off them (lane/charge)
	}
}
