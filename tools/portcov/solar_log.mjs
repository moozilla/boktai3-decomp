// The harness's solar interrupt log (tools/emu/harness.c "solarirqs") and the committed
// schedule (movie "solarIrqs"); see tools/portcov/solar_irqs.mjs.
import { decodeSolarSchedule } from '../../port/agent/session.mjs';

export const HANDLER = 0x08243D28; // Solar_OnTimerInterrupt
// The solar functions game code calls and the input poll (Input_UpdatePadStates), where the
// ledger samples both engines; the port syncs at the same entries (port/game/game.c).
export const SYNCS = [0x08243C10, 0x08243CDC, 0x08243E10, 0x08243E30, 0x08243E4C, 0x08243E8C,
  0x08243EB8, 0x08243ED8, 0x08243EE4, 0x08243EF0, 0x08219B24];
export const HARNESS_LINE = `solarirqs ${[HANDLER, ...SYNCS].map(a => a.toString(16)).join(' ')}`;

// OUTDIR/solarirqs.tsv: "s K N F" (sync K, handler entries N, function index F),
// "l N V" (sensor set to V after N handler entries), "n N PC K A D" (handler entry N+1 nested in
// the handler after the K-th data access of the interrupted call, at depth D (1: outermost), at
// address A, whose last memory access was by the instruction at PC; D 0: it interrupted another
// solar function after K data accesses since the last sync; S syncs logged before it: "n N PC K
// A D S"), "end SYNCS N POLLS NESTED".
export function parseLog(text) {
  const syncs = [], functions = [], lux = [], nested = [];
  let end = null;
  for (const line of text.split('\n')) {
    const [kind, ...rest] = line.trim().split(/\s+/);
    const values = rest.map(Number);
    if (kind === 's') { syncs.push(values[1]); functions.push(values[2]); }
    else if (kind === 'l') lux.push(values);
    else if (kind === 'n') nested.push([values[0], parseInt(rest[1], 16), values[2], parseInt(rest[3], 16), rest[4] === undefined ? 1 : values[4], values[5]]);
    else if (kind === 'end') end = { syncs: values[0], handlers: values[1], polls: values[2], nested: values[3] };
  }
  return { syncs, functions, lux, nested, end };
}

// The movie field from a log: deltas of the handler count per sync, the sensor changes and the
// nested handler calls as [call, accesses, address] (port/game/game.c).
export function scheduleFrom(log) {
  let previous = 0;
  const schedule = { syncs: log.syncs.map((n) => { const d = n - previous; previous = n; return d; }), lux: log.lux };
  if (log.nested.length) schedule.nested = log.nested.map(([n, , k, a, d, s]) => [n, k, a, d, s]);
  return schedule;
}

// The committed schedule against the ROM's, in both directions: every sync, sensor change and
// nested call the ROM ran must be committed, and nothing the ROM did not run (a committed
// schedule longer than the ROM's would let the port end with syncs it never used). `prefix`: the ROM ran
// only the first part of the movie (rebuild.py --through-tick), so the committed schedule may
// continue past it. Null when equal.
export function compareSchedule(committed, rom, { prefix = false } = {}) {
  committed = decodeSolarSchedule(committed);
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
  const nested = committed.nested ?? [];
  for (let i = 0; i < rom.nested.length; i++) {
    const [n, , k, a, d, s] = rom.nested[i];
    const [cn, ck, ca, cd = 1, cs] = nested[i] ?? [];
    if (JSON.stringify([cn, ck, ca, cd, cs]) !== JSON.stringify([n, k, a, d, s]))
      return `Nested solar handler call ${i} differs: committed ${JSON.stringify(nested[i] ?? null)}, ROM ${JSON.stringify([n, k, a, d, s])}`;
  }
  if (!prefix) {
    // The ledger's ROM run stops at the final poll's sync before logging it: its handler count
    // there is the end count. The committed schedule (recorded over the port's whole run) holds
    // that sync at exactly the end count, and may go on past the final poll, where nothing is
    // observed. Sensor changes and nests from the end count on cannot touch a compared call.
    const total = rom.end.handlers;
    const next = counts[rom.syncs.length];
    if (counts.length < rom.syncs.length || (counts.length > rom.syncs.length && next !== total))
      return `The committed schedule has ${counts.length} syncs, the ROM ran ${rom.syncs.length}` +
        (counts.length > rom.syncs.length ? ` and ended at ${total} handler calls, not ${next}` : '');
    for (const [label, mine, theirs] of [['sensor changes', changes, rom.lux], ['nested calls', nested, rom.nested]])
      for (let i = theirs.length; i < mine.length; i++)
        if (mine[i][0] < total)
          return `The committed schedule has ${mine.length} ${label}, the ROM ran ${theirs.length} ` +
            `(extra ${JSON.stringify(mine[i])} before the end at ${total} handler calls)`;
  }
  return null;
}
