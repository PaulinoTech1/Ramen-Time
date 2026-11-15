/* Ramen Time wireless controller page (Milestone B, v1). Vanilla JS,
 * Pointer Events, no frameworks. The layout drives everything: this
 * page fetches /layout.json (the same bytes the server validated) and
 * renders every visible control from it.
 *
 * Wire protocol v1 (see docs/wireless/protocol-v1.md):
 *   hello  {"v":1,"type":"hello","token":"...","reclaim":"...","name":"..."}
 *   input  {"v":1,"type":"input","seq":N,"controls":[{...}, ...]}
 *   ping   {"v":1,"type":"ping"}
 *   bye    {"v":1,"type":"bye"}
 * Input is full-state (every control, current value) on every change,
 * plus a 10 Hz resend and a 5 s ping. Sequence numbers start at 1 and
 * restart at 1 after a reclaim (the server resets its window then).
 * Input is NEVER sent before the welcome: the server drops
 * connections that send input before approval.
 *
 * Client-side responsibilities: stick dead zone + curve (the server
 * validates ranges only), D-pad quantization, trigger pull mapping.
 * Stick Y follows physical-stick convention: pushing up reports
 * negative Y, exactly like a DualSense AXIS_Y. */
(function () {
  'use strict';

  var statusMark = document.getElementById('status-mark');
  var statusText = document.getElementById('status-text');
  var controlsRoot = document.getElementById('controls');

  var ANCHORS = {
    'top-left': [0, 0], 'top-center': [0.5, 0], 'top-right': [1, 0],
    'center-left': [0, 0.5], 'center': [0.5, 0.5], 'center-right': [1, 0.5],
    'bottom-left': [0, 1], 'bottom-center': [0.5, 1], 'bottom-right': [1, 1]
  };

  var params = new URLSearchParams(location.search);
  var partyToken = params.get('token');
  var sessionToken = null;
  var socket = null;
  var state = 'loading'; // loading | connecting | waiting | connected | denied | error | reconnecting
  var seq = 0;
  var reconnectAttempt = 0;
  var reconnectTimer = null;
  var resendTimer = null;
  var pingTimer = null;
  var helloSent = false;
  var controls = []; // rendered control records
  var values = {}; // id -> current wire value object
  var phoneName = 'Phone-' + Math.floor(Math.random() * 0xffff).toString(16).padStart(4, '0');
  var wakeLockTried = false;

  function setStatus(mark, text) {
    statusMark.textContent = mark;
    statusText.textContent = text;
  }

  function round4(v) {
    return Math.round(v * 10000) / 10000;
  }

  /* ---------- layout ---------- */

  function fetchLayout(attemptsLeft) {
    fetch('/layout.json', { cache: 'no-store' })
      .then(function (resp) {
        if (!resp.ok) throw new Error('layout fetch failed: ' + resp.status);
        return resp.json();
      })
      .then(function (layout) {
        if (!layout || layout.format !== 'ramen-layout' || layout.version !== 1
          || !Array.isArray(layout.controls)) {
          throw new Error('layout format not recognized');
        }
        renderLayout(layout);
        connect();
      })
      .catch(function (err) {
        if (attemptsLeft > 0) {
          setStatus('\u25CB', 'Loading controller layout... (retrying)');
          setTimeout(function () { fetchLayout(attemptsLeft - 1); }, 3000);
        } else {
          state = 'error';
          setStatus('\u2715', 'Could not load the controller layout. ' + err.message
            + ' Reload the page to try again.');
        }
      });
  }

  function renderLayout(layout) {
    controlsRoot.innerHTML = '';
    controls = [];
    values = {};
    layout.controls.forEach(function (c) {
      if (c.visible === false) return;
      var record = createControl(c);
      if (record) {
        controls.push(record);
        values[c.id] = record.neutral();
      }
    });
  }

  function createControl(c) {
    var anchor = ANCHORS[c.anchor || 'center'] || ANCHORS.center;
    var cx = anchor[0] + (c.dx || 0);
    var cy = anchor[1] + (c.dy || 0);
    var w = c.w || 0.1, h = c.h || 0.1;
    var hitScale = c.hitScale || 1;
    var hw = w * hitScale, hh = h * hitScale;
    var el = document.createElement('div');
    el.className = 'control';
    el.style.left = ((cx - hw / 2) * 100) + '%';
    el.style.top = ((cy - hh / 2) * 100) + '%';
    el.style.width = (hw * 100) + '%';
    el.style.height = (hh * 100) + '%';
    var visual = document.createElement('div');
    visual.className = 'visual';
    // The visual is the w x h rect centered in the hit box; rotation
    // and opacity live here so hit testing stays axis-aligned.
    visual.style.left = ((1 - 1 / hitScale) / 2 * 100) + '%';
    visual.style.top = ((1 - 1 / hitScale) / 2 * 100) + '%';
    visual.style.width = (100 / hitScale) + '%';
    visual.style.height = (100 / hitScale) + '%';
    if (c.rotation) visual.style.transform = 'rotate(' + c.rotation + 'deg)';
    if (c.opacity !== undefined && c.opacity !== 1) visual.style.opacity = c.opacity;
    el.appendChild(visual);
    controlsRoot.appendChild(el);

    if (c.label) {
      var label = document.createElement('div');
      label.className = 'label';
      label.textContent = c.label;
      visual.appendChild(label);
    }

    switch (c.type) {
      case 'stick': return makeStick(c, el, visual);
      case 'button': return makeButton(c, el, visual);
      case 'dpad': return makeDpad(c, el, visual);
      case 'trigger': return makeTrigger(c, el, visual);
      default: el.remove(); return null;
    }
  }

  /* ---------- sticks ---------- */

  function makeStick(c, el, visual) {
    visual.classList.add('stick-base');
    var nub = document.createElement('div');
    nub.className = 'stick-nub';
    visual.appendChild(nub);
    var activePointer = null;
    var origin = null; // {x, y} in client coords
    var deadZone = (c.deadZone === undefined) ? 0.2 : c.deadZone;
    var radiusFrac = c.radius || 0.08;
    var floating = c.mode === 'floating';
    var ease = c.curve === 'ease';

    function neutral() { return { id: c.id, x: 0, y: 0 }; }

    function update(clientX, clientY) {
      var travel = radiusFrac * Math.min(window.innerWidth, window.innerHeight);
      var dx = (clientX - origin.x) / travel;
      var dy = (clientY - origin.y) / travel;
      var mag = Math.sqrt(dx * dx + dy * dy);
      if (mag > 1) { dx /= mag; dy /= mag; mag = 1; }
      var out;
      if (mag === 0 || mag < deadZone) {
        out = { x: 0, y: 0 };
      } else {
        var scaled = (mag - deadZone) / (1 - deadZone);
        if (ease) scaled = scaled * scaled * (3 - 2 * scaled); // smoothstep
        out = { x: round4(dx / mag * scaled), y: round4(dy / mag * scaled) };
      }
      values[c.id] = { id: c.id, x: out.x, y: out.y };
      // Nub visual: move within the base, capped at the base edge.
      var rect = visual.getBoundingClientRect();
      var maxOff = 0.29 * Math.min(rect.width, rect.height);
      var ox = Math.max(-maxOff, Math.min(maxOff, out.x * travel));
      var oy = Math.max(-maxOff, Math.min(maxOff, out.y * travel));
      nub.style.transform = 'translate(' + ox + 'px,' + oy + 'px)';
      sendInput();
    }

    function release() {
      activePointer = null;
      origin = null;
      values[c.id] = neutral();
      nub.style.transform = '';
      el.classList.remove('active');
      sendInput();
    }

    el.addEventListener('pointerdown', function (e) {
      if (activePointer !== null) return;
      activePointer = e.pointerId;
      el.setPointerCapture(e.pointerId);
      var rect = visual.getBoundingClientRect();
      origin = floating
        ? { x: e.clientX, y: e.clientY }
        : { x: rect.left + rect.width / 2, y: rect.top + rect.height / 2 };
      el.classList.add('active');
      tryWakeLock();
      update(e.clientX, e.clientY);
      e.preventDefault();
    });
    el.addEventListener('pointermove', function (e) {
      if (e.pointerId !== activePointer) return;
      update(e.clientX, e.clientY);
      e.preventDefault();
    });
    function end(e) {
      if (e.pointerId !== activePointer) return;
      release();
    }
    el.addEventListener('pointerup', end);
    el.addEventListener('pointercancel', end);
    return { neutral: neutral, release: release };
  }

  /* ---------- buttons ---------- */

  function makeButton(c, el, visual) {
    visual.classList.add(c.shape === 'rounded-rect' ? 'rounded-rect' : 'circle');
    var pointers = new Set();
    function neutral() { return { id: c.id, pressed: false }; }
    function refresh() {
      var pressed = pointers.size > 0;
      values[c.id] = { id: c.id, pressed: pressed };
      el.classList.toggle('active', pressed);
      sendInput();
    }
    function release() {
      pointers.clear();
      refresh();
    }
    el.addEventListener('pointerdown', function (e) {
      pointers.add(e.pointerId);
      el.setPointerCapture(e.pointerId);
      tryWakeLock();
      refresh();
      e.preventDefault();
    });
    function end(e) {
      if (!pointers.has(e.pointerId)) return;
      pointers.delete(e.pointerId);
      refresh();
    }
    el.addEventListener('pointerup', end);
    el.addEventListener('pointercancel', end);
    return { neutral: neutral, release: release };
  }

  /* ---------- d-pad ---------- */

  function makeDpad(c, el, visual) {
    visual.classList.add('dpad-cross');
    var barH = document.createElement('div'); barH.className = 'dpad-bar-h';
    var barV = document.createElement('div'); barV.className = 'dpad-bar-v';
    var dot = document.createElement('div'); dot.className = 'dpad-dot';
    visual.appendChild(barH); visual.appendChild(barV); visual.appendChild(dot);
    var activePointer = null;
    var diagonals = c.diagonals !== false;
    function neutral() { return { id: c.id, x: 0, y: 0 }; }
    function update(clientX, clientY) {
      var rect = el.getBoundingClientRect();
      var nx = (clientX - (rect.left + rect.width / 2)) / (rect.width / 2);
      var ny = (clientY - (rect.top + rect.height / 2)) / (rect.height / 2);
      var x = nx > 1 / 3 ? 1 : (nx < -1 / 3 ? -1 : 0);
      var y = ny > 1 / 3 ? 1 : (ny < -1 / 3 ? -1 : 0);
      if (!diagonals && x !== 0 && y !== 0) y = 0;
      values[c.id] = { id: c.id, x: x, y: y };
      dot.style.transform = 'translate(' + (x * 28) + '%,' + (y * 28) + '%)';
      el.classList.toggle('active', x !== 0 || y !== 0);
      sendInput();
    }
    function release() {
      activePointer = null;
      values[c.id] = neutral();
      dot.style.transform = '';
      el.classList.remove('active');
      sendInput();
    }
    el.addEventListener('pointerdown', function (e) {
      if (activePointer !== null) return;
      activePointer = e.pointerId;
      el.setPointerCapture(e.pointerId);
      tryWakeLock();
      update(e.clientX, e.clientY);
      e.preventDefault();
    });
    el.addEventListener('pointermove', function (e) {
      if (e.pointerId !== activePointer) return;
      update(e.clientX, e.clientY);
      e.preventDefault();
    });
    function end(e) {
      if (e.pointerId !== activePointer) return;
      release();
    }
    el.addEventListener('pointerup', end);
    el.addEventListener('pointercancel', end);
    return { neutral: neutral, release: release };
  }

  /* ---------- triggers ---------- */

  function makeTrigger(c, el, visual) {
    var fill = document.createElement('div');
    fill.className = 'trigger-fill';
    visual.appendChild(fill);
    var activePointer = null;
    function neutral() { return { id: c.id, value: 0 }; }
    function update(clientY) {
      var rect = el.getBoundingClientRect();
      var v = (rect.bottom - clientY) / rect.height;
      v = Math.max(0, Math.min(1, v));
      values[c.id] = { id: c.id, value: round4(v) };
      fill.style.height = (v * 100) + '%';
      el.classList.toggle('active', v > 0);
      sendInput();
    }
    function release() {
      activePointer = null;
      values[c.id] = neutral();
      fill.style.height = '0%';
      el.classList.remove('active');
      sendInput();
    }
    el.addEventListener('pointerdown', function (e) {
      if (activePointer !== null) return;
      activePointer = e.pointerId;
      el.setPointerCapture(e.pointerId);
      tryWakeLock();
      update(e.clientY);
      e.preventDefault();
    });
    el.addEventListener('pointermove', function (e) {
      if (e.pointerId !== activePointer) return;
      update(e.clientY);
      e.preventDefault();
    });
    function end(e) {
      if (e.pointerId !== activePointer) return;
      release();
    }
    el.addEventListener('pointerup', end);
    el.addEventListener('pointercancel', end);
    return { neutral: neutral, release: release };
  }

  /* ---------- connection ---------- */

  function connect() {
    if (!partyToken) {
      state = 'error';
      setStatus('\u2715', 'This page needs the QR code link. Scan the code on the host phone.');
      return;
    }
    state = 'connecting';
    setStatus('\u25D0', 'Connecting to the host...');
    helloSent = false;
    try {
      socket = new WebSocket('ws://' + location.host + '/');
    } catch (err) {
      scheduleReconnect();
      return;
    }
    socket.addEventListener('open', function () {
      reconnectAttempt = 0;
      var hello = { v: 1, type: 'hello', token: partyToken, name: phoneName };
      if (sessionToken) hello.reclaim = sessionToken;
      socket.send(JSON.stringify(hello));
      helloSent = true;
      state = 'waiting';
      setStatus('\u25D0', 'Connected. Waiting for the host to approve this controller...');
      startPing();
    });
    socket.addEventListener('message', function (event) {
      var msg;
      try { msg = JSON.parse(event.data); } catch (err) { return; }
      if (!msg || msg.v !== 1) return;
      if (msg.type === 'waiting') {
        state = 'waiting';
        setStatus('\u25D0', msg.reason
          ? 'Waiting for the host: ' + msg.reason
          : 'Waiting for the host to approve this controller...');
      } else if (msg.type === 'welcome') {
        sessionToken = msg.session || null;
        seq = 0;
        state = 'connected';
        var slot = (typeof msg.slot === 'number') ? (msg.slot + 1) : '?';
        setStatus('\u25CF', 'Connected as Player ' + slot + '. You are in the game.');
        startResend();
        sendInput();
      } else if (msg.type === 'denied') {
        state = 'denied';
        sessionToken = null;
        setStatus('\u2715', 'Controller pairing denied. Ask the host to approve, then reload this page.');
        stopTimers();
      } else if (msg.type === 'pong') {
        // Heartbeat reply; nothing to display.
      } else if (msg.type === 'error') {
        // A dropped message; the next full-state send recovers it.
      }
    });
    socket.addEventListener('close', function () {
      stopTimers();
      helloSent = false;
      if (state === 'denied' || state === 'error') return;
      state = 'reconnecting';
      setStatus('\u21BB', 'Connection lost. Reconnecting...');
      scheduleReconnect();
    });
    socket.addEventListener('error', function () {
      // The close event follows; the reconnect path handles it.
    });
  }

  function scheduleReconnect() {
    if (reconnectTimer !== null) return;
    var delay = Math.min(1000 * Math.pow(2, reconnectAttempt), 10000);
    reconnectAttempt++;
    reconnectTimer = setTimeout(function () {
      reconnectTimer = null;
      connect();
    }, delay);
  }

  function startResend() {
    stopResend();
    resendTimer = setInterval(sendInput, 100);
  }
  function stopResend() {
    if (resendTimer !== null) { clearInterval(resendTimer); resendTimer = null; }
  }
  function startPing() {
    stopPing();
    pingTimer = setInterval(function () {
      if (socket && socket.readyState === WebSocket.OPEN && helloSent) {
        socket.send(JSON.stringify({ v: 1, type: 'ping' }));
      }
    }, 5000);
  }
  function stopPing() {
    if (pingTimer !== null) { clearInterval(pingTimer); pingTimer = null; }
  }
  function stopTimers() { stopResend(); stopPing(); }

  function sendInput() {
    if (state !== 'connected') return;
    if (!socket || socket.readyState !== WebSocket.OPEN) return;
    var list = [];
    Object.keys(values).forEach(function (id) { list.push(values[id]); });
    seq++;
    socket.send(JSON.stringify({ v: 1, type: 'input', seq: seq, controls: list }));
  }

  function releaseAll() {
    controls.forEach(function (record) { record.release(); });
  }

  function tryWakeLock() {
    // Screen wake lock: attempted once, failures silent. The page is
    // served over LAN HTTP, which is not a secure context, so this
    // request is expected to fail on most browsers; the phone's own
    // screen timeout then applies. Documented, not an error.
    if (wakeLockTried) return;
    wakeLockTried = true;
    try {
      if (navigator.wakeLock && navigator.wakeLock.request) {
        var p = navigator.wakeLock.request('screen');
        if (p && p.catch) p.catch(function () {});
      }
    } catch (err) { /* silent */ }
  }

  controlsRoot.addEventListener('contextmenu', function (e) { e.preventDefault(); });
  document.addEventListener('visibilitychange', function () {
    if (document.hidden) {
      releaseAll();
      if (socket && socket.readyState === WebSocket.OPEN) {
        try { socket.send(JSON.stringify({ v: 1, type: 'bye' })); } catch (err) {}
      }
    }
  });
  window.addEventListener('beforeunload', function () {
    if (socket && socket.readyState === WebSocket.OPEN) {
      try { socket.send(JSON.stringify({ v: 1, type: 'bye' })); } catch (err) {}
    }
  });

  fetchLayout(3);
})();
