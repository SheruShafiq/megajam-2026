# Game interface, HUD, UX and accessibility craft (third-person cinematic action, Unreal Engine 5, code-drawn HUD)

Scope note. About 20 tool calls were used (the brief's cap is 15, exceeded because the Microsoft pages were fetched whole). Primary sources actually read in full: the Xbox Accessibility Guidelines (XAG) 101, 102, 104 and 107 (Microsoft Learn, pages dated 2026-11-13), the Game Accessibility Guidelines full list, Epic's DPI-scaling, UMG-optimisation and Common UI pages (via search or fetch), NN/g's animation-duration page (via search summary). Everything marked **[unsourced]** is my craft knowledge or an estimate that I did not verify on the web in this session; the report writer should treat it as a recommendation, not a citation. Engine version: Epic pages found were for the current docs site (version not stated on page) and the 4.26/4.27 DPI how-to; 5.9 specifics were not found. Reading the code was limited to counts: the HUD is `ACHUD.cpp` (about 97 hits for subtitle, canvas draw, DPI, safe-zone and related terms, so a subtitle/draw/scale path exists); I did NOT find any `ac.*` console variables for subtitle size, reduce-motion, colour-blind or hold/toggle in the HUD (the grep matched only `ac.KeyCaps` and `ac.Workprint*`), which suggests those accessibility options do not exist yet (estimate: confirm by reading the settings code).

## 1. Interface model (diegetic, spatial, meta, non-diegetic) and what suits this game

### Takeaway
The standard four-way model comes from a 2009 Chalmers thesis and sorts every element by two questions: is it in the story world, and is it in the 3D space. The film-strip HUD is a *meta* or non-diegetic hybrid that can be pushed diegetic ("the take", "the slate"), which is the cheapest route to "in theme".

### Cited Findings
- Fagerholt and Lorentzon (2009, Chalmers, "Beyond the HUD") defined four types: diegetic (in story and in 3D space), meta (in story, not in space), spatial (in space, not in story) and non-diegetic (neither) — [summary of the model](https://sbanderas.folio.uoc.edu/?p=340), [Game Developer overview](https://gamedeveloper.com/design/user-interface-design-in-video-games)
- Named examples: Dead Space holographic interface (diegetic), a racing game's speed readout (meta), Xenoblade Chronicles 2 dig-site icons and World of Warcraft floating names (spatial), classic HUD bars (non-diegetic); the categories blur and papers use different vocabularies (Schild and Masuch: extra-diegetic, intra-diegetic) — [Game Developer / search summary](https://gamedeveloper.com/design/user-interface-design-in-video-games)
- Sekiro: during boss fights two posture bars appear, the enemy's on top and the player's below; a full posture bar allows a deathblow regardless of health — [Ludo guide](https://www.ludo.guide/guide/sekiro-shadows-die-twice/getting-started/user-interface-ui-explained), [Game Developer](https://www.gamedeveloper.com/design/how-i-broke-sekiro-shadows-die-twice)
- Elden Ring: its posture level of enemies is never visible, which one writer calls a missed tactical chance; its HUD is minimal by design and divides players — [UX Design write-up](https://uxdesign.cc/the-ux-and-ui-of-elden-ring-42036ad0e24c)
- A critique of Elden Ring lock-on: deliberate choices should not be overridden by a system's guess — [UX Design](https://uxdesign.cc/improving-elden-rings-lock-on-experience-3207035bea28)
- Fenyx Immortals Rising shows an incoming-attack direction as a white arrow with black outline from the player towards the attacker; For Honor outlines icons in black then white so they read on any background — [XAG 102](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102)

### Inferences
- Map the film strip: five frames = health (non-diegetic by default); to make it meta/diegetic, burn the frame on the film itself and let the same strip appear in the court-record look, so one object carries state. Cue marks top right before a cut are a genuine diegetic film idiom (the "cigarette burn") and can double as a warning for a forced camera take.
- Parry window, posture, off-screen attacker, lock: use shape and position, not colour. A thin ring that closes on the single reticle dot (the window), a small chip or notch on the dot for a locked target, and an edge arrow with outline (as Fenyx does) for an off-screen attacker. Cost: 2-4 hours each in canvas code. **[unsourced design recommendation]**
- Show enemy stagger (Sekiro lesson): show it only for the attacker currently committing, as a short arc, so the player learns the rule without a persistent bar. **[unsourced]**

### Gaps
- No primary design talk on damage-direction indicators (arc vs arrow vs vignette) was fetched; no GDC page found in the budget. Game UI Database and Interface In Game were not queried.

## 2. Motion in the interface (easing, durations, ghost bars, typewriter)

### Takeaway
Most UI animation belongs between 100 and 500 ms, scaled to distance and complexity; entrances are slightly slower than exits. For a serious tone use short, decelerating eases with no bounce.

### Cited Findings
- NN/g: most animations 100-500 ms depending on complexity and travel; simple feedback (toggle, checkbox) about 100 ms; modal-style transitions 200-300 ms; 400 ms is very slow and suits large travel only; entering objects usually need slightly longer than exiting ones; animations are usually too long rather than too short — [NN/g, animation duration](https://nngroup.com/articles/animation-duration)
- Some sites attribute a 200-500 ms "optimal" range to NN/g; that is not the wording of the NN/g article (treat as unverified) — [search summary](https://nngroup.com/articles/animation-duration)
- Epic's UMG performance ranking of animation approaches, cheapest first: material-only animation (no CPU cost), script-driven animation without Sequencer (low), Sequencer/UMG animation (high), anything that changes layout or render transforms (most expensive, invalidates layout each frame) — [Epic, Optimization Guidelines for UMG](https://dev.epicgames.com/documentation/en-us/unreal-engine/optimization-guidelines-for-umg-in-unreal-engine)
- Epic says to use Blueprint-style scripted animation for short, frequent animations like damage numbers because Sequencer adds start-up cost — same source.
- Material Design 3 duration/easing tokens could NOT be retrieved (the fetch returned only the title) — [Material 3](https://m3.material.io/styles/motion/easing-and-duration/tokens-specs)

### Inferences
- Because the HUD is canvas-drawn, the cost is not Slate invalidation at all: the cost is your own per-frame draw calls. Cheap code-driven tweens (a float per element, `FMath::InterpEaseOut` or a cubic-bezier function) are the right tool. **[unsourced engineering judgement]**
- Starting values for tuning (all **[unsourced, estimates]**): enter 220-280 ms, ease-out cubic (fast start, soft stop), 6-12 px slide; exit 120-160 ms ease-in; emphasis pulse (a frame burning) 90 ms attack, 350 ms decay; stagger 40-60 ms between frames in the strip; ghost damage bar: the real value drops at once, a pale "ghost" segment holds 350-450 ms then drains at roughly 1.5 x the loss per second; counters tick up over 400-700 ms with ease-out; typewriter 25-40 characters per second for notes, instant for subtitles (subtitles should be whole lines, not typed). Overshoot only on non-serious elements; for this tone use none or under 3 percent.
- Reduce-motion switch: one global float multiplies all slide distances to 0 and durations to 60 percent while keeping fades. Cost: 1-2 hours if every tween reads the same helper.

### Gaps
- No sourced figures for ghost-bar timing, typewriter speed or stagger; these are estimates. Material and Apple motion specs were not retrieved.

## 3. Typography, layout, safe zones, scaling (1080p, 1440p, 4K, ultrawide)

### Takeaway
XAG gives hard minimums: body text 18 px at 1080p on PC (26 px for console/TV), 4.5:1 contrast for standard text and 3:1 for large text; Unreal's DPI curve scales UI by Shortest Side by default practice, which is the safe rule for ultrawide.

### Cited Findings
- Minimum default text size (body height from lowest descender to highest ascender): console 26 px at 1080p and 52 px at 4K; PC/VR 18 px at 1080p and 36 px at 4K — [XAG 101](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101)
- Players should be able to scale text to 200 percent of the minimum; glyphs and icons must scale with it; icon-inner text must also meet the minimum — [XAG 101](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101)
- Provide at least one sans-serif option and, if a stylised font is used, a plain option; fonts must contain the full character set — [XAG 101](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101)
- For multi-line blocks: line width at most 80 characters, leading at least 1.5, paragraph spacing at least 2 x line spacing, letter spacing at least 0.12 em, word spacing at least 0.16 em, left/right aligned not centred or justified (or user-adjustable) — [XAG 101](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101)
- Sentence case rather than all caps for lines of text (one or two-word labels exempt) — [XAG 101](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101)
- Contrast: standard text 4.5:1; large text 3:1 (large = 36 px at 1080p on PC, 52 px on console); inactive 3:1; high-contrast mode 7:1; where the background is not solid measure against its lowest-contrast area; logotypes and decoration are exempt; text should not be baked into images — [XAG 102](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102)
- Outlines: Fenyx text carries a black outline to read on any background — [XAG 101](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101)
- Measuring tools named: Accessibility Insights for Windows, Colour Contrast Analyser, Color Oracle (colour-blind simulator) — [XAG 102](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102)
- Unreal DPI: Project Settings > User Interface has Application Scale, DPI Scale Rule (Shortest Side, Longest Side, Horizontal, Vertical) and a DPI Curve; Shortest Side is described as most common — [Epic, DPI scaling](https://dev.epicgames.com/documentation/unreal-engine/dpi-scaling-in-unreal-engine)
- Epic's 4.27 how-to: design at scale 1.0 and let the rule scale; anchor widgets that drift; default curve treats 1080p as 1.0 and scales linearly; Epic staff say non-uniform scaling is unlikely to be added — [4.27 UMG scaling how-to](https://docs.unrealengine.com/4.27/InteractiveExperiences/UMG/HowTo/ScalingUI), [forum thread](https://forums.unrealengine.com/t/ui-scaling-strategies-for-multi-platform-support/2729230)
- Forum report that the curve reads the X axis and ignores Y, causing trouble off 16:9 (a community claim, unverified) — [forum](https://forums.unrealengine.com/t/dpi-curve-doesnt-work-as-intended/346660)

### Inferences
- Canvas HUD: the canvas does not apply UMG DPI scaling. Compute one scale as `ViewportHeight / 1080.f` (equivalent to Shortest Side on landscape), multiply every size by it and by a player "UI scale" setting 0.8 to 2.0, and keep a 4:3-to-21:9 safe region: clamp the HUD to a 16:9 box centred in ultrawide so corners are not 30 cm from the eye. Cost 1-2 hours. **[unsourced engineering]**
- Safe zone: PC needs only a 2-3 percent margin; offer a "HUD margin" slider. **[unsourced]**
- Type for a court record: a serif for headings and the slate (a typewriter-slab or legal serif) with a plain sans for subtitles and prompts satisfies the sans-serif rule and the look; paper white (#F2EFE6 estimate) and one red. Use red only for loss (frames burning, holes) and verify it against the 4.5:1 rule. **[unsourced]**

### Gaps
- No official guidance found for ultrawide HUD placement or for a canvas-HUD DPI path; the 5.9 default DPI curve values were not on the fetched page.

## 4. Subtitles and captions

### Takeaway
The decent default is: on by default, mixed-case sans-serif, 46 px or more at 1080p, at most two lines of about 38-40 characters, a semi-opaque dark box, bottom centre, speaker named on change, captions for story sounds with direction arrows.

### Cited Findings
- XAG 104: subtitles for all speech; speaker identified each time a speaker changes (not repeated every line); colour may help but never alone; direction arrows (< >) for off-screen speakers; "(on radio)" style cues — [XAG 104](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/104)
- Captions for important sounds not already shown, with direction ("<music intensifies>", Minecraft's arrowed captions, Far Cry New Dawn's "explosion" with arrow) — [XAG 104](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/104)
- Subtitles on by default, or selectable before the first cinematic; Gears 5 enables them on first launch then shows the accessibility menu — [XAG 104](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/104)
- Size at least the XAG 101 minimum and scalable to 200 percent; shorter display time suggests a larger default; lines no longer than 40 characters; at most 2 lines (3 exceptionally); manual line breaks at editorially sensible points; mixed case; at least one sans-serif; solid background with player-chosen colour and opacity 0-100 percent; bottom placement so scaled text does not hide the HUD — [XAG 104](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/104)
- Separate toggles for conversation, bark and cinematic subtitles; clear explanatory text on each option (The Outer Worlds) — [XAG 104](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/104)
- A live preview in realistic context when the player changes style (Forza Horizon 4) — [XAG 104](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/104)
- 80.lv summary of Ian Hamilton: at least 46 px at 1080p; max 38 characters per line; bottom centre so they are not mistaken for interface; speaker via portrait, name or colour; about 60 percent of players use subtitles (figure cited there, not verified at its source) — [80.lv, 10 golden rules](https://80.lv/articles/10-golden-rules-on-subtitles-for-games)
- BBC colour order for subtitles: white, yellow, cyan, green (as relayed by a secondary source) — [search summary](https://gamedeveloper.com/audio/deaf-accessibility-in-video-games)
- Game Accessibility Guidelines: basic "provide subtitles for all important speech"; intermediate "allow presentation to be customised" — [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/full-list/)
- Note a size conflict: XAG 104 points to XAG 101's 18 px PC minimum while Hamilton (via 80.lv) says 46 px; the XAG note says subtitles deserve larger than the minimum.

### Inferences
- The project's "(downstairs, the telephone)" stage directions already match XAG caption practice; add a left/right arrow when the sound is off screen. Use one subtitle style option set: size (3 steps), background opacity (4 steps), speaker names on/off. Cost 2-3 hours; the preview line can be drawn on the settings screen. **[unsourced]**
- Default to 40 px at 1080p (compromise) is an estimate; XAG default of 18 px is too small for lines shown only seconds.

### Gaps
- Exact Hamilton timing guidance (words per minute, minimum display time) is only in an image on 80.lv; not retrieved. Subtitle reading speed numbers are not sourced here.

## 5. Accessibility in a timing-based combat game

### Takeaway
The cheapest high-value set: remap everything, hold/toggle for any hold, a game-speed slider or "extra time" on parry windows, no mandatory repeated taps, no colour-only cues, reduce screen shake and flashing, visual twin for each important sound, framed as modifying the game's rules rather than as "easy".

### Cited Findings
- Game Accessibility Guidelines levels: remapping (basic); avoid or alternate for held buttons (intermediate); avoid button-mashing/quick-time events (intermediate); "do not make precise timing essential to gameplay" (advanced); avoid flickering images (basic); no essential info by colour alone (basic); no essential info by sound alone (basic); wide difficulty choice (basic); alter difficulty during play (intermediate); bypass gameplay elements (intermediate); high contrast (basic); adjust font size (advanced); interactive tutorials (basic) — [Game Accessibility Guidelines full list](https://gameaccessibilityguidelines.com/full-list/)
- No dedicated guideline there for screen shake or motion blur; closest is "avoid sudden unexpected movement" (advanced) — same source.
- XAG 107: remapping of every control including analog inversion and the Esc key; sensitivity adjustable by at least 50 percent of default; avoid holds of 2-3 seconds or more; allow tap-or-hold choice (Gears 5 "Button Tap Challenges"); "accessible interactions" converts hold to press (The Long Dark); control game speed so players have more time between enemy attacks; remappable actions rather than buttons; labels must update when remapped; menus operable with single non-simultaneous presses; whole game playable from keyboard alone — [XAG 107](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107)
- XAG 107: activation on mouse-up/release with a way to cancel for menu buttons (not for essential down-events such as firing) — same source.
- XAG 102/103 pointers: do not use red/green alone for targeting; Battlefield 2042 offers deuteranopia, protanopia, tritanopia and custom colour pickers with a preview over dark, mid and bright backgrounds — [XAG 102](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102)
- God of War Ragnarok: four preset menus (some/full); motor preset covers puzzle timing, aim assist, navigation assist; options give more time or slow timed mechanics; alternatives to remap complex actions (QTE auto-complete reported only by a third party, unverified) — [PlayStation page](https://www.playstation.com/en-us/games/god-of-war-ragnarok/accessibility/), [third-party list](https://onemoregame.ph/2022/11/god-of-war-ragnarok-all-accessibility-options/)
- Celeste: Assist Mode with game speed 50-100 percent, invincibility, infinite stamina, skip; renamed from "Cheat Mode" as judgemental; wording changed to "modify the game's rules to fit your specific needs"; the original save-file branding was criticised — [Game Developer](https://gamedeveloper.com/design/check-out-i-celeste-s-i-remarkably-granular-assist-options), [New Normative](https://newnormative.com/2018/01/25/celestes-assist-mode-brings-welcome-accessibility-options)

### Inferences
- Parry assist: a "Parry window: Tight / Standard / Generous" setting (multiplies the window by 0.8, 1.0, 1.4; estimate) and a "Game speed 70-100 percent" slider put the jam game on the Celeste pattern, and is inexpensive if the window is already a cvar (the project has `ac.*` feel cvars). Name the group "Take options" or "Direction notes", no word "easy". Cost 2-3 hours. **[unsourced, uses sourced pattern]**
- Cheapest list for the last day (estimated hours): hold-to-toggle for any held input 1; reduce shake/camera kick slider 0.5; reduce flashing (cap flare/tell brightness and strobe) 0.5; subtitle size/background 2; UI scale slider 1; colour-blind safe by shape (already mostly so if the cue marks carry shape) 1; remap screen: the real cost, 3-5 and probably out of scope unless the project already stores bindings.
- Because the rules say judges play a short build, defaults matter more than menus: ship with subtitles on, shake at moderate, and these options reachable from Pause.

### Gaps
- No source on cinematic-action motion blur defaults or on photosensitivity numbers (the standard is three flashes per second; I did not fetch it, so it is not cited). Platform-holder pages for PlayStation and Nintendo were not fetched beyond the one search.

## 6. Onboarding through the interface; input glyphs that follow the device

### Takeaway
Teach by doing, show a prompt only until done once, and swap glyphs by last-used device; the Game Accessibility Guidelines rate interactive tutorials as basic.

### Cited Findings
- "Include interactive tutorials" is a basic cognitive guideline — [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/full-list/)
- When a control is remapped, labels in hints, tips, tutorials and control maps must show the new mapping — [XAG 107](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107)
- Loading-screen text carrying useful information should itself meet readability rules (Minecraft Dungeons example) — [XAG 101](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101)
- Unreal Common UI: Input Action Data Tables are separate from Enhanced Input and hold keyboard, default-gamepad, touch and per-controller entries; brushes are set under Common Input Settings; a Common Action Widget draws the glyph for a bound action; the Default Gamepad Name must match the controller data asset — [Epic, Common UI quickstart](https://dev.epicgames.com/documentation/en-us/unreal-engine/common-ui-quickstart-guide-for-unreal-engine)
- Known issues: with a virtual cursor, the current input type can flip between keyboard and gamepad because the cursor emits mouse events; a 5.8 report says an action with no keyboard binding can draw a wrong glyph (5.7 drew none) — [forum (flip-flop)](https://forums.unrealengine.com/t/commonui-gamepad-input-type-incorrect-when-using/2685649), [forum (5.8 glyph)](https://forums.unrealengine.com/t/commonui-unbound-action-matches-an-unresolvable-brush-entry-drawing-a-wrong-key-glyph-5-8-regression/2776174)

### Inferences
- Canvas path without Common UI (cheapest): a single `bUsingGamepad` flag set in `PlayerController::InputKey` (any gamepad key sets true, any keyboard key or mouse delta above a threshold sets false, with a 0.25 s hysteresis to avoid flicker), and a table mapping action to key-cap label or pad-glyph texture. The project already has `ac.KeyCaps`, so a pad glyph set is probably the missing half (verify). Cost 2-4 hours including 12 glyphs. **[unsourced]** Drawing key caps as text in a rounded box satisfies "no logos" rules. Pad glyphs must not copy platform trademarks: draw generic A/B/X/Y circles with letters (a rule-guard point, STOP rule 3). **[inference from the project rule]**
- Prompt retirement: store a per-prompt "done" bit in the save, retire after the first success, re-show after a failure streak of 3 or after 60 s idle in the same state. **[unsourced]**
- Pause controls card limited to the current scene's keys is already the right design; add the same card to the retake slate.

### Gaps
- No source found for prompt-retirement thresholds; no Epic statement on Common UI under a canvas HUD.

## 7. Menus and settings

### Takeaway
Menus must be fully operable by keyboard-only and by pad with single presses, with an apply-and-revert pattern for display changes. No primary page on revert-timer length was fetched.

### Cited Findings
- All controls needed to start, set up, play and exit must be reachable by keyboard alone; menus must work with single, non-simultaneous presses, including sliders — [XAG 107](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107)
- Sensitivity of analog controls adjustable individually, by at least 50 percent of default; invert X and Y separately per stick — [XAG 107](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107)
- Text size, contrast and subtitle changes should reach error messages, toasts and dialogs too — [XAG 101](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101)
- Buttons activate on release; a way to cancel by moving away — [XAG 107](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107)
- Slider handles and controls need strong contrast (Gears Tactics, Minecraft examples) — [XAG 102](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102)
- Mouse cursor not hiding when a gamepad is used is a reported Common UI issue — [forum](https://forums.unrealengine.com/t/mouse-cursor-not-hiding-when-using-gamepad/2841318)

### Inferences
- Standard PC settings list to expect (judge expectation, **[unsourced]**): resolution, window mode, VSync, frame cap (30/60/120/unlimited), quality preset, upscaler and its mode, master/music/effects/voice volume (sound classes or submixes), mouse and stick sensitivity, invert Y, subtitles, UI scale, shake. Revert pattern: apply, show "Keep these settings? Reverting in 10 s" (10-15 s estimate), default action reverts; this prevents a black-screen lock-out, which matters on a preview engine. Focus bugs to test: first-focus item on open, focus lost after the mouse leaves, focus trapped under a hidden overlay, Esc/B doing different things from the pause key, and slider requiring a held button.
- Title screen in five seconds: the title, one line, "Continue" focused if a save exists, with the film idiom as the only motion (a slow projector flicker is risky for photosensitivity: use a steady lamp glow instead). **[unsourced]**

### Gaps
- Nothing found on Unreal-specific menu bugs beyond the two forum threads; no primary source on apply/revert timers.

## 8. Feedback, juice, end-of-run card, film-themed presentation

### Takeaway
A sourced base exists only for readable feedback; the film-idiom ideas below are design proposals. The end card is the highest-value item for judges because it is the last thing seen.

### Cited Findings
- Outlined, high-contrast feedback shapes (arrows, markers) remain visible on any background (Fenyx, For Honor) — [XAG 102](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102)
- Captions can carry non-speech information ("music intensifies") that doubles as story feedback — [XAG 104](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/104)
- Celeste's save-file icon for using Assist Mode was criticised as branding; avoid shaming marks on summary cards — [New Normative](https://newnormative.com/2018/01/25/celestes-assist-mode-brings-welcome-accessibility-options)

### Inferences (all **[unsourced]** design proposals; cost estimates doubled per project rule)
- Hit and parry feedback: a 1-frame white-red ring on the reticle dot (60-80 ms), a camera punch the project already has (C2), and a sound; keep it one at a time. 1 hour.
- Kill/brawl counter: instead of a number, add a tally mark to the corner "take" count; a sequence of tallies reads as a ledger. 1-2 hours.
- Slate on retake: the director's note naming what ended the take is already the best "message that teaches"; keep it under 12 words, and name the fix, not the failure ("Parry the third blow; the first two are feints"). Fast retry: slate for at most 1.5 s, input skips it. 1 hour.
- End card: a "print report" with timecode, takes used, frames burnt, parries landed, time, plus a one-line verdict in the court-record voice; show only 4-5 stats; count up over 1.2 s, skippable. A "continuity error" list of what the player did differently from the script could make a judge feel their run mattered. 3-5 hours.
- Credits as a film end-credits roll, with the dev log's "who did what" in it (supports the Glass Box prize). 2 hours.
- "Scene missing" card for an unfinished scene is risky: it reads as unfinished; avoid unless it is a deliberate cut-scene in the theme.
- Leader countdown (5-4-3-2-1 on a retake) is a theme-true mechanic for the first 3 s of a retake; keep the player in control (rule: player keeps the camera).

### Gaps
- No sourced evidence on what makes end-of-run summaries effective; no sourced study on kill counters; Game UI Database was not queried.

## 9. Unreal implementation (Slate, UMG from C++, Common UI, canvas, performance)

### Takeaway
For a code-only HUD, stay on the canvas for the always-on HUD (cheap, full control) and use Slate or UMG only if you need focus navigation for menus; Epic's guidance is to avoid tick, avoid attribute bindings, use one root canvas panel, and prefer material-only animation.

### Cited Findings
- Avoid On Tick and On Paint for UI logic; use event dispatchers; avoid raw attribute bindings because they poll every frame — [Epic, UMG optimisation](https://dev.epicgames.com/documentation/en-us/unreal-engine/optimization-guidelines-for-umg-in-unreal-engine)
- Hidden widgets still load and construct; remove unused ones; split rarely used sets and load them asynchronously — same source.
- Use a Canvas Panel only at the root; nested canvas panels add draw calls; overlays add layer ids; prefer Spacer over Size Box for fixed sizes; do not combine Scale Box with Size Box (it can flip each frame); use Rich Text sparingly — same source.
- Invalidation Box caches children's geometry for rarely-changing groups; Global Invalidation (`Slate.EnableGlobalInvalidation`) treats the whole window as one; Retainer Panel flattens children into one texture with a configurable frame rate and phase; mark per-frame-changing widgets Volatile — [Epic, UMG optimisation](https://dev.epicgames.com/documentation/en-us/unreal-engine/optimization-guidelines-for-umg-in-unreal-engine), [Epic, Invalidation in Slate and UMG](https://dev.epicgames.com/documentation/en-us/unreal-engine/invalidation-in-slate-and-umg-for-unreal-engine)
- Retainer Box memory cost and setup overhead are high; use it when invalidation is not enough or when post-processing of the widget is wanted (third-party guide, weak source) — [seeles.ai guide](https://www.seeles.ai/resources/blogs/unreal-umg-performance-invalidation-retainer-listview-guide)
- Common UI Input Action Data Tables, Common Action Widget and Common Input Settings as above — [Epic Common UI quickstart](https://dev.epicgames.com/documentation/en-us/unreal-engine/common-ui-quickstart-guide-for-unreal-engine)
- Invalidation Box reports of z-order problems with images inside it exist (forum) — [forum](https://forums.unrealengine.com/t/images-in-invalidation-box-moving-to-back-of-layout/1647386)
- Epic pages were not version-labelled for 5.9; 5.8 Common UI glyph regression is reported on forum.

### Inferences
- HUD canvas techniques **[unsourced engineering knowledge, verify names in 5.9 headers]**: `AHUD::DrawHUD` with `Canvas->K2_DrawMaterial` for material-driven bars (a scalar parameter "Fill" and "Ghost"; zero CPU beyond a parameter set, and it gives burn, grain and chroma on the strip), `DrawText` with `UFont`/`FSlateFontInfo` via `FCanvasTextItem` with `EnableShadow` for outline-like legibility, `FCanvasTileItem` for rotated tiles, `FCanvasLineItem` for ring arcs (poly-lines), `Canvas->DrawItem`. Draw order is call order; keep one pass for UI.
- A text outline for readability on any background (XAG) is `FontInfo.OutlineSettings` on a Slate font or a 4-offset shadow draw on the canvas; cost 20 minutes.
- Text shaping: Slate uses HarfBuzz, so any text via `FText` shapes correctly; canvas `DrawText` also goes through Slate font cache. English only, so localisation matters only for using `FText` and string tables if cheap.
- Widget animation from C++ (if menus use UMG): do not build UMG animation assets; tick a float in `NativeTick` only while a transition is active, and set `SetRenderOpacity` and `SetRenderTranslation` (note Epic's warning that render-transform animation invalidates layout, so prefer opacity and material parameters).
- Common UI is a heavy dependency for a day left: three Blueprint-ish data assets (input action table, controller data, input settings) are needed for glyphs, and the cost is hours and risk. Recommend the DIY glyph table instead (see section 6).

### Gaps
- No 5.9-specific documentation found; no primary source for canvas-draw API names (they come from my engine knowledge); no quantified performance measurement of canvas vs UMG.

## 10. Death, retry and failure screens

### Takeaway
Only the retake slate is covered by project design; no well-regarded-game sources on retry speed were fetched in this session.

### Cited Findings
- Celeste wording lesson: replace judgement ("Cheat") with neutral framing — [Game Developer](https://gamedeveloper.com/design/check-out-i-celeste-s-i-remarkably-granular-assist-options)
- GAG: allow the difficulty to be altered during gameplay (intermediate) and offer a means to bypass elements (intermediate) — [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/full-list/)
- XAG 107: provide alternatives to hold requirements and a way to cancel mistakes — [XAG 107](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107)

### Inferences
- Retake design **[unsourced]**: input accepted within 0.3 s; slate on screen at most 1.5-2 s; the note names the attack that ended the take and the response; after three losses to the same attack add one extra hint line and offer "Direction note: parry window wider" in the pause menu, framed as a rule change. Keep checkpoint distance short (under 20 s of replay). The count of takes is shown but never ranked.

### Gaps
- Sources on Hades, Celeste or Sekiro retry speed and death messages were not found in this session; claims on "well-regarded games" are therefore not sourced here.

## Priority list for the last day (all estimates, doubled per project rule)
1. Subtitle defaults and options (size, background, speaker, directional captions) 2-3 h. Reason: scored under Audio/Gameplay and cited in every guideline.
2. Pause menu "Take options" group: parry window, game speed, hold-to-toggle, shake and flash scale, UI scale 3-4 h.
3. DIY input-device glyph switch for key prompts 2-4 h.
4. End card with takes, frames burnt, parries 3-5 h.
5. Contrast and size audit of existing text against 18 px (PC) and 4.5:1, with outline text 1-2 h; a measure with Accessibility Insights or a screenshot.
6. Reduce-motion helper multiplying every tween 1-2 h.
Skip: remapping UI (3-5 h, near zero return for a 5-10 minute judged build), Common UI migration, UMG animation assets.


---

# Pass 2 (second pass; the sections above are kept; each block below was saved as it was finished)

Sources actually read in this pass: the project interface code (ACHUD.h/.cpp, ACSettings.h/.cpp, ACLaunch.h/.cpp, ACMenuSurface.h/.cpp, parts of ACDirector.cpp and ACWorkprint.cpp), the font files in `D:/code/UnrealGameJam/AsCharged/Content/Fonts` (measured read-only with fontTools), and the installed engine source `C:/Program Files/Epic Games/UE_5.9/Engine` (Build.version: 5.9.0, branch ++UE5+Release-5.9). Web pages (Xbox Accessibility Guidelines 101-118, WCAG 2.2, Material motion tokens, Ubisoft attack-timing post) were read in an earlier run of this pass and are cited where used.
CORRECTION to pass 1: it said the grep suggested subtitle size, colour-blind and hold/toggle options do not exist. They do exist (settings table below).

## P2-A. The project's interface, read in full (item 4)

### Takeaway
The interface is far along. Present: film-strip health with a burn-out frame, reactive reticle ring, off-screen threat chevron, line of fire, goal marker, pause with the scene's keys, retake slate with "NG", end "camera report", boot cards, a 6-page settings screen with scene previews, colour-vision filter, flash reducer, subtitle size, parry help, aim toggle. Absent: device-aware glyphs, remapping, rumble option, subtitle background and line-length control, photosensitivity and first-launch flow, display revert timer. Several HUD text sizes are below the 18 px PC minimum or below 4.5:1 (measured in P2-B).

### Cited Findings (all project source; paths under `D:/code/UnrealGameJam/AsCharged/Source/AsCharged/`)
**Every option the settings screen has now** (ACSettings.cpp `Build()`; pages named at line 155; simple and full modes, ACSettings.h:71):
- PICTURE (166-225): Quality preset (Low, Medium, High, Ultra, Extreme, Custom); Upscaler (Engine, AI upscaling; blocked with a reason on cards without support); Render scale (100, 83, 77, 67, 58, 50, 33 percent); Ray tracing (Off, On, On with hit lighting); full mode only: Ray traced shadows, Anti-aliasing (Off, FXAA, TAA, TSR), seven quality groups (Shadows, Bounce light, Reflections, Lens effects, Effects, Textures, Shading; each Low to Extreme), Light in the air, Motion blur (default Off), Film grain, Vignette, Bloom (0-200 percent).
- DISPLAY (228-319): Window (Fullscreen, Borderless, Windowed); Resolution (Desktop plus the machine's list); "Apply window and size" (waits so the screen changes once; 3 s guard against repeated presses, line 255; no confirm-or-revert countdown); Vertical sync; Frame limit (Off, 30, 60, 90, 120, 144, 165, 240); "Set up for variable refresh"; Low latency; HDR; HDR peak brightness (400-2000 nits); Show frame rate.
- CALIBRATION (323-357): Brightness (-50 to +50; sets `GEngine->DisplayGamma` to 2.2 plus 0.5 x value/50, line 335); Contrast; Black level; Colour; Warmth; Deep blacks; Calibration card; Colour vision (Standard, Deuteranope, Protanope, Tritanope via `SetColorVisionDeficiencyType(type, 10, bCorrect = true, false)`, line 355: a correction filter).
- SOUND (360-383): five faders (Everything, Music, Voice, Rooms, Blades and blows; 0-100 step 5); Listening on (Speakers, Headphones, Late at night); Spoken lines (Off, On); Line size (Small, Standard, Large, Largest = 0.85, 1.0, 1.2, 1.4 times; ACHUD.cpp:730-731); Sound when in the background.
- CONTROLS (386-412): Mouse speed (0.3-3.0); Stick speed (0.3-3.0); Look up and down (Standard, Inverted); Aiming (Hold, Press to switch); nine read-only lines of fixed keys and pad buttons ("The keys are fixed in this cut of the game", line 409).
- PLAY (415-433): Parry help (As written, More, Most; `SetAssistFloor(index*3)`); Timing readout; Key hints; Flashes (As written, Reduced = factor 0.22 on the gavel white frame and the red struck frame; ACHUD.cpp:732, 779, 1425); Put everything back.
- Screen features (ACSettings.h:106-153; ACHUD.cpp:1716+): scene preview behind each row, compare-while-held (C or right trigger), measured frame time before and after, hover, arrows, wheel and pad steering (ACMenuSurface.cpp:57-75), R resets a row.

**Standard options the screen lacks** (checked against the table and the fixed bindings in ACPlayerController.cpp:87-100, 316-330): key and pad remapping; separate invert X and invert Y; stick dead zone and curve; controller vibration on/off or intensity (rumble exists, fixed: ACPlayer.cpp:820 `PlayDynamicForceFeedback`); screen shake / camera kick slider (camera punch and assist exist only as console variables per the commit text: `ac.Punch`, `ac.CamAssist`, `ac.RunWiden`); game speed / slow mode; subtitle background colour and opacity, subtitle colour, speaker names (hard-coded off: `const bool bName = false`, ACHUD.cpp:377), subtitles off separately from spoken lines; UI scale and HUD margin; high-contrast mode; hold-to-press for other holds (Shift hurry; F "hold to strike the match": ACDirector.cpp:3381, ACHUD.cpp:1321-1326); always-visible health strip (it rests at alpha 0.28, ACHUD.cpp:797-806); camera distance or FOV; first-launch brightness, subtitle and flash notice (a grep for photosensitivity, seizure, epilepsy, warning found nothing); an unapplied-change warning when leaving DISPLAY with a waiting change (`bDisplayWaiting`, ACSettings.h:89, exists as state).

**Status of each interface idea (absent / partly / done), with file and line**
- Health as film strip with burn: done, ACHUD.cpp:791-889. Idle fade to 0.28: done; an "always on" choice: absent.
- Reactive reticle (dot; ring springs open on a target in about 0.18 s; kicks on a shot; red flush on a hit): done, ACHUD.cpp:898-1013. Choice of reticle colour or shape: absent.
- Parry timing: tuning readout "PARRY 87 ms / LATE / EARLY" shown only when the setting is on (1017-1040); a player-facing closing-window indicator: absent (the tell is the blade flare, `ac.TellFlare`, per commit text).
- Off-screen attacker: done as an edge chevron brighter when the foe is telling (ACHUD.cpp:1635-1675). The two states differ by colour and alpha only (0.95, 0.35, 0.25 against 0.95, 0.9, 0.85; line 1663): colour-only twin, partly accessible.
- Line of fire from a gunman: done (628-657); widths 1.4 and 3.0 px as well as colour.
- Directional damage indicator: absent (full-frame red wash on a hit, 784-789).
- Goal marker with off-screen clamp: done (1692+); any second wayfinding cue: absent.
- Prompts retire after use: partly: scripted timeouts (`After(10.0f)`, `bTaughtParry`; ACDirector.cpp:2982-3258); no saved per-prompt "done" flag; no repeat after failures.
- Glyphs that follow the device: absent. Prompts are keyboard strings ("LMB fire", "SPACE parry", "F hold to strike the match": ACDirector.cpp:2756, 2982, 3381); the pause margin lists keyboard keys (ACHUD.cpp:1469-1482); the retake menu prints "CLICK / B / Q / P" (1516-1527); the title keycaps read SPACE, S, Q (1286-1288); pad buttons appear only in the CONTROLS info lines. No last-input-device flag exists in the source.
- Pause with the scene's keys: done (1440-1483). Title with Continue: done (C key, 1588; the stamp holds input 0.55-0.60 s, 1595). Boot cards then title with a filling rule: done (ACLaunch.cpp:193-300).
- Subtitles with stage directions for story sounds: done (1318-1329, italic, 3.2 s). Direction arrows for off-screen sounds: absent.
- Death and retry: done in theme (NG, burn, slate; 1495-1528). Credits: one centred line (1384-1392) plus the camera report (247-346, "idea 73"); rolling credits: absent.
- Engine loading screen: deliberately unused (crashed in a package, ACLaunch.h:50-52); async preload behind boot cards instead.
- Colour vision: done (filter); cues differ by shape in the reticle and the line of fire, not in the chevron.
- Reduced flashes: partly (two effects); the burn and the parry cut (ACWorkprint.cpp:359-413) were not seen scaled by the setting (not verified).

**Risks found**
- The project memory records "no marker fonts, no jitter/boil" (Nov 14 night). ACHUD.cpp:87-88 still loads Permanent Marker as the "Hand" face and ACWorkprint.cpp:84-110 draws "boiling" strokes (the comment at line 87 says hand-drawn jitter was removed; line 106 still speaks of boil states). A decision is needed, not drift.
- `FindConsoleVariable(TEXT("ac.Workprint"))` is called by name many times per frame (ACHUD.cpp:809, 861, 922, 1033, 1354, 1397...). Cheap, but cache the pointer. `TActorIterator<AACEnemy>` runs twice per frame (635, 1635). Not a problem at a handful of enemies (estimate).
- `Canvas->ClipY / 1080` is the scale (ACHUD.cpp:58, 667): the same as the engine's Shortest Side rule on landscape; no ultrawide clamp, so corner items sit far from the eye at 21:9 (estimate).

### Inferences
- Pass 1's "already done" list is now certain for: aim toggle, colour-vision filter, subtitle size, parry assist, timing readout, reset all, partial flash reduction.

### Gaps
- Not read in detail: `DrawSettings` body beyond its text calls, `DrawSpoiledTake` and `DrawWorkprint` beyond the lines above. Retry speed, slate skippability and pad operation were not run.

## P2-B. Text sizes and contrast, measured (item 4)

### Takeaway
Measured from the fonts and the draw calls: the subtitle is about 37 px body height at 1080p (Standard) and about 70 characters per line, so size is fine and line length is about 1.7 times the norm. Eleven HUD and menu text sites are under 18 px body height; the settings sheet's secondary text is 2.0 to 4.3:1 against its paper, below 4.5:1.

### Cited Findings (measured from project files; method stated)
**Method.** `TypeAt` sets Slate points = Px x (ClipY/1080) x 0.75 (ACHUD.cpp:93); Slate converts points at 96 DPI, so Px is the em size in pixels at 1080p. XAG 101 measures body height (highest ascender to lowest descender; [XAG 101](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101)). Body height per em, read from the font files with fontTools (glyph bounds of "h" and "g"): Lato Bold 0.923, Lato Regular 0.919, Courier Prime 0.841, Cinzel 0.614 (capitals only, cap height 0.70), Permanent Marker 0.620. Average character advance: Lato Bold 0.453 em, Courier Prime 0.60 em. XAG minimums: 18 px PC, 26 px console/TV at 1080p ([XAG 101](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101)).

**Subtitle.** Px = 40 x Line size (ACHUD.cpp:1351 region: `Subtitle(..., 40.0f * Sub, ...)`): Small 34, Standard 40, Large 48, Largest 56 em; body height in Lato Bold: 31, 37, 44, 52 px. All at or above the 26 px console minimum (Standard 37 px). Wrap width 0.66 x 1920 = 1267 px (ACHUD.cpp:363); at Lato Bold 0.453 em per character that is about 70 characters per line at Standard (measured on a sample sentence), against 37 (BBC broadcast), 42 (Netflix, TED) and "more than 40 is too long" (XAG 104). No limit on lines. Background: the dark band behind the line is drawn only when there are no film bars (764-773) and is a gradient from the picture's lower 26 percent: at the subtitle's baseline height 0.83 H the band's alpha is only about 0.08, at 0.875 H about 0.20, at 0.90 H about 0.26 (computed from the step formula). The text relies mainly on an 8-point dark halo of 1.6 px (alpha 0.55) plus a dropped copy (ACHUD.cpp:131-146).

**Subtitle contrast** (white 0.97, 0.97, 0.95 against the scene darkened by the band; canvas values treated as display-referred, an assumption because the engine's canvas colour space was not verified): over a dark scene (display grey 0.15) 14.6 to 15.8:1; a mid scene (0.40) 6.1 to 8.0:1; a lit wall (0.70) 2.3 to 3.5:1. XAG 102 asks for 4.5:1 against the lowest-contrast part of the background ([XAG 102](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102)); the film is dark by design (the settings text says "the film is mostly shadow"), so the exposure is normally in the first rows, but any bright shot (a lamp, fire, court wall) gives 2-3:1 inside the glyph area with only the thin halo for help. On the film bars (black) the contrast is about 19:1.

**Text sites under 18 px body height at 1080p** (em px x body-per-em; Courier Prime 0.841, Lato 0.92):
- 12.5 em (ACHUD.cpp:1917) settings hint line: 10.5 px body; paper alpha 0.55 gives 3.7:1.
- 13 em (1908, 1926, 1940, 1943): 10.9 px.
- 14 em: slate "SCENE"/"TAKE" labels (227-228), settings head, mode, blocked reason, info value (1800, 1805, 1854, 1872): 11.8 px; blocked reason at alpha 0.5 and the info value at 0.6 give 3.2:1 and 4.25:1 against the paper sheet.
- 15 em: camera report column heads (263-266): 12.6 px (alpha 0.5).
- 16 em: key caps (529, 567), settings tabs (1814), pause "the court is in recess" and "in this scene" (1455, 1477), calibration notes (1971, 1980): 13.5 px; inactive tab at alpha 0.45 gives 2.8:1.
- 17 em: slate "the night in question" (232), remark in the report (337), help paragraph (1915), exhibit caption (1922, 1927), "apply" (1875): 14.3 px.
- 18 em (429, 442, 1009): the key cap text and "r reload": 15.1 px; "r reload" alpha 0.75.
- 19 em (226, 260, 343): 16.0 px.
- 20 em (298, 303, 1427, 1480): 16.8 px; 21 em (1039 parry readout; settings labels 1850, 1881): 17.7 px, just under 18.
So everything at 21 em and below is under 18 px body height. Items at 22 em and above pass 18 px (22 em = 18.5 px). No in-play prompt reaches 26 px body height (the "TV" size) except the pencil prompt at 30 em (25.2 px, just under), the director's tip at 24-26 em (20-22 px), and the subtitle.

**Contrast on the settings sheet** (Sheet 0.80, 0.76, 0.66 with Ink 0.05, 0.04, 0.04 at the alphas the code uses; display-referred assumption): unselected label alpha 0.62 gives 4.51:1 (just passes); help text 0.85 gives 8.5:1; head note 0.7 gives 5.7:1; value info 0.6 gives 4.25:1; hint line 0.55 gives 3.7:1; blocked reason 0.5 gives 3.2:1; "line n of m" 0.5 gives 3.2:1; inactive tab 0.45 gives 2.8:1; blocked label 0.32 gives 2.0:1 (for inactive items XAG 102 asks 3:1); RedInk (0.62, 0.08, 0.07) full gives 4.6:1 (small bold text; passes only just).

**Contrast of paper-white HUD text** (paper 0.93, 0.91, 0.86 at the alphas used; backgrounds: black bar, dark scene 0.15, mid 0.4, lit wall 0.7): pause note "in this scene" 0.6: 6.2, 5.4, 2.8, 1.4; fps counter 0.7: 8.3, 6.8, 3.2, 1.5; "r reload" 0.75: 9.5, 7.6, 3.4, 1.5; takes line 0.8: 10.8, 8.4, 3.7, 1.6; director's tip 0.92: 14.4, 10.7, 4.3, 1.7; key hint 0.95: 15.4, 11.3, 4.4, 1.7; title prompt pulse 0.55 to 0.95: 5.3 at its dimmest on black, 2.6 on a mid scene. Over the paused picture (0.66 black overlay) the pause note is 6.1, 5.6, 4.4:1 for scene greys 0.15, 0.4, 0.7.
Interpretation: HUD text passes 4.5:1 over dark and mid-dark pictures and fails over a lit one; since the exposure is mid-grey 5 and the film is mostly shadow this is a risk in specific bright shots, not everywhere. The unverified assumption (canvas colour numbers read as display values) could shift every ratio; a check with a captured frame and the Colour Contrast Analyser or Accessibility Insights (both named in XAG 102) is the proper test.

### Inferences
- Cheapest fixes in order: (1) raise 12.5-18 em items that must be read (hints, caps, tabs, notes, readouts) to 26 em or more, or accept the 16-20 em range only for decoration; (2) make the settings sheet's secondary text alpha at least 0.7 (4.5:1 on that paper starts near alpha 0.62); (3) put a constant backing under subtitles (alpha 0.35 to 0.55 black box, with the option in SOUND); (4) wrap subtitles at about 42 characters: break at a measured width of 42 x 0.453 x Px, which is about 760 px at Standard (40 em) instead of 0.66 x W (1267 px), and cap at two lines.
- The 21 em parry readout is a tuning aid, so exempt.

### Gaps
- The canvas colour space (whether the draw colours are gamma-encoded) was not verified in the engine source in this pass; no screenshot was measured.

## P2-B2. CORRECTION to the contrast figures in P2-B (canvas colour space verified in the engine)

### Takeaway
The canvas treats `FLinearColor` as linear and encodes it to sRGB when it writes the tile (`Color.ToFColor(true)`, `Engine/Source/Runtime/Engine/Private/UserInterface/CanvasItem.cpp:521`). So the project's HUD colours are brighter and its "Ink" is a dark grey, not near-black. Recomputed with that (colours converted linear to sRGB, alpha blended in encoded space, WCAG relative luminance), the settings sheet is worse than P2-B said and the paper-white HUD text is about the same.

### Cited Findings (computed from the project's colour constants and the engine source above)
- Encoded values: Paper (0.93, 0.91, 0.86) becomes sRGB (0.969, 0.959, 0.936); Sheet (0.80, 0.76, 0.66) becomes (0.906, 0.886, 0.832); Ink (0.05, 0.04, 0.04) becomes (0.248, 0.221, 0.221) (a dark grey, not black).
- Settings sheet, text at the alphas the code uses (ACHUD.cpp 1800-1917): full Ink 8.8:1; help paragraph 0.85: 5.9:1; head note 0.7: 4.0:1; unselected label 0.62: 3.3:1; info value 0.6: 3.2:1; hint line 0.55: 2.8:1; blocked reason and "line n of m" 0.5: 2.5:1; inactive tab 0.45: 2.3:1; blocked label 0.32: 1.8:1; RedInk (0.62, 0.08, 0.07) full: 3.3:1. Against XAG 102 (4.5:1 normal text, 3:1 large or inactive; [XAG 102](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102)) only full-strength text and the help paragraph pass; the selected label (full Ink, 8.8:1) is fine, everything else on the sheet misses 4.5:1.
- Paper-white HUD text over a black bar, dark scene (display grey 0.15), mid (0.40), lit wall (0.70): pause note 0.6: 6.8, 5.9, 3.0, 1.5; fps 0.7: 9.2, 7.5, 3.5, 1.6; "r reload" 0.75: 10.5, 8.4, 3.8, 1.7; takes 0.8: 12.0, 9.3, 4.0, 1.7; tip 0.92: 16.1, 11.9, 4.7, 1.8; key hint 0.95: 17.2, 12.6, 4.9, 1.9; title prompt dimmest 0.55: 5.8, 5.2, 2.8, 1.5. Over the paused picture (0.66 black overlay): 6.7, 6.1, 4.8:1.
- Subtitle (white 0.97, 0.97, 0.95 encoded) with the band's alpha at the baseline (0.08 at 0.83 H, 0.20 at 0.875 H, 0.26 at 0.90 H): dark scene 15.2 to 16.5:1; mid 6.3 to 8.4:1; lit wall 2.4 to 3.6:1.
- Fixed sRGB-value equivalents for the project's reds: Red (0.85, 0.2, 0.16) displays as about (0.93, 0.48, 0.43) and Label (0.96, 0.33, 0.27) as about (0.98, 0.62, 0.56), both light salmon, not a deep court red (computed from the sRGB encoding; `Red` against the paper sheet is not used).

### Inferences
- The "paper and red" look is mostly set by linear values: if the human wants a deeper red the linear value must fall (a linear 0.25 gives about sRGB 0.54). This is why small red text on the sheet is only 3.3:1; make small red text bold at 21 em or larger, or darken it (linear 0.45, 0.04, 0.03 would give about 4.7:1 against the sheet; my calculation).
- Fixing the sheet: raise secondary text alpha to 0.85 or more (5.9:1 at 0.85) or darken the sheet slightly; the single largest gain for 2-3 minutes of edit work.

### Gaps
- Contrast is computed, not measured on a captured frame; bloom and film grain over the HUD are not modelled; text blends use the shaped-text item's `SE_BLEND_TranslucentAlphaOnly` (CanvasItem.h:592-606), whose exact gamma path was not read.

## P2-C. Unreal specifics verified in the installed engine source (item 3)

### Takeaway
All of the pieces for a code-only interface exist in UE 5.9.0 and were read in the headers: canvas items with materials and shadows, Slate animation by `FCurveSequence` and active timers, UMG classes buildable from C++, DPI scaling with a ShortestSide default, an engine-native "most recently used input device" subsystem (so pad-versus-keys detection needs neither Common UI nor a hand-written input processor), navigation config, and game user settings with confirm and revert calls. Paths below are under `C:/Program Files/Epic Games/UE_5.9/Engine/Source/Runtime/`.

### Cited Findings (engine headers and sources read)
**Canvas** (`Engine/Public/CanvasItem.h`, `Engine/Classes/Engine/Canvas.h`, `Engine/Private/UserInterface/CanvasItem.cpp`)
- `FCanvasTileItem` has constructors taking a texture or an `FMaterialRenderProxy*` with size and UVs (CanvasItem.h:96-163), so an animated material bar is a tile item with a dynamic material instance's render proxy; `FCanvasTriangleItem` also takes a `MaterialRenderProxy` (823-943); `FCanvasLineItem` (624), `FCanvasBoxItem` (767), `FCanvasDashedBoxItem` (793), `FCanvasBorderItem` (205).
- Text: `FCanvasTextItemBase::EnableShadow(color, offset)` (315) sets `FontRenderInfo.bEnableShadow`; `FCanvasShapedTextItem` takes a pre-shaped `FShapedGlyphSequenceRef` and uses `SE_BLEND_TranslucentAlphaOnly` (592-606), which is how the project sets tracked text (ACHUD.cpp:113-152); `FCanvasTextItem` can take an `FSlateFontInfo` (514). `UCanvas` blueprint helpers: `K2_DrawText` with shadow and an outline flag (591), `K2_DrawMaterial` (573), `K2_DrawTexture` (559), `K2_DrawPolygon` (654), `K2_DrawLine` (543), `K2_DrawBox` (625), `K2_TextSize` (694). Fields `ClipX`, `SizeX`, `UnsafeSizeX` (Canvas.h:170, 188, 207) expose the canvas size before and after the safe-frame adjustment.
- Colour: tiles convert `FLinearColor` with `ToFColor(true)` (sRGB) at CanvasItem.cpp:521, so canvas colours are linear inputs.
- `FFontOutlineSettings` (`SlateCore/Public/Fonts/FontTypes.h:36-78`: size, mitered corners, material, colour) and `FSlateFontInfo::LetterSpacing`/`OutlineSettings`; whether the canvas shaped-text path honours the outline setting was not verified (the project draws an 8-point halo by hand, ACHUD.cpp:135-142).
**Slate from C++**
- `FCurveSequence` (`SlateCore/Public/Animation/CurveSequence.h`): `AddCurve(start, duration, ECurveEaseFunction)`, `AddCurveRelative`, `Play(TSharedRef<SWidget>, bLooped, startAt, bRequiresActiveTimer)`, `PlayReverse`, `IsPlaying`, `JumpToEnd`, `GetLerp` (lines 67-168).
- `SWidget::RegisterActiveTimer(period, delegate)` and `UnRegisterActiveTimer` (`SlateCore/Public/Widgets/SWidget.h:1817-1822`): the delegate returns Stop to cost nothing when idle.
- `SConstraintCanvas` slots: `Anchors`, `Alignment`, `Offset` (`Slate/Public/Widgets/Layout/SConstraintCanvas.h:38-70`); `SSafeZone` args `IsTitleSafe`, `SafeAreaScale`, `PadLeft/Right/Top/Bottom` (`SSafeZone.h:29-76`); platform title and action safe padding in `FDisplayMetrics` (`ApplicationCore/Public/GenericPlatform/GenericApplication.h:373-402`); `r.DebugSafeZone.Mode` draws the zone in the viewport (`Engine/Private/GameViewportClient.cpp:2764, 3244`).
- `Invalidate(EInvalidateWidgetReason)` and `TSlateAttribute<T, Reason>` (SWidget.h:115-205); `SetRenderOpacity` (1221) and `SetRenderTransform` (1276) on `SWidget`.
- The project's own pattern (ACMenuSurface.cpp): an `SLeafWidget` with `SupportsKeyboardFocus`, `OnKeyDown`, `OnMouseMove`, added with `GameViewportClient::AddViewportWidgetContent(widget, 1000)`, input mode UI-only with a locked mouse; restored on close (lines 107-158). It is the right pattern.
**UMG from C++** (`UMG/Public/Blueprint/UserWidget.h`, `Components/RetainerBox.h`, `Components/InvalidationBox.h`)
- `UUserWidget::RebuildWidget()` (line 1576) returns the Slate tree; `WidgetTree` member (1524); `CreateWidgetInstance` overloads for a PlayerController, GameInstance or World (1470-1474); `DisableNativeTick` meta on the class (279).
- `URetainerBox`: `SetEffectMaterial`, `SetTextureParameter`, `SetRenderingPhase(phase, total)`, `GetEffectMaterial` (RetainerBox.h:80-104); render-on-invalidation and phase are construction-time only since 5.2 (36-72).
**DPI scaling** (`Engine/Classes/Engine/UserInterfaceSettings.h:32-45`; `Engine/Private/UserInterfaceSettings.cpp:87-160`; `Engine/Config/BaseEngine.ini:1477-1478`)
- Rules: ShortestSide, LongestSide, Horizontal, Vertical, ScaleToFit (uses a design screen size, no curve), Custom (a class path). Defaults: `UIScaleRule=ShortestSide`; curve keys (480, 0.444), (720, 0.666), (1080, 1.0), (8640, 8.0); `GetDPIScaleBasedOnSize` returns the curve value times `ApplicationScale`, never below 0.01. The curve is therefore exactly linear through 1080, so a UI built at 1080 on the shortest side scales identically at 1440 (1.333) and 4K (2.0). Font DPI options: 72 or 96 (header 48-57).
**Detecting pad against keys without Common UI**
- `FKey::IsGamepadKey()` and `IsMouseButton()` exist (`InputCore/Classes/InputCoreTypes.h:74-82`, 182-184); a key handler can set a flag from the key of any event.
- Engine-native: `UInputDeviceSubsystem::GetMostRecentlyUsedHardwareDevice(PlatformUserId)` returns an `FHardwareDeviceIdentifier` (`InputClassName` at InputSettings.h:483; the primary type enum `EHardwareDevicePrimaryType` has KeyboardAndMouse, Gamepad, Touch, ... at InputSettings.h:442-459; the exact field holding it was not read); `GetMostRecentlyUsedInputDeviceId(user, OfType)`; and delegates `OnInputHardwareDeviceChanged` (dynamic) and `OnInputHardwareDeviceChangedNative` (`Engine/Classes/GameFramework/InputDeviceSubsystem.h:207-222`). A HUD can read the flag every frame, or bind the native delegate once; no `Common UI` plugin is needed. Slate's `IInputProcessor` (`Slate/Public/Framework/Application/IInputProcessor.h:17-40`, registered with `FSlateApplication::RegisterInputPreProcessor`, SlateApplication.h:1570-1594) is the fallback.
- `FSlateApplication::IsGamepadAttached()` (SlateApplication.h:900) tells whether a pad exists at all.
**Focus and pad navigation** (`Slate/Public/Framework/Application/NavigationConfig.h`, `SlateApplication.h`)
- `FNavigationConfig`: `bTabNavigation`, `bKeyNavigation`, `bAnalogNavigation`, analog thresholds, `KeyEventRules` mapping keys to `EUINavigation`, virtual `GetNavigationDirectionFromKey`/`FromAnalog` (NavigationConfig.h:60-134); `FSlateApplication::SetNavigationConfig(TSharedRef<FNavigationConfig>)` (SlateApplication.h:1452), `SetUserFocus`/`SetAllUserFocus` (704-712), `SetAllUserFocusToGameViewport` (675). The project bypasses Slate navigation: one focused leaf widget turns keys into its own `EACMenuKey` events (ACMenuSurface.cpp:57-75), which avoids the usual focus-loss bugs.
**Game user settings** (`Engine/Classes/GameFramework/GameUserSettings.h:49-299`)
- `SetScreenResolution`, `SetFullscreenMode`, `SetVSyncEnabled`, `SetFrameRateLimit`, `SetOverallScalabilityLevel`, `SetResolutionScaleValueEx`, `ApplySettings`, `ApplyResolutionSettings`, `ApplyNonResolutionSettings`, `ConfirmVideoMode`, `RevertVideoMode`, `GetLastConfirmedScreenResolution`, `GetLastConfirmedFullscreenMode`, `IsDirty`. Community reports (versions unstated) say resolution may not revert in standalone or packaged builds: store the previous values yourself — [forum thread](https://forums.unrealengine.com/t/revert-video-mode-doesnt-actually-revert-resolution-in-standalone-packaged-mode/151115), [Epic page](https://dev.epicgames.com/documentation/unreal-engine/BlueprintAPI/Settings/RevertVideoMode)
**Loading screens** (`MoviePlayer/Public/MoviePlayer.h:132-195`): `FLoadingScreenAttributes` (`WidgetLoadingScreen`, `MoviePaths`, `MinimumLoadingScreenDisplayTime`, `bAutoCompleteWhenLoadingCompletes`, `bMoviesAreSkippable`, `bWaitForManualStop`, `bAllowInEarlyStartup`, `bAllowEngineTick`, `PlaybackType`) and `SetupLoadingScreen`; the project avoids it (package crash, ACLaunch.h:50-52).
**Force feedback** (`Engine/Classes/GameFramework/PlayerController.h:1272-1323`): `PlayDynamicForceFeedback(intensity, duration, left large, left small, right large, right small, action, handle)`, `ClientPlayForceFeedback`, `ClientStopForceFeedback`; a settings slider multiplies `intensity` at the single call (ACPlayer.cpp:820).
**Known interface bugs in 5.6 to 5.9**: no release-note or issue-tracker entry for UMG, Slate or focus in these versions was found by search. Community reports: a Common UI glyph regression in 5.8 (an action with no keyboard binding draws a wrong key brush; 5.7 drew none) — [forum](https://forums.unrealengine.com/t/commonui-unbound-action-matches-an-unresolvable-brush-entry-drawing-a-wrong-key-glyph-5-8-regression/2776174); Common UI input type flip-flopping because a virtual cursor sends mouse events — [forum](https://forums.unrealengine.com/t/commonui-gamepad-input-type-incorrect-when-using/2685649); cursor not hiding when using a gamepad — [forum](https://forums.unrealengine.com/t/mouse-cursor-not-hiding-when-using-gamepad/2841318). Old 4.x reports (input mode UI consumes pad input; focus lost on D-pad while a button is held) — [forum](https://forums.unrealengine.com/t/umg-when-a-widget-has-focus-action-mappings-arent-handled-on-the-player-controller/297435), [UE-45405](https://issues.unrealengine.com/issue/UE-45405). All unverified as to engine version.

### Inferences
- Device-aware glyphs, cheapest correct route: read `UInputDeviceSubsystem` (through `ULocalPlayer`'s platform user) in `DrawHUD`, or bind `OnInputHardwareDeviceChangedNative` once; map Gamepad to pad glyph strings. Cost 1 h for the flag (read the header again for the field name) plus 2-3 h for the glyph table. The project's keyboard strings live in three places (ACDirector.cpp prompts, ACHUD.cpp pause and retake menus).
- Canvas HUD stays; UMG or Slate is only needed for a scrolling credits list or text input.
- DPI: no change needed; add a "HUD size" multiplier on `S` (ACHUD.cpp:667) and a 16:9 centre clamp for ultrawide, about 1 h.

### Gaps
- Not read: `FHardwareDeviceIdentifier`'s primary-type field name, `FCanvasShapedTextItem::DrawStringInternal`'s outline support, `SSafeZone` behaviour on desktop Windows, any 5.9 release notes (none found offline).

## P2-D. Sourced numbers: motion, reading rates, subtitle timing, photosensitivity, palettes, revert timers (item 1)

### Takeaway
The first pass's estimates now have sources: Material 3 gives a duration ladder (50 to 1000 ms) and cubic-bezier curves; NN/g gives 100-500 ms; Apple's guidance is "brief and precise" feedback that can be cancelled; reading research gives 238 wpm; the BBC (via a secondary summary) gives 160-180 wpm, two lines, 68 percent of the width, 0.3 s per word minimum; WCAG and XAG give the flash limits; Okabe-Ito gives the colour-blind safe hexes. Stagger, ghost-bar and typewriter timings have no developer-sourced figure and remain derived or estimated, as marked.

### Cited Findings
**Motion**
- Material 3 durations (ms): short1 50, short2 100, short3 150, short4 200, medium1 250, medium2 300, medium3 350, medium4 400, long1 450, long2 500, long3 550, long4 600, extra-long1 700, extra-long2 800, extra-long3 900, extra-long4 1000 — [material-web tokens](https://raw.githubusercontent.com/material-components/material-web/main/tokens/versions/v0_192/_md-sys-motion.scss)
- Material 3 easing, cubic-bezier: emphasized (0.2, 0, 0, 1); emphasized-decelerate (0.05, 0.7, 0.1, 1); emphasized-accelerate (0.3, 0, 0.8, 0.15); standard (0.2, 0, 0, 1); standard-decelerate (0, 0, 0, 1); standard-accelerate (0.3, 0, 1, 1); legacy (0.4, 0, 0.2, 1); legacy-decelerate (0, 0, 0.2, 1); legacy-accelerate (0.4, 0, 1, 1); linear — same source.
- NN/g: most animation 100-500 ms; feedback about 100 ms; modal transitions 200-300 ms; 400 ms very slow, large travel only; entering slightly longer than exiting; animations usually run too long — [NN/g](https://nngroup.com/articles/animation-duration) (via search summary)
- Apple Human Interface Guidelines, Motion (read in full): add motion purposefully and never as the only way to say something important, supplement with haptics and audio; "aim for brevity and precision in feedback animations" (a game's succinct animation precisely tied to a successful action lets players "instantly get the message"); avoid motion on frequent UI interactions; "let people cancel motion" and do not make them wait for an animation to finish; keep 30 to 60 fps by default; in visionOS avoid sustained oscillation near 0.2 Hz and edge-of-view motion; game-specific guidance was added in June 2024 — [Apple HIG, Motion](https://developer.apple.com/design/human-interface-guidelines/motion.md)
- Disney's twelve principles in interfaces: from "The Illusion of Life" (1981); timing, secondary action and follow-through are the principles most relevant to interface animation; too much turns professional software into a cartoon — [IxDF](https://ixdf.org/literature/article/ui-animation-how-to-apply-disney-s-12-principles-of-animation-to-ui-design), [Creative Bloq](https://www.creativebloq.com/web-design/beginners-guide-designing-interface-animations-61617793)
- Epic's cost order for UMG animation (material-only, script-driven, Sequencer, layout-changing): [Epic UMG optimisation](https://dev.epicgames.com/documentation/en-us/unreal-engine/optimization-guidelines-for-umg-in-unreal-engine); Slate easing names in `ECurveEaseFunction`: Linear, QuadIn, QuadOut, QuadInOut, then cubic, and so on (`SlateCore/Public/Animation/CurveHandle.h:11-23`; the rest of the list was not read); `FMath::InterpEaseOut(A, B, Alpha, Exp)` exists (`Core/Public/Math/UnrealMathUtility.h:1287`). A cubic-bezier is not built in; port the four numbers with a small solver (about 25 lines) or use CubicOut (ease-out) as the closest built-in to the decelerate curves.
- Reaction windows: For Honor shows 300 ms of indicator for a 400 ms attack and leaves 200 ms to react; sub-200 ms reactors are "exceedingly rare" — [Ubisoft](https://ubisoft.com/en-gb/game/for-honor/news-updates/9OPowoU28h2YRO8zSvw5z/testing-grounds-how-attacks-are-changing)
- Ghost or delayed damage bars: community descriptions only (back bar drains slowly behind a front bar that drops at once; timer variants reset on further damage); one Steam thread shows players misreading a lingering segment — [Godot forum](https://forum.godotengine.org/t/delayed-health-reduction-with-indicator-in-textureprogressbar/27228), [Steam](https://steamcommunity.com/app/1585180/discussions/0/4629233756625968028). No developer statement with numbers was found.
**Reading rate and subtitle timing**
- Adult silent reading: 238 wpm non-fiction, 260 wpm fiction, 183 wpm aloud; 190 studies, 18,573 participants — [Brysbaert 2019](https://www.Gwern.net/doc/psychology/linguistics/2019-brysbaert.pdf)
- BBC subtitle guidance as relayed by a secondary page that reproduces it: 160-180 wpm (0.33-0.375 s per word); minimum display about 0.3 s per word (1.2 s for four words); maximum 68 percent of the width of a 16:9 picture (90 percent of 4:3); two lines (three only if no important picture is covered); break at logical points, ideally punctuation; ideally one sentence per caption; keep captions inside the central 90 percent vertically and 75 percent horizontally; sound labels only when crucial; music that is part of the action in capitals (POP MUSIC ON RADIO); "MUSIC:" plus name or a label such as EERIE MUSIC for unknown pieces; lyrics between music-note signs; whispers and emotions in brackets ([angrily]); stressed words in capitals sparingly, emphasis in italics. The same page lists a minimum gap between captions of 1.5 seconds, which conflicts with other sources (2 frames; Clearcast under a second): treat as unreliable — [Clevercast summary](https://clevercast.com/bbc-subtitling-guidelines); the BBC's own pages could not be fetched
- 37 characters per line is attributed to the BBC and to Teletext by some sources and denied by another ("BBC does not prescribe a maximum"); ranges of 37 to 42 are common — [search summary](https://www.getsubly.com/post/captioning-standards-and-protocol)
- Netflix English adult 20 characters per second (children 17); TED 21; Netflix 42 characters per line, 2 lines, shortest subtitle 20 frames, longest 7 s; DCMP 32 characters; reading-speed studies: 12, 16 and 20 cps made no difference to comprehension in a 74-viewer eye-tracking study — [Meetwave summary](https://meetwave.io/blog/subtitle-reading-speed) (secondary)
- XAG 104: lines no longer than 40 characters, two lines (three in exceptional cases), larger default than the XAG 101 minimum because subtitles are on screen briefly, background colour and opacity 0-100, speaker named when it changes, direction arrows — [XAG 104](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/104)
- XAG 116 (non-core UI time limits): at least 20 s warning to extend, adjustable up to ten times the default, or turned off; a dialogue or tutorial text element should be adjustable in display time or dismissed on input — [XAG 116](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/116)
- Revert timer: Windows' own "Keep these display settings?" counts down 15 s (user reports; no Microsoft page found) — [Microsoft Q&A](https://learn.microsoft.com/en-us/answers/questions/2796233/hdr-and-advanced-color-setting-automatically-switc)
**Photosensitivity**
- WCAG 2.2 SC 2.3.1: no more than three general flashes and no more than three red flashes in any one second, or a combined flash area no more than 0.006 steradians within any 10 degree field (25 percent of that field); a general flash is a pair of opposing changes of at least 10 percent of maximum relative luminance with the darker image below 0.80; saturated red is R/(R+G+B) at or above 0.8, states more than 0.2 apart in CIE 1976 UCS; reference area 341 x 256 px at 1024 x 768 — [W3C](https://www.w3.org/WAI/WCAG22/Understanding/three-flashes-or-below-threshold.html)
- XAG 118: same 10 percent and 0.8 definition; fail at more than about three flashes per second over about 20 percent of the screen or more; red flash when the (R-G-B) x 320 change exceeds 20; spatial patterns (bands) with more than 10 percent contrast over about 20 percent of the screen fail; about 1 in 4,000 people can have a photosensitive seizure; prefer removing the trigger to a splash warning; Harding FPA named — [XAG 118](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/118)
- Game Accessibility Guidelines: flashing sequences over 5 s; more than three flashes per second over 25 percent or more of the screen; moving patterns over 25 percent; static patterns over 40 percent; never call content "epilepsy safe", name the setting by what it controls — [GAG](https://gameaccessibilityguidelines.com/avoid-flickering-images-and-repetitive-patterns/)
- The three differ on area (20 percent XAG, 25 percent WCAG and GAG): use the stricter 20 percent.
**Colour-blind safe palette and contrast**
- Okabe-Ito (Wong 2011): black #000000, orange #E69F00, sky blue #56B4E9, bluish green #009E73, yellow #F0E442, blue #0072B2, vermillion #D55E00, reddish purple #CC79A7 — [NYU Siegal lab](https://siegal.bio.nyu.edu/color-palette/), [ConceptViz](https://conceptviz.app/blog/okabe-ito-palette-hex-codes-complete-reference)
- XAG 102: 4.5:1 normal text, 3:1 large (36 px PC, 52 px console at 1080p), 3:1 inactive, 7:1 high-contrast mode, measure against the lowest-contrast part of the background; XAG 103: never colour alone, add shape, pattern, icon or text; let players choose colours when colour carries meaning, with a preview over dark, mid and bright scenes — [XAG 102](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102), [XAG 103](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/103)
**Further XAG items now read**: XAG 117 (motion): settings for camera shake, bob, motion blur, radial blur, speed lines, field of view, auto-centre camera delay and speed; XAG 108 (difficulty): four or more presets, change at any time, adjust mechanics separately, non-demeaning names, pausable single-player including cinematics; XAG 115 (errors): visually distinct errors, unapplied-changes warning, reset to defaults, no button holds to confirm destructive actions; XAG 110 (haptics): off and intensity slider, never the only cue; XAG 107 (input): remap everything including the Esc key, avoid holds beyond 2-3 s, sensitivity range of at least 50 percent, activate on release for pointer buttons — each at `https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/<number>`; XAG number-to-title list from the Learn index: 101 Text display, 102 Contrast, 103 Additional channels, 104 Subtitles and captions, 105 Audio accessibility, 106 Screen narration, 107 Input, 108 Game difficulty, 109 Object clarity, 110 Haptic feedback, 111 Audio description, 112 UI navigation, 113 UI focus handling, 114 UI context, 115 Error messages and destructive actions, 116 Time limits, 117 Visual distractions and motion settings, 118 Photosensitivity (search result summary).

### Inferences (derived from the figures above; each states its basis)
- Project durations against the ladder: reticle ring about 0.18 s (between short4 200 ms and short3 150 ms: fine); burn 0.7 s (extra-long1, intentionally theatrical); slate 1.45 s; stamp wait 0.55-0.60 s (long2-long4). Apple's "let people cancel motion" and "do not make them wait" apply to the 0.55-0.60 s stamp lock on every title-menu action (ACHUD.cpp:1595): allow a second press to skip it. Cost 30 minutes.
- Typewriter: 238 wpm is about 20 characters per second at six characters per word including the space (my arithmetic); the project's pencil reveals run at 22 cps (prompts, 0.045 s per character, ACHUD.cpp:1377) and 33 cps (tips, 0.03 s, 1416). 22 cps matches Netflix's 20 cps adult limit; 33 cps is faster than reading, which is acceptable for a reveal if the line is complete before the player must act. For a 40-character prompt the reveal takes 1.8 s: the player has the prompt only after that, so a prompt that needs a reaction should appear whole.
- Subtitle hold: BBC's 0.3 s per word minimum and 160-180 wpm suggest a 12-word line at least 3.6 s; the project's stage directions stay 3.2 s (ACHUD.cpp:1322), fine for 6-8 words.
- Revert timer: use 20 s (XAG 116's minimum warning; Windows uses 15 s), with the safe default (revert) on timeout. 
- Stagger: use 50 ms (short1) between neighbours, total under 300 ms (derived, no direct source).
- Ghost bar: if added, hold about 400 ms then drain over about 300 ms (estimate, no source); the project's burn frame already shows loss, so a ghost bar is optional.
- Colour: for loss use vermillion #D55E00 instead of pure red if a second hue is introduced; keep paper white as the information colour.

### Gaps
- BBC's own text, Material's own pages and the NN/g article text were not read directly; no developer-sourced ghost-bar, stagger or typewriter figures; no source for radial-flash or "scene cut" thresholds beyond WCAG and XAG; no player-tested palette for paper and red.

## P2-E. Interface pattern collections, talks and studies (item 2)

### Takeaway
The two collections could not be browsed in depth (Game UI Database returned 403; Interface In Game's front page lists screen types only). The strongest evidence found is a peer-reviewed comparison of information displays, the Xbox guideline pages with named games, a For Honor timing post and a few design articles. One result changes a design assumption: health on the HUD in numbers or icons beat blood-splatter and bars in a controlled study.

### Cited Findings
- Peacocke, Teather, Carette, MacKenzie and McArthur (2018, Entertainment Computing 26:41-58): four experiments on first-person shooter displays (ammo 20 participants, health 24 participants with 12 displays, weapon, navigation), expert players on a 75-inch TV at about 15 ft with a pad. Ammo: a number on the gun (diegetic) was best, about 35 percent fewer wasted shots and about 26 percent faster reloads than icons on the HUD. Health: numeric HUD displays best (number on top of the HUD: 76 percent escape rate); a bar on the HUD worst (46 percent) though participants preferred bars; icons in the game world came close; blood splatter performed poorly; screen position mattered less than the type of visualisation. Navigation: a navigation line best, mini-maps close, compass worst. Conclusion: do not default to diegetic; pick the format per information type, then place it; avoid splatter for health. Limits: displays tested in isolation, self-assessed expertise, no eye tracking, no story — [York University summary](https://www.yorku.ca/mack/ec2018.html)
- Interface In Game screen-type counts (Credits 259, Game over 220, Loading 494, Overlay 3021, Settings 1933, Start screen 498, Tutorial 905, and so on) with no category for HUD, pause or death — [Interface In Game](https://interfaceingame.com/). Game UI Database: over 55,000 screenshots and videos, filterable by HUD element, type, style and feature, built by Edd Coates (page blocked) — [Aftermath index](https://aftermath.site/game-ui-database.md); a Unity blog points to Coates's article on UI design patterns — [Unity blog](https://unity.com/blog/games/how-to-immerse-your-players-through-effective-ui-and-game-design)
- Guideline pages name the following games and patterns (from the XAG pages read): damage and threat direction: Fenyx Immortals Rising (outlined arrow toward the attacker), Grounded (red halo with audio and vibration twins), Far Cry New Dawn (caption "explosion" with an arrow), For Honor (icons outlined black then white, guard indicator with left, right and top zones), Minecraft (caption arrows < >), Gears 5 (speaker name, "(on radio)", "<music intensifies>"); settings and options: Forza Horizon 4 (subtitle preview in game, colour-blind modes, per-assist difficulty), Halo Infinite (sliders for blur, shake, full-screen effects, speed lines, FOV, look sensitivity per axis), Sea of Thieves (auto-centre camera on/off with delay and speed; vibration intensity), Cyberpunk 2077 (additive camera motion), The Outer Worlds (separate conversation, bark and cinematic subtitle toggles; four modes including Story), Battlefield 2042 (colour-blind presets plus custom with a preview), Fallout New Vegas (HUD colour), Eagle Island (outline characters, dim backdrop), Gears 5 (tap or hold challenge setting), The Long Dark ("accessible interactions" converts holds to presses), Grounded (unapplied-changes warning, reset to factory defaults, auto-save interval) — [XAG 102](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102), [103](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/103), [104](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/104), [107](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107), [108](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/108), [115](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/115), [117](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/117)
- Attack telegraph: For Honor's indicator timing (above); Sekiro's red kanji for unblockable attacks is criticised for covering the enemy's body and for being one symbol for three attack types (forum-based) — [Ubisoft](https://ubisoft.com/en-gb/game/for-honor/news-updates/9OPowoU28h2YRO8zSvw5z/testing-grounds-how-attacks-are-changing), [Ludo guide](https://www.ludo.guide/guide/sekiro-shadows-die-twice/gameplay-mechanics/tackling-unique-and-perilous-attacks); Sekiro shows two posture bars only in boss fights, the enemy's above the player's — [Ludo guide UI](https://www.ludo.guide/guide/sekiro-shadows-die-twice/getting-started/user-interface-ui-explained)
- Title, pause and settings screens (secondary articles): a good pause menu gives quick access to resume, settings and quit and reliably pauses; thematic or diegetic pause screens are a missed opportunity if plain but cost rendering; letting players change difficulty from the pause menu is suggested; a dense settings screen praised for grouping related sound controls and keeping control personalisation off the first level; destructive confirmations could swap colours; a title screen reuses the game's own artwork for a cohesive identity — [Wayline, immersive pause menus](https://www.wayline.io/blog/designing-immersive-pause-menus), [Eclogue menu teardown](https://sacanthias.github.io/blog/eclogue-menus-design/), [GDevelop on borrowing UI](https://gdevelop.io/blog/borrowing-without-copying-ui). No source found on a title screen's "first five seconds".
- Death and retry: Celeste respawns at the checkpoint in under half a second with a burst and flash (secondary analysis); a lean game-over suits fast loops, heavy break-down screens frustrated players (anecdotal article); Hades treats death as progression (essay) — [game juice](https://gamejuice.pages.dev/articles/platformer-juice-celeste-model), [game-wisdom](https://game-wisdom.com/general/permadeath-vs-churn-friction-problem-game-design), [Critical Video Game Studies](https://criticalvideogamestudies.com/hades-death-and-the-players-experience/)
- GDC: a 2016 talk "Tenacious Design and the Interface of Destiny" exists (speaker spelled Candland; the secondhand report that half of testers missed a damage indicator is unconfirmed) — [GDC Vault](https://gdcvault.com/play/1023107/Tenacious-Design-and-The-Interface); a compiled index lists titles such as "Menus", "No Text, No Tutorial", "Narrative Experience: First Interaction Design" and "Designing Text UX for Effortless [reading]" (titles reconstructed from links; no slides or transcripts retrieved) — [index PDF](https://www.jokkepalm.se/pdf/UX_and_UI_design_talks_at_GDC.pdf)
- Telegraph design (Game Developer): warn before damage so a hit feels fair, state the exact action, layer animation, sound, voice and force feedback — [Game Developer](https://gamedeveloper.com/design/enemy-attacks-and-telegraphing)

### Inferences
- Health display: the project's film-strip frames are icons on the HUD (bottom left, 22 px frames). The study ranks numeric and icon-in-world displays above bars and ranks splatter low; icons on HUD sit between. The project already pairs icons with a full-screen red hit flash (a splatter-class cue, ACHUD.cpp:784-789). Keep the strip, but treat the red wash as feedback, not as the health read; the strip must stay readable at low alpha (it rests at 0.28 and is the only health read, ACHUD.cpp:797: the study's caution is that hiding health costs escapes; recommend "always visible" as the default for the fight scenes and fading only in cut scenes; this is an inference, the study did not test auto-hiding).
- Navigation: the best performer was a navigation line; the project's goal marker with a label is a point marker close to a line. Compass worst: the human's "no compass" instinct is supported.
- Strongest copy-worthy patterns, naming references: outlined directional arrow brighter on commitment (Fenyx; the project's chevron), layered telegraph with exact action (For Honor's 300 ms indicator), sound-caption conventions in brackets and capitals (BBC; Gears 5), separate sliders for each motion effect (Halo Infinite), previews inside the settings screen (Forza, and the project's scene previews), lean retry (Celeste), unapplied-changes and reset (Grounded).

### Gaps
- No description of specific title-screen, pause, settings or end-of-run screens from the two collections; Game UI Database and the GDC pages are blocked or title-only; no transcripts or slide PDFs; no Hades, Dark Souls or Sekiro retry timings.

## P2-F. Further subjects (item 5)

### Takeaway
Most of these are covered by sourced guidance plus the project audit. The film-document ideas are design proposals; only the slate fields and timecode are sourced.

### Cited Findings and Inferences by subject
- **Information hierarchy and attention.** Sourced: XAG 117 and GAG ask for an option to hide or stop background movement because it distracts from gameplay elements — [XAG 117](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/117), [GAG](https://gameaccessibilityguidelines.com/provide-an-option-to-turn-off-hide-background-movement/); Apple: avoid motion at the edge of the field of view in immersive displays and sustained oscillation near 0.2 Hz — [Apple HIG](https://developer.apple.com/design/human-interface-guidelines/motion.md). The NN/g pre-attentive page was not retrievable. Inference (design knowledge, unsourced): one moving cue at a time; the chevron pulse, goal marker pulse (ACHUD.cpp:1697, 2.4 rad/s) and title prompt pulse (3 rad/s, 1381) are three simultaneous periodic motions in different scenes only; keep at most one on screen in a fight.
- **Teaching timing and enemy intent.** Sourced: For Honor 300 ms indicator and 200 ms reaction; telegraph rules (Game Developer); XAG 107 asks for game speed control. Inference: teach once with a note (the project's tip, ACDirector.cpp:2983), then show timing after the first miss only; the 21 em timing readout already does that when the setting is on.
- **Off-screen threats and wayfinding without a compass.** Sourced: Fenyx arrow; Minecraft and Far Cry caption arrows; the York study (compass worst, navigation line best). Project: chevron and goal marker exist. Inference: add a doubled chevron and a short click or rumble when the foe starts a blow so the twin is not colour only.
- **Interface sound and haptics.** Sourced: XAG 110 (off, intensity slider, never the only cue); XAG 103 (pair haptics with another cue); Apple: supplement visual feedback with haptics and audio. Project: `ui_paper`, `ui_key`, `ui_stamp` (ACHUD.cpp:714-718, 1626); rumble hard-coded (ACPlayer.cpp:820). Inference: rumble scale slider (30 minutes); a clean parry as a short pulse on the small motors and a hit as a longer pulse on the large motors (estimate: 0.1 s and 0.2 s).
- **Pad rumble design.** Engine call and parameters read in `PlayerController.h:1323` (intensity, duration, four motor flags); design values are estimates.
- **Pause and photo modes.** XAG 108: single-player games pausable at any time including cinematics; Wayline: allow difficulty change from pause. Project: pause menu done with scene keys; whether cinematics pause was not tested. Photo mode: no source; not recommended for the jam.
- **First-launch flow.** Gears 5 enables subtitles at first launch then shows its accessibility menu (XAG 104); XAG 118 prefers removing triggers over warnings; Forza's first screen offers "Press X for Accessibility" (XAG 106 example). Project: none (audit P2-A); boot cards exist as the place (`ACLaunch.cpp` `Cards`, `AnyKey`). Inference: after the cards and before the title, one screen with subtitle size (preview line), brightness (the calibration card) and a flash-effects choice, skippable with any key; 4-6 hours.
- **Credits.** Project: one credit line plus the camera report; a roll in court-record type with the DEVLOG "who did what" supports the Glass Box prize (unsourced); 3-5 hours.
- **Loading and transitions.** Engine loading-screen system read (`MoviePlayer.h:132-195`); the project's boot-map approach avoids it. Apple: do not make people wait for animation to finish: apply to slates and stamps with an input to skip.
- **Error and crash messages.** XAG 115: visually distinct errors, review or undo before destructive actions, unapplied-changes warning, no holds to confirm. Project: no confirm for "quit to desktop" or "put everything back" was seen (not verified); `bDisplayWaiting` unapplied state exists.
- **Localisation readiness.** English only; the HUD uses `FString` and `TEXT()`; the engine's text shaping handles any script (`FSlateFontCache::ShapeBidirectionalText`, used at ACHUD.cpp:114). No further source.
- **Title and logo design.** The title card is 100 px Cinzel with 300 tracking (ACHUD.cpp:580); XAG exempts logotypes from contrast tests ([XAG 102](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102)).
- **End-of-game summary.** The camera report exists (ACHUD.cpp:247-346). The York study supports giving players a displayed number for things they care about rather than a pictorial approximation (applies to ammo and health, not to summaries). Inference: add takes, burnt frames, parries and time as typed numbers (3-5 hours).
- **Film-document styling.** Sourced: a slate shows production, scene, take, roll, date and director (American slates add camera angle); digislates show SMPTE timecode synced to the camera — [Backstage](https://www.backstage.com/magazine/article/what-is-a-clapperboard-film-slate-76172/), [Wikipedia](https://en.wikipedia.org/wiki/Clapperboard). Proposals (unsourced), each with a meaning in play: slate = retry counter (done, ACHUD.cpp:168-233); timecode burn-in HH:MM:SS:FF in a corner = the court's record of play time (30 minutes); leader countdown 5-4-3-2-1 over 2.5 s on a retake, skippable = "the take begins, control is yours" (1-2 hours); cue marks reserved for "the camera is about to be taken" (keeps the rule that the camera is only taken at a story beat); exhibit labels with case numbers on interactable objects = evidence is what you can touch (the settings screen already uses an "EXHIBIT" tag style, ACHUD.cpp:1926); stamps "PRINT" and "NG" (done); redaction bars over names on the end card as a replay reveal (1 hour); a rating card on the boot sequence; no "scene missing" card (reads as unfinished).

### Gaps
- No source for first-launch flow beyond Gears 5; no tested parry-rumble values; no source on credits; no source for film-document styling beyond slates and timecode.

## P2-G. The two ranked lists (item 6)

Costs are estimates, already doubled per the project rule. Rank is by expected effect on the judged categories (Fun, Gameplay, Visuals, Audio, Theme) per hour, then by how much it reduces risk. "Source" names the evidence. None of this was built or run.

### Ten most valuable small changes (each about 3 hours or less)
1. **Subtitle layout: break at about 42 characters (a measured width of about 760 px at the Standard size instead of 1267 px), at most two lines, and a constant dark backing of alpha 0.35-0.55 behind the lines** (ACHUD.cpp:363, 764-773). Measured now: about 70 characters per line and a 0.08-0.26 band at the baseline, giving 2.4-3.6:1 over a lit shot. Source: XAG 104 (40 characters, two lines, solid background), BBC and Netflix norms (P2-D). 1.5 h.
2. **Raise in-play text to 22 em or more and secondary sheet text to alpha 0.85 or more.** Eleven text sites are below 18 px body height; seven settings-sheet text roles measure 1.8-4.0:1 against 4.5:1 (P2-B, P2-B2). Edit the numbers at ACHUD.cpp:226-232, 263-266, 337, 343, 429-445, 529-567, 1009, 1455-1480, 1800-1927. Source: XAG 101, 102. 2 h.
3. **Controller vibration slider (0-100 percent) on CONTROLS**, multiplying the intensity at ACPlayer.cpp:820. Source: XAG 110, GAG. 45 min.
4. **Screen shake and camera kick slider on PLAY**, wired to the existing `ac.Punch` and kick values. Source: XAG 117 (Halo Infinite model). 1.5 h.
5. **Rename "Flashes" to "Screen flash effects" and extend it to the burn and the parry cut; cap any chain of full-screen flashes to three in a second.** Source: GAG (never "epilepsy safe"), WCAG 2.3.1, XAG 118. 1.5 h.
6. **Keep the health strip at full strength during fights** (idle alpha 0.28 at ACHUD.cpp:797 now), fade only in cut scenes, and offer "always show" in PLAY. Source: Peacocke et al. 2018 (health information measured best on the HUD); XAG 102 contrast. 1 h.
7. **Shape twin for the off-screen chevron**: a double chevron and a short sound when the foe starts a blow (ACHUD.cpp:1663 now differs by colour and alpha only). Source: XAG 103 (never colour alone). 1.5 h.
8. **"Press instead of hold" setting** for Shift hurry and "F hold to strike the match" (ACDirector.cpp:3381; ACHUD.cpp:1321). Source: XAG 107, The Long Dark. 2 h.
9. **Display revert countdown**: after "Apply window and size" show a 20 s countdown, default action revert; keep the previous values in the project (do not trust `GetLastConfirmed...` in packaged builds). Source: XAG 116 (20 s), Windows (15 s), forum reports on `RevertVideoMode`. 3 h.
10. **Let a second press skip the 0.55-0.60 s stamp lock** on title-menu actions (ACHUD.cpp:1595) and cache the `ac.Workprint` console variable pointer (ACHUD.cpp:809 and many more). Source: Apple HIG ("let people cancel motion"). 1 h.

### Ten most valuable larger changes (3 hours to about 2 days, each with a time-box and fallback)
1. **Device-aware prompts and glyph set** drawn in the project's own style (generic circles and caps, no platform art): all prompts (ACDirector.cpp:2756, 2982, 3381), the pause margin (ACHUD.cpp:1469-1482), the retake menu (1516-1527), the title keycaps (1286-1288). Use the engine's `UInputDeviceSubsystem` most-recently-used device (P2-C); no Common UI. 5-8 h. Time-box 8 h; fallback: glyphs on the retake menu and the match prompt only.
2. **First-launch screen in the boot sequence**: subtitle size with a live preview, brightness with the calibration card, flash-effects choice; any key skips. Source: XAG 104 (Gears 5 pattern), XAG 118. 5-8 h. Time-box 8 h; fallback: subtitle size only.
3. **Controls remapping page** for keys and pad (currently "fixed in this cut", ACSettings.cpp:409; bindings in ACPlayerController.cpp:87-100). Source: XAG 107, GAG basic. 10-16 h. Time-box 12 h; fallback: separate invert X and Y plus stick dead zone and sensitivity per axis.
4. **A player-facing parry window indicator**: a ring closing on the reticle during a telegraph, with the 300 ms minimum warning and a "window" setting beyond Parry help. Source: Ubisoft numbers (300 ms indicator, 200 ms reaction). 6-10 h and needs the human's feel pass. Fallback: keep the blade flare.
5. **Directional damage arc** with sound and rumble twins, alpha fade about 0.4 s (estimate). Source: Fenyx, Grounded (XAG 102, 103). 4-6 h.
6. **Subtitle options set**: background colour and opacity, speaker names on (code exists, off at ACHUD.cpp:377), subtitles separate from spoken lines, direction arrows for off-screen story sounds, a preview line. Source: XAG 104. 6-10 h.
7. **End-of-run record card**: takes, burnt frames, parries, time, typed in the court record with a one-line verdict, extending `DrawReport` (ACHUD.cpp:247-346). 5-8 h. Fallback: add one page to the report.
8. **Rolling credits** in court-record type including the DEVLOG "who did what" and the tools used (Glass Box). 5-8 h. Fallback: extend the existing credit line to a three-page card.
9. **Game speed slider (70-100 percent) and a parry-window multiplier**, framed as "modify the rules" (Celeste's wording) in PLAY. Source: XAG 107, 108, Celeste. 5-8 h; needs the human's play because it changes feel. Fallback: only extend "Parry help" with a fourth level.
10. **Ultrawide clamp, HUD size multiplier and safe-margin row**: clamp the canvas HUD to a centred 16:9 box and scale `S` (ACHUD.cpp:667) by a setting from 0.8 to 2.0; XAG 101 asks for scalable text up to 200 percent. 5-6 h. Fallback: the multiplier only.

### Coach's note
- The marker font and boil strokes (ACHUD.cpp:87-88, ACWorkprint.cpp:84-110) conflict with the recorded steer "official and serious, no marker fonts, no jitter": decide before adding more type work (the human's call).
- Highest return per hour in the judged categories: small items 1, 2, 6, 7 (readability, theme and fairness are what a judge sees in the first two minutes), then larger items 1 and 2 (device glyphs and first-launch screen show care for the player in the first 30 seconds).
- Not recommended: a Common UI migration, UMG widget assets, a photo mode, a ghost-bar on top of the burning frames, a "scene missing" card.
