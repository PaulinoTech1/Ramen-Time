#!/system/bin/sh
# rtwatch.sh N THRESH: raw screencap loop into /data/local/tmp/rtburst (evidence frames) that counts white pixels on the
# fight HUD hint line (rows 368-391 step 3, x 300-999; 0 with no hint, ~1273 with 'Hold X near a downed teammate to revive.')
# and prints FIRE once when the count first exceeds THRESH. One line per frame: index time count.
cd /data/local/tmp || exit 1
rm -rf rtburst; mkdir rtburst; i=0; fired=0
while [ $i -lt ${1:-90} ]; do
  t=$(date +%H:%M:%S.%N); screencap rtburst/f$i.raw; c=-1
  if [ $fired -eq 0 ]; then
    c=$(y=368; while [ $y -lt 392 ]; do dd if=rtburst/f$i.raw bs=4 skip=$((4 + y*2404 + 300)) count=700 2>/dev/null; y=$((y+3)); done | od -An -tu1 -v | awk '{for(k=1;k<=NF;k+=4) if($k>200 && $(k+1)>200 && $(k+2)>200) n++} END{print n+0}')
  fi
  echo "$i $t $c" | tee -a rtburst/times.txt
  if [ $fired -eq 0 ] && [ "$c" -gt ${2:-300} ]; then fired=1; echo FIRE; fi
  i=$((i+1))
done
echo "end $(date +%H:%M:%S.%N)" >> rtburst/times.txt
