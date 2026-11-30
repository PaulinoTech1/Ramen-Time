#!/system/bin/sh
# Raw screencap burst into /data/local/tmp/rtburst (no PNG encode, so frames are close together).
cd /data/local/tmp || exit 1
rm -rf rtburst; mkdir rtburst
i=0
while [ $i -lt ${1:-10} ]; do
  echo "$i $(date +%H:%M:%S.%N)" >> rtburst/times.txt
  screencap rtburst/f$i.raw
  i=$((i+1))
done
echo "end $(date +%H:%M:%S.%N)" >> rtburst/times.txt
