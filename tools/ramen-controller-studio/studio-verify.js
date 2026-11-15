/* DOM-free verification for the RAMEN CONTROLLER STUDIO UI code path.
 *
 * Drives the Studio editor core (studio.js, the same code the browser UI
 * calls) under Node: every preset loads, edits, exports, and re-imports;
 * undo/redo round-trips; compare reports real diffs; device math and
 * safe-area warnings behave; the shared fixture chain is intact; and the
 * browser script files load in order without a DOM.
 *
 * What this does NOT verify (browser-only, see README.md): DOM rendering,
 * pointer drag/resize/rotate gestures, file download/upload dialogs,
 * clipboard, and localStorage profiles. Those paths are exercised only by
 * opening index.html in a browser.
 *
 * Usage: node studio-verify.js   (from this directory). No dependencies.
 */
var fs = require('fs');
var path = require('path');
var vm = require('vm');

var M = require('./layout-model.js');
var S = require('./studio.js');
var presets = require('./presets.js');
var devices = require('./devices.js');

var passed = 0, failed = 0;
function check(cond, label) {
  if (cond) { passed++; }
  else { failed++; console.error('FAIL: ' + label); }
}
function eq(a, b, label) {
  check(a === b, label + ' (got ' + JSON.stringify(a) + ', want ' + JSON.stringify(b) + ')');
}

/* 1. Every preset loads warning-free, serializes, and re-parses equal. */
var originals = {};
presets.forEach(function (p) {
  var ed = S.loadPreset(p);
  eq(ed.parseWarnings.length, 0, p.name + ': zero parse warnings');
  var text = S.exportText(ed);
  var re = M.parse(text);
  eq(M.serialize(re.layout), text, p.name + ': serialize(parse(serialize)) stable');
  originals[p.name] = text;
});
eq(presets.length, 8, 'eight presets');

/* 2. Scripted edit sequence per preset, then undo-all / redo-all. */
function editSequence(ed) {
  var first = ed.layout.controls[0];
  S.setField(ed, first.id, 'dx', S.round3(first.dx + 0.01));
  S.setField(ed, first.id, 'w', S.round3(Math.min(1, first.w + 0.01)));
  S.setField(ed, first.id, 'rotation', 15);
  S.setField(ed, first.id, 'opacity', 0.9);
  S.setField(ed, first.id, 'hitScale', 1.25);
  var stick = null, button = null;
  ed.layout.controls.forEach(function (c) {
    if (!stick && c.type === 'stick') stick = c;
    if (!button && c.type === 'button') button = c;
  });
  if (stick) S.setField(ed, stick.id, 'deadZone', 0.3);
  if (button) S.setField(ed, button.id, 'shape', 'rounded-rect');
  S.renameLayout(ed, ed.layout.name + ' (edited)');
  var added = S.addControl(ed, 'button');
  S.setField(ed, added, 'action', 'Charge');
  var dup = S.duplicateControl(ed, first.id);
  S.moveControl(ed, dup, -1);
  S.removeControl(ed, added);
  return ed;
}
presets.forEach(function (p) {
  var ed = S.loadPreset(p);
  var before = S.exportText(ed);
  var undoDepth = 0;
  editSequence(ed);
  undoDepth = ed.undoStack.length;
  var edited = S.exportText(ed);
  check(edited !== before, p.name + ': edits changed the serialization');
  var parsed = M.parse(edited);
  /* The scripted edits deliberately duplicate a control (overlap) and nudge
   * the first control (which can push an edge-placed control offscreen in
   * Left-Handed). Both are advisory geometry warnings, never errors. */
  var bad = parsed.warnings.filter(function (w) { return w.code !== 'W_OVERLAP' && w.code !== 'W_OFFSCREEN'; });
  eq(bad.length, 0, p.name + ': edited layout parses with only advisory geometry warnings');
  var undone = 0;
  while (S.undo(ed)) undone++;
  eq(undone, undoDepth, p.name + ': undo count matches commit count');
  eq(S.exportText(ed), before, p.name + ': undo-all restores the original');
  var redone = 0;
  while (S.redo(ed)) redone++;
  eq(redone, undoDepth, p.name + ': redo count matches');
  eq(S.exportText(ed), edited, p.name + ': redo-all restores the edited layout');
  check(!S.undo(S.loadPreset(p)), p.name + ': undo on a fresh editor is a no-op');
});

/* 3. Export / re-import round-trip through the core import path. */
presets.forEach(function (p) {
  var ed = S.loadPreset(p);
  editSequence(ed);
  var text = S.exportText(ed);
  var ed2 = S.loadPreset(presets[0]);
  var warnings = S.importText(ed2, text);
  var bad = warnings.filter(function (w) { return w.code !== 'W_OVERLAP' && w.code !== 'W_OFFSCREEN'; });
  eq(bad.length, 0, p.name + ': re-import has only advisory geometry warnings');
  eq(S.exportText(ed2), text, p.name + ': re-import serializes identically');
  eq(ed2.undoStack.length, 1, p.name + ': import is one undo step');
  S.undo(ed2);
  eq(S.exportText(ed2), originals[presets[0].name], p.name + ': undo of import restores prior layout');
});

/* 4. Compare: identical -> empty; edited -> real diff entries. */
presets.forEach(function (p) {
  var a = S.loadPreset(p).layout;
  var ed = S.loadPreset(p);
  editSequence(ed);
  var b = ed.layout;
  eq(S.compareLayouts(a, a).length, 0, p.name + ': compare with self is empty');
  var diff = S.compareLayouts(a, b);
  check(diff.length > 0, p.name + ': compare finds the edits');
  var kinds = {};
  diff.forEach(function (d) { kinds[d.kind] = true; });
  check(kinds.changed, p.name + ': compare reports changed controls');
  check(kinds.added, p.name + ': compare reports the duplicated control');
  var nameDiff = diff.filter(function (d) { return d.id === null; });
  eq(nameDiff.length, 1, p.name + ': compare reports the rename once');
});

/* 5. Device math + safe-area warnings. */
devices.forEach(function (d) {
  ['portrait', 'landscape'].forEach(function (o) {
    var view = S.deviceView(d, o, null);
    check(view.w > 0 && view.h > 0, d.id + '/' + o + ': positive viewport');
    if (o === 'landscape') {
      eq(view.w, d.viewport.h, d.id + ': landscape swaps width');
      eq(view.h, d.viewport.w, d.id + ': landscape swaps height');
      eq(view.notchEdge, 'left', d.id + ': landscape notch on the left edge');
      eq(view.insets.left, d.insets.top, d.id + ': portrait top inset becomes landscape left inset');
    } else {
      eq(view.notchEdge, 'top', d.id + ': portrait notch on the top edge');
      eq(view.insets.top, d.insets.top, d.id + ': portrait insets unrotated');
    }
  });
});
/* Intruding control warns; moving it inside clears the warning. */
(function () {
  var ed = S.loadPreset(presets[0]);
  var view = S.deviceView(devices[0], 'landscape', null);
  var c = ed.layout.controls[0];
  function warnsFor(id) {
    return S.safeAreaWarnings(ed.layout, view).filter(function (w) {
      return w.message.indexOf('"' + id + '"') !== -1;
    });
  }
  S.setField(ed, c.id, 'anchor', 'center-left');
  S.setField(ed, c.id, 'dx', -0.45);
  S.setField(ed, c.id, 'dy', 0);
  var warns = warnsFor(c.id);
  check(warns.length > 0, 'safe-area: intruding control warns');
  check(warns[0].code === 'W_SAFE_AREA', 'safe-area: warning code is W_SAFE_AREA');
  S.setField(ed, c.id, 'dx', 0);
  S.setField(ed, c.id, 'dy', 0);
  S.setField(ed, c.id, 'anchor', 'center');
  eq(warnsFor(c.id).length, 0, 'safe-area: centered control is clear');
  /* Hidden controls never warn. */
  S.setField(ed, c.id, 'visible', false);
  S.setField(ed, c.id, 'anchor', 'center-left');
  S.setField(ed, c.id, 'dx', -0.45);
  eq(warnsFor(c.id).length, 0, 'safe-area: hidden controls do not warn');
})();

/* Duplicate-role warnings are Studio-side and advisory. */
(function () {
  var ed = S.loadPreset(presets[0]);
  var stick = null;
  ed.layout.controls.forEach(function (c) { if (!stick && c.type === 'stick') stick = c; });
  S.duplicateControl(ed, stick.id);
  var warns = S.duplicateWarnings(ed.layout);
  check(warns.length === 1 && warns[0].code === 'W_DUP_ROLE', 'duplicate stick role warns W_DUP_ROLE');
})();

/* Spacing readout finds neighbors. */
(function () {
  var ed = S.loadPreset(presets[0]);
  var sp = S.spacingTo(ed.layout, ed.layout.controls[0].id);
  check(sp !== null, 'spacing: readout exists for the first control');
  var any = sp.left || sp.right || sp.top || sp.bottom;
  check(!!any, 'spacing: at least one neighbor found in Standard Console');
})();

/* Stick response: dead zone gates, curve shapes output. */
(function () {
  var dead = S.stickResponse(0.1, 0, 0.2, 'linear');
  check(!dead.active && dead.x === 0 && dead.y === 0, 'stick: below dead zone reports neutral');
  var full = S.stickResponse(1, 0, 0.2, 'linear');
  check(full.active && full.x === 1, 'stick: full deflection reports 1 linear');
  var half = S.stickResponse(0.6, 0, 0.2, 'linear');
  check(Math.abs(half.x - 0.5) < 0.001, 'stick: linear maps (0.6-0.2)/0.8 = 0.5');
  var eased = S.stickResponse(0.44, 0, 0.2, 'ease');
  var linear = S.stickResponse(0.44, 0, 0.2, 'linear');
  check(eased.x < linear.x && eased.x > 0, 'stick: ease curve is gentler than linear below mid deflection');
  var clamped = S.stickResponse(2, 0, 0.2, 'linear');
  check(clamped.x === 1, 'stick: over-deflection clamps to 1');
})();

/* Editor guards: cannot remove the last control; ids stay unique. */
(function () {
  var ed = S.loadPreset(presets[7]); /* Custom: smallest preset */
  while (ed.layout.controls.length > 1) {
    S.removeControl(ed, ed.layout.controls[0].id);
  }
  eq(ed.layout.controls.length, 1, 'guard: removal stops at one control');
  check(!S.removeControl(ed, ed.layout.controls[0].id), 'guard: removing the last control fails');
  var id1 = S.addControl(ed, 'button');
  var id2 = S.addControl(ed, 'button');
  check(id1 !== id2, 'guard: added controls get unique ids');
})();

/* 6. Shared fixture chain intact (I touched neither the model nor the fixture). */
(function () {
  var fixturePath = path.join(__dirname, '..', '..', 'tests', 'java', 'fixtures', 'studio-layout-export-v1.json');
  var expectedPath = path.join(__dirname, '..', '..', 'tests', 'java', 'fixtures', 'studio-layout-export-v1.expected.json');
  var fixture = fs.readFileSync(fixturePath, 'utf8');
  var expected = fs.readFileSync(expectedPath, 'utf8');
  var parsed = M.parse(fixture);
  eq(parsed.warnings.length, 0, 'fixture: parses warning-free');
  eq(M.serialize(parsed.layout) + '\n', fixture, 'fixture: model serialization reproduces the fixture bytes');
  eq(expected, fixture, 'fixture: expected form is byte-identical to the fixture');
  var ed = S.loadText(fixture);
  eq(S.exportText(ed) + '\n', fixture, 'fixture: Studio core export reproduces the fixture bytes');
})();

/* 7. Browser script files load in order with NO document object. */
(function () {
  var sandbox = { console: console };
  sandbox.globalThis = sandbox;
  vm.createContext(sandbox);
  ['layout-model.js', 'presets.js', 'devices.js', 'studio.js'].forEach(function (f) {
    vm.runInContext(fs.readFileSync(path.join(__dirname, f), 'utf8'), sandbox, { filename: f });
  });
  check(typeof sandbox.RamenLayout === 'object', 'vm: RamenLayout global set');
  check(Array.isArray(sandbox.BUILTIN_PRESETS) && sandbox.BUILTIN_PRESETS.length === 8, 'vm: presets global set');
  check(Array.isArray(sandbox.STUDIO_DEVICES) && sandbox.STUDIO_DEVICES.length >= 6, 'vm: devices global set');
  check(typeof sandbox.RamenStudio === 'object', 'vm: RamenStudio global set');
  check(typeof sandbox.RamenStudio.loadPreset === 'function', 'vm: core API present without DOM');
})();

/* 8. index.html references the scripts in order; every local file exists;
 * the Studio scripts make no network calls. */
(function () {
  var html = fs.readFileSync(path.join(__dirname, 'index.html'), 'utf8');
  var order = ['layout-model.js', 'presets.js', 'devices.js', 'studio.js'];
  var lastIdx = -1, ordered = true;
  order.forEach(function (f) {
    var idx = html.indexOf('src="' + f + '"');
    if (idx === -1 || idx < lastIdx) ordered = false;
    lastIdx = idx;
  });
  check(ordered, 'html: scripts referenced in load order');
  check(html.indexOf('href="studio.css"') !== -1, 'html: stylesheet linked');
  var refs = ['layout-model.js', 'presets.js', 'devices.js', 'studio.js', 'studio.css'];
  refs.forEach(function (f) {
    check(fs.existsSync(path.join(__dirname, f)), 'html: referenced file exists: ' + f);
  });
  ['studio.js', 'devices.js', 'layout-model.js'].forEach(function (f) {
    var src = fs.readFileSync(path.join(__dirname, f), 'utf8');
    check(src.indexOf('fetch(') === -1 && src.indexOf('XMLHttpRequest') === -1,
      f + ': no network calls (fetch-free)');
    check(src.indexOf('http://') === -1 && src.indexOf('https://') === -1,
      f + ': no remote URLs');
  });
  /* Every id the DOM binding queries exists in the HTML. */
  var studioSrc = fs.readFileSync(path.join(__dirname, 'studio.js'), 'utf8');
  var ids = {};
  var re = /\$\('([^']+)'\)/g, m;
  while ((m = re.exec(studioSrc)) !== null) ids[m[1]] = true;
  Object.keys(ids).forEach(function (id) {
    check(html.indexOf('id="' + id + '"') !== -1, 'html: element id present: ' + id);
  });
})();

console.log('studio-verify: ' + passed + ' passed, ' + failed + ' failed');
process.exit(failed ? 1 : 0);
