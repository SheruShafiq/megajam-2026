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
	void TextAt(const FString& Text, float CentreX, float Y, float Scale, const FLinearColor& Color);
};
