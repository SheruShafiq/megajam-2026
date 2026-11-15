# Sound design, mixing, music and audio implementation for a third-person cinematic action game in Unreal Engine

Scope note for the reader. Sources fetched or searched this session are cited inline. Where a number comes from general craft knowledge and not from a fetched source, it sits under "Inferences" and is marked ESTIMATE (starting value to be tuned by ear, not a verified standard). Engine docs fetched were the live dev.epicgames.com pages, which the fetch showed as 5.9 pages for Audio Gameplay Volumes (Beta) and the MetaSounds index; other pages (submixes, concurrency, attenuation) carried no version label in the fetch. Older 4.26/4.27 API pages appeared in search and are flagged where used.

What exists in the project (read-only grep of `AsCharged/Source/AsCharged/ACSoundBank.cpp`, no other file read): sounds play through `UGameplayStatics::PlaySound2D` / `CreateSound2D` / `SpawnSoundAttached` with a per-name gain (`LevelFor`), pitch plus `PitchSpread`, and a runtime `USoundAttenuation` built in code for voices in a room (sphere shape extent 400 cm, `dBAttenuationAtMax` -12, `NaturalSound` distance model). Ducking is done with timers and `AdjustVolume`: music x0.32 (about -10 dB), room tone x0.45 (about -7 dB), effects x0.6 (about -4.5 dB) while a voiced line plays. No sound class, submix or concurrency asset is passed (`nullptr` in the 2D calls). So everything in sections 1 to 3 below that touches submixes, sound classes, concurrency and reverb is a net-new layer, and attenuation settings are the only spatial tool in use.

---

## 1. Mixing: loudness targets, buses and submixes, ducking and priority, state mixes, dynamic range, limiter

### Takeaway
Industry targets for games are about -24 LUFS integrated (home consoles, +/-2 LU) and -18 LUFS (portable), true peak at or below -1 dBTP, measured over 30+ minutes of representative play. In Unreal the mix is built from a submix graph (effects, sends, metering), a Dynamics Processor submix effect that accepts an external key (the real sidechain), Audio Modulation control bus mixes for state snapshots, and Sound Concurrency plus priority for importance culling.

### Cited Findings
- Audiokinetic's mastering guide lists console target -24 LUFS integrated (+/-2 LU), citing PlayStation recommendations as of Feb 2024, and -18 LUFS (+/-2 LU) for mobile or portable, max peak -1 dBTP, loudness range 20 LU — [Audiokinetic via search summary](https://audiokinetic.com/en/mastering-a-game-with-wwise-part1) (the page itself returned 403 on fetch; the figures are from the search tool's summary of it, so treat as second-hand)
- An ITU-R report states typical game loudness is -24 +/-2 LKFS for consoles and -18 +/-2 LKFS for portable devices — [ITU-R BS.2434](https://www.itu.int/dms_pub/itu-r/opb/rep/R-REP-BS.2434-2018-PDF-E.pdf) (via search summary)
- Sony's earliest public targets were -23 LUFS (PS3) and -18 LUFS (Vita), tolerance +/-2 LU; later moved to -24 — [Designing Sound, Sony interview](https://designingsound.org/2012/07/30/video-games-and-loudness-standards-interview-with-sonys-garry-taylor/) (via search summary)
- Measure over at least 30 minutes of representative gameplay, keep true peak no higher than -1 dBFS, graph momentary and short-term loudness over time to find problem moments; normalise at asset level and carry that consistency through submixes to the master. The IESD 2.0 guide uses -23 LUFS +/-2 per BS.1770-3. A fixed integrated target suits film more than games; a loudness range over a window is proposed as an alternative — [Designing Sound, Loudness in game audio](https://designingsound.org/2013/02/loudness-in-game-audio/)
- One secondary source claims GANG reference is -16 LUFS for mobile and handheld; unverified against the GANG document — flagged by the search summary; the GANG PDF is at [IESD Mix Ref Levels v03.02](https://www.audiogang.org/wp-content/uploads/2015/04/IESD-Mix-Ref-Levels-v03.02.pdf) (not opened)
- Submix facts: a submix is a DSP graph that runs continuously; one output, many inputs; an unconnected output goes to the Master Submix (Project Settings > Engine > Audio > Mix); Master Reverb Submix is set on the Sound Class (Send to Master Reverb Submix, Default 2D Reverb Send Amount); effects go in the Submix Effect Chain (Synthesis and DSP Effects plugin); Wet Level default 1.0, Dry Level default 0.0; Auto Disable and Auto Disable Time save CPU on silent submixes; Output Volume exists but Epic advises against using it for game volume mixing; Envelope Follower with Attack/Release, Start Envelope Following and Add Envelope Follower Delegate report per-channel amplitude — [Overview of Submixes](https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-submixes-in-unreal-engine)
- Master EQ Submix is set on the Sound Class under Legacy > Advanced and needs Output to Master EQ Submix enabled — same Overview of Submixes page
- Dynamics Processor submix effect has `KeySource` of type `ESubmixEffectDynamicsKeySource` (Default, External Audio Bus, Submix), `ExternalSubmix` active when KeySource is Submix, `External Audio Bus` modulates the input signal, and a key gain (labelled External Input Gain in newer docs) — [FSubmixEffectDynamicsProcessorSettings API](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/AudioMixer/FSubmixEffectDynamicsProcessorSe-) and [4.26 reference](https://docs.unrealengine.com/4.26/API/Runtime/AudioMixer/SubmixEffects/FSubmixEffectDynamicsProcessorSe-/index.html). No tutorial for wiring the external audio bus was found.
- Older forum threads say the submix compressor lacked a sidechain input and people built ducking from the envelope follower plus Blueprint; those threads predate the KeySource field — [forum thread](https://forums.unrealengine.com/t/sidechain-ducking-with-enevelope-follower-compressor/128231). Contradicted for newer engines by the API pages above.
- There is also a Submix Effect Multiband Compressor in the Synthesis plugin — [FSubmixEffectMultibandCompressor](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/Synthesis/FSubmixEffectMultibandCompressor-?lang=en-US) (listed in search results; settings not read)
- Audio Modulation: Control Bus Mixes change multiple Control Bus values at once, can share buses, support profiles saved to ini; only one instance of a given mix can be active; nodes are Activate/Deactivate Control Bus Mix, Set Control Bus Mix By Filter, and `set_global_bus_mix_value(world, bus, value, fade_time)` for a one-stage global mix; the plugin is disabled by default — [Modulation reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/audio-modulation-reference-guide-in-unreal-engine), [Quick start](https://dev.epicgames.com/documentation/en-us/unreal-engine/audio-modulation-quick-start-guide). Parameter Patch setup was not found.
- Concurrency: Max Count, Limit to Owner, Resolution Rule (Prevent New, Stop Oldest, Stop Farthest Then Prevent New, Stop Farthest Then Oldest, Stop Lowest Priority, Stop Quietest, Stop Lowest Priority Then Prevent New), Retrigger Time (s), Volume Scale / Scale Mode (Default, Distance, Priority) / Duck Time / Recover Time / Can Recover, Voice Steal Release Time (s). No defaults listed on the page — [Sound Concurrency reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/sound-concurrency-reference-guide). Python API shows default max_count 16 and rule Stop Farthest Then Oldest — [SoundConcurrencySettings](https://docs.unrealengine.com/5.0/en-US/PythonAPI/class/SoundConcurrencySettings.html) (5.0)
- Priority is 0 to 100, default 1.0, and also drives voice choice when the engine hits its global voice limit (secondary source) — [skills.sh ue-audio-system](https://skills.sh/quodsoler/unreal-engine-skills/ue-audio-system) (low authority); a reported bug says Voice Steal Release Time is ignored with priority-based rules — [UE-122403](https://issues.unrealengine.com/issue/UE-122403) (status unknown)
- Wwise-style HDR and snapshot ideas were not retrieved from a primary source this session.

### Inferences
- Build this bus tree (cost 2 to 4 hours; lifts Audio score most of anything here): Master -> [Music, SFX (-> Impacts, Weapons, Foley, UI), Voice, Ambience, ReverbSend]. Create `USoundSubmix` assets with the Overview-of-Submixes rules (no spaces in names), a SoundClass per kind pointing at the submix (class "Output to submix" is the routing), then a Dynamics Processor effect on Music and Ambience with KeySource = Submix and ExternalSubmix = Voice. Starting values, ESTIMATE: threshold -40 dBFS on the key, ratio 4 to 1 (Dynamics Processor uses ratio as 1/N), attack 20 to 40 ms, release 400 to 700 ms, key gain 0 dB, so the music dips 6 to 10 dB while a line plays. This replaces the hand-rolled timers in `ACSoundBank::Duck`, including for scenes beyond the one that has it.
- Master chain, ESTIMATE: gentle bus compressor on Master (2 to 1, threshold set so 2 to 3 dB of reduction on peaks, attack 30 ms, release 200 ms) then a limiter ceiling -1 dBFS; the Synthesis plugin includes a dynamics processor that can be set as a limiter (ratio high, attack under 5 ms). Check true-peak by measurement, not by eye; the jam deliverable is a Windows PC, so aim near -18 to -20 LUFS short-term average for fights and -24 for quiet scenes. This is a judgement: the cited -24 is a console number and Windows users listen on laptop speakers and headphones, so -20 to -18 integrated sits closer to what streaming-era PC players expect (unverified).
- Dialogue anchor, ESTIMATE: speech sits at the loudness every other kind is mixed against; the project's lines at about -15 dBFS loudest-400-ms are a fair anchor. Rule of thumb: music 6 to 10 dB under speech, room tone 15 to 20 under, effects peaks equal to or 3 dB above speech but never stacked on it.
- State mixes per scene (cost 1 to 2 hours): Control Bus Mix assets (CM_Court, CM_Kitchen, CM_Duel, CM_Roof, CM_Brawl, CM_Fire) each setting bus values for submix volumes and a low-pass on Ambience; call `Activate Control Bus Mix` from the director at beat changes, with a 0.5 to 2 s fade. This is a legitimate way to realise Wwise-style snapshots in Unreal. Note only one instance of a mix may be active, so use distinct mixes per scene and deactivate the previous.
- HDR audio (loudest sound defines the window, quieter sounds are culled below it): approximate with sound priority plus concurrency groups (Stop Lowest Priority) and with Concurrency `Volume Scale` (Scale Mode Priority, ~0.7 to 0.8 per newer sound, Duck Time 0.05, Recover Time 0.5 ESTIMATE) so a gunshot automatically ducks footsteps and cloth.
- Concurrency groups to make (cost 1 hour): Footsteps (max 4, Stop Farthest Then Oldest, Retrigger 0.08 s), Cloth/foley (max 3), Blows (max 6, Stop Lowest Priority), Gunfire (max 4, Prevent New not recommended: use Stop Oldest with Voice Steal Release 0.05), Crowd (max 6), Voice (max 2, Stop Lowest Priority so a story line never loses to a grunt; priority 80 for lines, 40 for grunts, 10 for feet; ESTIMATE).
- Dynamic range for laptop speakers: they lose bass below 150 to 200 Hz and clip when peaks are high. Provide a "Night/Speakers" mode as a Control Bus Mix that raises quiet layers 3 to 4 dB and drops peaks (compressor on Master, 3 to 1) and a simple high-pass at 120 Hz on the SFX bus; make the default something that already works on a laptop (the human plays on one). Cost 1 hour.

### Gaps
- Primary text of Sony ASWG-R001 and GANG reference not read; the -24 and -18 figures are second-hand through a search summary.
- No retrieved source states a game dialogue-anchor level, a recommended PC loudness target or a headphone-versus-speaker dynamic-range figure; PC target above is judgement.
- Parameter Patch and Control Bus workflow detail (how a bus drives a submix output volume or an effect parameter) not read; Epic's Modulation reference should be opened before building.
- Sound Class and Sound Mix (legacy) status in 5.9 not verified (fetch of the submix page noted Sound Class fields under Legacy > Advanced).

---

## 2. Impact design: layering, parry, blade on bullet, indoor versus outdoor gunfire, variation, slow motion, hitstop

### Takeaway
A convincing hit is 3 to 4 aligned layers (transient crack, body, low weight, optional sweetener) with the tail kept apart so the engine's reverb supplies the room; hitstop and sound are fired on the same frame with camera and visual feedback. Variation comes from several takes, small pitch and volume ranges and per-sound retrigger limits.

### Cited Findings
- Common impact stack: transient for the crack, body for weight, sub/low end for punch, tail for space; a strong body with no transient feels muffled and a sharp transient with no body feels thin; layers should be aligned on the same instant; keep dry sound separate from the environmental tail so the engine's reverb fits the level; shorten everything on high-repeat impacts — [Violet Recording, impact sounds](https://violetrecording.com/how-to-make-impact-sounds/) and the other low-authority tutorial pages the search returned
- A sweetener is the final detail layer, e.g. shell casing or mechanical element on a gunshot — [Splice, weapon sound design](https://splice.com/blog/?p=16617) (search summary)
- Hitstop is one of several effects fired together (freeze, camera shake, knockback, flash, sound); a 2D article suggests 2 to 3 frames at 60 fps for light attacks and a pre-hit whoosh, contact impact and tail timing scheme — [UE5 hit feedback note](https://uhiyama-lab.com/en/notes/ue/game-feel-hit-feedback/) (low authority)
- Pitch randomisation about +/-2 semitones and volume about +/-2 dB for footsteps in a MetaSound tutorial; larger shifts sound like pitch shifting — [Stray Spark MetaSounds guide](https://www.strayspark.studio/blog/metasounds-unreal-engine-complete-beginners-guide) (tutorial, low authority)
- Several figures in these tutorials (audio contributes 40 percent of impact satisfaction, a 108 dB peak figure) were flagged by the search as unverified; not used.

### Inferences
All numbers below are ESTIMATE, craft convention not a verified standard.
- Layer recipes (cost: 3 to 6 hours to build a full set from generated sources plus the existing library; lifts Fun, Gameplay, Audio):
  - Blade hit on body: transient (cloth/flesh slap with a tick, 2 to 5 ms) + body (leather or wet thud, 80 to 250 ms, lowpassed 4 kHz) + low thump (sine drop 120 to 60 Hz, 100 ms, -6 dB) + optional metal shing sweetener 6 to 10 kHz at -12 dB. Keep implied: no wet gore, since the project is Teen rated.
  - Parry (blade on blade): bright metal strike transient + ring (modal partial, 1.5 to 3 kHz, decay 300 to 800 ms) + low "tock" 150 Hz for weight; an exact parry adds a sweetener (short reversed swell 150 ms into the hit, plus -3 dB hi-shelf lift) so a perfect parry sounds different from a normal block; the lens punch already on exact parries in the project should be the same frame as the sound.
  - Blade cutting a bullet: supersonic crack/zip (2 to 5 kHz), a sharp "tink" with short ring, then a sliced whistle that splits in stereo; drop the bullet pass-by 100 ms earlier so the cut has an anticipation; add 40 to 60 ms of low-pass sweep on everything else (the "focus" effect) for slow-motion moments.
  - Gunshot outdoors versus indoors: outdoors, a sharp transient and a tail that is mostly thin, high-frequency slap echo (100 to 400 ms delay off distant surfaces, RT60 about 1 to 2.5 s, low wet); indoors, short pre-delay (5 to 15 ms), dense early reflections and a boxy tail RT60 0.4 to 1.2 s for a house; keep one dry gunshot and send it to the room reverb submix, with the tail not baked in.
- Repetition: three to five takes per blow type, no-repeat selection, pitch +/-3 to 6 percent (about +/-0.5 semitone for blows; +/-2 semitones for footsteps and cloth as cited), volume +/-1 to 2 dB, plus a random start offset of 0 to 10 ms on the body layer so phasing never repeats. In code the bank already has `PitchSpread`; add the multi-take selection (a `TArray<USoundBase*>` with a no-repeat index) rather than per-sound randomisation alone.
- Sound of slow motion: pitch down and low-pass the world but never the voice you want to stay clear; typical time-dilation grade: global pitch to about 0.6 to 0.8 of normal, a 1.5 kHz to 3 kHz low-pass shelf on SFX bus, music low-passed at 800 Hz to 1.5 kHz, a 1 to 2 Hz heartbeat or filtered low tone beneath, and the impact itself played at normal speed (a "reality hit" at the end). Do this with a Control Bus Mix (bus on low-pass frequency of a Submix Filter) so entry takes 80 ms and exit 300 ms.
- Sound of hitstop: during the freeze (50 to 120 ms), duck everything except the impact tail by 6 to 10 dB for the freeze length, hold a sustained high ring from the contact, and on release let a short air-gulp whoosh start. Silence of 1 to 3 frames before contact heightens impact (anticipation drop).
- Parameter hygiene: set per-sound Retrigger Time (concurrency) of 0.05 to 0.1 s to stop the same blow stacking when two events fire in one frame.

### Gaps
- No primary-source (GDC talk, studio blog) retrieved for impact layering or hitstop audio; the tutorial sites are low authority and the numbers are craft convention.
- No retrieved source for time-dilation audio treatments in shipped games.

---

## 3. Space: reverb per room, convolution, Audio Gameplay Volumes, occlusion, attenuation, spatialisation, room numbers

### Takeaway
Give each room its own reverb through Audio Gameplay Volumes (Reverb or Submix Override components), keep one dry source and send it to a reverb submix by distance, use attenuation air absorption and occlusion for distance and doors, and pick starting decay times by room size.

### Cited Findings
- Audio Gameplay Volumes (5.9 docs, marked Beta, "caution when shipping") have components Attenuation, Filter, Reverb (applies to all sounds when the listener enters), Submix Override (applies a Submix Effect Chain to a submix when the listener enters), Submix Send (routes sounds inside the volume to a submix); each has a Priority, used when the listener is inside several volumes; Primitive and Condition proxies give volume-like behaviour with no physical volume; processing moved to the audio thread; they replace the legacy Audio Volume — [Audio Gameplay Volumes overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/audio-gameplay-volumes-overview)
- Setup per the quick start: plugin disabled by default, enable under Plugins; Sound Class must have Enable Routing > Apply Ambient Volumes; route a Sound Class to the Master Reverb Submix with Default 2D Reverb Send Amount — [Quick start](https://dev.epicgames.com/documentation/unreal-engine/audio-gameplay-volumes-quick-start) (search summary)
- Older UE5.0-era forum post said the system lacked parity with legacy volumes (no Reverb Effect asset, no third-party spatialisation plugin reverb); the current quick start does use Reverb Effect assets so that may be outdated — [forum thread](https://forums.unrealengine.com/t/audio-gameplay-volumes/550196)
- Convolution reverb: Submix Effect Preset of class SubmixEffectConvolutionReverbPreset, with an Audio Impulse Response asset made from an imported wave (asset gets suffix _IR, has Normalization Volume Db and True Stereo option), options for hardware acceleration and channel format mixing; usable as master reverb submix or via submix send — [Convolution Reverb in Unreal Engine](https://dev.epicgames.com/documentation/unreal-engine/convolution-reverb-in-unreal-engine)
- Attenuation: distance curves Linear (default), Logarithmic, Inverse, Log Reverse, Natural Sound, Custom; shapes Sphere, Capsule, Box, Cone with Falloff Distance; Air Absorption (low-pass and high-pass cutoff min/max over a distance range, linear or custom, optional log frequency scaling; the page gives no numeric values); Occlusion (trace channel default Visibility, Occlusion Low Pass Filter Frequency, Occlusion Volume Attenuation, Interpolation Time, optional complex collision); Reverb Send by distance (Linear/Custom Curve/Manual with min/max send level and distance); Spatialization Panning (default) or Binaural (plugin set under Platforms > Audio > Spatialization Plugin, headphones); Non-Spatialized Radius; 3D Stereo Spread; Normalize 3D Stereo Sounds (-6 dB); Listener Focus with azimuths, distance and priority scales, volume attenuation — [Sound Attenuation in Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/sound-attenuation-in-unreal-engine)
- Reverb RT60 conventions: small room about 0.3 s (one source) versus room reverb 0.5 to 1.5 s (another), halls 1.5 to 5+ s, cathedral 5+ s; room pre-delay 0 to 20 ms, larger spaces longer; sources disagree on small rooms, treat as starting points — [iZotope reverb guide](https://www.izotope.com/en/learn/what-is-reverb) and [B&H Reverb 101](https://www.bhphotovideo.com/explora/pro-audio/tips-and-solutions/reverb-101) (via search summary; general audio production, not game-specific)

### Inferences
ESTIMATE values are starting points.
- Reverb per scene (cost 2 to 4 hours for the full set, 1 hour for the first two): a Reverb Effect asset or an algorithmic submix reverb per space, attached by an Audio Gameplay Volume with a Reverb component (one volume per room, priority by smallest-wins, e.g. bedroom 30, house 10). Starting numbers: kitchen (hard, small) decay 0.5 to 0.8 s, pre-delay 3 to 8 ms, wet -22 to -18 dB relative, high-frequency damping moderate; stair (narrow hard) 0.9 to 1.2 s with flutter; bedroom (soft furnishing) 0.3 to 0.5 s, wet -26 dB; court (large marble hall) 1.8 to 2.8 s, pre-delay 25 to 40 ms, wet -16 dB, plus a gallery murmur; roof (open air) almost no reverb but one or two slap echoes at 120 to 350 ms off nearby buildings, wet -24 dB; brawl hall 1.4 to 2.0 s; burning house 0.8 to 1.2 s with roar masking the tail. If using convolution, pick IRs from free CC0 sets (log the licence in Sourced assets per the project rules) and trim to the above decay.
- Convolution versus algorithmic: convolution reads as real but costs CPU and memory (the effect has a hardware acceleration option); with six rooms only one convolution should be live at a time; algorithmic is fine for most. Keep that unmeasured claim as a hypothesis: test on the laptop.
- Because the beta label, test Audio Gameplay Volumes in a Shipping package before relying on them; fallback is to set reverb from `ACDirector` on a beat change (set the Master Reverb Submix's effect chain or activate a Control Bus Mix), which is not subject to the beta risk.
- Door and wall occlusion (cost 30 to 60 minutes): set Enable Occlusion on the attenuation asset of spatialised sounds, Occlusion Low Pass Filter Frequency 800 to 1,500 Hz, Occlusion Volume Attenuation -6 to -9 dB, Interpolation Time 0.2 to 0.4 s; occlusion needs actors that block the trace channel (the scene is script-built so confirm collisions exist). A cheaper approach with the same payoff: Audio Gameplay Volume Filter and Attenuation components for the hall brawl heard through a door.
- Air absorption: Min Distance 500 cm, Max Distance 4,000 cm, Low Pass Cutoff Max (far) around 6,000 to 8,000 Hz, near 20,000 Hz; log scaling on. ESTIMATE.
- Attenuation curves that work: Natural Sound for voices and gunfire (project already uses it), Inner radius 300 to 500 cm for a speaking voice, Falloff 1,500 to 3,000 cm; for footsteps inner 100, falloff 1,200 so they never cross rooms; Reverb Send Linear from min 0.1 at 300 cm to max 0.6 at 3,000 cm so distant sounds are wetter. A source at distance should lose high frequencies and gain relative reverb; both are in the attenuation asset.
- Binaural: only worth it if the build offers a headphones toggle; Unreal's built-in spatialiser requires a plugin selection and headphones, and Panning is the right default for laptop speakers. Do not default to Binaural.
- Early reflections: a short (5 to 15 ms) multitap or the early part of an IR does more for "this is a room" than long decay. For the bedroom duel, add a very short, dark reverb to blades so the clangs sit in a small space.

### Gaps
- Reverb Effect asset fields (Decay Time, Density, Diffusion, Gain, Air Absorption, Reflections Delay) were not read; confirm in the editor.
- No game-specific source for RT60 targets per room type was found; numbers above are music-production conventions plus craft guesses.
- Audio Gameplay Volume property detail (fade times, send levels) not documented on the fetched page.

---

## 4. Ambience: beds, spot emitters, rain, room tone, fire, crowd, tension in a quiet house

### Takeaway
Layer a quiet continuous bed per room with randomised one-shot spot emitters and a slowly changing parameter, and let silence and small unexplained sounds carry tension; the fire is a loop whose layers and filter follow a growth parameter.

### Cited Findings
- Murch's "womb tone" idea: a continuous rich low-level sound bed gives film a sense of presence; his essay on "Dense Clarity - Clear Density" argues that apparent simplicity can need many tracks and complexity can rely on few well-chosen ones — [Designing Sound, Murch summary](https://designingsound.org/2009/10/15/walter-murch-special-womb-tone-and-dense-clarityclear-density/)
- MetaSounds Templates Quick Start covers procedural ambient layers, randomised weapon fire and footsteps with effects — [MetaSounds documentation index](https://dev.epicgames.com/documentation/en-us/unreal-engine/metasounds-in-unreal-engine)
- Submix Auto Disable and Auto Disable Time reduce CPU on silent submixes — [Overview of Submixes](https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-submixes-in-unreal-engine)

### Inferences
No source retrieved for the following; craft knowledge, ESTIMATE.
- Beds (cost 1 to 2 hours): one stereo or quad loop per room, 30 to 90 s, crossfaded loop points; level about -26 dBFS (the project's room tone figure); add 1 to 3 spot layers on random timers (see MetaSound pattern below).
- House after rain: continuous distant drip loop panned off-centre, a gutter trickle on a window-side 3D emitter with low-pass 4 kHz, random single big drips every 4 to 15 s with 3 to 5 variations and pitch +/-5 percent, wind gusts every 20 to 40 s; rain on glass as a low-pass bed coming through the kitchen window only, with its low-pass opening near the window.
- Kitchen: clock tick as a 3D emitter with a loop and a very slight pitch wobble; tap drip every 2 to 5 s irregularly; stove as a faint gas hiss and pilot tick. Make the clock tick lose its steady rhythm (dropped beat, doubled beat) at story moments: a cheap, strong way to mark a "cut" in time for the theme.
- Tension in a quiet house: keep the bed low and let a high-pass low rumble swell under it 3 to 5 dB over 30 s; add unexplained single sounds (a board settling, a distant door) at random intervals but never when the player is fighting; remove the tick or the room tone for 1 to 2 seconds before a reveal (the "air pulled out" cue).
- Fire that grows: one MetaSound taking a `Intensity` float (0 to 1) that crossfades three layers (crackle 3 to 5 kHz at low intensity, roar mid 200 to 800 Hz, rush low 60 to 150 Hz), raises low-pass cutoff from 3 kHz to 12 kHz, adds random wood-crack and glass-burst one-shots by intensity-driven rate (0.2 to 4 per second), and ducks other ambience by 6 to 8 dB; drive Intensity from the same variable that sets the fire's visual scale.
- Crowd that reacts: 3 loop layers (murmur, shuffle and cough, gasp/outcry stingers) in a gallery submix with intensity bus; murmur drops 6 dB before a line and swells after; gasp stingers on events (a gavel, a revelation); crowd's own low-pass lowers to simulate listener attention on the speaker. The project's court gallery was already pulled down 8 to 10 dB; layering and reaction is the next step.
- Performance: use virtualisation (default behaviour for ambient sounds) and Concurrency groups to keep ambient voices low (max 8 to 12 total).

### Gaps
- No retrieved game audio source for rain ambience, fire audio or crowd-reaction design; this section is mostly craft convention.

---

## 5. Music: adaptive methods, Quartz, silence, scoring conventions, mixing under speech

### Takeaway
Use vertical layering (stems faded together) for the duels and brawl, horizontal switching only at bar boundaries via Quartz, stingers for story beats, and silence as a deliberate tool; music ducks under speech through the submix sidechain.

### Cited Findings
- Vertical layering stacks synchronised stems faded in or out; horizontal resequencing switches cues at beat or bar boundaries; stingers are short phrases laid over music and should not clash with the key; most games combine all three; memory cost of loading all layers matters — [Audiokinetic, interactive music](https://www.audiokinetic.com/en/blog/how-to-use-interactive-music-to-score-gameplay/) (via search summary)
- Quartz is a Blueprint-exposed scheduling system that fixes timing between game, audio logic and the audio render thread to give sample-accurate playback, so sounds can start on a bar or beat; clock handle exposes beat progress and quantised event delegates — [Quartz API pages](https://docs.unrealengine.com/PythonAPI/class/QuartzClockHandle.html), [Quartz quick start (JP)](https://dev.epicgames.com/documentation/ja-jp/unreal-engine/quartz-quick-start), [forum thread](https://forums.unrealengine.com/t/playing-an-audio-clip-in-time-with-music/153116)
- Known Quartz pain point: syncing two equal-length loops without waiting for the loop boundary is awkward — [forum thread](https://forums.unrealengine.com/t/quartz-api-doesnt-allow-adjusting-start-time-when-pulled-from-queue/2546497) (summary)
- Third-party plugins using Quartz (Conductor, Elys Music Engine, BeatSync Toolkit without Quartz) exist; not recommended here (rule: no extra software, and the jam wants own work) — [Elys](https://forums.unrealengine.com/t/elys-music-engine-layer-based-music-system-with-dynamic-transitions/2699701), [Conductor](https://forums.unrealengine.com/t/sandwich-cake-studios-conductor-music-system/2463281/1)
- Epic has a guide to procedural music with MetaSounds — [Creating Procedural Music with MetaSounds](https://dev.epicgames.com/documentation/unreal-engine/creating-procedural-music-with-metasounds?lang=ja) (index entry)
- Search found nothing sourced on silence as a technique or film-score conventions for duel versus brawl versus grief.

### Inferences
ESTIMATE / craft convention.
- Quartz transitions (cost 3 to 6 hours including cutting stems on a tempo grid): requires every cue to share a tempo and bar length; create a Quartz clock at game start (`UQuartzSubsystem::CreateNewClock`, set tempo, e.g. 90 BPM, time signature 4/4), play stems with `PlayQuantized` on bar boundaries and use a `QuantizationBoundary` of Bar for transitions. With generated music the tempo is usually not constant, so unless the tracks are made to a grid, Quartz will not hold; the cheaper alternative is equal-power crossfades of 1.5 to 3 s hidden by an impact or a cut, which is how most jam games do it.
- Layer plan for a 5 to 10 minute game: each fight is two stems (sustained bed, percussion) plus one stinger; intensity bus rises with enemy count or health; kill percussion on a parry window for 1 beat (the break before the exact parry).
- Duel versus brawl versus grief, craft convention: knife duel in a small room, sparse, low strings or a single bowed or struck tone, ticking pulse, silence between exchanges; roof gun duel, wide and open, a slow build with a sustained high tone and a drum hit when the bullet is cut; hall brawl in black and white, driving rhythm, low drums, percussive hits on beat; house fire and grief, a slow melody, the music enters only after the fight sounds fall out (sound goes quiet first), a single instrument, no drums. The earlier duel music being "wrong" suggests its tempo and density were too busy: reduce note density, keep pulse under 70 BPM for the bedroom.
- Silence: cut music entirely 1 to 2 s before the verdict or a key line, let room tone (not music) carry; resume with a stinger; after a fight end drop to ambience, keep the heartbeat or blood-rush as a transition. Cost: minutes, lifts Audio and Theme.
- Mixing music under speech: the submix sidechain (section 1), plus a mid-range EQ cut on the music bus (about -3 dB at 1 to 3 kHz, Q 1) while a line is playing, which keeps the music loud but clears the vocal band; far more transparent than just turning the music down 10 dB.

### Gaps
- No primary source on silence or on film-music conventions was retrieved; the section above is craft knowledge and should be checked by ear.
- Quartz official English documentation (Overview, Quick Start) was not read in full this session.
- No test whether Quartz works inside a Shipping build on this preview engine.

---

## 6. Voice: processing generated speech, courtroom and memory sound, radio filter, loudness consistency, subtitles

### Takeaway
Generated speech needs consistent level, a tidy low end, tamed sibilance, and then a different space per scene (dry and close for the court, bandwidth-limited and wet for memory, narrow for radio); subtitles and captions are a cheap accessibility win.

### Cited Findings
- Subtitles are text of speech, captions also include non-speech audio and directional cues — [Xbox Accessibility Guidelines](https://devdocs.xbox.com/gaming/accessibility/xbox-accessibility-guidelines/104)
- Speaker names should be shown as text, not by colour alone; a larger minimum default size is recommended (one expert suggests at least 46 px at 1080p); background box with adjustable opacity, contrast ratio 4.5:1 for normal text; give control of size, colour, background and speaker names — [80.lv subtitles guide](https://80.lv/articles/10-golden-rules-on-subtitles-for-games), [Unity accessibility basics](https://unity.com/blog/video-game-accessibility-basics), [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/?p=3265)
- Sound class and attenuation settings: Natural Sound distance model and a sound attenuation shape suited to voices exist (project already uses them). Attenuation Focus and Non-Spatialized Radius help voices stay centred when near — [Sound Attenuation](https://dev.epicgames.com/documentation/en-us/unreal-engine/sound-attenuation-in-unreal-engine)
- No source retrieved on de-essing, EQ or compressor settings for generated speech.

### Inferences
ESTIMATE / craft convention. Do the offline processing in a script (ffmpeg or Python, not shipped), since the rule says no extra software at runtime.
- Cleanup chain for each generated line (cost 1 to 2 hours once, scripted): high-pass 80 to 100 Hz; de-ess 5 to 8 kHz (-3 to -6 dB on peaks; ffmpeg `deesser` or a notch plus dynamic EQ); light compression 2 to 3 to 1, attack 10 ms, release 100 ms, 2 to 4 dB gain reduction; normalise each line to the same loudness (e.g. -16 LUFS short-term, matching the project's -15 dBFS peak approach) so no line jumps; trim silence and add 30 to 60 ms of room-tone fade in and out to hide cuts.
- Courtroom: close, dry, slightly bright, with the court reverb (RT60 about 2 s, pre-delay 30 ms, wet about -16 dB) so the judge sounds like a big hard room; the gallery murmur ducks 4 to 6 dB under speech. The three "cuts" shown in court can be told apart by sound: the prosecution's version slightly narrow band (high-pass 200 Hz, low-pass 6 kHz), cooler and more reverb ("recorded record"); the uncut night is full-band, dry, intimate.
- Memory sound: low-pass at 3 to 4 kHz with a slow modulated chorus (0.3 Hz depth 3 ms), reverb RT60 1.5 s at -12 dB wet with 60 ms pre-delay, a touch of tape-wow pitch wobble (+/- 8 cents), and the room tone changed to a drone; snap back to dry when the scene returns to "reality".
- Radio or telephone: band-pass 300 to 3,400 Hz, light distortion (soft clip), 1 to 2 percent noise at -30 dB, compressor 6 to 1; do it as a Submix Effect Chain (EQ plus dynamics) on a "Radio" submix that a MetaSound or the voice player routes to, so the effect is switched by routing, not by rendering a new file.
- Distance and room placement: the project's attenuation (Natural Sound, 400 cm inner, -12 dB at max) is a reasonable base; add air absorption and a reverb send rising with distance (section 3) so a voice behind a door sounds like it is behind a door.
- Subtitles (cost 1 to 3 hours): speaker name as text prefix, default 40 to 46 px at 1080p, semi-opaque box (about 60 percent), scalable, on by default for a jam entry (judges often play muted); caption non-speech story sounds in brackets ("[a clock ticks]", "[glass breaks]"), which the brief already calls stage directions.

### Gaps
- No primary source on mastering generated speech; the chain is standard dialogue-editing practice, not a retrieved document.
- Unreal's built-in subtitle system settings (Sound Wave subtitle priority, duration) were not read; the project may already have its own subtitle widget.

---

## 7. Foley and movement: footsteps, cloth, weapon handling, level against speech and impacts

### Takeaway
Foley sits well below speech and impacts (project figures: feet -24 dBFS loudest-400-ms, blows -19, speech -15); surface and gait variation come from physical material, a multi-take pool per surface, and a speed-driven volume and pitch, ideally in a MetaSound.

### Cited Findings
- Footstep recipe: Random Get of wave assets feeding a Wave Player, small random pitch (about +/- 2 semitones), speed value scaling pitch; warning that big shifts sound like pitch shifting — [Stray Spark MetaSounds guide](https://www.strayspark.studio/blog/metasounds-unreal-engine-complete-beginners-guide) (low authority)
- Random Get has a No Repeats option and a Reset trigger and optional weights; one user reported repeats with a WaveAsset array — [uhiyama-lab MetaSounds basics](https://uhiyama-lab.com/en/notes/ue/metasounds-basics/), [forum thread](https://forums.unrealengine.com/t/metasounds-randomget-waveasset-array-no-repeat-issues/714710)
- The MetaSounds Templates Quick Start includes a procedural footsteps example — [MetaSounds index](https://dev.epicgames.com/documentation/en-us/unreal-engine/metasounds-in-unreal-engine)
- No retrieved source for how loud movement should sit relative to speech and impacts.

### Inferences
ESTIMATE / craft convention.
- Level ladder at the listener, loudest 400 ms: grunts and blows -19, steps -24 (project, already measured), cloth rustle -30 to -28, weapon handling (draw, holster, sheath) -26 to -22, floor creak accents -22. Running steps +3 to +5 dB above walking, crouch -6 dB; ducking by speech 4 dB (project has this at x0.6) is adequate.
- Surface and gait (cost 2 to 4 hours): the house has kitchen tile, stair wood, bedroom carpet or boards, roof tar and gravel, hall stone; each needs 4 to 6 takes of two kinds (heel, toe) with surface chosen by a physical-material line trace under the foot (`UPhysicalMaterial` and a surface type in C++; the map is script-built so assign materials in `make_sets.py` or by zone). If material tracing is too much, choose the surface by named zone from the director.
- Wet shoes after rain: add a wet squelch layer at -6 dB relative for the first 30 s inside; footprints sounds fade to dry. Cheap but readable story detail.
- Make steps matter: silence them to near zero during a stealth or dread moment so the player's own steps are the loudest thing (the "footsteps too loud" complaint is mostly level and repetition; first fix is a further -3 to -4 dB and a high-shelf cut at 3 kHz on the step bus).
- Cloth: one looped movement rustle whose volume follows velocity (0 at standstill) and one-shots on arm swings, keep 25 to 30 dB under speech peaks. Weapon handling: knife sheath/grip, pistol rack, each unique and quiet but near-field (non-spatialised radius small).
- Do footsteps in a MetaSound (cost 1 to 2 hours): inputs Surface (int), Speed (float), Trigger; Random Get per surface with No Repeats, random pitch +/- 2 semitones and volume +/- 2 dB, speed to low-pass cutoff (8 kHz at run, 4 kHz at walk). Call `UAudioComponent::SetFloatParameter` / `SetIntParameter` / `SetTriggerParameter` from C++ (the AudioParameter API; check the exact signatures in the 5.9 headers).

### Gaps
- No retrieved game source gives movement-to-speech level ratios.
- Whether this project's characters have animation notifies for footsteps (and so can trigger a MetaSound per step) not checked.

---

## 8. Feedback, telegraph cues and accessibility

### Takeaway
A fight that is read by ear needs a distinct sound for every state change the player can act on (attacker commits, parry window, exact parry, miss, hit, death) and each must have a visual counterpart so deaf and muted players can play.

### Cited Findings
- Xbox guidance: captions should cover audio cues that inform gameplay such as gunfire and footsteps; two tools for deaf accessibility are subtitles/captions and visual cues — [Xbox Accessibility Guidelines](https://devdocs.xbox.com/gaming/accessibility/xbox-accessibility-guidelines/104), [Game Developer, deaf accessibility](https://gamedeveloper.com/audio/deaf-accessibility-in-video-games) (search summary)
- Customisation of size, colour, background, transparency and speaker names is the consensus — [80.lv](https://80.lv/articles/10-golden-rules-on-subtitles-for-games)
- Unreal attenuation Focus settings let sounds in front of the listener be louder or higher priority — [Sound Attenuation](https://dev.epicgames.com/documentation/en-us/unreal-engine/sound-attenuation-in-unreal-engine)
- No retrieved source on telegraph audio design or timing windows.

### Inferences
ESTIMATE.
- Telegraph cue (cost 1 to 2 hours): a short rising sound (a thin 400 ms riser or blade scrape), unique per attacker type, starting 200 to 300 ms before the blow lands, on the Voice-priority concurrency group so it is never culled, and panned to the attacker's side; with the visible tell flare already in the project this is the matching audio half. Make the parry window audible with a soft "tick" at its opening and the exact-parry sweetener (section 2); a miss gets a duller, lower "whiff" so the player learns by contrast.
- Interface sounds: -28 dBFS (project figure), 50 to 150 ms, no reverb, one distinct sound per action (select, confirm, back, subtitle toggle), played non-spatialised; do not ship UI sounds that match a game cue.
- Accessibility options worth a day: a Mono audio toggle (set the Master Submix to downmix, or play 3D sounds at non-spatialised radius large enough to centre), a "Captions for effects" toggle for the stage directions, a subtitles-on default, a "Night mode" dynamic range squeeze (section 1), and per-bus volume sliders for Music, Voice, Effects (cost 1 to 2 hours; the human's judges include Audio and Fun, and accessibility reads as polish).

### Gaps
- No retrieved source on telegraph timing or on how loud and long a cue should be; derived from the project's own tell design.

---

## 9. MetaSounds and Unreal audio pitfalls (Shipping, streaming, voices, threads)

### Takeaway
MetaSounds fit procedural variation and gameplay parameters (footsteps, fire, rain, drips); pitfalls are stream caching being labelled experimental, voice and concurrency limits, and MetaSound count issues reported in forums.

### Cited Findings
- MetaSounds is described as the next generation sound source system; docs cover Quick Start, Templates Quick Start, Procedural Music, Pages (scaling playback performance), Builder API, reference and function nodes, WaveTables — [MetaSounds index](https://dev.epicgames.com/documentation/en-us/unreal-engine/metasounds-in-unreal-engine)
- Random Get: Next trigger picks an element, No Repeats, Reset, optional weights — [uhiyama-lab](https://uhiyama-lab.com/en/notes/ue/metasounds-basics/); drive parameters from outside via UAudioComponent Set*Parameter (`FAudioParameter` replaced the deprecated `FAudioComponentParam`) — [skills reference](https://skillsmp.com/skills/kevinpbuckley-unreal-engine-skills-skills-core-audio-and-metasounds-skill-md) (low authority, verify in headers)
- Forum report: "Metasound stop working at all or stuck when too many" — [forum thread](https://forums.unrealengine.com/t/metasound-stop-working-at-all-or-stuck-when-too-many/2321014) (content not read)
- Stream caching: configured under Platforms > Windows > Audio, written to the platform's Engine ini; labelled "Use Stream Caching (Experimental)"; Max Cache Size is a memory ceiling for compressed audio; Max Chunk Size Override; small cache values (8 MB or less) shrink cooked chunks; console variable `au.streamcaching.StreamCacheSizeOverrideMB` overrides cache size (third-party wiki, UE 5.4); per-platform Compression Overrides and a Compression Quality Modifier — [Audio stream caching overview](https://dev.epicgames.com/documentation/unreal-engine/an-overview-of-audio-stream-caching-in-unreal-engine), [Platform audio settings](https://dev.epicgames.com/documentation/unreal-engine/platform-audio-settings-in-unreal-engine), [UE 5.4 cvar wiki](https://indxzero.github.io/ue544cvarwiki/articles/au.streamcaching.streamcachesizeoverridemb)
- A forum thread from UE 4.25 suggests priming only time-critical sounds because priming everything can exhaust the cache — [forum thread](https://forums.unrealengine.com/t/ue4-25-audio-engine-bugs-update-from-4-22-need-help/143391) (old and anecdotal)
- Submix Auto Disable saves CPU — [Overview of Submixes](https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-submixes-in-unreal-engine)

### Inferences
ESTIMATE; verify in a packaged run, as the project's own rule says the editor is not the package.
- Patterns worth knowing: (1) Random Get + Wave Player + random float pitch for any repeated sound; (2) a looping bed with a Trigger Repeat of randomised period (Random Float into a Trigger Delay) firing one-shots into a mixer for drips and creaks; (3) an Intensity float into crossfade gains plus a low-pass filter for fire, rain and crowd; (4) an input trigger "OnPlay" that starts an ADSR for a swell; (5) a MetaSound Preset per variant so one graph serves several surfaces. Cost 1 to 3 hours per graph, with an hour to learn.
- Shipping pitfalls to test in the package: (a) first play of a sound hitching because it is streamed from disk: for short effects, mark "Force Inline" / keep in memory (Sound Wave's loading behaviour), or prime; for a 5 to 10 minute game the whole audio set is small enough that Stream Caching can be left off and sounds loaded in memory (decompress on load for short SFX, Ogg/Bink or ADPCM for long music; Compression Quality 40 to 60 for music, ADPCM or PCM for blows to keep transients crisp), and that avoids the experimental feature; (b) voice limit: default max channels is 32 in many configs (ESTIMATE, set `MaxChannels` under Audio settings to 48 to 64 for a game with fire, crowd and fights) and concurrency groups prevent the "cut sound at load" feeling; (c) audio device not ready at start-up so first lines cut: play a silent warm-up sound during the loading beat; (d) a MetaSound that is compiled the first time it plays can hitch, so pre-play each at volume 0 during load; (e) audio thread hitches when many `SpawnSoundAttached` calls fire in one frame; use pooled audio components and concurrency Retrigger Time.
- The project calls `NewObject<USoundAttenuation>` at runtime (static pointer, GC-rooting not verified in the file read); in a Shipping build with a GC pass a non-rooted transient object can be collected: add `AddToRoot()` or make it a `UPROPERTY` member. Flag for the code owner to check. (Observation of one line; not a confirmed bug.)
- Packaged runs have no console, so `ac.*` variables are not tunable; consider command-line or ini switches for the loudness gains in the package.

### Gaps
- Epic's Stream Caching page content and current "experimental" status in 5.9 not read in full; the "experimental" label is from a search summary of the settings text.
- Whether Opus or Bink are enabled on Windows in 5.9 not found.
- Default max audio channels in 5.9 not retrieved.
- The cause of the MetaSound "stuck when too many" thread not read.

---

## 10. Film sound ideas that carry "Director's Cut"

### Takeaway
Different mixes of the same event, subjective sound, J and L cuts, and diegetic-to-score transitions are the sound grammar of film editing, which makes them a direct audio expression of the theme.

### Cited Findings
- Murch's "Dense Clarity - Clear Density" and the "two and a half" element idea: at any moment an audience can follow only about two and a half thematic sound elements, derived from the helicopter sequence in Apocalypse Now, where stacking groups gave density without clarity; one student source says five layers, a probable different framing — [Designing Sound](https://designingsound.org/2009/10/15/walter-murch-special-womb-tone-and-dense-clarityclear-density/), [Wright on Film](https://wrightonfilm.com/2010/10/28/rules-and-anarchy/), [NPR interview 2005](https://www.nhpr.org/2005-11-08/behind-the-scenes-with-film-editor-walter-murch) (via search summaries; the essay itself not opened)
- Murch's womb tone: sound is the first sense to develop, and an ever-present low bed is part of film presence — [Designing Sound](https://designingsound.org/2009/10/15/walter-murch-special-womb-tone-and-dense-clarityclear-density/)
- No source on J and L cuts, subjective sound or diegetic-to-score handoffs was retrieved.

### Inferences
Craft convention and design suggestions, not sourced.
- Three mixes of one scene (cost 2 to 4 hours using Control Bus Mixes and routing): the court's prosecution cut is mixed "as a record" (narrow band, close, dry, no room tone, a hard foley emphasis on the accusing sounds, a low hum under); the defence cut warmer with room tone and soft foley; the uncut night full-range with everything the court omitted (ambience, distant sounds, the clock, the rain). The player hears that the court's version is missing sound, which shows the theme without a word. Make the silence of the court's version deliberate: the same event with the room tone removed.
- Subjective sound: when a character is hit or enraged, low-pass the world, add a high tinnitus tone (3 to 6 kHz sine, -30 dB) fading over 2 s, bring the heartbeat up; keep it under 2 to 3 s and ducking over speech. When the player parries exactly, a 150 ms filter dip makes it feel earned.
- J and L cuts: let the next scene's audio start 0.5 to 1.5 s before the picture (J) and the previous scene's audio carry over after the cut (L): the rain bed from the house under the court's closing line, the court's gavel echo over the first kitchen shot. In code, crossfade two Ambience beds with a 1 to 2 s overlap around the director's beat change instead of cutting at the same time as the picture. Cost: 1 to 2 hours across the beats; lifts Theme and Audio.
- Diegetic to score: let a source in the world (clock tick, a hum, the fire roar) become the music's pulse or drone: tune the room tone to the key of the next music cue, and cross-fade the cue in under the room tone before the diegetic sound drops out; the reverse for the final end card (score fades to the clock). Also use a "record needle" device for the court: show footage cut with a sound of tape or scrub when the judge rewinds a "cut" so the audio visibly marks the edit.
- The "two and a half" limit as a mix rule: in a fight allow at most about two and a half distinct things competing at once in the same band (blows, voices, music); everything else must duck. This also matches the section 1 concurrency plan.

### Gaps
- No primary source for J and L cuts or for how the theme could be sound-designed was retrieved; the examples are original suggestions.
- Murch's essay text itself (Transom) not opened; only summaries.

---

## Cost and score summary table (for choosing)

All costs are ESTIMATES, doubled per the project's own estimating rule, for one person with an editor open.

| Technique | Cost | Lifts |
|---|---|---|
| Per-kind bus structure + Dynamics Processor sidechain ducking from Voice (replace timer ducking) | 3 to 6 h | Audio |
| Master compressor/limiter, -1 dBTP ceiling, measure loudness in packaged run | 1 to 2 h | Audio |
| Control Bus Mixes as scene snapshots (court, kitchen, duel, roof, brawl, fire) | 2 to 3 h | Audio, Theme |
| Concurrency groups + priorities (feet, blows, guns, voice, crowd) | 1 to 2 h | Audio, Gameplay |
| Footsteps down 3 to 4 dB more + surface sets + MetaSound footstep | 2 to 4 h | Audio, Fun |
| Multi-take pools and no-repeat for blows, parries, steps | 2 to 3 h | Audio, Fun |
| Layered parry, exact-parry sweetener, bullet-cut sound | 3 to 5 h | Fun, Gameplay, Audio |
| Slow-motion and hitstop audio treatment (filter, pitch, ducking) | 1 to 2 h | Fun, Audio |
| Reverb per room (Audio Gameplay Volumes or director-driven) | 2 to 4 h | Audio, Visuals |
| Occlusion and air absorption on attenuation assets | 1 h | Audio |
| Court versus memory versus radio voice treatments (offline script plus submix chains) | 2 to 4 h | Audio, Theme |
| Three mixes of one scene, J/L cut crossfades, diegetic-to-score | 2 to 4 h | Theme, Audio, Ambition |
| Ambient beds with random spot emitters, rain/drip, clock tick break | 2 to 3 h | Audio, Visuals |
| Fire intensity MetaSound, crowd reaction layers | 2 to 4 h | Audio, Gameplay |
| Telegraph cues and parry-window tick | 1 to 2 h | Gameplay, Fun |
| Subtitle speaker names, size, background; captions for stage directions; mono and night-mode toggle | 2 to 4 h | Audio (accessibility reads as polish) |
| Quartz-synced music transitions | 3 to 6 h (risky with generated music) | Audio |
| Silence before verdict and key moments | minutes | Audio, Theme |
| Shipping pitfalls pass (warm-up play, rooted attenuation object, voice limit, packaged loudness check) | 1 to 2 h | Audio (avoids faults) |

Priority order for a final day, as a judgement: (1) fix levels you can hear (steps, ducking via sidechain, master limiter), (2) reverb and occlusion in the two scenes the player spends longest in, (3) layered fight sounds with variation, (4) the three-mix-of-one-scene device and J/L crossfades because they express the theme, (5) subtitles and accessibility options, (6) everything else.


# Pass 2 (Nov 15, saved in parts)



---
---

# SECOND PASS (Nov 15): sourced figures, verified Unreal specifics, project audit, ranked lists

How this pass was done. The installed engine is `C:/Program Files/Epic Games/UE_5.9/Engine` (headers and .cpp read-only; cited below as "UE 5.9 source" with the file path under that folder). Primary PDFs were read from their text: the GANG IESD mix levels, EBU R128 and Walter Murch's Transom essay. Archive copies were fetched for Audiokinetic pages that return 403 to the fetch tool. Where a source stayed unreachable it is listed under Gaps. The ESTIMATE labels of the first pass still apply to any number not cited in this pass; this pass replaces many of them with sourced figures.

---

## A. Corrections and upgrades to the first pass

### Takeaway
One first-pass doubt is now settled (the GANG handheld target is -16 LUFS, which I had flagged unverified), and one Unreal fact is pinned from source: global pitch follows `SetGlobalPitchModulation` only, never time dilation by itself.

### Cited Findings
- GANG's IESD document (v03.02, 2015-03-11) recommends console titles normalised to -24 LUFS (tolerance +/-2 LU) with true peak not above -1 dBTP, measured with an ITU-R BS.1770-3 compliant meter (BS.1770-2 is acceptable); mobile and handheld titles -16 LUFS (+/-2 LU) with a loudness range of 10 to 15 LU; the stereo downmix must stay at the same loudness as the surround mix. It also gives monitoring calibration: 79 dB SPL for home-entertainment material (84 to 85 for cinemas), and 76 dB SPL for rooms under 1,499 cubic feet — [GANG IESD Mix Ref Levels v03.02](https://www.audiogang.org/wp-content/uploads/2015/04/IESD-Mix-Ref-Levels-v03.02.pdf) (read from the PDF text this pass)
- The PlayStation figures as restated by Audiokinetic (as of February 2024): console -24 LUFS integrated (+/-2 LU), mobile or portable -18 LUFS (+/-2 LU), max peak -1 dBTP, max loudness range 20 LRA, minimum capture time 30 minutes — [Audiokinetic, Mastering a game with Wwise part 1 (archive copy)](https://web.archive.org/web/2025/https://audiokinetic.com/en/mastering-a-game-with-wwise-part1). This differs from GANG's -16 for handhelds; both are published figures.
- Sony's first public targets were -23 LUFS (home platform) and -18 LUFS (Vita), +/-2 LU, aligned with broadcast specs, measured on a BS.1770-2 compatible meter over at least 30 minutes of a representative cross-section of gameplay; the interview gives no true-peak figure — [Designing Sound, Garry Taylor interview](https://designingsound.org/2012/07/30/video-games-and-loudness-standards-interview-with-sonys-garry-taylor/)
- EBU R128 (broadcast): programme loudness -23.0 LUFS with +/-0.5 LU tolerance, maximum true peak -1 dBTP, Loudness Range (Tech 3342) may be used to control dynamics; LUFS is the EBU name for LKFS — [EBU R128](https://tech.ebu.ch/docs/r/r128.pdf) (read from the PDF text)

### Inferences
- The project's own targets (FACTS.md: speech -19 LUFS, whole film about -21, last charge about -17, no peak above -1 dBFS) lie between the console (-24) and handheld (-16 to -18) figures; that is a reasonable choice for laptop speakers and headphones. It is the project's decision, not a standard.
- The film's loudness range will exceed the GANG 10 to 15 LU handheld band (quiet court, loud last charge), so the 20 LRA ceiling in the PlayStation figures is the better reference.

### Gaps
- Sony's current ASWG-R001 text was not obtained (developer portal is login-gated); only the Audiokinetic restatement and the 2012 interview were read.

---

## B. Psychoacoustics that matter for a mix

### Takeaway
Hearing is most sensitive at 2 to 5 kHz, a loud low frequency masks higher ones, and a sudden sound hides what comes just before (about 20 ms) and just after (about 100 ms). A mix is made by giving each kind its own frequency slot and its own moment, not only its own volume.

### Cited Findings
- The ear is most sensitive between 2 and 5 kHz (ear-canal resonance, middle-ear transfer); below about 100 Hz loudness rises steeply with level, by as much as 24 dB per octave on the equal-loudness curves — [Wikipedia, Equal-loudness contour](https://en.wikipedia.org/wiki/Equal-loudness_contour)
- Simultaneous masking: a strong sound hides a weaker one near it in frequency; masking spreads upward in frequency with level, so a low-frequency masker affects a wide range while a high-frequency masker acts only close to its own frequency; frequencies inside one critical band are heard as one sound; temporal masking: about 20 ms of pre-masking before an onset and about 100 ms of post-masking after an offset — [Wikipedia, Auditory masking](https://en.wikipedia.org/wiki/Auditory_masking)
- Adult male speech fundamentals about 90 to 155 Hz, female about 165 to 255 Hz; usable telephone band 300 to 3,400 Hz (a channel is allotted 4 kHz) — [Wikipedia, Voice frequency](https://en.wikipedia.org/wiki/Voice_frequency)
- Intelligibility models treat speech as the sum of independent frequency bands (Articulation Index) and individual consonants depend on different spectral regions — [PMC, band importance study](https://pmc.ncbi.nlm.nih.gov/articles/PMC3427368)
- STI of 0.60 to 0.75 is "good" and 0.75 to 1.00 "excellent"; at least 10 dB signal-to-noise is needed for speech and about 25 dB is recommended; early decay time has more effect on intelligibility than RT60 — [Biamp, Acoustic Parameters of Rooms](https://support.biamp.com/General/Audio/Acoustic_Parameters_of_Rooms)
- Voice processing conventions: high-pass at about 80 Hz (70 to 100), sibilance at about 5 to 8 kHz, lightest de-essing that works — [Violet Recording, mixing](https://violetrecording.com/how-to-mix-a-podcast/), [Videvo](https://www.videvo.net/blog/?p=43181) (secondary, via search summaries)
- Phone speakers measured: output rolls off from about 1 kHz upward on every device tested, Android devices cut above about 10 kHz, and 4 to 5 kHz needs careful control on all devices — [Audiokinetic, loudness and frequency response on popular smart phones (archive copy)](https://web.archive.org/web/2025/https://audiokinetic.com/en/blog/loudness-and-frequency-response-on-popular-smart-phones) (phones, used here only as a proxy for small speakers)
- Master EQ should deliver a neutral tonal balance; it should not try to fix unknown hardware, since many players run "TV" or small-speaker modes even with full-range speakers — [Audiokinetic, Mastering a game with Wwise part 1](https://web.archive.org/web/2025/https://audiokinetic.com/en/mastering-a-game-with-wwise-part1)

### Inferences
- Working frequency slots (derived from the findings, a plan and not a standard): speech body 150 to 500 Hz and intelligibility 1 to 4 kHz (the ear's most sensitive zone is where consonants live), so the music bus gets a dip of about 3 dB centred 2 to 3 kHz while a line plays; blow crack sits 3 to 6 kHz; weight for blows on laptop speakers must come from harmonics at 150 to 400 Hz because the fundamentals below 150 Hz do not reproduce; footsteps and cloth should be rolled off below 150 Hz.
- Upward spread means a fire roar or low drone under a line hides its consonants more than a hiss would. Duck the low band of the bed (or low-pass it) under speech rather than ducking the whole bed.
- Pre-masking (about 20 ms) and post-masking (about 100 ms) mean a quiet cue placed within 20 ms before, or 100 ms after, a loud impact is hidden. Telegraph cues must lead a blow by far more than that (at least 150 to 300 ms) and a delicate tail needs at least 100 ms of room after a hit.

### Gaps
- No primary source for "frequency slots of impacts and music"; the slot plan is design reasoning from masking and sensitivity facts.
- ISO 226 equal-loudness values at low playback level were not retrieved.

---

## C. Mix architecture in Unreal 5.9: verified set-up

### Takeaway
All of this exists in the installed UE 5.9 headers: a submix compressor with an external key (a true sidechain), per-submix effect chains that can be overridden at runtime with a fade, Audio Modulation bus mixes, Sound Class and Mix pitch and volume adjusters, and a global pitch control.

### Cited Findings
- `FSubmixEffectDynamicsProcessorSettings`: `DynamicsProcessorType` (Compressor, Limiter, Expander, Gate, UpwardsCompressor); `PeakMode` (MeanSquared, RootMeanSquared, Peak; default Peak); `LinkMode` (Disabled, Average, Peak; default Average); `InputGainDb` (UI -12 to 20); `ThresholdDb` (-60 to 0, default -6); `Ratio` (1 to 20, default 1.5); `KneeBandwidthDb` (0 to 20, default 10); `LookAheadMsec` (0 to 50, default 3); `AttackTimeMsec` (1 to 300, default 10); `ReleaseTimeMsec` (20 to 5000, default 100); `KeySource` (Default = the submix's own input, AudioBus, Submix); `ExternalAudioBus`; `ExternalSubmix`; `bKeyAudition` (listen to the key); `KeyGainDb` ("External Input Gain", UI -60 to 30); `KeyHighshelf` and `KeyLowshelf` filters on the key (cutoff 20 to 20,000 Hz, gain -60 to 6 dB); `OutputGainDb`; `bAnalogMode` (default true); `bBypass`. The preset class `USubmixEffectDynamicsProcessorPreset` has BlueprintCallable `SetSettings`, `SetExternalSubmix(USoundSubmix*)`, `SetAudioBus(UAudioBus*)`, `ResetKey()` — UE 5.9 source: `Source/Runtime/AudioMixer/Classes/SubmixEffects/AudioMixerSubmixEffectDynamicsProcessor.h`
- `UAudioMixerBlueprintLibrary` (all static, with world context): `AddMasterSubmixEffect`, `RemoveMasterSubmixEffect`, `ClearMasterSubmixEffects`, `AddSubmixEffect(World, Submix, Preset)` returning an index, `RemoveSubmixEffect`, `ReplaceSubmixEffect`, `ClearSubmixEffects`, `SetSubmixEffectChainOverride(World, Submix, TArray<Preset*>, FadeTimeSec)`, `ClearSubmixEffectChainOverride(World, Submix, FadeTimeSec)`, plus `StartRecordingOutput` / `StopRecordingOutput` (record a submix to a wave) and `StartAnalyzingOutput` (spectrum) — UE 5.9 source: `Source/Runtime/AudioMixer/Public/AudioMixerBlueprintLibrary.h`
- Routing members of `USoundBase`: `SoundSubmixObject` (output submix), `SoundSubmixSends`, `SoundClassObject`, `ConcurrencySet`, `ConcurrencyOverrides`, `Priority` (0 to 100), `VirtualizationMode`, `AttenuationSettings`. `UAudioComponent` has `SetSubmixSend(Submix, SendLevel)`, `SetPitchMultiplier`, `SetUISound(bool)`, `AdjustVolume(duration, level, curve)`, `FadeIn`, `FadeOut`, `PlayQuantized` — UE 5.9 source: `Source/Runtime/Engine/Classes/Sound/SoundBase.h`, `Source/Runtime/Engine/Classes/Components/AudioComponent.h`
- `UGameplayStatics::PlaySound2D / SpawnSound2D / CreateSound2D / SpawnSoundAttached` each take a `USoundConcurrency*` (the project passes null); `PlaySound2D` has `bIsUISound = true` by default — UE 5.9 source: `Source/Runtime/Engine/Classes/Kismet/GameplayStatics.h`
- Reverb submix effect settings (`FSubmixEffectReverbSettings`): `ReflectionsDelay` 0 to 0.3 s (default 0.007), early `GainHF` 0 to 1 (0.89), `ReflectionsGain` 0 to 3.16 (0.05), `LateDelay` 0 to 0.1 s (0.1), `DecayTime` 0.1 to 20 s (1.49), `Density` 0 to 1 (0.85), `Diffusion` 0 to 1 (0.85), `AirAbsorptionGainHF` 0 to 1 (0.994), `DecayHFRatio` 0.1 to 2 (0.83), `LateGain` 0 to 10 (1.26), `Gain` 0 to 1 (0.0), `WetLevel` 0 to 10 (default 0.3), `DryLevel` 0 to 1 (0.0). The legacy `UReverbEffect` asset has the same fields with comments giving defaults (late delay 0.011, gain 0.32) — UE 5.9 source: `Source/Runtime/AudioMixer/Classes/SubmixEffects/AudioMixerSubmixEffectReverb.h`, `Source/Runtime/Engine/Classes/Sound/ReverbEffect.h`
- Submix EQ effect: per band `Frequency` 20 to 20,000 Hz (default 500), `Bandwidth` 0.1 to 2 octaves (default 2), `GainDb` -90 to 20; the legacy Sound Mix EQ has four bands (`FrequencyCenter0..3`, `Gain0..3`, `Bandwidth0..3`) — UE 5.9 source: `Source/Runtime/AudioMixer/Classes/SubmixEffects/AudioMixerSubmixEffectEQ.h`, `Source/Runtime/Engine/Classes/Sound/SoundMix.h`
- Convolution reverb preset (Synthesis plugin): `WetVolumeDb` and `DryVolumeDb` (-96 to 0), `bBypass`, `bMixInputChannelFormatToImpulseResponseFormat`, `bMixReverbOutputToOutputChannelFormat`, surround rear-bleed settings; the preset's `ImpulseResponse_DEPRECATED` and `AllowHardwareAcceleration_DEPRECATED` are marked deprecated in 5.9 — UE 5.9 source: `Plugins/Runtime/Synthesis/Source/Synthesis/Classes/SubmixEffects/SubmixEffectConvolutionReverb.h`
- Other submix effects shipped with the Synthesis plugin: multiband compressor, filter, delay, tap delay, stereo delay, Flexiverb, stereo-to-quad — UE 5.9 source: `Plugins/Runtime/Synthesis/Source/Synthesis/Classes/SubmixEffects/`
- Submix basics: one output and many inputs, Wet 1.0 and Dry 0.0 defaults, Auto Disable, do not use Output Volume for mixing, envelope follower — [Overview of Submixes](https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-submixes-in-unreal-engine)
- Baldur's Gate 3's team moved from volume-based ducking (a chaotic "EDM-like" mix) to frequency-based side-chaining, for example removing bass frequencies from ambience when bass is detected in spells, after restructuring buses into UI, ambience, environment emitters, footsteps, cinematic, spells, combat actions and dialogue — [Audiokinetic, BG3 audio alchemy (archive copy)](https://web.archive.org/web/2025/https://www.audiokinetic.com/en/blog/baldurs-gate-3-rolling-for-audio-alchemy)
- Wwise HDR in practice: threshold and ratio decide how far a sound ducks others (a sound 20 dB over threshold at 2:1 is 10 dB louder and ducks others 10 dB; at 4:1 it is 5 dB louder and ducks others 15 dB); several loud sounds do not duck additively, the loudest moves a window; normalise short transient sounds by momentary max and long static ones by integrated loudness; envelope tracking lets a transient duck others briefly; a slight attack on the ducking makes it transparent when ducking by 20 dB or more; test with a pink-noise loop at or under threshold — [Audiokinetic, Wwise HDR overview (archive copy)](https://web.archive.org/web/2025/https://www.audiokinetic.com/en/blog/wwise-hdr-overview-and-best-practices-for-game-mixing)
- HDR concept: loudness at the listener maps to living-room loudness as a sliding window and is numerically limiting; a finite ratio is a compromise; infinite compression removes real dynamic range; envelope tracking prevents a lull after an impact; too fast or too slow attack and release causes coloration or pumping — [Designing Sound, HDR in Wwise](https://designingsound.org/2013/06/21/finding-your-way-with-high-dynamic-range-audio-in-wwise/)
- Master-stage advice (equivalent to a master submix chain): at target loudness the limiter should rarely work; for a night mode use a compressor with a slow attack and let the limiter catch the fast transients; a multiband compressor avoids audible pumping; master processing touches every asset in every state so use it only for persistent issues — [Audiokinetic, Mastering a game with Wwise part 1](https://web.archive.org/web/2025/https://audiokinetic.com/en/mastering-a-game-with-wwise-part1)

### Inferences
Step by step: a voice-keyed compressor on music and ambience (cost 2 to 3 hours with the assets; this replaces the timer ducking in `UACSoundBank::Duck`):
1. Create submix assets `SM_Master` (set as Master Submix in Project Settings > Engine > Audio > Mix), `SM_Voice`, `SM_Music`, `SM_Ambience`, `SM_Effects` with children `SM_Impacts` and `SM_Foley`, each outputting to its parent. Names may not contain spaces (Overview of Submixes).
2. Create `SubmixEffectDynamicsProcessorPreset` assets `DP_MusicDuck` and `DP_AmbDuck`. Starting values, to be tuned by ear: type Compressor; PeakMode Peak; Threshold -40 dB; Ratio 6; Knee 6 dB; LookAhead 3 ms (default); Attack 20 ms; Release 500 to 700 ms; KeySource Submix; ExternalSubmix `SM_Voice`; KeyGainDb 0. Add them to the effect chains of `SM_Music` and `SM_Ambience`. Aim for 8 to 10 dB of reduction while a line plays (the code now does about -10 dB for music and -7 dB for room tone).
3. Route every sound: set `SoundSubmixObject` by kind in `Scripts/import_audio.py` (the natural place); voices to `SM_Voice` with no ducking effect on it.
4. Keep the old timers behind a CVar (the project's pattern) so the switch restores the old behaviour: bypass via `SetSettings` with `bBypass = true` and re-enable `Duck`.
5. C++: load the preset, copy `Preset->Settings`, edit fields, call `Preset->SetSettings(Settings)`; call `Preset->SetExternalSubmix(VoiceSubmix)` once; per-scene chains with `UAudioMixerBlueprintLibrary::SetSubmixEffectChainOverride(World, SM_Music, { DP_MusicDuck, Eq_Court }, 0.5f)`.
6. Frequency-based variant (the BG3 idea): put a submix EQ in front of the compressor dipping 2 to 3 kHz by about 3 dB, or use the Synthesis multiband compressor and key only the 1 to 4 kHz band. Cost +1 hour.
7. Master guard (30 minutes): a Dynamics Processor of type Limiter on `SM_Master` (threshold -1 dB, release 100 ms), then verify with the project's `listen.py` loopback that no peak exceeds -1 dBFS.
- HDR substitute without middleware: `FSoundConcurrencySettings.VolumeScaleMode = Priority` plus `Priority` on sound assets (see section F) so a loud sound ducks quieter ones; coarse next to an envelope-tracking HDR window.

### Gaps
- Whether the key submix is read before or after its own effect chain is not stated in the header and was not traced in the .cpp; test by listening with `bKeyAudition`.
- No Epic page listing submix effect names was fetched; names come from headers.


---

## D. Project audit (read-only): what exists, per recommendation, with file and line

Files read in full: `AsCharged/Source/AsCharged/ACSoundBank.cpp` (506 lines), `ACSoundBank.h` (86), `ACSoundGains.inl` (128), `AsCharged/Scripts/sound_levels.py` (89). Also grepped: `ACCombatSubsystem.cpp`, `ACSettings.cpp`, `ACHUD.h`, `ACDirector.h`, `AsCharged/Config/DefaultEngine.ini`. Status words: DONE, PARTLY, ABSENT.

### Takeaway
The measurement and takes work is done and good; the mix engine around it (buses, sidechain, limiter, reverb, concurrency, space, slow-motion audio, adaptive music) is absent, and everything but voices is played flat through `PlaySound2D`.

### Cited Findings (project code)
- Per-kind loudness measurement: DONE. `sound_levels.py:24-25` sets the kind table (gunfire -16, impact -19, grunt -19, story -19, crowd -21, whoosh -22, foley -24, music -16, room -26, air -21, ui -28 dBFS); `:56-65` measures the loudest 400 ms of the mono RMS; `:75` clamps each gain to -12 to +8 dB; `:29-30` skips `vo_` and `charge_`; the output is `ACSoundGains.inl` (128 lines, one row per sound), read by `LevelFor` at `ACSoundBank.cpp:49-65` behind the CVar `ac.SoundLevels` (`:45`). Rows near a clamp: none hit -12; the largest boost is `dry` +8.0 dB (`ACSoundGains.inl:26`), then `stamp_thud` +6.8, `cut` +5.6 (`:21`).
- Gain staging is by multiplication: `MasterGain = 3.8f` (+11.6 dB) at `ACSoundBank.cpp:33`, `EffectsLift = 1.4f` (+2.9 dB) at `:37`, `VoiceLift = 1.7f` (+4.6 dB) at `:26`, `BedTrim = 0.85f` at `:38`. There is no limiter after it (nothing in the repo routes to a submix; see the next items). The code's own comment at `:466` records that steps once "clipped" and the comment at `:31-32` records the loopback measurement of a 10 dB gap between arithmetic and what reached the speakers. Master limiter: ABSENT.
- Voice versus effects balance: the `sound_levels.py:22-23` comment says the bank lifts lines 4.6 dB over everything else, but `ACSoundBank.cpp:321` also multiplies every effect by `EffectsLift` (+2.9 dB) and the voice path at `:308-309` does not. Net advantage of a line over an effect is therefore 4.6 - 2.9 = 1.7 dB, plus 4.5 dB while ducked (`EffectsDuck = 0.6f`, `:28`, applied only to effects that start during a line, `:321`). Arithmetic from the code, not measured.
- Ducking: PARTLY. `Duck` at `ACSoundBank.cpp:347-377` is a timer: music to x0.32 (about -10 dB, `:22`) with a 0.15 s ramp (`:359`) and back over 0.6 s (`:370`); room tone to x0.45 (about -7 dB, `:27`) with 0.2 s down and 0.8 s up (`:363`, `:374`); duration is `Sound->GetDuration() / pitch + 0.3 s` (`:325`); a shorter second line cannot shorten a longer one (`:356`). Effects already playing when a line starts are not ducked (`:321`). No frequency-based ducking, no attack tuned to speech onset beyond the 0.15 s ramp. Not a submix sidechain.
- Faders: DONE. Master, music, voice, ambience, effects faders (`ACSoundBank.cpp:40`, `SetLevels` `:488-506`), called from `ACSettings.cpp:831`.
- Takes and variation: PARTLY. `PickTake` (`:182-209`) picks among `name`, `name_2`, `name_3` without repeating the last, for every non-voice sound (`:251-254`); pitch spread exists as an argument (`:277`, `:244`), and `ACFoley::Step` varies level by 0.85 to 1.0 (`:467`) and default pitch spread 0.07 (`ACSoundBank.h:83`). Absent: a general level spread for impacts, more than three takes, takes for voice lines (they are named exactly, `:99-152`), random start offset.
- Footsteps by surface: PARTLY. `ACFoley::FloorUnder` (`:433-461`) traces 260 cm down on `ECC_Visibility` and reads the material name (Tar/Wet/Roof, Court/Practice/Stone/_Black, else wood); `Step` (`:463-480`) plays stone at x0.9, roof at x0.3, wood alternating `step` and `step_wood2` (`:477`), at `0.55 * Volume * RandRange(0.85, 1.0)` (`:467`); `PickTake` adds `_2`/`_3` takes (`ACSoundGains.inl` lists `step_stone_2`, `_3`, `step_roof_2`, `_3`). Absent: speed or gait, wet shoes, a per-step line trace is run every step (cost, not a defect).
- Space: ABSENT for everything except voices. Effects, beds and held sounds are all 2D (`PlaySound2D` at `:321`, `CreateSound2D` at `:309`, `:338`, `:400`). Voices from a body use `SpawnSoundAttached` with the in-code attenuation (`:289-309`): sphere extent 400 cm, falloff 2,600 cm, -12 dB at max, `NaturalSound`, non-spatialised radius 60 to 20 cm. No reverb asset, occlusion, air absorption, reverb send or submix send anywhere. Engine defaults left untouched: occlusion off, LPF-by-distance off, reverb send on (UE 5.9 source `Source/Runtime/Engine/Private/SoundAttenuation.cpp:19-24`).
- Concurrency and priority: ABSENT. Every call passes null concurrency (`:309`, `:321`, `:338`, `:400`); engine defaults apply (16 per group when a group is used, UE 5.9 source `Source/Runtime/Engine/Private/SoundConcurrency.cpp:32`; 32 channels, `Source/Runtime/Engine/Classes/Sound/AudioSettings.h:93`).
- Sound classes, sound mixes, submixes, Audio Modulation, MetaSounds, Quartz: ABSENT (grep across all of `AsCharged/Source` finds none outside `ACSoundBank`; `DefaultEngine.ini:54-55` has only `UnfocusedVolume 1.0`). No stream-cache or compression settings in project config.
- Music: ABSENT beyond one bed. One `MusicPlayer` and one `AmbiencePlayer` (`ACSoundBank.h:66-67`), `SetBed` (`ACSoundBank.cpp:379-407`) fades the old bed out and the new one in over `FadeSeconds` (minimum 25 ms out, 20 ms in, linear, `:390`, `:404`), same-name call only changes level (`:381-385`). No layers, stingers, Quartz or beat sync.
- Slow motion and hitstop audio: ABSENT. `UGameplayStatics::SetGlobalTimeDilation` is called at `ACCombatSubsystem.cpp:487` (`Base * Effect`, floor 0.0001); no `SetGlobalPitchModulation`, class pitch or filter is set anywhere, so sounds keep real time and real pitch while the picture slows (verified in engine source below that time dilation alone does not touch audio).
- Pre-loading: DONE. `WarmAll` (`:211-228`) loads every `S_` asset at start; the map is a `UPROPERTY` (`ACSoundBank.h:62`); `Find` uses `LoadObject` (`:67-81`). Stream caching and cook compression settings: ABSENT (defaults).
- Voice attenuation object: the transient `USoundAttenuation` is rooted at `ACSoundBank.cpp:293` (`AddToRoot`); the first-pass garbage-collection concern is cleared.
- Captions: PARTLY. A subtitle with a speaker name exists (`ACHUD.h:30`, one style, `:28-29`) and stage directions for story sounds (`ACDirector.h:110`). Not audited for size, background box, line length or duration.
- Voice scene variants (court versus memory versus radio): ABSENT in `ACSoundBank`; no per-voice EQ, reverb or filter is applied at play time. (Any processing baked in `gen_voices.py` was not read.)
- Telegraph cue: PARTLY. A `tell` sound exists (`ACSoundGains.inl`, whoosh kind, +1.8 dB); how early it is played relative to the blow was not read.

### Inferences
- The shortest path from here to a real mix is to leave `UACSoundBank` as the single front door and add three things behind it: a `SoundSubmixObject` and `ConcurrencySet` assignment per sound (set once in the importer), a master limiter, and the Dynamics Processor sidechain from section C. That changes no call site.
- Because effects are 2D, a reverb send cannot be per-distance; use one reverb submix per scene with a send level per kind (or switch the reverb effect with `SetSubmixEffectChainOverride` at beat changes), and move the few spatial candidates (clock tick, tap, stove, the fire) to `SpawnSoundAtLocation`.

### Gaps
- `gen_voices.py` and `gen_sounds.py` were not read (not in the requested set), so baked voice processing and generator settings are unknown.
- `ACDirector.cpp` was only grepped; where stingers, the tell and room tone are triggered was not traced.


---

## E. More Unreal 5.9 specifics, verified in the installed source

### Takeaway
Slow-motion audio, concurrency, passive and active sound mixes, Audio Modulation, attenuation defaults, stream caching and Quartz are all controllable from C++ with the names below. Two traps: global pitch is clamped to 0.4 to 2.0 unless the project changes it, and the documented stream-cache console variable name differs from the one in the source.

### Cited Findings
Time dilation and pitch (UE 5.9 source):
- No audio code in the engine source tree references time dilation (a search of `Engine/Private` audio files, `Engine/Classes/Sound`, `AudioMixer` found none; the only mention is a comment that `UAudioComponent` "AudioTime" is "affected by world pause, but not time dilation", `Source/Runtime/Engine/Classes/Components/AudioComponent.h:821`). `UGameplayStatics::SetGlobalTimeDilation` therefore changes gameplay time only.
- Global pitch: `UGameplayStatics::SetGlobalPitchModulation(World, PitchModulation, TimeSec)` (`Kismet/GameplayStatics.h:575`) sets `FAudioDevice::GlobalPitchScale` (`AudioDevice.cpp:7695`), applied to every sound source except UI sounds: `FSoundSource::UpdateCommon` multiplies pitch by the global scale only `if (!WaveInstance->bIsUISound)` (`Source/Runtime/Engine/Private/Audio.cpp:838-843`). The result is clamped by `ClampPitch` to the range `GlobalMinPitchScale = 0.4` to `GlobalMaxPitchScale = 2.0` (`AudioSettings.cpp:29-30`, `AudioDevice.cpp:7720-7723`); both are config settings in Project Settings > Audio (`AudioSettings.h:202-207`, UI range 0.001 to 4.0).
- Opting a sound out of global pitch: mark it a UI sound (`PlaySound2D` argument `bIsUISound`, or `UAudioComponent::SetUISound(true)`, `AudioComponent.h:634`); the cost is that UI sounds also keep playing while the game is paused (`AudioDevice.cpp:4606`, `:4706`; the project already hit this, `ACSoundBank.cpp:282-287`).
- Per-class pitch: `UGameplayStatics::SetSoundMixClassOverride(World, SoundMix, SoundClass, Volume, Pitch, FadeInTime, bApplyToChildren)` and `ClearSoundMixClassOverride(World, Mix, Class, FadeOutTime)` (`GameplayStatics.h:917-925`); `FSoundClassAdjuster` has `VolumeAdjuster` (0 to 4 UI), `PitchAdjuster` (0 to 8), `LowPassFilterFrequency` (0 to 20,000 Hz), `bApplyToChildren` (`SoundMix.h:134-151`). A class that is not overridden (for example the voice class) keeps its pitch while the others slow.
- Other pitch tools per sound: `UAudioComponent::SetPitchMultiplier` (`:630`); `PlaySound2D`/`SpawnSound*` take `PitchMultiplier` (`GameplayStatics.h:629-727`).

Sound Class and Sound Mix (UE 5.9 source `Sound/SoundClass.h`, `SoundMix.h`, `GameplayStatics.h`):
- `FSoundClassProperties`: `Volume`, `Pitch`, `LowPassFilterFrequency`, `AttenuationDistanceScale`, `bApplyEffects` (shown as "Output to Master EQ Submix", Legacy), `bIsUISound`, `bIsMusic`, `bApplyAmbientVolumes` (Routing), `bReverb` ("Send to Master Reverb Submix"), `Default2DReverbSendAmount`, `ModulationSettings`, `DefaultSubmix` (editable when `bApplyEffects` is off), `ParentClass`, `PassiveSoundMixModifiers`.
- Passive mixes: `FPassiveSoundMixModifier { SoundMix, MinVolumeThreshold = 0, MaxVolumeThreshold = 10 }` on a Sound Class: the mix is active while sounds of that class play at a volume inside the thresholds (header comments, `SoundClass.h:166-185`); other members and docs describe the push when a sound of the class plays and pop when none is active — [Sound classes](https://dev.epicgames.com/documentation/unreal-engine/sound-classes-in-unreal-engine). A forum report says a passive mix's EQ affected all audio and a 2014 bug report says mixes did not override class volume or pitch; neither verified for 5.9 — [answers thread](https://answers.unrealengine.com/questions/228508/view.html), [UE-13010](https://issues.unrealengine.com/issue/UE-13010)
- `USoundMix`: `InitialDelay`, `FadeInTime`, `Duration` (negative = until another mix is set), `FadeOutTime`, `SoundClassEffects` (array of adjusters), `bApplyEQ`, `EQPriority` and four EQ bands (`SoundMix.h`). Control: `PushSoundMixModifier`, `PopSoundMixModifier`, `ClearSoundMixModifiers` (`GameplayStatics.h:931-941`).

Concurrency (UE 5.9 source `Sound/SoundConcurrency.h`, `Private/SoundConcurrency.cpp`):
- Defaults: `MaxCount = 16` (`SoundConcurrency.cpp:32`), `ResolutionRule = StopFarthestThenOldest` (`SoundConcurrency.h:109`), `RetriggerTime = 0.0` (`:113`), `VolumeScale = 1.0`, `VolumeScaleMode = Default`, `VolumeScaleAttackTime ("Duck Time") = 0.01 s` (`:150`), `VolumeScaleReleaseTime = 0.5 s` (`:164`), `VoiceStealReleaseTime = 0.0 s` (`:170`). `MaxCount` is "Max Count (Dynamic)" and can be platform-scaled (`SetMaxCount`, `SetPlatformMaxCount`). Sounds carry `ConcurrencySet` and `ConcurrencyOverrides` (`SoundBase.h:188-192`); `AudioSettings` default `MaxChannels = 32` (`AudioSettings.h:93`).
- Resolution rules and volume-scale modes: [Sound Concurrency reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/sound-concurrency-reference-guide). A reported bug says Voice Steal Release Time is ignored with priority-based rules — [UE-122403](https://issues.unrealengine.com/issue/UE-122403) (status for 5.9 unknown).

Attenuation (UE 5.9 source `Private/SoundAttenuation.cpp:16-80`, fields in `Classes/Sound/SoundAttenuation.h`): constructor defaults `bAttenuate` true, `bSpatialize` true, `bAttenuateWithLPF` false, `bEnableOcclusion` false, `bEnableReverbSend` true, `bEnableListenerFocus` false, `bEnableSubmixSends` false; `LPFRadiusMin` 3,000 and `LPFRadiusMax` 6,000 cm, `LPFFrequencyAtMin` and `AtMax` 20,000 Hz, HPF 0; `OcclusionLowPassFilterFrequency` 20,000 Hz, `OcclusionVolumeAttenuation` 1.0, `OcclusionInterpolationTime` 0.1 s, `OcclusionTraceChannel` `ECC_Visibility`; `ReverbSendMethod` Linear, `ReverbWetLevelMin` 0.3, `ReverbWetLevelMax` 0.95, `ReverbDistanceMin` = shape extent X; `StereoSpread` 200 cm; `FocusAzimuth` 30, `NonFocusAzimuth` 60; `NonSpatializedRadiusStart/End` 0. So distance filtering and occlusion are opt-in: to use them set `bAttenuateWithLPF = true` with `LPFFrequencyAtMax` (a value such as 2,000 to 6,000 Hz) and `bEnableOcclusion = true` with `OcclusionLowPassFilterFrequency` and `OcclusionVolumeAttenuation` (linear multiplier, 1.0 = none).

Audio Gameplay Volumes (UE 5.9 source `Plugins/AudioGameplayVolume/Source/AudioGameplayVolume/Public/`): components `UReverbVolumeComponent` (holds an `FReverbSettings`: `bApplyReverb`, `ReverbEffect` (a `UReverbEffect`), `ReverbPluginEffect` (a submix effect preset), `Volume`, `FadeTime`; `ReverbSettings.h:54-76`), `UFilterVolumeComponent` (`InteriorLPF`, `ExteriorLPF`, default `MAX_FILTER_FREQUENCY`, with interpolation time), `UAttenuationVolumeComponent` (`InteriorVolume`, `ExteriorVolume` default 1.0, `InteriorTime`, `ExteriorTime` default 0.5 s), `USubmixSendVolumeComponent` (`SubmixSendSettings`), `USubmixOverrideVolumeComponent`; each mutator has a `Priority` (`AudioGameplayVolumeMutator.h:66`, default `INDEX_NONE`). Epic's page marks the feature Beta in 5.9 — [Audio Gameplay Volumes overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/audio-gameplay-volumes-overview)

Audio Modulation (UE 5.9 source `Plugins/Runtime/AudioModulation/Source/AudioModulation/Public/AudioModulationStatics.h`; quick start [Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/audio-modulation-quick-start-guide)):
- C++ API (static, world context): `ActivateBusMix(World, Mix)`, `DeactivateBusMix`, `IsControlBusMixActive`, `UpdateMix(World, Mix, TArray<FSoundControlBusMixStage>, FadeTime = -1, Duration = -1, bRetriggerOnActivation = false)` (live stages, does not change the asset), `UpdateMixByFilter(World, Mix, AddressFilter, ParamClassFilter, ParamFilter, Value = 1, FadeTime = -1)`, `SetGlobalBusMixValue(World, Bus, Value, FadeTime = -1)` (fade defaults to 100 ms; header says reserve it for always-active buses), `ClearGlobalBusMixValue`, `ClearAllGlobalBusMixValues`, `DeactivateAllBusMixes`, `CreateBus`, `CreateBusMix`, `CreateBusMixStage`, plus generators (`CreateEnvelopeFollowerGenerator`, `CreateLFOGenerator`, `CreateADEnvelopeGenerator`) and `GetModulatorValue`. The module name is `AudioModulation` (add to `PublicDependencyModuleNames` and enable the plugin in the .uproject).
- Quick-start facts: attach a control bus to a Sound Class's Modulation section (Volume Modulators), not to sound assets; class hierarchy is not used for modulation, so list every bus on each class; a MetaSound Source has its own Modulation > Volume Routing (Union) section; only one instance of a given mix is active; console: `au.Debug.Modulation.Enable.Matrix 1`. The page does not state whether the volume parameter value is linear; the quick start sets 0.25. Submix modulation destinations are not described there.

Stream caching and compression (UE 5.9 source `Private/SoundWave.cpp:65-67`, `Classes/Sound/SoundWaveLoadingBehavior.h`, `AudioPlatformConfiguration/Public/AudioCompressionSettings.h:28-53`, `SoundWave.h:349-363`):
- The default per-asset loading CVar in source is `au.streamcache.SoundWaveDefaultLoadingBehavior` (default `LoadOnDemand` = 3); Epic's overview page names it `au.streamcache.DefaultSoundWaveLoadingBehavior`, which does not match the source — [Audio stream caching overview](https://dev.epicgames.com/documentation/unreal-engine/an-overview-of-audio-stream-caching-in-unreal-engine). Behaviours: `Inherited` 0, `RetainOnLoad` 1 (first chunk stays in cache for the asset's lifetime, for zero-latency sounds), `PrimeOnLoad` 2, `LoadOnDemand` 3 (first chunk not loaded until played or primed), `ForceInline` 4 (all data outside the cache, non-streaming decode, set on the wave only).
- `FAudioStreamCachingSettings`: default `CacheSizeKB = 64 * 1024` (64 MB), `MaxChunkSizeOverrideKB = -1` (ignored when below 0), `bForceLegacyStreamChunking` false, zeroth chunk 256 KB. Epic's page says the Max Cache Size (KB) setting sits under Project Settings > Platforms > Windows > Audio > Compression Overrides > CookOverrides > Stream Caching and that a cache that is too small unloads sounds too quickly; a cache that overflows drops chunk requests.
- Compression types per sound (`ESoundAssetCompressionType`): `BinkAudio` (perceptual, all platforms), `ADPCM` (about 4x, cheap to decode, fixed quality), `PCM` (uncompressed, cheap to decode, large), `Opus`, plus a platform-specific format. Cook compression quality modifier default 1.0 (`Config/BaseEngine.ini:3424`).
- The project sets no audio streaming, cache or compression settings, so Shipping uses these defaults (`DefaultEngine.ini` read).

Quartz (UE 5.9 source `AudioMixer/Public/Quartz/QuartzSubsystem.h`, `AudioMixerClockHandle.h`, `Engine/Classes/Sound/QuartzQuantizationUtilities.h`, `AudioComponent.h:520-529`):
- `UQuartzSubsystem::Get(World)->CreateNewClock(World, ClockName, FQuartzClockSettings, bOverrideSettingsIfClockExists = false, bUseAudioEngineClockManager = true)` returns a `UQuartzClockHandle`. `FQuartzClockSettings` holds a `FQuartzTimeSignature` (`NumBeats` default 4, `BeatType` default QuarterNote, optional pulse override) and `bIgnoreLevelChange`. Clock handle functions: `SetBeatsPerMinute(World, Boundary, Delegate, ClockHandle, BPM)` (also `SetSecondsPerTick`, `SetTicksPerSecond`, `SetThirtySecondNotesPerMinute`), `StartClock`, `StopClock(World, CancelPendingEvents, Handle)`, `PauseClock`, `ResumeClock`, `ResetTransport`, `SubscribeToQuantizationEvent(World, Quantization, Delegate, Handle)`, `SubscribeToAllQuantizationEvents`, `NotifyOnQuantizationBoundary`, `GetDurationOfQuantizationTypeInSeconds(World, Quantization, Multiplier)`, `GetBeatProgressPercent`.
- `FQuartzQuantizationBoundary { Quantization (default None), Multiplier (default 1, min 1), CountingReferencePoint (default BarRelative), bFireOnClockStart (true), bCancelCommandIfClockIsNotRunning (false), bResetClockOnQueued, bResumeClockOnQueued }`. `EQuartzCommandQuantization` includes Bar, Beat, ThirtySecondNote through WholeNote, dotted and triplet values, and `Tick`.
- Scheduling a sound on a boundary: `UAudioComponent::PlayQuantized(World, ClockHandle, Boundary, Delegate, StartTime = 0, FadeInDuration = 0, FadeVolumeLevel = 1, FadeCurve)`.
- Quartz exists to solve timing between game, audio logic and render thread so playback is sample-accurate — [Quartz quick start (JP)](https://dev.epicgames.com/documentation/ja-jp/unreal-engine/quartz-quick-start); an equal-length-loop alignment limitation is reported in [a forum thread](https://forums.unrealengine.com/t/quartz-api-doesnt-allow-adjusting-start-time-when-pulled-from-queue/2546497).

MetaSounds creation and parameters (UE 5.9 source `Plugins/Runtime/Metasound/Source/MetasoundEngine/Public/`, `AudioExtensions/Public/AudioParameterControllerInterface.h`):
- Parameters from C++ on a `UAudioComponent`: `SetTriggerParameter(FName)`, `SetBoolParameter`, `SetIntParameter`, `SetFloatParameter`, `SetStringParameter`, `SetObjectParameter`, array variants, `SetParameters(TArray<FAudioParameter>&&)` (`AudioParameterControllerInterface.h:37-108`); the name is the MetaSound graph input's name.
- Authoring by script: `UMetaSoundBuilderSubsystem::Get()` (a `static` accessor) with `CreateSourceBuilder(BuilderName, OnPlayNodeOutput&, OnFinishedNodeInput&, AudioOutNodeInputs&, OutResult&, OutputFormat = Mono, bIsOneShot = true)`; `CreateSourcePresetBuilder(BuilderName, ReferenceSource, OutResult)`; literal creators (`CreateMetaSoundFloatLiteral` and similar); on the builder (`UMetaSoundBuilderBase`): `AddNodeByClassName`, `AddNode`, `ConnectNodes`, `ConnectNodeOutputToGraphOutput`, `AddGraphInputNode(Name, DataType, DefaultValue, OutResult)`, `SetNodeInputDefault`, `SetGraphInputDefault`, `AddInterface`, `Build(Options)`; `UMetaSoundSourceBuilder::Audition(...)` to play it. All are `UFUNCTION(BlueprintCallable)` so Python exposes them as `unreal.MetaSoundBuilderSubsystem` (the editor-time save-to-asset path was not traced). `UMetaSoundSource` derives from `USoundWaveProcedural`; its `OutputFormat` and an "Override Block Rate (in Hz)" setting (UI 0 to 1,000) are in `MetasoundSource.h:164`, `:184`.
- Node reference list (Random Get with weights and No Repeats, Trigger Repeat, Trigger Delay, Trigger Route, Wave Player with loop, ADSR and AD envelopes, Biquad, Ladder and State Variable filters, Compressor, Delay, Mono and Stereo Mixer, Crossfade of 2 to 8 inputs, InterpTo, Map Range, Noise (pink or white), Envelope Follower, Audio Bus Reader) — [MetaSound function nodes reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/metasound-function-nodes-reference-guide-in-unreal-engine) (read first 100,000 of 120,075 characters)

### Inferences
- Slow-motion recipe that fits the project (cost 1 to 2 hours): keep the voice class out of the mix; on hitstop or a parry freeze call `SetSoundMixClassOverride(World, SM_Slow, SC_World, 1.0, 0.7, 0.08, true)` (pitch 0.7, within the 0.4 to 2.0 clamp) and a low-pass `LowPassFilterFrequency` of 2,000 to 4,000 Hz on `SC_Music` and `SC_World`; on release `ClearSoundMixClassOverride(..., 0.3)`. The 0.4 floor means a time dilation of 0.1 cannot be matched in pitch unless `GlobalMinPitchScale` is lowered in Project Settings > Audio (up to 0.001 in the UI); a sound slowed to 0.4 is heard as a clear half-speed groan, so a separate sweetener (a low "whump" and a high ring) is the usual way to sell a 0.1 freeze. The project's `Base * Effect` dilation at `ACCombatSubsystem.cpp:487` would be the single place to also drive pitch.
- Because `SetGlobalPitchModulation` skips UI sounds, the simplest opt-out for a sound that must stay at pitch (a telegraph cue the player times against) is to play it as a UI sound; mind the pause behaviour.
- Stream caching: for about 250 short sounds and a few long beds (`Content/Audio` holds 252 files) the default 64 MB cache with `LoadOnDemand` risks first-play hitches; the project already pre-loads every asset object (`WarmAll`), but a loaded asset is not guaranteed playable immediately (Epic's overview) so for the sounds that must be instant (blows, parry, gunshots, tell) set `LoadingBehavior = RetainOnLoad` or `ForceInline` on the wave assets in `import_audio.py`; cost 20 minutes. Longer beds can stay streamed.
- A ready-to-use passive-mix option does not need code: set the Voice class `PassiveSoundMixModifiers` on a Music class instead of an external key; but the submix sidechain (section C) is cleaner and is only a few asset edits.

### Gaps
- `UAudioMixerBlueprintLibrary` behaviour of `SetSubmixEffectChainOverride` with a `USoundSubmix` that has its own effect chain (override replaces or stacks) was not traced.
- The editor-side save path for a script-built MetaSound (`BuildAndSaveToAsset` equivalent) was not found in the header grep.
- Whether Audio Modulation volume values are linear or dB per parameter was not read (parameter class sources not opened).


---

## F. Sourced figures that replace first-pass estimates

### Takeaway
Reverb times, hitstop frames, dialogue-chain basics, caption limits and generator licence terms now have sources; fight-sound layering and telegraph timing have only secondary sources, and several GDC and developer pages stayed unreachable (listed under Gaps).

### Cited Findings
Reverb time by room (replaces the section 3 estimates):
- Target mid-frequency RT60: classroom 0.5 s (range 0.4 to 0.6; ANSI S12.60 caps 0.6 s under 10,000 cubic feet), meeting room 0.6 s (0.5 to 0.7), library 0.6, restaurant 0.7, courtroom 0.8 (0.6 to 1.0), lecture hall 0.8, museum or gallery 0.9, cinema 1.0, multipurpose 1.3, gym about 80,000 cubic feet 1.5 s (1.2 to 1.8), worship space 1.8 s (1.5 to 2.2; speech-led 0.8 to 1.4), concert hall 1.8 to 2.2, cathedral 3.0 to 6.0, recording studio under 0.3; typical values: bedroom about 1,500 cubic feet 0.3 to 0.5 s, bathroom about 400 cubic feet 0.4 to 0.7 s; add 0.1 to 0.3 s of headroom if the target is for an unoccupied room — [Commercial Acoustics, target reverb times](https://commercial-acoustics.com/guides/target-reverb-times/)
- A second table differs: lecture hall or courtroom 1.0 to 1.5 s, concert hall 1.4 to 2.0, house of worship 2.0 to 10, studio 0.3, conference room or classroom 0.4 to 0.6 — [Biamp, Acoustic Parameters of Rooms](https://support.biamp.com/General/Audio/Acoustic_Parameters_of_Rooms) (the two pages disagree on courtrooms and churches; the Commercial Acoustics page also contradicts itself on worship and restaurants)
- Sabine: T60 about 0.161 x V / (S x a) with V in cubic metres, S total surface in square metres, a mean absorption (0 reflective to 1 absorptive); the Eyring form -0.161 V / (S ln(1 - a)) is better for small, highly absorptive rooms; low frequencies usually ring longer; speech rooms need shorter times — [Wikipedia, Reverberation](https://en.wikipedia.org/wiki/Reverberation)
- Early decay time matters more for intelligibility than RT60; C50 clarity is the speech measure — [Biamp](https://support.biamp.com/General/Audio/Acoustic_Parameters_of_Rooms)

Impact and weapon layering:
- Gunshot as five separate layers: transient (clipped before a limiter so the attack is not squashed, then transient-shaped), body (two or three mic signals, saturation for warmth), sub (kick samples plus bass enhancement with content near 80 Hz), mechanical (action and click sounds often placed a moment before the main transient), tail (mid-side clean-up of the mids, brightening near 2,900 Hz, faded in slightly); small timing offsets between transient and body strongly change perceived size and punch (no millisecond values given); several tails are made for indoor, outdoor and different distances; sounds are rendered at roughly their in-engine level — [Lior Ortega, FPS gun sound design](https://www.liortega.com/post/first-person-shooter-gun-sound-design)
- Hand-to-hand fights built in this order: a custom cloth-movement track per character as the base (irregular, mixing gentle long moves and short violent ones); impacts split into high, middle and low elements (skip the high element on body punches and the low element on face slaps; bone cracks or squishes on top for viciousness); shoves, blocks and falls on their own tracks; one whoosh per limb movement sitting slightly above the cloth level so it is felt more than heard (too loud turns it cartoonish); destruction (wood, glass) last with a low-frequency element under wall hits; hand weapons last with their own impacts and whooshes; aim for swells of movement with impacts at roughly the same height, no dB values given — [Designing Sound, Bruce Tanis on hand-to-hand fights](https://designingsound.org/2010/07/23/bruce-tanis-special-editing-hand-to-hand-fight-sound-effects/)
- Sword sounds: contact first, then resonance (thin blades ring), editors often cut whooshes too early; metal on metal gives a sharp ring while wood adds low impact under it; heavier blades read more thud than ring — [Pixflow](https://pixflow.net/blog/?p=90160), [Soundcy](https://soundcy.com/article/how-to-make-sword-sound), [Morphic](https://morphic.com/resources/sounds/sword-clash-sound-effects) (vendor pages via search summary; no frequencies or levels given; no primary breakdown of a parry found)
- A professional's punch typically blends three or four layers; foley punches can lack low-mid body; transient shaping glues layers; short grunts add the energy of the effort — [Motion Picture Association interview](https://www.motionpictures.org/2016/08/how-daredevils-emmy-nominated-sound-designer-makes-punches-pop/), [Joe's Daily](https://joesdaily.com/?p=89901), [Boombox](https://boombox-post.squarespace.com/blog/mailbag-how-to-design-a-fight-cloud) (via search summary)

Hitstop:
- Hitstop (hit stop, block stop) gives the sense of impact and weight; in Capcom's lecture example both characters freeze 8 frames on a hit, then the attacker is free after 9 frames of remaining action while the recipient needs 13 in total, so the attacker recovers 4 frames earlier; projectiles cause no hitstop for the thrower — [Capcom fighting-game column (archive copy)](https://web.archive.org/web/2025/https://game.capcom.com/cfn/sfv/column/131545?lang=en)
- Other figures (community, via search summary): about 8, 12 and 15 frames for light, medium and heavy in one series, 7 light and 11 heavy in another, generic guides 2 to 4 frames light and 6 to 12 heavy; sources disagree and hitstop length varies by design — [Ultra Combo thread](https://forums.ultra-combo.com/t/why-isnt-hitstop-duration-standardized/24838), [Capcom column](https://game.capcom.com/cfn/sfv/column/131545)
- At 60 frames per second, 8 frames is 133 ms, 12 is 200 ms and 15 is 250 ms (arithmetic).

Dialogue chain and level:
- A podcast-post chain: set each dialogue track to about -24 LUFS with automation at unity, then the final file normalised to the distribution target (example -18 LUFS); high-pass each voice at roughly 80 to 100 Hz; reduce low-mid resonance and excess brightness; compress gently at about 1.5:1 with a few dB of gain reduction; de-noise, de-click, de-ess; listen to every edit (tight edits cut room reflections, reverb may need adding back); ride levels per phrase, not per word; a dialogue-bus leveller with a gain range of a couple of dB — [Sound Radix, mixing dialogue](https://www.soundradix.com/tips/mixing-dialogue-in-audio-storytelling/)
- Other sources: de-ess in the 5 to 8 kHz area with the lightest setting that works; compression from 1.5:1 to 3:1 depending on the source — [Violet Recording](https://violetrecording.com/how-to-mix-a-podcast/), [Be a Better Podcaster](https://beabetterpodcaster.kit.com/posts/a-step-by-step-guide-to-better-audio) (disagree on ratio)
- One unofficial game-audio guide: voice 0 dB as reference, player effects -3 to -6, enemy effects -6 to -9, music -6 to -12, music and ambience -6 to -9 under dialogue — [Game Audio Principles](https://www.mdskills.ai/skills/game-audio) (low authority; the project's measured kinds sit voice about -15, shots -16, blows -19, feet -24, music -16 dBFS loudest-400-ms)
- A game's mixing method: choose an anchor (the element that always takes priority) and pillars (information-bearing feedback sounds), set priority rules and cull, import each category at consistent volume, group into buses, use sends for shared reverb, snapshots for states, ducking so key sounds cut through, attenuation so distant sounds get quieter and duller, and HDR for masking — [Game Audio Learning Portal, mix and QA](http://guava-gold-ceet.squarespace.com/knowledgebase/how-to-mix-and-qa-test-your-game)

Telegraphs and timing:
- One article's figures: reaction to a sound is about 170 ms versus about 250 ms to a visual; the eye can take in many things at once but the ear follows one sound at a time; give each attack its own sound when players must tell attacks apart (Devil May Cry), share a cue across a category when a uniform response is wanted (Furi); distinct attack and hit-reaction sounds make combos executable by ear (Skullgirls); give look-alike moves different sounds — [Critical Points, audio cues in action games](https://critpoints.net/2017/02/02/audio-cues-in-action-games/)
- Not reached: the Paragon audio-telegraph interview and the Expedition 33 parry-audio write-up (403 and archive 404).

Captions and subtitles:
- Xbox Accessibility Guideline 104: lines of 40 characters or fewer, at most 2 lines (3 exceptionally); speaker name shown when a new speaker starts, colour only together with a name; background with adjustable opacity 0 to 100 percent and colour; text scalable to at least 200 percent; at least one sans-serif font; toggles for dialogue, background chatter and ambient sounds; subtitles on by default at first launch or settable before the first cinematic; live preview; caption important non-speech sounds, music and tone; `<` and `>` arrows for off-screen sources; text at the bottom; captions persist into recordings — [Xbox Accessibility Guideline 104](https://devdocs.xbox.com/gaming/accessibility/xbox-accessibility-guidelines/104)
- Netflix: 42 characters per line, 2 lines, 20 characters per second for adults (17 for children), sound descriptions in lowercase square brackets, only plot-relevant sounds — [Netflix style guide](https://partnerhelp.netflixstudios.com/hc/en-us/articles/217350977-English-Timed-Text-Style-Guide)

Generators: limits and licences:
- ElevenLabs sound effects: 0.1 to 30 seconds per generation, a looping option for seamless ambience (example: 30 s of rain), prompt influence (high literal, low creative), WAV at 48 kHz for non-looping effects and MP3 otherwise, wording such as impact, whoosh, ambience, one-shot, loop, stem, braam, drone helps, exact repetition counts are not always followed — [ElevenLabs sound effects](https://elevenlabs.io/docs/overview/capabilities/sound-effects)
- ElevenLabs speech: speed setting 0.7 to 1.2; too many pause tags can speed speech up or add artefacts; delivery tags can be spoken aloud and need removing in post; generate more than once and choose the take for consistent pronunciation — [ElevenLabs best practices](https://elevenlabs.io/docs/overview/capabilities/text-to-speech/best-practices)
- ElevenLabs terms: free plans are non-commercial, paid plans may be commercial subject to the Prohibited Use Policy; the user keeps rights in the output as between the parties; output may not be unique — [ElevenLabs terms](https://elevenlabs.io/terms-of-use)
- Suno terms: Pro and Premier subscribers receive an assignment of Suno's rights in output (no guarantee that copyright exists); Free and Basic users may only use output for personal, non-commercial purposes; commercial use of an output needs a permitted download under the subscription tier; remixes personal use only; do not remove watermarks or metadata — [Suno terms](https://suno.com/terms)
- AI music and speech artefacts: shimmer, hiss and a missing top end; diagnose first (a steady whistle or hum responds to a notch filter before broadband noise reduction), profile noise on an isolated passage, avoid aggressive cleaning that makes audio sound "underwater", compare with another generation before spending repair time — [Jack Righteous guide](https://jackrighteous.com/en-gb/blogs/guides-using-suno-ai-music-creation/reduce-ai-music-noise-fix-shimmer-hiss-in-suno-ai) (secondary; voice and music, not sound effects)

Music:
- Interactive music techniques from a published game score: horizontal resequencing (loopable chunks that move to a new section or repeat, for momentum, mood, cadence and seamless change), vertical layering (drums, bass, lead, accompaniment, vocals added or removed to build or release tension), stingers and embellishments (reward, support mechanics, smooth transitions), runtime processing with filters and effects to embed the music in the world; start from the narrative purpose — [Audiokinetic, interactive music (archive copy)](https://web.archive.org/web/2025/https://www.audiokinetic.com/en/blog/how-to-use-interactive-music-to-score-gameplay/)
- Tempo references (secondary): a typical mid-intensity tension cue near 105 BPM within 95 to 160 BPM; a stock "duel" track at 84 BPM opening on low strings; ostinato string and percussion backbones in steady 4/4 — [Cinematic Composing](https://cinematiccomposing.com/tc-course-composing-a-tension-cue), [Shockwave-Sound listing](https://shockwave-sound.com/stock-music-track/5227/the-duel), [UJAM](https://www.ujam.com/blog/duel-of-the-fates-john-williams-music-theory-breakdown-chords-rhythm-choir-orchestration/)

Murch's primary text (read from the Transom PDF, April 2005 issue):
- Speech ("encoded") and music ("embodied") are the ends of a conceptual spectrum with sound effects between as "sound-centaurs"; the Law of Two-and-a-Half: for sounds of the same "colour" three layers congeal into a group, so clarity plus density is found at not quite three layers; with sounds spread across the spectrum the total can be about five layers (dialogue, music, "cool" linguistic effects such as footsteps, "warm" musical effects such as atmospheres, and balanced effects); a "moment" for the rule is any five-second stretch; if layers pile into one colour the limit falls to two and a half; dialogue is placed in the centre regardless of screen position while warmer sounds get full stereo and footsteps are usually centred unless they are the point — [Walter Murch, Transom Review April 2005](https://transom.org/wp-content/uploads/2005/04/200504.review.murch_.pdf)
- Silence: a sudden cut to silence works when it comes with a change of location ("locational silence") and gives a "cliff of silence" that lets the music build again; silence inside one scene must be approached on a curve (too fast jolts, too slow lets sound flood back); absolute silence is not reached, a single thin sound remains ("the silence of the orchestra around the single flute"); you must "invoke the possibility of the sound"; metaphoric sound that does not match the picture makes the audience search for patterns — same Transom PDF
- Womb tone: hearing develops about four and a half months after conception, and the newborn finds silence threatening — same Transom PDF
- J cut: the next scene's audio overlaps the previous scene's picture; L cut: the previous scene's audio overlaps the next picture; split edits hide transitions and keep conversations from feeling like a tennis match — [Wikipedia, Split edit](https://en.wikipedia.org/wiki/Split_edit)

Horror and tension (secondary): the best tension often sits in the gaps between sounds; silences that grow longer with each return of sound harsher; textural sounds (scraping, breath, creaking wood) blur score and effects; a 20 Hz threshold is cited for infrasound with doubts about film claims — [LBB Online](https://lbbonline.com/news/horror-sound-designs-secrets-how-audio-experts-craft-bone-chilling-scares), [Tonal Chaos](https://tonalchaos-trailers-website.pages.dev/blog/horror-trailer-music-sound-of-fear/), [Atlas Obscura](https://www.atlasobscura.com/articles/how-the-hidden-sounds-of-horror-movie-soundtracks-freak-you-out.amp)

### Inferences
Room reverb values, now anchored (arithmetic is mine; absorption values are assumptions):
- Kitchen (about 4 x 3 x 2.5 m = 30 m3, surface 59 m2) by Sabine: a = 0.1 (tile, glass) gives about 0.8 s; a = 0.2 (cupboards, a table) gives about 0.4 s. Use `DecayTime` 0.5 to 0.8 s. Bedroom: the Commercial Acoustics typical value of 0.3 to 0.5 s applies, so `DecayTime` 0.35 to 0.45 s with a high `DecayHFRatio` loss (0.5 to 0.7). Stair: narrow and hard, 0.8 to 1.2 s. Court (large hall, say 15 x 10 x 7 m = 1,050 m3, surface 650 m2): a = 0.1 gives 2.6 s, a = 0.2 gives 1.3 s; real courtroom targets are 0.6 to 1.5 s, so pick 1.2 to 1.8 s for a grand film court and say so. Hall brawl (large gym-like space): 1.2 to 1.8 s. Burning house: shorter than the cold house, 0.6 to 1.0 s (fire noise masks the tail). Roof: open air has no late reverb; use a short, quiet reflection (about 0.3 to 0.6 s of very low-gain tail) or none (no source; design judgement).
- Starting `WetLevel` is judgement: the engine default is 0.3; keep each room's wet 0.1 to 0.3 and raise only the court.

Hitstop audio: with hitstop of 8 to 15 frames (133 to 250 ms at 60 fps) and post-masking of about 100 ms, hold the impact tail through the freeze, duck other layers for the freeze length, and let the next sound start on release. The project's freeze duration lives in the combat subsystem; match audio hold to it.

Telegraph audio: with a sound reaction near 170 ms and visual near 250 ms (one article's figures), a cue 200 to 300 ms ahead of the blow gives time to answer by ear; keep a separate sound per attack kind in the knife duel (where the player must tell blows apart) and shared cues in the brawl (uniform response), following the Devil May Cry versus Furi contrast.

Dialogue loudness consistency for generated lines: normalise every line to the same short-term loudness (the project's remaster targets speech -19 LUFS), high-pass at 80 to 100 Hz, de-ess lightly at 5 to 8 kHz, compress about 1.5:1 to 3:1 for 2 to 4 dB, then ride phrases; trim generator-spoken delivery tags in post; for pickup or consistency generate two or three takes and pick one (the ElevenLabs advice). Court versus memory: apply the difference at play time through submix chains (court reverb with RT near 1.2 to 1.8 s and dry close voice; memory with a 3 to 4 kHz low-pass and a longer wet tail; radio as a 300 to 3,400 Hz band-pass from the telephone band) so the same recording serves both.

Licensing: the jam rule asks that generated content be logged by tool; for sound this means the paid tier must have been active when each file was made (Suno free-tier output is non-commercial and a later subscription does not change it, per the terms read); keep the generation date and tier in the DEVLOG ledger; avoid Suno remixes (personal use only).

### Gaps
- Not reachable or not found: Sony ASWG-R001; GDC talks themselves (only descriptions); the Paragon telegraph interview; the Expedition 33 parry write-up; BBC subtitle guidelines (404); Game Accessibility Guidelines subtitle page (404); Krotos punch video (layers only in video); Material Design sound page (empty to the fetcher).
- No sourced numbers found for: parry or blade-on-bullet layering, indoor versus outdoor gunshot tail times, occlusion cutoff and attenuation values (one search found only a Hitman-talk mention of a mild -9 dB obstruction, from a secondary summary), loudness of footsteps relative to speech (only an unofficial guide), grief or sparse scoring techniques, courtroom walla.
- ElevenLabs and Suno terms change often; read at time of use.


---

## G. Subjects added in pass 2 (laptop speakers, generated audio, procedural audio, UI, music cues, QA)

### Takeaway
Most of these have thin primary sources; the section gives what is cited and marks the rest as working plans (ESTIMATE or design judgement) so the reader can see which is which.

### Cited Findings
- Laptop and small speakers: phone-speaker measurements show output falling from about 1 kHz upward, 4 to 5 kHz needs care, and many players do not set systems up as expected, so aim for a neutral mix and do not use mastering EQ to chase hardware — [Audiokinetic phone measurements (archive)](https://web.archive.org/web/2025/https://audiokinetic.com/en/blog/loudness-and-frequency-response-on-popular-smart-phones), [Audiokinetic mastering (archive)](https://web.archive.org/web/2025/https://audiokinetic.com/en/mastering-a-game-with-wwise-part1)
- Bass on small speakers (secondary): add harmonics (a distorted, high-passed copy under the clean sound) and put EQ boosts above about 80 Hz instead of below; check the mix in mono; disable Windows loudness equalisation and vendor DSP when testing; test on main monitors, headphones, a laptop and a small speaker in turn — [Sonarworks](https://www.sonarworks.com/blog/learn/make-your-mix-sound-great-on-small-speakers), [MusicRadar](https://musicradar.com/tuition/tech/9-ways-to-make-your-mixes-sound-great-on-lo-fi-systems-193118) (via search summary)
- Loudness checking: measure over 30+ minutes of representative play, true peak at or below -1 dBTP, graph momentary and short-term loudness to find problem moments — [Designing Sound, loudness in game audio](https://designingsound.org/2013/02/loudness-in-game-audio/), [Audiokinetic mastering (archive)](https://web.archive.org/web/2025/https://audiokinetic.com/en/mastering-a-game-with-wwise-part1)
- Audio QA: test edge cases (footsteps when material changes, repeated physics impacts, loops that should stop), use debug tools that explain why a sound did not play, and log each bug with cause, location, reproduction steps and status; check the whole mix in context — [Game Audio Learning Portal](http://guava-gold-ceet.squarespace.com/knowledgebase/how-to-mix-and-qa-test-your-game)
- Procedural audio in Unreal: MetaSounds Templates Quick Start covers procedural footsteps, randomised weapon fire and ambient layers; the Pages feature scales playback performance; the Builder API creates MetaSounds from script — [MetaSounds index](https://dev.epicgames.com/documentation/en-us/unreal-engine/metasounds-in-unreal-engine); node list in section E
- The project already ships a loopback listening script: `listen.py` records the engine's final mix per beat and prints loudness and peak — UE project fact in `docs/FACTS.md:148-151`
- UI sounds (secondary): keep them short (taps 30 to 150 ms, confirmations a little longer), use sound sparingly, scale weight to the importance of the action, keep one tonal family, separate frequency bands to avoid masking, let players mute them — [Violet Recording UI sounds](https://violetrecording.com/how-to-design-ui-sounds/), [UX Planet](https://uxplanet.org/dos-and-don-ts-of-sound-in-ux-766178f1ae95) (secondary; figures differ between sources)

### Inferences
Making generated sound effects usable (ESTIMATE; sources are generator documentation and one repair guide, not a sound-design reference):
1. Trim to the first and last audible sample and add a 2 to 5 ms fade in and a 10 to 30 ms fade out to stop clicks; remove DC offset.
2. High-pass at 40 to 80 Hz for effects and 80 to 100 Hz for voice; low-pass or shelf the top if the generator leaves a hash above 12 kHz; if there is a steady whistle or hum use a notch before broadband noise reduction (repair guide above).
3. Keep the dry hit and generate or add tails separately so the engine reverb places it (Ortega's separate tail layer, Violet's advice).
4. Build impacts as three or four aligned layers from separate generations (crack, body, low thump, ring), align peaks within 1 to 3 ms, shape the transient, and render each as its own take; generate each layer with a short prompt using the cited vocabulary (impact, whoosh, one-shot, braam, drone).
5. Loops: use the generator's loop option (ElevenLabs) or crossfade the last 0.5 to 2 s onto the first 0.5 to 2 s with equal-power curves at a zero crossing; check the seam by looping 10 repeats at full volume; avoid single recognisable events (a bird, a drip) inside a bed so repetition is not obvious, and play those as separate randomised one-shots.
6. Normalise by the project's loudest-400-ms method (`sound_levels.py`) after cleaning, and re-run it, since cleaning changes the loudest window.
7. Compare a second generation before repairing a bad one (repair guide), consistent with the project's one-attempt spend rule.

Music cues that fit scenes (design suggestions anchored to the cited tempo and layer sources; the instrumentation is craft judgement and must be heard to be judged):
- Court: sparse and cold; no melody under speech, a low drone or a single sustained string with no pulse; keep it under 0.5 of the film's music loudest-400-ms level; stingers for the three counts and the plea. Silence for the verdict (Murch: invoke the possibility of sound).
- Night walk in the house: no music or a very quiet low tone; the clock tick, drip and tap are the "score"; small unexplained sounds at long random intervals; textural, unpitched material rather than melody (horror sources).
- Knife duel in the bedroom: small, close, slow: tempo 80 to 90 BPM (a stock duel track is 84 BPM), low strings, a muted pulse; vertical layers of drone, pulse and a high bowed tone; a layer drops out during each parry window so the exact-parry stinger lands in an open space.
- Roof gun duel: wider and cooler; tempo 95 to 105 BPM (the cited tension-cue figure); sustained high pad with a plucked or struck pulse; one stinger on each bullet cut in the key of the bed.
- Hall brawl in black and white: driving, 120 to 140 BPM, percussion-led ostinato with strings (the cited ostinato backbone); vertical layers by enemy count.
- Grief (after Vee): one instrument, slow, no percussion, 60 to 70 BPM or free time; enter only after the effects have fallen away (Murch's slope to silence) and keep it quiet; no source found for grief-specific scoring.
- Fire: low drone and a roar bed rather than melody until the final stage; the music is allowed back only after the fire sound peaks.
Stingers and transitions: write stingers in the key of the bed they land on or in an unpitched hit to avoid clashing (secondary guidance); end each cue on a held tone or a downbeat so a 1 to 3 s equal-power crossfade is hidden under an impact or a cut; keep all cues for one scene at one tempo. Quartz is only worth its 3 to 6 hours if the generated music is delivered to a fixed tempo grid with whole bars; otherwise use the project's existing `SetBed` crossfade (`ACSoundBank.cpp:379-407`) with a 1 to 3 s fade.

Silence and dynamics as drama: apply Murch's two cases. A cut to silence at a change of place (the cut from the court to the house, from the house to the fire) and a gradual slope into near-silence inside a scene (the walk to the bedroom), never absolute silence; return with a stinger or a held tone. In the mix this is a Control Bus Mix or a music fade, not a bus mute, and it is scene-wide, so it must be tested on laptop speakers where low drones vanish and the silence reads louder.

Three-device mix test (about 90 minutes, once per candidate build): (1) laptop speakers at the usual listening volume, with Windows loudness equalisation off; (2) closed headphones; (3) small external speaker or a phone speaker as the worst case. On each, play beats 1 to 3 (court, kitchen, bedroom), one fight and the fire; check with `listen.py` that no peak exceeds -1 dBFS and the whole film is near -21 LUFS; listen for: every line intelligible without subtitles, feet never above blows, a parry audible over music, no clipping on the shot, no click at bed changes, no beat where two lines overlap. Use two reference tracks: a film dialogue scene and a game fight at the same output level for comparison (reference-track practice is secondary; no source found for the exact method).

### Gaps
- No primary source for generated-SFX cleaning, loop making, UI-sound numbers or music tempos per scene; steps are design judgement.
- Material Design's UI sound page could not be read.

---

## H. Ranked lists

Costs are the working time of one person with the editor open, doubled per the project's estimating rule; "he hears it" means the human must play to judge. Each item names the judged category it lifts. Rank is value per cost, using the audit in section D and the sourced figures above.

### The ten most valuable small changes (each under about 90 minutes)
1. Make the instant sounds instant (30 minutes; Fun, Gameplay): in `import_audio.py` set the wave `LoadingBehavior` to `RetainOnLoad` (or `ForceInline`) for blows, parry, shots, the tell and feet, because a loaded asset is not guaranteed playable at once (Epic's stream-caching overview) and the project sets nothing (`DefaultEngine.ini:54-55`).
2. Fix the voice-versus-effects gap (10 minutes plus a play; Audio): `ACSoundBank.cpp:321` lifts effects 2.9 dB while the voice path lifts 4.6 dB, a net 1.7 dB, against the `sound_levels.py` intent of 4.6; lower `EffectsLift` toward 1.0 or raise `VoiceLift` and let him hear it (his blind-play note was that effects hid the dialogue).
3. Concurrency groups (60 minutes; Audio, Gameplay): create `USoundConcurrency` assets (feet max 4 and retrigger 0.08 s, blows max 6 stop-lowest-priority, shots max 4, cloth max 3, crowd max 6) and pass them in the four calls that pass null (`ACSoundBank.cpp:309`, `:321`, `:338`, `:400`); defaults are 16 per group and 32 channels, so nothing limits a fight today.
4. Level and pitch spread on every non-voice sound (15 minutes; Audio): in `Play` apply a random +/-1 to 1.5 dB and a small pitch spread when the caller gives none, on top of the existing three takes (`PickTake`, `:182-209`).
5. Silence where it counts (20 minutes; Audio, Theme): fade the music out 1 to 2 s before the verdict and before the first line in the bedroom, leave room tone only, and return with a stinger; one `Music(None, fade)` call per beat (Murch's locational silence and slope).
6. Sound bridge across the court-to-house cut (30 minutes; Theme, Audio): start the next scene's `Ambience` 0.5 to 1.5 s before the picture cut and let the old one run out over 1 s, using the existing `FadeSeconds` path (`:379-407`); this is the J and L cut.
7. Slow-motion pitch at the one place time dilation is set (45 minutes; Fun, Audio): at `ACCombatSubsystem.cpp:487` also call `SetGlobalPitchModulation(World, Clamp(dilation, 0.6, 1.0), 0.08)`; engine clamps at 0.4 to 2.0; accept that voices slow too in a freeze or mark the telegraph cue as a UI sound; he hears it.
8. Captions to the Xbox and Netflix limits (60 minutes; Audio as accessibility): speaker name on a new speaker, 40 to 42 characters and 2 lines, background box with adjustable opacity, on by default, bracketed lowercase stage directions (`ACHUD.h:30`, `ACDirector.h:110`).
9. Footsteps by gait and wetness (45 minutes; Audio, Fun): scale `ACFoley::Step` level and pitch by speed (`:463-480`), add a quiet wet layer for the first 30 s indoors after the rain, and roll off below 150 Hz in the source files; the human's complaint was feet too loud, so also take another 2 dB off `Level` (`:467`).
10. Telegraph cue lead time (30 minutes; Gameplay): check in `ACDirector` that the `tell` sound starts 200 to 300 ms before the blow lands and carries a different sound per blow type in the knife duel, with a shared cue in the brawl (cited reaction figures: about 170 ms audio versus 250 ms visual).

### The ten most valuable larger changes
1. Bus tree plus voice-keyed sidechain plus master limiter (3 to 5 hours; Audio): section C steps 1 to 7; replaces `Duck` (`:347-377`), ends the multiply-by-3.8 clipping risk (`:33`, `:466`), and makes the dialogue anchor mechanical.
2. Reverb per room (4 to 6 hours; Audio, Visuals): one `SubmixEffectReverb` or `UReverbEffect` per space with `DecayTime` from section F (bedroom 0.35 to 0.45 s, kitchen 0.5 to 0.8, stair 0.8 to 1.2, court 1.2 to 1.8, hall 1.2 to 1.8, fire 0.6 to 1.0), switched by `SetSubmixEffectChainOverride` at beat changes (safer than the Beta Audio Gameplay Volumes), with a per-kind send; the short bedroom reverb on the duel is the single most audible change.
3. Layered, aligned fight sounds (4 to 6 hours, plus generation spend; Fun, Audio): rebuild the parry, blade hit, bullet cut and shot as three to five layers each (Ortega and Tanis recipes: transient, body, sub, mechanical, separate tail; high-mid-low impact split; whoosh just above the cloth), three takes each, rendered through `sound_levels.py`.
4. Scene state mixes (2 to 3 hours; Audio, Theme): Control Bus Mixes or Sound Mixes for court, house, duel, roof, brawl and fire, activated from the director with 0.5 to 2 s fades (`ActivateBusMix`, `UpdateMix`), including a laptop-speaker mode.
5. Slow-motion and hitstop audio treatment through Sound Classes (2 hours; Fun): `SetSoundMixClassOverride` with class pitch 0.7 and a 2 to 4 kHz low-pass on world and music while voices keep their pitch, a hold on the impact tail for the 8 to 15 frames of hitstop, and a release whoosh.
6. Adaptive music for the fights (4 to 8 hours including generation; Fun, Audio): two or three synchronised stems per fight (drone or bed, pulse, high layer), intensity driven by enemy count or exchange, stingers in key for parry and bullet cut, a layer drop in parry windows; Quartz only if the stems share a fixed tempo.
7. The court-versus-uncut device (3 to 4 hours; Theme, Ambition): the same event mixed three ways through submix chains (record mix narrow and dry with no room tone; defence version warmer; uncut full range with the room's own sound), so the player hears what the court left out.
8. Procedural beds in MetaSounds (3 to 5 hours; Audio, Visuals): one fire graph with an intensity input (crackle, roar, rush, low-pass), one rain-after-rain and drip graph with a randomised trigger, one footstep graph with surface and speed inputs; driven with `SetFloatParameter`; judged against the existing loop beds.
9. Voice placement and consistency (2 to 3 hours; Audio): per-scene voice chains (court reverb, memory low-pass and longer tail, radio band-pass 300 to 3,400 Hz), one loudness pass over all 109 lines to the -19 LUFS target with a de-ess at 5 to 8 kHz, and a check of every line without subtitles.
10. Mix QA on three devices and the packaged build (2 to 3 hours; Audio): the three-device test in section G, `listen.py` per beat on the Shipping package, edge-case log (feet on material change, repeated impacts, loops that should stop), plus a mono and a night-mode option (1 to 2 hours more) built as a Control Bus Mix.

### Gaps
- Costs are my estimates, doubled; no source gives costs for these tasks.
- Ranking is judgement from the audit and the cited facts; "he hears it" items cannot be validated by self-play.
