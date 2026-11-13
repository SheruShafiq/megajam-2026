#include "ACSoundBank.h"

#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"

#include "AsCharged.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

namespace
{
	const float DuckLevel = 0.32f;   // the music under a spoken line: about 10 dB down
	// The whole mix, recorded from the engine and measured (Scripts/listen.py), came out at -24.6 LUFS with
	// its highest peak at -5.0 dBFS: quiet, with room to spare. Everything is lifted by 3.5 dB.
	const float MasterGain = 1.5f;
	// The player's faders.
	float FaderMaster = 1.0f, FaderMusic = 1.0f, FaderVoice = 1.0f, FaderAmbience = 1.0f, FaderEffects = 1.0f;
}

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

void UACSoundBank::WarmAll(const UObject* WorldContext)
{
	UACSoundBank* Bank = Get(WorldContext);
	if (!Bank)
	{
		return;
	}
	TArray<FAssetData> Found;
	FAssetRegistryModule::GetRegistry().GetAssetsByPath(TEXT("/Game/Audio"), Found, true);
	for (const FAssetData& Each : Found)
	{
		const FString Name = Each.AssetName.ToString();
		if (Name.StartsWith(TEXT("S_")))
		{
			Bank->Find(FName(*Name.Mid(2)));
		}
	}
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
		const bool bVoice = Name.ToString().StartsWith(TEXT("vo_"));
		const float Fader = FaderMaster * (bVoice ? FaderVoice : FaderEffects);
		if (Fader > 0.001f)
		{
			UGameplayStatics::PlaySound2D(WorldContext, Sound, Volume * MasterGain * Fader, FinalPitch);
		}
		if (bVoice)
		{
			Bank->Duck(WorldContext, Sound->GetDuration() / FMath::Max(FinalPitch, 0.1f) + 0.3f);
		}
	}
}

void UACSoundBank::Duck(const UObject* WorldContext, float Seconds)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	bDucked = true;
	if (MusicPlayer && MusicPlayer->IsPlaying())
	{
		MusicPlayer->AdjustVolume(0.15f, DuckLevel);
	}
	World->GetTimerManager().SetTimer(DuckTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		bDucked = false;
		if (MusicPlayer && MusicPlayer->IsPlaying())
		{
			MusicPlayer->AdjustVolume(0.6f, 1.0f);
		}
	}), Seconds, false);
}

void UACSoundBank::SetBed(TObjectPtr<UAudioComponent>& Player, FName& Current, const UObject* WorldContext, FName Name, float Volume, float FadeSeconds)
{
	if (Name == Current && Player && Player->IsPlaying())
	{
		Player->SetVolumeMultiplier(Volume * MasterGain);   // the same bed goes on: only its level may change
		return;
	}
	if (Player)
	{
		// A bed still cuts with the picture, but over a fortieth of a second: a loop stopped dead
		// in the middle of a wave is a click, and the measurements flagged every loop for it.
		Player->FadeOut(FMath::Max(FadeSeconds, 0.025f), 0.0f);
		Player = nullptr;
	}
	Current = Name;
	if (Name.IsNone())
	{
		return;
	}
	if (USoundBase* Sound = Find(Name))
	{
		Player = UGameplayStatics::CreateSound2D(WorldContext, Sound, Volume * MasterGain, 1.0f, 0.0f, nullptr, false, false);
		if (Player)
		{
			Player->FadeIn(FMath::Max(FadeSeconds, 0.02f), 1.0f);   // to the whole of its own level (the level itself is Volume)
		}
	}
}

void UACSoundBank::Music(const UObject* WorldContext, FName Name, float Volume, float FadeSeconds)
{
	if (UACSoundBank* Bank = Get(WorldContext))
	{
		Bank->MusicBase = Volume;
		Bank->SetBed(Bank->MusicPlayer, Bank->MusicName, WorldContext, Name, Volume * FaderMaster * FaderMusic, FadeSeconds);
		if (Bank->bDucked && Bank->MusicPlayer)
		{
			Bank->MusicPlayer->AdjustVolume(0.0f, DuckLevel);   // a line is being spoken: the new music starts under it
		}
	}
}

void UACSoundBank::Ambience(const UObject* WorldContext, FName Name, float Volume, float FadeSeconds)
{
	if (UACSoundBank* Bank = Get(WorldContext))
	{
		Bank->AmbienceBase = Volume;
		Bank->SetBed(Bank->AmbiencePlayer, Bank->AmbienceName, WorldContext, Name, Volume * FaderMaster * FaderAmbience, FadeSeconds);
	}
}

void UACSoundBank::SetLevels(const UObject* WorldContext, float Master, float MusicLevel, float VoiceLevel, float AmbienceLevel, float EffectsLevel)
{
	FaderMaster = Master;
	FaderMusic = MusicLevel;
	FaderVoice = VoiceLevel;
	FaderAmbience = AmbienceLevel;
	FaderEffects = EffectsLevel;
	if (UACSoundBank* Bank = Get(WorldContext))
	{
		if (Bank->MusicPlayer && Bank->MusicPlayer->IsPlaying())
		{
			Bank->MusicPlayer->SetVolumeMultiplier(FMath::Max(Bank->MusicBase * FaderMaster * FaderMusic * MasterGain, 0.0001f));
		}
		if (Bank->AmbiencePlayer && Bank->AmbiencePlayer->IsPlaying())
		{
			Bank->AmbiencePlayer->SetVolumeMultiplier(FMath::Max(Bank->AmbienceBase * FaderMaster * FaderAmbience * MasterGain, 0.0001f));
		}
	}
}
