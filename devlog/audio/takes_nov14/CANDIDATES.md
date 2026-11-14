# Voice candidates, Nov 14 night (claude-side). The old lines stay the default; install behind a switch.

## Axon in a younger stock voice ("Will"), every line: `<name>_w.wav`  (proposed switch `ac.AxonVoice 1`)
Why: his old voice's takes are band-limited. On 8 of his 16 lines (vo_k_mostly, vo_k_nobody, vo_b_clear,
vo_x_axon_wait, vo_r_stay and all four grunts), nothing comes through above about 5.5 kHz, and 8-16 kHz sits 28 to
37 dB under the line. The new takes come up 4 to 13 dB there (measured below); on the 8 lines that were already
open, the new takes are level with the old (within 3 dB). A voice is all or nothing, so the switch takes the whole set.
Same text, same stability, same mastering (-19 LUFS, peak under -1 dB). Lengths differ: re-read them for timing.
Words as a whisper check heard them: all as written, except vo_k_rang_w ("You're... your office rang") and
vo_b_quietly_w ("They told me, they told me...") stammer once; both stay inside the subtitle's sense.

| line | 8-16 kHz old -> new (dB under the line) |
|---|---|
| vo_b_clear | -37.6 -> -24.3 |
| vo_r_stay | -37.4 -> -25.1 |
| vo_x_axon_wait | -26.5 -> -22.8 |
| vo_k_mostly | -28.0 -> -23.7 |
| gr_axon_hurt_1 / hurt_2 / break / effort | -37.0/-29.1/-34.7/-24.1 -> -27.2/-22.9/-26.4/-18.3 |

## Clyde's argument in the style he picked (real_b, notyou_b) (proposed switch `ac.ClydeTakes 1`)
| game name | candidate |
|---|---|
| vo_f_vee | vo_f_vee_b.wav |
| vo_f_why | vo_f_why_c_cut.wav |
| vo_f_stop | vo_f_stop_b.wav |
| vo_f_wont | vo_f_wont_c_cut.wav |
| vo_f_doing | vo_f_doing_b_cut.wav |
| vo_f_stopit | vo_f_stopit_b_cut.wav |
| vo_f_forgive | vo_f_forgive_b.wav |
| vo_f_real, vo_f_notyou | his picks: vo_f_real_b, vo_f_notyou_b (the driver's) |
Every one says the subtitle's words once (whisper check). Sources and settings: `AsCharged/Scripts/gen_voices.py`.
The same WAVs are in `AsCharged/SourceAudio/` under these names.

## Three weak lines (script read, Nov 14 night): candidates, old stay default
| game line (text) | candidate | why |
|---|---|---|
| vo_b_better "They'll send others. Better than us." | vo_b_better_c "We were the kind ones, Clyde." | "They'll send others" came twice in a minute (again as she dies) |
| vo_r_leave "So don't leave me for them to send again." | vo_r_leave_c "Finish it. Or they'll only send me again." (younger voice) | read as a riddle; now he asks, and says why |
| vo_b_baby "Clyde, no. He's my brother. He's our baby." | vo_b_baby_c "...He's only a boy." | "our baby" read oddly for a man of nineteen |
The subtitle text changes with each (the bank maps text to file: `ACSoundBank.cpp` ~84-108, and the `Say` calls).
