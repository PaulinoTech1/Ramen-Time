/* RAMEN CONTROLLER STUDIO: visual layout designer + device emulator.
 *
 * Static, fetch-free, opens from file://. The editor consumes
 * layout-model.js (RamenLayout) for ALL parse / validate / serialize /
 * geometry rules and never re-implements them: the export path is
 * RamenLayout.serialize, the same function that produced the shared
 * fixture. If this file and the Java validator ever disagree, the Java
 * validator wins.
 *
 * Two parts: a DOM-free editor core (usable under Node, exercised by
 * studio-verify.js) and a DOM binding (guarded; runs only where
 * `document` exists). Device data lives in devices.js; presets in
 * presets.js (generated). See README.md in this directory for what is
 * browser-only and unverified.
 *
 * Accessibility: no state is carried by color alone. Selection uses a
 * dashed outline plus corner handles plus a SELECTED tag; warnings use
 * an icon plus a code plus text; pressed controls in TEST mode show a
 * text label and a live value readout; hitboxes use a dotted outline;
 * the safe area uses a hatched border plus a text label.
 */
(function (global) {
'use strict';

var M = null;
var DEVICES = null;
var PRESETS = null;
if (typeof module !== 'undefined' && module.exports) {
  M = require('./layout-model.js');
  DEVICES = require('./devices.js');
  PRESETS = require('./presets.js');
} else {
  M = global.RamenLayout;
  DEVICES = global.STUDIO_DEVICES;
  PRESETS = global.BUILTIN_PRESETS;
}
if (!M) throw new Error('RamenLayout (layout-model.js) must load before studio.js');

/* ================= DOM-free editor core ================= */

function round3(n) {
  return Math.round(n * 1000) / 1000;
}

/* Numeric control fields that get noise-rounded after every edit so the
 * exported JSON stays clean (drag math produces long float tails). */
var NUMERIC_FIELDS = ['dx', 'dy', 'w', 'h', 'rotation', 'opacity',
  'hitScale', 'deadZone', 'radius'];

function normalizeControl(c) {
  NUMERIC_FIELDS.forEach(function (f) {
    if (typeof c[f] === 'number') c[f] = round3(c[f]);
  });
  return c;
}

function createEditor(layout) {
  return {
    layout: layout,
    undoStack: [],
    redoStack: [],
    selection: null,
    parseWarnings: [],
    dirty: false
  };
}

/* Load from JSON text. Throws the model's LayoutError on invalid input. */
function loadText(text) {
  var parsed = M.parse(text);
  var ed = createEditor(parsed.layout);
  ed.parseWarnings = parsed.warnings;
  return ed;
}

/* Load from a preset object (plain JSON, as embedded in presets.js). */
function loadPreset(preset) {
  return loadText(JSON.stringify(preset));
}

function snapshot(ed) {
  return M.serialize(ed.layout);
}

/* Commit one undoable edit. The mutator receives the layout and may
 * change it; the pre-edit serialization is pushed onto the undo stack.
 * A no-op edit (serialization unchanged) pushes nothing. */
function commit(ed, mutator) {
  var before = snapshot(ed);
  mutator(ed.layout);
  ed.layout.controls.forEach(normalizeControl);
  var after = snapshot(ed);
  if (before === after) return false;
  ed.undoStack.push(before);
  if (ed.undoStack.length > 200) ed.undoStack.shift();
  ed.redoStack.length = 0;
  ed.dirty = true;
  return true;
}

/* Push a pre-drag snapshot after a drag/resize/rotate gesture that
 * mutated the layout live. Call only when the layout actually changed. */
function commitGesture(ed, beforeText) {
  var after = snapshot(ed);
  if (beforeText === after) return false;
  ed.undoStack.push(beforeText);
  if (ed.undoStack.length > 200) ed.undoStack.shift();
  ed.redoStack.length = 0;
  ed.dirty = true;
  return true;
}

function restore(ed, text) {
  var parsed = M.parse(text);
  ed.layout = parsed.layout;
  ed.parseWarnings = parsed.warnings;
}

function undo(ed) {
  if (!ed.undoStack.length) return false;
  ed.redoStack.push(snapshot(ed));
  restore(ed, ed.undoStack.pop());
  if (ed.selection && !findControl(ed.layout, ed.selection)) ed.selection = null;
  ed.dirty = true;
  return true;
}

function redo(ed) {
  if (!ed.redoStack.length) return false;
  ed.undoStack.push(snapshot(ed));
  restore(ed, ed.redoStack.pop());
  if (ed.selection && !findControl(ed.layout, ed.selection)) ed.selection = null;
  ed.dirty = true;
  return true;
}

function findControl(layout, id) {
  for (var i = 0; i < layout.controls.length; i++) {
    if (layout.controls[i].id === id) return layout.controls[i];
  }
  return null;
}

function uniqueId(layout, base) {
  var id = base, n = 2;
  while (findControl(layout, id)) { id = base + '-' + n; n++; }
  return id;
}

function addControl(ed, type) {
  var c = M.defaultControl(type, uniqueId(ed.layout, type));
  commit(ed, function (layout) { layout.controls.push(c); });
  ed.selection = c.id;
  return c.id;
}

function duplicateControl(ed, id) {
  var src = findControl(ed.layout, id);
  if (!src) return null;
  var copy = JSON.parse(JSON.stringify(src));
  copy.id = uniqueId(ed.layout, src.id + '-copy');
  copy.dx = round3(Math.min(1, src.dx + 0.02));
  copy.dy = round3(Math.min(1, src.dy + 0.02));
  commit(ed, function (layout) { layout.controls.push(copy); });
  ed.selection = copy.id;
  return copy.id;
}

function removeControl(ed, id) {
  if (ed.layout.controls.length <= 1) return false;
  var done = commit(ed, function (layout) {
    layout.controls = layout.controls.filter(function (c) { return c.id !== id; });
  });
  if (done && ed.selection === id) ed.selection = null;
  return done;
}

/* Reorder: move a control earlier/later in the array (paint order). */
function moveControl(ed, id, delta) {
  var idx = -1;
  ed.layout.controls.forEach(function (c, i) { if (c.id === id) idx = i; });
  var j = idx + delta;
  if (idx < 0 || j < 0 || j >= ed.layout.controls.length) return false;
  return commit(ed, function (layout) {
    var tmp = layout.controls[idx];
    layout.controls[idx] = layout.controls[j];
    layout.controls[j] = tmp;
  });
}

function setField(ed, id, field, value) {
  return commit(ed, function (layout) {
    var c = findControl(layout, id);
    if (c) c[field] = value;
  });
}

function renameLayout(ed, name) {
  return commit(ed, function (layout) { layout.name = name; });
}

function setOrientation(ed, orientation) {
  return commit(ed, function (layout) { layout.orientation = orientation; });
}

function setMeta(ed, key, value) {
  return commit(ed, function (layout) {
    if (value === '') delete layout.meta[key];
    else layout.meta[key] = value;
  });
}

/* Export: the ONLY export path. Identical function to the fixture chain. */
function exportText(ed) {
  return M.serialize(ed.layout);
}

/* Import: parse through the model (validates), replace wholesale. */
function importText(ed, text) {
  var parsed = M.parse(text);
  var before = snapshot(ed);
  ed.layout = parsed.layout;
  ed.parseWarnings = parsed.warnings;
  ed.selection = null;
  if (before !== snapshot(ed)) {
    ed.undoStack.push(before);
    ed.redoStack.length = 0;
    ed.dirty = true;
  }
  return parsed.warnings;
}

/* ---- Structural compare: two parsed layouts -> readable diff list ---- */
var COMPARE_FIELDS = ['type', 'anchor', 'dx', 'dy', 'w', 'h', 'rotation',
  'opacity', 'label', 'visible', 'hitScale', 'role', 'deadZone', 'mode',
  'curve', 'radius', 'action', 'shape', 'diagonals', 'side'];

function fmtVal(v) {
  if (typeof v === 'string') return '"' + v + '"';
  return String(v);
}

function compareLayouts(a, b) {
  var out = [];
  if (a.name !== b.name) {
    out.push({ kind: 'changed', id: null, details: ['name: ' + fmtVal(a.name) + ' -> ' + fmtVal(b.name)] });
  }
  if (a.orientation !== b.orientation) {
    out.push({ kind: 'changed', id: null, details: ['orientation: ' + a.orientation + ' -> ' + b.orientation] });
  }
  var indexA = {}, indexB = {};
  a.controls.forEach(function (c) { indexA[c.id] = c; });
  b.controls.forEach(function (c) { indexB[c.id] = c; });
  a.controls.forEach(function (c) {
    if (!indexB[c.id]) out.push({ kind: 'removed', id: c.id, details: ['type ' + c.type + ' removed'] });
  });
  b.controls.forEach(function (c) {
    var old = indexA[c.id];
    if (!old) {
      out.push({ kind: 'added', id: c.id, details: ['type ' + c.type + ' added'] });
      return;
    }
    var details = [];
    COMPARE_FIELDS.forEach(function (f) {
      if (old[f] !== c[f]) {
        details.push(f + ': ' + fmtVal(old[f]) + ' -> ' + fmtVal(c[f]));
      }
    });
    if (details.length) out.push({ kind: 'changed', id: c.id, details: details });
  });
  return out;
}

/* ---- Device view math ---- */
/* Landscape = device rotated 90 degrees counterclockwise: the portrait
 * top edge becomes the left edge, so the notch sits on the left and the
 * portrait top inset becomes the landscape left inset. The other
 * rotation direction mirrors this; the Studio notes that on screen. */
function deviceView(device, orientation, custom) {
  var d = device;
  var vw = d.viewport.w, vh = d.viewport.h;
  var ins = { top: d.insets.top, right: d.insets.right, bottom: d.insets.bottom, left: d.insets.left };
  if (d.id === 'custom' && custom) {
    vw = custom.w; vh = custom.h;
    ins = { top: custom.top, right: custom.right, bottom: custom.bottom, left: custom.left };
  }
  var notchEdge = 'top';
  if (orientation === 'landscape') {
    var t = vw; vw = vh; vh = t;
    ins = { top: ins.right, right: ins.bottom, bottom: ins.left, left: ins.top };
    notchEdge = 'left';
  }
  return {
    w: vw, h: vh, insets: ins, notch: d.notch, notchSize: d.notchSize,
    notchEdge: notchEdge, chrome: d.chrome, name: d.name, note: d.note
  };
}

/* Studio-side safe-area warnings (the format validator cannot evaluate
 * these: the format carries no device data). Warns per control per edge. */
function safeAreaWarnings(layout, view) {
  var warnings = [];
  var safe = {
    left: view.insets.left / view.w,
    top: view.insets.top / view.h,
    right: 1 - view.insets.right / view.w,
    bottom: 1 - view.insets.bottom / view.h
  };
  layout.controls.forEach(function (c) {
    if (!c.visible) return;
    var r = M.rect(c);
    var edges = [];
    if (r.left < safe.left) edges.push('left');
    if (r.top < safe.top) edges.push('top');
    if (r.right > safe.right) edges.push('right');
    if (r.bottom > safe.bottom) edges.push('bottom');
    if (edges.length) {
      warnings.push({ code: 'W_SAFE_AREA',
        message: 'control "' + c.id + '" intrudes on the safe area (' + edges.join(', ') + ' edge)' });
    }
  });
  return warnings;
}

/* Studio-side duplicate-role warnings (the format spec asks the Studio
 * to warn; duplicates stay legal). */
function duplicateWarnings(layout) {
  var warnings = [];
  var roles = {}, sides = {};
  layout.controls.forEach(function (c) {
    if (c.type === 'stick') {
      if (roles[c.role]) {
        warnings.push({ code: 'W_DUP_ROLE',
          message: 'two "' + c.role + '" sticks ("' + roles[c.role] + '", "' + c.id + '"); alternates are legal but check intent' });
      } else roles[c.role] = c.id;
    }
    if (c.type === 'trigger') {
      if (sides[c.side]) {
        warnings.push({ code: 'W_DUP_SIDE',
          message: 'two "' + c.side + '" triggers ("' + sides[c.side] + '", "' + c.id + '"); alternates are legal but check intent' });
      } else sides[c.side] = c.id;
    }
  });
  return warnings;
}

/* All live warnings for the current layout + device view. Parse warnings
 * (unknown fields etc.) are stored at load/import time and passed in. */
function allWarnings(ed, view) {
  var list = [];
  ed.parseWarnings.forEach(function (w) { list.push(w); });
  M.geometryWarnings(ed.layout).forEach(function (w) { list.push(w); });
  if (view) safeAreaWarnings(ed.layout, view).forEach(function (w) { list.push(w); });
  duplicateWarnings(ed.layout).forEach(function (w) { list.push(w); });
  return list;
}

/* Spacing: nearest gap from one control to another in each direction.
 * A neighbor counts in a direction only if the rects overlap on the
 * perpendicular axis. Gaps are in normalized viewport units. */
function spacingTo(layout, id) {
  var self = findControl(layout, id);
  if (!self) return null;
  var r = M.rect(self);
  var best = { left: null, right: null, top: null, bottom: null };
  layout.controls.forEach(function (c) {
    if (c.id === id || !c.visible) return;
    var o = M.rect(c);
    var overlapY = Math.min(r.bottom, o.bottom) - Math.max(r.top, o.top);
    var overlapX = Math.min(r.right, o.right) - Math.max(r.left, o.left);
    if (overlapY > 0 && o.right <= r.left) {
      var gl = r.left - o.right;
      if (!best.left || gl < best.left.gap) best.left = { gap: gl, id: c.id };
    }
    if (overlapY > 0 && o.left >= r.right) {
      var gr = o.left - r.right;
      if (!best.right || gr < best.right.gap) best.right = { gap: gr, id: c.id };
    }
    if (overlapX > 0 && o.bottom <= r.top) {
      var gt = r.top - o.bottom;
      if (!best.top || gt < best.top.gap) best.top = { gap: gt, id: c.id };
    }
    if (overlapX > 0 && o.top >= r.bottom) {
      var gb = o.top - r.bottom;
      if (!best.bottom || gb < best.bottom.gap) best.bottom = { gap: gb, id: c.id };
    }
  });
  return best;
}

/* Stick response math for TEST mode: dead zone + named curve applied to
 * a radius-normalized deflection. This is the STUDIO'S approximation of
 * controller-page behavior (the format names the curve; the page owns
 * the math). 'ease' uses a smoothstep low-end curve. */
function stickResponse(dx, dy, deadZone, curve) {
  var mag = Math.sqrt(dx * dx + dy * dy);
  if (mag < 0.0001) return { x: 0, y: 0, magnitude: 0, active: false };
  var cl = Math.min(1, mag);
  if (cl < deadZone) return { x: 0, y: 0, magnitude: 0, active: false };
  var t = (cl - deadZone) / (1 - deadZone);
  if (curve === 'ease') t = t * t * (3 - 2 * t);
  var ux = dx / mag, uy = dy / mag;
  return { x: round3(ux * t), y: round3(uy * t), magnitude: round3(t), active: true };
}

var core = {
  round3: round3,
  createEditor: createEditor,
  loadText: loadText,
  loadPreset: loadPreset,
  commit: commit,
  commitGesture: commitGesture,
  undo: undo,
  redo: redo,
  findControl: findControl,
  uniqueId: uniqueId,
  addControl: addControl,
  duplicateControl: duplicateControl,
  removeControl: removeControl,
  moveControl: moveControl,
  setField: setField,
  renameLayout: renameLayout,
  setOrientation: setOrientation,
  setMeta: setMeta,
  exportText: exportText,
  importText: importText,
  compareLayouts: compareLayouts,
  deviceView: deviceView,
  safeAreaWarnings: safeAreaWarnings,
  duplicateWarnings: duplicateWarnings,
  allWarnings: allWarnings,
  spacingTo: spacingTo,
  stickResponse: stickResponse,
  model: M,
  devices: DEVICES,
  presets: PRESETS
};

if (typeof module !== 'undefined' && module.exports) module.exports = core;
global.RamenStudio = core;

/* ================= DOM binding (browser only) ================= */
if (typeof document !== 'undefined' && document.getElementById) {

var editor = null;
var mode = 'design'; /* 'design' | 'test' */
var deviceId = 'pixel-10-pro-xl';
var viewOrientation = 'landscape';
var showHitbox = false;
var showSafe = true;
var showGrid = true;
var snapOn = true;
var showChrome = true;
var showNotch = true;
var customDims = { w: 412, h: 915, top: 0, right: 0, bottom: 0, left: 0 };
var currentPresetName = 'Standard Console';
var scale = 1;
var pointers = {}; /* pointerId -> { id, baseX, baseY } in test mode */
var liveValues = {}; /* controlId -> value object */
var pinned = {}; /* controlId -> true */
var importWarnings = [];

function $(id) { return document.getElementById(id); }
function el(tag, cls, text) {
  var d = document.createElement(tag);
  if (cls) d.className = cls;
  if (text !== undefined && text !== null) d.textContent = text;
  return d;
}

function currentDevice() {
  for (var i = 0; i < DEVICES.length; i++) {
    if (DEVICES[i].id === deviceId) return DEVICES[i];
  }
  return DEVICES[0];
}
function currentView() {
  return deviceView(currentDevice(), viewOrientation, customDims);
}
function clampNum(v, lo, hi) {
  if (isNaN(v)) return lo;
  return Math.min(hi, Math.max(lo, v));
}

/* ---- Stage rendering ---- */
function computeScale() {
  var wrap = $('stage-wrap');
  var view = currentView();
  var framePad = 28; /* device frame padding + caption room */
  var chromeH = 0;
  if (showChrome) chromeH = (view.chrome.top + view.chrome.bottom) * 1;
  var availW = Math.max(200, wrap.clientWidth - framePad);
  var availH = Math.max(200, wrap.clientHeight - framePad - 30);
  var s = Math.min(availW / view.w, availH / (view.h + chromeH));
  scale = Math.max(0.2, Math.min(1.6, s));
}

function renderStage() {
  computeScale();
  var view = currentView();
  var frame = $('device-frame');
  var vp = $('viewport');
  var wPx = Math.round(view.w * scale), hPx = Math.round(view.h * scale);
  frame.style.width = wPx + 'px';
  var chromeTop = $('chrome-top'), chromeBottom = $('chrome-bottom');
  var ctH = showChrome ? Math.round(view.chrome.top * scale) : 0;
  var cbH = showChrome ? Math.round(view.chrome.bottom * scale) : 0;
  chromeTop.style.display = ctH > 0 ? 'flex' : 'none';
  chromeBottom.style.display = cbH > 0 ? 'flex' : 'none';
  chromeTop.style.height = ctH + 'px';
  chromeBottom.style.height = cbH + 'px';
  frame.style.height = (hPx + ctH + cbH) + 'px';
  vp.style.width = wPx + 'px';
  vp.style.height = hPx + 'px';
  vp.className = 'viewport mode-' + mode + (showGrid ? ' show-grid' : '');
  /* Safe-area overlay */
  var safe = $('safe-layer');
  safe.style.display = showSafe ? 'block' : 'none';
  safe.style.left = Math.round(view.insets.left * scale) + 'px';
  safe.style.top = Math.round(view.insets.top * scale) + 'px';
  safe.style.right = Math.round(view.insets.right * scale) + 'px';
  safe.style.bottom = Math.round(view.insets.bottom * scale) + 'px';
  /* Notch overlay */
  var notch = $('notch-layer');
  notch.style.display = (showNotch && view.notch !== 'none') ? 'block' : 'none';
  notch.className = 'notch notch-' + view.notch + ' edge-' + view.notchEdge;
  var nw = Math.round(view.notchSize.w * scale), nh = Math.round(view.notchSize.h * scale);
  if (view.notchEdge === 'top') {
    notch.style.width = nw + 'px'; notch.style.height = nh + 'px';
    notch.style.left = Math.round((wPx - nw) / 2) + 'px'; notch.style.top = '0px';
  } else {
    notch.style.width = nh + 'px'; notch.style.height = nw + 'px';
    notch.style.top = Math.round((hPx - nw) / 2) + 'px'; notch.style.left = '0px';
  }
  $('device-caption').textContent = view.name + ' — ' + view.w + 'x' + view.h +
    ' CSS px, ' + viewOrientation + ' (approximate simulation, not OS emulation). ' + view.note;
  renderControls();
}

function warningIds() {
  var ids = {};
  M.geometryWarnings(editor.layout).forEach(function (w) {
    editor.layout.controls.forEach(function (c) {
      if (w.message.indexOf('"' + c.id + '"') !== -1) ids[c.id] = true;
    });
  });
  return ids;
}

function renderControls() {
  var layer = $('control-layer');
  var view = currentView();
  while (layer.firstChild) layer.removeChild(layer.firstChild);
  var warns = warningIds();
  editor.layout.controls.forEach(function (c) {
    var r = M.rectPx(c, view.w, view.h);
    var d = el('div', 'ctrl type-' + c.type);
    d.dataset.id = c.id;
    d.style.left = Math.round(r.left * scale) + 'px';
    d.style.top = Math.round(r.top * scale) + 'px';
    d.style.width = Math.max(4, Math.round((r.right - r.left) * scale)) + 'px';
    d.style.height = Math.max(4, Math.round((r.bottom - r.top) * scale)) + 'px';
    if (c.rotation) d.style.transform = 'rotate(' + c.rotation + 'deg)';
    d.style.opacity = c.opacity;
    if (!c.visible) d.classList.add('hidden-ctrl');
    if (warns[c.id]) d.classList.add('warn-ctrl');
    if (editor.selection === c.id && mode === 'design') d.classList.add('selected');
    if (mode === 'test' && liveValues[c.id] && liveValues[c.id].active) d.classList.add('live');
    if (mode === 'test' && pinned[c.id]) d.classList.add('pinned-ctrl');
    d.setAttribute('role', 'button');
    d.setAttribute('aria-label', c.type + ' ' + c.id + (c.label ? ', ' + c.label : ''));
    d.tabIndex = 0;
    buildControlInner(d, c, view);
    if (showHitbox) {
      var hr = M.hitRect(c);
      var hb = el('div', 'hitbox');
      hb.style.left = Math.round((hr.left * view.w - r.left) * scale) + 'px';
      hb.style.top = Math.round((hr.top * view.h - r.top) * scale) + 'px';
      hb.style.width = Math.round((hr.right - hr.left) * view.w * scale) + 'px';
      hb.style.height = Math.round((hr.bottom - hr.top) * view.h * scale) + 'px';
      d.appendChild(hb);
    }
    if (editor.selection === c.id && mode === 'design') {
      var tag = el('span', 'sel-tag', 'SELECTED');
      d.appendChild(tag);
      var se = el('div', 'handle handle-se');
      se.dataset.handle = 'se';
      se.title = 'Drag to resize';
      d.appendChild(se);
      var rot = el('div', 'handle handle-rot', '⟳');
      rot.dataset.handle = 'rot';
      rot.title = 'Drag to rotate';
      d.appendChild(rot);
    }
    if (!c.visible) d.appendChild(el('span', 'hidden-tag', 'HIDDEN'));
    if (mode === 'test' && pinned[c.id]) d.appendChild(el('span', 'pin-tag', 'PINNED'));
    layer.appendChild(d);
  });
}

function buildControlInner(d, c, view) {
  var label = el('span', 'ctrl-label', c.label || '');
  if (c.type === 'stick') {
    var base = el('div', 'stick-base');
    var thumb = el('div', 'stick-thumb');
    var v = liveValues[c.id];
    if (mode === 'test' && v && v.active) {
      var radPx = c.radius * Math.min(view.w, view.h) * scale;
      thumb.style.transform = 'translate(' + Math.round(v.x * radPx) + 'px,' + Math.round(v.y * radPx) + 'px)';
    }
    base.appendChild(thumb);
    d.appendChild(base);
    d.appendChild(label);
    d.appendChild(el('span', 'ctrl-sub', c.role === 'move' ? 'MOVE' : 'AIM'));
  } else if (c.type === 'button') {
    if (c.shape === 'rounded-rect') d.classList.add('shape-rounded');
    d.appendChild(label);
    d.appendChild(el('span', 'ctrl-sub', c.action));
    if (mode === 'test' && liveValues[c.id] && liveValues[c.id].active) {
      d.appendChild(el('span', 'pressed-tag', 'PRESSED'));
    }
  } else if (c.type === 'dpad') {
    var cross = el('div', 'dpad-cross');
    var v2 = (mode === 'test' && liveValues[c.id]) ? liveValues[c.id] : null;
    var dir = v2 ? v2.dir : '';
    [['▲', 'U'], ['◀', 'L'], ['●', 'C'], ['▶', 'R'], ['▼', 'D']].forEach(function (pair) {
      var s = el('span', 'dpad-dir' + ((dir && dir.indexOf(pair[1]) !== -1) ? ' dpad-on' : ''), pair[0]);
      cross.appendChild(s);
    });
    d.appendChild(cross);
    d.appendChild(label);
  } else if (c.type === 'trigger') {
    var fill = el('div', 'trigger-fill');
    var v3 = (mode === 'test' && liveValues[c.id]) ? liveValues[c.id] : null;
    fill.style.height = ((v3 ? v3.value : 0) * 100) + '%';
    d.appendChild(fill);
    d.appendChild(label);
    d.appendChild(el('span', 'ctrl-sub', c.side === 'left' ? 'LEFT' : 'RIGHT'));
  }
}

/* ---- Design-mode gestures: move / resize / rotate ---- */
var gesture = null;

function viewportPoint(evt) {
  var vp = $('viewport').getBoundingClientRect();
  return { x: (evt.clientX - vp.left) / scale, y: (evt.clientY - vp.top) / scale };
}

function onControlPointerDown(evt) {
  var target = evt.target.closest ? evt.target.closest('.ctrl') : null;
  if (!target) return;
  var id = target.dataset.id;
  var c = findControl(editor.layout, id);
  if (!c) return;
  if (mode === 'test') { testPointerDown(evt, id, c); return; }
  evt.preventDefault();
  editor.selection = id;
  var handle = evt.target.dataset ? evt.target.dataset.handle : null;
  var pt = viewportPoint(evt);
  var view = currentView();
  var r = M.rectPx(c, view.w, view.h);
  gesture = {
    kind: handle || 'move',
    id: id,
    before: snapshot(editor),
    startX: pt.x, startY: pt.y,
    dx0: c.dx, dy0: c.dy, w0: c.w, h0: c.h, rot0: c.rotation,
    cx: (r.left + r.right) / 2, cy: (r.top + r.bottom) / 2,
    left: r.left, top: r.top
  };
  target.setPointerCapture(evt.pointerId);
  renderAll();
}

function onPointerMove(evt) {
  if (mode === 'test') { testPointerMove(evt); return; }
  if (!gesture) return;
  var c = findControl(editor.layout, gesture.id);
  if (!c) return;
  var pt = viewportPoint(evt);
  var view = currentView();
  if (gesture.kind === 'move') {
    var ndx = gesture.dx0 + (pt.x - gesture.startX) / view.w;
    var ndy = gesture.dy0 + (pt.y - gesture.startY) / view.h;
    if (snapOn) { ndx = Math.round(ndx * 100) / 100; ndy = Math.round(ndy * 100) / 100; }
    c.dx = clampNum(round3(ndx), -1, 1);
    c.dy = clampNum(round3(ndy), -1, 1);
  } else if (gesture.kind === 'se') {
    var nw = (pt.x - gesture.left) / view.w;
    var nh = (pt.y - gesture.top) / view.h;
    if (snapOn) { nw = Math.round(nw * 100) / 100; nh = Math.round(nh * 100) / 100; }
    c.w = clampNum(round3(nw), 0.01, 1);
    c.h = clampNum(round3(nh), 0.01, 1);
  } else if (gesture.kind === 'rot') {
    var ang = Math.atan2(pt.y - gesture.cy, pt.x - gesture.cx) * 180 / Math.PI + 90;
    ang = ((ang % 360) + 360) % 360;
    if (snapOn) ang = Math.round(ang / 15) * 15;
    c.rotation = round3(ang);
  }
  renderControls();
  renderInspector();
  renderWarnings();
  renderStatus();
}

function onPointerUp(evt) {
  if (mode === 'test') { testPointerUp(evt); return; }
  if (!gesture) return;
  commitGesture(editor, gesture.before);
  gesture = null;
  renderAll();
}

function onViewportPointerDown(evt) {
  if (evt.target === $('viewport') || evt.target === $('control-layer') || evt.target === $('safe-layer')) {
    if (editor.selection) { editor.selection = null; renderAll(); }
  }
}

function onKeyDown(evt) {
  var t = evt.target;
  if (t && (t.tagName === 'INPUT' || t.tagName === 'TEXTAREA' || t.tagName === 'SELECT')) return;
  var meta = evt.ctrlKey || evt.metaKey;
  if (meta && (evt.key === 'z' || evt.key === 'Z')) {
    evt.preventDefault();
    if (evt.shiftKey) redo(editor); else undo(editor);
    renderAll();
    return;
  }
  if (meta && (evt.key === 'y' || evt.key === 'Y')) {
    evt.preventDefault();
    redo(editor);
    renderAll();
    return;
  }
  if (!editor.selection) return;
  if (evt.key === 'Delete' || evt.key === 'Backspace') {
    evt.preventDefault();
    removeControl(editor, editor.selection);
    renderAll();
    return;
  }
  if (evt.key === 'Escape') {
    editor.selection = null;
    renderAll();
    return;
  }
  var step = evt.shiftKey ? 0.02 : 0.005;
  var ddx = 0, ddy = 0;
  if (evt.key === 'ArrowLeft') ddx = -step;
  else if (evt.key === 'ArrowRight') ddx = step;
  else if (evt.key === 'ArrowUp') ddy = -step;
  else if (evt.key === 'ArrowDown') ddy = step;
  else return;
  evt.preventDefault();
  /* Each press is one undoable commit. */
  var selId = editor.selection;
  commit(editor, function (layout) {
    var cc = findControl(layout, selId);
    if (!cc) return;
    cc.dx = clampNum(round3(cc.dx + ddx), -1, 1);
    cc.dy = clampNum(round3(cc.dy + ddy), -1, 1);
  });
  renderAll();
}

/* ---- Inspector, lists, panels ---- */
function fieldRow(labelText, input) {
  var row = el('div', 'field-row');
  var lab = el('label', 'field-label', labelText);
  row.appendChild(lab);
  row.appendChild(input);
  return row;
}

function numberInput(value, min, max, step, onCommit) {
  var inp = el('input');
  inp.type = 'number';
  inp.value = value;
  inp.min = min; inp.max = max; inp.step = step;
  inp.addEventListener('change', function () {
    var v = parseFloat(inp.value);
    if (isNaN(v)) { inp.value = value; return; }
    v = clampNum(round3(v), min, max);
    onCommit(v);
    renderAll();
  });
  return inp;
}

function selectInput(options, value, onCommit) {
  var sel = el('select');
  options.forEach(function (o) {
    var opt = el('option', null, o);
    opt.value = o;
    if (o === value) opt.selected = true;
    sel.appendChild(opt);
  });
  sel.addEventListener('change', function () { onCommit(sel.value); renderAll(); });
  return sel;
}

function renderInspector() {
  var box = $('inspector');
  while (box.firstChild) box.removeChild(box.firstChild);
  var c = editor.selection ? findControl(editor.layout, editor.selection) : null;
  if (!c) {
    box.appendChild(el('p', 'muted', 'No control selected. Click a control on the stage or in the list.'));
    return;
  }
  box.appendChild(el('h3', null, c.type + ' — ' + c.id));
  var idInp = el('input');
  idInp.type = 'text';
  idInp.value = c.id;
  idInp.maxLength = 32;
  var idMsg = el('p', 'field-msg');
  idInp.addEventListener('change', function () {
    var v = idInp.value.trim();
    if (!v || v.length > 32) { idMsg.textContent = 'ID must be 1-32 non-blank characters.'; idInp.value = c.id; return; }
    if (v !== c.id && findControl(editor.layout, v)) {
      idMsg.textContent = 'ID "' + v + '" is already used. IDs must be unique.';
      idInp.value = c.id;
      return;
    }
    var oldId = c.id;
    setField(editor, oldId, 'id', v);
    editor.selection = v;
    renderAll();
  });
  box.appendChild(fieldRow('ID', idInp));
  box.appendChild(idMsg);
  box.appendChild(fieldRow('Anchor', selectInput(M.ANCHORS, c.anchor, function (v) {
    setField(editor, c.id, 'anchor', v);
  })));
  [['dx', -1, 1, 0.01], ['dy', -1, 1, 0.01], ['w', 0.01, 1, 0.01], ['h', 0.01, 1, 0.01],
   ['rotation', 0, 360, 1], ['opacity', 0, 1, 0.05], ['hitScale', 0.5, 2, 0.05]
  ].forEach(function (spec) {
    var f = spec[0];
    box.appendChild(fieldRow(f, numberInput(c[f], spec[1], spec[2], spec[3], function (v) {
      setField(editor, c.id, f, v);
    })));
  });
  var labInp = el('input');
  labInp.type = 'text';
  labInp.value = c.label || '';
  labInp.maxLength = 24;
  labInp.placeholder = '(empty = no visible label)';
  labInp.addEventListener('change', function () {
    setField(editor, c.id, 'label', labInp.value.slice(0, 24));
    renderAll();
  });
  box.appendChild(fieldRow('label', labInp));
  var visInp = el('input');
  visInp.type = 'checkbox';
  visInp.checked = c.visible;
  visInp.addEventListener('change', function () {
    setField(editor, c.id, 'visible', visInp.checked);
    renderAll();
  });
  box.appendChild(fieldRow('visible', visInp));
  if (c.type === 'stick') {
    box.appendChild(fieldRow('role', selectInput(M.STICK_ROLES, c.role, function (v) {
      setField(editor, c.id, 'role', v);
    })));
    box.appendChild(fieldRow('deadZone', numberInput(c.deadZone, 0, 0.9, 0.05, function (v) {
      setField(editor, c.id, 'deadZone', v);
    })));
    box.appendChild(fieldRow('mode', selectInput(M.STICK_MODES, c.mode, function (v) {
      setField(editor, c.id, 'mode', v);
    })));
    box.appendChild(fieldRow('curve', selectInput(M.STICK_CURVES, c.curve, function (v) {
      setField(editor, c.id, 'curve', v);
    })));
    box.appendChild(fieldRow('radius', numberInput(c.radius, 0.01, 0.5, 0.01, function (v) {
      setField(editor, c.id, 'radius', v);
    })));
  } else if (c.type === 'button') {
    box.appendChild(fieldRow('action', selectInput(M.ACTIONS, c.action, function (v) {
      setField(editor, c.id, 'action', v);
    })));
    box.appendChild(fieldRow('shape', selectInput(M.BUTTON_SHAPES, c.shape, function (v) {
      setField(editor, c.id, 'shape', v);
    })));
  } else if (c.type === 'dpad') {
    var dg = el('input');
    dg.type = 'checkbox';
    dg.checked = c.diagonals;
    dg.addEventListener('change', function () {
      setField(editor, c.id, 'diagonals', dg.checked);
      renderAll();
    });
    box.appendChild(fieldRow('diagonals', dg));
  } else if (c.type === 'trigger') {
    box.appendChild(fieldRow('side', selectInput(M.TRIGGER_SIDES, c.side, function (v) {
      setField(editor, c.id, 'side', v);
    })));
  }
  /* Spacing readout */
  var sp = spacingTo(editor.layout, c.id);
  var spBox = el('div', 'spacing-box');
  spBox.appendChild(el('h4', null, 'Spacing to nearest neighbor'));
  [['left', 'Left'], ['right', 'Right'], ['top', 'Top'], ['bottom', 'Bottom']].forEach(function (pair) {
    var s = sp[pair[0]];
    spBox.appendChild(el('p', 'spacing-line', pair[1] + ': ' +
      (s ? s.gap.toFixed(3) + ' to "' + s.id + '"' : 'none in that direction')));
  });
  box.appendChild(spBox);
  /* Actions */
  var acts = el('div', 'btn-row');
  var bCenterH = el('button', null, 'Center H');
  bCenterH.addEventListener('click', function () {
    setField(editor, c.id, 'dx', round3(0.5 - M.anchorPoint(c.anchor)[0]));
    renderAll();
  });
  var bCenterV = el('button', null, 'Center V');
  bCenterV.addEventListener('click', function () {
    setField(editor, c.id, 'dy', round3(0.5 - M.anchorPoint(c.anchor)[1]));
    renderAll();
  });
  var bDup = el('button', null, 'Duplicate');
  bDup.addEventListener('click', function () { duplicateControl(editor, c.id); renderAll(); });
  var bUp = el('button', null, 'Earlier');
  bUp.title = 'Move earlier in paint order';
  bUp.addEventListener('click', function () { moveControl(editor, c.id, -1); renderAll(); });
  var bDown = el('button', null, 'Later');
  bDown.title = 'Move later in paint order';
  bDown.addEventListener('click', function () { moveControl(editor, c.id, 1); renderAll(); });
  var bDel = el('button', 'danger', 'Remove');
  bDel.addEventListener('click', function () { removeControl(editor, c.id); renderAll(); });
  [bCenterH, bCenterV, bDup, bUp, bDown, bDel].forEach(function (b) { acts.appendChild(b); });
  box.appendChild(acts);
}

function renderControlList() {
  var list = $('control-list');
  while (list.firstChild) list.removeChild(list.firstChild);
  editor.layout.controls.forEach(function (c) {
    var row = el('div', 'control-row' + (editor.selection === c.id ? ' selected-row' : ''));
    var glyph = c.type === 'stick' ? '◉' : c.type === 'button' ? '●' : c.type === 'dpad' ? '✚' : '▬';
    row.appendChild(el('span', 'row-glyph', glyph));
    row.appendChild(el('span', 'row-id', c.id));
    row.appendChild(el('span', 'row-label', c.label || ''));
    if (!c.visible) row.appendChild(el('span', 'row-flag', 'HIDDEN'));
    if (editor.selection === c.id) row.appendChild(el('span', 'row-flag', '◆'));
    row.addEventListener('click', function () {
      editor.selection = c.id;
      renderAll();
    });
    list.appendChild(row);
  });
  $('control-count').textContent = editor.layout.controls.length + ' controls (max ' + M.MAX_CONTROLS + ')';
}

function renderWarnings() {
  var box = $('warnings-list');
  while (box.firstChild) box.removeChild(box.firstChild);
  var list = allWarnings(editor, currentView());
  $('warnings-count').textContent = list.length ? list.length + ' warning(s)' : 'no warnings';
  if (!list.length) {
    box.appendChild(el('p', 'muted', 'No warnings. The layout is valid and fits this device view.'));
    return;
  }
  list.forEach(function (w) {
    var row = el('div', 'warning-row');
    row.appendChild(el('span', 'warn-icon', '⚠'));
    row.appendChild(el('span', 'warn-code', w.code));
    row.appendChild(el('span', 'warn-msg', w.message));
    box.appendChild(row);
  });
}

function renderStatus() {
  $('status-line').textContent =
    'Layout: ' + editor.layout.name +
    ' | ' + editor.layout.controls.length + ' controls' +
    ' | ' + allWarnings(editor, currentView()).length + ' warning(s)' +
    ' | ' + (editor.dirty ? '● edited (unsaved)' : '○ unmodified') +
    ' | Mode: ' + mode.toUpperCase() +
    ' | Undo: ' + editor.undoStack.length + ' / Redo: ' + editor.redoStack.length;
  $('btn-undo').disabled = !editor.undoStack.length;
  $('btn-redo').disabled = !editor.redoStack.length;
}

function renderExportText() {
  $('export-text').value = exportText(editor);
}

function renderPresets() {
  var list = $('preset-list');
  while (list.firstChild) list.removeChild(list.firstChild);
  PRESETS.forEach(function (p) {
    var b = el('button', 'preset-btn' + (p.name === currentPresetName ? ' current-preset' : ''), p.name);
    b.addEventListener('click', function () { loadPresetByName(p.name); });
    list.appendChild(b);
  });
}

function confirmDiscard() {
  if (!editor.dirty) return true;
  return window.confirm('You have unsaved edits. Discard them and load a different layout?');
}

function loadPresetByName(name) {
  if (!confirmDiscard()) return;
  for (var i = 0; i < PRESETS.length; i++) {
    if (PRESETS[i].name === name) {
      editor = loadPreset(PRESETS[i]);
      currentPresetName = name;
      if (editor.layout.orientation === 'portrait') viewOrientation = 'portrait';
      else if (editor.layout.orientation === 'landscape') viewOrientation = 'landscape';
      $('orientation-select').value = viewOrientation;
      liveValues = {}; pinned = {}; pointers = {};
      renderAll();
      return;
    }
  }
}

function renderAll() {
  renderStage();
  renderControlList();
  renderInspector();
  renderWarnings();
  renderStatus();
  renderExportText();
  renderLiveTable();
}

/* ---- Import / export / validate / reset / compare ---- */
function showImportResult(msg, isError) {
  var box = $('import-result');
  box.textContent = msg;
  box.className = isError ? 'result-box error' : 'result-box ok';
}

function doImport(text) {
  try {
    var warnings = importText(editor, text);
    currentPresetName = '(imported: ' + editor.layout.name + ')';
    renderPresets();
    liveValues = {}; pinned = {}; pointers = {};
    var msg = 'Imported "' + editor.layout.name + '" (' + editor.layout.controls.length +
      ' controls), ' + warnings.length + ' warning(s).';
    if (warnings.length) {
      msg += '\n' + warnings.map(function (w) { return w.code + ': ' + w.message; }).join('\n');
    }
    showImportResult(msg, false);
    renderAll();
  } catch (e) {
    showImportResult('Import rejected: ' + (e && e.code ? e.code + ': ' : '') + (e && e.message ? e.message : e), true);
  }
}

function doValidate() {
  var box = $('validate-result');
  try {
    var parsed = M.parse(exportText(editor));
    box.textContent = 'VALID: "' + parsed.layout.name + '", ' + parsed.layout.controls.length +
      ' controls, ' + parsed.warnings.length + ' warning(s).' +
      (parsed.warnings.length ? '\n' + parsed.warnings.map(function (w) { return w.code + ': ' + w.message; }).join('\n') : '');
    box.className = 'result-box ok';
  } catch (e) {
    box.textContent = 'INVALID: ' + (e && e.code ? e.code + ': ' : '') + (e && e.message ? e.message : e);
    box.className = 'result-box error';
  }
}

function doCompare() {
  var box = $('compare-result');
  var sel = $('compare-select').value;
  var other = null;
  try {
    if (sel === '__paste__') {
      var text = $('import-text').value.trim();
      if (!text) { box.textContent = 'Paste a layout JSON into the import box first, then compare.'; box.className = 'result-box'; return; }
      other = M.parse(text).layout;
    } else {
      for (var i = 0; i < PRESETS.length; i++) {
        if (PRESETS[i].name === sel) other = M.parse(JSON.stringify(PRESETS[i])).layout;
      }
    }
    if (!other) { box.textContent = 'Comparison target not found.'; box.className = 'result-box error'; return; }
    var diff = compareLayouts(editor.layout, other);
    if (!diff.length) {
      box.textContent = 'Layouts are IDENTICAL (current vs "' + other.name + '").';
      box.className = 'result-box ok';
      return;
    }
    var lines = ['Current layout vs "' + other.name + '": ' + diff.length + ' difference(s).'];
    diff.forEach(function (d) {
      lines.push((d.kind === 'added' ? '[ADDED] ' : d.kind === 'removed' ? '[REMOVED] ' : '[CHANGED] ') +
        (d.id ? '"' + d.id + '"' : '(layout)') + ': ' + d.details.join('; '));
    });
    box.textContent = lines.join('\n');
    box.className = 'result-box';
  } catch (e) {
    box.textContent = 'Compare failed: ' + (e && e.code ? e.code + ': ' : '') + (e && e.message ? e.message : e);
    box.className = 'result-box error';
  }
}

function downloadExport() {
  var text = exportText(editor) + '\n';
  var blob = new Blob([text], { type: 'application/json' });
  var a = document.createElement('a');
  a.href = URL.createObjectURL(blob);
  a.download = editor.layout.name.replace(/[^A-Za-z0-9._-]+/g, '-').toLowerCase() + '.json';
  document.body.appendChild(a);
  a.click();
  document.body.removeChild(a);
  setTimeout(function () { URL.revokeObjectURL(a.href); }, 1000);
}

/* ---- Named profiles (localStorage, guarded) ---- */
var PROFILE_KEY = 'ramen-studio-profiles-v1';
var profileFallback = {};

function profilesAvailable() {
  try {
    window.localStorage.setItem('__ramen_probe__', '1');
    window.localStorage.removeItem('__ramen_probe__');
    return true;
  } catch (e) { return false; }
}

function loadProfiles() {
  if (profilesAvailable()) {
    try {
      var raw = window.localStorage.getItem(PROFILE_KEY);
      return raw ? JSON.parse(raw) : {};
    } catch (e) { return {}; }
  }
  return profileFallback;
}

function saveProfiles(map) {
  if (profilesAvailable()) {
    try { window.localStorage.setItem(PROFILE_KEY, JSON.stringify(map)); } catch (e) { /* keep fallback */ }
  }
  profileFallback = map;
}

function renderProfiles() {
  var list = $('profile-list');
  while (list.firstChild) list.removeChild(list.firstChild);
  var map = loadProfiles();
  var names = Object.keys(map).sort();
  if (!profilesAvailable()) {
    list.appendChild(el('p', 'muted', 'Browser storage is unavailable for this page (common on file://); profiles are kept in memory only for this session. Use Export to keep a layout.'));
  }
  if (!names.length) {
    list.appendChild(el('p', 'muted', 'No saved profiles yet.'));
    return;
  }
  names.forEach(function (name) {
    var row = el('div', 'profile-row');
    row.appendChild(el('span', 'profile-name', name));
    var bLoad = el('button', null, 'Load');
    bLoad.addEventListener('click', function () {
      if (!confirmDiscard()) return;
      doImport(map[name]);
      currentPresetName = '(profile: ' + name + ')';
      renderPresets();
    });
    var bDel = el('button', 'danger', 'Delete');
    bDel.addEventListener('click', function () {
      if (!window.confirm('Delete profile "' + name + '"?')) return;
      var m = loadProfiles();
      delete m[name];
      saveProfiles(m);
      renderProfiles();
    });
    row.appendChild(bLoad);
    row.appendChild(bDel);
    list.appendChild(row);
  });
}

/* ---- TEST mode: pointer simulation ---- */
function testValueFor(c, pt, basePt) {
  var view = currentView();
  var r = M.rectPx(c, view.w, view.h);
  if (c.type === 'button') return { active: true, label: 'PRESSED' };
  if (c.type === 'trigger') {
    var v = 1 - (pt.y - r.top) / Math.max(1, r.bottom - r.top);
    v = clampNum(round3(v), 0, 1);
    return { active: v > 0, value: v, label: v.toFixed(2) };
  }
  if (c.type === 'dpad') {
    var cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
    var ox = pt.x - cx, oy = pt.y - cy;
    var dead = Math.min(r.right - r.left, r.bottom - r.top) * 0.15;
    if (Math.sqrt(ox * ox + oy * oy) < dead) return { active: false, dir: '', label: 'center' };
    var horiz = ox > 0 ? 'R' : 'L';
    var vert = oy > 0 ? 'D' : 'U';
    var dir = '';
    if (c.diagonals) {
      if (Math.abs(ox) > dead) dir += horiz;
      if (Math.abs(oy) > dead) dir += vert;
    } else {
      dir = Math.abs(ox) > Math.abs(oy) ? horiz : vert;
    }
    return { active: true, dir: dir, label: dir || 'center' };
  }
  /* stick */
  var bx = basePt ? basePt.x : (r.left + r.right) / 2;
  var by = basePt ? basePt.y : (r.top + r.bottom) / 2;
  var rad = c.radius * Math.min(view.w, view.h);
  var nx = (pt.x - bx) / rad, ny = (pt.y - by) / rad;
  var resp = stickResponse(nx, ny, c.deadZone, c.curve);
  return { active: resp.active, x: resp.x, y: resp.y, magnitude: resp.magnitude,
    label: resp.active ? ('x=' + resp.x + ' y=' + resp.y) : 'neutral (dead zone)' };
}

function testPointerDown(evt, id, c) {
  evt.preventDefault();
  var pt = viewportPoint(evt);
  var view = currentView();
  var r = M.rectPx(c, view.w, view.h);
  var basePt = null;
  if (c.type === 'stick' && c.mode === 'floating') {
    basePt = { x: clampNum(pt.x, r.left, r.right), y: clampNum(pt.y, r.top, r.bottom) };
  }
  pointers[evt.pointerId] = { id: id, base: basePt };
  liveValues[id] = testValueFor(c, pt, basePt);
  evt.target.setPointerCapture(evt.pointerId);
  renderControls();
  renderLiveTable();
}

function testPointerMove(evt) {
  var p = pointers[evt.pointerId];
  if (!p) return;
  var c = findControl(editor.layout, p.id);
  if (!c) return;
  liveValues[p.id] = testValueFor(c, viewportPoint(evt), p.base);
  renderControls();
  renderLiveTable();
}

function testPointerUp(evt) {
  var p = pointers[evt.pointerId];
  if (!p) return;
  delete pointers[evt.pointerId];
  if (!pinned[p.id]) delete liveValues[p.id];
  renderControls();
  renderLiveTable();
}

function renderLiveTable() {
  var box = $('live-table');
  if (!box) return;
  while (box.firstChild) box.removeChild(box.firstChild);
  var anyPointer = Object.keys(pointers).length > 0;
  var head = el('p', 'muted', anyPointer ?
    (Object.keys(pointers).length + ' active pointer(s). Multi-pointer input works with real multitouch hardware; on a mouse, pin a control to hold it while you test another.') :
    'No active pointers. Press a control on the stage to see its live value.');
  box.appendChild(head);
  editor.layout.controls.forEach(function (c) {
    var v = liveValues[c.id];
    var row = el('div', 'live-row');
    row.appendChild(el('span', 'live-id', c.id));
    row.appendChild(el('span', 'live-type', c.type));
    var valText = '—';
    if (v) {
      if (c.type === 'button') valText = v.active ? 'PRESSED (' + c.action + ')' : 'released';
      else if (c.type === 'stick') valText = v.active ? ('x=' + v.x + ' y=' + v.y + ' mag=' + v.magnitude) : 'neutral';
      else if (c.type === 'dpad') valText = v.active ? ('dir ' + v.dir) : 'center';
      else if (c.type === 'trigger') valText = 'value ' + v.value.toFixed(2);
    }
    row.appendChild(el('span', 'live-value', valText));
    var pin = el('button', null, pinned[c.id] ? 'Unpin' : 'Pin');
    pin.title = 'Hold this control at its current value while testing others (simulation aid)';
    pin.addEventListener('click', function () {
      if (pinned[c.id]) {
        delete pinned[c.id];
        if (!Object.keys(pointers).some(function (k) { return pointers[k].id === c.id; })) delete liveValues[c.id];
      } else {
        pinned[c.id] = true;
        if (!liveValues[c.id]) liveValues[c.id] = testValueFor(c, { x: 0, y: 0 }, null);
      }
      renderControls();
      renderLiveTable();
    });
    row.appendChild(pin);
    box.appendChild(row);
  });
}

function setMode(next) {
  mode = next;
  pointers = {};
  liveValues = {};
  pinned = {};
  $('mode-design').classList.toggle('active-mode', mode === 'design');
  $('mode-test').classList.toggle('active-mode', mode === 'test');
  $('test-panel').style.display = mode === 'test' ? 'block' : 'none';
  $('design-hint').style.display = mode === 'design' ? 'block' : 'none';
  renderAll();
}

/* ---- Init ---- */
function init() {
  editor = loadPreset(PRESETS[0]);
  currentPresetName = PRESETS[0].name;
  /* Device + orientation controls */
  var devSel = $('device-select');
  DEVICES.forEach(function (d) {
    var opt = el('option', null, d.name);
    opt.value = d.id;
    devSel.appendChild(opt);
  });
  devSel.value = deviceId;
  devSel.addEventListener('change', function () {
    deviceId = devSel.value;
    $('custom-dims').style.display = deviceId === 'custom' ? 'block' : 'none';
    renderAll();
  });
  $('orientation-select').addEventListener('change', function (evt) {
    viewOrientation = evt.target.value;
    renderAll();
  });
  /* Toggles */
  [['tgl-hitbox', function (v) { showHitbox = v; }],
   ['tgl-safearea', function (v) { showSafe = v; }],
   ['tgl-grid', function (v) { showGrid = v; }],
   ['tgl-snap', function (v) { snapOn = v; }],
   ['tgl-chrome', function (v) { showChrome = v; }],
   ['tgl-notch', function (v) { showNotch = v; }]
  ].forEach(function (pair) {
    $(pair[0]).addEventListener('change', function (evt) { pair[1](evt.target.checked); renderAll(); });
  });
  /* Custom dimensions */
  [['custom-w', 'w'], ['custom-h', 'h'], ['custom-top', 'top'], ['custom-right', 'right'],
   ['custom-bottom', 'bottom'], ['custom-left', 'left']].forEach(function (pair) {
    $(pair[0]).addEventListener('change', function (evt) {
      var v = parseInt(evt.target.value, 10);
      if (!isNaN(v) && v >= 0) customDims[pair[1]] = v;
      renderAll();
    });
  });
  /* Mode + undo/redo */
  $('mode-design').addEventListener('click', function () { setMode('design'); });
  $('mode-test').addEventListener('click', function () { setMode('test'); });
  $('btn-undo').addEventListener('click', function () { undo(editor); renderAll(); });
  $('btn-redo').addEventListener('click', function () { redo(editor); renderAll(); });
  /* Layout fields */
  $('layout-name').addEventListener('change', function (evt) {
    var v = evt.target.value.trim();
    if (!v || v.length > 64) { evt.target.value = editor.layout.name; return; }
    renameLayout(editor, v);
    renderAll();
  });
  $('layout-orientation').addEventListener('change', function (evt) {
    setOrientation(editor, evt.target.value);
    renderAll();
  });
  $('meta-author').addEventListener('change', function (evt) { setMeta(editor, 'author', evt.target.value); renderAll(); });
  $('meta-description').addEventListener('change', function (evt) { setMeta(editor, 'description', evt.target.value); renderAll(); });
  /* Add-control buttons */
  [['add-stick', 'stick'], ['add-button', 'button'], ['add-dpad', 'dpad'], ['add-trigger', 'trigger']].forEach(function (pair) {
    $(pair[0]).addEventListener('click', function () {
      if (editor.layout.controls.length >= M.MAX_CONTROLS) {
        window.alert('Maximum ' + M.MAX_CONTROLS + ' controls reached.');
        return;
      }
      addControl(editor, pair[1]);
      renderAll();
    });
  });
  /* Stage events */
  var layer = $('control-layer');
  layer.addEventListener('pointerdown', onControlPointerDown);
  document.addEventListener('pointermove', onPointerMove);
  document.addEventListener('pointerup', onPointerUp);
  document.addEventListener('pointercancel', onPointerUp);
  $('viewport').addEventListener('pointerdown', onViewportPointerDown);
  document.addEventListener('keydown', onKeyDown);
  window.addEventListener('resize', renderStage);
  /* Import / export / validate / reset / compare */
  $('btn-download').addEventListener('click', downloadExport);
  $('btn-copy').addEventListener('click', function () {
    var ta = $('export-text');
    ta.select();
    if (navigator.clipboard && navigator.clipboard.writeText) {
      navigator.clipboard.writeText(ta.value);
    } else {
      document.execCommand('copy');
    }
  });
  $('btn-import-text').addEventListener('click', function () {
    var text = $('import-text').value;
    if (!text.trim()) { showImportResult('Paste layout JSON into the box first.', true); return; }
    doImport(text);
  });
  $('import-file').addEventListener('change', function (evt) {
    var f = evt.target.files && evt.target.files[0];
    if (!f) return;
    var reader = new FileReader();
    reader.onload = function () { $('import-text').value = String(reader.result); doImport(String(reader.result)); };
    reader.readAsText(f);
  });
  $('btn-validate').addEventListener('click', doValidate);
  $('btn-reset').addEventListener('click', function () {
    if (!confirmDiscard()) return;
    loadPresetByName(currentPresetName && currentPresetName.indexOf('(') !== 0 ? currentPresetName : 'Standard Console');
  });
  var cmpSel = $('compare-select');
  PRESETS.forEach(function (p) {
    var opt = el('option', null, p.name);
    opt.value = p.name;
    cmpSel.appendChild(opt);
  });
  var pasteOpt = el('option', null, '(pasted JSON in import box)');
  pasteOpt.value = '__paste__';
  cmpSel.appendChild(pasteOpt);
  $('btn-compare').addEventListener('click', doCompare);
  /* Profiles */
  $('btn-profile-save').addEventListener('click', function () {
    var name = $('profile-name').value.trim();
    if (!name) { window.alert('Enter a profile name first.'); return; }
    var map = loadProfiles();
    if (map[name] && !window.confirm('Overwrite profile "' + name + '"?')) return;
    map[name] = exportText(editor);
    saveProfiles(map);
    renderProfiles();
  });
  /* Layout name field sync + first render */
  renderPresets();
  renderProfiles();
  renderAll();
  /* Keep the layout-name field in sync after undo/redo/load. */
  var syncName = function () {
    $('layout-name').value = editor.layout.name;
    $('layout-orientation').value = editor.layout.orientation;
    $('meta-author').value = editor.layout.meta.author || '';
    $('meta-description').value = editor.layout.meta.description || '';
  };
  var origRenderAll = renderAll;
  renderAll = function () { origRenderAll(); syncName(); };
  syncName();
}

if (document.readyState === 'loading') {
  document.addEventListener('DOMContentLoaded', init);
} else {
  init();
}

}
})(typeof globalThis !== 'undefined' ? globalThis : this);
