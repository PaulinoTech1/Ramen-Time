#!/system/bin/sh
# burst2.sh N GAP: raw screencap burst into /data/local/tmp/rtburst, GAP seconds between frames, timestamped.
cd /data/local/tmp || exit 1
rm -rf rtburst; mkdir rtburst
i=0
while [ $i -lt ${1:-60} ]; do
  echo "$i $(date +%H:%M:%S.%N)" >> rtburst/times.txt
  screencap rtburst/f$i.raw
  sleep ${2:-0.15}
  i=$((i+1))
done
echo "end $(date +%H:%M:%S.%N)" >> rtburst/times.txt
