# Sound lane: what plays where (claude-sound, Nov 15). For the driver to import and wire.

All files are in `Handoff/sound/lane/wav/`, in the game's format (gen_sounds.py's): one-shots mono 48 kHz 16-bit, peak
-1 dBFS, silence trimmed; loops stereo 48 kHz 16-bit, peak -3 dBFS, the first 1.5 s cross-faded onto the end.
**To import:** copy them into `AsCharged/SourceAudio/`, run `import_audio.py` (it sets looping on `amb_*` only:
set `bLooping` on `neon_hum` and `water_run` by hand, or play them with `PlayHeld` and restart them), then
`sound_levels.py` for the gains. Made by `make_lane_sounds.py` (ElevenLabs sound effects v3 through fal, one take
each, $0.142 in all). Measured, not heard in the game: no clipping, no stray voices (whisper heard none), loop seams
within the files' own sample-to-sample movement.

Levels: `sound_levels.py` names each file's kind by its prefix. Two of these need a line there:
- `amb_street` should be **air** (-21) like `amb_roof` (open air, not a room's tone at -26): add it to
  `name in ("amb_roof", "amb_dream")`.
- `fire_take` should be **story** (-19) like `ignite`: add `"fire_take"` to the `("phone_ring", "ignite", ...)` tuple.
- The rest fall to **foley** (-24) by default, which is right for them.

| file | length | loop? | where | beat | when | level (kind) | loudest 400 ms as made |
|---|---|---|---|---|---|---|---|
| `amb_street` | 20.5 s | loop | the street, 2D | S4 | `Ambience(this, "amb_street", 0.8, 1.0)` from the street's first frame to the cut at the door | air -21 | -19.0 |
| `bus_away` | 8.0 s | one-shot | at the bus (3D, `From` = the bus) | S4 | the street's first second: doors hiss, the bus pulls off and fades | foley -24 | -13.4 |
| `neon_hum` | 6.5 s | loop | the small bar's neon sign (3D, short falloff, ~8 m) | S4 | always, while the street is up | foley -24 | -22.0 |
| `phone_hangup` | 0.18 s | one-shot | 2D, at Clyde | S4 | right after `vo_s_wont2` ("We won't.") | foley -24 | -15.5 |
| `vo_s_*` (10) | 0.7-5.3 s | one-shot | 2D | S4 | the call, below: voiced on his yes (Nov 15) | vo_ (its own, -19 LUFS) | - |
| `tap_on` | 1.5 s | one-shot | the wash (`Mark_BedWash`) | the wash (A10) | on "F wash", replaces `jug_pour` | foley -24 | -24.3 |
| `water_run` | 8.5 s | loop | the wash, 3D | the wash (A10) | from 0.4 s after `tap_on` until Vee's board creaks (StepIndex 1, 3.4 s), fade 0.3 s | foley -24 | -22.3 |
| `tap_off` | 1.4 s | one-shot | the wash | the wash (A10) | as `water_run` fades | foley -24 | -18.5 |
| `fire_take` | 4.3 s | one-shot | 2D | the fire (A12) | at `SetFire(true)`, beside or instead of `ignite`: wood and plaster give, the whoomph, flames | story -19 | -12.3 |
| `fire_walls` | 14.9 s | one-shot | 2D (or at the house) | the fire (A12) | at `SetFire(true)` too: rises 20 dB over 13 s, the fire climbing inside the house | foley -24 | -25.4 (its end) |

## Two places where the code and the brief disagree: read before wiring
1. **The fire (A12).** His note 43 says *no burning heard before the flame*. The brief asked for "crackle inside the
   walls before any flame is seen". Doing that brings back the thing he objected to. So **nothing here plays before
   `SetFire(true)`** (ACDirector.cpp, the `StepIndex == 2 && StepTime >= 2.4f` branch). At that moment play
   `fire_take` + `fire_walls`, and fade `amb_fire` in over about 8 s (`Ambience(this, "amb_fire", 0.8, 8.0)`, not
   0.6), so the roar grows out of the take instead of arriving full. Before the take the only sounds are the
   telephone and the match. Switch to restore the old: the two `Play` lines out, fade back to 0.6.
2. **The wash (A10).** The code says "a washstand has no tap" and plays `jug_pour` with `NS_Water`. His note asks for
   a tap and running water. That is set dressing as well as sound (a tap on the basin, the water from it, not from
   a jug): the driver's call. If the jug stays, `water_run` alone still works as the pour running on while he washes
   (play it instead of `jug_pour`, no tap sounds).

Footsteps and splashes too loud (the rest of A10) is the driver's mix (`sound_levels.py`), not in these files.

## The call (S4), voiced on his yes
Speech v4 through fal (`make_street_call.py`), one take each, $0.058. Clyde in Brian (his voice since "As charged"),
the handler in Daniel (used nowhere else), through a telephone filter (300-3400 Hz, compressed, a little grit; the
top over 3.6 kHz at -22 to -24 dB of the line). Mastered as every line in the game (`gen_sounds.master`: -19 LUFS,
peak under -1 dBFS). Four takes said their words twice; each was cut at the quietest point between the repeats.
Whisper hears every file say exactly its subtitle. Played as `Say(who, line)` with the subtitle, in this order, a gap
of about 0.6 s after a handler line and 0.4 s after Clyde's (his "I won't do it" gets 1.0 s before it). From the
first line to the hang-up: about 31 s. Start it 1.5 s after `bus_away`, while the player already walks.

| order | file | who | subtitle | length |
|---|---|---|---|---|
| 1 | `vo_s_offbus` | THE HANDLER | You're off the bus. Good. You've read it. | 2.68 s |
| 2 | `vo_s_read` | CLYDE | I read it. | 1.46 s |
| 3 | `vo_s_close` | THE HANDLER | Then you know why it's you. Nobody else gets that close. | 3.55 s |
| 4 | `vo_s_someone` | CLYDE | Find someone else. | 1.44 s |
| 5 | `vo_s_morning` | THE HANDLER | There is no one else. There's you, and there's tomorrow morning. | 4.16 s |
| 6 | `vo_s_wont` | CLYDE | I won't do it. No matter what. | 2.52 s |
| 7 | `vo_s_open` | THE HANDLER | "No matter what" is a big thing to say on an open street, Clyde. | 4.14 s |
| 8 | `vo_s_twice` | CLYDE | Then don't make me say it twice. | 2.02 s |
| 9 | `vo_s_wife` | THE HANDLER | Go home. Eat something. Kiss your wife. We'll talk when you've slept on it. | 5.32 s |
| 10 | `vo_s_wont2` | CLYDE | We won't. | 0.74 s |
| - | `phone_hangup` | - | (he cuts the call) | 0.18 s, 0.3 s after line 10 |

Built, measured and transcribed; not heard in the game, not played.
