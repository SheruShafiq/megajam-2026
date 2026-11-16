# Dev Log — 2026 Epic AI MegaJam (Unreal Engine, solo)

Running log for the Glass Box category and for verifying when things were made.
Add entries as work happens, newest at the bottom of each day.

## Pre-jam declarations
Everything below was prepared before the contest period (2026-11-12 00:00 ET),
as permitted by Official Rules 7(h): tools, agent configuration, MCP settings, scripts.
No gameplay, levels or art assets were created before the jam.

| Date | Item | Type |
|---|---|---|
| 2026-11-10 | Git repo with Unreal `.gitignore` and Git LFS `.gitattributes` | Version control config |
| 2026-11-11 | `CLAUDE.md`: jam rules and checklist for AI coding agents | Agent configuration |
| 2026-11-11 | This `DEVLOG.md` template | Documentation |
| 2026-11-11 | Unreal Engine 5.9 + Visual Studio toolchain setup; throwaway `TestProject` (not used in the game) | Tool setup |
| 2026-11-11 | Meshy installed as a global CLI (`meshy-cli`), logged in with the user's own account; the Meshy MCP server was tried first and dropped in favour of the CLI. No assets generated pre-jam | Tool setup |
| 2026-11-11 | fal API key stored in the user environment variable `FAL_KEY` (not in the repo). Key check sent an empty request that queued one default-prompt flux image; output never retrieved, saved or used. No fal assets exist | Tool setup |
| 2026-11-11 | `tools/fal.py`: shell client for fal generation (search, price, run, fetch) with a $ cap, a pre-jam guard and a per-job log in `devlog/fal-generations.jsonl`. Tool only; no assets generated | Script |
| 2026-11-11 | Hyper3D (Rodin) installed as a global CLI (`@hyper3d/cli`), logged in with the user's own account; chosen over its MCP server for scriptability. No assets generated pre-jam | Tool setup |
| 2026-11-11 | Tripo CLI (`tripo-cli`) installed by the user; Tripo UE Bridge plugin zip downloaded to Downloads but not installed anywhere. A throwaway test prompt ("a plain wooden crate") was rejected by the API for insufficient credits (API balance 0; Studio credits are a separate pool), so no asset exists. No assets generated pre-jam | Tool setup |
| 2026-11-11 | NVIDIA DLSS 4.5 plugin 8.7.2 (UE 5.8 package, 757 MB) downloaded from NVIDIA and tried in a throwaway probe project outside this repo (see Log). Nothing from it is in the repo or any game | Tool test |
| 2026-11-11 | `tools/dlss59-port.ps1`: applies the small edits that make NVIDIA's 5.8 DLSS plugin build on UE 5.9 (format casts, version stamps, stale-binary cleanup). Contains none of NVIDIA's source; checked against the copy that compiled (162 files identical apart from line endings) | Script |
| 2026-11-11 | Unreal editor MCP server set to start with the editor (`bAutoStartServer=True` in the throwaway project's `Config/DefaultEditorPerProjectUserSettings.ini`) | MCP settings |
| 2026-11-11 | `tools/uemcp.py`: shell client for the editor's MCP server (list toolsets, call tools, run editor Python, save captured frames) | Script |
| 2026-11-11 | `tools/package.ps1`: command-line Windows package (BuildCookRun), zip with one top folder, 1 GB size check | Script |
| 2026-11-11 | `tools/smoke.ps1`: extracts a packaged zip to a clean folder, starts the game, captures frames, checks for a clean exit | Script |
| 2026-11-11 | `tools/blender/pipeline_probe.py`: Blender to Unreal export test on a throwaway shape (a bent column; a tool test, never game content) | Script |
| 2026-11-11 | `devlog/img/2026-11-11-*.png`: pictures of the tool tests below (Epic's template level, Epic's mannequin and the throwaway shape) | Documentation |
| 2026-11-11 | `tools/pose/posekit.py`, `ue_dump_skeleton.py`, `ue_write_anim.py`, `pose_shot.py`: pose solver (body targets to bone rotations), animation writer and pose photographer. The tool only: no pose or animation is stored | Script |
| 2026-11-11 | `tools/strip.py`, `tools/sheet.py`: motion strip (slowed play, rapid stills) and contact sheet | Script |
| 2026-11-11 | `tools/editor.ps1`: unattended editor build, start, stop and restart | Script |
| 2026-11-11 | `CLAUDE.md`: spend rules, notes from the Official Rules PDF, tool facts | Agent configuration |
| 2026-11-11 | `PLAN.md`: design outline and four-day plan written after the theme reveal (planning, no game content, no in-game text) | Plan |
| 2026-11-11 | Research digests gathered by Claude subagents (parry timing data, character-swap systems, limited animation, UE 5.9 rendering, partner tools); reference reading, no game content | Prompts and notes |
| 2026-11-11 | `tools/new_project.ps1`, `tools/jam_start.ps1`: write an empty C++ project (no template content) and run the first minutes of the jam in one command. Both refuse to run before the contest period; rehearsed on throwaway projects in a temp folder, since deleted | Script |
| 2026-11-11 | `.gitignore` and `.gitattributes` tuned for an Unreal project in a subfolder: keeps the game icon under `Build/`, ignores per-user content and Python caches, and drops the LFS `lockable` flag that would have made assets read-only after each commit | Version control config |
| 2026-11-11 | `tools/gen_character.py`: one command from a text prompt to a rigged humanoid (Hyper3D Rodin generate, then Rodin rigging on the Unreal skeleton template, then download), with a pre-jam refusal that has no override, a dry run, a credit cap, a budget floor and a job log. Only the dry run was run: nothing was sent, no credits spent, no asset exists | Script |
| 2026-11-11 | `tools/audio_check.py`: draws a sound for an agent that cannot hear (waveform, spectrogram, duration, peak, true peak, LUFS, loudest transient, silence at the ends, clipping) and prints one summary line with plain warnings. Tested on tones synthesised with ffmpeg, which were deleted; no audio exists | Script |

## Tools used
Fill in as they're actually used in the game (needed for the "Tools you used" field and partner prizes).

| Tool | What for |
|---|---|
| Unreal Engine 5.9 | Engine |
| Claude Code (Claude Fable 5.2 leading; Opus and Sonnet 5.5 for setup) + Unreal MCP | Coding agent driving the editor |
| Hyper3D Rodin (Gen-2.5, text to 3D, and its rigging on the Unreal skeleton) | The bodies of the whole cast: the accused, the wife, the brother, the faceless figures (judge, gallery, the last charge) |
| Blender 5.1 (scripted, background mode) | Normalising generated bodies; cleaning their skin weights by rule; modelling the sword, sheathed sword, pistol and gavel from boxes; since Nov 13 the small things no generator made (kitchen plates, pot, crocks, tins, clock and hook rail; the bedroom door, sash window, rug and runner; the roof's air unit and vents; the judge's indictment page; the bench top's oak and leather) |
| Meshy (the human's own models; its auto-rig) | Since Nov 13 the cast is the human's: he made Clyde, Vee, the brother, the judge and two elders in Meshy himself. Meshy's auto-rig gave the joints we fit the game skeleton to |
| NVIDIA Kimodo (UE 5.9 plugins `Kimodo` + `AnimGenOffline`, Experimental; run locally on the RTX 4090) | Text-to-motion for the judge's gavel strike, written out as ordinary clips (the shipped game does not need it). NVIDIA Open Model License; Meta Llama 3 as its text encoder, not shipped |
| Unreal Chaos Cloth (built by script through Dataflow) | The coat skirts of Clyde and the judge, the bedroom curtains, the runner on the drawers, the coat and scarf on the kitchen's hook rail |
| Meshy (rigging, text-to-motion; its motion library for the clips listed under Sourced assets) | Generated motion: the wife's plea on her knees, the staggers, the falls to the knees and onto the back. A Meshy rig per body carries its library sword clips onto our skeletons |
| fal: ElevenLabs sound effects v3 | Every sound effect and room tone: blades, pistol, footsteps, the gavel, the slate, fire, wind |
| fal: Google Lyria 3.5 | The four pieces of music (court, home, duel, the last charge) |
| fal: ElevenLabs speech v4 | Every voiced line (the court, Clyde, Vee, Axon; 139 calls by Nov 14) |
| Python with Pillow (scripts written by Claude) | The game's icon and start-up picture (`AsCharged/Scripts/make_icon.py`), contact sheets of test frames |
| Unreal Niagara, built through the Unreal MCP's Niagara toolset (`AsCharged/Scripts/make_fx.py`) | The fire (flame tongues, the glow at its foot, embers, smoke), the sparks off the blades, the gunshot (the bullet's line, muzzle flash, burning powder, smoke). No hand opened the Niagara editor |
| Python with numpy (script written by Claude) | The tiling noise picture the flame and smoke materials are shaped by |
| Tripo v3.1 (text to 3D), run by Codex from Claude's prompt list (`Handoff/props_in/MESHY_PROMPTS.md`) | The environment models: the court's bench, pews, rail, windows, doors, hanging lamps, clerks' desks and the things on the bench (more sets to follow) |
| NVIDIA DLSS 4.5 Super Resolution (UE plugin 8.7.2, ported to UE 5.9 by `tools/dlss59-port.ps1`) | Upscaling the picture on RTX cards; the engine's own upscaler everywhere else. Key 4 on the HELD screen switches it |
| Codex (OpenAI), the second coding agent, reading `AGENTS.md` | Ran the Tripo prop generations from Claude's prompt list, an integration pass on Nov 13, model generation |
| NVIDIA GEM-X (video to motion; Apache 2.0 code, NVIDIA Open Model License weights; run locally on the RTX 4090) | Body motion solved from video: the generated performer clips (`A_Vid_*`, `vidmo_*.bvh`) and the phone takes. The shipped game does not need it |
| fal: Kling 4.0 Flash (image to video) | Short videos of a generated performer doing each move, solved to motion by GEM-X (Vee's ten clips behind `ac.VeeVid`, batch 2, the judge) |
| fal: Seedream v5 flash (text to image) | The first frames of those performer videos (a generated person, nobody real) |
| fal: Z-Image Turbo (and its tiling variant), fal: Patina | The house's tiling surfaces and material maps, its rug and the pictures on its walls |
| fal: Nano Banana Pro (text to image) | Character design sheets on Nov 12, superseded; none is in the game |

## Generation ledger (paid AI calls)
Budgets: fal $30 · Meshy 1,000 credits · Hyper3D Rodin 208 credits (the account showed 431 on Nov 12: 416 subscription + 15 regular; we still plan against 208). Every paid call is logged with
its cost and what is left. fal jobs log themselves to `devlog/fal-generations.jsonl` (`tools/fal.py`);
Meshy, Rodin and any other tool are logged here by hand.

| Date (ET) | Tool | What for (place in the game) | Prompt or input | Cost | Budget left | Kept? |
|---|---|---|---|---|---|---|
| 2026-11-13 23:55 local | Meshy rigging (claude-cast) | The woman in the business suit (the human's background cast, model 2, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `npc/suitw/base.glb`, height 1.68 m, task 01a1d71c-52db-73a6-9ec9-ea1457e20e87 | 5 credits | 239 | Joints used |
| 2026-11-13 23:55 local | Meshy rigging (claude-cast) | The woman with the ponytail (the human's background cast, model 1, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `npc/ponytail/base.glb`, height 1.66 m, task 01a1d71c-52f6-74dd-bd81-411091550c78 | 5 credits | 234 | Joints used |
| 2026-11-13 23:55 local | Meshy rigging (claude-cast) | The man in the three-piece suit (the human's background cast, model 9, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `npc/suitm/base.glb`, height 1.80 m, task 01a1d71c-52da-7327-820c-5d0c8ee8a476 | 5 credits | 229 | Joints used |
| 2026-11-13 23:55 local | Meshy rigging (claude-cast) | The man in the casual shirt (the human's background cast, model 7, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `npc/casual/base.glb`, height 1.78 m, task 01a1d71c-52e7-7299-a9c5-1e25ca18c500 | 5 credits | 224 (read from the API; 20.4%, the last three wait for the human's yes) | Joints used |
| 2026-11-13 19:30 local | Meshy rigging (claude-cast) | Clyde (the human's second Meshy cast, model 10 Male Trench Coat, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `clyde3_base.glb`, height 1.80 m, task 01a1d62c-f156-7102-aad9-50d1a0518714 | 5 credits | 254 | Joints used |
| 2026-11-13 19:30 local | Meshy rigging (claude-cast) | The judge (the human's second Meshy cast, model 4 Male Long Trench Coat, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `judge3_base.glb`, height 1.80 m, task 01a1d62c-f179-7779-91f8-60427f2c568c | 5 credits | 249 | Joints used |
| 2026-11-13 19:30 local | Meshy rigging (claude-cast) | Axon (the human's second Meshy cast, model 3 Male Cardigan, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `axon3_base.glb`, height 1.78 m, task 01a1d62c-f177-74be-bfc2-886492376a1a | 5 credits | 244 (read from the API after all three) | Joints used |
| 2026-11-13 02:21 | Meshy text-to-motion, prime, 6 s (character session) | the judge presiding, second attempt (the swift one put his hands behind his back, against the prompt) | "An old judge stands behind a waist-high bench, leaning forward with both palms resting flat on the bench top in front of him. He stays like this, breathing slowly, turning his head to look around the room, shifting his weight a little. His hands never leave the bench top. His feet do not move." task 01a1d27e-217a-7530-8665-1e45d2de8a56 | 10 credits | 559 | (looked at next) |
| 2026-11-13 01:59 | Meshy text-to-motion, prime, 3 s (character session) | the judge's gavel strike, second attempt (the swift one stopped at chest height, in the air) | "An old judge stands behind a waist-high bench, leaning forward, both hands on the bench top. He raises his right hand with a gavel high beside his head, then swings it down hard onto the bench top at waist height in front of him, arm almost straight on impact, and leaves his hand on the bench. His left hand stays on the bench. His feet do not move." task 01a1d26a-9969-750e-b080-3fec04cc8ccd | 10 credits | 648 | (looked at next) |
| 2026-11-13 01:58 | Meshy text-to-motion, swift, 3 s (character session) | the judge's strike in the court opening (his keyed stance was a statue with hands in the air; the faceless strike lifted the gavel across his face) | "A judge standing behind a bench, his right hand holding a gavel resting on the bench and his left hand flat on the bench. He lifts the gavel up beside his right shoulder, holds it there for a moment, then brings it down hard once onto the bench in front of him to his right and leaves his hand resting there. His left hand stays on the bench. He does not step." task 01a1d269-3b83-7708-9ebc-a65857f03b61 | 3 credits | 668 | (looked at next) |
| 2026-11-13 01:57 | Meshy text-to-motion, swift, 8 s (character session) | the judge's preside in the court opening (his keyed stance was a statue with hands in the air; the faceless strike lifted the gavel across his face) | "An old judge stands still behind a tall wooden bench, both hands resting flat on the bench top in front of his waist, leaning a little forward on them. He breathes slowly, shifts his weight once from one foot to the other, slowly turns his head to look across the room to his left and back to the front. His hands stay on the bench the whole time. He does not walk." task 01a1d268-eb17-7133-8c01-f6da43ed5563 | 3 credits | 671 | (looked at next) |
| 2026-11-13 01:16 | Meshy rigging (character session) | the judge (the human's regenerated Meshy model, hands out, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `Judge_base.glb`, height 1.80 m, task 01a1d242-c69a-768a-b38e-ad6adfba5b3d | 5 credits | 716 | **Kept** |
| 2026-11-13 01:00 | Meshy rigging (character session) | YoungMan (the human's Meshy model, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `YoungMan_base.glb`, height 1.78 m, task 01a1d233-aeac-72f9-a78b-102de3602063 | 5 credits | 721 | **Kept** |
| 2026-11-13 00:59 | Meshy rigging (character session) | ElderlyWoman (the human's Meshy model, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `ElderlyWoman_base.glb`, height 1.62 m, task 01a1d232-b22f-72e1-a029-b539ef4b4fd1 | 5 credits | 726 | **Kept** |
| 2026-11-13 00:58 | Meshy rigging (character session) | ElderlyMan (the human's Meshy model, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `ElderlyMan_base.glb`, height 1.72 m, task 01a1d231-d284-71f0-9786-d22d45cc43d9 | 5 credits (the balance also fell 150 between 00:55 and this call: the human's own Meshy generations) | 731 | **Kept** |
| 2026-11-13 00:55 | Meshy rigging (character session) | Vee v3 (the human's Meshy model, dressed, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `vee_base.glb`, height 1.70 m, task 01a1d216-ecf2-7150-afa2-a7f06e0cb83d | 5 credits | 886 | **Kept** |
| 2026-11-13 00:40 | Meshy rigging (character session) | Clyde v2 (the human's Meshy model, dressed, reduced by us to 60,000 triangles): body joints for fitting the game skeleton, used only as points | `clyde_base.glb`, height 1.80 m, task 01a1d212-9633-7726-8c95-a8b9b23aebeb | 5 credits | 891 | **Kept** |
| 2026-11-12 14:10-14:35 | Hyper3D Rodin generate, fifteen calls, Gen-2.5-Medium, raw mesh (second session) | the street of the new opening, the walk home: three house fronts, a street lamp, fence, hedge, gate, mailbox, car, bicycle, dustbin, tree, bench | one prompt per piece in `Handoff/props/pieces.json` (the car: "no badges, no logos, no lettering, no number plate text") | 7.5 credits: thirteen pieces, and a second attempt at the bicycle and the tree | about 402 credits | **Kept** thirteen; not in the game yet. The tree is weak (a nearly flat fan of branches): to be crossed with a second copy or made another way |
| 2026-11-12 13:15-14:05 | Hyper3D Rodin generate, seventeen calls, Gen-2.5-Medium, raw mesh, 8,000 faces (second session) | the bedroom's new half (screen, bookcase, armchair, low table, trunk, standing lamp), the kitchen (table, chair, stove, counter, sink, lamp, door) and the court (bench, dock, pew, rail), replacing the first day's boxes | one prompt per piece in `Handoff/props/pieces.json` | 8.5 credits, one attempt each | about 410 credits | **Kept** all seventeen; in the level the same evening |
| 2026-11-12 13:55 | fal: ElevenLabs sound effects v3, one job (in `devlog/fal-generations.jsonl`) | the bedroom's room tone, again, after the human heard "a bizzare noise always playing" in it | quiet room tone of a bedroom at night, soft air | $0.03 | about $28.90 of $30 | **Not kept**: it came back almost silent and 43 dB of gain made a worse whine. The tone in the game is made with numpy (`AsCharged/Scripts/make_room_tone.py`), at no cost |
| 2026-11-12 13:32 | fal: ElevenLabs sound effects v3, five jobs (each in `devlog/fal-generations.jsonl`) | the knife fight: knife on knife (two), a shell on the floor, the bedroom door thrown open, the air slowing when a bullet is knocked away | one line each in `AsCharged/Scripts/gen_sounds.py` | $0.013 | about $28.93 of $30 | **Kept** five |
| 2026-11-12 13:06-13:09 | fal nano-banana-pro, one image; then Hyper3D Rodin generate from it (Gen-2.5-High, quad) and rigging (second session) | the accused, art test 3: a body with no face at all, for the human's question about mouths and speech | a written description only (`Handoff/art/NOTES.md`) | $0.15 and 1.0 credit | 418.5 credits | **Not in the game**: a test. The human then chose to make the cast himself |
| 2026-11-12 about 12:30 | Hyper3D Rodin generate, Gen-2.5-High, raw (second session) | the knife: his left hand and hers, in every fight | prompt in `Handoff/held/pieces.json` | 0.5 credit | 419.5 credits | **Kept**: fitted twice, blade down for him and forward for her |
| 2026-11-12 12:35 | fal: Google Lyria 3.5 (in `devlog/fal-generations.jsonl`) | the duel music, again: the bedroom fight and the roof. The first was taiko and wooden clacks; the human on hearing it: "weirdly happy and very japnese??? It's one hell of a sad scene." | "Instrumental film score cue for a tragic fight between a husband and wife at night. Slow and grieving, never heroic. A felt upright piano plays sparse single notes ... a solo cello line ... No drum kit ... no folk or ethnic instruments ... 58 bpm" (whole prompt in `AsCharged/Scripts/gen_sounds.py`) | $0.10 | about $28.95 of $30 after the next row too | In the game; the human has the file to listen to. The first track is kept as `generated/fal/music_duel_v1_taiko` |
| 2026-11-12 12:44 | fal: ElevenLabs sound effects v3, five jobs (each in `devlog/fal-generations.jsonl`) | the pistol fight: a bullet passing close, the reload, the click of an empty pistol, a bullet stopped by cover, the cloth and shoe of a fast step | one line each in `AsCharged/Scripts/gen_sounds.py` (whizz, reload, dry, thud_wood, cloth) | $0.012 in all | about $28.95 of $30 | All five came back audible; not yet heard by a person |
| 2026-11-12 12:25-12:50 | Meshy (second session, on the lead's yes): text-to-motion for the judge's gavel strike (3); a Meshy rig for the brother and his two step clips (11); the accused's reload, library action 170 (3) | the judge is seen to strike ("He never actually hits his gravel??"); the roof duel: the brother's steps and the accused's reload | prompts and task ids in `Handoff/anim/NOTES.md` | 17 credits | 966 | **Kept**: the strike (and a second version of it with the wrist bent, so the gavel meets the bench); steps and reload going into the game |
| 2026-11-12 11:53-11:58 | Meshy animate, library actions on each body's own Meshy rig (second session, on the lead's go, ceiling 60) | the sword move-set of the bedroom duel, so the accused stops being a statue between blows and can act: for him a fighting stance (89), two held guards (147 drawn blade, 149 the sheath in both hands), a guard struck (148), a step aside (156) and back (543), two blows taken (178, 175), two more cuts (97, 240) and the heavy one (102); for the wife and the faceless a fighting stance and a blow taken | chosen by eye from the library's free previews; list and alternates in `Handoff/anim/moveset_candidates.json`, choices in `Handoff/anim/NOTES.md` | 45 credits (3 an action: 11 + 2 + 2) | 983 | Bought; retargeting and measuring under way. Sourced assets (Meshy's library), logged as such when they are imported |
| 2026-11-12 11:42-11:48 | Hyper3D Rodin generate, four calls (second session) | the things held in hands, so that they are held: sword, sheathed sword, pistol, gavel, replacing the box-built ones | prompts in `Handoff/held/pieces.json` | 2.0 credits (0.5 each) | about 420 | Generated; not fitted or judged yet |
| 2026-11-12 11:02-11:10 | Hyper3D Rodin generate, six calls, Gen-2.5-Medium, raw mesh, 8,000 faces (second session) | the bedroom's furniture, replacing the scaled boxes of the first day: bed, wardrobe, nightstand with its lamp, chair, dresser, curtains on their rod | one prompt a piece in `Handoff/props/pieces.json`, in the voice of the bodies' prompts ("simple clean shapes, flat hand-painted colours, low detail") | 3.0 credits (0.5 each) | 424.0 after these | **Kept**, waiting for the art direction: the bed was made both ways first, and the generated one beat the scripted one plainly (`Handoff/props/sheet/bed_scripted_vs_generated.png`). Ceiling was 40 credits |
| 2026-11-12 11:17, 11:25 | fal: nano-banana-pro, two images (second session; each in `devlog/fal-generations.jsonl`) | the accused, art test: the concept image that guides Rodin's image-to-3D | written from the art direction; attempt 1 "painted figurine style at night ... no photographic detail", attempt 2 "a carved and hand-painted wooden statuette", large planes, a smooth mask-like face (full prompts in `Handoff/art/prompts/accused_concept_v1.json`, `_v2.json`) | $0.30 ($0.15 each) | about $29.06 of $30 | Attempt 1 **not kept** (a photographic face went in, so a photographic face came out); attempt 2 **kept** as the picture put to the human |
| 2026-11-12 11:18-11:38 | Hyper3D Rodin: generate from an image, Gen-2.5-High, quad mesh; then rigging (`human_UE`); twice (second session) | the accused, art test attempts 1 and 2: the player's body, on screen in every scene | the two concept images above (`generated/fal/accused_concept_v1`, `_v2`) | 2.0 credits (0.5 a generate, 0.5 a rig) | about 422 by that session's reading | Attempt 2 is the candidate; the human decides on the picture. Ceiling for the test was 25 credits |
| 2026-11-12 09:57 | Meshy rigging (second session) | the wife's body as a Meshy rig, so library sword clips can be applied to her | `wife_ue.glb`, height 1.66 m | 5 credits | 1,092 | **Kept** (reused for every library clip) |
| 2026-11-12 09:58 | Meshy animate, library action 219 (second session) | the comparison: a stock slash against our keyframed heavy blow; then the wife's downward cut | Right-hand Sword Slash | 3 credits | 1,089 | **Kept**: it reads as a sword blow where ours read as a puppet |
| 2026-11-12 10:03-10:10 | Meshy text-to-motion, swift, five calls (second session) | the wife's plea on her knees (her fall); a stagger (the player hit); a fall to the knees and floor; a fall on the back | prompts in `Handoff/anim/t2m_organic.json` | 15 credits (3 each) | 1,056 after the next row too | **Kept** four (stagger, two falls, the second plea); the first plea thrown out (arms up like a surrender) |
| 2026-11-12 10:30-10:50 | Meshy rigging of the faceless and the accused, and their library clips (second session, on the human's yes to a rig per body; this took the blows to 54 credits, over the lead's ceiling of 30) | the faceless figures' four attacks and recoil; the accused's riposte | actions 219, 97, 240, 102, 148 on the faceless; 219 on the accused | 28 credits | 1,028 | **Kept** |
| 2026-11-12 10:06 | Meshy animate, six library actions in one request (second session) | candidates for the wife's sweep, thrust, heavy blow and parried recoil | actions 240, 242, 237, 97, 148, 102 | 18 credits | 1,056 | **Kept** four (97, 240, 102, 148); two rejected on the frames (blade hidden at the hit) |
| 2026-11-12 09:52 | Meshy text-to-motion, swift, 3.5 s (second session) | the enemy's heavy overhead blow in the first duel | a one-handed sword guard, a slow raise overhead, a downward cut (full prompt in `Handoff/anim/NOTES.md`) | 3 credits | 1,097 credits (the account shows 1,100, we plan against 1,000) | **Not kept**: the wind-up reads, the blow looks like lowering an arm |
| 2026-11-12 00:07 | Hyper3D Rodin (generate) | the accused: the player's body, on screen in every scene | full body stylized adult man standing in A-pose, arms held away from the body, lean build, short dark hair, plain charcoal work jacket buttoned up, dull red neckerchief, dark trousers, heavy boots, simple clean shapes, flat hand-painted colours, low detail, calm tired face | 0.5 credits (the balance updated a minute late, so the script logged 0.0) | 430.5 credits | **Kept**: clean A-pose, readable face, 33.8k triangles |
| 2026-11-12 00:12 | Hyper3D Rodin (rigging) | the accused: the player's body, on screen in every scene | see generated/rodin/20261112-060735_accused/job.json | 0.5 credits (same late balance) | 430.0 credits | **Kept**: 68-bone Unreal mannequin skeleton, bone scale 1, 16.9k triangles |
| 2026-11-12 00:35 | Hyper3D Rodin (generate) | the wife: the duel partner in the director's cut, and the figure in the first fragment | full body stylized adult woman standing in A-pose, arms held away from the body, slim build, dark hair tied back in a low bun, plain cream knitted sweater with long sleeves, dark fitted trousers, flat shoes, simple clean shapes, flat hand-painted colours, low detail, calm composed face | 0.5 credits | 429.5 credits | **Kept**: cream sweater, hair in a bun, same style family as the accused |
| 2026-11-12 00:36 | Hyper3D Rodin (rigging) | the wife: the duel partner in the director's cut, and the figure in the first fragment | full body stylized adult woman standing in A-pose, arms held away from the body, slim build, dark hair tied back in a low bun, plain cream knitted sweater with long sleeves, dark fitted trousers, flat shoes, simple clean shapes, flat hand-painted colours, low detail, calm composed face | 0.5 credits | 429.0 credits | **Kept**: same 68-bone skeleton, scaled to 1.66 m |
| 2026-11-12 01:12 | Hyper3D Rodin (generate) | the brother: joins the duel with a pistol, the roof chase, the second fragment | full body stylized adult man standing in A-pose, arms held away from the body, stocky strong build, shaved head, short dark beard, worn brown leather jacket over a grey shirt, dark jeans, heavy boots, simple clean shapes, flat hand-painted colours, low detail, hard watchful face | 0.5 credits | 428.5 credits | **Kept**: stocky, shaved head, beard, leather jacket |
| 2026-11-12 01:14 | Hyper3D Rodin (rigging) | the brother: joins the duel with a pistol, the roof chase, the second fragment | full body stylized adult man standing in A-pose, arms held away from the body, stocky strong build, shaved head, short dark beard, worn brown leather jacket over a grey shirt, dark jeans, heavy boots, simple clean shapes, flat hand-painted colours, low detail, hard watchful face | 0.5 credits | 428.0 credits | **Kept**: same skeleton, scaled to 1.82 m |
| 2026-11-12 01:14 | Hyper3D Rodin (generate) | the faceless figures: the court gallery, and every enemy of the last charge | full body stylized adult figure standing in A-pose, arms held away from the body, average build, plain dark grey business suit, white shirt, narrow black tie, black shoes, the head is a completely smooth blank oval like a tailor's mannequin with no face at all, no eyes, no nose, no mouth, no hair, simple clean shapes, flat hand-painted colours, low detail | 0.5 credits | 427.5 credits | **Kept**: grey suit, black tie, a smooth blank head |
| 2026-11-12 01:15 | Hyper3D Rodin (rigging) | the faceless figures: the court gallery, and every enemy of the last charge | full body stylized adult figure standing in A-pose, arms held away from the body, average build, plain dark grey business suit, white shirt, narrow black tie, black shoes, the head is a completely smooth blank oval like a tailor's mannequin with no face at all, no eyes, no nose, no mouth, no hair, simple clean shapes, flat hand-painted colours, low detail | 0.5 credits | 427.0 credits | **Kept**: same skeleton, scaled to 1.78 m |
| 2026-11-12 00:52-00:58 | fal: ElevenLabs sound effects v3 (11 jobs, each in `devlog/fal-generations.jsonl`) | nine named sounds: parry, heavy parry, swing, tell, hit, pistol, footstep, gavel, slate | one line each, in `AsCharged/Scripts/gen_sounds.py` | $0.022 in all | about $29.98 of $30 | **Kept** nine. Two first attempts (swing, slate, 0.6 s) came back silent and were asked again at 1.0 s; the silent files are kept in `generated/fal/*_silent` |
| 2026-11-12 01:55-02:08 | fal: ElevenLabs sound effects v3 (11 jobs), Google Lyria 3.5 (4 jobs), ElevenLabs speech v4 (8 jobs); each in `devlog/fal-generations.jsonl` | three more effects (sword draw, ricochet, a body going down), six room tones (court, kitchen, bedroom, roof, fire, the hall), four music tracks (court, home, duel, last charge), eight spoken lines (the court, and the accused's two words) | one entry each, in `AsCharged/Scripts/gen_sounds.py` | $0.62 in all ($0.19 effects and room tones, $0.40 music, $0.02 voice) | about $29.36 of $30 | **Kept** all but one: the first sword draw was a faint scrape with a click (kept in `generated/fal/sfx_draw_weak`) and was asked again once |

## Sourced assets (non-original, with license)
Add every non-original asset the moment it's imported. AI-generated content isn't a sourced asset.

| Asset | Source | License | Where used |
|---|---|---|---|
| Sword attack animations (cut, sweep, thrust, heavy, the recoil when a blow is parried) on the wife and on the faceless, and one cut on the accused (his riposte): 11 clips, `AsCharged/Content/Anim/<Body>/A_Atk_*` | Meshy animation library (actions 219, 97, 240, 102, 148), applied by Meshy to a Meshy rig of each of our own three models and retargeted to that model's skeleton; bought 2026-11-12 | Meshy Terms of Service 2.3 and 3.1 (Service Assets: royalty-free, distributable as part of a paid plan's output); read 2026-11-12, quoted in `Handoff/anim/NOTES.md`. The licence is tied to the output it came in, so each body has clips Meshy made for that body (the human chose this route when the second session asked him) | The wife's attacks in the three phases of the duel; the accused's riposte; the faceless have theirs ready |
| Mixamo animations (Adobe): "knife idle", "assasin alt", "Stabbing", a pistol locomotion pack (20 clips) and a locomotion pack (12 clips), downloaded by the human on 2026-11-13 from his Mixamo account; eight imported onto Vee (`AsCharged/Content/Anim/Wife/A_Mx_*`); since Nov 13, 21:30 three of them are her default guard, cut, sweep and thrust in the game (`A_Mx_KnifeIdleB`, `A_Mx_StabB2`, `A_Mx_AltB`, chosen by `ac.VeeGuard`/`ac.VeeCut`/`ac.VeeSweep`/`ac.VeeThrust`), the rest are candidates behind those switches; the raw files are kept out of git (`Handoff/capture_in/mixamo/raw`, untracked) | mixamo.com, via the human's Adobe account | Adobe General Terms / Mixamo FAQ: free to use in games and other projects, commercial included; the raw files may not be redistributed on their own (they ship only inside the packaged game) Vee's guard and her three knife blows in the bedroom fight (audit, Nov 14: in the game by default; sourced, so they earn no score) |
| Mannequin animations (idle, walk, stroll, jog, pistol, hit reactions, deaths), retargeted to our four bodies (`AsCharged/Content/Anim`, 64 files) | Unreal Engine 5.9 template content (Epic Games), on disk with the engine (`Templates/TemplateResources/High/Characters/Content/Mannequins/Anims` and `High/Mannequin`); nothing downloaded | Unreal Engine EULA | Walking and jogging of every body, hit reactions; imported 2026-11-12 15:46 local |
| Cinzel (Regular, Bold), by The Cinzel Project Authors | Downloaded 2026-11-12 from github.com/NDISCOVER/Cinzel (`fonts/ttf`), the family's own repository; licence file from github.com/google/fonts (`ofl/cinzel`) | SIL Open Font License 1.1, no reserved font name; the licence ships in the build as `Content/Fonts/OFL-Cinzel.txt` | The title, title cards, HELD, CUT, the small red labels, the settings headings, the start-up picture |
| Courier Prime (Regular, Bold, Italic), by The Courier Prime Project Authors | Downloaded 2026-11-12 from github.com/google/fonts (`ofl/courierprime`) | SIL Open Font License 1.1, no reserved font name; ships as `Content/Fonts/OFL-CourierPrime.txt` | The charges as the court writes them, the count, TAKE n, keycaps, numbers, the end card's credit |
| Roboto (Light, Regular, Italic, Bold) | Ships with Unreal Engine 5.9 (`Engine/Content/EngineFonts`, `Engine/Content/Slate/Fonts`); nothing was downloaded | Apache License 2.0 (`Engine/Source/ThirdParty/Licenses/ROBOTO_License.txt`) | All on-screen lettering; the start-up picture |
| NVIDIA DLSS Unreal Engine plugin 8.7.2 (`Plugins/DLSS`, `Plugins/StreamlineNGXCommon`, and since Nov 15 `Plugins/StreamlineCore`, `StreamlineDLSSG`, `StreamlineReflex` for frame generation and Reflex; ships `nvngx_dlss.dll`, `nvngx_dlssd.dll`, `nvngx_dlssg.dll`, `sl.*.dll`) | NVIDIA, `2026.07.21_UE5.8_DLSS4.5Plugin_v8.7.2.zip` from developer.nvidia.com (URL in `tools/dlss59-port.ps1`); added 2026-11-12 | NVIDIA RTX SDK License (`Documentation/NVIDIA RTX SDK EULA.pdf` in the zip) | Renders the picture at two thirds size and upscales it on RTX cards. Not in git: restored from the zip |
| Lato (Regular, Bold), by Łukasz Dziedzic | Downloaded 2026-11-14 from github.com/google/fonts (`ofl/lato`); added by claude-notes | SIL Open Font License 1.1; ships as `Content/Fonts/OFL-Lato.txt` | The subtitles, since Nov 14 |
| Permanent Marker (Regular), by Font Diner | Downloaded 2026-11-14 from github.com/google/fonts (`apache/permanentmarker`); added by claude-ui | Apache License 2.0; ships as `Content/Fonts/Apache-PermanentMarker.txt` | Staged for the UI theme's pencil hand (the director's marks); not yet drawn by the game |


**A performer who is not on the team (audit, Nov 14).** The human's wife performed on a phone camera at home during the jam (two knife takes, two takes as the judge), solved to motion with NVIDIA GEM-X. **Not used (the human, Nov 14):** her takes came out worse than the generated-performer videos, so the generated clips are the ones in the game. Her videos never entered the repo; her three solved clips (`A_Cap_Guard`, `A_Cap_Slash`, `A_Cap_Stab`) are to be deleted by the driver, since `/Game/Anim` is always cooked and they would otherwise ride along in the zip unused.

## Submission checklist
All done on 2026-11-16; the detail is in `devlog/SUBMISSION_CHECKLIST.md` and the Log's last entry.
- [x] Packaged Windows Shipping build, tested from the extracted zip (the final zip's unattended run reached the end card at 01:42; he played it from the zip)
- [x] `NumaNuma_AsCharged.zip`, 966,759,589 bytes, uploaded to his itch.io page and submitted to the jam at 02:30:32
- [x] Team name NumaNuma, his name and contact email, solo
- [x] Game name
- [x] Gameplay video: 56.3 s, 1920x1080, play from the first frame, an unlisted link
- [x] Dev log link
- [x] Tools used
- [x] Sourced assets list
- [x] Pre-jam declarations

## Log

### 2026-11-11 (pre-jam)
- Set up UE 5.9. First test project failed to compile: UE 5.9 bans the MSVC 14.51 toolchain
  that VS 2026 ships by default. Fix: installed the MSVC 14.50 component through the VS Installer;
  TestProject editor target then compiled successfully.

#### NVIDIA DLSS 4.5 on UE 5.9 (tool test, throwaway project outside the repo)
Goal: a feature that qualifies for the NVIDIA RTX Award. NVIDIA's DLSS 4.5 plugin (8.7.2) lists
UE 5.5-5.8 only, and the NvRTX branches stop at 5.8. We run 5.9, so we tested whether the
5.8 plugin can be ported. Who did what: the human approved the download; Claude did the port and
read the logs.
- The 5.8 sources fail on 5.9 in two shallow ways: UE 5.9 statically checks printf formats (the plugin
  prints enums and int64 with `%d`/`%u`), and the plugin descriptors say `EngineVersion 5.8.0`, which
  makes UE skip them in unattended runs. Fixes: 9 one-line format casts, `bValidateFormatStrings = false`
  in the probe's targets, descriptors restamped to 5.9.0. No logic changed.
- Result: 24 modules compile against 5.9, and a headless 5.9 editor on an RTX 4090 loads DLSS-SR
  8.7.2, Streamline 8.7.2 and NIS; `NVSDK_NGX_D3D12_Init` with EngineVersion=5.9 returns Success;
  Streamline reports Reflex, DeepDVC and DLSS-FG as supported and loaded.
- Render test (offscreen, 1920x1080, Epic's template level, UE 5.9, RTX 4090): A native, B TSR at 50%,
  C DLSS at 50%. Only C's log shows `Creating NGX DLSS Feature SrcRect=960x540 DestRect=1920x1080`, so
  DLSS Super Resolution ran and upscaled 540p to 1080p; A and B create no DLSS feature. PSNR against
  native: TSR 45.6 dB, DLSS 47.2 dB. The template floor is soft and static, so this does not show
  whether DLSS looks better than TSR; that needs a detailed, moving scene in the real game.
  The 4090 reports DLSS modes Ultra Performance 33%, Performance 50%, Balanced 58%, Quality 67%, DLAA 100%.
  ![Same crop: native, TSR 50%, DLSS 50%](devlog/img/2026-11-11-dlss-probe-compare.png)
- Not yet shown: a packaged Shipping build with DLSS, and Frame Generation actually presenting frames.
  Multi Frame Generation needs an RTX 50 card and cannot be tested on the 4090.
- The NVIDIA RTX SDK license allows shipping these DLLs in an application with "material additional
  functionality". Modified plugin source stays out of the repo until the jam project exists.

#### Theme reveal and brainstorm: "Director's Cut" (planning only, no game content)
- Claude's first proposal carried over the human's earlier fighting-game ideas with film edits as
  moves. The human asked to forget the old project and look at the theme alone, so Claude listed
  fourteen readings of it.
- The human's own first idea won: a short version that leaves questions, then a director's cut that
  replays it with scenes restored. Claude's objections: judges may never reach the second pass,
  replays are boring, and a mystery is expensive. Answer: a ninety-second first cut made of fragments,
  with the missing scenes being the gameplay.
- The human pitched the assassin, the court and the public image of a monster. Claude refused one
  part on the rules: forced on-screen killing of pleading innocents is not Teen (rule 8). Fix both
  agreed on: the cut lands before the blow, so the edit is the liar.
- The human: he must really have killed them, with reasons. Claude: they were handlers placed in his
  life. The human added the court opening with a gavel on every charge and a final rampage; Claude
  added a parry-only first phase because he will not fight back, which doubles as the tutorial.
- The human overruled Claude on the rampage's location: a second place, a fever dream of faceless
  figures. It is cheaper than Claude's street and safer for the rating.
- The plan is in `PLAN.md`. Working title "As Charged".

#### Three proofs before the start (tools only, on the throwaway TestProject)
Who did what: the human opened the editor and answered three questions. Claude (Fable 5.2, in
Claude Code) did the rest and wrote this entry. Nothing here is game content.

**1. The agent can see and drive the editor.**
- Problem: the editor's MCP server refused connections even with the Unreal MCP plugin on.
  Cause, read from the plugin's source: `bAutoStartServer` defaults to false. Fix: one line in the
  project's `Config/DefaultEditorPerProjectUserSettings.ini`; the server then listens on
  `127.0.0.1:8000/mcp` as soon as the editor opens.
- The server exposes 112 toolsets behind four meta-tools: Blueprints, materials, Niagara,
  MetaSounds, UMG, Sequencer, Control Rig, AI, mesh/texture/audio import, play-in-editor, input
  injection, console, logs, live coding, profiling, scene capture, and Python in the editor.
- Seeing: stills of the level (offscreen) and of the player's camera during play work even with
  the editor minimised. Video recording needs the editor window visible.
- Driving: Claude started play mode, held the move stick, jumped, and captured the frame mid-air:
  ![The agent drives the template character](devlog/img/2026-11-11-agent-drives-testproject.png)

**2. A Windows Shipping package builds and runs from the command line.**
- `tools/package.ps1` on TestProject: 5.6 minutes, 543 MB on disk, 389 MB zipped. That is the
  floor for a template-sized game, so the 1 GB limit leaves about 600 MB for our own content.
- `tools/smoke.ps1` extracted the zip to a clean temp folder, started the game windowed, moved the
  view to two cameras, saved a screenshot of each and let the game exit: no crash, 53 seconds.
  ![Frame written by the packaged build itself](devlog/img/2026-11-11-packaged-build-frame.png)
- The package carries app-local runtime DLLs so it starts without a Visual C++ install.

**3. Blender to Unreal keeps a skeleton intact.**
- Test object: a 2 m column on a four-bone chain with a side arm and a nose marker, plus a
  one-second bend, built and exported by script in background Blender 5.1.
- Checked in Unreal against numbers recorded in Blender: bone names and parents, bounds, and every
  bone's position at rest and at the animation's peak.
- GLB: exact. 0.000 cm position error, bones at scale 1, no extra root bone. One catch found and
  fixed: without "slide to zero" the clip starts one frame late (0.55 cm error at the peak).
- FBX: positions exact, but every bone arrives with scale 100 (the unit conversion lands on the
  root bone). Decision: skeletal assets travel as GLB.
- Axes: Blender (x, y, z) metres become Unreal (100x, -100y, 100z) centimetres, so a character
  facing -Y in Blender faces +Y in Unreal.
  ![The probe in Blender](devlog/img/2026-11-11-probe-in-blender.png)
  ![Both imports posed in Unreal](devlog/img/2026-11-11-probe-in-unreal.png)

#### Four more proofs before the start (tools only, on the throwaway TestProject)
The human said "go for your proofs"; Claude (Fable 5.2) ran them. Nothing here is game content.

**4. C++ changes go live without restarting the editor.**
- Claude edited a function in the template character, called the editor's Live Coding compile
  through the MCP, started play mode and measured the result: 9 seconds to compile, change
  confirmed in play 2 seconds later.
- A new property plus a brand-new actor class (new files): 16 seconds, both usable at once.
- Catch: Live Coding leaves the DLL on disk stale, so a real build has to run before packaging.

**5. A pose can be authored as a picture, not as joint numbers.**
- The earlier project failed on poses written blind as dozens of joint angles. `tools/pose/posekit.py`
  takes a pose as a few targets in the side-on picture (hips, chest, head, hands, feet, in
  centimetres forward/left/up) and solves all the bones: two-bone IK for the limbs, the twist
  spread along the spine, heel lift pivoting on the ball of the foot, finger curl.
- It checks itself offline (targets hit exactly, bone lengths unchanged), writes the result as a
  real AnimSequence through the editor's Python, and photographs it from a duel camera.
- First attempt, six targets, on Epic's mannequin (a throwaway test pose, not kept):
  ![A stance solved from six targets, side and front](devlog/img/2026-11-11-pose-from-six-targets.png)

**6. Motion can be judged frame by frame without video.**
- The editor only records video while its window is on screen. `tools/strip.py` slows the game to
  a fifth, drives the inputs and grabs a still about every 20 ms of game time, then tiles them:
  ![A jump as twelve stills about 21 ms apart](devlog/img/2026-11-11-motion-strip.png)

**7. The editor restarts unattended.**
- `tools/editor.ps1 -Action restart`: exit, rebuild the editor target, relaunch, wait until tools
  answer. Under a minute with warm shader caches.
- Problem found: UnrealBuildTool refused to build ("Live Coding is active") for a moment after the
  editor had already exited. Fix: wait for the Live Coding console to close, and retry.

**8. The first hour was rehearsed end to end.**
- `tools/new_project.ps1` writes an empty C++ project: no template content, MCP and toolsets on. It
  refuses to run before the contest period; the rehearsal used a throwaway name in a temp folder and
  was deleted afterwards.
- Timings on the throwaway: created in seconds, built in 54 s, editor ready for tool calls in 19 s
  with all 112 toolsets, Shipping package in 1.5 minutes, smoke test passed from a clean folder.
- The empty package is still 385 MB zipped: the engine's default map and default plugins are most of
  it. Trimming that is a day-two packaging job, not a risk to the 1 GB limit.
- Three problems found and fixed in the tools:
  - A project path longer than 260 characters fails the build. Rule: keep the project path short.
  - The editor's MCP server silently failed to start: another editor (a parallel session's probe) held
    port 8000. The jam project now uses its own port, 18059, and `tools/editor.ps1` asks the server
    which project it serves before trusting it.
  - PowerShell treated a tool's stderr as a fatal error and killed the wait loop.

**Research before design.** Five Claude research agents gathered sourced reference data while the
proofs ran: parry timing windows and anti-mash rules, character-swap systems, limited animation and
impact numbers, Unreal 5.9 rendering notes, and what each partner tool does and costs. Digest:
`devlog/research/2026-11-11-pre-jam-research.md`. It is reference reading, not a design.

**The rules, read in full.** Claude read the Official Rules PDF (updated Nov 5). Two things changed
how we work: sourced assets "will not be reviewed or scored" (15c), so anything we want judged is
generated or made by us; and a team may not submit more than once (2), so there is one upload to
the jam, at the end.

### 2026-11-12 (day 1)

> **Now (23:10 local, Nov 12): we work through the game in order, start first. The launch is being iterated.**
> The human's new way of working (22:25): "let's work chronoligically ... perfect one thing at a time". Builds are
> reviewed on this PC now (`Packaged\AsCharged\Windows\AsCharged.exe`), no longer sent to the laptop.
> **Exists:** a boot map with two word cards, the title with its red rule filling while shaders are prepared, a
> first main menu (begin, settings, leave). Timed in a package, warm cache: 6.7 s engine start under the start-up
> image, cards 6.5 s (3 s of that is the first-run machine measurement, hidden under a still card), menu ready at
> 17 s; 440 pipelines made before the film, 10 during it.
> **His verdict:** the main menu and the settings "look godawful ... if we are going for the court theme, the UI
> should be as fun and creative too". Proposed and waiting for his yes: the menu as the judge's bench.
> **Refused, with the rule quoted:** partner and tool logos on splash cards (Official Rules 15(d): one logo, the
> engine's, and that one needs Epic's trademark licence from him).
> **His decisions tonight:** names Clyde, Vee, Axon, the handler; the film opens on darkness, the hammer, the gavel
> on its block, a court session already running; kneel, carry and light are in.
> **Waiting on him:** ~~the bench menu yes/no~~ (yes, 23:10; built since, see 01:35 below); a yes to clear this PC's shader cache for a true first-launch test.
>
> *20:40 local, for the record:* build `AsCharged_2037.zip` went to the share, with the laptop notes worked through.
> Same address: `http://192.168.2.72:8765`. It is packaged and it played itself to the end card (205 s, 8.8 ms a frame).
> **Fixed in it:** the constant noise (it was the bedroom's room tone; replaced), the mouse on the hold screen and
> in the settings, the key hints, the camera (walls stop it, tall furniture stops it, and with your back to a wall
> you are no longer drawn in front of your own lens), the first frame of the first fight, and the kitchen and the
> court have generated furniture.
> **Not fixed:** the black start-up. The loading card crashed the packaged game at launch, inside the engine's
> loading-screen code; it is out again and the next attempt is a small boot map.
> **Not in it yet:** the street opening (its thirteen pieces arrived at 20:35), the rewritten script
> (`AsCharged/SCRIPT.md`, waiting for your read), your character models, cloth that moves.
> **Your part:** read the script; make the characters in Tripo (high detail, A-pose, no rig, GLB into
> `Handoff\characters_in`).
> Spent so far: about 29 Rodin credits of 431, 150 Meshy of 1,100, $1.10 of fal's $30.
>
> ![The first frame of the first fight, before and after: the camera sat on the bookcase](devlog/img/2026-11-12-camera-bookcase-before-after.png)
>
> *19:25 local, for the record:* **a build for your laptop, with the fights on pistol and knife.**
> On the laptop open `http://192.168.2.72:8765`, take the newest `AsCharged_HHMM.zip`, extract it, run
> `AsCharged.exe`. It is packaged, and it played itself to the end card (202 s, 8.9 ms a frame).
> **Controls:** WASD and mouse; **left mouse** fires the pistol (six rounds, **R** reloads); **right mouse** raises
> the knife: on time it knocks a bullet or her blade away and your next shot is steady, held it only stops
> blades; **Space** is a quick step; Shift hurries; Esc holds the film (S settings, Q quit); **M** marks a moment
> for me. He will not shoot his wife until the story turns.
> **New tonight:** the katana is gone (she has a knife), the judge strikes his gavel, the duel music is the sad
> piece you liked, things sit in closed hands, six pistol sounds, cover on the roof, and you can no longer
> fall off it. **Not done:** no person has played this build; the bedroom is still its old size and the sets
> are still boxes (kitchen and court furniture are being generated); the last charge still uses the sword.
> **Your call:** the faceless figure as the look for the whole cast (picture below), yes or no.
> Spent so far: about 14 Rodin credits of 420, 150 Meshy of 1,100, $1.05 of fal's $30.
>
> ![No mouths: today's accused, attempt 2, and the faceless figure](devlog/img/2026-11-12-art-test-accused-faceless.png)
> ![The packaged build playing itself: the knife fight, the brother at the door, she is no longer spared, the roof](devlog/img/2026-11-12-knife-and-pistol-selfplay.png)
>
> *Earlier today, for the record:*
> **Status for Sheru (updated 14:44 UTC / 15:44 local).** The game is whole, has sound and a look, and
> the packaged Shipping build has played itself from the title to the end card from a clean folder
> three times now (latest: 202 s, 39 pictures, no crash; fifth package of the day, 397 MB zipped).
> It runs about six minutes in a person's hands: the court and its three counts, the three
> one-button fragments, the director's cut (home, her duel in three phases, the brother's bullets,
> the draw, both falls, the roof, the fire), the fourth count as a montage where every press is a
> kill and a cut, and the plea, "As charged."
> New since 02:30: the roof is a pistol duel (aim, fire, stop his bullets); in the bedroom the
> brother will not fire through his sister, so where you stand matters; the wide frame can no
> longer get stuck behind furniture; the shoulder camera no longer ends up in the back of his head
> when he is pushed to a wall; and the on-screen lettering is designed now (no font was downloaded:
> it is the engine's own, in four cuts). Question 4 below still stands if you want a different face.
> Also new (03:40 ET): a simulated player with human reaction times now plays the duels for me, and
> the first duel's opening blows are eased because of what it showed. Numbers in the log below.
> Also new (04:05 ET): on its first launch on a machine the game now measures it and picks its own
> picture quality (judges' machines are not a 4090); you can still press 1 2 3 while the game is held.
> Also new (04:28 ET): the sound was mixed by measurement (nobody here can hear): every spoken line
> at one loudness, the music steps back under speech, room tones pulled down, the fire and the
> bullet-deflect lifted, the whole mix 3.5 dB up. Two clips to listen to without playing:
> `devlog/audio/2026-11-12-court-mix.mp3` and `devlog/audio/2026-11-12-roof-and-last-charge-mix.mp3`.
> The game also has an icon and a start-up picture now.
> Direction from Sheru at about 10:40 local: no more audio work or audio spend while he cannot
> listen; put the time into environment, lighting, art style, gameplay and UI. Stylised, not
> realistic; use the dark, with small bright lights; use NVIDIA's ray tracing features.
> Since then every set has been dressed (court, kitchen, bedroom, roof, yard): pictures in the log.
> New at 12:18 local: a settings screen (ESC to hold the film, then S). Six pages, a short list or every
> setting, the film live behind it, a measured frame rate, DLSS and ray tracing choices, calibration
> with a test card, five sound faders, parry help. It works in the packaged build by self-play; no
> hand has pressed its keys or clicked it yet, so please try it. Two open fonts are proposed below.
> New at 14:55 local: **the fire is a real particle system now.** You stopped me at about 13:45 ("Whys
> fire not a particle effect...? Why do I see triangles...", then "Please no more shortcuts"). You were
> right: the flames were cone meshes moved by code. They are gone. The fire is Niagara: flame tongues,
> a glow at the foot, embers, smoke, built by script through the editor's Niagara tools. Picture below.
> Sparks and gunshots followed the same afternoon: sparks off the blades, the bullet's line, a muzzle
> flash with burning powder and smoke are particle systems too (second picture below).
> **Your two rulings of 15:20 local are in.** (1) The camera: no more cutting away. A fight is played
> from your own camera from first blow to last and your feet stay yours; only story beats cut (court,
> fragments, the draw, the falls, the last charge). `ac.Cut 1` shows the old way if you ever want to
> compare. (2) The animation: you were right, and it was not the remote stream; bodies only snapped
> between held poses. Being rebuilt now: a real blend between poses, real walking and jogging clips
> under the stance (15 clips per body are already made by the second session, from the engine's own
> mannequin motion), hit reactions; sword clips are that session's next job. Not in a build yet.
> The night sky is drawn now (stars, a moon with a face) instead of 190 glowing balls.
> Shortcuts still to replace: furniture and props that are scaled boxes; the settings screen and HUD
> drawn by code on the canvas.
> **The animation is in (16:05 local):** poses blend instead of snapping, real walking clips drive the legs
> under whatever stance the body holds, the trouser webbing is gone. **Sword blows are real swings now
> (17:02 local):** the wife's four attacks, her recoil, his riposte, and her plea on her knees in motion.
> Packaged and self-played to the end card.
> **17:15 local: your review of the whole game is in the log below, in your words.** My answer to your
> point 12 and the plan that follows are in the same entry. In short: today's build is tagged as the
> fallback; nothing more gets widened until one minute of the game is finished quality and you have
> played it. Tonight you get a picture to say yes or no to (the art direction); by midday tomorrow a
> minute to play.
> **17:40 local: a build for you to play, and a key to mark what is wrong.** `Packaged/AsCharged/Windows/AsCharged.exe`
> is this hour's game (packaged, self-played to the end card twice, 8.2 ms a frame). While you play, press **M**
> whenever something looks or feels wrong: the game keeps a screenshot and one line of what was going on, and I
> read them afterwards. No typing, nothing to remember. They land in `%LOCALAPPDATA%\AsCharged\Saved\PlayNotes`.
> **Your point 14 is measured.** In the first duel the accused shows exactly the same pose as the frame before on
> a third of all frames, and on 86 % of them no bone moves a millimetre (the wife: 10 %): he stands as a statue and
> twitches into each parry,
> next to an enemy who never stops moving. Nothing pops and nothing is slow; he is simply not alive between
> blows. The chart is below. The cure is the one already planned (all motion from clips), and it now has a number
> to beat: no statue frames.
> **The art test has two pictures** (below): the accused rebuilt from a concept image at Rodin's high tier.
> Attempt 1 is better than today's body everywhere but has a photographic face; attempt 2 is the carved and
> painted figure the direction asks for. Say yes or no to attempt 2.
> **Needs you:** the fights were paced for the old camera; on the roof you can now fire without pause.
> I will retune with the simulated hand, but only you can say if it feels right.
> Cost so far: 6.5 Rodin credits of about 430, $0.94 of fal's $30, 72 of Meshy's 1,100.
> **To play:** open `AsCharged/AsCharged.uproject`, press Play (or run `Packaged/AsCharged/Windows/AsCharged.exe`).
> Space is the one button. In a duel: WASD, mouse, Space or left click to parry; right mouse aims,
> left mouse fires (pistol out). Esc holds the game (Q leaves, 1 2 3 picture quality).
> M marks a moment (see above). Console (`), in the editor's Play only (the packaged game has none):
> `ac.Beat 0` practice room, `ac.Beat 11` first duel, `ac.Beat 13` blades and bullets,
> `ac.Beat 21` the last charge, `ac.Voice 0` text only, `ac.ShowTiming 0` hides the timing readout,
> `ac.MouseSens 1.5` faster mouse, `ac.AutoPlay 1` watch it play itself.
> **What I need from you, in this order:** (1) play it through once and tell me where it lost you;
> (2) play the duel and tell me if the parry is fun (the readout says how early or late you were);
> (3) listen: the music, the court's voice (keep it or go text-only?), the blade sounds;
> (4) may I download one or two open-licence fonts for the titles? The engine's default is all I have;
> (5) the end card says "by one person and one AI": tell me the names you want there, and the team name.
> One loose end: an empty folder `D:\c` from a path mistake of mine; a safety check stops me
> deleting it. It holds nothing; delete it when you like.
>
> ![Art test, attempt 2: today's accused, attempt 1, attempt 2, and a variant that failed](devlog/img/2026-11-12-art-test-accused-v2.png)
> ![The first duel, frame by frame: the accused is a flat line, the enemy is not](devlog/img/2026-11-12-motion-probe-duel1.png)
> ![The fire as particles](devlog/img/2026-11-12-fire-particles.png)
> ![A shot on the roof: line, muzzle, sparks](devlog/img/2026-11-12-shot-and-sparks-roof.png)
> ![The look book](devlog/img/2026-11-12-lookbook-after-look-pass.png)
> ![The packaged build playing itself, one picture per beat](devlog/img/2026-11-12-packaged-selfplay.png)

- **00:02 ET. Start.** The contest period opened at 00:00 ET (06:00 local). Claude started alone, as
  agreed the evening before, by running `tools/jam_start.ps1 -Name AsCharged`.
- **Problem in the first minute.** The project files were written, but the first build stopped with
  "Unable to build while Live Coding is active". Cause: an Unreal project-browser window left open
  since the evening (no project loaded, checked in its log: "Running engine without a game") still
  held the engine's Live Coding lock. Fix: closed that window, built again (38 s), editor up on its
  own port after 29 s. The start script's own retry loop could not have fixed this; noted for
  `tools/editor.ps1`.
- **00:04 ET. First commit of the contest period**, `6d90f0c` "Jam start: empty AsCharged project":
  the `.uproject`, four config files and the empty C++ module. No gameplay, levels or assets.
  Everything in the game from here on is made inside the contest period.
- **00:10-00:25 ET. The core in grey boxes** (commit `769de59`). Claude wrote the C++ in one pass:
  player (heavy movement, over-the-shoulder camera, aim, hitscan pistol, a one-button parry with a
  timing window and a lockout so mashing buys nothing), an enemy that attacks in strings of blows
  with a held wind-up as the tell, a subsystem that owns game time (hitstop) and the cut, a HUD
  drawn on the canvas, and "falling is a retake" (cut to black, TAKE 2). Every feel number is a
  console variable (`ac.ParryWindow`, `ac.Hitstop`, `ac.CutTail`...), so it can be tuned in play.
  Input actions and the room are built by editor Python scripts kept in `AsCharged/Scripts/`.
  The first compile passed; live recompiles take about ten seconds.
- **Decision: when the cut happens.** The plan said each parry cuts to a side angle. Looking at the
  first strips, the first blow of every exchange was read from behind the player's own body, half
  hidden. Changed: the film cuts to the side-on frame the moment the attacker commits, and stays
  for the whole exchange. Over the shoulder is for walking and shooting; the flat frame is for
  blades. Two cameras, two verbs. It is also the theme: the cut is the mechanic.
  How this shows the theme: every exchange is an edit.

  ![Grey-box cut](devlog/img/2026-11-12-greybox-cut.png)
- **Problem: the side camera looked into a pillar.** One swept line from the camera to the middle
  was not enough; a pillar off that line still hid a fighter. Fix: three swept lines (both fighters
  and the middle), take the side with the most room, pull in and widen the lens if both are tight.
- **00:07 and 00:35 ET. Bodies.** One Rodin generation each for the accused and the wife, then
  Rodin's rigging on the Unreal skeleton (0.5 credit per step, 2 credits in all, in the ledger).
  Claude looked at each model from four sides (`tools/blender/look_glb.py`, written for this)
  before paying to rig it. Both were kept on the first attempt.

  ![The accused, as generated](devlog/img/2026-11-12-accused-generated.png)
  ![The wife, as generated](devlog/img/2026-11-12-wife-generated.png)
  - Problem: the rig step failed first with "bone_template must be equal to one of the allowed
    values". The CLI's help says `ue`; the service wants `human_UE` (found in the CLI's schema
    file). Nothing was charged for the failed call. `tools/gen_character.py` corrected.
  - Problem: Rodin's FBX arrives in Unreal with a root bone scaled 100 and the model's origin at
    its waist. Fix: `Scripts/blender/prep_body.py` puts the feet on the floor, sets the height
    (1.80 m and 1.66 m), applies transforms and exports GLB, which arrives exact with bone scale 1.
  - The ledger first showed 0.0 credits per call: the balance updates a minute late. Corrected by
    hand from the balance read afterwards (431 to 429).
- **00:25-00:50 ET. Poses instead of animation** (commit `759ea37`). No animation graph. A fighter
  shows one key of a pose library at a time and snaps to the next; walking steps through its keys
  by ground covered, so feet stay near planted. The 29 poses are written as targets ("left hand
  here, hips this low, blade pointing there") in `AsCharged/Poses/fighter.json`; the pre-jam solver
  turns them into bone rotations for each body, scaled to its size, and photographs every pose.
  Claude extended the solver during the jam: palms from handedness (the old guess failed on a
  T-pose), a `blade` direction for held things, and grip frames so the sword sits in the fist.
  The sword, the sheathed sword and the pistol are boxes modelled by a Blender script.
  What the human did in this hour: slept. What the AI did: everything above.
  - Problem: the editor froze inside a "save everything" call and had to be ended; unsaved imports
    were lost. Fix: `Scripts/import_assets.py` re-imports every model and saves folder by folder
    (one command), and nothing calls "save everything" any more.

  ![First fight, real bodies](devlog/img/2026-11-12-first-fight-strip.png)
- **00:52-00:58 ET. First sounds** (commit `a369432`). Nine effects, one fal job per named place,
  about two cents in all. Claude cannot hear, so each file is judged by its picture: waveform,
  spectrogram, peak and loudness (`tools/audio_check.py`). That caught two files that came back
  silent (peak -58 dBFS); both were asked again with a longer duration and were fine. The human's
  ears are still the real test.
  - Problem: Python could not complete the certificate chain of fal's download host. Fix: the
    download falls back to `curl`, which uses the Windows certificate store. Verification stays on.
  - Problem: the editor crashed on play after a live patch that added a class and members.
    Rule since then: a header change gets a full rebuild and restart (about 40 s); only function
    bodies are patched live.
- **01:00-01:11 ET. Four blows, four guards** (commit `3abc987`). A "pose stage" was added to the
  game itself: two console variables hold both bodies on chosen pose keys in the duel frame, and a
  script photographs any list of pairs. Writing a pose became: edit a few numbers, bake, look.
  With it Claude wrote the cut, the flat sweep, the thrust and the overhead chop, each as wind-up,
  tell, the blow stopped on the guard, and the blow carried through, with the guard that answers
  each. The parry button stays one button; the body shows the right guard.

  ![Four attacks, beat by beat](devlog/img/2026-11-12-four-attacks.png)
- **01:11-01:27 ET. The film's spine** (commit `98bdeee`). A director object runs the game as beats.
  Court, count, gavel, fragment, three times; then the turn. Sets are separate grey rooms that
  nothing connects: the film moves by cutting. A wall between a camera and its subject is lifted
  out of the picture and keeps its shadow, so rooms can be shot from outside like stage sets.
  The judge raises the gavel through each count: the same wind-up and blow as the duel.
  How this shows the theme: the first act is the theatrical cut, built from the same poses and
  rooms the director's cut will play in full; the player presses the button that the court calls guilt.
  - Decision: the judge and the gallery are the faceless figure too. The court and the network
    wear the same suit; the last charge will be fought against the same body.
  - Problem: the film ran three times too slow in captures. The editor throttles itself to a few
    frames a second when its window is not in front, and the film's clock capped long frames.
    Fix: throttling off in the project's editor settings, and a higher cap.

  ![The first act](devlog/img/2026-11-12-film-first-act.png)
  ![Into the director's cut](devlog/img/2026-11-12-directors-cut-duel.png)
- **01:27-01:44 ET. The rest of the director's cut** (commit `6735806`). A pistol shot became a
  fifth blow: wind-up is the raised pistol, the tell is a glint and a rising tone, the bullet is a
  line of light for two frames. A shot is read in the same side frame as a blade, only wider:
  two figures across a room. Only one fighter attacks at a time; the combat code hands out turns.
  Parries fill a meter; when it is full he draws, and from then on a parried string is answered
  with a cut and a parried bullet goes back where it came from. No new button: the one button
  still only defends, and now defending hurts.
  The two "falls" reuse the fragment frames exactly, but nothing cuts away: he raises the blade on
  one press and brings it down on the next, and the screen goes black without a gavel.
  The plea is the title: "How does the accused plead?" "As charged."
  How this shows the theme: the same two frames are played twice with opposite meaning.
  - Problem: a test run sat frozen on one frame for 200 seconds. Cause: the pose stage's console
    switches were still on from the previous play session, and resetting them in code was ignored
    because a value typed in the console outranks a value set by code. Fix: every play start
    resets the tuning switches at console priority.

  ![A pose pair on the stage: the bullet sent back](devlog/img/2026-11-12-brother-riposte-stage.png)
- **Decision: the last charge is a montage, not a brawl.** The plan said "sword out, one-hit kills,
  generous aim". Building a crowd brawler that feels good would cost a day. Instead every press of
  the one button is a kill and a hard cut to a new composed frame, the count running ahead of the
  hand to 114. The player has spent the game being cut by the court; now he is the one cutting.
  It needs no new mechanics and uses the poses and the camera that exist.
  How this shows the theme: the edit itself is the player's verb.
- **01:44-01:50 ET. The warm minute and the last charge** (commit `1843af7`). Both worked on the
  first run. The hall of the last charge is the court and the house put together wrong, under red
  light, with twenty-four faceless figures standing in rows.

  ![The hall](devlog/img/2026-11-12-last-charge-hall.png)
  ![A kill, a cut](devlog/img/2026-11-12-last-charge-kill.png)
- **01:46 ET. First Shipping package, a day ahead of plan.** 523 MB on disk, 376 MB zipped, built
  in 2.3 minutes, and it launched from a clean folder, showed its title card and closed without a
  crash report (`tools/package.ps1`, `tools/smoke.ps1`, both written before the jam).
- **01:50-02:00 ET. Being playable by a stranger** (commit `915d2d8`). Esc holds the game; a line of
  text says how to walk, when to press, and that the same button stops a bullet; the mouse turns
  faster. A test with no parrying showed the retake loop works in every phase.
  - Problem: the brother never fired. He kept backing away to get his distance and the bedroom
    wall was behind him. Fix: after a moment of backing off, he shoots from where he stands.
- **01:55-02:12 ET. Sound and look** (commit `9884dae`).
  - Sound. Four pieces of music, six room tones, three more effects and eight spoken lines, each
    one job with a named place, 62 cents in all. Music and room tone are two "beds" that cut with
    the picture like everything else; the fragments have no music at all, so nothing tells the
    player what to feel about what they are made to do. The court speaks with one older voice; the
    accused speaks twice in the whole game: "As charged."
    Claude still cannot hear. Each file was checked as a picture; one sword draw was a faint
    scrape with a click at the end and was asked again. The human's ears decide what stays.
  - Look. A "look book" script jumps through the film and tiles one frame per key shot, so each
    lighting change is judged across the whole game at once. Then the sets were rebuilt by script:
    plain boxes painted one flat, slightly uneven colour; one hue of light per set and most of the
    frame dark; air that shows light where it passes and has no light of its own; fixed exposure,
    grain, vignette. The court has one cold shaft from a window above the judge. The kitchen has
    one lamp over the table. The bedroom has a lamp against a night window. The roof has a moon
    and a city of dark boxes with lit windows. The house burns: a light that never holds still
    and embers going up, both a few lines of code.
  - Decision: sets are stage sets. The over-the-shoulder camera was being pushed into the back of
    his head by the wall behind him in small rooms. Now it passes through room walls and the wall
    in its way is lifted out of the picture, keeping its shadow, the same trick the side frame uses.
  - What AI did: everything in these entries. What the human did: slept. His turn comes when he
    wakes: his hands and ears are the tests no script here can run.

  ![The look book after the look pass](devlog/img/2026-11-12-lookbook-after-look-pass.png)
- **02:12-02:25 ET. The packaged build plays itself** (commit `16c2d49`). The first smoke test only
  proved the title card. So the game got a self-play switch: started with `-ACAutoPlay`, the film
  presses its own button, parries every blow, walks the kitchen, takes a screenshot in every beat
  and quits at the end card. `Scripts/selfplay.ps1` extracts a zip to an empty folder and runs it
  that way. Result on the third package of the day (397 MB zipped): it reached the end card in
  188 seconds with 37 pictures and no crash report. The Shipping build looks like the editor.
  This is the test the final zip has to pass on Sunday before a person uploads it.

  ![The packaged build, one picture per beat](devlog/img/2026-11-12-packaged-selfplay.png)
- **Feel, changed without hands to test it** (commits `16c2d49`, next). Claude cannot press a button
  in real time, so these come from arithmetic, and the human's hands decide:
  - The tell came 220 ms before a blow and the parry had to be down before the blow. A person who
    reacts to the tell needs about 200 to 250 ms, so half of honest presses would have been late.
    Now the tell comes 260 ms before, and a blow waits 70 ms for a press that is only just late:
    the blow lands when you press. A press within a few frames of the blow is marked EXACT and
    costs the attacker more.
  - Every retake quietly widens the parry and brings the tell earlier (up to four steps). Nobody is
    told. A judge who struggles still reaches the ending, which is where the theme pays off.
  - The figures of the last charge now come armed and are caught mid-attack, so each kill frame
    reads as a fight.
- **About 02:20-02:35 ET. The over-the-shoulder parts get a purpose** (commit `c265c49`). Claude's own
  review of the film: the pistol was a thing you could do, not a thing the scene asked for. Two changes.
  - **He will not fire through her.** In the middle phase the brother traces his line of fire; with
    his sister in it he holds and sidesteps. So where the accused stands matters: keep her between
    you and the gun and the bullets stop; step clear to shoot him and they start again. The hint
    line says so once.
  - **The roof is a pistol duel.** The court's third fragment showed two men and two pistols on a
    roof, so the director's cut now plays it that way: the sword stays downstairs, right mouse
    aims, left mouse fires, Space still stops his bullets. He keeps moving between shots, and a hit
    checks him for a third of a second instead of taking him out of the fight.
  - Inside the wide frame the fire button is always the parry: nobody shoots along the film's camera.
  - Problem: on the roof the wide frame lost the accused. The low parapet blocked the camera's
    three sweeps, and a long gap was being held by widening the lens until the men were dots.
    Fix: the parapets are lifted like any wall between camera and subject, everything tall on the
    roof stands on the far side, and for a long gap the camera stands back (up to 23 m) instead.
  - Human: nothing yet (asleep). AI: the review, the design, the code, the pictures.

  ![The roof duel: over the shoulder to aim, the wide frame when he fires](devlog/img/2026-11-12-roof-pistol-duel.png)
- **02:35-02:55 ET. The wide frame got stuck behind the wardrobe** (commit `602e97a`). Found by
  letting the editor play the whole film and reading one still every 5.5 seconds: in the bedroom,
  when the brother fired, the camera sat a metre and a half from the action behind a dark slab and
  both men fell off the edges of the frame.

  ![Before: the camera pushed in behind furniture](devlog/img/2026-11-12-camera-jammed-before.png)

  Cause: the camera swept three lines to its spot and came in to the nearest thing it touched.
  Walls were already exempt (they are lifted out), furniture was not, and with the wardrobe on
  one side and the bed on the other both sides were blocked.
  Decision: the stage is a set, so treat all of it like one. The camera now always stands at the
  distance the frame wants, on the side the player's camera was on. Whatever is tall enough to
  cover a body and stands between the lens and a fighter is struck for as long as the shot lasts;
  low things stay as foreground. And a wall never leaves alone: the window on it, the door in it
  and the wardrobe against it go out with it (before, a lifted wall left its window hanging in the
  air). Struck pieces keep their shadows, so the light does not change on the cut.

  ![After: the same phase, both men held, the bullets readable](devlog/img/2026-11-12-bedroom-gun-phase.png)
- **02:50 ET. Fourth package, second packaged self-play.** 94 seconds to package, 396.5 MB zipped.
  From a clean folder the Shipping build reached the end card in 202 seconds with 39 pictures and
  no crash report, now through a roof that has to be won with the pistol.

  ![The packaged build after the changes, one picture per beat](devlog/img/2026-11-12-packaged-selfplay-2.png)
- **03:00 ET. News check: nothing changed.** Jam page: same dates (deadline Nov 15, 8:59 PM ET),
  same submission fields, no change note. The UE 5.9 MegaJam Preview thread has no reply after
  Nov 10 and no hotfix for Windows; its known issues are the ones already in `CLAUDE.md`
  (stale content from incremental packaging is why we never use `-NoCleanStage`). No answer yet on
  DLSS with 5.9. The first daily livestream is today at 2 PM ET.
- **03:00-03:15 ET. Lettering, without a download** (commit `d1b4fa4`). The title was small plain
  type on black, and it is the first thing a judge sees. A font download needs the human's yes,
  so the question was what the engine's own font can do. It ships in four cuts (Light, Regular,
  Italic, Bold). The rule set, now in `ACHUD.cpp`:
  - Light, wide open, capitals: what the film calls itself (the title, THE DIRECTOR'S CUT, HELD).
  - Bold, small, wide open, capitals, red: labels (the count, who is speaking, the key to press).
  - Italic: anything a person says. Regular: what the court writes down, and instructions.
  - A short red rule separates two thoughts on a card.
  Problem: the canvas's text item ignored letter spacing (it sets letters one by one), so the first
  try came out untracked and off centre. Fix: shape the line with the engine's text shaper first,
  then give the canvas the finished row of glyphs.

  ![The cards and lines in the new lettering](devlog/img/2026-11-12-lettering.png)
  ![The same in the packaged Shipping build](devlog/img/2026-11-12-lettering-packaged.png)
- **03:05 ET. Two faults found by playing badly on purpose.** Every test so far had the game
  parrying for itself. Run with no input at all (what a first-time player's first ten seconds look
  like) it showed:
  - **The camera in the back of his head.** Each blow knocks the accused back; after two he is at
    the wall, and the shoulder camera folded up against it until his head filled the frame. The
    walls were meant to let that camera through (and be lifted out of its way), but the setting was
    made on the level by script and did not survive the level being saved: static meshes take their
    collision back from the mesh asset on load. Now it is set in code when play starts. The camera
    steps outside the room and the wall, its window and its door are lifted.

    ![Before and after, the same moment](devlog/img/2026-11-12-camera-at-the-wall.png)
  - **A test switch that stayed on.** After a self-play run in the editor, the next press of Play
    would have had the game still playing itself. Every play session now starts with it off.
  Lesson kept: test the failure path, not only the success path.
- **03:12 ET. Fifth package, third packaged self-play:** 92 s to package, end card reached in
  202 s, 39 pictures, no crash. The lettering renders the same in Shipping.
- **03:20-03:40 ET. A hand with nerves** (this commit). Claude cannot press a button in real time,
  and the self-play hand is perfect: it meets every blow, so it never sees a hit, a fall or a
  retake. Two faults had just been found by playing badly on purpose, so the bad player became a
  tool. `ac.AutoHuman N` makes the test hand answer each tell N milliseconds later on average
  (spread 16 %, never under 150 ms), and one time in twenty-five not at all. The game logs one line
  per beat (seconds, blows met, blows taken, take number); `AsCharged/Scripts/hand.py` runs it and
  prints the table. It is a sanity check with an assumed hand, not a measurement of people: a real
  player also reads the wind-up and the rhythm, which this hand does not, and a real player does
  not know what the glint means on the first blow, which this hand does.

  First runs, duels and roof (blows met / taken, retakes):

  | hand | first duel | blades and bullets | sword out | roof | all |
  |---|---|---|---|---|---|
  | 250 ms | 8 / 1, 0 | 7 / 0, 0 | 9 / 2, 0 | 10 / 0, 0 | 92 % met, 0 retakes |
  | 300 ms | 15 / 6, 1 | 7 / 0, 0 | 9 / 2, 0 | not run | 79 %, 1 retake |
  | 350 ms | 13 / 13, 2 | 13 / 6, 1 | 8 / 2, 0 | 7 / 1, 0 | 65 %, 3 retakes |

  Reading: nothing got stuck, every retake path that ran came back correctly. But the falls were
  in the wrong place. The first duel is where a player learns the one button and decides whether
  they like it, and the slow hand fell twice there and spent 103 seconds in it.
  Decision: **the first blows are eased.** Each blow can carry "ease" steps; a step shows the tell
  30 ms earlier and holds the guard 35 ms longer (the same step a retake gives). Her first two
  blows carry four, then three, two, two, one, and her last string none. The first parry anyone
  makes should land; the last of the phase should be earned.

  After easing:

  | hand | first duel | blades and bullets | sword out | roof | all |
  |---|---|---|---|---|---|
  | 300 ms | 9 / 0, 0 | 7 / 0, 0 | 9 / 4, 0 | 5 / 3, 0 | 81 %, 0 retakes |
  | 350 ms | 9 / 3, 0 | 11 / 8, 1 | 14 / 11, 2 | 9 / 1, 0 | 65 %, 3 retakes |
  | 350 ms, whole film from the title | 8 / 0, 0 | 8 / 8, 1 | 12 / 4, 1 | 9 / 6, 1 | 67 %, 3 retakes, done in 238 s |

  The slow hand still falls three times, but later, where the fight is meant to bite, and the
  first duel takes it 30 to 42 seconds instead of 103.
  A 480 ms hand on the roof (worse than anyone who will play this) fell five times and then got
  through; that was the first time the roof's retake ran, and it works. The help a player can earn
  by falling now goes to six steps instead of four.
  The human's hands still decide whether any of this is fun.
- **03:45-04:05 ET. The picture fits the machine** (this commit). Every test so far ran on an RTX
  4090 at the fullest quality, and nothing chose a quality for anyone else. Now, on its first
  launch on a machine, the game runs the engine's hardware benchmark once (about a second, under
  the title card), sets each quality group from the result, turns vertical sync on (a film with
  hard cuts should not tear) and saves the choice. The held card shows the level and 1 2 3 still
  change it. `-ACQuality=N` forces a level for a test run without saving.
  The self-play script now starts from a true first launch (it removes the settings an earlier run
  saved) and the game writes its frame times beat by beat when it quits.
  - First launch here: the benchmark chose the fullest level; mean frame 5.0 ms over 36,000 frames
    at about 1730 x 1120. The 200 ms spikes in the first record were the test's own screenshots;
    those frames are now left out.
  - The two lightest levels were run too and the look holds (the court loses its haze, the rest
    is close). Their frame times are not quoted: a second editor was open by accident during
    those runs (see next entry), so the numbers are not clean. To be run again on a quiet machine.

  ![Lightest level above, the next one below](devlog/img/2026-11-12-quality-levels.png)
- **10:05 local. Two editors.** The human came back, found a crash dialog and pressed its restart
  button, which opened a second editor on the project next to the one Claude was driving. Two
  editors on one project is the situation `CLAUDE.md` warns about (one of them silently loses the
  tool connection, and both can save the level). The second one had changed nothing; it was closed
  and the first carried on. The dialog itself was old: the only crash on disk is the one from
  06:56 local (the live patch that changed a class layout, logged above), and its report file was
  touched at 09:54, the minute the button was pressed. The dialog had been sitting open behind
  other windows all morning. There has been no new crash.
- **04:05 ET. Clock check.** Three of the time stamps above had been written from memory and ran
  ten to twelve minutes ahead of the commit times. They are corrected to the clock; from here on
  the stamp is read from the clock, not estimated. The commit history is the record either way.
- **04:07 ET. An icon, a start-up picture, a title bar** (this commit). Made while the human may be
  playing in the editor, so with no editor at all: `AsCharged/Scripts/make_icon.py` draws a gavel
  and the title cards' red rule as the .exe icon (seven sizes, 256 down to 16), and the title card
  as the picture shown while the game starts. The window now says "As Charged". Not yet seen in
  a packaged build: the next package will show whether the icon and picture are picked up.
  The lettering in the picture is the engine's own font, now listed under sourced assets with its
  licence, since the game's text depends on it.

  ![Icon at the sizes Windows shows it, and the start-up picture](devlog/img/icon-preview.png)
- **04:14-04:28 ET. Mixing without ears** (this commit). No one has heard the game: the human was
  asleep and Claude cannot hear. Two tools stand in for ears.
  1. `tools/audio_check.py` (pre-jam) measured all 30 sound files. What it showed:
     - The eight spoken lines differed by 6 dB (from -14.0 to -20.2 LUFS), and the court's music
       played at -20.8 under them: two of the lines were no louder than the music.
     - The bedroom and roof room tones (-23.8 and -22.7 as played) were louder than the duel music
       in its first phase (-26.1).
     - The fire, the image of the third count, was almost silent (-35 as played): a few pops.
     - The bullet being turned aside, the answer to a parried shot, was the weakest effect (-27.7).
  2. `AsCharged/Scripts/listen.py` (new) has the engine record its own final mix while the game
     plays itself, then measures the recording beat by beat. First recording: the whole film at
     -24.6 LUFS with its highest peak at -5.0 dBFS. Quiet, with room to spare.

  Changes, all from files already paid for (`gen_sounds.py --remaster`, $0.00):
  - Every spoken line is brought to -19 LUFS. The music steps back about 10 dB while a line is
    spoken and returns after it.
  - Thin sounds are pushed into a limiter: bullet-deflect +8 dB, pistol +5, the fire +10, hit and
    gavel +3. Peaks stay at -1 dBFS.
  - Each room tone has its own level; the duel music starts lower and rises through the phases
    (0.30, 0.40, 0.52); the tell is a little louder, since it is the cue the parry depends on.
  - A bed that cuts now does it over a fortieth of a second, so a loop cut mid-wave does not click.
  - The whole mix is lifted 3.5 dB.

  Second recording (what the game sounds like now):

  | part | loudness | highest peak |
  |---|---|---|
  | court and fragments | -21.7 LUFS | -1.0 dBFS |
  | duel, blades and bullets | -21.7 | -3.2 |
  | duel, sword out | -21.2 | -1.5 |
  | roof | -20.0 | -2.9 |
  | the last charge | -16.8 | -1.1 |

  Nothing reaches full scale; the film gets louder toward the last charge, as written.
  What measurement cannot say: whether any of it sounds good. Two clips for the human's ears:
  `devlog/audio/2026-11-12-court-mix.mp3` (the court and the three fragments, 37 s) and
  `devlog/audio/2026-11-12-roof-and-last-charge-mix.mp3` (45 s).
  Also set: the game keeps sounding when its window is not in front, so a recording of it for the
  submission video cannot come out silent.
- **04:34 ET (09:34 UTC). Seventh package: icon, picture and mix confirmed in the Shipping build.**
  Packaged in 54 s (396.6 MB zipped). From a clean folder, as a first launch, it reached the end
  card in 205 s with no crash. Both executables carry the gavel icon (extracted and compared), the
  start-up picture is staged, and the frame record is clean now that the test's own screenshots
  are left out: mean 4.7 ms, the worst frame 18.6 ms, none over 33 ms in 37,000 frames (RTX 4090,
  fullest quality, about 1730 x 1120). The human checked in, is happy with the progress and said
  to keep going. The other session was told to run its packaged DLSS test now.
- **09:43 UTC (10:43 local). The rooms are lived in** (this commit). Claude looked at full-size stills of the
  two rooms the player walks and fights in, as a stranger would, and wrote down what was wrong:
  bare painted boxes. Blank walls, no skirting, doors without panels, and a white patch burnt into
  the bedroom ceiling by a bare light just under it. The warm minute at home is the thing the film
  asks the player to lose; it cannot be an empty box.
  All of it is boxes placed by `make_sets.py` (565 pieces now, 487 before), in the same few colours:
  - Kitchen: skirting, a rug under the table, panels and a brass knob on the stair door, a clock
    over it, a coat and a scarf on hooks, a sideboard with a vase and a bowl, five framed pictures,
    curtains.
  - Bedroom: skirting, a dresser with a mirror, six pictures, a chair, curtains, a panelled door,
    and a ceiling light that can be seen and shines down, in place of the bare point. The patch is
    gone and heads and shoulders get a rim of light.
  The wide frame was ready for this: furniture and pictures on a lifted wall go out with it.
  One thing it was not ready for: the box and the jar standing on the dresser stayed behind,
  floating, when the dresser left. Now whatever rests on a piece that goes, goes with it.
  Seen once and not again: the second play session after a level rebuild gave one wide frame
  that was black except for the swords. Three more tries did not show it. Noted, and watched
  for in packaged runs, where it has never appeared.

  ![Before (left) and after (right): the kitchen door, the bedroom](devlog/img/2026-11-12-rooms-dressed-before-after.png)
  ![The dressed bedroom through the blades-and-bullets phase](devlog/img/2026-11-12-bedroom-dressed-duel.png)

#### DLSS in a packaged Shipping build (throwaway project outside the repo, no game content)
Who did what: the lead Claude session asked for it; a second Claude session (Fable 5.2) did it in
`D:\t\DlssProbe`; the human approved re-downloading NVIDIA's zip. Nothing from it is in the game yet.
- Setup: an empty C++ project from `tools/new_project.ps1 -PreJamTest`, NVIDIA's DLSS 4.5 plugin
  8.7.2 (UE 5.8 package) extracted into its `Plugins` folder, `tools/dlss59-port.ps1` applied, only
  the `DLSS` plugin enabled in the `.uproject`. A few lines of C++ write the plugin's own answers
  (supported, enabled) to a text file, because a Shipping build compiles its log out.
- Both packages built while the game's editor was open (`-ubtargs=-NoHotReloadFromIDE`):
  bare project 1.7 min, with DLSS 2.4 min (24 plugin modules compiled).
- Size: zip 375.1 MB without, 424.5 MB with: **DLSS adds 49.4 MB to the zip** (103.8 MB on disk).
  Ten DLLs are staged: `nvngx_dlss.dll` 56 MB, `nvngx_dlssd.dll` 27 MB (ray reconstruction), and
  12 MB of Streamline DLLs that come with the plugin's dependency. The exe grows 7 MB.
- `tools/smoke.ps1` on the DLSS zip, from a clean folder, RTX 4090: started, three views captured,
  exited by itself, no crash. The views set console variables: native, TSR at 50%, DLSS at 50%.
  The status file reads `support=Supported enabled=1` once `r.NGX.DLSS.Enable=1` is set.
- Is DLSS really doing the upscale? The TSR-50 and DLSS-50 frames differ by 43.7 dB PSNR. In the
  three runs below, where DLSS cannot load, the same two views differ by 49.2 to 49.5 dB (only the
  clouds drift). So the third frame comes from a different upscaler when DLSS is available.
  Not shown: an NGX log line saying so (no log in Shipping), and any judgement of image quality
  (the test scene is a flat checkerboard).
- Fallback (rule 7f), same package, same views, three ways of taking DLSS away:
  `-ngxdisable`; the two `nvngx_dlss*.dll` files deleted; the build's whole `Plugins` folder deleted.
  Each time: `support=NotSupported enabled=0`, no crash, three frames, clean exit, and the 50% view
  is upscaled by TSR. Setting `r.NGX.DLSS.Enable=1` on such a machine does nothing harmful.
  Not tested: a PC with a non-NVIDIA or pre-RTX card. The plugin answers that case in code
  (`NotSupportedIncompatibleHardware`), but no such machine was available.

Steps to add it to the game (day 3):
1. Close the editor. Extract only the `Plugins/` folder of
   `2026.07.21_UE5.8_DLSS4.5Plugin_v8.7.2.zip` into `<Game>/Plugins/` (a copy of the zip is at
   `D:\t\dl\plugin.zip`; URL in the header of `tools/dlss59-port.ps1`).
2. `.\tools\dlss59-port.ps1 -PluginsDir <Game>\Plugins`
3. Both `Source/*.Target.cs`: add `bValidateFormatStrings = false;`
4. `.uproject`: add `{ "Name": "DLSS", "Enabled": true }`. Nothing else: frame generation, Reflex
   and NIS stay off. The folders `StreamlineNGXCommon` and `StreamlineCore` must stay on disk (DLSS
   depends on the first); the other folders were on disk for this test and were not tried without.
5. `.\tools\editor.ps1 -Action restart` (rebuilds the editor target with the plugin), then package.
   With an editor open, UnrealBuildTool needs `-NoHotReloadFromIDE`; `tools/package.ps1` does not
   pass it, so package with the editor closed or add `-ubtargs=-NoHotReloadFromIDE` there.
6. In the game: turn it on with `r.NGX.DLSS.Enable 1` plus `r.ScreenPercentage` (67 = Quality,
   50 = Performance), and only when `UDLSSLibrary::IsDLSSSupported()` is true (module
   `DLSSBlueprint`); otherwise leave TSR alone. Give the player a toggle: the RTX Award wants the
   feature visible, and the fallback needs no code.
7. Path length: the longest path in the test project was 169 characters under `D:\t\DlssProbe`
   (14 characters of root). A project root of 31 characters would reach about 186: inside the limit.
8. Git: the `.gitignore` already drops `*.dll`, `*.lib`, `*.pdb`, `Binaries/` and `Intermediate/`,
   which is 299 MB of the plugin. What remains is 33 MB of NVIDIA's source and documents. Keep it
   out as well, since the script restores it; add to `.gitignore`:
   `<Game>/Plugins/DLSS*/`, `<Game>/Plugins/NIS/`, `<Game>/Plugins/Streamline*/`.
9. When it ships: add the plugin to "Sourced assets" (NVIDIA RTX SDK license) and to "Tools used",
   and answer the NVIDIA questions on the submission form.
- **09:40 UTC (10:40 local). Direction from the human.** In his words: "Don't bother too much with
  Audio just now or waste our budget generating audio, since I can't sit and play and listen to
  the audio and give feedback. Focus more on a gorgeous envoirnemnt, gameplay, UI, artstyle,
  lighting etc. Things that you on your own can do best!" And on the look: stylised, not
  realistic; use darkness, which hides flaws and looks good with small bright lights in it; use
  NVIDIA's ray tracing features. This matches the look the game already has (painted flats, heavy
  shadow, few colours), so the answer is to push it further, not to change it.
- **09:20-09:52 UTC. Every set dressed** (this commit). The look book showed which sets were
  weakest: the court (murky, and it frames the whole film), the roof (a bare slab), the yard.
  - **Court.** A brass ring on the canopy behind the judge: from the dock it sits behind his blank
    head like a halo, and it is the only ornament in the room. Two lamps on the bench (the only
    warm light), two long red banners, panelling and five tall night windows down each side, a red
    runner with brass edges from the dock to the bench, a bar rail in front of the gallery, a
    border let into the floor, three lamps hung high.
  - **Roof.** Seams in the tar and standing water; the stair hut they came up by, its door open
    and a warm bulb over it (the one warm thing up there, and a rim light for the far fighter);
    vents, a pipe run, a red beacon on the mast; a nearer ring of lower roofs with lit windows so
    the city is around the roof and not only far away. Everything tall is still on the far side.
  - **Yard.** A gate, bushes under the windows, a second tree, a lamp post, a chimney.
  The level is 925 pieces now (487 this morning), all placed by `make_sets.py`.
  Not good yet: the standing water reads as dark patches, not reflections. That is what ray
  traced reflections are for; it is the next job, together with DLSS.
  Also from the other session: a packaged Shipping build with the ported DLSS plugin launches
  with DLSS on and falls back cleanly without it (its entry is above, commit `7591308`).

  ![The court](devlog/img/2026-11-12-court-dressed.png)
  ![The roof duel](devlog/img/2026-11-12-roof-dressed.png)
  ![The second and third fragments](devlog/img/2026-11-12-fragments-dressed.png)
- **09:53 UTC. Hardware ray tracing on, a metal option in the paint; stopped here by a usage limit.**
  Lumen now traces real geometry on cards that can and falls back to software tracing on the
  rest (two lines in DefaultEngine.ini). The paint material has a Metallic value: brass is metal
  now, the bedroom mirror is a mirror, the court floor is polished, the roof's standing water is
  a dark mirror. Checked on one pair of roof stills: nothing broke. Not done: the water still
  reads as dark patches from the angles the game uses (it reflects black sky), so the reflections
  are not a win yet; no packaged build has been made with ray tracing on, so its cost in frame
  time and its fallback on a non-RTX card are unmeasured; DLSS and ray reconstruction are not in.

#### DLSS goes into the game (11:05-11:20 local, by the second Claude session)
Who did what: the lead session was out of usage for forty minutes; the human asked the second
Claude session (Fable 5.2) to help where it could. It took the day-3 DLSS job, since it had proved
the steps that morning.
- What went in: NVIDIA's plugin extracted into `AsCharged/Plugins` and ported with
  `tools/dlss59-port.ps1`; the plugin listed in the `.uproject` as optional; one flag in both
  `Target.cs` files; a new `ACUpscale.cpp/.h` (about 120 lines). The game asks the plugin whether
  this machine can run DLSS. If yes, it renders at two thirds size and DLSS upscales (never more
  than the picture-quality level allows). If no, nothing changes: the engine's upscaler, as before.
  Key 4 on the HELD screen switches it and the choice is saved; the line only shows where DLSS exists.
- Decision: only two of the zip's nine plugin folders are kept (`DLSS`, `StreamlineNGXCommon`).
  The first editor start showed why: every folder present switches itself on, including frame
  generation and Reflex, which hook the game's window output through a Streamline interposer. That
  is risk on a judge's machine for features we do not use. Without them the editor and the package
  still start, NGX initialises and DLSS reports as supported. This also drops 12 MB of DLLs.
- A mistake on the way: the folders were deleted while the editor still held their DLLs, so the
  delete half failed. Fixed after the restart; the working tree was checked afterwards.
- The plugin is not in git (`.gitignore` has the three patterns). A clone without it builds the same
  game without DLSS: `AsCharged.Build.cs` only links the plugin when its folder is there.
- Proof, packaged Shipping build from a clean folder, RTX 4090, the game playing itself to the end
  card. With DLSS: 226 s, 39 pictures, no crash; the frame report says
  `upscaler: DLSS at 67% (support: Supported, switch: on)`, 5.01 ms a frame on average.
  With `-ACDLSS=0`: 217 s, 39 pictures, no crash, `upscaler: engine at 100%`.
  Zip 437.1 MB (the last zip without DLSS was 397 MB, before the sets were dressed).
- Not done: the key-4 switch was not pressed by anyone (the off path was tested from the command
  line); no run on a machine without an RTX card (the throwaway test this morning took DLSS away
  three ways and the game fell back each time); and nobody has judged whether DLSS at 67% looks
  better or worse than native in motion. One still pair, same moment, off then on:

  ![The bedroom wall: engine upscaler at 100% (left), DLSS at 67% (right)](devlog/img/2026-11-12-dlss-off-on-bedroom.png)
- For the human to decide: the HELD screen now shows the word "DLSS", NVIDIA's trademark, as a
  settings label. NVIDIA's own guidelines ask for that wording and the RTX Award needs the feature
  visible, but the jam rules bar third-party trademarks in general (rule 4).
- **10:55 UTC. Ray tracing measured in the packaged build, and a slideshow found** (this commit). First
  package with hardware ray tracing and the other session's DLSS integration (437 MB zipped).
  From a clean folder it reached the end card, but the frame record showed the first 40 seconds
  (title, court, the three fragments) at about 8 frames a second, then 4.5 ms for the rest. A
  judge's first minute would have been a slideshow. Three runs of the same build found the cause:

  | run | first 40 s | whole film, mean frame |
  |---|---|---|
  | ray tracing on, hit lighting (as committed an hour ago) | 115 to 150 ms | 5.47 ms |
  | ray tracing off (`-noraytracing`) | 3.8 to 4.8 ms | 3.86 ms |
  | ray tracing on, standard lighting mode | 4.3 to 6.5 ms | 4.43 ms |

  Hit lighting has to prepare a shader for every material before it can draw, and does it while
  the game is already running. It is out of the defaults. Ray tracing itself stays on (about half
  a millisecond on this card). Lesson: the editor stills an hour ago said "nothing broke"; only the
  packaged first launch showed this. Every render setting change gets a packaged run before it is
  called done.
- **11:18 UTC (12:18 local). A settings screen, asked for by the human** (this commit). His words: "the user
  should have the whole standard graphics settings... a very extravegant settings menu where you
  can see and compare in realtime all the settings and have a preview pane... a simple and
  advanced toggle... a rough FPS calculator, FPS limiter, vsync, gsync, reflex... gamma, contrast,
  brightness, hdr... OLED first... Audio as well... no excpense spared in user customisation."
  Claude's challenge, given before building: judges do not score a settings screen, so it earns
  little directly; it earns indirectly by making the game run well on machines unlike this one and
  by showing finish. A day ahead of plan, that is affordable. Built in about an hour and a half.
  - **One table.** `ACSettings.cpp` holds every setting as one entry: label, a sentence of help,
    how to apply it, why it may be unavailable. The screen is drawn from the table, the values are
    saved by id. A new setting is one entry.
  - **The film is the preview.** The list takes the left two fifths on true black; the rest of the
    frame is the game itself, live, so a change is seen as it is made. TAB cycles the picture
    through five sets (court, bedroom, roof, house, last charge). Holding C shows the picture as it
    was before the last change.
  - **A measured frame rate, not a guessed one.** The number on the right is the real frame time,
    with "before the last change" beside it.
  - **Six pages.** Picture (quality preset from Low to Extreme, upscaler, render scale, ray
    tracing, and in full mode: ray traced shadows, anti-aliasing, seven quality groups, light in
    the air, motion blur, grain, vignette, bloom). Display (window, resolution, vertical sync,
    frame limit, a one-press setup for variable refresh, low latency, HDR and its peak, a frame
    counter). Calibration (brightness, contrast, black level, colour, warmth, deep blacks for
    OLED, a test card, colour-vision filters). Sound (five faders, three listening balances,
    spoken lines, line size). Controls (mouse and stick speed, inverted look, hold or press to
    aim, the key list). Play (parry help from the first blow, timing readout, key hints, reduced
    flashes, reset).
  - **Said plainly where a wish cannot be met.** Variable refresh (G-SYNC, FreeSync) is switched on
    in the driver and the display, not in a game: the screen offers the setup those displays want
    and says so. NVIDIA Reflex is not in the build (its plugin was left out because it loaded frame
    generation with it): the "low latency" line stops frames queueing and says it is not Reflex.
    The film's sound is a flat mix, so there is no surround to offer: the screen offers three
    balances and says why. HDR is wired to the engine's HDR output but has not been seen on an HDR
    display by anyone yet.
  - **Proof.** A new self-play step (`-ACMenuShots`) opens the screen on the title card in the
    packaged Shipping build, photographs every page, switches the quality down and back, and goes
    on to play the film to the end: 241 s, no crash, 141 to 166 frames a second read off the
    screen itself. Not proven: keys and mouse under a real hand, HDR, anything on a non-RTX card.
    That run also had two frames of about 0.6 s (one in the court, one in the first duel) that
    earlier runs did not have; not yet explained.
  - Found on the way: play mode in the editor is capped near 11 frames a second while the editor
    is in the background (nothing switched off changes it; the packaged game runs at 150 to 250).
    The simulated-hand tests this morning ran in that editor. Their numbers need a second look
    in a foreground or packaged run before they are trusted further.
  - The timing readout is now off unless the player asks for it (a shipping item ticked).

  ![The short list over the court](devlog/img/2026-11-12-settings-short-list.png)
  ![Every page, from the packaged build](devlog/img/2026-11-12-settings-packaged.png)
  ![Controls, over the bedroom](devlog/img/2026-11-12-settings-controls.png)
- **Design language, researched** (a research agent, web only, no downloads). Kept from it:
  - Fonts, for the human's yes: **Cinzel** (Roman inscriptional capitals: what is carved over a
    courthouse door, and it reads as a title card) for titles and labels, and **Courier Prime**
    (a typed charge sheet and a shooting script are the same typewriter face) for charge cards and
    numerals; the engine's Roboto stays for speech and settings. Both SIL Open Font License,
    checked in the google/fonts repository. Nothing downloaded yet.
  - Subtitles at 46 px or more on a band; small text at 18 px or more; red only for rules and
    short labels (it fails contrast as body text); no more than three flashes a second over a
    fifth of the screen, and never full-screen red (the struck-flash is, faintly: now reducible).
  - Key prompts as a thin outlined keycap and a verb; a generic four-dot diamond for pad buttons
    (platform glyphs are trademarks).
  - itch.io page: cover 630 x 500 (community sources, not itch's own docs), four to six 1080p
    screenshots, copy written like a court record.
- **11:41 UTC (12:41 local). The simulated hand, run again where frames are short** (this commit). The
  morning's numbers came from the editor's play mode, since found to run at about 11 frames a
  second in the background: a parry test on 90 ms frames is not a parry test. The hand can now run
  inside a packaged build (`-ACAutoHuman=300`), where a frame is 6 ms, and its results are written
  into the build's report file. Whole film, one run each (blows met / taken, retakes so far):

  | hand | first duel | blades and bullets | sword out | roof | all |
  |---|---|---|---|---|---|
  | 250 ms | 9 / 1 | 7 / 1 | 9 / 1 | 8 / 1 | 89 % met, no retake |
  | 300 ms | 9 / 4 | 11 / 6, one retake | 8 / 1 | 7 / 1 | 74 %, one retake |
  | 350 ms | 8 / 1 | 16 / 14, two retakes | 10 / 3, one retake | 9 / 1 | 69 %, three retakes |

  They agree with the editor's numbers (92, 81 and 67 %), so the morning's decision stands: the
  first duel is gentle for everyone. What the table adds: the slow hand's trouble is the middle
  phase, where bullets arrive on top of her blade and stopping a bullet has never been asked
  before. Change: the first bullet is eased two steps, the second one, and her first string of
  that phase one. After it, the 350 ms hand took 9 blows and one retake there instead of 14 and
  two (one run; single runs differ by a few blows either way).
  Also checked: none of these four packaged runs had the two 0.6 s frames seen in the run that
  drove the settings screen, so those came from switching quality during play, not from the game.
- **12:01 UTC (13:01 local). Light for the figures only** (this commit). In the playable view the accused
  was a black shape against a dark room. Lifting the room's light would have cost the dark, which
  is the look. Instead each set hangs a row of small lights that touch only the figures (their
  own light channel), close overhead: they fall on heads and shoulders and fade by the knees, so
  every figure gets an edge from any camera, and the walls stay as dark as they were. Thirty
  lights, no shadows from them. The look book is retaken with all of today's work in it.

  ![The look book, evening of day 1](devlog/img/2026-11-12-lookbook-evening.png)
  ![The playable view: shoulders and head read now](devlog/img/2026-11-12-figures-lit.png)
- **Brand names off the screen** (same commit). Official Rules 15(d): a submission may not feature
  trademarks, logos or words, except the Unreal Engine logo. The settings screen had named the
  upscaler's maker and product, and two variable-refresh brands. It now says "AI upscaling" and
  "variable refresh". The features stay; their names go in the entry form and this log. Raised by
  the other session after a ruling from the human; checked by a script over every string the
  player can read.
- **One packaged run stalled, the next did not.** The first self-play of this package stopped
  advancing early in the blades-and-bullets phase and sat there for eight minutes, responsive,
  until it was stopped. The same zip, run again at once, reached the end card in 211 s with no
  crash. The human was at the machine when the first started (he sent a message that minute), so
  a click or a key in the game's window, which holds the film, is the likely cause; it is not
  proven. If it happens again with nobody at the desk it is a fault of the game's.
- **12:10 UTC (13:10 local). The roof after rain, and a sky** (this commit). The human asked for night that
  glitters: dark that hides the seams, small lights that do the work.
  - The roof's tar is glossy now, as after rain: the moon lays a streak across it and the hut's
    lamp another, and with ray tracing on the standing water shows the hut and whoever stands by
    it. The yard's path got the same sheen.
  - First try at the water was a metal mirror. From the wide opening shot it was right; from the
    playing camera, which looks down at it, it reflected black sky and read as a hole in the roof.
    Second try: glass-smooth but the colour of the tar under it. It reads as wet from every angle.
  - Stars over the roof and the yard: 190 small cold points, all placed higher than any roof in the
    level so none can show indoors. First try was too small and too high to be in frame; second
    try is larger and lower.
  - Packaged and self-played with the settings pages photographed: end card in 241 s, no crash,
    mean frame 7.0 ms, no frame over 33 ms after the title. The settings screen in that build
    says "AI upscaling" (checked on the picture).
  The level is 1,145 pieces.

  ![The roof: sheen, wet patches, stars, the hut's lamp](devlog/img/2026-11-12-roof-wet-and-stars.png)
- **12:22 UTC (13:22 local). The words on the picture** (this commit). From the design research, the parts
  that could be done without a font download:
  - Spoken lines are 46 px on a 1080 picture (the accessibility guideline's floor; they were 40),
    and where the film's bars are not there to carry them, a soft dark band rises from the foot
    of the frame, so pale type is never read against a lit wall.
  - The film's one prompt is a keycap now: a thin outlined box with the key's name, and beside it
    what the key does when it does something other than go on.
  - In hint lines the keys are set bold and the verbs plain ("**W A S D** walk"), so the eye
    finds the key first.
  - The held screen is a list of three aligned keycaps: go on, settings, leave.
  Packaged and self-played: end card in 208 s, no crash, mean frame 6.9 ms.

  ![Title prompt, hint line, a line on the bar, the first held screen](devlog/img/2026-11-12-ui-pass.png)
  ![The held screen, aligned](devlog/img/2026-11-12-held-screen.png)
- **12:40 UTC (13:40 local). Two fonts, with the human's yes** (this commit). His answer to the question asked
  three reports running: "Yes feel free to download anything and everything, no permissions needed
  from me now or in the future." So downloads no longer wait for him; licences are still logged
  the moment a thing comes in, and purchases still need his yes.
  - **Cinzel**, Roman inscriptional capitals: what is cut over a courthouse door, and what a title
    card wears. It takes the title, the title cards, HELD, CUT, the small red labels and the
    settings headings.
  - **Courier Prime**, a typewriter: a charge sheet and a shooting script are the same face. It
    takes the charges as the court writes them, the count, TAKE n, the keycaps and every number.
  - The engine's Roboto stays for speech (italic) and for anything read at length.
  The two families are plain files in `Content/Fonts`, read by the game itself with no import step
  (the same way the engine reads its own interface fonts), and travel with the build next to
  their licence texts; if the files are missing the engine's font stands in. Downloaded into a
  folder of their own first and checked to be what they say they are before being copied in.
  Packaged and self-played: seven files staged, end card in 208 s, no crash; the title and a
  charge card were read off the packaged build's own pictures.
  Found on the way: the settings screen stayed open into the next play session in the editor.
  A new play now always begins with it closed.

  ![The new lettering: title, a charge, a spoken line, the settings](devlog/img/2026-11-12-new-lettering.png)
  ![The same from the packaged build](devlog/img/2026-11-12-new-lettering-packaged.png)
- **13:55 UTC (14:55 local). The fire, done properly** (this commit). The human, watching a package cook at
  about 13:45 local: "Whys fire not a particle effect...? Why do I see triangles..." and then "Please no
  more shortcuts, the whole point of having a Fable model do the entire implementation is to make sure
  these kinda mistakes aren't made..." He was right. The flames were cone meshes scaled and swayed by
  code: quick to write, and plainly triangles to anyone who looks. That is the slop this entry is
  meant to disprove, so the cones are deleted and the rule is written into `CLAUDE.md` and the agent's
  memory: effects are particle systems, meshes are modelled, and a stand-in is never shipped unsaid.
  **What the fire is now.** A Niagara system, `NS_Fire`, built from nothing by `Scripts/make_fx.py`
  through the editor's Niagara toolset over MCP (no hand opened the Niagara editor), four emitters:
  - *Flames*: tall upright sprites standing on their foot. The material draws one tongue: rounded at
    the foot, a point at the tip, bent sideways by noise that climbs (so the bends climb), deep red
    at the thin edge through orange to gold where it is thick and low. A tongue is as tall as it is
    alive: it leaps up when born and sinks as it dies.
  - *Glow*: a few large soft dabs at the foot, so the tongues rise from a bright bed.
  - *Embers*: small bright points thrown up and pushed about by curl noise.
  - *Smoke*: billows lit orange where they leave the flames and dark overhead, shown only once
    they have climbed clear of the fire.
  The noise picture the materials read is written by the same script with numpy (random phases, a
  falling spectrum, turned back into a picture: it tiles without a seam). Nothing was downloaded
  and nothing was paid for.
  **What went wrong on the way, in order** (each cost a look at a frame, which is the point of looking):
  1. *The editor stopped twice* ("Assertion failed: !IsRooted()"). The fire class found its particle
     system in its constructor; the engine pins anything found that way, and what it pulls in, for
     the life of the editor, and the build script then tried to delete the system (first stop) and
     to clear the material (second stop). Fix: the class loads the system when play begins; the
     script empties a system in place and never deletes one.
  2. *Particles alive, nothing on screen.* Every component was active with the system set. The flames
     were there at a brightness of 2 to 4, in a film exposed for a mid grey of 5 where a lit window
     glows at 22; and the fire's own lamp, half a metre from the wall, bleached the wall white, and
     light added to white is invisible. Fix: flame at about 20, and two lamps instead of one: the
     lamp at the flames now falls on the figures only, and a second, weaker one stands two metres off
     the wall and lights the place.
  3. *A cream-coloured cloud.* Dozens of sprites that each add their light sum to white. Fix: flame
     and smoke are laid over the picture with their light already weighed (alpha composite): a thin
     flame only adds, a thick flame covers what is behind it.
  4. *Tongues lying sideways.* The engine's stock emitter turns every sprite a random 0 to 360
     degrees. Fix: 7 degrees either way.
  5. *A wrong diagnosis of mine.* The fire looked upside-down (a point at the bottom), so the sprite
     was flipped; the next frame showed flames hanging from the top like a curtain. The first
     orientation had been right. What was wrong was the crowd: 25 identical tongues leaning from
     their feet fan out into a wedge with a flat top. Fix: fewer, broader tongues, less lean, and
     height that follows each particle's life.
  6. *Grey-green patches* where young smoke sat inside the flames, and *hairlines* above the tips
     (a tongue of no width still drew its centre line), the second seen only on the packaged
     build's larger picture. Both fixed.
  Two tool notes for anyone doing the same: the toolset refuses calls while a system compiles (wait
  and ask again), and its apply-a-fix call does the fix and then reports the issue as not found.
  **Checked in the real build.** Packaged and self-played three times (with the finished flames,
  after the hairlines were removed, after the door): each reached the end card from a clean folder
  with no crash; the last in 211 s at a mean frame of 7.1 ms, the fire beats no slower than the
  rest (7.4 and 7.0 ms), on the 4090. The fire was read off the packaged build's own picture each
  time. Two glow materials left over from the cones were deleted after that last package; they
  were used by nothing.
  **Still shortcuts, and next in this order:** sparks, duel embers and bullet tracers (code-moved
  bits); the muzzle flash; the stars (190 small meshes instead of a sky); furniture and props that
  are scaled boxes; the settings screen and HUD drawn by code on the canvas.
  **Seen while looking at the fire, and fixed:** the line reads "He left the door open" over a door
  that was shut. The doorway is dark now and the leaf stands out into the porch on its hinge, with
  a knob; the fire burns in the doorway behind it. The level is 1,147 pieces.

  ![The first frame with anything to see: soft blobs](devlog/img/2026-11-12-fire-first-visible.png)
  ![The wedge: 25 identical tongues](devlog/img/2026-11-12-fire-wedge.png)
  ![The fire, from the packaged build, before the door was opened](devlog/img/2026-11-12-fire-packaged.png)
  ![The fire and the open door](devlog/img/2026-11-12-fire-particles.png)
- **14:16 UTC (15:16 local). Sparks and gunshots as particle systems** (commit `4113ecf`; the time first
  written here was a guess ten minutes ahead of the clock, corrected from the commit's own time). Second and third items of the
  no-shortcuts list. Until now a spark was a stretched cube moved by the game's own loop, a bullet was
  one long thin cube shown for two frames, and a pistol had no muzzle flash at all.
  - **`NS_Sparks`** (steel on steel, a bullet off a blade): hot streaks thrown in a cone, drawn longer
    the faster they fly, falling and dying in a third of a second; a few heavier bits that glow
    longer; one soft flash where the blow landed. The game passes how many and how fast.
  - **`NS_Shot`** (placed at the muzzle, turned along the bullet's way): the bullet's line as a
    ribbon with a hard bright core in a faint sleeve, gone in a seventh of a second; a flash; a
    short cone of burning powder; a breath of smoke. The game passes how far the bullet went. The
    shot also lights the shooter for an instant with the lamp that already lit the blades.
  - Both begin from engine templates ("Directional Burst", "Static Beam") and are set up by
    `Scripts/make_fx.py`; the game code that moved the cubes is deleted (the combat code is 51 lines
    shorter, even with a new test command in it). They run on game time, so the freeze on a parry
    still holds them in the air. An unused "embers" routine went with the cubes.
  **How they were judged.** An effect that lives a third of a second inside a duel is hard to
  photograph, so the game has a console command for it now, `ac.Fx sparks|heavy|shot`, which fires
  the real thing a step in front of the player; frames were taken 30 ms of game time apart with the
  game slowed to an eighth.
  **What went wrong:**
  - The first sparks were sized like real sparks (a millimetre of hot steel) and were a few grey
    pixels at the duel's distance. They are drawn as a film draws them now: long, bright, twice
    as many.
  - The bullet's line seemed not to draw at all. It did; at 4 cm wide and a tenth of a second it
    fell between test frames, and my first test fired it behind the player's own back. With the
    engine's plain ribbon material and ten times the life it was plainly there, which cleared the
    material. Then a Git Bash trap already written in this repo's notes (an argument beginning
    `/Game/` is rewritten into a Windows path) made me test the wrong material once more.
  **Checked in the real build.** Packaged and self-played from a clean folder: end card in 208 s, no
  crash, mean frame 7.1 ms (the duels 7.0 to 7.2, the last charge 7.3). The sparks at the blades and
  the shot on the roof were found in the packaged build's own pictures.

  ![Sparks at the blades, from the packaged build](devlog/img/2026-11-12-sparks-packaged.png)
  ![Sparks, 30 ms apart](devlog/img/2026-11-12-sparks-strip.png)
  ![The roof: his shot, its line, the powder at the muzzle, sparks off the blade, all held by the freeze](devlog/img/2026-11-12-shot-and-sparks-roof.png)
- **14:44 UTC (15:44 local). The camera goes back to the player; a drawn night sky** (this commit).
  **The human's ruling.** He watched test runs over a remote desktop and asked: "there's a disgusting
  amount of cutting out from gameplay into a quick cutscene, will that happen in the actual game too?"
  Yes, it did: by design every enemy attack cut to a flat side view and back, and stopped the
  player's feet for as long as it lasted. From the attack tables that was a cut about every two
  seconds in a duel, and one out and one back for every bullet on the roof. Claude had built it as
  the theme made playable ("cuts are the game") and recommended holding one take per fight instead.
  His answer went further, and it is the rule now: "Cutting in and out is very jarring, unless
  there's a major story beat taking place, do not take the camera out of user's control. ALl actions
  must be done through user, least possible pre-scripted or forced events. We need to be intelligent
  in our gameplay design to make sure it feels as if the player's always in control."
  **What changed.**
  - An attack no longer cuts and no longer stops him. The game still knows who is attacking (the
    parry raises the guard that answers that blow), but the picture and the feet stay the
    player's. He can walk out of a blow's reach now, which the old frame forbade.
  - The shoulder camera was a walking camera; with the whole fight seen through it, his back hid
    half of her. It stands further back, higher and more to the side, so both bodies are in view.
  - Story beats keep their composed frames: the court, the three fragments, the draw of the sword,
    the two falls, the fire, the last charge (where each cut answers a press of the player's own).
  - The old behaviour is one console switch away (`ac.Cut 1`) for comparison.
  What this costs: the poses were staged for the side view and are now seen from behind and above,
  which is one more reason the animation has to be redone properly (next entry's work; he called
  the animation "god awful" in the same message, and the bodies do only snap between held poses).
  **The night sky** (fourth item of the no-shortcuts list). The roof's and the yard's sky was 190
  small glowing balls and a big one for the moon. It is one material now on the inside of a great
  sphere round each outdoor set: the dark, the town's glow on the horizon, stars placed by a
  hash of the direction (each with its own size, brightness, tint and slow flicker), and a moon
  with seas and a darker rim in a thin halo. First try: stars a third as bright, and four could
  be counted. The level went from 1,147 pieces to 958.
  **Two things found on the way.**
  - A packaged self-play sat in the kitchen for seven minutes and was thrown away. The level was
    not at fault (the same beat passed in the editor). The likeliest cause, not proven: the test
    window opens in front of whatever a person at the machine is typing, and P and Escape hold
    the film; the human was writing to Claude at that minute, and the one earlier stall today also
    happened with him at the keyboard. A self-play now takes no keys or mouse from the machine.
  - A second session (set to work on animation clips in a probe project of its own) had its own
    editor open, and every build here was refused with "Live Coding is active": the build tool's
    guard is keyed on the engine's editor program, not on the project. `tools/editor.ps1` passes
    the switch that skips the guard once this project's own editor is closed.
  **Checked in the real build.** Packaged and self-played from a clean folder: end card in 187 s (it was
  208: no held side views any more), no crash, 36 pictures. The duels are over the shoulder from first
  blow to last in the build's own pictures; the wife's fall and the roof's opening keep their frames.
  Mean frame 8.8 ms this time, with a second editor open on the machine, so no claim about speed.
  **Known and not yet dealt with:** with the picture never leaving him the player can fire on the roof
  without pause, and the self-play ends that duel in under eight seconds. The fights' pacing was
  tuned for the old frame and has to be tuned again, together with the animation.

  ![The first duel from the player's own camera: blow, parry, sparks, no cut](devlog/img/2026-11-12-duel-over-the-shoulder.png)
  ![The same in the packaged build's own pictures](devlog/img/2026-11-12-duel-packaged-no-cut.png)
  ![The roof under the new sky](devlog/img/2026-11-12-night-sky.png)
- **15:05 UTC (16:05 local). Bodies that move: a real blend, real walking, clean legs** (this commit).
  The human, 15:20 local: "Our animations also... very poor... they looked god awful." Not the remote
  stream: every body showed one held key pose at a time and jumped to the next. Claude had called it
  limited animation; it was a shortcut.
  - **The runtime** (`ACAnim.h/.cpp`, Claude Fable 5.2): a native animation instance, no animation
    blueprint. Three layers: the game's key poses, each reached by a short eased blend from wherever
    the body was (a parry in 0.06 s, a wind-up in a quarter second); under it real walking and jogging
    clips for the legs, or the whole body when it has no stance to keep; over both, one clip at a
    time (a hit reaction). The arm that carries the sheathed sword does not swing with the walk.
  - **The clips** (second session, Claude Opus 5.5, in a probe project of its own; its notes are
    `Handoff/anim/NOTES.md`): 16 clips for each of the four bodies, retargeted with the engine's IK
    Retargeter from the mannequin motion that ships with Unreal. Sourced, so they earn no score;
    listed under "Sourced assets". It proved the copy-back in a clean project before handing over.
  - **The legs** (second session): the trousers webbed between the legs in a stride. Not bridging
    faces: Rodin's rig gives 13% of the skin weight to helper bones that never move (root, ik_*).
    `prep_body.py` now drops those weights; the four bodies were re-imported, skeletons unchanged.
  - **How it was judged**: `Scripts/watch.py` photographs a body from a camera to its side while the
    game runs slowed, because the player's own camera sits behind him.
  **Checked in the real build:** packaged and self-played from a clean folder, end card in 183 s, no
  crash, mean frame 8.0 ms with a second editor open. Not yet looked at closely in the packaged
  pictures. **Still wrong:** sword blows are blended key poses, not animation; the death clips stop
  half-fallen; fights were paced for the old camera (the roof ends in eight seconds in self-play).

  ![The walk, from the side, 45 ms apart](devlog/img/2026-11-12-walk-real-clips.png)
  ![She lowers her blade through in-betweens, then walks under her guard](devlog/img/2026-11-12-guard-walk-blend.png)
  ![The trousers before and after the weight fix](devlog/img/2026-11-12-leg-skin-fix.png)
- **16:02 UTC (17:02 local). Sword blows that are blows; a plea that moves** (this commit).
  The key poses, even blended, were poses. The second session ran the test the lead asked for: one
  blow keyframed from our own poses beside one stock sword slash, both on the wife, from the player's
  camera. Its verdict, kept in its words: "ours reads as a puppet in the blow; the library clip reads
  as a sword fight" (our strike pose had been staged for the old side view; from the front it read as
  ducking, and the blade vanished behind her as it landed). So, by the rule set beforehand (the judge
  is the human's eye, not the score sheet; do not polish a loser):
  - **The wife's four attacks and her recoil when parried are library clips** (Meshy's animation
    library on a Meshy rig of our wife, retargeted to her skeleton; sourced, logged, 26 credits;
    licence terms read and quoted before spending). Because the licence is tied to the output it
    came in, the human chose a rig per body when the second session asked him: the faceless have
    their own copies and the accused has his riposte, 54 credits in all. They earn no score. They
    make the duel a duel.
  - **The runtime paces each blow to the game**: every clip's own moment of impact (measured from the
    blade's speed) is stretched or squeezed to fall exactly when that attack's wind-up ends, so a
    0.4 s jab and a 1.25 s overhead use the same clip honestly. One blow cross-fades into the next
    from wherever the body is. A parried blow throws her back off the blade.
  - **Generated motion, ours and scored** (Meshy text-to-motion, cheapest tier, 15 credits for five
    tries, four kept): the wife sinking to her knees with joined hands, a stagger, two falls. The
    plea is in: where the court saw a still of her kneeling, the director's cut shows her go down.
    Inside a held shot a body now moves to its next pose (he raises the sword on the player's
    press) instead of jumping to it.
  **Found by looking:**
  - From the player's camera the accused stood with his arms spread like an unposed model: a bug in
    the new cross-fade (a body that had not yet played a clip stayed on its first frame). Fixed.
  - The two fighters ended in each other's arms: the clip steps into the blow and the game stepped
    her capsule in as well. She keeps a sword's length now.
  - The roof duel: with the pistol free to fire the simulated hand ended it in under eight seconds.
    He takes fifteen hits there now, not eight; a bullet sent back still counts double. This is a
    number to be judged by a person.
  **Checked in the real build:** packaged and self-played twice from a clean folder (after the sword
  clips; after the plea, the riposte and the roof change): end card in 187 s and 183 s, no crash, mean
  frame 8.4 ms with a second editor open. **Not fixed:** the roof still ends in about eight seconds of
  self-play, so the extra hits did not do what was meant; the cause is not yet found. Meshy balance
  1,028 of 1,100.

  ![Her blow from the side: wind-up, swing, the parry, the recoil](devlog/img/2026-11-12-sword-blow-side.png)
  ![His riposte](devlog/img/2026-11-12-riposte.png)
  ![Her plea, in motion in the director's cut](devlog/img/2026-11-12-plea-in-motion.png)
  ![The same exchange from the player's camera](devlog/img/2026-11-12-sword-blow-player-camera.png)
- **16:15 UTC (17:15 local). The human watches the whole game and says what it is.** He watched a full
  self-play over the remote desktop. His review, in his words and in full, because this log is meant to be honest:
  1. "It looks and feels like it's optimised best to played by you. Camera controls and what not. Not a state of
     the art 3rd person action cinematic."
  2. "I like some of the camera angles alot, the camera angle on the judge, the camera angle on the player, the
     camera angle on the rooftop. Great work."
  3. "All objects, like the gun and the gavel are all next to the hand not in them"
  4. "THe model quality is abysmal"
  5. "Lighting is half decent but the environment fidelity and visual presentation is also abysmal"
  6. "The gameplay is god awful"
  7. "The animations are a jump from Counterstance but still not something I wanna show at the game jam no, it's
     very sad"
  8. "I can't hear the audio still, so no input there"
  9. "Player agency looks and feels non existent,"
  10. "the game isn't even 10 minutes long.... the court scene especially doesnt nearly build things up as much as
      it should"
  11. "We don't have an artstyle, all models are of varying quality"
  12. "I dont know if it's all like this because you didn't plan this entire thing out or if it's all you are
      capable of..."
  13. "Iam happy with how much you have gotten done by yourself in my absence regardless of quality"
  14. "Some animations are weirdly choppy, like the character itself sometimes looks like it's lagging, not the game"

  **Claude's answer to point 12, as given to him.** Mostly process, and some real limits.
  - The game was designed by Claude alone in the first minutes after the theme was announced, and all of it was
    built end to end at placeholder quality. Nothing was taken to finished quality first, so what "good" costs
    here was never learned. Breadth before a bar.
  - It was tested by a bot and judged on still frames. It was tuned for what a script can measure (reaches the
    end card, meets timing windows), not for a hand on the controls. His point 1 is literally true: the main
    player of this game so far has been the self-play.
  - Things were made with code that should have come from proper tools, and the generators were rationed
    absurdly: 4.5 of about 412 Rodin credits, one try per character, while the sets were scaled boxes.
  - The limits that are real: Claude cannot feel input or watch motion at speed, and its hand-built models and
    hand-posed motion are weak. Feel has to be judged by a person playing. Models and motion have to come from
    generators, capture and libraries, with Claude directing, checking and integrating.

  **Checked at once:** a close-up of the accused's hands (a view never taken before). The pistol is a tan slab
  hanging beside an open hand; the sheathed sword pokes out of fingers that do not close. Point 3 is right, and
  it had been in every frame since morning.

  ![The hands, close: nothing is held](devlog/img/2026-11-12-hands-not-holding.png)

  **What changes** (the plan put to him; his answer decides it):
  - Today's build is tagged `fallback-nov12-complete`: it plays from title to end card and stays the entry of
    last resort.
  - One minute to finished quality before anything is widened, and a person plays it before it is called good.
  - Tonight an art test: one character through a better pipeline (a concept image, Rodin's high tier, the same
    rig) and the bedroom's generated furniture under the engine's toon shading, in one written art direction.
    He says yes or no to a picture.
  - Then one minute he can play: the bedroom duel with a real move-set (free movement, a lock-on he toggles,
    light and heavy attacks, guard and parry, dodge, enemies that react to every hit), all motion from clips,
    weapons gripped.
  - Only then the rest: the three fights on that kit, the last charge as a real fight through the hall, the
    court rebuilt to build up, the sets redressed.
  Found in passing: the engine has a native toon shading model (ramp-controlled light, painted light edges,
  hatched shadow). A first probe on the bedroom worked at once. It becomes the base of the art test.
- **16:40 UTC (17:40 local). A build for the human's own hands, a key to mark what is wrong, the lag measured, the art test.**
  He is coming home to play the whole game himself, the first time a person holds it ("I'll take over fully with
  you and play the whole thingh"). Made ready for that:
  - **M marks the moment.** A person in a fight cannot type notes and will not remember afterwards which blow felt
    wrong. M keeps a screenshot and one line of state in `Saved/PlayNotes`: the scene, the take, what his body and
    the nearest enemy were doing, where the camera pointed, the frame time. "MARKED 3" shows in the corner for a
    second (after the screenshot, so the picture is clean). The packaged build presses it once on its own
    (`selfplay.ps1 -Extra "-ACMarkTest"`), so the note is known to reach the disk before he relies on it:
    `173100 | beat 9 | take 1 | player mode 0 health 5 sword 0 aiming 0 speed 0 at -205 -9000 92 | ... | frame 39.1 ms`.
  - **The package** played itself to the end card twice. The first run showed 19 to 29 ms a frame through the court
    scenes; the second, minutes later, 8.2 ms throughout with no frame over 33 ms. Nothing in the game had changed:
    the second session was rendering its art test in two editors during the first run. Three open editors hold
    16 GB of the card's memory. For his session the other editors go quiet. The roof duel lasts 14 s under the
    test hand's perfect aim now (the brother stands 16 and yields at 2).
  - **His point 14, measured** ("the character itself sometimes looks like it's lagging, not the game"). A new
    tool, `AsCharged/Scripts/motion_probe.py`, plays a stretch at a fixed 60 steps a second and writes down, for
    every displayed frame, where each fighter's capsule and ten of its bones are. Twenty seconds of the first
    duel: no pops (a bone jumping for one frame), no capsule jumps, no spins, hit-freezes 284 ms in all (longest
    67 ms). But the accused showed **exactly the pose of the frame before on 31.9 % of frames**, with twenty
    holds of a tenth of a second or more (the longest 0.72 s), and on 86 % of frames no bone of his moved a
    millimetre; the chart is a flat line with a spike at each parry. The wife beside him: 8.7 % identical
    frames, nearly all of it her wait before the fight starts, and 10 % under a millimetre. So the lag he saw is real and it is not the frame rate: the player's own body holds
    a keyed stance like a statue and twitches into each parry, next to a body driven by clips that never stops.
    Hand-keyed poses, blended or not, are dead between keys. The number to beat from here on is zero statue
    frames, and the tool checks it for every new move.
    A first, cheap step went in at once (17:45 local, in the source, not in the package he plays tonight): the
    standing clip's own movement, what it is now less what it was at its start, is laid over every held key.
    Measured again: identical frames 31.9 % to 14.5 %, the longest hold 0.72 s to 0.25 s. And the chart barely
    changes: a breath is not a fighting stance, and next to her he still hardly moves. The real cure stays a
    stance that is itself a clip.

    ![Movement of the fastest bone per frame: the accused above, the wife below; red is the hit-freeze](devlog/img/2026-11-12-motion-probe-duel1.png)
  - **The art test** (the second session; Claude Opus 5.5 working from the lead's written art direction). The
    accused again, by a better route: a concept image (fal nano-banana-pro), Rodin from that image at the High
    tier with a quad layout, the same rig, the corrected skinning script, 1.80 m. Attempt 1 was better than
    today's body in every frame (proportions, lapels, fingers, clean deformation in a walk and a cut) and wrong
    in one way: a photographic face, wrinkles and all, that broke into speckle at the shadow edge. Both sessions
    read it the same way, and the cause was upstream: the concept image was already photographic. Attempt 2
    changed only the concept ("a carved and hand-painted wooden statuette", large planes, a smooth mask-like
    face) and came out on the direction: a calm face in clean planes that holds under a hard lamp, a suit in a
    few brushed planes, the oxblood tie reading. Its weakness is the hands: the fingers are nearly joined. A
    third column with the normal map at 30 % came out featureless in the engine for a reason not yet found, and
    is not used. Cost: 2 Rodin credits and $0.30. The human says yes or no to the picture.

    ![Left to right: today's accused, attempt 1, attempt 2, the failed variant. Plain light, one warm lamp, faces, hands, attempt 2 walking and cutting](devlog/img/2026-11-12-art-test-accused-v2.png)
- **17:10 UTC (18:10 local). The player acts: a move-set where there was one button.** Written while the human
  was on his way home, built at 18:04 local, tried in the editor only. He has not played it: as this is written
  he is playing the 17:30 build, the old one.
  - **Two hands, two buttons.** Left mouse is the right hand: a cut with the drawn sword, chained up to three by
    pressing again (the third hits harder and costs a guard most of what it has); a shot with the pistol where
    the scene allows one; nothing while the sword is sheathed ("He will not."). Right mouse is the left hand: the
    guard, held. Raised within a fifth of a second before a blow it throws the blow off (the parry that used to
    be the whole game), and a cut begun right after comes quicker and counts double: the riposte is his to
    make now, not the game's. Space is a step: two metres where he is heading, or back, with a quarter of a second
    in which nothing touches him. With the pistol raised (the roof) right mouse aims and his feet are his defence.
  - **Nothing takes the camera or moves him by itself.** A cut turns him to the nearest enemy in front of where
    he means to go and steps him into reach; that is all the help there is. A press made a moment too soon is
    kept and obeyed when he is free.
  - **A held guard is not free.** Each blow on it wears it (a line over his health marks), a heavy one twice as
    much; worn out, it gives way and leaves him open. It covers his front only. A guard raised on time turns
    into the blow from any side, because in the bedroom two people attack him from two sides.
  - **She answers him.** Standing ready she stops his cuts, and each wears her guard; hammered on twice, she cuts
    back between his blows. Caught early in a wind-up, thrown off by a parry, or with her guard broken, she is
    open and the blade lands. Committed to a blow she takes his and still delivers hers. Her guard breaks for a
    moment (2.6 s) and mends; her strength (14) runs out for good, and then she sinks to her knees and the scene
    takes over. The film's condition for ending the third phase was "her guard is broken"; it is "she is spent".
  - **Phase one still teaches defence only** (he will not draw on her), but anything that costs her now moves it
    on: a blow thrown off, a blow stopped on his guard, a blow that finds air because he was not there.
  - **A stance can be a clip.** The pose layer of the animation code takes a looping clip in place of a key
    (`SetPoseClip`), for the fighting stance and the two held guards the second session bought from Meshy's
    library and is retargeting. Keyed stances were the 86 % statue.
  - **Tested so far, by scripts only.** The three cuts chain (picture). The duel plays through with the perfect
    test hand: 29 s, 17 s and 6.5 s for the three phases, the last far too short, hence her strength from 10 to
    14 and a guard that also stops the finishing blow. The human-speed hand (300 ms) took 28 blows and fell
    five times across the three phases, in a run whose timing means little: the editor in the background draws
    11 frames a second. `hand.py` now plays at a fixed frame step like the motion probe. Two rules changed
    after that run and are not built yet: a timed guard need not face the blow, and the test hand cuts only
    when she is open.
  - **Not done.** The bought stance, guard, step and hit clips are not in yet; the step borrows the jogging
    clips; the roof's new defence (the step) is untested; no person has played any of it.

  ![His first chained cuts, from the side: the press, the step in, the blade round, and the next](devlog/img/2026-11-12-moveset-first-chain.png)
- **17:20 UTC (18:20 local). A person plays it for the first time.** The human played the 17:30 package himself,
  with sound, for four and a half minutes, over a video stream (Moonlight), and could not get past the fight with
  the wife and the brother. He left no marks; he wrote instead. His notes, in his words:
  1. "Iam insanely impressed with the judge's voice, it's so good"
  2. "He never actually hits his gravel??"
  3. "Sound effects are much needed"
  4. "The room in which the fight takes place is exceedingly small"
  5. "Parry sucks, combat sucks"
  6. "Controls aren't great either. And I think a katana also makes no sense for this story, I think we wanna switch
     to knives, why the hell do they have katanas... Or maybe honestly ditch the blade entirely, and make it a pistol
     fight... but then how do u parry hmmm... We need to brainstorm the combat better"
  7. "Lighting looks incredible despite very poor envoirnment fidelity"
  8. "Music during combat is weirdly happy and very japnese??? It's one hell of a sad scene."

  And on testing: "Iam connecting to you via Moonlight. And I don't want the remote experience to cloud my
  observations", with an offer to test Windows builds on his own laptop (an RTX 4060, 90 Hz).

  What is true in that, from the lead's side. The swords were Claude's choice in the first minutes of day one and
  nothing in the story asks for them: these are people who were "posted" to each other. The duel music was
  prompted with taiko and wooden clacks; it could not have come out sad. The judge strikes nothing: the gavel is
  a sound and a white frame while his body sits still. The bedroom is nine metres by seven, with a bed, a
  wardrobe and a dresser in it and a camera that stands three metres behind him: small for three people fighting.
  And a parry
  with a window of a fifth of a second was judged through a video stream, which adds its own delay: the verdict
  on the design stands, the verdict on the timing has to be taken again on a machine he sits at.
  The sword move-set of the entry above was finished twenty minutes before these notes arrived, on a premise he
  had not confirmed. It is committed as history; the step, the timing code and the test tools carry over, the
  blades may not.
- **18:20 UTC (19:20 local). His answer to the brainstorm, and the evening it started: pistol and knife.**
  The lead had recommended pistols only, with a timed step in place of a parry. He kept the parry and found it a
  better home. First an armoured jacket raised against bullets, as a film he likes does it; then: "Iam happy to
  do some super human assasins as well, parrying bullets away with your knife sounds AWESOME too. Or maybe the
  gun itself has something to deflect the bullets away with??" The lead's answer: the knife. (The jacket is one
  film's signature, and these bodies have no jacket that can be lifted; the gun would give one hand two jobs.)
  It also turned out to be the smallest change, because the code written before his notes already had a guard
  hand and a gun hand.
  - **How he fights now, everywhere:** the pistol in his right hand (left mouse; six rounds, R reloads), a knife
    held reversed in his left (right mouse). Raised on time the knife knocks a bullet or her blade away: sparks,
    the frame holds for a beat on a bullet, and the shot he answers with is steady and counts double. Simply
    held, it stops blades and wears; it does not stop bullets. Space is a step, about 1.3 m, with a quarter of
    a second in which nothing touches him. There is no aim button; the dot is always there.
  - **The wife has a knife**, not a sword (her own clips, closing to 118 cm instead of 178; the library has no
    knife attacks). He will not shoot her: a shot with the pistol on her is refused, not wasted ("He will not.").
    When the story turns ("He raises it.", once "He draws.") she is no longer spared, and she fights like him:
    standing ready she knocks a plain shot away, which wears her guard; shot at twice she comes in at a run; a
    steady shot, or one that finds her open, lands. The two pictures of her end (the court's still and the
    night's own) show a pistol on her now, and in the dark there is one shot.
  - **The brother and the roof.** Bullets stop at whatever stands between two people (three pieces of cover on
    the roof, none on the opening line), and he moves until he has a clear line instead of firing into it. An
    ordinary hit no longer breaks his aim: until tonight any hit did, so the roof was won by holding the
    trigger and he never fired a shot. Only a steady shot staggers him.
  - **Found by the test hand, and it would have found the human in his first minute on the roof:** the parapet
    is 44 cm and the engine lets a character step up 45, so he could walk onto it and off the building, or be
    thrown over by a blow, and then fall for ever (a black frame with a health bar on it). He steps 24 cm now,
    does not walk off edges, is shoved along the ground instead of launched, and a fall ends the take.
  - **Things are held** (his review, point 3). The second session measured why they were not: the shared grip
    put a handle 7 cm from the hand bone, mid-palm, where on these bodies the knuckles are 16 cm out. Each body
    has its own grip now, and a one-frame finger curl per thing and hand is laid over the fingers last of all
    (every clip drives them open). Pistol, gavel and knife are generated models (Rodin), fitted to the handle.
    The keyed aim held the hand thumb-down, so the pistol hung upside down: the aim is a clip now, the pistol at
    rest has its own stance clear of the thigh, and the guard is a clip built on the aim.
  - **The judge strikes.** A generated clip, upper body, begun so that the gavel's head meets the bench as the
    sound falls, and held on screen for a third of a second before the cut. (As generated the wrist stayed
    straight and the gavel never touched the desk; the second session bent it.)
  - **Sound.** The duel music is a slow piece for piano, cello and low strings, from a prompt that says what the
    scene is; he has heard it: "I like the soundtrack alot, as to how it plays out in the game we'll see."
    Five sounds for the pistol fight (a bullet passing, the reload, the empty click, a bullet into cover, the
    cloth of a step).
  - **Tested by script** (fixed frame step, so the numbers mean something): the roof with a hand that reacts in
    250 ms: four bullets of four knocked away, the duel over in 12 s, nobody off the roof. The bedroom with a
    300 ms hand: 26 s, 16 s and 43 s for the three phases, 18 blows met of 26, one retake (it was 5 retakes and
    28 blows taken this afternoon with the sword rules). No person has played any of it yet.
    Packaged at 19:21 local: the build played itself from a clean folder to the end card in 202 s at 8.9 ms
    a frame, no frame over 33 ms (picture: four of its own screenshots).
  - **Faces.** He asked how characters would speak without lip sync. They cannot have it at a quality that
    survives a close-up: the engine's audio-driven faces need MetaHuman heads, and these are one-piece generated
    figures. He then proposed figures with no mouths at all, like a design from an earlier project of his. The
    lead will not copy that design or take anything from that project (it names an existing character, and it
    is not jam work), but the idea is already here: the judge has no face. One test body was made tonight, the
    accused as a dressed wooden figure with a smooth head (picture). His call.
  - **Where he tests.** He was playing through a video stream. Builds now go to his own laptop over the home
    network (a file server on this machine that offers one folder), and that laptop is also the clean machine
    the submission checklist asks for.
  - **Is the engine being used to the full?** He asked. No. Of the 128 toolsets its agent interface offers
    tonight this project uses about a dozen (Python, scene capture, play and input, live coding, Niagara, mesh
    import, console). Not used: the Blueprint DSL, Control Rig, physics assets (a body that falls as a body
    instead of a clip that stops half way), cloth, PCG, State Tree, Sequencer, MetaSound authoring, Texture
    Graph, UMG. The toon shading model new in 5.9 is probed and not in. And the generators are barely touched:
    about 12 of 420 Rodin credits, 150 of 1,100 Meshy, $1 of fal's $30.

  ![From the packaged build's own run: her knife, his brother at the door, the pistol on her, the roof](devlog/img/2026-11-12-knife-and-pistol-selfplay.png)
  ![The judge strikes: raised, coming down, on the bench](devlog/img/2026-11-12-gavel-strike.png)
  ![The pistol in a closed fist: per-body grip and finger curl (the second session's close-ups)](devlog/img/2026-11-12-pistol-in-the-fist.png)
  ![The knife guard and the flick that knocks a bullet away](devlog/img/2026-11-12-knife-guard-closeup.png)
  ![No mouths: today's accused, attempt 2, and the faceless figure](devlog/img/2026-11-12-art-test-accused-faceless.png)
- **18:50 UTC (19:50 local). He plays on his own machine, and says what he sees.** The build of 19:23 reached his
  laptop over the home network (his address fetched it at 19:28) and ran. His notes, in his words:
  1. "It black screened for a good 6 seconds, then suddenly the game popped into existence"
  2. "there's a bizzare noise always playing for some reason"
  3. "Can't use settings for shit, can't interact with it mouse at all"
  4. "All key bindings in UI looks awful"
  5. "But hey it works! Also cool thinking on over network download!"
  6. "Let's do the counterstance look, from the counterstance repo you should be able to get the designs for male
     and female ... hopefully the models for the husband and wife look good and can be reused" (for two characters
     of his other project)
  7. "the clothing doesn't behave like clothing, it bends along the model, I don't think the cloth is separated
     from the model."
  8. "the house is very small the camera clips out left right and center, and I wanna start by being spawned at
     the end of the street and walking towards my home, really set in the warm tone, warm thoughts of the guy
     having a long tough day at work, in disbelief of the horrifying things his management asked him to do and
     how he can't wait to embrace his wife"
  9. "our dialogue and texts are awful, what is all our phrasing and wording on the nose 'Thats the cut that the
     court saw' really...? None of the court dialogue is court like... the dialogue between characters is so dry
     as well..."
  10. "some characters squeeze in? Either idk when parrying or dodging...? And the wife fights laying on the
      floor"
  11. "How about I make the models on tripo? ... and you take care of making as good of envoirnments possible"

  **Point 10 was the lead's bug of two hours earlier, shipped unseen.** A change meant to stop attack clips from
  sliding a body ("action clips never move the root") put the whole root bone back to the skeleton's rest. The
  library clips stand their bodies up with that bone, so every blow of hers was delivered lying on her back,
  and his steps and guard hits were bent the same way. The self-play passed, because it checks that the film
  reaches its end and nothing about how a body looks; the lead had photographed hands and a guard that evening
  and not one blow. The fix removes only the ground the root covers and keeps its turn and height; her attack
  was photographed afterwards from the side, upright. The rule this breaks is already written down ("look close
  and look at motion"), so the lesson is narrower: after any change to how clips are played, photograph a blow,
  a step and a hit before a build leaves the machine.

  ![What he saw: her blow, delivered from the floor (the last two frames)](devlog/img/2026-11-12-blows-lying-down-bug.png)

  **Point 6 is refused as asked, and offered as something else.** The two design sheets in his other project are a
  named franchise character's look: a black body filled with stars, three horns, green eyes, white hands; their
  folder carries its name. The jam's rules bar third-party characters and look-alikes, and the sheets are from
  October besides. Nothing from that project goes into this one. What is his own in the same project, and safe,
  is an older idea: near-black faceless figures with a hard bright rim of light, shaped by their clothes. That,
  dressed, is what the lead has offered to build toward; and he will make the character models himself (point
  11) while the lead takes the environments.

  **Done in answer so far:** the bedroom is thirteen metres by nine with twelve generated pieces of furniture in
  it (the second session: bed, wardrobe, nightstand, dresser, chair, curtains, a folding screen, a bookcase, two
  armchairs, a low table, a trunk, a standing lamp; 6 Rodin credits), and four more sounds (knife on knife,
  a shell on the floor, the door, the air slowing). Not done yet: the black start, the noise (not yet found),
  the settings and the mouse, the key hints, the camera and the walls, the street, and every word of the script.

  ![The bedroom, thirteen metres by nine, furnished by generation](devlog/img/2026-11-12-bedroom-13x9-generated.png)

- **19:40 UTC (20:40 local). His laptop notes, one by one; a build that crashed at launch, and why; every word rewritten.**
  Written by the lead (Claude) from its own measurements and frames; the quotes are the human's.

  **1. "A bizzare noise always playing."** He added: "it happened during the wife fight, I paused the game and the
  noise wouldn't stop". That named the bedroom, and its room tone was measured: two thirds of its energy below
  80 Hz, with narrow peaks at 1.6, 2.4 and 4.4 kHz. On this machine's speakers the rumble covers the peaks; on a
  laptop the rumble is not reproduced and the whine is what is left. A second generated tone came back nearly
  silent and needed 43 dB of gain, which is a recording of the codec. A room at night is filtered noise, so the
  tone is now made with numpy (`make_room_tone.py`: 13.5 s, -30 dBFS, no tones by construction, the tail faded
  into the head so it loops). Still to check the same way: the roof's and the kitchen's tones, which show narrow
  peaks as well.

  **2. "Can't use settings for shit, can't interact with it mouse at all."** The pointer is shown whenever the
  film is held or the settings are open, the three lines of the hold screen can be clicked, and the line under
  the pointer lights. Checked in play that the pointer is switched on while held; not yet tried with a real mouse
  by a person.

  **3. "All key bindings in UI looks awful."** The hints were one line of capitals. Now each key is a drawn cap,
  the mouse buttons are a small mouse with the button filled, and what to do is one line of typewriter italics
  above them. What she says in a fight moved up a line: it printed on top of the new tip in the first frame.

  ![The hold screen and the key caps](devlog/img/2026-11-12-held-screen-keycaps.png)

  **4. "The camera clips out left right and center."** Three faults, found in this order.
  - The first day lifted a room's walls out of the camera's way in every fight, so the camera could leave the
    room; that is what he saw. Walls stop the camera now (`ac.StageWalls 1` brings the old way back).
  - With walls solid, the first frame of the first fight came out with a black band over its bottom third. The
    frame was not letterboxed: he started 1.8 m from the door wall, the camera behind him had nowhere to be and
    came to rest on top of the bookcase, whose lid was the band. Asking the engine where the camera was, and what
    stood within 1.2 m of it, found it in one call. Tall furniture now carries an unseen column from its foot to
    above camera height that the camera cannot enter; low furniture is still passed through; he starts four
    metres into the room; the folding screen moved off the line between the door and the bed.
  - With his back to a wall the arm shrinks to under a metre and the back of his own head was half the picture.
    Closer than about a metre he is not drawn for his own camera. His shadow stays, and a story shot (another
    camera) still sees him.

  ![Back to the wall, before and after](devlog/img/2026-11-12-back-to-wall-before-after.png)

  **5. Furniture.** The kitchen and the court took their eleven generated pieces at twenty places (the second
  session made and measured them; the lead placed them through `make_sets.py`, each with its box fallback). The
  dock and the rails read salmon under the court's key light; a shared material for generated props, so they can
  be tinted and take the film's shading, is the next look step and is not done.

  ![The kitchen and the dock, generated](devlog/img/2026-11-12-kitchen-court-generated.png)

  **6. "It black screened for a good 6 seconds": tried, crashed, removed.** The lead wrote a loading card with the
  engine's movie player (a Slate widget shown while the map loads). The editor never runs that path. The packaged
  build died eleven seconds after launch, and the self-play that follows every package caught it before the build
  went anywhere: no pictures, one crash report. A Shipping crash names only offsets; resolved against the PDB
  (`tools/symbolize.py`, written for this; Windows' own dbghelp and the compiler's symbolizer both returned
  nothing, the engine's dbghelp worked) they read `FD3D12CommandContext::SetRenderTargets` under
  `RHIBeginRenderPass` on a task thread: the engine's loading-screen thread beginning a render pass with no
  target. That is engine code on a preview build, so the card is out and the black start is still open. The
  next attempt does not use the movie player: a tiny first map that shows the title while the film's map loads
  behind it.

  **7. The street, and the script.** The thirteen pieces of the new opening arrived at 20:35 local (7.5 Rodin
  credits; prompts name no make, place or work). And every line of the game was rewritten after his note ("on the
  nose ... None of the court dialogue is court like ... so dry"): `AsCharged/SCRIPT.md`, second draft, not voiced
  and not in the game until he has read it. What changed in kind: the court reads an indictment and asks for a
  plea; the idea of the cut moved inside the story (the house was wired by the people who placed his wife and
  brother with him, the prosecution plays seconds of it, and he asks for all of it: that request is the
  Director's Cut); the family speaks in contractions and past each other; and the film opens on the walk home,
  with his thoughts, before the gavel cuts to the court.

  ![The street's thirteen pieces, as generated](devlog/img/2026-11-12-street-pieces.png)

  **Tests on this build.** A 300 ms hand through the three bedroom phases: 23.6 s, 21.0 s and 40.0 s, 23 blows
  met of 30 (77 %), one retake. The roof with a 250 ms hand: 13.4 s, no retake. The package from a clean folder:
  205 s to the end card, 39 pictures, no crash, 8.8 ms a frame. Zip 535 MB (it was 496 before the furniture).

  **The human, meanwhile.** "The gravel looks awesome btw, the new model is incredible" (the judge's gavel, a
  Rodin piece from the afternoon). He is making the cast himself in Tripo and asked which profile to use; the
  answer he got: high detail rather than smart topology (the lead reduces it by script and keeps the fingers), an
  A-pose, empty hands, no rig from Tripo, GLB with textures into `Handoff/characters_in`. He also narrowed the
  look he wants to "just the body shape, face and eyes ... hair on top, none of the starry skin and have clothes
  on top", which is inspiration and not a copy; the cautions he was given: no horns, another eye colour, and
  neither those sheets nor that character's name into a generator.

- **22:00-00:35 UTC (23:00-01:35 local). The menu becomes the judge's bench; the film's first shot; the cast arrives.**
  Written at 01:45 local by a third Claude session from the commits, their messages, the handoff notes and the
  frames in `devlog/img`; it drove nothing. The quotes are the human's. Two sessions did the work: the lead (Claude,
  the game's editor) and the character session (Claude, a probe editor of its own on another port).

  **1. The bench menu.** He said yes to the idea ("I like the menu idea, it's cool"). The first sketch (23:17): three
  papers on the judge's bench, his hands, the gavel and its block, the words typed onto the papers by the HUD and
  sized to each sheet as the camera sees it. Begin: he raises the gavel, it lands 1.2 s later, and that is the cut to
  the court.

  ![The first sketch of the bench menu](devlog/img/2026-11-12-bench-menu-sketch.png)
  ![Begin: the gavel comes down](devlog/img/2026-11-12-bench-menu-begin-strike.png)

  **2. "The mouse control over UI is abyssmal."** Also: "I clicked settings and it started the game", "Why are u
  binding menu options to keys... who does that." The cause was structural: the menus listened on the game's own
  bindings, so a click was also *fire*, which was also *begin*. Now one unseen input layer (`ACMenuSurface`) owns the
  mouse and keys while any menu is up: the pointer chooses, a click takes, arrows and pad steer, Enter takes, Escape
  goes back. No letter is bound to a choice and none is printed. The settings had ignored the mouse for a second
  reason (they stop the HUD's drawing before the point where menu input was read); they read it themselves now.

  **3. "Make it a 1000 times cooler and more fun and reactive and impressive."** On the first paper-and-ink slice.
  The camera breathes and leans toward the pointer; words are typed onto the sheets key by key; the chosen sheet
  slides toward the reader and lifts; a stamp (SO ORDERED, ADJOURNED, PROCEED) lands before a choice is acted on.
  The stamps, the typewriter key and two interface sounds (a sheet sliding, a stamp) were made with PIL and numpy
  (`make_ui_art.py`), no generation.

  **4. The settings as an order of the court.** "Still sucks a wee bit", "Iam missing the per setting preview that
  perfectly showcases what each setting does in realtime", "text on the options is a bit blurry". The sheet is typed,
  ruled and punched, its red rule travels to the chosen line, a changed value is red for a moment. Twenty-seven lines
  each name a scene the picture cuts to when the line is chosen, and the scenes move (she cuts and steel sparks, a
  shot crosses, the judge strikes), because a setting about shadows, effects or blur cannot be judged on a still.
  Dark type lost its drop shadow and sits on whole pixels (the blur). Then: "dont use actual in game scenes as
  examples... dont want spoilers". So every preview now cuts to an exhibit room that is in no scene: two faceless
  figures on a rug, standing water with a brass ball and a mirror, a window with its shaft of light, a fire in a
  brazier, generated furniture for surfaces. The held film became a court recess slip.

  ![The settings as an order of the court](devlog/img/2026-11-13-settings-court-order.png)
  ![The recess slip, and a preview that moves](devlog/img/2026-11-13-recess-and-moving-preview.png)
  ![The exhibit room: nothing of the film before it is played](devlog/img/2026-11-13-exhibit-room-previews.png)

  **5. The film's first shot, as he gave it.** "The very first thing the player sees when beginning the game is
  darkness followed by a sound of hammer, we see the gravel pressing against the the sound block, that's the first
  shot with the audio que of an ongoing court session, we drop in mid dialogue". Built that way: dark, the gallery
  murmuring (one paid sound, $0.018 at fal), the hammer, the picture opening on the gavel resting on its block in
  the judge's hand. Recorded in `AsCharged/STORYBOARD.md` with his other decisions: names Clyde, Vee, Axon and "the
  handler"; the street walk moves to the start of the night; kneel, carry and light are in ("Oh yeah lets go!").

  ![The film's first shot: the gavel on its block](devlog/img/2026-11-13-opening-shot-gavel.png)

  After his first try: "the jump to gameplay remains exceedingly abrupt", "we need a soundtrack while you are still
  in menu", "some sounds are louder than the others". The menu has the court's music under it; begin fades the bench
  and the music out over a second; the first picture rises from the dark over half a second as the music comes in;
  interface sounds are about half as loud. And a fault his play exposed: sounds were read from disk at first use,
  which stalled the picture and made effects late; all are loaded at start now. The menu words became plain (PLAY,
  SETTINGS, QUIT, court words small; the pause slip says PAUSED). `Play As Charged.bat` and a desktop shortcut start
  the newest package.

  **6. The cast, from his own models.** He made Clyde, Vee, the brother, the judge and two elders in Meshy. The
  character session reduced each to 60,000 triangles (UVs and textures kept), used a Meshy auto-rig per body only for
  its joint positions (5 credits each, in the ledger), and fitted the game's own 68-bone skeleton to them with
  bone-heat weights, so the clips the game has play on them. Hands were found by script, not by eye
  (`Handoff/anim/scripts/auto_landmarks.py`): each hand is turned to point down its own length, cut every 3 mm, and
  the loops followed up from the tips; checked against hand-read joints on Vee, tips within 0.6 cm. The first judge
  had both hands fused into his coat pockets; the human regenerated him with hands out.

  The coat skirts of Clyde and the judge are real-time cloth (Chaos Cloth built through Dataflow, all by script):
  the skirt cut away below 0.95 m as its own section, its top 6 cm pinned, free up to 40 cm below that, tethered, and
  colliding with the body's physics asset. The judge's coat front came from the generator with faces turned inward,
  so the white outline shell showed through it; `split_skirt.py` now turns faces outward per connected piece. Seen in
  motion in a probe editor: `Handoff/art/clyde_coat_cloth.mp4`, `Handoff/art/judge_coat_cloth.mp4` (the coat swings
  and trails with the walk), `Handoff/art/brother_and_elders.mp4`. Cloth values are the template's until a person has
  seen them in play. How to put them in the game: `Handoff/anim/INSTALL_NEW_BODIES.md`; installing started at 01:35.

  **Tested and not.** Menus, settings and previews were judged on editor frames; the mouse, the lean and the stamp
  only by the human's own hands. The last build (sounds preloaded, the fade) was compiled and packaged, not run.
  The human, at 01:40: "no more self-plays today, too many happened already". Meshy: 716 of 1,100 credits left.

### 2026-11-13 (day 2), 00:00-02:00 local: the human's cast, from Meshy, into the game (character session)

**What the human did.** Made every character himself in Meshy (Clyde, Vee, the brother, the judge, an old man and an
old woman), after the Tripo bodies with separately generated clothes "didn't exactly look stylish, just a curse of
colours". He compared Meshy and Tripo versions of Clyde and let the session choose (Meshy: the waistcoat, tie, watch
chain and a face with character); regenerated the judge when his hands were fused into his coat pockets; and, with
the lead out of usage, said "go for it yourself" for the install.

**What the AI did.**
- **Rigging.** Each body reduced to 60,000 triangles, joints from a Meshy auto-rig (5 credits each), hands found
  automatically by cross-sections (a new tool, checked against hand-read joints), fitted to the game skeleton, posed
  and photographed close (fists, a stride).
- **Cloth.** Clyde's and the judge's coat skirts became real-time cloth (Chaos Cloth built by script from the
  engine's template). Shown in the probe; not in the game yet.
- **The install.** The new bodies sit beside the old ones and wear the old skeletons, so the game's existing clips
  and poses serve them. The anim instance gives each body its own bone lengths. `ac.OldBodies 1` brings the first
  day's bodies back.
- **Two problems found by looking, not by the logs.**
  - Clyde stood in the dock with no head. Every body fitted to the accused had its head bone turned 150 degrees, by
    the reference bone's meaningless axis. Fixed in the fitter, and all four refitted.
  - A patch of the judge's coat faced inward and showed the white outline through it. The figure material is now
    two-sided.

**Still open.**
- The judge's fingers close loosely on the gavel.
- The elder woman's skirt is fused to her legs, so it cannot be cut free for cloth the same way.
- Clyde's coat cloth is not in the game yet.
- The human has not played it yet. A person plays before anything is called good.

![Clyde in the dock](devlog/img/2026-11-13-clyde-dock.png)

- 2026-11-13T00:43:43.257930+00:00 Tripo environment prop `gavel` for 1. The opening shot and the menu (the judge's bench, seen close). Model `v3.1-20260211`, task `14842aba-c87a-4507-b9f7-6cf0410452a1`, cost 20 credits; balance before 1000, projected after this task 980.0. Prompt: a wooden judge's gavel, turned dark walnut, a brass band round the head, lying on its side, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T00:45:59.241059+00:00 Tripo environment prop `sound_block` for 1. The opening shot and the menu (the judge's bench, seen close). Model `v3.1-20260211`, task `ef85ea0e-9676-484c-81d0-04fb3830aeec`, cost 20 credits; balance before 980, projected after this task 960.0. Prompt: a round wooden sound block for a gavel, dark walnut, slightly worn in the middle, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T00:48:14.978401+00:00 Tripo environment prop `judge_bench_top` for 1. The opening shot and the menu (the judge's bench, seen close). Model `v3.1-20260211`, task `b3bb7980-2c11-4ef3-97ce-bd29c5ffb169`, cost 20 credits; balance before 960, projected after this task 940.0. Prompt: the top of a judge's bench as a low slab: dark oak with a green leather inlay and a brass edge, seen as one flat desk top, 220 cm wide, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T00:50:30.995126+00:00 Tripo environment prop `brass_desk_lamp` for 1. The opening shot and the menu (the judge's bench, seen close). Model `v3.1-20260211`, task `3fd499bc-63d9-4a7d-9abd-8b611e0b1387`, cost 20 credits; balance before 940, projected after this task 920.0. Prompt: an old brass desk lamp with a green glass shade, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T00:52:15.394809+00:00 Tripo environment prop `case_files` for 1. The opening shot and the menu (the judge's bench, seen close). Model `v3.1-20260211`, task `daff41a4-1664-48cf-a58b-14bda61373a8`, cost 20 credits; balance before 920, projected after this task 900.0. Prompt: a stack of worn cardboard case files tied with red ribbon, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T00:55:01.853422+00:00 Tripo environment prop `inkwell_tray` for 1. The opening shot and the menu (the judge's bench, seen close). Model `v3.1-20260211`, task `8a6fc278-3e87-4d88-a3e7-358d61796885`, cost 20 credits; balance before 900, projected after this task 880.0. Prompt: a glass inkwell with a brass lid and a steel dip pen lying beside it on a small tray, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T00:57:17.426935+00:00 Tripo environment prop `rubber_stamp` for 1. The opening shot and the menu (the judge's bench, seen close). Model `v3.1-20260211`, task `3b1bee5e-cddf-4f07-b861-cc05b01c4ee5`, cost 20 credits; balance before 880, projected after this task 860.0. Prompt: a rubber stamp with a turned wooden handle, standing on a red ink pad in a tin, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T00:59:32.106179+00:00 Tripo environment prop `court_bench` for 2. The courtroom. Model `v3.1-20260211`, task `07984e3e-153c-4acc-947a-5d5fdf524c0c`, cost 20 credits; balance before 860, projected after this task 840.0. Prompt: the front of a tall judge's bench, dark carved oak panels, a cornice along the top, 470 cm wide, 240 cm tall, flat back, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:01:17.002209+00:00 Tripo environment prop `accused_dock` for 2. The courtroom. Model `v3.1-20260211`, task `2d245823-688c-482b-b211-bac4cd2296a3`, cost 20 credits; balance before 840, projected after this task 820.0. Prompt: a wooden dock for the accused in an old courtroom: a waist-high enclosure of dark oak panels with a brass rail, open at the back, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:04:03.279685+00:00 Tripo environment prop `court_pew` for 2. The courtroom. Model `v3.1-20260211`, task `161c37a9-0a23-492c-863c-1757c003c5db`, cost 20 credits; balance before 820, projected after this task 800.0. Prompt: a long wooden courtroom pew with a high back, dark oak, worn seat, 420 cm long, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:06:49.894066+00:00 Tripo environment prop `court_balustrade` for 2. The courtroom. Model `v3.1-20260211`, task `3bb334bb-e0af-4cee-8763-909e07e9bbfc`, cost 20 credits; balance before 800, projected after this task 780.0. Prompt: a wooden courtroom balustrade: a row of turned balusters under a handrail, dark oak, 580 cm long, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:08:34.722089+00:00 Tripo environment prop `court_window` for 2. The courtroom. Model `v3.1-20260211`, task `51a7d5b1-6447-4861-89a3-0effa45628cf`, cost 20 credits; balance before 780, projected after this task 760.0. Prompt: a tall narrow arched courtroom window with a stone surround and leaded glass, 500 cm tall, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:10:50.254678+00:00 Tripo environment prop `clerk_desk` for 2. The courtroom. Model `v3.1-20260211`, task `d1ff0113-368c-487e-8f96-6f8329dd285b`, cost 20 credits; balance before 760, projected after this task 740.0. Prompt: a clerk's writing desk, dark oak, sloped top, a low gallery rail round it, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:13:05.890857+00:00 Tripo environment prop `court_doors` for 2. The courtroom. Model `v3.1-20260211`, task `6992a806-e677-45dd-ab85-4a3c9d4253a6`, cost 20 credits; balance before 740, projected after this task 720.0. Prompt: a pair of tall double courtroom doors, dark oak panels, brass handles, in a stone frame, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:15:21.687415+00:00 Tripo environment prop `court_pendant` for 2. The courtroom. Model `v3.1-20260211`, task `13a2ec6e-fb72-4104-9e8a-bdd3fdbed2de`, cost 20 credits; balance before 720, projected after this task 700.0. Prompt: a hanging courtroom pendant light, a ring of brass with frosted glass globes, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:17:06.789069+00:00 Tripo environment prop `terraced_house_front` for 3. The street (the walk home). Model `v3.1-20260211`, task `27249c17-47c6-4697-8389-4763012083b2`, cost 20 credits; balance before 700, projected after this task 680.0. Prompt: the front wall of a two-storey terraced brick house, a panelled front door with two stone steps, four sash windows with drawn curtains, flat like a stage flat, 800 cm wide, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:19:53.738087+00:00 Tripo environment prop `bay_window_house_front` for 3. The street (the walk home). Model `v3.1-20260211`, task `cf7c1c42-8346-4023-a069-e4389c862546`, cost 20 credits; balance before 680, projected after this task 660.0. Prompt: the front wall of a two-storey terraced house with a ground-floor bay window and a slate roof edge, flat like a stage flat, 900 cm wide, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:22:09.590172+00:00 Tripo environment prop `street_lamp` for 3. The street (the walk home). Model `v3.1-20260211`, task `fd01c054-70e3-4d65-8e2f-039dadfcb285`, cost 20 credits; balance before 660, projected after this task 640.0. Prompt: an old cast-iron street lamp with a glass lantern, 430 cm tall, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- **01:50-03:00 local, Nov 13. Fire, parry sparks and blood, remade (the effects session).** The human: "THe fire
  particle effect, parry, blood these are our some of our weakest aspects". Done in a probe editor of its own
  (`D:\t\FxProbe`, port 18089) because the game's editor belongs to another session; everything is script, so the
  game takes it with one run of `make_fx.py` (`Handoff/fx/INSTALL_FX.md`).

  **Fire: simulated, not drawn.** The old flame was a teardrop worn away by noise in a material; it read as a flat
  cut-out sheet. Now `AsCharged/Scripts/fx_sim.py` runs a small 2D fluid simulation in numpy (heat, smoke and
  velocity on a 128x256 grid; buoyancy, vortex confinement, uneven cooling) and bakes 64 frames into one 8x8
  flipbook, which `NS_Fire` plays on a handful of tall sprites. Free: no generator, no download. What it took, in
  order (each judged on a contact sheet before the next): the first run blew up (cubic interpolation overshoot);
  the grid pressure solve left horizontal stripes (odd and even cells drift apart), replaced by an exact Fourier
  solve; a two-cell wobble showed as teeth on the flame's edges until a light blur; then the shape, between a
  single candle ribbon and a solid blob, by the width of the bed and how fast heat cools with height.
  In the engine three more faults: the fire lamp came out blue (`unreal.Color` takes its channels in another
  order; linear colours now); the engine's newer flipbook module needs to be pointed at a renderer and, left alone,
  played one frame for ever, which only frames 333 ms apart showed (the older module, driven by each particle's
  own random start, is used); and all sprites alike made a flat-topped comb (each now has its own height and start
  frame).

  ![Fire: Nov 12's drawn flame, Nov 13's simulated one, and the simulation itself](devlog/img/2026-11-13-fire-simulated.png)

  **Parry sparks.** Nov 12's burst threw equal streaks round the whole sphere at one instant; frozen, it read as a
  drawn sun. Now a fan thrown off along the blow, long streaks that arc down and cool from white to gold to red, a
  second smaller spray 35 ms later (steel keeps shedding), heavier bits that fall, a small flash and a glint. A
  particle light was tried for the flash and taken out again: the game already flashes its own clash lamp.

  **Blood (new).** A short spray of red drops along the blow that arc and fall, and a thin mist; gone in under a
  second, no pools or stains (rated for teens). The first try was invisible: these materials are unlit, so a
  "dark red" of 0.9 is near black in a film exposed for a mid grey of 5. Then the drops were the size of real drops,
  which at the duel's 3.5 m are specks; they are sized for the camera now.

  ![Sparks before and after, and blood, at a tenth of game speed](devlog/img/2026-11-13-sparks-and-blood.png)

  **Not done.** None of it has been seen in the game's own sets or by a person. Two code changes are proposed for
  the lead, not made (a header change needs the game's editor restarted): sparks thrown the way the blade throws
  them, not straight up as `Clash` passes now; and a `Blood()` call where blows and shots land.

- 2026-11-13T01:23:23.711173+00:00 Tripo environment prop `garden_wall_gate` for 3. The street (the walk home). Model `v3.1-20260211`, task `d8c09972-329d-4eee-aadb-9fa917c39085`, cost 20 credits; balance before 640, projected after this task 620.0. Prompt: a low brick garden wall with a wrought-iron gate between two brick posts, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:25:08.585900+00:00 Tripo environment prop `privet_hedge` for 3. The street (the walk home). Model `v3.1-20260211`, task `a2d69a04-e09c-4375-827f-32ad8ef4461e`, cost 20 credits; balance before 620, projected after this task 600.0. Prompt: a clipped privet hedge, 300 cm long, 130 cm tall, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:27:55.006223+00:00 Tripo environment prop `saloon_car` for 3. The street (the walk home). Model `v3.1-20260211`, task `3b7d1f21-30b7-46b3-802c-120cbc7224a1`, cost 20 credits; balance before 600, projected after this task 580.0. Prompt: a small rounded four-door saloon car from the middle of the last century, dark green, chrome bumpers, no badges, no number plate, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:30:11.530490+00:00 Tripo environment prop `winter_tree` for 3. The street (the walk home). Model `v3.1-20260211`, task `ceb1413a-6838-4f37-a50c-6847e051483f`, cost 20 credits; balance before 580, projected after this task 560.0. Prompt: a bare winter street tree with a full round crown of branches, 650 cm tall, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:31:55.471471+00:00 Tripo environment prop `dustbin` for 3. The street (the walk home). Model `v3.1-20260211`, task `a050ed1c-6482-4c85-bd37-4298d6b9551e`, cost 20 credits; balance before 560, projected after this task 540.0. Prompt: a galvanised metal dustbin with a lid, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:34:40.864238+00:00 Tripo environment prop `bicycle` for 3. The street (the walk home). Model `v3.1-20260211`, task `f77ec956-4c75-406e-9e8f-7d288bd95ace`, cost 20 credits; balance before 540, projected after this task 520.0. Prompt: a black upright bicycle leaning on its stand, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:36:55.565613+00:00 Tripo environment prop `kitchen_table` for 4. The kitchen. Model `v3.1-20260211`, task `b3b109d3-db0d-4f55-a39a-13d7a4884fe1`, cost 20 credits; balance before 520, projected after this task 500.0. Prompt: a plain scrubbed wooden kitchen table, 190 cm long, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:39:11.615279+00:00 Tripo environment prop `kitchen_chair` for 4. The kitchen. Model `v3.1-20260211`, task `7339736c-8f91-43d1-88b7-40c8052d0ee7`, cost 20 credits; balance before 500, projected after this task 480.0. Prompt: a plain wooden kitchen chair with a spindle back, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:41:26.658047+00:00 Tripo environment prop `kitchen_range` for 4. The kitchen. Model `v3.1-20260211`, task `34c54236-f94d-44d5-a349-0b22cedfc913`, cost 20 credits; balance before 480, projected after this task 460.0. Prompt: an old enamel kitchen range with two ovens and a hob, cream and black, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:44:11.701735+00:00 Tripo environment prop `kitchen_cupboards` for 4. The kitchen. Model `v3.1-20260211`, task `9b461c29-0852-4d4d-8a26-5e21519baff7`, cost 20 credits; balance before 460, projected after this task 440.0. Prompt: a run of painted wooden kitchen cupboards with a wooden worktop and a ceramic sink with one brass tap, 420 cm long, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:45:55.394717+00:00 Tripo environment prop `kitchen_pendant` for 4. The kitchen. Model `v3.1-20260211`, task `0a687399-2c5d-4725-8b90-da6b00921d80`, cost 20 credits; balance before 440, projected after this task 420.0. Prompt: a hanging kitchen lamp with a dark enamel shade on a cloth cord, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:47:40.401034+00:00 Tripo environment prop `kitchen_dresser` for 4. The kitchen. Model `v3.1-20260211`, task `687556d7-bbd1-4b90-a145-04f6fff95249`, cost 20 credits; balance before 420, projected after this task 400.0. Prompt: a kitchen dresser with plates on its shelves, painted wood, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:50:26.823276+00:00 Tripo environment prop `double_bed` for 5. The bedroom. Model `v3.1-20260211`, task `9676a192-3dd0-44ff-b9b0-7ab03c52d046`, cost 20 credits; balance before 400, projected after this task 380.0. Prompt: an iron-framed double bed with a wooden headboard, a pale blanket and two pillows, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:52:43.156543+00:00 Tripo environment prop `wardrobe` for 5. The bedroom. Model `v3.1-20260211`, task `cb67c01d-7dad-4152-a7a2-0b1cb8133211`, cost 20 credits; balance before 380, projected after this task 360.0. Prompt: a tall dark wooden wardrobe with two doors and a mirror in one, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:54:28.627238+00:00 Tripo environment prop `folding_screen` for 5. The bedroom. Model `v3.1-20260211`, task `609e4fa6-5ea6-4220-86ab-1c32dbfdf800`, cost 20 credits; balance before 360, projected after this task 340.0. Prompt: a three-panel folding screen, dark wooden frames with pale cloth panels, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:56:13.636673+00:00 Tripo environment prop `red_armchair` for 5. The bedroom. Model `v3.1-20260211`, task `386a584a-58ba-4305-96b4-ad9a6497f62e`, cost 20 credits; balance before 340, projected after this task 320.0. Prompt: a worn red velvet armchair with rounded arms, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T01:58:59.183824+00:00 Tripo environment prop `bookcase` for 5. The bedroom. Model `v3.1-20260211`, task `5b346841-1e99-47ef-b773-2dc9ba79db23`, cost 20 credits; balance before 320, projected after this task 300.0. Prompt: a tall bookcase full of old books, dark wood, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T02:00:48.453938+00:00 Tripo environment prop `chest_of_drawers` for 5. The bedroom. Model `v3.1-20260211`, task `aba80e13-9a39-40ac-8f5b-daeeabd71026`, cost 20 credits; balance before 300, projected after this task 280.0. Prompt: a chest of drawers with a small mirror on top, dark wood, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T02:03:03.701497+00:00 Tripo environment prop `bedside_table` for 5. The bedroom. Model `v3.1-20260211`, task `923cd5bf-0961-453c-87f8-efe854a7a68e`, cost 20 credits; balance before 280, projected after this task 260.0. Prompt: a bedside table with a small lamp with a cloth shade, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T02:04:48.729104+00:00 Tripo environment prop `chimney_stack` for 6. The roof. Model `v3.1-20260211`, task `672b4ea0-bc3f-4e96-a8d1-181474a777d8`, cost 20 credits; balance before 260, projected after this task 240.0. Prompt: a brick chimney stack with four clay pots, 220 cm tall, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T02:06:33.766159+00:00 Tripo environment prop `roof_water_tank` for 6. The roof. Model `v3.1-20260211`, task `f770825a-8d39-4469-91f0-2b0546a88344`, cost 20 credits; balance before 240, projected after this task 220.0. Prompt: a rooftop water tank on a steel frame, riveted, weathered, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- 2026-11-13T02:08:49.616969+00:00 Tripo environment prop `roof_access_hut` for 6. The roof. Model `v3.1-20260211`, task `9a38fd47-8810-4dc4-a0ab-caf4d2e0b327`, cost 20 credits; balance before 220, projected after this task 200.0. Prompt: a rooftop access housing: a small brick hut with a metal door, single object, isolated, centred, no background, no floor, no people, no text, no lettering, no logos, stylized hand-painted, clean readable shapes, dark aged materials, game asset. Full receipt: `devlog/tripo-generations.jsonl`.

- **10:00-11:10 local, Nov 13. Text to motion with Kimodo (UE 5.9's new plugin), first clip: the judge's gavel strike.**
  The human asked for it after the 5.9 audit. Kimodo is NVIDIA's motion model, shipped in 5.9 as an Experimental
  plugin; it runs on this PC's 4090, free and unlimited (Meshy charges 3-10 credits a clip). Its text encoder is
  built on Meta's Llama 3 8B Instruct, a gated model: the human requested access and logged in with his own
  Hugging Face token (it never passed through Claude). Tools used: Kimodo (NVIDIA Open Model License), Meta Llama 3
  (as Kimodo's text encoder, not shipped).
  **How it runs here.** The editor drives Kimodo through Sequencer; `AsCharged/Scripts/kimodo_gen.py` calls its
  generator directly in the Python environment the editor builds for the plugin (the engine prepared the requirement
  list but installed nothing; the same install was run by hand, plus two small wheels missing from this engine
  build) and writes a BVH for the path the character session already uses (BVH to GLB in Blender, import,
  `retarget.py`). About 90 s per run of three to six variations, model load included.
  **Picking by measurement.** `kimodo_score.py` scores each variation: the hand's fastest fall (the blow), the torso's
  worst tilt, the hips' drop, the feet's slide. Four prompts, 16 variations: only the first prompt's first sample
  struck (4.0 m/s); the rest lowered the hand at 1-2 m/s, and prompts asking for "upright", "feet planted" or "holds
  still" damped the blow away; a stronger text weight did not speed it up.
  **Three faults on the way into the judge, all in our conversion, each found by measuring bones:** the BVH in metres
  where the path reads centimetres; the hips' rest height left on the floor, so the retargeter scaled root motion by
  about 100 and threw the judge 100 m into the air; and Kimodo's rest pose, which is not a standing figure (its bone
  offsets point every which way), so the judge's legs came out twisted and staggered. The clip is now re-expressed
  with its own first frame as the rest pose. Two chains also needed naming by hand (spine to Chest, the neck).

  ![The judge's gavel strike, generated by Kimodo and retargeted (side and front)](devlog/img/2026-11-13-kimodo-gavel-strike.png)

  **Where it stands.** The blow has weight: up in front, overhead, down, a recovery, still. It is too big for a judge:
  at the low point he bends about 45 degrees over. Not yet: the gavel in the hand (grip and finger curl), the root bone
  (the retargeter put it at hip height; the game wants it on the floor), cloth on his coat with it, a person's look.

### 2026-11-13 (day 2), afternoon: Codex's Tripo models into the court (environment session)

**What the human asked.** Put the 40 new environment models (Tripo, made by Codex) into the sets in film order,
court first, one set finished and shown before the next.

**What the AI did.**
- **Looked before fitting.** Every court candidate rendered flat from its four sides and from above
  (`Handoff/props/scripts/views_sheet.py`), to read which way it faces. Found: the bench front was made facing +X
  (turned to the dock), the window came out standing 11 degrees askew in plan, the clerk's desk has its writer's
  side at +X.
- **Fitter.** `fit_generated.py` learned `--square` (turn the footprint to its smallest rectangle) and `--keep-above`
  (keep only the top slice of a model). `fit_tripo.py` holds every piece's size, turn and note and writes
  `manifest_generated_tripo_court.json`; the models keep their full 15-19k triangles. `import_assets.py --pieces`
  imports only the named ones.
- **Placed (each with its box fallback kept):** the bench as three panelled sections (one model stretched to 470 cm
  would have tripled its panels) with the green-leather top of `judge_bench_top` cut off as a 4 cm slab, one wide
  piece in the middle so the menu sees no seam; the top stays at 240.3. Two green-shaded brass lamps, case files,
  an inkwell and a stamp on the bench, clear of the papers, the sound block and the judge's resting hand. Three
  short pews to each gallery row, two lengths of balusters to each side of the bar, ten arched stone windows,
  double doors behind the gallery, three brass pendants, two clerks' writing desks.
- **Left out, on purpose:** `gavel` and `sound_block` (both are a gavel on a block; a second gavel on the bench
  fights the one the judge holds); `accused_dock` (a canopy and a planked lid over the man in it; the Rodin dock
  stays); `judge_bench_top` used only as its top slice.
- **Seen in lit frames** from the game's cameras (`lookbook.py`, now with `menu` and `court_wide_cut`) and from
  anywhere in the room (`AsCharged/Scripts/look_from.py`: the beat's camera moved in the play world only).

![The court's own shots with the new pieces](devlog/look/court_tripo_1.png)
![The rest of the room](devlog/look/court_tripo_room.png)
![The menu with one wide top](devlog/look/court_tripo_2.png)

**Open.** The green top's studs at its corners and sides can read as a billiard table's pockets from the menu's
camera. The clerks' desks stand in the dark (no light reaches them; no shot shows them). Size: the 13 new meshes are
48 MB in the editor's files; the zip's real figure comes with the next package. A person has not looked yet.

### 2026-11-13 (day 2), afternoon: the kitchen in Tripo models (environment session)

**What the human said** after the court's pictures: "fix the kitchen and start a parallel session for the court, not a
fan of the green". The bench top went to its own session (wood and a leather pad, what a real bench has); this one
did the kitchen. The two share the editor through a lock file, `Handoff/editor.lock` (who holds it, since when).

**What the AI did.**
- Rendered the six kitchen models from every side before fitting. The table was made long along Y (turned 90), the
  range and cupboards face +X as made (turned to face out from the +Y wall), the dresser faces +X (stands against
  the -X wall as it is).
- **The cupboard run.** At its true height the model is 2.1 m long; the wall wants 4.2 m. Stretching it doubles every
  door, two copies give two sinks. So the fitter learned `--keep-span` (keep a span of the model along one axis), and
  the run is the model twice: once whole (sink at the -X end, 2.5 m) and once with the sink cut off (1.75 m), at one
  scale so both worktops stand at 92 cm.
- Placed with fallbacks to the Rodin pieces of Nov 12 and then to boxes: table, three spindle chairs, the cream and
  black range, the cupboard run, the dark enamel pendant over the table, and a dresser with plates on show in place
  of the low sideboard (its vase, bowl and the picture above it go when the dresser stands).
- **Found by looking:** the old glow pane over the oven window read on the new range as a flat white card. Removed; the
  range keeps its dark glass and the stove's warm light.

![The kitchen from five places](devlog/look/kitchen_tripo_1.png)
![The kitchen as the player first sees it](devlog/look/kitchen_tripo_home.png)

**Open.** Still primitives in the kitchen: the plates and the pot on the table, the jars on the shelf, the coat and
scarf on the hooks, the clock. No model was made for them. Size: the seven new meshes are 25 MB in the editor's
files (the court's were 48 MB); the zip's figure comes with the next package. A person has not looked yet.


### 2026-11-13 (day 2), 11:45 local: the judge's bench top in oak and leather (court-bench-top session)

**What the human asked.** "not a fan of the green no. A woody texture makes more sense?? or a mat? Whatever's
supposed to be there in real life." From the menu camera the green slab's round studs also read as a billiard
table's pockets.

**What the AI did.** Replaced the two green-leather slabs (`SM_CourtBenchTop`, `SM_CourtBenchTopWide`) with what a
judge's bench top really is: polished dark oak boards (16-21 cm, grain along the bench, hairline joints, a few ray
flecks, roughness about 0.3), and on the middle slab a leather desk pad: oxblood leather in a 3 cm dark-brown leather
frame with a stitch line, 132 x 50 cm, 2.5 mm proud of the oak. The pad is wider than the 60 x 45 asked for so it
lies under all three papers (they span 118 cm). No generation and no credits: the textures (colour, roughness,
normal) are drawn with numpy and the meshes built in Blender 5.1 headless by
`Handoff/props/scripts/make_bench_top.py`. Its manifest `manifest_generated_tripo_court_benchtop.json` sorts after
the Tripo court manifest, so a full `import_assets.py --only furniture` still ends with the oak slabs.
`make_sets.py` and `fit_tripo.py` are unchanged: same asset names and origin, the oak surface still at 240.3, the
papers (underside 240.65) lie on the pad. First texture try looked like a contour map (rings too close, arches too
tight, moiré at the ends); second try widened the rings and flattened the arches.

![The menu on oak and leather; the court's wide shot](devlog/look/court_benchtop.png)

**Open.** A person has not looked yet. The near edge's grain is fairly strong at the menu's distance.

### 2026-11-13 (day 2), afternoon: the kitchen's small things, modelled by script (environment session)

**What the human said** to the kitchen pictures: "Fix kitchen first": the things still drawn as boxes and cylinders.
Codex made no models for them, so they are modelled by script in Blender 5.1
(`Handoff/props/scripts/make_kitchen_smalls.py`, renamed `make_house_smalls.py` with the bedroom; no generator, no credits):
- turned from profiles: three dinner plates (cream glaze, blue band), a cast-iron pot with lid, brass knob and loop
  handles ("Sit, it is still warm"), a stoneware crock with a cork stopper and a painted tin with a brass lid, which
  stand on the shelf at three heights (`prop(..., scale=)` is new in `make_sets.py`);
- a wall clock: wooden rim, cream face, twelve marks, two hands;
- a hook rail with three brass pegs, his coat and her red scarf **hung by cloth simulation** against the wall and
  frozen. Problem and fix: the coat first hung as a flat board. A perfectly flat sheet hanging in its own plane never
  buckles; its in-plane stiffness holds the corners up. Small ripples out of the plane (as real cloth has) and a softer
  shear let gravity fold it.

![The table, the shelf, the wide view](devlog/look/kitchen_smalls.png)
![As the player first sees it](devlog/look/kitchen_smalls_home.png)

The court's bench top went to its own session meanwhile (oak and a leather desk pad, commit 2ed1545). The two
sessions took turns at the editor through `Handoff/editor.lock`.
**Open.** A person has not looked yet.


### 2026-11-13 (day 2), 11:25-12:00 local: the gavel in the judge's hand and his coat as cloth (Kimodo session, continued)

The session that made the Kimodo gavel strike stopped mid-task ("Credit balance too low": Claude Code bills purchased
API credit, and the $100 promotional credit covers the API and Agent SDK, not Claude Code). A new session carried on
in the same probes (FxProbe, port 18089; AnimProbe, port 18079), never the game's editor.

**The gavel in his fist.** The human approved the seated strike and asked for the gavel in his hand and the coat fixed.
- The faceless body's gavel curl, laid on the new judge, left his fingers straight: the curl is a set of local bone
  turns, and his finger bones rest at different angles from the old faceless rig's. His skeleton was dumped
  (`AsCharged/Poses/judgev2_skeleton.json`) and his own curl solved with the same solver
  (`grip_curls.py judgev2`). The generator now merges into `grip_curls.json`: run plain, it had silently dropped
  the knife curls added since (caught by comparing the file before and after; restored).
- The wrist is bent 90 degrees about the palm's normal (`compose_grip.py --roll-axis y --roll-hand -90`): the handle
  points forward and the head strikes face-down. Without it he held the gavel upright like a torch.
- The handle sat on top of his curled fingers. The other bodies' grip rule (from the measured fist centre: z x 0.685)
  put it at his fingertips. Measured in hand space, his finger joints form a hook (knuckles z 9.2 cm, middle joints
  3 cm toward the palm at z 11, last joints z 8.8); the grip is now that hook's inside, (-1.2, -2.5, 9.3) cm, a new
  `judgev2` entry in `grips.json`. Close-ups at the strike and the settle show the fingers wrapped over the handle.
  `compose_grip.py --grip-from` takes a donor body's grip axes.

![The gavel in the judge's fist, side and front, 1.67 s and 1.33 s](devlog/img/2026-11-13-judge-gavel-grip.png)

**The coat.** AnimProbe already had the judge's coat skirt as Chaos cloth (character session). Its editor had crashed
and sat at a hidden "Restore Packages" dialog; the human chose to restore the autosaves (his body and the figure
materials among them). The clip was copied across and filmed while the world runs, slowed (`film_cloth.py`, which now
takes `--held`, `--loop`, `--dist`, `--aim`): the coat simulates, falls from his hips behind the seat, and his thighs no
longer show through it. It drops straight to the floor because the probe has no chair or bench.

![The seated strike with the coat as cloth, 12 frames over one swing](devlog/img/2026-11-13-judge-gavel-cloth.png)

Film: `Handoff/anim/films/JudgeV2_GavelSeated_Cloth.mp4` (real speed). `clip_film.py` gained `--held` and `--centre`
(close-ups) and waits out the editor's slow tasks.

**Open.** In the game the new judge is the faceless body (`ACFighter.cpp`), so he holds the gavel with the faceless
grip and the faceless curl clip: if those were not rebuilt for his skeleton, his in-game hand has the same open-finger
fault. The clip itself (`A_GavelSeated`, Kimodo) is not in the game yet. A person has not seen the film.

### 2026-11-13 (day 2), afternoon: the bedroom in Tripo models, and curtains by cloth simulation (environment session)

**What the AI did.**
- Rendered the bedroom's seven models from every side and fitted each so its front faces the way the Nov 12 piece it
  replaces faced; the placements in `make_sets.py` stand, each now trying the Tripo piece, then the Rodin one, then
  boxes. The iron bed (pillows were at -X as made: turned), the wardrobe with its mirror door, a nightstand with its
  lamp in one piece, the chest of drawers, the three-panel screen, two red leather armchairs, and **two** narrow
  bookcases where one wide one stood (one stretched to 1.6 m would have doubled every shelf). The bedroom chair is the
  kitchen's spindle chair. The trunk and the low table keep their Nov 12 models (none made for them). The exhibit room
  (settings previews) still uses the Nov 12 Bookcase, Armchair and Trunk, untouched.
- **Found by looking:** the Nov 12 curtains read as a picket fence against the moonlit window. Remade by script: two
  dark panels gathered on a wooden rod, hung by cloth simulation (the coat's method), pleats uneven as a hand
  gathers them (even ones read as stripes). The dresser's jar is the kitchen's crock, smaller.

![The bedroom from five places](devlog/look/bedroom_tripo_1.png)
![The game's two bedroom shots](devlog/look/bedroom_tripo_shots.png)
![The fragment shot with the new curtains](devlog/look/bedroom_tripo_frag.png)

**Open.** The window itself is still a flat pane with a cross of bars; the chest of drawers came with a grey panel let
into its top (a mirror laid flat, from "a small mirror on top"), dark in the game's light. A person has not looked yet.


**12:10, the human on the close-ups: "the fingers look crazy".** He was right: posekit's curl assumes the mannequin's
finger axes and bent this rig's joints partly sideways into knots. `Handoff/held/scripts/hinge_curl.py` replaces it
for the judge: every finger joint turns about the hand's own across-the-knuckles axis (55, 75, 45 degrees), so a
finger can only fold toward the palm; the thumb about its own hinge (35, 50, 40). The grip moved into the new finger
loop, (-1.3, -2.8, 9.4) cm. `hand_closeups.py` photographs one hand from the back, the palm and the fingertips with the
other forearm hidden (the open left hand behind it had made the side views unreadable). From the fingertips it reads
as a fist round the handle; from the palm the thumb may still stand off at the strike, and the glove's ball-shaped
fingertips are in the model itself. The coat film above was shot with the earlier curl.

![The judge's right hand on the gavel, hinge curl: back, palm, fingertips at 1.33 and 1.67 s](devlog/img/2026-11-13-judge-gavel-hinge.png)

**Bedroom, second pass ("Fix bedroom first").** The two weak things left are remade by script in Blender
(`make_house_smalls.py`, no generator): a painted sash window, six panes over six, with sill and apron and no glass,
standing on the wall over the set's night-glow pane, so the night shows through its panes; and a linen runner laid
by cloth simulation on the chest of drawers, over the grey mirror-panel its top came with.

![The window and the dresser](devlog/look/bedroom_fix.png)
![The fragment shot with the sash window](devlog/look/bedroom_fix_frag.png)

**Bedroom, third pass ("More bedroom fixes").** A survey from six places found the door a flat black slab, a bare
plank floating by the window, and the rugs (bedroom and kitchen) a plain red sheet that fills much of the duel's
frame. Now: a four-panel door in a painted architrave with a brass knob (script, like the sash window); the plank
gone; both rugs a worn red wool rug with borders, corner pieces and a medallion, the pattern drawn by
`Handoff/props/scripts/make_rug_texture.py` (Pillow and numpy), on a 1 cm pile with fringed ends.
**Problem and fix:** the door stayed pale after it was made darker. Re-importing a GLB keeps the material instances
the first import made (their colour factors do not follow the file); the colour was set on the material directly.

![The door and the rug](devlog/look/bedroom_fix2.png)
![The kitchen and the duel with the new rugs](devlog/look/bedroom_fix2_shots.png)

### 2026-11-13 (day 2), afternoon: the roof (environment session)

**What the AI did.**
- Three Tripo models for the roof, looked at from every side first. The chimney stack (one clay pot on a brick
  column, made 11 degrees askew in plan: squared) is the chimney and, turned and scaled, the two stacks the pistol
  duel hides behind. The riveted water tank on its legs. The stair hut, which was made with a door 1.2 m tall at the old
  hut's size: it now stands 4.2 m so its door is 1.9 m, pressed to 3 by 2 m so it keeps out of the arena; a vent moved
  out of its new footprint. Its own door is closed, so the doorway is drawn over it, lit by the bulb above, with the
  door leaf standing open as before.
- Modelled by script (`make_house_smalls.py`; Codex had none): the air unit, the biggest thing in the brother's shot
  and a bare box till now (a galvanised cabinet on skids, louvred sides, two fans with grilles on top), and two cowled
  vents.

![The roof in the game's two shots](devlog/look/roof_tripo_shots.png)
![The air unit and the hut](devlog/look/roof_tripo_2.png)

**Open.** The parapets and the far city are still plain blocks (lit windows on black); the mast is bars. The doorway
is a lit flat, not a stair. A person has not looked yet.


**12:20, the human: the gavel grip is "good enough at a distance" (close-ups may still need more); the left hand's
fingers were "absolutely crazy"; give it a paper he reads from; the coat does not matter, he is only ever seen from
the chest up behind the desk.** So the coat cloth stops here.
- **The page** is modelled by script (`Handoff/held/scripts/make_paper.py`, no generator): an A5 sheet 0.4 mm thick
  with a slight bow, typed in Courier Prime (OFL, already shipped) with PIL. The words are the script's indictment,
  count by count (SCRIPT.md, second draft); my first draft of the page invented charges and was replaced before use.
- **The left hand** holds it in a light pinch from the same hinge curl (fingers 20/30/20 degrees, thumb 20/15/10):
  the page passes between the thumb pad and the fingers. His forearm is rolled 70 degrees so the page turns up to him
  instead of facing sideways, and the page is turned a quarter in its own plane so the text reads upright. Both were
  chosen by photographing the page from his own head: one roll gave a page edge-on, the other two turns sideways or
  upside text; this one reads "THE INDICTMENT" at the top.
- Clip `A_GavelSeated_Hands` (FxProbe): the Kimodo strike, gavel fist on the right, page pinch on the left. Film:
  `Handoff/anim/films/JudgeV2_GavelSeated_Hands.mp4` and `_50pct.mp4`.

![Gavel and page through the strike, three-quarter and front](devlog/img/2026-11-13-judge-gavel-and-page.png)
![The page from his own eyes](devlog/img/2026-11-13-judge-page-his-eyes.png)

**Open.** The gavel thumb still stands a little off the handle from the palm side (close-ups). Nothing of this is in
the game yet: the game's judge is the faceless body with the faceless grips, and the lead session owns that code; the
pieces to take are `grips.json` → `judgev2` (r_fist, l_paper), `grip_curls.json` → `judgev2` (Gavel_R, Paper_L),
`Handoff/held/meshes/Paper.glb` and the left forearm roll (70 degrees about the grip's long axis).

**13:00, the judge's hands into the game (the human: "You do it").** In the game the judge is the human's model on the
faceless skeleton; his gavel arm is solved every frame so the head meets the block (`TickBench`), not played from a
clip, so only the hand itself changed:
- `ACFighter::SetBody`: his right grip is his own, (-1.3, -2.8, 9.4) cm. His curls are one-frame clips in
  `/Game/Anim/Judge` (found before the faceless donor's): `A_Grip_Gavel_R` (the hinge fist) and `A_Grip_Paper_L`
  (the pinch), written by `Handoff/held/scripts/install_judge_hands.py`, which also imports the page as
  `/Game/Props/Held/Paper/.../SM_HeldPaper` (now in `import_assets.py`'s held list).
- A new held thing, `EACHeld::Paper`, with its own left grip (the page's corner between thumb and fingers). The
  director hands the court judge the page in `TickBench` (the level script, which has another session's edits in
  progress, is untouched), and places the page itself: its foot a hand's width over the bench, left of his middle,
  leaning back so its face turns up to him. `AACFighter::RestLeftThing` solves the hand from it (the grip inverted,
  the arm by the two-bone solver, the wrist turned).
- `AsCharged/Scripts/judge_hands.py` plays the court and photographs both hands from outside, over his shoulder and in
  front, at rest and during `ac.Strike`. Over his shoulder the indictment reads level; the fist stays on the handle
  through the raise. Offscreen stills: shape and placement, not the look.

![The judge's hands in play: right and left, outside, over his shoulder, in front; at rest and 0.3 s into a strike](devlog/img/2026-11-13-judge-hands-in-game.png)
![Over his shoulder: the indictment, and the gavel raised](devlog/img/2026-11-13-judge-hands-over-shoulder.png)

**Open.** Not packaged yet. The human has not seen it in play. The dream judge (another set) still holds only the gavel.

**Roof, second pass ("Fix roof first").** Made by script, no generator: brick parapets under a stone coping (the
brick drawn by `Handoff/props/scripts/make_brick_texture.py`, laid at true size: 21 x 6.5 cm bricks, the texture
tiling every 88 x 60 cm), tagged like the walls so the game still lifts one out of a camera's way (`cut_away()` in
`make_sets.py`); and a lattice mast (three tapering legs, zigzag bracing, two arms) under the red beacon. The stair
hut keeps its own metal door, shut, under its bulb: the doorway drawn over it read as a flat lit panel.
Problem: the first rebuild was refused while the editor ran a slow task (another session's import); run again after.

![The roof's two shots](devlog/look/roof_fix_shots.png)
![Parapet and mast](devlog/look/roof_fix.png)


### 2026-11-13 (day 2), 12:45 local: the human plays the court and the house (editor build, standalone window)

His notes, in his words: "the improvements are all definitely there"; the judge's head nods "look natural and fun".
Against: (1) "I am missing a whole plethora of SFX, a lot of things happen with zero sfx"; (2) dialogue and grunts for
everyone, if voicing is cheap; (3) "the gavel's striking pad is obnoxiously huge and the gavel still has no sfx";
(4) the cut from kitchen to bedroom is abrupt: he should walk upstairs and open the door himself; (5) "our combat is
dogshit"; (6) "some of his hands still look insane". No marks were taken.

What happened to each: (2) is a parallel session, "Voice the dialogue, grunts and breaths" (cost estimated first,
then voiced). (1), (4) and (5) are proposed as sessions of their own (sound effects; the walk upstairs; combat, which
starts by asking him what felt worst). (3) and (6) are done here:
- **The sound block** is now a palm across and a finger thick (11 by 3 cm; it was 17 by 5), in `TickBench`.
- **The gavel's sound** plays when the head meets the block, on every strike, not only on the story's own cues. The
  sound itself was fine (-22.7 LUFS, peak -0.9 dBFS): it was simply not played for strikes off those cues. The cue
  and the landing share one sound (whichever comes second within 0.35 s is not played again).
- **His empty hands.** The clips he plays were made for another body and leave an empty hand splayed and crooked: the
  dream judge's left hand showed it (photographed with `judge_hands.py --tag DreamJudge --beat 22`). An empty hand
  of the judge now takes a relaxed hinge curl, `A_Grip_Rest_L/R` (fingers 18/28/18 degrees).
- A Live Coding patch crashed the editor as play began (an engine type check, the fault CLAUDE.md warns of); a full
  rebuild and restart cured it. Prefer `tools/editor.ps1 -Action restart` for any change you will play.

![The court judge's hands at beat 9 (top) and the dream judge's at beat 22 (bottom), before the rest curl](devlog/img/2026-11-13-judge-hands-court-and-dream.png)
- After the rest curl (built properly, no live patch), the dream judge's empty left hand is an open hand with the
  fingers gently bent instead of a crooked claw (top: before; bottom: after):

![The dream judge's hands before and after the rest curl](devlog/img/2026-11-13-dream-judge-rest-hand.png)

A second editor of the game (opened 12:52 from a script; no session and not the human claimed it) held the code
library and blocked the rebuild; it was asked to close normally (so it could prompt to save) and closed at once.


### 2026-11-13 (day 2), afternoon: every action gets a sound (SFX session)

The human, after his 12:45 play: "I am missing a whole plethora of SFX, a lot of things happen with zero sfx." The
inventory came first, read from every beat's code in `ACDirector::TickBeat` and every `UACSoundBank::Play` call site
(the editor was held by another session, so it was not played by ear; `listen.py` measures the result afterwards).
Speech and grunts are the voice session's; the guard, the body fall and the missed shot's thud were added by a parallel
session the same hour and are only listed here. Ticked = a sound now plays there in the game.

What already sounded: the gavel, the gallery's first murmur, the counts and court lines, his pistol (shot, dry, reload,
casing), her blade (tell, swing, parry, heavy parry), hits, ricochet, whizz, the bullet into cover, the step aside
(step + cloth), his steps and hers (one wooden step for every floor), the brother's door, the slow-down, the slate on a
retake, a kneel in the last charge, the menu (paper, keys, stamp), the room tones and the music.

What happened in silence, and its sound now:
- [ ] **Steps on stone** (court floor, the dream hall, the practice room): every step was a wooden board. New `step_stone`.
- [ ] **Steps on the roof** (wet tar and grit): new `step_roof`.
- [ ] **One wooden step for everyone, every time**: a second take, `step_wood2`, alternated with the first; pitch and
      level spread on every step.
- [ ] **The casing on stone and tar** (the roof): it always bounced on wood. New `casing_stone`.
- [ ] **The hammer cocked**: the court's first fragment used the blade's glint for it; the wife's and the brother's
      endings raise the pistol in silence. New `cock`.
- [ ] **The pistol drawn** ("He raises it", beat 14) played the magazine reload. New `holster` (out of leather).
- [ ] **The knife taken up** at the start of each fight. New `knife_draw`.
- [ ] **The house catching fire** (beat 19, the press that lights it): only the room tone changed. New `ignite`.
- [ ] **The gallery answers**: after the fourth count and after "As charged" the room stayed still. New `gallery_react`.
- [ ] **The judge's page**: he reads from the indictment and no page turned. The menu's `ui_paper`, lower and quieter.
- [ ] **Her knees** in the director's cut (beat 16: she sinks as the shot opens): `kneel`, reused.
- [ ] **After the one shot in the dark** (beats 16 and 18): a body falls, far off, then nothing. `fall`, reused, quiet.
- [ ] **The last charge's kills**: a swing and nothing landed. `hit` on every kill, a pistol shot when the figure caught
      is a gunman, and the cut's swing pitched by kill.
- [ ] **The brother running off the roof** when hurt (he simply vanished): new `flee`, running steps going away.
- [ ] **A chair** when the brother leans back at the kitchen table (beat 10): new `chair`.
- [ ] **The cut from the bedroom to the roof** (two and a half seconds of black after the shot): the roof's wind
      comes up under the black, by fading the roof's room tone in before the picture.

Left to other sessions on purpose: the stairs and the bedroom door (the walk upstairs is being built by the
kitchen-to-bedroom session; `step_wood`/`door` are there for it), the guard and combat feel (combat session), all
speech and grunts (voice session), the gavel (done at 12:45).


### 2026-11-13 (day 2), 12:35-13:10 local: blood, sparks thrown off the blade, fight fixes (effects-code session)

Picked up the top open item, the effects install, while another session held the game's editor, so everything here
is source and scripts compiled for the Shipping target file by file (`Build.bat ... -SingleFile=`), with no editor
run. None of it has been seen or played yet.

- **Blood** (`UACCombatSubsystem::Blood`, `StruckAt`): where a blade lands on her, a bullet finds anyone, or a blow
  finds him; from the chest bone (`spine_03`) on the side the blow came from, thrown the way it travelled. Never on
  a parried or blocked blow. Brief by design (rated for teens): nothing stays on a body or the floor.
- **Sparks** now leave a parry from the attacker toward the defender, tilted up 30 degrees (`ThrownOff`); the new
  `NS_Sparks` is a fan along its forward, and the old call threw every fan straight up.
- **Three silent moments got a sound** (two fal sound effects, $0.0044, one attempt each, both kept): `fall` when a
  body meets the floor (every death, his and theirs; the enemy's 0.55 s into the death clip, an estimate to check by
  eye), `guard` when the knife comes up (its lead-in trimmed by 0.10 s in `gen_sounds.py`'s `TRIM_START`, so the
  click is heard 40 ms after the press, not 140), and the existing wood thud when a bullet misses into the room.
  Checked by measurement only (spectrograms, noise floor -44 and -50 dB); not heard by a person.
- **A code review of the fight** (a subagent read `ACPlayer`, `ACEnemy`, `ACCombatSubsystem`; six findings, each
  checked against the code before acting). Fixed:
  1. A blow could land while the film held him ("He raises it."): her string or his shot kept running into the draw,
     a death there led to a retake that left her dormant, and the third phase could never end. No blow lands now
     unless he is in a fight (`ReceiveAttack` checks his agency).
  2. Shots at her while she knelt (spent) felled her again, kneel sound and all.
  3. The bullet's line began at the camera, 3 m behind him, and could find the low furniture behind his back; it now
     begins where the view's line passes him.
  4. An empty pistol clicked with the knife up started a reload he had not asked for.
  Left for the combat session, with reasons: a press up to 70 ms late counts as a perfect parry (generous, not
  punishing); a blocked string leaves her marked as attacking until her next string (a feel change, wants a play).
  Left for whoever holds `ACDirector.cpp`: DuelThree, entered with the stage kept, never wakes a dormant wife
  (harmless now that no death can happen in the draw); `Sparks` is handed points instead of directions at two places.
- **Prepared, not run:** `nanite_props.py` (Nanite on the dense generated props, report mode by default).
- **Tools used** brought up to date: Meshy as the human's own tool for the cast, NVIDIA Kimodo, Chaos Cloth, and
  Blender's widened job.
- The jam page was read again at 13:00 local: no rule changes since the 12th.

**For the next session in the game's editor:** `make_fx.py`, `import_audio.py`, `save_all.py`, then
`tools/editor.ps1 -Project AsCharged\AsCharged.uproject -Action restart` (a header changed), then `ac.Fx blood`,
`ac.Fx sparks` (beat 0) and a landed blow in the bedroom, at game speed.

### Nov 13, afternoon: combat, what is it (combat session)
Asked the human four questions before building. His answers, in his words: on what felt worst, "everything, the
combat has no identity. We need to figure out what our combat even is. DO we shoot the enemy? Can't really do that I
think, cuz that's an imediate kill... so do we sword fight??? ... WHere is the difficulty. When it's two v one how do
we make it a doable fight if the brother has a gun. None of our combat framework makes any sense at this moment." He
counts three fights (the wife; the brother and the wife; the crowd of the last charge) and asked "Can we do
extravegant melee aniamtions??" He also ticked no agency, hits that don't land, attacks he can't read, laggy
controls. The knife deflect: "Didn't get that far". Enemies: pressing, aggressive. Difficulty: not the issue.
My diagnosis from the code: the fights are call-and-response. She plays a scripted string, he presses on a flash, and
his own shots and cuts mostly stop on her guard; enemies take turns. Proposal written to `AsCharged/COMBAT.md`
("A bullet kills. He is the one man who can cut a bullet out of the air."): aim lines on every gun, blades that
press and circle, a deflect that opens them, left mouse at an open enemy is a takedown, hit-stop and knock-back on
everything that lands. Waiting for his yes before building.


### 2026-11-13 (day 2), 13:10 local: Codex picks up the missing action sounds

The human confirmed the main Claude account had hit its usage limit and asked Codex to continue. Work is split
through `tools/board.py`: `claude-fx` installs the generated FX and imports audio in the editor; `codex` finishes
story/action sound cues in `ACDirector.cpp`. Existing uncommitted Foley, upstairs and voice-session work is preserved.
No generation calls and no credits spent by Codex.

- The already-generated knife draw now plays at the bedroom and roof fight starts; the pistol being raised plays
  its leather draw instead of a magazine reload. Both endings have a hammer cock as he raises the pistol.
- The wife sinking to her knees, the brother leaning back in his chair, his retreat, the house catching fire,
  the judge's paper and the gallery's response to count four and to the plea now have sounds. Retreat is guarded
  so it is heard once, rather than on every frame the brother remains fled.
- In each ending, the offscreen body fall follows the shot by 0.55 s. In the bedroom ending the roof's wind comes
  up during the black at 0.9 s, before the next picture. Threshold crossings play each cue once without adding
  steps or changing the scene's timing.
- Every last-charge strike now has a hit, and an armed gunman fires; the swing's pitch rises a little with the count.
- Fixed the three director spark calls that passed world positions as spray directions (warm-up and settings
  previews). They now pass up, the attack-to-defender direction, or the direction back from the impact.

Validation: the source whitespace check passes; all 19 literal director sound references have source WAV files
(the nine newly used Foley/reaction files are valid mono 48 kHz). All 13 required sound assets are imported.
The editor target rebuilt in 16 s with these changes. `claude-fx` ran the 300 ms hand through beats 11-15:
16 blows met, three taken, zero retakes. Codex also compiled and linked the full Shipping target successfully
(21 build actions, 31.4 s). A recorded final-mix check is still pending: this shell cannot open the editor's
local MCP socket (WinError 10013), and the native UI helper could not start. No game was launched by Codex.
The offline voice audit is complete: all 63 generated dialogue/grunt files were transcribed with the cached local
speech recogniser. No spoken stage directions were flagged; every dialogue line passed the existing word-match
threshold. Full output: `devlog/audio/2026-11-13-codex-voice-audit.txt`. Several grunts contain repeated utterances
(the transcript shows two or three per clip), so those still need a trim/listen before frequent combat use. This
checks existing files; it does not voice or approve a new script.


**Shipping build, restricted-shell route.** The full C++ Shipping target compiled and linked successfully.
`tools/package.ps1` now accepts `-SkipEditorBuild` (use the editor target already built; no host-process query),
`-UbtArgs`, `-CookerArgs`, and `-CookOutputDir`. Its normal defaults are unchanged. This cook uses a separate
`Packaged/AsCharged_Codex_20261113/CookedFiles` directory and `-SkipZenStore`, with an installed-engine pak plus
file DDC cache, because this shell cannot connect to local Zen. It does not change the game's rendering or
runtime settings. It is a separate archive candidate, not a replacement for the usual final-package path.

Build-environment notes read from this installed engine's source: UAT's `uebp_LogFolder`, `uebp_FinalLogFolder`
and `uebp_EngineSavedFolder` can keep all build logs inside the output folder. In 5.9 `-NoUBA` still constructs
the UBA executor (it disables detours), so `-UBARootDir`/`UBA_ROOT` must point to a writable workspace cache too.
The original cook directory and the human's saved settings/shader cache are preserved. No full self-play and
no packaged game launch: the user's Nov 13 01:40 instruction in `minimal-testing-and-codex-generation.md` says
not to self-play again today and to ask before a packaged run. Cook/archive validation only.


**Outcome at 13:47 local:** the isolated cook finished successfully (1,312 packages; zero errors, two warnings).
All 13 sound assets needed by the new cues and all four FX systems are present in the cooked output. Staging
then stopped on a protected engine-install path:
`C:/Program Files/Epic Games/UE_5.9/Engine/Intermediate/Build/BuildCookRun/StagedBuild_AsCharged.ini`.
The installed `CopyBuildToStagingDirectory.Automation.cs` creates that marker under `SC.EngineRoot` unconditionally
(lines 1890 onward); no output-folder option for that particular file was found. No engine files or permissions
were modified. No zip was produced, so this is a compiled-and-cooked candidate, not a runnable package.

Cooked candidate: `Packaged/AsCharged_Codex_20261113/CookedFiles/AsCharged/Content`.
Build/cook/staging record: `Packaged/AsCharged_Codex_20261113/UATLogs-1339/Log.txt`.
Codex's source changes remain uncommitted: this session has read-only access to `.git`; inherited uncommitted
Claude work has not been staged or committed. Incremental own-change snapshots are in `Handoff/board/read`
(ignored), to distinguish this work from the inherited pending changes.


### 2026-11-13 (day 2), 14:10-14:55 local: a review of the whole project (review session)

**What the human asked.** A session whose only job is quality across everything: "Is some coding session going about
a task a wholly wrong way? Something very obviously wrong somewhere but nothing's addressing it?" And: "question
everything, including my own words as well ... things like the Claude.md and other instructions for the agent itself
were flawed ... You are supposed to optimise them for the other agents."

**What the AI did.** Read the plan, script, storyboard, the combat and house proposals, the day's log, the board,
the fight, enemy and director code, the level script, about twenty of the game's own frames and one film. It drove
nothing and changed no game code. Six parallel audits were started; four were cut off by the account's usage limit
and replaced by a narrower reading by the session itself. Full text: `REVIEW.md`.

**What it found, shortest form.**
- The cast's bright rim and outline, the look that makes the dark figures a style, exists only in the probe's test
  films. The install notes say "The game has its own look; check them under it", and nobody did.
- The game still shows the first-draft words the human rejected on Nov 12 ("That is the cut the court was shown.").
  The second draft is written and partly voiced, and not wired in.
- The fights are slow by their own numbers (walk 170 cm/s, 0.55 s between shots of 1 damage against 16 health) and
  seen from a camera 3.35 m back and 1.05 m to the side in rooms 3 m high: the likely cause of "cramped".
- The last charge is one button pressed 37 times (the count runs ahead of the hand), with the sword that was thrown
  out. (Corrected at 14:39: this line first said 114 presses; the reviewer had read the kill count as the press
  count. The fight audit that finished later caught it.)
- From that audit of the fight code (a sub-agent read every line; nothing was run): a tapped parry fails where a
  held one works (the knife drops after 0.12 s; the test hand taps for 0.30 s and never saw it); left mouse is
  silently dead with the knife up and inside 0.55 s; what ends each fight is hidden; no camera shake exists.
- Nothing since the new cast went in (01:35) has been packaged or run outside the editor. "No more self-plays
  today" had been read as "no packaged launch today".
- 250 changed and 306 new files were uncommitted, from sessions that stopped at the usage limit.
- Ten sessions in parallel had each widened a lane; no one owned a finished minute or a build.

**What it changed.** `CLAUDE.md` rewritten as a short rulebook (339 lines to about 150: how we work, usage as a
budget, lanes, the STOP rules); every engine and tool fact moved word for word to `docs/FACTS.md`; `NOW.md` added as
the one page that says what is being built, by whom, in what order, what is cut and what waits for the human;
`AGENTS.md` rewritten for Codex with what its sandbox cannot do.

**Waiting for the human.** Six decisions in `NOW.md` (the fights, the house, the last charge, the street, packaged
runs, the script). Not tested by this session: anything. It did not play the game or hear it.

**The human's answers, 14:45.** The fights: his own brief for the combat session, waiting for usage. The house:
"I wanna open the door, go up the stairs into a room", and he asked whether a found 3D house model tweaked in
Blender would be cheaper; the answer he got: no (a sourced asset is unscored, needs a licence and has no interior
that fits), the shell is built by script in Blender as a side job. The last charge, the street, the script: yes.
On packaged runs he asked why they matter when they block work for minutes; agreed as one package and one
unattended run at the end of each day. On order of work: "I'll leave the scoring to you." He also asked whether
one working session at a time would be better than several, "because of the whole editor lock business". The
account's usage card at 14:46 said the five-hour window was 93% used, and this review with its sub-agents was a
large part of that. The rule now: one session drives the editor; at most one more, away from the editor, when
the window has room; a new job gets a fresh session. (Time stamps in this entry were first written from memory
and ran about an hour ahead; they are corrected to the clock.)

### 2026-11-13 (day 2), 15:10-15:45 local: step 0, A0 and A1 (claude-main, the driver)
- **Step 0.** Codex's stopped integration pass builds clean (editor target); its one native test is kept. The stopped
  sessions' uncommitted work committed by the lead, one commit per session: Codex (c6a5a35), environment (66c14c1),
  effects frames (6b37349), combat and Kimodo files (eb23df7), review and dev log (9c64309). Codex's editor lock broken.
  Not pushed (waits for the human).
- **A0, the hands** (618f8b6, `ACPlayer.cpp`, `ACHUD.cpp`): a tapped right mouse keeps the knife up for the whole parry
  window (it used to drop 0.12 s after release); a pistol press made while he is busy is kept 0.6 s and obeyed, and he
  may fire with the knife up; the bullet now flies from the muzzle to the point the camera aims at (two traces); a
  crosshair of a dot and four ticks on a dark edge replaces the faint 5 px dot.
- **A1, feel** (331f75e): `ac.Speed` (multiplier), `ac.Accel`, `ac.Brake`, `ac.TurnRate`, `ac.CamArm`, `ac.CamSide`,
  `ac.CamLift`, `ac.Lens`, `ac.CamLag`, read every frame; a camera kick (`ac.Kick`, 0 turns it off) on landed blows,
  shots, parries and hits taken; hit-stop when his own bullet lands. Vertical sync: `r.VSync 0`.
- **Tested:** builds; a 4 s look at the first duel (`tools/strip.py`, ac.AutoPlay) runs with parries and sparks.
  **Not played by a person.** Gate 1 is his. Cost: Claude usage only, no paid calls.

### 2026-11-13 (day 2), 15:45-16:10 local: the human plays, the driver tweaks (claude-main)
The human played the current build in its own window (`tools/play.cmd`, new: no editor for him) and talked; each
round was fixed, rebuilt and reopened for him.
- **Vanishing on a hit** (twice reported). Not the camera: a log of his body during a hit showed it in place and
  drawn. The cause was the `Hit_Heavy` clip, whose root is turned -90 like the Y-up library clips; blended over his
  other clips it laid him out of sight for half a second. Player and enemies now take `Hit_Front` (filmed: he stays
  in frame through the blow). The camera-hiding rule was tightened on the way (never while reeling; under 60 cm only).
- **Feel**: defaults now `ac.Speed 1.15`, `ac.Accel 1900`, `ac.Brake 2400`, `ac.TurnRate 600` (he: "slow and sluggish").
- **Sound**: 16 combat sounds generated (fal, ElevenLabs SFX, about $0.03): three parry takes (asked twice: the first
  set was a thin click; the second prompt edit failed silently once and repeated the old wording, about $0.006
  wasted), heavy parry, knife swing x2, cut x3, bullet hit x2, hit taken x2 (first wording refused by the content
  checker). The sound bank picks among takes at random. Mix: effects +5 dB, music and room tone -4 dB; the start
  stamp at full level; the fire scene now has the fire's sound (it had the roof's wind); the kitchen's hissing room
  tone replaced by the clean made one.
- **Sparks** at his knife, where the blades meet. **Blood stains** on the floor (`M_FXBloodStain`, a decal that fades
  within 3 s: teen rating). He: "Blood on ground is great."
- **Practice room = combat sandbox** (his yes): the partner starts 3.5 m in front of him; keys 1 knife, 2 pistol,
  3 sword, T a new take (no take counted, no help earned).
- Tested: builds; frames of a hit, of the practice room. His ears and hands decide the rest.

### 2026-11-13 (day 2), 16:10-16:30 local: his third round (claude-main)
- **The real cause of the vanishing bodies**, found by measuring bones mid-shot (head 29 cm above the hips' anchor:
  the body folded flat). Two families of clips: 39 of his keep "stand up" in a root turned -90 (the library and
  Y-up imports), 14 keep the root at rest (the upright imports). Each plays well alone; a pose of one blended with
  one of the other folds the body at the hips: the hit (Hit_Heavy) and the pistol shot (upper body) for him and the
  brother. Fixed once for every body and clip in `ACAnim.cpp` Sample(): the root's turn moves onto its children as
  each clip is read. Measured after: head 150 cm up mid-shot; filmed walking and fighting upright.
- **N** skips to the next part of the film. **The line of fire**: a red line from a gunman's muzzle to him, faint as
  the aim begins and solid in its last fifth (NOW A2, first half). No sword in the kitchen or the brother's fragment
  (decision 3). Footsteps about 7 dB up; walk to run eased over about half a second. Parry played at 1.8 with wider
  pitch; the heavy parry (most parries are "heavy": last of a string or perfect) now has three takes too.
- **Voices**, his question: every line is ElevenLabs speech v4 on a stock voice, with a stability per role (the
  court 0.7: steady; the family 0.45; grunts 0.3) and an audio tag on a few lines only. High stability flattens
  emotion. A test of Vee's "Don't be here when they come" at 0.25 and 0.15 with a direction tag:
  `devlog/audio/voicetest/` (about $0.01). His ear decides before any line is remade.
- About 16:30: he chose take 3 ("3 is great, I like it alot"; then "this is incredible"). The family's 22 spoken lines
  (kitchen, bedroom fights, Vee and Axon down, the roof, Clyde's "Play the whole night first") remade at stability
  0.15, each with a direction written from its moment in the story; the first takes kept as `<line>_v1_flat`. The
  court and the clerk keep their steady voice; the street's nine thoughts wait with the street. Cost about $0.11
  (ElevenLabs speech v4 via fal, $0.08 per 1000 characters).

### 2026-11-13 (day 2), 16:30-16:50 local: the sound was broken, not badly mixed (claude-main)
He: "I am positive something is horribly wrong in how you are doing audio". He was right.
- **Measured from the speakers** (WASAPI loopback of the running game: the editor's own recorder gives silence in
  this build). Two faults. (1) The settings' sound fader "Blades and blows" had the id `effects`, the same as the
  picture's effects quality (0 to 3); the lookup found the picture's first, so from the title menu on every blow,
  step, shot, stamp and gavel played at 3 in 100 (-30 dB). Renamed `sfx`. Test runs that skipped the title never
  applied the settings, which is why earlier checks missed it. (2) The whole game peaked at -13 dBFS, about 10 dB
  under the arithmetic, with 12 dB of headroom unused: master gain raised 8 dB (measured after: peak -4.5 dBFS, no
  clipped sample). The day's earlier effect boosts were taken back to near level.
- **23 grunts generated earlier and never played** are now wired: efforts on attacks, hurts on hits, the guard
  breaking, his dodge and his fall (`AACFighter::Grunt`).
- Sparks vary on every clash (direction, size, speed); his parry answer varies (a heavy or last blow drives the
  guard back; others caught at a different point of the deflect).
- `tools/play.cmd` starts fullscreen: switching to fullscreen inside the game crashed it (a stack of window
  messages in Core; logged for the fix list: a judge could press it too).

### 2026-11-13 (day 2), 16:50-17:30 local: the second draft goes in, voiced (claude-main; NOW C3, first half)
He: "lets get the full voicing suite in... I am very excited!"
- Every line the film speaks is now SCRIPT.md draft two, and every one has its recording: one table in
  `UACSoundBank::VoiceFor` pairs words with clips, so whoever shows a line (the director, Vee or Axon mid-fight) it
  speaks itself, once. A scene waits for a line to finish before its next step (`After` holds while a voice plays);
  fight lines stay on screen as long as they are spoken. The court opens on the full draft (cleared, where were we,
  the clerk, stand, remain standing), the counts are read in full under a "COUNT ONE / MURDER" label, the plea is
  deferred in his own words ("Play the whole night first. Nothing cut.") and entered in the record; the kitchen has
  its seven lines; the bedroom, Vee's last words and the roof are draft two. The record's three lines (the fire, the
  nine days) are read into the court by the clerk: three new lines, about $0.01.
- Long subtitles break onto two lines. The gallery murmur is a bed that drops away under the judge's first words.
- Footsteps come from his feet (the ball of a foot coming down, thresholds from measured heights: 4 cm planted,
  up to 17 lifted) instead of a key count that did not match the clip. Grunts: lower chances and never two within
  1.5 s.
- Tested: builds; the court filmed to count three. Not tested: the whole film through with voices (the editor's play
  in the background is silent in this build), footsteps at full frame rate (the editor runs at 11 fps behind).

### 2026-11-13 (day 2), 17:30-18:00 local: his fourth round (claude-main)
- Gavel cuts land on the blow (two frames after it, both on the gavel's clock); they waited 0.38 s on the game's
  clock while the sound kept real time. The court opening cuts from the gavel to the judge when he turns to the clerk.
- Footsteps for every fighter come from their feet, fired as the foot drops through heel height (Vee and Axon were
  still on the key count); the wooden and roof steps trimmed so the impact is at once (55 ms and 20 ms of lead-in).
- The court's exhibits speak: Vee on her knees, "I meant everything I said. Everything."; Axon at the edge, "Clyde.
  Clyde, wait. I'll tell them you ran. I'll tell them anything you want." (his idea; two lines, about $0.01). The
  press to fire waits for the words.
- Refused: the surnames he proposed for Vee and Clyde are those of two real people (Pluto's namer and its
  discoverer); rule 3 forbids real people, and pinning a murder on them would read as disparagement. Invented names
  proposed instead.

### 2026-11-13 (day 2), 18:00-19:00 local: his fifth round (claude-main)
- **The vanishing heads and bodies, found at last by measuring.** A log of every fighter's bones for a second after
  each clip showed the spine, neck, head and hand collapsing onto one point 0.4 to 0.7 s into a shot or a blow taken
  (on Axon, the whole body): the clip asked for at exactly its end came back empty, scale zero. `Sample` never reads a
  non-looping clip at its very end now, and any bone that comes back empty stands at rest. Measured after: 133
  samples of the same fight, no collapse. (The root-family change earlier in the day was harmless, not the cure.)
- **Story, his calls:** Axon is Vee's younger brother (her plea when he comes in: "Clyde, no. He's my brother. He's our
  baby."); the court names them Venetia Halloran and Axon Wray, nineteen; the court never sees the night uncut (he does
  not answer the plea; "This is the night, uncut. No one in that court will ever see it."); the kitchen is less
  explicit ("Your office rang. Twice. What did you tell them?" / "They won't like that." / "Let them not like it. I'm
  done, Axon."); Axon's "You taught me this" became "They told me you'd come quietly"; Axon flees with "I'm sorry, Vee"
  and a tip that he ran for the roof; "They all wore the same face" is no longer said; "As charged" re-voiced flat and
  hollow. Ten lines, about $0.05. No line of a fight is said twice in a night (the roof repeated the bedroom's).
- **Play:** a death now offers click (this take again), B (the fight from its first phase), Q (the title); every
  opponent shows a name and a health bar; Axon runs after two hits in the bedroom and falls after three on the roof
  (NOW A5); the ammo count in figures, "RELOADING" and "R reload"; a reload a blow broke into picks up again; Axon's
  entrance glides to the door and back instead of two hard cuts; game sounds pause with the game (PlaySound2D plays
  through a pause unless told it is not a UI sound); the court's music goes on under its exhibits; roof footsteps
  remade and quieter; no foot steps twice within a fifth of a second.
- **His pistol** (Handoff/held/meshes/PistolClyde.glb, made Nov 12, never imported) is in Clyde's hand.
- **Refused:** "DLSS" on screen (rule 3: a third-party trademark; it belongs in the entry form and this log).
- `tools/play.cmd` no longer forces a window mode (it overrode his saved settings); `tools/practice.cmd` opens the
  practice room.
- Tested: builds; bones measured; Axon's entrance, the HUD, the gun close-up filmed. Not tested: the death choice and
  the whole film with sound (only he can).

### 2026-11-13 (day 2), 19:00-19:45 local: his sixth round (claude-main)
- **T-poses on shots and hits** were the previous fix's fault (an empty bone was given its rest pose: a T-pose). The
  log then named the cause under the cause: played from the project, a clip's compressed data is made in the
  background on first use and reads as an empty pose until it is ready (A_Pistol_Fire, A_Hit_Light empty at their first
  frame). Now every clip's data is made as its body loads, an empty read is retried earlier in the clip, and an action
  still empty is left out (the body stays as it was). A packaged build cooks the data and should never meet this.
  Filmed: no T-pose in the Axon fight.
- "As charged": the take said it twice; cut after the first (the one he liked). Skipping with N stops the line being
  spoken. Vee's "He's my brother. He's our baby." waits for Clyde's first bullet to find Axon. Axon's apology is to
  Clyde now ("I'm sorry, Clyde. I'm sorry!", re-voiced). Vee always kneels on the last hit (as a gunman she used to die,
  then kneel in the next scene). The title's stamp stays on the sheet for 2.5 s and play starts 0.6 s after it lands.
  Gunshots have three takes (two new, about $0.005). The paper rustle on each count is gone (it read as random).
  Fight lines from the scene clear 1.2 s after they are said, and a fighter's line moves above the scene's.

### 2026-11-13 (day 2), 19:50-20:30 local: the day's package and unattended run (claude-main, the human away)
- **Shipping package** (`tools/package.ps1 -ZipName Dev_AsCharged`): OK in 1.7 min; zip **843.8 MB** (limit 1 GB:
  156 MB to spare; watch it). The first package since 01:35.
- **Unattended run from a clean folder** (`AsCharged/Scripts/selfplay.ps1`): reached the end card in 262 s, no crash
  report, 44 pictures (`devlog/img/selfplay/2026-11-13-evening-sheet.png`); frame time 6.7 ms mean, none over 16 ms
  (on his streamed virtual display, Sunshine). Every beat shows the second-draft words; no body vanished or T-posed.
- **The fullscreen crash**: switching window modes from the command line (exclusive and borderless) does not crash;
  his crash's log ended on the HDR switch, which every settings apply made, in the same frame as a new window mode.
  HDR is now switched only when its setting changes. Not yet confirmed by the settings screen itself.
- A shot whose aim point lies beside or behind the muzzle (someone at arm's length on the camera's line) now flies
  along the crosshair's own direction from the muzzle, not off at an angle (his "doesn't fire in the direction of the
  crosshair", seen twice). Built; not reproduced, so not proved.

### 2026-11-13 (day 2), 18:20-18:55 by the PC clock: the house as one place, and neon in the night (claude-house, the side session; Blender only)
The human, 18:15: "work in blender to improve our world fidelity, house, street etc ... a prettier, lived in world.
I also want some neon lighting in there. It's a cold winter night, with fog and light breeze, moonlight. Or maybe
it's raining? You are the boss." He was playing the fights with the driver meanwhile.
- **What was wrong** (frames of Nov 13): the rooms were flat-painted boxes: no skirting, no window you could believe
  in, an empty ceiling, one drawn rug. Picture before: `devlog/look/bedroom_fix2.png`, `kitchen_smalls_home.png`.
- **Built** (`Handoff/house/make_house.py`, Blender 5.1 headless, 20 s a build): the hall with a straight stair
  (20 risers, turned balusters, newels, a runner under brass rods, a panelled spandrel), the landing with its
  window, the bedroom and the kitchen at today's inside sizes, all as one house. One mesh per wall run; oak
  panelling, dado and picture rails, cornices, six-over-six sash windows (one left open a hand), six-panel doors,
  heavy curtains on poles with rings and cords, a chimney breast with a slate mantel, grate, clock, candlesticks
  and a mirror that faces the windows, a column radiator, a pendant on a ceiling rose, a hall lantern, coat pegs,
  nine framed pictures hung by cords from the rail and climbing the stair wall. 38 GLBs, 14 MB, about 50,000 faces.
- **Neon**: single-stroke letters of bent tube, made by script (every letter is a path with its corners turned on a
  radius, swept into a tube: no font, so nothing to license). A blade sign HOTEL across the yard, pink in a cyan
  border, placed where the bedroom's west window frames it; PICTURE HOUSE in amber on the roofs (the theme's own
  word: the night is the film the court will cut).
- **The weather call**: the night after rain; no falling rain (it would hide the moon the bedroom and roof are lit
  by, and argue with the fire). Reasons and the engine jobs it means: `Handoff/house/INSTALL.md`.
- **Tools and cost**: fal `z-image/turbo/tiling` and `z-image/turbo`, 19 pictures, about $0.29 (the ledger is
  `devlog/fal-generations.jsonl`, prompts beside each picture in `generated/fal/tex_*` and `pic_*`): three
  wallpapers, floorboards, kitchen tiles, plaster, brick, oak, a carpet, the bedroom rug, six pictures for the
  walls. Two were not used and say so here: `tex_velvet` (it drew folds into the cloth) and `tex_runner` (it drew
  stair shading); the carpet was asked for again once, flat. Levels only were changed on the kept copies
  (`Handoff/house/tex`). Geometry is all script; the furniture in the frames is the game's own Tripo pieces.
- **Looked at**: eleven Blender frames from standing height and three close-ups under a plain lamp
  (`devlog/look/house/house_sheet.jpg`). Found and fixed on the way: the sign hidden behind the pier between the
  windows, panelling running across the landing window, a lantern lighting nothing, a runner that read as plastic.
- **Not tested**: nothing is in the engine; Blender's light is not the game's; no one has walked it. The curtains
  were his worst complaint and have only been judged by me in Blender.
- **The human**: asked for it and set the direction; was sent three frames at 18:40.

![The house, Blender frames](devlog/look/house/house_sheet.jpg)


### 2026-11-13 (day 2), 15:00-15:10 and 19:12-19:30 local: the ideas the review left out (review session)

**The human, on the review:** "most of your review was based on what we are already doing. You know maybe a better
way to do animations, better particle effects, maybe some way to get better timed sfx... maybe some cool transition
technique we could use to give the illusion of seemlessness, maybe a cool loading graphic. WHere's all that stuff."
He was right: it had audited and not invented. His combat brief the same hour: "I like all the ideas in Combat.md
except 3, the crowd doesn't fight, the framing is they had no idea he was coming, they should idle and non hostile,
surprised at his arrival, and we more or less blender through them." And for the worker: work that needs no editor
(Blender, generations) is done in parallel.

**What the AI did.** Wrote `IDEAS.md`: thirty numbered approaches with what each does and costs, around one thread
(the cast is drawn by a line of light, so a tell is the line flaring and death is the line going out). Among them:
ragdoll deaths, blows retimed on a curve, trails on fast edges, the bullet splitting in two, the human performing
moves on his phone for a video-to-motion service, Kimodo in-betweening the poses already solved, sound trimmed to
its transient by measurement, foley from bone speeds, cuts that play the next note of the duel's tune, the
exhibits cut from the victims' own words, a death that rewinds the recording, doorways that swallow the light, a
film leader as the loading graphic. Five were considered and dropped, with reasons. The usage limit stopped the
session at 15:10 with the file written; the lead committed it, but nothing pointed to it for four hours, so no
worker read it. At 19:25 it was wired into `NOW.md` step by step, the brief and the changed last charge recorded,
and `CLAUDE.md` now tells the driver to run off-editor work in parallel itself.

**Found on returning.** The day's zip is 884.7 MB against the 1 GB limit, before the house's 38 pieces go in. The
weight is 4K pictures (Characters 430 MB, Props 347 MB of source; some look imported twice). `NOW.md` step Z.
**A caution given.** Unarmed figures and a man with a pistol reads as a workplace shooting: the last charge stays
abstract (the dream hall, faceless figures, the blade and the light). Nothing here was built or played.

### 2026-11-13 (day 2), 19:00-19:40 by the PC clock: the house kept stylised, and small things in it (claude-house, Blender only)
- **The human, on the first frames**: "Iam afraid we might be going down a bit too much of a realism route, I wanna
  remain stylised ... Otherwise we are gonna have a quality mismatch... because the rest of the game can't keep up
  with this level of beauty. That bedroom looks ridiclously good looking." It arrived minutes after I had added
  normal and roughness maps to the floors, brick and oak: the wrong way. They are out again.
- **Surfaces now**: `Handoff/house/make_tex.py` cuts every tiling picture to 3 to 6 flat tones (softened, no dither,
  pulled toward its average, darkened to the film's palette). No relief. Before and after, close:
  `devlog/look/house/stylised_and_clutter.jpg`. Said plainly: at the film's darkness the change is small; what read
  as real in the frames is Blender's soft light, and the cure for that is the game's own paint material, hard
  light and grade when the driver installs the house (`Handoff/house/INSTALL.md`, "Style").
- **Small things**: seven models, one generation each, all kept: boots, two coats and a hat, an umbrella stand,
  slippers, books with a cup, a wireless, a coal scuttle. Rodin Gen-2.5 text-to-3D, fast tier, through fal
  (`fal-ai/hyper3d/rodin/v2.5/text-to-3d/fast`, $0.10 each): the Rodin CLI's own login had expired, so the 400
  credits were not touched (the human can renew it with `hyper3d auth login`). Fitted with the existing
  `Handoff/props/scripts/fit_generated.py` (four were re-fitted, free, after the first fit stretched them along the
  wrong axis). Places and yaws are in `house_placement.json`; prompts in `generated/fal/prop_*/place.json`.
- **Cost**: $0.90 of fal: $0.70 the seven models; $0.20 four material sets from `fal-ai/patina` that are **not
  used** (`generated/fal/map_*`, kept for the record). The first models request died on a rate limit before it was
  sent; nothing was charged.
- **Looked at**: close frames of each thing in its place under a plain lamp, and the rooms in their own light.
  Fixed on the way: the wireless stood side-on; the coats came with their own rod, which now rests on the pegs.
- **Not tested**: nothing is in the engine; no one has walked it.

![Flat surfaces and small things](devlog/look/house/stylised_and_clutter.jpg)

### 2026-11-13 (day 2), 19:20-19:50 by the PC clock: three larger things for the hall and landing, on the Rodin credits (claude-house)
- **The human** renewed the Rodin login ("Logged into hyper 3D") and, on the house's style, answered "Yes, keep the
  shapes": the house stays as built and is matched to the film by paint and light in the engine.
- **Made** (Hyper3D Rodin Gen-2.5-Medium from a text prompt, through the existing `Handoff/props/scripts/gen_props.py`,
  one generation each, all kept): a longcase clock, a hall table with a telephone and a lamp, a plant on a stand.
  **1.5 credits; balance 402.5 before, 401.0 after** (receipts and prompts: `Handoff/props/rodin_log.jsonl`,
  `Handoff/house/clutter_pieces.json`). Each was re-fitted once, free, to its own proportions (the first fit
  stretched them to my guessed boxes).
- **Where**: the clock under the landing against the south wall, facing up the passage, so it is what the eye lands
  on from the front door; the table beside it on the west wall; the plant in the landing's corner by the window.
  Places in `house_placement.json` under `clutter`; a small warm light for the table lamp is in its light list.
- **Looked at**: close under a plain lamp and in the hall's own light (`devlog/look/house/hall_nook_and_landing.jpg`).
- **Not tested**: nothing is in the engine; no one has walked it. The usage window stood at 57% when this began,
  over the half line for a side session; it was kept to these three pieces.

![The nook under the landing, and the landing's corner](devlog/look/house/hall_nook_and_landing.jpg)

### 2026-11-13 (day 2), about 19:55 by the PC clock: the house lane paused (claude-house)
Asked by the lead to stop so the side slot can go to fitting the human's new cast; the human agreed (relayed by
claude-main). Nothing was in flight: the three passes above are committed and the board claims released.
- **Where it stands**: the house as 38 pieces, flat-toned surfaces, ten small props, two neon signs, a placement
  list and the install page (`Handoff/house/INSTALL.md`). All Blender-only: not in the engine, not played.
- **What is left in this lane** (none of it started): small things for the kitchen and more for the bedroom, if
  wanted; the street, when NOW.md decision 4 lifts; his answer on the weather (the night after rain, no rain
  falling). About 401 Rodin credits remain and expire Nov 20.

### 2026-11-13 (day 2), 19:00-19:35 by the PC clock: the animation pass, first round (claude-anim, the driver)
His words: Vee's walk and most attacks look poor (only the spin is good); Axon's fingers mangled at the door; the
judge's paper hand bends impossibly and the gavel strikes sideways.
- **Vee's knife fight, generated for her** with NVIDIA Kimodo (text to motion, local on the 4090, free; tool already
  in "Tools used"): 26 variations from 8 prompts (knife cut, flat sweep, stab, heavy, stalk forward, back off,
  side-steps, guard), picked by measurement and stick-figure sheets, not by eye alone. Her library clips were sword
  slashes on a woman holding a knife, and her walk the engine's brisk mannequin stride (a catwalk, the lower leg
  flicking up behind). Now: the cut, the sweep and the thrust are knife blows (`A_Atk_*_K`, the blade-pass time
  measured on the hand: 0.63, 0.60, 0.80 s after the clip starts); **the heavy keeps the library spin** (measured:
  its pelvis turns a full circle, so it is the one he liked). While the knife is in her right hand she walks a
  crouched stalk, backs off, side-steps and stands in a guard (`A_Walk_F/B/L/R_K`, `A_Idle_K`): one stride each,
  cut where pose and pose speed match best (`Handoff/anim/scripts/loopfind.py`), in place, the heading drift taken out
  (`loop_bvh.py`), roots put on the floor (`mirror_clip.py --root-floor`). The stride pace now follows each gait's
  own speed (`ACAnim.cpp`). Prompts are in `D:/t/gen/kimodo/vee/*.log`; no names in any prompt.
- Faults met and fixed on the way: the first walk sank her to the waist (the clips carried the hips' height on the
  root, which the gait ignores); my loop cutter had also subtracted the height. Filmed after: she stands.
- **Axon's hands**: his pistol curls were solved for the first-day brother's finger bones; re-solved on his own
  (`hinge_curl.py brotherv2`, a straighter index on the gun), and his free hand, which had no curl at all (only the
  judge's empty hands got one), rests in a light curl of its own. Close-ups at the door: fingers round the grip,
  the free hand closed.
- **The judge**: the gavel model (Rodin) had a barrel head in line with its handle, a club, so any strike landed on
  its side. Its head is turned across the handle in Blender (`Handoff/held/scripts/gavel_head_upright.py`, same
  surfaces, the fin at the joint removed) and rolled in the strike so a face meets the block. The page now lies flat
  on the bench with his hand palm-down on its corner and the wrist straight; it used to stand up from a pinch, which
  forced the wrist back 90 degrees and over. Close-ups: the head face-down on the block, the page hand flat.
- Small tool fixes: `watch.py --who <Tag>` and `--up` (hands at the face); `retarget.py save_all false` (it had
  re-saved every clip in the folder; those re-saves were reverted, nothing else changed).
- **Built, filmed, not played.** Not done: Clyde's parry variety, Vee's hair. The new Meshy cast now being fitted by
  claude-cast will need its own curls (the same recipe).

![Vee's new walk and cut, side and near](devlog/img/2026-11-13-vee-knife-kimodo.jpg)

### 2026-11-13 (day 2), 19:29-19:55 by the PC clock: the human's second cast fitted to the game's skeletons (claude-cast)
**What the human did.** Made a second, better cast in Meshy (faceless masks, glowing eyes) and said who is who:
model 10 is Clyde, model 4 the judge, model 3 Axon. Asked for special care with the hands.

**What the AI did** (Claude Opus 5.5, a side session: Blender and the Meshy rig only, no editor).
- **The fits.** Each body reduced to 60,000 triangles (`body_base.py`), joints from a Meshy auto-rig (5 credits each,
  15 in all, ledger above; Meshy 244 left), the hands read from cross-sections every 4 mm (the gloves' fingers touch,
  so the automatic finder put Clyde's knuckles 4 cm too far out; read by hand instead, `cast_landmarks.py`), then
  `rig_fit.py` against the v2 body each one replaces. The judge's reference had to be the file the game's judge
  really came from: the copy in `bodies/game` differs from the game's judge by 96 degrees at the head.
- **The hands, measured.** A new check (`cast_hand_check.py`) poses a body with the game's own finger rotations, as
  the engine plays them on a shared skeleton, and measures every finger, thumb and wrist joint as flexion, sideways
  bend and twist against a living hand's limits. It found that **existing grips bend fingers backwards**: the
  accused's curls on Clyde v2 (40 to 90 degrees at every joint), and every judge v2 curl (`hinge_curl.py` folds toward
  hand-space -Y, which points up on the judge while his palms face down; the likely cause of "the paper hand bends
  wrongly"). Sent to the driver on the board with the cheap fix. The new bodies get their own grips, rebuilt by
  anatomy (`grip_curls_cast.json`): every finger folds toward the palm, the thumb wraps. All in range on all three.
- **Hand-over.** `Handoff/characters_in/meshy_20261113/fitted/`: three GLBs (maps cut to 2048, 4 to 5 MB each),
  the grips, landmarks, the measured angles, proof sheets and `INSTALL.md` for the driver.

**Tested and not.** Measured and photographed in Blender only: open hand, rest, fist, pistol, paper; a stride with
the arms down. Not in the engine, not played. The coat skirts stretch between the legs in a stride (for the cloth
step). Grip points on the new hands still need measuring in the editor. **Waiting for the human's yes on the sheets.**

![Clyde v3: the stride and his hands, open, relaxed, fist, pistol](devlog/img/2026-11-13-cast-v3-clyde-proof.jpg)

### 2026-11-13 (day 2), 19:56-20:12 by the PC clock: the cast, fixed before install; the game's grips bend backwards (claude-cast)
**What the human asked.** "If we can fix some things before implementation it might save us some ass later, let's
address as many things as possible."

**What the AI did** (Blender only, no editor, no credits).
- **Stress test** (`cast_stress.py`): each new body in a kneel, a deep crouch, the gavel overhead, the aim, elbows
  fully bent, the trunk and head turned. All hold. Lining and waistcoat poked through the coats in slivers at a bent
  knee and under a raised arm: each layer had its own weights. **Fixed** (`cast_weights.py`): weights averaged over
  2.5 cm in space so stacked layers move as one (hands left alone), and the coat skirts, now a section of their own
  ready for cloth, follow the legs half way. Facets at the far ends of a bend remain, exactly as on Clyde v2 today.
- **Grip points measured** from the posed skeletons, and a sign found: the grip rule pushes the handle toward
  hand-space -Y, which on these hands is the back of the hand. Numbers and the corrected rule in the install note.
- **The grips in the game today bend the fingers backwards.** Every curl in `Handoff/held/grip_curls.json` folds
  toward -Y; on Clyde v2, Vee v3 and Judge v2 (palms down at rest, checked by picture) that is the back of the hand,
  17 to 90 degrees per joint. Earlier tonight this session wrote that the accused's palms face up: wrong, they face
  down. Only Brother v2's grips (made today by the driver) are right. **Fixed grips for the three bodies now in the
  game** are in `fitted/grip_curls_v2_fixed.json`, rebuilt by anatomy and measured in range, so the build can have
  them tonight without waiting for the new cast.

**Tested and not.** Measured and photographed in Blender. Nothing in the engine, nothing played; the driver has
been told on the board. Still waiting for the human's yes on the new bodies.

![The current bodies' grips, rebuilt: Clyde's pistol, Vee's sword, the judge's gavel and paper](devlog/img/2026-11-13-grips-fixed-v2.png)

- 20:12 by the PC clock: **the human approved all three new bodies** on the proof sheets ("Yes, all three"). They go to the
  driver for install (`Handoff/characters_in/meshy_20261113/fitted/INSTALL.md`). Not yet in the engine or played.

### 2026-11-13 (day 2), 19:40-20:20 by the PC clock: Vee's assassin takes, and every joint measured (claude-anim)
His play of round 1: "Her locomotion is much better albeit still stiff and slow, same for her combat, her arms cross
through each other, are painfully slow sometimes. None of it feels trained agent/assassin." And his review rule
(relayed): every new motion goes to him as a video first, old against new or 2-3 candidates; only his picks go in;
fingers, wrists, elbows measured, not eyeballed.
- **Measured, not eyeballed** (`Handoff/anim/scripts/joint_limits.py` in play, `joint_limits_clip.py` per clip): a
  finger bent backwards past straight, a wrist past 80 degrees, an elbow or knee bending backwards, a thumb behind the
  back of the hand, and the arms' closest approach (under 7 cm the sleeves meet). The palm side is calibrated on
  Axon's closed fist. Found at once: Vee's empty left hand had two fingertips bent 31 degrees backwards and the thumb
  5 cm behind her hand (all the time); round 1's cut stretched her elbow 23 degrees past straight; **every old library
  blow** over-straightens an elbow and the spin bends her left wrist to 88 degrees; round 1's guard and walk put her
  arms 2-4 cm *through* each other. Axon and the judge: 0 flags.
- **Why her arms crossed**: on Kimodo's own figure they never come closer than 10 cm; Vee's fuller chest brought them
  together when the angles were copied over. Her upper arms are now set 8 degrees wider in the retarget pose
  (`retarget.py target_pose_offsets`), which spread every clip's arms (her guard: -4 cm to +15 cm, elbows unchanged).
- **Why the blows felt slow**: a wind-up the game makes longer than the clip's own (its readable tell) played the whole
  clip in slow motion, down to a third of its speed. Now the body winds up at full speed, holds coiled at the top and
  strikes at full speed, landing on the same beat (`ac.WindupCoil`, on; 0 brings back the old way; it applies to every
  fighter). `ac.RecoverRate` sets how fast a blow returns to guard: his number to set.
- **Assassin takes** (Kimodo, prompts asking for a trained assassin, light on the balls of her feet, the free hand up
  by her face; 46 variations): screened before import (`kimodo_screen.py`: arms' clearance, hand speed, footwork);
  the best by measurement looked at as stick figures; 20 imported as candidates (`A_Cand_*`); 13 pass every joint check
  (cut 5, sweep 1, thrust 0, guards 4 and 2, walks F0/F4, B0/B2, L0/L3, R0/R2). Forward walks needed a second wording
  (the first made her strike on the spot). The faster takes advance at 1.5-1.85 m/s against round 1's 1.25.
- In play, both candidate sets: **0 flags** over 238 and 244 samples; arms never closer than 7 cm; wrists at most 74.
- **Sent to him** (`devlog/video/vee_assassin_player_view.mp4`, `vee_assassin_hands_halfspeed.mp4`): old library,
  round 1, assassin A, assassin B, the same fight side by side, from his camera and from her hands. Not in the game
  by default: every candidate is behind a switch (`ac.VeeGuard`, `ac.VeeWalkF/B/L/R`, `ac.VeeCut/Sweep/Thrust`,
  `ac.CandRest`, `ac.VeeWalkSpeed`) until he picks.
- Built, filmed, measured; not played.

![Axon's hands before and after](devlog/img/2026-11-13-axon-hands-before-after.jpg)

## Nov 13, evening: sound job off the editor, ideas 16, 20, 42 (claude-sound, a side session)
- **What**: the converted WAVs in `AsCharged/SourceAudio/` re-mastered from the files already paid for
  (`gen_sounds.py --remaster` and `gen_voices.py --remaster`; no generator call, **cost 0**). Three stages added to
  `gen_sounds.py`'s `master()`, so a later remaster keeps them: **16** every one-shot cut to its transient (first
  sample within 40 dB of the file's own peak, 24 or 30 dB for the knock/impact sounds, less 5 ms, 2 ms fade-in);
  **20** a synthetic stone hall (numpy impulse response: 20 ms gap, four wall slaps, tail dying faster in the highs,
  nothing under 120 Hz in the wet path) baked into the court's and the clerk's lines, the gavel and three gallery
  one-shots, added *after* the loudness step so the dry voice keeps its level; **42** a pitched-down sine thump
  (95 to 52 Hz in 45 ms, 75 ms decay, plus a second harmonic at 100 to 190 Hz that a laptop's speakers can play)
  laid under the gavel at 5 dB under its peak. The thump is synthesised, not generated: no ledger entry.
- **Measured before and after** (`tools/audio_check.py`, a numpy onset probe; every file keeps peak at or under -1 dB):
  cut 0.139 to 0.020 s to its peak (lead-in cut 0.12 s), fall 0.125 to 0.017, cloth 0.100 to 0.009, casing 0.260 to
  0.026, chair knock 0.336 to 0.007, cut_2 0.101 to 0.048, cut_3 0.059 to 0.025; gavel 0.81 to 1.75 s, 20-120 Hz
  energy in its first 200 ms up 5.7 dB; each court line 0.8 to 1.1 s longer (-18 LUFS now, was -19: the tail adds
  about 1 dB of loudness); gallery stir +0.9 s, react +0.5 s. Seconds each hall file grew: `SourceAudio/hall_tails.json`.
- **Driver, three things to know**: (1) re-import exactly these 37 WAVs: casing chair cloth cut cut_2 cut_3 draw fall gallery_gasp gallery_react gallery_stir gavel gr_axon_effort_1 gr_axon_hurt_2 gr_clyde_hurt_2 parry_heavy_3 vo_c_cleared vo_c_count1 vo_c_count2 vo_c_count3 vo_c_plead1 vo_c_plead2 vo_c_record vo_c_remain vo_c_stand vo_c_where vo_clerk_read vo_count1 vo_count2 vo_count3 vo_count4 vo_plead vo_rec_face vo_rec_run vo_rec_side vo_seen vo_stand (nothing
  else moved; `step.wav` was remastered once, then put back, because the old 15 ms fade-in softened its transient).
  (2) **The court's scenes wait for a line's file length** (`ACDirector::After` = `VoiceEndsAt` = `Duration() + 0.35`,
  and `Duck` holds the music down for `Duration() + 0.3`), so every court line now holds the next beat and the duck
  about 1 s longer. If that is too slow: subtract `hall_tails.json[name]` in `UACSoundBank::Duration` (one line).
  (3) Trimming moves a sound earlier by the amount cut: anything the game delays to land on a sound's own hit
  (cut at `ACEnemy.cpp:850`, fall at `ACEnemy.cpp:780`) now lands 0.1 s sooner than it did.
- **Not done**: `ui_*` are not in the generator table (hand-made), left alone; loops, music, speech lines, the
  crowd, `ignite`, `flee`, `slow`, `knife_draw`, `reload` left as they were (they build or run on).
- **Tested**: lengths, peaks, onsets, loudness, waveform and spectrogram of the gavel and one court line. **Not
  heard.** Whether the hall is too wet (gavel wet 0.65, voices 0.55, gallery 0.25 are the knobs: `HALL` in
  `gen_sounds.py`), the thump too boomy or too weak, and whether any trimmed sound now clips its own start, only his
  ears can say. Not imported, not played.

### 2026-11-13 (day 2), 20:20-20:50 by the PC clock: Axon's aim, and his Mixamo files (claude-anim)
His words on the assassin set: "None of them really... look at them yourself"; on Axon: "why's his second hand so high
up ... why's his head down when he's aiming a gun". He was right: looked at full size, Vee's generated arms fling and
fold like a dance, the knife points wherever the wrist does; nothing of it goes in. He is recording himself for her
moves (the capture intake) and sent Mixamo files as a base to cut and adapt.
- **Axon's aim, found**: his two-handed aim is the engine's aim-down-sights clip, made for a gun at rifle height on
  another body: the support hand floated 20 cm beside the gun, and the head tilted down to sights that are not there.
  His head hung at rest too (his clips were made for the first-day brother, whose neck bones rest at other angles).
- **Fixed in the animation code, body-independent** (it survives the new Axon the cast session is installing): the
  support hand holds a virtual handle on the gun, placed every frame from the right hand (the frame an earlier session
  solved offline, `support_hand.py`); 8 cm along the barrel measured best (left wrist 77 -> 69 degrees); a body holding a
  pistol keeps its head up, looking level, and along the barrel when it aims (neck two fifths, head the rest, at most
  50 degrees); letting go of the gun is quicker (a half-on moment bent the wrist past 110). In play: no joint past its
  limit over 61 samples (the only flag is the two hands touching on the gun). `ac.TwoHands 1` (off until he says),
  `ac.Support "x y z turn"`, `ac.AimHead`.
- **Mixamo**: the GLB route put the hips 100 m away (the retargeter misread the source's height); imported straight
  from FBX they are right (`Handoff/anim/scripts/ue_import_fbx_anim.py`). On Vee: the stab reads as a stab; the knife
  idle stands with her arms hanging and the knife lost (Mixamo holds it reversed, ours sits blade-forward). Not in.
- The coiled wind-up is also off by default now (`ac.WindupCoil 1` to try), until he has seen it.
- Sent: `devlog/video/axon_aim_before_after.mp4`, `vee_mixamo_first_look.mp4`. Built, filmed, measured; not played.
- **20:50-21:00, Vee's Mixamo clips "twisting inwards" (his words), found**: imported straight from FBX with its
  character, a Mixamo clip's first animated frame became the character's rest, so only the difference from that frame
  reached Vee: her elbows and knees stayed straight and her forearms turned in. A render of the source character beside
  her showed it (fists forward at the hips, knees bent; on her, arms hanging). Through BVH in centimetres with the true
  T-pose rest (`Handoff/anim/scripts/fbx_to_bvh.py`, `mixamo_to_vee.sh`) the bends come through: knees 58-73 degrees
  (24-27 before), the knife arm bent forward. `A_Mx_KnifeIdleB` (guard), `A_Mx_StabB` (blows), `A_Mx_AltB` (backhand):
  every joint within limits. Sent: `devlog/video/vee_mixamo_fixed_hands_halfspeed.mp4`. **He approved Axon's aim**
  ("Axon looks much better"): `ac.TwoHands` on by default.

### 2026-11-13 (day 2), 21:00-21:20 by the PC clock: is it the rig? (claude-anim)
His words: "her hands are still curling upwards to hold the knife"; then "Something is very wrong with either how Vee is
rigged / all of our characters ... maybe the AI generated animations are better than we thought."
- **The rigs, measured** (rest pose of each cast body against the skeleton it wears, bone by bone): Vee off the wife's by
  18-24 degrees at the neck and head, 37 at the upper arm, 40 at the hand, 25 at the foot; Axon off the brother's by 28 at
  the neck, 39 at the upper arm, **145 at the hand**; Clyde 19 / 24 / 36 (neck, hand, foot); the judge 15-27. Every clip
  made for a donor body is played on the cast with its joint angles as they are, so off by as much. Fixed by
  re-transferring each donor clip onto the cast body's own bones (`ac.OwnClips 1`, folders `Anim/VeeV3`, later
  `BrotherV2`, `ClydeV2`, `JudgeV2`, searched before the donor's). Vee's 32 done; the re-transfer changes each joint by
  exactly the rest difference (neck 17.7, head 23.4, hand 41). **But on Vee it changes little that can be seen**: the
  faults measured in her fight are the same with it off and on. The clips I made today (Kimodo, Mixamo, the curls) were
  made on her own bones already. Her twist bones (a third of each upper arm, most of each shin is weighted to them) sit
  at her own rest angle in every new clip (0 degrees off), so they are not wringing her. The flailing in the generated
  clips is in the motion itself (the stick figures of Kimodo's own skeleton show it).
- **Her knife hand**: the curl she held it with was solved for the first-day wife; on her bones it only hooked the
  fingers forward and the handle lay across the open hand. Solved again on her own bones (`hinge_curl.py veev3 Knife`),
  the handle put inside the loop the fingers make (`ac.KnifeGrip`), the wrist turned -30 (`ac.KnifeWrist`): fingers round
  the handle from every side; the wrist bends 23 degrees typically, 64 at most (his option 6, -120, bent it to 154).
  `ac.CandKnife 1` until he picks. `Handoff/anim/scripts/hand_shots.py`: close-ups from the hand bone itself.
- Sent: `devlog/img/2026-11-13-vee-knife-grip.jpg`, `devlog/video/vee_own_bones_before_after.mp4`. Not played.
- **21:25, his yes** ("it's beginning to look pretty darn nice, I like everything more about the new fixed Vee"): the
  fixed Vee is the default now: her donor clips on her own bones, her own knife curl with the handle in it and the wrist
  at -30, his Mixamo knife idle as her guard and his Stabbing as her cut and thrust (the blade passes at 0.75 s,
  measured), "assasin alt" as the backhand (0.63 s), the quicker generated walks at 165 cm/s, the resting left hand.
  In play, 10 s of the bedroom fight: **0 flags** over 195 samples (arms never closer than 28 cm, wrists at most 61).

### 2026-11-13 (day 2), 21:30-21:50 by the PC clock: she looks at him; a first capture (claude-anim)
His play of the fixed Vee: Axon "definitely a lot better"; Vee "staring off into random directions while fighting her
husband", "prepares her knife to stab but then uses her hand to hit".
- **The hand strike, found**: his Mixamo Stabbing stabs with the knife hand at about 1.1 s and follows through with the
  empty hand at 1.5-1.8 s (rendered the source character frame by frame); the trim kept both. Cut after the stab
  (`A_Mx_StabB2`), now her cut and thrust.
- **She looks at him**: a look-at layer turns a fighting body's neck and head (two fifths and the rest, at most 60
  degrees) toward its opponent's head every frame (`ac.LookAt`, on). His word: "her facing him is great ... we need a
  lot more logical correction systems like these so that all moments feel put together" (a list of the next ones is in
  the hand-over note).
- **A first capture**: two short knife takes recorded at home on a phone, converted on this PC with NVIDIA GEM-X
  (video to motion; the intake another session built, `Handoff/capture_in/gem_to_bvh.py`), which matched the video beat
  for beat (body joints within 0.000 cm of GEM-X's own). Her guard, a slash and an overhead stab cut out
  (`A_Cap_Guard`, `A_Cap_Slash`, `A_Cap_Stab`, landing 0.75 s in, measured on the hand), every joint within limits.
  The video stays on this PC, out of git. Sent: `devlog/video/vee_wife_capture_first.mp4` (Vee only). Behind switches.
- Tools added to the list: NVIDIA GEM-X (Apache 2.0 code, NVIDIA Open Model License weights), Mixamo (sourced, logged).
- Hand-over for the next session written (side-session notes, anim-handover.md); not played.

### 2026-11-13 (day 2), 21:52-22:15 by the PC clock: the second cast in the game, the sound job imported, wrists held to 80 (claude-drive, the driver)
**What.** The human's second cast (approved "Yes, all three") is the default: Clyde v3, the judge v3 and Axon v3,
imported onto the old skeletons beside the v2 bodies (`install_bodies.py --only clydev3,judgev3,axonv3`), each with
its own finger curls from claude-cast's `grip_curls_cast.json` (`Scripts/install_cast_v3_grips.py` -> /Game/Anim/ClydeV3,
JudgeV3, AxonV3, looked in first) and its own grip point (fitted/INSTALL.md section 4: palm at +Y, the donor's fist
rotation turned half round). `ac.CastV3 0` brings back the v2 bodies; `ac.OldBodies 1` the first day's, as before.
The 37 trimmed sounds of the sound job (b6e9d9e) are imported (`import_audio.py`, every WAV, then `save_all.py`).
New correction layer (his ask: "no joint a human cannot do"): `ac.WristMax` (80, 0 off) swings any wrist bent past 80
degrees back to 80, after the clips and again after the hands are pinned by IK (the judge's gavel hand is pinned with a
turn, and it sat at 94 deg on his new body, 110 on the old).
**Measured** (`joint_limits.py`, 8-10 s of play each; the new hands need the opposite palm sign to the old Axon's,
{"l": -1, "r": 1}, found by `--calibrate` on Axon's fists): Clyde in the bedroom fight 0 flags; the judge in court:
wrist 80 (was 94); Axon on the roof: fingers in range, wrist 80, his left elbow bends backwards for 2 samples near 3 s
and his sleeves touch in the two-handed aim. Close-ups in `devlog/look/cast_v3/` (hands, gavel, heads).
**Tools:** the editor's MCP, Python. Cost: nothing paid. **Built, measured, filmed by hand-bone cameras; not played.**
`joint_limits.py` and `hand_shots.py` take `--tag player` now (the player's body has no tag).

### 2026-11-13 (day 2), 21:55-22:20 by the PC clock: motion from a generated video, first try (claude-vidmo, a side session)
**What the human asked.** He wants animation automated and does not want to film every move or lean on Mixamo (a
sourced library, unscored). His idea was a swarm of small agents keying in Blender; the answer he took instead:
motion always comes from video through the capture intake that already exists, and a video model can be the
performer. "Yeah run it, figure the whole thing out, lets see it!"

**What the AI did** (Claude Fable 5.2; no game editor, a throwaway probe editor for the film).
- **A first frame** (fal: Seedream v5 flash, text to image, $0.027): a generated performer, nobody real, in a
  reverse-grip knife guard in an empty grey studio, framed by the rules of `Handoff/capture_in/SHOOT.md` (whole
  body, floor visible, plain wall, close-fitting clothes). Prompt: `Handoff/anim/vidmo/frame_in.json`.
- **Five seconds of video from it** (fal: Kling 4.0 Flash, image to video, 720p, $0.47), asked for a locked camera,
  real speed, one committed reverse-grip slash and back to the same guard. Prompt: `Handoff/anim/vidmo/video_in.json`.
  What came back: a backhand slash out to her right with a step, the free hand at the jaw throughout, the camera
  still, no smeared limbs (the knife blurs, the arm does not).
- **GEM-X on that video** exactly as on phone footage (2 minutes on the 4090), then to BVH. The clip opens in a
  bladed guard with no A-pose, so the converter's "face the way the hips point" would have turned it 39 degrees off
  her opponent: a copy with `--face-camera` (`Handoff/anim/vidmo/gem_to_bvh_cam.py`; the original is claude-capture's)
  makes the camera the opponent's eye.
- **Measured on the solved figure**: wrist from rest to its fastest (5.4 m/s) in 0.23 s, full reach 0.33 s after the
  first movement, back in guard within 1 cm per joint about 1.2 s after it; feet do not drift while planted
  (0.0 and 1.1 cm in the first second); the held guard is still (hand 4 cm/s); the left hand stays 26-29 cm from
  the head. Cut guard to guard: 1.6 s, `Handoff/anim/vidmo/vidmo_slash1.bvh`; the hand crosses her centre line about
  0.45 s in (the land time to measure properly with the knife on, at the tip).
- **On Vee** (the probe project, the same retarget as her Kimodo clips, arms 8 degrees wider): elbows, knees and
  wrists within limits (wrist 51 at most); **one flag: her forearms pass 6 cm through each other at 0.43 s**, in the
  wind-up where the knife arm crosses under the guard hand (her fuller chest and sleeves; the performer's arms cross
  there too, without touching).
- Cost: $0.50 of fal in all, one image and one video, no retries. Wall time from prompt to a film on Vee: 25 minutes,
  10 of them a probe editor stuck on an old restore prompt.

**Tested and not.** Filmed in the probe on her bare body: no knife, no grip curl, no look-at, no opponent. **Not in
the game, not played, not yet seen by him.** One clip proves the road, not the range: side-on thrusts, hit reactions
and anything that travels toward the camera are untried. If he likes it, the driver brings it in with
`bash Handoff/anim/scripts/kimodo_to_vee.sh Handoff/anim/vidmo/vidmo_slash1.bvh Vid_Slash1`, behind a switch, with
the reverse-grip hold the capture clips already need. Tools to add to "Tools used" when a clip from this road is in
the game: Kling 4.0 Flash and Seedream v5 (both through fal), NVIDIA GEM-X.

![The generated video, frame by frame through the strike](devlog/img/2026-11-13-vidmo-slash-generated-frames.jpg)
![The same motion on Vee: 0.33, 0.47, 0.57 and 0.73 s](devlog/img/2026-11-13-vidmo-slash-on-vee.jpg)
Films: `devlog/video/vidmo_slash1_video_vs_solved.mp4`, `devlog/video/vidmo_slash1_on_vee.mp4`.

### 2026-11-13 (day 2), 22:15-22:25 by the PC clock: the size pass (claude-drive, NOW.md step Z)
Textures capped by folder for the cook, sources untouched (`Scripts/cap_textures.py`, `max_texture_size`): characters
2048, held props 2048 (they get close-ups), set props 1024; 192 textures looked at. The v2 bodies the second cast
replaced (Clyde, the judge, Brother v2, with the doubled 4K maps `Image_0`/`Image_01`, `Image_2`/`Image_21`), the unused
`WifeV2` and the editor's retarget rigs (`/Game/Anim/Rigs`, they point at the v2 bodies) are `DirectoriesToNeverCook`:
still in the editor (`ac.CastV3 0`), not in the package, which has no console to switch to them. The first day's
bodies stay in: they carry the skeletons and the crowd. First package failed on the rigs' reference (2 cook errors),
second OK. **Zip 691.4 MB (was 884.7 MB, limit 1 GB)**; pak 544 MB. Packaged, not run yet (the day's unattended run
comes after the house).

### 2026-11-13 (day 2), 22:30-23:05 by the PC clock: the house in the game (claude-drive, NOW.md step H)
**What.** claude-house's house is in `L_Main`: 38 pieces (`import_assets.py --only house` -> /Game/Props/House) and its
ten generated small things (`--only furniture --pieces ...`), placed by `make_sets.py` from `house_placement.json`.
The kitchen and the bedroom now stand in one house (KIT = house + (-450, 750, 0), BED = house + (990, 280, 370)), so
every mark, prop and lamp kept its numbers; the old boxes the house replaces (both rooms' shells, skirting, the
kitchen's window, curtains and stair door, the bedroom's window, curtains, door, rug and ceiling disc) are built only
without the house. Glow slots on the game's glow material (neon 34-40, lit windows and shade 8), the hotel's pink light
through the windows as framed in Blender, a hall lantern, a cold spill on the landing, a sky round the house.
**The walk:** no more "SPACE go up". He leaves the kitchen by its open door, crosses the hall, climbs the stair, and
the bedroom door swings open (with its sound) as he comes to it on the landing; stepping through starts the first duel
where he stands (ACDirector Home step 7 and DuelOne; a retake or `ac.Beat 11` still uses the mark). The test hand walks
the same route (hall, stair foot, top, door).
**What it took:** the stair is walked on an unseen ramp with an unseen rail along the balustrade (the steps are for the
eye); the glass, curtains, rug, signs and backdrop touch nothing (actor profile `NoCollision`: an imported hull on the
hall's glass filled the stairwell and stopped him half way up); the camera: `ACCombatSubsystem` raised a camera
column over every tall piece and the glass's bounds run the hall's length, so the camera sat in his head on the stair.
It now honours `NoColumn` again (and skips pieces that touch nothing); the house's trim, stair, landing, glass and
open doors carry it, its walls stop the camera as every room's do, the two shut doors stop it too.
**Checked:** the test hand, kitchen to the duel, 0 stops (positions sampled every 4 s); frames from his own camera at
the kitchen door, hall, stair foot, landing, bedroom: `devlog/look/house_ue/house_sheet.png`. Not judged: the neon and
the moon in the game's own light, exposure per set, the kitchen's ceiling lamp hanging 1.4 m (ceilings went 290 -> 340).
**Built, measured, framed; not played.** Cost: nothing paid. Time-box was 4 h; used about 1.

### 2026-11-13 (day 2), 23:10-23:30 by the PC clock: the day's package and unattended run (claude-drive)
Shipping package from a clean stage with the second cast, the sound job, the size pass and the house: **zip 613.4 MB**
(`Dev_AsCharged.zip`; 691.4 MB before the house, because seven textures capped earlier had not been saved and now
are). `selfplay.ps1` from the zip: **reached the end card**, mean frame 9.75 ms over 29,623 frames (beats 11 to 23
listed in the run's table). A run of the test hand, not a person: built, not played.

### 2026-11-13 (day 2), 22:25-23:58 by the PC clock: the Vee set from generated video; a three-armed video; which way her fingers fold (claude-vidmo, a side session)
**What the human said.** On the first slash: "that's a resounding success ... let's get the complete Vee set going", and
"a small problem I do still notice though is fingers". Then, an hour in, two catches of his own: "In one of the video
the woman has three arms... are u reviewing videos before u forward them to GEM-X?" and "you claim ... the finger fix
works, but I still see all the fingers bent fully outwards on the left hand." He was right both times.

**What the AI did** (Claude Fable 5.2; no game editor; films in the throwaway probe project).
- **Nine more clips by the same road** (first frame, five seconds of video, GEM-X, BVH): guard, sweep, thrust, her blade
  knocked aside, a hit on the shoulder, a hit in the body, a stagger, the plea, down on her knees. Prompts, slots, cuts
  and request ids: `Handoff/anim/vidmo/set_vee.json`, `devlog/fal-generations.jsonl`. Side-on clips (thrust, stagger)
  from a second generated first frame; the converter copy takes `--face camera|right|left` for where "forward" is.
- **The review that was not one.** I passed all nine on contact sheets whose tiles showed her about 160 pixels tall:
  enough to see "she strikes and comes back", not enough to count limbs. The first sweep had **three arms** (the knife
  arm out, a hand at the jaw, a forearm across the chest) and went through GEM-X, which solved a plausible body from it
  with good numbers. He saw it; I had not. Rule from now on (in `NOW.md` and the manifest): every generated video is
  looked at frame by frame over its moving part, the body at least 300 px tall, before GEM-X. All ten were then
  looked at that way: the other nine have two arms throughout (the knife flickers or changes grip in three of them,
  which the solver ignores). The sweep was generated again with the arms spelt out (one informed retry, $0.38): clean.
- **Fingers.** GEM-X solves no fingers, so every clip arrives with open flat hands; the game's curl layer owns them. To
  show that in the probe I held Vee's stored curls on the clips (`ue_bake_fingers.py`, films only) and called it fixed
  from a crop where her hand was 30 pixels. It was not: her left hand's fingers bent backwards. Three checks then
  agreed with his eye and against the game: (1) by her own bones, the thumb sits on one side of the knuckle plane and
  her stored curls (`Handoff/held/grip_curls.json`, `veev3`: Rest_L, Rest_R, Knife_R) move the fingertips to the other
  side; (2) claude-cast's anatomical check on her mesh (`cast_hand_check.py`) reads those curls as flexion of -20 to
  -100 degrees, every joint out of range; (3) its lit photographs show it. **So Vee's knife fist and resting hands in
  the game very probably fold toward the back of her hand** (a ball round the handle either way, which is how it
  passed), and `joint_limits.py`'s finger sign, calibrated on Axon's fist, reads her hands the wrong way round (it
  calls the backward curls "ok" and flags the anatomical ones). claude-cast's `fitted/grip_curls_v2_fixed.json` `veev3`
  folds toward the palm; the probe films now hold that set. Not yet proven by a lit close-up in the game.
- **Measured on Vee (probe):** elbows, knees and wrists inside their limits on all ten (wrists 61 degrees at most). The
  arms-clearance flag fires on the slash, the sweep, the parried and the stagger: her forearms pass 2 to 7 cm through
  each other where the knife arm crosses under the guard hand.
- Cost: $4.35 of fal this round (nine videos, one retry, one image), $4.85 for the whole road so far; about $23 left.
  A loop in my own batch script ate three clip names (a command reading the list's input): thrust, stagger and plea
  were silently skipped twice before I saw it.

**Tested and not.** Films on her body in the probe's stage, which is backlit and has no materials: good for the body's
motion, useless for hands (hence the Blender photographs). **Nothing is in the game; nothing is played.** No knife, no
opponent, no look-at. The reel (`devlog/video/vidmo_vee_set_reel.mp4`) pairs each generated video with the motion on
her; I sampled it every three seconds, I have not watched every frame of it at full size.

![The rejected sweep: three arms](devlog/img/2026-11-13-vidmo-rejected-three-arms.jpg)
![Vee's hands with the curls the game uses now: rest (left hand, thumb side and palm) and the knife fist](devlog/img/2026-11-13-vee-game-curls-fold-backwards.jpg)

- 2026-11-14 ~00:10, claude-cast stopped at the lead's request. **Axon's belly and shoes: done and pushed (622b97d)**, refitted against the old brother and posture bones matched (`scripts/cast_match_rest.py`); waiting for the driver to reimport `fitted/axonv3_ue.glb` over SK_AxonV3 and rewrite his `A_Grip_*` from `grip_curls_cast.json` (INSTALL.md, top section); not in the engine, not played.
- **The seven NPCs: stopped half way.** All seven reduced to 60,000 triangles; four rigged on Meshy (20 credits, 224 left: the last three would cross the 20% line, question sent to the lead); ponytail, three-piece suit and casual shirt fitted (`D:/t/gen/cast1113/npc/<name>/<name>_ue.glb`, women on the wife's skeleton, men on the faceless'), business suit stopped mid-fit; none hand-checked, none shown to the human. To continue: `bash Handoff/characters_in/meshy_20261113/scripts/run_npc.sh <name> Handoff/anim/bodies/<wife|faceless>_ue.glb`, then `cast_hand_check.py` (rest grips by `--emit`), `cast_stress.py`, proof sheets.


### 2026-11-14 (day 3), 00:15-01:00 local: the second review, and twelve more ideas (review session)

**What the human asked.** "I have gotten quite a bit of work done until your usage reset, you wanna do another major
review + ideas pass?"

**What the AI did.** Read the 25 commits since the first review, `NOW.md`, his night notes, his draft of the bedroom
fight as an argument, the house in the engine and the whole-run sheet of the evening's package, and checked in the
code the six things the first review had put at the top. It played nothing and drove nothing. Full text: `REVIEW.md`,
"Review two"; ideas 55 to 66 in `IDEAS.md`.

**What it found.**
- Moved, and well: the words and voices, the sound (every effect had been playing at 3%), the hands on the controls,
  the cast, Vee's motion from generated video, the house as one place, the zip from 884.7 to 613.4 MB, a package and
  an unattended run twice in a day.
- Not moved: the fights still have no rule of their own (no aim line; the bullet sent back is still gated on the old
  sword), the last charge is still 37 presses with a sword, nothing yet shows the theme in play, a judge who cannot
  parry still cannot pass a fight. The look is in progress as his note 19.
- Why: the work follows his numbered notes from playing, so what he can see is fixed within the hour and what is
  missing never becomes a note. Twelve of the last 25 commits are cast and animation; none is a fight rule.
- New: the camera sits in his hair in the hall; the court is one angle for most of its ninety seconds; the kitchen
  burns out in the house frames; Vee carries a health bar in the fight where he will not hurt her.

**What it changed.** `NOW.md` has a ship list above the queue: six things that must be in before gate three, four
that should, and what stops. Ideas: he parries to be heard (his own idea, made the fight's rule), ink in the court
and light in the night on one outline, five angles for the court, the walk up filmed from three fixed frames,
generated-video motion for the held shots first, the last charge as the montage it already is with the knife.

**Where it pushed back on the human.** The hunt for wrong wrists has a floor; freeze the cast; hold gate three's
time even if the list is not finished; one card, not two, at the Director's Cut.

### 2026-11-13/14 (night), 23:40-00:35 by the PC clock: his Nov 13 night notes, wave A (claude-notes, the driver)
**What, by his numbers.** [5, 1] The judge is back on his previous body (`ac.JudgeV3 0`; his v2 body is cooked again, the
v3 one is not) and the court opens on three gavel strikes, the murmur thinning after each. [3] Pausing now holds every
voice: `SpawnSound2D` marks what it makes as a UI sound, and UI sounds play through a pause; voices are now created,
marked as game sounds and started (music and ambience too). Proved in play: a 5.3 s line paused 1.2 s in was still
active 8.4 s after it began, resumed on unpause and ended about 5 s later (`au.DumpActiveSounds`). [4, 7] Typing quieter
(0.26 -> 0.15); the pointer moving over the menu's papers and the settings rows is silent, only keys make the sound.
[8] One subtitle style everywhere: the engine's plain sans, sentence case, white with a soft shadow, low in the frame
(in the lower bar when there is one, above a prompt when there is one); the speaker's name only when they are not in the
picture. [11] One new sound, `exhibit_shot` (ElevenLabs sound effects through fal, 2 s, $0.004): Axon's exhibit fires it,
Vee's exhibit cuts on it. [12] At the fire the figure light turns to the fire's colour and moves to its side; the cold
night lamp goes to 30%. [15] The camera is close over the shoulder: arm 180, side 62, lift 20, lens 68 (all `ac.*`).
[21, 25] Camera through walls: the house's floors, landing and chimney breast now stop it (they let it through), the
probe is 18 cm (`ac.CamProbe`; it was 10 and the near plane cut slanted walls). [19] Every body matte (one dynamic
instance per slot of the new `M_FigureMatte` with the slot's own pictures: roughness 0.85, no metal, no light given),
the ink outline as the overlay (`M_FigureOutline`, 0.45 cm, `ac.OutlineCm`), and a faint glow in a 1.4 cm sphere round
each eye placed from the head bone (`ac.EyeGlow`, `ac.EyeUp/Fwd/Side`: placed by estimate, check in a close-up).
`ac.FigureLook 0` brings the imported materials back. [20] House light pass: hall, landing, kitchen and bedroom about
doubled, three soft fills added. [22] The bedroom door starts shut; a small mark and "Bedroom" show where it is, and
SPACE opens it. [28] The black bar in Vee's fall was the near wall's picture rail and the back of the house's picture
over the dresser, seen through the lifted wall: the shot now stands inside the room, and a room's trim goes with its
wall in story shots. [26] Space is the knife's parry, right mouse aims (whatever is in the other hand), left mouse
fires; the hints and the settings page say so. Clyde's shot was invisible because the fire clip is small and the aim
holds the arm: a recoil kick is laid over the right forearm and hand (Axon's too). [27] The mouse is locked and
captured to the game window always (code and `DefaultInput.ini`).
**Review** (his ask): 43 frames of every beat from the player's camera with the test hand playing,
`devlog/look/review_nov14/beats_part0-4.png`. Fixed from it: Clyde aimed at Vee with the knife still in his left hand
(blade up beside the pistol); tips ran into the ammo count. The animation faults went into
`Handoff/anim/HIS_NOTES_NOV13_NIGHT.md` (R1-R7).
**Not done / not checked:** the eye glow's place on each face (no lit close-up); the stylised paint on the house (his
"too realistic": not attempted). **Built, frames taken; not played.**

### 2026-11-14, 00:00-00:35 by the PC clock: wave B (claude-notes)
[24] The bedroom fight as an argument: nine lines for Clyde from `Handoff/words/FIGHT_LINES.md`, tightened, voiced
(`gen_voices.py`, his voice, stability 0.15 with directions, $0.035; all nine heard right by `hear_voices.py`). Vee says
nothing until her fourth string; he asks as her first blows are met; he answers "Use it" and "slowly"; "Not you too" as
Axon comes in; "Eleven years. Was any of it real?" after "You were a posting"; "Forgive me" as he raises it. One line at
a time: a line asked for while someone speaks waits (Clyde's and the fighters' both). Axon in the bedroom turns every
shot away except one to the legs; that drops him and he drags himself out by the door (the roof follows Vee's fall as
before). [23] She no longer simply appears: he is sent to the washstand ("Wash", at the dresser: "Go up and wash", she
said), she comes in behind him and strikes once (slowed), SPACE pushes her off, he turns on her, the fight begins. A
retake starts at the fight. [14] The exhibits are played: over his shoulder, pistol up, the crosshair already on her
or him, look but not walk; LMB fires and the court cuts away on the heavy shot. Frames:
`devlog/look/review_nov14/waveb_*.png`. **Built, frames taken; not played.** Generation ledger: fal logs itself.

### 2026-11-14 (day 3), 00:30-01:00 by the PC clock: a second batch from generated video: Clyde, Axon, the crowd (claude-vidmo)
**What the human said.** "While that is happening you should still continue generating more video and refine it for
our other characters and scenes." So, beside the driver and with no editor at all: eleven clips chosen from his
play-through notes, by score (the player's own moves first).
- **Clyde** (pistol in the right hand, knife blade-down in the left): his shot (note 26: no shooting animation), his
  cut, his guard held, a hit to the chest, standing over Vee with the pistol on her and his head down (note 9),
  lighting the fire on one knee (notes 13, 35). **Axon**: his frightened two-handed aim, his shots, a bullet into his
  shoulder. **The crowd**: two startled reactions for the last charge.
- Four first frames (Seedream v5 flash) and eleven videos (Kling 4.0 Flash, 49 s in all), one attempt each, no
  retries (one job was rate-limited and sent again; it was not charged twice). **$4.71**; $9.56 for the whole road;
  about $18 of fal left. Prompts and request ids: `Handoff/anim/vidmo/set_batch2.json`, `devlog/fal-generations.jsonl`.
- **Reviewed before GEM-X this time** (`Handoff/anim/vidmo/review_sheet.py`): each video's moving part on a 4 x 4
  sheet, the body 385 to 435 px tall, frames 0.13 to 0.33 s apart. Two arms in every frame looked at, on all eleven.
  That is sixteen frames a clip, not every frame. In two clips (the hits) the video model drew blood and a red
  mist; only the body's motion is taken and those videos stay out of the repo.
- Solved with GEM-X (about 2 minutes each, the GPU shared with the game's editor), turned to face the camera or the
  picture's right edge, cut, measured: every BVH reproduces GEM-X's joints to 0.000 cm. What is odd about each clip
  is written beside it in the manifest: Clyde's cut is two moves in one clip, Axon's flinch is faint, the second
  crowd reaction raises both hands like a surrender (the caution in `NOW.md` for the last charge argues against it).
- **Tested and not.** The solved figure was compared with its video at one key frame per clip (pictures below) and
  as a reel. **Never put on a body, not in the game, not played, not seen by him yet.** Hands, grips and weapons are
  the game's work, as for Vee.

![Clyde: shot, cut, guard, hit, over her, the match](devlog/img/2026-11-14-vidmo-batch2-clyde.jpg)
![Axon's aim, shot and hit; the two crowd reactions](devlog/img/2026-11-14-vidmo-batch2-axon-crowd.jpg)

### 2026-11-14, 00:40-01:20 by the PC clock: the night's package and unattended run (claude-notes)
Shipping package with waves A and B: **zip 621.8 MB**. The first unattended run **failed**: it timed out in the first
bedroom fight. Cause, mine: the washstand ambush counts the beat's steps and the fight that follows never reset them,
so the fight could not end (b093476). Fixed, packaged again, run again from a clean folder: **reached the end card**,
31,093 frames at a mean of 8.36 ms. A run of the test hand, not a person: built, not played.

### 2026-11-14, 01:00-01:20 by the PC clock: Axon's refit, the gallery's figures, Vee's hands and her ten video clips (claude-notes)
**Axon** (the cast session's 622b97d): reimported over `SK_AxonV3`, grips rewritten; framed at the door: no square
belly, shoes flat (`devlog/look/review_nov14/axon_refit.png`). **The gallery:** three of his four background figures
(the suit woman's file was not handed over) installed on the old wife's and faceless' skeletons with their own relaxed
hands; the court's seats wear them, mixed by seat; the dream hall's crowd stays faceless (`ac.NpcCast 0`: the old
gallery). **Vee's hands:** her curls folded toward the back of the hand (`grip_curls.json` veev3; seen by him on her left
hand). Rewritten from `grip_curls_v2_fixed.json`, the knife's handle moved inside the new curl (`ac.KnifeGrip` -0.4 2.5
8.5, was -2.5 in y), the candidate rest curl off (`ac.CandRest 0`): `vee_hands_before_after.png`. **Her ten clips**
(`Handoff/anim/vidmo/INSTALL.md`): imported, retargeted onto her own bones into `/Game/Anim/VeeV3`, roots floored.
Not mirrored: the probe film shows the right arm slashing (`set_vee.json`'s "L blade" is the free hand's shape). All
behind switches, today's clips the default: `ac.VeeVid 1` turns all ten on with the reverse grip (knife turned half
round about the palm's normal, `ac.VeeReverse`), blows landing at 0.45 / 0.75 / 0.55 s (slash, sweep, thrust); or one
at a time: `ac.VeeCut Vid_Slash1`, `ac.VeeSweep Vid_Sweep`, `ac.VeeThrust Vid_Thrust`, `ac.VeeGuard Vid_Guard`,
`ac.VeeParried Vid_Parried`, `ac.VeeHitLight Vid_HitLight`, `ac.VeeHitHard Vid_HitHard`, `ac.VeeStagger Vid_Stagger`,
`ac.VeePlead Vid_Plead`, `ac.VeeKnees Vid_Knees`. `mirror_clip.py` takes `--mesh` (Vee's mesh sits in Wife). Not
checked: joint limits per clip, land times at the knife's tip (first guesses), the known forearm overlap in four
wind-ups. Time-box 3 h; used about 20 min. **Built, framed; not played.**

### 2026-11-14, 01:30-02:10 by the PC clock: his notes from playing the build, items 1-9 (claude-notes)
1 [8] Lines on a retake: Clyde's argument and Vee's own lines may come again in a new take, never twice in one.
2 [12, 16] The mouse: the controller checks four times a second during play that the viewport holds the mouse with the
cursor hidden and raw movement on, and takes it back if not (logged as `ACMouse:`). Not proved over Moonlight: no
streamed client here; his full circles are the test.
3 [15] Point-blank shots: the muzzle-to-aim line ran beside a target in his face; a shot with the crosshair on someone
within 6 m now finds them (tested on the roof at 90 cm: Axon hit; `pointblank_shot.png`).
4 [6, 10] Camera: walking arm 190, side 66, lift 16, lens 78; aiming arm 110, side 48, lens 55 (`ac.AimArm/AimSide/
AimLens`, blend `ac.AimBlend`), eased; small marks at the picture's edge toward an opponent out of frame.
5 [9, 11] Two takes each of "Eleven years..." and "Not you too", and Axon's "Get clear", at stability 0.05 with
stronger directions ($0.044; one take said the line three times and was replaced); sent to him to pick.
6 [3] The look: the figures' darks crushed toward black (`ac.FigureCrush` 2.4), no specular, the line 0.6 cm, the eyes
at `ac.EyeGlow` 4 in a 3 cm sphere (only the eye's white lights). Pitch-black shadows in the sets: not attempted.
7 [1] The opening's three strikes faster (each 0.5 s, all three in 1.3 s). 8 [2] Vee's exhibit framed from his shoulder
on a long lens (38). 9 [17] The ending: the gavel close as "As charged" is said, landing as it ends, a hard cut to
the title, which slowly grows. Frames: `items_6_9.png`. **Built, framed; not played.**
10-12 (02:10-02:25): [5] F is the film's button (open, wash, push off, go on; pad Y); every prompt says F; Space stays the
parry. [1] Subtitles in Lato Bold (SIL OFL, logged under sourced assets) with a thin dark edge all round and a soft
drop: `subtitles_lato.png`. [14] Vee set 1.2 cm down (`ac.VeeSink`). Not done yet: the HUD's designed look (a mock-up
first, his note 5), Axon's chest (Blender, note 4), the rest of Clyde's argument re-voiced (waits for his picks).
**Built, framed; not played.**

### 2026-11-14 (day 3), 01:05-02:05 by the PC clock: the judge twice, to choose from: his wife's takes and a generated judge (claude-vidmo)
**What the human said.** His wife filmed the judge in two takes (every standard-cut scene; the fourth charge), and on
my question which to use: "Both, and then we'll choose whatever has better results."
- **Her takes** (a real person: the videos stay outside the repo). Phone held upright, seated against pillows, a
  sheet in one hand and a stand-in gavel in the other, the block on a box in front. GEM-X's tracker stalled twice on
  the full upright frame (20 minutes without a result); on copies cropped to her and the block and scaled to 720 px
  it solved the 10 s take in 5 minutes and the 26 s take in 9. Only her upper body was in frame, so the legs are the
  solver's invention; her arms, the sheet and the gavel strikes come through.
- **A generated judge**: one first frame (an old, upright performer on a stool, the block on a second stool at his
  elbow, his whole body in view) and six videos, 36 s: three raps to silence the gallery (his note 6), the verdict,
  presiding, reading the charge, a hard look at the gallery, leaning in. $3.41; $12.97 for the whole road; about $15
  of fal left. All six reviewed at size before solving: two arms throughout. One is not what was asked: the verdict
  has no raised, held gavel (he hovers it low, then strikes once).
- Both sources solved, turned to face the camera, measured; the generated six cut to their moves. Files and what is
  odd about each: `Handoff/anim/vidmo/set_judge.json`. The solved figure was compared with its video at one key frame
  per clip (generated) and five frames across her long take.
- **Tested and not.** Stick figures beside the videos only. Never on the judge's body, not in the game, not played.
  The game seats him behind a bench: either source needs his own seated legs kept and only the upper body taken.

![The generated judge: three raps, the strike, reading, the look, leaning in, presiding](devlog/img/2026-11-14-vidmo-judge-generated.jpg)

### 2026-11-14 (day 3), by the PC clock: a rules audit, no editor (claude-audit)
**What the human asked.** Quiet work that does not get in anyone's way; he chose the rules audit.
- **Checked:** every folder in `Content/` against "Sourced assets"; the plugins in the `.uproject`; C++ string literals and the setting labels for brand names on screen (the upscaler is shown as "AI upscaling", the reasons as plain words: clean); the neon signs ("HOTEL", "PICTURE HOUSE": generic); `SCRIPT.md`, `Handoff/words` and every prompt in the fal, Rodin and Tripo logs and the dev log for names of games, films, artists or franchises (none).
- **Fixed in this file:** the Mixamo row (three of its clips are Vee's defaults in the game now, not candidates); Lato moved into the table; six missing tools (Codex, GEM-X, Kling, Seedream, Z-Image and Patina, Nano Banana Pro); the speech row brought up to date.
- **Settled by the human:** his wife's takes are not used (the generated videos solved better); her three `A_Cap_*` clips go, by the driver. The Tools table names the cast's maker as Meshy; one older note says Tripo Studio: he knows which.
- **Small, for the driver, not urgent:** the engine's AgentLook test plugin is enabled for every target in `AsCharged.uproject` and so ships in the package; it is off by default and does nothing in play, but `TargetAllowList: Editor` would keep it out (the smoke test with `-Views` needs it, so only if that test is not run on the final zip).
- Cost: reading only, no paid calls, no editor. Not tested: nothing to test.

### 2026-11-14 (day 3), 02:12-02:24 by the PC clock: Clyde's argument re-voiced, Axon's muffled voice measured, a HUD mock-up (claude-side, no editor)
**What the human asked** (through the driver): the rest of Clyde's argument in the style of the two takes he picked
(`vo_f_real_b`, `vo_f_notyou_b`); why Axon sounds muffled; a HUD that is not "godawful and simple".
- **Clyde** (ElevenLabs v4 through fal, stability 0.05, fuller grief directions, `gen_voices.py`): `vo_f_vee_b`,
  `why`, `stop_b`, `wont`, `doing`, `stopit`, `forgive_b`. A local whisper check (faster-whisper) heard four of the
  seven repeat their words ("Why? Why?", "I won't" three times); two were cut at a clean breath, two retaken once and
  then cut at the quietest point, so every line says the subtitle's words once (`*_cut.wav`). $0.061.
- **Axon, the cause by measurement** (spectrum of the source mp3 and the game's WAV, `generated/fal/` against
  `SourceAudio/`): his stock voice's takes stop at about 5.5 kHz; the band 8-16 kHz sits 27-37 dB under the line,
  against 15-20 dB for Clyde and Vee. The WAV matches its mp3 to 0.1 dB, so the conversion and `master()` are clean,
  and no low-pass exists in the game's code. The shouted lines also pile up at 2-4 kHz (boxy). One test line in a
  younger stock voice ("Vee, get clear of him!"): 7 to 10 dB more above 4 kHz. $0.007.
- **Sent to him** (SendUserFile, delivered): Clyde's set in fight order, Axon old then new
  (`devlog/audio/side_nov14/`). **Nothing installed until he says yes.**
- **HUD mock-up**, "the record of the take": a slate with the night's timecode, viewfinder corners, opponents as the
  indictment's counts, health as film-frame cells, cartridges, exhibit tags for F, a rubber stamp for a perfect
  parry, tips typed as THE RECORD, Lato subtitles. Two frames over review tiles (`Handoff/hud/`, drawn by
  `make_mockup.py`), a spec for the driver (`SPEC.md`). Sent to him; not built.
- **Axon's chest:** not done here; the driver had already slimmed it (2d098ab). My measurement went to him on the board.
- **Tested and not.** Voices: measured and transcribed, not heard in the game. HUD: pictures only.

![HUD mock-up: the fight](Handoff/hud/hud_mockup_fight.png)

### 2026-11-14 (day 3), 02:25-02:36 by the PC clock: the night's off-editor work, candidates behind switches (claude-side)
**The lead's word** (the human asleep): fix at the cause, keep candidates, hand over behind switches with the old as
default, then off-editor ideas by score.
- **Axon's voice, every line** (16, in a younger stock voice, `<name>_w`): on the 8 lines his old voice starved
  (the shouts, the plea, all four grunts) 8-16 kHz comes up 4 to 13 dB; on the 8 already open it is level. A whisper
  check: two stammer once, inside the subtitle's sense. $0.083. `devlog/audio/takes_nov14/CANDIDATES.md`.
- **Axon's chest:** the driver's slim (2d098ab) eases out over the top fifth of the torso and left a 1.5-2 cm shelf
  under the collar: the bulge in his side frame. `cast_chest_profile.py` (Blender) evens that band, front only:
  `axonv3c_ue.glb`. The aim pose checked in Blender (the arms do not pull the chest forward). Proof
  `devlog/look/review_nov14/axon_chest_profile.png`. Not in the engine.
- **More takes of the most-heard sounds** (stone and roof steps x2, near miss, ricochet, casing, fall): $0.015. One
  ricochet came back thin (centroid 7.2 kHz against 2.4) and was asked again once with more body. New takes were 4-5 dB
  softer than the take they alternate with (matched peaks, not body): `match_take` in `gen_sounds.py` now matches the
  loudest 20 ms within 2 dB. Import only: the bank picks the takes.
- **Idea 41:** the court's voice on the menu stamps (Proceed / So ordered / This court is adjourned) and the pause
  (The court is in recess / We will continue), with the court's hall. $0.007. Not wired.
- **The roof's stairhead** (his note: the hut reads as a cottage): `Handoff/house/make_stairhead.py`, squat and
  flat-roofed in the house's brick, an iron door leaf of its own; placement in `Handoff/house/INSTALL.md`.
- **Tested and not.** All measured or rendered off the editor; none in the engine, none heard or seen in the game.
  A morning list for him is in `NOW.md` ("For his morning, Nov 14").

![The roof's stairhead, a candidate](devlog/look/review_nov14/roof_stairhead.png)

### 2026-11-14 (day 3), 02:37-02:44 by the PC clock: ideas off the editor, a script read, the submission drafts (claude-side)
**The lead's word:** the open ideas that need no editor, a critical read of the words, then the submission
material, drafted.
- **Idea 36, measured:** every voiced line's loudness at 30 values a second (`voice_envelopes.py` ->
  `SourceAudio/voice_envelopes.json`, 130 lines), for the speaker's outline to brighten with the voice. Free.
- **Idea 19:** one felt piano note (measured C5, 14 cents flat; cut at 0.95 s, before a second note the generator
  added) and a phrase in the duel piece's key, measured from its chroma as A major / F# minor
  (`Handoff/sound/cut_phrase.json`). **Idea 18:** the generated tone came back flat (a steady 4 kHz that only grew
  louder) and was withdrawn: a MetaSound oscillator ramped over the aim time is the right tool. **Idea 21** needs no
  new sound (the gallery murmur, lowered and filtered by the share of figures standing). $0.010.
- **Script read** (`SCRIPT.md` and every line in `gen_voices.py` against his notes and the code): the night's
  "fragment, whole" beats never repeat the exhibits' words, so the court's clip cannot be recognised inside the
  whole: a decision for him in `NOW.md`, with a recommendation. Three weak lines rewritten and voiced as candidates
  ("Better than us", Axon's last line, "He's our baby"); $0.018. The street's nine thoughts (the only set-up of the
  folder and the handler) are not in the game while the street is parked; the kitchen carries the set-up.
- **Submission drafts:** the Glass Box "how it was made" page, the entry form text, the video shot list
  (`devlog/*_draft.md`); facts taken from the log, three marked for him to check.
- **Tested and not.** Measured and transcribed off the editor; nothing in the engine, nothing played.
- 2026-11-14 ~03:00, claude-cast: **the four background figures finished** (his word via the lead: four are enough, the bun woman, pleated-skirt woman and stout man not done, Meshy kept at 224). Business suit and ponytail on the wife's skeleton, three-piece suit and casual shirt on the faceless': fitted against those donors, posture bones matched, the women's forearms rolled (the wife's clips twisted their wrists 60-70 degrees otherwise), own relaxed grips, all measured in range, stress poses hold. `Handoff/characters_in/meshy_20261113/fitted/npc/` with INSTALL.md for the driver. Not in the engine, not played. claude-cast stops here.

### 2026-11-14 (day 3), 02:10-03:05 by the PC clock: the generated-video clips in the game, filmed against today's (claude-vidmo)
**What the human said.** "These comparisons don't tell me anything, neither of these are in game"; "get as many of them
as fast as u can"; he would review within the hour.
- **Vee**: already installed by claude-notes (d46cb55, hands to the palm, `ac.VeeVid 1`). Filmed here.
- **The judge** (on his previous body): `ac.JudgeVid 1` the generated judge (presiding, three raps for the strike, the
  verdict strike), `ac.JudgeVid 2` his wife's take (her 26 s take as presiding, one strike cut from her 10 s take). Both
  were solved on lower seats than his chair, head 122 and 108 cm against 146: raised and brought to the bench by
  `ac.JudgeVidLift 11 24` and `ac.JudgeHerLift 17 38` ("forward up", cm).
- **Clyde and Axon**: `ac.CastVid 1`: Clyde's shot (one recoil), Axon's aim, shot, hit, and his drag on the floor
  after the leg shot (R4: he was held in Plead while his capsule slid; the clip plays in place while the game moves him).
- `ac.ClipSwap "Body:Slot=Clip;..."` puts any clip in any slot for testing. Today's clips stay the default everywhere.
- **Films, in the game, from the player's camera**: the game's own self-play (`-ACAutoPlay -ACBeat=N`) at a fixed 30
  fps with every frame written (`-benchmark -fps=30 -dumpmovie`), once per version, aligned on the first frame of the
  scene: `devlog/video/vee_ingame_today_vs_vid.mp4`, `judge_ingame_today_gen_her.mp4`,
  `axon_clyde_ingame_today_vs_new.mp4`. The court drifts apart after the opening because each version's clips last
  differently; the self-play camera faces the door in blades and bullets, so Axon's drag and shots are mostly out of
  frame in that film.
- **A fault of mine**: the first recording run started while the editor was being restarted and took the editor's
  control port; the editor had to be restarted again. Record only while the editor is up and settled.
- **Tested and not.** Built, filmed by self-play, the swaps confirmed in the log (`ACClipSwap:`). Joint limits and hand
  close-ups on the judge, Clyde and Axon not done. **Not played.**

### 2026-11-14, 02:51-03:40 by the PC clock: the night's installs, two switches that did not work, the eyes, the clips measured (claude-notes)
Installed from the other sessions: his two picked takes (default); claude-side's argument set (`ac.ClydeTakes`), Axon's
open voice (`ac.AxonVoice`), the court on the menu stamps (`ac.MenuVoice`), the roof stairhead (`ac.Stairhead`, framed:
`switches_night.png`), the extra sound takes; claude-cast's four background figures (fresh imports: a reimport over an
existing body had kept the old geometry earlier tonight); Axon on claude-side's chest refinement (`SK_AxonV3c`).
**Did not work:** `ac.HousePaint` (flat paint per surface, two tries: pale, the grain gone) and `ac.DeepShadows` (the
post-process bounce and then the sky light turned down: the shadows barely move). Left off, frames kept
(`house_paint_try2.png`). **Eyes** in the game's light: they glow clearly; at 3 cm the sphere caught a pale spot in
Vee's hair, now 2.2 cm (`eyes_lit.png`). **Clips measured** (`joint_limits_clip.py`, twenty): no joint past its limit;
arms overlap in four (listed in NOW.md). A FACTS lesson: a `-game` run started while the editor is down takes its
MCP port. **Built, framed; not played.**

### 2026-11-14 (day 3), 14:15-15:00 by the PC clock: the third review, and his parallel idea put to the test (review session)

**The human** asked for a third global review with the same brief (question everything, his own words and every
instruction file included) and one new idea of his own: an agent per piece of work, each in an editor of its own, so
nobody waits for the reins. He also caught the review looking at stale pictures ("that's not the build I played this
morning"): the newest frames on disk were from 00:31; his 48 notes of the morning existed only in a session's
transcript.

**What the review session (Claude) did, no game code and nothing in the driver's editor:**
- His 48 notes copied word for word into `Handoff/HIS_NOTES_NOV14.md`.
- **His idea tested instead of argued.** A second checkout of the last commit (`git worktree`, 14 s, 4.8 GB), the
  plugins copied in, its own tool port, its own build, then one windowless, silent self-play of it, all while the
  driver worked. First result: the build was refused ("Unable to build while Live Coding is active": the engine's
  guard is engine-wide). With the switch `tools/editor.ps1` already uses it built in 81 s. The second checkout's
  game answered on its own port (18061) and left the driver's alone; the driver rebuilt its own module in the
  middle of the run without noticing. So: his idea works as one checkout per agent, and cannot work as several
  editors on one folder. Facts in `docs/FACTS.md`.
- **Review three** (`REVIEW.md`, last part). The build he played is the first he called close to finished and the
  fight with Vee is fun in his hands. What can still lose the entry is not in his notes because it is missing, not
  broken: no way past a fight for a judge who cannot win it, the 114 still first-day work, no package since 00:55.
  Two lanes proposed (the 114; the house's windows, kitchen, air and fire), cut by files, merged by the driver at
  19:30 into one build he plays.
- **The agents' rules changed** (`CLAUDE.md`, `AGENTS.md`, `NOW.md` cut from 308 lines to one page): "one session at
  a time" was written for a usage shortage that has ended (the card: 11% of the five-hour window with three
  sessions, 2% of the week); lanes and how to set one up; what an agent believes is better goes on by default and
  the switch goes back (his "How am I supposed to choose if they are ... off by default"); his examples are a
  direction, not a list (his note 38); the day's package by 19:30, not midnight.

**Cost:** no credits. **Tested:** the second checkout's build and run, as above. **Not tested:** a second editor
window driven through its own port (each lane's first step); nothing here was played or heard by the review.
**Waiting for him:** yes or no to the lanes; the end card's line; "armed and too slow" for the 114.

### Nov 14, 16:30 to 17:05: the words and the plot read for cheese and holes (claude-cringe, a side session; his ask)
He: "this game has a huge cringe problem, extremely cheesy and on the nose texts ... major plotholes. So far I have
had to catch them myself." One session read every spoken and printed line, the order of the beats and the written
direction of every generated voice (not the audio), and wrote `Handoff/words/CRINGE_PASS.md`: five holes and
thirteen lines, each with a fix and its cost, and a list of what is good and must not be "fixed". His answer: the
text between scenes is where he feels it most; "fix the biggest offenders and the ones that are easiest".
- **Applied (text and the order of three lines; no build):** Clyde no longer asks "Why?" of a wife who has just
  told him why, nor "Was any of it real?" (her own line answers it better unasked); the roof's last lines in an
  order in which they mean what they say; three lines generated the night before and never used go in ("We were
  the kind ones, Clyde.", "He's only a boy.", "You taught me this. Breathe out, you said."); the launch card that
  said the end card's sentence first is gone; the card after the court names the two cuts against each other
  ("end of reel / THE COURT'S CUT", then the slate's DIRECTOR'S CUT); the fall's choices, two tips and two settings
  sentences reworded; the entry form's theme paragraph says what the game now does.
- **Left for the driver:** count four is read after the court has said "you have heard the indictment" (H1: an
  hour and a run of the beats).

**Cost:** no credits. **Tested:** each change matched exactly one place, in the working files and in the last
commit; the edited beats re-read. **Not tested:** not compiled, not run, not heard, not played. **The human:**
named the problem, chose what to fix.

### 2026-11-14, 13:20-17:00 by the PC clock: his two plays of the day, about 70 notes, in six batches (claude-main, driving)
**What the human did.** Played the build twice (13:00 and 16:15) and wrote it up note by note; decided the exhibit lines
come back in the night, that animation is the driver's today, that new motion comes from generated video and GEM-X
(not text-to-motion: "a mean of animation we already know has awful quality"), the HUD minimal and animated, his
wife's captures out of the game.
**What the AI did (Claude Opus 5.5, one session in the editor).**
- **The opening:** ink on skin only, clothes their own colour (the judge's lifted, his own measured texture is ~1%
  albedo); eyes that glow at the film's exposure; the page turn cut out of the court's room tone (it repeated every
  13.5 s); the judge from generated video (measured 14x steadier than the wife's take), looking at the accused and,
  on the menu, at the pointer; the gavel's face rolled to the block inside his fist (rolling his hand had turned his
  arm over); the block where his head can land; a scene waits until a voice has really stopped (the new takes outran
  their clock: the overlap he heard); END OF REEL, then a clapperboard opens the night and counts his retakes, with
  "P, print it" after the third fall (his decision); the end title pushed in without stepping; cards fit the screen.
- **The exhibits:** film-camera two-shots that hold both of them, Clyde over Vee from video, the shot on the click
  with no gavel; the court's two lines said again in the night in their true meaning (Vee dying, Axon's feint).
- **The fights:** the knife lands only within reach and she closes in inside her blow (it hurt from 2.3 m), a tell
  that flares, `ac.FightPace` 1.3, blends floored at 0.16 s (`ac.BlendFloor`), her feet kept on the floor (measured
  8-14 cm of float), pistols set in the hand from each hand's own knuckle bones (both models held the barrel in the
  fist) and under the coat until used, voices placed in the room, Axon limping out from video, his apology in sight,
  a perfect knife parry sends a bullet back, the room answers a shot (holes, chips, a lamp bursts, small things fall),
  grief instead of battle cries, the reticle one reactive dot, the key row a pencilled line, health a strip of film.
- **The house:** the mirror-black window glass taken out (it reflected the lamps; the night shows now), the kitchen
  staged at the stove and the counter with looping clips from video that blend their seam, the wash with water.
- **Generated:** six motion clips by Kling (fal, $1.88) + GEM-X (local); sounds and re-voiced grunts (~$0.03).
**Tested and not.** Every change built and framed from the game (sheets in `devlog/look/nov14_day/`); the first fight
self-played; the grip checked in close-up while aiming. Not played by him since the 16:15 notes. Not reproduced: his
cut-scene bars mid-fight and objects vanishing with ray tracing on (the bedroom shows none).

### 2026-11-14 (day 3), 18:05-18:25 by the PC clock: round four of ideas, small things for the player (claude-ideas, no editor)
**What the human did.** Asked a creativity session for "little things that may add alot to the user experience".
**What the AI did (Claude Fable 5.2, reading only).** Read `NOW.md`, the script, his 48 notes and the source for what
exists, then wrote eight small things into `IDEAS.md` (67 to 74) with what each costs: a pause when the window loses
focus, "Continue" on the menu (nothing is saved today and the court cannot be skipped), a telephone that rings out
and a stair that creaks before Vee's blow, the hall clock's tick, a grease-pencil pointer, cue marks, a camera report
of his takes on the end card, breath on the roof. Five more were considered and dropped, with the reason.
**Cost.** Nothing spent. **Tested.** Nothing: none of it is built. The order in `NOW.md` is not changed; 68 waits for
his yes because it is menu work.

### 2026-11-14, 17:00-19:30 by the PC clock: his third notes, then working alone while he was away (claude-main, driving)
**What the human did.** Watched an unattended run and wrote his third notes (the gun on Vee, the judge's pause, the
pan, the kitchen door, the lamp, Axon's line, the pace "at 0.5x", count four's wording, Clyde's stillness in the dock),
then left for two hours with "test the game rigorously until you find a flaw to fix ... you own everything".
**What the AI did (Claude Opus 5.5, one session in the editor).**
- **His notes:** exhibits held in the aim pose; the judge strikes 0.1 s after the line; sobs only while the fight is
  his; Axon's line cut by the leg shot; reload 0.9 s and Clyde's own moves 30% quicker (`ac.PlayerPace`); voices fall
  off with distance; the prompt below a subtitle that no longer moves; the kitchen door shut until the scene is said,
  and a door into the kitchen; a shot lamp shatters; count four in his words, refined and voiced; Vee's stirring
  re-made from a new video (Kling via fal, $0.47, then GEM-X).
- **Small things, his "need more small details":** the kitchen clock ticks and its second hand steps each second; in
  the bedroom, drips off the gutter and now and then a car on the wet road (three generated sound effects, $0.034).
- **Flaws found by looking, not by notes:** the stove's steam and simmer had never run (the pot had no tag, so the
  code never found it); the pot hung 12 cm above the grates (traced: they are at 70-77 cm); Vee stirred the air 40 cm
  from the pot; the clock sat on the door's architrave; the steam, once running, was too dim for the film's exposure
  (tested with a red value, then set white). The first unattended run stopped at the kitchen door (its prompt had the
  bedroom door's words): fixed, the rerun reached the end card.
- **Tried and taken out:** Vee's long hair swings out behind her like a board whenever she bows her head (it is part
  of the body mesh, skinned to the head). Two re-weightings in Blender: moving the shoulders' share changed nothing;
  handing the low hair to the neck and spine tore the hair cards into spikes. Reverted to the original body. The real
  fix is hair bones with their own motion: a refit, which `NOW.md` does not allow tonight.
- **From the idea store (`IDEAS.md`):** the film holds when its window loses the front (67; tested with Notepad
  opened over the game: the log says held); the hall's longcase clock ticks by distance until the fire (70); the
  telephone rings out downstairs as he comes into the bedroom, and a board creaks behind him 1.5 s before her blow
  (69; two generated sounds, $0.017); after the end title, the camera report: scene, takes, the printed take circled
  in grease pencil, "P" where a scene was printed from the slate (73). Breath on the roof (74) was built and taken out
  again: the puffs were at the speakers' mouths (measured) but the smoke takes the scene's light, and in the roof's
  blue night it showed nothing in two tries (30 minutes, the time-box). It needs an unlit material of its own.
- **R8, the fullscreen crash, found and fixed:** driven through the packaged game's own settings (keys sent to its
  window), every window change crashed it: Fullscreen, Windowed, with the upscaler on and off. It is the crash of
  Nov 13; the HDR change made then was not the cause. In the development build the log showed why: the window
  resized while the HUD was drawing the settings, and it drew on into a canvas the resize had freed. The new window
  is now made at the start of the next frame. Development build: four switches in a row, no crash. Packaged (the
  20:05 build, which also reached the end card unattended): to Windowed and, from a fresh start, to Fullscreen, each
  saved, the game alive and answering, no crash report (before the fix both crashed within a second). This PC's
  game settings were backed up before the tests and put back after.
- **After 20:00 (he asked to keep going):** Clyde in the dock moves a little, his own ask ("I love his pose, but a
  little movement won't hurt"): a 10 s clip from generated video (Kling via fal, $0.94, then GEM-X), looped wherever he
  stands in the dock: breath, a weight shift, eyes down and up. Review three's R4: the eyes are the tell (they flare to
  six times their glow as a blow commits); the blade's flare, which had washed Vee white, cut to a third. R5: the
  fighters' bars he asked for on Nov 13 now show only while something changes and 2.5 s after; none for Axon in the
  bedroom, where one leg shot ends it. R10 re-framed: all four of its frames read now.
- **The blind-play build (his ask, 20:40):** `lane/charge` merged (the eye glow kept from both sides), the level
  rebuilt with the 114's hall, packaged, unattended to the end card through all 114.
- **The Workprint (claude-ui's design, his yes 21:10; built here, Claude Opus 5.5):** the director's grease pencil
  (Permanent Marker, Apache 2.0) writes "director's cut" under the title, scene and take in the corner, each key's
  note until he has used it (then a tick and it is rubbed out), the Tip and the prompts; an exact parry is a white
  slash with a splicing tape across the frame; a death is NG and a burn opening from where he was hit, then the take
  struck and the next written; at the court's turn the court stamps AS CHARGED and the pencil crosses it out for
  "the night, uncut"; the rounds are the strip's perforations; the reticle a dot that opens into a ring on a target.
  Four generated sounds ($0.01). `ac.Workprint 0` restores the old HUD; `ac.WorkprintShow 1|2` shows the parry marks.
  Framed as sequences: title, handover, death, notes, parry; the ring on a target not seen. Package at 21:45:
  unattended to the end card, 9.3 ms mean.
**Tested and not.** Each fix framed from the player's camera at full size; the clock's hand measured (6 degrees a
second, clockwise); two packages with unattended runs. Not played by him since his third notes.

### Nov 14, 21:00: a UI theme, "The Workprint" (a design session, his ask; mock-up only, nothing built in the game)
- **Why.** He asked for one theme for everything on screen ("our game SUCKS at that particularly"). Looking at the
  20:40 package's frames: pale grey typewriter text, thin bars and a key row, in three unrelated styles.
- **The idea.** Two hands write on this film and nothing else is on screen. The court types and stamps (carved caps,
  typewriter, red ink). The director marks the print with a grease pencil (yellow wax, by hand, never still). The
  film itself answers: perforations, burnt frames, splices. It grows out of what is already there: the slate, the
  film-strip health, and the camera report's take circled in grease pencil.
- **Five moments, mocked as an animated page:** `devlog/look/ui_theme/workprint.html` (sheet:
  `workprint_sheet.jpg`). The name with the director's caret; the HUD (five frames, six lit perforations, a cue-mark
  reticle, a key as a pencilled note that is ticked and rubbed out); an exact parry as a cut (a slash, a frame jump,
  splicing tape); death as a spoiled take (NG, the film burns in the gate, the take number struck and rewritten);
  the handover (the court's stamp crossed out by the pencil).
- **Tool and cost.** Hand-written HTML and CSS over two frames of the 20:40 package, screenshots by headless browser.
  No credits. The marker face in the mock is Permanent Marker (Apache 2.0); it is not in the game and is logged under
  Sourced assets only if it is imported.
- **Tested and not.** Each moment looked at as a still at full size. Not in the engine, not played, not yet seen by him.

### 2026-11-14 (day 3), 20:50-21:15 by the PC clock: round five of ideas; round four's rest onto the work list (claude-ideas, no editor)
**What the human did.** Read round four: "I like all your ideas, and agree with your push back on some of them too, add
them to the driver's work list and cook up some more."
**What the AI did (Claude Fable 5.2, reading only).** Found that the driver had already built four of the eight in the
evening (67, 69, 70, 73) and taken one out (74), so only what was left went onto `NOW.md` (68 "Continue", 72 cue marks,
71 the pencil pointer, tied to the UI theme). Read the source again for what a player does, hears and is told, and
wrote round five into `IDEAS.md` (75 to 84): the telephone ringing again at the fire, her plate outside the bedroom
door, a director's note on each retake, a court in which his keys change nothing, stage directions for the sounds that
carry story, the keys on the pause screen, a held match, the open door, a hand-held night. Four dropped, with reasons.
**Cost.** Nothing spent. **Tested.** Nothing: none of round five is built, and it is not on `NOW.md` until he says so.

### 2026-11-14 (day 3), 22:15-22:40 by the PC clock: why the guns are never held right, and the pass that ends it (claude-poses, no editor)
**What the human did.** Asked why five sessions could not fix how Clyde holds his guns and for one session to settle
human motion for good; on the answer, gave the job to the driver ("Give it to claude-main").
**What the AI did (Claude Fable 5.2, reading only).** Cut the 22:05 unattended package's own frames at full size
instead of at sheet size and read the hold's code. Six holds are plainly wrong
(`devlog/look/nov14_day/gun_holds_run_2205.jpg`). The cause is in the design, not in any one number: the pistol is
turned inside the fist every frame to point at the target (`ACPlayer.cpp:249`), the hand was never posed round this
gun (a formula from a sword's grip point, `ACFighter.cpp:1040`), five code paths hold it five ways, and each change
was judged by its author's eye at small size. The pass is on `NOW.md` (P1 to P6): one rigid hold posed in Blender,
the arm aims by the solver the game already has, numbers in the self-play log, his eye once on twelve close-ups.

![Six gun holds from the 22:05 package, at full size](devlog/look/nov14_day/gun_holds_run_2205.jpg)

**Cost.** Nothing spent. **Tested.** Nothing built or changed in the game; the diagnosis is from frames and source.
At sheet size this session passed one of the six holds as well: the reason the proof is numbers and his eye.

### 2026-11-14, 22:00 to 22:40 by the PC clock: his wife's and brother's blind play, fixed (claude-main, driving)
**What the human did.** Had his wife and brother play the full build blind and wrote down what they hit: the game
follows the happy path and breaks when a player experiments.
**What the AI did (Claude Opus 5.5).** Dialogue lifted 4.6 dB with gentler fall-off, room tone and effects ducked under a
line (they could not hear the words). Vee's fall made one moment (she got up to kneel again, three presses, a camera
shift): she stays where she fell, the camera is set once, her lines run on, one left-mouse press fires; Axon's end the
same. The knife key is "SPACE parry", the first fight's tip names the tell, the refusal says "He can't. Not Vee." and
why; prompts say LEFT MOUSE, not LMB (she did not know to shoot in the court). Clyde's head was still following the judge
all night ("always looking away"): in the night he looks at who speaks or fights him; in the dock his head is bowed (his
"constant lament"), and the dock shot is wider so he sits inside the bars. Walking up to Axon in the kitchen started his
next line over the last: it now waits. Settings: window and size wait for "Apply window and size" (her clicks queued
freezes). The hall's mark points to the stair foot first (she got lost beside the stair). Axon's fall off the roof has
its own sound (generated). Count four is 141 everywhere: one constant used by the judge (re-voiced), the counter and the
hall's figures (ACCharge, the 141 lane told and merging). Sounds and voice about $0.02.
**Tested and not.** Framed: the dock, Vee's fall (lines, aim, prompt), death. Package: unattended to the end card through
141, no crash; the hall at 18.7 ms with 141 figures (other sessions' editors were loading the card). The settings apply,
the stair mark, the kitchen overlap and the levels are built and not heard or seen by a person.

### 2026-11-14 (night), the street: Rodin pieces assembled in Blender (claude-street; on the human's word, off NOW.md's page)
His brief: the game opens with Clyde stepping off a bus at the end of his street, on a call from the agency, refusing;
he cuts it and walks home. Dark street, lamps lit, a small bar with neon, moonlight, stars.
- **Generated:** 25 pieces with Hyper3D Rodin Gen-2.5-Medium (raw, 8,000 faces, then fitted to size by
  `Handoff/props/scripts/fit_generated.py`), one attempt each, none retried: three terrace blocks, his house, the corner
  bar, a shut shop, three neon signs (no lettering), bus, bus shelter, van, coupe, pillar box, hydrant, pole, curved
  lamp, bollard, bags, crates, bar table, chalkboard, street tree, railing wall, cat. Prompts: `Handoff/street/pieces.json`;
  calls: `Handoff/props/rodin_log.jsonl`. **12.5 credits; balance 385 before, 372.5 after.** Reused from Nov 12: street
  lamp, car, bicycle, dustbin, bench.
- **Assembled** by `Handoff/street/build_street.py` (Blender 5.1, background): 161 placements on a 120 m street, bus stop
  at x = 0, the bar and its neon at about x = 50, his house closing the far end; placements in Unreal cm and yaw in
  `street_layout.json`; frames from eye height in `Handoff/street/preview/`. Lit windows and neon glow are made in
  Blender by letting the yellow (windows) or brightest (neon) parts of each piece's own texture emit.
- **Stand-ins, not finished:** the road, pavements, gardens, wires, moon disc and the star sky are Blender stand-ins.
  The neon glow and window glow need an emissive material in Unreal. `street.blend` and `street_assembled.glb` (about
  175 MB each) are not committed; `python`-free to rebuild: run the script.
- **Not tested:** nothing is in the game; not played; no collision, no lights in Unreal, no audio. The bar's windows
  read too bright; the pole's crossbar was stretched; the second rows of houses and trees are copies, there to hide the
  horizon.

### 2026-11-14, 22:45 to 23:45 by the PC clock: the gun and pose pass, and the UI made serious (claude-main, driving)
**What the human did.** Put the gun and pose pass on the driver ("5 sessions were told many times to fix how Clyde holds
his guns ... I really want the human motion to look and feel good"); after seeing the Workprint: "That new font is not as
official and serious as the vibe we are going for, I also saw god awful wiggling animation".
**What the AI did (Claude Opus 5.5).**
- **Why every earlier grip failed** (NOW.md's diagnosis, confirmed in the code): the pistol was placed by a formula from
  the knuckles and then turned inside the fist every frame toward the aim point, and the fingers were curls made for
  other things. **P1:** a solver (off the editor, numpy and scipy) that, for each body's own rest skeleton, sets the
  real pistol mesh (sampled densely, both of them) in the hand as a hand holds one: barrel along the forearm, grip
  panel on the palm, trigger guard over the middle finger; then closes every finger joint by joint until it meets the
  gun's surface, lays the index along the frame, and searches a sphere of directions for the thumb along the far side.
  How deep and how close the grip sits is searched; any placement that puts a finger inside the gun is refused.
  Solved for Clyde, Axon and the four kinds of the 114's figures; the knives the same way (Clyde's left, a hammer grip;
  Vee's right, the reverse grip her clips were performed with), the handle in the fist and the guard clear of it.
  Installed as a fixed transform per body (`ACGunHolds.inl`) and one finger clip per body (`A_GunHold_R`,
  `A_KnifeHold_L/R`). The turn in the fist is gone for these holds. **P2:** the arm aims, not the gun: after the clips,
  the whole right arm turns about the shoulder until the barrel's line meets the target (the reticle's point; the
  exhibit's target; the player's chest for every other gunman), at most 70 degrees. **P3:** while a pistol is out, its
  angle to the forearm, the wrist's bend and (when aiming) the barrel's error to the target are checked once a second
  and any breach is logged as GUNCHECK. The 114's sawn-off is another gun: it keeps its own handling.
  `ac.GunHold 0` restores the hold as it was.
- **The UI made serious:** the felt-marker face and the 8-a-second "boil" are gone. The director's marks are the game's
  own faces (carved capitals for the large ones, the typewriter for notes), paper white; corrections in court red;
  everything still once written, leaving in one eased movement.
**Tested and not.** Framed from the game's cameras: both exhibits, Axon at the door and on the roof, Clyde lowered at
Vee's end, Vee's knife, the title, the handover, a death. Not played. The 114's figures' holds not seen close.
- **Second pass (Nov 15, small hours):** road, pavement and garden laid with three generated tiling pictures (fal
  z-image turbo tiling, about $0.06, `generated/fal/street_*`, logged by `tools/fal.py`), laid in world space, darkened
  for the night; the bar's light calmed; the neon glass and arrow doubled in size so they read from the pavement; an
  opening frame behind the bus (`preview/06_opening_off_the_bus.png`). Still Blender only: not in the game, not played.

### 2026-11-14/15, 23:45 to 00:50 by the PC clock: the gun pass checked by numbers, the worst poses, round five and two of round four (claude-main, driving)
**What the human did.** Nothing new this hour; working his list (NOW.md: P1-P6, then 75-83, 68, 72).
**What the AI did (Claude Opus 5.5).**
- **P3 settled.** The first unattended run off-screen printed 171 GUNCHECK lines. Three causes, each fixed: every
  clip bent the wrist 23 to 33 degrees, so the barrel left the forearm by as much (the hand is now turned about the
  wrist by the least that lays the barrel along the forearm, every frame a solved pistol is in the right hand); the
  arm's turn converged too slowly (12 passes, not 4) and stopped at 70 degrees when a hanging arm needs 90 (120);
  and the 114's figures were measured against where Clyde is now, though their aim is solved once against where he
  was (now measured against the solve's own target; the lag is printed, not counted). Hidden bodies are skipped.
  Whole film again, off-screen: Clyde, Axon and both exhibits none; two lines left, both a read race in the 114.
- **P6, the worst poses, from generated video** (Kling 2.5 image-to-video through fal, $0.47 each, then GEM-X and the
  retargeter; logged by `tools/fal.py`): Axon at the roof's edge pleads with open hands (was both fists up with
  nothing in them), in the exhibit and in the night; Clyde's knife stance in the 114 (it was a text-to-motion guard,
  which his rule bans); Clyde before the house breathes on the dock clip (was a stiff keyed idle). His dock pose stays.
- **Round five (75-83), all in:** the telephone rings in the hall while the match waits and stops as the hall takes
  fire; her plate on the landing outside the bedroom, steaming, from the moment she is in the room; under CUT, the
  director's note names what struck him and what answers it (six notes, from the second take); stage directions in
  brackets for the story sounds; the exhibits fire on their own after four and a half seconds and the court's plea
  can be answered (F) or is cut off; this scene's keys in the pause screen's margin; F held a second and a half to
  strike the match; the door he left open (checked: it is); the night's camera breathes a little (`ac.Handheld`, 0 a
  tripod; the court is locked off).
- **Round four's rest:** 68, the title offers "C — Continue from" the furthest scene reached (kept in the settings
  file; Begin still starts at the court; unattended runs do not move it); 72, a projectionist's cue mark top right
  as the night's last lines begin and as they cut. **71 dropped:** the pencil look it belonged to was withdrawn by his
  tone note. 74 had been tried and taken out (breath does not show in the roof's light).
**Tested and not.** Built and compiled; the whole film run unattended off-screen for the GUNCHECK count; framed: the
continue line, the cue mark's timing, the pause margin, a death's note, Axon's plea, the knife stance. Not played.

### 2026-11-15, 00:50 to 01:25 by the PC clock: Clyde's glove, the bullet cut, the sheet for his eye, a build for him (claude-main, driving)
**What the human did.** Asked for status; then: "Lovely work, I am available to test whenever you are done."
**What the AI did (Claude Opus 5.5).**
- **P7, Clyde's glove reads** (his yes, Nov 14 22:45). The figure material turned anything painted as dark as the skin
  to true black, and his gloves are painted that dark. Now, only on that black and only in a sphere round each of
  Clyde's hands (placed each frame from the wrist and the middle knuckle, as the eyes are), a grey line where the
  surface turns away from the eye: the edges of the fingers and the knuckles, the normal map's own knuckles included.
  In the base colour, so it takes the room's light as the coat's seams do, with a little light of its own so it still
  reads in the dark. Framed lowered in the bedroom, on the roof at night and close: the hand reads, at about the
  brightness of the coat's seams. `ac.GloveInk 0` restores the black glove; 2 is twice as bright.
- **L1, the bullet cut, as its own effect** (`NS_BulletCut`, `make_fx.py`): a ring of bent air that opens and is gone
  in a fifth of a second (`M_FXBentAir`: the picture pushed outward across a thin ring, refraction as a screen offset);
  the white-hot fan thrown back down the bullet's line, its streaks striking the floor and skittering (the engine's
  collision module); heavier sparks thrown low that bounce and slide; embers; the flash; the cut's lamp lights him.
  Framed on the roof from the player's camera, slowed. `ac.BulletCut 0` brings back the old spray.
  **Not done:** the embers' own light. The engine's particle light renderer on them (radius 100, their colour, up to
  thirty times brighter) lit nothing in the game's view in three tests; time-boxed out. Next: find why, or carry
  pooled point lights.
- **P4, the sheet for his eye:** `devlog/look/nov15/p4_gun_sheet.jpg`, twelve close-ups in the game's light (both
  exhibits, the bedroom lowered and raised, his own aim, Axon at the door, the roof, its end, the 141, a walk, Vee's
  knife). The reload has no input action of its own and the test hand that cuts every shot keeps him mid-deflect, so
  no reload was caught: he will see it in play.
- **A build for him:** Shipping, `Packaged/AsCharged/Dev_AsCharged.zip` (660.9 MB), packaged in 1.5 min (iterative
  cook); run unattended from a clean folder, off-screen, to the end card (result below).
**Tested and not.** Built; framed as above; not played by a person.

### 2026-11-15, 02:30 to 03:00 by the PC clock: the street's sounds, the wash's tap, the fire's take (claude-sound, a lane, files only)
**What was asked** (his word for parallel lanes, through claude-nvidia): S4's call as lines for his yes, then voiced;
the street's air; A10's tap and running water; A12's fire. No editor, no game files: `Handoff/sound/lane/`.
- **Nine sounds** (ElevenLabs sound effects v3 through fal, `make_lane_sounds.py`, one take each, **$0.142**): the
  street's air (22 s loop), a neon sign's hum, the bus pulling away, the call cut; the tap on, water running (loop),
  the tap off; the fire inside the walls, the house taking. Measured, not heard: no clipping, no stray voices
  (whisper), loop seams within the file's own movement. The wall fire came out flat (-28 dB every second): given a
  20 dB rise over 13 s here, free; the street's air high-passed at 35 Hz.
- **The call:** ten lines, Clyde and the handler, in `street_call.md`, waiting for his yes; nothing voiced.
- **Coached:** the brief asked for crackle "before any flame is seen"; his note 43 asks for no burning before the
  flame, so the wiring starts every fire sound at the take and fades the roar in over 8 s. The wash has a jug in the
  code ("a washstand has no tap"); a tap is the driver's set call. Both in `WIRING.md`.
**Tested and not.** Measured only; not imported, not heard in the game, not played.
- **The call voiced, on his yes** ("Yes, voice them"): ten lines, speech v4 through fal (`make_street_call.py`),
  Clyde in his own stock voice, the handler in one used nowhere else through a telephone filter made locally;
  **$0.058**, one take each. Whisper heard four takes say their words twice ("I read it" twice, "Go home" twice...):
  each cut at the quietest point between, so every file now says its subtitle exactly. Mastered to -19 LUFS like
  every line. Lane total $0.200. Transcribed and measured; not heard in the game.


### 2026-11-13 (day 2), 13:00-13:30 local: the street in Tripo models (street session; written down late, on Nov 15: the work itself went in with 66c14c1f)

**What the AI did.** Imported the nine street pieces Codex made in Tripo and fitted earlier (`fit_tripo.py street`):
the terraced house (sized so its door is the set's 104 x 216 doorway), the same house again as the left neighbour,
the bay-window house on the right, privet hedges and bushes, two bare trees, a street lamp, the brick gate (behind the
fragment's camera), a bin and a bicycle. The car stays out (a look-alike of a real model). The level was rebuilt by
script and looked at in play, in the fragment's own shot and from four places in the yard (`look_from.py`).
- Everything stands on the ground; the house front is where the drawn facade stood; the fragment's camera is clear.
- The fires had kept the old facade's distance, 40 cm out from the wall: from the side they hung in the air, and the
  doorstep fire burned in front of the open door leaf. The door fire now burns inside the doorway (x 357, behind the
  wall face, in front of the dark pane); the window fires stand 25 cm out (at 10 cm the brick reveals cut their flames
  off square).

![The fragment's shot](devlog/look/street_tripo.png)
![The yard: from the street, the gate, the side and by the lamp](devlog/look/street_yard.png)

**Open (as of Nov 13).** The lower-left window's flame showed a hard left edge on some frames of the fragment's shot.
The open door leaf is a plain painted box over the model's own shut door (left as is: the environment session planned
to replace this house's front with the scripted house). Neighbours and trees are near-black silhouettes under a black
sky; the path is a pale slab. A person had not looked yet.

### 2026-11-15, 01:40 to 03:10 by the PC clock: every note he has given, checked; his camera and post question; the light pass; the street (claude-main, driving)
**What the human did.** "Keep working, no tests from me until every single feedback point I already gave has been
addressed." Then asked whether the game uses every trick of action games and films (camera, lens, distance, a camera
that adjusts to the moment, post processing, UE features). Through claude-charge: "our audio suite across the board
needs better balancing", and that N past the end card closed the game (he took it for a crash).
**What the AI did (Claude Opus 5.5).**
- **The audit:** every note of his (the 48 of Nov 14, his second and third plays, the blind play, the gun pass, the
  tone note, the light pass, the street) set against the packaged run's frames of 01:23 (a screenshot a scene) and the
  code, written into NOW.md with its status. What was open, fixed: the kitchen (a shaded pendant's pool, the flat fill
  cut, moonlight in at the window: the stair's kind of light, notes 15, 19); the night through the windows (the sky had
  been pure black from indoors at the film's exposure; the hotel across the yard a void, now painted as a moonlit
  backcloth, notes 15, 25); bars and a lost HUD mid-fight after a fall (story-shot flags outliving the shot: the HUD
  follows the real camera, a fight's retake and the roof start in his hands); the mouse turning him in an exhibit; Vee
  seen standing before her knees (a splice's black at the cut); his crouch held through "He did not run." (he rises and
  watches it burn); the court's fire exhibit's bare "F" prompt (now "F walk away", on by itself) and the verdict's;
  "Axon is gone" before he was. Checked and already right: the camera in three bedroom corners, their eyes on him in the
  kitchen, the wash's water, Axon's limp, the end card (N stops there; the quit he saw was the menu's exit line).
  Not reproduced: things vanishing with ray tracing on (two rooms with ray-traced shadows and hit lighting).
- **His camera and post question, answered from the code and built:** the mix (every sound measured once and set to
  its kind's level, `ac.SoundLevels`); the fight camera (a punch-in on an exact parry and a bullet cut, a little wider at
  a run, the camera easing to keep a committed attacker in frame while he leaves the mouse alone, the pad's rumble:
  `ac.Punch`, `ac.RunWiden`, `ac.CamAssist`); focus in every composed shot and while aiming (`ac.Focus`); a grade per
  reel for the theme, the court's cut and its exhibits cool, flat and pale as a record, the night deep and warm against
  cold (`ac.Grade`). The tell's flare on a blade reached 120 cm and burnt Clyde white: 70 cm, softer (`ac.TellFlare`).
  Not done: room reverb.
- **The light pass, all four:** L1 the bullet cut's embers light the floor as they die (four small falling lights;
  the engine's particle light drew nothing); L2 the moon's shafts in the air with dust in them (`ac.Volumetric`); L3 a
  tree's swaying shadow and rain on the pane in the moonlight (a branch silhouette by fal z-image turbo, $0.006;
  `ac.MoonMotion`); L4 the knife's trail on a committed blow (`ac.BladeTrail`).
- **The street (S1-S5):** claude-street's Blender street in the game: 30 Rodin pieces imported, 161 placed from its
  layout, the ground on its generated tiling pictures, lamps, lit windows and neon from their own pictures, a moon; the
  night opens on it after the court's slate; he walks home free and takes the agency's call (his side only, four lines
  in his voice, ElevenLabs via fal, $0.018), which the kitchen's "I said no." answers; his door goes in to the kitchen.
**Tested and not.** Each change built and framed from the game's cameras (the kitchen, the bedroom's windows, a
bedroom parry, seven scenes for focus and grade, the roof's cut with its embers, the moonlight in both rooms, the
street walked with the call); the street's door and the fire's rise left to the night's unattended run. Not played.

### 2026-11-15, 02:30 to 03:00 by the PC clock: the street opening in the engine, S1-S5 (claude-street2, a lane: `lane/street`, `D:/code/UGJ-lane-street`, port 18063)
The night now opens on his street: Clyde steps off the bus, the agency's handler rings, he refuses ("I won't do it.
No matter what."), cuts the call and walks the length of the street to his door; at the door the night cuts into
the kitchen as it opened before. Theme: the first take of his cut is the one fact the court never heard: before
anything happened, he refused. **Built, not played.**
- **S1 import** (`import_assets.py --only street`, Interchange glTF): the 30 pieces `street_layout.json` places
  (25 Rodin pieces of Nov 14, five of Nov 12, all fitted by claude-street in Blender) into `/Game/Street/`, and the
  three fal tiling pictures (road, paving, garden soil) into `/Game/Street/Ground`. No paid call.
- **S2 placement** (`make_sets.py`, `build_street_lane()`, one call): 161 placements at (-30000, -30000), its own sky;
  ground as world-aligned materials (road 3 m a tile, wet; paving 1.2 m; gardens 2 m); box collision on houses,
  walls, vehicles, lamps and street furniture; unseen walls at the street's edges. Found and fixed: the bus, cars,
  van and bicycle stood across the road (in the Blender preview too): they were fitted nose to +X and the layout
  turned them another 90 degrees (`STREET_YAW_FIX`).
- **S3 light, in the engine:** a warm point light in each lantern (the lamp meshes cast no shadow so the glass lets
  it out), figure-only kickers under each lamp so Clyde reads, the three neons spilling pink, blue and red, the bar's
  windows, his porch and lit window, the bus lit inside; a cool moon as a directional light on lighting channel 2,
  which only the street's pieces take (no other set and no other set's air is touched). Lit windows and neon tubes
  glow from their own textures (`M_StreetGlow`: the yellow of a window, or a tube's brightest channel). Trees take
  the moon only (a lamp in a canopy turned it lime). Judged at the film's grey of 5 in the game's own frames.
- **S4 the beat** (`ACStreet.cpp`, new; two lines in `ACDirector.cpp`, seven in its header): it runs inside the Home
  beat, so no beat number changes. The call is claude-sound's ten lines (`Handoff/sound/lane/street_call.md`);
  each plays its recording `vo_s_*` once it is in the sound bank and is shown for its reading time until then
  (not voiced yet: his yes on the words is pending). The street's air `amb_street`, `bus_away` and `phone_hangup`
  play when imported. The self-play goes in once the call is over. Switches: `ac.Street 0` restores the kitchen
  opening; feel numbers `ac.StreetDoor` (170 cm), `ac.StreetCallDelay` (2.2 s), `ac.StreetCallGap` (0.7 s),
  `ac.StreetReadRate` (0.065 s a letter).
- **S5 frames** from the player's camera in play (`devlog/img/street/street_sheet.png`), close-ups of a lamp, the
  neon, the chalkboard, the bus, the shop, the pillar box, his door (`close1.png`, `close2.png`): no lettering,
  marks or logos anywhere (rule 15d).
- Tested: play in the lane's editor from beat 10: spawn, the lines, the walk (by moving him along it), the cut at
  the door into the kitchen with Vee's first line. Not tested: a person walking it, the packaged build, sound
  (nothing imported yet). Known: the slate before it still reads THE KITCHEN; the bar's windows are flat orange.
- **Second pass, 03:00-03:20 (on claude-nvidia's note: the call was cut off at the door):** the door now waits for
  the call: the night cuts in only once the hang-up has played and `ac.StreetDoorHold` (1.2 s) has passed, never
  mid-line. Gaps follow claude-sound's WIRING.md (0.6 s after the handler, 0.4 s after Clyde, a full second before
  "I won't do it"); the call starts 1.5 s after the bus pulls away. Measured in play, moving him at the game's own
  speeds: at a walk (170 cm/s) the call ends about 44 s in, past the bar, and he reaches the door at 57 s; at a run
  (360 cm/s) he reaches it at 27 s and the night cuts in at 39.5 s, after "We won't." and the click. The bus
  shelter is lit and a figure light stands by the bus (the opening was dark), the moon is less blue and the road
  less glossy (a blue pool by the bus read as a stray light), and the slate names THE STREET when the street runs
  (not framed: the slate needs the court played through). Sheet re-framed at walking pace.

**Correction (claude-main, Nov 15 03:20):** the street in my 01:40-03:10 entry was built twice. It had gone to a lane,
`claude-street2`, on his yes before I started it; I had not read NOW.md again since 02:12 and built
it in the driver's checkout as well. Mine is reverted (5e56f66a; its $0.018 of voice lines stays in the ledger) and the
lane's is merged (27162120): the street opening is claude-street2's work, not mine. Lesson kept: read NOW.md again
before starting a large item.

### 2026-11-15, 02:27 to 03:20 by the PC clock: frame generation, low latency, and the upscaler's plain words (claude-fg, a lane in `D:/code/UGJ-lane-fg`)
**What the human did.** Said yes to N1 and N3 (02:30, 02:45, via claude-nvidia) and to lanes ("start parallel lanes
that won't conflict or wait on each other"). Did not play this.
**What the AI did (Claude Opus 5.5, lane `claude-fg`, branch `lane/fg`, its own editor port 18062).**
- **N3, the settings' words.** The upscaler's help now reads: "AI upscaling renders fewer pixels and rebuilds the full
  picture with a neural network on your graphics card's AI cores: higher frame rates, sharper than the engine's own
  upscaler." followed by a live line from `ACUpscale`: "On this machine: running." / "available, switched off; the
  engine's upscaler is used." / "not available on this graphics card; the engine's upscaler is used." A new line,
  **Frame generation**, sits under it, on by default, written the same way, with its own live line. No vendor names on
  screen (rule 15d); they stay in this log and the entry form. Frames: `devlog/look/nov15/fg_settings_upscaler.jpg`,
  `fg_settings_framegen.jpg` (taken in the lane's `-game` run with the two rows selected; the selection was a
  temporary, uncommitted change to `-ACMenuShots`).
- **N1, NVIDIA DLSS Frame Generation and Reflex.** `StreamlineCore`, `StreamlineDLSSG`, `StreamlineReflex` from NVIDIA's
  DLSS 4.5 plugin zip 8.7.2 (`D:\t\dl\plugin.zip`), ported with `tools/dlss59-port.ps1` (format casts, 5.9.0 stamps),
  enabled as optional in the `.uproject`, linked by `AsCharged.Build.cs` only when the folders are there
  (`AC_WITH_DLSSG`, as `AC_WITH_DLSS`). `ACUpscale` asks for 2x frame generation where the card supports it (RTX 40/50;
  the plugin says not supported elsewhere and the line is greyed "needs one of the newest graphics cards") and puts
  Reflex low-latency mode on wherever the card has it. `-ACFG=0/1` forces it for a test run. This reverses the Nov 12
  decision to keep these folders out (risk on a judge's machine): the human asked for every RTX feature we can ship.
- The frame report (`selfplay_frames.txt`) now names frame generation's state and counts, over the run, the frames
  with the window focused and the frames that presented a generated frame: the plugin stands frame generation down
  whenever the window does not have focus (`FApp::HasFocus`), so an unattended run in the background shows nothing.
**Proof, packaged Shipping build** (`Packaged/fg/AsCharged_fg.zip`, 667.3 MB; packaged in 3.9 min, a first cook of the
lane; the Streamline DLLs add about 6 MB to the zip), run from a clean folder to the end card, windowed, silent, on this
PC's RTX 40-series laptop GPU (Ada), with three editors and other lanes' work running, so the numbers are relative:

| run | frame generation | window focused | frames presenting a generated frame | mean ms per rendered frame | rendered fps | shown fps (focused) |
|---|---|---|---|---|---|---|
| on (`fg_frames_on.txt`) | 2x | 8,486 of 12,814 frames | 8,481 (2 per rendered frame) | 24.09 | 41.5 | about 83 |
| off, `-ACFG=0` (`fg_frames_off.txt`) | off | 3,624 of 14,756 | 0 | 19.38 | 51.6 | 51.6 |

Both: 1512x982, Ultra, DLSS at 100% (native-resolution anti-aliasing), Reflex Enabled, no crash, end card reached.
Frame generation shows about 60% more frames, and each rendered frame costs about 4.7 ms more here, so the game itself
runs (and answers the keys) at about 41 frames a second instead of 52. NVIDIA advises a base rate near 60 for frame
generation; this PC at Ultra with 100% render scale is under it. **Whether the parry feels worse with it on is his
call** ("Frame generation" in the picture settings; `-ACFG=0` on the command line). A lower render scale (67%) would
raise the base rate; not tried.
- DLSS Super Resolution in the game: the lane's `-game` run (editor binaries, which keep a log) shows `Creating   NGX
  DLSS Feature SrcRect=[0x0->3024x1964], DestRect=[0x0->3024x1964], ScaleX=1.000000` (at 100% render scale DLSS works as
  native-resolution anti-aliasing), and frame generation's present path engaging (`dlfgPresent`, swapchain buffers
  cloned at 3024x1964). The Shipping build has no log on the installed engine; its frame report says `upscaler: DLSS at
  100% ... support: Supported`.
- Found on the way, in `main`'s code, reported to the driver: the lane's `-game` run crashed at frame 466 in
  `AACDirector::TickBeat` (`ACDirector.cpp`, the kitchen pot's steam): a raw `static UNiagaraSystem*` that garbage
  collection can free. The packaged runs did not hit it.
**Tested and not.** Built (editor and Shipping); three packaged self-plays to the end card; the settings framed. Not
tested: a non-NVIDIA or pre-RTX 40 card (the plugin answers "not supported" in code), RTX 50 multi-frame generation
(this card allows one generated frame), a person playing with it on. Not played.
### 2026-11-15, 03:15 to 05:15 by the PC clock: the lanes in, the crash, the stray "L", P8's first slice (claude-main, driving)
**What the human asked.** Nothing new to test until every note he had given was addressed; P8 (performance before
alignment, his yes at 02:53 after the reviewer council, written into `NOW.md` by Codex) is one of them.
**What the AI did** (Claude Opus 5.5, in the driver's editor; one fal call).
- **Merged** `lane/fg` (frame generation, claude-fg) and `lane/street` (the street opening, claude-street2); built;
  `L_Main` rebuilt with the street.
- **claude-fg's crash** (a `-game` run died in the kitchen): five raw `static` asset pointers (the water, the steam
  twice, the bullet hole, the glass) dangled after a garbage collection. Each is rooted once. Checked: the wash replayed
  after `obj gc` in play, no crash.
- **claude-sound's deliveries wired** (`Handoff/sound/lane/WIRING.md`): 19 sounds in; the washstand's water runs while
  he washes and stops at the creak (A10); at the lighting the house takes and the fire climbs its walls, the roar
  rising over 8 s (A12); the street's lines and beds. Levels measured (`sound_levels.py`, 133 sounds). The audio
  re-import rewrote all 252 existing sound assets with identical audio: restored, not committed (118 MB of LFS saved).
- **His "stray L before the bedroom's key row"**: the off-screen foe chevron. Pointing down and aside at the bottom left
  its two arms read as an L beside the keys, and it stayed over black (a review saw it on the death screen). Now a
  solid arrowhead on a ring round the middle of the picture, never over black, a cut or the menu (`ac.FoeMarker 0`: old).
- **Found in the film:** "Vee? Vee, what are you doing?" could be said at the washstand on a second night (her parried
  count was the last take's until the fight reset it). The fight's lines wait for the fight.
- **Codex's review:** his ruling "no silent easing" (Nov 14, 14:45) was still broken: every retake widened the parry
  window by 35 ms and the warning by 30 ms, for the rest of the film. Off (`ac.RetakeEase 1` restores). Kept on purpose:
  a shot finds the foe the crosshair is on within 6 m (his note 15). `selfplay.ps1` no longer deletes his settings,
  progress and pictures in the packaged game's Saved folder: it sets them aside and puts them back.
- **P8, first slice** (the end of the bedroom: Clyde over kneeling Vee). The over-her clip from batch two hung the arm
  at 45 degrees ("not the posture of someone about to shoot"), so one new take: fal Kling 4.0 Flash, image to video,
  5 s, **$0.47**, from batch two's own generated performer and start frame; prompt: side-on, the pistol low at his
  side, raised slowly to a locked arm on the head of someone kneeling a metre and a half away, held, one shot. It came
  back level (not 20 degrees down) and without the lowering. NVIDIA GEM-X solved it locally (151 frames, hips steady
  within 4 cm); `vid_to_body.sh` put it on Clyde (`Vid_ClydeRaise`, measured on his skeleton within 3 to 8 degrees of
  the solved motion). In the game the take raises the arm (1.2 s, `ac.ClydeRaisePace` 0.85; his fights' 1.3x pace no
  longer applies to a story take) and the aim solve comes in only for the last 20 degrees, bending the level aim onto
  her head; his eyes on her; he stands 1.4 m from her (at 95 cm a straight arm put the muzzle in her face), and the
  court's exhibit with him so the two frames stay one picture. The shot kicks in his arm as it is heard; the black falls
  0.1 s after (killing implied); she stays down until the black (today she stood up in the last frames).
  `ac.ClydeRaise 0` restores today's. **Waits for his yes before it widens** (standing aim, walking, Axon).
- **Two engine faults found on the way:** the aim solve's "seventh of a second" blend was a snap (twelve passes each
  stepping by weight x what was left reach the whole turn at any weight over a fifth): the full turn is now solved and
  the blend's share applied, so every aim comes up over 1/7 s as its comment always said. And in a fixed-step recording
  the director's clock and the voice waits ran on the wall clock while the frames took a fifth of a second each to
  write: the director ran five times ahead of the animation (and earlier films of the game will have shown the same).
  In such runs both now follow the frames; play is unchanged.
**Proof.** Arm pitch recorded every frame in play: -80, -55 (0.6 s), -41 (0.8 s), the solve in, -25, settling at -30
on her head by 1.4 s; the same numbers in the fixed-rate recording after the clock fix. Close-up of the hand through the
raise: the pistol seated in the fist, wrist straight, no slip. Film from the game's camera, today against the new:
`devlog/video/p8_vee_before_after.mp4`.
**Not done.** Room reverb (C1): one reverb under every sound, the court's voice he praised included, cannot be judged
without listening; it waits for an ear. The settle after the shot is under the black, not seen. The muzzle flash does
not read at 30 fps (the light is gone in a frame); at 60 it shows for a frame or two.
**Tested and not.** Built; played in the editor muted (the editor's own "game sound" switch: the engine holds the
volume at 0); recorded off-screen and silent. Not played by him.
**The build for him** (05:12): Shipping, `Packaged/AsCharged/Dev_AsCharged.zip`, 772 MB (the street's pieces and the
frame generation plugins: +80 MB). Self-play from a clean folder, off-screen and silent: **to the end card** in 376 s,
no crash, 55 pictures; mean frame 20 ms at 1280x720 on this PC, the street-and-kitchen beat the roughest (191 frames
over 33 ms, worst 169 ms). His settings and progress set aside and put back by the script. Seen in its pictures: the
court, the street (dark: the right half of most frames is nearly black), the bedroom, the new two-shot over Vee and its
cut, the roof, the fire catching as he rises, the 141, the verdict, the end card. The kitchen was played but not
pictured (six pictures a beat, and the street's walk takes them all).

### 2026-11-15, 13:00 to 13:40 by the PC clock: his test list (claude-main, driving)
**What the human asked.** "Give me a complete list of everything to test for ... I'll conduct extensive testing."
**What the AI did** (Claude Opus 5.5). Went through every note he has given (the 48 of Nov 14, his second play, his
third notes, the blind play, the gun pass, the tone note) and everything built since, and checked the keys, menus and
settings in the code, so each line says what to press and what should happen. 171 lines in play order: set-up, known
problems, his open calls, the title, the settings, the court, the street, the kitchen, the landing, the bedroom's
fights, falls and retakes, Vee's end, the roof, Axon's end, the fire, count four and the end; then what runs
throughout, the jam's rules on screen, the gamepad, and his own jobs before midnight. Each line carries his note's
number or "new tonight" (never played by a person) and the switch that restores the old version. It is a page he can
tick on his phone while the game runs (`Handoff/PLAYTEST_NOV15.html`, published privately); the game's M key keeps a
picture and the state of any moment he wants to show (`%LOCALAPPDATA%\AsCharged\Saved\PlayNotes`).
- **Found while writing it:** three of Codex's 02:51 findings were still in the build. On a pad the match listened to X
  (the reload) instead of Y (the film's button); P on a fall's slate printed the take and also held the film (two
  bindings of one key both fire); "main menu" from the held screen after a fall left the title frozen behind the fallen
  take (the director waits while he is dead). Edited in `ACDirector.cpp`, `ACPlayerController.cpp` and
  `ACGameMode.cpp`; **not built**, because nothing runs on the PC while he plays. On the page as known (K1-K3).
- The page's first version said the first launch card reads "one person and a room full of machines"; the card says
  "best with headphones" (that line is the end card's). Corrected in the second version.
- The driver's editor closed so the game has the machine; the lanes asked on the board to close theirs (two were
  still open, about 3 GB).
**Tested and not.** The page's script parses; one look at it rendered. The three fixes: not compiled, not played.

### 2026-11-15, 14:25 to 15:15 by the PC clock: his first pass of the build, 21 notes, all answered (claude-main, driving)
**What the human did.** Played the 05:12 Shipping build from a fresh folder (started for him at 14:25 after the two
idle lane editors, 59% of the GPU between them, were closed) and sent 21 notes, two pictures marked with M, and
"Merge the 141's work too". Liked: the street opening ("makes the experience 50x times better"), the new key hints,
holding F for the match.
**What the AI did** (Claude Opus 5.5; three read-only sub-agents found the screech, the parry lines and Axon's lines).
- **Merged** `lane/charge` (32 commits: his second to fourth plays of the 141); one conflict, the fal log, kept both
  sides. L_Main rebuilt (1148 actors).
- **The death slate's dead keys** (notes 14, 16, 17): switching away to type a note made the window lose the front,
  and the film held itself (idea 67); the slate drew over the held screen, whose menu then took every key unseen. Now
  a fallen take never holds, a held film draws on top, and a click on the slate is always another take (a fall inside
  a story shot had left the film owning the button).
- **The missing wall and door** (his marks; notes 12, 17): walls lifted for a shot came back only when a flag said the
  film had let go of the camera, and one path never said so; the painted wall stayed lifted through a retake. Now
  nothing stays lifted while the camera is his, every retake restores the room, and doors, stairs and glass are never
  lifted (the fight's cut had hidden the door as Axon limped through it).
- **The screech** (notes 8, 19): the telephone. Its file is mostly 8-12 kHz and it played flat in his ear at x1.9 as he
  reached the basin, and mid-line at the fire. Now muffled (low-pass 2.6 and 3.2 kHz) and quieter, as through a floor;
  the knife draw, a hot 8 kHz scrape, 10 dB down.
- **The parry's line and red rectangle** (notes 9, 11): the Workprint's pencil cut across the screen on an exact
  parry, and its red stroke on a press that counted as a block. Off (`ac.ParryMarks 1` restores).
- **The burn** (notes 10, 13): wobbling polygon flames, against his own tone rule. The fall's frame now fades to black
  under its NG; a lost frame flashes and dims out (`ac.FilmBurn 1` restores).
- **The street and the house** (notes 2, 4): a Home mark over his door; F opens it; he comes in at the front door and
  walks the hall; the kitchen door stands open with its mark, shuts behind him, and the scene starts once he is in.
- **Axon** (notes 5, 6, 18): F to talk to him starts his questions (a mark over him after eight seconds); one line at a
  time per speaker (`UACSoundBank::SpeakAs`); his two bedroom lines on his first strings so they come before a quick
  leg shot, kept off the roof; his recorded line no longer plays at Clyde's plea in the court.
- The kitchen's moon at half (note 7); Axon 15 cm off the counter (note 3; not reproduced in frames).
- `ac.Press`, a console command for tests: the film's button.
**Tested and not.** Built; in the editor, muted: the street's mark and prompt, the front door and hall, the kitchen
starting on his entry, the talk prompt and Axon's line (frames in `D:/t/home_test`). Not reproduced: the focus-loss
death (needs a person switching windows), the wall after a retake, the cabinet. Not heard: the telephone's new sound.
Package with all of it built at 15:10, its unattended run next. No paid calls.
The 15:12 package reached the end card unattended (14.8 ms mean; the street and kitchen the roughest, worst 146 ms).
His wife then played it blind (claude-playbuild's board note, 15:24); the driver missed that note and ran the editor
(level rebuilds, a compile) through her play. He called the 15:12 package submission-worthy (~15:35): kept by
claude-playbuild as `Packaged/candidates/AsCharged_candidate_1512.zip`, tag `candidate-1512`.

### 2026-11-15, 15:15 to 16:10 by the PC clock: N2, the street's second pass, the phone (claude-main, driving)
**What the human asked.** "Try N2 after my test", then "go ahead with N2"; then: "I also don't think our street looks
good enough, the environment, the positioning of the house, the way the house looks from the outside, the weather, the
wind, little particle effects or something ... I'd love to see Clyde like dealing with an actual phone too, cutting it
off or something." Also: the test page was "obnoxiously long" (dropped).
**What the AI did** (Claude Opus 5.5 driving; two sub-agents made the phone's motion and the phone).
- **N2, RTX Mega Geometry through the engine:** every static mesh of the film was already Nanite (the 5.9 importer's
  default), so `r.RayTracing.Nanite.Mode 2` puts the whole film into the ray-traced scene as cluster acceleration
  structures instead of fallback meshes. Measured with `stat NaniteRayTracing`: 20.8 to 22.2 MB of CLAS for any scene
  (kitchen, the 141's hall, the street), so the buffer is 128 MB, not 512 (384 MB back on an 8 GB card). The kitchen
  with it on and off: the same picture. Also `r.RayTracing.Culling 1`: 5.9's default 3 drops small or far objects from
  the ray-traced scene even in front of the camera (the engine's source), a likely cause of his "things vanish".
- **The street:** his house closes the street as the fire scene finds it: the same terrace, neighbours and front
  garden (the old end house, a different model, stood alone in the road's end). The road ends at his gate. A local
  fog volume over the street alone: the back rows fade into mist instead of hanging as lit windows in the black, the
  lamps stand in halos. The road and pavements wet (lamps and neon in them). A drizzle over him for the walk (NS_Rain,
  made in `make_fx.py`), steam from two drains, a lamp in the garden and over his step, a lit neighbour; the bus light's
  reflection in the wet road down. Frames before and after from his camera at four points of the walk.
- **The phone:** one generated take of a man on a call who lowers the phone, looks at it and pockets it (fal Seedream
  start frame and Kling 4 flash video, $0.497), GEM-X, onto Clyde's upper body as two clips: held at his ear while he
  walks, then lowered and pocketed; the click as he looks at it. The phone: Hyper3D Rodin, 0.5 credits (387 left),
  shown black (its own texture read white at his ear).
- **Merged** `lane/charge` again (b0533b71, his fifth play of the 141: the fury as a held breath, the doors, the end
  cut as four shots, a last pistol shot, 197 in the hall), on his standing word of 14:44.
**Tested and not.** Built; in the editor (muted): the street at four points, the drizzle at full size, the phone at his
ear in close-ups and from his camera. Not seen: the hang-up itself (the call runs longer than the frames caught). Not
played by a person. Package with all of it at 16:10, its unattended run next.

The 16:09 package (Shipping, 774.2 MB) reached the end card unattended, off-screen and silent: mean frame 11.8 ms (the
15:12 package: 14.8 ms); the street and kitchen, worst 17.3 ms and none over 33 (before: 146 ms, 193 over 33); the 141's
hall with 197 bodies, mean 15.3 ms, worst 25 ms; no frame of the run over 33 ms. Unzipped for his play in
`D:\Play\AsCharged_1609`. It replaces the candidate only if it beats it in his play.

### 2026-11-15, 19:20 to 21:00 by the PC clock: a fresh start, and his play of the 16:09 build, 35 notes (claude-main, driving)
**What the human asked.** At 19:20, after the previous driver stepped back: "work with me from now on as if you are
coming in with a fresh mindset"; test and fix as fast as we can until 01:00, then finalise; submit by about 02:00. And:
"Get rid of all markdowns, guides, ideas, archive them in a way that they aren't loaded ... minimise Claude.md". He then
played the 16:09 package with sound and wrote 35 notes in one message, five of them marked in the game (M).
**What the AI did** (Claude Opus 5.5 driving; three read-only sub-agents mapped the notes to the code, file and line).
- **The clean-up:** 46 process documents (NOW, PLAN, IDEAS, REVIEW, FACTS, research notes, every hand-over note, the
  script and storyboard) moved with `git mv` into `archive/`, their paths kept; `CLAUDE.md` cut from 15.8 kB to 45 lines
  (the deadline, the rules that disqualify, the commands, the facts that crash things); `AGENTS.md` points to it. The dev
  log and `devlog/` stay where they are. Commit 2dc30d90.
- **His agency first.** The court's exhibits fired his shot for him (Vee's window was 0.36 s, Axon's none): they now wait
  six seconds after the prompt shows (`ac.ExhibitWait`). A left click answered "F" prompts: each key now answers only its
  own. The ambush no longer takes his camera; her feet are heard rushing up the stairs; "Vee? Vee, what are you doing?"
  comes as he throws her off. Her bar stays up, eases, flashes and leaves a draining trail; her guard is a thin amber line.
- **The court.** The "big white thing" over the gavel and the "floating piece of paper" were the title's three papers, never
  hidden when the film began. The dock's imported collision pushed him out of its open back. The gavel now lands 0.2 s after
  the last word of a count (it was 1.5 s: the files end in silence). A fourth row and 48 watchers, a darker back, the plea
  shot lower with the gallery behind him, the wide shot from the back corner over their heads. The handover card is still:
  "AS CHARGED" comes up exact in its rule and recedes as "THE NIGHT, UNCUT" is typed under it (no stamp, no shake, no pencil
  through it). The street then comes up out of black, the bus and the rain heard first.
- **The street.** The phone in his palm at his ear (it faced the camera through his hand, below the wrist); a sound as he
  pockets it; F at his door: the door is heard, he walks into it as the picture goes to black, and the hall comes up as the
  door shuts behind him. Lamps 1500 cd (900 read dull), their glass twice as bright; the road's grit drier than its tar and
  puddles in a slow noise (it read as wet plastic); the garden path paved; the house kit's oak door over the generated one;
  a wall behind the bus.
- **The house.** A stop behind the stairs and past the kitchen; Axon's talk mark just over his head (it was 1.2 m above);
  the trees whose shadows the moon throws now stand in the yard; the ball of moonlight in the bedroom is gone and the moon
  comes in from outside; a basin and a jug make the dresser a washstand. Axon looks where he goes as he limps out (his head
  sank into his collar) and turns for the stairs instead of the landing's wall; he limps on the roof.
- **Sound and the rest.** The shot at Vee: the court's heavier shot under the pistol and the fight's muzzle flash; the ring
  that screeched at the fire is off (`ac.FireRing 1` restores it), the washstand's muffled; Clyde's finale barks, laughs, cries
  and his scream raised 3 dB in the files (the mixer caps every sound's volume at 4.0 and his were at it), the 141's lines
  heard at full level. The roof: the street's drizzle and its air (`ac.RoofRain 0`: dry). The run-to-stop blend eased over
  a step. Settings: a click on APPLY applies (it stepped an action line, which does nothing), the button is drawn as one,
  labels fit their line; frame generation off by default and the engine's sync without a frame cap (his "locked at 60").
**Tested and not.** Built; framed in the editor (muted, from the game's own cameras): the opening's gavel, the bench, Vee's
exhibit, the burning house's exhibit, the plea and the card, the street's fade and road, the phone in close-up, the door
and path, the bedroom's window, tree and basin, the kitchen window, the settings pages, the ambush and the first fight's
bar. Vee faced him in the editor but not in his package; she is now held square to him every frame (to be seen in the
package's own frames). Not heard by a person. No paid calls.

### 2026-11-15, 21:00 to 21:40 by the PC clock: his second play of the evening, 17 notes (claude-main, driving)
**What the human asked.** After playing the 20:49 build: the title's "C" option gone; Vee still looking away; the court's
wide on him rising unclear; his resume click fired the exhibits' shots; the judge's last word and the next scene
overlapping; the burning house's exhibit "godawful" and his walk-away a hovering "UFO"; the gallery all facing left; the
night's typing and keys "bizarre"; the phone still in his wrist and dark; a lamp's light off its lamp; "let me open the
door, walk inside, then close the door automatically"; Clyde's head jerking in the kill shots; the roof's Axon too easy,
his bar not reaching zero; the cut into the 141 stalling and its camera; the last gavel "more dramatic". And: test builds
with the console from now on; framing in the editor before each build is to stay.
**What the AI did** (Claude Opus 5.5 driving; two read-only sub-agents traced the head jerk and the stall).
- The head jerk: when nobody spoke, the look-at was let go with the world's origin as its target for its last third of a
  second (`ACAnim.h` SetLookAt): the head snapped toward it and the neck bent. It now eases from its last target.
- The stall at count four: the 141's 197 bodies were made in one frame and each looked for ~180 clips its folders do not
  have, about 36,000 blocking misses in a package; misses are now remembered. The entrance's three hard cuts (one with him
  out of frame for his line) are one push-in from behind his shoulder that blends into his own camera.
- Vee is turned toward him by the line of her shoulders every frame (in the package her kneeling clip carried her a
  quarter turn off her actor's facing; in the editor it did not).
- His door: F swings the oak leaf out over a dark doorway, the house's shell lets him through, he walks up the step and in
  himself, and the hall is cut to as he crosses the sill, on the slam. (Holding the camera on the step showed the
  generated house's empty inside; the cut on the threshold does not.)
- The rest as listed above, each with the switch that restores the old (`ac.Frag3Walk`, `ac.RoofAxon`, `ac.StreetFadeIn`).
**Tested and not.** Built; framed in the editor: the court's opening and the wide over the gallery, Vee's exhibit played
through from count one, Axon's exhibit, the verdict's gavel and title, the street's lamps, the door driven by script (F,
walk, cut). Packaged as Development (the console), 921.8 MB, running for his play. Not played by him yet. No paid calls.

### 2026-11-15, 21:50 to 22:50 by the PC clock: his third play, two sessions of his own, 30 notes (claude-main, driving)
**What the human asked.** After the 21:41 console build: 30 notes, and "we need a whole dedicated session just for the main
menu and settings", then "a dedicated session to improving the fight with Vee and Axon ... it's kinda the only main
gameplay". Both started as he asked: the settings and title menu in a worktree of their own (branch merged at 22:50:
one APPLY, the frame limit kept, the upscaler's plugins packaged for Development builds, larger type, a plain line per
setting); the fights in the 141 lane's old checkout (`lane/fight`, due 00:20), handed the fight notes and the driver's
read of four of them (Axon's stammer is in the recording; the floor's blood is a dark lit decal on dark boards; a lamp
goes out only if its own mesh stops the bullet; Axon's straight line from deep in the room meets the wall).
**What the driver did** (Claude Opus 5.5; two read-only sub-agents mapped the court, the 141 and the audio):
- Vee's exhibit on the keyed kneel: the kneeling clip's last frame turned her off him in the package and not in the
  editor; the pose is code and the same everywhere. Her raised hand on the candidate rest curl (fingers no longer bent back).
- The phone: the v3 body's palms face +Y, so it sat on the back of his hand with its screen out; now in the palm.
- The court: the gallery faces the bench, one in three the dock, each breathing on its own clock (all 48 sampled one
  idle from the same frame); the court's shots focus shallow (f/1.2 on a full-frame lens, `ac.CourtFocus`).
- The street: the bus pulls away the way it came with head and tail lamps and wet tyres; lamps warm and cold by turns
  and two more signs (he loved the bar's coloured reflections); guardrails at the gardens and the house fronts.
- The 141: its walk-in eased in and out; the two long, tonal death cries (the "wolf's howl") no longer used.
- Axon's plead in the exhibits once, slowed to his line; the run-to-stop blend back as it was (it made the legs skate);
  leaving the game waits for the court's "adjourned"; CUT where NG was.
**Not done, and why.** A walkable house behind the street's door (the street and the house are separate sets, 210 m
apart and turned differently: joining them is a rebuild of the street, not an evening's change); the mirror and puddles
without hardware ray tracing (a planar reflection needs a renderer setting that recompiles every shader).
**Tested and not.** Built; framed in the editor: Vee's kneel and hand, the phone at four turns, the plea with the gallery,
the street with the bus and lamps. Development package at 22:40 running for his play. No paid calls.

### 2026-11-15, 22:50 to 23:25 by the PC clock: his fourth play; the three sessions' work on one branch (claude-main, driving)
**What the human asked.** After the 22:47 build: "are you sure these are the latest changes? We didn't accidentally roll
our code back?" Several fixes had been checked in the editor only, and the package does some things differently.
**What was found and done.**
- Nothing was rolled back. The resume click still fired the exhibits' shots because the new settings menu lets a held film
  go by its own path: now, for half a second after any hold ends (seen as a gap in the director's ticks), a press is not
  his answer, whatever path let it go. The judge and Axon "overlapping" was that shot cutting to the next count under
  Axon's line: voices now stop at the exhibits' cuts.
- Axon's plead in the package ran fast and snapped back when played once: looped again, on its own slowed clock.
- The gavel's close-ups focus on the gavel (the court's shallow focus had blurred it). Each lantern has a lit bulb.
- His front door opens on a few metres of his own hall, papered and lit, that he walks into before the house's hall takes
  over (a street guardrail laid that afternoon stood across the doorway; moved behind it).
- Vee: her kneeling clip again, with a quarter turn applied in packaged builds only (`ac.VeeKneelPkgTurn`, 90): not seen in
  a package (the package's own test run stalled at its first-launch hardware benchmark). His console can set it live.
- Leaving for the desktop goes black at once.
- Merged: the settings and title-menu session's branch (one APPLY, the frame limit kept, the upscaler's plugins packaged
  for Development builds, larger type) and the fights session's branch `lane/fight` (the bars, Axon's feet mark, the roof
  on Vee's guard-break system, floor blood that shows, lamps that can be shot out, Shift a quick step).
**Tested and not.** Built; framed in the editor (the door driven by script); the 23:20 Development package running for his
play has everything but the fights branch. Not played by him yet. No paid calls.

### 2026-11-15, 23:30 to 23:55 by the PC clock: his fifth play (claude-main, driving)
**What the human asked.** After the 23:20 build: Vee "genuinely where is she looking" (marked); Esc then continue shot
her again; Clyde "hits a weird diva pose" and his legs skate after lighting the fire; a bit too many puddles; the phone
"better but still not quite"; behind his opened door "another door, paler" (marked), then a teleport into the house;
Axon still swings his arms twice: "let him stay in that leaning against the shelf animation, and slow it down".
**What was found and done.**
- Vee: measured in the package this time (the 23:48 Development build started at her exhibit, offscreen, with the test
  hand, at turns -90, 0, 30, 50 and 180, plus his 90 mark): 0 is three-quarters to the camera, 90 faces the window,
  30 is her profile toward him, reaching for him. `ac.VeeKneelPkgTurn` is 30 (his 00:00 build got it on its command line).
- The exhibits' own shot (after `ac.ExhibitWait` seconds) counted real time, so a pause long enough fired it on resume:
  it now counts the scene's own clock, which stops while the film is held.
- After the fire is lit Clyde rises into his own standing breath (the dock's borrowed loop was the pose and the skating).
- Axon in the kitchen holds the shelf lean only, at a third of its speed.
- Fewer puddles on the street (the noise threshold 0.6 to 0.7).
- His door: the generated house's own painted door stands right behind the oak one, so the hall built behind it can't be
  seen. The doorway is dark again; as he steps into it the picture cuts on the door's slam and comes up in the hall.
  A real walk-in would need the house's front rebuilt with an opening, not possible before the 01:00 freeze.
**Tested and not.** Built; in the editor: the door walked by script (dark doorway, the fade into the hall), the fire beat
with the test hand (Clyde standing still); Vee's turn in the package (above). Not played by him yet. No paid calls.

### 2026-11-16, 00:10 to 00:40 by the PC clock: his sixth play, the last before the freeze (claude-main, driving)
**What the human asked.** "As soon as the game loaded in I heard an enormous scream"; the judge cut off mid-line on count
two and the cut to Axon; Clyde's "You put her in my house!" followed by "He was my brother!" (he wants "I loved her!"
next); the "goofy wolf howl" still in the 141; an input asked for and not given for too long should be made prominent
for a moment, and Q and F in the 141 once fifty are down and they were never used. Vee "good enough". He is ready to submit.
**What was found and done.**
- The scream: the load's warm-up tour (the sound muted) wakes Vee and Axon with their weapons; a cry it set off was still
  playing when the sound came back. Every sound is stopped before it comes back; the title starts its own.
- Count two: the voice waits ran on real time, which goes on while the film is held and the line is paused with it; on
  resume the gavel swung at once and the cut stopped the voice. They now run on the world's audio clock, which stops when
  the game is held. And a count's cut waits until the judge has finished speaking (a line that started late, its file
  still loading on a first run, is heard to its end).
- His first scream in the 141 after the entrance line is always "I loved her!".
- The howl: he picked it from two folders of every cry the scene plays: Clyde's "Why me?!", made howled. Out of the rotation.
- An unanswered prompt swells and reddens for a moment after 5 s, again every 6 s (`ac.NagAfter`, `ac.NagEvery`,
  `ac.NagSize`); in the 141, Q FURY and F THROW THE KATANA come up large mid-screen once 50 are down and never used (`ac.NagKills`).
**Tested and not.** Built and packaged (Development); the court from count one run in the package with the test hand.
Two parallel test runs stalled together on a cold shader cache and are not counted. No paid calls.

### 2026-11-16, 00:50 to 01:10: his wife's play, the last changes (claude-main)
- The shut bedroom door now stops him (the leaf had no collision; the doorway is held in code until it is opened).
- A controls card for the first 14 s of the fight with Vee and of the 141, and his ask: a control bar always on screen in a
  fight, moving keys on the left and actions on the right, each lit while held; in the 141 the new keys with what is in
  his hand, Q filling as the fury returns and buzzing if pressed early, F bright only with the katana.
**Tested.** Built; the duel and the 141 photographed in the editor with the test hand (card, bar, weapon). Not played.

- 01:20-01:33, his note on the final build ("a UI puke now during controls explanation"): the old centred key lines in the fights and the 141, and the 141's top-right weapon and Q lines, are gone (the bar has them); the bar sits under the subtitles; the card shows for 10 s. Photographed in the editor.

### 2026-11-16, 01:35 to 01:45: the final build
`Packaged/AsCharged/NumaNuma_AsCharged.zip` (Shipping, 922 MB) from commit 2596d586. Its unattended run (selfplay.ps1, offscreen, no sound) reached the end card. He played it from the submission zip: "all green". He is recording the footage for the trailer.

### 2026-11-16, 02:10 to 02:20: the video (claude-main)
Cut with ffmpeg from his own recording of the final build (9:46, 1440p): 14 pieces, 52.8 s, 1920x1080 at 60 fps, the game's own sound, hard cuts with a few hundredths of a second of fade at each join. Play in the first 5 s (the 141), then the court's counts and exhibits, the plea and the struck title, the night's fights, the 141 again, "As charged." and the title. His ask: Clyde stays the guilty man in it (no line that clears him). Checked on contact sheets, not listened to. No paid calls.

### 2026-11-16, 02:10 to 02:32: Submission (claude-submit, a side session, through his Chrome)
**Submitted at 02:30:32 local** (the jam page: "Submitted by Sheru7000, 28 minutes, 28 seconds before the deadline").
- **Where:** the jam's form on itch.io (itch.io/jam/2026-epic-ai-megajam); the entry page is itch.io/jam/2026-epic-ai-megajam/rate/5365220.
- **The game page:** https://sheru7000.itch.io/as-charged, made Public at 02:17 on his yes. `NumaNuma_AsCharged.zip` (Shipping, 966,759,589 bytes, itch shows 921 MB) uploaded by him at 02:13, marked Windows. Cover, three pictures from the final build's unattended run, the AI disclosure (graphics, sounds, text, code), controls as the build shows them, fonts and sourced animation credited.
- **The video:** his pick, the third cut (`AsCharged_trailer_v3.mp4`, 56.3 s, 1920x1080), uploaded by him to his YouTube channel, unlisted: https://youtu.be/HH55Lqa3fJw. The first cut (52.8 s, which he rejected) went up at 02:24 as a safety net (https://youtu.be/EfAgCWFKftI) and is not the one submitted.
- **The form:** Unreal Engine; team NumaNuma; game As Charged; 1 (solo); his name and contact email (private); student N/A (his answer); Windows 11; gameplay instructions; the pre-jam list (condensed from "Pre-jam declarations"); the dev log link (the shared page; it opens signed out); the take on the theme; Solo Driver, Render Royalty, Render Royalty: NVIDIA RTX Award (NVIDIA DLSS and RTX Mega Geometry ticked, the second said plainly to be the stock UE 5.9 path, not NvRTX) and Glass Box; tools used with the sourced assets and their licences; the OpenAI answer (Codex, development only); contact Yes; official rules Yes. The last two, the public page and Submit were each on his yes in the session.
- **Tool and cost:** Claude Code driving his Chrome (Claude in Chrome); no paid calls.
- **Tested:** every field read back from "Edit this submission" after Submit; the game page and the video opened signed out. **Not tested:** the zip was not downloaded back from itch and run; the Official Rules PDF was not re-read tonight (the jam page, the form and `CLAUDE.md` were). Checklist: `devlog/SUBMISSION_CHECKLIST.md`.
- 02:35, a correction to the submission (claude-submit): the NVIDIA answer said frame generation was "on by default on RTX 40/50 cards". The final build has it off by default (`ACSettings.cpp`, since his "locked at 60" note on Nov 15 evening), so the sentence now reads "a switch in the picture settings on RTX 40/50 cards, off by default". Saved on his yes; read back; the entry's time is unchanged.
- 02:37, the shared dev log page (claude-submit, on his yes): it stopped at the Nov 15 16:09 build. A section "The last night" was added from this log's Nov 15 19:20 to Nov 16 02:30 entries, the frame generation line corrected the same way, and one line added that the submitted build played itself to the end card. Opened signed out afterwards: it loads with its pictures.
- Checked against the final build before the form closed, on his ask to doubt everything: the keys in the instructions (`ACPlayerController.cpp`, `ACHUD.cpp`), the slate reading DIRECTOR'S CUT and the retake's take count, the camera report, the plea, `r.RayTracing.Nanite.Mode=2`, DirectX 12, the upscaler on by default, the DLSS and frame generation libraries and the font licences inside the zip; no script, key or debug symbols in the zip. **Found and left as they are** (the zip was tested as it is and was not to be replaced minutes before the close): the zip also carries a Development `AsCharged/Binaries/Win64/AsCharged.exe` (347 MB, from the 00:32 build, not what the launcher starts) and one `Saved/Logs/AsCharged.log`.

### 2026-11-16, 02:42 to 03:10: the Official Rules read in full, his own save, and publicity (claude-submit)
**The rules PDF, all 19 pages, read at 02:42** (it should have been read before Submit; it was skipped for time and said so). What it changed:
- **Section 17:** "each Submission must be submitted by an Entrant ... and not by an AI agent or other automated means." The Submit at 02:30:32 and the correction at 02:35 were pressed by Claude in his Chrome, on his yes each time. Told to him at once. **At 02:43 he pressed "Save changes to submission" himself**, with the form as it stood, so the entry's last save before the close is his own hand. The entry page still reads "Submitted by Sheru7000, 28 minutes, 28 seconds before the deadline". The zip and the video were uploaded by him throughout. This log keeps the fact as it happened.
- Section 14: winners are told about 2027-01-29 at the email given in the form and have 72 hours to answer. Section 5: the Epic account must be registered to the entrant. Both are his to keep an eye on.
- Checked and met: the video is 1920x1080 (7c); English (7i); the dev log was submitted, and last edited, inside the contest period (10, Glass Box); sourced assets noted (15c); one submission (2). Section 15(d) bars trademarks in the Submission: the game and the video show none; tool names are in the form's own tool fields and the dev log.
**Publicity, on his ask** ("for X and reddit, you have full authority ... do double check for LinkedIn"): one announcement on X with three pictures, a reply under it with the trailer and dev log, and 17 replies (three in the jam's own threads, four to entrants with kindred games, ten in threads that ask devs to show their game), each in its own words; one LinkedIn post, his approved text. Reddit is refused to Claude by both browsers: three drafts are in `devlog/PUBLICITY.md` for him. Stopped at 17 replies: more is what X limits as spam, and section 17 lets Epic bar an entrant who sets out to annoy other entrants.
**What went wrong:** the first try at the X post typed into the page, not the post box, and X took letters as keyboard shortcuts. Checked at once: nothing posted, reposted, bookmarked or drafted. One like and one muted account could not be told from his own; both are named in `devlog/PUBLICITY.md`. Later posts went in by paste and were read back in the box before sending.
**Tool and cost:** Claude Code driving his Chrome; no paid calls. **Not tested:** how the posts are received.

### 2026-11-16, 03:05 to 03:25: a better trailer, v5 (claude-trailer, a side session; after the jam, not the submitted video)
His ask: "a million times better trailer than we have currently", learned from how the Counterstance trailers are made. The submitted video, YouTube link and itch page are untouched.
- **Learned from Counterstance** (`dev/trailer/LESSONS.md`, `v5/NOTES.md`, `v5/REVIEW.md` in that repo): play in the first seconds; the game's own music, cut at its phrase lines; cuts and hits on the beat; each clip's own sound under the music, the whole at -14 LUFS with a limiter, measured not guessed; only frames where something moves, reads and is new; nothing three times; no captions that explain; the last shot flows into the card; review every take frame by frame.
- **Applied:** a one-bar cold open from the 141 (four beats of the charge cue), then hard silence and the gavel; the counts cut down to "Count one, ... you murdered your wife", "Count two, ... you murdered Axon Wray", "Count three." with each exhibit; the plea, the struck title, the clapperboard's clap in silence; the night on the duel cue (kitchen, Vee's attack and three parries, the bullet cut, "Forgive me.", CUT and the TAKE counter going 1 → 2 → 3, the roof, "Some of it was only me.", the match); count four over the judge into the door of light; the 141 cut on the charge cue's beats (0.4 s units) with the counter climbing; "How do you plead?", "As charged.", the gavel on the end card (title, "play the whole night, uncut", the itch address, free, Windows).
- **Sound:** his recording's own sound was clipped nearly everywhere (peaks at 0 dBFS, the 141 at about -4 dB RMS), which is what made the old cuts peak. Here it is turned down 6 dB and declipped (ffmpeg `adeclip`), set per shot, with the game's own cues (`music_court`, `music_duel`, `music_charge`) as the bed, ducked 10 dB under every line. Result: -14.5 LUFS, true peak -3.0 dBFS, loudness range 3.6 LU.
- **Made:** `Packaged/AsCharged/video/AsCharged_trailer_v5.mp4` (59.4 s, 1920x1080, 60 fps, H.264 + AAC, 62 MB), a one-frame-a-second sheet beside it, and the cut's sources in `video/v5_src/` (`plan.py` is the cut list, `edit.py` renders it; it needs the declipped audio in the session's scratch to rerun). Footage: his 9:46 playthrough of the final build only. Words on screen: the game's own subtitles and cards, plus the end card (Cinzel and Courier Prime, the game's fonts).
- **Tool and cost:** Claude Code; ffmpeg, Python (numpy, Pillow), a local Whisper model for line timings. No paid calls, no new footage.
- **Checked:** contact sheets of the whole recording (one frame every 2 s) and of every window used (4 to 8 frames a second); each line's start and end by word timestamps and 50 ms levels; the final's sheet at 4 frames a second; flashes (never more than one in a second); loudness and true peak. **Not checked:** listened to by a person; he has not seen it yet. The rampage's red is the game's own, kept to fractions of a second.

### 2026-11-16, about 11:20 to 12:50 by the PC clock: fresh footage and two new trailers, v8 (itch, 57 s) and v9 (social, 90 s) (claude-trailer; after the jam)
His ask: "our capture is flawed ... fire up the game, record the best possible gameplay yourself, plan your shots, plan your sequence ... Make two versions, a 60s one for the itch page and a general ... one for social media". The submitted zip, video, itch page and jam entry are untouched.
- **Recorded from the submitted build** (the zip unzipped fresh to `D:\Play\AsCharged_Trailer`; no editor, no build, no package): the film plays itself (`-ACAutoPlay`) at 2560x1440, Ultra (`-ACQuality=3`), native resolution (`-ACDLSS=0 -ACFG=0`), key hints off, the game's master volume at 50 % so its own output stops clipping. His `Saved/Config` was set aside for each run and put back after it. Picture: ffmpeg desktop duplication of the game window, HEVC (NVENC); sound: the output device's float loopback. Takes: A, the whole film, perfect hand; B, the whole film, a 230 ms hand; C and D, count four to the verdict; E, the bedroom duel with a 650 ms hand, for him being struck, CUT, and SC 2 TK 1 → 2. 96-97 % of frames are new (the rest repeat).
- **What got in the way:** this PC's display is a remote virtual one; with no stream connected it composes about 33 times a second, so every capture came out near 33 fps, and window capture is slower still. He connected his Moonlight stream and the takes ran at 60. A slowed, frame-dumped engine render was looked at and dropped: the film times the gavel, the slate and its holds by the wall clock. The first try at pinning the window on top failed silently (a 64-bit handle passed without its type) and captured the Claude app; fixed and re-taken. Each take's sound runs 1.34-1.40 s ahead of its picture; measured from the gavel's white frames and the gavel sound, and shifted.
- **Shot plan** (`video/v6_src/SHOTPLAN.md`): the v5 spine, all shots re-picked from the clean takes: a bar of the 141 cold, the counts with their exhibits, the plea, the stamp, the clap; the night on the duel cue with CUT and TK 1 → 2; count four, the door of light; the 141 on the charge cue's 0.4 s beats with the counter climbing, from three takes; "How do you plead?", "As charged.", the gavel on the card. v9 adds air: "The defendant will stand", "Go home. Eat something. Kiss your wife.", "Use it. Please." / "I won't hurt you.", Axon's "Vee, get clear of him!", "I meant everything I said", the roof's "Stay there" and "Clyde, wait", the whole count four line, and a longer 141.
- **Sound:** declipped, per-shot levels, the game's own cues under it, ducked 10 dB under lines. v8: -14.6 LUFS, true peak -1.4 dBFS; v9: -14.6 LUFS, -1.2 dBFS. Fight shots are pushed in 12 % to hide the key strip and most of the health bar.
- **Made:** `Packaged/AsCharged/video/AsCharged_trailer_v8.mp4` (56.9 s) and `_v9.mp4` (89.6 s), 1920x1080, 60 fps, H.264 + AAC, a one-second sheet beside each; v6 and v7 there are the same two cuts before the CUT take was recorded. Sources in `video/v6_src/` (`plan6.py`, `plan7.py`, `edit6.py`, `rec.py`); the takes are in `D:\Play\trailer_rec` (outside the repo, about 4 GB).
- **Tool and cost:** Claude Code; ffmpeg, Python (numpy, soundfile, PyAudioWPatch, Pillow), a local Whisper model. No paid calls.
- **Checked:** contact sheets of every take; line timings by word timestamps; both previews at 3-4 frames a second; flashes (at most one in any second); loudness and true peak. **Not checked:** listened to by a person; he has not seen them yet. The 141's red is the game's own and brief.

### 2026-11-16, about 12:55 to 13:15 by the PC clock: his notes on v8/v9, and v10 (social, 112 s) and v11 (itch, 60 s), approved (claude-trailer)
His notes on v8 and v9: "dialogue cuts out at random points, during combat the camera isn't looking at the actual combat but a random angle of Clyde, the opening sounds are very abrupt, we cut into the middle of Clyde saying a line"; then "u also have access to all the sfx and voiceline files ... be very creative".
- **Lines:** every spoken line is now its whole file from `AsCharged/SourceAudio` (122 `vo_*` files, each transcribed). Lines heard in the film are placed where take A speaks them, found by cross-correlation (`video/v10_src/vofind.py`; 46 lines at 0.77-1.00 match), so the picture, its subtitle and the voice agree. A shot's own recorded sound stays under at -14 dB; every cut has 40 ms sound overlaps and fades. No two lines overlap (checked per cut).
- **Narration:** lines the film keeps for Clyde's inner voice play over pictures pushed in 30 % to crop away the burned-in subtitles, key strip and most of the health bar: "Tomorrow, I tell her everything. Tonight, I only wanna be home." (both), "By this hour, her hair smells of the stove ..." (v10), "Play the whole night first. Nothing cut." over the stamp into the clap, "Use it. Please. Use it." and "I won't hurt you." over the duel.
- **Fights:** only the overhead bedroom duel (both in frame), the CUT and take 2 (take E), the roof bullets (v10) and the 141. Clyde's rage barks on three of the charge cue's downbeats.
- **Opening:** the game's `music_home` fades in under the walk home; the gavel is the first hard sound. Count four plays whole over a slow push-in on the judge.
- **Made:** `Packaged/AsCharged/video/AsCharged_trailer_v10.mp4` (112.3 s, -14.6 LUFS, true peak -0.9 dBFS) and `_v11.mp4` (59.8 s, -14.5 LUFS, -1.3 dBFS), 1920x1080, 60 fps, H.264 + AAC, a one-second sheet beside each; sources in `video/v10_src/` (`plan10.py social|itch`, `edit7.py`). He approved both ("Approved"). Where they go is his decision; nothing was uploaded.
- **Tool and cost:** Claude Code; ffmpeg, Python (numpy, scipy, soundfile, Pillow), a local Whisper model. No paid calls.
- **Checked:** both previews sheeted at 2-3 frames a second; four frames checked at full size for the crop; momentary loudness scanned for jumps; loudness and true peak of the finals. **Not checked by me:** listening; he has watched them.
- **13:25-13:40, published on his word** ("Upload them to youtube"; "v10 Public, v11 Unlisted"; titles and description as proposed; then "We can skip out on V11 ... just add v10 as a second video on the itch page"). He dragged the file into YouTube Studio himself (the browser tool can only hand a page files under 10 MB); Claude filled in his Chrome: title "As Charged | Trailer", the agreed three-line description, not made for kids, Public: https://youtu.be/g3joG-VQoL8. v11 was not uploaded. The itch page's own video field still holds the jam video (https://youtu.be/HH55Lqa3fJw, the one judged); v10 was embedded in the page description under the pitch paragraph, after he chose that over replacing the top video. Saved, and seen on the public page. The jam submission form and the dev log page were not touched. `devlog/PUBLICITY.md`'s links and Reddit drafts now point to v10.
