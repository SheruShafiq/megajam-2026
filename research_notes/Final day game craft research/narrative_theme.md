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


---
---

# Pass 2 (Nov 15): the words as they are now, references and film history, sourced craft, ranked lists

How to read this part. Same format as above: Takeaway, Cited Findings (each with a link), Inferences (mine, unverified unless a link sits beside them), Gaps. Costs in the lists are already doubled, as the project rules require. Today is the feature-freeze day (18:00 local), so anything over about 3 hours is flagged as unlikely to fit. Order follows the coordinator: A the words as they are now and the critique; B references and film history; C sourced craft; D the rest; E the ranked lists. Saved in chunks; later chunks follow below.

## A0. Corrections to pass one, and what the words are in the build now

### Takeaway
Pass one needs three corrections (the Murch percentages, the casualty count, the script's status). The words the player hears are in the build's own tables, not in SCRIPT.md, which is out of date.

### Cited Findings
- StudioBinder's page on the Rule of Six gives only "over 50%" for emotion, not 51/23/10/7/5/4, and says the wording is not tied to a passage of the book; I could not confirm the percentages or the quotes as verbatim. — [StudioBinder](https://www.studiobinder.com/blog/walter-murch-rule-of-six/)
- Read-only, from the project: `UACSoundBank::VoiceFor` (ACSoundBank.cpp lines 99 to 152) holds about 51 spoken lines (my count: 12 court, 7 kitchen, the rest bedroom, roof, record and plea). Count four now says "one hundred and forty-one" (SCRIPT.md still says 114). The counts name "Venetia Halloran" and "Axon Wray, nineteen years of age" (ACDirector.cpp lines 2665 to 2677). STORYBOARD.md and SCRIPT.md (second draft, Nov 12) still describe Axon as Clyde's brother and the street as the night's opening; the build's Vee says "He's my brother", so Axon is her brother. — D:/code/UnrealGameJam/AsCharged/Source/AsCharged/ACSoundBank.cpp, ACDirector.cpp, AsCharged/SCRIPT.md, AsCharged/STORYBOARD.md
- The street's nine thoughts exist only in `Scripts/gen_voices.py` (`vo_t1` to `vo_t9`, with bracket tags such as "[quietly, to himself]"); they are not in `VoiceFor`, and the comment there says "the street is not built yet". I could not tell whether the street plays in the current build. — D:/code/UnrealGameJam/AsCharged/Scripts/gen_voices.py (lines 124 to 133)
- Cards, prompts and notes in the build (ACHUD.cpp, ACDirector.cpp): title card "AS CHARGED"; end-of-reel card "THE COURT'S CUT"; stage-direction card "He raises it."; stage directions "(downstairs, the telephone)", "(a board, behind him)", "(one shot)", "(inside, the telephone)"; slate with SCENE and TAKE and the line "the night in question"; prompts "CUT", "P - PRINT IT", "click another take / B the scene from the top / Q back to the title"; refusal readout "He will not." (and, in the workprint mode, pencil notes "HE CAN'T. NOT VEE." and "HE CAN'T BRING HIMSELF TO HURT HER"); parry readouts "EXACT" and "EARLY n ms"; pause "the court is in recess"; settings "order of the court, in the matter of picture, sound and controls"; and a camera report ending "The court was shown one cut of this night. This one was yours." I found no table of rotating retake notes; a retake shows the slate, with the take number.

### Inferences
- Treat the Murch ranking as a ranking only; do not print the percentages in the dev log.
- Anything in pass one that assumes the street opens the night with nine thoughts is a proposal against an unverified build.

### Gaps
- I did not play or run the build; the order in which lines fire was read from source, not heard.

---

## A1. Script critique against the craft, line by line (rewrites are mine)

Scope: the lines the player hears in the build (VoiceFor table and Say calls), the cards and the camera report. Not played. Rewrites are marked **[mine]**; each is a suggestion. Re-voicing a line also means a new clip, a subtitle and a retest.

### The first twenty seconds
Black, three gavel strikes, the gallery murmur dropping, then "...and if the gallery cannot be quiet, the gallery will be cleared." Good hook: it starts mid-sentence (in medias res, the short-film rule: [Script Mag](https://scriptmag.com/features/write-direct-repeat-write-compelling-short-film-script)), it gives the room with no explanation, and its first image, the gavel on its block, is answered by the last card. The weak part is the next three lines, which spend about ten seconds on procedure:
- "Mr. Clerk. Where were we." is a hand-off with no information.
- "The indictment, my lord. The defendant has not yet heard it read." is exposition.
- "Then he will hear it now. The defendant will stand." is the order.
**[mine]** merge to: JUDGE "Mr. Clerk. Where were we." CLERK "The indictment, my lord. It has not been read." JUDGE "Then let him hear it. The defendant will stand." Saves about four seconds. Small plausibility note: in a real arraignment the indictment is read first, before the gallery is warned ([CPS](https://www.cps.gov.uk/victims-guide/victims-guide-first-hearing-crown-court-plea-and-trial-preparation-hearing)); the film's running session is drama, not procedure. Low priority.

### The counts
- "Count one. That on the night in question you murdered your wife, Venetia Halloran." Good: formal, one fact; the full name is a buried reveal (see Names below).
- "Count two. That on the same night you murdered Axon Wray, nineteen years of age." Strong: the age returns as Vee's "He's only a boy".
- "Count three. That you set fire to the house you shared with them, the said Venetia and Axon lying within." Strong: "lying within" is the court's cruelty.
- "Count four. That on the same night you took the lives of one hundred and forty-one innocent men and women of the Metanoia Institute, an establishment of the highest repute." Wrong for an indictment on purpose (adjectives, "highest repute", a changed verb), right for the theme: the court editorialises here only. Keep; direct the voice a shade warmer, an advocate and not a clerk. About 172 characters: must be split in subtitles.
- Consistency: count four says "the same night"; the older script and the nine-days idea differ. Pick one.

### The first plea
"You have heard the indictment and seen the exhibits. How do you plead?" then "Play the whole night first. Nothing cut." then "Let the record show that the recording is played in full." The second is the theme in five words; "Nothing cut." is the first time the word is spoken, so do not underline it. The third is the best court line: the judge turns a request into a ruling in the court's own idiom. **[mine, needs a legal ear]** Rule-of-completeness hook: "Let the record show that, in fairness, the recording is played in full." One added word and the court believes it is being fair.

### The kitchen
- "There you are. I'd nearly given your plate to Axon." Warm, funny, plants "There you are" and the plate. Keep.
- "She did. I gave it back. Mostly." Keep; "Mostly" is a button.
- "Your office rang. Twice. What did you tell them?" New information and irony: Axon asks because he has been told to find out. Keep.
- "I said no." The core. Keep; half a second of air before it.
- "They won't like that." No new information (the player knows). **[mine]** cut it, or give it a fact: "They don't take no."
- "Let them not like it. I'm done, Axon." Archaic phrasing. **[mine]** "Then they won't. I'm done, Axon."
- "...Go up and wash. I'll bring your plate." The best double meaning in the film: on replay "I'll bring your plate" is a woman buying time. Protect the silence before the first word. Missed plant: she says she will bring a plate; none is seen.

### The bedroom
- Vee: "They rang before you were home." Pays off "Your office rang. Twice." and changes it: the call was the order. Best returned line in the first reel.
- "Use it. Please. Use it." and "Don't make me do this slowly." Strong; the second is specific and vague at once.
- "They told me you'd come quietly." Strong subtext; "come quietly" is a police phrase and chimes with the court.
- Clyde's pleas: "Vee? Vee, what are you doing?", "Why? What did I do?", "Stop! Stop and listen to me!", "Why are you doing this?", "Make it stop. Please." They carry no new information; a silent man who will not strike her is the film's strongest image and five spoken pleas turn the silence into dialogue. **[mine]** keep "I won't. I won't hurt you." (the mechanic, once, in his voice) and "Eleven years. Was any of it real?" (Vee answers it at the end); cut the rest or replace with breath.
- Restraint is told three times: his spoken line, the HUD "He will not.", and in workprint mode the pencil notes. One telling is craft; three is a lecture. If workprint is the default, drop the pencil note.
- Axon: "Vee, get clear of him!" is staging as dialogue; fine. "You taught me this. Breathe out, you said." Excellent: history, a teacher, an instruction the player can use; planted and never paid. "You were a posting. Eleven years of a posting." Strong; "Eleven" now rhymes with "Eleven hours at that desk" (street, if built) and "Eleven years. Was any of it real?"; make the motif deliberate.
- Vee: "Clyde, no. He's my brother. He's only a boy." Carries the relationship and echoes "nineteen years of age". It contradicts the older documents (Axon as Clyde's brother). Decide and update.
- "I'm sorry, Clyde. I'm sorry!" The apology to the man he came to kill is the character in one line.
- "There you are." (after the "He raises it." card) Returned line, changed meaning: welcome at the table, recognition of the killer. The best use of the court's idea in the night, and it is not a court line. Same two words; warm in the kitchen, flat and low here.
- "We were the kind ones, Clyde." Good, odd, sad.
- "They'll send others. Don't be here when they come." The only plot summary; brief. Fine.
- "It wasn't all the posting. Some of it was only me." The best line; it answers "Eleven years. Was any of it real?". Give it the longest silence in the film.
- "I meant everything I said. Everything." Heard in the court's Exhibit 1 (ACDirector.cpp line 2744) and again in the night (line 3176). First hearing: ambiguous, even accusing. Second: the answer to "Some of it was only me." A returned court line that changes meaning.

### The roof, the fire and the record
- "Stay there. I mean it. Stay there." Good. "I'd have done it. You know I would." Honest.
- "So don't leave me for them to send again." Dense on first hearing (it means kill me or they will send me again). Test with a cold listener; **[mine]** fallback "Don't let them send me twice."
- "Clyde. Clyde, wait. I'll tell them you ran. I'll tell them anything you want." Heard in Exhibit 2 (line 2810) and the night (line 3303): a victim's plea in the court, a dying man offering to lie for his killer in the night. Works.
- "He laid them side by side. He left the door open." / "He did not run." / "They all wore the same face." The court's record in white type: state an action, not a meaning. Keep rare.

### The last plea and the last card
"The defendant will answer now. How do you plead?" "As charged." Gavel, title. The structure is right: the same question asked twice, deferred then answered; "now" cashes the deferral; the title answers the plea. The flaw: "As charged" is not a plea. The clerk asks "guilty" or "not guilty" ([CPS](https://www.cps.gov.uk/victims-guide/victims-guide-first-hearing-crown-court-plea-and-trial-preparation-hearing)); "guilty as charged" is a verdict. Options, **[mine]**:
- A. THE COURT: "Guilty, or not guilty?" THE ACCUSED: "As charged." He refuses the court's two words and answers with a third: he admits the facts and refuses the court's meaning. One clip. My pick.
- B. After "As charged.", THE COURT: "Let the record show a plea of not guilty." A refusal to plead is recorded as not guilty (secondary summaries of the Criminal Procedure Rules: [rule 3.32](https://legislation.gov.uk/uksi/2020/759/rule/3.32/made?view=plain)), so the court re-edits even his words: final cut, in one line. Stronger, riskier for tone; test with one reader.
- C. Leave it as stylised.

### The cards and the camera report
- "THE COURT'S CUT" then "THE DIRECTOR'S CUT": the best card pair. "He raises it.", "CUT", "P - PRINT IT": diegetic; keep.
- The camera report footer, "The court was shown one cut of this night. This one was yours.", is the kind of line the human objected to in the first draft ("That's the cut the court saw ... really?") now on the last screen; the struck-through takes already say it. **[mine]** replace with an echo of the court's line, "Recording played in full.", or cut it.

### Names as an edit
The court says "Venetia Halloran" and "Axon Wray"; the family says "Vee" and "Axon". The first "Vee" in the kitchen meets the court's formal name: a free, buried reveal. Do not explain it. **[mine]** list both on the report or credits, 1 to 2 hours.

### Where silence would do more
After "I said no." (half a second); around "Some of it was only me." (two to three seconds, room tone only, music already stopped); after "He did not run." (3.2 seconds already); in the bedroom between attack strings (breath and the parry as the soundtrack). The 0.6 seconds after count four is right.

### Returned lines: changes meaning, and does not
- Changes meaning (protect): "I meant everything I said. Everything."; "Clyde. Clyde, wait..."; "How do you plead?" (twice); "nineteen years of age" / "He's only a boy"; "Venetia" / "Vee"; "They rang before you were home"; "There you are".
- Does not change: the captions "COUNT ONE / MURDER" (labels); the camera report footer (restates instead of echoing).
- Underused: the plate, "Breathe out, you said.", the telephone (already at the fire).

### Cognitive load
The first two minutes carry a court, an accused, four counts, three exhibits and a request: already four chunks ([Cowan](https://www.cambridge.org/core/journals/behavioral-and-brain-sciences/article/magical-number-4-in-shortterm-memory-a-reconsideration-of-mental-storage-capacity/44023F1147D4A1D44BDC0AD226838496)). The night adds Vee, Axon, the office and the knife in ninety seconds. Keep to one new named fact per scene.


---

## B1. Works built on versions of one event, on re-editing and on footage: device, and why it worked or failed

### Takeaway
Two families: games where the player assembles the truth (Obra Dinn, Her Story, Telling Lies, Immortality, Edith Finch, Outer Wilds) and games where the player is inside the editing (Thirty Flights of Loving, Not For Broadcast, Superhot's replay, Katana Zero's interruptions). The jam's open ground is the second family plus a verdict: you edit by acting, and a court with final cut re-edits you. All names here are references only; nothing from them goes in the game.

### Cited Findings
- **Return of the Obra Dinn.** A watch revisits frozen death scenes; the player deduces names and fates; there is no questioning. IGF grand prize and narrative award (2019). The narrative came late; it began as design puzzles. — [Wikipedia](https://en.wikipedia.org/wiki/Return_of_the_Obra_Dinn), [PC Gamer](https://pcgamer.com/everything-changed-between-return-of-the-obra-dinns-demo-and-launch)
- **What Remains of Edith Finch.** Each family member's death is a vignette with its own mechanic; death is progression. Worked: variety inside one house. — [Game Developer](https://gamedeveloper.com/design/making-repeated-deaths-a-reward-in-i-what-remains-of-edith-finch-i-)
- **Her Story, Telling Lies, Immortality.** A footage database searched or scrubbed; "the level design is the video"; Immortality's match cut jumps between clips with a Moviola or Steenbeck feel. Worked: authenticity and the player as editor. Failed for some: weak guidance and endless re-scrubbing. — [Game Developer: Telling Lies](https://www.gamedeveloper.com/design/deep-dive-i-telling-lies-i---making-a-mechanic-out-of-scrubbing-video), [Unity blog](https://blog.unity.com/en/games/how-half-mermaid-designed-immortalitys-match-cut-mechanic), [Inverse](https://www.inverse.com/gaming/immortality-review-xbox-game-pass), [PC Gamer: Her Story](https://www.pcgamer.com/the-story-behind-her-story)
- **Outer Wilds.** The loop accumulates knowledge; the only carry-over is memory; knowledge is the only progression. — [Game Developer](https://www.gamedeveloper.com/design/live-die-repeat-how-i-outer-wilds-i-piques-curiosity-in-an-ambivalent-solar-system), [GamesRadar](https://www.gamesradar.com/the-making-of-outer-wilds)
- **Hades.** Each death is acknowledged and advances the story across runs: repetition is content. — [Game Developer](https://gamedeveloper.com/design/how-supergiant-weaves-narrative-rewards-into-i-hades-i-cycle-of-perpetual-death)
- **Thirty Flights of Loving** (about 13 minutes). Jump cuts and montage; the heist is never shown; montages were added because testers found the relationships unclear; one critic found the irony self-effacing. — [Wikipedia](https://en.wikipedia.org/wiki/Thirty_Flights_of_Loving), [PopMatters](https://www.popmatters.com/168999-thirty-flights-2495773778.html), [PC Gamer](https://pcgamer.com/thirty-flights-of-loving-does-more-with-story-in-13-minutes-than-most-games-do-in-13-hours)
- **Not For Broadcast.** The player is a vision mixer cutting between live cameras, bleeping and cutting away; choices carry political framing. Worked: editing is the mechanic. Weaker: the text interludes. — [PC Gamer](https://pcgamer.com/not-for-broadcast-review), [Game Developer](https://gamedeveloper.com/design/the-video-game-as-live-telecast-an-analogy)
- **Superhot.** End-of-level replay of the player's own run at real speed, with no time-stops, shareable; critics read it as the player seeing himself as a mastery machine (interpretive). — [AV Club](https://www.avclub.com/superhot-emulates-hollywood-fight-scenes-by-letting-you-1798186993), [Kill Screen](https://www.killscreen.com/superhot-and-the-unique-temporality-of-videogames/)
- **Katana Zero.** Timed dialogue the player can interrupt, with consequences ("people dislike being interrupted in real life"); letting a speaker finish often opens options. (My sources cover the dialogue only, not the replays.) — [Red Bull](https://www.redbull.com/int-en/katana-zero-developer-justin-stander-interview), [GameSpot](https://gamespot.com/articles/pax-east-2019-katana-zero-is-a-stylish-surprising-/1100-6465900/)
- **Rashomon-style patterns.** Contradictions must be about motive, agency or morality; later accounts can overshadow earlier ones; mechanics can be the unreliable narrator (Doki Doki Literature Club, Tales from the Borderlands). — [IF craft corpus](https://pvliesdonk.github.io/if-craft-corpus/corpus-docs/narrative-structure/rashomon_patterns), [DiGRA](https://dl.digra.org/index.php/dl/article/view/1084)
- **Double Indemnity** (the story is a confession spoken into a Dictaphone) and **Sunset Boulevard** (a dead narrator): film references for a story told from its end. — [Roger Ebert](https://www.rogerebert.com/reviews/great-movie-double-indemnity), [Bordwell](https://www.davidbordwell.net/blog/2015/08/24/dead-man-talking/)

### Inferences
- In these searches I found no other work that puts the player inside a scene a court has already shown in edited form and holds the shot past the cut. Closest: Superhot's replay and Immortality's match cut. Say "I found no other", not "first".
- Obra Dinn's strength (the player looks; nobody tells him) maps to the exhibits: a tight shot with one line; the night is the same room seen whole. The player must recognise the room.
- Thirty Flights' lesson: cut the middle of an action, not its meaning; if testers cannot tell who someone is to someone, add a beat (Vee's "He's my brother" does this).
- The retake is the game's Hades: each take is a death the story acknowledges, with a slate.

### Gaps
- The film Rashomon itself was not researched; Katana Zero's replay structure not sourced; Telling Lies and Immortality reception rests on launch-era reviews.

---

## B2. Restraint or refusal as the mechanic, and the no-fail catharsis

### Takeaway
Meaning lives in the verbs: a refusal reads only if it costs something. Brothers carries grief in the controls, Undertale makes sparing a puzzle, Spec Ops is argued over for whether its choice is real. No source analyses a cannot-fail finale directly; adjacent evidence says scripted failure can weigh more than mechanical failure and that a rule change at the climax can carry feeling.

### Cited Findings
- "Ludonarrative resonance": the match lives in the verbs the player performs, not in labels or cutscenes. — [Ludonarrative resonance](https://saschb2b.github.io/game-mechanics/concepts/ludonarrative-resonance)
- Brothers: A Tale of Two Sons carries grief in the controls; one commentator says the game "induces grief by paralysing one hand". Accounts of the designer's source experience conflict. — [Cambridge Good Death Centre](https://good-death.english.cam.ac.uk/reflections/a-touching-gesture-hand-movements-and-loss-in-videogames), [Game Informer](https://gameinformer.com/b/features/archive/2013/09/27/afterwords-brothers-a-tale-of-two-sons)
- Undertale: each fight a puzzle (Act menu) or outlasting until Mercy opens; sparing opens conversations; one critic: the pacifist route is celebrated partly because it is harder. — [PopMatters](https://popmatters.com/the-dark-side-of-pacifism-in-undertale-2495444729.html), [Kill Screen](https://www.killscreen.com/undertales-not-peaceful-it-pretends/)
- Spec Ops: The Line: "hates you, and it's reacting to you" (its writer); critics say the choice is thin (you can put the controller down). — [Game Developer](https://gamedeveloper.com/design/-em-spec-ops-the-line-em-hates-you), [Cyborgology](https://thesocietypages.org/cyborgology/2013/11/13/keep-walking-shooters-players-and-choice/)
- The Last of Us Part II's forced climax drew protest and self-sabotage in a study; Slay the Princess: constraint can add moral weight, but one player cared less when killing was forced. — [CMS paper](https://openaccess-api.cms-conferences.org/articles/download/978-1-958651-44-5_3), [Mechanics of Magic](https://mechanicsofmagic.com/2026/04/18/the-illusion-of-choice-how-constraint-gives-meaning-to-evil-in-slay-the-princess/)
- Designers' study: die-and-reset erases the event from the story; "narrative death" can weigh more than mechanical death. Try/fail essay: power fantasy is success after success; script sections where the character fails. — [ACM](https://dl.acm.org/doi/fullHtml/10.1145/3555858.3555868), [Game Developer: Try/Fail Cycles](https://www.gamedeveloper.com/design/try-fail-cycles)
- Hocking coined "ludonarrative dissonance" (blog, Oct 7, 2007) about a game whose play rewards self-interest and whose story asks for selflessness. — [Wikipedia](https://en.wikipedia.org/wiki/Ludonarrative_dissonance)

### Inferences
- "He will not strike her" is felt when (a) the attack input is live, (b) the refusal costs a take or a hit, (c) the parry is the skilled verb, and (d) the film never gives the player the release of striking her. The build's parry-only fight with the "He will not." readout is this class of device. The risk named by the Last of Us II study is forcing harm; the build does not.
- The vent earns its place if it is short (30 to 60 seconds), opens with a clear rule-change card, has a visible end, and comes after the player has been refused the same release for eight minutes. The contrast, not the freedom, is the catharsis. End on the cost (an empty hall, his breath), not the strike.
- A scripted failure counts: the take counter and the printed take are the game's "narrative death".

### Gaps
- No developer talk on a cannot-fail finale; Journey, Inside, NieR: Automata, Hotline Miami were not researched.

---

## B3. Director's cuts in real film history, and which ideas can be played

### Takeaway
"Director's cut" is mostly a marketing term for the director's preferred version. Versions differ in four ways: a restored scene, a removed voice-over, a changed ending, and a censored or studio-imposed ending. Restoration is not always improvement, and some footage is gone for good.

### Cited Findings
- Definition and history: an industry stage before the final cut; most directors lack final-cut privilege; The Wild Bunch (1974, the longer cut restored about 10 minutes cut for an R rating, now definitive); Aliens video release restored 20 minutes; Scott called the 2003 Alien "director's cut" a marketing choice; Jackson prefers "extended" and calls his theatrical cuts "definitive"; Snyder's Justice League is a four-hour version; Donner's Superman II used screen tests and footage because he never shot all of it; TV and censor cuts hurt Dune (1984). — [Wikipedia: Director's cut](https://en.wikipedia.org/wiki/Director%27s_cut)
- **The Magnificent Ambersons**: RKO cut about an hour (sources say roughly 43 to 50 minutes) while Welles was away and filmed a happier ending; the film ran 88 minutes; the cut negatives were destroyed; Welles's notes survive and a fan is reconstructing missing scenes by animation. — [Wikipedia](https://en.wikipedia.org/wiki/The_Magnificent_Ambersons_(film)), [KQED](https://www.kqed.org/arts/13931189/orson-welles-magnificent-ambersons-new-edit-brian-rose)
- **Touch of Evil**: Welles's 58-page memo after seeing the studio rough cut; in 1998 Rick Schmidlin and editor Walter Murch rebuilt the film around it; sources differ on how large the changes were. — [Little White Lies](https://lwlies.com/article/orson-welles-touch-of-evil-memo), [Film Threat](https://filmthreat.com/uncategorized/touch-of-evil-new-edits/)
- **Brazil**: Universal wanted a shorter, happier "Love Conquers All" cut (reported 94 minutes); Gilliam's cut ends with the hero's triumph existing only in his mind; he ran a Variety ad and the 132-minute cut was released; length figures vary. — [Slashfilm](https://www.slashfilm.com/814292/the-war-terry-gilliam-fought-over-the-ending-of-brazil), [Inverse](https://www.inverse.com/entertainment/brazil-4k-blu-ray-release-criterion)
- **Blade Runner**: 1982 added voice-over and a happy ending after test screenings; 1992 removed both and added the unicorn dream; 2007 Final Cut was the first version Scott fully controlled. — [Wikipedia: Versions of Blade Runner](https://en.wikipedia.org/wiki/Versions_of_Blade_Runner)
- **Apocalypse Now**: Redux (2001) restored the French plantation sequence; Final Cut (2019) runs about 20 minutes shorter than the 202-minute extended edition and drops the Playmates scene; critics split on the plantation scene; the original narration is a noir-style voice-over by Michael Herr. — [Roger Ebert (Redux)](https://www.rogerebert.com/festivals/new-cut-slows-flow-of-apocalypse), [Roger Ebert (Final Cut)](https://www.rogerebert.com:443/reviews/apocalypse-now-final-cut-movie-review-2019)
- **Scarface (1932)**: the Hays Office demanded a prologue condemning gangsters, the subtitle The Shame of a Nation and a harsher ending; an alternate ending was shot; modern prints use the original ending. — [Wikipedia](https://www.wikipedia.org/wiki/Scarface_(1932)), [Slashfilm](https://www.slashfilm.com/1941339/al-pacino-scarface-remake-banned-crime-movie)

### Inferences (which can be played)
1. **A studio's ending against the maker's** (Brazil, Blade Runner, Ambersons, Scarface): the court's verdict is the imposed ending; Clyde's last line refuses it. One line.
2. **Removed narration** (Blade Runner): the first reel is narrated by the court; the second has none, only dry room tone. A mix decision.
3. **A scene restored from the maker's memo** (Touch of Evil): a "restored" stamp on the first scene the court omitted.
4. **More footage is not a better cut** (the plantation scene; Jackson's own preference): the uncut night should feel tighter than the court's cut, not longer. Argues for cutting today, not adding.
5. **Lost footage** (Ambersons): the dream hall can be treated as a reconstruction of footage that does not exist (black and white, "cannot fail"): an interpretation that fits "the vent".
6. **Censor's cut** (Scarface): the rating card as a joke would break the tone; skip.
7. **"Director's cut" as a claim** (Scott on Alien): nobody has final cut over the truth; do not tell the player the night is objectively true.

### Gaps
- Ambersons, Touch of Evil and Brazil details are from secondary summaries; run lengths conflict. Donnie Darko, Das Boot, Kingdom of Heaven not researched.


---

## C1. Sources for the sections that rested on judgment

### C1a. Staging without lip-sync

#### Takeaway
The craft is shot choice: rear, profile, off-screen, silhouetted, over-the-shoulder and voice-over framing hide the mouth, and a voice-only relationship can carry a whole game. Sources are thin, mostly wikis and blogs.

#### Cited Findings
- With an off-screen or rear-facing speaker there are no mouth shapes to match; dubbing teams use this deliberately, and low-budget filmmakers who could not afford sync sound relied on it. — [TV Tropes: Filming for Easy Dub](https://tvtropes.org/pmwiki/pmwiki.php/Main/FilmingForEasyDub)
- A 2026 blog lists backlit or silhouetted speakers and partial occlusion as forgiving, says over-the-shoulder shots hide the face, warns that frontal close-ups and long uncut takes expose sync problems, and notes motivated voice-over (phone, radio, inner monologue) removes the mouth. (Weak source.) — [Medium](https://medium.com/@info_13818/lip-sync-that-doesnt-look-dubbed-what-works-in-2026-what-to-avoid-cbe3aa8c4242)
- A trope page warns that forcing a line off-screen in animation reads as cost-cutting unless the shot design planned for it. — [TV Tropes: Lip Lock](https://tvtropes.org/pmwiki/pmwiki.php/Main/LipLock)
- Firewatch: the other lead is voice-only for most of about six hours; the writer said a voice-only relationship needs actors with a specific skill set; silence was designed as a valid player response. — [GamesBeat](https://gamesbeat.com/?p=114178), [Edge preview](https://www.pressreader.com/australia/edge/20150409/281543699429475)

#### Inferences
- Mouths are a problem only when a face is large and frontal. In a free camera the player will find the frontal view, so: keep a speaker's face small in frame while a line plays; when the player's camera is on a face during a line, let the face be listening or in profile; put the strongest lines on a source with a motive (a telephone, the stair, a door, the judge off the bench).
- The court is easy: the judge in profile, the clerk off-screen (already so), the gallery as sound. Vee in the kitchen: her back at the stove for "There you are", her face only after the line.
- Cost 3 to 5 hours of camera and mark checks across the three most-looked-at lines. [Visuals]

#### Gaps
- No animation-studio or low-budget production guide found; no write-up on hiding mouths in AI-voiced projects.

### C1b. Courtroom wording

#### Takeaway
A real trial opens with arraignment: the clerk reads the indictment and asks for a plea of guilty or not guilty; evidence comes later. A count has a label (statement of offence) and particulars; declining to plead is recorded as not guilty. The rule of completeness is a real doctrine and is exactly the game's pivot.

#### Cited Findings
- A count has a statement of the offence (a short label in ordinary language) and particulars (the conduct alleged); the Durham jury-directions example reads "John and Mary, on the 26th day of March 2021, attempted to murder Bill." — [Criminal Procedure Rules 10.2](https://www.legislation.gov.uk/uksi/2020/759/article/10.2/made), [Durham University](https://www.dur.ac.uk/media/durham-university/research-/research-centres/criminal-law-amp-justice-centre-for/England-and-Wales-Jury-Directions.pdf)
- In England and Wales the clerk reads the indictment and asks the defendant to plead "guilty" or "not guilty" (arraignment, usually the first Crown Court hearing, minutes long); declining to plead is treated as not guilty unless he is unfit; a guilty plea must be entered personally. In the US arraignment is the open reading of the indictment and a call to plead. (Secondary summaries.) — [CPS](https://www.cps.gov.uk/victims-guide/victims-guide-first-hearing-crown-court-plea-and-trial-preparation-hearing), [Criminal Procedure Rules 3.32](https://legislation.gov.uk/uksi/2020/759/rule/3.32/made?view=plain), [J D Spicer](https://www.jdspicer.co.uk/site/blog/crime-fraud/what-happens-at-crown-court)
- Rule of completeness (US Federal Rule of Evidence 106): when a party offers part of a writing or recorded statement, an adverse party may require introduction at that time of any other part that "in fairness ought to be considered at the same time"; courts limit it to explanatory or relevant material. No UK equivalent confirmed here. — [Cornell LII: FRE 106](https://www.law.cornell.edu/rules/fre/rule_106), [Cornell LII: doctrine of completeness](https://www.law.cornell.edu/wex/doctrine_of_completeness)
- Courtroom drama craft: believability from procedure; tension from restraint and confinement (12 Angry Men); the final speech is where a long speech is expected. — [River Editor](https://rivereditor.com/guides/how-to-write-courtroom-trial-scenes-realistic-objections-2026), [Final Draft](https://blog.finaldraft.com/5-takeaways-the-trial-of-the-chicago-7-and-writing-to-heavy-hitting-an-ensemble), [Strand](https://strandmag.com/five-tips-writing-compelling-legal-thriller/)

#### Inferences
- "That on the night in question you murdered..." is an acceptable stylised particular. Two places a legal ear catches: the plea is asked after exhibits (real order: plea first, evidence later), and "As charged." is not a plea (A1 offers variants). Count four is advocacy, not particulars: keep it as the court's one editorial.
- Clyde's request has a real anchor: "Play the whole night first" is, in law, a request that the rest of a recording be heard in fairness.

#### Gaps
- No primary Crown Court practice direction; no UK authority for completeness; the game names no jurisdiction, so none is "right".

### C1c. Line counts, reading rates, subtitles

#### Takeaway
Players hold about four chunks; adults read about 240 words a minute silently; Netflix gives 42 characters a line, two lines and 20 characters a second; a script page is about a minute.

#### Cited Findings
- Cowan (2001): working memory holds about four chunks (2010 follow-up: 3 to 5); Miller's "seven" was a rough, rhetorical estimate; span varies by material (digits about 7, letters 6, words 5). — [Cowan 2001](https://www.cambridge.org/core/journals/behavioral-and-brain-sciences/article/magical-number-4-in-shortterm-memory-a-reconsideration-of-mental-storage-capacity/44023F1147D4A1D44BDC0AD226838496), [Cowan 2010](https://pmc.ncbi.nlm.nih.gov/articles/PMC2864034)
- Brysbaert (2019; 190 studies, 18,573 participants): adult silent reading 238 wpm non-fiction, 260 fiction; reading aloud 183 wpm. — [Brysbaert 2019](https://www.Gwern.net/doc/psychology/linguistics/2019-brysbaert.pdf), [BPS](https://www.bps.org.uk/research-digest/most-comprehensive-review-date-finds-average-persons-reading-speed-slower)
- Netflix English timed text: 42 characters a line, two lines at most, up to 20 characters a second for adults (17 for children); sound effects in lowercase square brackets; narration, off-screen narrators, inner monologue and electronic voices in italics; one ellipsis character; "--" for abrupt interruption; no em or en dashes. — [Netflix](https://partnerhelp.netflixstudios.com/hc/en-us/articles/217350977-English-Timed-Text-Style-Guide)
- Game accessibility guidance (secondary): name the speaker when the speaker changes; about 38 characters a line (IGDA); contrast at least 4.5:1; a player option for size and background box. — [IGDA](https://igda-gasig.org/how/game-accessibility-top-ten-se/), [80.lv](https://80.lv/articles/10-golden-rules-on-subtitles-for-games)
- Screenplay convention: about one page a minute; shorts follow setup, expansion, payoff; one split for a ten-page short is 1 to 2 pages setup, 4 to 5 confrontation, 2 to 3 crisis, 1 to 2 resolution; inciting incident on page one. (Practitioner blogs.) — [A. Devlin](https://adevlinwrites.substack.com/p/writing-the-10-minute-short-youve), [GL Coverage](https://glcoverage.com/2025/07/14/elements-of-a-great-short-script/), [Soundstripe](https://www.soundstripe.com/blogs/screenplay-structure)

#### Inferences
- Count four is about 172 characters by my count: 8.6 seconds of reading at 20 characters a second and over two lines of 42, so it must be split into at least two subtitles, for example "Count four. That on the same night you took the lives of" / "one hundred and forty-one innocent men and women" / "of the Metanoia Institute, an establishment of the highest repute." I did not check whether the subtitle code splits it.
- About 51 voiced lines of about seven words is roughly 360 words, 2 to 2.5 minutes of speech at 183 wpm: the right ratio for a nine-minute game (the rest is action and silence).

#### Gaps
- No listening-comprehension rate; no game-specific figure for how many facts a player holds.

### C1d. The rule of six, from the text or an excerpt

#### Takeaway
I could not obtain the book's text. The order (emotion, story, rhythm, eye trace, plane, space) is confirmed by several sources; the percentages are not in the page that carries Murch's own video, so treat them as a secondary gloss.

#### Cited Findings
- The six criteria in order, said by Murch in a video (from Max Chatfield) summarised by No Film School: emotion, story, rhythm, eye trace, the 180-degree rule, 3-D continuity of space; that page gives no percentages and only two quoted phrases ("have some idea of what's going on"; "assertive, but not obstructive"). — [No Film School: Murch in his own words](https://nofilmschool.com/2016/10/watch-walter-murch-names-six-editing-priorities)
- The 51/23/10/7/5/4 percentages appear in secondary blogs only, which say a higher criterion hides problems with lower ones, not the reverse; StudioBinder says only "over 50%" for emotion and quotes "visual music" and "emotional pulse" without citing the book. — [StudioBinder](https://www.studiobinder.com/blog/walter-murch-rule-of-six/), [No Film School](https://nofilmschool.com/2016/11/6-rules-good-cutting-according-oscar-winning-editor-walter-murch)
- Match on action: cut at the onset of a movement and continue it in the next shot; attention follows the motion so the edit point is lost; a study found match-action cuts were missed more often; Murch is cited (second-hand) as saying cuts hide in viewers' blinks. — [UAL paper](https://ualresearchonline.arts.ac.uk/id/eprint/21152/2/4592cb6f-bad6-4ef9-a488-be3cb33fee43.pdf), [Videomaker](https://www.videomaker.com/how-to/editing/editing-technique/what-are-match-cuts-and-how-are-they-used/)
- Murch's "Dense Clarity - Clear Density" (Transom Review): a soundtrack is balanced when built from a well-proportioned spread of "colors" from complementary parts of the spectrum. — [Designing Sound](https://designingsound.org/2009/10/15/walter-murch-special-womb-tone-and-dense-clarityclear-density/)

#### Inferences
- Use the order as a filter for each beat; never print the percentages. Place the held-frame "CUT" on the onset of a swing (match on action) so the shot change hides inside the movement. For the night's mix, one clear line, one or two supporting layers, the rest silent.

#### Gaps
- Murch's own wording and the percentages are unverified; "In the Blink of an Eye" text not found online.

### C1e. Noir and tone, titles, barks (compact)
- Noir: fatalism, flashback and voice-over, low-key light, moral ambiguity; scholars call it a mood or style rather than a genre; clichés parodied since the mid-1940s. — [Wikipedia: Film noir](https://en.wikipedia.org/wiki/Film_noir). Dead narrator and Dictaphone confession: [Bordwell](https://www.davidbordwell.net/blog/2015/08/24/dead-man-talking/), [Ebert](https://www.rogerebert.com/reviews/great-movie-double-indemnity). Inference: the game's best noir fit is the confession-as-recording; the verdict is known, so the tension is meaning, not result.
- Teen: "Content is generally suitable for ages 13 and up", may contain violence, "a small amount of blood", occasional harsh profanity; descriptors include "Intense Violence" ("graphic and realistic-looking depictions of physical conflict") and "Blood and Gore". — [ESRB](https://www.esrb.org/ratings-guide/). Implied killing sits comfortably inside it; which descriptor a board would apply is not knowable from the guide.
- Titles: Saul Bass on titles as "creating a climate for the story"; West Side Story's titles as prologue and epilogue. — [kottke](https://Kottke.org/tag/Saul%20Bass), [Criterion](https://www.criterion.com/current/posts/6937-credit-where-it-s-due-the-father-of-the-title-sequence). Inference: the court-card/director-card pair is the game's version.
- Barks: Valve's GDC 2012 talk (hundreds of world facts matched against thousands of lines; slides public but too large for me to read) — [GDC Vault](https://gdcvault.com/play/1015528/AI-driven-Dynamic-Dialog-through); Bastion's narrator reacts to actions with short lines — [GameSpot](https://www.gamespot.com/articles/kasavin-expounds-on-exposition/1100-6280807); Hades's dialogue is "basically a set of checks" ([GDC 2021](https://gdconf.com/news/dive-dialogue-hades-gdc-2021)); Katana Zero's interruptions carry social cost ([Red Bull](https://www.redbull.com/int-en/katana-zero-developer-justin-stander-interview)). Inference: the build already fires "I won't. I won't hurt you." after Vee finishes "Use it. Please. Use it." (ACDirector.cpp line 581); next is a ten-row fact table (early parry, exact parry, hit taken, take number) feeding four to six rotating director's notes, never the same twice running.


---

## D1. Structure, character, dialogue, narration, endings, motifs, irony, theory (item 3, as far as the budget reached)

### Takeaway
Suspense needs the audience to know more than the characters, and the game's structure (the verdict first) gives that. Status (Johnstone) is the best short-scene dialogue tool; setups need payoffs and a payoff without a setup feels cheap; narration earns its place only if the story still works without it. Much of this section is craft knowledge I could not source: marked.

### Cited Findings
- Hitchcock to Truffaut (1962): a bomb the audience knows about, with the clock at quarter to one, sustains tension; an unannounced explosion gives seconds of shock; the exception is a twist, where surprise is the point. — [No Film School](https://nofilmschool.com/alfred-hitchcock-and-francois-truffaut-explain-surprise-vs-suspense), [Futility Closet](https://www.futilitycloset.com/2023/12/20/hitchcocks-bomb-theory/)
- Johnstone's Impro: status shifts constantly in ordinary exchange and is noticed mostly in conflict; one can play high or low status regardless of real standing; emphasising the status transaction in a dialogue helps find motives. (Secondary summaries.) — [Medium: How Stories Work](https://medium.com/howstorieswork/how-stories-work-part-3-status-1cbfa6c70ab0), [James Clear](https://jamesclear.com/book-summaries/impro)
- Setup and payoff: a payoff without a setup feels cheap; a setup without a payoff is an unfired Chekhov's gun; the "gun" can be a trait, rule or piece of information; in a short a setup can pay off within one scene. — [StudioBinder](https://www.studiobinder.com/blog/chekhovs-gun/), [Final Draft](https://www.finaldraft.com/blog/how-to-put-setups-and-payoffs-in-your-scripts), [Backstage](https://www.backstage.com/magazine/article/chekhovs-gun-explained-examples-75529/)
- Voice-over: McKee's test is to strip it out and ask whether the story is still well told; he allows "counterpoint" narration that comments on or undercuts the image; it works for transitions and montage and fails as a patch for what the writer cannot dramatise. (Secondary summaries.) — [Final Draft: When narration works](https://www.finaldraft.com/blog/when-narration-works), [Network ISA](https://networkisa.org/articles/view/how-screenwriters-can-successfully-use-voice-over-narration)
- Environmental storytelling (Don Carson): players should know where they are within about 15 seconds; cause-and-effect vignettes imply past events; a single lit prop can outperform a crowded room. — [Game Developer](https://www.gamedeveloper.com/design/environmental-storytelling-creating-immersive-3d-worlds-using-lessons-learned-from-the-theme-park-industry)
- Endings of short narrative games: critics say Gone Home's ending does not feel like a game ending because it reads like a film; games spend attention on hooks and then rush endings; a short game usually centres on one event with a beginning, body and conclusion. — [Game Wisdom](https://game-wisdom.com/critical/home-away-from-home-gone-home), [Game Developer: Reading the end of Firewatch](https://www.gamedeveloper.com/design/reading-the-end-of-firewatch)

### Inferences (mine; no source)
- Five beats for nine minutes: verdict as hook (0:00 to 1:30); the refusal and home (to 3:00); the midpoint turn, Vee's knife (to 5:00); the brother and the roof (to 7:00); the vent and the plea (to 9:00). Each plants what the next cashes.
- Plants already in the lines: "There you are", "Eleven hours / Eleven years", "plate", "rang", "nineteen years of age" / "only a boy", "Venetia" / "Vee". Unfired: the plate (promised, never seen) and "Breathe out, you said."
- Character in a line each (want, wound, contradiction): Clyde wants to come home and stop being the man he was, but his only tool is the one he refuses; Vee wants him safe, was a posting, and attacks to protect; Axon wants approval from the man who taught him and apologises as he fires.
- Status: Axon is low-status warm in the kitchen, high-status with a gun in the bedroom (the reversal is the scene); Vee holds high status by asking to be killed, and Clyde loses it by refusing.
- Antagonist with a case: the office has no face; its case is that Clyde is a liability; the court is its mouthpiece. Do not add an on-screen villain today.
- Narration: the court's white-type record ("He laid them side by side.") passes McKee's test because it states an action and not a meaning; keep it rare. Voice-over that explains an image kills a scene.
- Endings: the verdict is known, so the open question is meaning; the echo of the first image (the gavel) is the right last image; a post-credits beat is unnecessary, a silence is enough.
- Choice without branching: the one real choice is to refuse; every attack not made is a choice made visible. No branching needed.

### Gaps
- No book-level craft source (McKee's text, Truby, Field), no source on motif systems in shorts, none on post-credits beats or "choice without branching".

---

## D2. Synthetic speech in depth, from the tool's documentation

### Takeaway
Punctuation and capitals are the main controls; bracketed tags give explicit direction but can be spoken or read as sound effects; newer models drop the break tag; the stability setting trades consistency for tag responsiveness; generate several takes and assemble in an editor. The project's `gen_voices.py` already uses tags such as "[quietly, to himself]".

### Cited Findings
- `<break time="x.xs" />` gives pauses up to 3 seconds but v3 and v4 do not support it; dashes give short pauses and ellipses hesitation (less consistent); speed 0.7 to 1.2; capitals add emphasis. — [ElevenLabs best practices](https://elevenlabs.io/docs/overview/capabilities/text-to-speech/best-practices)
- A tag "can be read as a sound effect instead of a delivery cue", so describe the voice quality (for example `[low, gravelly voice]`); stack only tags that suit the voice; the model may speak guidance text, so remove it in post; generate multiple takes and pick; write script-style prompts; assemble speech and effects in an editor. — same page
- v3: the stability slider is the most important setting; Creative is expressive but prone to hallucination, Natural is the safer middle, Robust is consistent but less responsive to tags; tags guide, they do not command; unofficial guides disagree on whether to raise or lower stability when tags are ignored, so test. — [Prompting Eleven v3](https://cdntest.elevenlabs.io/docs/best-practices/prompting), [Runware guide](https://runware.ai/docs/models/elevenlabs-v3/guides/directing-with-audio-tags)
- Pronunciation: IPA between slashes in v4; alias tags; respelling; pronunciation dictionaries (case-sensitive, first match wins); expand abbreviations such as "Dr." — same best-practices page.

### Inferences
- Audit all 51 clips on headphones for a spoken "quietly" or similar leaked direction. 1 hour.
- Lines that carry a return ("There you are.") should be generated twice with different tags in one voice and compared.
- Post-processing (my knowledge, unsourced): trim the breath before a line to the shot's need; add a short room impulse (court long and cold, kitchen short and dry); regenerate rather than pitch-shift to fix a mood; splice at a breath, never mid-word.

### Gaps
- Stability and style slider documentation for the specific model in use was not read; the project's actual model setting is unknown to me.

---

## D3. Ethics and reception of AI-made voices and writing, 2025 to 2026

### Takeaway
Players are wary of generative AI, voice is where the argument is loudest, and the evidence that disclosure helps is mixed. In a jam about AI-made work the judges are a different audience, but per-asset disclosure is still the honest course and fits Glass Box.

### Cited Findings
- Arc Raiders: AI voices were criticised as bland and rushed (Eurogamer scored it 2 of 5 and singled out the voices); the studio said the voices were licensed from actors who agreed, and in March 2026 its CEO said some lines were re-recorded with real voices. — [AI and Games](https://www.aiandgames.com/p/arc-raiders-and-the-ethical-use-of), [GamesRadar](https://www.gamesradar.com/games/third-person-shooter/arc-raiders-had-to-use-ai-voices-dev-insists-because-real-voice-actors-would-just-go-crazy-if-they-had-to-read-all-of-that-and-get-paid-for-doing-it/), [Yahoo](https://www.yahoo.com/entertainment/articles/really-fair-criticism-arc-raiders-175520572.html)
- SAG-AFTRA's January 2024 Replica Studios deal drew a members' backlash; the 2025 video-game strike's main sticking point was generative AI terms; I found no outcome. — [GameSpot](https://www.gamespot.com/articles/sag-aftra-releases-full-terms-of-ai-voice-agreement-after-backlash-from-members/1100-6520255/), [Variety](https://variety.com/2025/biz/news/sag-aftra-video-game-strike-picket-1236328677)
- GameDiscoverCo's survey of about 3,800 Steam players (late June to early July 2026): about 43% no problem with AI in games, 31% negative, 8% would never buy; 89.1% would check or glance at a disclosure. Quantic Foundry (late 2025, about 1,800 gamers): 85% below neutral toward generative AI. A study of 508,192 Steam reviews: games that disclose generative AI have lower recommendation rates. No voice-specific survey found. — [XDA](https://www.xda-developers.com/dislike-ai-content-in-your-games-68-of-steam-users-disagree-with-you-says-survey/), [Sulka Haro](https://fragwyz.substack.com/p/half-of-new-steam-games-now-disclose), [arXiv 2608.11539](https://arxiv.org/abs/2608.11539)
- Memory, not sourced here: in late 2025 the Indie Game Awards withdrew awards from a well-known game over generative AI. Unverified: check before citing.

### Inferences
- The reception risk is quality, not provenance (Arc Raiders was faulted for bland delivery). The court's voice is praised: say which tool and how it was directed, in the dev log.
- Disclose per asset (voices: tool, voice, whether licensed or generated); do not clone a real person's voice.

### Gaps
- No outcome of the SAG-AFTRA 2025 negotiation; no voice-specific data; the Indie Game Awards item unverified.

---

## E. Two ranked lists

Costs are doubled, in hours (m = minutes). "Freeze" is today 18:00 local. Every item is mine; the section behind each is named. No item needs new machinery.

### The ten most valuable small changes (under about 90 minutes each)
1. **State the restraint once.** Keep Clyde's "I won't. I won't hurt you." and the HUD "He will not."; drop the workprint pencil note if that mode is the default. 15 m. [Gameplay, Theme] (A1)
2. **Trim Clyde's bedroom pleas** to "I won't. I won't hurt you." and "Eleven years. Was any of it real?"; let breath take the rest. 30 m. [Audio, Fun] (A1)
3. **Give "Some of it was only me." its silence**: music already stopped, two to three seconds of room tone either side. 20 m. [Audio] (A1)
4. **Make "There you are." a deliberate return**: warm in the kitchen, flat in the bedroom; generate twice with different tags and compare. 45 m. [Audio, Theme] (A1, D2)
5. **Replace the camera report footer** with "Recording played in full." or cut it. 10 m. [Theme] (A1)
6. **Fix the last question**: "Guilty, or not guilty?" then "As charged." (variant A). 30 m with one clip. [Theme, Audio] (A1, C1b)
7. **Settle continuity**: Axon is Vee's brother (build) or Clyde's (older documents); count four "same night" or nine days; update the documents. 20 m. [Theme] (A0, A1)
8. **Subtitle pass to the Netflix limits**: 42 characters, two lines, 20 characters a second; split count four; single ellipsis character; "--" for cut-off lines; speaker names on change. 60 to 90 m. [Audio, polish] (C1c)
9. **Audit all 51 clips for leaked direction text.** 60 m. [Audio] (D2)
10. **Cut or sharpen the kitchen's weak lines**: drop "They won't like that."; "Then they won't. I'm done, Axon." 30 m with re-voicing. [Fun] (A1)

### The ten most valuable larger changes (over 90 minutes; the first five could fit before the freeze)
1. **J and L cuts on every court-to-night transition**: the judge's "Let the record show..." carries over the first frames of the kitchen (L); the kitchen's room tone starts before the picture (J). 2 to 3 h. [Audio, Theme] (pass one, section 2)
2. **Take notes that teach**: four to six short director's notes keyed to early or late (the HUD already measures it), never repeated back to back. 3 to 5 h. [Fun, Gameplay, Audio] (C1e)
3. **Remove the court's voice from the night**: reel one narrated by the court with long reverb; reel two only dry room tone; the court returns for the plea. A mix decision. 3 to 4 h. [Audio, Theme] (B3)
4. **Stage the three most-looked-at lines for no lip-sync**: Vee's back at the stove, the judge in profile, Axon in silhouette at the door. 3 to 5 h. [Visuals] (C1a)
5. **Names as an edit**: report or credits list the court's names beside the family's. 2 to 3 h. [Theme] (A1)
6. **The plate returns** (kitchen, stair, bedside, fire): a scripted prop. 4 to 8 h; unlikely before the freeze. [Visuals, Theme] (A1, D1)
7. **"Breathe out, you said." paid off on the roof** as the cue for the bullet cut. 4 to 6 h. [Gameplay, Audio, Theme] (A1)
8. **A timecode that keeps running past where the court cut.** 4 to 8 h. [Theme, Ambition] (B1)
9. **Refuse the cut**: in the first replay in the night the shot does not end until the player waits or acts. 6 to 10 h; not for today. [Gameplay, Ambition] (B1, B3)
10. **Final-cut ending** (variant B): the court records a not-guilty plea over "As charged". 3 to 4 h with a tone test. [Theme, Ambition] (A1, B3)

Too large for today, noted so nobody reaches for them: a Superhot-style replay of the player's bedroom fight re-edited by the court so a parry looks like a stab; a systemic bark table for the roof duel; an interruption mechanic keyed to the court.

---

## F. What I could and could not source (Pass 2)

Read in full (Pass 2 and earlier): SCRIPT.md, the storyboard, the lines and cards in ACSoundBank.cpp, ACDirector.cpp, ACHUD.cpp, ACGameMode.cpp, gen_voices.py (read-only); Wikipedia's Director's cut page and the first 100,000 characters of its Film noir page; the Netflix timed-text guide; the ESRB ratings guide; Don Carson's essay; the ElevenLabs best-practice page; No Film School's Murch video page.
From search summaries only: everything else (Murch second-hand, Crown Court procedure, FRE 106, Cowan, Brysbaert, Valve, Hades, Bastion, Katana Zero, Firewatch, Edith Finch, the film-history cases other than Director's cut, AI-voice reception data, voice-over, Chekhov's gun, ElevenLabs v3).
Not found: Murch's own text and the percentages in his words; a developer talk on a cannot-fail finale; staging-without-lip-sync guidance beyond wikis and blogs; a UK authority for completeness; the SAG-AFTRA 2025 outcome; voice-specific player data; a book-level screenwriting source; Ruskin's slides (over the fetch size limit); the Indie Game Awards item (memory).
Items of the coordinator's list not reached: a dedicated source on how Rashomon-style films (the film itself) handle the second telling; film-studies sources on dramatic irony beyond Hitchcock; interactive-narrative theory beyond Hocking (Murray, Jenkins, "player as accomplice" beyond Spec Ops); sound and music as narration beyond Murch's dense-clarity essay; breadth on short-narrative-game endings (only Gone Home and Firewatch); credits as story beyond Saul Bass; Teen-rating guidance beyond the ESRB descriptors page. Not played, not run: the build.
