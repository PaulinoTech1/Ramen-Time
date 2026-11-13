#!/usr/bin/env python3
"""Generate gameplay/name_policy_tables.h from the Unicode Character Database.

The display-name policy needs a principled "renders nothing on its own"
set: the curated combining-mark table it replaced was a structural hole
(G-035 M-H1: U+3164, U+115F, U+2800, U+180F, Default_Ignorable ranges,
and hundreds of Mn/Mc/Cf code points passed as blank names). This script
derives the set from UCD data instead of hand-curating it:

  non-visible = Default_Ignorable_Code_Point
              + general categories Mn, Me, Cf, Zs
              + the Hangul fillers (U+115F, U+1160, U+3164, U+FFA0)
              + U+2800 BRAILLE PATTERN BLANK

  trailing marks = general categories Mn, Mc (may legitimately trail a
  visible base: accents, vowel signs, variation selectors)

Python's unicodedata module exposes general categories but not the
Default_Ignorable_Code_Point derived property, so that property is
constructed from its explicit range list in DerivedCoreProperties.txt
(see DEFAULT_IGNORABLE below) and cross-checked: every code point in
the explicit list must have a category in {Mn, Me, Cf, Zs, Cn} or be
one of the four known Lo fillers. A typo in the list (a range swallowing
real letters, digits, or punctuation) fails the script.

The generated header is CHECKED IN: the C++ build has no Python step,
so the table is data, and this script is its provenance. Regenerating
with a different UCD version changes kNamePolicyUnicodeVersion and the
ranges; the test suite pins the version string so a regeneration is a
deliberate change, not drift. Version skew caveat: a code point
unassigned in the pinned UCD version counts as visible (tofu); a later
UCD may assign it as a mark or format character, and only a regeneration
picks that up. The pinned version is recorded in the generated file.

Official UCD 15.0.0 input files this construction was verified against
(G-039: independent derivation from these files byte-matches the header;
sha256):
  DerivedCoreProperties.txt d367290bc0867e6b484c68370530bdd1a08b6b32404601b8c7accaf83e05628d
  DerivedGeneralCategory.txt fe29a45c0882500e591140aaa5c4f5067e6a5d746806148af34400c48b9c06f9
  UnicodeData.txt 806e9aed65037197f1ec85e12be6e8cd870fc5608b4de0fffd990f689f376a73

Bump procedure: to move the pin to a newer UCD version, re-derive the
DEFAULT_IGNORABLE literal from that version's official
DerivedCoreProperties.txt, update the expected count in the self-check
below, regenerate the header, update the version pin test, and record
the new files' checksums here. Never silently track "latest": the pin
is deliberate (G-039 verdict 3).

Usage: python3 tools/generate_name_policy_tables.py [output-path]
Output defaults to gameplay/name_policy_tables.h next to this script's
parent directory. The output is deterministic: same UCD version in,
byte-identical file out (verified by running twice and diffing).
"""

import sys
import unicodedata
from pathlib import Path

# Default_Ignorable_Code_Point, explicit range list from
# DerivedCoreProperties.txt (Unicode 15.0.0; the property is stable
# across recent versions, but the script re-derives the category
# cross-check from the running interpreter's UCD). L-G1: this literal
# must equal the official property exactly (4174 code points); an
# earlier revision omitted U+00AD and U+180F, which only survived
# through the category union. The self-check in main() asserts the
# count and both points, so a stale literal fails loudly.
DEFAULT_IGNORABLE = [
    (0x00AD, 0x00AD),
    (0x034F, 0x034F),
    (0x061C, 0x061C),
    (0x115F, 0x1160),
    (0x17B4, 0x17B5),
    (0x180B, 0x180F),
    (0x200B, 0x200F),
    (0x202A, 0x202E),
    (0x2060, 0x206F),
    (0x3164, 0x3164),
    (0xFE00, 0xFE0F),
    (0xFEFF, 0xFEFF),
    (0xFFA0, 0xFFA0),
    (0xFFF0, 0xFFF8),
    (0x1BCA0, 0x1BCA3),
    (0x1D173, 0x1D17A),
    (0xE0000, 0xE0FFF),
]

# Fillers and blanks that render as nothing but are not marks, formats,
# or Default_Ignorable: Hangul fillers are Lo, braille blank is So.
EXTRA_NON_VISIBLE = [0x115F, 0x1160, 0x3164, 0xFFA0, 0x2800]

# Code points that MUST be classified non-visible (every point Grok
# demonstrated in G-030/G-035, plus the structural cases). The script
# fails if any of these escapes the generated set.
MUST_BE_NON_VISIBLE = [
    0x034F, 0x061C, 0x115F, 0x1160, 0x180B, 0x180D, 0x180E, 0x180F,
    0x200B, 0x200C, 0x200D, 0x202A, 0x202E, 0x2060, 0x2066, 0x206F,
    0x2800, 0x3164, 0xFE00, 0xFE0F, 0xFEFF, 0xFFA0, 0xFFF0, 0xFFF8,
    0x00AD, 0x00A0, 0x3000, 0x2003, 0x0301, 0x036F,
    0x0600, 0x0605, 0x06DD, 0x070F, 0x0890, 0x0891, 0x08E2,
    0x110BD, 0x110CD, 0x13430, 0x1343F,
    0x0C3C, 0xA8E0, 0x1E8D0, 0x11300, 0x11301, 0x1D167, 0x1D169,
    0x1BCA0, 0x1BCA3, 0x1D173, 0x1D17A, 0xE0080, 0xE00FF, 0xE01F0,
    0xE0FFF, 0xE0100, 0x17B4, 0x17B5,
]

# Code points that MUST stay visible (positive pins: over-rejection
# breaks legitimate names).
MUST_BE_VISIBLE = [
    0x0041,  # 'A'
    0x093E,  # DEVANAGARI VOWEL SIGN AA (Mc: spacing mark, draws)
    0x1F3FB,  # EMOJI MODIFIER FITZPATRICK TYPE-1-2 (Sk)
    0xFFFC,  # OBJECT REPLACEMENT CHARACTER (So)
    0x2764,  # HEAVY BLACK HEART (So)
    0x1F468,  # MAN (So)
    0x0378,  # unassigned in UCD 15.0 (Cn: tofu, accepted per A-H6)
]

# Known Lo fillers: the only letters allowed inside the explicit
# Default_Ignorable ranges.
KNOWN_LO_FILLERS = {0x115F, 0x1160, 0x3164, 0xFFA0}


def merge_ranges(code_points):
    """Merge a set of code points into sorted [first, last] ranges."""
    ranges = []
    for cp in sorted(code_points):
        if ranges and cp == ranges[-1][1] + 1:
            ranges[-1][1] = cp
        else:
            ranges.append([cp, cp])
    return [(a, b) for a, b in ranges]


def format_ranges(ranges, per_line=6):
    lines = []
    for i in range(0, len(ranges), per_line):
        chunk = ranges[i:i + per_line]
        lines.append("  " + ",".join("{0x%04X,0x%04X}" % r for r in chunk) + ",")
    return "\n".join(lines)


def main():
    version = unicodedata.unidata_version
    print("UCD version: %s" % version)

    # Cross-check the explicit Default_Ignorable list against the
    # running interpreter's categories. A range swallowing real letters
    # (other than the known fillers), digits, or punctuation is a typo.
    histogram = {}
    for first, last in DEFAULT_IGNORABLE:
        for cp in range(first, last + 1):
            cat = unicodedata.category(chr(cp))
            histogram[cat] = histogram.get(cat, 0) + 1
            if cat.startswith("L") and cp not in KNOWN_LO_FILLERS:
                sys.exit("FAIL: explicit list covers letter U+%04X (%s)" % (cp, cat))
            if cat.startswith(("N", "P", "S", "Z")):
                sys.exit("FAIL: explicit list covers U+%04X (%s)" % (cp, cat))
    print("Default_Ignorable category histogram: %s" % histogram)

    # L-G1: the literal must equal the official property exactly. A
    # missing reserved (Cn) range would not be saved by the category
    # union and the histogram cross-check above would not catch it, so
    # assert the count and the two points a stale literal once lost.
    # Update this count when the UCD pin is bumped (see header).
    di_points = set()
    for first, last in DEFAULT_IGNORABLE:
        di_points.update(range(first, last + 1))
    if len(di_points) != 4174 or 0x00AD not in di_points or 0x180F not in di_points:
        sys.exit("FAIL: DEFAULT_IGNORABLE literal != official Default_Ignorable (4174 code points)")
    print("Default_Ignorable literal: 4174 code points, U+00AD and U+180F present")

    non_visible = set()
    trailing_marks = set()
    for cp in range(0x110000):
        cat = unicodedata.category(chr(cp))
        if cat in ("Mn", "Me", "Cf", "Zs"):
            non_visible.add(cp)
        if cat in ("Mn", "Mc"):
            trailing_marks.add(cp)
    for first, last in DEFAULT_IGNORABLE:
        non_visible.update(range(first, last + 1))
    non_visible.update(EXTRA_NON_VISIBLE)

    for cp in MUST_BE_NON_VISIBLE:
        if cp not in non_visible:
            sys.exit("FAIL: U+%04X (%s) escapes the non-visible set"
                     % (cp, unicodedata.category(chr(cp))))
    for cp in MUST_BE_VISIBLE:
        if cp in non_visible:
            sys.exit("FAIL: U+%04X (%s) wrongly classified non-visible"
                     % (cp, unicodedata.category(chr(cp))))
    print("self-checks pass: %d must-be-non-visible, %d must-be-visible"
          % (len(MUST_BE_NON_VISIBLE), len(MUST_BE_VISIBLE)))

    nv_ranges = merge_ranges(non_visible)
    tm_ranges = merge_ranges(trailing_marks)
    print("non-visible: %d code points in %d ranges" % (len(non_visible), len(nv_ranges)))
    print("trailing marks: %d code points in %d ranges" % (len(trailing_marks), len(tm_ranges)))

    out_path = Path(sys.argv[1]) if len(sys.argv) > 1 else (
        Path(__file__).resolve().parent.parent / "gameplay" / "name_policy_tables.h")
    content = """#pragma once
// GENERATED by tools/generate_name_policy_tables.py from the Unicode
// Character Database (UCD version %s). DO NOT HAND-EDIT: regenerate
// with the script. The non-visible set is Default_Ignorable_Code_Point
// + general categories Mn, Me, Cf, Zs + the Hangul fillers (U+115F,
// U+1160, U+3164, U+FFA0) + U+2800 BRAILLE PATTERN BLANK. The trailing
// mark set is general categories Mn and Mc. See the script header for
// the construction, the cross-checks, and the version-skew caveat.
namespace ramen {
inline constexpr const char* kNamePolicyUnicodeVersion="%s";
inline constexpr int kNamePolicyNonVisibleRanges[][2]={
%s
};
inline constexpr int kNamePolicyTrailingMarkRanges[][2]={
%s
};
}
""" % (version, version, format_ranges(nv_ranges), format_ranges(tm_ranges))
    out_path.write_text(content, encoding="utf-8", newline="\n")
    print("wrote %s (%d bytes)" % (out_path, len(content.encode("utf-8"))))


if __name__ == "__main__":
    main()
