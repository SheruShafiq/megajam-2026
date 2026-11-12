#include "ACEnemy.h"

#include "ACCombatSubsystem.h"
#include "ACPlayer.h"
#include "ACTuning.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const FLinearColor BladeDull(0.5f, 0.5f, 0.55f);
	const FLinearColor BladeTell(60.0f, 44.0f, 20.0f);   // far over white: reads as a glint
	const float StruckHold = 0.20f;
	const float FlinchTime = 0.28f;
}

AACEnemy::AACEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(36.0f, 92.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);   // bullets find the body
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);      // the camera does not

	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = false;
	Move->MaxWalkSpeed = WalkSpeed;
	Move->MaxAcceleration = 900.0f;

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	Proxy.Build(this, RootComponent, 92.0f);

	// The practice partner: four strings, in order, easiest first.
	FACAttackString One;
	One.Attacks = { FACAttack(TEXT("Cut"), 0.80f, 0.45f) };
	One.RestAfter = 1.3f;
	FACAttackString Two;
	Two.Attacks = { FACAttack(TEXT("Cut"), 0.72f, 0.30f), FACAttack(TEXT("Cut"), 0.42f, 0.45f) };
	Two.RestAfter = 1.3f;
	FACAttackString Heavy;
	Heavy.Attacks = { FACAttack(TEXT("Heavy"), 1.20f, 0.60f, true, 70.0f) };
	Heavy.RestAfter = 1.4f;
	FACAttackString Three;
	Three.Attacks = { FACAttack(TEXT("Cut"), 0.70f, 0.28f), FACAttack(TEXT("Cut"), 0.40f, 0.28f), FACAttack(TEXT("Cut"), 0.58f, 0.50f) };
	Three.RestAfter = 1.5f;
	Strings = { One, Two, Heavy, Three };
}

void AACEnemy::BeginPlay()
{
	Super::BeginPlay();
	StartTransform = GetActorTransform();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	Proxy.SetColors(BodyColor, BladeDull);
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
	if (Proxy.Root)
	{
		Proxy.Root->SetRelativeRotation(FRotator::ZeroRotator);
	}
	Proxy.SetBladeColor(BladeDull);
	SetMode(EACEnemyMode::Idle);
	ModeTime = 0.6f;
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
	Proxy.SetBladeColor(BladeDull);
	SetMode(EACEnemyMode::Windup);
}

void AACEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AACPlayer* Player = FindPlayer();
	if (!Player || Mode == EACEnemyMode::Down)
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

	EACProxyPose Pose = EACProxyPose::Guard;
	switch (Mode)
	{
	case EACEnemyMode::Idle:
		if (!bAwake)
		{
			bAwake = WakeRange <= 0.0f || Distance < WakeRange;
			Pose = EACProxyPose::Rest;
			break;
		}
		if (Since >= ModeTime && !Player->IsDead())
		{
			SetMode(EACEnemyMode::Approach);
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
		Pose = EACProxyPose::Raised;
		if (const FACAttack* Attack = CurrentAttack())
		{
			if (!bTellShown && Since >= Attack->Windup - CVarACTellLead.GetValueOnGameThread())
			{
				bTellShown = true;
				Proxy.SetBladeColor(BladeTell);
			}
			if (Since >= Attack->Windup)
			{
				Strike();
				Pose = EACProxyPose::Struck;
			}
		}
		else
		{
			SetMode(EACEnemyMode::Idle);
			ModeTime = 1.0f;
		}
		break;

	case EACEnemyMode::Recover:
		Pose = Since < StruckHold ? EACProxyPose::Struck : EACProxyPose::Guard;
		if (Since >= ModeTime)
		{
			if (Strings.IsValidIndex(StringIndex) && AttackIndex + 1 < Strings[StringIndex].Attacks.Num())
			{
				++AttackIndex;
				BeginAttack();
			}
			else
			{
				const float Rest = Strings.IsValidIndex(StringIndex) ? Strings[StringIndex].RestAfter : 1.0f;
				SetMode(EACEnemyMode::Idle);
				ModeTime = Rest;
			}
		}
		break;

	case EACEnemyMode::Flinch:
		Pose = EACProxyPose::Reel;
		if (Since >= ModeTime)
		{
			SetMode(EACEnemyMode::Approach);
		}
		break;

	case EACEnemyMode::Broken:
		Pose = EACProxyPose::Reel;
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
	Proxy.SetPose(Pose);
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
	Proxy.SetBladeColor(BladeDull);
	bTellShown = false;

	SetMode(EACEnemyMode::Recover);
	ModeTime = Attack.Recover;

	if (Result == EACAttackResult::Parried)
	{
		++ParriedCount;
		Posture += Attack.bHeavy ? 2.0f : 1.0f;
		if (MaxPosture > 0.0f && Posture >= MaxPosture)
		{
			SetMode(EACEnemyMode::Broken);
			ModeTime = BrokenTime;
			AttackIndex = Strings[StringIndex].Attacks.Num();   // the string is over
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
		Proxy.SetPose(EACProxyPose::Reel);
		Proxy.SetBladeColor(BladeDull);
		if (Proxy.Root)
		{
			Proxy.Root->SetRelativeRotation(FRotator(80.0f, 0.0f, 0.0f));   // falls back
		}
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
