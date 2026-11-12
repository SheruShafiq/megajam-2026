#include "ACFighter.h"

#include "ACAnim.h"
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
	BodyMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	BodyMesh->SetAnimInstanceClass(UACAnimInstance::StaticClass());   // the blend is native code: see ACAnim.h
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
	BodyMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	BodyMesh->SetAnimInstanceClass(UACAnimInstance::StaticClass());

	// Each body has its own copies of the clips (its own skeleton, its own proportions): /Game/Anim/<Body>/A_<Clip>.
	// A body without them still stands and blends between its poses; it only cannot walk properly.
	static const TCHAR* Folders[] = { TEXT("Accused"), TEXT("Wife"), TEXT("Brother"), TEXT("Faceless") };
	auto Clip = [Index](const TCHAR* Name) -> UAnimSequence*
	{
		const FString Path = FString::Printf(TEXT("/Game/Anim/%s/A_%s.A_%s"), Folders[Index], Name, Name);
		return LoadObject<UAnimSequence>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	};
	FACGait Gait;
	Gait.Idle = Clip(TEXT("Idle"));
	Gait.Stroll = Clip(TEXT("Stroll_F"));
	static const TCHAR* Ways[] = { TEXT("F"), TEXT("B"), TEXT("L"), TEXT("R") };
	for (int32 Way = 0; Way < 4; ++Way)
	{
		Gait.Walk[Way] = Clip(*FString::Printf(TEXT("Walk_%s"), Ways[Way]));
		Gait.Jog[Way] = Clip(*FString::Printf(TEXT("Jog_%s"), Ways[Way]));
	}
	Clips.Reset();
	for (const TCHAR* Name : { TEXT("Hit_Light"), TEXT("Hit_Heavy"), TEXT("Pistol_Fire"), TEXT("Pistol_Aim"), TEXT("Death_A"), TEXT("Death_B"),
		TEXT("Atk_Cut"), TEXT("Atk_Sweep"), TEXT("Atk_Thrust"), TEXT("Atk_Heavy"), TEXT("Atk_Parried"), TEXT("Atk_Riposte"),
		TEXT("Plead"), TEXT("Stagger"), TEXT("Fall_Knees"), TEXT("Fall_Back"),
		// The move-set (Nov 12): a living stance, held guards, a guard struck, steps aside and back, blows taken.
		TEXT("Stance"), TEXT("Guard"), TEXT("Guard_Two"), TEXT("Guard_Hit"), TEXT("Dodge_L"), TEXT("Dodge_R"), TEXT("Dodge_B"), TEXT("Dodge_F"),
		TEXT("Hit_Front"), TEXT("Hit_Hard") })
	{
		if (UAnimSequence* Found = Clip(Name))
		{
			Clips.Add(Name, Found);
		}
	}
	if (UACAnimInstance* Motion = Anim())
	{
		Motion->SetGait(Gait);
	}
	const EACPose Shown = ShownPose;
	ShownPose = EACPose::Count;
	if (Shown != EACPose::Count)
	{
		PutPose(Shown, 0.0f);
	}
}

UACAnimInstance* AACFighter::Anim() const
{
	return Cast<UACAnimInstance>(GetMesh()->GetAnimInstance());
}

void AACFighter::PutPose(EACPose Pose, float BlendSeconds, bool bLiving)
{
	ShownPose = Pose;
	if (UACAnimInstance* Motion = Anim())
	{
		// A stance this body has as a clip is shown as the clip, looping: a keyed stance is dead between keys.
		const TCHAR* Living = nullptr;
		const bool bSwordInHand = RightItem && SwordMesh && RightItem->GetStaticMesh() == SwordMesh;
		if (bLiving)
		{
			switch (Pose)
			{
			case EACPose::Ready: case EACPose::E_Guard:
				Living = bSwordInHand ? TEXT("Stance") : nullptr;
				break;
			case EACPose::Parry: case EACPose::ParryLow: case EACPose::ParrySide: case EACPose::ParryHigh:
				Living = bSwordInHand ? TEXT("Guard") : TEXT("Guard_Two");   // the drawn blade, or the sheath in both hands
				break;
			default:
				break;
			}
		}
		const TObjectPtr<UAnimSequence>* Clip = Living ? Clips.Find(Living) : nullptr;
		if (Clip && *Clip)
		{
			Motion->SetPoseClip(*Clip, BlendSeconds);
		}
		else
		{
			Motion->SetPose(PoseLibrary, static_cast<float>(Pose) / ACPoseFps, BlendSeconds, Pose == EACPose::Idle);
		}
	}
}

bool AACFighter::PlayBlow(const TCHAR* Name, float LandTime, float SecondsToLand)
{
	UACAnimInstance* Motion = Anim();
	const TObjectPtr<UAnimSequence>* Found = Clips.Find(Name);
	if (!Motion || !Found || !*Found)
	{
		return false;
	}
	Motion->PlayAction(*Found, 0.14f, 0.3f, false, false, 0.0f, LandTime, SecondsToLand);
	return true;
}

bool AACFighter::PlayClip(const TCHAR* Name, float BlendIn, float BlendOut, bool bHold, bool bUpperOnly, float StartTime)
{
	UACAnimInstance* Motion = Anim();
	const TObjectPtr<UAnimSequence>* Found = Clips.Find(Name);
	if (!Motion || !Found || !*Found)
	{
		return false;
	}
	Motion->PlayAction(*Found, BlendIn, BlendOut, bHold, bUpperOnly, StartTime);
	return true;
}

void AACFighter::StopClip(float BlendOut)
{
	if (UACAnimInstance* Motion = Anim())
	{
		Motion->StopAction(BlendOut);
	}
}

/** How long a body takes to reach a key. A blow or a guard must be there almost at once (the game's timing
 *  is counted in hundredths); a wind-up is a movement the eye should see being made. */
static float ACBlendFor(EACPose Pose)
{
	switch (Pose)
	{
	case EACPose::Parry: case EACPose::ParryLow: case EACPose::ParrySide: case EACPose::ParryHigh:
	case EACPose::Deflect: case EACPose::DeflectLow: case EACPose::DeflectSide: case EACPose::DeflectHigh:
		return 0.06f;
	case EACPose::E_Strike: case EACPose::E_HeavyStrike: case EACPose::E_SweepStrike: case EACPose::E_ThrustStrike:
	case EACPose::E_Clash: case EACPose::E_SweepClash: case EACPose::E_ThrustClash: case EACPose::E_HeavyClash:
	case EACPose::Riposte: case EACPose::Fire:
		return 0.07f;
	case EACPose::E_Tell: case EACPose::E_SweepTell: case EACPose::E_ThrustTell: case EACPose::E_HeavyTell:
		return 0.12f;
	case EACPose::E_Windup: case EACPose::E_SweepWindup: case EACPose::E_ThrustWindup:
		return 0.26f;
	case EACPose::E_HeavyWindup: case EACPose::Draw: case EACPose::Plead: case EACPose::Down: case EACPose::E_Broken:
		return 0.34f;
	default:
		return 0.18f;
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
	if (bPoseLocked || Pose == EACPose::Count)
	{
		return;
	}
	if (UACAnimInstance* Motion = Anim())
	{
		Motion->SetStride(false, false);   // a pose asked for by name is stood in, not walked in
	}
	if (Pose != ShownPose)
	{
		PutPose(Pose, ACBlendFor(Pose));
	}
}

void AACFighter::LockPose(EACPose Pose, bool bMoveToIt)
{
	// Set every frame while staged, so a pose that was just baked again shows at once.
	bPoseLocked = true;
	if (UACAnimInstance* Motion = Anim())
	{
		Motion->SetStride(false, false);
	}
	// At a cut the body is simply found in its pose. Inside a held shot it moves there.
	if (Pose != ShownPose)
	{
		PutPose(Pose, bMoveToIt ? ACBlendFor(Pose) * 1.5f : 0.0f, false);
	}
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
	// The stance above the hips is the first key (a guard, a raised pistol); a plain walk has none.
	const bool bStance = First != EACPose::Walk0;
	UACAnimInstance* Motion = Anim();
	if (Motion && Motion->CanWalk())
	{
		Motion->SetStride(true, bStance);
		Motion->SetCarry(LeftItem && LeftItem->GetStaticMesh() != nullptr);
		const EACPose Layer = bStance ? First : EACPose::Idle;
		if (Layer != ShownPose)
		{
			PutPose(Layer, 0.18f);
		}
	}
	else
	{
		// No walking clips for this body: step through the old keys, blended.
		const EACPose Key = static_cast<EACPose>(static_cast<int32>(First) + Step);
		if (Key != ShownPose)
		{
			PutPose(Key, 0.12f);
		}
	}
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
	// What is in the hands decides which stance clip a pose means: show the current pose again.
	if (!bPoseLocked && ShownPose != EACPose::Count)
	{
		PutPose(ShownPose, 0.2f);
	}
}

FVector AACFighter::RightItemPoint(float Along, float Forward) const
{
	return RightItem->GetComponentTransform().TransformPosition(FVector(Along, 0, Forward));
}

void AACFighter::SetGlint(bool bOn)
{
	Glint->SetIntensity(bOn ? 38.0f : 0.0f);
}
