#pragma once

#include "CoreMinimal.h"
#include "ACFighter.h"
#include "ACExtra.generated.h"

/**
 * A body that only stands where it is put, on one pose: the judge, the gallery,
 * anyone the film needs in the frame who does not fight. The director can repose it.
 */
UCLASS()
class ASCHARGED_API AACExtra : public AACFighter
{
	GENERATED_BODY()

public:
	AACExtra();
	virtual void BeginPlay() override;

	/** A pose name from Poses/fighter.json. */
	UPROPERTY(EditAnywhere, Category = "AC") FName StartPose = TEXT("Idle");
	UPROPERTY(EditAnywhere, Category = "AC") EACHeld RightHeld = EACHeld::None;
	UPROPERTY(EditAnywhere, Category = "AC") EACHeld LeftHeld = EACHeld::None;
};
