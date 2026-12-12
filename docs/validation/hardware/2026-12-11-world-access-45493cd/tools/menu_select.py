"""Move a pause/settings menu cursor onto the row containing a label, by reading
the highlighted row from uiautomator after every D-pad press (D-pad presses on
the virtual pad are occasionally dropped, so counting presses is not enough).

  python -I menu_select.py "<label substring>"
Exit 0 when the label row is highlighted.
"""
import html, pathlib, re, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from route2 import hw

OUT = pathlib.Path(__file__).resolve().parent.parent


def rows():
    hw("uia r2/menu.xml")
    x = (OUT / "r2/menu.xml").read_text(encoding="utf-8")
    lines = []
    for t in re.findall(r'text="([^"]+)"', x):
        lines += html.unescape(t).split("\n")
    sel = [i for i, l in enumerate(lines) if l.startswith("›") or l.startswith("> ") or l.startswith(">> ")]
    return lines, (sel[0] if sel else None)


label = sys.argv[1]
for _ in range(25):
    lines, s = rows()
    tgt = next((i for i, l in enumerate(lines) if label in l), None)
    if s is None or tgt is None:
        print("cannot see selection/label", s, tgt); sys.exit(1)
    if s == tgt:
        print("selected:", lines[s].strip()); sys.exit(0)
    hw(f"dpad 1 {'D' if tgt > s else 'U'} 1; sleep 0.3")
print("gave up"); sys.exit(1)
