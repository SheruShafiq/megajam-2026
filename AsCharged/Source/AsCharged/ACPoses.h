// Written by Scripts/bake_poses.py from Poses/fighter.json. Do not edit by hand: bake again.
#pragma once

#include "CoreMinimal.h"

/** Key N of a body's pose library holds pose N. */
enum class EACPose : uint8
{
	Idle,
	Walk0,
	Walk1,
	Walk2,
	Walk3,
	Walk4,
	Walk5,
	Walk6,
	Walk7,
	Aim,
	AimStep1,
	AimStep2,
	AimStep3,
	Parry,
	Deflect,
	Reel,
	Down,
	E_Guard,
	E_Step1,
	E_Step2,
	E_Step3,
	E_Windup,
	E_Tell,
	E_Strike,
	E_HeavyWindup,
	E_HeavyStrike,
	E_Thrown,
	E_Broken,
	Ready,
	E_Clash,
	E_SweepWindup,
	E_SweepTell,
	E_SweepStrike,
	E_SweepClash,
	E_ThrustWindup,
	E_ThrustTell,
	E_ThrustStrike,
	E_ThrustClash,
	E_HeavyTell,
	E_HeavyClash,
	ParryLow,
	DeflectLow,
	ParrySide,
	DeflectSide,
	ParryHigh,
	DeflectHigh,
	Plead,
	Edge,
	Preside,
	GavelUp,
	Watch,
	G_Ready,
	Fire,
	Draw,
	Riposte,
	Greet,
	Still,
	Lean,
	Count,
};

inline constexpr float ACPoseFps = 15.0f;

/** Pose names in key order, for things that are posed by name (level actors, tools). */
inline const TCHAR* const ACPoseNames[] = {
	TEXT("Idle"),
	TEXT("Walk0"),
	TEXT("Walk1"),
	TEXT("Walk2"),
	TEXT("Walk3"),
	TEXT("Walk4"),
	TEXT("Walk5"),
	TEXT("Walk6"),
	TEXT("Walk7"),
	TEXT("Aim"),
	TEXT("AimStep1"),
	TEXT("AimStep2"),
	TEXT("AimStep3"),
	TEXT("Parry"),
	TEXT("Deflect"),
	TEXT("Reel"),
	TEXT("Down"),
	TEXT("E_Guard"),
	TEXT("E_Step1"),
	TEXT("E_Step2"),
	TEXT("E_Step3"),
	TEXT("E_Windup"),
	TEXT("E_Tell"),
	TEXT("E_Strike"),
	TEXT("E_HeavyWindup"),
	TEXT("E_HeavyStrike"),
	TEXT("E_Thrown"),
	TEXT("E_Broken"),
	TEXT("Ready"),
	TEXT("E_Clash"),
	TEXT("E_SweepWindup"),
	TEXT("E_SweepTell"),
	TEXT("E_SweepStrike"),
	TEXT("E_SweepClash"),
	TEXT("E_ThrustWindup"),
	TEXT("E_ThrustTell"),
	TEXT("E_ThrustStrike"),
	TEXT("E_ThrustClash"),
	TEXT("E_HeavyTell"),
	TEXT("E_HeavyClash"),
	TEXT("ParryLow"),
	TEXT("DeflectLow"),
	TEXT("ParrySide"),
	TEXT("DeflectSide"),
	TEXT("ParryHigh"),
	TEXT("DeflectHigh"),
	TEXT("Plead"),
	TEXT("Edge"),
	TEXT("Preside"),
	TEXT("GavelUp"),
	TEXT("Watch"),
	TEXT("G_Ready"),
	TEXT("Fire"),
	TEXT("Draw"),
	TEXT("Riposte"),
	TEXT("Greet"),
	TEXT("Still"),
	TEXT("Lean"),
};

inline EACPose ACPoseByName(FName Name)
{
	for (int32 Index = 0; Index < static_cast<int32>(EACPose::Count); ++Index)
	{
		if (Name == ACPoseNames[Index])
		{
			return static_cast<EACPose>(Index);
		}
	}
	return static_cast<EACPose>(0);
}

// Where a held thing sits in each hand bone's space (thing +X out of the thumb side, +Z along the fingers).
inline const FTransform ACGripRight(FQuat(0.011961, 0.050466, 0.027595, 0.998273), FVector(0.922, -3.153, 7.380));
inline const FTransform ACGripLeft(FQuat(-0.003648, -0.016993, 0.999754, 0.013776), FVector(-0.140, -3.251, 7.393));
