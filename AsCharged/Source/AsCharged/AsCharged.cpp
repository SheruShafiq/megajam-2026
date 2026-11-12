#include "AsCharged.h"

#include "Modules/ModuleManager.h"

// A loading card drawn by the engine's movie player was tried here on Nov 12 (the human's laptop showed six seconds
// of black before the game appeared). In a packaged build it crashed at launch, inside the engine: the movie
// player's thread began a render pass with no target (FD3D12CommandContext::SetRenderTargets, reading 0x190).
// The editor never runs that path, so only the packaged self-play caught it. The card is not done that way.
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, AsCharged, "AsCharged");

DEFINE_LOG_CATEGORY(LogAsCharged)
