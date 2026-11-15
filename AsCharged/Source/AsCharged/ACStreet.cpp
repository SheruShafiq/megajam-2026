// The street the night opens on (claude-street2, Nov 15): the first take of his cut, the night the court never saw.
// Clyde steps off the bus at the end of his street, on a call from the agency, refusing; he cuts the call and walks
// home. At his door the night cuts into the kitchen as it opened before. It runs inside the Home beat (the beat
// numbers do not change); a map without Mark_StreetBus, or ac.Street 0, opens in the kitchen as before.
#include "ACDirector.h"
#include "ACPlayer.h"
#include "ACGameMode.h"
#include "ACSoundBank.h"
#include "ACTuning.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarACStreet(TEXT("ac.Street"), 1,
	TEXT("1: the night opens on the street, off the bus, and he walks to his door. 0: it opens in the kitchen (the old opening)."));
static TAutoConsoleVariable<float> CVarACStreetDoor(TEXT("ac.StreetDoor"), 170.0f,
	TEXT("How close (cm) to his door the walk ends and the night cuts into the kitchen."));
static TAutoConsoleVariable<float> CVarACStreetCallDelay(TEXT("ac.StreetCallDelay"), 1.5f,
	TEXT("Seconds after he steps off the bus (and the bus pulls away) before the handler's first line."));
static TAutoConsoleVariable<float> CVarACStreetCallGap(TEXT("ac.StreetCallGap"), 0.6f,
	TEXT("Seconds of silence after a handler's line; after Clyde's two thirds of it, and a full second before \"I won't do it\"."));
static TAutoConsoleVariable<float> CVarACStreetDoorHold(TEXT("ac.StreetDoorHold"), 1.2f,
	TEXT("Seconds after the hang-up before the door lets the night cut in: the door waits for the call, never cuts a line."));
static TAutoConsoleVariable<float> CVarACStreetReadRate(TEXT("ac.StreetReadRate"), 0.065f,
	TEXT("Seconds a line stays up per letter while it has no recording yet (the call shown, not heard)."));

namespace
{
	struct FStreetLine { const TCHAR* Who; const TCHAR* Words; const TCHAR* Voice; };
	// claude-sound's lines (Handoff/sound/lane/street_call.md); each plays its recording once it is in the sound bank.
	const FStreetLine StreetCall[] = {
		{ TEXT("HANDLER"), TEXT("You're off the bus. Good. You've read it."), TEXT("vo_s_offbus") },
		{ TEXT("CLYDE"), TEXT("I read it."), TEXT("vo_s_read") },
		{ TEXT("HANDLER"), TEXT("Then you know why it's you. Nobody else gets that close."), TEXT("vo_s_close") },
		{ TEXT("CLYDE"), TEXT("Find someone else."), TEXT("vo_s_someone") },
		{ TEXT("HANDLER"), TEXT("There is no one else. There's you, and there's tomorrow morning."), TEXT("vo_s_morning") },
		{ TEXT("CLYDE"), TEXT("I won't do it. No matter what."), TEXT("vo_s_wont") },
		{ TEXT("HANDLER"), TEXT("\"No matter what\" is a big thing to say on an open street, Clyde."), TEXT("vo_s_open") },
		{ TEXT("CLYDE"), TEXT("Then don't make me say it twice."), TEXT("vo_s_twice") },
		{ TEXT("HANDLER"), TEXT("Go home. Eat something. Kiss your wife. We'll talk when you've slept on it."), TEXT("vo_s_wife") },
		{ TEXT("CLYDE"), TEXT("We won't."), TEXT("vo_s_wont2") },
	};
	constexpr int32 StreetLines = UE_ARRAY_COUNT(StreetCall);
}

/** Whether the night opens on the street (the slate names it). */
bool ACStreetOn()
{
	return CVarACStreet.GetValueOnGameThread() != 0;
}

namespace
{

	FName FirstSound(const UObject* Context, std::initializer_list<const TCHAR*> Names)
	{
		for (const TCHAR* Name : Names)
		{
			if (UACSoundBank::Exists(Context, Name))
			{
				return Name;
			}
		}
		return NAME_None;
	}
}

bool AACDirector::EnterStreet()
{
	bStreet = false;
	AACPlayer* Player = Accused();
	if (!Player || CVarACStreet.GetValueOnGameThread() == 0 || !Find(TEXT("Mark_StreetBus")) || !Find(TEXT("Mark_StreetDoor")))
	{
		return false;
	}
	bStreet = true;
	StreetLine = 0;
	StreetClock = 0.0f;
	StreetNextAt = CVarACStreetCallDelay.GetValueOnGameThread();
	Place(Player, TEXT("Mark_StreetBus"));
	Player->ResetForTake(Player->GetActorTransform());
	Player->Hold(EACHeld::None, EACHeld::None);
	Player->SetAgency(EACAgency::Walk);
	CutToPlayer();
	// the street's air and the bus pulling away; no music until the kitchen
	UACSoundBank::Music(this, NAME_None, 0.0f, 0.5f);
	const FName Air = FirstSound(this, { TEXT("amb_street"), TEXT("amb_roof") });
	UACSoundBank::Ambience(this, Air, 0.45f, 0.5f);
	const FName Bus = FirstSound(this, { TEXT("bus_away") });
	if (!Bus.IsNone())
	{
		UACSoundBank::Play(this, Bus, 0.7f);
	}
	return true;
}

bool AACDirector::TickStreet(float Step)
{
	if (!bStreet)
	{
		return false;
	}
	AACPlayer* Player = Accused();
	const AActor* Door = Find(TEXT("Mark_StreetDoor"));
	if (!Player || !Door)
	{
		bStreet = false;
		return false;
	}
	StreetClock += Step;
	Hint = StreetClock < 9.0f ? TEXT("W A S D walk   MOUSE look   SHIFT hurry") : TEXT("");
	// his play, Nov 15: "in the street I need to know where my house is, so that I don't get distracted into other
	// places or lose my way": the mark the hall uses for the stair, over his own door, all the way there
	GoalMarker = Door->GetActorLocation() + FVector(0, 0, 230.0f);
	GoalLabel = TEXT("Home");

	// the call: one line at a time, never over itself; a line with no recording yet is shown for its reading time
	if (StreetLine <= StreetLines && StreetClock >= StreetNextAt && !UACSoundBank::IsSpeaking(this) && FPlatformTime::Seconds() >= VoiceEndsAt)
	{
		if (StreetLine < StreetLines)
		{
			const FStreetLine& Row = StreetCall[StreetLine];
			float Hold = FMath::Max(1.6f, FCString::Strlen(Row.Words) * CVarACStreetReadRate.GetValueOnGameThread());
			if (UACSoundBank::Exists(this, Row.Voice))
			{
				Speak(Row.Who, Row.Words, Row.Voice);
				Hold = UACSoundBank::Duration(this, Row.Voice);
			}
			else
			{
				Say(Row.Who, Row.Words);
			}
			const float Gap = CVarACStreetCallGap.GetValueOnGameThread();
			const bool bClyde = FCString::Strcmp(Row.Who, TEXT("CLYDE")) == 0;
			StreetNextAt = StreetClock + Hold + (bClyde ? Gap * 0.67f : Gap);
			if (StreetLine == 4)
			{
				StreetNextAt += 0.4f;   // a beat before "I won't do it. No matter what."
			}
			if (StreetLine == StreetLines - 1)
			{
				StreetNextAt = StreetClock + Hold + 0.3f;   // "We won't." and the click
			}
		}
		else
		{
			// he cuts the call; the rest of the walk is the street's
			const FName Click = FirstSound(this, { TEXT("phone_hangup"), TEXT("sfx_s_hangup") });
			if (!Click.IsNone())
			{
				UACSoundBank::Play(this, Click, 0.6f);
			}
			ClearText();
			StreetNextAt = StreetClock;   // from here: when the call ended
		}
		++StreetLine;
	}

	// the walk ends at his door: the night cuts in once the call is over and a breath has passed (a door reached
	// early, at a run, waits for the refusal; the self-play goes in once the call is over)
	const bool bCallDone = StreetLine > StreetLines && StreetClock >= StreetNextAt + CVarACStreetDoorHold.GetValueOnGameThread();
	const bool bAtDoor = FVector::Dist2D(Player->GetActorLocation(), Door->GetActorLocation()) < CVarACStreetDoor.GetValueOnGameThread();
	// his play, Nov 15: he opens his own door (F), and comes in by the front door to walk the hall to the kitchen,
	// not set down inside it. The test hand goes straight in, as before.
	bool bOpens = false;
	if (bCallDone && bAtDoor && !bAutoPlay)
	{
		bOpens = Pressed(TEXT("F  open the door"));
	}
	else if (Prompt == TEXT("F  open the door"))
	{
		Prompt.Reset();
		bWaitingForButton = false;
	}
	if (bCallDone && (bOpens || bAutoPlay))
	{
		bStreet = false;
		ClearText();
		Hint.Reset();
		GoalLabel.Reset();
		const bool bFront = !bAutoPlay && Find(TEXT("Mark_HomeFront")) != nullptr;
		Place(Player, bFront ? TEXT("Mark_HomeFront") : TEXT("Mark_HomeEnter"));
		bHomeEntering = bFront;
		Player->ResetForTake(Player->GetActorTransform());
		if (AACGameMode* GameMode = GetWorld()->GetAuthGameMode<AACGameMode>())
		{
			GameMode->SetCheckpoint(Player->GetActorTransform());
		}
		CutToPlayer();
		const FName DoorSound = FirstSound(this, { TEXT("door") });
		if (!DoorSound.IsNone())
		{
			UACSoundBank::Play(this, DoorSound, 0.5f);
		}
		StepIndex = 0;
		StepTime = 0.0f;
		BeatClock = 0.0f;
		bHomeMusicOut = false;
		Score();   // the kitchen's music and room
	}
	return true;
}
