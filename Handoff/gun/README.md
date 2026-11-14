# The gun and pose pass (NOW.md P1 to P5), Nov 14 night, claude-main

Each body's pistol (and the two knives) solved once against the real meshes, off the editor, with numpy and scipy:

1. `dump_hands.py`, `dump_knives.py` (run inside the editor through `tools/uemcp.py py`): each body's own rest skeleton
   and the held meshes' triangles, to `D:/t/gun/hands.json`.
2. `solve_hold.py <body>`: the pistol set as a hand holds one (barrel along the forearm, grip on the palm, the guard
   over the middle finger), every finger closed joint by joint onto the gun's surface, the index along the frame, the
   thumb searched over a sphere of directions; how deep and how close the grip sits searched; any placement that puts a
   finger inside the gun refused. `knife_hold.py <body> <l|r> <mesh> <forward|reverse>` the same for a knife.
3. `install_holds.py`: `AsCharged/Source/AsCharged/ACGunHolds.inl` (the transforms) and the finger clips
   (`A_GunHold_R`, `A_KnifeHold_L/R`) in each body's clip folder.
4. `viz.py <body>`: three views of a hold, for a look before installing.

In the game (`ACFighter.cpp`, `ACAnim.cpp`, `ACPlayer.cpp`): the hold is fixed in the hand; the wrist is held straight so
the barrel continues the forearm; the arm aims (turned about the shoulder until the barrel's line meets the target);
GUNCHECK lines in the log name any breach. `ac.GunHold 0` restores the hold as it was before.
