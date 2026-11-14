#include "ACCrowd.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AACCrowd::AACCrowd()
{
	// The tag gives the body one of his four background figures (ACFighter::SetBody), mixed by name.
	Tags.Add(TEXT("Crowd"));
	Body = EACBody::Faceless;
	StartPose = TEXT("Idle");
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->GravityScale = 1.0f;
	Move->bRunPhysicsWithNoController = true;   // no controller: AACCharge steers them all
	Move->PrimaryComponentTick.bStartWithTickEnabled = true;
	Move->MaxWalkSpeed = 160.0f;
	Move->MaxAcceleration = 1400.0f;
	Move->BrakingDecelerationWalking = 1200.0f;
	Move->RotationRate = FRotator(0, 540.0f, 0);
	Move->bOrientRotationToMovement = false;
	bUseControllerRotationYaw = false;
}

void AACCrowd::BeginPlay()
{
	Super::BeginPlay();   // AACExtra stops its feet; these walk
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->SetComponentTickEnabled(true);
	Move->SetMovementMode(MOVE_Walking);
}

void AACCrowd::Steer(const FVector& Direction, float Speed, bool bFaceMove)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (Move->MovementMode == MOVE_None)
	{
		return;
	}
	Move->MaxWalkSpeed = FMath::Max(Speed, 1.0f);
	Move->bOrientRotationToMovement = bFaceMove;
	if (!Direction.IsNearlyZero() && Speed > 1.0f)
	{
		AddMovementInput(Direction.GetSafeNormal2D(), 1.0f);
	}
}

void AACCrowd::GoDown()
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->StopMovementImmediately();
	Move->DisableMovement();
	Move->SetComponentTickEnabled(false);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AACCrowd::SetEyes(float Lit)
{
	EyesLit = FMath::Clamp(Lit, 0.0f, 1.0f);
}
