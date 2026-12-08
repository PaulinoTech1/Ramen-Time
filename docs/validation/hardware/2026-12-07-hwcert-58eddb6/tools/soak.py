"""15-minute sustained HDMI soak driver (talks to hwd.py). Aborts if the game loses input focus."""
import socket, sys, time

DUR = float(sys.argv[1]) if len(sys.argv) > 1 else 900.0


def send(cmds):
    s = socket.create_connection(("127.0.0.1", 47231), timeout=300)
    s.sendall((cmds + "\n").encode())
    buf = b""
    while not buf.endswith(b"\n"):
        d = s.recv(65536)
        if not d: break
        buf += d
    return buf.decode()


def guard():
    out = send("focus")
    if "com.ramentime.hwtest" not in out:
        print("ABORT focus lost:", out, flush=True); send("neutral"); sys.exit(2)


print(send("therm"), flush=True)
t0 = time.time(); k = 0; mid_done = False
ROAM = ["stick 1 -100 0 1.2; stick 1 0 -100 0.8; stick 1 100 0 1.2; stick 1 0 100 0.8",
        "press 1 B; stick 1 90 -40 1.0; press 1 R1; stick 2 -90 -40 1.0; press 2 R1; press 1 B",
        "stick 2 100 30 1.0; stick 2 -100 -30 1.0; press 1 R1; press 2 R1"]
while time.time() - t0 < DUR:
    guard()
    if False:  # combat block disabled: Square in the Market opens the counter: counter -> Fight option (re-challenge Golden Chicken)
        print(send("press 1 X; sleep 1.2; stick 1 120 0 0.15; sleep 0.3; stick 1 120 0 0.15; sleep 0.3; press 1 A; sleep 1.5; press 1 A; sleep 1.0"), flush=True)
        for _ in range(8):
            guard(); send("press 1 X; press 2 X; press 1 R3; press 2 R3; press 1 R1; press 2 R1; stick 1 -80 0 0.4; stick 2 80 0 0.4; press 1 B; press 2 B; sleep 0.5")
        send("press 1 A; sleep 1.2; press 1 A; sleep 1.2; press 1 A; sleep 1.0")
    else:
        send(ROAM[k % 3])
    if not mid_done and time.time() - t0 > DUR / 2:
        print("MID", send("therm; shot soak-mid.png"), flush=True); mid_done = True
    k += 1
    if k % 10 == 0: print(f"t={time.time()-t0:.0f}s iter={k}", flush=True)
print("END", send("neutral; therm; shot soak-end.png; logcat logcat-soak.txt"), flush=True)
