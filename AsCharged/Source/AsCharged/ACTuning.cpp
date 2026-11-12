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
TAutoConsoleVariable<int32> CVarACCut(TEXT("ac.Cut"), 1,
	TEXT("1: a parry cuts to the side view for the exchange. 0: stay over the shoulder."));
TAutoConsoleVariable<float> CVarACTellLead(TEXT("ac.TellLead"), 0.22f,
	TEXT("Seconds before a blow lands that the weapon flashes."));
TAutoConsoleVariable<int32> CVarACGod(TEXT("ac.God"), 0,
	TEXT("1: the player takes no damage (testing)."));
TAutoConsoleVariable<float> CVarACAutoParry(TEXT("ac.AutoParry"), -1.0f,
	TEXT("Testing: every blow is met as if the button had been pressed this many seconds before it. -1: off."));
TAutoConsoleVariable<int32> CVarACCutOnWindup(TEXT("ac.CutOnWindup"), 1,
	TEXT("1: the side view comes up as the attacker commits, so every blow is read side-on. 0: it comes up on the first parry."));
