const CARDINAL = [[0, 1], [1, 0], [0, -1], [-1, 0]];

function floorManager() {
  const definition = g.types.globals.gNamedActorManager;
  const address = definition ? g.u32(definition.addr) : 0;
  return address ? g.at(address, 'struct NamedObjectManager') : null;
}

exports.movingFloors = () => {
  const manager = floorManager(), floors = [];
  if (manager) for (let i = 0; i < 12; i++) {
    if (manager.used & (1 << i) && manager.slots[i].kind === 1) floors.push(manager.slots[i]);
  }
  return floors;
};

// MovingPlatform_RegisterFollowCells temporarily gives these cells a floor.
// Check the authored cells so a moving platform does not look like a bridge.
function floorGaps(grid) {
  const cells = $.gTerrainMap.cells;
  const base = Number(cells.$addr ?? cells);
  const bytes = g.bytes(base + 12, grid.w * grid.h * 4);
  // (not a cell gate's pit, which is crossed along a wall: world.hugAcross)
  return new Set(grid.cells.filter((cell) => bytes[cell.index * 4 + 2] & 0xc0 && !cell.gatedGap).map((cell) => `${cell.x},${cell.z}`));
}

function routePoints(floor, header) {
  const route = header + 4 + floor.routeId * 4;
  const count = g.u8(route), offset = g.u16(route + 2);
  return Array.from({ length: count }, (_, i) => {
    const point = header + offset + i * 8;
    return { x: g.s16(point), z: g.s16(point + 2), wait: g.u8(point + 4) };
  });
}

exports.planMovingFloor = (grid, here, goals, gaps, floors) => {
  const sides = (point, y) => {
    const [x, z] = exports.cellOf(point.x, point.z);
    return CARDINAL.map(([dx, dz]) => grid.at(x + dx, z + dz))
      .filter((cell) => cell?.open && cell.level === (y >> 8) && !gaps.has(`${cell.x},${cell.z}`));
  };
  const trips = [];
  for (const { floor, points, y } of floors) for (let i = 0; points.length > 1 && i < points.length; i++) {
    const board = points[i], arrival = points[(i + 1) % points.length];
    for (const launch of sides(board, y)) {
      for (const leave of sides(arrival, y)) trips.push({ floor, launch, board, arrival, leave });
    }
  }
  const pending = [{ position: here, cost: 0 }], costs = new Map([[here.join(','), 0]]);
  let best;
  while (pending.length) {
    pending.sort((a, b) => a.cost - b.cost);
    const state = pending.shift();
    if (state.cost !== costs.get(state.position.join(','))) continue;
    if (best && state.cost >= best.cost) break;
    if (state.first) {
      const finish = exports.findPath(grid, state.position, goals, gaps);
      const cost = finish && state.cost + finish.length;
      if (cost && (!best || cost < best.cost)) best = { ...state.first, cost };
    }
    const approaches = new Map();
    for (const trip of trips) {
      const launch = `${trip.launch.x},${trip.launch.z}`;
      if (!approaches.has(launch)) approaches.set(launch, exports.findPath(grid, state.position, new Set([launch]), gaps));
      const approach = approaches.get(launch);
      if (!approach) continue;
      const position = [trip.leave.x, trip.leave.z], key = position.join(',');
      const cost = state.cost + approach.length + Math.ceil(Math.hypot(trip.arrival.x - trip.board.x, trip.arrival.z - trip.board.z) / 256);
      if (cost >= (costs.get(key) ?? Infinity)) continue;
      costs.set(key, cost);
      pending.push({ position, cost, first: state.first ?? trip });
    }
  }
  return best;
};

// target: a box name (a door), or { cells: ['x,z', ...] } (a spot to stand on,
// such as next to a candlestick across a gap).
exports.approachMovingFloor = function* (target, opts = {}) {
  const floors = exports.movingFloors(), routes = $.gTerrainMap?.routes;
  const cells = typeof target === 'object' ? new Set(target.cells) : null;
  const box = floors.length && (cells ? { x0: 0, z0: 0, x1: 1 << 16, z1: 1 << 16 } : exports.boxes().find((entry) => entry.name === target));
  if (!routes || !box) return null;
  const grid = exports.grid(), player = $.gPlayers[0];
  if (!player || !grid) return null;
  const gaps = floorGaps(grid), here = exports.cellOf(player.position.x, player.position.z);
  const blocked = new Set(gaps);
  for (const entry of exports.boxes().filter((entry) => opts.avoid?.includes(entry.name))) {
    for (let z = entry.z0 >> 8; z <= (entry.z1 - 1) >> 8; z++) {
      for (let x = entry.x0 >> 8; x <= (entry.x1 - 1) >> 8; x++) blocked.add(`${x},${z}`);
    }
  }
  const goals = new Set(grid.cells.filter((cell) => cell.open && !gaps.has(`${cell.x},${cell.z}`) &&
    (!cells || cells.has(`${cell.x},${cell.z}`)) &&
    cell.x >= box.x0 >> 8 && cell.x <= (box.x1 - 1) >> 8 &&
    cell.z >= box.z0 >> 8 && cell.z <= (box.z1 - 1) >> 8).map((cell) => `${cell.x},${cell.z}`));
  if (!goals.size || exports.findPath(grid, here, goals, blocked)) return { gaps };
  const header = Number(routes.$addr ?? routes);
  const plan = exports.planMovingFloor(grid, here, goals, blocked,
    floors.map((floor) => ({ floor, points: routePoints(floor, header), y: floor.body.position.y })));
  if (!plan) return { gaps };
  const { floor, launch, board, arrival, leave } = plan;
  const session = exports.session, root = session.snapshot(), scene = exports.where().scene;
  const docked = (point) => floor.state === 3 && (floor.flags & 1) &&
    floor.body.position.x === point.x && floor.body.position.z === point.z;
  const attached = () => floorManager()?.followName === floor.name;
  const sameRoom = () => exports.where().scene === scene;
  const cross = function* () {
    const approach = yield* exports.navigate([launch.x * 256 + 128, launch.z * 256 + 128], {
      avoid: opts.avoid, avoidCells: gaps, tolerance: 24,
    });
    if (!approach.reached || !sameRoom()) return 'launch landing unreachable';
    const ready = () => docked(board) && floor.route.unknown3 + 40 < board.wait;
    yield g.until(ready, 850);
    if (!ready()) return 'floor did not dock';
    yield* exports.stepTo(board.x >> 8, board.z >> 8, { tolerance: 24, frames: 45 });
    if (!attached()) return 'boarding did not attach';
    yield g.until(() => docked(arrival) || !attached() || !sameRoom(), 850);
    if (!sameRoom() || !attached() || !docked(arrival)) return 'floor did not carry to the landing';
    return (yield* exports.stepTo(leave.x, leave.z, { frames: 45 })).reached ? null : 'departure landing unreachable';
  };
  const reason = yield* cross(), done = reason === null;
  if (!done) {
    session.restore(root);
    yield g.press(0, 1);
  }
  return { gaps, done, reason, name: floor.name, board, arrival, leave: [leave.x, leave.z] };
};

exports.crossMovingFloors = function* (box, opts) {
  let transit;
  for (let i = 0; i < 12; i++) {
    transit = yield* exports.approachMovingFloor(box, opts);
    if (transit?.name !== undefined) {
      const { gaps, ...trip } = transit;
      opts.trace?.(trip);
    }
    if (!transit?.done) break;
  }
  return transit?.gaps;
};

// The cells a floor's route passes over, in order (points are cell centres; legs
// run along an axis or diagonally a cell at a time).
function routeCells(points) {
  const cells = [];
  for (let i = 0; i + 1 < points.length; i++) {
    let [x, z] = exports.cellOf(points[i].x, points[i].z);
    const [x1, z1] = exports.cellOf(points[i + 1].x, points[i + 1].z);
    for (;;) {
      if (!cells.some(([cx, cz]) => cx === x && cz === z)) cells.push([x, z]);
      if (x === x1 && z === z1) break;
      x += Math.sign(x1 - x);
      z += Math.sign(z1 - z);
    }
  }
  return cells;
}

const NORTH_EAST_SOUTH_WEST = [[0, -1], [1, 0], [0, 1], [-1, 0]];

// Attack the thing in cell (tx, tz) from a moving floor: when every cell in line with it
// (dist 1-3) is a gap the floor crosses (3522's candlesticks stand across a pit from its
// route), board the floor at a stop, face the target, and attack each time the floor
// carries the player into line, until done() holds. Leaves at a stop with a landing.
exports.hitFromMovingFloor = function* (tx, tz, opts = {}) {
  const floors = exports.movingFloors(), routes = $.gTerrainMap?.routes;
  const grid = exports.grid(), player = $.gPlayers[0];
  if (!floors.length || !routes || !grid || !player) return { done: false, reason: 'no moving floor' };
  const header = Number(routes.$addr ?? routes), gaps = floorGaps(grid);
  const here = exports.cellOf(player.position.x, player.position.z);
  const done = opts.done || (() => false);
  for (const floor of floors) {
    const points = routePoints(floor, header), y = floor.body.position.y;
    const lines = [];
    for (const [cx, cz] of routeCells(points)) {
      for (let dir = 0; dir < 4; dir++) for (const dist of opts.dists ?? [1, 2, 3]) {
        const [dx, dz] = NORTH_EAST_SOUTH_WEST[dir];
        if (cx + dx * dist === tx && cz + dz * dist === tz) lines.push({ cx, cz, dir, dist });
      }
    }
    if (!lines.length) continue;
    // a stop to board from: a landing beside it that the player can walk to
    const stops = points.filter((point) => point.wait > 0).map((board) => {
      const [bx, bz] = exports.cellOf(board.x, board.z);
      const landing = NORTH_EAST_SOUTH_WEST.map(([dx, dz]) => grid.at(bx + dx, bz + dz))
        .find((cell) => cell?.open && cell.level === (y >> 8) && !gaps.has(`${cell.x},${cell.z}`) &&
          (`${cell.x},${cell.z}` === here.join(',') || exports.findPath(grid, here, new Set([`${cell.x},${cell.z}`]), gaps)));
      return landing && { board, landing };
    }).filter(Boolean);
    if (!stops.length) continue;
    const { board, landing } = stops[0];
    const docked = (point) => floor.state === 3 && (floor.flags & 1) &&
      floor.body.position.x === point.x && floor.body.position.z === point.z;
    const attached = () => floorManager()?.followName === floor.name;
    const session = exports.session, root = session.snapshot(), scene = exports.where().scene;
    const approach = yield* exports.navigate([landing.x * 256 + 128, landing.z * 256 + 128], { avoid: opts.avoid, avoidCells: gaps, tolerance: 24 });
    if (!approach.reached || exports.where().scene !== scene) { session.restore(root); yield g.press(0, 1); continue; }
    const ready = () => docked(board) && floor.route.unknown3 + 40 < board.wait;
    yield g.until(ready, 850);
    if (ready()) yield* exports.stepTo(board.x >> 8, board.z >> 8, { tolerance: 24, frames: 45 });
    if (!attached()) { session.restore(root); yield g.press(0, 1); continue; }
    // In line: across the line of fire within 40 units of the target's centre.
    const inLine = (line) => {
      const p = player.position, across = line.dir % 2 === 0 ? p.x - (tx * 256 + 128) : p.z - (tz * 256 + 128);
      const [px, pz] = exports.cellOf(p.x, p.z);
      return Math.abs(across) < 40 && (line.dir % 2 === 0 ? pz === line.cz : px === line.cx);
    };
    let shots = 0;
    for (let t = 0; t < (opts.frames ?? 1600) && !done() && attached() && shots < (opts.hits ?? 6); t++) {
      const line = lines.find(inLine);
      if (!line) { yield g.press(0, 1); continue; }
      const key = exports.DIR_KEYS[line.dir];
      yield g.press(key, 1);  // turn to it (a frame's step stays on the floor)
      yield g.press(key + '+b', 2);
      shots++;
      for (let i = 0; i < 30 && !done(); i++) yield g.press(0, 1);
      while (lines.some(inLine) && attached() && !done()) yield g.press(0, 1);
    }
    const hit = done();
    // leave at a stop with a landing (the boarding one, at the latest on the way back)
    yield g.until(() => docked(board) || !attached(), 1200);
    if (attached() && docked(board)) yield* exports.stepTo(landing.x, landing.z, { frames: 45 });
    const onLanding = exports.where().scene === scene && !attached() &&
      exports.cellOf(player.position.x, player.position.z).join(',') === `${landing.x},${landing.z}`;
    if (!hit || !onLanding) { session.restore(root); yield g.press(0, 1); return { done: false, reason: hit ? 'stranded on the floor' : 'no hit', shots }; }
    return { done: true, shots, board: [board.x >> 8, board.z >> 8], landing: [landing.x, landing.z] };
  }
  return { done: false, reason: 'no floor route in line' };
};

exports.floorGaps = (grid = exports.grid()) => floorGaps(grid);

// Every cell some moving floor's route passes over ('x,z').
exports.floorTrack = () => {
  const routes = $.gTerrainMap?.routes, out = new Set();
  if (!routes) return out;
  const header = Number(routes.$addr ?? routes);
  for (const floor of exports.movingFloors()) for (const [x, z] of routeCells(routePoints(floor, header))) out.add(`${x},${z}`);
  return out;
};
