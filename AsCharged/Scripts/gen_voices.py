"""Every voice in the game: the script's spoken lines (SCRIPT.md) and each fighter's grunts, in the fighter's own voice.

  python AsCharged/Scripts/gen_voices.py [--only vo_k_there,gr_vee_hurt_1] [--dry-run] [--remaster]

One fal job per line (ElevenLabs speech v4, $0.08 per 1000 characters; the gallery's reactions are sound effects at
$0.002 a second), one attempt each: a line that exists is never generated again. Conversion and mastering are
gen_sounds.py's own (mono 48 kHz, trimmed, speech to -19 LUFS, no peak over -1 dBFS); WAVs go to AsCharged/SourceAudio.
Voices are the engine's stock presets, chosen by description only (no real person is named or imitated).
Grunts are spoken in the same voice as the lines, with an audio tag for the delivery. Written during the jam (2026-11-13).
"""
import argparse
import glob
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gen_sounds as gs  # noqa: E402

# Cast. The court keeps the voice the human praised on Nov 12; Clyde keeps the voice of "As charged".
COURT, CLERK, CLYDE, VEE, AXON, FACELESS = "Bill", "George", "Brian", "Sarah", "Liam", "Callum"
STEADY, LIVE, RAW = 0.7, 0.45, 0.3   # stability: the court steady, the family alive, the grunts loose
# Nov 13, about 16:30: the human heard three takes of "Don't be here when they come" (0.45 with a short tag, 0.25, 0.15 with a
# fuller direction and a gasp) and chose the last: "3 is great". The family's lines are remade that way; the first
# takes are kept in generated/fal/<line>_v1_flat.
DIRECTED = 0.15

# name: (voice, stability, where in the game, text)
LINES = {
    # 2. The court, mid-session.
    "vo_c_cleared": (COURT, STEADY, "first words: the court losing patience", "...and if the gallery cannot be quiet, the gallery will be cleared."),
    "vo_c_where": (COURT, STEADY, "the murmur drops away", "Mr. Clerk. Where were we."),
    "vo_clerk_read": (CLERK, STEADY, "the clerk, off", "The indictment, my lord. The defendant has not yet heard it read."),
    "vo_c_stand": (COURT, STEADY, "the dock: he rises", "Then he will hear it now. The defendant will stand."),
    "vo_c_remain": (COURT, STEADY, "before the counts", "The defendant will remain standing while the indictment is read."),
    "vo_c_count1": (COURT, STEADY, "count one", "Count one. That on the night in question you murdered your wife, Venetia Halloran."),
    "vo_c_count2": (COURT, STEADY, "count two", "Count two. That on the same night you murdered Axon Wray, nineteen years of age."),
    "vo_c_count3": (COURT, STEADY, "count three", "Count three. That you set fire to the house you shared with them, the said Venetia and Axon lying within."),
    # Count four as written ("...you murdered one hundred and fourteen persons", and again with "unlawfully killed") was
    # refused twice by the service's content checker (violence). The game keeps the court's Nov 12 line, vo_count4:
    # "Count four. The murder of one hundred and fourteen others."
    # Nov 14 evening, his line, refined: the firm's good name said with a straight face
    "vo_c_count4": (COURT, STEADY, "count four", "Count four. That on the same night you took the lives of one hundred and forty-one innocent men and women of the Metanoia Institute, an establishment of the highest repute."),
    # 3. The plea, deferred.
    "vo_c_plead1": (COURT, STEADY, "the plea asked", "You have heard the indictment and seen the exhibits. How do you plead?"),
    "vo_clyde_whole": (CLYDE, DIRECTED, "his request: the Director's Cut", "[quiet, certain, a man who has decided] Play the whole night first. [beat] Nothing cut."),
    "vo_c_record": (COURT, STEADY, "the recording played in full", "Let the record show that the recording is played in full."),
    # 4. The kitchen.
    "vo_k_there": (VEE, DIRECTED, "kitchen: he comes in", "[warm, teasing, relieved he is home] There you are. I'd nearly given your plate to Axon."),
    "vo_k_mostly": (AXON, DIRECTED, "kitchen", "[mouth half full, grinning] She did. [chuckles] I gave it back. Mostly."),
    "vo_k_rang": (AXON, DIRECTED, "kitchen: at the table", "[the grin gone, low, careful] Your office rang. Twice. What did you tell them?"),
    # The 114 (lane/charge): his family's first take of his entrance was two quiet lines (vo_hall_house said itself twice,
    # vo_hall_handler he did not want); both retired at 23:30, superseded by vo_hall_scream below.
    # His play (Nov 14, 23:20): "he should scream it when he does so everyone is immediately hostile"; the first take of
    # "You put her in my house" said it twice and quietly. And in the fight: "I loved her!", "You animals!", "What
    # haven't I done for you!!", "Why me" ... his examples, and their kin from the script (Vee's eleven years, Axon).
    "vo_hall_scream": (CLYDE, DIRECTED, "the 114: he walks in and the whole hall turns", "[screaming with rage, voice tearing, said once] YOU PUT HER IN MY HOUSE!"),
    "gr_clyde_bark_1": (CLYDE, DIRECTED, "the 114: in the fight", "[screaming, voice breaking] I loved her!"),
    "gr_clyde_bark_2": (CLYDE, DIRECTED, "the 114: in the fight", "[roaring in fury] You animals!"),
    "gr_clyde_bark_3": (CLYDE, DIRECTED, "the 114: in the fight", "[screaming, betrayed, out of breath] What haven't I done for you?!"),
    "gr_clyde_bark_4": (CLYDE, DIRECTED, "the 114: in the fight", "[howling, anguished] Why me?!"),
    "gr_clyde_bark_5": (CLYDE, DIRECTED, "the 114: in the fight", "[raging, spitting the words] Eleven years!"),
    "gr_clyde_bark_6": (CLYDE, DIRECTED, "the 114: in the fight", "[screaming] She was my wife!"),
    "gr_clyde_bark_7": (CLYDE, DIRECTED, "the 114: in the fight", "[roaring] Look at me!"),
    "gr_clyde_bark_8": (CLYDE, DIRECTED, "the 114: in the fight", "[snarling, breathing hard] Who's next?!"),
    "gr_clyde_bark_9": (CLYDE, DIRECTED, "the 114: in the fight", "[screaming, voice cracking] You took everything!"),
    "gr_clyde_bark_10": (CLYDE, DIRECTED, "the 114: in the fight", "[sobbing with rage] He was my brother!"),
    # The firm, as he comes through them (his ask: "call security, who is this, not me not me not me"): alarm, orders and
    # panic, in five stock voices that are no one else's in the film (men and women, by the body).
    "gr_firm_m1_1": ("Callum", RAW, "the 114: the firm", "[shouting, alarmed] Call security!"),
    "gr_firm_m1_2": ("Callum", RAW, "the 114: the firm", "[confused and alarmed] Who is this?!"),
    "gr_firm_m1_3": ("Callum", RAW, "the 114: the firm", "[angry, commanding] Take him down!"),
    "gr_firm_m1_4": ("Callum", RAW, "the 114: the firm", "[panicked, backing away] Not me, not me, not me!"),
    "gr_firm_m2_1": ("Eric", RAW, "the 114: the firm", "[panicked shouting] Stop him! Somebody stop him!"),
    "gr_firm_m2_2": ("Eric", RAW, "the 114: the firm", "[shouting] Somebody grab him!"),
    "gr_firm_m2_3": ("Eric", RAW, "the 114: the firm", "[shouting] Get the doors!"),
    "gr_firm_m2_4": ("Eric", RAW, "the 114: the firm", "[panicked] Not me! Not me!"),
    "gr_firm_m3_1": ("Daniel", RAW, "the 114: the firm", "[screaming] He's got a blade!"),
    "gr_firm_m3_2": ("Daniel", RAW, "the 114: the firm", "[panicked] Where's security?!"),
    "gr_firm_m3_3": ("Daniel", RAW, "the 114: the firm", "[terrified] Run!"),
    "gr_firm_m3_4": ("Daniel", RAW, "the 114: the firm", "[shouting, outraged] Who let him in?!"),
    "gr_firm_f1_1": ("Jessica", RAW, "the 114: the firm", "[shouting, alarmed] Call security!"),
    "gr_firm_f1_2": ("Jessica", RAW, "the 114: the firm", "[frightened] Who is he?!"),
    "gr_firm_f1_3": ("Jessica", RAW, "the 114: the firm", "[panicked] Not me, not me, not me!"),
    "gr_firm_f1_4": ("Jessica", RAW, "the 114: the firm", "[shouting] Somebody stop him!"),
    "gr_firm_f2_1": ("Alice", RAW, "the 114: the firm", "[terrified] Run!"),
    "gr_firm_f2_2": ("Alice", RAW, "the 114: the firm", "[screaming] He's got a blade!"),
    "gr_firm_f2_3": ("Alice", RAW, "the 114: the firm", "[shouting] Get away from him!"),
    "gr_firm_f2_4": ("Alice", RAW, "the 114: the firm", "[panicked] Security! Help!"),
    # His play of the 141 (Nov 15, 02:10): "maybe Clyde laughs a little here and there, let's further hammer in the
    # madness"; and "I need some death sounds as well, like sounds of people dying" (the firm, in their own five voices).
    "gr_clyde_laugh_1": (CLYDE, DIRECTED, "the 141: after a run of them", "[laughing, unhinged, breathless, short] Ha... haha... hahaha!"),
    "gr_clyde_laugh_2": (CLYDE, DIRECTED, "the 141: after a run of them", "[a low broken laugh that turns into a snarl] Heh... heh heh..."),
    "gr_clyde_laugh_3": (CLYDE, DIRECTED, "the 141: after a run of them", "[manic laughter, out of breath, wild] Hahaha! Haha!"),
    "gr_firm_m1_die_1": ("Callum", RAW, "the 141: the firm, cut down", "[a short sharp cry of pain, cut off] Agh-!"),
    "gr_firm_m1_die_2": ("Callum", RAW, "the 141: the firm, cut down", "[a choked gasp and a groan] Hhk... uhh."),
    "gr_firm_m2_die_1": ("Eric", RAW, "the 141: the firm, cut down", "[a strangled cry] Nngh-!"),
    "gr_firm_m2_die_2": ("Eric", RAW, "the 141: the firm, cut down", "[a winded grunt, falling] Oof... ugh."),
    "gr_firm_m3_die_1": ("Daniel", RAW, "the 141: the firm, cut down", "[a short yell of pain] Argh!"),
    "gr_firm_m3_die_2": ("Daniel", RAW, "the 141: the firm, cut down", "[a breathy gasp, fading] Ahh..."),
    "gr_firm_f1_die_1": ("Jessica", RAW, "the 141: the firm, cut down", "[a short scream, cut off] Ah-!"),
    "gr_firm_f1_die_2": ("Jessica", RAW, "the 141: the firm, cut down", "[a short pained yelp] Ah!"),
    "gr_firm_f2_die_1": ("Alice", RAW, "the 141: the firm, cut down", "[a sharp cry] Aah!"),
    "gr_firm_f2_die_2": ("Alice", RAW, "the 141: the firm, cut down", "[a choked gasp] Hhh-!"),
    "vo_k_no": (CLYDE, DIRECTED, "kitchen", "[flat, tired, final] I said no."),
    "vo_k_nobody": (AXON, DIRECTED, "kitchen", "[quiet, worried for him] They won't like that."),
    "vo_k_first": (CLYDE, DIRECTED, "kitchen", "[gentle, tired, final] Let them not like it. I'm done, Axon."),
    "vo_k_wash": (VEE, DIRECTED, "kitchen: she sends him up", "[a long pause, her voice too bright, hiding something] ...Go up and wash. I'll bring your plate."),
    # The bedroom.
    "vo_b_rang": (VEE, DIRECTED, "bedroom: she comes up with a knife", "[quietly, voice shaking, holding back tears] They rang before you were home."),
    "vo_b_useit": (VEE, DIRECTED, "the first fight, as she presses", "[pleading, breaking, crying] Use it. [sob] Please. Use it."),
    "vo_b_slowly": (VEE, DIRECTED, "the first fight, later", "[through tears, desperate] Don't make me do this slowly."),
    "vo_b_clear": (AXON, DIRECTED, "Axon at the door, pistol up", "[shouting, panicked] Vee, get clear of him!"),
    "vo_b_breathe": (AXON, DIRECTED, "the second fight", "[steadying himself, voice trembling, bitter] You taught me this. [exhales] Breathe out, you said."),
    "vo_b_walks": (AXON, DIRECTED, "the second fight", "[angry, close to tears] Nobody walks. You know nobody walks."),
    "vo_b_posting": (VEE, DIRECTED, "the second fight", "[bitter, heartbroken, almost laughing] You were a posting. Eleven years of a posting."),
    "vo_b_thereyou": (VEE, DIRECTED, "he raises it", "[softly, sadly, as if she recognises him at last] There you are."),
    "vo_b_better": (VEE, DIRECTED, "the third fight", "[breathless, warning him, afraid for him] They'll send others. Better than us."),
    "vo_v_dontbe": (VEE, DIRECTED, "she is down", "[dying, whispering through tears] They'll send others. [gasps] Don't... be here when they come."),
    "vo_v_onlyme": (VEE, DIRECTED, "she is down: her last words", "[dying, barely a whisper, tender] It wasn't all the posting. [weak breath] Some of it was only me."),
    # The roof.
    # The record, read into the court by the clerk (Nov 13: it was white type only; the human wants every line voiced).
    "vo_rec_side": (CLERK, 0.5, "the fire: the record", "[reading into the record, quiet, without feeling] He laid them side by side. He left the door open."),
    "vo_rec_run": (CLERK, 0.5, "the fire: the record", "[reading into the record, a short pause before it] He did not run."),
    "vo_rec_face": (CLERK, 0.5, "the last charge: the record", "[reading into the record, low, almost to himself] They all wore the same face."),
    # The court's exhibits: what each says in the cut the court is shown (Nov 13, the human: "you should hear their final
    # words... Vee saying she meant it... Axon trying to weasel his way out").
    "vo_x_vee_meant": (VEE, DIRECTED, "exhibit 1: on her knees", "[on her knees, crying, desperate for him to believe her] I meant everything I said. [sob] Everything."),
    "vo_x_axon_wait": (AXON, DIRECTED, "exhibit 2: backed to the edge", "[backing away, breathless, wheedling, talking fast] Clyde. Clyde, wait. [nervous laugh] I'll tell them you ran. I'll tell them anything you want."),
    "vo_b_quietly": (AXON, DIRECTED, "the second fight", "[steadying the pistol, voice shaking, nineteen and scared] They told me you'd come quietly."),
    "vo_b_baby": (VEE, DIRECTED, "Axon at the door: she pleads for her brother", "[terrified, pleading, breaking] Clyde, no. He's my brother. [sob] He's our baby."),
    "vo_b_sorry": (AXON, DIRECTED, "Axon flees up the stairs: sorry to the man he came to kill", "[panicked, running away, voice cracking, ashamed] I'm sorry, Clyde. I'm sorry!"),
    # The take said it twice; he liked the first: AsCharged/SourceAudio/vo_ascharged2.wav is cut at 2.0 s by hand (Nov 13).
    # The bedroom fight as an argument (his note 24, Nov 13 night; Handoff/words/FIGHT_LINES.md, tightened): Clyde never
    # strikes and says why; Vee is silent for his first two questions; Axon's entrance breaks him.
    "vo_f_vee": (CLYDE, DIRECTED, "her first blow met", "[shocked, catching her wrist, not understanding] Vee? Vee, what are you doing?"),
    "vo_f_why": (CLYDE, DIRECTED, "her second blow", "[pleading, afraid] Why? What did I do?"),
    "vo_f_stop": (CLYDE, DIRECTED, "her third blow, she still says nothing", "[shouting, desperate] Stop! Stop and listen to me!"),
    "vo_f_wont": (CLYDE, DIRECTED, "after 'Use it. Please. Use it.'", "[hoarse, refusing] I won't. I won't hurt you."),
    "vo_f_doing": (CLYDE, DIRECTED, "after 'Don't make me do this slowly.'", "[breaking] Why are you doing this?"),
    "vo_f_stopit": (CLYDE, DIRECTED, "a blow taken late in the first fight", "[grief, almost a whisper] Make it stop. [breath] Please."),
    "vo_f_notyou": (CLYDE, DIRECTED, "Axon at the door", "[disbelief, breaking] No. No, no, no. [beat] Not you too."),
    "vo_f_real": (CLYDE, DIRECTED, "after 'You were a posting.'", "[hollow] Eleven years. [beat] Was any of it real?"),
    "vo_f_forgive": (CLYDE, DIRECTED, "he raises it", "[quiet, broken] Forgive me."),
    # Nov 14, his notes 9 and 11: "Eleven years" sounded like a job interview, "Not you too" had no anguish, Axon's line
    # before it was weak. Two takes each for him to pick; looser (stability 0.05), the directions stronger.
    "vo_f_real_a": (CLYDE, 0.05, "after 'You were a posting.' (take A)", "[voice cracking, devastated, barely holding back tears, almost a whisper] Eleven years... [shaky breath] Was any of it real?"),
    "vo_f_real_b": (CLYDE, 0.05, "after 'You were a posting.' (take B)", "[heartbroken, pleading, voice breaking into a sob on the last word] Eleven years. [sob] Was any of it... real?"),
    "vo_f_real_c": (CLYDE, 0.05, "after 'You were a posting.' (take C; take A said it three times)", "[crushed, quiet, his voice shaking with grief] Eleven years. [trembling] Was any of it real?"),
    "vo_f_notyou_a": (CLYDE, 0.05, "Axon at the door (take A)", "[anguished, horrified, his voice breaking apart] No. [gasp] No, no, no... [crying out] Not you too!"),
    "vo_f_notyou_b": (CLYDE, 0.05, "Axon at the door (take B)", "[a raw, desperate cry, falling apart] No... no, no, no, no. [choking sob] Not you too."),
    "vo_b_clear_b": (AXON, 0.05, "Axon at the door, pistol up (take B)", "[screaming, terrified, voice cracking] Vee! Get clear of him! [panicked] Get clear!"),
    # Nov 14, 02:20 (claude-side): he chose real_b and notyou_b; the rest of Clyde's argument re-voiced in that style
    # (stability 0.05, raw grief, a sob or breath tag mid-line). Same spoken words as the subtitles.
    "vo_f_vee_b": (CLYDE, 0.05, "her first blow met", "[stunned, frightened, voice breaking in disbelief] Vee? [shaky breath] Vee... what are you doing?"),
    "vo_f_why_b": (CLYDE, 0.05, "her second blow", "[pleading, frightened, close to tears, voice cracking] Why? [trembling breath] What did I do?"),
    "vo_f_stop_b": (CLYDE, 0.05, "her third blow, she still says nothing", "[shouting, desperate, his voice cracking with fear] Stop! [ragged breath] Stop and listen to me!"),
    "vo_f_wont_b": (CLYDE, 0.05, "after 'Use it. Please. Use it.'", "[hoarse, shaking, refusing through tears] I won't. [choked sob] I won't hurt you."),
    "vo_f_doing_b": (CLYDE, 0.05, "after 'Don't make me do this slowly.'", "[falling apart, a desperate sob in his voice] Why are you doing this?"),
    "vo_f_stopit_b": (CLYDE, 0.05, "a blow taken late in the first fight", "[grief, barely a whisper, voice breaking into a sob] Make it stop. [shaky breath] Please."),
    "vo_f_forgive_b": (CLYDE, 0.05, "he raises it", "[quiet, broken, voice trembling with tears, almost a whisper] Forgive me."),
    # whisper heard repeats in why_b ("Why? Why?") and wont_b ("I won't" three times): retaken with the direction up front only.
    # Axon sounds muffled (the human, Nov 14): measured, the cause is the voice. Liam's takes stop at about 5.5 kHz
    # (8-16 kHz 27-37 dB under the line, against 15-20 dB for Clyde and Vee); the mp3s are already so, the
    # conversion changes nothing. One test line in a younger stock voice, Will.
    "vo_b_clear_will": ("Will", 0.05, "Axon at the door, pistol up (voice test)", "[screaming, terrified, voice cracking] Vee! Get clear of him! [panicked] Get clear!"),
    "vo_f_why_c": (CLYDE, 0.05, "her second blow", "[pleading, frightened, close to tears, his voice cracking] Why? What did I do?"),
    "vo_f_wont_c": (CLYDE, 0.05, "after 'Use it. Please. Use it.'", "[hoarse, shaking, refusing through tears, choking on the words] I won't. I won't hurt you."),
    "vo_ascharged2": (CLYDE, DIRECTED, "the plea: the last words", "[quiet, flat, hollow, empty, nothing left in him] As charged."),
    "vo_r_stay": (AXON, DIRECTED, "the roof", "[shouting over the wind, voice cracking] Stay there! I mean it. Stay there!"),
    "vo_r_done": (AXON, DIRECTED, "he is down", "[in pain, breathless, defiant then breaking] I'd have done it. [gasps] You know I would."),
    "vo_r_leave": (AXON, DIRECTED, "he is down: his last words", "[dying, weakly, begging] So don't leave me... [breath] for them to send again."),
    # 5. The plea.
    "vo_c_plead2": (COURT, STEADY, "the plea, at last", "The defendant will answer now. How do you plead?"),
    # 1. The street: his thoughts on the walk home (the storyboard voices them; the street is not built yet).
    "vo_t1": (CLYDE, LIVE, "street, thought 1", "[quietly, to himself] Eleven hours at that desk. Nine of them spent pretending the folder wasn't on it."),
    "vo_t2": (CLYDE, LIVE, "street, thought 2", "[quietly, to himself] I read it twice, as if I'd misread it. I hadn't."),
    "vo_t3": (CLYDE, LIVE, "street, thought 3", "[quietly, to himself] I said no. I heard myself say it. The handler capped his pen and told me to sleep on it."),
    "vo_t4": (CLYDE, LIVE, "street, thought 4", "[quietly, to himself] As if a night could make that folder any lighter."),
    "vo_t5": (CLYDE, LIVE, "street, thought 5", "[quietly, warmer] Vee will have kept a plate warm. She'll say she forgot to turn the oven off."),
    "vo_t6": (CLYDE, LIVE, "street, thought 6", "[quietly, fond] By this hour her hair smells of the stove. I wait all day for that and I've never told her."),
    "vo_t7": (CLYDE, LIVE, "street, thought 7", "[quietly, amused] Axon will have eaten half of mine and blamed the cat. We don't have a cat."),
    "vo_t8": (CLYDE, LIVE, "street, thought 8: at the gate", "[quietly] Twenty steps. Then her arms, my hand in her hair, and the door shut on all of them."),
    "vo_t9": (CLYDE, LIVE, "street, thought 9: hand on the door", "[quietly] Tomorrow I tell her everything. Tonight I only want to be home."),

    # Grunts and breaths: played by the fights (UACSoundBank::Grunt picks one of a set at random).
    "gr_clyde_hurt_1": (CLYDE, RAW, "Clyde struck", "[sharp pained grunt] Hngh!"),
    "gr_clyde_hurt_2": (CLYDE, RAW, "Clyde struck", "[winded, hit hard] Ugh!"),
    "gr_clyde_hurt_3": (CLYDE, RAW, "Clyde struck", "[pained gasp] Ah!"),
    "gr_clyde_effort_1": (CLYDE, RAW, "Clyde's guard thrown open", "[a choked sob as he strains, near tears] Nnh..."),
    "gr_clyde_effort_2": (CLYDE, RAW, "Clyde knocks a heavy blow away", "[his breath catching, close to crying] Hhh..."),
    "gr_clyde_dodge_1": (CLYDE, RAW, "Clyde steps out of the line", "[a shaky breath, almost a sob] Hhh."),
    "gr_clyde_dodge_2": (CLYDE, RAW, "Clyde steps out of the line", "[a quiet broken whimper] Mm..."),
    "gr_clyde_down": (CLYDE, RAW, "Clyde falls: the take ends", "[falling, a long pained groan] Aagh..."),
    # The 114 (lane/charge, Nov 14, his note after playing it: "more violent and fun ... he's beyond enraged"). Wordless.
    "gr_clyde_rage_1": (CLYDE, RAW, "the 114: his cut", "[enraged, through clenched teeth, a short savage roar] Raagh!"),
    "gr_clyde_rage_2": (CLYDE, RAW, "the 114: his cut", "[furious snarl, short and hard] Hrrah!"),
    "gr_clyde_rage_3": (CLYDE, RAW, "the 114: his cut", "[a savage shout, all his weight behind it] Haaah!"),
    "gr_clyde_rage_4": (CLYDE, RAW, "the 114: his cut", "[growling, a ragged furious breath] Grrhh!"),
    "gr_clyde_rage_5": (CLYDE, RAW, "the 114: his cut", "[a bellow of rage, short] Aaagh!"),
    "gr_clyde_rage_6": (CLYDE, RAW, "the 114: his cut", "[spitting fury, one sharp shout] Hyah!"),
    "gr_clyde_cry_1": (CLYDE, RAW, "the 114: the flourish, the thrown sword", "[a long enraged scream, raw and hoarse] Aaaaaaagh!"),
    "gr_clyde_cry_2": (CLYDE, RAW, "the 114: the flourish, the thrown sword", "[roaring with everything he has left, long] Raaaaaagh!"),
    # Nov 14, his second play: "can we have Clyde whimper or something or lightly sob the whole time? Vee too?"
    "gr_clyde_sob_1": (CLYDE, RAW, "Clyde, under the fight", "[a quiet, shaking breath, holding back tears] Hhh... hhh..."),
    "gr_clyde_sob_2": (CLYDE, RAW, "Clyde, under the fight", "[a single soft sob, almost silent] Mm... hh."),
    "gr_clyde_sob_3": (CLYDE, RAW, "Clyde, under the fight", "[a broken whisper of a breath, crying quietly] Hhh."),
    "gr_vee_sob_1": (VEE, RAW, "Vee, under the fight", "[a quiet, wet sob through her breath] Hh... hhn..."),
    "gr_vee_sob_2": (VEE, RAW, "Vee, under the fight", "[a soft sniff and a shaking breath, crying] Hhh..."),
    "gr_vee_effort_1": (VEE, RAW, "Vee's blow", "[a sob forced out with the blow] Hhn!"),
    "gr_vee_effort_2": (VEE, RAW, "Vee's blow", "[crying through clenched teeth] Nnh..."),
    "gr_vee_effort_3": (VEE, RAW, "Vee's blow, sobbing", "[a sobbing cry of effort] Hyah!"),
    "gr_vee_hurt_1": (VEE, RAW, "Vee struck", "[pained cry] Ah!"),
    "gr_vee_hurt_2": (VEE, RAW, "Vee struck", "[a hurt gasp] Hh, ah!"),
    "gr_vee_break": (VEE, RAW, "Vee's guard breaks: to her knees", "[sinking down, a broken sob] Oh..."),
    "gr_axon_effort_1": (AXON, RAW, "Axon fires", "[tense breath out] Hhh."),
    "gr_axon_hurt_1": (AXON, RAW, "Axon struck", "[pained grunt] Agh!"),
    "gr_axon_hurt_2": (AXON, RAW, "Axon struck", "[hit, a choked gasp] Hk!"),
    "gr_axon_break": (AXON, RAW, "Axon goes down", "[falling, groaning] Ungh..."),
    "gr_faceless_1": (FACELESS, RAW, "a figure of the last charge falls", "[short cry as he is struck] Ah!"),
    "gr_faceless_2": (FACELESS, RAW, "a figure of the last charge falls", "[choked grunt] Hgk!"),
    "gr_faceless_3": (FACELESS, RAW, "a figure of the last charge falls", "[a dying groan] Uhh."),
}

# Idea 41 (claude-side, Nov 14 night): the court's voice runs the menus, never inside the night. Each says what the
# stamp on the menu sheet says (PROCEED, ORDERED, ADJOURNED) and what the pause slip says (the court is in recess).
LINES.update({
    "vo_m_proceed": (COURT, STEADY, "menu: PLAY stamped", "Proceed."),
    "vo_m_ordered": (COURT, STEADY, "menu: SETTINGS stamped", "So ordered."),
    "vo_m_adjourned": (COURT, STEADY, "menu: QUIT stamped", "This court is adjourned."),
    "vo_m_recess": (COURT, STEADY, "the film held (pause)", "The court is in recess."),
    "vo_m_resume": (COURT, STEADY, "the film runs on (unpause)", "We will continue."),
})

# Script read, Nov 14 night (claude-side): three weak lines, candidates only (the old stay until he chooses).
# better: "They'll send others" came twice in a minute (here and as she dies); this one now says what she was.
# leave: "So don't leave me for them to send again" read as a riddle; he asks to be finished, and says why.
# baby: "He's our baby" read oddly for a man of nineteen.
LINES.update({
    "vo_b_better_c": (VEE, DIRECTED, "the third fight (candidate)", "[breathless, warning him, afraid for him] We were the kind ones, Clyde."),
    "vo_r_leave_c": ("Will", DIRECTED, "he is down: his last words (candidate, the younger voice)", "[dying, weakly, begging] Finish it. [breath] Or they'll only send me again."),
    "vo_b_baby_c": (VEE, DIRECTED, "Axon at the door: she pleads for him (candidate)", "[terrified, pleading, breaking] Clyde, no. He's my brother. [sob] He's only a boy."),
})

# Nov 14, 02:30 (claude-side; the human asleep, the lead's word: "fix Axon's at the cause"): every Axon line again in the
# younger stock voice, same text and stability, as <name>_w. Candidates only; the old lines stay the game's default.
AXON_NEW = "Will"
for _name, (_voice, _stab, _place, _text) in list(LINES.items()):
    if _voice == AXON and not _name.endswith(("_b", "_will")):
        LINES[_name + "_w"] = (AXON_NEW, _stab, _place + " (younger voice)", _text)

# The gallery's reactions: sound effects, not speech.
GALLERY = {
    "gallery_gasp": ("count four: one hundred and fourteen", 3.0,
                     "A crowded old courtroom public gallery gasps together in shock, then a few shocked whispers, indistinct, no clear words, reverberant stone room, no music"),
    "gallery_stir": ("the gallery reacts to a count", 4.0,
                     "A crowded old courtroom public gallery stirs: a short wave of low disapproving murmurs rising and falling away, indistinct, no clear words, reverberant stone room, no music"),
}


def convert(name, kind, out_dir):
    found = [f for f in glob.glob(os.path.join(out_dir, "*")) if f.lower().endswith((".mp3", ".wav", ".ogg", ".flac"))]
    if not found:
        return None
    source = found[0]
    wav = os.path.join(gs.REPO, "AsCharged", "SourceAudio", name + ".wav")
    peak = gs.peak_of(source)
    if peak < -40.0:
        print(f"{name}: SILENT OUTPUT (peak {peak} dB); not converted. Look at it, then decide.")
        return None
    gain = -1.0 - peak
    trim = "silenceremove=start_periods=1:start_threshold=-55dB:start_silence=0.005"
    chain = f"volume={gain:.1f}dB,{trim},areverse,{trim},areverse"
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", source, "-ac", "1", "-ar", "48000",
                    "-af", chain, "-c:a", "pcm_s16le", wav], check=True)
    # Grunts are speech too, but short ones carry no integrated loudness: master() then falls back to the peak.
    gs.master(name, "voice" if kind == "voice" else "sfx", wav)
    loud = gs.loudness_of(wav)
    print(f"{name}: {gs.length_of(wav):.2f} s, peak {gs.peak_of(wav):.1f} dB, "
          + (f"{loud:.1f} LUFS" if loud is not None else "too short for LUFS"))
    return wav


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--only")
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--remaster", action="store_true")
    opts = parser.parse_args()
    every = list(LINES) + list(GALLERY)
    names = opts.only.split(",") if opts.only else every
    total = sum(len(LINES[n][3]) * 0.00008 for n in names if n in LINES) + sum(GALLERY[n][1] * 0.002 for n in names if n in GALLERY)
    print(f"{len(names)} sounds, at most ${total:.3f} if none exists yet")
    spent = 0.0
    for name in names:
        out_dir = os.path.join(gs.REPO, "generated", "fal", name)
        exists = glob.glob(os.path.join(out_dir, "*.mp3")) + glob.glob(os.path.join(out_dir, "*.wav"))
        if not exists and not opts.remaster:
            if name in LINES:
                voice, stability, place, text = LINES[name]
                endpoint, units, cost = gs.VOICE, len(text) / 1000.0, len(text) * 0.00008
                body = {"text": text, "voice": voice, "stability": stability, "similarity_boost": 0.75, "language_code": "en"}
            else:
                place, seconds, text = GALLERY[name]
                endpoint, units, cost = gs.SFX, seconds, seconds * 0.002
                body = {"text": text, "duration_seconds": seconds, "prompt_influence": 0.6}
            command = [sys.executable, os.path.join(gs.REPO, "tools", "fal.py"), "run", endpoint, "--input", json.dumps(body),
                       "--units", str(units), "--out", out_dir, "--max-usd", "0.05"]
            if opts.dry_run:
                print(f"{name}: would generate for '{place}' (${cost:.4f})")
                continue
            result = subprocess.run(command, capture_output=True, text=True)
            if result.returncode != 0:
                print(f"{name}: THE JOB FAILED: {result.stderr.strip()[-300:]}")
                continue
            spent += cost
            with open(os.path.join(out_dir, "place.json"), "w", encoding="utf-8") as handle:
                json.dump({"name": name, "place": place, "text": text, "voice": body.get("voice"), "endpoint": endpoint}, handle, indent=1)
        if not opts.dry_run:
            convert(name, "voice" if name in LINES else "sfx", out_dir)
    print(f"spent about ${spent:.4f} in this run")


if __name__ == "__main__":
    main()
