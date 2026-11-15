// The Workprint (his yes, Nov 14 21:10: "Good ideas, go for it, just make sure there all nice and smoothly and
// creatively animted too!, no stiff text or still images UI"). Brief and timings: devlog/look/ui_theme/BRIEF.md and
// workprint.html. Three hands draw on the picture: the court types and stamps, the director's grease pencil marks
// the print, the film itself burns and splices. Nothing stands still: every mark has an entrance, an idle and an exit.
// ac.Workprint 0: the HUD as it was.

#include "ACHUD.h"
#include "ACDirector.h"
#include "ACGameMode.h"
#include "ACPlayer.h"
#include "ACSoundBank.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarACWorkprintShow(TEXT("ac.WorkprintShow"), 0,
	TEXT("Test: 1 shows the exact parry's cut, 2 a missed parry's stroke, once, then sets itself back to 0 (a parry is never exact under the test hand)."));
static TAutoConsoleVariable<int32> CVarACWorkprint(TEXT("ac.Workprint"), 1,
	TEXT("1: the Workprint HUD (grease-pencil notes, the parry's cut, a spoiled take burns, the court's stamp crossed out); 0: the HUD as it was."));
static TAutoConsoleVariable<int32> CVarACFilmBurn(TEXT("ac.FilmBurn"), 0,
	TEXT("1: a fall and a lost frame of the strip burn open as flame (before Nov 15). 0: his play, Nov 15 (\"that explosion on my health bar looks very bad\", \"a sad looking explosion across the whole screen\"): the fallen frame goes down to black under its NG, and a lost frame flashes and dims out."));
static TAutoConsoleVariable<int32> CVarACParryMarks(TEXT("ac.ParryMarks"), 0,
	TEXT("1: an exact parry is struck through with a pencil cut and a splice, a missed one with a short red stroke (before Nov 15). 0: his play, Nov 15 (\"a big straight line got drawn\", \"a red line ... like a long flat rectangle out of nowhere\"): no marks; a parry is told by its sound, its sparks and the lens."));

namespace
{
	// His word, Nov 14 night: the yellow marker and its face were "not as official and serious as the vibe". The director's
	// marks are the paper's white; the court's, and a correction, are red.
	const FLinearColor Wax(0.93f, 0.91f, 0.86f, 1.0f);
	const FLinearColor WaxWhite(0.93f, 0.91f, 0.86f, 1.0f);
	const FLinearColor CourtRed(0.78f, 0.10f, 0.09f, 1.0f);

	FLinearColor Alpha(const FLinearColor& C, float A) { return FLinearColor(C.R, C.G, C.B, C.A * FMath::Clamp(A, 0.0f, 1.0f)); }
	float EaseOut(float T) { T = FMath::Clamp(T, 0.0f, 1.0f); return 1.0f - (1.0f - T) * (1.0f - T) * (1.0f - T); }
	float EaseIn(float T) { T = FMath::Clamp(T, 0.0f, 1.0f); return T * T; }
	/** The faces (his word, Nov 14 night: no felt marker): a large mark carved as the court's titles are, a note typed
	 *  in the shooting script's face. */
	const TCHAR* FaceFor(float Px) { return Px >= 56.0f ? TEXT("CarvedBold") : TEXT("TypedBold"); }
	int32 TrackFor(float Px) { return Px >= 56.0f ? 160 : 40; }
	/** Cheap repeatable noise, -1..1. */
	float Hash(int32 A, int32 B) { uint32 H = static_cast<uint32>(A * 73856093) ^ static_cast<uint32>(B * 19349663); H = (H ^ (H >> 13)) * 1274126177u; return static_cast<float>(H & 0xFFFF) / 32767.5f - 1.0f; }
	bool On() { return CVarACWorkprint.GetValueOnGameThread() != 0; }
	/** A band of a fan round Centre between two rings of radii, shaded smoothly from one colour to the other
	 *  (per-vertex colour: no stepping). After claude-ui's lane (lane/ui-v1). */
	void Band(UCanvas* Canvas, const FVector2D& Centre, const TArray<float>& Inner, const TArray<float>& Outer, const FLinearColor& InnerColor, const FLinearColor& OuterColor)
	{
		const int32 Count = Outer.Num();
		TArray<FCanvasUVTri> Tris;
		Tris.Reserve(Count * 2);
		const auto At = [&](int32 Index, float Radius)
		{
			const float Angle = 2.0f * PI * Index / Count;
			return Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
		};
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const int32 Next = (Index + 1) % Count;
			const FVector2D I0 = At(Index, Inner.Num() ? Inner[Index] : 0.0f), I1 = At(Next, Inner.Num() ? Inner[Next] : 0.0f);
			const FVector2D O0 = At(Index, Outer[Index]), O1 = At(Next, Outer[Next]);
			FCanvasUVTri One;
			One.V0_Pos = I0; One.V1_Pos = O0; One.V2_Pos = O1;
			One.V0_Color = InnerColor; One.V1_Color = OuterColor; One.V2_Color = OuterColor;
			Tris.Add(One);
			if (Inner.Num())
			{
				FCanvasUVTri Two;
				Two.V0_Pos = I0; Two.V1_Pos = O1; Two.V2_Pos = I1;
				Two.V0_Color = InnerColor; Two.V1_Color = OuterColor; Two.V2_Color = InnerColor;
				Tris.Add(Two);
			}
		}
		FCanvasTriangleItem Item(Tris, GWhiteTexture);
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Item);
	}
	/** The scene of the night a beat belongs to, as the slate numbers them (0: not a scene of the night). */
	int32 SceneOf(EACBeat Beat)
	{
		if (Beat == EACBeat::Home) { return 1; }
		if (Beat >= EACBeat::DuelOne && Beat <= EACBeat::WifeFalls) { return 2; }
		if (Beat == EACBeat::RoofDuel || Beat == EACBeat::BrotherFalls) { return 3; }
		if (Beat == EACBeat::Fire) { return 4; }
		return 0;
	}
}

float AACHUD::Pencil(const FString& Text, float X, float Y, float Px, const FLinearColor& Color, int32 Align, float Reveal, int32 Seed, float Smear)
{
	// A note on the picture: typed on a letter at a time, then perfectly still; when it is done with it slides a little
	// aside and fades in one eased movement (his word, Nov 14 night: the hand-drawn jitter was "god awful wiggling").
	if (Text.IsEmpty() || Reveal <= 0.0f)
	{
		return 0.0f;
	}
	const float S = Canvas->ClipY / 1080.0f;
	const TCHAR* Face = FaceFor(Px);
	const int32 Track = TrackFor(Px);
	const float Full = TypeAt(Text, 0, 0, Px, Color, Face, Track, -1, false);
	const float Left = Align < 0 ? X : (Align > 0 ? X - Full : X - Full * 0.5f);
	const int32 Count = FMath::Clamp(FMath::CeilToInt(Reveal * Text.Len()), 0, Text.Len());
	const float Out = FMath::SmoothStep(0.0f, 1.0f, FMath::Clamp(Smear, 0.0f, 1.0f));
	TypeAt(Text.Left(Count), Left + 24.0f * S * Out, Y, Px, Alpha(Color, 1.0f - Out), Face, Track, -1);
	return Full;
}

void AACHUD::PencilStroke(const FVector2D& A, const FVector2D& B, float Width, const FLinearColor& Color, float Draw01, int32 Seed, float Bow, float Lift01)
{
	// A grease-pencil stroke along a gentle bow (after claude-ui's lane): it wanders a little off its line, differently
	// in each boil state; pressed harder in the middle and lifted at its ends; the wax skips now and then. Draw01 lays it
	// down from A; Lift01 takes it off again from where it began.
	const float From01 = FMath::Clamp(Lift01, 0.0f, 1.0f), To01 = FMath::Clamp(Draw01, 0.0f, 1.0f);
	if (To01 <= From01 || Color.A <= 0.0f)
	{
		return;
	}
	const float S = Canvas->ClipY / 1080.0f;
	const int32 State = 0;   // still (his word: no wiggling)
	const FVector2D Dir = (B - A).GetSafeNormal();
	const FVector2D Normal(-Dir.Y, Dir.X);
	const int32 Steps = 24;
	TArray<FVector2D> Points;
	float Total = 0.0f;
	for (int32 K = 0; K <= Steps; ++K)
	{
		const float T = static_cast<float>(K) / Steps;
		const FVector2D Off = FVector2D::ZeroVector;
		Points.Add(A + (B - A) * T + Normal * (Bow * 4.0f * T * (1.0f - T)) + Off);
		if (K > 0)
		{
			Total += FVector2D::Distance(Points[K - 1], Points[K]);
		}
	}
	const float Start = Total * From01, End = Total * To01;
	float Run = 0.0f;
	for (int32 K = 0; K < Steps; ++K)
	{
		const float Length = FVector2D::Distance(Points[K], Points[K + 1]);
		const float SegStart = Run, SegEnd = Run + Length;
		Run = SegEnd;
		if (Length < KINDA_SMALL_NUMBER || SegEnd <= Start || SegStart >= End)
		{
			continue;
		}
		const float T0 = FMath::Clamp((Start - SegStart) / Length, 0.0f, 1.0f), T1 = FMath::Clamp((End - SegStart) / Length, 0.0f, 1.0f);
		const FVector2D P0 = FMath::Lerp(Points[K], Points[K + 1], T0), P1 = FMath::Lerp(Points[K], Points[K + 1], T1);
		const FVector2D Along = (Points[K + 1] - Points[K]) / Length;
		const FVector2D Side(-Along.Y, Along.X);
		const auto Half = [&](int32 At)
		{
			const float Along01 = static_cast<float>(At) / Steps;
			const float Press = 0.45f + 0.55f * FMath::Sin(FMath::Clamp(Along01, 0.02f, 0.98f) * PI);
			return 0.5f * Width * Press;
		};
		const float H0 = Half(K), H1 = Half(K + 1);
		const float Skip = 1.0f;
		const FVector2D Over = Along * (0.6f * S);
		Quad(P0 - Over + Side * H0, P1 + Over + Side * H1, P1 + Over - Side * H1, P0 - Over - Side * H0, Alpha(Color, Skip));
	}
}

void AACHUD::Burn(const FVector2D& Centre, float Radius, float A, int32 Seed)
{
	// Film held too long in the gate (after claude-ui's lane): a white heart, yellow, a narrow orange line, a thin
	// near-black charred rim, and smoke fading to clear outside it; the edge never round and never still.
	if (Radius <= 1.0f)
	{
		return;
	}
	const float S = Canvas->ClipY / 1080.0f;
	const float T = static_cast<float>(FPlatformTime::Seconds()) + Seed;
	const int32 Count = 96;
	TArray<float> Core, Hot, Glow, Char, Smoke;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Angle = 2.0f * PI * Index / Count;
		const float Wob = 0.10f * FMath::Sin(3.0f * Angle + 1.7f * T) + 0.06f * FMath::Sin(7.0f * Angle - 2.9f * T + 1.3f)
			+ 0.04f * FMath::Sin(13.0f * Angle + 4.1f * T + 0.4f) + 0.025f * FMath::Sin(29.0f * Angle - 7.0f * T);
		const float Edge = Radius * (1.0f + Wob);
		const float Lick = 1.0f + 0.5f * FMath::Max(0.0f, FMath::Sin(11.0f * Angle + 5.0f * T));
		Core.Add(FMath::Max(0.0f, Edge - 46.0f * S * Lick));
		Hot.Add(FMath::Max(0.0f, Edge - 30.0f * S * Lick));
		Glow.Add(FMath::Max(0.0f, Edge - 14.0f * S));
		Char.Add(Edge);
		Smoke.Add(Edge + 34.0f * S);
	}
	const FLinearColor White(1.0f, 0.99f, 0.95f, A), Yellow(1.0f, 0.83f, 0.42f, A), Orange(1.0f, 0.44f, 0.08f, A);
	const FLinearColor Brown(0.16f, 0.05f, 0.01f, 0.96f * A), Clear(0.05f, 0.01f, 0.0f, 0.0f);
	Band(Canvas, Centre, Char, Smoke, Brown, Clear);
	Band(Canvas, Centre, Glow, Char, Orange, Brown);
	Band(Canvas, Centre, Hot, Glow, Yellow, Orange);
	Band(Canvas, Centre, Core, Hot, White, Yellow);
	Band(Canvas, Centre, TArray<float>(), Core, White, White);
}

void AACHUD::DrawWorkprint(float W, float H, float S, const AACPlayer* Player, const AACDirector* Director, bool bFilm, bool bInCut)
{
	if (!On() || !Director)
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	const EACBeat Beat = Director->GetBeat();
	const bool bNight = Beat >= EACBeat::Home && Beat <= EACBeat::Fire;

	// ---- The title's lockup: the carved name, then a caret and "director's cut" by hand under it.
	if (Director->bMenuScene && Director->bMenu && Beat == EACBeat::Title)
	{
		const float Age = Director->MenuAge - 0.9f;
		if (Age > 0.0f)
		{
			const float CX = W * 0.5f, CY = H * 0.175f;
			Pencil(TEXT("DIRECTOR'S CUT"), CX, CY + 14.0f * S, 30.0f, Wax, 0, (Age - 0.15f) / (0.045f * 14.0f), 13);
		}
	}

	// ---- The handover. His play, Nov 15 evening: the stamped, shaken and pencil-crossed card "isn't serious enough, it
	// comes off a little goofy". The court's words come up still and exact, a double rule drawn out round them; then they
	// recede, as a record superseded, and the night is typed under them (the keys are the director's step 4).
	const float Hand = static_cast<float>(Now - Director->HandoverAt);
	if (Beat == EACBeat::CourtTurn && Hand >= 0.0f && Hand < 3.6f)
	{
		const float CX = W * 0.5f, CY = H * 0.43f;
		const float Up = EaseOut(Hand / 0.55f);
		const float Recede = 1.0f - 0.62f * EaseOut((Hand - 1.45f) / 0.9f);
		const float Out = 1.0f - EaseIn((Hand - 3.15f) / 0.4f);
		const float Scale = FMath::Lerp(1.04f, 1.0f, Up);
		TypeZoom = Scale;
		const float Px = 130.0f;
		const float TextW = TypeAt(TEXT("AS CHARGED"), 0, 0, Px, CourtRed, TEXT("CarvedBold"), 60, -1, false);
		TypeAt(TEXT("AS CHARGED"), CX, CY - Px * S * 0.66f * Scale, Px, Alpha(CourtRed, 0.92f * Up * Recede * Out), TEXT("CarvedBold"), 60, 0);
		TypeZoom = 1.0f;
		// the double rule, drawn out from the middle of each side
		const float HalfW = TextW * 0.5f + 40.0f * S, HalfH = 84.0f * S;
		const float Draw = EaseOut((Hand - 0.2f) / 0.5f);
		const FLinearColor Rim = Alpha(CourtRed, 0.8f * Recede * Out);
		for (const float Inset : { 0.0f, 12.0f * S })
		{
			const float L = CX - HalfW + Inset, R = CX + HalfW - Inset, T = CY - HalfH + Inset, B = CY + HalfH - Inset;
			const float Th = FMath::Max(2.0f, (Inset > 0.0f ? 2.0f : 4.0f) * S);
			const float Across = (R - L) * Draw, Down = (B - T) * Draw;
			DrawRect(Rim, CX - Across * 0.5f, T, Across, Th);
			DrawRect(Rim, CX - Across * 0.5f, B - Th, Across, Th);
			DrawRect(Rim, L, CY - Down * 0.5f, Th, Down);
			DrawRect(Rim, R - Th, CY - Down * 0.5f, Th, Down);
		}
		// the night, typed under it a key at a time (Courier, paper white): 1.6 s on, 0.075 s a key
		const FString Night = TEXT("THE NIGHT, UNCUT");
		const int32 Keys = FMath::Clamp(FMath::FloorToInt((Hand - 1.6f) / 0.075f) + 1, 0, Night.Len());
		if (Keys > 0)
		{
			const float NightPx = 44.0f;
			const float NightW = TypeAt(Night, 0, 0, NightPx, Wax, TEXT("TypedBold"), 220, -1, false);
			TypeAt(Night.Left(Keys), CX - NightW * 0.5f, CY + HalfH + 22.0f * S, NightPx, Alpha(Wax, 0.95f * Out), TEXT("TypedBold"), 220, -1);
		}
	}

	if (!Player)
	{
		return;
	}

	// ---- Scene and take, top right, in white pencil: drawn on as each scene starts, boiling after.
	const int32 Scene = SceneOf(Beat);
	if (bNight && !bInCut && Scene > 0)
	{
		// drawn on when the scene or its take changes (the bedroom has no slate of its own on its first take)
		static int32 MarkScene = -1, MarkTake = -1;
		static double MarkAt = 0.0;
		const int32 Take = Director->TakesOf(Scene);
		if (Scene != MarkScene || Take != MarkTake)
		{
			MarkScene = Scene;
			MarkTake = Take;
			MarkAt = FMath::Max(Now, Director->SlateAt + 1.2);
		}
		const float Since = static_cast<float>(Now - MarkAt);
		if (Since > 0.0f)
		{
			const FString Mark = FString::Printf(TEXT("SC %d   TK %d"), Scene, Take);
			Pencil(Mark, W - 44.0f * S, 58.0f * S, 26.0f, Alpha(WaxWhite, 0.85f), 1, Since / (0.045f * Mark.Len()), 31);
		}
	}

	// ---- The verb notes: each key and what it does, pencilled once and rubbed out for good once he has done it.
	{
		struct FNote { FString Key; FString Verb; };
		TArray<FNote> Notes;
		if (!Director->Hint.IsEmpty() && !bInCut && !Player->IsDead())
		{
			TArray<FString> Parts;
			FString Line = Director->Hint;
			while (Line.ReplaceInline(TEXT("    "), TEXT("   ")) > 0) {}
			Line.ParseIntoArray(Parts, TEXT("   "), true);
			for (const FString& Part : Parts)
			{
				FString Key, Verb;
				if (!Part.TrimStartAndEnd().Split(TEXT(" "), &Key, &Verb, ESearchCase::CaseSensitive, ESearchDir::FromEnd))
				{
					continue;
				}
				Key.ReplaceInline(TEXT("LMB"), TEXT("LEFT MOUSE"));
				Key.ReplaceInline(TEXT("RMB"), TEXT("RIGHT MOUSE"));
				Notes.Add({ Key.TrimStartAndEnd(), Verb.TrimStartAndEnd() });
			}
		}
		static TMap<FString, double> FirstSeen, DoneAt;
		static FRotator LastLook = FRotator::ZeroRotator;
		static float Looked = 0.0f;
		if (const AController* Hands = Player->GetController())
		{
			const FRotator Look = Hands->GetControlRotation();
			Looked += FMath::Abs(FRotator::NormalizeAxis(Look.Yaw - LastLook.Yaw)) + FMath::Abs(FRotator::NormalizeAxis(Look.Pitch - LastLook.Pitch));
			LastLook = Look;
		}
		const auto Did = [&](const FString& Verb) -> bool
		{
			if (Verb == TEXT("walk")) { return Player->GetVelocity().Size2D() > 60.0f; }
			if (Verb == TEXT("look")) { return Looked > 40.0f; }
			if (Verb == TEXT("hurry") || Verb == TEXT("dash")) { return Player->IsSprinting(); }
			if (Verb == TEXT("aim")) { return Player->IsAiming(); }
			if (Verb == TEXT("fire")) { return Player->SinceFireReal() < 0.4f; }
			if (Verb == TEXT("cut")) { return Now - Player->PrimaryRealStamp < 0.4; }
			if (Verb == TEXT("knife") || Verb == TEXT("parry")) { return Now - Player->ParryInputReal < 0.4; }
			if (Verb == TEXT("reload")) { return Player->GetReload01() > 0.0f; }
			return false;
		};
		float Total = 0.0f;
		TArray<float> Widths;
		const float Px = 24.0f;
		const float Gap = 46.0f * S;
		for (const FNote& Note : Notes)
		{
			const FString Words = Note.Key + TEXT(" \u2014 ") + Note.Verb.ToUpper();
			Widths.Add(TypeAt(Words, 0, 0, Px, Wax, FaceFor(Px), TrackFor(Px), -1, false));
			Total += Widths.Last() + (Total > 0.0f ? Gap : 0.0f);
		}
		float X = W * 0.5f - Total * 0.5f;
		const float Y = H * 0.94f;
		for (int32 I = 0; I < Notes.Num(); ++I)
		{
			const FNote& Note = Notes[I];
			const FString Words = Note.Key + TEXT(" \u2014 ") + Note.Verb.ToUpper();
			double& Seen = FirstSeen.FindOrAdd(Note.Verb, Now);
			double* Done = DoneAt.Find(Note.Verb);
			if (!Done && (Did(Note.Verb) || Now - Seen > 25.0))
			{
				Done = &DoneAt.Add(Note.Verb, Now);
			}
			const float Width = Widths[I];
			if (Done)
			{
				// a tick (0.16 s), a moment, then rubbed out (0.35 s), for good
				const float Age = static_cast<float>(Now - *Done);
				if (Age < 0.9f)
				{
					const float Smear = EaseIn((Age - 0.55f) / 0.35f);
					Pencil(Words, X, Y, Px, Wax, -1, 1.0f, 40 + I, Smear);
					const FVector2D T0(X + Width + 10.0f * S, Y + 16.0f * S);
					PencilStroke(T0, T0 + FVector2D(6.0f, 8.0f) * S, 4.0f * S, Alpha(Wax, 1.0f - Smear), Age / 0.06f, 50 + I);
					PencilStroke(T0 + FVector2D(6.0f, 8.0f) * S, T0 + FVector2D(20.0f, -10.0f) * S, 4.0f * S, Alpha(Wax, 1.0f - Smear), (Age - 0.06f) / 0.1f, 60 + I);
				}
			}
			else
			{
				Pencil(Words, X, Y, Px, Wax, -1, static_cast<float>(Now - Seen - 0.2 * I) / (0.045f * Words.Len()), 40 + I);
			}
			X += Width + Gap;
		}
	}

	// ---- The parry's cut: on an exact parry a wax-white slash through the frame, held boiling, then cut away;
	// a pale splicing tape crosses the picture for a moment. A parry that misses: one short stroke that misses.
	// (ac.ParryMarks 0, his play Nov 15: unexplained on screen, they read as glitches; the parry keeps its sound and sparks)
	if (CVarACParryMarks.GetValueOnGameThread() != 0)
	{
		// The mark is copied when the parry lands: the next press of the knife resets the player's own record, and the
		// cut must stay its whole 0.67 s however he mashes (claude-ui's note).
		static double SeenParry = -1.0, MarkAt = -100.0;
		static bool bMarkExact = false, bMarkMiss = false;
		if (Player->LastParryStamp != SeenParry && Now - Player->LastParryStamp < 0.2)
		{
			SeenParry = Player->LastParryStamp;
			bMarkExact = Player->bLastParryGood && Player->bLastParryPerfect;
			bMarkMiss = !Player->bLastParryGood && Player->LastParryLead > -99.0f;
			if (bMarkExact || bMarkMiss)
			{
				MarkAt = Now;
			}
		}
		if (const int32 Show = CVarACWorkprintShow.GetValueOnGameThread())
		{
			bMarkExact = Show == 1;
			bMarkMiss = Show == 2;
			MarkAt = Now;
			CVarACWorkprintShow->Set(0, ECVF_SetByConsole);
		}
		static double ChoppedAt = -1.0;
		if (bMarkExact && MarkAt != ChoppedAt)
		{
			ChoppedAt = MarkAt;
			UACSoundBank::Play(this, TEXT("splice_chop"), 0.65f, 1.0f, 0.05f);
		}
		const float Since = static_cast<float>(Now - MarkAt);
		const bool bExact = bMarkExact;
		const int32 Seed = static_cast<int32>(MarkAt * 10.0) & 0xFFFF;
		if (bExact && Since < 0.77f)
		{
			const float Tilt = 0.12f * Hash(Seed, 1);
			const FVector2D A(W * (0.30f + Tilt), H * 0.80f), B(W * (0.66f + Tilt), H * 0.22f);
			// on in a blink, held boiling, then lifted off from where it began
			PencilStroke(A, B, 15.0f * S, WaxWhite, Since / 0.07f, Seed, (22.0f + 14.0f * Hash(Seed, 2)) * S, (Since - 0.67f) / 0.1f);
			if (Since < 0.17f)
			{
				const float Band = H * 0.085f;
				DrawRect(FLinearColor(0.95f, 0.93f, 0.85f, 0.28f), 0, H * 0.47f, W, Band);
				DrawRect(FLinearColor(1, 1, 1, 0.55f), 0, H * 0.47f, W, FMath::Max(1.0f, S));
				DrawRect(FLinearColor(1, 1, 1, 0.55f), 0, H * 0.47f + Band, W, FMath::Max(1.0f, S));
			}
			if (Since < 0.1f)
			{
				DrawRect(FLinearColor(1, 1, 1, 0.16f * (1.0f - Since / 0.1f)), 0, 0, W, H);   // the splice's flash
			}
		}
		else if (bMarkMiss && Since < 0.45f)
		{
			const FVector2D A(W * 0.47f, H * 0.58f), B(W * 0.55f, H * 0.50f);
			PencilStroke(A, B, 6.0f * S, Alpha(CourtRed, 1.0f - EaseIn((Since - 0.25f) / 0.2f)), Since / 0.06f, Seed);
		}
	}
}

bool AACHUD::DrawSpoiledTake(float W, float H, float S, float Dead, const AACPlayer* Player, const AACDirector* Director)
{
	if (!On())
	{
		return false;
	}
	static bool bSizzled = false;
	if (Dead < 0.1f)
	{
		bSizzled = false;
	}
	// The frame holds; NG is written on it; a hole burns open from where he was hit, to white, to black.
	FVector2D From(W * 0.42f, H * 0.55f);
	if (Player)
	{
		const FVector P = Canvas->Project(Player->GetActorLocation() + FVector(0, 0, 70.0f));
		if (P.Z > 0.0f)
		{
			From = FVector2D(FMath::Clamp(P.X, W * 0.15f, W * 0.85f), FMath::Clamp(P.Y, H * 0.2f, H * 0.8f));
		}
	}
	const bool bFlame = CVarACFilmBurn.GetValueOnGameThread() != 0;
	const float BurnAge = Dead - 0.25f;
	if (!bFlame && BurnAge > 0.0f && Dead < 1.45f)
	{
		// his play, Nov 15: the held frame goes down to black, smoothly, under its NG; no flame across the picture
		DrawRect(FLinearColor(0, 0, 0, EaseIn(FMath::Clamp(BurnAge / 1.0f, 0.0f, 1.0f))), 0, 0, W, H);
	}
	if (bFlame && BurnAge > 0.0f && BurnAge < 1.2f)
	{
		if (!bSizzled)
		{
			bSizzled = true;
			UACSoundBank::Play(this, TEXT("burn_sizzle"), 0.6f);
		}
		const float Reach = FMath::Sqrt(W * W + H * H);
		Burn(From, Reach * EaseIn(BurnAge / 0.95f) + 6.0f * S, 1.0f, 71);
	}
	if (Dead < 1.2f)
	{
		Pencil(TEXT("NG"), W * 0.66f, H * 0.36f, 150.0f, Wax, 0, Dead / 0.3f, 70);   // on top of the burn
	}
	if (bFlame && Dead >= 1.2f && Dead < 1.45f)
	{
		DrawRect(FLinearColor(1.0f, 0.98f, 0.94f, 1.0f), 0, 0, W, H);   // the burn through to white
	}
	if (Dead >= 1.45f)
	{
		DrawRect(FLinearColor(0, 0, 0, 1), 0, 0, W, H);
		// on the black: the take, struck, and the next one written
		const int32 Scene = Director ? SceneOf(Director->GetBeat()) : 0;
		if (Scene > 0)
		{
			const float Age = Dead - 1.55f;
			const int32 Take = Director->TakesOf(Scene);
			const FString Head = FString::Printf(TEXT("SC %d   TK "), Scene);
			const FString Was = FString::FromInt(Take);
			const FString Next = FString::FromInt(Take + 1);
			const float Px = 64.0f;
			const float HeadW = TypeAt(Head, 0, 0, Px, WaxWhite, FaceFor(Px), TrackFor(Px), -1, false);
			const float WasW = TypeAt(Was, 0, 0, Px, WaxWhite, FaceFor(Px), TrackFor(Px), -1, false);
			const float Left = W * 0.5f - (HeadW + WasW + 60.0f * S) * 0.5f;
			const float Y = H * 0.30f;
			Pencil(Head + Was, Left, Y, Px, WaxWhite, -1, Age / 0.35f, 72);
			const float StrikeW = FMath::Max(WasW, 24.0f * S) + 30.0f * S;
			PencilStroke(FVector2D(Left + HeadW - 14.0f * S, Y + 70.0f * S), FVector2D(Left + HeadW - 14.0f * S + StrikeW, Y + 18.0f * S), 11.0f * S, CourtRed, (Age - 0.45f) / 0.14f, 73);
			Pencil(Next, Left + HeadW - 14.0f * S + StrikeW + 8.0f * S, Y - 10.0f * S, Px * 1.25f, Wax, -1, (Age - 0.65f) / 0.2f, 74);
		}
	}
	if (Dead >= 2.0f && Player && Director)
	{
		// Idea 77: one line from director to actor naming what ended the take and what answers it.
		const TCHAR* Note = TEXT("Her eyes flare before every blow. SPACE as it lands.");
		if (Player->bLastStruckBehind) { Note = TEXT("From behind. Keep her in front of you; the board gives before she does."); }
		else if (Player->bLastStruckByShot) { Note = TEXT("The bullet. SPACE as the line of fire turns white."); }
		else if (Player->LastStruckKind == EACAttackKind::Thrust) { Note = TEXT("Her low thrust. The knife, when her eyes flare."); }
		else if (Player->LastStruckKind == EACAttackKind::Heavy) { Note = TEXT("Her heavy blow. Wait for it: SPACE as it comes down."); }
		else if (Player->LastStruckKind == EACAttackKind::Sweep) { Note = TEXT("Her sweep, from the hip. SPACE as it reaches you."); }
		Pencil(Note, W * 0.5f, H * 0.43f, 24.0f, Alpha(WaxWhite, 0.85f), 0, (Dead - 2.0f) / 0.9f, 76);
	}
	if (Dead >= 2.6f && Director)
	{
		// what he can do about it, in the director's hand, one line after another; a printed take is a circled take
		if (const AACGameMode* Mode = GetWorld()->GetAuthGameMode<AACGameMode>(); Mode && Mode->IsAwaitingChoice())
		{
			const float Asked = Dead - 2.6f;
			const float Column = W * 0.5f - 340.0f * S;
			Pencil(TEXT("CLICK \u2014 ANOTHER TAKE"), Column, H * 0.55f, 50.0f, WaxWhite, -1, Asked / 0.5f, 85);
			Pencil(TEXT("B \u2014 THE SCENE FROM THE TOP"), Column, H * 0.63f, 42.0f, Alpha(WaxWhite, 0.8f), -1, (Asked - 0.25f) / 0.6f, 86);
			Pencil(TEXT("Q \u2014 BACK TO THE TITLE"), Column, H * 0.70f, 42.0f, Alpha(WaxWhite, 0.8f), -1, (Asked - 0.5f) / 0.5f, 87);
			if (Mode->CanPrint())
			{
				const float PrintY = H * 0.79f;
				const float Width = Pencil(TEXT("P \u2014 PRINT IT AND MOVE ON"), Column, PrintY, 44.0f, Wax, -1, (Asked - 0.8f) / 0.6f, 88);
				const FVector2D Mid(Column + Width * 0.5f, PrintY + 30.0f * S);
				const float RX = Width * 0.5f + 40.0f * S, RY = 46.0f * S;
				const float Ring = FMath::Clamp((Asked - 1.5f) / 0.35f, 0.0f, 1.0f);
				const int32 Pieces = 8;
				for (int32 K = 0; K < Pieces; ++K)
				{
					// the circle round it, drawn by hand a little past its own start
					const float A0 = -2.4f + 2.0f * PI * 1.06f * K / Pieces, A1 = -2.4f + 2.0f * PI * 1.06f * (K + 1) / Pieces;
					const float Part = FMath::Clamp(Ring * Pieces - K, 0.0f, 1.0f);
					PencilStroke(Mid + FVector2D(FMath::Cos(A0) * RX, FMath::Sin(A0) * RY), Mid + FVector2D(FMath::Cos(A1) * RX, FMath::Sin(A1) * RY), 6.0f * S, CourtRed, Part, 89 + K, 6.0f * S);
				}
			}
		}
	}
	return true;
}
