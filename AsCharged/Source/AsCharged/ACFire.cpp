#include "ACFire.h"

#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

AACFire::AACFire()
{
	PrimaryActorTick.bCanEverTick = true;
	const FLinearColor Flame(1.0f, 0.45f, 0.14f);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	RootComponent = Light;
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(0.0f);
	Light->SetAttenuationRadius(1800.0f);
	Light->SetSourceRadius(40.0f);
	Light->SetLightColor(Flame);
	Light->SetLightingChannels(false, true, false);   // the figures only
	Light->SetVolumetricScatteringIntensity(0.0f);

	Place = CreateDefaultSubobject<UPointLightComponent>(TEXT("Place"));
	Place->SetupAttachment(RootComponent);
	Place->SetRelativeLocation(FVector(200.0f, 0.0f, 30.0f));   // two metres off the wall the fire burns against
	Place->SetMobility(EComponentMobility::Movable);
	Place->SetIntensityUnits(ELightUnits::Candelas);
	Place->SetIntensity(0.0f);
	Place->SetAttenuationRadius(1800.0f);
	Place->SetSourceRadius(60.0f);
	Place->SetLightColor(Flame);

	// The fire itself is a particle system (built by Scripts/make_fx.py): flame, a hot core, embers, smoke.
	// It is loaded when play begins, not here: an asset found in a constructor is pinned for the life of the
	// editor, and rebuilding a pinned effect or its materials by script stopped the editor twice (Nov 12).
	Flames = CreateDefaultSubobject<UNiagaraComponent>(TEXT("Flames"));
	Flames->SetupAttachment(RootComponent);
	Flames->SetRelativeLocation(FVector(0.0f, 0.0f, -50.0f));   // the flames start a little below the light they give
	Flames->SetAutoActivate(false);
}

void AACFire::BeginPlay()
{
	Super::BeginPlay();
	if (UNiagaraSystem* Fire = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Fire.NS_Fire")))
	{
		Flames->SetAsset(Fire);   // /Game/FX is always cooked (DefaultGame.ini), so the packaged game finds it too
	}
}

void AACFire::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	if (Flames && Flames->IsActive() != bLit)
	{
		if (bLit)
		{
			Flames->Activate(true);
		}
		else
		{
			Flames->Deactivate();   // lets what is already burning rise and die; nothing pops out of the picture
		}
	}
	if (!bLit)
	{
		Light->SetIntensity(0.0f);
		Place->SetIntensity(0.0f);
		return;
	}
	// Three slow waves and a fast one, never in step: it reads as flame, not as a blinking lamp.
	const float Wave = 0.72f + 0.14f * FMath::Sin(Clock * 7.3f) + 0.09f * FMath::Sin(Clock * 12.9f + 1.7f)
		+ 0.06f * FMath::Sin(Clock * 23.1f + 0.4f) + 0.05f * FMath::PerlinNoise1D(Clock * 3.1f);
	Light->SetIntensity(Candela * Wave);
	Place->SetIntensity(Candela * PlaceShare * Wave);
}
