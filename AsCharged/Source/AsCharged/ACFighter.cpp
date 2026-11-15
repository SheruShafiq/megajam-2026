#include "ACFighter.h"
#include "ACGameMode.h"
#include "ACDirector.h"
#include "Kismet/GameplayStatics.h"
#include "ACExtra.h"
#include "ACSoundBank.h"
#include "ReferenceSkeleton.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"

#include "ACAnim.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Texture.h"
#include "UObject/ConstructorHelpers.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

// The gun and pose pass (NOW.md P1, P2; his word Nov 14 22:30: "I really want the human motion to look and feel good"):
// one hold per body, solved once against the real pistol (D:/t/gun/solve_hold.py: the hand closed on the engine mesh),
// rigid in the hand; the arm aims, not the gun. 0: the hold as it was before (the knuckle formula and the turn in the fist).
TAutoConsoleVariable<int32> CVarACGunHold(TEXT("ac.GunHold"), 1,
	TEXT("1: each body's solved pistol hold and its own finger curl, the arm aiming (Nov 14 night); 0: the hold before it."));
namespace
{
	struct FGunHold { const TCHAR* Mesh; FVector Pos; FQuat Rot; };
	struct FKnifeHold { const TCHAR* Mesh; bool bLeft; FVector Pos; FQuat Rot; };
#include "ACGunHolds.inl"

// His play, Nov 15 evening: "the cut from the judge's count 4 to the scene itself is a little laggy". The 141's bodies
// are made in one frame, and each looked for some 180 clips its folders do not have: in a package every miss is a
// blocking load request, and none was remembered. A clip path known to be missing is not asked for again.
static UAnimSequence* LoadClipOnce(const FString& Path)
{
	static TSet<FString> Missing;
	if (Missing.Contains(Path))
	{
		return nullptr;
	}
	UAnimSequence* Loaded = LoadObject<UAnimSequence>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Loaded)
	{
		Missing.Add(Path);
	}
	return Loaded;
}
	const FGunHold* GunHoldFor(const USkeletalMesh* Mesh)
	{
		if (!Mesh || CVarACGunHold.GetValueOnGameThread() == 0)
		{
			return nullptr;
		}
		for (const FGunHold& Hold : GunHolds)
		{
			if (Mesh->GetName() == Hold.Mesh)
			{
				return &Hold;
			}
		}
		return nullptr;
	}
	const FKnifeHold* KnifeHoldFor(const USkeletalMesh* Mesh, bool bLeft)
	{
		if (!Mesh || CVarACGunHold.GetValueOnGameThread() == 0)
		{
			return nullptr;
		}
		for (const FKnifeHold& Hold : KnifeHolds)
		{
			if (Hold.bLeft == bLeft && Mesh->GetName() == Hold.Mesh)
			{
				return &Hold;
			}
		}
		return nullptr;
	}
}

static TAutoConsoleVariable<int32> CVarOldBodies(
	TEXT("ac.OldBodies"), 0,
	TEXT("1: the first day's bodies instead of the human's cast (for comparison). Takes effect when a body is set (play start)."));
static TAutoConsoleVariable<int32> CVarCastV3(
	TEXT("ac.CastV3"), 1,
	TEXT("1: the human's second cast (Clyde, the judge and Axon v3, Nov 13 evening); 0: the v2 bodies. Play start."));
static TAutoConsoleVariable<int32> CVarNpcCast(
	TEXT("ac.NpcCast"), 1,
	TEXT("1: the court's gallery wears his background figures (ponytail woman, suit man, casual man); 0: the elders and the faceless. Play start."));
static TAutoConsoleVariable<float> CVarVeeSink(TEXT("ac.VeeSink"), 1.2f, TEXT("How far Vee's body is set down into the floor, cm (she floated about 1 cm). Play start."));
static TAutoConsoleVariable<int32> CVarJudgeV3(
	TEXT("ac.JudgeV3"), 0,
	TEXT("1: the judge on his v3 body; 0 (default, his note 5, Nov 13 night): his previous body. Play start."));
static TAutoConsoleVariable<int32> CVarOwnClips(
	TEXT("ac.OwnClips"), 1,
	TEXT("1: the cast play their donors' clips re-transferred onto their own bones (Anim/VeeV3, BrotherV2, ClydeV2, JudgeV2); 0: the donors' clips as they are. Play start."));
static TAutoConsoleVariable<int32> CVarCandKnife(
	TEXT("ac.CandKnife"), 1,
	TEXT("1: Vee's candidate knife curl (solved on her own bones) with the handle at ac.KnifeGrip, for the human to pick. When the knife is taken."));
static TAutoConsoleVariable<FString> CVarKnifeGrip(
	TEXT("ac.KnifeGrip"), TEXT("-0.4 2.5 8.5"),   // Nov 14: on the palm side, inside her curls now that they fold toward the palm (were -2.5, in the old backwards loop)
	TEXT("Where the knife's handle sits in the hand with ac.CandKnife 1 (hand space, cm: x across the knuckles, y toward the palm side, z along the fingers)."));
static TAutoConsoleVariable<int32> CVarVeeVid(
	TEXT("ac.VeeVid"), 1,
	TEXT("1: all ten of Vee's generated-video clips at once (slash, sweep, thrust, guard, parried, two hits, stagger, plead, knees) with the reverse grip; 0: today's. Play start (the blows: next blow)."));
static TAutoConsoleVariable<FString> CVarVeeReverse(
	TEXT("ac.VeeReverse"), TEXT("0 1 0"),
	TEXT("With ac.VeeVid 1: the axis in hand space the knife is turned half round about for the reverse grip. When the knife is taken."));
// Generated-video clips for the rest of the cast (claude-vidmo, Nov 14, Handoff/anim/vidmo), behind switches, today's the default.
static TAutoConsoleVariable<FString> CVarClipSwap(TEXT("ac.ClipSwap"), TEXT(""),
	TEXT("Any clip in any slot, for testing: 'Body:Slot=Clip;...' (Body: Clyde, Vee, Axon, Faceless, Judge), e.g. 'Judge:Preside=Vid_JudgeRead'. Play start."));
static TAutoConsoleVariable<int32> CVarJudgeVid(TEXT("ac.JudgeVid"), 1,
	TEXT("The judge from video: 1 the generated judge (three raps, the verdict strike, presiding); 0 the older clips. Play start."));
static TAutoConsoleVariable<FString> CVarJudgeVidLift(TEXT("ac.JudgeVidLift"), TEXT("2 24"),   // forward 11 put him into his desk (his second play)
	TEXT("With ac.JudgeVid 1: the judge raised to his bench, 'forward up' in cm (his head sat 24 cm low). Play start."));
static TAutoConsoleVariable<int32> CVarCastVid(TEXT("ac.CastVid"), 1,
	TEXT("Clyde's shot and Axon's aim, shot, hit and drag on the floor from generated video; 0 today's. Play start."));
static TAutoConsoleVariable<FString> CVarVeeParried(TEXT("ac.VeeParried"), TEXT(""), TEXT("Vee's 'blow thrown off' by clip name (Vid_Parried); empty: today's. Play start."));
static TAutoConsoleVariable<FString> CVarVeeHitLight(TEXT("ac.VeeHitLight"), TEXT(""), TEXT("Vee's light hit taken (Vid_HitLight). Play start."));
static TAutoConsoleVariable<FString> CVarVeeHitHard(TEXT("ac.VeeHitHard"), TEXT(""), TEXT("Vee's hard hit taken, Hit_Front and Hit_Hard (Vid_HitHard). Play start."));
static TAutoConsoleVariable<FString> CVarVeeStagger(TEXT("ac.VeeStagger"), TEXT(""), TEXT("Vee's stagger (Vid_Stagger). Play start."));
static TAutoConsoleVariable<FString> CVarVeePlead(TEXT("ac.VeePlead"), TEXT(""), TEXT("Vee's plea (Vid_Plead). Play start."));
static TAutoConsoleVariable<FString> CVarVeeKnees(TEXT("ac.VeeKnees"), TEXT(""), TEXT("Vee's fall to her knees (Vid_Knees). Play start."));
// (on since his play of Nov 15 evening: Vee's raised hand in her exhibit had "her fingers bent back to the max")
static TAutoConsoleVariable<int32> CVarCandRest(
	TEXT("ac.CandRest"), 1,   // Nov 14: her rest curls fold to the palm now (grip_curls_v2_fixed.json); the candidate is off
	TEXT("1: show the candidate rest curl for an empty hand (Cand_Grip_Rest_*), for the human to pick."));
static TAutoConsoleVariable<FString> CVarVeeGuard(TEXT("ac.VeeGuard"), TEXT("Mx_KnifeIdleB"), TEXT("A candidate guard for Vee by clip name (Cand_Guard4); empty: the one in the game. Play start."));
static TAutoConsoleVariable<FString> CVarVeeWalkF(TEXT("ac.VeeWalkF"), TEXT("Cand_WalkF0"), TEXT("A candidate walk forward for Vee by clip name; empty: the one in the game. Play start."));
static TAutoConsoleVariable<FString> CVarVeeWalkB(TEXT("ac.VeeWalkB"), TEXT("Cand_WalkB0"), TEXT("A candidate walk back for Vee by clip name. Play start."));
static TAutoConsoleVariable<FString> CVarVeeWalkL(TEXT("ac.VeeWalkL"), TEXT("Cand_WalkL0"), TEXT("A candidate step left for Vee by clip name. Play start."));
static TAutoConsoleVariable<FString> CVarVeeWalkR(TEXT("ac.VeeWalkR"), TEXT("Cand_WalkR0"), TEXT("A candidate step right for Vee by clip name. Play start."));
static TAutoConsoleVariable<float> CVarVeeWalkSpeed(TEXT("ac.VeeWalkSpeed"), 165.0f, TEXT("The ground speed (cm/s) Vee's knife walk clips are paced for: lower plays them faster. Play start."));
static TAutoConsoleVariable<int32> CVarVeeKimodo(
	TEXT("ac.VeeKimodo"), 1,
	TEXT("0: Vee's library sword blows and the plain walk instead of her generated knife motion (Nov 13), to compare old and new. Takes effect at play start."));

AACFighter::AACFighter()
{
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> DefaultBody(TEXT("/Game/Characters/Accused/accused_ue/SkeletalMeshes/SK_Accused.SK_Accused"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Library(TEXT("/Game/Characters/Accused/Anims/A_Accused_Poses.A_Accused_Poses"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sword(TEXT("/Game/Props/Sword/StaticMeshes/SM_Sword.SM_Sword"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sheathed(TEXT("/Game/Props/SheathedSword/StaticMeshes/SM_SheathedSword.SM_SheathedSword"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Pistol(TEXT("/Game/Props/Pistol/StaticMeshes/SM_Pistol.SM_Pistol"));
	SwordMesh = Sword.Object;
	SheathedSwordMesh = Sheathed.Object;
	PistolMesh = Pistol.Object;
	GavelMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/Gavel/StaticMeshes/SM_Gavel.SM_Gavel"), nullptr, LOAD_NoWarn);
	PoseLibrary = Library.Object;

	GetCapsuleComponent()->InitCapsuleSize(34.0f, BodyHalfHeight);

	USkeletalMeshComponent* BodyMesh = GetMesh();
	BodyMesh->SetSkeletalMeshAsset(DefaultBody.Object);
	BodyMesh->SetRelativeLocation(FVector(0, 0, -BodyHalfHeight));
	BodyMesh->SetRelativeRotation(FRotator(0, -90, 0));   // the body is modelled facing +Y
	BodyMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	BodyMesh->SetAnimInstanceClass(UACAnimInstance::StaticClass());   // the blend is native code: see ACAnim.h
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	// Figures also take light from channel 1: each set hangs lights there that touch only them, so a head
	// and a pair of shoulders get an edge in a room that stays dark.
	BodyMesh->LightingChannels.bChannel1 = true;

	auto MakeItem = [this, BodyMesh](const TCHAR* Name, const TCHAR* Bone, const FTransform& Grip)
	{
		UStaticMeshComponent* Item = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Item->SetupAttachment(BodyMesh, Bone);
		Item->SetRelativeTransform(Grip);
		Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Item->SetGenerateOverlapEvents(false);
		Item->LightingChannels.bChannel1 = true;
		return Item;
	};
	RightItem = MakeItem(TEXT("RightItem"), TEXT("hand_r"), ACGripRight);
	LeftItem = MakeItem(TEXT("LeftItem"), TEXT("hand_l"), ACGripLeft);

	Glint = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glint"));
	Glint->SetupAttachment(RightItem);
	Glint->SetRelativeLocation(FVector(55, 0, 0));
	Glint->SetIntensityUnits(ELightUnits::Candelas);
	Glint->SetIntensity(0.0f);
	Glint->SetAttenuationRadius(70.0f);   // the blade and her hand only: at 260 the flare washed her hair and clothes white (Nov 14 evening); at 120 it
	                                      // still burnt Clyde white when her blow arrived (frames, Nov 15 02:00)
	Glint->SetLightColor(FLinearColor(1.0f, 0.86f, 0.62f));
	Glint->SetCastShadows(false);
}

void AACFighter::SetBody(EACBody NewBody)
{
	static const TCHAR* Meshes[] = {
		TEXT("/Game/Characters/Accused/accused_ue/SkeletalMeshes/SK_Accused.SK_Accused"),
		TEXT("/Game/Characters/Wife/wife_ue/SkeletalMeshes/SK_Wife.SK_Wife"),
		TEXT("/Game/Characters/Brother/brother_ue/SkeletalMeshes/SK_Brother.SK_Brother"),
		TEXT("/Game/Characters/Faceless/faceless_ue/SkeletalMeshes/SK_Faceless.SK_Faceless"),
	};
	static const TCHAR* Libraries[] = {
		TEXT("/Game/Characters/Accused/Anims/A_Accused_Poses.A_Accused_Poses"),
		TEXT("/Game/Characters/Wife/Anims/A_Wife_Poses.A_Wife_Poses"),
		TEXT("/Game/Characters/Brother/Anims/A_Brother_Poses.A_Brother_Poses"),
		TEXT("/Game/Characters/Faceless/Anims/A_Faceless_Poses.A_Faceless_Poses"),
	};
	// The human's own cast (Meshy models, rigged in Handoff/anim, installed by Scripts/install_bodies.py on Nov 13): each
	// wears its old body's skeleton, so the old body's clips, pose library and curls serve it (ACAnim.cpp keeps its own
	// bone lengths). Not installed, or ac.OldBodies 1: the old body.
	static const TCHAR* CastMeshes[] = {
		TEXT("/Game/Characters/Accused/clydev2_ue/SkeletalMeshes/SK_ClydeV2.SK_ClydeV2"),
		TEXT("/Game/Characters/Wife/veev3_ue/SkeletalMeshes/SK_VeeV3.SK_VeeV3"),
		TEXT("/Game/Characters/Brother/brotherv2_ue/SkeletalMeshes/SK_BrotherV2.SK_BrotherV2"),
		nullptr,   // the faceless stay: they are also the crowd
		TEXT("/Game/Characters/Faceless/judgev2_ue/SkeletalMeshes/SK_JudgeV2.SK_JudgeV2"),
		TEXT("/Game/Characters/Faceless/elderman_ue/SkeletalMeshes/SK_ElderMan.SK_ElderMan"),
		TEXT("/Game/Characters/Wife/elderwoman_ue/SkeletalMeshes/SK_ElderWoman.SK_ElderWoman"),
	};
	// A body with no first-day body of its own wears a donor's skeleton and plays the donor's clips, pose library and
	// curls (the judge and the old man: the faceless; the old woman: the wife). Without the cast, the donor stands in.
	static const int32 Donors[] = { 0, 1, 2, 3, 3, 3, 1 };
	// His background figures (claude-cast, Nov 14 night; fitted against the clip donors) in the court's gallery: the
	// seats (extras with no tag) and the 114's crowd (the firm: lane/charge, Nov 14) wear them, mixed by seat.
	const TCHAR* NpcMesh = nullptr;
	const TCHAR* NpcFolder = nullptr;
	if (CVarNpcCast.GetValueOnGameThread() != 0 && (Tags.Num() == 0 || Tags.Contains(TEXT("Crowd"))) && IsA<AACExtra>()   // the 114 too (his note 44; the vent's ACCrowd is an ACExtra)
		&& (NewBody == EACBody::Faceless || NewBody == EACBody::ElderMan || NewBody == EACBody::ElderWoman))
	{
		const uint32 Seat = GetTypeHash(GetFName());
		if (NewBody == EACBody::Faceless)
		{
			NewBody = Seat % 3 == 0 ? EACBody::ElderWoman : EACBody::ElderMan;
		}
		if (NewBody == EACBody::ElderWoman && (Seat / 3) % 2 == 0)
		{
			NpcMesh = TEXT("/Game/Characters/Wife/npc_ponytail_ue/SkeletalMeshes/SK_NpcPonytail.SK_NpcPonytail");
			NpcFolder = TEXT("NpcPonytail");
		}
		else if (NewBody == EACBody::ElderWoman)
		{
			NpcMesh = TEXT("/Game/Characters/Wife/npc_suitw_ue/SkeletalMeshes/SK_NpcSuitW.SK_NpcSuitW");   // the fourth (Nov 14 night)
			NpcFolder = TEXT("NpcSuitW");
		}
		else if ((Seat / 3) % 2 == 0)
		{
			NpcMesh = TEXT("/Game/Characters/Faceless/npc_suitm_ue/SkeletalMeshes/SK_NpcSuitM.SK_NpcSuitM");
			NpcFolder = TEXT("NpcSuitM");
		}
		else
		{
			NpcMesh = TEXT("/Game/Characters/Faceless/npc_casual_ue/SkeletalMeshes/SK_NpcCasual.SK_NpcCasual");
			NpcFolder = TEXT("NpcCasual");
		}
	}
	int32 Index = static_cast<int32>(NewBody);
	int32 Donor = Donors[Index];
	USkeletalMesh* NewMesh = nullptr;
	bool bCast = false;
	// The second cast (claude-cast, Nov 13 evening, his "Yes, all three"): each bone framed as the v2 body's, so every
	// clip the v2 body plays serves it; its own finger curls in /Game/Anim/<ClydeV3|JudgeV3|AxonV3>
	// (Scripts/install_cast_v3_grips.py), its own grip points (fitted/INSTALL.md section 4). ac.CastV3 0: the v2 body.
	static const TCHAR* CastV3Meshes[] = {
		TEXT("/Game/Characters/Accused/clydev3_ue/SkeletalMeshes/SK_ClydeV3.SK_ClydeV3"),
		nullptr,
		TEXT("/Game/Characters/Brother/axonv3c_ue/SkeletalMeshes/SK_AxonV3c.SK_AxonV3c"),   // his note 4 (Nov 14): the chest less deep, the collar shelf evened (claude-side)
		nullptr,
		nullptr,   // the judge stays on his previous body (his note 5, Nov 13 night: he likes it far more); ac.JudgeV3 1 for the new one
		nullptr, nullptr };
	static const TCHAR* CastV3Folders[] = { TEXT("ClydeV3"), nullptr, TEXT("AxonV3"), nullptr, TEXT("JudgeV3"), nullptr, nullptr };
	// Right-hand grip points measured on each v3 body's own closed fist (*v3_grip_points.json, the rule with the palm at +Y):
	// Clyde and Axon on the pistol, the judge on the gavel.
	static const FVector CastV3Right[] = { FVector(-0.93, 3.37, 7.60), FVector::ZeroVector, FVector(-1.53, 3.83, 6.78),
		FVector::ZeroVector, FVector(-0.95, 3.79, 6.82), FVector::ZeroVector, FVector::ZeroVector };
	bool bV3 = false;
	const TCHAR* V3Mesh = CastV3Meshes[Index];
	if (Index == 4 && CVarJudgeV3.GetValueOnGameThread() != 0)
	{
		V3Mesh = TEXT("/Game/Characters/Faceless/judgev3_ue/SkeletalMeshes/SK_JudgeV3.SK_JudgeV3");
	}
	if (CVarOldBodies.GetValueOnGameThread() == 0 && CVarCastV3.GetValueOnGameThread() != 0 && V3Mesh)
	{
		NewMesh = LoadObject<USkeletalMesh>(nullptr, V3Mesh, nullptr, LOAD_NoWarn | LOAD_Quiet);
		bV3 = bCast = NewMesh != nullptr;
	}
	if (!NewMesh && NpcMesh)
	{
		NewMesh = LoadObject<USkeletalMesh>(nullptr, NpcMesh, nullptr, LOAD_NoWarn | LOAD_Quiet);
		bCast = NewMesh != nullptr;
		if (!NewMesh)
		{
			NpcFolder = nullptr;
		}
	}
	if (!NewMesh && CVarOldBodies.GetValueOnGameThread() == 0 && CastMeshes[Index])
	{
		NewMesh = LoadObject<USkeletalMesh>(nullptr, CastMeshes[Index], nullptr, LOAD_NoWarn | LOAD_Quiet);
		bCast = NewMesh != nullptr;
	}
	if (!NewMesh)
	{
		NewMesh = LoadObject<USkeletalMesh>(nullptr, Meshes[Donor], nullptr, LOAD_NoWarn);
	}
	UAnimSequence* Library = LoadObject<UAnimSequence>(nullptr, Libraries[Donor], nullptr, LOAD_NoWarn);
	if (!NewMesh || !Library)
	{
		Index = 0;   // not cast yet: the accused stands in
		Donor = 0;
		bCast = false;
		bV3 = false;
		NewMesh = LoadObject<USkeletalMesh>(nullptr, Meshes[0]);
		Library = LoadObject<UAnimSequence>(nullptr, Libraries[0]);
	}
	if (!NewMesh || !Library)
	{
		return;
	}
	Body = NewBody;
	PoseLibrary = Library;

	// Where a held thing sits in this body's hands. Until the evening of Nov 12 all four bodies shared the accused's
	// pair, and that put the handle mid-palm, 7 cm from the hand bone, where on these bodies the knuckles are 16 cm
	// out: everything was seen beside the hand, not in it (the human's review, point 3). Measured per body by the
	// second session (Handoff/held/grips.json: r_fist, l).
	static const FTransform RightGrips[] = {
		FTransform(FQuat(0.011961, 0.050466, 0.027595, 0.998273), FVector(0.6, -2.5, 11.5)),      // accused
		FTransform(FQuat(0.032871, -0.005445, -0.028576, 0.999036), FVector(-0.9, -4.0, 7.7)),    // wife
		FTransform(FQuat(-0.002664, 0.006125, 0.054483, 0.998492), FVector(-1.8, -4.2, 10.9)),    // brother
		FTransform(FQuat(0.034289, -0.047843, -0.139674, 0.988447), FVector(-1.6, -3.284, 7.205)), // faceless
	};
	static const FTransform LeftGrips[] = {
		FTransform(FQuat(-0.003648, -0.016993, 0.999754, 0.013776), FVector(0.18, -2.6, 11.51)),      // accused (l_fist)
		FTransform(FQuat(0.040134, -0.048162, 0.997088, 0.043427), FVector(0.93, -4.24, 7.58)),       // wife
		FTransform(FQuat(-0.024125, -0.013433, 0.999433, 0.019261), FVector(1.74, -4.45, 10.79)),     // brother
		FTransform(FQuat(0.013495, 0.025366, -0.993256, 0.112323), FVector(0.51, -3.32, 7.35)),       // faceless
	};
	// The cast's grips: measured on each new body's own closed fist (Handoff/held/scripts/ue_fist_centre.py, then the
	// rule the old ones came from: x+0.2, y-1.9, z*0.685 of the fist's centre), with its curl donor's rotation; the
	// left hand mirrors the right across the hand's x.
	// The judge's is his own (Nov 13, Handoff/held/grips.json judgev2.r_fist): the inside of the loop his fingers make on
	// his own hinge curl (A_Grip_Gavel_R in /Game/Anim/Judge, hinge_curl.py). The rule above put the handle at his
	// fingertips, on top of his fingers in close-up.
	static const FVector CastRight[] = { FVector(-0.27, -3.32, 7.84), FVector(-0.42, -3.87, 7.92), FVector(-0.63, -4.51, 8.11),
		FVector::ZeroVector, FVector(-1.3, -2.8, 9.4), FVector(-0.39, -3.13, 7.48), FVector(-0.42, -3.87, 7.92) };
	// whose hand frame each was fitted to (the body whose clips it plays): Clyde the accused's, Vee and the old woman the
	// wife's, the brother the old brother's, the judge and the old man the faceless'
	static const int32 CastRotationFrom[] = { 0, 1, 2, 3, 3, 3, 1 };
	if (bV3)
	{
		// the v3 hands' palms face +Y: the donor's fist turned half round about the fingers' axis (INSTALL.md section 4)
		const int32 From = CastRotationFrom[Index];
		const FQuat Half(FVector::ZAxisVector, PI);
		const FVector R = CastV3Right[Index];
		RightItem->SetRelativeTransform(FTransform(Half * RightGrips[From].GetRotation(), R));
		LeftFistGrip = FTransform(Half * LeftGrips[From].GetRotation(), FVector(-R.X, R.Y, R.Z));
	}
	else if (bCast)
	{
		const int32 From = CastRotationFrom[Index];
		const FVector R = CastRight[Index];
		RightItem->SetRelativeTransform(FTransform(RightGrips[From].GetRotation(), R));
		LeftFistGrip = FTransform(LeftGrips[From].GetRotation(), FVector(-R.X, R.Y, R.Z));
	}
	else
	{
		RightItem->SetRelativeTransform(RightGrips[Donor]);
		LeftFistGrip = LeftGrips[Donor];
	}
	RightItemGrip = RightItem->GetRelativeTransform();
	// A page by its corner (Paper.glb's origin), between the thumb and the fingers of the judge's pinch (A_Grip_Paper_L,
	// hinge_curl.py), turned a quarter about the palm's normal so its text runs up from the hand (grips.json l_paper).
	LeftPaperGrip = FTransform(FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-90.0f)), FVector(1.0, -1.6, 10.0));
	LeftItem->SetRelativeTransform(HeldLeft == EACHeld::Paper ? LeftPaperGrip : LeftFistGrip);
	USkeletalMeshComponent* BodyMesh = GetMesh();
	BodyMesh->SetSkeletalMeshAsset(NewMesh);
	BodyMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	BodyMesh->SetAnimInstanceClass(UACAnimInstance::StaticClass());
	ApplyFigureLook();
	{
		// Vee stood about a centimetre above the floor (his note 14, Nov 14): her body set down by ac.VeeSink.
		const float Want = Index == 1 ? CVarVeeSink.GetValueOnGameThread() : 0.0f;
		BodyMesh->AddRelativeLocation(FVector(0.0f, 0.0f, FeetSunk - Want));
		FeetSunk = Want;
	}
	{
		// The judge from video was solved on lower seats than his chair (head 122 and 108 cm against 146, Nov 14): raised
		// and brought forward to the bench, in mesh space ("forward up" cm), by ac.JudgeVidLift.
		FVector Want = FVector::ZeroVector;
		const int32 JudgeVid = CVarJudgeVid.GetValueOnGameThread();
		if (Index == 4 && JudgeVid != 0)
		{
			TArray<FString> Parts;
			CVarJudgeVidLift.GetValueOnGameThread().ParseIntoArrayWS(Parts);
			if (Parts.Num() >= 2)
			{
				Want = FVector(0.0f, FCString::Atof(*Parts[0]), FCString::Atof(*Parts[1]));
			}
		}
		const FQuat MeshTurn = BodyMesh->GetRelativeRotation().Quaternion();
		BodyMesh->AddRelativeLocation(MeshTurn.RotateVector(Want - SeatLift));
		SeatLift = Want;
	}

	// Each body has its own copies of the clips (its own skeleton, its own proportions): /Game/Anim/<Body>/A_<Clip>.
	// A body without them still stands and blends between its poses; it only cannot walk properly.
	static const TCHAR* Folders[] = { TEXT("Accused"), TEXT("Wife"), TEXT("Brother"), TEXT("Faceless"), TEXT("Judge"), TEXT("ElderMan"), TEXT("ElderWoman") };
	// A body of the cast looks in a folder of its own first (the judge's presiding and strike were made for him, Nov 13),
	// then in its donor's.
	const int32 Own = bCast ? Index : Donor;
	// Each cast body's own copy of its donor's clips, re-transferred onto its own bones (Nov 13: the cast wear their donors'
	// skeletons with the bones re-placed, by 20 to 145 degrees at the shoulder, wrist, neck and foot; every donor clip
	// played on them twisted by as much: the human's "something is very wrong with how Vee is rigged").
	static const TCHAR* Retargeted[] = { TEXT("ClydeV2"), TEXT("VeeV3"), TEXT("BrotherV2"), nullptr, TEXT("JudgeV2"), nullptr, nullptr };
	TArray<FString> Search;   // where a clip is looked for, first to last
	if (bV3 && CastV3Folders[Index])
	{
		Search.Add(CastV3Folders[Index]);   // the v3 body's own finger curls
	}
	if (NpcFolder)
	{
		Search.Add(NpcFolder);   // a background figure's own relaxed hands
	}
	if (Own != Donor)
	{
		Search.Add(Folders[Own]);   // made for this body alone (the judge's presiding and strike)
	}
	if (bCast && !bV3 && Retargeted[Index] && CVarOwnClips.GetValueOnGameThread() != 0)
	{
		Search.Add(Retargeted[Index]);
	}
	Search.Add(Folders[Donor]);
	ClipFolders = Search;
	ClipFolder = Search[0];
	auto ClipIn = [](const FString& Folder, const TCHAR* Name) -> UAnimSequence*
	{
		const FString Path = FString::Printf(TEXT("/Game/Anim/%s/A_%s.A_%s"), *Folder, Name, Name);
		UAnimSequence* Loaded = LoadClipOnce(Path);
#if WITH_EDITOR
		// Played from the project (not a package) a clip's compressed data is made in the background the first time it is
		// asked for, and until then it reads as an empty pose: a T-pose or a collapsed body on the first shot or blow
		// (Nov 13, the log named Pistol_Fire and Hit_Light empty at their first frame). Made now, while the body loads.
		if (Loaded && !Loaded->IsCompressedDataValid())
		{
			Loaded->CacheDerivedDataForCurrentPlatform();
		}
#endif
		return Loaded;
	};
	auto Clip = [&Search, &ClipIn](const TCHAR* Name) -> UAnimSequence*
	{
		for (int32 k = 0; k < Search.Num(); ++k)
		{
			if (UAnimSequence* Found = ClipIn(Search[k], Name))
			{
				return Found;
			}
			// a clip of its own and the donor's "held" version of it: the own one wins (the director asks for _Held first)
			const FString Plain(Name);
			if (k < Search.Num() - 1 && Plain.EndsWith(TEXT("_Held")) && ClipIn(Search[k], *Plain.LeftChop(5)))
			{
				return nullptr;
			}
		}
		return nullptr;
	};
	FACGait Gait;
	Gait.Idle = Clip(TEXT("Idle"));
	Gait.Stroll = Clip(TEXT("Stroll_F"));
	static const TCHAR* Ways[] = { TEXT("F"), TEXT("B"), TEXT("L"), TEXT("R") };
	for (int32 Way = 0; Way < 4; ++Way)
	{
		Gait.Walk[Way] = Clip(*FString::Printf(TEXT("Walk_%s"), Ways[Way]));
		Gait.Jog[Way] = Clip(*FString::Printf(TEXT("Jog_%s"), Ways[Way]));
	}
	Clips.Reset();
	for (const TCHAR* Name : { TEXT("Hit_Light"), TEXT("Hit_Heavy"), TEXT("Pistol_Fire"), TEXT("Pistol_Aim"), TEXT("Death_A"), TEXT("Death_B"),
		TEXT("Atk_Cut"), TEXT("Atk_Sweep"), TEXT("Atk_Thrust"), TEXT("Atk_Heavy"), TEXT("Atk_Parried"), TEXT("Atk_Riposte"),
		TEXT("Atk_Cut_K"), TEXT("Atk_Sweep_K"), TEXT("Atk_Thrust_K"), TEXT("Idle_K"),   // Vee's knife blows and guard (Kimodo, Nov 13)
		TEXT("Cand_Cut1"), TEXT("Cand_Cut2"), TEXT("Cand_Cut3"), TEXT("Cand_Grip_Rest_L"), TEXT("Cand_Grip_Rest_R"), TEXT("Grip_Knife_R_V3"),   // candidates for the human to pick from (ac.VeeCut, ac.CandRest)
		TEXT("Plead"), TEXT("Stagger"), TEXT("Fall_Knees"), TEXT("Fall_Back"),
		// The move-set (Nov 12): a living stance, held guards, a guard struck, steps aside and back, blows taken.
		TEXT("Stance"), TEXT("Guard"), TEXT("Guard_Two"), TEXT("Guard_Hit"), TEXT("Dodge_L"), TEXT("Dodge_R"), TEXT("Dodge_B"), TEXT("Dodge_F"),
		TEXT("Hit_Front"), TEXT("Hit_Hard"), TEXT("Gavel_Strike"), TEXT("Gavel_Strike_Held"), TEXT("Reload"), TEXT("Pistol_Rest"),
		// Fingers closed on a thing, one frame each: A_Grip_<Thing>_<R|L>.
		TEXT("Grip_Pistol_R"), TEXT("Grip_Pistol_L"), TEXT("Grip_Gavel_R"), TEXT("Grip_Sword_R"), TEXT("Grip_Sheath_L"),
		TEXT("Grip_Knife_L"), TEXT("Grip_Knife_R"), TEXT("Guard_Knife"), TEXT("Deflect_Knife"), TEXT("Grip_Paper_L"), TEXT("Grip_Rest_L"), TEXT("Grip_Rest_R"),
		// The judge's own (Nov 13): presiding with his hands on the bench, alive.
		TEXT("Preside") })
	{
		if (UAnimSequence* Found = Clip(Name))
		{
			Clips.Add(Name, Found);
		}
	}
	PlainGait = Gait;
	// Vee's knife gait (Kimodo, Nov 13: "her walk looks poor"): one stride each way, in place, cut to loop
	// (D:/t/gen/kimodo/vee/loop_bvh.py); the jog stays the plain one for her rush. Only where all five exist.
	KnifeGait = FACGait();
	{
		FACGait Knife = Gait;
		Knife.Idle = Clip(TEXT("Idle_K"));
		Knife.Stroll = nullptr;
		bool bAll = Knife.Idle != nullptr;
		for (int32 Way = 0; Way < 4; ++Way)
		{
			Knife.Walk[Way] = Clip(*FString::Printf(TEXT("Walk_%s_K"), Ways[Way]));
			bAll = bAll && Knife.Walk[Way];
		}
		// candidates by name (ac.VeeGuard, ac.VeeWalkF/B/L/R; the human picks, Nov 13), read at play start
		const bool bVid = CVarVeeVid.GetValueOnGameThread() != 0;
		const FString GuardPick = bVid ? FString(TEXT("Vid_Guard")) : CVarVeeGuard.GetValueOnGameThread();
		// her generated-video clips in today's slots (Handoff/anim/vidmo/INSTALL.md), each by its switch or all with ac.VeeVid 1
		{
			const struct { TAutoConsoleVariable<FString>* Var; const TCHAR* Vid; const TCHAR* Slots[2]; } Swaps[] = {
				{ &CVarVeeParried, TEXT("Vid_Parried"), { TEXT("Atk_Parried"), nullptr } },
				{ &CVarVeeHitLight, TEXT("Vid_HitLight"), { TEXT("Hit_Light"), nullptr } },
				{ &CVarVeeHitHard, TEXT("Vid_HitHard"), { TEXT("Hit_Front"), TEXT("Hit_Hard") } },
				{ &CVarVeeStagger, TEXT("Vid_Stagger"), { TEXT("Stagger"), nullptr } },
				{ &CVarVeePlead, TEXT("Vid_Plead"), { TEXT("Plead"), nullptr } },
				{ &CVarVeeKnees, TEXT("Vid_Knees"), { TEXT("Fall_Knees"), nullptr } } };
			for (const auto& Swap : Swaps)
			{
				const FString Pick = bVid ? FString(Swap.Vid) : Swap.Var->GetValueOnGameThread();
				if (!Pick.IsEmpty() && EnsureClip(Pick))
				{
					for (const TCHAR* Slot : Swap.Slots)
					{
						if (Slot)
						{
							Clips.Add(Slot, Clips.FindRef(FName(*Pick)));
						}
					}
				}
			}
		}
		if (!GuardPick.IsEmpty() && EnsureClip(GuardPick))
		{
			Knife.Idle = Clips.FindRef(FName(*GuardPick));
			Clips.Add(TEXT("Idle_K"), Knife.Idle);
		}
		IConsoleVariable* WalkPicks[] = { CVarVeeWalkF.AsVariable(), CVarVeeWalkB.AsVariable(), CVarVeeWalkL.AsVariable(), CVarVeeWalkR.AsVariable() };
		for (int32 Way = 0; Way < 4; ++Way)
		{
			const FString Pick = WalkPicks[Way]->GetString();
			if (!Pick.IsEmpty() && EnsureClip(Pick))
			{
				Knife.Walk[Way] = Clips.FindRef(FName(*Pick));
			}
		}
		Knife.WalkSpeed = CVarVeeWalkSpeed.GetValueOnGameThread();
		if (bAll)
		{
			KnifeGait = Knife;
		}
	}
	if (CVarVeeKimodo.GetValueOnGameThread() == 0)
	{
		KnifeGait = FACGait();
		for (const TCHAR* Name : { TEXT("Atk_Cut_K"), TEXT("Atk_Sweep_K"), TEXT("Atk_Thrust_K"), TEXT("Idle_K") })
		{
			Clips.Remove(Name);
		}
	}
	// Generated-video clips by switch (ac.JudgeVid, ac.CastVid) or any clip in any slot (ac.ClipSwap), read at play start.
	{
		static const TCHAR* BodyNames[] = { TEXT("Clyde"), TEXT("Vee"), TEXT("Axon"), TEXT("Faceless"), TEXT("Judge"), TEXT("ElderMan"), TEXT("ElderWoman") };
		FString Spec = CVarClipSwap.GetValueOnGameThread();
		const int32 JudgeVid = CVarJudgeVid.GetValueOnGameThread();
		if (JudgeVid == 1)
		{
			Spec += TEXT(";Judge:Preside=Vid_JudgePreside;Judge:Gavel_Strike=Vid_JudgeOrder;Judge:Gavel_Strike_Held=Vid_JudgeVerdict");
		}
		// (ac.JudgeVid 2, his wife's take, removed on his word, Nov 14: her capture is not used.)
		if (CVarCastVid.GetValueOnGameThread() != 0)
		{
			Spec += TEXT(";Clyde:Pistol_Fire=Vid_ClydeShot;Axon:Pistol_Aim=Vid_AxonAim;Axon:Pistol_Fire=Vid_AxonShot;Axon:Hit_Heavy=Vid_AxonHit;Axon:Hit_Front=Vid_AxonHit;Axon:Crawl=Vid_AxonLimp");
		}
		const FString Mine = (Index >= 0 && Index < UE_ARRAY_COUNT(BodyNames)) ? FString(BodyNames[Index]) : FString();
		TArray<FString> Entries;
		Spec.ParseIntoArray(Entries, TEXT(";"), true);
		for (const FString& Entry : Entries)
		{
			FString Who, Rest, Slot, Pick;
			if (Entry.TrimStartAndEnd().Split(TEXT(":"), &Who, &Rest) && Rest.Split(TEXT("="), &Slot, &Pick)
				&& Who.Equals(Mine, ESearchCase::IgnoreCase) && EnsureClip(Pick.TrimStartAndEnd()))
			{
				Clips.Add(FName(*Slot.TrimStartAndEnd()), Clips.FindRef(FName(*Pick.TrimStartAndEnd())));
				UE_LOG(LogTemp, Display, TEXT("ACClipSwap: %s %s <- %s"), *Mine, *Slot, *Pick);
			}
		}
	}
	ApplyGait();
	RefreshGrip();
	const EACPose Shown = ShownPose;
	ShownPose = EACPose::Count;
	if (Shown != EACPose::Count)
	{
		PutPose(Shown, 0.0f);
	}
}

void AACFighter::LookToward(bool bOn, const FVector& World)
{
	if (UACAnimInstance* Motion = Anim())
	{
		Motion->SetLookAt(bOn, World);
	}
}

bool AACFighter::LoopClip(const FString& Name, float BlendSeconds)
{
	// A held pose that is a whole clip, looped (the kitchen's life, his note 17): until the next pose is asked for.
	UACAnimInstance* Motion = Anim();
	if (!Motion || !EnsureClip(Name))
	{
		return false;
	}
	Motion->SetPoseClip(Clips.FindRef(FName(*Name)), BlendSeconds);
	return true;
}

bool AACFighter::EnsureClip(const FString& Name)
{
	if (Clips.Contains(FName(*Name)))
	{
		return Clips.FindRef(FName(*Name)) != nullptr;
	}
	UAnimSequence* Loaded = nullptr;
	for (const FString& Folder : ClipFolders)
	{
		const FString Path = FString::Printf(TEXT("/Game/Anim/%s/A_%s.A_%s"), *Folder, *Name, *Name);
		if ((Loaded = LoadClipOnce(Path)) != nullptr)
		{
			break;
		}
	}
#if WITH_EDITOR
	if (Loaded && !Loaded->IsCompressedDataValid())
	{
		Loaded->CacheDerivedDataForCurrentPlatform();
	}
#endif
	if (Loaded)
	{
		Clips.Add(FName(*Name), Loaded);
	}
	return Loaded != nullptr;
}

UACAnimInstance* AACFighter::Anim() const
{
	return Cast<UACAnimInstance>(GetMesh()->GetAnimInstance());
}

void AACFighter::PutPose(EACPose Pose, float BlendSeconds, bool bLiving)
{
	ShownPose = Pose;
	if (UACAnimInstance* Motion = Anim())
	{
		// A stance this body has as a clip is shown as the clip, looping: a keyed stance is dead between keys.
		const TCHAR* Living = nullptr;
		const bool bSwordInHand = RightItem && SwordMesh && RightItem->GetStaticMesh() == SwordMesh;
		if (bLiving)
		{
			switch (Pose)
			{
			case EACPose::Ready: case EACPose::E_Guard:
				// a knife in the right hand: her generated guard (Vee, Kimodo, Nov 13)
				Living = bSwordInHand ? TEXT("Stance") : (HeldRight == EACHeld::KnifeForward ? TEXT("Idle_K") : nullptr);
				// P6: Clyde's own knife stance, from video (the 114: his arms hung stiff away from him on the text-to-motion guard)
				if (HeldRight == EACHeld::KnifeForward && IsPlayerControlled() && EnsureClip(TEXT("Vid_ClydeKnife")))
				{
					Living = TEXT("Vid_ClydeKnife");
				}
				break;
			case EACPose::Idle: case EACPose::G_Ready:
				// A pistol at rest: the arm carried clear of the thigh (in the plain idle the gun sinks into the leg).
				// (his grip notes, Nov 14: the rest clip carried the pistol barrel-up beside his face; for the player a drawn gun is
				// an aimed gun now, so the rest clip is the gunmen's only)
				Living = RightItem && PistolMesh && RightItem->GetStaticMesh() == PistolMesh && !IsPlayerControlled() ? TEXT("Pistol_Rest") : nullptr;
				if (HeldRight == EACHeld::KnifeForward && IsPlayerControlled() && EnsureClip(TEXT("Vid_ClydeKnife")))
				{
					Living = TEXT("Vid_ClydeKnife");   // standing with the knife: the same stance, never the stiff keyed idle
				}
				break;
			case EACPose::Preside:
				Living = TEXT("Preside");   // a body without it keeps the keyed stance
				break;
			case EACPose::Plead:
				// down on a shot leg, dragging himself away (Axon, ac.CastVid 1); a body without the clip keeps the keyed pose
				Living = Clips.Contains(TEXT("Crawl")) ? TEXT("Crawl") : nullptr;
				break;
			case EACPose::Parry: case EACPose::ParryLow: case EACPose::ParrySide: case EACPose::ParryHigh:
				// The drawn blade; or the knife in the left hand, raised across the body; or the sheath in both hands.
				Living = bSwordInHand ? TEXT("Guard") : (HeldLeft == EACHeld::Knife ? TEXT("Guard_Knife") : TEXT("Guard_Two"));
				break;
			default:
				break;
			}
		}
		// A raised pistol is always the aiming clip, in play and in the film's own shots: the keyed aim held the hand
		// thumb-down (measured by the second session on Nov 12), so the pistol hung upside down in it.
		if (Pose == EACPose::Aim || Pose == EACPose::Fire)
		{
			Living = TEXT("Pistol_Aim");
		}
		// both hands on an aimed pistol, the eyes along it (the free hand closed round the front of the grip)
		const bool bAimHold = (Pose == EACPose::Aim || Pose == EACPose::Fire) && HeldLeft == EACHeld::None
			&& RightItem && PistolMesh && RightItem->GetStaticMesh() == PistolMesh;
		Motion->SetAimHold(bAimHold, RightItem ? RightItem->GetRelativeTransform() : FTransform::Identity, LeftFistGrip);
		Motion->SetGunWrist(HeldRight == EACHeld::Pistol && RightItem && RightItem->GetStaticMesh() == PistolMesh && GunHoldFor(GetMesh()->GetSkeletalMeshAsset()),
			RightItem ? RightItem->GetRelativeTransform() : FTransform::Identity);
		// P2: anyone but the player who raises a solved pistol aims it with the arm at the player (the player aims his own,
		// ACPlayer::Tick)
		if (!IsPlayerControlled())
		{
			const bool bRaised = (Pose == EACPose::Aim || Pose == EACPose::Fire) && HeldRight == EACHeld::Pistol && RightItem && RightItem->GetStaticMesh() == PistolMesh && GunHoldFor(GetMesh()->GetSkeletalMeshAsset());
			Motion->SetAimArmAtPlayer(bRaised);
		}
		// a body standing with a pistol (at rest or aimed) keeps its head up
		Motion->SetHeadUp(RightItem && PistolMesh && RightItem->GetStaticMesh() == PistolMesh
			&& (Pose == EACPose::Aim || Pose == EACPose::Fire || Pose == EACPose::Idle || Pose == EACPose::G_Ready));
		if (bAimHold)
		{
			const TObjectPtr<UAnimSequence>* Closed = Clips.Find(TEXT("Grip_Pistol_L"));
			const TObjectPtr<UAnimSequence>* Gun = Clips.Find(TEXT("Grip_Pistol_R"));
			UAnimSequence* Solved = GunHoldFor(GetMesh()->GetSkeletalMeshAsset()) && RightItem->GetStaticMesh() == PistolMesh && EnsureClip(TEXT("GunHold_R")) ? Clips.FindRef(TEXT("GunHold_R")).Get() : nullptr;
			Motion->SetGrip(Solved ? Solved : (Gun ? Gun->Get() : nullptr), Closed ? Closed->Get() : nullptr);
		}
		else
		{
			RefreshGrip();
		}
		const TObjectPtr<UAnimSequence>* Clip = Living ? Clips.Find(Living) : nullptr;
		if (Clip && *Clip)
		{
			Motion->SetPoseClip(*Clip, BlendSeconds);
		}
		else
		{
			Motion->SetPose(PoseLibrary, static_cast<float>(Pose) / ACPoseFps, BlendSeconds, Pose == EACPose::Idle);
		}
	}
}

bool AACFighter::PlayBlow(const TCHAR* Name, float LandTime, float SecondsToLand)
{
	return PlayPaced(Name, LandTime, SecondsToLand, false, 0.14f, 0.3f);
}

bool AACFighter::PlayPaced(const TCHAR* Name, float LandTime, float SecondsToLand, bool bUpperOnly, float BlendIn, float BlendOut)
{
	UACAnimInstance* Motion = Anim();
	const TObjectPtr<UAnimSequence>* Found = Clips.Find(Name);
	if (!Motion || !Found || !*Found)
	{
		return false;
	}
	Motion->PlayAction(*Found, BlendIn, BlendOut, false, bUpperOnly, 0.0f, LandTime, SecondsToLand);
	return true;
}

bool AACFighter::PlayClip(const TCHAR* Name, float BlendIn, float BlendOut, bool bHold, bool bUpperOnly, float StartTime)
{
	UACAnimInstance* Motion = Anim();
	const TObjectPtr<UAnimSequence>* Found = Clips.Find(Name);
	if (!Motion || !Found || !*Found)
	{
		return false;
	}
	Motion->PlayAction(*Found, BlendIn, BlendOut, bHold, bUpperOnly, StartTime);
	return true;
}

void AACFighter::CheckGunHold(float DeltaSeconds)
{
	// The gun and pose pass, P3 (NOW.md): proof by numbers, in the run's own log. Whenever a pistol is out: the barrel
	// within 15 degrees of the forearm; while the arm aims, the barrel within 2 degrees of the target; the wrist bent
	// no more than a living hand bends (75 degrees between forearm and hand). A breach prints the beat and the time,
	// at most once a second per body. Not done until an unattended run prints none.
	if (CVarACGunHold.GetValueOnGameThread() == 0 || !RightItem || !PistolMesh || RightItem->GetStaticMesh() != PistolMesh
		|| !RightItem->IsVisible() || IsHidden() || HeldRight != EACHeld::Pistol || !GetMesh() || !GunHoldFor(GetMesh()->GetSkeletalMeshAsset()))
	{
		return;
	}
	GunCheckClock += DeltaSeconds;
	if (GunCheckClock < 1.0f)
	{
		return;
	}
	GunCheckClock = 0.0f;
	const USkeletalMeshComponent* Skin = GetMesh();
	const FVector Hand = Skin->GetBoneLocation(TEXT("hand_r"));
	const FVector Elbow = Skin->GetBoneLocation(TEXT("lowerarm_r"));
	const FVector Knuckle = Skin->GetBoneLocation(TEXT("middle_01_r"));
	const FVector Forearm = (Hand - Elbow).GetSafeNormal();
	const FVector Palm = (Knuckle - Hand).GetSafeNormal();
	const FTransform Gun = RightItem->GetComponentTransform();
	const FVector Barrel = Gun.TransformVectorNoScale(FVector::ZAxisVector).GetSafeNormal();
	const auto Deg = [](const FVector& A, const FVector& B) { return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A, B), -1.0f, 1.0f))); };
	const float BarrelForearm = Deg(Barrel, Forearm);
	const float Wrist = Deg(Forearm, Palm);
	// The aim, measured against the target the arm was solved for in this pose (the solve's own record): a body whose pose is
	// not re-evaluated every frame (the 114's figures) lags behind a moving Clyde, and that lag is reported, not counted.
	float BarrelTarget = -1.0f, Lag = -1.0f;
	const UACAnimInstance* Motion = Anim();
	if (Motion && Motion->IsArmAiming())
	{
		Lag = Deg(Barrel, (Motion->ArmAimTarget() - Gun.GetLocation()).GetSafeNormal());
		const int32 HandIndex = Skin->GetBoneIndex(TEXT("hand_r"));
		if (HandIndex != INDEX_NONE && Motion->DbgSolveStartDeg >= 0.0f)
		{
			const FTransform GunCS = RightItem->GetRelativeTransform() * Skin->GetBoneTransform(HandIndex, FTransform::Identity);
			const FVector BarrelCS = GunCS.GetRotation().RotateVector(FVector::ZAxisVector).GetSafeNormal();
			BarrelTarget = Deg(BarrelCS, (Motion->DbgTargetCS - GunCS.GetLocation()).GetSafeNormal());
		}
		else
		{
			BarrelTarget = Lag;
		}
	}
	if (BarrelForearm > 15.0f || Wrist > 75.0f || BarrelTarget > 2.0f)
	{
		int32 Beat = -1;
		if (const AACGameMode* Mode = GetWorld()->GetAuthGameMode<AACGameMode>(); Mode && Mode->GetDirector())
		{
			Beat = static_cast<int32>(Mode->GetDirector()->GetBeat());
		}
		UE_LOG(LogTemp, Warning, TEXT("GUNCHECK %s beat=%d t=%.1f barrel_forearm=%.1f wrist=%.1f barrel_target=%.1f lag=%.1f mesh=%s"),
			*GetName(), Beat, GetWorld()->GetTimeSeconds(), BarrelForearm, Wrist, BarrelTarget, Lag,
			GetMesh()->GetSkeletalMeshAsset() ? *GetMesh()->GetSkeletalMeshAsset()->GetName() : TEXT("?"));
	}
}

static TAutoConsoleVariable<FString> CVarPistolTurn(TEXT("ac.PistolTurn"), TEXT("0 0"),
	TEXT("A last turn of the pistol in the hand, degrees 'about-Y about-Z', on top of the grip set from the hand's own bones. Next Hold."));

static TAutoConsoleVariable<int32> CVarFigureLook(
	TEXT("ac.FigureLook"), 1,
	TEXT("1 (his note 19, Nov 13 night): every body matte, the ink outline, the eyes glowing faintly; 0: the bodies' own imported materials. Play start."));
static TAutoConsoleVariable<float> CVarOutlineCm(
	TEXT("ac.OutlineCm"), 0.3f,   // 0.6 drew a thick rope round the hair (his second play)
	TEXT("The figures' ink outline, cm thick (0: none). Play start."));
static TAutoConsoleVariable<float> CVarEyeGlow(
	TEXT("ac.EyeGlow"), 60.0f,   // his note 5, Nov 14: at 4 the film's exposure (mid grey at 5) swallowed it
	TEXT("How brightly the eyes glow (base colour x this, in a 1.4 cm sphere round each eye; 0: not at all)."));
static TAutoConsoleVariable<float> CVarEyeRadius(TEXT("ac.EyeRadius"), 2.2f, TEXT("The eyes' glow, cm round each eye: only the white of the eye lights (the glow is the base colour times ac.EyeGlow), so a wide sphere is safe on the black masks."));
static TAutoConsoleVariable<float> CVarFigureCrush(TEXT("ac.FigureCrush"), 1.0f, TEXT("How far the figures' darks are crushed toward black (a power on the base colour; 1: as painted). Nov 14, his notes 3 and 8: 1, only the skin is ink (the material's InkLo/InkHi), the clothes keep their colour."));
static TAutoConsoleVariable<float> CVarEyeUp(TEXT("ac.EyeUp"), 7.5f, TEXT("The eyes, cm above the head bone (the body standing)."));
static TAutoConsoleVariable<float> CVarEyeFwd(TEXT("ac.EyeFwd"), 9.0f, TEXT("The eyes, cm in front of the head bone."));
static TAutoConsoleVariable<float> CVarEyeSide(TEXT("ac.EyeSide"), 3.2f, TEXT("Each eye, cm to the side of the middle."));
static TAutoConsoleVariable<float> CVarGloveInk(TEXT("ac.GloveInk"), 1.0f,
	TEXT("P7 (his yes, Nov 14): Clyde's black glove reads by a grey line on the edges of its fingers and knuckles. Its strength (0: none, the glove as black as before; 2: twice as bright)."));

void AACFighter::ApplyFigureLook()
{
	USkeletalMeshComponent* BodyMesh = GetMesh();
	FigureSlots.Reset();
	bEyesPlaced = false;
	EyesSettle = 0.0f;
	if (!BodyMesh || CVarFigureLook.GetValueOnGameThread() == 0)
	{
		return;
	}
	// found each time, never kept: a script that rebuilds these materials left a kept pointer dangling (a crash, Nov 14)
	UMaterialInterface* Matte = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Look/Figure/M_FigureMatte.M_FigureMatte"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UMaterialInterface* Ink = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Look/Figure/M_FigureOutline.M_FigureOutline"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Matte)
	{
		return;
	}
	// Each slot keeps its own pictures (the importer's glTF instance: BaseColorTexture, NormalTexture); its metal,
	// gloss and any light it gave are dropped.
	BodyMesh->EmptyOverrideMaterials();
	for (int32 Slot = 0; Slot < BodyMesh->GetNumMaterials(); ++Slot)
	{
		UMaterialInterface* Own = BodyMesh->GetMaterial(Slot);
		UTexture* Base = nullptr;
		UTexture* Normal = nullptr;
		if (Own)
		{
			Own->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("BaseColorTexture")), Base);
			Own->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("NormalTexture")), Normal);
		}
		if (!Base)
		{
			continue;   // a slot with no picture of its own (a held thing's, a plain colour) keeps its material
		}
		UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(Matte, this);
		Made->SetTextureParameterValue(TEXT("BaseTex"), Base);
		if (Normal)
		{
			Made->SetTextureParameterValue(TEXT("NormalTex"), Normal);
		}
		Made->SetScalarParameterValue(TEXT("EyeGlow"), CVarEyeGlow.GetValueOnGameThread());
		// the judge's cloth lifted (his second play: "far too dark compared to the original"); everyone else's as painted
		// (lifting them greyed Clyde's black hair)
		Made->SetScalarParameterValue(TEXT("ClothLift"), Body == EACBody::Judge ? 3.5f : 0.0f);
		BodyMesh->SetMaterial(Slot, Made);
		FigureSlots.Add(Made);
	}
	if (Ink && CVarOutlineCm.GetValueOnGameThread() > 0.0f)
	{
		UMaterialInstanceDynamic* Line = UMaterialInstanceDynamic::Create(Ink, this);
		Line->SetScalarParameterValue(TEXT("OutlineCm"), CVarOutlineCm.GetValueOnGameThread());
		BodyMesh->SetOverlayMaterial(Line);
	}
	else
	{
		BodyMesh->SetOverlayMaterial(nullptr);
	}
}

void AACFighter::UpdateEyes()
{
	if (FigureSlots.Num() == 0)
	{
		return;
	}
	USkeletalMeshComponent* BodyMesh = GetMesh();
	const int32 Head = BodyMesh ? BodyMesh->GetBoneIndex(TEXT("head")) : INDEX_NONE;
	if (Head == INDEX_NONE)
	{
		return;
	}
	const FTransform HeadNow = BodyMesh->GetBoneTransform(Head);
	if (!bEyesPlaced)
	{
		// Placed once, a moment after the body is set (standing in its first pose): from the head, in the body's own
		// facing (up, forward and to each side), then kept in the head's frame so they turn with it.
		EyesSettle += GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.0f;
		if (EyesSettle < 0.3f)
		{
			return;
		}
		const FVector Ahead = GetActorForwardVector();
		const FVector Side = GetActorRightVector();
		const FVector Middle = HeadNow.GetLocation() + FVector(0, 0, CVarEyeUp.GetValueOnGameThread()) + Ahead * CVarEyeFwd.GetValueOnGameThread();
		EyeInHeadL = HeadNow.InverseTransformPosition(Middle - Side * CVarEyeSide.GetValueOnGameThread());
		EyeInHeadR = HeadNow.InverseTransformPosition(Middle + Side * CVarEyeSide.GetValueOnGameThread());
		bEyesPlaced = true;
	}
	const FVector L = HeadNow.TransformPosition(EyeInHeadL);
	const FVector R = HeadNow.TransformPosition(EyeInHeadR);
	// Review three's R4: the eyes are the tell. As a blow commits they flare to six times their glow and settle back
	// over a quarter of a second, still bright until it lands. (EyesLit: the 114 lane's own dimming.)
	const float TellAge = GlintAt > 0.0 ? static_cast<float>(FPlatformTime::Seconds() - GlintAt) : -1.0f;
	const float Glow = CVarEyeGlow.GetValueOnGameThread() * EyesLit * (TellAge >= 0.0f ? 2.0f + 4.0f * FMath::Exp(-TellAge / 0.25f) : 1.0f);
	// P7: the glove's line, in a sphere round each of Clyde's hands (three quarters of the way from the wrist to the
	// middle knuckle: the palm's middle), nobody else's. Far away is none.
	const float GloveInk = Body == EACBody::Accused ? CVarGloveInk.GetValueOnGameThread() : 0.0f;
	FVector HandAt[2] = { FVector(0.0, 0.0, -100000.0), FVector(0.0, 0.0, -100000.0) };
	if (GloveInk > 0.0f)
	{
		static const FName Wrists[2] = { TEXT("hand_l"), TEXT("hand_r") };
		static const FName Knuckles[2] = { TEXT("middle_01_l"), TEXT("middle_01_r") };
		for (int32 Side = 0; Side < 2; ++Side)
		{
			if (BodyMesh->GetBoneIndex(Wrists[Side]) != INDEX_NONE && BodyMesh->GetBoneIndex(Knuckles[Side]) != INDEX_NONE)
			{
				HandAt[Side] = FMath::Lerp(BodyMesh->GetBoneLocation(Wrists[Side]), BodyMesh->GetBoneLocation(Knuckles[Side]), 0.75f);
			}
		}
	}
	for (UMaterialInstanceDynamic* Slot : FigureSlots)
	{
		if (Slot)
		{
			Slot->SetVectorParameterValue(TEXT("HandL"), FLinearColor(HandAt[0].X, HandAt[0].Y, HandAt[0].Z, 1.0f));
			Slot->SetVectorParameterValue(TEXT("HandR"), FLinearColor(HandAt[1].X, HandAt[1].Y, HandAt[1].Z, 1.0f));
			Slot->SetScalarParameterValue(TEXT("GloveInk"), GloveInk);
			Slot->SetVectorParameterValue(TEXT("EyeL"), FLinearColor(L.X, L.Y, L.Z, 1.0f));
			Slot->SetVectorParameterValue(TEXT("EyeR"), FLinearColor(R.X, R.Y, R.Z, 1.0f));
			Slot->SetScalarParameterValue(TEXT("EyeGlow"), Glow);
			Slot->SetScalarParameterValue(TEXT("EyeRadius"), CVarEyeRadius.GetValueOnGameThread());
			Slot->SetScalarParameterValue(TEXT("Crush"), CVarFigureCrush.GetValueOnGameThread());
		}
	}
}

void AACFighter::KickRecoil(float Amount)
{
	if (UACAnimInstance* Motion = Anim())
	{
		Motion->KickRecoil(Amount);
	}
}

void AACFighter::StopClip(float BlendOut)
{
	if (UACAnimInstance* Motion = Anim())
	{
		Motion->StopAction(BlendOut);
	}
}

/** How long a body takes to reach a key. A blow or a guard must be there almost at once (the game's timing
 *  is counted in hundredths); a wind-up is a movement the eye should see being made. */
static float ACBlendFor(EACPose Pose)
{
	switch (Pose)
	{
	case EACPose::Parry: case EACPose::ParryLow: case EACPose::ParrySide: case EACPose::ParryHigh:
	case EACPose::Deflect: case EACPose::DeflectLow: case EACPose::DeflectSide: case EACPose::DeflectHigh:
		return 0.06f;
	case EACPose::E_Strike: case EACPose::E_HeavyStrike: case EACPose::E_SweepStrike: case EACPose::E_ThrustStrike:
	case EACPose::E_Clash: case EACPose::E_SweepClash: case EACPose::E_ThrustClash: case EACPose::E_HeavyClash:
	case EACPose::Riposte: case EACPose::Fire:
		return 0.07f;
	case EACPose::E_Tell: case EACPose::E_SweepTell: case EACPose::E_ThrustTell: case EACPose::E_HeavyTell:
		return 0.12f;
	case EACPose::E_Windup: case EACPose::E_SweepWindup: case EACPose::E_ThrustWindup:
		return 0.26f;
	case EACPose::E_HeavyWindup: case EACPose::Draw: case EACPose::Plead: case EACPose::Down: case EACPose::E_Broken:
		return 0.34f;
	default:
		return 0.18f;
	}
}

void AACFighter::BeginPlay()
{
	Super::BeginPlay();
	// The generated pistol and gavel (Rodin, fitted by the second session to the handle point and lengths of the
	// box-built ones they replace). Loaded here, not in the constructor: a script imports them.
	if (UStaticMesh* Found = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/Held/Pistol/StaticMeshes/SM_HeldPistol.SM_HeldPistol"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		PistolMesh = Found;
	}
	// Clyde's own pistol, made by the human (Handoff/held/meshes/PistolClyde.glb, Nov 12; imported Nov 13, after he asked
	// "I made a special gun for Clyde, where is it?"). Same grip frame as the generated one.
	if (Body == EACBody::Accused)
	{
		if (UStaticMesh* Found = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/Held/PistolClyde/PistolClyde/StaticMeshes/PistolClyde.PistolClyde"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			PistolMesh = Found;
		}
	}
	if (UStaticMesh* Found = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/Held/Gavel/StaticMeshes/SM_HeldGavel.SM_HeldGavel"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		GavelMesh = Found;
	}
	KnifeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/Held/Knife_Reverse/StaticMeshes/SM_HeldKnife.SM_HeldKnife"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	KnifeForwardMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/Held/Knife_Forward/StaticMeshes/SM_HeldKnifeFwd.SM_HeldKnifeFwd"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	// the indictment the judge reads from (Handoff/held/scripts/make_paper.py, modelled by script)
	PaperMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/Held/Paper/StaticMeshes/SM_HeldPaper.SM_HeldPaper"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	ShownPose = EACPose::Count;
	SetBody(Body);
}

void AACFighter::ShowPose(EACPose Pose)
{
	if (bPoseLocked || Pose == EACPose::Count)
	{
		return;
	}
	if (UACAnimInstance* Motion = Anim())
	{
		Motion->SetStride(false, false);   // a pose asked for by name is stood in, not walked in
	}
	if (Pose != ShownPose)
	{
		PutPose(Pose, ACBlendFor(Pose));
	}
}

void AACFighter::LockPose(EACPose Pose, bool bMoveToIt)
{
	// Set every frame while staged, so a pose that was just baked again shows at once.
	bPoseLocked = true;
	if (UACAnimInstance* Motion = Anim())
	{
		Motion->SetStride(false, false);
	}
	// At a cut the body is simply found in its pose. Inside a held shot it moves there.
	if (Pose != ShownPose)
	{
		PutPose(Pose, bMoveToIt ? ACBlendFor(Pose) * 1.5f : 0.0f, false);
	}
}

void AACFighter::ShowStride(EACPose First, int32 Count, float CmPerKey, float DeltaSeconds)
{
	if (bPoseLocked)
	{
		return;
	}
	StrideDistance += GetVelocity().Size2D() * DeltaSeconds;
	const int32 Step = FMath::FloorToInt(StrideDistance / FMath::Max(CmPerKey, 1.0f)) % FMath::Max(Count, 1);
	if (Step != LastStrideStep)
	{
		LastStrideStep = Step;
		OnStrideKey(Step, Count);
	}
	// The stance above the hips is the first key (a guard, a raised pistol); a plain walk has none.
	const bool bStance = First != EACPose::Walk0;
	UACAnimInstance* Motion = Anim();
	if (Motion && Motion->CanWalk())
	{
		Motion->SetStride(true, bStance);
		Motion->SetCarry(LeftItem && LeftItem->GetStaticMesh() != nullptr);
		const EACPose Layer = bStance ? First : EACPose::Idle;
		if (Layer != ShownPose)
		{
			PutPose(Layer, 0.18f);
		}
	}
	else
	{
		// No walking clips for this body: step through the old keys, blended.
		const EACPose Key = static_cast<EACPose>(static_cast<int32>(First) + Step);
		if (Key != ShownPose)
		{
			PutPose(Key, 0.12f);
		}
	}
}

UStaticMesh* AACFighter::MeshFor(EACHeld Held) const
{
	switch (Held)
	{
	case EACHeld::Sword: return SwordMesh;
	case EACHeld::SheathedSword: return SheathedSwordMesh;
	case EACHeld::Pistol: return PistolMesh;
	case EACHeld::Gavel: return GavelMesh;
	case EACHeld::Knife: return KnifeMesh ? KnifeMesh : SheathedSwordMesh;   // a project without the knife yet: the sheathed sword stands in
	case EACHeld::KnifeForward: return KnifeForwardMesh ? KnifeForwardMesh : SwordMesh;
	case EACHeld::Paper: return PaperMesh;
	default: return nullptr;
	}
}

void AACFighter::RefreshGrip()
{
	static const TCHAR* Things[] = { TEXT(""), TEXT("Sword"), TEXT("Sheath"), TEXT("Pistol"), TEXT("Gavel"), TEXT("Knife"), TEXT("Knife"), TEXT("Paper") };   // by EACHeld
	const auto Curl = [this](EACHeld Held, const TCHAR* Hand) -> UAnimSequence*
	{
		if (Held == EACHeld::None)
		{
			// The judge's clips were made for another body and leave his empty hand splayed and crooked (the human, Nov 13:
			// "some of his hands still look insane"): an empty hand of his rests in the light hinge curl of his page hand.
			// So does any body given a rest curl of its own (Axon, Nov 13: his free hand's fingers were the old brother's
			// clip fingers on his new bones, hooked and splayed on his entrance).
			{
				// a candidate rest curl (Vee's, Nov 13 evening: her empty left hand bent two fingertips backwards), shown only
				// with ac.CandRest 1 until the human has picked it
				if (CVarCandRest.GetValueOnGameThread() != 0)
				{
					if (const TObjectPtr<UAnimSequence>* Cand = Clips.Find(FName(*FString::Printf(TEXT("Cand_Grip_Rest_%s"), Hand))))
					{
						return *Cand;
					}
				}
				if (const TObjectPtr<UAnimSequence>* Rest = Clips.Find(FName(*FString::Printf(TEXT("Grip_Rest_%s"), Hand))))
				{
					return *Rest;
				}
			}
			return nullptr;
		}
		// the knives' solved curls (P5), for a body that has the hold
		if (Held == EACHeld::Knife && FCString::Strcmp(Hand, TEXT("L")) == 0 && KnifeHoldFor(GetMesh()->GetSkeletalMeshAsset(), true) && EnsureClip(TEXT("KnifeHold_L")))
		{
			return Clips.FindRef(TEXT("KnifeHold_L")).Get();
		}
		if (Held == EACHeld::KnifeForward && FCString::Strcmp(Hand, TEXT("R")) == 0 && KnifeHoldFor(GetMesh()->GetSkeletalMeshAsset(), false) && EnsureClip(TEXT("KnifeHold_R")))
		{
			return Clips.FindRef(TEXT("KnifeHold_R")).Get();
		}
		// a candidate knife curl solved on Vee's own bones (Nov 13: the first-day wife's curl only hooked her fingers
		// forward, the handle sat in her palm with the fingers past it), shown with ac.CandKnife 1 until picked
		if (Held == EACHeld::KnifeForward && FCString::Strcmp(Hand, TEXT("R")) == 0 && CVarCandKnife.GetValueOnGameThread() != 0)
		{
			if (const TObjectPtr<UAnimSequence>* Cand = Clips.Find(TEXT("Grip_Knife_R_V3")))
			{
				return *Cand;
			}
		}
		// the pistol's solved curl (the gun and pose pass), for a body that has its hold
		if (Held == EACHeld::Pistol && FCString::Strcmp(Hand, TEXT("R")) == 0 && GunHoldFor(GetMesh()->GetSkeletalMeshAsset()) && EnsureClip(TEXT("GunHold_R")))
		{
			return Clips.FindRef(TEXT("GunHold_R")).Get();
		}
		// A body without this thing's own curl closes its hand as on a pistol: closed beats open.
		for (const TCHAR* Thing : { Things[static_cast<int32>(Held)], TEXT("Pistol") })
		{
			if (const TObjectPtr<UAnimSequence>* Found = Clips.Find(FName(*FString::Printf(TEXT("Grip_%s_%s"), Thing, Hand))))
			{
				return *Found;
			}
		}
		return nullptr;
	};
	if (UACAnimInstance* Motion = Anim())
	{
		Motion->SetKnifeWrist(HeldRight == EACHeld::KnifeForward);
		Motion->SetGrip(Curl(HeldRight, TEXT("R")), Curl(HeldLeft, TEXT("L")));
	}
}

void AACFighter::Limp(bool bOn)
{
	UAnimSequence* Drag = Clips.FindRef(TEXT("Crawl"));
	if (!Drag || bOn == bLimping)
	{
		return;
	}
	if (bOn)
	{
		UnlimpedGait = PlainGait;
		PlainGait.Walk[0] = Drag;
		PlainGait.WalkSpeed = 58.0f;   // the limp's own steps (CrawlTo's pace)
	}
	else
	{
		PlainGait = UnlimpedGait;
	}
	bLimping = bOn;
	ApplyGait();
}

void AACFighter::ApplyGait()
{
	if (UACAnimInstance* Motion = Anim())
	{
		Motion->SetGait(HeldRight == EACHeld::KnifeForward && KnifeGait.IsUsable() ? KnifeGait : PlainGait);
	}
}

void AACFighter::Hold(EACHeld Right, EACHeld Left)
{
	HeldRight = Right;
	HeldLeft = Left;
	ApplyGait();
	RightItem->SetStaticMesh(MeshFor(Right));
	if (!RightItemGrip.Equals(FTransform::Identity))
	{
		RightItem->SetRelativeTransform(RightItemGrip);
	}
	const FGunHold* Solved = Right == EACHeld::Pistol && GetMesh() ? GunHoldFor(GetMesh()->GetSkeletalMeshAsset()) : nullptr;
	if (Solved)
	{
		// the hold solved for this body's own hand round this gun: fixed in the hand, never turned in it
		RightItem->SetRelativeTransform(FTransform(Solved->Rot, Solved->Pos));
		PistolGripRel = RightItem->GetRelativeTransform();
	}
	else if (Right == EACHeld::Pistol && GetMesh() && GetMesh()->GetSkeletalMeshAsset())
	{
		// His notes 10, 24, 31, 42 and his second play (Nov 14): "no idea how to hold a gun". Both pistols are built with
		// the barrel along their Z and the grip along -X; the hand's grip frame is a sword's. Now the pistol is set from
		// this hand's own bones: the barrel along the line from the wrist to the knuckles, the grip across the fist from
		// the index knuckle toward the little finger's, its middle where the fist closes (the fitted grip point).
		const FReferenceSkeleton& Ref = GetMesh()->GetSkeletalMeshAsset()->GetRefSkeleton();
		const auto InModel = [&Ref](const TCHAR* Bone) -> TOptional<FTransform>
		{
			int32 Index = Ref.FindBoneIndex(Bone);
			if (Index == INDEX_NONE)
			{
				return TOptional<FTransform>();
			}
			FTransform Out = Ref.GetRefBonePose()[Index];
			for (Index = Ref.GetParentIndex(Index); Index != INDEX_NONE; Index = Ref.GetParentIndex(Index))
			{
				Out = Out * Ref.GetRefBonePose()[Index];
			}
			return Out;
		};
		const TOptional<FTransform> HandT = InModel(TEXT("hand_r"));
		const TOptional<FTransform> IndexT = InModel(TEXT("index_01_r"));
		const TOptional<FTransform> PinkyT = InModel(TEXT("pinky_01_r"));
		if (HandT && IndexT && PinkyT)
		{
			const FVector Index = HandT->InverseTransformPosition(IndexT->GetLocation());
			const FVector Pinky = HandT->InverseTransformPosition(PinkyT->GetLocation());
			const FVector Along = ((Index + Pinky) * 0.5f).GetSafeNormal();                  // wrist to knuckles: the barrel
			const FVector Across = (Pinky - Index - Along * FVector::DotProduct(Pinky - Index, Along)).GetSafeNormal();   // down the grip
			FQuat Turn = FRotationMatrix::MakeFromXZ(-Across, Along).ToQuat();   // the mesh's -X down the grip, its Z out along the barrel
			TArray<FString> Extra;
			CVarPistolTurn.GetValueOnGameThread().ParseIntoArray(Extra, TEXT(" "));
			if (Extra.Num() >= 2)
			{
				Turn = Turn * FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(FCString::Atof(*Extra[1]))) * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(FCString::Atof(*Extra[0])));
			}
			const FVector GripMiddle(-5.0f, 0.0f, 0.5f);   // halfway down the grip, in the pistol's own space
			RightItem->SetRelativeRotation(Turn);
			RightItem->SetRelativeLocation(RightItemGrip.GetLocation() - Turn.RotateVector(GripMiddle));
			PistolGripRel = RightItem->GetRelativeTransform();
		}
	}
	if (Right == EACHeld::KnifeForward && CVarCandKnife.GetValueOnGameThread() != 0 && Clips.Contains(TEXT("Grip_Knife_R_V3")))
	{
		// the handle inside the loop the candidate curl makes (hand space, cm), not in the palm
		TArray<FString> Parts;
		CVarKnifeGrip.GetValueOnGameThread().ParseIntoArray(Parts, TEXT(" "));
		if (Parts.Num() == 3)
		{
			RightItem->SetRelativeLocation(FVector(FCString::Atof(*Parts[0]), FCString::Atof(*Parts[1]), FCString::Atof(*Parts[2])));
		}
		// Her generated-video clips were performed with a reverse grip (blade out of the bottom of the fist,
		// Handoff/anim/vidmo/INSTALL.md): with ac.VeeVid 1 the knife is turned half round about the palm's normal.
		if (CVarVeeVid.GetValueOnGameThread() != 0)
		{
			TArray<FString> Turn;
			CVarVeeReverse.GetValueOnGameThread().ParseIntoArray(Turn, TEXT(" "));
			const FVector Axis = Turn.Num() == 3 ? FVector(FCString::Atof(*Turn[0]), FCString::Atof(*Turn[1]), FCString::Atof(*Turn[2])).GetSafeNormal() : FVector::YAxisVector;
			RightItem->SetRelativeRotation(FQuat(Axis, PI) * RightItem->GetRelativeRotation().Quaternion());
		}
	}
	LeftItem->SetStaticMesh(MeshFor(Left));
	LeftItem->SetRelativeTransform(Left == EACHeld::Paper ? LeftPaperGrip : LeftFistGrip);
	// P5 of the gun and pose pass: the knives' solved holds, the handle in the fist and the guard clear of it
	if (const FKnifeHold* K = Left == EACHeld::Knife && GetMesh() ? KnifeHoldFor(GetMesh()->GetSkeletalMeshAsset(), true) : nullptr)
	{
		LeftItem->SetRelativeTransform(FTransform(K->Rot, K->Pos));
	}
	if (const FKnifeHold* K = Right == EACHeld::KnifeForward && GetMesh() ? KnifeHoldFor(GetMesh()->GetSkeletalMeshAsset(), false) : nullptr)
	{
		RightItem->SetRelativeTransform(FTransform(K->Rot, K->Pos));
	}
	RefreshGrip();
	// What is in the hands decides which stance clip a pose means: show the current pose again.
	if (!bPoseLocked && ShownPose != EACPose::Count)
	{
		PutPose(ShownPose, 0.2f);
	}
}

namespace
{
	/** The long axis of a held thing in its own space, pointing from the end the hand is nearer to the far end;
	 *  the far end itself; and how thick the thing is there. */
	bool HeldAxis(const UStaticMeshComponent* Item, const FVector& HandWorld, FVector& OutFarEnd, FVector& OutAxis, float& OutRadius)
	{
		if (!Item || !Item->GetStaticMesh())
		{
			return false;
		}
		const FBox Box = Item->GetStaticMesh()->GetBoundingBox();
		const FVector Size = Box.GetSize();
		const int32 Long = Size.X >= Size.Y && Size.X >= Size.Z ? 0 : (Size.Y >= Size.Z ? 1 : 2);
		FVector Axis = FVector::ZeroVector;
		Axis[Long] = 1.0;
		const FVector Centre = Box.GetCenter();
		const FVector Grip = Item->GetComponentTransform().InverseTransformPosition(HandWorld);
		const FVector A = Centre + Axis * Size[Long] * 0.5, B = Centre - Axis * Size[Long] * 0.5;
		const bool bAFar = FVector::DistSquared(A, Grip) > FVector::DistSquared(B, Grip);
		OutFarEnd = bAFar ? A : B;
		OutAxis = bAFar ? Axis : -Axis;
		OutRadius = 0.5f * static_cast<float>(FMath::Max(Size[(Long + 1) % 3], Size[(Long + 2) % 3])) * static_cast<float>(Item->GetComponentScale().GetAbsMax());
		return true;
	}
}

float AACFighter::RightThingRadius() const
{
	FVector Far, Axis;
	float Radius = 4.0f;
	HeldAxis(RightItem, GetMesh()->GetBoneLocation(TEXT("hand_r")), Far, Axis, Radius);
	return Radius;
}

void AACFighter::PlantFeet(float DeltaSeconds)
{
	// His note 23 (Nov 14): Vee floated over the bedroom floor. Measured: her lower ball joint 8 to 14 cm over the floor
	// in most frames of the fight (2.2 cm when she stands in her rest pose), 3 cm in a few: her clips carry the body at
	// different heights. So each frame the body settles until the lower foot is on the floor, never more than 10 cm.
	USkeletalMeshComponent* BodyMesh = GetMesh();
	if (!BodyMesh || BodyMesh->GetBoneIndex(TEXT("ball_l")) == INDEX_NONE || !GetCapsuleComponent())
	{
		return;
	}
	float Want = 0.0f;
	if (!GetCharacterMovement() || !GetCharacterMovement()->IsFalling())
	{
		const float Low = FMath::Min(BodyMesh->GetSocketLocation(TEXT("ball_l")).Z, BodyMesh->GetSocketLocation(TEXT("ball_r")).Z);
		const float Floor = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		Want = FMath::Clamp(PlantSunk + (Low - Floor - 2.4f), 0.0f, 14.0f);   // measured: 8-10 cm of float in most frames
	}
	const float Was = PlantSunk;
	PlantSunk = FMath::FInterpTo(PlantSunk, Want, DeltaSeconds, 10.0f);
	BodyMesh->AddRelativeLocation(FVector(0.0f, 0.0f, Was - PlantSunk));
}

FVector AACFighter::RightThingHead() const
{
	FVector Far, Axis;
	float Radius = 4.0f;
	if (!RightItem || !HeldAxis(RightItem, GetMesh()->GetBoneLocation(TEXT("hand_r")), Far, Axis, Radius))
	{
		return FVector::ZeroVector;
	}
	return RightItem->GetComponentTransform().TransformPosition(Far);
}

void AACFighter::RestRightThing(const FVector& HeadAt, const FVector& TowardHand, float Tilt, float Weight)
{
	UACAnimInstance* Arms = Anim();
	FVector Far, Axis;
	float Radius = 0.0f;
	const int32 Bone = GetMesh()->GetBoneIndex(TEXT("hand_r"));
	if (!Arms || Bone == INDEX_NONE || Weight <= 0.0f || !HeldAxis(RightItem, GetMesh()->GetBoneLocation(TEXT("hand_r")), Far, Axis, Radius))
	{
		if (Arms)
		{
			Arms->PinHand(true, FTransform::Identity, 0.0f, false);
		}
		return;
	}
	const FTransform HandNow = GetMesh()->GetBoneTransform(Bone);
	// the thing as the grip holds it (not as it was last rolled below: that fed back)
	const FTransform ItemNow = (HeldRight == EACHeld::Gavel && !RightItemGrip.Equals(FTransform::Identity)) ? RightItemGrip * HandNow : RightItem->GetComponentTransform();
	// The thing as it should lie: its far end on the point, its length back toward the hand, tipped up by Tilt.
	FVector Back = TowardHand.GetSafeNormal2D();
	Back = (Back * (1.0f - 0.85f * Tilt) - FVector::UpVector * Tilt).GetSafeNormal();   // the head rises: the handle points down from it
	const FVector AxisNow = ItemNow.TransformVectorNoScale(-Axis).GetSafeNormal();        // from the far end back to the hand, now
	FQuat Turn = FQuat::FindBetweenNormals(AxisNow, Back) * ItemNow.GetRotation();
	FTransform ItemWanted(Turn, FVector::ZeroVector, ItemNow.GetScale3D());
	ItemWanted.SetLocation(HeadAt - ItemWanted.TransformVector(Far));
	// The hand that puts it there: the thing sits in the hand the same way wherever the hand is.
	const FTransform ItemInHand = ItemNow.GetRelativeTransform(HandNow);
	FTransform HandWanted = ItemInHand.Inverse() * ItemWanted;
	HandWanted.SetScale3D(FVector::OneVector);
	Arms->PinHand(true, HandWanted, Weight, true);
	if (HeldRight == EACHeld::Gavel)
	{
		// His second play (Nov 14): "the gavel is still being struck from its side". The head is rolled about the handle
		// until a face meets the block; the roll is the gavel's own, turning in the fist, never the hand's (rolling the
		// hand turned his whole arm over).
		const FVector HeadAxis = Turn.RotateVector(FVector::UpVector);   // the head's own axis is the model's Z
		FVector WantAxis = (FVector::UpVector - Back * FVector::DotProduct(FVector::UpVector, Back)).GetSafeNormal();
		if (FVector::DotProduct(HeadAxis, WantAxis) < 0.0f)
		{
			WantAxis = -WantAxis;   // either face strikes: the smaller roll
		}
		const FVector HeadFlat = (HeadAxis - Back * FVector::DotProduct(HeadAxis, Back)).GetSafeNormal();
		FTransform Rolled = ItemWanted;
		if (!HeadFlat.IsNearlyZero() && !WantAxis.IsNearlyZero())
		{
			const FQuat Roll = FQuat::FindBetweenNormals(HeadFlat, WantAxis);
			Rolled.SetRotation(Roll * ItemWanted.GetRotation());
			Rolled.SetLocation(HeadAt + Roll.RotateVector(ItemWanted.GetLocation() - HeadAt));
		}
		RightItem->SetRelativeTransform(Rolled.GetRelativeTransform(HandWanted));
	}
}

void AACFighter::RestLeftHand(const FVector& At, float Weight)
{
	if (UACAnimInstance* Arms = Anim())
	{
		Arms->PinHand(false, FTransform(FQuat::Identity, At), Weight, false);
	}
}

void AACFighter::RestLeftThing(const FTransform& Wanted, float Weight)
{
	UACAnimInstance* Arms = Anim();
	if (!Arms)
	{
		return;
	}
	// The thing sits in the hand the same way wherever the hand is: the hand is the thing's place less the grip.
	FTransform HandWanted = LeftItem->GetRelativeTransform().Inverse() * Wanted;
	HandWanted.SetScale3D(FVector::OneVector);
	Arms->PinHand(false, HandWanted, Weight, true);
}

FVector AACFighter::RightItemPoint(float Along, float Forward) const
{
	return RightItem->GetComponentTransform().TransformPosition(FVector(Along, 0, Forward));
}

FVector AACFighter::LeftItemPoint(float Along, float Forward) const
{
	return LeftItem->GetComponentTransform().TransformPosition(FVector(Along, 0, Forward));
}

void AACFighter::Grunt(const TCHAR* What, float Volume, float Chance)
{
	// Nov 13: 23 grunts were generated in each fighter's voice and none was ever played ("the combat sounds and feels
	// very empty"). The faceless have three, for anything.
	// Not every time, and never two within a second and a half (the human: "the grunts are great but sometimes a bit much").
	const double GruntNow = FPlatformTime::Seconds();
	if (FMath::FRand() > Chance || GruntNow - LastGrunt < 1.5)
	{
		return;
	}
	LastGrunt = GruntNow;
	const TCHAR* Who = Body == EACBody::Accused ? TEXT("clyde") : Body == EACBody::Wife ? TEXT("vee") : Body == EACBody::Brother ? TEXT("axon")
		: Body == EACBody::Faceless ? TEXT("faceless") : nullptr;
	if (!Who)
	{
		return;
	}
	TArray<FName, TInlineAllocator<4>> Takes;
	const bool bFaceless = Body == EACBody::Faceless;
	const FName Plain(*FString::Printf(TEXT("gr_%s_%s"), Who, What));
	if (!bFaceless && UACSoundBank::Exists(this, Plain))
	{
		Takes.Add(Plain);
	}
	for (int32 Index = 1; Index <= 3; ++Index)
	{
		const FName Take(bFaceless ? *FString::Printf(TEXT("gr_faceless_%d"), Index) : *FString::Printf(TEXT("gr_%s_%s_%d"), Who, What, Index));
		if (UACSoundBank::Exists(this, Take))
		{
			Takes.Add(Take);
		}
	}
	if (Takes.Num() > 0)
	{
		UACSoundBank::Play(this, Takes[FMath::RandRange(0, Takes.Num() - 1)], Volume, 1.0f, 0.04f);
	}
}

void AACFighter::Footfalls(bool bAllowed, float Volume, float Pitch)
{
	// Nov 13, the human: "walk and run sfx don't match the footsteps" (twice). They were paced by a count of keys, not by
	// the clip; then by the ball of the foot, which lands after the heel. Now the step sounds as the foot drops through
	// heel height (the ball measured: 4 cm planted, 7 standing, up to 17 lifted).
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!bAllowed || !Move || !Move->IsMovingOnGround() || GetVelocity().Size2D() < 30.0f)
	{
		bBallUp[0] = bBallUp[1] = false;
		return;
	}
	const float Ground = GetMesh()->GetComponentLocation().Z;
	static const FName Balls[2] = { FName(TEXT("ball_l")), FName(TEXT("ball_r")) };
	for (int32 Foot = 0; Foot < 2; ++Foot)
	{
		if (GetMesh()->GetBoneIndex(Balls[Foot]) == INDEX_NONE)
		{
			return;
		}
		const float Height = GetMesh()->GetSocketLocation(Balls[Foot]).Z - Ground;
		if (!bBallUp[Foot] && Height > 11.0f)
		{
			bBallUp[Foot] = true;
		}
		else if (bBallUp[Foot] && Height < 8.5f)
		{
			bBallUp[Foot] = false;
			// A foot that bounces near the floor in a run is one step, not two (Nov 13: "the run remains a bit all over the place").
			const double StepNow = FPlatformTime::Seconds();
			if (StepNow - LastStep[Foot] > 0.2 && StepNow - LastStep[1 - Foot] > 0.12)
			{
				LastStep[Foot] = StepNow;
				ACFoley::Step(this, Volume, Pitch, 0.07f);
			}
		}
	}
}

static TAutoConsoleVariable<float> CVarACTellFlare(TEXT("ac.TellFlare"), 0.55f,
	TEXT("The flare on a blade as its blow commits (1: as Nov 14, which burnt the one it struck white at arm's length; 0.55 since the knife's trail tells it too; 0: none)."));
static TAutoConsoleVariable<int32> CVarACBladeTrail(TEXT("ac.BladeTrail"), 1,
	TEXT("L4 (Nov 15): a thin trail of cold light from the knife's tip, only while a blow is committed, so it is also the tell (1); 0: none."));

void AACFighter::SetBladeTrail(bool bOn)
{
	// The hand that holds a knife: hers point first in the right, his reversed in the left.
	UStaticMeshComponent* Item = (HeldRight == EACHeld::KnifeForward || HeldRight == EACHeld::Knife) ? RightItem.Get()
		: ((HeldLeft == EACHeld::Knife || HeldLeft == EACHeld::KnifeForward) ? LeftItem.Get() : nullptr);
	if (!bOn || !Item || !Item->IsVisible() || !Item->GetStaticMesh() || CVarACBladeTrail.GetValueOnGameThread() == 0)
	{
		if (BladeTrail)
		{
			BladeTrail->Deactivate();   // what it has drawn fades on its own, a seventh of a second
		}
		return;
	}
	if (!BladeTrail || BladeTrail->GetAttachParent() != Item)
	{
		// Loaded here, not in the constructor: make_fx.py rebuilds the system.
		UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/FX/NS_BladeTrail.NS_BladeTrail"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!System)
		{
			return;
		}
		if (BladeTrail)
		{
			BladeTrail->DestroyComponent();
		}
		BladeTrail = UNiagaraFunctionLibrary::SpawnSystemAttached(System, Item, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator,
			EAttachLocation::KeepRelativeOffset, false, false);
		if (!BladeTrail)
		{
			return;
		}
	}
	// The tip: the end of the knife's long axis (X) farther from its pivot, which sits at the guard (+22.5 cm on the
	// knife held point first, -22.5 on the reversed one).
	const FBox Bounds = Item->GetStaticMesh()->GetBoundingBox();
	const double Tip = FMath::Abs(Bounds.Max.X) >= FMath::Abs(Bounds.Min.X) ? Bounds.Max.X : Bounds.Min.X;
	BladeTrail->SetRelativeLocation(FVector(Tip * 0.92, 0.0, 0.0));
	BladeTrail->Activate(true);
}

void AACFighter::SetGlint(bool bOn)
{
	SetBladeTrail(bOn);   // L4: the blow that is committed draws its path (only a knife has one: a pistol's tell keeps its glint)
	// His note 26 (Nov 14): the tell was 38 candelas, lost at the film's exposure. Now a flare on the blade that lights
	// her hand and face for an instant, then a low glow until the blow lands.
	GlintAt = bOn ? FPlatformTime::Seconds() : -100.0;
	Glint->SetRelativeLocation(FVector(GetHeldRight() == EACHeld::KnifeForward ? 20.0f : 55.0f, 0, 0));
	Glint->SetIntensity(bOn ? 300.0f * CVarACTellFlare.GetValueOnGameThread() : 0.0f);
}

void AACFighter::TickGlint()
{
	if (GlintAt > 0.0)
	{
		const float Age = static_cast<float>(FPlatformTime::Seconds() - GlintAt);
		Glint->SetIntensity((50.0f + 250.0f * FMath::Exp(-Age / 0.09f)) * CVarACTellFlare.GetValueOnGameThread());
	}
}
