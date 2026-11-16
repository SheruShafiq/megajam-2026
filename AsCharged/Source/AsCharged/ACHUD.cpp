#include "ACHUD.h"
#include "ACCharge.h"
#include "TimerManager.h"

#include "ACLaunch.h"
#include "ACMenuSurface.h"
#include "ACSoundBank.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "Engine/Texture2D.h"
#include "ACUpscale.h"

#include "ACCombatSubsystem.h"
#include "ACDirector.h"
#include "HAL/IConsoleManager.h"
#include "ACEnemy.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "ACGameMode.h"
#include "ACPlayer.h"
#include "ACPlayerController.h"
#include "Misc/ScopeExit.h"
#include "ACSettings.h"
#include "Misc/App.h"
#include "ACTuning.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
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

float AACHUD::Chip(const FString& Key, const FString& Verb, float X, float Y, bool bDown, float Ready, float Shake, bool bFromRight)
{
	const float S = Canvas->ClipY / 1080.0f;
	const float KeyW = TypeAt(Key, 0, 0, 22.0f, FLinearColor::White, TEXT("TypedBold"), 60, -1, false);
	const float VerbW = Verb.IsEmpty() ? 0.0f : TypeAt(Verb, 0, 0, 20.0f, FLinearColor::White, TEXT("TypedBold"), 20, -1, false);
	const float Pad = 11.0f * S;
	const float Gap = Verb.IsEmpty() ? 0.0f : 9.0f * S;
	const float BoxH = 38.0f * S;
	const float BoxW = KeyW + 2.0f * Pad;
	const float Whole = BoxW + Gap + VerbW;
	float L = bFromRight ? X - Whole : X;
	L += Shake * 7.0f * S * FMath::Sin(static_cast<float>(FPlatformTime::Seconds()) * 80.0f);
	const bool bReady = Ready >= 1.0f;
	const FLinearColor Lit(0.95f, 0.2f, 0.12f, 0.95f);
	const FLinearColor Ink = bReady ? FLinearColor(0.97f, 0.95f, 0.9f, 0.95f) : FLinearColor(0.97f, 0.95f, 0.9f, 0.38f);
	const float Top = Y - BoxH * 0.5f;
	DrawRect(bDown ? Lit : (Shake > 0.0f ? FLinearColor(0.5f, 0.05f, 0.03f, 0.75f) : FLinearColor(0.0f, 0.0f, 0.0f, 0.6f)), L, Top, BoxW, BoxH);
	const float T = FMath::Max(1.0f, 1.5f * S);
	DrawRect(Ink, L, Top, BoxW, T);
	DrawRect(Ink, L, Top + BoxH - T, BoxW, T);
	DrawRect(Ink, L, Top, T, BoxH);
	DrawRect(Ink, L + BoxW - T, Top, T, BoxH);
	if (!bReady)
	{
		DrawRect(FLinearColor(0.95f, 0.2f, 0.12f, 0.85f), L, Top + BoxH - 4.0f * S, BoxW * FMath::Clamp(Ready, 0.0f, 1.0f), 4.0f * S);
	}
	TypeAt(Key, L + Pad, Y - 13.0f * S, 22.0f, bDown ? FLinearColor::White : Ink, TEXT("TypedBold"), 60, -1);
	if (!Verb.IsEmpty())
	{
		TypeAt(Verb, L + BoxW + Gap + 1.5f * S, Y - 10.5f * S, 20.0f, FLinearColor(0.0f, 0.0f, 0.0f, 0.8f), TEXT("TypedBold"), 20, -1);
		TypeAt(Verb, L + BoxW + Gap, Y - 12.0f * S, 20.0f, bDown ? Lit : Ink, TEXT("TypedBold"), 20, -1);
	}
	return Whole;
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
	static TSharedPtr<const FCompositeFont> Carved, Typed, Broadcast, Hand;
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
		// the subtitles' face (his note 1, Nov 14: a broadcast look): Lato, SIL Open Font License (DEVLOG, sourced assets)
		Broadcast = Family({ MakeTuple(TEXT("Regular"), TEXT("Lato-Regular.ttf")), MakeTuple(TEXT("Bold"), TEXT("Lato-Bold.ttf")) });
		// the director's grease pencil (the Workprint, his yes Nov 14 21:10): Permanent Marker, Apache 2.0 (DEVLOG, sourced assets)
		Hand = Family({ MakeTuple(TEXT("Regular"), TEXT("PermanentMarker-Regular.ttf")) });
		Typed = Family({ MakeTuple(TEXT("Regular"), TEXT("CourierPrime-Regular.ttf")), MakeTuple(TEXT("Bold"), TEXT("CourierPrime-Bold.ttf")),
			MakeTuple(TEXT("Italic"), TEXT("CourierPrime-Italic.ttf")) });
	}
	const FString Cut(Face);
	const float Points = FMath::Max(6.0f, Px * Scale * 0.75f);
	FSlateFontInfo Info(Font, Points, FName(Face));
	if (Cut == TEXT("Sub")) { Info = Broadcast ? FSlateFontInfo(Broadcast, Points, FName(TEXT("Bold"))) : FSlateFontInfo(Font, Points, FName(TEXT("Regular"))); }
	else if (Cut == TEXT("SubName")) { Info = Broadcast ? FSlateFontInfo(Broadcast, Points, FName(TEXT("Regular"))) : FSlateFontInfo(Font, Points, FName(TEXT("Bold"))); }
	if (Cut == TEXT("Hand"))
	{
		Info = Hand ? FSlateFontInfo(Hand, Points, FName(TEXT("Regular"))) : FSlateFontInfo(Font, Points, FName(TEXT("Bold")));
	}
	else if (Cut.StartsWith(TEXT("Carved")))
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
	const float Width = static_cast<float>(Shaped->GetMeasuredWidth()) * TypeZoom;
	if (!bDraw || Color.A <= 0.0f)
	{
		return Width;
	}
	const float Left = Align < 0 ? X : (Align > 0 ? X - Width : X - Width * 0.5f);
	if (!FMath::IsNearlyEqual(TypeZoom, 1.0f))
	{
		// one size of type, drawn larger each frame: no re-setting, no whole-pixel steps
		FCanvasShapedTextItem Zoomed(FVector2D(Left, Y), Shaped, Color);
		Zoomed.Scale = FVector2D(TypeZoom, TypeZoom);
		Canvas->DrawItem(Zoomed);
		return Width;
	}
	// Whole pixels: type set between two pixels is soft. And dark ink has no shadow: a black shadow under black
	// letters on paper is a smear (the human, of the bench's papers: "text on the options is a bit blurry").
	if (Cut.StartsWith(TEXT("Sub")))
	{
		// The subtitle's soft shadow: a faint dark ring, then a dark copy dropped a little, under the white.
		const float R = 1.6f * FMath::Max(Scale, 0.5f);   // a broadcast caption: a thin dark edge all round, then a soft drop
		for (int32 Around = 0; Around < 8; ++Around)
		{
			const float A = Around * PI / 4.0f;
			FCanvasShapedTextItem Halo(FVector2D(FMath::RoundToFloat(Left + R * FMath::Cos(A)), FMath::RoundToFloat(Y + R * FMath::Sin(A))), Shaped, FLinearColor(0, 0, 0, 0.55f * Color.A));
			Canvas->DrawItem(Halo);
		}
		FCanvasShapedTextItem Drop(FVector2D(FMath::RoundToFloat(Left), FMath::RoundToFloat(Y + 2.0f * R)), Shaped, FLinearColor(0, 0, 0, 0.45f * Color.A));
		Canvas->DrawItem(Drop);
		FCanvasShapedTextItem Face(FVector2D(FMath::RoundToFloat(Left), FMath::RoundToFloat(Y)), Shaped, Color);
		Canvas->DrawItem(Face);
		return Width;
	}
	FCanvasShapedTextItem Item(FVector2D(FMath::RoundToFloat(Left), FMath::RoundToFloat(Y)), Shaped, Color);
	if (Color.R + Color.G + Color.B > 0.9f)
	{
		Item.EnableShadow(FLinearColor(0, 0, 0, Color.A * 0.85f), FVector2D(2.0f, 2.0f) * FMath::Max(Scale, 0.5f));
	}
	Canvas->DrawItem(Item);
	return Width;
}

void AACHUD::Quad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color)
{
	FCanvasTriangleItem One(A, B, C, GWhiteTexture);
	One.SetColor(Color);
	One.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(One);
	FCanvasTriangleItem Two(A, C, D, GWhiteTexture);
	Two.SetColor(Color);
	Two.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Two);
}

void AACHUD::DrawSlate(float W, float H, float S, float Age, const AACDirector* Director)
{
	if (!Director || !Canvas)
	{
		return;
	}
	const float Clap = AACDirector::SlateClap;
	// up from below fast, a beat, the clap (the board takes it: a small jolt), a beat, then down and away
	const float In = FMath::Clamp(Age / 0.4f, 0.0f, 1.0f);   // (his second play: "a little goofy" for the tone: slower, no jolt, no red)
	const float Out = FMath::Clamp((Age - 1.05f) / 0.4f, 0.0f, 1.0f);
	const float Rise = 1.0f - FMath::Pow(1.0f - In, 3.0f);
	const float Drop = Out * Out * Out;
	const float Jolt = 0.0f;
	const float BoardW = 560.0f * S;
	const float BoardH = 290.0f * S;
	const float StickH = 30.0f * S;
	const float Left = W * 0.5f - BoardW * 0.5f;
	const float Top = H * 0.5f - (BoardH + 2.0f * StickH) * 0.5f + (1.0f - Rise) * H * 0.8f + Drop * H * 0.9f + Jolt;
	const FLinearColor Board(0.03f, 0.03f, 0.035f, 0.97f);
	const FLinearColor Chalk(0.93f, 0.92f, 0.88f, 1.0f);
	const FLinearColor Faint(0.93f, 0.92f, 0.88f, 0.5f);
	const FLinearColor Red(0.80f, 0.13f, 0.11f, 1.0f);
	// The two sticks: black with white stripes slanted; the lower one is fixed to the board, the upper one hinged at
	// its left end, held open, and shut on the clap.
	const auto Stick = [&](const FVector2D& Hinge, float Angle, bool bUpper)
	{
		const float C = FMath::Cos(FMath::DegreesToRadians(Angle));
		const float Sn = FMath::Sin(FMath::DegreesToRadians(Angle));
		// local (u along the stick, v up from its hinge line for the upper stick, down for the lower)
		const auto At = [&](float U, float V) -> FVector2D
		{
			const float Y = bUpper ? -V : V;
			return Hinge + FVector2D(U * C - Y * Sn, U * Sn + Y * C);
		};
		Quad(At(0, 0), At(BoardW, 0), At(BoardW, StickH), At(0, StickH), Board);
		const float Stripe = 38.0f * S;
		for (float U = 10.0f * S; U + Stripe * 0.5f + StickH < BoardW; U += Stripe * 2.0f)
		{
			Quad(At(U, bUpper ? 0 : StickH), At(U + Stripe, bUpper ? 0 : StickH), At(U + Stripe + StickH, bUpper ? StickH : 0), At(U + StickH, bUpper ? StickH : 0), Chalk);
		}
	};
	const float BoardTop = Top + 2.0f * StickH;
	float Open = 0.0f;
	if (Age < Clap)
	{
		// open a little, then a little more (the hand lifting it), then shut in the last two frames
		Open = FMath::Lerp(12.0f, 22.0f, FMath::SmoothStep(0.2f, Clap - 0.1f, Age));
		Open *= FMath::Clamp((Clap - Age) / 0.05f, 0.0f, 1.0f);
	}
	Stick(FVector2D(Left, Top + StickH), 0.0f, false);
	Stick(FVector2D(Left, Top + StickH), -Open, true);
	DrawRect(Board, Left, BoardTop, BoardW, BoardH);
	// chalk lines and words
	const float Line = FMath::Max(1.0f, FMath::RoundToFloat(2.0f * S));
	DrawRect(Faint, Left + 18.0f * S, BoardTop + 84.0f * S, BoardW - 36.0f * S, Line);
	DrawRect(Faint, Left + 18.0f * S, BoardTop + 196.0f * S, BoardW - 36.0f * S, Line);
	DrawRect(Faint, Left + BoardW * 0.5f, BoardTop + 84.0f * S, Line, 112.0f * S);
	TypeAt(TEXT("AS CHARGED"), Left + 26.0f * S, BoardTop + 24.0f * S, 30.0f, Chalk, TEXT("CarvedBold"), 240, -1);
	TypeAt(TEXT("DIRECTOR'S CUT"), Left + BoardW - 26.0f * S, BoardTop + 32.0f * S, 19.0f, Red, TEXT("CarvedBold"), 300, 1);
	TypeAt(TEXT("SCENE"), Left + 26.0f * S, BoardTop + 96.0f * S, 14.0f, Faint, TEXT("Typed"), 220, -1);
	TypeAt(TEXT("TAKE"), Left + BoardW * 0.5f + 22.0f * S, BoardTop + 96.0f * S, 14.0f, Faint, TEXT("Typed"), 220, -1);
	TypeAt(FString::FromInt(Director->SlateScene), Left + 26.0f * S, BoardTop + 118.0f * S, 60.0f, Chalk, TEXT("TypedBold"), 0, -1);
	TypeAt(FString::FromInt(Director->SlateTake), Left + BoardW * 0.5f + 22.0f * S, BoardTop + 118.0f * S, 60.0f, Chalk, TEXT("TypedBold"), 0, -1);
	TypeAt(Director->SlateName, Left + 26.0f * S, BoardTop + 210.0f * S, 26.0f, Chalk, TEXT("Typed"), 140, -1);
	TypeAt(TEXT("the night in question"), Left + 26.0f * S, BoardTop + 248.0f * S, 17.0f, Faint, TEXT("TypedItalic"), 40, -1);
}

bool AACHUD::IsOnScreen(const AActor* Body) const
{
	if (!Body || !Canvas || !Body->WasRecentlyRendered(0.25f))
	{
		return false;
	}
	const ACharacter* Person = Cast<ACharacter>(Body);
	const FVector Head = Person && Person->GetMesh() ? Person->GetMesh()->Bounds.Origin + FVector(0, 0, Person->GetMesh()->Bounds.BoxExtent.Z * 0.6f) : Body->GetActorLocation();
	const FVector At = Canvas->Project(Head);
	return At.Z > 0.0f && At.X > Canvas->ClipX * 0.03f && At.X < Canvas->ClipX * 0.97f && At.Y > Canvas->ClipY * 0.02f && At.Y < Canvas->ClipY * 0.98f;
}

void AACHUD::DrawReport(float W, float H, float S, const AACDirector* Director)
{
	// The sheet a camera assistant fills in on a shoot: scene, takes, the take that was printed circled in grease
	// pencil. His retakes were not failures; they were the film being shot. Each line types in after the one before.
	const float Age = static_cast<float>(FPlatformTime::Seconds() - Director->ReportAt);
	const auto Faded = [](const FLinearColor& Color, float Alpha) { return FLinearColor(Color.R, Color.G, Color.B, Color.A * Alpha); };
	const auto In = [Age](float At) { return FMath::Clamp((Age - At) / 0.35f, 0.0f, 1.0f); };
	const FLinearColor Paper(0.93f, 0.91f, 0.86f, 1.0f);
	const FLinearColor Grease(0.80f, 0.13f, 0.11f, 1.0f);
	const float Left = W * 0.5f - 340.0f * S;
	const float Right = W * 0.5f + 340.0f * S;
	const float TakesX = Left + 360.0f * S;
	Type(TEXT("CAMERA REPORT"), W * 0.5f, H * 0.18f, 44.0f, Faded(Paper, In(0.0f)), TEXT("Carved"), 300);
	Type(TEXT("as charged - the night - the director's cut"), W * 0.5f, H * 0.245f, 19.0f, Faded(Paper, 0.6f * In(0.2f)), TEXT("TypedItalic"), 0);
	DrawRect(Faded(Paper, 0.35f * In(0.3f)), Left, H * 0.30f, (Right - Left) * In(0.3f), FMath::Max(1.0f, S));
	const FLinearColor Head = Faded(Paper, 0.5f * In(0.4f));
	TypeAt(TEXT("SC."), Left, H * 0.315f, 15.0f, Head, TEXT("TypedBold"), 100, -1);
	TypeAt(TEXT("SCENE"), Left + 70.0f * S, H * 0.315f, 15.0f, Head, TEXT("TypedBold"), 100, -1);
	TypeAt(TEXT("TAKES"), TakesX, H * 0.315f, 15.0f, Head, TEXT("TypedBold"), 100, -1);
	TypeAt(TEXT("REMARKS"), Right, H * 0.315f, 15.0f, Head, TEXT("TypedBold"), 100, 1);
	static const TCHAR* Names[] = { TEXT(""), TEXT("HOME"), TEXT("THE BEDROOM"), TEXT("THE ROOF"), TEXT("THE FIRE") };
	int32 All = 0;
	for (int32 Scene = 1; Scene <= 4; ++Scene)
	{
		const float RowAt = 0.6f + 0.45f * Scene;
		const float A = In(RowAt);
		if (A <= 0.0f)
		{
			continue;
		}
		const float Y = H * (0.37f + 0.072f * (Scene - 1));
		const int32 Takes = Director->TakesOf(Scene);
		const bool bPrinted = Director->PrintedOf(Scene);
		All += Takes;
		TypeAt(FString::FromInt(Scene), Left, Y, 26.0f, Faded(Paper, A), TEXT("TypedBold"), 0, -1);
		TypeAt(Names[Scene], Left + 70.0f * S, Y + 2.0f * S, 23.0f, Faded(Paper, A), TEXT("Typed"), 60, -1);
		// the takes in a row; a long night shows its first, a gap, and its last three
		TArray<int32> Shown;
		for (int32 T = 1; T <= Takes; ++T)
		{
			if (Takes <= 6 || T == 1 || T > Takes - 3)
			{
				Shown.Add(T);
			}
		}
		float X = TakesX;
		float PrintedX = TakesX;
		for (int32 I = 0; I < Shown.Num(); ++I)
		{
			if (I > 0 && Shown[I] != Shown[I - 1] + 1)
			{
				TypeAt(TEXT("..."), X, Y + 2.0f * S, 20.0f, Faded(Paper, 0.4f * A), TEXT("Typed"), 0, -1);
				X += 36.0f * S;
			}
			const bool bLast = Shown[I] == Takes;
			const FString Num = FString::FromInt(Shown[I]);
			const float Wd = TypeAt(Num, X, Y + 2.0f * S, 23.0f, Faded(Paper, (bLast ? 1.0f : 0.45f) * A), TEXT("Typed"), 0, -1);
			if (!bLast)
			{
				// no good: a pencil stroke through it
				DrawLine(X - 3.0f * S, Y + 24.0f * S, X + Wd + 3.0f * S, Y + 8.0f * S, Faded(Paper, 0.5f * A), FMath::Max(1.0f, 1.5f * S));
			}
			else
			{
				PrintedX = X + Wd * 0.5f;
			}
			X += Wd + 22.0f * S;
		}
		// the circle round the printed take, drawn by hand: a little more than a turn, a little out of round
		const float Draw = FMath::Clamp((Age - RowAt - 0.3f) / 0.5f, 0.0f, 1.0f);
		if (Draw > 0.0f)
		{
			const FVector2D C(PrintedX, Y + 16.0f * S);
			const int32 Segs = 36;
			const float Sweep = 2.0f * PI * 1.12f * Draw;
			FVector2D Prev;
			for (int32 K = 0; K <= Segs; ++K)
			{
				const float T = Sweep * K / Segs;
				const float Th = -1.9f + T;
				const float R = 1.0f + 0.07f * FMath::Sin(3.0f * Th + Scene) + 0.05f * T / (2.0f * PI);
				const FVector2D P = C + FVector2D(FMath::Cos(Th) * 21.0f * S * R, FMath::Sin(Th) * 17.0f * S * R);
				if (K > 0)
				{
					DrawLine(Prev.X, Prev.Y, P.X, P.Y, Faded(Grease, 0.9f * A), FMath::Max(1.5f, 2.2f * S));
				}
				Prev = P;
			}
		}
		const FString Remark = bPrinted ? FString(TEXT("P - printed unfinished")) : (Takes == 1 ? FString(TEXT("first take")) : FString::Printf(TEXT("printed take %d"), Takes));
		TypeAt(Remark, Right, Y + 5.0f * S, 17.0f, Faded(bPrinted ? Grease : Paper, 0.75f * A), TEXT("TypedItalic"), 0, 1);
	}
	const float Foot = In(3.2f);
	if (Foot > 0.0f)
	{
		DrawRect(Faded(Paper, 0.35f * Foot), Left, H * 0.665f, Right - Left, FMath::Max(1.0f, S));
		TypeAt(FString::Printf(TEXT("%d takes in all"), All), Left, H * 0.68f, 19.0f, Faded(Paper, 0.8f * Foot), TEXT("Typed"), 0, -1);
		Type(TEXT("The court was shown one cut of this night. This one was yours."), W * 0.5f, H * 0.74f, 22.0f, Faded(Paper, 0.85f * In(3.8f)), TEXT("TypedItalic"), 0);
	}
}

void AACHUD::Subtitle(const FString& Who, const FString& Words, const AActor* Body, float W, float H, float Px, float Bottom)
{
	if (Words.IsEmpty())
	{
		return;
	}
	const FLinearColor White(0.97f, 0.97f, 0.95f, 1.0f);
	// Broken into lines no wider than two thirds of the picture, at spaces.
	TArray<FString> Parts;
	Words.ParseIntoArray(Parts, TEXT(" "), true);
	TArray<FString> Lines;
	FString Line;
	for (const FString& Part : Parts)
	{
		const FString Longer = Line.IsEmpty() ? Part : Line + TEXT(" ") + Part;
		if (!Line.IsEmpty() && TypeAt(Longer, 0, 0, Px, White, TEXT("Sub"), 0, -1, false) > W * 0.66f)
		{
			Lines.Add(Line);
			Line = Part;
		}
		else
		{
			Line = Longer;
		}
	}
	Lines.Add(Line);
	const float Leading = Px * 1.25f * (Canvas->ClipY / 1080.0f);
	float Y = Bottom - Leading * (Lines.Num() - 1);
	// The name, in sentence case, only when the one speaking is not in the picture (or is nobody's body).
	const bool bName = false;   // no names over the words (his note 10, Nov 14)
	if (bName)
	{
		FString Name = Who.ToLower();
		Name.ReplaceInline(TEXT("  /  "), TEXT(" / "));
		if (Name.Len() > 0) { Name[0] = FChar::ToUpper(Name[0]); }
		Type(Name, W * 0.5f, Y - Px * 0.95f * (Canvas->ClipY / 1080.0f), Px * 0.62f, FLinearColor(0.85f, 0.85f, 0.82f, 0.9f), TEXT("SubName"), 60);
	}
	for (const FString& Each : Lines)
	{
		Type(Each, W * 0.5f, Y, Px, White, TEXT("Sub"));
		Y += Leading;
	}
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

int32 AACHUD::HeldLineAt(const FVector2D& Position, float Top, int32 Count) const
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
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Line = Top + 0.055f * Index;
		if (Position.X >= Left && Position.X <= Left + 400.0f * S && Position.Y >= H * Line - 6.0f * S && Position.Y <= H * Line + 42.0f * S)
		{
			return Index;
		}
	}
	return -1;
}

// His play, Nov 16 00:00: "if they don't for too long ... just make it more prominent for a moment for them to realise
// what we are asking them to do": a prompt left unanswered swells and brightens for a moment, then again, until answered.
static TAutoConsoleVariable<float> CVarACNagAfter(TEXT("ac.NagAfter"), 5.0f, TEXT("Seconds a prompt waits unanswered before it is made prominent for a moment (0: never)."));
static TAutoConsoleVariable<float> CVarACNagEvery(TEXT("ac.NagEvery"), 6.0f, TEXT("Seconds between the moments an unanswered prompt is made prominent."));
static TAutoConsoleVariable<float> CVarACNagSize(TEXT("ac.NagSize"), 0.6f, TEXT("How much larger an unanswered prompt grows at its moment (0.6: 60%)."));

// 0..1..0 over a moment and a half, every ac.NagEvery seconds once ac.NagAfter have gone by (0 the rest of the time).
float ACNagFor(float Waited)
{
	const float After = CVarACNagAfter.GetValueOnGameThread();
	if (After <= 0.0f || Waited < After)
	{
		return 0.0f;
	}
	const float Cycle = FMath::Fmod(Waited - After, FMath::Max(CVarACNagEvery.GetValueOnGameThread(), 1.6f));
	return Cycle < 1.5f ? FMath::Sin(PI * Cycle / 1.5f) : 0.0f;
}

float ACNagSize()
{
	return CVarACNagSize.GetValueOnGameThread();
}

static TAutoConsoleVariable<int32> CVarACKeyCaps(TEXT("ac.KeyCaps"), 0, TEXT("1: the key row as caps (before Nov 14 evening); 0: one pencilled line."));

void AACHUD::Keys(const FString& Text, float CentreX, float Y, float Px, const FLinearColor& Color)
{
	// His second play (Nov 14): "the buttons and controls shown at the bottom still look god awful". No caps, no boxes:
	// one faint pencilled line, the keys in plain words, set like a note on a script's margin. ac.KeyCaps 1: the old row.
	if (CVarACKeyCaps.GetValueOnGameThread() == 0)
	{
		FString Note = Text;
		static const TPair<const TCHAR*, const TCHAR*> Words[] = {
			{ TEXT("RMB"), TEXT("right mouse") }, { TEXT("LMB"), TEXT("left mouse") }, { TEXT("SPACE"), TEXT("space") },
			{ TEXT("SHIFT"), TEXT("shift") }, { TEXT("MOUSE"), TEXT("mouse") }, { TEXT("W A S D"), TEXT("w a s d") } };
		for (const TPair<const TCHAR*, const TCHAR*>& Pair : Words)
		{
			Note.ReplaceInline(Pair.Key, Pair.Value, ESearchCase::CaseSensitive);
		}
		Note.ReplaceInline(TEXT(" R "), TEXT(" r "), ESearchCase::CaseSensitive);
		Note.ReplaceInline(TEXT("F "), TEXT("f "), ESearchCase::CaseSensitive);
		while (Note.ReplaceInline(TEXT("   "), TEXT("  /  ")) > 0) {}
		TypeAt(Note, CentreX, Y, Px * 0.9f, FLinearColor(Color.R, Color.G, Color.B, Color.A * 0.62f), TEXT("TypedItalic"), 40, 0);
		return;
	}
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
	// set to fit the picture's width (his second play: "a room full of machines" ran off both sides)
	{
		float Px = 60.0f;
		while (Px > 18.0f && TypeAt(Card.Large, 0, 0, Px, Paper, TEXT("Carved"), 280, 0, false) > W * 0.86f)
		{
			Px -= 2.0f;
		}
		Type(Card.Large, W * 0.5f, H * 0.497f, Px, Paper, TEXT("Carved"), 280);
	}
}

void AACHUD::DrawHUD()
{
	// leaving for the desktop: black over everything until the game closes (ACPlayerController::MenuAct)
	ON_SCOPE_EXIT
	{
		if (Canvas && AACPlayerController::IsQuitting())
		{
			DrawRect(FLinearColor::Black, 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);
		}
	};
	// The line of fire (NOW A2; Nov 13, the human: "no hints still that I am about to get shot"): from a gunman's
	// muzzle to the accused, faint as the aim begins, solid and bright in the last moment before the shot.
	const AACPlayer* Fighter = Cast<AACPlayer>(GetOwningPawn());
	// only while he is fighting: never over a cut scene (his note 41, Nov 14)
	if (Canvas && !FACMenu::Get().IsOpen() && Fighter && Fighter->GetAgency() == EACAgency::Fight)
	{
		const APawn* Him = GetOwningPawn();
		for (TActorIterator<AACEnemy> It(GetWorld()); It && Him; ++It)
		{
			const float Aim = It->ShotAim();
			if (Aim <= 0.0f || It->IsDormant())
			{
				continue;
			}
			const FVector From = Canvas->Project(It->RightItemPoint(4.9f, 17.0f));
			const FVector To = Canvas->Project(Him->GetActorLocation() + FVector(0, 0, 40.0f));
			if (From.Z <= 0.0f || To.Z <= 0.0f)
			{
				continue;
			}
			const bool bLast = Aim > 0.82f;
			const float Alpha = bLast ? 0.95f : 0.18f + 0.45f * Aim;
			const float Width = bLast ? 3.0f : 1.4f;
			FCanvasLineItem Line(FVector2D(From.X, From.Y), FVector2D(To.X, To.Y));
			Line.SetColor(FLinearColor(1.0f, 0.08f, 0.04f, Alpha));
			Line.LineThickness = Width;
			Line.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(Line);
		}
	}

	AACCharge::DrawOverlay(Canvas, GetOwningPawn(), this);   // the last charge's lines of fire, hit and chain (lane/charge)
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
			// The pointer moving over rows is silent (Nov 13 night, his note 7: paper and keys at random as the mouse drifts).
			const int32 RowBefore = FACMenu::Get().Row;
			FACMenu::Get().Mouse(Point, false);
			if (FACMenu::Get().Row != RowBefore)
			{
				HoverQuiet = true;
			}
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
		// Every touch answers: a key for a line, paper for a page.
		static int32 HeardRow = -1, HeardPage = -1;
		if (FACMenu::Get().Page != HeardPage)
		{
			UACSoundBank::Play(this, TEXT("ui_paper"), 0.45f, 1.0f, 0.08f);
		}
		else if (FACMenu::Get().Row != HeardRow && !HoverQuiet)
		{
			UACSoundBank::Play(this, TEXT("ui_key"), 0.18f, 1.0f, 0.1f);
		}
		HoverQuiet = false;
		HeardRow = FACMenu::Get().Row;
		HeardPage = FACMenu::Get().Page;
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
	// A4 (his second play: "a cut-scene bar and lost HUD mid-fight", Vee killing him take after take): the bars and the
	// film's hold on the HUD were flags a story shot set and only a return to him cleared, so a fight that went on without
	// that return kept them. They follow the camera itself now: with the picture on him, no bars and his HUD.
	const APlayerController* ViewOwner = GetOwningPlayerController();
	const bool bViewOnHim = Player && ViewOwner && ViewOwner->GetViewTarget() == Player;
	const bool bFilm = Director && Director->OwnsCamera() && !bViewOnHim;
	const bool bBars = (bInCut || (Director && Director->bBars)) && !bViewOnHim;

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

	if (Player && !bFilm && Player->GetAgency() == EACAgency::Fight && !Player->IsDead() && !FACMenu::Get().IsOpen()
		&& (!Director || Director->GetBeat() != EACBeat::Rampage))
	{
		// The control bar, always there in a fight (his play, Nov 16): moving on the left, above his strip of frames;
		// what he does on the right. Each key lit while it is held. (The 141 draws its own: AACCharge::DrawOverlay.)
		if (const APlayerController* Hands = GetOwningPlayerController())
		{
			const float Gap = 14.0f * S;
			const float Low = H * 0.95f;
			float X = W * 0.14f;   // right of his strip of frames
			X += Chip(TEXT("W A S D"), TEXT("move"), X, Low, Hands->IsInputKeyDown(EKeys::W) || Hands->IsInputKeyDown(EKeys::A) || Hands->IsInputKeyDown(EKeys::S) || Hands->IsInputKeyDown(EKeys::D)) + Gap;
			Chip(TEXT("SHIFT"), TEXT("step"), X, Low, Hands->IsInputKeyDown(EKeys::LeftShift));
			float R = W * 0.97f;
			const float Right = H * 0.95f;   // under the subtitles
			R -= Chip(TEXT("R"), TEXT("reload"), R, Right, Hands->IsInputKeyDown(EKeys::R), 1.0f, 0.0f, true) + Gap;
			R -= Chip(TEXT("LEFT MOUSE"), TEXT("fire"), R, Right, Hands->IsInputKeyDown(EKeys::LeftMouseButton), 1.0f, 0.0f, true) + Gap;
			R -= Chip(TEXT("RIGHT MOUSE"), TEXT("aim"), R, Right, Hands->IsInputKeyDown(EKeys::RightMouseButton), 1.0f, 0.0f, true) + Gap;
			Chip(TEXT("SPACE"), TEXT("parry"), R, Right, Hands->IsInputKeyDown(EKeys::SpaceBar), 1.0f, 0.0f, true);
		}
	}
	if (Player && !bFilm && Player->GetAgency() == EACAgency::Fight)
	{
		// His note 11 (Nov 14): "minimalist, very animated, in theme ... if there's too many indicators that's also bad".
		// The HUD is the film's own stock: his health is a strip of frames, bottom left, that shows itself only when it
		// changes (a frame burns out red when he is hit) and otherwise sits as a ghost; the rounds are the cylinder
		// round the crosshair. No numbers, no words unless he must act (R, when the cylinder is empty).
		static int32 SeenHealth = -1;
		static double HealthChangedAt = -100.0;
		const double HudNow = FPlatformTime::Seconds();
		if (Player->GetHealth() != SeenHealth)
		{
			SeenHealth = Player->GetHealth();
			HealthChangedAt = HudNow;
		}
		const float SinceHealth = static_cast<float>(HudNow - HealthChangedAt);
		const float Show = FMath::Lerp(0.28f, 1.0f, FMath::Clamp(1.0f - (SinceHealth - 2.5f) / 0.8f, 0.0f, 1.0f));
		const float Mark = 22.0f * S;
		const float Gap = 6.0f * S;
		const float Left = 56.0f * S;
		const float Bottom = H - 64.0f * S;
		if (!bInCut)
		{
			const float FrameW = Mark, FrameH = Mark * 0.72f, Line = FMath::Max(1.0f, FMath::RoundToFloat(1.5f * S));
			const FLinearColor Stock(0.93f, 0.91f, 0.86f, 0.9f * Show);
			// the strip's edge, with its sprocket holes
			const float StripW = Player->GetMaxHealth() * (FrameW + Gap) + Gap;
			DrawRect(FLinearColor(0.02f, 0.02f, 0.02f, 0.55f * Show), Left - Gap, Bottom - 9.0f * S, StripW, FrameH + 18.0f * S);
			const bool bWorkprint = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.Workprint"))->GetInt() != 0;
			const bool bGun = bWorkprint && Player->bGunAllowed && Player->GetTool() != EACTool::Sword;
			for (int32 Hole = 0; Hole < Player->GetMaxHealth() * 2 + 1; ++Hole)
			{
				const float HX = Left - Gap + 4.0f * S + Hole * (StripW - 8.0f * S) / (Player->GetMaxHealth() * 2);
				if (!bGun)
				{
					DrawRect(FLinearColor(0.9f, 0.88f, 0.82f, 0.35f * Show), HX, Bottom - 6.5f * S, 3.0f * S, 3.0f * S);
				}
				DrawRect(FLinearColor(0.9f, 0.88f, 0.82f, 0.35f * Show), HX, Bottom + FrameH + 3.5f * S, 3.0f * S, 3.0f * S);
			}
			if (bGun)
			{
				// The Workprint: the top edge's perforations are the rounds, lit; a shot blows one out (a white flash going
				// dark); a reload runs the strip on, the spent holes leaving to the left and lit ones coming in, with a
				// little overshoot as it stops.
				const int32 Full = FMath::Max(Player->GetMaxRounds(), 1);
				const float Pitch = (StripW - 8.0f * S) / Full;
				const float Back = Player->GetReload01();
				const float Run = Back > 0.0f ? (1.0f - FMath::Pow(1.0f - Back, 3.0f)) + 0.08f * FMath::Sin(Back * PI) : 0.0f;
				const float SinceShot = Player->SinceFireReal();
				for (int32 Set = 0; Set < (Back > 0.0f ? 2 : 1); ++Set)
				{
					for (int32 Hole = 0; Hole < Full; ++Hole)
					{
						const float HX = Left - Gap + 4.0f * S + Pitch * (Hole + 0.5f) + (Set - Run) * Full * Pitch;
						if (HX < Left - Gap || HX > Left - Gap + StripW - 3.0f * S)
						{
							continue;
						}
						const bool bLit = Set == 1 || (Back <= 0.0f && Hole < Player->GetRounds());
						const bool bBlown = Set == 0 && Back <= 0.0f && Hole == Player->GetRounds() && SinceShot < 0.25f;
						const FLinearColor Ink = bBlown ? FLinearColor(1, 1, 1, (1.0f - SinceShot / 0.25f) * Show)
							: (bLit ? FLinearColor(0.96f, 0.94f, 0.88f, 0.95f * Show) : FLinearColor(0.25f, 0.24f, 0.22f, 0.7f * Show));
						const float Size = (bBlown ? 6.0f * (1.0f - SinceShot / 0.25f) + 4.0f : 4.0f) * S;
						DrawRect(Ink, HX - Size * 0.5f, Bottom - 4.5f * S - Size * 0.5f, Size, Size);
					}
				}
			}
			for (int32 Index = 0; Index < Player->GetMaxHealth(); ++Index)
			{
				const float X = Left + Index * (FrameW + Gap);
				const bool bFull = Index < Player->GetHealth();
				const bool bJustLost = !bFull && Index == Player->GetHealth() && SinceHealth < 0.7f;
				if (bFull)
				{
					DrawRect(Stock, X, Bottom, FrameW, FrameH);
				}
				else if (bJustLost)
				{
					// the frame burns: white, an orange glow, brown, then hollow (the Workprint); red then out before it
					const float Burn = SinceHealth / 0.7f;
					if (IConsoleManager::Get().FindConsoleVariable(TEXT("ac.Workprint"))->GetInt() != 0)
					{
						static const IConsoleVariable* FilmBurn = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.FilmBurn"));
						const bool bFlame = FilmBurn && FilmBurn->GetInt() != 0;
						// ac.FilmBurn 0 (his play, Nov 15: "that explosion on my health bar looks very bad"): the frame flashes
						// paper-white and dims out, smoothly, to its hollow outline; no flame over the corner of the picture
						const FLinearColor Stage = !bFlame
							? (Burn < 0.12f ? FLinearColor(1, 1, 0.95f, 1) : FLinearColor(0.93f, 0.91f, 0.86f, 0.9f * (1.0f - FMath::SmoothStep(0.12f, 1.0f, Burn))))
							: (Burn < 0.2f ? FLinearColor(1, 1, 0.95f, 1) : (Burn < 0.5f ? FLinearColor(1.0f, 0.55f, 0.12f, 1) : FLinearColor(0.35f, 0.16f, 0.05f, 1.0f - (Burn - 0.5f) / 0.5f)));
						DrawRect(FLinearColor(Stage.R, Stage.G, Stage.B, Stage.A * Show), X, Bottom, FrameW, FrameH);
						if (bFlame)
						{
							// and a burn blooms in from that corner of the picture
							const float Bloom = 1.0f - FMath::Pow(1.0f - FMath::Clamp(SinceHealth / 0.5f, 0.0f, 1.0f), 3.0f);
							this->Burn(FVector2D(0.0f, H), 300.0f * S * Bloom + 4.0f * S, 0.55f * (1.0f - Burn), 91);
						}
					}
					else
					{
						DrawRect(FLinearColor(0.95f, 0.25f * (1.0f - Burn), 0.1f, (1.0f - Burn) * Show), X, Bottom, FrameW, FrameH);
					}
				}
				else
				{
					DrawRect(FLinearColor(0.93f, 0.91f, 0.86f, 0.3f * Show), X, Bottom, FrameW, Line);
					DrawRect(FLinearColor(0.93f, 0.91f, 0.86f, 0.3f * Show), X, Bottom + FrameH - Line, FrameW, Line);
				}
			}
			if (Player->bMeterEnabled)
			{
				DrawRect(FLinearColor(0.85f, 0.12f, 0.1f, 0.95f), Left - Gap, Bottom + FrameH + 12.0f * S, StripW * Player->GetMeter(), 3.0f * S);
			}
			if (Player->GetGuardWear() > 0.02f)
			{
				// the held guard wearing: a thin amber line along the strip's top
				DrawRect(FLinearColor(0.95f, 0.75f, 0.3f, 0.95f), Left - Gap, Bottom - 13.0f * S, StripW * FMath::Clamp(Player->GetGuardWear(), 0.0f, 1.0f), 3.0f * S);
			}
			if (Player->IsAiming() || (Player->bGunAllowed && Player->GetTool() != EACTool::Sword))
			{
				// Where a shot will go: bright with the pistol raised, faint when it would be fired from the hip.
				// A dot and four ticks, each on a dark edge so it reads on a lit wall and in the dark (A0: a crosshair
				// he can see; the old 5 px dot at 40% was lost on every set).
				// The reticle (his notes, Nov 14 evening: "a dot that's reactive ... needs a lot more polish"): the film camera's
				// focus mark. A dot, and four small corner brackets round it that close in while he holds his aim, kick open
				// on a shot, flush red for a beat when the shot finds someone, and turn as the rounds come back. The rounds
				// themselves only when two or fewer are left: small marks under the lower brackets. Nothing else.
				const float Cx = W * 0.5f, Cy = H * 0.5f;
				const bool bAim = Player->IsAiming();
				const float Alpha = bAim ? 0.92f : 0.55f;
				static float Hold = 0.0f;
				Hold = FMath::FInterpTo(Hold, bAim ? 1.0f : 0.0f, static_cast<float>(FApp::GetDeltaTime()), 7.0f);
				const float SinceShot = Player->SinceFireReal();
				const float Kick = SinceShot < 0.25f ? FMath::Square(1.0f - SinceShot / 0.25f) : 0.0f;
				const float SinceHit = Player->SinceHitConfirmReal();
				const float Hit = SinceHit < 0.35f ? 1.0f - SinceHit / 0.35f : 0.0f;
				const float Back = (Player->bGunAllowed && Player->GetTool() != EACTool::Sword) ? Player->GetReload01() : 0.0f;
				const FLinearColor Ink(FMath::Lerp(1.0f, 0.95f, Hit), FMath::Lerp(0.97f, 0.32f, Hit), FMath::Lerp(0.9f, 0.25f, Hit), Alpha);
				const FLinearColor Edge(0, 0, 0, Alpha * 0.6f);
				const float Th = FMath::Max(1.0f, 1.5f * S);
				// the dot
				const float Dot = (bAim ? 3.0f : 2.5f) * S;
				DrawRect(Edge, Cx - Dot * 0.5f - S, Cy - Dot * 0.5f - S, Dot + 2.0f * S, Dot + 2.0f * S);
				DrawRect(Ink, Cx - Dot * 0.5f, Cy - Dot * 0.5f, Dot, Dot);
				// the brackets: half-size from 16 (hip) to 11 (aimed), opened by a shot, turned by a reload
				const float Half = (FMath::Lerp(16.0f, 11.0f, Hold) + 9.0f * Kick + 2.0f * FMath::Sin(Back * PI)) * S;
				const float Arm = 5.0f * S;
				const float Turn = Back * 0.5f * PI;
				const auto Point = [&](float X, float Y) { return FVector2D(Cx + X * FMath::Cos(Turn) - Y * FMath::Sin(Turn), Cy + X * FMath::Sin(Turn) + Y * FMath::Cos(Turn)); };
				// The Workprint: no brackets; the dot springs open into a cue-mark ring when it is on someone (0.18 s, a
				// little overshoot), and a shot kicks the ring out 1.4 times.
				const bool bRing = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.Workprint"))->GetInt() != 0;
				if (bRing)
				{
					bool bOnTarget = false;
					if (const APlayerController* Eye = GetOwningPlayerController())
					{
						if (Eye->PlayerCameraManager)
						{
							const FVector From = Eye->PlayerCameraManager->GetCameraLocation();
							const FVector To = From + Eye->PlayerCameraManager->GetCameraRotation().Vector() * 6000.0f;
							FHitResult Aimed;
							FCollisionQueryParams Ask(SCENE_QUERY_STAT(ACReticle), false, Player);
							if (GetWorld()->LineTraceSingleByChannel(Aimed, From, To, ECC_Visibility, Ask) || GetWorld()->LineTraceSingleByChannel(Aimed, From, To, ECC_Pawn, Ask))
							{
								const AACEnemy* Them = Cast<AACEnemy>(Aimed.GetActor());
								bOnTarget = Them && !Them->IsDown() && !Them->IsDormant();
							}
						}
					}
					static float Open = 0.0f, Speed = 0.0f;
					const float Dt = FMath::Min(static_cast<float>(FApp::GetDeltaTime()), 0.05f);
					// a stiff spring: about 0.18 s to open, with a small overshoot
					Speed += ((bOnTarget ? 1.0f : 0.0f) - Open) * 900.0f * Dt - Speed * 38.0f * Dt;
					Open += Speed * Dt;
					const float Radius = (13.0f * FMath::Max(Open, 0.0f) * (1.0f + 0.4f * Kick) + 6.0f * Kick) * S;
					if (Radius > 1.5f * S)
					{
						FVector2D Prev;
						for (int32 K = 0; K <= 28; ++K)
						{
							const float Angle = 2.0f * PI * K / 28;
							const FVector2D P(Cx + FMath::Cos(Angle) * Radius, Cy + FMath::Sin(Angle) * Radius);
							if (K > 0)
							{
								FCanvasLineItem Shade(Prev + FVector2D(S, S), P + FVector2D(S, S));
								Shade.SetColor(Edge);
								Shade.LineThickness = FMath::Max(1.0f, 1.5f * S);
								Canvas->DrawItem(Shade);
								FCanvasLineItem Ring(Prev, P);
								Ring.SetColor(Ink);
								Ring.LineThickness = FMath::Max(1.0f, 1.6f * S);
								Canvas->DrawItem(Ring);
							}
							Prev = P;
						}
					}
				}
				for (int32 Corner = 0; Corner < (bRing ? 0 : 4); ++Corner)
				{
					const float SX = (Corner % 2 == 0) ? -1.0f : 1.0f;
					const float SY = (Corner < 2) ? -1.0f : 1.0f;
					const FVector2D C0 = Point(SX * Half, SY * Half);
					const FVector2D CA = Point(SX * (Half - Arm), SY * Half);
					const FVector2D CB = Point(SX * Half, SY * (Half - Arm));
					for (const TPair<FVector2D, FVector2D>& Seg : { TPair<FVector2D, FVector2D>(C0, CA), TPair<FVector2D, FVector2D>(C0, CB) })
					{
						FCanvasLineItem Shadow(Seg.Key + FVector2D(S, S), Seg.Value + FVector2D(S, S));
						Shadow.SetColor(Edge);
						Shadow.LineThickness = Th;
						Canvas->DrawItem(Shadow);
						FCanvasLineItem Stroke2(Seg.Key, Seg.Value);
						Stroke2.SetColor(Ink);
						Stroke2.LineThickness = Th;
						Canvas->DrawItem(Stroke2);
					}
				}
				if (Player->bGunAllowed && Player->GetTool() != EACTool::Sword)
				{
					const int32 Full = FMath::Max(Player->GetMaxRounds(), 1);
					const int32 Shown = Back > 0.0f ? FMath::FloorToInt(Back * Full) : Player->GetRounds();
					if (Back <= 0.0f && Shown <= 2)
					{
						for (int32 Index = 0; Index < Shown; ++Index)
						{
							DrawRect(Ink, Cx - (Shown - 1) * 3.5f * S + Index * 7.0f * S - 1.5f * S, Cy + Half + 6.0f * S, 3.0f * S, 3.0f * S);
						}
						if (Shown <= 0)
						{
							TypeAt(TEXT("r  reload"), Cx, Cy + Half + 8.0f * S, 18.0f, FLinearColor(0.93f, 0.91f, 0.86f, 0.75f), TEXT("TypedItalic"), 60, 0);
						}
					}
				}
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

		if (Player->bLastParryGood && Player->bLastParryPerfect && SinceParry < 0.7f && IConsoleManager::Get().FindConsoleVariable(TEXT("ac.Workprint"))->GetInt() == 0)
		{
			Type(TEXT("EXACT"), W * 0.5f, H * 0.752f, 30.0f, FLinearColor(1.0f, 0.82f, 0.42f, 1.0f - SinceParry / 0.7f), TEXT("CarvedBold"), 420);
		}

		if (RealNow - Player->RefuseStamp < 2.0)
		{
			if (IConsoleManager::Get().FindConsoleVariable(TEXT("ac.Workprint"))->GetInt() != 0)
			{
				const float Age = static_cast<float>(RealNow - Player->RefuseStamp);
				// why he will not (his blind-play night: "it isn't conveyed clearly that he won't shoot coz he's in disbelief")
				const float Rub = FMath::Clamp((Age - 1.6f) / 0.35f, 0.0f, 1.0f);
				Pencil(TEXT("HE CAN'T. NOT VEE."), W * 0.5f, H * 0.58f, 44.0f, FLinearColor(0.965f, 0.949f, 0.902f, 1.0f), 0, Age / 0.4f, 83, Rub);
				Pencil(TEXT("HE CAN'T BRING HIMSELF TO HURT HER"), W * 0.5f, H * 0.64f, 26.0f, FLinearColor(0.93f, 0.91f, 0.86f, 0.8f), 0, (Age - 0.35f) / 0.6f, 84, Rub);
			}
			else
			{
				Type(TEXT("He will not."), W * 0.5f, H * 0.62f, 38.0f, FLinearColor(0.9f, 0.9f, 0.9f, 1), TEXT("Italic"));
			}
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
			// Every opponent in the fight, stacked at the top: a name, the guard (when they have one), their strength
			// (Nov 13, the human: "he doesn't even have a health bar. Neither does Vee in phase 2").
			if (!bInCut)
			{
				int32 Row = 0;
				for (TActorIterator<AACEnemy> Each(GetWorld()); Each; ++Each)
				{
					const AACEnemy* Foe = *Each;
					if (Foe->IsDown() || Foe->IsDormant() || Foe->MaxHealth <= 0.0f || FVector::Dist(Foe->GetActorLocation(), Player->GetActorLocation()) > 2200.0f)
					{
						continue;
					}
					static const IConsoleVariable* FightV1 = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.FightV1"));
					const bool bOldBars = FightV1 && FightV1->GetInt() != 0;
					if (Foe->bLegsOnly)
					{
						// Axon in the bedroom: one shot to the legs drops him, so a bar says nothing. What does say it (his play,
						// Nov 15 evening: "aim for Axon's feet"): while Clyde aims, or just after a shot Axon turns away, his legs
						// are bracketed, the part of him a shot can find.
						const bool bMark = !bOldBars && !Foe->IsCrawling() && (Player->IsAiming() || RealNow - Foe->TurnedAwayReal < 1.6);
						const float HalfHeight = Foe->GetSimpleCollisionHalfHeight();
						const FVector Feet = Foe->GetActorLocation() - FVector(0.0f, 0.0f, HalfHeight);
						const FVector FeetAt = bMark ? Canvas->Project(Feet) : FVector::ZeroVector;
						const FVector KneesAt = bMark ? Canvas->Project(Feet + FVector(0.0f, 0.0f, 72.0f)) : FVector::ZeroVector;
						if (bMark && FeetAt.Z > 0.0f && KneesAt.Z > 0.0f)
						{
							const float Tall = FMath::Max(FMath::Abs(FeetAt.Y - KneesAt.Y), 18.0f * S);
							const float Wide = Tall * 0.6f;   // (his play of it: "great, but a bit too big, something subtler": thin corner ticks, steady, a small word)
							const float Cx = (FeetAt.X + KneesAt.X) * 0.5f;
							const float Top = FMath::Min(FeetAt.Y, KneesAt.Y);
							const float Fresh = RealNow - Foe->TurnedAwayReal < 1.6 ? 1.0f : 0.0f;
							const float Beat = 0.6f + 0.4f * FMath::Sin(static_cast<float>(RealNow) * 6.0f);
							const FLinearColor LegMark(1.0f, 0.82f, 0.45f, 0.42f + 0.38f * Fresh * Beat);
							const float Arm = Wide * 0.2f;
							const float Line = FMath::Max(1.0f, 1.25f * S);
							const float L = Cx - Wide * 0.5f;
							const float R = Cx + Wide * 0.5f;
							const float B = Top + Tall;
							DrawRect(LegMark, L, Top, Arm, Line);        DrawRect(LegMark, L, Top, Line, Arm);
							DrawRect(LegMark, R - Arm, Top, Arm, Line);  DrawRect(LegMark, R - Line, Top, Line, Arm);
							DrawRect(LegMark, L, B - Line, Arm, Line);   DrawRect(LegMark, L, B - Arm, Line, Arm);
							DrawRect(LegMark, R - Arm, B - Line, Arm, Line); DrawRect(LegMark, R - Line, B - Arm, Line, Arm);
							Type(TEXT("FEET"), Cx, B + 4.0f * S, 10.0f, LegMark, TEXT("CarvedBold"), 300);
						}
						continue;
					}
					// His play, Nov 15 evening: "Vee's health bar sometimes disappears so it's not obvious what I'm supposed to do
					// ... health bars aren't designed well at all, and they should be animated". Now the bar stays up while she
					// fights: it eases to each blow, flashes as it is hit, and leaves a pale trail of what was lost that drains
					// after a beat; her guard is a thin amber line under it that pulses when it is about to break.
					struct FSeen { float Health = -1.0f; float Posture = -1.0f; float ShownHealth = -1.0f; float Trail = -1.0f; float ShownPosture = 0.0f; double TrailFrom = 0.0; double HitAt = -100.0; double FirstSeen = -1.0; double Last = 0.0; };
					static TMap<TWeakObjectPtr<const AACEnemy>, FSeen> Seen;
					FSeen& Was = Seen.FindOrAdd(Foe);
					const float HealthNow = FMath::Clamp(Foe->GetFightLeft01(), 0.0f, 1.0f);
					const float PostureNow = FMath::Clamp(Foe->GetPosture01(), 0.0f, 1.0f);
					const float Dt = Was.Last > 0.0 ? FMath::Clamp(static_cast<float>(RealNow - Was.Last), 0.0f, 0.1f) : 0.0f;
					Was.Last = RealNow;
					if (Was.Health < 0.0f || RealNow - Was.FirstSeen > 600.0)
					{
						Was.ShownHealth = HealthNow;
						Was.Trail = HealthNow;
						Was.ShownPosture = PostureNow;
						Was.FirstSeen = RealNow;
					}
					else if (HealthNow < Was.Health - 0.001f)
					{
						Was.HitAt = RealNow;
						Was.TrailFrom = RealNow + 0.45;   // the loss holds a beat, then drains
					}
					Was.Health = HealthNow;
					Was.Posture = PostureNow;
					Was.ShownHealth = FMath::FInterpTo(Was.ShownHealth, HealthNow, Dt, 16.0f);
					Was.Trail = RealNow >= Was.TrailFrom ? FMath::FInterpConstantTo(Was.Trail, Was.ShownHealth, Dt, 0.55f) : Was.Trail;
					Was.Trail = FMath::Max(Was.Trail, Was.ShownHealth);
					Was.ShownPosture = FMath::FInterpTo(Was.ShownPosture, PostureNow, Dt, 12.0f);
					const float Shown = FMath::Clamp(static_cast<float>(RealNow - Was.FirstSeen) / 0.35f, 0.0f, 1.0f);   // comes up once, stays
					const float HitFlash = 1.0f - FMath::Clamp(static_cast<float>(RealNow - Was.HitAt) / 0.18f, 0.0f, 1.0f);
					// His play, Nov 15 evening: "make Vee's health and stuff more prominent, it's so high up on the screen with
					// such muted visuals, it's hard to tell it's even there". Lower, wider, thicker, on a dark plate, in a red
					// that reads at the film's exposure; it shakes when struck, and a word under it says what the last blow
					// did (a graze, a steady shot, his own bullet sent back), when he reloads, when her guard breaks.
					// ac.FightV1 1: the old bar.
					// (his play of it, 23:10: "WAAY too big, like obnoxiously big": 640 by 16 came down to 440 by 10, the plate
					// thinner; it keeps the lower place, the brighter red and the word)
					const float BarWidth = (bOldBars ? 380.0f : 440.0f) * S;
					const float BarHeight = (bOldBars ? 8.0f : 10.0f) * S;
					const float Top = bOldBars ? (74.0f + 64.0f * Row) * S : (112.0f + 70.0f * Row) * S;
					const float Shake = bOldBars ? 0.0f : 4.0f * S * HitFlash * FMath::Sin(static_cast<float>(RealNow) * 95.0f);
					const float BarLeft = W * 0.5f - BarWidth * 0.5f + Shake;
					++Row;
					const FLinearColor BarPaper(0.93f, 0.91f, 0.86f, 1.0f);
					const TCHAR* Name = Foe->Body == EACBody::Wife ? TEXT("VEE") : (Foe->Body == EACBody::Brother ? TEXT("AXON") : TEXT(""));
					if (!bOldBars)
					{
						// the plate: dark, soft-edged, behind the name and both bars
						const float PlateTop = Top - 28.0f * S;
						const float PlateHeight = BarHeight + (Foe->MaxPosture > 0.0f ? 14.0f : 8.0f) * S + 28.0f * S;
						for (int32 Ring = 0; Ring < 2; ++Ring)
						{
							const float Grow = (1 - Ring) * 5.0f * S;
							DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, (0.14f + 0.14f * Ring) * Shown), BarLeft - 12.0f * S - Grow, PlateTop - Grow, BarWidth + 24.0f * S + 2.0f * Grow, PlateHeight + 2.0f * Grow);
						}
					}
					Type(Name, W * 0.5f + Shake, Top - (bOldBars ? 30.0f : 26.0f) * S, bOldBars ? 15.0f * S : 16.0f, FLinearColor(BarPaper.R, BarPaper.G, BarPaper.B, (bOldBars ? 0.9f : 1.0f) * Shown), TEXT("CarvedBold"), 380);
					// the case: a dark bed, a hairline frame, quarter marks like a reel's
					DrawRect(FLinearColor(0.05f, 0.05f, 0.05f, (bOldBars ? 0.7f : 0.85f) * Shown), BarLeft, Top, BarWidth, BarHeight);
					DrawRect(FLinearColor(0.93f, 0.91f, 0.86f, 0.9f * Shown), BarLeft, Top, BarWidth * Was.Trail, BarHeight);   // what was just lost
					const FLinearColor BarRed = bOldBars ? FLinearColor(0.80f, 0.13f, 0.10f, 1.0f) : FLinearColor(0.95f, 0.14f, 0.09f, 1.0f);
					const FLinearColor Blood = FMath::Lerp(BarRed, FLinearColor(1.0f, 0.95f, 0.9f, 1.0f), 0.75f * HitFlash);
					DrawRect(FLinearColor(Blood.R, Blood.G, Blood.B, 0.97f * Shown), BarLeft, Top, BarWidth * Was.ShownHealth, BarHeight);
					if (!bOldBars)
					{
						// a lit edge along its top, so it reads as a thing and not a stripe
						DrawRect(FLinearColor(1.0f, 0.55f, 0.45f, 0.75f * Shown), BarLeft, Top, BarWidth * Was.ShownHealth, FMath::Max(2.0f, 3.0f * S));
					}
					const float Hair = FMath::Max(1.0f, (bOldBars ? 1.0f : 1.5f) * S);
					const FLinearColor BarLine(BarPaper.R, BarPaper.G, BarPaper.B, 0.55f * Shown);
					DrawRect(BarLine, BarLeft - Hair, Top - Hair, BarWidth + 2.0f * Hair, Hair);
					DrawRect(BarLine, BarLeft - Hair, Top + BarHeight, BarWidth + 2.0f * Hair, Hair);
					DrawRect(BarLine, BarLeft - Hair, Top, Hair, BarHeight);
					DrawRect(BarLine, BarLeft + BarWidth, Top, Hair, BarHeight);
					for (int32 Quarter = 1; Quarter < 4; ++Quarter)
					{
						DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.45f * Shown), BarLeft + BarWidth * 0.25f * Quarter, Top, Hair, BarHeight);
					}
					if (Foe->MaxPosture > 0.0f)
					{
						// her guard under it: amber, filling as he wears it; near breaking it breathes
						const float Near = Was.ShownPosture > 0.8f ? 0.5f + 0.5f * FMath::Sin(static_cast<float>(RealNow) * 12.0f) : 0.0f;
						const float GuardTop = Top + BarHeight + 4.0f * S;
						const float GuardHeight = (bOldBars ? 3.0f : 4.0f) * S;
						DrawRect(FLinearColor(0.05f, 0.05f, 0.05f, (bOldBars ? 0.55f : 0.8f) * Shown), BarLeft, GuardTop, BarWidth, GuardHeight);
						DrawRect(FLinearColor(0.95f, 0.72f + 0.2f * Near, 0.28f + 0.5f * Near, (0.85f + 0.15f * Near) * Shown), BarLeft, GuardTop, BarWidth * Was.ShownPosture, GuardHeight);
					}
					if (!bOldBars)
					{
						// The word under the bar: what just happened to them, or the opening they give.
						FString Word;
						FLinearColor WordColour(1.0f, 0.92f, 0.82f, 1.0f);
						float WordAge = 0.0f;
						const double SinceHurt = RealNow - Foe->HurtReal;
						if (Foe->IsBroken() && !Foe->bImmuneToShots && !Foe->IsSpent())
						{
							Word = TEXT("GUARD BROKEN  -  LEFT MOUSE: THE KNIFE");   // her opening: the knife goes in; from afar shots count double
							WordColour = FLinearColor(1.0f, 0.80f, 0.35f, 0.75f + 0.25f * FMath::Sin(static_cast<float>(RealNow) * 14.0f));
						}
						else if (Foe->IsReloading())
						{
							Word = TEXT("RELOADING");     // the roof's opening
							WordColour = FLinearColor(1.0f, 0.80f, 0.35f, 0.75f + 0.25f * FMath::Sin(static_cast<float>(RealNow) * 14.0f));
						}
						else if (SinceHurt < 1.1)
						{
							static const TCHAR* Words[] = { TEXT("GRAZED"), TEXT("HIT"), TEXT("STEADY SHOT"), TEXT("SENT BACK") };
							Word = Words[FMath::Clamp(Foe->HurtKind, 0, 3)];
							WordAge = static_cast<float>(SinceHurt);
							WordColour = Foe->HurtKind >= 2 ? FLinearColor(1.0f, 0.86f, 0.5f, 1.0f) : FLinearColor(0.93f, 0.91f, 0.86f, Foe->HurtKind == 0 ? 0.7f : 0.9f);
							WordColour.A *= 1.0f - FMath::Clamp((WordAge - 0.7f) / 0.4f, 0.0f, 1.0f);
						}
						if (!Word.IsEmpty())
						{
							const float WordTop = Top + BarHeight + (Foe->MaxPosture > 0.0f ? 16.0f : 10.0f) * S;
							const float Pop = 1.0f + 0.35f * FMath::Clamp(1.0f - WordAge / 0.12f, 0.0f, 1.0f);
							Type(Word, W * 0.5f + Shake, WordTop, (Foe->HurtKind >= 2 && WordAge > 0.0f ? 13.0f : 12.0f) * Pop, FLinearColor(WordColour.R, WordColour.G, WordColour.B, WordColour.A * Shown), TEXT("CarvedBold"), 300);
						}
					}
				}
			}
			if (RealNow - Nearest->GetLineStamp() < Nearest->GetLineSeconds() && !Nearest->GetCurrentLine().IsEmpty())
			{
				// What she says stands clear of the tip line when one is up (they shared a line on Nov 12).
				const bool bTipUp = Director && !Director->Tip.IsEmpty() && bHints;
				const bool bSceneLineUp = Director && !Director->Line.IsEmpty();   // the scene's line has the lower place; a fighter's goes above it
				const FString Who = Nearest->Body == EACBody::Wife ? TEXT("VEE") : (Nearest->Body == EACBody::Brother ? TEXT("AXON") : TEXT(""));
				Subtitle(Who, Nearest->GetCurrentLine(), Nearest, W, H, 40.0f * Sub, H * (bSceneLineUp ? 0.72f : (bTipUp ? 0.80f : 0.855f)));
			}
		}
	}

	// Idea 72: the cue mark, a small white circle top right for a few frames, as a projectionist sees it
	if (Director && FPlatformTime::Seconds() - Director->CueAt < 0.25)
	{
		const FVector2D C(W - 96.0f * S, 120.0f * S);
		const float R = 13.0f * S;
		FVector2D Prev;
		for (int32 K = 0; K <= 32; ++K)
		{
			const float A = 2.0f * PI * K / 32;
			const FVector2D P = C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R;
			if (K > 0)
			{
				Quad(C, Prev, P, C, FLinearColor(0.95f, 0.93f, 0.88f, 0.85f));
			}
			Prev = P;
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
		static const TCHAR* Words[] = { TEXT("PLAY"), TEXT("SETTINGS"), TEXT("QUIT") };
		static const TCHAR* Heads[] = { TEXT("indictment"), TEXT("order of the court"), TEXT("adjournment") };
		static const TCHAR* Feet[] = { TEXT("begin the hearing"), TEXT("picture, sound, controls"), TEXT("exit to desktop") };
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
			const FVector Rest = Canvas->Project(Director->MenuHome[Index]);
			PaperAt[Index] = FVector2D(Rest.X, Rest.Y);
			PaperHalf[Index] = FVector2D(13.0f * Cm, 15.0f * Cm);
			bPapersDrawn = true;
			Director->MenuChosen = MenuChoice;
			Director->bMenuChoiceKeyed = bMenuKeyed;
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
			// It stays on the sheet after the choice is taken (Nov 13: "the approved stamp goes away right after it's put down").
			if (PendingAct == Index || (StampedAct == Index && RealNow - StampedAt < 2.5))
			{
				if (!Stamps[Index])
				{
					static const TCHAR* Paths[] = { TEXT("/Game/Look/UI/T_Stamp_Proceed.T_Stamp_Proceed"), TEXT("/Game/Look/UI/T_Stamp_Ordered.T_Stamp_Ordered"), TEXT("/Game/Look/UI/T_Stamp_Adjourned.T_Stamp_Adjourned") };
					Stamps[Index] = LoadObject<UTexture2D>(nullptr, Paths[Index], nullptr, LOAD_NoWarn);
				}
				const float Since = static_cast<float>(RealNow - (PendingAct == Index ? PendingStamp : StampedAt));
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
					UACSoundBank::Play(this, TEXT("ui_stamp"), 1.0f);   // Nov 13, the human: the approved stamp "needs a sound" (it was there, too quiet)
					Director->MenuKick = 1.0f;   // the desk takes the blow
					if (CVarACMenuVoice.GetValueOnGameThread() != 0)
					{
						// idea 41: the court answers the stamp, a quarter second after it (Proceed / So ordered / Adjourned)
						static const TCHAR* Answers[] = { TEXT("vo_m_proceed"), TEXT("vo_m_ordered"), TEXT("vo_m_adjourned") };
						const FName Answer = Answers[FMath::Clamp(Index, 0, 2)];
						FTimerHandle Later;
						GetWorldTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(this, [this, Answer]() { UACSoundBank::Play(this, Answer, 0.9f); }), 0.25f, false);
					}
				}
			}
		}
		// One key's click for each letter as it lands.
		if (Typed > KeysTyped)
		{
			UACSoundBank::Play(this, TEXT("ui_key"), 0.15f, 1.0f, 0.12f);   // his note 4: a little too loud at 0.26
		}
		KeysTyped = Typed;
		DrawWorkprint(W, H, S, Player, Director, false, false);   // the title's lockup: "director's cut" by hand under the name
		if (false && Director->Furthest > 0)   // his play, Nov 15 evening: "the C option in the menu needs to go away"
		{
			// idea 68: continue from the furthest scene reached
			const FString Line = FString::Printf(TEXT("C \u2014 CONTINUE FROM %s"), AACDirector::SceneTitle(Director->Furthest));
			Pencil(Line, W * 0.5f, H * 0.915f, 24.0f, FLinearColor(0.93f, 0.91f, 0.86f, 0.85f), 0, (Director->MenuAge - 1.2f) / 0.8f, 90);
		}
	}
	else if (!Director || !Director->bMenu)
	{
		KeysTyped = 0;
	}
	if (Director && Director->bMenuClosing && Director->MenuFade > 0.0f)
	{
		DrawRect(FLinearColor(0, 0, 0, Director->MenuFade), 0, 0, W, H);   // the bench going dark, words and all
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
					// the end title comes slowly toward us (CardZoom, his note 17); the words stay centred on their middle
					const float Z = Director->CardZoom;
					TypeZoom = Z;
					Type(Director->CardLarge, W * 0.5f, H * 0.47f - H * 0.055f * Z, 100.0f, Paper, TEXT("Carved"), 300);
					TypeZoom = 1.0f;
					Rule(W * 0.5f, H * 0.47f + H * 0.085f * Z, 64.0f * S * Z, Red);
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
		// idea 79: a story sound's stage direction where the subtitle goes, in a script's brackets and italics
		if (!Director->Direction.IsEmpty())
		{
			const float Age = static_cast<float>(FPlatformTime::Seconds() - Director->DirectionAt);
			if (Age < 3.2f)
			{
				const float A = FMath::Clamp(Age / 0.25f, 0.0f, 1.0f) * FMath::Clamp((3.2f - Age) / 0.5f, 0.0f, 1.0f);
				// in the subtitle's place, or just above a line that is up
				const float DirY = Director->Line.IsEmpty() ? (bBars ? 0.875f : 0.83f) : (bBars ? 0.82f : 0.775f);
				TypeAt(Director->Direction, W * 0.5f, H * DirY, 30.0f * Sub, FLinearColor(0.93f, 0.91f, 0.86f, 0.85f * A), TEXT("TypedItalic"), 0, 0);
			}
		}
		if (!Director->Prompt.IsEmpty() && Director->PromptHold01 > 0.0f)
		{
			// idea 81: the match's hold, a line filling under the prompt
			const float LineW = 260.0f * S;
			DrawRect(FLinearColor(0.93f, 0.91f, 0.86f, 0.25f), W * 0.5f - LineW * 0.5f, H * (bBars ? 0.975f : 0.955f), LineW, FMath::Max(1.0f, 2.0f * S));
			DrawRect(FLinearColor(0.85f, 0.2f, 0.16f, 0.95f), W * 0.5f - LineW * 0.5f, H * (bBars ? 0.975f : 0.955f), LineW * Director->PromptHold01, FMath::Max(1.0f, 2.0f * S));
		}
		if (!Director->StruckPrompt.IsEmpty() && FPlatformTime::Seconds() - Director->StruckAt < 0.7)
		{
			// idea 78: the exhibit fired without him: his prompt, struck through, then gone
			FString Key, Verb;
			Director->StruckPrompt.Split(TEXT(" "), &Key, &Verb);
			Key.ReplaceInline(TEXT("LMB"), TEXT("LEFT MOUSE"));
			const FString Note = Key.ToUpper() + TEXT(" \u2014 ") + Verb.TrimStartAndEnd().ToUpper();
			const float Age = static_cast<float>(FPlatformTime::Seconds() - Director->StruckAt);
			const float Y = H * (bBars ? 0.93f : 0.91f);
			const float Wd = Pencil(Note, W * 0.5f, Y, 30.0f, FLinearColor(0.93f, 0.91f, 0.86f, 1.0f - Age / 0.7f), 0, 1.0f, 82);
			DrawRect(FLinearColor(0.85f, 0.2f, 0.16f, 1.0f - Age / 0.7f), W * 0.5f - Wd * 0.5f, Y + 18.0f * S, Wd * FMath::Clamp(Age / 0.15f, 0.0f, 1.0f), FMath::Max(1.0f, 2.5f * S));
		}
		if (!Director->Line.IsEmpty())
		{
			Subtitle(Director->Speaker, Director->Line, Director->SpeakerActor(), W, H, 40.0f * Sub, H * (bBars ? 0.875f : 0.83f));   // one place, whatever else is up (his note: the F prompt moved the words)   // in the lower bar when there is one
		}
		if (!Director->Prompt.IsEmpty())
		{
			const float Pulse = 0.55f + 0.45f * FMath::Abs(FMath::Sin(static_cast<float>(RealNow) * 3.0f));
			static FString AskedSeen;
			static double AskedAt = 0.0;
			if (Director->Prompt != AskedSeen)
			{
				AskedSeen = Director->Prompt;
				AskedAt = RealNow;
			}
			const float Nag = Director->PromptHold01 > 0.0f ? 0.0f : ACNagFor(static_cast<float>(RealNow - AskedAt));
			const float Grow = 1.0f + ACNagSize() * Nag;
			// The first word is the key; anything after it says what the key does here.
			FString Key, Verb;
			if (!Director->Prompt.Split(TEXT(" "), &Key, &Verb))
			{
				Key = Director->Prompt;
			}
			// the pencilled style of the key row (his note: "I still hate the way our buttons look"), below the words
			if (IConsoleManager::Get().FindConsoleVariable(TEXT("ac.Workprint"))->GetInt() != 0)
			{
				// the pencil's note for what he can do here: written on as it appears, boiling while it waits
				static FString PromptSeen;
				static double PromptAt = 0.0;
				if (Director->Prompt != PromptSeen)
				{
					PromptSeen = Director->Prompt;
					PromptAt = FPlatformTime::Seconds();
				}
				FString Button = Key.ToUpper();
				Button.ReplaceInline(TEXT("LMB"), TEXT("LEFT MOUSE"));   // his wife did not know LMB meant the left mouse button
				Button.ReplaceInline(TEXT("RMB"), TEXT("RIGHT MOUSE"));
				const FString Note = Button + TEXT(" \u2014 ") + Verb.TrimStartAndEnd().ToUpper();
				Pencil(Note, W * 0.5f, H * (bBars ? 0.93f : 0.91f) - 14.0f * S * Nag, 30.0f * Grow, FMath::Lerp(FLinearColor(0.93f, 0.91f, 0.86f, 1.0f), FLinearColor(1.0f, 0.32f, 0.22f, 1.0f), 0.7f * Nag), 0, static_cast<float>(FPlatformTime::Seconds() - PromptAt) / (0.045f * Note.Len()), 82);
			}
			else
			{
				TypeAt(Key.ToLower() + TEXT("  ") + Verb.TrimStartAndEnd(), W * 0.5f, H * (bBars ? 0.94f : 0.92f) - 14.0f * S * Nag, 24.0f * Grow, FMath::Lerp(FLinearColor(0.95f, 0.93f, 0.88f, 0.55f + 0.4f * Pulse), FLinearColor(1.0f, 0.32f, 0.22f, 1.0f), 0.7f * Nag), TEXT("TypedItalic"), 60, 0);
			}
		}
		if (!Director->Credit.IsEmpty())
		{
			float Px = 22.0f;
			while (Px > 12.0f && TypeAt(Director->Credit, 0, 0, Px, Paper, TEXT("Typed"), 0, 0, false) > W * 0.86f)
			{
				Px -= 1.0f;
			}
			Type(Director->Credit, W * 0.5f, H * 0.60f, Px, Faded(Paper, 0.8f), TEXT("Typed"), 0);
		}
		if (Director->bReport)
		{
			DrawReport(W, H, S, Director);
		}
		if (Director->Controls.Num() > 0 && RealNow < Director->ControlsUntil)
		{
			// the controls card: in from the left, held, out (his wife's play, Nov 16)
			const float Left = static_cast<float>(Director->ControlsUntil - RealNow);
			const float Shown = 10.0f - Left;
			const float A = FMath::Clamp(FMath::Min(Shown / 0.4f, Left / 0.8f), 0.0f, 1.0f);
			const float X = W * 0.045f;
			const float Row = 40.0f * S;
			const float Top = H * 0.30f;
			DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.62f * A), X - 22.0f * S, Top - 58.0f * S, 640.0f * S, Row * Director->Controls.Num() + 78.0f * S);
			TypeAt(TEXT("CONTROLS"), X, Top - 44.0f * S, 22.0f, FLinearColor(0.95f, 0.2f, 0.12f, A), TEXT("TypedBold"), 200, -1);
			for (int32 I = 0; I < Director->Controls.Num(); ++I)
			{
				FString Key, What;
				Director->Controls[I].Split(TEXT("|"), &Key, &What);
				TypeAt(Key, X, Top + I * Row, 22.0f, FLinearColor(0.97f, 0.95f, 0.9f, A), TEXT("TypedBold"), 60, -1);
				TypeAt(What, X + 190.0f * S, Top + I * Row, 19.0f, FLinearColor(0.9f, 0.88f, 0.83f, 0.92f * A), TEXT("Typed"), 0, -1);
			}
		}
		if (!Director->Hint.IsEmpty() && bHints && IConsoleManager::Get().FindConsoleVariable(TEXT("ac.Workprint"))->GetInt() == 0)
		{
			Keys(Director->Hint, W * 0.5f, H * 0.945f, 21.0f, Faded(Paper, 0.95f));
		}
		{
			DrawWorkprint(W, H, S, Player, Director, bFilm, bInCut);   // the pencil's notes, the parry's cut, the handover (ac.Workprint)
		}
		if (!Director->Tip.IsEmpty() && bHints)
		{
			if (IConsoleManager::Get().FindConsoleVariable(TEXT("ac.Workprint"))->GetInt() != 0)
			{
				// the director's note to him, pencilled on as it comes (the Workprint: no text stands stiff)
				static FString TipSeen;
				static double TipAt = 0.0;
				if (Director->Tip != TipSeen)
				{
					TipSeen = Director->Tip;
					TipAt = FPlatformTime::Seconds();
				}
				Pencil(Director->Tip, W * 0.5f, H * 0.888f, 26.0f, FLinearColor(0.965f, 0.949f, 0.902f, 0.9f), 0, static_cast<float>(FPlatformTime::Seconds() - TipAt) / (0.03f * Director->Tip.Len()), 81);
			}
			else
			{
				Type(Director->Tip, W * 0.5f, H * 0.902f, 24.0f, Faded(Paper, 0.92f), TEXT("TypedItalic"));
			}
		}
		if (Director->CountShown >= 0)
		{
			// The fourth count, counted. Top right, large, where a film's timecode would sit.
			const FString Count = FString::Printf(TEXT("%03d / %d"), Director->CountShown, AACDirector::CountFour);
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
			// Paper and ink: the film held is a recess, and its three choices are lines typed on a slip.
			DrawRect(FLinearColor(0, 0, 0, 0.66f), 0, 0, W, H);
			const FLinearColor Sheet(0.80f, 0.76f, 0.66f, 1.0f);
			const FLinearColor Ink(0.05f, 0.04f, 0.04f, 1.0f);
			const FLinearColor RedInk(0.62f, 0.08f, 0.07f, 1.0f);
			const float SlipW = 470.0f * S, SlipTop = H * 0.315f, SlipH = H * 0.475f;
			const float SlipLeft = W * 0.5f - 150.0f * S;
			for (int32 Step = 0; Step < 6; ++Step)
			{
				DrawRect(FLinearColor(0, 0, 0, 0.28f * (1.0f - Step / 6.0f)), SlipLeft + 8.0f * S + Step * 2.0f * S, SlipTop + 8.0f * S + Step * 2.0f * S, SlipW, SlipH);
			}
			DrawRect(Sheet, SlipLeft, SlipTop, SlipW, SlipH);
			const float Column = W * 0.5f - 110.0f * S;
			TypeAt(TEXT("the court is in recess"), Column, H * 0.345f, 16.0f, FLinearColor(Ink.R, Ink.G, Ink.B, 0.7f), TEXT("TypedItalic"), 0, -1);
			TypeAt(TEXT("PAUSED"), Column, H * 0.368f, 62.0f, Ink, TEXT("TypedBold"), 120, -1);
			DrawRect(Ink, Column, H * 0.462f, SlipW - 80.0f * S, FMath::Max(1.0f, 2.0f * S));
			DrawRect(Ink, Column, H * 0.462f + 5.0f * S, SlipW - 80.0f * S, FMath::Max(1.0f, 1.0f * S));
			static const TCHAR* HeldWords[] = { TEXT("resume"), TEXT("settings"), TEXT("main menu"), TEXT("quit to desktop") };
			static float SlipRule = 0.0f;
			SlipRule = FMath::FInterpTo(SlipRule, static_cast<float>(MenuChoice), static_cast<float>(FApp::GetDeltaTime()), 16.0f);
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const bool bHere = Index == MenuChoice;
				TypeAt(HeldWords[Index], Column, H * (0.525f + 0.055f * Index), 26.0f, bHere ? Ink : FLinearColor(Ink.R, Ink.G, Ink.B, 0.5f), bHere ? TEXT("TypedBold") : TEXT("Typed"), 0, -1);
			}
			DrawRect(RedInk, Column, H * (0.525f + 0.055f * SlipRule) + 38.0f * S, 300.0f * S, FMath::Max(2.0f, 2.5f * S));
			// idea 80: this scene's keys, as a margin note beside the slip (a judge back from his notes has forgotten them)
			if (Director && !Director->SceneKeys.IsEmpty())
			{
				TArray<FString> Parts;
				FString Keys = Director->SceneKeys;
				Keys.ReplaceInline(TEXT("LMB"), TEXT("LEFT MOUSE"));
				Keys.ReplaceInline(TEXT("RMB"), TEXT("RIGHT MOUSE"));
				Keys.ParseIntoArray(Parts, TEXT("   "), true);
				const float NoteX = SlipLeft - 28.0f * S;
				TypeAt(TEXT("in this scene"), NoteX, SlipTop + 30.0f * S, 16.0f, FLinearColor(0.93f, 0.91f, 0.86f, 0.6f), TEXT("TypedItalic"), 0, 1);
				for (int32 Row = 0; Row < Parts.Num(); ++Row)
				{
					TypeAt(Parts[Row].TrimStartAndEnd().ToUpper(), NoteX, SlipTop + (62.0f + 34.0f * Row) * S, 20.0f, FLinearColor(0.93f, 0.91f, 0.86f, 0.9f), TEXT("TypedBold"), 40, 1);
				}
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
		// Falling is a cut to black, then the slate for the next take. A held film draws on top: the slate used to
		// cover the held screen, whose menu then took every key and click unseen (his play, Nov 15: "none of the keys
		// do anything ... they worked after I pressed esc").
		const float Dead = GameMode->DeadAge();
		const APlayerController* Holder = GetOwningPlayerController();
		if (Dead >= 0.0f && !(Holder && Holder->IsPaused()))
		{
			// the Workprint: NG, the burn, the take rewritten (ac.Workprint 0: a cut to black and CUT)
			const bool bSpoiled = DrawSpoiledTake(W, H, S, Dead, Player, Director);
			if (!bSpoiled)
			{
				DrawRect(FLinearColor(0, 0, 0, FMath::Clamp(Dead / 0.12f, 0.0f, 1.0f)), 0, 0, W, H);
				if (Dead > 0.35f)
				{
					Type(TEXT("CUT"), W * 0.5f, H * 0.40f, 150.0f, Paper, TEXT("CarvedBold"), 240);
				}
			}
			if (GameMode->IsAwaitingChoice() && !bSpoiled)
			{
				const float Fade = FMath::Clamp((Dead - (bSpoiled ? 2.6f : 1.5f)) / 0.3f, 0.0f, 1.0f);
				const FLinearColor Ink(Paper.R, Paper.G, Paper.B, Fade);
				Type(TEXT("CLICK   another take"), W * 0.5f, H * 0.60f, 30.0f, Ink, TEXT("TypedBold"), 200);
				Type(TEXT("B   the scene from the top"), W * 0.5f, H * 0.65f, 26.0f, Ink, TEXT("Typed"), 160);
				Type(TEXT("Q   back to the title"), W * 0.5f, H * 0.70f, 26.0f, Ink, TEXT("Typed"), 160);
				if (GameMode->CanPrint())
				{
					if (bSpoiled)
					{
						Pencil(TEXT("P - PRINT IT"), W * 0.5f, H * 0.75f, 30.0f, FLinearColor(0.85f, 0.2f, 0.16f, Fade), 0, (Dead - 2.6f) / 0.5f, 75);   // the print is the director's call: his pencil
					}
					else
					{
						Type(TEXT("P   print it and move on"), W * 0.5f, H * 0.75f, 26.0f, FLinearColor(0.85f, 0.2f, 0.16f, Fade), TEXT("TypedBold"), 160);
					}
				}
			}
		}
		else if (Director && FPlatformTime::Seconds() - Director->SlateAt < 1.45)
		{
			DrawSlate(W, H, S, static_cast<float>(FPlatformTime::Seconds() - Director->SlateAt), Director);
		}
	}

	// A menu owns the mouse and the keys while it is up (ACMenuSurface): the pointer chooses, a click takes, the
	// arrows and the pad steer, Enter takes, Escape goes back. No letter is bound to a choice.
	if (APlayerController* Hands = GetOwningPlayerController())
	{
		const bool bTitleMenu = Director && Director->bMenu && !Director->bMenuClosing && !Hands->IsPaused();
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
				const int32 Count = bTitleMenu ? 3 : 4;
				MenuChoice = FMath::Clamp(MenuChoice, 0, Count - 1);
				int32 Act = -1;
				if (bPoint && bMoved)
				{
					const int32 Over = HeldLineAt(Point, Top, Count);
					if (Over >= 0 && Over != MenuChoice)
					{
						MenuChoice = Over;
						bMenuKeyed = false;   // chosen by the pointer: silent
					}
				}
				while (Input.TakeClick())
				{
					const int32 Over = bPoint ? HeldLineAt(Point, Top, Count) : -1;
					if (Over >= 0)
					{
						MenuChoice = Over;
						Act = Over;
					}
				}
				while (Input.TakeKey(Key))
				{
					if (Key == EACMenuKey::Up || Key == EACMenuKey::Left) { MenuChoice = (MenuChoice + Count - 1) % Count; bMenuKeyed = true; }
					else if (Key == EACMenuKey::Down || Key == EACMenuKey::Right) { MenuChoice = (MenuChoice + 1) % Count; bMenuKeyed = true; }
					else if (Key == EACMenuKey::Accept) { Act = MenuChoice; }
					// (idea 68's "C continues" went with its line, his play of Nov 15 evening)
					else if (Key == EACMenuKey::Back && bHeld) { Act = 0; }   // Escape lets go of a held film
				}
				AACPlayerController* Mine = Cast<AACPlayerController>(Hands);
				if (PendingAct >= 0)
				{
					// A stamp is coming down on a sheet: nothing else is heard until it has landed and been seen.
					if (!bTitleMenu || RealNow - PendingStamp > (PendingAct == 0 ? 0.60 : 0.55))
					{
						const int32 Do = PendingAct;
						StampedAct = PendingAct;
						StampedAt = PendingStamp;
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

	// Someone fighting him and out of the picture (his notes 6 and 10, Nov 14: two against one with a close camera):
	// a mark toward them, brighter as they wind up. Never over black, a cut or the menu (a review saw it stay on the
	// black death screen).
	static TAutoConsoleVariable<int32> CVarACFoeMarker(TEXT("ac.FoeMarker"), 1,
		TEXT("1: a solid arrowhead on a ring round the middle of the picture, toward a foe out of it (Nov 15: the chevron at the edge read as a stray \"L\" beside the keys). 0: the chevron at the picture's edge."));
	const bool bPictureShown = !bBars && !(Director && (Director->Black > 0.02f || Director->bMenu));
	if (Player && !bFilm && bPictureShown && !Player->IsDead() && Player->GetAgency() == EACAgency::Fight)
	{
		for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
		{
			const AACEnemy* Foe = *It;
			if (Foe->IsDormant() || Foe->IsDown() || Foe->IsSpent() || IsOnScreen(Foe)
				|| FVector::Dist(Foe->GetActorLocation(), Player->GetActorLocation()) > 1500.0f)   // in this room, not across the map
			{
				continue;
			}
			const FVector Chest = Foe->GetActorLocation() + FVector(0, 0, 40.0f);
			FVector At = Canvas->Project(Chest);
			FVector2D Dir(At.X - W * 0.5f, At.Y - H * 0.5f);
			if (At.Z <= 0.0f)
			{
				Dir = -Dir;   // behind the camera: the projection mirrors
			}
			if (Dir.IsNearlyZero())
			{
				Dir = FVector2D(1.0f, 0.0f);
			}
			Dir.Normalize();
			const float Rx = W * 0.5f - 46.0f * S, Ry = H * 0.5f - 46.0f * S;
			const float Scale = FMath::Min(Rx / FMath::Max(FMath::Abs(Dir.X), 0.001f), Ry / FMath::Max(FMath::Abs(Dir.Y), 0.001f));
			const FVector2D Pin(W * 0.5f + Dir.X * Scale, H * 0.5f + Dir.Y * Scale);
			const float Warn = Foe->IsTelling() ? 1.0f : 0.55f;
			const FLinearColor Mark(0.95f, Foe->IsTelling() ? 0.35f : 0.9f, Foe->IsTelling() ? 0.25f : 0.85f, 0.85f * Warn + 0.15f);
			const FVector2D Side(-Dir.Y, Dir.X);
			if (CVarACFoeMarker.GetValueOnGameThread() != 0)
			{
				// A solid, notched arrowhead on a ring round the middle, pointing out toward them: where the eye is in a
				// fight, never in a corner beside the keys, and no letter (his note: the open chevron at the bottom left,
				// pointing down and aside, was a stray "L" before the key row). Still; a little larger as they wind up.
				const float Ring = 0.34f * H, Long = (Foe->IsTelling() ? 26.0f : 21.0f) * S, Half = Long * 0.62f;
				const FVector2D Tip = FVector2D(W * 0.5f, H * 0.5f) + Dir * (Ring + Long);
				const FVector2D Wing = Tip - Dir * Long, Notch = Tip - Dir * (Long * 0.62f);
				const FVector2D Off(1.5f * S, 1.5f * S);
				Quad(Tip + Off, Wing + Side * Half + Off, Notch + Off, Wing - Side * Half + Off, FLinearColor(0.0f, 0.0f, 0.0f, Mark.A * 0.6f));
				Quad(Tip, Wing + Side * Half, Notch, Wing - Side * Half, Mark);
				continue;
			}
			// ac.FoeMarker 0, the first mark: a chevron at the edge, two short strokes meeting at the point nearest them
			const float L = 13.0f * S;
			for (int32 Arm = -1; Arm <= 1; Arm += 2)
			{
				FCanvasLineItem Stroke(Pin, Pin - Dir * L + Side * (L * 0.7f * Arm));
				Stroke.LineThickness = 3.0f * S;
				Stroke.SetColor(Mark);
				Canvas->DrawItem(Stroke);
			}
		}
	}

	// An exhibit (his note 14): the pistol is up and the crosshair on the one in the dock's story.
	if (Player && Player->bForceAim && Director && !Director->bMenu && !Director->OwnsCamera())   // not over a film camera's shot (his note 9)
	{
		const float Cx = W * 0.5f, Cy = H * 0.5f, Gap = 6.0f * S, Len = 9.0f * S, Th = 2.0f * S;
		const FLinearColor Ink(1.0f, 0.97f, 0.9f, 0.95f), Edge(0, 0, 0, 0.65f);
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const float X = Side == 0 ? Cx - Gap - Len : (Side == 1 ? Cx + Gap : Cx - Th * 0.5f);
			const float Y = Side == 2 ? Cy - Gap - Len : (Side == 3 ? Cy + Gap : Cy - Th * 0.5f);
			const float BW = Side < 2 ? Len : Th, BH = Side < 2 ? Th : Len;
			DrawRect(Edge, X - S, Y - S, BW + 2.0f * S, BH + 2.0f * S);
			DrawRect(Ink, X, Y, BW, BH);
		}
	}

	// Where to go (his note 22, Nov 13 night: the bedroom door, shut, with a small hint): a small mark over it and its
	// word, held inside the picture's edge when it is off to one side, gone once it is reached.
	if (Director && !Director->GoalLabel.IsEmpty() && !Director->bMenu)
	{
		FVector At = Canvas->Project(Director->GoalMarker);
		const bool bBehind = At.Z <= 0.0f;
		const float Margin = 60.0f * S;
		if (bBehind)
		{
			At.X = W - At.X;
			At.Y = H * 0.5f;
		}
		const float X = FMath::Clamp(static_cast<float>(At.X), Margin, W - Margin);
		const float Y = FMath::Clamp(static_cast<float>(At.Y), Margin, H * 0.72f);
		const float Pulse = 0.65f + 0.35f * FMath::Sin(static_cast<float>(FPlatformTime::Seconds()) * 2.4f);
		const float Size = 7.0f * S;
		DrawRect(FLinearColor(0, 0, 0, 0.35f), X - Size - 1.5f * S, Y - Size - 1.5f * S, 2.0f * Size + 3.0f * S, 2.0f * Size + 3.0f * S);
		DrawRect(FLinearColor(0.97f, 0.95f, 0.9f, 0.85f * Pulse), X - Size * 0.5f, Y - Size * 0.5f, Size, Size);
		Type(Director->GoalLabel, X, Y + 12.0f * S, 22.0f, FLinearColor(0.97f, 0.97f, 0.95f, 0.85f), TEXT("Sub"));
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
	// The settings are an order of the court: one typed sheet on the left, and behind it the film where it was left.
	// Everything on the sheet is ink; the chosen line is ruled in red; an edit waits, marked in red, for the one APPLY at
	// the foot of the sheet (his play, Nov 15 ~22:00: one apply for everything, larger type, a plain line for each setting).
	FACMenu& Menu = FACMenu::Get();
	FACSettings& Settings = FACSettings::Get();
	Menu.Frame(FApp::GetDeltaTime());
	Menu.PreviewTick();
	Menu.Hits.Reset();
	const double RealNow = FPlatformTime::Seconds();
	const float Tick = static_cast<float>(FApp::GetDeltaTime());
	const FLinearColor Sheet(0.80f, 0.76f, 0.66f, 1.0f);
	const FLinearColor Ink(0.05f, 0.04f, 0.04f, 1.0f);
	const FLinearColor RedInk(0.62f, 0.08f, 0.07f, 1.0f);
	auto Faded = [](const FLinearColor& Color, float Alpha) { return FLinearColor(Color.R, Color.G, Color.B, Color.A * Alpha); };
	auto Box = [this](const FLinearColor& Color, float BX, float BY, float BW, float BH, float Line)
	{
		DrawRect(Color, BX, BY, BW, Line);
		DrawRect(Color, BX, BY + BH - Line, BW, Line);
		DrawRect(Color, BX, BY, Line, BH);
		DrawRect(Color, BX + BW - Line, BY, Line, BH);
	};

	// The sheet slides in from the left when the settings open.
	static double OpenedAt = 0.0, LastDrawn = 0.0;
	if (RealNow - LastDrawn > 0.25)
	{
		OpenedAt = RealNow;
	}
	LastDrawn = RealNow;
	const float In = FMath::Clamp(static_cast<float>(RealNow - OpenedAt) / 0.28f, 0.0f, 1.0f);
	const float Ease = 1.0f - FMath::Square(1.0f - In);
	// Half the picture, never narrower than its longest lines need at the larger type (all sizes are on a 1080 line
	// picture and scale with the height, so 1280x720, 1920x1080 and 2560x1440 lay out alike).
	const float Panel = FMath::Min(W - 40.0f * S, FMath::Max(W * 0.5f, 980.0f * S));
	const float Ox = -(1.0f - Ease) * Panel;
	const float X0 = 40.0f * S + Ox, X1 = Panel + Ox, Y0 = 24.0f * S, Y1 = H - 24.0f * S;
	auto Hit = [&Menu](float HX0, float HY0, float HX1, float HY1, int32 Kind, int32 Index)
	{
		FACMenu::FHit Entry;
		Entry.Box = FBox2D(FVector2D(HX0, HY0), FVector2D(HX1, HY1));
		Entry.Kind = Kind;
		Entry.Index = Index;
		Menu.Hits.Add(Entry);
	};

	// shadow under the sheet, then the sheet, its red margin, its punch holes
	for (int32 Step = 0; Step < 8; ++Step)
	{
		DrawRect(FLinearColor(0, 0, 0, 0.30f * (1.0f - Step / 8.0f)), X1 + Step * 3.0f * S, Y0 + 10.0f * S, 3.0f * S, Y1 - Y0);
		DrawRect(FLinearColor(0, 0, 0, 0.30f * (1.0f - Step / 8.0f)), X0 + 10.0f * S, Y1 + Step * 3.0f * S, X1 - X0, 3.0f * S);
	}
	DrawRect(Sheet, X0, Y0, X1 - X0, Y1 - Y0);
	const float Margin = X0 + 58.0f * S;
	DrawRect(Faded(RedInk, 0.55f), Margin, Y0, FMath::Max(1.0f, 1.5f * S), Y1 - Y0);
	for (float Hole : { 0.18f, 0.5f, 0.82f })
	{
		DrawRect(FLinearColor(0.02f, 0.02f, 0.02f, 0.9f), X0 + 22.0f * S, FMath::Lerp(Y0, Y1, Hole) - 7.0f * S, 14.0f * S, 14.0f * S);
	}
	const float Left = Margin + 24.0f * S;
	const float Right = X1 - 36.0f * S;

	// head of the form
	TypeAt(TEXT("order of the court, in the matter of picture, sound and controls"), Left, Y0 + 20.0f * S, 17.0f, Faded(Ink, 0.7f), TEXT("TypedItalic"), 0, -1);
	TypeAt(TEXT("SETTINGS"), Left, Y0 + 44.0f * S, 44.0f, Ink, TEXT("TypedBold"), 60, -1);
	DrawRect(Ink, Left, Y0 + 104.0f * S, Right - Left, FMath::Max(1.0f, 2.0f * S));
	DrawRect(Ink, Left, Y0 + 109.0f * S, Right - Left, FMath::Max(1.0f, 1.0f * S));
	const FString ModeText = Settings.bSimple ? TEXT("basic  (show all)") : TEXT("all settings  (show basic)");
	const float ModeWidth = TypeAt(ModeText, Right, Y0 + 66.0f * S, 18.0f, RedInk, TEXT("TypedBold"), 40, 1);
	Hit(Right - ModeWidth - 10.0f * S, Y0 + 56.0f * S, Right + 6.0f * S, Y0 + 96.0f * S, 5, 0);

	// pages: the sections of the order; a page with an edit waiting carries a red mark
	float X = Left;
	const float TabY = Y0 + 122.0f * S;
	for (int32 Index = 0; Index < Settings.Pages().Num(); ++Index)
	{
		const bool bHere = Index == Menu.Page;
		const float Width = TypeAt(Settings.Pages()[Index].ToLower(), X, TabY, 22.0f, bHere ? Ink : Faded(Ink, 0.5f), bHere ? TEXT("TypedBold") : TEXT("Typed"), 0, -1);
		if (bHere)
		{
			DrawRect(RedInk, X, TabY + 31.0f * S, Width, FMath::Max(2.0f, 3.0f * S));
		}
		bool bWaiting = false;
		for (const FACSetting& Setting : Settings.All())
		{
			bWaiting = bWaiting || (Setting.Page == Index && Settings.IsPending(Setting.Id));
		}
		if (bWaiting)
		{
			DrawRect(RedInk, X + Width + 3.0f * S, TabY + 2.0f * S, 6.0f * S, 6.0f * S);
		}
		Hit(X - 6.0f * S, TabY - 6.0f * S, X + Width + 10.0f * S, TabY + 38.0f * S, 1, Index);
		X += Width + 24.0f * S;
	}

	// the foot of the sheet: the clerk's note on the chosen line, then the one APPLY
	const float FootTop = Y1 - 104.0f * S;
	const float NoteTop = FootTop - 118.0f * S;

	// lines: a label, its plain line under it, its value at the right
	const TArray<FACSetting*> Rows = Menu.Rows();
	Menu.Row = FMath::Clamp(Menu.Row, 0, FMath::Max(Rows.Num() - 1, 0));
	const float Top = Y0 + 180.0f * S;
	const float RowHeight = 66.0f * S;
	const int32 Fit = FMath::Max(1, FMath::FloorToInt((NoteTop - 10.0f * S - Top) / RowHeight));
	const int32 First = FMath::Clamp(Menu.Row - Fit + 2, 0, FMath::Max(Rows.Num() - Fit, 0));
	const float LabelPxFull = 27.0f, ShortPx = 17.0f, ValuePx = 27.0f, SmallPx = 18.0f;
	// The red rule under the chosen line travels to it.
	static float RuleY = 0.0f;
	const float RuleWant = Top + (Menu.Row - First) * RowHeight + RowHeight - 7.0f * S;
	RuleY = In < 1.0f ? RuleWant : FMath::FInterpTo(RuleY, RuleWant, Tick, 18.0f);
	DrawRect(RedInk, Left, RuleY, Right - Left, FMath::Max(2.0f, 3.0f * S));
	for (int32 Index = First; Index < Rows.Num() && Index < First + Fit; ++Index)
	{
		const FACSetting& Setting = *Rows[Index];
		const float Y = Top + (Index - First) * RowHeight;
		const bool bHere = Index == Menu.Row;
		const FString Reason = Setting.Blocked ? Setting.Blocked() : FString();
		const bool bOff = !Reason.IsEmpty();
		const bool bWaiting = Settings.IsPending(Setting.Id);
		const FLinearColor Pen = bOff ? Faded(Ink, 0.38f) : (bHere ? Ink : Faded(Ink, 0.72f));
		// faint ruled line of the form; an edit waiting has a red bar in the margin
		DrawRect(Faded(Ink, 0.12f), Left, Y + RowHeight - 6.0f * S, Right - Left, FMath::Max(1.0f, 1.0f * S));
		if (bWaiting)
		{
			DrawRect(RedInk, Margin + 8.0f * S, Y + 4.0f * S, 5.0f * S, RowHeight - 16.0f * S);
		}
		Hit(X0, Y, X1, Y + RowHeight, 0, Index);
		const float ValueAt = FACSettings::Get().Shown(Setting.Id);
		const FString Value = Setting.ShownAt(ValueAt);
		// the label never runs into its value: measured against what the value needs, and set smaller if it must
		float ValueRoom = 0.0f;
		if (bOff)
		{
			ValueRoom = TypeAt(Reason, 0, 0, SmallPx, Pen, TEXT("TypedItalic"), 0, -1, false);
		}
		else if (Setting.Kind == EACSettingKind::Info)
		{
			ValueRoom = TypeAt(Setting.Choices.Num() > 0 ? Setting.Choices[0] : FString(), 0, 0, 19.0f, Pen, TEXT("Typed"), 0, -1, false);
		}
		else if (Setting.Kind == EACSettingKind::Action)
		{
			ValueRoom = 160.0f * S;
		}
		else if (Setting.Kind == EACSettingKind::Slider)
		{
			ValueRoom = 320.0f * S;
		}
		else
		{
			ValueRoom = TypeAt(Value, 0, 0, ValuePx, Pen, TEXT("TypedBold"), 0, -1, false) + 70.0f * S;
		}
		const TCHAR* LabelFace = bHere ? TEXT("TypedBold") : TEXT("Typed");
		const float LabelWidth = TypeAt(Setting.Label, 0, 0, LabelPxFull, Pen, LabelFace, 0, -1, false);
		const float LabelRoom = Right - Left - ValueRoom - 24.0f * S;
		const float LabelPx = LabelWidth > LabelRoom && LabelWidth > 0.0f ? FMath::Max(15.0f, LabelPxFull * LabelRoom / LabelWidth) : LabelPxFull;
		TypeAt(Setting.Label, Left, Y + 4.0f * S + (LabelPxFull - LabelPx) * 0.6f * S, LabelPx, Pen, LabelFace, 0, -1);
		if (!Setting.Short.IsEmpty())
		{
			TypeAt(Setting.Short, Left, Y + 38.0f * S, ShortPx, Faded(Ink, bOff ? 0.35f : 0.62f), TEXT("TypedItalic"), 0, -1);
		}
		if (bOff)
		{
			TypeAt(Reason, Right, Y + 9.0f * S, SmallPx, Faded(Ink, 0.6f), TEXT("TypedItalic"), 0, 1);
			continue;
		}
		const FLinearColor ValuePen = bWaiting ? RedInk : Pen;
		switch (Setting.Kind)
		{
		case EACSettingKind::Info:
			TypeAt(Setting.Choices.Num() > 0 ? Setting.Choices[0] : FString(), Right, Y + 8.0f * S, 19.0f, Faded(Ink, 0.7f), TEXT("Typed"), 0, 1);
			break;
		case EACSettingKind::Action:
		{
			// Not an apply: an action fills edits in, and the one APPLY makes them (his play, Nov 15 ~22:00).
			const TCHAR* Word = TEXT("FILL IN");
			const float WordWidth = TypeAt(Word, 0, 0, SmallPx, Ink, TEXT("TypedBold"), 80, -1, false);
			const float BoxW = WordWidth + 28.0f * S, BoxH = 38.0f * S, BoxL = Right - BoxW, BoxT = Y + 2.0f * S;
			const FLinearColor ActionPen = bHere ? Ink : Faded(Ink, 0.65f);
			if (bHere)
			{
				DrawRect(Faded(Ink, 0.08f), BoxL, BoxT, BoxW, BoxH);
			}
			Box(ActionPen, BoxL, BoxT, BoxW, BoxH, FMath::Max(1.0f, 1.5f * S));
			TypeAt(Word, Right - 14.0f * S, BoxT + 8.0f * S, SmallPx, ActionPen, TEXT("TypedBold"), 80, 1);
			Hit(BoxL - 10.0f * S, Y, Right, Y + RowHeight, 3, Index);
			break;
		}
		case EACSettingKind::Slider:
		{
			const float NumberWidth = 104.0f * S;
			TypeAt(Value, Right, Y + 4.0f * S, ValuePx, ValuePen, TEXT("TypedBold"), 0, 1);
			const float BarRight = Right - NumberWidth;
			const float BarWidth = 190.0f * S;
			const float At = (ValueAt - Setting.Min) / FMath::Max(Setting.Max - Setting.Min, 0.001f);
			DrawRect(Faded(Ink, 0.3f), BarRight - BarWidth, Y + 21.0f * S, BarWidth, FMath::Max(1.0f, 2.0f * S));
			DrawRect(bWaiting ? RedInk : Pen, BarRight - BarWidth, Y + 20.0f * S, BarWidth * At, FMath::Max(2.0f, 4.0f * S));
			DrawRect(bHere || bWaiting ? RedInk : Pen, BarRight - BarWidth + BarWidth * At - 3.0f * S, Y + 9.0f * S, 6.0f * S, 26.0f * S);
			Hit(BarRight - BarWidth - 30.0f * S, Y, BarRight - BarWidth * 0.5f, Y + RowHeight, 2, Index);
			Hit(BarRight - BarWidth * 0.5f, Y, Right, Y + RowHeight, 3, Index);
			break;
		}
		default:
		{
			const float Arrow = 30.0f * S;
			const float Width = TypeAt(Value, Right - Arrow, Y + 4.0f * S, ValuePx, ValuePen, TEXT("TypedBold"), 0, 1);
			const FLinearColor ArrowPen = bHere ? RedInk : Faded(Ink, 0.3f);
			TypeAt(TEXT(">"), Right, Y + 4.0f * S, ValuePx, ArrowPen, TEXT("TypedBold"), 0, 1);
			TypeAt(TEXT("<"), Right - Arrow - Width - 14.0f * S, Y + 4.0f * S, ValuePx, ArrowPen, TEXT("TypedBold"), 0, 1);
			Hit(Right - Arrow - Width - 60.0f * S, Y, Right - Arrow - Width * 0.5f, Y + RowHeight, 2, Index);
			Hit(Right - Arrow - Width * 0.5f, Y, Right + 20.0f * S, Y + RowHeight, 3, Index);
			break;
		}
		}
	}
	if (Rows.Num() > Fit)
	{
		TypeAt(FString::Printf(TEXT("line %d of %d  (wheel or arrows for more)"), Menu.Row + 1, Rows.Num()), Right, NoteTop - 8.0f * S, 15.0f, Faded(Ink, 0.55f), TEXT("Typed"), 0, 1);
	}

	// the clerk's note: what the chosen line does, at length; or, when leaving with edits waiting, the question
	DrawRect(Faded(Ink, 0.5f), Left, NoteTop + 14.0f * S, Right - Left, FMath::Max(1.0f, 1.0f * S));
	if (Menu.bLeaveWarned && Settings.PendingCount() > 0)
	{
		TypeAt(FString::Printf(TEXT("%d change%s not applied."), Settings.PendingCount(), Settings.PendingCount() == 1 ? TEXT("") : TEXT("s")), Left, NoteTop + 28.0f * S, 24.0f, RedInk, TEXT("TypedBold"), 0, -1);
		TypeAt(TEXT("ENTER or APPLY keeps them.  ESC again leaves without them."), Left, NoteTop + 64.0f * S, 20.0f, RedInk, TEXT("Typed"), 0, -1);
	}
	else if (Rows.IsValidIndex(Menu.Row))
	{
		Paragraph(Rows[Menu.Row]->Help, Left, NoteTop + 26.0f * S, Right - Left, 19.0f, 26.0f * S, Faded(Ink, 0.85f), TEXT("TypedItalic"), 3);
	}

	// the one APPLY: red and filled while anything waits, an outline when nothing does
	DrawRect(Ink, Left, FootTop, Right - Left, FMath::Max(1.0f, 2.0f * S));
	const int32 Waiting = Settings.PendingCount();
	const bool bAny = Waiting > 0;
	const TCHAR* ApplyWord = TEXT("APPLY");
	const float ApplyWidth = TypeAt(ApplyWord, 0, 0, 30.0f, Sheet, TEXT("TypedBold"), 160, -1, false);
	const float ApplyW = ApplyWidth + 64.0f * S, ApplyH = 58.0f * S, ApplyL = Right - ApplyW, ApplyT = FootTop + 14.0f * S;
	if (bAny)
	{
		const float Pulse = 0.85f + 0.15f * FMath::Sin(static_cast<float>(RealNow) * 4.0f);
		DrawRect(FLinearColor(0, 0, 0, 0.25f), ApplyL + 4.0f * S, ApplyT + 5.0f * S, ApplyW, ApplyH);
		DrawRect(Faded(RedInk, Pulse), ApplyL, ApplyT, ApplyW, ApplyH);
		TypeAt(ApplyWord, ApplyL + ApplyW * 0.5f, ApplyT + 12.0f * S, 30.0f, Sheet, TEXT("TypedBold"), 160, 0);
	}
	else
	{
		Box(Faded(Ink, 0.35f), ApplyL, ApplyT, ApplyW, ApplyH, FMath::Max(1.0f, 2.0f * S));
		TypeAt(ApplyWord, ApplyL + ApplyW * 0.5f, ApplyT + 12.0f * S, 30.0f, Faded(Ink, 0.35f), TEXT("TypedBold"), 160, 0);
	}
	Hit(ApplyL, ApplyT, ApplyL + ApplyW, ApplyT + ApplyH, 6, 0);
	// beside it: what waits, and a way to drop it; or what the last APPLY did
	if (bAny)
	{
		TypeAt(FString::Printf(TEXT("%d change%s waiting"), Waiting, Waiting == 1 ? TEXT("") : TEXT("s")), Left, ApplyT + 2.0f * S, 22.0f, RedInk, TEXT("TypedBold"), 0, -1);
		const float UndoWidth = TypeAt(TEXT("undo changes"), Left, ApplyT + 31.0f * S, 18.0f, Faded(Ink, 0.75f), TEXT("Typed"), 0, -1);
		DrawRect(Faded(Ink, 0.5f), Left, ApplyT + 52.0f * S, UndoWidth, FMath::Max(1.0f, 1.0f * S));
		Hit(Left - 6.0f * S, ApplyT + 26.0f * S, Left + UndoWidth + 8.0f * S, ApplyT + 58.0f * S, 7, 0);
	}
	else if (RealNow - Menu.AppliedAt < 3.0)
	{
		TypeAt(FString::Printf(TEXT("%d change%s applied and saved"), Menu.AppliedCount, Menu.AppliedCount == 1 ? TEXT("") : TEXT("s")), Left, ApplyT + 14.0f * S, 22.0f, Faded(Ink, 0.85f), TEXT("TypedBold"), 0, -1);
	}
	else
	{
		TypeAt(TEXT("changes wait here until APPLY"), Left, ApplyT + 16.0f * S, 19.0f, Faded(Ink, 0.55f), TEXT("TypedItalic"), 0, -1);
	}
	TypeAt(TEXT("arrows or click: change  .  ENTER: apply  .  Q / E: page  .  R: page defaults  .  ESC: back"), Left, Y1 - 21.0f * S, 14.0f, Faded(Ink, 0.55f), TEXT("Typed"), 0, -1);

	// the film side: what it runs at, measured (and what it ran at before the last APPLY)
	const float Edge = W - 44.0f * S;
	const float Ms = Menu.FrameMs;
	if (Ms > 0.0f)
	{
		const float RateWidth = 220.0f * S;
		DrawRect(FLinearColor(0, 0, 0, 0.35f), Edge - RateWidth + 5.0f * S, 46.0f * S, RateWidth, 112.0f * S);
		DrawRect(Sheet, Edge - RateWidth, 40.0f * S, RateWidth, 112.0f * S);
		TypeAt(FString::Printf(TEXT("%d"), FMath::RoundToInt(1000.0f / Ms)), Edge - 20.0f * S, 44.0f * S, 52.0f, Ink, TEXT("TypedBold"), 0, 1);
		TypeAt(TEXT("frames a second"), Edge - 20.0f * S, 106.0f * S, 16.0f, Faded(Ink, 0.7f), TEXT("Typed"), 0, 1);
		if (Menu.FrameMsBefore > 0.0f && RealNow - Menu.ChangedAt > 1.2)
		{
			TypeAt(FString::Printf(TEXT("was %d"), FMath::RoundToInt(1000.0f / Menu.FrameMsBefore)), Edge - 20.0f * S, 126.0f * S, 16.0f, RedInk, TEXT("TypedBold"), 0, 1);
		}
	}
	if (Settings.bCalibrationCard)
	{
		DrawCalibrationCard(Panel, W, H, S);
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
