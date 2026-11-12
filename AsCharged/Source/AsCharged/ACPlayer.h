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
	Parry,          // the press is live
	ParryRecover,   // the press met nothing: a short wait before the next
	Deflect,        // a parry landed: held pose
	Stagger,
	Dead,
};

/** How much of the accused the player holds. In court and in the fragments: one button, no body. */
UENUM()
enum class EACAgency : uint8
{
	None,
	Walk,
	Fight,
};

/** The accused. Heavy, slow, over the shoulder. One button answers every blow. */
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
	void InputAim(bool bDown);
	void InputSprint(bool bDown);
	void InputFire();
	void InputParry();

	/** An enemy's blow arrives now. Answers whether it was parried. */
	EACAttackResult ReceiveAttack(AACEnemy* From, const FACAttack& Attack, bool bLastOfString);

	/** Back to the start of the scene for another take. */
	void ResetForTake(const FTransform& Start);

	void SetAgency(EACAgency NewAgency);
	/** The sword is out: a parried string is answered with a cut, a parried bullet goes back. */
	void DrawSword();
	void SheatheSword();
	bool IsSwordOut() const { return bSwordOut; }
	void SetMeter(float Value) { Meter = FMath::Clamp(Value, 0.0f, 1.0f); }
	EACAgency GetAgency() const { return Agency; }

	bool IsAiming() const { return bAiming; }
	/** The parry button was pressed and is still live right now. */
	bool IsParryLive() const;
	/** How long a press holds the guard, in seconds: the tuning value, what retakes have earned, and the ease of the blow coming in. */
	float ParryWindow() const;
	/** Set by whoever is winding up: the ease of that blow. */
	float IncomingEase = 0.0f;
	/** Real seconds since he was last struck (for the HUD's flash). */
	float SinceHitReal() const { return static_cast<float>(FPlatformTime::Seconds() - HitRealStamp); }
	bool IsDead() const { return Mode == EACPlayerMode::Dead; }
	int32 GetHealth() const { return Health; }
	int32 GetMaxHealth() const { return MaxHealth; }
	float GetMeter() const { return Meter; }
	EACPlayerMode GetMode() const { return Mode; }

	/** Scene rules. Phase one of the duel: he will not raise the gun at her. */
	UPROPERTY(EditAnywhere, Category = "AC") bool bGunAllowed = true;
	UPROPERTY(EditAnywhere, Category = "AC") bool bMeterEnabled = true;

	/** Last parry timing, for the HUD while tuning: seconds between the press and the blow (negative: no press). */
	float LastParryLead = -1.0f;
	double LastParryStamp = 0.0;
	bool bLastParryGood = false;
	/** Pressed as the blow landed (within a few frames): worth more. */
	bool bLastParryPerfect = false;
	/** Counted for the test hand's report: blows met and blows taken since play began. */
	int32 ParriedTotal = 0;
	int32 StruckTotal = 0;
	/** "He will not." */
	double RefuseStamp = -100.0;
	double ShotStamp = -100.0;

	UPROPERTY(VisibleAnywhere, Category = "AC") TObjectPtr<USpringArmComponent> Boom;
	UPROPERTY(VisibleAnywhere, Category = "AC") TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, Category = "AC") TObjectPtr<UPointLightComponent> MuzzleLight;

	UPROPERTY(EditAnywhere, Category = "AC|Move") float WalkSpeed = 170.0f;
	UPROPERTY(EditAnywhere, Category = "AC|Move") float SprintSpeed = 360.0f;
	UPROPERTY(EditAnywhere, Category = "AC|Move") float AimSpeed = 95.0f;
	UPROPERTY(EditAnywhere, Category = "AC|Gun") float FireInterval = 0.55f;
	UPROPERTY(EditAnywhere, Category = "AC|Gun") float GunDamage = 1.0f;
	UPROPERTY(EditAnywhere, Category = "AC") int32 MaxHealth = 5;

protected:
	virtual void OnStrideKey(int32 Step, int32 Count) override;

private:
	void SetMode(EACPlayerMode NewMode);
	void TakeHit(AACEnemy* From, const FACAttack& Attack);
	void Die();
	double Now() const;

	EACPlayerMode Mode = EACPlayerMode::Free;
	EACAgency Agency = EACAgency::Fight;
	double ModeStamp = 0.0;
	double ParryPressStamp = -100.0;
	double LastHitStamp = -100.0;
	double LastFireStamp = -100.0;
	double InvulnerableUntil = 0.0;
	int32 Health = 5;
	float Meter = 0.0f;
	float AimBlend = 0.0f;
	float RecoilPitch = 0.0f;
	bool bAiming = false;
	bool bSwordOut = false;
	double RiposteStamp = -100.0;
	double HitRealStamp = -100.0;
	bool bSprinting = false;
	FVector2D MoveInput = FVector2D::ZeroVector;
	EACAttackKind ParryKind = EACAttackKind::Cut;   // which guard the parry shows: the one that answers the incoming blow
};
