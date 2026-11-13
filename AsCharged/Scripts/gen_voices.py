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

# name: (voice, stability, where in the game, text)
LINES = {
    # 2. The court, mid-session.
    "vo_c_cleared": (COURT, STEADY, "first words: the court losing patience", "...and if the gallery cannot be quiet, the gallery will be cleared."),
    "vo_c_where": (COURT, STEADY, "the murmur drops away", "Mr. Clerk. Where were we."),
    "vo_clerk_read": (CLERK, STEADY, "the clerk, off", "The indictment, my lord. The defendant has not yet heard it read."),
    "vo_c_stand": (COURT, STEADY, "the dock: he rises", "Then he will hear it now. The defendant will stand."),
    "vo_c_remain": (COURT, STEADY, "before the counts", "The defendant will remain standing while the indictment is read."),
    "vo_c_count1": (COURT, STEADY, "count one", "Count one. That on the night in question you murdered your wife, Vee."),
    "vo_c_count2": (COURT, STEADY, "count two", "Count two. That on the same night you murdered your brother, Axon."),
    "vo_c_count3": (COURT, STEADY, "count three", "Count three. That you set fire to the house you shared with them, the said Vee and Axon lying within."),
    # Count four as written ("...you murdered one hundred and fourteen persons", and again with "unlawfully killed") was
    # refused twice by the service's content checker (violence). The game keeps the court's Nov 12 line, vo_count4:
    # "Count four. The murder of one hundred and fourteen others."
    # 3. The plea, deferred.
    "vo_c_plead1": (COURT, STEADY, "the plea asked", "You have heard the indictment and seen the exhibits. How do you plead?"),
    "vo_clyde_whole": (CLYDE, LIVE, "his request: the Director's Cut", "Play the whole night first. Nothing cut."),
    "vo_c_record": (COURT, STEADY, "the recording played in full", "Let the record show that the recording is played in full."),
    # 4. The kitchen.
    "vo_k_there": (VEE, LIVE, "kitchen: he comes in", "There you are. I'd nearly given your plate to Axon."),
    "vo_k_mostly": (AXON, LIVE, "kitchen", "She did. I gave it back. Mostly."),
    "vo_k_rang": (AXON, LIVE, "kitchen: at the table", "The handler rang the house. Twice. What did you say to him?"),
    "vo_k_no": (CLYDE, LIVE, "kitchen", "I said no."),
    "vo_k_nobody": (AXON, LIVE, "kitchen", "Nobody says no to that office."),
    "vo_k_first": (CLYDE, LIVE, "kitchen", "Then I'm the first. I'm done, Axon."),
    "vo_k_wash": (VEE, LIVE, "kitchen: she sends him up", "[a pause] ...Go up and wash. I'll bring your plate."),
    # The bedroom.
    "vo_b_rang": (VEE, LIVE, "bedroom: she comes up with a knife", "[quietly] They rang before you were home."),
    "vo_b_useit": (VEE, LIVE, "the first fight, as she presses", "[pleading, breaking] Use it. Please. Use it."),
    "vo_b_slowly": (VEE, LIVE, "the first fight, later", "[through tears] Don't make me do this slowly."),
    "vo_b_clear": (AXON, LIVE, "Axon at the door, pistol up", "[shouting] Vee, get clear of him!"),
    "vo_b_breathe": (AXON, LIVE, "the second fight", "You taught me this. Breathe out, you said."),
    "vo_b_walks": (AXON, LIVE, "the second fight", "Nobody walks. You know nobody walks."),
    "vo_b_posting": (VEE, LIVE, "the second fight", "You were a posting. Eleven years of a posting."),
    "vo_b_thereyou": (VEE, LIVE, "he raises it", "[softly] There you are."),
    "vo_b_better": (VEE, LIVE, "the third fight", "They'll send others. Better than us."),
    "vo_v_dontbe": (VEE, LIVE, "she is down", "[weak, breathless] They'll send others. Don't be here when they come."),
    "vo_v_onlyme": (VEE, LIVE, "she is down: her last words", "[barely a whisper] It wasn't all the posting. Some of it was only me."),
    # The roof.
    "vo_r_stay": (AXON, LIVE, "the roof", "[shouting] Stay there. I mean it. Stay there."),
    "vo_r_done": (AXON, LIVE, "he is down", "[in pain, breathless] I'd have done it. You know I would."),
    "vo_r_leave": (AXON, LIVE, "he is down: his last words", "[weakly] So don't leave me for them to send again."),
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
    "gr_clyde_effort_1": (CLYDE, RAW, "Clyde's guard thrown open", "[strained effort grunt] Nngh!"),
    "gr_clyde_effort_2": (CLYDE, RAW, "Clyde knocks a heavy blow away", "[short hard effort] Hah!"),
    "gr_clyde_dodge_1": (CLYDE, RAW, "Clyde steps out of the line", "[quick sharp breath out] Hff."),
    "gr_clyde_dodge_2": (CLYDE, RAW, "Clyde steps out of the line", "[short exhale through the nose] Hmph."),
    "gr_clyde_down": (CLYDE, RAW, "Clyde falls: the take ends", "[falling, a long pained groan] Aagh..."),
    "gr_vee_effort_1": (VEE, RAW, "Vee's blow", "[fierce effort, a short cry] Hah!"),
    "gr_vee_effort_2": (VEE, RAW, "Vee's blow", "[through clenched teeth, effort] Nngh!"),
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
