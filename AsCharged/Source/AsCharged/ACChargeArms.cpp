// The last charge's arsenal (lane/charge, Nov 14, his words: "shoot with a shotgun maybe, pull out a katana, slice some
// dudes ... throw his sword into a couple people, make a skewer"). The firm came armed; he takes what they carried.
//   a sawn-off   two shells, a short cone that throws a handful back; empty, the gun itself is thrown
//   a sword      a longer step that cleaves everyone along it; thrown (F), it carries a line of them to the wall
// He starts as in every fight, the knife and the pistol; nothing here is his until he takes it off the dead.
#include "ACCharge.h"

#include "ACCombatSubsystem.h"
#include "ACCrowd.h"
#include "ACDirector.h"
#include "ACPlayer.h"
#include "ACSoundBank.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarChargeArms(TEXT("ac.ChargeArms"), 1,
	TEXT("1: the firm carries swords and sawn-offs, and he takes them off the dead (F throws). 0: knives and pistols only."));
static TAutoConsoleVariable<float> CVarChargeSwordReach(TEXT("ac.ChargeSwordReach"), 900.0f,
	TEXT("How far the step reaches with a sword in his hand, cm; it cuts everyone along it."));
static TAutoConsoleVariable<float> CVarChargeCleave(TEXT("ac.ChargeCleave"), 170.0f,
	TEXT("How wide the sword's step cuts either side of its line, cm."));
static TAutoConsoleVariable<float> CVarChargeBlastRange(TEXT("ac.ChargeBlastRange"), 950.0f,
	TEXT("How far the sawn-off reaches, cm."));
static TAutoConsoleVariable<float> CVarChargeBlastCone(TEXT("ac.ChargeBlastCone"), 30.0f,
	TEXT("Half the sawn-off's spread, degrees."));
static TAutoConsoleVariable<float> CVarChargeThrowSpeed(TEXT("ac.ChargeThrowSpeed"), 4200.0f,
	TEXT("How fast a thrown sword flies, cm a second."));
static TAutoConsoleVariable<int32> CVarChargeStartArm(TEXT("ac.ChargeStartArm"), 0,
	TEXT("Start the charge holding one of their weapons: 0 his own knife and pistol, 1 a sword, 2 a sawn-off (to try each at once)."));
static TAutoConsoleVariable<float> CVarChargePunch(TEXT("ac.ChargePunch"), 1.0f,
	TEXT("The lens kicking wide on a kill, as a multiple (0: off)."));

namespace
{
	float CVarF(const TCHAR* Name, float Fallback)
	{
		const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name);
		return Var ? Var->GetFloat() : Fallback;
	}
}

bool AACCharge::Throw(const UObject* WorldContext)
{
	AACCharge* Charge = Get(WorldContext);
	if (!Charge)
	{
		return false;
	}
	if (!Charge->bDone && Charge->DoneAt < 0.0)
	{
		Charge->DoThrow();
	}
	return true;
}

AACCharge::ERole AACCharge::PickRole(float Depth) const
{
	// The hall gets harder the deeper in they stand (Depth 0 at his door, 1 at the bench): knives and pistols near
	// him, a sword or two among them so the first is his early; the sawn-offs and the heavies further in. (By the kill
	// count it was, until all 114 stood in the hall from the start and none of them qualified.)
	const float Roll = FMath::FRand();
	if (CVarChargeArms.GetValueOnGameThread() == 0)
	{
		return Roll < 0.55f ? ERole::Gun : ERole::Knife;
	}
	const float Shotguns = Depth < 0.2f ? 0.0f : (Depth < 0.55f ? 0.12f : 0.18f);
	const float Heavies = Depth < 0.25f ? 0.0f : 0.07f;
	const float Swords = 0.14f;
	if (Roll > 1.0f - Heavies) { return ERole::Heavy; }   // the big ones: two cuts each
	if (Roll < Shotguns) { return ERole::Shotgun; }
	if (Roll < Shotguns + Swords) { return ERole::Sword; }
	return Roll < Shotguns + Swords + 0.45f ? ERole::Gun : ERole::Knife;
}

UStaticMesh* AACCharge::MeshOf(EArm Kind) const
{
	return Kind == EArm::Sword ? SwordMesh.Get() : (Kind == EArm::SawnOff ? SawnOffMesh.Get() : nullptr);
}

void AACCharge::ShowTip(const TCHAR* Words, float Seconds)
{
	if (AACDirector* Film = Cast<AACDirector>(Director.Get()))
	{
		Film->Tip = Words;
		TipUntil = FPlatformTime::Seconds() + Seconds;
	}
}

void AACCharge::TakeUp(EArm Kind)
{
	AACPlayer* Him = Player.Get();
	if (!Him || Kind == EArm::Pistol)
	{
		return;
	}
	Arm = Kind;
	ArmAt = FPlatformTime::Seconds();
	Burst(Kind == EArm::Sword ? TEXT("takesword") : TEXT("takegun"));
	if (Kind == EArm::Sword)
	{
		Him->Hold(EACHeld::Sword, EACHeld::None);   // the katana alone (his play: the knife hung in the other hand, doing nothing)
		if (SwordMesh)
		{
			Him->RightItem->SetStaticMesh(SwordMesh);
		}
		UACSoundBank::Play(this, TEXT("charge_sword_take"), 0.85f, 1.0f, 0.04f);
		if (!bTaughtSword)
		{
			bTaughtSword = true;
			ShowTip(TEXT("F  throws it."), 3.5f);
		}
	}
	else
	{
		Him->Hold(EACHeld::Pistol, EACHeld::None);   // the sawn-off alone
		if (SawnOffMesh)
		{
			Him->RightItem->SetStaticMesh(SawnOffMesh);
		}
		Shells = 2;
		UACSoundBank::Play(this, TEXT("charge_sawnoff_take"), 0.85f, 1.0f, 0.04f);
		if (!bTaughtSawnOff)
		{
			bTaughtSawnOff = true;
			ShowTip(TEXT("Two shells. Then throw it."), 3.5f);
		}
	}
	// A sawn-off is carried raised, pointing where he looks (held: the aim comes back after each kick); a sword hangs.
	// A sawn-off is carried raised (his Aim pose, ACPlayer::bCarryAim, set each tick while he holds it).
}

void AACCharge::PutDown()
{
	// Back to his own pistol (the right hand is empty for an instant, as it would be).
	Arm = EArm::Pistol;
	Shells = 0;
	ReAimAt = 0.0;
	if (AACPlayer* Him = Player.Get())
	{
		Him->StopClip(0.2f);   // the held aim lets go
		Him->Hold(EACHeld::None, EACHeld::Knife);
		Him->Hold(EACHeld::KnifeForward, EACHeld::None);   // his knife back in his cutting hand
	}
}

void AACCharge::DropPickup(EArm Kind, const FVector& At)
{
	UStaticMesh* Mesh = MeshOf(Kind);
	if (!Mesh)
	{
		return;
	}
	if (Pickups.Num() >= 6)
	{
		// The oldest on the floor goes (a hall knee-deep in swords helps nobody find one).
		if (UStaticMeshComponent* Old = Pickups[0].Mesh.Get()) { Old->DestroyComponent(); }
		if (UPointLightComponent* Old = Pickups[0].Glint.Get()) { Old->DestroyComponent(); }
		Pickups.RemoveAt(0);
	}
	FPickup Pick;
	Pick.Kind = Kind;
	Pick.At = Now();
	UStaticMeshComponent* Item = NewObject<UStaticMeshComponent>(this);
	Item->SetMobility(EComponentMobility::Movable);
	Item->SetupAttachment(GetRootComponent());
	Item->SetUsingAbsoluteLocation(true);
	Item->SetUsingAbsoluteRotation(true);
	Item->SetStaticMesh(Mesh);
	Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Item->SetCastShadow(false);
	Item->RegisterComponent();
	// Lying on its side on the floor, at a random turn. The sword's blade runs along +X; the gun's barrels along +Z.
	const float Yaw = FMath::FRandRange(0.0f, 360.0f);
	const FRotator Lie = Kind == EArm::Sword ? FRotator(0.0f, Yaw, 90.0f) : FRotator(90.0f, Yaw, 0.0f);
	Item->SetWorldLocationAndRotation(FVector(At.X, At.Y, FloorZ + 4.0f), Lie);
	Pick.Mesh = Item;
	// A glint, so it reads in the dark from across the hall.
	UPointLightComponent* Glint = NewObject<UPointLightComponent>(this);
	Glint->SetMobility(EComponentMobility::Movable);
	Glint->SetupAttachment(GetRootComponent());
	Glint->SetUsingAbsoluteLocation(true);
	Glint->RegisterComponent();
	Glint->SetIntensityUnits(ELightUnits::Candelas);
	Glint->SetIntensity(110.0f);
	Glint->SetAttenuationRadius(110.0f);
	Glint->SetLightColor(FLinearColor(1.0f, 0.86f, 0.62f));
	Glint->SetCastShadows(false);
	Glint->SetWorldLocation(FVector(At.X, At.Y, FloorZ + 30.0f));
	Pick.Glint = Glint;
	Pickups.Add(Pick);
}

void AACCharge::Recoil(const FVector& Back, float Distance)
{
	AACPlayer* Him = Player.Get();
	if (!Him || Move != EMove::None)
	{
		return;
	}
	Move = EMove::Recoil;
	MoveAt = Now();
	MoveTime = 0.16f;
	MoveFrom = Him->GetActorLocation();
	MoveTo = ClampToHall(MoveFrom + Back.GetSafeNormal2D() * Distance);
	MoveTo.Z = MoveFrom.Z;
	MoveVictims.Reset();
}

void AACCharge::Blast()
{
	// The gun comes up first and fires a few frames later, the arm out: fired at once it left from his hip.
	AACPlayer* Him = Player.Get();
	if (!Him || BlastAt > 0.0)
	{
		return;
	}
	Him->bCarryAim = true;
	// Snapped up (a blend of 0 is a cut; every other blend in has a 0.16 s floor, and the shot left a low arm)
	Him->PlayClip(TEXT("Pistol_Fire"), 0.0f, 0.25f, false, true, 0.1f);
	BlastAt = FPlatformTime::Seconds() + 0.04;
}

void AACCharge::FireBlast()
{
	AACPlayer* Him = Player.Get();
	if (!Him || !Him->GetController() || Shells <= 0)
	{
		return;
	}
	--Shells;
	Burst(TEXT("blast"));

	FVector Eye;
	FRotator View;
	Him->GetController()->GetPlayerViewPoint(Eye, View);
	const FVector Aim = FRotator(0.0f, View.Yaw, 0.0f).Vector();
	Him->SetActorRotation(FRotator(0.0f, View.Yaw, 0.0f));
	// The muzzle itself: the arm has been up for a few frames by now (snapped up when the button went down).
	const FVector From = Him->RightItemPoint(4.9f, 31.0f);
	const float Range = CVarChargeBlastRange.GetValueOnGameThread();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(CVarChargeBlastCone.GetValueOnGameThread()));

	// Everyone in the cone, nearest first, up to five: thrown back off their feet.
	TArray<TPair<float, int32>> Hit;
	for (int32 Index = 0; Index < Minds.Num(); ++Index)
	{
		const FMind& Mind = Minds[Index];
		const AACCrowd* Body = Mind.Body.Get();
		if (!Body || Mind.bReserve || Mind.State == EMind::Dead || (Mind.Role == ERole::Door && Count < AACDirector::CountFour - 1))
		{
			continue;
		}
		const FVector To = Body->GetActorLocation() - Him->GetActorLocation();
		const float Dist = To.Size2D();
		if (Dist <= Range && FVector::DotProduct(To.GetSafeNormal2D(), Aim) >= MinDot)
		{
			Hit.Add({ Dist, Index });
		}
	}
	Hit.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
	// The dead in the cone go too: the floor in front of him is swept.
	NudgeDead(Him->GetActorLocation() + Aim * Range * 0.45f, Range * 0.55f, Aim, 650.0f);
	UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>();
	if (Combat)
	{
		// The spread, as six lines out of the barrels.
		for (int32 Pellet = 0; Pellet < 6; ++Pellet)
		{
			const FRotator Spread(FMath::FRandRange(-3.0f, 3.0f), FMath::FRandRange(-1.0f, 1.0f) * CVarChargeBlastCone.GetValueOnGameThread() * 0.8f, 0.0f);
			Combat->Tracer(From, From + (FRotator(View.Pitch * 0.3f, View.Yaw, 0.0f) + Spread).Vector() * FMath::Min(Range, 900.0f));
		}
	}
	if (Combat)
	{
		Combat->Sparks(From, Aim, 28, 1500.0f);   // the spread, seen: a cone of burning shot out of the barrels
	}
	for (int32 Slot = 0; Slot < FMath::Min(Hit.Num(), 5); ++Slot)
	{
		const AACCrowd* Body = Minds[Hit[Slot].Value].Body.Get();
		const FVector Along = Body ? (Body->GetActorLocation() - Him->GetActorLocation()).GetSafeNormal2D() : Aim;
		Kill(Hit[Slot].Value, Along, EKill::Blast);
	}
	Him->PlayClip(TEXT("Pistol_Fire"), 0.0f, 0.25f, false, true, 0.05f);   // a cut to the shot: the arm is out
	Him->KickRecoil(2.5f);
	Him->Kick(2.2f);
	Rage(0.6f, false);
	Punch = FMath::Max(Punch, 9.0f * CVarChargePunch.GetValueOnGameThread());
	if (!UACSoundBank::Exists(this, TEXT("charge_sawnoff")))
	{
		UACSoundBank::Play(this, TEXT("pistol"), 0.75f, 0.62f, 0.03f);
	}
	UACSoundBank::Play(this, TEXT("charge_sawnoff"), 0.8f, 1.0f, 0.04f);
	if (Combat)
	{
		Combat->Hitstop(0.06f);
	}
	Recoil(-Aim, 70.0f);
	Alert(Him->GetActorLocation(), 2200.0f, 0.15f);
}

void AACCharge::DoThrow()
{
	AACPlayer* Him = Player.Get();
	if (!Him || Arm == EArm::Pistol)
	{
		return;
	}
	if (Move != EMove::None)
	{
		bThrowBuffered = true;   // mid-step: thrown as he comes out of it (a key is never dead)
		return;
	}
	bThrowBuffered = false;
	UStaticMesh* Mesh = MeshOf(Arm);
	Burst(Arm == EArm::Sword ? TEXT("throwsword") : TEXT("throwgun"));
	FVector Eye;
	FRotator View;
	if (Him->GetController())
	{
		Him->GetController()->GetPlayerViewPoint(Eye, View);
	}
	FVector Dir = FRotator(0.0f, View.Yaw, 0.0f).Vector();
	// A little help: toward the figure nearest the middle of the picture, if there is one near it.
	const int32 Aimed = FindShotTarget(10.0f);
	if (const AACCrowd* Body = Minds.IsValidIndex(Aimed) ? Minds[Aimed].Body.Get() : nullptr)
	{
		Dir = (Body->GetActorLocation() - Him->GetActorLocation()).GetSafeNormal2D();
	}
	Him->SetActorRotation(FRotator(0.0f, Dir.Rotation().Yaw, 0.0f));
	Him->PlayBlow(TEXT("Atk_Heavy"), 0.98f, 0.1f);
	Rage(1.0f, Arm == EArm::Sword);
	UACSoundBank::Play(this, TEXT("swing"), 0.7f, 0.7f, 0.03f);
	Punch = FMath::Max(Punch, 6.0f);
	Him->Kick(0.5f);

	FThrown Flight;
	Flight.Kind = Arm;
	Flight.Dir = Dir;
	Flight.Left = Arm == EArm::Sword ? 3200.0f : 1400.0f;
	Flight.Target = Arm == EArm::SawnOff ? (Aimed >= 0 ? Aimed : FindStepTarget(1400.0f, 40.0f)) : -1;
	if (Mesh)
	{
		UStaticMeshComponent* Item = NewObject<UStaticMeshComponent>(this);
		Item->SetMobility(EComponentMobility::Movable);
		Item->SetupAttachment(GetRootComponent());
		Item->SetUsingAbsoluteLocation(true);
		Item->SetUsingAbsoluteRotation(true);
		Item->SetUsingAbsoluteScale(true);
		Item->SetStaticMesh(Mesh);
		Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Item->RegisterComponent();
		const FVector Start = Him->GetActorLocation() + FVector(0.0f, 0.0f, 55.0f) + Dir * 60.0f;
		// The sword point first (its blade runs along +X); the gun tumbling.
		Item->SetWorldLocationAndRotation(Start, Arm == EArm::Sword ? Dir.Rotation() : FRotator(0.0f, Dir.Rotation().Yaw, 0.0f));
		Flight.Mesh = Item;
		Flight.Trail.Add(Start);
		// his play: the throw's sound "needs to be much better": the blade whirring away, from the blade
		UACSoundBank::Play(this, UACSoundBank::Exists(this, TEXT("charge_throw")) ? TEXT("charge_throw") : TEXT("swing"), 0.9f, 1.0f, 0.04f, Item);
	}
	Throws.Add(Flight);
	PutDown();
	Alert(Him->GetActorLocation(), 900.0f, 0.2f);
}

void AACCharge::TickArms(float DeltaSeconds)
{
	AACPlayer* Him = Player.Get();
	if (!Him)
	{
		return;
	}
	const double T = Now();
	if (TipUntil > 0.0 && FPlatformTime::Seconds() > TipUntil)
	{
		TipUntil = 0.0;
		if (AACDirector* Film = Cast<AACDirector>(Director.Get()))
		{
			Film->Tip.Reset();
		}
	}

	if (BlastAt > 0.0 && FPlatformTime::Seconds() >= BlastAt)
	{
		BlastAt = 0.0;
		FireBlast();
	}
	// He takes what he walks over, if his right hand has only its pistol.
	for (int32 Index = Pickups.Num() - 1; Index >= 0; --Index)
	{
		FPickup& Pick = Pickups[Index];
		UStaticMeshComponent* Item = Pick.Mesh.Get();
		if (!Item)
		{
			Pickups.RemoveAt(Index);
			continue;
		}
		if (UPointLightComponent* Glint = Pick.Glint.Get())
		{
			const float Want = FMath::RoundToFloat((85.0f + 45.0f * FMath::Sin(FPlatformTime::Seconds() * 4.0 + Index)) / 15.0f) * 15.0f;   // it catches the light (in steps)
			if (!FMath::IsNearlyEqual(Glint->Intensity, Want))
			{
				Glint->SetIntensity(Want);
			}
		}
		if (Arm == EArm::Pistol && Move == EMove::None && FVector::Dist2D(Item->GetComponentLocation(), Him->GetActorLocation()) < 125.0f)
		{
			TakeUp(Pick.Kind);
			Item->DestroyComponent();
			if (UPointLightComponent* Glint = Pick.Glint.Get()) { Glint->DestroyComponent(); }
			Pickups.RemoveAt(Index);
		}
	}

	// Thrown things.
	for (int32 Index = Throws.Num() - 1; Index >= 0; --Index)
	{
		FThrown& Flight = Throws[Index];
		UStaticMeshComponent* Item = Flight.Mesh.Get();
		if (!Item)
		{
			Throws.RemoveAt(Index);
			continue;
		}
		if (!Flight.bFlying)
		{
			// Stuck: the carried slide down off the blade after a moment, and the sword is his again where it stands.
			if (Flight.StuckAt >= 0.0 && T - Flight.StuckAt > 0.45)
			{
				for (const int32 Carried : Flight.Carried)
				{
					if (AACCrowd* Body = Minds.IsValidIndex(Carried) ? Minds[Carried].Body.Get() : nullptr)
					{
						Body->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
					}
				}
				Flight.Carried.Reset();
				Flight.StuckAt = -1.0;
				if (Flight.Kind == EArm::Sword)
				{
					const FVector Where = Item->GetComponentLocation();
					Item->DestroyComponent();
					DropPickup(EArm::Sword, Where - Flight.Dir * 60.0f);
				}
				else
				{
					Item->DestroyComponent();
				}
				Throws.RemoveAt(Index);
			}
			continue;
		}
		const float Step = CVarChargeThrowSpeed.GetValueOnGameThread() * (Flight.Kind == EArm::Sword ? 1.0f : 0.7f) * DeltaSeconds;
		const FVector From = Item->GetComponentLocation();
		FVector To = From + Flight.Dir * Step;
		if (Flight.Kind == EArm::Sword)
		{
			Item->AddLocalRotation(FRotator(0.0f, 0.0f, 1440.0f * DeltaSeconds));   // spinning about its own length as it goes
			// The streak was nine steps long, red edged: a laser (the guns' red lines were cut for the same read). Now a
			// short white tail, and every few hundredths a ring of torn air left where it passed, widening and fading.
			Flight.Trail.Add(To);
			if (Flight.Trail.Num() > 4)
			{
				Flight.Trail.RemoveAt(0);
			}
			const double Real = GetWorld()->GetTimeSeconds();   // the world's clock: the rings hold still in a hitstop, as the blade does
			if (Real - Flight.WakeAt > 0.04)
			{
				Flight.WakeAt = Real;
				Flight.Wake.Add(FVector4(To.X, To.Y, To.Z, Real));
			}
			Flight.Wake.RemoveAll([Real](const FVector4& Ring) { return Real - Ring.W > 0.3; });
		}
		if (Flight.Kind == EArm::SawnOff)
		{
			// The empty gun, end over end, at one of them.
			Item->AddWorldRotation(FRotator(-900.0f * DeltaSeconds, 0.0f, 0.0f));
			const AACCrowd* Body = Minds.IsValidIndex(Flight.Target) ? Minds[Flight.Target].Body.Get() : nullptr;
			if (Body && Minds[Flight.Target].State != EMind::Dead)
			{
				const FVector Head = Body->GetActorLocation() + FVector(0.0f, 0.0f, 55.0f);
				Flight.Dir = (Head - From).GetSafeNormal();
				To = From + Flight.Dir * Step;
				if (FVector::Dist(To, Head) < 70.0f)
				{
					Kill(Flight.Target, Flight.Dir.GetSafeNormal2D(), EKill::Thrown);
					UACSoundBank::Play(this, TEXT("charge_clonk"), 0.7f, 1.0f, 0.05f);
					Item->DestroyComponent();
					Throws.RemoveAt(Index);
					continue;
				}
			}
		}
		// The sword takes everyone on its line with it.
		if (Flight.Kind == EArm::Sword)
		{
			for (int32 Other = 0; Other < Minds.Num(); ++Other)
			{
				FMind& Mind = Minds[Other];
				AACCrowd* Body = Mind.Body.Get();
				if (!Body || Mind.bReserve || Mind.State == EMind::Dead || (Mind.Role == ERole::Door && Count < AACDirector::CountFour - 1))
				{
					continue;
				}
				const FVector Chest = Body->GetActorLocation() + FVector(0.0f, 0.0f, 40.0f);
				const FVector Closest = FMath::ClosestPointOnSegment(Chest, From, To);
				if (FVector::Dist2D(Closest, Chest) < 80.0f)
				{
					Kill(Other, Flight.Dir, EKill::Skewer);
					Mind.Slide = FVector::ZeroVector;
					Mind.bCarried = true;
					Body->AttachToComponent(Item, FAttachmentTransformRules::KeepWorldTransform);
					Flight.Carried.Add(Other);
					if (Flight.Carried.Num() == 1)
					{
						if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
						{
							Combat->SlowBeat(0.4f, 0.3f);
						}
					}
					UACSoundBank::Play(this, TEXT("charge_skewer"), 0.6f, 1.0f + 0.06f * Flight.Carried.Num(), 0.03f);
					// each one taken: a burst, a catch in time, the lens kicked
					Bleed(Chest, Flight.Dir + FVector(0, 0, 0.2f), 24, 520.0f);
					if (UACCombatSubsystem* Catch = GetWorld()->GetSubsystem<UACCombatSubsystem>())
					{
						Catch->Hitstop(0.05f);
					}
					Punch = FMath::Max(Punch, 6.0f);
				}
			}
		}
		// The first wall, pillar or the bench stops it.
		FHitResult Wall;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(ACChargeThrow), false, this);
		Query.AddIgnoredActor(Him);
		for (const FMind& Mind : Minds)
		{
			if (const AACCrowd* Body = Mind.Body.Get()) { Query.AddIgnoredActor(Body); }
		}
		const bool bWall = GetWorld()->LineTraceSingleByObjectType(Wall, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), Query);
		Flight.Left -= Step;
		if (bWall || Flight.Left <= 0.0f)
		{
			Item->SetWorldLocation(bWall ? Wall.ImpactPoint - Flight.Dir * 25.0f : To);
			Flight.bFlying = false;
			Flight.StuckAt = T;
			UACSoundBank::Play(this, Flight.Kind == EArm::Sword ? TEXT("charge_thunk") : TEXT("charge_clonk"), 0.9f, 1.0f, 0.05f);
			if (UACCombatSubsystem* Combat = GetWorld()->GetSubsystem<UACCombatSubsystem>())
			{
				// it lands: a spray of sparks off the stone, a second up, the lens kicked, a beat held
				Combat->Sparks(Item->GetComponentLocation(), -Flight.Dir, 34, 620.0f);
				Combat->Sparks(Item->GetComponentLocation(), FVector(0, 0, 1.0f) - Flight.Dir * 0.3f, 14, 420.0f);
				if (Flight.Kind == EArm::Sword)
				{
					Combat->Hitstop(0.06f);
					UACSoundBank::Play(this, TEXT("charge_boom"), 0.35f, 1.3f, 0.03f);
				}
			}
			Punch = FMath::Max(Punch, Flight.Kind == EArm::Sword ? 9.0f : 4.0f);
			Flight.Trail.Reset();
			if (Flight.Kind == EArm::SawnOff)
			{
				Flight.StuckAt = T - 0.4;   // nothing to carry: it simply drops
			}
			continue;
		}
		Item->SetWorldLocation(To);
	}

	// The carried, once let go, come down to the floor.
	for (FMind& Mind : Minds)
	{
		AACCrowd* Body = Mind.Body.Get();
		if (Body && Mind.bCarried && !Body->GetAttachParentActor())
		{
			FVector At = Body->GetActorLocation();
			const float Floor = FloorZ + 96.0f;
			if (At.Z > Floor + 2.0f)
			{
				At.Z = FMath::Max(Floor, At.Z - 700.0f * DeltaSeconds);
				Body->SetActorLocation(At);
			}
			else
			{
				Mind.bCarried = false;
			}
		}
	}
}
