"""Seeded chaos event generator for Ramen-Time HID benches.

Pure generator functions returning event dicts; no adb, no hardware, no
side effects, so the module imports host-side and a host test can assert
determinism: the same (profile, seed, count) always yields the same
event stream.

Profiles (shared with the Java ChaosGamepad and the C++ chaos_input
suite, same names, same intent):
- JITTER: randomized hold timing and axis jitter only.
- STORM: bursty holds, simultaneous multi-pad input, conflicting
  directions across pads and stick-vs-hat.
- CHURN: random virtual-pad connect/disconnect, dropped and duplicated
  inputs.

An event dict has keys:
  pad: int, 1..12 (the HID pad id)
  buttons: int, bitmask in the bench report byte (bit 0 = Confirm)
  x, y: int, -127..127 (stick deflection)
  hat: int, 0..7 direction or 15 centred
  map: int, 0/1 (the BUTTON_1 map button, second report byte low bit)
  connect: True / False / None (pad (re)connects, disconnects, no change)
  dropped: bool (True when the event is a dropped input: send nothing)
Use to_hid_report() for the fullrun_verify.py report shape
[b, 0, x, y, map | hat<<4] and to_bench_report() for the
ramen-12pad-bench.py shape [b, 0, x, y].
"""

import random

PROFILES = ("JITTER", "STORM", "CHURN")
DEFAULT_SEED = 20261207


def describe(profile, seed, count):
    return "CHAOS profile=%s seed=%d ticks=%d" % (profile, seed, count)


def chaos_events(profile, seed=DEFAULT_SEED, count=120, pads=12):
    """Deterministic chaos event stream for one profile and seed."""
    if profile not in PROFILES:
        raise ValueError("unknown chaos profile: %r (want one of %s)" % (profile, PROFILES))
    rng = random.Random(seed)
    events = []
    for _ in range(count):
        pad = 1 + rng.randrange(pads)
        ev = {"pad": pad, "buttons": 0, "x": 0, "y": 0, "hat": 15,
              "map": 0, "connect": None, "dropped": False}
        if profile == "JITTER":
            ev["x"] = rng.randint(-40, 40)
            ev["y"] = rng.randint(-40, 40)
            if rng.random() < 0.1:
                ev["x"] = 0
            if rng.random() < 0.1:
                ev["y"] = 0
            if rng.random() < 0.05:
                ev["buttons"] = 1
        elif profile == "STORM":
            # Conflicting directions across pads: neighbours disagree.
            sign = 1 if pad % 2 == 0 else -1
            ev["x"] = sign * rng.randint(60, 127)
            ev["y"] = (-sign) * rng.randint(60, 127)
            # Stick-vs-hat conflict: the hat points the other way.
            ev["hat"] = (2 if sign < 0 else 6)
            if rng.random() < 0.5:
                ev["buttons"] = 1 << rng.randrange(3)
            if rng.random() < 0.1:
                ev["map"] = 1
        else:  # CHURN
            roll = rng.random()
            if roll < 0.15:
                ev["connect"] = rng.random() < 0.5
                if ev["connect"] is False:
                    ev["dropped"] = True
            elif roll < 0.30:
                ev["dropped"] = True  # dropped input: send nothing
            elif roll < 0.45 and events:
                # Duplicated input: repeat the previous event exactly.
                ev = dict(events[-1])
                ev["pad"] = pad
            else:
                ev["x"] = rng.randint(-127, 127)
                ev["y"] = rng.randint(-127, 127)
                if rng.random() < 0.2:
                    ev["buttons"] = 1
        events.append(ev)
    return events


def to_hid_report(ev):
    """fullrun_verify.py report shape: [b, 0, x, y, map | hat<<4]."""
    return [ev["buttons"] & 0xFF, 0, ev["x"] % 256, ev["y"] % 256,
            (ev["map"] & 1) | ((ev["hat"] & 0xF) << 4)]


def to_bench_report(ev):
    """ramen-12pad-bench.py report shape: [b, 0, x, y]."""
    return [ev["buttons"] & 0xFF, 0, ev["x"] % 256, ev["y"] % 256]


def selftest():
    for profile in PROFILES:
        a = chaos_events(profile, 42, 50)
        b = chaos_events(profile, 42, 50)
        assert a == b, "%s is not deterministic" % profile
        c = chaos_events(profile, 43, 50)
        assert a != c, "%s ignores its seed" % profile
        assert len(a) == 50 and all(isinstance(e, dict) for e in a)
    assert chaos_events("JITTER", 7, 10)[0]["pad"] in range(1, 13)
    try:
        chaos_events("NOPE", 1, 1)
    except ValueError:
        pass
    else:
        raise AssertionError("unknown profile must raise ValueError")
    return "ramen_chaos selftest: 3 profiles deterministic, seeds matter"


if __name__ == "__main__":
    print(selftest())
