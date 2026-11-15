#pragma once

#include "CoreMinimal.h"

/**
 * NVIDIA DLSS Super Resolution, where the machine has it; the engine's own upscaler everywhere else.
 * The plugin lives in AsCharged/Plugins (not in git; see DEVLOG). Without it the game builds and runs the same.
 */
namespace ACUpscale
{
	/** Call once at play start (not in the editor). Reads the saved choice, or -ACDLSS=0/1 for a test run. */
	void Start();
	/** True when this build has the plugin and this machine can run it. */
	bool Available();
	/** True when DLSS is doing the upscaling now. */
	bool On();
	/** The player's switch (key 4 while the game is held). Saved. Does nothing where DLSS is not available. */
	void Toggle();
	/** Puts the render resolution back after the picture quality changed. */
	void Reapply();
	/** From the settings: which upscaler, and what share of the window is rendered (33 to 100). -ACDLSS on the command line still wins. */
	void Set(bool bWantDLSS, float Percent);
	/** One line for the frame report: what upscales the picture, and from what share of the window. */
	FString Describe();
	/** For the settings: "On this machine: ..." in plain words, no vendor names (Official Rules 15d). */
	FString MachineLine();
	/** Why AI upscaling cannot be used here, in a few plain words ("missing from this build of the game", "needs a newer
	 *  graphics driver", ...); empty when it can. */
	FString WhyNot();
	/** The same for frame generation. */
	FString FrameGenWhyNot();

	/** Frame generation (generated frames between rendered ones), with low-latency mode on alongside. Plugin in AsCharged/Plugins, not in git. */
	bool FrameGenAvailable();
	/** True when frame generation is presenting generated frames now (or has been asked to and the card can). */
	bool FrameGenOn();
	/** From the settings. On by default where the card supports it; -ACFG=0/1 on the command line wins for a test run. */
	void SetFrameGen(bool bWant);
	/** For the settings: "On this machine: ..." for frame generation. */
	FString FrameGenMachineLine();
}
