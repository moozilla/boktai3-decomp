// Shared by the studio pages: the header, the peek panel (open a graphic in a
// side panel without leaving the page), notes on anything (data/notes.csv) and
// the GBA graphics decoders (tiles, sprite packages, large sprites, maps).
'use strict';
const $ = id => document.getElementById(id);
const esc = s => String(s ?? '').replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
const EMBED = new URLSearchParams(location.search).has('embed');
const post = (url, body) => fetch(url, { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) }).then(r => r.json());
function localStore(k, v) { try { if (v === undefined) return localStorage.getItem('studio.' + k); localStorage.setItem('studio.' + k, v); } catch (e) { return null; } }

// ---------- header ----------
// The views, grouped: a group opens a menu; its label names the view shown.
const NAV = [
  ['Atlas', '/atlas', 'Explore the game through its places, people and systems'],
  ['Places', '/atlas#group:places', 'Explore the world'],
  ['Characters', '/atlas#group:characters', 'Meet the cast'],
  ['Enemies', '/atlas#group:enemies', 'Enemies and bosses'],
  ['Items', '/atlas#group:items', 'Items and equipment'],
  ['Systems', '/atlas#group:systems', 'How the game works'],
  ['Story', '/atlas#group:story', 'Follow story progress'],
  ['Tools', [['World connections', '/world'], ['Room maps', '/gfx#maps'], ['Dungeon maps', '/gfx#dungeon'],
    ['Source code', '/code'], ['ROM layout', '/rom'], ['Dialogue editor', '/text'], ['Scene scripts', '/scripts'],
    ['Object registry', '/actors'], ['Sprite animations', '/gfx#sprites'], ['Large sprites', '/gfx#big'],
    ['Colors and palettes', '/gfx#palettes'], ['Sprite palettes', '/gfx#pool'], ['Font', '/gfx#font'],
    ['Tiles', '/gfx#tiles'], ['Data tables', '/gfx#data'], ['Music and sounds', '/sound'],
    ['Screen captures', '/captures'], ['Live game inspector', '/live'], ['All resources', '/catalog']]],
];
const navHere = () => {
  const here = ['/', '/index.html'].includes(location.pathname) ? '/atlas' : location.pathname.replace(/\.html$/, '');
  const tab = (decodeURIComponent(location.hash.slice(1)) || '').split('/')[0] || (here === '/gfx' ? 'sprites' : '');
  return u => { const [p, t] = u.split('#'); return p === here && (t ? t === tab : here !== '/atlas' || !location.hash); };
};
function navHTML() {
  const on = navHere();
  return NAV.map(([n, u, tip]) => {
    if (typeof u === 'string') return `<a href="${u}" class="${on(u) ? 'on' : ''}"${tip ? ` title="${tip}"` : ''}>${n}</a>`;
    const cur = u.find(([, x]) => on(x));
    return `<span class="navgrp${cur ? ' on' : ''}"><button type="button" aria-haspopup="true">${cur && cur[0] !== n ? `${n} · ${cur[0]}` : n} <span class="caret">▾</span></button>
      <span class="navmenu">${u.map(([m, x]) => `<a href="${x}" class="${on(x) ? 'on' : ''}">${m}</a>`).join('')}</span></span>`;
  }).join('');
}
// Fills <header id="top">; `tools` is HTML for the right-hand side.
function studioHeader(tools = '') {
  if (!document.querySelector('link[rel=icon]'))
    document.head.insertAdjacentHTML('beforeend', '<link rel="icon" type="image/svg+xml" href="/static/favicon.svg">');
  const h = $('top');
  if (!h) return;
  if (EMBED) { h.remove(); document.body.classList.add('embed'); keepEmbed(); return; }
  h.innerHTML = `<a class="brand" href="/atlas" title="Explore the game">Boktai 3 Studio</a><nav>${navHTML()}</nav><span class="sp"></span>${tools}
    <button type="button" id="gsearch" title="Search everything (⌘K or /)">Search <span class="kbd">⌘K</span></button>`;
  h.querySelector('nav').addEventListener('click', e => {
    const b = e.target.closest('.navgrp > button');
    if (b) { const g = b.parentElement, was = g.classList.contains('open'); closeMenus(); g.classList.toggle('open', !was); e.stopPropagation(); }
  });
  $('gsearch').onclick = () => searchOpen();
}
function closeMenus() { document.querySelectorAll('#top .navgrp.open').forEach(g => g.classList.remove('open')); }
document.addEventListener('click', e => { if (!e.target.closest('#top .navgrp')) closeMenus(); });
// pages that switch views by hash (gfx.html) call this after each switch
function markNav() {
  const n = document.querySelector('#top nav');
  if (n) n.innerHTML = navHTML();
  if (location.pathname === '/gfx') {  // one page, several views: the title names the one shown
    const on = navHere(), cur = NAV.flatMap(([, u]) => Array.isArray(u) ? u : []).find(([, x]) => on(x));
    if (cur) document.title = 'Boktai 3 ' + cur[0];
  }
}
window.addEventListener('hashchange', () => { markNav(); });
// Every page's title has one form, the thing shown first so tabs stay apart:
// "Ghoul · Boktai 3 Browse", or "Boktai 3 Browse" for the view itself.
function pageTitle(thing, view) {
  view ||= document.title.replace(/^.* · /, '').replace(/^Boktai 3 /, '') || 'Studio';
  document.title = (thing && thing !== view ? thing + ' · ' : '') + 'Boktai 3 ' + view;
}

// ---------- search (⌘K on every page: tools/studio/search.py) ----------
let SRCH = { hits: [], i: 0, seq: 0 };
function searchOpen() {
  if (EMBED) return;
  let d = $('gsearchbox');
  if (!d) {
    d = document.createElement('div'); d.id = 'gsearchbox';
    d.innerHTML = `<div class="box"><input id="gsq" placeholder="Search everything: a monster, place, item, function, script, line of text, ROM address…" autocomplete="off"><div id="gsres"></div>
      <div class="foot"><span class="kbd">↑↓</span> move <span class="kbd">↵</span> open <span class="kbd">⌘↵</span> new tab <span class="kbd">esc</span> close</div></div>`;
    document.body.appendChild(d);
    let timer;
    $('gsq').oninput = () => { clearTimeout(timer); timer = setTimeout(searchRun, 120); };
    $('gsq').onkeydown = e => {
      if (e.key === 'ArrowDown') { SRCH.i = Math.min(SRCH.hits.length - 1, SRCH.i + 1); searchDraw(); e.preventDefault(); }
      else if (e.key === 'ArrowUp') { SRCH.i = Math.max(0, SRCH.i - 1); searchDraw(); e.preventDefault(); }
      else if (e.key === 'Enter' && SRCH.hits[SRCH.i]) searchGo(SRCH.hits[SRCH.i], e.metaKey || e.ctrlKey);
      else if (e.key === 'Escape') searchClose();
    };
    $('gsres').onclick = e => { const r = e.target.closest('.r[data-i]'); if (r) searchGo(SRCH.hits[+r.dataset.i], e.metaKey || e.ctrlKey); };
    d.onclick = e => { if (e.target === d) searchClose(); };
  }
  d.classList.add('on');
  $('gsq').select(); $('gsq').focus();
  searchDraw();
}
function searchClose() { $('gsearchbox')?.classList.remove('on'); }
async function searchRun() {
  const q = $('gsq').value.trim(), seq = ++SRCH.seq;
  if (!q) { SRCH.hits = []; searchDraw(); return; }
  const hits = await fetch('/api/search/' + encodeURIComponent(q)).then(r => r.ok ? r.json() : []).catch(() => []);
  if (seq !== SRCH.seq) return;  // a newer query answered first
  SRCH.hits = hits; SRCH.i = 0; searchDraw();
}
function searchDraw() {
  const q = $('gsq').value.trim();
  $('gsres').innerHTML = SRCH.hits.map((h, i) => `<div class="r${i === SRCH.i ? ' on' : ''}" data-i="${i}"><span class="k">${esc(h.kind)}</span><span class="t">${esc(h.title)}</span><span class="p">${esc(h.sub || '')}</span></div>`).join('')
    || `<div class="r muted">${q ? 'No matches.' : 'Search monsters, characters, places, scenes, items, sprites, songs, scripts, functions, RAM objects and text, or type a ROM address (08xxxxxx).'}</div>`;
  document.querySelector('#gsres .r.on')?.scrollIntoView({ block: 'nearest' });
}
function searchGo(h, newTab) {
  if (newTab) { window.open(h.url, '_blank'); return; }
  searchClose();
  const u = new URL(h.url, location.href);
  if (u.pathname === location.pathname) location.hash = u.hash; else location.href = h.url;
}
document.addEventListener('keydown', e => {
  if (EMBED) return;
  if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === 'k') { e.preventDefault(); searchOpen(); }
  else if (e.key === '/' && !/INPUT|TEXTAREA|SELECT/.test(document.activeElement.tagName) && !document.activeElement.isContentEditable) { e.preventDefault(); searchOpen(); }
});

// ---------- peek panel ----------
// Inside a panel, links to other Studio pages keep ?embed=1, so the page they
// open has no header of its own either.
const embedHref = href => { const u = new URL(href, location.href); u.searchParams.set('embed', '1'); return u.toString(); };
function keepEmbed() {
  document.addEventListener('click', e => {
    const a = e.target.closest && e.target.closest('a[href]');
    if (!a || a.target === '_blank' || a.target === '_top' || e.defaultPrevented) return;
    const u = new URL(a.href, location.href);
    if (u.origin !== location.origin || u.searchParams.has('embed')) return;
    if (u.pathname === location.pathname && u.search === location.search) return;  // same page: a hash change
    e.preventDefault();
    location.href = embedHref(u.toString());
  }, true);
}

// peek('/gfx#maps/C5A7') opens the page in a panel on the right (embed mode).
function peek(url) {
  let p = $('peek');
  if (!p) {
    p = document.createElement('aside'); p.id = 'peek';
    p.innerHTML = `<div class="peekbar"><button id="peekback" title="Back">‹</button><button id="peekfwd" title="Forward">›</button><span id="peektitle"></span><span class="sp"></span><a id="peekopen" target="_blank" title="Open in a new tab">open ↗</a><button id="peekclose" title="Close (Esc)">✕</button></div><iframe id="peekframe"></iframe>`;
    document.body.appendChild(p);
    $('peekclose').onclick = () => p.classList.remove('on');
    // the panel keeps its own history: links inside it navigate the frame
    $('peekback').onclick = () => { try { $('peekframe').contentWindow.history.back(); } catch (e) {} };
    $('peekfwd').onclick = () => { try { $('peekframe').contentWindow.history.forward(); } catch (e) {} };
    $('peekframe').addEventListener('load', () => {
      try {
        const w = $('peekframe').contentWindow, u = new URL(w.location.href);
        u.searchParams.delete('embed');
        $('peekopen').href = u.pathname + u.search + u.hash;
        $('peektitle').textContent = w.document.title.replace(/^Boktai 3 /, '');
        w.addEventListener('hashchange', () => { $('peekopen').href = w.location.pathname + w.location.hash; });
      } catch (e) {}
    });
    document.addEventListener('keydown', e => { if (e.key === 'Escape') p.classList.remove('on'); });
  }
  const [path, hash] = url.split('#');
  $('peekframe').src = `${path}${path.includes('?') ? '&' : '?'}embed=1${hash ? '#' + hash : ''}`;
  $('peekopen').href = url;
  p.classList.add('on');
}
// Links with data-peek open in the panel; ctrl/cmd-click still opens a tab.
document.addEventListener('click', e => {
  const a = e.target.closest && e.target.closest('a[data-peek]');
  if (!a || e.metaKey || e.ctrlKey || e.shiftKey) return;
  e.preventDefault(); e.stopPropagation();
  if (EMBED && window.parent !== window) { location.href = embedHref(a.href); return; }
  peek(a.getAttribute('href'));
}, true);
const peekLink = (href, text) => `<a href="${href}" data-peek>${text}</a>`;
// A function address (8 hex digits, Thumb bit ignored): its disassembly and,
// if matched, its C (/code). A script procedure, a text string, an actor.
const codeHref = addr => '/code#' + ((parseInt(addr, 16) & ~1) >>> 0).toString(16).toUpperCase().padStart(8, '0');
const codeLink = (addr, text) => peekLink(codeHref(addr), esc(text || addr));
const procLink = (id, text) => peekLink('/scripts#' + id, esc(text || 'proc ' + id));
const stringLink = (id, text) => peekLink('/text#' + id, esc(text || '#' + id));
const actorLink = (key, text) => peekLink('/actors#' + key, esc(text || key));
const gfxHref = (kind, hash, frame) => ({ spr: '/gfx#sprites/', big: '/gfx#big/', bigspr: '/gfx#big/', map: '/gfx#maps/', pal: '/gfx#palettes/' }[kind] || '/gfx#tiles/') + hash + (frame != null ? '/' + frame : '');

// ---------- notes (data/notes.csv: kind, key, label, notes) ----------
let NOTES_DB = {}, ITEM_FRAMES = {};
// Item, sword and accessory names on their menu icons (data/items.csv, from the
// game's text bank): 'HASH/FRAME' -> [{category, id, name}]
async function loadItems() {
  const rows = await fetch('/api/items').then(r => r.json()).catch(() => []);
  ITEM_FRAMES = {};
  for (const r of rows) if (r.icon) (ITEM_FRAMES[r.icon] ||= []).push({ ...r, name: r.en || r.jp });
  return ITEM_FRAMES;
}
const itemLabel = (hash, frame) => { const l = ITEM_FRAMES[`${hash}/${frame}`]; return l ? (l.length > 3 ? `${l[0].name} (+${l.length - 1})` : l.map(x => x.name).join(' / ')) : null; };
const noteKey = (kind, key) => `${kind}:${String(key).toUpperCase()}`;
async function loadNotes() {
  const [rows] = await Promise.all([fetch('/api/notes').then(r => r.json()).catch(() => []), loadItems()]);
  NOTES_DB = Object.fromEntries(rows.map(r => [noteKey(r.kind, r.key), r]));
  return NOTES_DB;
}
const noteOf = (kind, key) => NOTES_DB[noteKey(kind, key)];
async function saveNote(kind, key, label, notes) {
  const rows = await post('/api/notes', { kind, key: String(key).toUpperCase(), label, notes });
  NOTES_DB = Object.fromEntries(rows.map(r => [noteKey(r.kind, r.key), r]));
}
// A small label + notes editor for any asset; onsave(note) after saving.
function noteEditor(kind, key, onsave) {
  const n = noteOf(kind, key) || {};
  const d = document.createElement('div'); d.className = 'noteed';
  d.innerHTML = `<input class="nl" placeholder="Label (e.g. title screen)" value="${esc(n.label)}"><textarea class="nn" rows="1" placeholder="Notes">${esc(n.notes)}</textarea><span class="ns"></span>`;
  const save = async () => {
    const label = d.querySelector('.nl').value.trim(), notes = d.querySelector('.nn').value.trim();
    if (label === (n.label || '') && notes === (n.notes || '')) return;
    await saveNote(kind, key, label, notes); n.label = label; n.notes = notes;
    d.querySelector('.ns').textContent = 'saved'; setTimeout(() => d.querySelector('.ns').textContent = '', 1500);
    if (onsave) onsave(noteOf(kind, key));
  };
  d.querySelector('.nl').onchange = save; d.querySelector('.nn').onchange = save;
  d.querySelector('.nl').onkeydown = e => { if (e.key === 'Enter') e.target.blur(); };
  return d;
}

// ---------- graphics ----------
const SIZES = { 0: [[8, 8], [16, 16], [32, 32], [64, 64]], 1: [[16, 8], [32, 8], [32, 16], [64, 32]], 2: [[8, 16], [8, 32], [16, 32], [32, 64]], 3: [[8, 8], [8, 8], [8, 8], [8, 8]] };
const le = (b, o) => b[o] | b[o + 1] << 8;
const s16 = (b, o) => (le(b, o) << 16) >> 16;
const u32 = (b, o) => (b[o] | b[o + 1] << 8 | b[o + 2] << 16 | b[o + 3] << 24) >>> 0;
const s8 = (b, o) => (b[o] << 24) >> 24;
function rgb(c) { return [(c & 31) * 255 / 31 | 0, (c >> 5 & 31) * 255 / 31 | 0, (c >> 10 & 31) * 255 / 31 | 0]; }
const cssRgb = c => { const [r, g, b] = rgb(c); return `rgb(${r},${g},${b})`; };
// A sprite palette learned from a capture (build/centaur/sprite_palettes.json):
// the OBJ palette RAM and the bank the resource's bank 0 used; older entries
// are one bank of 16 colors.
function learnedPalette(c) {
  if (!c) return null;
  if (Array.isArray(c)) { const one = c.map(rgb); return Array.from({ length: 256 }, (_, i) => one[i & 15]); }
  return Array.from({ length: 256 }, (_, i) => rgb(c.pal[((((i >> 4) + c.base) & 15) << 4) | (i & 15)]));
}
// 256 RGB triples from 512 bytes of GBA palette data at `off`.
const palFromBytes = (b, off = 0) => Array.from({ length: 256 }, (_, i) => rgb(le(b, off + i * 2)));

// Where a scene is in the world (/api/areas: World's places, tools/studio/places.py).
// sceneWhere(n) -> {text, href} once loadWorld() has resolved: the scene's own
// label led by its place, else its area's place and detail.
let WORLD = null;
async function loadWorld() { return WORLD ||= await fetch('/api/areas').then(r => r.json()).catch(() => null); }
function sceneWhere(scene) {
  const s = WORLD?.scenes[scene], a = WORLD && WORLD.areas[WORLD.scene_area[scene]];
  if (!s || !a) return null;
  const text = s.label ? (!a.place || s.label.startsWith(a.place) ? s.label : `${a.place} · ${s.label}`) : [a.place, a.detail].filter(Boolean).join(' · ');
  return text ? { text, href: `/world#area=${a.area}/scene=${scene}` } : null;
}

const resCache = new Map();
// At most 12 resource downloads in flight from a page, the rest queued: a view
// that previews hundreds of palettes at once otherwise runs the browser out of
// sockets (ERR_SOCKET_NOT_CONNECTED).
const resSlots = { busy: 0, queue: [] };
function limited(fn) {
  return new Promise((ok, no) => {
    const run = () => { resSlots.busy++; fn().then(ok, no).finally(() => { resSlots.busy--; resSlots.queue.shift()?.(); }); };
    resSlots.busy < 12 ? run() : resSlots.queue.push(run);
  });
}
function res(label, hash) {
  const k = label + '/' + hash;
  if (!resCache.has(k)) {
    // one retry for a dropped connection; a failure isn't cached, so the next call tries again
    const get = () => limited(() => fetch(`/api/res/${label}/${hash}`).then(r => { if (!r.ok) throw new Error('no ' + k); return r.arrayBuffer(); }));
    resCache.set(k, get().catch(e => e.message.startsWith('no ') ? Promise.reject(e) : get())
      .then(b => new Uint8Array(b)).catch(e => { resCache.delete(k); throw e; }));
  }
  return resCache.get(k);
}
// Map `fn` over `items` with at most `n` calls in flight (the browser drops sockets past a few dozen).
async function pmap(items, fn, n = 8) {
  const out = new Array(items.length);
  let next = 0;
  await Promise.all(Array.from({ length: Math.min(n, items.length) }, async () => {
    while (next < items.length) { const i = next++; out[i] = await fn(items[i], i); }
  }));
  return out;
}

// Draw one 4bpp 8x8 tile into ImageData at (x, y).
function tile(img, src, off, x, y, colors, bank, hf, vf) {
  const W = img.width, d = img.data;
  for (let r = 0; r < 8; r++) for (let c = 0; c < 8; c++) {
    const v = (src[off + r * 4 + (c >> 1)] >> (4 * (c & 1))) & 15;
    if (!v) continue;
    const px = x + (hf ? 7 - c : c), py = y + (vf ? 7 - r : r);
    if (px < 0 || py < 0 || px >= W || py >= img.height) continue;
    const [R, G, B] = colors[bank * 16 + v], o = (py * W + px) * 4;
    d[o] = R; d[o + 1] = G; d[o + 2] = B; d[o + 3] = 255;
  }
}
// 8bpp tile (64 bytes).
function tile8(img, src, off, x, y, colors, hf, vf) {
  const W = img.width, d = img.data;
  for (let r = 0; r < 8; r++) for (let c = 0; c < 8; c++) {
    const v = src[off + r * 8 + c];
    if (!v) continue;
    const px = x + (hf ? 7 - c : c), py = y + (vf ? 7 - r : r);
    if (px < 0 || py < 0 || px >= W || py >= img.height) continue;
    const [R, G, B] = colors[v], o = (py * W + px) * 4;
    d[o] = R; d[o + 1] = G; d[o + 2] = B; d[o + 3] = 255;
  }
}
function toCanvas(img, z = 1) {
  const cv = document.createElement('canvas');
  cv.width = img.width; cv.height = img.height;
  cv.getContext('2d').putImageData(img, 0, 0);
  cv.style.width = img.width * z + 'px'; cv.style.height = img.height * z + 'px';
  return cv;
}
// Scale a canvas to fit a max x max box (for thumbnails).
function fitCanvas(cv, max) {
  const s = Math.min(4, max / Math.max(cv.width, cv.height));
  cv.style.width = cv.width * s + 'px'; cv.style.height = cv.height * s + 'px';
  return cv;
}
// Compose parts [{x,y,w,h,tileOff(tx,ty),src,bank,hf,vf}] into one image.
function compose(parts, colors, box) {
  if (!parts.length) return null;
  let x0 = Math.min(...parts.map(p => p.x)), y0 = Math.min(...parts.map(p => p.y));
  let x1 = Math.max(...parts.map(p => p.x + p.w)), y1 = Math.max(...parts.map(p => p.y + p.h));
  if (box) { x0 = Math.min(x0, box[0]); y0 = Math.min(y0, box[1]); x1 = Math.max(x1, box[2]); y1 = Math.max(y1, box[3]); }
  const img = new ImageData(Math.max(1, x1 - x0), Math.max(1, y1 - y0));
  for (const p of [...parts].reverse()) {
    const tw = p.w / 8, th = p.h / 8;
    for (let ty = 0; ty < th; ty++) for (let tx = 0; tx < tw; tx++) {
      const dx = p.hf ? (tw - 1 - tx) * 8 : tx * 8, dy = p.vf ? (th - 1 - ty) * 8 : ty * 8;
      tile(img, p.src, p.tileOff(tx, ty), p.x - x0 + dx, p.y - y0 + dy, colors, p.bank, p.hf, p.vf);
    }
  }
  return img;
}

// CB05 sprite package (tools/assets/sprites.py)
function parsePackage(b) {
  const nframes = le(b, 2), nanims = le(b, 4), offs = [0, 1, 2, 3, 4].map(i => u32(b, 0xC + i * 4));
  const frames = [], anims = [];
  for (let i = 0; i < nframes; i++) {
    const o = offs[0] + i * 20;
    frames.push({ id: le(b, o), n: le(b, o + 2), po: u32(b, o + 16) });
  }
  for (let i = 0; i < nanims; i++) {
    const o = offs[1] + i * 8, n = le(b, o + 2), ko = u32(b, o + 4), keys = [];
    for (let k = 0; k < n; k++) keys.push({ frame: le(b, offs[3] + ko + k * 4), dur: le(b, offs[3] + ko + k * 4 + 2) });
    anims.push({ id: le(b, o), keys });
  }
  const parts = f => {
    const out = [];
    for (let k = 0; k < f.n; k++) {
      const o = offs[2] + f.po + k * 8, attr = le(b, o), a2 = le(b, o + 6);
      const [w, h] = SIZES[(attr >> 8) & 3][(attr >> 10) & 3], t = a2 & 0xFFF;  // 12-bit tile number (DE23 has 4096 tiles)
      out.push({ x: s16(b, o + 2), y: s16(b, o + 4), w, h, bank: a2 >> 12, hf: !!(attr & 4), vf: !!(attr & 8), src: b, tileOff: (tx, ty) => offs[4] + (t + ty * 16 + tx) * 32 });
    }
    return out;
  };
  return { frames, anims, parts, ntiles: le(b, 10) };
}

// 98F5 large sprites (tools/assets/bigsprites.py)
function parseBig(d) {
  const count = u32(d, 4), pixels = u32(d, 0xC), framesAt = u32(d, 0x10), partsAt = u32(d, 0x14), recs = [];
  for (let i = 0; i < count; i++) {
    const o = 0x18 + i * 12;
    recs.push({ hash: u32(d, o).toString(16).toUpperCase().padStart(4, '0'), w: d[o + 4], h: d[o + 5], cx: d[o + 6], cy: d[o + 7], foff: u32(d, o + 8) });
  }
  const frames = i => {
    const a = recs[i].foff, e = i + 1 < count ? recs[i + 1].foff : partsAt - framesAt, out = [];
    for (let o = a; o < e; o += 12) out.push({ n: d[framesAt + o], pal: le(d, framesAt + o + 2), pix: u32(d, framesAt + o + 4), po: u32(d, framesAt + o + 8) });
    return out;
  };
  const parts = f => {
    const out = []; let t = 0;
    for (let k = 0; k < f.n; k++) {
      const o = partsAt + f.po + k * 4, attr = d[o], [w, h] = SIZES[attr & 3][(attr >> 2) & 3], t0 = t;
      out.push({ x: s8(d, o + 2), y: s8(d, o + 3), w, h, bank: 0, hf: false, vf: false, src: d, tileOff: (tx, ty) => pixels + f.pix + (t0 + ty * (w / 8) + tx) * 32 });
      t += (w / 8) * (h / 8);
    }
    return out;
  };
  // a frame's u16 at +2 is its default palette pool entry (9B1B); AnimData_Load
  // (082151E4) applies the first frame's, so it is the sprite's palette until
  // code picks another (AnimData_SelectPaletteBank, data/sprite_palettes.csv)
  recs.forEach((r, i) => { r.pal = frames(i)[0]?.pal ?? -1; });
  return { recs, frames, parts };
}

// ---------- resource types (docs/ASSETS.md) ----------
const RES_TYPES = {
  anm: 'animation scripts (922E)', t92B3: 'palettes: 20-byte header + 256 colors (92B3)',
  t9B1B: 'sprite palette pool (9B1B): u16 count, u16 ?, then 16-color sub-palettes; a sprite package names its first entry',
  t98F5: 'large sprites (98F5)', fnt: 'font (A635)', gcx: 'compiled scripts (A8D9)',
  tAE6C: 'HP data (AE6C): LZ77, magic "HP"; the third argument of proc_884(map, tileset, hp), probably collision or height, not decoded',
  map: 'maps (C091): LZ77, magic "MP"', tCB05: 'sprite packages (CB05)', ptn: 'tileset library (CEEF)', tCEAA: 'unknown 10 KB blob (CEAA)',
};
// Which archive (as /api/res names it) a Centaur resource event belongs to.
const archiveFor = (label, type, index) => index[label] ? label : index['t' + type] ? 't' + type : label === 'hp' ? 'tAE6C' : null;

// ---------- sprite palettes: the 9B1B pool ----------
// Sprite package word 0 is the pool index of its palette bank 0; part bank b
// uses pool entry base + b by default (the code showing a sprite may choose
// another, as menus do). The palette manager copies pool entries into OBJ
// banks: IWRAM 0x030051F0 holds the pool index per bank, 0x03004DC0 the
// shadow of OBJ palette RAM.
let _pool = null;
function spritePool() {
  return _pool ??= fetch('/api/res').then(r => r.json()).then(ix => res('t9B1B', ix.t9B1B[0][0])).then(b => {
    const n = le(b, 0);
    return { n, entry: i => i >= 0 && i < n ? Array.from({ length: 16 }, (_, k) => rgb(le(b, 4 + i * 32 + k * 2))) : null,
      // edits in this page (and, through Centaur, in a running game): raw BGR555 words
      raw: i => Array.from({ length: 16 }, (_, k) => le(b, 4 + i * 32 + k * 2)),
      set: (i, k, v) => { b[4 + i * 32 + k * 2] = v & 255; b[4 + i * 32 + k * 2 + 1] = v >> 8; } };
  });
}
// 256 colors for a package: bank b = pool entry base + b.
async function packageColors(pkgBytes, base = le(pkgBytes, 0)) {
  const pool = await spritePool(), grey = k => { const v = k * 17; return [v, v, v]; };
  return Array.from({ length: 256 }, (_, i) => (pool.entry(base + (i >> 4)) || null)?.[i & 15] ?? grey(i & 15));
}

// A thumbnail of a sprite's first frame ('spr' = CB05 package, 'big' = 98F5
// large sprite), in captured colors when the stage survey saw it.
let _learnedSpr = null, _bigSpr = null;
const learnedSprites = () => _learnedSpr ??= fetch('/api/learned').then(r => r.json()).then(l => l.sprites || {}).catch(() => ({}));
const bigSprites = () => _bigSpr ??= fetch('/api/res').then(r => r.json()).then(ix => res('t98F5', ix.t98F5[0][0])).then(parseBig);
// opt.pool draws a large sprite in another palette pool entry (a variant the
// code selects); opt.frame picks a frame of a sprite package.
async function spriteThumb(kind, hash, max = 64, opt = {}) {
  const L = await learnedSprites();
  let parts, colors;
  if (kind === 'big') {
    const big = await bigSprites(), i = big.recs.findIndex(r => r.hash === hash), f = i >= 0 && big.frames(i)[opt.frame ?? 0];
    if (!f) return null;
    colors = await packageColors(null, opt.pool ?? big.recs[i].pal);
    parts = big.parts(f);
  } else {
    const b = await res('tCB05', hash), pkg = parsePackage(b), k = opt.frame ?? pkg.anims[0]?.keys[0]?.frame ?? 0;
    if (!pkg.frames[k]) return null;
    colors = await packageColors(b); parts = pkg.parts(pkg.frames[k]);
  }
  const img = compose(parts, colors);
  return img && fitCanvas(toCanvas(img), max);
}

// ---------- GBA screen state from a capture (pal/vram/oam/io .bin) ----------
// One OAM entry drawn from VRAM, as an ImageData (affine entries unrotated).
function oamImage(cap, e) {
  const img = new ImageData(e.w, e.h), obj1d = !!(le(cap.io, 0) & 0x40);
  const tw = e.w / 8, th = e.h / 8;
  for (let ty = 0; ty < th; ty++) for (let tx = 0; tx < tw; tx++) {
    const dx = e.hf ? (tw - 1 - tx) * 8 : tx * 8, dy = e.vf ? (th - 1 - ty) * 8 : ty * 8;
    if (e.bpp8) {
      const t = e.tile + (obj1d ? (ty * tw + tx) * 2 : ty * 32 + tx * 2);
      tile8(img, cap.vram, 0x10000 + (t & 0x3FF) * 32, dx, dy, cap.objColors, e.hf, e.vf);
    } else {
      const t = e.tile + (obj1d ? ty * tw + tx : ty * 32 + tx);
      tile(img, cap.vram, 0x10000 + (t & 0x3FF) * 32, dx, dy, cap.objColors, e.bank, e.hf, e.vf);
    }
  }
  return img;
}
function parseOam(oam) {
  const out = [];
  for (let i = 0; i < 128; i++) {
    const a0 = le(oam, i * 8), a1 = le(oam, i * 8 + 2), a2 = le(oam, i * 8 + 4);
    const affine = !!(a0 & 0x100);
    if (!affine && (a0 & 0x200)) continue;  // hidden
    const [w, h] = SIZES[a0 >> 14][a1 >> 14];
    let y = a0 & 0xFF, x = a1 & 0x1FF;
    if (y >= 160) y -= 256;
    if (x >= 256) x -= 512;
    const dbl = affine && (a0 & 0x200);
    if (y + (dbl ? 2 * h : h) <= 0 || y >= 160 || x + w <= 0 || x >= 240) continue;
    out.push({ oam: i, x: dbl ? x + w / 2 : x, y: dbl ? y + h / 2 : y, w, h, affine, tile: a2 & 0x3FF, bank: a2 >> 12, prio: (a2 >> 10) & 3,
      bpp8: !!(a0 & 0x2000), hf: !affine && !!(a1 & 0x1000), vf: !affine && !!(a1 & 0x2000), mode: (a0 >> 10) & 3 });
  }
  return out;
}
// A text-mode BG layer (n = 0..3) as an ImageData of its whole map.
function bgLayer(cap, n) {
  const cnt = le(cap.io, 8 + n * 2), cb = ((cnt >> 2) & 3) * 0x4000, sb = ((cnt >> 8) & 31) * 0x800, bpp8 = !!(cnt & 0x80), size = cnt >> 14;
  const W = size & 1 ? 64 : 32, H = size & 2 ? 64 : 32;
  const img = new ImageData(W * 8, H * 8);
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    const blk = (x >> 5) + (y >> 5) * (W >> 5), e = le(cap.vram, sb + blk * 0x800 + ((y & 31) * 32 + (x & 31)) * 2);
    const t = e & 0x3FF, hf = !!(e & 0x400), vf = !!(e & 0x800);
    if (bpp8) { const o = cb + t * 64; if (o + 64 <= 0x10000) tile8(img, cap.vram, o, x * 8, y * 8, cap.bgColors, hf, vf); }
    else { const o = cb + t * 32; if (o + 32 <= 0x10000) tile(img, cap.vram, o, x * 8, y * 8, cap.bgColors, e >> 12, hf, vf); }
  }
  return { img, cnt, prio: cnt & 3, cb, sb, W, H, bpp8 };
}
async function loadCapture(name) {
  const f = n => fetch(`/api/live/file/captures/${encodeURIComponent(name)}/${n}`).then(r => r.ok ? r.arrayBuffer() : new ArrayBuffer(0)).then(b => new Uint8Array(b));
  const [pal, vram, oam, io, iwram] = await Promise.all(['pal.bin', 'vram.bin', 'oam.bin', 'io.bin', 'iwram.bin'].map(f));
  // pool index per OBJ bank (high bit set: not a pool entry)
  const objPool = iwram.length >= 0x5210 ? Array.from({ length: 16 }, (_, b) => le(iwram, 0x51F0 + b * 2)) : [];
  return { name, pal, vram, oam, io, objPool, bgColors: palFromBytes(pal, 0), objColors: palFromBytes(pal, 0x200) };
}

// Up/down arrows move through a list (outside text fields): the row matching
// `onSel` is the current one; the next/previous row is clicked.
function listKeys(listEl, rowSel, onSel = '.on') {
  document.addEventListener('keydown', e => {
    if (e.key !== 'ArrowDown' && e.key !== 'ArrowUp') return;
    if (e.target.closest && e.target.closest('input, textarea, select')) return;
    const rows = [...listEl().querySelectorAll(rowSel)];
    if (!rows.length) return;
    const i = rows.findIndex(r => r.matches(onSel));
    const n = rows[Math.max(0, Math.min(rows.length - 1, i < 0 ? 0 : i + (e.key === 'ArrowDown' ? 1 : -1)))];
    if (n && n !== rows[i]) { e.preventDefault(); n.click(); n.scrollIntoView({ block: 'nearest' }); }
  });
}
