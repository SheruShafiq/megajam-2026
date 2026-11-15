#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ACPoses.h"
#include "ACAnim.h"
#include "ACFighter.generated.h"

class UAnimSequence;
class UACAnimInstance;
class UPointLightComponent;
class USkeletalMesh;
class UStaticMesh;
class UStaticMeshComponent;

/** The cast. Each body has its own mesh and its own pose library, baked from the one pose set. */
UENUM()
enum class EACBody : uint8
{
	Accused,
	Wife,
	Brother,
	Faceless,
	Judge,        // the human's cast from Nov 13: bodies with no first-day body of their own play a donor's clips
	ElderMan,     // (ACFighter::SetBody: the faceless for the judge and the old man, the wife for the old woman)
	ElderWoman,
};

UENUM()
enum class EACHeld : uint8
{
	None,
	Sword,
	SheathedSword,
	Pistol,
	Gavel,
	Knife,          // held reversed, the blade out of the bottom of the fist: the accused's guard, in his left hand
	KnifeForward,   // held point first: what the wife attacks with
	Paper,          // a page held by its corner between thumb and fingers: the judge reads the indictment (Nov 13)
};

/**
 * A body. The game asks it for a pose (a key of its pose library) or to walk; UACAnimInstance blends its way
 * there (see ACAnim.h): no pose snaps, and walking is real walking clips under whatever stance the body keeps.
 * One-shot clips (a hit, a shot, a fall) play over everything.
 */
class UMaterialInstanceDynamic;

UCLASS(Abstract)
class ASCHARGED_API AACFighter : public ACharacter
{
	GENERATED_BODY()

public:
	/** A shot: the right arm kicks (ACAnim's recoil). */
	void KickRecoil(float Amount = 1.0f);
	/** The figure look (his note 19): the glow round the eyes follows the head. Called by the body's animation each frame. */
	void UpdateEyes();
	/** P3 of the gun and pose pass: while a pistol is out, measure the hold and log any breach (GUNCHECK lines). */
	void CheckGunHold(float DeltaSeconds);
	/** The eyes' glow as a share of ac.EyeGlow: 0 the eyes are out (a figure killed in the last charge, lane/charge). */
	float EyesLit = 1.0f;
	AACFighter();
	virtual void BeginPlay() override;

	void ShowPose(EACPose Pose);
	/** Walk. First is the stance kept above the hips (Walk0: none, the whole body walks). Count and CmPerKey
	 *  only pace the footfall sounds now (OnStrideKey); the legs are the walking clips. */
	void ShowStride(EACPose First, int32 Count, float CmPerKey, float DeltaSeconds);
	/** One clip over everything: "Hit_Light", "Hit_Heavy", "Pistol_Fire", "Death_A", "Death_B". False if this body has no such clip. */
	bool PlayClip(const TCHAR* Name, float BlendIn = 0.08f, float BlendOut = 0.2f, bool bHold = false, bool bUpperOnly = false, float StartTime = 0.0f);
	/** A blow: the clip is paced so that its LandTime comes SecondsToLand from now, then runs on at its own speed. */
	bool PlayBlow(const TCHAR* Name, float LandTime, float SecondsToLand);
	/** The same pacing for any clip (a reload, a lean out of a bullet's way), over the whole body or the upper half. */
	bool PlayPaced(const TCHAR* Name, float LandTime, float SecondsToLand, bool bUpperOnly, float BlendIn = 0.12f, float BlendOut = 0.25f);
	bool HasClip(const TCHAR* Name) const { return Clips.Contains(Name); }
	/** A clip of this body's own folder by name, loaded on first use (candidates the human picks from, Nov 13). */
	bool EnsureClip(const FString& Name);
	bool LoopClip(const FString& Name, float BlendSeconds = 0.4f);
	/** Turn the head toward a place (its opponent's head) while fighting, or let go. */
	void LookToward(bool bOn, const FVector& World);
	FString ClipFolder;
	TArray<FString> ClipFolders;
	void StopClip(float BlendOut = 0.2f);
	void Hold(EACHeld Right, EACHeld Left);
	/** Change who this is. A body that is not made yet falls back to the accused's. */
	void SetBody(EACBody NewBody);
	EACPose GetShownPose() const { return ShownPose; }
	EACHeld GetHeldRight() const { return HeldRight; }
	EACHeld GetHeldLeft() const { return HeldLeft; }
	/** The thing in the right hand, as it is drawn (for a camera that wants to look at it). */
	UStaticMeshComponent* RightThing() const { return RightItem; }

	/** Pose stage (a tool for writing poses): hold one key whatever the game asks for. */
	void LockPose(EACPose Pose, bool bMoveToIt = false);
	void UnlockPose() { bPoseLocked = false; }
	bool IsPoseLocked() const { return bPoseLocked; }

	/** A point along the thing in the right hand (cm from the fist): a blade's middle, a muzzle. */
	FVector RightItemPoint(float Along, float Forward = 0.0f) const;
	/** His play, Nov 15 evening: "Axon isn't limping anymore when we are on the roof". On: his forward walk is the shot
	 *  leg's limp (the bedroom's Crawl clip) at its own pace; off: his own walk again. A body without the clip is unchanged. */
	void Limp(bool bOn);
	FVector LeftItemPoint(float Along, float Forward = 0.0f) const;   // the knife, in the accused's left hand

	/** Rest the far end of the thing in the right hand (a gavel's head) on a point in the world, its handle lying
	 *  back along TowardHand, tipped up by Tilt (0 level, 1 nearly upright). Weight 0 lets the arm go. */
	void RestRightThing(const FVector& HeadAt, const FVector& TowardHand, float Tilt, float Weight);
	/** The left hand on a point (a bench top). */
	void RestLeftHand(const FVector& At, float Weight);
	/** The left hand that puts the thing it holds (a page) where Wanted says, solved from the grip: the page is placed
	 *  and the hand follows, turned to fit. */
	void RestLeftThing(const FTransform& Wanted, float Weight);
	/** How far the far end of the right thing stands off its own axis (a gavel head's radius), in cm. */
	float RightThingRadius() const;
	/** Where the held thing's far end (a gavel's head) is now, in the world; zero with nothing held. */
	FVector RightThingHead() const;
	/** The lower foot kept on the floor (his note 23): the body settles by up to 10 cm. */
	void PlantFeet(float DeltaSeconds);
	float PlantSunk = 0.0f;
	FTransform PistolGripRel = FTransform::Identity;   // the pistol as the hand's bones set it, before the aim's turn

	/** A flash on the blade just before a blow lands. */
	void SetGlint(bool bOn);
	/** L4 (Nov 15): a thin trail of cold light from the knife's tip while a blow is committed (ac.BladeTrail 0: none). */
	void SetBladeTrail(bool bOn);
	/** The tell's flare dying to a glow (called each frame by a fighter that tells). */
	void TickGlint();
	double GlintAt = -100.0;
	/** A breath, a grunt, a cry in this fighter's own voice (gr_<who>_<what>_<n>, made by gen_voices.py). Chance 0..1. */
	void Grunt(const TCHAR* What, float Volume = 0.8f, float Chance = 1.0f);
	double LastGrunt = -100.0;
	/** A footstep each time a foot comes down (call every tick; Allowed false resets). */
	void Footfalls(bool bAllowed, float Volume, float Pitch);
	bool bBallUp[2] = { false, false };
	double LastStep[2] = { -100.0, -100.0 };

	UPROPERTY(EditAnywhere, Category = "AC|Body") EACBody Body = EACBody::Accused;
	UPROPERTY(EditAnywhere, Category = "AC|Body") TObjectPtr<UAnimSequence> PoseLibrary;
	UPROPERTY(VisibleAnywhere, Category = "AC|Body") TObjectPtr<UStaticMeshComponent> RightItem;
	UPROPERTY(VisibleAnywhere, Category = "AC|Body") TObjectPtr<UStaticMeshComponent> LeftItem;
	UPROPERTY(VisibleAnywhere, Category = "AC|Body") TObjectPtr<UPointLightComponent> Glint;
	UPROPERTY() TObjectPtr<class UNiagaraComponent> BladeTrail;   // L4: made at the first blow, on the knife's tip

protected:
	static constexpr float BodyHalfHeight = 90.0f;
	UStaticMesh* MeshFor(EACHeld Held) const;

	/** A stride cycle moved on to this key (0-based within the cycle). */
	virtual void OnStrideKey(int32 Step, int32 Count) {}


private:
	/** The finger curls this body needs for what its hands hold now. */
	void RefreshGrip();
	EACHeld HeldRight = EACHeld::None;
	EACHeld HeldLeft = EACHeld::None;

	UPROPERTY() TObjectPtr<UStaticMesh> SwordMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SheathedSwordMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> PistolMesh;
	float GunCheckClock = 0.0f;
	float GunCheckYaw = 0.0f;
	UPROPERTY() TObjectPtr<UStaticMesh> GavelMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> KnifeMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> KnifeForwardMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> PaperMesh;
	/** Where a held thing sits in the left hand: the closed fist (this body's), and a page held by its corner. */
	FTransform LeftFistGrip = FTransform::Identity;
	FTransform LeftPaperGrip = FTransform::Identity;
	/** Where the right hand's thing sits, as SetBody set it (a candidate knife grip moves it; Nov 13). */
	FTransform RightItemGrip = FTransform::Identity;
	/** How this body walks with empty hands, and (Vee, Nov 13) with a knife in her right: a crouched stalk, side-steps and
	 *  a guard, generated with Kimodo. Hold() picks one. */
	UPROPERTY() FACGait PlainGait;
	UPROPERTY() FACGait KnifeGait;
	UPROPERTY() FACGait UnlimpedGait;
	bool bLimping = false;
	void ApplyGait();

	/** The figure look (his note 19, Nov 13 night): every slot matte (M_FigureMatte with the slot's own textures), the
	 *  ink outline as the overlay (M_FigureOutline), the eyes' faint glow placed from the head. */
	void ApplyFigureLook();
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> FigureSlots;
	FVector EyeInHeadL = FVector::ZeroVector, EyeInHeadR = FVector::ZeroVector;
	bool bEyesPlaced = false;
	float FeetSunk = 0.0f;   // how far the body is set into the floor (Vee floated a centimetre, his note 14, Nov 14)
	FVector SeatLift = FVector::ZeroVector;   // the judge from video sits on a lower seat than his chair (ac.JudgeVidLift), mesh space
	float EyesSettle = 0.0f;
	UACAnimInstance* Anim() const;
	/** bLiving: where this body has the stance as a clip (a fighting stance, a held guard), show the clip. A pose
	 *  the film has locked is always the key itself. */
	void PutPose(EACPose Pose, float BlendSeconds, bool bLiving = true);

	/** This body's one-shot clips, by name (kept here so they stay loaded). */
	UPROPERTY() TMap<FName, TObjectPtr<UAnimSequence>> Clips;

	EACPose ShownPose = EACPose::Count;
	float StrideDistance = 0.0f;
	int32 LastStrideStep = -1;
	bool bPoseLocked = false;
};
