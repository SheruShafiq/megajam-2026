#include "ACDirector.h"
#include "ACCharge.h"

#include "ACLaunch.h"
#include "ACMenuSurface.h"
#include "Components/StaticMeshComponent.h"
#include "Components/LocalLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "AudioDevice.h"
#include "PipelineStateCache.h"
#include "ShaderPipelineCache.h"
#include "ACUpscale.h"

#include "ACCombatSubsystem.h"
#include "ACEnemy.h"
#include "ACExtra.h"
#include "ACFire.h"
#include "ACGameMode.h"
#include "ACPlayer.h"
#include "ACAnim.h"
#include "Components/PointLightComponent.h"
#include "ACSettings.h"
#include "ACSoundBank.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "ACTuning.h"
#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/PostProcessVolume.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"

AACDirector::AACDirector()
{
	PrimaryActorTick.bCanEverTick = true;
}

// Set when he walks through the bedroom door at the end of the kitchen: the first duel then begins where he stands.
static bool GWalkedIntoDuelOne = false;

// His play, Nov 15 evening: "the left mouse click happens by itself, I don't get to shoot Vee" (and Axon). The exhibits
// still fire at their own time if he never does (idea 78), but only this long after the prompt first shows, not as it
// shows (Vee's window was 0.36 s, Axon's none). 0: they wait for his click for ever.
static TAutoConsoleVariable<float> CVarACExhibitWait(TEXT("ac.ExhibitWait"), 6.0f, TEXT("Seconds an exhibit's LMB prompt waits for his shot before it fires by itself (0: never)."));
// (on the step's own clock, which stops while the film is held: on real time, a pause of more than the wait let the
// exhibit fire the moment he let the film go, "Esc continue shot her again", his play, Nov 15 night)
static float GExhibitAskedAt = -1.0f;

static bool ExhibitFiresItself(float StepNow)
{
	if (GExhibitAskedAt < 0.0f)
	{
		GExhibitAskedAt = StepNow;
	}
	const float Wait = CVarACExhibitWait.GetValueOnGameThread();
	return Wait > 0.0f && StepNow - GExhibitAskedAt >= Wait;
}

// His play, Nov 15 evening: "why's Vee looking away" in the court's exhibit: in his package she faced the camera, a quarter
// turn off him (in the editor she faces him). Her facing is now set toward him on every frame of the exhibit, so nothing
// that turns a body afterwards can take her off him; this adds to it (degrees).
static TAutoConsoleVariable<float> CVarACVeeKneelTurn(TEXT("ac.VeeKneelTurn"), 0.0f, TEXT("Degrees added to Vee's facing in the court's exhibit of her on her knees (0: square to him)."));

// His play, Nov 15 evening ("maybe he's walking away"): 1, the burning house's exhibit ends with him walking out of the
// picture; 0, the old held walking pose.
static TAutoConsoleVariable<int32> CVarACFrag3Walk(TEXT("ac.Frag3Walk"), 0, TEXT("1: in the court's exhibit of the burning house he walks away on F. 0: the old held pose."));
static FVector Frag3Away = FVector::ZeroVector;

// His play, Nov 15 evening: the roof's fight with Axon was over in two moves. His strength there (he gives up at 2).
static TAutoConsoleVariable<float> CVarACRoofAxon(TEXT("ac.RoofAxon"), 10.0f, TEXT("Axon's strength on the roof (he gives up at 2; a shot is 1, a bullet knocked back 2). Was 5."));

static TAutoConsoleVariable<int32> CVarACVeeKneelClip(TEXT("ac.VeeKneelClip"), 1, TEXT("1: Vee's exhibit holds the kneeling clip's last frame. 0: the keyed Plead pose (his play, Nov 15 evening: 'her arms are just doing a giant forward V')."));
static TAutoConsoleVariable<float> CVarACVeeKneelPkgTurn(TEXT("ac.VeeKneelPkgTurn"), 30.0f, TEXT("Degrees added to Vee's kneeling facing in a packaged build only. Seen in the package at -90, 0, 30, 50, 90 and 180 (Nov 15 night): 0 is three-quarters to the camera, 90 faces the window, 30 is her profile toward him."));

// His play, Nov 15 evening (the roof "too bland"): 0 takes the drizzle off the roof again.
static TAutoConsoleVariable<int32> CVarACRoofRain(TEXT("ac.RoofRain"), 1, TEXT("1: the street's drizzle over the roof's fight and Axon's fall. 0: dry, as before."));

void AACDirector::BeginPlay()
{
	Super::BeginPlay();
	LastReal = FPlatformTime::Seconds();
	for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("Wife")))
		{
			Wife = *It;
		}
		if (It->ActorHasTag(TEXT("Brother")))
		{
			Brother = *It;
		}
	}
	for (TActorIterator<AACExtra> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("Judge")))
		{
			Judge = *It;
		}
		if (It->ActorHasTag(TEXT("DreamJudge")))
		{
			DreamJudge = *It;
		}
		if (It->ActorHasTag(TEXT("Crowd")))
		{
			Crowd.Add(*It);
			CrowdHome.Add(It->GetActorTransform());
		}
	}
	UACSoundBank::WarmAll(this);
	bAutoPlay = FParse::Param(FCommandLine::Get(), TEXT("ACAutoPlay"));
	bAutoShots = FParse::Param(FCommandLine::Get(), TEXT("ACAutoShots"));
	bAutoQuit = FParse::Param(FCommandLine::Get(), TEXT("ACAutoQuit"));
	int32 Reaction = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("ACAutoHuman="), Reaction))
	{
		CVarACAutoHuman->Set(Reaction, ECVF_SetByConsole);   // the hand with nerves, in a packaged build
	}
	// A map without a court is a rehearsal room. A packaged build can be started at a beat: -ACBeat=11
	int32 Wish = CVarACBeat.GetValueOnGameThread();
	FParse::Value(FCommandLine::Get(), TEXT("ACBeat="), Wish);
	LastBeatWish = Wish;
	const bool bFilmMap = Find(TEXT("Shot_CourtWide")) != nullptr;
	const EACBeat First = Wish >= 0 && Wish < static_cast<int32>(EACBeat::Count) ? static_cast<EACBeat>(Wish) : (bFilmMap ? EACBeat::Title : EACBeat::Rehearsal);
	// A launch that came through the boot map prepares this map under the title before anything is asked of the
	// player. In the editor the film starts at once (ac.WarmUp 1 runs the preparation there, for looking at it).
	static const TAutoConsoleVariable<int32> CVarWarmUp(TEXT("ac.WarmUp"), 0, TEXT("Testing: 1 runs the launch's preparation at play start in the editor too."));
	FACLaunch& Launch = FACLaunch::Get();
	if (bFilmMap && (Launch.bBooted || CVarWarmUp.GetValueOnGameThread() != 0))
	{
		Launch.bBooted = false;   // once a process
		bWarming = true;
		AfterWarm = static_cast<int32>(First);
		Warm01 = 0.0f;
		TitleRule01 = 1.0f;
		GoTo(EACBeat::Title);
	}
	else
	{
		GoTo(First);
	}
}

void AACDirector::StagePreview(const FString& Kind)
{
	// Every scene the settings show is in the exhibit room, which is in no scene of the film (no spoilers for
	// someone who sets the game up before playing it). Its two figures have no faces and are always there.
	PreviewKind = Kind;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	SetFire(Kind == TEXT("fire"));
	AACFighter* A = Cast<AACFighter>(Find(TEXT("ShowA")));
	AACFighter* B = Cast<AACFighter>(Find(TEXT("ShowB")));
	if (A)
	{
		A->Hold(EACHeld::None, EACHeld::KnifeForward);
	}
	if (B)
	{
		B->Hold(EACHeld::Pistol, EACHeld::None);
	}
	if (Kind == TEXT("court")) { Cut(TEXT("Shot_Show_Shaft"), TEXT("Mark_Show_Centre")); }
	else if (Kind == TEXT("bench")) { Cut(TEXT("Shot_Menu"), TEXT("Mark_Judge")); }
	else if (Kind == TEXT("bedroom")) { Cut(TEXT("Shot_Show_Close"), TEXT("Mark_Show_Centre")); }
	else if (Kind == TEXT("roof")) { Cut(TEXT("Shot_Show_Mirror"), TEXT("Mark_Show_Centre")); }
	else if (Kind == TEXT("fire")) { Cut(TEXT("Shot_Show_Fire"), TEXT("Mark_Show_Centre")); }
	else if ((Kind == TEXT("orbit") || Kind == TEXT("spin")) && PC)
	{
		// A camera that walks round the two of them: light, shadow and movement from every side.
		if (!PreviewCam)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			PreviewCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Params);
			if (PreviewCam)
			{
				PreviewCam->GetCameraComponent()->SetFieldOfView(56.0f);
				PreviewCam->GetCameraComponent()->SetConstraintAspectRatio(false);
			}
		}
		if (PreviewCam)
		{
			bOwnsCamera = true;
			if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
			{
				Combat->SetFilmHoldsCamera(true);
				Combat->RestoreWalls();
			}
			PC->SetViewTarget(PreviewCam);
		}
	}
	if (Beat == EACBeat::Title)
	{
		Black = 0.0f;
	}
}

void AACDirector::EndPreview()
{
	if (PreviewKind.IsEmpty())
	{
		return;
	}
	PreviewKind.Reset();
	SetFire(false);
	if (Beat == EACBeat::Title)
	{
		bMenuScene = false;   // the bench again, cut to afresh
	}
}


namespace
{
	const float StrikeLands = 0.50f;   // was 0.62 (his note 1, Nov 14: the three strikes a little faster)   // seconds from the judge beginning to raise the gavel to its head meeting the block
	// The gavel is heard when its head meets the block (the human, Nov 13: "the gavel still has no sfx": a strike seen
	// off the story's own cue landed silent). The story's cue (AACDirector::Gavel) and the landing are one sound:
	// whichever comes second within this window is not played again.
	double GLastGavelHeard = -100.0;
	double GLastStrikeHeard = -100.0;   // the strike (by its start time) whose landing has been heard
	const double GavelOneSound = 0.35;
}

static FAutoConsoleCommandWithWorld GACStrikeCommand(
	TEXT("ac.Strike"), TEXT("Testing: the judge brings the gavel down now."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		const AACGameMode* GameMode = World ? World->GetAuthGameMode<AACGameMode>() : nullptr;
		if (AACDirector* Director = GameMode ? GameMode->GetDirector() : nullptr)
		{
			Director->StrikeNow();
		}
	}));

static FAutoConsoleCommandWithWorld GACPressCommand(
	TEXT("ac.Press"), TEXT("Testing: the film's button, as F (open a door, talk, go on)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		const AACGameMode* GameMode = World ? World->GetAuthGameMode<AACGameMode>() : nullptr;
		if (AACDirector* Director = GameMode ? GameMode->GetDirector() : nullptr)
		{
			Director->OnButton();
		}
	}));

void AACDirector::AimExhibit(const AActor* Target, float ApartWanted)
{
	AACPlayer* Player = Accused();
	// His note 14 (Nov 13 night): the exhibit is his to fire. Over his shoulder, pistol up, the crosshair already on her
	// (or him); he can look, not walk; firing cuts away and the court implies the rest.
	if (!Player || !Target)
	{
		return;
	}
	Player->Hold(EACHeld::Pistol, EACHeld::None);
	Player->SetAgency(EACAgency::None);   // not a fight: in one, she would get up off her knees and come at him
	Player->bForceAim = true;
	ExhibitTarget = Target;
	// over the shoulder at a little more than arm's length: two metres and a half back from the mark, along the line
	{
		const FVector Away = (Player->GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D();
		const float Apart = ApartWanted > 0.0f ? ApartWanted
			: (Target == Wife.Get() ? 95.0f : FMath::Max(FVector::Dist2D(Player->GetActorLocation(), Target->GetActorLocation()), 280.0f));
		const FVector From = Target->GetActorLocation() + Away * Apart;
		Player->SetActorLocation(FVector(From.X, From.Y, Player->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	}
	CutToPlayer();
	bBars = true;   // still the court's picture
	AimAtExhibit();
}

void AACDirector::FrameTwoShot(const AActor* Him, const AActor* Her)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const ACharacter* Body = Cast<ACharacter>(Him);
	if (!PC || !Him || !Her || !Body)
	{
		return;
	}
	if (!PreviewCam)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		PreviewCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Params);
	}
	if (!PreviewCam)
	{
		return;
	}
	const float Feet = Him->GetActorLocation().Z - Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Ahead = (Her->GetActorLocation() - Him->GetActorLocation()).GetSafeNormal2D();   // his facing
	const FVector HisRight = FVector::CrossProduct(FVector::UpVector, Ahead);
	const FVector Middle = (Him->GetActorLocation() + Her->GetActorLocation()) * 0.5f;
	const FVector Look(Middle.X, Middle.Y, Feet + 118.0f);
	// From his gun side, a little past her, low (a man standing over a kneeling woman, seen from near the floor): both
	// faces, his arm and the pistol between them. The side with more room wins; a wall pulls the camera in.
	// Walls by what can be seen (a stage wall lets the shoulder camera through, so the camera channel would put this
	// one outside the room), a ball of 20 cm so it never sits in a wall's face; several angles, the roomiest wins.
	FCollisionQueryParams Query(SCENE_QUERY_STAT(TwoShot), false);
	Query.AddIgnoredActor(Him);
	Query.AddIgnoredActor(Her);
	FVector Best = FVector::ZeroVector;
	float BestRoom = -1.0f;
	for (const float Side : { 1.0f, -1.0f })
	{
		for (const float Past : { 70.0f, 0.0f, 160.0f, -90.0f })
		{
			const FVector Want = Look + (HisRight * Side * 380.0f + Ahead * Past).GetSafeNormal2D() * 385.0f + FVector(0, 0, -30.0f);
			FHitResult Hit;
			FVector At = Want;
			if (GetWorld()->SweepSingleByChannel(Hit, Look, Want, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(20.0f), Query))
			{
				At = Hit.bStartPenetrating ? Look : Hit.Location;
			}
			// and anything standing between them and the camera that a trace does not see (the roof's stairhead stops no
			// trace: his second play, Axon's exhibit was a shot of its door)
			for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
			{
				const FBox Box = It->GetComponentsBoundingBox();
				const FVector Size = Box.GetSize();
				if (Size.GetMax() > 1500.0f || Box.Max.Z < Look.Z - 40.0f || Box.IsInside(Look) || !It->GetRootComponent() || !It->GetRootComponent()->IsVisible())
				{
					continue;   // the sky, floors and grounds, low things, what they stand in
				}
				FVector HitAt, HitNormal;
				float Time = 0.0f;
				if (FMath::LineExtentBoxIntersection(Box, Look, At, FVector(15.0f), HitAt, HitNormal, Time))
				{
					At = Look + (At - Look) * FMath::Max(Time - 0.05f, 0.0f);
				}
			}
			// his gun side and the angle past her a little preferred; otherwise the most room
			const float Room = FVector::Dist(At, Look) + (Side > 0.0f ? 30.0f : 0.0f) + (Past == 70.0f ? 20.0f : 0.0f);
			if (Room > BestRoom)
			{
				BestRoom = Room;
				Best = At;
			}
		}
	}
	const float Distance = FMath::Max(FVector::Dist(Best, Look), 120.0f);
	// wide enough for the two of them and a margin (Axon stands 3.2 m off on the roof: both fell outside a 3 m frame)
	const float HalfWide = FMath::Max(150.0f, FVector::Dist2D(Him->GetActorLocation(), Her->GetActorLocation()) * 0.5f + 150.0f);
	PreviewCam->GetCameraComponent()->SetFieldOfView(FMath::Clamp(2.0f * FMath::RadiansToDegrees(FMath::Atan(HalfWide / Distance)), 40.0f, 85.0f));
	PreviewCam->GetCameraComponent()->SetConstraintAspectRatio(false);
	PreviewCam->SetActorLocationAndRotation(Best, (Look - Best).Rotation());
	bOwnsCamera = true;
	bBars = true;
	if (UACCombatSubsystem* Walls = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Walls->SetFilmHoldsCamera(true);
	}
	PC->SetViewTarget(PreviewCam);
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->SetGameCameraCutThisFrame();
	}
}

void AACDirector::AimAtExhibit()
{
	AACPlayer* Player = Accused();
	const AActor* Target = ExhibitTarget.Get();
	if (!Player || !Target)
	{
		return;
	}
	if (AController* Hands = Player->GetController())
	{
		// the chest, by height above the feet: she kneels (her clip is not yet in the bones when this is first set)
		const ACharacter* Body = Cast<ACharacter>(Target);
		const float Feet = Body ? Target->GetActorLocation().Z - Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : Target->GetActorLocation().Z;
		const FVector Chest(Target->GetActorLocation().X, Target->GetActorLocation().Y, Feet + (Target == Wife.Get() ? 72.0f : 128.0f));
		// the pistol in his hand turns to the one he holds it on (his second play: it pointed at the floor)
		if (const ACharacter* Held = Cast<ACharacter>(Target))
		{
			Player->ForcedAimAt = Held->GetMesh() && Held->GetMesh()->GetBoneIndex(TEXT("head")) != INDEX_NONE ? Held->GetMesh()->GetBoneLocation(TEXT("head")) : Chest;
		}
		// from the camera (over his right shoulder with the pistol up, about half a metre out), so the crosshair is on her
		const FVector Flat = (Chest - Player->GetActorLocation()).GetSafeNormal2D();
		const FVector Eye = Player->GetActorLocation() + FVector(0, 0, 106.0f) + FVector::CrossProduct(FVector::UpVector, Flat) * 58.0f - Flat * 165.0f;
		Player->SetActorRotation(FRotator(0, (Chest - Eye).Rotation().Yaw, 0));
		Hands->SetControlRotation((Chest - Eye).Rotation());
	}
}

void AACDirector::CloseOnGavel()
{
	// The opening's shot (CourtOpen): from the public's side of the bench, low, a little to his left: the block, the
	// gavel's head on it, his hand behind.
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !Judge)
	{
		return;
	}
	if (!PreviewCam)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		PreviewCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Params);
	}
	if (!PreviewCam)
	{
		return;
	}
	const FVector Ahead = Judge->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Ahead);
	PreviewCam->GetCameraComponent()->SetFieldOfView(36.0f);
	PreviewCam->GetCameraComponent()->SetConstraintAspectRatio(false);
	// a touch wider and higher than the opening, so the gavel's rise stays in the frame
	const FVector From = BenchBlockTop + Ahead * 110.0f - Right * 50.0f + FVector(0, 0, 32.0f);
	PreviewCam->SetActorLocationAndRotation(From, (BenchBlockTop + FVector(0, 0, 22.0f) - Ahead * 8.0f - From).Rotation());
	bOwnsCamera = true;
	bBars = true;
	if (UACCombatSubsystem* Walls = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Walls->SetFilmHoldsCamera(true);
	}
	PC->SetViewTarget(PreviewCam);
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->SetGameCameraCutThisFrame();
	}
}

void AACDirector::StartDuelOne()
{
	AACPlayer* Player = Accused();
	if (!Player || !Wife)
	{
		return;
	}
	bAmbush = false;
	StepIndex = 0;      // the ambush used the steps; the fight counts its own from the start (it never ended without this)
	StepTime = 0.0f;
	Player->SetAgency(EACAgency::Fight);
	Player->bGunAllowed = false;      // he will not raise it at her
	Player->bMeterEnabled = false;
	Wife->SetDormant(false);
	Wife->BeginPhaseOne();
	if (AACGameMode* GameMode = GetWorld()->GetAuthGameMode<AACGameMode>())
	{
		GameMode->SetCheckpoint(Player->GetActorTransform());
	}
}

void AACDirector::TickAmbush(float Step)
{
	AACPlayer* Player = Accused();
	// His note 23: the washstand, her attack from behind (scripted, once), his push; then the fight.
	const AActor* Wash = Find(TEXT("Mark_BedWash"));
	if (!Player || !Wife || !Wash)
	{
		StartDuelOne();
		return;
	}
	const FVector Here = Player->GetActorLocation();
	// the water, as his hands reach his face (the wash clip: about 1.4 s and 2.4 s in)
	if (StepIndex == 1 && ((StepTime >= 1.4f && StepTime - Step < 1.4f) || (StepTime >= 2.4f && StepTime - Step < 2.4f)))
	{
		UACSoundBank::Play(this, TEXT("splash"), 0.32f, 1.0f, 0.06f);   // 0.7 was too loud (his second play)
		// and the water itself, from his hands (his second play: "a particle effect on the sink for water")
		static UNiagaraSystem* Water = []() { UNiagaraSystem* Found = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Water.NS_Water"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (Found) { Found->AddToRoot(); } return Found; }();   // rooted once: a raw static dangled after a collection (claude-fg's crash report, Nov 15)
		if (Water && Player->GetMesh())
		{
			const FVector Hands = (Player->GetMesh()->GetBoneLocation(TEXT("hand_l")) + Player->GetMesh()->GetBoneLocation(TEXT("hand_r"))) * 0.5f;
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Water, Hands, FRotator(70.0f, Player->GetActorRotation().Yaw, 0.0f));
		}
	}
	// Told in sound (idea 69): the office has rung twice tonight (Axon said so in the kitchen). As he comes in, the
	// telephone rings a third time down in the hall and rings out: nobody picks it up, they are both on their way up.
	// At the basin a board behind him gives, a second and a half before her blow: an attentive player turns round.
	if (StepIndex == 0 && StepTime >= 1.2f && StepTime - Step < 1.2f)
	{
		if (Find(TEXT("Mark_HomeHall")))
		{
			// heard through a floor: low and muffled. The file's bell is at 1.3-1.6 kHz and most of its energy at 8-12 kHz;
			// played flat in his ear at x1.9 it was the "bizarre screeching" at the basin (his play, Nov 15)
			if (UAudioComponent* Downstairs = UACSoundBank::PlayHeld(this, TEXT("phone_ring"), 0.11f))
			{
				Downstairs->SetLowPassFilterEnabled(true);
				Downstairs->SetLowPassFilterFrequency(1100.0f);   // Nov 15 evening: still a screech at 2.6 kHz ("also plays")
			}
			StageDirection(TEXT("(downstairs, the telephone)"));
		}
	}
	if (StepIndex == 1 && StepTime >= 1.9f && StepTime - Step < 1.9f)
	{
		UACSoundBank::Play(this, TEXT("stair_creak"), 0.4f, 1.0f, 0.04f);   // close behind him: the room's door is 9 m off
		if (UAudioComponent* Water = WashWater.Get())
		{
			Water->FadeOut(0.3f, 0.0f);   // A10: the water stops as she comes
		}
		StageDirection(TEXT("(a board, behind him)"));

	}
	if (StepIndex == 0)
	{
		GoalMarker = Wash->GetActorLocation() + FVector(0, 0, 120.0f);
		GoalLabel = TEXT("Wash");
		Hint = TEXT("W A S D walk   MOUSE look");
		if (FVector::Dist2D(Here, Wash->GetActorLocation()) < 110.0f && Pressed(TEXT("F  wash")))
		{
			GoalLabel.Reset();
			Hint.Reset();
			Player->SetAgency(EACAgency::None);
			Player->SetActorRotation(Wash->GetActorRotation());
			UACSoundBank::Play(this, TEXT("cloth"), 0.5f);
			// A10 (his second play: "a tap and running water"; claude-sound's water_run): a washstand has no tap, so the jug's
			// pour runs on while he washes, and stops as the board gives behind him
			WashWater = UACSoundBank::PlayHeld(this, TEXT("water_run"), 0.55f);
			if (!WashWater.IsValid())
			{
				UACSoundBank::Play(this, TEXT("jug_pour"), 0.45f);
			}
			if (UNiagaraSystem* Pour = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Water.NS_Water"), nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				// into the washstand's basin on the dresser (his play, Nov 15 evening: "how am I able to wash my face inside my
				// bedroom": there was no basin, and the water fell at his shins)
				const FVector Bowl = Wash->GetActorLocation() + Wash->GetActorForwardVector() * 62.0f + FVector(0.0f, 0.0f, 104.0f);
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Pour, Bowl, FRotator(80.0f, 0.0f, 0.0f));
			}
			// he washes his face (his note 22; generated video): bends to the basin, splashes twice, stays leaning; with
			// empty hands (his second play: the knife was in his fist at the basin), the knife back at his push
			WashHeldLeft = static_cast<uint8>(Player->GetHeldLeft());
			WashHeldRight = static_cast<uint8>(Player->GetHeldRight());
			Player->Hold(EACHeld::None, EACHeld::None);
			if (Player->EnsureClip(TEXT("Vid_ClydeWash")))
			{
				Player->PlayClip(TEXT("Vid_ClydeWash"), 0.3f, 0.3f, true);
			}
			NextStep();
		}
	}
	else if (StepIndex == 1 && !After(3.4f))
	{
		// His play, Nov 15 evening: "we need some rushing upstairs sound effects". Under the water, her feet come up the
		// stairs fast and light, then the landing's board: he hears her before he sees her.
		const auto Crossed = [this, Step](float Seconds) { return StepTime >= Seconds && StepTime - Step < Seconds; };
		static const float Feet[] = { 1.55f, 1.78f, 1.98f, 2.16f, 2.33f, 2.5f, 2.66f };
		for (int32 Foot = 0; Foot < UE_ARRAY_COUNT(Feet); ++Foot)
		{
			if (Crossed(Feet[Foot]))
			{
				UACSoundBank::Play(this, Foot % 2 ? TEXT("step_wood2") : TEXT("step"), 0.16f + 0.035f * Foot, 1.08f, 0.04f);
			}
		}
		if (Crossed(2.85f))
		{
			UACSoundBank::Play(this, TEXT("stair_creak"), 0.4f);
		}
	}
	else if (StepIndex == 1 && After(3.4f))
	{
		// (after his second splash, as he leans on the basin) She is behind him: a board gives under her, the knife comes out.
		const FVector Ahead = Player->GetActorForwardVector().GetSafeNormal2D();
		const FVector Behind = Here - Ahead * 95.0f;
		Wife->SetDormant(false);
		Wife->SetActorLocationAndRotation(FVector(Behind.X, Behind.Y, Here.Z), Ahead.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
		Wife->Hold(EACHeld::KnifeForward, EACHeld::None);
		UACSoundBank::Play(this, TEXT("step_wood2"), 0.55f, 0.9f);   // the board the comment always promised (his note 22)
		UACSoundBank::Play(this, TEXT("knife_draw"), 0.22f);   // was 0.7: with its level gain it rang out at x7, a scrape at 8 kHz (Nov 15)
		Wife->PlayClip(TEXT("Atk_Thrust_K"), 0.08f, 0.2f, true) || Wife->PlayClip(TEXT("Atk_Thrust"), 0.08f, 0.2f, true);
		NextStep();
	}
	else if (StepIndex == 2 && After(0.45f))
	{
		// The blow lands across his back; he staggers into the dresser. Slow, so the push is his to make.
		UACSoundBank::Music(this, TEXT("music_duel"), 0.30f, 0.15f);   // the fight's music comes in on her blow (his note 21)
		Player->PlayClip(TEXT("Hit_Front"), 0.04f, 0.25f);
		UACSoundBank::Play(this, TEXT("swing"), 0.8f, 1.1f, 0.05f);   // the blade through the air, then into him (his note 22)
		UACSoundBank::Play(this, TEXT("cut"), 1.0f, 1.0f, 0.04f);
		UACSoundBank::Play(this, TEXT("hit"), 0.8f);
		UACSoundBank::Play(this, TEXT("gr_clyde_hurt_1"), 0.8f);
		if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Combat->SlowBeat(2.5f, 0.35f);
		}
		NextStep();
	}
	else if (StepIndex == 3 && Pressed(TEXT("F  push her off")))
	{
		// He turns and throws her off; she lands on her feet two metres away, knife up. The fight is his.
		const FVector Away = (Wife->GetActorLocation() - Here).GetSafeNormal2D();
		Player->SetActorRotation(Away.Rotation());
		// (his note: "why does pressing F switch camera angle": the camera is his; only he turns)
		Player->Hold(static_cast<EACHeld>(WashHeldRight), static_cast<EACHeld>(WashHeldLeft));
		Player->PlayClip(TEXT("Deflect_Knife"), 0.04f, 0.2f, false, true);
		Wife->StopClip(0.1f);
		Wife->LaunchCharacter(Away * 650.0f + FVector(0, 0, 120.0f), true, true);
		UACSoundBank::Play(this, TEXT("parry"), 0.9f);
		UACSoundBank::Play(this, TEXT("gr_clyde_effort_1"), 0.8f);
		bAmbushDone = true;
		// His play, Nov 15 evening: "Vee, what are you doing" plays as soon as he has turned and thrown her off (it waited
		// for her first blow met). The fight starts under it.
		Argue(TEXT("Vee? Vee, what are you doing?"));
		LineClearsAt = VoiceEndsAt + 1.2;   // said with his feet held, the line would stay up until the next one
		NextStep();
	}
	else if (StepIndex == 4 && StepTime >= 0.5f)
	{
		StartDuelOne();
	}
}

void AACDirector::LegsOnly(AACEnemy* Who)
{
	// In the bedroom Axon turns every shot away but one to the legs, and drags himself out by the door (his note 24).
	if (Who)
	{
		Who->bLegsOnly = true;
		const AActor* Door = Find(TEXT("Mark_HomeBedroomDoor"));
		if (!Door)
		{
			Door = Find(TEXT("Mark_BedroomDoor"));
		}
		Who->CrawlTo = Door ? Door->GetActorLocation() : Who->GetActorLocation();
		const AActor* Stair = Find(TEXT("Mark_HomeStairTop"));
		Who->CrawlThen = (Door && Stair) ? Stair->GetActorLocation() : FVector::ZeroVector;
		// His play, Nov 15 evening: "if he's too deep into the room and I shoot his foot, he still walks straight through
		// the wall to leave". The house's mark is on the landing side, beyond the wall; from a far corner of the room the
		// straight line to it met the wall beside the door. His way out now: the room's own door mark (60 cm inside, on the
		// door's line), the landing beyond it, the stair head.
		Who->CrawlPath.Reset();
		const AActor* Inside = Find(TEXT("Mark_BedroomDoor"));
		if (Inside)
		{
			Who->CrawlPath.Add(Inside->GetActorLocation());
		}
		if (Door && Door != Inside)
		{
			Who->CrawlPath.Add(Door->GetActorLocation());
		}
		Who->CrawlDoorLeg = FMath::Max(0, Who->CrawlPath.Num() - 1);
		if (Door && Door != Inside && Stair)
		{
			Who->CrawlPath.Add(Stair->GetActorLocation());
		}
	}
}

void AACDirector::Argue(const TCHAR* Words)
{
	if (ArguedLines.Contains(Words) || ArguePending == Words)
	{
		return;
	}
	if (UACSoundBank::IsSpeaking(this) || !ArguePending.IsEmpty())
	{
		if (ArguePending.IsEmpty())
		{
			ArguePending = Words;
		}
		return;
	}
	ArguedLines.Add(Words);
	Say(TEXT("CLYDE"), Words);
}

void AACDirector::TickArgument()
{
	AACPlayer* Player = Accused();
	if (!ArguePending.IsEmpty() && !UACSoundBank::IsSpeaking(this))
	{
		const FString Next = ArguePending;
		ArguePending.Reset();
		Argue(*Next);
	}
	if (!Wife || !Player)
	{
		return;
	}
	if (Beat == EACBeat::DuelOne && !bAmbush)   // not at the washstand: her count is the last take's until the fight resets it (a second night said "Vee?" as he washed)
	{
		// He never strikes, and he says why. Her first blows met: he asks; she says nothing until her fourth string.
		const int32 Met = Wife->GetParriedCount();
		if (Met >= 1) { Argue(TEXT("Vee? Vee, what are you doing?")); }
		// "Why? What did I do?" and "Why are you doing this?" are cut (claude-cringe, Nov 14, his yes): he said no that afternoon and was warned at dinner; he knows.
		if (Met >= 4) { Argue(TEXT("Stop! Stop and listen to me!")); }
		if (Wife->HasFinishedLine(TEXT("Use it. Please. Use it."))) { Argue(TEXT("I won't. I won't hurt you.")); }
		// a blow taken late in the fight: grief
		if (Wife->GetStringIndex() >= 5 && Player->SinceHitReal() < 0.4f && ArguedLines.Contains(TEXT("I won't. I won't hurt you.")))
		{
			Argue(TEXT("Make it stop. Please."));
		}
	}
	else if (Beat == EACBeat::DuelTwo)
	{
		// "Eleven years. Was any of it real?" is cut (claude-cringe, Nov 14, his yes): her "Some of it was only me." answers it better unasked.
	}
}

void AACDirector::TickBench()
{
	if (!Judge || Judge->GetHeldRight() != EACHeld::Gavel)
	{
		if (Judge)
		{
			Judge->RestRightThing(FVector::ZeroVector, FVector::ForwardVector, 0.0f, 0.0f);
			Judge->RestLeftHand(FVector::ZeroVector, 0.0f);
		}
		return;
	}
	// He sits. Measured Nov 13: this judge's arm is 40 cm from shoulder to wrist and the bench top was 46 cm below
	// his shoulder as he stood, so no pose could put the gavel on it. His body is set a seat's height lower behind
	// the bench (his legs are behind its front, and nothing sees them).
	if (!Judge->Tags.Contains(TEXT("Seated")))
	{
		Judge->Tags.Add(TEXT("Seated"));
		Judge->GetMesh()->AddRelativeLocation(FVector(0.0f, 0.0f, -28.0f));
	}
	// His second play (Nov 14): his head "just aimlessly kinda stares around", and "it'd be cool if he looks in the
	// direction of my cursor". On the menu he follows the pointer over his bench; in court he looks at the accused.
	{
		FVector LookAt = FVector::ZeroVector;
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		float MX = 0.0f, MY = 0.0f;
		FVector From, Dir;
		if (Beat == EACBeat::Title && bMenu && PC && PC->GetMousePosition(MX, MY) && PC->DeprojectScreenPositionToWorld(MX, MY, From, Dir))
		{
			LookAt = From + Dir * 260.0f;
		}
		else if (const AACPlayer* InDock = Accused(); InDock && ((Beat >= EACBeat::CourtOpen && Beat <= EACBeat::CourtTurn) || Beat == EACBeat::Verdict))
		{
			LookAt = InDock->GetMesh()->GetBoneLocation(TEXT("head"));
		}
		Judge->LookToward(!LookAt.IsZero(), LookAt);
		// and in the dock the accused follows the judge with his head (his note: "I love his pose, but a little movement won't hurt")
		if (AACPlayer* InDock2 = Accused(); InDock2 && ((Beat >= EACBeat::CourtOpen && Beat <= EACBeat::CourtTurn) || Beat == EACBeat::Charge4 || Beat == EACBeat::Verdict) && Beat != EACBeat::Fragment1 && Beat != EACBeat::Fragment2 && Beat != EACBeat::Fragment3 && Judge->GetMesh())
		{
			// His blind-play night: he missed how Clyde "would constantly look down ... almost in a constant form of lament"
			// (following the judge lifted his head). He looks at the floor a few paces ahead of the dock, head bowed.
			const ACharacter* Body = InDock2;
			const float Feet = InDock2->GetActorLocation().Z - Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			const FVector Ahead = InDock2->GetActorForwardVector().GetSafeNormal2D();
			InDock2->LookToward(true, FVector(InDock2->GetActorLocation().X, InDock2->GetActorLocation().Y, Feet + 20.0f) + Ahead * 260.0f);
		}
	}
	// Where things are on his bench, from where he sits: the block a forearm ahead of his right hip.
	const FVector At = Judge->GetActorLocation();
	const FVector Ahead = Judge->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Ahead);
	AActor* Block = Find(TEXT("SoundBlock"));
	static float BenchTop = 0.0f;
	if (Block && BenchTop == 0.0f)
	{
		BenchTop = Block->GetActorLocation().Z - 2.5f;   // as the level script stands it on the bench
	}
	// A sound block is a palm across and a finger thick (the human, Nov 13: 17 by 5 cm was "obnoxiously huge").
	const float BlockTall = 3.0f;
	const float BlockAcross = 11.0f;
	FVector BlockAt = FVector(At.X, At.Y, 0.0f) + Ahead * 38.0f + Right * 20.0f + FVector(0, 0, BenchTop + BlockTall * 0.5f);
	// His note 6 (Nov 14): the strikes stopped a few centimetres off the block (the generated judge sits higher; his arm
	// cannot reach the old spot). The block goes where the head comes to rest, within a hand's span of its place, so
	// every blow meets it. Learned while the head lies still between strikes.
	{
		static FVector Learned = FVector::ZeroVector;
		const float SinceStrike = static_cast<float>(FPlatformTime::Seconds() - StrikeBegan);
		const FVector HeadNow = Judge->RightThingHead();
		if (!HeadNow.IsZero() && (SinceStrike > StrikeLands + 0.3f || SinceStrike < 0.0f))
		{
			const FVector Off = FVector(HeadNow.X - BlockAt.X, HeadNow.Y - BlockAt.Y, 0.0f).GetClampedToMaxSize(25.0f);
			Learned = FMath::VInterpTo(Learned, Off, GetWorld()->GetDeltaSeconds(), 6.0f);
		}
		BlockAt += Learned;
	}
	if (Block)
	{
		Block->SetActorScale3D(FVector(BlockAcross / 100.0f, BlockAcross / 100.0f, BlockTall / 100.0f));
		Block->SetActorLocation(BlockAt);
	}
	BenchBlockTop = BlockAt + FVector(0, 0, BlockTall * 0.5f);

	// The gavel's head: resting on the block, or on its way up and down.
	const float Since = static_cast<float>(FPlatformTime::Seconds() - StrikeBegan);
	if (Since >= StrikeLands && Since < StrikeLands + 0.5f && GLastStrikeHeard != StrikeBegan)
	{
		GLastStrikeHeard = StrikeBegan;
		if (FPlatformTime::Seconds() - GLastGavelHeard > GavelOneSound)
		{
			GLastGavelHeard = FPlatformTime::Seconds();
			UACSoundBank::Play(this, TEXT("gavel"), 1.0f);
		}
	}
	float Lift = 0.0f, Tilt = 0.0f;
	if (Since >= 0.0f && Since < StrikeLands)
	{
		const float Up = 0.36f;   // the raise, eased; then a short hang; then the fall, which speeds up
		if (Since < Up)
		{
			const float A = Since / Up;
			Lift = 1.0f - FMath::Square(1.0f - A);
		}
		else if (Since < Up + 0.06f)
		{
			Lift = 1.0f;
		}
		else
		{
			const float A = (Since - Up - 0.06f) / (StrikeLands - Up - 0.06f);
			Lift = 1.0f - A * A;
		}
		Tilt = 0.55f * Lift;
	}
	else if (Since >= StrikeLands && Since < StrikeLands + 0.22f)
	{
		// it lands, jumps a finger's width, and settles
		const float A = (Since - StrikeLands) / 0.22f;
		Lift = 0.05f * FMath::Sin(A * PI) * (1.0f - A);
	}
	const float Radius = Judge->RightThingRadius();
	const FVector Head = BenchBlockTop + FVector(0, 0, Radius - 1.8f + 34.0f * Lift) - Ahead * 12.0f * Lift;   // -1.8: it rested a finger above the block (his note 6)
	// the handle lies back toward his right side. With the judge from video (ac.JudgeVid) his own clip moves the arm and
	// the block follows the head (above): the hand pinned on top of that clip turned his arm over (his reply, Nov 14).
	Judge->RestRightThing(Head, -Ahead * 0.8f + Right * 0.6f, Tilt, 1.0f);
	// His other hand holds the indictment he reads from (the human, Nov 13: the empty hand's fingers were the worst thing
	// in a close-up). The page lies flat on the bench, left of his middle, its text running away from him so he reads it
	// looking down; his hand rests palm down on its near corner, fingers forward and a little inward, the wrist straight
	// along the forearm. (Until Nov 13 evening the page stood up from a pinch and the hand was turned to suit the page:
	// the wrist bent back 90 degrees and over, "in impossible directions".)
	if (Judge->GetHeldLeft() != EACHeld::Paper)
	{
		Judge->Hold(Judge->GetHeldRight(), EACHeld::Paper);
	}
	const FVector Fingers = (Ahead * 0.85f + Right * 0.45f).GetSafeNormal();
	// hand space: the fingers run +Z, the palm faces -Y (measured on the judge, ue_fist_centre.py): palm to the bench
	const FQuat PalmDown = FRotationMatrix::MakeFromZY(Fingers, FVector::UpVector).ToQuat();
	const FVector PageCorner = FVector(At.X, At.Y, 0.0f) + Ahead * 22.0f - Right * 30.0f + FVector(0, 0, BenchTop + 0.4f);
	const FTransform PageWanted(FRotationMatrix::MakeFromXZ(-Right, Ahead).ToQuat(), PageCorner);   // its -X toward his middle, its Z away
	const FTransform HandWanted(PalmDown, PageCorner + Right * 6.0f - Fingers * 3.0f + FVector(0, 0, 3.0f));
	if (Judge->LeftItem)
	{
		Judge->LeftItem->SetRelativeTransform(PageWanted.GetRelativeTransform(HandWanted));
	}
	Judge->RestLeftThing(PageWanted, 1.0f);
}

bool AACDirector::WarmUpTick()
{
	// Each view is a place the film goes. Shot empty: the player's own camera, standing on the mark.
	struct FView { const TCHAR* Shot; const TCHAR* Mark; };
	static const FView Tour[] =
	{
		{ TEXT("Shot_CourtWide"), TEXT("Mark_Dock") }, { TEXT("Shot_CourtBench"), TEXT("Mark_Judge") }, { TEXT("Shot_CourtDock"), TEXT("Mark_Dock") },
		{ TEXT(""), TEXT("Mark_HomeEnter") }, { TEXT(""), TEXT("Mark_BedroomEnter") }, { TEXT("Shot_Frag1"), TEXT("Mark_Frag1_Wife") },
		{ TEXT("Shot_BedroomDoor"), TEXT("Mark_BedroomDoor") }, { TEXT(""), TEXT("Mark_Roof_Accused") }, { TEXT("Shot_RoofWide"), TEXT("Mark_Roof_Brother") },
		{ TEXT("Shot_Frag2"), TEXT("Mark_Frag2_Brother") }, { TEXT("Shot_Frag3"), TEXT("Mark_Frag3_Accused") },
		{ TEXT("Shot_DreamWide"), TEXT("Mark_DreamStart") }, { TEXT("Shot_DreamJudge"), TEXT("Mark_DreamEnd") }, { TEXT(""), TEXT("Mark_DreamStart") },
	};
	const int32 Views = UE_ARRAY_COUNT(Tour);
	const int32 FramesAView = 10;
	const double Now = FPlatformTime::Seconds();
	FACLaunch& Launch = FACLaunch::Get();
	AACPlayer* Player = Accused();
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	if (WarmView < 0)
	{
		// Begin: quiet, everyone awake with their things in their hands, the engine told that nobody is playing yet.
		Launch.Mark(TEXT("film map: preparing begins"));
		WarmBegan = Now;
		WarmView = 0;
		WarmFrames = 0;
		WarmMadeBefore = PipelineStateCache::GetPSORuntimeCreationStats().TotalPSOCreations;
		PipelineStateCache::PrecachePSOsBoostToHighestPriority(true);
		if (FAudioDeviceHandle Device = GetWorld()->GetAudioDevice())
		{
			Device->SetTransientPrimaryVolume(0.0f);
		}
		if (Player)
		{
			Player->UseTool(EACTool::Knife);
		}
		if (Wife)
		{
			Wife->SetDormant(false);
			Wife->Hold(EACHeld::None, EACHeld::KnifeForward);
		}
		if (Brother)
		{
			Brother->SetDormant(false);
			Brother->Hold(EACHeld::Pistol, EACHeld::None);
		}
	}
	Launch.Frame(TEXT("preparing"), FApp::GetDeltaTime());
	const uint32 Remaining = FShaderPipelineCache::NumPrecompilesRemaining();   // counts the background precaching too
	WarmPeak = FMath::Max(WarmPeak, Remaining);

	if (WarmView < Views)
	{
		const FView& View = Tour[WarmView];
		if (WarmFrames == 0)
		{
			const bool bShot = FCString::Strlen(View.Shot) > 0;
			const AActor* Mark = Find(View.Mark);
			if (bShot)
			{
				Cut(View.Shot, View.Mark);
			}
			else if (Mark && Player)
			{
				Place(Player, View.Mark);
				CutToPlayer();
			}
			if (Mark)
			{
				// The two of them stand where this view looks, so that their bodies and what they hold are drawn here.
				const FVector Side = Mark->GetActorRightVector() * 110.0f;
				const FVector Ahead = Mark->GetActorForwardVector() * (bShot ? 0.0f : 260.0f);
				if (Wife)
				{
					Wife->SetActorLocation(Mark->GetActorLocation() + Ahead + Side + FVector(0, 0, 92), false, nullptr, ETeleportType::TeleportPhysics);
				}
				if (Brother)
				{
					Brother->SetActorLocation(Mark->GetActorLocation() + Ahead - Side + FVector(0, 0, 92), false, nullptr, ETeleportType::TeleportPhysics);
				}
				if (Combat && WarmView % 4 == 3)
				{
					// Sparks and a shot, a few times over the tour: their shaders are part of the film too.
					const FVector At = Mark->GetActorLocation() + Ahead + FVector(0, 0, 130);
					Combat->Sparks(At, FVector::UpVector, 10, 260.0f);
					Combat->Tracer(At - Side * 2.0f, At + Side * 2.0f);
				}
			}
			SetFire(FCString::Strcmp(View.Shot, TEXT("Shot_Frag3")) == 0);
		}
		if (++WarmFrames >= FramesAView)
		{
			WarmFrames = 0;
			++WarmView;
		}
	}
	else
	{
		WarmQuiet = Remaining == 0 ? WarmQuiet + 1 : 0;
	}

	const float Toured = FMath::Clamp((WarmView + WarmFrames / static_cast<float>(FramesAView)) / Views, 0.0f, 1.0f);
	const float Made = WarmPeak > 0 ? 1.0f - static_cast<float>(Remaining) / WarmPeak : 1.0f;
	Warm01 = FMath::Max(Warm01, Toured * (0.4f + 0.6f * Made));
	bWarmSlow = Now - WarmBegan > 3.0;
	const bool bOver = (WarmView >= Views && WarmQuiet >= 20) || Now - WarmBegan > 150.0;   // never a trap
	if (!bOver)
	{
		return false;
	}

	const FPSORuntimeCreationStats Stats = PipelineStateCache::GetPSORuntimeCreationStats();
	Launch.Mark(TEXT("film map: prepared"));
	Launch.Note(TEXT("shaders still being prepared, at most"), WarmPeak);
	Launch.Note(TEXT("pipelines made on demand while preparing"), Stats.TotalPSOCreations - WarmMadeBefore);
	Launch.Note(TEXT("pipelines made on demand before the film"), Stats.TotalPSOCreations);
	Launch.Note(TEXT("pipeline stalls before the film"), Stats.GraphicsPSOHitches + Stats.ComputePSOHitches);
	Launch.Save();
	PipelineStateCache::PrecachePSOsBoostToHighestPriority(false);
	if (FAudioDeviceHandle Device = GetWorld()->GetAudioDevice())
	{
		// (his play, Nov 16 00:00: "as soon as the game loaded in I heard an enormous scream": a cry the muted tour set off,
		// still playing when the sound came back. Nothing from the tour is heard: the title starts its own sound after.)
		Device->StopAllSounds(true);
		Device->SetTransientPrimaryVolume(1.0f);
	}
	SetFire(false);
	bWarming = false;
	Warm01 = -1.0f;
	bWarmSlow = false;
	GoTo(static_cast<EACBeat>(AfterWarm));   // the title again, from a clean stage, or the beat a test asked for
	return true;
}

AACPlayer* AACDirector::Accused() const
{
	return Cast<AACPlayer>(UGameplayStatics::GetPlayerPawn(this, 0));
}

AActor* AACDirector::Find(FName Tag)
{
	if (TObjectPtr<AActor>* Known = Tagged.Find(Tag))
	{
		return Known->Get();
	}
	AActor* Found = nullptr;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Tag))
		{
			Found = *It;
			break;
		}
	}
	Tagged.Add(Tag, Found);
	return Found;
}

void AACDirector::Place(AActor* Who, FName MarkTag)
{
	const AActor* Mark = Find(MarkTag);
	if (!Who || !Mark)
	{
		return;
	}
	// Marks sit on the floor; bodies stand with their centre a half height above it.
	FVector Where = Mark->GetActorLocation();
	if (const ACharacter* Body = Cast<ACharacter>(Who))
	{
		Where.Z += Body->GetSimpleCollisionHalfHeight() + 2.0f;
	}
	Who->SetActorLocationAndRotation(Where, FRotator(0, Mark->GetActorRotation().Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
	if (APawn* Pawn = Cast<APawn>(Who))
	{
		if (AController* Controller = Pawn->GetController())
		{
			// Looking a little down: the camera stands above his shoulder now, and level it cut him off at the knees.
			Controller->SetControlRotation(FRotator(-13.0f, Mark->GetActorRotation().Yaw, 0));
		}
	}
}

void AACDirector::Pose(AACFighter* Who, EACPose Key)
{
	if (Who)
	{
		// A pose set as a shot begins is where the cut finds the body. One set later, inside the held shot (he
		// raises the sword on the player's press), is a movement, and is shown as one.
		Who->LockPose(Key, StepIndex > 0 && StepTime > 0.3f);
	}
}

void AACDirector::Cut(FName ShotTag, FName FocusTag, float BlendSeconds)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	AActor* Shot = Find(ShotTag);
	if (!PC || !Shot)
	{
		return;
	}
	bOwnsCamera = true;
	bBars = true;
	if (UACCombatSubsystem* Walls = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Walls->SetFilmHoldsCamera(true);
	}
	if (BlendSeconds > 0.0f)
	{
		PC->SetViewTargetWithBlend(Shot, BlendSeconds, EViewTargetBlendFunction::VTBlend_EaseInOut, 2.0f);
	}
	else
	{
		PC->SetViewTarget(Shot);
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->SetGameCameraCutThisFrame();
		}
	}
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		const AActor* Focus = Find(FocusTag);
		Combat->RestoreWalls();
		Combat->LiftWallsBetween(Shot->GetActorLocation(), Focus ? Focus->GetActorLocation() + FVector(0, 0, 100) : Shot->GetActorLocation());
	}
}

void AACDirector::CutToPlayer()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->GetPawn())
	{
		return;
	}
	bOwnsCamera = false;
	bBars = false;
	if (UACCombatSubsystem* Walls = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Walls->SetFilmHoldsCamera(false);
	}
	if (BlendBackSeconds > 0.0f)
	{
		PC->SetViewTargetWithBlend(PC->GetPawn(), BlendBackSeconds, EViewTargetBlendFunction::VTBlend_EaseInOut, 2.0f);
		BlendBackSeconds = 0.0f;
	}
	else
	{
		PC->SetViewTarget(PC->GetPawn());
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->SetGameCameraCutThisFrame();
		}
	}
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->RestoreWalls();
	}
}

void AACDirector::Gavel()
{
	if (FPlatformTime::Seconds() - GLastGavelHeard > GavelOneSound)
	{
		GLastGavelHeard = FPlatformTime::Seconds();
		UACSoundBank::Play(this, TEXT("gavel"), 1.0f);
	}
	FlashStamp = FPlatformTime::Seconds();
}

void AACDirector::PlacePartner()
{
	// The practice partner stands three and a half metres in front of him, facing him: the sandbox starts with a
	// fight, not a walk across the room (Nov 13).
	const AACPlayer* Him = Accused();
	if (!Him)
	{
		return;
	}
	for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
	{
		AACEnemy* Partner = *It;
		if (Partner == Wife.Get() || Partner == Brother.Get() || Partner->IsDormant())
		{
			continue;
		}
		const FVector Ahead = Him->GetActorForwardVector().GetSafeNormal2D();
		const FVector At = Him->GetActorLocation() + Ahead * 350.0f;
		Partner->SetActorLocationAndRotation(FVector(At.X, At.Y, Partner->GetActorLocation().Z), (-Ahead).Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
		break;
	}
}

float AACDirector::SwingGavel(AACFighter* Who, float From)
{
	// Until the evening of Nov 12 the judge only held it up and the film cut on the sound: the human never saw it
	// land ("He never actually hits his gravel??"). The clip was generated for this body; its hand stops at 1.16 s.
	if (Who && Who == Judge.Get() && Judge->GetHeldRight() == EACHeld::Gavel)
	{
		// The judge at his bench: his arm is solved to the block (TickBench), so the head meets it every time.
		StrikeBegan = FPlatformTime::Seconds() - From * 0.5;
		return StrikeLands - From * 0.5f;
	}
	const float Lands = 1.16f;
	// "Held" is the same strike with the wrist bent so that the gavel's head meets the bench (as generated the wrist
	// stayed straight and the gavel stood upright through the whole blow).
	// (his second play: "a very awkward transition from finishing his dialogue to striking": the body now eases into the
	// strike over 0.45 s and back out over 0.7; the gavel's own path is the IK's and keeps its timing)
	if (Who && (Who->PlayClip(TEXT("Gavel_Strike_Held"), From > 0.0f ? 0.08f : 0.45f, 0.7f, false, true, From)
		|| Who->PlayClip(TEXT("Gavel_Strike"), From > 0.0f ? 0.08f : 0.45f, 0.7f, false, true, From)))
	{
		return Lands - From;
	}
	Pose(Who, EACPose::GavelUp);   // a body without the clip: the old raised hand
	return 0.9f;
}

bool AACDirector::OnButton(const TCHAR* Key)
{
	if (bWaitingForButton)
	{
		// His play, Nov 15 evening: "a lot of prompts for F also happen if I just LMB". A key answers only its own prompt
		// (the prompt's first word: "F  wash", "LMB  fire"); the title's empty prompt, ac.Press and self-play take any key.
		if (!Key || Prompt.IsEmpty() || Prompt.StartsWith(Key))
		{
			bPressed = true;
		}
		return true;
	}
	// While the film holds the camera the accused has no hands: swallow the press.
	return bOwnsCamera;
}

// His play, Nov 15 evening, twice: "if I pause during that scene and use a mouse click to continue, it counts as me
// shooting her" (and Axon). The director does not tick while the film is held, so a long gap between its ticks is a hold
// let go; for half a second after one, a press is the hand that let it go, not his answer.
static double GLastBeatTick = 0.0;
static double GPressBlockedUntil = 0.0;

bool AACDirector::Pressed(const TCHAR* What)
{
	Prompt = What;
	bWaitingForButton = true;
	if (bPressed && FPlatformTime::Seconds() < GPressBlockedUntil)
	{
		bPressed = false;   // the click that resumed
		return false;
	}
	if (bPressed)
	{
		bPressed = false;
		Prompt.Reset();
		return true;
	}
	return false;
}

void AACDirector::GoTo(EACBeat NewBeat, bool bKeepStage)
{
	HandReport();
	if (NewBeat == EACBeat::DuelThree)
	{
		// The brother can flee during the draw, after DuelTwo last checked him.
		bBrotherGone = bKeepStage && Brother && Brother->HasFled();
		bBrotherGoneAtCheckpoint = bBrotherGone;
	}
	Beat = NewBeat;
	EnterBeat(bKeepStage);
}

void AACDirector::RestartBeat()
{
	// Restore the cast at the checkpoint, not the result of the failed attempt.
	if (Beat == EACBeat::DuelThree)
	{
		bBrotherGone = bBrotherGoneAtCheckpoint;
	}
	// A4: a take of a fight starts in his hands, whatever story shot the fall interrupted
	if (Beat == EACBeat::DuelOne || Beat == EACBeat::BrotherEnters || Beat == EACBeat::DuelTwo || Beat == EACBeat::Draws
		|| Beat == EACBeat::DuelThree || Beat == EACBeat::RoofDuel)
	{
		CutToPlayer();
	}
	EnterBeat(false);
}

void AACDirector::ClearStage()
{
	AACPlayer* Player = Accused();
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->CancelExchange();
	}
	// Everyone off the stage; each beat calls up who it needs.
	if (Player)
	{
		Player->UnlockPose();
		Player->SetAgency(EACAgency::None);
		Player->SheatheSword();
		Player->SetMeter(0.0f);
	}
	for (AACEnemy* Fighter : { Wife.Get(), Brother.Get() })
	{
		if (Fighter)
		{
			Fighter->UnlockPose();
			Fighter->SetDormant(true);
		}
	}
	Pose(Judge, EACPose::Preside);
	SetFire(Beat == EACBeat::Fragment3);   // the court is shown the house already burning
	CountShown = -1;
	for (int32 Index = 0; Index < Crowd.Num(); ++Index)
	{
		if (Crowd[Index])
		{
			Crowd[Index]->SetActorTransform(CrowdHome[Index], false, nullptr, ETeleportType::TeleportPhysics);
			Crowd[Index]->UnlockPose();
			Crowd[Index]->ShowPose(EACPose::Watch);
			Crowd[Index]->Hold(EACHeld::None, EACHeld::None);
		}
	}
}

const TCHAR* AACDirector::SceneTitle(int32 Scene)
{
	static const TCHAR* Names[] = { TEXT(""), TEXT("THE KITCHEN"), TEXT("THE BEDROOM"), TEXT("THE ROOF"), TEXT("THE FIRE"), TEXT("COUNT FOUR") };
	return Names[FMath::Clamp(Scene, 0, 5)];
}

void AACDirector::ContinueFilm()
{
	// Idea 68: from the title, the night from the furthest scene reached; Begin still starts at the court.
	static const EACBeat Starts[] = { EACBeat::CourtOpen, EACBeat::Home, EACBeat::DuelOne, EACBeat::RoofDuel, EACBeat::Fire, EACBeat::Charge4 };
	if (Beat == EACBeat::Title && bMenu && StepIndex == 0 && Furthest > 0)
	{
		ContinueTo = Starts[FMath::Clamp(Furthest, 0, 5)];
		OnButton();
	}
}

void AACDirector::EnterBeat(bool bKeepStage)
{
	if (UNiagaraComponent* Rain = StreetRain.Get())
	{
		Rain->DestroyComponent();   // the street's drizzle goes with the street (EnterStreet hangs a new one)
	}
	StreetRain.Reset();
	if (UStaticMeshComponent* Phone = StreetPhone.Get())
	{
		TArray<USceneComponent*> Lit;
		Phone->GetChildrenComponents(true, Lit);
		for (USceneComponent* Part : Lit) { Part->DestroyComponent(); }   // its lit screen too
		Phone->DestroyComponent();   // and the phone, if the street was left before it was pocketed
	}
	StreetPhone.Reset();
	// His play, Nov 15 evening: "a big white thing" over the gavel's first taps and "a floating piece of paper in front of
	// the judge": the title's three papers stayed on the bench (the chosen one lifted) into the film, in front of the
	// opening's low lens. They are the menu's only.
	for (const TCHAR* Sheet : { TEXT("Menu_Begin"), TEXT("Menu_Settings"), TEXT("Menu_Leave") })
	{
		if (AActor* Paper = Find(Sheet))
		{
			Paper->SetActorHiddenInGame(Beat != EACBeat::Title);
		}
	}
	// Axon's plead in the exhibits plays slowed (0.72); every other beat his clips run at their own speed
	if (Brother && Beat != EACBeat::Fragment2 && Beat != EACBeat::BrotherFalls && Brother->GetMesh())
	{
		if (UACAnimInstance* Rate = Cast<UACAnimInstance>(Brother->GetMesh()->GetAnimInstance()))
		{
			Rate->ActionRate = 1.0f;
			Rate->IdleRate = 1.0f;
		}
	}
	// ... and "Clyde is standing outside of the little holding area": the dock's own collision (from its import) pushed
	// him out of its open back when he was placed inside it. Nobody walks into the dock; it holds nothing out.
	if (AActor* Dock = Find(TEXT("CourtDock")))
	{
		Dock->SetActorEnableCollision(false);
	}
	// His play, Nov 15 evening: the roof was "a bit too bland ... wind? rain? ... city noises?". It is the street's night:
	// the same drizzle hangs over him for the roof's fight and Axon's fall (gone again at the next beat, as in the street).
	if (Beat == EACBeat::RoofDuel || Beat == EACBeat::BrotherFalls)
	{
		static UNiagaraSystem* RoofRain = []() { UNiagaraSystem* Found = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Rain.NS_Rain"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (Found) { Found->AddToRoot(); } return Found; }();
		AACPlayer* Wet = Accused();
		if (RoofRain && Wet && CVarACRoofRain.GetValueOnGameThread() != 0)
		{
			StreetRain = UNiagaraFunctionLibrary::SpawnSystemAttached(RoofRain, Wet->GetRootComponent(), NAME_None, FVector(0, 0, 500.0f),
				FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false);
		}
	}
	{
		if (!bFurthestLoaded && GConfig)   // once per director: a return to the title builds a new one
		{
			bFurthestLoaded = true;
			GConfig->GetInt(TEXT("AsCharged"), TEXT("Furthest"), Furthest, GGameUserSettingsIni);
		}
		int32 Scene = 0;
		switch (Beat)
		{
		case EACBeat::Home: Scene = 1; break;
		case EACBeat::DuelOne: Scene = 2; break;
		case EACBeat::RoofDuel: Scene = 3; break;
		case EACBeat::Fire: Scene = 4; break;
		case EACBeat::Charge4: Scene = 5; break;
		default: break;
		}
		if (Scene > Furthest && !bAutoPlay && GConfig)
		{
			Furthest = Scene;
			GConfig->SetInt(TEXT("AsCharged"), TEXT("Furthest"), Furthest, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
		if (Beat == EACBeat::Title)
		{
			ContinueTo = EACBeat::CourtOpen;
		}
	}
	StepIndex = 0;
	StepTime = 0.0f;
	BeatClock = 0.0f;
	ShotsThisBeat = 0;
	AutoHold = 0.0f;
	GoalLabel.Reset();
	bBedroomDoorOpened = false;
	CardZoom = 1.0f;
	if (AACPlayer* Him = Accused(); Him && Beat != EACBeat::Fragment1 && Beat != EACBeat::Fragment2)
	{
		Him->bForceAim = false;
	}
	// P8: a performed raise left behind (a skip, a jump, or the scene's own cut): the held take, his eyes on her and the
	// slow blend of the aim let go before the next scene sets him (a slow blend would make every later aim sluggish)
	if (bRaisePerformed)
	{
		bRaisePerformed = false;
		bShotOnPress = false;
		if (AACPlayer* Him = Accused())
		{
			Him->StopClip(0.0f);
			Him->PaceOverride = 0.0f;
			Him->LookToward(false, FVector::ZeroVector);
			if (UACAnimInstance* Arms = Cast<UACAnimInstance>(Him->GetMesh()->GetAnimInstance()))
			{
				Arms->AimArmRate = 7.0f;
			}
		}
	}
	// A take of a fight (his note 8, Nov 14: after a retry none of Clyde's lines played): his lines may come again in a
	// new take, never twice in one. The draw keeps the stage and the take.
	if (!bKeepStage && (Beat == EACBeat::DuelOne || Beat == EACBeat::DuelTwo || Beat == EACBeat::DuelThree || Beat == EACBeat::RoofDuel))
	{
		ArguedLines.Reset();
		ArguePending.Reset();
	}
	if (Beat == EACBeat::CourtOpen)
	{
		// a new film: the camera report starts clean
		FMemory::Memzero(SceneTakes);
		FMemory::Memzero(ScenePrinted);
	}
	bReport = false;
	SceneKeys.Reset();
	PromptHold01 = 0.0f;
	if (Beat == EACBeat::Home || Beat == EACBeat::CourtOpen || Beat == EACBeat::Title)
	{
		bAmbushDone = false;
		ArguedLines.Reset();   // a new night: his lines may be said again
		ArguePending.Reset();
	}
	bPressed = false;
	bWaitingForButton = false;
	// (his second play: after Begin the menu showed again for a moment; the court opens in the dark from its first frame)
	Black = Beat == EACBeat::CourtOpen ? 1.0f : 0.0f;
	ClearText();
	Hint.Reset();
	Tip.Reset();
	Credit.Reset();
	Score();
	if (!bKeepStage)
	{
		ClearStage();
	}

	AACPlayer* Player = Accused();
	AACGameMode* GameMode = GetWorld()->GetAuthGameMode<AACGameMode>();
	auto Checkpoint = [&]()
	{
		if (GameMode && Player)
		{
			GameMode->SetCheckpoint(Player->GetActorTransform());
		}
	};

	switch (Beat)
	{
	case EACBeat::Rehearsal:
		CutToPlayer();
		if (Player)
		{
			Player->SetAgency(EACAgency::Fight);
			Player->bGunAllowed = true;
			Player->bMeterEnabled = true;
			Player->UseTool(EACTool::Knife);   // the practice room is where the move-set is tried (ac.Tool changes hands)
		}
		PlacePartner();
		break;

	case EACBeat::Home:
		bHomeEntering = false;
		bHomeDoorShutting = false;
		if (!Find(TEXT("Mark_HomeEnter")))
		{
			GoTo(EACBeat::DuelOne);   // a map without the kitchen
			return;
		}
		bKitchenDoorOpened = false;
		if (Player)
		{
			Place(Player, TEXT("Mark_HomeEnter"));
			Player->ResetForTake(Player->GetActorTransform());
			Player->Hold(EACHeld::None, EACHeld::None);   // no sword (NOW decision 3; the human: "why's Clyde holding his katana in the kitchen")
			Player->SetAgency(EACAgency::Walk);
		}
		if (Wife)
		{
			Wife->SetDormant(false);
			Place(Wife, TEXT("Mark_HomeWife"));
			Wife->Hold(EACHeld::None, EACHeld::None);
			Pose(Wife, EACPose::Watch);
		}
		if (Brother)
		{
			Brother->SetDormant(false);
			Place(Brother, TEXT("Mark_HomeBrother"));
			// his play, Nov 15: "Axon is going inside the kitchen cabinet": the lean's take carries his hips back; he stands a
			// hand's breadth further off the counter so its lean meets the counter's edge, not the doors
			Brother->AddActorWorldOffset(Brother->GetActorForwardVector() * 15.0f);
			Brother->Hold(EACHeld::None, EACHeld::None);
			Pose(Brother, EACPose::Idle);
		}
		CutToPlayer();
		EnterStreet();   // the street first, when the map has it (ACStreet.cpp)
		break;

	case EACBeat::DuelOne:
		bBrotherGone = false;
		bVeePleaded = false;
		bSorrySaid = false;
		if (Player && Wife)
		{
			// walked in from the landing (the house): the fight begins where he is; jumped here or retaken: at the mark
			const AActor* Enter = Find(TEXT("Mark_BedroomEnter"));
			const bool bWalkedIn = Enter && FVector::Dist2D(Player->GetActorLocation(), Enter->GetActorLocation()) < 700.0f
				&& FMath::Abs(Player->GetActorLocation().Z - Enter->GetActorLocation().Z) < 150.0f && GWalkedIntoDuelOne;
			if (!bWalkedIn)
			{
				Place(Player, TEXT("Mark_BedroomEnter"));
			}
			GWalkedIntoDuelOne = false;
			Player->ResetForTake(Player->GetActorTransform());
			// His note 23 (Nov 13 night): she no longer simply appears. The first time in a night he goes to the
			// washstand ("Go up and wash", she told him), she comes in behind him and attacks once, and the fight
			// begins when he pushes her off. A retake starts at the fight itself.
			bAmbush = !bAmbushDone && Find(TEXT("Mark_BedWash")) != nullptr;
			if (bAmbush)
			{
				Player->SetAgency(EACAgency::Walk);
				Wife->SetDormant(true);
			}
			else
			{
				Place(Wife, TEXT("Mark_WifeStart"));
				StartDuelOne();
			}
		}
		CutToPlayer();
		break;

	case EACBeat::DuelTwo:
		bBrotherGone = false;
		bVeePleaded = false;
		bSorrySaid = false;
		if (Player && Wife && Brother)
		{
			Place(Player, TEXT("Mark_Duel_Accused"));
			Place(Wife, TEXT("Mark_Duel_Wife"));
			Place(Brother, TEXT("Mark_BedroomDoor"));
			Player->ResetForTake(Player->GetActorTransform());
			Player->SetAgency(EACAgency::Fight);
			Player->bGunAllowed = true;       // at his brother, yes
			Player->bMeterEnabled = true;
			Wife->SetDormant(false);
			Wife->BeginPhaseTwo();
			Brother->SetDormant(false);
			Brother->BeginGunman(3.0f, 5.0f);   // two hits and he runs (Nov 13: "I can just shoot Axon and he doesn't die?")
			LegsOnly(Brother);
			Checkpoint();
		}
		CutToPlayer();
		break;

	case EACBeat::DuelThree:
		if (Player && Wife && Brother)
		{
			if (!bKeepStage)
			{
				Place(Player, TEXT("Mark_Duel_Accused"));
				Place(Wife, TEXT("Mark_Duel_Wife"));
				Player->ResetForTake(Player->GetActorTransform());
				Wife->SetDormant(false);
				if (!bBrotherGone)
				{
					Place(Brother, TEXT("Mark_BedroomDoor"));
					Brother->SetDormant(false);
					Brother->BeginGunman(3.0f, 5.0f);   // two hits and he runs (Nov 13: "I can just shoot Axon and he doesn't die?")
					LegsOnly(Brother);
				}
			}
			Player->UnlockPose();
			Player->SetAgency(EACAgency::Fight);
			Player->bGunAllowed = true;       // he has raised it: now he will
			Player->bMeterEnabled = true;
			Player->SetMeter(1.0f);
			Player->UseTool(EACTool::Knife);
			Wife->SetDormant(false);
			Wife->UnlockPose();
			Wife->BeginPhaseThree();
			Checkpoint();
		}
		CutToPlayer();
		break;

	case EACBeat::Rampage:
		Kills = 0;
		LastVictim = -1;
		if (Player)
		{
			Place(Player, TEXT("Mark_DreamStart"));
			Player->UseTool(EACTool::Knife);   // the sword is gone (his ban, day one): the pistol and the knife, as in every fight
			Pose(Player, EACPose::Ready);
		}
		break;

	case EACBeat::RoofDuel:
		CutToPlayer();   // A4: as the bedroom's fights do (a retake after a fall in a story shot kept its bars)
		if (Player && Brother)
		{
			Place(Player, TEXT("Mark_Roof_Accused"));
			Place(Brother, TEXT("Mark_Roof_Brother"));
			Player->ResetForTake(Player->GetActorTransform());
			Player->UseTool(EACTool::Knife);  // pistol and knife, as everywhere
			Player->bGunAllowed = true;
			Player->bMeterEnabled = false;
			Brother->SetDormant(false);
			// With the camera never leaving the player's hands the pistol can be fired without pause: six points of
			// damage (he yields at 2 of 8) were gone in under eight seconds. He takes fourteen here; a bullet sent
			// back still counts double, so stopping his shots is still the quick way.
			// three hits on the roof (NOW A5; he took fourteen); his play, Nov 15 evening: "he dies way too quick, the fight is
			// too easy": eight (a bullet knocked back counts two), and his bar now empties as he gives up
			Brother->BeginGunman(2.0f, CVarACRoofAxon.GetValueOnGameThread());
			// ... and still "the fight is too easy" with the trigger held (claude-fight, Nov 15 night): braced, a plain shot
			// grazes him (ac.RoofPlain); his bullet knocked back, the steady shot after it, or a shot while he reloads after
			// each string counts whole; past half he fires quicker and longer strings. ac.FightV1 1: as before.
			{
				static const IConsoleVariable* FightV1 = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.FightV1"));
				static const IConsoleVariable* RoofPlain = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.RoofPlain"));
				const bool bOld = FightV1 && FightV1->GetInt() != 0;
				if (!bOld)
				{
					// (a perfect test hand still had him in five seconds: every bullet met goes back for two and the steady
					// shot after it is two more, so he carries four more points under these rules)
					Brother->BeginGunman(2.0f, CVarACRoofAxon.GetValueOnGameThread() + 10.0f);
					// his guard, as hers (his play of it, 23:10: "Axon fight doesn't feel like a real fight like Vee"): plain shots
					// and bullets knocked back wear it; broken, he is down on a knee long enough to be run at across the roof
					Brother->MaxPosture = 5.0f;
					Brother->BrokenTime = 3.6f;
				}
				Brother->bRoofRules = !bOld;
				Brother->PlainShotScale = bOld ? 1.0f : FMath::Clamp(RoofPlain ? RoofPlain->GetFloat() : 0.5f, 0.0f, 1.0f);
			}
			Brother->Limp(true);                // the leg shot in the bedroom (his play, Nov 15 evening)
			Brother->WalkSpeed = 75.0f;
			// his bedroom lines are the bedroom's: the take's reset had freed them to come again up here (his play, Nov 15:
			// "some of it reused on the roof")
			Brother->LinesSaid.Add(TEXT("They told me you'd come quietly."));
			Brother->LinesSaid.Add(TEXT("You taught me this. Breathe out, you said."));
			UACSoundBank::Play(this, TEXT("knife_draw"), 0.16f);   // was 0.5: the same hot scrape as the bedroom's (Nov 15)
			Checkpoint();
		}
		break;

	default:
		break;
	}
}

USceneComponent* AACDirector::VoiceFrom() const
{
	// In the night a body in the room speaks from where it stands (his note 33, Nov 14); the court's words, a card's
	// and the clerk's are heard everywhere at once.
	// (and the 141's: his play of Nov 15 evening, "make Clyde's dialogue a little louder"; from his body the camera's six
	// metres took it down, and the mixer's ceiling leaves no other room)
	if (Beat < EACBeat::Home || Beat == EACBeat::Charge4 || Beat >= EACBeat::Verdict || Beat == EACBeat::Rampage)
	{
		return nullptr;
	}
	const AActor* Body = SpeakerActor();
	return Body && Body != Judge.Get() ? Body->GetRootComponent() : nullptr;
}

const AActor* AACDirector::SpeakerActor() const
{
	if (Speaker == TEXT("THE COURT")) { return Judge.Get(); }
	if (Speaker == TEXT("VEE")) { return Wife.Get(); }
	if (Speaker == TEXT("AXON")) { return Brother.Get(); }
	if (Speaker == TEXT("CLYDE") || Speaker == TEXT("THE ACCUSED")) { return Accused(); }
	return nullptr;
}

// The voice waits' clock: the world's undilated time. In play that is real time (a line plays at its own speed through
// slow motion and hitstop); in a fixed-step recording (-benchmark -fps=30) it follows the frames, so a line is waited
// out on film as it is in play (Nov 15: a recording ran five times slower than real time and every wait collapsed).
// (his play, Nov 16 00:00: "the judge got cut off mid dialogue announcing Count 2": real time ran on while the film was
// held and his line was paused with it, so on resume the gavel swung at once and the cut stopped him. The world's audio
// clock stops when the game is held, as the voices do, and is never dilated; it follows the frames in a fixed-step run.)
static double VoiceClock(const UObject* Context)
{
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	return World ? World->GetAudioTimeSeconds() : FPlatformTime::Seconds();
}

void AACDirector::Say(const TCHAR* Who, const TCHAR* What)
{
	const bool bNew = Line != What || Speaker != Who;
	Speaker = Who;
	Line = What;
	if (!bNew || CVarACVoice.GetValueOnGameThread() == 0)
	{
		return;
	}
	const FName Voice = UACSoundBank::VoiceFor(Line);
	if (!Voice.IsNone() && UACSoundBank::Exists(this, Voice))
	{
		UACSoundBank::Play(this, Voice, 1.0f, 1.0f, 0.0f, VoiceFrom());
		UACSoundBank::SpeakAs(this, FName(Who));   // one line at a time from each mouth (his play, Nov 15)
		VoiceEndsAt = VoiceClock(this) + UACSoundBank::Duration(this, Voice) + 0.35;
		// In a fight a scene's line goes once it has been said (Nov 13: Axon's apology stayed up for the rest of the fight).
		const AACPlayer* Him = Accused();
		LineClearsAt = Him && Him->GetAgency() == EACAgency::Fight ? VoiceEndsAt + 1.2 : 0.0;
	}
}

void AACDirector::Speak(const TCHAR* Who, const TCHAR* What, FName VoiceName)
{
	Say(Who, What);   // a line in the table speaks itself; an older one keeps its own recording
	if (UACSoundBank::VoiceFor(What).IsNone() && CVarACVoice.GetValueOnGameThread() != 0)
	{
		UACSoundBank::Play(this, VoiceName, 1.0f, 1.0f, 0.0f, VoiceFrom());
		UACSoundBank::SpeakAs(this, FName(Who));
		VoiceEndsAt = VoiceClock(this) + UACSoundBank::Duration(this, VoiceName) + 0.35;
	}
}

namespace
{
	struct FHandRow { int32 Met = 0; int32 Taken = 0; int32 Take = 0; double Seconds = 0.0; };
	FHandRow HandRows[32];
}

void AACDirector::WriteFrameReport() const
{
	FString Text;
	const UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
	FVector2D Size(0, 0);
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->GetViewportSize(Size);
	}
	Text += FString::Printf(TEXT("gpu: %s\n"), *FPlatformMisc::GetPrimaryGPUBrand());
	Text += FString::Printf(TEXT("picture: %d x %d, quality %d (-1 means mixed), measured cpu %.0f gpu %.0f\n"),
		static_cast<int32>(Size.X), static_cast<int32>(Size.Y),
		Settings ? Settings->GetOverallScalabilityLevel() : -9,
		Settings ? Settings->GetLastCPUBenchmarkResult() : -1.0f, Settings ? Settings->GetLastGPUBenchmarkResult() : -1.0f);
	Text += ACUpscale::Describe() + TEXT("\n");
	Text += TEXT("beat  frames  mean_ms  worst_ms  over_16ms  over_33ms\n");
	int32 Count = 0;
	double Sum = 0.0;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Frames); ++Index)
	{
		const FBeatFrames& Row = Frames[Index];
		if (Row.Count > 0)
		{
			Text += FString::Printf(TEXT("%4d  %6d  %7.2f  %8.1f  %9d  %9d\n"), Index, Row.Count, 1000.0 * Row.Sum / Row.Count, 1000.0 * Row.Worst, Row.Over16, Row.Over33);
			Count += Row.Count;
			Sum += Row.Sum;
		}
	}
	Text += FString::Printf(TEXT(" all  %6d  %7.2f\n"), Count, Count > 0 ? 1000.0 * Sum / Count : 0.0);
	if (CVarACAutoHuman.GetValueOnGameThread() > 0)
	{
		Text += FString::Printf(TEXT("hand: %d ms reaction\nbeat  seconds  met  taken  take\n"), CVarACAutoHuman.GetValueOnGameThread());
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(HandRows); ++Index)
		{
			const FHandRow& Row = HandRows[Index];
			if (Row.Met + Row.Taken > 0)
			{
				Text += FString::Printf(TEXT("%4d  %7.1f  %3d  %5d  %4d\n"), Index, Row.Seconds, Row.Met, Row.Taken, Row.Take);
			}
		}
	}
	FFileHelper::SaveStringToFile(Text, *(FPaths::ProjectSavedDir() / TEXT("selfplay_frames.txt")));
}

void AACDirector::HandReport()
{
	if (!(bAutoPlay || CVarACAutoPlay.GetValueOnGameThread() != 0) || Beat == EACBeat::Count)
	{
		return;
	}
	const AACPlayer* Player = Accused();
	const AACGameMode* GameMode = GetWorld()->GetAuthGameMode<AACGameMode>();
	if (!Player || !GameMode)
	{
		return;
	}
	// The game's own clock, undilated: under a fixed frame step (t.OverrideFPS, the test tools) wall time means nothing.
	const double RealNow = GetWorld()->GetRealTimeSeconds();
	UE_LOG(LogTemp, Display, TEXT("ACSTAT beat=%d seconds=%.1f met=%d taken=%d take=%d hand=%d blocked=%d slipped=%d"),
		static_cast<int32>(Beat), StatStamp > 0.0 ? RealNow - StatStamp : 0.0,
		Player->ParriedTotal - StatParried, Player->StruckTotal - StatStruck, GameMode->GetTake(), CVarACAutoHuman.GetValueOnGameThread(),
		Player->BlockedTotal - StatBlocked, Player->DodgedTotal - StatDodged);
	StatBlocked = Player->BlockedTotal;
	StatDodged = Player->DodgedTotal;
	const int32 BeatNumber = static_cast<int32>(Beat);
	if (BeatNumber >= 0 && BeatNumber < UE_ARRAY_COUNT(HandRows))
	{
		HandRows[BeatNumber].Met += Player->ParriedTotal - StatParried;
		HandRows[BeatNumber].Taken += Player->StruckTotal - StatStruck;
		HandRows[BeatNumber].Take = GameMode->GetTake();
		HandRows[BeatNumber].Seconds += StatStamp > 0.0 ? RealNow - StatStamp : 0.0;
	}
	StatParried = Player->ParriedTotal;
	StatStruck = Player->StruckTotal;
	StatStamp = RealNow;
}

void AACDirector::AutoPlayTick(float Step)
{
	// -ACMenuShots: on the title card the test opens the settings, photographs every page over a different
	// picture, changes the quality once to prove the picture answers, and closes it again.
	static const bool bMenuShots = FParse::Param(FCommandLine::Get(), TEXT("ACMenuShots"));
	static int32 MenuStep = 0;
	static float MenuClock = 0.0f;
	if (bMenuShots && Beat == EACBeat::Title && MenuStep < 16)
	{
		FACMenu& Menu = FACMenu::Get();
		MenuClock += FApp::GetDeltaTime();
		if (MenuStep == 0 && BeatClock > 1.0f)
		{
			Menu.Open(GetWorld());
			Menu.Key(EACMenuKey::Preview);
			Menu.Key(EACMenuKey::Mode);
			MenuStep = 1;
			MenuClock = 0.0f;
		}
		else if (MenuStep >= 1 && MenuClock > 2.2f)
		{
			MenuClock = 0.0f;
			if (MenuStep % 2 == 1)
			{
				FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("menu_%02d"), MenuStep / 2), true, false);
			}
			else if (MenuStep < 14)
			{
				Menu.Key(EACMenuKey::PageNext);
				Menu.Key(EACMenuKey::Preview);
				if (MenuStep == 12)
				{
					Menu.Page = 0;
					Menu.Row = 0;
					Menu.Key(EACMenuKey::Left);   // Ultra to High: the last picture is taken at another quality
					Menu.Key(EACMenuKey::Left);
				}
			}
			else
			{
				Menu.Page = 0;
				Menu.Row = 0;
				Menu.Key(EACMenuKey::Right);
				Menu.Key(EACMenuKey::Right);      // and back
				Menu.Close();
			}
			++MenuStep;
		}
		return;
	}

	AACPlayer* Player = Accused();
	const int32 Human = CVarACAutoHuman.GetValueOnGameThread();
	if (Human <= 0)
	{
		CVarACAutoParry->Set(0.1f, ECVF_SetByConsole);   // the perfect hand: every blow is met
	}
	else if (Player)
	{
		// The hand with nerves. It answers a tell the way a person does: a reaction time later, a little
		// different every time, and now and then not at all. It tests what a perfect hand cannot:
		// being hit, falling, the retake, and whether the film can still be finished.
		CVarACAutoParry->Set(-1.0f, ECVF_SetByConsole);
		const double T = GetWorld()->GetTimeSeconds();
		for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
		{
			const bool bTelling = It->IsTelling();
			const bool bSeen = HandSaw.Contains(*It);
			if (bTelling && !bSeen)
			{
				HandSaw.Add(*It);
				if (FMath::FRand() > 0.04f)
				{
					const float Mean = Human / 1000.0f;
					const float Bell = FMath::Sqrt(-2.0f * FMath::Loge(FMath::Max(FMath::FRand(), 1.e-6f))) * FMath::Cos(2.0f * PI * FMath::FRand());
					HandPresses.Add(T + FMath::Max(0.15f, Mean + Mean * 0.16f * Bell));
				}
			}
			else if (!bTelling && bSeen)
			{
				HandSaw.Remove(*It);
			}
		}
		for (int32 Index = HandPresses.Num() - 1; Index >= 0; --Index)
		{
			if (T >= HandPresses[Index])
			{
				HandPresses.RemoveAtSwap(Index);
				Player->InputParry();
			}
		}
	}

	// The button: pressed a moment after the film asks for it. Faster in the last charge.
	if (bWaitingForButton)
	{
		AutoHold += Step;
		if (AutoHold > (Beat == EACBeat::Rampage ? 0.3f : 0.8f))
		{
			AutoHold = 0.0f;
			bPressed = true;
		}
	}
	else
	{
		AutoHold = 0.0f;
	}

	// The kitchen: round the table to the far door.
	if (Beat == EACBeat::Home && Player)
	{
		const AActor* Stairs = Find(TEXT("Mark_HomeStairs"));
		const AActor* Table = Find(TEXT("Mark_HomeTable"));
		if (Stairs && Table)
		{
			const FVector Here = Player->GetActorLocation();
			const FVector Side = Table->GetActorLocation() + FVector(-110.0f, -150.0f, 0.0f);
			const bool bPastTable = Here.X > Side.X - 20.0f;
			const FVector Goal = bPastTable ? Stairs->GetActorLocation() : Side;
			const AActor* Hall = Find(TEXT("Mark_HomeHall"));
			const AActor* Foot = Find(TEXT("Mark_HomeStairFoot"));
			const AActor* Top = Find(TEXT("Mark_HomeStairTop"));
			const AActor* Door = Find(TEXT("Mark_HomeBedroomDoor"));
			if (Hall && Foot && Top && Door && bPastTable)
			{
				// in the house (Nov 13 night): an ordered walk, each point passed within half a metre
				const FVector H = Hall->GetActorLocation(), F = Foot->GetActorLocation(), T = Top->GetActorLocation(), D = Door->GetActorLocation();
				const FVector Route[] = { H, FVector(H.X, F.Y + 50.0f, H.Z), F + FVector(0.0f, 40.0f, 0.0f), T, D, D + FVector(250.0f, 0.0f, 0.0f) };
				static int32 Leg = 0;
				if (Here.X < H.X - 120.0f && Here.Z < T.Z - 100.0f)
				{
					Leg = 0;   // still in the kitchen
				}
				if (Leg < UE_ARRAY_COUNT(Route) - 1 && FVector::Dist2D(Here, Route[Leg]) < 50.0f)
				{
					++Leg;
				}
				Player->AddMovementInput((Route[Leg] - Here).GetSafeNormal2D(), 1.0f);
			}
			else if (FVector::Dist2D(Here, Stairs->GetActorLocation()) > 90.0f)
			{
				Player->AddMovementInput((Goal - Here).GetSafeNormal2D(), 1.0f);
			}
		}
	}

	// The bedroom (his note 23): to the washstand, where she comes in behind him.
	if (Beat == EACBeat::DuelOne && bAmbush && StepIndex == 0 && Player)
	{
		if (const AActor* Wash = Find(TEXT("Mark_BedWash")))
		{
			if (FVector::Dist2D(Player->GetActorLocation(), Wash->GetActorLocation()) > 70.0f)
			{
				Player->AddMovementInput((Wash->GetActorLocation() - Player->GetActorLocation()).GetSafeNormal2D(), 1.0f);
			}
		}
	}

	// The sword is out: the test hand cuts at whoever is in reach and not about to strike.
	if (Player && Player->IsSwordOut() && Player->GetAgency() == EACAgency::Fight && Beat != EACBeat::Rampage)
	{
		// It cuts when she is open, as a person who has learned the fight does, and now and then tries her guard.
		static float AutoCut = 0.0f;
		AutoCut += Step;
		for (TActorIterator<AACEnemy> It(GetWorld()); It; ++It)
		{
			const bool bWorthIt = It->IsOpen() ? AutoCut > 0.2f : (AutoCut > 2.2f && !It->IsTelling());
			if (bWorthIt && !It->IsDormant() && !It->IsDown() && !It->IsSpent()
				&& FVector::Dist2D(It->GetActorLocation(), Player->GetActorLocation()) < 300.0f)
			{
				AutoCut = 0.0f;
				Player->InputPrimary();
				break;
			}
		}
	}

	// The pistol: the test hand keeps it on whoever it may shoot and fires when a shot would count. His brother
	// always; his wife only once he has raised it at her, and then when she is open or his shot is steady.
	AACEnemy* Mark = nullptr;
	if (Player && Player->GetAgency() == EACAgency::Fight && Player->bGunAllowed && !Player->IsSwordOut()
		&& (Beat == EACBeat::DuelTwo || Beat == EACBeat::DuelThree || Beat == EACBeat::RoofDuel))
	{
		if (Beat == EACBeat::DuelThree && Wife && !Wife->IsDormant() && !Wife->IsSpent() && (Wife->IsOpen() || Player->IsSteady()))
		{
			Mark = Wife;
		}
		else if (Brother && !Brother->IsDormant() && !Brother->IsCrawling())
		{
			Mark = Brother;
		}
	}
	if (Mark)
	{
		static float AutoFire = 0.0f;
		if (AController* Hands = Player->GetController())
		{
			FVector Eye;
			FRotator Looking;
			Hands->GetPlayerViewPoint(Eye, Looking);
			// Axon in the bedroom turns away every shot but one to the legs (his note 24): the hand aims at his knees.
			Hands->SetControlRotation((Mark->GetActorLocation() + FVector(0, 0, Mark->bLegsOnly ? -55.0f : 20.0f) - Eye).Rotation());
			AutoFire += Step;
			const UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
			if (AutoFire > 0.8f && !(Combat && Combat->IsInCut()))
			{
				AutoFire = 0.0f;
				Player->InputFire();
			}
		}
	}

	// Frame times, beat by beat. The first half second of a beat is left out: a cut loads things once.
	const int32 BeatIndex = static_cast<int32>(Beat);
	static int32 FramesToSkip = 0;   // a screenshot costs a fifth of a second: those frames are the test's, not the game's
	if (FramesToSkip > 0)
	{
		--FramesToSkip;
	}
	else if (BeatIndex >= 0 && BeatIndex < UE_ARRAY_COUNT(Frames) && BeatClock > 0.5f)
	{
		const double Frame = FApp::GetDeltaTime();
		FBeatFrames& Row = Frames[BeatIndex];
		++Row.Count;
		Row.Sum += Frame;
		Row.Worst = FMath::Max(Row.Worst, Frame);
		Row.Over16 += Frame > 0.0167 ? 1 : 0;
		Row.Over33 += Frame > 0.0334 ? 1 : 0;
	}

	// A picture of every beat, and a few more in the long ones.
	if (bAutoShots)
	{
		const float Next = ShotsThisBeat == 0 ? 1.3f : 1.3f + ShotsThisBeat * 7.0f;
		if (BeatClock >= Next && ShotsThisBeat < 6)
		{
			++ShotsThisBeat;
			const FString Name = FString::Printf(TEXT("auto_%03d_beat%02d"), ShotsTaken++, static_cast<int32>(Beat));
			FScreenshotRequest::RequestScreenshot(Name, true, false);
			FramesToSkip = 4;
		}
	}
	if (bAutoQuit && Beat == EACBeat::End && BeatClock > 4.0f)
	{
		WriteFrameReport();
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
	}
}

void AACDirector::SetFire(bool bLit)
{
	for (TActorIterator<AACFire> It(GetWorld()); It; ++It)
	{
		It->SetLit(bLit);
	}
	// His note 12 (Nov 13 night): at the fire Clyde was lit blue from the front with the flames behind him. Lit, the
	// figure light turns to the fire's colour and moves to the fire's side of him, and the cold night is taken down.
	static FLinearColor KickColour = FLinearColor::White, NightColour = FLinearColor::White;
	static float KickBright = -1.0f, NightBright = -1.0f;
	static FVector KickAt = FVector::ZeroVector;
	if (AActor* Kick = Find(TEXT("Front_Kicker")))
	{
		if (ULocalLightComponent* Light = Kick->FindComponentByClass<ULocalLightComponent>())
		{
			if (KickBright < 0.0f)
			{
				KickBright = Light->Intensity;
				KickColour = Light->GetLightColor();
				KickAt = Kick->GetActorLocation();
			}
			const AActor* Mark = Find(TEXT("Mark_Frag3_Accused"));
			const FVector Him = Mark ? Mark->GetActorLocation() : KickAt;
			Kick->SetActorLocation(bLit ? Him + FVector(260.0f, 60.0f, 210.0f) : KickAt);   // toward the house and the fire
			Light->SetLightColor(bLit ? FLinearColor(1.0f, 0.52f, 0.22f) : KickColour);
			Light->SetIntensity(bLit ? KickBright * 2.2f : KickBright * 2.0f);   // (unlit x2: before the match he was a black shape on black, review three and the self-play)
			Light->SetAttenuationRadius(bLit ? 700.0f : 520.0f);
		}
	}
	if (AActor* Night = Find(TEXT("Front_Night")))
	{
		if (ULocalLightComponent* Light = Night->FindComponentByClass<ULocalLightComponent>())
		{
			if (NightBright < 0.0f)
			{
				NightBright = Light->Intensity;
				NightColour = Light->GetLightColor();
			}
			Light->SetIntensity(bLit ? NightBright * 0.3f : NightBright * 2.2f);
		}
	}
}

void AACDirector::Hush()
{
	UACSoundBank::Music(this, NAME_None);
	UACSoundBank::Ambience(this, NAME_None);
}

void AACDirector::Score()
{
	FName Music = NAME_None;
	FName Room = NAME_None;
	float MusicLevel = 0.45f;
	float RoomLevel = 0.5f;
	float MusicFade = 0.0f;
	switch (Beat)
	{
	case EACBeat::Title:
		Music = TEXT("music_court"); Room = TEXT("amb_court"); MusicLevel = 0.32f; RoomLevel = 0.35f; break;   // the menu is not silent
	case EACBeat::CourtOpen:
		Room = TEXT("amb_court"); break;   // the film begins in the dark with the room only: the music waits for the first count
	case EACBeat::Charge1:
	case EACBeat::Charge2:
	case EACBeat::Charge3:
	case EACBeat::Charge4:
	case EACBeat::CourtTurn:
		Music = TEXT("music_court"); Room = TEXT("amb_court"); break;
	case EACBeat::Verdict:
		Room = TEXT("amb_court"); break;                       // no music: only the room, and the answer
	case EACBeat::Fragment1:
		Room = TEXT("amb_room"); Music = TEXT("music_court"); MusicLevel = 0.22f; break;
	case EACBeat::WifeFalls:
	case EACBeat::BrotherEnters:
	case EACBeat::Draws:
		Room = TEXT("amb_room"); break;                        // the night's own beats: no score   // the court's score goes on under its exhibits, low (Nov 13: "the music keeps stopping")
	case EACBeat::Fragment2:
		Room = TEXT("amb_roof"); Music = TEXT("music_court"); MusicLevel = 0.22f; break;
	case EACBeat::BrotherFalls:
		Room = CVarACRoofRain.GetValueOnGameThread() != 0 ? TEXT("amb_street") : TEXT("amb_roof"); break;   // the street's air (rain, the town) under the drizzle
	case EACBeat::Fragment3:
		Room = TEXT("amb_fire"); RoomLevel = 0.9f; Music = TEXT("music_court"); MusicLevel = 0.22f; break;
	case EACBeat::Fire:
		// the street's night until he lights it (his note 43: the fire was heard before there was one)
		Music = TEXT("music_home"); MusicLevel = 0.45f; Room = TEXT("amb_roof"); RoomLevel = 0.2f; break;   // Nov 13, the human: the fire "needs sfx" (it had the roof's wind)
	case EACBeat::Home:
		Music = TEXT("music_home"); MusicLevel = 0.5f; Room = TEXT("amb_room"); break;   // Nov 13, the human: "a constant hiss in kitchen" (amb_home); the made room tone is clean
	case EACBeat::DuelOne:
		// His note 21 (Nov 14): the kitchen's music cut to the fight's at the bedroom door. Now the stair takes the kitchen's
		// away, the bedroom is only its room while he washes, and the fight's music comes in on her blow (TickAmbush).
		if (!bAmbushDone && Find(TEXT("Mark_BedWash")))
		{
			Room = TEXT("amb_room"); MusicFade = 2.0f; break;
		}
		Music = TEXT("music_duel"); MusicLevel = 0.30f; Room = TEXT("amb_room"); break;
	case EACBeat::DuelTwo:
		Music = TEXT("music_duel"); MusicLevel = 0.40f; Room = TEXT("amb_room"); break;
	case EACBeat::DuelThree:
		Music = TEXT("music_duel"); MusicLevel = 0.52f; Room = TEXT("amb_room"); break;
	case EACBeat::RoofDuel:
		Music = TEXT("music_duel"); MusicLevel = 0.45f; Room = CVarACRoofRain.GetValueOnGameThread() != 0 ? TEXT("amb_street") : TEXT("amb_roof"); break;
	case EACBeat::Rampage:
		Music = TEXT("music_charge"); MusicLevel = 0.68f; Room = TEXT("amb_dream"); break;
	case EACBeat::End:
		break;   // the blow's silence first: the music comes up 1.8 s into the title (TickBeat, End)
	default:
		break;                                                  // the title, the practice room: silence
	}
	// Room tones were generated at very different loudness; each has its own level unless the beat set one.
	if (FMath::IsNearlyEqual(RoomLevel, 0.5f))
	{
		if (Room == TEXT("amb_home")) { RoomLevel = 0.19f; }
		else if (Room == TEXT("amb_room")) { RoomLevel = 0.7f; }   // the made one (make_room_tone.py) is 17 dB quieter than the generated one it replaced
		else if (Room == TEXT("amb_roof")) { RoomLevel = 0.24f; }
		else if (Room == TEXT("amb_dream")) { RoomLevel = 0.32f; }
	}
	UACSoundBank::Music(this, Music, MusicLevel, MusicFade);
	UACSoundBank::Ambience(this, Room, RoomLevel);
	bHomeMusicOut = false;
}

void AACDirector::NextKill()
{
	AACPlayer* Player = Accused();
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	const AActor* Start = Find(TEXT("Mark_DreamStart"));
	if (!Player || !Combat || !Start || Crowd.Num() == 0)
	{
		Kills = CountFour;
		return;
	}
	// The one before stays where it fell.
	if (Crowd.IsValidIndex(LastVictim) && Crowd[LastVictim])
	{
		Crowd[LastVictim]->LockPose(EACPose::Down);
	}

	// The count runs ahead of the hand: one at a time at first, then by threes and fives.
	const int32 Stride = Kills < 12 ? 1 : (Kills < 40 ? 3 : 5);
	Kills = FMath::Min(Kills + Stride, CountFour);
	CountShown = Kills;

	// Each figure is caught in the act: drawing, aiming, already thrown. They came armed (the firm): pistols and knives.
	// His hands are his own: the knife in the left (the riposte, the thrust), the pistol in the right (the shot).
	static const EACPose Blows[] = { EACPose::Riposte, EACPose::Fire, EACPose::E_ThrustStrike, EACPose::Fire, EACPose::Riposte, EACPose::Aim, EACPose::E_HeavyStrike };
	static const EACPose Falls[] = { EACPose::Reel, EACPose::E_Thrown, EACPose::E_Broken, EACPose::Reel, EACPose::E_Windup, EACPose::E_Thrown, EACPose::E_HeavyWindup };
	static const EACHeld Arms[] = { EACHeld::KnifeForward, EACHeld::Pistol, EACHeld::KnifeForward, EACHeld::Pistol, EACHeld::None, EACHeld::Pistol, EACHeld::KnifeForward };
	static const bool Shot[] = { false, true, false, true, false, true, false };
	const int32 Pick = FMath::RandRange(0, UE_ARRAY_COUNT(Blows) - 1);

	// Walk the hall: each kill a few steps further in, a little to one side or the other.
	LastVictim = (LastVictim + 1) % Crowd.Num();
	AACExtra* Victim = Crowd[LastVictim];
	const FVector Along = Start->GetActorForwardVector().GetSafeNormal2D();
	const FVector Across = FVector::CrossProduct(FVector::UpVector, Along);
	const int32 Step = LastVictim;
	const bool bTurned = FMath::RandBool();
	const FVector Facing = bTurned ? -Along : Along;
	FVector Spot = Start->GetActorLocation() + Along * (260.0f + Step * 150.0f) + Across * FMath::FRandRange(-420.0f, 420.0f);
	Spot.Z = Player->GetActorLocation().Z;
	Player->SetActorLocationAndRotation(Spot, Facing.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
	Player->LockPose(Blows[Pick]);
	if (Victim)
	{
		FVector There = Spot + Facing * FMath::FRandRange(135.0f, 175.0f);
		There.Z = Victim->GetActorLocation().Z;
		Victim->SetActorLocationAndRotation(There, (-Facing).Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
		Victim->Hold(Arms[Pick], EACHeld::None);
		Victim->LockPose(Falls[Pick]);
		Combat->CutToPair(Player, Victim, FMath::RandBool() ? 1.0f : -1.0f, FMath::FRandRange(0.62f, 1.25f));
		Combat->Clash((Spot + There) * 0.5f + FVector(0, 0, 30.0f), Shot[Pick]);
		UACSoundBank::Play(this, TEXT("hit"), 0.8f, 1.0f, 0.08f);
		if (Shot[Pick])
		{
			UACSoundBank::Play(this, TEXT("pistol"), 0.65f, 1.0f, 0.04f);   // his shot
		}
	}
	Combat->Hitstop(0.05f);
	UACSoundBank::Play(this, TEXT("swing"), 0.8f, 1.0f + 0.08f * Kills / static_cast<float>(CountFour), 0.12f);
	LastKillReal = FPlatformTime::Seconds();
}

bool AACDirector::After(float Seconds) const
{
	// (the menu's court voice never holds the film)
	return StepTime >= Seconds && VoiceClock(this) >= VoiceEndsAt && (Beat == EACBeat::Title || !UACSoundBank::IsSpeaking(this));
}

void AACDirector::StrikeMatch(AACPlayer* Player)
{
	// His notes 13, 35 and 43 (Nov 14): no more snap to a walking key. He kneels and strikes a match (the
	// generated-video clip, claude-vidmo's batch two); the flame catches as the match falls.
	if (Player)
	{
		// he faces the house he is lighting (his second play); the house and its fire lie this way from his mark
		Player->SetActorRotation(FRotator(0.0f, FVector(260.0f, 60.0f, 0.0f).Rotation().Yaw, 0.0f));
	}
	if (Player && Player->EnsureClip(TEXT("Vid_ClydeMatch")))
	{
		Player->PlayClip(TEXT("Vid_ClydeMatch"), 0.25f, 0.4f, true);
	}
	else
	{
		Pose(Player, EACPose::Walk0);
	}
	UACSoundBank::Play(this, TEXT("cloth"), 0.5f);
}

bool ACStreetOn();   // ACStreet.cpp

void AACDirector::ShowSlate(bool bRetake)
{
	// The scenes of the night, as a script numbers them.
	int32 Scene = 0;
	const TCHAR* Name = TEXT("");
	switch (Beat)
	{
	case EACBeat::Home: Scene = 1; Name = ACStreetOn() && Find(TEXT("Mark_StreetBus")) ? TEXT("THE STREET") : TEXT("HOME"); break;   // the night opens on the street (ACStreet.cpp)
	case EACBeat::DuelOne: case EACBeat::BrotherEnters: case EACBeat::DuelTwo: case EACBeat::Draws: case EACBeat::DuelThree:
	case EACBeat::WifeFalls: Scene = 2; Name = TEXT("THE BEDROOM"); break;
	case EACBeat::RoofDuel: case EACBeat::BrotherFalls: Scene = 3; Name = TEXT("THE ROOF"); break;
	case EACBeat::Fire: Scene = 4; Name = TEXT("THE FIRE"); break;
	default: return;   // the court has no slates: it shows its own cut
	}
	SceneTakes[Scene] = bRetake ? FMath::Max(SceneTakes[Scene], 1) + 1 : FMath::Max(SceneTakes[Scene], 1);   // the first fall makes take 2
	SlateScene = Scene;
	SlateName = Name;
	SlateTake = SceneTakes[Scene];
	SlateAt = FPlatformTime::Seconds();
	bSlateClapped = false;
}

static TAutoConsoleVariable<int32> CVarACClydeRaise(TEXT("ac.ClydeRaise"), 1,
	TEXT("P8 (his yes, Nov 15 02:53): over Vee at the end of the bedroom he raises the pistol as performed (a generated-video take on his body, held on the aim, the arm solve only bending it onto her), a metre and a half from her, and the shot kicks in his arm before the black. 0: the arm solved up from his side, 95 cm from her, the shot only heard (before Nov 15)."));

static TAutoConsoleVariable<float> CVarACClydeRaisePace(TEXT("ac.ClydeRaisePace"), 0.85f,
	TEXT("P8: the speed of his performed raise over Vee (1: the take's own; his fight moves' ac.PlayerPace does not apply to it)."));

static TAutoConsoleVariable<float> CVarACFocus(TEXT("ac.Focus"), 2.2f,
	TEXT("C3: the f-stop of a composed shot's focus on who speaks or on the one in the middle of the picture (smaller: softer behind; 0: no focus effect)."));
// His play, Nov 15 evening: "we should also leverage depth of field, have them a little blurred; we haven't been using a
// lot of those cinematography techniques": in the court's composed shots the focus is shallow, the gallery soft behind.
static TAutoConsoleVariable<float> CVarACCourtFocus(TEXT("ac.CourtFocus"), 1.2f,
	TEXT("The f-stop of the court's composed shots (on a full-frame lens; smaller: the gallery softer; 0: as every other shot, ac.Focus)."));
static TAutoConsoleVariable<float> CVarACGrade(TEXT("ac.Grade"), 1.0f,
	TEXT("C4: how strongly each reel wears its own grade over the global look (the court cool and flat, the night deep, the fire warm; 0: none)."));

void AACDirector::TickFocus()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	ACameraActor* Shot = PC ? Cast<ACameraActor>(PC->GetViewTarget()) : nullptr;
	if (!Shot || !Shot->GetCameraComponent())
	{
		return;
	}
	FPostProcessSettings& Look = Shot->GetCameraComponent()->PostProcessSettings;
	const float Stop = CVarACFocus.GetValueOnGameThread();
	if (Stop <= 0.0f)
	{
		Look.bOverride_DepthOfFieldFocalDistance = false;
		Look.bOverride_DepthOfFieldFstop = false;
		return;
	}
	// The subject: who is speaking, if the shot sees them; else whoever stands nearest the middle of its picture.
	const FVector Eye = Shot->GetActorLocation();
	const FVector Ahead = Shot->GetActorForwardVector();
	const AActor* Subject = nullptr;
	if (const AActor* Voice = SpeakerActor(); Voice && FVector::DotProduct((Voice->GetActorLocation() - Eye).GetSafeNormal(), Ahead) > 0.85f)
	{
		Subject = Voice;
	}
	if (!Subject)
	{
		float Best = 0.80f;
		for (const AActor* Body : { static_cast<const AActor*>(Accused()), static_cast<const AActor*>(Wife.Get()), static_cast<const AActor*>(Brother.Get()), static_cast<const AActor*>(Judge.Get()) })
		{
			if (Body && !Body->IsHidden())
			{
				const float Centred = FVector::DotProduct((Body->GetActorLocation() - Eye).GetSafeNormal(), Ahead);
				if (Centred > Best)
				{
					Best = Centred;
					Subject = Body;
				}
			}
		}
	}
	if (!Subject)
	{
		return;
	}
	// to the face, not the feet: the body's middle and a little up
	const float Distance = FVector::Dist(Eye, Subject->GetActorLocation() + FVector(0.0, 0.0, 55.0));
	Look.bOverride_DepthOfFieldFocalDistance = true;
	Look.DepthOfFieldFocalDistance = FMath::Max(Distance, 50.0f);
	Look.bOverride_DepthOfFieldFstop = true;
	Look.DepthOfFieldFstop = Stop;
	const bool bCourt = Beat == EACBeat::CourtOpen || Beat == EACBeat::Charge1 || Beat == EACBeat::Charge2 || Beat == EACBeat::Charge3
		|| Beat == EACBeat::Charge4 || Beat == EACBeat::CourtTurn || Beat == EACBeat::Verdict;
	const float CourtStop = CVarACCourtFocus.GetValueOnGameThread();
	Look.bOverride_DepthOfFieldSensorWidth = bCourt && CourtStop > 0.0f;
	if (bCourt && CourtStop > 0.0f)
	{
		Look.DepthOfFieldFstop = CourtStop;
		Look.DepthOfFieldSensorWidth = 36.0f;   // a full-frame lens at the same angle: a longer lens, a shallower field
	}
	if (Shot == PreviewCam && (Beat == EACBeat::CourtOpen || Beat == EACBeat::Verdict))
	{
		// the gavel's close-ups: in focus on the block and the gavel's head, not the judge behind them (his play, Nov 15
		// evening: "I can't even make out the hammer")
		Look.DepthOfFieldFocalDistance = FMath::Max(FVector::Dist(Eye, BenchBlockTop), 30.0f);
		Look.DepthOfFieldFstop = 5.6f;
		Look.bOverride_DepthOfFieldSensorWidth = false;
	}
	Shot->GetCameraComponent()->PostProcessBlendWeight = 1.0f;
}

void AACDirector::ApplyReelGrade()
{
	// Which reel: the court's cut (and its exhibits), the night, the fire; the 141 keeps the charge lane's own look.
	int32 Reel = 0;
	if (Beat >= EACBeat::Title && Beat <= EACBeat::CourtTurn) { Reel = 1; }
	else if (Beat == EACBeat::Charge4 || Beat == EACBeat::Verdict || Beat == EACBeat::End) { Reel = 1; }
	else if (Beat >= EACBeat::Home && Beat <= EACBeat::BrotherFalls) { Reel = 2; }
	else if (Beat == EACBeat::Fire) { Reel = 3; }
	const float Strength = FMath::Clamp(CVarACGrade.GetValueOnGameThread(), 0.0f, 2.0f);
	const int32 Key = Reel * 1000 + FMath::RoundToInt(Strength * 100.0f);
	if (Key == ReelGraded)
	{
		return;
	}
	ReelGraded = Key;
	if (!ReelLook)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ReelLook = GetWorld()->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, Params);
		if (!ReelLook)
		{
			return;
		}
		ReelLook->bUnbound = true;
		ReelLook->Priority = 1.0f;   // over the global look (and under nothing else): the settings' own sliders still work on that
	}
	FPostProcessSettings Grade;
	const auto Mix = [Strength](float Neutral, float Graded) { return FMath::Lerp(Neutral, Graded, Strength); };
	if (Reel == 1)
	{
		// The court's version: the record. Cooler, flatter, paler; its exhibits of the night are the same cold record.
		Grade.bOverride_WhiteTemp = true; Grade.WhiteTemp = Mix(6500.0f, 7300.0f);
		Grade.bOverride_ColorSaturation = true; Grade.ColorSaturation = FVector4(1, 1, 1, Mix(1.0f, 0.80f));
		Grade.bOverride_ColorContrast = true; Grade.ColorContrast = FVector4(1, 1, 1, Mix(1.0f, 0.93f));
	}
	else if (Reel == 2)
	{
		// The director's cut: the night as it was. Deeper blacks; the shadows cold as the moon, the lamps' light warm.
		Grade.bOverride_ColorContrast = true; Grade.ColorContrast = FVector4(1, 1, 1, Mix(1.0f, 1.08f));
		Grade.bOverride_ColorSaturation = true; Grade.ColorSaturation = FVector4(1, 1, 1, Mix(1.0f, 1.06f));
		Grade.bOverride_ColorGainShadows = true; Grade.ColorGainShadows = FVector4(Mix(1.0f, 0.94f), Mix(1.0f, 0.98f), Mix(1.0f, 1.07f), 1.0f);
		Grade.bOverride_ColorGainHighlights = true; Grade.ColorGainHighlights = FVector4(Mix(1.0f, 1.04f), 1.0f, Mix(1.0f, 0.95f), 1.0f);
	}
	else if (Reel == 3)
	{
		// The fire: warmer, the blacks kept.
		Grade.bOverride_WhiteTemp = true; Grade.WhiteTemp = Mix(6500.0f, 5800.0f);
		Grade.bOverride_ColorContrast = true; Grade.ColorContrast = FVector4(1, 1, 1, Mix(1.0f, 1.06f));
		Grade.bOverride_ColorSaturation = true; Grade.ColorSaturation = FVector4(1, 1, 1, Mix(1.0f, 1.08f));
	}
	ReelLook->Settings = Grade;
	ReelLook->BlendWeight = Reel == 0 ? 0.0f : 1.0f;
}

void AACDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ApplyReelGrade();   // C4 (cheap: it changes only when the reel or ac.Grade does)
	TickFocus();        // C3
	if (Beat == EACBeat::Home && !bHomeMusicOut)
	{
		const AActor* Foot = Find(TEXT("Mark_HomeStairFoot"));
		const AACPlayer* Climber = Accused();
		if (Foot && Climber && Climber->GetActorLocation().Z > Foot->GetActorLocation().Z + 110.0f)
		{
			bHomeMusicOut = true;
			UACSoundBank::Music(this, NAME_None, 0.0f, 3.5f);   // up the stair the kitchen's music goes (his note 21)
		}
	}
	// Grief under the fight (his second play: "can we have Clyde whimper or something or lightly sob the whole time?
	// Vee too?"): every few seconds, when nobody is speaking, a quiet shaking breath or a sob, from where they stand.
	if ((Beat == EACBeat::DuelOne || Beat == EACBeat::DuelTwo || Beat == EACBeat::DuelThree) && !bAmbush && Accused() && Accused()->GetAgency() == EACAgency::Fight && !UACSoundBank::IsSpeaking(this))
	{
		static double NextSob = 0.0;
		const double NowSob = FPlatformTime::Seconds();
		if (NextSob < NowSob - 30.0)
		{
			NextSob = NowSob + 4.0;
		}
		if (NowSob >= NextSob)
		{
			NextSob = NowSob + FMath::FRandRange(5.5, 9.0);
			AACPlayer* Him = Accused();
			const bool bHer = Wife && !Wife->IsDormant() && FMath::FRand() < 0.35f;
			if (bHer)
			{
				UACSoundBank::Play(this, TEXT("gr_vee_sob_2"), 0.28f, 1.0f, 0.04f, Wife->GetRootComponent());
			}
			else if (Him)
			{
				static const TCHAR* Sobs[] = { TEXT("gr_clyde_sob_1"), TEXT("gr_clyde_sob_2"), TEXT("gr_clyde_sob_3") };
				UACSoundBank::Play(this, Sobs[FMath::RandRange(0, 2)], 0.3f, 1.0f, 0.03f, Him->GetRootComponent());
			}
		}
	}
	// Out of the court his head is his own again (his blind-play night: "Clyde was always looking away": the look at the
	// judge was never let go, so all night he turned his head toward a bench a kilometre off). In the night he looks at
	// whoever is speaking to him nearby, else at whoever is fighting him, else where he is going.
	if (AACPlayer* Him = Accused(); Him && Him->GetMesh() && !(Beat >= EACBeat::CourtOpen && Beat <= EACBeat::CourtTurn) && Beat != EACBeat::Verdict && Beat != EACBeat::Charge4)
	{
		FVector Look = FVector::ZeroVector;
		const FVector Mine = Him->GetMesh()->GetBoneLocation(TEXT("head"));
		const AActor* Talker = UACSoundBank::IsSpeaking(this) ? SpeakerActor() : nullptr;
		const ACharacter* TalkerBody = Cast<ACharacter>(Talker);
		if (TalkerBody && Talker != Him && TalkerBody->GetMesh() && FVector::Dist(Talker->GetActorLocation(), Him->GetActorLocation()) < 700.0f)
		{
			Look = TalkerBody->GetMesh()->GetBoneLocation(TEXT("head"));
		}
		else if (Him->GetAgency() == EACAgency::Fight)
		{
			float Best = 900.0f;
			for (AACEnemy* Foe : { Wife.Get(), Brother.Get() })
			{
				if (Foe && !Foe->IsDormant() && !Foe->IsDown() && Foe->GetMesh())
				{
					const float D = FVector::Dist(Foe->GetActorLocation(), Him->GetActorLocation());
					if (D < Best)
					{
						Best = D;
						Look = Foe->GetMesh()->GetBoneLocation(TEXT("head"));
					}
				}
			}
		}
		// never over his own shoulder: only what is in front of him
		if (!Look.IsZero() && FVector::DotProduct((Look - Mine).GetSafeNormal2D(), Him->GetActorForwardVector().GetSafeNormal2D()) < 0.2f)
		{
			Look = FVector::ZeroVector;
		}
		Him->LookToward(!Look.IsZero(), Look);
	}
	if (!Hint.IsEmpty())
	{
		SceneKeys = Hint;   // idea 80: the pause screen shows this scene's keys
	}
	// Small things that go on whatever he does (his third play: "Need more small details like this!").
	// The kitchen's wall clock ticks and its second hand steps once a second; the bedroom's window lets the street in:
	// drips off the gutter, and now and then a car passing on the wet road below.
	{
		const double NowSmall = FPlatformTime::Seconds();
		if (Beat == EACBeat::Home)
		{
			static double NextTick = 0.0;
			const AActor* Clock = Find(TEXT("Kitchen_Clock"));
			if (Clock && (NowSmall >= NextTick || NextTick - NowSmall > 7.0))
			{
				NextTick = NowSmall + 6.0;
				UACSoundBank::Play(this, TEXT("clock_tick"), 0.2f, 1.0f, 0.0f, Clock->GetRootComponent());
			}
			if (AActor* Hand = Find(TEXT("Kitchen_ClockSecond")))
			{
				static TWeakObjectPtr<AActor> HandSeen;
				static FVector Pivot, Offset0;
				static FQuat Rot0;
				if (HandSeen.Get() != Hand && Clock)
				{
					HandSeen = Hand;
					Pivot = Clock->GetActorLocation();
					Offset0 = Hand->GetActorLocation() - Pivot;
					Rot0 = Hand->GetActorQuat();
					Hand->GetRootComponent()->SetMobility(EComponentMobility::Movable);
				}
				if (HandSeen.Get() == Hand)
				{
					// six degrees a second, clockwise as he sees the face
					const FVector Axis = FVector::XAxisVector;   // the clock hangs on the kitchen's east wall, its face to -X
					const FQuat Turn(Axis, FMath::DegreesToRadians(-6.0f * FMath::Fmod(FMath::FloorToDouble(NowSmall), 60.0)));
					Hand->SetActorLocationAndRotation(Pivot + Turn.RotateVector(Offset0), Turn * Rot0);
				}
			}
		}
		// Idea 76: "Go up and wash. I'll bring your plate." She did: from when she is in the room, a plate stands on the
		// landing by the door, still steaming. No word, no prompt.
		if (AActor* Plate = Find(TEXT("LandingPlate")))
		{
			const bool bThere = Beat >= EACBeat::DuelOne && Beat <= EACBeat::WifeFalls;
			Plate->SetActorHiddenInGame(!bThere);
			static double NextPlateSteam = 0.0;
			if (bThere && (NowSmall >= NextPlateSteam || NextPlateSteam - NowSmall > 3.0))
			{
				NextPlateSteam = NowSmall + 0.7;
				static UNiagaraSystem* PlateSteam = []() { UNiagaraSystem* Found = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Steam.NS_Steam"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (Found) { Found->AddToRoot(); } return Found; }();   // rooted once: a raw static dangled after a collection (claude-fg's crash report, Nov 15)
				if (PlateSteam)
				{
					UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), PlateSteam, Plate->GetActorLocation() + FVector(0, 0, 6.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.6f));
				}
			}
		}
		// the hall's longcase clock, heard by distance (idea 70): loud as he passes it, faint in the kitchen and upstairs;
		// after the shot in the bedroom the only thing left to hear. It stops with the fire.
		if (Beat >= EACBeat::Home && Beat <= EACBeat::WifeFalls)
		{
			static double NextHall = 0.0;
			if (const AActor* Longcase = Find(TEXT("House_LongcaseClock")))
			{
				if (NowSmall >= NextHall || NextHall - NowSmall > 8.0)
				{
					NextHall = NowSmall + 6.0 / 0.82;   // the loop, played slower, lasts longer
					UACSoundBank::Play(this, TEXT("clock_tick"), 0.55f, 0.82f, 0.0f, Longcase->GetRootComponent());   // lower: a bigger clock
				}
			}
		}
		if (Beat >= EACBeat::DuelOne && Beat <= EACBeat::WifeFalls)
		{
			static double NextDrip = 0.0, NextCar = 0.0;
			const AActor* Window = Find(TEXT("Mark_BedroomWindow"));
			if (Window && (NowSmall >= NextDrip || NextDrip - NowSmall > 9.0))
			{
				NextDrip = NowSmall + 6.0;
				UACSoundBank::Play(this, TEXT("gutter_drip"), 0.16f, 1.0f, 0.03f, Window->GetRootComponent());
			}
			if (NextCar < NowSmall - 120.0)
			{
				NextCar = NowSmall + FMath::FRandRange(8.0, 16.0);
			}
			if (Window && NowSmall >= NextCar && !UACSoundBank::IsSpeaking(this))
			{
				NextCar = NowSmall + FMath::FRandRange(28.0, 50.0);
				UACSoundBank::Play(this, TEXT("car_wet"), 0.3f, 1.0f, 0.06f, Window->GetRootComponent());
			}
		}
	}
	if (!bSlateClapped && FPlatformTime::Seconds() - SlateAt >= SlateClap)
	{
		bSlateClapped = true;
		UACSoundBank::Play(this, TEXT("slate"), 0.5f, 0.92f);   // the clapper meets the board, quietly
	}
	if (LineClearsAt > 0.0 && VoiceClock(this) > LineClearsAt)
	{
		LineClearsAt = 0.0;
		Speaker.Reset();
		Line.Reset();
	}

	// The film's clock runs at the base game speed, never at hitstop speed.
	// In a fixed-step recording (-benchmark -fps=30) the frames, not the wall clock, are the film's time: its frames took
	// a fifth of a second each to write, and the director ran five times ahead of the animation (Nov 15). Play: unchanged.
	const double Now = VoiceClock(this);
	const float Base = FMath::Clamp(CVarACTimeScale.GetValueOnGameThread(), 0.01f, 4.0f);
	const float Step = FMath::Clamp(static_cast<float>(Now - LastReal), 0.0f, 0.35f) * Base;
	LastReal = Now;

	const int32 Wish = CVarACBeat.GetValueOnGameThread();
	if (Wish != LastBeatWish)
	{
		LastBeatWish = Wish;
		if (Wish >= 0 && Wish < static_cast<int32>(EACBeat::Count))
		{
			GoTo(static_cast<EACBeat>(Wish));
		}
	}
	// A lethal blow can coincide with her guard breaking or her last hit. Keep the failed beat in place
	// until GameMode restarts it; otherwise the retake can jump into the following story scene.
	if (const AACPlayer* Player = Accused(); Player && Player->IsDead())
	{
		return;
	}

	if (PreviewCam && (PreviewKind == TEXT("orbit") || PreviewKind == TEXT("spin")))
	{
		if (const AActor* Middle = Find(TEXT("Mark_Show_Centre")))
		{
			PreviewTurn += (PreviewKind == TEXT("spin") ? 85.0f : 14.0f) * static_cast<float>(FApp::GetDeltaTime());
			const FVector Centre = Middle->GetActorLocation() + FVector(0.0f, 0.0f, 105.0f);
			const FVector From = Centre + FRotator(0.0f, PreviewTurn, 0.0f).Vector() * 430.0f + FVector(0.0f, 0.0f, 70.0f);
			// The sheet of settings covers the left of the picture: the two of them stand in what is left of it.
			const FVector Across = FVector::CrossProduct(FVector::UpVector, (Centre - From).GetSafeNormal());
			PreviewCam->SetActorLocationAndRotation(From, (Centre - Across * 125.0f - From).Rotation());
		}
	}
	if (!PreviewKind.IsEmpty())
	{
		// A scene that shows a setting has to move: shadows, sparks and blur are nothing on a still.
		PreviewClock += static_cast<float>(FApp::GetDeltaTime());
		UACCombatSubsystem* Fx = GetWorld()->GetSubsystem<UACCombatSubsystem>();
		AACFighter* A = Cast<AACFighter>(Find(TEXT("ShowA")));
		AACFighter* B = Cast<AACFighter>(Find(TEXT("ShowB")));
		if (A && B && PreviewClock > 1.7f)
		{
			PreviewClock = 0.0f;
			static const TCHAR* Cuts[] = { TEXT("Atk_Cut"), TEXT("Atk_Sweep"), TEXT("Atk_Heavy") };
			A->PlayClip(Cuts[PreviewBeat++ % 3], 0.12f, 0.3f);
			if (Fx)
			{
				const FVector Between = (A->GetActorLocation() + B->GetActorLocation()) * 0.5f + FVector(0, 0, 40);
				Fx->Sparks(Between, UACCombatSubsystem::ThrownOff(A->GetActorLocation(), B->GetActorLocation()), 14, 300.0f);
				if (PreviewKind == TEXT("roof") || PreviewKind == TEXT("fire"))
				{
					// across the water, or past the fire: a shot and what it strikes
					const AActor* Middle = Find(TEXT("Mark_Show_Centre"));
					const FVector Room = Middle ? Middle->GetActorLocation() : Between;
					const FVector To = Room + (PreviewKind == TEXT("roof") ? FVector(-455, 285, 60) : FVector(450, 320, 90));
					Fx->Tracer(Room + FVector(0, -120, 130), To);
					Fx->Sparks(To, (Room - To).GetSafeNormal(), 10, 240.0f);
				}
			}
		}
	}
	TickBench();
	StepTime += Step;
	BeatClock += Step;
	TickBeat(Step);
	if (bAutoPlay || CVarACAutoPlay.GetValueOnGameThread() != 0)
	{
		AutoPlayTick(Step);
	}
}

void AACDirector::TickBeat(float Step)
{
	{
		const double NowTick = FPlatformTime::Seconds();
		if (GLastBeatTick > 0.0 && NowTick - GLastBeatTick > 0.3)
		{
			GPressBlockedUntil = NowTick + 0.5;
			bPressed = false;
		}
		GLastBeatTick = NowTick;
	}
	TickArgument();
	TickStreetFades();
	AACPlayer* Player = Accused();
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	// A one-shot cue inside a held step: crossing the time plays it once, including on a slow frame.
	const auto Crossed = [this, Step](float Seconds) { return StepTime >= Seconds && StepTime - Step < Seconds; };
	bWaitingForButton = false;
	bMenu = false;
	if (Beat != EACBeat::Title)
	{
		bMenuScene = false;
	}
	Prompt.Reset();

	switch (Beat)
	{
	case EACBeat::Title:
		Black = 1.0f;
		Card(TEXT(""), TEXT("AS CHARGED"));
		if (bWarming)
		{
			WarmUpTick();   // the rule fills; no key is asked for
			break;
		}
		TitleRule01 = FMath::FInterpTo(TitleRule01, 0.0f, static_cast<float>(FApp::GetDeltaTime()), 5.0f);
		// The title is the game's menu (the human, Nov 12: "why am I thrown straight into the game... wheres my main
		// menu"). Three lines under the rule, by key or by pointer; nothing begins until he says so.
		if (StepIndex == 1)
		{
			// He chose to begin. The bench goes dark over a second and the music with it; the film starts out of
			// that dark. (The first version cut straight from the stamp to black: "exceedingly abrupt", the human.)
			bMenu = true;          // the papers keep their words while they go dark
			bMenuClosing = true;
			Black = 0.0f;
			bBars = false;
			MenuFade = FMath::Clamp((StepTime - 0.35f) / 1.1f, 0.0f, 1.0f);
			if (After(2.0f))
			{
				bMenuClosing = false;
				MenuFade = 0.0f;
				GoTo(ContinueTo);   // the court, or the night's furthest scene (idea 68)
			}
			break;
		}
		bMenu = After(0.6f) && TitleRule01 < 0.05f;
		if (bMenu && PreviewKind.IsEmpty() && Find(TEXT("Shot_Menu")))
		{
			// The menu is the judge's bench from above. The cut to it is made once; the black lifts.
			if (!bMenuScene)
			{
				bMenuScene = true;
				Cut(TEXT("Shot_Menu"), TEXT("Mark_Judge"));
				MenuAge = 0.0f;
				MenuHeard = -1;
				if (const AActor* Stand = Find(TEXT("Shot_Menu")))
				{
					MenuView = Stand->GetActorRotation();
					MenuStand = Stand->GetActorLocation();
				}
				static const TCHAR* Papers[] = { TEXT("Menu_Begin"), TEXT("Menu_Settings"), TEXT("Menu_Leave") };
				for (int32 Index = 0; Index < 3; ++Index)
				{
					const AActor* Paper = Find(Papers[Index]);
					MenuPaper[Index] = Paper ? Paper->GetActorLocation() : FVector::ZeroVector;
					MenuHome[Index] = MenuPaper[Index];
					MenuLift[Index] = 0.0f;
				}
			}
			Black = 0.0f;
			bBars = false;
			// The camera is somebody leaning over the bench: it breathes, it leans a little toward where the pointer
			// is, and when a stamp lands it takes the blow.
			const float Tick = static_cast<float>(FApp::GetDeltaTime());
			MenuAge += Tick;
			MenuKick = FMath::FInterpTo(MenuKick, 0.0f, Tick, 9.0f);
			if (AActor* Stand = Find(TEXT("Shot_Menu")))
			{
				FVector2D Point, Size(1280.0, 720.0);
				FVector2D Lean = FVector2D::ZeroVector;
				if (GEngine && GEngine->GameViewport)
				{
					GEngine->GameViewport->GetViewportSize(Size);
				}
				if (FACMenuInput::Get().Point(Point) && Size.X > 1.0 && Size.Y > 1.0)
				{
					Lean = FVector2D(FMath::Clamp(Point.X / Size.X * 2.0 - 1.0, -1.0, 1.0), FMath::Clamp(Point.Y / Size.Y * 2.0 - 1.0, -1.0, 1.0));
				}
				static FVector2D Leaned = FVector2D::ZeroVector;
				Leaned = FMath::Vector2DInterpTo(Leaned, Lean, Tick, 3.0f);
				const float Breath = FMath::Sin(MenuAge * 0.7f);
				Stand->SetActorRotation(MenuView + FRotator(-0.9f * Leaned.Y + 0.25f * Breath - 0.8f * MenuKick, 1.6f * Leaned.X + 0.2f * FMath::Sin(MenuAge * 0.43f), 0.0f));
				Stand->SetActorLocation(MenuStand + FVector(0.0f, 2.5f * Leaned.X, 1.2f * Breath - 1.5f * MenuKick));
			}
			// Paper and ink: the chosen sheet slides a hand's width toward the reader and lifts; the others settle back.
			static const TCHAR* Sheets[] = { TEXT("Menu_Begin"), TEXT("Menu_Settings"), TEXT("Menu_Leave") };
			if (MenuHeard != MenuChosen)
			{
				static double PaperHeardAt = 0.0;
				// Only a key turns a sheet with a sound; the pointer drifting over them is silent (his note 7, Nov 13 night).
				if (MenuHeard >= 0 && bMenuChoiceKeyed && FPlatformTime::Seconds() - PaperHeardAt > 0.3)
				{
					PaperHeardAt = FPlatformTime::Seconds();
					UACSoundBank::Play(this, TEXT("ui_paper"), 0.45f, 1.0f, 0.08f);
				}
				MenuHeard = MenuChosen;
				bMenuChoiceKeyed = false;
			}
			for (int32 Index = 0; Index < 3; ++Index)
			{
				MenuLift[Index] = FMath::FInterpTo(MenuLift[Index], Index == MenuChosen ? 1.0f : 0.0f, static_cast<float>(FApp::GetDeltaTime()), 11.0f);
				if (AActor* Sheet = Find(Sheets[Index]))
				{
					const float Ease = MenuLift[Index] * MenuLift[Index] * (3.0f - 2.0f * MenuLift[Index]);
					MenuPaper[Index] = MenuHome[Index] + FVector(-7.0f, 0.0f, 3.0f) * Ease;
					Sheet->SetActorLocation(MenuPaper[Index]);
				}
			}
		}
		if (bMenu && Pressed(TEXT("")))
		{
			UACSoundBank::Music(this, NAME_None, 0.0f, 1.4f);   // the music leaves with the light
			NextStep();
		}
		break;

	case EACBeat::CourtOpen:
		// The film's first seconds, as the human gave them (Nov 12): "darkness followed by a sound of hammer, we see
		// the gravel pressing against the the sound block ... an ongoing court session, we drop in mid dialogue".
		if (StepIndex == 0)
		{
			Black = 1.0f;
			Place(Player, TEXT("Mark_Dock"));
			if (Player)
			{
				Player->Hold(EACHeld::None, EACHeld::None);
			}
			Pose(Player, EACPose::Idle);
			if (Player) { Player->LoopClip(TEXT("Vid_ClydeDock"), 0.5f); }   // breath, a weight shift, eyes down and up (his note: "a little movement won't hurt"; generated video)
			UACSoundBank::Ambience(this, TEXT("gallery"), 0.55f, 0.0f);   // a bed, so it can drop away under the judge
			GavelLands = SwingGavel(Judge);   // in the dark: only its landing is heard
			NextStep();
		}
		else if (StepIndex == 1)
		{
			Black = 1.0f;
			if (After(GavelLands))
			{
				UACSoundBank::Play(this, TEXT("gavel"), 1.0f);   // no white frame here: the picture rises out of the dark
				UACSoundBank::Music(this, TEXT("music_court"), 0.45f, 2.5f);
				// The picture opens on the gavel where it has just landed. It stays there: the arm rests it on the block.
				APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
				if (PC && Judge)
				{
					if (!PreviewCam)
					{
						FActorSpawnParameters Params;
						Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
						PreviewCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Params);
					}
					if (PreviewCam)
					{
						const FVector Ahead = Judge->GetActorForwardVector().GetSafeNormal2D();
						const FVector Right = FVector::CrossProduct(FVector::UpVector, Ahead);
						PreviewCam->GetCameraComponent()->SetFieldOfView(32.0f);
						PreviewCam->GetCameraComponent()->SetConstraintAspectRatio(false);
						// from the public's side of the bench, low, a little to his left: the block, the head on it, his hand behind
						const FVector From = BenchBlockTop + Ahead * 92.0f - Right * 46.0f + FVector(0, 0, 17.0f);
						PreviewCam->SetActorLocationAndRotation(From, (BenchBlockTop + FVector(0, 0, 4.0f) - Ahead * 8.0f - From).Rotation());
						bOwnsCamera = true;
						bBars = true;
						if (UACCombatSubsystem* Walls = GetWorld()->GetSubsystem<UACCombatSubsystem>())
						{
							Walls->SetFilmHoldsCamera(true);
						}
						PC->SetViewTarget(PreviewCam);
						if (PC->PlayerCameraManager)
						{
							PC->PlayerCameraManager->SetGameCameraCutThisFrame();
						}
					}
				}
				NextStep();
			}
		}
		else if (StepIndex == 2)
		{
			Black = FMath::Clamp(1.0f - StepTime / 0.5f, 0.0f, 1.0f);   // the dark lifts after the blow, over half a second
			// Three strikes to silence the gallery (his note 1, Nov 13 night): the one in the dark, then two more on the
			// block in the picture, the murmur thinning after each; then his words into the hush.
			if (Crossed(0.15f))
			{
				SwingGavel(Judge);   // lands about 0.65 s in (TickBench plays it as the head meets the block)
			}
			if (Crossed(0.7f))
			{
				UACSoundBank::Ambience(this, TEXT("gallery"), 0.32f, 0.4f);
			}
			if (Crossed(0.8f))
			{
				SwingGavel(Judge);   // the third lands about 1.3 s in
			}
			if (Crossed(1.35f))
			{
				// The murmur drops away (the human, Nov 13: it "doesn't quite down naturally when the judge asks"):
				// a stir, then the room's own hush.
				UACSoundBank::Play(this, TEXT("gallery_stir"), 0.35f);
				UACSoundBank::Ambience(this, TEXT("amb_court"), 0.5f, 2.0f);
			}
			if (StepTime >= 1.7f)
			{
				Say(TEXT("THE COURT"), TEXT("...and if the gallery cannot be quiet, the gallery will be cleared."));
			}
			if (After(2.0f))
			{
				NextStep();
			}
		}
		else if (StepIndex == 3 && After(0.5f))
		{
			ClearText();
			Cut(TEXT("Shot_CourtBench"), TEXT("Mark_Judge"));   // off the gavel: with the longer opening it held too long (the human, Nov 13)
			Say(TEXT("THE COURT"), TEXT("Mr. Clerk. Where were we."));
			NextStep();
		}
		else if (StepIndex == 4 && After(0.4f))
		{
			Say(TEXT("THE CLERK"), TEXT("The indictment, my lord. The defendant has not yet heard it read."));
			NextStep();
		}
		else if (StepIndex == 5 && After(0.4f))
		{
			Say(TEXT("THE COURT"), TEXT("Then he will hear it now. The defendant will stand."));
			NextStep();
		}
		else if (StepIndex == 6 && After(0.3f))
		{
			ClearText();
			Cut(TEXT("Shot_CourtWide"), TEXT("Mark_Dock"));   // wide: the dock, the accused rising
			NextStep();
		}
		else if (StepIndex == 7 && After(1.0f))
		{
			NextStep();
		}
		else if (StepIndex == 8 && After(0.6f))
		{
			GoTo(EACBeat::Charge1);
		}
		break;

	case EACBeat::Charge1:
	case EACBeat::Charge2:
	case EACBeat::Charge3:
	case EACBeat::Charge4:
		if (StepIndex == 0)
		{
			Place(Player, TEXT("Mark_Dock"));
			if (Player)
			{
				Player->Hold(EACHeld::None, EACHeld::None);
			}
			Pose(Player, EACPose::Idle);
			if (Player) { Player->LoopClip(TEXT("Vid_ClydeDock"), 0.5f); }   // breath, a weight shift, eyes down and up (his note: "a little movement won't hurt"; generated video)
			Cut(TEXT("Shot_CourtBench"), TEXT("Mark_Judge"));
			NextStep();
		}
		else if (StepIndex == 1 && StepTime >= (Beat == EACBeat::Charge1 ? 0.0f : 0.9f))
		{
			// After an exhibit's shot the court is silent a moment before the next count (his note 13, Nov 14: the
			// count is read whole, then the gavel, then the scene; nothing said over anything else).
			if (Beat == EACBeat::Charge1)
			{
				Say(TEXT("COUNT ONE  /  MURDER"), TEXT("Count one. That on the night in question you murdered your wife, Venetia Halloran."));
			}
			if (Beat == EACBeat::Charge2)
			{
				Say(TEXT("COUNT TWO  /  MURDER"), TEXT("Count two. That on the same night you murdered Axon Wray, nineteen years of age."));
			}
			if (Beat == EACBeat::Charge3)
			{
				Say(TEXT("COUNT THREE  /  ARSON"), TEXT("Count three. That you set fire to the house you shared with them, the said Venetia and Axon lying within."));
			}
			if (Beat == EACBeat::Charge4)
			{
				Say(TEXT("COUNT FOUR  /  MURDER"), TEXT("Count four. That on the same night you took the lives of one hundred and forty-one innocent men and women of the Metanoia Institute, an establishment of the highest repute."));   // his line, Nov 14 evening
			}
			NextStep();
		}
		// (his note: the pause before the gavel was awkwardly long; and again, his play of Nov 15 evening: "still too long").
		// After() waited for the voice file's end plus 0.35 s, and the counts' files end in 0.6 s of silence: the blow came
		// about 1.5 s after the last word. Now the swing starts under the last word and lands about 0.2 s after it.
		// (and then, the same evening, "the cut to fire with the judge speaking is too soon": the blow now lands as the file
		// ends, about 0.55 s after the last word)
		else if (StepIndex == 2 && StepTime >= 0.1f && VoiceClock(this) >= VoiceEndsAt - (Beat == EACBeat::Charge4 ? 0.35f : 0.9f))
		{
			if (Beat == EACBeat::Charge4)
			{
				UACSoundBank::Play(this, TEXT("gallery_react"), 0.25f);
			}
			GavelLands = SwingGavel(Judge);   // he raises it: the cut is coming
			NextStep();
		}
		else if (StepIndex == 3 && (After(GavelLands)
			|| (Judge && Judge->GetHeldRight() == EACHeld::Gavel && FPlatformTime::Seconds() - StrikeBegan >= StrikeLands)))
		{
			Gavel();
			NextStep();
		}
		else if (StepIndex == 4 && StepTime >= 0.06f && (!UACSoundBank::IsSpeaking(this) || StepTime >= 4.0f))
		{
			// (and never over the judge's own words: a line that began late, its file still loading on a first run, is
			// heard to its end before the cut stops the voices)
			// The cut lands on the blow, two frames after it (Nov 13, the human: the cut came "half a second too soon or too
			// late" against the sound: it waited 0.38 s, timed by the game's clock while the sound kept real time).
			switch (Beat)
			{
			case EACBeat::Charge1: GoTo(EACBeat::Fragment1); break;
			case EACBeat::Charge2: GoTo(EACBeat::Fragment2); break;
			case EACBeat::Charge3: GoTo(EACBeat::Fragment3); break;
			default: GoTo(EACBeat::Rampage); break;
			}
		}
		break;

	case EACBeat::Fragment1:
		// She is on her knees, one hand up. He stands over her with the pistol on her. That is all the court sees.
		if (StepIndex == 0)
		{
			if (Wife)
			{
				Wife->SetDormant(false);
				Place(Wife, TEXT("Mark_Frag1_Wife"));
				Wife->Hold(EACHeld::None, EACHeld::None);
				Pose(Wife, EACPose::Plead);
			}
			if (Player)
			{
				Place(Player, TEXT("Mark_Frag1_Accused"));
				Player->Hold(EACHeld::Pistol, EACHeld::None);
				Pose(Player, EACPose::Aim);
			}
			// the night's frame is this frame (WifeFalls): with the performed raise he stands where the performer aims there,
			// a metre and a half from her, so the court's two-shot and the night's stay one picture (ac.ClydeRaise 0: 95 cm)
			AimExhibit(Wife, CVarACClydeRaise.GetValueOnGameThread() != 0 ? 140.0f : 0.0f);
			if (Wife && Player)
			{
				// His note 9 (Nov 14): she is down on her knees, facing him, looking up at him; and the picture shows
				// him: a film camera from the side, low, the two of them in one frame, not his shoulder.
				const FVector ToHim = (Player->GetActorLocation() - Wife->GetActorLocation()).GetSafeNormal2D();
				Wife->SetActorRotation(FRotator(0.0f, ToHim.Rotation().Yaw + CVarACVeeKneelTurn.GetValueOnGameThread(), 0.0f));
				Wife->LockPose(EACPose::Plead, false);
				GExhibitAskedAt = -1.0f;   // his shot's window starts when the prompt shows
				// (his play, Nov 15 evening, three times: "Vee is still looking at the camera instead of looking at Clyde": the
				// kneeling clip's last frame turned her a quarter turn in the package and not in the editor; the keyed Plead
				// pose is the same everywhere. ac.VeeKneelClip 1: the clip again)
				if (CVarACVeeKneelClip.GetValueOnGameThread() != 0)
				{
					Wife->PlayClip(TEXT("Fall_Knees"), 0.0f, 0.3f, true, false, 30.0f);   // already down: the clip's last frame, held
				}
				// A7 (his second play: "Vee seen standing then snapping to her knees"): the cut's first frame drew her last pose
				// before the clip took hold; she is shown once it has
				Wife->SetActorHiddenInGame(true);
				Black = 1.0f;   // from the cut's own first frame
				// (the video clip of him over her held the gun at his side, "not the posture of someone about to shoot":
				// his aim, the one he praised in her fall, held on her instead)
				FrameTwoShot(Player, Wife);
			}
			UACSoundBank::Play(this, TEXT("cock"), 0.8f, 1.0f, 0.03f);   // the hammer is already back
			Say(TEXT("VEE"), TEXT("I meant everything I said. Everything."));   // the press waits for her words
			NextStep();
		}
		else if (StepIndex == 1 && !bPressed)
		{
			// A7: the cut opens on a splice's black, and lifts with her already down (the held clip takes a tenth of a second to
			// hold: shown at 0.08 she was still standing). The step's own clock: After() waits out her line.
			Black = StepTime < 0.22f ? 1.0f : FMath::Clamp(1.0f - (StepTime - 0.22f) / 0.12f, 0.0f, 1.0f);
			if (Wife && Wife->IsHidden() && StepTime >= 0.22f)
			{
				Wife->SetActorHiddenInGame(false);
			}
			AimAtExhibit();   // held on her every frame: the mouse no longer turns him (his second play)
			if (Wife && Player && Wife->GetMesh())
			{
				// she faces him, every frame (his play, Nov 15 evening, twice: "Vee is still looking away"). Her body is
				// turned by what her shoulders show, not by her actor's facing: in the package the kneeling clip carried her
				// a quarter turn off the actor (in the editor it did not), so the line of her shoulders is what is squared.
				const FVector ToHimNow = (Player->GetActorLocation() - Wife->GetActorLocation()).GetSafeNormal2D();
				const bool bKneelClip = CVarACVeeKneelClip.GetValueOnGameThread() != 0;
				const float Packaged = bKneelClip && FPlatformProperties::RequiresCookedData() ? CVarACVeeKneelPkgTurn.GetValueOnGameThread() : 0.0f;
				Wife->SetActorRotation(FRotator(0.0f, ToHimNow.Rotation().Yaw + CVarACVeeKneelTurn.GetValueOnGameThread() + Packaged, 0.0f));
			}
			if (After(0.6f))
			{
				Prompt = TEXT("LMB  fire");
				bWaitingForButton = true;
				if (ExhibitFiresItself(StepTime))
				{
					// idea 78: a recording does not wait for ever; the shot comes at the exhibit's own time, the prompt struck
					StruckPrompt = Prompt;
					StruckAt = FPlatformTime::Seconds();
					bPressed = true;
				}
			}   // held on her while the shot settles (the camera's own reset came after the first aim)
		}
		else if (StepIndex == 1 && After(0.6f) && Pressed(TEXT("LMB  fire")))
		{
			// The shot on the press itself, and the cut on the shot: a white frame, no gavel (his note 12, Nov 14:
			// the gavel 60 ms after the shot made the shot sound late).
			UACSoundBank::StopVoice(this);   // her words end with the shot
			UACSoundBank::Play(this, TEXT("exhibit_shot"), 1.0f);
			FlashStamp = FPlatformTime::Seconds();
			Player->bForceAim = false;
			if (Wife)
			{
				Wife->StopClip(0.0f);
				Wife->UnlockPose();
			}
			GoTo(EACBeat::Charge2);
		}
		break;

	case EACBeat::Fragment2:
		// His brother, backed to the roof's edge. He has the pistol up.
		if (StepIndex == 0)
		{
			if (Brother)
			{
				Brother->SetDormant(false);
				Place(Brother, TEXT("Mark_Frag2_Brother"));
				Brother->Hold(EACHeld::None, EACHeld::None);
				Pose(Brother, EACPose::Edge);
				// P6: open hands pleading, a glance back at the drop (from video; his empty fists up read as a boxer). Once, slowed
				// to the length of his line, and held (his play, Nov 15 evening: looped, "Axon's animations loop twice mid
				// dialogue"; the 3.5 s clip restarted at 2.9 s and 5.8 s under a 5 s line)
				// (played once at 0.72 for an hour: in the package "his animations feel sped up ... and then he just zoomed back
				// into his original pose and location". Looped as before, its clock slowed so one pass spans his line.)
				Brother->LoopClip(TEXT("Vid_AxonPlead"), 0.3f);
				if (UACAnimInstance* Slow = Brother->GetMesh() ? Cast<UACAnimInstance>(Brother->GetMesh()->GetAnimInstance()) : nullptr)
				{
					Slow->SetIdleClock(0.0f, 0.6f);
				}
			}
			if (Player)
			{
				Place(Player, TEXT("Mark_Frag2_Accused"));
				Player->Hold(EACHeld::Pistol, EACHeld::None);
				Pose(Player, EACPose::Aim);
			}
			AimExhibit(Brother);
			GExhibitAskedAt = -1.0f;   // his shot's window starts when the prompt shows
			if (Brother)
			{
				Brother->LockPose(EACPose::Edge, false);
				if (Player)
				{
					FrameTwoShot(Player, Brother);   // his second play: Clyde was out of his own exhibit
				}
			}
			ClearText();   // the count's words go with the court
			UACSoundBank::StopVoice(this);   // and so does the court's voice, if anything of it is left
			NextStep();
		}
		else if (StepIndex == 1 && !bPressed)
		{
			// his play, Nov 15 evening: "the judge and Axon's dialogue are overlapping, we cut to him a bit too soon": the
			// picture first, then he speaks
			if (StepTime >= 0.55f)
			{
				Say(TEXT("AXON"), TEXT("Clyde. Clyde, wait. I'll tell them you ran. I'll tell them anything you want."));
			}
			AimAtExhibit();   // held on her every frame: the mouse no longer turns him (his second play)
			if (After(0.6f))
			{
				Prompt = TEXT("LMB  fire");
				bWaitingForButton = true;
				if (ExhibitFiresItself(StepTime))
				{
					StruckPrompt = Prompt;   // idea 78: the exhibit fires at its own time (ac.ExhibitWait after the prompt)
					StruckAt = FPlatformTime::Seconds();
					bPressed = true;
				}
			}
		}
		else if (StepIndex == 1 && After(0.6f) && Pressed(TEXT("LMB  fire")))
		{
			Player->bForceAim = false;
			UACSoundBank::Play(this, TEXT("exhibit_shot"), 1.0f);   // the court's shot, heavier than the fight's (his note 11)
			if (Brother)
			{
				Brother->UnlockPose();
				if (UACAnimInstance* Rate = Brother->GetMesh() ? Cast<UACAnimInstance>(Brother->GetMesh()->GetAnimInstance()) : nullptr)
				{
					Rate->IdleRate = 1.0f;   // his own clock again for the night's fights
				}
			}
			UACSoundBank::StopVoice(this);   // his plea does not run on under the next count
			{
			}
			FlashStamp = FPlatformTime::Seconds();   // the shot is the cut; the gavel belongs to the counts (his note 12)
			GoTo(EACBeat::Charge3);
		}
		break;

	case EACBeat::Fragment3:
		// The house behind him. One step, and it burns.
		// His play, Nov 15 evening: "he looks a little floaty, as if he's not quite on the ground ... maybe he's walking
		// away": his feet are set on the path each frame (the settle Vee has), and on F he walks out of the picture.
		if (Player)
		{
			Player->PlantFeet(Step);
		}
		if (StepIndex == 0)
		{
			if (Player)
			{
				Place(Player, TEXT("Mark_Frag3_Accused"));
				Player->Hold(EACHeld::None, EACHeld::None);
				Pose(Player, EACPose::Idle);
				// (P6 gave him the dock's clip here; his play, Nov 15 evening: "Clyde standing in front of the house animation
				// is godawful": its hands hold the dock's rail, which is not there. His own standing breath instead.)
			}
			Cut(TEXT("Shot_Frag3"), TEXT("Mark_Frag3_Accused"));
			NextStep();
		}
		else if (StepIndex == 1 && After(0.9f) && (Pressed(TEXT("F  walk away")) || After(4.6f)))
		{
			// A13: the prompt had no verb ("F —" on the picture) and the exhibit waited for ever; as the other exhibits
			// (idea 78) it goes on by itself. The court's cut makes him walk away; the night's will say he did not run.
			Prompt.Reset();
			bWaitingForButton = false;
			if (Player && CVarACFrag3Walk.GetValueOnGameThread() != 0)
			{
				Player->StopClip(0.3f);
				Pose(Player, EACPose::Idle);
				Frag3Away = Player->GetActorForwardVector().RotateAngleAxis(28.0f, FVector::UpVector).GetSafeNormal2D();
			}
			else
			{
				Frag3Away = FVector::ZeroVector;
				Pose(Player, EACPose::Walk0);
			}
			NextStep();
		}
		else if (StepIndex == 2 && !Frag3Away.IsZero() && StepTime < 1.9f)
		{
			if (Player)
			{
				// he turns from it and walks, unhurried, out past the lens's edge
				Player->SetActorRotation(FMath::RInterpTo(Player->GetActorRotation(), Frag3Away.Rotation(), Step, 6.0f));
				Player->AddMovementInput(Frag3Away, 0.42f);
			}
		}
		else if (StepIndex == 2 && After(Frag3Away.IsZero() ? 0.3f : 1.9f))
		{
			Gavel();
			GoTo(EACBeat::CourtTurn);
		}
		break;

	case EACBeat::CourtTurn:
		if (StepIndex == 0)
		{
			Place(Player, TEXT("Mark_Dock"));
			if (Player)
			{
				Player->Hold(EACHeld::None, EACHeld::None);
			}
			Pose(Player, EACPose::Idle);
			if (Player) { Player->LoopClip(TEXT("Vid_ClydeDock"), 0.5f); }   // breath, a weight shift, eyes down and up (his note: "a little movement won't hurt"; generated video)
			Cut(TEXT("Shot_CourtDock"), TEXT("Mark_Dock"));
			Say(TEXT("THE COURT"), TEXT("You have heard the indictment and seen the exhibits. How do you plead?"));
			NextStep();
		}
		else if (StepIndex == 1 && After(0.4f))
		{
			ClearText();   // he does not answer (the court has played its cut; he has nothing it would hear)
			NextStep();
		}
		else if (StepIndex == 2)
		{
			// Idea 78: the answer's prompt comes up as it will at the end; if he presses he draws breath to answer and
			// the reel cuts him off; if not, it ends after four seconds anyway. The court's cut never waits for him.
			if (Pressed(TEXT("F  answer")))
			{
				// (the breath here was Axon's recorded line "You taught me this. Breathe out": his voice at Clyde's plea, gone
				// Nov 15; the reel cuts Clyde off before he speaks)
				NextStep();
			}
			else if (StepTime > 4.0f)
			{
				Prompt.Reset();
				bWaitingForButton = false;
				NextStep();
			}
		}
		else if (StepIndex == 3)
		{
			// His note 14 (Nov 14): the court's version ends as a reel ends, and the night begins as a take begins.
			Gavel();
			ClearText();
			Hush();
			if (IConsoleManager::Get().FindConsoleVariable(TEXT("ac.Workprint")) && IConsoleManager::Get().FindConsoleVariable(TEXT("ac.Workprint"))->GetInt() != 0)
			{
				// The Workprint's handover: on the court's own last picture the court stamps AS CHARGED; the director's pencil
				// crosses it out and writes "the night, uncut" (the HUD draws it from HandoverAt).
				HandoverAt = FPlatformTime::Seconds();
				UACSoundBank::Play(this, TEXT("stamp_thud"), 0.8f);
			}
			else
			{
				Black = 1.0f;
				Card(TEXT("end of reel"), TEXT("THE COURT'S CUT"));
			}
			NextStep();
		}
		else if (StepIndex == 4)
		{
			const bool bHanding = FPlatformTime::Seconds() - HandoverAt < 10.0;
			if (bHanding)
			{
				// (the night's line comes up in silence: his play, Nov 15 evening, the typing's keys "suck")
				if (After(3.4f))
				{
					Black = 1.0f;
					NextStep();
				}
			}
			else
			{
				Black = 1.0f;
				if (After(2.8f))
				{
					Card(TEXT(""), TEXT(""));
					NextStep();
				}
			}
		}
		else if (StepIndex == 5)
		{
			// The slate comes up on the dark; on its clap the night cuts in.
			Black = 1.0f;
			if (Crossed(0.3f))
			{
				const EACBeat Was = Beat;
				Beat = EACBeat::Home;   // the slate reads the scene it opens
				ShowSlate(false);
				Beat = Was;
			}
			if (StepTime > 0.3f && bSlateClapped)
			{
				GoTo(EACBeat::Home);
			}
		}
		break;

	case EACBeat::DuelOne:
		if (bAmbush)
		{
			TickAmbush(Step);
			break;
		}
		// The whole lesson, in one line, until the first blow is met.
		if (Wife && Wife->GetParriedCount() > 0)
		{
			bTaughtParry = true;
		}
		Hint = bTaughtParry && After(12.0f) ? TEXT("") : TEXT("SPACE parry   SHIFT step   RMB aim   LMB fire");
		static float DuelClockWas;   // (no initializer: the switch's later labels may jump past it)
		static bool bDuelClockSet;
		if (!bDuelClockSet || BeatClock < DuelClockWas)   // the first tick of this fight (after the ambush), or a retake
		{
			DuelClockWas = BeatClock;
			ShowControls({ TEXT("SPACE|parry: as her blow lands, his knife turns it aside"), TEXT("SHIFT|a quick step out of the way"),
				TEXT("RIGHT MOUSE|aim the pistol"), TEXT("LEFT MOUSE|fire"), TEXT("W A S D|move") }, 14.0f);
		}
		DuelClockWas = BeatClock;
		bDuelClockSet = true;
		Tip = bTaughtParry || After(40.0f) ? TEXT("") : TEXT("Her eyes flare before she strikes. Press SPACE as the blow lands: his knife turns it aside.");
		if (StepIndex == 0 && Wife && Wife->IsBroken())
		{
			NextStep();
		}
		else if (StepIndex == 1 && After(1.6f))
		{
			GoTo(EACBeat::BrotherEnters);
		}
		break;

	case EACBeat::BrotherEnters:
		if (StepIndex == 0)
		{
			if (Brother)
			{
				Brother->SetDormant(false);
				Place(Brother, TEXT("Mark_BedroomDoor"));
				Brother->Hold(EACHeld::Pistol, EACHeld::None);
				Pose(Brother, EACPose::Aim);
			}
			// The door first, heard; the camera turns to it (a glide, not a cut: the human, Nov 13, "not very creative or
			// smooth"), then her answer, then the camera comes back to him and the fight is his again.
			UACSoundBank::Play(this, TEXT("door"), 0.9f);
			Cut(TEXT("Shot_BedroomDoor"), TEXT("Mark_BedroomDoor"), 0.55f);
			NextStep();
		}
		else if (StepIndex == 1 && After(0.45f))
		{
			UACSoundBank::Play(this, TEXT("tell"), 0.5f, 0.7f);
			Say(TEXT("AXON"), TEXT("Vee, get clear of him!"));
			NextStep();
		}
		else if (StepIndex == 2 && After(0.2f))
		{
			// His note 30 (Nov 14): the camera does not wait on Axon through Clyde's answer; the fight is his again at
			// once and the answer is said in it.
			ClearText();
			BlendBackSeconds = 0.8f;   // DuelTwo's CutToPlayer glides back
			GoTo(EACBeat::DuelTwo);
			Argue(TEXT("No. No, no, no. Not you too."));   // his note 24: Axon's entrance breaks him
		}
		break;

	case EACBeat::DuelTwo:
		Hint = After(10.0f) ? TEXT("") : TEXT("LMB fire   RMB aim   SPACE parry   SHIFT step   R reload");
		// A13: "Axon is gone" waited for him to be gone (it showed while he still limped in the doorway)
		// His play, Nov 15 evening: "add it as part of the tip to aim for Axon's feet, because Clyde doesn't have it in him to
		// kill him". The tip stays up for the fight's first half minute while Axon stands (it went at 14 s, before most players
		// had found his legs), and comes back for five seconds after each shot he turns away.
		{
			const bool bAxonUp = Brother && Brother->bLegsOnly && !Brother->IsCrawling() && !Brother->HasFled() && !Brother->IsDormant();
			const bool bTurnedAway = Brother && FPlatformTime::Seconds() - Brother->TurnedAwayReal < 5.0;
			Tip = Brother && Brother->HasFled() && FPlatformTime::Seconds() < FledShownUntil ? TEXT("Axon is gone. Up, to the roof.")
				: (bAxonUp && (!After(30.0f) || bTurnedAway) ? TEXT("Clyde doesn't have it in him to kill Axon. Aim for his feet.") : TEXT(""));
		}
		if (Brother && !bVeePleaded && Brother->GetHealth01() < 0.999f && !Brother->HasFled())
		{
			// When his first bullet finds her brother, not before (the human, Nov 13).
			bVeePleaded = true;
			Say(TEXT("VEE"), TEXT("Clyde, no. He's my brother. He's only a boy."));
		}
		// (the shut door is opened by Axon himself as he reaches it, in whichever phase that is: ACEnemy's crawl)
		if (Brother && (Brother->IsCrawling() || Brother->HasFled()) && !bSorrySaid)
		{
			// Said as he goes, while he can still be seen (his note 33, Nov 14: he was long gone when he said it).
			bSorrySaid = true;
			bBrotherGone = Brother->HasFled();
			UACSoundBank::Play(this, TEXT("flee"), 0.6f);
			Say(TEXT("AXON"), TEXT("I'm sorry, Clyde. I'm sorry!"));   // sorry to the man he came to kill; he leaves his sister to it (Nov 13: "I had no idea Axon ran upstairs")
			FledShownUntil = FPlatformTime::Seconds() + 12.0;   // from his first step out: his limp takes some of it
		}
		if (Player && Player->GetMeter() >= 0.999f && !Player->IsDead() && !(Combat && Combat->IsInCut()))
		{
			GoTo(EACBeat::Draws, true);
		}
		break;

	case EACBeat::Draws:
		if (StepIndex == 0)
		{
			if (Player)
			{
				Player->SetAgency(EACAgency::None);
				Player->UseTool(EACTool::Knife);
				Pose(Player, EACPose::Aim);   // until now he would not point it at her
				if (Combat && Wife)
				{
					Combat->CutToPair(Player, Wife, 0.0f, 1.0f);   // a story beat: the duel frame, held on the draw
					Combat->Hitstop(0.5f);
				}
			}
			UACSoundBank::Play(this, TEXT("holster"), 0.75f);
			Card(TEXT(""), TEXT("He raises it."));
			Argue(TEXT("Forgive me."));   // his note 24
			NextStep();
		}
		else if (StepIndex == 1 && After(1.5f))
		{
			if (Combat)
			{
				Combat->CancelExchange();
			}
			GoTo(EACBeat::DuelThree, true);
		}
		break;

	case EACBeat::DuelThree:
		Hint = After(10.0f) ? TEXT("") : TEXT("LMB fire   RMB aim   SPACE parry   SHIFT step   R reload");
		// (claude-fight, Nov 15 night, his word: "the tools and the fight don't complement each other": one thing to work on,
		// her guard, and three ways to work on it; when it breaks the knife has its job)
		Tip = After(16.0f) ? TEXT("") : TEXT("Shots and parries wear her guard down. When it breaks, close in: LEFT MOUSE is the knife.");
		if (Brother && Brother->bLegsOnly && !Brother->IsCrawling() && !Brother->HasFled() && !Brother->IsDormant()
			&& FPlatformTime::Seconds() - Brother->TurnedAwayReal < 5.0)
		{
			Tip = TEXT("Clyde doesn't have it in him to kill Axon. Aim for his feet.");   // (his note, Nov 15 evening)
		}
		if (Brother && Brother->HasFled() && !bBrotherGone)
		{
			bBrotherGone = true;
		}
		if (Brother && (Brother->IsCrawling() || Brother->HasFled()) && !bSorrySaid)
		{
			bSorrySaid = true;
			UACSoundBank::Play(this, TEXT("flee"), 0.35f);
			Say(TEXT("AXON"), TEXT("I'm sorry, Clyde. I'm sorry!"));
			FledShownUntil = FPlatformTime::Seconds() + 12.0;   // from his first step out: his limp takes some of it
		}
		if (StepIndex == 0 && Wife && Wife->IsSpent())
		{
			NextStep();
		}
		else if (StepIndex == 1 && After(1.4f))
		{
			GoTo(EACBeat::WifeFalls);
		}
		break;

	case EACBeat::WifeFalls:
		// The same frame the court was shown. This time nothing cuts away until it is done.
		// His blind-play night (Nov 14), and before: "you shoot her down and she gets right back up for the cutscene ...
		// three inputs to proceed and the last one shifts the camera". So: she stays down where she fell, on her knees;
		// the court's two-shot is set once; her lines run on by themselves; he raises the pistol on her last line;
		// one press of the left mouse button fires.
		if (StepIndex == 0)
		{
			if (Wife)
			{
				Wife->SetDormant(false);
				// where she fell; on a retake or a jump that left her elsewhere, on the court's mark
				const AActor* Her = Find(TEXT("Mark_Frag1_Wife"));
				if (Her && FVector::Dist(Wife->GetActorLocation(), Her->GetActorLocation()) > 700.0f)
				{
					Place(Wife, TEXT("Mark_Frag1_Wife"));
				}
				Wife->Hold(EACHeld::None, EACHeld::None);
				Wife->LockPose(EACPose::Plead, false);
				Wife->PlayClip(TEXT("Fall_Knees"), 0.2f, 0.3f, true, false, 30.0f);   // already down: the clip's last frame, held
			}
			if (Player && Wife)
			{
				if (FVector::Dist(Player->GetActorLocation(), Wife->GetActorLocation()) > 700.0f)
				{
					Place(Player, TEXT("Mark_Frag1_Accused"));   // a retake or a jump: on the floor of this room first
				}
				Player->UseTool(EACTool::Knife);
				// P8: the performed raise (ac.ClydeRaise), and with it his place: a metre and a half from her, where the
				// performer aims (at 95 cm a straight arm puts the muzzle at her face); placement, not anatomy, is fixed
				bRaisePerformed = CVarACClydeRaise.GetValueOnGameThread() != 0 && Player->EnsureClip(TEXT("Vid_ClydeRaise"));
				bShotOnPress = false;
				AimExhibit(Wife, bRaisePerformed ? 140.0f : 0.0f);   // he stands over her, as in the court's exhibit
				Player->bForceAim = false;        // the pistol down at his side until her last line
				Pose(Player, EACPose::Idle);
				const FVector ToHim = (Player->GetActorLocation() - Wife->GetActorLocation()).GetSafeNormal2D();
				Wife->SetActorRotation(FRotator(0.0f, ToHim.Rotation().Yaw, 0.0f));
				bBars = false;                    // the night's picture, not the court's
				FrameTwoShot(Player, Wife);       // once: the camera does not move again
			}
			Say(TEXT("VEE"), TEXT("They'll send others. Don't be here when they come."));
			NextStep();
		}
		else if (StepIndex == 1 && After(0.5f))
		{
			Say(TEXT("VEE"), TEXT("It wasn't all the posting. Some of it was only me."));
			NextStep();
		}
		else if (StepIndex == 2 && After(0.5f))
		{
			// The court's words, in their place (his decision, Nov 14): the exhibit showed a woman begging for her life;
			// the night shows what she meant.
			if (Player && bRaisePerformed)
			{
				// P8 (his yes, Nov 15 02:53): the raise is performed, not solved: a generated-video take on his body, slow and
				// reluctant, held on its aim; the arm solve comes in as the arm comes up (step 3) and bends it onto her
				Player->PaceOverride = FMath::Clamp(CVarACClydeRaisePace.GetValueOnGameThread(), 0.3f, 2.0f);   // not his fight moves' pace
				Player->PlayClip(TEXT("Vid_ClydeRaise"), 0.3f, 0.2f, true, false);
			}
			else if (Player)
			{
				Player->bForceAim = true;
				Pose(Player, EACPose::Aim);   // he raises it
			}
			UACSoundBank::Play(this, TEXT("cock"), 0.7f);
			Say(TEXT("VEE"), TEXT("I meant everything I said. Everything."));
			Cue();   // idea 72: the scene's last line
			NextStep();
		}
		else if (StepIndex == 3 && !bPressed)
		{
			AimAtExhibit();   // held on her
			if (bRaisePerformed && Player && StepTime * Player->PaceOverride >= 0.7f && !Player->bForceAim)
			{
				// 0.7 s into the take its arm is 40 degrees below level and still rising: the solve comes in over half a
				// second, bending the last of the raise onto her (the take alone would end level, over her head)
				if (UACAnimInstance* Arms = Cast<UACAnimInstance>(Player->GetMesh()->GetAnimInstance()))
				{
					Arms->AimArmRate = 2.0f;
				}
				Player->bForceAim = true;
			}
			if (bRaisePerformed && Player && Wife && Wife->GetMesh())
			{
				Player->LookToward(true, Wife->GetMesh()->GetBoneLocation(TEXT("head")));   // he looks at her, not along a level barrel
			}
			if (After(0.4f))
			{
				Prompt = TEXT("LMB  fire");
				bWaitingForButton = true;
			}
		}
		else if (StepIndex == 3 && After(0.4f) && Pressed(TEXT("LMB  fire")))
		{
			if (bRaisePerformed && Player)
			{
				// P8: the shot is seen in his arm (the kick over the held aim; the solve keeps the barrel on her) and heard as
				// it kicks; the black comes a few frames after (step 4): the act is shown, her death is not
				Player->KickRecoil(1.0f);
				if (Player->MuzzleLight)
				{
					Player->MuzzleLight->SetIntensity(30000.0f);   // a wide, lamp-lit room: the fight's 7000 did not read here (90000 whited him out close)
				}
				// His play, Nov 15 evening: "make the gunshot louder and actually have a muzzle flash come out of it". The
				// pistol is already at the mixer's ceiling, so the court's heavier shot is laid under it; and the fight's own
				// shot (the flash, the powder, the line) leaves the barrel toward her.
				UACSoundBank::Play(this, TEXT("pistol"), 1.3f);
				UACSoundBank::Play(this, TEXT("exhibit_shot"), 0.9f);
				if (UACCombatSubsystem* Fx = GetWorld()->GetSubsystem<UACCombatSubsystem>())
				{
					const FVector Muzzle = Player->RightItemPoint(4.9f, 17.0f);
					const FVector Toward = Wife ? Wife->GetMesh()->GetBoneLocation(TEXT("head")) : Muzzle + Player->GetActorForwardVector() * 300.0f;
					Fx->Tracer(Muzzle, Toward);
				}
				bShotOnPress = true;
			}
			else
			{
				if (Player)
				{
					Player->bForceAim = false;
				}
				if (Wife)
				{
					Wife->StopClip(0.0f);
					Wife->UnlockPose();
				}
			}
			NextStep();
		}
		else if (StepIndex == 4 && After(bShotOnPress ? 0.1f : 0.16f))
		{
			ClearText();
			Hush();
			Cue();   // and the cut
			Black = 1.0f;      // no gavel here: nobody is watching
			if (!bShotOnPress)
			{
				UACSoundBank::Play(this, TEXT("pistol"), 1.0f);   // in the dark, the one shot
			}
			else if (Player)
			{
				// in the dark: his arm, his eyes and her kneeling let go (the held take would outlive the scene)
				Player->bForceAim = false;
				Player->LookToward(false, FVector::ZeroVector);
				Player->StopClip(0.0f);
				Player->PaceOverride = 0.0f;
				if (UACAnimInstance* Arms = Cast<UACAnimInstance>(Player->GetMesh()->GetAnimInstance()))
				{
					Arms->AimArmRate = 7.0f;
				}
				if (Wife)
				{
					Wife->StopClip(0.0f);
					Wife->UnlockPose();
				}
			}
			StageDirection(TEXT("(one shot)"));
			NextStep();
		}
		else if (StepIndex == 5)
		{
			Black = 1.0f;
			if (Crossed(0.55f))
			{
				UACSoundBank::Play(this, TEXT("fall"), 0.35f);
			}
			if (Crossed(0.9f))
			{
				UACSoundBank::Ambience(this, TEXT("amb_roof"), 0.3f, 1.2f);   // hear the next place before it appears
			}
			if (After(2.4f))
			{
				GoTo(EACBeat::RoofDuel);
			}
		}
		break;

	case EACBeat::RoofDuel:
		if (StepIndex == 0)
		{
			Pose(Brother, EACPose::Aim);
			Pose(Player, EACPose::Ready);
			Cut(TEXT("Shot_RoofWide"), TEXT("Mark_Roof_Brother"));
			Say(TEXT("AXON"), TEXT("Stay there. I mean it. Stay there."));
			NextStep();
		}
		else if (StepIndex == 1 && After(CVarACVoice.GetValueOnGameThread() != 0
			? FMath::Max(2.6f, UACSoundBank::Duration(this, TEXT("vo_r_stay")) + 0.3f) : 2.6f))
		{
			ClearText();
			if (Brother)
			{
				Brother->UnlockPose();
			}
			if (Player)
			{
				Player->UnlockPose();
				Player->SetAgency(EACAgency::Fight);
			}
			CutToPlayer();
			NextStep();
		}
		else if (StepIndex == 2)
		{
			Hint = After(10.0f) ? TEXT("") : TEXT("LMB fire   RMB aim   SPACE parry   SHIFT step   R reload");
			Tip = After(12.0f) ? TEXT("") : TEXT("Knock his bullet away as he fires: the shot after that is steady.");
			if (Brother && Brother->bRoofRules && Brother->MaxPosture > 0.0f)
			{
				// one sentence for both fights
				Tip = After(16.0f) ? TEXT("") : TEXT("Shots and parries wear his guard down. When it breaks, run in: LEFT MOUSE is the knife.");
				if (FPlatformTime::Seconds() - Brother->QuickenedReal < 4.0)
				{
					Tip = TEXT("He's firing faster now. Meet every shot.");
				}
			}
			else if (Brother && Brother->bRoofRules)
			{
				// the roof's rule, said where it matters (claude-fight, Nov 15 night): plain shots only graze him braced
				const double Real = FPlatformTime::Seconds();
				if (Real - Brother->QuickenedReal < 4.0)
				{
					Tip = TEXT("He's firing faster now. Meet every shot.");
				}
				else if (After(12.0f) && Real - Brother->HurtReal < 2.5 && Brother->HurtKind == 0)
				{
					Tip = TEXT("A plain shot only grazes him. Knock his bullet away and fire back, or catch him reloading.");
				}
			}
			if (Brother && Brother->HasFled())
			{
				// The cut comes on the shot that beats him (his note 40, Nov 14): he left the picture for 0.8 s before it.
				Hint.Reset();
				ForgetVoice();
				GoTo(EACBeat::BrotherFalls);
			}
		}
		break;

	case EACBeat::BrotherFalls:
		if (StepIndex == 0)
		{
			if (Brother)
			{
				Brother->SetDormant(false);
				Place(Brother, TEXT("Mark_Frag2_Brother"));
				Brother->Hold(EACHeld::None, EACHeld::None);
				Pose(Brother, EACPose::Edge);
				// P6: open hands pleading, a glance back at the drop (from video; his empty fists up read as a boxer). Once, slowed
				// to the length of his line, and held (his play, Nov 15 evening: looped, "Axon's animations loop twice mid
				// dialogue"; the 3.5 s clip restarted at 2.9 s and 5.8 s under a 5 s line)
				// (played once at 0.72 for an hour: in the package "his animations feel sped up ... and then he just zoomed back
				// into his original pose and location". Looped as before, its clock slowed so one pass spans his line.)
				Brother->LoopClip(TEXT("Vid_AxonPlead"), 0.3f);
				if (UACAnimInstance* Slow = Brother->GetMesh() ? Cast<UACAnimInstance>(Brother->GetMesh()->GetAnimInstance()) : nullptr)
				{
					Slow->SetIdleClock(0.0f, 0.6f);
				}
			}
			if (Player)
			{
				Place(Player, TEXT("Mark_Frag2_Accused"));
				Player->Hold(EACHeld::Pistol, EACHeld::None);
				Pose(Player, EACPose::Idle);
			}
			Cut(TEXT("Shot_Frag2"), TEXT("Mark_Frag2_Brother"));
			// Beaten, he says the true thing first; the court's words come last, when the pistol comes up and he is nineteen
			// (claude-cringe, Nov 14, his yes: after "I'll tell them anything you want" his "I'd have done it" read as "I'd have
			// lied for you", and he said it while aiming a pistol he never fired). His hands stay empty, as the exhibit showed.
			Say(TEXT("AXON"), TEXT("I'd have done it. You know I would."));
			NextStep();
		}
		else if (StepIndex == 1 && After(0.5f))
		{
			Say(TEXT("AXON"), TEXT("So don't leave me for them to send again."));
			NextStep();
		}
		else if (StepIndex == 2 && After(0.6f))
		{
			// his lines run on by themselves; the pistol comes up on the last; one press of the left mouse fires (as Vee's)
			Pose(Player, EACPose::Aim);
			UACSoundBank::Play(this, TEXT("cock"), 0.7f);
			Say(TEXT("AXON"), TEXT("Clyde. Clyde, wait. I'll tell them you ran. I'll tell them anything you want."));
			Cue();   // idea 72
			NextStep();
		}
		else if (StepIndex == 3 && !bPressed)
		{
			if (After(0.4f))
			{
				Prompt = TEXT("LMB  fire");
				bWaitingForButton = true;
			}
		}
		else if (StepIndex == 3 && After(0.4f) && Pressed(TEXT("LMB  fire")))
		{
			Hush();
			Cue();   // idea 72: the cut
			UACSoundBank::Play(this, TEXT("pistol"), 1.0f);
			ClearText();
			Black = 1.0f;
			NextStep();
		}
		else if (StepIndex == 4)
		{
			Black = 1.0f;
			if (Crossed(0.55f))
			{
				UACSoundBank::Play(this, TEXT("roof_fall"), 0.5f);   // over the edge: a gasp, the drop, far below (his blind-play night: "a dropping off the roof sfx rather than a body thump")
			}
			if (After(2.4f))
			{
				GoTo(EACBeat::Fire);
			}
		}
		break;

	case EACBeat::Fire:
		if (StepIndex == 0)
		{
			if (Player)
			{
				Place(Player, TEXT("Mark_Frag3_Accused"));
				Player->Hold(EACHeld::None, EACHeld::None);
				Pose(Player, EACPose::Idle);
				// (P6 gave him the dock's clip here; his play, Nov 15 evening: "Clyde standing in front of the house animation
				// is godawful": its hands hold the dock's rail, which is not there. His own standing breath instead.)
			}
			Cut(TEXT("Shot_Frag3"), TEXT("Mark_Frag3_Accused"));
			Say(TEXT(""), TEXT("He laid them side by side. He left the door open."));
			NextStep();
		}
		else if (StepIndex == 1)
		{
			// Idea 75: while he stands there, the telephone in the hall starts again (the office, asking whether it is
			// done); it rings for as long as he waits and stops when the hall takes fire.
			static TWeakObjectPtr<UAudioComponent> Ring;
			static double NextRing = 0.0;
			const double NowRing = FPlatformTime::Seconds();
			if (StepTime < 0.05f)
			{
				NextRing = NowRing + 1.2;
			}
			// His play, Nov 15 evening: "the bizarre screech also plays when holding F to set my house on fire": the ring's
			// file is mostly 8-12 kHz and the engine's gentle low-pass leaves it a screech. Off at the fire (ac.FireRing 1: back).
			static IConsoleVariable* FireRingVar = IConsoleManager::Get().RegisterConsoleVariable(TEXT("ac.FireRing"), 0, TEXT("1: the house phone rings through the door while he holds F at the fire (it screeched)."), ECVF_Default);
			if (FireRingVar && FireRingVar->GetInt() != 0 && NowRing >= NextRing && (!Ring.IsValid() || !Ring->IsPlaying()))
			{
				Ring = UACSoundBank::PlayHeld(this, TEXT("phone_ring"), 0.2f);   // inside the house, through the open door: muffled
				if (Ring.IsValid())
				{
					Ring->SetLowPassFilterEnabled(true);
					Ring->SetLowPassFilterFrequency(3200.0f);
				}
				NextRing = NowRing + 7.4;
				if (StepTime < 3.0f)
				{
					StageDirection(TEXT("(inside, the telephone)"));
				}
			}
			FireRing = Ring;
			// Idea 81: he holds the match (F held a second and a half, the line under the prompt filling); let go and
			// it waits. The test hand presses as before.
			if (After(3.0f))
			{
				const APlayerController* Hands = UGameplayStatics::GetPlayerController(this, 0);
				// the film's button is F and the pad's Y (Codex, Nov 15: this polled X, the reload, so Y could not strike it)
				const bool bHeld = Hands && (Hands->IsInputKeyDown(EKeys::F) || Hands->IsInputKeyDown(EKeys::Gamepad_FaceButton_Top));
				Prompt = TEXT("F  hold to strike the match");
				bWaitingForButton = true;
				MatchHeld = bHeld ? MatchHeld + Step : 0.0f;
				PromptHold01 = FMath::Clamp(MatchHeld / 1.5f, 0.0f, 1.0f);
				const bool bTestHand = bAutoPlay || CVarACAutoPlay.GetValueOnGameThread() != 0;
				if ((bTestHand && bPressed) || MatchHeld >= 1.5f)
				{
					bPressed = false;
					Prompt.Reset();
					bWaitingForButton = false;
					PromptHold01 = 0.0f;
					MatchHeld = 0.0f;
					StrikeMatch(Player);
					NextStep();
				}
			}
		}
		else if (false)
		{
			// His notes 13, 35 and 43 (Nov 14): no more snap to a walking key. He kneels and strikes a match (the
			// generated-video clip, claude-vidmo's batch two); the flame catches as the match falls.
		}
		else if (StepIndex == 2 && StepTime >= 2.4f)
		{
			if (UAudioComponent* Ring = FireRing.Get())
			{
				Ring->FadeOut(0.25f, 0.0f);   // the hall takes fire: the telephone stops
			}
			SetFire(true);
			UACSoundBank::Play(this, TEXT("ignite"), 0.7f);
			// A12 (his note 43: nothing heard before the flame; claude-sound): at the lighting, the house takes (wood and plaster
			// giving, the whoomph) and the fire climbs inside its walls; the roar grows out of it over eight seconds
			UACSoundBank::Play(this, TEXT("fire_take"), 0.9f);
			UACSoundBank::Play(this, TEXT("fire_walls"), 0.8f);
			UACSoundBank::Ambience(this, TEXT("amb_fire"), 0.8f, 8.0f);
			if (Player)
			{
				// A12, his note 43 ("a weird pose as soon as you set the house ablaze"): the match's last frame, crouched at the
				// step, was held through "He did not run." He rises as the hall takes and stands still, watching it burn.
				Player->StopClip(0.7f);
				Pose(Player, EACPose::Idle);   // his own standing breath (the dock's loop was "a weird diva pose", its feet "ice skate": his play, Nov 15 night)
			}
			Say(TEXT(""), TEXT("He did not run."));
			Cue();   // idea 72
			NextStep();
		}
		else if (StepIndex == 3 && StepTime >= 2.2f && StepTime - Step < 2.2f)
		{
			Cue();   // a second before the cut
		}
		else if (StepIndex == 3 && After(3.2f))
		{
			Gavel();
			GoTo(EACBeat::Charge4);
		}
		break;

	case EACBeat::Home:
	{
		if (TickStreet(Step)) { break; }   // the street until his door (ACStreet.cpp)
		// One warm room. Nothing is asked of the player but to walk through it.
		const AActor* Table = Find(TEXT("Mark_HomeTable"));
		const AActor* Stairs = Find(TEXT("Mark_HomeStairs"));
		const float ToTable = Player && Table ? FVector::Dist2D(Player->GetActorLocation(), Table->GetActorLocation()) : 0.0f;
		const float ToStairs = Player && Stairs ? FVector::Dist2D(Player->GetActorLocation(), Stairs->GetActorLocation()) : 0.0f;
		Hint = StepIndex < 3 ? TEXT("W A S D walk   MOUSE look   SHIFT hurry") : TEXT("");
		// the pot on the stove: steam off it and its simmer (his note, Nov 14 evening)
		if (const AActor* Pot = Find(TEXT("Kitchen_StovePot")))
		{
			static double NextPuff = 0.0, NextSimmer = 0.0;
			const double NowPot = FPlatformTime::Seconds();
			if (NowPot >= NextPuff || NextPuff - NowPot > 5.0)
			{
				NextPuff = NowPot + 0.5;
				static UNiagaraSystem* Steam = []() { UNiagaraSystem* Found = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Steam.NS_Steam"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (Found) { Found->AddToRoot(); } return Found; }();   // rooted once: a raw static dangled after a collection (claude-fg's crash report, Nov 15)
				if (Steam)
				{
					UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Steam, Pot->GetActorLocation() + FVector(0, 0, 18.0f), FRotator(90.0f, 0.0f, 0.0f));
				}
			}
			if (NowPot >= NextSimmer || NextSimmer - NowPot > 8.0)
			{
				NextSimmer = NowPot + 5.8;
				UACSoundBank::Play(this, TEXT("simmer"), 0.22f);
			}
		}
		// they talk to him, so they look at him (his second play: Axon looked at Vee, Vee at nothing)
		if (Player)
		{
			const FVector HisHead = Player->GetMesh()->GetBoneLocation(TEXT("head"));
			for (AACEnemy* Them : { Wife.Get(), Brother.Get() })
			{
				if (Them && !Them->IsDormant())
				{
					Them->LookToward(true, HisHead);
				}
			}
		}
		// talking to Axon (his play, Nov 15): F within reach of him; the prompt goes when Clyde walks off; after eight
		// seconds of not going to him, a mark over Axon says where the scene is waiting
		const auto TalkToAxon = [this, Player](float Waited) -> bool
		{
			const AACEnemy* Him = Brother.Get();
			if (!Player || !Him)
			{
				return true;   // nobody to talk to: go on
			}
			const bool bNear = FVector::Dist2D(Player->GetActorLocation(), Him->GetActorLocation()) < 240.0f;
			if (Waited > 8.0f && !bNear)
			{
				GoalMarker = Him->GetMesh() ? Him->GetMesh()->GetBoneLocation(TEXT("head")) + FVector(0.0f, 0.0f, 35.0f) : Him->GetActorLocation() + FVector(0.0f, 0.0f, 120.0f);   // his play, Nov 15 evening: the mark was "waaay above him" (210 over his middle)
				GoalLabel = TEXT("Axon");
			}
			if (bNear)
			{
				return Pressed(TEXT("F  talk to Axon"));
			}
			if (Prompt == TEXT("F  talk to Axon"))
			{
				Prompt.Reset();
				bWaitingForButton = false;
			}
			return false;
		};
		// his play, Nov 15 ("I wish I didn't teleport inside the house, but got to open the door and make my way to the
		// kitchen"): in from the street at the front door (ACStreet.cpp), he walks the hall; the kitchen's door stands open
		// for him, swings shut behind him once he is in, and the scene's first line waits for him
		if (bHomeEntering || bHomeDoorShutting)
		{
			for (TActorIterator<AActor> It(GetWorld()); It; ++It)
			{
				if (!It->ActorHasTag(TEXT("KitchenDoorLeaf")))
				{
					continue;
				}
				static TWeakObjectPtr<AActor> EntryLeaf;
				static float EntryClosedYaw = 0.0f;
				if (EntryLeaf.Get() != *It)
				{
					EntryLeaf = *It;
					EntryClosedYaw = It->GetActorRotation().Yaw;   // first sight: as built, shut
				}
				if (bHomeEntering && Player && Table && ToTable < 330.0f)
				{
					bHomeEntering = false;
					bHomeDoorShutting = true;
					GoalLabel.Reset();
					UACSoundBank::Play(this, TEXT("door"), 0.5f);
				}
				const float Want = EntryClosedYaw + (bHomeEntering ? 80.0f : 0.0f);
				It->SetActorEnableCollision(!bHomeEntering && !bHomeDoorShutting);   // solid again only once it is shut
				It->SetActorRotation(FRotator(0.0f, FMath::FixedTurn(It->GetActorRotation().Yaw, Want, (bHomeEntering ? 400.0f : 120.0f) * Step), 0.0f));
				if (bHomeEntering)
				{
					GoalMarker = It->GetActorLocation() + FVector(0, 0, 150.0f);
					GoalLabel = TEXT("Kitchen");
				}
				else if (FMath::IsNearlyEqual(FRotator::NormalizeAxis(It->GetActorRotation().Yaw - Want), 0.0f, 0.5f))
				{
					bHomeDoorShutting = false;
					It->SetActorEnableCollision(true);
				}
				break;
			}
			if (bHomeEntering)
			{
				StepTime = 0.0f;   // the first line counts from his coming in
			}
		}
		if (StepIndex == 0 && !bHomeEntering && After(1.0f))
		{
			Say(TEXT("VEE"), TEXT("There you are. I'd nearly given your plate to Axon."));
			Pose(Wife, EACPose::Greet);
			NextStep();
		}
		else if (StepIndex == 1 && After(0.3f))
		{
			Say(TEXT("AXON"), TEXT("She did. I gave it back. Mostly."));
			if (Wife)
			{
				Wife->LoopClip(TEXT("Vid_VeeStir2"));   // stirring low at the pot (his note: the first one read as her raising her arms)   // back to the stove (his note 17: the kitchen was two statues)
			}
			NextStep();
		}
		// his play, Nov 15: "I want to be able to interact with Axon rather than he just proceeds to his next line": he
		// goes on when Clyde goes to him and asks (TalkToAxon: F within reach; after a while a mark over him). The test
		// hand waits seven seconds, as before. Never over the line before it (his blind-play night).
		else if (StepIndex == 2 && After(0.3f) && (bAutoPlay ? After(7.0f) : TalkToAxon(StepTime)))
		{
			Prompt.Reset();
			bWaitingForButton = false;
			GoalLabel.Reset();
			Say(TEXT("AXON"), TEXT("Your office rang. Twice. What did you tell them?"));
			Pose(Brother, EACPose::Lean);
			if (Brother)
			{
				Brother->LoopClip(TEXT("Vid_AxonLean"));   // against the counter, arms crossed, talking with his hands
				// (his play, Nov 15 night: "Axon still swings his arms twice. Just let him stay in that leaning against the shelf
				// animation, and slow it down to last the whole interaction")
				if (UACAnimInstance* Slow = Brother->GetMesh() ? Cast<UACAnimInstance>(Brother->GetMesh()->GetAnimInstance()) : nullptr)
				{
					Slow->SetIdleClock(0.0f, 0.33f);
				}
			}
			UACSoundBank::Play(this, TEXT("chair"), 0.35f, 1.0f, 0.06f);
			NextStep();
		}
		else if (StepIndex == 3 && After(0.4f))
		{
			Say(TEXT("CLYDE"), TEXT("I said no."));
			Pose(Wife, EACPose::Still);      // she already knows what this costs
			NextStep();
		}
		else if (StepIndex == 4 && After(0.3f))
		{
			Say(TEXT("AXON"), TEXT("They won't like that."));
			Pose(Brother, EACPose::Idle);
			NextStep();
		}
		else if (StepIndex == 5 && After(0.3f))
		{
			Say(TEXT("CLYDE"), TEXT("Let them not like it. I'm done, Axon."));
			NextStep();
		}
		else if (StepIndex == 6 && After(0.9f))
		{
			Say(TEXT("VEE"), TEXT("...Go up and wash. I'll bring your plate."));
			NextStep();
		}
		else if (StepIndex == 7 && After(1.2f))
		{
			// The house (Nov 13 night, his "I wanna open the door, go up the stairs into a room"): the kitchen door, the
			// hall, the stair, the landing; the bedroom door swings open as he comes to it, and the fight begins when he
			// is through it, where he stands. Without the house's marks: the far door and a key, as before.
			// First the kitchen's own door, shut through the scene (his note, Nov 14 evening): F opens it now.
			for (TActorIterator<AActor> It(GetWorld()); It && Player; ++It)
			{
				if (!It->ActorHasTag(TEXT("KitchenDoorLeaf")))
				{
					continue;
				}
				static TWeakObjectPtr<AActor> KitchenLeaf;
				static float KitchenClosedYaw = 0.0f;
				if (KitchenLeaf.Get() != *It)
				{
					KitchenLeaf = *It;
					KitchenClosedYaw = It->GetActorRotation().Yaw;
					bKitchenDoorOpened = false;
				}
				const float ToLeaf = FVector::Dist2D(Player->GetActorLocation(), It->GetActorLocation());
				if (!bKitchenDoorOpened && ToLeaf < 230.0f && Pressed(TEXT("F  into the hall")))   // its own words: the bedroom door's code clears "open the door" when he is far from it
				{
					bKitchenDoorOpened = true;
					It->SetActorEnableCollision(false);
					UACSoundBank::Play(this, TEXT("door"), 0.8f);
				}
				else if (!bKitchenDoorOpened && ToLeaf >= 230.0f && Prompt == TEXT("F  into the hall"))
				{
					Prompt.Reset();
					bWaitingForButton = false;
				}
				It->SetActorEnableCollision(!bKitchenDoorOpened);
				const float Want = KitchenClosedYaw + (bKitchenDoorOpened ? 80.0f : 0.0f);
				if (!FMath::IsNearlyEqual(It->GetActorRotation().Yaw, Want, 0.5f))
				{
					It->SetActorRotation(FRotator(0.0f, FMath::FixedTurn(It->GetActorRotation().Yaw, Want, 160.0f * Step), 0.0f));
				}
				if (!bKitchenDoorOpened)
				{
					GoalMarker = It->GetActorLocation() + FVector(0, 0, 150.0f);
					GoalLabel = TEXT("Door");
				}
				break;
			}
			const AActor* DoorMark = Find(TEXT("Mark_HomeBedroomDoor"));
			if (DoorMark && Player)
			{
				const FVector Here = Player->GetActorLocation();
				const FVector Door = DoorMark->GetActorLocation();
				const bool bUpstairs = Here.Z > Door.Z - 60.0f;
				// (his wife's play, Nov 16: "Clyde just walks right through even on a closed door": the leaf stops nobody;
				// shut, the doorway does)
				if (bUpstairs && !bBedroomDoorOpened && FMath::Abs(Here.Y - Door.Y) < 140.0f && Here.X > Door.X - 42.0f && Here.X < Door.X + 120.0f)
				{
					Player->SetActorLocation(FVector(Door.X - 42.0f, Here.Y, Here.Z), false, nullptr, ETeleportType::TeleportPhysics);
				}
				for (TActorIterator<AActor> It(GetWorld()); It; ++It)
				{
					if (!It->ActorHasTag(TEXT("BedroomDoorLeaf")))
					{
						continue;
					}
					static TWeakObjectPtr<AActor> Leaf;
					static float ClosedYaw = 0.0f;
					if (Leaf.Get() != *It)
					{
						Leaf = *It;
						ClosedYaw = It->GetActorRotation().Yaw;
					}
					// His note 22 (Nov 13 night): the door starts shut, a small mark shows where it is, and he opens it.
					const bool bNear = bUpstairs && FVector::Dist(Here, Door) < 230.0f;
					if (bNear && !bBedroomDoorOpened && Pressed(TEXT("F  open the door")))
					{
						bBedroomDoorOpened = true;
						UACSoundBank::Play(this, TEXT("door"), 0.8f);
					}
					else if (!bNear && !bBedroomDoorOpened && Prompt == TEXT("F  open the door"))
					{
						Prompt.Reset();
						bWaitingForButton = false;
					}
					// Downstairs the mark is the foot of the stair (his blind-play night: from the hall the bedroom's mark hung above
					// the ceiling and she got lost beside the stair); up on the landing, the bedroom door.
					const AActor* Foot = Find(TEXT("Mark_HomeStairFoot"));
					if (!bUpstairs && Foot)
					{
						GoalMarker = Foot->GetActorLocation() + FVector(0, 0, 150.0f);
						GoalLabel = TEXT("Upstairs");
					}
					else
					{
						GoalMarker = Door + FVector(0, 0, 150.0f);
						GoalLabel = bBedroomDoorOpened ? FString() : FString(TEXT("Bedroom"));
					}
					const float Now = It->GetActorRotation().Yaw;
					const float Want = ClosedYaw - (bBedroomDoorOpened ? 95.0f : 0.0f);
					if (!FMath::IsNearlyEqual(Now, Want, 0.5f))
					{
						It->SetActorRotation(FRotator(0.0f, FMath::FixedTurn(Now, Want, 160.0f * Step), 0.0f));
					}
					break;
				}
				if (bUpstairs && bBedroomDoorOpened && Here.X > Door.X + 150.0f)
				{
					GoalLabel.Reset();
					GWalkedIntoDuelOne = true;
					GoTo(EACBeat::DuelOne);
				}
				else if (After(14.0f) && !bUpstairs)
				{
					Say(TEXT(""), TEXT("Upstairs. The bedroom."));
				}
			}
			else if (ToStairs < 170.0f)
			{
				if (Pressed(TEXT("F  go up")))
				{
					GoTo(EACBeat::DuelOne);
				}
			}
			else if (After(6.0f))
			{
				Say(TEXT(""), TEXT("Upstairs is the far door."));
			}
		}
		break;
	}

	case EACBeat::Rampage:
		// The vent (lane/charge, ACCharge.h): he moves and kills freely, his camera, no way to fail; the count is the
		// figures. The scene opens on the hall, gives him the camera, and ends on the gavel below. ac.ChargeVent 0: the montage.
		if (AACCharge::IsVent() && StepIndex <= 2)
		{
			if (StepIndex == 0)
			{
				Cut(TEXT("Shot_DreamWide"), TEXT("Mark_DreamStart"));
				CountShown = -1;
				AACCharge::Begin(this, Accused(), Find(TEXT("Mark_DreamStart")), Find(TEXT("Mark_DreamEnd")));
				// His play (Nov 15): "you just kinda summon in". The hall's doors are kicked open and he walks in out of the
				// light (AACCharge::Enter; ac.ChargeEntrance 0: he stands in the hall from the first frame).
				AACCharge::Enter(this);
				bLineSaid = false;
				NextStep();
			}
			else if (StepIndex == 1 && AACCharge::TakeEntranceEnd(this))
			{
				// On his mark: the hall from over his shoulder, and his line.
				// His family's play: "we need some Clyde dialogue, like he's here to take revenge"; his own play: screamed,
				// once, and everyone is hostile at once (he does not ask for the handler: he does not want to know).
				Cut(TEXT("Shot_DreamWide"), TEXT("Mark_DreamStart"));
				Say(TEXT("CLYDE"), TEXT("You put her in my house!"));
				UACSoundBank::Ambience(this, TEXT("charge_firm"), 0.0f, 0.25f);   // the talk stops dead
				StepTime = 0.0f;
				bLineSaid = true;
			}
			else if (StepIndex == 1 && bLineSaid && StepTime >= 2.4f)
			{
				bLineSaid = false;
				AACCharge::Roar(this);   // the whole hall turns on him
				CountShown = -1;   // the 141 draws its own count (his play: "the counter on the top right visually sucks")
				BlendBackSeconds = 0.4f;   // the push-in hands him his camera without a cut (his play, Nov 15 evening)
				CutToPlayer();
				NextStep();
			}
			else if (StepIndex == 2)
			{
				const AACCharge* Charge = AACCharge::Get(this);
				CountShown = -1;
				if (!Charge || Charge->IsDone())
				{
					NextStep();
				}
			}
			break;
		}
		// The last charge. He is the one who cuts now: every press is a kill, and every kill is a cut.
		if (StepIndex == 0)
		{
			Cut(TEXT("Shot_DreamWide"), TEXT("Mark_DreamStart"));
			CountShown = 0;
			NextStep();
		}
		else if (StepIndex == 1 && After(2.2f))
		{
			if (Pressed())
			{
				ClearText();
				NextKill();
				NextStep();
			}
		}
		else if (StepIndex == 2)
		{
			if (Kills >= CountFour)
			{
				if (After(0.9f))
				{
					NextStep();
				}
			}
			else if (Pressed())
			{
				NextKill();
				StepTime = 0.0f;
			}
		}
		else if (StepIndex == 3)
		{
			// One figure left, at a bench, with a gavel.
			if (Combat)
			{
				Combat->CancelExchange();
			}
			if (AACCharge::IsVent() && AACCharge::EndEditOn())
			{
				// His play (Nov 15): "our camera work and or cut timing or edit ... isn't quite right". The end is cut as a
				// film: he turns to the bench, the judge seen from where he stands, his blade going up under the bench, the
				// gavel close; on its blow the cut to the real one, framed the same (AACCharge::EndEdit).
				Cut(TEXT("Shot_DreamJudge"), TEXT("Mark_DreamEnd"));   // the film holds the camera; the shots are the charge's
				Pose(DreamJudge, EACPose::Preside);
				GavelLands = AACCharge::EndEdit(this);
				NextStep();
				break;
			}
			if (AACCharge::IsVent())
			{
				// His family's play: the end "isn't posed correctly or angled correctly ... a bit confusing" (from behind him,
				// both blades held up read as giving up). Now seen square from the side: Clyde close under the bench, one
				// blade raised over his head; the judge swings the gavel down from rest; Clyde's blade starts down a moment
				// before the gavel lands, and the gavel wins (Shot_DreamJudge).
				if (Player)
				{
					Place(Player, TEXT("Mark_DreamEnd"));
					Player->AddActorWorldOffset(Player->GetActorForwardVector().GetSafeNormal2D() * 60.0f);   // under the bench
					Player->Hold(Player->GetHeldRight() == EACHeld::Sword ? EACHeld::Sword : EACHeld::KnifeForward, EACHeld::None);
					Pose(Player, EACPose::Ready);
				}
				// He sits (his play: "the judge is standing for some reason...? He's supposed to be sat"): set a seat's height
				// lower behind the bench, as the court's judge is; the bench's front hides his legs from this side.
				if (DreamJudge && DreamJudge->GetMesh() && !DreamJudge->Tags.Contains(TEXT("Seated")))
				{
					DreamJudge->Tags.Add(TEXT("Seated"));
					DreamJudge->GetMesh()->AddRelativeLocation(FVector(0.0f, 0.0f, -30.0f));   // shoulders and gavel over the bench
				}
				Cut(TEXT("Shot_DreamJudge"), TEXT("Mark_DreamEnd"));
				// His play: the dream judge's blow "doesn't match the one in the court", the hammer's orientation "completely
				// wrong". He presides as the court's judge does, and the blow is the court's (AACCharge::TickDreamGavel).
				Pose(DreamJudge, EACPose::Preside);
				GavelLands = AACCharge::StrikeDream(this);
				if (Player)
				{
					// His own cut, paced across the shot: the blade rises over his shoulder and would land a beat after the gavel.
					Player->PlayBlow(TEXT("Atk_Cut"), 0.52f, GavelLands + 0.14f);
				}
				NextStep();
				break;
			}
			if (Player)
			{
				Place(Player, TEXT("Mark_DreamEnd"));
				Pose(Player, EACPose::E_HeavyWindup);
			}
			Pose(DreamJudge, EACPose::GavelUp);
			Cut(TEXT("Shot_DreamJudge"), TEXT("Mark_DreamEnd"));
			NextStep();
		}
		else if (StepIndex == 4 && AACCharge::IsVent())
		{
			GavelLands = FMath::Max(0.0f, GavelLands - StepTime);   // the cut is already on its way (step 3)
			NextStep();
		}
		else if (StepIndex == 4 && (After(1.4f) && Pressed()))
		{
			Pose(Player, EACPose::E_HeavyTell);
			GavelLands = SwingGavel(DreamJudge, 0.86f);   // from the top of the swing: it is already raised
			NextStep();
		}
		else if (StepIndex == 5 && After(GavelLands))
		{
			Gavel();   // the gavel falls first
			NextStep();
		}
		else if (StepIndex == 6 && After(0.22f))
		{
			GoTo(EACBeat::Verdict);
		}
		break;

	case EACBeat::Verdict:
		if (StepIndex == 0)
		{
			// His note 45 (Nov 14): the last charge's end did not read. The dream judge's gavel fell before the blade;
			// the cut lands on the real gavel, still on the real block: he never left the court.
			CloseOnGavel();
			Black = 0.0f;
			NextStep();
		}
		else if (StepIndex == 1 && StepTime >= 1.1f)
		{
			Place(Player, TEXT("Mark_Dock"));
			if (Player)
			{
				Player->Hold(EACHeld::None, EACHeld::None);
			}
			Pose(Player, EACPose::Idle);
			if (Player) { Player->LoopClip(TEXT("Vid_ClydeDock"), 0.5f); }   // breath, a weight shift, eyes down and up (his note: "a little movement won't hurt"; generated video)
			Cut(TEXT("Shot_CourtDock"), TEXT("Mark_Dock"));
			Say(TEXT("THE COURT"), TEXT("The defendant will answer now. How do you plead?"));
			NextStep();
		}
		else if (StepIndex == 2 && After(2.4f) && Pressed(TEXT("F  answer")))   // A13: a verb, as the court's first plea has
		{
			// His note 17 (Nov 14): the last gavel, close, going up and coming down as "As charged" is said; on the
			// blow a hard cut to the title, which slowly comes toward us (a trailer's cut).
			CloseOnGavel();
			Say(TEXT("THE ACCUSED"), TEXT("As charged."));
			const float Words = UACSoundBank::Duration(this, TEXT("vo_ascharged2"));
			VerdictSwingAt = FMath::Max(0.1f, Words - StrikeLands + 0.05f);   // the head meets the block as the words end
			NextStep();
		}
		else if (StepIndex == 3 && StepTime >= VerdictSwingAt)
		{
			GavelLands = SwingGavel(Judge);
			// His play, Nov 15 evening: "can the final gavel strike be a little more dramatic ... audio? the cut? the
			// visual?". As it rises the room holds its breath (the court's air goes out), the lens creeps in on it,
			// and the blow is the whole court's weight: wood, a deep thud under it, the splice of the cut; then silence.
			UACSoundBank::Ambience(this, NAME_None, 0.0f, 0.3f);
			NextStep();
		}
		else if (StepIndex == 4)
		{
			if (PreviewCam && PreviewCam->GetCameraComponent())
			{
				const float Fall = FMath::Clamp(StepTime / FMath::Max(GavelLands, 0.1f), 0.0f, 1.0f);
				PreviewCam->GetCameraComponent()->SetFieldOfView(FMath::Lerp(36.0f, 29.0f, Fall * Fall));
			}
			if (StepTime >= GavelLands)
			{
				Gavel();
				UACSoundBank::Play(this, TEXT("stamp_thud"), 1.0f, 0.7f);
				UACSoundBank::Play(this, TEXT("thud_wood"), 0.9f, 0.55f);
				UACSoundBank::Play(this, TEXT("splice_chop"), 0.55f, 0.9f);
				ClearText();
				GoTo(EACBeat::End);
			}
		}
		break;

	case EACBeat::End:
		Black = 1.0f;
		CardZoom = 1.0f + 0.03f * StepTime;   // the title comes slowly toward us
		bOwnsCamera = true;
		if (StepIndex == 0 && Crossed(1.8f))
		{
			UACSoundBank::Music(this, TEXT("music_home"), 0.5f, 3.0f);   // after the blow, silence; then the music comes up under the title
		}
		if (StepIndex == 0)
		{
			Card(TEXT(""), TEXT("AS CHARGED"));
			if (After(3.0f))
			{
				Credit = TEXT("Made in four days by one person and a room full of machines.");   // his words, Nov 14 (R0)
			}
			if (After(8.0f))
			{
				// then his own night, as the camera report (idea 73): the takes were the film being shot
				Card(TEXT(""), TEXT(""));
				Credit.Reset();
				bReport = true;
				ReportAt = FPlatformTime::Seconds();
				NextStep();
			}
		}
		if (StepIndex == 1 && After(3.0f) && Pressed(TEXT("F  from the top")))
		{
			GoTo(EACBeat::Title);
		}
		break;

	default:
		break;
	}
}
