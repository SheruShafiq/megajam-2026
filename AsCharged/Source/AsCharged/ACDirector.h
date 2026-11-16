#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACPoses.h"
#include "ACDirector.generated.h"

class AACEnemy;
class AACExtra;
class AACFighter;
class AACPlayer;

/** The film, beat by beat. The order here is the order of the game. */
UENUM()
enum class EACBeat : uint8
{
	Rehearsal,       // 0  the practice room: free play, outside the film
	Title,           // 1
	// --- the cut the court is shown
	CourtOpen,       // 2
	Charge1,         // 3
	Fragment1,       // 4  his wife, on her knees
	Charge2,         // 5
	Fragment2,       // 6  his brother, at the roof's edge
	Charge3,         // 7
	Fragment3,       // 8  the house, alight
	CourtTurn,       // 9
	// --- the director's cut
	Home,            // 10 the last warm minute
	DuelOne,         // 11 she attacks; he will not strike
	BrotherEnters,   // 12
	DuelTwo,         // 13 blades and bullets; he still will not strike
	Draws,           // 14 the sword comes out
	DuelThree,       // 15 every answered string costs her
	WifeFalls,       // 16 the first fragment, whole
	RoofDuel,        // 17 his brother's bullets, sent back
	BrotherFalls,    // 18 the second fragment, whole
	Fire,            // 19 the third fragment, whole
	// --- the last charge
	Charge4,         // 20
	Rampage,         // 21
	Verdict,         // 22
	End,             // 23
	Count,
};

/**
 * The director: runs the film as a line of beats, each a few numbered steps.
 * Everything that moves between scenes is a hard cut; the gavel is the cut you can hear.
 */
UCLASS()
class ASCHARGED_API AACDirector : public AActor
{
	GENERATED_BODY()

public:
	/** Count four: how many the court says he killed, how many stand in the hall, how far the counter runs. His word,
	 *  Nov 14 night (his note that evening and again after the blind play): 141. */
	static constexpr int32 CountFour = 141;
	AACDirector();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** bKeepStage: the scene goes on (nobody is moved back to a mark). */
	void GoTo(EACBeat NewBeat, bool bKeepStage = false);
	/** The accused fell: shoot the beat again. */
	void RestartBeat();
	/** The one button. True if the film used the press (the player has no body to give it to). */
	bool OnButton(const TCHAR* Key = nullptr);   // Key: the first word of the prompt it answers (nullptr: any)

	EACBeat GetBeat() const { return Beat; }
	void PlacePartner();   // the practice partner, set three and a half metres in front of him
	void ForgetVoice() { VoiceEndsAt = 0.0; }   // a skip: the scene no longer waits for the line it cut off
	/** The settings ask for a scene that shows a line: court, bench, bedroom, orbit, spin, roof, fire. From the
	 *  title the cast is put in it; with a film held, only the camera goes. */
	void StagePreview(const FString& Kind);
	void EndPreview();
	/** The judge strikes now (a test's way in: ac.Strike). */
	void StrikeNow() { StrikeBegan = FPlatformTime::Seconds(); }
	bool OwnsCamera() const { return bOwnsCamera; }

	// --- what the HUD draws
	FString CardSmall;      // "COUNT ONE"
	FString CardLarge;      // "The murder of his wife."
	FString Speaker;
	FString Line;
	FString Prompt;
	FVector GoalMarker = FVector::ZeroVector;   // a small mark over where he should go (the bedroom door), with its word
	FString GoalLabel;
	float CardZoom = 1.0f;   // the end title's slow push in (his note 17)      // empty: no mark
	bool bBedroomDoorOpened = false;
	class USceneComponent* VoiceFrom() const;   // the speaking body, in the night; nothing in court
	const AActor* SpeakerActor() const;   // the body whose line is up (by the speaker's name), or nothing (the clerk, a card)
	FString Hint;           // the keys, as a row of caps: "LMB fire   RMB knife"
	FString Tip;            // one plain sentence above them, the first seconds of a new kind of fight
	// The controls, as a card on the left of the picture, the first seconds of a fight whose keys are new (his wife's
	// play, Nov 16: "we do not communicate well enough what the controls are"); each row "KEY|what it does".
	TArray<FString> Controls;
	double ControlsUntil = 0.0;   // real seconds
	void ShowControls(std::initializer_list<const TCHAR*> Rows, float Seconds) { Controls.Reset(); for (const TCHAR* Row : Rows) { Controls.Add(Row); } ControlsUntil = FPlatformTime::Seconds() + Seconds; }
	FString Credit;         // on the end card
	float Black = 0.0f;     // 0..1 over the picture
	bool bBars = false;     // film bars
	double FlashStamp = -100.0;   // real seconds of the last gavel
	// The clapperboard (his note 14, Nov 14): the director's cut opens on a slate, and every retake shows the next take.
	double SlateAt = -100.0;      // real seconds the slate came up
	FString SlateName;            // the scene: HOME, THE BEDROOM, THE ROOF ...
	int32 SlateScene = 1;
	int32 SlateTake = 1;
	// The camera report (idea 73): after the end title, his night as the sheet a camera assistant fills in.
	bool bReport = false;
	double ReportAt = 0.0;
	/** The handover (the Workprint): the court stamps AS CHARGED on its last picture and the pencil crosses it out. */
	double HandoverAt = -100.0;
	/** Idea 79: a story sound's stage direction, where the subtitle goes: "(downstairs, the telephone)". */
	FString Direction;
	double DirectionAt = -100.0;
	void StageDirection(const TCHAR* Words) { Direction = Words; DirectionAt = FPlatformTime::Seconds(); }
	/** Idea 78: a prompt that went by without him (the exhibit fired anyway), struck through for a moment. */
	FString StruckPrompt;
	double StruckAt = -100.0;
	/** Idea 81: how far the match's hold has got (0..1), drawn under its prompt. */
	float PromptHold01 = 0.0f;
	float MatchHeld = 0.0f;
	TWeakObjectPtr<class UAudioComponent> FireRing;
	TWeakObjectPtr<class UAudioComponent> WashWater;   // A10 (claude-sound's water_run): the pour running on while he washes
	void StrikeMatch(class AACPlayer* Player);
	/** Idea 80: this scene's keys, for the pause screen (the last key line shown in it). */
	FString SceneKeys;
	/** Idea 68: the furthest scene of the night reached (1 home .. 5 the last charge), kept in the settings file; the title
	 *  offers to continue from it (C). A crash on the roof no longer costs a judge the court again. */
	int32 Furthest = 0;
	bool bFurthestLoaded = false;
	EACBeat ContinueTo = EACBeat::CourtOpen;
	void ContinueFilm();
	static const TCHAR* SceneTitle(int32 Scene);
	/** Idea 72: a projectionist's cue mark, top right: as a scene's last line begins and again as it cuts. */
	double CueAt = -100.0;
	void Cue() { CueAt = FPlatformTime::Seconds(); }
	/** Takes of a scene of the night (1 HOME, 2 THE BEDROOM, 3 THE ROOF, 4 THE FIRE): one when it was never retaken. */
	int32 TakesOf(int32 Scene) const { return Scene >= 0 && Scene < 8 ? FMath::Max(1, SceneTakes[Scene]) : 1; }
	/** "P, print it": the scene was printed from the slate after a third fall, not played to its end. */
	bool PrintedOf(int32 Scene) const { return Scene >= 0 && Scene < 8 && ScenePrinted[Scene] != 0; }
	/** Called after the retake that the choice passes through, which counted one take too many. */
	void MarkPrinted() { if (SlateScene >= 0 && SlateScene < 8) { ScenePrinted[SlateScene] = 1; SceneTakes[SlateScene] = FMath::Max(1, SceneTakes[SlateScene] - 1); } }
	static constexpr float SlateClap = 0.55f;   // seconds from the slate's rise to the clap
	/** Up comes the slate for the scene this beat belongs to; bRetake counts the next take of it. */
	void ShowSlate(bool bRetake);
	/** Vee's exhibit (his note 9, Nov 14): a film camera that holds him and her in one frame. */
	void FrameTwoShot(const AActor* Him, const AActor* Her);
	bool SlateClapped() const { return bSlateClapped; }
	int32 CountShown = -1;        // the last charge's running count; -1: not shown
	// The launch: while this map prepares itself the title's rule fills and no key is taken.
	float Warm01 = -1.0f;         // -1: not preparing
	bool bWarmSlow = false;       // it has taken long enough to say what is being waited for
	bool bMenu = false;           // the title is a menu now: begin, settings, leave
	float MenuFade = 0.0f;        // 0..1: the menu going dark after begin
	bool bMenuClosing = false;
	bool bMenuScene = false;      // and it is the top of the judge's bench: the papers are the choices
	FVector MenuPaper[3] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	mutable int32 MenuChosen = 0;   // which paper the HUD says is chosen: it slides toward the reader and lifts
	FVector MenuHome[3] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	float MenuLift[3] = { 0.0f, 0.0f, 0.0f };
	int32 MenuHeard = -1;
	mutable bool bMenuChoiceKeyed = false;   // set by the HUD: the chosen paper changed by a key (paper sound), not the pointer
	float MenuAge = 0.0f;            // seconds the menu has been up
	mutable float MenuKick = 0.0f;   // 1 when a stamp lands: the camera takes the blow and settles
	FRotator MenuView = FRotator::ZeroRotator;
	FVector MenuStand = FVector::ZeroVector;
	float TitleRule01 = 0.0f;     // 1: the rule is still the full line; it draws in to the short rule

private:
	friend class FACIntegrationStateTest;
	void EnterBeat(bool bKeepStage);
	void ClearStage();
	void TickBeat(float Step);
	void NextStep() { ++StepIndex; StepTime = 0.0f; bPressed = false; }
	/** This long into the step, and no recorded line still being spoken (a scene never talks over itself). */
	/** (Nov 14, his note 13: a voice longer than its measured clock ran into the next shot) the line itself must have
	 *  stopped playing, not only its clock. */
	bool After(float Seconds) const;
	double VoiceEndsAt = 0.0;
	bool bSlateClapped = true;
	int32 SceneTakes[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
	uint8 ScenePrinted[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
	float BlendBackSeconds = 0.0f;   // the next CutToPlayer glides back over this long
	double FledShownUntil = 0.0;
	bool bVeePleaded = false;
	bool bSorrySaid = false;   // Axon's apology, once a night, as he goes
	bool bRaisePerformed = false;   // P8: over Vee, the raise is the performed take (ac.ClydeRaise)
	bool bShotOnPress = false;      // P8: the shot heard and seen in his arm on the press, the black a few frames after
	bool bHomeMusicOut = false;
	bool bKitchenDoorOpened = false;   // the kitchen's door, opened by him once the scene is said
	bool bHomeEntering = false;        // in from the street by the front door, walking the hall: the scene waits (Nov 15)
	bool bHomeDoorShutting = false;    // the kitchen's door swinging shut behind him as he comes in
	TWeakObjectPtr<class UNiagaraComponent> StreetRain;   // the street's drizzle, hung over him for the walk home (Nov 15)
	TWeakObjectPtr<class UStaticMeshComponent> StreetPhone;   // the phone in his hand for the call (Nov 15)
	float PhoneEndAt = -1.0f;   // the street's clock when he began to lower the phone and end the call
	bool bPhoneClicked = false; // the call's end heard
	/** The street the night opens on (claude-street2, ACStreet.cpp): Home begins off the bus when the map has it. */
	bool EnterStreet();
	bool TickStreet(float Step);
	bool bStreet = false;
	int32 StreetLine = 0;
	float StreetClock = 0.0f;
	float StreetNextAt = 0.0f;
	uint8 WashHeldLeft = 0, WashHeldRight = 0;   // what he held before the basin (EACHeld)   // the kitchen's music has gone on the stair
	/** The bedroom fight as an argument (his note 24, Nov 13 night): Clyde says a line once a night, when nobody else is
	 *  speaking; a line asked for while someone speaks waits its turn. */
	void Argue(const TCHAR* Words);
	void LegsOnly(class AACEnemy* Who);
	void StartDuelOne();
	void CloseOnGavel();
	float VerdictSwingAt = 0.0f;
	void AimExhibit(const AActor* Target, float Apart = 0.0f);   // Apart: cm from her (0: the exhibit's own)
	void AimAtExhibit();
	TWeakObjectPtr<const AActor> ExhibitTarget;
	void TickAmbush(float Step);
	void TickStreetFades();   // the street up out of black after the court; the hall up after his front door (ACStreet.cpp)
	bool bAmbush = false;       // the bedroom: she attacks from behind at the washstand first (his note 23)
	bool bAmbushDone = false;
	void TickArgument();
	TSet<FString> ArguedLines;
	FString ArguePending;
	double LineClearsAt = 0.0;
	/** Shows the prompt and reports a press. */
	bool Pressed(const TCHAR* What = TEXT("F"));
	void Card(const TCHAR* Small, const TCHAR* Large) { CardSmall = Small; CardLarge = Large; }
	/** Shows a line; a line with a recording (UACSoundBank::VoiceFor) is spoken too, once, and the scene waits for it. */
	void Say(const TCHAR* Who, const TCHAR* What);
	/** A line that is also spoken aloud (the court's voice, and the accused's two words). */
	void Speak(const TCHAR* Who, const TCHAR* What, FName VoiceName);
	void ClearText() { CardSmall.Reset(); CardLarge.Reset(); Speaker.Reset(); Line.Reset(); Prompt.Reset(); }
	void Gavel();
	/** The judge raises the gavel and brings it down (a clip, upper body); the sound belongs at the moment it lands.
	 *  Answers how many seconds from now that is. From: where in the swing to begin (0: from the bench). */
	float SwingGavel(AACFighter* Who, float From = 0.0f);
	/** Hard cut to a camera placed in the set, looking at a mark; walls in the way are lifted out. */
	void Cut(FName ShotTag, FName FocusTag, float BlendSeconds = 0.0f);
	void CutToPlayer();
	AActor* Find(FName Tag);
	void Place(AActor* Who, FName MarkTag);
	void Pose(AACFighter* Who, EACPose Key);
	AACPlayer* Accused() const;
	void NextKill();
	/** The two beds under the picture, set when a beat begins. They cut with the picture. */
	void Score();
	void Hush();
	void SetFire(bool bLit);
	/** Every frame: the judge's gavel rests on its block and his other hand on the bench; a strike lifts the
	 *  head and brings it down on the block. */
	void TickBench();
	double StrikeBegan = -100.0;      // real seconds; a strike takes StrikeLands to land
	FVector BenchBlockTop = FVector::ZeroVector;
	/** One frame of the launch's preparation: every set shown once behind the black, until no shader is still being
	 *  made. True when it is over. */
	bool WarmUpTick();
	bool bWarming = false;
	int32 AfterWarm = -1;         // the beat to go to when it is over
	int32 WarmView = -1;
	int32 WarmFrames = 0;
	int32 WarmQuiet = 0;
	uint32 WarmPeak = 0;
	uint32 WarmMadeBefore = 0;
	double WarmBegan = 0.0;

	EACBeat Beat = EACBeat::Count;
	int32 StepIndex = 0;
	float StepTime = 0.0f;
	bool bPressed = false;
	bool bWaitingForButton = false;
	bool bOwnsCamera = false;
	/** C3 (his question, Nov 15): a composed shot is focused, every frame, on who speaks or on whoever stands nearest the
	 *  middle of its picture, at a shallow stop (ac.Focus, the f-stop; 0 none). */
	void TickFocus();
	/** C4: a grade per reel over the global look, for the theme: the court's cut cool, flat and pale; the night's deep and
	 *  warm against cold; the fire warmer (ac.Grade 0: none). Made at play start; set at each beat. */
	void ApplyReelGrade();
	UPROPERTY() TObjectPtr<class APostProcessVolume> ReelLook;
	int32 ReelGraded = -1;
	bool bBrotherGone = false;
	bool bBrotherGoneAtCheckpoint = false; // a failed third phase cannot change who was present at its start
	bool bTaughtParry = false;

	// Self-play, for testing a packaged build end to end: -ACAutoPlay [-ACAutoShots] [-ACAutoQuit]
	bool bAutoPlay = false;
	bool bAutoShots = false;
	bool bAutoQuit = false;
	bool bLineSaid = false;   // the 141: his line said over the hall, after his entrance
	float GavelLands = 0.9f;   // seconds from the judge's swing beginning to the gavel landing
	int32 StatBlocked = 0;
	int32 StatDodged = 0;
	float AutoHold = 0.0f;
	float BeatClock = 0.0f;
	int32 ShotsTaken = 0;
	int32 ShotsThisBeat = 0;
	void AutoPlayTick(float Step);
	/** The test hand with nerves (ac.AutoHuman): presses it has decided on and not yet made, and whom it has seen. */
	TArray<double> HandPresses;
	TSet<TWeakObjectPtr<AACEnemy>> HandSaw;
	/** One line in the log per beat: seconds, blows met, blows taken, the take number. */
	void HandReport();
	/** Self-play keeps the frame times of every beat: how many frames, their sum, the worst, how many ran long. */
	struct FBeatFrames { int32 Count = 0; double Sum = 0.0; double Worst = 0.0; int32 Over16 = 0; int32 Over33 = 0; };
	FBeatFrames Frames[32];
	void WriteFrameReport() const;
	int32 StatParried = 0;
	int32 StatStruck = 0;
	double StatStamp = 0.0;
	double LastReal = 0.0;
	int32 LastBeatWish = -1;

	UPROPERTY() TMap<FName, TObjectPtr<AActor>> Tagged;
	UPROPERTY() TObjectPtr<class ACameraActor> PreviewCam;
	FString PreviewKind;
	float PreviewTurn = 0.0f;
	float PreviewClock = 0.0f;
	int32 PreviewBeat = 0;
	UPROPERTY() TObjectPtr<AACEnemy> Wife;
	UPROPERTY() TObjectPtr<AACEnemy> Brother;
	UPROPERTY() TObjectPtr<AACExtra> Judge;
	UPROPERTY() TObjectPtr<AACExtra> DreamJudge;
	UPROPERTY() TArray<TObjectPtr<AACExtra>> Crowd;
	TArray<FTransform> CrowdHome;
	int32 Kills = 0;
	int32 LastVictim = -1;
	double LastKillReal = 0.0;
};
