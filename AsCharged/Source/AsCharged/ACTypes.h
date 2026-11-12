#pragma once

#include "CoreMinimal.h"
#include "ACPoses.h"
#include "ACTypes.generated.h"

UENUM()
enum class EACAttackResult : uint8
{
	Missed,
	Hit,
	Parried,
};

/** The four blows. One button answers all of them; the pose tells the player when, not which. */
UENUM()
enum class EACAttackKind : uint8
{
	Cut,      // down from the shoulder
	Sweep,    // flat, from the hip
	Thrust,   // straight in
	Heavy,    // both hands, from overhead
	Shot,     // a pistol, from across the room
};

/** How a blow looks on both bodies, beat by beat. */
struct FACAttackLook
{
	EACPose Windup;    // attacker: drawn back
	EACPose Tell;      // attacker: the last coil, with the glint
	EACPose Clash;     // attacker: stopped on the guard (parried)
	EACPose Through;   // attacker: the blow carried through (it landed, or met air)
	EACPose Parry;     // defender: the guard that answers it
	EACPose Deflect;   // defender: the blow thrown off
};

inline const FACAttackLook& ACLookFor(EACAttackKind Kind)
{
	static const FACAttackLook Looks[] = {
		{ EACPose::E_Windup, EACPose::E_Tell, EACPose::E_Clash, EACPose::E_Strike, EACPose::Parry, EACPose::Deflect },
		{ EACPose::E_SweepWindup, EACPose::E_SweepTell, EACPose::E_SweepClash, EACPose::E_SweepStrike, EACPose::ParryLow, EACPose::DeflectLow },
		{ EACPose::E_ThrustWindup, EACPose::E_ThrustTell, EACPose::E_ThrustClash, EACPose::E_ThrustStrike, EACPose::ParrySide, EACPose::DeflectSide },
		{ EACPose::E_HeavyWindup, EACPose::E_HeavyTell, EACPose::E_HeavyClash, EACPose::E_HeavyStrike, EACPose::ParryHigh, EACPose::DeflectHigh },
		{ EACPose::Aim, EACPose::Aim, EACPose::Fire, EACPose::Fire, EACPose::ParrySide, EACPose::DeflectSide },
	};
	return Looks[static_cast<int32>(Kind)];
}

/** One blow. Times are in game seconds. */
USTRUCT()
struct FACAttack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) EACAttackKind Kind = EACAttackKind::Cut;
	/** From the start of the wind-up to the moment the blow lands. */
	UPROPERTY(EditAnywhere) float Windup = 0.70f;
	/** After the blow, before the next action. */
	UPROPERTY(EditAnywhere) float Recover = 0.40f;
	UPROPERTY(EditAnywhere) float Range = 230.0f;
	UPROPERTY(EditAnywhere) int32 Damage = 1;
	UPROPERTY(EditAnywhere) bool bHeavy = false;
	/** Step toward the target as the blow lands, in cm. */
	UPROPERTY(EditAnywhere) float Lunge = 40.0f;
	/**
	 * A teaching blow: each step shows the tell 30 ms earlier and holds the parry 35 ms longer
	 * (the same steps a retake gives). The first blows of the film carry four; the last carry none.
	 */
	UPROPERTY(EditAnywhere) float Ease = 0.0f;

	FACAttack() {}
	FACAttack(EACAttackKind InKind, float InWindup, float InRecover)
		: Kind(InKind), Windup(InWindup), Recover(InRecover),
		  Range(InKind == EACAttackKind::Shot ? 3000.0f : 230.0f), bHeavy(InKind == EACAttackKind::Heavy),
		  Lunge(InKind == EACAttackKind::Shot ? 0.0f : (InKind == EACAttackKind::Heavy || InKind == EACAttackKind::Thrust ? 60.0f : 40.0f)) {}

	FACAttack Eased(float Steps) const
	{
		FACAttack Copy = *this;
		Copy.Ease = Steps;
		return Copy;
	}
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
