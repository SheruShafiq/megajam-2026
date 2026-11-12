#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ACHUD.generated.h"

/** Drawn straight to the canvas: bars for the cut, health, the meter, the slate, the lines. */
UCLASS()
class ASCHARGED_API AACHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	/**
	 * One line of type, centred on CentreX, its top at Y. Px is the height of the type on a 1080 line
	 * picture. Face is a cut of the engine's own font: Light, Regular, Italic or Bold.
	 * Tracking opens the letters, in thousandths of the type's height.
	 */
	void Type(const FString& Text, float CentreX, float Y, float Px, const FLinearColor& Color, const TCHAR* Face = TEXT("Regular"), int32 Tracking = 0);
	/** A short horizontal line, the way a title card separates two thoughts. */
	void Rule(float CentreX, float Y, float Width, const FLinearColor& Color);
};
