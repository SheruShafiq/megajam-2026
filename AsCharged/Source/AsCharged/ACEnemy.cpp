#include "ACEnemy.h"

#include "ACCombatSubsystem.h"
#include "ACPlayer.h"
#include "ACSoundBank.h"
#include "ACTuning.h"
#include "AIController.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

#include <initializer_list>

namespace
{
	const float StruckHold = 0.20f;
	const float ClashHold = 0.12f;    // the blades stay met for a breath before she is thrown off
	const float RestDistance = 300.0f;
	const float FlinchTime = 0.28f;
}

AACEnemy::AACEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);   // bullets find the body
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);      // the camera does not

	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = false;
	Move->MaxWalkSpeed = WalkSpeed;
	Move->MaxAcceleration = 900.0f;

	Body = EACBody::Wife;

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// The practice partner: strings in order, easiest first, each blow kind met once before they mix.
	using K = EACAttackKind;
	auto String = [](std::initializer_list<FACAttack> Blows, float Rest)
	{
		FACAttackString Out;
		Out.Attacks = Blows;
		Out.RestAfter = Rest;
		return Out;
	};
	Strings = {
		String({ FACAttack(K::Cut, 0.80f, 0.45f) }, 1.3f),
		String({ FACAttack(K::Sweep, 0.80f, 0.45f) }, 1.3f),
		String({ FACAttack(K::Cut, 0.72f, 0.30f), FACAttack(K::Sweep, 0.46f, 0.45f) }, 1.3f),
		String({ FACAttack(K::Thrust, 0.85f, 0.50f) }, 1.3f),
		String({ FACAttack(K::Heavy, 1.20f, 0.60f) }, 1.4f),
		String({ FACAttack(K::Sweep, 0.70f, 0.28f), FACAttack(K::Cut, 0.44f, 0.28f), FACAttack(K::Thrust, 0.60f, 0.50f) }, 1.5f),
		String({ FACAttack(K::Cut, 0.66f, 0.26f), FACAttack(K::Cut, 0.40f, 0.30f), FACAttack(K::Heavy, 1.00f, 0.60f) }, 1.6f),
	};
}

void AACEnemy::BeginPlay()
{
	Super::BeginPlay();
	StartTransform = GetActorTransform();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	Hold(EACHeld::Sword, EACHeld::None);
	ResetForTake();
}

void AACEnemy::ResetForTake()
{
	Health = MaxHealth;
	Posture = 0.0f;
	ParriedCount = 0;
	StringIndex = -1;
	AttackIndex = 0;
	bAwake = false;
	bTellShown = false;
	CurrentLine.Reset();
	GetCharacterMovement()->StopMovementImmediately();
	SetActorTransform(StartTransform, false, nullptr, ETeleportType::TeleportPhysics);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetGlint(false);
	bLastParried = false;
	SetMode(EACEnemyMode::Idle);
	ModeTime = 0.6f;
}

void AACEnemy::SetDormant(bool bDormant)
{
	bIsDormant = bDormant;
	SetActorHiddenInGame(bDormant);
	SetActorEnableCollision(!bDormant);
	GetCharacterMovement()->StopMovementImmediately();
	if (bDormant)
	{
		SetGlint(false);
	}
}

void AACEnemy::BeginPhaseOne()
{
	using K = EACAttackKind;
	auto String = [](std::initializer_list<FACAttack> Blows, float Rest, const TCHAR* Line)
	{
		FACAttackString Out;
		Out.Attacks = Blows;
		Out.RestAfter = Rest;
		Out.Line = Line;
		return Out;
	};
	// One new blow at a time, then pairs, then the long ones. What she says is the story.
	Strings = {
		String({ FACAttack(K::Cut, 0.95f, 0.50f) }, 1.5f, TEXT("They said you would refuse.")),
		String({ FACAttack(K::Sweep, 0.90f, 0.50f) }, 1.4f, TEXT("")),
		String({ FACAttack(K::Cut, 0.78f, 0.32f), FACAttack(K::Sweep, 0.50f, 0.50f) }, 1.5f, TEXT("I asked them for one more year.")),
		String({ FACAttack(K::Thrust, 0.90f, 0.55f) }, 1.4f, TEXT("")),
		String({ FACAttack(K::Heavy, 1.25f, 0.65f) }, 1.5f, TEXT("Draw it. Please.")),
		String({ FACAttack(K::Sweep, 0.74f, 0.30f), FACAttack(K::Cut, 0.46f, 0.30f), FACAttack(K::Thrust, 0.62f, 0.55f) }, 1.6f, TEXT("")),
		String({ FACAttack(K::Cut, 0.68f, 0.28f), FACAttack(K::Cut, 0.42f, 0.32f), FACAttack(K::Heavy, 1.05f, 0.65f) }, 1.6f, TEXT("Do not make me be slow.")),
	};
	bStringsInOrder = true;
	bRepeatStringOnHit = true;
	bImmuneToShots = true;
	MaxPosture = 12.0f;
	BrokenTime = 6.0f;
	WakeRange = 0.0f;
	Hold(EACHeld::Sword, EACHeld::None);
	StartTransform = GetActorTransform();
	ResetForTake();
	ModeTime = 1.8f;   // a breath before the first blow
}

double AACEnemy::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void AACEnemy::SetMode(EACEnemyMode NewMode)
{
	Mode = NewMode;
	ModeStamp = Now();
}

AACPlayer* AACEnemy::FindPlayer() const
{
	return Cast<AACPlayer>(UGameplayStatics::GetPlayerPawn(this, 0));
}

const FACAttack* AACEnemy::CurrentAttack() const
{
	if (!Strings.IsValidIndex(StringIndex) || !Strings[StringIndex].Attacks.IsValidIndex(AttackIndex))
	{
		return nullptr;
	}
	return &Strings[StringIndex].Attacks[AttackIndex];
}

void AACEnemy::BeginString()
{
	if (Strings.Num() == 0)
	{
		return;
	}
	StringIndex = bStringsInOrder ? (StringIndex + 1) % Strings.Num() : FMath::RandRange(0, Strings.Num() - 1);
	AttackIndex = 0;
	if (!Strings[StringIndex].Line.IsEmpty())
	{
		CurrentLine = Strings[StringIndex].Line;
		LineStamp = FPlatformTime::Seconds();
	}
	if (CVarACCutOnWindup.GetValueOnGameThread() != 0)
	{
		// The attacker commits: the film cuts to the duel frame, and stays for the exchange.
		if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Combat->BeginExchange(FindPlayer(), this);
		}
	}
	BeginAttack();
}

void AACEnemy::BeginAttack()
{
	bTellShown = false;
	bLastParried = false;
	bSwingHeard = false;
	SetGlint(false);
	SetMode(EACEnemyMode::Windup);
}

void AACEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AACPlayer* Player = FindPlayer();
	if (!Player || Mode == EACEnemyMode::Down || IsPoseLocked() || bIsDormant)
	{
		return;
	}

	const float Since = static_cast<float>(Now() - ModeStamp);
	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	const float Distance = ToPlayer.Size2D();
	const FVector Direction = ToPlayer.GetSafeNormal2D();

	if (Mode == EACEnemyMode::Idle || Mode == EACEnemyMode::Approach || Mode == EACEnemyMode::Windup)
	{
		const FRotator Wanted(0, Direction.Rotation().Yaw, 0);
		SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Wanted, DeltaSeconds, 420.0f));
	}

	const bool bMoving = GetVelocity().Size2D() > 15.0f;
	EACPose Pose = EACPose::E_Guard;
	switch (Mode)
	{
	case EACEnemyMode::Idle:
		if (!bAwake)
		{
			bAwake = WakeRange <= 0.0f || Distance < WakeRange;
			break;
		}
		if (Since >= ModeTime && !Player->IsDead())
		{
			SetMode(EACEnemyMode::Approach);
		}
		else if (Distance < RestDistance && !Player->IsDead())
		{
			AddMovementInput(-Direction, 0.8f);   // give ground between strings: room to breathe, room to read
		}
		break;

	case EACEnemyMode::Approach:
		if (Player->IsDead())
		{
			SetMode(EACEnemyMode::Idle);
			ModeTime = 1.0f;
		}
		else if (Distance > EngageRange)
		{
			AddMovementInput(Direction, 1.0f);
		}
		else
		{
			BeginString();
		}
		break;

	case EACEnemyMode::Windup:
		if (const FACAttack* Attack = CurrentAttack())
		{
			if (!bTellShown && Since >= Attack->Windup - CVarACTellLead.GetValueOnGameThread())
			{
				bTellShown = true;
				SetGlint(true);
				UACSoundBank::Play(this, TEXT("tell"), 0.45f, Attack->bHeavy ? 0.8f : 1.0f, 0.03f);
			}
			if (!bSwingHeard && Since >= Attack->Windup - 0.09f)
			{
				bSwingHeard = true;
				UACSoundBank::Play(this, TEXT("swing"), 0.7f, Attack->bHeavy ? 0.8f : 1.0f, 0.06f);
			}
			const FACAttackLook& Look = ACLookFor(Attack->Kind);
			Pose = bTellShown ? Look.Tell : Look.Windup;
			if (Since >= Attack->Windup)
			{
				Strike();
				Pose = bLastParried ? Look.Clash : Look.Through;
			}
		}
		else
		{
			SetMode(EACEnemyMode::Idle);
			ModeTime = 1.0f;
		}
		break;

	case EACEnemyMode::Recover:
	{
		const FACAttackLook& Look = ACLookFor(GetAttackKind());
		if (bLastParried)
		{
			Pose = Since < ClashHold ? Look.Clash : EACPose::E_Thrown;
		}
		else
		{
			Pose = Since < StruckHold ? Look.Through : EACPose::E_Guard;
		}
		if (Since >= ModeTime)
		{
			if (Strings.IsValidIndex(StringIndex) && AttackIndex + 1 < Strings[StringIndex].Attacks.Num())
			{
				++AttackIndex;
				BeginAttack();
				Pose = ACLookFor(GetAttackKind()).Windup;
			}
			else
			{
				const float Rest = Strings.IsValidIndex(StringIndex) ? Strings[StringIndex].RestAfter : 1.0f;
				SetMode(EACEnemyMode::Idle);
				ModeTime = Rest;
			}
		}
		break;
	}

	case EACEnemyMode::Flinch:
		Pose = EACPose::Reel;
		if (Since >= ModeTime)
		{
			SetMode(EACEnemyMode::Approach);
		}
		break;

	case EACEnemyMode::Broken:
		Pose = Since < ClashHold ? BrokenClash : (Since < 0.45f ? EACPose::E_Thrown : EACPose::E_Broken);
		if (Since >= ModeTime)
		{
			Posture = 0.0f;
			SetMode(EACEnemyMode::Idle);
			ModeTime = 0.6f;
		}
		break;

	default:
		break;
	}

	if (Pose == EACPose::E_Guard && bMoving)
	{
		ShowStride(EACPose::E_Guard, 4, 12.0f, DeltaSeconds);
	}
	else
	{
		ShowPose(Pose);
	}
}

void AACEnemy::OnStrideKey(int32 Step, int32 Count)
{
	if (Step % 2 == 0)
	{
		UACSoundBank::Play(this, TEXT("step"), 0.16f, 1.3f, 0.08f);   // lighter shoes, further away
	}
}

void AACEnemy::Strike()
{
	const FACAttack* AttackPtr = CurrentAttack();
	AACPlayer* Player = FindPlayer();
	if (!AttackPtr || !Player)
	{
		return;
	}
	const FACAttack Attack = *AttackPtr;
	const bool bLast = AttackIndex == Strings[StringIndex].Attacks.Num() - 1;
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();

	// Step in as the blow lands, but never through the target.
	FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	float Distance = ToPlayer.Size2D();
	const float Reach = 115.0f;
	if (Attack.Lunge > 0.0f && Distance > Reach)
	{
		const float Step = FMath::Min(Attack.Lunge, Distance - Reach);
		AddActorWorldOffset(ToPlayer.GetSafeNormal2D() * Step, true);
		Distance = FVector::Dist2D(Player->GetActorLocation(), GetActorLocation());
	}

	EACAttackResult Result = EACAttackResult::Missed;
	if (Distance <= Attack.Range)
	{
		Result = Player->ReceiveAttack(this, Attack, bLast);
	}
	SetGlint(false);
	bTellShown = false;
	bLastParried = Result == EACAttackResult::Parried;

	SetMode(EACEnemyMode::Recover);
	ModeTime = Attack.Recover;

	if (Result == EACAttackResult::Parried)
	{
		if (Combat)
		{
			Combat->Clash(RightItemPoint(52.0f), Attack.bHeavy || bLast);
		}
		++ParriedCount;
		Posture += Attack.bHeavy ? 2.0f : 1.0f;
		if (MaxPosture > 0.0f && Posture >= MaxPosture)
		{
			BrokenClash = ACLookFor(Attack.Kind).Clash;
			SetMode(EACEnemyMode::Broken);
			ModeTime = BrokenTime;
			if (Combat)
			{
				Combat->Hitstop(CVarACHitstopFinal.GetValueOnGameThread());
				Combat->EndExchange(CVarACCutTail.GetValueOnGameThread());
			}
		}
	}
	else
	{
		// A blow that lands or whiffs ends the string: the player gets room to breathe.
		AttackIndex = Strings[StringIndex].Attacks.Num();
		if (bRepeatStringOnHit && Result == EACAttackResult::Hit)
		{
			--StringIndex;   // the same string comes again
		}
		if (Combat)
		{
			// Hold the frame on the hit for a breath, then cut back.
			Combat->EndExchange(Result == EACAttackResult::Hit ? 0.30f : 0.10f);
		}
	}
}

void AACEnemy::TakeShot(float Damage, const FVector& Where, const FVector& Direction)
{
	if (bImmuneToShots || Mode == EACEnemyMode::Down)
	{
		return;
	}
	Health -= Mode == EACEnemyMode::Broken ? Damage * 2.0f : Damage;
	if (Health <= 0.0f)
	{
		Health = 0.0f;
		SetMode(EACEnemyMode::Down);
		SetGlint(false);
		ShowPose(EACPose::Down);
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Combat->CancelExchange();
		}
		return;
	}
	if (Mode == EACEnemyMode::Idle || Mode == EACEnemyMode::Approach || Mode == EACEnemyMode::Recover)
	{
		bAwake = true;
		SetMode(EACEnemyMode::Flinch);
		ModeTime = FlinchTime;
	}
}
