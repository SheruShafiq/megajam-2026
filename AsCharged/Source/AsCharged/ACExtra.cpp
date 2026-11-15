#include "ACExtra.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ACAnim.h"

AACExtra::AACExtra()
{
	PrimaryActorTick.bCanEverTick = false;
	GetCharacterMovement()->GravityScale = 0.0f;                       // stands exactly where it is put
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	GetCharacterMovement()->PrimaryComponentTick.bStartWithTickEnabled = false;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	AutoPossessAI = EAutoPossessAI::Disabled;
}

void AACExtra::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->DisableMovement();
	Hold(RightHeld, LeftHeld);
	ShowPose(ACPoseByName(StartPose));
	// the court's watchers (no tag; the judge has his): each breathes on its own clock, never in step with the next
	if (Tags.Num() == 0 && GetMesh())
	{
		if (UACAnimInstance* Motion = Cast<UACAnimInstance>(GetMesh()->GetAnimInstance()))
		{
			const FRandomStream Own(static_cast<int32>(GetTypeHash(GetFName())));
			Motion->SetIdleClock(Own.FRandRange(0.0f, 7.5f), Own.FRandRange(0.8f, 1.2f));
		}
	}
}
