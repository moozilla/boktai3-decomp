// Data-only plans. This module also runs inside the exported, offline workbench.
export const buttons = ['A', 'B', 'Select', 'Start', 'Right', 'Left', 'Up', 'Down', 'R', 'L'];
export const operators = ['end', 'max', 'min', 'entries', 'first', 'changes', 'duration', 'path'];

function requirePlan(ok, message) {
  if (!ok) throw new Error(message);
}

function knownKeys(obj, keys, name) {
  requirePlan(obj && typeof obj === 'object' && !Array.isArray(obj), 'Expected an object for ' + name);
  for (const k of Object.keys(obj)) requirePlan(keys.includes(k), 'Unknown ' + name + ' property ' + k);
}

function count(n, low, high, name) {
  requirePlan(Number.isInteger(n) && n >= low && n <= high, name + ' must be an integer in ' + low + '…' + high);
  return n;
}

export function chord(keys) {
  requirePlan(Array.isArray(keys), 'Use a list of buttons, for example ["Right","B"]');
  const names = keys.map(k => {
    const button = buttons.find(b => typeof k === 'string' && b.toLowerCase() === k.toLowerCase());
    requirePlan(button, 'Unknown button ' + String(k));
    return button;
  });
  return buttons.filter(k => names.includes(k));
}

function amount(expr, point, name) {
  if (Number.isInteger(expr)) return expr;
  requirePlan(typeof expr === 'string' && /^(?:[xy]|\d+)(?:\+(?:[xy]|\d+))*$/.test(expr), 'Invalid ' + name + ' expression');
  let sum = 0;
  for (const k of expr.split('+')) {
    const n = k in point ? point[k] : Number(k);
    if (n === null) return null;
    requirePlan(Number.isSafeInteger(n), 'Expected a number for ' + k);
    sum += n;
  }
  return sum;
}

function expand(steps, point, limit) {
  const events = [];
  for (const step of steps) {
    knownKeys(step, ['at', 'frames', 'keys'], 'step');
    const at = amount(step.at, point, 'at');
    const frames = amount(step.frames === undefined ? 1 : step.frames, point, 'frames');
    const keys = ['x', 'y'].includes(step.keys) ? point[step.keys] : step.keys;
    if (at === null || frames === null || keys === null) continue;
    count(at, 0, limit - 1, 'Input offset');
    count(frames, 1, limit - at, 'Hold at +' + at);
    const names = chord(keys);
    if (names.length) events.push({ at, frames, keys: names });
  }
  return events.sort((a, b) => a.at - b.at);
}

export function pad(events, length) {
  const masks = Array(length).fill(0);
  for (const e of events) {
    count(e.at, 0, length - 1, 'Concrete offset');
    count(e.frames, 1, length - e.at, 'Concrete duration');
    const mask = chord(e.keys).reduce((m, k) => m | (1 << buttons.indexOf(k)), 0);
    for (let i = e.at; i < e.at + e.frames; i++) masks[i] |= mask;
  }
  requirePlan(!masks.some(m => (m & 15) === 15), 'Soft reset chords are outside the fork model');
  return masks;
}

// The port accepts integer epoch seconds. The cartridge stores years as two digits.
export function checkTime(time) {
  const ms = typeof time === 'string' ? Date.parse(time) : NaN;
  requirePlan(typeof time === 'string' && time.startsWith('20') && Number.isFinite(ms) &&
    ms % 1000 === 0 && new Date(ms).toISOString().replace('.000Z', 'Z') === time.replace('.000Z', 'Z'),
    'Use a whole-second UTC timestamp from 2000 through 2099, e.g. 2025-11-13T12:00:00Z');
}

export function validatePlan(p) {
  knownKeys(p, ['title', 'note', 'frames', 'settle', 'prefix', 'x', 'y', 'steps', 'watch', 'group', 'names', 'target', 'solar', 'time'], 'plan');
  requirePlan(typeof p.title === 'string' && p.title.trim() && p.title.length <= 120, 'Give the experiment a short title');
  if (p.note !== undefined) requirePlan(typeof p.note === 'string', 'Expected a text note');
  count(p.frames, 1, 1800, 'Frames');
  count(p.settle ?? 0, 0, 3600, 'Settle');
  count(p.solar ?? 232, 0, 255, 'Solar');
  if (p.time !== undefined) checkTime(p.time);
  requirePlan(Array.isArray(p.prefix ?? []), 'Expected prefix holds');
  let total = 0;
  for (const e of p.prefix ?? []) {
    knownKeys(e, ['frames', 'keys'], 'prefix');
    total += count(e.frames, 1, 3600, 'Prefix hold');
    pad([{ at: 0, frames: e.frames, keys: chord(e.keys) }], e.frames);
  }
  count(total, 0, 10000, 'Prefix length');
  for (const axis of [p.x, p.y]) {
    knownKeys(axis, ['label', 'values'], 'axis');
    requirePlan(typeof axis.label === 'string' && axis.label && Array.isArray(axis.values), 'Each axis needs a label and values');
    count(axis.values.length, 1, 64, 'Axis length');
    const choices = axis.values.map(v => Array.isArray(v) ? chord(v).join('+') : v === null ? null : count(v, 0, 1800, axis.label));
    requirePlan(new Set(choices).size === choices.length, 'Repeated value on ' + axis.label);
  }
  const cases = p.x.values.length * p.y.values.length;
  count(cases, 1, 1024, 'Grid size');
  count(cases * p.frames, 1, 120000, 'Grid frames');
  requirePlan(Array.isArray(p.steps), 'Expected a step list');
  count(p.steps.length, 1, 32, 'Step count');
  requirePlan(p.watch && !Array.isArray(p.watch) && typeof p.watch === 'object', 'Expected named watches');
  count(Object.keys(p.watch).length, 1, 64, 'Watch count');
  for (const [key, path] of Object.entries(p.watch)) {
    requirePlan(key.trim() && typeof path === 'string' && /^[A-Za-z_]\w*(?:\.[A-Za-z_]\w*|\[\d+\])*$/.test(path), 'Invalid field path for ' + key);
  }
  requirePlan(Array.isArray(p.group) && p.group.length && p.group.length <= 6, 'Group by one to six measures');
  for (const m of p.group) {
    knownKeys(m, ['field', 'op', 'value'], 'measure');
    requirePlan(typeof m.field === 'string' && Object.hasOwn(p.watch, m.field) && operators.includes(m.op), 'Unknown measure ' + JSON.stringify(m));
    if (['entries', 'duration', 'first'].includes(m.op)) requirePlan(Number.isFinite(m.value), 'Measure needs a numeric value');
    else requirePlan(m.value === undefined, 'This measure does not accept a value');
  }
  requirePlan(Array.isArray(p.names ?? []), 'Expected a list of outcome names');
  for (const n of p.names ?? []) {
    knownKeys(n, ['values', 'label'], 'outcome');
    requirePlan(Array.isArray(n.values) && n.values.length === p.group.length && typeof n.label === 'string', 'Invalid outcome name');
  }
  if (p.target !== undefined) requirePlan(Array.isArray(p.target) && p.target.length === p.group.length, 'Invalid target');
  const grid = [];
  for (const y of p.y.values) for (const x of p.x.values) {
    const events = expand(p.steps, { x, y }, p.frames);
    pad(events, p.frames);
    grid.push(events);
  }
  // With both variables off, only the fixed events remain.
  return { grid, control: expand(p.steps, { x: null, y: null }, p.frames) };
}
