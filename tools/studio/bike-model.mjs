/* Pure editing operations. Columns are 32px, event coordinates are 8px.
   Source order matters for the two fixed-size actor pools. */
export const clamp = (n, min, max) => Math.min(Math.max(n, min), max);
export const copy = source => ({ ...source, columns: [...source.columns], events: source.events.map(e => ({ ...e })) });
export const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);

export function presets(bank) {
  const out = bank === 'A' ? [
    { name: 'Road', pages: [0] },
    { name: 'Ramp', pages: [6, 7, 8, 9, 10] },
    { name: 'Jump', pages: [11, 12, 13] },
    { name: 'Upper ramp', pages: [14, 15, 16, 17, 18] },
  ] : [{ name: 'Bridge', pages: [0] }];
  const first = bank === 'A' ? [19, 24, 27, 30, 33, 36] : [4, 7, 10, 13, 16, 19];
  first.forEach((id, i) => out.push({
    name: ['Lower', 'Upper', 'Full'][i % 3] + (i < 3 ? ' ice' : ' dirt'),
    pages: [id, id + 1, id + 2], stretch: true,
  }));
  return out;
}

export function stroke(source, start, end, stamp, tail) {
  // Keep the two ends of ice and dirt strips intact on a long drag. Full
  // ramps repeat in units so we never stamp half of a slope at the finish.
  const next = copy(source), seq = stamp.pages;
  const stop = source.columns.length - tail;
  const length = Math.abs(start - end) + 1;
  let pages;
  if (stamp.stretch) {
    pages = [seq[0], ...Array(Math.max(1, Math.min(length, stop) - 2)).fill(seq[1]), seq[2]];
  } else {
    const n = Math.max(1, Math.floor(length / seq.length));
    pages = Array(n).fill(seq).flat();
  }
  const lo = Math.min(start, end);
  if (start >= stop || lo < 0 || lo + pages.length > stop) {
    throw new Error('Leave the finish stripe and the five exit columns clear.');
  }
  next.columns.splice(lo, pages.length, ...pages);
  return next;
}

export function cellInfo(source, terrain, x, y) {
  const col = Math.floor(x / 4), page = source.columns[col];
  const row = clamp(y - 12, 0, 7);
  const bits = terrain[page][4 * row + x % 4];
  const height = bits & 255, flags = bits & 0xff00;
  const surface = flags & 0x800 ? 'Finish' : flags & 0x400 ? 'Dirt' : flags & 0x200 ? 'Ice'
    : flags & 0x1000 ? 'Ramp' : height ? 'Raised' : 'Road';
  return { col, page, height, surface, bits, px: x * 8, py: y * 8 - height, z: y * 8 - 96 };
}

export function place(source, index, obj) {
  const next = copy(source);
  if (index === null) next.events.push(obj);
  else next.events[index] = obj;
  const drops = next.events.filter(e => e.kind === 2 || e.kind === 3).length;
  if (drops > 16) throw new Error('The game can hold 16 orbs. Move or remove one first.');
  if (next.events.length - drops > 48) throw new Error('The obstacle pool is full at 48.');
  return next;
}

export function resize(source, width, tail, policy) {
  const next = copy(source);
  const stop = width - tail;
  const old = source.columns.length - tail;
  next.columns = source.columns.slice(0, Math.min(stop, old));
  while (next.columns.length < stop) next.columns.push(next.columns.length % 4);
  next.columns.push(...source.columns.slice(-tail));
  if (policy === 'scale') {
    for (const obj of next.events) {
      obj.x = obj.x >= old * 4 ? obj.x + (stop - old) * 4 : Math.floor(obj.x * stop / old);
    }
  } else if (policy === 'trim') {
    next.events = next.events.filter(e => e.x < stop * 4);
  } else if (next.events.some(e => e.x >= stop * 4)) {
    throw new Error('Objects would fall beyond the new finish. Choose Scale or Trim.');
  }
  return next;
}

export function project(source, scripts = null) {
  const data = { version: 1, courses: [source] };
  if (scripts !== null) {
    data.save = '0071.sav';
    if (scripts.length) data.scripts = scripts;
  }
  return data;
}

export function changes(original, source) {
  const n = Math.max(original.columns.length, source.columns.length);
  let pages = 0;
  for (let i = 0; i < n; i++) pages += original.columns[i] !== source.columns[i];
  // Compare multisets so deleting the first event does not mark every later
  // event changed. A pure reordering still changes the actor pool order.
  const counts = new Map();
  const key = e => [e.x, e.y, e.kind].join(',');
  for (const e of original.events) counts.set(key(e), (counts.get(key(e)) || 0) + 1);
  let matches = 0;
  for (const e of source.events) {
    if (counts.get(key(e))) {
      counts.set(key(e), counts.get(key(e)) - 1);
      matches++;
    }
  }
  const objects = Math.max(original.events.length, source.events.length) - matches;
  const reordered = !objects && !same(original.events.map(key), source.events.map(key));
  return { pages, objects, reordered };
}

// StageResults_ShowTimeDigits uses a truncated 16.9 multiplier on the
// remainder. This reproduces the cartridge's display, including 986 → 16.439.
export function resultTime(ticks) {
  return ticks >= 60000 ? '999.999' : Math.floor(ticks / 60) + '.' +
    String(Math.floor((ticks % 60) * 169 / 10)).padStart(3, '0');
}

export function score(target, ticks, recoveries) {
  const time = clamp(Math.trunc((target - Math.min(60000, ticks)) / 60) + 25, 0, 80);
  const bonus = Math.floor(20 / (recoveries + 1));
  const total = time + bonus;
  const rank = 'SABCD'[[75, 55, 45, 25, 0].findIndex(threshold => total >= threshold)];
  return { time, bonus, total, rank };
}
