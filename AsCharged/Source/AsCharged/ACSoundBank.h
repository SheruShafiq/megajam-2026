#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ACSoundBank.generated.h"

class UAudioComponent;
class USoundBase;

/**
 * Every sound in the game by name. Sounds live in /Game/Audio as S_<name>; a missing one is
 * silent, never a crash, so the game can be built before its sound is.
 *
 * Two beds play under the picture: one piece of music and one room tone. Like the picture, they
 * cut: a new bed replaces the old one at once unless a fade is asked for.
 */
UCLASS()
class ASCHARGED_API UACSoundBank : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Plays a sound flat (not placed in the room): the picture cuts between cameras, the sound should not jump. */
	static void Play(const UObject* WorldContext, FName Name, float Volume = 1.0f, float Pitch = 1.0f, float PitchSpread = 0.0f);

	/** The music bed. NAME_None stops it. */
	static void Music(const UObject* WorldContext, FName Name, float Volume = 0.6f, float FadeSeconds = 0.0f);
	/** The room tone bed. NAME_None stops it. */
	static void Ambience(const UObject* WorldContext, FName Name, float Volume = 0.5f, float FadeSeconds = 0.0f);
	/** The player's faders (0 to 1 and a little over). Beds that are playing change at once. */
	static void SetLevels(const UObject* WorldContext, float Master, float MusicLevel, float VoiceLevel, float AmbienceLevel, float EffectsLevel);

private:
	USoundBase* Find(FName Name);
	static UACSoundBank* Get(const UObject* WorldContext);
	/** Loads every sound now. A sound read from disk at the moment it is first played stops the picture for a
	 *  moment and arrives late (the human, Nov 13: "laggy freezy", sounds not "timed right"). */
public:
	static void WarmAll(const UObject* WorldContext);
private:
	void SetBed(TObjectPtr<UAudioComponent>& Player, FName& Current, const UObject* WorldContext, FName Name, float Volume, float FadeSeconds);
	/** While a voice speaks, the music steps back under it (about 10 dB) and comes back after. */
	void Duck(const UObject* WorldContext, float Seconds);
	FTimerHandle DuckTimer;
	bool bDucked = false;

	UPROPERTY() TMap<FName, TObjectPtr<USoundBase>> Sounds;
	UPROPERTY() TObjectPtr<UAudioComponent> MusicPlayer;
	UPROPERTY() TObjectPtr<UAudioComponent> AmbiencePlayer;
	FName MusicName;
	FName AmbienceName;
	float MusicBase = 0.0f;      // what the film asked for, before the player's faders
	float AmbienceBase = 0.0f;
};
