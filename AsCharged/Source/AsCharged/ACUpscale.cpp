#include "ACUpscale.h"

#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"
#include "Scalability.h"

#if AC_WITH_DLSS
#include "DLSSLibrary.h"
#endif
#if AC_WITH_DLSSG
#include "StreamlineLibraryDLSSG.h"
#include "StreamlineLibraryReflex.h"
#endif

namespace
{
	const float DLSSQualityPercent = 67.0f;   // DLSS "Quality": two thirds of the window on each axis
	const TCHAR* Section = TEXT("AsCharged");
	const TCHAR* Key = TEXT("DLSS");
	bool bWanted = true;                      // on by default where it exists
	bool bForced = false;                     // -ACDLSS on the command line: a test run decides, not the saved settings
	float WantedPercent = 0.0f;               // set by the settings screen; 0 means not set yet
	bool bFrameGenWanted = true;              // frame generation: on by default where the card has it
	bool bFrameGenForced = false;             // -ACFG on the command line
	// Counted over the run for the frame report: frame generation stands down whenever the window lacks focus.
	int64 CountFrames = 0, CountFocused = 0, CountGenerated = 0;
	int32 MostPresented = 0;
	FDelegateHandle CountHandle;

	void CountFrame()
	{
#if AC_WITH_DLSSG
		float Hertz = 0.0f;
		int32 Presented = 0;
		UStreamlineLibraryDLSSG::GetDLSSGFrameTiming(Hertz, Presented);
		++CountFrames;
		CountFocused += FApp::HasFocus() ? 1 : 0;
		CountGenerated += Presented > 1 ? 1 : 0;
		MostPresented = FMath::Max(MostPresented, Presented);
#endif
	}

	void ApplyFrameGen()
	{
#if AC_WITH_DLSSG
		// Low-latency mode goes on wherever the card has it: frame generation needs it, and it helps without it too.
		if (UStreamlineLibraryReflex::IsReflexSupported())
		{
			UStreamlineLibraryReflex::SetReflexMode(EStreamlineReflexMode::Enabled);
		}
		if (ACUpscale::FrameGenAvailable())
		{
			UStreamlineLibraryDLSSG::SetDLSSGMode(bFrameGenWanted ? EStreamlineDLSSGMode::On2X : EStreamlineDLSSGMode::Off);
		}
#endif
	}

	/** What the picture-quality level asks for when DLSS is off (the engine's upscaler works from this). */
	float PlainPercent()
	{
		const float Percent = Scalability::GetQualityLevels().ResolutionQuality;
		return Percent > 0.0f ? Percent : 100.0f;
	}

	void SetCVar(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Var->Set(Value, ECVF_SetByCode);
		}
	}

	/**
	 * His play, Nov 15 ~22:00, a Development package on his RTX 4090: "not supported by this graphics card". The card was
	 * fine; the plugins were not running. The project names them as optional, and outside Shipping the engine enables an
	 * optional plugin only if its name is in the build's compiled-in plugin list, which in a game built against the
	 * installed engine is the engine's own precompiled list (no DLSS, no Streamline: read from his 21:41 exe). The fix is
	 * in AsCharged.uproject (the four references are no longer optional). Here: the plugin's library logs an error on every
	 * call while its runtime module is missing (3,617 in that run, one a frame from the settings), so it is asked only
	 * once its module is there, and the sheet says which of the two it is.
	 */
	bool HasModule(const TCHAR* Name)
	{
		return FModuleManager::Get().IsModuleLoaded(Name);
	}

	void Apply()
	{
		const float Plain = WantedPercent > 0.0f ? WantedPercent : PlainPercent();
#if AC_WITH_DLSS
		if (ACUpscale::Available())
		{
			UDLSSLibrary::EnableDLSS(bWanted);
			// Until the settings have spoken: never render more than the quality level asked for.
			SetCVar(TEXT("r.ScreenPercentage"), WantedPercent > 0.0f ? WantedPercent : (bWanted ? FMath::Min(Plain, DLSSQualityPercent) : Plain));
			return;
		}
#endif
		SetCVar(TEXT("r.ScreenPercentage"), Plain);
	}
}

bool ACUpscale::Available()
{
#if AC_WITH_DLSS
	return HasModule(TEXT("DLSS")) && UDLSSLibrary::IsDLSSSupported();
#else
	return false;
#endif
}

FString ACUpscale::WhyNot()
{
#if AC_WITH_DLSS
	if (!HasModule(TEXT("DLSS")))
	{
		return TEXT("missing from this build of the game");
	}
	switch (UDLSSLibrary::QueryDLSSSupport())
	{
	case UDLSSSupport::Supported: return FString();
	case UDLSSSupport::NotSupportedDriverOutOfDate: return TEXT("needs a newer graphics driver");
	case UDLSSSupport::NotSupportedOperatingSystemOutOfDate: return TEXT("needs a newer Windows");
	case UDLSSSupport::NotSupportedIncompatibleAPICaptureToolActive: return TEXT("off while a capture tool is attached");
	default: return TEXT("not supported by this graphics card");
	}
#else
	return TEXT("missing from this build of the game");
#endif
}

FString ACUpscale::FrameGenWhyNot()
{
#if AC_WITH_DLSSG
	if (!HasModule(TEXT("StreamlineDLSSGBlueprint")))
	{
		return TEXT("missing from this build of the game");
	}
	switch (UStreamlineLibraryDLSSG::QueryDLSSGSupport())
	{
	case EStreamlineFeatureSupport::Supported: return FString();
	case EStreamlineFeatureSupport::NotSupportedDriverOutOfDate: return TEXT("needs a newer graphics driver");
	case EStreamlineFeatureSupport::NotSupportedOperatingSystemOutOfDate: return TEXT("needs a newer Windows");
	case EStreamlineFeatureSupport::NotSupportedHardewareSchedulingDisabled: return TEXT("needs hardware scheduling on in Windows");
	case EStreamlineFeatureSupport::NotSupportedIncompatibleAPICaptureToolActive: return TEXT("off while a capture tool is attached");
	default: return TEXT("needs one of the newest graphics cards");
	}
#else
	return TEXT("missing from this build of the game");
#endif
}

bool ACUpscale::On()
{
#if AC_WITH_DLSS
	return Available() && UDLSSLibrary::IsDLSSEnabled();
#else
	return false;
#endif
}

void ACUpscale::Start()
{
	int32 Forced = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("ACDLSS="), Forced))
	{
		bWanted = Forced != 0;   // not saved: a test run leaves no trace
		bForced = true;
	}
	else if (GConfig)
	{
		GConfig->GetBool(Section, Key, bWanted, GGameUserSettingsIni);
	}
	int32 ForcedFG = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("ACFG="), ForcedFG))
	{
		bFrameGenWanted = ForcedFG != 0;
		bFrameGenForced = true;
	}
	Apply();
	ApplyFrameGen();
	if (!CountHandle.IsValid())
	{
		CountHandle = FCoreDelegates::OnEndFrame.AddStatic(&CountFrame);
	}
}

void ACUpscale::Toggle()
{
	if (!Available())
	{
		return;
	}
	bWanted = !bWanted;
	if (GConfig)
	{
		GConfig->SetBool(Section, Key, bWanted, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	Apply();
}

void ACUpscale::Reapply()
{
	Apply();
}

void ACUpscale::Set(bool bWantDLSS, float Percent)
{
	if (!bForced)
	{
		bWanted = bWantDLSS;
	}
	WantedPercent = FMath::Clamp(Percent, 25.0f, 100.0f);
	Apply();
}

FString ACUpscale::Describe()
{
	float Percent = 0.0f;
	if (const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
	{
		Percent = Var->GetFloat();
	}
	FString Line;
#if AC_WITH_DLSS
	const FString Support = StaticEnum<UDLSSSupport>()->GetNameStringByValue(static_cast<int64>(UDLSSLibrary::QueryDLSSSupport()));
	Line = FString::Printf(TEXT("upscaler: %s at %.0f%% (DLSS plugin in this build, support: %s, switch: %s)"),
		On() ? TEXT("DLSS") : TEXT("engine"), Percent, *Support, bWanted ? TEXT("on") : TEXT("off"));
#else
	Line = FString::Printf(TEXT("upscaler: engine at %.0f%% (no DLSS plugin in this build)"), Percent);
#endif
#if AC_WITH_DLSSG
	// The frame report is a file for us, not the screen: the vendor's names may stand here.
	float Hertz = 0.0f;
	int32 Presented = 0;
	UStreamlineLibraryDLSSG::GetDLSSGFrameTiming(Hertz, Presented);
	const FString FGSupport = StaticEnum<EStreamlineFeatureSupport>()->GetNameStringByValue(static_cast<int64>(UStreamlineLibraryDLSSG::QueryDLSSGSupport()));
	const FString FGMode = StaticEnum<EStreamlineDLSSGMode>()->GetNameStringByValue(static_cast<int64>(UStreamlineLibraryDLSSG::GetDLSSGMode()));
	const FString ReflexMode = StaticEnum<EStreamlineReflexMode>()->GetNameStringByValue(static_cast<int64>(UStreamlineLibraryReflex::GetReflexMode()));
	Line += FString::Printf(TEXT("\nframe generation: DLSS-FG support %s, mode %s, frames presented %d, %.0f Hz; Reflex %s (support %s); over the run: %lld frames, %lld with the window focused, %lld presenting generated frames (most %d per rendered frame)"),
		*FGSupport, *FGMode, Presented, Hertz, *ReflexMode,
		*StaticEnum<EStreamlineFeatureSupport>()->GetNameStringByValue(static_cast<int64>(UStreamlineLibraryReflex::QueryReflexSupport())),
		CountFrames, CountFocused, CountGenerated, MostPresented);
#else
	Line += TEXT("\nframe generation: no plugin in this build");
#endif
	return Line;
}

FString ACUpscale::MachineLine()
{
	if (On())
	{
		return TEXT("On this machine: running.");
	}
	return Available()
		? FString(TEXT("On this machine: available, switched off; the engine's upscaler is used."))
		: FString(TEXT("On this machine: not available on this graphics card; the engine's upscaler is used."));
}

bool ACUpscale::FrameGenAvailable()
{
#if AC_WITH_DLSSG
	return HasModule(TEXT("StreamlineDLSSGBlueprint")) && UStreamlineLibraryDLSSG::IsDLSSGSupported();
#else
	return false;
#endif
}

bool ACUpscale::FrameGenOn()
{
#if AC_WITH_DLSSG
	return FrameGenAvailable() && UStreamlineLibraryDLSSG::GetDLSSGMode() != EStreamlineDLSSGMode::Off;
#else
	return false;
#endif
}

void ACUpscale::SetFrameGen(bool bWant)
{
	if (!bFrameGenForced)
	{
		bFrameGenWanted = bWant;
	}
	ApplyFrameGen();
}

FString ACUpscale::FrameGenMachineLine()
{
	if (FrameGenOn())
	{
		return TEXT("On this machine: running.");
	}
	return FrameGenAvailable()
		? FString(TEXT("On this machine: available, switched off."))
		: FString(TEXT("On this machine: not available on this graphics card."));
}
