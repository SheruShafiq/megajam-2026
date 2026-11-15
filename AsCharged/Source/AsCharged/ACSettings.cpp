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

FString FACSetting::Shown() const
{
	switch (Kind)
	{
	case EACSettingKind::Choice:
		return Choices.IsValidIndex(FMath::RoundToInt(Value)) ? Choices[FMath::RoundToInt(Value)] : FString();
	case EACSettingKind::Slider:
		return (FMath::IsNearlyEqual(Step, FMath::RoundToFloat(Step)) ? FString::Printf(TEXT("%d"), FMath::RoundToInt(Value)) : FString::Printf(TEXT("%.2f"), Value)) + Unit;
	case EACSettingKind::Action:
		return TEXT("do it");
	default:
		return FString();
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
		TEXT("One choice that sets everything on this page. Low is for laptops and older cards; Ultra is what the film was lit on; Extreme adds the heaviest ray tracing and takes up to a minute to prepare the first time. The picture on the right changes as you choose, and the number under it is measured, not guessed."))
		.Apply = [this](float NewValue) { ApplyPreset(FMath::RoundToInt(NewValue)); };

	// The help under these two ends with a live "On this machine" line, refreshed in ApplyUpscale.
	FACSetting& Upscaler = AddChoice(PagePicture, TEXT("upscaler"), TEXT("Upscaler"), { TEXT("Engine"), TEXT("AI upscaling") }, 1, UpscalerHelp);
	Upscaler.Apply = [this](float) { ApplyUpscale(); };
	Upscaler.Blocked = []() { return ACUpscale::Available() ? FString() : FString(TEXT("not supported by this graphics card")); };

	// his play, Nov 15 evening: "locked at 60 fps; it jumps to 120 only when I open another window": generated frames
	// under vertical sync halve the frames the game draws, and stand down when the window loses focus. Off by default
	// (the parry is timed by hand); on, the engine's vertical sync stands aside for the generator's own pacing.
	FACSetting& FrameGen = AddChoice(PagePicture, TEXT("framegen"), TEXT("Frame generation"), OffOn, 0, FrameGenHelp);
	FrameGen.Apply = [this](float NewValue) { ACUpscale::SetFrameGen(NewValue > 0.5f); ApplyUpscale(); ApplyDisplay(false); };
	FrameGen.Blocked = []() { return ACUpscale::FrameGenAvailable() ? FString() : FString(TEXT("needs one of the newest graphics cards")); };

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
	// her clicks queued more. A change of window or size now waits for "Apply window and size", which makes it once.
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

	FACSetting& Make = Add(PageDisplay, TEXT("applydisplay"), TEXT("Apply window and size"),
		TEXT("Window and resolution wait for this, so the screen changes once, when you are ready. It takes a moment; the game holds while it does."));
	Make.Kind = EACSettingKind::Action;
	Make.Blocked = InEditor;
	Make.Apply = [this](float)
	{
		if (bDisplayWaiting && FPlatformTime::Seconds() >= DisplayQuietUntil)
		{
			bDisplayWaiting = false;
			DisplayQuietUntil = FPlatformTime::Seconds() + 3.0;   // one change at a time: further presses are ignored while it settles
			ApplyDisplay(true);
		}
	};

	FACSetting& Sync = AddChoice(PageDisplay, TEXT("vsync"), TEXT("Vertical sync"), OffOn, 1,
		TEXT("On: no tearing, at the cost of a little delay between hand and picture. Off: the least delay; pair it with a frame limit, or with a variable refresh display."));
	Sync.Apply = [this](float) { ApplyDisplay(false); };
	Sync.Blocked = InEditor;

	FACSetting& Limit = AddChoice(PageDisplay, TEXT("limit"), TEXT("Frame limit"), { TEXT("Off"), TEXT("30"), TEXT("60"), TEXT("90"), TEXT("120"), TEXT("144"), TEXT("165"), TEXT("240") }, 0,
		TEXT("The most frames drawn each second. A limit keeps the card cool and quiet and the pace even."));
	Limit.Apply = [this](float) { ApplyDisplay(false); };
	Limit.Blocked = InEditor;

	FACSetting& Variable = Add(PageDisplay, TEXT("vrr"), TEXT("Set up for variable refresh"),
		TEXT("Variable refresh is switched on in the display and the graphics driver, not in a game. What a game can do is stay out of its way: this turns vertical sync off and limits frames to just under the display's rate, which is what those displays want."));
	Variable.Kind = EACSettingKind::Action;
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
		Set(TEXT("vsync"), 0.0f);
		Set(TEXT("limit"), static_cast<float>(Pick));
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
	FACSetting& Everything = Add(PagePlay, TEXT("resetall"), TEXT("Put everything back"), TEXT("Every setting on every page goes back to how the game shipped. The picture quality is measured again for this machine."));
	Everything.Kind = EACSettingKind::Action;
	Everything.Apply = [this](float) { ResetAll(); };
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
		GConfig->Flush(false, GGameUserSettingsIni);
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
	Setting->Value = FMath::Clamp(NewValue, Setting->Min, Setting->Max);
	if (Setting->Kind == EACSettingKind::Slider && Setting->Step > 0.0f)
	{
		Setting->Value = Setting->Min + FMath::RoundToFloat((Setting->Value - Setting->Min) / Setting->Step) * Setting->Step;
	}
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
	if (bApplyingPreset || bLoading)
	{
		return;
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
	const float Scales[] = { 5.0f, 3.0f, 1.0f, 0.0f, 0.0f };
	for (const TCHAR* Id : { TEXT("shadows"), TEXT("lighting"), TEXT("reflections"), TEXT("post"), TEXT("effects"), TEXT("textures"), TEXT("shading") })
	{
		if (FACSetting* Setting = Find(Id))
		{
			Setting->Value = static_cast<float>(Index);
			SaveOne(*Setting);
		}
	}
	const TTuple<const TCHAR*, float> Others[] = {
		MakeTuple(TEXT("scale"), Scales[Index]), MakeTuple(TEXT("rays"), Index >= 4 ? 2.0f : (Index >= 3 ? 1.0f : 0.0f)),
		MakeTuple(TEXT("rayshadows"), Index >= 4 ? 1.0f : 0.0f), MakeTuple(TEXT("haze"), Index >= 1 ? 1.0f : 0.0f), MakeTuple(TEXT("aa"), Index >= 1 ? 3.0f : 2.0f),
	};
	for (const auto& Other : Others)
	{
		if (FACSetting* Setting = Find(Other.Get<0>()))
		{
			Setting->Value = Other.Get<1>();
			SaveOne(*Setting);
		}
	}
	bApplyingPreset = false;
	ApplyQuality();
	ApplyUpscale();
}

void FACSettings::ApplyQuality()
{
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
	// vertical sync paces to the display by itself: a frame limit under it only drops frames (a 120 limit on a 120 Hz
	// display under sync gave 60); with generated frames on, the generator paces and the engine's sync stands aside
	const bool bSync = Choice(TEXT("vsync")) > 0 && !ACUpscale::FrameGenOn();
	User->SetVSyncEnabled(bSync);
	User->SetFrameRateLimit(bSync ? 0.0f : static_cast<float>(FrameLimits[FMath::Clamp(Choice(TEXT("limit")), 0, UE_ARRAY_COUNT(FrameLimits) - 1)]));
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

namespace
{
	const TTuple<const TCHAR*, const TCHAR*> Scenes[] = {
		MakeTuple(TEXT("WHERE YOU WERE"), TEXT("")),
		MakeTuple(TEXT("THE COURT"), TEXT("Shot_CourtWide")),
		MakeTuple(TEXT("THE BEDROOM"), TEXT("Shot_Frag1")),
		MakeTuple(TEXT("THE ROOF"), TEXT("Shot_Frag2")),
		MakeTuple(TEXT("THE HOUSE"), TEXT("Shot_Frag3")),
		MakeTuple(TEXT("THE LAST CHARGE"), TEXT("Shot_DreamWide")),
	};
}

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
	return PreviewCaption.IsEmpty() ? FString(Scenes[FMath::Clamp(Scene, 0, UE_ARRAY_COUNT(Scenes) - 1)].Get<0>()) : PreviewCaption;
}

namespace
{
	/** Which scene shows a line best, and what to call it under the picture. */
	struct FACPreview { const TCHAR* Id; const TCHAR* Kind; const TCHAR* Caption; };
	const FACPreview Previews[] =
	{
		{ TEXT("preset"), TEXT("orbit"), TEXT("two figures, walked round") },
		{ TEXT("upscaler"), TEXT("bedroom"), TEXT("two figures: edges and fine lines") },
		{ TEXT("scale"), TEXT("bedroom"), TEXT("two figures: edges and fine lines") },
		{ TEXT("aa"), TEXT("bedroom"), TEXT("two figures: edges and fine lines") },
		{ TEXT("rays"), TEXT("roof"), TEXT("water, brass and glass: what the water shows") },
		{ TEXT("rayshadows"), TEXT("roof"), TEXT("water, brass and glass: where the shadows fall") },
		{ TEXT("reflections"), TEXT("roof"), TEXT("water, brass and glass: what the water shows") },
		{ TEXT("shadows"), TEXT("orbit"), TEXT("two figures, walked round: shadows") },
		{ TEXT("lighting"), TEXT("orbit"), TEXT("two figures, walked round: light off the walls") },
		{ TEXT("shading"), TEXT("bedroom"), TEXT("two figures: cloth and skin") },
		{ TEXT("textures"), TEXT("bedroom"), TEXT("two figures: cloth and painted wood") },
		{ TEXT("post"), TEXT("fire"), TEXT("a fire: the lens") },
		{ TEXT("effects"), TEXT("fire"), TEXT("a fire: flame and smoke") },
		{ TEXT("haze"), TEXT("court"), TEXT("a window: the shaft of light") },
		{ TEXT("blur"), TEXT("spin"), TEXT("two figures, turned fast") },
		{ TEXT("grain"), TEXT("court"), TEXT("a window: the dark of the room") },
		{ TEXT("vignette"), TEXT("court"), TEXT("a window: the corners of the frame") },
		{ TEXT("bloom"), TEXT("fire"), TEXT("a fire: the glow") },
		{ TEXT("vsync"), TEXT("spin"), TEXT("two figures, turned fast: tearing") },
		{ TEXT("limit"), TEXT("spin"), TEXT("two figures, turned fast: smoothness") },
		{ TEXT("latency"), TEXT("spin"), TEXT("two figures, turned fast") },
		{ TEXT("hdr"), TEXT("fire"), TEXT("a fire: the brightest thing in the film") },
		{ TEXT("hdrpeak"), TEXT("fire"), TEXT("a fire: the brightest thing in the film") },
		{ TEXT("brightness"), TEXT("bedroom"), TEXT("two figures: lamp and dark") },
		{ TEXT("deepblack"), TEXT("bedroom"), TEXT("two figures: lamp and dark") },
		{ TEXT("vision"), TEXT("fire"), TEXT("a fire: red against blue") },
		{ TEXT("subsize"), TEXT("court"), TEXT("a window and its light") },
	};
	/** A page's own scene, for lines that have none of their own. */
	const FACPreview PageScenes[] =
	{
		{ TEXT(""), TEXT("orbit"), TEXT("two figures, walked round") },
		{ TEXT(""), TEXT("court"), TEXT("a window and its light") },
		{ TEXT(""), TEXT("bedroom"), TEXT("two figures: lamp and dark") },
		{ TEXT(""), TEXT("bench"), TEXT("the bench") },
		{ TEXT(""), TEXT("roof"), TEXT("water, brass and glass") },
		{ TEXT(""), TEXT("bedroom"), TEXT("two figures") },
	};
}

void FACMenu::PreviewTick()
{
	const TArray<FACSetting*> Lines = Rows();
	if (!bOpen || !Lines.IsValidIndex(Row))
	{
		return;
	}
	const FACSetting& Line = *Lines[Row];
	if (Line.Id == PreviewId)
	{
		return;
	}
	PreviewId = Line.Id;
	const FACPreview* Pick = &PageScenes[FMath::Clamp(Page, 0, UE_ARRAY_COUNT(PageScenes) - 1)];
	for (const FACPreview& Each : Previews)
	{
		if (Line.Id == Each.Id)
		{
			Pick = &Each;
			break;
		}
	}
	PreviewCaption = Pick->Caption;
	if (PreviewKind == Pick->Kind)
	{
		return;   // the same scene shows this line too: no cut
	}
	PreviewKind = Pick->Kind;
	UWorld* World = WorldPtr.Get();
	const AACGameMode* GameMode = World ? World->GetAuthGameMode<AACGameMode>() : nullptr;
	if (AACDirector* Director = GameMode ? GameMode->GetDirector() : nullptr)
	{
		Director->StagePreview(PreviewKind);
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
	Scene = 0;
	ShowScene();   // back to where the view was
	if (UWorld* World = WorldPtr.Get())
	{
		const AACGameMode* GameMode = World->GetAuthGameMode<AACGameMode>();
		if (AACDirector* Director = GameMode ? GameMode->GetDirector() : nullptr)
		{
			Director->EndPreview();
		}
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

void FACMenu::ShowScene()
{
	UWorld* World = WorldPtr.Get();
	APlayerController* PC = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
	if (!PC)
	{
		return;
	}
	AActor* Target = ViewBefore.Get();
	const FName Tag(Scenes[Scene].Get<1>());
	if (Scene != 0)
	{
		TArray<AActor*> Found;
		UGameplayStatics::GetAllActorsWithTag(World, Tag, Found);
		Target = Found.Num() > 0 ? Found[0] : Target;
	}
	if (!Target)
	{
		return;
	}
	PC->SetViewTarget(Target);
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->SetGameCameraCutThisFrame();
	}
	// A camera that stands outside a room needs the wall in its way lifted, as in the film.
	if (UACCombatSubsystem* Combat = World->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->RestoreWalls();
		const FVector From = Target->GetActorLocation();
		Combat->LiftWallsBetween(From, From + Target->GetActorForwardVector() * 1250.0f);
	}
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
	const auto Changing = [this, Selected]()
	{
		FrameMsBefore = FrameMs;
		ChangedAt = FPlatformTime::Seconds();
		if (Selected)
		{
			CompareId = Selected->Id;
			CompareNew = Selected->Value;
			CompareText = Selected->Shown();
		}
	};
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
			Changing();
			Settings.Nudge(Selected->Id, Pressed == EACMenuKey::Left ? -1 : 1);
		}
		break;
	case EACMenuKey::Accept:
		if (Selected)
		{
			Changing();
			Settings.Nudge(Selected->Id, 1);
		}
		break;
	case EACMenuKey::PagePrev:
	case EACMenuKey::PageNext:
		Page = (Page + (Pressed == EACMenuKey::PagePrev ? -1 : 1) + Settings.Pages().Num()) % Settings.Pages().Num();
		Row = 0;
		break;
	case EACMenuKey::Preview:
		Scene = (Scene + 1) % UE_ARRAY_COUNT(Scenes);
		ShowScene();
		break;
	case EACMenuKey::Mode:
		Settings.SetSimple(!Settings.bSimple);
		Row = 0;
		break;
	case EACMenuKey::Reset:
		Changing();
		Settings.ResetPage(Page);
		break;
	case EACMenuKey::CompareDown:
		// Hold to see the picture as it was before the last change to this line; let go to come back.
		if (Selected && !bComparing && CompareId == Selected->Id && !FMath::IsNearlyEqual(CompareNew, Selected->Value))
		{
			const float Now = Selected->Value;
			bComparing = true;
			Settings.Set(Selected->Id, CompareNew);
			CompareNew = Now;
		}
		break;
	case EACMenuKey::CompareUp:
		if (bComparing && Settings.Find(CompareId))
		{
			const float Was = Settings.Find(CompareId)->Value;
			Settings.Set(CompareId, CompareNew);
			CompareNew = Was;
			bComparing = false;
		}
		break;
	case EACMenuKey::Back:
		Close();
		break;
	}
}

void FACMenu::Mouse(const FVector2D& Position, bool bClick)
{
	if (!bOpen)
	{
		return;
	}
	for (const FHit& Hit : Hits)
	{
		if (!Hit.Box.IsInside(Position))
		{
			continue;
		}
		if (Hit.Kind == 0)
		{
			Row = Hit.Index;
		}
		if (bClick)
		{
			switch (Hit.Kind)
			{
			case 1: Page = Hit.Index; Row = 0; break;
			case 2: Row = Hit.Index; Key(EACMenuKey::Left); break;
			// his play, Nov 15 evening: "there's no button to apply the settings no matter how many I change": a click on
			// a line's "apply" stepped it right, which an action line ignores; it applies now
			case 3: Row = Hit.Index; Key(Rows().IsValidIndex(Row) && Rows()[Row]->Kind == EACSettingKind::Action ? EACMenuKey::Accept : EACMenuKey::Right); break;
			case 4: Key(EACMenuKey::Preview); break;
			case 5: Key(EACMenuKey::Mode); break;
			default: break;
			}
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
	TEXT("Testing: drive the settings screen. Words: open close up down left right next prev enter tab mode reset page<N> row<N>."),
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
			else if (Word == TEXT("tab")) { Menu.Key(EACMenuKey::Preview); }
			else if (Word == TEXT("mode")) { Menu.Key(EACMenuKey::Mode); }
			else if (Word == TEXT("reset")) { Menu.Key(EACMenuKey::Reset); }
			else if (Word.StartsWith(TEXT("page"))) { Menu.Page = FCString::Atoi(*Word.Mid(4)); Menu.Row = 0; }
			else if (Word.StartsWith(TEXT("row"))) { Menu.Row = FCString::Atoi(*Word.Mid(3)); }
		}
	}));
