#include "ACCombatSubsystem.h"
#include "Engine/PostProcessVolume.h"
#include "Components/SkyLightComponent.h"

#include "ACSettings.h"
#include "ACSoundBank.h"
#include "ACTuning.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "Components/PointLightComponent.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

TStatId UACCombatSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UACCombatSubsystem, STATGROUP_Tickables);
}

bool UACCombatSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UACCombatSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// What stops the camera's arm: rooms (walls, floors, lids) and furniture taller than a head. A chair or a low
	// table between the camera and him must not make the picture lurch in; the camera passes through those. A tall
	// piece stops it, and stops it all the way up: when furniture did not, the camera came to rest on top of the
	// bedroom bookcase and the bookcase's lid was the bottom third of the first frame of the first duel (Nov 12).
	// Set at play, on the components: collision set on the level's actors does not survive a load.
	const bool bWallsStop = CVarACStageWalls.GetValueOnGameThread() == 0;
	// The columns belong to an actor of their own, so that a piece of furniture keeps its own size when asked.
	// His notes (Nov 13-14): the house too real beside the stylised figures, matched by paint and light; and shadows
	// pitch black. ac.HousePaint 1: every house surface in the game's flat paint, in its own average colour (the
	// MI_HouseFlat_<slot> instances make_sets.py makes). ac.DeepShadows 1: the bounce light in every set turned down.
	if (CVarACHousePaint.GetValueOnGameThread() != 0)
	{
		for (TActorIterator<AStaticMeshActor> It(&InWorld); It; ++It)
		{
			UStaticMeshComponent* Mesh = It->GetStaticMeshComponent();
			if (!Mesh || !Mesh->GetStaticMesh() || !Mesh->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Game/Props/House/")))
			{
				continue;
			}
			const FString MeshName = Mesh->GetStaticMesh()->GetName();
			if (MeshName.Contains(TEXT("Rug")) || MeshName.Contains(TEXT("Curtains")) || MeshName.Contains(TEXT("Life")) || MeshName.Contains(TEXT("Backdrop")) || MeshName.Contains(TEXT("Sign")))
			{
				continue;   // the patterned things keep their pictures (a plain rug read as a bare floor)
			}
			const TArray<FName> Slots = Mesh->GetMaterialSlotNames();
			for (int32 Index = 0; Index < Slots.Num(); ++Index)
			{
				const UMaterialInterface* Now = Mesh->GetMaterial(Index);
				if (Now && Now->GetName().StartsWith(TEXT("MI_Glow")))
				{
					continue;   // lit windows, neon and shades keep their light
				}
				const FString Path = FString::Printf(TEXT("/Game/Look/MI_HouseFlat_%s.MI_HouseFlat_%s"), *Slots[Index].ToString(), *Slots[Index].ToString());
				if (UMaterialInterface* Flat = LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet))
				{
					Mesh->SetMaterial(Index, Flat);
				}
			}
		}
	}
	{
		// The roof: the generated hut (a cottage, his note) or claude-side's stairhead, ac.Stairhead 1.
		const bool bStairhead = CVarACStairhead.GetValueOnGameThread() != 0;
		for (TActorIterator<AActor> It(&InWorld); It; ++It)
		{
			const bool bHut = It->ActorHasTag(TEXT("RoofHut"));
			const bool bHead = It->ActorHasTag(TEXT("Stairhead"));
			if (bHut || bHead)
			{
				const bool bShow = bHead ? bStairhead : !bStairhead;
				It->SetActorHiddenInGame(!bShow);
				It->SetActorEnableCollision(bShow);
			}
		}
	}
	if (CVarACDeepShadows.GetValueOnGameThread() > 0.0f)
	{
		for (TActorIterator<APostProcessVolume> It(&InWorld); It; ++It)
		{
			It->Settings.bOverride_IndirectLightingIntensity = true;
			It->Settings.IndirectLightingIntensity = FMath::Clamp(1.0f - CVarACDeepShadows.GetValueOnGameThread(), 0.0f, 1.0f);
		}
		// the shadows here are filled mostly by the sky light, not by bounce: it is taken down by the same share
		for (TActorIterator<AActor> It(&InWorld); It; ++It)
		{
			if (USkyLightComponent* Sky = It->FindComponentByClass<USkyLightComponent>())
			{
				Sky->SetIntensity(Sky->Intensity * FMath::Clamp(1.0f - CVarACDeepShadows.GetValueOnGameThread(), 0.0f, 1.0f));
			}
		}
	}

	// L3 (his word, Nov 15): the moonlight at the bedroom's and the kitchen's windows carries a tree's swaying shadow and
	// rain running down the pane (make_sets.py's M_MoonLight). ac.MoonMotion 0: plain moonlight.
	{
		static IConsoleVariable* MoonMotion = IConsoleManager::Get().RegisterConsoleVariable(TEXT("ac.MoonMotion"), 1,
			TEXT("L3: the moonlight at the windows carries swaying branches and rain on the pane (1); 0: plain moonlight. Play start."), ECVF_Default);
		// L2: the shafts the air shows and the dust in them (ac.Volumetric 0: neither)
		static IConsoleVariable* Volumetric = IConsoleManager::Get().RegisterConsoleVariable(TEXT("ac.Volumetric"), 1,
			TEXT("L2: the moon's shafts at the windows are seen in the air, with dust drifting in them (1); 0: neither. Play start."), ECVF_Default);
		if (Volumetric->GetInt() == 0)
		{
			for (TActorIterator<AActor> It(&InWorld); It; ++It)
			{
				if (It->ActorHasTag(TEXT("MoonDust")))
				{
					It->SetActorHiddenInGame(true);
				}
				else if (It->ActorHasTag(TEXT("MoonMotion")))
				{
					if (ULightComponent* Light = It->FindComponentByClass<ULightComponent>())
					{
						Light->SetVolumetricScatteringIntensity(0.0f);
					}
				}
			}
		}
		if (MoonMotion->GetInt() == 0)
		{
			for (TActorIterator<AActor> It(&InWorld); It; ++It)
			{
				if (It->ActorHasTag(TEXT("MoonMotion")))
				{
					if (ULightComponent* Light = It->FindComponentByClass<ULightComponent>())
					{
						Light->SetLightFunctionMaterial(nullptr);
					}
				}
			}
		}
	}
	FActorSpawnParameters ColumnParams;
	ColumnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Columns = InWorld.SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, ColumnParams);
	for (TActorIterator<AStaticMeshActor> It(&InWorld); It; ++It)
	{
		// His notes 15 and 25 (Nov 14): the house's window glass was opaque, near black and mirror smooth (roughness
		// 0.04): what showed in the windows was the room's lamps and a blue sky reflected, not the night outside. The
		// panes go; the sky, the yard and the hotel across it are seen, and the moonlight still comes in.
		if (const UStaticMeshComponent* Pane = It->GetStaticMeshComponent(); Pane && Pane->GetStaticMesh()
			&& Pane->GetStaticMesh()->GetName().StartsWith(TEXT("SM_House_")) && Pane->GetStaticMesh()->GetName().EndsWith(TEXT("_Glass")))
		{
			It->SetActorHiddenInGame(true);
			It->SetActorEnableCollision(false);
			continue;
		}
		// A piece he walks through or past and never stands behind (the house's stair, glass, trim, doors; tagged by
		// make_sets.py's no_column), or one nothing touches: no column, and the camera passes through it. Without this
		// the hall's glass, whose bounds run the length of the hall, raised a column that pulled the camera into his
		// head all the way up the stair (Nov 13 night).
		if (It->ActorHasTag(TEXT("NoColumn")) || (It->GetStaticMeshComponent() && It->GetStaticMeshComponent()->GetCollisionEnabled() == ECollisionEnabled::NoCollision))
		{
			if (UPrimitiveComponent* Shape = Cast<UPrimitiveComponent>(It->GetRootComponent()))
			{
				Shape->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			}
			continue;
		}
		const FBox Bounds = It->GetComponentsBoundingBox();
		const FVector Size = Bounds.GetSize();
		// A floor slab of any size is a room surface too (the house's hall floor and landing: the camera dropped through
		// them when he looked up, his notes 21 and 25, Nov 13 night).
		const bool bSlab = Size.Z < 45.0f && Size.X > 200.0f && Size.Y > 200.0f;
		const bool bRoom = It->ActorHasTag(TEXT("Cutaway")) || bSlab || (Size.X > 400.0f && Size.Y > 400.0f) || Size.GetMax() > 2500.0f;
		if (UPrimitiveComponent* Shape = Cast<UPrimitiveComponent>(It->GetRootComponent()))
		{
			Shape->SetCollisionResponseToChannel(ECC_Camera, bRoom && bWallsStop ? ECR_Block : ECR_Ignore);
		}
		const bool bTall = !bRoom && Size.Z > 150.0f && FMath::Max(Size.X, Size.Y) > 60.0f;
		if (bTall && bWallsStop && Columns)
		{
			// A box of the piece's own footprint, turned with it, from its foot to above any camera height.
			FVector Centre = Bounds.GetCenter();
			FVector Half = Size * 0.5f;
			FRotator Turn = FRotator::ZeroRotator;
			const FRotator Facing = It->GetActorRotation();
			const UStaticMeshComponent* Mesh = It->GetStaticMeshComponent();
			if (Mesh && Mesh->GetStaticMesh() && FMath::Abs(Facing.Pitch) < 1.0f && FMath::Abs(Facing.Roll) < 1.0f)
			{
				const FBox Local = Mesh->GetStaticMesh()->GetBoundingBox();
				Centre = Mesh->GetComponentTransform().TransformPosition(Local.GetCenter());
				Half = Local.GetExtent() * Mesh->GetComponentScale().GetAbs();
				Turn = FRotator(0.0f, Facing.Yaw, 0.0f);
			}
			const float Foot = Centre.Z - Half.Z;
			const float Top = FMath::Max(Centre.Z + Half.Z, Foot + 330.0f);
			UBoxComponent* Column = NewObject<UBoxComponent>(Columns);
			Column->SetBoxExtent(FVector(Half.X, Half.Y, (Top - Foot) * 0.5f));
			Column->SetWorldLocationAndRotation(FVector(Centre.X, Centre.Y, (Top + Foot) * 0.5f), Turn);
			Column->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Column->SetCollisionResponseToAllChannels(ECR_Ignore);
			Column->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
			Column->SetCanEverAffectNavigation(false);
			Column->SetGenerateOverlapEvents(false);
			Column->RegisterComponent();
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	CutCamera = InWorld.SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Params);
	if (CutCamera)
	{
		UCameraComponent* Camera = CutCamera->GetCameraComponent();
		Camera->SetFieldOfView(38.0f);            // long lens: flat, graphic
		Camera->SetConstraintAspectRatio(false);
	}
	ClashLight = InWorld.SpawnActor<APointLight>(APointLight::StaticClass(), FTransform::Identity, Params);
	if (ClashLight)
	{
		UPointLightComponent* Light = ClashLight->PointLightComponent;
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(0.0f);
		Light->SetAttenuationRadius(520.0f);
		Light->SetLightColor(FLinearColor(1.0f, 0.82f, 0.55f));
		Light->SetCastShadows(false);
	}
	// Sparks and shots are particle systems (built by Scripts/make_fx.py). Loaded here, at play start, and not in
	// a constructor: an asset found in a constructor is pinned and can no longer be rebuilt by script.
	SparksFx = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Sparks.NS_Sparks"));
	ShotFx = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Shot.NS_Shot"));
	BloodFx = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_Blood.NS_Blood"));
	BulletCutFx = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_BulletCut.NS_BulletCut"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	StainMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FX/M_FXBloodStain.M_FXBloodStain"));
	// The driver's reading (Nov 15 night): that decal is lit and very dark, and on the house's dark boards and the roof's
	// tar at night it does not show. The 141's stain is unlit: the same one here, in blood's own red, shows wherever it
	// falls. ac.BloodUnlit 0: the lit one. Read at play start.
	static TAutoConsoleVariable<int32> CVarACBloodUnlit(TEXT("ac.BloodUnlit"), 1, TEXT("1: floor blood in the fights uses the 141's unlit stain, so it shows in the dark (0: the lit, dark decal as before). Play start."));
	if (CVarACBloodUnlit.GetValueOnGameThread() != 0)
	{
		if (UMaterialInterface* Unlit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Charge/M_ChargeStain.M_ChargeStain"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			if (UMaterialInstanceDynamic* Red = UMaterialInstanceDynamic::Create(Unlit, this))
			{
				Red->SetVectorParameterValue(TEXT("Blood"), FLinearColor(0.4f, 0.015f, 0.012f));
				StainMaterial = Red;
			}
		}
	}
	LastRealSeconds = FPlatformTime::Seconds();
}

void UACCombatSubsystem::Sparks(const FVector& At, const FVector& Toward, int32 Count, float Speed)
{
	if (!SparksFx)
	{
		return;
	}
	// The system throws along its forward; it runs on world time, so a hitstop holds the sparks in the air.
	const FVector Axis = Toward.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	if (UNiagaraComponent* Fx = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), SparksFx, At, Axis.Rotation(),
		FVector::OneVector, true, false, ENCPoolMethod::AutoRelease))
	{
		Fx->SetVariableInt(TEXT("User.Count"), Count);
		Fx->SetVariableFloat(TEXT("User.Speed"), Speed);
		Fx->Activate(true);
	}
}

static TAutoConsoleVariable<float> CVarACEmberLight(TEXT("ac.EmberLight"), 60.0f,
	TEXT("L1: the candelas of each of a bullet cut's four embers as they are thrown (dying as they cool; 0: no light)."));
static TAutoConsoleVariable<int32> CVarACBulletCut(TEXT("ac.BulletCut"), 1,
	TEXT("L1 (Nov 15): a bullet cut out of the air throws bent air, sparks that skitter on the floor and embers that light it (1); 0: the old spray of sparks."));

void UACCombatSubsystem::BulletCut(const FVector& At, const FVector& Toward)
{
	if (!BulletCutFx || CVarACBulletCut.GetValueOnGameThread() == 0)
	{
		Sparks(At, Toward, 14, 520.0f);
		return;
	}
	// Thrown back down the bullet's line and a little up, so the fan arcs before it falls and skitters.
	const FVector Axis = (Toward.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector) + FVector(0.0, 0.0, 0.25)).GetSafeNormal();
	if (UNiagaraComponent* Fx = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), BulletCutFx, At, Axis.Rotation(),
		FVector::OneVector, true, false, ENCPoolMethod::AutoRelease))
	{
		Fx->SetVariableInt(TEXT("User.Count"), 16);
		Fx->SetVariableFloat(TEXT("User.Speed"), 520.0f);
		Fx->Activate(true);
	}
	if (ClashLight)
	{
		ClashLight->SetActorLocation(At);
		ClashGlow = FMath::Max(ClashGlow, 1.3f);
	}
	// L1: four embers' lights, thrown back down the line with the sparks, low and a little wide; each finds the floor under it
	if (EmberLights.Num() == 0)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			if (APointLight* Lamp = GetWorld()->SpawnActor<APointLight>(APointLight::StaticClass(), FTransform::Identity, Params))
			{
				UPointLightComponent* Light = Lamp->PointLightComponent;
				Light->SetMobility(EComponentMobility::Movable);
				Light->SetIntensityUnits(ELightUnits::Candelas);
				Light->SetIntensity(0.0f);
				Light->SetAttenuationRadius(110.0f);
				Light->SetSourceRadius(1.0f);
				Light->SetLightColor(FLinearColor(1.0f, 0.55f, 0.18f));
				Light->SetCastShadows(false);
				EmberLights.Add(Lamp);
			}
		}
	}
	for (int32 Index = 0; Index < 4 && Index < EmberLights.Num(); ++Index)
	{
		FEmber& Ember = Embers[Index];
		const FVector Out = Axis.RotateAngleAxis(FMath::FRandRange(-40.0f, 40.0f), FVector::UpVector).RotateAngleAxis(FMath::FRandRange(-25.0f, 10.0f), FVector::CrossProduct(Axis, FVector::UpVector).GetSafeNormal());
		Ember.At = At;
		Ember.Velocity = Out * FMath::FRandRange(90.0f, 240.0f);
		Ember.Age = 0.0f;
		Ember.Life = FMath::FRandRange(0.9f, 1.3f);
		FHitResult Floor;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(ACEmberFloor), false);
		Ember.FloorZ = GetWorld()->LineTraceSingleByChannel(Floor, At, At - FVector(0.0, 0.0, 400.0), ECC_Visibility, Query) ? Floor.ImpactPoint.Z + 2.0f : At.Z - 140.0f;
	}
}

void UACCombatSubsystem::Blood(const FVector& At, const FVector& Toward, int32 Count, float Speed)
{
	if (!BloodFx)
	{
		return;   // NS_Blood is made by Scripts/make_fx.py; until it is, a landed blow has none
	}
	// Thrown along the system's forward: the way the blow or the bullet travelled.
	const FVector Axis = Toward.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	if (UNiagaraComponent* Fx = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), BloodFx, At, Axis.Rotation(),
		FVector::OneVector, true, false, ENCPoolMethod::AutoRelease))
	{
		Fx->SetVariableInt(TEXT("User.Count"), Count);
		Fx->SetVariableFloat(TEXT("User.Speed"), Speed);
		Fx->Activate(true);
	}
	// Where the drops come down: a few stains on the floor ahead of the blow, laid as the drops land and gone
	// within about three seconds (Nov 13, the human: "would be nice if blood dropped on floor too"; rated for teens,
	// so nothing stays).
	if (!StainMaterial)
	{
		return;
	}
	// His play, Nov 15 evening: "we used to have blood drop on the ground during the Vee fight and Axon fight, what
	// happened to that??". The stains were laid by a visibility trace that gave the stain up when a body stood under it
	// (the one struck, the one striking), and those laid were 9 to 20 cm wide, 6 cm deep and gone in three seconds. Now
	// the floor is found past bodies (static and moving things only, their own triangles), the drops come in a scatter
	// ahead of the blow and one or two fall straight down where it landed, and they stay under four seconds before they
	// fade (brief: nothing remains). ac.FightV1 1: as before.
	const FVector Flat = Toward.GetSafeNormal2D();
	const bool bOld = IConsoleManager::Get().FindConsoleVariable(TEXT("ac.FightV1")) && IConsoleManager::Get().FindConsoleVariable(TEXT("ac.FightV1"))->GetInt() != 0;
	const int32 Stains = Count >= 12 ? 3 : 2;
	const int32 Drips = bOld ? 0 : (Count >= 12 ? 2 : 1);   // (five and four of them, larger, pooled on the rug in a quick exchange: too much for the rating)
	FCollisionObjectQueryParams Solid;
	Solid.AddObjectTypesToQuery(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
	for (int32 Index = 0; Index < Stains + Drips; ++Index)
	{
		const bool bDrip = Index >= Stains;
		const FVector From = bDrip
			? At + Flat * FMath::FRandRange(-6.0f, 22.0f) + FVector(FMath::FRandRange(-10.0f, 10.0f), FMath::FRandRange(-10.0f, 10.0f), 0.0f)
			: At + Flat * FMath::FRandRange(30.0f, 50.0f + Speed * 0.25f) + FVector(FMath::FRandRange(-18.0f, 18.0f), FMath::FRandRange(-18.0f, 18.0f), 0.0f);
		FHitResult Floor;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(ACStain), true);
		const bool bFound = bOld
			? GetWorld()->LineTraceSingleByChannel(Floor, From, From - FVector(0, 0, 260.0f), ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(ACStain), false))
			: GetWorld()->LineTraceSingleByObjectType(Floor, From, From - FVector(0, 0, 300.0f), Solid, Query);
		if (!bFound || Cast<ACharacter>(Floor.GetActor()) || Floor.ImpactNormal.Z < 0.6f)
		{
			continue;
		}
		const FVector Spot = Floor.ImpactPoint;
		const FRotator Facing = (-Floor.ImpactNormal).Rotation() + FRotator(0, 0, FMath::FRandRange(0.0f, 360.0f));
		const float Radius = bOld ? FMath::FRandRange(9.0f, 20.0f) : (bDrip ? FMath::FRandRange(5.0f, 8.0f) : FMath::FRandRange(10.0f, 19.0f));
		const float Life = bOld ? 3.2f : 3.8f;
		FTimerHandle Later;
		GetWorld()->GetTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(this, [this, Spot, Facing, Radius, Life, bOld]()
		{
			// deep enough to reach through a rug's thickness to the boards and back (it was 6 cm)
			if (UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(GetWorld(), StainMaterial, FVector(bOld ? 6.0f : 18.0f, Radius, Radius), Spot, Facing, Life))
			{
				Decal->SetFadeScreenSize(0.0f);
				Decal->SetFadeOut(Life - 1.8f, 1.8f, false);
			}
		}), bDrip ? FMath::FRandRange(0.12f, 0.7f) : FMath::FRandRange(0.22f, 0.45f), false);
	}
}

FVector UACCombatSubsystem::ThrownOff(const FVector& Attacker, const FVector& Defender)
{
	const FVector Flat = (Defender - Attacker).GetSafeNormal2D();
	if (Flat.IsNearlyZero())
	{
		return FVector::UpVector;
	}
	// cos 30 and sin 30
	return (Flat * 0.866f + FVector::UpVector * 0.5f).GetSafeNormal();
}

FVector UACCombatSubsystem::StruckAt(const ACharacter* Who, const FVector& Travel)
{
	if (!Who)
	{
		return FVector::ZeroVector;
	}
	// The chest bone where the body has one (every body here is the one skeleton family); else above the capsule's middle.
	FVector Chest = Who->GetActorLocation() + FVector(0.0f, 0.0f, 35.0f);
	if (const USkeletalMeshComponent* Mesh = Who->GetMesh())
	{
		if (Mesh->GetBoneIndex(TEXT("spine_03")) != INDEX_NONE)
		{
			Chest = Mesh->GetBoneLocation(TEXT("spine_03"));
		}
	}
	// On the near side: the blow arrives travelling along Travel, so it meets the body before its middle.
	return Chest - Travel.GetSafeNormal2D() * 14.0f;
}

bool UACCombatSubsystem::RequestAttack(AActor* Who)
{
	if (!TurnHolder.IsValid() || TurnHolder == Who)
	{
		TurnHolder = Who;
		return true;
	}
	return false;
}

void UACCombatSubsystem::ReleaseAttack(AActor* Who)
{
	if (TurnHolder == Who)
	{
		TurnHolder = nullptr;
	}
}

void UACCombatSubsystem::Tracer(const FVector& From, const FVector& To)
{
	const FVector Along = To - From;
	if (ShotFx)
	{
		// At the muzzle, turned along the bullet's way: its line, the flash, the burning powder, the smoke.
		if (UNiagaraComponent* Fx = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), ShotFx, From, Along.Rotation(),
			FVector::OneVector, true, false, ENCPoolMethod::AutoRelease))
		{
			Fx->SetVariableFloat(TEXT("User.Length"), Along.Size());
			Fx->Activate(true);
		}
	}
	if (ClashLight)
	{
		// The shot lights whoever fired it for an instant, as a blow lights the blades.
		ClashLight->SetActorLocation(From + Along.GetSafeNormal() * 22.0f);
		ClashGlow = FMath::Max(ClashGlow, 0.9f);
	}
}

void UACCombatSubsystem::Clash(const FVector& Where, bool bHeavy, const FVector& Toward)
{
	UACSoundBank::Play(this, bHeavy ? TEXT("parry_heavy") : TEXT("parry"), 1.0f, 1.0f, 0.08f);
	// NS_Sparks throws a fan along its forward (since Nov 13), so the way matters: thrown off the blade, not up.
	// No two alike (Nov 13, the human: "varying sparks too"): the fan turned up to 35 degrees off the blow, its size
	// and speed spread by a third either way.
	FVector Way = Toward.IsNearlyZero() ? FVector::UpVector : Toward.GetSafeNormal();
	Way = Way.RotateAngleAxis(FMath::FRandRange(-35.0f, 35.0f), FVector::UpVector);
	Way = (Way + FVector(0, 0, FMath::FRandRange(-0.25f, 0.45f))).GetSafeNormal();
	const float Spread = FMath::FRandRange(0.7f, 1.35f);
	Sparks(Where, Way, FMath::RoundToInt((bHeavy ? 30 : 16) * Spread), (bHeavy ? 620.0f : 460.0f) * FMath::FRandRange(0.75f, 1.3f));
	if (ClashLight)
	{
		ClashLight->SetActorLocation(Where);
		ClashGlow = bHeavy ? 1.5f : 1.0f;
	}
}

void UACCombatSubsystem::Tick(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// In play the camera is on an arm and stops at walls, so it stays in the room with him. (The first version let
	// it pass through and lifted out whatever wall was in its way; the human, playing it: "the camera clips out left
	// right and center". ac.StageWalls 1 brings that back.) A wall lifted for a story shot goes back when play resumes.
	if (CVarACStageWalls.GetValueOnGameThread() == 0)
	{
		// In play nothing stays lifted. The film's flag is not trusted alone: a story shot that gave the camera back
		// without clearing it left the bedroom's painted wall lifted for a whole retake (his play, Nov 15: "one of my
		// bedroom walls is gone"). Seeing through his own camera is proof enough that no shot needs the wall.
		const APlayerController* Viewer = UGameplayStatics::GetPlayerController(World, 0);
		const bool bOwnView = Viewer && Viewer->GetPawn() && Viewer->GetViewTarget() == Viewer->GetPawn();
		if (LiftedWalls.Num() > 0 && !bInCut && (!bFilmHoldsCamera || bOwnView) && !FACMenu::Get().IsOpen())
		{
			RestoreWalls();
		}
	}
	else if (!bInCut && !bFilmHoldsCamera && !FACMenu::Get().IsOpen())
	{
		if (const APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0))
		{
			if (PC->PlayerCameraManager && PC->GetPawn())
			{
				const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
				const FVector Him = PC->GetPawn()->GetActorLocation() + FVector(0, 0, 50.0f);
				// Only touch the walls when the answer changes: lifting is a visible cut.
				TArray<TWeakObjectPtr<AActor>> Before = LiftedWalls;
				for (const TWeakObjectPtr<AActor>& Wall : Before)
				{
					if (Wall.IsValid())
					{
						Wall->SetActorHiddenInGame(false);
					}
				}
				LiftedWalls.Reset();
				LiftWallsBetween(Eye, Him);
			}
		}
	}

	const double Now = FPlatformTime::Seconds();
	const float Base = FMath::Clamp(CVarACTimeScale.GetValueOnGameThread(), 0.01f, 4.0f);
	// Effect clocks run at base speed, so a slowed game (for frame-by-frame captures) slows them too.
	// The application's own frame time, not the wall clock: under a fixed frame step (the test tools) the two differ.
	const float Step = FMath::Min(static_cast<float>(FApp::GetDeltaTime()), 0.25f) * Base;
	LastRealSeconds = Now;

	// L1: the embers fly, fall, land and skid a little, and go out (the clash lamp's clock: a held frame holds them)
	for (int32 Index = 0; Index < 4 && Index < EmberLights.Num(); ++Index)
	{
		FEmber& Ember = Embers[Index];
		APointLight* Lamp = EmberLights[Index];
		if (!Lamp || Ember.Age < 0.0f)
		{
			continue;
		}
		Ember.Age += Step;
		if (Ember.Age >= Ember.Life)
		{
			Ember.Age = -1.0f;
			Lamp->PointLightComponent->SetIntensity(0.0f);
			continue;
		}
		Ember.Velocity.Z -= 980.0f * Step;
		Ember.At += Ember.Velocity * Step;
		if (Ember.At.Z < Ember.FloorZ)
		{
			Ember.At.Z = Ember.FloorZ;
			Ember.Velocity = FVector(Ember.Velocity.X * 0.45f, Ember.Velocity.Y * 0.45f, -Ember.Velocity.Z * 0.25f);   // a small bounce, a skid
		}
		const float Left = 1.0f - Ember.Age / Ember.Life;
		Lamp->SetActorLocation(Ember.At);
		Lamp->PointLightComponent->SetIntensity(CVarACEmberLight.GetValueOnGameThread() * Left * Left);
	}
	if (ClashLight && ClashGlow > 0.0f)
	{
		ClashGlow = FMath::Max(0.0f, ClashGlow - Step / 0.16f);
		ClashLight->PointLightComponent->SetIntensity(ClashGlow * ClashGlow * 520.0f);
	}

	float Effect = 1.0f;
	if (HitstopLeft > 0.0f)
	{
		HitstopLeft -= Step;
		Effect = 0.0f;
	}
	else if (SlowLeft > 0.0f)
	{
		SlowLeft -= Step;
		Effect = FMath::Lerp(1.0f, SlowSpeed, FMath::Clamp(SlowLeft / 0.14f, 0.0f, 1.0f));   // out of it gently
	}
	else if (bInCut && TailLeft >= 0.0f)
	{
		TailLeft -= Step;
		Effect = CVarACCutSlow.GetValueOnGameThread();
		if (TailLeft < 0.0f)
		{
			CancelExchange();
			Effect = 1.0f;
		}
	}

	if (FightTail >= 0.0f)
	{
		FightTail -= Step;
		if (FightTail < 0.0f)
		{
			FightAttacker = nullptr;
		}
	}

	if (bInCut)
	{
		CutClock += Step;
		if (!CutDefender.IsValid() || !CutAttacker.IsValid())
		{
			CancelExchange();
		}
	}

	UGameplayStatics::SetGlobalTimeDilation(World, FMath::Max(Base * Effect, 0.0001f));
}

void UACCombatSubsystem::LiftWallsBetween(const FVector& From, const FVector& To)
{
	if (StageWalls.Num() == 0)
	{
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if (It->ActorHasTag(TEXT("Cutaway")))
			{
				StageWalls.Add(*It);
				// With ac.StageWalls 1 the shoulder camera passes through stage walls (they are lifted out of its way
				// instead); otherwise they stop it. Set here, at play: the same setting made on the level did not survive a save.
				if (UPrimitiveComponent* Shape = Cast<UPrimitiveComponent>(It->GetRootComponent()))
				{
					Shape->SetCollisionResponseToChannel(ECC_Camera, CVarACStageWalls.GetValueOnGameThread() != 0 ? ECR_Ignore : ECR_Block);
				}
			}
		}
		// A wall never leaves alone: the window on it, the door in it, the wardrobe against it go too.
		StageDressing.SetNum(StageWalls.Num());
		for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
		{
			if (It->ActorHasTag(TEXT("Cutaway")))
			{
				continue;
			}
			const FBox Box = It->GetComponentsBoundingBox();
			const FVector Size = Box.GetSize();
			// A house room's trim is one piece round all four walls (its bounds are the room's): it goes with any of its
			// walls, or the near wall's picture rail is a black bar across a story shot (his note 28, Nov 13 night).
			const bool bTrim = It->ActorHasTag(TEXT("Trim"));
			if (!bTrim && ((Size.X > 400.0f && Size.Y > 400.0f) || Size.GetMax() > 2500.0f))
			{
				continue;   // floors, lids, grounds and skies stay
			}
			for (int32 Index = 0; Index < StageWalls.Num(); ++Index)
			{
				// 30 cm: the old rooms' pictures hang a hand's width off the house's walls (the black panel in the same shot)
				if (StageWalls[Index].IsValid() && StageWalls[Index]->GetComponentsBoundingBox().ExpandBy(bTrim ? 4.0f : 30.0f).Intersect(Box))
				{
					StageDressing[Index].Add(*It);
					if (UPrimitiveComponent* Shape = Cast<UPrimitiveComponent>(It->GetRootComponent()))
					{
						Shape->SetCastHiddenShadow(true);   // like the wall, it keeps its shadow: the light does not change
						Shape->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
						Shape->SetAffectIndirectLightingWhileHidden(true);
					}
				}
			}
		}
		// And whatever rests on one of those pieces (the jar on the dresser) goes with the piece: two more rounds.
		for (int32 Round = 0; Round < 2; ++Round)
		{
			for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
			{
				if (It->ActorHasTag(TEXT("Cutaway")))
				{
					continue;
				}
				const FBox Box = It->GetComponentsBoundingBox();
				const FVector Size = Box.GetSize();
				if ((Size.X > 400.0f && Size.Y > 400.0f) || Size.GetMax() > 2500.0f)
				{
					continue;
				}
				for (int32 Index = 0; Index < StageDressing.Num(); ++Index)
				{
					if (StageDressing[Index].Contains(*It))
					{
						continue;
					}
					for (const TWeakObjectPtr<AActor>& Piece : StageDressing[Index])
					{
						if (Piece.IsValid() && Piece->GetComponentsBoundingBox().ExpandBy(3.0f).Intersect(Box))
						{
							StageDressing[Index].Add(*It);
							if (UPrimitiveComponent* Shape = Cast<UPrimitiveComponent>(It->GetRootComponent()))
							{
								Shape->SetCastHiddenShadow(true);
								Shape->SetAffectIndirectLightingWhileHidden(true);
								Shape->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
							}
							break;
						}
					}
				}
			}
		}
	}
	for (int32 Index = 0; Index < StageWalls.Num(); ++Index)
	{
		const TWeakObjectPtr<AActor>& Wall = StageWalls[Index];
		if (!Wall.IsValid() || Wall->IsHidden())
		{
			continue;
		}
		const FBox Box = Wall->GetComponentsBoundingBox().ExpandBy(4.0f);
		FVector HitPoint, HitNormal;
		float HitTime = 0.0f;
		if (Box.IsInside(From) || FMath::LineExtentBoxIntersection(Box, From, To, FVector::ZeroVector, HitPoint, HitNormal, HitTime))
		{
			Wall->SetActorHiddenInGame(true);
			LiftedWalls.Add(Wall);
			if (StageDressing.IsValidIndex(Index))
			{
				for (const TWeakObjectPtr<AActor>& Piece : StageDressing[Index])
				{
					if (Piece.IsValid() && !Piece->IsHidden())
					{
						Piece->SetActorHiddenInGame(true);
						LiftedWalls.Add(Piece);
					}
				}
			}
		}
	}
}

void UACCombatSubsystem::RestoreWalls()
{
	for (const TWeakObjectPtr<AActor>& Wall : LiftedWalls)
	{
		if (Wall.IsValid())
		{
			Wall->SetActorHiddenInGame(false);
		}
	}
	LiftedWalls.Reset();
}

void UACCombatSubsystem::Hitstop(float Seconds)
{
	HitstopLeft = FMath::Max(HitstopLeft, Seconds);
}

void UACCombatSubsystem::SlowBeat(float Seconds, float Speed)
{
	if (SlowLeft <= 0.0f)
	{
		UACSoundBank::Play(this, TEXT("slow"), 0.6f);   // the air slowing
	}
	SlowLeft = FMath::Max(SlowLeft, Seconds);
	SlowSpeed = FMath::Clamp(Speed, 0.05f, 1.0f);
}

void UACCombatSubsystem::BeginExchange(AActor* Defender, AActor* Attacker)
{
	if (!Defender || !Attacker)
	{
		return;
	}
	FightAttacker = Attacker;
	FightTail = -1.0f;
	if (CVarACCut.GetValueOnGameThread() == 0 || !CutCamera)
	{
		return;   // the picture stays with the player
	}
	TailLeft = -1.0f;
	if (bInCut && CutDefender == Defender && CutAttacker == Attacker)
	{
		return;   // already framed: the exchange goes on in the same shot
	}
	CutDefender = Defender;
	CutAttacker = Attacker;
	PlaceCutCamera();
	bInCut = true;
	CutClock = 0.0f;
	SetView(CutCamera);
}

void UACCombatSubsystem::CutToPair(AActor* A, AActor* B, float Side, float Tight)
{
	if (!CutCamera || !A || !B)
	{
		return;
	}
	TailLeft = -1.0f;
	CutDefender = A;
	CutAttacker = B;
	if (Side != 0.0f)
	{
		CutSide = Side > 0.0f ? 1.0f : -1.0f;
	}
	CutTight = FMath::Clamp(Tight, 0.5f, 1.6f);
	bInCut = true;      // set first: the camera keeps the side it was told, not the side the last shot was on
	PlaceCutCamera();
	CutTight = 1.0f;
	CutClock = 0.0f;
	SetView(CutCamera);
}

void UACCombatSubsystem::EndExchange(float TailSeconds)
{
	FightTail = FMath::Max(TailSeconds, 0.0f);
	if (bInCut)
	{
		TailLeft = FMath::Max(TailSeconds, 0.0f);
	}
}

void UACCombatSubsystem::CancelExchange()
{
	FightAttacker = nullptr;
	FightTail = -1.0f;
	if (!bInCut)
	{
		return;
	}
	bInCut = false;
	TailLeft = -1.0f;
	RestoreWalls();
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		SetView(PC->GetPawn());
	}
}

void UACCombatSubsystem::SetView(AActor* Target)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC || !Target)
	{
		return;
	}
	PC->SetViewTarget(Target);   // no blend: a cut
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->SetGameCameraCutThisFrame();
	}
}

void UACCombatSubsystem::PlaceCutCamera()
{
	const AActor* Defender = CutDefender.Get();
	const AActor* Attacker = CutAttacker.Get();
	UWorld* World = GetWorld();
	if (!Defender || !Attacker || !World)
	{
		return;
	}

	const FVector A = Defender->GetActorLocation();
	const FVector B = Attacker->GetActorLocation();
	FVector Axis = (B - A).GetSafeNormal2D();
	if (Axis.IsNearlyZero())
	{
		Axis = Defender->GetActorForwardVector().GetSafeNormal2D();
	}
	const FVector Side = FVector::CrossProduct(FVector::UpVector, Axis);   // to the defender's left as they face the attacker
	const FVector Middle = (A + B) * 0.5f;
	const float Gap = FVector::Dist2D(A, B);
	// Far enough that both bodies fit a 38 degree lens with air on each side.
	const float Distance = FMath::Clamp(Gap * 1.1f + 640.0f, 780.0f, 2300.0f) * CutTight;   // a long gap is held by standing back, not by a wide lens
	const FVector LookAt = Middle + FVector(0, 0, -4.0f);
	const float Height = -30.0f;   // a little below the waist: figures stand tall against the room

	// Stay on the side the game camera is on (do not cross the line), unless a wall is in the way.
	if (const APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0))
	{
		if (PC->PlayerCameraManager && !bInCut)
		{
			const FVector ToCamera = PC->PlayerCameraManager->GetCameraLocation() - Middle;
			CutSide = FVector::DotProduct(ToCamera, Side) >= 0.0f ? 1.0f : -1.0f;
		}
	}

	// The stage is a set. The camera stands where the frame is best, on the side the game camera was on,
	// and whatever stands between the lens and a body is struck for as long as the shot lasts:
	// stage walls always, furniture when it is tall enough to cover someone. Nothing pushes the camera in.
	const FVector Best = LookAt + Side * CutSide * Distance + FVector(0, 0, Height);
	const FRotator Facing = (LookAt - Best).Rotation();
	CutCamera->SetActorLocationAndRotation(Best, Facing);
	RestoreWalls();
	const FVector Head(0, 0, 58.0f);
	const float Waist = FMath::Min(A.Z, B.Z) + 10.0f;
	for (const FVector& To : { A, A + Head, B, B + Head, LookAt })
	{
		LiftWallsBetween(Best, To);
		for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
		{
			// doors, stairs and glass (make_sets.py's no_column) are things he passes through: lifting one leaves a hole
			// in the house (his play, Nov 15: the bedroom door vanished as Axon limped out through it)
			if (It->IsHidden() || It->ActorHasTag(TEXT("Cutaway")) || It->ActorHasTag(TEXT("NoColumn")))
			{
				continue;
			}
			const FBox Box = It->GetComponentsBoundingBox().ExpandBy(6.0f);
			if (Box.Max.Z < Waist || Box.GetSize().GetMax() > 2500.0f || (Box.GetSize().X > 400.0f && Box.GetSize().Y > 400.0f))
			{
				continue;   // low things make a foreground; floors, grounds and skies are not furniture
			}
			FVector HitPoint, HitNormal;
			float HitTime = 0.0f;
			if (Box.IsInside(Best) || FMath::LineExtentBoxIntersection(Box, Best, To, FVector::ZeroVector, HitPoint, HitNormal, HitTime))
			{
				It->SetActorHiddenInGame(true);
				LiftedWalls.Add(*It);
			}
		}
	}
	// A long gap (a pistol across the room) may still need a wider lens to hold both figures.
	const float Needed = FMath::RadiansToDegrees(2.0f * FMath::Atan((Gap * 0.5f + 150.0f) / Distance));
	const float Lens = FMath::Clamp(Needed, 38.0f, 85.0f);
	CutCamera->GetCameraComponent()->SetFieldOfView(Lens);
}

// A way to look at an effect on its own, a step in front of the player: ac.Fx sparks | heavy | shot | blood.
// (An effect that lives a third of a second inside a duel is hard to photograph; this is how they are judged.)
static FAutoConsoleCommandWithWorldAndArgs GACShowEffect(
	TEXT("ac.Fx"), TEXT("Show an effect a step in front of the player: sparks, heavy, shot, blood."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UACCombatSubsystem* Combat = World ? World->GetSubsystem<UACCombatSubsystem>() : nullptr;
		const APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
		if (!Combat || !Pawn)
		{
			return;
		}
		// Forward and a little to the right, so his own back is not in the way of the picture.
		const FVector At = Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 170.0f + Pawn->GetActorRightVector() * 90.0f + FVector(0.0f, 0.0f, 30.0f);
		const FString What = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("sparks"));
		if (What == TEXT("shot"))
		{
			// From beside him, away across the room and to the right: the whole of the bullet's line is in the picture.
			Combat->Tracer(At, At + Pawn->GetActorRightVector() * 330.0f + Pawn->GetActorForwardVector() * 260.0f);
		}
		else if (What == TEXT("blood"))
		{
			// Thrown across the picture, as from a blow struck from his left.
			Combat->Blood(At, Pawn->GetActorRightVector());
		}
		else
		{
			// Thrown off across the picture, as a blow from his left met on a blade.
			Combat->Clash(At, What == TEXT("heavy"), UACCombatSubsystem::ThrownOff(At - Pawn->GetActorRightVector() * 100.0f, At));
		}
	}));
