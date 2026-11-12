#include "ACFighter.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AACFighter::AACFighter()
{
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> DefaultBody(TEXT("/Game/Characters/Accused/accused_ue/SkeletalMeshes/SK_Accused.SK_Accused"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Library(TEXT("/Game/Characters/Accused/Anims/A_Accused_Poses.A_Accused_Poses"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sword(TEXT("/Game/Props/Sword/StaticMeshes/SM_Sword.SM_Sword"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sheathed(TEXT("/Game/Props/SheathedSword/StaticMeshes/SM_SheathedSword.SM_SheathedSword"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Pistol(TEXT("/Game/Props/Pistol/StaticMeshes/SM_Pistol.SM_Pistol"));
	SwordMesh = Sword.Object;
	SheathedSwordMesh = Sheathed.Object;
	PistolMesh = Pistol.Object;
	GavelMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/Gavel/StaticMeshes/SM_Gavel.SM_Gavel"), nullptr, LOAD_NoWarn);
	PoseLibrary = Library.Object;

	GetCapsuleComponent()->InitCapsuleSize(34.0f, BodyHalfHeight);

	USkeletalMeshComponent* BodyMesh = GetMesh();
	BodyMesh->SetSkeletalMeshAsset(DefaultBody.Object);
	BodyMesh->SetRelativeLocation(FVector(0, 0, -BodyHalfHeight));
	BodyMesh->SetRelativeRotation(FRotator(0, -90, 0));   // the body is modelled facing +Y
	BodyMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	// Figures also take light from channel 1: each set hangs lights there that touch only them, so a head
	// and a pair of shoulders get an edge in a room that stays dark.
	BodyMesh->LightingChannels.bChannel1 = true;

	auto MakeItem = [this, BodyMesh](const TCHAR* Name, const TCHAR* Bone, const FTransform& Grip)
	{
		UStaticMeshComponent* Item = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Item->SetupAttachment(BodyMesh, Bone);
		Item->SetRelativeTransform(Grip);
		Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Item->SetGenerateOverlapEvents(false);
		Item->LightingChannels.bChannel1 = true;
		return Item;
	};
	RightItem = MakeItem(TEXT("RightItem"), TEXT("hand_r"), ACGripRight);
	LeftItem = MakeItem(TEXT("LeftItem"), TEXT("hand_l"), ACGripLeft);

	Glint = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glint"));
	Glint->SetupAttachment(RightItem);
	Glint->SetRelativeLocation(FVector(55, 0, 0));
	Glint->SetIntensityUnits(ELightUnits::Candelas);
	Glint->SetIntensity(0.0f);
	Glint->SetAttenuationRadius(260.0f);
	Glint->SetLightColor(FLinearColor(1.0f, 0.86f, 0.62f));
	Glint->SetCastShadows(false);
}

void AACFighter::SetBody(EACBody NewBody)
{
	static const TCHAR* Meshes[] = {
		TEXT("/Game/Characters/Accused/accused_ue/SkeletalMeshes/SK_Accused.SK_Accused"),
		TEXT("/Game/Characters/Wife/wife_ue/SkeletalMeshes/SK_Wife.SK_Wife"),
		TEXT("/Game/Characters/Brother/brother_ue/SkeletalMeshes/SK_Brother.SK_Brother"),
		TEXT("/Game/Characters/Faceless/faceless_ue/SkeletalMeshes/SK_Faceless.SK_Faceless"),
	};
	static const TCHAR* Libraries[] = {
		TEXT("/Game/Characters/Accused/Anims/A_Accused_Poses.A_Accused_Poses"),
		TEXT("/Game/Characters/Wife/Anims/A_Wife_Poses.A_Wife_Poses"),
		TEXT("/Game/Characters/Brother/Anims/A_Brother_Poses.A_Brother_Poses"),
		TEXT("/Game/Characters/Faceless/Anims/A_Faceless_Poses.A_Faceless_Poses"),
	};
	int32 Index = static_cast<int32>(NewBody);
	USkeletalMesh* NewMesh = LoadObject<USkeletalMesh>(nullptr, Meshes[Index], nullptr, LOAD_NoWarn);
	UAnimSequence* Library = LoadObject<UAnimSequence>(nullptr, Libraries[Index], nullptr, LOAD_NoWarn);
	if (!NewMesh || !Library)
	{
		Index = 0;   // not cast yet: the accused stands in
		NewMesh = LoadObject<USkeletalMesh>(nullptr, Meshes[0]);
		Library = LoadObject<UAnimSequence>(nullptr, Libraries[0]);
	}
	if (!NewMesh || !Library)
	{
		return;
	}
	Body = NewBody;
	PoseLibrary = Library;
	USkeletalMeshComponent* BodyMesh = GetMesh();
	BodyMesh->SetSkeletalMeshAsset(NewMesh);
	BodyMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	BodyMesh->SetAnimation(PoseLibrary);
	BodyMesh->SetPlayRate(0.0f);
	BodyMesh->Stop();
	const EACPose Shown = ShownPose;
	ShownPose = EACPose::Count;
	if (Shown != EACPose::Count)
	{
		BodyMesh->SetPosition(static_cast<float>(Shown) / ACPoseFps, false);
		ShownPose = Shown;
	}
}

void AACFighter::BeginPlay()
{
	Super::BeginPlay();
	ShownPose = EACPose::Count;
	SetBody(Body);
}

void AACFighter::ShowPose(EACPose Pose)
{
	if (bPoseLocked || Pose == ShownPose || Pose == EACPose::Count)
	{
		return;
	}
	ShownPose = Pose;
	GetMesh()->SetPosition(static_cast<float>(Pose) / ACPoseFps, false);
}

void AACFighter::LockPose(EACPose Pose)
{
	// Set every frame while staged, so a pose that was just baked again shows at once.
	bPoseLocked = true;
	ShownPose = Pose;
	GetMesh()->SetPosition(static_cast<float>(Pose) / ACPoseFps, false);
}

void AACFighter::ShowStride(EACPose First, int32 Count, float CmPerKey, float DeltaSeconds)
{
	if (bPoseLocked)
	{
		return;
	}
	StrideDistance += GetVelocity().Size2D() * DeltaSeconds;
	const int32 Step = FMath::FloorToInt(StrideDistance / FMath::Max(CmPerKey, 1.0f)) % FMath::Max(Count, 1);
	if (Step != LastStrideStep)
	{
		LastStrideStep = Step;
		OnStrideKey(Step, Count);
	}
	ShowPose(static_cast<EACPose>(static_cast<int32>(First) + Step));
}

UStaticMesh* AACFighter::MeshFor(EACHeld Held) const
{
	switch (Held)
	{
	case EACHeld::Sword: return SwordMesh;
	case EACHeld::SheathedSword: return SheathedSwordMesh;
	case EACHeld::Pistol: return PistolMesh;
	case EACHeld::Gavel: return GavelMesh;
	default: return nullptr;
	}
}

void AACFighter::Hold(EACHeld Right, EACHeld Left)
{
	RightItem->SetStaticMesh(MeshFor(Right));
	LeftItem->SetStaticMesh(MeshFor(Left));
}

FVector AACFighter::RightItemPoint(float Along, float Forward) const
{
	return RightItem->GetComponentTransform().TransformPosition(FVector(Along, 0, Forward));
}

void AACFighter::SetGlint(bool bOn)
{
	Glint->SetIntensity(bOn ? 38.0f : 0.0f);
}
