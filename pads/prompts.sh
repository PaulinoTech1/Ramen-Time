#!/usr/bin/env bash
# prompts.sh ["<pad statements>"] [wait_ms] [maxlines]: act, then print the screen text minus the static help boilerplate
export MSYS_NO_PATHCONV=1
S="C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb"; P="python -I $S/pads/rtpad.py"
[ -n "$1" ] && $P "$1" >/dev/null
$P "wait ${2:-800}" >/dev/null
timeout 30 $P "ui step" >/dev/null || { echo "(ui dump timed out)"; exit 0; }
grep -o 'text="[^"]*"' "$S/shots/step.xml" | sed 's/^text="//; s/"$//; s/&#10;/\n/g; s/&amp;/\&/g; s/&quot;/"/g; s/&#39;/'"'"'/g; s/&gt;/>/g' \
 | grep -vE '^$|^(Worcester|Pause|PAUSE|Hide text|Show text|Up|Down|Select)$|^Tip:|^Hand-authored|^Woostah|^Left stick|^Dodge/Circle|^Press Button 1|^Press Map|^Detail:|^Stay together|^Nearest ramen|^Press Square \(Collect\) to return|walking$|^ *$' | cut -c1-260 | head -${3:-16}
