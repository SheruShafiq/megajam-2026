# One reel: per clip the generated video (left) beside the same motion on Vee (three views), real speed, then half speed for the fast ones.
cd /d/t/vidmo; mkdir -p reel; : > reel/list.txt
while read -u 3 n clip s e slow; do
  f=films/VeeV3_$clip.mp4; [ -f $f ] || { echo "no film for $clip"; continue; }
  d=$(python -c "print($e-$s)")
  ffmpeg -nostdin -v error -y -ss $s -t $d -i v_$n/00_output.mp4 -i $f -filter_complex "[0:v]fps=30,scale=960:540[a];[1:v]fps=30,eq=gamma=2.4:contrast=1.15:saturation=1.1[b];[a][b]hstack=shortest=1[o]" -map "[o]" -c:v libx264 -pix_fmt yuv420p -crf 20 reel/$n.mp4
  echo "file '$n.mp4'" >> reel/list.txt
  if [ "$slow" = slow ]; then
    ffmpeg -nostdin -v error -y -i reel/$n.mp4 -vf "setpts=2*PTS" -r 30 -c:v libx264 -pix_fmt yuv420p -crf 20 reel/${n}_half.mp4
    echo "file '${n}_half.mp4'" >> reel/list.txt
  fi
done 3<<'LIST'
slash1 Vid_Slash1 1.0 2.6 slow
sweep Vid_Sweep 0.85 3.23 slow
thrust Vid_Thrust 0.65 3.33 slow
parried Vid_Parried 0.98 2.73 slow
hit_light Vid_HitLight 0.82 2.63 slow
hit_hard Vid_HitHard 0.98 3.07 slow
stagger Vid_Stagger 1.28 3.63 slow
guard Vid_Guard 0.0 5.0 no
plead Vid_Plead 0.38 6.0 no
knees Vid_Knees 0.15 6.0 no
LIST
ffmpeg -nostdin -v error -y -f concat -safe 0 -i reel/list.txt -c:v libx264 -pix_fmt yuv420p -crf 21 vee_set_reel.mp4 && ffprobe -v error -show_entries format=duration,size -of csv=p=0 vee_set_reel.mp4
