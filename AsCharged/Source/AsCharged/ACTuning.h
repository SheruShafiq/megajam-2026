#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"

// Feel numbers live in console variables so they can be tuned while the game runs:
// the agent sets them through the editor's console, a person types them in the in-game console.
extern TAutoConsoleVariable<float> CVarACTimeScale;
extern TAutoConsoleVariable<float> CVarACParryWindow;
extern TAutoConsoleVariable<float> CVarACParryLockout;
extern TAutoConsoleVariable<float> CVarACHitstop;
extern TAutoConsoleVariable<float> CVarACHitstopFinal;
extern TAutoConsoleVariable<float> CVarACCutTail;
extern TAutoConsoleVariable<float> CVarACCutSlow;
extern TAutoConsoleVariable<int32> CVarACCut;
extern TAutoConsoleVariable<float> CVarACTellLead;
extern TAutoConsoleVariable<int32> CVarACGod;
extern TAutoConsoleVariable<float> CVarACAutoParry;
extern TAutoConsoleVariable<int32> CVarACCutOnWindup;
extern TAutoConsoleVariable<int32> CVarACStagePoseA;
extern TAutoConsoleVariable<int32> CVarACStagePoseB;
extern TAutoConsoleVariable<float> CVarACStageGap;
extern TAutoConsoleVariable<int32> CVarACBeat;
extern TAutoConsoleVariable<int32> CVarACShowTiming;
extern TAutoConsoleVariable<int32> CVarACStageWho;
extern TAutoConsoleVariable<float> CVarACMouseSens;
extern TAutoConsoleVariable<int32> CVarACVoice;
extern TAutoConsoleVariable<int32> CVarACAutoPlay;
extern TAutoConsoleVariable<float> CVarACLateGrace;
extern TAutoConsoleVariable<int32> CVarACAutoHuman;
extern TAutoConsoleVariable<int32> CVarACStageWalls;
extern TAutoConsoleVariable<float> CVarACSpeed;
extern TAutoConsoleVariable<float> CVarACAccel;
extern TAutoConsoleVariable<float> CVarACBrake;
extern TAutoConsoleVariable<float> CVarACTurnRate;
extern TAutoConsoleVariable<float> CVarACCamArm;
extern TAutoConsoleVariable<float> CVarACCamProbe;
extern TAutoConsoleVariable<int32> CVarACHousePaint;
extern TAutoConsoleVariable<int32> CVarACStairhead;
extern TAutoConsoleVariable<int32> CVarACClydeTakes;
extern TAutoConsoleVariable<int32> CVarACAxonVoice;
extern TAutoConsoleVariable<int32> CVarACMenuVoice;
extern TAutoConsoleVariable<float> CVarACDeepShadows;
extern TAutoConsoleVariable<float> CVarACAimArm;
extern TAutoConsoleVariable<float> CVarACAimSide;
extern TAutoConsoleVariable<float> CVarACAimLens;
extern TAutoConsoleVariable<float> CVarACAimBlend;
extern TAutoConsoleVariable<float> CVarACCamSide;
extern TAutoConsoleVariable<float> CVarACCamLift;
extern TAutoConsoleVariable<float> CVarACLens;
extern TAutoConsoleVariable<float> CVarACCamLag;
extern TAutoConsoleVariable<float> CVarACKick;
