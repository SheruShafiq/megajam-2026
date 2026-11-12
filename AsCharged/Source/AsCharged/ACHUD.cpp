#include "ACHUD.h"

#include "ACLaunch.h"
#include "ACMenuSurface.h"
#include "ACSoundBank.h"
#include "CanvasItem.h"
#include "Engine/Texture2D.h"
#include "ACUpscale.h"

#include "ACCombatSubsystem.h"
#include "ACDirector.h"
#include "ACEnemy.h"
#include "ACGameMode.h"
#include "ACPlayer.h"
#include "ACPlayerController.h"
#include "ACSettings.h"
#include "Misc/App.h"
#include "ACTuning.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontCache.h"
#include "Misc/Paths.h"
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
	TypeAt(Text, CentreX, Y, Px, Color, Face, Tracking, 0);
}

float AACHUD::TypeAt(const FString& Text, float X, float Y, float Px, const FLinearColor& Color, const TCHAR* Face, int32 Tracking, int32 Align, bool bDraw)
{
	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	if (Text.IsEmpty() || !Canvas || !Font || !FSlateApplication::IsInitialized())
	{
		return 0.0f;
	}
	const float Scale = Canvas->ClipY / 1080.0f;
	// Slate sizes type in points at 96 to the inch: three quarters of the pixel height.
	// Three families. The engine's own (Roboto) for speech and for anything read at length. Two that are files in
	// Content/Fonts (SIL Open Font License, see DEVLOG): "Carved", Roman inscriptional capitals, what is cut over a
	// courthouse door and what a title card wears; and "Typed", a typewriter, the face of both a charge sheet and a
	// shooting script. If the files are not there the engine's font stands in.
	static TSharedPtr<const FCompositeFont> Carved, Typed;
	static bool bLooked = false;
	if (!bLooked)
	{
		bLooked = true;
		const FString Folder = FPaths::ProjectContentDir() / TEXT("Fonts");
		const auto Family = [&Folder](std::initializer_list<TTuple<const TCHAR*, const TCHAR*>> Cuts) -> TSharedPtr<const FCompositeFont>
		{
			TSharedRef<FCompositeFont> Made = MakeShared<FCompositeFont>();
			for (const auto& Cut : Cuts)
			{
				const FString File = Folder / Cut.Get<1>();
				if (!FPaths::FileExists(File))
				{
					return nullptr;
				}
				Made->DefaultTypeface.Fonts.Add(FTypefaceEntry(Cut.Get<0>(), File, EFontHinting::Default, EFontLoadingPolicy::LazyLoad));
			}
			return Made;
		};
		Carved = Family({ MakeTuple(TEXT("Regular"), TEXT("Cinzel-Regular.ttf")), MakeTuple(TEXT("Bold"), TEXT("Cinzel-Bold.ttf")) });
		Typed = Family({ MakeTuple(TEXT("Regular"), TEXT("CourierPrime-Regular.ttf")), MakeTuple(TEXT("Bold"), TEXT("CourierPrime-Bold.ttf")),
			MakeTuple(TEXT("Italic"), TEXT("CourierPrime-Italic.ttf")) });
	}
	const FString Cut(Face);
	const float Points = FMath::Max(6.0f, Px * Scale * 0.75f);
	FSlateFontInfo Info(Font, Points, FName(Face));
	if (Cut.StartsWith(TEXT("Carved")))
	{
		Info = Carved ? FSlateFontInfo(Carved, Points, FName(Cut == TEXT("CarvedBold") ? TEXT("Bold") : TEXT("Regular"))) : FSlateFontInfo(Font, Points, FName(Cut == TEXT("CarvedBold") ? TEXT("Bold") : TEXT("Light")));
	}
	else if (Cut.StartsWith(TEXT("Typed")))
	{
		const TCHAR* Which = Cut == TEXT("TypedBold") ? TEXT("Bold") : (Cut == TEXT("TypedItalic") ? TEXT("Italic") : TEXT("Regular"));
		Info = Typed ? FSlateFontInfo(Typed, Points, FName(Which)) : FSlateFontInfo(Font, Points, FName(Which));
	}
	Info.LetterSpacing = Tracking;
	// The canvas's plain text item sets letters one by one and ignores tracking. The shaper does not:
	// shape the line first (kerning and tracking), then hand the canvas the finished row of glyphs.
	const TSharedRef<FSlateFontCache> FontCache = FSlateApplication::Get().GetRenderer()->GetFontCache();
	const FShapedGlyphSequenceRef Shaped = FontCache->ShapeBidirectionalText(Text, Info, 1.0f, TextBiDi::ETextDirection::LeftToRight, ETextShapingMethod::KerningOnly);
	const float Width = static_cast<float>(Shaped->GetMeasuredWidth());
	if (!bDraw || Color.A <= 0.0f)
	{
		return Width;
	}
	const float Left = Align < 0 ? X : (Align > 0 ? X - Width : X - Width * 0.5f);
	FCanvasShapedTextItem Item(FVector2D(Left, Y), Shaped, Color);
	Item.EnableShadow(FLinearColor(0, 0, 0, Color.A * 0.85f), FVector2D(2.0f, 2.0f) * FMath::Max(Scale, 0.5f));
	Canvas->DrawItem(Item);
	return Width;
}

float AACHUD::Paragraph(const FString& Text, float X, float Y, float Width, float Px, float Leading, const FLinearColor& Color, const TCHAR* Face, int32 MaxLines)
{
	TArray<FString> Words;
	Text.ParseIntoArray(Words, TEXT(" "), true);
	FString Line;
	int32 Lines = 0;
	for (int32 Index = 0; Index <= Words.Num() && Lines < MaxLines; ++Index)
	{
		const FString Longer = Index < Words.Num() ? (Line.IsEmpty() ? Words[Index] : Line + TEXT(" ") + Words[Index]) : FString();
		if (Index == Words.Num() || TypeAt(Longer, X, Y, Px, Color, Face, 0, -1, false) > Width)
		{
			if (!Line.IsEmpty())
			{
				TypeAt(Line, X, Y + Lines * Leading, Px, Color, Face, 0, -1);
				++Lines;
			}
			Line = Index < Words.Num() ? Words[Index] : FString();
		}
		else
		{
			Line = Longer;
		}
	}
	return Lines * Leading;
}

void AACHUD::Rule(float CentreX, float Y, float Width, const FLinearColor& Color)
{
	const float Thick = FMath::Max(1.0f, FMath::RoundToFloat(2.0f * Canvas->ClipY / 1080.0f));
	DrawRect(Color, CentreX - Width * 0.5f, Y, Width, Thick);
}

void AACHUD::Keycap(const FString& Key, const FString& Verb, float CentreX, float Y, float Alpha, float ColumnLeft)
{
	const float S = Canvas->ClipY / 1080.0f;
	const FLinearColor Ink(0.93f, 0.91f, 0.86f, Alpha);
	const float Pad = 14.0f * S;
	const float KeyWidth = TypeAt(Key, 0, 0, 18.0f, Ink, TEXT("TypedBold"), 120, -1, false);
	const float VerbWidth = Verb.IsEmpty() ? 0.0f : TypeAt(Verb, 0, 0, 22.0f, Ink, TEXT("Regular"), 20, -1, false) + 16.0f * S;
	// In a list (ColumnLeft given) every cap is the same width and starts at the same place, so the verbs line up.
	const bool bColumn = ColumnLeft >= 0.0f;
	const float CapWidth = bColumn ? FMath::Max(KeyWidth + 2.0f * Pad, 74.0f * S) : KeyWidth + 2.0f * Pad;
	const float Left = bColumn ? ColumnLeft : CentreX - (CapWidth + VerbWidth) * 0.5f;
	const float Height = 34.0f * S;
	const float Line = FMath::Max(1.0f, FMath::RoundToFloat(1.5f * S));
	// the cap: four thin sides, nothing inside
	DrawRect(Ink, Left, Y, CapWidth, Line);
	DrawRect(Ink, Left, Y + Height - Line, CapWidth, Line);
	DrawRect(Ink, Left, Y, Line, Height);
	DrawRect(Ink, Left + CapWidth - Line, Y, Line, Height);
	TypeAt(Key, Left + (CapWidth - KeyWidth) * 0.5f + 2.0f * S, Y + 7.0f * S, 18.0f, Ink, TEXT("TypedBold"), 120, -1);
	if (!Verb.IsEmpty())
	{
		TypeAt(Verb, Left + CapWidth + 16.0f * S, Y + 3.0f * S, 22.0f, Ink, TEXT("Regular"), 20, -1);
	}
}

int32 AACHUD::HeldLineAt(const FVector2D& Position, float Top) const
{
	if (!Canvas)
	{
		return -1;
	}
	const float W = Canvas->ClipX, H = Canvas->ClipY, S = H / 1080.0f;
	const float Left = W * 0.5f - 110.0f * S;
	if (Top > 0.6f && bPapersDrawn)
	{
		// The title's menu on the bench: the choice is the paper under the point.
		for (int32 Index = 0; Index < 3; ++Index)
		{
			if (FMath::Abs(Position.X - PaperAt[Index].X) <= PaperHalf[Index].X && FMath::Abs(Position.Y - PaperAt[Index].Y) <= PaperHalf[Index].Y)
			{
				return Index;
			}
		}
		return -1;
	}
	const float Lines[] = { Top, Top + 0.055f, Top + 0.110f };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		if (Position.X >= Left && Position.X <= Left + 360.0f * S && Position.Y >= H * Lines[Index] - 6.0f * S && Position.Y <= H * Lines[Index] + 42.0f * S)
		{
			return Index;
		}
	}
	return -1;
}

void AACHUD::Keys(const FString& Text, float CentreX, float Y, float Px, const FLinearColor& Color)
{
	// Break the line into runs: capitals (keys) and everything else. Two or more spaces in the text stay as a gap.
	struct FRun { FString Words; bool bKey = false; float Width = 0.0f; };
	TArray<FRun> Runs;
	TArray<FString> Tokens;
	Text.ParseIntoArray(Tokens, TEXT(" "), false);
	for (const FString& Token : Tokens)
	{
		const bool bKey = Token.Len() > 0 && Token.ToUpper().Equals(Token, ESearchCase::CaseSensitive) && FChar::IsAlpha(Token[0]);
		if (Runs.Num() == 0 || Runs.Last().bKey != bKey)
		{
			Runs.AddDefaulted();
			Runs.Last().bKey = bKey;
		}
		Runs.Last().Words += (Runs.Last().Words.IsEmpty() ? TEXT("") : TEXT(" ")) + Token;
	}
	// A key is a thin outlined cap with its legend in it; LMB and RMB are a small mouse with that button filled.
	// (Until Nov 12 keys were only bold words inside a sentence, and the human said what that looked like.)
	const float S = Canvas->ClipY / 1080.0f;
	const float Pad = 11.0f * S, CapHeight = 30.0f * S, AfterCap = 10.0f * S, AfterWords = 34.0f * S;
	const float Line = FMath::Max(1.0f, FMath::RoundToFloat(1.5f * S));
	const float MouseWidth = 16.0f * S, MouseHeight = 22.0f * S;
	const auto IsMouse = [](const FString& Words) { return Words == TEXT("LMB") || Words == TEXT("RMB"); };
	float Total = 0.0f;
	for (FRun& Run : Runs)
	{
		if (Run.bKey)
		{
			Run.Width = (IsMouse(Run.Words) ? MouseWidth : TypeAt(Run.Words, 0, 0, 16.0f, Color, TEXT("TypedBold"), 120, -1, false)) + 2.0f * Pad;
			Total += Run.Width + AfterCap;
		}
		else
		{
			Run.Width = TypeAt(Run.Words, 0, 0, Px, Color, TEXT("Regular"), 20, -1, false);
			Total += Run.Width + AfterWords;
		}
	}
	float X = CentreX - (Total - AfterWords) * 0.5f;
	const float Top = Y - 4.0f * S;
	for (const FRun& Run : Runs)
	{
		if (!Run.bKey)
		{
			TypeAt(Run.Words, X, Y, Px, FLinearColor(Color.R, Color.G, Color.B, Color.A * 0.85f), TEXT("Regular"), 20, -1);
			X += Run.Width + AfterWords;
			continue;
		}
		DrawRect(Color, X, Top, Run.Width, Line);
		DrawRect(Color, X, Top + CapHeight - Line, Run.Width, Line);
		DrawRect(Color, X, Top, Line, CapHeight);
		DrawRect(Color, X + Run.Width - Line, Top, Line, CapHeight);
		if (IsMouse(Run.Words))
		{
			// The mouse: an upright body, a line across under its two buttons, and the button meant filled in.
			const float MX = X + Pad, MY = Top + (CapHeight - MouseHeight) * 0.5f, Split = MouseHeight * 0.42f;
			DrawRect(Color, MX, MY, MouseWidth, Line);
			DrawRect(Color, MX, MY + MouseHeight - Line, MouseWidth, Line);
			DrawRect(Color, MX, MY, Line, MouseHeight);
			DrawRect(Color, MX + MouseWidth - Line, MY, Line, MouseHeight);
			DrawRect(Color, MX, MY + Split, MouseWidth, Line);
			DrawRect(Color, MX + MouseWidth * 0.5f - Line * 0.5f, MY, Line, Split);
			const bool bLeft = Run.Words == TEXT("LMB");
			DrawRect(Color, bLeft ? MX : MX + MouseWidth * 0.5f, MY, MouseWidth * 0.5f, Split);
		}
		else
		{
			TypeAt(Run.Words, X + Pad + 1.0f * S, Top + 7.0f * S, 16.0f, Color, TEXT("TypedBold"), 120, -1);
		}
		X += Run.Width + AfterCap;
	}
}

void AACHUD::DrawTitle(float W, float H, float S, float Alpha, float Progress, bool bSlow, float Wide)
{
	const FLinearColor Paper(0.93f, 0.91f, 0.86f, Alpha);
	const FLinearColor Red(0.85f, 0.2f, 0.16f, Alpha);
	const float Thick = FMath::Max(1.0f, FMath::RoundToFloat(2.0f * S));
	const float Short = 64.0f * S;
	const float Line = 420.0f * S;
	Type(TEXT("AS CHARGED"), W * 0.5f, H * 0.415f, 100.0f, Paper, TEXT("Carved"), 300);
	if (Progress < 0.0f)
	{
		Rule(W * 0.5f, H * 0.555f, FMath::Lerp(Short, Line, FMath::Clamp(Wide, 0.0f, 1.0f)), Red);
		return;
	}
	// The launch's progress is the title's own rule: a faint line, filled in red from the left.
	DrawRect(FLinearColor(Paper.R, Paper.G, Paper.B, 0.16f * Alpha), W * 0.5f - Line * 0.5f, H * 0.555f, Line, Thick);
	DrawRect(Red, W * 0.5f - Line * 0.5f, H * 0.555f, Line * FMath::Clamp(Progress, 0.0f, 1.0f), Thick);
	if (bSlow)
	{
		Type(TEXT("Preparing the picture for this machine. This happens once."), W * 0.5f, H * 0.59f, 22.0f,
			FLinearColor(Paper.R, Paper.G, Paper.B, 0.6f * Alpha), TEXT("TypedItalic"));
	}
}

void AACHUD::DrawBoot(const AACBootMode& Boot, float W, float H, float S)
{
	DrawRect(FLinearColor::Black, 0, 0, W, H);
	FACLaunch::Get().Mark(TEXT("first picture in the window"));
	if (Boot.bTitle)
	{
		// The first half of the rule is the film's map coming in; the second half is filled on that map.
		DrawTitle(W, H, S, Boot.TitleAlpha, 0.5f * FACLaunch::Get().LevelLoaded, false);
		return;
	}
	if (Boot.Card < 0 || Boot.CardAlpha <= 0.0f)
	{
		return;
	}
	const FACBootCard& Card = AACBootMode::GetCard(Boot.Card);
	const float Alpha = Boot.CardAlpha;
	const FLinearColor Paper(0.93f, 0.91f, 0.86f, Alpha);
	Type(Card.Small, W * 0.5f, H * 0.405f, 30.0f, FLinearColor(Paper.R, Paper.G, Paper.B, 0.8f * Alpha), TEXT("TypedItalic"));
	Rule(W * 0.5f, H * 0.468f, 64.0f * S, FLinearColor(0.85f, 0.2f, 0.16f, Alpha));
	Type(Card.Large, W * 0.5f, H * 0.497f, 60.0f, Paper, TEXT("Carved"), 280);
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
	if (const AACBootMode* Boot = GetWorld()->GetAuthGameMode<AACBootMode>())
	{
		DrawBoot(*Boot, W, H, S);
		return;
	}
	const double RealNow = FPlatformTime::Seconds();
	const FLinearColor Paper(0.93f, 0.91f, 0.86f, 1.0f);
	const FLinearColor Red(0.85f, 0.2f, 0.16f, 1.0f);
	const FLinearColor Label(0.96f, 0.33f, 0.27f, 1.0f);   // the same red, lifted so small capitals hold over a picture
	auto Faded = [](const FLinearColor& Color, float Alpha) { return FLinearColor(Color.R, Color.G, Color.B, Color.A * Alpha); };

	FACSettings& Chosen = FACSettings::Get();
	if (FACMenu::Get().IsOpen())
	{
		// The settings take the whole picture and this function ends here, so they read the menu's input here too.
		// (They did not at first: the reading sat further down, past this return, and the human's mouse did nothing.)
		FACMenuInput& Input = FACMenuInput::Get();
		Input.Show(GetWorld(), true);
		FVector2D Point;
		const bool bPoint = Input.Point(Point);
		if (bPoint && Input.TakeMoved())
		{
			FACMenu::Get().Mouse(Point, false);
		}
		while (Input.TakeClick())
		{
			if (bPoint)
			{
				FACMenu::Get().Mouse(Point, true);
			}
		}
		EACMenuKey Steer;
		while (Input.TakeKey(Steer))
		{
			FACMenu::Get().Key(Steer);
		}
		if (FACMenu::Get().IsOpen())
		{
			DrawSettings(W, H, S);
			return;
		}
	}
	// Three things the settings ask of every line the HUD draws.
	static const float LineSizes[] = { 0.85f, 1.0f, 1.2f, 1.4f };
	const float Sub = LineSizes[FMath::Clamp(Chosen.Choice(TEXT("subsize")) + (Chosen.IsStarted() ? 0 : 1), 0, 3)];
	const float Flash = Chosen.Choice(TEXT("flashes")) > 0 ? 0.22f : 1.0f;
	const bool bHints = !Chosen.IsStarted() || Chosen.Choice(TEXT("hints")) > 0;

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

	// Spoken lines and hints sit on the lower bar when there is one. Over the open picture they get a soft dark
	// band of their own, so pale type never has to be read against a lit wall.
	if (!bBars && Director && (!Director->Line.IsEmpty() || (!Director->Hint.IsEmpty() && bHints) || !Director->Prompt.IsEmpty()))
	{
		const int32 Steps = 14;
		const float Band = H * 0.26f;
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			const float At = static_cast<float>(Step + 1) / Steps;
			DrawRect(FLinearColor(0, 0, 0, 0.62f * At * At), 0, H - Band + Band * Step / Steps, W, Band / Steps + 1.0f);
		}
	}

	if (Player && Player->SinceHitReal() < 0.22f)
	{
		// Struck: the frame bleeds for a moment.
		const float Fade = 1.0f - Player->SinceHitReal() / 0.22f;
		DrawRect(FLinearColor(0.55f, 0.03f, 0.02f, 0.38f * Fade * Flash), 0, 0, W, H);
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
			if (Player->GetGuardWear() > 0.02f)
			{
				// The held guard, wearing: a thin line over the marks that fills toward the moment it gives way.
				const float WearWidth = 5.0f * Mark + 4.0f * Gap;
				DrawRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.6f), Left, Bottom - 12.0f * S, WearWidth, 4.0f * S);
				DrawRect(FLinearColor(0.95f, 0.75f, 0.3f, 0.95f), Left, Bottom - 12.0f * S, WearWidth * FMath::Clamp(Player->GetGuardWear(), 0.0f, 1.0f), 4.0f * S);
			}
			if (Player->bGunAllowed && Player->GetTool() != EACTool::Sword)
			{
				// Rounds, bottom right: one short upright mark each; they come back one by one as he reloads.
				const int32 Full = Player->GetMaxRounds();
				const float Back = Player->GetReload01();
				const int32 Shown = Back > 0.0f ? FMath::FloorToInt(Back * Full) : Player->GetRounds();
				for (int32 Index = 0; Index < Full; ++Index)
				{
					const bool bThere = Index < Shown;
					DrawRect(bThere ? FLinearColor(0.92f, 0.9f, 0.85f, Back > 0.0f ? 0.5f : 0.95f) : FLinearColor(0.2f, 0.2f, 0.2f, 0.6f),
						W - 60.0f * S - (Full - Index) * 14.0f * S, Bottom - 8.0f * S, 8.0f * S, Mark * 0.42f + 8.0f * S);
				}
			}
			if (Player->IsAiming() || (Player->bGunAllowed && Player->GetTool() != EACTool::Sword))
			{
				// Where a shot will go: bright with the pistol raised, faint when it would be fired from the hip.
				const float Dot = 5.0f * S;
				DrawRect(FLinearColor(1, 1, 1, Player->IsAiming() ? 0.9f : 0.4f), W * 0.5f - Dot * 0.5f, H * 0.5f - Dot * 0.5f, Dot, Dot);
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
			Type(Readout, W * 0.5f, H * 0.80f, 21.0f, Color, TEXT("TypedBold"), 80);
		}

		if (Player->bLastParryGood && Player->bLastParryPerfect && SinceParry < 0.7f)
		{
			Type(TEXT("EXACT"), W * 0.5f, H * 0.752f, 30.0f, FLinearColor(1.0f, 0.82f, 0.42f, 1.0f - SinceParry / 0.7f), TEXT("CarvedBold"), 420);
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
				if (Nearest->bSpentBreaks)
				{
					// Her strength, under her guard: it only goes one way.
					const float Left01 = FMath::Clamp(Nearest->GetHealth01(), 0.0f, 1.0f);
					DrawRect(FLinearColor(0.08f, 0.08f, 0.08f, 0.6f), W * 0.5f - BarWidth * 0.5f, Top + 10.0f * S, BarWidth, 4.0f * S);
					DrawRect(FLinearColor(0.85f, 0.2f, 0.16f, 0.95f), W * 0.5f - BarWidth * 0.5f, Top + 10.0f * S, BarWidth * Left01, 4.0f * S);
				}
			}
			if (RealNow - Nearest->GetLineStamp() < 3.4 && !Nearest->GetCurrentLine().IsEmpty())
			{
				// What she says stands clear of the tip line when one is up (they shared a line on Nov 12).
				const bool bTipUp = Director && !Director->Tip.IsEmpty() && bHints;
				Type(Nearest->GetCurrentLine(), W * 0.5f, H * (bInCut ? 0.895f : (bTipUp ? 0.812f : 0.852f)), 44.0f * Sub, Paper, TEXT("Italic"));
			}
		}
	}

	// The menu on the bench. Paper and ink: each sheet's words are typed onto it when the menu appears, key by key;
	// the chosen sheet is dark and ruled in red, the others fade; a choice taken is stamped before it is acted on.
	if (Director && Director->bMenuScene && Director->bMenu && !FACMenu::Get().IsOpen())
	{
		const float Age = Director->MenuAge;
		const float TitleIn = FMath::Clamp(Age / 0.6f, 0.0f, 1.0f);
		Type(TEXT("AS CHARGED"), W * 0.5f, H * (0.075f - 0.012f * (1.0f - TitleIn)), 58.0f, Faded(Paper, TitleIn), TEXT("Carved"), 300);
		Rule(W * 0.5f, H * 0.158f, 64.0f * S * TitleIn, Red);
		static const TCHAR* Words[] = { TEXT("BEGIN"), TEXT("SETTINGS"), TEXT("ADJOURN") };
		static const TCHAR* Heads[] = { TEXT("indictment"), TEXT("order of the court"), TEXT("motion") };
		static const TCHAR* Feet[] = { TEXT("the state v. clyde"), TEXT("picture, sound, controls"), TEXT("the court will rise") };
		int32 Typed = 0;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FVector At = Canvas->Project(Director->MenuPaper[Index]);
			if (At.Z <= 0.0f)
			{
				continue;
			}
			// Sized by the paper as the camera sees it: pixels to a centimetre across the sheet.
			const FVector Beside = Canvas->Project(Director->MenuPaper[Index] + FVector(0, 10, 0));
			const float Cm = FMath::Abs(Beside.X - At.X) / 10.0f;
			const float Px = Cm / S;   // Type takes sizes for a 1080-line picture
			PaperAt[Index] = FVector2D(At.X, At.Y);
			PaperHalf[Index] = FVector2D(13.0f * Cm, 15.0f * Cm);
			bPapersDrawn = true;
			Director->MenuChosen = MenuChoice;
			const float Chosen01 = Director->MenuLift[Index];
			const FLinearColor Ink(0.05f, 0.04f, 0.04f, FMath::Lerp(0.42f, 1.0f, Chosen01));

			// What the typewriter has reached: the head, then the word, then the foot, one sheet after another.
			const FString Whole = FString(Heads[Index]) + Words[Index] + Feet[Index];
			const int32 Reached = FMath::Clamp(FMath::FloorToInt((Age - 0.35f - 0.22f * Index) * 46.0f), 0, Whole.Len());
			Typed += Reached;
			const int32 HeadLen = FCString::Strlen(Heads[Index]);
			const int32 WordLen = FCString::Strlen(Words[Index]);
			const FString Head = FString(Heads[Index]).Left(Reached);
			const FString Word = FString(Words[Index]).Left(FMath::Max(0, Reached - HeadLen));
			const FString Foot = FString(Feet[Index]).Left(FMath::Max(0, Reached - HeadLen - WordLen));

			// The printed part of the form: a double rule at the head, a line to sign on at the foot.
			const float Thin = FMath::Max(1.0f, 0.06f * Cm);
			DrawRect(FLinearColor(Ink.R, Ink.G, Ink.B, 0.45f * Ink.A), At.X - 10.5f * Cm, At.Y - 11.6f * Cm, 21.0f * Cm, Thin * 2.0f);
			DrawRect(FLinearColor(Ink.R, Ink.G, Ink.B, 0.45f * Ink.A), At.X - 10.5f * Cm, At.Y - 11.2f * Cm, 21.0f * Cm, Thin);
			DrawRect(FLinearColor(Ink.R, Ink.G, Ink.B, 0.35f * Ink.A), At.X - 2.0f * Cm, At.Y + 9.2f * Cm, 11.5f * Cm, Thin);
			Type(Head, At.X, At.Y - 9.5f * Cm, 1.45f * Px, FLinearColor(Ink.R, Ink.G, Ink.B, 0.75f * Ink.A), TEXT("TypedItalic"));
			Type(Word, At.X, At.Y - 6.5f * Cm, 3.3f * Px, Ink, TEXT("TypedBold"), 140);
			Type(Foot, At.X, At.Y + 0.4f * Cm, 1.25f * Px, FLinearColor(Ink.R, Ink.G, Ink.B, 0.7f * Ink.A), TEXT("Typed"));
			// The chosen sheet is ruled in red, and the rule draws itself across.
			DrawRect(FLinearColor(0.72f, 0.12f, 0.1f, 1.0f), At.X - 9.0f * Cm, At.Y - 1.75f * Cm, 18.0f * Cm * Chosen01, FMath::Max(2.0f, 0.3f * Cm));

			// The stamp: it comes down large and fast, lands, and holds.
			if (PendingAct == Index)
			{
				if (!Stamps[Index])
				{
					static const TCHAR* Paths[] = { TEXT("/Game/Look/UI/T_Stamp_Proceed.T_Stamp_Proceed"), TEXT("/Game/Look/UI/T_Stamp_Ordered.T_Stamp_Ordered"), TEXT("/Game/Look/UI/T_Stamp_Adjourned.T_Stamp_Adjourned") };
					Stamps[Index] = LoadObject<UTexture2D>(nullptr, Paths[Index], nullptr, LOAD_NoWarn);
				}
				const float Since = static_cast<float>(RealNow - PendingStamp);
				const float Down = FMath::Clamp(Since / 0.11f, 0.0f, 1.0f);
				const float Size = FMath::Lerp(2.6f, 1.0f, Down * Down);
				if (Stamps[Index])
				{
					const FVector2D Extent(19.0f * Cm * Size, 19.0f * Cm * Size * 384.0f / 1024.0f);
					FCanvasTileItem Tile(FVector2D(At.X - Extent.X * 0.5f, At.Y + 3.8f * Cm - Extent.Y * 0.5f), Stamps[Index]->GetResource(), Extent, FLinearColor(0.70f, 0.08f, 0.07f, 0.92f * Down));
					Tile.BlendMode = SE_BLEND_Translucent;
					Tile.Rotation = FRotator(0.0f, -9.0f + 5.0f * Index, 0.0f);
					Tile.PivotPoint = FVector2D(0.5f, 0.5f);
					Canvas->DrawItem(Tile);
				}
				if (Down >= 1.0f && !bStampHeard)
				{
					bStampHeard = true;
					UACSoundBank::Play(this, TEXT("ui_stamp"), 1.0f);
					Director->MenuKick = 1.0f;   // the desk takes the blow
				}
			}
		}
		// One key's click for each letter as it lands.
		if (Typed > KeysTyped)
		{
			UACSoundBank::Play(this, TEXT("ui_key"), 0.5f, 1.0f, 0.12f);
		}
		KeysTyped = Typed;
	}
	else if (!Director || !Director->bMenu)
	{
		KeysTyped = 0;
	}

	if (Director && !(Director->bMenuScene && Director->bMenu))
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
				if (bName && Director->GetBeat() == EACBeat::Title)
				{
					// The second half of the launch's rule: this map preparing itself. Then the rule draws in.
					DrawTitle(W, H, S, 1.0f, Director->Warm01 < 0.0f ? -1.0f : 0.5f + 0.5f * Director->Warm01, Director->bWarmSlow, Director->TitleRule01);
					if (Director->bMenu && !FACMenu::Get().IsOpen())
					{
						const float Column = W * 0.5f - 96.0f * S;
						Keycap(TEXT("SPACE"), TEXT("begin"), W * 0.5f, H * 0.645f, 1.0f, Column);
						Keycap(TEXT("S"), TEXT("settings"), W * 0.5f, H * 0.700f, 1.0f, Column);
						Keycap(TEXT("Q"), TEXT("leave"), W * 0.5f, H * 0.755f, 1.0f, Column);
					}
				}
				else if (bName)
				{
					Type(Director->CardLarge, W * 0.5f, H * 0.415f, 100.0f, Paper, TEXT("Carved"), 300);
					Rule(W * 0.5f, H * 0.555f, 64.0f * S, Red);
				}
				else
				{
					Type(Director->CardSmall, W * 0.5f, H * 0.465f, 38.0f, Paper, TEXT("TypedItalic"));
				}
			}
			else
			{
				Type(Director->CardSmall, W * 0.5f, H * 0.380f, 32.0f, Faded(Paper, 0.85f), TEXT("TypedItalic"));
				Rule(W * 0.5f, H * 0.447f, 64.0f * S, Red);
				Type(Director->CardLarge, W * 0.5f, H * 0.475f, 72.0f, Paper, TEXT("Carved"), 260);
			}
		}
		else
		{
			// Over a picture: a lower third. The label in red capitals, the words under it.
			Type(Director->CardSmall, W * 0.5f, H * 0.736f, 22.0f, Label, TEXT("CarvedBold"), 420);
			Type(Director->CardLarge, W * 0.5f, H * 0.774f, 44.0f * FMath::Min(Sub, 1.2f), Paper, TEXT("Typed"));
		}
		if (!Director->Line.IsEmpty())
		{
			Type(Director->Speaker.ToUpper(), W * 0.5f, H * 0.766f, 20.0f, Label, TEXT("CarvedBold"), 380);
			Type(Director->Line, W * 0.5f, H * 0.803f, 46.0f * Sub, Paper, TEXT("Italic"));
		}
		if (!Director->Prompt.IsEmpty())
		{
			const float Pulse = 0.55f + 0.45f * FMath::Abs(FMath::Sin(static_cast<float>(RealNow) * 3.0f));
			// The first word is the key; anything after it says what the key does here.
			FString Key, Verb;
			if (!Director->Prompt.Split(TEXT(" "), &Key, &Verb))
			{
				Key = Director->Prompt;
			}
			Keycap(Key.ToUpper(), Verb.TrimStartAndEnd(), W * 0.5f, H * 0.912f, Pulse);
		}
		if (!Director->Credit.IsEmpty())
		{
			Type(Director->Credit, W * 0.5f, H * 0.60f, 22.0f, Faded(Paper, 0.8f), TEXT("Typed"), 0);
		}
		if (!Director->Hint.IsEmpty() && bHints)
		{
			Keys(Director->Hint, W * 0.5f, H * 0.945f, 21.0f, Faded(Paper, 0.95f));
		}
		if (!Director->Tip.IsEmpty() && bHints)
		{
			Type(Director->Tip, W * 0.5f, H * 0.902f, 24.0f, Faded(Paper, 0.92f), TEXT("TypedItalic"));
		}
		if (Director->CountShown >= 0)
		{
			// The fourth count, counted. Top right, large, where a film's timecode would sit.
			const FString Count = FString::Printf(TEXT("%03d / 114"), Director->CountShown);
			Type(TEXT("COUNT FOUR"), W * 0.86f, H * 0.132f, 20.0f, Label, TEXT("CarvedBold"), 380);
			Type(Count, W * 0.86f, H * 0.165f, 54.0f, Paper, TEXT("Typed"), 0);
		}
		// The gavel: one white frame that dies fast.
		const float SinceFlash = static_cast<float>(RealNow - Director->FlashStamp);
		if (SinceFlash < 0.12f)
		{
			DrawRect(FLinearColor(1, 1, 1, (1.0f - SinceFlash / 0.12f) * Flash), 0, 0, W, H);
		}
	}

	if (const APlayerController* PC = GetOwningPlayerController())
	{
		if (PC->IsPaused())
		{
			DrawRect(FLinearColor(0, 0, 0, 0.72f), 0, 0, W, H);
			Type(TEXT("HELD"), W * 0.5f, H * 0.345f, 100.0f, Paper, TEXT("Carved"), 340);
			Rule(W * 0.5f, H * 0.485f, 64.0f * S, Red);
			// three lines, like the lines of a slate
			const float Column = W * 0.5f - 96.0f * S;
			static const TCHAR* HeldWords[] = { TEXT("go on"), TEXT("settings"), TEXT("leave") };
			for (int32 Index = 0; Index < 3; ++Index)
			{
				TypeAt(HeldWords[Index], Column, H * (0.525f + 0.055f * Index), 30.0f, Index == MenuChoice ? Paper : Faded(Paper, 0.55f), TEXT("Typed"), 0, -1);
			}
		}
	}

	if (Chosen.Choice(TEXT("showfps")) > 0)
	{
		FACMenu::Get().Frame(FApp::GetDeltaTime());
		const float Ms = FACMenu::Get().FrameMs;
		TypeAt(FString::Printf(TEXT("%d"), Ms > 0.0f ? FMath::RoundToInt(1000.0f / Ms) : 0), W - 40.0f * S, 26.0f * S, 22.0f, FLinearColor(Paper.R, Paper.G, Paper.B, 0.7f), TEXT("Bold"), 120, 1);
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
				Type(TEXT("CUT"), W * 0.5f, H * 0.40f, 150.0f, Paper, TEXT("CarvedBold"), 240);
			}
		}
		else if (GameMode->TakeAge() < 1.6f && GameMode->GetTake() > 1)
		{
			Type(FString::Printf(TEXT("TAKE %d"), GameMode->GetTake()), W * 0.5f, H * 0.19f, 42.0f, Paper, TEXT("TypedBold"), 240);
			Rule(W * 0.5f, H * 0.19f + 60.0f * S, 64.0f * S, Red);
		}
	}

	// A menu owns the mouse and the keys while it is up (ACMenuSurface): the pointer chooses, a click takes, the
	// arrows and the pad steer, Enter takes, Escape goes back. No letter is bound to a choice.
	if (APlayerController* Hands = GetOwningPlayerController())
	{
		const bool bTitleMenu = Director && Director->bMenu && !Hands->IsPaused();
		const bool bHeld = Hands->IsPaused();
		const bool bWant = bHeld || FACMenu::Get().IsOpen() || bTitleMenu;
		FACMenuInput& Input = FACMenuInput::Get();
		Input.Show(GetWorld(), bWant);
		if (bWant)
		{
			FVector2D Point;
			const bool bPoint = Input.Point(Point);
			const bool bMoved = Input.TakeMoved();
			EACMenuKey Key;
			if (FACMenu::Get().IsOpen())
			{
				if (bPoint && bMoved)
				{
					FACMenu::Get().Mouse(Point, false);   // the row under the pointer is the row
				}
				while (Input.TakeClick())
				{
					if (bPoint)
					{
						FACMenu::Get().Mouse(Point, true);
					}
				}
				while (Input.TakeKey(Key))
				{
					FACMenu::Get().Key(Key);
				}
			}
			else
			{
				const float Top = bTitleMenu ? 0.645f : 0.525f;
				int32 Act = -1;
				if (bPoint && bMoved)
				{
					const int32 Over = HeldLineAt(Point, Top);
					MenuChoice = Over >= 0 ? Over : MenuChoice;
				}
				while (Input.TakeClick())
				{
					const int32 Over = bPoint ? HeldLineAt(Point, Top) : -1;
					if (Over >= 0)
					{
						MenuChoice = Over;
						Act = Over;
					}
				}
				while (Input.TakeKey(Key))
				{
					if (Key == EACMenuKey::Up || Key == EACMenuKey::Left) { MenuChoice = (MenuChoice + 2) % 3; }
					else if (Key == EACMenuKey::Down || Key == EACMenuKey::Right) { MenuChoice = (MenuChoice + 1) % 3; }
					else if (Key == EACMenuKey::Accept) { Act = MenuChoice; }
					else if (Key == EACMenuKey::Back && bHeld) { Act = 0; }   // Escape lets go of a held film
				}
				if (bHeld)
				{
					DrawRect(Red, W * 0.5f - 96.0f * S, H * (Top + 0.055f * MenuChoice) + 40.0f * S, 200.0f * S, 2.0f * S);
				}
				AACPlayerController* Mine = Cast<AACPlayerController>(Hands);
				if (PendingAct >= 0)
				{
					// A stamp is coming down on a sheet: nothing else is heard until it has landed and been seen.
					if (!bTitleMenu || RealNow - PendingStamp > (PendingAct == 0 ? 0.30 : 0.55))
					{
						const int32 Do = PendingAct;
						PendingAct = -1;
						if (Mine && bTitleMenu)
						{
							Mine->MenuAct(true, Do);
						}
					}
				}
				else if (Act >= 0 && Mine)
				{
					if (bTitleMenu && Director && Director->bMenuScene)
					{
						PendingAct = Act;
						PendingStamp = RealNow;
						bStampHeard = false;
					}
					else
					{
						UACSoundBank::Play(this, TEXT("ui_stamp"), 0.9f);
						Mine->MenuAct(bTitleMenu, Act);
						MenuChoice = 0;
					}
				}
			}
		}
	}

	// The person playing pressed M: say that the moment was kept (a second, in the corner, and gone).
	if (const AACPlayerController* Marker = Cast<AACPlayerController>(GetOwningPlayerController()))
	{
		const float Since = static_cast<float>(RealNow - Marker->MarkStamp);
		if (Since > 0.15f && Since < 1.6f)   // not in the first frames: the screenshot should not have it in
		{
			const float Hold = FMath::Clamp((1.6f - Since) / 0.5f, 0.0f, 1.0f);   // full for a second, then out
			TypeAt(FString::Printf(TEXT("MARKED %d"), Marker->MarkCount), W - 48.0f * S, 44.0f * S, 32.0f, Faded(Paper, Hold), TEXT("TypedBold"), 160, 1);
		}
	}
}

void AACHUD::DrawSettings(float W, float H, float S)
{
	FACMenu& Menu = FACMenu::Get();
	FACSettings& Settings = FACSettings::Get();
	Menu.Frame(FApp::GetDeltaTime());
	Menu.Hits.Reset();
	const FLinearColor Paper(0.93f, 0.91f, 0.86f, 1.0f);
	const FLinearColor Red(0.85f, 0.2f, 0.16f, 1.0f);
	const FLinearColor Label(0.96f, 0.33f, 0.27f, 1.0f);
	auto Faded = [](const FLinearColor& Color, float Alpha) { return FLinearColor(Color.R, Color.G, Color.B, Color.A * Alpha); };
	auto Hit = [&Menu](float X0, float Y0, float X1, float Y1, int32 Kind, int32 Index)
	{
		FACMenu::FHit Entry;
		Entry.Box = FBox2D(FVector2D(X0, Y0), FVector2D(X1, Y1));
		Entry.Kind = Kind;
		Entry.Index = Index;
		Menu.Hits.Add(Entry);
	};

	// The left two fifths are the list, on true black; the rest of the frame is the film itself, live,
	// so every change is seen as it is made.
	const float Panel = W * 0.40f;
	DrawRect(FLinearColor(0, 0, 0, 0.93f), 0, 0, Panel, H);
	for (int32 Step = 0; Step < 10; ++Step)
	{
		DrawRect(FLinearColor(0, 0, 0, 0.93f * (1.0f - (Step + 1) / 11.0f)), Panel + Step * 7.0f * S, 0, 7.0f * S, H);
	}
	const float Left = 84.0f * S;
	const float Right = Panel - 36.0f * S;

	TypeAt(TEXT("SETTINGS"), Left, 58.0f * S, 48.0f, Paper, TEXT("Carved"), 320, -1);
	DrawRect(Red, Left, 132.0f * S, 64.0f * S, FMath::Max(1.0f, 2.0f * S));
	const FString ModeText = Settings.bSimple ? TEXT("THE SHORT LIST") : TEXT("EVERY SETTING");
	const float ModeWidth = TypeAt(ModeText, Right, 84.0f * S, 14.0f, Label, TEXT("CarvedBold"), 320, 1);
	TypeAt(TEXT("F  to change"), Right, 106.0f * S, 14.0f, Faded(Paper, 0.5f), TEXT("Regular"), 60, 1);
	Hit(Right - ModeWidth, 78.0f * S, Right, 126.0f * S, 5, 0);

	// pages
	float X = Left;
	for (int32 Index = 0; Index < Settings.Pages().Num(); ++Index)
	{
		const bool bHere = Index == Menu.Page;
		const float Width = TypeAt(Settings.Pages()[Index], X, 166.0f * S, 14.5f, bHere ? Paper : Faded(Paper, 0.42f), TEXT("CarvedBold"), 260, -1);
		if (bHere)
		{
			DrawRect(Red, X, 190.0f * S, Width - 4.0f * S, FMath::Max(1.0f, 2.0f * S));
		}
		Hit(X, 158.0f * S, X + Width, 194.0f * S, 1, Index);
		X += Width + 20.0f * S;
	}

	// rows
	const TArray<FACSetting*> Rows = Menu.Rows();
	Menu.Row = FMath::Clamp(Menu.Row, 0, FMath::Max(Rows.Num() - 1, 0));
	const float Top = 226.0f * S;
	const float RowHeight = 43.0f * S;
	const int32 Fit = FMath::Max(1, FMath::FloorToInt((H * 0.70f - Top) / RowHeight));
	const int32 First = FMath::Clamp(Menu.Row - Fit + 2, 0, FMath::Max(Rows.Num() - Fit, 0));
	for (int32 Index = First; Index < Rows.Num() && Index < First + Fit; ++Index)
	{
		const FACSetting& Setting = *Rows[Index];
		const float Y = Top + (Index - First) * RowHeight;
		const bool bHere = Index == Menu.Row;
		const FString Reason = Setting.Blocked ? Setting.Blocked() : FString();
		const bool bOff = !Reason.IsEmpty();
		const FLinearColor Ink = bOff ? Faded(Paper, 0.32f) : (bHere ? Paper : Faded(Paper, 0.66f));
		if (bHere)
		{
			DrawRect(Red, Left - 22.0f * S, Y + 6.0f * S, 4.0f * S, 24.0f * S);
		}
		TypeAt(Setting.Label, Left, Y, 24.0f, Ink, bHere ? TEXT("Bold") : TEXT("Regular"), 0, -1);
		Hit(0, Y, Panel, Y + RowHeight, 0, Index);
		if (bOff)
		{
			TypeAt(Reason, Right, Y + 3.0f * S, 18.0f, Faded(Paper, 0.45f), TEXT("Italic"), 0, 1);
			continue;
		}
		switch (Setting.Kind)
		{
		case EACSettingKind::Info:
			TypeAt(Setting.Choices.Num() > 0 ? Setting.Choices[0] : FString(), Right, Y + 4.0f * S, 16.0f, Faded(Paper, 0.6f), TEXT("Regular"), 60, 1);
			break;
		case EACSettingKind::Action:
			TypeAt(TEXT("ENTER"), Right, Y + 5.0f * S, 14.0f, bHere ? Label : Faded(Paper, 0.45f), TEXT("Bold"), 340, 1);
			Hit(Right - 120.0f * S, Y, Right, Y + RowHeight, 3, Index);
			break;
		case EACSettingKind::Slider:
		{
			const float NumberWidth = 92.0f * S;
			TypeAt(Setting.Shown(), Right, Y, 24.0f, Ink, TEXT("Regular"), 0, 1);
			const float BarRight = Right - NumberWidth;
			const float BarWidth = 150.0f * S;
			const float At = (Setting.Value - Setting.Min) / FMath::Max(Setting.Max - Setting.Min, 0.001f);
			DrawRect(Faded(Paper, 0.22f), BarRight - BarWidth, Y + 17.0f * S, BarWidth, FMath::Max(1.0f, 2.0f * S));
			DrawRect(bHere ? Paper : Faded(Paper, 0.6f), BarRight - BarWidth, Y + 17.0f * S, BarWidth * At, FMath::Max(1.0f, 2.0f * S));
			DrawRect(bHere ? Red : Faded(Paper, 0.7f), BarRight - BarWidth + BarWidth * At - 2.0f * S, Y + 9.0f * S, 4.0f * S, 18.0f * S);
			Hit(BarRight - BarWidth - 30.0f * S, Y, BarRight - BarWidth * 0.5f, Y + RowHeight, 2, Index);
			Hit(BarRight - BarWidth * 0.5f, Y, Right, Y + RowHeight, 3, Index);
			break;
		}
		default:
		{
			const float Width = TypeAt(Setting.Shown(), Right - (bHere ? 26.0f * S : 0.0f), Y, 24.0f, Ink, TEXT("Regular"), 0, 1);
			if (bHere)
			{
				TypeAt(TEXT(">"), Right, Y, 24.0f, Label, TEXT("Bold"), 0, 1);
				TypeAt(TEXT("<"), Right - 26.0f * S - Width - 14.0f * S, Y, 24.0f, Label, TEXT("Bold"), 0, 1);
			}
			Hit(Right - Width - 90.0f * S, Y, Right - Width * 0.5f - 13.0f * S, Y + RowHeight, 2, Index);
			Hit(Right - Width * 0.5f - 13.0f * S, Y, Right + 20.0f * S, Y + RowHeight, 3, Index);
			break;
		}
		}
	}
	if (Rows.Num() > Fit)
	{
		TypeAt(FString::Printf(TEXT("%d of %d"), Menu.Row + 1, Rows.Num()), Right, Top + Fit * RowHeight + 2.0f * S, 14.0f, Faded(Paper, 0.45f), TEXT("Regular"), 80, 1);
	}

	// what the chosen line does, in a sentence or two
	if (Rows.IsValidIndex(Menu.Row))
	{
		DrawRect(Faded(Paper, 0.16f), Left, H * 0.738f, Right - Left, FMath::Max(1.0f, 1.0f * S));
		Paragraph(Rows[Menu.Row]->Help, Left, H * 0.752f, Right - Left, 20.0f, 27.0f * S, Faded(Paper, 0.84f), TEXT("Italic"), 6);
	}
	TypeAt(TEXT("W S  choose      A D  change      Q E  page      ENTER  do"), Left, H - 76.0f * S, 14.5f, Faded(Paper, 0.6f), TEXT("Regular"), 60, -1);
	TypeAt(TEXT("TAB  picture      C  hold: before      R  reset page      ESC  back"), Left, H - 50.0f * S, 14.5f, Faded(Paper, 0.6f), TEXT("Regular"), 60, -1);

	// the film side: which picture, and what it costs
	const float Edge = W - 56.0f * S;
	TypeAt(TEXT("PICTURE"), Edge, 52.0f * S, 14.0f, Label, TEXT("CarvedBold"), 360, 1);
	const float SceneWidth = TypeAt(Menu.SceneName(), Edge, 74.0f * S, 30.0f, Paper, TEXT("Carved"), 200, 1);
	TypeAt(TEXT("TAB  next"), Edge, 114.0f * S, 14.0f, Faded(Paper, 0.55f), TEXT("Regular"), 60, 1);
	Hit(Edge - FMath::Max(SceneWidth, 200.0f * S), 46.0f * S, Edge, 134.0f * S, 4, 0);
	if (Menu.bComparing)
	{
		TypeAt(TEXT("BEFORE"), (Panel + W) * 0.5f, H * 0.12f, 44.0f, Paper, TEXT("Carved"), 420, 0);
	}
	const float Ms = Menu.FrameMs;
	if (Ms > 0.0f)
	{
		TypeAt(FString::Printf(TEXT("%d"), FMath::RoundToInt(1000.0f / Ms)), Edge, H - 186.0f * S, 84.0f, Paper, TEXT("Typed"), 0, 1);
		TypeAt(TEXT("FRAMES A SECOND, MEASURED NOW"), Edge, H - 84.0f * S, 13.5f, Label, TEXT("CarvedBold"), 300, 1);
		FString Detail = FString::Printf(TEXT("%.1f ms a frame"), Ms);
		if (Menu.FrameMsBefore > 0.0f && FPlatformTime::Seconds() - Menu.ChangedAt > 1.2)
		{
			Detail += FString::Printf(TEXT("      before the last change: %d"), FMath::RoundToInt(1000.0f / Menu.FrameMsBefore));
		}
		TypeAt(Detail, Edge, H - 60.0f * S, 16.0f, Faded(Paper, 0.7f), TEXT("Regular"), 40, 1);
	}
	if (Settings.bCalibrationCard)
	{
		DrawCalibrationCard(Panel, W, H, S);
	}

	// the pointer chooses too
	if (const APlayerController* PC = GetOwningPlayerController())
	{
		float MouseX = 0.0f, MouseY = 0.0f;
		static FVector2D LastMouse(-1, -1);
		if (PC->GetMousePosition(MouseX, MouseY) && !FVector2D(MouseX, MouseY).Equals(LastMouse, 0.5f))
		{
			LastMouse = FVector2D(MouseX, MouseY);
			Menu.Mouse(LastMouse, false);
		}
	}
}

void AACHUD::DrawCalibrationCard(float Left, float W, float H, float S)
{
	// Values here are what the display should show (0 to 255); the canvas wants them linear.
	auto Tone = [](float Code) { const float V = FMath::Pow(Code / 255.0f, 2.2f); return FLinearColor(V, V, V, 1.0f); };
	const FLinearColor Paper(0.93f, 0.91f, 0.86f, 1.0f);
	const float CardW = 760.0f * S;
	const float CardH = 430.0f * S;
	const float X0 = (Left + W) * 0.5f - CardW * 0.5f + 30.0f * S;
	const float Y0 = H * 0.5f - CardH * 0.5f;
	DrawRect(FLinearColor::Black, X0, Y0, CardW, CardH);
	TypeAt(TEXT("CALIBRATION"), X0 + 40.0f * S, Y0 + 26.0f * S, 14.0f, FLinearColor(0.96f, 0.33f, 0.27f, 1.0f), TEXT("CarvedBold"), 360, -1);

	// near black: the first square is black and must stay invisible; the second should be just visible
	const float Codes[] = { 0.0f, 5.0f, 9.0f, 14.0f, 22.0f, 34.0f };
	const float Square = 86.0f * S;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Codes); ++Index)
	{
		DrawRect(Tone(Codes[Index]), X0 + 40.0f * S + Index * (Square + 28.0f * S), Y0 + 70.0f * S, Square, Square);
	}
	TypeAt(TEXT("Raise Brightness until the second square is just visible. The first must stay black."), X0 + 40.0f * S, Y0 + 168.0f * S, 16.0f, FLinearColor(Paper.R, Paper.G, Paper.B, 0.75f), TEXT("Italic"), 0, -1);

	// near white: every step should still be told from its neighbour
	DrawRect(Tone(255.0f), X0 + 40.0f * S, Y0 + 214.0f * S, CardW - 80.0f * S, 70.0f * S);
	const float Whites[] = { 250.0f, 245.0f, 238.0f, 228.0f, 214.0f };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Whites); ++Index)
	{
		DrawRect(Tone(Whites[Index]), X0 + 70.0f * S + Index * 130.0f * S, Y0 + 230.0f * S, 90.0f * S, 38.0f * S);
	}
	TypeAt(TEXT("In the white bar, each step should still be told from the next."), X0 + 40.0f * S, Y0 + 294.0f * S, 16.0f, FLinearColor(Paper.R, Paper.G, Paper.B, 0.75f), TEXT("Italic"), 0, -1);

	// the film's own few colours
	const FLinearColor Chips[] = { Paper, FLinearColor(0.85f, 0.2f, 0.16f, 1.0f), FLinearColor(0.86f, 0.60f, 0.26f, 1.0f), FLinearColor(0.50f, 0.66f, 1.0f, 1.0f), FLinearColor(1.0f, 0.72f, 0.40f, 1.0f) };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Chips); ++Index)
	{
		DrawRect(Chips[Index], X0 + 40.0f * S + Index * 140.0f * S, Y0 + 344.0f * S, 112.0f * S, 44.0f * S);
	}
}
