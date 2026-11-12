#pragma once

#include "CoreMinimal.h"
#include "ACSettings.h"

class SACMenuSurface;
class UWorld;

/**
 * What a menu is told by the person in front of it: where the pointer is, that it clicked, and which way they
 * steered. While a menu is up one unseen widget covers the picture and owns the mouse and the keyboard; the game's
 * own bindings hear nothing.
 *
 * The first menus borrowed the game's keys, and the human found what that does on Nov 12: "I clicked settings and
 * it started the game" (a click was also the game's fire button, which was also "begin"), "the mouse control over
 * UI is abyssmal", "Why are u binding menu options to keys... who does that."
 */
class FACMenuInput
{
public:
	static FACMenuInput& Get();

	/** Puts the surface over the picture and gives it the mouse and keys, or takes it away again. */
	void Show(UWorld* World, bool bShow);
	bool IsShown() const { return Surface.IsValid(); }

	/** The pointer, in pixels of the game picture. False until it has moved over the picture. */
	bool Point(FVector2D& Out) const { Out = Position; return bHasPoint; }
	/** True once for each click since the last call. */
	bool TakeClick();
	/** The next steer since the last call (arrows, W A S D, Enter, Escape, the pad). False when there is none. */
	bool TakeKey(EACMenuKey& Out);
	/** True if the pointer moved since the last call: a pointer that lies still must not fight the arrow keys. */
	bool TakeMoved();

	// --- written by the surface
	FVector2D Position = FVector2D::ZeroVector;
	bool bHasPoint = false;
	bool bMoved = false;
	int32 Clicks = 0;
	TArray<EACMenuKey> Keys;

private:
	TSharedPtr<SACMenuSurface> Surface;
	TWeakObjectPtr<UWorld> Shown;
};
