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
 *   Move       WASD / left stick             Look   mouse / right stick
 *   Primary    left mouse / right trigger    the right hand: a cut with the sword, a shot with the pistol
 *   Secondary  right mouse / left trigger    the left hand: the guard (raised on time, a parry); with the pistol up, aim
 *   Step       Space / A / right shoulder    a quick step out of the line
 *   Hurry      Shift / left stick click
 * (The action assets keep their first names, IA_Fire, IA_Aim, IA_Parry: tools press them by path.)
 */
UCLASS()
class ASCHARGED_API AACPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void PlayerTick(float DeltaTime) override;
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
	void OnParryEnd(const FInputActionValue& Value);
	void OnInteractKey();
	void BuildMappings();
	bool FilmTakesButton(const TCHAR* Key = nullptr) const;
	/** Leaving for the desktop: the picture is black until the court's last word is out (ACHUD draws it). */
	static bool IsQuitting();
	/** The title is up as a menu and nothing is in front of it. */
	bool OnTitleMenu() const;
	/** A three-line menu's choice was taken: 0 begin or go on, 1 settings, 2 leave. */
	void MenuAct(bool bTitle, int32 Choice);
	friend class AACHUD;   // the HUD reads the menu's input and tells the hands what was chosen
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
