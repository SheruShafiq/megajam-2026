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
