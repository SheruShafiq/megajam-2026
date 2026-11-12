#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ACSoundBank.generated.h"

class USoundBase;

/**
 * Every sound in the game by name. Sounds live in /Game/Audio as S_<name>; a missing one is
 * silent, never a crash, so the game can be built before its sound is.
 */
UCLASS()
class ASCHARGED_API UACSoundBank : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Plays a sound flat (not placed in the room): the picture cuts between cameras, the sound should not jump. */
	static void Play(const UObject* WorldContext, FName Name, float Volume = 1.0f, float Pitch = 1.0f, float PitchSpread = 0.0f);

private:
	USoundBase* Find(FName Name);

	UPROPERTY() TMap<FName, TObjectPtr<USoundBase>> Sounds;
};
