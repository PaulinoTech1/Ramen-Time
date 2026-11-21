/* Generate the shared layout fixture (docs/wireless/layout-format-v1.md §8).
 *
 * The fixture is produced by the Studio's OWN export code path, not
 * hand-written: the Standard Console preset is parsed through the Studio
 * model (validating it, applying defaults), edited once through the model
 * API (renamed, one control nudged, provenance recorded), and serialized
 * by the Studio export function. The output is re-parsed to prove the
 * export is valid, and asserted to cover the full action enumeration, both
 * stick roles, the D-pad, and both trigger sides.
 *
 * Usage: node gen-fixture.js <output-path>
 * No dependencies. The expected parsed form is produced separately by the
 * Java validator (LayoutFormat.serialize) and is never hand-edited.
 */
var fs = require('fs');
var M = require('./layout-model.js');
var presets = require('./presets.js');

function fail(msg) { console.error('gen-fixture: ' + msg); process.exit(1); }

var outPath = process.argv[2];
if (!outPath) fail('usage: node gen-fixture.js <output-path>');

var std = null;
for (var i = 0; i < presets.length; i++) {
  if (presets[i].name === 'Standard Console') std = presets[i];
}
if (!std) fail('Standard Console preset not found in presets.js');

/* Parse through the Studio model: validates + applies defaults. */
var parsed = M.parse(JSON.stringify(std));
if (parsed.warnings.length) {
  fail('Standard Console preset produced warnings: ' +
    parsed.warnings.map(function (w) { return w.code + ': ' + w.message; }).join(' | '));
}
var layout = parsed.layout;

/* One recorded edit, through the model API (the same objects the editor
 * mutates): rename, nudge the left stick, record provenance. */
layout.name = 'Studio Export Fixture';
layout.meta.description = 'Shared fixture for the Milestone B integration test: ' +
  'Standard Console preset, renamed, left stick nudged +0.01 dx, exported by ' +
  'the Studio export path (gen-fixture.js). Covers all eleven actions.';
layout.meta.source = 'Ramen Controller Studio export (gen-fixture.js)';
var stick = null;
layout.controls.forEach(function (c) { if (c.id === 'stick-left') stick = c; });
if (!stick) fail('stick-left not found in Standard Console');
stick.dx = Math.round((stick.dx + 0.01) * 1000) / 1000;

/* Export through the Studio export path. */
var out = M.serialize(layout) + '\n';

/* Prove the export is valid, warning-free, and covers the contract. */
var re = M.parse(out);
if (re.warnings.length) {
  fail('exported fixture produced warnings: ' +
    re.warnings.map(function (w) { return w.code + ': ' + w.message; }).join(' | '));
}
var actions = {};
var roles = {};
var sides = {};
var hasDpad = false;
re.layout.controls.forEach(function (c) {
  if (c.type === 'button') actions[c.action] = true;
  if (c.type === 'stick') roles[c.role] = true;
  if (c.type === 'trigger') sides[c.side] = true;
  if (c.type === 'dpad') hasDpad = true;
});
M.ACTIONS.forEach(function (a) {
  if (!actions[a]) fail('fixture is missing action "' + a + '"');
});
if (!roles.move || !roles.aim) fail('fixture is missing a stick role');
if (!sides.left || !sides.right) fail('fixture is missing a trigger side');
if (!hasDpad) fail('fixture is missing the D-pad');

fs.writeFileSync(outPath, out);
console.log('wrote ' + outPath + ' (' + re.layout.controls.length + ' controls, all 11 actions, warning-free)');
