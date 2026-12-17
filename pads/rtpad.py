#!/usr/bin/env python3
"""rtpad: send one command line to rtpadd. Statements separated by ';'.
  reg 1-6 | unreg 3 | p1 press cross [ms] | p1 down r2 | p1 up r2 | p1 hat down [ms]
  p1 stick LX LY [ms] | p1 aim RX RY [ms] | p1 neutral | all press cross | p1-6 press r1
  wait MS | shot NAME | ui NAME | status | bot all SECS [nolock] | botstop | botwait
"""
import socket, sys

s = socket.create_connection(("127.0.0.1", 47123), timeout=1200)
s.sendall((" ".join(sys.argv[1:]) + "\n").encode())
buf = b""
while not buf.endswith(b"OK\n"):
    chunk = s.recv(65536)
    if not chunk:
        break
    buf += chunk
print(buf.decode().rstrip())
