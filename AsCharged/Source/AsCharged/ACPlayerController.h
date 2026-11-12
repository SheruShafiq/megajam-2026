#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ACPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * Keys and sticks. The actions are small assets (so tools can press them);
 * the mappings are built here, in code, where they can be read and diffed.
 *
 *   Move    WASD / left stick          Look   mouse / right stick
 *   Aim     right mouse / left trigger Fire   left mouse / right trigger (gun down: parry)
 *   Parry   Space / right shoulder     Hurry  Shift / left stick click
 */
UCLASS()
class ASCHARGED_API AACPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AACPlayerController();
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	UPROPERTY(EditAnywhere, Category = "AC") float MouseDegreesPerUnit = 2.2f;
	UPROPERTY(EditAnywhere, Category = "AC") float StickDegreesPerSecond = 150.0f;

private:
	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnLookStick(const FInputActionValue& Value);
	void OnAimStart(const FInputActionValue& Value);
	void OnAimEnd(const FInputActionValue& Value);
	void OnSprintStart(const FInputActionValue& Value);
	void OnSprintEnd(const FInputActionValue& Value);
	void OnFire(const FInputActionValue& Value);
	void OnParry(const FInputActionValue& Value);
	void BuildMappings();
	bool FilmTakesButton() const;
	void OnPauseKey();
	void OnQuitKey();
	void OnQualityLow();
	void OnQualityMid();
	void OnQualityHigh();
	void SetQuality(int32 Level);
	void OnToggleUpscale();
	/** The settings screen's keys: plain keys that work while the film is held. */
	void BindMenuKeys();
	bool bAimLatched = false;

public:
	/** M (or the console's ac.Mark): the person playing marks this moment ("something is wrong here"). A screenshot
	 *  and a line of state go to Saved/PlayNotes, so a play session needs no typing and no memory. */
	void OnMarkKey();
	int32 MarkCount = 0;
	double MarkStamp = -100.0;

private:

	UPROPERTY() TObjectPtr<UInputMappingContext> Mapping;
	UPROPERTY() TObjectPtr<UInputAction> MoveAction;
	UPROPERTY() TObjectPtr<UInputAction> LookAction;
	UPROPERTY() TObjectPtr<UInputAction> LookStickAction;
	UPROPERTY() TObjectPtr<UInputAction> AimAction;
	UPROPERTY() TObjectPtr<UInputAction> SprintAction;
	UPROPERTY() TObjectPtr<UInputAction> FireAction;
	UPROPERTY() TObjectPtr<UInputAction> ParryAction;
};
