#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ACSoundBank.generated.h"

class AActor;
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
	/** From: a spoken line comes from this body, placed in the room (his note 33, Nov 14); none: everywhere at once. */
	static void Play(const UObject* WorldContext, FName Name, float Volume = 1.0f, float Pitch = 1.0f, float PitchSpread = 0.0f, class USceneComponent* From = nullptr);
	/** A sound that may need stopping (the telephone at the fire, idea 75): flat, an effect, the component returned. */
	static class UAudioComponent* PlayHeld(const UObject* WorldContext, FName Name, float Volume = 1.0f);
	/** Whether a sound by this name was made (no warning when it was not). */
	static bool Exists(const UObject* WorldContext, FName Name);
	/** The recording of a spoken line, by its exact words (SCRIPT.md draft two), or NAME_None. */
	static FName VoiceFor(const FString& Words);
	/** Stops the line being spoken (skipping ahead, a new take). */
	static bool IsSpeaking(const UObject* WorldContext);   // a spoken line is playing now (one line at a time, never over another)
	static void StopVoice(const UObject* WorldContext);
	/** The line just started (the Speaking slot) is Who's: an older line of Who's still sounding is cut. One mouth, one
	 *  line at a time (his play, Nov 15: "a system ... to avoid overlapping voice lines from the same character"). */
	static void SpeakAs(const UObject* WorldContext, FName Who);
	TWeakObjectPtr<class UAudioComponent> Speaking;
	TMap<FName, TWeakObjectPtr<class UAudioComponent>> Voices;   // each speaker's latest line
	/** Length of an imported cue, or zero when absent; used to keep a spoken line inside its shot. */
	static float Duration(const UObject* WorldContext, FName Name);

	/** The music bed. NAME_None stops it. */
	static void Music(const UObject* WorldContext, FName Name, float Volume = 0.6f, float FadeSeconds = 0.0f);
	/** The room tone bed. NAME_None stops it. */
	static void Ambience(const UObject* WorldContext, FName Name, float Volume = 0.5f, float FadeSeconds = 0.0f);
	/** The player's faders (0 to 1 and a little over). Beds that are playing change at once. */
	static void SetLevels(const UObject* WorldContext, float Master, float MusicLevel, float VoiceLevel, float AmbienceLevel, float EffectsLevel);

private:
	friend class FACIntegrationStateTest;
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
	TMap<FName, int32> LastTake;          // the take last played of a sound with several (name, name_2, name_3)
	USoundBase* FindQuiet(FName Name);    // Find without the warning: for takes that may not exist
	FName PickTake(FName Name);
	UPROPERTY() TObjectPtr<UAudioComponent> MusicPlayer;
	UPROPERTY() TObjectPtr<UAudioComponent> AmbiencePlayer;
	FName MusicName;
	FName AmbienceName;
	float MusicBase = 0.0f;      // what the film asked for, before the player's faders
	float AmbienceBase = 0.0f;
};

/**
 * Sounds that depend on where they happen (Nov 13: every step was a wooden board, on stone and on the roof too).
 * The floor is read from the material under the actor: wood, stone (court, dream hall, practice room) or the roof.
 */
namespace ACFoley
{
	enum class EFloor : uint8 { Wood, Stone, Roof };
	ASCHARGED_API EFloor FloorUnder(const AActor* Who);
	/** One footstep for Who on the floor under it; on wood two takes alternate. */
	ASCHARGED_API void Step(const AActor* Who, float Volume, float Pitch = 1.0f, float Spread = 0.07f);
	/** A spent shell landing by Who, on the floor under it. */
	ASCHARGED_API void Casing(const AActor* Who, float Volume);
}
