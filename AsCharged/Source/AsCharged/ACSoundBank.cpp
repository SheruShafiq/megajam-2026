#include "ACSoundBank.h"

#include "AsCharged.h"
#include "Components/AudioComponent.h"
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

UACSoundBank* UACSoundBank::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<UACSoundBank>() : nullptr;
}

void UACSoundBank::Play(const UObject* WorldContext, FName Name, float Volume, float Pitch, float PitchSpread)
{
	UACSoundBank* Bank = Get(WorldContext);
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

void UACSoundBank::SetBed(TObjectPtr<UAudioComponent>& Player, FName& Current, const UObject* WorldContext, FName Name, float Volume, float FadeSeconds)
{
	if (Name == Current && Player && Player->IsPlaying())
	{
		Player->SetVolumeMultiplier(Volume);   // the same bed goes on: only its level may change
		return;
	}
	if (Player)
	{
		if (FadeSeconds > 0.0f)
		{
			Player->FadeOut(FadeSeconds, 0.0f);
		}
		else
		{
			Player->Stop();
		}
		Player = nullptr;
	}
	Current = Name;
	if (Name.IsNone())
	{
		return;
	}
	if (USoundBase* Sound = Find(Name))
	{
		Player = UGameplayStatics::SpawnSound2D(WorldContext, Sound, Volume, 1.0f, 0.0f, nullptr, false, false);
		if (Player && FadeSeconds > 0.0f)
		{
			Player->FadeIn(FadeSeconds, Volume);
		}
	}
}

void UACSoundBank::Music(const UObject* WorldContext, FName Name, float Volume, float FadeSeconds)
{
	if (UACSoundBank* Bank = Get(WorldContext))
	{
		Bank->SetBed(Bank->MusicPlayer, Bank->MusicName, WorldContext, Name, Volume, FadeSeconds);
	}
}

void UACSoundBank::Ambience(const UObject* WorldContext, FName Name, float Volume, float FadeSeconds)
{
	if (UACSoundBank* Bank = Get(WorldContext))
	{
		Bank->SetBed(Bank->AmbiencePlayer, Bank->AmbienceName, WorldContext, Name, Volume, FadeSeconds);
	}
}
