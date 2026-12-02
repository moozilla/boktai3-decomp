// Scene 3979's strike trap colliders each occupy only part of a tile.
// Walk the intervening lane around the Slime and Mummy rather than
// crossing the trap centers on the shortest grid path.
const lane = [[1408, 2176], [1664, 2176], [1920, 2176], [2176, 1920], [2210, 1750],
  [2070, 1580], [1940, 1410], [1940, 1152], [2176, 896], [2432, 896]];

export function* crossFrostCorridor(p, northbound) {
  if (p.scene !== 3979) return false;
  const destination = northbound ? 3984 : 3972;
  const route = northbound ? [...lane, [2432, 384]] : [...lane.slice().reverse(), [384, 2176]];
  const tolerance = northbound ? 20 : 23;
  for (const [x, z] of route) {
    const reached = yield* p.walkTo(x, z, { tolerance, frames: x === 384 ? 110 : 70 });
    if (p.scene === destination) return true;
    if (!reached) return false;
  }
  return yield* p.until(() => p.scene === destination, 120);
}
