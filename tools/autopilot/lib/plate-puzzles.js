exports.solvePlatePuzzle = function* (puzzle, opts) {
  const goalPlates = new Set(puzzle.plates);
  let moves = 0;
  while (moves < 12 && exports.conditionsAllow(puzzle.cond)) {
    const plates = exports.floorSwitches().filter((plate) => goalPlates.has(plate.name));
    if (plates.length !== goalPlates.size) break;
    const grid = exports.grid(), { x, z } = exports.where();
    if (!grid) break;
    const goals = new Set(plates.map((plate) => exports.cellOf(plate.x, plate.z).join(',')));
    const plan = exports.planPushes(grid, exports.cellOf(x, z), goals, exports.blocks(), 3500, { occupy: true });
    if (!plan?.length) break;
    const result = yield* exports.push(plan[0], opts);
    if (opts.trace) opts.trace({ push: plan[0], ...result });
    if (!result.done) break;
    moves++;
  }
  return { done: !exports.conditionsAllow(puzzle.cond), moves };
};

// A floor switch that releases when left (FloorSwitch on_release) can only be
// held by a block. Where the room has live script-driven spikes, a switch's
// press script usually pauses them (ancient tree 3219: SceneIndicator_Pause on
// press, _Resume on release). Push a block onto each such switch, setting
// one-shot strike traps off on the way. With the coffin in the room, setting
// the traps off and pushing can shove it against the block where it can't be
// grabbed: then park it first on a cell far from the strike traps.
exports.holdSwitchWithBlock = function* (opts = {}) {
  const spikes = () => exports.sceneSpikes().filter((s) => s.mode === 2 && s.visible);
  // opts.door: the switch holds a door open instead (3949: sliding doors 0x2280 open
  // on press, close on release), so no spikes need be live.
  if (!spikes().length && !opts.door) return null;
  const plates = exports.floorSwitches().filter((sw) => sw.release && !sw.pressed);
  if (opts.door && !exports.blocks().some((b) => b.kind === 0)) return null;
  if (!plates.length) return null;
  const session = exports.session, root = session.snapshot(), life = exports.where().life;
  const coffin = () => exports.coffinAvailable() && $.gTetherActor;
  // The coffin is free when its cell is open floor with no block on it and not
  // within 48 units of a block cell's edge.
  const coffinFree = () => {
    const c = coffin();
    if (!c) return true;
    const { x, z } = c.position;
    return !exports.blocks().some((b) => x > b.x * 256 - 48 && x < b.x * 256 + 304 && z > b.z * 256 - 48 && z < b.z * 256 + 304);
  };
  const parking = [null];
  if (coffin()) {
    // Park near where it lies, clear of the blocks' push routes (the block,
    // the switch and the cells between) and of spikes, traps and enemies.
    const grid = exports.grid();
    const bad = new Set([...exports.floorTrapCells(), ...spikes().map((s) => s.cell.join(','))]);
    const route = [];
    for (const b of exports.blocks()) for (const plate of plates) {
      const [px, pz] = exports.cellOf(plate.x, plate.z);
      for (let x = Math.min(b.x, px); x <= Math.max(b.x, px); x++)
        for (let z = Math.min(b.z, pz); z <= Math.max(b.z, pz); z++) route.push([x, z]);
    }
    const enemies = exports.fightTargets().map((e) => [e.x >> 8, e.z >> 8]);
    const near = (list, c, r) => list.some(([x, z]) => Math.abs(x - c.x) <= r && Math.abs(z - c.z) <= r);
    const at = exports.cellOf(coffin().position.x, coffin().position.z), level = grid?.at(...at)?.level;
    const cells = (grid?.cells || []).filter((c) => c.open && c.level === level && !bad.has(`${c.x},${c.z}`) &&
      !near(route, c, 1) && !near(enemies, c, 1) && exports.findPath(grid, at, new Set([`${c.x},${c.z}`]), bad));
    cells.sort((a, b) => Math.hypot(a.x - at[0], a.z - at[1]) - Math.hypot(b.x - at[0], b.z - at[1]));
    parking.push(...cells.slice(0, 3).map((c) => [c.x, c.z]));
  }
  for (const park of parking) for (const plate of plates) {
    session.restore(root);
    if (park) {
      const r = yield* exports.dragCoffinTo([park[0] * 256 + 128, park[1] * 256 + 128], opts);
      if (opts.trace) opts.trace({ park, ...r });
      yield g.press(0, 20);
      if (!r.reached) continue;
    }
    if (opts.heal) yield* opts.heal();
    const [gx, gz] = exports.cellOf(plate.x, plate.z);
    // The coffin or the player can press it too, but only a block stays.
    const held = () => exports.floorSwitches().some((sw) => sw.addr === plate.addr && sw.pressed) &&
      exports.blocks().some((b) => b.x === gx && b.z === gz);
    // An ice block (type 1) is idle for a moment between the cells it slides
    // across: wait until every block has stayed put and idle for 16 frames.
    const settle = function* () {
      let last = '', same = 0;
      for (let t = 0; t < 300 && same < 2; t += 8) {
        const now = exports.blocks().map((b) => `${b.x},${b.z},${b.kind}`).join(' ');
        same = now === last && exports.blocks().every((b) => b.kind === 0) ? same + 1 : 0;
        last = now;
        yield g.press(0, 8);
      }
    };
    let moves = 0;
    while (moves < 12 && !held()) {
      const grid = exports.grid(), { x, z } = exports.where();
      if (!grid) break;
      const walls = exports.floorTrapCells();
      for (const k of exports.strikeTrapCells()) walls.delete(k);
      const plan = exports.planPushes(grid, exports.cellOf(x, z), new Set([`${gx},${gz}`]), exports.blocks(), 20000, { occupy: true, avoidCells: walls });
      if (!plan?.length) break;
      const r = yield* exports.push(plan[0], { ...opts, allowStrikeTraps: true });
      if (opts.trace) opts.trace({ hold: plate.name, push: plan[0], ...r });
      if (!r.done) break;
      yield* settle();
      moves++;
    }
    yield g.press(0, 30);
    yield* settle();
    if (held() && !spikes().length && coffinFree() && exports.where().life > 0) {
      // Away from the strike traps before healing: back to the coffin.
      const c = coffin(), near = () => g.fn.Player_TestNearbyInteraction($.gPlayers[0].$addr);
      if (c) yield* exports.navigate([c.position.x, c.position.z], { ...opts, noPush: true, noBreak: true, allowStrikeTraps: true, stopIf: near });
      if (opts.heal) yield* opts.heal();
    }
    if (held() && !spikes().length && coffinFree() && exports.where().life > 0)
      return { done: true, plate: plate.name, park, moves, life: exports.where().life, lifeBefore: life };
    if (opts.trace) opts.trace({ hold: plate.name, park, held: held(), coffinFree: coffinFree(), coffin: coffin() && [coffin().position.x, coffin().position.z] });
  }
  session.restore(root);
  yield g.press(0, 1);
  return { done: false };
};
