// Browser equivalent of Complete/cfg/input.cfg's tactical camera section.
window.addEventListener('kr-camera-ready', () => {
  const canvas = document.getElementById('canvas');
  canvas.title = 'ПКМ — поворот и наклон. СКМ или Ctrl + ПКМ — сдвиг. Колесо — приближение.';
  const move = (...args) => Module._kr_move_camera(...args);
  const held = new Map(), touches = new Map();
  const keys = new Set(['ArrowLeft', 'ArrowRight', 'ArrowUp', 'ArrowDown', 'PageUp', 'PageDown']);
  const editable = target => target instanceof Element && target.closest('input, textarea, select, [contenteditable=true]');
  let ctrl = false, edgeX = 0, edgeY = 0, previousTime = performance.now();

  function keyMotion(code, seconds) {
    const horizontal = Number(code === 'ArrowRight') - Number(code === 'ArrowLeft');
    const vertical = Number(code === 'ArrowUp') - Number(code === 'ArrowDown');
    const zoom = Number(code === 'PageDown') - Number(code === 'PageUp');
    const speed = seconds * 10;
    move(ctrl ? 0 : horizontal * speed, ctrl ? 0 : vertical * speed,
         ctrl ? horizontal * seconds * 1.5 : 0, ctrl ? -vertical * seconds * 1.5 : 0, zoom * seconds * 2, 0);
  }
  Module.krStepCamera = now => {
    const start = Math.max(previousTime, now - 100);
    previousTime = now;
    if (document.hidden || now <= start) return;
    for (const [code, after] of held) {
      const seconds = Math.max(0, now - Math.max(start, after)) / 1000;
      if (seconds) keyMotion(code, seconds);
    }
    const dt = now - start;
    move(edgeX * 4 * dt / 1000, edgeY * 4 * dt / 1000, 0, 0, 0, dt);
  };
  window.addEventListener('keydown', event => {
    ctrl = event.ctrlKey;
    if (!keys.has(event.code) || editable(event.target) || event.altKey || event.metaKey) return;
    event.preventDefault();
    if (held.has(event.code) || event.repeat) return;
    // A brief tap and the first interval of a held key produce the same initial motion.
    keyMotion(event.code, 0.05);
    held.set(event.code, performance.now() + 50);
  });
  window.addEventListener('keyup', event => {
    Module.krStepCamera(performance.now());
    held.delete(event.code);
    ctrl = event.ctrlKey;
  });
  function clearInput() {
    held.clear();
    touches.clear();
    ctrl = false;
    edgeX = edgeY = 0;
    previousTime = performance.now();
  }
  window.addEventListener('blur', clearInput);
  document.addEventListener('visibilitychange', clearInput);
  document.addEventListener('focusin', event => { if (editable(event.target)) clearInput(); });

  function touchPair() {
    const [a, b] = touches.values();
    return { x: (a.x + b.x) / 2, y: (a.y + b.y) / 2, gap: Math.hypot(a.x - b.x, a.y - b.y) };
  }
  canvas.addEventListener('pointerdown', event => {
    edgeX = edgeY = 0;
    if (event.pointerType === 'touch') touches.set(event.pointerId, { x: event.clientX, y: event.clientY });
    canvas.setPointerCapture(event.pointerId);
    canvas.focus({ preventScroll: true });
    event.preventDefault();
  });
  canvas.addEventListener('pointermove', event => {
    const dx = event.movementX, dy = event.movementY;
    if (event.pointerType === 'touch') {
      const old = touches.get(event.pointerId);
      if (!old) return;
      const earlier = touches.size === 2 ? touchPair() : null;
      touches.set(event.pointerId, { x: event.clientX, y: event.clientY });
      if (touches.size === 1) move(0, 0, (event.clientX - old.x) * 0.008, (old.y - event.clientY) * 0.008, 0, 0);
      if (earlier) {
        const next = touchPair();
        const zoom = earlier.gap && next.gap ? -2 * Math.log(next.gap / earlier.gap) : 0;
        move((earlier.x - next.x) * 0.025, (next.y - earlier.y) * 0.025, 0, 0, zoom, 0);
      }
    } else if (event.buttons & 4 || (event.buttons & 2 && event.ctrlKey)) {
      move(-dx * 0.025, dy * 0.025, 0, 0, 0, 0);
    } else if (event.buttons & 3) {
      move(0, 0, dx * 0.008, -dy * 0.008, 0, 0);
    } else {
      const bounds = canvas.getBoundingClientRect();
      edgeX = Number(event.clientX > bounds.right - 4) - Number(event.clientX < bounds.left + 4);
      edgeY = Number(event.clientY < bounds.top + 4) - Number(event.clientY > bounds.bottom - 4);
    }
  });
  for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) {
    canvas.addEventListener(type, event => {
      touches.delete(event.pointerId);
      edgeX = edgeY = 0;
    });
  }
  canvas.addEventListener('pointerleave', () => { edgeX = edgeY = 0; });
  canvas.addEventListener('contextmenu', event => event.preventDefault());
  canvas.addEventListener('auxclick', event => { if (event.button === 1) event.preventDefault(); });
  canvas.addEventListener('wheel', event => {
    if (!event.deltaY) return;
    event.preventDefault();
    move(0, 0, 0, 0, Math.sign(event.deltaY) * 0.2, 0);
  }, { passive: false });
}, { once: true });
