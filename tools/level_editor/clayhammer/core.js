"use strict";
/* ClayHammer core: document model, undo, tile rasteriser. No UI in here.
 *
 * Rendering rules are transcribed from the game (see docs/systems and
 * port/decomp/layer, port/decomp/anim/parallax_ticks.c):
 *   - the picture is 320x256 (PAL); one tile is 16x16
 *   - a layer is shifted by camera * scroll factor (16.16), plus an
 *     auto-scroll of speed/8 pixels per frame when that axis wraps
 *   - texel colour is texel * tint / 128, clamped
 *   - texels with alpha 254 in the atlas blend with the layer's PSX mode:
 *     0 = average, 1 = add, 2 = subtract, 3 = the layer is not drawn
 */
const TILE = 16, SCREEN_W = 320, SCREEN_H = 256;
const ATLAS_COLS = 32, CHUNK = 16, CHUNK_PX = CHUNK * TILE, CHUNK_CAP = 600;
const ENTITY_Z = 1000;       // most entity init functions use 959..1001
const ENTITY_BYTES = 24;
const PLATFORM = 0x5B;       // see COLL_NAMES: inferred from use, not decompiled

const ED = {
  index: null, levelId: null, stage: 0, doc: null, base: null,
  kinds: [], kindMap: new Map(), slopes: null,
  atlas: null,               // {px: Uint32Array, w, count}
  sprites: new Map(),        // id -> {img, px, w, h}
  hidden: new Set(),         // layer indices switched off (view state only)
  active: 0,
  cam: {x: 0, y: 0},
  foreign: new Set(),        // entities pasted in from another stage
  sel: new Set(),            // entity _id numbers, and 'spawn'
  undo: [], redo: [], txn: null, rev: 0, savedRev: 0,
};
let nextId = 1, nextRev = 1;

const clamp = (v, lo, hi) => Math.min(hi, Math.max(lo, v));
const mod = (a, n) => ((a % n) + n) % n;
const hex2 = v => v.toString(16).toUpperCase().padStart(2, '0');
const s16 = v => (v << 16) >> 16;
const align4 = n => (n + 3) & ~3;
const esc = s => String(s == null ? '' : s).replace(/[&<>"]/g,
  c => ({'&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;'}[c]));
const b64d = s => Uint8Array.from(atob(s), c => c.charCodeAt(0));
function b64e(u8) {
  let s = '';
  for (let i = 0; i < u8.length; i += 0x8000)
    s += String.fromCharCode.apply(null, u8.subarray(i, i + 0x8000));
  return btoa(s);
}

async function api(path, body) {
  const opt = body === undefined ? {} : {
    method: 'POST', headers: {'Content-Type': 'application/json'},
    body: JSON.stringify(body)};
  let json;
  try {
    const res = await fetch(path, opt);
    json = await res.json();
  } catch (e) { return {ok: false, error: 'The editor server did not answer (' + e.message + ').'}; }
  return json;
}
const stageQuery = () => `level=${encodeURIComponent(ED.levelId)}&stage=${ED.stage}`;

// --------------------------------------------------------------------------
// Loading
// --------------------------------------------------------------------------
function adopt(json) {
  ED.doc = {
    level: json.level, stage: json.stage, room: json.room, tileset: json.tileset,
    has_entities: json.has_entities, modified: json.modified,
    header: {...json.header},
    layers: json.layers.map(l => ({...l, tiles: new Uint16Array(b64d(l.tiles).buffer)})),
    collision: json.collision ? {...json.collision, data: b64d(json.collision.data)} : null,
    entities: json.entities.map(e => ({...e, _id: nextId++})),
  };
  ED.base = refs();
  ED.kinds = json.kinds || [];
  ED.kindMap = new Map(ED.kinds.map(k => [k.type + ':' + k.layer, k]));
  ED.undo = []; ED.redo = []; ED.txn = null;
  ED.rev = ED.savedRev = nextRev++;
  ED.sel.clear(); ED.hidden.clear(); ED.sprites.clear(); dropChunks();
  // Work on the playfield: the busiest layer that moves 1:1 with the camera.
  const play = ED.doc.layers.filter(l => l.scroll_x === 65536 && l.scroll_y === 65536);
  const pick = (play.length ? play : ED.doc.layers).slice()
    .sort((a, b) => b.tile_count - a.tile_count)[0];
  ED.active = pick ? pick.index : 0;
  const h = ED.doc.header;
  setCam(h.spawn_x * TILE - SCREEN_W / 2, h.spawn_y * TILE - SCREEN_H / 2);
}

function loadPixels(url) {
  return new Promise(resolve => {
    const img = new Image();
    img.onload = () => {
      const c = document.createElement('canvas');
      c.width = img.width; c.height = img.height;
      const g = c.getContext('2d', {willReadFrequently: true});
      g.drawImage(img, 0, 0);
      const d = g.getImageData(0, 0, c.width, c.height);
      resolve({img: c, w: c.width, h: c.height, px: new Uint32Array(d.data.buffer)});
    };
    img.onerror = () => resolve(null);
    img.src = url;
  });
}
async function loadAtlas() {
  const a = await loadPixels(`/api/atlas.png?${stageQuery()}`);
  ED.atlas = a && {...a, count: ED.doc.tileset.count};
}
async function loadSprites(done) {
  const ids = [...new Set(ED.kinds.filter(k => k.sprite).map(k => k.sprite.id))];
  const doc = ED.doc;
  await Promise.all(ids.map(async id => {
    const p = await loadPixels(`/api/sprite.png?${stageQuery()}&id=${id}`);
    if (p && ED.doc === doc) ED.sprites.set(id, p);
  }));
  if (ED.doc === doc) done();
}

// --------------------------------------------------------------------------
// Undo: snapshots share every array that did not change
// --------------------------------------------------------------------------
function refs() {
  const d = ED.doc;
  return {layers: d.layers, collision: d.collision, entities: d.entities,
          header: d.header, rev: ED.rev};
}
function begin(label) {
  if (ED.txn) commit();
  const d = ED.doc;
  ED.txn = {label, before: refs(), changed: false};
  d.layers = d.layers.map(l => ({...l, tints: l.tints.map(t => t.slice()), _own: false}));
  if (d.collision) d.collision = {...d.collision, _own: false};
  d.entities = d.entities.map(e => ({...e}));
  d.header = {...d.header, bg: d.header.bg.slice(), bg2: d.header.bg2.slice()};
}
function commit() {
  const t = ED.txn;
  if (!t) return false;
  ED.txn = null;
  if (!t.changed) { Object.assign(ED.doc, pickRefs(t.before)); return false; }
  ED.undo.push({label: t.label, state: t.before});
  if (ED.undo.length > 100) ED.undo.shift();
  ED.redo = [];
  ED.rev = nextRev++;
  return true;
}
const pickRefs = s => ({layers: s.layers, collision: s.collision,
                        entities: s.entities, header: s.header});
const touched = () => { ED.txn.changed = true; };
function travel(from, to) {
  if (ED.txn) commit();
  const step = from.pop();
  if (!step) return null;
  const now = refs();
  to.push({label: step.label, state: now});
  Object.assign(ED.doc, pickRefs(step.state));
  ED.rev = step.state.rev;
  now.layers.forEach((l, i) => {
    const n = step.state.layers[i];
    if (l.tiles !== n.tiles || l.w !== n.w || l.blend !== n.blend ||
        JSON.stringify(l.tints) !== JSON.stringify(n.tints)) dropChunks(i);
  });
  dropChunks('c');
  const live = new Set(ED.doc.entities.map(e => e._id));
  for (const id of [...ED.sel]) if (id !== 'spawn' && !live.has(id)) ED.sel.delete(id);
  return step.label;
}
const undo = () => travel(ED.undo, ED.redo);
const redo = () => travel(ED.redo, ED.undo);
const isDirty = () => ED.rev !== ED.savedRev;
function markSaved(room, modified) {
  ED.savedRev = ED.rev; ED.base = refs();
  ED.doc.room = room; ED.doc.modified = modified;
}

// --------------------------------------------------------------------------
// Edits (call between begin() and commit())
// --------------------------------------------------------------------------
const layerAt = i => ED.doc.layers[i];
const activeLayer = () => ED.doc && ED.doc.layers[ED.active];

function setTile(l, cx, cy, value) {
  if (cx < 0 || cy < 0 || cx >= l.w || cy >= l.h) return false;
  const i = cy * l.w + cx;
  if (l.tiles[i] === value) return false;
  if (!l._own) { l.tiles = l.tiles.slice(); l._own = true; }
  l.tiles[i] = value;
  chunks.delete(`${l.index}:${cx >> 4}:${cy >> 4}`);
  touched();
  return true;
}
/** Collision is addressed in level tiles, not in its own cropped rectangle. */
function getColl(tx, ty) {
  const c = ED.doc.collision;
  if (!c) return 0;
  const x = tx - c.x, y = ty - c.y;
  return x < 0 || y < 0 || x >= c.w || y >= c.h ? 0 : c.data[y * c.w + x];
}
function setColl(tx, ty, value) {
  const c = ED.doc.collision;
  if (!c) return false;
  const x = tx - c.x, y = ty - c.y;
  if (x < 0 || y < 0 || x >= c.w || y >= c.h) return false;
  const i = y * c.w + x;
  if (c.data[i] === value) return false;
  if (!c._own) { c.data = c.data.slice(); c._own = true; }
  c.data[i] = value;
  chunks.delete(`c:${x >> 4}:${y >> 4}`);
  touched();
  return true;
}
/** Resize a grid, keeping its top-left corner; new cells are 0. */
function resizeGrid(old, ow, oh, nw, nh) {
  const out = new old.constructor(nw * nh);
  for (let y = 0; y < Math.min(oh, nh); y++)
    out.set(old.subarray(y * ow, y * ow + Math.min(ow, nw)), y * nw);
  return out;
}
function moveEntity(e, dx, dy) {
  // Clamp the step, not each field, so the trigger box keeps its shape.
  const xs = [e.x, e.x1, e.x2], ys = [e.y, e.y1, e.y2];
  dx = clamp(dx, -Math.min(...xs), 0xFFFF - Math.max(...xs));
  dy = clamp(dy, -Math.min(...ys), 0xFFFF - Math.max(...ys));
  if (!dx && !dy) return;
  e.x += dx; e.x1 += dx; e.x2 += dx;
  e.y += dy; e.y1 += dy; e.y2 += dy;
  touched();
}
function newEntity(kind, x, y) {
  const {_id, ...t} = kind.template;
  const e = {...t, _id: nextId++};
  moveEntity(e, x - e.x, y - e.y);
  ED.doc.entities.push(e);
  touched();
  return e;
}
const entityById = id => ED.doc.entities.find(e => e._id === id);
const selectedEntities = () => ED.doc ? ED.doc.entities.filter(e => ED.sel.has(e._id)) : [];
const kindOf = e => ED.kindMap.get(e.type + ':' + e.layer);
const kindName = (k, e) => (k && k.name) || (k && k.fn) || `Type ${(k || e).type}`;

// --------------------------------------------------------------------------
// Saving
// --------------------------------------------------------------------------
const LAYER_KEYS = ['x', 'y', 'w', 'h', 'priority', 'span_w', 'span_h', 'scroll_x',
  'scroll_y', 'auto_speed_x', 'auto_speed_y', 'reverse_x', 'reverse_y',
  'wrap_x', 'wrap_y', 'blend', 'skip'];
const HEADER_KEYS = ['spawn_x', 'spawn_y', 'bg', 'bg2'];
const strip = e => { const {_id, ...r} = e; return r; };

function buildEdit(spawn) {
  const d = ED.doc, b = ED.base, edit = {};
  const layers = [];
  d.layers.forEach((l, i) => {
    const o = b.layers[i], item = {index: i};
    if (l.tiles !== o.tiles) item.tiles = b64e(new Uint8Array(l.tiles.buffer, l.tiles.byteOffset, l.tiles.byteLength));
    for (const k of LAYER_KEYS) if (l[k] !== o[k]) item[k] = l[k];
    if (JSON.stringify(l.tints) !== JSON.stringify(o.tints)) item.tints = l.tints;
    if (Object.keys(item).length > 1) layers.push(item);
  });
  if (layers.length) edit.layers = layers;
  if (d.collision && d.collision !== b.collision) {
    const {x, y, w, h, data} = d.collision;
    edit.collision = {x, y, w, h, data: b64e(data)};
  }
  const ents = d.entities.map(strip);
  if (JSON.stringify(ents) !== JSON.stringify(b.entities.map(strip))) edit.entities = ents;
  const hdr = {};
  const h = spawn ? {...d.header, ...spawn} : d.header;
  for (const k of HEADER_KEYS)
    if (JSON.stringify(h[k]) !== JSON.stringify(b.header[k])) hdr[k] = h[k];
  if (Object.keys(hdr).length) edit.header = hdr;
  return edit;
}

/** Bytes this stage's map segment will need, against the sectors it owns. */
function budget() {
  const size = s => s.layers.reduce((n, l) => n + align4(l.w * l.h * 2), 0) +
    (s.collision ? align4(8 + s.collision.w * s.collision.h) : 0) +
    s.entities.length * ENTITY_BYTES;
  const room = ED.doc.room;
  return {used: room.map_used + size(refs()) - size(ED.base), cap: room.map_capacity};
}

// --------------------------------------------------------------------------
// Rasteriser
// --------------------------------------------------------------------------
const chunks = new Map();     // "layer:cx:cy" -> {op, semi} | canvas for 'c'
function dropChunks(which) {
  if (which === undefined) { chunks.clear(); return; }
  for (const k of chunks.keys()) if (k.startsWith(which + ':')) chunks.delete(k);
}
function cached(key, make) {
  let hit = chunks.get(key);
  if (hit === undefined) hit = make(); else chunks.delete(key);
  chunks.set(key, hit);
  while (chunks.size > CHUNK_CAP) chunks.delete(chunks.keys().next().value);
  return hit;
}
function newCanvas(w, h) {
  const c = document.createElement('canvas');
  c.width = w; c.height = h;
  return c;
}

/** The sheet's texels are little-endian RGBA words: 0xAABBGGRR. */
function tintWord(p, t) {
  if (t[0] === 128 && t[1] === 128 && t[2] === 128) return p;
  const r = Math.min(255, ((p & 255) * t[0]) >> 7);
  const g = Math.min(255, (((p >>> 8) & 255) * t[1]) >> 7);
  const b = Math.min(255, (((p >>> 16) & 255) * t[2]) >> 7);
  return ((p & 0xFF000000) | (b << 16) | (g << 8) | r) >>> 0;
}

function layerChunk(l, cx, cy) {
  return cached(`${l.index}:${cx}:${cy}`, () => {
    const A = ED.atlas;
    const op = new ImageData(CHUNK_PX, CHUNK_PX), se = new ImageData(CHUNK_PX, CHUNK_PX);
    const O = new Uint32Array(op.data.buffer), S = new Uint32Array(se.data.buffer);
    let anyO = false, anyS = false;
    // Mode 0 is an average, so half alpha; 1 and 2 are applied when composited.
    const semiAlpha = l.blend === 0 ? 0x80000000 : 0xFF000000;
    for (let ty = 0; ty < CHUNK && cy * CHUNK + ty < l.h; ty++) {
      for (let tx = 0; tx < CHUNK && cx * CHUNK + tx < l.w; tx++) {
        const cell = l.tiles[(cy * CHUNK + ty) * l.w + cx * CHUNK + tx];
        const t = cell & 0xFFF;
        if (!t || t > A.count) continue;
        const tint = l.tints[cell >> 12];
        const sx = (t % ATLAS_COLS) * TILE, sy = Math.floor(t / ATLAS_COLS) * TILE;
        for (let y = 0; y < TILE; y++) {
          let s = (sy + y) * A.w + sx, d = (ty * TILE + y) * CHUNK_PX + tx * TILE;
          for (let x = 0; x < TILE; x++, s++, d++) {
            const p = A.px[s], a = p >>> 24;
            if (!a) continue;
            const c = tintWord(p, tint);
            if (a === 254) { S[d] = ((c & 0xFFFFFF) | semiAlpha) >>> 0; anyS = true; }
            else { O[d] = (c | 0xFF000000) >>> 0; anyO = true; }
          }
        }
      }
    }
    const bake = (any, img) => {
      if (!any) return null;
      const c = newCanvas(CHUNK_PX, CHUNK_PX);
      c.getContext('2d').putImageData(img, 0, 0);
      return c;
    };
    return {op: bake(anyO, op), semi: bake(anyS, se)};
  });
}

const drawOrder = () => ED.doc.layers.slice()
  .sort((a, b) => a.priority - b.priority || a.index - b.index);
const isDrawn = l => l.blend !== 3 && !l.skip;

/** Pixels the layer is shifted left/up by for the current camera. */
function layerScroll(l, frame) {
  const axis = (cam, scale, rev, span, screenTiles, wrap, speed) => {
    let off = Math.floor(cam * scale / 65536);
    if (rev) off = (span - screenTiles) * TILE - off;
    const v = s16(speed);
    if (frame && wrap && v && span) off += mod(-v * frame, span * 128) >> 3;
    return off;
  };
  return {
    x: axis(ED.cam.x, l.scroll_x, l.reverse_x, l.span_w, 20, l.wrap_x, l.auto_speed_x),
    y: axis(ED.cam.y, l.scroll_y, l.reverse_y, l.span_h, 15, l.wrap_y, l.auto_speed_y),
  };
}
/** World offset at which a layer lines up with the camera's picture. */
function layerShift(l) {
  const s = layerScroll(l, 0);
  return {x: ED.cam.x - s.x, y: ED.cam.y - s.y};
}
const isPlayfield = l => l.scroll_x === 65536 && l.scroll_y === 65536 &&
                         !l.reverse_x && !l.reverse_y;

function setCam(x, y) {
  const h = ED.doc.header;
  ED.cam.x = Math.round(clamp(x, 0, Math.max(0, h.width * TILE - SCREEN_W)));
  ED.cam.y = Math.round(clamp(y, 0, Math.max(0, h.height * TILE - SCREEN_H)));
}

/** Draw exactly what the PlayStation would show, into a 320x256 buffer. */
function renderCamera(fb, frame, showEnts) {
  const out = new Uint32Array(fb.data.buffer);
  const [r, g, b] = ED.doc.header.bg;
  out.fill((0xFF000000 | (b << 16) | (g << 8) | r) >>> 0);
  let pendingEnts = showEnts;
  for (const l of drawOrder()) {
    if (pendingEnts && l.priority > ENTITY_Z) { cameraEntities(out); pendingEnts = false; }
    if (isDrawn(l) && !ED.hidden.has(l.index)) cameraLayer(out, l, frame);
  }
  if (pendingEnts) cameraEntities(out);
}
function cameraLayer(out, l, frame) {
  const A = ED.atlas, off = layerScroll(l, frame);
  const wx = l.wrap_x ? l.span_w : 0, wy = l.wrap_y ? l.span_h : 0;
  const c0 = Math.floor(off.x / TILE), r0 = Math.floor(off.y / TILE);
  for (let r = r0; r * TILE - off.y < SCREEN_H; r++) {
    const ty = (wy ? mod(r, wy) : r) - l.y;
    if (ty < 0 || ty >= l.h) continue;
    for (let c = c0; c * TILE - off.x < SCREEN_W; c++) {
      const tx = (wx ? mod(c, wx) : c) - l.x;
      if (tx < 0 || tx >= l.w) continue;
      const cell = l.tiles[ty * l.w + tx], t = cell & 0xFFF;
      if (!t || t > A.count) continue;
      blit(out, A, (t % ATLAS_COLS) * TILE, Math.floor(t / ATLAS_COLS) * TILE,
           TILE, TILE, c * TILE - off.x, r * TILE - off.y, l.tints[cell >> 12], l.blend);
    }
  }
}
function blit(out, src, sx, sy, w, h, dx, dy, tint, mode) {
  const x0 = Math.max(0, -dx), x1 = Math.min(w, SCREEN_W - dx);
  const y0 = Math.max(0, -dy), y1 = Math.min(h, SCREEN_H - dy);
  for (let y = y0; y < y1; y++) {
    let s = (sy + y) * src.w + sx + x0, d = (dy + y) * SCREEN_W + dx + x0;
    for (let x = x0; x < x1; x++, s++, d++) {
      const p = src.px[s], a = p >>> 24;
      if (!a) continue;
      const f = tint ? tintWord(p, tint) : p;
      if (a !== 254) { out[d] = (f | 0xFF000000) >>> 0; continue; }
      const q = out[d];
      let v = 0xFF000000;
      for (let k = 0; k < 24; k += 8) {
        const B = (q >>> k) & 255, F = (f >>> k) & 255;
        const n = mode === 1 ? Math.min(255, B + F) : mode === 2 ? Math.max(0, B - F) : (B + F) >> 1;
        v |= n << k;
      }
      out[d] = v >>> 0;
    }
  }
}
function cameraEntities(out) {
  for (const e of ED.doc.entities) {
    const k = kindOf(e), s = k && k.sprite && ED.sprites.get(k.sprite.id);
    if (s) blit(out, s, 0, 0, s.w, s.h, e.x + k.sprite.ox - ED.cam.x,
                e.y + k.sprite.oy - ED.cam.y, null, 0);
  }
}

// --------------------------------------------------------------------------
// Collision shapes
// --------------------------------------------------------------------------
/* Hints only. 0x02-0x3B come from the slope table in the executable; the rest
 * from docs/systems/collision-complete.md, which is itself partly guesswork.
 * Unlisted values still show their number. */
const COLL_NAMES = {
  0x00: 'Empty', 0x02: 'Solid', 0x2A: 'Shallow ramp / death zone in mid-air',
  0x3D: 'Wind left', 0x3E: 'Wind right', 0x3F: 'Wind down-left',
  0x40: 'Wind down-right', 0x41: 'Wind down', 0x51: 'Spawn group 1 on',
  0x52: 'Spawn group 2 on', 0x5B: 'Platform (guess)', 0x65: 'Spawn group 1 off / passable',
  0x66: 'Spawn group 2 off', 0x79: 'Spawn group 1 mode 2', 0x7A: 'Spawn group 2 mode 2',
  0xB5: 'One-way A', 0xB6: 'One-way A', 0xB7: 'One-way A', 0xC9: 'One-way B',
  0xCB: 'One-way C', 0xDD: 'One-way D', 0xDE: 'One-way D', 0xDF: 'One-way D',
};
const isSolid = v => v >= 2 && v <= 0x3B && v !== 0x14 && v !== 0x27 && v !== 0x28;
const isOneWay = v => (v >= 0xB5 && v <= 0xB7) || v === 0xC9 || v === 0xCB || (v >= 0xDD && v <= 0xDF);
const isFloor = v => isSolid(v) || isOneWay(v) || v === PLATFORM;
function collName(v) {
  if (COLL_NAMES[v]) return COLL_NAMES[v];
  if (v >= 0x03 && v <= 0x11) return `Solid, ${18 - v} px high`;
  if (isSolid(v)) return 'Ramp';
  return 'Unknown';
}
const range = (a, b) => Array.from({length: b - a + 1}, (_, i) => a + i);
/** Brushes for the collision tool. dir: tiles down (+1) or up (-1) per run. */
const COLL_BRUSHES = [
  {name: 'Solid block', vals: [0x02]}, {name: 'Half block', vals: [0x39]},
  {name: '45° down', vals: [0x12], dir: 1}, {name: '45° up', vals: [0x13], dir: -1},
  {name: '22° down', vals: range(0x15, 0x16), dir: 1}, {name: '22° up', vals: range(0x17, 0x18), dir: -1},
  {name: '11° down', vals: range(0x19, 0x1B), dir: 1}, {name: '11° up', vals: range(0x1C, 0x1E), dir: -1},
  {name: '6° down', vals: range(0x1F, 0x22), dir: 1}, {name: '6° up', vals: range(0x23, 0x26), dir: -1},
  {name: '3° down', vals: range(0x29, 0x30), dir: 1}, {name: '3° up', vals: range(0x31, 0x38), dir: -1},
];
function drawColl(g, v, x, y) {
  if (!v) return;
  if (isSolid(v)) {
    g.fillStyle = 'rgba(255,96,48,.5)';
    for (let i = 0; i < TILE; i++) {
      const h = ED.slopes ? ED.slopes[v * 16 + i] : TILE;
      g.fillRect(x + i, y + TILE - h, 1, h);
      g.fillStyle = '#ffd0a0'; g.fillRect(x + i, y + TILE - h, 1, 1);
      g.fillStyle = 'rgba(255,96,48,.5)';
    }
    return;
  }
  const c = isOneWay(v) || v === PLATFORM ? '255,232,64' : v === 0x65 ? '150,150,170' : '64,176,255';
  g.fillStyle = `rgba(${c},.28)`; g.fillRect(x, y, TILE, TILE);
  g.fillStyle = `rgb(${c})`;
  if (isOneWay(v) || v === PLATFORM) g.fillRect(x, y, TILE, 2);
  g.font = '8px monospace'; g.textBaseline = 'middle'; g.textAlign = 'center';
  g.fillText(hex2(v), x + 8, y + 9);
}
function collChunk(cx, cy) {
  return cached(`c:${cx}:${cy}`, () => {
    const c = ED.doc.collision, cv = newCanvas(CHUNK_PX, CHUNK_PX), g = cv.getContext('2d');
    for (let y = 0; y < CHUNK && cy * CHUNK + y < c.h; y++)
      for (let x = 0; x < CHUNK && cx * CHUNK + x < c.w; x++)
        drawColl(g, c.data[(cy * CHUNK + y) * c.w + cx * CHUNK + x], x * TILE, y * TILE);
    return cv;
  });
}

// --------------------------------------------------------------------------
// Check for Problems
// --------------------------------------------------------------------------
/** Each problem: {level: 'error'|'warning', text, x, y, ids?, fix?}. */
function findProblems() {
  const d = ED.doc, h = d.header, out = [];
  const W = h.width * TILE, H = h.height * TILE;
  const add = (level, text, at, ids, fix) => out.push({level, text, x: at.x, y: at.y, ids, fix});

  const b = budget();
  if (b.used > b.cap)
    add('error', `Stage is ${b.used - b.cap} bytes too big for its disc sectors. It cannot be saved.`,
        {x: ED.cam.x, y: ED.cam.y});

  const sp = {x: h.spawn_x * TILE, y: h.spawn_y * TILE};
  if (sp.x >= W || sp.y >= H) add('error', 'Player start is outside the level.', sp, ['spawn']);
  else if (d.collision) {
    if (isSolid(getColl(h.spawn_x, h.spawn_y)))
      add('warning', 'Player start is inside a solid tile.', sp, ['spawn']);
    let floor = false;
    for (let y = h.spawn_y; y < h.height && !floor; y++) floor = isFloor(getColl(h.spawn_x, y));
    if (!floor) add('warning', 'Player start has no floor below it.', sp, ['spawn']);
  }
  const seen = new Map(), noKind = new Set(), noSprite = new Map();
  for (const e of d.entities) {
    const k = kindOf(e), name = kindName(k, e);
    if (e.x > W || e.y > H)
      add('error', `${name} is outside the level and will not be reached.`, e, [e._id], 'delete');
    const key = [e.type, e.layer, e.x, e.y, e.variant].join();
    if (seen.has(key)) add('warning', `${name} is stacked on an identical object.`, e, [e._id], 'delete');
    seen.set(key, e);
    if (!k) noKind.add(e);
    else if (!k.sprite && ED.foreign.has(e._id)) noSprite.set(e, name);
  }
  for (const e of noKind)
    add('error', `Type ${e.type} on layer ${e.layer} is not used anywhere in this level; ` +
        'the game may have nothing loaded for it.', e, [e._id], 'delete');
  for (const [e, name] of noSprite)
    add('warning', `${name} was pasted from another stage and has no known sprite here.`, e, [e._id], 'delete');
  for (const l of d.layers) {
    if ((l.wrap_x && l.x + l.w > l.span_w) || (l.wrap_y && l.y + l.h > l.span_h))
      add('warning', `Layer ${l.index} repeats every ${l.span_w}×${l.span_h} tiles but its art is larger.`,
          {x: ED.cam.x, y: ED.cam.y});
  }
  return out.sort((p, q) => (p.level === 'error' ? 0 : 1) - (q.level === 'error' ? 0 : 1));
}
