#include "ACTuning.h"

TAutoConsoleVariable<float> CVarACTimeScale(TEXT("ac.TimeScale"), 1.0f,
	TEXT("Base game speed. Hitstop and cuts multiply it. Use this instead of slomo."));
TAutoConsoleVariable<float> CVarACParryWindow(TEXT("ac.ParryWindow"), 0.20f,
	TEXT("Seconds a parry stays live after the press."));
TAutoConsoleVariable<float> CVarACParryLockout(TEXT("ac.ParryLockout"), 0.28f,
	TEXT("Seconds after a parry that met nothing before the next press counts."));
TAutoConsoleVariable<float> CVarACHitstop(TEXT("ac.Hitstop"), 0.07f,
	TEXT("Seconds the game freezes on a parried blow inside an exchange."));
TAutoConsoleVariable<float> CVarACHitstopFinal(TEXT("ac.HitstopFinal"), 0.20f,
	TEXT("Seconds the game freezes on the last parried blow of an exchange."));
TAutoConsoleVariable<float> CVarACCutTail(TEXT("ac.CutTail"), 0.55f,
	TEXT("Seconds the side view holds after the last blow of an exchange."));
TAutoConsoleVariable<float> CVarACCutSlow(TEXT("ac.CutSlow"), 0.35f,
	TEXT("Game speed during the held beat after the last blow."));
TAutoConsoleVariable<int32> CVarACCut(TEXT("ac.Cut"), 0,
	TEXT("0: the picture stays over the player's shoulder through a fight (the rule since Nov 12: the camera is the player's). 1: every attack cuts to a side view, as the first version did."));
TAutoConsoleVariable<float> CVarACTellLead(TEXT("ac.TellLead"), 0.26f,
	TEXT("Seconds before a blow lands that the weapon flashes."));
TAutoConsoleVariable<int32> CVarACGod(TEXT("ac.God"), 0,
	TEXT("1: the player takes no damage (testing)."));
TAutoConsoleVariable<float> CVarACAutoParry(TEXT("ac.AutoParry"), -1.0f,
	TEXT("Testing: every blow is met as if the button had been pressed this many seconds before it. -1: off."));
TAutoConsoleVariable<int32> CVarACCutOnWindup(TEXT("ac.CutOnWindup"), 1,
	TEXT("1: the side view comes up as the attacker commits, so every blow is read side-on. 0: it comes up on the first parry."));
TAutoConsoleVariable<int32> CVarACStagePoseA(TEXT("ac.StagePoseA"), -1,
	TEXT("Pose stage: hold the accused on this pose key, facing the first fighter, in the duel frame. -1: off."));
TAutoConsoleVariable<int32> CVarACStagePoseB(TEXT("ac.StagePoseB"), -1,
	TEXT("Pose stage: hold the first fighter on this pose key. -1: off."));
TAutoConsoleVariable<float> CVarACStageGap(TEXT("ac.StageGap"), 150.0f,
	TEXT("Pose stage: distance between the two bodies in cm."));
TAutoConsoleVariable<int32> CVarACBeat(TEXT("ac.Beat"), -1,
	TEXT("Jump the film to a beat (see EACBeat; 0 is the practice room). -1: play from the title."));
TAutoConsoleVariable<int32> CVarACShowTiming(TEXT("ac.ShowTiming"), 0,
	TEXT("1: show how early or late each parry was (for tuning)."));
TAutoConsoleVariable<int32> CVarACStageWho(TEXT("ac.StageWho"), 0,
	TEXT("Pose stage: who stands opposite the accused. 0: the wife's body with a sword. 1: the brother with a pistol."));
TAutoConsoleVariable<float> CVarACMouseSens(TEXT("ac.MouseSens"), 1.0f,
	TEXT("Mouse look speed, as a multiple of the default."));
TAutoConsoleVariable<int32> CVarACVoice(TEXT("ac.Voice"), 1,
	TEXT("1: the court speaks its lines aloud. 0: text only."));
TAutoConsoleVariable<int32> CVarACAutoPlay(TEXT("ac.AutoPlay"), 0,
	TEXT("Testing: the film plays itself (presses its own button, parries, walks). Also -ACAutoPlay on the command line."));
TAutoConsoleVariable<int32> CVarACAutoHuman(TEXT("ac.AutoHuman"), 0,
	TEXT("Testing, with ac.AutoPlay: the test hand stops being perfect. It presses this many milliseconds (on average) after it sees a tell, like a person reacting, and now and then not at all. 0: the perfect hand."));
TAutoConsoleVariable<int32> CVarACStageWalls(TEXT("ac.StageWalls"), 0,
	TEXT("0: in play the camera stops at walls, like any camera on an arm (since Nov 12, evening: \"the camera clips out left right and center\"). 1: the first version, where the camera passed through walls and the wall in its way was lifted out. Story shots lift walls either way."));
TAutoConsoleVariable<float> CVarACLateGrace(TEXT("ac.LateGrace"), 0.07f,
	TEXT("Seconds a blow waits for a press that comes just after it should have landed."));

// Feel (A1, Nov 13): his numbers to set by hand in play. Read every frame, so a change shows at once.
TAutoConsoleVariable<float> CVarACSpeed(TEXT("ac.Speed"), 1.15f,
	TEXT("Feel: a multiplier on every speed he moves at (walk, sprint, guard, aim)."));
TAutoConsoleVariable<float> CVarACAccel(TEXT("ac.Accel"), 1900.0f,
	TEXT("Feel: how fast he gets up to speed, cm/s^2 (820: slow to start; 2000+: snappy)."));
TAutoConsoleVariable<float> CVarACBrake(TEXT("ac.Brake"), 2400.0f,
	TEXT("Feel: how fast he stops when the keys are let go, cm/s^2."));
TAutoConsoleVariable<float> CVarACTurnRate(TEXT("ac.TurnRate"), 600.0f,
	TEXT("Feel: how fast his body turns to where he is going, degrees a second."));
TAutoConsoleVariable<float> CVarACCamArm(TEXT("ac.CamArm"), 190.0f,
	TEXT("Feel: the camera's distance behind him, cm. Nov 13 night (his note 15): close over the shoulder, 180 with side 62, lift 20, lens 68 (was 335/105/34/72)."));
TAutoConsoleVariable<float> CVarACCamProbe(TEXT("ac.CamProbe"), 18.0f,
	TEXT("The camera arm's collision probe radius, cm (was 10: the near plane cut into walls at a slant, his notes 21 and 25)."));
TAutoConsoleVariable<float> CVarACCamSide(TEXT("ac.CamSide"), 66.0f,
	TEXT("Feel: the camera's offset to his right, cm (0: straight behind)."));
TAutoConsoleVariable<float> CVarACCamLift(TEXT("ac.CamLift"), 16.0f,
	TEXT("Feel: the camera's height above the arm's pivot, cm."));
TAutoConsoleVariable<float> CVarACLens(TEXT("ac.Lens"), 78.0f,
	TEXT("Feel: the camera's horizontal field of view, degrees, with the pistol down."));
TAutoConsoleVariable<float> CVarACAimArm(TEXT("ac.AimArm"), 110.0f,
	TEXT("Feel: the camera's distance behind him with the pistol up (right mouse), cm (Nov 14, his notes 6 and 10: RE4-style, tighter only while aiming)."));
TAutoConsoleVariable<float> CVarACAimSide(TEXT("ac.AimSide"), 48.0f,
	TEXT("Feel: the camera's offset to his right with the pistol up, cm."));
TAutoConsoleVariable<float> CVarACAimLens(TEXT("ac.AimLens"), 55.0f,
	TEXT("Feel: the field of view with the pistol up, degrees."));
TAutoConsoleVariable<float> CVarACAimBlend(TEXT("ac.AimBlend"), 8.0f,
	TEXT("Feel: how fast the camera goes in and out of the aim (higher: quicker)."));
TAutoConsoleVariable<float> CVarACCamLag(TEXT("ac.CamLag"), 9.0f,
	TEXT("Feel: how closely the camera follows him (higher: tighter; 0: no lag)."));
TAutoConsoleVariable<float> CVarACKick(TEXT("ac.Kick"), 1.0f,
	TEXT("Feel: the camera kick on every landed blow, shot, parry and hit taken (0: none; 2: double)."));

TAutoConsoleVariable<int32> CVarACHousePaint(TEXT("ac.HousePaint"), 0,
	TEXT("1: the house's surfaces in the game's flat paint, each its own average colour (his note: too real beside the figures); 0: the painted pictures. Play start."));
TAutoConsoleVariable<float> CVarACDeepShadows(TEXT("ac.DeepShadows"), 0.0f,
	TEXT("How much of the bounce light is taken out of every set (0: as lit; 0.7: shadows near black, his note 3, Nov 14). Play start."));
TAutoConsoleVariable<int32> CVarACStairhead(TEXT("ac.Stairhead"), 0,
	TEXT("1: the roof's squat flat-roofed stairhead (claude-side, Nov 14 night) instead of the generated hut his note called a cottage. Play start."));
TAutoConsoleVariable<int32> CVarACClydeTakes(TEXT("ac.ClydeTakes"), 0,
	TEXT("1: Clyde's whole argument in the style of the two takes he picked (claude-side's set, Nov 14 night); 0: today's, with his two picks."));
TAutoConsoleVariable<int32> CVarACAxonVoice(TEXT("ac.AxonVoice"), 0,
	TEXT("1: Axon's lines in the younger, open voice (<line>_w; his old stock voice stops at 5.5 kHz, the measured cause of 'muffled'); 0: today's."));
TAutoConsoleVariable<int32> CVarACMenuVoice(TEXT("ac.MenuVoice"), 0,
	TEXT("1: the court's voice on the menu's stamps and the pause (idea 41: Proceed / So ordered / Adjourned / In recess / We will continue)."));
