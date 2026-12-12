/* global $, studioHeader, esc, peekLink, stringLink */
import { cellInfo, changes, clamp, copy, place, presets, project, resize, resultTime, same, score, stroke } from './bike-model.mjs';

studioHeader();

const track = $('track'), overview = $('overview');
const selections = new Map();
let catalog, info, source, art, objects, report, drag, hover, pending;
let x0 = 0, zoom = 2, selected = null, tab = 'pieces', brush, kind = 2, tool = 'pan';
let undo = [], redo = [], space = false, loading = true, version = 0;
let scheduled = false, saveTimeout;
const draftKey = id => 'bike-v1:' + id;
const fmt = x => Number(x).toLocaleString('en-US');
const hex = x => x.toString(16).toUpperCase().padStart(8, '0');
const span = () => track.width / zoom;
const active = () => drag?.next || source;
const coord = (x, y, data = active()) => cellInfo(data, info.terrain, x, y);
const effect = obj => obj.restores ? '+' + obj.contact + ' ' + obj.restores + ' base' : obj.hp + ' HP · ' + obj.contact + ' contact';
const artURL = (id, night) => '/api/bike/' + id + (night ? '/night.png' : '/day.png');

function problem(message = '') {
  $('problem').textContent = message;
  $('problem').hidden = !message;
}

async function ask(url, source) {
  const resp = await fetch(url, source ? {
    method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(source),
  } : {});
  const data = await resp.json();
  if (!resp.ok) throw new Error(data.error || 'Course request failed');
  return data;
}

async function image(url) {
  const img = new Image();
  img.src = url;
  await img.decode();
  return img;
}

function store() {
  if (!source || loading) return;
  const data = { source, x0, selected, zoom, night: $('night').checked, tab, kind, brush, tool };
  selections.set(source.id, { ...data, undo, redo });
  try {
    sessionStorage.setItem(draftKey(source.id), JSON.stringify(data));
  } catch {
    $('saveNote').textContent = 'Storage unavailable. Export before leaving this tab.';
  }
}

function soon() {
  clearTimeout(saveTimeout);
  saveTimeout = setTimeout(store, 150);
}

function restore(id) {
  if (selections.has(id)) return selections.get(id);
  try {
    const data = JSON.parse(sessionStorage.getItem(draftKey(id)));
    if (data?.source?.id === id) return data;
  } catch { /* A clean initial view still works without storage. */ }
  return null;
}

function busy(on) {
  loading = on;
  if (on) {
    $('status').removeAttribute('data-ok');
    $('status').textContent = 'Loading course…';
  }
  $('loading').hidden = !on;
  $('workspace').hidden = on;
  for (const id of ['course', 'open', 'ride', 'export', 'preset']) $(id).disabled = on;
  $('undo').disabled = on || !undo.length;
  $('redo').disabled = on || !redo.length;
}

async function load(id, imported = null) {
  store();
  busy(true);
  problem();
  clearTimeout(pending);
  const rev = ++version;
  try {
    const saved = restore(id);
    const row = await ask('/api/bike/' + id);
    let draft = saved?.source || row.source;
    if (draft !== row.source) {
      try { await ask('/api/bike', draft); }
      catch { draft = row.source; problem('An old draft failed validation. The original course is open.'); }
    }
    const night = row.night && !!saved?.night;
    const sheet = await image(artURL(id, night));
    if (rev !== version) return;
    info = row;
    art = sheet;
    source = { ...draft, target: draft.target ?? row.target };
    undo = saved?.undo || [];
    redo = saved?.redo || [];
    selected = source.events[saved?.selected] ? saved.selected : null;
    tab = saved?.tab || 'pieces';
    kind = saved?.kind ?? 2;
    tool = saved?.tool || 'pan';
    brush = saved?.brush || presets(info.bank)[1];
    zoom = saved?.zoom || 2;
    hover = drag = null;
    $('course').value = id;
    $('night').checked = !!night;
    $('nightWrap').hidden = !row.night;
    $('resize').disabled = id === 2218;
    $('resize').title = id === 2218 ? 'The scripted chase needs its original length' : '';
    $('links').innerHTML = stringLink(info.descriptionText, info.description || 'Course description') +
      '<br>Setup ' + peekLink('/scripts#' + info.setup, info.setup) +
      ' · Entry ' + peekLink('/scripts#' + info.entry, info.entry) +
      '<br>Bank ' + info.bank + ' · Layout ' + id + ' · Objects ' + (id - 1);
    $('launchInfo').textContent = info.scripts.length ?
      'Enter through 6322. Overrides ' + info.scripts.map(s => s.id).join(' and ') + ' for this trial.' :
      'Enter the story chase through 6322.';
    const u = new URL(location.href);
    u.searchParams.set('id', id);
    history.replaceState(null, '', u);
    busy(false);
    fit();
    const anchor = source.columns.findIndex(c => c >= (info.bank === 'A' ? 6 : 4));
    pan(saved?.x0 ?? Math.max(0, (anchor + 2) * 32 - span() / 2));
    choose(tool, tab);
    if (imported) apply({ ...imported, target: imported.target ?? row.target }, null);
    refresh();
  } catch (err) {
    problem(err.message);
    $('loading').hidden = true;
    if (source) {
      busy(false);
      $('course').value = source.id;
      refresh();
    }
  }
}

function apply(next, index = selected) {
  if (!same(source, next)) {
    undo.push({ source, selected });
    if (undo.length > 100) undo.shift();
    redo = [];
    source = next;
  }
  selected = index;
  pan(x0);
  refresh();
}

function step(from, to) {
  if (!from.length || drag) return;
  to.push({ source, selected });
  ({ source, selected } = from.pop());
  pan(x0);
  refresh();
}

function refresh() {
  const rev = ++version;
  const { pages, objects, reordered } = changes(info.source, source);
  const targetChanged = source.target !== info.target;
  const changed = pages || objects || reordered || targetChanged;
  const resized = source.columns.length !== info.width;
  const preset = Object.values(catalog.presets).find(row => same(row.source, source));
  $('challenge').hidden = !preset;
  if (preset) $('challenge').innerHTML = '<b>' + esc(preset.name) + '</b>' + esc(preset.brief + ' ' + preset.hint);
  const cutoff = source.target - 1800;
  $('cutoff').textContent = cutoff <= 0 ? 'No positive time' : cutoff + ' ticks · ' + resultTime(cutoff);
  $('cutoff').title = 'Latest time with no recovery flashes';
  $('undo').disabled = !undo.length;
  $('redo').disabled = !redo.length;
  $('reset').disabled = !changed;
  $('status').textContent = 'Checking…';
  $('status').removeAttribute('data-ok');
  $('ride').disabled = $('export').disabled = true;
  $('warn').hidden = true;
  report = null;
  inspector();
  store();
  draw();
  clearTimeout(pending);
  pending = setTimeout(async () => {
    try {
      const plan = await ask('/api/bike', source);
      if (rev !== version) return;
      report = plan;
      $('ride').disabled = $('export').disabled = false;
      $('status').textContent = resized ?
        [source.columns.length + ' columns', source.events.length + ' objects', targetChanged && 'custom timing'].filter(Boolean).join(' · ') : changed ?
        [pages && (pages + ' column' + (pages === 1 ? '' : 's')), objects && (objects + ' object' + (objects === 1 ? '' : 's')),
          reordered && 'order', targetChanged && 'timing'].filter(Boolean).join(' · ') + ' changed' : 'Original course';
      $('status').setAttribute('data-ok', '');
      const warnings = plan.warnings[info.id];
      $('warn').hidden = !warnings.length;
      $('warn').textContent = warnings.join(' ');
    } catch (err) {
      if (rev !== version) return;
      $('status').textContent = 'Check edits';
      problem(err.message);
    }
  }, 75);
}

function inspector() {
  const list = source.events;
  const index = selected;
  const obj = list[index];
  $('count').textContent = '· ' + list.length;
  $('events').replaceChildren(new Option('Locate an object…', ''));
  [...list.keys()].sort((i, j) => list[i].x - list[j].x).forEach(i => {
    const e = list[i];
    $('events').add(new Option('X ' + e.x + ' · Y ' + e.y + ' · ' + catalog.kinds[e.kind].name, i));
  });
  $('events').value = index ?? '';
  $('events').disabled = $('prev').disabled = $('next').disabled = !list.length;
  $('selected').hidden = !obj;
  $('none').hidden = !!obj;
  if (obj) {
    $('kind').value = obj.kind;
    $('x').value = obj.x;
    $('x').max = 4 * (source.columns.length - catalog.tail) - 1;
    $('y').value = obj.y;
    $('effect').textContent = effect(catalog.kinds[obj.kind]);
    const pos = coord(obj.x, obj.y);
    $('position').textContent = pos.surface + ' · column ' + pos.col + ' · page ' + pos.page + ' · height ' + pos.height + ' px';
    const ctx = $('sprite').getContext('2d');
    ctx.clearRect(0, 0, 48, 64);
    ctx.drawImage(objects, 48 * obj.kind, 0, 48, 64, 0, 0, 48, 64);
  }
  const count = list.filter(o => o.kind === 2 || o.kind === 3).length;
  $('capacity').innerHTML = [['Obstacles', list.length - count, 48], ['Orbs', count, 16]].map(([name, n, max]) =>
    '<div class="usage">' + name + '<meter value="' + n + '" max="' + max + '"></meter><span>' + n + ' / ' + max + '</span></div>').join('');
}

function select(index, center = false) {
  selected = index;
  if (center && source.events[index]) pan(source.events[index].x * 8 - span() / 2);
  inspector();
  draw();
  store();
}

function jump(dir) {
  const order = [...$('events').options].slice(1).map(o => +o.value);
  if (!order.length) return;
  const i = selected === null ? (dir > 0 ? -1 : 0) : order.indexOf(selected);
  select(order[(i + dir + order.length) % order.length], true);
}

function update(obj, index = selected) {
  try {
    problem();
    const next = place(source, index, obj);
    apply(next, index ?? next.events.length - 1);
  } catch (err) { inspector(); problem(err.message); }
}

function erase() {
  if (selected === null) return;
  const next = copy(source);
  next.events.splice(selected, 1);
  apply(next, null);
}

function choose(mode, view) {
  tool = mode;
  tab = view;
  for (const b of $('tools').children) b.setAttribute('aria-pressed', b.dataset.tool === tool);
  for (const b of $('tabs').children) b.setAttribute('aria-pressed', b.dataset.tab === tab);
  track.classList.toggle('brush', mode !== 'pan');
  const hints = {
    pan: 'Drag the road to move, or choose a brush.',
    paint: 'Drag to extend a piece. Right-click to pick a column.',
    pick: 'Click the column you want to copy.',
    object: 'Click the road to place. Drag a sprite to move it.',
  };
  $('hint').textContent = hints[mode];
  palette();
  draw();
  soon();
}

function palette() {
  const container = $('palette');
  container.replaceChildren();
  function button(name, w, h, on, data) {
    const btn = document.createElement('button');
    const icon = document.createElement('canvas');
    icon.width = w;
    icon.height = h;
    btn.append(icon, name);
    btn.setAttribute('aria-pressed', on);
    Object.assign(btn.dataset, data);
    container.append(btn);
    const ctx = icon.getContext('2d');
    ctx.imageSmoothingEnabled = false;
    return { btn, ctx };
  }
  if (tab === 'objects') {
    catalog.kinds.forEach((obj, i) => {
      const { btn, ctx } = button(obj.name, 48, 64, tool === 'object' && kind === i, { kind: i });
      btn.title = effect(obj);
      ctx.drawImage(objects, 48 * i, 0, 48, 64, 0, 0, 48, 64);
      btn.onclick = () => { kind = i; choose('object', 'objects'); };
    });
  } else {
    const pieces = tab === 'pieces';
    const stamps = pieces ? presets(info.bank) :
      info.terrain.map((_, page) => ({ name: String(page), pages: [page] })).filter(s => s.pages[0] !== catalog.finish);
    for (const item of stamps) {
      const pages = item.pages;
      const selected = tool === 'paint' && same(brush.pages, pages);
      const { btn, ctx } = button(item.name, pages.length * 32, 64, selected, pieces ? {} : { page: pages[0] });
      pages.forEach((page, i) => ctx.drawImage(art, 32 * page, 96, 32, 64, i * 32, 0, 32, 64));
      btn.title = 'Page' + (pages.length > 1 ? 's ' : ' ') + pages.join(', ');
      btn.onclick = () => { brush = item; choose('paint', tab); };
    }
  }
}

function fit() {
  if (loading) return;
  track.width = Math.max(1, track.clientWidth);
  track.height = 160 * zoom;
  overview.width = Math.max(1, overview.clientWidth);
  overview.height = 44;
  $('zoom').textContent = zoom + '×';
  $('less').disabled = zoom <= 1;
  $('more').disabled = zoom >= 4;
  pan(x0);
}

function pan(x) {
  x0 = clamp(Math.round(x), 0, Math.max(0, source.columns.length * 32 - span()));
  draw();
  soon();
}

function magnify(by) {
  const center = x0 + span() / 2;
  zoom = clamp(zoom + by, 1, 4);
  fit();
  pan(center - span() / 2);
}

const colors = { Ice: '#33b2e8', Dirt: '#bc6244', Finish: '#fedd67', Raised: '#57e4c0', Ramp: '#57e4c0', Road: '#7a819b' };

function map(data) {
  const ctx = overview.getContext('2d');
  const width = overview.width, scale = width / data.columns.length;
  ctx.clearRect(0, 0, width, 44);
  ctx.fillStyle = '#616276';
  ctx.fillRect(0, 12, width, 20);
  data.columns.forEach((page, i) => {
    const row = info.terrain[page];
    for (const [r, top] of [[0, 12], [7, 22]]) {
      if (row[r * 4] || row[r * 4 + 1]) {
        ctx.fillStyle = colors[coord(i * 4 + 1, 12 + r, data).surface];
        ctx.fillRect(i * scale, top, Math.max(1, scale + .4), 10);
      }
    }
  });
  for (const event of data.events) {
    ctx.fillStyle = ['#ffcab7', '#e4dbbe', '#ffb21a', '#6cf099', '#ffe12a'][event.kind];
    ctx.fillRect(Math.floor(event.x * scale / 4) - 1, event.y <= 16 ? 5 : 35, 3, 4);
  }
  const a = x0 * scale / 32, b = Math.min(width, a + span() * scale / 32);
  ctx.fillStyle = '#ffffff30';
  ctx.fillRect(a, 1, b - a, 42);
  ctx.strokeStyle = '#fff';
  ctx.lineWidth = 2;
  ctx.strokeRect(a + 1, 1, Math.max(2, b - a - 2), 42);
}

function draw() {
  if (loading || scheduled) return;
  scheduled = true;
  requestAnimationFrame(() => {
    scheduled = false;
    if (loading) return;
    const data = active();
    const ctx = track.getContext('2d');
    const sx = x => (x - x0) * zoom;
    const start = Math.floor(x0 / 32), end = Math.min(data.columns.length, Math.ceil((x0 + span()) / 32));
    ctx.imageSmoothingEnabled = false;
    ctx.fillStyle = '#21212b';
    ctx.fillRect(0, 0, track.width, track.height);
    const skyWidth = info.night ? 256 : 512;
    for (let x = -Math.floor(x0 / 4) % skyWidth; x < span(); x += skyWidth)
      ctx.drawImage(art, 0, 160, skyWidth, 160, x * zoom, 0, skyWidth * zoom, 160 * zoom);
    const preview = !drag && hover && !space && tool === 'paint' &&
      hover.col + brush.pages.length <= data.columns.length - catalog.tail;
    for (let col = start; col < end; col++) {
      const left = sx(col * 32), w = 32 * zoom;
      const ghost = preview && brush.pages[col - hover.col] !== undefined;
      const page = ghost ? brush.pages[col - hover.col] : data.columns[col];
      ctx.drawImage(art, page * 32, 0, 32, 160, left, 0, w, 160 * zoom);
      if (ghost) {
        ctx.fillStyle = '#fff5bd44';
        ctx.fillRect(left, 0, w, 160 * zoom);
      }
      if ($('grid').checked || $('cells').checked) {
        ctx.fillStyle = '#17172080';
        ctx.fillRect(left, 0, 1, 160 * zoom);
        const cell = 8 * zoom;
        for (let r = 0; r < 8; r++) for (let k = 0; k < 4; k++) {
          const x = left + k * cell, y = (96 + r * 8) * zoom;
          const spot = coord(col * 4 + k, r + 12, data);
          if ($('cells').checked && spot.bits) {
            ctx.fillStyle = colors[spot.surface] + 'ac';
            ctx.fillRect(x, y, cell, cell);
          }
          ctx.strokeStyle = '#20203340';
          ctx.strokeRect(x + .5, y + .5, cell, cell);
        }
      }
    }
    function sprite(obj, focus, ghost = false) {
      const { px, py } = coord(obj.x, obj.y, data);
      const x = sx(px), y = py * zoom;
      if (x < -24 * zoom || x > track.width + 24 * zoom) return;
      ctx.globalAlpha = ghost ? .63 : 1;
      ctx.drawImage(objects, obj.kind * 48, 0, 48, 64, x - 24 * zoom, y - 64 * zoom, 48 * zoom, 64 * zoom);
      ctx.globalAlpha = 1;
      if (focus || ghost) {
        const h = [56, 32, 16, 16, 56][obj.kind], w = [36, 28, 16, 16, 36][obj.kind];
        const rect = [x - (w / 2 + 1) * zoom, y - (h + 1) * zoom, (w + 2) * zoom, h * zoom];
        ctx.lineWidth = 4;
        ctx.strokeStyle = '#22202a';
        ctx.strokeRect(...rect);
        ctx.lineWidth = 2;
        ctx.strokeStyle = '#ffdb66';
        ctx.strokeRect(...rect);
        ctx.lineWidth = 1;
      }
    }
    const activeIndex = drag?.type === 'object' ? drag.index ?? source.events.length : selected;
    data.events.forEach((obj, i) => sprite(obj, i === activeIndex));
    if (!drag && hover && !space && tool === 'object' && hover.valid) sprite({ x: hover.x, y: hover.y, kind }, false, true);
    ctx.fillStyle = '#181a28b8';
    ctx.fillRect(0, 0, track.width, 21);
    ctx.font = '11px ui-monospace, monospace';
    ctx.fillStyle = '#f0e9dc';
    for (let i = start; i < end; i++) {
      const x = sx(i * 32);
      if (zoom > 1 || !(i % 2)) ctx.fillText(i, x + 5, 14);
      ctx.fillRect(x, 15, 1, 6);
    }
    $('location').textContent = 'Columns ' + start + '–' + (end - 1) + ' / ' + data.columns.length;
    const note = hover && hover.col < data.columns.length && coord(hover.x, hover.y, data);
    $('readout').textContent = note ? note.surface + ' · page ' + note.page + ' · ' + note.height + ' px high' : fmt(data.columns.length * 32) + ' px';
    $('tip').hidden = !note || !!space || drag?.type === 'pan';
    if (note) $('tip').textContent = 'X ' + hover.x + '  Y ' + hover.y + '   ·   column ' + note.col;
    map(data);
  });
}

function point(event) {
  const rect = track.getBoundingClientRect();
  const world = x0 + (event.clientX - rect.left) / zoom;
  const screen = (event.clientY - rect.top) / zoom;
  const last = source.columns.length * 4 - 1;
  const x = clamp(Math.round(world / 8), 0, last);
  const col = clamp(Math.floor(world / 32), 0, source.columns.length - 1);
  let y = 12;
  for (let row = 13; row <= 20; row++) {
    if (Math.abs(coord(x, row).py - screen) < Math.abs(coord(x, y).py - screen)) y = row;
  }
  const valid = x < (source.columns.length - catalog.tail) * 4 && screen >= coord(x, 12).py - 5;
  return { x, y, world, screen, col, valid };
}

function hit(pos) {
  for (let i = source.events.length - 1; i >= 0; i--) {
    const obj = source.events[i];
    const { px, py } = coord(obj.x, obj.y);
    if (Math.abs(pos.world - px) <= [18, 14, 8, 8, 18][obj.kind] &&
        py - pos.screen >= -3 && py - pos.screen <= [56, 32, 16, 16, 56][obj.kind]) return i;
  }
  return null;
}

function pick(col) {
  const page = source.columns[col];
  if (page === catalog.finish) return problem('The stripe is the finish trigger. Resize to move it.');
  brush = { name: String(page), pages: [page] };
  choose('paint', 'pages');
}

function move(event) {
  hover = point(event);
  if (drag && drag.id === event.pointerId) {
    const dx = event.clientX - drag.fromX;
    const dy = event.clientY - drag.fromY;
    if (drag.type === 'pan') pan(drag.left - dx / zoom);
    else if (drag.type === 'object') {
      const obj = drag.obj;
      const x = clamp(obj.x + Math.round(dx / (zoom * 8)), 0, (source.columns.length - catalog.tail) * 4 - 1);
      const y = clamp(obj.y + Math.round(dy / (zoom * 8)), 12, 20);
      drag.next = place(source, drag.index, { ...obj, x, y });
      hover = { ...hover, x, y };
    } else if (drag.type === 'paint') {
      try {
        drag.next = stroke(source, drag.col, hover.col, brush, catalog.tail);
        problem();
      } catch (err) {
        drag.next = null;
        problem(err.message);
      }
    }
  }
  draw();
}

track.oncontextmenu = e => e.preventDefault();
track.onpointerdown = e => {
  if (drag || loading) return;
  const pos = point(e);
  problem();
  if (e.button === 2 || (tool === 'pick' && !space)) return pick(pos.col);
  if (tool === 'paint' && !space && e.button === 0 && pos.col >= source.columns.length - catalog.tail)
    return problem('Use Resize to move the finish.');
  const index = hit(pos);
  const type = space || e.button === 1 ? 'pan' : tool === 'paint' ? 'paint' : index !== null ? 'object' : tool;
  if (type === 'object' && index === null && !pos.valid) return problem('Place objects on the road before the finish.');
  track.setPointerCapture(e.pointerId);
  const obj = source.events[index] || { x: pos.x, y: pos.y, kind };
  try {
    if (type === 'object') {
      place(source, index, obj);
    }
    drag = { id: e.pointerId, left: x0, col: pos.col, fromX: e.clientX, fromY: e.clientY, type, index, obj };
    move(e);
  } catch (err) { problem(err.message); }
};
track.onpointermove = move;
track.onpointerup = e => {
  if (!drag || e.pointerId !== drag.id) return;
  move(e);
  const { next, type, index } = drag;
  drag = null;
  if (next) apply(next, type === 'object' ? index ?? source.events.length : selected);
  else if (type === 'pan') store();
  track.releasePointerCapture(e.pointerId);
  draw();
};
track.onlostpointercapture = track.onpointercancel = () => {
  if (!drag) return;
  drag = null;
  if (!source.events[selected]) selected = null;
  inspector();
  draw();
};
track.onpointerleave = () => { if (!drag) { hover = null; draw(); } };
track.addEventListener('wheel', e => {
  if (e.ctrlKey || drag) return;
  e.preventDefault();
  pan(x0 + (Math.abs(e.deltaX) > Math.abs(e.deltaY) ? e.deltaX : e.deltaY) * (e.deltaMode === 1 ? 32 : 1));
  hover = point(e);
}, { passive: false });

function scrub(e) {
  const rect = overview.getBoundingClientRect();
  pan((e.clientX - rect.left) * source.columns.length * 32 / rect.width - span() / 2);
}
overview.onpointerdown = e => { overview.setPointerCapture(e.pointerId); scrub(e); };
overview.onpointermove = e => { if (overview.hasPointerCapture(e.pointerId)) scrub(e); };

$('course').onchange = () => load(+$('course').value);
$('undo').onclick = () => step(undo, redo);
$('redo').onclick = () => step(redo, undo);
$('less').onclick = () => magnify(-1);
$('more').onclick = () => magnify(1);
$('home').onclick = () => pan(0);
$('end').onclick = () => pan(source.columns.length * 32);
$('night').onchange = async () => {
  const key = info.id, night = $('night').checked;
  try {
    const sheet = await image(artURL(key, night));
    if (info.id !== key || $('night').checked !== night) return;
    art = sheet;
    palette();
    draw();
    store();
  } catch (err) { $('night').checked = !night; problem(err.message); }
};
$('cells').onchange = $('grid').onchange = draw;
$('events').onchange = () => select($('events').value === '' ? null : +$('events').value, true);
$('prev').onclick = () => jump(-1);
$('next').onclick = () => jump(1);
$('focus').onclick = () => select(selected, true);
$('duplicate').onclick = () => {
  const obj = source.events[selected];
  const x = obj.x + 5 < (source.columns.length - catalog.tail) * 4 ? obj.x + 5 : obj.x - 5;
  update({ ...obj, x }, null);
  select(selected, true);
};
$('delete').onclick = erase;
for (const id of ['kind', 'x', 'y']) $(id).onchange = () => {
  if ($(id).value === '' || !$(id).checkValidity()) { inspector(); return; }
  update({ ...source.events[selected], [id]: +$(id).value });
  select(selected, true);
};
for (const b of $('tools').children) b.onclick = () => {
  const mode = b.dataset.tool;
  choose(mode, mode === 'object' ? 'objects' : mode === 'paint' && tab === 'objects' ? 'pieces' : tab);
};
for (const b of $('tabs').children) b.onclick = () => {
  const view = b.dataset.tab;
  choose(view === 'objects' ? 'object' : 'paint', view);
};

window.addEventListener('keydown', e => {
  if (loading || drag || e.defaultPrevented || document.querySelector('dialog[open], #gsearchbox:not([hidden]) input:focus') ||
      e.target.closest('input, select, textarea, [contenteditable]')) return;
  const key = e.key.toLowerCase();
  if (e.metaKey || e.ctrlKey) {
    if (key === 'z') {
      e.preventDefault();
      if (e.shiftKey) step(redo, undo); else step(undo, redo);
    }
    return;
  }
  if (key === ' ' && !e.target.closest('button:focus-visible')) { space = true; draw(); }
  else if (key === 'home') $('home').click();
  else if (key === 'end') $('end').click();
  else if (key === 'arrowleft') pan(x0 - (e.shiftKey ? 256 : 32));
  else if (key === 'arrowright') pan(x0 + (e.shiftKey ? 256 : 32));
  else if (key === 'delete' || key === 'backspace') erase();
  else if (key === '[') jump(-1);
  else if (key === ']') jump(1);
  else if (key === 'escape') choose('pan', tab);
  else {
    const mode = { v: 'pan', b: 'paint', o: 'object', i: 'pick' }[key];
    if (!mode) return;
    $('tools').querySelector('[data-tool=' + mode + ']').click();
  }
  e.preventDefault();
});
window.addEventListener('keyup', e => { if (e.key === ' ') { space = false; draw(); } });
window.addEventListener('blur', () => { space = false; draw(); });
window.addEventListener('pagehide', store);
new ResizeObserver(fit).observe($('viewport'));

$('preset').onclick = () => $('challenges').showModal();

function updateTiming() {
  $('applyTime').disabled = !$('timingForm').checkValidity();
  if ($('applyTime').disabled) {
    $('rank').textContent = 'Enter valid whole numbers.';
    return;
  }
  const target = $('target').valueAsNumber;
  const ticks = $('elapsed').valueAsNumber;
  const result = score(target, ticks, $('recoveries').valueAsNumber);
  $('timingHint').textContent = target <= 1800 ? 'Rank S requires a target above 1,800 ticks.' :
    'Rank S by ' + resultTime(target - 1800) + ' with no recovery flashes. This sets the target for the whole route.';
  $('rank').textContent = resultTime(ticks) + ' · ' + result.time + ' + ' + result.bonus + ' = ' + result.total + ' · rank ' + result.rank;
}

$('timing').onclick = () => {
  $('timingSource').textContent = 'Result slot ' + info.slot + ' · entry 2370 · original target ' + info.target +
    (info.slot === 5 ? ' · shared by 2203 and 2218' : '');
  $('target').value = source.target;
  $('sLimit').value = source.target > 1800 ? source.target - 1800 : '';
  $('elapsed').value = Math.max(1, source.target - 1800);
  $('recoveries').value = 0;
  updateTiming();
  $('timingDialog').showModal();
};
$('sLimit').oninput = () => {
  if ($('sLimit').value !== '') $('target').value = $('sLimit').valueAsNumber + 1800;
  updateTiming();
};
$('target').oninput = () => {
  const v = $('target').valueAsNumber;
  $('sLimit').value = v > 1800 ? v - 1800 : '';
  updateTiming();
};
$('elapsed').oninput = $('recoveries').oninput = updateTiming;
$('timingForm').onsubmit = e => {
  e.preventDefault();
  $('timingDialog').close();
  apply({ ...source, target: $('target').valueAsNumber });
};

function resizeChoice() {
  const width = $('width').valueAsNumber;
  $('applyWidth').disabled = true;
  if (!$('width').checkValidity()) {
    $('resizeNote').textContent = 'Choose ' + catalog.minimum + ' to ' + catalog.maximum + ' columns.';
    return null;
  }
  try {
    const next = resize(source, width, catalog.tail, $('policy').value);
    const drop = source.events.length - next.events.length;
    $('resizeNote').textContent = fmt(width * 32) + ' px · finish at column ' + (width - catalog.tail) +
      (drop ? ' · removes ' + drop + ' objects' : '') + '. Scripted riders keep their original positions.';
    $('applyWidth').disabled = width === source.columns.length;
    return next;
  } catch (err) {
    $('resizeNote').textContent = err.message;
    return null;
  }
}
$('width').oninput = $('policy').onchange = resizeChoice;
$('resize').onclick = () => {
  $('width').value = source.columns.length;
  $('policy').value = 'keep';
  resizeChoice();
  $('lengthDialog').showModal();
};
$('lengthForm').onsubmit = e => {
  e.preventDefault();
  const next = resizeChoice();
  if (next) {
    $('lengthDialog').close();
    apply(next, null);
    pan(next.columns.length * 32);
  }
};
$('reset').onclick = () => { apply(info.source, null); problem(); };
$('help').onclick = () => $('instructions').showModal();
$('info').onclick = () => {
  const records = [...info.records, info.timing].map(r => '<code>' + r.id + ' · ' + hex(r.start) + '–' + hex(r.end) +
    ' · ' + (r.end - r.start) + ' B</code>').join('<br>');
  const plan = report?.changes.map(c => '<code>' + c.id + ' · ' + (c.redirected ? 'redirect' : 'in place') +
    ' · ' + hex(c.start) + ' · ' + c.size + ' B</code>').join('<br>');
  $('source').innerHTML = '<p>Original records, exclusive end<br>' + records + '</p>' +
    '<p>Course-only build<br>' + (plan || (report ? 'Unchanged' : 'Checking edits…')) + '</p>' +
    '<p>' + stringLink(info.nameText, info.name || 'Course name') + ' · ' +
    stringLink(3431, 'Controls') + ' · ' + stringLink(3450, 'Orbs') + ' · ' + stringLink(3455, 'Surfaces') + '</p>' +
    '<p>Setup ' + peekLink('/scripts#' + info.setup, info.setup) + ' · callers ' +
    info.callers.map(id => peekLink('/scripts#' + id, id)).join(', ') + '</p>' +
    '<p>' + peekLink('/atlas#actor:C52A', 'Terrain loader') + ' · ' +
    peekLink('/atlas#actor:E881', 'Bike controller') + ' · ' + peekLink('/scripts#6359', 'Route selection') + '</p>' +
    '<p>Test rides can place payloads at different addresses to keep earlier data intact.</p>';
  $('details').showModal();
};
for (const b of document.querySelectorAll('[data-close]')) b.onclick = () => b.closest('dialog').close();

function saveJSON(value, suffix) {
  const blob = new Blob([JSON.stringify(value, null, 2) + '\n'], { type: 'application/json' });
  const a = document.createElement('a');
  a.download = 'bike-' + source.id + suffix + '.json';
  a.href = URL.createObjectURL(blob);
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 1000);
  $('download').close();
}

$('export').onclick = () => $('download').showModal();
$('raw').onclick = () => saveJSON(source, '');
$('project').onclick = () => saveJSON(project(source), '-project');
$('trial').onclick = () => saveJSON(project(source, info.scripts), '-trial');
$('open').onclick = () => $('file').click();
$('file').onchange = async () => {
  const file = $('file').files[0];
  $('file').value = '';
  if (!file) return;
  try {
    if (file.size > 65536) throw new Error('Choose a single course under 64 KiB.');
    const data = JSON.parse(await file.text());
    const next = data?.version === 1 && data.courses?.length === 1 ? data.courses[0] : data;
    if (!next || typeof next !== 'object') throw new Error('This file needs one course.');
    await ask('/api/bike', next);
    await load(next.id, next);
    if (data.scripts?.length) problem('Imported the course only. Test ride generates its own entrance.');
  } catch (err) { problem('Import failed. ' + err.message); }
};
$('ride').onclick = () => {
  try {
    store();
    const key = crypto.randomUUID();
    sessionStorage.setItem('play-project:' + key, JSON.stringify(project(source, info.scripts)));
    location.assign('/play?project=' + key);
  } catch (err) { problem('Could not start a ride. ' + err.message); }
};

async function start() {
  [catalog, objects] = await Promise.all([ask('/api/bike'), image('/api/bike/objects.png')]);
  const id = Number(new URLSearchParams(location.search).get('id'));
  $('course').replaceChildren();
  const ordered = catalog.courses.slice().sort((a, b) => b.active - a.active || a.slot - b.slot);
  ordered.forEach(row => {
    const name = row.name ? row.name.replace(/[A-Z][A-Z]+/g, w => w[0] + w.slice(1).toLowerCase()) : 'Layout ' + row.id;
    const label = row.active ? name : 'Inactive variant';
    $('course').add(new Option(String(row.slot + 1).padStart(2, '0') + ' · ' + label + ' / ' + row.id, row.id));
  });
  catalog.kinds.forEach((obj, i) => $('kind').add(new Option(obj.name, i)));
  for (const [name, preset] of Object.entries(catalog.presets)) {
    const row = document.createElement('div');
    row.className = 'export-row';
    row.innerHTML = '<div><b>' + esc(preset.name) + '</b><p>' + esc(preset.brief) + '</p>' +
      '<small>' + preset.source.columns.length + ' columns · ' + preset.source.events.length +
      ' objects · rank S by ' + resultTime(preset.source.target - 1800) + '</small></div>';
    const btn = document.createElement('button');
    btn.className = 'primary';
    btn.dataset.preset = name;
    btn.textContent = 'Load';
    btn.onclick = async () => {
      $('challenges').close();
      await load(preset.source.id, preset.source);
      if (!source || !same(source, preset.source)) return;
      choose('pan', 'pieces');
      pan(preset.source.events[0].x * 8 - span() / 4);
      store();
    };
    row.append(btn);
    $('presets').append(row);
  }
  await load(catalog.courses.some(r => r.id === id) ? id : catalog.courses[0].id);
}
start().catch(err => { problem('Could not open the editor. ' + err.message); $('loading').hidden = true; });
