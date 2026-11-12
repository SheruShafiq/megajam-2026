#include "ACCombatSubsystem.h"

#include "ACSettings.h"
#include "ACSoundBank.h"
#include "ACTuning.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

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
	TracerActor = InWorld.SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform::Identity, Params);
	if (TracerActor)
	{
		UStaticMeshComponent* Line = TracerActor->GetStaticMeshComponent();
		Line->SetMobility(EComponentMobility::Movable);
		Line->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		if (UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Look/M_Glow.M_Glow"), nullptr, LOAD_NoWarn))
		{
			Line->SetMaterial(0, Glow);
		}
		Line->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Line->SetCastShadow(false);
		TracerActor->SetActorHiddenInGame(true);
	}
	SparkActor = InWorld.SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
	if (SparkActor)
	{
		SparkMesh = NewObject<UInstancedStaticMeshComponent>(SparkActor, TEXT("Sparks"));
		SparkMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		if (UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Look/M_Glow.M_Glow"), nullptr, LOAD_NoWarn))
		{
			SparkMesh->SetMaterial(0, Glow);
		}
		SparkMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SparkMesh->SetCastShadow(false);
		SparkMesh->SetMobility(EComponentMobility::Movable);
		SparkActor->SetRootComponent(SparkMesh);
		SparkMesh->RegisterComponent();
	}
	LastRealSeconds = FPlatformTime::Seconds();
}

void UACCombatSubsystem::Sparks(const FVector& At, const FVector& Toward, int32 Count, float Speed)
{
	const FVector Axis = Toward.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	for (int32 Index = 0; Index < Count && SparkList.Num() < 400; ++Index)
	{
		FSpark Spark;
		Spark.Position = At;
		Spark.Velocity = FMath::VRandCone(Axis, FMath::DegreesToRadians(70.0f)) * Speed * FMath::FRandRange(0.35f, 1.0f);
		Spark.Life = FMath::FRandRange(0.18f, 0.5f);
		Spark.Fall = 980.0f;
		Spark.Drag = 2.2f;
		SparkList.Add(Spark);
	}
}

void UACCombatSubsystem::Embers(const FVector& At, float Spread, int32 Count)
{
	for (int32 Index = 0; Index < Count && SparkList.Num() < 400; ++Index)
	{
		FSpark Spark;
		Spark.Position = At + FVector(FMath::FRandRange(-Spread, Spread), FMath::FRandRange(-Spread, Spread), FMath::FRandRange(-30.0f, 60.0f));
		Spark.Velocity = FVector(FMath::FRandRange(-40.0f, 40.0f), FMath::FRandRange(-40.0f, 40.0f), FMath::FRandRange(90.0f, 260.0f));
		Spark.Life = FMath::FRandRange(1.2f, 3.2f);
		Spark.Fall = -40.0f;
		Spark.Drag = 0.25f;
		SparkList.Add(Spark);
	}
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
	if (!TracerActor)
	{
		return;
	}
	const FVector Along = To - From;
	TracerActor->SetActorLocationAndRotation((From + To) * 0.5f, Along.Rotation());
	TracerActor->SetActorScale3D(FVector(Along.Size() / 100.0f, 0.014f, 0.014f));
	TracerActor->SetActorHiddenInGame(false);
	TracerLeft = 0.07f;
}

void UACCombatSubsystem::Clash(const FVector& Where, bool bHeavy)
{
	UACSoundBank::Play(this, bHeavy ? TEXT("parry_heavy") : TEXT("parry"), 1.0f, 1.0f, 0.05f);
	Sparks(Where, FVector::UpVector, bHeavy ? 30 : 16, bHeavy ? 620.0f : 460.0f);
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

	// Over the shoulder, the camera may stand outside a room: whatever wall is between it and him is lifted out.
	// (Not while the settings screen is showing one of its pictures: it lifts its own wall.)
	if (!bInCut && !bFilmHoldsCamera && !FACMenu::Get().IsOpen())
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

	// Sparks live in game time: a hitstop holds them in the air.
	if (SparkMesh && (SparkList.Num() > 0 || SparkMesh->GetInstanceCount() > 0))
	{
		TArray<FTransform> Transforms;
		Transforms.Reserve(SparkList.Num());
		for (int32 Index = SparkList.Num() - 1; Index >= 0; --Index)
		{
			FSpark& Spark = SparkList[Index];
			Spark.Life -= DeltaTime;
			if (Spark.Life <= 0.0f)
			{
				SparkList.RemoveAtSwap(Index);
				continue;
			}
			Spark.Velocity += FVector(0, 0, -Spark.Fall) * DeltaTime;
			Spark.Velocity *= FMath::Max(0.0f, 1.0f - Spark.Drag * DeltaTime);
			Spark.Position += Spark.Velocity * DeltaTime;
			const float Length = FMath::Clamp(Spark.Velocity.Size() * 0.022f, 2.0f, 16.0f);
			Transforms.Emplace(Spark.Velocity.Rotation(), Spark.Position, FVector(Length / 100.0f, 0.006f, 0.006f));
		}
		SparkMesh->ClearInstances();
		if (Transforms.Num() > 0)
		{
			SparkMesh->AddInstances(Transforms, false, true);
		}
	}

	const double Now = FPlatformTime::Seconds();
	const float Base = FMath::Clamp(CVarACTimeScale.GetValueOnGameThread(), 0.01f, 4.0f);
	// Effect clocks run at base speed, so a slowed game (for frame-by-frame captures) slows them too.
	const float Step = FMath::Min(static_cast<float>(Now - LastRealSeconds), 0.25f) * Base;
	LastRealSeconds = Now;

	if (TracerActor && TracerLeft > 0.0f)
	{
		TracerLeft -= Step;
		if (TracerLeft <= 0.0f)
		{
			TracerActor->SetActorHiddenInGame(true);
		}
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
				// The shoulder camera passes through stage walls (they are lifted out of its way instead).
				// Set here, at play: the same setting made on the level did not survive a save.
				if (UPrimitiveComponent* Shape = Cast<UPrimitiveComponent>(It->GetRootComponent()))
				{
					Shape->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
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
			if ((Size.X > 400.0f && Size.Y > 400.0f) || Size.GetMax() > 2500.0f)
			{
				continue;   // floors, lids, grounds and skies stay
			}
			for (int32 Index = 0; Index < StageWalls.Num(); ++Index)
			{
				if (StageWalls[Index].IsValid() && StageWalls[Index]->GetComponentsBoundingBox().ExpandBy(12.0f).Intersect(Box))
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

void UACCombatSubsystem::BeginExchange(AActor* Defender, AActor* Attacker)
{
	if (CVarACCut.GetValueOnGameThread() == 0 || !CutCamera || !Defender || !Attacker)
	{
		return;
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
	if (bInCut)
	{
		TailLeft = FMath::Max(TailSeconds, 0.0f);
	}
}

void UACCombatSubsystem::CancelExchange()
{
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
			if (It->IsHidden() || It->ActorHasTag(TEXT("Cutaway")))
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
