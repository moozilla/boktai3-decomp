import { loadMap, paint, displaced, color, movable, patrol, nearest } from './map.mjs';
import { changedLines } from './placement.mjs';

const $ = id => document.getElementById(id);
const words = s => String(s).replaceAll('_', ' ');
const title = s => words(s).replace(/^./, ch => ch.toUpperCase());
const matches = (s, q) => s.toLowerCase().includes(String(q || '').trim().toLowerCase());
const hex = n => Number(n).toString(16).toUpperCase().padStart(4, '0');
export function describeEffect(e) {
  if (e.kind === 'registry') {
    const label = 'Actor ' + hex(e.name);
    if (e.linked) return label + ' joined the room with ' + e.health + ' HP and awards ' + e.experience + ' XP.';
    if (e.blocked === 'recorded' && e.record)
      return label + ' was skipped. This save still records its defeat here (' + e.record.ticks + ' ticks left).';
    if (e.blocked === 'already present') return label + ' was skipped because another actor has this ID.';
    return label + ' could not enter the room (' + e.blocked + ').';
  }
  if (e.position) {
    const p = e.position;
    return title(e.kind) + ' created at X ' + p.x + ', Y ' + p.y + ', Z ' + p.z + (e.flip ? ', flipped.' : '.');
  }
  return title(e.kind) + ' created.';
}
const draggable = s => movable(s) || patrol(s);
const objectKey = s => s.id + '/' + s.address;
const element = (tag, text = '') => Object.assign(document.createElement(tag), { textContent: text });

const testNames = { moved: 'Can move', player: 'Player', scene: 'Scene loaded',
  caller: 'Via script', redirect: 'Redirect', stopped: 'Stopped', timeout: 'Timed out' };

// A room link identifies an original entrance, never a private save, edit or running instance.
export function entranceLink(scene, entry) {
  return '/play?' + new URLSearchParams({ room: scene, entrance: entry });
}
export function linkedRoom(params, scenes) {
  const id = params.get('room'), entry = params.get('entrance');
  const room = /^\d{1,5}$/.test(id) && scenes.find(s => s.id === Number(id));
  if (!room) throw new Error('No such room. Choose a room from the list.');
  if (entry === null) return { id: room.id };
  const match = room.entrances.find(e => String(e.id) === entry);
  if (!match) throw new Error('This entrance is not available for room ' + room.id + '.');
  return { id: room.id, entry: match.id };
}

function starts(row, info) {
  return (row.entrances || []).map(e => ({ ...e, link: entranceLink(row.id, e.id), test: info.trials?.[row.id]?.[e.id] }));
}
function thumbnail(row) {
  const available = row.entrances.filter(e => e.test?.image && e.test.status !== 'redirect');
  return available.find(e => e.test.status === 'moved') || available[0];
}

const landmarks = ['boss', 'item', 'character', 'switch', 'statue', 'floor_trap', 'enemy', 'crate', 'block',
  'light_fixture', 'mission_reward', 'gate', 'transition', 'interaction', 'path_object'];
function describeRoom(objects) {
  const labels = [];
  const data = Object.fromEntries(objects);
  for (const key of landmarks) for (const label of data[key] || []) {
    const name = label.replace(/^Place /, '').replace(/ · [0-9A-F]{4}$/, '').replace(/ by color$/, '');
    if (!name || (key === 'gate' && name.includes('object'))) continue;
    labels.push(name[0].toUpperCase() + name.slice(1));
  }
  if (!labels.length && data.door?.length) {
    const exits = new Set(data.door.map(name => name.replace(/^Door to /, '')));
    labels.push('Doors to ' + [...exits].join(', '));
  }
  if (!labels.length && data.entrance) labels.push(...data.entrance);
  return [...new Set(labels)];
}
export function findRooms(scenes, info, cmd) {
  const uses = new Map();
  for (const c of info.checkpoints) {
    if (!uses.has(c.scene)) uses.set(c.scene, []);
    uses.get(c.scene).push(c.name);
  }
  const hits = [];
  for (const row of scenes) {
    const routes = row.routes || [];
    if (cmd.arrivals && !routes.length) continue;
    const label = info.labels[row.id] || row.hint || {};
    const objects = Object.entries(row.objects).filter(([k]) => !cmd.kind || k === cmd.kind);
    if (!objects.length && cmd.kind) continue;
    const entrances = starts(row, info);
    if (cmd.movement && !entrances.some(e => e.test?.status === 'moved')) continue;
    const keys = [row.id, ...entrances.map(e => e.label || ''), ...routes.map(r => r.key), label.place || '', label.label || '', ...objects.flatMap(([k, names]) => [words(k), ...names])];
    const terms = String(cmd.search || '').trim().split(/\s+/);
    if (!terms.every(q => matches(keys.join(' '), q))) continue;
    const saves = uses.get(row.id) || [];
    const labels = describeRoom(objects);
    const evidence = labels.filter(name => terms.some(q => q && matches(name, q)));
    hits.push({ scene: row.id, place: label.place, label: label.label, confidence: label.confidence, saves, entrances, routes,
      examples: (evidence.length ? evidence : labels.length ? labels : objects.flatMap(([, names]) => names)).slice(0, 7) });
  }
  const number = String(cmd.search || '').trim();
  if (/^\d+$/.test(number)) hits.sort((a, b) =>
    Number(b.scene === Number(number)) - Number(a.scene === Number(number)));
  return hits;
}

export function createRooms({ api, session, scripts, execute, pane, select, info, toast }) {
  const output = $('floor'), scroll = $('plan-scroll');
  let room, map, directory, site, sharedSite, paths, serial = 0, placing = false, zoom = 1, showBoxes = false, pins = [];
  let visible = new Set(), drag, shift, destination, connecting = false;
  const defaultHint = $('room-hint').textContent;
  const selected = () => !$('room').hidden;
  const note = (s, bad = false) => {
    $('room-result').textContent = s;
    $('room-result').classList.toggle('bad', bad);
  };
  const run = f => async (...args) => {
    try { await f(...args); } catch (e) { note(e.message, true); toast(e.message, true); }
  };
  function link(text, callback) {
    const b = element('button', text);
    b.className = 'link';
    b.onclick = run(callback);
    return b;
  }
  async function index() {
    if (!directory) directory = await api('rooms', {});
    return directory;
  }
  function label(id) {
    const record = directory?.scenes.find(s => s.id === id);
    if (record?.entrances?.length === 1 && record.entrances[0].label) return record.entrances[0].label + ' · ' + id;
    const row = info().labels[id] || record?.hint;
    return row?.place || row?.label ? (row.place || row.label) + ' · ' + id : 'Scene ' + id;
  }
  function reset() {
    serial++;
    $('room-pick').close();
    $('stage-controls').hidden = true;
    map = room = site = shift = drag = destination = null;
    visible.clear();
    pins = [];
  }

  async function read(scene) {
    const snapshot = await session.command({ action: 'room_edits' });
    scene ??= snapshot.scene;
    const edits = snapshot.edits;
    const row = await api('room', { scene, edits, registry: scene === snapshot.scene ? snapshot.registry : null });
    const live = await session.command({ action: 'room_evidence', sites: row.sites.map(s => s.address) });
    if (live.revision !== snapshot.revision) throw new Error('The game changed while reading the room. Try again.');
    const first = session.setup || info().checkpoints.find(c => c.name === session.checkpoint);
    row.entrances = starts(row, info());
    row.canReplay = snapshot.canReplay && scene === first?.scene && scene === live.scene;
    if (scene === live.scene) {
      row.live = live;
      row.sites.forEach((s, i) => { s.observed = live.evidence[i]; });
    }
    row.repeatFrames = row.canReplay && snapshot.repeatFrames || 0;
    row.registry = scene === snapshot.scene ? snapshot.registry : undefined;
    row.edits = edits;
    row.revision = snapshot.revision;
    return row;
  }

  async function revise(cmd) {
    if (placing) throw new Error('Wait for the current placement to finish');
    if (!['next', 'entrance', 'here', undefined].includes(cmd.when)) throw new Error('Choose next, entrance or here');
    if (!cmd.preview && !session.paused) await session.command({ action: 'pause' });
    placing = true;
    buttons();
    try {
      const { scene, id, address, values, allowShared } = cmd;
      const redirect = cmd.action === 'redirect';
      if (redirect !== !!cmd.destination) throw new Error('Use redirect with a destination.');
      const current = await session.command({ action: 'room_edits' });
      const previous = current.edits.find(e => e.id === id) || await api('source', { id });
      const { source, ...change } = await api('revise', { scene, edits: current.edits, id, address, values, destination: cmd.destination,
        allowShared, preview: !!cmd.preview, registry: current.scene === scene ? current.registry : null });
      if (cmd.when === 'entrance' || cmd.when === 'here') {
        const checkpoint = session.setup || info().checkpoints.find(c => c.name === session.checkpoint);
        if (!current.canReplay || current.scene !== scene || checkpoint?.scene !== scene)
          throw new Error('Choose next for a room outside the current checkpoint.');
      }
      const diff = changedLines(previous.source, source);
      const latest = await session.command({ action: 'room_edits' });
      if (latest.revision !== current.revision)
        throw new Error('A different edit landed first. Read the room again.');
      const result = await execute({ action: 'apply_script', id, source, expectAddress: previous.address,
        preview: !!cmd.preview, when: cmd.when || 'next' });
      const { source: _source, ...receipt } = result;
      let effects;
      if (!cmd.preview) {
        if (selected()) await open(room?.id, room?.id === scene ?
          room.sites.find(s => s.id === id && s.address === address) || site : site);
        if (cmd.when === 'entrance' || cmd.when === 'here') {
          const r = selected() && room?.id === scene ? room : await read(scene);
          effects = r.sites.find(s => s.id === id && s.line === change.line)?.observed?.effects || [];
        }
      }
      return { ...receipt, change: { ...change, diff }, effects };
    } finally {
      placing = false;
      buttons();
    }
  }

  async function references(id) {
    const { edits } = await session.command({ action: 'room_edits' });
    return api('references', { id, edits });
  }
  async function command(cmd) {
    if (cmd.action === 'edit_room' || cmd.action === 'redirect') return revise(cmd);
    if (cmd.action === 'rooms') {
      const first = Math.max(0, cmd.first | 0);
      const matches = cmd.uses == null ? null : await references(cmd.uses);
      const scenes = (await index()).scenes.filter(s => !matches || matches[s.id]);
      const hits = findRooms(scenes, info(), cmd);
      if (matches) for (const hit of hits) Object.assign(hit, matches[hit.scene]);
      return { total: hits.length, first, rooms: hits.slice(first, first + 25) };
    }
    const r = await read(cmd.scene);
    const sites = r.sites.filter(s => (!cmd.kind || s.kind === cmd.kind) &&
      matches([s.label, s.kind, s.helper, s.id, s.target].join(' '), cmd.search));
    const result = { scene: r.id, stage: r.stage, frame: r.live?.frame, canReplay: r.canReplay, repeatFrames: r.repeatFrames,
      skipped: r.skipped, entrances: r.entrances, routes: r.routes, sites, live: !!r.live, registry: r.registry };
    if (cmd.image) {
      try {
        const data = await loadMap(r), canvas = document.createElement('canvas');
        paint(canvas, r, data, new Set(sites));
        result.image = canvas.toDataURL().split(',')[1];
        result.map = { origin: data.hp.origin, width: data.w, height: data.h, colors: data.paletteName };
      } catch (e) { result.mapError = e.message; }
    }
    return result;
  }

  function redraw() {
    if (!map) return;
    pins = paint(output, room, map, visible, { current: site, shift, zoom, boxes: showBoxes });
  }
  function scale(value, anchor) {
    if (!map || !selected()) return;
    const fit = Math.min(scroll.clientWidth / map.w, scroll.clientHeight / map.h);
    const point = anchor || { x: map.w / 2, y: map.h / 2 };
    zoom = Math.max(fit, Math.min(value || fit, 5));
    output.style.width = map.w * zoom + 'px';
    output.style.height = map.h * zoom + 'px';
    scroll.scrollLeft = point.x * zoom - scroll.clientWidth / 2;
    scroll.scrollTop = point.y * zoom - scroll.clientHeight / 2;
    $('minus').disabled = zoom <= fit;
    $('plus').disabled = zoom >= 5;
    redraw();
  }
  new ResizeObserver(() => scale()).observe(scroll);
  $('minus').onclick = () => scale(zoom / 1.5, pins.find(p => p.site === site));
  $('plus').onclick = () => scale(zoom * 1.5, pins.find(p => p.site === site));
  $('map-fit').onclick = () => scale();
  $('map-boxes').onclick = () => {
    showBoxes = !showBoxes;
    $('map-boxes').setAttribute('aria-pressed', showBoxes);
    redraw();
  };

  function hit(e) {
    const box = output.getBoundingClientRect();
    const dx = e.clientX - box.left, dy = e.clientY - box.top;
    const distance = p => Math.hypot(p.x * zoom - dx, p.y * zoom - dy);
    return pins.filter(p => distance(p) < 13).sort((a, b) =>
      distance(a) - distance(b) || (a.site === site ? -1 : b.site === site ? 1 :
        Number(!!b.site.observed) - Number(!!a.site.observed)))[0];
  }
  output.onpointerdown = e => {
    if (e.button !== 0 || !map || placing) return;
    const pin = hit(e);
    if (pin && site !== pin.site) pick(pin.site);
    output.setPointerCapture(e.pointerId);
    drag = { id: e.pointerId, x: e.clientX, y: e.clientY, left: scroll.scrollLeft, top: scroll.scrollTop,
      pin: pin && draggable(pin.site) ? pin : null };
  };
  output.onpointermove = e => {
    if (!drag) {
      const pin = hit(e);
      output.title = pin?.site.label || '';
      output.style.cursor = pin && !draggable(pin.site) ? 'pointer' : 'grab';
      return;
    }
    if (drag.id !== e.pointerId) return;
    const dx = e.clientX - drag.x, dy = e.clientY - drag.y;
    if (drag.pin) {
      if (patrol(site)) {
        const p = nearest(map.routes, drag.pin.x + dx / zoom, drag.pin.y + dy / zoom, site.args.path);
        if (p) {
          $('arg-path').value = p.path;
          $('arg-point').value = p.point;
          update();
        }
        return;
      }
      const grid = e.altKey ? 1 : ['item', 'crate', 'floor_trap', 'light_fixture', 'prop'].includes(site.kind) ? 256 : 16;
      const coords = displaced(site, dx / zoom, dy / zoom, grid);
      for (const key of ['x', 'z']) $('arg-' + key).value = coords[key];
      update();
    } else {
      scroll.scrollLeft = drag.left - dx;
      scroll.scrollTop = drag.top - dy;
    }
  };
  output.onpointerup = output.onpointercancel = () => { drag = null; };

  function changes() {
    const out = {};
    if (site) for (const k of site.editable) {
      const input = $('arg-' + k);
      if (!input) continue;
      const n = input.value === '' ? NaN : Number(input.value);
      const dirty = site.args[k] !== n;
      input.parentNode.classList.toggle('dirty', dirty);
      if (dirty) out[k] = n;
    }
    return out;
  }
  function buttons() {
    if (!site) return;
    const values = changes();
    const valid = destination ? Object.keys(destination).some(k => site.args[k] !== destination[k]) :
      Object.keys(values).length && Object.values(values).every(Number.isInteger);
    const shared = !$('shared').hidden && !$('allow-sharing').checked;
    $('site-preview').disabled = placing || !valid;
    $('site-apply').disabled = placing || !valid || shared;
    $('site-reset').disabled = placing || (!destination && !Object.keys(values).length);
  }
  function update() {
    const values = changes();
    const x = (values.x ?? site.args.x) - site.args.x, z = (values.z ?? site.args.z) - site.args.z;
    shift = x || z ? { x: (x - z) * 3 / 32, y: (x + z) * 3 / 32 } : null;
    if (map && patrol(site) && (values.point != null || values.path != null)) {
      const pin = map.pins.find(p => p.site === site);
      const path = values.path ?? site.args.path;
      const q = map.routes[path]?.[values.point ?? site.args.point];
      if (pin && q) shift = { path, x: q.x - pin.x, y: q.y - pin.y };
    }
    if (destination) note('Entering the door will lead to ' + label(destination.scene) +
      '. Your current quest flags and dungeon stay with you.');
    else if (site.redirectable && !Object.keys(values).length)
      note('Choose a different destination for this exit. The trigger and its conditions stay in place.');
    else if (values.name != null && site.kind === 'enemy')
      note('This is a new identity. The game tracks its defeat separately. Other scripts still use the original ID.');
    else if (Object.keys(values).length)
      note('Preview the script change or apply it. The running game has not changed yet.');
    else if (patrol(site)) note('Drag the enemy to a waypoint. The highlighted line follows its patrol. Each ID has its own defeat record.');
    else if (movable(site))
      note('Drag this point or edit its coordinates. Hold Alt for single units. The game resolves height on replay.');
    else if (site.editable.length) note('Change a value above to preview how the script would read.');
    else note('These values come from another call or a native command. Open the script to follow them.');
    $('room-diff').hidden = true;
    buttons();
    redraw();
  }
  function field(key) {
    const value = site.args[key];
    const label = element('label', key === 'name' && site.kind === 'enemy' ? 'Instance ID' : title(key));
    if (!site.editable.includes(key)) {
      if (site.types[key] === 'ref' && value)
        label.append(link(String(value) + ' ↗', () => scripts.open(value)));
      else label.append(element('code', value ?? 'Expression'));
      return label;
    }
    let input = element('input');
    const identity = key === 'name' && site.kind === 'enemy';
    if (identity) {
      input.type = 'text';
      input.title = 'Enter a hexadecimal ID starting with 0x or a decimal number';
    } else if (key === 'kind' && site.variants?.some(v => v.kind === value)) {
      input = element('select');
      for (const v of site.variants)
        input.add(new Option(title(v.name.replace(/^spawn_/, '')) + ' (' + v.kind + ')', v.kind));
    } else if (key === 'item' && site.args.category === 0 && directory.items[value]) {
      input = element('select');
      label.className = 'wide';
      for (const [id, it] of Object.entries(directory.items))
        input.add(new Option(it.name, id));
    } else {
      input.type = 'number';
      input.step = 1;
    }
    input.id = 'arg-' + key;
    input.value = identity ? '0x' + hex(value) : value;
    input.oninput = update;
    label.append(input);
    return label;
  }
  function showDestination(row) {
    const picker = $('door-entry');
    $('door-route').hidden = !site?.redirectable;
    destination = null;
    picker.hidden = !row;
    $('door-route').classList.toggle('changed', !!row);
    if (!site?.redirectable) return;
    const { scene, stage, entrance } = site.args;
    $('door-place').textContent = row ? label(row.scene) : label(scene) + ' · ' +
      (site.destination?.key ?? stage) + ' / ' + entrance;
    $('door-choose').textContent = row ? 'Change…' : 'Connect to…';
    if (!row) return;
    picker.replaceChildren(...row.routes.map((r, i) => new Option(r.key + ' · Entrance ' + r.entrance, i)));
    picker.onchange = () => {
      const r = row.routes[Number(picker.value)];
      destination = { scene: row.scene, stage: r.stage, entrance: r.entrance };
      update();
    };
    picker.onchange();
  }
  function pick(value) {
    site = value;
    shift = null;
    showDestination();
    $('site-body').hidden = !site;
    if (!site) {
      note('No construction calls found for this filter.');
      redraw();
      return;
    }
    $('site').value = room.sites.indexOf(site);
    $('site-name').textContent = site.label;
    $('site-name').style.setProperty('--color', color(site));
    $('site-script').textContent = 'Script ' + site.id + ' · line ' + site.line + ' ↗';
    $('site-script').onclick = run(() => scripts.open(site.id, site.address));
    $('observed').classList.toggle('yes', !!site.observed);
    $('observed').textContent = site.observed ? 'Called on frame ' + site.observed.frame :
      room.live ? 'Not in the recent call history' : 'Viewing another room';
    $('products').replaceChildren();
    const products = site.observed?.created || [];
    const effects = site.observed?.effects || [];
    const messages = effects.map(describeEffect);
    if (!effects.length && room.live && site.observed && site.kind === 'item')
      messages.push('The script ran. No item creation was seen during this call.');
    $('outcome').hidden = !messages.length;
    $('outcome').classList.toggle('blocked', effects.some(e => e.blocked));
    $('outcome').replaceChildren(...messages.map(text => element('div', text)));
    if (site.kind === 'item' && site.args.category === 0 && directory.items[site.args.item]?.icon) {
      const [hash, frame] = directory.items[site.args.item].icon.split('/');
      const item = site;
      spriteThumb('spr', hash, 28, { frame: +frame }).then(canvas => {
        if (site === item && canvas) {
          const link = element('a');
          link.href = '/gfx#sprites/' + hash + '/' + frame;
          link.target = '_blank';
          link.rel = 'noopener';
          link.title = 'Open the item icon in Graphics';
          link.append(canvas);
          $('site-name').prepend(link);
        }
      }).catch(() => {});
    }
    if (!effects.length) products.slice(0, 2).forEach(a =>
      $('products').append(link(a.name.split('_')[0] + ' ↗', () => select(a.ref))));
    const to = site.args.scene;
    if (to && directory.scenes.some(s => s.id === to))
      $('products').append(link('Explore ' + label(to) + ' ↗', () => open(to)));
    const keys = Object.keys(site.args).filter(k =>
      !site.redirectable || !['scene', 'stage', 'entrance'].includes(k));
    const primary = ['item', 'x', 'z', 'y', 'path', 'point', 'level_offset', 'name', 'entrance', 'count', 'floor', 'facing', 'spawn_mode']
      .filter(k => keys.includes(k) && site.editable.includes(k));
    for (const k of keys) if (!primary.includes(k)) primary.push(k);
    const cutoff = site.redirectable ? 0 : primary[0] === 'item' ? 3 : 4;
    $('site-args').replaceChildren(...primary.slice(0, cutoff).map(field));
    $('extra-args').replaceChildren(...primary.slice(cutoff).map(field));
    $('site-details').open = false;
    const extra = Math.max(0, keys.length - cutoff);
    $('site-summary').textContent = (extra ? extra + (extra === 1 ? ' more field · ' : ' more fields · ') : '') + 'Calls and conditions';
    $('site-path').replaceChildren();
    site.path.forEach((pid, i) => {
      if (i) $('site-path').append(' › ');
      $('site-path').append(link(String(pid), () => scripts.open(pid)));
    });
    $('site-path').append(' › ', site.target ? link(site.helper, () => scripts.open(site.target)) : site.helper);
    $('site-guards').replaceChildren(...site.guards.map(g => element('div', 'If ' + g)));
    for (const w of site.warnings || []) $('site-guards').append(element('div', w));
    if (effects.length) for (const a of products.slice(0, 8))
      $('site-guards').append(link(a.name + ' ↗', () => select(a.ref)), ' ');
    if (site.deferred) $('site-guards').append(element('div', 'Runs from a callback.'));
    if (site.position) {
      const p = site.position;
      $('site-guards').append(element('div', 'Terrain position · X ' + p.x + '  Y ' + p.y + '  Z ' + p.z));
    }
    const uses = room.sites.filter(s => objectKey(s) === objectKey(site)).length;
    $('shared').hidden = site.owners.length < 2 && uses < 2;
    $('allow-sharing').checked = false;
    $('show-owners').hidden = site.owners.length < 2;
    $('show-owners').textContent = 'Find rooms that refer to this script';
    $('shared').lastElementChild.textContent = 'Edit all uses' +
      (uses > 1 ? ' · ' + uses + ' paths here' : '') +
      (site.owners.length > 4 ? ' · shared script' :
        site.owners.length > 1 ? ' · linked scenes ' + site.owners.join(', ') : '');
    $('site-apply').textContent = room.repeatFrames ? 'Replay to here' : room.canReplay ? 'Replay entrance' : 'Apply on next call';
    $('room-controls').hidden = !site.editable.length && !site.redirectable;
    update();
  }
  function fill(preferred) {
    const kind = $('site-kind').value;
    const rows = room.sites.filter(s => !kind || s.kind === kind);
    visible = new Set(rows);
    $('site').replaceChildren(...rows.map(s => new Option(
      (s.observed ? '● ' : '') + s.label + ' · ' + s.id + '/' + s.line, room.sites.indexOf(s))));
    pick((preferred && rows.find(s => s.id === preferred.id && s.address === preferred.address &&
      (preferred.target == null || s.target === preferred.target))) ||
      (preferred && rows.find(s => s.id === preferred.id && s.line === preferred.line && s.target === preferred.target)) ||
      rows.find(s => s.observed?.effects?.length && ['item', 'enemy'].includes(s.kind)) ||
      rows.find(s => s.observed && movable(s) && s.kind !== 'entrance') ||
      rows.find(s => s.observed && movable(s)) || rows.find(movable) ||
      rows.find(s => s.kind === 'enemy') || rows[0]);
  }
  async function openLink(params) {
    const route = linkedRoom(params, (await index()).scenes);
    await open(route.id, null, route);
  }
  async function open(id, preferred, route) {
    const token = ++serial;
    pane('room');
    if (!session.paused) await session.command({ action: 'pause' });
    $('stage-controls').hidden = true;
    const active = await session.command({ action: 'room_edits' });
    const list = await index();
    if (token !== serial) return;
    id ??= active.scene;
    if (!list.scenes.some(s => s.id === id)) {
      $('plan-loading').textContent = 'This scene has no standard room entry. Choose a room to explore.';
      $('plan-loading').hidden = false;
      $('floor').hidden = $('plan-tools').hidden = $('inventory').hidden = $('plan-key').hidden = true;
      $('room-title').textContent = 'Choose room';
      room = map = site = null;
      return browse();
    }
    const old = room?.id === id && !preferred?.role ? $('site-kind').value : '';
    $('inventory').hidden = $('plan-key').hidden = $('floor').hidden = $('plan-tools').hidden = true;
    $('plan-loading').textContent = 'Reading the room…';
    $('plan-loading').hidden = false;
    $('room-title').textContent = label(id);
    const row = await read(id);
    if (token !== serial) return;
    room = row;
    map = null;
    $('stage-controls').hidden = !room.entrances.length || !info().checkpoints.length;
    $('arrival').replaceChildren(...room.entrances.map(t => new Option(
      t.via === 'event' ? t.label : t.via === 'continue' ? 'Continue ' + t.id + ' · ' + t.label :
      t.caller ? 'Via script ' + t.caller : 'Entrance ' + t.id + (t.test ? ' · ' + testNames[t.test.status] :
        t.guards.length ? ' · conditional' : t.via === 'door' ? ' · from a door' : ''), t.id)));
    const known = thumbnail(room);
    const choice = route?.entry ?? (session.setup?.scene === id ? session.setup.entrance :
      info().checkpoints.find(c => c.name === session.checkpoint && c.scene === id)?.entrance ?? known?.id);
    if (room.entrances.some(t => t.id === choice)) $('arrival').value = choice;
    $('trial-base').replaceChildren(...info().checkpoints.map(c => new Option(
      c.name === 'ShinBok2.sav' ? 'Test save' : 'Save ' + c.name.replace(/\.sav$/, ''), c.name)));
    if (route && info().checkpoints.some(c => c.name === 'ShinBok2.sav'))
      $('trial-base').value = 'ShinBok2.sav';
    else if (session.checkpoint) $('trial-base').value = session.checkpoint;
    let request = 0;
    async function guidance() {
      const ticket = ++request;
      $('entrance-note').hidden = true;
      $('assist').checked = session.setup?.scene !== id || String(session.setup?.entrance) !== $('arrival').value
        || session.setup.assist !== false;
      $('try-room').disabled = false;
      const t = room.entrances.find(e => String(e.id) === $('arrival').value);
      $('room-link').hidden = !t;
      if (t) $('room-link').href = t.link;
      const e = t?.test;
      $('arrival').title = t?.caller ? 'Script ' + t.caller + ' supplies the required callbacks.' : !e ? 'No trial recorded at this entrance' :
        testNames[e.status] + ' with ' + e.save + (e.direction ? ' · ' + e.direction + ' vs. standing still over 15 frames' :
          e.to ? ' · redirected to ' + e.to : '') + '. The result can change with your save and scripts.';
      if (t?.source) {
        const how = t.via === 'event' ? (t.caller ? 'Attempt the penalty from room ' + t.caller + ', entrance 7.' :
          'The award depends on the last course, best rank and ownership.') :
          'Continue callback ' + t.source + ' selects entrance ' + t.id + '. This scene has no player at arrival.';
        $('assist').parentElement.hidden = true;
        $('condition').textContent = how;
        $('entrance-note').title = t.label + ' · script ' + t.source;
        $('entrance-note').hidden = false;
        $('arrival').title = how;
      }
      if (!t || (!t.guards.length && t.via !== 'event') || !$('trial-base').value) return;
      $('try-room').disabled = true;
      const current = () => ticket === request && token === serial;
      try {
        const r = await api('prerequisites', { scene: id, entrance: t.id, save: $('trial-base').value });
        if (!current()) return;
        const changes = r.changes.map(x => x.name + ' ' + x.before + ' → ' + x.after);
        $('assist').parentElement.hidden = changes.length === 0;
        $('assist-text').textContent = 'Adjust trial copy · ' + changes.join(', ');
        if (t.via !== 'event') $('condition').textContent = r.unresolved.length ? 'Depends on the running script. No extra changes. ' +
          r.unresolved.join(' and ') : changes.length ? '' : 'This save meets the entrance conditions.';
        if (t.via !== 'event') $('entrance-note').title = 'From the original script · ' + t.guards.join(' and ');
        $('entrance-note').hidden = false;
      } catch (err) {
        if (current()) {
          $('assist').checked = false;
          toast(err.message);
        }
      } finally {
        if (current()) $('try-room').disabled = false;
      }
    }
    guidance();
    $('trial-base').onchange = $('arrival').onchange = guidance;
    $('try-room').dataset.room = id;
    $('try-room').textContent = session.setup ? 'Try another start' : 'Try room';
    $('inventory').hidden = false;
    const kinds = [...new Set(row.sites.map(s => s.kind))].sort();
    $('site-kind').replaceChildren(new Option('All (' + row.sites.length + ')', ''),
      ...kinds.map(k => new Option(title(k) + ' (' + row.sites.filter(s => s.kind === k).length + ')', k)));
    if (kinds.includes(old)) $('site-kind').value = old;
    fill(preferred);
    try {
      const data = await loadMap(row);
      if (token !== serial) return;
      map = data;
      $('plan-loading').hidden = true;
      $('plan-tools').hidden = $('floor').hidden = $('plan-key').hidden = false;
      $('key-label').textContent = row.live ? '● Called   ○ Other branches   △ Player' : 'Script placements';
      $('map-frame').textContent = row.live ? 'Frame ' + row.live.frame + ' · ' + map.paletteName : map.paletteName;
      $('open-map').href = '/gfx#maps/' + map.key + '/' + id;
      scale();
    } catch (e) {
      if (token === serial) $('plan-loading').textContent = e.message;
    }
  }
  function results() {
    const scenes = paths ? directory.scenes.filter(s => paths[s.id]) : directory.scenes;
    const rows = findRooms(scenes, info(), { search: $('room-search').value,
      kind: $('where-kind').value, movement: $('movement-only').checked, arrivals: connecting });
    if (paths) rows.sort((a, b) => Number(paths[b.scene].mapped) - Number(paths[a.scene].mapped));
    $('room-hits').textContent = rows.length + ' of ' + scenes.length + ' rooms';
    $('room-results').replaceChildren(...rows.map(r => {
      const button = element('button'), text = element('div');
      const first = r.saves[0], entry = info().checkpoints.find(c => c.name === first);
      const trial = thumbnail(r);
      if (entry?.thumbnail || trial) {
        const img = element('img');
        img.alt = '';
        img.loading = 'lazy';
        img.src = entry?.thumbnail ? '/play/thumb/' + encodeURIComponent(entry.name) :
          '/play/trial/' + r.scene + '-' + trial.id + '.png';
        button.append(img);
      } else button.append(element('code', r.scene));
      const start = r.entrances.length === 1 ? r.entrances[0].label : null;
      const name = start || r.label || r.place || 'Scene ' + r.scene;
      const detail = [r.label && r.place && !r.label.includes(r.place) ? r.place : null, ...r.examples].filter(Boolean);
      const origin = paths?.[r.scene];
      if (origin) detail.unshift((origin.mapped ? 'On map · ' : 'Reference · ') + origin.path.join(' → '));
      if (connecting) detail.unshift([...new Set(r.routes.map(a => a.key))].join(', '));
      text.append(element('strong', name), element('small', detail.join(' · ')));
      const badge = first ? 'Save ' + first.split('.')[0] : trial?.test?.status === 'moved' ? 'Walk' : '';
      button.append(text, element('b', (badge ? badge + ' · ' : '') + r.scene + ' ↗'));
      if (room?.id === r.scene) button.className = 'current';
      button.onclick = run(async () => {
        $('room-pick').close();
        if (connecting) {
          if (!site?.redirectable) throw new Error('Select the exit again.');
          pick(site);
          showDestination(r);
          return;
        }
        if (origin && !origin.mapped) {
          await open(r.scene);
          note('This reference lies outside the map. Inspect the scripts to see when it runs. ');
          for (const id of origin.path) {
            if (id !== r.scene) $('room-result').append(' → ');
            $('room-result').append(link(String(id), () => scripts.open(id)));
          }
          $('room-result').scrollIntoView({ block: 'nearest' });
        } else {
          await open(r.scene, sharedSite);
        }
      });
      return button;
    }));
    $('room-results').scrollTop = 0;
  }
  async function browse(choose = false, shared = null) {
    connecting = choose;
    sharedSite = shared;
    paths = shared ? await references(shared.id) : null;
    $('find-room').textContent = choose ? 'Where should this door lead?' : 'Explore rooms';
    $('room-hint').textContent = choose ? 'Choose a room, then select where to appear. Each arrival has a matching player placement in the original game.' : defaultHint;
    if (shared) {
      $('find-room').textContent = 'Scenes linked to script ' + shared.id;
      $('room-hint').textContent = 'Script ' + shared.id + ', line ' + shared.line +
        '. On map opens the same placement. Reference shows an indirect path, which can include a saved callback or a conditional branch.';
    }
    const rooms = (await index()).scenes;
    const items = paths ? rooms.filter(r => paths[r.id]) : rooms;
    const types = [...new Set(items.flatMap(r => Object.keys(r.objects)))].sort();
    $('where-kind').replaceChildren(new Option('All kinds', ''), ...types.map(k => new Option(title(k), k)));
    $('room-search').value = '';
    $('movement-filter').hidden = !Object.keys(info().trials || {}).length;
    $('movement-only').checked = false;
    results();
    $('room-pick').showModal();
    $('room-search').focus();
  }
  async function change(preview) {
    const values = changes();
    if (destination && Object.keys(values).length) throw new Error('Apply the destination and other field edits separately.');
    const result = await execute({ action: destination ? 'redirect' : 'edit_room', scene: room.id,
      id: site.id, address: site.address, values, destination: destination || undefined,
      preview, allowShared: $('allow-sharing').checked, when: room.repeatFrames ? 'here' : room.canReplay ? 'entrance' : 'next' });
    if (preview) {
      const diff = result.change.diff;
      $('room-diff').textContent = [...diff.before.map(s => '− ' + s.trim()), ...diff.after.map(s => '+ ' + s.trim())].join('\n');
      $('room-diff').hidden = false;
      note('Compiled ' + result.size + ' bytes. The game is unchanged. ' + result.change.warnings.join(' '));
    } else {
      note('Applied script ' + result.change.id + '. Restore the automatic saved frame to undo.');
    }
  }

  $('site-kind').onchange = () => fill();
  $('site').onchange = () => pick(room.sites[Number($('site').value)]);
  $('site-reset').onclick = () => pick(site);
  $('site-preview').onclick = run(() => change(true));
  $('site-apply').onclick = run(() => change(false));
  $('allow-sharing').onchange = buttons;
  $('pick-room').onclick = run(() => browse());
  $('show-owners').onclick = run(() => browse(false, site));
  $('door-choose').onclick = run(() => {
    if (Object.keys(changes()).length) throw new Error('Apply or reset your field changes first.');
    return browse(true);
  });
  $('room-search').oninput = $('where-kind').onchange = $('movement-only').onchange = results;
  $('close-room-pick').onclick = () => $('room-pick').close();
  $('view-room').onclick = $('live-room').onclick = run(() => open());
  $('reload-room').onclick = run(() => open(room?.id, site));
  return { reset, open, openLink, command, handles: cmd => ['rooms', 'room', 'edit_room', 'redirect'].includes(cmd.action),
    async refresh() {
      if (!selected() || !room || placing) return;
      if (destination || Object.keys(changes()).length) {
        note('The game advanced. Reviewing the frozen map at frame ' + (room.live?.frame ?? '—') +
          '. Reset the fields and refresh to see the latest positions.');
      } else if (room.live) await open(undefined, site);
    },
    async restored() { if (selected() && room) await open(room.id, site); } };
}
