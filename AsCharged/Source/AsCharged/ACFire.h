#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACFire.generated.h"

class UNiagaraComponent;
class UPointLightComponent;

/**
 * A fire: a particle system (flame, a hot core, embers, smoke; /Game/FX/NS_Fire, built by Scripts/make_fx.py)
 * and light that never holds still. The director lights it or puts it out by tag.
 *
 * Two lamps, because one cannot do both jobs. A fire burns against a wall, and a single lamp where the flames
 * are, bright enough to reach a figure four metres off, bleaches that wall white: flames add their light to the
 * picture, and added to white they vanish. So the lamp at the flames lights the figures only, and a second,
 * weaker one stands off the wall (the actor faces away from the wall) and lights the place.
 */
UCLASS()
class ASCHARGED_API AACFire : public AActor
{
	GENERATED_BODY()

public:
	AACFire();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void SetLit(bool bNowLit) { bLit = bNowLit; }

	/** At the flames; falls on the figures only (lighting channel 1). */
	UPROPERTY(VisibleAnywhere, Category = "AC") TObjectPtr<UPointLightComponent> Light;
	/** Off the wall; lights the place. */
	UPROPERTY(VisibleAnywhere, Category = "AC") TObjectPtr<UPointLightComponent> Place;
	UPROPERTY(VisibleAnywhere, Category = "AC") TObjectPtr<UNiagaraComponent> Flames;
	/** How hard the fire falls on the figures. */
	UPROPERTY(EditAnywhere, Category = "AC") float Candela = 2600.0f;
	/** The lamp on the place, as a share of that. */
	UPROPERTY(EditAnywhere, Category = "AC") float PlaceShare = 0.22f;
	UPROPERTY(EditAnywhere, Category = "AC") bool bLit = true;

private:
	float Clock = 0.0f;
};
