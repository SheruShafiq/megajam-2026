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
