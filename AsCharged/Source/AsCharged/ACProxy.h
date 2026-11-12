#pragma once

#include "CoreMinimal.h"
#include "ACProxy.generated.h"

class UStaticMeshComponent;
class USceneComponent;

UENUM()
enum class EACProxyPose : uint8
{
	Rest,
	Guard,
	Raised,
	Struck,
	Parry,
	Reel,
};

/**
 * Grey-box stand-in body: a column, a head, a nose that shows facing and one blade on a pivot.
 * It snaps between a handful of poses, which is also how the final animation moves (stepped keys).
 * Hidden once a real skeletal body is assigned.
 */
USTRUCT()
struct FACProxyBody
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Torso;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Nose;
	UPROPERTY() TObjectPtr<USceneComponent> ArmPivot;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Blade;

	/** Call from the owning actor's constructor. HalfHeight is the capsule half height. */
	void Build(AActor* Owner, USceneComponent* Parent, float HalfHeight);
	void SetColors(const FLinearColor& Body, const FLinearColor& BladeColor);
	void SetBladeColor(const FLinearColor& BladeColor);
	void SetPose(EACProxyPose Pose);
	void SetVisible(bool bVisible);
	FVector BladeTip() const;
};
