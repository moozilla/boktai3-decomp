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
    const field = hasPlayer(p);
    calm = field && !locked(p) && ready(p) ? calm + 1 : 0;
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
export function liveDoors(p) {
  const boxes = new Set(p.lib.boxes().map(b => b.name));
  return p.observe().doors.filter(d => d.allowed && boxes.has(d.box));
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
  const fight = name ?? `scene ${p.scene} enemies`;
  p.beginFight(fight);
  const r = yield* lookaheadFight(p, { target: q => nearest(q), done, frames, horizon, commit: true,
    approach: q => { const t = nearest(q); return t && q.position ? toward(q.position, t) : null; },
    seek: { after: 60, frames: [8, 16] }, ...options });
  p.endFight(r.done);
  return r.done;
}
