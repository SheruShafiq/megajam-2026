#include "ACSoundBank.h"

#include "AsCharged.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

USoundBase* UACSoundBank::Find(FName Name)
{
	if (TObjectPtr<USoundBase>* Known = Sounds.Find(Name))
	{
		return Known->Get();
	}
	const FString Path = FString::Printf(TEXT("/Game/Audio/S_%s.S_%s"), *Name.ToString(), *Name.ToString());
	USoundBase* Loaded = LoadObject<USoundBase>(nullptr, *Path, nullptr, LOAD_NoWarn);
	if (!Loaded)
	{
		UE_LOG(LogAsCharged, Warning, TEXT("No sound named %s yet (%s)"), *Name.ToString(), *Path);
	}
	Sounds.Add(Name, Loaded);   // remembered either way: a missing sound is asked for once
	return Loaded;
}

void UACSoundBank::Play(const UObject* WorldContext, FName Name, float Volume, float Pitch, float PitchSpread)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	UACSoundBank* Bank = Instance ? Instance->GetSubsystem<UACSoundBank>() : nullptr;
	if (!Bank)
	{
		return;
	}
	if (USoundBase* Sound = Bank->Find(Name))
	{
		const float FinalPitch = Pitch + (PitchSpread > 0.0f ? FMath::FRandRange(-PitchSpread, PitchSpread) : 0.0f);
		UGameplayStatics::PlaySound2D(WorldContext, Sound, Volume, FinalPitch);
	}
}
