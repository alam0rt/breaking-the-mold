"use strict";
/* ClayHammer application: the three views, the tools and the dialogs. */
const UI = {
  tool: 'select', view: {zoom: 2, x: 0, y: 0}, hover: null, drag: null, focus: 'map',
  grid: 16, snap: true, showGrid: true, showColl: false, showEnts: true,
  showBoxes: false, clipParallax: true, animate: false, frame: 0,
  brush: {w: 1, h: 1, cells: new Uint16Array([1]), coll: null},
  withColl: true, opaque: false, coll: {vals: [2], dir: 0}, kind: null, clip: [],
};
const map = $('#paneMap canvas'), camCv = $('#paneCam canvas'), stand = $('#paneStand canvas');
const camFb = new ImageData(SCREEN_W, SCREEN_H), camBuf = newCanvas(SCREEN_W, SCREEN_H);

const TOOLS = {
  select: ['Selection tool', 'V', 'Click or drag a box to select. Ctrl adds, Shift-drag clones. Space-drag pans.'],
  camera: ['Camera tool', 'C', 'Drag in the map to put the camera there.'],
  entity: ['Object tool', 'O', 'Click in the map to place the chosen object.'],
  stamp: ['Tile stamp', 'B', 'Left: stamp. Shift-drag: fill a box. Right-drag: pick up art from the map.'],
  erase: ['Eraser', 'E', 'Drag to erase tiles from the active layer.'],
  fill: ['Flood fill', 'F', 'Click an area of identical tiles to fill it with the stamp.'],
  coll: ['Collision tool', 'K', 'Left: draw. Ramps continue as you drag. Shift-drag: fill a box. Right: erase.'],
};

// --------------------------------------------------------------------------
// Drawing
// --------------------------------------------------------------------------
let queued = false;
function redraw() {
  if (queued) return;
  queued = true;
  requestAnimationFrame(() => { queued = false; paint(); });
}
function fitCanvas(cv) {
  const r = cv.getBoundingClientRect();
  const w = Math.max(1, Math.round(r.width)), h = Math.max(1, Math.round(r.height));
  if (cv.width !== w || cv.height !== h) { cv.width = w; cv.height = h; }
  const g = cv.getContext('2d');
  g.setTransform(1, 0, 0, 1, 0, 0);
  g.imageSmoothingEnabled = false;
  g.fillStyle = '#000'; g.fillRect(0, 0, w, h);
  return g;
}
function paint() {
  const gm = fitCanvas(map), gc = fitCanvas(camCv), gs = fitCanvas(stand);
  if (!ED.doc || !ED.atlas) return;
  paintCamera(gc); paintStand(gs); paintMap(gm); paintStatus();
}
function camFit() {
  let z = Math.min(camCv.width / SCREEN_W, camCv.height / SCREEN_H);
  if (z >= 1) z = Math.floor(z);
  return {z, x: Math.floor((camCv.width - SCREEN_W * z) / 2), y: Math.floor((camCv.height - SCREEN_H * z) / 2)};
}
function paintCamera(g) {
  renderCamera(camFb, UI.animate ? UI.frame : 0, UI.showEnts);
  camBuf.getContext('2d').putImageData(camFb, 0, 0);
  const f = camFit();
  g.drawImage(camBuf, f.x, f.y, SCREEN_W * f.z, SCREEN_H * f.z);
}

/** Side view of the layers as glass planes under a camera. */
function standRows() {
  const L = drawOrder().reverse(), top = 46;
  const rh = Math.max(9, Math.min(26, (stand.height - top - 6) / Math.max(1, L.length)));
  const widest = Math.max(ED.doc.header.width, ...L.map(l => l.x + l.w));
  return {L, top, rh, left: 34, scale: (stand.width - 44) / (widest * TILE)};
}
const occupancy = new WeakMap();
function filledColumns(l) {
  let o = occupancy.get(l.tiles);
  if (!o || l._own) {
    o = new Uint8Array(l.w);
    for (let i = 0; i < l.tiles.length; i++) if (l.tiles[i]) o[i % l.w] = 1;
    occupancy.set(l.tiles, o);
  }
  return o;
}
function paintStand(g) {
  const {L, top, rh, left, scale} = standRows();
  g.font = '10px monospace'; g.textBaseline = 'middle';
  const edges = [];
  L.forEach((l, i) => {
    const y = top + i * rh, on = l.index === ED.active, off = ED.hidden.has(l.index) || !isDrawn(l);
    const hue = isPlayfield(l) ? '224,128,64' : '96,144,208';
    g.fillStyle = `rgba(${hue},${off ? .12 : .25})`;
    g.fillRect(left + l.x * TILE * scale, y + 2, Math.max(1, l.w * TILE * scale), rh - 4);
    g.fillStyle = `rgba(${hue},${off ? .3 : 1})`;
    filledColumns(l).forEach((f, c) => {
      if (f) g.fillRect(left + (l.x + c) * TILE * scale, y + rh / 2 - 1, Math.max(1, TILE * scale), 3);
    });
    g.fillStyle = on ? '#ff0' : '#aaa';
    g.fillText('L' + l.index, 4, y + rh / 2);
    if (on) { g.strokeStyle = '#ff0'; g.strokeRect(left - 1.5, y + .5, stand.width - left - 8, rh - 1); }
    const s = layerScroll(l, 0).x;
    edges.push([left + s * scale, left + (s + SCREEN_W) * scale, y + rh / 2]);
  });
  // What the lens films on each plane; slow planes lag behind the camera.
  const cx = left + (ED.cam.x + SCREEN_W / 2) * scale;
  g.strokeStyle = '#0f0'; g.beginPath();
  for (const side of [0, 1]) {
    g.moveTo(cx, 30);
    for (const e of edges) g.lineTo(e[side], e[2]);
  }
  g.stroke();
  g.fillStyle = '#0f0';
  g.fillRect(cx - 9, 19, 18, 9); g.fillRect(cx - 3, 27, 6, 5);
}

function worldRect() {
  const v = UI.view;
  return {x0: v.x, y0: v.y, x1: v.x + map.width / v.zoom, y1: v.y + map.height / v.zoom};
}
function drawMapLayer(g, l, r, ox, oy) {
  const px = l.x * TILE + ox, py = l.y * TILE + oy;
  const cx0 = Math.max(0, Math.floor((r.x0 - px) / CHUNK_PX)), cy0 = Math.max(0, Math.floor((r.y0 - py) / CHUNK_PX));
  const cx1 = Math.min(Math.ceil(l.w / CHUNK) - 1, Math.floor((r.x1 - px) / CHUNK_PX));
  const cy1 = Math.min(Math.ceil(l.h / CHUNK) - 1, Math.floor((r.y1 - py) / CHUNK_PX));
  for (let cy = cy0; cy <= cy1; cy++) for (let cx = cx0; cx <= cx1; cx++) {
    const c = layerChunk(l, cx, cy), x = px + cx * CHUNK_PX, y = py + cy * CHUNK_PX;
    if (c.op) g.drawImage(c.op, x, y);
    if (c.semi) {
      // Subtract has no canvas mode; difference matches wherever B >= F.
      g.globalCompositeOperation = l.blend === 1 ? 'lighter' : l.blend === 2 ? 'difference' : 'source-over';
      g.drawImage(c.semi, x, y);
      g.globalCompositeOperation = 'source-over';
    }
  }
}
function paintMap(g) {
  const v = UI.view, z = v.zoom, d = ED.doc, h = d.header, r = worldRect();
  const W = h.width * TILE, H = h.height * TILE, px = 1 / z;
  g.setTransform(z, 0, 0, z, -Math.round(v.x * z), -Math.round(v.y * z));
  // The real backdrop colour is often white and never seen in play, so show
  // it only where the camera is.
  g.fillStyle = '#26262e'; g.fillRect(0, 0, W, H);
  g.fillStyle = `rgb(${h.bg.join()})`; g.fillRect(ED.cam.x, ED.cam.y, SCREEN_W, SCREEN_H);
  const cam = {x0: ED.cam.x, y0: ED.cam.y, x1: ED.cam.x + SCREEN_W, y1: ED.cam.y + SCREEN_H};
  for (const l of drawOrder()) {
    if (ED.hidden.has(l.index) || !isDrawn(l)) continue;
    const s = layerShift(l);
    if (isPlayfield(l) || !UI.clipParallax || l.index === ED.active) { drawMapLayer(g, l, r, s.x, s.y); continue; }
    // Backgrounds only line up inside the picture, so show them only there.
    g.save(); g.beginPath(); g.rect(cam.x0, cam.y0, SCREEN_W, SCREEN_H); g.clip();
    const pw = l.wrap_x ? l.span_w * TILE : 0, ph = l.wrap_y ? l.span_h * TILE : 0;
    const kx0 = pw ? Math.floor((cam.x0 - s.x) / pw) : 0, kx1 = pw ? Math.floor((cam.x1 - s.x) / pw) : 0;
    const ky0 = ph ? Math.floor((cam.y0 - s.y) / ph) : 0, ky1 = ph ? Math.floor((cam.y1 - s.y) / ph) : 0;
    for (let ky = ky0; ky <= ky1; ky++) for (let kx = kx0; kx <= kx1; kx++)
      drawMapLayer(g, l, cam, s.x + kx * pw, s.y + ky * ph);
    g.restore();
  }
  const c = d.collision;
  if (c && (UI.showColl || UI.tool === 'coll')) {
    const ox = c.x * TILE, oy = c.y * TILE;
    for (let cy = Math.max(0, Math.floor((r.y0 - oy) / CHUNK_PX)); cy < Math.ceil(c.h / CHUNK) && oy + cy * CHUNK_PX < r.y1; cy++)
      for (let cx = Math.max(0, Math.floor((r.x0 - ox) / CHUNK_PX)); cx < Math.ceil(c.w / CHUNK) && ox + cx * CHUNK_PX < r.x1; cx++)
        g.drawImage(collChunk(cx, cy), ox + cx * CHUNK_PX, oy + cy * CHUNK_PX);
  }
  if (UI.showGrid) {
    const lines = (sx, sy, col) => {
      if (Math.min(sx, sy) * z < 5) return;
      g.strokeStyle = col; g.lineWidth = px; g.beginPath();
      for (let x = Math.max(0, Math.floor(r.x0 / sx) * sx); x <= Math.min(W, r.x1); x += sx) { g.moveTo(x, Math.max(0, r.y0)); g.lineTo(x, Math.min(H, r.y1)); }
      for (let y = Math.max(0, Math.floor(r.y0 / sy) * sy); y <= Math.min(H, r.y1); y += sy) { g.moveTo(Math.max(0, r.x0), y); g.lineTo(Math.min(W, r.x1), y); }
      g.stroke();
    };
    lines(UI.grid, UI.grid, 'rgba(255,255,255,.13)');
    lines(SCREEN_W, SCREEN_H, 'rgba(0,200,200,.45)');
  }
  const box = (x, y, w, hh, col, dash) => {
    g.strokeStyle = col; g.lineWidth = px; g.setLineDash(dash ? [4 * px, 3 * px] : []);
    g.strokeRect(x, y, w, hh); g.setLineDash([]);
  };
  box(0, 0, W, H, '#888');
  if (UI.showEnts) {
    const drag = UI.drag;
    for (const e of d.entities) {
      const b = entityBox(e), on = ED.sel.has(e._id);
      if (UI.showBoxes || on) box(e.x1, e.y1, e.x2 - e.x1, e.y2 - e.y1, on ? '#ff0' : 'rgba(255,0,255,.5)', true);
      if (b.x > r.x1 || b.y > r.y1 || b.x + b.w < r.x0 || b.y + b.h < r.y0) continue;
      if (b.spr) g.drawImage(b.spr.img, b.x, b.y);
      else { g.fillStyle = 'rgba(255,0,255,.4)'; g.fillRect(b.x, b.y, b.w, b.h); }
      if (on || !b.spr) box(b.x, b.y, b.w, b.h, on ? '#f00' : '#f0f');
      if ((on || !b.spr) && z >= 1) {
        g.fillStyle = '#fff'; g.font = `${10 * px}px sans-serif`; g.textBaseline = 'bottom'; g.textAlign = 'left';
        g.fillText(kindName(kindOf(e), e), b.x, b.y - 1);
      }
    }
    const one = handleEntity();
    if (one) for (const p of handles(one)) { g.fillStyle = '#ff0'; g.fillRect(p.x - 3 * px, p.y - 3 * px, 6 * px, 6 * px); }
    if (drag && drag.kind === 'marquee') box(...rectOf(drag.a, drag.b), '#fff', true);
  }
  const sx = h.spawn_x * TILE, sy = h.spawn_y * TILE;
  g.fillStyle = 'rgba(0,255,0,.35)'; g.fillRect(sx, sy, TILE, TILE);
  box(sx, sy, TILE, TILE, ED.sel.has('spawn') ? '#f00' : '#0f0');
  if (z >= .5) { g.fillStyle = '#0f0'; g.font = `${10 * px}px sans-serif`; g.textBaseline = 'bottom'; g.textAlign = 'left'; g.fillText('player start', sx, sy - 1); }
  box(ED.cam.x, ED.cam.y, SCREEN_W, SCREEN_H, '#0f0', UI.tool !== 'camera');

  const l = activeLayer();
  if (l && ['stamp', 'erase', 'fill'].includes(UI.tool)) {
    const s = layerShift(l);
    box(l.x * TILE + s.x, l.y * TILE + s.y, l.w * TILE, l.h * TILE, '#ff0', true);
    paintCursor(g, s, l, box);
  } else if (c && UI.tool === 'coll') {
    box(c.x * TILE, c.y * TILE, c.w * TILE, c.h * TILE, '#ff0', true);
    paintCursor(g, {x: 0, y: 0}, null, box);
  }
}
function paintCursor(g, s, l, box) {
  const D = UI.drag, at = UI.hover;
  if (D && D.cell0) {
    if (D.kind === 'pick' || D.kind === 'rect') {
      const q = cellRect(D.cell0, D.cell1);
      box((q.x + (l ? l.x : 0)) * TILE + s.x, (q.y + (l ? l.y : 0)) * TILE + s.y, q.w * TILE, q.h * TILE, D.kind === 'pick' ? '#0ff' : '#f80');
    }
    return;
  }
  if (!at) return;
  const p = l ? layerCell(l, at) : collCell(at);
  const wx = (p.x + (l ? l.x : 0)) * TILE + s.x, wy = (p.y + (l ? l.y : 0)) * TILE + s.y;
  if (l && UI.tool === 'stamp') {
    g.globalAlpha = .7; drawBrush(g, wx, wy); g.globalAlpha = 1;
    box(wx, wy, UI.brush.w * TILE, UI.brush.h * TILE, '#fff');
  } else if (!l) {
    UI.coll.vals.forEach((v, i) => drawColl(g, v, wx + i * TILE, wy));
    box(wx, wy, UI.coll.vals.length * TILE, TILE, '#fff');
  } else box(wx, wy, TILE, TILE, '#fff');
}
function drawBrush(g, x, y) {
  const b = UI.brush;
  for (let j = 0; j < b.h; j++) for (let i = 0; i < b.w; i++) {
    const t = b.cells[j * b.w + i] & 0xFFF;
    if (t && t <= ED.atlas.count) g.drawImage(ED.atlas.img, (t % ATLAS_COLS) * TILE, Math.floor(t / ATLAS_COLS) * TILE, TILE, TILE, x + i * TILE, y + j * TILE, TILE, TILE);
  }
}
function paintStatus() {
  const w = UI.hover, e = selectedEntities(), b = budget();
  $('#stHelp').textContent = UI.note || TOOLS[UI.tool][2];
  $('#stSel').textContent = e.length === 1 ? kindName(kindOf(e[0]), e[0]) : e.length ? `${e.length} objects selected` : ED.sel.has('spawn') ? 'Player start' : 'No selection';
  $('#stPos').textContent = w ? `@ ${Math.floor(w.x)}, ${Math.floor(w.y)}  tile ${Math.floor(w.x / TILE)}, ${Math.floor(w.y / TILE)}` : '';
  $('#stZoom').textContent = `Zoom ${+UI.view.zoom.toFixed(2)}`;
  $('#stGrid').textContent = `Grid ${UI.grid}${UI.snap ? ' Snap' : ''}`;
  $('#stBudget').className = b.used > b.cap ? 'over' : '';
  $('#stBudget i').style.width = Math.min(100, b.used / b.cap * 100) + '%';
  $('#stBudget b').textContent = `Disc: ${b.used.toLocaleString('en')} / ${b.cap.toLocaleString('en')}`;
  const d = ED.doc;
  document.title = $('#titleText').textContent = `ClayHammer - [${d.level.id} ${d.stage + 1}: ${d.level.name}${isDirty() ? ' *' : ''}]`;
  $$('[data-off]').forEach(el => { el.disabled = COMMANDS[el.dataset.act].off(); });
}
function note(t) { UI.note = t; clearTimeout(note.t); note.t = setTimeout(() => { UI.note = ''; redraw(); }, 7000); redraw(); }

// --------------------------------------------------------------------------
// Geometry helpers
// --------------------------------------------------------------------------
function entityBox(e) {
  const k = kindOf(e), spr = k && k.sprite && ED.sprites.get(k.sprite.id);
  return spr ? {x: e.x + k.sprite.ox, y: e.y + k.sprite.oy, w: spr.w, h: spr.h, spr} : {x: e.x - 8, y: e.y - 8, w: 16, h: 16};
}
const rectOf = (a, b) => [Math.min(a.x, b.x), Math.min(a.y, b.y), Math.abs(a.x - b.x), Math.abs(a.y - b.y)];
const cellRect = (a, b) => ({x: Math.min(a.x, b.x), y: Math.min(a.y, b.y), w: Math.abs(a.x - b.x) + 1, h: Math.abs(a.y - b.y) + 1});
function layerCell(l, w) {
  const s = layerShift(l);
  return {x: Math.floor((w.x - s.x) / TILE) - l.x, y: Math.floor((w.y - s.y) / TILE) - l.y};
}
const collCell = w => ({x: Math.floor(w.x / TILE), y: Math.floor(w.y / TILE)});
const snapV = v => UI.snap ? Math.round(v / UI.grid) * UI.grid : Math.round(v);
function handleEntity() {
  const s = selectedEntities();
  return UI.tool === 'select' && s.length === 1 ? s[0] : null;
}
const handles = e => [['x1', 'y1'], ['x2', 'y1'], ['x1', 'y2'], ['x2', 'y2']].map(([kx, ky]) => ({kx, ky, x: e[kx], y: e[ky]}));
function hitObject(w) {
  if (UI.showEnts) for (let i = ED.doc.entities.length - 1; i >= 0; i--) {
    const e = ED.doc.entities[i], b = entityBox(e);
    if (w.x >= b.x && w.y >= b.y && w.x < b.x + b.w && w.y < b.y + b.h) return e._id;
  }
  const c = collCell(w), h = ED.doc.header;
  return c.x === h.spawn_x && c.y === h.spawn_y ? 'spawn' : null;
}
function centreOn(x, y) {
  UI.view.x = x - map.width / UI.view.zoom / 2; UI.view.y = y - map.height / UI.view.zoom / 2;
  redraw();
}
function zoomTo(z, at) {
  const v = UI.view, a = at || {x: v.x + map.width / v.zoom / 2, y: v.y + map.height / v.zoom / 2};
  z = clamp(z, .05, 16);
  v.x = a.x - (a.x - v.x) * v.zoom / z; v.y = a.y - (a.y - v.y) * v.zoom / z; v.zoom = z;
  redraw();
}
function goTo(x, y) { setCam(x - SCREEN_W / 2, y - SCREEN_H / 2); centreOn(x, y); }

// --------------------------------------------------------------------------
// Map tools
// --------------------------------------------------------------------------
const toWorld = ev => {
  const r = map.getBoundingClientRect();
  return {x: (ev.clientX - r.left) / UI.view.zoom + UI.view.x, y: (ev.clientY - r.top) / UI.view.zoom + UI.view.y};
};
let spaceDown = false;
function stampAt(l, cx, cy, clipRect, ax, ay) {
  // ax, ay: the cell where the brush pattern starts.
  const b = UI.brush, s = layerShift(l);
  const aligned = s.x % TILE === 0 && s.y % TILE === 0;
  for (let j = 0; j < (clipRect ? clipRect.h : b.h); j++) for (let i = 0; i < (clipRect ? clipRect.w : b.w); i++) {
    const k = mod(cy + j - ay, b.h) * b.w + mod(cx + i - ax, b.w), v = b.cells[k];
    if (v || UI.opaque) setTile(l, cx + i, cy + j, v);
    if (b.coll && UI.withColl && aligned) setColl(cx + i + l.x + s.x / TILE, cy + j + l.y + s.y / TILE, b.coll[k]);
  }
}
function pickUp(l, q) {
  const cells = new Uint16Array(q.w * q.h), s = layerShift(l);
  const aligned = s.x % TILE === 0 && s.y % TILE === 0;
  const coll = ED.doc.collision && aligned ? new Uint8Array(q.w * q.h) : null;
  for (let j = 0; j < q.h; j++) for (let i = 0; i < q.w; i++) {
    const x = q.x + i, y = q.y + j;
    if (x >= 0 && y >= 0 && x < l.w && y < l.h) cells[j * q.w + i] = l.tiles[y * l.w + x];
    if (coll) coll[j * q.w + i] = getColl(x + l.x + s.x / TILE, y + l.y + s.y / TILE);
  }
  UI.brush = {w: q.w, h: q.h, cells, coll};
  toolPanel();
}
function floodFill(l, c) {
  if (c.x < 0 || c.y < 0 || c.x >= l.w || c.y >= l.h) return;
  const src = l.tiles, from = src[c.y * l.w + c.x], b = UI.brush;
  const seen = new Uint8Array(l.w * l.h), todo = [c.y * l.w + c.x], hit = [];
  seen[todo[0]] = 1;
  while (todo.length) {
    const i = todo.pop(), x = i % l.w, y = (i - x) / l.w;
    hit.push([x, y]);
    for (const [nx, ny] of [[x - 1, y], [x + 1, y], [x, y - 1], [x, y + 1]]) {
      const n = ny * l.w + nx;
      if (nx < 0 || ny < 0 || nx >= l.w || ny >= l.h || seen[n] || src[n] !== from) continue;
      seen[n] = 1; todo.push(n);
    }
  }
  for (const [x, y] of hit) setTile(l, x, y, b.cells[mod(y - c.y, b.h) * b.w + mod(x - c.x, b.w)]);
}
function lineCells(a, b) {
  const n = Math.max(Math.abs(b.x - a.x), Math.abs(b.y - a.y)), out = [];
  for (let i = 0; i <= n; i++) out.push({x: Math.round(a.x + (b.x - a.x) * (n ? i / n : 0)), y: Math.round(a.y + (b.y - a.y) * (n ? i / n : 0))});
  return out;
}
function drawCollStroke(D, to) {
  const {vals, dir} = UI.coll, n = vals.length;
  if (D.erase || !dir) { for (const p of lineCells(D.cell1, to)) setColl(p.x, p.y, D.erase ? 0 : vals[0]); return; }
  // A ramp keeps climbing (or falling) one tile per run as it is dragged out.
  const k = Math.floor((to.x - D.cell0.x) / n);
  for (let i = Math.min(0, k); i <= Math.max(0, k); i++)
    vals.forEach((v, j) => setColl(D.cell0.x + i * n + j, D.cell0.y + i * dir, v));
}

map.addEventListener('pointerdown', ev => {
  if (!ED.doc || UI.drag) return;
  map.focus(); map.setPointerCapture(ev.pointerId);
  const w = toWorld(ev), l = activeLayer(), right = ev.button === 2, T = UI.tool;
  UI.hover = w;
  if (ev.button === 1 || (spaceDown && !right)) {
    UI.drag = {kind: 'pan', sx: ev.clientX, sy: ev.clientY, x: UI.view.x, y: UI.view.y};
  } else if (T === 'select' && !right) {
    const one = handleEntity(), reach = 5 / UI.view.zoom;
    const grip = one && handles(one).find(p => Math.abs(p.x - w.x) <= reach && Math.abs(p.y - w.y) <= reach);
    if (grip) { begin('Resize trigger box'); UI.drag = {kind: 'grip', id: one._id, ...grip}; redraw(); return; }
    const id = hitObject(w);
    if (id === null) {
      if (!ev.ctrlKey) ED.sel.clear();
      UI.drag = {kind: 'marquee', a: w, b: w, keep: new Set(ED.sel)};
    } else {
      if (ev.ctrlKey) { ED.sel.has(id) ? ED.sel.delete(id) : ED.sel.add(id); }
      else if (!ED.sel.has(id)) ED.sel = new Set([id]);
      if (ED.sel.has(id)) UI.drag = {kind: 'move', a: w, dx: 0, dy: 0, clone: ev.shiftKey, id};
    }
    selectionChanged();
  } else if (T === 'camera' && !right) {
    UI.drag = {kind: 'cam'}; setCam(w.x - SCREEN_W / 2, w.y - SCREEN_H / 2);
  } else if (T === 'entity' && !right) {
    if (!ED.doc.has_entities) { note('This stage has no object list to add to.'); return; }
    const k = UI.kind && ED.kindMap.get(UI.kind);
    if (!k) { note('Choose an object class first.'); return; }
    begin('New object');
    const e = newEntity(k, clamp(snapV(w.x), 0, 0xFFFF), clamp(snapV(w.y), 0, 0xFFFF));
    commit(); ED.sel = new Set([e._id]); selectionChanged();
  } else if (['stamp', 'erase', 'fill'].includes(T) && l) {
    const c = layerCell(l, w);
    if (right || (ev.ctrlKey && T !== 'erase')) UI.drag = {kind: 'pick', cell0: c, cell1: c};
    else if (T === 'fill') { begin('Flood fill'); floodFill(l, c); commit(); }
    else if (ev.shiftKey) UI.drag = {kind: 'rect', cell0: c, cell1: c};
    else {
      begin(T === 'erase' ? 'Erase tiles' : 'Stamp tiles');
      UI.drag = {kind: T, cell0: c, cell1: c};
      T === 'erase' ? eraseTo(l, c) : stampAt(l, c.x, c.y, null, c.x, c.y);
    }
  } else if (T === 'coll') {
    if (!ED.doc.collision) { note('This stage has no collision map.'); return; }
    const c = collCell(w);
    if (ev.shiftKey) UI.drag = {kind: 'rect', cell0: c, cell1: c, erase: right};
    else { begin('Draw collision'); UI.drag = {kind: 'coll', cell0: c, cell1: c, erase: right}; drawCollStroke(UI.drag, c); }
  }
  redraw();
});
function eraseTo(l, c) {
  const s = layerShift(l);
  for (const p of lineCells(UI.drag.cell1, c)) {
    setTile(l, p.x, p.y, 0);
    if (UI.withColl && s.x === 0 && s.y === 0 && isPlayfield(l)) setColl(p.x + l.x, p.y + l.y, 0);
  }
}
map.addEventListener('pointermove', ev => {
  if (!ED.doc) return;
  const w = UI.hover = toWorld(ev), D = UI.drag, l = activeLayer();
  if (D) switch (D.kind) {
    case 'pan': UI.view.x = D.x - (ev.clientX - D.sx) / UI.view.zoom; UI.view.y = D.y - (ev.clientY - D.sy) / UI.view.zoom; break;
    case 'cam': setCam(w.x - SCREEN_W / 2, w.y - SCREEN_H / 2); break;
    case 'marquee': {
      D.b = w;
      const [x, y, ww, hh] = rectOf(D.a, w);
      ED.sel = new Set(D.keep);
      for (const e of ED.doc.entities) { const b = entityBox(e); if (UI.showEnts && b.x < x + ww && b.x + b.w > x && b.y < y + hh && b.y + b.h > y) ED.sel.add(e._id); }
      break;
    }
    case 'grip': { const e = entityById(D.id); const nx = clamp(snapV(w.x), 0, 0xFFFF), ny = clamp(snapV(w.y), 0, 0xFFFF); if (e[D.kx] !== nx || e[D.ky] !== ny) { e[D.kx] = nx; e[D.ky] = ny; touched(); } break; }
    case 'move': {
      const tdx = snapV(w.x - D.a.x), tdy = snapV(w.y - D.a.y);
      if (tdx === D.dx && tdy === D.dy) break;
      if (!ED.txn) {
        begin(D.clone ? 'Clone objects' : 'Move objects');
        if (D.clone) cloneSelection();
      }
      moveSelection(tdx - D.dx, tdy - D.dy, D);
      D.dx = tdx; D.dy = tdy;
      break;
    }
    case 'pick': D.cell1 = layerCell(l, w); break;
    case 'rect': D.cell1 = UI.tool === 'coll' ? collCell(w) : layerCell(l, w); break;
    case 'erase': { const c = layerCell(l, w); eraseTo(l, c); D.cell1 = c; break; }
    case 'stamp': {
      const c = layerCell(l, w), b = UI.brush, o = D.cell0;
      for (const p of lineCells(D.cell1, c))
        stampAt(l, o.x + Math.floor((p.x - o.x) / b.w) * b.w, o.y + Math.floor((p.y - o.y) / b.h) * b.h, null, o.x, o.y);
      D.cell1 = c; break;
    }
    case 'coll': { const c = collCell(w); drawCollStroke(D, c); D.cell1 = c; break; }
  }
  redraw();
});
function endDrag() {
  const D = UI.drag, l = activeLayer();
  UI.drag = null;
  if (!D) return;
  if (D.kind === 'pick') { pickUp(l, cellRect(D.cell0, D.cell1)); if (UI.tool === 'erase') setTool('stamp'); }
  if (D.kind === 'rect') {
    const q = cellRect(D.cell0, D.cell1), coll = UI.tool === 'coll';
    begin(D.erase || UI.tool === 'erase' ? 'Erase box' : 'Fill box');
    if (UI.tool === 'stamp') stampAt(l, q.x, q.y, q, q.x, q.y);
    else for (let y = q.y; y < q.y + q.h; y++) for (let x = q.x; x < q.x + q.w; x++)
      coll ? setColl(x, y, D.erase ? 0 : UI.coll.vals[0]) : setTile(l, x, y, 0);
  }
  if (ED.txn) commit();
  selectionChanged();
}
map.addEventListener('pointerup', endDrag);
map.addEventListener('pointercancel', endDrag);
map.addEventListener('pointerleave', () => { if (!UI.drag) { UI.hover = null; redraw(); } });
map.addEventListener('dblclick', () => { if (UI.tool === 'select' && ED.sel.size) run('props'); });
map.addEventListener('wheel', ev => { ev.preventDefault(); if (ED.doc) zoomTo(UI.view.zoom * (ev.deltaY < 0 ? 1.25 : .8), toWorld(ev)); }, {passive: false});
document.addEventListener('contextmenu', ev => ev.preventDefault());

function cloneSelection() {
  const made = selectedEntities().map(e => {
    const c = {...e, _id: nextId++};
    if (ED.foreign.has(e._id)) ED.foreign.add(c._id);
    return c;
  });
  ED.doc.entities.push(...made);
  ED.sel = new Set(made.map(e => e._id));
  if (made.length) touched();
}
function moveSelection(dx, dy, drag) {
  selectedEntities().forEach(e => moveEntity(e, dx, dy));
  if (ED.sel.has('spawn')) {
    // The player start is stored in whole tiles: bank the remainder.
    const h = ED.doc.header, st = drag || {};
    st.rx = (st.rx || 0) + dx; st.ry = (st.ry || 0) + dy;
    const tx = Math.round(st.rx / TILE), ty = Math.round(st.ry / TILE);
    if (tx || ty) {
      h.spawn_x = clamp(h.spawn_x + tx, 0, h.width - 1); h.spawn_y = clamp(h.spawn_y + ty, 0, h.height - 1);
      st.rx -= tx * TILE; st.ry -= ty * TILE; touched();
    }
  }
}
function selectionChanged() { if (openWins.has('props')) showProps(); redraw(); }

// Camera and multiplane views ----------------------------------------------
camCv.addEventListener('pointerdown', ev => {
  if (!ED.doc) return;
  camCv.focus();
  const z = camFit().z, x = ED.cam.x, y = ED.cam.y;
  dragLoop(ev, m => { setCam(x - (m.clientX - ev.clientX) / z, y - (m.clientY - ev.clientY) / z); redraw(); });
});
stand.addEventListener('pointerdown', ev => {
  if (!ED.doc) return;
  stand.focus();
  const r = stand.getBoundingClientRect(), s = standRows();
  const row = Math.floor((ev.clientY - r.top - s.top) / s.rh);
  if (row >= 0 && row < s.L.length && ev.clientX - r.left < s.left) { setLayer(s.L[row].index); return; }
  const move = m => { setCam((m.clientX - r.left - s.left) / s.scale - SCREEN_W / 2, ED.cam.y); redraw(); };
  move(ev); dragLoop(ev, move);
});
stand.addEventListener('dblclick', () => run('layerProps'));

// --------------------------------------------------------------------------
// Side bar
// --------------------------------------------------------------------------
function setLayer(i) { ED.active = i; ED.hidden.delete(i); layerList(); redraw(); }
function setTool(t) {
  if (UI.drag) endDrag();
  UI.tool = t;
  $$('#tools button').forEach(b => b.classList.toggle('on', b.dataset.tool === t));
  toolPanel(); redraw();
}
function layerList() {
  const top = $('#layerList').scrollTop;
  $('#layerList').innerHTML = drawOrder().reverse().map(l => `<div class="li ${l.index === ED.active ? 'on' : ''}" data-l="${l.index}">
    <input type="checkbox" ${ED.hidden.has(l.index) ? '' : 'checked'}>L${l.index} ${isDrawn(l) ? '' : '(not drawn)'}
    <span class="r">${+(l.scroll_x / 65536).toFixed(2)}x &nbsp;${l.priority}</span></div>`).join('');
  $('#layerList').scrollTop = top;
}
$('#layerList').addEventListener('click', ev => {
  const row = ev.target.closest('.li');
  if (!row) return;
  const i = +row.dataset.l;
  if (ev.target.tagName === 'INPUT') { ED.hidden.has(i) ? ED.hidden.delete(i) : ED.hidden.add(i); layerList(); redraw(); } else setLayer(i);
});
$('#layerList').addEventListener('dblclick', ev => { if (ev.target.tagName !== 'INPUT') run('layerProps'); });

function toolPanel() {
  const el = $('#toolPanel');
  if (!ED.doc) { el.innerHTML = ''; return; }
  const T = UI.tool;
  if (['stamp', 'erase', 'fill'].includes(T)) {
    const b = UI.brush;
    el.innerHTML = `<fieldset><legend>Tile stamp</legend><div class="sunk" style="max-height:200px;background:#000"><canvas class="black" width="${b.w * TILE}" height="${b.h * TILE}"></canvas></div>
      <div class="hint">${b.w} × ${b.h} tiles${b.w * b.h === 1 ? `, no. ${b.cells[0] & 0xFFF}` : ''}${b.coll ? ', with collision' : ''}</div>
      <div class="btns"><button data-act="tiles">Browse…</button></div>
      <div class="fr"><label><input type="checkbox" id="withColl" ${UI.withColl ? 'checked' : ''}> Carry collision along</label></div>
      <div class="fr"><label><input type="checkbox" id="opaque" ${UI.opaque ? 'checked' : ''}> Empty cells erase</label></div></fieldset>
      <fieldset><legend>Tint of stamp</legend><div class="tints">${activeLayer().tints.map((t, i) => `<button data-tint="${i}" title="Tint ${i}: ${t.join(', ')} (128 = unchanged)" style="background:rgb(${t.map(v => Math.min(255, v * 2)).join()})"></button>`).join('')}</div></fieldset>
      <fieldset><legend>Set pieces</legend><select id="pieces" style="width:100%" size="5">${pieces().map((p, i) => `<option value="${i}">${esc(p.name)} (${p.w}×${p.h})</option>`).join('')}</select>
      <div class="btns"><button id="addPiece">Add stamp…</button><button id="delPiece">Remove</button></div></fieldset>`;
    const g = $('canvas', el).getContext('2d');
    drawBrush(g, 0, 0);
    $('#withColl').onchange = ev => { UI.withColl = ev.target.checked; };
    $('#opaque').onchange = ev => { UI.opaque = ev.target.checked; };
    $$('[data-tint]', el).forEach(t => { t.onclick = () => { b.cells = b.cells.map(v => v ? (v & 0xFFF) | (+t.dataset.tint << 12) : 0); toolPanel(); note(`Stamp uses tint ${t.dataset.tint}.`); }; });
    $('#pieces').onchange = ev => {
      const p = pieces()[+ev.target.value];
      UI.brush = {w: p.w, h: p.h, cells: Uint16Array.from(p.cells), coll: p.coll && Uint8Array.from(p.coll)};
      const at = ev.target.value; toolPanel(); $('#pieces').value = at; setTool2('stamp');
    };
    $('#addPiece').onclick = () => openWin('piece', {title: 'Add Set Piece', modal: true, html: '<div class="fr"><label>Name</label><input type="text" id="pieceName" maxlength="40"></div><div class="hint">Set pieces belong to this stage, because each stage has its own tiles.</div>',
      buttons: [['OK', () => { const name = $('#pieceName').value.trim(); if (!name) return false; savePieces([...pieces(), {name, w: b.w, h: b.h, cells: [...b.cells], coll: b.coll && [...b.coll]}]); toolPanel(); }], ['Cancel']]}) && $('#pieceName').focus();
    $('#delPiece').onclick = () => { const i = $('#pieces').value; if (i !== '') { savePieces(pieces().filter((_, k) => k !== +i)); toolPanel(); } };
  } else if (T === 'coll') {
    const v = UI.coll.vals[0];
    el.innerHTML = `<fieldset><legend>Collision</legend><div class="colls">${COLL_BRUSHES.map((b, i) => `<button data-c="${i}" title="${b.name}" class="${b.vals.join() === UI.coll.vals.join() ? 'on' : ''}"><canvas width="${b.vals.length * TILE}" height="16"></canvas></button>`).join('')}</div>
      <div class="fr"><label>Value</label><input type="number" id="cv" min="0" max="255" value="${v}"></div>
      <div class="hint">0x${hex2(v)}: ${esc(collName(v))}</div>
      <div class="fr"><select id="special" style="width:100%"><option value="">Special values used here…</option>${specials().map(([s, n]) => `<option value="${s}">0x${hex2(s)} ${esc(collName(s))} (${n})</option>`).join('')}</select></div>
      <div class="hint">Names of special values are best guesses from the decompilation.</div></fieldset>`;
    $$('[data-c]', el).forEach(b => { const c = COLL_BRUSHES[+b.dataset.c]; c.vals.forEach((x, i) => drawColl($('canvas', b).getContext('2d'), x, i * TILE, 0)); b.onclick = () => { UI.coll = {vals: c.vals, dir: c.dir || 0}; toolPanel(); }; });
    const one = x => { UI.coll = {vals: [clamp(x | 0, 0, 255)], dir: 0}; toolPanel(); };
    $('#cv').onchange = ev => one(+ev.target.value);
    $('#special').onchange = ev => { if (ev.target.value) one(+ev.target.value); };
  } else {
    const ks = ED.kinds.slice().sort((a, b) => kindName(a).localeCompare(kindName(b)));
    if (!UI.kind || !ED.kindMap.has(UI.kind)) UI.kind = ks[0] ? ks[0].type + ':' + ks[0].layer : null;
    const k = UI.kind && ED.kindMap.get(UI.kind);
    el.innerHTML = `<fieldset><legend>New objects</legend><select id="kind" style="width:100%" size="12">${ks.map(x => { const id = x.type + ':' + x.layer; return `<option value="${id}" ${id === UI.kind ? 'selected' : ''}>${esc(kindName(x))} [${id}]</option>`; }).join('')}</select>
      ${k ? `<div class="hint">${esc(k.category || 'No category')}. ${k.count_here} here, ${k.count_level} in this world.${k.sprite ? '' : ' No known sprite in this stage.'}</div>` : ''}</fieldset>`;
    if (k) $('#kind').onchange = ev => { UI.kind = ev.target.value; setTool('entity'); $('#kind').focus(); };
  }
}
const setTool2 = t => { if (UI.tool !== t) setTool(t); else redraw(); };
function specials() {
  const n = new Map(), c = ED.doc.collision;
  if (c) for (const v of c.data) if (v && !isSolid(v)) n.set(v, (n.get(v) || 0) + 1);
  return [...n].sort((a, b) => a[0] - b[0]);
}
const pieceKey = () => `clayhammer.pieces.${ED.levelId}.${ED.stage}`;
function pieces() { try { return JSON.parse(localStorage.getItem(pieceKey())) || []; } catch (e) { return []; } }
function savePieces(p) { try { localStorage.setItem(pieceKey(), JSON.stringify(p)); } catch (e) { note('Could not store the set piece: ' + e.message); } }

// --------------------------------------------------------------------------
// Dialogs
// --------------------------------------------------------------------------
const num = (k, v, lo, hi, step) => `<input type="number" data-k="${k}" value="${v}" min="${lo}" max="${hi}" step="${step || 1}">`;
/** Read a dialog's numeric fields; null (and a note) if one is out of range. */
function readFields(root) {
  const o = {};
  for (const i of $$('[data-k]', root)) {
    if (i.type === 'checkbox') { o[i.dataset.k] = i.checked ? 1 : 0; continue; }
    const v = Number(i.value);
    if (i.value === '' || !Number.isFinite(v) || v < +i.min || v > +i.max) { i.focus(); i.select(); note(`Enter a number from ${i.min} to ${i.max}.`); return null; }
    o[i.dataset.k] = i.step === '1' ? Math.round(v) : v;
  }
  return o;
}
const hexCol = c => '#' + c.map(v => v.toString(16).padStart(2, '0')).join('');
const unhex = s => [1, 3, 5].map(i => parseInt(s.substr(i, 2), 16));

function openStage() {
  openWin('open', {title: 'Open Stage', w: 420, h: 440, modal: true, html: `<div class="sunk" style="height:100%"><table class="lv"><tr><th>World<th>Name<th>Stages (* = changed)</tr>${ED.index.levels.map(l => `<tr><td>${esc(l.id)}<td>${esc(l.name)}<td>${l.stages.map((s, i) => `<button style="padding:1px 6px;min-height:18px" data-o="${esc(l.id)}:${i}">${i + 1}${s.modified ? '*' : ''}</button>`).join('')}</tr>`).join('')}</table></div>`, buttons: [['Cancel']]});
  $('#windows').querySelectorAll('[data-o]').forEach(b => { b.onclick = async () => { closeWin('open'); const [id, s] = b.dataset.o.split(':'); if (await mayDiscard()) load(id, +s); }; });
}
async function mayDiscard() {
  if (!ED.doc || !isDirty()) return true;
  const a = await ask('Save changes to this stage?', ['Yes', 'No', 'Cancel']);
  return a === 'No' || (a === 'Yes' && await save());
}
async function load(id, stage) {
  note('Loading…');
  const j = await api(`/api/stage?level=${encodeURIComponent(id)}&stage=${stage}`);
  if (j.ok === false) { ask(j.error); return false; }
  ['props', 'layer', 'mapprops', 'problems', 'report', 'tiles', 'sheet'].forEach(closeWin);
  ED.levelId = id; ED.stage = stage; ED.atlas = null; ED.foreign.clear();
  adopt(j);
  await loadAtlas();
  if (!ED.atlas) { ask('The tile sheet for this stage could not be loaded.'); return false; }
  loadSprites(redraw);
  UI.brush = {w: 1, h: 1, cells: new Uint16Array([1]), coll: null};
  UI.view.zoom = 2; const h = ED.doc.header; centreOn(h.spawn_x * TILE, h.spawn_y * TILE);
  layerList(); toolPanel(); note(`${j.level.name}, stage ${stage + 1}`);
  try { localStorage.setItem('clayhammer.last', id + ':' + stage); } catch (e) { /* private mode */ }
  return true;
}
async function save() {
  if (ED.txn) commit();
  const edit = buildEdit(), at = refs();
  if (!Object.keys(edit).length) { ED.savedRev = ED.rev; note('No changes to save.'); return true; }
  const r = await api('/api/save', {level: ED.levelId, stage: ED.stage, edit});
  if (!r.ok) { await ask('The stage was not saved.\n\n' + r.error); return false; }
  const dirtyNow = ED.rev !== at.rev;
  markSaved(r.room, r.modified);
  if (dirtyNow) { ED.base = at; ED.savedRev = at.rev; }
  note('Saved to ' + r.work); refreshIndex(); return true;
}
async function refreshIndex() { const i = await api('/api/index'); if (i.levels) ED.index = i; }

function showProps() {
  const es = selectedEntities();
  if (!es.length) {
    if (ED.sel.has('spawn')) { closeWin('props'); mapProps(); return; }
    openWin('props', {title: 'Object Properties', w: 330, html: '<div class="hint">Nothing is selected.</div>'}); return;
  }
  const same = k => es.every(e => e[k] === es[0][k]) ? es[0][k] : '';
  const k = kindOf(es[0]), sameKind = es.every(e => kindOf(e) === k);
  const old = openWins.get('props'), pos = old && [old.el.style.left, old.el.style.top];
  const FIELDS = [['type', 'Type', 65535], ['layer', 'Object layer', 255], ['variant', 'Variant', 65535], ['flags', 'Flags', 255], ['x', 'X', 65535], ['y', 'Y', 65535], ['x1', 'Trigger left', 65535], ['y1', 'Trigger top', 65535], ['x2', 'Trigger right', 65535], ['y2', 'Trigger bottom', 65535]];
  const win = openWin('props', {title: `Object Properties - ${es.length > 1 ? es.length + ' objects' : kindName(k, es[0])}`, w: 380, html: `
    <div class="fr"><label>Class</label><select id="pc">${sameKind && k ? '' : '<option value="">(various)</option>'}${ED.kinds.map(x => { const id = x.type + ':' + x.layer; return `<option value="${id}" ${sameKind && x === k ? 'selected' : ''}>${esc(kindName(x))} [${id}]</option>`; }).join('')}</select></div>
    <div class="grid4">${FIELDS.map(([f, n, hi]) => `<label>${n}</label><input type="number" data-f="${f}" min="0" max="${hi}" value="${same(f)}" placeholder="various" ${f === 'variant' ? 'list="vars"' : ''}>`).join('')}</div>
    <datalist id="vars">${sameKind && k ? k.variants.map(v => `<option value="${v}">`).join('') : ''}</datalist>
    <div class="hint">${sameKind && k ? `Variants this world uses: ${k.variants.join(', ')}.<br>Start-up function: ${esc(k.fn || 'unknown')}` : ''}</div>
    <div class="hint">The object appears when its trigger box scrolls into view. Names are guesses from the decompilation.</div>`, buttons: [['Close']]});
  if (pos) [win.el.style.left, win.el.style.top] = pos;
  const apply = fn => { begin('Object properties'); selectedEntities().forEach(e => { fn(e); touched(); }); commit(); redraw(); };
  $('#pc').onchange = ev => { if (!ev.target.value) return; const [t, l] = ev.target.value.split(':').map(Number); apply(e => { e.type = t; e.layer = l; }); showProps(); };
  $$('[data-f]', win.body).forEach(i => { i.onchange = () => {
    const v = Number(i.value), f = i.dataset.f;
    if (i.value === '' || !Number.isInteger(v) || v < 0 || v > +i.max) { i.value = same(f); note(`Enter a whole number from 0 to ${i.max}.`); return; }
    apply(e => { if (f === 'x') moveEntity(e, v - e.x, 0); else if (f === 'y') moveEntity(e, 0, v - e.y); else e[f] = v; });
    selectedEntities().length === 1 && $$('[data-f]', win.body).forEach(o => { o.value = selectedEntities()[0][o.dataset.f]; });
  }; });
}

function layerProps() {
  const l = activeLayer();
  const win = openWin('layer', {title: `Layer ${l.index} Properties`, w: 440, modal: true, html: `<div class="grid4">
    <label>Left (tiles)</label>${num('x', l.x, 0, 65535)}<label>Top</label>${num('y', l.y, 0, 65535)}
    <label>Width</label>${num('w', l.w, 1, 4096)}<label>Height</label>${num('h', l.h, 1, 4096)}
    <label>Scroll X</label>${num('sx', +(l.scroll_x / 65536).toFixed(5), 0, 16, 'any')}<label>Scroll Y</label>${num('sy', +(l.scroll_y / 65536).toFixed(5), 0, 16, 'any')}
    <label>Drift X</label>${num('auto_speed_x', s16(l.auto_speed_x), -32768, 32767)}<label>Drift Y</label>${num('auto_speed_y', s16(l.auto_speed_y), -32768, 32767)}
    <label>Repeat width</label>${num('span_w', l.span_w, 0, 65535)}<label>Repeat height</label>${num('span_h', l.span_h, 0, 65535)}
    <label>Depth</label>${num('priority', l.priority, -32768, 32767)}<label>Blend</label><select id="lb">${['Average', 'Add', 'Subtract', 'Not drawn'].map((n, i) => `<option value="${i}" ${i === l.blend ? 'selected' : ''}>${n}</option>`).join('')}</select></div>
    <div class="fr"><label><input type="checkbox" data-k="wx" ${l.wrap_x ? 'checked' : ''}> Repeat across</label><label><input type="checkbox" data-k="wy" ${l.wrap_y ? 'checked' : ''}> Repeat down</label></div>
    <div class="hint">Scroll 1 moves with the playfield, 0 stays still. Drift is in 1/8 pixel per frame and needs repeat on. Objects sit at about depth ${ENTITY_Z}.</div>
    <fieldset><legend>Tints (grey 128 = unchanged)</legend><div class="tints">${l.tints.map((t, i) => `<input type="color" data-t="${i}" title="Tint ${i}" value="${hexCol(t)}" style="width:100%;height:20px;padding:0">`).join('')}</div></fieldset>`,
  buttons: [['OK', () => {
    const f = readFields(win.body);
    if (!f) return false;
    begin('Layer properties');
    const n = activeLayer(), put = (k, v) => { if (n[k] !== v) { n[k] = v; touched(); } };
    if (f.w !== n.w || f.h !== n.h) { n.tiles = resizeGrid(n.tiles, n.w, n.h, f.w, f.h); n._own = true; put('w', f.w); put('h', f.h); }
    for (const k of ['x', 'y', 'span_w', 'span_h', 'priority']) put(k, f[k]);
    // Only touch fixed-point values the user really changed.
    for (const [k, s] of [['scroll_x', 'sx'], ['scroll_y', 'sy']]) if (f[s] !== +(n[k] / 65536).toFixed(5)) put(k, Math.round(f[s] * 65536));
    put('auto_speed_x', f.auto_speed_x & 0xFFFF); put('auto_speed_y', f.auto_speed_y & 0xFFFF);
    if (!!n.wrap_x !== !!f.wx) put('wrap_x', f.wx); if (!!n.wrap_y !== !!f.wy) put('wrap_y', f.wy);
    put('blend', +$('#lb').value);
    $$('[data-t]', win.body).forEach(i => { if (i.value !== hexCol(n.tints[+i.dataset.t])) { n.tints[+i.dataset.t] = unhex(i.value); touched(); } });
    commit(); dropChunks(n.index); layerList(); toolPanel(); redraw();
  }], ['Cancel']]});
}

function mapProps() {
  const h = ED.doc.header, c = ED.doc.collision;
  const win = openWin('mapprops', {title: 'Map Properties', w: 400, modal: true, html: `
    <div class="hint">Level size: ${h.width} × ${h.height} tiles (${+(h.width / 20).toFixed(1)} × ${+(h.height / 16).toFixed(1)} screens). ${h.tile_count} tiles, ${ED.doc.entities.length} objects.</div>
    <div class="grid4"><label>Player start X</label>${num('spx', h.spawn_x, 0, h.width - 1)}<label>Y</label>${num('spy', h.spawn_y, 0, h.height - 1)}
    <label>Backdrop</label><input type="color" id="bg" value="${hexCol(h.bg)}"><label>Second</label><input type="color" id="bg2" value="${hexCol(h.bg2)}"></div>
    ${c ? `<fieldset><legend>Collision map (tiles)</legend><div class="grid4"><label>Left</label>${num('cx', c.x, 0, 65535)}<label>Top</label>${num('cy', c.y, 0, 65535)}<label>Width</label>${num('cw', c.w, 1, 4096)}<label>Height</label>${num('ch', c.h, 1, 4096)}</div></fieldset>` : ''}`,
  buttons: [['OK', () => {
    const f = readFields(win.body);
    if (!f) return false;
    begin('Map properties');
    const H = ED.doc.header, C = ED.doc.collision;
    const put = (o, k, v) => { if (JSON.stringify(o[k]) !== JSON.stringify(v)) { o[k] = v; touched(); } };
    put(H, 'spawn_x', f.spx); put(H, 'spawn_y', f.spy); put(H, 'bg', unhex($('#bg').value)); put(H, 'bg2', unhex($('#bg2').value));
    if (C) {
      if (f.cw !== C.w || f.ch !== C.h) { C.data = resizeGrid(C.data, C.w, C.h, f.cw, f.ch); C._own = true; }
      put(C, 'x', f.cx); put(C, 'y', f.cy); put(C, 'w', f.cw); put(C, 'h', f.ch);
      dropChunks('c');
    }
    commit(); redraw();
  }], ['Cancel']]});
}

function tileBrowser() {
  const A = ED.atlas, rows = Math.ceil((A.count + 1) / ATLAS_COLS), z = 1;
  const win = openWin('tiles', {title: `Tiles - ${A.count}`, w: ATLAS_COLS * TILE + 46, h: Math.min(rows * TILE + 100, 620), html: `<div class="sunk" style="height:100%;background:#000"><canvas width="${ATLAS_COLS * TILE}" height="${rows * TILE}" style="display:block"></canvas></div>`, buttons: [['Close']]});
  const cv = $('canvas', win.body), g = cv.getContext('2d');
  const at = ev => { const r = cv.getBoundingClientRect(); return {x: clamp(Math.floor((ev.clientX - r.left) / TILE / z), 0, ATLAS_COLS - 1), y: clamp(Math.floor((ev.clientY - r.top) / TILE / z), 0, rows - 1)}; };
  const draw = q => { g.clearRect(0, 0, cv.width, cv.height); g.drawImage(A.img, 0, 0); if (q) { g.strokeStyle = '#ff0'; g.lineWidth = 2; g.strokeRect(q.x * TILE + 1, q.y * TILE + 1, q.w * TILE - 2, q.h * TILE - 2); } };
  draw();
  cv.onpointerdown = ev => {
    const a = at(ev); let q = cellRect(a, a); draw(q);
    dragLoop(ev, m => { q = cellRect(a, at(m)); draw(q); }, () => {
      const cells = new Uint16Array(q.w * q.h);
      for (let j = 0; j < q.h; j++) for (let i = 0; i < q.w; i++) { const t = (q.y + j) * ATLAS_COLS + q.x + i; cells[j * q.w + i] = t <= A.count ? t : 0; }
      UI.brush = {w: q.w, h: q.h, cells, coll: null}; setTool('stamp');
    });
  };
}

function problems() {
  const list = findProblems();
  const win = openWin('problems', {title: 'Check for Problems', w: 520, h: 330, html: list.length ? `<div class="sunk" style="height:100%"><table class="lv">${list.map((p, i) => `<tr data-i="${i}"><td>${p.level === 'error' ? 'Error' : 'Warning'}<td style="white-space:normal">${esc(p.text)}</tr>`).join('')}</table></div>` : '<div class="msg">No problems were found.</div>',
    buttons: list.length ? [['Go to', () => { if (cur) { goTo(cur.x, cur.y); if (cur.ids) { ED.sel = new Set(cur.ids); setTool('select'); selectionChanged(); } } return false; }],
      ['Delete object', () => { if (cur && cur.fix === 'delete') { ED.sel = new Set(cur.ids); run('delete'); problems(); } else note('That problem needs fixing by hand.'); return false; }], ['Close']] : [['OK']]});
  let cur = null;
  $$('tr[data-i]', win.body).forEach(r => { r.onclick = () => { $$('tr', win.body).forEach(o => o.classList.toggle('on', o === r)); cur = list[+r.dataset.i]; }; r.ondblclick = () => $('.wfoot button', win.el).click(); });
}

function report() {
  const win = openWin('report', {title: 'Object Report', w: 480, h: 420, html: `<div style="display:flex;flex-direction:column;height:100%"><div class="fr"><label>Filter</label><input type="text" id="rf"></div><div class="sunk" style="flex:1"><table class="lv" id="rt"></table></div></div>`, buttons: [['Close']]});
  const fill = () => {
    const q = $('#rf').value.toLowerCase();
    $('#rt').innerHTML = '<tr><th>Class<th>Type:layer<th>Variant<th>Position</tr>' + ED.doc.entities.filter(e => `${kindName(kindOf(e), e)} ${e.type}:${e.layer}`.toLowerCase().includes(q)).map(e => `<tr data-id="${e._id}"><td>${esc(kindName(kindOf(e), e))}<td>${e.type}:${e.layer}<td>${e.variant}<td>${e.x}, ${e.y}</tr>`).join('');
  };
  fill(); $('#rf').oninput = fill;
  $('#rt').onclick = ev => { const r = ev.target.closest('[data-id]'); if (!r) return; const e = entityById(+r.dataset.id); if (!e) { fill(); return; } $$('tr', win.body).forEach(o => o.classList.toggle('on', o === r)); ED.sel = new Set([e._id]); setTool('select'); goTo(e.x, e.y); selectionChanged(); };
}

function runMap() {
  const ix = ED.index;
  openWin('run', {title: 'Run Map', w: 400, modal: true, html: `
    <div class="fr"><label><input type="radio" name="t" value="port" ${ix.can_port ? 'checked' : 'disabled'}> PC port${ix.can_port ? '' : ' (not built: make port)'}</label></div>
    <div class="fr" style="padding-left:18px"><label><input type="checkbox" id="fromCam"> Start at the camera instead of the player start</label></div>
    <div class="fr"><label><input type="radio" name="t" value="emulator" ${ix.can_emulator ? (ix.can_port ? '' : 'checked') : 'disabled'}> PCSX-Redux${ix.can_emulator ? '' : ' (not available)'}</label></div>
    <div class="hint">The PC port runs the stage as it is now, without saving. PCSX-Redux saves first and writes a disc image.</div>`,
  buttons: [['OK', () => { const t = $('[name=t]:checked'); if (t) launch(t.value, $('#fromCam').checked); }], ['Cancel']]});
}
/** A start tile near the middle of the picture, a little above some floor. */
function cameraSpawn() {
  const h = ED.doc.header, x = clamp(Math.floor((ED.cam.x + SCREEN_W / 2) / TILE), 0, h.width - 1);
  let y = clamp(Math.floor((ED.cam.y + SCREEN_H / 2) / TILE), 0, h.height - 1);
  while (y > 0 && isSolid(getColl(x, y))) y--;
  let f = y; while (f < h.height && !isFloor(getColl(x, f))) f++;
  if (f < h.height) while (y < f - 5) y++;
  return {spawn_x: x, spawn_y: y};
}
async function launch(target, fromCam) {
  if (target === 'emulator') { if (isDirty() && !await save()) return; }
  note('Starting…');
  const at = {level: ED.levelId, stage: ED.stage};
  const r = target === 'port' ? await api('/api/run', {...at, edit: buildEdit(fromCam ? cameraSpawn() : null)}) : await api('/api/playtest', {...at, target});
  if (!r.ok) ask(r.error + (r.log ? '\n\n' + r.log.join('\n') : '')); else note(target === 'port' ? 'The PC port is running this stage.' : 'Started: ' + r.command);
}

/** Exposure sheet: a sprite's drawings, how long each is held, on green. */
async function exposureSheet() {
  const list = await api(`/api/sprites?${stageQuery()}`);
  if (!Array.isArray(list)) { ask(list.error || 'No sprites.'); return; }
  list.sort((a, b) => (b.name ? 1 : 0) - (a.name ? 1 : 0) || a.name.localeCompare(b.name));
  const X = {sheet: null, a: 0, f: 0, playing: true, left: 0, imgs: new Map(), last: 0};
  const win = openWin('sheet', {title: 'Exposure Sheet', w: 810, h: 470, html: `<div class="cols" style="height:100%">
    <select id="xl" size="10" style="width:210px;height:100%">${list.map(s => `<option value="${s.id}">${esc(s.name || s.id)}</option>`).join('')}</select>
    <div style="display:flex;flex-direction:column;width:256px;flex:none"><canvas id="xc" width="256" height="224" class="black" style="background:#00b140"></canvas>
      <div class="btns" style="flex:none"><button id="xb">|◄</button><button id="xp">►❚❚</button><button id="xn">►|</button></div>
      <div class="fr"><label><input type="checkbox" id="xo"> Previous drawing underneath</label></div>
      <div class="fr"><label>Ticks per second</label><select id="xr"><option>25<option>50</select></div>
      <div class="hint">Playback speed is a guess; the hold counts come from the game data. This window only views sprites.</div></div>
    <div style="display:flex;flex-direction:column;flex:1;min-width:0"><div class="fr" style="margin-top:0"><label>Sequence</label><select id="xa"></select></div><div class="sunk" style="flex:1"><table class="lv" id="xt"></table></div></div></div>`,
  onclose: () => { X.dead = true; }});
  const frames = () => X.sheet && X.sheet.anims[X.a] ? X.sheet.anims[X.a].frames : [];
  const img = f => {
    const key = `${X.sheet.id}:${X.a}:${f}`;
    if (!X.imgs.has(key)) { const im = new Image(); im.onload = show; im.src = `/api/sprite.png?${stageQuery()}&id=${X.sheet.id}&anim=${X.a}&frame=${f}`; X.imgs.set(key, im); }
    return X.imgs.get(key);
  };
  function show() {
    if (X.dead) return;
    const F = frames(), g = $('#xc').getContext('2d');
    g.setTransform(1, 0, 0, 1, 0, 0); g.clearRect(0, 0, 256, 224);
    if (!F.length) return;
    const x0 = Math.min(...F.map(f => f.ox)), y0 = Math.min(...F.map(f => f.oy)), x1 = Math.max(...F.map(f => f.ox + f.w)), y1 = Math.max(...F.map(f => f.oy + f.h));
    const z = Math.min(3, 250 / Math.max(1, x1 - x0), 218 / Math.max(1, y1 - y0));
    g.imageSmoothingEnabled = false;
    const put = (i, al) => { const im = img(i); if (im.complete && im.naturalWidth) { g.globalAlpha = al; g.drawImage(im, 128 + (F[i].ox - (x0 + x1) / 2) * z, 112 + (F[i].oy - (y0 + y1) / 2) * z, F[i].w * z, F[i].h * z); } };
    if ($('#xo').checked && F.length > 1) put(mod(X.f - 1, F.length), .4);
    put(X.f, 1); g.globalAlpha = 1;
    $$('tr[data-f]', win.body).forEach(r => r.classList.toggle('on', +r.dataset.f === X.f));
  }
  function table() {
    const F = frames(); X.f = 0; X.left = F.length ? F[0].hold : 0;
    $('#xt').innerHTML = '<tr><th>Drawing<th>Hold<th>Size<th>Moves<th>Event</tr>' + F.map((f, i) => `<tr data-f="${i}"><td>${i + 1}<td>${f.hold}<td>${f.w}×${f.h}<td>${f.dx}, ${f.dy}<td>${f.event ? '0x' + f.event.toString(16) : ''}</tr>`).join('');
    F.forEach((_, i) => { if (i < 64) img(i); }); show();
  }
  async function pick(id) {
    const s = await api(`/api/sheet?${stageQuery()}&id=${id}`);
    if (X.dead || $('#xl').value !== id) return;
    if (!s.anims) { note(s.error); return; }
    X.sheet = s; X.a = 0;
    $('#xa').innerHTML = s.anims.map((a, i) => `<option value="${i}">${i + 1} (${a.frames.length} drawings)</option>`).join('');
    table();
  }
  const step = n => { X.playing = false; const F = frames(); if (F.length) { X.f = mod(X.f + n, F.length); show(); } };
  $('#xl').onchange = ev => pick(ev.target.value); $('#xa').onchange = ev => { X.a = +ev.target.value; table(); };
  $('#xb').onclick = () => step(-1); $('#xn').onclick = () => step(1); $('#xp').onclick = () => { X.playing = !X.playing; };
  $('#xo').onchange = show; $('#xt').onclick = ev => { const r = ev.target.closest('[data-f]'); if (r) { X.playing = false; X.f = +r.dataset.f; show(); } };
  const tick = t => {
    if (X.dead) return;
    const ms = 1000 / +$('#xr').value, F = frames();
    if (t - X.last >= ms) {
      X.last = t - X.last > 4 * ms ? t : X.last + ms;
      if (X.playing && F.length > 1 && --X.left <= 0) { X.f = (X.f + 1) % F.length; X.left = F[X.f].hold; show(); }
    }
    requestAnimationFrame(tick);
  };
  requestAnimationFrame(tick);
  if (list.length) { $('#xl').value = list[0].id; pick(list[0].id); }
}

// --------------------------------------------------------------------------
// Commands
// --------------------------------------------------------------------------
const noSel = () => !ED.doc || !selectedEntities().length;
const noDoc = () => !ED.doc;
const toggle = k => ({act: () => { UI[k] = !UI[k]; syncToolbar(); }, on: () => UI[k]});
const COMMANDS = {
  open: {label: 'Open Stage…', key: 'Ctrl+O', act: openStage, off: () => !ED.index},
  save: {label: 'Save', key: 'Ctrl+S', act: save, off: () => noDoc() || !isDirty()},
  revert: {label: 'Revert to Original…', act: async () => {
    if (await ask('Throw away every change ever made to this stage and restore the original?', ['Restore', 'Cancel']) !== 'Restore') return;
    const r = await api('/api/revert', {level: ED.levelId, stage: ED.stage});
    if (!r.ok) ask(r.error); else { await load(ED.levelId, ED.stage); refreshIndex(); }
  }, off: noDoc},
  iso: {label: 'Export Disc Image…', act: async () => { if (isDirty() && !await save()) return; note('Writing the disc image…'); const r = await api('/api/export-iso', {}); ask(r.ok ? `Disc image written to\n${r.path}` : r.error); }, off: () => noDoc() || !ED.index.can_iso},
  run: {label: 'Run Map…', key: 'F9', act: runMap, off: noDoc},
  undo: {label: () => 'Undo' + (ED.undo.length ? ' ' + ED.undo.at(-1).label : ''), key: 'Ctrl+Z', act: () => after(undo()), off: () => !ED.undo.length},
  redo: {label: () => 'Redo' + (ED.redo.length ? ' ' + ED.redo.at(-1).label : ''), key: 'Ctrl+Y', act: () => after(redo()), off: () => !ED.redo.length},
  cut: {label: 'Cut', key: 'Ctrl+X', act: () => { run('copy'); run('delete'); }, off: noSel},
  copy: {label: 'Copy', key: 'Ctrl+C', act: () => { UI.clip = selectedEntities().map(strip); UI.clipFrom = ED.levelId + ED.stage; note(`${UI.clip.length} copied.`); }, off: noSel},
  paste: {label: 'Paste', key: 'Ctrl+V', act: paste, off: () => noDoc() || !UI.clip.length || !ED.doc.has_entities},
  delete: {label: 'Delete', key: 'Del', act: () => { begin('Delete objects'); ED.doc.entities = ED.doc.entities.filter(e => !ED.sel.has(e._id)); touched(); commit(); ED.sel.clear(); selectionChanged(); }, off: noSel},
  all: {label: 'Select All Objects', key: 'Ctrl+A', act: () => { ED.sel = new Set(ED.doc.entities.map(e => e._id)); selectionChanged(); }, off: noDoc},
  props: {label: 'Object Properties…', key: 'Alt+Enter', act: showProps, off: noDoc},
  problems: {label: 'Check for Problems…', key: 'Alt+P', act: problems, off: noDoc},
  report: {label: 'Object Report…', act: report, off: noDoc},
  mapProps: {label: 'Map Properties…', act: mapProps, off: noDoc},
  layerProps: {label: 'Layer Properties…', act: layerProps, off: noDoc},
  goto: {label: 'Go to Position…', key: 'Ctrl+G', act: () => { const w = openWin('goto', {title: 'Go to Position', modal: true, html: `<div class="grid4"><label>Tile X</label>${num('x', Math.floor(ED.cam.x / TILE), 0, 65535)}<label>Y</label>${num('y', Math.floor(ED.cam.y / TILE), 0, 65535)}</div>`, buttons: [['OK', () => { const f = readFields(w.body); if (!f) return false; goTo(f.x * TILE + 8, f.y * TILE + 8); }], ['Cancel']]}); $('[data-k=x]', w.body).select(); }, off: noDoc},
  snap: {label: 'Snap to Grid', key: 'Shift+W', ...toggle('snap')},
  grid: {label: 'Show Grid', key: 'Shift+R', ...toggle('showGrid')},
  gridDown: {label: 'Smaller Grid', key: '[', act: () => { UI.grid = Math.max(1, UI.grid / 2); redraw(); }},
  gridUp: {label: 'Bigger Grid', key: ']', act: () => { UI.grid = Math.min(64, UI.grid * 2); redraw(); }},
  coll: {label: 'Collision', ...toggle('showColl')},
  ents: {label: 'Objects', ...toggle('showEnts')},
  boxes: {label: 'All Trigger Boxes', ...toggle('showBoxes')},
  clip: {label: 'Backgrounds Only in Camera', ...toggle('clipParallax')},
  animate: {label: 'Play Drifting Layers', key: 'P', ...toggle('animate')},
  solo: {label: 'Show Only Active Layer', act: () => { ED.hidden = new Set(ED.doc.layers.map(l => l.index).filter(i => i !== ED.active)); layerList(); redraw(); }, off: noDoc},
  showAll: {label: 'Show All Layers', act: () => { ED.hidden.clear(); layerList(); redraw(); }, off: noDoc},
  zoomIn: {label: 'Zoom In', key: '+', act: () => zoomTo(UI.view.zoom * 1.25), off: noDoc},
  zoomOut: {label: 'Zoom Out', key: '-', act: () => zoomTo(UI.view.zoom * .8), off: noDoc},
  fit: {label: 'Fit Whole Map', key: 'Home', act: () => { const h = ED.doc.header, W = h.width * TILE, H = h.height * TILE; UI.view.zoom = clamp(Math.min(map.width / W, map.height / H) * .96, .05, 4); centreOn(W / 2, H / 2); }, off: noDoc},
  centre: {label: 'Centre on Selection', key: 'Ctrl+E', act: () => { const e = selectedEntities()[0], h = ED.doc.header; e ? goTo(e.x, e.y) : goTo(h.spawn_x * TILE, h.spawn_y * TILE); }, off: noDoc},
  tiles: {label: 'Tile Browser…', key: 'T', act: tileBrowser, off: noDoc},
  sheet: {label: 'Exposure Sheet…', key: 'X', act: exposureSheet, off: noDoc},
  about: {label: 'About ClayHammer', act: () => ask('ClayHammer\nA level editor for Skullmonkeys, in the manner of a 1997 one.\n\nIt works on a copy of GAME.BLB; the original is never written.\nThe multiplane view and exposure sheet are modelled on how The Neverhood described its own process in Animation World Magazine, December 1997. This is not their tool.')},
};
for (const c of Object.values(COMMANDS)) if (!c.off) c.off = () => false;
function run(name) { const c = COMMANDS[name]; if (!c.off()) c.act(); }
function after(label) {
  dropChunks('c'); layerList(); toolPanel(); selectionChanged();
  if (label) note(label);
}
function paste() {
  const xs = UI.clip.map(e => e.x), ys = UI.clip.map(e => e.y);
  const at = UI.hover || {x: ED.cam.x + SCREEN_W / 2, y: ED.cam.y + SCREEN_H / 2};
  const dx = snapV(at.x - (Math.min(...xs) + Math.max(...xs)) / 2), dy = snapV(at.y - (Math.min(...ys) + Math.max(...ys)) / 2);
  begin('Paste');
  const made = UI.clip.map(e => ({...e, _id: nextId++}));
  made.forEach(e => { moveEntity(e, dx, dy); if (UI.clipFrom !== ED.levelId + ED.stage) ED.foreign.add(e._id); });
  ED.doc.entities.push(...made); touched(); commit();
  ED.sel = new Set(made.map(e => e._id)); setTool('select'); selectionChanged();
  if (made.some(e => !kindOf(e))) note('Some of these objects are not used in this world. See Map > Check for Problems.');
}

const M = (...names) => names.map(n => n && COMMANDS[n]);
buildMenubar([
  ['File', M('open', 'save', 'revert', null, 'iso', 'run')],
  ['Edit', M('undo', 'redo', null, 'cut', 'copy', 'paste', 'delete', null, 'all', 'props')],
  ['Map', M('snap', 'grid', 'gridDown', 'gridUp', null, 'report', 'problems', 'goto', null, 'layerProps', 'mapProps')],
  ['View', M('coll', 'ents', 'boxes', 'clip', 'animate', null, 'solo', 'showAll', null, 'zoomIn', 'zoomOut', 'fit', 'centre')],
  ['Tools', [...Object.entries(TOOLS).map(([t, d]) => ({label: d[0], key: d[1], act: () => setTool(t), on: () => UI.tool === t})), null, COMMANDS.tiles, COMMANDS.sheet]],
  ['Help', [{label: 'Keys and Mouse', act: () => ask(Object.values(TOOLS).map(t => `${t[1]}  ${t[0]}. ${t[2]}`).join('\n') + '\n\nWheel zooms. Middle button or Space-drag pans.\nArrows move the selection by the grid, or the camera if nothing is selected.\nIn the camera view, drag to move the picture.')}, COMMANDS.about]],
]);
const BAR = [['open', 'open'], ['save', 'save'], null, ['undo', 'undo'], ['redo', 'redo'], null, ['grid', 'grid'], ['snap', 'snap'], ['coll', 'coll'], ['ents', 'ents'], ['animate', 'play'], null, ['problems', 'check'], ['sheet', 'sheet'], ['run', 'run']];
$('#toolbar').innerHTML = BAR.map(b => { if (!b) return '<div class="tsep"></div>'; const c = COMMANDS[b[0]], l = typeof c.label === 'function' ? b[0][0].toUpperCase() + b[0].slice(1) : c.label; return `<button class="ib" data-act="${b[0]}" data-off title="${l}${c.key ? ` (${c.key})` : ''}">${icon(b[1])}</button>`; }).join('');
$('#tools').innerHTML = Object.entries(TOOLS).map(([t, d]) => `<button class="ib" data-tool="${t}" title="${d[0]} (${d[1]})">${icon(t)}</button>`).join('');
$('#tools').onclick = ev => { const b = ev.target.closest('[data-tool]'); if (b) setTool(b.dataset.tool); };
document.addEventListener('click', ev => { const b = ev.target.closest('[data-act]'); if (b) run(b.dataset.act); });
function syncToolbar() {
  $$('#toolbar [data-act]').forEach(b => { const c = COMMANDS[b.dataset.act]; if (c.on) b.classList.toggle('on', !!c.on()); });
  if (UI.animate && !syncToolbar.live) { syncToolbar.live = true; requestAnimationFrame(animate); }
  redraw();
}
let lastTick = 0;
function animate(t) {
  if (!UI.animate) { syncToolbar.live = false; return; }
  if (t - lastTick >= 20) { UI.frame++; lastTick = t; redraw(); }
  requestAnimationFrame(animate);
}

addEventListener('keydown', ev => {
  if (/^(INPUT|SELECT|TEXTAREA)$/.test(ev.target.tagName) || [...openWins.values()].some(w => w.modal)) return;
  const k = ev.key.toLowerCase(), ctrl = ev.ctrlKey || ev.metaKey;
  let name = null;
  if (ctrl) name = k === 'z' && ev.shiftKey ? 'redo' : {o: 'open', s: 'save', z: 'undo', y: 'redo', x: 'cut', c: 'copy', v: 'paste', a: 'all', g: 'goto', e: 'centre'}[k];
  else if (ev.altKey) name = {p: 'problems', enter: 'props'}[k];
  else if (ev.shiftKey && (k === 'w' || k === 'r')) name = k === 'w' ? 'snap' : 'grid';
  else name = {'f9': 'run', 'delete': 'delete', 'backspace': 'delete', '[': 'gridDown', ']': 'gridUp', '+': 'zoomIn', '=': 'zoomIn', '-': 'zoomOut', home: 'fit', t: 'tiles', x: 'sheet', p: 'animate'}[k];
  if (name) { ev.preventDefault(); if (!UI.drag) run(name); return; }
  if (ctrl || ev.altKey || !ED.doc) return;
  if (k === ' ') { ev.preventDefault(); spaceDown = true; return; }
  if (k === 'escape') { closeMenu(); if (!UI.drag) { ED.sel.clear(); selectionChanged(); } return; }
  const tool = Object.keys(TOOLS).find(t => TOOLS[t][1].toLowerCase() === k);
  if (tool && !UI.drag) { setTool(tool); return; }
  const dir = {arrowleft: [-1, 0], arrowright: [1, 0], arrowup: [0, -1], arrowdown: [0, 1]}[k];
  if (dir && !UI.drag) {
    ev.preventDefault();
    if (ED.sel.size && document.activeElement !== camCv) {
      const n = ED.sel.has('spawn') ? Math.max(TILE, UI.grid) : UI.snap ? UI.grid : 1;
      begin('Nudge'); moveSelection(dir[0] * n, dir[1] * n); commit(); selectionChanged();
    } else { const n = ev.shiftKey ? 64 : 16; setCam(ED.cam.x + dir[0] * n, ED.cam.y + dir[1] * n); redraw(); }
  }
});
addEventListener('keyup', ev => { if (ev.key === ' ') spaceDown = false; });
addEventListener('blur', () => { spaceDown = false; });
addEventListener('beforeunload', ev => { if (ED.doc && isDirty()) ev.preventDefault(); });
$('#splitV').onpointerdown = ev => { const l = $('#leftViews'), w = l.offsetWidth; dragLoop(ev, m => { l.style.width = clamp(w + m.clientX - ev.clientX, 80, $('#views').offsetWidth - 80) + 'px'; redraw(); }); };
$('#splitH').onpointerdown = ev => { const c = $('#paneCam'), h = c.offsetHeight; dragLoop(ev, m => { c.style.height = clamp(h + m.clientY - ev.clientY, 40, $('#views').offsetHeight - 50) + 'px'; redraw(); }); };
new ResizeObserver(redraw).observe($('#views'));

(async function start() {
  setTool('select'); syncToolbar();
  const [ix, sl] = await Promise.all([api('/api/index'), api('/api/slopes')]);
  if (!ix.levels) { ask(ix.error || 'The editor server did not answer.'); return; }
  ED.index = ix; ED.slopes = sl.slopes ? b64d(sl.slopes) : null;
  let [id, s] = ['PHRO', 0];
  try { const last = localStorage.getItem('clayhammer.last'); if (last) { [id, s] = last.split(':'); s = +s; } } catch (e) { /* private mode */ }
  const lv = ix.levels.find(l => l.id === id && s < l.stages.length);
  load(lv ? id : ix.levels[0].id, lv ? s : 0);
})();
