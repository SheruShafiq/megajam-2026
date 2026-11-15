#include "ACPlayer.h"
#include "ACAnim.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Engine/StaticMeshActor.h"

#include "ACCombatSubsystem.h"
#include "ACEnemy.h"
#include "ACGameMode.h"
#include "ACSoundBank.h"
#include "ACTuning.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/DecalComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "TimerManager.h"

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

	const float DeflectHold = 0.26f;     // a blow thrown off: the beat in which she is open and the next move is his
	const float RiposteOpen = 0.70f;     // a cut begun this soon after throwing a blow off is the answer to it
	const float StaggerTime = 0.50f;
	const float MercyTime = 0.80f;
	const float GuardHitTime = 0.22f;    // a blow on the held guard: this long he can only hold
	const float GuardMinTime = 0.12f;    // a guard, once up, is up at least this long
	const float GuardTap = 0.30f;        // how long a test hand's tap holds it
	const float PressKept = 0.28f;       // a press that comes a moment too soon is kept this long and then obeyed

	const float DodgeTime = 0.40f;
	const float DodgeSafeFrom = 0.0f;    // nothing touches him between these two moments of the step
	const float DodgeSafeTo = 0.28f;
	const float DodgeSpeed = 430.0f;     // a step, about 1.3 m: the clips are leans and short steps, not dashes
	const float DodgeEndSpeed = 120.0f;
	const float DodgeAgain = 0.62f;      // from the start of one step to the start of the next

	// The accused's own blows, a run of three. Each is a library clip paced so that its moment of contact falls
	// ToLand after the press. A body that lacks one of the clips uses the cut it has.
	const FACMove Chain[] = {
		//  clip                land   toLand recover next   damage posture reach   step    crush (a harder hit; on a guard it costs most of it)
		{ TEXT("Atk_Riposte"), 0.52f, 0.30f, 0.45f, 0.14f, 1.0f, 1.0f, 180.0f, 130.0f, false },
		{ TEXT("Atk_Sweep"),   0.73f, 0.34f, 0.48f, 0.16f, 1.0f, 1.0f, 180.0f, 110.0f, false },
		{ TEXT("Atk_Heavy"),   0.98f, 0.52f, 0.66f, 0.30f, 2.0f, 4.0f, 188.0f, 150.0f, true },
	};
	const int32 ChainCount = UE_ARRAY_COUNT(Chain);

	// ac.Tool sheath|sword|pistol: put a tool in his hands (testing; the film sets it scene by scene).
	FAutoConsoleCommandWithWorldAndArgs GACToolCommand(
		TEXT("ac.Tool"), TEXT("Testing: what the accused fights with. knife (and pistol: how the film has him), sword, or pistol (aimed, no guard)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			AACPlayer* Player = World ? Cast<AACPlayer>(UGameplayStatics::GetPlayerPawn(World, 0)) : nullptr;
			if (Player && Args.Num() > 0)
			{
				Player->UseTool(Args[0].StartsWith(TEXT("sw")) ? EACTool::Sword : (Args[0].StartsWith(TEXT("p")) ? EACTool::Pistol : EACTool::Knife));
			}
		}));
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
	// The roof's parapet is 44 cm and the engine lets a man step up 45: he could walk onto it and off the building,
	// and a blow could throw him over (found by the test hand on Nov 12; he then fell for ever). He steps over a
	// door sill and no more, and does not walk off an edge.
	Move->MaxStepHeight = 24.0f;
	Move->bCanWalkOffLedges = false;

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
	UseTool(EACTool::Knife);
}

double AACPlayer::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void AACPlayer::Shove(const FVector& Away, float Speed)
{
	// Along the ground: a launch puts him in the air, and a man in the air goes over parapets.
	GetCharacterMovement()->AddImpulse(FVector(Away.X, Away.Y, 0.0f).GetSafeNormal() * Speed, true);
}

void AACPlayer::SetMode(EACPlayerMode NewMode)
{
	if ((NewMode == EACPlayerMode::Attack) != (Mode == EACPlayerMode::Attack))
	{
		SetBladeTrail(NewMode == EACPlayerMode::Attack);   // L4: his own blow draws its path too
	}
	if (NewMode == EACPlayerMode::Stagger && Mode != EACPlayerMode::Stagger)
	{
		// A blow that got through: the body takes it, it does not jump to a pose. Hit_Front, not Hit_Heavy (Nov 13: with
		// Hit_Heavy he vanished for half a second on every hit, in the human's play and on frames; its root is turned
		// -90 like the Y-up library clips, the upright-family clips do not vanish).
		if (!PlayClip(TEXT("Hit_Front"), 0.05f, 0.25f))
		{
			PlayClip(TEXT("Hit_Heavy"), 0.05f, 0.25f);
		}
	}
	else if (NewMode == EACPlayerMode::GuardHit)
	{
		PlayClip(TEXT("Guard_Hit"), 0.04f, 0.2f);    // the guard is driven back (a body without the clip keeps its guard pose)
	}
	else if ((Mode == EACPlayerMode::Attack && NewMode != EACPlayerMode::Attack) || (Mode == EACPlayerMode::Dodge && NewMode != EACPlayerMode::Stagger))
	{
		StopClip(0.22f);                             // his blow, or his step, is over: back to his own stance
	}
	if (NewMode != EACPlayerMode::Attack)
	{
		MoveIndex = -1;
	}
	Mode = NewMode;
	ModeStamp = Now();
}

void AACPlayer::UseTool(EACTool NewTool)
{
	bSwordOut = NewTool == EACTool::Sword;
	bPistolUp = NewTool == EACTool::Pistol;
	if (!bPistolUp)
	{
		bAiming = false;
	}
	// The pistol in his right hand, the knife in his left. (The first day's sword, where a scene still draws it,
	// takes the right hand, with its sheath in the left.)
	Hold(bSwordOut ? EACHeld::Sword : EACHeld::Pistol, bSwordOut ? EACHeld::SheathedSword : EACHeld::Knife);
}

FVector AACPlayer::WishDirection() const
{
	if (!Controller || Now() - LastMoveStamp > 0.15 || LastMoveInput.IsNearlyZero())
	{
		return FVector::ZeroVector;
	}
	const FRotationMatrix Yaw(FRotator(0, Controller->GetControlRotation().Yaw, 0));
	return (Yaw.GetUnitAxis(EAxis::X) * LastMoveInput.Y + Yaw.GetUnitAxis(EAxis::Y) * LastMoveInput.X).GetSafeNormal2D();
}

AACEnemy* AACPlayer::FindTarget(float Within, float HalfAngleDegrees) const
{
	// Where he means to go, if he is pushing a direction; otherwise where the player is looking.
	FVector Wish = WishDirection();
	if (Wish.IsNearlyZero())
	{
		Wish = Controller ? FRotator(0, Controller->GetControlRotation().Yaw, 0).Vector() : GetActorForwardVector();
	}
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(FMath::Min(HalfAngleDegrees, 180.0f)));
	AACEnemy* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDormant() || It->IsDown())
		{
			continue;
		}
		const FVector To = It->GetActorLocation() - GetActorLocation();
		const float Gap = To.Size2D();
		const float Dot = FVector::DotProduct(Wish, To.GetSafeNormal2D());
		if (Gap > Within || Dot < MinDot)
		{
			continue;
		}
		const float Score = Gap * (2.0f - Dot);   // near, and in front
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = *It;
		}
	}
	return Best;
}

static TAutoConsoleVariable<float> CVarACPunch(TEXT("ac.Punch"), 6.0f,
	TEXT("C2: degrees the lens punches in on an exact parry or a bullet cut, snapped in and eased out over a third of a second (0: none)."));
static TAutoConsoleVariable<float> CVarACRunWiden(TEXT("ac.RunWiden"), 4.0f, TEXT("C2: degrees the lens widens at a run (0: none)."));
static TAutoConsoleVariable<float> CVarACCamAssist(TEXT("ac.CamAssist"), 1.0f,
	TEXT("C2: how readily the camera turns to keep an attacker who commits a blow in frame, while he leaves the mouse alone (0: never; 1: up to 45 degrees a second of game time)."));
// His word, Nov 15 night: the fights are "sluggish and clunky ... aiming in effectively removes half your vision ... the
// tools we have and the fight don't complement each other". The feel numbers of the fights, his to set (claude-fight).
static TAutoConsoleVariable<float> CVarACFireInterval(TEXT("ac.FireInterval"), 0.34f,
	TEXT("Feel: seconds between pistol shots (was 0.55: one shot and a wait)."));
static TAutoConsoleVariable<float> CVarACFightMove(TEXT("ac.FightMove"), 1.45f,
	TEXT("Feel: in a fight his walk, his aimed walk and his guarded walk are this much quicker (1: as before, 195/109/138 cm/s)."));
static TAutoConsoleVariable<float> CVarACFightAimArm(TEXT("ac.FightAimArm"), 165.0f,
	TEXT("Feel: in a fight, the camera's distance behind him with the pistol up, cm (was ac.AimArm's 110: his body took half the picture). 0: ac.AimArm, as before."));
static TAutoConsoleVariable<float> CVarACFightAimSide(TEXT("ac.FightAimSide"), 76.0f,
	TEXT("Feel: in a fight, the camera's offset to his right with the pistol up, cm (was 48)."));
static TAutoConsoleVariable<float> CVarACFightAimLens(TEXT("ac.FightAimLens"), 66.0f,
	TEXT("Feel: in a fight, the field of view with the pistol up, degrees (was 55)."));
static TAutoConsoleVariable<float> CVarACFinishReach(TEXT("ac.FinishReach"), 330.0f,
	TEXT("With a foe's guard broken and this near (cm), the fire button drives the knife in instead of firing (0: never, as before)."));
static TAutoConsoleVariable<float> CVarACFinishDamage(TEXT("ac.FinishDamage"), 2.5f,
	TEXT("How many times its own damage the knife's first blow into a broken guard counts."));
static TAutoConsoleVariable<int32> CVarACFightStep(TEXT("ac.FightStep"), 1,
	TEXT("1: in a fight a press of the run key (Shift) is a quick step out of a blow's way (0: as before, no step with the knife)."));
static bool GFinishing = false;   // the knife is in his right hand for a run of blows into a broken guard; the pistol comes back after
static TAutoConsoleVariable<float> CVarACPlayerPace(TEXT("ac.PlayerPace"), 1.3f,
	TEXT("How fast Clyde's own one-off moves play: parries, hits taken, the reload's hands (his note, Nov 14 evening: everything at 0.5x). 1: the clips' own speed."));

void AACPlayer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double T = Now();
	const float SinceMode = static_cast<float>(T - ModeStamp);
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	const bool bInCut = Combat && Combat->IsInCut();
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (UACAnimInstance* Moves = Cast<UACAnimInstance>(GetMesh()->GetAnimInstance()))
	{
		Moves->ActionRate = PaceOverride > 0.0f ? PaceOverride   // a story take at its own speed (P8)
			: FMath::Clamp(CVarACPlayerPace.GetValueOnGameThread(), 0.5f, 2.0f);   // his own moves quicker (his to set)
	}
	// The grip's last polish (Nov 14 evening): while he aims, the pistol turns in his fist (up to 35 degrees) to point
	// where the reticle points; the aiming clip cocks his wrist up and the barrel used to point above the shot.
	extern TAutoConsoleVariable<int32> CVarACGunHold;
	if (UACAnimInstance* Arms = Cast<UACAnimInstance>(GetMesh()->GetAnimInstance()))
	{
		// P2: with a solved hold the arm aims, at the reticle's point (or the exhibit's target); the gun never turns in the fist
		// only for the pistol the hold was solved on (the 114's sawn-off is another gun: it keeps its own way)
		const bool bSolvedHold = CVarACGunHold.GetValueOnGameThread() != 0 && HasClip(TEXT("GunHold_R")) && RightItem && RightItem->GetStaticMesh() == MeshFor(EACHeld::Pistol);
		const bool bUp = GetHeldRight() == EACHeld::Pistol && bSolvedHold && Camera && ((IsAiming() && !bForceAim) || (bForceAim && !ForcedAimAt.IsZero()));
		FVector Point = ForcedAimAt;
		if (bUp && !bForceAim)
		{
			const FVector From = Camera->GetComponentLocation();
			const FVector To = From + Camera->GetForwardVector() * 5000.0f;
			FHitResult Hit;
			FCollisionQueryParams Ask(SCENE_QUERY_STAT(ACArmAim), false, this);
			Point = GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Ask) ? Hit.ImpactPoint : To;
		}
		Arms->SetAimArm(bUp, Point);
	}
	if (GetHeldRight() == EACHeld::Pistol && !PistolGripRel.Equals(FTransform::Identity) && RightItem && Camera)
	{
		RightItem->SetRelativeTransform(PistolGripRel);
		if (CVarACGunHold.GetValueOnGameThread() != 0 && HasClip(TEXT("GunHold_R")) && RightItem->GetStaticMesh() == MeshFor(EACHeld::Pistol))
		{
			// a solved hold: fixed in the hand
		}
		else if ((IsAiming() && !bForceAim) || (bForceAim && !ForcedAimAt.IsZero()))
		{
			const FTransform Item = RightItem->GetComponentTransform();
			const FVector Barrel = Item.TransformVectorNoScale(FVector::UpVector).GetSafeNormal();   // the mesh's Z: the barrel
			const FVector Grip = Item.GetLocation();
			const FVector Target = bForceAim ? ForcedAimAt : Camera->GetComponentLocation() + Camera->GetForwardVector() * 3000.0f;
			const FVector Want = (Target - Grip).GetSafeNormal();
			FQuat Delta = FQuat::FindBetweenNormals(Barrel, Want);
			FVector Axis;
			float Angle = 0.0f;
			Delta.ToAxisAndAngle(Axis, Angle);
			Angle = FMath::Min(Angle, FMath::DegreesToRadians(bForceAim ? 30.0f : 35.0f));
			Delta = FQuat(Axis, Angle);
			FTransform Turned = Item;
			Turned.SetRotation(Delta * Item.GetRotation());
			RightItem->SetWorldTransform(Turned);
		}
	}
	// His second play (Nov 14): "why does Clyde constantly have his gun out". It is under his coat until he aims, fires
	// or reloads, and goes back a moment after; in the first fight, where he will not use it, it never comes out.
	if (GFinishing && Mode != EACPlayerMode::Attack)
	{
		GFinishing = false;   // the knife's run is over: back to his left hand, the pistol under his coat until he asks for it
		if (GetHeldRight() == EACHeld::KnifeForward)
		{
			Hold(EACHeld::None, EACHeld::Knife);
			bHolstered = true;
		}
	}
	if (Agency == EACAgency::Fight && !bForceAim)
	{
		const bool bWantGun = bGunInHand || (bGunAllowed && (IsAiming() || T - LastFireStamp < 0.7 || ReloadStamp >= 0.0));
		if (bWantGun)
		{
			LastWantGun = T;
			if (GetHeldRight() == EACHeld::None && bHolstered)
			{
				Hold(EACHeld::Pistol, GetHeldLeft());
				bHolstered = false;
				UACSoundBank::Play(this, TEXT("holster"), 0.35f, 1.15f, 0.05f);
			}
		}
		else if (GetHeldRight() == EACHeld::Pistol && T - LastWantGun > 0.45)
		{
			Hold(EACHeld::None, GetHeldLeft());
			bHolstered = true;
		}
	}

	// A timed mode has run out: he is his own again, and what he has been asking for meanwhile happens now.
	const auto ComeFree = [this, T]()
	{
		if (ReloadStamp >= 0.0)
		{
			// A reload a blow broke into goes on from where it was (Nov 13, the human: "if I'm interrupted during the
			// reload there's no continuing"): the timer never stopped, now the hands pick it up again.
			const float Done = FMath::Clamp(static_cast<float>(T - ReloadStamp) / FMath::Max(ReloadTime, 0.1f), 0.0f, 0.95f);
			PlayPaced(TEXT("Reload"), 2.55f, ReloadTime * (1.0f - Done), true);
		}
		if ((bGuardHeld || T < GuardTapUntil) && GetTool() != EACTool::Pistol)
		{
			RaiseGuard();
		}
		else if (bSwordOut && T - PrimaryStamp < PressKept)
		{
			BeginMove(0);
		}
		else
		{
			SetMode(EACPlayerMode::Free);
		}
	};

	switch (Mode)
	{
	case EACPlayerMode::Guard:
		if (!bGuardHeld && T >= GuardTapUntil && SinceMode > GuardMinTime)
		{
			SetMode(EACPlayerMode::Free);
		}
		break;
	case EACPlayerMode::GuardHit:
		if (SinceMode > GuardHitTime)
		{
			ComeFree();
		}
		break;
	case EACPlayerMode::Deflect:
		if (SinceMode > DeflectHold)
		{
			ComeFree();
		}
		break;
	case EACPlayerMode::Stagger:
		if (SinceMode > StaggerTime)
		{
			ComeFree();
		}
		break;
	case EACPlayerMode::Attack:
		if (MoveIndex < 0 || MoveIndex >= ChainCount)
		{
			SetMode(EACPlayerMode::Free);
		}
		else if (!bMoveLanded)
		{
			// The blade is coming round: he steps into reach and keeps turning to her.
			if (!MoveStep.IsNearlyZero())
			{
				AddActorWorldOffset(MoveStep * FMath::Min(1.0f, DeltaSeconds / FMath::Max(MoveToLand, 0.05f)), true);
			}
			if (const AACEnemy* Target = MoveTarget.Get())
			{
				const FRotator Wanted(0, (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D().Rotation().Yaw, 0);
				SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Wanted, DeltaSeconds, 720.0f));
			}
			if (!bMoveSwung && SinceMode >= MoveToLand - 0.09f)
			{
				bMoveSwung = true;
				UACSoundBank::Play(this, TEXT("swing"), 0.62f, Chain[MoveIndex].bCrush ? 0.84f : 1.08f, 0.06f);
			}
			if (SinceMode >= MoveToLand)
			{
				LandMove();
			}
		}
		else
		{
			const FACMove& Blow = Chain[MoveIndex];
			const float After = SinceMode - MoveToLand;
			const bool bPressedAgain = PrimaryStamp > ModeStamp + 0.02;   // since this blow began
			if (bPressedAgain && After >= Blow.NextAfter && MoveIndex + 1 < ChainCount && T - PrimaryStamp < 1.2)
			{
				BeginMove(MoveIndex + 1);
			}
			else if (bGuardHeld && After >= Blow.NextAfter)
			{
				RaiseGuard();
			}
			else if (After >= Blow.Recover)
			{
				SetMode(EACPlayerMode::Free);
			}
		}
		break;
	case EACPlayerMode::Dodge:
	{
		const float Along = FMath::Clamp(SinceMode / DodgeTime, 0.0f, 1.0f);
		Move->Velocity = DodgeDirection * FMath::Lerp(DodgeSpeed, DodgeEndSpeed, Along * Along);
		if (SinceMode >= DodgeTime)
		{
			ComeFree();
		}
		break;
	}
	default:
		break;
	}

	if (Mode != EACPlayerMode::Dead && GetActorLocation().Z < -400.0f)
	{
		Die();   // off the set altogether: the take is over
	}

	if (ReloadStamp >= 0.0 && T - ReloadStamp >= ReloadTime)
	{
		ReloadStamp = -100.0;
		Rounds = MaxRounds;
	}

	// Footsteps come from his feet (AACFighter::Footfalls).
	Footfalls(Mode != EACPlayerMode::Dead, 0.4f + 0.3f * FMath::Clamp(GetVelocity().Size2D() / 400.0f, 0.0f, 1.0f), 1.0f);

	// A pistol press made while he could not fire is obeyed as soon as he can, if it is still fresh.
	if (FirePressStamp > 0.0)
	{
		if (T - FirePressStamp > FireKept || Mode == EACPlayerMode::Dead || Agency != EACAgency::Fight || bSwordOut)
		{
			FirePressStamp = -100.0;
		}
		else if (Fire())
		{
			FirePressStamp = -100.0;
		}
	}

	// The moments a press bought have run out and met nothing.
	if (bParryOpen && T - ParryPressStamp > ParryWindow() + 0.02)
	{
		bParryOpen = false;
		ParryLockUntil = T + CVarACParryLockout.GetValueOnGameThread();
	}

	// A guard that is not being struck mends; one that is held mends slowly.
	GuardWear = FMath::Max(0.0f, GuardWear - (IsGuarding() ? 0.10f : 0.40f) * DeltaSeconds);

	const bool bFight = Agency == EACAgency::Fight;
	const bool bGuardUp = Mode == EACPlayerMode::Guard;
	const bool bCanMove = (Mode == EACPlayerMode::Free || bGuardUp) && !bInCut && !IsPoseLocked() && !bForceAim;
	const bool bFacesThreat = Mode == EACPlayerMode::Guard || Mode == EACPlayerMode::GuardHit || Mode == EACPlayerMode::Deflect;
	const bool bFeetOnly = bFacesThreat || Mode == EACPlayerMode::Attack || Mode == EACPlayerMode::Dodge;   // the body does not turn to where the feet go

	{
		// Into a run over about half a second, out of it a little quicker; a guard or the gun up slows him at once
		// (Nov 13, the human: "the transition from walk to run is very sudden").
		// (in a fight he is quicker on his feet with the knife up, the pistol up or neither: ac.FightMove; the run is the run)
		const float FightUp = bFight ? FMath::Clamp(CVarACFightMove.GetValueOnGameThread(), 0.5f, 3.0f) : 1.0f;
		const float Wanted = CVarACSpeed.GetValueOnGameThread() * (bGuardUp ? GuardSpeed * FightUp : (bAiming ? AimSpeed * FightUp : (bSprinting ? SprintSpeed : WalkSpeed * FightUp)));
		const float Rate = Wanted > Move->MaxWalkSpeed ? 420.0f : ((bGuardUp || bAiming) ? 4000.0f : 700.0f);
		Move->MaxWalkSpeed = FMath::FInterpConstantTo(Move->MaxWalkSpeed, Wanted, DeltaSeconds, Rate);
	}
	Move->MaxAcceleration = CVarACAccel.GetValueOnGameThread();
	Move->BrakingDecelerationWalking = CVarACBrake.GetValueOnGameThread();
	Move->RotationRate = FRotator(0, CVarACTurnRate.GetValueOnGameThread(), 0);
	Move->bOrientRotationToMovement = !(bAiming || bForceAim) && !bFeetOnly;
	Move->bUseControllerDesiredRotation = (bAiming || bForceAim) && !bFeetOnly;

	if (bFacesThreat && bFight)
	{
		// The guard looks at whoever is coming: the attacker if there is one, else the nearest.
		const AActor* Threat = Combat ? Combat->GetAttacker() : nullptr;
		if (!Threat)
		{
			Threat = FindTarget(700.0f, 180.0f);
		}
		if (Threat)
		{
			const FRotator Wanted(0, (Threat->GetActorLocation() - GetActorLocation()).GetSafeNormal2D().Rotation().Yaw, 0);
			SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Wanted, DeltaSeconds, 540.0f));
		}
	}

	if (!bAiming && Controller && T - LastFireStamp < 0.4 && Mode == EACPlayerMode::Free)
	{
		// Fired from the hip: the body comes round to the shot, quickly, not in one frame.
		SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), FRotator(0, Controller->GetControlRotation().Yaw, 0), DeltaSeconds, 900.0f));
	}

	if (!MoveInput.IsNearlyZero())
	{
		LastMoveInput = MoveInput;
		LastMoveStamp = T;
	}
	if (bCanMove && Controller && !MoveInput.IsNearlyZero())
	{
		const FRotator Yaw(0, Controller->GetControlRotation().Yaw, 0);
		AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), MoveInput.Y);
		AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), MoveInput.X);
	}
	MoveInput = FVector2D::ZeroVector;

	// The camera comes in over the shoulder when the gun is up.
	AimBlend = FMath::FInterpTo(AimBlend, (bAiming || bForceAim) ? 1.0f : 0.0f, static_cast<float>(FApp::GetDeltaTime()), CVarACAimBlend.GetValueOnGameThread());   // not slowed with a held frame
	// A1: the arm, side, lift, lens and lag are his to set (ac.CamArm, ac.CamSide, ac.CamLift, ac.Lens, ac.CamLag).
	// In a fight the aim is a lean in, not a blinker (his word, Nov 15 night: "aiming in effectively removes half your
	// vision"): the camera stays back and goes wide of him, so both of them and the room stay in the picture. The
	// exhibits and the story's forced aims keep the close one.
	const bool bFightAim = Agency == EACAgency::Fight && !bForceAim && CVarACFightAimArm.GetValueOnGameThread() > 1.0f;
	const float AimArmNow = bFightAim ? CVarACFightAimArm.GetValueOnGameThread() : CVarACAimArm.GetValueOnGameThread();
	const float AimSideNow = bFightAim ? CVarACFightAimSide.GetValueOnGameThread() : CVarACAimSide.GetValueOnGameThread();
	const float AimLensNow = bFightAim ? CVarACFightAimLens.GetValueOnGameThread() : CVarACAimLens.GetValueOnGameThread();
	Boom->TargetArmLength = FMath::Lerp(CVarACCamArm.GetValueOnGameThread(), AimArmNow, FMath::SmoothStep(0.0f, 1.0f, AimBlend));
	Boom->SocketOffset.Y = FMath::Lerp(CVarACCamSide.GetValueOnGameThread(), AimSideNow, FMath::SmoothStep(0.0f, 1.0f, AimBlend));
	Boom->SocketOffset.Z = CVarACCamLift.GetValueOnGameThread();
	Boom->CameraLagSpeed = CVarACCamLag.GetValueOnGameThread();
	Boom->ProbeSize = CVarACCamProbe.GetValueOnGameThread();
	Boom->bEnableCameraLag = Boom->CameraLagSpeed > 0.0f;
	{
		// C2: the punch-in (snapped in at the hit, eased out) and the run's widening, on top of the walking or aiming lens
		const float LensDelta = static_cast<float>(FApp::GetDeltaTime());
		PunchAmount = FMath::Max(0.0f, PunchAmount - LensDelta / 0.35f);
		RunWidenBlend = FMath::FInterpTo(RunWidenBlend, IsSprinting() && AimBlend < 0.5f ? 1.0f : 0.0f, LensDelta, 4.0f);
		const float Punched = CVarACPunch.GetValueOnGameThread() * FMath::SmoothStep(0.0f, 1.0f, PunchAmount);
		Camera->SetFieldOfView(FMath::Lerp(CVarACLens.GetValueOnGameThread(), AimLensNow, FMath::SmoothStep(0.0f, 1.0f, AimBlend))
			+ CVarACRunWiden.GetValueOnGameThread() * RunWidenBlend - Punched);
	}
	// C3: with the gun up, the picture focuses on what the sight is on (the exhibit's shot over his shoulder on its target),
	// the rest a little soft; walking, everything sharp
	{
		static IConsoleVariable* FocusStop = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.Focus"));
		const float Stop = FocusStop ? FocusStop->GetFloat() : 0.0f;
		const float Weight = bForceAim ? 1.0f : FMath::SmoothStep(0.0f, 1.0f, AimBlend);
		if (Stop > 0.0f && Weight > 0.01f)
		{
			const FVector From = Camera->GetComponentLocation();
			const FVector To = From + Camera->GetForwardVector() * 6000.0f;
			FHitResult Sight;
			FCollisionQueryParams Ignore(SCENE_QUERY_STAT(ACFocus), false, this);
			const float Distance = GetWorld()->LineTraceSingleByChannel(Sight, From, To, ECC_Visibility, Ignore) ? Sight.Distance : 3000.0f;
			Camera->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = true;
			Camera->PostProcessSettings.DepthOfFieldFocalDistance = FMath::Max(Distance, 60.0f);
			Camera->PostProcessSettings.bOverride_DepthOfFieldFstop = true;
			Camera->PostProcessSettings.DepthOfFieldFstop = Stop * 1.6f;   // a working camera: softer than a composed shot's
			Camera->PostProcessBlendWeight = Weight;
		}
		else
		{
			Camera->PostProcessBlendWeight = 0.0f;
		}
	}
	// C2: an attacker who commits a blow outside the middle of the picture is brought in, gently and only while he leaves
	// the mouse alone (his own turn always wins: "the player keeps the camera", Nov 12)
	if (Agency == EACAgency::Fight && !bForceAim && !bAiming && Controller && CVarACCamAssist.GetValueOnGameThread() > 0.0f
		&& FPlatformTime::Seconds() - LookInputReal > 0.6)
	{
		const AACEnemy* Threat = nullptr;
		double Nearest = TNumericLimits<double>::Max();
		for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
		{
			const double Gap = FVector::DistSquared(It->GetActorLocation(), GetActorLocation());
			if (It->IsTelling() && !It->IsHidden() && Gap < Nearest && Gap > FMath::Square(150.0))   // close in, she circles: no chasing
			{
				Nearest = Gap;
				Threat = *It;
			}
		}
		if (Threat)
		{
			const FRotator View = Controller->GetControlRotation();
			const float Off = FRotator::NormalizeAxis((Threat->GetActorLocation() - GetActorLocation()).Rotation().Yaw - View.Yaw);
			if (FMath::Abs(Off) > 26.0f)
			{
				// game time, so a held frame or a slow beat holds the turn too (in real time it whipped round 90 degrees
				// in a slowed test); a wind-up turns it some 25 degrees at most
				const float Step = FMath::Min(FMath::Abs(Off) - 20.0f, 45.0f * CVarACCamAssist.GetValueOnGameThread() * DeltaSeconds);
				Controller->SetControlRotation(View + FRotator(0.0f, Step * FMath::Sign(Off), 0.0f));
			}
		}
	}
	if (bForceAim)
	{
		// The court's exhibit (his note 2, Nov 14: "badly framed"): a composed shot from his shoulder, a long lens, the
		// camera a little higher and further back, his gun shoulder in the foreground, her at the crosshair.
		Boom->TargetArmLength = 165.0f;
		Boom->SocketOffset.Y = 58.0f;
		Boom->SocketOffset.Z = 34.0f;
		Camera->SetFieldOfView(38.0f);
	}

	// The camera kick: a jolt that dies in about a fifth of a second (real time, so a held frame holds it too).
	{
		const float RealDelta = static_cast<float>(FApp::GetDeltaTime());
		KickAmount = FMath::Max(0.0f, KickAmount - RealDelta * 6.0f);
		const float K = KickAmount * KickAmount;
		const double RealT = FPlatformTime::Seconds();
		// Idea 83: a hand-held night, a locked-off court. In the night his camera breathes a little (slow noise, a
		// fraction of a degree), more as he is hurt; the court's cameras are other cameras and stay still, and so does
		// the court's own exhibit shot over his shoulder. ac.Handheld 0: a tripod.
		static IConsoleVariable* Handheld = IConsoleManager::Get().RegisterConsoleVariable(TEXT("ac.Handheld"), 1.0f,
			TEXT("How much the night's camera breathes (idea 83): 1 a fraction of a degree, more when he is hurt; 0 a tripod."), ECVF_Default);
		const float Hold = bForceAim ? 0.0f : Handheld->GetFloat();
		const float Hurt = 1.0f + 1.5f * FMath::Clamp(1.0f - static_cast<float>(Health) / FMath::Max(1.0f, static_cast<float>(GetMaxHealth())), 0.0f, 1.0f);
		const float Breath = Hold * Hurt;
		Camera->SetRelativeRotation(FRotator(
			K * (KickDirection.X + 0.35f * FMath::Sin(RealT * 61.0)) + Breath * 0.22f * FMath::PerlinNoise1D(static_cast<float>(RealT) * 0.31f),
			K * (KickDirection.Y + 0.35f * FMath::Sin(RealT * 47.0 + 1.3)) + Breath * 0.30f * FMath::PerlinNoise1D(static_cast<float>(RealT) * 0.27f + 5.1f),
			K * 0.6f * FMath::Sin(RealT * 53.0 + 0.7) + Breath * 0.12f * FMath::PerlinNoise1D(static_cast<float>(RealT) * 0.23f + 11.3f)));
	}

	// With his back to a wall the arm has nowhere to go, and the back of his own head was half the picture
	// (Nov 12, once walls began to stop the camera). Closer than a metre he is not drawn for his own camera.
	// He still casts his shadow, and a story shot, which is another camera, still sees him.
	{
		const float Arm = FVector::Dist(Camera->GetComponentLocation(), Boom->GetComponentLocation());
		const bool bUnseen = GetMesh()->bOwnerNoSee;
		// Only when a wall has pushed the camera in (Nov 13, the human: "when I get hit I disappear for a second": a
		// shove toward the lagging camera brought it under a metre with no wall there).
		// Second try, same day, from frames of a hit in the bedroom: the camera sits pinned on the wall there, so the
		// wall test was always true and the shove still crossed the line. Now: never while he reels from a blow, and
		// otherwise only with the camera truly inside his head.
		const bool bReeling = Mode == EACPlayerMode::Stagger || Mode == EACPlayerMode::GuardHit || Now() - LastHitStamp < 1.2;
		const APlayerController* Viewer = Cast<APlayerController>(Controller);
		const bool bOwnView = Viewer && Viewer->GetViewTarget() == this;   // never hidden from a film camera's shot
		const bool bWanted = bOwnView && !bReeling && Boom->IsCollisionFixApplied() && (bUnseen ? Arm < 75.0f : Arm < 60.0f);
		if (bWanted != bUnseen)
		{
			TArray<USceneComponent*> Parts;
			GetMesh()->GetChildrenComponents(true, Parts);
			Parts.Add(GetMesh());
			for (USceneComponent* Part : Parts)
			{
				if (UPrimitiveComponent* Shape = Cast<UPrimitiveComponent>(Part))
				{
					Shape->bCastHiddenShadow = true;
					Shape->SetOwnerNoSee(bWanted);
				}
			}
		}
	}

	if (RecoilPitch > 0.0f && Controller)
	{
		const float Step = FMath::Min(RecoilPitch, 14.0f * DeltaSeconds);
		RecoilPitch -= Step;
		FRotator Rotation = Controller->GetControlRotation();
		Rotation.Pitch -= Step;
		Controller->SetControlRotation(Rotation);
	}
	MuzzleLight->SetIntensity(FMath::FInterpTo(MuzzleLight->Intensity, 0.0f, DeltaSeconds, 40.0f));

	// What the body shows. Clips (a blow, a hit, a step) play over this; the stance is what they return to.
	const float Speed = GetVelocity().Size2D();
	const bool bThreatened = bInCut || (Combat && Combat->GetAttacker()) || (bSwordOut && bFight);
	const EACPose Stance = bThreatened ? EACPose::Ready : EACPose::Idle;
	switch (Mode)
	{
	case EACPlayerMode::Dead: ShowPose(EACPose::Down); break;
	case EACPlayerMode::Stagger: ShowPose(EACPose::Reel); break;
	case EACPlayerMode::Deflect: ShowPose(ACLookFor(ParryKind).Deflect); break;
	case EACPlayerMode::Guard:
	case EACPlayerMode::GuardHit:
		if (Speed > 15.0f) { ShowStride(ACLookFor(ParryKind).Parry, 4, 12.0f, DeltaSeconds); }
		else { ShowPose(ACLookFor(ParryKind).Parry); }
		break;
	case EACPlayerMode::Attack: ShowPose(EACPose::Ready); break;
	case EACPlayerMode::Dodge: ShowStride(EACPose::Walk0, 8, 27.0f, DeltaSeconds); break;
	default:
		if (bAiming || bForceAim || bCarryAim)
		{
			if (Speed > 15.0f) { ShowStride(EACPose::Aim, 4, 12.0f, DeltaSeconds); }
			else { ShowPose(EACPose::Aim); }
		}
		else if (Speed > 20.0f)
		{
			// With the sword out he carries it ready while his feet walk; otherwise the whole body walks.
			ShowStride(bSwordOut && bFight ? EACPose::Ready : EACPose::Walk0, 8, bSprinting ? 27.0f : 18.0f, DeltaSeconds);
		}
		else
		{
			ShowPose(Stance);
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
		// (Footsteps now come from his feet, in Tick: these keys did not match the clip being played.)
	}
}

void AACPlayer::SetAgency(EACAgency NewAgency)
{
	Agency = NewAgency;
	if (Agency != EACAgency::Fight)
	{
		bAiming = false;
		bGuardHeld = false;
		if (Mode == EACPlayerMode::Guard || Mode == EACPlayerMode::GuardHit || Mode == EACPlayerMode::Attack || Mode == EACPlayerMode::Dodge || Mode == EACPlayerMode::Deflect)
		{
			SetMode(EACPlayerMode::Free);
		}
	}
	if (Agency == EACAgency::None)
	{
		++CasingGeneration;
		bSprinting = false;
		MoveInput = FVector2D::ZeroVector;
		GetCharacterMovement()->StopMovementImmediately();
	}
}

float AACPlayer::ParryWindow() const
{
	return CVarACParryWindow.GetValueOnGameThread() + AACGameMode::WindowBonusFor(this) + 0.035f * IncomingEase;
}

bool AACPlayer::IsSteady() const
{
	return Now() < SteadyUntil;
}

bool AACPlayer::IsSlipLive() const
{
	return Mode == EACPlayerMode::Dodge && Now() - ModeStamp <= DodgeSafeTo;
}

float AACPlayer::GetReload01() const
{
	return ReloadStamp < 0.0 ? 0.0f : FMath::Clamp(static_cast<float>(Now() - ReloadStamp) / FMath::Max(ReloadTime, 0.1f), 0.0f, 1.0f);
}

void AACPlayer::BeginReload()
{
	if (ReloadStamp >= 0.0 || Rounds >= MaxRounds)
	{
		return;
	}
	ReloadStamp = Now();
	bAiming = false;   // both hands are busy
	PlayPaced(TEXT("Reload"), 2.55f, ReloadTime, true);   // the clip's hands are back on the gun at 2.55 s: that moment is when the reload ends
	UACSoundBank::Play(this, TEXT("reload"), 0.8f, 1.0f, 0.03f);
}

void AACPlayer::InputReload()
{
	if (Agency == EACAgency::Fight && !bSwordOut && bGunAllowed && Mode != EACPlayerMode::Dead)
	{
		BeginReload();
	}
}

bool AACPlayer::IsParryLive() const
{
	return Mode == EACPlayerMode::Guard && Now() - ParryPressStamp <= ParryWindow() + 0.02;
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
	// A8 (his second play: "Clyde turnable by mouse in the exhibit"): an exhibit is the court's footage; his aim is held on
	// its target, and the mouse no longer turns him (it was "an exhibit: he may look, not walk")
	// His play, Nov 15 evening: "don't take my camera control away when Vee ambushes": with his feet held (the washstand,
	// the push) the camera is still his while the picture is his own camera; only an exhibit or a film shot holds it.
	const APlayerController* Viewer = Cast<APlayerController>(Controller);
	if (Agency == EACAgency::None && (bForceAim || !Viewer || Viewer->GetViewTarget() != this))
	{
		return;
	}
	if (!Degrees.IsNearlyZero())
	{
		LookInputReal = FPlatformTime::Seconds();   // C2: his own turn wins over the camera's help
	}
	AddControllerYawInput(Degrees.X);
	AddControllerPitchInput(Degrees.Y);
}

void AACPlayer::InputSprint(bool bDown)
{
	bSprinting = bDown;
	// In a fight a press of the run key is a step first (his word, Nov 15 night: "the movement is ehn"; the knife's
	// fights had no step at all, only the pistol-only test tool did): the way he is heading, or away from whoever is
	// nearest. A blow that comes in its first quarter second finds air, the frame holds, and his next shot is steady.
	// Held on, the key is the run as before. ac.FightStep 0: no step.
	if (bDown && Agency == EACAgency::Fight && CVarACFightStep.GetValueOnGameThread() != 0)
	{
		InputDodge();
	}
}

void AACPlayer::Kick(float Strength)
{
	const float Scaled = Strength * CVarACKick.GetValueOnGameThread();
	if (Scaled <= 0.0f)
	{
		return;
	}
	// Degrees at full strength: a short upward jolt with a little to one side, never the same twice.
	KickAmount = FMath::Min(1.6f, KickAmount + Scaled * 0.8f);
	KickDirection = FVector2D(1.1f, FMath::FRandRange(-0.8f, 0.8f));
	if (APlayerController* Hands = Cast<APlayerController>(Controller))
	{
		// C2: the pad feels what the camera does (nothing on a keyboard)
		Hands->PlayDynamicForceFeedback(FMath::Clamp(Scaled * 0.55f, 0.0f, 1.0f), 0.10f + 0.08f * FMath::Min(Scaled, 1.5f), true, true, true, true);
	}
}

void AACPlayer::RaiseGuard()
{
	// The first moments of a guard stop a blow dead and throw it off. One press buys them once, counted from
	// when the button went down (so a press made mid-step or mid-blow is not cheated of them). If they meet
	// nothing, no press buys them again for a short while: hammering on the guard gets a guard and no more.
	if (bFreshPress)
	{
		bFreshPress = false;
		if (GuardPressStamp >= ParryLockUntil)
		{
			ParryPressStamp = GuardPressStamp;
			bParryOpen = true;
		}
	}
	ParryKind = EACAttackKind::Cut;
	if (const UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		if (const AACEnemy* Attacker = Cast<AACEnemy>(Combat->GetAttacker()))
		{
			ParryKind = Attacker->GetAttackKind();   // the guard he raises is the one that answers what is coming
		}
	}
	if (Mode != EACPlayerMode::Guard)
	{
		UACSoundBank::Play(this, TEXT("guard"), 0.45f, 1.0f, 0.06f);   // the knife comes up (the press is heard, not only seen)
	}
	SetMode(EACPlayerMode::Guard);
}

void AACPlayer::InputSecondary(bool bDown)
{
	if (Agency != EACAgency::Fight)
	{
		bGuardHeld = false;
		bAiming = false;
		return;
	}
	if (GetTool() == EACTool::Pistol)
	{
		bGuardHeld = false;
		bAiming = bDown && Mode != EACPlayerMode::Dead && ReloadStamp < 0.0;
		return;
	}
	bGuardHeld = bDown;
	if (!bDown)
	{
		return;   // the guard comes down in Tick, once it has been up long enough
	}
	GuardPressStamp = Now();
	bFreshPress = true;
	// A tap is as good as a hold: the knife stays up for the whole of the moments the press bought. Before Nov 13
	// it dropped 0.12 s after release, so a tap failed where a hold parried (the fight audit, A0).
	GuardTapUntil = FMath::Max(GuardTapUntil, GuardPressStamp + ParryWindow() + 0.02);
	if (Mode == EACPlayerMode::Free || Mode == EACPlayerMode::Guard || Mode == EACPlayerMode::Deflect || (Mode == EACPlayerMode::Attack && bMoveLanded))
	{
		RaiseGuard();
	}
	else if ((Mode == EACPlayerMode::Dead || Mode == EACPlayerMode::Stagger) && Now() - LastHitStamp < 0.35)
	{
		// Raised just after being hit: tell the player how late it was.
		LastParryLead = -static_cast<float>(Now() - LastHitStamp);
		LastParryStamp = FPlatformTime::Seconds();
		bLastParryGood = false;
	}
	// In any other state the press is remembered (GuardPressStamp) and the guard goes up when he comes free.
}

void AACPlayer::InputParry()
{
	ParryInputReal = FPlatformTime::Seconds();
	// A test hand answering a tell: the timed defence of whatever he holds. With the pistol that is his feet.
	if (Agency != EACAgency::Fight)
	{
		return;
	}
	if (GetTool() == EACTool::Pistol)
	{
		InputDodge();
		return;
	}
	GuardTapUntil = Now() + GuardTap;
	InputSecondary(true);
	bGuardHeld = false;
}

void AACPlayer::InputAimHold(bool bDown)
{
	if (Agency != EACAgency::Fight || bSwordOut)
	{
		bAiming = false;
		return;
	}
	bAiming = bDown && Mode != EACPlayerMode::Dead && ReloadStamp < 0.0;
}

void AACPlayer::InputGuard(bool bDown)
{
	if (GetTool() == EACTool::Pistol)
	{
		// the pistol-only tool (ac.Tool p) has no knife: Space steps aside as before
		if (bDown)
		{
			InputDodge();
		}
		return;
	}
	InputSecondary(bDown);
}

void AACPlayer::InputAim(bool bDown)
{
	bAiming = bDown && Mode != EACPlayerMode::Dead && Agency == EACAgency::Fight && GetTool() == EACTool::Pistol && ReloadStamp < 0.0;
}

void AACPlayer::InputFire()
{
	if (Agency == EACAgency::Fight && Mode != EACPlayerMode::Dead)
	{
		FirePressStamp = Now();
		if (Fire())
		{
			FirePressStamp = -100.0;
		}
	}
}

void AACPlayer::InputPrimary()
{
	PrimaryRealStamp = FPlatformTime::Seconds();
	if (Agency != EACAgency::Fight || Mode == EACPlayerMode::Dead)
	{
		return;
	}
	PrimaryStamp = Now();
	if (!bSwordOut && GFinishing && Mode == EACPlayerMode::Attack)
	{
		return;   // mid-blow with the knife: the press chains the next one (Tick reads PrimaryStamp); no shot is kept for after
	}
	// The knife's job (his word, Nov 15 night: "there's knife? ... the tools and the fight don't complement each other").
	// Shots and parries wear a guard down; when it breaks and he is near, the same button drives the knife in: a quick
	// lunge that counts for much, and pressed again it runs on into a second and a third blow while she reels. Further
	// off, or on someone he will not hurt, the button is the pistol as always.
	const float FinishReach = CVarACFinishReach.GetValueOnGameThread();
	if (!bSwordOut && FinishReach > 0.0f && bGunAllowed && (Mode == EACPlayerMode::Free || Mode == EACPlayerMode::Guard || Mode == EACPlayerMode::Deflect))
	{
		AACEnemy* Broken = nullptr;
		float Near = FinishReach;
		for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
		{
			const float Gap = FVector::Dist2D(It->GetActorLocation(), GetActorLocation());
			if (!It->IsDormant() && It->IsBroken() && !It->IsSpent() && !It->bImmuneToShots && Gap < Near)   // (Axon too, on the roof: one system)
			{
				Broken = *It;
				Near = Gap;
			}
		}
		if (Broken)
		{
			GFinishing = true;
			bAiming = false;
			Hold(EACHeld::KnifeForward, EACHeld::None);   // the knife to his right hand, the pistol under his coat
			bHolstered = true;
			const FVector To = (Broken->GetActorLocation() - GetActorLocation()) * FVector(1, 1, 0);
			SetActorRotation(FRotator(0.0f, To.Rotation().Yaw, 0.0f));
			DeflectedStamp = Now();   // as the answer to a blow thrown off: the quick cut
			BeginMove(0);
			// (his play of it, 23:10: the knife into her "is great fun, but animated horribly": it was the sword's riposte cut
			// squeezed to a quarter second; the thrust is the nearest thing he has to a knife going in, given a little longer)
			MoveToLand = 0.30f;
			PlayBlow(TEXT("Atk_Thrust"), 0.72f, MoveToLand);
			MoveTarget = Broken;
			MoveStep = To.GetSafeNormal() * FMath::Clamp(To.Size() - 112.0f, 0.0f, 260.0f);   // the lunge: up to two and a half metres
			UACSoundBank::Play(this, TEXT("knife_draw"), 0.2f, 1.2f, 0.04f);
			return;
		}
	}
	if (!bSwordOut)
	{
		// The right hand has the pistol. Where the scene lets him use it, it fires where the player looks;
		// where it does not (his wife, phase one), he will not. A press made while he cannot (staggered, mid-step,
		// between shots) is kept a moment and obeyed when he can: the button is never silently dead.
		FirePressStamp = PrimaryStamp;
		if (Fire())
		{
			FirePressStamp = -100.0;
		}
		return;
	}
	if (Mode == EACPlayerMode::Free || Mode == EACPlayerMode::Guard || Mode == EACPlayerMode::Deflect)
	{
		BeginMove(0);
	}
	// Mid-blow the press chains (Tick reads PrimaryStamp); staggered, struck on the guard or mid-step it is kept a
	// moment and obeyed when he comes free.
}

void AACPlayer::BeginMove(int32 Index)
{
	const double T = Now();
	MoveIndex = FMath::Clamp(Index, 0, ChainCount - 1);
	const FACMove& Blow = Chain[MoveIndex];
	bMoveLanded = false;
	bMoveSwung = false;
	// A cut that follows a blow just thrown off finds her open: it comes quicker and counts double.
	bRiposte = MoveIndex == 0 && T - DeflectedStamp < RiposteOpen;
	MoveToLand = bRiposte ? FMath::Min(Blow.ToLand, 0.24f) : Blow.ToLand;

	AACEnemy* Target = FindTarget(430.0f, 75.0f);
	MoveTarget = Target;
	if (Target)
	{
		const FVector To = Target->GetActorLocation() - GetActorLocation();
		MoveStep = To.GetSafeNormal2D() * FMath::Clamp(To.Size2D() - (Blow.Reach - 30.0f), 0.0f, Blow.StepMax);
	}
	else
	{
		// Nobody there: he cuts where he is heading.
		const FVector Wish = WishDirection();
		if (!Wish.IsNearlyZero())
		{
			SetActorRotation(FRotator(0, Wish.Rotation().Yaw, 0));
		}
		MoveStep = GetActorForwardVector() * 40.0f;
	}
	if (!PlayBlow(Blow.Clip, Blow.LandInClip, MoveToLand))
	{
		PlayBlow(TEXT("Atk_Riposte"), 0.52f, MoveToLand);
	}
	Grunt(TEXT("effort"), 0.55f, Blow.bCrush ? 0.7f : 0.2f);
	PrimaryStamp = -100.0;   // this press is spent; the next one chains
	SetMode(EACPlayerMode::Attack);
	MoveIndex = FMath::Clamp(Index, 0, ChainCount - 1);   // SetMode clears it for every mode but this one; keep it plain
}

void AACPlayer::LandMove()
{
	bMoveLanded = true;
	if (MoveIndex < 0 || MoveIndex >= ChainCount)
	{
		return;
	}
	const FACMove& Blow = Chain[MoveIndex];
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
	{
		AACEnemy* Enemy = *It;
		if (Enemy->IsDormant() || Enemy->IsDown())
		{
			continue;
		}
		const FVector To = Enemy->GetActorLocation() - GetActorLocation();
		if (To.Size2D() > Blow.Reach + 12.0f || FMath::Abs(To.Z) > 150.0f)
		{
			continue;
		}
		if (FVector::DotProduct(GetActorForwardVector(), To.GetSafeNormal2D()) < 0.42f)
		{
			continue;   // the blade covers about sixty-five degrees either side of where he faces
		}
		const bool bFinish = GFinishing && MoveIndex == 0 && Enemy->IsBroken();
		const float Scale = bFinish ? FMath::Max(CVarACFinishDamage.GetValueOnGameThread(), 1.0f) : (bRiposte ? 2.0f : 1.0f);
		const EACAttackResult Result = Enemy->TakeBlow(this, Blow.Damage * Scale, Blow.Posture * Scale, Blow.bCrush);
		if (Result == EACAttackResult::Hit)
		{
			++LandedTotal;
			if (Combat)
			{
				Combat->Hitstop(Blow.bCrush || bRiposte ? 0.09f : 0.05f);
			}
			Kick(Blow.bCrush || bRiposte ? 1.6f : 1.0f);
			if (bFinish)
			{
				PunchAmount = 1.0f;   // the lens punches in on it, and the frame holds a breath
				if (Combat)
				{
					Combat->SlowBeat(0.35f, 0.3f);
				}
			}
		}
		else if (Result == EACAttackResult::Blocked && Combat)
		{
			Combat->Clash(Enemy->RightItemPoint(52.0f), false, UACCombatSubsystem::ThrownOff(GetActorLocation(), Enemy->GetActorLocation()));
			Combat->Hitstop(0.03f);
			Kick(0.5f);
		}
	}
}

void AACPlayer::InputDodge()
{
	if (Agency != EACAgency::Fight)
	{
		return;
	}
	const double T = Now();
	const bool bCan = Mode == EACPlayerMode::Free || Mode == EACPlayerMode::Guard || Mode == EACPlayerMode::Deflect
		|| (Mode == EACPlayerMode::Attack && bMoveLanded);
	if (!bCan || T - DodgeStamp < DodgeAgain)
	{
		return;
	}
	FVector Direction = WishDirection();
	if (Direction.IsNearlyZero())
	{
		// Nowhere asked for: away from whoever is nearest, or straight back.
		const AACEnemy* Near = FindTarget(700.0f, 180.0f);
		Direction = Near ? (GetActorLocation() - Near->GetActorLocation()).GetSafeNormal2D() : -GetActorForwardVector();
	}
	DodgeDirection = Direction;
	DodgeStamp = T;
	SetMode(EACPlayerMode::Dodge);
	// A body with step clips uses the one that goes that way; without them its feet do what feet do at that speed.
	const FVector Local = GetActorTransform().InverseTransformVectorNoScale(Direction);
	const TCHAR* Clip = FMath::Abs(Local.X) >= FMath::Abs(Local.Y) ? (Local.X >= 0.0f ? TEXT("Dodge_F") : TEXT("Dodge_B")) : (Local.Y >= 0.0f ? TEXT("Dodge_R") : TEXT("Dodge_L"));
	// The side clips are a lean out of the line and back (clear at 0.42 s of 1.4): the lean is brought forward to
	// the moment that matters, a seventh of a second after the press. The back step is 0.87 s long.
	if (!PlayPaced(Clip, Clip[6] == TEXT('B') ? 0.30f : 0.42f, 0.14f, false, 0.05f, 0.2f))
	{
		PlayClip(Clip, 0.05f, 0.18f);
	}
	ACFoley::Step(this, 0.6f, 0.86f, 0.05f);
	UACSoundBank::Play(this, TEXT("cloth"), 0.6f, 1.0f, 0.06f);
	Grunt(TEXT("dodge"), 0.55f, 0.3f);
}

bool AACPlayer::Fire()
{
	// Returns false only when he is busy (mid-step, struck, between shots): the press is then kept and retried.
	if (!bGunAllowed)
	{
		RefuseStamp = FPlatformTime::Seconds();
		return true;
	}
	const UACCombatSubsystem* Cut = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	const double T = Now();
	if (bHolstered && GetHeldRight() == EACHeld::None)
	{
		Hold(EACHeld::Pistol, GetHeldLeft());   // drawn on the press: a shot from the hip
		bHolstered = false;
		LastWantGun = T;
	}
	if (!Controller || (Cut && Cut->IsInCut()))
	{
		return true;
	}
	if ((T - LastFireStamp < FMath::Max(CVarACFireInterval.GetValueOnGameThread(), 0.08f) && T >= SteadyUntil) || ReloadStamp >= 0.0)
	{
		return false;
	}
	const bool bSteady = T < SteadyUntil;
	if (Mode == EACPlayerMode::Dodge && bSteady)
	{
		SetMode(EACPlayerMode::Free);   // the blow has passed: he answers out of the step itself
	}
	// The knife up does not stop the pistol (A0): he fires with the guard held. Struck, mid-step or mid-blow he waits.
	if (Mode == EACPlayerMode::GuardHit || Mode == EACPlayerMode::Dodge || Mode == EACPlayerMode::Attack || Mode == EACPlayerMode::Stagger)
	{
		return false;
	}
	if (Rounds <= 0)
	{
		// After the busy check: a click with the knife up used to start a reload he had not asked for.
		UACSoundBank::Play(this, TEXT("dry"), 0.7f, 1.0f, 0.03f);
		BeginReload();
		return true;
	}
	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector Dir = ViewRotation.Vector();
	const FVector End = ViewLocation + Dir * 12000.0f;
	// The camera stands 3 m behind him and low furniture does not stop it: a trace from the camera could find the
	// bed behind his back and send the bullet backwards. The aim point is the camera's: the same line, begun
	// where it passes him.
	const FVector Start = ViewLocation + Dir * FMath::Max(0.0f, static_cast<float>(FVector::DotProduct(GetActorLocation() - ViewLocation, Dir)));
	FCollisionQueryParams Query(SCENE_QUERY_STAT(ACShot), false, this);
	FHitResult Aim;
	FVector AimPoint = GetWorld()->LineTraceSingleByChannel(Aim, Start, End, ECC_Visibility, Query) ? Aim.ImpactPoint : End;
	// The bullet itself leaves the muzzle for that point (A0): what stands between the gun and the point is hit.
	const FVector Muzzle = RightItemPoint(4.9f, 17.0f);
	// An aim point beside or behind the muzzle (someone at arm's length on the camera's line) would send the bullet off
	// at an angle (seen twice by the human, Nov 13): then it flies from the muzzle along the crosshair's own direction.
	FVector Flight = (AimPoint - Muzzle).GetSafeNormal();
	if (FVector::DotProduct(AimPoint - Muzzle, Dir) < 60.0f || FVector::DotProduct(Flight, Dir) < 0.85f)
	{
		Flight = Dir;
		AimPoint = Muzzle + Dir * 12000.0f;
	}
	FHitResult Hit;
	bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Muzzle, AimPoint + Flight * 30.0f, ECC_Visibility, Query);
	// His note 15 (Nov 14): shots did not go where he aimed, worst with Vee in his face. Close in, the point the
	// crosshair is on lies beside or behind the muzzle, and the bullet flew parallel to the camera's line half a
	// metre to the side of her. When the crosshair is on someone within six metres, that is who the shot finds.
	if (const AACEnemy* Marked = Aim.bBlockingHit ? Cast<AACEnemy>(Aim.GetActor()) : nullptr)
	{
		if (FVector::Dist(Aim.ImpactPoint, Muzzle) < 600.0f)
		{
			Hit = Aim;
			bHit = true;
		}
	}
	if (const AACEnemy* Spared = bHit ? Cast<AACEnemy>(Hit.GetActor()) : nullptr)
	{
		if (Spared->bImmuneToShots)
		{
			RefuseStamp = FPlatformTime::Seconds();   // the pistol is on someone he will not shoot: he does not
			return true;
		}
	}
	LastFireStamp = T;
	FireRealStamp = FPlatformTime::Seconds();
	--Rounds;
	ShotStamp = FPlatformTime::Seconds();
	UACSoundBank::Play(this, TEXT("pistol"), 0.9f, 1.0f, 0.03f);
	PlayClip(TEXT("Pistol_Fire"), 0.04f, 0.2f, false, true);
	KickRecoil(1.0f);   // the shot is seen in his arm (his note 26)
	{
		// The spent shell finds the floor a moment later.
		FTimerHandle Shell;
		const uint32 Generation = CasingGeneration;
		GetWorldTimerManager().SetTimer(Shell, FTimerDelegate::CreateWeakLambda(this, [this, Generation]()
		{
			if (Generation == CasingGeneration)
			{
				ACFoley::Casing(this, 0.32f);
			}
		}), 0.42f, false);
	}

	const FVector Target = bHit ? Hit.ImpactPoint : AimPoint;
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->Tracer(Muzzle, Target);
	}
	if (bHit)
	{
		if (AACEnemy* Enemy = Cast<AACEnemy>(Hit.GetActor()))
		{
			Enemy->TakeShot(bSteady ? GunDamage * 2.0f : GunDamage, Target, (Target - Muzzle).GetSafeNormal());
			HitConfirmRealStamp = FPlatformTime::Seconds();
			if (UACCombatSubsystem* Landed = GetWorld()->GetSubsystem<UACCombatSubsystem>())
			{
				Landed->Hitstop(bSteady ? 0.08f : 0.045f);   // A1: his own bullet landing is felt too
			}
			Kick(bSteady ? 1.1f : 0.7f);
		}
		else
		{
			// A miss finds the room: a wall, a wardrobe, a chimney. Heard, so a miss is not mistaken for nothing.
			UACSoundBank::Play(this, TEXT("thud_wood"), 0.5f, 1.1f, 0.1f);
			RoomTakesShot(Hit);
		}
	}
	SteadyUntil = -100.0;   // one steady shot for one blow slipped
	const float KickPitch = bSteady ? 0.8f : 2.4f;
	FRotator Rotation = Controller->GetControlRotation();
	Rotation.Pitch += KickPitch;
	Controller->SetControlRotation(Rotation);
	RecoilPitch += KickPitch;
	Kick(0.3f);
	MuzzleLight->SetIntensity(7000.0f);   // was 90000: a white-out of his whole body for a frame (close-up, Nov 14)
	return true;
}

EACAttackResult AACPlayer::ReceiveAttack(AACEnemy* From, const FACAttack& Attack, bool bLastOfString)
{
	// Only in a fight does a blow land: while the film holds him (the draw, a card) he has no way to answer it.
	// Before Nov 13 a string still running into "He raises it." could kill him there, and the retake that followed
	// left her dormant, so the third phase never ended (found by a review of the code, not yet seen in play).
	if (Mode == EACPlayerMode::Dead || Agency != EACAgency::Fight)
	{
		return EACAttackResult::Missed;
	}
	const double T = Now();
	const float AutoLead = CVarACAutoParry.GetValueOnGameThread();
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	const bool bShot = Attack.Kind == EACAttackKind::Shot;

	// A step taken in time: the blow passes where he was.
	if (AutoLead < 0.0f && Mode == EACPlayerMode::Dodge && T - ModeStamp >= DodgeSafeFrom && T - ModeStamp <= DodgeSafeTo)
	{
		++DodgedTotal;
		LastParryStamp = FPlatformTime::Seconds();
		LastParryLead = static_cast<float>(T - ModeStamp);
		bLastParryGood = true;
		bLastParryPerfect = false;
		if (bMeterEnabled)
		{
			Meter = FMath::Min(1.0f, Meter + 0.08f);
		}
		// The frame holds on it (the game slows; his hands do not), and what he does next he does steadily: a
		// shot fired before the frame lets go cannot miss its mark by his own hand and counts double.
		if (Combat)
		{
			Combat->SlowBeat(0.55f, 0.3f);
		}
		SteadyUntil = T + 0.50;      // game seconds: the held frame and a little after
		LastFireStamp = -100.0;      // the pistol is ready now
		UACSoundBank::Play(this, TEXT("swing"), 0.5f, 1.5f, 0.04f);   // the air where he was
		return EACAttackResult::Missed;
	}

	if (AutoLead >= 0.0f && Mode != EACPlayerMode::Stagger)
	{
		ParryPressStamp = T - AutoLead;   // the test hand: the guard goes up that long before every blow
		if (Mode == EACPlayerMode::Attack)
		{
			StopClip(0.1f);
		}
		MoveIndex = -1;
		Mode = EACPlayerMode::Guard;
	}
	const float Lead = static_cast<float>(T - ParryPressStamp);
	// A guard that is simply held covers the front: a blow from behind it lands. A guard raised on time turns
	// into the blow wherever it comes from (two people are attacking him in the bedroom, from two sides).
	const bool bFront = !From || AutoLead >= 0.0f
		|| FVector::DotProduct(GetActorForwardVector(), (From->GetActorLocation() - GetActorLocation()).GetSafeNormal2D()) > 0.17f;

	if (Mode == EACPlayerMode::Guard && Lead <= ParryWindow() + 0.02f)
	{
		LastParryLead = Lead;
		LastParryStamp = FPlatformTime::Seconds();
		bLastParryGood = true;
		++ParriedTotal;
		bLastParryPerfect = Lead <= 0.075f && AutoLead < 0.0f;
		ParryKind = Attack.Kind;
		DeflectedStamp = T;
		ParryPressStamp = -100.0;   // a blow thrown off: the next press buys its moments at once
		bParryOpen = false;
		ParryLockUntil = 0.0;
		GuardWear = FMath::Max(0.0f, GuardWear - 0.2f);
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
		if (From && bShot && (bSwordOut || bLastParryPerfect || From->bRoofRules))   // on the roof every bullet he meets goes back (the beat's own name: "his brother's bullets, sent back")
		{
			// (R3, Nov 14: it asked for the old sword, so on the roof nothing was ever sent back.) A bullet cut in its last
			// moment with the knife goes back down its line, as one met with the drawn blade always did.
			UACSoundBank::Play(this, TEXT("ricochet"), 0.9f, 0.85f, 0.05f);
			// A bullet met with the drawn blade goes back where it came from. (A blade thrown off is answered
			// by the player's own hand, or not at all.)
			From->TakeRiposte(2.0f);
			if (Combat)
			{
				Combat->Tracer(GetActorLocation() + GetActorForwardVector() * 42.0f + FVector(0, 0, 44.0f), From->GetActorLocation() + FVector(0, 0, 30.0f));
			}
		}
		// Whatever he knocks away, a bullet or her blade, the shot he answers with is steady. On a bullet the frame
		// holds as well.
		SteadyUntil = T + (bShot ? 0.50 : 0.75);
		LastFireStamp = -100.0;
		if (bShot || bLastParryPerfect)
		{
			PunchAmount = 1.0f;   // C2: the lens punches in on the moment the game is about
		}
		// Not the same answer every time (Nov 13, the human: "need varying parrying animations"): a heavy or last blow
		// drives the guard back; others are thrown off with the knife, caught at a different point of the move.
		if (!((Attack.bHeavy || bLastOfString) && PlayClip(TEXT("Guard_Hit"), 0.03f, 0.2f, false, true)))
		{
			PlayClip(TEXT("Deflect_Knife"), 0.03f, 0.2f, false, true, FMath::FRandRange(0.0f, 0.08f));
		}
		if (bShot && Combat)
		{
			Combat->SlowBeat(0.5f, 0.3f);
		}
		if (Combat)
		{
			Combat->BeginExchange(this, From);
			Combat->Hitstop(bShot ? 0.04f : (bLastOfString ? CVarACHitstopFinal.GetValueOnGameThread() : CVarACHitstop.GetValueOnGameThread()));
			Kick(bLastOfString ? 1.2f : 0.8f);
			if (bLastOfString)
			{
				Combat->EndExchange(CVarACCutTail.GetValueOnGameThread());
			}
		}
		return EACAttackResult::Parried;
	}

	if (IsGuarding() && bFront && !bShot)
	{
		// The guard was simply up: the blade stops on it, he gives ground, and the guard wears.
		++BlockedTotal;
		LastParryLead = Lead < 1.5f ? Lead : -100.0f;   // the readout says how much too early the guard went up
		LastParryStamp = FPlatformTime::Seconds();
		bLastParryGood = false;
		ParryKind = Attack.Kind;
		GuardWear += Attack.bHeavy ? 0.5f : 0.26f;
		if (From)
		{
			Shove(GetActorLocation() - From->GetActorLocation(), Attack.bHeavy ? 520.0f : 320.0f);
		}
		if (bMeterEnabled)
		{
			Meter = FMath::Min(1.0f, Meter + 0.04f);
		}
		if (GuardWear >= 1.0f)
		{
			// It gives way: he is thrown open, unhurt, with her next blow already coming.
			GuardWear = 0.35f;
			bGuardHeld = false;
			SetMode(EACPlayerMode::Stagger);
			UACSoundBank::Play(this, TEXT("hit"), 0.7f, 0.8f, 0.05f);
		}
		else
		{
			SetMode(EACPlayerMode::GuardHit);
		}
		if (Combat)
		{
			Combat->Hitstop(0.035f);
			Kick(0.6f);
		}
		return EACAttackResult::Blocked;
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
	LastStruckKind = Attack.Kind;
	bLastStruckByShot = Attack.Kind == EACAttackKind::Shot;
	bLastStruckBehind = From && FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), (From->GetActorLocation() - GetActorLocation()).GetSafeNormal2D()) < -0.35f;
	LastHitStamp = T;
	HitRealStamp = FPlatformTime::Seconds();
	InvulnerableUntil = T + MercyTime;
	SetMode(EACPlayerMode::Stagger);
	UACSoundBank::Play(this, TEXT("hit"), 1.0f, 1.0f, 0.05f);
	Grunt(TEXT("hurt"), 0.8f, 0.7f);
	if (From)
	{
		Shove(GetActorLocation() - From->GetActorLocation(), Attack.bHeavy ? 760.0f : 520.0f);
	}
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->Hitstop(0.06f);
		Kick(1.4f);
		// A blow or a bullet that found him (one met or blocked never comes here).
		const FVector Travel = From ? (GetActorLocation() - From->GetActorLocation()).GetSafeNormal2D() : -GetActorForwardVector();
		Combat->Blood(UACCombatSubsystem::StruckAt(this, Travel), Travel, Attack.bHeavy ? 16 : 12, Attack.bHeavy ? 380.0f : 320.0f);
	}
	if (Health <= 0)
	{
		Die();
	}
}

void AACPlayer::Die()
{
	Health = 0;
	Grunt(TEXT("down"), 0.9f);
	bAiming = false;
	bGuardHeld = false;
	SetMode(EACPlayerMode::Dead);
	UACSoundBank::Play(this, TEXT("fall"), 0.9f, 0.95f, 0.03f);
	if (AACGameMode* GameMode = GetWorld()->GetAuthGameMode<AACGameMode>())
	{
		GameMode->PlayerDied();
	}
}

namespace
{
	// lamps shot out this take, and how bright they were (a retake lights them again)
	TArray<TPair<TWeakObjectPtr<ULocalLightComponent>, float>> GShotLamps;
	// things knocked off by a shot, and where they stood (a retake puts them back)
	TArray<TPair<TWeakObjectPtr<UStaticMeshComponent>, FTransform>> GShotThings;
	TArray<TWeakObjectPtr<AActor>> GShotShades;   // lamp shades and bulbs shattered this take
}

void AACPlayer::RoomTakesShot(const FHitResult& Hit)
{
	// His note 38 (Nov 14): "I do wish some of the environment reacted". A hole where it struck, a spit of sparks, and a
	// lamp that is hit goes out: the bulb and its shade burst and the room is left to the moon and the other lamp.
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	if (Combat)
	{
		Combat->Sparks(Hit.ImpactPoint, Hit.ImpactNormal, 18, 340.0f);   // chips and sparks (his second play: "doesn't feel reactive at all")
	}
	// A small thing that is hit is knocked off its place: a frame, a clock, a bottle, a book, a lamp. (A wall, a floor,
	// a wardrobe stay.) It falls for real and stays where it falls for this take.
	if (UStaticMeshComponent* Thing = Cast<UStaticMeshComponent>(Hit.GetComponent()))
	{
		const FVector Size = Thing->Bounds.BoxExtent * 2.0f;
		if (Size.GetMax() < 75.0f && Size.GetMax() > 4.0f && Thing->GetOwner() && !Cast<ACharacter>(Thing->GetOwner()) && Thing->GetBodySetup())
		{
			if (!Thing->IsSimulatingPhysics())
			{
				GShotThings.Add(TPair<TWeakObjectPtr<UStaticMeshComponent>, FTransform>(Thing, Thing->GetComponentTransform()));
			}
			Thing->SetMobility(EComponentMobility::Movable);
			Thing->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Thing->SetSimulatePhysics(true);
			Thing->AddImpulseAtLocation((Hit.ImpactPoint - Hit.TraceStart).GetSafeNormal() * 900.0f * FMath::Max(Thing->GetMass(), 0.5f), Hit.ImpactPoint);
			UACSoundBank::Play(this, TEXT("thud_wood"), 0.6f, 1.3f, 0.1f);
		}
	}
	static UMaterialInterface* Hole = []() { UMaterialInterface* Found = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FX/M_FXBulletHole.M_FXBulletHole"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (Found) { Found->AddToRoot(); } return Found; }();   // rooted once: a raw static dangled after a collection (claude-fg's crash report, Nov 15)
	if (Hole && Hit.GetComponent())
	{
		const float Size = FMath::FRandRange(4.5f, 6.5f);
		if (UDecalComponent* Mark = UGameplayStatics::SpawnDecalAttached(Hole, FVector(4.0f, Size, Size), Hit.GetComponent(), NAME_None,
			Hit.ImpactPoint, (-Hit.ImpactNormal).Rotation() + FRotator(0, 0, FMath::FRandRange(0.0f, 360.0f)), EAttachLocation::KeepWorldPosition, 60.0f))
		{
			Mark->SetFadeScreenSize(0.0f);
		}
	}
	// the nearest lit lamp within a hand's span of where it struck, or of the bullet's path on its way there. His play,
	// Nov 15 evening: "I'm only able to shoot one of the lamps": the bedroom's ceiling shade takes no bullets (it is not
	// solid, so he does not catch on it), the shot went on into the ceiling, more than a hand's span from the bulb, and
	// the lamp never went out. A bullet that passes through a shade now puts its lamp out.
	ULocalLightComponent* Best = nullptr;
	float BestDist = 45.0f;
	const bool bPathCounts = !(IConsoleManager::Get().FindConsoleVariable(TEXT("ac.FightV1")) && IConsoleManager::Get().FindConsoleVariable(TEXT("ac.FightV1"))->GetInt() != 0);
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (Cast<ACharacter>(*It))
		{
			continue;
		}
		TInlineComponentArray<ULocalLightComponent*> Lights(*It);
		for (ULocalLightComponent* Light : Lights)
		{
			if (!Light || Light->Intensity <= 0.0f || !Light->IsVisible())
			{
				continue;
			}
			// Only a lamp that is a lamp (the driver's reading, Nov 15 night): the figures' kickers and the fills hang unseen
			// under the ceiling and cast no shadows, and a shot into the ceiling burst them; the moon outside the window
			// (it carries the branches' light function) is not one either.
			if (bPathCounts && (!Light->CastShadows || Light->LightFunctionMaterial))
			{
				continue;
			}
			const FVector Bulb = Light->GetComponentLocation();
			float Dist = FVector::Dist(Bulb, Hit.ImpactPoint);
			if (bPathCounts)
			{
				// on the way: within 30 cm of the line from where the shot left to where it struck (a shade is 30 to 60 cm)
				Dist = FMath::Min(Dist, FMath::PointDistToSegment(Bulb, Hit.TraceStart, Hit.ImpactPoint) * 1.5f);
			}
			if (Dist < BestDist)
			{
				Best = Light;
				BestDist = Dist;
			}
		}
	}
	if (Best)
	{
		GShotLamps.Add(TPair<TWeakObjectPtr<ULocalLightComponent>, float>(Best, Best->Intensity));
		Best->SetIntensity(0.0f);
		UACSoundBank::Play(this, TEXT("lamp_burst"), 0.9f, 1.0f, 0.05f);
		if (Combat)
		{
			Combat->Sparks(Best->GetComponentLocation(), FVector::UpVector, 26, 380.0f);
		}
		// and the lamp itself shatters (his note, Nov 14 evening: "only wish it actually shattered too"): its shade and
		// bulb are gone in a burst of glass
		static UNiagaraSystem* Glass = []() { UNiagaraSystem* Found = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Water.NS_Water"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (Found) { Found->AddToRoot(); } return Found; }();   // rooted once: a raw static dangled after a collection (claude-fg's crash report, Nov 15)
		if (Glass)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Glass, Best->GetComponentLocation(), FRotator(90.0f, 0.0f, 0.0f));
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Glass, Best->GetComponentLocation(), FRotator(-30.0f, 0.0f, 0.0f));
		}
		for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
		{
			const FBox Box = It->GetComponentsBoundingBox();
			if (Box.GetSize().GetMax() < 70.0f && Box.ComputeSquaredDistanceToPoint(Best->GetComponentLocation()) < FMath::Square(30.0f) && !It->IsHidden())
			{
				It->SetActorHiddenInGame(true);
				GShotShades.Add(*It);
			}
		}
	}
}

void AACPlayer::ResetForTake(const FTransform& Start)
{
	GFinishing = false;
	for (const TPair<TWeakObjectPtr<ULocalLightComponent>, float>& Lamp : GShotLamps)
	{
		if (Lamp.Key.IsValid())
		{
			Lamp.Key->SetIntensity(Lamp.Value);
		}
	}
	GShotLamps.Reset();
	for (const TPair<TWeakObjectPtr<UStaticMeshComponent>, FTransform>& Thing : GShotThings)
	{
		if (Thing.Key.IsValid())
		{
			Thing.Key->SetSimulatePhysics(false);
			Thing.Key->SetWorldTransform(Thing.Value, false, nullptr, ETeleportType::ResetPhysics);
		}
	}
	GShotThings.Reset();
	for (const TWeakObjectPtr<AActor>& Shade : GShotShades)
	{
		if (Shade.IsValid())
		{
			Shade->SetActorHiddenInGame(false);
		}
	}
	GShotShades.Reset();
	++CasingGeneration;
	Health = MaxHealth;
	Meter = 0.0f;
	GuardWear = 0.0f;
	bAiming = false;
	bGuardHeld = false;
	RecoilPitch = 0.0f;
	InvulnerableUntil = 0.0;
	ParryPressStamp = -100.0;
	GuardPressStamp = -100.0;
	GuardTapUntil = -100.0;
	FirePressStamp = -100.0;
	ParryLockUntil = 0.0;
	bFreshPress = false;
	bParryOpen = false;
	PrimaryStamp = -100.0;
	DeflectedStamp = -100.0;
	DodgeStamp = -100.0;
	SteadyUntil = -100.0;
	ReloadStamp = -100.0;
	Rounds = MaxRounds;
	MoveTarget = nullptr;
	StopClip(0.0f);
	GetCharacterMovement()->StopMovementImmediately();
	SetActorLocationAndRotation(Start.GetLocation(), Start.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	if (Controller)
	{
		Controller->SetControlRotation(FRotator(-13.0f, Start.Rotator().Yaw, 0.0f));
	}
	SetMode(EACPlayerMode::Free);
}
