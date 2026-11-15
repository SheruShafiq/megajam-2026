#include "ACEnemy.h"

#include "ACCombatSubsystem.h"
#include "ACGameMode.h"
#include "ACPlayer.h"
#include "ACSoundBank.h"
#include "ACTuning.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

#include <initializer_list>

namespace
{
	const float StruckHold = 0.20f;
	const float ClashHold = 0.12f;    // the blades stay met for a breath before she is thrown off
	const float RestDistance = 300.0f;
	const float FlinchTime = 0.28f;

	using K = EACAttackKind;

	// His second play (Nov 14): "now that Vee has nice animations I wish the combat had a bit more speed, everything
	// happens so slow and sluggishly". Her blades' wind-ups and the rests between strings, divided by this. His to set.
	TAutoConsoleVariable<float> CVarACFightPace(TEXT("ac.FightPace"), 1.3f,
		TEXT("How quick the blade fights are: wind-ups and rests divided by this (1: as on Nov 14 morning). Play start."));
	// His play, Nov 15 evening: "he dies way too quick, the fight is too easy" (the roof). His to set.
	TAutoConsoleVariable<float> CVarACRoofPlain(TEXT("ac.RoofPlain"), 0.5f,
		TEXT("The roof: how much of itself a plain shot counts while Axon stands braced in his stance (1: whole, as before). "
			 "A steady shot, his bullet sent back, or a shot while he reloads or reels always counts whole. Next take."));
	// The night's fight pass (Nov 15, claude-fight) in one switch, so the old can be had back for comparison.
	TAutoConsoleVariable<int32> CVarACFightV1(TEXT("ac.FightV1"), 0,
		TEXT("1: the fights as before the Nov 15 night pass: the roof's Axon takes every shot whole and never reloads or "
			 "quickens; the foes' bars small at the top of the screen; Axon's legs not marked. Next take."));
	TAutoConsoleVariable<float> CVarACVeeStrength(TEXT("ac.VeeStrength"), 24.0f,
		TEXT("Vee's strength in the last bedroom fight (a shot is 1, a steady one 2, the knife into a broken guard about 4 and its run about 8). Was 14. Next take."));
	TAutoConsoleVariable<float> CVarACRoofReload(TEXT("ac.RoofReload"), 1.25f,
		TEXT("The roof: seconds Axon spends reloading after a string, open to plain shots (0: he never reloads). Next string."));

	FACAttackString String(std::initializer_list<FACAttack> Blows, float Rest, const TCHAR* Line = TEXT(""))
	{
		FACAttackString Out;
		Out.Attacks = Blows;
		const float Pace = FMath::Clamp(CVarACFightPace.GetValueOnGameThread(), 0.5f, 2.5f);
		for (FACAttack& Blow : Out.Attacks)
		{
			if (Blow.Kind != EACAttackKind::Shot)
			{
				Blow.Windup = FMath::Max(Blow.Windup / Pace, 0.28f);   // never quicker than a blow can be read
			}
		}
		Rest /= Pace;
		Out.RestAfter = Rest;
		Out.Line = Line;
		return Out;
	}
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
	Hold(bRanged ? EACHeld::Pistol : EACHeld::Sword, EACHeld::None);
	ResetForTake();
}

void AACEnemy::ResetForTake()
{
	GetWorldTimerManager().ClearTimer(FallSoundTimer);
	Health = MaxHealth;
	Posture = 0.0f;
	ParriedCount = 0;
	StringIndex = -1;
	PendingLine.Reset();
	for (const FACAttackString& Each : Strings)
	{
		LinesSaid.Remove(Each.Line);   // a new take of this fight: her lines may come again (once a take, not once a night)
	}
	AttackIndex = 0;
	bAwake = false;
	bTellShown = false;
	bFled = false;
	bCrawling = false;
	CrawlLeg = 0;
	CrawlStuckFor = 0.0f;
	ReloadUntil = -100.0;
	bQuickened = false;
	HurtReal = -100.0;
	TurnedAwayReal = -100.0;
	bSpent = false;
	RushUntil = -100.0;
	bLastBlocked = false;
	BlocksInARow = 0;
	CurrentLine.Reset();
	GetCharacterMovement()->StopMovementImmediately();
	SetActorTransform(StartTransform, false, nullptr, ETeleportType::TeleportPhysics);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetGlint(false);
	bLastParried = false;
	EndTurn();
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
		GetWorldTimerManager().ClearTimer(FallSoundTimer);
		SetGlint(false);
		EndTurn();
	}
}

void AACEnemy::BeginPhaseOne()
{
	// One new blow at a time, then pairs, then the long ones. What she says is the story.
	Strings = {
		// The first blows are eased (an earlier tell, a longer guard) and the ease runs out by the end:
		// the first parry a player ever makes should land, and the last of this phase should be earned.
		// His note 24 (Nov 13 night): the fight is an argument. She says nothing to his first questions (the director
		// has Clyde ask them as her first blows are met) and speaks at the fourth string.
		String({ FACAttack(K::Cut, 0.95f, 0.50f).Eased(4) }, 2.2f),
		String({ FACAttack(K::Sweep, 0.90f, 0.50f).Eased(4) }, 2.2f),
		String({ FACAttack(K::Cut, 0.78f, 0.32f).Eased(3), FACAttack(K::Sweep, 0.50f, 0.50f).Eased(3) }, 2.2f, TEXT("")),
		String({ FACAttack(K::Thrust, 0.90f, 0.55f).Eased(2) }, 1.6f, TEXT("They rang before you were home.")),
		String({ FACAttack(K::Heavy, 1.25f, 0.65f).Eased(2) }, 1.5f, TEXT("Use it. Please. Use it.")),
		String({ FACAttack(K::Sweep, 0.74f, 0.30f).Eased(1), FACAttack(K::Cut, 0.46f, 0.30f).Eased(1), FACAttack(K::Thrust, 0.62f, 0.55f).Eased(1) }, 1.6f),
		String({ FACAttack(K::Cut, 0.68f, 0.28f), FACAttack(K::Cut, 0.42f, 0.32f), FACAttack(K::Heavy, 1.05f, 0.65f) }, 1.6f, TEXT("Don't make me do this slowly.")),
	};
	bRanged = false;
	bStringsInOrder = true;
	bRepeatStringOnHit = true;
	bImmuneToShots = true;
	bSpentBreaks = false;
	MaxPosture = 9.0f;        // a blow thrown off costs her one or two, one stopped on his guard a half, one that finds air one
	BrokenTime = 6.0f;
	WakeRange = 0.0f;
	FleeHealth = -1.0f;
	Hold(EACHeld::KnifeForward, EACHeld::None);
	EngageRange = 230.0f;   // she starts her blow while still coming in and closes the gap inside it (his note 35, Nov 14)
	StartTransform = GetActorTransform();
	ResetForTake();
	ModeTime = 1.8f;   // a breath before the first blow
}

void AACEnemy::BeginPhaseTwo()
{
	Strings = {
		// Her first string of this phase is eased a step: the player is also learning the gun at the door.
		String({ FACAttack(K::Cut, 0.70f, 0.30f).Eased(1), FACAttack(K::Thrust, 0.50f, 0.50f).Eased(1) }, 2.4f, TEXT("You were a posting. Eleven years of a posting.")),
		String({ FACAttack(K::Sweep, 0.66f, 0.28f), FACAttack(K::Sweep, 0.44f, 0.50f) }, 2.6f),
		String({ FACAttack(K::Heavy, 1.05f, 0.60f) }, 2.4f, TEXT("")),
		String({ FACAttack(K::Thrust, 0.66f, 0.28f), FACAttack(K::Cut, 0.42f, 0.28f), FACAttack(K::Sweep, 0.50f, 0.55f) }, 2.6f),
	};
	bRanged = false;
	bStringsInOrder = true;
	bRepeatStringOnHit = false;
	bImmuneToShots = true;
	bSpentBreaks = false;
	MaxPosture = 0.0f;       // she does not break while he will not strike
	WakeRange = 0.0f;
	FleeHealth = -1.0f;
	Hold(EACHeld::KnifeForward, EACHeld::None);
	EngageRange = 230.0f;   // she starts her blow while still coming in and closes the gap inside it (his note 35, Nov 14)
	StartTransform = GetActorTransform();
	ResetForTake();
	ModeTime = 2.2f;
}

void AACEnemy::BeginPhaseThree()
{
	Strings = {
		String({ FACAttack(K::Cut, 0.66f, 0.28f), FACAttack(K::Sweep, 0.44f, 0.50f) }, 1.8f, TEXT("There you are.")),
		String({ FACAttack(K::Thrust, 0.62f, 0.50f) }, 1.7f),
		String({ FACAttack(K::Sweep, 0.62f, 0.26f), FACAttack(K::Cut, 0.40f, 0.26f), FACAttack(K::Heavy, 0.95f, 0.60f) }, 1.9f, TEXT("We were the kind ones, Clyde.")),
		String({ FACAttack(K::Cut, 0.60f, 0.26f), FACAttack(K::Thrust, 0.44f, 0.50f) }, 1.8f),
	};
	bRanged = false;
	bStringsInOrder = true;
	bRepeatStringOnHit = false;
	bImmuneToShots = false;  // he has raised it: she is no longer spared
	MaxPosture = 5.0f;       // her guard: it breaks for a moment, and then he finds her
	BrokenTime = 2.6f;
	// her strength: when it is gone she sinks to her knees and the scene takes over. (14 until Nov 15 night: with the
	// pistol at 0.34 s a shot and the knife's run into a broken guard, a test hand had her down in seven seconds.)
	MaxHealth = CVarACFightV1.GetValueOnGameThread() != 0 ? 14.0f : FMath::Max(CVarACVeeStrength.GetValueOnGameThread(), 4.0f);
	bSpentBreaks = true;
	WakeRange = 0.0f;
	FleeHealth = -1.0f;
	Hold(EACHeld::KnifeForward, EACHeld::None);
	EngageRange = 230.0f;   // she starts her blow while still coming in and closes the gap inside it (his note 35, Nov 14)
	StartTransform = GetActorTransform();
	ResetForTake();
	ModeTime = 1.6f;
}

void AACEnemy::BeginGunman(float InFleeHealth, float InMaxHealth)
{
	Strings = {
		// Stopping a bullet is new: the first is eased two steps and the next one, so it can be learned on the first try.
		// his play, Nov 15 ("Axon's dialogue is all over the place"): his two lines on his first two strings, so they are
		// heard in the bedroom before a quick leg shot ends it (on the third and fourth they were mostly first heard on the roof)
		String({ FACAttack(K::Shot, 1.15f, 0.60f).Eased(2) }, 2.6f, TEXT("They told me you'd come quietly.")),
		String({ FACAttack(K::Shot, 0.95f, 0.40f).Eased(1), FACAttack(K::Shot, 0.60f, 0.60f) }, 2.8f, TEXT("You taught me this. Breathe out, you said.")),
		String({ FACAttack(K::Shot, 1.00f, 0.60f) }, 2.4f, TEXT("")),
		String({ FACAttack(K::Shot, 0.85f, 0.36f), FACAttack(K::Shot, 0.55f, 0.36f), FACAttack(K::Shot, 0.55f, 0.60f) }, 3.0f, TEXT("")),
	};
	bRanged = true;
	bStringsInOrder = true;
	bRepeatStringOnHit = false;
	bImmuneToShots = false;
	bLegsOnly = false;   // the bedroom sets it again (ACDirector::LegsOnly); on the roof he can be hit anywhere
	PlainShotScale = 1.0f;   // the roof sets its own (ACDirector, RoofDuel)
	bRoofRules = false;
	bSpentBreaks = false;
	MaxPosture = 0.0f;
	MaxHealth = InMaxHealth;
	WakeRange = 0.0f;
	FleeHealth = InFleeHealth;
	Hold(EACHeld::Pistol, EACHeld::None);
	StartTransform = GetActorTransform();
	ResetForTake();
	ModeTime = 1.2f;
}

double AACEnemy::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

bool AACEnemy::IsReloading() const
{
	return bRoofRules && !bIsDormant && Mode != EACEnemyMode::Down && Now() < ReloadUntil;
}

void AACEnemy::Quicken()
{
	// Half of what he can take is gone and he stops being careful: quicker to fire, longer strings, shorter rests. The
	// fight builds to its end instead of running the same four strings round until it stops.
	bQuickened = true;
	QuickenedReal = FPlatformTime::Seconds();
	Strings = {
		String({ FACAttack(K::Shot, 0.80f, 0.32f), FACAttack(K::Shot, 0.48f, 0.32f), FACAttack(K::Shot, 0.48f, 0.60f) }, 1.8f),
		String({ FACAttack(K::Shot, 0.66f, 0.36f), FACAttack(K::Shot, 0.52f, 0.60f) }, 1.6f),
		String({ FACAttack(K::Shot, 0.90f, 0.28f), FACAttack(K::Shot, 0.42f, 0.28f), FACAttack(K::Shot, 0.42f, 0.28f), FACAttack(K::Shot, 0.42f, 0.60f) }, 2.1f),
	};
	StringIndex = -1;
	AttackIndex = 0;
	Grunt(TEXT("break"), 0.95f);
	if (Mode == EACEnemyMode::Broken)
	{
		return;   // on his knee with his guard gone: the quicker strings wait until he is up
	}
	if (Mode == EACEnemyMode::Windup)
	{
		if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Combat->EndExchange(0.15f);
		}
	}
	EndTurn();
	SetGlint(false);
	bTellShown = false;
	ReloadUntil = -100.0;
	SetMode(EACEnemyMode::Idle);
	ModeTime = 0.9f;   // a breath, and the gun comes up again
}

void AACEnemy::SetMode(EACEnemyMode NewMode)
{
	if (NewMode == EACEnemyMode::Flinch && Mode != EACEnemyMode::Flinch)
	{
		if (!PlayClip(TEXT("Hit_Front"), 0.05f, 0.2f))
		{
			PlayClip(TEXT("Hit_Light"), 0.05f, 0.2f);
		}
	}
	else if (NewMode != EACEnemyMode::Windup && NewMode != EACEnemyMode::Recover && NewMode != EACEnemyMode::Flinch)
	{
		StopClip(0.3f);   // the blow is over: back to whatever the game shows next
	}
	Mode = NewMode;
	ModeStamp = Now();
}

void AACEnemy::Say(const FString& Words)
{
	// Never over another line (his note 24, Nov 13 night: the fight is an argument, and both of them speak in it).
	if (UACSoundBank::IsSpeaking(this) && !UACSoundBank::VoiceFor(Words).IsNone())
	{
		PendingLine = Words;
		return;
	}
	PendingLine.Reset();
	CurrentLine = Words;
	LineStamp = FPlatformTime::Seconds();
	LineSeconds = 3.4f;
	FName Voice = UACSoundBank::VoiceFor(Words);
	// His play, Nov 15 evening: "he says the 'They told me' part twice". Both takes stumble: the open voice says "They
	// told me you'd... they told me you'd come quietly", the old one reads its direction aloud first ("nineteen and
	// scared"). Each cut clean at its second "They" (SourceAudio/vo_b_quietly2*.wav, checked by a speech-to-text pass).
	if (Voice == FName(TEXT("vo_b_quietly")) && UACSoundBank::Exists(this, TEXT("vo_b_quietly2")))
	{
		Voice = TEXT("vo_b_quietly2");
	}
	if (CVarACVoice.GetValueOnGameThread() != 0 && !Voice.IsNone() && UACSoundBank::Exists(this, Voice))
	{
		UACSoundBank::Play(this, Voice, 1.0f, 1.0f, 0.0f, GetRootComponent());   // from where he or she stands (his note 33)
		UACSoundBank::SpeakAs(this, bRanged ? FName(TEXT("AXON")) : FName(TEXT("VEE")));   // the director's names for them
		LineSeconds = FMath::Max(LineSeconds, UACSoundBank::Duration(this, Voice) + 0.5f);   // the words stay up while spoken
	}
}

void AACEnemy::EndTurn()
{
	if (UWorld* World = GetWorld())
	{
		if (UACCombatSubsystem* Combat = World->GetSubsystem<UACCombatSubsystem>())
		{
			Combat->ReleaseAttack(this);
		}
	}
	bCountering = false;
}

AACPlayer* AACEnemy::FindPlayer() const
{
	return Cast<AACPlayer>(UGameplayStatics::GetPlayerPawn(this, 0));
}

const FACAttackString* AACEnemy::CurrentString() const
{
	if (bCountering)
	{
		return &Counter;
	}
	return Strings.IsValidIndex(StringIndex) ? &Strings[StringIndex] : nullptr;
}

float AACEnemy::ShotAim() const
{
	const FACAttack* Attack = CurrentAttack();
	if (bCrawling || Mode != EACEnemyMode::Windup || !Attack || Attack->Kind != EACAttackKind::Shot || Attack->Windup <= 0.0f)   // going: no aim (a red line through the wall)
	{
		return 0.0f;
	}
	return FMath::Clamp(static_cast<float>(Now() - ModeStamp) / Attack->Windup, 0.0f, 1.0f);
}

const FACAttack* AACEnemy::CurrentAttack() const
{
	const FACAttackString* Run = CurrentString();
	return Run && Run->Attacks.IsValidIndex(AttackIndex) ? &Run->Attacks[AttackIndex] : nullptr;
}

void AACEnemy::BeginCounter()
{
	// He has been hammering on her guard: she answers between his blows, and quickly.
	bCountering = true;
	Counter.Attacks = { FACAttack(K::Cut, 0.46f, 0.50f) };
	Counter.RestAfter = 0.9f;
	Counter.Line.Reset();
	AttackIndex = 0;
	BlocksInARow = 0;
	BeginAttack();
}

void AACEnemy::Spend(float Amount, EACPose Clash)
{
	Posture += Amount;
	if (MaxPosture <= 0.0f || Posture < MaxPosture || Mode == EACEnemyMode::Broken || Mode == EACEnemyMode::Down || bSpent)
	{
		return;
	}
	BrokenClash = Clash;
	EndTurn();
	SetGlint(false);
	UACSoundBank::Play(this, TEXT("kneel"), 0.9f);
	Grunt(TEXT("break"), 0.9f);
	SetMode(EACEnemyMode::Broken);
	ModeTime = BrokenTime;
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->Hitstop(CVarACHitstopFinal.GetValueOnGameThread());
		Combat->EndExchange(CVarACCutTail.GetValueOnGameThread());
	}
}

void AACEnemy::BeginString()
{
	if (Strings.Num() == 0)
	{
		return;
	}
	StringIndex = bStringsInOrder ? (StringIndex + 1) % Strings.Num() : FMath::RandRange(0, Strings.Num() - 1);
	AttackIndex = 0;
	if (!Strings[StringIndex].Line.IsEmpty() && !LinesSaid.Contains(Strings[StringIndex].Line))
	{
		LinesSaid.Add(Strings[StringIndex].Line);   // said once in a night (Nov 13: the roof repeated the bedroom's lines)
		Say(Strings[StringIndex].Line);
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

static TAutoConsoleVariable<FString> CVarVeeCut(TEXT("ac.VeeCut"), TEXT("Mx_StabB2"), TEXT("A candidate knife cut for Vee by clip name (Cand_Cut5); empty: the one in the game. Next blow."));
static TAutoConsoleVariable<FString> CVarVeeSweep(TEXT("ac.VeeSweep"), TEXT("Mx_AltB"), TEXT("A candidate knife sweep for Vee by clip name (Cand_Sweep1). Next blow."));
static TAutoConsoleVariable<FString> CVarVeeThrust(TEXT("ac.VeeThrust"), TEXT("Mx_StabB2"), TEXT("A candidate knife thrust for Vee by clip name (Cand_Thrust0). Next blow."));

void AACEnemy::BeginAttack()
{
	bTellShown = false;
	bLastParried = false;
	bSwingHeard = false;
	SetGlint(false);
	SetMode(EACEnemyMode::Windup);
	const FACAttack* Blow = CurrentAttack();
	if (AACPlayer* Player = FindPlayer())
	{
		Player->IncomingEase = Blow ? Blow->Ease : 0.0f;
	}
	if (Blow)
	{
		// A body that has sword clips swings for real: each clip's own moment of impact (measured by the second
		// session, Handoff/anim/NOTES.md) is made to fall when this blow's wind-up ends. A body without them
		// keeps the blended key poses the game chooses below.
		static const struct { K Kind; const TCHAR* Clip; float Land; } Blows[] = {
			{ K::Cut, TEXT("Atk_Cut"), 0.52f }, { K::Sweep, TEXT("Atk_Sweep"), 0.73f },
			{ K::Thrust, TEXT("Atk_Thrust"), 0.72f }, { K::Heavy, TEXT("Atk_Heavy"), 0.98f } };
		// Vee's knife (Nov 13, the human: "her attacks look poor, only the spin is good"): the library's sword slashes
		// gave way to knife blows generated for her with Kimodo (text to motion, local), where she has them. Each _K clip
		// starts half a second before its wind-up; the blade passes the target at the time given (measured on the hand,
		// D:/t/gen/kimodo/vee). The heavy keeps the library's spin.
		static const struct { K Kind; const TCHAR* Clip; float Land; } Knife[] = {
			{ K::Cut, TEXT("Atk_Cut_K"), 0.63f }, { K::Sweep, TEXT("Atk_Sweep_K"), 0.60f }, { K::Thrust, TEXT("Atk_Thrust_K"), 0.80f } };
		// Candidates for the human to pick from (Nov 13 evening), by clip name: the first ones land 0.63 s in, the
		// assassin takes (Cand_*0-9 made after his "none of it feels trained") 0.75 s in, as they were cut.
		bool bPlayed = false;
		for (const auto& Entry : Knife)
		{
			// her generated-video blows (ac.VeeVid 1): land at the knife tip's nearest moment, first guesses from the solved hand
			static const IConsoleVariable* VeeVid = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.VeeVid"));
			const bool bVid = VeeVid && VeeVid->GetInt() != 0;
			// (Nov 14, measured on the hand: the video cut moves at 1 m/s and never reads as a blow; the library's stab at
			// 6.4 m/s stands in for it.)
			const FString Pick = bVid ? FString(Entry.Kind == K::Cut ? TEXT("Mx_StabB2") : Entry.Kind == K::Sweep ? TEXT("Vid_Sweep") : TEXT("Vid_Thrust"))
				: (Entry.Kind == K::Cut ? CVarVeeCut : Entry.Kind == K::Sweep ? CVarVeeSweep : CVarVeeThrust).GetValueOnGameThread();
			const bool bPick = !Pick.IsEmpty() && EnsureClip(Pick);
			const FString Name = bPick ? Pick : FString(Entry.Clip);
			const bool bFirstRound = Pick == TEXT("Cand_Cut1") || Pick == TEXT("Cand_Cut2") || Pick == TEXT("Cand_Cut3");
			const float VidLand = Pick == TEXT("Vid_Slash1") ? 0.45f : (Pick == TEXT("Vid_Sweep") ? 0.80f : (Pick == TEXT("Vid_Thrust") ? 0.55f : (bVid && Pick == TEXT("Mx_StabB2") ? 0.76f : -1.0f)));
			const float Land = !bPick ? Entry.Land : (VidLand > 0.0f ? VidLand : (bFirstRound || Pick == TEXT("Mx_AltB") ? 0.63f : (Pick == TEXT("Cand_Thrust4") ? 0.52f : 0.75f)));
			if (Entry.Kind == Blow->Kind && GetHeldRight() == EACHeld::KnifeForward && HasClip(*Name))
			{
				bPlayed = PlayBlow(*Name, Land, Blow->Windup);
			}
		}
		for (const auto& Entry : Blows)
		{
			if (!bPlayed && Entry.Kind == Blow->Kind)
			{
				PlayBlow(Entry.Clip, Entry.Land, Blow->Windup);
			}
		}
	}
}

void AACEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Footfalls(!IsDormant() && !IsDown(), 0.28f, 1.25f);   // lighter shoes, further away
	TickGlint();
	if (!IsDormant())
	{
		PlantFeet(DeltaSeconds);
	}
	if (!PendingLine.IsEmpty() && !UACSoundBank::IsSpeaking(this) && !IsDormant())
	{
		Say(PendingLine);
	}

	if (bCrawling && !bIsDormant)
	{
		// Down on a shot leg, he drags himself to the door and out (his note 24). After a moment on his knees.
		// His play, Nov 15 evening: "when Axon's walking away his head is missing": his look stayed on the man who shot
		// him, a point behind him, and the neck's turn toward it folded the head into his collar. He looks where he goes.
		LookToward(false, FVector::ZeroVector);
		const float Down = static_cast<float>(Now() - CrawlStamp);
		if (CrawlPath.Num() > 0)
		{
			// His play, Nov 15 evening: "if he's too deep into the room and I shoot his foot, he still walks straight through
			// the wall to leave": his one mark was on the landing, beyond the wall. Now he goes point by point: to the door on
			// its line inside the room, through it, to the stair head; round what stands in his way.
			GetCharacterMovement()->MaxWalkSpeed = 58.0f;   // as fast as the limp's own steps (his second play: he slid at 95)
			const FVector Here = GetActorLocation();
			while (CrawlLeg < CrawlPath.Num())
			{
				const FVector To = (CrawlPath[CrawlLeg] - Here) * FVector(1, 1, 0);
				const FVector From = CrawlLeg > 0 ? CrawlPath[CrawlLeg - 1] : CrawlStart;
				const FVector Leg = ((CrawlPath[CrawlLeg] - From) * FVector(1, 1, 0)).GetSafeNormal();
				// reached, or already beyond it along its leg (a point at the door's mouth he missed by a hand's width)
				if (To.Size() > 45.0f && (Leg.IsNearlyZero() || FVector::DotProduct(To, Leg) > 5.0f))
				{
					break;
				}
				++CrawlLeg;
			}
			if (!bCrawlDoorOpened && CrawlPath.IsValidIndex(CrawlDoorLeg) && FVector::Dist2D(Here, CrawlPath[CrawlDoorLeg]) < 185.0f)
			{
				// A shut door: he opens it to go (his watch of the package: he stood against it). Here, not in the second
				// fight's own steps: when the fight had moved on to the next phase before he reached the door, nobody opened
				// it and he walked into it until he was taken away (seen in the editor, Nov 15 night).
				bCrawlDoorOpened = true;
				for (TActorIterator<AActor> It(GetWorld()); It; ++It)
				{
					if (It->ActorHasTag(TEXT("BedroomDoorLeaf")))
					{
						if (It->GetActorEnableCollision())
						{
							It->SetActorRotation(It->GetActorRotation() + FRotator(0.0f, -95.0f, 0.0f));
							It->SetActorEnableCollision(false);
							UACSoundBank::Play(this, TEXT("door"), 0.8f);
						}
						break;
					}
				}
			}
			if (Down > 1.4f)
			{
				ShowPose(EACPose::Plead);
				FVector Way = CrawlLeg < CrawlPath.Num() ? ((CrawlPath[CrawlLeg] - Here) * FVector(1, 1, 0)).GetSafeNormal() : CrawlLastWay;
				// held against a bedpost or a chair: he works round it, a different side every second and a half
				CrawlStuckFor = GetVelocity().Size2D() < 12.0f && Down > 2.0f ? CrawlStuckFor + DeltaSeconds : 0.0f;
				if (CrawlStuckFor > 0.35f && !Way.IsNearlyZero())
				{
					const float Side = FMath::Fmod(static_cast<float>(Now() - CrawlStamp), 3.0f) < 1.5f ? 1.0f : -1.0f;
					Way = (Way * 0.35f + FVector::CrossProduct(FVector::UpVector, Way) * Side).GetSafeNormal();
				}
				if (!Way.IsNearlyZero())
				{
					CrawlLastWay = Way;
					SetActorRotation(FMath::RInterpTo(GetActorRotation(), Way.Rotation(), DeltaSeconds, 3.0f));
					AddMovementInput(Way);
				}
			}
			// gone once through the door and out of sight, or at the stair head, or (never seen to happen) after half a minute
			const bool bThrough = CrawlLeg > CrawlDoorLeg;
			if (Down > 1.4f && ((bThrough && !WasRecentlyRendered(0.25f)) || CrawlLeg >= CrawlPath.Num() || Down > 30.0f))
			{
				bCrawling = false;
				bFled = true;   // gone through the door; the film finds him again on the roof
				SetDormant(true);
			}
			return;
		}
		const FVector Toward = (CrawlTo - GetActorLocation()) * FVector(1, 1, 0);
		// ... and "he again walked straight into the wall outside of the room and despawned": through the door he turns
		// for the stair head instead of going straight on into the landing's wall
		if (Down > 1.4f && !CrawlThen.IsZero() && (Toward.Size() <= 40.0f || (!CrawlLastWay.IsNearlyZero() && FVector::DotProduct(Toward, CrawlLastWay) < 30.0f)))
		{
			CrawlTo = CrawlThen;
			CrawlThen = FVector::ZeroVector;
			CrawlLastWay = FVector::ZeroVector;
			return;
		}
		GetCharacterMovement()->MaxWalkSpeed = 58.0f;   // as fast as the limp's own steps (his second play: he slid at 95)
		if (Down > 1.4f)
		{
			ShowPose(EACPose::Plead);
			// on to the door, then on through it the same way; he is gone only once nobody can see him go
			// (his second play: he vanished in the doorway, in plain sight)
			// Once the door is level with him or behind him he goes straight on (his second watch: he missed the door mark by
			// more than 40 cm and turned back for it, round and round, never leaving the room).
			const bool bPastDoor = !CrawlLastWay.IsNearlyZero() && FVector::DotProduct(Toward, CrawlLastWay) < 30.0f;
			const FVector Way = (Toward.Size() > 40.0f && !bPastDoor) ? Toward.GetSafeNormal() : CrawlLastWay;
			if (!Way.IsNearlyZero())
			{
				CrawlLastWay = Way;
				SetActorRotation(FMath::RInterpTo(GetActorRotation(), Way.Rotation(), GetWorld()->GetDeltaSeconds(), 3.0f));
				AddMovementInput(Way);
			}
		}
		const bool bThrough = Toward.Size() <= 40.0f || (Down > 1.4f && FVector::DotProduct(CrawlTo - GetActorLocation(), CrawlLastWay) < 0.0f);
		const bool bWellPast = bThrough && FVector::DotProduct(GetActorLocation() - CrawlTo, CrawlLastWay) > 90.0f;   // (he walked through the landing's wall at 250)
		if (Down > 1.4f && ((bThrough && !WasRecentlyRendered(0.25f)) || bWellPast || (bThrough && Down > 16.0f) || Down > 22.0f))
		{
			bCrawling = false;
			bFled = true;   // gone through the door; the film finds him again on the roof
			SetDormant(true);
		}
		return;
	}

	AACPlayer* Player = FindPlayer();
	if (!Player || Mode == EACEnemyMode::Down || IsPoseLocked() || bIsDormant)
	{
		return;
	}

	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	const float Since = static_cast<float>(Now() - ModeStamp);
	GetCharacterMovement()->MaxWalkSpeed = Now() < RushUntil ? WalkSpeed * 2.3f : WalkSpeed;
	// she looks at him: the head turned toward his head while she fights (Nov 13: she stared off)
	LookToward(!Player->IsDead(), Player->GetMesh()->GetBoneLocation(TEXT("head")));
	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	const float Distance = ToPlayer.Size2D();
	const FVector Direction = ToPlayer.GetSafeNormal2D();

	if (Mode == EACEnemyMode::Idle || Mode == EACEnemyMode::Approach || Mode == EACEnemyMode::Windup)
	{
		const FRotator Wanted(0, Direction.Rotation().Yaw, 0);
		SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Wanted, DeltaSeconds, 420.0f));
	}

	const EACPose GuardPose = bRanged ? EACPose::G_Ready : EACPose::E_Guard;
	EACPose Pose = GuardPose;
	switch (Mode)
	{
	case EACEnemyMode::Idle:
		if (!bAwake)
		{
			bAwake = WakeRange <= 0.0f || Distance < WakeRange;
			break;
		}
		if (Since >= ModeTime && !Player->IsDead() && !IsReloading())
		{
			SetMode(EACEnemyMode::Approach);
		}
		else if (!bRanged && Distance < RestDistance && !Player->IsDead())
		{
			AddMovementInput(-Direction, 0.8f);   // give ground between strings: room to breathe, room to read
		}
		else if (bRanged && !Player->IsDead() && !IsReloading())
		{
			// Between shots he does not stand still to be shot at.
			const FVector Sideways = FVector::CrossProduct(FVector::UpVector, Direction);
			AddMovementInput(Sideways * FMath::Sin(static_cast<float>(Now()) * 1.3f + GetUniqueID() % 7), 0.6f);
		}
		break;

	case EACEnemyMode::Approach:
	{
		// A gunman who has been backing off for a while shoots anyway: a wall is behind him.
		const bool bInPlace = bRanged ? ((Distance >= KeepDistance - 80.0f || Since > 1.2f) && Distance <= 1400.0f) : Distance <= EngageRange;
		if (Player->IsDead())
		{
			SetMode(EACEnemyMode::Idle);
			ModeTime = 1.0f;
		}
		else if (!bInPlace)
		{
			const bool bTooClose = bRanged && Distance < KeepDistance - 80.0f;
			AddMovementInput(bTooClose ? -Direction : Direction, 1.0f);
		}
		else
		{
			bool bClear = true;
			if (bRanged)
			{
				// He will not fire through anyone: with another fighter in the line, he holds and shifts.
				FCollisionQueryParams Query(SCENE_QUERY_STAT(ACLineOfFire), false, this);
				Query.AddIgnoredActor(Player);
				FHitResult Hit;
				const FVector From = GetActorLocation() + FVector(0, 0, 40.0f);
				const FVector To = Player->GetActorLocation() + FVector(0, 0, 30.0f);
				if (GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Query))
				{
					bClear = false;
					const FVector Sideways = FVector::CrossProduct(FVector::UpVector, Direction);
					if (Cast<AACEnemy>(Hit.GetActor()))
					{
						AddMovementInput(Sideways * (FMath::Sin(static_cast<float>(Now()) * 0.7f) >= 0.0f ? 1.0f : -1.0f), 0.7f);
					}
					else
					{
						// Something he is hiding behind: round its nearer edge, closing in a little, until the line is clear.
						const float Side = FVector::DotProduct(Hit.ImpactNormal, Sideways) >= 0.0f ? 1.0f : -1.0f;
						AddMovementInput((Sideways * Side + Direction * 0.45f).GetSafeNormal2D(), 1.0f);
					}
				}
			}
			if (bClear && Combat && Combat->RequestAttack(this))
			{
				BeginString();   // it is this fighter's turn
			}
		}
		break;
	}

	case EACEnemyMode::Windup:
		if (const FACAttack* Attack = CurrentAttack())
		{
			const bool bShot = Attack->Kind == K::Shot;
			// A shot is announced earlier than a blade: there is no blade to watch coming round.
			if (!bTellShown && Since >= Attack->Windup - CVarACTellLead.GetValueOnGameThread() - AACGameMode::TellBonusFor(this) - 0.03f * Attack->Ease - (bShot ? 0.16f : 0.0f))
			{
				bTellShown = true;
				SetGlint(true);
				UACSoundBank::Play(this, TEXT("tell"), 0.55f, Attack->bHeavy ? 0.8f : (bShot ? 1.35f : 1.0f), 0.03f);
			}
			if (!bShot && !bSwingHeard && Since >= Attack->Windup - 0.09f)
			{
				bSwingHeard = true;
				UACSoundBank::Play(this, TEXT("swing"), 0.7f, Attack->bHeavy ? 0.8f : 1.0f, 0.06f);
				Grunt(TEXT("effort"), 0.7f, Attack->bHeavy ? 0.8f : 0.3f);
			}
			const FACAttackLook& Look = ACLookFor(Attack->Kind);
			Pose = bTellShown ? Look.Tell : Look.Windup;
			if (!bShot && GetHeldRight() == EACHeld::KnifeForward && Since < Attack->Windup)
			{
				// His notes 27 and 35 (Nov 14): the knife used to land from wherever she stood (up to 2.3 m: he was hurt before
				// it touched him). Now she comes in inside her blow, at a run on the first of a string, so the blade arrives at
				// his body when the blow lands; a step back out of it in time and it finds air.
				const float Reach = 112.0f;
				if (Distance > Reach + 4.0f)
				{
					const float Left = FMath::Max(Attack->Windup - Since, 0.06f);
					const float Speed = FMath::Min((Distance - Reach) / Left, AttackIndex == 0 ? 600.0f : 380.0f);
					AddActorWorldOffset(Direction * FMath::Min(Speed * DeltaSeconds, Distance - Reach), true);
				}
			}
			if (Since >= Attack->Windup)
			{
				// The blow lands now if he has met it or the test hand is on; otherwise it waits a few
				// frames for a press that is only just late. A press in that wait meets the blow.
				const bool bMet = Player->IsParryLive() || Player->IsSlipLive() || CVarACAutoParry.GetValueOnGameThread() >= 0.0f;
				if (bMet || Since >= Attack->Windup + CVarACLateGrace.GetValueOnGameThread())
				{
					Strike();
					Pose = bLastParried ? Look.Clash : Look.Through;
				}
			}
		}
		else
		{
			EndTurn();
			SetMode(EACEnemyMode::Idle);
			ModeTime = 1.0f;
		}
		break;

	case EACEnemyMode::Recover:
	{
		const FACAttackLook& Look = ACLookFor(GetAttackKind());
		const bool bShot = GetAttackKind() == K::Shot;
		if (bLastParried && !bShot)
		{
			Pose = Since < ClashHold ? Look.Clash : EACPose::E_Thrown;
		}
		else if (bLastBlocked && !bShot)
		{
			Pose = Since < ClashHold ? Look.Clash : GuardPose;   // stopped on his guard: the blade comes back, she is not thrown
		}
		else
		{
			Pose = Since < StruckHold ? Look.Through : (bShot ? Look.Windup : GuardPose);
		}
		if (Since >= ModeTime)
		{
			const FACAttackString* Run = CurrentString();
			if (Run && AttackIndex + 1 < Run->Attacks.Num())
			{
				++AttackIndex;
				BeginAttack();
				Pose = ACLookFor(GetAttackKind()).Windup;
			}
			else
			{
				const float Rest = Run ? Run->RestAfter : 1.0f;
				EndTurn();
				SetMode(EACEnemyMode::Idle);
				ModeTime = Rest;
				const float Reload = CVarACRoofReload.GetValueOnGameThread() * (bQuickened ? 0.8f : 1.0f);
				if (bRoofRules && bRanged && Reload > 0.05f)
				{
					// The roof: after each string he reloads, and for that moment he is open (a plain shot counts whole and
					// staggers him). Heard and seen, so the opening can be read.
					ReloadUntil = Now() + Reload;
					ModeTime = FMath::Max(Rest, Reload + 0.15f);
					UACSoundBank::Play(this, TEXT("reload"), 0.75f, 0.94f, 0.03f, GetRootComponent());
					PlayPaced(TEXT("Reload"), 2.55f, Reload, true);
				}
			}
		}
		break;
	}

	case EACEnemyMode::Flinch:
		Pose = EACPose::Reel;
		if (Since >= ModeTime)
		{
			SetMode(EACEnemyMode::Idle);
			ModeTime = bRanged ? 0.45f : 0.5f;   // a hit checks him; it does not take him out of the fight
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

	if (Pose == GuardPose && GetVelocity().Size2D() > 15.0f)
	{
		ShowStride(bRanged ? EACPose::G_Ready : EACPose::E_Guard, bRanged ? 1 : 4, 12.0f, DeltaSeconds);
	}
	else
	{
		ShowPose(Pose);
	}
}

void AACEnemy::OnStrideKey(int32 Step, int32 Count)
{
	// (Her steps come from her feet now: Footfalls, in Tick.)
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
	const FACAttackString* Run = CurrentString();
	const int32 RunLength = Run ? Run->Attacks.Num() : 0;
	const bool bLast = AttackIndex == RunLength - 1;
	const bool bShot = Attack.Kind == K::Shot;
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();

	// Step in as the blow lands, but never through the target.
	FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	float Distance = ToPlayer.Size2D();
	// A body with sword clips steps into its blow inside the clip; its capsule stays a sword's length off, or
	// the two end up in each other's arms (seen from the player's camera, Nov 12).
	// With a knife she has to come much nearer than with the first day's sword for the same swing to mean anything.
	const float Reach = GetHeldRight() == EACHeld::KnifeForward ? 118.0f : (HasClip(TEXT("Atk_Cut")) ? 178.0f : 115.0f);
	if (!bShot && Attack.Lunge > 0.0f && Distance > Reach)
	{
		const float Step = FMath::Min(Attack.Lunge, Distance - Reach);
		AddActorWorldOffset(ToPlayer.GetSafeNormal2D() * Step, true);
		Distance = FVector::Dist2D(Player->GetActorLocation(), GetActorLocation());
	}

	const FVector Muzzle = RightItemPoint(4.9f, 17.0f);
	if (bShot)
	{
		UACSoundBank::Play(this, TEXT("pistol"), 0.85f, 1.06f, 0.03f);
		KickRecoil(1.0f);
		PlayClip(TEXT("Pistol_Fire"), 0.03f, 0.2f, false, true);   // the kick, over the aiming stance
	}

	// A bullet stops at whatever stands between them: a chimney, a wardrobe, a wall. (Until Nov 12 it did not,
	// and there was nowhere on the roof to stand that he could not hit.)
	bool bCovered = false;
	FVector CoverPoint = FVector::ZeroVector;
	const FVector Chest = Player->GetActorLocation() + FVector(0, 0, 30.0f);
	if (bShot)
	{
		FCollisionQueryParams Path(SCENE_QUERY_STAT(ACBulletPath), false, this);
		Path.AddIgnoredActor(Player);
		FHitResult Wall;
		if (GetWorld()->LineTraceSingleByChannel(Wall, Muzzle, Chest, ECC_Visibility, Path) && !Cast<AACEnemy>(Wall.GetActor()))
		{
			bCovered = true;
			CoverPoint = Wall.ImpactPoint;
		}
	}

	EACAttackResult Result = EACAttackResult::Missed;
	// the blade's own reach decides a hit, not the old sword range (his note 27)
	const float HitRange = (!bShot && GetHeldRight() == EACHeld::KnifeForward) ? FMath::Min(Attack.Range, Reach + 34.0f) : Attack.Range;
	if (Distance <= HitRange && !bCovered)
	{
		Result = Player->ReceiveAttack(this, Attack, bLast);
	}
	SetGlint(false);
	bTellShown = false;
	bLastParried = Result == EACAttackResult::Parried;
	bLastBlocked = Result == EACAttackResult::Blocked;
	if (bLastParried && !bShot)
	{
		// Her blade is stopped: she is thrown back off it (the clip from just after its own contact, 0.17 s in).
		PlayClip(TEXT("Atk_Parried"), 0.05f, 0.3f, false, false, 0.17f);
	}

	if (bShot && Combat)
	{
		// The bullet is a line of light for two frames: to his guard if he met it, into the cover if something stood
		// between them, past where he was if he stepped out of its line, to his chest if it found him.
		const FVector Guard = Player->GetActorLocation() + Player->GetActorForwardVector() * 42.0f + FVector(0, 0, 44.0f);
		const FVector Past = Chest + (Chest - Muzzle).GetSafeNormal() * 1400.0f;
		Combat->Tracer(Muzzle, bCovered ? CoverPoint : (bLastParried ? Guard : (Result == EACAttackResult::Missed ? Past : Chest)));
		if (bCovered)
		{
			Combat->Sparks(CoverPoint, Muzzle - CoverPoint, 10, 380.0f);
			UACSoundBank::Play(this, TEXT("thud_wood"), 0.9f, 1.0f, 0.08f);
		}
		else if (Result == EACAttackResult::Missed)
		{
			UACSoundBank::Play(Player, TEXT("whizz"), 0.8f, 1.0f, 0.08f);
		}
		if (bLastParried)
		{
			Combat->BulletCut(Guard, Muzzle - Guard);   // L1: bent air, skittering sparks, embers that light the floor
			UACSoundBank::Play(this, TEXT("ricochet"), 0.9f, 1.0f, 0.06f);
		}
	}

	if (Mode == EACEnemyMode::Flinch || Mode == EACEnemyMode::Down || bIsDormant)
	{
		return;   // the answer to this blow already took the turn away (a riposte, a bullet sent back)
	}

	SetMode(EACEnemyMode::Recover);
	ModeTime = Attack.Recover;

	if (Result == EACAttackResult::Parried)
	{
		if (Combat && !bShot)
		{
			Combat->Clash(FMath::Lerp(Player->LeftItemPoint(12.0f), RightItemPoint(52.0f), 0.2f), Attack.bHeavy || bLast || Player->bLastParryPerfect,
				UACCombatSubsystem::ThrownOff(GetActorLocation(), Player->GetActorLocation()));
		}
		++ParriedCount;
		// A blow met exactly costs her more.
		Spend((Attack.bHeavy ? 2.0f : 1.0f) + (Player->bLastParryPerfect ? 0.5f : 0.0f), ACLookFor(Attack.Kind).Clash);
	}
	else if (Result == EACAttackResult::Blocked)
	{
		// Stopped on a guard that was simply up: the string goes on, and she has spent a little of herself on it.
		if (Combat && !bShot)
		{
			Combat->Clash(FMath::Lerp(Player->LeftItemPoint(12.0f), RightItemPoint(52.0f), 0.2f), Attack.bHeavy, UACCombatSubsystem::ThrownOff(GetActorLocation(), Player->GetActorLocation()));
		}
		Spend(0.5f, ACLookFor(Attack.Kind).Clash);
	}
	else
	{
		// A blow that lands or whiffs ends the string: the player gets room to breathe.
		AttackIndex = RunLength;
		if (bRepeatStringOnHit && Result == EACAttackResult::Hit && !bCountering)
		{
			--StringIndex;   // the same string comes again
		}
		if (Result == EACAttackResult::Missed && !bShot)
		{
			Spend(1.0f, ACLookFor(Attack.Kind).Through);   // a blade that finds nothing costs her too: he was not there
		}
		if (Combat)
		{
			// Hold the frame on the hit for a breath, then cut back.
			Combat->EndExchange(Result == EACAttackResult::Hit ? 0.30f : 0.10f);
		}
	}
}

void AACEnemy::Fall()
{
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	Health = 0.0f;
	EndTurn();
	SetGlint(false);
	if (bSpentBreaks || Body == EACBody::Wife)   // Vee always kneels: her last words follow on her knees (Nov 13: she died, then knelt)
	{
		// She has nothing left: to her knees, and there she stays until the scene moves on.
		bSpent = true;
		BrokenClash = EACPose::Reel;
		UACSoundBank::Play(this, TEXT("kneel"), 0.9f);
		SetMode(EACEnemyMode::Broken);
		ModeTime = 30.0f;
		PlayClip(TEXT("Fall_Knees"), 0.1f, 0.3f, true);
	}
	else
	{
		SetMode(EACEnemyMode::Down);
		// Heard when the body meets the floor, not when the clip starts.
		GetWorldTimerManager().SetTimer(FallSoundTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			UACSoundBank::Play(this, TEXT("fall"), 0.8f, 1.0f, 0.06f);
		}), 0.55f, false);
		if (!PlayClip(TEXT("Death_A"), 0.08f, 0.3f, true))
		{
			ShowPose(EACPose::Down);
		}
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (Combat)
	{
		Combat->EndExchange(0.3f);
	}
}

bool AACEnemy::IsOpen() const
{
	if (Mode == EACEnemyMode::Down || bIsDormant || bSpent)
	{
		return false;
	}
	if (bRanged || Mode == EACEnemyMode::Broken || Mode == EACEnemyMode::Flinch || Mode == EACEnemyMode::Recover)
	{
		return true;
	}
	const FACAttack* Blow = CurrentAttack();
	return Mode == EACEnemyMode::Windup && !bTellShown && !(Blow && Blow->bHeavy);
}

EACAttackResult AACEnemy::TakeBlow(AACPlayer* From, float Damage, float PostureDamage, bool bCrush)
{
	if (Mode == EACEnemyMode::Down || bIsDormant || bSpent)
	{
		return EACAttackResult::Missed;
	}
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	const double T = Now();
	bAwake = true;
	const FVector Away = From ? (GetActorLocation() - From->GetActorLocation()).GetSafeNormal2D() : -GetActorForwardVector();
	if (bRanged)
	{
		// A man with a pistol has no guard against a blade.
		TakeShot(Damage, UACCombatSubsystem::StruckAt(this, Away), Away);
		return EACAttackResult::Hit;
	}

	// What she is doing decides what his blade finds.
	const FACAttack* Blow = CurrentAttack();
	const bool bEarly = Mode == EACEnemyMode::Windup && !bTellShown && !(Blow && Blow->bHeavy);   // still drawing back: it stops her
	const bool bCommitted = Mode == EACEnemyMode::Windup && !bEarly;                             // past that: she takes it and hers still comes
	// Standing ready she stops anything, the finishing blow too; that one costs her guard most of what it has.
	const bool bGuarded = Mode == EACEnemyMode::Idle || Mode == EACEnemyMode::Approach;

	if (bGuarded)
	{
		BlocksInARow = T - LastBlockStamp < 1.6 ? BlocksInARow + 1 : 1;
		LastBlockStamp = T;
		if (!PlayClip(TEXT("Guard_Hit"), 0.04f, 0.22f))
		{
			PlayClip(TEXT("Atk_Parried"), 0.05f, 0.25f, false, false, 0.17f);   // the same giving of ground as when her own blow is thrown off
		}
		AddActorWorldOffset(Away * 26.0f, true);
		Spend(PostureDamage, EACPose::E_Clash);
		if (Mode != EACEnemyMode::Broken && BlocksInARow >= 2 && Combat && Combat->RequestAttack(this))
		{
			BeginCounter();
		}
		return EACAttackResult::Blocked;
	}

	Health -= Mode == EACEnemyMode::Broken ? Damage * 1.5f : Damage;
	UACSoundBank::Play(this, TEXT("cut"), 1.0f, 1.0f, 0.05f);
	Grunt(TEXT("hurt"), 0.8f, 0.6f);
	if (Combat)
	{
		Combat->Blood(UACCombatSubsystem::StruckAt(this, Away), Away, bCrush ? 16 : 12, bCrush ? 380.0f : 320.0f);   // a blow that lands, not one met
	}
	AddActorWorldOffset(Away * (bCrush ? 55.0f : 28.0f), true);
	if (Health <= 0.0f)
	{
		Fall();
		return EACAttackResult::Hit;
	}
	if (bCommitted)
	{
		return EACAttackResult::Hit;   // it cut her, and her own blow is still on its way
	}
	if (Mode == EACEnemyMode::Broken)
	{
		if (!PlayClip(TEXT("Hit_Front"), 0.05f, 0.2f))
		{
			PlayClip(TEXT("Hit_Light"), 0.05f, 0.2f);
		}
		return EACAttackResult::Hit;   // still broken: the clock of that runs on
	}
	// Open, or caught drawing back: his blow stops whatever she was doing.
	if (Mode == EACEnemyMode::Windup && Combat)
	{
		Combat->EndExchange(0.15f);
	}
	EndTurn();
	SetGlint(false);
	bTellShown = false;
	BlocksInARow = 0;
	Mode = EACEnemyMode::Idle;   // so that the flinch below always starts its clip afresh
	SetMode(EACEnemyMode::Flinch);
	ModeTime = bCrush ? 0.66f : 0.50f;
	if (bCrush)
	{
		if (!PlayClip(TEXT("Hit_Hard"), 0.05f, 0.25f))
		{
			if (!PlayClip(TEXT("Hit_Front"), 0.05f, 0.25f))   // as the accused (Nov 13): Hit_Heavy made bodies vanish
			{
				PlayClip(TEXT("Hit_Heavy"), 0.05f, 0.25f);
			}
		}
	}
	return EACAttackResult::Hit;
}

void AACEnemy::TakeRiposte(float PostureDamage)
{
	if (Mode == EACEnemyMode::Down || bIsDormant)
	{
		return;
	}
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	if (bRanged)
	{
		const double Before = HurtReal;
		if (bRoofRules && MaxPosture > 0.0f && FleeHealth >= 0.0f)
		{
			// His own bullet does not end the fight (his play of it: "I parried Axon's last shot and it ended the fight"):
			// it hurts him to within a point of giving up at most, and it is what breaks his guard. The end is Clyde's.
			PostureDamage = FMath::Min(PostureDamage, FMath::Max(Health - FleeHealth - 1.0f, 0.0f));
		}
		if (PostureDamage >= 1.5f)   // (less than a whole steady shot's worth left: it only wears his guard)
		{
			TakeShot(PostureDamage, UACCombatSubsystem::StruckAt(this, -GetActorForwardVector()), -GetActorForwardVector());   // his own bullet comes back
		}
		if (HurtReal != Before)
		{
			HurtKind = 3;   // the bar says whose bullet it was
		}
		if (bRoofRules && MaxPosture > 0.0f && Mode != EACEnemyMode::Down && !bIsDormant && !bFled)
		{
			HurtReal = FPlatformTime::Seconds();
			HurtKind = 3;
			Spend(2.5f, EACPose::Reel);
			if (Mode == EACEnemyMode::Broken)
			{
				PlayClip(TEXT("Fall_Knees"), 0.08f, 0.3f, true);
			}
		}
		return;
	}
	Posture += PostureDamage;
	UACSoundBank::Play(this, TEXT("hit"), 0.8f, 1.15f, 0.05f);
	EndTurn();
	if (MaxPosture > 0.0f && Posture >= MaxPosture)
	{
		BrokenClash = EACPose::Reel;
		SetMode(EACEnemyMode::Broken);
		ModeTime = BrokenTime;
	}
	else
	{
		SetMode(EACEnemyMode::Flinch);
		ModeTime = 0.55f;
	}
	if (Combat)
	{
		Combat->EndExchange(CVarACCutTail.GetValueOnGameThread());
	}
}

void AACEnemy::TakeShot(float Damage, const FVector& Where, const FVector& Direction)
{
	if (bImmuneToShots || Mode == EACEnemyMode::Down || bIsDormant || bSpent)
	{
		return;   // spent (on her knees) as TakeBlow has it: a shot then fell her again, kneel and all
	}
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	bAwake = true;
	if (bCrawling)
	{
		return;   // down and dragging himself away: Clyde does not finish him here
	}
	if (bLegsOnly)
	{
		// His note 24 (Nov 13 night): Axon turns every shot away (he was taught this too: "You taught me this"),
		// all but one low, to the legs, which drops him.
		const float Feet = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		if (Where.Z - Feet > 80.0f)
		{
			if (Combat)
			{
				Combat->Clash(RightItemPoint(30.0f), false, (-Direction.GetSafeNormal2D() * 0.866f + FVector::UpVector * 0.5f).GetSafeNormal());
			}
			UACSoundBank::Play(this, TEXT("ricochet"), 0.85f, 1.05f, 0.06f);
			PlayClip(TEXT("Guard_Hit"), 0.04f, 0.22f, false, true);
			TurnedAwayReal = FPlatformTime::Seconds();   // the HUD marks his legs again, and the tip says why
			return;
		}
		UACSoundBank::Play(this, TEXT("bullet_hit"), 1.0f, 1.0f, 0.05f);
		// his line is cut off by the shot (his note: "he just overlaps himself"): the voice stops, he cries out, then the sorries
		UACSoundBank::StopVoice(this);
		PendingLine.Reset();
		Grunt(TEXT("hurt"), 1.0f, 0.0f);
		if (Combat)
		{
			Combat->Blood(Where, Direction, 10, 300.0f);
			Combat->EndExchange(0.2f);
		}
		EndTurn();
		bCrawling = true;
		CrawlStamp = Now();
		CrawlStart = GetActorLocation();
		CrawlLeg = 0;
		CrawlStuckFor = 0.0f;
		bCrawlDoorOpened = false;
		CrawlLastWay = FVector::ZeroVector;
		// already nearer the next point than the first is (shot in the doorway): he does not go back into the room for it
		while (CrawlLeg + 1 < CrawlPath.Num()
			&& FVector::Dist2D(CrawlStart, CrawlPath[CrawlLeg + 1]) < FVector::Dist2D(CrawlPath[CrawlLeg], CrawlPath[CrawlLeg + 1]))
		{
			++CrawlLeg;
		}
		HurtReal = FPlatformTime::Seconds();
		HurtKind = 1;
		Hold(EACHeld::None, EACHeld::None);   // the pistol is dropped
		PlayClip(TEXT("Fall_Knees"), 0.06f, 0.3f, true);
		UACSoundBank::Play(this, TEXT("fall"), 0.5f);
		return;
	}
	if (!bRanged && (Mode == EACEnemyMode::Idle || Mode == EACEnemyMode::Approach) && Damage < 1.5f)
	{
		// She has a blade and the hands to use it: standing ready she knocks a plain shot away, as he does hers.
		// It wears her guard. A steady shot, or one that finds her open, is another matter.
		if (Combat)
		{
			// Knocked back the way it came, a little upward.
			Combat->Clash(RightItemPoint(40.0f), false, (-Direction.GetSafeNormal2D() * 0.866f + FVector::UpVector * 0.5f).GetSafeNormal());
		}
		UACSoundBank::Play(this, TEXT("ricochet"), 0.8f, 1.1f, 0.06f);
		if (!PlayClip(TEXT("Guard_Hit"), 0.04f, 0.22f))
		{
			PlayClip(TEXT("Atk_Parried"), 0.05f, 0.25f, false, false, 0.17f);
		}
		Spend(1.0f, EACPose::E_Clash);
		// Shot at twice running, she does not stand there for a third: she comes in.
		const double T = Now();
		BlocksInARow = T - LastBlockStamp < 2.2 ? BlocksInARow + 1 : 1;
		LastBlockStamp = T;
		if (Mode != EACEnemyMode::Broken && BlocksInARow >= 2)
		{
			const AACPlayer* Shooter = FindPlayer();
			const bool bInReach = Shooter && FVector::Dist2D(Shooter->GetActorLocation(), GetActorLocation()) <= EngageRange + 70.0f;
			if (bInReach && Combat && Combat->RequestAttack(this))
			{
				BeginCounter();
			}
			else if (!bInReach)
			{
				BlocksInARow = 0;
				RushUntil = T + 1.6;
				SetMode(EACEnemyMode::Approach);
			}
		}
		return;
	}
	if (bRanged && bRoofRules && MaxPosture > 0.0f && Damage < 1.5f && Mode != EACEnemyMode::Broken && Mode != EACEnemyMode::Flinch && !IsReloading())
	{
		// The roof as one system with the bedroom (his play of it, 23:10: "Axon fight doesn't feel like a real fight like
		// Vee"). Braced, he turns a plain shot away, as he did in the bedroom and as she does ("You taught me this"), and
		// it wears his guard as it wears hers. A bullet knocked back at him wears it most. When it breaks he is down on a
		// knee for a few seconds: run in with the knife, or shoot, and it counts double. That is the fight: press, meet
		// his shots, break him, finish.
		if (Combat)
		{
			Combat->Clash(RightItemPoint(30.0f), false, (-Direction.GetSafeNormal2D() * 0.866f + FVector::UpVector * 0.5f).GetSafeNormal());
		}
		UACSoundBank::Play(this, TEXT("ricochet"), 0.85f, 1.05f, 0.06f);
		PlayClip(TEXT("Guard_Hit"), 0.04f, 0.22f, false, true);
		TurnedAwayReal = FPlatformTime::Seconds();
		Spend(1.0f, EACPose::Reel);
		if (Mode == EACEnemyMode::Broken)
		{
			PlayClip(TEXT("Fall_Knees"), 0.08f, 0.3f, true);
		}
		return;
	}
	// The roof (his play, Nov 15 evening: "he dies way too quick, the fight is too easy": the trigger held won it). Braced in
	// his stance a plain shot only grazes him; a steady shot, his own bullet sent back, or one that finds him reloading
	// counts whole. So the fight is won as its tip says: knock his bullet away, then answer it.
	const bool bOpenToPlain = Mode == EACEnemyMode::Broken || IsReloading();   // (not while he reels: the test hand kept him reeling to the end, five seconds)
	const bool bWhole = Damage >= 1.5f || bOpenToPlain || PlainShotScale >= 0.999f;
	Health -= (Mode == EACEnemyMode::Broken ? Damage * 2.0f : Damage) * (bWhole ? 1.0f : FMath::Clamp(PlainShotScale, 0.0f, 1.0f));
	HurtReal = FPlatformTime::Seconds();
	HurtKind = Damage >= 1.5f ? 2 : (bWhole ? 1 : 0);
	UACSoundBank::Play(this, TEXT("bullet_hit"), bWhole ? 1.0f : 0.6f, bWhole ? 1.0f : 1.15f, 0.05f);
	Grunt(TEXT("hurt"), 0.8f, bWhole ? 0.6f : 0.25f);
	// (not on the shot that makes him give up: the film cuts on it, and the spray was left hanging in the next shot,
	// beside Clyde; his play of it, 23:10: "I saw blood coming off of me for some reason despite parrying it")
	const bool bYields = FleeHealth >= 0.0f && Health <= FleeHealth;
	if (Combat && !bYields)
	{
		Combat->Blood(Where, Direction, bWhole ? 16 : 9, bWhole ? 420.0f : 260.0f);   // the way the bullet was going
	}

	if (FleeHealth >= 0.0f && Health <= FleeHealth)
	{
		// Hurt enough: he runs. The film will find him again.
		bFled = true;
		Say(TEXT(""));
		if (Combat)
		{
			Combat->EndExchange(0.2f);
		}
		SetDormant(true);
		return;
	}
	if (Health <= 0.0f)
	{
		Fall();
		return;
	}
	if (bRoofRules && !bQuickened && GetFightLeft01() <= 0.5f)
	{
		Quicken();   // half of what he can take is gone: he stops being careful
	}
	// A steady shot (one answered out of a blow just slipped, worth double) or his own bullet sent back staggers a
	// man with a pistol: his string is over. An ordinary hit hurts and shows, and his aim holds. Until Nov 12
	// any hit broke his aim, and the roof was won by holding the trigger: he never fired a shot.
	// (On the roof a plain shot that catches him reloading staggers him too: that is the opening it is.)
	const bool bStaggers = !bRanged || Damage >= 1.5f || (bRoofRules && IsReloading() && Mode != EACEnemyMode::Flinch);
	if (!bStaggers)
	{
		PlayClip(TEXT("Hit_Light"), 0.04f, 0.2f, false, true);   // the upper body takes it, over whatever he is doing
		return;
	}
	if (Mode == EACEnemyMode::Broken)
	{
		PlayClip(TEXT("Hit_Light"), 0.04f, 0.2f, false, true);   // down on a knee with his guard gone: he takes it there; the clock of that runs on
		return;
	}
	if (bRanged || Mode == EACEnemyMode::Idle || Mode == EACEnemyMode::Approach || Mode == EACEnemyMode::Recover)
	{
		if (Mode == EACEnemyMode::Windup && Combat)
		{
			Combat->EndExchange(0.15f);
		}
		EndTurn();
		SetGlint(false);
		SetMode(EACEnemyMode::Flinch);
		ModeTime = bRanged ? 0.60f : FlinchTime;
	}
}
