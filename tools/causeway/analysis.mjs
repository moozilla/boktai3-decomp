import { pad } from "./plan.mjs";
// Each trace column is [boundary, value, boundary, value, ...] starting at 0.
// Values describe completed frames. Input at i can first affect boundary i+1.
export function sample(column, t) {
  let lo = 0, hi = column.length / 2;
  while (lo + 1 < hi) {
    const k = (lo + hi) >> 1;
    if (column[2 * k] <= t) lo = k;
    else hi = k;
  }
  return column[2 * lo + 1];
}

export function measure(column, m, frames) {
  const vals = column.filter((_, i) => i % 2);
  const numeric = vals.filter(v => v !== null);
  switch (m.op) {
    case 'end': return column.at(-1);
    case 'changes': return vals.length - 1;
    case 'path': return vals;
    case 'max': return numeric.length ? Math.max(...numeric) : null;
    case 'min': return numeric.length ? Math.min(...numeric) : null;
    case 'entries': return vals.slice(1).filter(v => v === m.value).length;
    case 'first': {
      const i = vals.indexOf(m.value);
      return i < 0 ? null : column[2 * i];
    }
    case 'duration': {
      let n = 0;
      for (let i = 0; i < column.length; i += 2)
        if (column[i + 1] === m.value) n += (column[i + 2] ?? frames + 1) - Math.max(1, column[i]);
      return n;
    }
    default: throw new Error('Unknown measure ' + m.op);
  }
}

export function outcome(book, id, group = book.plan.group) {
  const { plan, runs, columns } = book;
  const fields = Object.keys(plan.watch);
  return group.map(m => measure(columns[runs[id].trace[fields.indexOf(m.field)]], m, plan.frames));
}

export function diffColumns(a, b, frames) {
  let first = null, last = null, count = 0;
  for (let i = 0, j = 0, t = 0; t <= frames;) {
    const next = Math.min(a[i + 2] ?? frames + 1, b[j + 2] ?? frames + 1);
    if (a[i + 1] !== b[j + 1]) {
      first ??= t;
      last = next - 1;
      count += next - t;
    }
    if (a[i + 2] === next) i += 2;
    if (b[j + 2] === next) j += 2;
    t = next;
  }
  return { first, last, count };
}

export function compare(book, a, b) {
  const { runs, columns, plan } = book;
  return Object.keys(plan.watch).map((field, i) => {
    const left = columns[runs[a].trace[i]], right = columns[runs[b].trace[i]];
    return { field, i, left, right, ...diffColumns(left, right, plan.frames) };
  }).sort((u, v) => (u.first ?? Infinity) - (v.first ?? Infinity) || v.count - u.count || u.i - v.i);
}

export function cost(events) {
  const masks = pad(events, Math.max(0, ...events.map(e => e.at + e.frames)));
  return [masks.filter(Boolean).length, masks.length, events.length, ...events.map(e => e.at)];
}
function cheaper(a, b) {
  for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return a[i] < b[i];
  return false;
}

// Largest solid rectangle per outcome, O(width * height²). Only consecutive
// integer levels imply timing tolerance. Categorical levels stand alone.
export function classify(book, group = book.plan.group) {
  const { x, y } = book.plan;
  const width = x.values.length, height = y.values.length;
  const byValue = new Map();
  const cells = book.grid.map((id, i) => {
    const values = outcome(book, id, group), key = JSON.stringify(values);
    if (!byValue.has(key)) byValue.set(key, { key, values, cells: [], area: 0 });
    const bucket = byValue.get(key);
    bucket.cells.push(i);
    const price = cost(book.runs[id].events);
    if (!bucket.price || cheaper(price, bucket.price)) Object.assign(bucket, { best: i, price });
    return bucket;
  });
  const contiguous = (levels, i) => Number.isInteger(levels[i - 1]) && levels[i] === levels[i - 1] + 1;
  for (let top = 0; top < height; top++) {
    const row = cells.slice(top * width, (top + 1) * width);
    for (let bottom = top; bottom < height; bottom++) {
      if (bottom > top && !contiguous(y.values, bottom)) break;
      let left = 0;
      for (let right = 0; right < width; right++) {
        if (row[right] !== cells[bottom * width + right]) row[right] = null;
        const b = row[right];
        if (!b) continue;
        if (b !== row[right - 1] || !contiguous(x.values, right)) left = right;
        const area = (right - left + 1) * (bottom - top + 1);
        if (area > b.area) Object.assign(b, { area, left, right, top, bottom,
          center: Math.floor((top + bottom) / 2) * width + Math.floor((left + right) / 2) });
      }
    }
  }
  return { cells, buckets: [...byValue.values()].sort((a, b) => b.cells.length - a.cells.length) };
}

export function neighbor(index, cells, width) {
  // Prefer changes on the same column, then on the same row.
  const distance = i => Math.abs(Math.floor(index / width) - Math.floor(i / width)) +
    Math.abs(index % width - i % width);
  let best = null;
  for (let i = 0; i < cells.length; i++) {
    if (cells[i] === cells[index]) continue;
    if (best === null || distance(i) < distance(best) ||
        (distance(i) === distance(best) && i % width === index % width && best % width !== index % width)) best = i;
  }
  return best;
}

// A compact, independently replayable certificate. Re-run using the same
// battery, build and optional Pilot movie prefix supplied by the reader.
export function certificate(book, id) {
  const { plan, info, fork, runs, columns } = book;
  return { format: 'causeway-replay-1', plan, watchOrder: book.watchOrder, info, fork, events: runs[id].events,
    trace: runs[id].trace.map(i => columns[i]) };
}

// Bound a class in each candidate projection. Every covering interval must
// contain these extrema, so the tight intervals minimize false positives.
// Check all subsets, breaking ties in favor of a simpler explanation.
export function timingRule(book, bucket) {
  const { x, y } = book.plan;
  const points = book.grid.map((_, i) => {
    const a = x.values[i % x.values.length], b = y.values[Math.floor(i / x.values.length)];
    const both = Number.isInteger(a) && Number.isInteger(b);
    return [a, b, both ? a + b : null, both ? a - b : null];
  });
  const candidates = [];
  for (const [j, axis] of ['x', 'y', 'x+y', 'x-y'].entries()) {
    const inside = bucket.cells.map(i => points[i][j]);
    if (!inside.every(Number.isInteger)) continue;
    const lo = Math.min(...inside), hi = Math.max(...inside);
    candidates.push({ axis, j, lo, hi });
  }
  let best = { terms: [], extra: points.length - bucket.cells.length };
  for (let mask = 1; mask < 1 << candidates.length; mask++) {
    const terms = candidates.filter((_, i) => mask & (1 << i));
    const hits = points.filter(p => terms.every(({ j, lo, hi }) =>
      Number.isInteger(p[j]) && p[j] >= lo && p[j] <= hi));
    const extra = hits.length - bucket.cells.length;
    if (extra < best.extra || (extra === best.extra && terms.length < best.terms.length)) best = { terms, extra };
  }
  return best;
}

// Earliest frame at which this individual field separates the selected
// class from every other measured cell. Missing values are not evidence.
export function separators(book, bucket) {
  const positive = new Set(bucket.cells);
  const results = [];
  if (positive.size === book.grid.length) return results;
  for (const [j, field] of Object.keys(book.plan.watch).entries()) {
    const yes = new Set(), no = new Set();
    book.grid.forEach((id, i) => (positive.has(i) ? yes : no).add(book.runs[id].trace[j]));
    if ([...yes].some(k => no.has(k))) continue;
    const inside = [...yes].map(k => book.columns[k]), outside = [...no].map(k => book.columns[k]);
    // Equality can change only at a recorded boundary.
    const times = new Set();
    for (const col of [...inside, ...outside]) for (let i = 0; i < col.length; i += 2) times.add(col[i]);
    for (const t of [...times].sort((a, b) => a - b)) {
      const values = new Set(inside.map(col => sample(col, t)));
      if (values.has(null) || outside.some(col => {
        const v = sample(col, t);
        return v === null || values.has(v);
      })) continue;
      results.push({ field, t, values: [...values].sort((a, b) => a - b) });
      break;
    }
  }
  return results.sort((a, b) => a.t - b.t);
}
