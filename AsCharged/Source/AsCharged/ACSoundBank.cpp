#include "ACSoundBank.h"
#include "Sound/SoundAttenuation.h"
#include "Components/AudioComponent.h"
#include "ACTuning.h"

#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"

#include "AsCharged.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

namespace
{
	const float DuckLevel = 0.32f;   // the music under a spoken line: about 10 dB down
	// His blind-play night (Nov 14, his wife and brother): "the sfx and environment were so loud you couldn't make any
	// dialogue out". So a spoken line is lifted, falls off more gently, and the room tone and the effects step down
	// under it as the music does.
	const float VoiceLift = 1.7f;          // +4.6 dB on every line
	const float BedDuck = 0.45f;           // the room tone under a line: about 7 dB down
	const float EffectsDuck = 0.6f;        // effects under a line: about 4.5 dB down
	// The whole mix, recorded from the engine and measured (Scripts/listen.py), came out at -24.6 LUFS with
	// its highest peak at -5.0 dBFS: quiet, with room to spare. Everything is lifted by 3.5 dB.
	// Nov 13, about 16:45, measured from the speakers (WASAPI loopback of the running game): the whole game peaked at -13 dBFS
	// with the old 1.5, about 10 dB under what the arithmetic promised and with 12 dB of headroom unused. Raised by 8 dB.
	const float MasterGain = 3.8f;
	// Nov 13, the human: effects "too quiet", the parry "the subtlest". Effects are short bursts and the beds steady
	// loops near full level, so the beds hid them: effects up about 5 dB, music and room tone down about 4 dB.
	// (The 3-in-100 fader bug, found later the same day, was the real cause: these are back near level.)
	const float EffectsLift = 1.4f;
	const float BedTrim = 0.85f;
	// The player's faders.
	float FaderMaster = 1.0f, FaderMusic = 1.0f, FaderVoice = 1.0f, FaderAmbience = 1.0f, FaderEffects = 1.0f;
}

USoundBase* UACSoundBank::Find(FName Name)
{
	if (TObjectPtr<USoundBase>* Known = Sounds.Find(Name))
	{
		return Known->Get();
	}
	const FString Path = FString::Printf(TEXT("/Game/Audio/S_%s.S_%s"), *Name.ToString(), *Name.ToString());
	USoundBase* Loaded = LoadObject<USoundBase>(nullptr, *Path, nullptr, LOAD_NoWarn);
	if (!Loaded)
	{
		UE_LOG(LogAsCharged, Warning, TEXT("No sound named %s yet (%s)"), *Name.ToString(), *Path);
	}
	Sounds.Add(Name, Loaded);   // remembered either way: a missing sound is asked for once
	return Loaded;
}

USoundBase* UACSoundBank::FindQuiet(FName Name)
{
	if (TObjectPtr<USoundBase>* Known = Sounds.Find(Name))
	{
		return Known->Get();
	}
	const FString Path = FString::Printf(TEXT("/Game/Audio/S_%s.S_%s"), *Name.ToString(), *Name.ToString());
	USoundBase* Loaded = LoadObject<USoundBase>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	Sounds.Add(Name, Loaded);
	return Loaded;
}

FName UACSoundBank::VoiceFor(const FString& Words)
{
	// Every spoken line of the film, by its words (Nov 13: the second draft goes in, voiced; the human: "lets get the
	// full voicing suite in"). Any line shown with these words plays its recording, whoever shows it.
	static const TMap<FString, FName> Lines = {
		{ TEXT("...and if the gallery cannot be quiet, the gallery will be cleared."), TEXT("vo_c_cleared") },
		{ TEXT("Mr. Clerk. Where were we."), TEXT("vo_c_where") },
		{ TEXT("The indictment, my lord. The defendant has not yet heard it read."), TEXT("vo_clerk_read") },
		{ TEXT("Then he will hear it now. The defendant will stand."), TEXT("vo_c_stand") },
		{ TEXT("The defendant will remain standing while the indictment is read."), TEXT("vo_c_remain") },
		{ TEXT("Count one. That on the night in question you murdered your wife, Venetia Halloran."), TEXT("vo_c_count1") },
		{ TEXT("Count two. That on the same night you murdered Axon Wray, nineteen years of age."), TEXT("vo_c_count2") },
		{ TEXT("Count three. That you set fire to the house you shared with them, the said Venetia and Axon lying within."), TEXT("vo_c_count3") },
		{ TEXT("Count four. That on the same night you took the lives of one hundred and forty-one innocent men and women of the Metanoia Institute, an establishment of the highest repute."), TEXT("vo_c_count4") },
		{ TEXT("You have heard the indictment and seen the exhibits. How do you plead?"), TEXT("vo_c_plead1") },
		{ TEXT("Play the whole night first. Nothing cut."), TEXT("vo_clyde_whole") },
		{ TEXT("Let the record show that the recording is played in full."), TEXT("vo_c_record") },
		{ TEXT("There you are. I'd nearly given your plate to Axon."), TEXT("vo_k_there") },
		{ TEXT("She did. I gave it back. Mostly."), TEXT("vo_k_mostly") },
		{ TEXT("Your office rang. Twice. What did you tell them?"), TEXT("vo_k_rang") },
		{ TEXT("I said no."), TEXT("vo_k_no") },
		{ TEXT("They won't like that."), TEXT("vo_k_nobody") },
		{ TEXT("Let them not like it. I'm done, Axon."), TEXT("vo_k_first") },
		{ TEXT("...Go up and wash. I'll bring your plate."), TEXT("vo_k_wash") },
		{ TEXT("They rang before you were home."), TEXT("vo_b_rang") },
		{ TEXT("Use it. Please. Use it."), TEXT("vo_b_useit") },
		{ TEXT("Don't make me do this slowly."), TEXT("vo_b_slowly") },
		{ TEXT("Vee, get clear of him!"), TEXT("vo_b_clear") },
		{ TEXT("They told me you'd come quietly."), TEXT("vo_b_quietly") },
		{ TEXT("Clyde, no. He's my brother. He's only a boy."), TEXT("vo_b_baby_c") },
		{ TEXT("I'm sorry, Clyde. I'm sorry!"), TEXT("vo_b_sorry") },
		{ TEXT("You taught me this. Breathe out, you said."), TEXT("vo_b_breathe") },
		{ TEXT("You were a posting. Eleven years of a posting."), TEXT("vo_b_posting") },
		{ TEXT("There you are."), TEXT("vo_b_thereyou") },
		{ TEXT("We were the kind ones, Clyde."), TEXT("vo_b_better_c") },
		{ TEXT("They'll send others. Don't be here when they come."), TEXT("vo_v_dontbe") },
		{ TEXT("It wasn't all the posting. Some of it was only me."), TEXT("vo_v_onlyme") },
		{ TEXT("Stay there. I mean it. Stay there."), TEXT("vo_r_stay") },
		{ TEXT("I'd have done it. You know I would."), TEXT("vo_r_done") },
		{ TEXT("So don't leave me for them to send again."), TEXT("vo_r_leave") },
		{ TEXT("He laid them side by side. He left the door open."), TEXT("vo_rec_side") },
		{ TEXT("He did not run."), TEXT("vo_rec_run") },
		{ TEXT("They all wore the same face."), TEXT("vo_rec_face") },
		{ TEXT("The defendant will answer now. How do you plead?"), TEXT("vo_c_plead2") },
		{ TEXT("As charged."), TEXT("vo_ascharged2") },
		{ TEXT("I meant everything I said. Everything."), TEXT("vo_x_vee_meant") },
		{ TEXT("Clyde. Clyde, wait. I'll tell them you ran. I'll tell them anything you want."), TEXT("vo_x_axon_wait") },
		// The bedroom fight as an argument (his note 24, Nov 13 night): Clyde's side of it.
		{ TEXT("Vee? Vee, what are you doing?"), TEXT("vo_f_vee") },
		{ TEXT("Why? What did I do?"), TEXT("vo_f_why") },
		{ TEXT("Stop! Stop and listen to me!"), TEXT("vo_f_stop") },
		{ TEXT("I won't. I won't hurt you."), TEXT("vo_f_wont") },
		{ TEXT("Why are you doing this?"), TEXT("vo_f_doing") },
		{ TEXT("Make it stop. Please."), TEXT("vo_f_stopit") },
		{ TEXT("No. No, no, no. Not you too."), TEXT("vo_f_notyou_b") },   // his pick, Nov 14
		{ TEXT("Eleven years. Was any of it real?"), TEXT("vo_f_real_b") },   // his pick, Nov 14
		{ TEXT("Forgive me."), TEXT("vo_f_forgive") },
	};
	const FName* Found = Lines.Find(Words);
	return Found ? *Found : NAME_None;
}

bool UACSoundBank::IsSpeaking(const UObject* WorldContext)
{
	const UACSoundBank* Bank = Get(WorldContext);
	const UAudioComponent* Line = Bank ? Bank->Speaking.Get() : nullptr;
	return Line && Line->IsPlaying();
}

void UACSoundBank::StopVoice(const UObject* WorldContext)
{
	if (UACSoundBank* Bank = Get(WorldContext))
	{
		if (UAudioComponent* Line = Bank->Speaking.Get())
		{
			Line->FadeOut(0.08f, 0.0f);
		}
		Bank->Speaking = nullptr;
	}
}

bool UACSoundBank::Exists(const UObject* WorldContext, FName Name)
{
	UACSoundBank* Bank = Get(WorldContext);
	return Bank && Bank->FindQuiet(Name) != nullptr;
}

FName UACSoundBank::PickTake(FName Name)
{
	// A sound heard many times in a fight has two or three takes (S_parry, S_parry_2, S_parry_3): one is picked at
	// random, never the same twice running (Nov 13, the human: "the biggest gap in combat is lack of good sfx").
	TArray<FName, TInlineAllocator<3>> Takes;
	Takes.Add(Name);
	for (int32 Index = 2; Index <= 3; ++Index)
	{
		const FName Take(*FString::Printf(TEXT("%s_%d"), *Name.ToString(), Index));
		if (FindQuiet(Take))
		{
			Takes.Add(Take);
		}
	}
	if (Takes.Num() == 1)
	{
		return Name;
	}
	int32& Last = LastTake.FindOrAdd(Name, -1);
	int32 Pick = FMath::RandRange(0, Takes.Num() - 2);
	if (Pick >= Last && Last >= 0)
	{
		++Pick;
	}
	Pick = FMath::Clamp(Pick, 0, Takes.Num() - 1);
	Last = Pick;
	return Takes[Pick];
}

void UACSoundBank::WarmAll(const UObject* WorldContext)
{
	UACSoundBank* Bank = Get(WorldContext);
	if (!Bank)
	{
		return;
	}
	TArray<FAssetData> Found;
	FAssetRegistryModule::GetRegistry().GetAssetsByPath(TEXT("/Game/Audio"), Found, true);
	for (const FAssetData& Each : Found)
	{
		const FString Name = Each.AssetName.ToString();
		if (Name.StartsWith(TEXT("S_")))
		{
			Bank->Find(FName(*Name.Mid(2)));
		}
	}
}

UACSoundBank* UACSoundBank::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<UACSoundBank>() : nullptr;
}

float UACSoundBank::Duration(const UObject* WorldContext, FName Name)
{
	UACSoundBank* Bank = Get(WorldContext);
	USoundBase* Sound = Bank ? Bank->Find(Name) : nullptr;
	return Sound ? Sound->GetDuration() : 0.0f;
}

void UACSoundBank::Play(const UObject* WorldContext, FName Name, float Volume, float Pitch, float PitchSpread, USceneComponent* From)
{
	UACSoundBank* Bank = Get(WorldContext);
	if (!Bank)
	{
		return;
	}
	if (!Name.ToString().StartsWith(TEXT("vo_")))
	{
		Name = Bank->PickTake(Name);
	}
	// Candidates of the night (Nov 14), each behind its switch: Clyde's argument in his picked style, Axon's open voice.
	if (CVarACClydeTakes.GetValueOnGameThread() != 0)
	{
		static const TMap<FName, FName> Clyde = {
			{ TEXT("vo_f_vee"), TEXT("vo_f_vee_b") }, { TEXT("vo_f_why"), TEXT("vo_f_why_c_cut") }, { TEXT("vo_f_stop"), TEXT("vo_f_stop_b") },
			{ TEXT("vo_f_wont"), TEXT("vo_f_wont_c_cut") }, { TEXT("vo_f_doing"), TEXT("vo_f_doing_b_cut") },
			{ TEXT("vo_f_stopit"), TEXT("vo_f_stopit_b_cut") }, { TEXT("vo_f_forgive"), TEXT("vo_f_forgive_b") } };
		if (const FName* Take = Clyde.Find(Name); Take && Bank->FindQuiet(*Take))
		{
			Name = *Take;
		}
	}
	if (CVarACAxonVoice.GetValueOnGameThread() != 0)
	{
		const FName Open(*(Name.ToString() + TEXT("_w")));
		if (Bank->FindQuiet(Open))
		{
			Name = Open;
		}
	}
	if (USoundBase* Sound = Bank->Find(Name))
	{
		const float FinalPitch = Pitch + (PitchSpread > 0.0f ? FMath::FRandRange(-PitchSpread, PitchSpread) : 0.0f);
		const bool bVoice = Name.ToString().StartsWith(TEXT("vo_"));
		const float Fader = FaderMaster * (bVoice ? FaderVoice : FaderEffects);
		if (Fader > 0.001f)
		{
			// Not a UI sound unless it is one: UI sounds play through a pause (Nov 13: lines went on speaking with the game paused).
			if (bVoice)
			{
				// A line is held, so skipping ahead can stop it (Nov 13: "when I skip forward all the voices play together").
				// Created, marked as a game sound, then started: SpawnSound2D marks every sound it makes as a UI sound, and
				// UI sounds play through a pause (Nov 13 night, his note 3: the line went on speaking in the pause).
				// A body in the room speaks from where it stands: panned by the camera, hardly quieter across a room.
				static USoundAttenuation* InRoom = nullptr;
				if (!InRoom)
				{
					InRoom = NewObject<USoundAttenuation>(GetTransientPackage(), TEXT("ACVoiceInRoom"));
					InRoom->AddToRoot();
					FSoundAttenuationSettings& Room = InRoom->Attenuation;
					Room.bAttenuate = true;
					Room.bSpatialize = true;
					Room.AttenuationShape = EAttenuationShape::Sphere;
					// (his note: "can't tell how far someone is based off of their audio": nearer, steeper)
					Room.AttenuationShapeExtents = FVector(400.0f, 0.0f, 0.0f);   // full level across a room (was 180: a line 3 m away was already quieter than the room)
					Room.FalloffDistance = 2600.0f;
					Room.dBAttenuationAtMax = -12.0f;
					Room.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
					Room.NonSpatializedRadiusStart = 60.0f;
					Room.NonSpatializedRadiusEnd = 20.0f;
					Room.NonSpatializedRadiusMode = ENonSpatializedRadiusSpeakerMapMode::OmniDirectional;
				}
				UAudioComponent* Line = From
					? UGameplayStatics::SpawnSoundAttached(Sound, From, NAME_None, FVector(0, 0, 60.0f), EAttachLocation::KeepRelativeOffset, true, Volume * MasterGain * Fader * VoiceLift, FinalPitch, 0.0f, InRoom, nullptr, true)
					: UGameplayStatics::CreateSound2D(WorldContext, Sound, Volume * MasterGain * Fader * VoiceLift, FinalPitch, 0.0f, nullptr, false, true);
				if (Line)
				{
					Line->bIsUISound = false;
					if (!Line->IsPlaying())
					{
						Line->Play();
					}
					Bank->Speaking = Line;
				}
			}
			else
			UGameplayStatics::PlaySound2D(WorldContext, Sound, Volume * MasterGain * Fader * (bVoice ? 1.0f : EffectsLift) * (Bank->bDucked && !Name.ToString().StartsWith(TEXT("ui_")) ? EffectsDuck : 1.0f), FinalPitch, 0.0f, nullptr, nullptr, Name.ToString().StartsWith(TEXT("ui_")));
		}
		if (bVoice && Fader * Volume > 0.001f)
		{
			Bank->Duck(WorldContext, Sound->GetDuration() / FMath::Max(FinalPitch, 0.1f) + 0.3f);
		}
	}
}

UAudioComponent* UACSoundBank::PlayHeld(const UObject* WorldContext, FName Name, float Volume)
{
	UACSoundBank* Bank = Get(WorldContext);
	USoundBase* Sound = Bank ? Bank->Find(Name) : nullptr;
	if (!Sound || FaderMaster * FaderEffects <= 0.001f)
	{
		return nullptr;
	}
	UAudioComponent* Held = UGameplayStatics::CreateSound2D(WorldContext, Sound, Volume * MasterGain * FaderMaster * FaderEffects, 1.0f, 0.0f, nullptr, false, true);
	if (Held)
	{
		Held->bIsUISound = false;
		Held->Play();
	}
	return Held;
}

void UACSoundBank::Duck(const UObject* WorldContext, float Seconds)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	bDucked = true;
	// A shorter second line must not bring the music back over a longer line that is still speaking.
	Seconds = FMath::Max(Seconds, World->GetTimerManager().GetTimerRemaining(DuckTimer));
	if (MusicPlayer && MusicPlayer->IsPlaying())
	{
		MusicPlayer->AdjustVolume(0.15f, DuckLevel);
	}
	if (AmbiencePlayer && AmbiencePlayer->IsPlaying())
	{
		AmbiencePlayer->AdjustVolume(0.2f, BedDuck);
	}
	World->GetTimerManager().SetTimer(DuckTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		bDucked = false;
		if (MusicPlayer && MusicPlayer->IsPlaying())
		{
			MusicPlayer->AdjustVolume(0.6f, 1.0f);
		}
		if (AmbiencePlayer && AmbiencePlayer->IsPlaying())
		{
			AmbiencePlayer->AdjustVolume(0.8f, 1.0f);
		}
	}), Seconds, false);
}

void UACSoundBank::SetBed(TObjectPtr<UAudioComponent>& Player, FName& Current, const UObject* WorldContext, FName Name, float Volume, float FadeSeconds)
{
	if (Name == Current && Player && Player->IsPlaying())
	{
		Player->SetVolumeMultiplier(Volume * MasterGain * BedTrim);   // the same bed goes on: only its level may change
		return;
	}
	if (Player)
	{
		// A bed still cuts with the picture, but over a fortieth of a second: a loop stopped dead
		// in the middle of a wave is a click, and the measurements flagged every loop for it.
		Player->FadeOut(FMath::Max(FadeSeconds, 0.025f), 0.0f);
		Player = nullptr;
	}
	Current = Name;
	if (Name.IsNone())
	{
		return;
	}
	if (USoundBase* Sound = Find(Name))
	{
		Player = UGameplayStatics::CreateSound2D(WorldContext, Sound, Volume * MasterGain * BedTrim, 1.0f, 0.0f, nullptr, false, true);
		if (Player)
		{
			Player->bIsUISound = false;   // music and ambience hold in a pause too (CreateSound2D marks its sounds as UI)
			Player->FadeIn(FMath::Max(FadeSeconds, 0.02f), 1.0f);   // to the whole of its own level (the level itself is Volume)
		}
	}
}

void UACSoundBank::Music(const UObject* WorldContext, FName Name, float Volume, float FadeSeconds)
{
	if (UACSoundBank* Bank = Get(WorldContext))
	{
		Bank->MusicBase = Volume;
		Bank->SetBed(Bank->MusicPlayer, Bank->MusicName, WorldContext, Name, Volume * FaderMaster * FaderMusic, FadeSeconds);
		if (Bank->bDucked && Bank->MusicPlayer)
		{
			Bank->MusicPlayer->AdjustVolume(0.0f, DuckLevel);   // a line is being spoken: the new music starts under it
		}
	}
}

void UACSoundBank::Ambience(const UObject* WorldContext, FName Name, float Volume, float FadeSeconds)
{
	if (UACSoundBank* Bank = Get(WorldContext))
	{
		Bank->AmbienceBase = Volume;
		Bank->SetBed(Bank->AmbiencePlayer, Bank->AmbienceName, WorldContext, Name, Volume * FaderMaster * FaderAmbience, FadeSeconds);
	}
}

ACFoley::EFloor ACFoley::FloorUnder(const AActor* Who)
{
	UWorld* World = Who ? Who->GetWorld() : nullptr;
	if (!World)
	{
		return EFloor::Wood;
	}
	// Floors are painted by the level script (make_sets.py): MI_FloorWood, MI_CourtFloor, MI_RoofTar, MI_Wet,
	// MI_PracticeFloor, MI_Black (the dream hall). Anything else under a foot (a rug, a model's floor) counts as wood.
	const FVector From = Who->GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ACFloorUnder), false, Who);
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, From, From - FVector(0, 0, 260.0f), ECC_Visibility, Params))
	{
		return EFloor::Wood;
	}
	const UPrimitiveComponent* Floor = Hit.GetComponent();
	const UMaterialInterface* Material = Floor ? Floor->GetMaterial(0) : nullptr;
	const FString Name = Material ? Material->GetName() : FString();
	if (Name.Contains(TEXT("Tar")) || Name.Contains(TEXT("Wet")) || Name.Contains(TEXT("Roof")))
	{
		return EFloor::Roof;
	}
	if (Name.Contains(TEXT("Court")) || Name.Contains(TEXT("Practice")) || Name.Contains(TEXT("Stone")) || Name.EndsWith(TEXT("_Black")))
	{
		return EFloor::Stone;
	}
	return EFloor::Wood;
}

void ACFoley::Step(const AActor* Who, float Volume, float Pitch, float Spread)
{
	static uint32 Alternate = 0;
	// x0.55: at up to 3.7 times their level the steps clipped (his second play: "peaking, the audio quality breaks")
	const float Level = 0.55f * Volume * FMath::FRandRange(0.85f, 1.0f);   // no two steps alike
	switch (FloorUnder(Who))
	{
	case EFloor::Stone:
		UACSoundBank::Play(Who, TEXT("step_stone"), Level * 0.9f, Pitch, Spread);
		break;
	case EFloor::Roof:
		UACSoundBank::Play(Who, TEXT("step_roof"), Level * 0.3f, Pitch, Spread);   // generated hot (Nov 13: "obnoxiously loud")
		break;
	default:
		UACSoundBank::Play(Who, (++Alternate % 2) ? TEXT("step") : TEXT("step_wood2"), Level, Pitch, Spread);
		break;
	}
}

void ACFoley::Casing(const AActor* Who, float Volume)
{
	const bool bHard = FloorUnder(Who) != EFloor::Wood;
	UACSoundBank::Play(Who, bHard ? TEXT("casing_stone") : TEXT("casing"), Volume * (bHard ? 1.1f : 1.0f), 1.0f, 0.12f);
}

void UACSoundBank::SetLevels(const UObject* WorldContext, float Master, float MusicLevel, float VoiceLevel, float AmbienceLevel, float EffectsLevel)
{
	FaderMaster = Master;
	FaderMusic = MusicLevel;
	FaderVoice = VoiceLevel;
	FaderAmbience = AmbienceLevel;
	FaderEffects = EffectsLevel;
	if (UACSoundBank* Bank = Get(WorldContext))
	{
		if (Bank->MusicPlayer && Bank->MusicPlayer->IsPlaying())
		{
			Bank->MusicPlayer->SetVolumeMultiplier(FMath::Max(Bank->MusicBase * FaderMaster * FaderMusic * MasterGain * BedTrim, 0.0001f));
		}
		if (Bank->AmbiencePlayer && Bank->AmbiencePlayer->IsPlaying())
		{
			Bank->AmbiencePlayer->SetVolumeMultiplier(FMath::Max(Bank->AmbienceBase * FaderMaster * FaderAmbience * MasterGain * BedTrim, 0.0001f));
		}
	}
}
