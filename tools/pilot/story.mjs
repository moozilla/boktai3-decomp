// Story-order helpers for the continuous playthrough (tools/pilot/continuous.mjs).
// Goals come from the game's own state: the story counter (gGameVariables
// +0x3C), the scene id, the scene's doors and their extracted conditions
// (build/assets/stages.json), and the scripts that raise the story value
// (tools/assets/story.py). The bank saves (tools/portcov/bank.json) are only a
// map of which scene and story value come next.
import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { root } from '../autopilot/lib/rom.mjs';
import { routeDistances, storyEntrances } from '../autopilot/route-entrances.mjs';
import { lookaheadFight } from './tactics/lookahead.mjs';
import { toward } from './pilot.mjs';

const python = fs.existsSync(path.join(root, 'build/venv/bin/python')) ? path.join(root, 'build/venv/bin/python') : 'python3';
function generated(file, args) {
  const out = path.join(root, file);
  if (!fs.existsSync(out)) {
    const r = spawnSync(python, args, { cwd: root, encoding: 'utf8', maxBuffer: 1 << 28 });
    if (r.status !== 0) throw new Error(`Could not generate ${file}: ${r.stderr}`);
    if (r.stdout && !fs.existsSync(out)) { fs.mkdirSync(path.dirname(out), { recursive: true }); fs.writeFileSync(out, r.stdout); }
  }
  return JSON.parse(fs.readFileSync(out, 'utf8'));
}
export const STAGES = generated('build/assets/stages.json', ['tools/assets/stages.py', 'json']);
export const STORY = generated('build/autopilot/story.json', ['tools/assets/story.py', '--json']).sort((a, b) => a.value - b.value);
export const BANK = JSON.parse(fs.readFileSync(path.join(root, 'tools/portcov/bank.json'), 'utf8'));
const stageIndex = new Map(STAGES.map(s => [s.scene, s]));
export const stageOf = scene => stageIndex.get(scene) ?? { scene, doors: [], entrances: [], items: [] };

// The first bank checkpoint past `story` (the map of what comes next).
export const nextBankBeat = story => BANK.find(b => b.story > story);

// The next story value and the scene whose script sets it, as in the
// Autopilot (story.py setters; else a first-visit entrance gated on it).
export function nextBeat(story) {
  const beat = STORY.find(e => e.value > story);
  const setter = beat?.setters.find(e => e.scene !== null && stageIndex.has(e.scene));
  if (setter) return { value: beat.value, scene: setter.scene };
  const threshold = beat && `progress<${beat.value}`;
  for (const st of beat ? STAGES : []) for (const door of st.doors)
    if (stageIndex.has(door.scene) && door.cond?.some(c => c.replace(/[()\s]/g, '') === threshold))
      return { value: beat.value, scene: door.scene };
  return beat ? { value: beat.value, scene: null } : undefined;
}

const MENU_POLICY = { password: 'no', gameStart: 'new' };
const hasPlayer = p => Boolean(p.$.gPlayers[0]) && p.lib.tasks().some(t => !t.dead && t.update === 'Player_Update');
export const locked = p => Boolean((p.$.gPlayers[0]?.statusFlags ?? 0x40000) & 0x40000);

// Advance title menus, name entry, dialogue and cutscenes until Django stands
// in the field with no message for `quiet` frames and `ready(p)` holds.
export function* untilControl(p, { ready = () => true, quiet = 90, limit = 30000, log = () => {} } = {}) {
  const L = p.lib, msg = L.message(), end = p.frame + limit;
  let stuck = 0, same = 0, last = -1;
  for (let calm = 0; p.frame < end;) {
    const step = yield* L.menuStep(MENU_POLICY);
    if (step) { log({ menu: step.menu, keys: step.keys.length }); calm = 0; continue; }
    if (msg.open && same >= 2) {
      for (let i = 0; i < 4 && msg.open; i++) { yield* p.hold('b', 2); yield* p.wait(30); }
      same = 0; last = -1; calm = 0; continue;
    }
    if (msg.open) {
      const id = msg.id;
      yield* L.advanceText(600);
      same = msg.open && msg.id === id && id === last ? same + 1 : msg.open && msg.id === id ? 1 : 0;
      last = id; calm = 0; continue;
    }
    same = 0; last = -1;
    yield* p.wait(1);
    const hub = p.lib.hub();
    const field = hasPlayer(p) || Boolean(hub?.ready);
    calm = field && (hub?.ready || !locked(p)) && ready(p) ? calm + 1 : 0;
    if (calm >= quiet) return true;
    stuck = field ? 0 : stuck + 1;
    if (stuck && stuck % 180 === 0) {
      const key = ['b', 'start', 'b', 'start', 'a'][(stuck / 180) % 5];
      log({ unstick: key, frames: stuck });
      yield* p.hold(key, 2);
    }
  }
  return false;
}

// Doors of the current scene whose conditions hold now and whose box is live.
// (observe() lists each door box with its stage links.)
export function liveDoors(p) {
  const boxes = new Set(p.lib.boxes().map(b => b.name));
  return p.observe().doors.flatMap(b => b.links ?? []).filter(d => d.allowed && boxes.has(d.box));
}

// Doors ranked by hops to `goal` scene (route-entrances.mjs over stages.json).
export function doorsToward(p, goal, { failed = new Set(), milestone } = {}) {
  const allow = d => !d.cond?.length || p.lib.conditionsAllow(d.cond);
  const entrances = milestone !== undefined && milestone > p.story ?
    storyEntrances(stageOf(goal), milestone, p.lib.conditionsAllow) : undefined;
  const distances = routeDistances(STAGES, goal, failed, null, entrances, allow);
  return liveDoors(p).filter(d => !failed.has(`${p.scene}:${d.box}`))
    .map(d => ({ ...d, hops: distances.get(`${d.scene}@${d.entrance ?? '?'}`) ?? distances.get(d.scene) ??
      (d.scene === goal ? 0 : Infinity) }))
    .filter(d => d.hops < Infinity).sort((a, b) => a.hops - b.hops);
}

// Living enemies the room's registry reports (observe.mjs enemies()).
export const foes = p => p.observe().enemies.filter(e => e.life === undefined || e.life > 0);
export const nearest = (p, list = foes(p)) => {
  const at = p.position;
  if (!at || !list.length) return null;
  return list.reduce((a, b) => Math.hypot(a.x - at.x, a.z - at.z) <= Math.hypot(b.x - at.x, b.z - at.z) ? a : b);
};

// Clear the room's enemies with the lookahead: an attack only when its trial
// connects with no damage over the horizon, else wait or step clear.
export function* clearRoom(p, { frames = 3600, horizon = 50, name = null, done = q => !foes(q).length, ...options } = {}) {
  // name false: an incidental contact on the way, scored by the room only
  // (no named fight whose objective must finish).
  const fight = name ?? `scene ${p.scene} enemies`;
  if (name !== false) p.beginFight(fight);
  const r = yield* lookaheadFight(p, { target: q => nearest(q), done, frames, horizon, commit: true,
    approach: q => { const t = nearest(q); return t && q.position ? toward(q.position, t) : null; },
    seek: { after: 60, frames: [8, 16] }, ...options });
  if (name !== false) p.endFight(r.done);
  return r.done;
}

// Items the stage places now (conditions hold) that are not in the bags yet.
export function openItems(p) {
  return stageOf(p.scene).items.filter(it => it.x !== undefined && it.item >= 0 && !it.random &&
    (!it.cond?.length || p.lib.conditionsAllow(it.cond)));
}

// Cells Django has stood near (per scene), and the open cell farthest from them.
function mark(p, walked, scene) {
  if (!walked.has(scene)) walked.set(scene, new Set());
  const at = p.position && p.lib.cellOf(p.position.x, p.position.z);
  if (at) walked.get(scene).add(at.join(','));
}
function unwalked(p, cells = new Set()) {
  const grid = p.lib.grid();
  if (!grid || !p.position) return null;
  const here = p.lib.cellOf(p.position.x, p.position.z);
  const seen = [...cells, here.join(',')].map(k => k.split(',').map(Number));
  // Door boxes are not swept: walking into one leaves the room.
  const doorCell = c => p.observe().doors.some(b => c.x >= b.x0 >> 8 && c.x <= (b.x1 - 1) >> 8 && c.z >= b.z0 >> 8 && c.z <= (b.z1 - 1) >> 8);
  let best = null, far = 3;
  for (const c of grid.cells) {
    if (!c.open || c.flags & 0x40 || doorCell(c)) continue;
    const d = Math.min(...seen.map(([x, z]) => Math.abs(x - c.x) + Math.abs(z - c.z)));
    if (d > far) { far = d; best = [c.x, c.z]; }
  }
  return best;
}

// Play room by room until goal(p): advance dialogue, clear enemies with the
// lookahead, take the items the story's next setter room offers, and walk
// the door whose route (stages.json, conditions as they hold now) reaches
// the scene that raises the story to its next value.
export const close = (p, range) => {
  const at = p.position;
  return at ? foes(p).filter(e => Math.hypot(e.x - at.x, e.z - at.z) < range && Math.abs((e.y ?? at.y) - at.y) < 128) : [];
};

export function* advance(p, { goal, rooms = 400, log = () => {}, fightFrames = 2400, clear = false, near = 200, idleRooms = 40, talk = true, heal = false } = {}) {
  const failed = new Set(), visited = new Set(), tried = new Set(), walked = new Map(), sweeps = new Map();
  let storyAt = p.story, idle = 0, lastScene = null;
  const arrivals = new Map();
  for (let room = 0; room < rooms; room++) {
    if (!(yield* untilControl(p, { log }))) { log({ stop: 'no control' }); return false; }
    if (goal(p)) return true;
    const scene = p.scene, beat = nextBeat(p.story);
    // A story beat opens doors: what failed before may not now.
    if (p.story !== storyAt) { storyAt = p.story; idle = 0; failed.clear(); }
    const arrived = scene !== lastScene;
    if (arrived) arrivals.set(scene, (arrivals.get(scene) ?? 0) + 1);
    lastScene = scene;
    if (arrived && ++idle > idleRooms) { log({ stop: `no story progress in ${idleRooms} rooms` }); return false; }
    visited.add(scene);
    log({ room: scene, story: p.story, beat, life: p.life });
    // Healing, only where the segment allows it (outside fights): an item
    // from the pause menu whose use raises life (menuSearch, as the Autopilot).
    if (heal && p.position && p.life < 0.5 * p.status().player.maxLife && p.lib.bags().items.length) {
      const before = p.life;
      const r = yield* p.lib.menuSearch(() => p.life > before,
        { max: 300, page: 1, keys: ['down', 'right', 'up', 'left', 'a', 'b'], settle: 90 });
      // The hit monitor only sees HealthBurstEffect_Create; a menu item is
      // counted here so the segment's policy decides.
      if (p.life > before && p.metrics) p.metrics.healingItems++;
      log({ heal: before, to: p.life, done: r.done });
    }
    // Level-up points: spend them as they come (pause menu, status page).
    if (p.position && p.lib.statPoints()) log({ stats: yield* p.lib.spendStatPoints() });
    if (clear && foes(p).length) {
      const ok = yield* clearRoom(p, { frames: fightFrames });
      log({ cleared: ok, left: foes(p).length, life: p.life });
      if (goal(p)) return true;
      if (p.scene !== scene) continue;
    }
    // A world or town map: pick an entry from the menu.
    const hub = p.lib.hub();
    if (hub?.ready) {
      const entries = p.lib.doorBranches(stageOf(scene).doors.filter(d => d.hub !== undefined &&
        (!d.hubMenu || d.hubMenu === hub.kind) && !failed.has(`${scene}:hub${d.hub}`)), d => d.hub)
        .filter(d => !d.cond?.length || p.lib.conditionsAllow(d.cond) !== false);
      const target = beat?.scene != null && beat.scene !== scene ? beat.scene : nextBankBeat(p.story)?.scene;
      const allow = d => !d.cond?.length || p.lib.conditionsAllow(d.cond);
      const distances = target != null ? routeDistances(STAGES, target, new Set(), null, undefined, allow) : new Map();
      const hops = d => d.scene === target ? 0 : distances.get(d.scene) ?? Infinity;
      // In a town whose beat is the town itself (the first San Miguel tour),
      // visit the entries not seen yet.
      const ranked = entries.slice().sort((a, b) => (beat?.scene === scene ?
        ((arrivals.get(a.scene) ?? 0) - (arrivals.get(b.scene) ?? 0)) : 0) || hops(a) - hops(b));
      const entry = ranked[0];
      log({ hub: hub.kind, fac: p.lib.facilities(), entry: entry?.hub, to: entry?.scene, options: ranked.map(d => `${d.hub}>${d.scene}`) });
      if (!entry) { log({ stop: 'no hub entry' }); return false; }
      const r = yield* p.lib.chooseHub(entry.hub);
      if (!r.done) failed.add(`${scene}:hub${entry.hub}`);
      continue;
    }
    if (!p.metrics && p.position) p.beginSegment();
    // People: talk to each once (a town's facilities record the first
    // conversation; the first San Miguel tour needs ten of them).
    if (talk && !foes(p).length) {
      // A second visit talks again: some facilities record a second
      // conversation too (proc 2301 sets r708[0x19c.4][6], which the end of
      // the first San Miguel tour also needs).
      const round = Math.min(2, arrivals.get(scene) ?? 1);
      const person = p.lib.people().find(q => q.enabled && !tried.has(`${scene}:person:${q.id}:${round}`));
      if (person) {
        tried.add(`${scene}:person:${person.id}:${round}`);
        const r = yield* p.lib.interact(person.x, person.z, {});
        log({ talk: person.id, done: r.done, reason: r.reason, lines: r.lines?.length });
        room--;
        continue;
      }
    }
    let toggled = false;
    if (beat?.scene === scene) {
      const item = openItems(p).find(it => !tried.has(`${scene}:${it.x},${it.z}`));
      if (item) {
        tried.add(`${scene}:${item.x},${item.z}`);
        const r = yield* p.lib.collect(item.x, item.z, {});
        log({ collect: item.item, x: item.x, z: item.z, done: r.done, reason: r.reason });
        room--;
        continue;
      }
      // A scripted interactable (a lever, a toggle crate: a pooled
      // interactable with a script) is struck once from a neighboring cell.
      const toggles = [...p.lib.breakables().filter(b => b.script),
        ...p.observe().switches.filter(s => s.kind === 'lever')];
      const toggle = toggles.find(b => !tried.has(`${scene}:toggle:${b.id}`));
      if (toggle) {
        tried.add(`${scene}:toggle:${toggle.id}`);
        const [tx, tz] = p.lib.cellOf(toggle.x, toggle.z), story0 = p.story;
        const state = () => [...p.lib.breakables(), ...p.observe().switches].find(b => b.id === toggle.id)?.state;
        const s0 = state();
        const r = yield* p.lib.hitAt(tx, tz, { hits: 3, stopOnEvent: true, done: () => p.story !== story0 || state() !== s0 });
        log({ toggle: toggle.id, cell: [tx, tz], done: r.done, reason: r.reason, story: p.story });
        // A lever can open a door only for a while: try the forward doors now.
        if (r.done) for (const key of [...failed]) if (key.startsWith(`${scene}:`)) failed.delete(key);
        if (!r.done) { room--; continue; }
        // The toggle script runs when the lever's animation ends (a camera
        // pan to what it opened); wait for control again.
        yield* p.wait(60);
        yield* untilControl(p, { log });
        toggled = true;
      }
      // Walk the room: an area trigger (a cutscene, an Otenko lesson) fires
      // on entry. Visit the open cells farthest from those walked so far.
      const spot = !toggled && unwalked(p, walked.get(scene));
      if (spot && (sweeps.get(scene) ?? 0) < 6) {
        sweeps.set(scene, (sweeps.get(scene) ?? 0) + 1);
        const story0 = p.story;
        const r = yield* p.navigate([spot[0] * 256 + 128, spot[1] * 256 + 128], { frames: 900, stopIf: () => p.story !== story0 });
        mark(p, walked, scene);
        log({ sweep: spot, reached: r.reached, reason: r.reason, story: p.story });
        room--;
        continue;
      }
    }
    let doors = beat?.scene != null ? doorsToward(p, beat.scene, { failed, milestone: beat.value }) : [];
    if (!doors.length || beat.scene === scene) {
      // The beat room is done or the beat is unreachable: leave by the door
      // that leads on toward the next bank checkpoint's scene (the map of
      // what comes next), unvisited scenes first.
      const bank = nextBankBeat(p.story);
      const hops = new Map((bank && bank.scene !== scene ? doorsToward(p, bank.scene, { failed }) : []).map(d => [d.box, d.hops]));
      doors = liveDoors(p).filter(d => !failed.has(`${scene}:${d.box}`))
        .sort((a, b) => visited.has(a.scene) - visited.has(b.scene) || (hops.get(a.box) ?? 99) - (hops.get(b.box) ?? 99));
    }
    const door = doors[0];
    if (!door) { log({ stop: 'no door', scene }); return false; }
    log({ door: door.box, to: door.scene, hops: door.hops, options: doors.map(d => d.box + ">" + d.scene) });
    // Walk; an enemy that comes within `near` units stops the walk and is
    // fought with the lookahead until none is that close, then walk on.
    let r;
    for (let leg = 0; leg < 8; leg++) {
      r = yield* p.navigate(door.box, { frames: 2400, allowPush: failed.has(`${scene}:${door.box}:push`), allowBreak: failed.has(`${scene}:${door.box}:push`), stopIf: () => close(p, near).length > 0 });
      if (r.reached || p.scene !== scene || r.reason !== 'stopped') break;
      const ok = yield* clearRoom(p, { frames: fightFrames, name: false, done: q => !close(q, near + 120).length });
      log({ fought: ok, near: close(p, near + 120).map(e => [e.kind, e.life]), life: p.life });
      if (!ok) {
        // The fight found no safe opening: walk on without stopping.
        r = yield* p.navigate(door.box, { frames: 2400, allowPush: failed.has(`${scene}:${door.box}:push`), allowBreak: failed.has(`${scene}:${door.box}:push`) });
        break;
      }
    }
    if (!r.reached && p.scene === scene && r.reason === 'no path' && !failed.has(`${scene}:${door.box}:push`)) {
      // A first failure: try again letting the navigator push blocks.
      failed.add(`${scene}:${door.box}:push`);
      log({ retry: door.box, push: true });
      room--;
      continue;
    }
    if (!r.reached && p.scene === scene && foes(p).length && !failed.has(`${scene}:clear`)) {
      // A door that stays shut while the room has enemies (a trap room):
      // clear the room, then try the doors again.
      failed.add(`${scene}:clear`);
      const ok = yield* clearRoom(p, { frames: 2 * fightFrames });
      log({ doorShut: door.box, cleared: ok, left: foes(p).length, life: p.life });
      room--;
      continue;
    }
    if (!r.reached && p.scene === scene) { failed.add(`${scene}:${door.box}`); log({ failedDoor: door.box, reason: r.reason }); }
  }
  return goal(p);
}
