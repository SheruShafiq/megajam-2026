// The street the night opens on (claude-street2, Nov 15): the first take of his cut, the night the court never saw.
// Clyde steps off the bus at the end of his street, on a call from the agency, refusing; he cuts the call and walks
// home. At his door the night cuts into the kitchen as it opened before. It runs inside the Home beat (the beat
// numbers do not change); a map without Mark_StreetBus, or ac.Street 0, opens in the kitchen as before.
#include "ACDirector.h"
#include "ACPlayer.h"
#include "ACGameMode.h"
#include "ACSoundBank.h"
#include "ACTuning.h"
#include "HAL/IConsoleManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"

// His play, Nov 15 evening: "Clyde's phone is inside his hand facing me, rather than his ear; it's also below his wrist".
// In the hand bone's frame the palm faces -Y and the fingers run along +Z; the phone's screen faced +X (the thumb side,
// toward the camera) through his palm, its middle 4.6 cm up. Now its back lies on the palm, screen to his ear, its foot
// at the heel of the hand. (Before: "0.9 -3.2 4.6" and "0 0 0".)
// (his play, Nov 15 evening, again: "the screen side is facing outwards and the phone is still not positioned inside his
// hands": the v3 body's palms face +Y, not -Y (ACFighter: "the v3 hands' palms face +Y"), so it sat on the back of his
// hand with its screen out. Now in the palm, screen to his ear.)
static TAutoConsoleVariable<FString> CVarACPhoneAt(TEXT("ac.PhoneAt"), TEXT("1.0 2.6 10.0"),
	TEXT("The phone in his right hand for the street's call: cm from the hand's bone, x y z (Nov 15)."));
static TAutoConsoleVariable<FString> CVarACPhoneTurn(TEXT("ac.PhoneTurn"), TEXT("0 90 0"),
	TEXT("The phone's turn in his right hand: degrees, pitch yaw roll (Nov 15)."));
// His play, Nov 15 evening: the cut from the court to the street "is a little abrupt": the street is heard first (the bus
// pulling away, the rain) on black, then the picture comes up. Seconds of black, then of the fade.
static TAutoConsoleVariable<float> CVarACStreetFadeIn(TEXT("ac.StreetFadeIn"), 1.3f, TEXT("Seconds the street takes to come up out of black after the court (0: a hard cut)."));
static double GStreetDoorAt = -1.0;   // when he opened his door (he walks in himself)
// His play, Nov 15 evening: "the bus that dropped me off is just kinda standing there, I wish it left and had some sound
// and lights too". It pulls away the way it came, lit, once the street has come up.
static FTransform GBusHome;
static bool GBusHomeKnown = false;
static TWeakObjectPtr<AActor> GBusLit;   // the bus actor its lamps were hung on (a new world has a new bus)
static double GStreetDoorShutAt = -1.0;   // when it began to swing shut behind him
static double GHomeFadeAt = -1.0;     // when the hall's picture comes up, the door shut behind him

static FVector ACStreetVec(const FString& Text)
{
	TArray<FString> Parts;
	Text.ParseIntoArrayWS(Parts);
	return FVector(Parts.Num() > 0 ? FCString::Atof(*Parts[0]) : 0.0f, Parts.Num() > 1 ? FCString::Atof(*Parts[1]) : 0.0f,
		Parts.Num() > 2 ? FCString::Atof(*Parts[2]) : 0.0f);
}

static TAutoConsoleVariable<int32> CVarACStreet(TEXT("ac.Street"), 1,
	TEXT("1: the night opens on the street, off the bus, and he walks to his door. 0: it opens in the kitchen (the old opening)."));
static TAutoConsoleVariable<float> CVarACStreetDoor(TEXT("ac.StreetDoor"), 170.0f,
	TEXT("How close (cm) to his door the walk ends and the night cuts into the kitchen."));
static TAutoConsoleVariable<float> CVarACStreetCallDelay(TEXT("ac.StreetCallDelay"), 1.5f,
	TEXT("Seconds after he steps off the bus (and the bus pulls away) before the handler's first line."));
static TAutoConsoleVariable<float> CVarACStreetCallGap(TEXT("ac.StreetCallGap"), 0.6f,
	TEXT("Seconds of silence after a handler's line; after Clyde's two thirds of it, and a full second before \"I won't do it\"."));
static TAutoConsoleVariable<float> CVarACStreetDoorHold(TEXT("ac.StreetDoorHold"), 1.2f,
	TEXT("Seconds after the hang-up before the door lets the night cut in: the door waits for the call, never cuts a line."));
static TAutoConsoleVariable<float> CVarACStreetReadRate(TEXT("ac.StreetReadRate"), 0.065f,
	TEXT("Seconds a line stays up per letter while it has no recording yet (the call shown, not heard)."));

namespace
{
	struct FStreetLine { const TCHAR* Who; const TCHAR* Words; const TCHAR* Voice; };
	// claude-sound's lines (Handoff/sound/lane/street_call.md); each plays its recording once it is in the sound bank.
	const FStreetLine StreetCall[] = {
		{ TEXT("HANDLER"), TEXT("You're off the bus. Good. You've read it."), TEXT("vo_s_offbus") },
		{ TEXT("CLYDE"), TEXT("I read it."), TEXT("vo_s_read") },
		{ TEXT("HANDLER"), TEXT("Then you know why it's you. Nobody else gets that close."), TEXT("vo_s_close") },
		{ TEXT("CLYDE"), TEXT("Find someone else."), TEXT("vo_s_someone") },
		{ TEXT("HANDLER"), TEXT("There is no one else. There's you, and there's tomorrow morning."), TEXT("vo_s_morning") },
		{ TEXT("CLYDE"), TEXT("I won't do it. No matter what."), TEXT("vo_s_wont") },
		{ TEXT("HANDLER"), TEXT("\"No matter what\" is a big thing to say on an open street, Clyde."), TEXT("vo_s_open") },
		{ TEXT("CLYDE"), TEXT("Then don't make me say it twice."), TEXT("vo_s_twice") },
		{ TEXT("HANDLER"), TEXT("Go home. Eat something. Kiss your wife. We'll talk when you've slept on it."), TEXT("vo_s_wife") },
		{ TEXT("CLYDE"), TEXT("We won't."), TEXT("vo_s_wont2") },
	};
	constexpr int32 StreetLines = UE_ARRAY_COUNT(StreetCall);
}

/** Whether the night opens on the street (the slate names it). */
bool ACStreetOn()
{
	return CVarACStreet.GetValueOnGameThread() != 0;
}

namespace
{

	FName FirstSound(const UObject* Context, std::initializer_list<const TCHAR*> Names)
	{
		for (const TCHAR* Name : Names)
		{
			if (UACSoundBank::Exists(Context, Name))
			{
				return Name;
			}
		}
		return NAME_None;
	}
}

bool AACDirector::EnterStreet()
{
	bStreet = false;
	AACPlayer* Player = Accused();
	if (!Player || CVarACStreet.GetValueOnGameThread() == 0 || !Find(TEXT("Mark_StreetBus")) || !Find(TEXT("Mark_StreetDoor")))
	{
		return false;
	}
	bStreet = true;
	StreetLine = 0;
	StreetClock = 0.0f;
	StreetNextAt = CVarACStreetCallDelay.GetValueOnGameThread();
	Place(Player, TEXT("Mark_StreetBus"));
	GStreetDoorAt = -1.0;
	GStreetDoorShutAt = -1.0;
	GHomeFadeAt = -1.0;
	if (AActor* Bus = Find(TEXT("StreetBus")))
	{
		if (GBusLit.Get() != Bus)
		{
			GBusLit = Bus;
			GBusHome = Bus->GetActorTransform();
			GBusHomeKnown = true;
			// its lamps: two headlamps ahead, two red ones behind (its nose is its +X)
			for (const float Side : { -1.0f, 1.0f })
			{
				USpotLightComponent* Head = NewObject<USpotLightComponent>(Bus);
				Head->SetMobility(EComponentMobility::Movable);
				Head->RegisterComponent();
				Head->AttachToComponent(Bus->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
				Head->SetRelativeLocationAndRotation(FVector(560.0f, 85.0f * Side, 90.0f), FRotator(-6.0f, 0.0f, 0.0f));
				Head->SetIntensityUnits(ELightUnits::Candelas);
				Head->SetIntensity(2600.0f);
				Head->SetLightColor(FLinearColor(1.0f, 0.9f, 0.75f));
				Head->SetOuterConeAngle(32.0f);
				Head->SetAttenuationRadius(2600.0f);
				Head->SetCastShadows(false);
				UPointLightComponent* Tail = NewObject<UPointLightComponent>(Bus);
				Tail->SetMobility(EComponentMobility::Movable);
				Tail->RegisterComponent();
				Tail->AttachToComponent(Bus->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
				Tail->SetRelativeLocation(FVector(-560.0f, 90.0f * Side, 95.0f));
				Tail->SetIntensityUnits(ELightUnits::Candelas);
				Tail->SetIntensity(140.0f);
				Tail->SetLightColor(FLinearColor(1.0f, 0.08f, 0.04f));
				Tail->SetAttenuationRadius(420.0f);
				Tail->SetCastShadows(false);
			}
		}
		Bus->SetActorTransform(GBusHome);
		Bus->SetActorHiddenInGame(false);
	}
	// a street begun again: his door shut and the house solid as it stood
	if (AActor* Leaf = Find(TEXT("StreetDoorLeaf")))
	{
		Leaf->SetActorRotation(FRotator::ZeroRotator);
	}
	for (const TCHAR* Solid : { TEXT("StreetHomeHouse"), TEXT("StreetDoorLeaf") })
	{
		if (AActor* Wall = Find(Solid))
		{
			Wall->SetActorEnableCollision(true);
		}
	}
	if (AActor* Dark = Find(TEXT("StreetDoorDark")))
	{
		Dark->SetActorEnableCollision(false);
		Dark->SetActorHiddenInGame(true);
	}
	if (CVarACStreetFadeIn.GetValueOnGameThread() > 0.0f)
	{
		Black = 1.0f;   // heard before it is seen (TickStreetFades)
	}
	Player->ResetForTake(Player->GetActorTransform());
	Player->Hold(EACHeld::None, EACHeld::None);
	Player->SetAgency(EACAgency::Walk);
	CutToPlayer();
	// the street's air and the bus pulling away; no music until the kitchen
	UACSoundBank::Music(this, NAME_None, 0.0f, 0.5f);
	const FName Air = FirstSound(this, { TEXT("amb_street"), TEXT("amb_roof") });
	UACSoundBank::Ambience(this, Air, 0.45f, 0.5f);
	const FName Bus = FirstSound(this, { TEXT("bus_away") });
	if (!Bus.IsNone())
	{
		UACSoundBank::Play(this, Bus, 0.7f);
	}
	// the drizzle (his play, Nov 15: "the weather"): hung five metres over him for the walk, seen in the lamps' light
	static UNiagaraSystem* Rain = []() { UNiagaraSystem* Found = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Rain.NS_Rain"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (Found) { Found->AddToRoot(); } return Found; }();
	if (Rain && !StreetRain.IsValid())
	{
		StreetRain = UNiagaraFunctionLibrary::SpawnSystemAttached(Rain, Player->GetRootComponent(), NAME_None, FVector(0, 0, 500.0f),
			FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false);
	}
	// his play, Nov 15: "I'd love to see Clyde dealing with an actual phone too, cutting it off": the phone at his ear for
	// the call (one generated take of a man on a call, on his upper body only, so he walks as he talks), then lowered,
	// looked at, ended and pocketed (TickStreet)
	static UStaticMesh* PhoneMesh = []() { UStaticMesh* Found = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/Phone/SM_Phone/StaticMeshes/SM_Phone.SM_Phone"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (Found) { Found->AddToRoot(); } return Found; }();
	if (PhoneMesh && !StreetPhone.IsValid())
	{
		UStaticMeshComponent* Phone = NewObject<UStaticMeshComponent>(Player);
		Phone->SetStaticMesh(PhoneMesh);
		// the generated phone's own texture came out pale grey (it read as a white sliver at his ear): the film's black
		if (UMaterialInterface* PhoneBlack = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Look/MI_Black.MI_Black"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			Phone->SetMaterial(0, PhoneBlack);
		}
		Phone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Phone->SetGenerateOverlapEvents(false);
		Phone->SetCastShadow(false);
		Phone->LightingChannels.bChannel1 = true;
		Phone->RegisterComponent();
		Phone->AttachToComponent(Player->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
		StreetPhone = Phone;
		// his play, Nov 15 evening: "it needs a little emission, it's a phone screen": a lit face over the screen side
		// (the phone's own frame: screen toward +X, 0.8 by 7.1 by 14.6 cm about its middle), dim and cool
		static UStaticMesh* Face = []() { UStaticMesh* Found = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (Found) { Found->AddToRoot(); } return Found; }();
		static UMaterialInterface* Lit = []() { UMaterialInterface* Found = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Look/MI_Glow_Cold.MI_Glow_Cold"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (Found) { Found->AddToRoot(); } return Found; }();
		if (Face && Lit)
		{
			UStaticMeshComponent* Screen = NewObject<UStaticMeshComponent>(Player);
			Screen->SetStaticMesh(Face);
			Screen->SetMaterial(0, Lit);
			Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Screen->SetGenerateOverlapEvents(false);
			Screen->SetCastShadow(false);
			Screen->RegisterComponent();
			Screen->AttachToComponent(Phone, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
			Screen->SetRelativeLocation(FVector(0.46f, 0.0f, 0.4f));
			Screen->SetRelativeScale3D(FVector(0.002f, 0.062f, 0.128f));
		}
	}
	PhoneEndAt = -1.0f;
	bPhoneClicked = false;
	Player->EnsureClip(TEXT("Vid_ClydePhoneEnd"));   // a clip plays only once it is loaded
	if (Player->EnsureClip(TEXT("Vid_ClydePhoneTalk")))
	{
		Player->PlayClip(TEXT("Vid_ClydePhoneTalk"), 0.3f, 0.3f, true, true);
	}
	return true;
}

bool AACDirector::TickStreet(float Step)
{
	if (!bStreet)
	{
		return false;
	}
	AACPlayer* Player = Accused();
	const AActor* Door = Find(TEXT("Mark_StreetDoor"));
	if (!Player || !Door)
	{
		bStreet = false;
		return false;
	}
	StreetClock += Step;
	// the bus pulls away once the street has come up out of the dark, and is gone into the night at the street's mouth
	if (AActor* Bus = Find(TEXT("StreetBus")); Bus && GBusHomeKnown && !Bus->IsHidden())
	{
		const float Going = FMath::Max(0.0f, StreetClock - 1.6f);
		static bool bTyres = false;
		if (Going <= 0.0f)
		{
			bTyres = false;
		}
		else if (!bTyres)
		{
			bTyres = true;
			const FName Wet = FirstSound(this, { TEXT("car_wet") });
			if (!Wet.IsNone())
			{
				UACSoundBank::Play(this, Wet, 0.55f, 0.8f);   // its tyres on the wet road as it moves off
			}
		}
		const float Along = 0.5f * 190.0f * Going * Going;   // pulling away: a gentle start, then gone
		Bus->SetActorLocation(GBusHome.GetLocation() + GBusHome.GetRotation().GetForwardVector() * Along);
		if (Along > 4200.0f)
		{
			Bus->SetActorHiddenInGame(true);
		}
	}
	Hint = StreetClock < 9.0f ? TEXT("W A S D walk   MOUSE look   SHIFT hurry") : TEXT("");
	// his play, Nov 15: "in the street I need to know where my house is, so that I don't get distracted into other
	// places or lose my way": the mark the hall uses for the stair, over his own door, all the way there
	if (GStreetDoorAt < 0.0)
	{
		GoalMarker = Door->GetActorLocation() + FVector(0, 0, 230.0f);
		GoalLabel = TEXT("Home");
	}
	else
	{
		GoalMarker = FVector::ZeroVector;
		GoalLabel.Reset();
	}
	// the drains breathe steam into the lamplight (his play, Nov 15: "little particle effects"), a puff each 0.6 s
	{
		static UNiagaraSystem* Steam = []() { UNiagaraSystem* Found = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Steam.NS_Steam"), nullptr, LOAD_NoWarn | LOAD_Quiet); if (Found) { Found->AddToRoot(); } return Found; }();
		static double NextPuff = 0.0;
		const double NowPuff = FPlatformTime::Seconds();
		if (Steam && (NowPuff >= NextPuff || NextPuff - NowPuff > 5.0))
		{
			NextPuff = NowPuff + 0.6;
			for (const TCHAR* Drain : { TEXT("Mark_StreetDrain_A"), TEXT("Mark_StreetDrain_B") })
			{
				if (const AActor* Mark = Find(Drain))
				{
					UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Steam, Mark->GetActorLocation(), FRotator(90.0f, 0.0f, 0.0f));
				}
			}
		}
	}

	// the call: one line at a time, never over itself; a line with no recording yet is shown for its reading time
	if (StreetLine <= StreetLines && StreetClock >= StreetNextAt && !UACSoundBank::IsSpeaking(this) && GetWorld()->GetAudioTimeSeconds() >= VoiceEndsAt)
	{
		if (StreetLine < StreetLines)
		{
			const FStreetLine& Row = StreetCall[StreetLine];
			float Hold = FMath::Max(1.6f, FCString::Strlen(Row.Words) * CVarACStreetReadRate.GetValueOnGameThread());
			if (UACSoundBank::Exists(this, Row.Voice))
			{
				Speak(Row.Who, Row.Words, Row.Voice);
				Hold = UACSoundBank::Duration(this, Row.Voice);
			}
			else
			{
				Say(Row.Who, Row.Words);
			}
			const float Gap = CVarACStreetCallGap.GetValueOnGameThread();
			const bool bClyde = FCString::Strcmp(Row.Who, TEXT("CLYDE")) == 0;
			StreetNextAt = StreetClock + Hold + (bClyde ? Gap * 0.67f : Gap);
			if (StreetLine == 4)
			{
				StreetNextAt += 0.4f;   // a beat before "I won't do it. No matter what."
			}
			if (StreetLine == StreetLines - 1)
			{
				StreetNextAt = StreetClock + Hold + 0.3f;   // "We won't." and the click
			}
		}
		else
		{
			// he cuts the call; the rest of the walk is the street's. He lowers the phone, looks at it, ends it (the click,
			// below, as he looks) and pockets it.
			Player->PlayClip(TEXT("Vid_ClydePhoneEnd"), 0.15f, 0.45f, false, true);
			PhoneEndAt = StreetClock;
			bPhoneClicked = false;
			ClearText();
			StreetNextAt = StreetClock;   // from here: when the call ended
		}
		++StreetLine;
	}

	// the phone in his hand (ac.PhoneAt, ac.PhoneTurn); the call ends as he looks at it, and the phone goes into his pocket
	if (UStaticMeshComponent* Phone = StreetPhone.Get())
	{
		const FVector Turn = ACStreetVec(CVarACPhoneTurn.GetValueOnGameThread());
		Phone->SetRelativeLocationAndRotation(ACStreetVec(CVarACPhoneAt.GetValueOnGameThread()), FRotator(Turn.X, Turn.Y, Turn.Z));
		if (PhoneEndAt >= 0.0f && !bPhoneClicked && StreetClock - PhoneEndAt >= 1.0f)
		{
			bPhoneClicked = true;
			const FName Click = FirstSound(this, { TEXT("phone_hangup"), TEXT("sfx_s_hangup") });
			if (!Click.IsNone())
			{
				UACSoundBank::Play(this, Click, 0.6f);
			}
		}
		if (PhoneEndAt >= 0.0f && StreetClock - PhoneEndAt >= 2.35f)
		{
			UACSoundBank::Play(this, TEXT("cloth"), 0.45f);   // his play, Nov 15 evening: putting it away "needs sfx"
			TArray<USceneComponent*> Lit;
			Phone->GetChildrenComponents(true, Lit);
			for (USceneComponent* Part : Lit) { Part->DestroyComponent(); }   // its screen with it
			Phone->DestroyComponent();   // in the pocket
			StreetPhone.Reset();
		}
	}

	// the walk ends at his door: the night cuts in once the call is over and a breath has passed (a door reached
	// early, at a run, waits for the refusal; the self-play goes in once the call is over)
	const bool bCallDone = StreetLine > StreetLines && StreetClock >= StreetNextAt + CVarACStreetDoorHold.GetValueOnGameThread();
	const bool bAtDoor = FVector::Dist2D(Player->GetActorLocation(), Door->GetActorLocation()) < CVarACStreetDoor.GetValueOnGameThread();
	// his play, Nov 15: he opens his own door (F), and comes in by the front door to walk the hall to the kitchen,
	// not set down inside it. The test hand goes straight in, as before.
	bool bOpens = false;
	if (bCallDone && bAtDoor && !bAutoPlay && GStreetDoorAt < 0.0)
	{
		bOpens = Pressed(TEXT("F  open the door"));
	}
	else if (Prompt == TEXT("F  open the door"))
	{
		Prompt.Reset();
		bWaitingForButton = false;
	}
	// His play, Nov 15 evening, twice: "let me open the door, walk inside, then close the door automatically" (the cut to
	// black on F was "teleporting"). F swings his oak door in; the house's own shell stops nobody while it stands open,
	// so he walks up the step and into the dark hall himself; a stride past the sill the door swings shut behind him,
	// and on its slam the picture is the hall's (the hall's front door is shut and solid: there is no way back out).
	const double DoorNow = FPlatformTime::Seconds();
	AActor* Leaf = Find(TEXT("StreetDoorLeaf"));
	if (bOpens)
	{
		GStreetDoorAt = DoorNow;
		GStreetDoorShutAt = -1.0;
		const FName Opening = FirstSound(this, { TEXT("door") });
		if (!Opening.IsNone())
		{
			UACSoundBank::Play(this, Opening, 0.5f, 1.05f);
		}
		GoalLabel.Reset();
		Hint.Reset();
		for (const TCHAR* Let : { TEXT("StreetHomeHouse"), TEXT("StreetDoorLeaf"), TEXT("StreetDoorDark") })
		{
			if (AActor* Through = Find(Let))
			{
				Through->SetActorEnableCollision(false);
			}
		}

	}
	bool bWalkedIn = false;
	if (GStreetDoorAt >= 0.0)
	{
		const float Open = static_cast<float>(DoorNow - GStreetDoorAt);
		const float Inside = static_cast<float>(Player->GetActorLocation().X - Door->GetActorLocation().X);   // the house is +X of its door
		// the moment he is through the doorway the picture is the hall's, on the slam of the door behind him (holding the
		// camera on the step showed the generated house's empty inside for a second)
		// (his play, Nov 15 night: the generated house's own painted door stands right behind the oak one, so the hall
		// built behind it could not be seen: "I opened the door, and I see another door, paler". The doorway is dark
		// again, and as he steps into it the picture goes down and comes up in the hall, the door shut behind him.)
		bWalkedIn = Inside > -22.0f;
		if (AActor* Dark = Find(TEXT("StreetDoorDark")); Dark && Open > 0.15f && Dark->IsHidden())
		{
			Dark->SetActorHiddenInGame(false);
		}
		const float Swing = FMath::InterpEaseOut(0.0f, 1.0f, FMath::Clamp(Open / 0.7f, 0.0f, 1.0f), 2.0f);
		if (Leaf)
		{
			Leaf->SetActorRotation(FRotator(0.0f, 84.0f * Swing, 0.0f));   // out on its hinge, over the step (the painted wall is behind it)
		}
		if (!bWalkedIn)
		{
			return true;   // his walk in is his own
		}
	}
	if (bCallDone && (bWalkedIn || bAutoPlay))
	{
		GStreetDoorAt = -1.0;
		if (bWalkedIn)
		{
			const FName Slam = FirstSound(this, { TEXT("door") });
			if (!Slam.IsNone())
			{
				UACSoundBank::Play(this, Slam, 0.6f, 0.82f);   // shut behind him: the cut is on the slam
			}
		}
		bStreet = false;
		ClearText();
		Hint.Reset();
		GoalLabel.Reset();
		if (UNiagaraComponent* RainNow = StreetRain.Get())
		{
			RainNow->DestroyComponent();   // indoors
		}
		StreetRain.Reset();
		if (UStaticMeshComponent* PhoneNow = StreetPhone.Get())
		{
			UACSoundBank::Play(this, TEXT("cloth"), 0.45f);
			TArray<USceneComponent*> Lit;
			PhoneNow->GetChildrenComponents(true, Lit);
			for (USceneComponent* Part : Lit) { Part->DestroyComponent(); }
			PhoneNow->DestroyComponent();   // pocketed on the step if he was quick to the door
		}
		StreetPhone.Reset();
		const bool bFront = !bAutoPlay && Find(TEXT("Mark_HomeFront")) != nullptr;
		Place(Player, bFront ? TEXT("Mark_HomeFront") : TEXT("Mark_HomeEnter"));
		bHomeEntering = bFront;
		Player->ResetForTake(Player->GetActorTransform());
		if (AACGameMode* GameMode = GetWorld()->GetAuthGameMode<AACGameMode>())
		{
			GameMode->SetCheckpoint(Player->GetActorTransform());
		}
		CutToPlayer();
		if (bAutoPlay || !bFront)
		{
			const FName DoorSound = FirstSound(this, { TEXT("door") });
			if (!DoorSound.IsNone())
			{
				UACSoundBank::Play(this, DoorSound, 0.5f);
			}
		}
		else
		{
			Black = 1.0f;
			GHomeFadeAt = FPlatformTime::Seconds();   // the hall comes up out of the doorway's dark (TickStreetFades)
		}
		StepIndex = 0;
		StepTime = 0.0f;
		BeatClock = 0.0f;
		bHomeMusicOut = false;
		Score();   // the kitchen's music and room
	}
	return true;
}

// The hall coming up after his front door (GHomeFadeAt), and the street coming up out of the court's black: called each
// tick by the director before the beat's own step (TickBeat).
void AACDirector::TickStreetFades()
{
	if (GHomeFadeAt >= 0.0)
	{
		const float Since = static_cast<float>(FPlatformTime::Seconds() - GHomeFadeAt);
		Black = 1.0f - FMath::Clamp((Since - 0.15f) / 0.6f, 0.0f, 1.0f);
		// (the door's slam is played on the cut itself, when he steps into the dark: one slam, not two)
		if (Since >= 0.8f)
		{
			GHomeFadeAt = -1.0;
			Black = 0.0f;
		}
	}
	if (bStreet)
	{
		const float Fade = CVarACStreetFadeIn.GetValueOnGameThread();
		if (Fade > 0.0f && StreetClock < 0.1f + Fade && GStreetDoorAt < 0.0)
		{
			Black = 1.0f - FMath::Clamp((StreetClock - 0.1f) / Fade, 0.0f, 1.0f);   // from the slate's clap, no second wait in the dark
		}
	}
}
