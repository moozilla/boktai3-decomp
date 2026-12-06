// The harness's lag VBlank log (tools/emu/harness.c "vblanks") and the committed schedule
// (movie "vblanks"); see tools/portcov/vblanks.mjs.
export const WAIT = 0x08213F80;
export const HANDLER = 0x08213FD8;
export const HARNESS_LINE = `vblanks ${WAIT.toString(16)} ${HANDLER.toString(16)}`;

// OUTDIR/vblanks.tsv of the harness: "w K N", "p T N", "end WAITS N POLLS".
export function parseLog(text) {
  const waits = [], polls = [];
  let end = null;
  for (const line of text.split('\n')) {
    const [kind, ...rest] = line.trim().split(/\s+/);
    const values = rest.map(Number);
    if (kind === 'w') waits.push(values);
    else if (kind === 'p') polls.push(values);
    else if (kind === 'end') end = { waits: values[0], handlers: values[1], polls: values[2] };
  }
  return { waits, polls, end };
}

// The committed schedule against the ROM's, over the waits the ROM ran. Null when equal.
export function compareSchedule(committed, rom) {
  if (!rom.end) return 'The ROM recorded no VBlank schedule';
  const limit = rom.end.waits;
  const mine = committed.filter(([k]) => k < limit);
  for (let i = 0; i < Math.max(mine.length, rom.waits.length); i++) {
    const a = mine[i], b = rom.waits[i];
    if (!a || !b || a[0] !== b[0] || a[1] !== b[1])
      return `VBlank schedule differs at pair ${i}: committed ${JSON.stringify(a ?? null)}, ROM ${JSON.stringify(b ?? null)}`;
  }
  return null;
}

// Handler entries before each input poll, from the sparse "p" lines.
export function pollCounts(log) {
  const counts = new Array(log.end?.polls ?? 0);
  let at = 0, n = -1;
  for (let t = 0; t < counts.length; t++) {
    if (at < log.polls.length && log.polls[at][0] === t) n = log.polls[at++][1];
    else n++;
    counts[t] = n;
  }
  return counts;
}
