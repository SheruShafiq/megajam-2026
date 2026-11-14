#pragma once

#include "CoreMinimal.h"
#include "ACExtra.h"
#include "ACCrowd.generated.h"

/**
 * One of the firm, in the last charge (the 114; lane/charge, Nov 14). A background body (the human's four Meshy
 * figures, by the "Crowd" tag) that can walk, turn its head, draw, and fall. It has no mind of its own: AACCharge
 * thinks for all of them at once, so a hundred cost one tick.
 */
UCLASS()
class ASCHARGED_API AACCrowd : public AACExtra
{
	GENERATED_BODY()

public:
	AACCrowd();
	virtual void BeginPlay() override;

	/** Walk (or jog) this way this frame, at up to this speed. Zero stands still. */
	void Steer(const FVector& Direction, float Speed, bool bFaceMove);
	/** Stop walking and stop colliding: the body is down. */
	void GoDown();
	/** The eyes' glow, 0 out to 1 lit (eased by the caller). */
	void SetEyes(float Lit);
};
