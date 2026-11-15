#pragma once

#include "CoreMinimal.h"
#include "ACFighter.h"
#include "ACTypes.h"
#include "ACPlayer.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UPointLightComponent;
class AACEnemy;

UENUM()
enum class EACPlayerMode : uint8
{
	Free,
	Guard,      // the guard is up and held; its first moments stop a blow dead (the parry)
	GuardHit,   // a blow landed on the held guard: a beat in which he can only hold
	Deflect,    // a blow was met in time: the attacker is thrown off, and the next move is his to choose
	Stagger,
	Dead,
	Attack,     // a blow of his own is in the air
	Dodge,      // a quick step out of the line
};

/** How much of the accused the player holds. In court and in the fragments: one button, no body. */
UENUM()
enum class EACAgency : uint8
{
	None,
	Walk,
	Fight,
};

/** What his hands are doing the work with. The scene decides what he has; where he has two, he chooses. */
UENUM()
enum class EACTool : uint8
{
	Knife,    // the knife in his left hand is his guard; the pistol in his right fires where the scene lets it (the human's
	          // choice, Nov 12: "parrying bullets away with your knife sounds AWESOME"). This is how he fights everywhere.
	Sword,    // the first day's drawn sword: he cuts and guards. Left for the last charge until that is remade.
	Pistol,   // the pistol raised and aimed, no guard: not used by the film any more (ac.Tool pistol)
};

/**
 * The accused, in the player's hands. Until Nov 12 he had one verb, a button pressed on time, and the human
 * called it what it was ("player agency looks and feels non existent"). Now he acts:
 *
 *   primary     left mouse / right trigger    the right hand. sword: a cut, and the next press chains (three in a run)
 *                                             pistol: fire (six rounds; R reloads)    where the scene forbids it: he will not
 *   secondary   right mouse / left trigger    the left hand. sword or sheath: the guard, held. Raised just before a blow
 *                                             lands it throws the blow off (the parry). pistol raised: aim
 *   step        Space / A                     a quick step where he is heading (back, if nowhere): nothing touches him
 *                                             mid-step. A blow that passes him holds the frame, and his next shot is steady
 *
 * Nothing here takes the camera or moves him by itself. A cut turns him to the nearest enemy in front of where he
 * means to go and steps him into reach; that is all the help he gets.
 */
UCLASS()
class ASCHARGED_API AACPlayer : public AACFighter
{
	GENERATED_BODY()

public:
	AACPlayer();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// Input, forwarded by the controller.
	void InputMove(const FVector2D& Value);
	void InputLook(const FVector2D& Degrees);
	void InputSprint(bool bDown);
	void InputPrimary();
	void InputSecondary(bool bDown);
	void InputDodge();
	void InputReload();
	/** The test hands: the guard raised for a moment (a tap), the pistol raised, a shot. */
	void InputParry();
	void InputAim(bool bDown);
	void InputFire();

	/** An enemy's blow arrives now. Answers whether it was parried, blocked, or landed. */
	EACAttackResult ReceiveAttack(AACEnemy* From, const FACAttack& Attack, bool bLastOfString);

	/** Back to the start of the scene for another take. */
	void ResetForTake(const FTransform& Start);

	void SetAgency(EACAgency NewAgency);
	void UseTool(EACTool NewTool);
	/** His keys (Nov 13 night): the right mouse raises the pistol whatever is in the other hand; Space is the knife's guard. */
	void InputAimHold(bool bDown);
	void InputGuard(bool bDown);
	EACTool GetTool() const { return bSwordOut ? EACTool::Sword : (bPistolUp ? EACTool::Pistol : EACTool::Knife); }
	void DrawSword() { UseTool(EACTool::Sword); }
	void SheatheSword() { UseTool(EACTool::Knife); }
	bool IsSwordOut() const { return bSwordOut; }
	void SetMeter(float Value) { Meter = FMath::Clamp(Value, 0.0f, 1.0f); }
	EACAgency GetAgency() const { return Agency; }

	bool IsAiming() const { return bAiming || bForceAim; }
	/** The court's exhibits (his note 14, Nov 13 night): he is put in over the shoulder, pistol up, on the mark; he
	 *  cannot walk, only look and fire. */
	bool bForceAim = false;
	/** The guard went up a moment ago and would stop a blow dead right now. */
	bool IsParryLive() const;
	bool IsGuarding() const { return Mode == EACPlayerMode::Guard || Mode == EACPlayerMode::GuardHit; }
	/** A blow has just passed him: his next shot is steady. (For the HUD.) */
	bool IsSteady() const;
	/** He is mid-step and nothing can touch him right now. */
	bool IsSlipLive() const;
	/** How long a raised guard stops a blow dead, in seconds: the tuning value, what retakes have earned, and the ease of the blow coming in. */
	float ParryWindow() const;
	/** Set by whoever is winding up: the ease of that blow. */
	float IncomingEase = 0.0f;
	/** Real seconds since he was last struck (for the HUD's flash). */
	float SinceHitReal() const { return static_cast<float>(FPlatformTime::Seconds() - HitRealStamp); }
	float SinceFireReal() const { return static_cast<float>(FPlatformTime::Seconds() - FireRealStamp); }
	bool IsSprinting() const { return bSprinting; }
	/** Real seconds of his last primary press (a shot, a cut): the Workprint's notes rub out a verb once it is done. */
	double PrimaryRealStamp = -100.0;
	double ParryInputReal = -100.0;   // his last press of the knife key
	/** What struck him last (idea 77: the director's note on a retake names it). */
	EACAttackKind LastStruckKind = EACAttackKind::Cut;
	bool bLastStruckBehind = false;
	bool bLastStruckByShot = false;
	double FireRealStamp = -100.0;
	double HitConfirmRealStamp = -100.0;   // his shot found someone
	FVector ForcedAimAt = FVector::ZeroVector;   // an exhibit: the pistol turns toward this (the one on their knees)
	float SinceHitConfirmReal() const { return static_cast<float>(FPlatformTime::Seconds() - HitConfirmRealStamp); }
	bool IsDead() const { return Mode == EACPlayerMode::Dead; }
	int32 GetHealth() const { return Health; }
	int32 GetMaxHealth() const { return MaxHealth; }
	float GetMeter() const { return Meter; }
	/** How worn the held guard is: 0 fresh, 1 it gives way. */
	float GetGuardWear() const { return GuardWear; }
	/** Rounds in the pistol, and how far a reload has come (0 none running, up to 1). */
	int32 GetRounds() const { return Rounds; }
	int32 GetMaxRounds() const { return MaxRounds; }
	float GetReload01() const;
	EACPlayerMode GetMode() const { return Mode; }

	/** Scene rules. Phase one of the duel: he will not raise the gun at her. */
	UPROPERTY(EditAnywhere, Category = "AC") bool bGunAllowed = true;
	UPROPERTY(EditAnywhere, Category = "AC") bool bMeterEnabled = true;
	/** A scene keeps the gun out of his coat whatever he is doing (the 114: its own shots, the sawn-off; lane/charge). */
	bool bGunInHand = false;
	/** A scene has him carry the gun raised (his Aim pose) without aiming: no aiming camera, no slower walk (the 114's sawn-off). */
	bool bCarryAim = false;

	/** Last parry timing, for the HUD while tuning: seconds between the press and the blow (negative: no press). */
	float LastParryLead = -1.0f;
	double LastParryStamp = 0.0;
	bool bLastParryGood = false;
	/** Raised as the blow landed (within a few frames): worth more. */
	bool bLastParryPerfect = false;
	/** Counted for the test hand's report: blows met and blows taken since play began. */
	int32 ParriedTotal = 0;
	int32 StruckTotal = 0;
	int32 BlockedTotal = 0;
	int32 DodgedTotal = 0;
	int32 LandedTotal = 0;
	/** "He will not." */
	double RefuseStamp = -100.0;
	double ShotStamp = -100.0;
	/** Above 0: his clips play at this rate instead of ac.PlayerPace (a story take at its own speed, P8). */
	float PaceOverride = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "AC") TObjectPtr<USpringArmComponent> Boom;
	UPROPERTY(VisibleAnywhere, Category = "AC") TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, Category = "AC") TObjectPtr<UPointLightComponent> MuzzleLight;

	UPROPERTY(EditAnywhere, Category = "AC|Move") float WalkSpeed = 170.0f;
	UPROPERTY(EditAnywhere, Category = "AC|Move") float SprintSpeed = 360.0f;
	UPROPERTY(EditAnywhere, Category = "AC|Move") float AimSpeed = 95.0f;
	UPROPERTY(EditAnywhere, Category = "AC|Move") float GuardSpeed = 120.0f;
	UPROPERTY(EditAnywhere, Category = "AC|Gun") float FireInterval = 0.55f;
	UPROPERTY(EditAnywhere, Category = "AC|Gun") float GunDamage = 1.0f;
	UPROPERTY(EditAnywhere, Category = "AC|Gun") int32 MaxRounds = 6;
	UPROPERTY(EditAnywhere, Category = "AC|Gun") float ReloadTime = 0.9f;   // 1.5 felt like half speed (his note, Nov 14 evening)
	UPROPERTY(EditAnywhere, Category = "AC") int32 MaxHealth = 5;

protected:
	virtual void OnStrideKey(int32 Step, int32 Count) override;

private:
	friend class FACIntegrationStateTest;
	void SetMode(EACPlayerMode NewMode);
	void TakeHit(AACEnemy* From, const FACAttack& Attack);
	void Die();
	double Now() const;
	/** Driven back along the ground (a blow taken, or stopped on the guard): never off his feet, never off a roof. */
	void Shove(const FVector& Away, float Speed);

	/** The enemy a blow or a guard should turn to: the nearest one in front of where he means to go. */
	AACEnemy* FindTarget(float Within, float HalfAngleDegrees) const;
	FVector WishDirection() const;
	void BeginMove(int32 Index);
	void LandMove();
	void RaiseGuard();
	bool Fire();   // false: he was busy and the press is worth keeping
public:
	// A jolt of the camera (A1): Strength about 1 for a landed cut, 0.6 a shot, 1.6 a heavy blow. Scaled by ac.Kick.
	/** A missed shot marks the room: a hole, sparks, a lamp put out (his note 38). */
	void RoomTakesShot(const FHitResult& Hit);
	bool bHolstered = false;      // the pistol is under his coat (his second play)
	double LastWantGun = -100.0;
	void Kick(float Strength);
private:
	float KickAmount = 0.0f;
	FVector2D KickDirection = FVector2D::ZeroVector;
	/** C2 (his question, Nov 15: "Dynamic camera? Intelligent camera adjusting according to moment?"): the lens punches in on
	 *  an exact parry or a bullet cut (1 at the hit, gone in a third of a second), widens a little at a run, and the camera
	 *  turns gently to keep a committed attacker in frame when he has left the mouse alone. ac.Punch, ac.RunWiden, ac.CamAssist. */
	float PunchAmount = 0.0f;
	float RunWidenBlend = 0.0f;
	double LookInputReal = -100.0;

	EACPlayerMode Mode = EACPlayerMode::Free;
	EACAgency Agency = EACAgency::Fight;
	double ModeStamp = 0.0;
	double ParryPressStamp = -100.0;
	double GuardPressStamp = -100.0;   // when the guard button last went down
	double ParryLockUntil = 0.0;       // a parry that met nothing: no press buys its moments again before this
	bool bFreshPress = false;          // that press has not been spent on a guard yet
	bool bParryOpen = false;           // the moments bought by the last press are still running
	double GuardTapUntil = -100.0;     // a tap from a test hand: the guard comes down by itself then
	double LastHitStamp = -100.0;
	double LastFireStamp = -100.0;
	double FirePressStamp = -100.0;    // a pistol press not yet obeyed (he was busy); kept for FireKept seconds
	static constexpr double FireKept = 0.6;
	double InvulnerableUntil = 0.0;
	int32 Health = 5;
	float Meter = 0.0f;
	float AimBlend = 0.0f;
	float RecoilPitch = 0.0f;
	float GuardWear = 0.0f;
	bool bAiming = false;
	bool bSwordOut = false;
	bool bPistolUp = false;
	bool bGuardHeld = false;
	bool bSprinting = false;
	double HitRealStamp = -100.0;
	FVector2D MoveInput = FVector2D::ZeroVector;
	FVector2D LastMoveInput = FVector2D::ZeroVector;   // the last direction asked for, kept a moment (a step is pressed after the key)
	double LastMoveStamp = -100.0;
	EACAttackKind ParryKind = EACAttackKind::Cut;      // which guard shows: the one that answers the incoming blow

	// His own blow.
	int32 MoveIndex = -1;
	bool bMoveLanded = false;
	bool bMoveSwung = false;
	bool bRiposte = false;             // this blow answers one just thrown off: it finds her open and counts double
	double PrimaryStamp = -100.0;      // the last press of the primary button (a press ahead of time is kept a moment)
	double DeflectedStamp = -100.0;
	TWeakObjectPtr<AACEnemy> MoveTarget;
	FVector MoveStep = FVector::ZeroVector;   // ground still to cover before the blade arrives
	float MoveToLand = 0.3f;

	// The step.
	FVector DodgeDirection = FVector::ForwardVector;
	double DodgeStamp = -100.0;
	double SteadyUntil = -100.0;       // a blow just passed him: until then his next shot is steady and counts double
	int32 Rounds = 6;
	double ReloadStamp = -100.0;       // when the reload under way began; negative: none
	uint32 CasingGeneration = 0;   // a scene change cancels shells from preceding shots
	void BeginReload();
};
