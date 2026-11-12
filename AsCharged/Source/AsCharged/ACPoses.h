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
	Count,
};

inline constexpr float ACPoseFps = 15.0f;

// Where a held thing sits in each hand bone's space (thing +X out of the thumb side, +Z along the fingers).
inline const FTransform ACGripRight(FQuat(0.011961, 0.050466, 0.027595, 0.998273), FVector(0.922, -3.153, 7.380));
inline const FTransform ACGripLeft(FQuat(-0.003648, -0.016993, 0.999754, 0.013776), FVector(-0.140, -3.251, 7.393));
