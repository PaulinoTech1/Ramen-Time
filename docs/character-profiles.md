# Character Profiles

Expansion Phase B (2026-11-12). Persistent player identity for the
twelve-player expansion, separate from controller slot, session
presence, and the fixed four-player gameplay arrays. Implementation:
`gameplay/character_profiles.h`. Tests: `tests/character_profile_tests.cpp`
(ctest `character_profile`, runner `tests/run-character-profile.cmd`).

## What a profile is

One human's character: a stable id, a customizable display name, an
appearance, and personal progression (level, loadout, mastery, personal
progress, statistics, preferences). Identity is the ProfileId only.
Profiles are never keyed by display name, and display names are never
used as filenames or storage keys. Two profiles may share a name. A
rename never resets progression. Deletion requires explicit
confirmation through the API (`removeProfile` with `confirmed=true`);
the confirmation UI lands in Phase F.

Profiles are not wired into gameplay in this phase. The session still
runs the fixed four identities from `gameplay/players.h`, and the
original four templates match those identities exactly (name, color,
blurb). Wiring profiles to slots lands in Phase E; the character
select UI lands in Phase F; migration of existing saves landed in
Phase C (docs/save-separation-migration.md). Existing save records are untouched: RTLEVEL, RTLOADOUT, and
RTMASTERY round-trip byte-identically (pinned by the profile suite).

## ProfileId

`ProfileId` is a `uint64_t`, assigned monotonically from 1 by the
roster (`nextId`), never reused after a delete, never 0. It is distinct
from controller device ids, from player slot numbers, and from display
names. The roster holds at most 32 profiles (`kMaxProfiles`); the 33rd
create is refused. The id counter lives in the roster record, so ids
stay stable across restarts. The counter is bounded by INT64_MAX
(`kMaxNextProfileId`): ids cross the JNI boundary as `jlong`
(Phase C wired the roster persistence), and an unbounded counter let
a rehashed record with
`nextId` UINT64_MAX (or a wrapped `-1`) brick creation forever;
creation stops one id short of the bound so the roster stays loadable
after the last create. Phase C precondition (G-030 M-4), enforced
structurally by the ProfileStore commit watermark: the roster
must be committed before a ProfileId is used anywhere else, or a
crash between the two lets a checkpoint restore rewind `nextId` and
reuse an id.

## Templates

Twelve default templates. The first four are the original characters,
unchanged. The eight new templates start from the same baseline as a
fresh original (level 1, zero XP, starting loadout, zero mastery), so
no template is mechanically superior in either direction; parity is
pinned by tests comparing full combat builds.

| # | Name | Role | Symbol | Silhouette |
|---|------|------|--------|------------|
| 1 | June | the regular | bowl | standard |
| 2 | Theo | the night-shift cook's kid | moon | tall |
| 3 | Wren | the student | feather | compact |
| 4 | Sol | the night owl | star | standard |
| 5 | Noor (PROVISIONAL) | the late-night ramen courier | lantern | tall |
| 6 | Pax | the amateur broth engineer | wave | broad |
| 7 | Ember | the Worcester art-scene regular | flame | compact |
| 8 | Nori | the skeptical culinary student | leaf | standard |
| 9 | Ciel | the observant market wanderer | sun | tall |
| 10 | Lou | the enthusiastic ramen reviewer | spoon | broad |
| 11 | Inez | the quiet neighborhood regular | egg | compact |
| 12 | Reed | the experimental home chef | chopsticks | standard |

PROVISIONAL NAME: template 5 is the spec's "Mara", renamed to "Noor"
as a working name because "Mara" collides with the existing NPC Mara
the Kind Employee (`gameplay/worcester_npcs.h`) and
`MemorySubject::Mara`. The test suite pins "Noor" so a rename is a
deliberate change. Boss-renameable; the rename decision is owed.

Name audit (2026-11-12, by grep over `gameplay/`, `docs/narrative_canon.md`,
`docs/geno.md`): the other seven new names do not collide with any NPC,
chat, or area-dialogue name. One homonym is noted, not a collision:
"Nori" is also an ingredient id (`nori` in the ingredient catalog), a
different namespace from display names; the spec mandates the name, so
it stands, and UI text must never confuse the two.

Appearance is color plus symbol plus silhouette variant (standard,
tall, broad, compact). Every template has a distinct color and a
distinct symbol: status is never carried by color alone. Renderer
consumption of symbol and silhouette lands in Phases F/I.

## Display-name policy

Enforced by `validDisplayName`, pinned case by case in tests:

- Valid UTF-8, strictly decoded: no overlong encodings, no UTF-16
  surrogates, no code points above U+10FFFF, no truncated sequences.
- 1 to 20 Unicode code points, counted as code points, not bytes.
  At most 80 UTF-8 bytes.
- Rejected outright, anywhere in the name: C0/C1 control characters
  (below U+0020, U+007F to U+009F), U+2028/U+2029 line and paragraph
  separators (they would break the line-based record and log formats),
  U+FEFF byte-order mark, bidi controls (U+202A-U+202E, U+2066-U+2069,
  U+200E/U+200F, U+061C: an open override would reorder the HUD label
  and the "..." suffix), invisible format characters (U+200B, U+00AD,
  U+2060-U+206F, U+FFF9-U+FFFB), tag characters (U+E0000-U+E007F),
  private-use code points (all three planes), U+FFFD (a decoding-error
  signal, never a legitimate name), and noncharacters (U+FDD0-U+FDEF
  and every U+nFFFE/U+nFFFF).
- At least one visible code point, where "non-visible" is the
  generated UCD set in `gameplay/name_policy_tables.h`:
  Default_Ignorable_Code_Point + general categories Mn, Me, Cf, Zs +
  the Hangul fillers (U+115F, U+1160, U+3164, U+FFA0) + U+2800
  BRAILLE PATTERN BLANK. The table is generated by
  `tools/generate_name_policy_tables.py` from UCD 15.0.0 (checked in;
  the C++ build has no Python step) and the version is pinned by
  test, so a regeneration is a deliberate change. A name of only
  spaces, only combining marks, only fillers, or only zero-width
  characters renders blank and is rejected. The first code point
  must be visible (no leading non-visible code point); the last
  code point must be visible or a trailing mark (Mn/Mc: accents,
  vowel signs, variation selectors), except U+034F, which is
  rejected trailing. Interior non-visible code points are allowed,
  so ZWJ emoji sequences and accented letters stay valid. A visible
  code point must appear within the first 12 code points (the HUD
  truncation window), so truncation can never produce a label with
  no visible glyph; this is implied by the leading rule today and
  is checked explicitly as defense-in-depth.
- Version-skew caveat: a code point unassigned in the pinned UCD
  version counts as visible (it renders tofu, not blank); a later
  UCD may assign it as a mark or format character, and only a table
  regeneration picks that up. Unassigned code points are accepted
  by design (G-035 A-H6).
- No Unicode normalization: names compare byte-exact. A name and its
  differently-normalized spelling are different names; no folding is
  applied anywhere.
- Duplicate names are allowed: identity is the ProfileId, never the
  name.
- HUD truncation keeps the first 12 code points and appends "..."
  (`truncateDisplayName`); it never splits a UTF-8 sequence, returns
  "" for an invalid name (fail closed), and can never leave a bidi
  override open because valid names contain no bidi controls.
  Truncation may split a ZWJ emoji cluster; that is cosmetic and
  accepted.
- `renameProfile` returns false for both a bad name and an unknown id;
  the ambiguity is by design at the API level (callers that need the
  distinction check `validDisplayName` and `findProfile` first).

Names render through the Android system font stack: all game text
goes through `TextView`s in `GameHudView.java` (system
`sans-serif-medium` / default bold typefaces); there is no custom
bitmap font atlas and no native text rendering. The blank-render
rules above assume system-font shaping, which is why fillers and
format characters that draw nothing must never form a whole label.
Profile display names are not rendered anywhere yet; HUD labels
from display names land in Phase E through the same TextView path.

## Personal progression fields

- `level`: `CharacterLevel` (levels.h), validated by the same rules as
  the party array (`validSingleLevel`, cross-checked against
  `validLevels` by test).
- `loadout`: `PlayerLoadout` (loadouts.h), validated by `validLoadout`
  against the profile's own level.
- `mastery`: `TechniqueMastery` (mastery.h), validated by
  `validMastery`.
- `progress`: achievements mask (9-bit space from quests.h),
  campaigns completed, boss credits (one bit per BossId, 19 bosses):
  personal credit for defeating a boss while participating, distinct
  from the campaign-owned RTBOSS world state.
- `statistics`: sessions played, play ticks, revives given.
- `preferences`: haptics enabled, haptic intensity 0..1, dead zone
  0..0.5. Consumed by later phases; stored and validated now.
  Subnormal (denormal) float values round-trip exactly on both MSVC
  and libstdc++ (pinned by test, G-035 A-H5); the domain is not
  clamped.

No gameplay state is duplicated: the profile holds personal copies of
level/loadout/mastery for the Phase C separation; the live party
arrays remain the combat authority until Phase E wires profiles in.

## Serialization: RTPROFILE 2

Follows the established record pattern: a header line
`RTPROFILE 2 <mealHash(payload)>`, then the payload. The first payload
line is `<nextId> <profileCount>`, then one space-separated line per
profile. The display name is hex-encoded (names may contain spaces and
arbitrary Unicode; hex keeps parsing strict with no escaping rules),
at most 160 hex characters. Floats use max-digits precision, as in
`checkpoint.h`, so round-trips are exact. v2 (expansion Phase H)
appends the supports/guards statistics tokens after revives; v1
payloads still load, with supports/guards zeroed, and re-save as v2.
Load requires round-trip canonicality in the loaded version.

Field order per profile: id, name hex, appearance (r g b symbol
silhouette), level (level xp attributes[7] bossWins repeatWins),
loadout (bowl, ingredients[8], techniques[5], ownedBowls,
ownedIngredients, ownedTechniques), mastery xp[13], progress
(achievements, campaignsCompleted, bossCredits), statistics (sessions,
playTicks, revives, supports, guards), preferences (hapticsEnabled, hapticIntensity,
deadZone).

Load is transactional: a corrupt record (bad magic, version, hash,
structure, or any out-of-range field) is rejected without mutating the
destination. Records larger than 65536 bytes are rejected outright.
Load additionally requires round-trip canonicality: a record whose
text differs from `saveRoster`'s output for the parsed roster is
rejected, so non-canonical spellings (leading zeros, signs, uppercase
hex, CRLF, extra whitespace, hex-float spellings) never load. The
first payload line (`<nextId> <profileCount>`) is parsed strictly
(digits only, overflow-checked against INT64_MAX for `nextId`): the
stream extractor for unsigned types accepts a leading `-` and wraps,
which used to turn a rehashed `-1` into UINT64_MAX.

## Storage design (wired in Phase C)

One SharedPreferences file named `profiles`, one key named `roster`,
holding the Base64 of the RTPROFILE record, committed with the same
`commit()` pattern GameActivity uses for checkpoint records. A JNI
`saveProfiles`/`restoreProfiles` pair, following the
`saveLevels`/`restoreQuests` pattern, moves the record across the
boundary, plus `beginProfileRestore` (transactional restore start)
and `confirmProfilesCommitted` (the M-4 acknowledgment, called only
after the SharedPreferences `commit()` returns true). The JNI size
guard is 65536 (the RTPROFILE cap), not 2048: a full 32-profile
roster exceeds the per-record caps used by the slot arrays. No cloud,
no external database, no new permissions. The roster persists with
the lifecycle save (`persistProfiles`, called from `persistFight`)
and survives New Game (profiles are per-human, not per-campaign).
Java/JNI wiring is IMPLEMENTED_UNVERIFIED on the VM (no JDK, no .cmd
execution); Grok's compile run is owed. Full separation and migration
design: docs/save-separation-migration.md.

## Deferrals recorded

- Character select UI, rename UI, appearance UI, delete confirmation
  UI: Phase F.
- Migration of existing saves into profiles: Phase C (landed;
  docs/save-separation-migration.md).
- Campaign/host ownership and guest credit policy: Phases C/H.
- Profile-to-slot gameplay wiring, HUD labels from display names:
  Phase E.
- Renderer symbol/silhouette consumption: Phases F/I.
- JNI pair and SharedPreferences wiring: Phase C (landed; see
  Storage design above).
