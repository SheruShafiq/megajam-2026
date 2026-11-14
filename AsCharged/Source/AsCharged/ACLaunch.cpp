#include "ACLaunch.h"

#include "ACGameMode.h"
#include "ACHUD.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

namespace
{
	const TCHAR* MainMap = TEXT("/Game/Maps/L_Main");

	// The cards, in order. The words are the human's to set; these are the lead's first draft.
	// No maker's logo or name stands here: the jam's rule 15(d) allows one logo, the engine's own, and that one
	// needs Epic's trademark licence accepted first (a card for it is added when the human has done that).
	const FACBootCard Cards[] =
	{
		{ TEXT("made in four days by"), TEXT("ONE PERSON AND A ROOM FULL OF MACHINES") },
		{ TEXT("best with"), TEXT("HEADPHONES") },
	};

	const float FadeIn = 0.45f;
	const float Hold = 2.2f;
	const float HoldAuto = 0.6f;      // a test run does not sit through them
	const float FadeOut = 0.45f;
	const float Gap = 0.30f;
	const float TitleFade = 0.5f;
	const float LoadSliceHeld = 12.0f;   // ms of loading a frame while a card stands still
	const float LoadSliceMoving = 4.0f;  // and while one is fading
}

// ------------------------------------------------------------------------------------------------ the record

FACLaunch& FACLaunch::Get()
{
	static FACLaunch Record;
	return Record;
}

void FACLaunch::Mark(const TCHAR* What)
{
	for (const TPair<FString, double>& Known : Marks)
	{
		if (Known.Key == What)
		{
			return;
		}
	}
	const double Seconds = FPlatformTime::Seconds() - GStartTime;
	Marks.Emplace(What, Seconds);
	UE_LOG(LogTemp, Display, TEXT("ACLAUNCH %s %.2f"), What, Seconds);
}

void FACLaunch::Note(const TCHAR* What, double Value)
{
	for (TPair<FString, double>& Known : Notes)
	{
		if (Known.Key == What)
		{
			Known.Value = Value;
			return;
		}
	}
	Notes.Emplace(What, Value);
}

void FACLaunch::Frame(const TCHAR* Stage, double Seconds)
{
	for (TPair<FString, double>& Known : Slowest)
	{
		if (Known.Key == Stage)
		{
			Known.Value = FMath::Max(Known.Value, Seconds);
			return;
		}
	}
	Slowest.Emplace(Stage, Seconds);
}

void FACLaunch::Save()
{
	if (Stamp.IsEmpty())
	{
		Stamp = FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S"));
	}
	FString Block = FString::Printf(TEXT("launch %s\n"), *Stamp);
	for (const TPair<FString, double>& Each : Marks)
	{
		Block += FString::Printf(TEXT("  at %7.2f s  %s\n"), Each.Value, *Each.Key);
	}
	for (const TPair<FString, double>& Each : Slowest)
	{
		Block += FString::Printf(TEXT("  slowest frame, %s: %.0f ms\n"), *Each.Key, Each.Value * 1000.0);
	}
	for (const TPair<FString, double>& Each : Notes)
	{
		Block += FString::Printf(TEXT("  %s: %.0f\n"), *Each.Key, Each.Value);
	}
	// One file per launch, written whole each time (the film adds to its own block when it ends), and the
	// newest also under a fixed name for whoever reads it next.
	const FString Folder = FPaths::ProjectSavedDir() / TEXT("PlayNotes");
	const FString Name = FString::Printf(TEXT("launch_%s.txt"), *Stamp.Replace(TEXT(":"), TEXT("")).Replace(TEXT(" "), TEXT("_")));
	FFileHelper::SaveStringToFile(Block, *(Folder / Name));
	FFileHelper::SaveStringToFile(Block, *(Folder / TEXT("launch_last.txt")));
}

// ------------------------------------------------------------------------------------------------ the boot

AACBootMode::AACBootMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr;      // nobody stands anywhere yet
	HUDClass = AACHUD::StaticClass();
}

int32 AACBootMode::NumCards()
{
	return UE_ARRAY_COUNT(Cards);
}

const FACBootCard& AACBootMode::GetCard(int32 Index)
{
	return Cards[FMath::Clamp(Index, 0, NumCards() - 1)];
}

void AACBootMode::StartPlay()
{
	Super::StartPlay();
	FACLaunch& Launch = FACLaunch::Get();
	Launch.bBooted = true;
	Launch.Mark(TEXT("boot map begins"));
	bAuto = FParse::Param(FCommandLine::Get(), TEXT("ACAutoPlay"));

	// The boot map has nothing in it to draw. With the world's rendering off, the first frame needs only what
	// lettering needs, and the window has a picture in it at once.
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		Viewport->bDisableWorldRendering = true;
	}

	// The film's map comes in behind the cards.
	LoadPackageAsync(MainMap, FLoadPackageAsyncDelegate::CreateUObject(this, &AACBootMode::MainLoaded), 0, PKG_ContainsMap);
}

void AACBootMode::MainLoaded(const FName& /*PackageName*/, UPackage* Package, EAsyncLoadingResult::Type Result)
{
	FACLaunch& Launch = FACLaunch::Get();
	bMainLoaded = true;
	bMainFailed = Result != EAsyncLoadingResult::Succeeded || Package == nullptr;
	Launch.LevelLoaded = 1.0f;
	Launch.Mark(bMainFailed ? TEXT("film map failed to preload") : TEXT("film map in memory"));
	if (!bMainFailed)
	{
		MainPackage = Package;
		// The travel collects garbage after this world is gone and before it looks for the new one. A map found
		// in memory is used as it is; one that was collected is read from disk again, on a frozen picture.
		if (UWorld* Main = UWorld::FindWorldInPackage(Package))
		{
			Main->AddToRoot();   // the engine roots the world it plays and takes the root away when it leaves it
		}
	}
}

bool AACBootMode::AnyKey() const
{
	const APlayerController* Hands = UGameplayStatics::GetPlayerController(this, 0);
	if (!Hands || bAuto)
	{
		return false;
	}
	for (const FKey& Key : { EKeys::SpaceBar, EKeys::Enter, EKeys::Escape, EKeys::LeftMouseButton, EKeys::Gamepad_FaceButton_Bottom })
	{
		if (Hands->WasInputKeyJustPressed(Key))
		{
			return true;
		}
	}
	return false;
}

void AACBootMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FACLaunch& Launch = FACLaunch::Get();
	const double Now = FPlatformTime::Seconds();
	Launch.Mark(TEXT("boot map first tick"));
	if (bTravelling)
	{
		return;
	}
	++FramesShown;
	if (FramesShown > 3)
	{
		Launch.Frame(TEXT("cards"), FApp::GetDeltaTime());   // the first frames carry the engine's own start
	}

	if (!bMainLoaded)
	{
		const float Percent = GetAsyncLoadPercentage(FName(MainMap));
		if (Percent >= 0.0f)
		{
			Launch.LevelLoaded = FMath::Max(Launch.LevelLoaded, FMath::Min(Percent / 100.0f, 0.99f));
		}
	}

	const float HoldFor = bAuto ? HoldAuto : Hold;
	const float CardSpan = FadeIn + HoldFor + FadeOut + Gap;
	bool bStill = true;
	if (!bTitle)
	{
		if (CardBegan < 0.0 && FramesShown >= 3)
		{
			// Two frames have been shown: the window is up and black. The first card starts from there.
			Card = 0;
			CardBegan = Now;
			Launch.Mark(TEXT("first card"));
		}
		if (Card >= 0)
		{
			float Age = static_cast<float>(Now - CardBegan);
			if (AnyKey() && Age < FadeIn + HoldFor)
			{
				CardBegan = Now - (FadeIn + HoldFor);   // a key lets go of the card: it fades from here
				Age = FadeIn + HoldFor;
			}
			if (Age < FadeIn)
			{
				CardAlpha = Age / FadeIn;
				bStill = false;
			}
			else if (Age < FadeIn + HoldFor)
			{
				CardAlpha = 1.0f;
				static bool bFitted = false;
				if (!bFitted && Age > FadeIn + 0.2f)
				{
					// Measuring the machine stops the game for seconds on a first launch. Here it stops a card that is not moving.
					bFitted = true;
					AACGameMode::FitPictureToMachine();
					CardBegan += FPlatformTime::Seconds() - Now;   // the card is owed the time it stood frozen
					Launch.Mark(TEXT("picture fitted to the machine (under a card)"));
				}
				static const bool bShots = FParse::Param(FCommandLine::Get(), TEXT("ACAutoShots"));
				static int32 Shot = -1;
				if (bShots && Shot != Card && Age > FadeIn + HoldFor * 0.5f)
				{
					Shot = Card;
					FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("boot_%02d"), Card), true, false);
				}
			}
			else if (Age < FadeIn + HoldFor + FadeOut)
			{
				CardAlpha = 1.0f - (Age - FadeIn - HoldFor) / FadeOut;
				bStill = false;
			}
			else
			{
				CardAlpha = 0.0f;
				if (Age >= CardSpan)
				{
					if (Card + 1 < NumCards())
					{
						++Card;
						CardBegan = Now;
					}
					else
					{
						Card = -1;
						bTitle = true;
						TitleBegan = Now;
						Launch.Mark(TEXT("cards over, title"));
					}
				}
			}
		}
	}
	else
	{
		const float Age = static_cast<float>(Now - TitleBegan);
		TitleAlpha = FMath::Clamp(Age / TitleFade, 0.0f, 1.0f);
		bStill = TitleAlpha >= 1.0f;
		// The title has to have been seen whole for a moment before the picture freezes for the travel.
		if (bMainLoaded && Age > TitleFade + 0.25f)
		{
			Travel();
			return;
		}
	}

	// Loading gets most of a frame while nothing on screen moves, and little while a card fades.
	static IConsoleVariable* Slice = IConsoleManager::Get().FindConsoleVariable(TEXT("s.AsyncLoadingTimeLimit"));
	if (Slice && !bMainLoaded)
	{
		Slice->Set(bStill ? LoadSliceHeld : LoadSliceMoving, ECVF_SetByCode);
	}
}

void AACBootMode::Travel()
{
	bTravelling = true;
	FACLaunch& Launch = FACLaunch::Get();
	Launch.Mark(TEXT("travel to the film map"));
	if (IConsoleVariable* Slice = IConsoleManager::Get().FindConsoleVariable(TEXT("s.AsyncLoadingTimeLimit")))
	{
		Slice->Set(5.0f, ECVF_SetByCode);   // the engine's own value
	}
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		Viewport->bDisableWorldRendering = false;   // it belongs to the window, not to this map: give it back
	}
	UGameplayStatics::OpenLevel(this, FName(MainMap), true);
}
