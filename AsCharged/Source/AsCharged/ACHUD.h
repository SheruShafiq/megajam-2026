#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ACHUD.generated.h"

/** Drawn straight to the canvas: bars for the cut, health, the meter, the slate, the lines. */
UCLASS()
class ASCHARGED_API AACHUD : public AHUD
{
	GENERATED_BODY()
	friend class AACCharge;   // the 141 draws its count in the HUD's own type and grease pencil (lane/charge)

public:
	virtual void DrawHUD() override;

private:
	/**
	 * One line of type, centred on CentreX, its top at Y. Px is the height of the type on a 1080 line
	 * picture. Face is a cut of the engine's own font: Light, Regular, Italic or Bold.
	 * Tracking opens the letters, in thousandths of the type's height.
	 */
	void Type(const FString& Text, float CentreX, float Y, float Px, const FLinearColor& Color, const TCHAR* Face = TEXT("Regular"), int32 Tracking = 0);
	/** A short horizontal line, the way a title card separates two thoughts. */
	void Rule(float CentreX, float Y, float Width, const FLinearColor& Color);
	/** As Type, but set from the left (Align -1), centred (0) or to the right (+1) of X. Returns the line's width in pixels. */
	float TypeAt(const FString& Text, float X, float Y, float Px, const FLinearColor& Color, const TCHAR* Face, int32 Tracking, int32 Align, bool bDraw = true);
	/** Sets a paragraph from the left, broken to fit Width. Returns the height used. */
	// A spoken line in the one subtitle style (his note 8, Nov 13 night): a plain sans, sentence case, white with a soft
	// shadow, low in the frame; the speaker's name only when they are off screen. Bottom is the last line's top.
	void Subtitle(const FString& Who, const FString& Words, const AActor* Body, float W, float H, float Px, float Bottom);
	/** The clapperboard (his note 14, Nov 14): up from below, the clapper snaps shut at the director's SlateClap, then
	 *  it drops away. Age: seconds since it was called up. */
	void DrawSlate(float W, float H, float S, float Age, const class AACDirector* Director);
	/** The camera report after the end title (idea 73): his night, scene by scene, the printed take circled. */
	void DrawReport(float W, float H, float S, const class AACDirector* Director);
	/** A filled four-cornered shape (two triangles), corners in order round it. */
	void Quad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color);
	/** Type drawn scaled as one picture (not re-set at each size): a smooth push-in (his note 48). 1: off. */
	float TypeZoom = 1.0f;
	bool IsOnScreen(const AActor* Body) const;
	float Paragraph(const FString& Text, float X, float Y, float Width, float Px, float Leading, const FLinearColor& Color, const TCHAR* Face, int32 MaxLines);
	/** The settings screen, drawn from the table in ACSettings. */
	void DrawSettings(float W, float H, float S);
	void DrawCalibrationCard(float Left, float W, float H, float S);
	/** A key drawn as a thin outlined cap with its legend, then what it does: [ SPACE ] parry. Centred on CentreX. */
	void Keycap(const FString& Key, const FString& Verb, float CentreX, float Y, float Alpha, float ColumnLeft = -1.0f);
	/** A row of keys: words in capitals are a key and are drawn as a cap (LMB and RMB as a small mouse with that
	 *  button filled); the words after a key say what it does. Centred on CentreX. */
	void Keys(const FString& Text, float CentreX, float Y, float Px, const FLinearColor& Color);
	/** The always-there control bar's key (his play, Nov 16: typical PC games keep the basic controls visible and light
	 *  them when used): a dark cap with its key, lit red while held; then what it does. Ready under 1 dims it and fills
	 *  a line under it; Shake 0..1 buzzes it sideways. From X rightward, or ending at X (bFromRight). Returns its width. */
	float Chip(const FString& Key, const FString& Verb, float X, float Y, bool bDown, float Ready = 1.0f, float Shake = 0.0f, bool bFromRight = false);
	/** The title. Progress under 0: the red rule (Wide 0: short .. 1: the full line). From 0 to 1: the rule is a
	 *  line that fills, the launch's progress. bSlow adds a sentence saying what is being waited for. */
	void DrawTitle(float W, float H, float S, float Alpha, float Progress, bool bSlow, float Wide = 0.0f);
	// ---- The Workprint (his yes, Nov 14 21:10; devlog/look/ui_theme/BRIEF.md): the court types and stamps, the
	// director marks the print in grease pencil, the film burns and splices. ac.Workprint 0: the HUD as it was.
	/** Pencil words drawn on left to right (Reveal 0..1 of the letters), boiling while they stand. Returns the width. */
	float Pencil(const FString& Text, float X, float Y, float Px, const FLinearColor& Color, int32 Align, float Reveal, int32 Seed, float Smear = 0.0f);
	/** A grease-pencil stroke from A to B (bowed by Bow px), drawn on to Draw01 of its length, its width jittered. */
	void PencilStroke(const FVector2D& A, const FVector2D& B, float Width, const FLinearColor& Color, float Draw01, int32 Seed, float Bow = 0.0f, float Lift01 = 0.0f);
	/** A burn in the film: white core, yellow, orange, a brown rim, a ragged edge; Radius in pixels. */
	void Burn(const FVector2D& Centre, float Radius, float Alpha, int32 Seed);
	/** The pencil and the court in play: scene and take, the verb notes, the parry's cut, the handover, the title's hand. */
	void DrawWorkprint(float W, float H, float S, const class AACPlayer* Player, const class AACDirector* Director, bool bFilm, bool bInCut);
	/** A spoiled take: NG, the burn, white, black, the take rewritten. Returns false when the Workprint is off. */
	bool DrawSpoiledTake(float W, float H, float S, float Dead, const class AACPlayer* Player, const class AACDirector* Director);
	/** The boot map: the cards, then the title. */
	void DrawBoot(const class AACBootMode& Boot, float W, float H, float S);

public:
	/** The held screen's three lines can be clicked: which one is under this point (0 go on, 1 settings, 2 leave), or -1. */
	int32 HeldLineAt(const FVector2D& Position, float Top = 0.525f, int32 Count = 3) const;
	/** Where the bench menu's three papers were on screen the last time they were drawn (centre, half size). */
	FVector2D PaperAt[3];
	FVector2D PaperHalf[3];
	bool bPapersDrawn = false;
	/** Which of a three-line menu's lines is chosen (the title's papers, the held screen's lines). */
	int32 MenuChoice = 0;
	bool bMenuKeyed = false;   // the last change of MenuChoice came from a key (sounds); the pointer is silent
	bool HoverQuiet = false;   // the settings row moved under the pointer this frame: no key sound
	/** A choice that has been taken and is being stamped: it is acted on when the stamp has landed. */
	int32 PendingAct = -1;
	double PendingStamp = 0.0;
	int32 StampedAct = -1;
	double StampedAt = -100.0;
	bool bStampHeard = false;
	int32 KeysTyped = 0;
	UPROPERTY() TObjectPtr<class UTexture2D> Stamps[3];
};
