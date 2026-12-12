// World model and navigation for the autopilot (agent library script).
//
// Reads the live terrain the game itself uses (tools/assets/hp.py documents the
// format): gTerrainMap (struct EngineMap) -> cells, a grid header (u32 0, u16 width,
// u16 height, s16 origin x, y) followed by struct SceneCell[width * height] at +12;
// the cell under world (x, z) is rows[z >> 8] + (x >> 8) (ActorPosition_CellIndex).
// Cell flags (tentative): 0x0400 marks walls (0x040B), 0x0003 outside the stage;
// 0x000A is a slope end, which is walkable although bit 3 is set. Boxes (doors, areas,
// entrances) are gTerrainMap->boxes: u32 count, then {u16 x0, z0, x1, z1; u8 y0, y1;
// u16 name} in world units (y in 16ths of a level).

const CELL = 256;

exports.grid = () => {
  const map = $.gTerrainMap;
  if (!map || !map.cells) return null;
  const base = Number(map.cells.$addr ?? map.cells), w = g.u16(base + 4), h = g.u16(base + 6);
  const cells = [];
  for (let z = 0; z < h; z++) {
    const row = map.rows[z];
    for (let x = 0; x < w; x++) {
      // getCell (scene_object.c): a terrain modifier's override wins over the map
      // (pushed blocks, raised bridges)
      const over = g.fn.TerrainModifiers_FindCellOverride(row + x, 1);
      const original = base + 12 + 4 * (row + x);
      const a = over ? over + 4 : original, hb = g.u8(a), flags = g.u16(a + 2);
      // PassageBarrier_UpdatePassageBarrier hides an authored gap with 0x82a while
      // waiting for the player to enter the cell. That override adds no floor.
      const gatedGap = flags === 0x82a && (g.u16(original + 2) & 0x40) !== 0;
      cells.push({ x, z, index: row + x, level: hb & 15, slope: hb >> 4 !== 0, kind: hb >> 4, flags, gatedGap, open: !(flags & 1) });
    }
  }
  return { w, h, cells, at: (x, z) => (x < 0 || z < 0 || x >= w || z >= h ? null : cells[z * w + x]) };
};

// Scene objects (src/objects/puzzle_blocks.c, gSceneObjectManager->objects): blocks and
// crates. An idle one (kind 0) can be pushed (PuzzleBlock_TryPushNeighbor) from a
// cell one level below its top; type 1 movable block, 5 limited pushes.
exports.blocks = () => {
  const mgr = $.gSceneObjectManager;
  const cells = $.gTerrainMap?.cells;
  if (!mgr || !cells) return [];
  const T = g.types.types, sz = T['struct SceneObject'].size;
  const base = g.u32(mgr.$addr + T['struct SceneObjectManager'].fields.find((f) => f.name === 'objects').off);
  const bodyOff = T['struct SceneObject'].fields.find((f) => f.name === 'body').off;
  const w = g.u16(Number(cells.$addr ?? cells) + 4), out = [];
  for (let i = 0; i < mgr.count; i++) {
    const o = g.at(base + i * sz, 'struct SceneObject');
    if (!o.active || o.mode === 2 || o.mode === 3) continue;
    const idx = o.cellRef.index;
    // the script name (scene_object id) heads its body: a trap's actor (trapActors)
    out.push({ slot: i, name: g.u16(o.$addr + bodyOff), type: o.type, kind: o.kind, x: idx % w, z: Math.floor(idx / w), top: o.cellRef.cell.height & 15,
      health: o.health, pushes: o.pushLimited ? o.pushesLeft : Infinity, survivesFall: !(o.flags & 8), view: o });
  }
  return out;
};

// gTerrainMap->traps (Trap_CreateFromScript): id is the box, f6 the actor that sets
// it off (0x14C9 any), f4 the event. Box id -> the named actors its traps wait for
// (3538's proc_1062: each pedestal block has its own box across the row).
exports.trapActors = () => {
  const map = $.gTerrainMap, out = new Map();
  if (!map) return out;
  for (let i = 0; i < map.trapCount; i++) {
    const t = map.traps[i];
    if (!t.f6 || t.f6 === 0x14c9) continue;
    if (!out.has(t.id)) out.set(t.id, new Set());
    out.get(t.id).add(t.f6);
  }
  return out;
};

exports.boxes = () => {
  const map = $.gTerrainMap;
  if (!map || !map.boxes) return [];
  const base = Number(map.boxes.$addr ?? map.boxes), n = g.u32(base), out = [];
  for (let i = 0; i < n && i < 256; i++) {
    const b = base + 4 + 12 * i;
    out.push({ name: g.u16(b + 10).toString(16).toUpperCase().padStart(4, '0'), x0: g.u16(b), z0: g.u16(b + 2),
      x1: g.u16(b + 4), z1: g.u16(b + 6), y0: g.u8(b + 8) * 16, y1: g.u8(b + 9) * 16 });
  }
  return out;
};

exports.cellOf = (x, z) => [x >> 8, z >> 8];

// A* over open cells (8 neighbors; a diagonal needs both sides open). goals: a set
// of "x,z" keys. blocked: extra "x,z" keys learned from failed moves. Returns
// [[x, z], ...] from start to a goal, or null.
const trapBoxesTried = new Set();  // block layouts (scene:cells) where filling trap boxes failed
exports.findPath = (grid, start, goals, blocked = new Set(), loose = false, penalty = undefined) => {
  const key = (x, z) => x + ',' + z;
  const open = (x, z) => { const c = grid.at(x, z); return c && c.open && !blocked.has(key(x, z)); };
  // a step between cells: the same level, or through a slope at most one level apart
  // (the player cannot walk off an edge: the game stops it there, measured in 2776)
  // a slope only connects along its axis: kind 1 runs along z, kind 2 along x (2993's
  // stair (2,4)-(2,6) is kind 1; 2724's ramp (5,5)-(7,5) kind 2); off its side is a drop
  const along = (c, dx, dz) => !c.slope || (c.kind === 1 ? dx === 0 : c.kind === 2 ? dz === 0 : true);
  const step = (a, b, dx = 0, dz = 0) => a.level === b.level ||
    ((a.slope || b.slope) && Math.abs(a.level - b.level) <= 1 && along(a, dx, dz) && along(b, dx, dz));
  const gx = [...goals].map((k) => k.split(',').map(Number));
  const hfn = (x, z) => Math.min(...gx.map(([a, b]) => Math.max(Math.abs(a - x), Math.abs(b - z))));
  const came = new Map(), cost = new Map([[key(...start), 0]]), frontier = [[hfn(...start), ...start]];
  while (frontier.length) {
    frontier.sort((a, b) => a[0] - b[0]);
    const [, x, z] = frontier.shift(), k = key(x, z);
    if (goals.has(k)) {
      const path = [[x, z]];
      for (let c = k; came.has(c);) { c = came.get(c); path.unshift(c.split(',').map(Number)); }
      return path;
    }
    for (const [dx, dz] of [[1, 0], [-1, 0], [0, 1], [0, -1], [1, 1], [1, -1], [-1, 1], [-1, -1]]) {
      const nx = x + dx, nz = z + dz;
      if (!open(nx, nz) && !goals.has(key(nx, nz))) continue;
      const from = grid.at(x, z), to = grid.at(nx, nz);
      if (to && to.open && !step(from, to, dx, dz)) continue;
      // a diagonal needs both sides open; loose: one side is enough (squeezing past a
      // person or a piece of furniture that blocks the other)
      const side = (cx, cz) => open(cx, cz) && step(from, grid.at(cx, cz), cx - x, cz - z);
      if (dx && dz && !(loose ? side(x + dx, z) || side(x, z + dz) : side(x + dx, z) && side(x, z + dz))) continue;
      // Prefer a longer solid route while the gap is exposed.
      const gapCost = ((to?.flags & 0x40) || to?.gatedGap ? 8 : 0) + (penalty?.get(`${nx},${nz}`) ?? 0);
      const nk = key(nx, nz), c = cost.get(k) + (dx && dz ? 1.414 : 1) + gapCost;
      if (c < (cost.get(nk) ?? Infinity)) { cost.set(nk, c); came.set(nk, k); frontier.push([c + hfn(nx, nz), nx, nz]); }
    }
  }
  return null;
};

// Drop waypoints that lie on a straight line between their neighbors.
function simplify(path) {
  if (path.length < 3) return path;
  const out = [path[0]];
  for (let i = 1; i < path.length - 1; i++) {
    const [a, b, c] = [out[out.length - 1], path[i], path[i + 1]];
    const d1 = [Math.sign(b[0] - a[0]), Math.sign(b[1] - a[1])], d2 = [Math.sign(c[0] - b[0]), Math.sign(c[1] - b[1])];
    if (d1[0] !== d2[0] || d1[1] !== d2[1]) out.push(b);
  }
  out.push(path[path.length - 1]);
  return out;
}

// Walk into the neighboring cell (cx, cz) and to its middle, with the grid-axis keys
// (an isometric screen: up+right is -z, down+right +x, down+left +z, up+left -x;
// the diagonals are the plain directions), correcting sideways drift so narrow
// bridges are safe. Returns { reached, reason }.
const KEY8 = { '0,-1': 'up+right', '1,0': 'down+right', '0,1': 'down+left', '-1,0': 'up+left',
  '1,1': 'down', '-1,-1': 'up', '1,-1': 'right', '-1,1': 'left' };
// A lane cell's walking point: LANE_SIDE units off the shots' line, on the
// side Django is on (he crosses the line only where the path turns across it).
// 3452's shots (8 x 32 x 8, a shot every 61 frames per lane) hit Django 51
// units off the line; walking the middle of a lane cell against them meets
// one every 40 frames.
const LANE_SIDE = 80;
function laneAim(lanes) {
  return (cx, cz) => {
    const p = $.gPlayers[0], key = `${cx},${cz}`;
    let x = cx * CELL + 128, z = cz * CELL + 128;
    for (const l of lanes) {
      if (!l.cells.has(key)) continue;
      if (l.axis === 'x' && (l.at >> 8) === cx) x = l.at + (p.position.x < l.at ? -LANE_SIDE : LANE_SIDE);
      if (l.axis === 'z' && (l.at >> 8) === cz) z = l.at + (p.position.z < l.at ? -LANE_SIDE : LANE_SIDE);
    }
    return [x, z];
  };
}

exports.stepTo = function* (cx, cz, opts = {}) {
  const p = $.gPlayers[0], scene = exports.where().scene;
  // opts.aim: a point in the cell other than its middle (laneAim)
  const [tx, tz] = opts.aim?.(cx, cz) ?? [cx * CELL + 128, cz * CELL + 128];
  // with opts.stopIf, one frame at a time so the caller's stop lands within a frame
  const stride = opts.stopIf ? 1 : 2;
  let best = Infinity, since = 0;
  for (let t = 0; t < (opts.frames ?? 240); t += stride) {
    if (opts.stopIf?.()) return { reached: false, reason: 'stopped', x: p.position.x, z: p.position.z };
    const dx = tx - p.position.x, dz = tz - p.position.z, dist = Math.max(Math.abs(dx), Math.abs(dz));
    if (dist <= (opts.tolerance ?? 40)) return { reached: true, x: p.position.x, z: p.position.z };
    if (exports.where().scene !== scene) return { reached: false, reason: 'scene changed' };
    if (dist < best - 2) { best = dist; since = 0; } else if ((since += stride) > (opts.patience ?? 60)) return { reached: false, reason: `blocked ${best} away`, x: p.position.x, z: p.position.z };
    // move on each axis whose offset is big enough; small offsets are left alone
    // (an aimed point off the middle needs the small offsets: a lane cell
    // between walls leaves Django about 96 units either side of the line)
    const slack = opts.aim ? 8 : 24;
    const sx = Math.abs(dx) > slack ? Math.sign(dx) : 0, sz = Math.abs(dz) > slack ? Math.sign(dz) : 0;
    const key = KEY8[`${sx},${sz}`];
    if (!key) return { reached: true, x: p.position.x, z: p.position.z };
    yield g.press(key, stride);
  }
  return { reached: false, reason: 'out of frames' };
};

// Cross a run of gated gaps (cell gates, PassageBarrier_UpdatePassageBarrier: an authored
// pit that holds only while PassageBarrier_TestPassage passes) from (fx, fz) by (dx, dz):
// flat against the wall beside them. Pushing into a wall enters the sidestep (tether mode
// 4, Player_UpdateTerrainSidestep) with coordinateAxis 1 (a wall to the north) or 7 (to
// the west), the axes the gate's flags 0x10 and 0x08 let across; holding the wall's key
// and the travel key together slides along it (3675's (11,6)-(12,6) under its north wall).
const WALL_AXES = [{ wall: [0, -1], key: 'up+right', axis: 1, flag: 0x10 }, { wall: [-1, 0], key: 'up+left', axis: 7, flag: 0x08 }];
exports.hugAcross = function* (fx, fz, dx, dz) {
  const grid = exports.grid(), p = $.gPlayers[0], S = exports.session;
  if (!grid || !p || !S || (dx && dz)) return { reached: false, reason: 'not a straight crossing' };
  let ex = fx + dx, ez = fz + dz;
  const run = [];
  while (grid.at(ex, ez)?.gatedGap) { run.push([ex, ez]); ex += dx; ez += dz; }
  const land = grid.at(ex, ez), from = grid.at(fx, fz);
  if (!run.length || !land?.open || !from) return { reached: false, reason: 'no landing' };
  const high = (x, z) => { const c = grid.at(x, z); return !c || !c.open || c.level > from.level; };
  const side = WALL_AXES.find(({ wall: [wx, wz] }) => (wx ? !dx : !dz) &&
    high(fx + wx, fz + wz) && run.every(([x, z]) => high(x + wx, z + wz)));
  if (!side) return { reached: false, reason: 'no wall to hug' };
  const snap = S.snapshot(), life0 = exports.where().life;
  const fail = function* (reason) { S.restore(snap); yield g.press(0, 1); return { reached: false, reason }; };
  for (let i = 0; i < 30 && p.tetherMode !== 4; i++) yield g.press(side.key, 2);
  if (p.tetherMode !== 4 || p.coordinateAxis !== side.axis) return yield* fail('could not get flat against the wall');
  const slide = KEY8[`${side.wall[0] + dx},${side.wall[1] + dz}`];
  const past = () => (dx ? (p.position.x >> 8) === ex : (p.position.z >> 8) === ez);
  for (let t = 0; t < 600 && !past(); t += 2) {
    yield g.press(slide, 2);
    if (p.tetherMode === 0x21 || p.tetherMode === 0x22 || exports.where().life < life0) return yield* fail('fell');
    if (p.tetherMode !== 4) return yield* fail('let go of the wall');
  }
  if (!past()) return yield* fail('out of frames');
  const r = yield* exports.stepTo(ex, ez, { frames: 60 });
  if (!r.reached || exports.where().life < life0) return yield* fail('landing');
  return { reached: true, crossed: run.length };
};

// stepTo with a fall guard: snapshot, step, and if the player dropped a level (or
// the cell is a narrow ledge, flags 0x800) fall back to searchTo. Needs
// exports.session (the autopilot sets it).
exports.safeStep = function* (cx, cz, opts = {}) {
  const S = exports.session, p = $.gPlayers[0], y0 = p.position.y, grid = exports.grid();
  const here = grid.at(p.position.x >> 8, p.position.z >> 8), to = grid.at(cx, cz);
  const narrow = (c) => c && (c.flags & 0x800);
  if (opts.stopIf?.()) return { reached: false, reason: 'stopped' };
  if (S && (narrow(to) || narrow(here))) return yield* exports.searchTo(cx, cz, opts);
  const snap = S ? S.snapshot() : null;
  const r = yield* exports.stepTo(cx, cz, opts);
  // Player_TestTetherTarget computes the surface of a slope by subtracting
  // the fractional cell coordinate along the slope's axis from its height.
  const slopeOffset = to?.kind === 1 ? p.position.z & 255 : to?.kind === 2 ? p.position.x & 255 : null;
  const reachedSlope = r.reached && slopeOffset !== null && p.position.y >= to.level * CELL - slopeOffset - 64;
  if (snap && p.position.y < y0 - 64 && !(to && to.level < here.level) && !reachedSlope) {
    S.restore(snap);
    if (r.reason === 'stopped') return r;
    if (opts.trace) opts.trace({ fell: [cx, cz], searching: true });
    return yield* exports.searchTo(cx, cz, opts);
  }
  return r;
};

// Snapshot beam search for inputs that bring the player into cell (cx, cz) without
// dropping height or leaving the scene: macro actions are the 8 directions held for
// 8 frames; score is the distance to the cell's middle. For moves the model does not
// cover (sidling along a ledge while clinging to the wall, ice, conveyors).
exports.searchTo = function* (cx, cz, opts = {}) {
  const S = exports.session, p = $.gPlayers[0], scene = exports.where().scene;
  const tx = cx * 256 + 128, tz = cz * 256 + 128, y0 = p.position.y, life0 = exports.where().life;
  const KEYS = ['up', 'down', 'left', 'right', 'up+left', 'up+right', 'down+left', 'down+right'];
  // distance to the cell (0 inside it): clinging to a wall keeps the player off the middle
  const dist = () => Math.max(Math.max(0, Math.abs(tx - p.position.x) - 127), Math.max(0, Math.abs(tz - p.position.z) - 127));
  const root = S.snapshot();
  let beam = [{ snap: root, d: dist(), keys: [] }];
  const seen = new Set();
  for (let depth = 0; depth < (opts.depth ?? 24); depth++) {
    const next = [];
    for (const node of beam) {
      // Waits too: a moving platform or a timed gap is crossed by waiting.
      for (const [k, n] of [...KEYS.flatMap((k) => [[k, 8], [k, 32]]), [0, 16], [0, 48]]) {
        S.restore(node.snap);
        yield g.press(k, n);
        const w = exports.where();
        // Player_ApplyTerrainDamage: a cell with flag 0x40 starts the fall
        // to death (mode 0x21/0x22) before any life is lost.
        const dying = () => p.tetherMode === 0x21 || p.tetherMode === 0x22;
        if (w.scene !== scene || p.position.y < y0 - 64 || (w.life ?? 0) < (life0 ?? 0) || dying()) continue;
        // still standing a few frames later with the same key? (a step off an edge
        // looks fine on its first frame)
        { const look = S.snapshot(); yield g.press(k, 6); const fell = p.position.y < y0 - 64 || dying(); S.restore(look); if (fell) continue; }
        // a wait in place is new while the world moves on (a platform arriving)
        const key = `${p.position.x >> 4},${p.position.z >> 4},${p.statusFlags & 0xff}${k ? "" : ":" + (g.frameNo >> 4)}`;
        if (seen.has(key)) continue;
        seen.add(key);
        const d = dist(), keys = [...node.keys, `${k || 'wait'}:${n}`];
        if (d === 0) { if (opts.trace) opts.trace({ searched: [cx, cz], keys: keys.join(' ') }); return { reached: true, x: p.position.x, z: p.position.z, searched: keys.length }; }
        next.push({ snap: S.snapshot(), d, keys, mode: p.statusFlags & 0xff });
      }
    }
    // the closest nodes, plus the closest two of each player mode (clinging, ...):
    // a mode change can be the way forward without getting closer at first
    next.sort((a, b) => a.d - b.d);
    const keep = new Set(next.slice(0, opts.beam ?? 6)), perMode = {};
    for (const n of next) if ((perMode[n.mode] = (perMode[n.mode] || 0) + 1) <= 2) keep.add(n);
    beam = [...keep];
    if (opts.debug) opts.debug({ depth, nodes: next.length, beam: beam.map((n) => `${n.d}/${n.mode}:${n.keys.slice(-2).join(',')}`) });
    if (!beam.length) break;
  }
  // no route: go back to where the search started
  S.restore(root);
  return { reached: false, reason: 'search failed' };
};

// Read any message the game opened (A until it closes) and drive any menu that came
// up; true when there was something.
exports.clearInterruptions = function* (opts = {}) {
  let any = false;
  opts.seen = opts.seen || new Map();
  for (let i = 0; i < 20; i++) {
    if (exports.gameOverActive?.() && exports.activeMenu()?.name === 'GameOver_OnUpdate') {
      const step = yield* exports.menuStep(opts.policy || {});
      if (opts.trace) opts.trace({ menu: step.menu, keys: step.keys });
      any = true;
      if (!step.done) break;
      continue;
    }
    const m = exports.message();
    if (m.open) {
      opts.beforeText?.();
      const id = m.id;
      yield* exports.advanceText(900);
      opts.seen.set(id, (opts.seen.get(id) || 0) + 1);
      if (opts.trace) opts.trace({ dialogue: id });
      any = true;
      continue;
    }
    const step = exports.menuStep ? yield* exports.menuStep(opts.policy || {}) : null;
    if (step) { if (opts.trace) opts.trace({ menu: step.menu }); any = true; continue; }
    break;
  }
  return any;
};

// Walk to box NAME (a door: entering it starts the transition) or to world (x, z).
// Plans on the live grid, follows cell centers with walkTo, marks cells it could
// not enter and re-plans. Returns { reached, reason, scene, frames, plans }.
exports.navigate = function* (target, opts = {}) {
  const start = g.frameNo, scene0 = exports.where().scene, blocked = new Set();
  // A searched step that got through (moving platforms, ice) extends the
  // budget by the frames it took: slow progress is still progress.
  let budget = opts.frames ?? 3600;
  // never walk through another door's box on the way (opts.avoid: box names)
  const avoid = new Set(opts.avoidCells);
  for (const b of exports.boxes()) if ((opts.avoid || []).includes(b.name) && b.name !== String(target).toUpperCase())
    for (let cz = b.z0 >> 8; cz <= (b.z1 - 1) >> 8; cz++) for (let cx = b.x0 >> 8; cx <= (b.x1 - 1) >> 8; cx++) avoid.add(`${cx},${cz}`);
  let plans = 0, pushes = 0;
  const tried = new Set();  // blocks a break attempt failed on
  const searched = new Set();  // cells a search already tried to get around an obstacle
  exports.message();  // installs the message window hooks before anything opens
  const done = (reached, reason, extra) => ({ reached, reason, scene: exports.where().scene, frames: g.frameNo - start, plans, ...extra });
  while (g.frameNo - start < budget) {
    if (exports.where().scene !== scene0) return done(true, 'scene changed');
    if (opts.stopIf?.()) return done(false, 'stopped');
    const grid = exports.grid(), p = $.gPlayers[0];
    if (!grid || !p) { yield 1; continue; }
    let goals = new Set(), aim;
    if (typeof target === 'string') {
      const box = exports.boxes().find((b) => b.name === target.toUpperCase());
      if (!box) return done(false, `no box ${target}`);
      aim = [(box.x0 + box.x1) >> 1, (box.z0 + box.z1) >> 1];
      // the box's open cells, else the open cells next to it (a door in a wall)
      const inside = [];
      for (let cz = box.z0 >> 8; cz <= (box.z1 - 1) >> 8; cz++) for (let cx = box.x0 >> 8; cx <= (box.x1 - 1) >> 8; cx++) inside.push([cx, cz]);
      for (const [cx, cz] of inside) { const c = grid.at(cx, cz); if (c && c.open) goals.add(`${cx},${cz}`); }
      if (!goals.size) {
        for (const [cx, cz] of inside) for (const [dx, dz] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
          const c = grid.at(cx + dx, cz + dz);
          if (c && c.open) goals.add(`${cx + dx},${cz + dz}`);
        }
      }
    } else {
      aim = target;
      goals.add(exports.cellOf(...target).join(','));
    }
    // the same lines again: a scripted gate turned the player back
    if (opts.seen && [...opts.seen.values()].some((n) => n >= 2)) return done(false, 'gated', { lines: [...opts.seen.keys()] });
    const here = exports.cellOf(p.position.x, p.position.z);
    // One-shot strike traps cost life (about 7) but clear once set off: on
    // foot they are costly cells, not walls (3616 after story 71 is walled
    // off by them). With the coffin in tow (avoidEnemies) they knock it
    // loose: walls unless opts.allowStrikeTraps.
    const traps = exports.floorTrapCells();
    const strikes = opts.allowStrikeTraps || !opts.avoidEnemies ? exports.strikeTrapCells() : new Set();
    for (const k of strikes) traps.delete(k);
    const obstacles = new Set([...blocked, ...avoid, ...traps]);
    // Live spikes knock a dragged coffin loose: walls while dragging.
    if (opts.avoidEnemies) for (const sp of exports.sceneSpikes()) if (sp.visible && sp.mode === 2) obstacles.add(sp.cell.join(','));
    // opts.avoidEnemies (dragging the coffin): a contact knocks it loose, so keep
    // a cell away from live enemies where the room has another way round.
    // Costs, not walls: a corridor past a trap stays usable when it is the only way.
    const danger = new Map();
    const near = (cx, cz, centre, ring) => {
      for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
        const k = `${cx + dx},${cz + dz}`;
        danger.set(k, Math.max(danger.get(k) ?? 0, dx || dz ? ring : centre));
      }
    };
    // Strike traps allowed: each crossing costs a hit, so cross as few as possible.
    for (const k of strikes) danger.set(k, Math.max(danger.get(k) ?? 0, 30));
    // Live spikes cost a hit on foot too: go round where the room allows.
    for (const sp of exports.sceneSpikes()) if (sp.visible || sp.mode !== 2) {
      const k = sp.cell.join(',');
      danger.set(k, Math.max(danger.get(k) ?? 0, 40));
    }
    // Pollen flowers and popbuds fire when the player comes in range: costly cells.
    for (const k of exports.proximityEmitterCells?.() ?? []) danger.set(k, Math.max(danger.get(k) ?? 0, 40));
    // Trap shooters' lanes: cross them, do not walk along them (floor-traps.js);
    // where the path must follow one, walk its cells beside the line.
    const lanes = exports.projectileLanes?.() ?? [];
    for (const lane of lanes) for (const k of lane.cells) danger.set(k, Math.max(danger.get(k) ?? 0, 40));
    if (lanes.length) opts = { ...opts, aim: laneAim(lanes) };
    if (opts.avoidEnemies) {
      for (const e of exports.fightTargets()) if (!e.boss && !e.barrier) near(e.x >> 8, e.z >> 8, 40, 12);
      for (const k of exports.dragHazards?.get(scene0) ?? []) near(...k.split(',').map(Number), 60, 15);
    }
    let path = goals.has(here.join(',')) ? [here] : exports.findPath(grid, here, goals, obstacles, false, danger.size ? danger : undefined);
    if (!path && blocked.size) path = exports.findPath(grid, here, goals, obstacles, true);
    plans++;
    if (opts.trace) opts.trace({ plan: plans, here, path: path && simplify(path), blocked: [...blocked],
      ...(traps.size ? { traps: [...traps] } : {}), x: p.position.x, z: p.position.z });
    if (!path && !opts.noPush) {
      const plan = exports.planPushes(grid, here, goals, exports.blocks(), undefined, { avoidCells: traps });
      if (opts.trace) opts.trace({ pushPlan: plan && plan.map((p) => `${p.x},${p.z}>${p.dir}`) });
      if (plan && plan.length) {
        const r = yield* exports.push(plan[0], opts);
        if (opts.trace) opts.trace({ push: plan[0], ...r });
        if (r.done) { blocked.clear(); continue; }
      }
      // Trap boxes: a one-cell named box next to a block is where a script
      // wants it (3483: proc_1062 pushes both blocks off their pedestals onto
      // boxes 1123 and 1124, and the solved flag lowers the floor round the
      // CD42 drop). The new terrain shows only after, so plan to fill them,
      // once per scene, and plan the route again.
      // Keyed by the blocks' cells, and marked only when the fill cannot be
      // planned or its first push fails: a walk stopped mid-fill (stopIf: the
      // pilot's guarded and chunked walks) or a rewound trial must not use up
      // the scene's one try.
      const layout = `${scene0}:${exports.blocks().filter((b) => b.kind === 0).map((b) => `${b.x},${b.z}`).sort().join(' ')}`;
      if (!plan && !trapBoxesTried.has(layout)) {
        const blocks = exports.blocks().filter((b) => b.kind === 0);
        const cells = exports.boxes().filter((b) => !/^CD/.test(b.name) && b.x1 - b.x0 === 256 && b.z1 - b.z0 === 256)
          .map((b) => [b.x0 >> 8, b.z0 >> 8]).filter(([x, z]) => grid.at(x, z)?.open &&
            !blocks.some((k) => k.x === x && k.z === z) && blocks.some((k) => Math.abs(k.x - x) + Math.abs(k.z - z) <= 2));
        // a box whose trap waits for one named block takes that block only
        const actors = exports.trapActors(), assign = new Map();
        for (const b of exports.boxes()) {
          const want = actors.get(parseInt(b.name, 16)), block = want && blocks.find((k) => want.has(k.name));
          if (block && cells.some(([x, z]) => x === b.x0 >> 8 && z === b.z0 >> 8)) assign.set(`${b.x0 >> 8},${b.z0 >> 8}`, block.name);
        }
        const fill = cells.length && cells.length <= blocks.length &&
          exports.planPushes(grid, here, new Set(cells.map((c) => c.join(','))), blocks, 200000, { occupy: true, avoidCells: traps, ...(assign.size ? { assign } : {}) });
        if (opts.trace) opts.trace({ trapBoxes: cells, ...(assign.size ? { assign: Object.fromEntries(assign) } : {}), fill: fill && fill.map((q) => `${q.x},${q.z}>${q.dir}`) });
        let pushed = 0, stopped = false;
        for (const step of fill || []) {
          const r = yield* exports.push(step, opts);
          if (!r.done) { stopped = Boolean(opts.stopIf?.()); break; }
          pushed++;
        }
        if (stopped) return done(false, 'stopped');
        if (!pushed) trapBoxesTried.add(layout);
        if (pushed) {
          yield* exports.clearInterruptions(opts);
          blocked.clear();
          continue;
        }
      }
    }
    if (!path && !opts.noBreak) {
      // breakable blocks (wooden crates, health > 0) in the way: plan as if they were
      // gone, then break the first one on the route with the weapon
      const crates = exports.blocks().filter((b) => b.health > 0 && !tried.has(b.slot));
      const open = { ...grid, cells: grid.cells.slice(), at: null };
      for (const b of crates) { const c = grid.at(b.x, b.z); if (c) open.cells[c.index] = { ...c, level: b.top - 1, open: true }; }
      open.at = (x, z) => (x < 0 || z < 0 || x >= grid.w || z >= grid.h ? null : open.cells[z * grid.w + x]);
      const route = exports.findPath(open, here, goals, obstacles);
      const first = route && route.map(([x, z]) => crates.find((b) => b.x === x && b.z === z)).find(Boolean);
      if (opts.trace) opts.trace({ breakPlan: first ? [first.x, first.z] : null });
      if (first) {
        tried.add(first.slot);
        const r = yield* exports.breakBlock(first, opts);
        if (opts.trace) opts.trace({ broke: [first.x, first.z], ...r });
        if (r.done) { blocked.clear(); tried.delete(first.slot); }
        continue;
      }
    }
    if (!path) return done(false, 'no path');
    let interrupted = false;
    for (let i = 1; i < path.length; i++) {
      const [cx, cz] = path[i];
      if (opts.stopIf && opts.stopIf()) return done(false, 'stopped');
      // a gated gap: along the wall beside it, the whole run at once
      if (grid.at(cx, cz)?.gatedGap) {
        const [fx, fz] = path[i - 1], h = yield* exports.hugAcross(fx, fz, cx - fx, cz - fz);
        if (opts.trace) opts.trace({ hug: [cx, cz], ...h });
        if (!h.reached) { blocked.add(`${cx},${cz}`); break; }
        const [lx, lz] = exports.cellOf(p.position.x, p.position.z);
        const at = path.findIndex(([x, z]) => x === lx && z === lz);
        if (at < 0) break;  // plan again from the landing
        i = at;
        continue;
      }
      const r = yield* exports.safeStep(cx, cz, opts);
      if (exports.where().scene !== scene0) return done(true, 'scene changed');
      if (opts.trace) opts.trace({ to: [cx, cz], ...r });
      if (r.reason === 'stopped') return done(false, 'stopped');
      // a trigger's dialogue stops the player: read it, then re-plan from there
      if (yield* exports.clearInterruptions(opts)) { interrupted = true; break; }
      if (!r.reached) {
        // a scripted event can hold the player and talk only later
        // Not while something hurts the player: an enemy in the way is no event.
        const life0 = exports.where().life, me = $.gPlayers[0].position;
        const close = (exports.fightTargets?.() || []).some((t) => t.x !== undefined && Math.hypot(t.x - me.x, t.z - me.z) < 512);
        yield g.until(() => exports.message().open || exports.where().life < life0 || opts.stopIf?.(), close ? 60 : opts.eventWait ?? 600);
        if (opts.stopIf?.()) return done(false, 'stopped');
        if (yield* exports.clearInterruptions(opts)) { interrupted = true; break; }
        // something the grid does not show (a person, furniture): search for inputs
        // that get into the cell anyway, once per cell
        const k = `${cx},${cz}`;
        if (exports.session && !searched.has(k)) {
          searched.add(k);
          const before = g.frameNo, s2 = yield* exports.searchTo(cx, cz, opts);
          if (s2.reached && opts.frames === undefined) budget = Math.min(budget + (g.frameNo - before), 12000);
          if (opts.trace) opts.trace({ around: [cx, cz], ...s2 });
          if (exports.where().scene !== scene0) return done(true, 'scene changed');
          if (s2.reached) continue;
        }
        blocked.add(k);
        break;
      }
    }
    if (interrupted) continue;
    // at the goal: push into the box's middle (a door triggers on contact)
    if (opts.stopIf?.()) return done(false, 'stopped');
    const here2 = exports.cellOf(p.position.x, p.position.z);
    if (goals.has(here2.join(','))) {
      const r = yield* exports.walkTo(aim[0], aim[1], { tolerance: opts.tolerance ?? 8, patience: 120 });
      if (exports.where().scene !== scene0) return done(true, 'scene changed');
      if (yield* exports.clearInterruptions(opts)) continue;
      if (typeof target !== 'string' && r.reached) return done(true, 'arrived');
      yield g.until(() => exports.where().scene !== scene0 || exports.message().open || opts.stopIf?.(), opts.eventWait ?? 600);
      if (exports.where().scene !== scene0) return done(true, 'scene changed');
      if (yield* exports.clearInterruptions(opts)) continue;
      if (++pushes > 3) return done(false, 'at the box, no transition');
    }
  }
  return done(false, 'out of frames');
};

// Go next to world (x, z) (an open cell beside it, the nearest by path), face it and
// press A, then read whatever that started. Returns { done, events } where events
// counts dialogue lines and menus that followed.
exports.interact = function* (x, z, opts = {}) {
  exports.message();
  let grid = exports.grid();
  const p = $.gPlayers[0];
  if (!grid || !p) return { done: false, reason: 'no field' };
  const [tx, tz] = exports.cellOf(x, z);
  // next to it first; then across a counter (two cells away in a straight line, the cell
  // between blocked: a shopkeeper behind the counter)
  const near = new Set(), across = new Set();
  for (const [dx, dz] of [[0, 1], [1, 0], [-1, 0], [0, -1]]) {
    const c = grid.at(tx + dx, tz + dz), mid = c, far = grid.at(tx + 2 * dx, tz + 2 * dz);
    if (c && c.open) near.add(`${tx + dx},${tz + dz}`);
    else if (opts.across !== false && mid && far && far.open) across.add(`${tx + 2 * dx},${tz + 2 * dz}`);
  }
  let last = { done: false, reason: 'no path' };
  for (const goals of [near, across]) {
    const tried = new Set();
    for (let attempt = 0; attempt < 2 && goals.size > tried.size; attempt++) {
      if (opts.stopIf?.()) return { done: false, reason: 'stopped' };
      const here = exports.cellOf(p.position.x, p.position.z);
      const left = new Set([...goals].filter((k) => !tried.has(k)));
      let path = left.has(here.join(',')) ? [here] : exports.findPath(grid, here, left);
      // Blocked: a push plan (3425's chest with the Earth lens sits behind a
      // block staircase), unless a block is holding a switch.
      if (!path && !opts.noPush && attempt === 0) {
        const plan = exports.planPushes(grid, here, left, exports.blocks(), 200000, { avoidCells: exports.floorTrapCells() });
        if (opts.trace) opts.trace({ itemPushPlan: plan && plan.map((q) => `${q.x},${q.z}>${q.dir}`) });
        for (const step of plan || []) {
          const r = yield* exports.push(step, opts);
          if (!r.done || opts.stopIf?.()) break;
        }
        if (plan) {
          grid = exports.grid();
          const now = exports.cellOf(p.position.x, p.position.z);
          path = left.has(now.join(',')) ? [now] : exports.findPath(grid, now, left);
        }
      }
      if (!path) break;
      const [sx, sz] = path[path.length - 1];
      tried.add(`${sx},${sz}`);
      const r = yield* exports.navigate([sx * 256 + 128, sz * 256 + 128], opts);
      if (opts.stopIf?.()) return { done: false, reason: 'stopped' };
      if (!r.reached) { last = { done: false, reason: 'could not get there: ' + r.reason }; continue; }
      yield* exports.walkTo(x, z, { tolerance: 8, patience: 20, frames: 60 });  // face it
      const seen = new Map();
      yield g.tap('a');
      yield g.until(() => exports.message().open, 90);
      const any = yield* exports.clearInterruptions({ ...opts, seen });
      last = { done: any, lines: [...seen.keys()] };
      if (any) return last;
    }
  }
  return last;
};

// The player's bags (docs/ASSETS.md, Items): items GameState+0xA0 (u16 per slot),
// accessories +0x160 (u16), swords +0x1C0 (16-byte records, ID first), valuables +0x838,
// 0xFFFF / 0xFF mark empty slots.
exports.bags = () => {
  const gs = g.u32(g.types.globals.gGameState.addr);
  const read = (off, n, stride, size) => { const out = []; for (let i = 0; i < n; i++) { const v = size === 2 ? g.u16(gs + off + i * stride) : g.u8(gs + off + i * stride); if (v !== (size === 2 ? 0xffff : 0xff)) out.push(v); } return out; };
  // gun lenses +0x828 (u16 lens id = the gun's element mode, SolarFruit_GetInventorySlot),
  // gun frames +0x4C0 (index + 1 into gSpecialAttackEntries, 0 empty: GameState_GetUnlockEntry)
  const frames = []; for (let i = 0; i < 16; i++) { const v = g.u16(gs + 0x4c0 + i * 2); if (v) frames.push(v - 1); }
  return { items: read(0xa0, 16, 2, 2), valuables: read(0x838, 16, 2, 2),
    accessories: read(0x160, 16, 2, 2), swords: read(0x1c0, 8, 16, 1),
    lenses: read(0x828, 8, 2, 2), frames };
};

// The game dispatches by item ID to its consumable or valuables inventory.
exports.hasItem = (id) => g.fn.Inventory_HasItem(id) > 0;

// Pick up a floor item (stages.json proc_1118: it sits in the middle of its cell): walk
// onto it, then let the pickup message play out. Returns what the bags gained.
exports.collect = function* (x, z, opts = {}) {
  const before = JSON.stringify(exports.bags());
  // an item actor (proc_1119/1120, chest or not) opens with A from a neighboring cell;
  // a plain floor pickup is taken by walking onto it
  const i = yield* exports.interact(x, z, opts);
  if (JSON.stringify(exports.bags()) === before && i.reason !== 'no path' && i.reason !== 'stopped') {
    yield* exports.walkTo(x, z, { tolerance: 16, patience: 30, frames: 90 });
    yield g.until(() => exports.message().open, 40);
    yield* exports.clearInterruptions(opts);
  }
  const after = exports.bags();
  return { done: JSON.stringify(after) !== before, lines: i.lines, reason: i.reason, bags: after };
};

// Attack the thing in cell (tx, tz) with the weapon: stand on a neighboring open cell at
// `level` (default: the target cell's floor; `anyLevel` for a shot that arcs, like a grenade), face it and attack (B) until done() holds
// or `hits` attacks. A crate (SceneObject with health), a lever switch (a hittable whose
// script runs when struck).
exports.hitAt = function* (tx, tz, opts = {}) {
  const grid = exports.grid(), p = $.gPlayers[0], level = opts.level ?? (grid.at(tx, tz) || {}).level;
  const goals = new Set();
  const dist = opts.dist ?? 1;
  // a moving floor's track (a gap the floor crosses) is no place to stand
  const floors = exports.movingFloors?.().length ? exports.floorGaps(grid) : new Set();
  let onTrack = false;
  for (const [dx, dz] of DIRS) {
    const c = grid.at(tx - dx * dist, tz - dz * dist);
    if (c && c.open && (opts.anyLevel || c.level === level)) {
      if (floors.has(`${c.x},${c.z}`)) onTrack = true;
      // opts.notFrom: cells not to stand in (a trap shot's lane), still walkable
      else if (!opts.notFrom?.has(`${c.x},${c.z}`)) goals.add(`${tx - dx * dist},${tz - dz * dist}`);
    }
  }
  // only the floor's track is in line: shoot from the floor as it passes
  if (!goals.size && onTrack) return yield* exports.hitFromMovingFloor(tx, tz, { ...opts, dists: [dist] });
  const here = exports.cellOf(p.position.x, p.position.z);
  const path = goals.has(here.join(',')) ? [here] : exports.findPath(grid, here, goals);
  if (!path) return { done: false, reason: 'no cell next to it' };
  const [sx, sz] = path[path.length - 1];
  // Across a gap a moving floor carries the player (3522's candlesticks).
  const gaps = exports.movingFloors?.().length ? yield* exports.crossMovingFloors({ cells: [`${sx},${sz}`] }, { avoid: opts.avoid, trace: opts.trace }) : undefined;
  const r = yield* exports.navigate([sx * 256 + 128, sz * 256 + 128], { ...opts, noBreak: true, frames: 1800, ...(gaps ? { avoidCells: new Set([...(opts.avoidCells || []), ...gaps]) } : {}) });
  // in the cell is enough: the target's own body can keep the player off the centre (3955's ice boulder)
  const at = exports.cellOf(p.position.x, p.position.z);
  if (!r.reached && !(at[0] === sx && at[1] === sz)) return { done: false, reason: 'could not get next to it: ' + r.reason };
  const key = exports.DIR_KEYS[DIRS.findIndex(([dx, dz]) => sx + dx * dist === tx && sz + dz * dist === tz)];
  const done = opts.done || (() => false);
  let hits = 0, lines = [];
  for (; hits < (opts.hits ?? 40) && !done(); hits++) {
    yield g.press(key, 4);  // face it
    yield g.press(key + '+b', 2);
    yield g.press(0, 16);
    const seen = new Map();
    if (yield* exports.clearInterruptions({ ...opts, seen })) { lines.push(...seen.keys()); if (opts.stopOnEvent) { hits++; break; } }
  }
  return { done: done(), hits, lines };
};

// Whether some open cell `dist` cells in line from (tx, tz), for any of `dists`, at
// the target's floor or any level when the target cell is closed, can be walked to.
exports.hitReachable = (tx, tz, dists = [1]) => {
  // pits (flag 0x40) neither count as standing cells nor as a way there
  const grid = exports.grid(), p = $.gPlayers[0], target = grid.at(tx, tz) || {};
  const tracks = exports.movingFloors?.().length ? exports.floorTrack() : new Set();
  const gaps = tracks.size ? exports.floorGaps(grid) : new Set();
  const pits = new Set(grid.cells.filter((c) => c.flags & 0x40 || gaps.has(`${c.x},${c.z}`)).map((c) => `${c.x},${c.z}`));
  const goals = new Set();
  for (const dist of dists) for (const [dx, dz] of DIRS) {
    const c = grid.at(tx - dx * dist, tz - dz * dist);
    // a moving floor's track in line (hitFromMovingFloor shoots from the floor; the
    // floor itself lends its cell a floor while it is there)
    if (c && tracks.has(`${c.x},${c.z}`)) return true;
    if (c && c.open && !pits.has(`${c.x},${c.z}`) && (!target.open || c.level === target.level)) goals.add(`${c.x},${c.z}`);
  }
  const here = exports.cellOf(p.position.x, p.position.z);
  return goals.has(here.join(',')) || !!exports.findPath(grid, here, goals, pits);
};

// The weapon in hand (src/player/core/Player_RefreshActionEquipment.c Player_RefreshActionEquipment): GameState+0x50
// is the selected slot of the equip list at +0x68 (0-7 swords, 8-15 the Gun Del Sol with a
// frame); the gun's lens is lenses[slots88[4 + actionAuxiliarySlot]] (+0x828, +0x90, +0x54),
// whose id is the element mode Player_GetAttackAttributeFlags maps to reaction flags.
// Energy is the player's currentStatB (+0x428); a gun shot costs 3 with no frame special.
exports.weapon = () => {
  const gs = g.u32(g.types.globals.gGameState.addr), s16 = (o) => g.u16(gs + o) << 16 >> 16;
  const slot = s16(0x50), aux = s16(0x54), li = s16(0x90 + aux * 2);
  const p = $.gPlayers[0];
  const frameSlot = slot >= 8 && slot < 16 ? s16(0x68 + slot * 2) : -1;
  const frame = frameSlot >= 0 && frameSlot < 16 ? s16(0x4c0 + frameSlot * 2) - 1 : -1;
  return { slot, gun: slot > 7, frame, lens: li >= 0 ? s16(0x828 + li * 2) : -1, energy: p ? p.currentStatB : 0, energyMax: p ? p.maximumStatB : 0 };
};

// Quick Change (Otenko 8759/8893: SELECT + R cycles equipped weapons and
// frames, SELECT + B cycles lenses) until the requested loadout is active.
exports.quickChange = function* (want) {
  const limit = want.frame === undefined ? 12 : 16;
  for (let i = 0; i <= limit; i++) {
    const w = exports.weapon();
    const differentWeapon = want.gun !== undefined && w.gun !== want.gun;
    const differentFrame = want.frame !== undefined && w.frame !== want.frame;
    const key = differentWeapon || differentFrame ? 'r' : want.lens !== undefined && w.gun && w.lens !== want.lens ? 'b' : null;
    if (!key) return { done: true, ...w };
    if (i === limit) break;
    yield g.press('select', 6);
    yield g.press('select+' + key, 4);
    yield g.press('select', 6);
    yield g.press(0, 20);
  }
  return { done: false, ...exports.weapon() };
};

// The pause menu (START) lives in the field HUD task (Hud_UpdateWithCallback,
// src/ui/hud/display/Hud_UpdateWithCallback.c): its state is the callback at +0xA50 (SceneHud_UpdatePageInput,
// PauseMenu_UpdateItemActions, ...), the page at +0x1414 (1 items, 2 valuables, ...), the
// grid cursor at +0x4384 (Inventory_InitializeSelectionGrid; +0x4387 the cell id).
exports.hudTask = () => { const t = exports.tasks().find((x) => !x.dead && x.update === 'Hud_UpdateWithCallback'); return t ? Number(t.task) : 0; };
exports.menuState = () => {
  const h = exports.hudTask();
  if (!h) return null;
  const cb = g.u32(h + 0xa50);
  // +0xA54: the page's own step (item chosen, use prompt, confirm), another callback
  const sub = g.u32(h + 0xa54);
  return { callback: cb ? g.name(cb) : null, sub: sub ? (g.name(sub) || sub.toString(16)) : null, page: g.u8(h + 0x1414), grid: [...g.bytes(h + 0x4384, 12)], extra: [g.u8(h + 0x43b3), g.u8(h + 0xa58)] };
};
// Reach a goal inside the pause menu by search: open it, breadth-first over menu keys from
// snapshots (a node = the menu state above), until goal() holds, then back out to the field.
// The menu's own state decides what each key did; nothing about the layout is assumed.
exports.menuSearch = function* (goal, opts = {}) {
  const S = exports.session, start = g.frameNo, fieldCb = exports.menuState() && exports.menuState().callback;
  const KEYS = opts.keys || ['down', 'right', 'up', 'left', 'a', 'r', 'l', 'b'];
  // the node: callback, its step (+0xA54), page, the live cursor (grid bytes 0-3) and the prompt flag; the
  // remembered cursors of other grids are left out (they multiply states, not choices)
  const keyOf = () => { const m = exports.menuState(); return m ? [m.callback, m.sub, m.page, ...m.grid.slice(0, 4), m.extra[1]].join(',') : ''; };
  yield g.press('start', 2); yield g.press(0, 60);
  // START is ignored while the player reels from a hit or swings: try again
  const opened = () => exports.menuState() && exports.menuState().callback !== fieldCb;
  for (let i = 0; i < 4 && !opened(); i++) { yield g.press(0, 16); yield g.press('start', 2); yield g.press(0, 60); }
  // the menu opens on the page it was left on: L/R to the page asked for (1 items, 3 Solar Gun)
  for (let i = 0; i < 8 && opts.page !== undefined && exports.menuState() && exports.menuState().page !== opts.page; i++) {
    yield g.press(exports.menuState().page > opts.page ? 'l' : 'r', 2); yield g.press(0, 40);
  }
  let found = null, expanded = 0;
  const seen = new Set([keyOf()]), root = S.snapshot();
  // nodes are key paths replayed from the opened menu (a snapshot each would not fit)
  const wait = (k) => (['l', 'r', 'a', 'b'].includes(k) ? 40 : 14);
  const play = function* (path) { S.restore(root); for (const k of path) { yield g.press(k, 2); yield g.press(0, wait(k)); } };
  let queue = [[]];
  search: while (queue.length && expanded < (opts.max ?? 400)) {
    const node = queue.shift();
    expanded++;
    for (const k of KEYS) {
      const path = [...node, k];
      if (opts.tryTrace) opts.tryTrace(path.join(' '));
      yield* play(path);
      // an effect that plays out over frames (life refilling after an item is used):
      // after A, judge again once opts.settle more frames have run
      if (goal() || (k === 'a' && opts.settle && (yield g.press(0, opts.settle), goal()))) { found = path; break search; }
      const st = exports.menuState();
      if (!st || st.callback === fieldCb) continue;  // closed the menu
      const key = keyOf();
      if (seen.has(key)) continue;
      seen.add(key);
      if (opts.trace) opts.trace({ path: path.join(' '), state: st });
      queue.push(path);
    }
  }
  if (!found) yield* play([]);
  // back to the field: B until the HUD runs its field callback again
  for (let i = 0; i < 12 && exports.menuState() && exports.menuState().callback !== fieldCb; i++) { yield g.press('b', 2); yield g.press(0, 30); }
  if (exports.menuState() && exports.menuState().callback !== fieldCb) { yield g.press('start', 2); yield g.press(0, 40); }
  return { done: !!found, keys: found ? found.join(' ') : null, states: seen.size, expanded, frames: g.frameNo - start, closed: !exports.menuState() || exports.menuState().callback === fieldCb };
};

// Live Breakables (src/objects/light_fixtures.c: gPooledInteractableManager slots): script id
// and state (1 unlit / 2 lit for a candlestick; LightFixture_OnHit moves them on).
exports.breakables = () => {
  const m = $.gPooledInteractableManager;
  if (!m || !m.slots) return [];
  const first = typeof m.slots === 'object' ? m.slots : g.at(Number(m.slots), 'struct PooledInteractable'), out = [];
  for (let i = 0; i < m.count; i++) {
    const sl = first.$at(i);
    if (sl.active) out.push({ index: i, id: sl.id, state: sl.state, kind: sl.kind, script: sl.script,
      x: sl.drawable.position.x, y: sl.drawable.position.y, z: sl.drawable.position.z });
  }
  return out;
};

// Break a block (a wooden crate: SceneObject with health).
exports.breakBlock = function* (block, opts = {}) {
  const alive = () => exports.blocks().some((b) => b.slot === block.slot && b.health > 0);
  const r = yield* exports.hitAt(block.x, block.z, { ...opts, level: block.top - 1, done: () => !alive() });
  return { ...r, health: (exports.blocks().find((b) => b.slot === block.slot) || {}).health };
};

// Strike crystals (src/objects/strike_crystal.c): every hit that empties a crystal's
// health scatters `count` pickups of effect `kind` (3569's: life). Live ones are
// the StrikeCrystal_Update tasks shown in this region.
exports.crystals = () => exports.tasks().filter((t) => !t.dead && t.update === 'StrikeCrystal_Update').map((t) => {
  const c = g.at(Number(t.task), 'struct StrikeCrystal'), pos = c.sprite.position;
  return { addr: Number(t.task), kind: c.kind, count: c.count, x: pos.x, z: pos.z, shown: !(c.sprite.flags & 1) };
});
// Refill life at the room's crystals up to FRACTION of the bar: strike one, walk round
// it to take what fell, and leave a crystal after two rounds that brought no life.
exports.refillAtCrystals = function* (fraction = 0.9, opts = {}) {
  const p = $.gPlayers[0], start = g.frameNo, life0 = p ? p.currentStatA : 0;
  const low = () => p && p.currentStatA < fraction * p.maximumStatA;
  const struck = [];
  for (const c of exports.crystals().filter((c) => c.shown)) {
    const [cx, cz] = exports.cellOf(c.x, c.z);
    if (!low() || !exports.hitReachable(cx, cz, [1])) continue;
    let dry = 0, rounds = 0;
    for (; rounds < (opts.rounds ?? 16) && low() && dry < 2; rounds++) {
      const before = p.currentStatA;
      const r = yield* exports.hitAt(cx, cz, { dist: 1, hits: 8, avoid: opts.avoid });
      if (!r.hits && r.reason) break;
      yield g.press(0, 30);
      const grid = exports.grid();
      for (const [dx, dz] of [[0, -1], [1, 0], [0, 1], [-1, 0]]) {
        const n = grid.at(cx + dx, cz + dz);
        if (n?.open) yield* exports.walkTo((cx + dx) * 256 + 128, (cz + dz) * 256 + 128, { tolerance: 40, frames: 60 });
      }
      dry = p.currentStatA > before ? 0 : dry + 1;
    }
    struck.push({ x: cx, z: cz, kind: c.kind, rounds });
  }
  return struck.length ? { struck, from: life0, to: p.currentStatA, max: p.maximumStatA, frames: g.frameNo - start } : null;
};

// A town map (src/ui/town/town_map.c, registry key 3F74): a cursor (src/ui/widgets/menu_cursor.c)
// moved freely with the D-pad over 11 entries; A on an entry runs its script (stages.json
// doors with "hub": index). hub() is the live menu or null.
exports.hub = () => {
  // a town map (Registry3F74, 11 entries) or San Miguel's gate (WorldMapMenu,
  // src/ui/world_map.c, 9 entries with enabled flags)
  const t = exports.tasks().find((x) => !x.dead && (x.update === 'TownMap_OnUpdate' || x.update === 'WorldMap_OnUpdate'));
  if (!t) return null;
  const sel = t.update === 'WorldMap_OnUpdate';
  const menu = g.at(Number(t.task), sel ? 'struct WorldMapMenu' : 'struct RegistryChoiceMenu');
  const ptr = sel ? menu.selectionCursor : menu.cursor;
  const cursor = ptr ? g.at(Number(ptr.$addr ?? ptr), 'struct MenuCursor') : null;
  // ready: the cursor reads input (src/ui/widgets/menu_cursor.c MenuCursor_UpdateInput)
  const ready = !!cursor && !!cursor.callback && g.name(cursor.callback) === 'MenuCursor_UpdateInput';
  return { menu, cursor, kind: sel ? '2388' : '3F74', ready, state: ready ? 'TownMap_UpdateSelection' : (menu.update ? g.name(menu.update) : '-') };
};

exports.chooseHub = function* (index, opts = {}) {
  const start = g.frameNo, scene = exports.where().scene;
  let presses = 0;
  for (let t = 0; t < (opts.frames ?? 1200); t++) {
    const h = exports.hub();
    if (!h || exports.where().scene !== scene) return { done: true, frames: g.frameNo - start };
    if (h.state !== 'TownMap_UpdateSelection' || !h.cursor) { yield 1; continue; }
    const c = h.cursor, e = c.entries[index], b = e.bounds;
    if (c.selectedIndex === index) {
      if (++presses > 3) return { done: false, reason: 'entry does not open' };
      yield g.press('a', 2);
      yield g.press(0, 4);
      yield g.until(() => !exports.hub() || exports.hub().state !== 'TownMap_UpdateSelection', 120);
      continue;
    }
    const tx = (b.left + b.right) >> 1, ty = (b.top + b.bottom) >> 1;
    const dx = tx - c.position.x, dy = ty - c.position.y;
    const keys = [dx < -1 ? 'left' : dx > 1 ? 'right' : null, dy < -1 ? 'up' : dy > 1 ? 'down' : null].filter(Boolean);
    yield g.press(keys.length ? keys.join('+') + (Math.max(Math.abs(dx), Math.abs(dy)) > 8 ? '+b' : '') : 0, 1);
  }
  return { done: false, reason: 'out of frames' };
};

// The story counter: r708[0x3c], r708 = gGameVariables (src/script/script_virtual_machine.c
// Script_DecodeVariableValue).
// San Miguel's facility flags r708[0x19a.0][i] (one bit each; proc 2566 needs ten of them).
exports.facilities = () => { const b = g.u32(g.types.globals.gGameVariables.addr); if (!b) return []; const v = g.u16(b + 0x19a) | (g.u8(b + 0x19c) << 16); const out = []; for (let i = 0; i < 16; i++) if (v & (1 << i)) out.push(i); return out; };
exports.story = () => { const b = g.u32(g.types.globals.gGameVariables.addr); return b ? g.s16(b + 0x3c) : null; };

// People in a town (src/npc/manager/scene_actor_lifecycle.c SceneActorManager: head, then each
// actor's previous; body.id is the character's id as place_character gives it).
exports.people = () => {
  const t = exports.tasks().find((x) => !x.dead && x.update === 'SceneActorManager_Update');
  if (!t) return [];
  const mgr = g.at(Number(t.task), 'struct SceneActorManager'), out = [];
  let a = mgr.head ? Number(mgr.head.$addr ?? mgr.head) : 0;
  for (let n = 0; a && n < 64; n++) {
    const v = g.at(a, 'struct SceneActor');
    if (v.active) out.push({ addr: a, id: v.body.id, x: v.body.position.x, z: v.body.position.z, enabled: v.enabled });
    a = v.previous ? Number(v.previous.$addr ?? v.previous) : 0;
  }
  return out;
};

// Push planning: a breadth-first search over block states with the game's rules
// (PuzzleBlock_TryPushNeighbor + PuzzleBlock_TryStepDown). Heights include the blocks
// (a block raises its cell to its top). A push from P into direction d moves the
// block at B = P + d when level(P) + 1 == top, the cell T = B + d is flat, not
// flagged 8, and lower than the top: one level lower -> the block slides onto T;
// more -> it falls into T and fills it by one level. Returns the pushes
// [{x, z, dir, from: [px, pz]}] after which a goal cell is reachable, or null.
const DIRS = [[0, -1], [1, 0], [0, 1], [-1, 0]];  // the game's 0 north (-z), 1 east (+x), 2 south, 3 west
exports.DIR_KEYS = ['up+right', 'down+right', 'down+left', 'up+left'];
exports.planPushes = (grid, start, goals, blocks, maxStates = 20000, opts = {}) => {
  const W = grid.w, H = grid.h;
  const lvl0 = grid.cells.map((c) => c.level), slope = grid.cells.map((c) => c.slope);
  const open = grid.cells.map((c, i) => c.open && !opts.avoidCells?.has(`${i % W},${Math.floor(i / W)}`));
  const flag8 = grid.cells.map((c) => !!(c.flags & 8));
  const ix = (x, z) => z * W + x;
  const reach = (lvl, bset, from) => {
    const seen = new Set([from]), q = [from];
    while (q.length) {
      const c = q.pop(), x = c % W, z = (c / W) | 0;
      for (const [dx, dz] of DIRS) {
        const nx = x + dx, nz = z + dz;
        if (nx < 0 || nz < 0 || nx >= W || nz >= H) continue;
        const n = ix(nx, nz);
        if (seen.has(n) || !open[n]) continue;
        // A block top level with the floor is floor (3425: walk onto a block
        // from a ramp and push the next one off its pillar).
        if (bset.has(n) || bset.has(c) ? lvl[n] !== lvl[c] : !(lvl[n] === lvl[c] || ((slope[n] || slope[c]) && Math.abs(lvl[n] - lvl[c]) <= 1))) continue;
        seen.add(n); q.push(n);
      }
    }
    return seen;
  };
  const goalIdx = [...goals].map((k) => { const [x, z] = k.split(',').map(Number); return ix(x, z); });
  const s0 = { lvl: lvl0.slice(), blocks: blocks.filter((b) => b.kind === 0).map((b) => ({
    c: ix(b.x, b.z), pushes: b.pushes, survivesFall: b.survivesFall, name: b.name, ice: b.type === 1,
  })), player: ix(...start), path: [] };
  // opts.assign: 'x,z' -> the block name that cell's trap waits for (blocks are then told apart)
  const assign = opts.assign && new Map([...opts.assign].map(([k, name]) => { const [x, z] = k.split(',').map(Number); return [ix(x, z), name]; }));
  const placed = (st, c) => !assign?.has(c) || st.blocks.some((b) => b.c === c && b.name === assign.get(c));
  const key = (st, region) => (assign ? st.blocks.map((b) => `${b.c}:${b.name}`).sort() : st.blocks.map((b) => b.c).sort((a, b) => a - b)).join(',') +
    '|' + Math.min(...region) + '|' + st.lvl.join('');
  const q = [s0], seen = new Set();
  while (q.length && seen.size < maxStates) {
    const st = q.shift(), bset = new Set(st.blocks.map((b) => b.c)), region = reach(st.lvl, bset, st.player);
    if (opts.occupy ? goalIdx.every((c) => bset.has(c) && placed(st, c)) : goalIdx.some((c) => region.has(c))) return st.path;
    const k = key(st, region);
    if (seen.has(k)) continue;
    seen.add(k);
    st.blocks.forEach((b, bi) => {
      if (b.pushes <= 0) return;
      const bx = b.c % W, bz = (b.c / W) | 0, top = st.lvl[b.c];
      DIRS.forEach(([dx, dz], d) => {
        const px = bx - dx, pz = bz - dz, tx = bx + dx, tz = bz + dz;
        if (px < 0 || pz < 0 || tx < 0 || tz < 0 || px >= W || tx >= W || pz >= H || tz >= H) return;
        const P = ix(px, pz), T = ix(tx, tz);
        if (!region.has(P) || st.lvl[P] + 1 !== top) return;
        if (slope[T] || flag8[T] || bset.has(T) || !(st.lvl[T] < top)) return;
        const lvl = st.lvl.slice(), nb = st.blocks.map((x) => ({ ...x }));
        lvl[b.c] = top - 1;
        lvl[T] += 1;
        // PuzzleBlock_UpdateFallingObject leaves an unbroken block on the lower
        // floor, where its body continues to occupy a pressure plate.
        if (lvl[T] === top || (opts.occupy && b.survivesFall)) {
          nb[bi].c = T; nb[bi].pushes--;
          // A type 1 block slides on (PuzzleBlock_UpdateObjectStep steps again after
          // each cell) until the next cell is not one level below its top (3949's ice).
          for (let cx = tx + dx, cz = tz + dz; b.ice && lvl[nb[bi].c] === top; cx += dx, cz += dz) {
            if (cx < 0 || cz < 0 || cx >= W || cz >= H) break;
            const N = ix(cx, cz);
            if (!open[N] || slope[N] || flag8[N] || bset.has(N) || lvl[N] !== top - 1) break;
            lvl[nb[bi].c] = top - 1; lvl[N] = top; nb[bi].c = N;
          }
        } else nb.splice(bi, 1);
        q.push({ lvl, blocks: nb, player: P, path: [...st.path, { x: bx, z: bz, dir: d, from: [px, pz] }] });
      });
    });
  }
  return null;
};

// Carry out one planned push: walk to the cell behind the block, hold toward it
// along the grid axis until the block leaves its cell (or give up).
exports.push = function* (step, opts = {}) {
  const r = yield* exports.navigate([step.from[0] * 256 + 128, step.from[1] * 256 + 128], { ...opts, noPush: true });
  // standing in the push cell is enough: holding toward the block lines the player up
  const inCell = () => { const w = exports.where(); return exports.cellOf(w.x, w.z).join() === step.from.join(); };
  if (!r.reached && !inCell()) return { done: false, reason: 'could not reach the push spot: ' + r.reason };
  const key = exports.DIR_KEYS[step.dir];
  const moved = () => !exports.blocks().some((b) => b.x === step.x && b.z === step.z && b.kind === 0);
  for (let t = 0; t < 180 && !moved(); t += 4) yield g.press(key, 4);
  yield g.until(() => exports.blocks().every((b) => b.kind === 0), 120);
  return { done: moved(), reason: moved() ? 'pushed' : 'did not move' };
};

// Enemies: the scene-actor registry list (gSceneActorRegistryNode: {next, actor},
// ending at a node with a NULL actor). Living as SceneActorRegistry_CountLiving
// counts them: health > 0 and status bit 0x20000 clear. src/scene/actor/registry/sub_080703A8.c.
exports.enemies = () => {
  const out = [];
  let node = g.u32(g.types.globals.gSceneActorRegistryNode.addr);
  for (let n = 0; node && n < 64; n++) {
    const actor = g.u32(node + 4);
    if (!actor) break;
    const a = g.at(actor, 'struct RoomActor');
    const pos = a.body.position;
    out.push({ addr: actor, category: a.category, health: a.health, alive: a.health > 0 && !(a.statusFlags & 0x20000), hitLock: a.hitLockTimer,
      x: pos.x, y: pos.y, z: pos.z, state: a.state2A8, view: a });
    node = g.u32(node);
  }
  return out;
};

// Fight the room's living enemies (exports.enemies). Each step tries a few short
// tactics from a snapshot (move 12 frames in each of the 8 directions, attack with
// B, step toward the target and attack), rolls each forward `look` frames, and keeps
// the best by damage dealt minus lost life (life costs more: opts.lifeCost); the
// distance to the target breaks ties. B is the weapon (measured: it kills the first
// skeletons; A and the shoulder buttons do nothing in a fight).
// Targets the game itself tracks for lock-on (src/player/target_registry/TargetRegistry_FindNearestInCone.c TargetRegistry:
// gMotionTargetRegistry.active->head.next, entries {body, flags, callback, next}, flag 1 enabled): every
// hittable enemy, including the ones outside the scene actor registry (the Bronze Armor
// of 2803). body is a SceneActorBody (position at +12, owner at +60). Health by layout:
// flag 0x10 a RoomActor (health +0x9C); Armor_ReceiveTargetEvent the armor
// (src/monsters/armor/Armor_ReceiveColliderContact.c ArmorContactOwner: health +0xB1C, max +0xB1E).
exports.targets = () => {
  const reg = g.u32(g.types.globals.gMotionTargetRegistry.addr), out = [];
  if (!reg) return out;
  for (let e = g.u32(reg + 0x18), n = 0; e && n < 64; e = g.u32(e + 12), n++) {
    const body = g.u32(e), flags = g.u32(e + 4), cb = g.u32(e + 8);
    if (!body) continue;
    const owner = g.u32(body + 60), fn = cb ? g.name(cb) : '';
    const armor = /^Armor_ReceiveTargetEvent/.test(fn) ? exports.armorCombatant(owner) : undefined;
    const health = flags & 0x10 ? g.s16(owner + 0x9c) : null;
    out.push({ addr: owner, entry: e, enabled: !!(flags & 1), callback: fn, x: g.s16(body + 12), y: g.s16(body + 14), z: g.s16(body + 16),
      health, alive: health === null ? !!(flags & 1) : health > 0, ...armor });
  }
  return out;
};

let ignoredScene, ignored;
exports.fightTargets = () => {
  const scene = exports.where().scene;
  if (scene !== ignoredScene) {
    ignoredScene = scene;
    ignored = new Map();
  }
  // An ignore lapses after 1800 frames: a ghoul that is invulnerable while
  // down (3386) gets up again, and a sealed arena opens only once it falls.
  for (const [addr, at] of ignored) if (g.frameNo - at > 1800) ignored.delete(addr);
  // The scene heap can give a later enemy the same address.
  const reg = exports.barrierTargets().concat(exports.vampireTargets(), exports.hresvelgrTargets(), exports.axeArmorTargets());
  const owners = new Set(reg.map((e) => e.addr));
  for (const enemy of exports.enemies()) {
    if (!enemy.alive || ignored.has(enemy.addr) || owners.has(enemy.addr)) continue;
    owners.add(enemy.addr);  // the lock-on registry can still list a defeated skeleton
    if (!exports.skeletonDefeated(enemy.view)) reg.push(enemy);
  }
  for (const t of exports.targets()) {
    if (t.alive && t.health !== null && !owners.has(t.addr) && !ignored.has(t.addr)) {
      reg.push(t);
      owners.add(t.addr);
    }
  }
  return reg;
};

exports.fight = function* (opts = {}) {
  const S = exports.session, p = $.gPlayers[0], start = S.frame, scene = exports.where().scene;
  const DIRS8 = ['up', 'down', 'left', 'right', 'up+left', 'up+right', 'down+left', 'down+right'];
  const progress = new Map(), living = exports.fightTargets, triedOtherWeapon = new Set();
  const initialGun = exports.weapon().gun;
  const initialLight = S.solar;
  const scriptControlsPlayer = () => Boolean(g.fn.ScriptUtility_IsControlFlagSet());
  const hpSum = () => living().reduce((s, e) => s + Math.max(0, e.health) * (e.barrier ? 20 : 1) + (e.guard ?? 0) / 2, 0);
  const toward = (e) => {
    const dx = e.x - p.position.x, dz = e.z - p.position.z;
    const sx = Math.abs(dx) > 40 ? Math.sign(dx) : 0, sz = Math.abs(dz) > 40 ? Math.sign(dz) : 0;
    return KEY8[`${sx},${sz}`];
  };
  const life = () => $.gPlayers[0]?.currentStatA ?? 0;
  let steps = 0, interruptions = 0, healAfter = 0, heavyHits = false, lastLife = life(), crowdTrance = false;
  while (exports.where().scene === scene && p && life() > 0 && living().length && S.frame - start < (opts.frames ?? 6000)) {
    if (yield* exports.clearInterruptions(opts)) {
      interruptions++;
      continue;
    }
    // A boss can take a third of the life bar in one exchange, more than
    // the preview window shows. Below half life, a caller that passes heal uses items.
    {
      const max = p.maximumStatA || 0;
      // A boss that takes a fifth of the bar in one exchange needs a longer
      // preview to show the hit, and life weighs more against damage dealt.
      if (max && lastLife - life() >= max / 5 && living().some((e) => e.boss)) heavyHits = true;
      lastLife = life();
      if (opts.heal && steps >= healAfter && max && life() * 2 < max) {
        const before = life();
        yield* opts.heal();
        if (life() <= before) healAfter = steps + 20;  // the menu stays shut while the player reels
        lastLife = life();
        if (opts.trace) opts.trace({ healed: [before, life()] });
        continue;
      }
    }
    // Intro and defeat scripts can expose a live target before input returns.
    // Wait for the next message or transition while the VM owns player control.
    if (scriptControlsPlayer()) {
      yield g.until(() => !scriptControlsPlayer() || exports.message().open || exports.where().scene !== scene, 120);
      continue;
    }
    const distance = (e) => Math.hypot(e.x - p.position.x, e.z - p.position.z, 2 * (e.y - p.position.y));
    const target = living().sort((a, b) => Number(Boolean(b.barrier)) - Number(Boolean(a.barrier)) || distance(a) - distance(b))[0];
    const tk = toward(target);
    const weapon = exports.weapon();
    const darkTrance = p.actionMode === 1, solarTrance = p.actionMode === 2;
    const transformed = darkTrance || solarTrance;
    const frame = transformed ? null : exports.gunFrame();
    // Once the last curtain starts breaking, the sensor can settle while
    // the sprite's destruction timer still holds the Count's damage guard.
    if (target.solarReactive && S.solar > 64) {
      S.setSolar(64);
      if (opts.trace) opts.trace({ boss: target.boss, threshold: 64, guard: target.solarGuard });
    }
    const pr = progress.get(target.addr) || { hp: target.health, since: steps };
    if (target.health < pr.hp) { pr.hp = target.health; pr.since = steps; }
    progress.set(target.addr, pr);
    // A boss whose intro has not played takes no damage (3095's armor wakes
    // when the player comes close: dialogue 1925). The preview keeps its
    // distance, so after 30 steps without damage walk up to it, at most 3 times.
    if (target.boss && steps - pr.since >= 30 && (pr.approaches || 0) < 3 && distance(target) > 160 &&
        steps - (pr.approachedAt ?? -99) >= 30) {
      pr.approaches = (pr.approaches || 0) + 1;
      pr.approachedAt = steps;
      const r = yield* exports.navigate([target.x, target.z], { frames: 180, noPush: true, noBreak: true,
        stopIf: () => exports.message().open || scriptControlsPlayer() || distance(target) < 160 });
      if (opts.trace) opts.trace({ approach: target.boss, reached: r.reached, distance: Math.round(distance(target)) });
      steps++;
      continue;
    }
    // A crowd (an arena sealed until its enemy count clears: 3386's ghouls
    // and bats) outlasts the plain weapon: Solar Django (else Dark),
    // once per fight, when the trance gauge is full.
    if (!crowdTrance && !transformed && living().filter((e) => !e.boss).length >= 4 &&
        exports.solarTranceReady()) {
      crowdTrance = true;
      let form = 'solar', changed = yield* exports.enterSolarTrance();
      if (!changed && exports.darkTranceReady()) { form = 'dark'; changed = yield* exports.enterDarkTrance(); }
      if (opts.trace) opts.trace({ trance: changed, tranceForm: form, crowd: living().length });
      if (changed) continue;
    }
    if (target.boss === 'Armor' && pr.tranceAttempt !== interruptions && exports.darkTranceReady()) {
      pr.tranceAttempt = interruptions;
      const changed = yield* exports.enterDarkTrance();
      if (opts.trace) opts.trace({ trance: changed, target: target.addr });
      if (changed) continue;
    }
    if (target.boss === 'Hresvelgr') {
      const flight = yield* exports.waitForHresvelgr(target);
      if (flight) {
        if (opts.trace) opts.trace({ flight, boss: target.boss, ...exports.where() });
        continue;
      }
      if (!pr.solarAttempt && exports.solarTranceReady()) {
        pr.solarAttempt = true;
        const changed = yield* exports.enterSolarTrance();
        if (opts.trace) opts.trace({ trance: changed, tranceForm: 'solar', target: target.addr });
        if (changed) continue;
      }
    }
    // Other bosses that hit for a fifth of the bar: Solar Django's attacks,
    // compared with the plain ones by the same search as for Hresvelgr.
    if (heavyHits && target.boss && target.boss !== 'Armor' && target.boss !== 'Hresvelgr' &&
        !pr.solarAttempt && exports.solarTranceReady()) {
      pr.solarAttempt = true;
      const changed = yield* exports.enterSolarTrance();
      if (opts.trace) opts.trace({ trance: changed, tranceForm: 'solar', target: target.addr });
      if (changed) continue;
    }
    if (target.boss === 'Hresvelgr' && !pr.triedFreeGun && !transformed && weapon.energy < (frame?.cost ?? 3)) {
      pr.triedFreeGun = true;
      const equip = yield* exports.equipEnergyFreeGun();
      if (equip && opts.trace) opts.trace({ equip, target: target.addr });
      if (equip?.done) { pr.since = steps; continue; }
    }
    if (frame && weapon.energy < frame.cost && distance(target) > 512 && !pr.triedCharge) {
      pr.triedCharge = true;
      const charge = yield* exports.chargeEnergy(frame.cost, { stopIf: () => living().some((e) => distance(e) < 512) });
      if (charge.done) continue;
    }
    if (!transformed && target.barrier && weapon.gun && !pr.triedSword) {
      pr.triedSword = true;
      const equip = yield* exports.quickChange({ gun: false });
      if (opts.trace) opts.trace({ equip, target: target.addr });
      if (equip.done) continue;
    }
    if (!transformed && !target.barrier && !triedOtherWeapon.has(target.addr) && exports.bags().frames.length &&
        ((frame && weapon.energy < frame.cost) || steps - pr.since >= 8)) {
      triedOtherWeapon.add(target.addr);
      const equip = yield* exports.quickChange({ gun: !weapon.gun });
      if (opts.trace) opts.trace({ equip, target: target.addr });
      if (equip.done) continue;
    }
    const tactics = DIRS8.map((k) => [[k, 12]]);
    const tranceTactics = solarTrance ? exports.solarTranceTactics(tk) : [];
    if (darkTrance) tactics.push(...exports.darkTranceTactics(tk));
    else if (!solarTrance) {
      if (weapon.gun) tactics.push(...exports.gunTactics(tk));
      else tactics.push([['b', 2], [0, 10]], ...(tk ? [[[tk, 6], ['b', 2], [0, 4]]] : []));
    }
    if (!transformed && (target.barrier || target.boss) && tk && !weapon.gun) tactics.push([[tk, 4], [tk + '+b', 4], [0, 16]]);
    const wait = exports.combatWait(target);
    if (solarTrance || target.boss || wait) tactics.push([[0, wait || 18]]);
    const root = S.snapshot(), hp0 = hpSum(), life0 = life(), gauge0 = p.statHundredths;
    // A boss that only fights back once woken (3466's armor idles until
    // struck, then hits hard) makes every attack look like a loss: after 40
    // steps without damage, trade life for damage (hits also fill the trance
    // gauge, and the armor rule turns Dark at full).
    if (pr.startHp === undefined) pr.startHp = target.health;
    const stalled = target.boss && (target.health === pr.startHp || steps - pr.since >= 12);
    const lifeCost = stalled ? 2 : opts.lifeCost ?? (heavyHits ? 8 : 3);
    const trinityHits = target.boss === 'Hresvelgr' ? exports.hresvelgrTrinityHits : null;
    const hits0 = trinityHits?.();
    // The session clock rewinds immediately when a speculative branch is restored.
    const decisionFrame = S.frame;
    const searchTactics = function* (choices, longPreview = false) {
      let best = null;
      for (const t of choices) {
        S.restore(root);
        for (const [k, n] of t) yield g.press(k, n);
        if (exports.where().scene !== scene) continue;  // walked out through a door
        const mid = S.snapshot();
        const look = opts.look ?? (forced ? 60 : longPreview ? exports.solarTranceLook(S.frame - decisionFrame) :
          target.boss ? (heavyHits ? 120 : 60) : weapon.gun ? 40 : 20);
        if (look > 0) yield g.press(0, look);
        if (exports.where().scene !== scene) continue;
        const e = living().find((actor) => actor.addr === target.addr), dist = e ? distance(e) : 0;
        const dealt = target.barrier ? 20 * (target.health - (e?.health ?? 0)) : hp0 - hpSum();
        const lost = life0 - life();
        const spent = Math.max(0, weapon.energy - exports.weapon().energy);
        const trinityCost = trinityHits ? exports.hresvelgrTrinityCost(hits0, trinityHits(), target.health) : 0;
        // Stalled: hits that fill the trance gauge count too (the Dark rule).
        const gauge = stalled ? Math.max(0, p.statHundredths - gauge0) : 0;
        const score = dealt + gauge - lifeCost * lost - trinityCost - spent / 8 - dist / 400 - (life() > 0 ? 0 : 10000);
        if (!best || score > best.score) best = { score, t, mid };
      }
      return best;
    };
    // Stalled on a boss: commit to stepping in and striking, since a single
    // preview sees only the first hit, which wakes it and deals nothing.
    const forced = stalled && !transformed ? DIRS8.map((k) => Array.from({ length: 6 }, () => [[k, 6], [k + '+b', 2], [0, 14]]).flat()) : null;
    let best = yield* searchTactics(forced || tactics);
    if (forced && opts.trace) opts.trace({ forced: best?.t[0][0], score: best && Math.round(best.score) });
    // Compare the best short move and both trance attacks at the same frame.
    // Keep only the initial action so the player can still react afterward.
    if (best && tranceTactics.length) best = (yield* searchTactics([best.t, ...tranceTactics], true)) ?? best;
    if (!best) { S.restore(root); break; }
    S.restore(best.mid);
    steps++;
    // Some targets are scripted actors or invulnerable during this encounter.
    if (!target.boss && !target.barrier && steps - pr.since > 40) { ignored.set(target.addr, g.frameNo); if (opts.trace) opts.trace({ ignore: target.addr, category: target.category }); }
    if (opts.trace && (steps % 10 === 0 || (solarTrance && steps === 1))) {
      const enemies = living();
      const hp = enemies.reduce((sum, enemy) => sum + enemy.health, 0);
      const guard = enemies.reduce((sum, enemy) => sum + (enemy.guard ?? 0), 0);
      const { scene, life, x, y, z } = exports.where();
      opts.trace({ fight: steps, hp, guard, scene, life, x, y, z, form: p.actionMode, enemies: enemies.length,
        ...(trinityHits ? { trinityHits: trinityHits() } : {}),
        ...(solarTrance ? { energy: p.currentStatB, motion: p.tetherMode, solar: exports.solarStatus() } : {}) });
    }
  }
  S.setSolar(initialLight);
  if (exports.where().scene === scene && life() > 0 && exports.weapon().gun !== initialGun)
    yield* exports.quickChange({ gun: initialGun });
  return { won: exports.where().scene === scene && life() > 0 && !living().length, life: life(), frames: S.frame - start, steps };
};
