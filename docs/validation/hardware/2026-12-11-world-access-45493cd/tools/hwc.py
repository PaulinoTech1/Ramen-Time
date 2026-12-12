"""Client for hwd.py: python -I hwc.py "cmd; cmd; ..." """
import socket, sys

s = socket.create_connection(("127.0.0.1", 47231), timeout=900)
s.sendall((" ".join(sys.argv[1:]) + "\n").encode())
buf = b""
while True:
    d = s.recv(65536)
    if not d: break
    buf += d
    if buf.endswith(b"\n"): break
print(buf.decode(), end="")
