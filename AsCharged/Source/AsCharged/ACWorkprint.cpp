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
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarACWorkprintShow(TEXT("ac.WorkprintShow"), 0,
	TEXT("Test: 1 shows the exact parry's cut, 2 a missed parry's stroke, once, then sets itself back to 0 (a parry is never exact under the test hand)."));
static TAutoConsoleVariable<int32> CVarACWorkprint(TEXT("ac.Workprint"), 1,
	TEXT("1: the Workprint HUD (grease-pencil notes, the parry's cut, a spoiled take burns, the court's stamp crossed out); 0: the HUD as it was."));

namespace
{
	const FLinearColor Wax(0.949f, 0.761f, 0.188f, 1.0f);        // f2c230, the yellow grease pencil
	const FLinearColor WaxWhite(0.965f, 0.949f, 0.902f, 1.0f);   // f6f2e6
	const FLinearColor CourtRed(0.78f, 0.10f, 0.09f, 1.0f);

	FLinearColor Alpha(const FLinearColor& C, float A) { return FLinearColor(C.R, C.G, C.B, C.A * FMath::Clamp(A, 0.0f, 1.0f)); }
	float EaseOut(float T) { T = FMath::Clamp(T, 0.0f, 1.0f); return 1.0f - (1.0f - T) * (1.0f - T) * (1.0f - T); }
	float EaseIn(float T) { T = FMath::Clamp(T, 0.0f, 1.0f); return T * T; }
	/** The boil: one of three hand-drawn variants, eight a second, so a mark is never quite still. */
	FVector2D Boil(int32 Seed, float S)
	{
		static const FVector2D Variants[3] = { FVector2D(0.0f, 0.0f), FVector2D(0.7f, -0.5f), FVector2D(-0.6f, 0.6f) };
		const int32 Frame = static_cast<int32>(FPlatformTime::Seconds() * 8.0) + Seed;
		return Variants[((Frame % 3) + 3) % 3] * FMath::Max(S, 0.6f);
	}
	/** Cheap repeatable noise, -1..1. */
	float Hash(int32 A, int32 B) { uint32 H = static_cast<uint32>(A * 73856093) ^ static_cast<uint32>(B * 19349663); H = (H ^ (H >> 13)) * 1274126177u; return static_cast<float>(H & 0xFFFF) / 32767.5f - 1.0f; }
	bool On() { return CVarACWorkprint.GetValueOnGameThread() != 0; }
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
	if (Text.IsEmpty() || Reveal <= 0.0f)
	{
		return 0.0f;
	}
	const float S = Canvas->ClipY / 1080.0f;
	const float Full = TypeAt(Text, 0, 0, Px, Color, TEXT("Hand"), 30, -1, false);
	const float Left = Align < 0 ? X : (Align > 0 ? X - Full : X - Full * 0.5f);
	const int32 Count = FMath::Clamp(FMath::CeilToInt(Reveal * Text.Len()), 0, Text.Len());
	const FVector2D Jit = Boil(Seed, S);
	if (Smear > 0.0f)
	{
		// rubbed out: smeared sideways and thinned, ghosts trailing where the heel of the hand dragged it
		const float Shift = 46.0f * S * Smear;
		for (int32 Ghost = 2; Ghost >= 0; --Ghost)
		{
			const float Part = Ghost / 2.0f;
			TypeAt(Text.Left(Count), Left + Jit.X + Shift * (0.4f + 0.6f * Part), Y + Jit.Y + 2.0f * S * Smear * Part, Px, Alpha(Color, (1.0f - Smear) * (Ghost == 0 ? 1.0f : 0.25f)), TEXT("Hand"), 30, -1);
		}
		return Full;
	}
	TypeAt(Text.Left(Count), Left + Jit.X, Y + Jit.Y, Px, Color, TEXT("Hand"), 30, -1);
	return Full;
}

void AACHUD::PencilStroke(const FVector2D& A, const FVector2D& B, float Width, const FLinearColor& Color, float Draw01, int32 Seed, float Bow)
{
	if (Draw01 <= 0.0f)
	{
		return;
	}
	const float S = Canvas->ClipY / 1080.0f;
	const FVector2D Jit = Boil(Seed, S);
	const FVector2D Dir = (B - A).GetSafeNormal();
	const FVector2D Side(-Dir.Y, Dir.X);
	const int32 Segs = 18;
	const int32 Shown = FMath::Max(1, FMath::CeilToInt(Segs * FMath::Clamp(Draw01, 0.0f, 1.0f)));
	const auto At = [&](int32 K)
	{
		const float T = static_cast<float>(K) / Segs;
		return A + (B - A) * T + Side * (Bow * 4.0f * T * (1.0f - T)) + Jit;
	};
	for (int32 K = 0; K < Shown; ++K)
	{
		// the wax lays down unevenly: each piece a little wider or narrower, the ends tapering
		const float T0 = static_cast<float>(K) / Segs, T1 = static_cast<float>(K + 1) / Segs;
		const float Taper0 = FMath::Min(1.0f, 0.45f + 4.0f * FMath::Min(T0, 1.0f - T0));
		const float Taper1 = FMath::Min(1.0f, 0.45f + 4.0f * FMath::Min(T1, 1.0f - T1));
		const float W0 = Width * Taper0 * (1.0f + 0.18f * Hash(Seed, K)) * 0.5f;
		const float W1 = Width * Taper1 * (1.0f + 0.18f * Hash(Seed, K + 1)) * 0.5f;
		const FVector2D P0 = At(K), P1 = At(K + 1);
		Quad(P0 + Side * W0, P1 + Side * W1, P1 - Side * W1, P0 - Side * W0, Color);
	}
}

void AACHUD::Burn(const FVector2D& Centre, float Radius, float A, int32 Seed)
{
	// Film held too long in the gate: the hole opens white, through yellow and orange to a thin charred rim, its edge
	// ragged and alive. Drawn as many soft layers from the rim inwards, so the colours run into each other.
	const int32 Sides = 72;
	const int32 Rings = 28;
	const float Flicker = static_cast<float>(FPlatformTime::Seconds() * 7.0);
	for (int32 Layer = 0; Layer < Rings; ++Layer)
	{
		const float F = static_cast<float>(Layer) / (Rings - 1);   // 0: the rim .. 1: the core
		FLinearColor C;
		if (F < 0.12f) { C = FLinearColor::LerpUsingHSV(FLinearColor(0.10f, 0.04f, 0.01f), FLinearColor(0.45f, 0.16f, 0.03f), F / 0.12f); }
		else if (F < 0.4f) { C = FMath::Lerp(FLinearColor(0.85f, 0.32f, 0.05f), FLinearColor(1.0f, 0.62f, 0.15f), (F - 0.12f) / 0.28f); }
		else if (F < 0.65f) { C = FMath::Lerp(FLinearColor(1.0f, 0.62f, 0.15f), FLinearColor(1.0f, 0.92f, 0.55f), (F - 0.4f) / 0.25f); }
		else { C = FMath::Lerp(FLinearColor(1.0f, 0.92f, 0.55f), FLinearColor(1.0f, 0.99f, 0.96f), FMath::Min(1.0f, (F - 0.65f) / 0.2f)); }
		C.A = (F < 0.08f ? 0.8f : 0.38f) * A;
		const float R = Radius * (1.0f - 0.82f * F);
		FVector2D Prev;
		for (int32 K = 0; K <= Sides; ++K)
		{
			const float Th = 2.0f * PI * K / Sides;
			// the edge: three waves and a grain, drifting, rougher at the rim than in the heart
			const float Rough = (1.0f - 0.6f * F);
			const float Edge = 1.0f + Rough * (0.07f * FMath::Sin(Th * 3.0f + Seed + Flicker * 0.3f) + 0.05f * FMath::Sin(Th * 7.0f - Flicker * 0.5f + Layer)
				+ 0.035f * FMath::Sin(Th * 13.0f + Flicker) + 0.03f * Hash(Seed + Layer, K % Sides));
			const FVector2D P = Centre + FVector2D(FMath::Cos(Th), FMath::Sin(Th)) * R * Edge;
			if (K > 0)
			{
				Quad(Centre, Prev, P, Centre, C);
			}
			Prev = P;
		}
	}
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
			PencilStroke(FVector2D(CX - 13.0f * S, CY + 12.0f * S), FVector2D(CX, CY - 2.0f * S), 4.0f * S, Wax, Age / 0.06f, 11);
			PencilStroke(FVector2D(CX, CY - 2.0f * S), FVector2D(CX + 13.0f * S, CY + 12.0f * S), 4.0f * S, Wax, (Age - 0.06f) / 0.06f, 12);
			Pencil(TEXT("DIRECTOR'S CUT"), CX, CY + 14.0f * S, 30.0f, Wax, 0, (Age - 0.15f) / (0.045f * 14.0f), 13);
		}
	}

	// ---- The handover: the court stamps AS CHARGED on its last picture; the pencil crosses it out.
	const float Hand = static_cast<float>(Now - Director->HandoverAt);
	if (Beat == EACBeat::CourtTurn && Hand >= 0.0f && Hand < 3.6f)
	{
		const float CX = W * 0.5f, CY = H * 0.43f;
		// stamped: in from 2.6 times its size in 0.11 s, the picture shaken 7 px and settled in 0.22 s; the ink spreads
		const float In = EaseIn(Hand / 0.11f);
		const float Scale = FMath::Lerp(2.6f, 1.0f, In) * (1.0f + 0.015f * FMath::Clamp(Hand / 3.0f, 0.0f, 1.0f));
		const float Shake = Hand > 0.11f && Hand < 0.33f ? 7.0f * S * (1.0f - (Hand - 0.11f) / 0.22f) * FMath::Sin(Hand * 120.0f) : 0.0f;
		TypeZoom = Scale;
		const float Px = 130.0f;
		const float TextW = TypeAt(TEXT("AS CHARGED"), 0, 0, Px, CourtRed, TEXT("CarvedBold"), 60, -1, false);
		TypeAt(TEXT("AS CHARGED"), CX + Shake, CY - Px * S * 0.66f * Scale, Px, Alpha(CourtRed, 0.9f * FMath::Min(1.0f, Hand / 0.05f)), TEXT("CarvedBold"), 60, 0);
		TypeZoom = 1.0f;
		// the stamp's frame, a double rule round the words
		const float HalfW = TextW * 0.5f + 40.0f * S * Scale, HalfH = 84.0f * S * Scale;
		const FLinearColor Rim = Alpha(CourtRed, 0.8f * FMath::Min(1.0f, Hand / 0.05f));
		for (const float Inset : { 0.0f, 12.0f * S * Scale })
		{
			const float L = CX - HalfW + Inset + Shake, R = CX + HalfW - Inset + Shake, T = CY - HalfH + Inset, B = CY + HalfH - Inset;
			const float Th = FMath::Max(3.0f, (Inset > 0.0f ? 3.0f : 6.0f) * S);
			DrawRect(Rim, L, T, R - L, Th);
			DrawRect(Rim, L, B - Th, R - L, Th);
			DrawRect(Rim, L, T, Th, B - T);
			DrawRect(Rim, R - Th, T, Th, B - T);
		}
		// a beat, then two strokes of the pencil through it, and the night named in its place
		PencilStroke(FVector2D(CX - HalfW * 1.05f, CY + HalfH * 0.9f), FVector2D(CX + HalfW * 1.05f, CY - HalfH * 0.8f), 15.0f * S, Wax, (Hand - 0.9f) / 0.12f, 21, -10.0f * S);
		PencilStroke(FVector2D(CX - HalfW * 1.05f, CY - HalfH * 0.85f), FVector2D(CX + HalfW * 1.0f, CY + HalfH * 0.95f), 15.0f * S, Wax, (Hand - 1.15f) / 0.12f, 22, 8.0f * S);
		Pencil(TEXT("THE NIGHT, UNCUT"), CX, CY + HalfH + 26.0f * S, 58.0f, Wax, 0, (Hand - 1.5f) / 0.6f, 23);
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
		if (!Director->Hint.IsEmpty() && !bInCut)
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
			if (Verb == TEXT("knife")) { return Now - Player->ParryInputReal < 0.4; }
			if (Verb == TEXT("reload")) { return Player->GetReload01() > 0.0f; }
			return false;
		};
		float Total = 0.0f;
		TArray<float> Widths;
		const float Px = 24.0f;
		const float Gap = 46.0f * S;
		for (const FNote& Note : Notes)
		{
			const FString Words = Note.Key + TEXT(" - ") + Note.Verb.ToUpper();
			Widths.Add(TypeAt(Words, 0, 0, Px, Wax, TEXT("Hand"), 30, -1, false));
			Total += Widths.Last() + (Total > 0.0f ? Gap : 0.0f);
		}
		float X = W * 0.5f - Total * 0.5f;
		const float Y = H * 0.94f;
		for (int32 I = 0; I < Notes.Num(); ++I)
		{
			const FNote& Note = Notes[I];
			const FString Words = Note.Key + TEXT(" - ") + Note.Verb.ToUpper();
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
		if (bExact && Since < 0.67f)
		{
			const float Tilt = 0.12f * Hash(Seed, 1);
			const FVector2D A(W * (0.30f + Tilt), H * 0.80f), B(W * (0.66f + Tilt), H * 0.22f);
			PencilStroke(A, B, 13.0f * S, WaxWhite, Since / 0.07f, Seed, 18.0f * S * Hash(Seed, 2));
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
			PencilStroke(A, B, 6.0f * S, Alpha(Wax, 1.0f - EaseIn((Since - 0.25f) / 0.2f)), Since / 0.06f, Seed);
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
	const float BurnAge = Dead - 0.25f;
	if (BurnAge > 0.0f && BurnAge < 1.2f)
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
	if (Dead >= 1.2f && Dead < 1.45f)
	{
		DrawRect(FLinearColor(1.0f, 0.98f, 0.94f, 1.0f), 0, 0, W, H);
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
			const float HeadW = TypeAt(Head, 0, 0, Px, WaxWhite, TEXT("Hand"), 30, -1, false);
			const float WasW = TypeAt(Was, 0, 0, Px, WaxWhite, TEXT("Hand"), 30, -1, false);
			const float Left = W * 0.5f - (HeadW + WasW + 60.0f * S) * 0.5f;
			const float Y = H * 0.40f;
			Pencil(Head + Was, Left, Y, Px, WaxWhite, -1, Age / 0.35f, 72);
			const float StrikeW = FMath::Max(WasW, 24.0f * S) + 30.0f * S;
			PencilStroke(FVector2D(Left + HeadW - 14.0f * S, Y + 70.0f * S), FVector2D(Left + HeadW - 14.0f * S + StrikeW, Y + 18.0f * S), 11.0f * S, Wax, (Age - 0.45f) / 0.14f, 73);
			Pencil(Next, Left + HeadW - 14.0f * S + StrikeW + 8.0f * S, Y - 10.0f * S, Px * 1.25f, Wax, -1, (Age - 0.65f) / 0.2f, 74);
		}
	}
	return true;
}
