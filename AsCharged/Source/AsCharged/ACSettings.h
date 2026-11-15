#pragma once

#include "CoreMinimal.h"

class UWorld;

/**
 * Everything the player can change, in one table. The settings screen is drawn from this table,
 * so a new setting is one entry here and nothing else. Each entry knows how to apply itself and
 * is saved by its id in the game's own settings file (section [AsCharged.Settings]).
 *
 * Rule for this table: a setting is only in it if it really does something. Where a thing cannot be
 * done from inside a game (variable refresh is the driver's and the display's), the entry says so.
 */
enum class EACSettingKind : uint8
{
	Choice,   // one of a few named values; Value is the index
	Slider,   // a number between Min and Max
	Action,   // does something once when chosen
	Info,     // a line to read
};

struct FACSetting
{
	FName Id;
	int32 Page = 0;
	FString Label;
	/** What it does, in one plain line, set under the label (his play, Nov 15 ~22:00: "not very clear what setting does what"). */
	FString Short;
	FString Help;
	EACSettingKind Kind = EACSettingKind::Choice;
	TArray<FString> Choices;
	float Min = 0.0f;
	float Max = 1.0f;
	float Step = 1.0f;
	FString Unit;
	float Value = 0.0f;
	float Default = 0.0f;
	/** Shown only when the screen is in its full ("every setting") mode. */
	bool bAdvanced = false;
	/** Puts the value to work. May be empty when other code simply reads the value. */
	TFunction<void(float)> Apply;
	/** A reason the setting cannot be used here ("needs an RTX card"), or empty. */
	TFunction<FString()> Blocked;

	FString Shown() const { return ShownAt(Value); }
	/** The text for a value this setting could have (the screen shows an edit that waits for APPLY). */
	FString ShownAt(float At) const;
};

class FACSettings
{
public:
	static FACSettings& Get();

	/** Once per play, after the picture has been fitted to the machine: build the table, read the saved values, apply. */
	void Start(UWorld* InWorld);
	bool IsStarted() const { return bStarted; }

	const TArray<FString>& Pages() const { return PageNames; }
	TArray<FACSetting>& All() { return Table; }
	FACSetting* Find(FName Id);
	/** The value of a setting, for code that reads rather than is told. */
	float Value(FName Id, float Fallback = 0.0f) const;
	int32 Choice(FName Id) const { return FMath::RoundToInt(Value(Id)); }

	/** Sets, clamps, applies and saves. */
	void Set(FName Id, float NewValue);
	/** One step down or up; for a choice, the previous or next one; for an action, do it. */
	void Nudge(FName Id, int32 Direction);
	void ResetPage(int32 Page);
	void ResetAll();

	// ---- The screen's edits wait here until its one APPLY (his play, Nov 15 ~22:00: "just have a global apply button").
	/** The value the screen shows: the edit waiting for APPLY, or the applied value. */
	float Shown(FName Id) const;
	bool IsPending(FName Id) const { return Pending.Contains(Id); }
	int32 PendingCount() const { return Pending.Num(); }
	/** One step down or up, kept until APPLY; an action does what it does (fills in edits, or opens nothing). */
	void Edit(FName Id, int32 Direction);
	void EditTo(FName Id, float NewValue);
	/** Every edit is applied at once: values, then each group's apply once, the window and size last. */
	void ApplyPending();
	void DiscardPending() { Pending.Reset(); }
	/** The page's (or every page's, Page -1) settings as the game shipped, as edits waiting for APPLY. */
	void EditDefaults(int32 Page);

	/** The short list for people who do not want to tune, or every setting. Saved. */
	bool bSimple = true;
	void SetSimple(bool bNewSimple);

	UWorld* World() const { return WorldPtr.Get(); }

	// ---- read by the HUD
	bool bCalibrationCard = false;

private:
	void Build();
	void Load();
	void SaveOne(const FACSetting& Setting) const;
	void ApplyLook();
	void ApplySound();
	void ApplyQuality();
	void ApplyUpscale();
	void ApplyDisplay(bool bResolution, bool bNow = false);
	/** A window or size chosen and not yet made (APPLY makes it, at the start of the next frame). */
	static bool bDisplayWaiting;
	static double DisplayQuietUntil;
	TMap<FName, float> Pending;
	/** While APPLY runs, each group's apply is noted here and made once at the end. */
	bool bBatch = false;
	bool bDirtyQuality = false, bDirtyUpscale = false, bDirtyLook = false, bDirtySound = false, bDirtyDisplay = false;
	float Snap(const FACSetting& Setting, float NewValue) const;
	void ApplyPreset(int32 Index);
	void MarkCustom();
	FACSetting& Add(int32 Page, FName Id, const TCHAR* Label, const TCHAR* Help);
	FACSetting& AddChoice(int32 Page, FName Id, const TCHAR* Label, std::initializer_list<const TCHAR*> Names, int32 DefaultIndex, const TCHAR* Help);
	FACSetting& AddSlider(int32 Page, FName Id, const TCHAR* Label, float Min, float Max, float Step, float DefaultValue, const TCHAR* Unit, const TCHAR* Help);
	/** The one-line explanations, set on the table once it is built. */
	void AddShorts();

	TArray<FACSetting> Table;
	TArray<FString> PageNames;
	TWeakObjectPtr<UWorld> WorldPtr;
	bool bStarted = false;
	bool bApplyingPreset = false;
	bool bLoading = false;
};

/** The settings screen's own state: which page, which row, which picture is shown behind it. */
enum class EACMenuKey : uint8 { Up, Down, Left, Right, PagePrev, PageNext, Accept, Back, Preview, Mode, Reset, CompareDown, CompareUp, Apply };

class FACMenu
{
public:
	static FACMenu& Get();

	bool IsOpen() const { return bOpen; }
	void Open(UWorld* World);
	void Close();
	void Key(EACMenuKey Key);
	/** The mouse, in pixels of the game picture; bClick on the frame the button went down. */
	void Mouse(const FVector2D& Position, bool bClick);

	int32 Page = 0;
	int32 Row = 0;
	int32 Scene = 0;
	/** Rows of the current page, in the mode (simple or full) that is on. */
	TArray<FACSetting*> Rows() const;
	FString SceneName() const;
	/** Each line of the settings has a scene that shows what it does: the picture behind the sheet cuts to it
	 *  when the line is chosen. Called every frame the settings are drawn. */
	void PreviewTick();
	FName PreviewId;
	FString PreviewKind;
	FString PreviewCaption;
	/** While compare is held the selected setting shows its old value; this is that value's text. */
	bool bComparing = false;
	FString CompareText;

	/** The one APPLY: every edit on every page at once. Revert drops them. */
	void Apply();
	void Revert();
	/** Leaving with edits not applied asks once: APPLY them, or leave again without them. */
	bool bLeaveWarned = false;
	double AppliedAt = -100.0;
	int32 AppliedCount = 0;

	/** Frame time, smoothed, and what it was before the last change: the honest frame-rate calculator. */
	float FrameMs = 0.0f;
	float FrameMsBefore = 0.0f;
	double ChangedAt = 0.0;
	void Frame(float RealDeltaSeconds);

	/** Filled by the HUD each frame it draws, so the mouse can find rows and pages.
	 *  Kind: 0 a row, 1 a page, 2 a value's left half, 3 its right half (or an action's button), 5 basic/all, 6 APPLY, 7 revert. */
	struct FHit { FBox2D Box; int32 Kind = 0; int32 Index = 0; };
	TArray<FHit> Hits;

private:
	bool bOpen = false;
	TWeakObjectPtr<UWorld> WorldPtr;
	TWeakObjectPtr<AActor> ViewBefore;
	float CompareNew = 0.0f;
	FName CompareId;
};
