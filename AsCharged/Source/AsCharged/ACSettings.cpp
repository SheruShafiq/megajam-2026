#include "ACSettings.h"
#include "ACDirector.h"

#include "ACCombatSubsystem.h"
#include "ACGameMode.h"
#include "ACSoundBank.h"
#include "ACTuning.h"
#include "ACUpscale.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "RenderUtils.h"
#include "Rendering/SlateRenderer.h"

namespace
{
	const TCHAR* Section = TEXT("AsCharged.Settings");
	enum { PagePicture, PageDisplay, PageCalibration, PageSound, PageControls, PagePlay };
	const float ScalePercents[] = { 100.0f, 83.0f, 77.0f, 67.0f, 58.0f, 50.0f, 33.0f };
	const int32 FrameLimits[] = { 0, 30, 60, 90, 120, 144, 165, 240 };
	// No vendor names (Official Rules 15d); the live "On this machine" line is added by ApplyUpscale.
	const TCHAR* UpscalerHelp = TEXT("AI upscaling renders fewer pixels and rebuilds the full picture with a neural network on your graphics card's AI cores: higher frame rates, sharper than the engine's own upscaler.");
	const TCHAR* FrameGenHelp = TEXT("Frame generation adds generated frames between rendered ones, on the newest graphics cards: smoother motion, with low-latency mode switched on alongside so the controls stay quick.");

	void SetCVar(const TCHAR* Name, float NewValue)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Var->Set(NewValue, ECVF_SetByCode);
		}
	}

	bool HasCVar(const TCHAR* Name)
	{
		return IConsoleManager::Get().FindConsoleVariable(Name) != nullptr;
	}

	APostProcessVolume* LookVolume(UWorld* World)
	{
		if (World)
		{
			for (TActorIterator<APostProcessVolume> It(World); It; ++It)
			{
				if (It->bUnbound)
				{
					return *It;
				}
			}
		}
		return nullptr;
	}

	TArray<FIntPoint>& Resolutions()
	{
		static TArray<FIntPoint> List;
		if (List.Num() == 0)
		{
			TArray<FIntPoint> Found;
			UKismetSystemLibrary::GetSupportedFullscreenResolutions(Found);
			Found.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X * A.Y > B.X * B.Y; });
			for (const FIntPoint& Size : Found)
			{
				if (List.Num() < 9 && Size.Y >= 720)
				{
					List.AddUnique(Size);
				}
			}
		}
		return List;
	}
}

FString FACSetting::ShownAt(float At) const
{
	switch (Kind)
	{
	case EACSettingKind::Choice:
		return Choices.IsValidIndex(FMath::RoundToInt(At)) ? Choices[FMath::RoundToInt(At)] : FString();
	case EACSettingKind::Slider:
		// a step under one is shown to its tenths (mouse speed 1.3, not 1.30)
		return (FMath::IsNearlyEqual(Step, FMath::RoundToFloat(Step)) ? FString::Printf(TEXT("%d"), FMath::RoundToInt(At)) : FString::Printf(TEXT("%.1f"), At)) + Unit;
	case EACSettingKind::Action:
		return TEXT("do it");
	default:
		return FString();
	}
}

namespace
{
	/** What the Quality preset puts on a line it sets; false for a line it leaves alone. One table for applying and editing. */
	bool PresetValue(FName Id, int32 Index, float& Out)
	{
		static const FName Groups[] = { TEXT("shadows"), TEXT("lighting"), TEXT("reflections"), TEXT("post"), TEXT("effects"), TEXT("textures"), TEXT("shading") };
		static const float Scales[] = { 5.0f, 3.0f, 1.0f, 0.0f, 0.0f };
		Index = FMath::Clamp(Index, 0, 4);
		for (const FName& Group : Groups)
		{
			if (Id == Group)
			{
				Out = static_cast<float>(Index);
				return true;
			}
		}
		if (Id == TEXT("scale")) { Out = Scales[Index]; return true; }
		if (Id == TEXT("rays")) { Out = Index >= 4 ? 2.0f : (Index >= 3 ? 1.0f : 0.0f); return true; }
		if (Id == TEXT("rayshadows")) { Out = Index >= 4 ? 1.0f : 0.0f; return true; }
		if (Id == TEXT("haze")) { Out = Index >= 1 ? 1.0f : 0.0f; return true; }
		if (Id == TEXT("aa")) { Out = Index >= 1 ? 3.0f : 2.0f; return true; }
		return false;
	}
}

bool FACSettings::bDisplayWaiting = false;
double FACSettings::DisplayQuietUntil = 0.0;

FACSettings& FACSettings::Get()
{
	static FACSettings Instance;
	return Instance;
}

FACSetting* FACSettings::Find(FName Id)
{
	return Table.FindByPredicate([Id](const FACSetting& Setting) { return Setting.Id == Id; });
}

float FACSettings::Value(FName Id, float Fallback) const
{
	const FACSetting* Setting = Table.FindByPredicate([Id](const FACSetting& Entry) { return Entry.Id == Id; });
	return Setting ? Setting->Value : Fallback;
}

FACSetting& FACSettings::Add(int32 Page, FName Id, const TCHAR* Label, const TCHAR* Help)
{
	FACSetting& Setting = Table.AddDefaulted_GetRef();
	Setting.Page = Page;
	Setting.Id = Id;
	Setting.Label = Label;
	Setting.Help = Help;
	return Setting;
}

FACSetting& FACSettings::AddChoice(int32 Page, FName Id, const TCHAR* Label, std::initializer_list<const TCHAR*> Names, int32 DefaultIndex, const TCHAR* Help)
{
	FACSetting& Setting = Add(Page, Id, Label, Help);
	Setting.Kind = EACSettingKind::Choice;
	for (const TCHAR* Name : Names)
	{
		Setting.Choices.Add(Name);
	}
	Setting.Min = 0.0f;
	Setting.Max = static_cast<float>(Setting.Choices.Num() - 1);
	Setting.Step = 1.0f;
	Setting.Value = Setting.Default = static_cast<float>(DefaultIndex);
	return Setting;
}

FACSetting& FACSettings::AddSlider(int32 Page, FName Id, const TCHAR* Label, float Min, float Max, float Step, float DefaultValue, const TCHAR* Unit, const TCHAR* Help)
{
	FACSetting& Setting = Add(Page, Id, Label, Help);
	Setting.Kind = EACSettingKind::Slider;
	Setting.Min = Min;
	Setting.Max = Max;
	Setting.Step = Step;
	Setting.Unit = Unit;
	Setting.Value = Setting.Default = DefaultValue;
	return Setting;
}

void FACSettings::Build()
{
	Table.Reset();
	PageNames = { TEXT("PICTURE"), TEXT("DISPLAY"), TEXT("CALIBRATION"), TEXT("SOUND"), TEXT("CONTROLS"), TEXT("PLAY") };
	const auto Quality = [this](float) { MarkCustom(); ApplyQuality(); };
	const auto Look = [this](float) { ApplyLook(); };
	const auto Sound = [this](float) { ApplySound(); };
	const auto Levels = { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Ultra"), TEXT("Extreme") };
	const auto OffOn = { TEXT("Off"), TEXT("On") };
	const auto InEditor = []() { return GIsEditor ? FString(TEXT("not while running in the editor")) : FString(); };

	// No brand names in anything the player reads (Official Rules 15d: no trademarks in a submission).
	// The features keep their names in the entry form and the dev log, where they belong.
	// ------------------------------------------------------------------ picture
	AddChoice(PagePicture, TEXT("preset"), TEXT("Quality"), { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Ultra"), TEXT("Extreme"), TEXT("Custom") }, 3,
		TEXT("Sets everything on this page. Low suits laptops; Ultra is what the film was lit on; Extreme adds the heaviest ray tracing (up to a minute to prepare the first time)."))
		.Apply = [this](float NewValue) { ApplyPreset(FMath::RoundToInt(NewValue)); };

	// The help under these two ends with a live "On this machine" line, refreshed in ApplyUpscale.
	FACSetting& Upscaler = AddChoice(PagePicture, TEXT("upscaler"), TEXT("Upscaler"), { TEXT("Engine"), TEXT("AI upscaling") }, 1, UpscalerHelp);
	Upscaler.Apply = [this](float) { ApplyUpscale(); };
	Upscaler.Blocked = []() { return ACUpscale::WhyNot(); };   // says which: the card, the driver, or this build (his play, Nov 15 ~22:00)

	// his play, Nov 15 evening: "locked at 60 fps; it jumps to 120 only when I open another window": generated frames
	// under vertical sync halve the frames the game draws, and stand down when the window loses focus. Off by default
	// (the parry is timed by hand); on, the engine's vertical sync stands aside for the generator's own pacing.
	FACSetting& FrameGen = AddChoice(PagePicture, TEXT("framegen"), TEXT("Frame generation"), OffOn, 0, FrameGenHelp);
	FrameGen.Apply = [this](float NewValue) { ACUpscale::SetFrameGen(NewValue > 0.5f); ApplyUpscale(); ApplyDisplay(false); };
	FrameGen.Blocked = []() { return ACUpscale::FrameGenWhyNot(); };

	AddChoice(PagePicture, TEXT("scale"), TEXT("Render scale"),
		{ TEXT("100%  native"), TEXT("83%"), TEXT("77%"), TEXT("67%  quality"), TEXT("58%  balanced"), TEXT("50%  performance"), TEXT("33%  ultra performance") }, 0,
		TEXT("How much of the screen's size is actually rendered before the upscaler fills in the rest. Lower is faster and a little softer. With AI upscaling, 100% gains no speed and gives the cleanest edges."))
		.Apply = [this](float) { MarkCustom(); ApplyUpscale(); };

	FACSetting& Rays = AddChoice(PagePicture, TEXT("rays"), TEXT("Ray tracing"), { TEXT("Off"), TEXT("On"), TEXT("On, with hit lighting") }, 1,
		TEXT("Light and reflections traced against the real shapes of the set, not an approximation of them: truer bounce light, mirrors and standing water that hold the lamps. Hit lighting is the truest and the heaviest, and prepares for up to a minute the first time it is switched on."));
	Rays.Apply = Quality;
	Rays.Blocked = []() { return IsRayTracingEnabled() ? FString() : FString(TEXT("this card or driver has no ray tracing")); };

	FACSetting& RayShadows = AddChoice(PagePicture, TEXT("rayshadows"), TEXT("Ray traced shadows"), OffOn, 0,
		TEXT("Shadows traced ray by ray: soft where the light is wide, sharp where it is small. Costs more than the standard shadows."));
	RayShadows.bAdvanced = true;
	RayShadows.Apply = Quality;
	RayShadows.Blocked = []() { return IsRayTracingEnabled() ? FString() : FString(TEXT("this card or driver has no ray tracing")); };

	FACSetting& AntiAlias = AddChoice(PagePicture, TEXT("aa"), TEXT("Anti-aliasing"), { TEXT("Off"), TEXT("FXAA"), TEXT("TAA"), TEXT("TSR") }, 3,
		TEXT("How stair-stepped edges are smoothed. TSR is the sharpest and steadiest. FXAA is the cheapest and the blurriest. With AI upscaling on, it does this job and needs TAA or TSR chosen here."));
	AntiAlias.bAdvanced = true;
	AntiAlias.Apply = Quality;

	const TCHAR* Groups[][3] = {
		{ TEXT("shadows"), TEXT("Shadows"), TEXT("Resolution and softness of shadows. The film is mostly shadow, so this is the one to keep high.") },
		{ TEXT("lighting"), TEXT("Bounce light"), TEXT("How carefully light that bounces off walls and floors is worked out. Low falls back to flatter, darker rooms.") },
		{ TEXT("reflections"), TEXT("Reflections"), TEXT("Quality of what polished floors, brass, the mirror and standing water show.") },
		{ TEXT("post"), TEXT("Lens effects"), TEXT("Quality of bloom around lamps, film grain and the other things the lens adds.") },
		{ TEXT("effects"), TEXT("Effects"), TEXT("Sparks, embers and haze in the light.") },
		{ TEXT("textures"), TEXT("Textures"), TEXT("Resolution of painted surfaces and clothing. Costs video memory, not speed.") },
		{ TEXT("shading"), TEXT("Shading"), TEXT("Quality of how surfaces respond to light.") },
	};
	for (const auto& Group : Groups)
	{
		FACSetting& Setting = AddChoice(PagePicture, Group[0], Group[1], Levels, 3, Group[2]);
		Setting.bAdvanced = true;
		Setting.Apply = Quality;
	}
	FACSetting& Haze = AddChoice(PagePicture, TEXT("haze"), TEXT("Light in the air"), OffOn, 1,
		TEXT("The shaft of light in the court and the beams from windows and lamps. Off is faster and flatter."));
	Haze.bAdvanced = true;
	Haze.Apply = Quality;
	FACSetting& Blur = AddChoice(PagePicture, TEXT("blur"), TEXT("Motion blur"), OffOn, 0,
		TEXT("Off by design: the film moves in held poses and hard cuts. Here for those who want it."));
	Blur.bAdvanced = true;
	Blur.Apply = Look;
	for (const auto& Lens : { MakeTuple(TEXT("grain"), TEXT("Film grain")), MakeTuple(TEXT("vignette"), TEXT("Vignette")), MakeTuple(TEXT("bloom"), TEXT("Bloom")) })
	{
		FACSetting& Setting = AddSlider(PagePicture, Lens.Get<0>(), Lens.Get<1>(), 0.0f, 200.0f, 10.0f, 100.0f, TEXT("%"),
			TEXT("Part of the film's look. 100 is as it was graded; 0 removes it."));
		Setting.bAdvanced = true;
		Setting.Apply = Look;
	}

	// ------------------------------------------------------------------ display
	FACSetting& Window = AddChoice(PageDisplay, TEXT("window"), TEXT("Window"), { TEXT("Fullscreen"), TEXT("Borderless"), TEXT("Windowed") }, 1,
		TEXT("Borderless fills the screen and lets you switch to other programs at once. Fullscreen can be a little faster and is what HDR and variable refresh like best."));
	// His blind-play night (Nov 14): his wife tried sizes one after another; each one froze the screen while it was made and
	// her clicks queued more. A change of window or size waits for APPLY, which makes it once, at the start of the next frame.
	Window.Apply = [](float) { bDisplayWaiting = true; };
	Window.Blocked = InEditor;

	FACSetting& Size = Add(PageDisplay, TEXT("resolution"), TEXT("Resolution"), TEXT("The size of the picture sent to the display. Desktop keeps what Windows uses. To gain speed, lower Render scale on the Picture page before lowering this."));
	Size.Kind = EACSettingKind::Choice;
	Size.Choices.Add(TEXT("Desktop"));
	for (const FIntPoint& Entry : Resolutions())
	{
		Size.Choices.Add(FString::Printf(TEXT("%d x %d"), Entry.X, Entry.Y));
	}
	Size.Max = static_cast<float>(Size.Choices.Num() - 1);
	Size.Apply = [](float) { bDisplayWaiting = true; };
	Size.Blocked = InEditor;
	// (the "Apply window and size" line went into the sheet's one APPLY: his play, Nov 15 ~22:00)

	FACSetting& Sync = AddChoice(PageDisplay, TEXT("vsync"), TEXT("Vertical sync"), OffOn, 1,
		TEXT("On: no tearing, at the cost of a little delay between hand and picture. Off: the least delay; pair it with a frame limit, or with a variable refresh display."));
	Sync.Apply = [this](float) { ApplyDisplay(false); };
	Sync.Blocked = InEditor;

	FACSetting& Limit = AddChoice(PageDisplay, TEXT("limit"), TEXT("Frame limit"), { TEXT("Off"), TEXT("30"), TEXT("60"), TEXT("90"), TEXT("120"), TEXT("144"), TEXT("165"), TEXT("240") }, 0,
		TEXT("The most frames drawn each second. A limit keeps the card cool and quiet and the pace even."));
	Limit.Apply = [this](float) { ApplyDisplay(false); };
	Limit.Blocked = InEditor;

	FACSetting& Variable = Add(PageDisplay, TEXT("vrr"), TEXT("Set up for variable refresh"),
		TEXT("Variable refresh is switched on in the display and the graphics driver, not in a game. What a game can do is stay out of its way: this fills in vertical sync off and a frame limit just under the display's rate, which is what those displays want. APPLY makes it."));
	Variable.Kind = EACSettingKind::Action;
	Variable.bAdvanced = true;
	Variable.Blocked = InEditor;
	Variable.Apply = [this](float)
	{
		int32 Refresh = 60;
		FScreenResolutionArray Modes;
		if (RHIGetAvailableResolutions(Modes, false))
		{
			for (const FScreenResolutionRHI& Mode : Modes)
			{
				Refresh = FMath::Max<int32>(Refresh, Mode.RefreshRate);
			}
		}
		int32 Pick = 0;
		for (int32 Index = 1; Index < UE_ARRAY_COUNT(FrameLimits); ++Index)
		{
			if (FrameLimits[Index] <= Refresh - 3 || (Pick == 0 && Index == 2))
			{
				Pick = FrameLimits[Index] <= Refresh ? Index : Pick;
			}
		}
		EditTo(TEXT("vsync"), 0.0f);   // filled in, made by APPLY
		EditTo(TEXT("limit"), static_cast<float>(Pick));
	};

	FACSetting& Latency = AddChoice(PageDisplay, TEXT("latency"), TEXT("Low latency"), OffOn, 1,
		TEXT("Shortens the wait between a press and the picture answering it by not letting frames queue up. It matters here: the parry is a matter of a fifth of a second."));
	Latency.Apply = [](float NewValue) { SetCVar(TEXT("r.OneFrameThreadLag"), NewValue > 0.5f ? 0.0f : 1.0f); };

	FACSetting& Hdr = AddChoice(PageDisplay, TEXT("hdr"), TEXT("HDR"), OffOn, 0,
		TEXT("High dynamic range output for displays that have it. The film is graded dark with small bright lights, which is what an OLED does best: lamps and sparks get real brightness and black stays black. Set the peak on the next line to your display's."));
	Hdr.Apply = [this](float) { ApplyDisplay(false); };
	Hdr.Blocked = []()
	{
		if (GIsEditor)
		{
			return FString(TEXT("not while running in the editor"));
		}
		const UGameUserSettings* User = UGameUserSettings::GetGameUserSettings();
		return User && User->SupportsHDRDisplayOutput() ? FString() : FString(TEXT("this display or Windows setting has no HDR"));
	};
	FACSetting& Peak = AddSlider(PageDisplay, TEXT("hdrpeak"), TEXT("HDR peak brightness"), 400.0f, 2000.0f, 100.0f, 1000.0f, TEXT(" nits"),
		TEXT("The brightest your display can show. An OLED television is usually 700 to 1000; a bright mini-LED may be 1500 or more."));
	Peak.bAdvanced = true;
	Peak.Apply = [this](float) { ApplyDisplay(false); };
	Peak.Blocked = Hdr.Blocked;

	AddChoice(PageDisplay, TEXT("showfps"), TEXT("Show frame rate"), OffOn, 0,
		TEXT("A small counter in the corner while you play."));

	// ------------------------------------------------------------------ calibration
	const TCHAR* Grades[][3] = {
		{ TEXT("contrast"), TEXT("Contrast"), TEXT("The distance between dark and light. The film is graded with a little extra; 0 is that grade.") },
		{ TEXT("blacklevel"), TEXT("Black level"), TEXT("Where the dark of the film sits. Lower lets more of it fall to true black; higher lifts shadow detail out of it on a display that swallows it.") },
		{ TEXT("saturation"), TEXT("Colour"), TEXT("How strong the few colours are. 0 is the grade; all the way down is black and white.") },
		{ TEXT("temperature"), TEXT("Warmth"), TEXT("Tilts the whole picture cooler or warmer.") },
	};
	AddSlider(PageCalibration, TEXT("brightness"), TEXT("Brightness"), -50.0f, 50.0f, 5.0f, 0.0f, TEXT(""),
		TEXT("The display curve for the whole picture, lettering included. Switch the calibration card on: raise this until the second square in the dark row is just visible and the first is still black."))
		.Apply = [](float NewValue)
		{
			if (GEngine)
			{
				GEngine->DisplayGamma = 2.2f + 0.5f * NewValue / 50.0f;
			}
		};
	for (const auto& Grade : Grades)
	{
		AddSlider(PageCalibration, Grade[0], Grade[1], -50.0f, 50.0f, 5.0f, 0.0f, TEXT(""), Grade[2]).Apply = Look;
	}
	AddChoice(PageCalibration, TEXT("deepblack"), TEXT("Deep blacks"), OffOn, 1,
		TEXT("Made for OLED: the darkest tones are let fall to true black, so the dark of the film is the display switched off, not a grey haze. Turn it off on a display that loses shadow detail."))
		.Apply = Look;
	FACSetting& Card = AddChoice(PageCalibration, TEXT("card"), TEXT("Calibration card"), OffOn, 0,
		TEXT("Shows a test card over the picture: steps near black, steps near white, and the film's colours. Set brightness with it, then switch it off."));
	Card.Apply = [this](float NewValue) { bCalibrationCard = NewValue > 0.5f; };
	FACSetting& Vision = AddChoice(PageCalibration, TEXT("vision"), TEXT("Colour vision"), { TEXT("Standard"), TEXT("Deuteranope"), TEXT("Protanope"), TEXT("Tritanope") }, 0,
		TEXT("Shifts colours so that the red of the labels and the brass of the lights stay apart for eyes that confuse them."));
	Vision.Apply = [](float NewValue)
	{
		if (FSlateApplication::IsInitialized())
		{
			const int32 Kind = FMath::RoundToInt(NewValue);
			FSlateApplication::Get().GetRenderer()->SetColorVisionDeficiencyType(static_cast<EColorVisionDeficiency>(Kind), Kind == 0 ? 0 : 10, Kind != 0, false);
		}
	};

	// ------------------------------------------------------------------ sound
	const TCHAR* Faders[][3] = {
		{ TEXT("master"), TEXT("Everything"), TEXT("The level of the whole film.") },
		{ TEXT("music"), TEXT("Music"), TEXT("The score. It already steps back when the court speaks.") },
		{ TEXT("voice"), TEXT("Voice"), TEXT("Every spoken line.") },
		{ TEXT("ambience"), TEXT("Rooms"), TEXT("The air of each place: the court's hush, wind on the roof, the fire.") },
		// "sfx", not "effects": until Nov 13 this fader shared its id with the picture's effects quality (0 to 3), the
		// lookup found that one first, and every blow, step and shot played at 3 in 100 (found by measuring the mix).
		{ TEXT("sfx"), TEXT("Blades and blows"), TEXT("Steel, shots, footsteps, the gavel.") },
	};
	for (const auto& Fader : Faders)
	{
		AddSlider(PageSound, Fader[0], Fader[1], 0.0f, 100.0f, 5.0f, 100.0f, TEXT("%"), Fader[2]).Apply = Sound;
	}
	AddChoice(PageSound, TEXT("listening"), TEXT("Listening on"), { TEXT("Speakers"), TEXT("Headphones"), TEXT("Late at night") }, 0,
		TEXT("Changes the balance: Headphones pulls the rooms and the sharpest effects back a little, since nothing is between them and your ears. Late at night lowers music and blows and lifts the voice, so nothing jumps. The film's sound is a flat mix like a cinema print, so there is no surround setting to offer."))
		.Apply = Sound;
	AddChoice(PageSound, TEXT("spoken"), TEXT("Spoken lines"), OffOn, 1,
		TEXT("Off: the court is read, not heard."))
		.Apply = [](float NewValue) { CVarACVoice->Set(NewValue > 0.5f ? 1 : 0, ECVF_SetByConsole); };
	AddChoice(PageSound, TEXT("subsize"), TEXT("Line size"), { TEXT("Small"), TEXT("Standard"), TEXT("Large"), TEXT("Largest") }, 1,
		TEXT("The size of every spoken and written line under the picture."));
	AddChoice(PageSound, TEXT("unfocused"), TEXT("Sound when in the background"), OffOn, 1,
		TEXT("Whether the film keeps sounding when another window is in front."))
		.Apply = [](float NewValue) { FApp::SetUnfocusedVolumeMultiplier(NewValue > 0.5f ? 1.0f : 0.0f); };

	// ------------------------------------------------------------------ controls
	AddSlider(PageControls, TEXT("mouse"), TEXT("Mouse speed"), 0.3f, 3.0f, 0.1f, 1.0f, TEXT(""),
		TEXT("How far the camera turns for a movement of the mouse."))
		.Apply = [](float NewValue) { CVarACMouseSens->Set(NewValue, ECVF_SetByConsole); };
	AddSlider(PageControls, TEXT("stick"), TEXT("Stick speed"), 0.3f, 3.0f, 0.1f, 1.0f, TEXT(""),
		TEXT("How fast the camera turns with the right stick."));
	AddChoice(PageControls, TEXT("invert"), TEXT("Look up and down"), { TEXT("Standard"), TEXT("Inverted") }, 0,
		TEXT("Inverted: pull back to look up."));
	AddChoice(PageControls, TEXT("aimmode"), TEXT("Aiming"), { TEXT("Hold"), TEXT("Press to switch") }, 0,
		TEXT("With the pistol raised: hold the aim button, or press once to raise it and again to lower it."));
	const TCHAR* Keys[][2] = {
		{ TEXT("Walk"), TEXT("W A S D   pad: left stick") },
		{ TEXT("Look"), TEXT("MOUSE   pad: right stick") },
		{ TEXT("Right hand: the pistol, fired"), TEXT("LEFT MOUSE   pad: right trigger") },
		{ TEXT("Aim the pistol"), TEXT("RIGHT MOUSE   pad: left trigger") },
		{ TEXT("Left hand: the knife, raised on time"), TEXT("SPACE   pad: A or right shoulder") },
		{ TEXT("Reload"), TEXT("R   pad: X") },
		{ TEXT("The film's button: open, wash, go on"), TEXT("F   pad: Y") },
		{ TEXT("Hurry"), TEXT("SHIFT   pad: left stick click") },
		{ TEXT("Hold the film"), TEXT("ESC   P   pad: start") },
	};
	int32 KeyIndex = 0;
	for (const auto& Key : Keys)
	{
		FACSetting& Line = Add(PageControls, *FString::Printf(TEXT("key%d"), KeyIndex++), Key[0], TEXT("The keys are fixed in this cut of the game."));
		Line.Kind = EACSettingKind::Info;
		Line.Choices.Add(Key[1]);
	}

	// ------------------------------------------------------------------ play
	AddChoice(PagePlay, TEXT("help"), TEXT("Parry help"), { TEXT("As written"), TEXT("More"), TEXT("Most") }, 0,
		TEXT("Shows the glint before a blow earlier and holds your guard longer. The film already gives a little of this each time you fall; this gives it from the start."))
		.Apply = [this](float NewValue)
		{
			if (AACGameMode* Mode = World() ? World()->GetAuthGameMode<AACGameMode>() : nullptr)
			{
				Mode->SetAssistFloor(FMath::RoundToInt(NewValue) * 3);
			}
		};
	AddChoice(PagePlay, TEXT("timing"), TEXT("Timing readout"), OffOn, 0,
		TEXT("After each blow met, shows how many milliseconds early or late the guard went up."))
		.Apply = [](float NewValue) { CVarACShowTiming->Set(NewValue > 0.5f ? 1 : 0, ECVF_SetByConsole); };
	AddChoice(PagePlay, TEXT("hints"), TEXT("Key hints"), OffOn, 1,
		TEXT("The small line at the foot of the picture that says which keys do what."));
	AddChoice(PagePlay, TEXT("flashes"), TEXT("Flashes"), { TEXT("As written"), TEXT("Reduced") }, 0,
		TEXT("The white frame on the gavel and the red one when you are struck. Reduced makes both faint, for eyes that flashes trouble."));
	FACSetting& Everything = Add(PagePlay, TEXT("resetall"), TEXT("Put everything back"), TEXT("Fills in every setting on every page as the game shipped. Nothing changes until APPLY; leave without applying to keep what you had."));
	Everything.Kind = EACSettingKind::Action;
	Everything.Apply = [this](float) { EditDefaults(-1); };

	AddShorts();
}

void FACSettings::AddShorts()
{
	// One plain line each: what it does, in the player's words. No brand names (Official Rules 15d).
	const TCHAR* Lines[][2] = {
		{ TEXT("preset"), TEXT("Sets every picture option below at once.") },
		{ TEXT("upscaler"), TEXT("Draws fewer pixels, then rebuilds a sharp full picture with AI.") },
		{ TEXT("framegen"), TEXT("Adds AI-made frames between real ones: smoother motion.") },
		{ TEXT("scale"), TEXT("How much of the screen is drawn before upscaling. Lower is faster.") },
		{ TEXT("rays"), TEXT("Truer light and reflections. Costs speed.") },
		{ TEXT("rayshadows"), TEXT("Shadows traced ray by ray. Costs speed.") },
		{ TEXT("aa"), TEXT("Smooths jagged edges.") },
		{ TEXT("shadows"), TEXT("Sharpness and softness of shadows.") },
		{ TEXT("lighting"), TEXT("Light bouncing off walls and floors.") },
		{ TEXT("reflections"), TEXT("What floors, brass and water reflect.") },
		{ TEXT("post"), TEXT("Bloom, grain and the other lens effects.") },
		{ TEXT("effects"), TEXT("Sparks, embers and haze.") },
		{ TEXT("textures"), TEXT("Detail of surfaces. Uses video memory, not speed.") },
		{ TEXT("shading"), TEXT("How surfaces answer the light.") },
		{ TEXT("haze"), TEXT("Beams of light through the air.") },
		{ TEXT("blur"), TEXT("Blur on fast movement.") },
		{ TEXT("grain"), TEXT("Strength of the film grain.") },
		{ TEXT("vignette"), TEXT("Darkening at the corners of the picture.") },
		{ TEXT("bloom"), TEXT("Glow around bright lights.") },
		{ TEXT("window"), TEXT("Fullscreen, borderless, or in a window.") },
		{ TEXT("resolution"), TEXT("Size of the picture sent to your screen.") },
		{ TEXT("vsync"), TEXT("Stops tearing; adds a little delay.") },
		{ TEXT("limit"), TEXT("The most frames drawn each second.") },
		{ TEXT("vrr"), TEXT("Fills in the right sync and limit for a variable refresh screen.") },
		{ TEXT("latency"), TEXT("The picture answers your hands sooner.") },
		{ TEXT("hdr"), TEXT("Brighter lights and deeper blacks on an HDR screen.") },
		{ TEXT("hdrpeak"), TEXT("The brightest your screen can show.") },
		{ TEXT("showfps"), TEXT("A frame counter in the corner while you play.") },
		{ TEXT("brightness"), TEXT("Brightness of the whole picture.") },
		{ TEXT("contrast"), TEXT("Distance between dark and light.") },
		{ TEXT("blacklevel"), TEXT("How deep the dark parts go.") },
		{ TEXT("saturation"), TEXT("Strength of colour.") },
		{ TEXT("temperature"), TEXT("A cooler or warmer picture.") },
		{ TEXT("deepblack"), TEXT("Lets the darkest parts reach true black.") },
		{ TEXT("card"), TEXT("Shows a test card for setting brightness. Shown at once.") },
		{ TEXT("vision"), TEXT("Colour filter for colour-blind eyes.") },
		{ TEXT("master"), TEXT("Volume of everything.") },
		{ TEXT("music"), TEXT("Volume of the score.") },
		{ TEXT("voice"), TEXT("Volume of spoken lines.") },
		{ TEXT("ambience"), TEXT("Volume of the rooms' own sound.") },
		{ TEXT("sfx"), TEXT("Volume of blades, shots and steps.") },
		{ TEXT("listening"), TEXT("Balance for speakers, headphones or late at night.") },
		{ TEXT("spoken"), TEXT("Hear the lines, or only read them.") },
		{ TEXT("subsize"), TEXT("Size of the subtitles.") },
		{ TEXT("unfocused"), TEXT("Keep the sound when another window is in front.") },
		{ TEXT("mouse"), TEXT("How fast the camera turns with the mouse.") },
		{ TEXT("stick"), TEXT("How fast the camera turns with a pad.") },
		{ TEXT("invert"), TEXT("Flips up and down for the camera.") },
		{ TEXT("aimmode"), TEXT("Hold to aim, or press once to raise and again to lower.") },
		{ TEXT("help"), TEXT("Earlier warning before blows, a longer guard.") },
		{ TEXT("timing"), TEXT("Shows how early or late each parry was.") },
		{ TEXT("hints"), TEXT("Key hints at the foot of the picture.") },
		{ TEXT("flashes"), TEXT("Softens the white and red flashes.") },
		{ TEXT("resetall"), TEXT("Fills in every setting as the game shipped.") },
	};
	for (const auto& Line : Lines)
	{
		if (FACSetting* Setting = Find(Line[0]))
		{
			Setting->Short = Line[1];
		}
	}
}

void FACSettings::Start(UWorld* InWorld)
{
	WorldPtr = InWorld;
	FACMenu::Get().Close();   // a new play never begins inside the settings screen
	if (!bStarted)
	{
		Build();
		Load();
		bStarted = true;
	}
	// A new play of the film starts from the saved values again: the world is new, so everything is applied.
	bLoading = true;
	for (FACSetting& Setting : Table)
	{
		if (Setting.Apply && Setting.Kind != EACSettingKind::Action && Setting.Id != TEXT("preset") && Setting.Id != TEXT("window") && Setting.Id != TEXT("resolution"))
		{
			Setting.Apply(Setting.Value);
		}
	}
	bLoading = false;
	ApplyQuality();
	ApplyUpscale();
	ApplyLook();
	ApplySound();
	ApplyDisplay(false);
}

void FACSettings::Load()
{
	if (!GConfig)
	{
		return;
	}
	bool bAnySaved = false;
	for (FACSetting& Setting : Table)
	{
		float Saved = 0.0f;
		if (Setting.Kind != EACSettingKind::Action && Setting.Kind != EACSettingKind::Info && GConfig->GetFloat(Section, *Setting.Id.ToString(), Saved, GGameUserSettingsIni))
		{
			Setting.Value = FMath::Clamp(Saved, Setting.Min, Setting.Max);
			bAnySaved = true;
		}
	}
	GConfig->GetBool(Section, TEXT("Simple"), bSimple, GGameUserSettingsIni);
	if (!bAnySaved)
	{
		// First launch: the engine has just measured this machine. Its answer becomes the starting preset.
		const Scalability::FQualityLevels Measured = Scalability::GetQualityLevels();
		const int32 Level = FMath::Clamp(FMath::Min3(Measured.ShadowQuality, Measured.GlobalIlluminationQuality, Measured.ReflectionQuality), 0, 3);
		bApplyingPreset = true;
		if (FACSetting* Preset = Find(TEXT("preset")))
		{
			Preset->Value = static_cast<float>(Level);
		}
		const float Scales[] = { 5.0f, 3.0f, 1.0f, 0.0f };
		const float Plain[] = { 0.0f, 1.0f, 2.0f, 3.0f };
		for (const TCHAR* Id : { TEXT("shadows"), TEXT("lighting"), TEXT("reflections"), TEXT("post"), TEXT("effects"), TEXT("textures"), TEXT("shading") })
		{
			Find(Id)->Value = Plain[Level];
		}
		Find(TEXT("scale"))->Value = Scales[Level];
		Find(TEXT("rays"))->Value = Level >= 3 ? 1.0f : 0.0f;
		Find(TEXT("haze"))->Value = Level >= 1 ? 1.0f : 0.0f;
		bApplyingPreset = false;
	}
}

void FACSettings::SaveOne(const FACSetting& Setting) const
{
	if (GConfig && Setting.Kind != EACSettingKind::Action && Setting.Kind != EACSettingKind::Info)
	{
		GConfig->SetFloat(Section, *Setting.Id.ToString(), Setting.Value, GGameUserSettingsIni);
		if (!bBatch)
		{
			GConfig->Flush(false, GGameUserSettingsIni);   // an APPLY writes the file once, at its end
		}
	}
}

float FACSettings::Snap(const FACSetting& Setting, float NewValue) const
{
	float Out = FMath::Clamp(NewValue, Setting.Min, Setting.Max);
	if (Setting.Kind == EACSettingKind::Slider && Setting.Step > 0.0f)
	{
		Out = Setting.Min + FMath::RoundToFloat((Out - Setting.Min) / Setting.Step) * Setting.Step;
	}
	else if (Setting.Kind == EACSettingKind::Choice)
	{
		Out = FMath::RoundToFloat(Out);
	}
	return Out;
}

float FACSettings::Shown(FName Id) const
{
	const float* Waiting = Pending.Find(Id);
	return Waiting ? *Waiting : Value(Id);
}

void FACSettings::EditTo(FName Id, float NewValue)
{
	FACSetting* Setting = Find(Id);
	if (!Setting || Setting->Kind == EACSettingKind::Action || Setting->Kind == EACSettingKind::Info)
	{
		return;
	}
	const float Want = Snap(*Setting, NewValue);
	if (FMath::IsNearlyEqual(Want, Setting->Value, 0.001f))
	{
		Pending.Remove(Id);   // back to what is applied: nothing waits
	}
	else
	{
		Pending.Add(Id, Want);
	}
	float Ignored = 0.0f;
	if (Id == TEXT("preset"))
	{
		// A preset fills in every line it sets, so the sheet shows what APPLY will do before it does it.
		const int32 Index = FMath::RoundToInt(Want);
		if (Index >= 0 && Index <= 4 && !bApplyingPreset)
		{
			TGuardValue<bool> Filling(bApplyingPreset, true);
			for (FACSetting& Line : Table)
			{
				float Out = 0.0f;
				if (PresetValue(Line.Id, Index, Out))
				{
					EditTo(Line.Id, Out);
				}
			}
		}
	}
	else if (!bApplyingPreset && PresetValue(Id, 0, Ignored))
	{
		// a line the preset sets, changed by hand: the preset becomes Custom
		EditTo(TEXT("preset"), 5.0f);
	}
}

void FACSettings::Edit(FName Id, int32 Direction)
{
	FACSetting* Setting = Find(Id);
	if (!Setting || (Setting->Blocked && !Setting->Blocked().IsEmpty()))
	{
		return;
	}
	if (Id == TEXT("card"))
	{
		Nudge(Id, Direction);   // the test card is a thing to look at, not a setting: it shows at once
		return;
	}
	switch (Setting->Kind)
	{
	case EACSettingKind::Choice:
	{
		const int32 Count = FMath::Max(Setting->Choices.Num(), 1);
		int32 Next = (FMath::RoundToInt(Shown(Id)) + Direction + Count) % Count;
		if (Id == TEXT("preset") && Next == 5)
		{
			Next = Direction > 0 ? 0 : 4;   // "Custom" is where you arrive by changing something else, not a thing to pick
		}
		EditTo(Id, static_cast<float>(Next));
		break;
	}
	case EACSettingKind::Slider:
		EditTo(Id, Shown(Id) + Direction * Setting->Step);
		break;
	case EACSettingKind::Action:
		if (Setting->Apply)
		{
			Setting->Apply(1.0f);   // the sheet's actions fill in edits; APPLY makes them
		}
		break;
	default:
		break;
	}
}

void FACSettings::EditDefaults(int32 Page)
{
	{
		TGuardValue<bool> Filling(bApplyingPreset, true);
		for (FACSetting& Setting : Table)
		{
			if ((Page < 0 || Setting.Page == Page) && Setting.Kind != EACSettingKind::Action && Setting.Kind != EACSettingKind::Info
				&& Setting.Id != TEXT("preset") && Setting.Id != TEXT("card"))
			{
				EditTo(Setting.Id, Setting.Default);
			}
		}
	}
	if (Page < 0 || Page == PagePicture)
	{
		EditTo(TEXT("preset"), 3.0f);   // Ultra, what the film was lit on: its lines are the defaults above
	}
}

void FACSettings::ApplyPending()
{
	if (Pending.Num() == 0)
	{
		return;
	}
	// Every edit is made in one go: the values first (the preset before the lines it sets, so a later edit of a line
	// stands), then each group's apply once, the window and size last, at the start of the next frame (R8 below).
	TArray<FName> Order;
	Pending.GetKeys(Order);
	Order.StableSort([](const FName& A, const FName& B) { return A == TEXT("preset") && B != TEXT("preset"); });
	const TMap<FName, float> Edits = MoveTemp(Pending);
	Pending.Reset();
	bBatch = true;
	bDirtyQuality = bDirtyUpscale = bDirtyLook = bDirtySound = bDirtyDisplay = false;
	for (const FName& Id : Order)
	{
		FACSetting* Setting = Find(Id);
		if (!Setting || Setting->Kind == EACSettingKind::Action || Setting->Kind == EACSettingKind::Info)
		{
			continue;
		}
		Setting->Value = Snap(*Setting, Edits.FindRef(Id));
		SaveOne(*Setting);
		if (Setting->Apply)
		{
			Setting->Apply(Setting->Value);
		}
	}
	bBatch = false;
	if (GConfig)
	{
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	if (bDirtyQuality)
	{
		ApplyQuality();   // and the upscaler with it
	}
	else if (bDirtyUpscale)
	{
		ApplyUpscale();
	}
	if (bDirtyLook)
	{
		ApplyLook();
	}
	if (bDirtySound)
	{
		ApplySound();
	}
	if (bDisplayWaiting)
	{
		bDisplayWaiting = false;
		ApplyDisplay(true);   // the new window is made at the start of the next frame, with sync, limit and HDR
	}
	else if (bDirtyDisplay)
	{
		ApplyDisplay(false);
	}
}

void FACSettings::SetSimple(bool bNewSimple)
{
	bSimple = bNewSimple;
	if (GConfig)
	{
		GConfig->SetBool(Section, TEXT("Simple"), bSimple, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

void FACSettings::Set(FName Id, float NewValue)
{
	FACSetting* Setting = Find(Id);
	if (!Setting)
	{
		return;
	}
	if (Setting->Kind == EACSettingKind::Action)
	{
		if (Setting->Apply && !(Setting->Blocked && !Setting->Blocked().IsEmpty()))
		{
			Setting->Apply(1.0f);
		}
		return;
	}
	if (Setting->Kind == EACSettingKind::Info)
	{
		return;
	}
	Setting->Value = Snap(*Setting, NewValue);
	Pending.Remove(Id);   // set outright: no edit of it waits
	SaveOne(*Setting);
	if (Setting->Apply)
	{
		Setting->Apply(Setting->Value);
	}
}

void FACSettings::Nudge(FName Id, int32 Direction)
{
	FACSetting* Setting = Find(Id);
	if (!Setting || (Setting->Blocked && !Setting->Blocked().IsEmpty()))
	{
		return;
	}
	switch (Setting->Kind)
	{
	case EACSettingKind::Choice:
	{
		const int32 Count = Setting->Choices.Num();
		int32 Next = (FMath::RoundToInt(Setting->Value) + Direction + Count) % FMath::Max(Count, 1);
		if (Id == TEXT("preset") && Next == 5)
		{
			Next = Direction > 0 ? 0 : 4;   // "Custom" is where you arrive by changing something else, not a thing to pick
		}
		Set(Id, static_cast<float>(Next));
		break;
	}
	case EACSettingKind::Slider:
		Set(Id, Setting->Value + Direction * Setting->Step);
		break;
	case EACSettingKind::Action:
		Set(Id, 1.0f);
		break;
	default:
		break;
	}
}

void FACSettings::ResetPage(int32 Page)
{
	bApplyingPreset = true;
	for (FACSetting& Setting : Table)
	{
		if (Setting.Page == Page && Setting.Kind != EACSettingKind::Action && Setting.Kind != EACSettingKind::Info && Setting.Id != TEXT("preset"))
		{
			Setting.Value = Setting.Default;
			SaveOne(Setting);
			if (Setting.Apply && Setting.Id != TEXT("window") && Setting.Id != TEXT("resolution"))
			{
				Setting.Apply(Setting.Value);
			}
		}
	}
	bApplyingPreset = false;
	if (Page == PagePicture)
	{
		Set(TEXT("preset"), 3.0f);
	}
	if (Page == PageDisplay)
	{
		ApplyDisplay(true);
	}
}

void FACSettings::ResetAll()
{
	if (GConfig)
	{
		GConfig->EmptySection(Section, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	if (UGameUserSettings* User = UGameUserSettings::GetGameUserSettings())
	{
		if (!GIsEditor)
		{
			User->RunHardwareBenchmark(10, 1.0f, 1.0f);
			User->ApplyHardwareBenchmarkResults();
		}
	}
	bStarted = false;
	bSimple = true;
	Start(World());
	ApplyDisplay(true);
}

void FACSettings::MarkCustom()
{
	if (bApplyingPreset || bLoading || bBatch)
	{
		return;   // (an APPLY carries the preset's own edit)
	}
	if (FACSetting* Preset = Find(TEXT("preset")))
	{
		Preset->Value = 5.0f;
		SaveOne(*Preset);
	}
}

void FACSettings::ApplyPreset(int32 Index)
{
	if (Index < 0 || Index > 4)
	{
		return;
	}
	bApplyingPreset = true;
	for (FACSetting& Setting : Table)
	{
		float Out = 0.0f;
		if (PresetValue(Setting.Id, Index, Out))
		{
			Setting.Value = Out;
			SaveOne(Setting);
		}
	}
	bApplyingPreset = false;
	ApplyQuality();
	ApplyUpscale();
}

void FACSettings::ApplyQuality()
{
	if (bBatch)
	{
		bDirtyQuality = true;
		return;
	}
	if (bLoading)
	{
		return;
	}
	if (UGameUserSettings* User = UGameUserSettings::GetGameUserSettings())
	{
		User->SetShadowQuality(Choice(TEXT("shadows")));
		User->SetGlobalIlluminationQuality(Choice(TEXT("lighting")));
		User->SetReflectionQuality(Choice(TEXT("reflections")));
		User->SetPostProcessingQuality(Choice(TEXT("post")));
		User->SetVisualEffectQuality(Choice(TEXT("effects")));
		User->SetTextureQuality(Choice(TEXT("textures")));
		User->SetShadingQuality(Choice(TEXT("shading")));
		User->SetAntiAliasingQuality(FMath::Clamp(Choice(TEXT("shadows")), 0, 3));
		User->SetViewDistanceQuality(3);
		User->SetResolutionScaleValueEx(100.0f);   // the render scale is ours: see ApplyUpscale
		User->ApplyNonResolutionSettings();
	}
	static const float Methods[] = { 0.0f, 1.0f, 2.0f, 4.0f };
	SetCVar(TEXT("r.AntiAliasingMethod"), Methods[FMath::Clamp(Choice(TEXT("aa")), 0, 3)]);
	const bool bCanTrace = IsRayTracingEnabled();
	const int32 Rays = bCanTrace ? Choice(TEXT("rays")) : 0;
	SetCVar(TEXT("r.Lumen.HardwareRayTracing"), Rays > 0 ? 1.0f : 0.0f);
	SetCVar(TEXT("r.Lumen.HardwareRayTracing.LightingMode"), Rays > 1 ? 2.0f : 0.0f);
	if (HasCVar(TEXT("r.RayTracing.Shadows")))
	{
		SetCVar(TEXT("r.RayTracing.Shadows"), bCanTrace && Choice(TEXT("rayshadows")) > 0 ? 1.0f : 0.0f);
	}
	SetCVar(TEXT("r.VolumetricFog"), Choice(TEXT("haze")) > 0 ? 1.0f : 0.0f);
	ApplyUpscale();
}

void FACSettings::ApplyUpscale()
{
	if (bBatch)
	{
		bDirtyUpscale = true;
		return;
	}
	if (bLoading)
	{
		return;
	}
	const float Percent = ScalePercents[FMath::Clamp(Choice(TEXT("scale")), 0, UE_ARRAY_COUNT(ScalePercents) - 1)];
	ACUpscale::Set(Choice(TEXT("upscaler")) > 0, Percent);
	if (FACSetting* Upscaler = Find(TEXT("upscaler")))
	{
		Upscaler->Help = FString(UpscalerHelp) + TEXT(" ") + ACUpscale::MachineLine();
	}
	if (FACSetting* FrameGen = Find(TEXT("framegen")))
	{
		FrameGen->Help = FString(FrameGenHelp) + TEXT(" ") + ACUpscale::FrameGenMachineLine();
	}
}

void FACSettings::ApplyDisplay(bool bResolution, bool bNow)
{
	if (bBatch)
	{
		bDirtyDisplay = true;
		bDisplayWaiting = bDisplayWaiting || bResolution;
		return;
	}
	UGameUserSettings* User = UGameUserSettings::GetGameUserSettings();
	if (bLoading || GIsEditor || !User)
	{
		return;
	}
	if (bResolution && !bNow)
	{
		// R8, found Nov 14 evening: any change of window mode or size from the settings crashed the packaged game (the
		// Nov 13 crash; HDR was not it). The window resized while the HUD was in the middle of drawing the settings, and
		// the HUD went on drawing into a canvas the resize had freed (the log: 38 "Canvas Draw functions may only be
		// called during the handling of the DrawHUD event" in the frame of the crash). So the new window is made at the
		// start of the next frame, outside input and drawing.
		static bool bPending = false;
		if (!bPending)
		{
			bPending = true;
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
			{
				bPending = false;
				FACSettings::Get().ApplyDisplay(true, true);
				return false;   // once
			}), 0.0f);
		}
		return;
	}
	// With generated frames on, the generator paces and the engine's sync stands aside.
	const bool bSync = Choice(TEXT("vsync")) > 0 && !ACUpscale::FrameGenOn();
	User->SetVSyncEnabled(bSync);
	// His play, Nov 15 ~22:00: "I keep trying to cap the framerate to 120 and I hit apply and it resets to 240hz". The limit
	// was set to none whenever vertical sync was on (a 120 limit on a 120 Hz display under sync had given 60), so on his
	// 240 Hz display sync ran it at 240. The limit he chose is the limit, with sync on or off.
	User->SetFrameRateLimit(static_cast<float>(FrameLimits[FMath::Clamp(Choice(TEXT("limit")), 0, UE_ARRAY_COUNT(FrameLimits) - 1)]));
	if (bResolution)
	{
		static const EWindowMode::Type Modes[] = { EWindowMode::Fullscreen, EWindowMode::WindowedFullscreen, EWindowMode::Windowed };
		User->SetFullscreenMode(Modes[FMath::Clamp(Choice(TEXT("window")), 0, 2)]);
		const int32 Pick = Choice(TEXT("resolution"));
		User->SetScreenResolution(Pick > 0 && Resolutions().IsValidIndex(Pick - 1) ? Resolutions()[Pick - 1] : User->GetDesktopResolution());
		User->ApplyResolutionSettings(false);
	}
	User->ApplyNonResolutionSettings();
	// HDR only when it is asked to change (Nov 13: the game crashed switching to fullscreen from the settings; its log ended
	// on the HDR switch, which was made on every apply, in the same frame as the new window mode).
	const bool bWantHDR = Choice(TEXT("hdr")) > 0;
	if (User->SupportsHDRDisplayOutput() && bWantHDR != User->IsHDREnabled())
	{
		User->EnableHDRDisplayOutput(bWantHDR, FMath::RoundToInt(Value(TEXT("hdrpeak"), 1000.0f)));
	}
	User->SaveSettings();
	ApplyUpscale();   // the engine's own apply puts its render scale back; ours goes on top again
}

void FACSettings::ApplyLook()
{
	if (bBatch)
	{
		bDirtyLook = true;
		return;
	}
	APostProcessVolume* Volume = LookVolume(World());
	if (bLoading || !Volume)
	{
		return;
	}
	// The grade the level was built with is kept in the volume's first blend-free copy: read it once per world.
	static TWeakObjectPtr<APostProcessVolume> Known;
	static FPostProcessSettings Graded;
	if (Known.Get() != Volume)
	{
		Known = Volume;
		Graded = Volume->Settings;
	}
	FPostProcessSettings Look = Graded;
	const auto Unit = [this](const TCHAR* Id) { return Value(Id) / 50.0f; };   // -1 .. 1

	Look.bOverride_FilmGrainIntensity = true;
	Look.FilmGrainIntensity = Graded.FilmGrainIntensity * Value(TEXT("grain"), 100.0f) / 100.0f;
	Look.bOverride_VignetteIntensity = true;
	Look.VignetteIntensity = Graded.VignetteIntensity * Value(TEXT("vignette"), 100.0f) / 100.0f;
	Look.bOverride_BloomIntensity = true;
	Look.BloomIntensity = Graded.BloomIntensity * Value(TEXT("bloom"), 100.0f) / 100.0f;
	Look.bOverride_MotionBlurAmount = true;
	Look.MotionBlurAmount = Choice(TEXT("blur")) > 0 ? 0.5f : 0.0f;

	const FVector4 Contrast = Graded.bOverride_ColorContrast ? Graded.ColorContrast : FVector4(1, 1, 1, 1);
	Look.bOverride_ColorContrast = true;
	Look.ColorContrast = Contrast * (1.0f + 0.25f * Unit(TEXT("contrast")));
	Look.ColorContrast.W = 1.0f;
	const FVector4 Saturation = Graded.bOverride_ColorSaturation ? Graded.ColorSaturation : FVector4(1, 1, 1, 1);
	Look.bOverride_ColorSaturation = true;
	Look.ColorSaturation = Saturation * FMath::Max(0.0f, 1.0f + Unit(TEXT("saturation")));
	Look.ColorSaturation.W = 1.0f;
	Look.bOverride_WhiteTemp = true;
	Look.WhiteTemp = 6500.0f - 1500.0f * Unit(TEXT("temperature"));   // a lower white point makes a warmer picture
	// Deep blacks: the foot of the curve is pulled down a little, so near-black is black on a display that can show it.
	const bool bDeep = Choice(TEXT("deepblack")) > 0;
	Look.bOverride_ColorOffset = true;
	const float Floor = (bDeep ? -0.004f : 0.0f) + 0.012f * Unit(TEXT("blacklevel"));
	Look.ColorOffset = FVector4(Floor, Floor, Floor, 0.0f);
	Look.bOverride_FilmToe = true;
	Look.FilmToe = bDeep ? 0.62f : 0.55f;
	Volume->Settings = Look;
}

void FACSettings::ApplySound()
{
	if (bBatch)
	{
		bDirtySound = true;
		return;
	}
	if (bLoading)
	{
		return;
	}
	static const float Balance[][4] = {
		// music, voice, ambience, effects
		{ 1.00f, 1.00f, 1.00f, 1.00f },   // speakers
		{ 1.00f, 1.00f, 0.80f, 0.88f },   // headphones
		{ 0.70f, 1.15f, 0.85f, 0.60f },   // late at night
	};
	const float* Mix = Balance[FMath::Clamp(Choice(TEXT("listening")), 0, 2)];
	const float Master = Value(TEXT("master"), 100.0f) / 100.0f;
	UACSoundBank::SetLevels(World(), Master,
		Mix[0] * Value(TEXT("music"), 100.0f) / 100.0f, Mix[1] * Value(TEXT("voice"), 100.0f) / 100.0f,
		Mix[2] * Value(TEXT("ambience"), 100.0f) / 100.0f, Mix[3] * Value(TEXT("sfx"), 100.0f) / 100.0f);
}

// ---------------------------------------------------------------------------------------------- the screen's state

FACMenu& FACMenu::Get()
{
	static FACMenu Instance;
	return Instance;
}

TArray<FACSetting*> FACMenu::Rows() const
{
	TArray<FACSetting*> Out;
	FACSettings& Settings = FACSettings::Get();
	for (FACSetting& Setting : Settings.All())
	{
		if (Setting.Page == Page && !(Settings.bSimple && Setting.bAdvanced))
		{
			Out.Add(&Setting);
		}
	}
	return Out;
}

FString FACMenu::SceneName() const
{
	return PreviewCaption;
}

namespace
{
	AACDirector* DirectorOf(UWorld* World)
	{
		const AACGameMode* GameMode = World ? World->GetAuthGameMode<AACGameMode>() : nullptr;
		return GameMode ? GameMode->GetDirector() : nullptr;
	}
}

void FACMenu::PreviewTick()
{
	// His play, Nov 15 ~22:00: "the preview feature is using beyond outdated models". The exhibit room and its two
	// faceless figures are gone from the sheet: behind it is the film where it was left (the bench on the title, the
	// held frame in play), with the cast as it is now, and a change shows there once it is applied.
	//
	// "The main menu music stops when I hit apply or change a setting": the score is a game sound, so it stops while the
	// game is held, and the game holds itself whenever its window loses the front (ACPlayerController::PlayerTick, idea
	// 67). A window, size or display change takes the front for a moment. The title is never a moment to hold: while the
	// sheet is up over it, such a hold is let go at once and the score plays on.
	UWorld* World = WorldPtr.Get();
	APlayerController* PC = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
	const AACDirector* Director = DirectorOf(World);
	if (bOpen && PC && PC->IsPaused() && Director && Director->GetBeat() == EACBeat::Title)
	{
		PC->SetPause(false);
		UE_LOG(LogTemp, Log, TEXT("AC: the title was held under the settings; let go so its score plays on"));
	}
}

void FACMenu::Open(UWorld* World)
{
	WorldPtr = World;
	APlayerController* PC = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
	if (!PC || !FACSettings::Get().IsStarted())
	{
		return;
	}
	bOpen = true;
	Scene = 0;
	Row = 0;
	bLeaveWarned = false;
	bComparing = false;
	AppliedAt = -100.0;
	AppliedCount = 0;
	FACSettings::Get().DiscardPending();
	PreviewId = NAME_None;
	PreviewKind.Reset();
	PreviewCaption.Reset();
	ViewBefore = PC->GetViewTarget();
	PC->bShowMouseCursor = true;
	FrameMsBefore = 0.0f;
}

void FACMenu::Close()
{
	if (!bOpen)
	{
		return;
	}
	FACSettings::Get().DiscardPending();   // leaving without APPLY keeps what was applied (the sheet asked first)
	bLeaveWarned = false;
	if (AACDirector* Director = DirectorOf(WorldPtr.Get()))
	{
		Director->EndPreview();   // nothing is staged by the sheet now; this only makes sure the bench comes back
	}
	bOpen = false;
	bComparing = false;
	FACSettings::Get().bCalibrationCard = false;
	if (FACSetting* Card = FACSettings::Get().Find(TEXT("card")))
	{
		Card->Value = 0.0f;
	}
	if (APlayerController* PC = WorldPtr.IsValid() ? UGameplayStatics::GetPlayerController(WorldPtr.Get(), 0) : nullptr)
	{
		PC->bShowMouseCursor = false;
	}
}

void FACMenu::Apply()
{
	FACSettings& Settings = FACSettings::Get();
	bLeaveWarned = false;
	if (Settings.PendingCount() == 0)
	{
		return;
	}
	FrameMsBefore = FrameMs;   // the frame counter's "was": measured before, read again a second after
	ChangedAt = FPlatformTime::Seconds();
	AppliedCount = Settings.PendingCount();
	Settings.ApplyPending();
	AppliedAt = FPlatformTime::Seconds();
}

void FACMenu::Revert()
{
	FACSettings::Get().DiscardPending();
	bLeaveWarned = false;
}

void FACMenu::Key(EACMenuKey Pressed)
{
	if (!bOpen)
	{
		return;
	}
	FACSettings& Settings = FACSettings::Get();
	const TArray<FACSetting*> List = Rows();
	Row = FMath::Clamp(Row, 0, FMath::Max(List.Num() - 1, 0));
	FACSetting* Selected = List.IsValidIndex(Row) ? List[Row] : nullptr;
	if (Pressed != EACMenuKey::Back)
	{
		bLeaveWarned = false;   // any other key drops the question "leave without applying?"
	}
	switch (Pressed)
	{
	case EACMenuKey::Up:
		Row = (Row - 1 + List.Num()) % FMath::Max(List.Num(), 1);
		break;
	case EACMenuKey::Down:
		Row = (Row + 1) % FMath::Max(List.Num(), 1);
		break;
	case EACMenuKey::Left:
	case EACMenuKey::Right:
		if (Selected && Selected->Kind != EACSettingKind::Action && Selected->Kind != EACSettingKind::Info)
		{
			Settings.Edit(Selected->Id, Pressed == EACMenuKey::Left ? -1 : 1);   // waits for APPLY
		}
		break;
	case EACMenuKey::Accept:
		// Enter (pad A): on an action line, its action; otherwise APPLY what waits, or, with nothing waiting, the next value.
		if (Selected && Selected->Kind == EACSettingKind::Action)
		{
			Settings.Edit(Selected->Id, 1);
		}
		else if (Settings.PendingCount() > 0)
		{
			Apply();
		}
		else if (Selected && Selected->Kind != EACSettingKind::Info)
		{
			Settings.Edit(Selected->Id, 1);
		}
		break;
	case EACMenuKey::Apply:
		Apply();
		break;
	case EACMenuKey::PagePrev:
	case EACMenuKey::PageNext:
		Page = (Page + (Pressed == EACMenuKey::PagePrev ? -1 : 1) + Settings.Pages().Num()) % Settings.Pages().Num();
		Row = 0;
		break;
	case EACMenuKey::Mode:
		Settings.SetSimple(!Settings.bSimple);
		Row = 0;
		break;
	case EACMenuKey::Reset:
		Settings.EditDefaults(Page);   // filled in; APPLY makes them
		break;
	case EACMenuKey::Back:
		if (Settings.PendingCount() > 0 && !bLeaveWarned)
		{
			bLeaveWarned = true;   // the sheet asks once: APPLY them, or leave again without them
		}
		else
		{
			Close();
		}
		break;
	default:
		break;   // (the exhibit scenes and the hold-to-compare went with the one APPLY: his play, Nov 15 ~22:00)
	}
}

void FACMenu::Mouse(const FVector2D& Position, bool bClick)
{
	if (!bOpen)
	{
		return;
	}
	const TArray<FHit> Here = Hits;   // a click can change the sheet; the boxes are the ones drawn this frame
	for (const FHit& Hit : Here)
	{
		if (!Hit.Box.IsInside(Position))
		{
			continue;
		}
		if (Hit.Kind == 0)
		{
			Row = Hit.Index;
		}
		if (!bClick)
		{
			continue;
		}
		switch (Hit.Kind)
		{
		case 1: Page = Hit.Index; Row = 0; bLeaveWarned = false; break;
		case 2: Row = Hit.Index; Key(EACMenuKey::Left); break;
		case 3:
		{
			Row = Hit.Index;
			const TArray<FACSetting*> List = Rows();
			if (List.IsValidIndex(Row) && List[Row]->Kind == EACSettingKind::Action)
			{
				FACSettings::Get().Edit(List[Row]->Id, 1);
			}
			else
			{
				Key(EACMenuKey::Right);
			}
			break;
		}
		case 5: Key(EACMenuKey::Mode); break;
		case 6: Apply(); break;
		case 7: Revert(); break;
		default: break;
		}
	}
}

void FACMenu::Frame(float RealDeltaSeconds)
{
	const float Ms = FMath::Clamp(RealDeltaSeconds, 0.0f, 0.5f) * 1000.0f;
	FrameMs = FrameMs <= 0.0f ? Ms : FMath::Lerp(FrameMs, Ms, 0.04f);
}

// For tests and for stills: "ac.Menu open", then "ac.Menu down right right tab" presses the screen's keys in order.
static FAutoConsoleCommandWithWorldAndArgs GACMenuCommand(
	TEXT("ac.Menu"),
	TEXT("Testing: drive the settings screen. Words: open close up down left right next prev enter apply revert back mode reset page<N> row<N>."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		FACMenu& Menu = FACMenu::Get();
		for (const FString& Word : Args)
		{
			if (Word == TEXT("open")) { Menu.Open(World); }
			else if (Word == TEXT("close")) { Menu.Close(); }
			else if (Word == TEXT("up")) { Menu.Key(EACMenuKey::Up); }
			else if (Word == TEXT("down")) { Menu.Key(EACMenuKey::Down); }
			else if (Word == TEXT("left")) { Menu.Key(EACMenuKey::Left); }
			else if (Word == TEXT("right")) { Menu.Key(EACMenuKey::Right); }
			else if (Word == TEXT("next")) { Menu.Key(EACMenuKey::PageNext); }
			else if (Word == TEXT("prev")) { Menu.Key(EACMenuKey::PagePrev); }
			else if (Word == TEXT("enter")) { Menu.Key(EACMenuKey::Accept); }
			else if (Word == TEXT("apply")) { Menu.Key(EACMenuKey::Apply); }
			else if (Word == TEXT("revert")) { Menu.Revert(); }
			else if (Word == TEXT("back")) { Menu.Key(EACMenuKey::Back); }
			else if (Word == TEXT("mode")) { Menu.Key(EACMenuKey::Mode); }
			else if (Word == TEXT("reset")) { Menu.Key(EACMenuKey::Reset); }
			else if (Word.StartsWith(TEXT("page"))) { Menu.Page = FCString::Atoi(*Word.Mid(4)); Menu.Row = 0; }
			else if (Word.StartsWith(TEXT("row"))) { Menu.Row = FCString::Atoi(*Word.Mid(3)); }
		}
	}));
