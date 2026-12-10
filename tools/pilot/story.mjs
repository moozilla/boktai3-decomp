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
import { lureOntoSwitch } from './tactics/switch-lure.mjs';
import { latchShutter } from './tactics/switch-latch.mjs';
import { roomInfo, trapCells } from './room.mjs';
import { carryTo } from './tactics/carry.mjs';
import { trapToCross, crossDropSwitch } from './tactics/drop-switch.mjs';
import { toward } from './pilot.mjs';

const python = fs.existsSync(path.join(root, 'build/venv/bin/python')) ? path.join(root, 'build/venv/bin/python') : 'python3';
function generated(file, args) {
  const out = path.join(root, file);
  // Regenerated when the generator script is newer than the output.
  const stale = !fs.existsSync(out) || fs.statSync(path.join(root, args[0])).mtimeMs > fs.statSync(out).mtimeMs;
  if (stale) {
    const r = spawnSync(python, args, { cwd: root, encoding: 'utf8', maxBuffer: 1 << 28 });
    if (r.status !== 0) throw new Error(`Could not generate ${file}: ${r.stderr}`);
    if (r.stdout && (!fs.existsSync(out) || fs.statSync(out).mtimeMs < Date.now() - 5000)) { fs.mkdirSync(path.dirname(out), { recursive: true }); fs.writeFileSync(out, r.stdout); }
  }
  return JSON.parse(fs.readFileSync(out, 'utf8'));
}
export const STAGES = generated('build/assets/stages.json', ['tools/assets/stages.py', 'json']);
export const STORY = generated('build/autopilot/story.json', ['tools/assets/story.py', '--json']).sort((a, b) => a.value - b.value);
export const BANK = JSON.parse(fs.readFileSync(path.join(root, 'tools/portcov/bank.json'), 'utf8'));
// Which attack flag each Breakable state answers (LightFixture_OnHit) and the
// lenses and swords that carry each flag (tools/autopilot/breakers.py).
const BREAKERS = (() => {
  const f = path.join(root, 'build/autopilot/breakers.json');
  if (!fs.existsSync(f)) spawnSync(python, [path.join(root, 'tools/autopilot/breakers.py'), f], { cwd: root });
  return JSON.parse(fs.readFileSync(f, 'utf8'));
})();
// The flag a live Breakable's state needs, and an owned lens or sword with it.
export function breakerMeans(p, breakable) {
  const need = BREAKERS.targets.Breakable[breakable.state];
  if (!need) return { need: null };
  const bags = p.lib.bags();
  const lens = BREAKERS.lens.find(l => l.flags & need.flag && bags.lenses.includes(l.id));
  const sword = BREAKERS.weapons.find(w => w.flags & need.flag && bags.swords.includes(w.id));
  return { need: need.flag, lens, sword };
}
// Keyed doors (tools/autopilot/locks.py): scene -> [{ box, bit, item }].
const LOCKS = (() => {
  const f = path.join(root, 'build/autopilot/locks.json');
  if (!fs.existsSync(f)) spawnSync(python, [path.join(root, 'tools/autopilot/locks.py')], { cwd: root });
  return fs.existsSync(f) ? JSON.parse(fs.readFileSync(f, 'utf8')) : {};
})();
const stageIndex = new Map(STAGES.map(s => [s.scene, s]));
export const stageOf = scene => stageIndex.get(scene) ?? { scene, doors: [], entrances: [], items: [] };

// The first bank checkpoint past `story` (the map of what comes next).
export const nextBankBeat = story => BANK.find(b => b.story > story);

// The next story value and the scene whose script sets it, as in the
// Autopilot (story.py setters; else a first-visit entrance gated on it).
// A setter in a shared procedure (story 56: the onfinish of cutscene 28) has
// no scene of its own; story.py lists the scenes whose scripts reach it
// (`via`), and the one nearest `from` (fewest door hops) is the goal, so the
// walk does not wander.
export function nextBeat(story, from = null) {
  const beat = STORY.find(e => e.value > story);
  const setter = beat?.setters.find(e => e.scene !== null && stageIndex.has(e.scene));
  if (setter) return { value: beat.value, scene: setter.scene };
  const via = [...new Set((beat?.setters ?? []).flatMap(e => e.via ?? []))].filter(s => stageIndex.has(s));
  if (via.length) {
    const hops = s => s === from ? 0 : from === null ? 0 : routeDistances(STAGES, s, new Set()).get(from) ?? Infinity;
    const scene = via.map(s => [s, hops(s)]).sort((a, b) => a[1] - b[1])[0][0];
    return { value: beat.value, scene, via };
  }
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
// A skeleton struck down lies hidden at 1 HP (control 0x39,
// SceneActorReaction_TickHiddenTimeout) until its revival delay runs out
// (Skeleton_UpdateDefeat); it neither attacks nor takes ordinary damage then,
// so it is not fought: the walk goes on while it is down.
export const downed = e => e.control === 0x39 && e.life <= 1;
export const foes = p => p.observe().enemies.filter(e => (e.life === undefined || e.life > 0) && !downed(e));
export const nearest = (p, list = foes(p)) => {
  const at = p.position;
  if (!at || !list.length) return null;
  return list.reduce((a, b) => Math.hypot(a.x - at.x, a.z - at.z) <= Math.hypot(b.x - at.x, b.z - at.z) ? a : b);
};

// Where to step to close in on `t`: straight at it when its cell is the next
// one or no path is known, else the centre of the next cell on the path (a
// straight line ran Django into the wall of 3177's pocket at (9,7) while its
// skeletons stood on the far side of the west column).
function wayTo(p, grid, t) {
  const at = p.position, from = [at.x >> 8, at.z >> 8], to = [t.x >> 8, t.z >> 8];
  if (!grid || Math.abs(from[0] - to[0]) <= 1 && Math.abs(from[1] - to[1]) <= 1) return t;
  const path = p.lib.findPath(grid, from, new Set([`${to[0]},${to[1]}`]));
  return path && path.length > 2 ? { x: path[1][0] * 256 + 128, z: path[1][1] * 256 + 128 } : t;
}

// Clear the room's enemies with the lookahead: an attack only when its trial
// connects with no damage over the horizon, else wait or step clear.
export function* clearRoom(p, { frames = 3600, horizon = 50, name = null, done = q => !foes(q).length, ...options } = {}) {
  const grid = p.lib.grid();
  // name false: an incidental contact on the way, scored by the room only
  // (no named fight whose objective must finish).
  const fight = name ?? `scene ${p.scene} enemies`;
  if (name !== false) p.beginFight(fight);
  const r = yield* lookaheadFight(p, { target: q => nearest(q), done, frames, horizon, commit: true,
    approach: q => { const t = nearest(q); return t && q.position ? toward(q.position, wayTo(q, grid, t)) : null; },
    seek: { after: 60, frames: [8, 16] }, escape: { legs: [8, 16, 24] }, attackHorizon: Math.max(horizon, 90), ...options });
  if (name !== false) p.endFight(r.done);
  return r.done;
}

// A lift door: 3391's CD42 (door_949 -> proc 950) fires only with Django at
// the ledge's height (gs[0x32] within 255 of arg7 << 8), and a moving
// platform (gNamedActorManager) waits in the door box at the floor. The
// planner counts the platform's cell as occupied, so walk to an open cell
// beside it, step on with the d-pad and ride it up (about 170 frames there).
export function* rideLift(p, boxName, { log = () => {}, frames = 600 } = {}) {
  const box = p.lib.boxes().find(b => b.name === boxName);
  const lift = box && Array.from(p.$.gNamedActorManager?.slots ?? []).map(o => o?.body?.position)
    .find(q => q && q.x >= box.x0 && q.x < box.x1 && q.z >= box.z0 && q.z < box.z1);
  if (!lift) return false;
  const scene = p.scene, at = { x: lift.x, z: lift.z };
  for (const [dx, dz] of [[0, 280], [0, -280], [280, 0], [-280, 0]]) {
    const r = yield* p.navigate([at.x + dx, at.z + dz], { frames: 900, tolerance: 30 });
    if (p.scene !== scene) return true;
    if (!r.reached) continue;
    yield* p.walkTo(at.x, at.z, { frames: 120, tolerance: 16 });
    yield* p.until(() => p.scene !== scene, frames);
    log({ lift: boxName, from: [dx, dz], scene: p.scene });
    if (p.scene !== scene) return true;
  }
  return false;
}

// A moving floor (MovingPlatform, p.platforms(); play23's pirate-sword-route probe) whose route ends in the door box: walk onto it
// while it is docked at the near end, ride until it docks, then walk into the box.
export function* ridePlatform(p, door) {
  const box = p.observe().doors.find(d => d.name === door);
  if (!box) return false;
  const inBox = q => q.x >= box.x0 && q.x < box.x1 && q.z >= box.z0 && q.z < box.z1;
  const cx = (box.x0 + box.x1) / 2, cz = (box.z0 + box.z1) / 2;
  const floors = p.platforms().sort((a, b) => Math.hypot(a.x - cx, a.z - cz) - Math.hypot(b.x - cx, b.z - cz));
  const floor = floors.find(f => f.points.some(inBox)) ?? floors[0];
  if (!floor) return false;
  const id = floor.id, now = () => p.platforms().find(f => f.id === id);
  if (!floor.points.some(inBox)) {
    // A one-stop floor beside the box: the door is taken by standing on it (proc_946).
    const scene = p.scene;
    const r = yield* p.navigate([floor.x, floor.z], { frames: 900, tolerance: 40 });
    console.log('to floor', JSON.stringify(r.reason ?? r.reached), JSON.stringify(p.position));
    for (const [dx, dz] of [[0, 0], [0, 200], [0, -200], [200, 0], [-200, 0]]) {
      if (p.scene !== scene) break;
      yield* p.walkTo(floor.x + dx, floor.z + dz, { frames: 120, tolerance: 16 });
      yield* p.walkTo(floor.x, floor.z, { frames: 120, tolerance: 16 });
      yield* p.until(() => p.scene !== scene || now()?.player, 120);
      console.log('floor', dx, dz, JSON.stringify(now()), JSON.stringify(p.position));
      yield* p.until(() => p.scene !== scene, 900);
    }
    return p.scene !== scene;
  }
  const far = floor.points.find(inBox);
  const near = floor.points.reduce((a, b) => Math.hypot(b.x - p.position.x, b.z - p.position.z) < Math.hypot(a.x - p.position.x, a.z - p.position.z) ? b : a);
  console.log('ride', id, 'near', JSON.stringify(near), 'far', JSON.stringify(far));
  for (let i = 0; i < 1200 && !(now()?.docked && Math.hypot(now().x - near.x, now().z - near.z) < 64); i++) yield* p.wait(1);
  yield* p.navigate([near.x, near.z], { frames: 600, tolerance: 40 });
  for (let i = 0; i < 1800 && !now()?.player; i++) {
    const f = now();
    if (f?.docked) yield* p.walkTo(f.x, f.z, { frames: 30, tolerance: 16 }); else yield* p.wait(1);
  }
  console.log('aboard', Boolean(now()?.player), p.tick);
  for (let i = 0; i < 1800 && !(now()?.docked && Math.hypot(now().x - far.x, now().z - far.z) < 64); i++) yield* p.wait(1);
  const scene = p.scene;
  yield* p.navigate(door, { frames: 600 });
  return p.scene !== scene;
}

// Walk with a look ahead while the room has enemies: before each `chunk`
// frames of walking, trial the next `horizon` frames of the same walk and
// rewind; a trial that costs life stops the walk with reason 'danger' (a
// skeleton's lunge or bone burst reaches from beyond the stop radius). With no
// enemies in the room it is the plain navigator.
const roomDamage = p => p.summary().rooms.reduce((t, r) => t + r.damage, 0);
// `move` walks (default p.navigate; tactics/carry.mjs passes p.dragTo).
export function* guardedNavigate(p, box, options, { horizon = 60, chunk = 12, move = (t, o) => p.navigate(t, o) } = {}) {
  const budget = options.frames ?? 2400, start = p.frame, scene = p.scene;
  for (;;) {
    const left = budget - (p.frame - start);
    if (!p.metrics || left <= 0) return yield* move(box, { ...options, frames: Math.max(left, 1) });
    // Nothing to guard against yet: walk unguarded until an enemy or a hazard
    // appears (3452's trap shots start about 50 frames after Django's
    // arrival), then guard. One walk, not chunks: a restarted walk loses the
    // navigator's blocked-step detection and its input search (3498's step
    // from (11,10) to (12,10) stalled for 3,600 frames in 12-frame chunks).
    if (!foes(p).length && !p.observe().hazards?.length) {
      const r = yield* move(box, { ...options, frames: left,
        stopIf: () => options.stopIf?.() || foes(p).length > 0 || p.observe().hazards?.length > 0 });
      if (r.reached || p.scene !== scene || r.reason !== 'stopped' || options.stopIf?.()) return r;
      continue;
    }
    p.checkpoint('walk-guard');
    const before = roomDamage(p);
    // The trial stops at the door: a trial that crosses a transition would
    // leave the navigator's per-scene state behind when it is rewound.
    // lib.navigate checks its frame budget only between path legs, so the
    // trial's length is held by stopIf.
    const t0 = p.frame, span = Math.min(horizon, left);
    yield* move(box, { ...options, frames: span, stopIf: () => p.scene !== scene || !p.position || p.frame - t0 >= span });
    const hurt = roomDamage(p) - before;
    p.rewind('walk-guard');
    if (hurt > 0) {
      // A hit with no enemy near (a trap shooter's lane: a shot every 61
      // frames in 3452) is a matter of timing: trial standing `d` frames
      // first, then the same walk, and take the first delay that costs
      // nothing. With an enemy near, stop for the fight as before.
      const wait = close(p, 400).length ? null : yield* safeDelay(p, box, options, move, span, scene);
      if (wait === null) return { reached: false, reason: 'danger' };
      yield* p.wait(wait);
    }
    let n = 0;
    const r = yield* move(box, { ...options, frames: left, stopIf: () => options.stopIf?.() || ++n > chunk });
    if (r.reached || p.scene !== scene || r.reason !== 'stopped' || options.stopIf?.()) return r;
  }
}

// The shortest stand (8..64 frames) after which `span` frames of the walk
// take no damage, by trial and rewind; null when none does.
function* safeDelay(p, box, options, move, span, scene) {
  for (let d = 8; d <= 64; d += 8) {
    p.checkpoint('walk-delay');
    const before = roomDamage(p);
    yield* p.wait(d);
    const t0 = p.frame;
    if (roomDamage(p) === before && p.scene === scene)
      yield* move(box, { ...options, frames: span, stopIf: () => p.scene !== scene || !p.position || p.frame - t0 >= span });
    const hurt = roomDamage(p) - before;
    p.rewind('walk-delay');
    if (!hurt) return d;
  }
  return null;
}

// Items the stage places now (conditions hold) that are not in the bags yet.
export function openItems(p) {
  return stageOf(p.scene).items.filter(it => it.x !== undefined && it.item >= 0 && !it.random &&
    (!it.cond?.length || p.lib.conditionsAllow(it.cond)));
}

// The sword in hand: the equip list entry the selected slot names (slots 0-7
// are swords; Player_RefreshActionEquipment), its equipment record's kind.
export function inHandSword(p) {
  const gs = p.$.gGameState;
  if (!gs || gs.itemSlot > 7) return -1;
  const entry = gs.inventory[gs.itemSlot];
  return entry >= 0 ? gs.itemStorage.itemRecords.equipmentEntries[entry].kind : -1;
}

// Equip a sword from the pause menu by search (the menu's own state decides
// what each key did), as the Autopilot's menuSearch does for items.
export function* equipSword(p, kind) {
  if (inHandSword(p) === kind) return true;
  const r = yield* p.lib.menuSearch(() => inHandSword(p) === kind,
    { max: 400, keys: ['down', 'right', 'up', 'left', 'a', 'r', 'l', 'b'], settle: 20 });
  return r.done && inHandSword(p) === kind;
}

// Cells Django has stood near (per scene), and the open cell farthest from them.
export function mark(p, walked, scene) {
  if (!walked.has(scene)) walked.set(scene, new Set());
  const at = p.position && p.lib.cellOf(p.position.x, p.position.z);
  if (at) walked.get(scene).add(at.join(','));
}
export function unwalked(p, cells = new Set()) {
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

// Light (or freeze) a Breakable with the Solar Gun and an owned lens carrying
// the flag its state answers, as the Autopilot does: put the lens on Quick
// Change (the pause menu's Solar Gun page if it is not there), charge the gun
// in sunlight, shoot from 2, 1 or 3 cells, then go back to the sword.
export const inSun = p => Boolean((p.$.gPlayers[0]?.statusFlags ?? 0) & 0x30);
export const SHOT_ENERGY = 30;
// Sensor thresholds (tools/autopilot/lib/solar.js): bright sun, and the
// harness default (no sun).
export const BRIGHT_LUX = 64, SHADE_LUX = 232;
export function* lightBreakable(p, b, lens, { log = () => {} } = {}) {
  const scene = p.scene;
  // In shade the gun cannot charge: report the need, shoot nothing.
  if (p.lib.weapon().energy < SHOT_ENERGY && !inSun(p)) {
    log({ light: b.id, lens: lens.name, energy: p.lib.weapon().energy, needEnergy: SHOT_ENERGY });
    return { lit: false, needEnergy: SHOT_ENERGY };
  }
  const changed = () => { const x = p.lib.breakables().find(y => y.id === b.id); return !x || x.state !== b.state; };
  let qc = yield* p.lib.quickChange({ gun: true, lens: lens.id });
  if (!qc.done) {
    const m = yield* p.lib.menuSearch(() => p.lib.weapon().lens === lens.id, { max: 300 });
    log({ menu: `lens ${lens.name}`, done: m.done });
    qc = yield* p.lib.quickChange({ gun: true, lens: lens.id });
  }
  const frame = yield* p.lib.equipBestFrame();
  const charge = yield* p.lib.chargeEnergy(SHOT_ENERGY);
  let r = { done: false };
  for (const dist of [2, 1, 3]) {
    r = yield* p.lib.hitAt(b.x >> 8, b.z >> 8, { dist, hits: 4, done: changed, stopOnEvent: true });
    if (changed() || p.scene !== scene) break;
  }
  const lit = changed();
  yield* untilControl(p, { log });
  if (p.scene === scene && p.lib.weapon().gun) yield* p.lib.quickChange({ gun: false });
  log({ light: b.id, lens: lens.name, quickChange: qc.done, frame: frame?.frame ?? frame, energy: charge.energy, lit, reason: r.reason });
  return { lit };
}

// Chests still closed (observe drops opened ones, TriggerManager flags 1).
export const closedChests = p => p.observe().chests;

// Play room by room until goal(p): advance dialogue, clear enemies with the
// lookahead, take the items the story's next setter room offers, and walk
// the door whose route (stages.json, conditions as they hold now) reaches
// the scene that raises the story to its next value.
export const close = (p, range) => {
  const at = p.position;
  // Within less than one terrain level (256) up or down: an enemy on another
  // ledge is out of reach, but a flier is not (3400's bats, category 18,
  // hover 220 above Django's floor; a 128 limit hid them from the walk guard).
  // 3400's 27-point hits on the way to CD25 were not the bats but a popbud's
  // volley (see proximityEmitterCells in tools/autopilot/lib/floor-traps.js).
  return at ? foes(p).filter(e => Math.hypot(e.x - at.x, e.z - at.z) < range && Math.abs((e.y ?? at.y) - at.y) < 240) : [];
};

export function* advance(p, { goal, rooms = 400, log = () => {}, fightFrames = 2400, clear = false, near = 200, idleRooms = 40, talk = true, heal = false, horizon = 50, via = {}, light = [] } = {}) {
  const failed = new Set(), visited = new Set(), tried = new Set(), walked = new Map(), sweeps = new Map();
  let storyAt = p.story, idle = 0, lastScene = null;
  const arrivals = new Map(), entryOf = new Map();
  let taken = null, enteredBy = null;
  // Doors that failed from where this visit's entrance left Django.
  const thisVisit = new Set(), wrongEntrance = new Set();
  // A key detour: the door on the way is locked and the bags lack its key;
  // go to the room that places the key and take it.
  let keyGoal = null;
  // Exploring: the beat room wants something the bags lack (a Breakable whose
  // state needs a lens not owned) or is exhausted. Rooms then open their
  // chests and leave by the least-visited door, until the bags or the story
  // change.
  const owned = () => { const b = p.lib.bags(); return JSON.stringify([b.lenses, b.swords, b.frames, b.accessories, b.valuables]); };
  let explore = false, bagsAt = owned();
  // Escorting a coffin (tactics/carry.mjs): once it is pulled, or when the next
  // beat's room tests the saved tether mode (room.py `carry`), every door is
  // walked pulling it, until a room has no coffin.
  let escort = false, escortBack = null, escortBacks = 0;
  // Sunlit scenes seen (the player's status flags 0x30), and the gun energy a
  // pending shot needs: charge in the nearest sunlit scene, then come back.
  const sunny = new Set();
  let needEnergy = 0;
  for (let room = 0; room < rooms; room++) {
    if (!(yield* untilControl(p, { log }))) { log({ stop: 'no control' }); return false; }
    if (goal(p)) return true;
    const scene = p.scene, beat = nextBeat(p.story, p.scene);
    // A story beat opens doors: what failed before may not now.
    if (p.story !== storyAt) { storyAt = p.story; idle = 0; failed.clear(); for (const k of wrongEntrance) failed.add(k); explore = false; }
    if (owned() !== bagsAt) {
      // Something new in the bags: what wanted it may work now.
      bagsAt = owned(); explore = false;
      for (const key of [...tried]) if (key.includes(':toggle:')) tried.delete(key);
      log({ bags: p.lib.bags() });
    }
    // The status flag (0x10) shows only while the cartridge's sensor reads
    // sun: while a shot waits for energy, hold the sensor in light (as a
    // player would take the game outside) and charge where the flag shows.
    // The sensor changes only while the measurement is off (a room
    // transition: p.setSunWhenIdle), so both engines read the same light.
    if (needEnergy && p.sun !== BRIGHT_LUX) p.setSunWhenIdle(BRIGHT_LUX);
    if (!needEnergy && p.sun !== SHADE_LUX) p.setSunWhenIdle(SHADE_LUX);
    if (needEnergy && p.position && p.sun === BRIGHT_LUX && !p.sunPending) {
      // A measurement takes about 90 frames after the transition.
      yield* p.until(q => inSun(q), 150);
      if (inSun(p) && !sunny.has(scene)) { sunny.add(scene); log({ sunny: scene }); }
      if (inSun(p)) {
        const charge = yield* p.lib.chargeEnergy(needEnergy, { lux: BRIGHT_LUX, restore: BRIGHT_LUX });
        log({ charge: charge.energy, done: charge.done, reason: charge.reason });
        if (charge.done) {
          needEnergy = 0;
          for (const key of [...tried]) if (key.includes(':toggle:')) tried.delete(key);
        }
      }
    }
    const arrived = scene !== lastScene;
    if (arrived) arrivals.set(scene, (arrivals.get(scene) ?? 0) + 1);
    // The door we came in by: a room entered by another door (another
    // entrance, another lift) may reach doors that failed before.
    if (arrived) {
      thisVisit.clear();
      enteredBy = taken && taken.scene !== scene ? taken : null;
      const key = enteredBy ? `${enteredBy.scene}:${enteredBy.box}` : null;
      if (key && entryOf.has(scene) && entryOf.get(scene) !== key)
        for (const k of [...failed]) if (k.startsWith(`${scene}:`) && !wrongEntrance.has(k)) failed.delete(k);
      if (key) entryOf.set(scene, key);
    }
    lastScene = scene;
    if (arrived && ++idle > idleRooms) { log({ stop: `no story progress in ${idleRooms} rooms` }); return false; }
    visited.add(scene);
    log({ room: scene, story: p.story, beat, life: p.life, sun: inSun(p), energy: p.lib.weapon().energy });
    // Healing, only where the segment allows it (outside fights): an item
    // from the pause menu whose use raises life (menuSearch, as the Autopilot).
    if (heal && p.position && p.life < 0.5 * p.status().player.maxLife && p.lib.bags().items.length) {
      const before = p.life;
      const r = yield* p.lib.menuSearch(() => p.life > before,
        { max: 300, page: 1, keys: ['down', 'right', 'up', 'left', 'a', 'b'], settle: 90 });
      // The pilot counts the gain itself (standards.mjs lifeGainCauses: the
      // item's Inventory_RestoreLifePercent); the segment's policy decides.
      log({ heal: before, to: p.life, done: r.done });
    }
    // Level-up points: spend them as they come (pause menu, status page).
    if (p.position && p.lib.statPoints()) log({ stats: yield* p.lib.spendStatPoints() });
    if (clear && foes(p).length) {
      const ok = yield* clearRoom(p, { frames: fightFrames, horizon });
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
    {
      const c = p.position && p.observe().coffin;
      if (!c) escort = false;
      else if (c.attached) escort = true;
      else if (!escort && beat?.scene != null) {
        try { escort = roomInfo(beat.scene, p.story).carry.length > 0; } catch { escort = false; }
        if (escort) log({ escort: beat.scene });
      }
    }
    // A sword lying in a room on the way: a player takes it and equips it
    // when it is newer than the one in hand. Category-6 stage items whose
    // flags have (flags >> 16) & 0xff == 1 are maps, not swords (proc 1122
    // calls GameState_SetMapRevealFlag and prints "You got Map A/B!"): every
    // category-6 placement on the way (2755, 3011, 3187, ...) is one, so this
    // takes nothing until a real sword placement is found.
    // Not while escorting: the coffin's own counter allows 1200 frames on the floor.
    if (p.position && !escort && !close(p, 600).length) {
      const have = p.lib.bags().swords;
      const sword = openItems(p).find(it => it.category === 6 && ((Number(it.flags) >> 16) & 0xff) !== 1 && !have.includes(it.item) && !tried.has(`${scene}:sword:${it.item}`));
      if (sword) {
        tried.add(`${scene}:sword:${sword.item}`);
        const r = yield* p.lib.collect(sword.x, sword.z, {});
        log({ sword: sword.item, done: r.done, reason: r.reason, swords: p.lib.bags().swords });
        if (p.lib.bags().swords.includes(sword.item) && sword.item > inHandSword(p))
          log({ equipSword: sword.item, done: yield* equipSword(p, sword.item), inHand: inHandSword(p) });
        room--;
        continue;
      }
    }
    if (talk && !escort && !foes(p).length) {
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
    // Exploring: open the closed chests here first.
    if (explore) {
      const chest = closedChests(p).find(c => !tried.has(`${scene}:chest:${c.id}`));
      if (chest) {
        tried.add(`${scene}:chest:${chest.id}`);
        const r = yield* p.lib.collect(chest.x, chest.z, {});
        log({ chest: chest.id, x: chest.x, z: chest.z, done: r.done, reason: r.reason });
        room--;
        continue;
      }
    }
    // `light`: scenes on the way whose candles open a door (3522's CD23 and
    // 3675's on the way to 3532's key), handled as in the beat's own scene.
    if (beat?.scene === scene || light.includes(scene)) {
      // A scripted Breakable (a candlestick) answers only the attack flag its
      // state needs: light it with an owned lens; without one, explore.
      const candle = !needEnergy && p.lib.breakables().filter(b => b.script && b.script !== 0x35c)
        .find(b => !tried.has(`${scene}:toggle:${b.id}`));
      if (candle) {
        tried.add(`${scene}:toggle:${candle.id}`);
        const means = breakerMeans(p, candle);
        if (means.lens) {
          const story0 = p.story, { lit, needEnergy: need } = yield* lightBreakable(p, candle, means.lens, { log });
          if (need) { needEnergy = need; tried.delete(`${scene}:toggle:${candle.id}`); }
          if (lit) for (const key of [...failed]) if (key.startsWith(`${scene}:`)) failed.delete(key);
          if (p.story === story0) yield* untilControl(p, { log });
        } else if (means.need) {
          explore = true;
          log({ needs: candle.id, state: candle.state, flag: means.need, explore });
        }
        room--;
        continue;
      }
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
      const toggles = p.observe().switches.filter(s => s.kind === 'lever');
      const toggle = toggles.find(b => !tried.has(`${scene}:toggle:${b.id}`));
      if (toggle) {
        tried.add(`${scene}:toggle:${toggle.id}`);
        const [tx, tz] = p.lib.cellOf(toggle.x, toggle.z), story0 = p.story;
        const state = () => p.observe().switches.find(b => b.id === toggle.id)?.state;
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
      const spot = !toggled && !explore && !escort && unwalked(p, walked.get(scene));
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
    let doors = beat?.scene != null && !explore ? doorsToward(p, beat.scene, { failed, milestone: beat.value }) : [];
    if (needEnergy && sunny.size && !sunny.has(scene)) {
      // To the nearest sunlit scene seen, to charge the gun.
      doors = [...sunny].flatMap(s => doorsToward(p, s, { failed }).map(d => ({ ...d, sun: s })))
        .sort((a, b) => a.hops - b.hops);
    } else if (needEnergy && sunny.has(scene)) {
      // Sunlit here but not where Django stands: walk the room's open cells.
      const spot = unwalked(p, walked.get(scene));
      if (spot && (sweeps.get(`sun:${scene}`) ?? 0) < 6) {
        sweeps.set(`sun:${scene}`, (sweeps.get(`sun:${scene}`) ?? 0) + 1);
        yield* p.navigate([spot[0] * 256 + 128, spot[1] * 256 + 128], { frames: 600, stopIf: () => inSun(p) });
        mark(p, walked, scene);
        room--;
        continue;
      }
    }
    if (doors.length && needEnergy) {
      // (chosen above)
    } else if (explore) {
      // Least-visited scene first, then toward the beat.
      const hops = new Map((beat?.scene != null && beat.scene !== scene ? doorsToward(p, beat.scene, { failed }) : []).map(d => [d.box, d.hops]));
      doors = liveDoors(p).filter(d => !failed.has(`${scene}:${d.box}`))
        .sort((a, b) => (arrivals.get(a.scene) ?? 0) - (arrivals.get(b.scene) ?? 0) || (hops.get(a.box) ?? 99) - (hops.get(b.box) ?? 99));
    } else if (!doors.length || beat.scene === scene) {
      // The beat room is done or the beat is unreachable: leave by the door
      // that leads on toward the next bank checkpoint's scene (the map of
      // what comes next), unvisited scenes first.
      const bank = nextBankBeat(p.story);
      const hops = new Map((bank && bank.scene !== scene ? doorsToward(p, bank.scene, { failed }) : []).map(d => [d.box, d.hops]));
      doors = liveDoors(p).filter(d => !failed.has(`${scene}:${d.box}`))
        .sort((a, b) => visited.has(a.scene) - visited.has(b.scene) || (hops.get(a.box) ?? 99) - (hops.get(b.box) ?? 99));
    }
    if (keyGoal && p.lib.hasItem(keyGoal.item)) { log({ key: keyGoal.item, have: true }); keyGoal = null; }
    if (keyGoal && scene === keyGoal.scene) {
      const it = stageOf(scene).items.find(i => i.category === 0 && i.item === keyGoal.item);
      const r = it ? yield* p.lib.collect(it.x, it.z, {}) : { done: false, reason: 'no item' };
      log({ key: keyGoal.item, collect: r.done, reason: r.reason });
      keyGoal = null;
      room--;
      continue;
    }
    const lock = !keyGoal && doors[0] && p.lib.closedLock(LOCKS[scene] ?? [], doors[0].box);
    if (lock && !p.lib.hasItem(lock.item)) {
      const rooms = STAGES.filter(st => st.scene !== scene && !tried.has(`key:${lock.item}:${st.scene}`) &&
        st.items.some(i => i.category === 0 && i.item === lock.item))
        .map(st => ({ scene: st.scene, doors: doorsToward(p, st.scene, { failed }) }))
        .filter(r => r.doors.length).sort((a, b) => a.doors[0].hops - b.doors[0].hops);
      if (rooms.length) {
        keyGoal = { item: lock.item, scene: rooms[0].scene };
        tried.add(`key:${lock.item}:${rooms[0].scene}`);
        doors = rooms[0].doors;
        log({ locked: lock.box, item: lock.item, toward: keyGoal.scene });
      }
    } else if (lock && !tried.has(`unlock:${scene}:${lock.box}`)) {
      // The key is in the bags: open the door with it (A at the door).
      tried.add(`unlock:${scene}:${lock.box}`);
      const r = yield* p.lib.openKeyDoor(lock, {});
      log({ unlock: lock.box, item: lock.item, done: r.done, reason: r.reason });
      room--;
      continue;
    } else if (keyGoal) {
      const toKey = doorsToward(p, keyGoal.scene, { failed });
      if (toKey.length) doors = toKey;
    }
    // `via` (scene -> door box): the segment names the door out of a room
    // whose fewest-hops door leads to an entrance with no way on (3489's CD23
    // lands in 3665 at entrance 9, which has no path to its CD23), as long as
    // that door is live and has not failed.
    const named = via[scene] && liveDoors(p).find(d => d.box === via[scene] && !failed.has(`${scene}:${d.box}`));
    if (named) doors = [{ ...named, hops: null }, ...doors.filter(d => d.box !== named.box)];
    const door = doors.find(d => !thisVisit.has(d.box));
    if (!door) { log({ stop: 'no door', scene }); return false; }
    log({ door: door.box, to: door.scene, hops: door.hops, options: doors.map(d => d.box + ">" + d.scene) });
    taken = { scene, box: door.box };
    // Walk; an enemy that comes within `near` units stops the walk and is
    // fought with the lookahead until none is that close, then walk on.
    // A walk that would be hit (guardedNavigate) stops too: then the
    // lookahead dodges and fights for a while before the walk resumes.
    let r;
    if (escort && p.observe().coffin) {
      const back = escortBack;
      escortBack = { label: back?.label === 'escort-a' ? 'escort-b' : 'escort-a', key: `${scene}:${door.box}`, scene };
      p.checkpoint(escortBack.label);
      // A room the coffin cannot cross within the room budget (3219's Axe
      // Armor on the short way to 3124): rewind to the door that led here
      // and take another (the movie keeps only the chosen way; the
      // checkpoint restores the metrics too).
      const room = () => { const last = p.summary().rooms.at(-1); return last?.scene === scene ? last.damage : 0; };
      const budget = Math.floor(0.12 * (p.status().player?.maxLife ?? 100));
      const carryOpts = { log, near: Math.max(near, 320), horizon: Math.max(horizon, 60),
        fightFrames: Math.min(fightFrames, 900), giveUp: () => room() > budget };
      r = yield* carryTo(p, door.box, carryOpts);
      if (!r.reached && r.reason === 'gave up' && p.scene === scene && foes(p).length) {
        // Too costly pulled through: take the room again from its door, clearing
        // it first with the coffin down (3112's mummies: 51 pulled through,
        // none fought first).
        p.rewind(escortBack.label);
        log({ carryRetry: door.box, clearFirst: true });
        r = yield* carryTo(p, door.box, { ...carryOpts, clearFirst: 1800 });
      }
      log({ carried: door.box, reached: r.reached, reason: r.reason, scene: p.scene, life: p.life });
      if (r.reason === 'story') continue;
      if (!r.reached && p.scene === scene && back && back.scene !== scene && escortBacks < 4) {
        escortBacks++;
        log({ escortBack: back.key, damage: room() });
        p.rewind(back.label);
        failed.add(back.key);
        // Not forgiven when this room is entered by another door.
        wrongEntrance.add(back.key);
        lastScene = null;
        escortBack = null;
        continue;
      }
      if (!r.reached && p.scene === scene) failed.add(`${scene}:${door.box}`);
      continue;
    }
    // Keep off floor switches whose press drops a falling object (room.py
    // TRAP; 3199's six "Look out above!" switches) on the way to a door.
    let traps;
    try { traps = trapCells(scene, p.story); } catch { traps = new Set(); }
    // When one of them closes the only way to the door, cross it the safe way
    // (tactics/drop-switch.mjs): press from the edge, let the object fall, walk on.
    const box = traps.size && p.lib.boxes().find(b => b.name === door.box);
    if (box) {
      const goals = new Set();
      for (let cz = box.z0 >> 8; cz <= (box.z1 - 1) >> 8; cz++) for (let cx = box.x0 >> 8; cx <= (box.x1 - 1) >> 8; cx++) goals.add(`${cx},${cz}`);
      const live = new Map(p.lib.floorSwitches().map(s => [`${s.x >> 8},${s.z >> 8}`, s]).filter(([c]) => traps.has(c)));
      const cross = trapToCross(p, live, goals);
      if (cross) {
        const c = yield* crossDropSwitch(p, cross, { avoidCells: traps, log });
        log({ crossedTrap: cross.cell, ...c, life: p.life });
        traps.delete(cross.cell);
      }
    }
    // WALK_TRACE=scene: log the navigator's plans and steps there (diagnosis).
    const walkOptions = () => ({ frames: 2400, ...(process.env.WALK_TRACE === String(scene) && { trace: e => log({ walk: e }) }), allowPush: failed.has(`${scene}:${door.box}:push`), allowBreak: failed.has(`${scene}:${door.box}:push`),
      ...(traps.size ? { avoidCells: traps } : {}) });
    // Dangers with no enemy near: the trial was hurt by something the enemy
    // list does not hold (a popbud's or pollen flower's shots: no enemy
    // category, so close() is empty). Standing to fight helps nothing there, and in 3386 the walk
    // looped on 90-frame waits; after three in a row, walk on unguarded.
    let blindDangers = 0;
    for (let leg = 0; leg < 16; leg++) {
      const lifeWas = p.life;
      if (blindDangers >= 3) {
        blindDangers = 0;
        p.flagWalk?.(true);
        try { r = yield* p.navigate(door.box, walkOptions()); } finally { p.flagWalk?.(false); }
        if (p.life < lifeWas) log({ walkHit: lifeWas - p.life, blind: true });
        if (r.reached || p.scene !== scene || r.reason !== 'stopped') break;
        continue;
      }
      r = yield* guardedNavigate(p, door.box, { ...walkOptions(), stopIf: () => close(p, near).length > 0 });
      if (p.life < lifeWas) log({ walkHit: lifeWas - p.life, foes: close(p, near + 200).map(e => [e.kind, Math.round(e.x), Math.round(e.z), e.tell]) });
      if (r.reached || p.scene !== scene || (r.reason !== 'stopped' && r.reason !== 'danger')) break;
      const danger = r.reason === 'danger';
      blindDangers = danger && !close(p, near + 120).length ? blindDangers + 1 : 0;
      const ok = yield* clearRoom(p, { frames: danger ? 90 : fightFrames, horizon, name: false,
        done: danger ? () => false : q => !close(q, near + 120).length });
      log({ fought: ok, danger, near: close(p, near + 120).map(e => [e.kind, e.life]), life: p.life });
      if (!ok && !danger) {
        // The fight found no safe opening: walk on without stopping.
        r = yield* guardedNavigate(p, door.box, walkOptions());
        if (r.reason !== 'danger') break;
      }
    }
    if (!r.reached && p.scene === scene) {
      const rode = yield* rideLift(p, door.box, { log });
      if (rode) r = { reached: true, reason: 'lift', scene: p.scene };
    }
    if (!r.reached && p.scene === scene && r.reason === 'no path' && !failed.has(`${scene}:${door.box}:push`)) {
      // A first failure: try again letting the navigator push blocks.
      failed.add(`${scene}:${door.box}:push`);
      log({ retry: door.box, push: true });
      room--;
      continue;
    }
    if (!r.reached && p.scene === scene && ['at the box, no transition', 'no path', 'out of frames'].includes(r.reason) &&
        !failed.has(`${scene}:switch`) && p.lib.floorSwitches().some(sw => !sw.pressed)) {
      // A door a floor switch opens (3141: "A weight switch..."): a switch that
      // releases when left is held with a block (the Autopilot's
      // holdSwitchWithBlock); a one-shot switch is stepped on.
      failed.add(`${scene}:switch`);
      const avoid = stageOf(scene).doors.map(d => d.box);
      const plates = p.lib.floorSwitches().filter(sw => !sw.pressed);
      let held = null;
      // A shutter whose first press only schedules its opening event latches
      // open when the switch is tapped (tactics/switch-latch.mjs; 3141).
      for (const sw of plates.filter(s => s.release)) {
        held = yield* latchShutter(p, sw, { ...stageOf(scene).doors.find(d => d.box === door.box), ...door },
          { untilControl, log });
        if (held.done) break;
      }
      if (held?.done) {
        // Latched: go through now. Leaving the room first would lose it (a
        // later press activates at once and its release lowers the shutter).
        log({ floorSwitch: door.box, latched: held });
        const w = yield* guardedNavigate(p, door.box, walkOptions());
        log({ throughLatched: door.box, reason: w.reason, scene: p.scene, life: p.life });
        continue;
      }
      if (!held?.done && plates.some(sw => sw.release)) held = yield* p.lib.holdSwitchWithBlock({ door: true, avoid });
      // No block to hold it: the room's enemy is the weight (tactics/switch-lure.mjs).
      if (!held?.done) for (const sw of plates.filter(s => s.release)) {
        // A struck-down enemy gets up when its revival delay runs out.
        if (!foes(p).length && p.observe().enemies.some(downed)) yield* p.until(q => foes(q).length > 0, 1500);
        if (!foes(p).length) break;
        // Each trial ends with the walk to the door while the enemy lies on the switch.
        const then = function* () {
          yield* p.navigate(door.box, { frames: 900, avoidEnemies: false });
          return p.scene !== scene;
        };
        held = yield* lureOntoSwitch(p, sw, { foes, then, log });
        if (held.done) break;
      }
      for (const sw of plates.filter(s => !s.release)) {
        const pressed = () => p.lib.floorSwitches().some(s => s.addr === sw.addr && s.pressed);
        const step = yield* p.navigate([sw.x, sw.z], { frames: 1200, avoid, stopIf: pressed });
        held = { ...(held ?? {}), stepped: sw.name, pressed: pressed(), reason: step.reason };
        yield* untilControl(p, { log });
      }
      log({ floorSwitch: door.box, switches: plates.map(s => [s.name, s.x, s.z, s.release]), held });
      failed.delete(`${scene}:${door.box}`);
      room--;
      continue;
    }
    if (!r.reached && p.scene === scene && r.reason !== 'no path' && foes(p).length && !failed.has(`${scene}:clear`)) {
      // A door that stays shut while the room has enemies (a trap room):
      // clear the room, then try the doors again. Not for 'no path': the
      // walk's planner does not count enemies as walls, so clearing cannot
      // open a path (3457's CD25 from entrance 7: 4,800 frames on a bat
      // out of reach).
      failed.add(`${scene}:clear`);
      const ok = yield* clearRoom(p, { frames: 2 * fightFrames, horizon });
      log({ doorShut: door.box, cleared: ok, left: foes(p).length, life: p.life });
      room--;
      continue;
    }
    if (!r.reached && p.scene === scene) {
      // No path to the goal's own door is a fact about where this entrance
      // left Django (a lift's upper floor), not about the door: skip it for
      // this visit only. Other failures hold for the story value.
      if (r.reason === 'no path' && door.hops === 0) {
        thisVisit.add(door.box);
        // Remember it for the entrance too (routeDistances honors
        // `scene@entrance:box`), so the route goes round to an entrance that
        // reaches the door: 3457's CD25 (y 1024) is out of reach from
        // entrance 7 (CD22, y 512) and reached from entrance 9 (CD24, y 768,
        // from 3452); without this advance went 3457 <-> 3441 for 40 rooms.
        const via = enteredBy && stageOf(enteredBy.scene).doors.find(d => d.box === enteredBy.box && d.scene === scene &&
          d.entrance !== undefined && (!d.cond?.length || p.lib.conditionsAllow(d.cond)));
        if (via) failed.add(`${scene}@${via.entrance}:${door.box}`);
      } else failed.add(`${scene}:${door.box}`);
      log({ failedDoor: door.box, reason: r.reason });
      // No path from where this door left us, and the room we came from has
      // another door into this scene (3073's two doors into 3078 land on two
      // lifts with separate upper floors): come in by the other one next time.
      if (r.reason === 'no path' && door.hops === 0 && enteredBy &&
          stageOf(enteredBy.scene).doors.some(d => d.scene === scene && d.box !== enteredBy.box)) {
        // The failure belongs to the entrance, not to the door.
        failed.add(`${enteredBy.scene}:${enteredBy.box}`);
        wrongEntrance.add(`${enteredBy.scene}:${enteredBy.box}`);
        failed.delete(`${scene}:${door.box}`);
        thisVisit.add(door.box);
        log({ otherEntrance: enteredBy });
      }
    }
  }
  return goal(p);
}
