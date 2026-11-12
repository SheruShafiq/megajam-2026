#include "ACUpscale.h"

#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Scalability.h"

#if AC_WITH_DLSS
#include "DLSSLibrary.h"
#endif

namespace
{
	const float DLSSQualityPercent = 67.0f;   // DLSS "Quality": two thirds of the window on each axis
	const TCHAR* Section = TEXT("AsCharged");
	const TCHAR* Key = TEXT("DLSS");
	bool bWanted = true;                      // on by default where it exists
	bool bForced = false;                     // -ACDLSS on the command line: a test run decides, not the saved settings
	float WantedPercent = 0.0f;               // set by the settings screen; 0 means not set yet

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
	return UDLSSLibrary::IsDLSSSupported();
#else
	return false;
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
	Apply();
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
#if AC_WITH_DLSS
	const FString Support = StaticEnum<UDLSSSupport>()->GetNameStringByValue(static_cast<int64>(UDLSSLibrary::QueryDLSSSupport()));
	return FString::Printf(TEXT("upscaler: %s at %.0f%% (DLSS plugin in this build, support: %s, switch: %s)"),
		On() ? TEXT("DLSS") : TEXT("engine"), Percent, *Support, bWanted ? TEXT("on") : TEXT("off"));
#else
	return FString::Printf(TEXT("upscaler: engine at %.0f%% (no DLSS plugin in this build)"), Percent);
#endif
}
