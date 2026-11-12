#include "ACExtra.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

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
}
