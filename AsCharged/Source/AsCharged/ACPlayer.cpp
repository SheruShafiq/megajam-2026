#include "ACPlayer.h"

#include "ACCombatSubsystem.h"
#include "ACEnemy.h"
#include "ACGameMode.h"
#include "ACSoundBank.h"
#include "ACTuning.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

namespace
{
	// The whole fight is seen from here now (no cut to a side view), so the camera stands further back, higher
	// and more to the side than a walking camera would: her whole body shows past his shoulder.
	const float BoomLength = 335.0f;
	const float BoomLengthAim = 120.0f;
	const float ShoulderOffset = 105.0f;
	const float ShoulderLift = 34.0f;
	const float ShoulderOffsetAim = 52.0f;
	const float Lens = 72.0f;
	const float LensAim = 52.0f;
	const float DeflectHold = 0.20f;
	const float RiposteHold = 0.52f;   // the guard, then the answering cut, held
	const float RiposteAfter = 0.13f;
	const float StaggerTime = 0.50f;
	const float MercyTime = 0.80f;
}

AACPlayer::AACPlayer()
{
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0, 330, 0);
	Move->MaxWalkSpeed = WalkSpeed;
	Move->MaxAcceleration = 820.0f;             // slow to start
	Move->BrakingDecelerationWalking = 1250.0f; // and a step to stop
	Move->GroundFriction = 6.0f;
	Move->JumpZVelocity = 0.0f;
	Move->AirControl = 0.0f;

	Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Boom"));
	Boom->SetupAttachment(RootComponent);
	Boom->SetRelativeLocation(FVector(0, 0, 72));
	Boom->TargetArmLength = BoomLength;
	Boom->SocketOffset = FVector(0, ShoulderOffset, ShoulderLift);
	Boom->bUsePawnControlRotation = true;
	Boom->bEnableCameraLag = true;
	Boom->CameraLagSpeed = 9.0f;
	Boom->ProbeSize = 10.0f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;
	Camera->SetFieldOfView(Lens);

	MuzzleLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleLight"));
	MuzzleLight->SetupAttachment(RightItem);
	MuzzleLight->SetRelativeLocation(FVector(4.9f, 0.0f, 22.0f));   // just ahead of the pistol's muzzle
	MuzzleLight->SetIntensity(0.0f);
	MuzzleLight->SetAttenuationRadius(900.0f);
	MuzzleLight->SetLightColor(FLinearColor(1.0f, 0.72f, 0.4f));
	MuzzleLight->SetCastShadows(false);
}

void AACPlayer::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	Hold(EACHeld::Pistol, EACHeld::SheathedSword);
}

double AACPlayer::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void AACPlayer::SetMode(EACPlayerMode NewMode)
{
	if (NewMode == EACPlayerMode::Stagger && Mode != EACPlayerMode::Stagger)
	{
		PlayClip(TEXT("Hit_Heavy"), 0.05f, 0.25f);   // a blow that got through: the body takes it, it does not jump to a pose
	}
	if (NewMode == EACPlayerMode::Free && Mode == EACPlayerMode::Deflect)
	{
		StopClip(0.25f);   // the riposte is over: back to his own stance
	}
	Mode = NewMode;
	ModeStamp = Now();
}

void AACPlayer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double T = Now();
	const float SinceMode = static_cast<float>(T - ModeStamp);
	switch (Mode)
	{
	case EACPlayerMode::Parry:
		if (T - ParryPressStamp > ParryWindow())
		{
			SetMode(EACPlayerMode::ParryRecover);
		}
		break;
	case EACPlayerMode::ParryRecover:
		if (SinceMode > CVarACParryLockout.GetValueOnGameThread())
		{
			SetMode(EACPlayerMode::Free);
		}
		break;
	case EACPlayerMode::Deflect:
		if (SinceMode > (T - RiposteStamp < 0.6 ? RiposteHold : DeflectHold))
		{
			SetMode(EACPlayerMode::Free);
		}
		break;
	case EACPlayerMode::Stagger:
		if (SinceMode > StaggerTime)
		{
			SetMode(EACPlayerMode::Free);
		}
		break;
	default:
		break;
	}

	const UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	const bool bInCut = Combat && Combat->IsInCut();
	const bool bCanMove = (Mode == EACPlayerMode::Free || Mode == EACPlayerMode::Parry || Mode == EACPlayerMode::ParryRecover) && !bInCut && !IsPoseLocked();

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = bAiming ? AimSpeed : (bSprinting ? SprintSpeed : WalkSpeed);
	Move->bOrientRotationToMovement = !bAiming;
	Move->bUseControllerDesiredRotation = bAiming;

	if (bCanMove && Controller && !MoveInput.IsNearlyZero())
	{
		const FRotator Yaw(0, Controller->GetControlRotation().Yaw, 0);
		AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), MoveInput.Y);
		AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), MoveInput.X);
	}
	MoveInput = FVector2D::ZeroVector;

	// The camera comes in over the shoulder when the gun is up.
	AimBlend = FMath::FInterpTo(AimBlend, bAiming ? 1.0f : 0.0f, DeltaSeconds, 9.0f);
	Boom->TargetArmLength = FMath::Lerp(BoomLength, BoomLengthAim, AimBlend);
	Boom->SocketOffset.Y = FMath::Lerp(ShoulderOffset, ShoulderOffsetAim, AimBlend);
	Camera->SetFieldOfView(FMath::Lerp(Lens, LensAim, AimBlend));

	if (RecoilPitch > 0.0f && Controller)
	{
		const float Step = FMath::Min(RecoilPitch, 14.0f * DeltaSeconds);
		RecoilPitch -= Step;
		FRotator Rotation = Controller->GetControlRotation();
		Rotation.Pitch -= Step;
		Controller->SetControlRotation(Rotation);
	}
	MuzzleLight->SetIntensity(FMath::FInterpTo(MuzzleLight->Intensity, 0.0f, DeltaSeconds, 40.0f));

	// One held pose at a time. Walking steps through its keys by ground covered.
	const float Speed = GetVelocity().Size2D();
	switch (Mode)
	{
	case EACPlayerMode::Dead: ShowPose(EACPose::Down); break;
	case EACPlayerMode::Stagger: ShowPose(EACPose::Reel); break;
	case EACPlayerMode::Deflect:
		ShowPose(T - RiposteStamp < 0.6 && SinceMode > RiposteAfter ? EACPose::Riposte : ACLookFor(ParryKind).Deflect);
		break;
	case EACPlayerMode::Parry:
	case EACPlayerMode::ParryRecover: ShowPose(ACLookFor(ParryKind).Parry); break;
	default:
		if (bAiming)
		{
			if (Speed > 15.0f) { ShowStride(EACPose::Aim, 4, 12.0f, DeltaSeconds); }
			else { ShowPose(EACPose::Aim); }
		}
		else if (Speed > 20.0f)
		{
			ShowStride(EACPose::Walk0, 8, bSprinting ? 27.0f : 18.0f, DeltaSeconds);
		}
		else
		{
			// Someone is coming at him: he stands ready. (This used to follow the camera's cut; it follows the fight now.)
			ShowPose(bInCut || (Combat && Combat->GetAttacker()) ? EACPose::Ready : EACPose::Idle);
		}
		break;
	}
}

void AACPlayer::OnStrideKey(int32 Step, int32 Count)
{
	// A foot lands on the contact keys: two per walk cycle, the planted steps of the aim shuffle.
	const bool bFootfall = Count == 8 ? Step % 4 == 0 : Step % 2 == 0;
	if (bFootfall)
	{
		UACSoundBank::Play(this, TEXT("step"), bSprinting ? 0.5f : 0.34f, 1.0f, 0.07f);
	}
}

void AACPlayer::DrawSword()
{
	bSwordOut = true;
	Hold(EACHeld::Sword, EACHeld::SheathedSword);
}

void AACPlayer::SheatheSword()
{
	bSwordOut = false;
	Hold(EACHeld::Pistol, EACHeld::SheathedSword);
}

void AACPlayer::SetAgency(EACAgency NewAgency)
{
	Agency = NewAgency;
	if (Agency != EACAgency::Fight)
	{
		bAiming = false;
	}
	if (Agency == EACAgency::None)
	{
		bSprinting = false;
		MoveInput = FVector2D::ZeroVector;
		GetCharacterMovement()->StopMovementImmediately();
	}
}

float AACPlayer::ParryWindow() const
{
	return CVarACParryWindow.GetValueOnGameThread() + AACGameMode::WindowBonusFor(this) + 0.035f * IncomingEase;
}

bool AACPlayer::IsParryLive() const
{
	return Mode == EACPlayerMode::Parry && Now() - ParryPressStamp <= ParryWindow() + 0.02;
}

void AACPlayer::InputMove(const FVector2D& Value)
{
	if (Agency != EACAgency::None)
	{
		MoveInput = Value;
	}
}

void AACPlayer::InputLook(const FVector2D& Degrees)
{
	if (Agency == EACAgency::None)
	{
		return;
	}
	AddControllerYawInput(Degrees.X);
	AddControllerPitchInput(Degrees.Y);
}

void AACPlayer::InputAim(bool bDown)
{
	bAiming = bDown && Mode != EACPlayerMode::Dead && Agency == EACAgency::Fight && !bSwordOut;
}

void AACPlayer::InputSprint(bool bDown)
{
	bSprinting = bDown;
}

void AACPlayer::InputParry()
{
	if (Agency != EACAgency::Fight)
	{
		return;
	}
	if (Mode == EACPlayerMode::Dead || Mode == EACPlayerMode::Stagger)
	{
		// A press just after being hit: tell the player how late it was.
		if (Now() - LastHitStamp < 0.35)
		{
			LastParryLead = -static_cast<float>(Now() - LastHitStamp);
			LastParryStamp = FPlatformTime::Seconds();
			bLastParryGood = false;
		}
		return;
	}
	if (Mode == EACPlayerMode::Parry || Mode == EACPlayerMode::ParryRecover)
	{
		return;   // mashing buys nothing
	}
	ParryPressStamp = Now();
	// The guard he raises is the one that answers what is coming at him.
	ParryKind = EACAttackKind::Cut;
	if (const UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		if (const AACEnemy* Attacker = Cast<AACEnemy>(Combat->GetAttacker()))
		{
			ParryKind = Attacker->GetAttackKind();
		}
	}
	SetMode(EACPlayerMode::Parry);
}

void AACPlayer::InputFire()
{
	if (Agency != EACAgency::Fight)
	{
		return;
	}
	if (Mode == EACPlayerMode::Dead || Mode == EACPlayerMode::Stagger)
	{
		return;
	}
	const UACCombatSubsystem* Cut = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	if (!bAiming || bSwordOut || (Cut && Cut->IsInCut()))
	{
		InputParry();   // the same hand: with the gun down (or put away), or inside an exchange, the button is the parry
		return;
	}
	if (!bGunAllowed)
	{
		RefuseStamp = FPlatformTime::Seconds();
		return;
	}
	const double T = Now();
	if (T - LastFireStamp < FireInterval || !Controller)
	{
		return;
	}
	LastFireStamp = T;
	ShotStamp = FPlatformTime::Seconds();
	UACSoundBank::Play(this, TEXT("pistol"), 0.9f, 1.0f, 0.03f);

	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector End = ViewLocation + ViewRotation.Vector() * 12000.0f;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(ACShot), false, this);
	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, End, ECC_Visibility, Query);
	const FVector Target = bHit ? Hit.ImpactPoint : End;
	const FVector Muzzle = RightItemPoint(4.9f, 17.0f);
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->Tracer(Muzzle, Target);
	}
	if (bHit)
	{
		if (AACEnemy* Enemy = Cast<AACEnemy>(Hit.GetActor()))
		{
			Enemy->TakeShot(GunDamage, Target, (Target - Muzzle).GetSafeNormal());
		}
	}

	const float Kick = 2.4f;
	FRotator Rotation = Controller->GetControlRotation();
	Rotation.Pitch += Kick;
	Controller->SetControlRotation(Rotation);
	RecoilPitch += Kick;
	MuzzleLight->SetIntensity(90000.0f);
}

EACAttackResult AACPlayer::ReceiveAttack(AACEnemy* From, const FACAttack& Attack, bool bLastOfString)
{
	if (Mode == EACPlayerMode::Dead)
	{
		return EACAttackResult::Missed;
	}
	const double T = Now();
	const float AutoLead = CVarACAutoParry.GetValueOnGameThread();
	if (AutoLead >= 0.0f && Mode != EACPlayerMode::Stagger)
	{
		ParryPressStamp = T - AutoLead;   // the test hand: presses that long before every blow
		Mode = EACPlayerMode::Parry;
	}
	const float Lead = static_cast<float>(T - ParryPressStamp);
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();

	if (Mode == EACPlayerMode::Parry && Lead <= ParryWindow() + 0.02f)
	{
		LastParryLead = Lead;
		LastParryStamp = FPlatformTime::Seconds();
		bLastParryGood = true;
		++ParriedTotal;
		bLastParryPerfect = Lead <= 0.075f && CVarACAutoParry.GetValueOnGameThread() < 0.0f;
		ParryKind = Attack.Kind;
		SetMode(EACPlayerMode::Deflect);
		if (From)
		{
			FRotator Facing = (From->GetActorLocation() - GetActorLocation()).Rotation();
			Facing.Pitch = 0.0f;
			Facing.Roll = 0.0f;
			SetActorRotation(Facing);
		}
		if (bMeterEnabled)
		{
			Meter = FMath::Min(1.0f, Meter + (Attack.bHeavy ? 0.2f : 0.11f) + (bLastParryPerfect ? 0.05f : 0.0f));
		}
		if (bSwordOut && From && (bLastOfString || Attack.Kind == EACAttackKind::Shot))
		{
			// The sword is out: the last blow of a string is answered; a bullet is sent back.
			RiposteStamp = T;
			PlayBlow(TEXT("Atk_Riposte"), 0.52f, 0.24f);   // his answer: a real cut, landing a quarter second after the parry
			From->TakeRiposte(Attack.Kind == EACAttackKind::Shot ? 2.0f : 3.0f);
			if (Attack.Kind == EACAttackKind::Shot && Combat)
			{
				Combat->Tracer(GetActorLocation() + GetActorForwardVector() * 42.0f + FVector(0, 0, 44.0f), From->GetActorLocation() + FVector(0, 0, 30.0f));
			}
		}
		if (Combat)
		{
			Combat->BeginExchange(this, From);
			Combat->Hitstop(bLastOfString ? CVarACHitstopFinal.GetValueOnGameThread() : CVarACHitstop.GetValueOnGameThread());
			if (bLastOfString)
			{
				Combat->EndExchange(CVarACCutTail.GetValueOnGameThread());
			}
		}
		return EACAttackResult::Parried;
	}

	if (T < InvulnerableUntil || CVarACGod.GetValueOnGameThread() != 0)
	{
		return EACAttackResult::Missed;
	}
	LastParryLead = Lead < 1.5f ? Lead : -100.0f;
	LastParryStamp = FPlatformTime::Seconds();
	bLastParryGood = false;
	TakeHit(From, Attack);
	return EACAttackResult::Hit;
}

void AACPlayer::TakeHit(AACEnemy* From, const FACAttack& Attack)
{
	const double T = Now();
	Health -= Attack.Damage;
	++StruckTotal;
	LastHitStamp = T;
	HitRealStamp = FPlatformTime::Seconds();
	InvulnerableUntil = T + MercyTime;
	SetMode(EACPlayerMode::Stagger);
	UACSoundBank::Play(this, TEXT("hit"), 1.0f, 1.0f, 0.05f);
	if (From)
	{
		const FVector Away = (GetActorLocation() - From->GetActorLocation()).GetSafeNormal2D();
		LaunchCharacter(Away * (Attack.bHeavy ? 520.0f : 320.0f), true, false);
	}
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->Hitstop(0.06f);
	}
	if (Health <= 0)
	{
		Die();
	}
}

void AACPlayer::Die()
{
	Health = 0;
	bAiming = false;
	SetMode(EACPlayerMode::Dead);
	if (AACGameMode* GameMode = GetWorld()->GetAuthGameMode<AACGameMode>())
	{
		GameMode->PlayerDied();
	}
}

void AACPlayer::ResetForTake(const FTransform& Start)
{
	Health = MaxHealth;
	Meter = 0.0f;
	bAiming = false;
	RiposteStamp = -100.0;
	RecoilPitch = 0.0f;
	InvulnerableUntil = 0.0;
	ParryPressStamp = -100.0;
	GetCharacterMovement()->StopMovementImmediately();
	SetActorLocationAndRotation(Start.GetLocation(), Start.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	if (Controller)
	{
		Controller->SetControlRotation(FRotator(-13.0f, Start.Rotator().Yaw, 0.0f));
	}
	SetMode(EACPlayerMode::Free);
}
