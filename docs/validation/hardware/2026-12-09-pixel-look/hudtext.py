import re, sys, pathlib
t = pathlib.Path(sys.argv[1]).read_text(encoding="utf-8")
for s in re.findall(r'text="([^"]+)"', t):
    print(s.replace("&#10;", "\n"))
    print("---")
