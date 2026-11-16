#include "ACCharge.h"

#include "ACCombatSubsystem.h"
#include "ACCrowd.h"
#include "ACDirector.h"
#include "ACFighter.h"
#include "ACHUD.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/DecalComponent.h"
#include "ACAnim.h"
#include "Engine/PostProcessVolume.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "ACPoses.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "ACExtra.h"
#include "ACPlayer.h"
#include "ACSoundBank.h"
#include "CanvasItem.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Components/LocalLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/PhysicsSettings.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

// The feel numbers are his (CLAUDE.md: "give him console variables, not your guess"). Defaults are the lane's best.
static TAutoConsoleVariable<int32> CVarChargeVent(TEXT("ac.ChargeVent"), 1,
	TEXT("The last charge. 1: the vent (he moves and kills freely; lane/charge). 0: the montage of presses (the fallback)."));
static TAutoConsoleVariable<float> CVarChargeStep(TEXT("ac.ChargeStep"), 720.0f,
	TEXT("How far the step reaches for a figure to go through, cm."));
static TAutoConsoleVariable<float> CVarChargeStepTime(TEXT("ac.ChargeStepTime"), 0.13f,
	TEXT("Seconds the step takes at full reach (shorter steps are quicker)."));
static TAutoConsoleVariable<float> CVarChargeStepPast(TEXT("ac.ChargeStepPast"), 110.0f,
	TEXT("How far past the figure the step carries him, cm (through it, not up to it)."));
static TAutoConsoleVariable<float> CVarChargeCooldown(TEXT("ac.ChargeCooldown"), 0.5f,
	TEXT("Seconds before a step that killed nothing can be taken again. A kill gives the step back at once."));
static TAutoConsoleVariable<float> CVarChargeHitstop(TEXT("ac.ChargeHitstop"), 0.11f,
	TEXT("Seconds the game freezes on a knife kill (the heaviest in the game). Shots take 40% of it."));
static TAutoConsoleVariable<float> CVarChargeChainWindow(TEXT("ac.ChargeChainWindow"), 3.0f,
	TEXT("Seconds between kills before the chain lapses (a hit ends it at once)."));
static TAutoConsoleVariable<float> CVarChargeRank(TEXT("ac.ChargeRank"), 1400.0f,
	TEXT("The long step (hold the left button and let go): how far, cm. Every figure on the line is cut."));
static TAutoConsoleVariable<float> CVarChargeHold(TEXT("ac.ChargeHold"), 0.38f,
	TEXT("Seconds the left button is held for the long step."));
static TAutoConsoleVariable<float> CVarChargeArm(TEXT("ac.ChargeArm"), 260.0f,
	TEXT("The camera's arm in the hall, cm (the other fights use ac.CamArm)."));
static TAutoConsoleVariable<float> CVarChargeSide(TEXT("ac.ChargeSide"), 55.0f,
	TEXT("The camera's offset to his side in the hall, cm."));
static TAutoConsoleVariable<float> CVarChargeTell(TEXT("ac.ChargeTell"), 0.8f,
	TEXT("Seconds a drawn gun shows its line of light before it fires (shortens a little as the count rises)."));
static TAutoConsoleVariable<float> CVarChargeParry(TEXT("ac.ChargeParry"), 0.3f,
	TEXT("Seconds the knife's guard (Space) stays live: a shot or blow that meets it goes back to its owner."));
static TAutoConsoleVariable<int32> CVarChargeAlive(TEXT("ac.ChargeAlive"), 113,
	TEXT("How many of the firm stand in the hall at once (113: all of them, from the start; his note after playing). Lower: the rest come in as they fall."));
static TAutoConsoleVariable<float> CVarChargeSpot(TEXT("ac.ChargeSpot"), 2600.0f,
	TEXT("The follow spot on him in the hall, candelas (0: off). The hall is dark between its lamps; the film keeps its star lit."));
static TAutoConsoleVariable<int32> CVarChargeRagdoll(TEXT("ac.ChargeRagdoll"), 1,
	TEXT("1: a body killed in the hall falls by physics, thrown along the blow. 0: a fall clip and a slide along the blow."));
static TAutoConsoleVariable<int32> CVarChargeFlourish(TEXT("ac.ChargeFlourish"), 15,
	TEXT("Every this many kills without being hit, the knife is ready: the next step's kill becomes a flourish (time slows, he cuts all round him). 0: never."));
static TAutoConsoleVariable<float> CVarChargeFlourishReach(TEXT("ac.ChargeFlourishReach"), 340.0f,
	TEXT("How far round him the flourish cuts, cm."));
static TAutoConsoleVariable<int32> CVarChargeAutoParry(TEXT("ac.ChargeAutoParry"), 1,
	TEXT("1: anything that would hit him he knocks aside by himself (his note, Nov 14); a Space timed to the white line still sends a bullet back. 0: a hit costs the chain and a stagger."));
static TAutoConsoleVariable<float> CVarChargeNudge(TEXT("ac.ChargeNudge"), 1.0f,
	TEXT("The 114: how hard the dead on the floor are thrown aside when he dashes or steps through them, or a blast passes (0: they lie still)."));
static TAutoConsoleVariable<float> CVarChargeLampSparks(TEXT("ac.ChargeLampSparks"), 1.0f,
	TEXT("The 114: a dying lamp pops and rains sparks to the floor (0: it only stutters out)."));
static TAutoConsoleVariable<float> CVarChargeEndShot(TEXT("ac.ChargeEndShot"), 1.0f,
	TEXT("The 114: as the last one falls the camera drops low beside him for the beat before the judge (0: his camera stays)."));
static TAutoConsoleVariable<float> CVarChargeTellLines(TEXT("ac.ChargeTellLines"), 0.0f,
	TEXT("The 114: 1 draws the old line of light from each drawn gun to him; 0 (his family's note) only a glint at the muzzle as it is about to fire."));
static TAutoConsoleVariable<float> CVarChargeKillBeat(TEXT("ac.ChargeKillBeat"), 0.3f,
	TEXT("The 114: seconds after a kill before the next cut can start (a press in it waits for it); 0: the kill gives the cut back at once."));
static TAutoConsoleVariable<float> CVarChargePress(TEXT("ac.ChargePress"), 0.25f,
	TEXT("The 114: how far the camera rides back and up in a press of them (1: the old 170 cm back and 110 up; his play: the camera went so high he could not see what Clyde was doing)."));
static TAutoConsoleVariable<float> CVarChargeBleed(TEXT("ac.ChargeBleed"), 1.0f,
	TEXT("The 114: how much blood a kill throws (1: his 'a lot more'; 0.35: the old amount). Brief, and nothing stays."));
static TAutoConsoleVariable<int32> CVarChargeMono(TEXT("ac.ChargeMono"), 1,
	TEXT("The 141 in black and white, only the blood red (his play, Nov 14 night); 0: in colour as before. Read when the scene begins."));
static TAutoConsoleVariable<float> CVarChargeStainLife(TEXT("ac.ChargeStainLife"), 10.0f,
	TEXT("The 141: seconds the blood on the floor stays before it fades (rule 4, Teen: blood is brief; his ask was 'stay')."));
static TAutoConsoleVariable<float> CVarChargeSlashLife(TEXT("ac.ChargeSlashLife"), 0.2f, TEXT("The 141: seconds a cut's crescent stays on the screen."));
static TAutoConsoleVariable<int32> CVarChargeCamSmart(TEXT("ac.ChargeCamSmart"), 1,
	TEXT("The 141's camera reads the fight: closer when he chases, back when they press round him, led ahead toward where he goes and where they are, a longer lens (0: the old fixed rig)."));
static TAutoConsoleVariable<float> CVarChargeLens(TEXT("ac.ChargeLens"), 70.0f,
	TEXT("The 141's lens, degrees, before a crowd widens it a little (the game's default is 78)."));
static TAutoConsoleVariable<float> CVarChargeLead(TEXT("ac.ChargeLead"), 1.0f,
	TEXT("How far the 141's camera leads ahead of him (0: centred on him)."));
static TAutoConsoleVariable<int32> CVarChargeFlashStep(TEXT("ac.ChargeFlashStep"), 1,
	TEXT("The 141's Shift: to whoever is in the middle of the picture, at any distance, cutting them and anyone in the line (0: the dash where he is moving)."));
static TAutoConsoleVariable<float> CVarChargeSuperCooldown(TEXT("ac.ChargeSuperCooldown"), 15.0f,
	TEXT("The 141's Q: seconds before his fury comes back."));
static TAutoConsoleVariable<float> CVarChargeHisLight(TEXT("ac.ChargeHisLight"), 700.0f,
	TEXT("The 114: the small light that rides with him on the lens side, figures only, candelas (0: none)."));
static TAutoConsoleVariable<int32> CVarChargeDashCut(TEXT("ac.ChargeDashCut"), 1,
	TEXT("The 114: the dash passes through up to four of them in its line and cuts each; they stand a moment and fall together (0: the dash only moves him, stopping at a body)."));
static TAutoConsoleVariable<float> CVarChargeDash(TEXT("ac.ChargeDash"), 650.0f,
	TEXT("How far a press of Shift dashes him, cm (held, he runs). 0: no dash."));
static TAutoConsoleVariable<int32> CVarChargeBlood(TEXT("ac.ChargeBlood"), 1,
	TEXT("1: a brief spray on a blade's kill, as in the other fights (the drops on the floor gone in three seconds: nothing stays). 0: none (the white stroke only)."));
static TAutoConsoleVariable<int32> CVarChargeKnifeRight(TEXT("ac.ChargeKnifeRight"), 1,
	TEXT("1: in the hall his knife is in his right hand, point first, the hand his cuts swing (the pistol takes it for a shot). 0: as in the other fights, the knife in his left."));
static TAutoConsoleVariable<float> CVarChargeMore(TEXT("ac.ChargeMore"), 1.4f,
	TEXT("The 141: bodies in the hall for each one on the count (his play: the fight ends too soon). The count still ends at 141 on the last of them."));
static TAutoConsoleVariable<int32> CVarChargeRounds(TEXT("ac.ChargeRounds"), 6,
	TEXT("Rounds in the pistol in the hall. Each knife kill puts one back."));

namespace
{
	// Full length, never to the knees: a body kneeling reads as pleading (the brief: nobody cowers or pleads).
	const TCHAR* const Falls[] = { TEXT("Death_A"), TEXT("Death_B"), TEXT("Fall_Back") };
	TWeakObjectPtr<AACCharge> GCurrent;

	/** A light's intensity, set only when it changes (setting it every frame re-sent every light to the renderer). */
	void SetLit(ULightComponent* Light, float Value)
	{
		if (Light && !FMath::IsNearlyEqual(Light->Intensity, Value, 0.5f))
		{
			Light->SetIntensity(Value);
		}
	}

	float CVarF(const TCHAR* Name, float Fallback)
	{
		const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name);
		return Var ? Var->GetFloat() : Fallback;
	}

	float Ease(float A) { A = FMath::Clamp(A, 0.0f, 1.0f); return 1.0f - (1.0f - A) * (1.0f - A) * (1.0f - A); }
}

AACCharge::AACCharge()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;   // after his own tick: the hall's camera arm is set over his
	SetActorTickEnabled(true);
}

bool AACCharge::IsVent()
{
	return CVarChargeVent.GetValueOnGameThread() != 0;
}

AACCharge* AACCharge::Get(const UObject* WorldContext)
{
	AACCharge* Charge = GCurrent.Get();
	if (!Charge || !WorldContext || Charge->GetWorld() != WorldContext->GetWorld() || Charge->IsActorBeingDestroyed())
	{
		return nullptr;
	}
	return Charge;
}

AACCharge* AACCharge::Begin(AActor* InDirector, AACPlayer* InPlayer, const AActor* Start, const AActor* End)
{
	if (!InDirector || !InPlayer || !Start || !End)
	{
		return nullptr;
	}
	if (AACCharge* Old = Get(InDirector))
	{
		Old->Destroy();
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AACCharge* Charge = InDirector->GetWorld()->SpawnActor<AACCharge>(AACCharge::StaticClass(), Start->GetActorTransform(), Params);
	if (Charge)
	{
		GCurrent = Charge;
		Charge->Setup(InDirector, InPlayer, Start, End);
	}
	return Charge;
}

double AACCharge::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void AACCharge::Setup(AActor* InDirector, AACPlayer* InPlayer, const AActor* Start, const AActor* End)
{
	Director = InDirector;
	Player = InPlayer;
	Origin = Start->GetActorLocation();
	Forward = (End->GetActorLocation() - Origin).GetSafeNormal2D();
	Right = FVector::CrossProduct(FVector::UpVector, Forward);
	Length = FVector::Dist2D(End->GetActorLocation(), Origin);
	FloorZ = Origin.Z;
	Rounds = CVarChargeRounds.GetValueOnGameThread();
	bAuto = FParse::Param(FCommandLine::Get(), TEXT("ACAutoPlay"));
	if (IConsoleVariable* Auto = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.AutoPlay")))
	{
		bAuto = bAuto || Auto->GetInt() != 0;
	}
	AddTickPrerequisiteActor(InPlayer);

	// He comes in with the knife and the pistol, as in every fight. Nothing can kill him here.
	InPlayer->ResetForTake(FTransform(Forward.Rotation(), FVector(Origin.X, Origin.Y, InPlayer->GetActorLocation().Z)));
	InPlayer->UnlockPose();
	InPlayer->SetAgency(EACAgency::Fight);
	InPlayer->UseTool(EACTool::Knife);
	InPlayer->bGunAllowed = false;   // the charge fires his pistol itself; the fight HUD's rounds give way to the scene's own
	InPlayer->bMeterEnabled = false;
	for (const TCHAR* Clip : { TEXT("Atk_Riposte"), TEXT("Atk_Sweep"), TEXT("Atk_Heavy"), TEXT("Atk_Cut"), TEXT("Atk_Thrust"), TEXT("Deflect_Knife"),
		TEXT("Hit_Heavy"), TEXT("Pistol_Fire"), TEXT("Pistol_Aim"), TEXT("Dodge_L"), TEXT("Dodge_R"), TEXT("Dodge_B") })
	{
		InPlayer->EnsureClip(Clip);   // his hands in the hall: every clip the charge asks for, loaded before it does
	}
	SavedMaxHealth = InPlayer->MaxHealth;
	InPlayer->MaxHealth = 0;         // no health marks: nothing here can kill him

	// The montage's crowd stands down; the firm is spawned fresh.
	for (TActorIterator<AACExtra> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("Crowd")) && !It->IsA<AACCrowd>())
		{
			It->SetActorHiddenInGame(true);
			It->SetActorEnableCollision(false);
			HiddenExtras.Add(*It);
		}
	}

	// The hall's lamps (hung high, 560 cm and up), in order down the hall: they die behind him.
	for (TActorIterator<ALight> It(GetWorld()); It; ++It)
	{
		// A point light, or a cone pointing straight down (the bench's key is a cone at an angle and stays out).
		if (!It->IsA<APointLight>() && !(It->IsA<ASpotLight>() && It->GetActorForwardVector().Z < -0.95f))
		{
			continue;
		}
		const FVector At = It->GetActorLocation();
		const FVector Local = At - Origin;
		const float Along = FVector::DotProduct(Local, Forward);
		const float Across = FVector::DotProduct(Local, Right);
		if (At.Z - FloorZ >= 560.0f && Along > -600.0f && Along < Length + 800.0f && FMath::Abs(Across) < 2200.0f)
		{
			if (ULocalLightComponent* Light = Cast<ULocalLightComponent>(It->GetLightComponent()))
			{
				FLamp Lamp;
				Lamp.Light = *It;
				Lamp.Base = Light->Intensity;
				Lamp.Along = Along;
				Lamp.bShadows = Light->CastShadows;
				// Seven cube shadow maps over a hundred skinned bodies overflowed the shadow pass: the follow spot
				// keeps the shadows that matter (his and those close to him); the hall's lamps light without.
				Light->SetCastShadows(false);
				Lamps.Add(Lamp);
			}
		}
	}

	// The hall's pillars: tall and thin. One between his camera and him is lifted out while it is (as the film's walls are).
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		FVector Centre, Extent;
		It->GetActorBounds(false, Centre, Extent);
		const FVector Local = Centre - Origin;
		const float Along = FVector::DotProduct(Local, Forward);
		if (Extent.Z > 300.0f && Extent.X < 60.0f && Extent.Y < 60.0f && Along > -800.0f && Along < Length + 800.0f
			&& FMath::Abs(FVector::DotProduct(Local, Right)) < 2200.0f)
		{
			Pillars.Add(*It);
		}
	}
	// How wide the hall is (it was 15 m; his note after playing: big enough for all of them at once): from its walls,
	// past the pillars and the bodies, a little in from the nearer side.
	{
		FCollisionQueryParams Query(SCENE_QUERY_STAT(ACChargeHall), false, this);
		Query.AddIgnoredActor(InPlayer);
		for (const TWeakObjectPtr<AStaticMeshActor>& Pillar : Pillars) { Query.AddIgnoredActor(Pillar.Get()); }
		for (TActorIterator<ACharacter> It(GetWorld()); It; ++It) { Query.AddIgnoredActor(*It); }
		float Nearest = 3000.0f;
		for (const float Along : { 1000.0f, Length * 0.5f, Length - 800.0f })
		{
			for (const float Side : { 1.0f, -1.0f })
			{
				const FVector From = Origin + Forward * Along + FVector(0, 0, 150.0f);
				FHitResult Wall;
				if (GetWorld()->LineTraceSingleByObjectType(Wall, From, From + Right * Side * 3000.0f, FCollisionObjectQueryParams(ECC_WorldStatic), Query))
				{
					Nearest = FMath::Min(Nearest, Wall.Distance);
				}
			}
		}
		HalfWidth = FMath::Clamp(Nearest - 130.0f, 400.0f, 2500.0f);
	}

	// A flash where a body is cut (warm, short, it lights the faces round it).
	// Black and white, the blood the only colour (his play: "can we make this scene black and white? And the only color
	// is the blood in red"). On for the hall and the dream judge; the real court comes back in colour.
	if (CVarChargeMono.GetValueOnGameThread() != 0)
	{
		MonoBlood = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Charge/NS_ChargeBlood.NS_ChargeBlood"));
		UMaterialInterface* Grey = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Charge/M_ChargeMono.M_ChargeMono"));
		if (MonoBlood && Grey)
		{
			FActorSpawnParameters Spawn;
			Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Mono = GetWorld()->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, Spawn);
			if (Mono)
			{
				Mono->bUnbound = true;
				Mono->Priority = 50.0f;
				Mono->BlendWeight = 1.0f;
				Mono->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.0f, Grey));
			}
		}
		else
		{
			MonoBlood = nullptr;
		}
	}
	if (UMaterialInterface* Floor = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Charge/M_ChargeStain.M_ChargeStain")))
	{
		StainMat = UMaterialInstanceDynamic::Create(Floor, this);
		StainMat->SetVectorParameterValue(TEXT("Blood"), Mono ? FLinearColor(0.0f, 3.0f, 0.0f) : FLinearColor(0.4f, 0.015f, 0.012f));
	}
	KillLight = NewObject<UPointLightComponent>(this, TEXT("KillLight"));
	KillLight->SetMobility(EComponentMobility::Movable);
	KillLight->SetupAttachment(GetRootComponent());
	KillLight->SetUsingAbsoluteLocation(true);
	KillLight->RegisterComponent();
	KillLight->SetIntensityUnits(ELightUnits::Candelas);
	KillLight->SetIntensity(0.0f);
	KillLight->SetAttenuationRadius(650.0f);
	KillLight->SetLightColor(FLinearColor(1.0f, 0.55f, 0.42f));
	KillLight->SetCastShadows(false);

	// His own light: the follow spot casts shadows, so in a press he stood in theirs (and after a dash it is still
	// catching up). A small warm light rides with him on the lens side, for figures only (lighting channel 1, as the
	// hall's kickers): he and whoever is next to him always read.
	HisLight = NewObject<UPointLightComponent>(this, TEXT("HisLight"));
	HisLight->SetMobility(EComponentMobility::Movable);
	HisLight->SetupAttachment(GetRootComponent());
	HisLight->SetUsingAbsoluteLocation(true);
	HisLight->RegisterComponent();
	HisLight->SetIntensityUnits(ELightUnits::Candelas);
	HisLight->SetIntensity(CVarF(TEXT("ac.ChargeHisLight"), 700.0f));
	HisLight->SetAttenuationRadius(300.0f);   // him and the nearest: at 420 a press round him went chalk white
	HisLight->SetSourceRadius(40.0f);
	HisLight->SetLightColor(FLinearColor(1.0f, 0.82f, 0.72f));
	HisLight->SetCastShadows(false);
	HisLight->SetVolumetricScatteringIntensity(0.0f);
	HisLight->SetLightingChannels(false, true, false);

	// The film's follow spot: a top light that keeps its star lit wherever he goes in the dark hall (and whoever is
	// close enough to him to die).
	FollowSpot = NewObject<USpotLightComponent>(this, TEXT("FollowSpot"));
	FollowSpot->SetMobility(EComponentMobility::Movable);
	FollowSpot->SetupAttachment(GetRootComponent());
	FollowSpot->SetUsingAbsoluteLocation(true);
	FollowSpot->SetUsingAbsoluteRotation(true);
	FollowSpot->RegisterComponent();
	FollowSpot->SetIntensityUnits(ELightUnits::Candelas);
	FollowSpot->SetIntensity(CVarChargeSpot.GetValueOnGameThread());
	FollowSpot->SetLightColor(FLinearColor(1.0f, 0.92f, 0.82f));
	FollowSpot->SetOuterConeAngle(30.0f);
	FollowSpot->SetInnerConeAngle(16.0f);
	FollowSpot->SetAttenuationRadius(1500.0f);
	FollowSpot->SetCastShadows(true);
	FollowSpot->SetVolumetricScatteringIntensity(0.6f);
	FollowSpot->SetLightingChannels(true, true, false);
	FollowSpot->SetWorldLocationAndRotation(InPlayer->GetActorLocation() + FVector(0, 0, 560.0f), FRotator(-90.0f, 0, 0));

	SawnOffMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Charge/SawnOff/SawnOff/StaticMeshes/SM_SawnOff.SM_SawnOff"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	// His word (Nov 14): a katana. Generated (Rodin), fitted to the sword's grip; the old straight sword if it is missing.
	SwordMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Charge/Katana/Katana/StaticMeshes/SM_Katana.SM_Katana"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!SwordMesh)
	{
		SwordMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/Sword/StaticMeshes/SM_Sword.SM_Sword"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	// The hit-stop slows the world to nearly nothing; the solver turned each corrected millimetre over a microsecond step
	// into hundreds of metres a second (bodies thrown kilometres up: measured). While the charge runs a step under a
	// millisecond is not taken: physics holds still in a held frame, as everything else does.
	SavedMinPhysicsStep = GetMutableDefault<UPhysicsSettings>()->MinPhysicsDeltaTime;
	GetMutableDefault<UPhysicsSettings>()->MinPhysicsDeltaTime = 0.001f;
	// One physics asset per figure, made from that figure's own mesh (one body's joints on another's proportions tore
	// the bodies apart and threw them hundreds of metres up: measured).
	static const TCHAR* const Physics[] = { TEXT("/Game/Charge/PA_CrowdMen.PA_CrowdMen"), TEXT("/Game/Charge/PA_CrowdCasual.PA_CrowdCasual"),
		TEXT("/Game/Charge/PA_CrowdWomen.PA_CrowdWomen"), TEXT("/Game/Charge/PA_CrowdPonytail.PA_CrowdPonytail") };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		CrowdPhysics[Index] = LoadObject<UPhysicsAsset>(nullptr, Physics[Index], nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	// Testing, and for him to try each at once: start with a weapon of theirs in hand (ac.ChargeStartArm 1 sword, 2 sawn-off).
	if (const IConsoleVariable* Start = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.ChargeStartArm")); Start && Start->GetInt() > 0)
	{
		StartArm = Start->GetInt();   // taken as the camera comes to him
	}

	// They had no idea he was coming: the hall opens on their talk, and no music. The first kill cuts it dead.
	UACSoundBank::Music(this, NAME_None, 0.0f, 0.4f);
	UACSoundBank::Ambience(this, TEXT("charge_firm"), 0.55f, 0.3f);

	SpawnTableau();
}

FVector AACCharge::HallPoint(float Along, float Across) const
{
	FVector At = Origin + Forward * Along + Right * Across;
	At.Z = FloorZ + 96.0f;
	return At;
}

float AACCharge::AlongOf(const FVector& At) const
{
	return FVector::DotProduct(At - Origin, Forward);
}

FVector AACCharge::ClampToHall(const FVector& At) const
{
	const FVector Local = At - Origin;
	const float Along = FMath::Clamp(FVector::DotProduct(Local, Forward), -150.0f, Length + 120.0f);
	const float Across = FMath::Clamp(FVector::DotProduct(Local, Right), -HalfWidth - 120.0f, HalfWidth + 120.0f);
	FVector Out = Origin + Forward * Along + Right * Across;
	Out.Z = At.Z;
	return Out;
}

AACCrowd* AACCharge::Spawn(const FVector& At, float Yaw, ERole InRole, bool bAlerted, bool bReserve)
{
	UWorld* World = GetWorld();
	const FTransform Where(FRotator(0, Yaw, 0), At);
	AACCrowd* Body = World->SpawnActorDeferred<AACCrowd>(AACCrowd::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Body)
	{
		return nullptr;
	}
	static const TCHAR* const Stands[] = { TEXT("Idle"), TEXT("Watch"), TEXT("Idle"), TEXT("Lean") };
	Body->StartPose = InRole == ERole::Door ? FName(TEXT("Still")) : FName(Stands[FMath::RandRange(0, UE_ARRAY_COUNT(Stands) - 1)]);
	Body->FinishSpawning(Where);
	for (const TCHAR* Clip : { TEXT("Walk_F"), TEXT("Walk_B"), TEXT("Jog_F"), TEXT("Pistol_Aim"), TEXT("Pistol_Fire"), TEXT("Atk_Thrust"), TEXT("Atk_Cut"), TEXT("Hit_Heavy"),
		TEXT("Death_A"), TEXT("Death_B"), TEXT("Fall_Back"), TEXT("Fall_Knees") })
	{
		Body->EnsureClip(Clip);
	}
	// A hundred skinned bodies in the ray-traced scene was 12 ms a frame and over the geometry budget: they are lit
	// and shadowed as usual, and left out of the ray tracing.
	Body->GetMesh()->bVisibleInRayTracing = false;
	// Every standing body animates (one that had not, because it was not on screen, showed its bind pose, arms out);
	// far ones less often. The waiting ones do not tick at all until they come in.
	// Off the picture, nobody animates (114 standing bodies). The bind poses this once caused came from bodies that had
	// never been posed at all: each is posed once now, as it is made.
	Body->GetMesh()->TickAnimation(0.0f, false);
	Body->GetMesh()->RefreshBoneTransforms();
	Body->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Body->GetMesh()->bEnableUpdateRateOptimizations = true;                                                    // far off, less often
	Body->GetMesh()->MarkRenderStateDirty();
	FMind Mind;
	Mind.Body = Body;
	Mind.Role = InRole;
	if (InRole == ERole::Heavy)
	{
		Mind.Health = 2;
		Body->SetActorScale3D(FVector(1.18f));
	}
	Mind.bReserve = bReserve;
	// Feet tick only once it has noticed him (113 movement components ticking for people standing still cost the most).
	Body->GetCharacterMovement()->SetComponentTickEnabled(false);
	if (bReserve)
	{
		Body->SetActorHiddenInGame(true);
		Body->SetActorEnableCollision(false);
		Body->GetCharacterMovement()->SetComponentTickEnabled(false);
		Body->GetMesh()->SetComponentTickEnabled(false);
		// Not paused: a body paused before its first pose came into the hall in its bind pose (arms out). Hidden, it
		// is not rendered, and so not animated (OnlyTickPoseWhenRendered).
	}
	Mind.StateAt = Now();
	if (bAlerted)
	{
		Mind.AlertAt = Now() + FMath::FRandRange(0.05f, 0.35f);
	}
	Minds.Add(Mind);
	Bodies.Add(Body);
	++Spawned;
	return Body;
}

void AACCharge::SpawnTableau()
{
	// They had no idea he was coming: the firm stands about in twos and threes down the hall, talking, unarmed to look
	// at. The last of them waits at the court's doors.
	const int32 Want = FMath::Clamp(CVarChargeAlive.GetValueOnGameThread(), 8, 113);
	// Where they stand: in the pools under the hall's lamps (the opening picture: islands of them across the red floor),
	// the nearest pool first so the first group is close.
	TArray<FVector2D> Pools;
	for (const FLamp& Lamp : Lamps)
	{
		if (const ALight* Light = Lamp.Light.Get(); Light && Lamp.Along > 500.0f && Lamp.Along < Length - 300.0f)
		{
			const float Across = FVector::DotProduct(Light->GetActorLocation() - Origin, Right);
			Pools.Add(FVector2D(Lamp.Along, FMath::Clamp(Across, -HalfWidth + 150.0f, HalfWidth - 150.0f)));
		}
	}
	if (Pools.Num() == 0)
	{
		for (float Along = 800.0f; Along < Length - 300.0f; Along += 800.0f)
		{
			Pools.Add(FVector2D(Along, 0.0f));
		}
	}
	Pools.Sort([](const FVector2D& A, const FVector2D& B) { return A.X + FMath::Abs(A.Y) * 0.5f < B.X + FMath::Abs(B.Y) * 0.5f; });
	int32 Placed = 0;
	int32 Turn = 0;
	while (Placed < Want && Turn < 400)
	{
		const FVector2D Pool = Pools[Turn % Pools.Num()];
		++Turn;
		const int32 Group = FMath::Min(FMath::RandRange(2, 5), Want - Placed);
		// round the lamp, not under it: one group a little to each side of it as the turns come round
		const float Angle0 = FMath::FRandRange(0.0f, 2.0f * PI);
		const float Off = Turn <= Pools.Num() ? FMath::FRandRange(0.0f, 120.0f) : FMath::FRandRange(220.0f, 380.0f);
		const FVector Centre = HallPoint(Pool.X + FMath::Cos(Angle0) * Off, FMath::Clamp(Pool.Y + FMath::Sin(Angle0) * Off, -HalfWidth + 100.0f, HalfWidth - 100.0f));
		for (int32 Member = 0; Member < Group; ++Member)
		{
			const float Angle = (2.0f * PI * Member) / Group + FMath::FRandRange(-0.4f, 0.4f);
			const FVector At = Centre + (Forward * FMath::Cos(Angle) + Right * FMath::Sin(Angle)) * FMath::FRandRange(70.0f, 115.0f);
			const float Yaw = (Centre - At).GetSafeNormal2D().Rotation().Yaw;   // facing in: talking
			// The first group he reaches has a sword among them: the first one is his early.
			const bool bArms = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.ChargeArms")) && IConsoleManager::Get().FindConsoleVariable(TEXT("ac.ChargeArms"))->GetInt() != 0;
			const ERole Kind = (Turn == 1 && Member == 0 && bArms) ? ERole::Sword : PickRole(FMath::Clamp(AlongOf(At) / FMath::Max(Length, 1.0f), 0.0f, 1.0f));
			if (Spawn(At, Yaw, Kind, false))
			{
				Minds.Last().Talk = Centre;
				++Placed;
			}
		}
	}
	// The one at the doors.
	if (Spawn(HallPoint(Length - 140.0f, 0.0f), (-Forward).Rotation().Yaw, ERole::Door, false))
	{
		DoorIndex = Minds.Num() - 1;
	}
	// The rest are made now, under the opening shot (a body made mid-fight cost a 90 ms hitch), and wait out of sight.
	Total = FMath::Max(AACDirector::CountFour, FMath::RoundToInt(AACDirector::CountFour * FMath::Max(CVarChargeMore.GetValueOnGameThread(), 1.0f)));
	while (Spawned < Total)
	{
		if (!Spawn(HallPoint(-300.0f, 0.0f) - FVector(0, 0, 3000.0f), 0.0f, ERole::Gun, true, true))
		{
			break;
		}
	}
	BeganReal = FPlatformTime::Seconds();
	if (FParse::Param(FCommandLine::Get(), TEXT("ACChargeProfile")) && GEngine)
	{
		GEngine->Exec(GetWorld(), TEXT("csvprofile frames=900"));   // testing: where the frame goes in the hall
	}
}

void AACCharge::Reinforce()
{
	// They keep coming, out of the dark around him (ahead mostly, now and then from behind or the side), already knowing.
	AACPlayer* Him = Player.Get();
	if (!Him || Now() - ReinforceAt < 0.3)
	{
		return;
	}
	int32 Standing = 0;
	int32 Next = -1;
	for (int32 Index = 0; Index < Minds.Num(); ++Index)
	{
		const FMind& Mind = Minds[Index];
		if (Mind.bReserve)
		{
			Next = Next < 0 ? Index : Next;
		}
		else
		{
			Standing += (Mind.State != EMind::Dead && Mind.Role != ERole::Door) ? 1 : 0;
		}
	}
	AACCrowd* Body = Minds.IsValidIndex(Next) ? Minds[Next].Body.Get() : nullptr;
	if (!Body || Standing >= CVarChargeAlive.GetValueOnGameThread())
	{
		return;
	}
	ReinforceAt = Now();
	const float HimAlong = AlongOf(Him->GetActorLocation());
	const float HimAcross = FVector::DotProduct(Him->GetActorLocation() - Origin, Right);
	float Along, Across;
	const float Pick = FMath::FRand();
	if (Pick < 0.55f || HimAlong < 900.0f)
	{
		Along = HimAlong + FMath::FRandRange(1100.0f, 1900.0f);      // ahead, out of the dark
		Across = FMath::FRandRange(-HalfWidth + 60.0f, HalfWidth - 60.0f);
	}
	else if (Pick < 0.8f)
	{
		Along = HimAlong - FMath::FRandRange(900.0f, 1400.0f);       // behind him
		Across = FMath::FRandRange(-HalfWidth + 60.0f, HalfWidth - 60.0f);
	}
	else
	{
		Along = HimAlong + FMath::FRandRange(-300.0f, 600.0f);       // from between the pillars, the far side
		Across = (HimAcross > 0.0f ? -1.0f : 1.0f) * (HalfWidth + 90.0f);
	}
	Along = FMath::Clamp(Along, 200.0f, Length - 380.0f);
	FMind& Mind = Minds[Next];
	const FVector At = HallPoint(Along, Across);
	Mind.bReserve = false;
	Mind.Role = PickRole(FMath::Clamp(Count / static_cast<float>(AACDirector::CountFour) + 0.3f, 0.0f, 1.0f));   // chosen as they come in: the later, the heavier
	Mind.Health = Mind.Role == ERole::Heavy ? 2 : 1;
	Body->SetActorScale3D(FVector(Mind.Role == ERole::Heavy ? 1.18f : 1.0f));
	Mind.AlertAt = Now() + FMath::FRandRange(0.05f, 0.3f);
	Mind.StateAt = Now();
	Body->SetActorLocationAndRotation(At, FRotator(0, (Him->GetActorLocation() - At).GetSafeNormal2D().Rotation().Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
	Body->SetActorHiddenInGame(false);
	Body->SetActorEnableCollision(true);
	Body->GetMesh()->bPauseAnims = false;
	Body->GetMesh()->SetComponentTickEnabled(true);
	Body->GetMesh()->TickAnimation(0.0f, false);
	Body->GetMesh()->RefreshBoneTransforms();
	UCharacterMovementComponent* Feet = Body->GetCharacterMovement();
	Feet->SetComponentTickEnabled(true);
	Feet->SetMovementMode(MOVE_Walking);
}

// ------------------------------------------------------------------------------------------------ his verbs

bool AACCharge::Primary(const UObject* WorldContext)
{
	AACCharge* Charge = Get(WorldContext);
	if (!Charge)
	{
		return false;
	}
	if (!Charge->bDone && Charge->DoneAt < 0.0)
	{
		Charge->DoPrimary();
	}
	return true;
}

void AACCharge::Dash(const UObject* WorldContext)
{
	AACCharge* Charge = Get(WorldContext);
	AACPlayer* Him = Charge ? Charge->Player.Get() : nullptr;
	const float Far = CVarChargeDash.GetValueOnGameThread();
	if (!Him || Far <= 0.0f || Charge->bDone || Charge->DoneAt >= 0.0 || Charge->Move != EMove::None || Charge->Now() < Charge->DashReadyAt || Charge->bSuper)
	{
		return;
	}
	if (const AACDirector* Film = Cast<AACDirector>(Charge->Director.Get()); Film && Film->OwnsCamera())
	{
		return;
	}
	// Where his feet are taking him; standing, where he looks.
	FVector Dir = Charge->HimHeading;
	if (Dir.IsNearlyZero() && Him->GetController())
	{
		Dir = FRotator(0, Him->GetController()->GetControlRotation().Yaw, 0).Vector();
	}
	Dir = Dir.GetSafeNormal2D();
	// His play: "the dash is subpar ... if the target is too far he should just auto zoom straight to them regardless
	// of distance". The one nearest the middle of the picture, at any distance: he streaks to them and through them.
	int32 Flash = -1;
	float FlashDist = 0.0f;
	if (CVarChargeFlashStep.GetValueOnGameThread() != 0)
	{
		Flash = Charge->FindStepTarget(99999.0f, 30.0f);
		if (const AACCrowd* Body = Charge->Minds.IsValidIndex(Flash) ? Charge->Minds[Flash].Body.Get() : nullptr)
		{
			const FVector To = Body->GetActorLocation() - Him->GetActorLocation();
			FlashDist = To.Size2D();
			if (FlashDist < 140.0f)
			{
				Flash = -1;
			}
			else
			{
				Dir = To.GetSafeNormal2D();
			}
		}
		else
		{
			Flash = -1;
		}
	}
	const float Span = Flash >= 0 ? FlashDist + 40.0f : Far;
	Charge->MoveFrom = Him->GetActorLocation();
	// The pass: whoever stands in the dash's line (up to four) is cut as he goes through; they stand, held mid-move,
	// and fall together a beat after he has gone by (his note: crossing the hall to the last of them "wasn't great";
	// the dash is now a way through them, not only round them).
	TArray<TPair<float, int32>> Line;
	if (CVarChargeDashCut.GetValueOnGameThread() != 0)
	{
		const FVector Side(-Dir.Y, Dir.X, 0.0f);
		for (int32 Index = 0; Index < Charge->Minds.Num(); ++Index)
		{
			const FMind& Mind = Charge->Minds[Index];
			const AACCrowd* Body = Mind.Body.Get();
			if (!Body || Mind.bReserve || Mind.bPutAway || Mind.State == EMind::Dead || Mind.CutAt >= 0.0 || Mind.Role == ERole::Door)
			{
				continue;
			}
			const FVector Off = Body->GetActorLocation() - Charge->MoveFrom;
			const float Along = FVector::DotProduct(Off, Dir);
			if ((Along > 40.0f && Along < Span + 60.0f && FMath::Abs(FVector::DotProduct(Off, Side)) < 95.0f) || Index == Flash)
			{
				Line.Add({ Along, Index });
			}
		}
		Line.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
		if (Line.Num() > (Flash >= 0 ? 6 : 4))
		{
			Line.SetNum(Flash >= 0 ? 6 : 4);
		}
	}
	const float Reach = Flash >= 0 ? FlashDist + 130.0f
		: (Line.Num() > 0 ? FMath::Min(FMath::Max(Far, Line.Last().Key + 150.0f), Far + 200.0f) : Far);
	const float Takes = Flash >= 0 ? FMath::Clamp(FlashDist / 3200.0f, 0.12f, 0.34f) : 0.17f;
	Charge->bDashCut = Line.Num() > 0;
	for (int32 Slot = 0; Slot < Line.Num(); ++Slot)
	{
		FMind& Mind = Charge->Minds[Line[Slot].Value];
		AACCrowd* Body = Mind.Body.Get();
		Mind.CutAt = Charge->Now() + Takes + 0.28 + 0.05 * Slot;   // down the line, one after another, fast, once he is through
		Mind.CutDir = Dir;
		Body->CustomTimeDilation = 0.03f;   // held where the blade found them
		Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);   // he goes through
		Body->SetGlint(false);
		// The tell, as he goes by: the eyes go out at once and the blade strikes sparks; the body falls a beat later.
		Body->SetEyes(0.0f);
		Mind.Eyes = 0.0f;
		if (UACCombatSubsystem* Clang = Charge->GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Charge->Bleed(Body->GetActorLocation() + FVector(0, 0, 45.0f), Dir + FVector(0, 0, 0.2f), 16, 520.0f);
		}
	}
	if (Charge->bDashCut)
	{
		++Charge->DashCuts;
		UACSoundBank::Play(Charge, TEXT("charge_swing"), 0.6f, 0.85f, 0.05f);
		Charge->Rage(0.7f, false);
	}
	Charge->MoveTo = Charge->ClampToHall(Charge->MoveFrom + Dir * Reach);
	Charge->MoveTo.Z = Charge->MoveFrom.Z;
	Charge->MoveTime = Takes;
	Charge->MoveAt = Charge->Now();
	Charge->Move = EMove::Dash;
	Charge->MoveVictims.Reset();
	Charge->DashReadyAt = Charge->Now() + (Charge->bDashCut ? 0.55 : 0.35);   // a cutting dash is not the only move
	Charge->Burst(TEXT("dash"));
	Him->SetActorRotation(FRotator(0, Dir.Rotation().Yaw, 0));
	if (Flash >= 0)
	{
		// The flash: a thrust carried across the hall, a white line where he went, dust where he left, the lens kicked.
		++Charge->FlashSteps;
		Him->PlayBlow(TEXT("Atk_Thrust"), 0.72f, Takes);
		if (UACCombatSubsystem* Streak = Charge->GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Streak->Tracer(Charge->MoveFrom + FVector(0, 0, 55.0f), Charge->MoveTo + FVector(0, 0, 55.0f));
			Streak->Tracer(Charge->MoveFrom + FVector(0, 0, 25.0f), Charge->MoveTo + FVector(0, 0, 30.0f));
			Streak->Sparks(Charge->MoveFrom + FVector(0, 0, 5.0f), -Dir + FVector(0, 0, 0.4f), 16, 420.0f);
		}
		UACSoundBank::Play(Charge, UACSoundBank::Exists(Charge, TEXT("charge_flash")) ? TEXT("charge_flash") : TEXT("charge_swing"), 0.75f, 1.0f, 0.05f);
		Charge->Punch = FMath::Max(Charge->Punch, 10.0f * CVarF(TEXT("ac.ChargePunch"), 1.0f));
	}
	else
	{
		Him->PlayClip(TEXT("Dodge_B"), 0.02f, 0.15f, false, false, 0.25f);
	}
	Charge->ReAimAt = Charge->Arm == EArm::SawnOff ? Charge->Now() + 0.2 : Charge->ReAimAt;
	Him->Kick(0.5f);
	Charge->Punch = FMath::Max(Charge->Punch, 5.0f * CVarF(TEXT("ac.ChargePunch"), 1.0f));
	UACSoundBank::Play(Charge, TEXT("cloth"), 0.8f, 1.3f, 0.08f);
	UACSoundBank::Play(Charge, TEXT("swing"), 0.55f, 0.7f, 0.05f);
}

bool AACCharge::Guard(const UObject* WorldContext)
{
	AACCharge* Charge = Get(WorldContext);
	if (!Charge)
	{
		return false;
	}
	if (!Charge->bDone && Charge->DoneAt < 0.0)
	{
		Charge->DoGuard();
	}
	return true;
}

int32 AACCharge::FindStepTarget(float Within, float HalfAngle) const
{
	const AACPlayer* Him = Player.Get();
	if (!Him || !Him->GetController())
	{
		return -1;
	}
	const FVector From = Him->GetActorLocation();
	const FVector Look = FRotator(0, Him->GetController()->GetControlRotation().Yaw, 0).Vector();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(HalfAngle));
	int32 Best = -1;
	float BestScore = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < Minds.Num(); ++Index)
	{
		const FMind& Mind = Minds[Index];
		const AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.bReserve || Mind.State == EMind::Dead || (Mind.Role == ERole::Door && Count < AACDirector::CountFour - 1))
		{
			continue;
		}
		const FVector To = Body->GetActorLocation() - From;
		const float Dist = To.Size2D();
		const float Dot = FVector::DotProduct(To.GetSafeNormal2D(), Look);
		if (Dist > Within || (Dot < MinDot && Dist > 160.0f))
		{
			continue;
		}
		const float Score = Dist * (1.0f + (1.0f - Dot) * 1.6f);
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Index;
		}
	}
	return Best;
}

int32 AACCharge::FindShotTarget(float HalfAngle) const
{
	const AACPlayer* Him = Player.Get();
	if (!Him || !Him->GetController())
	{
		return -1;
	}
	FVector Eye;
	FRotator View;
	Him->GetController()->GetPlayerViewPoint(Eye, View);
	const FVector Look = View.Vector();
	int32 Best = -1;
	float BestAngle = HalfAngle;
	for (int32 Index = 0; Index < Minds.Num(); ++Index)
	{
		const FMind& Mind = Minds[Index];
		const AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.bReserve || Mind.State == EMind::Dead || (Mind.Role == ERole::Door && Count < AACDirector::CountFour - 1))
		{
			continue;
		}
		const FVector Chest = Body->GetActorLocation() + FVector(0, 0, 40.0f);
		const float Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct((Chest - Eye).GetSafeNormal(), Look), -1.0f, 1.0f)));
		// Near the middle of the picture wins; a nearer body wins a tie.
		const float Weighted = Angle + FVector::Dist(Chest, Eye) * 0.0004f;
		if (Weighted < BestAngle)
		{
			BestAngle = Weighted;
			Best = Index;
		}
	}
	return Best;
}

void AACCharge::DoPrimary()
{
	AACPlayer* Him = Player.Get();
	if (!Him)
	{
		return;
	}
	PressAt = FPlatformTime::Seconds();
	bHolding = true;
	if (bSuper)
	{
		return;
	}
	if (Move != EMove::None)
	{
		bBuffered = true;   // mid-step: obeyed as he comes out of it (the button is never dead)
		return;
	}
	bBuffered = false;
	const bool bAim = Him->IsAiming();
	if (Arm == EArm::SawnOff)
	{
		if (Shells > 0 && !bAim) { Blast(); } else { DoThrow(); }   // empty (or aimed): the gun itself goes at them
		return;
	}
	if (Arm == EArm::Sword && bAim)
	{
		DoThrow();   // the right mouse raised: the sword is thrown, not swung
		return;
	}
	const float Reach = Arm == EArm::Sword ? CVarF(TEXT("ac.ChargeSwordReach"), 900.0f) : CVarChargeStep.GetValueOnGameThread();
	if (!bAim && Now() < StepReadyAt && FindStepTarget(Reach, Arm == EArm::Sword ? 70.0f : 60.0f) >= 0)
	{
		bBuffered = true;   // someone in reach, the beat after a kill not over: the cut comes when it is (Tick)
		return;
	}
	if (!bAim && Now() >= StepReadyAt)
	{
		const int32 Close = FindStepTarget(Reach, Arm == EArm::Sword ? 70.0f : 60.0f);
		if (Close >= 0)
		{
			BeginStep(Close, Reach, false);
			return;
		}
	}
	const int32 Far = Arm == EArm::Sword ? -1 : FindShotTarget(bAim ? 4.0f : 8.0f);   // a sword in the hand: no pistol
	if (Far >= 0 && Rounds > 0)
	{
		Shoot(Far);
		return;
	}
	if (Far >= 0)
	{
		UACSoundBank::Play(this, TEXT("dry"), 0.7f, 1.0f, 0.03f);   // empty: the knife reloads it
	}
	if (!bAim && Now() >= StepReadyAt)
	{
		// Nobody in reach: the step closes the distance toward whoever is ahead, or simply goes where he looks.
		BeginStep(FindStepTarget(Reach * 2.2f, 35.0f), Reach * 0.7f, false);
	}
}

void AACCharge::DoGuard()
{
	AACPlayer* Him = Player.Get();
	if (!Him)
	{
		return;
	}
	// The knife's guard, as in every fight: live for a moment. Without a threat it is also his sidestep.
	if (Now() >= ParryLockUntil)
	{
		ParryUntil = Now() + CVarChargeParry.GetValueOnGameThread();
		ParryLockUntil = Now() + CVarChargeParry.GetValueOnGameThread() + 0.12;
		Him->SetGlint(true);
	}
	if (Move == EMove::None)
	{
		Him->InputDodge();
	}
}

void AACCharge::BeginStep(int32 Target, float Reach, bool bRank)
{
	AACPlayer* Him = Player.Get();
	if (!Him)
	{
		return;
	}
	MoveFrom = Him->GetActorLocation();
	FVector Dir = FRotator(0, Him->GetController() ? Him->GetController()->GetControlRotation().Yaw : Him->GetActorRotation().Yaw, 0).Vector();
	MoveVictims.Reset();
	const AACCrowd* Aim = Minds.IsValidIndex(Target) ? Minds[Target].Body.Get() : nullptr;
	float Travel = Reach;
	if (Aim)
	{
		const FVector To = Aim->GetActorLocation() - MoveFrom;
		Dir = To.GetSafeNormal2D();
		const float Dist = To.Size2D();
		if (!bRank && Dist <= Reach + 10.0f)
		{
			Travel = Dist + CVarChargeStepPast.GetValueOnGameThread();
			MoveVictims.Add(Target);
		}
		else if (!bRank)
		{
			Travel = FMath::Min(Reach, Dist - 120.0f);   // closing in: he arrives at it, ready
		}
	}
	if (bRank)
	{
		// Every figure within a body's width of the line, in the order he reaches them.
		TArray<TPair<float, int32>> Line;
		for (int32 Index = 0; Index < Minds.Num(); ++Index)
		{
			const FMind& Mind = Minds[Index];
			const AACCrowd* Body = Mind.Body.Get();
			if (!Body || Mind.bReserve || Mind.State == EMind::Dead || (Mind.Role == ERole::Door && Count < AACDirector::CountFour - 1))
			{
				continue;
			}
			const FVector Local = Body->GetActorLocation() - MoveFrom;
			const float Along = FVector::DotProduct(Local, Dir);
			const float Off = FMath::Abs(FVector::DotProduct(Local, FVector::CrossProduct(FVector::UpVector, Dir)));
			if (Along > -40.0f && Along < Reach + 60.0f && Off < 150.0f)
			{
				Line.Add({ Along, Index });
			}
		}
		Line.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
		for (const TPair<float, int32>& Entry : Line)
		{
			MoveVictims.Add(Entry.Value);
		}
	}
	if (Arm == EArm::Sword && !bRank && MoveVictims.Num() > 0)
	{
		// The sword cleaves: everyone within its width of the line is cut on the way (up to four more).
		const float Wide = CVarF(TEXT("ac.ChargeCleave"), 170.0f);
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Dir);
		int32 Extra = 0;
		for (int32 Index = 0; Index < Minds.Num() && Extra < 4; ++Index)
		{
			const FMind& Mind = Minds[Index];
			const AACCrowd* Body = Mind.Body.Get();
			if (!Body || Index == Target || Mind.bReserve || Mind.State == EMind::Dead || Mind.Role == ERole::Door)
			{
				continue;
			}
			const FVector Local = Body->GetActorLocation() - MoveFrom;
			const float Along = FVector::DotProduct(Local, Dir);
			if (Along > 0.0f && Along < Travel + 40.0f && FMath::Abs(FVector::DotProduct(Local, Side)) < Wide)
			{
				MoveVictims.Add(Index);
				++Extra;
			}
		}
	}
	Travel = FMath::Max(Travel, 60.0f);
	MoveTo = ClampToHall(MoveFrom + Dir * Travel);
	MoveTo.Z = MoveFrom.Z;
	const float Full = bRank ? 0.26f : CVarChargeStepTime.GetValueOnGameThread();
	MoveTime = FMath::Max(0.06f, Full * FMath::Clamp(Travel / FMath::Max(Reach, 1.0f), 0.55f, 1.0f));
	MoveAt = Now();
	Move = bRank ? EMove::Rank : EMove::Step;
	Burst(TEXT("step"));
	Him->SetActorRotation(FRotator(0, Dir.Rotation().Yaw, 0));
	Him->GetCharacterMovement()->StopMovementImmediately();

	// His hands: the knife's cuts, one after another, paced so the edge arrives as he passes the first body.
	static int32 Turn = 0;
	static const TCHAR* const Cuts[] = { TEXT("Atk_Riposte"), TEXT("Atk_Cut"), TEXT("Atk_Sweep") };
	static const float Lands[] = { 0.52f, 0.52f, 0.73f };
	Turn = (Turn + 1) % UE_ARRAY_COUNT(Cuts);
	if (bRank)
	{
		Him->PlayBlow(TEXT("Atk_Heavy"), 0.98f, MoveTime * 0.35f);
	}
	else if (Arm == EArm::Sword)
	{
		static const TCHAR* const Swings[] = { TEXT("Atk_Sweep"), TEXT("Atk_Heavy"), TEXT("Atk_Cut") };
		static const float SwingLands[] = { 0.73f, 0.98f, 0.52f };
		SwordTurn = (SwordTurn + 1) % 3;
		Him->PlayBlow(Swings[SwordTurn], SwingLands[SwordTurn], MoveTime * 0.6f);
		UACSoundBank::Play(this, TEXT("charge_swing"), 0.55f * SfxLevel(), 1.0f + 0.003f * FMath::Min(Chain, 40), 0.06f);
	}
	else
	{
		// Straight through someone dead ahead: the thrust; otherwise the riposte, the cut and the sweep in turn.
		const FVector Look = Him->GetController() ? FRotator(0, Him->GetController()->GetControlRotation().Yaw, 0).Vector() : Him->GetActorForwardVector();
		if (FVector::DotProduct(Look, Dir) > 0.97f && Travel > 300.0f)
		{
			Him->PlayBlow(TEXT("Atk_Thrust"), 0.72f, MoveTime * 0.6f);
		}
		else
		{
			Him->PlayBlow(Cuts[Turn], Lands[Turn], MoveTime * 0.6f);
		}
	}
	UACSoundBank::Play(this, TEXT("swing"), bRank ? 0.9f : 0.7f, (bRank ? 0.8f : 1.05f) + 0.003f * FMath::Min(Chain, 40), 0.06f);
	UACSoundBank::Play(this, TEXT("cloth"), 0.5f, 1.2f, 0.1f);
	Rage(bRank ? 1.0f : 0.35f, bRank);
	StepReadyAt = Now() + CVarChargeCooldown.GetValueOnGameThread();
	Alert(MoveTo, 500.0f, 0.15f);
}

void AACCharge::Shoot(int32 Target)
{
	AACPlayer* Him = Player.Get();
	AACCrowd* Body = Minds.IsValidIndex(Target) ? Minds[Target].Body.Get() : nullptr;
	if (!Him || !Body)
	{
		return;
	}
	--Rounds;
	// The pistol comes out from under his coat for the shot (and stays a moment), drawn in this frame.
	GunOutUntil = Now() + 0.8;
	Him->bGunInHand = true;
	if (Him->GetHeldRight() != EACHeld::Pistol && Arm == EArm::Pistol)
	{
		Him->Hold(EACHeld::Pistol, EACHeld::None);   // the pistol takes his hand for the shot; the knife waits under his coat
	}
	const FVector Chest = Body->GetActorLocation() + FVector(0, 0, 40.0f);
	const FVector Dir = (Chest - Him->GetActorLocation()).GetSafeNormal2D();
	Him->SetActorRotation(FRotator(0, Dir.Rotation().Yaw, 0));
	const FVector From = Him->GetActorLocation() + FVector(0, 0, 48.0f) + Dir * 78.0f + FVector::CrossProduct(FVector::UpVector, Dir) * 22.0f;   // where the muzzle is with the arm out (it snaps up this frame)
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->Tracer(From, Chest);
	}
	Him->PlayClip(TEXT("Pistol_Fire"), 0.0f, 0.25f, false, true, 0.05f);   // a cut to the shot (blends in have a 0.16 s floor)
	Him->KickRecoil(1.0f);
	Him->Kick(0.75f);
	UACSoundBank::Play(this, TEXT("pistol"), 0.7f, 1.0f, 0.04f);
	UACSoundBank::Play(this, TEXT("casing"), 0.35f, 1.0f, 0.1f);
	Kill(Target, Dir, EKill::Shot);
	Alert(Him->GetActorLocation(), 1600.0f, 0.25f);
}

void AACCharge::Struck(const FVector& From, bool bHeavy)
{
	AACPlayer* Him = Player.Get();
	if (Him && CVarChargeAutoParry.GetValueOnGameThread() != 0)
	{
		// He is past being hurt: whatever comes at him he knocks aside without looking, and it costs him nothing (his
		// play: "stuck in an auto parrying loop with no way out because too many shots are coming my way ... couldn't
		// proceed past 116": each one turned him to the shooter and pushed him back, a move that held his next cut, and
		// late in the hall a new shot always came before it ended). No push, no turn; one deflect a quarter second.
		const FVector Toward = (From - Him->GetActorLocation()).GetSafeNormal2D();
		FVector Knife = Him->LeftItemPoint(10.0f, 0.0f);
		const double RealNow = FPlatformTime::Seconds();
		if (RealNow - AutoParryAt < 0.25)
		{
			if (UACCombatSubsystem* Quick = GetWorld()->GetSubsystem<UACCombatSubsystem>())
			{
				Quick->Sparks(Him->GetActorLocation() + Toward * 50.0f + FVector(0, 0, 50.0f), Toward + FVector(0, 0, 0.3f), 7, 380.0f);
			}
			UACSoundBank::Play(this, TEXT("parry"), 0.3f * SfxLevel(), 1.1f, 0.08f);
			++AutoParried;
			return;
		}
		AutoParryAt = RealNow;
		if (Arm == EArm::Sword)
		{
			// With the katana (his play: "he has a sword now, he can do far cooler parries"): a cut straight through what
			// came at him, one fast stroke, sparks off the length of the blade, the steel ringing.
			static int32 SwordParry = 0;
			SwordParry = (SwordParry + 1) % 2;
			Him->PlayClip(SwordParry ? TEXT("Atk_Cut") : TEXT("Atk_Sweep"), 0.02f, 0.2f, false, true, SwordParry ? 0.34f : 0.5f);   // upper body: his legs keep going
			Knife = Him->GetActorLocation() + Toward * 70.0f + FVector(0, 0, 55.0f);
			UACSoundBank::Play(this, TEXT("charge_swing"), 0.55f * SfxLevel(), 1.15f, 0.05f);
			UACSoundBank::Play(this, TEXT("charge_return"), 0.7f, 1.0f, 0.05f);
			if (UACCombatSubsystem* Ring = GetWorld()->GetSubsystem<UACCombatSubsystem>())
			{
				Ring->Sparks(Knife, Toward + FVector(0, 0, 0.5f), 20, 560.0f);   // at 26 and 700 the burst hid him for a frame
				Ring->Sparks(Knife, FVector::CrossProduct(Toward, FVector::UpVector), 10, 420.0f);
			}
		}
		else
		{
			Him->PlayClip(TEXT("Deflect_Knife"), 0.03f, 0.18f, false, true);
			if (Arm == EArm::Pistol)
			{
				KnifeLeftUntil = Now() + 0.4;   // the knife to the hand that deflects, and back
			}
		}
		ReAimAt = Arm == EArm::SawnOff ? Now() + 0.3 : ReAimAt;   // the sawn-off comes back up after
		Him->Kick(bHeavy ? 0.6f : 0.35f);
		if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Combat->Sparks(Knife, Toward + FVector(0, 0, 0.3f), bHeavy ? 14 : 9, 420.0f);
			Combat->Hitstop(0.03f);
		}
		UACSoundBank::Play(this, bHeavy ? TEXT("parry_heavy") : TEXT("parry"), (bHeavy ? 0.55f : 0.5f) * SfxLevel(), 1.0f, 0.06f);
		Him->Grunt(TEXT("effort"), 0.7f, 0.5f);
		++AutoParried;
		Burst(TEXT("parry"));
		return;
	}
	const double Real = FPlatformTime::Seconds();
	if (!Him || Real - HitAt < 1.0)
	{
		return;   // a moment's grace after a hit: a hall of guns never pins him
	}
	HitAt = Real;
	Burst(TEXT("struck"));
	Chain = 0;
	bFlourishReady = false;
	++HitsTaken;
	Move = EMove::Stagger;
	MoveAt = Now();
	MoveTime = bHeavy ? 0.6f : 0.42f;
	MoveFrom = Him->GetActorLocation();
	MoveTo = ClampToHall(MoveFrom + (MoveFrom - From).GetSafeNormal2D() * (bHeavy ? 230.0f : 120.0f));
	MoveTo.Z = MoveFrom.Z;
	MoveVictims.Reset();
	Him->PlayClip(TEXT("Hit_Heavy"), 0.04f, 0.25f);
	ReAimAt = Arm == EArm::SawnOff ? Now() + 0.45 : ReAimAt;
	Him->Kick(1.6f);
	Him->Grunt(TEXT("hurt"), 0.85f, 1.0f);
	UACSoundBank::Play(this, TEXT("hit"), 0.9f, 0.85f, 0.05f);
	SetMusic(0.5f, 0.3f);
}

void AACCharge::TickMove(float DeltaSeconds)
{
	AACPlayer* Him = Player.Get();
	if (!Him || Move == EMove::None)
	{
		return;
	}
	if (bDone)
	{
		// The scene is over and the film has him at the bench: a step still running (slowed by the last beat) put him
		// back out in the hall, out of the judge's shot.
		Move = EMove::None;
		MoveVictims.Reset();
		return;
	}
	const float A = static_cast<float>((Now() - MoveAt) / FMath::Max(MoveTime, 0.01f));
	FVector At = FMath::Lerp(MoveFrom, MoveTo, (Move == EMove::Stagger || Move == EMove::Recoil) ? Ease(A * 2.0f) : Ease(A));
	if (Move == EMove::Dash)
	{
		// The dash stops at a body rather than passing through it.
		FHitResult Block;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(ACChargeDash), false, Him);
		if (GetWorld()->SweepSingleByChannel(Block, Him->GetActorLocation(), FVector(At.X, At.Y, Him->GetActorLocation().Z), FQuat::Identity, ECC_Pawn,
			FCollisionShape::MakeSphere(30.0f), Query) && Block.GetActor() && Block.GetActor()->IsA<AACCrowd>()
			&& !Minds.ContainsByPredicate([&Block](const FMind& Mind) { return Mind.CutAt >= 0.0 && Mind.Body.Get() == Block.GetActor(); }))
		{
			MoveTo = Him->GetActorLocation();
			At = MoveTo;
		}
	}
	At.Z = Him->GetActorLocation().Z;
	if (Move == EMove::Dash || Move == EMove::Step || Move == EMove::Rank)
	{
		// The dead he goes through are thrown aside (once each: a body only moves when it is near the leading edge).
		NudgeDead(At + (MoveTo - MoveFrom).GetSafeNormal2D() * 40.0f, Move == EMove::Dash ? 95.0f : 80.0f, MoveTo - MoveFrom, Move == EMove::Dash ? 380.0f : 260.0f);
	}
	Him->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
	Him->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	if (Move == EMove::Step || Move == EMove::Rank)
	{
		// He cuts each body as he passes it.
		const FVector Dir = (MoveTo - MoveFrom).GetSafeNormal2D();
		const float Done = FVector::DotProduct(At - MoveFrom, Dir);
		for (int32 Slot = 0; Slot < MoveVictims.Num(); ++Slot)
		{
			const int32 Index = MoveVictims[Slot];
			const AACCrowd* Body = Minds.IsValidIndex(Index) ? Minds[Index].Body.Get() : nullptr;
			if (!Body || Minds[Index].State == EMind::Dead)
			{
				continue;
			}
			const float Its = FVector::DotProduct(Body->GetActorLocation() - MoveFrom, Dir);
			if (Done + 45.0f >= Its || A >= 1.0f)
			{
				const bool bFlourish = bFlourishReady && Move == EMove::Step;
				Kill(Index, Dir, Move == EMove::Rank ? EKill::Rank : EKill::Knife);
				if (bFlourish)
				{
					Flourish(Dir);
				}
			}
		}
	}
	if (A >= 1.0f)
	{
		if (Move == EMove::Dash && bDashCut)
		{
			bDashCut = false;
			Him->PlayClip(TEXT("Atk_Sweep"), 0.0f, 0.3f, false, false, 0.73f);   // he stops in the follow-through, the blade out
			Punch = FMath::Max(Punch, 7.0f * CVarF(TEXT("ac.ChargePunch"), 1.0f));
		}
		Move = EMove::None;
		MoveVictims.Reset();
		if (bThrowBuffered)
		{
			DoThrow();
		}
		else if (bBuffered)
		{
			bBuffered = false;
			DoPrimary();
		}
	}
}

// ------------------------------------------------------------------------------------------------ theirs

void AACCharge::SetState(FMind& Mind, EMind State, float Wait)
{
	Mind.State = State;
	Mind.StateAt = Now();
	Mind.Wait = Wait;
}

int32 AACCharge::Busy(EMind State) const
{
	int32 N = 0;
	for (const FMind& Mind : Minds)
	{
		N += Mind.State == State ? 1 : 0;
	}
	return N;
}

FVector AACCharge::Muzzle(const AACCrowd* Body) const
{
	return Body ? Body->RightItemPoint(4.9f, 17.0f) : FVector::ZeroVector;
}

void AACCharge::Alert(const FVector& Around, float Radius, float Delay)
{
	const double T = Now();
	for (FMind& Mind : Minds)
	{
		const AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.bReserve || Mind.State != EMind::Idle || Mind.Role == ERole::Door)
		{
			continue;
		}
		const float Dist = FVector::Dist2D(Body->GetActorLocation(), Around);
		if (Dist <= Radius)
		{
			const double When = T + Delay + Dist / 2200.0 + FMath::FRandRange(0.0f, 0.35f);
			Mind.AlertAt = Mind.AlertAt < 0.0 ? When : FMath::Min(Mind.AlertAt, When);
		}
	}
}

void AACCharge::Kill(int32 Index, const FVector& Along, EKill Kind)
{
	if (!Minds.IsValidIndex(Index))
	{
		return;
	}
	FMind& Mind = Minds[Index];
	AACCrowd* Body = Mind.Body.Get();
	if (!Body || Mind.State == EMind::Dead)
	{
		return;
	}
	if (Mind.CutAt >= 0.0)
	{
		// Held by a dash's cut and taken some other way first: let go of it.
		Mind.CutAt = -1.0;
		Body->CustomTimeDilation = 1.0f;
		Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}
	if (Mind.Health > 1 && (Kind == EKill::Knife || Kind == EKill::Shot || Kind == EKill::Riposte || Kind == EKill::Returned || Kind == EKill::Thrown))
	{
		// A heavy takes the first one: knocked back in a clash of sparks, the step given back; the next puts him down.
		--Mind.Health;
		++HeaviesStaggered;
		Burst(TEXT("heavy"));
		Mind.Shove += Along.GetSafeNormal2D() * 900.0f;
		Body->PlayClip(TEXT("Hit_Heavy"), 0.03f, 0.25f);
		if (UACCombatSubsystem* Clang = GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Clang->Sparks(Body->GetActorLocation() + FVector(0, 0, 50.0f), -Along.GetSafeNormal2D(), 14, 450.0f);
			Clang->Hitstop(0.07f);
		}
		UACSoundBank::Play(this, TEXT("parry_heavy"), 0.55f * SfxLevel(), 0.85f, 0.04f);
		UACSoundBank::Play(this, TEXT("hit"), 0.9f, 0.75f, 0.04f);
		Body->Grunt(TEXT("hurt"), 0.9f, 1.0f);
		Punch = FMath::Max(Punch, 4.0f);
		StepReadyAt = Now();
		if (Mind.State == EMind::Winding)
		{
			SetState(Mind, EMind::Recover, 0.6f);   // his blow broken off
		}
		return;
	}
	SetState(Mind, EMind::Dead);
	Body->SetGlint(false);
	Body->LookToward(false, FVector::ZeroVector);
	Body->Hold(EACHeld::None, EACHeld::None);
	Body->GoDown();
	Body->UnlockPose();
	Body->PlayClip(Falls[FMath::RandRange(0, UE_ARRAY_COUNT(Falls) - 1)], 0.03f, 0.2f, true);
	// Thrown along the blow: harder from the long step and a returned bullet.
	const float Throw = Kind == EKill::Blast ? 680.0f : (Kind == EKill::Rank ? 420.0f : (Kind == EKill::Skewer ? 0.0f : (Kind == EKill::Shot || Kind == EKill::Returned ? 260.0f : 330.0f)));
	// What they carried, they drop: a sword or a sawn-off on the floor is his to take.
	if (Mind.Role == ERole::Sword || Mind.Role == ERole::Shotgun)
	{
		DropPickup(Mind.Role == ERole::Sword ? EArm::Sword : EArm::SawnOff, Body->GetActorLocation() + Along.GetSafeNormal2D() * 60.0f);
	}
	Mind.Slide = Along.GetSafeNormal2D() * Throw;
	Mind.Thrown = Along.GetSafeNormal2D() * Throw;
	Mind.bRagdoll = false;
	Body->SetActorRotation(FRotator(0, (-Along).Rotation().Yaw + FMath::FRandRange(-25.0f, 25.0f), 0));

	const double T = Now();
	const bool bLapsed = T - LastKillAt > CVarChargeChainWindow.GetValueOnGameThread();
	Chain = bLapsed ? 1 : Chain + 1;
	BestChain = FMath::Max(BestChain, Chain);
	const int32 Every = CVarChargeFlourish.GetValueOnGameThread();
	if (Every > 0 && Chain % Every == 0 && Kind != EKill::Rank)
	{
		bFlourishReady = true;   // the knife is ready: it says so (the glint, the rule turns white, a ring)
		UACSoundBank::Play(this, TEXT("knife_draw"), 0.7f, 1.25f, 0.02f);
	}
	LastKillAt = T;
	// The count runs to 141 over all of them (more of them than the count: ac.ChargeMore); the last one is the 141st.
	++Felled;
	Count = Felled >= Total ? AACDirector::CountFour : FMath::Min(static_cast<int32>(static_cast<int64>(Felled) * AACDirector::CountFour / FMath::Max(Total, 1)), AACDirector::CountFour - 1);
	if (Count == 10 && DashCuts == 0 && Arm == EArm::Pistol && CVarChargeDashCut.GetValueOnGameThread() != 0)
	{
		ShowTip(TEXT("SHIFT  through a line of them."), 3.5f);   // the pass is not on the key line: told once, if it has not been found
	}
	++KillsBy[static_cast<int32>(Kind)];
	{
		const double Real = FPlatformTime::Seconds();
		if (Real - CountPulseAt > 0.25)
		{
			LedgerFrom = Count - 1;   // a new run of marks begins at this kill
		}
		CountPulseAt = Real;
		RecentKills.Add(Real);
		RecentKills.RemoveAll([Real](double When) { return Real - When > 0.5; });
		if (RecentKills.Num() >= 3)
		{
			TallyShown = FMath::Max(TallyShown * (Real - TallyAt < 1.2 ? 1 : 0), RecentKills.Num());   // counted as a tally
			TallyAt = Real;
		}
		if (Kind != EKill::Shot && Kind != EKill::Blast && Kind != EKill::Thrown)
		{
			FSlash Slash;
			Slash.At = Body->GetActorLocation() + FVector(0, 0, 35.0f);
			Slash.Dir = Along.GetSafeNormal2D();
			Slash.When = Real;
			Slash.bSword = Arm == EArm::Sword || Kind == EKill::Skewer || Kind == EKill::Rank;
			Slashes.Add(Slash);
			if (Slashes.Num() > 12) { Slashes.RemoveAt(0); }
		}
	}

	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	const FVector Chest = Body->GetActorLocation() + FVector(0, 0, 45.0f);
	const float Rise = 0.004f * FMath::Min(Chain, 40);   // the pitch climbs with the chain
	Punch = FMath::Max(Punch, (Kind == EKill::Blast ? 9.0f : (Kind == EKill::Shot ? 2.0f : 3.5f)) * CVarF(TEXT("ac.ChargePunch"), 1.0f));
	if (Kind == EKill::Shot || Kind == EKill::Blast)
	{
		UACSoundBank::Play(this, TEXT("bullet_hit"), 0.65f * SfxLevel(), 1.0f + Rise, 0.05f);
		if (Combat)
		{
			Combat->Hitstop(CVarChargeHitstop.GetValueOnGameThread() * 0.4f);
		}
		if (CVarChargeBlood.GetValueOnGameThread() != 0)
		{
			Bleed(Chest, Along.GetSafeNormal2D() + FVector(0, 0, 0.15f), Kind == EKill::Blast ? 24 : 14, Kind == EKill::Blast ? 620.0f : 420.0f);
		}
	}
	else
	{
		// The knife: the heaviest stop in the game, a little heavier as the chain grows.
		if (Spaced(TEXT("cut"), 0.05))
		{
			UACSoundBank::Play(this, Arm == EArm::Sword || Kind == EKill::Skewer ? TEXT("charge_slice") : TEXT("cut"), 0.8f * SfxLevel(), 1.0f + Rise, 0.06f);
			UACSoundBank::Play(this, TEXT("hit"), 0.5f * SfxLevel(), 0.9f + Rise, 0.06f);
		}
		if (Combat)
		{
			const float Stop = CVarChargeHitstop.GetValueOnGameThread() * (Kind == EKill::Rank ? 0.55f : 1.0f) * (1.0f + 0.012f * FMath::Min(Chain, 25));
			Combat->Hitstop(Stop);
			if (CVarChargeBlood.GetValueOnGameThread() != 0)
			{
				// Along the blow, and a second burst up and out of the cut (his play: "a lot more blood ... most sparks are white").
				Bleed(Chest, Along.GetSafeNormal2D() + FVector(0, 0, 0.25f), Arm == EArm::Sword ? 26 : 20, 480.0f);
				Bleed(Chest + FVector(0, 0, 12.0f), FVector(0, 0, 1.0f) + Along.GetSafeNormal2D() * 0.4f, 10, 300.0f);
			}
			else
			{
				Combat->Sparks(Chest, Along.GetSafeNormal2D(), 8, 420.0f);
			}
		}
		if (AACPlayer* Him = Player.Get())
		{
			Him->Kick(Kind == EKill::Rank ? 0.8f : (Arm == EArm::Sword ? 1.4f : 1.15f));
		}
		Rounds = FMath::Min(Rounds + 1, CVarChargeRounds.GetValueOnGameThread());   // the knife reloads the pistol
		// The kill gives the step back after a beat (his family's play: clicking as fast as they could, the hall went by
		// before any one of them could be enjoyed). A press in the beat waits for it; it does not become a shot.
		StepReadyAt = T + CVarF(TEXT("ac.ChargeKillBeat"), 0.3f);
	}
	if (Kind == EKill::Returned || Kind == EKill::Riposte)
	{
		StepReadyAt = T;
	}
	FirmDies(Index);
	// The light answers: a flash at the body; the hall's lamps pulse on every tenth of a chain.
	if (KillLight)
	{
		// Its colour is the weapon's: warm for a blade, cold for a bullet, the blast's orange.
		KillLight->SetWorldLocation(Chest + FVector(0, 0, 30.0f));
		KillLight->SetLightColor(Kind == EKill::Shot || Kind == EKill::Returned ? FLinearColor(0.8f, 0.88f, 1.0f)
			: (Kind == EKill::Blast ? FLinearColor(1.0f, 0.62f, 0.25f) : FLinearColor(1.0f, 0.5f, 0.38f)));
		KillLightAt = FPlatformTime::Seconds();
	}
	// Peaks in the rhythm: every seventh of a chain the frame holds a breath longer.
	if (Chain > 0 && Chain % 7 == 0 && Kind != EKill::Rank)
	{
		if (UACCombatSubsystem* Beat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Beat->SlowBeat(0.22f, 0.3f);
		}
		Punch = FMath::Max(Punch, 6.0f * CVarF(TEXT("ac.ChargePunch"), 1.0f));
	}
	if (Chain > 0 && Chain % 10 == 0)
	{
		FlareAt = FPlatformTime::Seconds();
		FlareStrength = 1.2f;
	}
	// The ones beside it flinch and are knocked back; a blast staggers a wider ring.
	React(Chest, Kind == EKill::Blast ? 480.0f : 260.0f, Kind == EKill::Blast ? 160.0f : 70.0f, Kind == EKill::Blast);
	if (Kind != EKill::Shot && Kind != EKill::Returned)
	{
		Rage(Count >= AACDirector::CountFour ? 1.0f : 0.4f, Count >= AACDirector::CountFour);
	}
	// The percussion is the chain: a drum on every kill, climbing with it, and a boom on every tenth (and the last).
	if (Spaced(TEXT("drum"), 0.06))   // many at once: a fast roll, not one clipped wall
	{
		// The loudest thing in the scene on every kill (measured 4-5 dB over the voices): a bed under it, not over it.
		UACSoundBank::Play(this, TEXT("charge_drum"), FMath::Min(0.2f + 0.006f * Chain, 0.36f) * SfxLevel(), 0.86f + 0.009f * FMath::Min(Chain, 30), 0.03f);
	}
	if (Chain % 10 == 0 || Count >= AACDirector::CountFour)
	{
		UACSoundBank::Play(this, TEXT("charge_boom"), Count >= AACDirector::CountFour ? 0.9f : 0.38f * SfxLevel(), 1.0f, 0.02f);
	}
	// The bed climbs with the chain, but stays under his voice (measured: his rage takes are about 3 dB under the
	// cue at full level, and the drums sit on top of both).
	SetMusic(0.5f + 0.02f * FMath::Min(Chain, 12), 0.4f);
	if (Count == 1)
	{
		UACSoundBank::Play(this, TEXT("gallery_gasp"), 0.45f);   // they had no idea
		UACSoundBank::Ambience(this, TEXT("amb_dream"), 0.32f, 0.05f);
		SetMusic(0.55f, 0.08f);
		Alert(Chest, 1300.0f, 0.2f);
	}
	Alert(Chest, Kind == EKill::Shot ? 900.0f : 650.0f, 0.2f);
	if (CVarChargeBlood.GetValueOnGameThread() != 0 && StainMat)
	{
		const FVector Way = Along.GetSafeNormal2D();
		const int32 Drops = Kind == EKill::Blast ? 6 : 3 + FMath::RandRange(0, 2);
		for (int32 Drop = 0; Drop < Drops; ++Drop)
		{
			const float Out = FMath::FRandRange(30.0f, Kind == EKill::Blast ? 260.0f : 170.0f);
			const FVector Side = FVector::CrossProduct(Way, FVector::UpVector) * FMath::FRandRange(-35.0f, 35.0f);
			Stain(Chest + Way * Out + Side, FMath::FRandRange(10.0f, 22.0f), 0.2f + Out / 600.0f, 0.12f, 0.4f);   // the drops landing
		}
		// his play: "I don't see any blood spilled on the floor": a splash under the blow at once, and the pool sooner and wider
		Stain(Chest + Way * 25.0f, FMath::FRandRange(28.0f, 42.0f), 0.12f, 0.25f, 0.3f);
		PoolsDue.Add({ Index, FPlatformTime::Seconds() + 0.6 });
	}
	if (TallyShown >= 3 && FPlatformTime::Seconds() - TallyAt < 0.05)
	{
		Laugh();   // a run of them at once: he laughs (his play: "let's further hammer in the madness")
	}
	if (Count >= AACDirector::CountFour && DoneAt < 0.0)
	{
		DoneAt = FPlatformTime::Seconds();
		Burst(TEXT("end"));
		if (CVarChargeBlood.GetValueOnGameThread() != 0)
		{
			// The last of them goes down in the scene's biggest spray, held in the slow beat (in black and white the
			// only colour on the screen). Brief, like all of it.
			Bleed(Chest, Along.GetSafeNormal2D() + FVector(0, 0, 0.35f), 60, 720.0f);
			Bleed(Chest + FVector(0, 0, 20.0f), FVector(0, 0, 1.0f) + Along.GetSafeNormal2D() * 0.3f, 30, 520.0f);
			Bleed(Chest, -Along.GetSafeNormal2D() + FVector(0, 0, 0.5f), 20, 380.0f);
		}
		{
			// The take, in a line, under the judge's shot: something to beat the next time.
			const int32 Seconds = FMath::RoundToInt(static_cast<float>(DoneAt - (HisFrom > 0.0 ? HisFrom : BeganReal)));
			const int32 Run = FMath::Min(AACDirector::CountFour, FMath::RoundToInt(static_cast<float>(BestChain) * AACDirector::CountFour / FMath::Max(Total, 1)));   // in the count's own numbers
			TakeLine = FString::Printf(TEXT("%d in %d:%02d.     Longest run %d."), AACDirector::CountFour, Seconds / 60, Seconds % 60, Run);
			ShowTip(*TakeLine, 4.5f);
		}
		Report();
		// His play (Nov 15): the last of them shot from across the hall, "Clyde's arms didn't quite look right" in the slow
		// close-up: the slow beat began on the shot's first frame and held the arm in its blend, folded, the pistol flat
		// at his hip. A shot's slow beat waits until the arm is out, and its shot looks down his arm at the one falling.
		bEndByGun = Kind == EKill::Shot || Kind == EKill::Returned;
		EndTarget = Chest;
		if (Combat && !bEndByGun)
		{
			Combat->SlowBeat(0.9f, 0.18f);
		}
		else
		{
			EndSlowAt = FPlatformTime::Seconds() + 0.17;
		}
	}
}

void AACCharge::TickCrowd(float DeltaSeconds)
{
	AACPlayer* Him = Player.Get();
	if (!Him)
	{
		return;
	}
	const double T = Now();
	const FVector HimAt = Him->GetActorLocation();
	const int32 Shooters = FMath::Min(3, 1 + Count / 48);   // the hall gets harder as it goes: one gun, then two, then three (at most)
	const int32 Blades = 1 + Count / 50;
	const float Tell = CVarChargeTell.GetValueOnGameThread() * (1.0f - 0.25f * Count / static_cast<float>(AACDirector::CountFour));
	const bool bLastOnes = AACDirector::CountFour - Count <= 6;   // the last of them stop hiding: they come for him
	const bool bUntouchable = Move == EMove::Step || Move == EMove::Rank || Move == EMove::Dash || Him->IsSlipLive();

	for (int32 Index = 0; Index < Minds.Num(); ++Index)
	{
		FMind& Mind = Minds[Index];
		AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.bReserve || Mind.bPutAway)
		{
			continue;
		}
		if (Mind.CutAt >= 0.0 && Mind.State != EMind::Dead)
		{
			if (T < Mind.CutAt)
			{
				continue;   // held, cut, not yet down
			}
			Mind.CutAt = -1.0;
			Body->CustomTimeDilation = 1.0f;
			Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			if (Spaced(TEXT("sheath"), 0.4))
			{
				UACSoundBank::Play(this, UACSoundBank::Exists(this, TEXT("charge_sheath")) ? TEXT("charge_sheath") : TEXT("charge_sword_take"), 1.0f, 1.0f, 0.03f, Him->GetRootComponent());
				if (FMath::FRand() < 0.5f || FPlatformTime::Seconds() - SuperAt < 2.5)
				{
					Laugh();
				}
				UACSoundBank::Play(this, TEXT("charge_boom"), 0.4f, 1.15f, 0.03f);
			}
			Kill(Index, Mind.CutDir, EKill::Knife);
			if (Mind.State != EMind::Dead)
			{
				Mind.Eyes = 1.0f;   // a heavy, still up: his eyes come back
				Body->SetEyes(1.0f);
			}
			continue;
		}
		const float Age = static_cast<float>(T - Mind.StateAt);
		if (Mind.State == EMind::Dead)
		{
			if (!Mind.bRagdoll && Age > 0.1f && CVarChargeRagdoll.GetValueOnGameThread() != 0)
			{
				// The blow lands, then the body goes, by physics, along it.
				USkeletalMeshComponent* Mesh = Body->GetMesh();
				const USkeletalMesh* Asset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
				const FString Name = Asset ? Asset->GetName() : FString();
				const int32 Which = Name.Contains(TEXT("SuitM")) ? 0 : Name.Contains(TEXT("Casual")) ? 1 : Name.Contains(TEXT("SuitW")) ? 2 : Name.Contains(TEXT("Ponytail")) ? 3 : -1;
				if (UPhysicsAsset* Physics = Which >= 0 ? CrowdPhysics[Which].Get() : nullptr)
				{
					Mind.bRagdoll = true;
					Mind.Slide = FVector::ZeroVector;
					Mesh->SetPhysicsAsset(Physics, true);
					// The floor and the walls only: bodies falling on bodies in a heap threw each other across the hall.
					Mesh->SetCollisionProfileName(TEXT("Ragdoll"));
					Mesh->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
					Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
					Mesh->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
					Mesh->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
					for (FBodyInstance* Part : Mesh->Bodies)
					{
						if (Part)
						{
							Part->SetMaxDepenetrationVelocity(25.0f);   // started inside a hit-stop, the solver threw them at the ceiling
						}
					}
					Mesh->SetEnableGravity(true);   // a character's mesh comes without it: the bodies floated up to the ceiling
					Mesh->SetAllBodiesSimulatePhysics(true);
					Mesh->SetSimulatePhysics(true);
					Mesh->SetEnableGravity(true);
					Mesh->WakeAllRigidBodies();
					Mesh->bPauseAnims = true;   // physics has the body now: no pose to work out
					Mesh->SetAllPhysicsLinearVelocity(Mind.Thrown * 0.85f + FVector(0, 0, Mind.Thrown.Size() > 600.0f ? 160.0f : 60.0f));   // a blast lifts them
					Mesh->AddImpulseToAllBodiesBelow(Mind.Thrown * 0.25f, TEXT("spine_02"), true, true);
				}
				else
				{
					Mind.bRagdoll = true;   // no physics asset: the fall clip stands
				}
			}
			if (Mind.bRagdoll && !Mind.bPutAway && Body->GetMesh()->IsSimulatingPhysics()
				&& Body->GetMesh()->GetBoneLocation(TEXT("pelvis")).Z < FloorZ - 300.0f)
			{
				// Through the floor (it must never happen; if it does, the body is gone, not falling forever).
				Body->GetMesh()->SetSimulatePhysics(false);
				Body->SetActorHiddenInGame(true);
				Mind.bPutAway = true;
				continue;
			}
			if (!Mind.Slide.IsNearlyZero())
			{
				Body->AddActorWorldOffset(Mind.Slide * DeltaSeconds, false);
				Mind.Slide *= FMath::Exp(-7.0f * DeltaSeconds);
				if (Mind.Slide.SizeSquared() < 25.0f)
				{
					Mind.Slide = FVector::ZeroVector;
				}
			}
			if (Mind.Eyes > 0.0f)
			{
				Mind.Eyes = FMath::Max(0.0f, Mind.Eyes - DeltaSeconds / 0.22f);   // the eyes go out
				Body->SetEyes(Mind.Eyes);
			}
			if (Mind.bRagdoll && !Mind.bLogged && Age > 2.0f && Body->GetMesh()->IsSimulatingPhysics() && Count < 30)
			{
				Mind.bLogged = true;
				UE_LOG(LogTemp, Display, TEXT("ACCharge ragdoll: pelvis %.0f cm above the floor 2 s after the kill, gravity %d, speed %.0f"),
					Body->GetMesh()->GetBoneLocation(TEXT("pelvis")).Z - FloorZ, Body->GetMesh()->IsGravityEnabled() ? 1 : 0, Body->GetMesh()->GetPhysicsLinearVelocity(TEXT("pelvis")).Size());
			}
			if (!Mind.bFallHeard && Age > 0.6f)
			{
				Mind.bFallHeard = true;
				if (Spaced(TEXT("fall"), 0.09))
				{
					UACSoundBank::Play(this, TEXT("fall"), 0.45f, 1.0f, 0.12f, Body->GetRootComponent());
				}
			}
			if (!Mind.bPaused && Age > 2.5f)
			{
				Mind.bPaused = true;
				Body->GetMesh()->bPauseAnims = true;   // a body on the floor costs nothing
				if (Body->GetMesh()->IsSimulatingPhysics())
				{
					Body->GetMesh()->PutAllRigidBodiesToSleep();
				}
				Body->GetMesh()->SetCastShadow(false);
			}
			if (Mind.bPaused && Age > 6.0f && !Body->WasRecentlyRendered(0.5f))
			{
				Mind.bPutAway = true;                   // long down and out of the picture: put away
				Body->SetActorHiddenInGame(true);
			}
			continue;
		}

		if (!Mind.Shove.IsNearlyZero())
		{
			Body->AddActorWorldOffset(Mind.Shove * DeltaSeconds, true);
			Mind.Shove *= FMath::Exp(-12.0f * DeltaSeconds);
			if (Mind.Shove.SizeSquared() < 100.0f)
			{
				Mind.Shove = FVector::ZeroVector;
			}
		}
		const FVector At = Body->GetActorLocation();
		const FVector ToHim = (HimAt - At).GetSafeNormal2D();
		const float Dist = FVector::Dist2D(HimAt, At);
		// Detail by distance (113 standing bodies were 9 ms of the game thread, measured): far ones animate at a low
		// rate and keep their feet still unless they are coming for him.
		{
			const bool bFar = Mind.bFar ? Dist > 2000.0f : Dist > 2400.0f;
			if (bFar != Mind.bFar)
			{
				Mind.bFar = bFar;
				Body->GetMesh()->SetComponentTickInterval(bFar ? 0.12f : 0.0f);
			}
			const bool bFeet = !bFar || Mind.State == EMind::Rushing || Mind.State == EMind::Backing || bLastOnes;
			UCharacterMovementComponent* Feet = Body->GetCharacterMovement();
			if (Mind.State != EMind::Idle && Mind.State != EMind::Turning && Feet->IsComponentTickEnabled() != bFeet)
			{
				Feet->SetComponentTickEnabled(bFeet);
			}
		}
		// A shout now and then from those who have seen him (more in the first seconds after his scream); never over his.
		if (!Mind.bSpoke && Mind.State != EMind::Idle && Mind.State != EMind::Dead && Dist < 1600.0f
			&& FPlatformTime::Seconds() - BarkAt > 1.0)
		{
			const bool bJustNow = FPlatformTime::Seconds() - RoarAt < 3.0;
			if (FMath::FRand() < DeltaSeconds * (bJustNow ? 1.2f : 0.25f) && Spaced(TEXT("firm"), bJustNow ? 0.35 : 1.1))
			{
				FirmShout(Index);
			}
		}
		const auto Face = [Body, DeltaSeconds](const FVector& Dir, float Rate)
		{
			if (!Dir.IsNearlyZero())
			{
				Body->SetActorRotation(FMath::RInterpConstantTo(Body->GetActorRotation(), FRotator(0, Dir.Rotation().Yaw, 0), DeltaSeconds, Rate));
			}
		};

		// Room to stand: no two in one place.
		FVector Apart = FVector::ZeroVector;
		for (int32 Other = FMath::Max(0, Index - 12); Other < FMath::Min(Minds.Num(), Index + 12); ++Other)
		{
			const AACCrowd* OtherBody = Minds[Other].Body.Get();
			if (Other != Index && OtherBody && Minds[Other].State != EMind::Dead)
			{
				const FVector Away = At - OtherBody->GetActorLocation();
				const float Near = Away.Size2D();
				if (Near < 95.0f && Near > 1.0f)
				{
					Apart += Away.GetSafeNormal2D() * (95.0f - Near) / 95.0f;
				}
			}
		}

		if (Mind.Role == ERole::Door && Count >= AACDirector::CountFour - 1)
		{
			// The last of them: alone at the doors, he draws. The scene ends on an exchange, his choice how.
			Mind.Role = ERole::Gun;
			Burst(TEXT("last"));
			Body->LookToward(true, HimAt + FVector(0, 0, 60.0f));
			SetState(Mind, EMind::Drawing, 0.6f);
			UACSoundBank::Ambience(this, NAME_None, 0.0f, 1.0f);   // the hall goes quiet for him
		}
		if (Mind.Role == ERole::Door)
		{
			// The last of them waits at the court's doors, and watches him come.
			if (Count >= 90 || Dist < 1500.0f)
			{
				Body->LookToward(true, HimAt + FVector(0, 0, 60.0f));
			}
			Face(ToHim, 90.0f);
			continue;
		}

		switch (Mind.State)
		{
		case EMind::Idle:
			if (bLastOnes && Mind.AlertAt < 0.0)
			{
				Mind.AlertAt = T;
			}
			Face((Mind.Talk - At).GetSafeNormal2D(), 60.0f);
			if (Mind.AlertAt >= 0.0 && T >= Mind.AlertAt)
			{
				Body->GetCharacterMovement()->SetComponentTickEnabled(true);
				Body->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
				Body->LookToward(true, HimAt + FVector(0, 0, 60.0f));   // the head first
				SetState(Mind, EMind::Turning, FMath::FRandRange(0.2f, 0.45f));
			}
			break;
		case EMind::Turning:
			Body->LookToward(true, HimAt + FVector(0, 0, 60.0f));
			Face(ToHim, 360.0f);
			if (Age >= Mind.Wait)
			{
				if (Mind.Role == ERole::Knife || Mind.Role == ERole::Sword || Mind.Role == ERole::Heavy)
				{
					Body->Hold(Mind.Role == ERole::Sword ? EACHeld::Sword : (Mind.Role == ERole::Heavy ? EACHeld::None : EACHeld::KnifeForward), EACHeld::None);
					if (Mind.Role == ERole::Sword && SwordMesh)
					{
						Body->RightItem->SetStaticMesh(SwordMesh);
					}
					UACSoundBank::Play(this, TEXT("knife_draw"), 0.35f, 1.0f, 0.1f, Body->GetRootComponent());
					SetState(Mind, EMind::Rushing);
				}
				else if (Dist < 700.0f && Mind.Role != ERole::Shotgun)
				{
					SetState(Mind, EMind::Backing, FMath::FRandRange(0.6f, 1.2f));   // the near ones give ground first
				}
				else
				{
					SetState(Mind, EMind::Drawing, 0.4f);
				}
			}
			break;
		case EMind::Backing:
			Face(ToHim, 360.0f);
			Body->Steer(-ToHim + Apart, 170.0f, false);
			if (Age >= Mind.Wait)
			{
				SetState(Mind, EMind::Drawing, 0.4f);
			}
			break;
		case EMind::Drawing:
			Face(ToHim, 360.0f);
			if (Age < DeltaSeconds * 1.5f)
			{
				Body->Hold(EACHeld::Pistol, EACHeld::None);
				if (Mind.Role == ERole::Shotgun && SawnOffMesh)
				{
					Body->RightItem->SetStaticMesh(SawnOffMesh);   // a sawn-off: he has to come close to use it
				}
				Body->StopClip(0.15f);
				Body->ShowPose(EACPose::Aim);   // the arm out at him (the Pistol_Aim clip is a low ready on these bodies)
				UACSoundBank::Play(this, TEXT("cock"), 0.3f, 1.0f, 0.1f, Body->GetRootComponent());
			}
			if (Age >= Mind.Wait)
			{
				SetState(Mind, EMind::Waiting, FMath::FRandRange(0.2f, 1.0f));
			}
			break;
		case EMind::Waiting:
			Face(ToHim, 300.0f);
			if (Mind.Role == ERole::Shotgun)
			{
				// The sawn-off walks in, steady, and fires from close.
				Body->Steer(ToHim + Apart, Dist > 650.0f ? 150.0f : 40.0f, false);
				if (Age >= Mind.Wait && Busy(EMind::Aiming) < Shooters + 1 && Dist < 820.0f && Dist > 150.0f)
				{
					SetState(Mind, EMind::Aiming, Tell * 1.15f);
					Body->ShowPose(EACPose::Aim);   // up, at him
				}
			}
			else if (Mind.Role == ERole::Gun)
			{
				// Edge sideways while waiting a turn; take the shot when the hall has room for another.
				const FVector Side = FVector::CrossProduct(FVector::UpVector, ToHim) * ((Index % 2) ? 1.0f : -1.0f);
				if (bLastOnes && Dist > 700.0f)
				{
					Body->Steer(ToHim + Apart, 240.0f, false);   // closing in, gun up
				}
				else
				{
					Body->Steer(Side * 0.6f + Apart + (Dist < 450.0f ? -ToHim : FVector::ZeroVector), 90.0f, false);
				}
				if (Age >= Mind.Wait && Busy(EMind::Aiming) < Shooters && Dist < 2600.0f && Dist > 220.0f)
				{
					SetState(Mind, EMind::Aiming, Tell);
					Body->ShowPose(EACPose::Aim);   // up, at him
				}
			}
			else if (Age >= Mind.Wait)
			{
				SetState(Mind, EMind::Rushing);
			}
			break;
		case EMind::Aiming:
			Face(ToHim, 540.0f);
			if (Age >= Mind.Wait)
			{
				// The shot. His guard sends it back; his step lets it pass; otherwise it finds him.
				const FVector From = Muzzle(Body);
				const FVector Chest = HimAt + FVector(0, 0, 40.0f);
				UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
				UACSoundBank::Play(this, TEXT("pistol"), 0.55f * SfxLevel(), 0.92f, 0.06f, Body->GetRootComponent());
				Body->PlayClip(TEXT("Pistol_Fire"), 0.03f, 0.2f, false, true);
				if (Mind.Role == ERole::Shotgun)
				{
					// A sawn-off is not a bullet the knife can send back: his step (Space) lets it pass.
					UACSoundBank::Play(this, TEXT("charge_sawnoff"), 0.6f * SfxLevel(), 0.92f, 0.05f, Body->GetRootComponent());
					const bool bClear = bUntouchable || Now() <= ParryUntil || Dist > 900.0f;
					if (Combat)
					{
						for (int32 Pellet = -1; Pellet <= 1; ++Pellet)
						{
							Combat->Tracer(From, Chest + FVector::CrossProduct(FVector::UpVector, ToHim) * (Pellet * 70.0f + (bClear ? 110.0f : 0.0f)));
						}
					}
					if (!bClear)
					{
						Struck(At, true);
					}
					SetState(Mind, EMind::Recover, FMath::FRandRange(1.4f, 2.2f));
					break;
				}
				if (Now() <= ParryUntil)
				{
					if (Combat)
					{
						Combat->Tracer(From, Chest);
						Combat->Sparks(Chest + ToHim * -30.0f, -ToHim, 9, 340.0f);   // a tight spray at the knife (the parry's fan filled the lens)
						UACSoundBank::Play(this, TEXT("parry"), 0.6f, 1.05f, 0.05f);
						Combat->Tracer(Him->LeftItemPoint(10.0f, 0.0f), Body->GetActorLocation() + FVector(0, 0, 50.0f));
						Combat->SlowBeat(0.45f, 0.25f);
					}
					UACSoundBank::Play(this, TEXT("charge_return"), 0.95f, 1.0f, 0.06f);
					Burst(TEXT("return"));
					Him->Kick(1.0f);
					Kill(Index, -ToHim, EKill::Returned);   // down its own line
					break;
				}
				if (bUntouchable)
				{
					if (Combat)
					{
						Combat->Tracer(From, Chest + FVector::CrossProduct(FVector::UpVector, ToHim) * 90.0f);
					}
					UACSoundBank::Play(this, TEXT("ricochet"), 0.5f, 1.1f, 0.1f);
				}
				else
				{
					if (Combat)
					{
						Combat->Tracer(From, Chest);
					}
					Struck(At, false);
				}
				SetState(Mind, EMind::Recover, FMath::FRandRange(1.1f, 2.0f));
			}
			break;
		case EMind::Recover:
			Face(ToHim, 200.0f);
			Body->Steer(Apart, 60.0f, false);
			if (Age >= Mind.Wait)
			{
				SetState(Mind, (Mind.Role == ERole::Gun || Mind.Role == ERole::Shotgun) ? EMind::Waiting : EMind::Rushing, FMath::FRandRange(0.1f, 0.8f));   // a gunman goes back to his gun (a sawn-off man used to rush in with a thrust)
			}
			break;
		case EMind::Rushing:
		{
			const bool bSword = Mind.Role == ERole::Sword;
			const bool bHeavy = Mind.Role == ERole::Heavy;
			Body->Steer(ToHim + Apart * 1.5f, bHeavy ? 200.0f : (Dist > 600.0f ? 360.0f : 230.0f), true);
			if (Dist < (bSword || bHeavy ? 235.0f : 175.0f) && Busy(EMind::Winding) < Blades)
			{
				Face(ToHim, 720.0f);
				Body->PlayClip(bHeavy ? TEXT("Atk_Heavy") : (bSword ? TEXT("Atk_Cut") : TEXT("Atk_Thrust")), 0.06f, 0.2f);
				Body->SetGlint(!bHeavy);   // the tell: the blade flares (a heavy's is his size and his wind-up)
				SetState(Mind, EMind::Winding, bHeavy ? 0.85f : (bSword ? 0.6f : 0.5f));
			}
		}
			break;
		case EMind::Winding:
			Face(ToHim, 540.0f);
			if (Age >= Mind.Wait)
			{
				Body->SetGlint(false);
				if (Dist < (Mind.Role == ERole::Sword || Mind.Role == ERole::Heavy ? 310.0f : 240.0f))
				{
					if (Now() <= ParryUntil)
					{
						if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
						{
							Combat->Sparks((At + HimAt) * 0.5f + FVector(0, 0, 40.0f), ToHim, 10, 360.0f);
							UACSoundBank::Play(this, TEXT("parry_heavy"), 0.6f, 1.0f, 0.05f);
						}
						Kill(Index, -ToHim, EKill::Riposte);   // the blow thrown off and answered
						break;
					}
					if (!bUntouchable)
					{
						Struck(At, Mind.Role == ERole::Sword || Mind.Role == ERole::Heavy);
					}
				}
				SetState(Mind, EMind::Recover, FMath::FRandRange(0.6f, 1.0f));
			}
			break;
		default:
			break;
		}
	}
}

// ------------------------------------------------------------------------------------------------ the hall answers

void AACCharge::TickHall(float DeltaSeconds)
{
	const AACPlayer* Him = Player.Get();
	if (!Him)
	{
		return;
	}
	if (KillLight)
	{
		const float Since = static_cast<float>(FPlatformTime::Seconds() - KillLightAt);
		SetLit(KillLight, Since < 0.14f ? 3200.0f * (1.0f - Since / 0.14f) : 0.0f);
	}
	const float FlareAge = static_cast<float>(FPlatformTime::Seconds() - FlareAt);
	const float Flare = FlareAge < 0.35f ? FlareStrength * (1.0f - FlareAge / 0.35f) : 0.0f;
	// The lamps die behind him, rank by rank, once the killing has begun.
	const float HimAlong = AlongOf(Him->GetActorLocation());
	const double T = Now();
	for (FLamp& Lamp : Lamps)
	{
		ALight* Light = Lamp.Light.Get();
		if (!Light)
		{
			continue;
		}
		// A lamp goes out when everyone who stood in its light is dead: the hall darkens where the firm is gone and
		// stays lit where some of them remain (which also shows him where the last ones are).
		if (Lamp.DieAt < 0.0 && Count >= 4 && Spaced(TEXT("lampcheck"), 0.0))
		{
			bool bAnyone = false;
			const FVector Pool = Light->GetActorLocation();
			for (const FMind& Mind : Minds)
			{
				const AACCrowd* Body = Mind.Body.Get();
				if (Body && !Mind.bReserve && Mind.State != EMind::Dead && FVector::DistSquared2D(Body->GetActorLocation(), Pool) < 1000.0f * 1000.0f)
				{
					bAnyone = true;
					break;
				}
			}
			if (!bAnyone)
			{
				Lamp.DieAt = T + FMath::FRandRange(0.1f, 0.6f);
			}
		}
		if (Lamp.DieAt < 0.0 || T < Lamp.DieAt)
		{
			SetLit(Light->GetLightComponent(), Lamp.Base * (1.0f + Flare));   // the flare and the pulse
		}
		if (DoneAt >= 0.0)
		{
			// The 114th is down: the house lights come up, as on a set after "cut", and the hall shows what he did
			// (it was a black frame: the lamps had died with their people and the spot went out).
			const float Up = FMath::Clamp(static_cast<float>(FPlatformTime::Seconds() - DoneAt - 0.12) / 0.55f, 0.0f, 1.0f);
			const float From = Lamp.DieAt >= 0.0 && T >= Lamp.DieAt ? 0.12f : 1.0f;
			SetLit(Light->GetLightComponent(), Lamp.Base * FMath::Lerp(From, 1.0f, Up * Up * (3.0f - 2.0f * Up)));
			continue;
		}
		if (Lamp.DieAt >= 0.0 && T >= Lamp.DieAt)
		{
			if (!Lamp.bHeard)
			{
				Lamp.bHeard = true;
				Burst(TEXT("lamp"));
				UACSoundBank::Play(this, TEXT("charge_lamp"), 0.55f, FMath::FRandRange(0.85f, 1.05f), 0.0f, Light->GetRootComponent());
				// The bulb pops: sparks rain from it to the floor while it stutters out.
				if (UACCombatSubsystem* Clang = GetWorld()->GetSubsystem<UACCombatSubsystem>(); Clang && CVarF(TEXT("ac.ChargeLampSparks"), 1.0f) > 0.0f)
				{
					Clang->Sparks(Light->GetActorLocation() - FVector(0, 0, 30.0f), FVector(FMath::FRandRange(-0.3f, 0.3f), FMath::FRandRange(-0.3f, 0.3f), -1.0f), 46, 260.0f);
				}
			}
			const float Age = static_cast<float>(T - Lamp.DieAt);
			// A pop, a stutter, then down to an ember: the hall goes dark behind him, but never where he stands.
			const float Ember = FMath::Abs(Lamp.Along - HimAlong) < 900.0f ? 0.55f : (Mono && Mono->BlendWeight > 0.0f ? 0.24f : 0.12f);   // in black and white an ember of 0.12 left the far hall black
			const float Left = Age < 0.06f ? 2.5f : Age < 0.35f ? (FMath::FRand() < 0.5f ? 0.15f : 1.0f) : Ember;
			SetLit(Light->GetLightComponent(), Lamp.Base * Left);
		}
	}
}

void AACCharge::Flourish(const FVector& Dir)
{
	// The chain's reward: time slows and he turns once through everyone round him.
	AACPlayer* Him = Player.Get();
	if (!Him)
	{
		return;
	}
	bFlourishReady = false;
	Him->SetGlint(false);
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->SlowBeat(0.55f, 0.2f);
	}
	Him->PlayBlow(TEXT("Atk_Sweep"), 0.73f, 0.12f);
	Him->Kick(1.5f);
	UACSoundBank::Play(this, TEXT("swing"), 1.0f, 0.75f, 0.02f);
	UACSoundBank::Play(this, TEXT("charge_boom"), 0.5f, 1.15f, 0.02f);
	Rage(1.0f, true);
	FlareAt = FPlatformTime::Seconds();
	FlareStrength = 2.5f;   // the hall's lamps flare with it
	React(Him->GetActorLocation(), CVarChargeFlourishReach.GetValueOnGameThread() * 1.8f, 150.0f, true);
	const FVector At = Him->GetActorLocation();
	const float Reach = CVarChargeFlourishReach.GetValueOnGameThread() * (Arm == EArm::Sword ? 1.4f : 1.0f);
	TArray<TPair<float, int32>> Round;
	for (int32 Index = 0; Index < Minds.Num(); ++Index)
	{
		const FMind& Mind = Minds[Index];
		const AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.bReserve || Mind.State == EMind::Dead || Mind.Role == ERole::Door)
		{
			continue;
		}
		const float Dist = FVector::Dist2D(Body->GetActorLocation(), At);
		if (Dist <= Reach)
		{
			Round.Add({ Dist, Index });
		}
	}
	Round.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
	for (int32 Slot = 0; Slot < FMath::Min(Round.Num(), 7); ++Slot)
	{
		const AACCrowd* Body = Minds[Round[Slot].Value].Body.Get();
		Kill(Round[Slot].Value, Body ? (Body->GetActorLocation() - At).GetSafeNormal2D() : Dir, EKill::Rank);
	}
	++Flourishes;
}

void AACCharge::Burst(const TCHAR* What)
{
	// Testing (-ACChargeBurst): every frame for a moment from the player's camera, at the first few of each kind of
	// moment, so motion is judged on a sequence and not one still.
	static FString Only;
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("ACChargeBurst")) || FParse::Value(FCommandLine::Get(), TEXT("ACChargeBurst="), Only, false);
	static TArray<FString> Kinds;   // a list, whole names ("blast" is not "last")
	if (Kinds.Num() == 0 && !Only.IsEmpty())
	{
		Only.ParseIntoArray(Kinds, TEXT(","));
	}
	int32& Taken = BurstsOf.FindOrAdd(What);
	const bool bWanted = Kinds.Num() == 0 || Kinds.Contains(FString(What));
	if (!bOn || !bWanted || BurstLeft > 0 || Taken >= 2 || (FCString::Strcmp(What, TEXT("step")) == 0 && Count < 3))
	{
		return;
	}
	++Taken;
	// -ACChargeClose: the camera beside his right hand through every burst (FParse::Value stops at a comma, so it is
	// a switch of its own).
	static const bool bClose = FParse::Param(FCommandLine::Get(), TEXT("ACChargeClose"));
	if (FCString::Strncmp(What, TEXT("take"), 4) == 0 || bClose)
	{
		CloseUntil = FPlatformTime::Seconds() + (bClose ? 2.5 : 0.9);   // testing: the camera beside his right hand
	}
	BurstName = FString::Printf(TEXT("burst_%s%d"), What, Taken);
	BurstLeft = 16;
}

void AACCharge::NudgeDead(const FVector& At, float Radius, const FVector& Dir, float Speed)
{
	// His note: "more reactive enemy bodies". The dead lie by physics; he goes through them, a blast goes through them,
	// and they move: thrown aside along the way he went, a little up, by how near they were.
	if (CVarF(TEXT("ac.ChargeNudge"), 1.0f) <= 0.0f)
	{
		return;
	}
	for (FMind& Mind : Minds)
	{
		AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.State != EMind::Dead || !Mind.bRagdoll || Mind.bPutAway)
		{
			continue;
		}
		USkeletalMeshComponent* Mesh = Body->GetMesh();
		if (!Mesh || !Mesh->IsSimulatingPhysics())
		{
			continue;
		}
		const FVector Pelvis = Mesh->GetBoneLocation(TEXT("pelvis"));
		const float Dist = FVector::Dist2D(Pelvis, At);
		if (Dist > Radius)
		{
			continue;
		}
		const double Real = FPlatformTime::Seconds();
		if (Real - Mind.NudgedAt < 0.3)
		{
			continue;
		}
		Mind.NudgedAt = Real;
		const float Near = 1.0f - Dist / Radius;
		const FVector Away = (Dir.GetSafeNormal2D() * 0.7f + (Pelvis - At).GetSafeNormal2D() * 0.3f).GetSafeNormal2D();
		Mesh->AddImpulse((Away + FVector(0, 0, 0.35f)) * Speed * (0.4f + 0.6f * Near) * CVarF(TEXT("ac.ChargeNudge"), 1.0f), NAME_None, true);
	}
}

void AACCharge::Bleed(const FVector& At, const FVector& Dir, int32 Drops, float Speed)
{
	const int32 Spray = FMath::Max(2, FMath::RoundToInt(Drops * CVarChargeBleed.GetValueOnGameThread()));
	if (MonoBlood && Mono && Mono->BlendWeight > 0.0f)
	{
		// The key-green blood the black and white turns red.
		if (UNiagaraComponent* Fx = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), MonoBlood, At,
			Dir.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector).Rotation(), FVector::OneVector, true, false, ENCPoolMethod::AutoRelease))
		{
			Fx->SetVariableInt(TEXT("User.Count"), Spray);
			Fx->SetVariableFloat(TEXT("User.Speed"), Speed);
			Fx->Activate(true);
		}
		return;
	}
	if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Combat->Blood(At, Dir, FMath::Max(2, FMath::RoundToInt(Drops * CVarChargeBleed.GetValueOnGameThread())), Speed);
	}
}

bool AACCharge::Bark()
{
	// His screamed lines (his play: "I loved her!", "You animals!", "What haven't I done for you!!", "Why me" ...),
	// each once before any comes round again, never over another of his.
	AACPlayer* Him = Player.Get();
	if (!Him)
	{
		return false;
	}
	if (BarkBag.Num() == 0)
	{
		for (int32 N = 1; N <= 10; ++N)
		{
			if (N == 4)
			{
				continue;   // "Why me?!" was made howled: his play, Nov 16 00:00, "the random wolf howl like goofy 'Owwww'" (he picked it out)
			}
			BarkBag.Insert(N, FMath::RandRange(0, BarkBag.Num()));
		}
		if (BarksSaid == 0)
		{
			// his play, Nov 16 00:00: after "You put her in my house!" the first thing he screams is "I loved her!" (a random
			// "He was my brother!" there did not follow); the rest in any order
			BarkBag.Remove(1);
			BarkBag.Add(1);
		}
	}
	const FName Line(*FString::Printf(TEXT("gr_clyde_bark_%d"), BarkBag.Pop()));
	if (!UACSoundBank::Exists(this, Line))
	{
		return false;
	}
	const double Real = FPlatformTime::Seconds();
	BarkAt = Real;
	RageAt = Real + UACSoundBank::Duration(this, Line);   // no grunt over it
	// Heard over the music and the drums (measured: the lines are mastered 3 dB under his grunts and sat under the bed):
	// louder, and the bed steps back while he says it.
	UACSoundBank::Play(this, Line, 1.4f, 1.0f, 0.0f, Him->GetRootComponent());
	++BarksSaid;
	// and written, as his entrance line is (his play: "the dialogue is a little hard to make out")
	static const TCHAR* const Words[] = { TEXT("I loved her!"), TEXT("You animals!"), TEXT("What haven't I done for you?!"), TEXT("Why me?!"),
		TEXT("Eleven years!"), TEXT("She was my wife!"), TEXT("Look at me!"), TEXT("Who's next?!"), TEXT("You took everything!"), TEXT("He was my brother!") };
	const int32 Said = FCString::Atoi(*Line.ToString().RightChop(14)) - 1;   // gr_clyde_bark_N: the number after its 14 letters
	if (AACDirector* Film = Cast<AACDirector>(Director.Get()); Film && Words[FMath::Clamp(Said, 0, 9)])
	{
		Film->Speaker = TEXT("CLYDE");
		Film->Line = Words[FMath::Clamp(Said, 0, 9)];
		SubtitleShown = Film->Line;
		SubtitleUntil = Real + UACSoundBank::Duration(this, Line) + 0.7;
	}
	DuckUntil = Real + UACSoundBank::Duration(this, Line) + 0.2;
	SetMusic(MusicWant, 0.12f);
	return true;
}

float AACCharge::SfxLevel() const
{
	return FPlatformTime::Seconds() < DuckUntil ? 0.55f : 1.0f;
}

bool AACCharge::Laugh()
{
	AACPlayer* Him = Player.Get();
	const double Real = FPlatformTime::Seconds();
	if (!Him || Real - LaughAt < 7.0 || Real - BarkAt < 2.0 || Real < DuckUntil)
	{
		return false;
	}
	const FName Take(*FString::Printf(TEXT("gr_clyde_laugh_%d"), FMath::RandRange(1, 3)));
	if (!UACSoundBank::Exists(this, Take))
	{
		return false;
	}
	LaughAt = Real;
	BarkAt = Real;
	RageAt = Real + UACSoundBank::Duration(this, Take);
	DuckUntil = Real + UACSoundBank::Duration(this, Take);
	UACSoundBank::Play(this, Take, 1.3f, 1.0f, 0.0f, Him->GetRootComponent());
	SetMusic(MusicWant, 0.12f);
	return true;
}

void AACCharge::FirmDies(int32 Index)
{
	AACCrowd* Body = Minds.IsValidIndex(Index) ? Minds[Index].Body.Get() : nullptr;
	if (!Body || !Spaced(TEXT("death"), 0.09))
	{
		return;   // many at once: one cry a beat, not a wall
	}
	const USkeletalMesh* Asset = Body->GetMesh() ? Body->GetMesh()->GetSkeletalMeshAsset() : nullptr;
	const FString Mesh = Asset ? Asset->GetName() : FString();
	const bool bWoman = Mesh.Contains(TEXT("SuitW")) || Mesh.Contains(TEXT("Ponytail")) || Mesh.Contains(TEXT("Women"));
	const FString Voice = bWoman ? FString::Printf(TEXT("f%d"), 1 + Index % 2) : FString::Printf(TEXT("m%d"), 1 + Index % 3);
	// (his play, Nov 15 evening: "one of the people's dying voice sounds like a wolf's howl, it's very goofy": m2's and m1's
	// second cries are long, pure-toned and falling; the short first ones only for those two voices)
	const int32 Take = (Voice == TEXT("m1") || Voice == TEXT("m2")) ? 1 : FMath::RandRange(1, 2);
	const FName Cry(*FString::Printf(TEXT("gr_firm_%s_die_%d"), *Voice, Take));
	if (UACSoundBank::Exists(this, Cry))
	{
		UACSoundBank::Play(this, Cry, 1.1f * SfxLevel(), FMath::FRandRange(0.96f, 1.04f), 0.0f, Body->GetRootComponent());
	}
	else
	{
		Body->Grunt(TEXT("hurt"), 0.7f, 0.45f);
	}
}

void AACCharge::Stain(const FVector& At, float Radius, float Delay, float Grow, float From)
{
	if (!StainMat)
	{
		return;
	}
	const FVector Floor(At.X, At.Y, FloorZ);
	UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(GetWorld(), StainMat, FVector(40.0f, Radius, Radius), Floor,
		FRotator(-90.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), 0.0f);
	if (!Decal)
	{
		return;
	}
	Decal->SetFadeOut(Delay + CVarChargeStainLife.GetValueOnGameThread(), 2.5f, false);
	Decal->SetVisibility(Delay <= 0.0f);
	Decal->SetWorldScale3D(FVector(1.0f, From, From));
	FStain Mark;
	Mark.Decal = Decal;
	Mark.Born = FPlatformTime::Seconds() + Delay;
	Mark.Grow = Grow;
	Mark.From = From;
	Stains.Add(Mark);
	if (Stains.Num() > 260)
	{
		if (UDecalComponent* Old = Stains[0].Decal.Get())
		{
			Old->DestroyComponent();
		}
		Stains.RemoveAt(0);
	}
}

void AACCharge::TickStains()
{
	const double Real = FPlatformTime::Seconds();
	// pools due under the bodies that have come to rest
	for (int32 Due = PoolsDue.Num() - 1; Due >= 0; --Due)
	{
		if (Real < PoolsDue[Due].At)
		{
			continue;
		}
		const FMind* Mind = Minds.IsValidIndex(PoolsDue[Due].Index) ? &Minds[PoolsDue[Due].Index] : nullptr;
		const AACCrowd* Body = Mind ? Mind->Body.Get() : nullptr;
		if (Body && !Mind->bPutAway && Body->GetMesh())
		{
			const FVector Pelvis = Body->GetMesh()->GetBoneLocation(TEXT("pelvis"));
			Stain(Pelvis, FMath::FRandRange(85.0f, 125.0f), 0.0f, FMath::FRandRange(1.6f, 2.4f), 0.15f);   // spreading out from under him
		}
		PoolsDue.RemoveAtSwap(Due);
	}
	for (int32 Index = Stains.Num() - 1; Index >= 0; --Index)
	{
		UDecalComponent* Decal = Stains[Index].Decal.Get();
		if (!Decal)
		{
			Stains.RemoveAtSwap(Index);
			continue;
		}
		const float Age = static_cast<float>(Real - Stains[Index].Born);
		if (Age < 0.0f)
		{
			continue;
		}
		if (!Decal->IsVisible())
		{
			Decal->SetVisibility(true);
		}
		if (Age <= Stains[Index].Grow + 0.05f)
		{
			const float A = FMath::Clamp(Age / FMath::Max(Stains[Index].Grow, 0.01f), 0.0f, 1.0f);
			const float Size = FMath::Lerp(Stains[Index].From, 1.0f, 1.0f - FMath::Square(1.0f - A));   // fast, then slow: it spreads
			Decal->SetWorldScale3D(FVector(1.0f, Size, Size));
		}
	}
}

void AACCharge::SetMusic(float Level, float Fade)
{
	MusicWant = Level;
	const bool bDucked = FPlatformTime::Seconds() < DuckUntil;
	UACSoundBank::Music(this, TEXT("music_charge"), bDucked ? FMath::Min(Level, 0.28f) : Level, Fade);
}

void AACCharge::FirmShout(int32 Index)
{
	// The firm as he comes through them (his ask: "call security, who is this, not me not me not me"): one shout each at
	// most, a man's voice or a woman's by the body, from where it stands.
	FMind& Mind = Minds[Index];
	AACCrowd* Body = Mind.Body.Get();
	if (!Body || Mind.bSpoke)
	{
		return;
	}
	Mind.bSpoke = true;
	const USkeletalMesh* Asset = Body->GetMesh() ? Body->GetMesh()->GetSkeletalMeshAsset() : nullptr;
	const FString Mesh = Asset ? Asset->GetName() : FString();
	const bool bWoman = Mesh.Contains(TEXT("SuitW")) || Mesh.Contains(TEXT("Ponytail")) || Mesh.Contains(TEXT("Women"));
	const FString Voice = bWoman ? FString::Printf(TEXT("f%d"), 1 + Index % 2) : FString::Printf(TEXT("m%d"), 1 + Index % 3);
	const FName Line(*FString::Printf(TEXT("gr_firm_%s_%d"), *Voice, FMath::RandRange(1, 4)));
	UACSoundBank::Play(this, Line, 1.15f, FMath::FRandRange(0.97f, 1.03f), 0.0f, Body->GetRootComponent());
	++ShoutsSaid;
}

void AACCharge::TickStrides(float DeltaSeconds)
{
	// His play: "the NPCs walking towards me have no walking animation". Whoever moves walks: the walking clips under
	// the pose it holds above the hips (a gun up stays up); when it stops, the pose is shown whole again.
	for (FMind& Mind : Minds)
	{
		AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.bReserve || Mind.bPutAway || Mind.State == EMind::Dead || Mind.CutAt >= 0.0)
		{
			continue;
		}
		const float Speed = Body->GetVelocity().Size2D();
		if (Speed > 25.0f)
		{
			if (!Mind.bStriding)
			{
				Mind.bStriding = true;
				const EACPose Held = Body->GetShownPose();
				Mind.StrideFrom = static_cast<uint8>(Held >= EACPose::Walk0 && Held <= EACPose::Walk7 ? EACPose::Walk0 : Held);
			}
			// A gunman on the move carries his gun down and raises it when he stands (the driver's gun pass aims a
			// raised arm at Clyde; under walking legs it pointed 23 to 30 degrees off, measured). The rest keep their pose.
			const bool bGunMan = Mind.Role == ERole::Gun || Mind.Role == ERole::Shotgun;
			const EACPose Above = bGunMan ? EACPose::Walk0 : static_cast<EACPose>(Mind.StrideFrom);
			Body->ShowStride(Above, Above == EACPose::Walk0 ? 8 : 4, Speed > 260.0f ? 27.0f : 18.0f, DeltaSeconds);
		}
		else if (Mind.bStriding)
		{
			Mind.bStriding = false;
			Body->ShowPose(static_cast<EACPose>(Mind.StrideFrom));
		}
	}
}

bool AACCharge::Fury(const UObject* WorldContext)
{
	AACCharge* Charge = Get(WorldContext);
	if (!Charge || Charge->bDone || Charge->DoneAt >= 0.0)
	{
		return false;
	}
	if (const AACDirector* Film = Cast<AACDirector>(Charge->Director.Get()); Film && Film->OwnsCamera())
	{
		return true;
	}
	Charge->DoSuper();
	return true;
}

void AACCharge::DoSuper()
{
	if (CVarF(TEXT("ac.ChargeFury"), 1.0f) > 0.0f)
	{
		DoFury();   // the held breath (ACChargeFilm.cpp)
		return;
	}
	// His fury (his play: "maybe give him like a cool down based little super attack"): time slows, he goes from one to
	// the next to the next through the nearest eight, each held where the blade found them, and they all fall together
	// as his blade goes home. Every ac.ChargeSuperCooldown seconds.
	AACPlayer* Him = Player.Get();
	const double Real = FPlatformTime::Seconds();
	if (!Him || bSuper || Move != EMove::None)
	{
		return;
	}
	if (Real < SuperReadyAt)
	{
		UACSoundBank::Play(this, TEXT("dry"), 0.6f, 0.8f, 0.03f);   // not yet
		return;
	}
	TArray<int32> Left;
	for (int32 Index = 0; Index < Minds.Num(); ++Index)
	{
		const FMind& Mind = Minds[Index];
		const AACCrowd* Body = Mind.Body.Get();
		if (Body && !Mind.bReserve && !Mind.bPutAway && Mind.State != EMind::Dead && Mind.CutAt < 0.0
			&& !(Mind.Role == ERole::Door && Count < AACDirector::CountFour - 1)
			&& FVector::Dist2D(Body->GetActorLocation(), Him->GetActorLocation()) < 1600.0f)
		{
			Left.Add(Index);
		}
	}
	if (Left.Num() == 0)
	{
		return;
	}
	// one to the next: always the nearest to where he will be
	SuperQueue.Reset();
	FVector From = Him->GetActorLocation();
	while (Left.Num() > 0 && SuperQueue.Num() < 8)
	{
		int32 Best = 0;
		for (int32 Slot = 1; Slot < Left.Num(); ++Slot)
		{
			if (FVector::DistSquared2D(Minds[Left[Slot]].Body->GetActorLocation(), From) < FVector::DistSquared2D(Minds[Left[Best]].Body->GetActorLocation(), From))
			{
				Best = Slot;
			}
		}
		SuperQueue.Add(Left[Best]);
		From = Minds[Left[Best]].Body->GetActorLocation();
		Left.RemoveAtSwap(Best);
	}
	SuperMarked.Reset();
	bSuper = true;
	SuperAt = Real;
	SuperStepAt = Real + 0.14;
	SuperReadyAt = Real + CVarChargeSuperCooldown.GetValueOnGameThread();
	++Supers;
	Burst(TEXT("super"));
	if (UACCombatSubsystem* Slow = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Slow->SlowBeat(0.14f + 0.09f * SuperQueue.Num() + 0.5f, 0.35f);
	}
	UACSoundBank::Play(this, UACSoundBank::Exists(this, TEXT("charge_super")) ? TEXT("charge_super") : TEXT("charge_boom"), 1.0f, 1.0f, 0.0f);
	Punch = FMath::Max(Punch, 12.0f);
	Rage(1.0f, true);
}

void AACCharge::TickSuper()
{
	if (FuryPhase > 0)
	{
		TickFury();
		return;
	}
	AACPlayer* Him = Player.Get();
	const double Real = FPlatformTime::Seconds();
	if (!bSuper || !Him || Real < SuperStepAt)
	{
		return;
	}
	while (SuperQueue.Num() > 0)
	{
		const int32 Index = SuperQueue[0];
		SuperQueue.RemoveAt(0);
		FMind& Mind = Minds[Index];
		AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.State == EMind::Dead || Mind.CutAt >= 0.0)
		{
			continue;
		}
		const FVector From = Him->GetActorLocation();
		FVector Dir = (Body->GetActorLocation() - From).GetSafeNormal2D();
		if (Dir.IsNearlyZero())
		{
			Dir = Him->GetActorForwardVector().GetSafeNormal2D();
		}
		FVector Land = ClampToHall(Body->GetActorLocation() + Dir * 95.0f);
		Land.Z = From.Z;
		if (UACCombatSubsystem* Streak = GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Streak->Tracer(From + FVector(0, 0, 55.0f), Land + FVector(0, 0, 55.0f));
		}
		Him->SetActorLocation(Land, false, nullptr, ETeleportType::TeleportPhysics);
		Him->SetActorRotation(FRotator(0.0f, Dir.Rotation().Yaw, 0.0f));
		Him->PlayClip(SuperMarked.Num() % 2 ? TEXT("Atk_Sweep") : TEXT("Atk_Cut"), 0.02f, 0.15f, false, false, SuperMarked.Num() % 2 ? 0.5f : 0.34f);
		// held where the blade found him (the pass's hold), eyes out, a first spray
		Mind.CutAt = Now() + 100.0;
		Mind.CutDir = Dir;
		Body->CustomTimeDilation = 0.03f;
		Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Body->SetEyes(0.0f);
		Mind.Eyes = 0.0f;
		Bleed(Body->GetActorLocation() + FVector(0, 0, 45.0f), Dir + FVector(0, 0, 0.2f), 10, 380.0f);
		FSlash Slash;
		Slash.At = Body->GetActorLocation() + FVector(0, 0, 40.0f);
		Slash.Dir = Dir;
		Slash.When = Real;
		Slash.bSword = true;
		Slashes.Add(Slash);
		if (Slashes.Num() > 12) { Slashes.RemoveAt(0); }
		UACSoundBank::Play(this, TEXT("charge_swing"), 0.5f, FMath::FRandRange(1.05f, 1.25f), 0.0f);
		SuperMarked.Add(Index);
		SuperStepAt = Real + 0.09;
		return;
	}
	// the last of them: they fall together, his blade going home
	for (int32 Slot = 0; Slot < SuperMarked.Num(); ++Slot)
	{
		if (Minds.IsValidIndex(SuperMarked[Slot]) && Minds[SuperMarked[Slot]].CutAt >= 0.0)
		{
			Minds[SuperMarked[Slot]].CutAt = Now() + 0.22 + 0.04 * Slot;
		}
	}
	bSuper = false;
	Punch = FMath::Max(Punch, 8.0f);
}

namespace
{
	// The court's blow (ACDirector::TickBench) is 0.36 s up, 0.06 held, 0.08 down: three quick knocks. The dream's one
	// blow is the same motion, its timing drawn out by 1.6 so it reads as the last one.
	const float DreamLands = 0.80f;
	const float DreamUp = 0.58f;
	const float DreamHang = 0.10f;
}

float AACCharge::StrikeDream(const UObject* WorldContext)
{
	AACCharge* Charge = Get(WorldContext);
	if (!Charge)
	{
		return DreamLands;
	}
	Charge->DreamStrikeAt = FPlatformTime::Seconds();
	Charge->DreamHangNow = DreamHang;
	// The shot is the judge, the gavel and Clyde's blade: the dead who fell by the bench (a pair of legs stood up over
	// it in the frames) are taken out of it. The film leaves the hall after the blow; nothing comes back to them.
	if (const AActor* Bench = Charge->DreamJudge.Get())
	{
		for (const FMind& Mind : Charge->Minds)
		{
			AACCrowd* Body = Mind.Body.Get();
			if (Body && FVector::Dist2D(Body->GetActorLocation(), Bench->GetActorLocation()) < 650.0f)
			{
				Body->SetActorHiddenInGame(true);
			}
		}
	}
	return DreamLands;
}

void AACCharge::TickDreamGavel()
{
	// His play: the dream judge's animation "doesn't match the one in the court" and "the hammer orientation is
	// completely wrong". The court's judge sits presiding, and his gavel's head lies on its sound block between blows;
	// for a blow it is raised, held, and brought down flat on the block, his arm solved to it (ACDirector::TickBench).
	// The dream judge played the standing swing clip with the gavel as it lay in his fist (it came down on its side), and
	// after the blow held it up at his chest like a cup. Now the court's routine, on a block of the dream bench: from the
	// cut to him, through the blow, and resting after it until the film leaves the hall.
	if (!DreamJudge.IsValid())
	{
		for (TActorIterator<AACFighter> It(GetWorld()); It; ++It)
		{
			if (It->ActorHasTag(TEXT("DreamJudge")))
			{
				DreamJudge = *It;
				break;
			}
		}
	}
	AACFighter* Bench = DreamJudge.Get();
	const AACDirector* Film = Cast<AACDirector>(Director.Get());
	if (!Bench || !Film)
	{
		return;
	}
	// From the last kill (the end shot can see him over Clyde's shoulder) he presides as the court's judge: seated, the
	// gavel's head on its block. The cut to him then finds it there (the first frame of the cut had it upright in his
	// fist while his arm took hold of it).
	const bool bOn = Film->GetBeat() == EACBeat::Rampage && (bDone || DreamStrikeAt >= 0.0);
	if (!bOn)
	{
		if (bDreamResting)
		{
			Bench->RestRightThing(FVector::ZeroVector, FVector::ForwardVector, 0.0f, 0.0f);
			bDreamResting = false;
			DreamStrikeAt = -1.0;
		}
		return;
	}
	if (!bDreamResting)
	{
		bDreamResting = true;
		if (Bench->GetMesh() && !Bench->Tags.Contains(TEXT("Seated")))
		{
			Bench->Tags.Add(TEXT("Seated"));
			Bench->GetMesh()->AddRelativeLocation(FVector(0.0f, 0.0f, -30.0f));   // as ACDirector seats him for the shot
		}
	}
	const float Since = DreamStrikeAt >= 0.0 ? static_cast<float>(FPlatformTime::Seconds() - DreamStrikeAt) : -1.0f;
	const FVector At = Bench->GetActorLocation();
	const FVector Ahead = Bench->GetActorForwardVector().GetSafeNormal2D();
	const FVector Beside = FVector::CrossProduct(FVector::UpVector, Ahead);
	// the dream bench's top, under his reach: a trace down a little ahead of him
	static float Top = 0.0f;
	if (Top == 0.0f)
	{
		FHitResult Hit;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(ACDreamBench), false, Bench);
		const FVector Probe = FVector(At.X, At.Y, At.Z) + Ahead * 40.0f;
		Top = GetWorld()->LineTraceSingleByChannel(Hit, Probe + FVector(0, 0, 120.0f), Probe - FVector(0, 0, 400.0f), ECC_Visibility, Query) ? Hit.ImpactPoint.Z : At.Z - 10.0f;
	}
	// a sound block as the court's: a palm across, a finger thick, the court's own mesh and wood
	const float BlockTall = 3.0f;
	const FVector BlockAt = FVector(At.X, At.Y, Top + BlockTall * 0.5f) + Ahead * 38.0f + Beside * 20.0f;
	if (!DreamBlock.IsValid())
	{
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			const UStaticMeshComponent* Court = It->ActorHasTag(TEXT("SoundBlock")) ? It->FindComponentByClass<UStaticMeshComponent>() : nullptr;
			if (!Court || !Court->GetStaticMesh())
			{
				continue;
			}
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (AStaticMeshActor* Copy = GetWorld()->SpawnActor<AStaticMeshActor>(BlockAt, FRotator::ZeroRotator, Params))
			{
				Copy->SetMobility(EComponentMobility::Movable);
				Copy->GetStaticMeshComponent()->SetStaticMesh(Court->GetStaticMesh());
				for (int32 Slot = 0; Slot < Court->GetNumMaterials(); ++Slot)
				{
					Copy->GetStaticMeshComponent()->SetMaterial(Slot, Court->GetMaterial(Slot));
				}
				Copy->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Copy->SetActorScale3D(FVector(0.11f, 0.11f, BlockTall / 100.0f));
				DreamBlock = Copy;
			}
			break;
		}
	}
	if (AActor* Block = DreamBlock.Get())
	{
		Block->SetActorLocation(BlockAt);
	}
	const FVector BlockTop = BlockAt + FVector(0, 0, BlockTall * 0.5f);
	const float Lands = DreamUp + DreamHangNow + (DreamLands - DreamUp - DreamHang);   // the hang is the edit's to set
	float Lift = 0.0f, Tilt = 0.0f;
	if (Since >= 0.0f && Since < Lands)
	{
		if (Since < DreamUp)
		{
			const float A = Since / DreamUp;
			Lift = 1.0f - FMath::Square(1.0f - A);
		}
		else if (Since < DreamUp + DreamHangNow)
		{
			Lift = 1.0f;
		}
		else
		{
			const float A = (Since - DreamUp - DreamHangNow) / (Lands - DreamUp - DreamHangNow);
			Lift = 1.0f - A * A;
		}
		Tilt = 0.55f * Lift;
	}
	else if (Since >= Lands && Since < Lands + 0.22f)
	{
		// it lands, jumps a finger's width, and settles (as the court's)
		const float A = (Since - Lands) / 0.22f;
		Lift = 0.05f * FMath::Sin(A * PI) * (1.0f - A);
	}
	const float Radius = Bench->RightThingRadius();
	const FVector Head = BlockTop + FVector(0, 0, Radius - 1.8f + 34.0f * Lift) - Ahead * 12.0f * Lift;
	Bench->RestRightThing(Head, -Ahead * 0.8f + Beside * 0.6f, Tilt, 1.0f);
}

void AACCharge::Roar(const UObject* WorldContext)
{
	// His play: "he should scream it when he does so everyone is immediately hostile". The whole hall turns on him
	// at once (a ripple from him outward), the talk stops, and the nearest of them shout.
	AACCharge* Charge = Get(WorldContext);
	AACPlayer* Him = Charge ? Charge->Player.Get() : nullptr;
	if (!Him)
	{
		return;
	}
	Charge->RoarAt = FPlatformTime::Seconds();
	Charge->Burst(TEXT("roar"));
	Charge->Alert(Him->GetActorLocation(), 100000.0f, 0.05f);
	UACSoundBank::Ambience(Charge, TEXT("amb_dream"), 0.32f, 0.4f);
	UACSoundBank::Play(Charge, TEXT("gallery_gasp"), 0.45f);
}

bool AACCharge::Spaced(const TCHAR* Kind, double Gap)
{
	// One sound of a kind at a time, at least this far apart (real seconds).
	double& Last = SoundAt.FindOrAdd(Kind, -100.0);
	const double Real = FPlatformTime::Seconds();
	if (Real - Last < Gap)
	{
		return false;
	}
	Last = Real;
	return true;
}

void AACCharge::React(const FVector& At, float Radius, float Push, bool bHeavy)
{
	for (FMind& Mind : Minds)
	{
		AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.bReserve || Mind.State == EMind::Dead || Mind.Role == ERole::Door || Mind.State == EMind::Winding || Mind.State == EMind::Aiming)
		{
			continue;
		}
		const FVector Away = Body->GetActorLocation() - At;
		const float Dist = Away.Size2D();
		if (Dist > Radius || Dist < 1.0f)
		{
			continue;
		}
		const float Near = 1.0f - Dist / Radius;
		Mind.Shove += Away.GetSafeNormal2D() * Push * (0.5f + Near) * 4.0f;   // spent over a quarter of a second
		Body->PlayClip(bHeavy || Near > 0.6f ? TEXT("Hit_Heavy") : TEXT("Hit_Light"), 0.04f, 0.2f, false, true);
		if (Mind.State == EMind::Idle && Mind.AlertAt < 0.0)
		{
			Mind.AlertAt = Now() + 0.05;   // nobody beside it is still talking
		}
	}
}

void AACCharge::Rage(float Chance, bool bCry)
{
	// He is beyond enraged (his note): a snarl or a roar on his cuts, a long cry on the big ones. Never two over
	// each other, and not on every blow (a wall of shouting is noise).
	AACPlayer* Him = Player.Get();
	const double Real = FPlatformTime::Seconds();
	if (!Him || Real - RageAt < (bCry ? 0.4 : 0.75))
	{
		return;
	}
	// His lines first, on any cut once a few seconds have passed (his play: "he should be screaming ... during the
	// fight"); the snarls fill between them, on some cuts only.
	if (!bCry && Real - BarkAt > 3.2 && FMath::FRand() < 0.75f && Bark())
	{
		return;
	}
	if (FMath::FRand() > Chance)
	{
		return;
	}
	RageAt = Real + (bCry ? 1.0 : 0.0);
	const FName Take = bCry ? FName(*FString::Printf(TEXT("gr_clyde_cry_%d"), FMath::RandRange(1, 2)))
		: FName(*FString::Printf(TEXT("gr_clyde_rage_%d"), FMath::RandRange(1, 6)));
	UACSoundBank::Play(this, Take, 1.0f, FMath::FRandRange(0.96f, 1.04f), 0.0f, Him->GetRootComponent());
}

void AACCharge::Report() const
{
	UE_LOG(LogTemp, Display, TEXT("ACCharge: heavies knocked back %d; dashes that cut %d (flash steps %d); his fury %d; his lines %d; the firm's shouts %d"), HeaviesStaggered, DashCuts, FlashSteps, Supers, BarksSaid, ShoutsSaid);
	{
		// Where the dead lie at the end (a check on the physics: none in the air, none out of the hall).
		float Highest = -1.0f;
		float FarOut = 0.0f;
		int32 Lying = 0;
		for (const FMind& Mind : Minds)
		{
			const AACCrowd* Body = Mind.Body.Get();
			if (!Body || Mind.State != EMind::Dead || Mind.bPutAway || !Mind.bRagdoll || Now() - Mind.StateAt < 2.0)   // the last few are still falling
			{
				continue;
			}
			++Lying;
			const FVector Pelvis = Body->GetMesh()->GetBoneLocation(TEXT("pelvis"));
			Highest = FMath::Max(Highest, Pelvis.Z - FloorZ);
			const FVector Local = Pelvis - Origin;
			FarOut = FMath::Max(FarOut, FMath::Abs(FVector::DotProduct(Local, Right)) - HalfWidth);
		}
		UE_LOG(LogTemp, Display, TEXT("ACCharge: %d dead on the floor; highest pelvis %.0f cm over the floor; furthest past a side wall %.0f cm"), Lying, Highest, FarOut);
	}
	UE_LOG(LogTemp, Display, TEXT("ACCharge: %d in %.1f s; knife/sword %d, shot %d, returned %d, long step and flourish %d, answered %d, sawn-off %d, skewered %d, thrown gun %d; flourishes %d; best chain %d; hits taken %d; knocked aside %d"), AACDirector::CountFour,
		FPlatformTime::Seconds() - BeganReal, KillsBy[0], KillsBy[1], KillsBy[2], KillsBy[3], KillsBy[4], KillsBy[5], KillsBy[6], KillsBy[7], Flourishes, BestChain, HitsTaken, AutoParried);
}

void AACCharge::TickCamera()
{
	AACPlayer* Him = Player.Get();
	if (Him && FollowSpot)
	{
		// The operator follows a beat behind (real time: it keeps moving through a held frame).
		const FVector Want = Him->GetActorLocation() + FVector(0, 0, 560.0f) - Forward * 90.0f;
		const float Real = static_cast<float>(FApp::GetDeltaTime());
		FollowSpot->SetWorldLocation(FMath::VInterpTo(FollowSpot->GetComponentLocation(), Want, Real, 10.0f));
		FollowSpot->SetWorldRotation(((Him->GetActorLocation() + FVector(0, 0, 60.0f)) - FollowSpot->GetComponentLocation()).Rotation());
		SetLit(FollowSpot, bDone ? 0.0f : CVarChargeSpot.GetValueOnGameThread());   // on him until the cut to the judge
	}
	if (Him && HisLight && Him->Camera)
	{
		// From whichever camera is showing (his, or the film's on the judge after the last of them).
		const APlayerCameraManager* Viewer = UGameplayStatics::GetPlayerCameraManager(this, 0);
		const FVector Lens = Viewer ? Viewer->GetCameraLocation() : Him->Camera->GetComponentLocation();
		const FVector Toward = (Lens - Him->GetActorLocation()).GetSafeNormal2D();
		const bool bFilmShot = DoneAt >= 0.0 && bDone;   // the judge's shot: in front of him, short, so the bench behind him stays dark
		HisLight->SetWorldLocation(Him->GetActorLocation() + Toward * (bFilmShot ? 100.0f : 90.0f) + FVector(0, 0, 120.0f));   // close: its short reach lands on him, not on the press round him
		HisLight->SetAttenuationRadius(bFilmShot ? 160.0f : 300.0f);
		const bool bJudgeShot = DoneAt >= 0.0 && (FPlatformTime::Seconds() - DoneAt < 3.4 || EditAt >= 0.0);   // on through the gavel, off for the court
		SetLit(HisLight, (!bDone || bJudgeShot) ? CVarF(TEXT("ac.ChargeHisLight"), 700.0f) : 0.0f);
	}
	if (!Him || !Him->Boom || Him->IsAiming())
	{
		return;
	}
	// Nothing stands between his camera and him: a body or a pillar at the lens is hidden while it is there.
	if (Him->Camera)
	{
		const FVector Lens = Him->Camera->GetComponentLocation();
		const FVector Chest = Him->GetActorLocation() + FVector(0, 0, 40.0f);
		for (const FMind& Mind : Minds)
		{
			AACCrowd* Body = Mind.Body.Get();
			if (!Body || Mind.bReserve || Mind.bPutAway)
			{
				continue;
			}
			const FVector At = Body->GetActorLocation();
			const float Off = FVector::Dist(FMath::ClosestPointOnSegment(At, Lens, Chest), At);
			const bool bInWay = FVector::Dist2D(At, Lens) < 130.0f || (Off < 45.0f && FVector::Dist2D(At, Chest) > 90.0f);
			Body->GetMesh()->SetVisibility(!bInWay, true);
		}
		for (const TWeakObjectPtr<AStaticMeshActor>& Weak : Pillars)
		{
			if (AStaticMeshActor* Pillar = Weak.Get())
			{
				const FVector At = Pillar->GetActorLocation();
				const FVector Near = FMath::ClosestPointOnSegment(FVector(At.X, At.Y, Lens.Z), Lens, Chest);
				Pillar->SetActorHiddenInGame(FVector::Dist2D(Near, At) < 75.0f);
			}
		}
	}
	// Testing (-ACChargeBurst): the camera in close on his right hand for a moment after he takes a weapon.
	if (FPlatformTime::Seconds() < CloseUntil)
	{
		// From his right side, level with the hand, looking at it.
		const FVector Hand = Him->GetMesh()->GetBoneLocation(TEXT("hand_r"));
		const FVector Side = Him->GetActorRightVector() * 95.0f + Him->GetActorForwardVector() * 25.0f + FVector(0, 0, 8.0f);
		Him->Camera->SetWorldLocationAndRotation(Hand + Side, (Hand - (Hand + Side)).Rotation());
		Him->Camera->SetFieldOfView(40.0f);
		bClosing = true;
		return;
	}
	// The 114th: the one cut the scene allows itself (a major beat). As the last of them falls the camera drops low
	// beside him, looking up past him, the house lights coming up behind on the hall and everyone in it; the cut to
	// the judge follows.
	const AACDirector* EndFilm = Cast<AACDirector>(Director.Get());
	if (DoneAt >= 0.0 && !(EndFilm && EndFilm->OwnsCamera()) && CVarF(TEXT("ac.ChargeEndShot"), 1.0f) > 0.0f)   // held until the film cuts (his camera flashed back for a frame)
	{
		if (!EndLens.IsZero() && FVector::Dist2D(EndLens, Him->GetActorLocation()) < 200.0f)
		{
			EndLens = FVector::ZeroVector;   // his last step carried him onto the lens (and closer than a metre he is not drawn): placed again
		}
		if (bEndByGun)
		{
			// Down his arm at the one falling: over his right shoulder, the lens long enough for the far one to read.
			const FVector Toward = (EndTarget - Him->GetActorLocation()).GetSafeNormal2D();
			const FVector Gun = FVector::CrossProduct(FVector::UpVector, Toward);
			const float Far = FVector::Dist2D(EndTarget, Him->GetActorLocation());
			const float Since = static_cast<float>(FPlatformTime::Seconds() - DoneAt);
			const FVector Lens = Him->GetActorLocation() - Toward * (165.0f - 20.0f * FMath::Min(Since, 1.2f)) + Gun * 62.0f + FVector(0, 0, 68.0f);
			Him->Camera->SetWorldLocationAndRotation(Lens, (FMath::Lerp(Him->GetActorLocation() + FVector(0, 0, 50.0f), EndTarget, 0.75f) - Lens).Rotation());
			Him->Camera->SetFieldOfView(FMath::Clamp(FMath::RadiansToDegrees(2.0f * FMath::Atan(330.0f / FMath::Max(Far, 300.0f))), 18.0f, 52.0f));
			bClosing = true;
			return;
		}
		if (EndLens.IsZero())
		{
			const FVector Facing = Him->GetActorForwardVector().GetSafeNormal2D();
			const FVector Side(-Facing.Y, Facing.X, 0.0f);
			const FVector Lens = Him->Camera->GetComponentLocation();
			const float Which = FVector::DotProduct(Lens - Him->GetActorLocation(), Side) >= 0.0f ? 1.0f : -1.0f;   // the side the player was already on
			EndLens = Him->GetActorLocation() + Side * Which * 260.0f + Facing * 150.0f + FVector(0, 0, -40.0f);
		}
		const FVector Chest = Him->GetActorLocation() + FVector(0, 0, 55.0f);
		const float Since = static_cast<float>(FPlatformTime::Seconds() - DoneAt);
		const FVector Drift = (Chest - EndLens).GetSafeNormal2D() * 25.0f * FMath::Min(Since, 1.2f);   // a slow push in
		Him->Camera->SetWorldLocationAndRotation(EndLens + Drift, (Chest - (EndLens + Drift)).Rotation());
		Him->Camera->SetFieldOfView(48.0f);
		bClosing = true;
		return;
	}
	if (bClosing)
	{
		bClosing = false;
		Him->Camera->SetRelativeLocation(FVector::ZeroVector);
		Him->Camera->SetRelativeRotation(FRotator::ZeroRotator);
	}
	// The lens kicks wide on a kill and settles (real time: it breathes through a held frame).
	if (Punch > 0.01f && Him->Camera)
	{
		if (CVarChargeCamSmart.GetValueOnGameThread() == 0)
		{
			Him->Camera->SetFieldOfView(Him->Camera->FieldOfView + Punch);
		}
		Punch *= FMath::Exp(-9.0f * static_cast<float>(FApp::GetDeltaTime()));
	}
	// A dash or a step covers metres in a tenth of a second: the camera follows tightly while it does (it was left
	// behind with him a speck down the hall), and eases back to its usual lag after.
	const float Dt = static_cast<float>(FApp::GetDeltaTime());
	const bool bFast = Move == EMove::Dash || Move == EMove::Step || Move == EMove::Rank;
	TightEased = FMath::FInterpTo(TightEased, bFast ? 1.0f : 0.0f, Dt, bFast ? 30.0f : 4.0f);
	Him->Boom->CameraLagSpeed = FMath::Lerp(Him->Boom->CameraLagSpeed, 40.0f, TightEased);
	Him->Boom->SocketOffset.Y = CVarChargeSide.GetValueOnGameThread();
	if (CVarChargeCamSmart.GetValueOnGameThread() == 0)
	{
		// the old rig: a fixed arm that rides back and up in a press
		int32 Close = 0;
		for (const FMind& Mind : Minds)
		{
			const AACCrowd* Body = Mind.Body.Get();
			Close += (Body && !Mind.bReserve && Mind.State != EMind::Dead && FVector::DistSquared2D(Body->GetActorLocation(), Him->GetActorLocation()) < 450.0f * 450.0f) ? 1 : 0;
		}
		PressEased = FMath::FInterpTo(PressEased, FMath::Clamp(Close / 8.0f, 0.0f, 1.0f), Dt, 2.5f);
		const float PressScale = CVarChargePress.GetValueOnGameThread();
		Him->Boom->TargetArmLength = CVarChargeArm.GetValueOnGameThread() + 170.0f * PressEased * PressScale;
		Him->Boom->SocketOffset.Z += 110.0f * PressEased * PressScale;
		Him->Boom->TargetOffset = FVector::ZeroVector;
		return;
	}
	// The camera reads the fight (his play: "something about its positioning, lens, fov or distance, or height ...
	// doesn't feel dynamic or intelligent"). From the living near him: how packed they are (the sixth nearest's
	// distance) and where the nearest of them stand (their middle). Packed: the arm back and a touch higher to see
	// them all, the lens a little wider. Loose: close and low behind him, the lens long. And the centre of the frame led
	// ahead of him, toward where he is going and toward them, so the room in the picture is in front of him.
	const FVector HimAt = Him->GetActorLocation();
	float Near[6] = { 99999.0f, 99999.0f, 99999.0f, 99999.0f, 99999.0f, 99999.0f };
	FVector Middle = FVector::ZeroVector;
	int32 InReach = 0;
	for (const FMind& Mind : Minds)
	{
		const AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.bReserve || Mind.State == EMind::Dead || Mind.CutAt >= 0.0)
		{
			continue;
		}
		const float D = FVector::Dist2D(Body->GetActorLocation(), HimAt);
		if (D < Near[5])
		{
			int32 Slot = 5;
			while (Slot > 0 && Near[Slot - 1] > D)
			{
				Near[Slot] = Near[Slot - 1];
				--Slot;
			}
			Near[Slot] = D;
		}
		if (D < 900.0f)
		{
			Middle += Body->GetActorLocation();
			++InReach;
		}
	}
	const float Packed = 1.0f - FMath::Clamp((Near[5] - 320.0f) / 700.0f, 0.0f, 1.0f);
	CamCrowd = FMath::FInterpTo(CamCrowd, Packed, Dt, 1.6f);
	Him->Boom->TargetArmLength = FMath::Lerp(225.0f, 335.0f, CamCrowd) + 70.0f * TightEased * 0.0f;
	Him->Boom->SocketOffset.Z += FMath::Lerp(-6.0f, 38.0f, CamCrowd);
	FVector Lead = FVector::ZeroVector;
	const FVector Going = Him->GetVelocity().GetSafeNormal2D();
	Lead += Going * 90.0f * FMath::Clamp(Him->GetVelocity().Size2D() / 400.0f, 0.0f, 1.0f);
	if (InReach > 0)
	{
		const FVector Toward = Middle / InReach - HimAt;
		Lead += Toward.GetSafeNormal2D() * FMath::Min(Toward.Size2D() * 0.18f, 80.0f);
	}
	Lead = Lead.GetClampedToMaxSize2D(110.0f) * CVarChargeLead.GetValueOnGameThread();   // at 150 he went to the frame's corner
	Lead.Z = 0.0f;
	CamLead = FMath::VInterpTo(CamLead, Lead, Dt, bFast ? 2.0f : 3.0f);
	Him->Boom->TargetOffset = CamLead;
	if (Him->Camera)
	{
		Him->Camera->SetFieldOfView(FMath::Lerp(CVarChargeLens.GetValueOnGameThread(), CVarChargeLens.GetValueOnGameThread() + 7.0f, CamCrowd) + Punch);
	}
}

void AACCharge::TickAuto(float DeltaSeconds)
{
	// The test hand (-ACAutoPlay): walks at the nearest, cuts, meets the shots on the guard now and then.
	AACPlayer* Him = Player.Get();
	APlayerController* Hands = Him ? Cast<APlayerController>(Him->GetController()) : nullptr;
	if (!Hands || Move != EMove::None)
	{
		return;
	}
	const double T = Now();
	if (!bSuper && FPlatformTime::Seconds() >= SuperReadyAt && Count > 8 && FMath::FRand() < 0.03f)
	{
		DoSuper();
		return;
	}
	if (bSuper)
	{
		return;
	}
	// Testing (-ACChargeLastShot): the last of them taken with the pistol from across the hall, as in his fifth play.
	static const bool bLastShot = FParse::Param(FCommandLine::Get(), TEXT("ACChargeLastShot"));
	if (bLastShot && Count == AACDirector::CountFour - 1)
	{
		int32 Far = -1;
		float FarDist = 0.0f;
		for (int32 Index = 0; Index < Minds.Num(); ++Index)
		{
			const AACCrowd* Body = Minds[Index].Body.Get();
			if (Body && !Minds[Index].bReserve && Minds[Index].State != EMind::Dead && Minds[Index].CutAt < 0.0)
			{
				const float D = FVector::Dist2D(Body->GetActorLocation(), Him->GetActorLocation());
				if (D > FarDist) { FarDist = D; Far = Index; }
			}
		}
		if (Far >= 0)
		{
			if (Arm != EArm::Pistol) { PutDown(); }
			Rounds = FMath::Max(Rounds, 1);
			Shoot(Far);
			return;
		}
	}
	for (const FMind& Mind : Minds)
	{
		if (Mind.State == EMind::Aiming && Mind.StateAt + Mind.Wait - T < 0.16 && FMath::FRand() < 0.5f * DeltaSeconds * 60.0f)
		{
			DoGuard();
			break;
		}
	}
	// The arsenal: walk to a weapon on the floor when the hand is free; throw the sword now and then.
	if (Arm == EArm::Pistol && Pickups.Num() > 0 && T >= AutoPickupGiveUpUntil)
	{
		if (const UStaticMeshComponent* Item = Pickups.Last().Mesh.Get())
		{
			const FVector ToItem = Item->GetComponentLocation() - Him->GetActorLocation();
			if (AutoPickupFor != Item)
			{
				AutoPickupFor = Item;
				AutoPickupSince = T;
			}
			if (T - AutoPickupSince > 4.0)
			{
				AutoPickupGiveUpUntil = T + 8.0;   // out of reach (the bench, a corner): leave it a while
			}
			else if (ToItem.Size2D() < 1200.0f)
			{
				Hands->SetControlRotation(FRotator(-10.0f, ToItem.Rotation().Yaw, 0));
				Him->InputMove(FVector2D(0.0f, 1.0f));
				return;
			}
		}
	}
	static const bool bKeepSword = FParse::Param(FCommandLine::Get(), TEXT("ACChargeKeepSword"));   // testing: the katana stays in his hand
	if (Arm == EArm::Sword && !bKeepSword && T >= AutoThrowAt && FindShotTarget(10.0f) >= 0)
	{
		AutoThrowAt = T + FMath::FRandRange(5.0f, 9.0f);
		DoThrow();
		return;
	}
	const int32 Near = FindStepTarget(99999.0f, 180.0f);
	const AACCrowd* Body = Minds.IsValidIndex(Near) ? Minds[Near].Body.Get() : nullptr;
	if (!Body)
	{
		return;
	}
	const FVector To = Body->GetActorLocation() - Him->GetActorLocation();
	Hands->SetControlRotation(FRotator(-10.0f, To.Rotation().Yaw, 0));
	if (T >= AutoDashCutAt && Count > 3 && To.Size2D() > 250.0f && To.Size2D() < 640.0f)
	{
		// Now and then the pass: the dash straight through the nearest and whoever stands behind.
		AutoDashCutAt = T + FMath::FRandRange(3.0f, 5.0f);
		HimHeading = To.GetSafeNormal2D();
		Dash(this);
		if (Move == EMove::Dash)
		{
			return;
		}
	}
	if (To.Size2D() > CVarChargeStep.GetValueOnGameThread() * 0.85f)
	{
		Him->InputMove(FVector2D(0.0f, 1.0f));
		if (To.Size2D() > 1400.0f)
		{
			HimHeading = To.GetSafeNormal2D();
			Dash(this);   // far off: the dash, so that it is tested too
		}
	}
	if (T >= AutoRankAt && Count > 6)
	{
		// Now and then the long step, so that it is tested too.
		AutoRankAt = T + FMath::FRandRange(4.0f, 7.0f);
		const int32 Line = FindStepTarget(CVarChargeRank.GetValueOnGameThread(), 30.0f);
		if (Line >= 0)
		{
			BeginStep(Line, CVarChargeRank.GetValueOnGameThread(), true);
			return;
		}
	}
	if (T >= AutoNextAt)
	{
		AutoNextAt = T + FMath::FRandRange(0.15f, 0.4f);
		DoPrimary();
	}
}

void AACCharge::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AACDirector* Film = Cast<AACDirector>(Director.Get());
	if (!Film || Film->GetBeat() != EACBeat::Rampage || !Player.IsValid())
	{
		Destroy();   // the scene is over (or was left): the hall is put back
		return;
	}
	// The long step: the left button held, then let go.
	if (bHolding)
	{
		APlayerController* Hands = Cast<APlayerController>(Player->GetController());
		const bool bDown = bAuto ? false : (Hands && (Hands->IsInputKeyDown(EKeys::LeftMouseButton) || Hands->IsInputKeyDown(EKeys::Gamepad_RightTrigger)));
		const float Held = static_cast<float>(FPlatformTime::Seconds() - PressAt);
		if (!bDown)
		{
			bHolding = false;
			if (Held >= CVarChargeHold.GetValueOnGameThread() && Move == EMove::None && DoneAt < 0.0)
			{
				BeginStep(FindStepTarget(CVarChargeRank.GetValueOnGameThread(), 30.0f), CVarChargeRank.GetValueOnGameThread(), true);
			}
		}
		else if (Held >= CVarChargeHold.GetValueOnGameThread())
		{
			Player->SetGlint(true);   // the knife says it is ready
		}
	}
	if (Now() > ParryUntil + 0.05 && !bHolding && !bFlourishReady)
	{
		Player->SetGlint(false);
	}
	if (bFlourishReady)
	{
		Player->SetGlint(true);
	}
	if (Chain > 0 && Now() - LastKillAt > CVarChargeChainWindow.GetValueOnGameThread())
	{
		Chain = 0;
		bFlourishReady = false;
		SetMusic(0.52f, 1.0f);
	}
	if (!bTaughtKeys && !Film->OwnsCamera())
	{
		bTaughtKeys = true;   // the first seconds that are his: the two new keys, once
		HisFrom = FPlatformTime::Seconds();
		if (AACDirector* Notes = Cast<AACDirector>(Director.Get()))
		{
			const IConsoleVariable* Arms = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.ChargeArms"));
			// His family's play: "the change in controls is not conveyed well ... you don't need to bother with parrying".
			// One plain sentence over the keys says what is different here, and the keys are only the ones that matter
			// (Space still sends a bullet back if it is timed, but nobody needs to know it).
			Notes->Hint = (Arms && Arms->GetInt() == 0) ? TEXT("LMB cut   SHIFT dash   Q fury")
				: TEXT("LMB cut   SHIFT dash   Q fury   F throw");   // one verb a key: the Workprint reads the last word as the verb
			HintUntil = FPlatformTime::Seconds() + 9.0;
			Notes->ShowControls({ TEXT("LEFT MOUSE|cut, with whatever is in his hand"), TEXT("SHIFT|dash through them"),
				TEXT("Q|fury, when it is ready (top right)"), TEXT("F|throw the katana, once he has one"), TEXT("WALK OVER|a weapon ringed on the floor to take it") }, 14.0f);
			ShowTip(TEXT("Nothing here can touch him. Forget the guard: cut, and dash through them."), 9.0f);
		}
	}
	if (SubtitleUntil > 0.0 && FPlatformTime::Seconds() >= SubtitleUntil)
	{
		SubtitleUntil = 0.0;
		if (AACDirector* Film2 = Cast<AACDirector>(Director.Get()); Film2 && Film2->Line == SubtitleShown)
		{
			Film2->Line.Reset();
			Film2->Speaker.Reset();
		}
	}
	if (EndSlowAt > 0.0 && FPlatformTime::Seconds() >= EndSlowAt)
	{
		EndSlowAt = 0.0;
		if (UACCombatSubsystem* Slow = GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Slow->SlowBeat(0.9f, 0.18f);
		}
	}
	TickStains();
	TickSuper();
	TickDreamGavel();
	TickEntrance();
	TickEdit();
	if (DuckUntil > 0.0 && FPlatformTime::Seconds() >= DuckUntil)
	{
		DuckUntil = 0.0;
		SetMusic(MusicWant, 0.6f);   // his line said: the bed comes back
	}
	if (bBuffered && Move == EMove::None && Now() >= StepReadyAt && DoneAt < 0.0 && !Film->OwnsCamera())
	{
		DoPrimary();   // a press held over the beat after a kill
	}
	if (StartArm > 0 && !Film->OwnsCamera())
	{
		TakeUp(StartArm == 1 ? EArm::Sword : EArm::SawnOff);
		StartArm = 0;
	}
	if (BurstLeft > 0)
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%02d"), *BurstName, 16 - BurstLeft), true, false);
		--BurstLeft;
	}
	{
		const FVector HimAt = Player->GetActorLocation();
		const FVector Moved = (HimAt - LastHimAt) * FVector(1, 1, 0);
		if (Move == EMove::None && DeltaSeconds > 0.0f && Moved.Size() / DeltaSeconds > 60.0f)
		{
			HimHeading = Moved.GetSafeNormal();
		}
		else if (Move == EMove::None && Moved.Size() < 0.5f)
		{
			HimHeading = FVector::ZeroVector;
		}
		LastHimAt = HimAt;
	}
	// His gun stays out while he carries the sawn-off or has just fired (the game puts it under his coat otherwise), and
	// the sawn-off is carried raised.
	Player->bGunInHand = Arm == EArm::SawnOff || Now() < GunOutUntil;
	Player->bCarryAim = Arm == EArm::SawnOff;
	// His own hands: the step cuts with the right arm, so the knife is in his right hand, point first; the pistol takes
	// that hand only for a shot (it was an empty fist that cut, the knife hanging in the other hand).
	if (Arm == EArm::Pistol && CVarF(TEXT("ac.ChargeKnifeRight"), 1.0f) > 0.5f)
	{
		// One thing in his hands at a time (his play: a knife held in the other hand "when he does nothing with it",
		// "also when he's parrying"): the knife in the right to cut; the pistol alone for a shot; the knife in the left
		// for a parry, whose deflect is the left arm's.
		const bool bShooting = Now() < GunOutUntil;
		const bool bParrying = Now() < KnifeLeftUntil && !bShooting;
		const EACHeld WantRight = bShooting ? EACHeld::Pistol : (bParrying ? EACHeld::None : EACHeld::KnifeForward);
		const EACHeld WantLeft = bParrying ? EACHeld::Knife : EACHeld::None;
		if (Player->GetHeldRight() != WantRight || Player->GetHeldLeft() != WantLeft)
		{
			Player->Hold(WantRight, WantLeft);
		}
	}
	TickMove(DeltaSeconds);
	TickCrowd(DeltaSeconds);
	TickStrides(DeltaSeconds);
	TickArms(DeltaSeconds);
	Reinforce();
	TickHall(DeltaSeconds);
	TickCamera();
	if (bAuto && DoneAt < 0.0 && !Film->OwnsCamera())   // the test hand waits for the camera, as a player's presses do
	{
		TickAuto(DeltaSeconds);
	}
	if (Mono && Mono->BlendWeight > 0.0f && DoneAt >= 0.0 && FPlatformTime::Seconds() - DoneAt > 3.0)
	{
		// The dream judge's gavel has fallen: the real court comes back in colour.
		const AACDirector* Film2 = Cast<AACDirector>(Director.Get());
		if (!Film2 || Film2->GetBeat() != EACBeat::Rampage)
		{
			Mono->BlendWeight = 0.0f;
		}
	}
	if (DoneAt >= 0.0 && FPlatformTime::Seconds() - DoneAt > 1.1)
	{
		bDone = true;
	}
}

void AACCharge::EndPlay(const EEndPlayReason::Type Reason)
{
	for (const FStain& Mark : Stains)
	{
		if (UDecalComponent* Decal = Mark.Decal.Get())
		{
			Decal->DestroyComponent();
		}
	}
	Stains.Reset();
	if (Mono)
	{
		Mono->Destroy();
		Mono = nullptr;
	}
	for (AACCrowd* Body : Bodies)
	{
		if (IsValid(Body))
		{
			Body->Destroy();
		}
	}
	Bodies.Reset();
	Minds.Reset();
	for (const TWeakObjectPtr<AActor>& Extra : HiddenExtras)
	{
		if (AActor* Shown = Extra.Get())
		{
			Shown->SetActorHiddenInGame(false);
			Shown->SetActorEnableCollision(true);
		}
	}
	for (const TWeakObjectPtr<AStaticMeshActor>& Weak : Pillars)
	{
		if (AStaticMeshActor* Pillar = Weak.Get())
		{
			Pillar->SetActorHiddenInGame(false);
		}
	}
	for (const FLamp& Lamp : Lamps)
	{
		if (ALight* Light = Lamp.Light.Get())
		{
			Light->GetLightComponent()->SetIntensity(Lamp.Base);
			Light->GetLightComponent()->SetCastShadows(Lamp.bShadows);
		}
	}
	if (AACPlayer* Him = Player.Get())
	{
		Him->MaxHealth = SavedMaxHealth;
		Him->bGunAllowed = true;
		Him->bGunInHand = false;
		Him->bCarryAim = false;
	}
	if (SavedMinPhysicsStep >= 0.0f)
	{
		GetMutableDefault<UPhysicsSettings>()->MinPhysicsDeltaTime = SavedMinPhysicsStep;
	}
	if (GCurrent.Get() == this)
	{
		GCurrent.Reset();
	}
	Super::EndPlay(Reason);
}

// ------------------------------------------------------------------------------------------------ over the picture

float ACNagFor(float Waited);   // ACHUD.cpp: an unanswered prompt's moment of prominence, 0..1..0
float ACNagSize();
static TAutoConsoleVariable<int32> CVarChargeNagKills(TEXT("ac.NagKills"), 50, TEXT("The 141: after this many dead with his fury never used (Q), or the katana held and never thrown (F), the key is shown large for a moment, again and again."));

void AACCharge::DrawOverlay(UCanvas* Canvas, const APawn* Him, AACHUD* Hud)
{
	AACCharge* Charge = Get(Him);
	if (!Canvas || !Charge || !Him)
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float S = H / 1080.0f;
	const double T = Charge->Now();
	if (!Charge->bTaughtKeys && Charge->DoneAt < 0.0)
	{
		Charge->DrawFilm(Canvas, S);   // the film's opening (the doors, the hall, his line): no count, no keys over it yet
		return;
	}

	// The line of light from a drawn gun: faint as the aim begins, solid and white-hot in its last moment.
	for (const FMind& Mind : Charge->Minds)
	{
		const AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.State != EMind::Aiming)
		{
			continue;
		}
		const float Aim = FMath::Clamp(static_cast<float>((T - Mind.StateAt) / FMath::Max(Mind.Wait, 0.05f)), 0.0f, 1.0f);
		const FVector From = Canvas->Project(Charge->Muzzle(Body));
		const FVector To = Canvas->Project(Him->GetActorLocation() + FVector(0, 0, 40.0f));
		if (From.Z <= 0.0f || To.Z <= 0.0f)
		{
			continue;
		}
		const bool bLast = Aim > 0.72f;
		if (CVarF(TEXT("ac.ChargeTellLines"), 0.0f) <= 0.0f)
		{
			// His family's play (Nov 14 night): with every shot knocked aside by itself, the lines across the screen were
			// only noise. A gun's one tell now is a glint at its muzzle in the moment before it fires (Space then still
			// sends the bullet back); the sawn-off's is larger.
			if (bLast)
			{
				const float Grow = FMath::Clamp((Aim - 0.72f) / 0.12f, 0.0f, 1.0f);
				const float Ray2 = (Mind.Role == ERole::Shotgun ? 26.0f : 17.0f) * FMath::Max(S, 0.6f) * (0.4f + 0.6f * Grow);
				const float Spin = static_cast<float>(T * 4.0);
				for (int32 Ray = 0; Ray < 2; ++Ray)
				{
					const float Angle = Spin + Ray * UE_HALF_PI;
					const FVector2D Off(FMath::Cos(Angle) * Ray2, FMath::Sin(Angle) * Ray2);
					FCanvasLineItem Glint(FVector2D(From.X, From.Y) - Off, FVector2D(From.X, From.Y) + Off);
					Glint.SetColor(FLinearColor(1.0f, 0.9f, 0.78f, 0.95f));
					Glint.LineThickness = 2.2f * FMath::Max(S, 0.6f);
					Glint.BlendMode = SE_BLEND_Translucent;
					Canvas->DrawItem(Glint);
				}
			}
			continue;
		}
		if (Mind.Role == ERole::Shotgun)
		{
			// The sawn-off's tell is a fan: three lines, spreading.
			const FVector Side = FVector::CrossProduct(FVector::UpVector, (Him->GetActorLocation() - Body->GetActorLocation()).GetSafeNormal2D());
			for (int32 Ray = -1; Ray <= 1; Ray += 2)
			{
				const FVector Edge = Canvas->Project(Him->GetActorLocation() + FVector(0, 0, 40.0f) + Side * 110.0f * Ray);
				if (Edge.Z > 0.0f)
				{
					FCanvasLineItem Fan(FVector2D(From.X, From.Y), FVector2D(Edge.X, Edge.Y));
					Fan.SetColor(bLast ? FLinearColor(1.0f, 0.85f, 0.75f, 0.8f) : FLinearColor(1.0f, 0.3f, 0.05f, 0.15f + 0.45f * Aim));
					Fan.LineThickness = (bLast ? 2.4f : 1.2f) * FMath::Max(S, 0.6f);
					Fan.BlendMode = SE_BLEND_Translucent;
					Canvas->DrawItem(Fan);
				}
			}
		}
		FCanvasLineItem Line(FVector2D(From.X, From.Y), FVector2D(To.X, To.Y));
		Line.SetColor(bLast ? FLinearColor(1.0f, 0.85f, 0.75f, 0.95f) : FLinearColor(1.0f, 0.08f, 0.04f, 0.2f + 0.5f * Aim));
		Line.LineThickness = (bLast ? 3.2f : 1.4f) * FMath::Max(S, 0.6f);
		Line.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Line);
	}

	const double Real = FPlatformTime::Seconds();
	// The cuts. His play: a white bar "doesn't translate well"; then the first crescents were all one size and bowed
	// upward, "a bunch of hills from a distance". Now each is a blade's swing measured in the world at the body (a
	// knife's 0.9 m, a sword's 1.4 m, so a far one is small): on a diagonal, high to low, its side chosen by the blow; a
	// fine point where the swing begins, full near its end, then gone: one stroke with a direction. White, a thin red
	// edge on its inside. Swept in 45 ms, it thins as it fades.
	if (APlayerController* Eye = Him ? Cast<APlayerController>(Him->GetController()) : nullptr)
	{
		FVector EyeAt;
		FRotator EyeRot;
		Eye->GetPlayerViewPoint(EyeAt, EyeRot);
		const FVector CamRight = FRotationMatrix(EyeRot).GetUnitAxis(EAxis::Y);
		for (const FSlash& Slash : Charge->Slashes)
		{
			const float Life = FMath::Max(0.1f, CVarF(TEXT("ac.ChargeSlashLife"), 0.2f));
			const float Age = static_cast<float>(Real - Slash.When) * (0.2f / Life);
			if (Age > 0.2f)
			{
				continue;
			}
			const FVector Mid = Canvas->Project(Slash.At);
			const FVector Metre = Canvas->Project(Slash.At + CamRight * 100.0f);
			if (Mid.Z <= 0.0f || Metre.Z <= 0.0f)
			{
				continue;
			}
			const float PxPerM = FVector2D(Metre.X - Mid.X, Metre.Y - Mid.Y).Size();
			// the side of the swing: the blow's direction on the screen, made a diagonal (never flat, never upright)
			const FVector Ahead = Canvas->Project(Slash.At + Slash.Dir * 60.0f);
			const float Across = (Ahead.Z > 0.0f && Ahead.X < Mid.X) ? -1.0f : 1.0f;   // the swing runs the way the blow went
			const float Angle = FMath::DegreesToRadians(28.0f + 30.0f * FMath::Frac(Slash.When * 3.17));   // 28 to 58 degrees below level
			const FVector2D Along2(FMath::Cos(Angle) * Across, FMath::Sin(Angle));   // screen y is down: high to low
			const FVector2D Normal(-Along2.Y, Along2.X);
			const float Len = (Slash.bSword ? 1.4f : 0.9f) * PxPerM;
			const float Bow = Len * 0.16f;
			const float Sweep = FMath::Clamp(Age / 0.045f, 0.0f, 1.0f);
			const float Fade = 1.0f - FMath::Clamp((Age - 0.045f) / 0.155f, 0.0f, 1.0f);
			const float Thick = FMath::Clamp((Slash.bSword ? 0.085f : 0.06f) * PxPerM, 2.0f * S, 26.0f * S) * (0.4f + 0.6f * Fade);
			const auto Point = [&](float T, float Offset) -> FVector2D
			{
				return FVector2D(Mid.X, Mid.Y) + Along2 * ((T - 0.5f) * Len) + Normal * (Bow * (1.0f - FMath::Square(T * 2.0f - 1.0f)) + Offset);
			};
			// a comet's shape: nothing at the start, full at three quarters, a quick close
			const auto Width = [](float T) { return T < 0.75f ? FMath::Pow(T / 0.75f, 1.6f) : FMath::Pow((1.0f - T) / 0.25f, 0.6f); };
			const int32 Steps = 18;
			for (int32 Layer = 0; Layer < 2; ++Layer)
			{
				const float Wide = Layer == 0 ? 1.35f : 1.0f;
				const float Inside = Layer == 0 ? -Thick * 0.28f : 0.0f;   // the red edge on the inside of the curve
				const FLinearColor Ink = Layer == 0 ? FLinearColor(0.8f, 0.04f, 0.03f, 0.8f * Fade) : FLinearColor(1.0f, 0.98f, 0.95f, 0.97f * Fade);
				TArray<FCanvasUVTri> Strip;
				for (int32 Step = 0; Step < Steps; ++Step)
				{
					const float T0 = Sweep * Step / Steps, T1 = Sweep * (Step + 1) / Steps;
					const float W0 = Thick * Wide * Width(T0) * 0.5f, W1 = Thick * Wide * Width(T1) * 0.5f;
					const FVector2D A0 = Point(T0, W0 + Inside), B0 = Point(T0, -W0 + Inside);
					const FVector2D A1 = Point(T1, W1 + Inside), B1 = Point(T1, -W1 + Inside);
					FCanvasUVTri One;
					One.V0_Pos = A0; One.V1_Pos = B0; One.V2_Pos = A1;
					One.V0_Color = One.V1_Color = One.V2_Color = Ink;
					Strip.Add(One);
					FCanvasUVTri Two;
					Two.V0_Pos = B0; Two.V1_Pos = B1; Two.V2_Pos = A1;
					Two.V0_Color = Two.V1_Color = Two.V2_Color = Ink;
					Strip.Add(Two);
				}
				FCanvasTriangleItem Stroke(Strip, GWhiteTexture);
				Stroke.BlendMode = SE_BLEND_Translucent;
				Canvas->DrawItem(Stroke);
			}
		}
	}

	// The count (his play: "the counter on the top right visually sucks"; it was the HUD's typed "036 / 141" with a flash
	// box, a tally beside it and a rule under it, four things): one block, right-aligned. COUNT FOUR in the court's
	// carved capitals; the number, large, kicking on each kill; and under it the ledger: every kill a grease-pencil
	// tally mark in fives, the fifth across, the newest drawn on in red and settling white. Drawn with the HUD's own
	// type and pencil (ACHUD friends the charge).
	if (Hud && Charge->DoneAt < 0.0 || (Hud && Charge->DoneAt >= 0.0 && !Charge->bDone))
	{
		const FLinearColor Paper(0.965f, 0.949f, 0.902f, 0.95f);
		const FLinearColor Ink(0.85f, 0.12f, 0.09f, 0.95f);
		const float Right = W - 64.0f * S;
		const float Since = static_cast<float>(Real - Charge->CountPulseAt);
		Hud->TypeAt(TEXT("COUNT FOUR"), Right, H * 0.062f, 17.0f, Ink, TEXT("CarvedBold"), 380, 1);
		const FString Of = FString::Printf(TEXT("/ %d"), AACDirector::CountFour);
		const float OfWide = Hud->TypeAt(Of, Right, H * 0.118f, 24.0f, FLinearColor(0.965f, 0.949f, 0.902f, 0.55f), TEXT("Typed"), 0, 1);
		const float Kick = Since < 0.18f ? 1.0f + 0.22f * (1.0f - Since / 0.18f) : 1.0f;
		Hud->TypeZoom = Kick;
		Hud->TypeAt(FString::FromInt(Charge->Count), Right - OfWide - 10.0f * S, H * 0.083f - (Kick - 1.0f) * 30.0f * S, 64.0f,
			Since < 0.18f ? FMath::Lerp(Paper, Ink, 1.0f - Since / 0.18f) : Paper, TEXT("TypedBold"), 0, 1);
		Hud->TypeZoom = 1.0f;
		// the chain under the number: a hairline that grows; white and breathing when the knife's turn is ready
		const float Grow = FMath::Clamp(Charge->Chain / 30.0f, 0.0f, 1.0f);
		if (Charge->Chain > 1 || Charge->bFlourishReady)
		{
			const float Pulse = 0.65f + 0.35f * FMath::Sin(FPlatformTime::Seconds() * 9.0);
			const float Wide = 220.0f * S * (Charge->bFlourishReady ? 1.0f : Grow);
			Hud->PencilStroke(FVector2D(Right - Wide, H * 0.168f), FVector2D(Right, H * 0.168f), (Charge->bFlourishReady ? 3.2f : 2.2f) * S,
				Charge->bFlourishReady ? FLinearColor(1.0f, 0.95f, 0.88f, Pulse) : Ink, 1.0f, 911);
		}
		// the ledger
		const float Tall = 19.0f * S, Step = 5.5f * S, Group = 4.0f * Step + 10.0f * S, Row = 27.0f * S;
		const int32 PerRow = 35;
		const float Top = H * 0.185f;
		const float LeftEdge = Right - 7.0f * Group + 10.0f * S;
		for (int32 Mark = 0; Mark < Charge->Count; ++Mark)
		{
			const int32 RowOf = Mark / PerRow, InRow = Mark % PerRow, GroupOf = InRow / 5, InGroup = InRow % 5;
			const float X0 = LeftEdge + GroupOf * Group;
			const float Y0 = Top + RowOf * Row;
			FVector2D A, B;
			if (InGroup == 4)
			{
				A = FVector2D(X0 - 3.0f * S, Y0 + Tall * 0.8f);   // the fifth, across the four
				B = FVector2D(X0 + 3.0f * Step + 3.0f * S, Y0 + Tall * 0.2f);
			}
			else
			{
				A = FVector2D(X0 + InGroup * Step, Y0);
				B = FVector2D(X0 + InGroup * Step - 1.5f * S, Y0 + Tall);
			}
			const bool bNew = Mark >= Charge->LedgerFrom && Since < 0.6f;
			const float Draw = bNew ? FMath::Clamp((Since - 0.04f * (Mark - Charge->LedgerFrom)) / 0.1f, 0.0f, 1.0f) : 1.0f;
			if (Draw <= 0.0f)
			{
				continue;
			}
			const FLinearColor Mine = bNew ? FMath::Lerp(Ink, Paper, FMath::Clamp((Since - 0.25f) / 0.35f, 0.0f, 1.0f)) : FLinearColor(0.965f, 0.949f, 0.902f, 0.8f);
			Hud->PencilStroke(A, B, 2.4f * S, Mine, Draw, Mark * 7 + 3);
		}
	}

	// Where a shot from the hip goes (raised, the HUD's own crosshair shows).
	if (const AACPlayer* Fighter = Cast<AACPlayer>(Him); Fighter && !Fighter->IsAiming() && Charge->DoneAt < 0.0)
	{
		const float Dot = 4.0f * S;
		FCanvasTileItem Edge(FVector2D(W * 0.5f - Dot, H * 0.5f - Dot), FVector2D(Dot * 2.0f, Dot * 2.0f), FLinearColor(0, 0, 0, 0.5f));
		Edge.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Edge);
		FCanvasTileItem Centre(FVector2D(W * 0.5f - Dot * 0.5f, H * 0.5f - Dot * 0.5f), FVector2D(Dot, Dot), FLinearColor(1.0f, 0.97f, 0.9f, 0.75f));
		Centre.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Centre);
	}

	// The last few: any out of the picture is marked at its edge, toward them.
	if (AACDirector::CountFour - Charge->Count <= 6 && Charge->DoneAt < 0.0)
	{
		for (const FMind& Mind : Charge->Minds)
		{
			const AACCrowd* Body = Mind.Body.Get();
			if (!Body || Mind.bReserve || Mind.State == EMind::Dead || (Mind.Role == ERole::Door && Charge->Count < AACDirector::CountFour - 1))
			{
				continue;
			}
			FVector At = Canvas->Project(Body->GetActorLocation() + FVector(0, 0, 40.0f));
			const bool bOn = At.Z > 0.0f && At.X > 0.0f && At.X < W && At.Y > 0.0f && At.Y < H;
			if (bOn)
			{
				continue;
			}
			FVector2D Dir(At.X - W * 0.5f, At.Y - H * 0.5f);
			if (At.Z <= 0.0f) { Dir = -Dir; }
			if (Dir.IsNearlyZero()) { Dir = FVector2D(1, 0); }
			Dir.Normalize();
			const float Rx = W * 0.5f - 50.0f * S, Ry = H * 0.5f - 50.0f * S;
			const float Scale = FMath::Min(Rx / FMath::Max(FMath::Abs(Dir.X), 0.001f), Ry / FMath::Max(FMath::Abs(Dir.Y), 0.001f));
			const FVector2D Pin(W * 0.5f + Dir.X * Scale, H * 0.5f + Dir.Y * Scale);
			const FVector2D Side(-Dir.Y, Dir.X);
			const float L = 16.0f * S;
			for (int32 Arm = -1; Arm <= 1; Arm += 2)
			{
				FCanvasLineItem Stroke(Pin, Pin - Dir * L + Side * (L * 0.7f * Arm));
				Stroke.LineThickness = 3.0f * S;
				Stroke.SetColor(FLinearColor(0.95f, 0.3f, 0.22f, 0.9f));
				Canvas->DrawItem(Stroke);
			}
		}
	}

	// Struck: the edges of the picture go red for a moment.
	const float SinceHit = static_cast<float>(FPlatformTime::Seconds() - Charge->HitAt);
	if (SinceHit < 0.45f)
	{
		// A soft red edge, graded in toward the middle (not a frame).
		const float Alpha = 0.22f * (1.0f - SinceHit / 0.45f);
		for (int32 Ring = 0; Ring < 6; ++Ring)
		{
			const float Band = (14.0f + Ring * 14.0f) * S;
			const FLinearColor Red(0.55f, 0.0f, 0.0f, Alpha * (1.0f - Ring / 6.0f));
			for (const FVector4f& R : { FVector4f(0, 0, W, Band), FVector4f(0, H - Band, W, Band), FVector4f(0, Band, Band, H - 2 * Band), FVector4f(W - Band, Band, Band, H - 2 * Band) })
			{
				FCanvasTileItem Tile(FVector2D(R.X, R.Y), FVector2D(R.Z, R.W), Red);
				Tile.BlendMode = SE_BLEND_Translucent;
				Canvas->DrawItem(Tile);
			}
		}
	}

	// Under the ledger, in words (his play: "a little hard to tell ... why I do have the katana sometimes why I don't"):
	// what is in his hand and what it does; then his fury, ready or coming back.
	if (Hud && !Charge->bDone)
	{
		const float Right = W - 64.0f * S;
		const float Under = H * 0.185f + (1 + FMath::Max(0, Charge->Count - 1) / 35) * 27.0f * S + 6.0f * S;
		const FLinearColor Paper(0.965f, 0.949f, 0.902f, 0.92f);
		const FLinearColor Ink(0.85f, 0.12f, 0.09f, 0.95f);
		FString Hand;
		if (Charge->Arm == EArm::Sword) { Hand = TEXT("KATANA   F throws it"); }
		else if (Charge->Arm == EArm::SawnOff) { Hand = FString::Printf(TEXT("SAWN-OFF   %d shell%s"), Charge->Shells, Charge->Shells == 1 ? TEXT("") : TEXT("s")); }
		else { Hand = FString::Printf(TEXT("KNIFE   PISTOL %d"), Charge->Rounds); }
		const float Taken = static_cast<float>(Real - Charge->ArmAt);
		Hud->TypeAt(Hand, Right, Under, 17.0f, Taken < 0.6f && Charge->Arm != EArm::Pistol ? FMath::Lerp(Ink, Paper, Taken / 0.6f) : Paper, TEXT("TypedBold"), 60, 1);
		const float Ready = FMath::Clamp(1.0f - static_cast<float>((Charge->SuperReadyAt - Real) / FMath::Max(CVarChargeSuperCooldown.GetValueOnGameThread(), 1.0f)), 0.0f, 1.0f);
		// (his play, Nov 16 00:00: "if the user doesn't use Q, or F and they have killed like 50 people already highlight it
		// for them more prominently"): never used and fifty down, or ready and left a while, the key comes up large for a
		// moment, mid-screen, and again every few seconds until it is used (ac.NagKills, ac.NagEvery, ac.NagSize)
		const int32 NagKills = CVarChargeNagKills.GetValueOnGameThread();
		float QNag = 0.0f;
		if (Ready >= 1.0f && !Charge->bSuper)
		{
			const float Left = static_cast<float>(Real - FMath::Max(Charge->SuperReadyAt, Charge->SuperAt));
			if (Charge->Supers == 0 ? Charge->Count >= NagKills : Left > 14.0f)
			{
				QNag = ACNagFor(1000.0f + static_cast<float>(Real));
			}
		}
		float FNag = 0.0f;
		if (Charge->Arm == EArm::Sword && Charge->KillsBy[static_cast<int32>(EKill::Thrown)] == 0 && Charge->Count >= NagKills && Real - Charge->ArmAt > 4.0)
		{
			FNag = ACNagFor(1003.0f + static_cast<float>(Real));   // a few seconds out of step with the fury's
		}
		if (QNag > 0.0f)
		{
			Hud->TypeAt(TEXT("Q   FURY"), W * 0.5f, H * 0.70f - 10.0f * S * QNag, 30.0f * (1.0f + ACNagSize() * QNag), FLinearColor(1.0f, 0.2f, 0.12f, QNag), TEXT("TypedBold"), 200, 0);
		}
		if (FNag > 0.0f)
		{
			Hud->TypeAt(TEXT("F   THROW THE KATANA"), W * 0.5f, H * 0.64f - 10.0f * S * FNag, 28.0f * (1.0f + ACNagSize() * FNag), FLinearColor(1.0f, 0.2f, 0.12f, FNag), TEXT("TypedBold"), 160, 0);
		}
		// The control bar of the 141 (his play, Nov 16): what is in his hand over the keys, bottom right, each lit while
		// held; Q fills as the fury comes back and buzzes when pressed before it is ready; F bright only with the katana.
		if (const APlayerController* Hands = Hud->GetOwningPlayerController())
		{
			static bool bQWas = false;
			static double QBuzzAt = -10.0;
			const bool bQ = Hands->IsInputKeyDown(EKeys::Q);
			if (bQ && !bQWas && (Ready < 1.0f || Charge->bSuper))
			{
				QBuzzAt = Real;
			}
			bQWas = bQ;
			const float Buzz = FMath::Clamp(1.0f - static_cast<float>(Real - QBuzzAt) / 0.4f, 0.0f, 1.0f);
			const float Gap = 14.0f * S;
			const float Low = H * 0.87f;   // above the centred key line
			float R = W * 0.97f;
			const bool bSword = Charge->Arm == EArm::Sword;
			R -= Hud->Chip(TEXT("F"), TEXT("throw"), R, Low, Hands->IsInputKeyDown(EKeys::F) && bSword, bSword ? 1.0f : 0.0f, 0.0f, true) + Gap;
			R -= Hud->Chip(TEXT("Q"), Charge->bSuper ? TEXT("FURY!") : TEXT("fury"), R, Low, bQ && Ready >= 1.0f, Charge->bSuper ? 1.0f : Ready, Buzz, true) + Gap;
			R -= Hud->Chip(TEXT("SHIFT"), TEXT("dash"), R, Low, Hands->IsInputKeyDown(EKeys::LeftShift), 1.0f, 0.0f, true) + Gap;
			Hud->Chip(TEXT("LEFT MOUSE"), TEXT("cut"), R, Low, Hands->IsInputKeyDown(EKeys::LeftMouseButton), 1.0f, 0.0f, true);
			Hud->Chip(TEXT("W A S D"), TEXT("move"), W * 0.03f, Low, Hands->IsInputKeyDown(EKeys::W) || Hands->IsInputKeyDown(EKeys::A) || Hands->IsInputKeyDown(EKeys::S) || Hands->IsInputKeyDown(EKeys::D));
			const FString InHand = bSword ? FString(TEXT("IN HAND:  KATANA"))
				: Charge->Arm == EArm::SawnOff ? FString::Printf(TEXT("IN HAND:  SAWN-OFF  %d"), Charge->Shells)
				: FString::Printf(TEXT("IN HAND:  KNIFE + PISTOL  %d"), Charge->Rounds);
			Hud->TypeAt(InHand, W * 0.97f + 1.5f * S, Low - 50.0f * S + 1.5f * S, 22.0f, FLinearColor(0.0f, 0.0f, 0.0f, 0.8f), TEXT("TypedBold"), 80, 1);
			Hud->TypeAt(InHand, W * 0.97f, Low - 50.0f * S, 22.0f, Taken < 0.6f ? FMath::Lerp(Ink, Paper, Taken / 0.6f) : Paper, TEXT("TypedBold"), 80, 1);
		}
		if (Ready >= 1.0f && !Charge->bSuper)
		{
			const float Pulse = 0.6f + 0.4f * FMath::Sin(Real * 6.0);
			Hud->TypeAt(TEXT("Q   FURY"), Right, Under + 26.0f * S, 20.0f * (1.0f + 0.5f * QNag), FLinearColor(0.95f, 0.15f, 0.1f, FMath::Max(Pulse, QNag)), TEXT("TypedBold"), 200, 1);
		}
		else
		{
			Hud->TypeAt(TEXT("Q"), Right - 132.0f * S, Under + 27.0f * S, 16.0f, FLinearColor(0.965f, 0.949f, 0.902f, 0.35f), TEXT("TypedBold"), 0, -1);
			Hud->PencilStroke(FVector2D(Right - 110.0f * S, Under + 37.0f * S), FVector2D(Right - 110.0f * S + 110.0f * S * Ready, Under + 37.0f * S), 2.4f * S,
				FLinearColor(0.965f, 0.949f, 0.902f, 0.55f), 1.0f, 433);
		}
	}
	// Weapons on the floor ringed in grease pencil, the director's mark on a prop: take it.
	if (Hud && Him)
	{
		for (const FPickup& Pick : Charge->Pickups)
		{
			const UStaticMeshComponent* Item = Pick.Mesh.Get();
			if (!Item || FVector::Dist2D(Item->GetComponentLocation(), Him->GetActorLocation()) > 2600.0f)
			{
				continue;
			}
			const FVector C = Canvas->Project(Item->GetComponentLocation());
			const FVector Edge = Canvas->Project(Item->GetComponentLocation() + FVector(0, 0, 45.0f));
			if (C.Z <= 0.0f || Edge.Z <= 0.0f || C.X < 0.0f || C.X > W || C.Y < 0.0f || C.Y > H)
			{
				continue;
			}
			const float R = FMath::Clamp(FMath::Abs(C.Y - Edge.Y), 10.0f * S, 70.0f * S);
			const int32 Seed = static_cast<int32>(Pick.At * 10.0) & 1023;
			const int32 Bits = 12;
			for (int32 Bit = 0; Bit < Bits; ++Bit)
			{
				const float A0 = 2.0f * PI * Bit / Bits + 0.2f, A1 = 2.0f * PI * (Bit + 1.1f) / Bits + 0.2f;
				Hud->PencilStroke(FVector2D(C.X + FMath::Cos(A0) * R * 1.5f, C.Y + FMath::Sin(A0) * R * 0.75f),
					FVector2D(C.X + FMath::Cos(A1) * R * 1.5f, C.Y + FMath::Sin(A1) * R * 0.75f), 2.2f * S, FLinearColor(0.95f, 0.15f, 0.1f, 0.85f), 1.0f, Seed + Bit);
			}
		}
	}
	// The thrown blade (his play: its effects "need to be much better"). A short white tail, fading toward its end; and
	// behind it the rings of torn air it leaves, each widening from the blade's width to an arm's span as it fades: a
	// spear thrown hard enough to tear the air, not a beam.
	{
		const double Now = Charge->GetWorld()->GetTimeSeconds();
		const auto Segment = [&](const FVector2D& A, const FVector2D& B, float Wide, const FLinearColor& Col, TArray<FCanvasUVTri>& Into)
		{
			const FVector2D N = FVector2D(-(B - A).Y, (B - A).X).GetSafeNormal() * (Wide * 0.5f);
			FCanvasUVTri One;
			One.V0_Pos = A + N; One.V1_Pos = A - N; One.V2_Pos = B + N;
			One.V0_Color = One.V1_Color = One.V2_Color = Col;
			FCanvasUVTri Two;
			Two.V0_Pos = A - N; Two.V1_Pos = B - N; Two.V2_Pos = B + N;
			Two.V0_Color = Two.V1_Color = Two.V2_Color = Col;
			Into.Add(One);
			Into.Add(Two);
		};
		for (const FThrown& Flight : Charge->Throws)
		{
			TArray<FCanvasUVTri> Strip;
			for (const FVector4& Ring : Flight.Wake)
			{
				const float Age = static_cast<float>(Now - Ring.W) / 0.3f;
				if (Age < 0.0f || Age > 1.0f)
				{
					continue;
				}
				const FVector Centre(Ring.X, Ring.Y, Ring.Z);
				const FVector Mid = Canvas->Project(Centre);
				const FVector Up = Canvas->Project(Centre + FVector(0, 0, 100.0f));
				if (Mid.Z <= 0.0f || Up.Z <= 0.0f)
				{
					continue;
				}
				const float PxPerM = FMath::Abs(Up.Y - Mid.Y);
				const float Radius = 9.0f + 42.0f * FMath::Sqrt(Age);   // cm
				const float Wide = FMath::Clamp(0.022f * PxPerM * (1.0f - 0.6f * Age), 1.0f * S, 5.0f * S);
				const FLinearColor Ink(1.0f, 0.98f, 0.95f, 0.75f * FMath::Square(1.0f - Age));
				FVector Side1, Side2;
				Flight.Dir.FindBestAxisVectors(Side1, Side2);
				const int32 Steps = 20;
				FVector2D Last;
				for (int32 Step = 0; Step <= Steps; ++Step)
				{
					const float Ang = 2.0f * PI * Step / Steps;
					const FVector P = Canvas->Project(Centre + (Side1 * FMath::Cos(Ang) + Side2 * FMath::Sin(Ang)) * Radius);
					const FVector2D Here(P.X, P.Y);
					if (Step > 0 && P.Z > 0.0f)
					{
						Segment(Last, Here, Wide, Ink, Strip);
					}
					Last = Here;
				}
			}
			if (Flight.bFlying && Flight.Trail.Num() >= 2)
			{
				for (int32 Seg = 0; Seg + 1 < Flight.Trail.Num(); ++Seg)
				{
					const FVector P0 = Canvas->Project(Flight.Trail[Seg]), P1 = Canvas->Project(Flight.Trail[Seg + 1]);
					const FVector Up0 = Canvas->Project(Flight.Trail[Seg] + FVector(0, 0, 100.0f));
					if (P0.Z <= 0.0f || P1.Z <= 0.0f || Up0.Z <= 0.0f)
					{
						continue;
					}
					const float PxPerM = FMath::Abs(Up0.Y - P0.Y);
					const float T1 = static_cast<float>(Seg + 1) / (Flight.Trail.Num() - 1);
					const float Wide = FMath::Clamp(0.05f * PxPerM, 1.5f * S, 12.0f * S) * (0.3f + 0.7f * T1);
					Segment(FVector2D(P0.X, P0.Y), FVector2D(P1.X, P1.Y), Wide, FLinearColor(1.0f, 0.98f, 0.95f, 0.25f + 0.6f * T1), Strip);
				}
			}
			if (Strip.Num() > 0)
			{
				FCanvasTriangleItem Streak(Strip, GWhiteTexture);
				Streak.BlendMode = SE_BLEND_Translucent;
				Canvas->DrawItem(Streak);
			}
		}
	}
	Charge->DrawFilm(Canvas, S);   // the doors' flash, the fury's marks and its stroke (ACChargeFilm.cpp)
	// The fury: the picture's edges darkened while it runs (the quick one, ac.ChargeFury 0).
	if (Charge->FuryPhase == 0 && (Charge->bSuper || FPlatformTime::Seconds() - Charge->SuperAt < 0.25))
	{
		const float Edge = 140.0f * S;
		for (const FVector4f& R : { FVector4f(0, 0, W, Edge), FVector4f(0, H - Edge, W, Edge) })
		{
			FCanvasTileItem Bar(FVector2D(R.X, R.Y), FVector2D(R.Z, R.W), FLinearColor(0.0f, 0.0f, 0.0f, 0.55f));
			Bar.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(Bar);
		}
	}
}
