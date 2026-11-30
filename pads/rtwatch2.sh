#!/system/bin/sh
# rtwatch2.sh N: raw screencap loop into /data/local/tmp/rtburst (evidence frames); per frame, count yellow fight-title
# pixels (rows 88-115 step 3, x 300-699, R>220 G>170 B<150; ~1100-1350 while a fight HUD title shows, 0 on Results).
cd /data/local/tmp || exit 1
rm -rf rtburst; mkdir rtburst; i=0
while [ $i -lt ${1:-150} ]; do
  t=$(date +%H:%M:%S.%N); screencap rtburst/f$i.raw
  c=$(y=88; while [ $y -lt 116 ]; do dd if=rtburst/f$i.raw bs=4 skip=$((4 + y*2404 + 300)) count=400 2>/dev/null; y=$((y+3)); done | od -An -tu1 -v | awk '{for(k=1;k<=NF;k+=4) if($k>220 && $(k+1)>170 && $(k+2)<150) n++} END{print n+0}')
  echo "$i $t $c" | tee -a rtburst/times.txt
  i=$((i+1))
done
