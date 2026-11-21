# Controller Layout Format v1

Status: **version 1, frozen for Milestone E.** This document is the shared
interface contract between the RAMEN CONTROLLER STUDIO (Milestone E, owns
this format), the wireless controller system (Milestone B, consumes it), and
the web controller page (Milestone C, renders it). It is a serialization
format only: it defines no gameplay behavior, no network protocol, and no
input-manager behavior.

Ownership boundary (Boss, 2026-11-15): E owns the layout JSON, control
positions, and the visual editor. B owns the network protocol,
authentication, and pairing. The existing input manager owns logical player
inputs and device assignments. The native sim owns authoritative gameplay
state. Nothing in this format modifies any of those.

## 1. Action enumeration (authoritative)

Button controls bind actions by name. The names are EXACTLY the eleven actions
in `MappingProfile.ACTIONS`
(`app/src/main/java/com/ramentime/game/controllers/MappingProfile.java`),
verified against code 2026-11-20. Do not rename, do not invent actions, do
not add actions here. The enumeration is a serialization of the existing
actions, not a new input model.

1. `Confirm`
2. `Dodge`
3. `Collect`
4. `Soy sauce`
5. `Throw`
6. `Guard`
7. `Explore`
8. `Pause`
9. `Map`
10. `Charge`
11. `Lock on`

The Java validator reads this list from `MappingProfile.ACTIONS` directly, so
the accepted set can never drift from code. The Studio's JavaScript model
carries a literal copy of the same eleven names; drift between the two is caught
by the shared fixture (section 8), which covers all eleven actions and must pass
the Java validator.

Analog input is NOT action-bound. Sticks, the D-pad, and triggers carry a
`role` / `side` (section 4) and map to the existing logical axes
(`NormalizedGamepad`: stick X/Y, aim X/Y, hat X/Y, triggers L/R). The layout
format does not define how those axes reach the sim; that is the input
manager's job.

## 2. Top-level schema

A layout is one JSON object. Unknown top-level fields are ignored (with a
warning, section 6); this is the forward-compatibility rule. Required fields
are rejected when missing, with named errors (section 6).

| Field | Type | Required | Default | Rule |
|---|---|---|---|---|
| `format` | string | yes | — | Must be exactly `"ramen-layout"`. |
| `version` | integer | yes | — | Must be `1`. Other versions are rejected. |
| `name` | string | yes | — | 1 to 64 characters, non-blank. |
| `orientation` | string | no | `"any"` | `"landscape"`, `"portrait"`, or `"any"`. Advisory: the Studio shows the layout in the named orientation; the controller page may honor or ignore it. |
| `meta` | object | no | `{}` | Free-form provenance. Recognized keys: `author`, `description`, `created`, `source` (all strings). Unknown meta keys are ignored. |
| `controls` | array | yes | — | 1 to 64 control objects. |

## 3. Common control fields

Every control object carries these fields. Only `id` and `type` are
required; the rest have defaults, so a minimal control is two lines.

| Field | Type | Required | Default | Rule |
|---|---|---|---|---|
| `id` | string | yes | — | 1 to 32 characters, non-blank, unique within the layout. |
| `type` | string | yes | — | `"stick"`, `"button"`, `"dpad"`, or `"trigger"`. |
| `anchor` | string | no | `"center"` | One of the nine anchors in section 5. |
| `dx` | number | no | `0` | Finite, in [-1, 1]. Center offset from the anchor, fraction of viewport width. Positive is right. |
| `dy` | number | no | `0` | Finite, in [-1, 1]. Center offset from the anchor, fraction of viewport height. Positive is down. |
| `w` | number | no | per-type (below) | Finite, in (0, 1]. Fraction of viewport width. |
| `h` | number | no | per-type (below) | Finite, in (0, 1]. Fraction of viewport height. |
| `rotation` | number | no | `0` | Finite, in [0, 360]. Degrees, clockwise. Visual only: hit testing uses the axis-aligned bounding box of the rotated rect. |
| `opacity` | number | no | `1` | Finite, in [0, 1]. |
| `label` | string | no | derived (below) | 0 to 24 characters. Empty string means no visible label. |
| `visible` | boolean | no | `true` | Hidden controls are stored but not rendered and produce no input. |
| `hitScale` | number | no | `1` | Finite, in [0.5, 2]. Hitbox scale about the control center: the touch hitbox is the visual rect scaled by this factor. Values above 1 enlarge small targets for accessibility; values below 1 shrink overlapping targets. |

Default sizes (fractions of viewport width x height) and default labels:

| Type | Default `w` | Default `h` | Default label |
|---|---|---|---|
| `stick` | 0.16 | 0.30 | `"Move stick"` / `"Aim stick"` (by role) |
| `button` | 0.07 | 0.13 | The action name |
| `dpad` | 0.14 | 0.26 | `"D-pad"` |
| `trigger` | 0.10 | 0.08 | `"Left trigger"` / `"Right trigger"` (by side) |

## 4. Type-specific fields

### 4.1 `stick`

| Field | Type | Required | Default | Rule |
|---|---|---|---|---|
| `role` | string | yes | — | `"move"` (left stick: stick X/Y) or `"aim"` (right stick: aim X/Y). |
| `deadZone` | number | no | `0.2` | Finite, in [0, 0.9]. Deflection below this radius reports neutral. Same semantics as the profile dead zone. |
| `mode` | string | no | `"fixed"` | `"fixed"` (stick base stays where placed) or `"floating"` (base recenters on touch-down within the control rect). |
| `curve` | string | no | `"linear"` | `"linear"` or `"ease"` (gentle low-end response curve). Curve math is the controller page's job; the format only names the curve. |
| `radius` | number | no | `0.08` | Finite, in (0, 0.5]. Thumb travel radius, fraction of min(viewport width, viewport height). |

A layout SHOULD have at most one `move` stick and one `aim` stick; duplicates
are not rejected (the Studio warns), because a layout may legitimately offer
alternates.

### 4.2 `button`

| Field | Type | Required | Default | Rule |
|---|---|---|---|---|
| `action` | string | yes | — | One of the eleven actions in section 1, exact spelling. |
| `shape` | string | no | `"circle"` | `"circle"` or `"rounded-rect"`. Visual only. |

Multiple buttons MAY bind the same action (for example, a large and a small
Confirm for accessibility). This is not an error and not a warning.

### 4.3 `dpad`

| Field | Type | Required | Default | Rule |
|---|---|---|---|---|
| `diagonals` | boolean | no | `true` | Whether diagonal directions register. |

The D-pad reports hat X/Y. It carries no action binding.

### 4.4 `trigger`

| Field | Type | Required | Default | Rule |
|---|---|---|---|---|
| `side` | string | yes | — | `"left"` or `"right"`. |

Triggers are analog (trigger L/R axes). They carry no action binding. A
layout SHOULD have at most one trigger per side; duplicates are not rejected.

Fields belonging to another type are ignored with a warning (for example, an
`action` on a `stick`). This keeps the format forgiving of editor
copy-paste while keeping the parsed model clean.

## 5. Anchoring and adaptation (exact rules)

All geometry is resolution-independent. Coordinates are fractions of the
viewport, never pixels. A layout authored on one phone renders on any other
phone by recomputing the same math against the new viewport.

Anchor points, in normalized viewport coordinates (x right, y down, origin
top-left):

| Anchor | Point |
|---|---|
| `top-left` | (0, 0) |
| `top-center` | (0.5, 0) |
| `top-right` | (1, 0) |
| `center-left` | (0, 0.5) |
| `center` | (0.5, 0.5) |
| `center-right` | (1, 0.5) |
| `bottom-left` | (0, 1) |
| `bottom-center` | (0.5, 1) |
| `bottom-right` | (1, 1) |

Control rect, given viewport size W x H:

```
cx = anchorX + dx          cy = anchorY + dy
left   = (cx - w / 2) * W  top    = (cy - h / 2) * H
right  = (cx + w / 2) * W  bottom = (cy + h / 2) * H
```

So `(dx, dy)` is the offset of the control CENTER from the anchor point.
A control anchored `bottom-left` with `dx = 0.1, dy = -0.2` sits near the
bottom-left corner on every screen, whatever the aspect ratio. A control
anchored `center` stays centered.

Adaptation rules:

1. Recompute the rect per viewport from the anchor math above. Never cache
   pixel positions across viewports.
2. The rect is the visual rect. The hitbox is the visual rect scaled by
   `hitScale` about its center, then (if `rotation` is nonzero) replaced by
   its axis-aligned bounding box.
3. Controls whose rect extends beyond the viewport are legal but warned
   (`W_OFFSCREEN`). The authoring rule is: keep controls inside the viewport
   at the target aspect ratio; the Studio warns, the validator does not
   reject, because a control may be intentionally half off-screen on one
   aspect and fully visible on another.
4. Overlapping controls are legal but warned (`W_OVERLAP`). Overlap is
   measured on visual rects of visible controls only.

### Safe areas

The format carries no device data, so safe-area compliance cannot be
evaluated by the format validator. It is evaluated by the Studio against the
selected device preset's insets (see `tools/ramen-controller-studio/`), and
by the controller page against the live `env(safe-area-inset-*)` values at
render time. The authoring rule: keep interactive controls inside the safe
area of every device the layout targets; the Studio shows the safe-area
boundary and warns on intrusion. A layout that intrudes on one device's
notch but not another's is still a valid layout; the Studio's device
switcher exists to check this.

## 6. Validation: named errors and warnings

The Java validator (`LayoutFormat`, Android-free, JVM-tested) is the
authoritative implementation. The Studio's JavaScript model mirrors the same
rules and the same error codes for import-time feedback; if the two ever
disagree, the Java validator wins and the Studio is fixed.

Errors are fatal: the layout is rejected. The error carries a code and a
human-readable message naming the control and field involved.

| Code | Meaning |
|---|---|
| `E_JSON` | Malformed JSON, duplicate keys in one object, or nesting deeper than 32 levels. |
| `E_TOO_LARGE` | Input exceeds 64 KiB. Layouts are small data; anything larger is not a layout. |
| `E_FORMAT` | Missing `format` field, or a value other than `"ramen-layout"`. |
| `E_VERSION` | Missing `version`, non-integer `version`, or a version other than `1`. |
| `E_NAME` | Missing, blank, or over-64-character `name`. |
| `E_ORIENTATION` | `orientation` present with a value other than the three allowed. |
| `E_CONTROLS` | Missing `controls`, not an array, empty, or over 64 entries. |
| `E_CONTROL` | A controls entry that is not a JSON object. |
| `E_CONTROL_ID` | Missing, blank, over-32-character, or duplicate `id`. |
| `E_CONTROL_TYPE` | Missing or unknown `type`. |
| `E_ACTION` | Button missing `action`, or an action name outside section 1. |
| `E_ROLE` | Stick missing `role`, or a role outside `"move"` / `"aim"`. |
| `E_SIDE` | Trigger missing `side`, or a side outside `"left"` / `"right"`. |
| `E_ANCHOR` | Unknown `anchor` value. |
| `E_RANGE` | A field outside its allowed range or set: a numeric field out of range, non-finite, or of the wrong JSON type; an enum-valued field (`mode`, `curve`, `shape`) with a value outside its set; or a `label` over 24 characters. The message names the field. |
| `E_FIELD_TYPE` | A non-numeric field of the wrong JSON type (for example, `visible` given as a string, or `label` given as a number). The message names the field. |

Warnings are advisory: the layout is accepted, and the warnings are reported
alongside it. The Studio surfaces warnings in the editor; the game logs them
at layout load and otherwise ignores them.

| Code | Meaning |
|---|---|
| `W_UNKNOWN_FIELD` | An unrecognized field on the layout, a control, or `meta`. Ignored. |
| `W_OFFSCREEN` | A visible control's rect extends beyond the viewport. |
| `W_OVERLAP` | Two visible controls' rects intersect. |

## 7. Canonical serialization and round-trip

The validator's serializer is deterministic: fixed key order (the order the
fields appear in sections 2-4), all defaults applied, no extra whitespace
beyond the standard pretty form (2-space indent). Two parses of the same
input serialize byte-identically.

Round-trip rule: `parse(serialize(parse(json)))` must be structurally equal
to `parse(json)` — same controls, same fields, same values. The checks pin
this for every preset and for the shared fixture. Structural equality, not
byte equality, is the rule across implementations: the Studio's JavaScript
serializer and the Java serializer may differ in number formatting, but the
parsed models must be identical.

## 8. Shared fixture (Milestone B integration)

`tests/java/fixtures/studio-layout-export-v1.json` is a valid layout
produced by the Studio's OWN export code path (not hand-written): the
Standard Console preset, parsed through the Studio model, edited once
through the model API (renamed, one control nudged, provenance recorded in
`meta`), and serialized by the Studio export function. It covers all eleven
actions, both stick roles, the D-pad, and both trigger sides.

`tests/java/fixtures/studio-layout-export-v1.expected.json` is the expected
parsed form: the Java validator's canonical serialization of the fixture.
Milestone B's integration test consumes both files: parse the fixture, and
compare the parsed form to the expected file. Regenerate the expected file
only by running the Java validator against the fixture; never hand-edit it.

Fixture generation is reproducible: see
`tools/ramen-controller-studio/gen-fixture.js` (Node, no dependencies).

## 9. Presets

Eight starter presets ship as JSON under
`tools/ramen-controller-studio/presets/`. They are data, not code, and they
are the canonical copies: the Studio embeds generated copies for its
`file://` operation (see `gen-presets.py`; never hand-edit the generated
file). All eight validate, and all eight round-trip unchanged. The default
layout is Standard Console.

| Preset | File | Notes |
|---|---|---|
| Standard Console | `standard-console.json` | Familiar console layout. All eleven actions. Default. |
| Compact Phone | `compact-phone.json` | Smaller controls, tighter to the corners. All eleven actions. |
| Large Hands | `large-hands.json` | Larger controls, wider spacing. All eleven actions. |
| Small Hands | `small-hands.json` | Smaller controls, closer to the bottom corners. All eleven actions. |
| Left-Handed | `left-handed.json` | Mirrored: sticks and buttons swap sides. All eleven actions. |
| Accessibility | `accessibility.json` | Large buttons, labels on, full opacity, enlarged hitboxes. All eleven actions. |
| Minimal Combat | `minimal-combat.json` | Combat essentials only: sticks, Confirm, Dodge, Throw, Guard, Charge, Pause. |
| Custom | `custom.json` | Minimal starter skeleton for a new layout: two sticks, four buttons. |

## 10. Versioning

Version 1 is the only version. A future version 2 MUST be a new `version`
value with a new document (`layout-format-v2.md`); v1 files must keep
parsing under v1 rules forever. Minor additions that do not change the
meaning of existing fields (new optional fields, new control types) are
version-1-compatible only if old parsers ignore them safely per section 6;
anything else is a new version. The `format` discriminator exists so a
future unrelated JSON blob is never mistaken for a layout.
