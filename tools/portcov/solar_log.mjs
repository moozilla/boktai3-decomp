// The harness's solar interrupt log (tools/emu/harness.c "solarirqs") and the committed
// schedule (movie "solarIrqs"); see tools/portcov/solar_irqs.mjs.
export const HANDLER = 0x08243D28; // Solar_OnTimerInterrupt
// The solar functions game code calls and the input poll (Input_UpdatePadStates), where the
// ledger samples both engines; the port syncs at the same entries (port/game/game.c).
export const SYNCS = [0x08243C10, 0x08243CDC, 0x08243E10, 0x08243E30, 0x08243E4C, 0x08243E8C,
  0x08243EB8, 0x08243ED8, 0x08243EE4, 0x08243EF0, 0x08219B24];
export const HARNESS_LINE = `solarirqs ${[HANDLER, ...SYNCS].map(a => a.toString(16)).join(' ')}`;

// OUTDIR/solarirqs.tsv: "s K N F" (sync K, handler entries N, function index F),
// "l N V" (sensor set to V after N handler entries), "n N PC" (handler entry N+1 nested in
// the handler, whose last memory access was at PC), "end SYNCS N POLLS NESTED".
export function parseLog(text) {
  const syncs = [], functions = [], lux = [], nested = [];
  let end = null;
  for (const line of text.split('\n')) {
    const [kind, ...rest] = line.trim().split(/\s+/);
    const values = rest.map(Number);
    if (kind === 's') { syncs.push(values[1]); functions.push(values[2]); }
    else if (kind === 'l') lux.push(values);
    else if (kind === 'n') nested.push([values[0], parseInt(rest[1], 16)]);
    else if (kind === 'end') end = { syncs: values[0], handlers: values[1], polls: values[2], nested: values[3] };
  }
  return { syncs, functions, lux, nested, end };
}

// The movie field from a log: deltas of the handler count per sync and the sensor changes.
export function scheduleFrom(log) {
  let previous = 0;
  return { syncs: log.syncs.map((n) => { const d = n - previous; previous = n; return d; }), lux: log.lux };
}

// The committed schedule against the ROM's, over the syncs the ROM ran. Null when equal.
export function compareSchedule(committed, rom) {
  if (!rom.end) return 'The ROM recorded no solar interrupt schedule';
  let n = 0;
  const counts = committed.syncs.map((d) => (n += d));
  for (let i = 0; i < rom.syncs.length; i++)
    if (counts[i] !== rom.syncs[i])
      return `Solar interrupt schedule differs at sync ${i}: committed ${counts[i] ?? null}, ROM ${rom.syncs[i]}`;
  const changes = committed.lux ?? [];
  for (let i = 0; i < rom.lux.length; i++)
    if (JSON.stringify(changes[i] ?? null) !== JSON.stringify(rom.lux[i]))
      return `Solar sensor change ${i} differs: committed ${JSON.stringify(changes[i] ?? null)}, ROM ${JSON.stringify(rom.lux[i])}`;
  return null;
}
