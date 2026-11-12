#include "ACFire.h"

#include "ACCombatSubsystem.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"

AACFire::AACFire()
{
	PrimaryActorTick.bCanEverTick = true;
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	RootComponent = Light;
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(0.0f);
	Light->SetAttenuationRadius(1800.0f);
	Light->SetSourceRadius(40.0f);
	Light->SetLightColor(FLinearColor(1.0f, 0.45f, 0.14f));
}

void AACFire::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	if (!bLit)
	{
		Light->SetIntensity(0.0f);
		return;
	}
	// Three slow waves and a fast one, never in step: it reads as flame, not as a blinking lamp.
	const float Wave = 0.72f + 0.14f * FMath::Sin(Clock * 7.3f) + 0.09f * FMath::Sin(Clock * 12.9f + 1.7f)
		+ 0.06f * FMath::Sin(Clock * 23.1f + 0.4f) + 0.05f * FMath::PerlinNoise1D(Clock * 3.1f);
	Light->SetIntensity(Candela * Wave);

	EmberDebt += EmbersPerSecond * DeltaSeconds;
	const int32 Count = FMath::FloorToInt(EmberDebt);
	if (Count > 0)
	{
		EmberDebt -= Count;
		if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Combat->Embers(GetActorLocation(), 90.0f, Count);
		}
	}
}
