// The shared escort setup (proc 845) installs proc 841 on the tether actor.
exports.dragHazards = new Map();  // scene -> cells where dragging cost life
exports.coffinAvailable = () => $.gTetherActor?.interactionScriptId === 841;

// Player_TestNearbyInteraction checks the range and the two actors' terrain.
// Face the coffin and press A. Once player mode 6 is active, keep A held
// through walking and snapshot moves until a script takes over.
// Strike traps and axe armors swing on timers. Where the coffin lies in their
// reach, try the whole drag after a range of waits from one snapshot and keep
// the first that reaches the door without being hit (else the plain attempt).
exports.carryCoffin = function* (door, opts) {
  const session = exports.session, player = $.gPlayers[0], scene = exports.where().scene;
  const hazards = exports.dragHazards.get(scene);
  const near = hazards && [...hazards].some((k) => {
    const [cx, cz] = k.split(',').map(Number), c = $.gTetherActor?.position;
    return c && Math.abs((c.x >> 8) - cx) <= 1 && Math.abs((c.z >> 8) - cz) <= 1;
  });
  if (!session || !near) return yield* dragOnce(door, opts);
  const root = session.snapshot(), life = player.currentStatA;
  for (let wait = 0; wait <= 144; wait += 12) {
    session.restore(root);
    if (wait) yield g.press(0, wait);
    const r = yield* dragOnce(door, opts);
    if (exports.where().scene !== scene && player.currentStatA >= life) {
      if (opts.trace) opts.trace({ timing: wait });
      session.restore(root);
      if (wait) yield g.press(0, wait);
      return yield* dragOnce(door, opts);
    }
  }
  session.restore(root);
  if (opts.trace) opts.trace({ timing: null, hazards: [...hazards] });
  return yield* dragOnce(door, opts);
};

exports.dragCoffinTo = (target, opts) => dragOnce(target, opts);
// A block on a pressed floor switch is holding it (holdSwitchWithBlock): then
// walks neither push nor break blocks.
const holding = () => exports.blocks().some((b) => exports.floorSwitches().some((sw) =>
  sw.pressed && exports.cellOf(sw.x, sw.z).join(',') === `${b.x},${b.z}`));
function* dragOnce(door, opts) {
  const player = $.gPlayers[0], coffin = $.gTetherActor;
  const attached = () => player.tetherMode === 6;
  const nearby = () => g.fn.Player_TestNearbyInteraction(player.$addr);
  if (!attached() && (coffin.interactionLock || coffin.state === 2)) {
    yield* exports.standClear(coffin, opts);
    yield g.until(() => !coffin.interactionLock && coffin.state !== 2, 900);
  }
  if (!attached()) {
    if (!nearby()) {
      // noPush/noBreak: a block may be holding a switch (holdSwitchWithBlock)
      const walk = { ...opts, noPush: holding(), noBreak: holding(), allowStrikeTraps: true, stopIf: nearby };
      const { x, z } = coffin.position;
      yield* exports.navigate([x, z], walk);
      // A coffin pushed against a block sits on a cell edge: try the cells
      // round it, nearest first.
      const [cx, cz] = exports.cellOf(x, z), grid = exports.grid();
      const round = [[1, 0], [-1, 0], [0, 1], [0, -1], [1, 1], [-1, 1], [1, -1], [-1, -1]]
        .map(([dx, dz]) => [cx + dx, cz + dz]).filter(([ax, az]) => grid?.at(ax, az)?.open)
        .sort((a, b) => Math.hypot(a[0] * 256 + 128 - x, a[1] * 256 + 128 - z) - Math.hypot(b[0] * 256 + 128 - x, b[1] * 256 + 128 - z));
      for (const [ax, az] of round) {
        if (nearby() || Math.hypot(player.position.x - x, player.position.z - z) < 160) break;
        yield* exports.navigate([ax * 256 + 128, az * 256 + 128], walk);
      }
      if (!nearby() && Math.hypot(player.position.x - x, player.position.z - z) >= 384) return { grabbed: false, reason: 'coffin out of reach' };
    }
    const session = exports.session, root = session.snapshot();
    // Face it: a tap toward each side, then a step out and back.
    const tries = [null, ...[0, 1, 2, 3].map((d) => [d, 3]), ...[0, 1, 2, 3].map((d) => [d, 14])];
    for (const t of tries) {
      session.restore(root);
      if (t) {
        const [dir, n] = t;
        yield g.press(exports.DIR_KEYS[dir], n);
        if (n > 3) yield g.press(exports.DIR_KEYS[(dir + 2) % 4], 4);
      }
      if (!nearby()) continue;
      yield g.press('a', 2);
      if (attached()) break;
    }
    if (!attached()) {
      session.restore(root);
      yield g.press(0, 1);
      return { grabbed: false, reason: 'could not grab coffin' };
    }
  }
  const keys = g.keys;
  let reading = false;
  const lostGrip = () => !reading && !attached() && !g.fn.ScriptUtility_IsControlFlagSet();
  // Axe armors, strike traps and patrols all knock the coffin loose. Where
  // life drops, remember the cell for this room: later routes go round it.
  const scene = exports.where().scene;
  if (!exports.dragHazards.has(scene)) exports.dragHazards.set(scene, new Set());
  const hazards = exports.dragHazards.get(scene);
  let life = player.currentStatA;
  // TetherActor_UpdateSecondaryLock: the drag wears down secondaryValue; at
  // zero the coffin locks (interactionLock), shakes for 128 frames
  // (TetherActor_UpdateLockedShake) and bursts: the recovery state's
  // secondaryCollider hits everything within 128-256 units and the coffin
  // roams. That is the coffin, not the floor: learn no hazard from it.
  const struggling = () => Boolean(coffin.interactionLock) || coffin.state === 2;
  const hurt = () => {
    if (player.currentStatA < life && !struggling()) hazards.add(exports.cellOf(player.position.x, player.position.z).join(','));
    life = player.currentStatA;
    return false;
  };
  g.keys = keys | g.keyMask('a');
  try {
    // A block can't be pushed or broken with the coffin in tow: no path means
    // let go and clear the way first (below).
    const route = yield* exports.navigate(door, { ...opts, avoidEnemies: true, noPush: true, noBreak: true,
      // Game over: stop with A released, or the menu never sees a new A press.
      stopIf: () => hurt() || struggling() || lostGrip() || Boolean(exports.gameOverActive?.()) || Boolean(opts.stopIf?.()),
      beforeText: () => { reading = true; g.keys = keys; } });
    if (exports.gameOverActive?.()) {
      g.keys = keys;
      yield* exports.clearInterruptions({ trace: opts.trace });
      return { grabbed: true, ...route, reason: 'lost grip', gameOver: true };
    }
    if (!route.reached && struggling() && exports.where().scene === scene) {
      // Let go and stand clear until it settles, then the caller grabs it again.
      g.keys = keys;
      yield g.press(0, 2);
      yield* exports.standClear(coffin, { ...opts, avoid: [...(opts.avoid || []), door].filter((d) => typeof d === 'string') });
      yield g.until(() => !struggling() && !g.fn.ScriptUtility_IsControlFlagSet(), 900);
      return { grabbed: true, ...route, reason: 'struggle' };
    }
    if (!route.reached && lostGrip()) return { grabbed: true, ...route, reason: 'lost grip' };
    if (!route.reached && route.reason === 'no path' && !holding() && exports.where().scene === scene) {
      g.keys = keys;
      yield g.press(0, 2);
      const cleared = yield* clearWay(door, opts);
      if (opts.trace) opts.trace({ clearWay: door, ...cleared });
      if (cleared.done) return { grabbed: true, ...route, reason: 'cleared' };
    }
    return { grabbed: true, ...route };
  } finally {
    g.keys = keys;
  }
}

// Walk to the open cell 2-3 cells from the coffin that is nearest the player,
// away from live spikes and traps: outside the burst's 256-unit reach.
exports.standClear = function* (coffin, opts = {}) {
  const grid = exports.grid();
  if (!grid) return;
  const { x, z } = coffin.position, p = $.gPlayers[0].position;
  // opts.avoidCells: more cells to keep off ("x,z"; the pilot's drop switches).
  const bad = new Set([...exports.floorTrapCells(), ...(opts.avoidCells || []),
    ...exports.sceneSpikes().filter((s) => s.visible && s.mode === 2).map((s) => s.cell.join(','))]);
  const here = exports.cellOf(p.x, p.z);
  // Never toward a door: standing in its box would leave the coffin behind.
  for (const b of exports.boxes()) if (/^CD/.test(b.name) || (opts.avoid || []).includes(b.name))
    for (let cz = (b.z0 >> 8) - 1; cz <= ((b.z1 - 1) >> 8) + 1; cz++) for (let cx = (b.x0 >> 8) - 1; cx <= ((b.x1 - 1) >> 8) + 1; cx++)
      if (!(b.x1 - b.x0 > 1024)) bad.add(`${cx},${cz}`);
  const cells = grid.cells.filter((c) => {
    const d = Math.hypot(c.x * 256 + 128 - x, c.z * 256 + 128 - z);
    return c.open && d >= 420 && d <= 900 && !bad.has(`${c.x},${c.z}`);
  }).map((c) => ({ c, path: exports.findPath(grid, here, new Set([`${c.x},${c.z}`]), bad) }))
    .filter((e) => e.path).sort((a, b) => a.path.length - b.path.length);
  if (!cells.length) return;
  const { c } = cells[0];
  const doors = exports.boxes().filter((b) => /^CD/.test(b.name)).map((b) => b.name);
  yield* exports.navigate([c.x * 256 + 128, c.z * 256 + 128], { ...opts, avoid: [...(opts.avoid || []), ...doors],
    avoidCells: [...bad], noPush: holding(), noBreak: holding(), frames: 240, stopIf: undefined });
};

// Push blocks (PuzzleBlock planning) until the door box is reachable, on foot.
function* clearWay(door, opts) {
  const grid0 = exports.grid(), box = typeof door === 'string' && exports.boxes().find((b) => b.name === door.toUpperCase());
  if (!grid0 || !box) return { done: false, reason: 'no box' };
  const goals = new Set();
  for (let cz = box.z0 >> 8; cz <= (box.z1 - 1) >> 8; cz++) for (let cx = box.x0 >> 8; cx <= (box.x1 - 1) >> 8; cx++)
    if (grid0.at(cx, cz)?.open) goals.add(`${cx},${cz}`);
  for (let moves = 0; moves < 6; moves++) {
    const grid = exports.grid(), p = $.gPlayers[0].position, here = exports.cellOf(p.x, p.z);
    const traps = exports.floorTrapCells();
    if (exports.findPath(grid, here, goals, traps)) return { done: true, moves };
    const plan = exports.planPushes(grid, here, goals, exports.blocks(), undefined, { avoidCells: traps });
    if (!plan?.length) return { done: false, reason: 'no push plan', moves };
    const r = yield* exports.push(plan[0], { ...opts, avoid: opts.avoid });
    if (!r.done) return { done: false, reason: r.reason, moves };
  }
  return { done: false, reason: 'too many pushes' };
}
