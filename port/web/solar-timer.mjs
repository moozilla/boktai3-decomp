// A recording describes when the cartridge interrupted the CPU. Both the
// browser and Node feed these timings to the same compiled timer handler.
export function installSolarTimer(ex, { syncs, lux = [], nested = [] }) {
  if (syncs.some(d => !Number.isInteger(d) || d < 0 || d > 0xffff))
    throw new Error('Invalid solar timer delta');
  const at = ex.port_solar_schedule(syncs.length, lux.length, nested.length);
  if (!at) throw new Error('Solar interrupt schedule exceeds the game buffer');
  new Uint16Array(ex.memory.buffer, ex.port_solar_deltas(), syncs.length).set(syncs);
  // A nest without a sync (legacy recording) is not placed by it.
  new Uint32Array(ex.memory.buffer, at, 2 * lux.length + 5 * nested.length)
    .set([...lux.flat(), ...nested.flatMap(([n, k, a, d = 1, sync = 0xFFFFFFFF]) => [n, k, a, d, sync])]);
}

export function timerStats(ex) {
  const [syncs, handlers, driven, ahead, stalled, skipped, overrun, first, nested, nestMissed] =
    new Uint32Array(ex.memory.buffer, ex.port_solar_stats(), 10);
  return { syncs, handlers, driven, ahead, stalled, skipped, overrun, firstMiss: first - 1, nested, nestMissed };
}
