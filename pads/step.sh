#!/usr/bin/env bash
# step.sh "<pad statements>" [wait_ms]: send pad statements, wait, dump UI, print visible text (dialogue reading helper)
export MSYS_NO_PATHCONV=1
S="C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-97f16fd3"
P="python -I $S/pads/rtpad.py"
[ -n "$1" ] && $P "$1" >/dev/null
$P "wait ${2:-1200}" >/dev/null
timeout 30 $P "ui step" >/dev/null || { echo "(ui dump timed out)"; exit 0; }
grep -o 'text="[^"]*"' "$S/shots/step.xml" | grep -vE 'text=""|text="(Hide text|Pause|Up|Select|Down|Worcester Public Market)"' | sed 's/&#10;/ | /g; s/&amp;/\&/g; s/&quot;/"/g; s/&#39;/'"'"'/g'
grep -o '<node[^>]*focused="true"[^>]*>' "$S/shots/step.xml" | grep -o 'text="[^"]*"' | sed 's/^/FOCUS /'
