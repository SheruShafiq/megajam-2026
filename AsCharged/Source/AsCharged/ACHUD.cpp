#include "ACHUD.h"
#include "ACUpscale.h"

#include "ACCombatSubsystem.h"
#include "ACDirector.h"
#include "ACEnemy.h"
#include "ACGameMode.h"
#include "ACPlayer.h"
#include "ACTuning.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "Fonts/FontCache.h"
#include "GameFramework/GameUserSettings.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"

// The film's lettering uses one family in four cuts, so it reads as designed rather than typed:
//   Light, wide open, capitals: what the film calls itself (titles, HELD).
//   Bold, small, wide open, capitals, red: labels (the count, who is speaking, a key to press).
//   Italic: anything a person says.
//   Regular: what the court writes down, and instructions.

void AACHUD::Type(const FString& Text, float CentreX, float Y, float Px, const FLinearColor& Color, const TCHAR* Face, int32 Tracking)
{
	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	if (Text.IsEmpty() || !Canvas || !Font || Color.A <= 0.0f || !FSlateApplication::IsInitialized())
	{
		return;
	}
	const float Scale = Canvas->ClipY / 1080.0f;
	// Slate sizes type in points at 96 to the inch: three quarters of the pixel height.
	FSlateFontInfo Info(Font, FMath::Max(6.0f, Px * Scale * 0.75f), FName(Face));
	Info.LetterSpacing = Tracking;
	// The canvas's plain text item sets letters one by one and ignores tracking. The shaper does not:
	// shape the line first (kerning and tracking), then hand the canvas the finished row of glyphs.
	const TSharedRef<FSlateFontCache> FontCache = FSlateApplication::Get().GetRenderer()->GetFontCache();
	const FShapedGlyphSequenceRef Shaped = FontCache->ShapeBidirectionalText(Text, Info, 1.0f, TextBiDi::ETextDirection::LeftToRight, ETextShapingMethod::KerningOnly);
	FCanvasShapedTextItem Item(FVector2D(CentreX, Y), Shaped, Color);
	Item.bCentreX = true;
	Item.EnableShadow(FLinearColor(0, 0, 0, Color.A * 0.85f), FVector2D(2.0f, 2.0f) * FMath::Max(Scale, 0.5f));
	Canvas->DrawItem(Item);
}

void AACHUD::Rule(float CentreX, float Y, float Width, const FLinearColor& Color)
{
	const float Thick = FMath::Max(1.0f, FMath::RoundToFloat(2.0f * Canvas->ClipY / 1080.0f));
	DrawRect(Color, CentreX - Width * 0.5f, Y, Width, Thick);
}

void AACHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float S = H / 1080.0f;
	const double RealNow = FPlatformTime::Seconds();
	const FLinearColor Paper(0.93f, 0.91f, 0.86f, 1.0f);
	const FLinearColor Red(0.85f, 0.2f, 0.16f, 1.0f);
	const FLinearColor Label(0.96f, 0.33f, 0.27f, 1.0f);   // the same red, lifted so small capitals hold over a picture
	auto Faded = [](const FLinearColor& Color, float Alpha) { return FLinearColor(Color.R, Color.G, Color.B, Color.A * Alpha); };

	const AACPlayer* Player = Cast<AACPlayer>(GetOwningPawn());
	const UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	const AACGameMode* GameMode = GetWorld()->GetAuthGameMode<AACGameMode>();
	const AACDirector* Director = GameMode ? GameMode->GetDirector() : nullptr;
	const bool bInCut = Combat && Combat->IsInCut();
	const bool bFilm = Director && Director->OwnsCamera();
	const bool bBars = bInCut || (Director && Director->bBars);

	// The film's black: title cards sit on it.
	if (Director && Director->Black > 0.0f)
	{
		DrawRect(FLinearColor(0, 0, 0, FMath::Clamp(Director->Black, 0.0f, 1.0f)), 0, 0, W, H);
	}

	// Every composed shot wears film bars; they snap on with the cut.
	const float Bar = H * 0.115f;
	if (bBars)
	{
		DrawRect(FLinearColor::Black, 0, 0, W, Bar);
		DrawRect(FLinearColor::Black, 0, H - Bar, W, Bar);
	}

	if (Player && Player->SinceHitReal() < 0.22f)
	{
		// Struck: the frame bleeds for a moment.
		const float Fade = 1.0f - Player->SinceHitReal() / 0.22f;
		DrawRect(FLinearColor(0.55f, 0.03f, 0.02f, 0.38f * Fade), 0, 0, W, H);
	}

	if (Player && !bFilm && Player->GetAgency() == EACAgency::Fight)
	{
		// Health: five marks, bottom left.
		const float Mark = 26.0f * S;
		const float Gap = 8.0f * S;
		const float Left = 60.0f * S;
		const float Bottom = H - 70.0f * S;
		if (!bInCut)
		{
			for (int32 Index = 0; Index < Player->GetMaxHealth(); ++Index)
			{
				const bool bFull = Index < Player->GetHealth();
				DrawRect(bFull ? FLinearColor(0.92f, 0.9f, 0.85f, 0.95f) : FLinearColor(0.2f, 0.2f, 0.2f, 0.6f),
					Left + Index * (Mark + Gap), Bottom, Mark, Mark * 0.42f);
			}
			if (Player->bMeterEnabled)
			{
				const float MeterWidth = 5.0f * Mark + 4.0f * Gap;
				DrawRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.6f), Left, Bottom + Mark * 0.62f, MeterWidth, 5.0f * S);
				DrawRect(FLinearColor(0.85f, 0.12f, 0.1f, 0.95f), Left, Bottom + Mark * 0.62f, MeterWidth * Player->GetMeter(), 5.0f * S);
			}
			if (Player->IsAiming())
			{
				const float Dot = 5.0f * S;
				DrawRect(FLinearColor(1, 1, 1, 0.9f), W * 0.5f - Dot * 0.5f, H * 0.5f - Dot * 0.5f, Dot, Dot);
			}
		}

		// Parry timing, while the feel is being tuned.
		const float SinceParry = static_cast<float>(RealNow - Player->LastParryStamp);
		if (SinceParry < 1.1f && CVarACShowTiming.GetValueOnGameThread() != 0)
		{
			const float Window = CVarACParryWindow.GetValueOnGameThread();
			FString Readout;
			if (Player->bLastParryGood)
			{
				Readout = FString::Printf(TEXT("PARRY  %d ms"), FMath::RoundToInt(Player->LastParryLead * 1000.0f));
			}
			else if (Player->LastParryLead <= -99.0f)
			{
				Readout = TEXT("NO PARRY");
			}
			else if (Player->LastParryLead < 0.0f)
			{
				Readout = FString::Printf(TEXT("LATE  %d ms"), FMath::RoundToInt(-Player->LastParryLead * 1000.0f));
			}
			else
			{
				Readout = FString::Printf(TEXT("EARLY  %d ms"), FMath::RoundToInt((Player->LastParryLead - Window) * 1000.0f));
			}
			const FLinearColor Color = Player->bLastParryGood ? FLinearColor(1, 0.95f, 0.8f, 1) : FLinearColor(0.9f, 0.25f, 0.2f, 1);
			Type(Readout, W * 0.5f, H * 0.80f, 19.0f, Color, TEXT("Bold"), 220);
		}

		if (Player->bLastParryGood && Player->bLastParryPerfect && SinceParry < 0.7f)
		{
			Type(TEXT("EXACT"), W * 0.5f, H * 0.752f, 30.0f, FLinearColor(1.0f, 0.82f, 0.42f, 1.0f - SinceParry / 0.7f), TEXT("Bold"), 520);
		}

		if (RealNow - Player->RefuseStamp < 1.2)
		{
			Type(TEXT("He will not."), W * 0.5f, H * 0.62f, 38.0f, FLinearColor(0.9f, 0.9f, 0.9f, 1), TEXT("Italic"));
		}

		// The nearest fighter's guard, top centre, and the line they are saying.
		const AACEnemy* Nearest = nullptr;
		float NearestDistance = 2200.0f;
		for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
		{
			const float Distance = FVector::Dist(It->GetActorLocation(), Player->GetActorLocation());
			if (!It->IsDown() && !It->IsDormant() && Distance < NearestDistance)
			{
				NearestDistance = Distance;
				Nearest = *It;
			}
		}
		if (Nearest)
		{
			if (!bInCut && Nearest->MaxPosture > 0.0f)
			{
				const float BarWidth = 420.0f * S;
				const float Top = 64.0f * S;
				DrawRect(FLinearColor(0.08f, 0.08f, 0.08f, 0.6f), W * 0.5f - BarWidth * 0.5f, Top, BarWidth, 6.0f * S);
				const float Fill = BarWidth * FMath::Clamp(Nearest->GetPosture01(), 0.0f, 1.0f);
				DrawRect(FLinearColor(0.95f, 0.75f, 0.3f, 0.95f), W * 0.5f - Fill * 0.5f, Top, Fill, 6.0f * S);
			}
			if (RealNow - Nearest->GetLineStamp() < 3.4 && !Nearest->GetCurrentLine().IsEmpty())
			{
				Type(Nearest->GetCurrentLine(), W * 0.5f, H * (bInCut ? 0.898f : 0.858f), 38.0f, Paper, TEXT("Italic"));
			}
		}
	}

	if (Director)
	{
		const bool bOnBlack = Director->Black >= 0.99f;
		if (bOnBlack)
		{
			// A title card, in the middle of the dark. Its large line is the film speaking in capitals;
			// a small line above it is a sentence, set off by a short red rule.
			const bool bAlone = Director->CardSmall.IsEmpty() || Director->CardLarge.IsEmpty();
			if (bAlone)
			{
				const bool bName = !Director->CardLarge.IsEmpty();
				if (bName)
				{
					Type(Director->CardLarge, W * 0.5f, H * 0.415f, 104.0f, Paper, TEXT("Light"), 460);
					Rule(W * 0.5f, H * 0.555f, 64.0f * S, Red);
				}
				else
				{
					Type(Director->CardSmall, W * 0.5f, H * 0.465f, 40.0f, Paper, TEXT("Italic"));
				}
			}
			else
			{
				Type(Director->CardSmall, W * 0.5f, H * 0.378f, 34.0f, Faded(Paper, 0.85f), TEXT("Italic"));
				Rule(W * 0.5f, H * 0.447f, 64.0f * S, Red);
				Type(Director->CardLarge, W * 0.5f, H * 0.475f, 76.0f, Paper, TEXT("Light"), 380);
			}
		}
		else
		{
			// Over a picture: a lower third. The label in red capitals, the words under it.
			Type(Director->CardSmall, W * 0.5f, H * 0.738f, 22.0f, Label, TEXT("Bold"), 520);
			Type(Director->CardLarge, W * 0.5f, H * 0.772f, 46.0f, Paper, TEXT("Regular"));
		}
		if (!Director->Line.IsEmpty())
		{
			Type(Director->Speaker.ToUpper(), W * 0.5f, H * 0.772f, 20.0f, Label, TEXT("Bold"), 460);
			Type(Director->Line, W * 0.5f, H * 0.806f, 40.0f, Paper, TEXT("Italic"));
		}
		if (!Director->Prompt.IsEmpty())
		{
			const float Pulse = 0.55f + 0.45f * FMath::Abs(FMath::Sin(static_cast<float>(RealNow) * 3.0f));
			Type(Director->Prompt.ToUpper(), W * 0.5f, H * 0.918f, 19.0f, Faded(Paper, Pulse), TEXT("Bold"), 620);
			Rule(W * 0.5f, H * 0.918f + 34.0f * S, 40.0f * S, Faded(Paper, Pulse * 0.7f));
		}
		if (!Director->Credit.IsEmpty())
		{
			Type(Director->Credit, W * 0.5f, H * 0.60f, 23.0f, Faded(Paper, 0.8f), TEXT("Regular"), 40);
		}
		if (!Director->Hint.IsEmpty())
		{
			Type(Director->Hint, W * 0.5f, H * 0.955f, 23.0f, Faded(Paper, 0.9f), TEXT("Regular"), 30);
		}
		if (Director->CountShown >= 0)
		{
			// The fourth count, counted. Top right, large, where a film's timecode would sit.
			const FString Count = FString::Printf(TEXT("%03d / 114"), Director->CountShown);
			Type(TEXT("COUNT FOUR"), W * 0.86f, H * 0.132f, 20.0f, Label, TEXT("Bold"), 460);
			Type(Count, W * 0.86f, H * 0.16f, 58.0f, Paper, TEXT("Light"), 60);
		}
		// The gavel: one white frame that dies fast.
		const float SinceFlash = static_cast<float>(RealNow - Director->FlashStamp);
		if (SinceFlash < 0.12f)
		{
			DrawRect(FLinearColor(1, 1, 1, 1.0f - SinceFlash / 0.12f), 0, 0, W, H);
		}
	}

	if (const APlayerController* PC = GetOwningPlayerController())
	{
		if (PC->IsPaused())
		{
			DrawRect(FLinearColor(0, 0, 0, 0.72f), 0, 0, W, H);
			Type(TEXT("HELD"), W * 0.5f, H * 0.345f, 104.0f, Paper, TEXT("Light"), 460);
			Rule(W * 0.5f, H * 0.485f, 64.0f * S, Red);
			Type(TEXT("ESC   go on            Q   leave"), W * 0.5f, H * 0.52f, 28.0f, Paper, TEXT("Regular"), 40);
			const UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
			const int32 Level = Settings ? Settings->GetOverallScalabilityLevel() : -1;
			const FString Now = Level >= 1 && Level <= 3 ? FString::Printf(TEXT("     now %d"), Level) : (Level == 0 ? FString(TEXT("     now lightest")) : FString(TEXT("     now fitted to this machine")));
			Type(TEXT("1   2   3     picture quality, lighter to fuller") + Now, W * 0.5f, H * 0.58f, 21.0f, Faded(Paper, 0.7f), TEXT("Regular"), 40);
			if (ACUpscale::Available())
			{
				Type(FString(TEXT("4     DLSS     now ")) + (ACUpscale::On() ? TEXT("on") : TEXT("off")), W * 0.5f, H * 0.625f, 21.0f, Faded(Paper, 0.7f), TEXT("Regular"), 40);
			}
		}
	}

	if (GameMode)
	{
		// Falling is a cut to black, then the slate for the next take.
		const float Dead = GameMode->DeadAge();
		if (Dead >= 0.0f)
		{
			DrawRect(FLinearColor(0, 0, 0, FMath::Clamp(Dead / 0.12f, 0.0f, 1.0f)), 0, 0, W, H);
			if (Dead > 0.35f)
			{
				Type(TEXT("CUT"), W * 0.5f, H * 0.40f, 150.0f, Paper, TEXT("Bold"), 300);
			}
		}
		else if (GameMode->TakeAge() < 1.6f && GameMode->GetTake() > 1)
		{
			Type(FString::Printf(TEXT("TAKE %d"), GameMode->GetTake()), W * 0.5f, H * 0.19f, 40.0f, Paper, TEXT("Bold"), 520);
			Rule(W * 0.5f, H * 0.19f + 60.0f * S, 64.0f * S, Red);
		}
	}
}
