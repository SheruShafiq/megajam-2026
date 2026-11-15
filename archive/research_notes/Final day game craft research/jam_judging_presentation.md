# Jam judging and entry presentation: Epic MegaJam and general jam craft

Scope note: about 17 tool calls. Several primary pages returned HTTP 403 (Epic's 2021 and 2022 winner blogs, Epic's 2025 news page, itch.io creator docs 404). No source found for how long Epic judges play each entry, for judge interviews, or for 2023-2025 winner write-ups beyond title lists. Those are listed as gaps, not guessed.

## 1. The 2026 jam's own rules, criteria and advice (primary)

### Takeaway
The jam page states the seven criteria, the prize list and Epic's own advice: scope small then polish, test-build on day two, show gameplay early in the video. Two points need checking against the project's plan: Epic "recommends a development build", and the Glass Box prize has no stated format.

### Cited Findings
- Theme "Director's Cut" ("Your vision, your edits, your final cut."). Build period Nov 12-15; submission deadline Nov 15, 5:59 PM PST / 8:59 PM EST; winners announced by Jan 29, 2027; 155 entries listed at time of fetch — [2026 Epic AI MegaJam, itch.io](https://itch.io/jam/2026-epic-ai-megajam)
- Judges score each qualified entry 1 to 5 on: Ambition and innovation, Theme, Fun factor, Gameplay, Visuals, Level design and game progression, Audio. Panel size and names are not listed — same page
- Prizes relevant here: Best Overall UE $7,500/$5,000/$2,500; Solo Driver $2,500; Render Royalty $2,500; Render Royalty NVIDIA RTX Award (one GeForce RTX 5090, eligibility restrictions apply); Glass Box $2,500 (best dev log); Hyper3D $10,000 pool split among winning teams that used Rodin; Development Continuation Grants up to $50,000 per team; partner prizes include fal, Tripo, Meshy, Reallusion, Rokoko, AMD, Intel — same page
- The same page: agents are unlimited, AI use optional; "Scope small, then polish. A finished, fun game beats an ambitious broken one"; "Make a test build on day two so the last day isn't a surprise"; "Keep notes as you go to make your dev log easier to write"; "Show gameplay early in your video" — same page
- Package: "A development build is recommended"; zip named "TeamName_GameName"; desktop under 1 GB; upload to own itch.io account then submit to the jam; 30-60 s gameplay video link; dev log link optional but required for Glass Box; tools used list (needed for some partner prizes) — same page
- A project page that summarises the same jam: Glass Box is "best development journal documenting how the game was made"; the page "gives no format, length, or content requirements for the journal"; judging weights and scoring process not given — [ProjProd summary](https://www.projprod.com/post/epic-ai-megajam-2026)
- Prizes stack: "A submission can win a main award and an additional award" — same ProjProd page, and in 2025 the rules said a winner can take one primary category plus modifiers (see section 2)

### Inferences
- Project CLAUDE.md says "Windows Shipping". The jam page says a development build is recommended. A Shipping build is allowed (rules say "package a build"), but the project notes that Shipping has already failed twice where the editor was fine. Epic recommending Development suggests their reviewers may expect console/log access. Cost of hedging: one extra package (about an hour of machine time, estimate). Suggest: if the Shipping package passes the clean-folder run, submit it; keep a Development zip ready as fallback, but never submit two entries (rule: one entry).
- Prize stacking means the Glass Box dev log is a separate scoring surface from the game: worth doing even at a modest standard.
- Judges' criteria include "Level design and game progression": a visible rising sequence (court, house, knife, gun, brawl, fire, end card) maps to this directly; make the progression legible in the video.

### Gaps
- Judge names, count, scoring weights, minutes per entry: not published.
- Official Rules PDF (Box link) not fetched; the project must re-read it for rule 7/8/15 details.

## 2. Past Epic MegaJam winners and finalists

### Takeaway
Epic's announcements are mostly lists with little reasoning. Across years the pattern in the lists is a main prize per engine track plus many small "modifier" prizes (solo, audio, visuals, photogrammetry), and the same game often wins several (a strong base game stacks). Reasons judges gave are not publicly documented in what I could fetch.

### Cited Findings
- 2023 Best Overall UE: 1 Rolling Back, 2 Neo-Siege, 3 The Lost Slipper. Student: 1 Solaris. Modifiers: Army of One (solo) Lamp Lighter; Audio Experience Solaris; Make Us Go Wow Photoreal Format Wars; Stylized Railroad Roony; Character Animation Fat Elvis. Source gives titles only, no descriptions — [Unreal Source: 2023 MegaJam winners](https://unrealsource.com/d/2023-epic-megajam-winners/)
- Solaris won the Student first place and the audio modifier in 2023 — same page. Pattern: one strong game taking main plus special prize.
- 2022: Fregward: Spirit Warden (Catfrog) first, then Beyond Outbreak and Backstage Shenanigans — search snippet of [Epic 2022 winners blog](https://www.unrealengine.com/en-US/blog/presenting-the-winners-of-the-2022-epic-megajam) (page itself returned 403; second-hand)
- 2021: BotiBoi (Purple Team) first, Seekers second, The Rat Way Home third; 504 submissions, 3,000+ participants — search snippet of [Epic 2021 winners blog](https://www.unrealengine.com/en-US/blog/presenting-the-winners-of-the-2021-epic-megajam) (403 on fetch; second-hand)
- 2025 (theme "Here we go again"): UE 1st These Four Walls (Team TFW), 2nd Phantom's Manor, 3rd Renaissance. Solo (Army of One) went to Memory Gate. These Four Walls also won the audio award (Conductor); Phantom's Manor won Puppeteer (custom character); Crashowary won Photoreal and Procedural; Kronos won three modifiers; 491 entries listed — [2025 Epic MegaJam, itch.io](https://itch.io/jam/2025-epic-megajam)
- 2025 criteria were six (theme, fun, visuals, level design, audio, gameplay); every art asset needed a material other than DefaultMaterial; a winner can take one primary category plus modifiers, each team one modifier — same page
- 2025 judging timeline: contest rules promised a Dec 14 notification; Epic's Jan 5 update blamed a large entry count; winners announced March 12, 2026 on Inside Unreal. Epic said the panel has "multiple industry specialists", gave no scoring method, and "committed to streamlining the judging process for a quicker turnaround in 2026"; one commenter said they got no scores per criterion — [Epic forum: 2025 update thread](https://forums.unrealengine.com/t/2025-epic-megajam-mega-stack-o-jam-update/2689696)
- A forum user asked whether entries needing high-end NVIDIA GPUs exclude players; Epic did not respond — same thread

### Inferences
- Because main winners usually also collect audio or look prizes, audio and visual polish are cheap multipliers on a good base. In 2025 the audio award went to the main winner.
- Solo prize in 2025 went to a game by one person, not necessarily the most ambitious: Solo Driver here is an easier prize than Best Overall; do not trade completeness for scope.
- Expect results possibly well after Jan 29, 2027 given 2025's slip (estimate); not actionable for the final day.

### Gaps
- What "ambitious but lost" entries got wrong: no source found. Winner trait lists (length, scope) not fetchable; Epic's blogs 403.
- 2024 results not found. 2021/2022 winner descriptions and judge commentary not retrieved. The YouTube 2025 results stream exists ([Epic MegaJam 2025 Winners Announcement](https://www.youtube.com/watch?v=SsR4mzX9-4o)) but I could not read a transcript; a human skim of it for judge comments is worth 15 minutes.

## 3. How judges work in practice

### Takeaway
No public Epic statement on minutes per entry. General judging evidence: a few minutes per game, a crash or a failure to run in the opening is close to fatal, easy access and clear instructions are rewarded, narrative and a strong core mechanic beat impressive graphics without play.

### Cited Findings
- Rob Miles judged 62 jam entries in about five hours (roughly five minutes each, his figure derived: the five-minute rate is the fetcher's estimate). He rewarded games that run easily, clear instructions, narrative and a strong core mechanic; penalised failed runs, missing instructions (spent five minutes finding the goal) and "impressive graphics and physics without engaging gameplay" — [Rob Miles on judging a jam](https://www.robmiles.com/journal/2015/31/3/meatlyjudged)
- Defold's jam advice (Ian Campbell): players will likely play 3 to 10 minutes; introduce the mechanic quickly; give a safe area to learn it; "better to have one or two really well polished and fun levels than a dozen broken and unfun levels" — [Defold big list of jam advice](https://defold.com/2022/07/22/Big-list-of-game-jam-advice/)
- One jam (RPG Maker 2025) treats a crash or hard lock in the first ten minutes as automatic disqualification; this is one jam's policy, not Epic's — via search summary, [itch.io judging criteria topic](https://itch.io/jam/rpg-maker-2025-game-jam/topic/4685664/judging-criteria)
- Another judge post notes very polished games may be suspected of not being made in the jam — search summary of itch.io forum posts (primary pages not individually fetched)

### Inferences
- With 150 to 500 entries and a panel, expect per-entry time of minutes, and the video plus first minute of play decide the mental score before level design is seen. The opening two minutes (court, then house) must carry the pitch.
- Controls shown on screen at first need, with a goal line within 30 seconds, matches what judges penalise when missing. The project's own rule (keys within 30 s) is supported.
- Long unskippable cut-scenes: no Epic-specific source; the player-agency principle and Defold's "safe area to learn" suggest: let the court section be skippable or short, or ensure play begins fast.

### Gaps
- Epic judge streams or interviews on how they play: not found. Behaviour on crashes: no Epic statement.

## 4. General jam wisdom and submission failures

### Takeaway
Most fatal failures are packaging: wrong files zipped, missing runtime, never run from a clean folder, platform-only-tested-in-editor. The cure is boring: run the uploaded zip from a clean folder before the deadline.

### Cited Findings
- Common failures in itch comments: missing engine DLLs, uploading only the exe instead of the full output folder, missing runtime folders (Godot .NET), not downloading the uploaded archive to test, a renamed file breaking a GMTK entry, and late fixes refused because uploads close at deadline. Checklist: export, zip entire output folder, extract to a new location, launch from there — [itch.io jam threads summary](https://itch.io/jam/tgcxcoreblazer/topic/5015973/submitted-wrong-files) (search summary of several threads)
- GMTK 2025 post-mortem: developed almost entirely in the editor, tested web export only at the end, it broke; lesson "Test your target platform early and often"; final boss never finished, cut scope early; even with a broken build players gave feedback on intent — [GMTK 2025 post-mortem, itch.io devlog](https://itch.io/devlog/1003353/gmtk-game-jam-2025-post-mortem-when-everything-breaks-and-how-to-fix-it.amp)
- Defold: do an early build around halfway; use the latest engine version; after submission you cannot upload changes until voting ends — [Defold](https://defold.com/2022/07/22/Big-list-of-game-jam-advice/)
- Kenney: give files proper names (generic names make players wary of malware); put instructions in the game or a text file because downloaders do not see the description; link the game to the jam; select platform(s) — [Kenney: improving the presentation of jam games](https://kenney.nl/learn/improving-the-presentation-of-jam-games)

### Inferences
- Final-12-hours plan for this project (cost: mostly waiting on package time): (1) freeze features at the stated freeze; (2) one Shipping package; (3) copy the zip to a clean folder on another drive, ideally another user account or machine without Unreal/VC redistributable installed (a missing VC++ runtime is the classic UE prerequisite failure; UE normally bundles an installer, check it is in the package, estimate); (4) play the first 3 minutes and the ending with `-nosound` off at least once; (5) upload to itch as Draft and download it back to test the exact file; (6) submit with 2+ hours spare. This aligns with the project's own rules; the new item is "download it back from itch".
- Include a README.txt in the zip with controls, requirements, and "first launch may stutter while shaders compile" if true.

### Gaps
- No UE-specific zip failure statistics found. Epic-specific disqualification cases not found; the rules PDF should be the source.

## 5. Theme interpretation: "Director's Cut"

### Takeaway
No source on how past winners read "Director's Cut" (new theme). Evidence on themes in general: avoid the most common reading, make the theme a mechanic not only a story, and state it clearly at submission.

### Cited Findings
- Defold: "Stray away from the common interpretations of a theme"; a first or common idea is fine if executed well; use a thesaurus to explore the words — [Defold](https://defold.com/2022/07/22/Big-list-of-game-jam-advice/)
- 2025 rules required teams to name their theme at submission — [2025 itch page](https://itch.io/jam/2025-epic-megajam). 2026's form asks for tools; whether it asks for a theme statement is not confirmed.
- Kenney: mention the jam theme in the description for visitors who do not know the jam — [Kenney](https://kenney.nl/learn/improving-the-presentation-of-jam-games)

### Inferences (labelled estimates)
- Obvious readings of "Director's Cut": a game about film-making, camera angles, a rewind/edit tool, a movie set. The project's reading (the court's edit versus the whole uncut night; the player cuts a bullet; end card about the making) is a strong, less common double reading: edit as story and "cut" as action verb.
- To make a judge see it within one minute: the video's first lines or card should show the two cuts (court footage versus the player's uncut night) and a literal "cut" action. A one-line theme sentence in the description's first paragraph and on the end card.
- Cost: text only, minutes.

### Gaps
- No list of 2026 entries' theme readings; no judge statement on theme scoring.

## 6. The trailer (30-60 s)

### Takeaway
Hook in 0-5 s with the most striking play, core action, escalation, title and call to action last; no logos or setup; works on mute; text cards of five words or fewer.

### Cited Findings
- Structure: hook 0-5 s (most striking gameplay; no logos, text or setup), core loop 5-25 s, escalation 25-45 s with faster cuts, title and info final 5-10 s. "Tell, Show, Repeat" with a short card then play. Capture 1920x1080, 60 fps, H.264 mp4, 5,000+ kbps, AAC stereo 44.1/48 kHz, 16:9; record three to five times the footage needed; hide debug UI. Text cards five words or fewer, under three seconds each, avoid white text on black; cut on musical beats; design for mute; keep gameplay HUD visible in gameplay trailers but hide debug overlays — [Presskit.gg guide to trailers and screenshots](https://presskit.gg/field-guides/game-trailers-screenshots-guide) (a marketing guide for Steam; treat timings as a template, not a rule)
- Kenney on jam videos: "no intro, no developer logos, no quirky text - just gameplay from the very first second" — [Kenney](https://kenney.nl/learn/improving-the-presentation-of-jam-games)
- Several marketing blogs agree on a roughly five-second attention window; it is a rule of thumb, not measured data — [search results incl. Ninichi Music](https://ninichimusic.com/blog/how-to-create-an-engaging-game-trailer-tips-for-indie-developers)
- The jam page itself: show gameplay early — [itch.io jam page](https://itch.io/jam/2026-epic-ai-megajam)

### Inferences
- Suggested cut for this entry (estimate): 0-5 s the bullet cut in slow motion or the knife parry (peak action); 5-15 s court footage cut against the uncut night (the theme, with two short cards: "The court's cut." / "The director's cut."); 15-40 s fast alternating knife duel, gun duel, black-and-white brawl, fire; 40-50 s the title and "Made in four days. One human. Many AI agents."; no more than 60 s. Under 60 s total, because the form says 30-60.
- Capture from the packaged build at 1080p or 4K downscaled, 60 fps, no console, HUD in. Judges also use the video to decide whether to download.
- Cost: about two to three hours (estimate) incl. capture, editing, upload to YouTube unlisted (embeddable on itch).

### Gaps
- No pro trailer-editor source specific to jam entries beyond the above; no bitrate rule from itch or Epic.

## 7. The itch.io page

### Takeaway
Cover must read at thumbnail size; screenshots varied, not menus; description says how to play and the theme; put instructions in the build too; select platform; link to the jam.

### Cited Findings
- Cover/thumbnail: show what the game is about, bright, stand out among many; a missing cover hurts visibility badly; animated GIF covers can attract attention; screenshots varied (not several of one level or the title screen, no menus); include one exciting moment but prioritise the core idea; description explains how to play, notes critical bugs, credits roles, mentions the theme — [Kenney](https://kenney.nl/learn/improving-the-presentation-of-jam-games)
- Presskit guide: 6-8 screenshots, 1920x1080 JPG/PNG, order core gameplay, different environment, unique mechanic, dramatic moment; GIFs of 2-4 s in the description; test screenshots on someone who has not seen the game — [Presskit.gg](https://presskit.gg/field-guides/game-trailers-screenshots-guide)
- A guide gives itch banner width 960 px with about 300 px height recommended — search snippet of a marketing blog (unverified against itch docs; itch's docs returned 404)
- The project's draft says the cover 630x500 minimum (itch shows 315x250) — [Handoff/ITCH_PAGE.md](D:/code/UnrealGameJam/Handoff/ITCH_PAGE.md) (not checked against itch's current docs: a gap)

### Inferences
- The draft page is sound: tagline, controls, content note, AI disclosure ticked, dev log link. Suggested additions (minutes each): (1) a first line stating the theme reading in plain words; (2) "Length: about X minutes, one sitting" with the real measured length; (3) system requirements with the minimum GPU (the 2025 forum thread raised the GPU-exclusion question, so state tested hardware, e.g. RTX 4060 laptop); (4) known issues list; (5) a 4 s GIF of the bullet cut near the top; (6) credits for AI tools as a short list (also required by the form).
- Draft tags: "game-jam" should be set via the jam link anyway; use the exact engine and "ai-assisted" if the platform offers it (itch has an AI disclosure field, which the draft already uses).

### Gaps
- itch docs on page layout not retrievable; image dimensions unverified.

## 8. The development log (Glass Box) and AI honesty

### Takeaway
The Glass Box prize has no published format. Make it fast to read, concrete, and honest, with numbers, failures, who did what and costs. AI use will meet hostility from part of the itch community, so disclosure must be early, specific and unapologetic about what the human did.

### Cited Findings
- Epic gives no format, length or content requirements for the dev log, and says keep notes as you go — [ProjProd](https://www.projprod.com/post/epic-ai-megajam-2026), [jam page](https://itch.io/jam/2026-epic-ai-megajam)
- Community reaction to AI in jams on itch forums: some jams ban it and disqualify, others allow with disclosure; many commenters are hostile ("would rather see human-made programmer art"); accusations without evidence occur; disclosure asked "how and where, and how clearly"; a single-prompt output as the whole game is called slop; some prefer tagging over bans — [itch.io forum posts](https://itch.io/post/17085774) and neighbouring threads (search summary; vocal minority, not a survey)
- A judge's polish note: very polished games may be suspected of pre-jam work — search summary; the project handles this by pre-jam declarations

### Inferences
- This jam explicitly welcomes AI (agents unlimited), so the hostile audience is mostly outside the judging panel; judging risk is low, public-reaction risk is moderate after release. Put the AI disclosure in the first screen of the page and dev log, as the draft does.
- Dev log shape that reads fast (estimate from the above, no source on what wins Glass Box): top block of numbers (days, agents, commits, generations, dollars, credits by tool); a one-screen timeline by day; a "who did what" table (human decisions versus agent work); three failures with pictures (e.g. the placeholder-quality day, the lane collision); the prompts or briefs that worked; a sourced-assets and licences table; honest limits ("built, not played" where true). The project's rule "honest history" already fits.
- Link must work for judges without login (a public page or repository file rendered as HTML); test it in a private window.

### Gaps
- No past Glass Box winner exists (new category in 2026); no judge guidance on what they weigh. Prior-year Epic categories did not include a dev log award in the lists found.

## 9. AI-assisted game development in 2026: multiple agents on one game

### Takeaway
I found no reliable public write-ups of multi-agent jam builds in the searches I ran. The project's own board, lanes and one-driver rule is the evidence available; nothing external to compare it to.

### Cited Findings
- Epic encourages MCP and AI agents, unlimited number, suggesting uses (3D generation, coding agents, concept art, textures, audio, LLM characters) — [ProjProd](https://www.projprod.com/post/epic-ai-megajam-2026), [jam page](https://itch.io/jam/2026-epic-ai-megajam)
- The jam page says to set up agents and MCP before the jam since setup on day one costs build time — [jam page](https://itch.io/jam/2026-epic-ai-megajam)

### Inferences
- Because few comparable accounts exist, a candid account of the lane/driver model, the board, failures (two sessions in one editor, the Nov 13 widening, usage running out) is itself novel material for Glass Box. 

### Gaps
- Public post-mortems by other teams running several coding agents: not found; this jam's entries are not yet judged and dev logs not published.

## 10. Rules pitfalls

### Takeaway
Late upload, wrong packaging, size over 1 GB, third-party or non-declared content, mismatched names. All within the project's STOP list; the new items are the dev-build recommendation and the timing.

### Cited Findings
- Deadline Nov 15 8:59 PM EST; late is out; unpackaged projects prohibited; third-party assets allowed with licence and listed; pre-Nov-12 work must be declared; one engine per team; zip name TeamName_GameName; under 1 GB — [jam page](https://itch.io/jam/2026-epic-ai-megajam)
- 2025: all art assets needed a non-default material, and the page extended its deadline in an update, with the original text conflicting; the update governed — [2025 itch page](https://itch.io/jam/2025-epic-megajam)
- Epic updated the 2025 deadline after the page text said otherwise; a forum user complained of poor communication about dates — [forum thread](https://forums.unrealengine.com/t/2025-epic-megajam-mega-stack-o-jam-update/2689696)
- Once the jam closes no changes upload until voting ends (Defold, engine-neutral; itch behaviour varies by jam) — [Defold](https://defold.com/2022/07/22/Big-list-of-game-jam-advice/)

### Inferences
- Check the jam page and the Official Rules once more today for any update (the 2025 deadline moved); the project already plans submission three hours early. Material rule: confirm no mesh uses DefaultMaterial in case the 2026 rules kept it (unverified for 2026; cheap to check in the editor).
- Epic's "Hyper3D pool for Rodin users" and partner prizes require tools listed in the form; list every generator (fal, Rodin, Tripo, Meshy etc.) as used.

### Gaps
- The 2026 Official Rules PDF was not read; any 2026-specific additional rule there is unverified.

## 11. Player psychology: first impressions, peak-end, endings

### Takeaway
Remembered experience is dominated by the peak and the end; protect the ending from filler, make the last beat the strongest feeling, end while desire is high.

### Cited Findings
- CHI 2016 (Gutwin et al.) manipulated peak-end ordering of difficulty in otherwise identical games and found player experience influenced by it — [Engaging Players in Games, CHI 2016](https://www.cs.mcgill.ca/~jeromew/data/COMP766/CHI2016/p5608-gutwin.pdf) (study described via search summary; details not read in full)
- Practitioner advice: don't follow a peak with lacklustre play; if the high point is two turns before the end the game is two turns too long; end while desire is still climbing; use the rule as heuristic not law; poor baseline quality still damages trust — summary of [League of Game Makers](https://leagueofgamemakers.com/fun-density-and-colonoscopies) and other blogs (secondary)
- A Leiden study found a closed negative ending raised stimulation in an exhibit (non-game, counterintuitive; unverified) — [Leiden](https://scholarlypublications.universiteitleiden.nl/access/item%3A4297299/view)

### Inferences
- For this game: the fire sequence into the court's plea is the peak; put the end card immediately after, short (under 20 s), with a "thanks for playing" line and a visible key to replay or quit cleanly (an exit that works in Shipping with no console). A judge who sees a crash or hang on the end card gets the last impression of failure; test quit and the end card in the package.
- Replay hook: a final card line that points to what was cut (e.g. a one-line unlock or alternative plea) is optional; only if free (estimate: under an hour).

### Gaps
- No jam-specific evidence on endings and scores; the link between endings and judge scores is inferred.


# Pass 2

(Second pass, Nov 15, 2026. The first pass above is kept as written, with one correction: section 12 below replaces the first pass's remark in section 1 about the "development build is recommended" line.)

## 12. Settled point: build configuration, packaging and every rule that can disqualify (jam page and Official Rules PDF, both read in full)

### Takeaway
The jam page and the Official Rules PDF do NOT conflict with the project's "Windows Shipping" plan. The page says "We recommend a development build for all platforms." and, on the next line, "Shipping builds are also accepted for Windows, macOS, and Android." The 19-page rules PDF says nothing at all about Development or Shipping. The hard build rules are: packaged, playable on Windows 10/11, under 1 GB, zip named TeamName_GameName, submitted through itch.io before 8:59 PM ET on Nov 15. Keep Shipping.

### Cited Findings (quotations word for word from the cited text)
- How the PDF was read: the Box link redirects to epicgames.ent.box.com and renders as page images, so WebFetch returned only "Box". I opened it in the browser pane, fetched the file bytes through Box's shared-download URL and extracted all 19 pages with pdf.js. File title "2026_Epic_AI_MegaJam_Official_Rules_EN.pdf". Change log: original Oct 22, 2026; Oct 26 (restricted jurisdictions, Brazil cash prizes, contractors and influencers); Nov 5 (Italy); last updated Nov 12, 2026 (on-site giveaway, Section 25 and Appendix A). The second Box link printed in the PDF (svkmfifwv7336vyq1h0y7eucdr9d6ooc) resolved to the same file, so no newer version was posted at fetch time — [Official Rules PDF](https://epicgames.box.com/s/a7xcgl07fqoieeb99sjtd3juhj4agc4z), [second link](https://epicgames.box.com/s/svkmfifwv7336vyq1h0y7eucdr9d6ooc)
- Jam page, build and packaging: "We recommend a development build for all platforms." / "Shipping builds are also accepted for Windows, macOS, and Android." / "iOS builds must be development builds." / "Desktop or mobile: Windows 10 or 11, macOS, Android, or iOS." / "Desktop and mobile: keep it under 1 GB." / "For bigger builds, use butler or Blendo Itch Uploader." / "Name your .zip TeamName_GameName." / "Upload it to your own itch.io account, then submit to this jam." / "Web (experimental): Package for Web with the Unreal Engine 5.9 MegaJam Preview using a Shipping build." — [jam page](https://itch.io/jam/2026-epic-ai-megajam)
- Jam page, submission contents: "Include: Team name, plus each member's name and the email address linked to their Epic Games account", "Game name", "Gameplay video link (30–60 seconds)", "Dev log link (optional, but required for the Glass Box modifier)", "Tools you used (optional, but needed for partner prizes such as Hyper3D's cash pool)". Video: "Make your video count." / "Show gameplay in the first five seconds." Rodin: "Be sure to list Rodin in the "Tools you used" field when you submit." — same page
- Jam page, deadlines: "Jam starts Nov 12, 12:00 AM EST." / "Submission deadline Nov 15, 5:59 PM PST / 8:59 PM EST." / "Late submissions will be disqualified." / "Don't submit unpackaged Unreal Engine projects." / "Do a test build on day two so the last day isn't a surprise." / "Winners announced By January 29, 2027". The header's "2026-11-16 01:59:00" is the same instant in UTC, so there is no conflict — same page
- PDF s.4: "The Contest begins at 12:00 AM Eastern Time ("ET") on November 12, 2026, and ends at 8:59 PM ET on November 15, 2026" — Official Rules
- PDF s.1(b): UE Submissions "must be packaged for Windows and playable on Windows 10 or 11, macOS, Android, or iOS" (ambiguous wording; a Windows package playable on Windows 10/11 satisfies it) — Official Rules
- PDF s.7(c): "Submissions must be accompanied by a Video of the gameplay. Resolution of the Video must match 1920x1080 or higher;" and s.1(e): "a video short (between 30-60 seconds) demonstrating recorded gameplay of the Submission" — Official Rules
- PDF s.7(b), (f), (g): "directly accessible by Sponsor"; "Submissions should not require any additional software to run."; "Submissions must demonstrate use of the Contest Theme." — Official Rules
- PDF s.7(h): "Entrants may prepare AI tools, agent configurations, Model Context Protocol ("MCP") settings, prompt libraries, and scripts before the Contest Period. Sponsor may ask Entrants to provide these materials, or their version control history, to verify compliance. All other game content, including gameplay, levels, and art assets (other than noted sourced assets), must be created during the Contest Period." — Official Rules
- PDF s.7(i): "All Submission content (including in-game text, audio and the Video) and all entry information must be in English" — Official Rules
- AI: s.7(a) AI tools are allowed; s.15(a) "A Submission may include AI-generated content."; s.15(c) "Content the Entrants generate with AI tools is not considered a sourced asset." — Official Rules
- PDF s.9: criteria Ambition and Innovation, Use of Contest Theme, Fun Factor, Gameplay, Visuals, Level Design, Audio, up to 5 points each. "Ambition and Innovation will be scored on the Submission itself. The extent of AI use disclosed in a Submission will be considered for context only and will not, on its own, increase or decrease a Submission's score." Tie rule: "the tying Submissions will be re-scored with double weight given to Fun Factor." — Official Rules s.9
- PDF s.10: Glass Box: "For the best dev log documenting how the Entrant created their Submission. To be eligible, the dev log must be submitted together with the Submission during the Contest Period." Solo Driver: "For the best game created by a solo developer." Render Royalty: "For the game with the best overall visuals, photoreal or stylized." s.13: "Limit one (1) main category prize and one (1) Modifier Prize per Submission." — Official Rules
- PDF s.17: "each Submission must be submitted by an Entrant (on behalf of the team) and not by an AI agent or other automated means." — Official Rules
- PDF s.15(d): "Submissions may not feature any trademarks (including logos), except ... the Unreal Engine logo" — Official Rules
- Epic's news post (Oct 22, 2026): "Team with up to four other humans and unlimited agents"; "Each submission can win one main category and one modifier category"; Digital Jungle in San Francisco with "teams from Anthropic, Google, Meshy, OpenAI, SpaceXSI, and more"; daily livestreams at 11 AM PST / 2 PM EST during the jam "for tips, progress updates, and a look at what developers are building" — [Epic news post](https://www.unrealengine.com/news/2026-epic-ai-megajam) (read in the browser pane)

### Every rule that can disqualify or void an entry (PDF section)
1. Late submission (page; s.4: contest ends 8:59 PM ET Nov 15).
2. Unpackaged project; must be packaged and playable on Windows 10/11 (s.1(b); page).
3. More than one submission per team, duplicate submissions, multiple accounts or identities (s.2); entering with both UE and UEFN (page).
4. Team of 1 to 5 humans (s.1(a)); aged 18 or over, active valid Epic account, resident of an Eligible Jurisdiction, no Cabined Accounts, not Epic or partner staff or their immediate family (s.5).
5. Submission made by an AI agent or automation instead of a human (s.17).
6. Missing team owner, full names and emails of all entrants, inaccurate contact data (s.1(c),(e)); missing or wrong Video: 30 to 60 s, 1920x1080 or higher (s.1(e), s.7(c)). Winners have 72 hours to answer notice or an alternate is chosen (s.14).
7. A tutorial extension, or no custom gameplay beyond starter templates (s.7(d),(e)).
8. Theme not demonstrated (s.7(g)).
9. Pre-jam content other than prepared AI tools, agent configs, MCP settings, prompt libraries and scripts (s.7(h)); sourced assets not noted on submission (s.1(d), s.15(c)).
10. Trademarks or logos other than the Unreal Engine logo; infringing material; Epic may disqualify when copyright infringement "may" exist (s.8, s.15(a),(d),(g)).
11. Content: indecent, obscene, hateful; nudity, animal cruelty, illegal activity or substance; not Teen-appropriate (ESRB Teen or equivalent); disparaging Epic or any person or product; not "consistent with the image and values of Sponsor" (s.8).
12. Not English: in-game text, audio, video, entry information (s.7(i)).
13. Requiring additional software (s.7(f), worded "should not"); not "directly accessible by Sponsor" (s.7(b)).
14. Cheating, hacking, deception, tampering (s.17); Epic may remove any submission at its sole discretion (s.6) and its decisions are final (s.3, s.8). Pre-screening for compliance happens before judging (s.9).
15. Not a disqualifier, but accepted by entering: a perpetual licence for Epic to publicise the contest with the entry, add its logo and choose the thumbnail (s.2, s.15(b)).

### Inferences
- No conflict with the project's rules summary (CLAUDE.md STOP rule 8, "Windows Shipping"). A Development build is "recommended", a Shipping build is "accepted" for Windows. Keep Shipping; the project has already measured that the preview engine's Shipping package failed twice where the editor was fine, so the clean-folder test is the safeguard that matters. Nothing needs submitting twice.
- "Ties broken by Fun" in the project notes is right and exact: a tie is re-scored with double weight on Fun Factor.
- Glass Box eligibility is stricter than assumed: the dev log must be submitted together with the entry, so the public link must work before submit. Test it in a private browser window (5 min).
- s.7(h) is a real audit risk: Epic may ask for version-control history and agent configs. The project's pre-jam declarations and unrewritten git history are the right defence.
- "The extent of AI use disclosed ... will not, on its own, increase or decrease a Submission's score" means heavy AI disclosure is score-neutral on the main criteria; Ambition is "scored on the Submission itself", so the game must carry the ambition and the process story earns Glass Box.
- CLAUDE.md's "no brand names on screen at all" is stricter than the rules (which bar trademarks and logos) but safe.

### Gaps
- "Directly accessible by Sponsor" is not defined further.
- The jam page was read through a summarising fetch; quotes are the fetch's extraction.

## 13. Past MegaJam winners in depth, 2015 to 2025 (second pass; supersedes section 2 where they differ)

### Takeaway
Epic's announcement posts are lists, not reviews. The richest primary source is the 2025 results livestream (transcript read in full), where the two hosts and a guest describe each winner. The winners they praise share traits: a simple, instantly readable concept executed with strong lighting or style, smooth animation, a minimalist HUD, a clear hook, and (for solo and small-team winners) visible personality. Jam length was 7 to 8 days in every year found; 2026's four days is half that. No winning description mentions a long cutscene, a long intro or a heavy narrative.

### Cited Findings: year by year
- 2015 (Oct; about 450 developers, 170+ games in a week). Awards were themed, not ranked: Addiction Award (Midnight Mall Race), Philosophy Award (Omnitron), Eye Candy Award (Guardians) — [Epic 2015 results](https://www.unrealengine.com/blog/epic-megajam-winners-announced) (read in the browser pane)
- 2017 (theme "However vast the darkness, we must supply our own light"; 279 submissions, 700+ developers; seven days). Overall: ASSIMILATION (Team Spectrum), Filament (Beard Envy), Light Bearers (AnnieNation). Specials: Something Something Reality: Ray the Robot; Best Cinematic: CaveBoy; Army of One: Bureau of Happiness. Epic: "our judges were tasked with selecting three overall winners and three special category winners"; "we had a blast playing through all of the submissions"; many teams "documented their ongoing development via Twitter" — [Epic 2017 results](https://www.unrealengine.com/blog/the-2017-epic-megajam-results-are-in)
- 2018 (theme "Reality Is Often Inaccurate"; Nov 8 to 15). Finalists per search summary: The Doctor (MrRamm), LIEbrary (MrTapa), Autosave (SOWON); specials: BeeVR Buddies, Katuta, Army of One by Reality Shift — [Epic 2018 results post](https://www.unrealengine.com/en-US/blog/the-2018-epic-megajam-results-are-in) (search summary only; page not read)
- 2019: 1st Planted (Pixel Collective), 2nd Cosmic Catastrophe (Fireline, also Space Cats modifier), 3rd Careful Descent (Snake Rake); no descriptions published — [80.lv 2019 winners](https://80.lv/articles/the-winners-of-the-2019-epic-megajam)
- 2020 (Dec 4 to 11; 335 entries). 1st Forfax's Castle (Wispy Bois), 2nd Eons Unfolding (Sartial), 3rd The Rude, the Mad, & the Ugly (Five Fancy Mustachios). Tiny Award: A long time; XR: Babel Builder; Genre Bash: Reklaim; Procedural Magicians and Army of One: Marsh's Journey (PolyHavoc, solo). Criteria that year were only four: theme, fun, visuals, audio. A forum participant criticised the Genre Bash and Army of One winners as unfinished or short and off-theme ("a short, primitive platformer") and called the 2nd place "good idea but poor implementation" — [2020 itch page](https://itch.io/jam/2020-epic-megajam), [Inside Unreal 2020 results thread](https://forums.unrealengine.com/t/inside-unreal-2020-epic-megajam-results/156776) (a single participant's opinion)
- 2021 (theme "Running Out of Space"; 504 submissions, 3,000+ participants; seven days). 1st BotiBoi (Purple Team; also Nvisionary Environments), 2nd Seekers (Microwasp; also KitBasher and Tiny Award), 3rd The Rat Way Home (Flying Bear). Army of One: Container City (Perfoon); Conductor: Timbre; Puppeteer: RECLAYM THE KINGDOM. Epic: "an ambiguous theme ... all had a different take on what space actually means" (land management, shrinking rooms, cats) — [Epic 2021 results](https://www.unrealengine.com/blog/presenting-the-winners-of-the-2021-epic-megajam) (browser pane). The 2021 winner was a five-person team with a "simple arcade platformer in which you control a piece of software that collects files before the system crashes" that later became a commercial game — [Pad and Pixel on the winner](https://padandpixel.com/?p=5150) (secondhand; Epic's own interview returned 403)
- 2022 (theme "As Above, So Below"; 525+ submissions, 3,350+ participants; "create a game in just seven days"). 1st Fregward: Spirit Warden (Catfrog; also Tiny But Mighty), 2nd Beyond Outbreak, 3rd Backstage Shenanigans (also Make Us Go WOW Stylized). Student 1st Jump Down, Fall Up. Army of One: The ResT (Tashkas); Photoreal: Little Red Heart; Audio Experience: Below Decks; Procedural Magicians: Untethered!. Epic's first "sizzle reel" of seventeen finalists across nineteen categories — [Epic 2022 results](https://www.unrealengine.com/blog/presenting-the-winners-of-the-2022-epic-megajam) (browser pane)
- 2023 (Sept 14 to 21; 461 to 463 entries). UE 1st Rolling Back, 2nd Neo-Siege, 3rd The Lost Slipper; Student 1st Solaris (also Audio Experience); Army of One Lamp Lighter; Photoreal Format Wars; Stylized Railroad Roony; Character Animation Fat Elvis. Hosts of the results stream were Epic community managers (Skye Russell, Tina Wisdom) and a technical coordinator (Dan Hutnik); criteria that year: theme, fun, visuals, audio, gameplay — [Unreal Source list](https://unrealsource.com/d/2023-epic-megajam-winners/), [2023 itch page](https://itch.io/jam/2023-epic-megajam), [Inside Unreal 2023 announcement thread](https://forums.unrealengine.com/t/inside-unreal-epic-megajam-2023-winners-announcement/1433848)
- 2024: I found no evidence a 2024 MegaJam ran; one forum commenter speculates layoffs prevented it (speculation) — search results, no primary source.
- 2025 (10th anniversary; theme "Here we go again"; 550+ entries across UE and UEFN; judging by "industry specialists"; results March 12, 2026 on Inside Unreal) — transcript of [Epic MegaJam 2025 Winners Announcement, YouTube](https://www.youtube.com/watch?v=SsR4mzX9-4o), extracted in the browser pane. What the hosts said of each winner (paraphrased unless in quotation marks):
  - UE 1st These Four Walls (Team TFW, a team of four; also Conductor/audio): "It was quite a long game as well. I was impressed by the amount of content they put" (the guest said they had not finished it); characters swap backwards and forwards, a 2D side-scroller using the Z axis, "a bit of a brain twister"; "a beautiful showcase of simple design with depth, not only in terms of the game design itself, but the artistic design as well."
  - UE 2nd Phantom's Manor (Smooth Dragons, team of five; also Puppeteer): moody warm lighting, "very smooth, clean" animation, even "going in and out of the TV".
  - UE 3rd Renaissance (solo): playing with silhouettes, "letting that say everything you need to know about these characters", a switch from silhouette focus to gameplay that "very clearly says where you should go".
  - Solo (Army of One) Memory Gate: "a little sphere guy with some feet, but he's got so much personality ... that little hobble"; "solo games always impress me".
  - Student 1st Die Another Day (team of five; also best voice acting): "I love a well-lit game"; praised the "minimalist HUD ... It stays out of the way. It conveys the information it needs to and it does nothing more than that", with an animated ammo counter.
  - Photoreal Crashowary (a father and son, 1.5 people): cinematics, hyperreal look with a playful game, vegetation made procedurally in Houdini.
  - Dark Space (team of two): "Cinematics are something you rarely see in a game jam entry just cuz they take so much time"; "the feel, the atmosphere of the game, the vibe".
  - RTX winners (three, all solo): LUNN (monochrome look so RTX lighting "really shine[s] because it's not cluttered"); BioLume (dark atmosphere with bright elements, many light sources, "the character having a little bit of a glow"); Glitch in the Labyrinth (surrealist, dynamic lighting turned on and off).
  - Kronos (team of two) won three specials (photogrammetry, Digital Brush, mobile) and was praised for mixing 2D sprites with 3D lighting. Tiny But Mighty and Edge of Reality winners were under 150 MB.
  - Hosts' repeated reasoning: "Simple can be good. When you only have a week to make a game, keeping it simple is often the smartest thing"; "the week is an illusion ... It kind of catches a lot of people out."
  - Judging: "We bring in industry specialists to evaluate entries through the judging panel"; "it is remarkably time-consuming to play 550 games ... we want to make sure we're playing through everything ... more than just a brief look"; in 2026 Epic will focus "on streamlining the judging process for quicker turnarounds". The guest, a long-time jammer, said they had played "only about 30" (under 10%) and is not a judge.

### Patterns across years (inferences from the cited lists)
- Duration: all found jams ran 7 to 8 days; 2026 runs four days (Nov 12 to 15). Winners from 7-day jams had 4 to 5-person teams or strong solos. No winner profile exists for a four-day jam, so "scope small" is not optional.
- Team size among main winners: mostly teams of 3 to 5 (BotiBoi 5, These Four Walls 4, Phantom's Manor 5, Die Another Day 5, Get Dead 3). Solo or duos win in modifiers and in the middle of the podium (Renaissance solo 3rd; UEFN 2nd and 3rd were solos). A solo entry beating teams for a main prize is rare in the lists; Solo Driver is the realistic solo prize.
- Genre: platformers and puzzle-platformers dominate (BotiBoi, These Four Walls, Marsh's Journey, Kronos, Memory Gate); lighting-led stylised games dominate visuals. No third-person action game with a long cinematic structure appears among the winners I could confirm. This is an ambition advantage (differentiation) and a risk (hard to finish and judge).
- Stacking: the same game takes main and special prizes (Fregward: 1st and Tiny; BotiBoi: 1st and Nvisionary; Seekers: 2nd, KitBasher, Tiny; These Four Walls: 1st and Conductor; Solaris: student 1st and Audio; Phantom's Manor: 2nd and Puppeteer; Kronos: three). Audio and visuals specials go to the strongest games.
- Special-category winners: all have one clear signature (a constraint met, a style, a lighting idea). Visual and RTX winners were praised for restraint (monochrome, few elements, readable silhouettes), not density.
- Theme: Epic highlights games where the theme reading is clear and varied; several winners reused older themes (allowed in 2025), which does not apply in 2026 (single theme; Rule 7(g) "must demonstrate use of the Contest Theme").
- Praise vocabulary to design for: readable concept, personality, atmosphere, lighting, clean animation, minimal HUD, cinematics in a jam are "rare", content depth.

### What entries that looked ambitious but lost got wrong
- No Epic statement exists. Closest evidence: a 2020 participant faulted winners as unfinished (balance untested, second level unfinished, a "primitive" platformer off-theme) — so judging is not purely about polish, but unfinished play was noticed by the audience; and the 2025 hosts' repeated "keep it simple". An inference: complexity that overwhelms "not only yourself as a developer, but the player too" (host quote, 2025 stream) is the stated failure mode.

### Gaps
- 2018 and 2019 winner descriptions, 2023 and 2022 reviews, and streamer first-two-minute reactions to MegaJam entries: not found. Winners' own itch pages could not be located by search (the search tool did not index them). Epic's interview with a 2021 winner returned 403.

## 14. How judges decide: evidence from Epic's streams and forums (second pass)

### Takeaway
Epic has said in 2026 and 2025 that judging is by "industry specialists" playing every entry through ("more than just a brief look"), that results are slow with 500+ entries, and that scores are not published per entry. There is no public statement of minutes per game, but the hosts' praise tells us what impresses at first sight: look, lighting, personality, readable concept.

### Cited Findings
- From the 2025 results stream: "We bring in industry specialists to evaluate entries through the judging panel"; they are "trying to ... make sure we have timelines that work for everybody"; "it is remarkably time-consuming to play 550 games ... we're playing through everything and really seeing what it is and playing it and enjoying it ... more than just like kind of a brief look" — [YouTube transcript](https://www.youtube.com/watch?v=SsR4mzX9-4o)
- A host on the guest's role: "which is why I'm not allowed to judge these things" (the guest was a fan of the jams, not a judge) — same
- Epic's forum update on 2025: "multiple industry specialists on our panel"; no scoring method; some entrants "didn't even receive scores based on the judging criteria"; Epic "committed to streamlining the judging process for a quicker turnaround in 2026" — [Epic forum thread](https://forums.unrealengine.com/t/2025-epic-megajam-mega-stack-o-jam-update/2689696)
- 2026 rules s.9: all submissions are "pre-screened to ensure compliance"; the panel then scores seven criteria; "The extent of AI use disclosed ... will be considered for context only" — [Official Rules](https://epicgames.box.com/s/a7xcgl07fqoieeb99sjtd3juhj4agc4z)

### Inferences
- A pre-screen exists before judging: an entry that does not start, is not English, or lacks the video or sourced list can be removed there. The first action of a screener is likely: open the page, watch the video, start the build. Treat video plus first launch as the gate.
- The hosts praise things visible in seconds (look, lighting, character, UI clarity). Depth of systems is praised only after "I didn't finish it" (These Four Walls). So both matter, but the first 60 seconds carry the impression.
- Reddit and Discord threads on how MegaJam judging went were not found in this pass (searched through the general web tool; not indexed).

### Gaps
- Minutes per entry, judge names and scoring sheets: unpublished. Streamers' first-two-minute commentary on entries: not found.


## 15. Special prizes: Solo Driver, Render Royalty, RTX Award, OpenAI Awards, Glass Box (jam page, read in full for these)

### Takeaway
Three findings change the plan. (1) DLSS alone does not qualify for the RTX Award: the entry must use at least one of five named RTX features and describe it in the form. (2) The Render Royalty OpenAI Award ($2,500 in credits) goes to an Unreal Engine entry that "uses OpenAI models or products" during development, gameplay or both: if the project used Codex or any OpenAI model for the game, the form's OpenAI question must be answered. (3) Solo Driver and Glass Box carry partner prizes that the team may not have noticed.

### Cited Findings (quotations from the jam page)
- RTX Award (a sub-award of Render Royalty, Unreal Engine only): one GeForce RTX 5090 for "the highest-ranked eligible Render Royalty entry". The entry must use at least one of: "RTX Mega Geometry, RTX Direct Illumination, RTX Indirect Illumination (ReSTIR GI), RTX Path Tracing (ReSTIR PT), or LSS Hair." It "can also use DLSS 4.5 or NVIDIA ACE" (extras, not qualifiers). "Answer the NVIDIA questions when you submit." / "Check the NVIDIA features you used and describe how you used them, under 'NVIDIA RTX Award (optional).'" / "Epic's judges will determine qualification, with technical assistance from NVIDIA as needed." / "No GPU prize will be awarded if no entry qualifies." The NVIDIA RTX branch of Unreal Engine (NvRTX) is "one way to qualify". Export controls exclude a list of destinations — [jam page](https://itch.io/jam/2026-epic-ai-megajam)
- OpenAI Awards: Render Royalty OpenAI Award, $2,500 in API credits, for an Unreal Engine entry that "uses OpenAI models or products" during development, gameplay, or both; Best Overall UE OpenAI Award $5,000 in credits for "the best entry that makes strong use of OpenAI models or products". Form field: "OpenAI Awards (optional): which OpenAI models or products you used, and how." — same page
- Render Royalty (best visuals, photoreal or stylized, $2,500). Partner prizes listed: NetApp retro collection (physical, US only), PBRgen ($500), Rokoko Headcam and Smartgloves, fal ($1,000 in credits plus a one-on-one AMA) — same page
- Solo Driver ($2,500): "You must enter as a solo team." Partner prizes: Rokoko Headcam and Smartgloves, fal ($1,000 in credits plus an AMA), an Intel Panther Lake laptop — same page
- Glass Box ($2,500): partner prize an AMD ASUS ROG Ally handheld, one per team member; dev log link "required for the Glass Box modifier" — same page. Rules s.10: the dev log "must be submitted together with the Submission during the Contest Period" — [Official Rules](https://epicgames.box.com/s/a7xcgl07fqoieeb99sjtd3juhj4agc4z)
- Past RTX winners (2025, all solo): LUNN (monochrome look; hosts: it "allows the RTX to ... really shine because it's not cluttered with a lot of detail and noisy contrast"), BioLume (dark atmosphere, many coloured light sources, glowing character), Glitch in the Labyrinth (surrealist, dynamic lights switched on and off; hosts: "this kind of thing isn't impossible without RTX ... but it is extremely enhanced by ... real time ... global illumination"). 2025's RTX modifiers were three separate prizes — [2025 results stream](https://www.youtube.com/watch?v=SsR4mzX9-4o)
- Older NVIDIA contests (DXR Spotlight 2019 and 2020) required at least one of ray-traced reflections, AO, shadows or GI and scored originality, technical achievement, creativity and usability; the older MegaJam "Light It Up" modifier rewarded creatively lit environments with real-time ray tracing — search summary of [NVIDIA DXR Spotlight](https://developer.nvidia.com/dxr-spotlight) and an [NVIDIA forum post](https://forums.developer.nvidia.com/t/epic-megajam-august-25th-thru-september-1st/223993) (403 on direct fetch; not read in full)

### Inferences
- CLAUDE.md says "DLSS is in, with a fallback" for the RTX award. Per the page, DLSS 4.5 is an optional extra only; to be eligible the build must use at least one of Mega Geometry, RTX Direct Illumination, ReSTIR GI, ReSTIR PT or LSS Hair (those need the NvRTX branch, or the corresponding plugin for 5.9; I did not verify engine availability). If the project does not use any, the RTX Award is out of reach today; do not tick boxes it cannot defend (a false claim in a form that Epic and NVIDIA check is a credibility risk). Cost of checking: ten minutes in the editor and project settings.
- Render Royalty is judged on visuals as a whole, not on RTX. Past RTX winners won on lighting contrast and restraint. The project's cold court and warm night match that taste; the black-and-white hall brawl is a distinct, memorable look to feature.
- OpenAI Awards: if Codex (an OpenAI product) built models, code or anything, answering the form's OpenAI question costs a paragraph and puts the entry in a $2,500 credit pool for Render Royalty and a $5,000 pool for Best Overall. It does not conflict with any rule. State exactly what was used and how; do not exaggerate.
- Partner prizes (fal, Rokoko, Intel, AMD) attach to the prize category; the "Tools you used" field (Rodin, fal, Tripo, Meshy and others) is needed for the partner pools (Hyper3D pool for Rodin).
- A solo entry can win one main plus one modifier (Epic news post: "Each submission can win one main category and one modifier category"). Solo Driver and Glass Box are separate modifiers, but one team can win only one modifier ("one Modifier Prize per Submission"): Glass Box and Solo Driver and Render Royalty compete for the same single modifier slot. This means the dev log's value depends on whether the game would win another modifier first (inference from s.10 and s.13).

### Gaps
- NVIDIA's internal scoring for the RTX award: not published ("judges will determine qualification").
- Whether any of the five RTX features is practical in UE 5.9 MegaJam Preview without the NvRTX branch: not verified.

## 16. Post-mortems and judge-side lessons (read: 11 sources; the requested fifteen could not be reached)

### Takeaway
The post-mortems I could read agree on five things: over-scoping is the usual regret, platform-specific testing must happen early, the last hours go on integration and packaging problems, judges reward a clear, finished slice more than ambition, and very polished work attracts suspicion of pre-jam work (which matters because s.7(h) lets Epic audit). I could read 11 relevant sources, not fifteen: many pages returned 403 or were not indexed; the search tool also hit its budget once.

### Cited Findings
- Epic MegaJam 2025 solo UE post-mortem (Memory Leak): "hit a huge size issue" near submission, reduced the build under 1 GB by lowering Max Texture Size; zip was 774 MB; in the last three hours found the ship's outer walls see-through from the bridge and rushed to seal the shell; assets lacked a common scale and pivot; "Optimizing early would have avoided the size problem at submission" — [devlog](https://reaperxes.itch.io/memory-leak/devlog/1093231/what-ive-learned-during-this-jam)
- Epic MegaJam 2025 solo UE entry (EchoVale): music was "a major struggle"; after failed attempts the developer used licensed tracks; submitted a 1.1 GB Windows download (version 3, Oct 25); known issues listed on the page: settings menu not working, inconsistent targeting; page has no embedded video and no controls list; tagged "No generative AI was used" — [page](https://swarmsec.itch.io/echovale)
- Epic MegaJam 2025 entry (Crashed): only five days of work (Oct 20 to 24) because of another jam; swimming "doesn't properly work" in the first build; voice-over "needs its own dedicated day"; author planned a 14-day pre-jam window of placeholder assets and noted the DefaultMaterial and pre-jam declaration rules — [devlog](https://vitaliadev.itch.io/crashed/devlog)
- GMTK 2025 (Godot) post-mortem: developed in the editor, tested the web export only at the end, it broke; pathfinding and AI failed in the web build; the final boss was never finished; lesson "Test your target platform early and often" — [devlog](https://itch.io/devlog/1003353/gmtk-game-jam-2025-post-mortem-when-everything-breaks-and-how-to-fix-it.amp)
- GMTK 2026 team retrospective (13 people, 96 hours, top 40% in all categories): "Don't overscope"; the final day was a scramble to merge branches; asset handover (audio pipeline) unclear; work until 8 AM; sleep deprivation unhealthy; strengths were a cohesive VHS look and 3D title and game-over screens — [dev.to](https://dev.to/sabredorko/my-first-game-jam-experience-gmtk-2026-retrospective-chronophobia-3he2)
- Brackeys 2023.2 (930+ games): ranked 56th; 17th in Audio, 51st Graphics, 64th Game Design; "players often judge a game quickly, based on visuals or gut feeling"; polish "separates amateur work from expert work" (typo-free text, consistent UI, clear controls) — [devlog](https://itch.io/devlog/619463/memoriam-dev-diary-1-why-polishing-your-game-matters.amp)
- Judge posts on itch (GameDev.tv jam): "if you find a game that looks super polished, detailed and complete, then it probably wasn't built purely during" the jam; "Unpolished buggy games can still have really innovative concepts"; "I judge the game as it is, not what it could become with more work"; unplayable builds weigh heavily; "I will tend to give individual developers the benefit of the doubt" (one judge) while another says team size should not change scores; 1 star only for a missing criterion — [itch thread](https://itch.io/post/7908941), [itch post](https://itch.io/post/7908409/view-in-topic)
- Global Game Jam judging (Ernest Adams): judge programming, graphics, sound and gameplay on innovation, quality and completeness; judges differ (some weight completeness, some innovation) — [Game Developer](https://gamedeveloper.com/design/judging-a-global-game-jam)
- Rob Miles (62 entries in about five hours): rewarded games that start easily, clear instructions, narrative, a strong core mechanic; punished unrunnable builds and missing goals — [blog](https://www.robmiles.com/journal/2015/31/3/meatlyjudged)
- Defold advice list (Ian Campbell): early halfway build; a safe area to learn the mechanic; one or two polished levels beat a dozen broken ones — [Defold](https://defold.com/2022/07/22/Big-list-of-game-jam-advice/)
- Unreal Source 8 tips (Sept 2023): package and test a build on day one; upload to itch to confirm it runs; butler for builds above 1 GB (limit 30 GB, uploads only changed files); build around one core mechanic, add audio and UI before secondary mechanics; "All art assets ... must have a material other than DefaultMaterial" in past years — [Unreal Source](https://unrealsource.com/n/8-tips-for-surviving-the-epic-megajam/)
- Epic's own hosts (2025 stream): "the week is an illusion"; "Simple can be good"; most winners praised for atmosphere and one clear idea — [stream](https://www.youtube.com/watch?v=SsR4mzX9-4o)

### Inferences (last-day and presentation lessons for this entry)
- The last 12 hours, ranked by how often these sources fail people: (1) a package that does not run from a clean folder; (2) a size problem found at the end; the project's package must be measured before the last hour (limit 1 GB; the 2025 solo case needed texture reductions); (3) integration of late work; (4) a missing or broken video link or a dev log not live; (5) fatigue errors. 
- The dev log and page are subject to the "too polished to be real" suspicion: counter it with dated commits, git history and the pre-jam declaration (which s.7(h) already invites Epic to inspect).
- Judges hunt for what the video promised: the video must show only what is in the build.

### Gaps
- Only 11 post-mortems were readable; no Ludum Dare post-mortem and no Brackeys winner post-mortem were fetched; many MegaJam entry pages are not indexed by the search tool. No post-mortem from the 2026 jam exists yet (it is running).

## 17. Trailers: sources, specs and structure (second pass)

### Takeaway
Every trailer guide read agrees: the first five seconds are real gameplay at the most striking moment, readable with the sound off; then the core action, variety and escalation; then title and a call to action; text cards short; keep the HUD on. The 2026 rules add a hard spec the project must meet: video 30 to 60 seconds, 1920x1080 or higher.

### Cited Findings
- Valve's guidance as summarised: "We highly recommend that the first trailer you list on your store page is primarily gameplay"; the most common mistake is "wasting the first 5-10 seconds on branding"; Steam trailer specs: H.264 and AAC, 16:9, up to 1920x1080, 30 or 60 fps, 5,000 kbps or more, 44 or 48 kHz audio, stereo; no loudness target is given there — [Steam trailer guide, Playio](https://blog.playio.co/steam-trailer-wishlist-conversion)
- That guide's structure: 0 to 5 s most representative gameplay; 5 to 15 s genre, perspective and core loop; 15 to 60 s variety and one to three differentiators; final 10 to 15 s climactic moment, title and call to action, logo "2–3 seconds at most"; do not show any element more than three times; text on separate layers; avoid long credits — same page
- Another guide: hook in the first three to five seconds on the strongest moment; "show the one thing the player does most, clearly enough that a viewer could describe the game after one watch with the sound off"; one bigger moment near the end; cut to the music's hits by scrubbing, manually; record game audio separately so music can sit under it; add sound effects on impacts; keep the HUD on but hide debug text, counters and the cursor; capture at the export size and frame rate (for example 1920x1080 at 60 fps); the title card should be held "long enough to read twice" — [Woven guide](https://www.woven.video/guides/how-to-make-a-game-trailer)
- Another: hook (0 to 10 s), showcase (10 to 45 s), climax and call to action (45 to 60 s), about 60 seconds is the sweet spot; "Each trailer should serve one clear purpose"; mistakes: overly long text cards, too many cinematics and too little gameplay, no clear call to action, rough editing — [itch.io blog trailer guide](https://itch.io/blog/1030474/creating-a-trailer-that-sells-your-game-a-complete-guide-for-indie-and-aaa-developers.amp)
- Presskit guide: text cards five words or fewer, under three seconds, avoid white on black; export 1080p 60 fps H.264 at 5,000+ kbps; record three to five times the footage; design for mute — [Presskit.gg](https://presskit.gg/field-guides/game-trailers-screenshots-guide)
- YouTube upload settings: MP4 with the moov atom at the front, H.264 High Profile, progressive, 4:2:0, closed GOP; 1080p SDR bitrate 8 Mbps (24 to 30 fps) or 12 Mbps (48 to 60 fps); 4K 35 to 45 Mbps (24 to 30) or 53 to 68 Mbps (48 to 60); audio AAC-LC at 48 kHz stereo, 384 kbps; upload at the recorded frame rate — [YouTube Help, recommended upload encoding settings](https://support.google.com/youtube/answer/1722171)
- Jam-specific: "no intro, no developer logos, no quirky text - just gameplay from the very first second" — [Kenney](https://kenney.nl/learn/improving-the-presentation-of-jam-games); the jam page: "Show gameplay in the first five seconds."; the rules require 1920x1080 or higher and 30 to 60 seconds — [Official Rules s.7(c), s.1(e)](https://epicgames.box.com/s/a7xcgl07fqoieeb99sjtd3juhj4agc4z)

### Inferences
- The rules say "match 1920x1080 or higher", so a 4K capture downscaled to 1080p or exported at 4K both pass; if exported at 1080p, use 12 Mbps or higher at 60 fps (YouTube's figure; the project's 5,000 kbps Steam floor is lower than YouTube's recommendation). Check the exported file's properties: a 59-second clip at 1080p 60 fps is safe; 61 seconds fails the 30 to 60 rule.
- Because the video is hosted by a link (YouTube), the page's processing delay (YouTube needs minutes to hours to produce HD versions) is a real deadline risk: upload at least two hours before the form is closed and confirm the 1080p option appears.
- A loudness target (such as the common -14 LUFS for streaming) was not confirmed by a source I read: unverified, treat as an estimate; the safer practice is to mix dialogue and music to a consistent level and avoid clipping.
- Music: the trailer must not use music with an unknown licence (CLAUDE.md STOP 5: licences for sourced assets). Use the project's generated music or a licensed track logged in "Sourced assets".
- Beat map for this entry (estimate): 0 to 4 s the bullet cut (a slow-motion frame the player acts in, no logo); 4 to 12 s the court cut and the uncut night side by side with one five-word card each; 12 to 40 s four fast contrasting set pieces (knife, gun, black-and-white hall, fire) at one cut per beat; 40 to 52 s the peak (the fire or the plea) then one title card; 52 to 58 s title plus "Made in four days by one human and many AI agents"; end by 60 s.

### Gaps
- Professional trailer-editor interviews and talks (not marketing blogs) were not found; loudness targets are unsourced; the bitrate guidance comes from platform documentation and vendor guides, not from any Epic requirement beyond resolution.

## 18. The itch.io page: official facts and what converts (second pass)

### Takeaway
itch's own docs give few numbers: cover 315:250 (315x250 minimum, 630x500 suggested), 3 to 5 screenshots, GIFs allowed for covers and screenshots, and a strict AI disclosure rule. Everything else comes from community guides. The project's page draft already matches the official numbers.

### Cited Findings
- Cover: "Cover images should respect a 315:250 aspect ratio." 315x250 is a minimum; "a larger image at the same ratio, such as 630x500" is suggested; screenshots "any size", recommended "between 3 and 5"; new pages are private by default; "Public restricted" prevents purchases; files are tagged by platform, "one .zip file per platform" — [itch.io docs, Your first itch.io page](https://itch.io/docs/creators/getting-started)
- Quality guidelines: the cover "is typically the first element someone sees when they discover your game on our browse pages"; "You can even upload a GIF of your project as the cover image to attract attention"; animated covers must avoid seizure-inducing effects (WCAG); screenshots help visitors decide and can be GIFs; tag your project if it contains generative AI materials via the AI Disclosure section; "Disclosure is strictly enforced for game asset, soundtrack, physical game, comic, and book pages. Failure to tag these may result in delisting."; traditional game AI (pathfinding, procedural levels) needs no disclosure; avoid tags for your name; prefer suggested tags — [itch.io docs, quality guidelines](https://itch.io/docs/creators/quality-guidelines)
- Community-reported (not official, unconfirmed): if screenshots are uploaded the cover does not show in the screenshot strip; page banner capped at 960 px wide; 3 MB image cap — [Star West's image guide](https://hedgiespresso.itch.io/itch-page-image-templates), [itch forum](https://itch.io/t/4991159/is-there-requirements-for-background-and-banner-images) (search summary)
- Practitioner posts: thumbnails with a character face or striking image get more clicks than a logo; "I would not buy a game if I couldn't see a single screenshot"; GIFs help because "movement catches your eye"; a tagline, gameplay hook, credits and controls; page borders do not show on mobile — [itch forum "what makes a good game page"](https://itch.io/t/4901815/what-makes-a-good-game-page-on-itchio)
- A 2026 launch guide: cover 630x500, legible when small, one focal point; 3 to 5 screenshots of real gameplay; a GIF of 5 to 15 seconds under 10 MB showing the core loop; short description: one-line hook, one sentence on genre and goal; use every relevant tag; accessibility tags; "don't open with an apology or 'my first game' framing" — [Cinevva guide](https://app.cinevva.com/guides/itch-io-launch-guide.html)
- Jam entries: the 2026 jam's own entry list (154 entries) shows many titles built from film terms ("Cut", "Director's Cut", "Final Cut", "Jump Cut", "Take", "Reel"), and no jam-specific devlogs were listed at fetch time — [entries page](https://itch.io/jam/2026-epic-ai-megajam/entries)
- Kenney: put instructions in the game or a text file because downloaders do not see the description; give the game, archive and executable proper names; mention the theme — [Kenney](https://kenney.nl/learn/improving-the-presentation-of-jam-games)
- Past MegaJam entry pages show common omissions: no embedded video, no controls list, known issues listed — [EchoVale page](https://swarmsec.itch.io/echovale)
- Epic may change the thumbnail: "Sponsor ... may select an image to serve as a thumbnail in its sole discretion" — Official Rules s.2

### Inferences
- The title "As Charged" is not among the film-term titles; the tagline does the work. The theme words "Director's Cut" must appear in the first lines (many entries have it in the title; the judges' page shows them side by side).
- Make the cover with a face or a single readable action (the bullet cut or the dock) at 630x500 with the title, test at 315x250.
- Add a plain README.txt with controls, requirements and the known issues in the zip (Kenney, Rob Miles' observation that judges lose minutes on unclear goals).
- The AI disclosure field is enforced by itch for asset pages; for games the draft's "Yes" is correct and consistent with the Epic rules (AI allowed). A false "No" would be the only risky answer.

### Gaps
- Official docs for upload limits, butler and the jam submission flow were not reachable (404s); the 1 GB per-file figure comes from the jam page and a staff forum reply summarised by search; the video-embed guidance is from third-party guides.

## 19. Development logs, AI disclosure and multi-agent builds (second pass)

### Takeaway
No Glass Box winner exists yet (new category), so the evidence is indirect: dev-log advice from itch, the 2025 hosts' love of "behind the scenes", the rules' statement that AI use is context only, and several 2025 and 2026 accounts of running parallel agents. The convergent lessons for agents: give each its own files, isolate with worktrees, define interfaces, sequence QA after implementation, remember that review and QA by the human are the bottleneck, and do not trust passing tests as proof of a working game.

### Cited Findings
- Epic's host, 2025 stream: "I like the behind the scenes for pretty much anything ... stuff like this, right? The really specialized, really niche stuff" (praising a game made with one 4-channel texture) — [stream](https://www.youtube.com/watch?v=SsR4mzX9-4o)
- Dev log advice: post during development, at launch and after launch; topics: behind the scenes process, solved technical problems, art and music — [Cinevva guide](https://app.cinevva.com/guides/itch-io-launch-guide.html)
- Epic 2026 on AI: AI use is optional; Epic first worded the FAQ as if AI were mandatory and corrected it ("Our FAQ originally said you had to use AI for the MegaJam. That's our mistake." per a search summary of the official account); Epic runs Digital Jungle with teams from Anthropic, Google, Meshy, OpenAI and others — [TweakTown](https://www.tweaktown.com/news/114250/epic-games-2026-ai-megajam-offers-65-000-in-prizes-but-the-ai-requirements-are-confusing/index.html), [Epic news post](https://www.unrealengine.com/news/2026-epic-ai-megajam)
- Rules: AI-generated content is allowed and "is not considered a sourced asset"; the extent of AI use is "context only" in scoring — [Official Rules s.9, s.15](https://epicgames.box.com/s/a7xcgl07fqoieeb99sjtd3juhj4agc4z)
- Community mood on itch about AI in jams (a vocal minority): some jams ban it and disqualify even disclosed assistance; the host of one such jam called AI use "unethical in nearly any form"; others allow it with disclosure — [itch.io thread](https://itch.io/post/17085774), [itch.io forum summaries](https://itch.io/post/16601750). Epic's jam explicitly invites AI, so those norms do not bind this jam, but they bind the page's public comments after release.
- Epic is itself using AI: reports state Epic "is now using Claude Code and Codex to improve and debug Unreal Engine" — [TweakTown](https://www.tweaktown.com/news/114250/epic-games-2026-ai-megajam-offers-65-000-in-prizes-but-the-ai-requirements-are-confusing/index.html) (a news site's headline link; not read)
- Multi-agent accounts (individual blog posts, 2025 to 2026): (a) three agents for a week: scale gradually, "He often became the bottleneck", worktrees isolate, red/green tests gave the agent a verification loop, long confused conversations are worse than a fresh start — [Software Mansion](https://rec.swmansion.com/blog/what-i-learned-running-3-claude-agents-in-parallel-for-a-week); (b) a five-agent game studio: roles with explicit prohibitions, separate file ownership avoided merge conflicts, task dependencies prevented ordering errors, blocked agents idle, late changes by one agent invalidated another's work "not fully solved", cost high with six Opus agents, only 9 of 17 tasks completed, and "Keep human judgment for taste-based decisions" — [dev.to](https://dev.to/yurukusa/i-ran-a-5-agent-game-studio-with-claude-code-teams-2lpk); (c) a search summary of further builds: parallelism helps most at scaffolding; one build reported 92 passing tests yet the developer's play-test found broken controls; "the long pole isn't implementation, it's human review and QA" — [search results](https://dev.to/hayatokishikawa/building-a-3d-shooting-game-with-multi-agent-collaboration-claude-45-opus-as-the-brain-gpt-51-33fi) (summary only, page not read)

### Inferences
- What a transparent AI account contains (my synthesis, no source states a Glass Box standard): tools and models by role with versions; what each did and what the human decided; the briefs that worked (short quotes); one or two failures with pictures (the project's own "built, not played" discipline and the Nov 12 placeholder day are the natural ones); cost in money and credits; a table of generated versus sourced versus hand-made content; what the human played and changed. Epic's 'context only' rule means the account is judged for craft, not for how much AI was used.
- The project's lane and driver model (one editor per checkout, claimed files, one board) matches what the better accounts converge on (separate file ownership, worktrees, explicit prohibitions, human as QA bottleneck). The unusual and novel part is the discipline of "a person plays before anything is called good", which the 92-passing-tests story supports. This is the strongest Glass Box angle.
- Put the AI disclosure at the top of the page and dev log in plain words, as the draft does: it removes the "hidden AI" accusation risk that the itch threads show.

### Gaps
- No Glass Box precedent, no Epic statement on how the dev log is judged beyond "documenting how the Entrant created their Submission". No MegaJam-specific multi-agent accounts found. No quantified community reaction to AI-made jam entries in 2026.

## 20. Two ranked lists for this entry

### The ten most valuable presentation actions (cost in hours of the human or an agent; ranked by expected effect on score and on prizes)
1. Trailer: 55 to 60 s, first 5 s the bullet cut in play, no logo, two short theme cards, 1080p or higher at 60 fps, exported as MP4 H.264 and checked in properties; upload at least two hours before the form closes and confirm the HD version exists. Cost: 3 to 4 h. Source: rules s.7(c), jam page, guides in section 17.
2. Clean-folder test of the exact Shipping zip, then upload to itch.io as Draft and download it back and run it again (first 3 minutes plus the end card and a clean quit). Cost: 1 to 2 h plus package time. Source: section 4 and section 16.
3. Make the theme visible in the first minute: first lines of video and page state both cuts; one on-screen line in game early. Cost: under 1 h. Source: rules s.9 (Use of Contest Theme scored) and s.7(g).
4. Dev log live and public with the entry (Glass Box requires it at submission): top block of numbers, a one-screen timeline, who did what, failures with pictures, licences table; test in a private window. Cost: 2 to 3 h. Source: rules s.10; first-pass section 8.
5. Fill the form fully: team name, every name and Epic email, tools list (Rodin, fal, Tripo, Meshy, and every generator), sourced assets with licences, the NVIDIA features actually used (only if true), and the OpenAI question (if Codex or any OpenAI product was used). Cost: 30 min. Source: jam page, section 15.
6. itch page: cover 630x500 with title and one readable image (tested at 315x250), 3 to 5 varied 1080p screenshots from the final build, a 5 to 15 s GIF of the bullet cut, controls and requirements and known issues, AI disclosure ticked, theme sentence first. Cost: 2 h. Source: section 18.
7. README.txt in the zip: controls, system requirements (tested hardware), a first-launch shader-compile note if true, English-only credits, known issues. Cost: 20 min. Source: Kenney; Rob Miles.
8. End strong: the fire into the plea, a short end card with "thanks for playing", a working quit, no hang. Cost: 1 to 2 h. Source: peak-end evidence (section 11).
9. Visuals showcase: pick the three most distinctive looks (cold court, warm night, black-and-white hall) for the video and screenshots, because past visual winners were praised for contrast, restraint and clean animation. Cost: 1 h. Source: 2025 stream.
10. Honest pre-jam and audit file: pre-jam declarations, sourced assets with licences and the prompts folder ready to hand to Epic on request (s.7(h)). Cost: 1 h. Source: rules s.7(h), s.15(c).

### The ten most serious risks (cost to reduce)
1. A package that fails on a judge's PC (missing runtime, shader compile hang, wrong GPU path): clean-folder test on another machine or account, and check the zip includes the prerequisites installer. Cost: 1 to 2 h. Evidence: section 4, 16; the project's two earlier package failures.
2. Late or wrong submission (deadline 8:59 PM ET; header says 5:59 PM PST): submit with at least two hours spare; a human submits (s.17). Cost: schedule only.
3. Video fails a rule (shorter than 30 s, over 60 s, below 1920x1080, hosted link not ready or private): check the file's properties and open the link in a private window. Cost: 20 min. Source: s.7(c), s.1(e).
4. Dev log not live at submission, losing Glass Box eligibility: publish before the form is filled. Cost: 30 min. Source: s.10.
5. Zip over 1 GB or misnamed (TeamName_GameName.zip): measure at the freeze; the 2025 solo case needed texture cuts at the last hour. Cost: 30 min to measure, 1 to 3 h to cut. Source: jam page; section 16.
6. Content rules: Teen rating (fire, blood, implied killing), trademarks (the Unreal Engine logo is the only one allowed), English-only text and audio, any third-party likeness: final sweep of the build and video frames. Cost: 1 h. Source: s.8, s.15(d), s.7(i).
7. Pre-jam content or undeclared sourced assets: Epic may inspect version history and may disqualify for undeclared material. Cost: 1 h. Source: s.7(h), s.1(d).
8. Theme not clear enough or weak "Level design and progression" visibility: judges may see a series of fights; the video should show a rising progression. Cost: in the cut. Source: s.9 criteria; hosts' praise for clear goals.
9. A crash or a stuck state in the first ten minutes (the one item judges treat as near-fatal): re-run the first 3 minutes and the end from the package; keep a way to skip or retry any fight that blocks progress. Cost: 1 to 2 h. Source: section 3 (RPG Maker rule, Rob Miles, "unplayable ... weigh heavily").
10. Claiming an award the entry cannot back (RTX features, OpenAI use, solo status): the RTX Award needs one of five named RTX features, not DLSS alone; a misstatement damages credibility with Epic and NVIDIA. Cost: 10 min to verify. Source: section 15.

### Gaps (for the whole second pass)
- Not read in full: Epic's 2021 winner interview (403), NVIDIA forum post (403), the 2018 results post, itch.io upload and jam docs (404), YouTube transcripts other than the 2025 results stream, any Reddit or Discord thread on MegaJam judging (not indexed), 2024 (no jam found).
- Streamers' first-two-minutes commentary on jam entries: not found.
- Professional trailer-editor talks and a loudness standard: not found; bitrate and codec advice is from platform documentation and vendor guides.
