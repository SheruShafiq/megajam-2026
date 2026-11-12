#include "ACHUD.h"

#include "ACCombatSubsystem.h"
#include "ACDirector.h"
#include "ACEnemy.h"
#include "ACGameMode.h"
#include "ACPlayer.h"
#include "ACTuning.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"

void AACHUD::TextAt(const FString& Text, float CentreX, float Y, float Scale, const FLinearColor& Color)
{
	if (Text.IsEmpty())
	{
		return;
	}
	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	float Width = 0.0f;
	float Height = 0.0f;
	GetTextSize(Text, Width, Height, Font, Scale);
	DrawText(Text, FLinearColor(0, 0, 0, Color.A * 0.8f), CentreX - Width * 0.5f + 2.0f, Y + 2.0f, Font, Scale, false);
	DrawText(Text, Color, CentreX - Width * 0.5f, Y, Font, Scale, false);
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
			TextAt(Readout, W * 0.5f, H * 0.80f, 1.4f * S, Color);
		}

		if (Player->bLastParryGood && Player->bLastParryPerfect && SinceParry < 0.7f)
		{
			TextAt(TEXT("EXACT"), W * 0.5f, H * 0.755f, 2.0f * S, FLinearColor(1.0f, 0.82f, 0.42f, 1.0f - SinceParry / 0.7f));
		}

		if (RealNow - Player->RefuseStamp < 1.2)
		{
			TextAt(TEXT("He will not."), W * 0.5f, H * 0.62f, 2.4f * S, FLinearColor(0.9f, 0.9f, 0.9f, 1));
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
				TextAt(Nearest->GetCurrentLine(), W * 0.5f, H * (bInCut ? 0.90f : 0.86f), 2.4f * S, Paper);
			}
		}
	}

	if (Director)
	{
		const bool bOnBlack = Director->Black >= 0.99f;
		if (bOnBlack)
		{
			// A title card: small line above, large line below, in the middle of the dark.
			TextAt(Director->CardSmall, W * 0.5f, H * 0.40f, 2.4f * S, Paper);
			TextAt(Director->CardLarge, W * 0.5f, H * (Director->CardSmall.IsEmpty() ? 0.44f : 0.49f), 5.2f * S, Paper);
		}
		else
		{
			// Over a picture: a lower third.
			TextAt(Director->CardSmall, W * 0.5f, H * 0.735f, 2.0f * S, FLinearColor(0.85f, 0.2f, 0.16f, 1.0f));
			TextAt(Director->CardLarge, W * 0.5f, H * 0.78f, 3.6f * S, Paper);
		}
		if (!Director->Line.IsEmpty())
		{
			TextAt(Director->Speaker, W * 0.5f, H * 0.775f, 1.6f * S, FLinearColor(0.85f, 0.2f, 0.16f, 1.0f));
			TextAt(Director->Line, W * 0.5f, H * 0.815f, 2.6f * S, Paper);
		}
		if (!Director->Prompt.IsEmpty())
		{
			const float Pulse = 0.55f + 0.45f * FMath::Abs(FMath::Sin(static_cast<float>(RealNow) * 3.0f));
			TextAt(FString::Printf(TEXT("[ %s ]"), *Director->Prompt), W * 0.5f, H * 0.92f, 2.2f * S, FLinearColor(Paper.R, Paper.G, Paper.B, Pulse));
		}
		if (!Director->Credit.IsEmpty())
		{
			TextAt(Director->Credit, W * 0.5f, H * 0.60f, 1.7f * S, FLinearColor(Paper.R, Paper.G, Paper.B, 0.8f));
		}
		if (!Director->Hint.IsEmpty())
		{
			TextAt(Director->Hint, W * 0.5f, H * 0.955f, 1.5f * S, FLinearColor(Paper.R, Paper.G, Paper.B, 0.75f));
		}
		if (Director->CountShown >= 0)
		{
			// The fourth count, counted. Top right, large, where a film's timecode would sit.
			const FString Count = FString::Printf(TEXT("%03d / 114"), Director->CountShown);
			TextAt(TEXT("COUNT FOUR"), W * 0.86f, H * 0.135f, 1.6f * S, FLinearColor(0.85f, 0.2f, 0.16f, 1.0f));
			TextAt(Count, W * 0.86f, H * 0.165f, 3.6f * S, Paper);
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
			TextAt(TEXT("HELD"), W * 0.5f, H * 0.40f, 5.0f * S, Paper);
			TextAt(TEXT("ESC  go on        Q  leave"), W * 0.5f, H * 0.52f, 2.0f * S, Paper);
			TextAt(TEXT("1  2  3   picture quality: lighter to fuller"), W * 0.5f, H * 0.58f, 1.5f * S, FLinearColor(Paper.R, Paper.G, Paper.B, 0.7f));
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
				TextAt(TEXT("CUT"), W * 0.5f, H * 0.44f, 4.0f * S, Paper);
			}
		}
		else if (GameMode->TakeAge() < 1.6f && GameMode->GetTake() > 1)
		{
			TextAt(FString::Printf(TEXT("TAKE %d"), GameMode->GetTake()), W * 0.5f, H * 0.2f, 3.0f * S, Paper);
		}
	}
}
