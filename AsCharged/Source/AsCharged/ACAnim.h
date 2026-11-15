#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "BonePose.h"
#include "ACAnim.generated.h"

class UAnimSequence;

/** The eight walking clips of one body and what they are worth. */
USTRUCT()
struct FACGait
{
	GENERATED_BODY()

	/** Forward, back, left, right. */
	UPROPERTY() TObjectPtr<UAnimSequence> Walk[4] = {};
	UPROPERTY() TObjectPtr<UAnimSequence> Jog[4] = {};
	UPROPERTY() TObjectPtr<UAnimSequence> Idle = nullptr;
	/** A calmer walk, forward only: what a heavy man does at his own pace. Optional. */
	UPROPERTY() TObjectPtr<UAnimSequence> Stroll = nullptr;
	/** Ground a clip covers per second at its own speed (the clips play in place). */
	float WalkSpeed = 314.0f;
	float JogSpeed = 627.0f;
	float StrollSpeed = 210.0f;

	bool IsUsable() const { return Idle && Walk[0] && Walk[1] && Walk[2] && Walk[3]; }
};

/** What the game asks of a body this frame, handed to the worker thread whole. */
struct FACAnimFrame
{
	// The pose layer: one key of the pose library, reached by a short blend from wherever the body was.
	const UAnimSequence* Library = nullptr;
	float PoseTime = 0.0f;
	int32 PoseSerial = 0;        // changes when the key changes: the blend starts again from the pose then shown
	float PoseAlpha = 1.0f;      // 0 at the change, 1 when the key is reached
	bool bPoseIsIdle = false;    // the key asked for is "stand": the idle clip breathes instead of a still key
	const UAnimSequence* PoseClip = nullptr;   // the stance asked for exists as a living clip: it loops here instead of a key
	float PoseClipTime = 0.0f;

	// Walking. The clips, copied as plain pointers (the instance keeps them alive).
	const UAnimSequence* Walk[4] = {};
	const UAnimSequence* Jog[4] = {};
	const UAnimSequence* Idle = nullptr;
	const UAnimSequence* Stroll = nullptr;
	float StrollPhase = 0.0f;
	float StrollWeight = 0.0f;   // how much of the walk is the calm forward one
	float StrollAmount = 0.0f;   // its own stride: 0 standing, 1 full
	bool bCarry = false;         // something is carried in the left hand: that arm does not swing with the walk
	float JogAmount = 0.0f;      // 0: walking clips. 1: jogging clips.
	float GaitAmount = 0.0f;     // 0: the idle clip. 1: the full stride.
	float Stride = 0.0f;         // 0: standing in the pose layer. 1: walking.
	bool bUpperFromPose = false; // walking with a stance: legs walk, the spine and arms keep the pose layer
	FVector2D Along = FVector2D(1.0, 0.0);   // which way the feet go, in the body's own frame (forward, right)
	float Speed = 0.0f;
	float Phase = 0.0f;          // 0..1 through the walking cycle
	float IdleTime = 0.0f;

	// One clip over everything: a hit, a shot, a fall.
	const UAnimSequence* Action = nullptr;
	float ActionTime = 0.0f;
	float ActionWeight = 0.0f;
	bool bActionUpperOnly = false;
	int32 ActionSerial = 0;      // changes when a clip starts: the picture cross-fades from what it showed then
	float ActionAlpha = 1.0f;    // 0 at the start of that cross-fade, 1 when it is over

	// Hands that hold: one-frame clips of curled fingers, laid over the fingers of a hand with something in it.
	const UAnimSequence* GripRight = nullptr;
	const UAnimSequence* GripLeft = nullptr;

	// Hands put on things: where a hand bone should be in the world (and how it is turned), and how much of that
	// holds. A clip made by a generator does not know where the bench is; the arm is solved to it afterwards.
	FTransform PinRight = FTransform::Identity;
	FTransform PinLeft = FTransform::Identity;
	float PinRightWeight = 0.0f;
	float PinLeftWeight = 0.0f;
	bool bPinRightTurn = false;   // the hand's turn is given too (a thing held level), not only its place
	bool bPinLeftTurn = false;

	// Two hands on a pistol (Nov 13, the human: Axon's "second hand so high", "head down when he's aiming"): the left hand
	// holds a virtual handle set in the gun's frame, the head turned to look along the barrel.
	float AimHold = 0.0f;
	FTransform GunInHand = FTransform::Identity;      // the pistol in hand_r
	FTransform LeftFist = FTransform::Identity;       // a held thing in hand_l (the body's own fist grip)
	FTransform HandleInGun = FTransform::Identity;    // the support hand's virtual handle, in the gun's frame
	float HeadLevel = 1.0f;
	float HeadUp = 0.0f;
	bool bKnifeWrist = false;
	FQuat KnifeWrist = FQuat::Identity;
	float Look = 0.0f;
	FVector LookAt = FVector::ZeroVector;   // world
	float Recoil = 0.0f;   // a shot's kick in the right arm, 1 at the shot, gone in about a seventh of a second
	// The gun and pose pass, P2 (NOW.md): the arm aims, not the gun. The whole right arm turns about the shoulder until
	// the barrel's line passes through AimArmAt (world); the hold in the hand never changes.
	float AimArm = 0.0f;
	FVector AimArmAt = FVector::ZeroVector;
	bool bGunWrist = false;   // a solved pistol in the right hand: the wrist held straight, the barrel along the forearm
};

struct FACAnimProxy : public FAnimInstanceProxy
{
	FACAnimProxy() = default;
	explicit FACAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	void Locomotion(FPoseContext& Out) const;
	void Direction(const UAnimSequence* const Clips[4], FPoseContext& Out) const;
	const TArray<float>& UpperWeights(const FBoneContainer& Bones);
	void BuildMasks(const FBoneContainer& Bones);

	FACAnimFrame Frame;
	FCompactHeapPose LastPoseLayer;   // what the pose layer showed last frame
	FCompactHeapPose FromPose;        // where the current blend set out from
	int32 SeenSerial = -1;
	bool bHaveLast = false;
	FCompactHeapPose LastFinal;       // the whole body as it was shown last frame
	FCompactHeapPose FromFinal;       // the whole body as it was when the current clip began
	int32 SeenAction = -1;
	bool bHaveFinal = false;
	TArray<float> Upper;              // per bone: 1 from the first spine bone up, 0 for hips and legs
	TArray<float> LeftArm;            // per bone: most of 1 down the left arm, 0 elsewhere
	TArray<bool> FingersRight;        // per bone: everything below the right hand bone
	TArray<bool> FingersLeft;
	uint16 UpperSerial = 0;
	bool bUpperBuilt = false;
};

/**
 * How a body moves. There is no animation blueprint; the blend is written here.
 *
 * Three layers. The pose layer is the game's own key poses (guard, wind-up, strike, parry...), each reached by a
 * short eased blend from whatever the body was doing, so nothing snaps. Under it, when the body is moving, real
 * walking and jogging clips drive the legs (and the whole body, when it has no stance to keep). Over both, one
 * clip at a time can play through: a hit, a shot, a fall.
 *
 * Until Nov 12 a body showed one key at a time and jumped to the next ("limited animation"). The human called
 * the result god awful, and it was.
 */
UCLASS()
class ASCHARGED_API UACAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** The key to show from now on; BlendSeconds to get there. Quick for a blow, slower for a stance. */
	void SetPose(UAnimSequence* Library, float Time, float BlendSeconds, bool bIsIdle);
	/** A stance that exists as a clip (a fighting stance, a held guard): it loops in the pose layer, reached by the
	 *  same blend as a key. Hand-keyed stances are dead between keys; measured Nov 12, they were 86 % of his frames. */
	void SetPoseClip(UAnimSequence* Clip, float BlendSeconds);
	/** Walk this frame. bStance: keep the pose layer on the upper body. */
	void SetStride(bool bWalking, bool bStance);
	void SetGait(const FACGait& NewGait) { Gait = NewGait; }
	bool CanWalk() const { return Gait.IsUsable(); }
	void SetCarry(bool bNowCarrying) { bCarry = bNowCarrying; }
	/** Play one clip over everything, once, cross-fading from whatever the body shows now. bHold: stay on its
	 *  last frame (a fall). StartTime: begin inside the clip. LandTime and SecondsToLand: the clip is played
	 *  faster or slower up to LandTime so that moment arrives SecondsToLand from now (a blow lands when the
	 *  game says it lands), and at its own speed after. */
	void PlayAction(UAnimSequence* Clip, float BlendIn = 0.08f, float BlendOut = 0.2f, bool bHold = false, bool bUpperOnly = false,
		float StartTime = 0.0f, float LandTime = -1.0f, float SecondsToLand = 0.0f);
	void StopAction(float BlendOut = 0.2f);
	/** How fast this body's one-off clips run (his note, Nov 14 evening: "it all feels like it's playing at 0.5x"). */
	float ActionRate = 1.0f;
	/** His play, Nov 15 evening: "all the court viewers share the same animation, they're all doing the exact same thing":
	 *  each body breathes on its own clock (where in its idle it starts, and how fast it runs). */
	void SetIdleClock(float Offset, float Rate) { IdleTime = PoseClipTime = Offset; IdleRate = Rate; }
	float IdleRate = 1.0f;
	/** >0: the walk comes in and goes out over this long, eased (the 141's entrance: "you see him in combat stance, switch
	 *  to a walk abruptly ... and then abruptly switch back"). 0: the quick blend of play. */
	float StrideBlend = 0.0f;
	/** The fingers of a hand that holds something: a one-frame clip of the curl for that thing, or null for an open hand.
	 *  Every clip drives the fingers open, so the curl is laid over all of them, last. */
	void SetGrip(UAnimSequence* Right, UAnimSequence* Left) { GripRight = Right; GripLeft = Left; }
	bool IsActionPlaying() const { return Action != nullptr && !bActionEnding; }
	/** Put a hand on a place in the world (Weight 0: let go). bTurn: the transform's rotation is the hand's too. */
	void PinHand(bool bRight, const FTransform& World, float Weight, bool bTurn);
	/** Both hands on the pistol, eyes along the barrel (while the body aims). GunInHand: the gun in hand_r;
	 *  LeftFist: where a held thing sits in hand_l. */
	void SetAimHold(bool bOn, const FTransform& InGunInHand, const FTransform& InLeftFist)
	{
		bAimHold = bOn; GunInHand = InGunInHand; LeftFist = InLeftFist;
	}
	/** Keep the head up, looking level ahead (along the barrel while aiming). */
	void SetHeadUp(bool bOn) { bHeadUp = bOn; }
	/** A shot: the right forearm and hand kick up and come back (his note 26, Nov 13 night: "Clyde shows no shooting
	 *  animation"; the fire clip was there, too small to read under the aim). Applied with the hand solver, last. */
	void KickRecoil(float Amount = 1.0f) { Recoil = FMath::Max(Recoil, Amount); }
	/** The arm aims the pistol (P2): the right arm turned about the shoulder so the barrel's line meets World; off when
	 *  bOn is false. Blended in and out over about a seventh of a second. */
	void SetAimArm(bool bOn, const FVector& World = FVector::ZeroVector) { bAimArm = bOn; bAimArmAtPlayer = false; if (bOn) { AimArmAt = World; } }
	/** How fast the aim solve blends in and out, weight per second (7: a seventh of a second). P8: over a performed raise
	 *  it comes in slowly, as the clip's arm comes up, so the solve bends the arm onto the target instead of swinging it. */
	float AimArmRate = 7.0f;
	/** The same, at the player's chest, followed every frame (a gunman with nothing else to aim his arm). */
	void SetAimArmAtPlayer(bool bOn) { bAimArmAtPlayer = bOn; bAimArm = bOn; }
	/** A solved pistol in the right hand (the gun and pose pass): the wrist is held straight, so the barrel continues the
	 *  forearm whatever the clip does with the hand. GunInHand: the pistol in hand_r. */
	void SetGunWrist(bool bOn, const FTransform& InGunInHand) { bGunWrist = bOn; if (bOn) { GunInHand = InGunInHand; } }
	/** The arm is aimed in full (blended all the way in), and at what. */
	bool IsArmAiming() const { return bAimArm && AimArm > 0.95f; }
	FVector ArmAimTarget() const { return AimArmAt; }
	/** The last solve, for the GUNCHECK line (written by the evaluation, read on the game thread). */
	mutable float DbgSolveStartDeg = -1.0f, DbgSolveEndDeg = -1.0f;
	mutable FName DbgUpper, DbgLower;
	mutable FVector DbgTargetCS = FVector::ZeroVector;
	mutable FTransform DbgToWorld = FTransform::Identity;
	/** Turn the head toward a place in the world (the opponent's head), or let go. */
	// (let go: the head eases back from the last thing it looked at; it used to take the world's origin as its target
	// for that third of a second, and snapped toward it: his play, Nov 15 evening, "Clyde's head very violently goes up
	// and down for a second and his chest pops out" between Vee's lines and Axon's)
	void SetLookAt(bool bOn, const FVector& World = FVector::ZeroVector) { bLook = bOn; if (bOn) { LookAt = World; } }
	/** A knife in the right hand: its wrist turned by ac.KnifeWrist (the knuckles forward, not cocked up; Nov 13). */
	void SetKnifeWrist(bool bOn) { bKnifeWrist = bOn; }

	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FACAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override { delete static_cast<FACAnimProxy*>(InProxy); }

private:
	friend struct FACAnimProxy;

	UPROPERTY() TObjectPtr<UAnimSequence> Library;
	UPROPERTY() FACGait Gait;
	UPROPERTY() TObjectPtr<UAnimSequence> Action;
	UPROPERTY() TObjectPtr<UAnimSequence> PoseClip;
	UPROPERTY() TObjectPtr<UAnimSequence> GripRight;
	UPROPERTY() TObjectPtr<UAnimSequence> GripLeft;

	FTransform PinRight = FTransform::Identity;
	FTransform PinLeft = FTransform::Identity;
	float PinRightWeight = 0.0f;
	float PinLeftWeight = 0.0f;
	bool bPinRightTurn = false;
	bool bPinLeftTurn = false;

	float Recoil = 0.0f;
	bool bAimArm = false;
	bool bAimArmAtPlayer = false;
	bool bGunWrist = false;
	float AimArm = 0.0f;
	FVector AimArmAt = FVector::ZeroVector;
	bool bAimHold = false;
	float AimHold = 0.0f;
	bool bHeadUp = false;
	float HeadUp = 0.0f;
	bool bLook = false;
	float Look = 0.0f;
	FVector LookAt = FVector::ZeroVector;
	bool bKnifeWrist = false;
	FTransform GunInHand = FTransform::Identity;
	FTransform LeftFist = FTransform::Identity;

	float PoseClipTime = 0.0f;
	float PoseTime = 0.0f;
	int32 PoseSerial = 0;
	float PoseBlend = 0.14f;
	float PoseClock = 0.0f;
	bool bPoseIsIdle = false;

	bool bWalking = false;
	bool bStance = false;
	float Stride = 0.0f;
	FVector2D Along = FVector2D(1.0, 0.0);
	float Speed = 0.0f;
	float GaitSpeed = 0.0f;      // the speed the gait's mix reads: rises with him at once, settles over a step as he stops
	float Phase = 0.0f;
	float StrollPhase = 0.0f;
	float IdleTime = 0.0f;
	bool bCarry = false;

	float ActionTime = 0.0f;
	float ActionWeight = 0.0f;
	float ActionIn = 0.08f;
	float ActionOut = 0.2f;
	float ActionLand = -1.0f;
	float ActionPreRate = 1.0f;
	/** A long wind-up is held coiled at the top instead of played slow (Nov 13): where, and for how much longer. */
	float ActionCoilAt = -1.0f;
	float ActionCoilLeft = 0.0f;
	float ActionClock = 1000.0f;   // seconds since the last clip began; large: no cross-fade is running
	int32 ActionSerial = 0;
	bool bActionHold = false;
	bool bActionEnding = false;
	bool bActionUpperOnly = false;
};
