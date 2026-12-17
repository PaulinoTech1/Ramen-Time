"""Load an act checkpoint into an isolated Ramen Time debug app (default: the M3 Audit app).

Never the owner's game: --package com.ramentime.game is refused, because loading
force-stops the app and replaces its campaign file."""

import argparse
import base64
import os
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET
import zipfile


DEFAULT_PACKAGE = "com.ramentime.m3audit"
PROTECTED_PACKAGES = ("com.ramentime.game",)  # the owner's campaign (finished-product plan 0.1)
PREFS = "shared_prefs/market-campaign.xml"
LOCK = "shared_prefs/m3-checkpoint-loader.lock"
# Least-privilege modes matching what Android itself gives an app's preferences:
# shared_prefs/ is drwxrwx--x (771) and its XML files are rw-rw---- (660).
# adb shell (and so run-as started from it) runs with umask 000, so after pm clear
# a plain mkdir/redirection left shared_prefs/ at 777 and the loaded save at 666.
PREFS_DIR_MODE = "771"
PREFS_FILE_MODE = "660"
LOCK_DIR_MODE = "700"
STAGED = f"{LOCK}/market-campaign.xml"
ACTS = ("01-after-opening", "02-seal-03", "03-seal-07", "04-seal-14", "05-before-susano")
ARCHIVE = Path(__file__).resolve().parents[1] / "reports/m2-playtest-checkpoints.zip"
REQUIRED = {
    "fight": b"RTARENA ",
    "opening": b"RTOPEN ",
    "world": b"RTWORLD ",
    "progress": b"RTPROGRESS ",
    "boss": b"RTBOSS ",
    "domain": b"RTDOMAIN ",
}


def validate(payload):
    root = ET.fromstring(payload)
    if root.tag != "map":
        raise ValueError("Checkpoint must be an Android preferences map")
    records = {}
    for element in root.findall("string"):
        key = element.get("name")
        if key in records:
            raise ValueError(f"Duplicate checkpoint record: {key}")
        records[key] = element.text or ""
    for key, header in REQUIRED.items():
        if key not in records or not base64.b64decode(records[key], validate=True).startswith(header):
            raise ValueError(f"Missing or invalid checkpoint record: {key}")


def replace_checkpoint(adb, payload, backup_dir, package):
    # Ask run-as to prove this is an installed debuggable audit package before stopping it.
    adb("shell", "run-as", package, "id")
    adb("shell", "run-as", package, "mkdir", "-p", "shared_prefs")
    # Also repairs a shared_prefs/ left at 777 by an earlier load.
    adb("shell", "run-as", package, "chmod", PREFS_DIR_MODE, "shared_prefs")
    adb("shell", "run-as", package, "mkdir", LOCK)
    try:
        adb("shell", "run-as", package, "chmod", LOCK_DIR_MODE, LOCK)
    except OSError:
        adb("shell", "run-as", package, "rmdir", LOCK)
        raise
    try:
        adb("shell", "am", "force-stop", package)
        state = adb("shell", "-T", f"run-as {package} sh -c 'if [ -e {PREFS}.bak ] || [ -e {PREFS}.new ]; then echo pending; "
                    f"elif [ -f {PREFS} ]; then echo saved; else echo empty; fi'").strip()
        if state == b"pending":
            raise ValueError("Android has an unfinished preference write. Reopen the audit app and exit to its lobby first.")
        if state == b"saved":
            current = adb("exec-out", "run-as", package, "cat", PREFS)
            backup_dir.mkdir(parents=True, exist_ok=True)
            with tempfile.NamedTemporaryFile(dir=backup_dir, prefix="m3-", suffix=".xml", delete=False) as backup:
                backup.write(current)
            if Path(backup.name).read_bytes() != current:
                raise OSError("Local backup verification failed")
            print(f"Previous audit checkpoint backed up to {backup.name}", flush=True)
        elif state != b"empty":
            raise ValueError(f"Unexpected audit checkpoint state: {state!r}")

        adb("shell", "-T", f"run-as {package} sh -c 'cat > {STAGED}'", data=payload)
        if adb("exec-out", "run-as", package, "cat", STAGED) != payload:
            raise OSError("Staged checkpoint differs from its input")
        # Set the mode before the rename, so the save is never visible at 666.
        # run-as owns the file, so it may chmod it; mv keeps the mode.
        adb("shell", "run-as", package, "chmod", PREFS_FILE_MODE, STAGED)
        adb("shell", "run-as", package, "mv", "-f", STAGED, PREFS)
        if adb("exec-out", "run-as", package, "cat", PREFS) != payload:
            raise OSError("Saved checkpoint readback differs from its input")
    finally:
        adb("shell", "run-as", package, "rm", "-f", STAGED)
        adb("shell", "run-as", package, "rmdir", LOCK)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--serial", required=True, help="Device serial from adb devices -l")
    default_adb = Path(os.environ.get("LOCALAPPDATA", "")) / "Android/Sdk/platform-tools/adb.exe"
    parser.add_argument("--adb", default=str(default_adb) if default_adb.is_file() else "adb")
    parser.add_argument("--backups", type=Path, default=Path("build-host/m3-checkpoint-backups"))
    parser.add_argument("--package", default=DEFAULT_PACKAGE,
                        help=f"Debuggable test package to load into (default {DEFAULT_PACKAGE}, e.g. com.ramentime.hwtest)")
    parser.add_argument("--checkpoints", type=Path,
                        help="Directory from tools/package-m2-checkpoints.py; --act then reads <dir>/<act>/market-campaign.xml "
                             "instead of reports/m2-playtest-checkpoints.zip")
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--act", choices=ACTS)
    source.add_argument("--restore", type=Path, help="Previously backed up audit preferences")
    args = parser.parse_args()
    if args.package in PROTECTED_PACKAGES:
        parser.exit(2, f"Refusing --package {args.package}: it holds the owner's campaign. Use com.ramentime.hwtest.\n")
    if args.checkpoints is not None and not args.act:
        parser.exit(2, "--checkpoints needs --act\n")

    def adb(*command, data=None):
        result = subprocess.run(
            [args.adb, "-s", args.serial, *command], input=data, capture_output=True, timeout=30,
        )
        if result.returncode:
            raise OSError(result.stderr.decode(errors="replace").strip()
                          or result.stdout.decode(errors="replace").strip()
                          or f"adb exited {result.returncode}")
        return result.stdout

    try:
        if args.act and args.checkpoints is not None:
            payload = (args.checkpoints / args.act / "market-campaign.xml").read_bytes()
        elif args.act:
            with zipfile.ZipFile(ARCHIVE) as archive:
                payload = archive.read(f"{args.act}/market-campaign.xml")
        else:
            payload = args.restore.read_bytes()
        validate(payload)
        replace_checkpoint(adb, payload, args.backups, args.package)
    except (OSError, ValueError, ET.ParseError, zipfile.BadZipFile, KeyError, subprocess.TimeoutExpired) as error:
        parser.exit(1, f"Checkpoint load failed: {error}\n")
    print(f"Checkpoint installed and verified in {args.package}. Open the app and choose Continue game.")


if __name__ == "__main__":
    main()
