# Narrative design, writing, voice and film-editing ideas for a ten-minute interactive "Director's Cut" story

Scope note: 14 searches, snippet-level only (no full-page fetches). Search snippets are secondary and often from blogs. Anything not backed by a link sits under Inferences and is my craft judgment or training knowledge, to be treated as unverified. Costs are rough estimates, doubled as the project rules require ("estimates run long here"). I read SCRIPT.md (second draft, Nov 12), so the Inferences refer to its lines. It is a second draft and may be out of date against the current build; STORYBOARD.md was not read.

---

## 1. Stories about versions of the truth (one event, several tellings) and what makes the second telling land

### Takeaway
Rashomon-style structures work when the accounts disagree about motive, agency or morality, not only about detail, and they fail by repetition. The second telling lands when the player now knows something the first telling hid, so the same words or shots change meaning. This game already has the strongest form: the court's cut is the first telling and the player's uncut night is the second.

### Cited Findings
- A guide to contradicting-perspective patterns says the strongest contradictions target motivation, agency or morality (why something happened, who started it), and that accounts should differ in tone and content, not only in detail. It warns later accounts can overshadow earlier ones and that retelling can feel repetitive. — [IF craft corpus: Rashomon patterns](https://pvliesdonk.github.io/if-craft-corpus/corpus-docs/narrative-structure/rashomon_patterns)
- The same guide argues the pattern suits games because weighing competing accounts is itself player agency. — [IF craft corpus](https://pvliesdonk.github.io/if-craft-corpus/corpus-docs/narrative-structure/rashomon_patterns)
- An academic paper argues games can produce unreliable narration through mechanics, without a personified narrator, and that this draws attention to an implied player (cases: Tales from the Borderlands, Doki Doki Literature Club). — [DiGRA: Game Mechanics as Unreliable Narrator](https://dl.digra.org/index.php/dl/article/view/1084)
- A Vagrant Story essay distinguishes "pseudo-Rashomon" (accounts shown but one is plainly true) from games that put the player inside the mystery. — [Medium / Super Jump](https://medium.com/super-jump/the-rashomon-effect-in-vagrant-story-21228cbce0b6)
- Return of the Obra Dinn makes the player reconstruct a story from frozen death scenes via a pocket watch; there is no questioning of people, so all knowledge comes from observation. It won the IGF Grand Prize and Excellence in Narrative (2019). The narrative came late; it began as design puzzles. — [Wikipedia](https://en.wikipedia.org/wiki/Return_of_the_Obra_Dinn), [PC Gamer](https://pcgamer.com/everything-changed-between-return-of-the-obra-dinns-demo-and-launch), [Game Developer](https://gamedeveloper.com/design/for-lucas-pope-i-return-of-the-obra-dinn-i-was-a-bunch-of-appealing-design-problems)
- Immortality (2022) makes the video itself the level: the player scrubs film footage like a Moviola or Steenbeck editing machine, and match cuts jump between clips. Reviews are mixed, with complaints of weak guidance and endless re-scrubbing. — [Unity blog on the match cut mechanic](https://blog.unity.com/en/games/how-half-mermaid-designed-immortalitys-match-cut-mechanic), [Inverse review](https://www.inverse.com/gaming/immortality-review-xbox-game-pass), [Game Developer](https://www.gamedeveloper.com/design/how-the-magic-of-immortality-was-informed-but-not-defined-by-film-technique)
- Telling Lies (same studio) built a mechanic out of scrubbing video. — [Game Developer deep dive](https://www.gamedeveloper.com/design/deep-dive-i-telling-lies-i---making-a-mechanic-out-of-scrubbing-video)
- Hades turns death and return into narrative: characters react to each failed run, so the story advances across deaths. — [Game Developer](https://gamedeveloper.com/design/how-supergiant-weaves-narrative-rewards-into-i-hades-i-cycle-of-perpetual-death), [AV Club](https://www.avclub.com/hades-and-failure)
- The Kuleshov effect, the base of "what an edit makes you believe", is itself partly legend: Pudovkin's 1929 account is the earliest written record and differs from Kuleshov's; it may never have had a public audience; Hitchcock popularised it; Prince and Hensley (1992) failed to replicate; later studies find a real but small effect with a truly blank face; a 2006 fMRI study (Mobbs et al.) found valence effects. — [Wikipedia: Kuleshov effect](https://en.wikipedia.org/wiki/Kuleshov_effect)

### Inferences
- Make the second telling differ in motive, not detail. The court's cut shows act (a man, his wife down) and the night shows reason (he would not strike, she wanted him to). SCRIPT.md already does this; keep the exhibits short and unambiguous so the reveal is the gap between the two.
- Dramatic irony engine: the court line is heard first with the player knowing nothing, then returned at the moment it describes (the stated design). Rule: the second hearing must carry new information, not just repeat. Pair each returned line with a changed image or a changed speaker (the court's charge becomes Vee's mouth or Clyde's thought). Cost: 1 to 2 h to audit each pair. Lifts Theme, Ambition.
- Do not over-run the replay (the guide's repetition warning): never replay an exhibit in full a second time; replay only the 2 to 4 seconds that the court cut, then continue past the point where the court cut it. "Holding the shot past where the court cut it" is the mechanic and the reveal in one beat.
- A cheap, honest use of Kuleshov: show the same close-up of Clyde's face in the exhibit (after a dead body) and in the night (before the knife). Because the effect is real but small (sources above), do not rely on it alone; add sound and a line.
- Obra Dinn lesson: the player trusts the story when he sees it with his own eyes; Immortality lesson: guidance matters. For a ten-minute piece, no scrubbing; the player must always know where to go.

### Gaps
- No primary sources opened on Rashomon itself (Kurosawa, Akutagawa) or on Outer Wilds / Deathloop; only secondary snippets. No GDC video transcript found for Obra Dinn deduction design.

---

## 2. Editing theory that can be shown or played (Kuleshov, Eisenstein, Murch, J/L cuts, director's cuts in history)

### Takeaway
Murch ranks emotion first in what makes a cut work, story second; Eisenstein offers five named montage types; J and L cuts are the cheapest way to make an edit felt; real director's cuts restored or removed voice-over, endings and scenes, which maps cleanly onto "a scene restored, a cut refused".

### Cited Findings
- Murch's Rule of Six, from In the Blink of an Eye: emotion 51%, story 23%, rhythm 10%, eye-trace 7%, two-dimensional plane 5%, three-dimensional space 4%. The percentages are widely repeated but I found no primary text confirming the exact numbers; they are a ranking, and a higher criterion can hide flaws in lower ones but not the reverse. — [StudioBinder](https://www.studiobinder.com/blog/walter-murch-rule-of-six/), [NoFilmSchool](https://nofilmschool.com/2016/11/6-rules-good-cutting-according-oscar-winning-editor-walter-murch); contested by [NoFilmSchool critique](https://nofilmschool.com/2018/08/editing-eye-trace-mind-rule-six-incorrect) (eye-trace matters more in fast cutting)
- Murch's emotional test: how will this cut affect the audience at this moment in the film? — [StudioBinder](https://www.studiobinder.com/blog/walter-murch-rule-of-six/)
- Eisenstein's five methods of montage (1929 essay): metric (cut to fixed lengths, like a measure of music), rhythmic (length follows movement in the shot), tonal (cut by the dominant emotional tone), overtonal (all of a shot's appeals weighed together), intellectual (meaning from colliding ideas). Secondary sources disagree about overtonal; Eisenstein's own text is the safer basis. — [Videomaker](https://www.videomaker.com/how-to/directing/film-history/sergei-eisenstein-the-man-the-method-the-montage/), [StudioBinder](https://www.studiobinder.com/blog/soviet-montage-theory/), [PremiumBeat](https://www.premiumbeat.com/blog/soviet-montage-theory-types)
- J cut: next scene's sound starts before the picture; L cut: the previous scene's audio carries over into the next picture; "sound bridge" is the umbrella term. They smooth edits, build suspense and prepare the audience; the Apocalypse Now helicopter-to-ceiling-fan bridge is the stock example. — [StudioBinder: L cut](https://www.studiobinder.com/blog/what-is-an-l-cut), [Videomaker](https://www.videomaker.com/how-to/editing/editing-technique/pro-editing-transitions-the-l-cut-explained/), [Artlist](https://new-blog.artlist.io/blog/j-cut-vs-l-cut/)
- Blade Runner is the model case of versions. The 1982 theatrical cut added voice-over and a "happy ending" after poor test screenings (the filmmakers lacked final cut). The 1992 Director's Cut dropped the voice-over and happy ending and added the unicorn dream. The 2007 Final Cut mostly changed visuals and sound and restored a short piece of footage. Sources differ on which cut is more ambiguous and on whether violent footage was restored. — [Wikipedia: Versions of Blade Runner](https://en.wikipedia.org/wiki/Versions_of_Blade_Runner), [Slashfilm](https://www.slashfilm.com/632634/the-multiple-endings-of-blade-runner-explained), [Ridley Scott RT interview](https://editorial.rottentomatoes.com/article/ridley-scott-on-blade-runner-the-final-cut-the-rt-interview)

### Inferences
Mapping "what a director's cut really is" to mechanics (the real history: restored scenes, a changed ending, removed narration, a studio's cut imposed on a director):
1. **Restored scene = the uncut night.** The theme in one line: the court is the studio cut; the player plays the restored footage. Show the "restored" status through a small slate or reel card ("RESTORED") when a scene appears that the court omitted. Cost 1 h. Theme.
2. **Removed narration = the court's voice-over.** The court (judge reading the charge) is the imposed narration that tells you what to think over silent images, exactly like the 1982 voice-over. In the uncut night, drop that voice and let silence or room tone carry the scene; the removed voice-over becomes felt. A film-literate judge will recognise it. Cost 2 h to mix. Audio, Theme.
3. **Changed ending = the end card.** The theatrical ending is the verdict; the director's ending is Clyde's "As charged", sad rather than triumphant. A line on the end card: the cut that the court wanted vs this one. 1 h.
4. **Refusing the cut** (player verb): at the moment the court's exhibit ended, let the player keep walking or keep looking: the shot does not cut until the player does something. Cost 3 to 6 h in-engine. Gameplay, Ambition.
5. **J/L cuts as the grammar of the court-to-night transitions.** Bring the court's line in over the image of the night before the picture changes (J) and let the gavel or the judge's last word hang over the first frames of the night (L). Cheapest high-effect trick: 1 to 2 h in the sequencer/mix. Audio, Theme.
6. **Montage types with clear game uses:** metric = the cut-bullet rhythm (fixed beats, "cue marks"); rhythmic = fight timing that follows the action; tonal = the 114 hall's black-and-white tone; intellectual = juxtaposing a court card with the opposite image (a "murder" card on a parry). Do not stage all five; pick intellectual (cards against images) as the signature and tonal (the vent) as the climax. Cost 0 extra if planned in the existing beats.
7. **Murch's order as a design filter for each beat:** if a cut/shot does not serve emotion first and story second, drop it, even for rhythm or geography. Use it to decide what to cut from the ten minutes. Free.
8. **Kuleshov as a mechanic:** the court's edit juxtaposes Clyde's face with an image that makes him a murderer; the night reuses the same face against a different image. Because the sourced effect is small, reinforce with sound (the parry, the breath).

### Gaps
- No primary Murch or Eisenstein text read; the percentages are unverified. I did not verify Kuleshov or Pudovkin primary accounts.
- No source found on cut-on-action or ellipsis specifically (training knowledge only: cutting on movement hides the join; ellipsis omits the dull middle of an action).

---

## 3. Ludonarrative fit: restraint, a power the story explains, the no-fail catharsis

### Takeaway
Meaning is carried by the verbs the player performs, not by cutscenes: a mechanic that conflicts with the story reads as dissonance, and a constraint can add moral weight if it is framed as deliberate. "He will not strike her" is felt by giving the player a verb (parry, step aside) that is more skilful than the attack and by making the attack button's absence or refusal visible.

### Cited Findings
- An essay on ludonarrative resonance argues the match lives in the verbs the player performs, not in labels or the audiovisual layer, and a great cutscene cannot retrofit a loop that says something else. — [Ludonarrative resonance (game-mechanics wiki)](https://saschb2b.github.io/game-mechanics/concepts/ludonarrative-resonance)
- The Last of Us Part II's forced climax drew verbal protest and self-sabotage from most players in a study (a refusal to play by the rules); a Slay the Princess essay says limited choice can heighten moral weight, but one player cared less when killing was forced. — [CMS conference paper](https://openaccess-api.cms-conferences.org/articles/download/978-1-958651-44-5_3), [Mechanics of Magic](https://mechanicsofmagic.com/2026/04/18/the-illusion-of-choice-how-constraint-gives-meaning-to-evil-in-slay-the-princess/)
- A 2022 Eludamos article argues dissonance itself can be a meaningful feature. (Abstract only seen.) — [Eludamos](https://septentrio.uit.no/index.php/eludamos/article/download/6506/7162/27937)
- Hades shows death and return as story rather than punishment. — [Game Developer](https://gamedeveloper.com/design/how-supergiant-weaves-narrative-rewards-into-i-hades-i-cycle-of-perpetual-death)

### Inferences
- **Make restraint costly, visible and chosen.** The knife fight with Vee works if the player could hit her and chooses not to: leave the attack input live but have it fail softly (Clyde stops the blade short, a held breath, a half-step back) so the refusal reads as character, not as a locked button. Cost 3 to 6 h. Gameplay, Fun, Theme.
- **Reward the parry with story, not points:** each exact parry plays a line or an image from the marriage (an object, a smell, a gesture); a missed one costs a retake (the retake with a director's note). Cost 3 h with existing lines.
- **The power that the story explains:** cutting bullets is the editor's art made physical, "the one man who can cut". A one-line explanation inside the fiction (the slate/cue-mark HUD: he sees the cut points) is better than any explanation in words. Cost 2 h.
- **No-fail catharsis (the vent):** the rules change at the climax (black and white, cannot fail). It earns its place only if the player has been held back for the entire earlier fights; the contrast is the payoff. Give it a start card ("the rules change") and a short length (30 to 60 s); do not make it long or triumphant, or the sad tone breaks. Cost: 0 extra if already built. Fun, Theme.
- The Last of Us II finding is a warning: do not force the player to harm the sister or brother. The design already avoids this; keep the player's choice to be restraint, and make the knife in the final shot a clear refusal.

### Gaps
- Little primary design-talk material on restraint as a mechanic (e.g. non-lethal-run stories); mainly blog and student-paper sources.

---

## 4. Writing short: openings, exposition through conflict, subtext, line counts, endings

### Takeaway
Short-form advice converges: start in motion, no backstory, every line reveals character or advances conflict, deliver information through disagreement, let images carry what they can. Line counts and how much a player can hold are not sourced, so they are estimates below.

### Cited Findings
- Open in motion and set tone and character without backstory; start the conflict immediately in a short. — [Script Mag](https://scriptmag.com/features/write-direct-repeat-write-compelling-short-film-script), [Backstage](https://www.backstage.com/magazine/article/how-to-write-a-short-film-77787/)
- Dialogue in a short must reveal character, fuel conflict or advance the story; cut unnecessary words and scenes so there is room for subtext. — [GL Coverage](https://glcoverage.com/2025/07/14/elements-of-a-great-short-script/), [PremiumBeat](https://www.premiumbeat.com/blog/7-tips-for-good-dialogue-in-screenplay)
- Exposition lands when it comes out of an argument or emotional need, not characters reciting facts to someone who already knows them; subtext creates conflict through opposing agendas. — [Final Draft: subtext](https://www.finaldraft.com/blog/how-to-write-subtext-in-dialogue), [NoFilmSchool](https://nofilmschool.com/things-great-screenwriters-know-about-dialogue)
- Visuals can carry plot and character (Psycho, Fury Road examples); withheld information can work if the audience feels its pull (Paris, Texas). — [Skillshare class listing](https://www.skillshare.com/en/classes/screenwriting-essentials-how-to-establish-characters-in-4-minutes-without-boring-exposition/51130680), [GL Coverage](https://glcoverage.com/2024/10/01/screenwriting-examples-of-less-is-more)
- Caveat: these are blogs and course listings, practitioner opinion rather than established fact.

### Inferences
- **Opening (20 seconds):** the court already running and losing patience, then the gavel, already makes a hook (the player is in the middle of a question: what did he do). Keep the first 20 s free of explanation: gavel, a charge, a first exhibit image. The street walk (SCRIPT.md section 1) is nine inner-thought lines in about 40 seconds; the storyboard now opens with the street, so cut that to 3 or 4 thoughts. The best are line 3 ("I said no") and line 5/6 (the plate, her hair smells of the stove); lines 1, 2 and 4 explain, line 7 is a joke that sets Axon. Cost 30 min. Fun, Theme.
- **Line count (estimate, unverified):** in ten minutes with action, aim for about 60 to 90 spoken lines of 3 to 12 words, with the court taking about a quarter; at a delivered pace of roughly 2 to 2.5 words per second, that is about 2.5 to 3.5 minutes of speech, the rest action and silence. The draft's night section is already near 25 lines; do not add.
- **What a player can hold (estimate):** about 4 characters (Clyde, Vee, Axon, the handler/court), 3 facts (he refused; they were placed; they were sent to kill him) and 1 question at any time. The 114 and the gangsters should be one phrase, not a backstory.
- **Subtext:** the draft's family scene carries the threat unstated ("They rang before you were home"); keep that and cut any line that names the threat. Vee's "Some of it was only me" is the best line: it admits love against the posting; give it silence on both sides.
- **Endings (button, final image, echo):** the draft's end is "As charged" with the gavel. The echo of the first image is the gavel/dock (open: court; close: court); the sad, serious effect comes from the same two words now meaning something else. The strongest form is the court's first line (the charge) heard again as the end card, so the last card does what the opening charge did, with the opposite meaning. Cost 1 h. Theme, Audio.
- **What to cut first when time runs out:** subplot text (the handler, the gangsters), anything the image already says, the second half of the street walk, explanatory hints that repeat the HUD.

### Gaps
- No sourced figures for line counts or player working memory. My numbers are estimates. No book-level craft source (McKee, Snyder, Field) was opened.

---

## 5. Courtroom drama craft and the judge as a character

### Takeaway
Courtroom scenes get their tension from procedure, restraint and confinement, not theatrics; the closing speech is the one place a long speech is expected. The judge works as a character through order and impatience, not warmth.

### Cited Findings
- Legal scenes feel believable when they follow real procedure (objections, examination rules); writing from what TV shows will miss. — [River Editor guide](https://rivereditor.com/guides/how-to-write-courtroom-trial-scenes-realistic-objections-2026), [Legal Artist](https://www.thelegalartist.com/blog/when-the-movies-get-it-right-a-courtroom-scene-with-true-grit)
- Better Call Saul's courtroom writing is credited to authenticity and subtle tension. — [Squarespace article (weak source)](https://chameleon-aardvark-4hx4.squarespace.com/breaking-bad/the-courtroom-scenes-in-better-call-saul-are-better-than-any-crime-show-examining-legal-drama-excellence)
- The final courtroom scene is where a big speech is nearly a requirement; 12 Angry Men is the model of tension in one location with a minimal cast; Verdict goes past histrionics; a betrayal can be a setback. — [Final Draft: Chicago 7](https://blog.finaldraft.com/5-takeaways-the-trial-of-the-chicago-7-and-writing-to-heavy-hitting-an-ensemble), [Strand](https://strandmag.com/five-tips-writing-compelling-legal-thriller/), [Industrial Scripts](https://industrialscripts.com/courtroom-drama/)

### Inferences
- The court's voice in SCRIPT.md ("the defendant will stand", "let the record show") is the right register (a trial reads as official through procedure). Keep: counts read one at a time, a card per count, exhibits numbered. Avoid: invented legal doctrine; use only these true-sounding frames: indictment, count, exhibit, "the record", plea, "the defendant will remain standing". "Murder" and "arson" as count labels are plain and sound right. (Legal terminology beyond these was not verified against a law source; keep it minimal and generic, since the setting is invented.)
- A court that hears an uninterrupted recording is a real tension tool: the judge's only action is to let the record play; "Let the record show that the recording is played in full" is the pivot line and already strong.
- The single big speech: the draft has none (the plea is "As charged"). Keep it that way; a short sad ending beats a speech and fits the tone. If a speech is wanted, give it to the judge as a one-line verdict.
- Judge as character: impatient with the gallery, procedural, never cruel; one small human note (a pause before "How do you plead?") is enough.

### Gaps
- No law-of-evidence source (how exhibits are properly entered or how a recording is authenticated). I found no source on judge-as-character craft.

---

## 6. Tone: grief and violence within a Teen rating; noir; avoiding melodrama; silence

### Takeaway
This is a gap in sourced material: the searches did not return noir or tone craft. The advice below is training-knowledge judgment, flagged as such.

### Cited Findings
- (None found with a usable source on noir conventions, melodrama or silence. The Hades and Last of Us II material above bears on tone only through framing of death and refusal.)

### Inferences
- **Teen-rating handling:** imply, never show (the project rule). Cut away at the moment of contact (to a hand, an object, a shadow, the card "He raises it." as in SCRIPT.md). Cinematic ellipsis is the tool: the bullet cut and the fall are the shot; the wound is not. Leave nothing behind: blood brief, no corpses lingering.
- **Grief:** show the ordinary object (a plate kept warm, a smell of the stove), not the loss. The draft's best material is domestic. A sad piece is built from small affection set against a large threat.
- **Noir without cliché:** the draft's fatalist inner voice is the noir convention; avoid rain-and-neon narration. Keep sentences plain and factual ("Eleven hours at that desk"). The wronged man, the night city and moral ambiguity are already there: keep the ambiguity by never saying Clyde is good (he is an assassin who refused).
- **Where silence beats a line:** after "It wasn't all the posting. Some of it was only me" (let the room tone run 2 to 3 s); at the fire (no music, only the fire); on the end card. Cost: free; remove lines.
- **Avoid melodrama:** no line should state the feeling ("I loved you"); one line per beat; cut any line that explains an image.

### Gaps
- All of this section is unsourced craft judgment. A report writer should treat it as opinion.

---

## 7. Voice: directing synthetic voices, mixing, and hiding lack of lip-sync

### Takeaway
For synthetic voices the text is the direction: punctuation controls pace and pause, capitals and tags shape emphasis, and each engine behaves differently so every line needs a test. Hiding lack of lip-sync is a staging problem (backs, profiles, silhouettes, off-screen voice, cutaways), unsourced here.

### Cited Findings
- Ellipses read as hesitation or trailing off; more dots in groups of three give longer pauses; a comma is a beat; a dash is an interruption or emphasis; periods give natural pauses; question marks change intonation. — [Deepgram TTS prompting](https://developers.deepgram.com/docs/text-to-speech-prompting), [Narakeet](https://www.narakeet.com/docs/how-to/add-pauses-to-text-to-speech-voiceovers.html), [Inworld best practices](https://docs.inworld.ai/docs/tts/best-practices/generating-speech)
- Capitalise key words for emphasis ("REALLY"); do not rely on italics alone. — [Resemble](https://knowledge.resemble.ai/what-are-best-practices-for-text-to-speech)
- ElevenLabs v4 supports bracketed tags such as [whisper] or [happy], placed at the start for tone or mid-sentence for emphasis, and pause tags [pause] and [long pause]. SSML is the explicit fallback. — [ElevenLabs](https://elevenlabs.io/blog/how-to-add-pauses-in-ai-voiceover)
- Pitfalls: abbreviations such as "Mr." can cause false sentence-ending pauses; repeated symbols give unnatural rhythm; some engines read markdown or emoji literally. Behaviour differs per engine, so test. — [Resemble](https://knowledge.resemble.ai/what-are-best-practices-for-text-to-speech), [Knovvu](https://docs.knovvu.com/docs/tts-best-practices)
- Bastion's narrator lines have to be short to keep the reactive feel and are reactive to the player's actions. — [Supergiant: In-depth writing](https://supergiantgames.com/blog/in-depth-writing-bastion), [GameSpot](https://www.gamespot.com/articles/kasavin-expounds-on-exposition/1100-6280807)

### Inferences
- **The script uses "Mr. Clerk" and "...Go up and wash"**: write "Mister Clerk" in the TTS text to avoid the abbreviation pause; keep subtitles as "Mr.". Cost 5 min. Audio.
- **Per-line recipe (training knowledge, test before using):** one idea per line; one capitalised word at most; a full stop before every pause; an em dash only for a cut-off line (Axon at the door); "..." only for Vee's hesitation. Generate 3 takes per key line, choose by ear, not 10. Cost 1 to 3 h in total. Spend note: only if the TTS allowance is free or already budgeted.
- **Hiding no lip-sync:** (a) the judge off-screen or seen from behind or as a profile with the gavel; (b) the clerk strictly off-screen ("CLERK (off)", already written); (c) Vee and Axon as over-the-shoulder, back of head, silhouette in a doorway, or heard while the camera holds an object (the plate, the knife, the hand on the door); (d) inner thoughts as voice-over over a still face (the draft); (e) a cutaway to a hand or object every time a spoken line plays in a close-up. The player's camera is free, so lines should play when he is not looking at the face; if he looks, the face should be neutral and listening rather than speaking. Cost 1 to 2 h of camera/blocking checks. Visuals, Audio.
- **Mix narration against scene dialogue:** duck the music and ambience 6 to 9 dB under any line, never duck the lines; give the court a reverberant room, the night a dry intimate close sound, so the two "cuts" sound different (also a J/L cut tool). Cost 1 h.
- **Voice-over bonus:** the already-praised judge's voice is the anchor; make the other three clearly different in pitch and pace, not in accent.

### Gaps
- No source on staging to hide missing lip-sync (training knowledge only). No source on loudness targets (the project already measured sound levels in its own commit).

---

## 8. Player-driven pacing of story: barks, waiting lines, interruptible dialogue, optional looks

### Takeaway
Reactive, short, never-repeating lines tied to the player's actions let story run at the player's pace without stopping play (Bastion's model). Beyond Bastion, I found no sourced material in this pass.

### Cited Findings
- Bastion's narrator comments on what the player does (weapon choice, ways of dying), never repeats a line, and its lines are kept short; narration was framed as "someone telling the story as you play it, at your own pace". Reaching this required much iteration and replaying. — [GameSpot](https://www.gamespot.com/articles/kasavin-expounds-on-exposition/1100-6280807), [Supergiant](https://supergiantgames.com/blog/in-depth-writing-bastion), [PC Gamer](https://www.pcgamer.com/supergiants-greg-kasavin-explains-the-process-behind-bastions-narration), [Scalar essay](https://scalar.usc.edu/works/interactive-storytelling-narrative-techniques-and-methods-in-video-games/narrators)
- Hades characters react to each death, so repetition is itself content. — [Game Developer](https://gamedeveloper.com/design/how-supergiant-weaves-narrative-rewards-into-i-hades-i-cycle-of-perpetual-death)

### Inferences
- **Retake barks:** each death (a retake) gets a director's note, one of 3 to 5 short rotating notes that are never repeated back to back ("Again. Slower." / "Hold the blade. Let it come."). They should hint at the solution and in the film's own idiom. Cost 1 to 2 h with existing TTS. Fun, Theme, Audio.
- **Lines tied to actions:** the exhibit line returns when the player's action crosses the cue mark, not on a timer (the engine's cue marks); a waiting line plays only after the player reaches the spot. Cost 2 to 4 h. Gameplay.
- **Interruptible dialogue:** let a fight or a movement stop a line mid-word on purpose (Axon's "Stay there. I mean it." cut off by the shot) rather than a scripted overlap. Free if barks are separate files.
- **Optional looks that reward attention:** one or two objects in the house (a framed photo, the folder, the plate) that play a single 2-second line or a card when looked at for a beat; the best are in the kitchen and bedroom. Do not add more than 3. Cost 1 h each. Visuals, Level design.
- **Environmental text:** use dated papers and the slate/clapperboard on a wall; restrict to cinema terms (scene, take, reel) so the theme shows in the room. Cost 1 h.

### Gaps
- No sourced material on Firewatch, The Last of Us barks, interruptible dialogue systems, or optional-look design.

---

## 9. Meta and framing devices in games about film (what has been done, what would be fresh)

### Takeaway
Games built on footage and editing exist (Immortality, Telling Lies, Her Story family) and were respected but criticised for weak guidance; the fresh part here is the playable edit: the player is inside the shot and the cut is refused or held, not a viewer at a scrubbing interface.

### Cited Findings
- Immortality: the player scrubs hours of fictional film footage; match-cut mechanic; level design is the video; reviewers praised ambition and some criticised lack of guidance and endless re-scrubbing. — [Unity blog](https://blog.unity.com/en/games/how-half-mermaid-designed-immortalitys-match-cut-mechanic), [Inverse](https://www.inverse.com/gaming/immortality-review-xbox-game-pass), [Destructoid](https://destructoid.com/reviews/immortality-review-barlow-fmv-pc-half-mermaid), [AV Club](https://www.avclub.com/immortality-game-review)
- Blade Runner's versions show the studio-cut / director's-cut conflict audiences know. — [Wikipedia](https://en.wikipedia.org/wiki/Versions_of_Blade_Runner)

### Inferences
- **Already used here and good:** slate, reel, take, retake with a note, cue marks, "Print it", the rating card. Strongest and cheapest: the slate card at each reel start (reel number, scene, take number) and the take number rising with each death. The take counter is the visible fail state; it makes dying part of the theme. Cost 2 h. Theme, Ambition.
- **Fresh (unsourced judgment; I found no game that does this):** (a) the court's edit as a live, visible interface (the exhibit has a timecode counter; the uncut night runs the same timecode past where the court stopped, "00:00:11" becoming "00:00:12" onward); (b) a commentary-track line from the "director" in the end credits (Clyde's final note, one sentence); (c) the credits as the verdict: an "edited by" card naming the court, then "cut by" crossed out. Each about 1 h. Theme, Ambition.
- **Deleted scenes as an optional pickup:** at the end card, show 2 or 3 "deleted scene" stills of the beats the player skipped, each with a card. Cost 2 to 3 h; do only if everything else is done.
- **What not to do:** an unclear interface (the Immortality complaint) or a text-heavy film-theory lecture. The player must know the goal and keys in 30 seconds (the project rule).

### Gaps
- No search for Her Story, The Stanley Parable commentary, or Alan Wake-style film framing; reception evidence for those is missing.

---

## 10. Names, titles, cards, credits, and the one-feeling design for ten minutes

### Takeaway
No sourced material was found on title cards or credits as storytelling. The guidance below is judgment; the title "AS CHARGED" already does the main job (the plea is the title).

### Cited Findings
- (None with a usable source. The Blade Runner example above shows that a changed final image and removed narration change the meaning of a whole film.) — [Wikipedia](https://en.wikipedia.org/wiki/Versions_of_Blade_Runner)

### Inferences
- **One feeling to leave the player with:** I would pick quiet regret: he did what no one could stop him doing, and it was not victory. Set it up in the first minute with the plate and the stove smell (what he stands to lose); pay it off at the fire and the end card (what he lost).
- **Title and last card frame the whole:** "AS CHARGED" appears first as a legal formula and last as a plea. Make the first appearance cold (white on black, the gavel) and the last identical in layout but with the player's night behind it, so the only change is meaning. Cost 30 min. Theme, Visuals.
- **Cards as storytelling:** count cards ("COUNT ONE · MURDER") are sharp because they are legal and flat; use the same typeface for the cinema cards (slate, "THE DIRECTOR'S CUT") so the court and the film look like one document, the theme made typographic. Avoid a third style.
- **Credits as part of the story (unsourced):** list the court's names as if cast and crew (clerk, judge) or end with a single "Print it." card. Do not use brand names (the project rule).
- **Echo of the first image:** open and close on the gavel; the first sound is the gallery's murmur, the last is silence.

### Gaps
- No sourced information on title design, credit sequences or emotional design for short pieces.

---

## Prioritised list (cost, category), all inferences

| # | Idea | Cost | Lifts |
|---|------|------|-------|
| 1 | J/L cuts on every court-to-night transition (line before picture, gavel hanging over first frames) | 1 to 2 h | Audio, Theme |
| 2 | Returned court lines must carry new information; replay only the cut-off seconds, then continue past | 1 to 2 h audit | Theme, Ambition |
| 3 | Restraint as a visible refusal (attack input live, Clyde stops the blade short) | 3 to 6 h | Gameplay, Theme |
| 4 | Director's-note barks on retakes (3 to 5 short, rotating) | 1 to 2 h | Fun, Audio |
| 5 | Take counter and slate cards at each reel; the timecode running past the court's cut | 2 h | Theme, Ambition |
| 6 | Trim the street to 3 or 4 thoughts; silence after Vee's "Only me" and at the fire | 30 min | Fun, Audio |
| 7 | Write "Mister" for TTS, 3 takes per key line, one capital word per line | 1 to 3 h | Audio |
| 8 | Same typeface for court and cinema cards; last card mirrors the first | 30 min | Visuals, Theme |
| 9 | Hide lack of lip-sync by staging (backs, profiles, off-screen, objects) | 1 to 2 h | Visuals |
| 10 | Optional looks (max 3) with a 2-second line | 1 h each | Level design |
| 11 | Deleted-scene stills at the end (only if all else is done) | 2 to 3 h | Ambition |

Reminder for the reader: everything under Inferences and all line-count and cost figures are estimates; the sourced facts are only the Cited Findings.
