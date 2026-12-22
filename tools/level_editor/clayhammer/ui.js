"use strict";
/* Window furniture: menus, floating windows, message boxes. */
const $ = (s, r) => (r || document).querySelector(s);
const $$ = (s, r) => [...(r || document).querySelectorAll(s)];

// 16x16 icons, drawn as "colour path" pairs.
const ICONS = {
  open: ['#000', 'M1 3h5l1 2h7v9H1z', '#ffd84a', 'M2 6h11v7H2z'],
  save: ['#000', 'M1 1h14v14H1z', '#4060c0', 'M2 2h12v12H2z', '#fff', 'M4 2h8v5H4zM5 10h6v4H5z'],
  undo: ['#000080', 'M2 6l5-4v3h5v2h2v5h-2v2H6v-2h5V8H7v3z'],
  redo: ['#000080', 'M14 6L9 2v3H4v2H2v5h2v2h6v-2H5V8h4v3z'],
  grid: ['#808080', 'M1 1h14v1H1zM1 5h14v1H1zM1 10h14v1H1zM1 14h14v1H1zM1 1h1v14H1zM5 1h1v14H5zM10 1h1v14h-1zM14 1h1v14h-1z'],
  snap: ['#c00000', 'M2 2h4v7h4V2h4v9l-3 3H5l-3-3z', '#fff', 'M2 2h4v3H2zM10 2h4v3h-4z'],
  coll: ['#000', 'M1 15L15 3v12z', '#ff7030', 'M4 14l10-8v8z'],
  ents: ['#000', 'M4 1h8v5h2v9H2V6h2z', '#f0b020', 'M5 2h6v5H5z', '#a05010', 'M3 8h10v6H3z'],
  play: ['#000', 'M3 1l11 7-11 7z', '#00a000', 'M4 3l8 5-8 5z'],
  check: ['#008000', 'M2 8l3-1 2 3 6-8 2 1-8 12z'],
  run: ['#000', 'M1 4h14v9H1z', '#808080', 'M2 5h12v7H2z', '#fff', 'M4 7h1v3H4zM3 8h3v1H3zM10 7h2v1h-2zM11 9h2v1h-2z'],
  sheet: ['#000', 'M1 1h14v14H1z', '#fff', 'M2 5h3v2H2zM6 5h3v2H6zM10 5h4v2h-4zM2 8h3v2H2zM6 8h3v2H6zM10 8h4v2h-4zM2 11h3v3H2zM6 11h3v3H6zM10 11h4v3h-4z', '#30c040', 'M2 2h12v2H2z'],
  select: ['#000', 'M4 1l9 8H9l3 5-2 1-3-5-3 3z', '#fff', 'M5 4l5 4H8L5 10z'],
  camera: ['#000', 'M1 5h9v8H1zM11 7l4-2v8l-4-2zM2 1h4v3H2zM6 2h4v2H6z', '#8080ff', 'M3 7h5v4H3z'],
  entity: ['#000', 'M7 1h2v5h5v2H9v7H7V8H2V6h5z', '#f00', 'M7 6h2v2H7z'],
  stamp: ['#000', 'M1 1h14v14H1z', '#c06030', 'M2 2h6v6H2zM8 8h6v6H8z', '#e8a860', 'M8 2h6v6H8zM2 8h6v6H2z'],
  erase: ['#000', 'M6 2h8v4l-6 8H1v-3z', '#ff9ab0', 'M7 3h6v2l-4 5H4z', '#fff', 'M2 11h5v2H2z'],
  fill: ['#000', 'M6 1l8 7-6 6-7-6z', '#c06030', 'M4 8h8l-4 4z', '#0080ff', 'M13 9h2v5h-2z'],
};
function icon(name) {
  const a = ICONS[name];
  let s = '<svg viewBox="0 0 16 16">';
  for (let i = 0; i < a.length; i += 2) s += `<path fill="${a[i]}" d="${a[i + 1]}"/>`;
  return s + '</svg>';
}

// --- menus -----------------------------------------------------------------
let menuEl = null, menuTop = null;
function closeMenu() {
  if (menuEl) menuEl.remove();
  if (menuTop) menuTop.classList.remove('open');
  menuEl = menuTop = null;
}
function showMenu(items, x, y) {
  if (menuEl) menuEl.remove();
  menuEl = document.createElement('div');
  menuEl.className = 'menu';
  for (const it of items) {
    const el = document.createElement('div');
    if (!it) { el.className = 'msep'; menuEl.append(el); continue; }
    const off = it.off && it.off();
    el.className = 'mi' + (off ? ' off' : '') + (it.on && it.on() ? ' chk' : '');
    const label = typeof it.label === 'function' ? it.label() : it.label;
    el.innerHTML = `${esc(label)}<span>${esc(it.key || '')}</span>`;
    if (!off) el.onclick = () => { closeMenu(); it.act(); };
    menuEl.append(el);
  }
  document.body.append(menuEl);
  menuEl.style.left = Math.min(x, innerWidth - menuEl.offsetWidth) + 'px';
  menuEl.style.top = Math.max(0, Math.min(y, innerHeight - menuEl.offsetHeight)) + 'px';
}
function buildMenubar(menus) {
  for (const [name, items] of menus) {
    const top = document.createElement('div');
    top.className = 'mtop'; top.textContent = name;
    const open = () => {
      closeMenu();
      const r = top.getBoundingClientRect();
      showMenu(items, r.left, r.bottom);
      menuTop = top; top.classList.add('open');
    };
    top.onpointerdown = () => { menuTop === top ? closeMenu() : open(); };
    top.onpointerenter = () => { if (menuTop && menuTop !== top) open(); };
    $('#menubar').append(top);
  }
}
document.addEventListener('pointerdown', ev => {
  if (menuEl && !menuEl.contains(ev.target) && !ev.target.closest('.mtop')) closeMenu();
}, true);

// --- windows ---------------------------------------------------------------
let zTop = 100;
const openWins = new Map();
/** opts: {title, html, w, h, buttons: [[label, fn]], modal, onclose}.
 *  A button's fn returning false keeps the window open. */
function openWin(id, opts) {
  closeWin(id);
  const el = document.createElement('div');
  el.className = 'win';
  el.innerHTML = `<div class="wtitle"><span>${esc(opts.title)}</span><button title="Close">×</button></div>
    <div class="wbody">${opts.html}</div>` + (opts.buttons ? '<div class="wfoot"></div>' : '');
  if (opts.w) el.style.width = opts.w + 'px';
  if (opts.h) el.style.height = opts.h + 'px';
  let shade = null;
  if (opts.modal) {
    shade = document.createElement('div');
    shade.className = 'shade'; shade.style.zIndex = ++zTop;
    $('#windows').append(shade);
  }
  $('#windows').append(el);
  const win = {id, el, shade, onclose: opts.onclose, body: $('.wbody', el), modal: opts.modal};
  openWins.set(id, win);
  (opts.buttons || []).forEach(([label, fn]) => {
    const b = document.createElement('button');
    b.textContent = label;
    b.onclick = () => { if (!fn || fn(win) !== false) closeWin(id); };
    $('.wfoot', el).append(b);
  });
  el.style.left = Math.max(0, (innerWidth - el.offsetWidth) / 2) + 'px';
  el.style.top = Math.max(0, (innerHeight - el.offsetHeight) / 2.6) + 'px';
  const raise = () => {
    $$('.win').forEach(w => w.classList.toggle('top', w === el));
    el.style.zIndex = ++zTop;
  };
  el.addEventListener('pointerdown', raise, true);
  raise();
  $('.wtitle button', el).onclick = () => closeWin(id);
  $('.wtitle span', el).onpointerdown = ev => {
    const dx = ev.clientX - el.offsetLeft, dy = ev.clientY - el.offsetTop;
    dragLoop(ev, m => {
      el.style.left = clamp(m.clientX - dx, 40 - el.offsetWidth, innerWidth - 40) + 'px';
      el.style.top = clamp(m.clientY - dy, 0, innerHeight - 20) + 'px';
    });
  };
  el.addEventListener('keydown', ev => {
    ev.stopPropagation();
    if (ev.key === 'Escape') closeWin(id);
    if (ev.key === 'Enter' && opts.buttons && ev.target.tagName !== 'BUTTON') {
      ev.target.blur();          // lets a changed field commit first
      $('.wfoot button', el).click();
    }
  });
  const first = $('.wfoot button', el);
  if (first) first.focus();
  return win;
}
function closeWin(id) {
  const w = openWins.get(id);
  if (!w) return;
  openWins.delete(id);
  w.el.remove(); if (w.shade) w.shade.remove();
  if (w.onclose) w.onclose();
}
function dragLoop(ev, move, up) {
  ev.preventDefault();
  const end = m => {
    removeEventListener('pointermove', move);
    removeEventListener('pointerup', end); removeEventListener('pointercancel', end);
    if (up) up(m);
  };
  addEventListener('pointermove', move);
  addEventListener('pointerup', end); addEventListener('pointercancel', end);
}
/** Message box; resolves to the label pressed, or null if closed. */
function ask(text, labels) {
  return new Promise(resolve => {
    let answer = null;
    openWin('ask', {title: 'ClayHammer', modal: true, html: `<div class="msg">${esc(text)}</div>`,
      buttons: (labels || ['OK']).map(l => [l, () => { answer = l; }]),
      onclose: () => resolve(answer)});
  });
}
