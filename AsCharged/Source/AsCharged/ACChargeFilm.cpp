// The 141's own pictures (lane/charge, Nov 15, after his fifth play): his entrance into the hall, the fury (Q), and
// the cut from the last of them to the dream judge's gavel. Each is the default; each has a switch back to what was:
// ac.ChargeEntrance 0, ac.ChargeFury 0, ac.ChargeEndEdit 0.

#include "ACCharge.h"

#include "ACCombatSubsystem.h"
#include "ACCrowd.h"
#include "ACDirector.h"
#include "ACAnim.h"
#include "ACFighter.h"
#include "ACPlayer.h"
#include "ACPoses.h"
#include "ACSoundBank.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

static TAutoConsoleVariable<int32> CVarChargeEntrance(TEXT("ac.ChargeEntrance"), 1,
	TEXT("The 141 opens on the hall's doors kicked open and Clyde walking in out of the light (1), or on him already standing in the hall (0)."));
static TAutoConsoleVariable<int32> CVarChargeFury(TEXT("ac.ChargeFury"), 1,
	TEXT("Q in the 141: time stops, they are marked, he goes through them, his blade goes home and they fall at once (1); the quick run through eight (0)."));
static TAutoConsoleVariable<int32> CVarChargeFuryCount(TEXT("ac.ChargeFuryCount"), 10,
	TEXT("How many the fury takes at most."));
static TAutoConsoleVariable<int32> CVarChargeEndEdit(TEXT("ac.ChargeEndEdit"), 1,
	TEXT("After the last of the 141: he turns to the bench, the judge seen from where he stands, his blade going up under the bench, the gavel close (1); one shot of the judge (0)."));

namespace
{
	// The fury, in real seconds (time itself is stopped while it runs).
	const double FuryMarkFirst = 0.22;   // the stop, then the first mark
	const double FuryMarkEvery = 0.06;   // one mark after another
	const double FuryMarkHold = 0.18;    // all marked: a beat
	const double FuryStepEvery = 0.065;  // one cut after another
	const double FuryStill = 0.62;       // the last cut made: he stands, his blade goes home at FurySheath
	const double FurySheath = 0.34;
	const double FuryAfter = 0.6;        // the fall's flash and the bars going

	// The end, from the cut away from the last of them (seconds).
	const float EditLook = 1.0f;          // he turns to the bench
	const float EditJudge = 1.85f;        // the judge, from where he stands: the lens rushes in
	const float EditStrike = 1.35f;       // the gavel begins to rise (inside the judge's shot)
	const float EditHang = 0.50f;         // held high while he comes in under the bench
	const float EditUnder = 2.40f;        // him under the bench, the blade going up; then the gavel, close
	const float DreamUpTime = 0.58f;      // as ACCharge.cpp's dream blow
	const float DreamDownTime = 0.12f;

	// The entrance.
	const double DoorBang = 0.75;         // closed doors and the firm's talk, then the doors
	const double DoorSwing = 0.22;
	const double WalkFrom = 1.25;         // he stands in the light a moment, then walks
	const float DoorAlong = -296.0f;      // the hall's back wall is 300 behind his mark
	const float DoorHalf = 115.0f;
	const float DoorTall = 310.0f;

	float CVarOf(const TCHAR* Name, float Fallback)
	{
		const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name);
		return Var ? Var->GetFloat() : Fallback;
	}

	float FilmEase(float A) { A = FMath::Clamp(A, 0.0f, 1.0f); return 1.0f - (1.0f - A) * (1.0f - A) * (1.0f - A); }

	void Thick(TArray<FCanvasUVTri>& Into, const FVector2D& A, const FVector2D& B, float Wide, const FLinearColor& Col)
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
	}

	void Flush(UCanvas* Canvas, TArray<FCanvasUVTri>& Tris, ESimpleElementBlendMode Mode = SE_BLEND_Translucent)
	{
		if (Tris.Num() > 0)
		{
			FCanvasTriangleItem Item(Tris, GWhiteTexture);
			Item.BlendMode = Mode;
			Canvas->DrawItem(Item);
			Tris.Reset();
		}
	}

	void Fill(UCanvas* Canvas, float X, float Y, float W, float H, const FLinearColor& Col)
	{
		FCanvasTileItem Tile(FVector2D(X, Y), FVector2D(W, H), Col);
		Tile.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Tile);
	}
}

// ------------------------------------------------------------------------------------------------ the film's camera

void AACCharge::FilmCut(const FVector& From, const FVector& At, float Fov, int32 Shot)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}
	if (!FilmCam)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		FilmCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Params);
		if (!FilmCam)
		{
			return;
		}
		FilmCam->GetCameraComponent()->SetConstraintAspectRatio(false);
	}
	FilmCam->SetActorLocationAndRotation(From, (At - From).Rotation());
	FilmCam->GetCameraComponent()->SetFieldOfView(Fov);
	if (FilmShot != Shot || PC->GetViewTarget() != FilmCam)
	{
		FilmShot = Shot;
		PC->SetViewTarget(FilmCam);
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->SetGameCameraCutThisFrame();
		}
		Burst(Shot >= 100 ? TEXT("filmin") : TEXT("filmend"));
	}
	HideNearLens(From, At);
}

void AACCharge::HideNearLens(const FVector& Lens, const FVector& Subject)
{
	// Nothing stands between the film's lens and what it looks at (as his own camera's rule).
	for (const FMind& Mind : Minds)
	{
		AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.bReserve || Mind.bPutAway)
		{
			continue;
		}
		const FVector At = Body->GetActorLocation();
		const FVector Near = FMath::ClosestPointOnSegment(At, Lens, Subject);
		const bool bInWay = FVector::Dist2D(At, Lens) < 260.0f || (FVector::Dist(Near, At) < 55.0f && FVector::Dist2D(At, Subject) > 110.0f);
		Body->GetMesh()->SetVisibility(!bInWay, true);
	}
}

// ------------------------------------------------------------------------------------------------ his entrance

bool AACCharge::Enter(const UObject* WorldContext)
{
	AACCharge* Charge = Get(WorldContext);
	AACPlayer* Him = Charge ? Charge->Player.Get() : nullptr;
	if (!Charge || !Him || CVarChargeEntrance.GetValueOnGameThread() == 0)
	{
		return false;
	}
	Charge->EnterAt = FPlatformTime::Seconds();
	Charge->bEntranceTold = false;
	UWorld* World = Charge->GetWorld();
	if (UACCombatSubsystem* Walls = World->GetSubsystem<UACCombatSubsystem>())
	{
		Walls->RestoreWalls();   // the wide shot lifts the back wall out; the doors are in it
	}
	const FVector Wall = Charge->HallPoint(DoorAlong, 0.0f);
	const FVector Floor(Wall.X, Wall.Y, Charge->FloorZ);
	// The doorway's light: a white field on the back wall behind two dark leaves (in black and white, the brightest thing
	// in the hall), and a cone from it down the floor that throws his shadow ahead of him.
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Look/M_Glow.M_Glow"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UMaterialInterface* Dark = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Look/MI_Dark.MI_Dark"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const auto Block = [&](const FVector& At, const FVector& Size, UMaterialInterface* Look) -> AStaticMeshActor*
	{
		AStaticMeshActor* Made = World->SpawnActor<AStaticMeshActor>(At, Charge->Forward.Rotation(), Params);
		if (Made && Cube)
		{
			Made->SetMobility(EComponentMobility::Movable);
			Made->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Made->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Made->GetStaticMeshComponent()->SetCastShadow(false);
			if (Look)
			{
				Made->GetStaticMeshComponent()->SetMaterial(0, Look);
			}
			Made->SetActorScale3D(Size / 100.0f);
		}
		return Made;
	};
	if (!Charge->DoorGlow && Glow)
	{
		UMaterialInstanceDynamic* White = UMaterialInstanceDynamic::Create(Glow, Charge);
		White->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.97f, 0.92f));
		White->SetScalarParameterValue(TEXT("Power"), 60.0f);
		Charge->DoorGlow = Block(Floor + FVector(0, 0, DoorTall * 0.5f) - Charge->Forward * 3.0f, FVector(4.0f, DoorHalf * 2.0f, DoorTall), White);
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		TObjectPtr<AStaticMeshActor>& Leaf = Side == 0 ? Charge->DoorL : Charge->DoorR;
		if (!Leaf)
		{
			Leaf = Block(Floor, FVector(8.0f, DoorHalf, DoorTall), Dark);
		}
	}
	if (!Charge->DoorLight)
	{
		Charge->DoorLight = NewObject<USpotLightComponent>(Charge, TEXT("DoorLight"));
		Charge->DoorLight->SetMobility(EComponentMobility::Movable);
		Charge->DoorLight->SetupAttachment(Charge->GetRootComponent());
		Charge->DoorLight->SetUsingAbsoluteLocation(true);
		Charge->DoorLight->SetUsingAbsoluteRotation(true);
		Charge->DoorLight->RegisterComponent();
		Charge->DoorLight->SetIntensityUnits(ELightUnits::Candelas);
		Charge->DoorLight->SetIntensity(0.0f);
		Charge->DoorLight->SetLightColor(FLinearColor(1.0f, 0.96f, 0.9f));
		Charge->DoorLight->SetOuterConeAngle(34.0f);
		Charge->DoorLight->SetInnerConeAngle(18.0f);
		Charge->DoorLight->SetAttenuationRadius(3200.0f);
		Charge->DoorLight->SetCastShadows(true);
		Charge->DoorLight->SetVolumetricScatteringIntensity(1.5f);
	}
	Charge->DoorLight->SetWorldLocationAndRotation(Floor + Charge->Forward * 20.0f + FVector(0, 0, 250.0f), (Charge->Forward + FVector(0, 0, -0.22f)).Rotation());
	// He waits behind the closed doors (in the doorway, hidden until they open).
	Him->UnlockPose();
	Him->SetActorLocationAndRotation(FVector(Wall.X, Wall.Y, Him->GetActorLocation().Z) + Charge->Forward * 40.0f, Charge->Forward.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
	Him->SetActorHiddenInGame(true);
	if (AController* Hands = Him->GetController())
	{
		Hands->SetControlRotation(Charge->Forward.Rotation());
	}
	Charge->TickEntrance();
	return true;
}

bool AACCharge::TakeEntranceEnd(const UObject* WorldContext)
{
	AACCharge* Charge = Get(WorldContext);
	if (!Charge || Charge->bEntranceTold)
	{
		return false;
	}
	if (Charge->EnterAt >= 0.0 && !Charge->bEntered)
	{
		return false;   // still walking in
	}
	Charge->bEntranceTold = true;
	Charge->ToldAt = FPlatformTime::Seconds();
	if (Charge->DoorL) { Charge->DoorL->SetActorHiddenInGame(true); }   // the wide shot looks over the back wall: the doors are behind it
	if (Charge->DoorR) { Charge->DoorR->SetActorHiddenInGame(true); }
	if (Charge->DoorGlow) { Charge->DoorGlow->SetActorHiddenInGame(true); }
	return true;
}

void AACCharge::TickEntrance()
{
	AACPlayer* Him = Player.Get();
	if (EnterAt < 0.0 || !Him)
	{
		return;
	}
	const double Real = FPlatformTime::Seconds();
	const float T = static_cast<float>(Real - EnterAt);
	if (bEntered)
	{
		if (T - EnteredT > 0.5f && Him->GetMesh())
		{
			if (UACAnimInstance* Settled = Cast<UACAnimInstance>(Him->GetMesh()->GetAnimInstance()))
			{
				Settled->StrideBlend = 0.0f;   // the fight's own quick blend again
			}
		}
		// His play, Nov 15 evening: the entrance's "camera work needs improvement": three hard cuts in five seconds, and
		// his line said over a wide in which he was below the frame. Now the line is a slow push in from behind his right
		// shoulder that ends where his own camera sits, and blends into it (ACDirector: BlendBackSeconds).
		const AACDirector* Film = Cast<AACDirector>(Director.Get());
		if (bEntranceTold && Film && Film->OwnsCamera() && Real - ToldAt < 2.6)
		{
			const float P = FMath::SmoothStep(0.0f, 1.0f, static_cast<float>((Real - ToldAt) / 2.4));
			const FVector At = Him->GetActorLocation();
			FilmCut(At - Forward * FMath::Lerp(420.0f, 225.0f, P) + Right * FMath::Lerp(90.0f, 55.0f, P) + FVector(0, 0, FMath::Lerp(40.0f, 82.0f, P)),
				At + Forward * 300.0f + FVector(0, 0, 70.0f), FMath::Lerp(50.0f, 70.0f, P), 101);
		}
		// The doors stay open behind him (shown again after the wide shot), their light going down as the fight takes the hall.
		if (bEntranceTold && DoorL && DoorL->IsHidden() && Real - ToldAt > 2.6)
		{
			DoorL->SetActorHiddenInGame(false);
			if (DoorR) { DoorR->SetActorHiddenInGame(false); }
			if (DoorGlow) { DoorGlow->SetActorHiddenInGame(false); }
		}
		if (DoorLight)
		{
			const float Fade = FMath::Clamp(1.0f - (T - EnteredT) / 4.0f, 0.0f, 1.0f);
			DoorLight->SetIntensity(9000.0f * Fade * Fade);
			if (Fade <= 0.0f && (!DoorL || !DoorL->IsHidden()))
			{
				EnterAt = -1.0;
			}
		}
		return;
	}
	const FVector Wall = HallPoint(DoorAlong, 0.0f);
	const FVector Floor(Wall.X, Wall.Y, FloorZ);
	// the leaves: shut, then kicked open into the hall, each about its outer hinge
	const float Open = T < DoorBang ? 0.0f : FilmEase(static_cast<float>((T - DoorBang) / DoorSwing));
	const float Settle = FMath::Max(0.0f, T - static_cast<float>(DoorBang + DoorSwing));   // it bounces off its stop
	const float Swing = FMath::DegreesToRadians(84.0f * Open + (Open >= 1.0f ? 3.0f * FMath::Sin(Settle * 18.0f) * FMath::Exp(-Settle * 6.0f) : 0.0f));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		AStaticMeshActor* Leaf = Side == 0 ? DoorL.Get() : DoorR.Get();
		if (!Leaf)
		{
			continue;
		}
		const float Sign = Side == 0 ? 1.0f : -1.0f;
		const FVector Hinge = Floor + Right * Sign * DoorHalf + Forward * 4.0f + FVector(0, 0, DoorTall * 0.5f);
		// closed: the leaf lies along the wall from its hinge toward the middle; open: it stands out into the hall
		const FVector Along = (-Right * Sign) * FMath::Cos(Swing) + Forward * FMath::Sin(Swing);
		Leaf->SetActorLocationAndRotation(Hinge + Along * DoorHalf * 0.5f, FRotator(0.0f, (FVector::CrossProduct(FVector::UpVector, Along)).Rotation().Yaw, 0.0f));
	}
	if (DoorLight)
	{
		DoorLight->SetIntensity(T < DoorBang ? 0.0f : 9000.0f * FilmEase(static_cast<float>((T - DoorBang) / 0.12)));
	}
	if (T >= DoorBang && !bDoorBanged)
	{
		bDoorBanged = true;
		Him->SetActorHiddenInGame(false);
		UACSoundBank::Play(this, TEXT("door"), 1.0f, 0.62f, 0.0f);
		UACSoundBank::Play(this, TEXT("charge_boom"), 0.7f, 0.8f, 0.0f);
		UACSoundBank::Ambience(this, TEXT("charge_firm"), 0.22f, 0.6f);   // the talk falters
		DoorFlashAt = Real;
		Burst(TEXT("enter"));
	}
	// he stands in the light a moment, then walks in at his own pace, until he is on his mark
	const float Walked = AlongOf(Him->GetActorLocation());
	// (his play, Nov 15 evening: "you see him in combat stance, switch to a cool walk pose abruptly, walk in, and then
	// abruptly switch back to combat stance": the walk now comes in over 0.35 s as his pace rises, and settles out over
	// 0.4 s as he slows onto his mark)
	UACAnimInstance* Gait = Him->GetMesh() ? Cast<UACAnimInstance>(Him->GetMesh()->GetAnimInstance()) : nullptr;
	if (T >= WalkFrom && Walked < -30.0f && T < 6.0f)
	{
		if (AController* Hands = Him->GetController())
		{
			Hands->SetControlRotation(Forward.Rotation());
		}
		if (Gait) { Gait->StrideBlend = 0.35f; }
		const float Pace = FMath::Min(FMath::SmoothStep(0.0f, 0.35f, T - static_cast<float>(WalkFrom)), FMath::Clamp((-Walked - 30.0f) / 60.0f, 0.35f, 1.0f));
		Him->InputMove(FVector2D(0.0f, Pace));
	}
	else if (T >= WalkFrom)
	{
		bEntered = true;
		EnteredT = T;
		if (Gait) { Gait->StrideBlend = 0.4f; }
		Him->InputMove(FVector2D::ZeroVector);
	}
	// The film's picture: low in the hall facing the doors, drawing back as he comes (he keeps his size in it).
	const float Back = T < WalkFrom ? 0.0f : FMath::Clamp((T - static_cast<float>(WalkFrom)) / 1.7f, 0.0f, 1.0f);
	const FVector Lens = HallPoint(600.0f + 170.0f * Back, 85.0f) + FVector(0, 0, 22.0f);   // the door in its wall, his shadow on the floor
	const FVector Look = T < DoorBang ? Floor + FVector(0, 0, 150.0f) : Him->GetActorLocation() + FVector(0, 0, 40.0f);
	FilmCut(Lens, Look, 40.0f, 100);
}

// ------------------------------------------------------------------------------------------------ the fury

void AACCharge::DoFury()
{
	AACPlayer* Him = Player.Get();
	const double Real = FPlatformTime::Seconds();
	if (!Him || bSuper || FuryPhase != 0 || Move != EMove::None)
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
			&& FVector::Dist2D(Body->GetActorLocation(), Him->GetActorLocation()) < 1900.0f)
		{
			Left.Add(Index);
		}
	}
	if (Left.Num() == 0)
	{
		return;
	}
	// one to the next: always the nearest to where he will be
	FuryOrder.Reset();
	FVector From = Him->GetActorLocation();
	const int32 Most = FMath::Max(1, CVarChargeFuryCount.GetValueOnGameThread());
	while (Left.Num() > 0 && FuryOrder.Num() < Most)
	{
		int32 Best = 0;
		for (int32 Slot = 1; Slot < Left.Num(); ++Slot)
		{
			if (FVector::DistSquared2D(Minds[Left[Slot]].Body->GetActorLocation(), From) < FVector::DistSquared2D(Minds[Left[Best]].Body->GetActorLocation(), From))
			{
				Best = Slot;
			}
		}
		FuryOrder.Add(Left[Best]);
		From = Minds[Left[Best]].Body->GetActorLocation();
		Left.RemoveAtSwap(Best);
	}
	FuryMarkAt.Init(-1.0, FuryOrder.Num());
	FuryCutAt.Init(-1.0, FuryOrder.Num());
	FuryPath.Reset();
	FuryPath.Add(Him->GetActorLocation() + FVector(0, 0, 45.0f));
	FuryPhase = 1;
	FuryPhaseAt = Real;
	FuryNext = 0;
	bSuper = true;
	SuperAt = Real;
	SuperReadyAt = Real + CVarOf(TEXT("ac.ChargeSuperCooldown"), 15.0f);
	++Supers;
	Burst(TEXT("super"));
	// Time stops. Everything but him: his own clock is kept at a second a second (TickFury).
	if (UACCombatSubsystem* Slow = GetWorld()->GetSubsystem<UACCombatSubsystem>())
	{
		Slow->SlowBeat(0.3f, 0.05f);
	}
	UACSoundBank::Play(this, UACSoundBank::Exists(this, TEXT("charge_fury_in")) ? TEXT("charge_fury_in") : TEXT("charge_super"), 1.0f, 1.0f, 0.0f);
	SetMusic(0.06f, 0.12f);
	// He gathers: low, the blade drawn back (the heavy blow's wind-up, held).
	Him->LockPose(EACPose::E_HeavyWindup, true);
	Punch = FMath::Max(Punch, 14.0f);
}

void AACCharge::TickFury()
{
	AACPlayer* Him = Player.Get();
	const double Real = FPlatformTime::Seconds();
	if (FuryPhase == 0)
	{
		return;
	}
	if (!Him)
	{
		FuryPhase = 0;
		bSuper = false;
		return;
	}
	const double Since = Real - FuryPhaseAt;
	if (FuryPhase <= 3)
	{
		// The world held still; his own clock runs at a second a second.
		if (UACCombatSubsystem* Slow = GetWorld()->GetSubsystem<UACCombatSubsystem>())
		{
			Slow->SlowBeat(0.2f, 0.05f);
		}
		const float World = GetWorld()->GetWorldSettings() ? GetWorld()->GetWorldSettings()->TimeDilation : 1.0f;
		Him->CustomTimeDilation = 1.0f / FMath::Max(World, 0.05f);
		Punch = FMath::Max(Punch, FuryPhase == 1 ? 14.0f : 10.0f);
	}
	if (FuryPhase == 1)
	{
		// Each is marked in turn: a tick, a red mark round it, its eyes gone.
		while (FuryNext < FuryOrder.Num() && Since >= FuryMarkFirst + FuryMarkEvery * FuryNext)
		{
			const int32 Index = FuryOrder[FuryNext];
			FuryMarkAt[FuryNext] = Real;
			if (AACCrowd* Body = Minds[Index].Body.Get())
			{
				Body->CustomTimeDilation = 0.02f;
				Body->SetEyes(0.0f);
				Minds[Index].Eyes = 0.0f;
			}
			UACSoundBank::Play(this, UACSoundBank::Exists(this, TEXT("charge_fury_mark")) ? TEXT("charge_fury_mark") : TEXT("dry"), 0.75f, 0.92f + 0.045f * FuryNext, 0.0f);
			++FuryNext;
		}
		if (FuryNext >= FuryOrder.Num() && Since >= FuryMarkFirst + FuryMarkEvery * FuryOrder.Num() + FuryMarkHold)
		{
			FuryPhase = 2;
			FuryPhaseAt = Real;
			FuryNext = 0;
			Him->UnlockPose();
		}
		return;
	}
	if (FuryPhase == 2)
	{
		while (FuryNext < FuryOrder.Num() && Since >= FuryStepEvery * FuryNext)
		{
			const int32 Index = FuryOrder[FuryNext];
			FMind& Mind = Minds[Index];
			AACCrowd* Body = Mind.Body.Get();
			FuryCutAt[FuryNext] = Real;
			++FuryNext;
			if (!Body || Mind.State == EMind::Dead)
			{
				continue;
			}
			const FVector From = Him->GetActorLocation();
			FVector Dir = (Body->GetActorLocation() - From).GetSafeNormal2D();
			if (Dir.IsNearlyZero())
			{
				Dir = Him->GetActorForwardVector().GetSafeNormal2D();
			}
			// through him and out the other side
			FVector Land = ClampToHall(Body->GetActorLocation() + Dir * 110.0f);
			Land.Z = From.Z;
			Him->SetActorLocation(Land, false, nullptr, ETeleportType::TeleportPhysics);
			Him->SetActorRotation(FRotator(0.0f, Dir.Rotation().Yaw, 0.0f));
			FuryPath.Add(Body->GetActorLocation() + FVector(0, 0, 45.0f));
			FuryPath.Add(Land + FVector(0, 0, 45.0f));
			const bool bOdd = (FuryNext % 2) == 0;
			Him->PlayClip(bOdd ? TEXT("Atk_Sweep") : TEXT("Atk_Cut"), 0.02f, 0.12f, false, false, bOdd ? 0.52f : 0.36f);
			Mind.CutAt = Now() + 1000.0;   // held where the blade found him until the fall
			Mind.CutDir = Dir;
			Body->CustomTimeDilation = 0.0f;
			Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
			Bleed(Body->GetActorLocation() + FVector(0, 0, 45.0f), Dir + FVector(0, 0, 0.15f), 6, 260.0f);
			FSlash Slash;
			Slash.At = Body->GetActorLocation() + FVector(0, 0, 40.0f);
			Slash.Dir = Dir;
			Slash.When = Real;
			Slash.bSword = true;
			Slashes.Add(Slash);
			if (Slashes.Num() > 12) { Slashes.RemoveAt(0); }
			UACSoundBank::Play(this, UACSoundBank::Exists(this, TEXT("charge_slice")) ? TEXT("charge_slice") : TEXT("charge_swing"), 0.55f, 1.0f + 0.03f * FuryNext, 0.04f);
		}
		if (FuryNext >= FuryOrder.Num() && Since >= FuryStepEvery * FuryOrder.Num())
		{
			FuryPhase = 3;
			FuryPhaseAt = Real;
			// he stands out past the last of them, his back to them all, the blade out to the side: held
			Him->PlayClip(TEXT("Atk_Sweep"), 0.06f, 0.3f, true, false, 0.62f);
			bFurySheathed = false;
		}
		return;
	}
	if (FuryPhase == 3)
	{
		if (!bFurySheathed && Since >= FurySheath)
		{
			bFurySheathed = true;
			Spaced(TEXT("sheath"), 0.4);   // the held cuts falling do not play it again
			UACSoundBank::Play(this, UACSoundBank::Exists(this, TEXT("charge_sheath")) ? TEXT("charge_sheath") : TEXT("charge_sword_take"), 1.0f, 0.95f, 0.0f, Him->GetRootComponent());
			Him->StopClip(0.25f);
		}
		if (Since >= FuryStill)
		{
			// They all fall at once.
			FuryPhase = 4;
			FuryPhaseAt = Real;
			bSuper = false;
			Him->CustomTimeDilation = 1.0f;
			UACSoundBank::Play(this, UACSoundBank::Exists(this, TEXT("charge_fury_fall")) ? TEXT("charge_fury_fall") : TEXT("charge_boom"), 1.0f, 1.0f, 0.0f);
			SetMusic(MusicWant, 0.5f);
			for (int32 Slot = 0; Slot < FuryOrder.Num(); ++Slot)
			{
				const int32 Index = FuryOrder[Slot];
				if (!Minds.IsValidIndex(Index))
				{
					continue;
				}
				FMind& Mind = Minds[Index];
				AACCrowd* Body = Mind.Body.Get();
				if (!Body || Mind.State == EMind::Dead)
				{
					continue;
				}
				const FVector Chest = Body->GetActorLocation() + FVector(0, 0, 45.0f);
				const FVector Dir = Mind.CutDir;
				Mind.CutAt = -1.0;
				Body->CustomTimeDilation = 1.0f;
				Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
				Kill(Index, Dir, EKill::Rank);   // the heavy as well: nothing stands after this
				Bleed(Chest, Dir + FVector(0, 0, 0.45f), 26, 560.0f);
			}
			Punch = FMath::Max(Punch, 20.0f);
			Him->Kick(1.0f);
			Rage(1.0f, true);
		}
		return;
	}
	if (FuryPhase == 4 && Since >= FuryAfter)
	{
		FuryPhase = 0;
	}
}

void AACCharge::DrawFilm(UCanvas* Canvas, float S) const
{
	const double Real = FPlatformTime::Seconds();
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	if (Real - DoorFlashAt < 0.2)
	{
		Fill(Canvas, 0.0f, 0.0f, W, H, FLinearColor(1, 1, 1, 0.55f * (1.0f - static_cast<float>(Real - DoorFlashAt) / 0.2f)));   // the doors: light floods in
	}
	if (FuryPhase == 0)
	{
		return;
	}
	const float Since = static_cast<float>(Real - FuryPhaseAt);
	// The film's bars close in on the held moment, and open again as they fall.
	float Bars = 1.0f;
	if (FuryPhase == 1)
	{
		Bars = FilmEase(Since / 0.16f);
	}
	else if (FuryPhase == 4)
	{
		Bars = 1.0f - FilmEase((Since - 0.15f) / 0.35f);
	}
	if (Bars > 0.0f)
	{
		const float Tall = H * 0.13f * Bars;
		Fill(Canvas, 0.0f, 0.0f, W, Tall, FLinearColor(0, 0, 0, 1));
		Fill(Canvas, 0.0f, H - Tall, W, Tall, FLinearColor(0, 0, 0, 1));
	}
	// The stop: a white flash, and the hall pressed down under the marks.
	if (FuryPhase <= 3)
	{
		Fill(Canvas, 0.0f, 0.0f, W, H, FLinearColor(0, 0, 0, FuryPhase == 1 ? 0.3f * FilmEase(Since / 0.2f) : 0.3f));
	}
	if (FuryPhase == 1 && Since < 0.14f)
	{
		Fill(Canvas, 0.0f, 0.0f, W, H, FLinearColor(1, 1, 1, 0.85f * (1.0f - Since / 0.14f)));
	}
	TArray<FCanvasUVTri> Tris;
	// The marks: red corners round each, snapping in; struck through in white once he has cut it.
	if (FuryPhase <= 3)
	{
		const FLinearColor Red(0.9f, 0.04f, 0.03f, 0.95f);
		for (int32 Slot = 0; Slot < FuryOrder.Num(); ++Slot)
		{
			if (!FuryMarkAt.IsValidIndex(Slot) || FuryMarkAt[Slot] < 0.0 || !Minds.IsValidIndex(FuryOrder[Slot]))
			{
				continue;
			}
			const AACCrowd* Body = Minds[FuryOrder[Slot]].Body.Get();
			if (!Body)
			{
				continue;
			}
			const FVector Foot = Canvas->Project(Body->GetActorLocation() - FVector(0, 0, 88.0f));
			const FVector Top = Canvas->Project(Body->GetActorLocation() + FVector(0, 0, 92.0f));
			if (Foot.Z <= 0.0f || Top.Z <= 0.0f)
			{
				continue;
			}
			const float Age = static_cast<float>(Real - FuryMarkAt[Slot]);
			const float Snap = 1.0f + 0.7f * (1.0f - FilmEase(Age / 0.09f));
			const FVector2D Mid((Foot.X + Top.X) * 0.5f, (Foot.Y + Top.Y) * 0.5f);
			const float HalfH = FMath::Max(FMath::Abs(Foot.Y - Top.Y) * 0.56f, 14.0f * S) * Snap;
			const float HalfW = HalfH * 0.52f;
			const float Reach = HalfH * 0.32f;
			const float Wide = FMath::Clamp(HalfH * 0.045f, 1.6f * S, 4.0f * S);
			for (const float SX : { -1.0f, 1.0f })
			{
				for (const float SY : { -1.0f, 1.0f })
				{
					const FVector2D Corner = Mid + FVector2D(SX * HalfW, SY * HalfH);
					Thick(Tris, Corner, Corner - FVector2D(SX * Reach, 0.0f), Wide, Red);
					Thick(Tris, Corner, Corner - FVector2D(0.0f, SY * Reach), Wide, Red);
				}
			}
			if (FuryCutAt.IsValidIndex(Slot) && FuryCutAt[Slot] >= 0.0)
			{
				const float Cut = FilmEase(static_cast<float>(Real - FuryCutAt[Slot]) / 0.05f);
				const FVector2D A = Mid + FVector2D(-HalfW * 0.8f, HalfH * 0.35f);
				const FVector2D B = Mid + FVector2D(HalfW * 0.8f, -HalfH * 0.35f);
				Thick(Tris, A, FMath::Lerp(A, B, Cut), Wide * 1.6f, FLinearColor(1.0f, 1.0f, 1.0f, 0.95f));
			}
		}
	}
	// His way through them: one white stroke, held, flaring as they fall and gone after.
	if (FuryPath.Num() >= 2 && FuryPhase >= 2)
	{
		const float Alpha = FuryPhase == 4 ? FMath::Clamp(1.0f - (Since - 0.08f) / 0.4f, 0.0f, 1.0f) : 0.9f;
		const float Flare = FuryPhase == 4 ? 1.0f + 1.6f * FMath::Clamp(1.0f - Since / 0.2f, 0.0f, 1.0f) : 1.0f;
		const int32 Shown = FuryPhase == 2 ? FMath::Min(FuryPath.Num(), 1 + 2 * FuryNext) : FuryPath.Num();
		// a brush stroke, not a beam: full through each of them, drawn thin between, tapering at its two ends, over a soft
		// wide glow
		const auto WidthAt = [&](int32 Vertex)
		{
			const float Through = (Vertex % 2 == 1) ? 1.0f : 0.4f;   // odd points are where a body stood
			const float End = (Vertex == 0 || Vertex == Shown - 1) ? 0.15f : 1.0f;
			return 9.0f * S * Flare * Through * End;
		};
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			for (int32 Seg = 0; Seg + 1 < Shown; ++Seg)
			{
				const FVector P0 = Canvas->Project(FuryPath[Seg]);
				const FVector P1 = Canvas->Project(FuryPath[Seg + 1]);
				if (P0.Z <= 0.0f || P1.Z <= 0.0f)
				{
					continue;
				}
				const FVector2D A(P0.X, P0.Y), B(P1.X, P1.Y);
				const float WA = WidthAt(Seg) * (Pass == 0 ? 3.2f : 1.0f), WB = WidthAt(Seg + 1) * (Pass == 0 ? 3.2f : 1.0f);
				const FLinearColor Col(1.0f, 0.98f, 0.95f, Alpha * (Pass == 0 ? 0.16f : 1.0f));
				const FVector2D N = FVector2D(-(B - A).Y, (B - A).X).GetSafeNormal();
				FCanvasUVTri One;
				One.V0_Pos = A + N * WA * 0.5f; One.V1_Pos = A - N * WA * 0.5f; One.V2_Pos = B + N * WB * 0.5f;
				One.V0_Color = One.V1_Color = One.V2_Color = Col;
				FCanvasUVTri Two;
				Two.V0_Pos = A - N * WA * 0.5f; Two.V1_Pos = B - N * WB * 0.5f; Two.V2_Pos = B + N * WB * 0.5f;
				Two.V0_Color = Two.V1_Color = Two.V2_Color = Col;
				Tris.Add(One);
				Tris.Add(Two);
			}
			Flush(Canvas, Tris);
		}
	}
	Flush(Canvas, Tris);
	// They fall: one flash over everything.
	if (FuryPhase == 4 && Since < 0.22f)
	{
		Fill(Canvas, 0.0f, 0.0f, W, H, FLinearColor(1, 1, 1, 0.5f * (1.0f - Since / 0.22f)));
	}
}

// ------------------------------------------------------------------------------------------------ the end

bool AACCharge::EndEditOn()
{
	return CVarChargeEndEdit.GetValueOnGameThread() != 0;
}

float AACCharge::EndEdit(const UObject* WorldContext)
{
	AACCharge* Charge = Get(WorldContext);
	if (!Charge)
	{
		return 0.0f;
	}
	Charge->EditAt = FPlatformTime::Seconds();
	Charge->FilmShot = -1;
	Charge->DreamHangNow = EditHang;
	Charge->DreamStrikeAt = Charge->EditAt + EditStrike;   // the gavel rises inside the judge's shot
	Charge->bEditPlaced = false;
	Charge->bEditStepped = false;
	Charge->TickEdit();
	return EditStrike + DreamUpTime + EditHang + DreamDownTime;
}

void AACCharge::TickEdit()
{
	AACPlayer* Him = Player.Get();
	const AACDirector* Film = Cast<AACDirector>(Director.Get());
	if (EditAt < 0.0 || !Him || !Film)
	{
		return;
	}
	if (Film->GetBeat() != EACBeat::Rampage)
	{
		EditAt = -1.0;   // the film has gone on to the court
		return;
	}
	const AACFighter* Bench = DreamJudge.Get();
	if (!Bench)
	{
		return;
	}
	const float T = static_cast<float>(FPlatformTime::Seconds() - EditAt);
	const FVector JudgeAt = Bench->GetActorLocation();
	const FVector JAhead = Bench->GetActorForwardVector().GetSafeNormal2D();   // from the bench toward the hall
	const FVector JRight = FVector::CrossProduct(FVector::UpVector, JAhead);
	const FVector JudgeHead = JudgeAt + FVector(0, 0, 38.0f);
	if (T < EditLook)
	{
		// 1. He turns to the bench: close on him, low, from between him and it (he looks past the lens).
		if (FilmShot != 1)
		{
			const FVector To = (JudgeAt - Him->GetActorLocation()).GetSafeNormal2D();
			Him->SetActorRotation(FRotator(0.0f, To.Rotation().Yaw, 0.0f));
			Him->StopClip(0.2f);
			if (Arm == EArm::SawnOff)
			{
				PutDown();   // the sawn-off's raised carry put its barrel through his head in this close shot
			}
			if (Him->GetHeldRight() == EACHeld::Pistol && Arm == EArm::Pistol)
			{
				Him->Hold(EACHeld::KnifeForward, EACHeld::None);   // the pistol goes away; the knife is what he takes to the bench
			}
			EditFrom = Him->GetActorLocation();
		}
		const FVector Facing = (JudgeAt - EditFrom).GetSafeNormal2D();
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Facing);
		const float Push = FilmEase(T / EditLook);
		const FVector Lens = EditFrom + Facing * (175.0f - 25.0f * Push) + Side * 62.0f + FVector(0, 0, 18.0f);
		FilmCut(Lens, EditFrom + FVector(0, 0, 62.0f), 36.0f, 1);
		return;
	}
	if (T < EditJudge)
	{
		// 2. The judge, from where he stands: the lens rushes in on him over the dead (the gavel begins to rise).
		const FVector Eye = EditFrom + FVector(0, 0, 70.0f) + (JudgeAt - EditFrom).GetSafeNormal2D() * 30.0f;
		const float Far = FVector::Dist(Eye, JudgeHead);
		const float Tight = FMath::RadiansToDegrees(2.0f * FMath::Atan(170.0f / FMath::Max(Far, 200.0f)));
		const float Wide = FMath::Min(Tight * 3.2f, 55.0f);
		const float Rush = FilmEase((T - EditLook) / 0.28f);
		FilmCut(Eye, JudgeHead, FMath::Lerp(Wide, Tight, Rush) * (1.0f - 0.05f * (T - EditLook)), 2);
		return;
	}
	if (!bEditPlaced)
	{
		// He is under the bench: the dead who fell near it are taken out of the shot (a pair of legs stood over it).
		bEditPlaced = true;
		const FVector Mark = JudgeAt + JAhead * 175.0f;
		Him->SetActorLocationAndRotation(FVector(Mark.X, Mark.Y, Him->GetActorLocation().Z), FRotator(0.0f, (-JAhead).Rotation().Yaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
		Him->Hold(Him->GetHeldRight() == EACHeld::Sword ? EACHeld::Sword : EACHeld::KnifeForward, EACHeld::None);
		const float Lands = EditStrike + DreamUpTime + EditHang + DreamDownTime;
		Him->PlayBlow(TEXT("Atk_Cut"), 0.52f, Lands - T + 0.14f);
		for (const FMind& Mind : Minds)
		{
			AACCrowd* Body = Mind.Body.Get();
			if (Body && !Mind.bReserve && FVector::Dist2D(Body->GetActorLocation(), JudgeAt) < 650.0f)
			{
				Body->SetActorHiddenInGame(true);
			}
		}
	}
	if (T < EditUnder)
	{
		// 3. Him under the bench, from low behind his shoulder: his blade going up, the gavel held high over him.
		const FVector P = Him->GetActorLocation();
		const float Push = (T - EditJudge) / (EditUnder - EditJudge);
		// all of him from the waist, and the judge over the bench: a wide lens, aimed a little up between the two
		const FVector Lens = P + JAhead * (330.0f - 40.0f * Push) + JRight * 150.0f + FVector(0, 0, 55.0f);
		const FVector Look = Lens - JAhead * 400.0f - JRight * 120.0f + FVector(0, 0, 30.0f);
		FilmCut(Lens, Look, 66.0f, 3);
		return;
	}
	// 4. The gavel, close, as the court's own shot of it (AACDirector::CloseOnGavel): it falls into the frame, and on the
	// blow the film cuts to the real one, framed the same.
	const AActor* Block = DreamBlock.Get();
	if (!Block)
	{
		return;
	}
	if (!bEditStepped)
	{
		bEditStepped = true;
		Him->AddActorWorldOffset(JAhead * 70.0f);   // a step back from the bench: his raised blade stood in the lens this close
	}
	const FVector BlockTop = Block->GetActorLocation() + FVector(0, 0, 1.5f);
	const FVector Lens = BlockTop + JAhead * 110.0f - JRight * 50.0f + FVector(0, 0, 32.0f);
	FilmCut(Lens, BlockTop + FVector(0, 0, 22.0f) - JAhead * 8.0f, 36.0f, 4);
}
