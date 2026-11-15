#include "ACMenuSurface.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Widgets/SLeafWidget.h"

/** Covers the picture, draws nothing, and hears everything. */
class SACMenuSurface : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SACMenuSurface) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&) {}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(16.0, 16.0); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&, FSlateWindowElementList&, int32 LayerId, const FWidgetStyle&, bool) const override { return LayerId; }
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FCursorReply OnCursorQuery(const FGeometry&, const FPointerEvent&) const override { return FCursorReply::Cursor(EMouseCursor::Default); }

	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		Place(Geometry, Event);
		return FReply::Handled();
	}

	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		Place(Geometry, Event);
		if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			++FACMenuInput::Get().Clicks;
		}
		else if (Event.GetEffectingButton() == EKeys::RightMouseButton)
		{
			FACMenuInput::Get().Keys.Add(EACMenuKey::Back);
		}
		return FReply::Handled().SetUserFocus(AsShared(), EFocusCause::Mouse);
	}

	virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		return OnMouseButtonDown(Geometry, Event);   // a fast second click is a click
	}

	virtual FReply OnMouseWheel(const FGeometry&, const FPointerEvent& Event) override
	{
		FACMenuInput::Get().Keys.Add(Event.GetWheelDelta() > 0.0f ? EACMenuKey::Up : EACMenuKey::Down);
		return FReply::Handled();
	}

	virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& Event) override
	{
		const FKey Key = Event.GetKey();
		TArray<EACMenuKey>& Keys = FACMenuInput::Get().Keys;
		if (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up) { Keys.Add(EACMenuKey::Up); }
		else if (Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down) { Keys.Add(EACMenuKey::Down); }
		else if (Key == EKeys::Left || Key == EKeys::A || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left) { Keys.Add(EACMenuKey::Left); }
		else if (Key == EKeys::Right || Key == EKeys::D || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right) { Keys.Add(EACMenuKey::Right); }
		else if (Event.IsRepeat()) { return FReply::Handled(); }   // only steering repeats when held
		else if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) { Keys.Add(EACMenuKey::Accept); }
		else if (Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right) { Keys.Add(EACMenuKey::Back); }
		else if (Key == EKeys::E || Key == EKeys::PageDown || Key == EKeys::Gamepad_RightShoulder) { Keys.Add(EACMenuKey::PageNext); }
		else if (Key == EKeys::Q || Key == EKeys::PageUp || Key == EKeys::Gamepad_LeftShoulder) { Keys.Add(EACMenuKey::PagePrev); }
		else if (Key == EKeys::Tab) { Keys.Add(Event.IsShiftDown() ? EACMenuKey::PagePrev : EACMenuKey::PageNext); }   // Tab turns the page
		else if (Key == EKeys::Gamepad_FaceButton_Top) { Keys.Add(EACMenuKey::Apply); }   // pad Y: the sheet's one APPLY
		else if (Key == EKeys::F || Key == EKeys::Gamepad_FaceButton_Left) { Keys.Add(EACMenuKey::Mode); }
		else if (Key == EKeys::R) { Keys.Add(EACMenuKey::Reset); }
		else if (Key == EKeys::C || Key == EKeys::Gamepad_RightTrigger) { Keys.Add(EACMenuKey::CompareDown); }
		return FReply::Handled();
	}

	virtual FReply OnKeyUp(const FGeometry&, const FKeyEvent& Event) override
	{
		if (Event.GetKey() == EKeys::C || Event.GetKey() == EKeys::Gamepad_RightTrigger)
		{
			FACMenuInput::Get().Keys.Add(EACMenuKey::CompareUp);
		}
		return FReply::Handled();
	}

private:
	void Place(const FGeometry& Geometry, const FPointerEvent& Event)
	{
		// The widget covers the game picture; its own space times its scale is the picture's pixels.
		FACMenuInput& Input = FACMenuInput::Get();
		const FVector2D Here = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()) * Geometry.Scale;
		if (!Input.bHasPoint || !Here.Equals(Input.Position, 0.5))
		{
			Input.bMoved = true;
		}
		Input.Position = Here;
		Input.bHasPoint = true;
	}
};

FACMenuInput& FACMenuInput::Get()
{
	static FACMenuInput Input;
	return Input;
}

void FACMenuInput::Show(UWorld* World, bool bShow)
{
	UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
	APlayerController* Hands = World ? World->GetFirstPlayerController() : nullptr;
	if (bShow == IsShown() && (!bShow || Shown.Get() == World))
	{
		// It is up already. Something else may have taken the keys (a click outside, a window change): take them back.
		if (bShow && Surface.IsValid() && !Surface->HasKeyboardFocus() && FSlateApplication::Get().IsActive())
		{
			FSlateApplication::Get().SetKeyboardFocus(Surface, EFocusCause::SetDirectly);
		}
		return;
	}
	if (Surface.IsValid())
	{
		if (UWorld* Old = Shown.Get())
		{
			if (UGameViewportClient* OldViewport = Old->GetGameViewport())
			{
				OldViewport->RemoveViewportWidgetContent(Surface.ToSharedRef());
			}
		}
		Surface.Reset();
	}
	Clicks = 0;
	Keys.Reset();
	bMoved = false;
	if (!bShow || !Viewport || !Hands)
	{
		if (Hands)
		{
			Hands->bShowMouseCursor = false;
			Hands->SetInputMode(FInputModeGameOnly());
			// his note 27 (Nov 13 night, a streamed display): the mouse is held inside the game's window at all times
			if (Viewport)
			{
				Viewport->SetMouseLockMode(EMouseLockMode::LockAlways);
				Viewport->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown);
			}
		}
		Shown.Reset();
		return;
	}
	Surface = SNew(SACMenuSurface);
	Viewport->AddViewportWidgetContent(Surface.ToSharedRef(), 1000);
	Shown = World;
	Hands->bShowMouseCursor = true;
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Surface);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
	Hands->SetInputMode(Mode);
}

bool FACMenuInput::TakeClick()
{
	if (Clicks > 0)
	{
		--Clicks;
		return true;
	}
	return false;
}

bool FACMenuInput::TakeKey(EACMenuKey& Out)
{
	if (Keys.Num() > 0)
	{
		Out = Keys[0];
		Keys.RemoveAt(0);
		return true;
	}
	return false;
}

bool FACMenuInput::TakeMoved()
{
	const bool bWas = bMoved;
	bMoved = false;
	return bWas;
}
