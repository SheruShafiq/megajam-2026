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
