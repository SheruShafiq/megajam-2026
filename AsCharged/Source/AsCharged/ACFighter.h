#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ACPoses.h"
#include "ACFighter.generated.h"

class UAnimSequence;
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
};

UENUM()
enum class EACHeld : uint8
{
	None,
	Sword,
	SheathedSword,
	Pistol,
	Gavel,
};

/**
 * A body that moves in held poses. There is no animation graph: a fighter shows one key of its
 * pose library at a time and snaps to the next, the way limited animation is drawn.
 * Walking steps through its keys by ground covered, so feet stay close to planted.
 */
UCLASS(Abstract)
class ASCHARGED_API AACFighter : public ACharacter
{
	GENERATED_BODY()

public:
	AACFighter();
	virtual void BeginPlay() override;

	void ShowPose(EACPose Pose);
	/** Step through Count keys from First, one key for every CmPerKey of ground covered. */
	void ShowStride(EACPose First, int32 Count, float CmPerKey, float DeltaSeconds);
	void Hold(EACHeld Right, EACHeld Left);
	/** Change who this is. A body that is not made yet falls back to the accused's. */
	void SetBody(EACBody NewBody);
	EACPose GetShownPose() const { return ShownPose; }

	/** Pose stage (a tool for writing poses): hold one key whatever the game asks for. */
	void LockPose(EACPose Pose);
	void UnlockPose() { bPoseLocked = false; }
	bool IsPoseLocked() const { return bPoseLocked; }

	/** A point along the thing in the right hand (cm from the fist): a blade's middle, a muzzle. */
	FVector RightItemPoint(float Along, float Forward = 0.0f) const;

	/** A flash on the blade just before a blow lands. */
	void SetGlint(bool bOn);

	UPROPERTY(EditAnywhere, Category = "AC|Body") EACBody Body = EACBody::Accused;
	UPROPERTY(EditAnywhere, Category = "AC|Body") TObjectPtr<UAnimSequence> PoseLibrary;
	UPROPERTY(VisibleAnywhere, Category = "AC|Body") TObjectPtr<UStaticMeshComponent> RightItem;
	UPROPERTY(VisibleAnywhere, Category = "AC|Body") TObjectPtr<UStaticMeshComponent> LeftItem;
	UPROPERTY(VisibleAnywhere, Category = "AC|Body") TObjectPtr<UPointLightComponent> Glint;

protected:
	static constexpr float BodyHalfHeight = 90.0f;

	/** A stride cycle moved on to this key (0-based within the cycle). */
	virtual void OnStrideKey(int32 Step, int32 Count) {}


private:
	UStaticMesh* MeshFor(EACHeld Held) const;

	UPROPERTY() TObjectPtr<UStaticMesh> SwordMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SheathedSwordMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> PistolMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> GavelMesh;

	EACPose ShownPose = EACPose::Count;
	float StrideDistance = 0.0f;
	int32 LastStrideStep = -1;
	bool bPoseLocked = false;
};
