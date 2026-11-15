#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACCharge.generated.h"

class AACCrowd;
class AACPlayer;
class ALight;
class UCanvas;
class USpotLightComponent;

/**
 * The last charge, "the murder of one hundred and fourteen others" (beat 21), as the vent (lane/charge, Nov 14).
 * After three fights in which he would not strike, he strikes. Free movement, his camera, no way to fail.
 *
 *   left mouse, close    the step is the kill: he goes through the nearest figure in front and cuts it; a kill
 *                        gives the step straight back, so kills chain. The heaviest hit-stop in the game.
 *   left mouse, far      the pistol: one bullet, one figure, any range (right mouse held: always the pistol).
 *                        A knife kill puts a round back.
 *   hold and let go      the long step: through a whole rank, every figure on the line.
 *   Space                the knife's guard, as in every fight: a shot that meets it goes back down its line; a
 *                        blow that meets it is answered. Without one coming it is his sidestep.
 *
 * A hit costs the chain and a stagger, never a life. The count to 114 is the figures; the chain is the run of
 * kills without being hit, and the music, the hall's lamps and the hit-stop answer it.
 * Feel numbers are ac.Charge* (his to set). ac.ChargeVent 0: the montage (the fallback) instead.
 */
UCLASS()
class ASCHARGED_API AACCharge : public AActor
{
	GENERATED_BODY()

public:
	AACCharge();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** ac.ChargeVent: the vent (1, default) or the montage (0). */
	static bool IsVent();
	static AACCharge* Get(const UObject* WorldContext);
	/** The scene begins: he stands at Start facing End; the firm is put in the hall. */
	static AACCharge* Begin(AActor* Director, AACPlayer* Player, const AActor* Start, const AActor* End);
	/** Input, from the controller: true when the charge took the press. */
	static bool Primary(const UObject* WorldContext);
	static bool Guard(const UObject* WorldContext);
	/** F (or the pad's top face): throw what he took off them. */
	static bool Throw(const UObject* WorldContext);
	/** Shift pressed: a dash. */
	static void Dash(const UObject* WorldContext);
	/** His scream on walking in: the whole hall turns on him at once. */
	static void Roar(const UObject* WorldContext);
	/** Q (his play: "a cool down based little super attack"): time slows and he goes through the nearest eight. */
	static bool Fury(const UObject* WorldContext);
	/** The dream judge's blow, the court's own (no clip: his arm solved to a block, the head raised and brought down
	 *  flat): starts it and returns the seconds to the block. */
	static float StrikeDream(const UObject* WorldContext);
	/** The scene's first moments (his play: "you just kinda summon in"): the hall's doors kicked open, he walks in out of
	 *  the light (ACChargeFilm.cpp). False with ac.ChargeEntrance 0. */
	static bool Enter(const UObject* WorldContext);
	/** True once: on the first frame after the entrance (at once without one). The film says his line then. */
	static bool TakeEntranceEnd(const UObject* WorldContext);
	/** The cut from the last of them to the gavel, shot by shot (his play: "our camera work and or cut timing or edit ...
	 *  isn't quite right"): returns the seconds to the gavel's blow. ac.ChargeEndEdit 0: the one shot of the judge. */
	static float EndEdit(const UObject* WorldContext);
	static bool EndEditOn();
	/** The line of fire, the hit and the chain: drawn over the picture by the HUD. */
	static void DrawOverlay(UCanvas* Canvas, const APawn* Him, class AACHUD* Hud = nullptr);

	int32 GetCount() const { return Count; }
	int32 GetChain() const { return Chain; }
	/** The 114th is down and its moment has been held. */
	bool IsDone() const { return bDone; }

private:
	enum class EMind : uint8 { Idle, Turning, Backing, Drawing, Aiming, Recover, Rushing, Winding, Waiting, Dead };
	enum class ERole : uint8 { Gun, Knife, Door, Sword, Shotgun, Heavy };
	enum class EKill : uint8 { Knife, Shot, Returned, Rank, Riposte, Blast, Skewer, Thrown, Count };
	enum class EMove : uint8 { None, Step, Rank, Stagger, Recoil, Dash };
	/** What is in his right hand: his pistol, or what he took off the firm. */
	enum class EArm : uint8 { Pistol, SawnOff, Sword };

	/** A weapon on the floor, glinting, his for walking over it. */
	struct FPickup
	{
		TWeakObjectPtr<class UStaticMeshComponent> Mesh;
		TWeakObjectPtr<class UPointLightComponent> Glint;
		EArm Kind = EArm::Sword;
		double At = 0.0;
	};
	/** A thrown weapon in flight: the sword carries whoever it meets to the first wall and sticks there. */
	struct FThrown
	{
		TWeakObjectPtr<class UStaticMeshComponent> Mesh;
		EArm Kind = EArm::Sword;
		FVector Dir = FVector::ForwardVector;
		float Left = 3000.0f;
		bool bFlying = true;
		double StuckAt = -1.0;
		TArray<int32> Carried;
		int32 Target = -1;   // the thrown shotgun flies at one figure
		TArray<FVector> Trail;   // where the blade has been, for its streak
		TArray<FVector4> Wake;   // rings of torn air it leaves behind it: where (xyz) and when (w, real seconds)
		double WakeAt = 0.0;
	};

	struct FMind
	{
		TWeakObjectPtr<AACCrowd> Body;
		ERole Role = ERole::Gun;
		EMind State = EMind::Idle;
		double StateAt = 0.0;     // game seconds the state began
		double AlertAt = -1.0;    // when it notices him (negative: not yet)
		float Wait = 0.0f;        // the state's length, chosen as it begins
		FVector Slide = FVector::ZeroVector;   // a body thrown by the blow slides on along it
		FVector Talk = FVector::ZeroVector;    // where its group stands (it faces in, talking)
		bool bFallHeard = false;
		bool bPaused = false;
		bool bReserve = false;    // spawned under the opening shot, waiting out of sight to come in
		bool bPutAway = false;    // a body long down and out of the picture, hidden
		bool bRagdoll = false;    // gone to physics (or settled on its fall clip)
		FVector Thrown = FVector::ZeroVector;
		bool bCarried = false;
		bool bLogged = false;
		bool bFar = false;
		int32 Health = 1;         // a heavy takes two        // far from him: animated at a low rate, feet still (the crowd's cost, measured)
		FVector Shove = FVector::ZeroVector;   // a living body knocked back by a kill beside it    // on a thrown sword, then dropped where it stuck
		float Eyes = 1.0f;
		double NudgedAt = -10.0;  // real seconds: a body on the floor is shoved once a moment, never stacked
		bool bSpoke = false;      // one shout each, at most
		bool bStriding = false;   // walking now (the legs on the walking clips, the pose held above the hips)
		uint8 StrideFrom = 0;     // the pose (EACPose) kept above the hips while it walks, and shown again when it stops
		double CutAt = -1.0;      // cut by his dash as he passed: it stands, held, until then, and falls with the rest of the line
		FVector CutDir = FVector::ForwardVector;
	};

	void Setup(AActor* InDirector, AACPlayer* InPlayer, const AActor* Start, const AActor* End);
	AACCrowd* Spawn(const FVector& At, float Yaw, ERole InRole, bool bAlerted, bool bReserve = false);
	void Report() const;
	void Rage(float Chance, bool bCry);
	void Burst(const TCHAR* What);
	// The firm's weapons, taken (ACChargeArms.cpp).
	ERole PickRole(float Depth) const;
	void DoThrow();
	void Blast();
	void FireBlast();
	void TakeUp(EArm Kind);
	void PutDown();
	void DropPickup(EArm Kind, const FVector& At);
	void TickArms(float DeltaSeconds);
	void Recoil(const FVector& Back, float Distance);
	class UStaticMesh* MeshOf(EArm Kind) const;
	void ShowTip(const TCHAR* Words, float Seconds);
	void Flourish(const FVector& Dir);
	void SpawnTableau();
	void Reinforce();
	FVector HallPoint(float Along, float Across) const;
	float AlongOf(const FVector& At) const;
	FVector ClampToHall(const FVector& At) const;

	// His verbs.
	void DoPrimary();
	void DoGuard();
	int32 FindStepTarget(float Within, float HalfAngle) const;
	int32 FindShotTarget(float HalfAngle) const;
	void BeginStep(int32 Target, float Length, bool bRank);
	void Shoot(int32 Target);
	void TickMove(float DeltaSeconds);
	void Struck(const FVector& From, bool bHeavy);

	// Theirs.
	void TickCrowd(float DeltaSeconds);
	void Kill(int32 Index, const FVector& Along, EKill Kind);
	void Alert(const FVector& Around, float Radius, float Delay);
	void SetState(FMind& Mind, EMind State, float Wait = 0.0f);
	int32 Busy(EMind State) const;
	FVector Muzzle(const AACCrowd* Body) const;

	void TickHall(float DeltaSeconds);
	void TickAuto(float DeltaSeconds);
	void TickCamera();
	double Now() const;

	TWeakObjectPtr<AActor> Director;
	TWeakObjectPtr<AACPlayer> Player;
	TArray<FMind> Minds;
	UPROPERTY() TObjectPtr<USpotLightComponent> FollowSpot;
	UPROPERTY() TObjectPtr<class UPhysicsAsset> CrowdPhysics[4];
	UPROPERTY() TArray<TObjectPtr<AACCrowd>> Bodies;   // kept alive while the scene lasts
	TArray<TWeakObjectPtr<AActor>> HiddenExtras;
	TArray<TWeakObjectPtr<class AStaticMeshActor>> Pillars;
	double CloseUntil = 0.0;
	bool bClosing = false;
	FVector EndLens = FVector::ZeroVector;   // the low shot on the 114th, fixed when it begins
	float PressEased = 0.0f;
	// The camera that reads the fight (his play: "the camera doesn't feel dynamic or intelligent"), eased values.
	float CamCrowd = 0.5f;         // 0: chasing loose ones, 1: packed round him
	FVector CamLead = FVector::ZeroVector;   // the camera's centre led ahead of him (world, cm)
	float TightEased = 0.0f;   // the camera held close while he moves fast   // how hemmed in he is, eased: the camera rides back and up
	int32 StartArm = 0;
	double ReAimAt = 0.0;
	/** A cut, drawn over the picture for a tenth of a second: the ink look's way of saying "cut" (no blood). */
	struct FSlash { FVector At = FVector::ZeroVector; FVector Dir = FVector::ForwardVector; double When = 0.0; bool bSword = false; };
	TArray<FSlash> Slashes;
	bool bDashCut = false;     // this dash passes through a line of them
	int32 DashCuts = 0;
	double AutoDashCutAt = 0.0;   // the test hand
	double CountPulseAt = -100.0;          // real seconds of the last kill: the count flashes
	TArray<double> RecentKills;            // real seconds, for the tally of a many-at-once
	int32 TallyShown = 0;
	double TallyAt = -100.0;       // the montage's crowd, put away while the vent plays

	struct FLamp { TWeakObjectPtr<ALight> Light; float Base = 0.0f; float Along = 0.0f; double DieAt = -1.0; bool bHeard = false; bool bShadows = true; };
	TArray<FLamp> Lamps;

	FVector Origin = FVector::ZeroVector;   // the hall's start mark
	FVector Forward = FVector::ForwardVector;
	FVector Right = FVector::RightVector;
	float Length = 5000.0f;                 // start mark to end mark
	float HalfWidth = 520.0f;
	float FloorZ = 0.0f;

	int32 Count = 0;
	int32 Chain = 0;
	int32 BestChain = 0;
	int32 Spawned = 0;
	int32 Rounds = 6;
	int32 DoorIndex = -1;
	bool bDone = false;
	double DoneAt = -1.0;
	double LastKillAt = -100.0;
	double StepReadyAt = 0.0;
	double ParryUntil = -100.0;
	double ParryLockUntil = -100.0;
	double HitAt = -100.0;                  // real seconds, for the HUD's flash
	double PressAt = -100.0;                // the left button went down (real seconds)
	bool bHolding = false;
	bool bFlourishReady = false;            // the chain has earned the flourish: the next step's kill turns through all round him
	int32 Flourishes = 0;
	bool bBuffered = false;
	bool bThrowBuffered = false;                 // a press made mid-step, obeyed as he comes out of it
	double ReinforceAt = -10.0;
	int32 SavedMaxHealth = 5;
	float SavedMinPhysicsStep = -1.0f;
	int32 HitsTaken = 0;
	int32 AutoParried = 0;
	int32 HeaviesStaggered = 0;
	double RageAt = -100.0;
	UPROPERTY() TObjectPtr<class UPointLightComponent> KillLight;   // a flash where a body is cut
	/** His play: the scene in black and white, only the blood red (ac.ChargeMono). The blood in a key green that the
	 *  post-process turns red (Handoff/charge/make_charge_look.py makes both). */
	UPROPERTY() TObjectPtr<class UNiagaraSystem> MonoBlood;
	UPROPERTY() TObjectPtr<class APostProcessVolume> Mono;
	double KillLightAt = -100.0;
	UPROPERTY() TObjectPtr<class UPointLightComponent> HisLight;   // rides with him on the lens side: figures only, so he is never a silhouette in a press
	double FlareAt = -100.0;               // the hall's lamps flare (the flourish) or pulse (every tenth of a chain)
	float FlareStrength = 0.0f;
	void React(const FVector& At, float Radius, float Push, bool bHeavy);
	bool Spaced(const TCHAR* Kind, double Gap);
	/** Blood where a blade or a bullet lands (his play: "a lot more blood"; brief, nothing stays). */
	void Bleed(const FVector& At, const FVector& Dir, int32 Drops, float Speed);
	/** One of his screamed lines in the fight ("I loved her!"), never two near each other. */
	bool Bark();
	/** The music bed at a level, kept under his screamed lines while one plays. */
	void SetMusic(float Level, float Fade);
	float MusicWant = 0.5f;
	double DuckUntil = 0.0;
	int32 BarksSaid = 0;
	/** Sound effects under one of his lines step back (his play: "some sound effects feel a tad too loud"). */
	float SfxLevel() const;
	double SubtitleUntil = 0.0;
	FString SubtitleShown;
	double LaughAt = -100.0;
	double AutoParryAt = -100.0;
	int32 LedgerFrom = 0;
	void DoSuper();
	void TickSuper();
	TArray<int32> SuperQueue;
	TArray<int32> SuperMarked;
	double SuperStepAt = 0.0;
	double SuperReadyAt = 0.0;
	double SuperAt = -100.0;
	bool bSuper = false;
	int32 Supers = 0;
	int32 FlashSteps = 0;
	double ArmAt = -100.0;
	/** The dream judge's gavel struck as the court's is (his play: "the hammer orientation is completely wrong in the
	 *  dream sequence"): the head held to a block on his bench, raised and brought down, a face meeting it. */
	TWeakObjectPtr<class AACFighter> DreamJudge;
	TWeakObjectPtr<AActor> DreamBlock;
	bool bDreamResting = false;
	double DreamStrikeAt = -1.0;   // real seconds: when the dream judge began to raise the gavel (-1: not yet)
	void TickDreamGavel();
	double KnifeLeftUntil = -100.0;   // game seconds: the knife in his left hand for a parry (its deflect is the left arm's)
	bool Laugh();
	/** A cry from one of the firm as it is cut down, in its own voice (his play: "sounds of people dying"). */
	void FirmDies(int32 Index);
	/** Blood on the floor (his play: "drop on the ground and stay and bleed around"): drops where the spray lands, a pool
	 *  that spreads under each body once it lies still; every stain fades after ac.ChargeStainLife (rated for teens). */
	struct FStain { TWeakObjectPtr<class UDecalComponent> Decal; double Born = 0.0; float Grow = 0.2f; float From = 0.2f; };
	TArray<FStain> Stains;
	struct FPoolDue { int32 Index = -1; double At = 0.0; };
	TArray<FPoolDue> PoolsDue;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> StainMat;
	void Stain(const FVector& At, float Radius, float Delay, float Grow, float From);
	void TickStains();
	int32 ShoutsSaid = 0;
	double BarkAt = -100.0;
	TArray<int32> BarkBag;
	/** A shout from one of the firm, in a voice for its body. */
	void FirmShout(int32 Index);
	double RoarAt = -100.0;
	/** The firm walks when it moves (the walking clips under the pose it holds). */
	void TickStrides(float DeltaSeconds);
	/** The dead on the floor are moved by what he does among them: shoved along Dir, stronger nearer At. */
	void NudgeDead(const FVector& At, float Radius, const FVector& Dir, float Speed);
	TMap<FString, double> SoundAt;
	int32 KillsBy[static_cast<int32>(EKill::Count)] = {};
	EArm Arm = EArm::Pistol;
	int32 Shells = 0;
	TArray<FPickup> Pickups;
	TArray<FThrown> Throws;
	UPROPERTY() TObjectPtr<class UStaticMesh> SawnOffMesh;
	UPROPERTY() TObjectPtr<class UStaticMesh> SwordMesh;
	float Punch = 0.0f;                     // the lens kicks wide on a kill and settles (degrees)
	double TipUntil = 0.0;
	bool bTaughtSword = false;
	bool bTaughtSawnOff = false;
	bool bTaughtKeys = false;
	double HisFrom = 0.0;
	double HintUntil = 0.0;
	double GunOutUntil = -100.0;
	double BlastAt = 0.0;
	double AimHeldAt = 0.0;   // a blast on its way: the gun up first      // real seconds the camera became his
	FString TakeLine;
	int32 SwordTurn = 0;
	double BeganReal = 0.0;
	int32 BurstLeft = 0;
	FString BurstName;
	TMap<FString, int32> BurstsOf;

	EMove Move = EMove::None;
	double MoveAt = 0.0;
	float MoveTime = 0.1f;
	FVector MoveFrom = FVector::ZeroVector;
	FVector MoveTo = FVector::ZeroVector;
	TArray<int32> MoveVictims;              // cut as he passes them
	int32 MoveTarget = -1;

	double AutoNextAt = 0.0;
	double AutoRankAt = 0.0;
	double AutoThrowAt = 6.0;
	double AutoPickupSince = 0.0;
	double AutoPickupGiveUpUntil = 0.0;
	const void* AutoPickupFor = nullptr;
	double DashReadyAt = 0.0;
	FVector LastHimAt = FVector::ZeroVector;
	FVector HimHeading = FVector::ZeroVector;   // where his feet have been taking him (for the dash)
	bool bAuto = false;
	float KickedArm = 0.0f;

	// The film's own pictures (ACChargeFilm.cpp).
	UPROPERTY() TObjectPtr<class ACameraActor> FilmCam;
	int32 FilmShot = -1;
	void FilmCut(const FVector& From, const FVector& At, float Fov, int32 Shot);
	void HideNearLens(const FVector& Lens, const FVector& Subject);
	void DrawFilm(UCanvas* Canvas, float S) const;
	// his entrance
	UPROPERTY() TObjectPtr<class AStaticMeshActor> DoorL;
	UPROPERTY() TObjectPtr<class AStaticMeshActor> DoorR;
	UPROPERTY() TObjectPtr<class AStaticMeshActor> DoorGlow;
	UPROPERTY() TObjectPtr<USpotLightComponent> DoorLight;
	double EnterAt = -1.0;
	double ToldAt = 0.0;
	double DoorFlashAt = -100.0;
	float EnteredT = 0.0f;
	bool bEntered = false;
	bool bEntranceTold = false;
	bool bDoorBanged = false;
	void TickEntrance();
	// the fury as a held breath: 1 marking, 2 cutting, 3 still, 4 falling
	int32 FuryPhase = 0;
	double FuryPhaseAt = 0.0;
	int32 FuryNext = 0;
	bool bFurySheathed = false;
	TArray<int32> FuryOrder;
	TArray<double> FuryMarkAt;
	TArray<double> FuryCutAt;
	TArray<FVector> FuryPath;
	void DoFury();
	void TickFury();
	// the end
	double EditAt = -1.0;
	FVector EditFrom = FVector::ZeroVector;
	bool bEditPlaced = false;
	bool bEditStepped = false;
	float DreamHangNow = 0.10f;   // the dream gavel held high: short in the old one shot, long in the edit
	void TickEdit();
	// more of them than the count (his play: "I just feel like the fight ends too soon"): ac.ChargeMore
	int32 Felled = 0;
	bool bEndByGun = false;          // the last of them was shot: the end shot looks down his arm at it
	FVector EndTarget = FVector::ZeroVector;
	double EndSlowAt = 0.0;          // real seconds: the shot's slow beat, once his arm is out
	int32 Total = 141;
};
