#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACFire.generated.h"

class UPointLightComponent;

/** A fire: a light that never holds still, and embers going up. The director lights it or puts it out by tag. */
UCLASS()
class ASCHARGED_API AACFire : public AActor
{
	GENERATED_BODY()

public:
	AACFire();
	virtual void Tick(float DeltaSeconds) override;

	void SetLit(bool bNowLit) { bLit = bNowLit; }

	UPROPERTY(VisibleAnywhere, Category = "AC") TObjectPtr<UPointLightComponent> Light;
	UPROPERTY(EditAnywhere, Category = "AC") float Candela = 2600.0f;
	UPROPERTY(EditAnywhere, Category = "AC") float EmbersPerSecond = 26.0f;
	UPROPERTY(EditAnywhere, Category = "AC") bool bLit = true;

private:
	float EmberDebt = 0.0f;
	float Clock = 0.0f;
};
