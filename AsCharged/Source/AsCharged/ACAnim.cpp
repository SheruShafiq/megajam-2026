#include "ACAnim.h"
#include "HAL/IConsoleManager.h"
#include "ACFighter.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/Skeleton.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TwoBoneIK.h"

namespace
{
	const FName FirstUpperBone(TEXT("spine_01"));
	const FName FirstLeftArmBone(TEXT("clavicle_l"));

	/** False when the clip gave only an empty pose (its data not ready): the caller leaves it out. */
	bool Sample(const UAnimSequence* Clip, double Time, FPoseContext& Into, bool bLoop)
	{
		// Never at the very end of a clip that does not loop (Nov 13, measured: a pose asked for at exactly its length came
		// back empty, scale zero, so every bone under it shrank to a point: heads and chests vanished 0.4 to 0.7 s into a
		// shot or a blow taken, as the clip ended and faded out. This, not the root families below, was the vanishing).
		const double Length = Clip->GetPlayLength();
		if (!bLoop && Length > 0.0)
		{
			Time = FMath::Clamp(Time, 0.0, FMath::Max(0.0, Length - 1.0 / 240.0));
		}
		// A pose that comes back empty is read again a little earlier, up to a third of a second back (the rest pose instead
		// was a T-pose on every shot: the human, Nov 13). Each clip that does it is named once in the log.
		const auto Empty = [&Into]()
		{
			for (const FCompactPoseBoneIndex Bone : Into.Pose.ForEachBoneIndex())
			{
				if (Into.Pose[Bone].GetScale3D().GetAbsMin() < 0.01 || Into.Pose[Bone].ContainsNaN())
				{
					return true;
				}
			}
			return false;
		};
		double Try = Time;
		for (int32 Attempt = 0; Attempt < 11; ++Attempt)
		{
			FAnimationPoseData Data(Into);
			Clip->GetAnimationPose(Data, FAnimExtractContext(Try, false, FDeltaTimeRecord(), bLoop));
			if (!Empty())
			{
				break;
			}
			static TSet<FString> Named;
			if (!Named.Contains(Clip->GetName()))
			{
				Named.Add(Clip->GetName());
				UE_LOG(LogTemp, Warning, TEXT("ACANIM %s came back empty at %.3f of %.3f s"), *Clip->GetName(), Try, Length);
			}
			Try = FMath::Max(0.0, Try - 1.0 / 30.0);
		}
		if (Empty())
		{
			return false;
		}
		// Two families of clips (Nov 13, found by measuring his bones mid-shot): the library and Y-up imports keep
		// "stand up" in the root (roll -90) and the hips; the upright imports keep the root at rest. Each plays well
		// alone, but a pose of one blended with a pose of the other folds the body at the hips: he vanished on every
		// hit, and a pistol shot laid his chest flat. Every clip is put in the upright form as it is read: the root's
		// turn moves onto its children, the root stays at rest. The body looks the same; any two poses now blend.
		FCompactPose& Pose = Into.Pose;
		const FCompactPoseBoneIndex Root(0);
		const FQuat Turn = Pose[Root].GetRotation();
		if (!Turn.Equals(FQuat::Identity, 0.001))
		{
			const FTransform RootTurn(Turn);
			const FBoneContainer& Bones = Pose.GetBoneContainer();
			for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
			{
				if (Bone.GetInt() != 0 && Bones.GetParentBoneIndex(Bone) == Root)
				{
					Pose[Bone] = Pose[Bone] * RootTurn;
				}
			}
			Pose[Root].SetRotation(FQuat::Identity);
		}
		return true;
	}

	/**
	 * A body of other proportions playing clips made for another (Nov 13: the human's Meshy cast wears the old bodies'
	 * skeletons, so every clip, pose library and curl binds unchanged). Clips store each bone's full local transform,
	 * the old body's bone lengths included: played as they are, the new body takes the old one's shape. The rigs keep
	 * every bone's axes, so a clip's rotations mean the same on both; only the lengths come from the body itself (its
	 * mesh's rest pose), and the pelvis height is scaled by the ratio of the two pelvises. The old bodies (mesh rest =
	 * skeleton rest) are left exactly as they were.
	 */
	void OwnProportions(FCompactPose& Pose)
	{
		const FBoneContainer& Bones = Pose.GetBoneContainer();
		const USkeleton* Skeleton = Bones.GetSkeletonAsset();
		const int32 PelvisMesh = Bones.GetPoseBoneIndexForBoneName(FName(TEXT("pelvis")));
		if (!Skeleton || PelvisMesh == INDEX_NONE)
		{
			return;
		}
		const FCompactPoseBoneIndex Pelvis = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(PelvisMesh));
		const int32 PelvisSkeleton = Bones.GetSkeletonIndex(Pelvis);
		const TArray<FTransform>& SkeletonRest = Skeleton->GetReferenceSkeleton().GetRefBonePose();
		if (Pelvis.GetInt() == INDEX_NONE || !SkeletonRest.IsValidIndex(PelvisSkeleton))
		{
			return;
		}
		const FVector Mine = Pose.GetRefPose(Pelvis).GetTranslation();
		const FVector Theirs = SkeletonRest[PelvisSkeleton].GetTranslation();
		if (FVector::Dist(Mine, Theirs) < 0.5)
		{
			return;   // the body the clips were made for
		}
		const double Scale = Theirs.Size() > 1.0 ? Mine.Size() / Theirs.Size() : 1.0;
		for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
		{
			if (Bone.GetInt() == 0)
			{
				continue;   // the root: the game's and the clip's travel
			}
			if (Bone == Pelvis)
			{
				Pose[Bone].SetTranslation(Pose[Bone].GetTranslation() * Scale);
				continue;
			}
			Pose[Bone].SetTranslation(Pose.GetRefPose(Bone).GetTranslation());
		}
	}

	/** Into = Into moved toward Other by Alpha (per bone, or all bones alike). */
	void BlendToward(FCompactPose& Into, const FCompactPose& Other, float Alpha, const TArray<float>* PerBone = nullptr, bool bInvert = false)
	{
		if (Alpha <= 0.0f || Into.GetNumBones() != Other.GetNumBones())
		{
			return;
		}
		for (const FCompactPoseBoneIndex Bone : Into.ForEachBoneIndex())
		{
			float Weight = Alpha;
			if (PerBone && PerBone->IsValidIndex(Bone.GetInt()))
			{
				const float Mask = (*PerBone)[Bone.GetInt()];
				Weight *= bInvert ? 1.0f - Mask : Mask;
			}
			if (Weight > 0.0f)
			{
				FTransform Mixed;
				Mixed.Blend(Into[Bone], Other[Bone], FMath::Min(Weight, 1.0f));
				Into[Bone] = Mixed;
			}
		}
	}
}

// ------------------------------------------------------------------------------------------------ the game's side

// His note 29 (Nov 14): "transition from one animation to the other is very much snap into the next". Most calls asked
// for 0.03-0.08 s, one or two frames. Every blend now takes at least this long (0 still means a cut). A feel number: his.
static TAutoConsoleVariable<float> CVarACBlendFloor(TEXT("ac.BlendFloor"), 0.16f,
	TEXT("The shortest blend into any clip or held pose, seconds (his note 29: moves snapped into each other). 0: as each call asks."));

void UACAnimInstance::SetPose(UAnimSequence* NewLibrary, float Time, float BlendSeconds, bool bIsIdle)
{
	if (BlendSeconds > 0.0f)
	{
		BlendSeconds = FMath::Max(BlendSeconds, CVarACBlendFloor.GetValueOnGameThread() * 1.15f);
	}
	if (!PoseClip && NewLibrary == Library && FMath::IsNearlyEqual(Time, PoseTime, 0.001f) && bIsIdle == bPoseIsIdle)
	{
		return;
	}
	PoseClip = nullptr;
	Library = NewLibrary;
	PoseTime = Time;
	PoseBlend = BlendSeconds;
	PoseClock = 0.0f;
	bPoseIsIdle = bIsIdle;
	++PoseSerial;
}

void UACAnimInstance::SetPoseClip(UAnimSequence* Clip, float BlendSeconds)
{
	if (BlendSeconds > 0.0f)
	{
		BlendSeconds = FMath::Max(BlendSeconds, CVarACBlendFloor.GetValueOnGameThread() * 1.15f);
	}
	if (Clip == PoseClip)
	{
		return;
	}
	PoseClip = Clip;
	PoseClipTime = 0.0f;
	PoseBlend = BlendSeconds;
	PoseClock = 0.0f;
	bPoseIsIdle = false;
	++PoseSerial;
}

void UACAnimInstance::SetStride(bool bNowWalking, bool bNowStance)
{
	bWalking = bNowWalking;
	if (bNowWalking)
	{
		bStance = bNowStance;   // while the stride fades out it fades as what it was
	}
}

static TAutoConsoleVariable<float> CVarACLookAt(
	TEXT("ac.LookAt"), 1.0f,
	TEXT("How far a fighting body turns its head toward its opponent (0 the clip's own head, 1 all the way, at most 60 degrees). Live. (Nov 13: Vee stared off while she fought.)"));
static TAutoConsoleVariable<float> CVarACWristMax(
	TEXT("ac.WristMax"), 80.0f,
	TEXT("No wrist bends further than this (degrees between forearm and hand) on any body; the hand is swung back to it (Nov 13, the human: no joint a human cannot do; the judge's presiding clip held 94-110). 0: off."));
static TAutoConsoleVariable<FString> CVarACKnifeWrist(
	TEXT("ac.KnifeWrist"), TEXT("-30 0 0"),
	TEXT("A knife in the right hand: its wrist turned by these degrees (about the hand bone's own X, Y, Z) over whatever the clip does (the human, Nov 13: her hand curls up to hold the knife, not down). Live."));
static TAutoConsoleVariable<FString> CVarACSupport(
	TEXT("ac.Support"), TEXT("-1 3.5 8 0"),
	TEXT("Where the support hand holds a pistol: x y z (cm) of a virtual handle in the gun's frame (+Z the barrel, +X the slide side, from the grip's middle) and its turn about the barrel (degrees). Live."));
static TAutoConsoleVariable<float> CVarACAimHead(
	TEXT("ac.AimHead"), 1.0f,
	TEXT("How far an aiming body's head turns to look along the barrel (0 the clip's own head, 1 all the way). Live."));
static TAutoConsoleVariable<int32> CVarACTwoHands(
	TEXT("ac.TwoHands"), 1,
	TEXT("1: an aiming pistol is held in both hands, eyes along the barrel (Nov 13); 0: the clip's own arms and head."));

static TAutoConsoleVariable<int32> CVarACWindupCoil(
	TEXT("ac.WindupCoil"), 0,
	TEXT("1: a blow whose wind-up the game makes longer than its clip winds up at full speed and holds at the top; 0: the old slow-motion wind-up."));
static TAutoConsoleVariable<float> CVarACRecoverRate(
	TEXT("ac.RecoverRate"), 1.0f,
	TEXT("How fast a blow's clip plays after it lands (its recovery back to guard): 1 its own speed, 1.5 half again faster. Yours to set."));

void UACAnimInstance::PlayAction(UAnimSequence* Clip, float BlendIn, float BlendOut, bool bHold, bool bUpperOnly,
	float StartTime, float LandTime, float SecondsToLand)
{
	if (!Clip)
	{
		return;
	}
	Action = Clip;
	ActionTime = StartTime;
	ActionWeight = 1.0f;   // at once: the cross-fade from the picture as it was does the easing in
	ActionClock = 0.0f;
	++ActionSerial;
	ActionIn = BlendIn <= 0.001f ? 0.001f : FMath::Max(BlendIn, CVarACBlendFloor.GetValueOnGameThread());   // 0 is a cut: instant (his second play: Vee seen standing, then kneeling)
	ActionOut = FMath::Max(BlendOut, 0.001f);
	ActionLand = LandTime;
	ActionPreRate = LandTime > StartTime && SecondsToLand > 0.01f ? FMath::Clamp((LandTime - StartTime) / SecondsToLand, 0.3f, 3.0f) : 1.0f;
	// A wind-up longer than the clip's own (the game gives a readable tell) used to be the whole clip in slow motion, down to
	// a third of its speed (the human, Nov 13: "painfully slow"). Now the body winds up at the clip's own speed, holds
	// coiled at the top (creeping on a little), and strikes at full speed: the blow lands at the same moment.
	ActionCoilAt = -1.0f;
	ActionCoilLeft = 0.0f;
	if (CVarACWindupCoil.GetValueOnGameThread() != 0 && ActionPreRate < 1.0f && LandTime > StartTime)
	{
		const float Strike = FMath::Min(0.22f, LandTime - StartTime);          // the fall of the blow, at full speed
		const float Creep = 0.08f;
		ActionCoilAt = LandTime - Strike;
		ActionCoilLeft = (SecondsToLand - (LandTime - StartTime)) / (1.0f - Creep);
		ActionPreRate = 1.0f;
	}
	bActionHold = bHold;
	bActionEnding = false;
	bActionUpperOnly = bUpperOnly;
}

void UACAnimInstance::StopAction(float BlendOut)
{
	if (Action)
	{
		ActionOut = FMath::Max(BlendOut, 0.001f);
		bActionEnding = true;
	}
}

void UACAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (AACFighter* Wearer = Cast<AACFighter>(TryGetPawnOwner()))
	{
		Wearer->UpdateEyes();   // the eyes' glow follows the head (his note 19)
		Wearer->CheckGunHold(DeltaSeconds);   // P3: the hold measured while a pistol is out
	}
	PoseClock += DeltaSeconds;
	IdleTime += DeltaSeconds * IdleRate;
	PoseClipTime += DeltaSeconds * IdleRate;
	if (bAimArmAtPlayer)
	{
		if (const APawn* Him = UGameplayStatics::GetPlayerPawn(this, 0); Him && Him != TryGetPawnOwner())
		{
			AimArmAt = Him->GetActorLocation() + FVector(0.0f, 0.0f, 35.0f);   // his chest
		}
		else
		{
			bAimArm = false;
		}
	}

	if (const APawn* Body = TryGetPawnOwner())
	{
		const FVector Velocity = Body->GetVelocity();
		Speed = Velocity.Size2D();
		// his play, Nov 15 evening: "the run to stationary animation transition isn't great": he stops in a tenth of a
		// second, and the jog, the walk and the stand were all crossed in six frames. The mix now comes down over a step.
		GaitSpeed = Speed;   // (eased down over a step for an hour on Nov 15 evening: the legs walked on after he stopped, "a little ice skate move")
		if (Speed > 5.0f)
		{
			const FVector Local = Body->GetActorRotation().UnrotateVector(Velocity);
			const FVector2D Want = FVector2D(Local.X, Local.Y).GetSafeNormal();
			Along = FMath::Vector2DInterpTo(Along, Want, DeltaSeconds, 10.0f);
		}
	}

	const bool bCanWalk = Gait.IsUsable();
	const float StrideWant = bWalking && bCanWalk ? 1.0f : 0.0f;
	Stride = StrideBlend > 0.0f ? FMath::FInterpConstantTo(Stride, StrideWant, DeltaSeconds, 1.0f / StrideBlend) : FMath::FInterpTo(Stride, StrideWant, DeltaSeconds, 9.0f);
	if (bCanWalk)
	{
		// The clips are a brisk walk (over 3 m/s) and a jog. A heavy man at half that speed gets the walk mixed
		// with standing still (a shorter stride) and played a little slower, so his feet keep up with the floor.
		const float JogAmount = Gait.Jog[0] ? FMath::SmoothStep(260.0f, 430.0f, GaitSpeed) : 0.0f;
		const float GaitAmount = FMath::Clamp(GaitSpeed / (Gait.WalkSpeed * 0.733f), 0.0f, 1.0f);   // 230 for the brisk walk; a slower gait's own share
		const float ClipSpeed = FMath::Lerp(Gait.WalkSpeed, Gait.JogSpeed, JogAmount) * FMath::Max(GaitAmount, 0.4f);
		const float Rate = FMath::Clamp(Speed / FMath::Max(ClipSpeed, 1.0f), 0.5f, 1.5f);
		const float WalkLength = Gait.Walk[0]->GetPlayLength();
		const float Length = Gait.Jog[0] ? FMath::Lerp(WalkLength, Gait.Jog[0]->GetPlayLength(), JogAmount) : WalkLength;
		Phase = FMath::Frac(Phase + DeltaSeconds * Rate / FMath::Max(Length, 0.1f));
		if (Gait.Stroll)
		{
			const float StrollRate = FMath::Clamp(Speed / FMath::Max(Gait.StrollSpeed, 1.0f), 0.55f, 1.35f);
			StrollPhase = FMath::Frac(StrollPhase + DeltaSeconds * StrollRate / FMath::Max(Gait.Stroll->GetPlayLength(), 0.1f));
		}
	}

	{
		// on in a fifth of a second; let go in a twelfth: half on, the hand is between the gun and where the clip has it,
		// and the wrist between two turns bent past 110 degrees for a moment (measured Nov 13)
		const float Want = bAimHold && CVarACTwoHands.GetValueOnGameThread() != 0 ? 1.0f : 0.0f;
		AimHold = FMath::FInterpConstantTo(AimHold, Want, DeltaSeconds, Want > AimHold ? 5.0f : 12.0f);
	}
	Recoil = FMath::Max(0.0f, Recoil - DeltaSeconds * 7.0f);
	AimArm = FMath::FInterpConstantTo(AimArm, bAimArm ? 1.0f : 0.0f, DeltaSeconds, FMath::Max(AimArmRate, 0.1f));
	HeadUp = FMath::FInterpConstantTo(HeadUp, bHeadUp && CVarACTwoHands.GetValueOnGameThread() != 0 ? 1.0f : 0.0f, DeltaSeconds, 3.0f);
	Look = FMath::FInterpConstantTo(Look, bLook && CVarACLookAt.GetValueOnGameThread() > 0.0f ? FMath::Min(CVarACLookAt.GetValueOnGameThread(), 1.0f) : 0.0f, DeltaSeconds, 3.0f);
	ActionClock += DeltaSeconds;   // always: a body that never played a clip must not wait in a cross-fade for ever
	if (Action)
	{
		const float Length = Action->GetPlayLength();
		if (ActionCoilLeft > 0.0f && ActionTime >= ActionCoilAt)
		{
			ActionCoilLeft -= DeltaSeconds;
			ActionTime += DeltaSeconds * 0.08f;   // coiled: alive, not frozen
		}
		else
		{
			const bool bBefore = ActionLand >= 0.0f && ActionTime < ActionLand;
			ActionTime += DeltaSeconds * ActionRate * (bBefore ? ActionPreRate : (ActionLand >= 0.0f ? FMath::Max(CVarACRecoverRate.GetValueOnGameThread(), 0.2f) : 1.0f));   // only a blow's recovery
		}
		if (!bActionEnding)
		{
			if (bActionHold)
			{
				ActionTime = FMath::Min(ActionTime, Length);
			}
			else if (ActionTime >= Length - ActionOut)
			{
				bActionEnding = true;
			}
		}
		if (bActionEnding)
		{
			ActionTime = FMath::Min(ActionTime, Length);
			ActionWeight -= DeltaSeconds / ActionOut;
			if (ActionWeight <= 0.0f)
			{
				Action = nullptr;
				ActionWeight = 0.0f;
				bActionEnding = false;
			}
		}
	}
}

// ------------------------------------------------------------------------------------------------ the worker's side

void FACAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	const UACAnimInstance* Body = Cast<UACAnimInstance>(InAnimInstance);
	if (!Body)
	{
		return;
	}
	Frame.Library = Body->Library;
	Frame.PoseTime = Body->PoseTime;
	Frame.PoseSerial = Body->PoseSerial;
	Frame.PoseAlpha = Body->PoseBlend <= 0.0f ? 1.0f : FMath::Clamp(Body->PoseClock / Body->PoseBlend, 0.0f, 1.0f);
	Frame.bPoseIsIdle = Body->bPoseIsIdle;
	Frame.PoseClip = Body->PoseClip;
	Frame.PoseClipTime = Body->PoseClipTime;

	const bool bGait = Body->Gait.IsUsable();
	for (int32 Way = 0; Way < 4; ++Way)
	{
		Frame.Walk[Way] = bGait ? Body->Gait.Walk[Way].Get() : nullptr;
		Frame.Jog[Way] = bGait ? Body->Gait.Jog[Way].Get() : nullptr;
	}
	Frame.Idle = Body->Gait.Idle;
	const bool bJog = bGait && Frame.Jog[0] && Frame.Jog[1] && Frame.Jog[2] && Frame.Jog[3];
	Frame.JogAmount = bJog ? FMath::SmoothStep(260.0f, 430.0f, Body->GaitSpeed) : 0.0f;
	Frame.GaitAmount = FMath::Clamp(Body->GaitSpeed / (Body->Gait.WalkSpeed * 0.733f), 0.0f, 1.0f);
	Frame.Stride = bGait ? (Body->StrideBlend > 0.0f ? FMath::SmoothStep(0.0f, 1.0f, Body->Stride) : Body->Stride) : 0.0f;
	Frame.Stroll = bGait ? Body->Gait.Stroll.Get() : nullptr;
	Frame.StrollPhase = Body->StrollPhase;
	// The calm walk serves a body going forward at a walking pace; faster, or sideways, the brisk clips take over.
	Frame.StrollWeight = Frame.Stroll ? FMath::Clamp(static_cast<float>(Body->Along.X), 0.0f, 1.0f) * (1.0f - FMath::SmoothStep(235.0f, 300.0f, Body->Speed)) : 0.0f;
	Frame.StrollAmount = FMath::Clamp(Body->Speed / 140.0f, 0.0f, 1.0f);
	Frame.bCarry = Body->bCarry;
	Frame.bUpperFromPose = Body->bStance;
	Frame.Along = Body->Along;
	Frame.Speed = Body->Speed;
	Frame.Phase = Body->Phase;
	Frame.IdleTime = Body->IdleTime;

	Frame.Action = Body->Action;
	Frame.ActionTime = Body->ActionTime;
	Frame.ActionWeight = Body->ActionWeight;
	Frame.bActionUpperOnly = Body->bActionUpperOnly;
	Frame.ActionSerial = Body->ActionSerial;
	Frame.ActionAlpha = FMath::Clamp(Body->ActionClock / FMath::Max(Body->ActionIn, 0.001f), 0.0f, 1.0f);
	Frame.GripRight = Body->GripRight;
	Frame.GripLeft = Body->GripLeft;
	Frame.PinRight = Body->PinRight;
	Frame.PinLeft = Body->PinLeft;
	Frame.PinRightWeight = Body->PinRightWeight;
	Frame.PinLeftWeight = Body->PinLeftWeight;
	Frame.bPinRightTurn = Body->bPinRightTurn;
	Frame.bPinLeftTurn = Body->bPinLeftTurn;
	Frame.AimHold = Body->AimHold;
	Frame.Recoil = Body->Recoil;
	Frame.AimArm = Body->AimArm;
	Frame.bGunWrist = Body->bGunWrist;
	Frame.AimArmAt = Body->AimArmAt;
	Frame.HeadUp = Body->HeadUp;
	Frame.Look = Body->Look;
	Frame.LookAt = Body->LookAt;
	Frame.bKnifeWrist = Body->bKnifeWrist;
	{
		TArray<FString> Parts;
		CVarACKnifeWrist.GetValueOnGameThread().ParseIntoArray(Parts, TEXT(" "));
		FQuat Q = FQuat::Identity;
		for (int32 k = 0; k < 3 && k < Parts.Num(); ++k)
		{
			const FVector Axis = k == 0 ? FVector::XAxisVector : (k == 1 ? FVector::YAxisVector : FVector::ZAxisVector);
			Q = Q * FQuat(Axis, FMath::DegreesToRadians(FCString::Atof(*Parts[k])));
		}
		Frame.KnifeWrist = Q;
	}
	Frame.GunInHand = Body->GunInHand;
	Frame.LeftFist = Body->LeftFist;
	{
		TArray<FString> Parts;
		CVarACSupport.GetValueOnGameThread().ParseIntoArray(Parts, TEXT(" "));
		float V[4] = { -1.0f, 3.5f, 8.0f, 0.0f };
		for (int32 k = 0; k < 4 && k < Parts.Num(); ++k)
		{
			V[k] = FCString::Atof(*Parts[k]);
		}
		Frame.HandleInGun = FTransform(FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(V[3])), FVector(V[0], V[1], V[2]));
	}
	Frame.HeadLevel = FMath::Clamp(CVarACAimHead.GetValueOnGameThread(), 0.0f, 1.0f);
}

void FACAnimProxy::BuildMasks(const FBoneContainer& Bones)
{
	if (bUpperBuilt && UpperSerial == Bones.GetSerialNumber() && Upper.Num() == Bones.GetCompactPoseNumBones())
	{
		return;
	}
	bUpperBuilt = true;
	UpperSerial = Bones.GetSerialNumber();
	const FReferenceSkeleton& Reference = Bones.GetReferenceSkeleton();
	const int32 Spine = Reference.FindBoneIndex(FirstUpperBone);
	const int32 Arm = Reference.FindBoneIndex(FirstLeftArmBone);
	Upper.SetNumZeroed(Bones.GetCompactPoseNumBones());
	LeftArm.SetNumZeroed(Bones.GetCompactPoseNumBones());
	const int32 HandRight = Reference.FindBoneIndex(TEXT("hand_r"));
	const int32 HandLeft = Reference.FindBoneIndex(TEXT("hand_l"));
	FingersRight.Init(false, Bones.GetCompactPoseNumBones());
	FingersLeft.Init(false, Bones.GetCompactPoseNumBones());
	for (int32 Index = 0; Index < Upper.Num(); ++Index)
	{
		const int32 MeshBone = Bones.MakeMeshPoseIndex(FCompactPoseBoneIndex(Index)).GetInt();
		Upper[Index] = Spine != INDEX_NONE && (MeshBone == Spine || Reference.BoneIsChildOf(MeshBone, Spine)) ? 1.0f : 0.0f;
		// 0.85, not 1: the carrying arm still answers the walk a little, or it looks nailed to the body.
		LeftArm[Index] = Arm != INDEX_NONE && (MeshBone == Arm || Reference.BoneIsChildOf(MeshBone, Arm)) ? 0.85f : 0.0f;
		FingersRight[Index] = HandRight != INDEX_NONE && Reference.BoneIsChildOf(MeshBone, HandRight);
		FingersLeft[Index] = HandLeft != INDEX_NONE && Reference.BoneIsChildOf(MeshBone, HandLeft);
	}
}

const TArray<float>& FACAnimProxy::UpperWeights(const FBoneContainer& Bones)
{
	BuildMasks(Bones);
	return Upper;
}

void FACAnimProxy::Direction(const UAnimSequence* const Clips[4], FPoseContext& Out) const
{
	// Forward or back, mixed with left or right: never more than two clips at once.
	const float Fore = static_cast<float>(Frame.Along.X);
	const float Side = static_cast<float>(Frame.Along.Y);
	const UAnimSequence* Main = Fore >= 0.0f ? Clips[0] : Clips[1];
	const UAnimSequence* Cross = Side >= 0.0f ? Clips[3] : Clips[2];
	const float MainWeight = FMath::Abs(Fore);
	const float CrossWeight = FMath::Abs(Side);
	Sample(Main, Frame.Phase * Main->GetPlayLength(), Out, true);
	if (CrossWeight > 0.02f)
	{
		FPoseContext Other(Out);
		Sample(Cross, Frame.Phase * Cross->GetPlayLength(), Other, true);
		BlendToward(Out.Pose, Other.Pose, CrossWeight / FMath::Max(MainWeight + CrossWeight, 0.001f));
	}
}

void FACAnimProxy::Locomotion(FPoseContext& Out) const
{
	Sample(Frame.Idle, FMath::Fmod(Frame.IdleTime, Frame.Idle->GetPlayLength()), Out, true);
	FPoseContext Still(Out);
	Still.Pose.CopyBonesFrom(Out.Pose);
	if (Frame.GaitAmount > 0.01f && Frame.StrollWeight < 0.99f)
	{
		FPoseContext Gait(Out);
		Direction(Frame.Walk, Gait);
		if (Frame.JogAmount > 0.01f)
		{
			FPoseContext Jog(Out);
			Direction(Frame.Jog, Jog);
			BlendToward(Gait.Pose, Jog.Pose, Frame.JogAmount);
		}
		BlendToward(Out.Pose, Gait.Pose, Frame.GaitAmount);
	}
	if (Frame.Stroll && Frame.StrollWeight > 0.01f)
	{
		FPoseContext Calm(Out);
		Sample(Frame.Stroll, Frame.StrollPhase * Frame.Stroll->GetPlayLength(), Calm, true);
		BlendToward(Still.Pose, Calm.Pose, Frame.StrollAmount);
		BlendToward(Out.Pose, Still.Pose, Frame.StrollWeight);
	}
}

namespace
{
	// No wrist past ac.WristMax: the hand swung back toward the forearm's line, about the axis the bend is around (the
	// judge's presiding hand on the gavel held 94 deg on his new body, 110 on the old; Nov 13, the human's rule).
	void ClampWrists(FCompactPose& Pose)
	{
		const float MaxDeg = CVarACWristMax.GetValueOnAnyThread();
		const FBoneContainer& Bones = Pose.GetBoneContainer();
		static const TCHAR* const WristBones[2][2] = { { TEXT("hand_r"), TEXT("middle_01_r") }, { TEXT("hand_l"), TEXT("middle_01_l") } };
		for (const auto& Names : WristBones)
		{
			if (MaxDeg <= 0.0f)
			{
				break;
			}
			const int32 HandMesh = Bones.GetPoseBoneIndexForBoneName(Names[0]);
			const int32 KnuckleMesh = Bones.GetPoseBoneIndexForBoneName(Names[1]);
			if (HandMesh == INDEX_NONE || KnuckleMesh == INDEX_NONE)
			{
				continue;
			}
			const FCompactPoseBoneIndex Hand = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(HandMesh));
			FCompactPoseBoneIndex Knuckle = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(KnuckleMesh));
			if (!Hand.IsValid() || !Knuckle.IsValid())
			{
				continue;
			}
			// the knuckle in the hand's own space (through any bone between them)
			FVector InHand = FVector::ZeroVector;
			bool bReached = false;
			for (FCompactPoseBoneIndex B = Knuckle; B.IsValid(); B = Bones.GetParentBoneIndex(B))
			{
				if (B == Hand)
				{
					bReached = true;
					break;
				}
				InHand = Pose[B].TransformPosition(InHand);
			}
			const FVector Forearm = Pose[Hand].GetTranslation().GetSafeNormal();   // in the forearm's space
			if (!bReached || InHand.IsNearlyZero() || Forearm.IsNearlyZero())
			{
				continue;
			}
			const FQuat HandRot = Pose[Hand].GetRotation();
			const FVector Pointing = HandRot.RotateVector(InHand).GetSafeNormal();
			const float Bend = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Forearm, Pointing), -1.0f, 1.0f)));
			if (Bend > MaxDeg)
			{
				const FQuat Back = FQuat::FindBetweenNormals(Pointing, Forearm);
				const FQuat Part(Back.GetRotationAxis(), FMath::DegreesToRadians(Bend - MaxDeg));
				Pose[Hand].SetRotation((Part * HandRot).GetNormalized());
			}
		}
	}
}

bool FACAnimProxy::Evaluate(FPoseContext& Output)
{
	Output.ResetToRefPose();

	// The pose layer: the key the game asked for, reached from wherever this layer was when it asked.
	if (Frame.PoseClip && Frame.PoseClip->GetPlayLength() > 2.5f)
	{
		// A long clip held as a pose loops with its tail blended into its head (his second play: the kitchen's clips "very
		// obviously started looping to the beginning"): the loop is the clip less X; for the first X of each pass the
		// pose comes from the end of the last pass, easing into the start.
		const float X = 0.6f;
		const float Len = Frame.PoseClip->GetPlayLength();
		const float T = FMath::Fmod(Frame.PoseClipTime, Len - X);
		Sample(Frame.PoseClip, T, Output, false);
		if (T < X && Frame.PoseClipTime >= Len - X)
		{
			FPoseContext Tail(Output);
			if (Sample(Frame.PoseClip, T + Len - X, Tail, false))
			{
				BlendToward(Output.Pose, Tail.Pose, 1.0f - FMath::SmoothStep(0.0f, 1.0f, T / X));
			}
		}
	}
	else if (Frame.PoseClip && Frame.PoseClip->GetPlayLength() > 0.05f)
	{
		Sample(Frame.PoseClip, FMath::Fmod(Frame.PoseClipTime, Frame.PoseClip->GetPlayLength()), Output, true);
	}
	else if (Frame.bPoseIsIdle && Frame.Idle)
	{
		Sample(Frame.Idle, FMath::Fmod(Frame.IdleTime, Frame.Idle->GetPlayLength()), Output, true);
	}
	else if (Frame.Library)
	{
		Sample(Frame.Library, Frame.PoseTime, Output, false);
	}
	const bool bSameShape = bHaveLast && LastPoseLayer.GetNumBones() == Output.Pose.GetNumBones();
	if (Frame.PoseSerial != SeenSerial)
	{
		SeenSerial = Frame.PoseSerial;
		if (bSameShape)
		{
			FromPose.CopyBonesFrom(LastPoseLayer);
		}
		else
		{
			FromPose.CopyBonesFrom(Output.Pose);
		}
	}
	if (Frame.PoseAlpha < 1.0f && FromPose.GetNumBones() == Output.Pose.GetNumBones())
	{
		// Out of the old pose quickly, into the new one gently: the eye reads the arrival.
		const float Eased = 1.0f - FMath::Square(1.0f - Frame.PoseAlpha);
		for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
		{
			FTransform Mixed;
			Mixed.Blend(FromPose[Bone], Output.Pose[Bone], Eased);
			Output.Pose[Bone] = Mixed;
		}
	}
	LastPoseLayer.CopyBonesFrom(Output.Pose);
	bHaveLast = true;

	// A held key is a statue. Measured on Nov 12 (Scripts/motion_probe.py): in the first duel no bone of the accused
	// moved a millimetre on 86 % of frames, and the human saw it as a character that lags. So a key never stands
	// alone: the standing clip's own movement (what it is now, less what it was at its start: breath, the sway
	// of a body keeping its balance) is laid over whatever stance the game asked for.
	if (!Frame.PoseClip && !Frame.bPoseIsIdle && Frame.Library && Frame.Idle && Frame.Idle->GetPlayLength() > 0.1f)
	{
		FPoseContext Now(Output), Start(Output);
		Sample(Frame.Idle, FMath::Fmod(Frame.IdleTime, Frame.Idle->GetPlayLength()), Now, true);
		Sample(Frame.Idle, 0.0f, Start, true);
		for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
		{
			const FQuat Turn = Now.Pose[Bone].GetRotation() * Start.Pose[Bone].GetRotation().Inverse();
			Output.Pose[Bone].SetRotation((Turn * Output.Pose[Bone].GetRotation()).GetNormalized());
			Output.Pose[Bone].AddToTranslation(Now.Pose[Bone].GetTranslation() - Start.Pose[Bone].GetTranslation());
		}
	}

	// Walking: the whole body, or the hips and legs under a stance the pose layer keeps.
	if (Frame.Stride > 0.001f && Frame.Idle && Frame.Walk[0])
	{
		FPoseContext Walk(Output);
		Locomotion(Walk);
		if (Frame.bUpperFromPose)
		{
			BlendToward(Output.Pose, Walk.Pose, Frame.Stride, &UpperWeights(Output.Pose.GetBoneContainer()), true);
		}
		else if (Frame.bCarry)
		{
			BuildMasks(Output.Pose.GetBoneContainer());
			BlendToward(Output.Pose, Walk.Pose, Frame.Stride, &LeftArm, true);   // the arm that carries keeps still
		}
		else
		{
			BlendToward(Output.Pose, Walk.Pose, Frame.Stride);
		}
	}

	// One clip over everything.
	if (Frame.Action && Frame.ActionWeight > 0.001f)
	{
		FPoseContext Act(Output);
		const bool bActReady = Sample(Frame.Action, Frame.ActionTime, Act, false);
		// The game moves bodies, never a clip: the ground a clip covers with its root (a lunge, a step back) is left
		// out, and the capsule covers it instead. Only the travel: the root keeps the clip's own turn and height.
		// (The first version of this, on the evening of Nov 12, put the whole root back to the skeleton's rest: the
		// library clips stand their bodies up with the root, so every blow was delivered lying on the floor. The
		// human saw it on his laptop before the lead had looked at a single frame of it.)
		{
			FPoseContext First(Output);
			Sample(Frame.Action, 0.0, First, false);
			const FVector Start = First.Pose[FCompactPoseBoneIndex(0)].GetTranslation();
			FTransform& Root = Act.Pose[FCompactPoseBoneIndex(0)];
			Root.SetTranslation(FVector(Start.X, Start.Y, Root.GetTranslation().Z));
		}
		if (!bActReady)
		{
			// its data not ready yet: the body stays as it was rather than take an empty pose
		}
		else if (Frame.bActionUpperOnly)
		{
			BlendToward(Output.Pose, Act.Pose, Frame.ActionWeight, &UpperWeights(Output.Pose.GetBoneContainer()), false);
		}
		else
		{
			BlendToward(Output.Pose, Act.Pose, Frame.ActionWeight);
		}
	}

	// A clip that has just begun is reached from the body as it was a moment ago, whatever that was: a guard,
	// a walk, the middle of the last blow. One blow can follow another with no stop at the guard between.
	const bool bSameBody = bHaveFinal && LastFinal.GetNumBones() == Output.Pose.GetNumBones();
	if (Frame.ActionSerial != SeenAction)
	{
		SeenAction = Frame.ActionSerial;
		if (bSameBody)
		{
			FromFinal.CopyBonesFrom(LastFinal);
		}
		else
		{
			FromFinal.CopyBonesFrom(Output.Pose);
		}
	}
	if (Frame.ActionAlpha < 1.0f && FromFinal.GetNumBones() == Output.Pose.GetNumBones())
	{
		const float Eased = FMath::SmoothStep(0.0f, 1.0f, Frame.ActionAlpha);
		for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
		{
			FTransform Mixed;
			Mixed.Blend(FromFinal[Bone], Output.Pose[Bone], Eased);
			Output.Pose[Bone] = Mixed;
		}
	}
	// Hands that hold. Every clip above drives the fingers open; a hand with something in it closes on it.
	if (Frame.GripRight || Frame.GripLeft)
	{
		BuildMasks(Output.Pose.GetBoneContainer());
		const auto Close = [&Output](const UAnimSequence* Curl, const TArray<bool>& Fingers)
		{
			if (!Curl || Fingers.Num() != Output.Pose.GetNumBones())
			{
				return;
			}
			FPoseContext Hand(Output);
			Sample(Curl, 0.0, Hand, false);
			for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
			{
				if (Fingers[Bone.GetInt()])
				{
					Output.Pose[Bone].SetRotation(Hand.Pose[Bone].GetRotation());
				}
			}
		};
		Close(Frame.GripRight, FingersRight);
		if (Frame.bKnifeWrist && !Frame.KnifeWrist.Equals(FQuat::Identity))
		{
			const int32 Mesh = Output.Pose.GetBoneContainer().GetPoseBoneIndexForBoneName(TEXT("hand_r"));
			if (Mesh != INDEX_NONE)
			{
				const FCompactPoseBoneIndex Hand = Output.Pose.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Mesh));
				if (Hand.IsValid())
				{
					Output.Pose[Hand].SetRotation((Output.Pose[Hand].GetRotation() * Frame.KnifeWrist).GetNormalized());
				}
			}
		}
		Close(Frame.GripLeft, FingersLeft);
	}

	ClampWrists(Output.Pose);

	// kept before the body's own lengths go on: the next clip blends from it, and it is scaled again at the end (stored
	// after, every blend into a clip lifted the judge 18 cm and let him settle: his hips are a fifth higher than the faceless')
	LastFinal.CopyBonesFrom(Output.Pose);
	bHaveFinal = true;
	OwnProportions(Output.Pose);

	// Hands put on things, last of all: the arm is solved from the shoulder to where the game says the hand is (the
	// engine's own two-bone solver). The elbow keeps the side it was already on.
	if (Frame.PinRightWeight > 0.001f || Frame.PinLeftWeight > 0.001f || Frame.AimHold > 0.001f || Frame.HeadUp > 0.001f || Frame.Look > 0.001f || Frame.Recoil > 0.001f || Frame.AimArm > 0.001f || Frame.bGunWrist)
	{
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		FCSPose<FCompactPose> Whole;
		Whole.InitPose(Output.Pose);
		const FTransform& ToWorld = GetComponentTransform();
		const auto Pin = [&](const FName HandName, const FTransform& World, float Weight, bool bTurn)
		{
			const int32 HandBone = Bones.GetPoseBoneIndexForBoneName(HandName);
			if (Weight <= 0.001f || HandBone == INDEX_NONE)
			{
				return;
			}
			const FCompactPoseBoneIndex Hand = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(HandBone));
			if (!Hand.IsValid() || Hand.IsRootBone())
			{
				return;
			}
			const FCompactPoseBoneIndex Lower = Bones.GetParentBoneIndex(Hand);
			if (!Lower.IsValid() || Lower.IsRootBone())
			{
				return;
			}
			const FCompactPoseBoneIndex Upper = Bones.GetParentBoneIndex(Lower);
			if (!Upper.IsValid())
			{
				return;
			}
			FTransform Shoulder = Whole.GetComponentSpaceTransform(Upper);
			FTransform Elbow = Whole.GetComponentSpaceTransform(Lower);
			FTransform Wrist = Whole.GetComponentSpaceTransform(Hand);
			const FTransform Wanted = World.GetRelativeTransform(ToWorld);
			const FVector Reach = FMath::Lerp(Wrist.GetLocation(), Wanted.GetLocation(), Weight);
			// the elbow bends the way it already bends: out from the line between shoulder and wrist
			const FVector Middle = (Shoulder.GetLocation() + Wrist.GetLocation()) * 0.5;
			FVector Out = Elbow.GetLocation() - Middle;
			if (!Out.Normalize())
			{
				Out = FVector(0, 0, -1);
			}
			const FVector Bend = (Shoulder.GetLocation() + Reach) * 0.5 + Out * 40.0;
			AnimationCore::SolveTwoBoneIK(Shoulder, Elbow, Wrist, Bend, Reach, false, 1.0, 1.0);
			if (bTurn)
			{
				Wrist.SetRotation(FQuat::Slerp(Wrist.GetRotation(), Wanted.GetRotation(), Weight).GetNormalized());
			}
			Whole.SetComponentSpaceTransform(Upper, Shoulder);
			Whole.SetComponentSpaceTransform(Lower, Elbow);
			Whole.SetComponentSpaceTransform(Hand, Wrist);
		};
		Pin(TEXT("hand_r"), Frame.PinRight, Frame.PinRightWeight, Frame.bPinRightTurn);
		Pin(TEXT("hand_l"), Frame.PinLeft, Frame.PinLeftWeight, Frame.bPinLeftTurn);
		if (Frame.bGunWrist)
		{
			// The wrist held straight on a pistol (P3 found every clip bending it 23 to 33 degrees, so the barrel left the
			// forearm by as much): the hand turned about the wrist by the least that lays the barrel along the forearm.
			const int32 HandMesh = Bones.GetPoseBoneIndexForBoneName(TEXT("hand_r"));
			const FCompactPoseBoneIndex Hand = HandMesh == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(HandMesh));
			const FCompactPoseBoneIndex Lower = Hand.IsValid() && !Hand.IsRootBone() ? Bones.GetParentBoneIndex(Hand) : FCompactPoseBoneIndex(INDEX_NONE);
			if (Hand.IsValid() && Lower.IsValid())
			{
				FTransform Wrist = Whole.GetComponentSpaceTransform(Hand);
				const FVector Fore = (Wrist.GetLocation() - Whole.GetComponentSpaceTransform(Lower).GetLocation()).GetSafeNormal();
				const FTransform Gun = Frame.GunInHand * Wrist;
				const FVector Barrel = Gun.GetRotation().RotateVector(FVector::ZAxisVector).GetSafeNormal();
				if (!Fore.IsNearlyZero() && !Barrel.IsNearlyZero())
				{
					Wrist.SetRotation((FQuat::FindBetweenNormals(Barrel, Fore) * Wrist.GetRotation()).GetNormalized());
					Whole.SetComponentSpaceTransform(Hand, Wrist);
				}
			}
		}
		if (Frame.AimArm > 0.001f)
		{
			// P2: the arm aims. The pistol stays as the hand holds it; the whole right arm (upper arm, forearm, hand)
			// turns about the shoulder until the barrel's line passes through the target. Three passes: each turn
			// moves the gun, and with it the line to the target. At most 70 degrees from the clip's own arm.
			const int32 HandMesh = Bones.GetPoseBoneIndexForBoneName(TEXT("hand_r"));
			const FCompactPoseBoneIndex Hand = HandMesh == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(HandMesh));
			const FCompactPoseBoneIndex Lower = Hand.IsValid() && !Hand.IsRootBone() ? Bones.GetParentBoneIndex(Hand) : FCompactPoseBoneIndex(INDEX_NONE);
			const FCompactPoseBoneIndex UpperArm = Lower.IsValid() && !Lower.IsRootBone() ? Bones.GetParentBoneIndex(Lower) : FCompactPoseBoneIndex(INDEX_NONE);
			if (Hand.IsValid() && Lower.IsValid() && UpperArm.IsValid())
			{
				const FVector Target = ToWorld.InverseTransformPosition(Frame.AimArmAt);
				// The full correction is solved, then the blend's share of it applied (Nov 15, P8): each pass used to step by
				// weight x what was left, and twelve passes converge on the whole turn at any weight over about a fifth, so the
				// "seventh of a second" blend was a snap (and swung a performed raise up the moment the solve came in).
				const FTransform U0 = Whole.GetComponentSpaceTransform(UpperArm);
				const FTransform Lo0 = Whole.GetComponentSpaceTransform(Lower);
				const FTransform Ha0 = Whole.GetComponentSpaceTransform(Hand);
				const FVector Pivot0 = U0.GetLocation();
				FQuat Total = FQuat::Identity;
				float Spent = 0.0f;
				float StartDeg = -1.0f, EndDeg = 0.0f;
				for (int32 Pass = 0; Pass < 12; ++Pass)   // close targets converge slowly: each turn moves the gun too
				{
					FTransform U = Whole.GetComponentSpaceTransform(UpperArm);
					FTransform Lo = Whole.GetComponentSpaceTransform(Lower);
					FTransform Ha = Whole.GetComponentSpaceTransform(Hand);
					const FTransform Gun = Frame.GunInHand * Ha;
					const FVector Barrel = Gun.GetRotation().RotateVector(FVector::ZAxisVector).GetSafeNormal();
					const FVector Want = (Target - Gun.GetLocation()).GetSafeNormal();
					if (Want.IsNearlyZero())
					{
						break;
					}
					FQuat Delta = FQuat::FindBetweenNormals(Barrel, Want);
					FVector Axis;
					float Angle = 0.0f;
					Delta.ToAxisAndAngle(Axis, Angle);
					if (StartDeg < 0.0f) { StartDeg = FMath::RadiansToDegrees(Angle); }
					EndDeg = FMath::RadiansToDegrees(Angle);
					Angle = FMath::Min(Angle, FMath::DegreesToRadians(120.0f) - Spent);   // a hanging arm raised to the aim is 90
					if (Angle <= 0.0005f)   // under 0.03 degrees
					{
						break;
					}
					Spent += Angle;
					Delta = FQuat(Axis, Angle);
					Total = (Delta * Total).GetNormalized();
					const FVector Pivot = U.GetLocation();
					const auto Spin = [&Delta, &Pivot](FTransform& T)
					{
						T.SetLocation(Pivot + Delta.RotateVector(T.GetLocation() - Pivot));
						T.SetRotation((Delta * T.GetRotation()).GetNormalized());
					};
					Spin(U);
					Spin(Lo);
					Spin(Ha);
					Whole.SetComponentSpaceTransform(UpperArm, U);
					Whole.SetComponentSpaceTransform(Lower, Lo);
					Whole.SetComponentSpaceTransform(Hand, Ha);
				}
				if (Frame.AimArm < 0.999f)
				{
					// the blend's share of the whole turn, about the shoulder, from the arm as the clip had it
					const FQuat Part = FQuat::Slerp(FQuat::Identity, Total, FMath::Clamp(Frame.AimArm, 0.0f, 1.0f)).GetNormalized();
					const auto Turn = [&Part, &Pivot0](FTransform T)
					{
						T.SetLocation(Pivot0 + Part.RotateVector(T.GetLocation() - Pivot0));
						T.SetRotation((Part * T.GetRotation()).GetNormalized());
						return T;
					};
					Whole.SetComponentSpaceTransform(UpperArm, Turn(U0));
					Whole.SetComponentSpaceTransform(Lower, Turn(Lo0));
					Whole.SetComponentSpaceTransform(Hand, Turn(Ha0));
				}
				if (const UACAnimInstance* Inst = Cast<UACAnimInstance>(GetAnimInstanceObject()))
				{
					Inst->DbgSolveStartDeg = StartDeg;
					Inst->DbgTargetCS = Target;
					Inst->DbgToWorld = ToWorld;
					Inst->DbgSolveEndDeg = EndDeg;
					Inst->DbgUpper = Bones.GetReferenceSkeleton().GetBoneName(Bones.MakeMeshPoseIndex(UpperArm).GetInt());
					Inst->DbgLower = Bones.GetReferenceSkeleton().GetBoneName(Bones.MakeMeshPoseIndex(Lower).GetInt());
				}
			}
		}
		if (Frame.Recoil > 0.001f)
		{
			// The shot's kick: the forearm turns up about the elbow and the hand about the wrist, across the barrel; a
			// support hand pinned to the gun below follows it. Eased in fast, out slower (Recoil falls 1 -> 0).
			const int32 HandMesh = Bones.GetPoseBoneIndexForBoneName(TEXT("hand_r"));
			const FCompactPoseBoneIndex Hand = HandMesh == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(HandMesh));
			const FCompactPoseBoneIndex Lower = Hand.IsValid() && !Hand.IsRootBone() ? Bones.GetParentBoneIndex(Hand) : FCompactPoseBoneIndex(INDEX_NONE);
			if (Hand.IsValid() && Lower.IsValid())
			{
				const FTransform Gun = Frame.GunInHand * Whole.GetComponentSpaceTransform(Hand);
				const FVector Barrel = Gun.GetRotation().RotateVector(FVector::ZAxisVector).GetSafeNormal();
				FVector Across = FVector::CrossProduct(Barrel, FVector::ZAxisVector);
				if (Across.Normalize())
				{
					const float K = FMath::Sin(Frame.Recoil * HALF_PI);   // fast up, slower down
					FTransform Fore = Whole.GetComponentSpaceTransform(Lower);
					Fore.SetRotation((FQuat(Across, FMath::DegreesToRadians(13.0f * K)) * Fore.GetRotation()).GetNormalized());
					Whole.SetComponentSpaceTransform(Lower, Fore);
					FTransform Wrist = Whole.GetComponentSpaceTransform(Hand);
					Wrist.SetRotation((FQuat(Across, FMath::DegreesToRadians(9.0f * K)) * Wrist.GetRotation()).GetNormalized());
					Whole.SetComponentSpaceTransform(Hand, Wrist);
				}
			}
		}
		if (Frame.AimHold > 0.001f)
		{
			const auto BoneOf = [&](const TCHAR* Name) -> FCompactPoseBoneIndex
			{
				const int32 Mesh = Bones.GetPoseBoneIndexForBoneName(Name);
				return Mesh == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Mesh));
			};
			const FCompactPoseBoneIndex RightHand = BoneOf(TEXT("hand_r"));
			if (RightHand.IsValid())
			{
				// the support hand: the gun from the right hand as it is now, the virtual handle on it, the left fist round it
				const FTransform Gun = Frame.GunInHand * Whole.GetComponentSpaceTransform(RightHand);
				const FTransform Handle = Frame.HandleInGun * Gun;
				const FTransform LeftHandCS = Frame.LeftFist.Inverse() * Handle;
				Pin(TEXT("hand_l"), LeftHandCS * ToWorld, Frame.AimHold, true);
			}
		}
		// the head held up (Nov 13, the human: Axon's "head down when he's aiming"; it hung at rest too: his clips were
		// made for the first-day brother, whose neck bones rest at other angles): the head's forward, as it is in the
		// body's rest pose, turned toward level ahead, or along the barrel while aiming; neck two fifths, head the rest;
		// at most 50 degrees
		if ((Frame.HeadUp > 0.001f || Frame.Look > 0.001f) && Frame.HeadLevel > 0.001f)
		{
			const auto BoneAt = [&](const TCHAR* Name) -> FCompactPoseBoneIndex
			{
				const int32 Mesh = Bones.GetPoseBoneIndexForBoneName(Name);
				return Mesh == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Mesh));
			};
			const FCompactPoseBoneIndex Neck = BoneAt(TEXT("neck_01")), Head = BoneAt(TEXT("head")), RightHand = BoneAt(TEXT("hand_r"));
			if (Neck.IsValid() && Head.IsValid())
			{
				FTransform HeadRef = FTransform::Identity;   // the head's rest transform in component space
				for (FCompactPoseBoneIndex B = Head; B.IsValid(); B = Bones.GetParentBoneIndex(B))
				{
					HeadRef = HeadRef * Bones.GetRefPoseTransform(B);
				}
				const FVector ForwardLocal = HeadRef.GetRotation().UnrotateVector(FVector(0, 1, 0));   // the body faces +Y
				const FTransform HeadNow = Whole.GetComponentSpaceTransform(Head);
				const FVector Looking = HeadNow.GetRotation().RotateVector(ForwardLocal).GetSafeNormal();
				FVector Wanted(Looking.X, Looking.Y, 0.0);   // level, the way the face already points
				Wanted = Wanted.GetSafeNormal(UE_SMALL_NUMBER, FVector(0, 1, 0));
				if (Frame.Look > 0.001f)
				{
					// toward the opponent: from the head as it is now to the place given, in component space
					const FVector Toward = (GetComponentTransform().InverseTransformPosition(Frame.LookAt) - HeadNow.GetLocation()).GetSafeNormal();
					if (!Toward.IsNearlyZero())
					{
						Wanted = FMath::Lerp(Wanted, Toward, Frame.Look).GetSafeNormal();
					}
				}
				if (Frame.AimHold > 0.001f && RightHand.IsValid())
				{
					const FTransform Gun = Frame.GunInHand * Whole.GetComponentSpaceTransform(RightHand);
					const FVector Barrel = Gun.GetRotation().RotateVector(FVector::ZAxisVector).GetSafeNormal();
					// only once the barrel is up: while the raise still points it at the floor, following it nodded the head
					Wanted = FMath::Lerp(Wanted, Barrel, Frame.AimHold * FMath::Clamp(1.0f + 2.0f * static_cast<float>(Barrel.Z), 0.0f, 1.0f)).GetSafeNormal();
				}
				FQuat Turn = FQuat::FindBetweenNormals(Looking, Wanted);
				const float Angle = FMath::Min(Turn.GetAngle(), FMath::DegreesToRadians(Frame.Look > 0.001f ? 60.0f : 50.0f)) * Frame.HeadLevel * FMath::Max(Frame.HeadUp, Frame.Look);
				Turn = FQuat(Turn.GetRotationAxis(), Angle);
				const FQuat NeckPart = FQuat::Slerp(FQuat::Identity, Turn, 0.4f);
				FTransform NeckNow = Whole.GetComponentSpaceTransform(Neck);
				NeckNow.SetRotation((NeckPart * NeckNow.GetRotation()).GetNormalized());
				Whole.SetComponentSpaceTransform(Neck, NeckNow);
				FTransform HeadAfter = Whole.GetComponentSpaceTransform(Head);
				HeadAfter.SetRotation((Turn * HeadNow.GetRotation()).GetNormalized());
				Whole.SetComponentSpaceTransform(Head, HeadAfter);
			}
		}
		FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Whole), Output.Pose);
		ClampWrists(Output.Pose);   // a pinned hand turned to lay a thing down (the judge's gavel) is held to it too
	}
	return true;
}

void UACAnimInstance::PinHand(bool bRight, const FTransform& World, float Weight, bool bTurn)
{
	(bRight ? PinRight : PinLeft) = World;
	(bRight ? PinRightWeight : PinLeftWeight) = FMath::Clamp(Weight, 0.0f, 1.0f);
	(bRight ? bPinRightTurn : bPinLeftTurn) = bTurn;
}
