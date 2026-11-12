#include "ACPlayerController.h"
#include "ACUpscale.h"

#include "ACDirector.h"
#include "ACGameMode.h"
#include "ACPlayer.h"
#include "ACSettings.h"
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

	// A self-play test (-ACAutoPlay) takes no keys or mouse from the machine it runs on. The test window comes
	// up in front of whatever a person at that machine is doing, and their typing went into it: P and Escape
	// hold the film, and a held film never reaches the end card. Two test runs were lost that way on Nov 12,
	// both while the human was at the keyboard. The test's own hand calls the game directly and is not affected.
	if (FParse::Param(FCommandLine::Get(), TEXT("ACAutoPlay")))
	{
		DisableInput(this);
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

	// Pause and quit are plain keys that also work while paused.
	for (const FKey& Key : { EKeys::Escape, EKeys::P, EKeys::Gamepad_Special_Right })
	{
		InputComponent->BindKey(Key, IE_Pressed, this, &AACPlayerController::OnPauseKey).bExecuteWhenPaused = true;
	}
	BindMenuKeys();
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
		// Hold to aim, or (settings) press once to raise the pistol and again to lower it.
		const bool bLatch = FACSettings::Get().Choice(TEXT("aimmode")) > 0;
		bAimLatched = bLatch ? !bAimLatched : false;
		Body->InputAim(bLatch ? bAimLatched : true);
	}
}

void AACPlayerController::OnAimEnd(const FInputActionValue& Value)
{
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		if (FACSettings::Get().Choice(TEXT("aimmode")) == 0)
		{
			Body->InputAim(false);
		}
	}
}

void AACPlayerController::OnSprintStart(const FInputActionValue& Value)
{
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

void AACPlayerController::OnFire(const FInputActionValue& Value)
{
	if (FilmTakesButton())
	{
		return;
	}
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		Body->InputFire();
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
	// S opens the settings from the held screen, and is "down" inside them.
	Bind(EKeys::S, IE_Pressed, [this]()
	{
		if (FACMenu::Get().IsOpen())
		{
			FACMenu::Get().Key(EACMenuKey::Down);
		}
		else if (IsPaused())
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

void AACPlayerController::OnPauseKey()
{
	if (FACMenu::Get().IsOpen())
	{
		FACMenu::Get().Key(EACMenuKey::Back);   // out of the settings, back to the held screen
		return;
	}
	SetPause(!IsPaused());
}

void AACPlayerController::OnQuitKey()
{
	if (FACMenu::Get().IsOpen())
	{
		FACMenu::Get().Key(EACMenuKey::PagePrev);   // Q and E turn the pages
		return;
	}
	if (IsPaused())
	{
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	}
}

bool AACPlayerController::FilmTakesButton() const
{
	const AACGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AACGameMode>() : nullptr;
	AACDirector* Director = GameMode ? GameMode->GetDirector() : nullptr;
	return Director && Director->OnButton();
}

void AACPlayerController::OnParry(const FInputActionValue& Value)
{
	if (FilmTakesButton())
	{
		return;
	}
	if (AACPlayer* Body = Cast<AACPlayer>(GetPawn()))
	{
		Body->InputParry();
	}
}
