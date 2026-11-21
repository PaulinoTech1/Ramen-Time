/* Ramen Time controller layout model: format v1 parse / validate /
 * serialize, plus anchor geometry. Pure data code: no DOM, no fetch, no
 * dependencies. Runs in the browser Studio and under Node (fixture
 * generation). This mirrors the authoritative Java validator
 * (LayoutFormat.java) rule for rule, including error codes; if the two ever
 * disagree, the Java validator wins and this file is fixed.
 * See docs/wireless/layout-format-v1.md for the contract. */
(function (global) {
'use strict';

var FORMAT_ID = 'ramen-layout';
var VERSION = 1;
var MAX_INPUT_BYTES = 65536;
var MAX_CONTROLS = 64;
var MAX_NAME = 64;
var MAX_ID = 32;
var MAX_LABEL = 24;
var MAX_DEPTH = 32;

/* Action enumeration: EXACTLY MappingProfile.ACTIONS, verified against
 * code 2026-11-20. Do not rename, do not invent actions. */
var ACTIONS = ['Confirm', 'Dodge', 'Collect', 'Soy sauce', 'Throw',
  'Guard', 'Explore', 'Pause', 'Map', 'Charge', 'Lock on'];
var TYPES = ['stick', 'button', 'dpad', 'trigger'];
var ORIENTATIONS = ['landscape', 'portrait', 'any'];
var STICK_ROLES = ['move', 'aim'];
var STICK_MODES = ['fixed', 'floating'];
var STICK_CURVES = ['linear', 'ease'];
var BUTTON_SHAPES = ['circle', 'rounded-rect'];
var TRIGGER_SIDES = ['left', 'right'];
var ANCHOR_POINTS = {
  'top-left': [0, 0], 'top-center': [0.5, 0], 'top-right': [1, 0],
  'center-left': [0, 0.5], 'center': [0.5, 0.5], 'center-right': [1, 0.5],
  'bottom-left': [0, 1], 'bottom-center': [0.5, 1], 'bottom-right': [1, 1]
};
var ANCHORS = Object.keys(ANCHOR_POINTS);
var META_FIELDS = ['author', 'description', 'created', 'source'];
var LAYOUT_FIELDS = ['format', 'version', 'name', 'orientation', 'meta', 'controls'];
var COMMON_FIELDS = ['id', 'type', 'anchor', 'dx', 'dy', 'w', 'h',
  'rotation', 'opacity', 'label', 'visible', 'hitScale'];
var TYPE_FIELDS = {
  stick: ['role', 'deadZone', 'mode', 'curve', 'radius'],
  button: ['action', 'shape'],
  dpad: ['diagonals'],
  trigger: ['side']
};
var DEFAULT_SIZE = {
  stick: [0.16, 0.30], button: [0.07, 0.13],
  dpad: [0.14, 0.26], trigger: [0.10, 0.08]
};

function LayoutError(code, message) {
  var e = new Error(code + ': ' + message);
  e.code = code;
  return e;
}

/* ---- Strict JSON parser (mirrors LayoutJson.java) ---- */
function parseJson(text) {
  var pos = 0;
  var len = text.length;
  function fail(msg) { throw LayoutError('E_JSON', msg + ' at offset ' + pos); }
  function ws() {
    while (pos < len) {
      var c = text.charAt(pos);
      if (c === ' ' || c === '\t' || c === '\n' || c === '\r') pos++;
      else break;
    }
  }
  function value(depth) {
    if (depth > MAX_DEPTH) fail('nesting too deep');
    ws();
    if (pos >= len) fail('unexpected end of input');
    var c = text.charAt(pos);
    if (c === '{') return object(depth);
    if (c === '[') return array(depth);
    if (c === '"') return string();
    if (c === 't') return literal('true', true);
    if (c === 'f') return literal('false', false);
    if (c === 'n') return literal('null', null);
    if (c === '-' || (c >= '0' && c <= '9')) return number();
    fail("unexpected character '" + c + "'");
  }
  function literal(word, result) {
    if (text.substr(pos, word.length) !== word) fail('bad literal');
    pos += word.length;
    return result;
  }
  function object(depth) {
    pos++;
    var map = {};
    var seen = {};
    ws();
    if (pos < len && text.charAt(pos) === '}') { pos++; return map; }
    for (;;) {
      ws();
      if (pos >= len || text.charAt(pos) !== '"') fail('expected object key');
      var key = string();
      if (Object.prototype.hasOwnProperty.call(seen, key)) fail('duplicate key "' + key + '"');
      seen[key] = true;
      ws();
      if (pos >= len || text.charAt(pos) !== ':') fail("expected ':'");
      pos++;
      map[key] = value(depth + 1);
      ws();
      if (pos >= len) fail('unterminated object');
      var c = text.charAt(pos++);
      if (c === '}') return map;
      if (c !== ',') fail("expected ',' or '}'");
    }
  }
  function array(depth) {
    pos++;
    var list = [];
    ws();
    if (pos < len && text.charAt(pos) === ']') { pos++; return list; }
    for (;;) {
      list.push(value(depth + 1));
      ws();
      if (pos >= len) fail('unterminated array');
      var c = text.charAt(pos++);
      if (c === ']') return list;
      if (c !== ',') fail("expected ',' or ']'");
    }
  }
  function string() {
    pos++;
    var s = '';
    for (;;) {
      if (pos >= len) fail('unterminated string');
      var c = text.charAt(pos++);
      if (c === '"') return s;
      if (c === '\\') {
        if (pos >= len) fail('unterminated escape');
        var e = text.charAt(pos++);
        if (e === '"') s += '"';
        else if (e === '\\') s += '\\';
        else if (e === '/') s += '/';
        else if (e === 'b') s += '\b';
        else if (e === 'f') s += '\f';
        else if (e === 'n') s += '\n';
        else if (e === 'r') s += '\r';
        else if (e === 't') s += '\t';
        else if (e === 'u') {
          var hex = text.substr(pos, 4);
          if (!/^[0-9a-fA-F]{4}$/.test(hex)) fail('bad unicode escape');
          s += String.fromCharCode(parseInt(hex, 16));
          pos += 4;
        } else fail("bad escape '\\" + e + "'");
      } else if (c < ' ') {
        fail('control character in string');
      } else {
        s += c;
      }
    }
  }
  function number() {
    var start = pos;
    if (text.charAt(pos) === '-') pos++;
    if (pos >= len) fail('bad number');
    if (text.charAt(pos) === '0') pos++;
    else if (text.charAt(pos) >= '1' && text.charAt(pos) <= '9') {
      while (pos < len && text.charAt(pos) >= '0' && text.charAt(pos) <= '9') pos++;
    } else fail('bad number');
    if (text.charAt(pos) === '.') {
      pos++;
      if (pos >= len || !(text.charAt(pos) >= '0' && text.charAt(pos) <= '9')) fail('bad number');
      while (pos < len && text.charAt(pos) >= '0' && text.charAt(pos) <= '9') pos++;
    }
    if (text.charAt(pos) === 'e' || text.charAt(pos) === 'E') {
      pos++;
      if (text.charAt(pos) === '+' || text.charAt(pos) === '-') pos++;
      if (pos >= len || !(text.charAt(pos) >= '0' && text.charAt(pos) <= '9')) fail('bad number');
      while (pos < len && text.charAt(pos) >= '0' && text.charAt(pos) <= '9') pos++;
    }
    var v = Number(text.substring(start, pos));
    if (!isFinite(v)) fail('non-finite number');
    return v;
  }
  var root = value(0);
  ws();
  if (pos < len) fail('trailing data');
  return root;
}

/* ---- Validation helpers ---- */
function isObj(v) { return v !== null && typeof v === 'object' && !Array.isArray(v); }
function inSet(set, v) { return set.indexOf(v) !== -1; }
function asNum(v, where, field) {
  if (typeof v !== 'number' || !isFinite(v)) {
    throw LayoutError('E_RANGE', where + ': ' + field + ' must be a finite number');
  }
  return v;
}
function ranged(v, lo, hi, loExclusive, where, field) {
  var d = asNum(v, where, field);
  if ((loExclusive ? d <= lo : d < lo) || d > hi) {
    throw LayoutError('E_RANGE', where + ': ' + field + ' out of range [' +
      (loExclusive ? '(' : '[') + lo + ', ' + hi + ']: ' + d);
  }
  return d;
}
function asStr(v, code, where, field) {
  if (typeof v !== 'string') throw LayoutError(code, where + ': ' + field + ' must be a string');
  return v;
}
function asBool(v, where, field) {
  if (typeof v !== 'boolean') throw LayoutError('E_FIELD_TYPE', where + ': ' + field + ' must be a boolean');
  return v;
}
function defaultLabel(c) {
  if (c.type === 'stick') return c.role === 'move' ? 'Move stick' : 'Aim stick';
  if (c.type === 'button') return c.action;
  if (c.type === 'dpad') return 'D-pad';
  return c.side === 'left' ? 'Left trigger' : 'Right trigger';
}

function parseControl(obj, index, warnings) {
  var where = 'controls[' + index + ']';
  if (!isObj(obj)) throw LayoutError('E_CONTROL', where + ' must be an object');
  var c = {};
  if (!Object.prototype.hasOwnProperty.call(obj, 'id')) {
    throw LayoutError('E_CONTROL_ID', where + ': missing "id"');
  }
  c.id = asStr(obj.id, 'E_CONTROL_ID', where, 'id');
  if (c.id.trim() === '' || c.id.length > MAX_ID) {
    throw LayoutError('E_CONTROL_ID', where + ': id must be 1-' + MAX_ID + ' non-blank characters');
  }
  where = 'control "' + c.id + '"';
  if (!Object.prototype.hasOwnProperty.call(obj, 'type')) {
    throw LayoutError('E_CONTROL_TYPE', where + ': missing "type"');
  }
  c.type = asStr(obj.type, 'E_CONTROL_TYPE', where, 'type');
  if (!inSet(TYPES, c.type)) {
    throw LayoutError('E_CONTROL_TYPE', where + ': unknown type "' + c.type + '"');
  }
  var known = COMMON_FIELDS.concat(TYPE_FIELDS[c.type]);
  Object.keys(obj).forEach(function (key) {
    if (known.indexOf(key) === -1) {
      warnings.push({ code: 'W_UNKNOWN_FIELD',
        message: where + ': field "' + key + '" does not apply to type "' + c.type + '" and is ignored' });
    }
  });
  c.anchor = 'center';
  if (Object.prototype.hasOwnProperty.call(obj, 'anchor')) {
    c.anchor = asStr(obj.anchor, 'E_ANCHOR', where, 'anchor');
    if (!inSet(ANCHORS, c.anchor)) throw LayoutError('E_ANCHOR', where + ': unknown anchor "' + c.anchor + '"');
  }
  c.dx = Object.prototype.hasOwnProperty.call(obj, 'dx') ? ranged(obj.dx, -1, 1, false, where, 'dx') : 0;
  c.dy = Object.prototype.hasOwnProperty.call(obj, 'dy') ? ranged(obj.dy, -1, 1, false, where, 'dy') : 0;
  c.w = Object.prototype.hasOwnProperty.call(obj, 'w') ? ranged(obj.w, 0, 1, true, where, 'w') : DEFAULT_SIZE[c.type][0];
  c.h = Object.prototype.hasOwnProperty.call(obj, 'h') ? ranged(obj.h, 0, 1, true, where, 'h') : DEFAULT_SIZE[c.type][1];
  c.rotation = Object.prototype.hasOwnProperty.call(obj, 'rotation') ? ranged(obj.rotation, 0, 360, false, where, 'rotation') : 0;
  c.opacity = Object.prototype.hasOwnProperty.call(obj, 'opacity') ? ranged(obj.opacity, 0, 1, false, where, 'opacity') : 1;
  c.visible = Object.prototype.hasOwnProperty.call(obj, 'visible') ? asBool(obj.visible, where, 'visible') : true;
  c.hitScale = Object.prototype.hasOwnProperty.call(obj, 'hitScale') ? ranged(obj.hitScale, 0.5, 2, false, where, 'hitScale') : 1;
  if (Object.prototype.hasOwnProperty.call(obj, 'label')) {
    c.label = asStr(obj.label, 'E_FIELD_TYPE', where, 'label');
    if (c.label.length > MAX_LABEL) {
      throw LayoutError('E_RANGE', where + ': label must be at most ' + MAX_LABEL + ' characters');
    }
  }
  if (c.type === 'stick') {
    if (!Object.prototype.hasOwnProperty.call(obj, 'role')) {
      throw LayoutError('E_ROLE', where + ': stick requires "role"');
    }
    c.role = asStr(obj.role, 'E_ROLE', where, 'role');
    if (!inSet(STICK_ROLES, c.role)) throw LayoutError('E_ROLE', where + ': role must be move or aim');
    c.deadZone = Object.prototype.hasOwnProperty.call(obj, 'deadZone') ? ranged(obj.deadZone, 0, 0.9, false, where, 'deadZone') : 0.2;
    c.mode = 'fixed';
    if (Object.prototype.hasOwnProperty.call(obj, 'mode')) {
      c.mode = asStr(obj.mode, 'E_RANGE', where, 'mode');
      if (!inSet(STICK_MODES, c.mode)) throw LayoutError('E_RANGE', where + ': mode must be fixed or floating');
    }
    c.curve = 'linear';
    if (Object.prototype.hasOwnProperty.call(obj, 'curve')) {
      c.curve = asStr(obj.curve, 'E_RANGE', where, 'curve');
      if (!inSet(STICK_CURVES, c.curve)) throw LayoutError('E_RANGE', where + ': curve must be linear or ease');
    }
    c.radius = Object.prototype.hasOwnProperty.call(obj, 'radius') ? ranged(obj.radius, 0, 0.5, true, where, 'radius') : 0.08;
  } else if (c.type === 'button') {
    if (!Object.prototype.hasOwnProperty.call(obj, 'action')) {
      throw LayoutError('E_ACTION', where + ': button requires "action"');
    }
    c.action = asStr(obj.action, 'E_ACTION', where, 'action');
    if (!inSet(ACTIONS, c.action)) {
      throw LayoutError('E_ACTION', where + ': unknown action "' + c.action + '" (must be one of the MappingProfile actions)');
    }
    c.shape = 'circle';
    if (Object.prototype.hasOwnProperty.call(obj, 'shape')) {
      c.shape = asStr(obj.shape, 'E_RANGE', where, 'shape');
      if (!inSet(BUTTON_SHAPES, c.shape)) throw LayoutError('E_RANGE', where + ': shape must be circle or rounded-rect');
    }
  } else if (c.type === 'dpad') {
    c.diagonals = Object.prototype.hasOwnProperty.call(obj, 'diagonals') ? asBool(obj.diagonals, where, 'diagonals') : true;
  } else {
    if (!Object.prototype.hasOwnProperty.call(obj, 'side')) {
      throw LayoutError('E_SIDE', where + ': trigger requires "side"');
    }
    c.side = asStr(obj.side, 'E_SIDE', where, 'side');
    if (!inSet(TRIGGER_SIDES, c.side)) throw LayoutError('E_SIDE', where + ': side must be left or right');
  }
  if (c.label === undefined) c.label = defaultLabel(c);
  return c;
}

/* ---- Geometry ---- */
function anchorPoint(anchor) { return ANCHOR_POINTS[anchor]; }

/* Visual rect in normalized coords: {left, top, right, bottom}. */
function rect(c) {
  var a = ANCHOR_POINTS[c.anchor];
  var cx = a[0] + c.dx, cy = a[1] + c.dy;
  return { left: cx - c.w / 2, top: cy - c.h / 2, right: cx + c.w / 2, bottom: cy + c.h / 2 };
}

function rectPx(c, vw, vh) {
  var r = rect(c);
  return { left: r.left * vw, top: r.top * vh, right: r.right * vw, bottom: r.bottom * vh };
}

/* Touch hitbox in normalized coords: visual rect scaled by hitScale about
 * its center, then the axis-aligned bounding box when rotated. */
function hitRect(c) {
  var r = rect(c);
  var cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
  var hw = (r.right - r.left) / 2 * c.hitScale;
  var hh = (r.bottom - r.top) / 2 * c.hitScale;
  if (c.rotation !== 0) {
    var rad = (c.rotation % 180) * Math.PI / 180;
    var cos = Math.abs(Math.cos(rad)), sin = Math.abs(Math.sin(rad));
    var nhw = hw * cos + hh * sin, nhh = hw * sin + hh * cos;
    hw = nhw; hh = nhh;
  }
  return { left: cx - hw, top: cy - hh, right: cx + hw, bottom: cy + hh };
}

function geometryWarnings(layout) {
  var warnings = [];
  var visible = layout.controls.filter(function (c) { return c.visible; });
  visible.forEach(function (c) {
    var r = rect(c);
    if (r.left < 0 || r.top < 0 || r.right > 1 || r.bottom > 1) {
      warnings.push({ code: 'W_OFFSCREEN', message: 'control "' + c.id + '" extends beyond the viewport' });
    }
  });
  for (var i = 0; i < visible.length; i++) {
    for (var j = i + 1; j < visible.length; j++) {
      var a = rect(visible[i]), b = rect(visible[j]);
      if (a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom) {
        warnings.push({ code: 'W_OVERLAP',
          message: 'controls "' + visible[i].id + '" and "' + visible[j].id + '" overlap' });
      }
    }
  }
  return warnings;
}

/* ---- Parse / serialize ---- */
function parse(text) {
  if (typeof text !== 'string') throw LayoutError('E_JSON', 'input must be a string');
  var bytes;
  if (typeof TextEncoder !== 'undefined') bytes = new TextEncoder().encode(text).length;
  else bytes = text.length;
  if (bytes > MAX_INPUT_BYTES) throw LayoutError('E_TOO_LARGE', 'input exceeds ' + MAX_INPUT_BYTES + ' bytes');
  var root;
  try { root = parseJson(text); }
  catch (e) {
    if (e && e.code === 'E_JSON') throw e;
    throw LayoutError('E_JSON', (e && e.message) || 'malformed JSON');
  }
  if (!isObj(root)) throw LayoutError('E_FORMAT', 'top level must be a JSON object');
  var warnings = [];
  Object.keys(root).forEach(function (key) {
    if (LAYOUT_FIELDS.indexOf(key) === -1) {
      warnings.push({ code: 'W_UNKNOWN_FIELD', message: 'unknown top-level field "' + key + '" ignored' });
    }
  });
  if (!Object.prototype.hasOwnProperty.call(root, 'format')) {
    throw LayoutError('E_FORMAT', 'missing "format"');
  }
  if (root.format !== FORMAT_ID) throw LayoutError('E_FORMAT', 'format must be "' + FORMAT_ID + '"');
  if (!Object.prototype.hasOwnProperty.call(root, 'version')) {
    throw LayoutError('E_VERSION', 'missing "version"');
  }
  if (typeof root.version !== 'number' || root.version !== VERSION) {
    throw LayoutError('E_VERSION', 'version must be integer ' + VERSION);
  }
  if (!Object.prototype.hasOwnProperty.call(root, 'name')) {
    throw LayoutError('E_NAME', 'missing "name"');
  }
  var name = asStr(root.name, 'E_NAME', 'layout', 'name');
  if (name.trim() === '' || name.length > MAX_NAME) {
    throw LayoutError('E_NAME', 'name must be 1-' + MAX_NAME + ' non-blank characters');
  }
  var layout = { name: name, orientation: 'any', meta: {}, controls: [] };
  if (Object.prototype.hasOwnProperty.call(root, 'orientation')) {
    layout.orientation = asStr(root.orientation, 'E_ORIENTATION', 'layout', 'orientation');
    if (!inSet(ORIENTATIONS, layout.orientation)) {
      throw LayoutError('E_ORIENTATION', 'orientation must be landscape, portrait, or any');
    }
  }
  if (Object.prototype.hasOwnProperty.call(root, 'meta')) {
    if (!isObj(root.meta)) throw LayoutError('E_FIELD_TYPE', 'layout: meta must be an object');
    Object.keys(root.meta).forEach(function (key) {
      if (META_FIELDS.indexOf(key) === -1) {
        warnings.push({ code: 'W_UNKNOWN_FIELD', message: 'unknown meta field "' + key + '" ignored' });
      } else {
        layout.meta[key] = asStr(root.meta[key], 'E_FIELD_TYPE', 'meta', key);
      }
    });
  }
  if (!Object.prototype.hasOwnProperty.call(root, 'controls')) {
    throw LayoutError('E_CONTROLS', 'missing "controls"');
  }
  if (!Array.isArray(root.controls)) throw LayoutError('E_CONTROLS', 'controls must be an array');
  if (root.controls.length === 0) throw LayoutError('E_CONTROLS', 'controls must not be empty');
  if (root.controls.length > MAX_CONTROLS) {
    throw LayoutError('E_CONTROLS', 'at most ' + MAX_CONTROLS + ' controls');
  }
  var ids = {};
  root.controls.forEach(function (entry, i) {
    var c = parseControl(entry, i, warnings);
    if (Object.prototype.hasOwnProperty.call(ids, c.id)) {
      throw LayoutError('E_CONTROL_ID', 'control "' + c.id + '": duplicate id "' + c.id + '"');
    }
    ids[c.id] = true;
    layout.controls.push(c);
  });
  warnings = warnings.concat(geometryWarnings(layout));
  return { layout: layout, warnings: warnings };
}

function controlObject(c) {
  var o = {};
  o.id = c.id;
  o.type = c.type;
  o.anchor = c.anchor;
  o.dx = c.dx;
  o.dy = c.dy;
  o.w = c.w;
  o.h = c.h;
  o.rotation = c.rotation;
  o.opacity = c.opacity;
  o.label = c.label;
  o.visible = c.visible;
  o.hitScale = c.hitScale;
  if (c.type === 'stick') {
    o.role = c.role;
    o.deadZone = c.deadZone;
    o.mode = c.mode;
    o.curve = c.curve;
    o.radius = c.radius;
  } else if (c.type === 'button') {
    o.action = c.action;
    o.shape = c.shape;
  } else if (c.type === 'dpad') {
    o.diagonals = c.diagonals;
  } else {
    o.side = c.side;
  }
  return o;
}

/* Canonical serialization: fixed key order, defaults applied, 2-space
 * pretty form. Same shape as the Java serializer. */
function serialize(layout) {
  var root = {};
  root.format = FORMAT_ID;
  root.version = VERSION;
  root.name = layout.name;
  root.orientation = layout.orientation;
  var meta = {};
  META_FIELDS.forEach(function (key) {
    if (Object.prototype.hasOwnProperty.call(layout.meta, key)) meta[key] = layout.meta[key];
  });
  root.meta = meta;
  root.controls = layout.controls.map(controlObject);
  return JSON.stringify(root, null, 2);
}

function cloneLayout(layout) {
  return JSON.parse(JSON.stringify(layout));
}

function defaultControl(type, id) {
  var c = {
    id: id, type: type, anchor: 'center', dx: 0, dy: 0,
    w: DEFAULT_SIZE[type][0], h: DEFAULT_SIZE[type][1],
    rotation: 0, opacity: 1, visible: true, hitScale: 1
  };
  if (type === 'stick') { c.role = 'move'; c.deadZone = 0.2; c.mode = 'fixed'; c.curve = 'linear'; c.radius = 0.08; }
  if (type === 'button') { c.action = 'Confirm'; c.shape = 'circle'; }
  if (type === 'dpad') { c.diagonals = true; }
  if (type === 'trigger') { c.side = 'left'; }
  c.label = defaultLabel(c);
  return c;
}

var api = {
  FORMAT_ID: FORMAT_ID, VERSION: VERSION,
  MAX_INPUT_BYTES: MAX_INPUT_BYTES, MAX_CONTROLS: MAX_CONTROLS,
  ACTIONS: ACTIONS, TYPES: TYPES, ANCHORS: ANCHORS, ORIENTATIONS: ORIENTATIONS,
  STICK_ROLES: STICK_ROLES, STICK_MODES: STICK_MODES, STICK_CURVES: STICK_CURVES,
  BUTTON_SHAPES: BUTTON_SHAPES, TRIGGER_SIDES: TRIGGER_SIDES,
  ANCHOR_POINTS: ANCHOR_POINTS, DEFAULT_SIZE: DEFAULT_SIZE,
  LayoutError: LayoutError,
  parse: parse, serialize: serialize,
  rect: rect, rectPx: rectPx, hitRect: hitRect, anchorPoint: anchorPoint,
  geometryWarnings: geometryWarnings,
  cloneLayout: cloneLayout, defaultControl: defaultControl,
  parseJson: parseJson
};

if (typeof module !== 'undefined' && module.exports) module.exports = api;
global.RamenLayout = api;
})(typeof globalThis !== 'undefined' ? globalThis : this);
