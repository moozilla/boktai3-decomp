import { createTakes } from './takes.mjs';
import { createPointing } from './pointing.mjs';
import { capture } from './capture.mjs';
import { createSession } from './session.mjs';
import { createModPanel } from './mods.mjs';
import { createScriptPanel, api } from './scripts.mjs';
import { createRooms } from './rooms.mjs';
import { createCues } from './cues.mjs';
import { createLines } from './lines.mjs';
import { createTrials } from './trials.mjs';
import { createTrace } from './trace.mjs';
import { createMovie, moviePoint, recording, requestedPoll } from './movie.mjs';
import { createComparison } from './compare.mjs';
import { createCPanel } from './hotc.mjs';

const $ = id => document.getElementById(id);
const icons = {
  play: 'M7 4L20 12 7 20Z', pause: 'M7 5V19 M17 5V19',
  step: 'M5 6L14 12 5 18Z M19 5V19', back: 'M12 6L4 12 12 18Z M20 6L12 12 20 18Z',
  grid: 'M3 3H10V10H3Z M14 3H21V10H14Z M3 14H10V21H3Z M14 14H21V21H14Z',
  restart: 'M4 10A8 8 0 1 1 5 17 M4 4V10H10', bookmark: 'M6 4Q6 3 7 3H17Q18 3 18 4V21L12 17 6 21Z',
  keyboard: 'M2 5H22V19H2Z M6 9H6.1 M10 9H10.1 M14 9H14.1 M18 9H18.1 M6 12H6.1 M10 12H10.1 M14 12H14.1 M18 12H18.1 M8 15H16',
  mute: 'M3 9H7L12 5V19L7 15H3Z M16 10L21 15 M21 10L16 15',
  sound: 'M3 9H7L12 5V19L7 15H3Z M16 9Q19 12 16 15 M19 6Q25 12 19 18',
  sun: 'M16 12A4 4 0 1 0 8 12A4 4 0 1 0 16 12 M12 2V4 M12 20V22 M2 12H4 M20 12H22 M5 5L6.5 6.5 M17.5 17.5L19 19 M19 5L17.5 6.5 M6.5 17.5L5 19',
};
function icon(name) {
  return `<svg width="18" height="18" viewBox="0 0 24 24" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linejoin="round" stroke-linecap="round"><path d="${icons[name]}"/></svg>`;
}
for (const e of document.querySelectorAll('[data-icon]')) e.innerHTML = icon(e.dataset.icon);
const screen = $('screen');
const session = createSession({ canvas: screen, onState: renderState, onError: report, onReturn: () => trials.restored() });
let catalog, diagram = [], active, all = false, first = 0, sounds = false, toastTimer;
let timeline = [], marks = [], seeking = false, holding = null;
const pictures = new Map();
function pane(name) {
  for (const [tab, section] of [['actors', 'objects'], ['room', 'room'], ['script', 'story'], ['c', 'c-code'], ['words', 'words'], ['cues', 'cues'], ['mods', 'mods'], ['trace', 'trace']]) {
    $(section).hidden = name !== tab;
    $('view-' + tab).setAttribute('aria-pressed', name === tab);
  }
  $('desk').classList.toggle('writing', name !== 'actors');
  $('outline').hidden = name !== 'actors' || !active;
  $('cue-trail').hidden = name !== 'cues';
  $('desk').classList.toggle('mapping', name === 'room');
  $('desk').classList.toggle('tracing', name === 'trace');
}
const scripts = createScriptPanel({ session, execute, toast, pane, openRoom: (id, entry) => rooms.open(id, entry) });
const rooms = createRooms({ api, session, scripts, execute, pane, toast, info: () => catalog,
  async select(ref) {
    if (!diagram.some(a => a.ref === ref)) {
      all = true;
      $('tasks').setAttribute('aria-pressed', 'true');
      await session.command({ action: 'view', all });
    }
    return select(ref);
  } });
const mods = createModPanel({ session, execute, pane, toast });
const cPanel = createCPanel({ session, execute, toast, pane });

function node(tag, text, klass) {
  const e = document.createElement(tag);
  if (klass) e.className = klass;
  if (text !== undefined) e.textContent = text;
  return e;
}
function toast(text, bad = false) {
  clearTimeout(toastTimer);
  $('toast').textContent = text;
  $('toast').classList.toggle('bad', bad);
  $('toast').hidden = !text;
  toastTimer = setTimeout(() => { $('toast').hidden = true; }, bad ? 6500 : 2500);
}
function report(error) {
  const text = error.message || String(error);
  if (!session.ready) {
    $('loading').hidden = false;
    $('message').textContent = text;
    $('mode').textContent = 'Stopped';
  } else toast(text, true);
}
const run = f => (...args) => Promise.resolve().then(() => f(...args)).catch(report);
const cues = createCues({ session, scripts, execute, pane, run, point, toast });
const lines = createLines({ api, session, scripts, execute, pane, run });
const trials = createTrials({ session, scripts, lines, mods, pictures, reset: resetView, api, execute, run, toast,
  catalog: () => catalog });
const movie = createMovie({
  run, pause: () => execute({ action: 'pause' }),
  prepare: () => session.command({ action: 'prepare_movie' }),
  async leave(until) {
    const result = await session.command({ action: 'leave_movie', until });
    if (until == null) return;
    await refresh(true);
    if (result.recording.position !== until || result.playback?.different)
      throw new Error('The replay diverged before this picture. Retry the project.');
    toast('Paused at input ' + until + '. Use the arrow keys to play.');
  },
});
let shelf = [];
const comparison = createComparison({ session, execute: run(execute), api });
const trace = createTrace({ session, execute, api, run, pane, toast, trials,
  chosen: () => diagram.find(r => r.ref === active), label: row => checkpointName(catalog.checkpoints.find(c => c.name === row.save && c.scene === row.scene) || row) });
const pretty = value => value.replace(/_.*$/, '').replace(/([a-z0-9])([A-Z])/g, '$1 $2');
function checkpointName(item) {
  const label = catalog.labels[item.scene];
  if (item.scene === 6322) return 'Coffin Bike';
  if (item.scene === 6353) return 'Coffin Bike · Results';
  if (label?.label) return label.label;
  if (item.tasks?.includes('Vanargand_Update')) return 'Vanargand';
  if (item.tasks?.includes('VanargandHead_Update')) return 'Vanargand · final form';
  return label?.place ? label.place + ' · ' + item.scene : item.scene ? 'Scene ' + item.scene : 'Title screen';
}
const codeUrl = a => '/code#' + (a & ~1).toString(16).padStart(8, '0').toUpperCase();
for (const id of ['source', 'script', 'art']) $(id).onclick = e => { e.preventDefault(); peek($(id).href); };

async function fetchCatalog() {
  const r = await fetch('/api/play');
  if (!r.ok) throw new Error('Could not read the local save bank');
  catalog = await r.json();
  // Area labels from the existing World graph also cover rooms that do not
  // yet have a more specific name. Keep the original confidence level.
  loadWorld().then(world => {
    if (!world) return;
    for (const [id, area] of Object.entries(world.scene_area)) {
      const row = world.areas[area];
      if (!catalog.labels[id] && row?.place)
        catalog.labels[id] = { place: row.place, confidence: row.confidence, area };
    }
  }).catch(() => {});
}
function resetView(keepDrafts = false) {
  pointing.reset();
  $('actors').replaceChildren();
  $('outline').hidden = true;
  $('marks').replaceChildren();
  pictures.clear();
  scripts.reset(keepDrafts);
  lines.reset();
  cues.reset();
  rooms.reset();
  mods.reset();
  comparison.reset();
  takes.reset();
  trace.reset(keepDrafts);
  marks = [];
  timeline = [];
  active = null;
  diagram = [];
  $('filter').value = '';
  first = 0;
}
async function load(save) {
  if (save && !catalog.checkpoints.some(c => c.name === save)) throw new Error('No such checkpoint');
  $('loading').hidden = false;
  $('build').hidden = true;
  $('message').textContent = 'Loading ' + (save || 'the game') + '…';
  $('mode').textContent = 'Loading';
  $('place').textContent = checkpointName(catalog.checkpoints.find(c => c.name === save) || {});
  trials.clear();
  resetView();
  const state = await session.boot(save, catalog.javascript);
  $('loading').hidden = true;
  const url = new URL(location.href);
  url.searchParams.set('save', save || 'fresh');
  history.replaceState(null, '', url);
  return state;
}
function renderState(s) {
  scripts.setScene(s.scene);
  $('recent-rewards').hidden = !s.pickupCount;
  $('reward-ips').hidden = !session.publication?.rewards?.length;
  cues.update(s);
  mods.update(s);
  const label = catalog.labels[s.scene];
  const item = catalog.checkpoints.find(c => c.name === session.checkpoint);
  const title = session.project?.title || checkpointName(s.scene === item?.scene && item ? item : s);
  $('place').textContent = title;
  const area = s.sceneEdited ? 'Edited scene ' + s.scene : label?.place;
  $('area').textContent = [area !== title ? area : null,
    session.checkpoint ? 'Save ' + session.checkpoint.replace(/\.sav$/, '') : 'New game',
    s.life !== undefined ? s.life + ' life' : null].filter(Boolean).join('   /   ');
  if (s.recording) {
    const done = s.recording.position >= s.recording.length;
    const timer = s.recording.timer;
    $('clock-info').textContent = timer?.active ?
      'Cartridge clock · ' + timer.handlers.toLocaleString() + ' interrupts · ' +
      (timer.overrun || timer.stalled || timer.nestMissed || timer.ahead ? 'Timing changed. Retry to measure again.' :
      timer.nested + ' nested') : 'Play a recording or take control with the keyboard.';
    $('watch-play').disabled = $('watch-end').disabled = done;
    $('watch-play').textContent = done ? 'Example complete' : 'Play example';
  }
  $('mode').textContent = s.paused ? 'Paused' : 'Playing';
  $('live').classList.toggle('playing', !s.paused);
  $('counter').textContent = 'Frame ' + (s.frame ?? '–');
  $('script').hidden = !s.scene;
  $('script').textContent = 'Scene ' + s.scene + ' ↗';
  $('script').href = '/scripts#' + s.scene;
  if ($('toggle').dataset.state !== String(s.paused)) {
    $('toggle').innerHTML = icon(s.paused ? 'play' : 'pause');
    $('toggle').dataset.state = String(s.paused);
    $('toggle').setAttribute('aria-label', s.paused ? 'Play' : 'Pause');
  }
  if (s.solar !== undefined && document.activeElement !== $('sun')) {
    $('lux').textContent = $('sun').value = 255 - s.solar;
  }
  if (s.actors) updateActors(s.actors);
  pointing.update(s);
  if (s.history) updateHistory(s.history);
}

function crop(actor) {
  const c = document.createElement('canvas');
  c.width = c.height = 40;
  if (actor.box) {
    const [x, y, w, h] = actor.box;
    const size = Math.max(w, h, 24);
    const ctx = c.getContext('2d');
    ctx.imageSmoothingEnabled = false;
    ctx.drawImage(screen, x + (w - size) / 2, Math.max(0, y + (h - size) / 2), size, size, 0, 0, 40, 40);
  }
  return c;
}
function outline(actor) {
  const rect = $('outline');
  rect.hidden = !actor?.box || $('objects').hidden;
  if (rect.hidden) return;
  const [x, y, w, h] = actor.box;
  Object.assign(rect.style, { left: x / 2.4 + '%', top: y / 1.6 + '%', width: w / 2.4 + '%', height: h / 1.6 + '%' });
  rect.firstElementChild.textContent = pretty(actor.name);
  rect.classList.toggle('below', y < 10);
}
function updateActors(actors) {
  diagram = actors;
  if (!actors.some(a => a.ref === active)) {
    active = actors.find(a => a.player)?.ref || actors.find(a => a.position)?.ref || actors[0]?.ref;
    first = 0;
  }
  const scroll = $('actors').scrollTop;
  const sorted = actors.slice().sort((a, b) => (b.player - a.player) || (!!b.position - !!a.position) || (!!b.box - !!a.box));
  $('actors').replaceChildren(...sorted.map(a => {
    const button = node('button', undefined, 'actor' + (a.ref === active ? ' on' : ''));
    if (a.box) button.append(crop(a));
    const text = node('span');
    text.append(node('strong', pretty(a.name)), node('small', a.type?.replace(/^struct /, '') || 'Task ' + a.id));
    button.append(text);
    button.title = a.name;
    button.onclick = run(() => select(a.ref));
    button.onpointerenter = () => outline(a);
    button.onpointerleave = () => outline(session.paused ? diagram.find(t => t.ref === active) : null);
    return button;
  }));
  $('actors').scrollTop = scroll;
  if (!actors.length) $('actors').append(node('p', 'No selectable sprites on this frame. Try All tasks.', 'muted'));
  const selected = actors.find(a => a.ref === active);
  if (!holding) outline(session.paused ? selected : null);
}
async function select(ref) {
  if (!session.paused) await session.command({ action: 'pause' });
  pane('actors');
  active = ref;
  first = 0;
  $('filter').value = '';
  $('fields').scrollTop = 0;
  await refresh(true);
}
function numberField(name, value, path, ref) {
  const label = node('label');
  const input = node('input');
  input.type = 'number';
  input.value = value;
  input.setAttribute('aria-label', path);
  input.onkeydown = run(async e => {
    if (e.key === 'Escape') { input.value = value; input.blur(); }
    if (e.key !== 'Enter') return;
    const updated = input.valueAsNumber;
    if (updated === value) { input.blur(); return; }
    if (!Number.isInteger(updated)) throw new Error('Choose a whole number');
    input.blur();
    await edit({ action: 'edit', changes: [{ ref, path, expect: value, value: updated }] });
  });
  label.append(node('span', name), input);
  return label;
}

// The object whose code runs this update: Atlas lists its sprites, palettes
// and, for a boss drawn on a background layer, the maps it loads.
const atlasEntries = new Map();
function atlasEntry(name) {
  if (!atlasEntries.has(name))
    atlasEntries.set(name, fetch('/api/codemap/fn/' + encodeURIComponent(name))
      .then(r => r.ok ? r.json() : { game: [] })
      .then(d => (d.game.find(g => g.kind === 'actor' && g.direct) || d.game.find(g => g.kind === 'actor'))?.id || null)
      .catch(() => null));
  return atlasEntries.get(name);
}
async function showArt(a) {
  $('art').hidden = true;
  const id = a?.name && await atlasEntry(a.name);
  if (!id || active !== a.ref) return;
  $('art').href = '/atlas#' + id;
  $('art').hidden = false;
}

async function inspect(force = false) {
  if (!force && $('inspector').contains(document.activeElement)) return;
  const a = diagram.find(t => t.ref === active);
  scripts.birth(a);
  $('selection').textContent = a ? pretty(a.name) : 'Inspect an actor';
  $('source').hidden = !a?.address;
  if (a?.address) $('source').href = codeUrl(a.address);
  showArt(a);
  $('hint').textContent = a ? a.name : 'Select an actor to inspect its state.';
  $('move').hidden = !a?.position;
  $('properties').hidden = !a?.editable;
  if (!a) return;
  if (a.position) $('axes').replaceChildren(...['x', 'y', 'z'].map(k => numberField(k.toUpperCase(), a.position[k], a.position.path + '.' + k, a.ref)));
  if (!a.editable) return;
  const query = $('filter').value;
  const { actor } = await session.command({ action: 'inspect', ref: a.ref, search: query, first });
  if (active !== a.ref || query !== $('filter').value || first !== actor.first) return;
  const scroll = $('fields').scrollTop;
  $('fields').replaceChildren(...actor.fields.map(f => {
    const line = numberField(f.path, f.value, f.path, a.ref);
    line.title = f.path + ' · ' + f.type + ' · ' + f.min + ' to ' + f.max;
    const item = node('div', undefined, 'actor-field');
    const btn = node('button', 'Trace', 'link');
    btn.title = 'Find what changes ' + f.path;
    btn.onclick = run(() => trace.follow(a, f));
    item.append(line, btn);
    return item;
  }));
  $('fields').scrollTop = scroll;
  $('count').textContent = actor.total ? `${first + 1}–${first + actor.fields.length} of ${actor.total}` : 'No fields found';
  $('prev').disabled = !first;
  $('next').disabled = first + actor.fields.length >= actor.total;
}
function updateHistory(info) {
  timeline = info.past.filter(p => p.frame < session.frame);
  if (!seeking) {
    $('time').max = Math.max(1, timeline.length);
    $('time').value = $('time').max;
    $('time').disabled = !timeline.length;
    $('back').disabled = !timeline.length;
    $('range').textContent = timeline.length ? '−' + ((session.frame - timeline[0].frame) / 59.73).toFixed(1) + ' s' : 'Rewind';
    $('now').textContent = 'Now';
  }
  if (marks.map(m => m.id).join() === info.marks.map(m => m.id).join() && $('marks').childElementCount
      && $('marks').querySelectorAll('img').length === marks.filter(m => pictures.has(m.id)).length) return;
  marks = info.marks;
  for (const id of pictures.keys()) if (!marks.some(m => m.id === id)) pictures.delete(id);
  $('marks').replaceChildren();
  if (!marks.length) $('marks').append(node('p', 'Keep a moment to try another idea. Edits save their starting frame here.', 'muted'));
  for (const m of marks.slice().reverse()) {
    const slot = node('div', undefined, 'saved');
    const button = node('button');
    if (pictures.has(m.id)) {
      const img = new Image();
      img.src = pictures.get(m.id);
      img.alt = '';
      button.append(img);
    }
    button.append(node('span', m.name));
    button.title = 'Return to ' + m.name + ' · frame ' + m.frame;
    button.onclick = run(() => execute({ action: 'restore', id: m.id }));
    const remove = node('button', '×', 'remove');
    remove.title = 'Forget ' + m.name;
    remove.setAttribute('aria-label', remove.title);
    remove.onclick = run(() => execute({ action: 'forget', id: m.id }));
    slot.append(button, remove);
    $('marks').append(slot);
  }
}

async function refresh(force = false) {
  if (!session.ready) return;
  await session.command({ action: 'view', all });
  await session.command({ action: 'history' });
  if (!$('objects').hidden) await inspect(force);
  if (!$('story').hidden) await scripts.refreshVariables();
}
async function execute(cmd) {
  if (trials.busy) throw new Error('Wait for the current trial to load');
  if (cmd.action === 'take' || cmd.action === 'try_take') return takes.command(cmd);
  if (cmd.action === 'direction') return pointing.read(cmd);
  if (cmd.action === 'library') {
    const r = await fetch('/api/play/library', { cache: 'no-store' });
    if (!r.ok) throw new Error('Could not read the local projects');
    shelf = await r.json();
    return { projects: shelf };
  }
  if (cmd.action === 'open_project') {
    if (typeof cmd.key !== 'string' || !/^[a-zA-Z0-9][a-zA-Z0-9_-]{0,71}$/.test(cmd.key))
      throw new Error('Choose a project on the local shelf');
    const r = await fetch('/api/play/library/' + cmd.key, { cache: 'no-store' });
    const project = await r.json();
    if (!r.ok) throw new Error(project.error || 'Cannot open this project');
    const item = shelf.find(row => row.key === cmd.key);
    if (cmd.seconds !== undefined && cmd.at !== undefined) throw new Error('Choose seconds or an input count.');
    const point = cmd.seconds === undefined ? null : moviePoint(await recording(item), cmd.seconds);
    const until = requestedPoll(point || cmd, project, item?.movie);
    const opened = await execute({ action: 'try_project', project, discard: cmd.discard });
    movie.set(item);
    if (until == null) return opened;
    if (until < opened.recording.position)
      throw new Error('This input is before the project starts.');
    let result = opened;
    if (until > opened.recording.position) {
      toast('Replaying to input ' + until + '…');
      const hop = await execute({ action: 'demonstrate', fast: true, until });
      if (hop.playback?.different || hop.recording.position !== until)
        throw new Error('The replay diverged before the requested input. Retry this project.');
      result = { ...hop, chapters: opened.chapters };
    }
    $('screen').focus({ preventScroll: true });
    toast('Paused at input ' + until + '. Use the arrow keys to play.');
    return point ? { ...result, movie: point } : result;
  }
  if (cmd.action === 'equipment')
    return api('equipment', { ...cmd, gear: cmd.gear ?? session.project?.gear ?? {} });
  if (cmd.action === 'course') {
    if (!Number.isInteger(cmd.id)) throw new Error('Choose a Coffin Bike course ID');
    const result = await fetch('/api/bike/' + cmd.id);
    if (!result.ok) throw new Error('No course with that ID');
    const { source, scripts, bank, width } = await result.json();
    const draft = session.courses?.find(r => r.id === cmd.id);
    return { source: draft || source, edited: !!draft, scripts, bank, width };
  }
  if (cmd.action === 'examples') return api('examples', cmd);
  if (cmd.action === 'record_example') return api('record', { save: cmd.save || session.checkpoint });
  if (cmd.action === 'checkpoints') {
    const q = String(cmd.search || '').toLowerCase();
    return { checkpoints: catalog.checkpoints.filter(c => searchText(c).includes(q))
      .map(c => ({ save: c.name, scene: c.scene, place: checkpointName(c), life: c.life })) };
  }
  let result;
  if (cmd.action === 'capture') {
    if (!session.paused) throw new Error('Pause on the picture you want to use');
    const frame = session.frame;
    if (cmd.frame != null && cmd.frame !== frame) throw new Error('The frame changed. Read the screen again.');
    const copy = document.createElement('canvas');
    copy.width = 240;
    copy.height = 160;
    const ctx = copy.getContext('2d');
    ctx.drawImage(screen, 0, 0);
    return { frame, ...capture(ctx.getImageData(0, 0, 240, 160).data, cmd) };
  }
  if (cmd.action === 'lines') return lines.inspect(cmd);
  if ((lines.busy || scripts.busy) && !['pause', 'view', 'inspect', 'history', 'sun'].includes(cmd.action))
    throw new Error('Wait until the script has finished installing');
  if (cmd.action === 'retime') return trials.retime(cmd);
  if (rooms.handles(cmd)) return rooms.command(cmd);
  if (['stage', 'example', 'try_course', 'try_project', 'end_trial'].includes(cmd.action)) {
    result = await trials.command(cmd);
    movie.set(null);
    await refresh(true);
    if (cmd.action === 'example') trace.present(cmd, result);
    if (cmd.action === 'stage') {
      if (result.trial.caller) {
        await rooms.open(cmd.scene);
        toast(result.invoked != null ? 'Script ' + cmd.scene + ' ran from ' + result.trial.caller +
          ' at frame ' + result.invoked + '. Now in ' + result.scene + '.' :
          'No recent call to ' + cmd.scene + ' from ' + result.trial.caller + '.');
      } else if (result.arrived) await rooms.open();
      else toast('The script redirected to scene ' + (result.scene || 'unknown') + '.');
    }
    return result;
  }
  if (cmd.action === 'compare') {
    result = await comparison.command(cmd);
  } else if (cmd.action === 'open') {
    if ((session.parked || marks.length || scripts.dirty || lines.dirty || mods.dirty) && !cmd.discard) throw new Error('This tab has saved frames. Confirm discard before switching checkpoints.');
    result = await load(cmd.save);
  } else {
    const change = cmd.action === 'direct' ? !!cmd.changes || cmd.seek != null : ['rewrite', 'swap_reward', 'demonstrate', 'watch', 'follow', 'apply_script', 'apply_scripts', 'revert_script', 'place_player', 'install_mod', 'remove_mod', 'apply_c', 'revert_c'].includes(cmd.action);
    const before = change ? screen.toDataURL() : null;
    result = cmd.action === 'rewrite' ? await lines.rewrite(cmd) : scripts.handles(cmd) ? await scripts.command(cmd) :
      cPanel.handles(cmd) ? await cPanel.command(cmd) : await session.command(cmd);
    const saved = result.bookmark || result.undo;
    if (saved) pictures.set(saved.id, before || screen.toDataURL());
    if (cmd.action === 'restore' || cmd.action === 'rewind') {
      await scripts.restored();
      await lines.restored();
      await rooms.restored();
      await mods.restore();
    }
    if (['step', 'pause', 'edit', 'move'].includes(cmd.action) || (change && !cmd.preview)) await rooms.refresh();
    if (!cmd.preview && (result.restored || result.changedIds)) await cues.refresh();
    if (result.witness) trace.present(cmd, result);
    if (result.interrupted) toast('Input interrupted. You have control.');
  }
  if (!['view', 'history', 'inspect', 'sun', 'mod', 'script', 'scripts', 'links', 'rewards', 'project', 'export_ips', 'c_source', 'export_c'].includes(cmd.action)) await refresh(true);
  return result;
}
async function edit(cmd) {
  const result = await execute(cmd);
  await execute({ action: 'step', steps: [{ frames: 1 }] });
  toast(result.changes.length === 1 ? result.changes[0].path + ' updated' : 'Moved. Select the saved frame to undo.');
}
const step = () => execute({ action: 'step', steps: [{ frames: 1 }] });
const rewind = () => execute({ action: 'rewind', frames: 60 });
const toggle = () => execute({ action: session.paused ? 'play' : 'pause' });
const mark = () => execute({ action: 'mark' });
$('toggle').onclick = run(toggle);
$('back').onclick = run(rewind);
$('frame').onclick = run(step);
$('mark').onclick = run(mark);
$('audio').onclick = run(async () => {
  sounds = !sounds;
  await session.enableSound(sounds);
  $('audio').innerHTML = icon(sounds ? 'sound' : 'mute');
  $('audio').setAttribute('aria-pressed', sounds);
});
$('help').onclick = () => $('keys').showModal();
$('sun').oninput = () => { $('lux').textContent = $('sun').value; };
$('sun').onchange = run(() => execute({ action: 'sun', level: Number($('sun').value) }));
$('time').oninput = () => {
  seeking = true;
  const frame = timeline[Number($('time').value)];
  $('now').textContent = frame ? 'Frame ' + frame.frame : 'Now';
};
$('time').onchange = run(async () => {
  const target = timeline[Number($('time').value)];
  seeking = false;
  if (target) await execute({ action: 'restore', id: target.id });
});
$('tasks').onclick = run(async () => {
  all = !all;
  $('tasks').textContent = all ? 'Visible only' : 'All tasks';
  $('tasks').setAttribute('aria-pressed', all);
  await refresh(true);
});
$('filter').oninput = run(() => { first = 0; $('fields').scrollTop = 0; return inspect(true); });
for (const [button, delta] of [['next', 80], ['prev', -80]]) {
  $(button).onclick = run(() => { first = Math.max(0, first + delta); $('fields').scrollTop = 0; return inspect(true); });
}

function point(e) {
  const b = screen.getBoundingClientRect();
  return [Math.floor((e.clientX - b.x) * 240 / b.width), Math.floor((e.clientY - b.y) * 160 / b.height)];
}
function hit(x, y) {
  return diagram.filter(a => {
    if (!a.box) return false;
    const [l, t, w, h] = a.box;
    return x >= l && x < l + w && y >= t && y < t + h;
  }).sort((a, b) => a.box[2] * a.box[3] - b.box[2] * b.box[3])[0];
}
screen.onpointerdown = e => {
  if (!session.ready || e.button !== 0) return;
  const [x, y] = point(e);
  const a = hit(x, y);
  if (!a) return;
  screen.setPointerCapture(e.pointerId);
  const ready = select(a.ref);
  ready.catch(report);
  holding = { a, x, y, ready };
  outline(a);
};
screen.onpointermove = e => {
  const [x, y] = point(e);
  if (!holding) {
    const a = hit(x, y);
    screen.style.cursor = a?.position ? 'grab' : a ? 'pointer' : 'default';
    outline(a || (session.paused && diagram.find(t => t.ref === active)));
    return;
  }
  if (!holding.a.position) return;
  const { a, x: x0, y: y0 } = holding;
  const [l, t, w, h] = a.box;
  const ghost = $('ghost');
  ghost.hidden = false;
  Object.assign(ghost.style, { left: (l + x - x0) / 2.4 + '%', top: (t + y - y0) / 1.6 + '%',
    width: w / 2.4 + '%', height: h / 1.6 + '%' });
  ghost.textContent = (x - x0) + ', ' + (y - y0);
};
screen.onpointerup = run(async e => {
  const drag = holding;
  holding = null;
  $('ghost').hidden = true;
  if (!drag?.a.position) return;
  const [x, y] = point(e);
  const dx = x - drag.x, dy = y - drag.y;
  if (x < 0 || x >= 240 || y < 0 || y >= 160 || Math.abs(dx) + Math.abs(dy) < 2) return;
  await drag.ready;
  await edit({ action: 'move', ref: drag.a.ref, dx, dy, name: 'Before moving ' + pretty(drag.a.name) });
});
screen.onpointercancel = () => { holding = null; $('ghost').hidden = true; };
screen.onpointerleave = () => { if (!holding) outline(session.paused && diagram.find(a => a.ref === active)); };

let keys = 0;
const mapping = { KeyZ: 1, KeyX: 2, ShiftLeft: 4, Enter: 8, ArrowRight: 16, ArrowLeft: 32,
  ArrowUp: 64, ArrowDown: 128, KeyS: 256, KeyA: 512 };
addEventListener('keydown', e => {
  if (e.metaKey || e.ctrlKey || e.altKey || !session.ready || document.querySelector('dialog[open], #peek.on')
      || /INPUT|TEXTAREA|SELECT/.test(e.target.tagName) || e.defaultPrevented) return;
  const bit = mapping[e.code];
  const action = { Space: toggle, KeyR: rewind, Period: step, KeyM: mark }[e.code];
  if (!bit && !action) return;
  if (e.target.tagName === 'BUTTON' && e.code === 'Enter') return;
  e.preventDefault();
  if (e.repeat) return;
  if (action) run(action)();
  else {
    if (session.paused) run(toggle)();
    session.input(keys |= bit);
  }
});
addEventListener('keyup', e => { if (mapping[e.code]) session.input(keys &= ~mapping[e.code]); });
addEventListener('blur', () => session.input(keys = 0));

function searchText(c) {
  return [c.name, c.scene, checkpointName(c), catalog.labels[c.scene]?.place, ...(c.tasks || [])].join(' ').toLowerCase();
}
async function switchTo(save) {
  if ((session.parked || marks.length || scripts.dirty || lines.dirty || mods.dirty) && !confirm('Loading a checkpoint clears this tab’s edits and saved frames. Continue?')) return;
  $('picker').close();
  await execute({ action: 'open', save, discard: true });
}
function renderPicker() {
  const q = $('find').value.toLowerCase().trim();
  $('checkpoints').replaceChildren();
  for (const item of catalog.checkpoints) {
    if (!searchText(item).includes(q)) continue;
    const b = node('button', undefined, 'checkpoint');
    if (item.name === session.checkpoint) b.classList.add('on');
    if (item.thumbnail) {
      const img = new Image();
      img.alt = '';
      img.loading = 'lazy';
      img.src = '/play/thumb/' + encodeURIComponent(item.name);
      b.append(img);
    }
    b.append(node('strong', checkpointName(item)), node('small', item.name + ' · ' + item.scene));
    b.onclick = run(() => switchTo(item.name));
    $('checkpoints').append(b);
  }
  if (!q) {
    const fresh = node('button', 'New game', 'checkpoint');
    fresh.onclick = run(() => switchTo(null));
    $('checkpoints').append(fresh);
  }
  if (!$('checkpoints').childElementCount) $('checkpoints').textContent = 'No matching checkpoints';
}
$('restart').onclick = run(() => switchTo(session.checkpoint));
$('browse').onclick = run(async () => {
  if (session.ready && !session.paused) await execute({ action: 'pause' });
  $('find').value = '';
  renderPicker();
  $('picker').showModal();
  $('find').focus();
});
$('find').oninput = renderPicker;

async function main() {
  await fetchCatalog();
  if (!catalog.ready || catalog.build.busy) {
    $('place').textContent = 'Play and edit';
    $('message').textContent = !catalog.rom ? 'Place your own baserom.gba in the project first.'
      : catalog.build.error || catalog.build.label || 'Prepare the browser port and checkpoint previews once to begin.';
    $('build').hidden = !catalog.rom || catalog.build.busy;
    if (catalog.build.busy) setTimeout(run(main), 1500);
    return;
  }
  const requested = new URL(location.href).searchParams.get('save');
  const incoming = new URL(location.href).searchParams.get('project');
  const pick = requested === 'fresh' ? null : requested || catalog.checkpoints.find(c => c.name === '0070.sav')?.name || catalog.checkpoints[0]?.name;
  await execute({ action: 'open', save: pick });
  // Browser tests and the MCP server's own session pair through this, not a click.
  window.studioGame = { command: execute, connect, get frame() { return session.frame; },
    get paired() { return !!pairing; } };
  await reconnect();
  const local = new URL(location.href).searchParams.get('local');
  run(async () => {
    const { projects } = await execute({ action: 'library' });
    for (const item of projects) $('library').add(new Option(item.title, item.key));
    $('library').hidden = !projects.length;
    $('library').onchange = run(async () => {
      const key = $('library').value;
      $('library').value = '';
      if (key && await trials.confirmExit(true, false)) await execute({ action: 'open_project', key, discard: true });
    });
    if (local && !incoming) {
      const params = new URL(location.href).searchParams;
      const at = params.get('at');
      if (at != null && !/^\d{1,5}$/.test(at)) throw new Error('Invalid input count');
      await execute({ action: 'open_project', key: local, at: at == null ? undefined : Number(at),
                      take: params.get('take') ?? undefined });
      if (params.get('edit') === 'motion') $('view-cues').click();
      if (at == null && params.get('watch') === '1') await movie.open(true);
    }
  })();
  if (incoming) {
    const url = new URL(location.href);
    url.searchParams.delete('project');
    history.replaceState(null, '', url);
    run(async () => {
      if (!/^[0-9a-f-]{36}$/i.test(incoming)) throw new Error('Invalid Studio project key');
      const key = 'play-project:' + incoming;
      const value = sessionStorage.getItem(key);
      if (!value) throw new Error('Reopen this project from Studio');
      await trials.loadProject(JSON.parse(value));
      sessionStorage.removeItem(key);
    })();
  }
  const link = /^([a-z_]+)\/(\d+)$/.exec(new URL(location.href).searchParams.get('uses') || '');
  if (link && !local && !incoming) run(() => scripts.links.open({ kind: 'item', category: link[1], item: +link[2] }))();
  const fn = new URL(location.href).searchParams.get('function');
  if (fn) run(() => trace.open(fn))();
  const params = new URL(location.href).searchParams;
  if (params.has('room') && !fn && !link && !local && !incoming) run(() => rooms.openLink(params))();
  let refreshing = false;
  setInterval(async () => {
    if (document.hidden || !session.ready || session.paused || refreshing || seeking || scripts.busy) return;
    refreshing = true;
    try { await refresh(); } catch (e) { /* a task may end before its inspection */ }
    finally { refreshing = false; }
  }, 320);
}
$('build').onclick = run(async () => {
  const r = await post('/api/play/build', {});
  if (r.error) throw new Error(r.error);
  $('build').hidden = true;
  $('message').textContent = 'Preparing the game…';
  setTimeout(run(main), 1000);
});

// Pairing is explicit and temporary. The tab never sees the secret used
// by the stdio client. JS mods run only inside QuickJS in the worker.
let pairing = null;
const pointing = createPointing({ session, execute, screen, run, point, hit, pretty, toast,
  selected: () => active, paired: () => !!pairing });
const takes = createTakes({ session, execute, run, toast, paired: () => !!pairing });
const agentLabels = {
  take: 'Read your play', try_take: 'Replayed your inputs',
  direction: 'Read your marks',
  equipment: 'Read equipment effects', course: 'Read a course', try_course: 'Tried a bike course',
  examples: 'Found C examples', example: 'Replayed a call', record_example: 'Recorded a checkpoint',
  watch: 'Traced a C call', follow: 'Followed a field change',
  mod: 'Inspected JavaScript', install_mod: 'Installed a live mod', remove_mod: 'Stopped a live mod',
  library: 'Listed local projects', open_project: 'Opened a local project',
  try_project: 'Opened a project', demonstrate: 'Played an example', stage: 'Tried a room', end_trial: 'Resumed the parked game',
  direct: 'Directed a scene', capture: 'Captured the screen', lines: 'Read game text', rewrite: 'Changed game text',
  rewards: 'Read a reward table', swap_reward: 'Changed a reward',
  links: 'Followed a script link', project: 'Read script changes', apply_scripts: 'Applied script changes',
  rooms: 'Searched the rooms', room: 'Read a room', edit_room: 'Changed a placement', redirect: 'Changed a destination',
  place_player: 'Moved the entrance', compare: 'Checked in mGBA', c_source: 'Read C', apply_c: 'Ran edited C', revert_c: 'Undid a C edit', export_c: 'Exported C edits', scripts: 'Checked recent scripts', script: 'Read script source', apply_script: 'Applied a script',
  retime: 'Checked input timing', revert_script: 'Reset a script', export_ips: 'Exported an IPS patch',
  view: 'Looked at the game', checkpoints: 'Searched the save bank', open: 'Opened a checkpoint',
  play: 'Handed back the controls', pause: 'Paused', step: 'Played input', move: 'Moved an actor',
  edit: 'Edited a field', history: 'Read saved frames', mark: 'Kept a frame', restore: 'Returned to a saved frame',
  forget: 'Removed a bookmark', rewind: 'Rewound', sun: 'Set sunlight', inspect: 'Read actor state',
};
async function bridge(action, payload) {
  const r = await fetch('/api/play/agent/' + action, { method: 'POST', headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(payload), keepalive: action === 'leave' || action === 'suspend' });
  const body = await r.json();
  if (!r.ok) throw new Error(body.error || 'Could not reach Studio');
  return body;
}
function showPairing(key) {
  pairing = key;
  if (!key) pointing.reset();
  $('activity').hidden = !key;
  $('connect').setAttribute('aria-pressed', !!key);
  $('connect').lastChild.textContent = key ? 'Agent connected' : 'Connect agent';
  $('activity-text').textContent = 'Ready for a command';
}
const PAIRED = 'studio-agent-key';
async function disconnect() {
  const key = pairing;
  if (!key) return;
  sessionStorage.removeItem(PAIRED);
  showPairing(null);
  if (session.ready) session.command({ action: 'pause' }).catch(() => {});
  await bridge('leave', { key }).catch(() => {});
}
// A reload of this tab, or a Studio restart, keeps the pairing: the page
// suspends it on pagehide and resumes it with the key this tab keeps.
async function connect(owner = 'person') {
  const { key } = await bridge('pair', { owner });
  sessionStorage.setItem(PAIRED, key);
  showPairing(key);
  listen(key);
  return { paired: true, owner };
}
async function reconnect() {
  const key = sessionStorage.getItem(PAIRED);
  if (!key || pairing) return false;
  try {
    await bridge('resume', { key });
  } catch (e) {
    sessionStorage.removeItem(PAIRED);
    if (!(e instanceof TypeError)) toast(e.message + '. Reconnect to share this tab.', true);
    return false;
  }
  showPairing(key);
  listen(key);
  return true;
}
async function agentCommand(cmd) {
  if (!cmd || !Object.hasOwn(agentLabels, cmd.action)) throw new Error('Unknown Studio action');
  if (cmd.action === 'demonstrate') {
    // Long play-speed runs exceed the local tool's response deadline.
    if (cmd.fast == null) cmd.fast = true;
    if (!cmd.fast) {
      const state = await session.command({ action: 'view' });
      const at = state.recording?.position || 0;
      if ((cmd.until ?? state.recording?.length ?? 0) - at > 1200)
        throw new Error('At play speed choose a point up to 1,200 input reads from here, or set fast.');
    }
  }
  const result = await execute(cmd);
  if (cmd.action === 'view') {
    if (session.setup) result.trial = session.setup;
    result.checkpoint = session.checkpoint;
    result.place = $('place').textContent;
    if (pointing.summary()) result.marks = pointing.summary();
    if (cmd.image !== false) result.image = screen.toDataURL('image/png').split(',')[1];
  }
  if (cmd.action === 'inspect' && session.paused && diagram.some(a => a.ref === cmd.ref)) await select(cmd.ref);
  if (cmd.action === 'inspect') {
    const name = diagram.find(a => a.ref === cmd.ref)?.name;
    const id = name && await atlasEntry(name);
    if (id) result.atlas = '/atlas#' + id;
  }
  if (result.changes?.length && !result.preview) {
    const change = result.changes[0];
    await select(change.ref);
    $('activity-text').textContent = pretty(change.actor) + ' · ' + result.changes.map(c => c.path + ' ' + c.from + ' → ' + c.to).join(', ');
  } else {
    const detail = result.preview ? 'Previewed an edit' : agentLabels[cmd.action];
    $('activity-text').textContent = detail + (result.frame !== undefined ? ' · frame ' + result.frame : '');
  }
  return result;
}
async function listen(key) {
  try {
    while (pairing === key) {
      const { id, command, resume } = await bridge('poll', { key });
      if (resume && pairing === key) await bridge('resume', { key });
      if (!id || pairing !== key) continue;
      let result;
      try { result = await agentCommand(command); }
      catch (e) { result = { error: e.message }; $('activity-text').textContent = e.message; }
      if (pairing === key) await bridge('result', { key, id, result });
    }
  } catch (e) {
    if (pairing !== key) return;
    // Studio itself went away (a restart): wait for it and resume.
    for (let i = 0; e instanceof TypeError && i < 60 && pairing === key; i++) {
      await new Promise(done => setTimeout(done, 1000));
      try {
        await bridge('resume', { key });
        return listen(key);
      } catch (again) { e = again; }
    }
    if (pairing === key) {
      sessionStorage.removeItem(PAIRED);
      showPairing(null);
      toast(e.message + '. Reconnect to share this tab.', true);
    }
  }
}
$('connect').onclick = run(async () => {
  if (pairing) return disconnect();
  if (!session.ready) throw new Error('Wait for the game to start');
  $('pair').showModal();
});
$('copy').onclick = run(async () => {
  await navigator.clipboard.writeText($('mcp-command').textContent);
  $('copy').textContent = 'Copied';
});
$('allow').onclick = run(async () => {
  await connect('person');
  $('pair').close();
});
$('takeover').onclick = run(disconnect);
addEventListener('pagehide', () => {
  if (pairing) bridge('suspend', { key: pairing }).catch(() => {});
});
addEventListener('pageshow', e => {
  if (e.persisted && pairing) bridge('resume', { key: pairing }).catch(() => {});
});
main().catch(report);
