#pragma once

#include "CoreMinimal.h"
#include "ACTypes.generated.h"

UENUM()
enum class EACAttackResult : uint8
{
	Missed,
	Hit,
	Parried,
};

/** One blow. Times are in game seconds. */
USTRUCT()
struct FACAttack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) FName Name = TEXT("Cut");
	/** From the start of the wind-up to the moment the blow lands. */
	UPROPERTY(EditAnywhere) float Windup = 0.70f;
	/** After the blow, before the next action. */
	UPROPERTY(EditAnywhere) float Recover = 0.40f;
	UPROPERTY(EditAnywhere) float Range = 230.0f;
	UPROPERTY(EditAnywhere) int32 Damage = 1;
	UPROPERTY(EditAnywhere) bool bHeavy = false;
	/** Step toward the target as the blow lands, in cm. */
	UPROPERTY(EditAnywhere) float Lunge = 40.0f;

	FACAttack() {}
	FACAttack(FName InName, float InWindup, float InRecover, bool bInHeavy = false, float InLunge = 40.0f)
		: Name(InName), Windup(InWindup), Recover(InRecover), bHeavy(bInHeavy), Lunge(InLunge) {}
};

/** A run of blows with one rest at the end: the unit the player learns to read. */
USTRUCT()
struct FACAttackString
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) TArray<FACAttack> Attacks;
	UPROPERTY(EditAnywhere) float RestAfter = 1.2f;
	/** Shown under the picture when the string starts: story told inside the fight. */
	UPROPERTY(EditAnywhere) FString Line;
};
