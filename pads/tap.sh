#!/usr/bin/env bash
# tap.sh "<text prefix>" : tap the first on-screen node whose text starts with the prefix (uiautomator)
export MSYS_NO_PATHCONV=1
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"
"$ADB" shell uiautomator dump /sdcard/rt-ui.xml >/dev/null 2>&1
xy=$("$ADB" exec-out cat /sdcard/rt-ui.xml | python -I -c "
import sys,re,html
want=sys.argv[1]
for n in re.findall(r'<node [^>]*>',sys.stdin.read()):
    m=re.search(r'text=\"([^\"]*)\"',n)
    if m and html.unescape(m[1]).lstrip('> ').startswith(want):
        a=list(map(int,re.findall(r'\d+',re.search(r'bounds=\"([^\"]*)\"',n)[1]))); print((a[0]+a[2])//2,(a[1]+a[3])//2); break
" "$1")
[ -n "$xy" ] || { echo "no node starting with: $1"; exit 1; }
"$ADB" shell input tap $xy; echo "tapped $1 at $xy"
