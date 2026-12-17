"""Host selftest for tools/load-m3-checkpoint.py file permissions. No adb, no device.

A fake adb plays the device side: it models the app's private directory with an
umask of 000, which is what adb shell (and run-as started from it) uses, so a
plain mkdir creates 777 and a plain redirection creates 666, as seen on the
Pixel after pm clear.
"""

import importlib.util
from pathlib import Path
import shlex
import sys
import tempfile

LOADER = Path(__file__).resolve().parent / "load-m3-checkpoint.py"
spec = importlib.util.spec_from_file_location("load_m3_checkpoint", LOADER)
loader = importlib.util.module_from_spec(spec)
spec.loader.exec_module(loader)

PACKAGE = "com.ramentime.hwtest"
PAYLOAD = b"<map><string name=\"fight\">new</string></map>"
OLD = b"<map><string name=\"fight\">old</string></map>"
UMASK = 0o000
checks = 0


def check(condition, message):
    global checks
    checks += 1
    if not condition:
        raise AssertionError(message)


class FakeDevice:
    """Minimal toybox-like model of run-as commands inside the app data dir."""

    def __init__(self, cleared=True, prefs_dir_mode=0o771, prefs_mode=0o660):
        self.nodes = {}  # path -> [kind, mode, data]
        if not cleared:
            self.nodes["shared_prefs"] = ["dir", prefs_dir_mode, None]
            self.nodes[loader.PREFS] = ["file", prefs_mode, OLD]
        self.calls = []
        self.modes_at_rename = None
        self.fail_chmod = None
        self.corrupt_stage = False

    def run_as(self, args, data=None):
        cmd = args[0]
        if cmd == "id":
            return b"uid=10234(u0_a234)\n"
        if cmd == "mkdir":
            paths = args[1:]
            parents = paths[0] == "-p"
            if parents:
                paths = paths[1:]
            for path in paths:
                if path in self.nodes:
                    if parents and self.nodes[path][0] == "dir":
                        continue
                    raise OSError(f"mkdir: '{path}': File exists")
                self.nodes[path] = ["dir", 0o777 & ~UMASK, None]
            return b""
        if cmd == "chmod":
            mode, path = args[1], args[2]
            if path == self.fail_chmod:
                raise OSError(f"chmod: {path}: simulated failure")
            if path not in self.nodes:
                raise OSError(f"chmod: {path}: No such file or directory")
            self.nodes[path][1] = int(mode, 8)
            return b""
        if cmd == "cat":
            path = args[1]
            if path not in self.nodes:
                raise OSError(f"cat: {path}: No such file or directory")
            return self.nodes[path][2]
        if cmd == "mv":
            src, dst = args[-2], args[-1]
            self.modes_at_rename = self.nodes[src][1]
            self.nodes[dst] = self.nodes.pop(src)
            return b""
        if cmd == "rm":
            for path in args[1:]:
                if path == "-f":
                    continue
                self.nodes.pop(path, None)
            return b""
        if cmd == "rmdir":
            self.nodes.pop(args[1], None)
            return b""
        if cmd == "sh":
            script = args[2]
            if script.startswith("if [ -e"):
                if f"{loader.PREFS}.bak" in self.nodes or f"{loader.PREFS}.new" in self.nodes:
                    return b"pending\n"
                return b"saved\n" if loader.PREFS in self.nodes else b"empty\n"
            if script.startswith("cat > "):
                path = script[len("cat > "):]
                self.nodes[path] = ["file", 0o666 & ~UMASK, b"corrupt" if self.corrupt_stage else data]
                return b""
        raise AssertionError(f"unexpected run-as command: {args}")

    def __call__(self, *command, data=None):
        self.calls.append(command)
        if command[:2] == ("shell", "run-as"):
            check(command[2] == PACKAGE, "run-as targets the requested package")
            return self.run_as(list(command[3:]), data)
        if command[:2] == ("exec-out", "run-as"):
            check(command[2] == PACKAGE, "exec-out run-as targets the requested package")
            return self.run_as(list(command[3:]), data)
        if command[:3] == ("shell", "am", "force-stop"):
            return b""
        if command[:2] == ("shell", "-T"):
            words = shlex.split(command[2])
            check(words[:2] == ["run-as", PACKAGE], "shell -T runs under run-as for the package")
            return self.run_as(words[2:], data)
        raise AssertionError(f"unexpected adb command: {command}")

    def mode(self, path):
        return self.nodes[path][1]


def load(device, backups):
    loader.replace_checkpoint(device, PAYLOAD, Path(backups), PACKAGE)


def main():
    with tempfile.TemporaryDirectory() as tmp:
        # 1. After pm clear: shared_prefs/ does not exist yet.
        device = FakeDevice(cleared=True)
        load(device, Path(tmp) / "b1")
        check(device.mode("shared_prefs") == 0o771, f"after pm clear shared_prefs/ is 771, got {device.mode('shared_prefs'):o}")
        check(device.nodes[loader.PREFS][2] == PAYLOAD, "loaded save holds the checkpoint")
        check(device.mode(loader.PREFS) == 0o660, f"after pm clear the loaded save is 660, got {device.mode(loader.PREFS):o}")
        check(device.modes_at_rename == 0o660, "the staged save is already 660 before it is renamed into place")
        check(loader.LOCK not in device.nodes and loader.STAGED not in device.nodes, "lock directory is cleaned up")
        check(not list(Path(tmp, "b1").glob("*")) if Path(tmp, "b1").exists() else True, "no backup when there was no save")

        # 2. Existing install whose shared_prefs/ an earlier load left at 777, save at 666.
        device = FakeDevice(cleared=False, prefs_dir_mode=0o777, prefs_mode=0o666)
        load(device, Path(tmp) / "b2")
        check(device.mode("shared_prefs") == 0o771, "a shared_prefs/ left at 777 is repaired to 771")
        check(device.mode(loader.PREFS) == 0o660, "a save left at 666 is replaced by one at 660")
        backups = list(Path(tmp, "b2").glob("m3-*.xml"))
        check(len(backups) == 1 and backups[0].read_bytes() == OLD, "previous save is backed up")

        # 3. Normal existing install keeps Android's own modes.
        device = FakeDevice(cleared=False)
        load(device, Path(tmp) / "b3")
        check(device.mode("shared_prefs") == 0o771 and device.mode(loader.PREFS) == 0o660, "normal install stays 771/660")

        # 4. Lock directory is private (700) while held.
        device = FakeDevice(cleared=True)
        seen = {}
        original = device.run_as
        def spy(args, data=None):
            if args[0] == "am" or (args[0] == "sh"):
                if loader.LOCK in device.nodes:
                    seen["lock"] = device.mode(loader.LOCK)
            return original(args, data)
        device.run_as = spy
        load(device, Path(tmp) / "b4")
        check(seen.get("lock") == 0o700, f"lock directory is 700 while held, got {seen.get('lock')}")

        # 5. Failure while staging leaves no staged file or lock, and does not replace the save.
        device = FakeDevice(cleared=False)
        device.corrupt_stage = True
        try:
            load(device, Path(tmp) / "b5")
            check(False, "corrupt staging must fail")
        except OSError:
            pass
        check(device.nodes[loader.PREFS][2] == OLD, "failed staging keeps the previous save")
        check(loader.LOCK not in device.nodes and loader.STAGED not in device.nodes, "failed staging cleans up")

        # 6. Failure to secure the lock releases it.
        device = FakeDevice(cleared=True)
        device.fail_chmod = loader.LOCK
        try:
            load(device, Path(tmp) / "b6")
            check(False, "lock chmod failure must fail")
        except OSError:
            pass
        check(loader.LOCK not in device.nodes, "lock is released if securing it fails")

        # 7. The owner's game package is still refused before any adb call.
        import subprocess
        result = subprocess.run([sys.executable, str(LOADER), "--serial", "none", "--adb", str(Path(tmp) / "no-adb"),
                                 "--package", "com.ramentime.game", "--act", loader.ACTS[0]], capture_output=True)
        check(result.returncode == 2 and b"Refusing" in result.stderr, "com.ramentime.game is refused")

    print(f"load-m3-checkpoint permissions selftest: {checks} checks PASS")


if __name__ == "__main__":
    main()
